/*
===========================================================================
Missions: the map's state at a checkpoint (DH 2026-12-12, g_missionCheckpointState 1)

SP's checkpoint is an autosave of the whole game. MP's (g_target.c, Phase 3) saved the map, the spot, the loadouts and
the objectives only: a checkpoint load (mission failed, team down with g_missionTeamDownRestart 1, a continue) started
its map fresh at the checkpoint - t1_surprise, mission failed after checkpoint 2: the players at the checkpoint, the
door before it shut again, the Tuskens and R5D2 not there (their trigger armed again, far behind the players).

So a checkpoint also writes the state of the map's own entities (missions/<campaign>.state; the save names it with
"state <id>"), and a map start that goes back to that save puts them back as they were (G_MissionStateRestore):

- every entity of the map (the entity string's blocks, by their order: missionSpawnIndex) that went away since the
  map's start (used triggers, picked up items, destroyed breakables, ...) goes away again; what was there at the map's
  start (MS_SETTLE_TIME after it) counts, so what removes itself at every start is left alone;
- the others get back what can change on them: active or not (target_activate), spawnflags (a door unlocked), count,
  health, shown or hidden (solid or not, linked), usable by the player or not, the frame of a mover, a use / touch /
  targetname / target that was taken away for good (a door open for good, a used checkpoint, a spent spawner) and a
  targetname / target a script gave, where a script moved a brush to, the doors open or shut (their area portals with
  them), an item's respawn, a target_delay's pending fire, a breakable brush that breaks after its delay;
- a breakable that was broken and stands (its damaged model: misc_model_breakable, misc_exploding_crate) is broken
  again and a dead turret dead again - without their chunks, explosions and targets; one that was hit and stands has
  its health of then and still breaks;
- the script variables (g_ICARUScb.c DeclaredVariables) as they were;
- the NPCs that were alive: each comes back from its spawner (MS_RECREATE_TIME into the map) where it stood, with its
  health, its teams, its script flags and flags (undying, notarget, ...), and what it did as far as that goes without
  a script (following a player, guarding, hunting); a spent spawner stays spent, a spawn that was waiting comes then,
  and what the map's own start spawned (MS_SETTLE_TIME) is not spawned a second time.

Once at the map's load (before any of it runs) and once more MS_SETTLE_TIME later (the map's start scripts run in
between and set their things up as at a fresh start: the state goes over them again). Running scripts start from their
beginning (where a script was is not saved, MP's ICARUS has no save); an NPC's AI (its enemy, its goal) starts fresh,
its spawn script runs again, and what the map's scripts do with it after its NPC_Begin stays (kejim_post: the guards
back attack at once, and "anger_shuttle" sends Jan along, where at the checkpoint she still crouched by the shuttle).

Whatever does not fit - another map version (the count or the classes of its entities differ), a save without a state,
a state of another checkpoint - leaves the map as before (fresh at the checkpoint), with a line on the console.
g_missionCheckpointState 0: none of this.
===========================================================================
*/

#include "g_local.h"

#define MS_VERSION			2			// 2: NPCs and their spawners, broken breakables, script names, player usable
#define MS_MAX_SPAWN		8192		// a map's entity blocks that are kept track of
#define MS_SETTLE_TIME		1000		// ms after a map start: its own start is over (start scripts, entities that go)
#define MS_WRITE_DELAY		200			// a checkpoint's state is taken this much later (SP: "wait 2;save auto")
#define MS_SCENE_MAX		180000		// ... or once the cutscene it was reached in is over, but no later than this
#define MS_RECREATE_TIME	250			// the NPCs of the state come back (the map's own auto-spawners: 200 ms)
#define MS_FIX_TIMEOUT		60000		// ... and get their state as soon as they have begun (NPC_Begin waits while a
// player stands in its place), within this
#define MS_FILE_MAXSIZE		(1024 * 1024)
#define MS_MAX_NPCS			512
#define MS_MAX_NAMES		256
#define MS_SPAWNER_LAST		0x10000		// gentity_t missionSpawner: the spawner's last NPC (it has its closetarget)

// Use_* / think / die functions compared against
extern void Think_Target_Delay(gentity_t* ent);
extern void trigger_push_net(gentity_t* self);
extern void G_MissionDoorRestore(gentity_t* ent, int state);
extern const char* G_MissionCampaign(const char* map);
extern qboolean G_MissionSceneUnsettled(void);
extern void G_MissionCheckpointWrite(const vec3_t spot, float yaw, int stateId);
extern int G_MissionVarCount(void);
extern qboolean G_MissionVarGet(int i, const char** name, const char** data);
extern void G_MissionVarSet(const char* name, const char* data);
extern void NPC_Spawn(gentity_t* ent, const gentity_t* other, gentity_t* activator);
extern void NPC_Spawn_Go(gentity_t* ent);
extern void NPC_ShySpawn(gentity_t* ent);
extern gentity_t* NPC_Spawn_Do(gentity_t* ent);
extern void NPC_Begin(gentity_t* ent);
extern void G_VehicleSpawn(gentity_t* self);
extern void misc_model_breakable_die(gentity_t* self, const gentity_t* inflictor, gentity_t* attacker, int damage,
	int meansOfDeath);
extern void turretG2_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath);
extern void turretG2_set_models(gentity_t* self, qboolean dying);
extern void health_think(gentity_t* ent);
extern void ammo_think(gentity_t* ent);
extern qboolean G_MissionBBrushDying(const gentity_t* ent);
extern void G_MissionBBrushResume(gentity_t* ent, int ms);

typedef void (*msDie_t)(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod);
typedef void (*msUse_t)(gentity_t* self, gentity_t* other, gentity_t* activator);

// what can change on an entity of the map, as it was at the checkpoint
typedef struct
{
	qboolean present;
	qboolean gone;	// gone since the map's start: it goes again
	int fl;			// FL_INACTIVE
	int sf;			// spawnflags
	int cnt;		// count
	int hp;			// health
	int td;			// takedamage
	int ms;			// moverState
	int sv;			// MS_SV_*
	int ef;			// s.eFlags
	int ct;			// r.contents
	int so;			// s.solid
	int lk;			// r.linked
	int fr;			// s.frame
	int nul;		// MS_NUL_*: what was taken away
	int pk;			// MS_PEND_*: what was pending
	int pr;			// ... in that many ms
	int posOk;		// o / a is where it rests
	vec3_t o, a;
	int mi;			// misc_model_breakable: 2 its use model shown (version 2)
	// an NPC spawner (version 2, its "s" line)
	int sp;			// it has one
	int spPresent;	// there at the checkpoint
	int spawned;	// NPCs it spawned since the map's start
	int startSpawned;	// ... in the map's own start (MS_SETTLE_TIME)
} msRec_t;

#define MS_NUL_USE			1
#define MS_NUL_TOUCH		2
#define MS_NUL_TARGETNAME	4
#define MS_NUL_TARGET		8

#define MS_SV_NOCLIENT		1	// hidden
#define MS_SV_USABLE		2	// SVF_PLAYER_USABLE (version 2)
#define MS_SV_BROKEN		4	// a breakable broken, standing (MS_Broken; version 2)
#define MS_SV_USEWAITS		8	// its use comes back by itself (a think is pending): usable left as the map has it

#define MS_PEND_RESPAWN		1	// an item comes back (RespawnItem)
#define MS_PEND_DELAY		2	// a target_delay fires (Think_Target_Delay)
#define MS_PEND_NPC			3	// a spawner spawns (NPC_Spawn_Go: its "delay")
#define MS_PEND_NPCSHY		4	// ... when no player sees it (NPC_ShySpawn)
#define MS_PEND_VEHICLE		5	// a vehicle spawner spawns (G_VehicleSpawn)
#define MS_PEND_BBRUSH		6	// a breakable brush breaks (funcBBrushDieGo: its "delay")
#define MS_PEND_WALL		7	// a func_wall comes when no player stands in it any more (func_wall_comes)

// an NPC alive at the checkpoint (version 2, its "n" line)
typedef struct
{
	int sp;			// its spawner's missionSpawnIndex
	int last;		// the spawner's last (it carries the closetarget)
	vec3_t o;
	float yaw;
	int hp;			// 0: it had not begun yet (as spawned)
	int maxhp;
	int pteam, eteam;
	int bs, dbs;	// behaviorState, defaultBehavior
	int lp;			// its leader was a player
	int scf;		// NPC->scriptFlags
	int fl;			// flags (MS_NPC_FLAGS)
	int down;		// a mission NPC that lay there (g_target.c), its "nd" line
	int revives;	// ... how often it was revived
} msNpc_t;

// the flags a script gives an NPC
#define MS_NPC_FLAGS	(FL_GODMODE | FL_NOTARGET | FL_NO_KNOCKBACK | FL_DONT_SHOOT | FL_UNDYING | FL_NO_IMPACT_DMG \
	| FL_NOFORCE | FL_INACTIVE | FL_NO_SABER_RETURN | FL_BLOCKPOINTMODE | FL_LOCK_PLAYER_WEAPONS)

// a targetname / target a script gave (version 2, "tn" / "tg")
typedef struct
{
	int idx;
	qboolean target;
	char name[128];
} msName_t;

// this map start
static int ms_level = -1;					// level.startTime these belong to
static int ms_spawnCount;					// entity blocks spawned (missionSpawnIndex 1..ms_spawnCount)
static unsigned int ms_spawnHash;			// their classes in order
static byte ms_startSet[MS_MAX_SPAWN + 1];	// there at the map's start (MS_SETTLE_TIME), or taken away by a restore
static qboolean ms_settled;					// ms_startSet is done
static byte ms_isSpawner[MS_MAX_SPAWN + 1];	// an NPC spawner (NPC_*)
static const char* ms_spawnName[MS_MAX_SPAWN + 1];	// targetname / target as the map gave them
static const char* ms_spawnTarget[MS_MAX_SPAWN + 1];
static int ms_spawned[MS_MAX_SPAWN + 1];		// NPCs a spawner spawned since the map's start
static int ms_startSpawned[MS_MAX_SPAWN + 1];	// ... in the map's own start
static gentity_t* ms_lastSpawned;			// the NPC NPC_Spawn_Do just made

// a checkpoint waiting to be written
static qboolean ms_pending;
static int ms_pendingSince;
static int ms_pendingTime;
static vec3_t ms_pendingSpot;
static float ms_pendingYaw;

// the state being restored (G_MissionStateRestore), for the second time over it and its NPCs
static msRec_t ms_rec[MS_MAX_SPAWN + 1];
static qboolean ms_restoring;	// this map start goes back to a state; its second pass is due at MS_SETTLE_TIME
static qboolean ms_restored;	// ... (for the whole map)
static int ms_fileVersion = MS_VERSION;
static char ms_file[MS_FILE_MAXSIZE + 1];
static msNpc_t ms_npcs[MS_MAX_NPCS];
static int ms_numNpcs;
static int ms_npcsOf[MS_MAX_SPAWN + 1];		// the NPCs of a spawner
static byte ms_freeAfter[MS_MAX_SPAWN + 1];	// a spent spawner kept for its NPCs to come back, then removed
static int ms_block[MS_MAX_SPAWN + 1];		// spawns of the map's start that are there already (until MS_SETTLE_TIME)
static int ms_blocked;
static qboolean ms_recreateDue;
static qboolean ms_recreating;
static msName_t ms_names[MS_MAX_NAMES];
static int ms_numNames;

// NPCs back, waiting for their NPC_Begin to get their state
typedef struct
{
	int num;
	int npc;
} msFix_t;
static msFix_t ms_fix[MS_MAX_NPCS];
static int ms_numFix;
static int ms_fixed; // (for the console line)

typedef struct
{
	char name[MAX_QPATH];
	char data[MAX_STRING_CHARS];
} msVar_t;

#define MS_MAX_VARS		64
static msVar_t ms_vars[MS_MAX_VARS];
static int ms_numVars;
static int ms_light = -1; // level.scriptPlayerLight, -1 = the state does not say
static qboolean ms_gravitySet; // the state has a gravity of the map's own (level.missionGravity)
static float ms_gravity;

static void MS_LevelCheck(void)
{
	if (ms_level != level.startTime)
	{
		ms_level = level.startTime;
		ms_spawnCount = 0;
		ms_spawnHash = 2166136261u;
		memset(ms_startSet, 0, sizeof ms_startSet);
		memset(ms_isSpawner, 0, sizeof ms_isSpawner);
		memset((void*)ms_spawnName, 0, sizeof ms_spawnName);
		memset((void*)ms_spawnTarget, 0, sizeof ms_spawnTarget);
		memset(ms_spawned, 0, sizeof ms_spawned);
		memset(ms_startSpawned, 0, sizeof ms_startSpawned);
		memset(ms_freeAfter, 0, sizeof ms_freeAfter);
		memset(ms_block, 0, sizeof ms_block);
		memset(ms_npcsOf, 0, sizeof ms_npcsOf);
		ms_lastSpawned = NULL;
		ms_settled = qfalse;
		ms_pending = qfalse;
		ms_restoring = qfalse;
		ms_restored = qfalse;
		ms_fileVersion = MS_VERSION;
		ms_numVars = 0;
		ms_light = -1;
		ms_gravitySet = qfalse;
		ms_numNpcs = 0;
		ms_numNames = 0;
		ms_numFix = 0;
		ms_fixed = 0;
		ms_blocked = 0;
		ms_recreateDue = qfalse;
		ms_recreating = qfalse;
	}
}

/*
-------------------------
the map's entities by their place in the entity string
-------------------------
*/

// g_spawn.c G_SpawnGEntityFromSpawnVars: an entity block of the map was read (also one left out right after)
void G_MissionStateSpawned(gentity_t* ent)
{
	MS_LevelCheck();
	ms_spawnCount++;
	const char* s = ent->classname ? ent->classname : "";
	for (; *s; s++)
	{
		const unsigned char c = (unsigned char)*s;
		ms_spawnHash = (ms_spawnHash ^ (c >= 'A' && c <= 'Z' ? c + 32 : c)) * 16777619u;
	}
	ms_spawnHash = (ms_spawnHash ^ '\n') * 16777619u;
	ent->missionSpawnIndex = ms_spawnCount <= MS_MAX_SPAWN ? ms_spawnCount : 0;
	if (ent->missionSpawnIndex)
	{
		ms_isSpawner[ent->missionSpawnIndex] = ent->classname && !Q_stricmpn(ent->classname, "NPC_", 4) ? 1 : 0;
		ms_spawnName[ent->missionSpawnIndex] = ent->targetname;
		ms_spawnTarget[ent->missionSpawnIndex] = ent->target;
	}
}

// the entities of the map by their index now (NULL: gone)
static void MS_Entities(gentity_t** byIndex)
{
	memset(byIndex, 0, sizeof(gentity_t*) * (MS_MAX_SPAWN + 1));
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		if (ent->inuse && ent->missionSpawnIndex > 0 && ent->missionSpawnIndex <= ms_spawnCount)
		{
			byIndex[ent->missionSpawnIndex] = ent;
		}
	}
}

// a state of version 1 left the NPC spawners (and their NPCs) out: they stay as a fresh map has them
static qboolean MS_Skipped(const gentity_t* ent)
{
	return ms_fileVersion < 2 && ent->classname && !Q_stricmpn(ent->classname, "NPC_", 4) ? qtrue : qfalse;
}

static qboolean MS_ClassIs(const gentity_t* ent, const char* name)
{
	return ent->classname && !Q_stricmp(ent->classname, name) ? qtrue : qfalse;
}

// it removes itself in a moment: as gone
static qboolean MS_Going(const gentity_t* ent)
{
	return ent->think == G_FreeEntity && ent->nextthink > 0 ? qtrue : qfalse;
}

// a brush a script may have moved (doors, plats, buttons go by their state; these move on by themselves)
static qboolean MS_ScriptMover(const gentity_t* ent)
{
	static const char* own[] = { "func_door", "func_plat", "func_button", "func_train", "func_rotating", "func_bobbing",
		"func_pendulum", "func_breakable", "func_glass", "path_corner", NULL };

	if (!ent->r.bmodel || !ent->classname || !Q_stricmpn(ent->classname, "trigger_", 8))
	{
		return qfalse;
	}
	for (int i = 0; own[i]; i++)
	{
		if (!Q_stricmp(ent->classname, own[i]))
		{
			return qfalse;
		}
	}
	return qtrue;
}

// where a trajectory comes to rest: qfalse if it does not (it goes on moving)
static qboolean MS_Rest(const trajectory_t* tr, const vec3_t current, vec3_t out)
{
	switch (tr->trType)
	{
	case TR_STATIONARY:
	case TR_INTERPOLATE:
		VectorCopy(current, out);
		return qtrue;
	case TR_LINEAR_STOP:
	case TR_NONLINEAR_STOP:
		BG_EvaluateTrajectory(tr, tr->trTime + tr->trDuration, out);
		return qtrue;
	default:
		return qfalse;
	}
}

// a misc_model_breakable / misc_exploding_crate broken and still standing: misc_model_breakable_die took its die away
// and shows its damaged model (model_index2; a crate's is none). (Not SVF_BROKEN: 0x200000000 does not fit MP's int
// svFlags, so the "svFlags |= SVF_BROKEN" of misc_model_breakable_die sets nothing.)
static qboolean MS_Broken(const gentity_t* ent)
{
	return !ent->die && ent->health <= 0 && !ent->takedamage && ent->s.modelIndex == ent->s.model_index2
		&& (MS_ClassIs(ent, "misc_model_breakable") || MS_ClassIs(ent, "misc_exploding_crate")) ? qtrue : qfalse;
}

static void MS_Record(const gentity_t* ent, msRec_t* r)
{
	memset(r, 0, sizeof * r);
	r->present = qtrue;
	r->fl = ent->flags & FL_INACTIVE ? 1 : 0;
	r->sf = ent->spawnflags;
	r->cnt = ent->count;
	r->hp = ent->health;
	r->td = ent->takedamage ? 1 : 0;
	r->ms = ent->moverState;
	r->sv = (ent->r.svFlags & SVF_NOCLIENT ? MS_SV_NOCLIENT : 0) | (ent->r.svFlags & SVF_PLAYER_USABLE ? MS_SV_USABLE : 0)
		| (MS_Broken(ent) ? MS_SV_BROKEN : 0);
	r->ef = ent->s.eFlags & ~EF_TELEPORT_BIT;
	r->ct = ent->r.contents;
	r->so = ent->s.solid;
	r->lk = ent->r.linked ? 1 : 0;
	r->fr = ent->s.frame;
	r->nul = (ent->use ? 0 : MS_NUL_USE) | (ent->touch ? 0 : MS_NUL_TOUCH)
		| (ent->targetname ? 0 : MS_NUL_TARGETNAME) | (ent->target ? 0 : MS_NUL_TARGET);
	if (ent->think && ent->nextthink > level.time && (!ent->use || !ent->touch))
	{
		// a use / touch taken away while a think is pending comes back by itself (a func_usable ALWAYS_ON with its
		// "wait", a health or ammo dispenser while it gives): not taken away for good; usable as the map has it
		r->nul &= ~(MS_NUL_USE | MS_NUL_TOUCH);
		r->sv |= MS_SV_USEWAITS;
	}
	if (ent->think == RespawnItem && ent->nextthink > level.time)
	{
		r->pk = MS_PEND_RESPAWN;
	}
	else if (ent->think == Think_Target_Delay && ent->nextthink > level.time)
	{
		r->pk = MS_PEND_DELAY;
	}
	else if (ent->think == NPC_Spawn_Go && ent->nextthink > level.time)
	{
		r->pk = MS_PEND_NPC;
	}
	else if (ent->think == NPC_ShySpawn && ent->nextthink > level.time)
	{
		r->pk = MS_PEND_NPCSHY;
	}
	else if (ent->think == G_VehicleSpawn && ent->nextthink > level.time)
	{
		r->pk = MS_PEND_VEHICLE;
	}
	else if (G_MissionBBrushDying(ent))
	{
		r->pk = MS_PEND_BBRUSH;
	}
	else if (ent->think == func_wall_comes && ent->nextthink > level.time)
	{
		r->pk = MS_PEND_WALL;
	}
	if (r->pk)
	{
		r->pr = ent->nextthink - level.time;
	}
	vec3_t o = { 0 }, a = { 0 };
	if (MS_Rest(&ent->s.pos, ent->r.currentOrigin, o) && MS_Rest(&ent->s.apos, ent->r.currentAngles, a))
	{
		r->posOk = 1;
		VectorCopy(o, r->o);
		VectorCopy(a, r->a);
	}
	if (MS_ClassIs(ent, "misc_model_breakable") && ent->sound1to2 && ent->sound1to2 != ent->sound2to1
		&& ent->s.modelIndex == ent->sound1to2 && !MS_Broken(ent))
	{
		r->mi = 2;
	}
}

/*
-------------------------
the NPCs: whose they are
-------------------------
*/

// NPC_spawn.c NPC_Spawn_Do: a spawner of the map spawned this NPC
void G_MissionStateNPCSpawned(const gentity_t* spawner, gentity_t* npc)
{
	MS_LevelCheck();
	const int idx = spawner->missionSpawnIndex;
	if (idx < 1 || idx > MS_MAX_SPAWN)
	{
		return;
	}
	ms_spawned[idx]++;
	npc->missionSpawner = idx | (spawner->use ? 0 : MS_SPAWNER_LAST);
	ms_lastSpawned = npc;
}

// NPC_spawn.c NPC_Spawn_Do: qtrue if this spawn is one the map's start did before the checkpoint already (a start
// script or an auto-spawner of a map start that went back to a checkpoint): its NPC is there (or dead) already
qboolean G_MissionStateSpawnBlocked(const gentity_t* spawner)
{
	MS_LevelCheck();
	const int idx = spawner->missionSpawnIndex;
	if (ms_recreating || !ms_restored || idx < 1 || idx > MS_MAX_SPAWN || level.time - level.startTime >= MS_SETTLE_TIME
		|| ms_block[idx] <= 0)
	{
		return qfalse;
	}
	ms_block[idx]--;
	ms_blocked++;
	return qtrue;
}

// an NPC that counts (alive or beginning, from a spawner of the map)
static qboolean MS_LiveNPC(const gentity_t* ent)
{
	const int sp = ent->missionSpawner & ~MS_SPAWNER_LAST;
	return ent->inuse && ent->client && ent->NPC && sp > 0 && sp <= ms_spawnCount && ms_isSpawner[sp]
		&& (ent->health > 0 || ent->think == NPC_Begin) ? qtrue : qfalse;
}

/*
-------------------------
writing it (a checkpoint)
-------------------------
*/

static char ms_out[65536];
static int ms_outLen;

static void MS_Out(const fileHandle_t f, const char* text)
{
	const int len = strlen(text);
	if (ms_outLen + len >= (int)sizeof ms_out)
	{
		trap->FS_Write(ms_out, ms_outLen, f);
		ms_outLen = 0;
	}
	memcpy(ms_out + ms_outLen, text, len);
	ms_outLen += len;
}

static void MS_OutQuoted(const fileHandle_t f, const char* text)
{
	char buf[MAX_STRING_CHARS] = { 0 };
	int n = 0;
	for (; *text && n < (int)sizeof buf - 1; text++)
	{
		buf[n++] = *text == '"' || *text == '\n' || *text == '\r' ? '\'' : *text;
	}
	buf[n] = 0;
	MS_Out(f, va(" \"%s\"", buf));
}

// a targetname / target other than the map's (a script's SET_TARGETNAME / SET_TARGET)
static qboolean MS_Renamed(const char* now, const char* map)
{
	return now && now[0] && (!map || Q_stricmp(now, map)) ? qtrue : qfalse;
}

// the state file of this checkpoint; its id (0: not written)
static int MS_Write(const char* campaign)
{
	static gentity_t* byIndex[MS_MAX_SPAWN + 1];
	char mapname[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;
	int id = ((rand() & 0x7fff) << 15 ^ (rand() & 0x7fff)) ^ level.time;
	int present = 0, gone = 0, n = 0, npcs = 0;

	if (id <= 0)
	{
		id = 1;
	}
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	trap->FS_Open(va("missions/%s.state", campaign), &f, FS_WRITE);
	if (!f)
	{
		Com_Printf(S_COLOR_YELLOW "Missions: could not write missions/%s.state\n", campaign);
		return 0;
	}
	ms_outLen = 0;
	MS_Out(f, va("state %i\nmap %s\nversion %i\nents %i %u\ntime %i\n", id, mapname, MS_VERSION, ms_spawnCount,
		ms_spawnHash, level.time - level.startTime));
	MS_Out(f, va("light %i\n", level.scriptPlayerLight ? 1 : 0)); // (2026-12-22; an older build skips the line)
	if (level.missionGravitySet)
	{
		MS_Out(f, va("gravity %.1f\n", level.missionGravity)); // (2026-12-23: target_gravity_change, doom_shields)
	}

	MS_Entities(byIndex);
	for (int i = 1; i <= ms_spawnCount && i <= MS_MAX_SPAWN; i++)
	{
		const gentity_t* ent = byIndex[i];
		msRec_t r;

		if (ent && MS_Going(ent))
		{
			ent = NULL;
		}
		if (!ent)
		{
			if (ms_startSet[i])
			{
				// gone since the map's start
				MS_Out(f, n ? va(" %i", i) : va("g %i", i));
				if (++n == 32)
				{
					MS_Out(f, "\n");
					n = 0;
				}
				gone++;
			}
			continue;
		}
		if (n)
		{
			MS_Out(f, "\n");
			n = 0;
		}
		MS_Record(ent, &r);
		MS_Out(f, va("e %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %.2f %.2f %.2f %.2f %.2f %.2f %i\n", i, r.fl,
			r.sf, r.cnt, r.hp, r.td, r.ms, r.sv, r.ef, r.ct, r.so, r.lk, r.fr, r.nul, r.pk, r.pr, r.posOk, r.o[0], r.o[1],
			r.o[2], r.a[0], r.a[1], r.a[2], r.mi));
		present++;
	}
	if (n)
	{
		MS_Out(f, "\n");
	}

	// the NPC spawners: there or not, how many they spawned (in the map's start)
	for (int i = 1; i <= ms_spawnCount && i <= MS_MAX_SPAWN; i++)
	{
		const gentity_t* ent = byIndex[i];
		const int there = ent && !MS_Going(ent) ? 1 : 0;
		if (ms_isSpawner[i] && (there || ms_spawned[i] || ms_startSpawned[i]))
		{
			MS_Out(f, va("s %i %i %i %i\n", i, there, ms_spawned[i], ms_startSpawned[i]));
		}
	}

	// targetnames / targets a script gave
	for (int i = 1; i <= ms_spawnCount && i <= MS_MAX_SPAWN; i++)
	{
		const gentity_t* ent = byIndex[i];
		if (!ent || MS_Going(ent))
		{
			continue;
		}
		if (MS_Renamed(ent->targetname, ms_spawnName[i]))
		{
			MS_Out(f, va("tn %i", i));
			MS_OutQuoted(f, ent->targetname);
			MS_Out(f, "\n");
		}
		if (MS_Renamed(ent->target, ms_spawnTarget[i]))
		{
			MS_Out(f, va("tg %i", i));
			MS_OutQuoted(f, ent->target);
			MS_Out(f, "\n");
		}
	}

	// the NPCs alive
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (!MS_LiveNPC(ent))
		{
			continue;
		}
		const gentity_t* leader = ent->client->leader;
		const int begun = ent->think != NPC_Begin;
		MS_Out(f, va("n %i %i %.1f %.1f %.1f %.1f %i %i %i %i %i %i %i %i %i\n", ent->missionSpawner & ~MS_SPAWNER_LAST,
			ent->missionSpawner & MS_SPAWNER_LAST ? 1 : 0, ent->r.currentOrigin[0], ent->r.currentOrigin[1],
			ent->r.currentOrigin[2], ent->client->ps.viewangles[YAW], begun ? ent->health : 0,
			begun ? ent->client->ps.stats[STAT_MAX_HEALTH] : 0, ent->client->playerTeam, ent->client->enemyTeam,
			ent->NPC->behaviorState, ent->NPC->defaultBehavior,
			leader && leader->inuse && leader->s.number < MAX_CLIENTS ? 1 : 0, ent->NPC->scriptFlags,
			ent->flags & MS_NPC_FLAGS));
		// down or revived before (2026-12-23): its own line, programs from before skip it. Without it who lay there came
		// back on his feet with his 1 health and FL_NOTARGET
		const int down = G_MissionIsDowned(i) ? 1 : 0, revives = G_MissionDownRevives(i);
		if (begun && (down || revives))
		{
			MS_Out(f, va("nd %i %i %i\n", npcs, down, revives));
		}
		npcs++;
	}

	const int numVars = G_MissionVarCount();
	int vars = 0;
	for (int i = 0; i < numVars; i++)
	{
		const char* name = NULL;
		const char* data = NULL;
		if (G_MissionVarGet(i, &name, &data) && name[0])
		{
			MS_Out(f, "v");
			MS_OutQuoted(f, name);
			MS_OutQuoted(f, data);
			MS_Out(f, "\n");
			vars++;
		}
	}
	MS_Out(f, "end\n");
	trap->FS_Write(ms_out, ms_outLen, f);
	trap->FS_Close(f);
	if (developer.integer)
	{
		Com_Printf("Missions: checkpoint state written (missions/%s.state: %i entities, %i gone, %i NPCs, %i variables)\n",
			campaign, present, gone, npcs, vars);
	}
	return id;
}

// g_target.c G_MissionCheckpointReached: qtrue if the checkpoint is saved a little later, with the map's state
qboolean G_MissionStateDefer(const vec3_t spot, const float yaw)
{
	MS_LevelCheck();
	if (!g_missionCheckpointState.integer || level.gametype != GT_SINGLE_PLAYER)
	{
		return qfalse;
	}
	ms_pending = qtrue;
	VectorCopy(spot, ms_pendingSpot);
	ms_pendingYaw = yaw;
	ms_pendingSince = level.time;
	ms_pendingTime = level.time + MS_WRITE_DELAY;
	if (ms_pendingTime < level.startTime + MS_SETTLE_TIME + FRAMETIME)
	{
		ms_pendingTime = level.startTime + MS_SETTLE_TIME + FRAMETIME; // (what the map's start was is known then)
	}
	return qtrue;
}

// g_target.c: the checkpoint waiting now is not taken before that many ms have passed
void G_MissionStateWait(const int msec)
{
	if (ms_pending && ms_pendingTime < level.time + msec)
	{
		ms_pendingTime = level.time + msec;
	}
}

// g_ICARUScb.c G_MissionRespawnThink: a script has put the lead somewhere else while a checkpoint is still waiting
void G_MissionStateSpotMoved(const vec3_t spot, const float yaw)
{
	if (ms_pending)
	{
		VectorCopy(spot, ms_pendingSpot);
		ms_pendingYaw = yaw;
	}
}

// g_target.c G_MissionLevelChange: the next map's save is newer than a checkpoint still waiting
void G_MissionStateCancel(void)
{
	ms_pending = qfalse;
}

/*
-------------------------
reading it (a map start that goes back to the checkpoint)
-------------------------
*/

static int MS_Int(const char** p)
{
	return atoi(COM_ParseExt(p, qfalse));
}

static float MS_Float(const char** p)
{
	return atof(COM_ParseExt(p, qfalse));
}

static qboolean MS_IndexOk(const int i)
{
	return i >= 1 && i <= ms_spawnCount && i <= MS_MAX_SPAWN ? qtrue : qfalse;
}

// read and check the state file; NULL if it fits, else why not
static const char* MS_Read(const char* campaign, const int id)
{
	char mapname[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;
	int fileId = -1, version = 0, count = -1;
	unsigned int hash = 0;
	qboolean ended = qfalse;

	const int len = trap->FS_Open(va("missions/%s.state", campaign), &f, FS_READ);
	if (!f)
	{
		return "no state file";
	}
	if (len <= 0 || len > MS_FILE_MAXSIZE)
	{
		trap->FS_Close(f);
		return "state file empty or too big";
	}
	trap->FS_Read(ms_file, len, f);
	ms_file[len] = 0;
	trap->FS_Close(f);

	memset(ms_rec, 0, sizeof ms_rec);
	memset(ms_npcsOf, 0, sizeof ms_npcsOf);
	ms_numVars = 0;
	ms_light = -1;
	ms_numNpcs = 0;
	ms_numNames = 0;
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	const char* p = ms_file;
	while (1)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			break;
		}
		if (!Q_stricmp(token, "state"))
		{
			fileId = MS_Int(&p);
		}
		else if (!Q_stricmp(token, "map"))
		{
			if (Q_stricmp(COM_ParseExt(&p, qfalse), mapname))
			{
				return "state of another map";
			}
		}
		else if (!Q_stricmp(token, "light"))
		{
			ms_light = MS_Int(&p);
		}
		else if (!Q_stricmp(token, "gravity"))
		{
			ms_gravity = MS_Float(&p);
			ms_gravitySet = qtrue;
		}
		else if (!Q_stricmp(token, "version"))
		{
			version = MS_Int(&p);
		}
		else if (!Q_stricmp(token, "ents"))
		{
			count = MS_Int(&p);
			hash = strtoul(COM_ParseExt(&p, qfalse), NULL, 10);
		}
		else if (!Q_stricmp(token, "e"))
		{
			const int i = MS_Int(&p);
			if (!MS_IndexOk(i))
			{
				return "entity index out of range";
			}
			msRec_t* r = &ms_rec[i];
			r->present = qtrue;
			r->fl = MS_Int(&p);
			r->sf = MS_Int(&p);
			r->cnt = MS_Int(&p);
			r->hp = MS_Int(&p);
			r->td = MS_Int(&p);
			r->ms = MS_Int(&p);
			r->sv = MS_Int(&p);
			r->ef = MS_Int(&p);
			r->ct = MS_Int(&p);
			r->so = MS_Int(&p);
			r->lk = MS_Int(&p);
			r->fr = MS_Int(&p);
			r->nul = MS_Int(&p);
			r->pk = MS_Int(&p);
			r->pr = MS_Int(&p);
			r->posOk = MS_Int(&p);
			for (int k = 0; k < 3; k++)
			{
				r->o[k] = MS_Float(&p);
			}
			for (int k = 0; k < 3; k++)
			{
				r->a[k] = MS_Float(&p);
			}
			if (version >= 2)
			{
				r->mi = MS_Int(&p);
			}
			else
			{
				r->sv &= MS_SV_NOCLIENT | MS_SV_USEWAITS;
				r->sv |= MS_SV_USEWAITS; // (version 1 had no usable: left as the map has it)
			}
		}
		else if (!Q_stricmp(token, "g"))
		{
			while ((token = COM_ParseExt(&p, qfalse))[0])
			{
				const int i = atoi(token);
				if (!MS_IndexOk(i))
				{
					return "entity index out of range";
				}
				ms_rec[i].present = qfalse;
				ms_rec[i].gone = qtrue;
			}
		}
		else if (!Q_stricmp(token, "s"))
		{
			const int i = MS_Int(&p);
			if (!MS_IndexOk(i) || !ms_isSpawner[i])
			{
				return "spawner index does not fit";
			}
			ms_rec[i].sp = 1;
			ms_rec[i].spPresent = MS_Int(&p);
			ms_rec[i].spawned = MS_Int(&p);
			ms_rec[i].startSpawned = MS_Int(&p);
		}
		else if (!Q_stricmp(token, "tn") || !Q_stricmp(token, "tg"))
		{
			const qboolean target = !Q_stricmp(token, "tg") ? qtrue : qfalse;
			const int i = MS_Int(&p);
			if (!MS_IndexOk(i))
			{
				return "entity index out of range";
			}
			if (ms_numNames < MS_MAX_NAMES)
			{
				ms_names[ms_numNames].idx = i;
				ms_names[ms_numNames].target = target;
				Q_strncpyz(ms_names[ms_numNames].name, COM_ParseExt(&p, qfalse), sizeof ms_names[ms_numNames].name);
				ms_numNames++;
			}
		}
		else if (!Q_stricmp(token, "n"))
		{
			const int sp = MS_Int(&p);
			if (!MS_IndexOk(sp) || !ms_isSpawner[sp])
			{
				return "NPC spawner index does not fit";
			}
			if (ms_numNpcs < MS_MAX_NPCS)
			{
				msNpc_t* npc = &ms_npcs[ms_numNpcs++];
				npc->sp = sp;
				npc->last = MS_Int(&p);
				for (int k = 0; k < 3; k++)
				{
					npc->o[k] = MS_Float(&p);
				}
				npc->yaw = MS_Float(&p);
				npc->hp = MS_Int(&p);
				npc->maxhp = MS_Int(&p);
				npc->pteam = MS_Int(&p);
				npc->eteam = MS_Int(&p);
				npc->bs = MS_Int(&p);
				npc->dbs = MS_Int(&p);
				npc->lp = MS_Int(&p);
				npc->scf = MS_Int(&p);
				npc->fl = MS_Int(&p);
				npc->down = npc->revives = 0;
				ms_npcsOf[sp]++;
			}
		}
		else if (!Q_stricmp(token, "nd"))
		{
			const int k = MS_Int(&p);
			if (k >= 0 && k < ms_numNpcs)
			{
				ms_npcs[k].down = MS_Int(&p);
				ms_npcs[k].revives = MS_Int(&p);
			}
		}
		else if (!Q_stricmp(token, "v"))
		{
			if (ms_numVars < MS_MAX_VARS)
			{
				Q_strncpyz(ms_vars[ms_numVars].name, COM_ParseExt(&p, qfalse), sizeof ms_vars[ms_numVars].name);
				Q_strncpyz(ms_vars[ms_numVars].data, COM_ParseExt(&p, qfalse), sizeof ms_vars[ms_numVars].data);
				ms_numVars++;
			}
		}
		else if (!Q_stricmp(token, "end"))
		{
			ended = qtrue;
			break;
		}
		SkipRestOfLine(&p);
	}
	if (fileId != id)
	{
		return "state of another checkpoint";
	}
	if (version < 1 || version > MS_VERSION)
	{
		return va("state version %i", version);
	}
	if (count != ms_spawnCount || hash != ms_spawnHash)
	{
		return va("the map's entities differ (%i / %i)", count, ms_spawnCount);
	}
	if (!ended)
	{
		return "state file cut short";
	}
	ms_fileVersion = version;
	return NULL;
}

/*
-------------------------
putting it back
-------------------------
*/

// func_usable / func_wall (not START_OFF) open their area portal when they go and shut it when they come back
static qboolean MS_PortalToggles(const gentity_t* ent)
{
	return (MS_ClassIs(ent, "func_usable") || MS_ClassIs(ent, "func_wall")) && !(ent->spawnflags & 1) ? qtrue : qfalse;
}

// broken or dead at the checkpoint and still standing: as their die function leaves them, without what it does
// around them (chunks, explosion, radius damage, targets, death script); qtrue if anything changed
static qboolean MS_ApplyDead(gentity_t* ent, const msRec_t* r)
{
	if (ms_fileVersion < 2)
	{
		return qfalse;
	}
	if (r->sv & MS_SV_BROKEN && ent->die == (msDie_t)misc_model_breakable_die)
	{
		// misc_model_breakable / misc_exploding_crate (misc_model_breakable_die): its damaged model ("_d1")
		ent->s.frame = 0;
		ent->r.svFlags &= ~SVF_ANIMATING;
		ent->health = 0;
		ent->pain = NULL;
		ent->die = NULL;
		ent->takedamage = qfalse;
		ent->think = NULL;
		ent->nextthink = -1;
		ent->s.modelIndex = ent->s.model_index2;
		if (ent->r.linked)
		{
			trap->LinkEntity((sharedEntity_t*)ent);
		}
		return qtrue;
	}
	if (r->hp <= 0 && !r->td && ent->die == (msDie_t)turretG2_die)
	{
		// misc_turret(G2) (turretG2_die): dead, its damaged model; it does not fire any more (turretG2_base_think)
		ent->use = NULL;
		ent->die = NULL;
		ent->pain = NULL;
		ent->takedamage = qfalse;
		ent->s.health = ent->health = 0;
		ent->s.loopSound = 0;
		ent->s.shouldtarget = qfalse;
		ent->s.weapon = 0;
		if (ent->s.eFlags & EF_SHADER_ANIM)
		{
			ent->s.frame = 1;
		}
		if (ent->s.model_index2)
		{
			turretG2_set_models(ent, qtrue);
		}
		VectorCopy(ent->r.currentAngles, ent->s.apos.trBase);
		VectorClear(ent->s.apos.trDelta);
		if (ent->spawnflags & 4 && !ent->genericValue5)
		{
			// CANRESPAWN: it comes back after its "count" as when it was killed (turretG2_base_think, turretG2_respawn)
			ent->genericValue5 = level.time + ent->count;
		}
		return qtrue;
	}
	return qfalse;
}

// put one entity back as it was; qtrue if anything changed. settle: the second time (MS_SETTLE_TIME)
static qboolean MS_ApplyEntity(gentity_t* ent, const msRec_t* r, const qboolean settle)
{
	qboolean changed = qfalse;

	if (ent->s.eType == ET_ITEM && !settle)
	{
		return qfalse; // (an item finishes its spawn a few frames in: it is set at the second time)
	}
	if (settle && r->cnt > 0 && ent->count < r->cnt && MS_ClassIs(ent, "target_scriptrunner"))
	{
		// used since the load (kejim_post: the guards back attack at once and use "run_anger_shuttle"): its script
		// has run - not set back to run once more
		return qfalse;
	}

	// taken away
	if (r->nul & MS_NUL_USE && ent->use)
	{
		ent->use = 0;
		changed = qtrue;
	}
	if (r->nul & MS_NUL_TOUCH && ent->touch)
	{
		ent->touch = 0;
		changed = qtrue;
	}
	if (r->nul & MS_NUL_TARGETNAME && ent->targetname)
	{
		ent->targetname = NULL;
		changed = qtrue;
	}
	if (r->nul & MS_NUL_TARGET && ent->target)
	{
		ent->target = NULL;
		changed = qtrue;
	}

	// active or not, flags, count, health
	if ((ent->flags & FL_INACTIVE ? 1 : 0) != r->fl)
	{
		ent->flags = r->fl ? ent->flags | FL_INACTIVE : ent->flags & ~FL_INACTIVE;
		if (ent->s.eType == ET_PUSH_TRIGGER)
		{
			trigger_push_net(ent);
		}
		changed = qtrue;
	}
	if (ent->spawnflags != r->sf)
	{
		ent->spawnflags = r->sf;
		changed = qtrue;
	}
	if (ent->count != r->cnt)
	{
		ent->count = r->cnt;
		changed = qtrue;
	}
	if (ent->health != r->hp || (ent->takedamage ? 1 : 0) != r->td)
	{
		// (one that was hit and stands: its health of then, and it still breaks - its pain / die are as spawned)
		ent->health = r->hp;
		ent->takedamage = r->td ? qtrue : qfalse;
		if (!ent->client && ent->maxHealth > 0)
		{
			G_ScaleNetHealth(ent);
		}
		changed = qtrue;
	}
	if (ent->s.eType == ET_MOVER && ent->s.frame != r->fr)
	{
		ent->s.frame = r->fr;
		changed = qtrue;
	}

	// shown or hidden, usable or not, solid or not
	const int sv = ent->r.svFlags & SVF_NOCLIENT ? 1 : 0;
	const int rsv = r->sv & MS_SV_NOCLIENT ? 1 : 0;
	const qboolean portal = MS_PortalToggles(ent);
	if (sv != rsv && portal && rsv)
	{
		trap->AdjustAreaPortalState((sharedEntity_t*)ent, qtrue); // (going: before its contents go, as func_usable_use)
	}
	if (sv != rsv)
	{
		ent->r.svFlags = rsv ? ent->r.svFlags | SVF_NOCLIENT : ent->r.svFlags & ~SVF_NOCLIENT;
		changed = qtrue;
	}
	if (!(r->sv & MS_SV_USEWAITS) && (ent->r.svFlags & SVF_PLAYER_USABLE ? 1 : 0) != (r->sv & MS_SV_USABLE ? 1 : 0))
	{
		ent->r.svFlags = r->sv & MS_SV_USABLE ? ent->r.svFlags | SVF_PLAYER_USABLE : ent->r.svFlags & ~SVF_PLAYER_USABLE;
		changed = qtrue;
	}
	if ((ent->s.eFlags & ~EF_TELEPORT_BIT) != r->ef)
	{
		ent->s.eFlags = r->ef | (ent->s.eFlags & EF_TELEPORT_BIT);
		changed = qtrue;
	}
	if (ent->r.contents != r->ct || ent->s.solid != r->so)
	{
		ent->r.contents = r->ct;
		ent->s.solid = r->so;
		changed = qtrue;
	}
	if (r->lk && !ent->r.linked)
	{
		trap->LinkEntity((sharedEntity_t*)ent);
		changed = qtrue;
	}
	else if (!r->lk && ent->r.linked)
	{
		trap->UnlinkEntity((sharedEntity_t*)ent);
		changed = qtrue;
	}
	else if (changed && ent->r.linked)
	{
		trap->LinkEntity((sharedEntity_t*)ent); // (contents changed)
	}
	if (sv != rsv && portal && !rsv)
	{
		trap->AdjustAreaPortalState((sharedEntity_t*)ent, qfalse); // (back: as func_wait_return_solid)
	}

	// broken / dead and standing; a misc_model_breakable's use model (spawnflags 32: used, it shows the other one)
	if (MS_ApplyDead(ent, r))
	{
		changed = qtrue;
	}
	if (ms_fileVersion >= 2 && MS_ClassIs(ent, "misc_model_breakable") && ent->sound1to2
		&& ent->sound1to2 != ent->sound2to1 && !MS_Broken(ent))
	{
		const int want = r->mi == 2 ? ent->sound1to2 : ent->sound2to1;
		if (ent->s.modelIndex != want)
		{
			ent->s.modelIndex = want;
			changed = qtrue;
		}
	}

	// doors open or shut (g_mover.c: the team, its area portal)
	if (MS_ClassIs(ent, "func_door") && !(ent->flags & FL_TEAMSLAVE) && ent->moverState != r->ms)
	{
		const int before = ent->moverState;
		G_MissionDoorRestore(ent, r->ms);
		changed |= ent->moverState != before ? qtrue : qfalse;
	}

	// a brush a script moved
	if (r->posOk && MS_ScriptMover(ent))
	{
		vec3_t o = { 0 }, a = { 0 };
		if (MS_Rest(&ent->s.pos, ent->r.currentOrigin, o) && Distance(o, r->o) > 0.5f)
		{
			vec3_t to = { 0 };
			VectorCopy(r->o, to);
			G_SetOrigin(ent, to);
			if (r->ms == MOVER_POS1 || r->ms == MOVER_POS2)
			{
				ent->moverState = r->ms;
			}
			changed = qtrue;
		}
		if (MS_Rest(&ent->s.apos, ent->r.currentAngles, a) && Distance(a, r->a) > 0.5f)
		{
			vec3_t to = { 0 };
			VectorCopy(r->a, to);
			G_SetAngles(ent, to);
			ent->s.apos.trType = TR_STATIONARY;
			ent->s.apos.trTime = 0;
			ent->s.apos.trDuration = 0;
			VectorClear(ent->s.apos.trDelta);
			changed = qtrue;
		}
		if (changed && ent->r.linked)
		{
			trap->LinkEntity((sharedEntity_t*)ent);
		}
	}

	// pending: an item's respawn (the second time, the item's spawn is done); the others the first time
	const int pr = r->pr > FRAMETIME ? r->pr : FRAMETIME;
	if (r->pk == MS_PEND_RESPAWN && settle && ent->think != RespawnItem)
	{
		ent->think = RespawnItem;
		ent->nextthink = level.time + pr;
		changed = qtrue;
	}
	else if (r->pk == MS_PEND_DELAY && !settle && ent->think != Think_Target_Delay)
	{
		ent->think = Think_Target_Delay;
		ent->nextthink = level.time + pr;
		ent->activator = ent;
		changed = qtrue;
	}
	else if ((r->pk == MS_PEND_NPC || r->pk == MS_PEND_NPCSHY || r->pk == MS_PEND_VEHICLE) && !settle
		&& ms_fileVersion >= 2)
	{
		ent->think = r->pk == MS_PEND_NPC ? NPC_Spawn_Go : r->pk == MS_PEND_NPCSHY ? NPC_ShySpawn : G_VehicleSpawn;
		ent->nextthink = level.time + pr;
		changed = qtrue;
	}
	else if (r->pk == MS_PEND_BBRUSH && !settle && ms_fileVersion >= 2)
	{
		G_MissionBBrushResume(ent, pr);
		changed = qtrue;
	}
	else if (r->pk == MS_PEND_WALL && MS_ClassIs(ent, "func_wall") && ent->count && !ent->r.contents)
	{
		ent->think = func_wall_comes; // (both times: the second one takes away again what came after the first)
		ent->nextthink = level.time + pr;
		changed = qtrue;
	}
	return changed;
}

// what goes away again: breakables open their area portal as they do when they break
static void MS_Remove(gentity_t* ent)
{
	if (MS_ClassIs(ent, "func_breakable") || MS_ClassIs(ent, "func_glass"))
	{
		trap->AdjustAreaPortalState((sharedEntity_t*)ent, qtrue);
	}
	G_FreeEntity(ent);
}

static void MS_ApplyVars(void)
{
	for (int i = 0; i < ms_numVars; i++)
	{
		G_MissionVarSet(ms_vars[i].name, ms_vars[i].data);
	}
	if (ms_light >= 0)
	{
		level.scriptPlayerLight = ms_light ? qtrue : qfalse;
	}
	if (ms_gravitySet)
	{
		level.missionGravitySet = qtrue;
		level.missionGravity = ms_gravity;
	}
}

// targetnames / targets a script gave
static int MS_ApplyNames(gentity_t** byIndex)
{
	int changed = 0;
	for (int i = 0; i < ms_numNames; i++)
	{
		gentity_t* ent = byIndex[ms_names[i].idx];
		if (!ent || !ent->inuse)
		{
			continue;
		}
		char** field = ms_names[i].target ? &ent->target : &ent->targetname;
		if (!*field || Q_stricmp(*field, ms_names[i].name))
		{
			*field = G_NewString(ms_names[i].name);
			changed++;
		}
	}
	return changed;
}

// what a pass put back, by class (for the console line)
#define MS_MAX_TALLY	16
static struct
{
	const char* cls;
	int n;
} ms_tally[MS_MAX_TALLY];
static int ms_numTally;

static void MS_Tally(const gentity_t* ent)
{
	const char* cls = ent->classname ? ent->classname : "?";
	int i;
	for (i = 0; i < ms_numTally; i++)
	{
		if (!Q_stricmp(ms_tally[i].cls, cls))
		{
			break;
		}
	}
	if (i == ms_numTally)
	{
		if (ms_numTally == MS_MAX_TALLY)
		{
			return;
		}
		ms_tally[ms_numTally].cls = cls;
		ms_tally[ms_numTally].n = 0;
		ms_numTally++;
	}
	ms_tally[i].n++;
}

static const char* MS_TallyText(void)
{
	static char text[512];
	text[0] = 0;
	for (int i = 0; i < ms_numTally; i++)
	{
		Q_strcat(text, sizeof text, va("%s%s %i", i ? ", " : "", ms_tally[i].cls, ms_tally[i].n));
	}
	return text;
}

// an NPC spawner, the first time: as at the checkpoint (spent: gone, after its NPCs came back from it)
static void MS_ApplySpawner(gentity_t* ent, const int i, int* gone, int* changed)
{
	const msRec_t* r = &ms_rec[i];

	if (r->present)
	{
		if (MS_ApplyEntity(ent, r, qfalse))
		{
			MS_Tally(ent);
			(*changed)++;
		}
		ms_block[i] = r->startSpawned;
		return;
	}
	if (!r->gone && !(r->sp && !r->spPresent))
	{
		return; // (not one the checkpoint knew: as the map has it)
	}
	if (r->gone)
	{
		ms_startSet[i] = 1;
	}
	MS_Tally(ent);
	(*gone)++;
	if (ms_npcsOf[i] > 0)
	{
		// its NPCs come back from it (MS_Recreate), then it goes: nothing uses it until then
		ent->use = 0;
		ent->think = 0;
		ent->nextthink = 0;
		ms_freeAfter[i] = 1;
		return;
	}
	MS_Remove(ent);
}

// the whole state over the map; settle: the second time
static void MS_Apply(const qboolean settle, int* goneOut, int* changedOut)
{
	static gentity_t* byIndex[MS_MAX_SPAWN + 1];
	int gone = 0, changed = 0;

	ms_numTally = 0;
	MS_Entities(byIndex);
	for (int i = 1; i <= ms_spawnCount && i <= MS_MAX_SPAWN; i++)
	{
		gentity_t* ent = byIndex[i];
		const msRec_t* r = &ms_rec[i];

		if (!ent || MS_Skipped(ent))
		{
			continue;
		}
		if (ms_fileVersion >= 2 && ms_isSpawner[i])
		{
			if (!settle)
			{
				MS_ApplySpawner(ent, i, &gone, &changed);
			}
			continue; // (the second time not: what they spawned since is theirs)
		}
		if (!r->present)
		{
			if (r->gone)
			{
				ms_startSet[i] = 1; // (there at the start of the checkpoint's map: gone from then on)
				MS_Tally(ent);
				MS_Remove(ent);
				gone++;
			}
			continue;
		}
		if (MS_ApplyEntity(ent, r, settle))
		{
			MS_Tally(ent);
			changed++;
		}
	}
	if (ms_fileVersion >= 2)
	{
		MS_Entities(byIndex);
		changed += MS_ApplyNames(byIndex);
	}
	MS_ApplyVars();
	*goneOut = gone;
	*changedOut = changed;
}

/*
-------------------------
the NPCs back
-------------------------
*/

// the nearest player in the game (a follower's leader)
static gentity_t* MS_NearestPlayer(const vec3_t org)
{
	gentity_t* best = NULL;
	float bestDist = 0;
	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* pl = &g_entities[i];
		if (!pl->inuse || !pl->client || pl->client->pers.connected != CON_CONNECTED
			|| pl->client->sess.sessionTeam == TEAM_SPECTATOR || pl->health <= 0)
		{
			continue;
		}
		const float dist = DistanceSquared(pl->r.currentOrigin, org);
		if (!best || dist < bestDist)
		{
			best = pl;
			bestDist = dist;
		}
	}
	return best;
}

// what an NPC does without a script, that it can do again
static qboolean MS_BehaviorKept(const int bs)
{
	switch (bs)
	{
	case BS_DEFAULT:
	case BS_FOLLOW_LEADER:
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_SEARCH:
	case BS_WANDER:
		return qtrue;
	default:
		return qfalse;
	}
}

// begun as BS_CINEMATIC only by its spawner's CINEMATIC flag (32, SFB_CINEMATIC: NPC_SetMiscDefaultData), no script of
// its own, none running on it: the script that let it go ran before the checkpoint (t3_stamp: the intro's "beast"
// BS_DEFAULT); without its behaviour of then it stands there for good (DH 2026-12-12)
static qboolean MS_CinematicByFlag(const gentity_t* ent, const int hpThen)
{
	return hpThen > 0 && ent->NPC->behaviorState == BS_CINEMATIC && (ent->spawnflags & 32)
		&& !VALIDSTRING(ent->behaviorSet[BSET_SPAWN]) && !trap->ICARUS_IsRunning(ent->s.number) ? qtrue : qfalse;
}

// each NPC of the state from its spawner, where it stood (MS_RECREATE_TIME); the spent spawners go then
static void MS_Recreate(void)
{
	static gentity_t* byIndex[MS_MAX_SPAWN + 1];
	int back = 0, notBack = 0;

	MS_Entities(byIndex);
	for (int k = 0; k < ms_numNpcs; k++)
	{
		const msNpc_t* n = &ms_npcs[k];
		gentity_t* sp = byIndex[n->sp];
		if (!sp || !sp->inuse || sp->missionSpawnIndex != n->sp)
		{
			notBack++;
			continue;
		}

		// the spawner where the NPC stood, for good (count -1: it is not spent by it, nor removed, nor fires)
		vec3_t org = { 0 }, cur = { 0 }, ang = { 0 }, base = { 0 };
		VectorCopy(sp->s.origin, org);
		VectorCopy(sp->r.currentOrigin, cur);
		VectorCopy(sp->s.angles, ang);
		VectorCopy(sp->s.pos.trBase, base);
		const int count = sp->count, spawnflags = sp->spawnflags, nextthink = sp->nextthink, spawned = ms_spawned[n->sp];
		const msUse_t use = sp->use;
		void (*think)(gentity_t * self) = sp->think;
		char* closetarget = sp->closetarget;

		VectorCopy(n->o, sp->s.origin);
		VectorCopy(n->o, sp->r.currentOrigin);
		VectorSet(sp->s.angles, 0, n->yaw, 0);
		sp->count = -1;
		if (!sp->use)
		{
			sp->use = (msUse_t)NPC_Spawn;
		}
		sp->spawnflags &= ~4096; // (no "safe spawn" wait: it stood there)
		ms_recreating = qtrue;
		ms_lastSpawned = NULL;
		if (MS_ClassIs(sp, "NPC_Vehicle"))
		{
			G_VehicleSpawn(sp);
		}
		else
		{
			NPC_Spawn_Do(sp);
		}
		ms_recreating = qfalse;
		gentity_t* npc = ms_lastSpawned;
		ms_lastSpawned = NULL;
		ms_spawned[n->sp] = spawned;

		if (sp->inuse && sp->missionSpawnIndex == n->sp)
		{
			VectorCopy(org, sp->s.origin);
			VectorCopy(cur, sp->r.currentOrigin);
			VectorCopy(ang, sp->s.angles);
			VectorCopy(base, sp->s.pos.trBase);
			sp->count = count;
			sp->spawnflags = spawnflags;
			sp->use = use;
			sp->think = think;
			sp->nextthink = nextthink;
		}
		if (!npc || !npc->inuse)
		{
			notBack++;
			continue;
		}
		npc->spawnflags |= spawnflags & 4096;
		if (n->last)
		{
			npc->missionSpawner |= MS_SPAWNER_LAST;
			if (closetarget)
			{
				npc->target = closetarget; // (the last one fires it when it dies, NPC_Spawn_Do)
			}
		}
		if (ms_numFix < MS_MAX_NPCS)
		{
			ms_fix[ms_numFix].num = npc->s.number;
			ms_fix[ms_numFix].npc = k;
			ms_numFix++;
		}
		back++;
	}

	// the spent spawners
	int freed = 0;
	MS_Entities(byIndex);
	for (int i = 1; i <= ms_spawnCount && i <= MS_MAX_SPAWN; i++)
	{
		if (ms_freeAfter[i] && byIndex[i])
		{
			G_FreeEntity(byIndex[i]);
			freed++;
		}
		ms_freeAfter[i] = 0;
	}
	if (developer.integer)
	{
		Com_Printf("Missions: checkpoint state: %i NPCs back%s, %i spent spawners gone, %i spawns of the map's start left "
			"out\n", back, notBack ? va(" (%i not: no spawner)", notBack) : "", freed, ms_blocked);
	}
}

// an NPC back, once it has begun (NPC_Begin): its state of then. Only once, right after its NPC_Begin: what scripts do
// with it from then on stays (a fight the map's scripts start - kejim_post: the guards back attack, "anger_shuttle"
// sends Jan along; set back to her crouching of then she did not fire). Its behaviour only from one an NPC has
// without a script (MS_BehaviorKept): one a script steers (cinematic, a walk to a goal) is left alone - not one only its
// spawner's CINEMATIC flag made cinematic (MS_CinematicByFlag).
static void MS_FixNPC(gentity_t* ent, const msNpc_t* n)
{
	if (n->hp > 0)
	{
		ent->health = n->hp;
		ent->client->ps.stats[STAT_HEALTH] = n->hp;
		if (n->maxhp > 0)
		{
			ent->client->ps.stats[STAT_MAX_HEALTH] = n->maxhp;
			ent->client->pers.maxHealth = n->maxhp;
			ent->maxHealth = n->maxhp;
		}
		G_ScaleNetHealth(ent);
	}
	ent->client->playerTeam = (npcteam_t)n->pteam;
	ent->client->enemyTeam = (npcteam_t)n->eteam;
	if (ent->NPC->teamownerIsTeam)
	{
		ent->s.teamowner = n->pteam;
	}
	ent->flags = (ent->flags & ~MS_NPC_FLAGS) | (n->fl & MS_NPC_FLAGS);
	if (n->down || n->revives)
	{
		G_MissionDownRestore(ent, n->down ? qtrue : qfalse, n->revives);
	}
	ent->NPC->scriptFlags = n->scf;
	if (n->scf & SCF_MORELIGHT)
	{// (what the client sees of it)
		ent->client->ps.eFlags |= EF_MORELIGHT;
	}
	if (ent->client->NPC_class != CLASS_VEHICLE && MS_BehaviorKept(n->bs) && MS_BehaviorKept(n->dbs)
		&& (MS_BehaviorKept(ent->NPC->behaviorState) || MS_CinematicByFlag(ent, n->hp)))
	{
		gentity_t* leader = n->lp ? MS_NearestPlayer(ent->r.currentOrigin) : NULL;
		if ((n->bs != BS_FOLLOW_LEADER && n->dbs != BS_FOLLOW_LEADER) || leader)
		{
			ent->NPC->defaultBehavior = (bState_t)n->dbs;
			ent->NPC->behaviorState = (bState_t)n->bs;
			if (leader)
			{
				ent->client->leader = leader;
			}
		}
	}
}

static void MS_FixNPCs(void)
{
	for (int k = 0; k < ms_numFix;)
	{
		gentity_t* ent = &g_entities[ms_fix[k].num];
		const msNpc_t* n = &ms_npcs[ms_fix[k].npc];
		const qboolean ours = ent->inuse && ent->client && ent->NPC
			&& (ent->missionSpawner & ~MS_SPAWNER_LAST) == n->sp ? qtrue : qfalse; // (not another one in its slot)
		if (ours && ent->think == NPC_Begin && level.time - level.startTime <= MS_RECREATE_TIME + MS_FIX_TIMEOUT)
		{
			k++; // (not begun yet: NPC_Begin waits while a player stands in its place)
			continue;
		}
		if (ours && ent->think != NPC_Begin)
		{
			MS_FixNPC(ent, n);
			ms_fixed++;
		}
		ms_fix[k] = ms_fix[--ms_numFix];
	}
	if (!ms_numFix)
	{
		if (developer.integer)
		{
			Com_Printf("Missions: checkpoint state: %i NPCs back have their state of then\n", ms_fixed);
		}
		ms_fixed = 0;
	}
}

/*
-------------------------
the map start
-------------------------
*/

// g_target.c G_MissionCheckpointLevelStart: this map start goes back to the checkpoint whose state has that id
void G_MissionStateRestore(const char* campaign, const int id)
{
	int gone = 0, changed = 0;

	MS_LevelCheck();
	ms_restoring = qfalse;
	if (!g_missionCheckpointState.integer)
	{
		return;
	}
	if (!id)
	{
		Com_Printf(S_COLOR_YELLOW "Missions: the save has no checkpoint state, the map starts fresh at the checkpoint\n");
		return;
	}
	const char* why = MS_Read(campaign, id);
	if (why)
	{
		ms_fileVersion = MS_VERSION;
		ms_numNpcs = 0;
		ms_numNames = 0;
		Com_Printf(S_COLOR_YELLOW "Missions: checkpoint state not used (%s), the map starts fresh at the checkpoint\n",
			why);
		return;
	}
	ms_restored = qtrue;
	for (int i = 1; i <= ms_spawnCount && i <= MS_MAX_SPAWN; i++)
	{
		if (ms_isSpawner[i] && ms_rec[i].sp)
		{
			ms_spawned[i] = ms_rec[i].spawned;
			ms_startSpawned[i] = ms_rec[i].startSpawned;
		}
	}
	MS_Apply(qfalse, &gone, &changed);
	ms_restoring = qtrue;
	ms_recreateDue = qtrue;
	if (developer.integer)
	{
		Com_Printf("Missions: checkpoint state restored (missions/%s.state, version %i): %i entities gone, %i set, "
			"%i variables, %i NPCs to come back (%s)\n", campaign, ms_fileVersion, gone, changed, ms_numVars, ms_numNpcs,
			MS_TallyText());
	}
}

// every frame (G_RunFrame)
void G_MissionStateThink(void)
{
	static gentity_t* byIndex[MS_MAX_SPAWN + 1];

	if (level.gametype != GT_SINGLE_PLAYER)
	{
		return;
	}
	MS_LevelCheck();
	if (ms_recreateDue && level.time - level.startTime >= MS_RECREATE_TIME)
	{
		ms_recreateDue = qfalse;
		MS_Recreate();
	}
	if (ms_numFix)
	{
		MS_FixNPCs();
	}
	if (!ms_settled && level.time - level.startTime >= MS_SETTLE_TIME)
	{
		ms_settled = qtrue;
		if (ms_restoring)
		{
			// the map's start scripts have run: the state once more over what they set up
			int gone = 0, changed = 0;
			ms_restoring = qfalse;
			MS_Apply(qtrue, &gone, &changed);
			if (developer.integer)
			{
				Com_Printf("Missions: checkpoint state settled: %i entities set again (%s)\n", changed, MS_TallyText());
			}
		}
		MS_Entities(byIndex);
		for (int i = 1; i <= ms_spawnCount && i <= MS_MAX_SPAWN; i++)
		{
			if (byIndex[i])
			{
				ms_startSet[i] = 1;
			}
			if (!ms_restored)
			{
				ms_startSpawned[i] = ms_spawned[i]; // (what the map's own start spawned)
			}
		}
	}
	if (ms_pending && level.time >= ms_pendingTime && ms_settled
		&& (!G_MissionSceneUnsettled() || level.time - ms_pendingSince >= MS_SCENE_MAX))
	{
		char mapname[MAX_QPATH] = { 0 };
		ms_pending = qfalse;
		trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
		const int id = g_missionCheckpointState.integer ? MS_Write(G_MissionCampaign(mapname)) : 0;
		G_MissionCheckpointWrite(ms_pendingSpot, ms_pendingYaw, id);
	}
}