/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, SerenityJediEngine2027 contributors

This file is part of the SerenityJediEngine2027 source code.

SerenityJediEngine2027 is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================
*/

/*****************************************************************************
 * name:		ai_main.c
 *
 * desc:		Quake3 bot AI
 *
 * $Archive: /MissionPack/code/game/ai_main.c $
 * $Author: Osman $
 * $Revision: 1.5 $
 * $Modtime: 6/06/01 1:11p $
 * $Date: 2003/03/15 23:43:59 $
 *
 *****************************************************************************/

#include "g_local.h"
#include "qcommon/q_shared.h"
#include "botlib/botlib.h"		//bot lib interface
#include "botlib/be_aas.h"
#include "ai_main.h"
#include "w_saber.h"
#include <string.h>
#include <math.h>
#include "g_public.h"
#include <stdlib.h>
#include "b_public.h"
#include "teams.h"
#include "anims.h"
#include "game/surfaceflags.h"
#include <qcommon\q_platform.h>
#include <qcommon\q_math.h>
#include <qcommon\q_color.h>
#include "bg_public.h"
#include <qcommon\q_string.h>
#include "bg_saga.h"
#include "g_pazaak.h"
 //

#define BOT_THINK_TIME (1000.0f / (float)bot_fps.integer)

//bot states
bot_state_t* botstates[MAX_CLIENTS];
void bot_social_think(bot_state_t* bs); // bot talk and taunts (2026-11-16, below)

// bot_calm_movement: until when a jump is allowed because something is in the way, since when a bot is stuck,
// whether the jump he is in was an allowed one
static int bot_obstacle_jump_time[MAX_CLIENTS];
static int bot_stuck_since[MAX_CLIENTS];
static qboolean bot_allowed_jump[MAX_CLIENTS];

// The enemy a bot is after (entity number, -1 = none): g_pazaak.c lets a bot who is fighting someone else
// turn a Pazaak challenge down
int Bot_CurrentEnemy(const int client)
{
	if (client < 0 || client >= MAX_CLIENTS || !botstates[client] || !botstates[client]->inuse || !botstates[client]->currentEnemy)
	{
		return -1;
	}
	return botstates[client]->currentEnemy->s.number;
}
int walktime[MAX_CLIENTS];
int next_kick[MAX_CLIENTS];
int next_gloat[MAX_CLIENTS];
int next_flourish[MAX_CLIENTS];
#define	APEX_HEIGHT		200.0f
//data stuff
qboolean bot_will_fall[MAX_CLIENTS];
vec3_t jumpPos[MAX_CLIENTS];
int next_bot_fallcheck[MAX_CLIENTS];
int next_bot_vischeck[MAX_CLIENTS];
int last_bot_wp_vischeck_result[MAX_CLIENTS];
vec3_t safe_pos[MAX_CLIENTS];
int last_checkfall[MAX_GENTITIES];
static qboolean last_checkfall_result[MAX_GENTITIES];	// check_fall_by_vectors: its last answer ...
static float last_checkfall_yaw[MAX_GENTITIES];		// ... and the way it looked
//number of bots
int numbots;
//floating point time
float floattime;
//time to do a regular update
float regularupdate_time;
extern qboolean PM_SaberInMassiveBounce(const int anim);
extern qboolean PM_SaberInBashedAnim(const int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
int bot_get_weapon_range(const bot_state_t* bs);
int pass_loved_one_check(const bot_state_t* bs, const gentity_t* ent);
void ExitLevel(void);
extern qboolean G_HeavyMelee(const gentity_t* attacker);
void siege_defend_from_attackers(bot_state_t* bs);
void request_siege_assistance(bot_state_t* bs, const int base_class);
qboolean switch_siege_ideal_class(const bot_state_t* bs, const char* idealclass);
extern int rebel_attackers;
extern int imperial_attackers;
void bot_behave_attack_basic(bot_state_t* bs, const gentity_t* target);
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern qboolean PM_SaberInBounce(const int move);
extern qboolean PM_SaberInReturn(int move);
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInTransition(int move);
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
qboolean AttackLocalBreakable(bot_state_t* bs);
boteventtracker_t gBotEventTracker[MAX_CLIENTS];

// 2026-11-22 bot AI additions (each 1 = on, 0 = the old behaviour)
vmCvar_t bot_selfPreserve;	// hurt bots go for health / shield pickups (they never did)
vmCvar_t bot_missionRevive;	// Missions: bots revive downed teammates
vmCvar_t bot_focusFire;		// bots prefer the enemy their squad leader fights (default 0)
extern qboolean G_PointInBounds(vec3_t point, vec3_t mins, vec3_t maxs);
extern siegeClass_t* BG_GetClassOnBaseClass(int team, short classIndex, short cntIndex);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
int numberof_siege_specific_class(int team, const char* classname);
void bot_aim_leading(bot_state_t* bs, vec3_t headlevel, float lead_amount);
float bot_weapon_can_lead(const bot_state_t* bs);
int bot_weapon_detpack(bot_state_t* bs, const gentity_t* target);
void trace_move(bot_state_t* bs, vec3_t moveDir, int target_num);
extern qboolean G_NameInTriggerClassList(const char* list, const char* str);
void bot_behave_defend_basic(bot_state_t* bs, vec3_t defpoint);
int bot_select_choice_weapon(bot_state_t* bs, int weapon, int doselection);
static qboolean bot_is_boba_class(const bot_state_t* bs);
static qboolean bot_is_jet_class(const bot_state_t* bs);
void adjustfor_strafe(const bot_state_t* bs, vec3_t moveDir);
void bot_behave_attack(bot_state_t* bs);
extern const gbuyable_t bg_buylist[];
extern qboolean IsSurrendering(const gentity_t* self);
extern qboolean IsRespecting(const gentity_t* self);
extern qboolean IsCowering(const gentity_t* self);
extern qboolean IsAnimRequiresResponce(const gentity_t* self);
qboolean G_ThereIsAMaster(void);
void bot_behave_attack_move(bot_state_t* bs);
extern qboolean PM_SaberInSmashdown(saberMoveName_t saberMove);

//rww - new bot cvars..
vmCvar_t bot_forcepowers;
vmCvar_t bot_forgimmick;
vmCvar_t bot_honorableduelacceptance;
vmCvar_t bot_obstaclejumps;	// 1: bots jump only to clear obstacles (no hopping about), 0: they jump as they like
vmCvar_t bot_sjeai;			// bitmask of SJE bot AI additions (default 1023 = all):
#define BOT_SJEAI_EXPLORE	1	// getting about with no waypoints (bot_explore_navigation)
#define BOT_SJEAI_READMOVE	2	// where his enemy will be: SHR_ReadMove (strafers, chargers, ones in the air)
#define BOT_SJEAI_STEPOUT	4	// steps out of an enemy swing he can't block well (bot_swing_stepout)
#define BOT_SJEAI_REAR		8	// a saber user swinging at him from behind becomes his enemy (bot_rear_threat)
#define BOT_SJEAI_STANCE	16	// counter-stance: the stance that does best against his enemy's
#define BOT_SJEAI_FORCE		32	// force fighting: break a grip, grip + kick / push, lightning on one who is down, throw timing
#define BOT_SJEAI_SPREAD	64	// no bunching up: a bot with no enemy steps away from a teammate he stands on (bot_spread_out)
#define BOT_SJEAI_TARGETS	128	// share out the enemies: fewer bots on one man, none on one who just spawned (bot_target_spread)
#define BOT_SJEAI_STALL		256	// stalled on his route: takes another waypoint round it (bot_route_stall_check)
#define BOT_SJEAI_COVER		512	// bot styles: careful gunners take cover when hurt and peek out, aggressive ones finish off (bot_combat_cover)
#define BOT_READMOVE_RETREAT	4	// = SHR_MOVE_RETREAT (shared/game/g_npcshared.h)
// fight reading shared with the NPC Jedi (shared/game/AI_Utils.c)
extern int SHR_ReadMove(const gentity_t* watcher, const gentity_t* target, float lookahead, vec3_t predicted);
extern int SHR_SwingThreat(const gentity_t* self, const gentity_t* attacker, float reach);
extern int SHR_CounterSaberStyle(int enemy_style);
extern qboolean G_ValidSaberStyle(const gentity_t* ent, int saber_style);
vmCvar_t bot_idlewalk;		// 1: bots walk while they have no enemy, like singleplayer NPCs
vmCvar_t bot_vehicles;		// 1: bots get on swoops (and the like) near them to go after their enemy, like singleplayer NPCs
vmCvar_t bot_pvstype;
vmCvar_t bot_normgpath;
#ifndef FINAL_BUILD
vmCvar_t bot_getinthecarrr;
#endif

#ifdef _DEBUG
vmCvar_t bot_nogoals;
vmCvar_t bot_debugmessages;
#endif

vmCvar_t bot_attachments;
vmCvar_t bot_camp;

vmCvar_t bot_wp_info;
vmCvar_t bot_wp_edit;
vmCvar_t bot_wp_clearweight;
vmCvar_t bot_wp_distconnect;
vmCvar_t bot_wp_visconnect;
vmCvar_t bot_fps;
vmCvar_t bot_startcredits;
//end rww

wpobject_t* flagRed;
wpobject_t* oFlagRed;
wpobject_t* flagBlue;
wpobject_t* oFlagBlue;

gentity_t* eFlagRed;
gentity_t* droppedRedFlag;
gentity_t* eFlagBlue;
gentity_t* droppedBlueFlag;
extern teamgame_t teamgame; // g_team.c (CTF flag status)

char* ctfStateNames[] = {
	"CTFSTATE_NONE",
	"CTFSTATE_ATTACKER",
	"CTFSTATE_DEFENDER",
	"CTFSTATE_RETRIEVAL",
	"CTFSTATE_GUARDCARRIER",
	"CTFSTATE_GETFLAGHOME",
	"CTFSTATE_MAXCTFSTATES"
};

char* ctfStateDescriptions[] = {
	"I'm not occupied",
	"I'm attacking the enemy's base",
	"I'm defending our base",
	"I'm getting our flag back",
	"I'm escorting our flag carrier",
	"I've got the enemy's flag"
};

char* siegeStateDescriptions[] = {
	"I'm not occupied",
	"I'm attempting to complete the current objective",
	"I'm preventing the enemy from completing their objective"
};

char* teamplayStateDescriptions[] = {
	"I'm not occupied",
	"I'm following my squad commander",
	"I'm assisting my commanding",
	"I'm attempting to regroup and form a new squad"
};

#define DEFEND_MINDISTANCE	200

static int force_jump_needed(vec3_t startvect, vec3_t endvect)
{
	vec3_t tempstart = { 0 };
	vec3_t tempend = { 0 };

	const float heightdif = endvect[2] - startvect[2];

	VectorCopy(startvect, tempstart);
	VectorCopy(endvect, tempend);

	tempend[2] = tempstart[2] = 0;
	const float lengthdif = Distance(tempstart, tempend);

	if (heightdif < 128 && lengthdif < 128)
	{
		//no force needed
		return FORCE_LEVEL_0;
	}

	if (heightdif > 512)
	{
		//too high
		return FORCE_LEVEL_4;
	}
	if (heightdif > 350 || lengthdif > 700)
	{
		return FORCE_LEVEL_3;
	}
	if (heightdif > 256 || lengthdif > 512)
	{
		return FORCE_LEVEL_2;
	}
	return FORCE_LEVEL_1;
}

//the amount of Force Power you'll need for a given Force Jump level
int ForcePowerforJump[NUM_FORCE_POWER_LEVELS] =
{
	0,
	30,
	30,
	30
};

int MinimumAttackDistance[WP_NUM_WEAPONS] =
{
	0, //WP_NONE,
	0, //WP_STUN_BATON,
	30, //WP_MELEE,
	60, //WP_SABER,
	200, //WP_BRYAR_PISTOL,
	0, //WP_BLASTER,
	0, //WP_DISRUPTOR,
	0, //WP_BOWCASTER,
	0, //WP_REPEATER,
	0, //WP_DEMP2,
	0, //WP_FLECHETTE,
	100, //WP_ROCKET_LAUNCHER,
	100, //WP_THERMAL,
	100, //WP_TRIP_MINE,
	0, //WP_DET_PACK,
	0, //WP_CONCUSSION,
	0, //WP_DROIDEKA,
	0, //WP_Z6_ROTARY_CANNON,
	0, //WP_NOGHRI_STICK,
	0, //WP_TUSKEN_RIFLE,
	0, //WP_TUSKEN_STAFF,
	0, //WP_BRYAR_OLD,
	0, //WP_EMPLACED_GUN,
	0 //WP_TURRET,
	//WP_NUM_WEAPONS
};

int MaximumAttackDistance[WP_NUM_WEAPONS] =
{
	9999, //WP_NONE,
	0, //WP_STUN_BATON,
	100, //WP_MELEE,
	160, //WP_SABER,
	9999, //WP_BRYAR_PISTOL,
	9999, //WP_BLASTER,
	9999, //WP_DISRUPTOR,
	9999, //WP_BOWCASTER,
	9999, //WP_REPEATER,
	9999, //WP_DEMP2,
	9999, //WP_FLECHETTE,
	9999, //WP_ROCKET_LAUNCHER,
	9999, //WP_THERMAL,
	9999, //WP_TRIP_MINE,
	9999, //WP_DET_PACK,
	9999, //WP_CONCUSSION,
	9999, //WP_DROIDEKA,
	9999, //WP_Z6_ROTARY_CANNON,
	1200, //WP_NOGHRI_STICK, (the darts are slow)
	9999, //WP_TUSKEN_RIFLE,
	100, //WP_TUSKEN_STAFF, (a swing reaches 78, the lunge 96, both from the edge of the bot)
	9999, //WP_BRYAR_OLD,
	9999, //WP_EMPLACED_GUN,
	9999 //WP_TURRET,
	//WP_NUM_WEAPONS
};

int IdealAttackDistance[WP_NUM_WEAPONS] =
{
	0, //WP_NONE,
	0, //WP_STUN_BATON,
	40, //WP_MELEE,
	80, //WP_SABER,
	350, //WP_BRYAR_PISTOL,
	1000, //WP_BLASTER,
	1000, //WP_DISRUPTOR,
	1000, //WP_BOWCASTER,
	1000, //WP_REPEATER,
	1000, //WP_DEMP2,
	1000, //WP_FLECHETTE,
	1000, //WP_ROCKET_LAUNCHER,
	1000, //WP_THERMAL,
	1000, //WP_TRIP_MINE,
	1000, //WP_DET_PACK,
	1000, //WP_CONCUSSION,
	1000, //WP_DROIDEKA,
	1000, //WP_Z6_ROTARY_CANNON,
	350, //WP_NOGHRI_STICK, (close enough to finish them with the stick)
	1000, //WP_TUSKEN_RIFLE,
	50, //WP_TUSKEN_STAFF,
	1000, //WP_BRYAR_OLD,
	1000, //WP_EMPLACED_GUN,
	1000 //WP_TURRET,
	//WP_NUM_WEAPONS
};

//Find the origin location of a given entity
static void FindOrigin(const gentity_t* ent, vec3_t origin)
{
	if (!ent->classname)
	{
		//some funky entity, just set vec3_origin
		VectorCopy(vec3_origin, origin);
		return;
	}

	if (ent->client)
	{
		VectorCopy(ent->client->ps.origin, origin);
	}
	else
	{
		if (strcmp(ent->classname, "func_breakable") == 0
			|| strcmp(ent->classname, "trigger_multiple") == 0
			|| strcmp(ent->classname, "trigger_once") == 0
			|| strcmp(ent->classname, "func_usable") == 0)
		{
			//func_breakable's don't have normal origin data
			origin[0] = (ent->r.absmax[0] + ent->r.absmin[0]) / 2;
			origin[1] = (ent->r.absmax[1] + ent->r.absmin[1]) / 2;
			origin[2] = (ent->r.absmax[2] + ent->r.absmin[2]) / 2;
		}
		else
		{
			VectorCopy(ent->r.currentOrigin, origin);
		}
	}
}

//find angles/viewangles for entity
static void find_angles(const gentity_t* ent, vec3_t angles)
{
	if (ent->client)
	{
		//player
		VectorCopy(ent->client->ps.viewangles, angles);
	}
	else
	{
		//other stuff
		VectorCopy(ent->s.angles, angles);
	}
}

static float TargetDistance(const bot_state_t* bs, const gentity_t* target, vec3_t targetorigin)
{
	if (strcmp(target->classname, "misc_siege_item") == 0
		|| strcmp(target->classname, "func_breakable") == 0
		|| target->client && target->client->NPC_class == CLASS_RANCOR)
	{
		vec3_t enemy_origin = { 0 };
		//flatten origin heights and measure
		VectorCopy(targetorigin, enemy_origin);
		if (fabs(enemy_origin[2] - bs->eye[2]) < 150)
		{
			//don't flatten unless you're on the same relative plane
			enemy_origin[2] = bs->eye[2];
		}

		if (target->client && target->client->NPC_class == CLASS_RANCOR)
		{
			//Rancors are big and stuff
			return Distance(bs->eye, enemy_origin) - 60;
		}
		if (strcmp(target->classname, "misc_siege_item") == 0)
		{
			//assume this is a misc_siege_item.  These have absolute based mins/maxs.
			//Scale for the entity's bounding box
			float adjustor = 0.0f;
			const float x = fabs(bs->eye[0] - enemy_origin[0]);
			const float y = fabs(bs->eye[1] - enemy_origin[1]);
			const float z = fabs(bs->eye[2] - enemy_origin[2]);

			//find the general direction of the impact to determine which bbox length to
			//scale with
			if (x > y && x > z)
			{
				//x
				adjustor = target->r.maxs[0];
			}
			else if (y > x && y > z)
			{
				//y
				adjustor = target->r.maxs[1];
			}
			else
			{
				//z
				adjustor = target->r.maxs[2];
			}

			return Distance(bs->eye, enemy_origin) - adjustor + 15;
		}
		if (strcmp(target->classname, "func_breakable") == 0)
		{
			//Scale for the entity's bounding box
			float adjustor = 0.0f;

			//find the smallest min/max and use that.
			if (target->r.absmax[0] - enemy_origin[0] < target->r.absmax[1] - enemy_origin[1])
			{
				adjustor = target->r.absmax[0] - enemy_origin[0];
			}
			else
			{
				adjustor = target->r.absmax[1] - enemy_origin[1];
			}

			return Distance(bs->eye, enemy_origin) - adjustor + 15;
		}
		//func_breakable
		return Distance(bs->eye, enemy_origin);
	}
	//standard stuff
	return Distance(bs->eye, targetorigin);
}

static qboolean visible(const gentity_t* self, const gentity_t* other)
{
	vec3_t spot1 = { 0 }, spot2 = { 0 };
	trace_t tr = { 0 };

	if (!self || !other || !self->inuse || !other->inuse)
		return qfalse;
	if (!self->client || !other->client)
		return qfalse;

	VectorCopy(self->r.currentOrigin, spot1);
	spot1[2] += 48;
	VectorCopy(other->r.currentOrigin, spot2);
	spot2[2] += 48;

	// Standard visibility trace
	trap->Trace(&tr, spot1, NULL, NULL, other->r.currentOrigin, self->s.number, MASK_SHOT, qfalse, 0, 0);

	if (tr.entityNum >= 0 && tr.entityNum < level.num_entities)
	{
		const gentity_t* traceEnt = &g_entities[tr.entityNum];
		if (traceEnt == other)
			return qtrue;
	}
	return qfalse;
}

static gentity_t* find_closest_human_player(vec3_t position, const int enemy_team)
{
	float bestdist = 9999;
	gentity_t* closestplayer = NULL;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		gentity_t* player = &g_entities[i];
		if (!player || !player->client || !player->inuse)
		{
			//player not active
			continue;
		}

		if (player->r.svFlags & SVF_BOT)
		{
			//player bot.
			continue;
		}

		if (player->client->playerTeam != enemy_team)
		{
			//this player isn't on the team I hate.
			continue;
		}

		if (player->health <= 0 || player->s.eFlags & EF_DEAD)
		{
			//player is dead, don t use
			continue;
		}

		const float dist = Distance(player->client->ps.origin, position);
		if (dist < bestdist)
		{
			closestplayer = player;
			bestdist = dist;
		}
	}

	return closestplayer;
}

static float vector_distancebot(vec3_t v1, vec3_t v2)
{
	vec3_t dir = { 0, 0, 0 };

	VectorSubtract(v2, v1, dir);
	return VectorLength(dir);
}

static qboolean check_fall_by_vectors(vec3_t origin, vec3_t angles, const gentity_t* ent)
{
	// Check a little in front of us.
	trace_t tr = { 0 };
	vec3_t down = { 0 }, flat_ang = { 0 }, fwd = { 0 }, use = { 0 };

	// Fix 2026-11-25: this returned qtrue ("would fall") whenever it was asked again within 1/4 s, so callers were
	// told "would fall" most of the time. Now the last answer is reused within 1/4 s if it looked the same way
	// (within 15 degrees); lava and slime count as a fall.
	if (last_checkfall[ent->s.number] > level.time - 250
		&& fabs(AngleDelta(last_checkfall_yaw[ent->s.number], angles[YAW])) < 15.0f)
	{
		return last_checkfall_result[ent->s.number];
	}

	last_checkfall[ent->s.number] = level.time;
	last_checkfall_yaw[ent->s.number] = angles[YAW];
	last_checkfall_result[ent->s.number] = qtrue;

	VectorCopy(angles, flat_ang);
	flat_ang[PITCH] = 0;

	AngleVectors(flat_ang, fwd, 0, 0);

	use[0] = origin[0] + fwd[0] * 96;
	use[1] = origin[1] + fwd[1] * 96;
	use[2] = origin[2] + fwd[2] * 96;

	VectorCopy(use, down);

	down[2] -= 4096;

	trap->Trace(&tr, use, ent->r.mins, ent->r.maxs, down, ent->s.clientNum, MASK_SOLID | CONTENTS_LAVA | CONTENTS_SLIME, qfalse, 0, 0);
	// Look for ground.

	VectorSubtract(use, tr.endpos, down);

	if (down[2] >= 1000 || tr.contents & (CONTENTS_LAVA | CONTENTS_SLIME))
		return qtrue; // Long way down, or lava / slime!

	use[0] = origin[0] + fwd[0] * 64;
	use[1] = origin[1] + fwd[1] * 64;
	use[2] = origin[2] + fwd[2] * 64;

	VectorCopy(use, down);

	down[2] -= 4096;

	trap->Trace(&tr, use, ent->r.mins, ent->r.maxs, down, ent->s.clientNum, MASK_SOLID | CONTENTS_LAVA | CONTENTS_SLIME, qfalse, 0, 0);
	// Look for ground.

	VectorSubtract(use, tr.endpos, down);

	if (down[2] >= 1000 || tr.contents & (CONTENTS_LAVA | CONTENTS_SLIME))
		return qtrue; // Long way down, or lava / slime!

	use[0] = origin[0] + fwd[0] * 32;
	use[1] = origin[1] + fwd[1] * 32;
	use[2] = origin[2] + fwd[2] * 32;

	VectorCopy(use, down);

	down[2] -= 4096;

	trap->Trace(&tr, use, ent->r.mins, ent->r.maxs, down, ent->s.clientNum, MASK_SOLID | CONTENTS_LAVA | CONTENTS_SLIME, qfalse, 0, 0);
	// Look for ground.

	VectorSubtract(use, tr.endpos, down);

	if (down[2] >= 1000 || tr.contents & (CONTENTS_LAVA | CONTENTS_SLIME))
		return qtrue; // Long way down, or lava / slime!

	last_checkfall_result[ent->s.number] = qfalse;
	return qfalse; // All is ok!
}

static void set_enemy_path(bot_state_t* bs)
{
	// For aborted jumps.
	vec3_t fwd = { 0 }, b_angle = { 0 };

	bs->goalAngles[PITCH] = 0;
	bs->goalAngles[ROLL] = 0;

	VectorCopy(bs->goalAngles, b_angle);

	AngleVectors(b_angle, fwd, NULL, NULL);

	if (!bs->currentEnemy // No enemy!
		|| check_fall_by_vectors(bs->origin, b_angle, &g_entities[bs->entityNum]) == qtrue) // We're gonna fall!!! (angles, not fwd: 2026-11-25)
	{
		if (bs->wpCurrent)
		{
			// Fall back to the old waypoint info... Should be already set.
		}
		else
		{
			bs->beStill = level.time + 1000;
		}
	}
	else
	{
		// Set enemy as our goal.
		VectorCopy(bs->currentEnemy->r.currentOrigin, bs->goalPosition);
	}
}

// ------------------------------------------------------------
// Jetpack helper (C89-safe)
// ------------------------------------------------------------
static void AI_EnableJetpack(bot_state_t* bs)
{
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & (1 << HI_JETPACK))
	{
		bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
		bs->cur_ps.eFlags |= EF_JETPACK_FLAMING;
		bs->cur_ps.eFlags |= EF3_JETPACK_HOVER;
		bs->jumpHoldTime = level.time + 50000;
	}
}

// ------------------------------------------------------------
// Predict where enemy will be after 't' seconds
// ------------------------------------------------------------
static void AI_PredictEnemyPos(const bot_state_t* bs, vec3_t out, float t)
{
	if (!bs->currentEnemy)
	{
		VectorCopy(bs->origin, out); // no enemy: nothing to predict (C6011)
		return;
	}

	if (bot_sjeai.integer & BOT_SJEAI_READMOVE)
	{
		// strafers, chargers and ones in the air (shared/game/AI_Utils.c, 2026-11-25)
		SHR_ReadMove(&g_entities[bs->client], bs->currentEnemy, t, out);
		return;
	}

	VectorCopy(bs->currentEnemy->r.currentOrigin, out);

	if (!bs->currentEnemy->client)
		return;

	// Simple linear prediction using enemy velocity
	VectorMA(out, t, bs->currentEnemy->client->ps.velocity, out);
}

// ------------------------------------------------------------
// Try to find a wall in front for wall-jump / parkour
// ------------------------------------------------------------
static qboolean AI_FindWallAhead(gentity_t* bot, vec3_t wallNormal)
{
	trace_t tr = { 0 };
	vec3_t fwd = { 0 }, end = { 0 };
	vec3_t ang = { 0 };

	VectorCopy(bot->client->ps.viewangles, ang);
	ang[PITCH] = 0;
	AngleVectors(ang, fwd, NULL, NULL);

	VectorMA(bot->r.currentOrigin, 64.0f, fwd, end);

	trap->Trace(&tr, bot->r.currentOrigin, bot->r.mins, bot->r.maxs,
		end, bot->s.number, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction < 1.0f && !tr.startsolid)
	{
		VectorCopy(tr.plane.normal, wallNormal);
		return qtrue;
	}

	return qfalse;
}

// ------------------------------------------------------------
// Core ballistic jump solver: from 'start' to 'apex'
// ------------------------------------------------------------
static qboolean AI_ComputeBallisticJump(gentity_t* bot,
	const vec3_t start,
	const vec3_t apex,
	vec3_t outVel)
{
	float height = apex[2] - start[2];
	float time = 0.0f;
	vec3_t flat = { 0 };
	// ps.gravity is still 0 for a bot that has just spawned (Pmove hasn't run yet); dividing by it gave
	// time = inf and a NaN vertical velocity, which then turned the bot's origin into NaN.
	const float gravity = bot->client->ps.gravity > 0 ? (float)bot->client->ps.gravity : g_gravity.value;

	if (gravity <= 0.0f)
		return qfalse;

	if (height <= 0.0f)
		height = 1.0f;

	time = sqrtf(height / (0.5f * gravity));
	if (!(time > 0.0f) || Q_isnan(time))
		return qfalse;

	VectorSubtract(apex, start, flat);
	flat[2] = 0.0f;

	// VectorNormalize returns the length before normalising: that is the horizontal distance to the apex.
	// (Measuring flat after normalising always gave 1, so bots jumped almost straight up.)
	{
		const float dist = VectorNormalize(flat);
		if (dist == 0.0f)
			return qfalse;

		// Horizontal speed: reach the apex (halfway to the target) at the top of the arc
		VectorScale(flat, dist / time, outVel);
	}

	// Vertical speed
	outVel[2] = time * gravity;

	if (Q_isnan(outVel[0]) || Q_isnan(outVel[1]) || Q_isnan(outVel[2]))
		return qfalse;

	return qtrue;
}

static void ai_mod_jump(bot_state_t* bs)
{
	gentity_t* bot = &g_entities[bs->entityNum];

	if (!bs->currentEnemy || !bs->currentEnemy->inuse)
	{
		bs->BOTjumpState = JS_WAITING;
		return;
	}

	// Clear movement input before we mess with velocity
	bot->client->pers.cmd.forwardmove = 0;
	bot->client->pers.cmd.rightmove = 0;
	bot->client->pers.cmd.upmove = 0;

	switch (bs->BOTjumpState)
	{
	case JS_FACING:
	case JS_CROUCHING:
	{
		vec3_t start = { 0 }, targetPos = { 0 }, apex = { 0 }, dir = { 0 };
		float distXY = 0.0f, apexHeight = 0.0f;

		// Predict where enemy will be shortly
		VectorCopy(bot->r.currentOrigin, start);
		AI_PredictEnemyPos(bs, targetPos, 0.6f);

		// Decide: normal jump vs jetpack long jump
		VectorSubtract(targetPos, start, dir);
		dir[2] = 0.0f;
		distXY = VectorNormalize(dir);

		// Try wall-jump / parkour if close to a wall
		{
			vec3_t wallNormal = { 0 };
			if (AI_FindWallAhead(bot, wallNormal))
			{
				// Push off the wall: velocity away + up
				vec3_t push = { 0 };
				VectorScale(wallNormal, 300.0f, push);
				push[2] = 300.0f;

				VectorCopy(push, bot->client->ps.velocity);
				NPC_SetAnim(bot, SETANIM_BOTH, BOTH_JUMP1, SETANIM_FLAG_OVERRIDE);
				bs->BOTjumpState = JS_JUMPING;
				bot->flags |= FL_NO_KNOCKBACK;
				return;
			}
		}

		// Long jump? Use jetpack assist if far
		if (distXY > 600.0f)
		{
			AI_EnableJetpack(bs);

			// Aim higher and farther
			apexHeight = 256.0f;
		}
		else
		{
			apexHeight = 192.0f;
		}

		// Build apex point between us and predicted enemy
		VectorMA(start, distXY * 0.5f, dir, apex);
		apex[2] = start[2] + apexHeight;

		{
			vec3_t vel = { 0 };
			if (!AI_ComputeBallisticJump(bot, start, apex, vel))
			{
				bs->BOTjumpState = JS_WAITING;
				return;
			}

			VectorCopy(vel, bot->client->ps.velocity);
			NPC_SetAnim(bot, SETANIM_BOTH, BOTH_JUMP1, SETANIM_FLAG_OVERRIDE);
			bot->flags |= FL_NO_KNOCKBACK;
			bs->BOTjumpState = JS_JUMPING;
		}
	}
	break;

	case JS_JUMPING:
	{
		// Keep jetpack assist if we have it
		AI_EnableJetpack(bs);

		// If we hit ground, transition to landing
		if (bot->s.groundEntityNum != ENTITYNUM_NONE)
		{
			VectorClear(bot->client->ps.velocity);
			NPC_SetAnim(bot, SETANIM_BOTH, BOTH_LAND1, SETANIM_FLAG_OVERRIDE);
			bs->BOTjumpState = JS_LANDING;

			if (bs->cur_ps.weapon == WP_SABER &&
				Q_irand(0, 1000) < 5)
			{
				// schedule a style switch 1.5 seconds after landing
				bs->nextStyleSwitchTime = level.time + 1500;
			}

			return;
		}

		// If jump anim finished but still in air, use in-air anim
		if (bot->client->ps.legsTimer <= 0)
		{
			NPC_SetAnim(bot, SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_OVERRIDE);
		}
	}
	break;

	case JS_LANDING:
	{
		// Optional hover for jetpackers
		if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & (1 << HI_JETPACK) &&
			Q_irand(0, 5) < 2)
		{
			AI_EnableJetpack(bs);
		}

		// Initialise a short landing delay (prevents instant attacks but avoids freezing)
		if (!bs->landingReleaseTime)
		{
			bs->landingReleaseTime = level.time + 300; // 0.3 seconds feels natural
		}

		// Hold movement/attacks only during this short window
		if (level.time < bs->landingReleaseTime)
			return;

		// Perform delayed saber-style switch if scheduled
		if (bs->nextStyleSwitchTime > 0 && bs->saberSpecialist &&
			level.time >= bs->nextStyleSwitchTime)
		{
			Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
			bs->nextStyleSwitchTime = 0;
		}

		// Landing complete — reset state
		bs->landingReleaseTime = 0;
		bs->BOTjumpState = JS_WAITING;
		bot->flags &= ~FL_NO_KNOCKBACK;
	}
	break;

	case JS_WAITING:
		// Idle state; allow hover if jetpacker
		if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & (1 << HI_JETPACK))
		{
			AI_EnableJetpack(bs);
		}
		break;

	default:
		// Reset to facing state
		if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & (1 << HI_JETPACK))
		{
			AI_EnableJetpack(bs);
		}
		bs->BOTjumpState = JS_FACING;
		break;
	}
}

static void bot_straight_tp_order_check(gentity_t* ent, const int ordernum, bot_state_t* bs)
{
	switch (ordernum)
	{
	case 0:
		if (bs->squadLeader == ent)
		{
			bs->teamplayState = 0;
			bs->squadLeader = NULL;
		}
		break;
	case TEAMPLAYSTATE_FOLLOWING:
		bs->teamplayState = ordernum;
		bs->isSquadLeader = 0;
		bs->squadLeader = ent;
		bs->wpDestSwitchTime = 0;
		break;
	case TEAMPLAYSTATE_ASSISTING:
		bs->teamplayState = ordernum;
		bs->isSquadLeader = 0;
		bs->squadLeader = ent;
		bs->wpDestSwitchTime = 0;
		break;
	default:
		bs->teamplayState = ordernum;
		break;
	}
}

static void bot_select_weapon(const int client, const int weapon)
{
	if (weapon <= WP_NONE)
	{
		return;
	}
	trap->EA_SelectWeapon(client, weapon);
}

static void BotReportStatus(const bot_state_t* bs)
{
	if (level.gametype == GT_TEAM)
	{
		trap->EA_SayTeam(bs->client, teamplayStateDescriptions[bs->teamplayState]);
	}
	else if (level.gametype == GT_SIEGE)
	{
		trap->EA_SayTeam(bs->client, siegeStateDescriptions[bs->siegeState]);
	}
	else if (level.gametype == GT_CTF || level.gametype == GT_CTY)
	{
		trap->EA_SayTeam(bs->client, ctfStateDescriptions[bs->ctfState]);
	}
}

//accept a team order from a player
void bot_order(gentity_t* ent, const int clientNum, const int ordernum)
{
	int state_min = 0;
	int state_max = 0;

	if (!ent || !ent->client || !ent->client->sess.teamLeader)
	{
		return;
	}

	if (clientNum != -1 && !botstates[clientNum])
	{
		return;
	}

	if (clientNum != -1 && !OnSameTeam(ent, &g_entities[clientNum]))
	{
		return;
	}

	if (level.gametype != GT_CTF && level.gametype != GT_CTY && level.gametype != GT_SIEGE && level.gametype != GT_TEAM)
	{
		return;
	}

	if (level.gametype == GT_CTF || level.gametype == GT_CTY)
	{
		state_min = CTFSTATE_NONE;
		state_max = CTFSTATE_MAXCTFSTATES;
	}
	else if (level.gametype == GT_SIEGE)
	{
		state_min = SIEGESTATE_NONE;
		state_max = SIEGESTATE_MAXSIEGESTATES;
	}
	else if (level.gametype == GT_TEAM)
	{
		state_min = TEAMPLAYSTATE_NONE;
		state_max = TEAMPLAYSTATE_MAXTPSTATES;
	}

	if (ordernum < state_min && ordernum != -1 || ordernum >= state_max)
	{
		return;
	}

	if (clientNum != -1)
	{
		if (ordernum == -1)
		{
			BotReportStatus(botstates[clientNum]);
		}
		else
		{
			bot_straight_tp_order_check(ent, ordernum, botstates[clientNum]);
			botstates[clientNum]->state_Forced = ordernum;
			botstates[clientNum]->chatObject = ent;
			botstates[clientNum]->chatAltObject = NULL;
			if (BotDoChat(botstates[clientNum], "OrderAccepted", 1))
			{
				botstates[clientNum]->chatTeam = 1;
			}
		}
	}
	else
	{
		int i = 0;
		while (i < MAX_CLIENTS)
		{
			if (botstates[i] && OnSameTeam(ent, &g_entities[i]))
			{
				if (ordernum == -1)
				{
					BotReportStatus(botstates[i]);
				}
				else
				{
					bot_straight_tp_order_check(ent, ordernum, botstates[i]);
					botstates[i]->state_Forced = ordernum;
					botstates[i]->chatObject = ent;
					botstates[i]->chatAltObject = NULL;
					if (BotDoChat(botstates[i], "OrderAccepted", 0))
					{
						botstates[i]->chatTeam = 1;
					}
				}
			}

			i++;
		}
	}
}

//See if bot is mind tricked by the client in question
static int bot_mind_tricked(const int bot_client, const int enemy_client)
{
	if (!g_entities[enemy_client].client)
	{
		return 0;
	}

	const forcedata_t* fd = &g_entities[enemy_client].client->ps.fd;

	if (!fd)
	{
		return 0;
	}

	if (bot_client > 47)
	{
		if (fd->forceMindtrickTargetIndex4 & (1 << (bot_client - 48)))
		{
			return 1;
		}
	}
	else if (bot_client > 31)
	{
		if (fd->forceMindtrickTargetIndex3 & (1 << (bot_client - 32)))
		{
			return 1;
		}
	}
	else if (bot_client > 15)
	{
		if (fd->forceMindtrickTargetIndex2 & (1 << (bot_client - 16)))
		{
			return 1;
		}
	}
	else
	{
		if (fd->forceMindtrickTargetIndex & (1 << bot_client))
		{
			return 1;
		}
	}

	return 0;
}

static int is_teamplay(void)
{
	if (level.gametype < GT_TEAM)
	{
		return 0;
	}

	return 1;
}

/*
==================
BotAI_GetClientState
==================
*/
static int bot_ai_get_client_state(const int clientNum, playerState_t* state)
{
	const gentity_t* ent = &g_entities[clientNum];
	if (!ent->inuse)
	{
		return qfalse;
	}
	if (!ent->client)
	{
		return qfalse;
	}

	memcpy(state, &ent->client->ps, sizeof(playerState_t));
	return qtrue;
}

/*
==================
BotAI_GetEntityState
==================
*/
static int bot_ai_get_entity_state(const int entityNum, entityState_t* state)
{
	const gentity_t* ent = &g_entities[entityNum];
	memset(state, 0, sizeof(entityState_t));
	if (!ent->inuse) return qfalse;
	if (!ent->r.linked) return qfalse;
	if (ent->r.svFlags & SVF_NOCLIENT) return qfalse;
	memcpy(state, &ent->s, sizeof(entityState_t));
	return qtrue;
}

/*
==================
BotAI_GetSnapshotEntity
==================
*/
static int BotAI_GetSnapshotEntity(const int clientNum, const int sequence, entityState_t* state)
{
	const int entNum = trap->BotGetSnapshotEntity(clientNum, sequence);
	if (entNum == -1)
	{
		memset(state, 0, sizeof(entityState_t));
		return -1;
	}

	bot_ai_get_entity_state(entNum, state);

	return sequence + 1;
}

/*
==============
BotEntityInfo
==============
*/
static void BotEntityInfo(const int entnum, aas_entityinfo_t* info)
{
	trap->AAS_EntityInfo(entnum, info);
}

/*
==============
AngleDifference
==============
*/
static float angle_difference(const float ang1, const float ang2)
{
	float diff = ang1 - ang2;
	if (ang1 > ang2)
	{
		if (diff > 180.0) diff -= 360.0;
	}
	else
	{
		if (diff < -180.0) diff += 360.0;
	}
	return diff;
}

/*
==============
BotChangeViewAngle
==============
*/
static float bot_change_view_angle(float angle, float ideal_angle, const float speed)
{
	angle = AngleMod(angle);
	ideal_angle = AngleMod(ideal_angle);

	// Compute shortest angular difference in range [-180, 180]
	float delta = AngleMod(ideal_angle - angle);
	if (delta > 180.0f)
		delta -= 360.0f;

	// Clamp to turn speed
	if (delta > speed)
		delta = speed;
	else if (delta < -speed)
		delta = -speed;

	return AngleMod(angle + delta);
}

/*
==============
BotChangeViewAngles
==============
*/
static void bot_change_view_angles(bot_state_t* bs, float thinktime)
{
	float factor = 0.0f;

	// Normalize pitch
	if (bs->ideal_viewangles[PITCH] > 180.0f)
		bs->ideal_viewangles[PITCH] -= 360.0f;

	// Combat vs idle turn speed
	if (bs->currentEnemy && bs->frame_Enemy_Vis)
	{
		if (bs->settings.skill <= 2)
		{
			// 0.6 / 0.9 for skill 1 / 2 (was 0.6 / 1.2, faster than skill 3's 1.0)
			factor = bs->skills.turnspeed_combat * (0.3f + 0.3f * bs->settings.skill);
		}
		else
		{
			factor = bs->skills.turnspeed_combat * (0.4f + 0.2f * bs->settings.skill);
		}
	}
	else
	{
		factor = bs->skills.turnspeed;
	}

	// Clamp factor
	if (factor < 0.001f) factor = 0.001f;
	if (factor > 1.0f)   factor = 1.0f;

	float maxchange = bs->skills.maxturn * thinktime;

	for (int i = 0; i < 2; i++)
	{
		float cur = AngleMod(bs->viewangles[i]);
		float ideal = AngleMod(bs->ideal_viewangles[i]);

		// Shortest angular difference [-180, 180]
		float diff = AngleMod(ideal - cur);
		if (diff > 180.0f) diff -= 360.0f;

		// Desired angular velocity
		float desired_speed = diff * factor;

		// Smooth velocity convergence
		float speed = bs->viewanglespeed[i];
		speed += (desired_speed - speed) * 0.5f;   // critically damped

		// Clamp to max turn rate
		if (speed > maxchange) speed = maxchange;
		if (speed < -maxchange) speed = -maxchange;

		// Apply
		cur += speed;
		bs->viewangles[i] = AngleMod(cur);
		bs->viewanglespeed[i] = speed;
	}

	// Normalize pitch again
	if (bs->viewangles[PITCH] > 180.0f)
		bs->viewangles[PITCH] -= 360.0f;

	trap->EA_View(bs->client, bs->viewangles);
}

/*
==============
BotInputToUserCommand
==============
*/
extern void G_DetPackAvoidMove(gentity_t* self, usercmd_t* cmd); // shared/game/NPC.c

static void BotInputToUserCommand(bot_state_t* caller_bs, bot_input_t* bi, usercmd_t* ucmd, int delta_angles[3], const int time,
	const int use_time)
{
	bot_state_t* bs = caller_bs;
	vec3_t angles = { 0 }, forward = { 0 }, right = { 0 };

	// Reset walk override when retreat ends
	if (bs && level.time >= bs->kataRetreatChangeTime)
	{
		bs->forceNoWalk = qfalse;
	}

	//clear the whole structure
	memset(ucmd, 0, sizeof(usercmd_t));
	ucmd->serverTime = time;

	if (bi->actionflags & ACTION_DELAYEDJUMP)
	{
		bi->actionflags |= ACTION_JUMP;
		bi->actionflags &= ~ACTION_DELAYEDJUMP;
	}

	//set the buttons
	if (bi->actionflags & ACTION_RESPAWN) ucmd->buttons = BUTTON_ATTACK;
	if (bi->actionflags & ACTION_ATTACK) ucmd->buttons |= BUTTON_ATTACK;
	if (bi->actionflags & ACTION_ALT_ATTACK) ucmd->buttons |= BUTTON_ALT_ATTACK;
	if (bi->actionflags & ACTION_GESTURE) ucmd->buttons |= BUTTON_GESTURE;
	if (bi->actionflags & ACTION_USE) ucmd->buttons |= BUTTON_USE_HOLDABLE;
	if (bi->actionflags & ACTION_WALK) ucmd->buttons |= BUTTON_WALKING;
	if (bi->actionflags & ACTION_FORCEPOWER) ucmd->buttons |= BUTTON_FORCEPOWER;
	if (bi->actionflags & ACTION_KICK) ucmd->buttons |= BUTTON_KICK;
	if (bi->actionflags & ACTION_USE) ucmd->buttons |= BUTTON_BOTUSE;
	if (bi->actionflags & ACTION_BLOCK) ucmd->buttons |= BUTTON_BLOCK;
	if (bi->actionflags & ACTION_GLOAT) ucmd->buttons |= BUTTON_GLOAT;
	if (bi->actionflags & ACTION_FLOURISH) ucmd->buttons |= BUTTON_FLOURISH;

	if (use_time < level.time && Q_irand(1, 10) < 5)
	{
		ucmd->buttons |= BUTTON_BOTUSE;
	}

	if (bi->weapon == WP_NONE)
	{
		bi->weapon = WP_BRYAR_PISTOL;
	}

	ucmd->weapon = bi->weapon;

	//set the view angles
	ucmd->angles[PITCH] = ANGLE2SHORT(bi->viewangles[PITCH]);
	ucmd->angles[YAW] = ANGLE2SHORT(bi->viewangles[YAW]);
	ucmd->angles[ROLL] = ANGLE2SHORT(bi->viewangles[ROLL]);

	for (int j = 0; j < 3; j++)
	{
		const short temp = ucmd->angles[j] - delta_angles[j];
		ucmd->angles[j] = temp;
	}

	//movement relative to view angles
	if (bi->dir[2]) angles[PITCH] = bi->viewangles[PITCH];
	else angles[PITCH] = 0;

	angles[YAW] = bi->viewangles[YAW];
	angles[ROLL] = 0;

	AngleVectors(angles, forward, right, NULL);

	bi->speed = bi->speed * 127 / 400;

	float f = DotProduct(forward, bi->dir);
	float r = DotProduct(right, bi->dir);
	float u = fabs(forward[2]) * bi->dir[2];
	float m = fabs(f);

	if (fabs(r) > m) m = fabs(r);
	if (fabs(u) > m) m = fabs(u);

	if (m > 0)
	{
		f *= bi->speed / m;
		r *= bi->speed / m;
		u *= bi->speed / m;
	}

	ucmd->forwardmove = f;
	ucmd->rightmove = r;
	ucmd->upmove = u;

	//keyboard movement overrides
	if (bi->actionflags & ACTION_MOVEFORWARD) ucmd->forwardmove = 127;
	if (bi->actionflags & ACTION_MOVEBACK)    ucmd->forwardmove = -127;
	if (bi->actionflags & ACTION_MOVELEFT)    ucmd->rightmove = -127;
	if (bi->actionflags & ACTION_MOVERIGHT)   ucmd->rightmove = 127;

	if (bi->actionflags & ACTION_JUMP)   ucmd->upmove = 127;
	if (bi->actionflags & ACTION_CROUCH) ucmd->upmove = -127;

	if ((bi->actionflags & ACTION_WALK) && !bs->forceNoWalk)
	{
		if (ucmd->forwardmove > 46)  ucmd->forwardmove = 46;
		if (ucmd->forwardmove < -46) ucmd->forwardmove = -46;
		if (ucmd->rightmove > 46)    ucmd->rightmove = 46;
		if (ucmd->rightmove < -46)   ucmd->rightmove = -46;
	}

	ucmd->forcesel = bi->forcesel;
}

/*
==============
BotUpdateInput
==============
*/
static void bot_apply_delta_angles(bot_state_t* bs)
{
	for (int j = 0; j < 3; j++)
		bs->viewangles[j] = AngleMod(bs->viewangles[j] + SHORT2ANGLE(bs->cur_ps.delta_angles[j]));
}

static void bot_unapply_delta_angles(bot_state_t* bs)
{
	for (int j = 0; j < 3; j++)
		bs->viewangles[j] = AngleMod(bs->viewangles[j] - SHORT2ANGLE(bs->cur_ps.delta_angles[j]));
}

// Saber bots too close for too long (Jace 2026-11-05: two bots stuck blade to blade, jittering, neither getting a
// swing in): after 1.2 - 2 s closer than BOT_SABER_TOO_CLOSE a bot breaks it up with a hilt bash, a front kick or a
// slap (left / right; staff: smack), then waits 4 - 7 s before the next. The move is picked here and played by
// PM_MeleeMoveForConditions (bg_saber.c) through Bot_ShoveMove, while the bot holds the kick button.
#define BOT_SABER_TOO_CLOSE		60.0f	// inside the duel band's near end (BOT_SABER_IDEAL_MIN 65)
#define BOT_SHOVE_HOLD			500		// ms the kick button is held for the chosen move (until it starts)
static int s_botCloseSince[MAX_CLIENTS];
static int s_botCloseLimit[MAX_CLIENTS];
static int s_botNextShove[MAX_CLIENTS];
static int s_botShoveUntil[MAX_CLIENTS];
static int s_botShoveMove[MAX_CLIENTS];

// the close-range move a bot's AI wants now (-1: none)
int Bot_ShoveMove(const int clientNum)
{
	if (clientNum < 0 || clientNum >= MAX_CLIENTS || s_botShoveUntil[clientNum] <= level.time
		|| s_botShoveUntil[clientNum] > level.time + BOT_SHOVE_HOLD)
	{
		return -1;
	}
	return s_botShoveMove[clientNum];
}

static void Bot_TooCloseShove(bot_state_t* bs, bot_input_t* bi)
{
	const int c = bs->client;
	const gentity_t* enemy = bs->currentEnemy;

	if (s_botNextShove[c] > level.time + 10000 || s_botShoveUntil[c] > level.time + BOT_SHOVE_HOLD)
	{// left over from an earlier map
		s_botNextShove[c] = s_botShoveUntil[c] = s_botCloseSince[c] = 0;
	}

	if (s_botShoveUntil[c] > level.time)
	{
		if (PM_KickMove(bs->cur_ps.saberMove))
		{// it started: let go of the button
			s_botShoveUntil[c] = 0;
			return;
		}
		bi->actionflags |= ACTION_KICK;
		bi->actionflags &= ~(ACTION_ATTACK | ACTION_ALT_ATTACK);
		return;
	}

	if (bs->cur_ps.weapon != WP_SABER || bs->cur_ps.saberInFlight || bs->cur_ps.saberHolstered == 2
		|| !enemy || !enemy->client || enemy->health <= 0 || !bs->frame_Enemy_Vis
		|| bs->cur_ps.groundEntityNum == ENTITYNUM_NONE || enemy->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(&bs->cur_ps) || bs->frame_Enemy_Len > BOT_SABER_TOO_CLOSE + 15.0f)
	{// not (or no longer) too close: the clock stops (15 units of slack so it doesn't restart on every small step)
		s_botCloseSince[c] = 0;
		return;
	}

	if (!s_botCloseSince[c])
	{
		if (bs->frame_Enemy_Len <= BOT_SABER_TOO_CLOSE)
		{
			s_botCloseSince[c] = level.time;
			s_botCloseLimit[c] = Q_irand(1200, 2000);
		}
		return;
	}

	if (level.time - s_botCloseSince[c] < s_botCloseLimit[c] || s_botNextShove[c] > level.time
		|| PM_KickMove(bs->cur_ps.saberMove))
	{
		return;
	}

	{
		const qboolean staff = bs->cur_ps.fd.saberAnimLevel == SS_STAFF ? qtrue : qfalse;
		const int r = Q_irand(0, 99);

		if (r < 35)
		{
			s_botShoveMove[c] = LS_HILT_BASH;
		}
		else if (r < 55)
		{
			s_botShoveMove[c] = LS_KICK_F2;
		}
		else if (r < 78)
		{
			s_botShoveMove[c] = staff ? LS_SMACK_L : LS_SLAP_L;
		}
		else
		{
			s_botShoveMove[c] = staff ? LS_SMACK_R : LS_SLAP_R;
		}
	}
	s_botShoveUntil[c] = level.time + BOT_SHOVE_HOLD;
	s_botNextShove[c] = level.time + Q_irand(4000, 7000);
	s_botCloseSince[c] = 0;

	bi->actionflags |= ACTION_KICK;
	bi->actionflags &= ~(ACTION_ATTACK | ACTION_ALT_ATTACK);
}

// Saber tactics (g_saberAITactics 1, 2026-11-09, the same rule as the saber NPCs' Jedi_MeleeGoodMoment): against a
// human player a saber bot kicks only when he turtles (guard up, not swinging) or is low on block points. Bots and NPCs
// as targets are unchanged. Bot_TooCloseShove (stuck blade to blade) is not gated: it has its own 4 - 7 s wait.
extern qboolean WP_SaberAIEnemyTurtling(const gentity_t* enemy); // w_saberblocking.c
static qboolean Bot_SaberKickGoodMoment(const bot_state_t* bs)
{
	const gentity_t* enemy = bs->currentEnemy;
	if (!g_saberAITactics.integer || bs->cur_ps.weapon != WP_SABER || !enemy || !enemy->client)
	{
		return qtrue; // old behaviour
	}
	if (enemy->s.number >= MAX_CLIENTS || enemy->r.svFlags & SVF_BOT)
	{
		return qtrue; // vs bots and NPCs unchanged
	}
	if (enemy->client->ps.fd.blockPoints < BLOCKPOINTS_THIRTY)
	{
		return qtrue; // worn down: punish him
	}
	return WP_SaberAIEnemyTurtling(enemy);
}

// Saber bots get the saber NPCs' defend-first and recover (2026-11-09, DH: "add this to mp bots also"), under the same
// cvars (g_saberAIDefend, g_saberAIRecover) and with the same numbers as NPC_AI_Jedi.c (Jedi_DefendFirst,
// Jedi_RecoverBackOff). Feints: bg_saber.c / WP_SaberAIFeintWanted (g_saberAITactics) now take bots too.
extern qboolean PM_SaberInSpecialAttack(int anim);
extern void WP_ActivateSaber(gentity_t* self);
#define BOT_MEDITATE_MAX		8000	// ms a recovering bot meditates at most
static int s_botDefendRoll[MAX_CLIENTS];
static int s_botDefendHold[MAX_CLIENTS];
static int s_botRecoverUntil[MAX_CLIENTS];	// backing off until
static int s_botRecoverNext[MAX_CLIENTS];	// the next back-off can start at
static int s_botMeditateUntil[MAX_CLIENTS];	// meditating until (0: not meditating)
static int s_botMeditateNext[MAX_CLIENTS];	// the next meditation can start at

// 0 (easy) .. 3 (hardest), as WP_SaberAISkill (w_saberblocking.c): bot skill 1-5 -> 0-3
static int Bot_SaberAISkill(const bot_state_t* bs)
{
	const int skill = (int)bs->settings.skill - 2;
	return skill < 0 ? 0 : skill > 3 ? 3 : skill;
}

// The saber NPCs' enemy distance (NPC_AI_Jedi.c: centre distance less blade, 1.5 bbox widths and 16), so the NPC numbers
// (48, 96, 192, 256, 320) mean the same for a bot.
static float Bot_SaberAIEnemyDist(const bot_state_t* bs)
{
	const gentity_t* self = &g_entities[bs->client];
	float blade = 40.0f;

	if (self->client && self->client->saber[0].blade[0].lengthMax > 0.0f)
	{
		blade = self->client->saber[0].blade[0].lengthMax;
	}
	return bs->frame_Enemy_Len - (blade + self->r.maxs[0] * 1.5f + 16.0f);
}

// g_saberAIDefend: while the enemy swings his saber at me from close in, guard (a bot that isn't attacking blocks)
// instead of swinging back into his attack. Always against a swing spammer (fatigue at the HUD flash level); otherwise by
// skill, 50/65/80/90%, re-rolled every 400 ms. A riposte window (perfect parry) or a saber lock still attacks.
extern qboolean WP_SaberAISpamming(const gentity_t* enemy); // w_saberblocking.c (saber read pack, 2026-11-22)
extern qboolean WP_SaberClashParryHold(gentity_t* self, const gentity_t* enemy); // w_saberblocking.c (g_saberClashParry, 2026-12-12)
static qboolean Bot_SaberDefendFirst(const bot_state_t* bs)
{
	static const int hold_chance[4] = { 50, 65, 80, 90 };
	const int c = bs->client;
	const gentity_t* self = &g_entities[c];
	const gentity_t* enemy = bs->currentEnemy;
	const playerState_t* eps = NULL;
	vec3_t my_origin = { 0 }, enemy_origin = { 0 }, enemy_angles = { 0 };

	if (!g_saberAIDefend.integer || !self->client || self->client->ps.weapon != WP_SABER
		|| self->client->ps.saberInFlight || self->client->ps.saberHolstered == 2
		|| self->client->ps.saberLockTime > level.time)
	{
		return qfalse;
	}
	if (!enemy || !enemy->client || enemy->health <= 0 || enemy->client->ps.weapon != WP_SABER
		|| enemy->client->ps.saberInFlight || enemy->client->ps.saberHolstered == 2)
	{
		return qfalse;
	}
	if (Bot_SaberAIEnemyDist(bs) > 48.0f)
	{
		return qfalse;
	}
	if (self->client->ps.userInt3 & 1 << FLAG_RIPOSTEREADY)
	{// riposte window open: take it
		return qfalse;
	}
	eps = &enemy->client->ps;
	if (!PM_SaberInAttack(eps->saberMove) && !PM_SaberInStart(eps->saberMove) && !PM_SaberInSpecialAttack(eps->torsoAnim))
	{// he isn't swinging
		return qfalse;
	}
	VectorCopy(self->r.currentOrigin, my_origin);
	VectorCopy(enemy->r.currentOrigin, enemy_origin);
	VectorCopy(eps->viewangles, enemy_angles);
	if (!InFront(my_origin, enemy_origin, enemy_angles, 0.3f))
	{// not swinging at me
		return qfalse;
	}
	if (eps->saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH || WP_SaberAISpamming(enemy))
	{// a swing spammer (tired, or 4+ swings in 3 s: g_saberAISpamPunish): always guard, let his fatigue break him
		return qtrue;
	}
	if (s_botDefendRoll[c] > level.time + 400 || s_botDefendHold[c] > level.time + 400)
	{// left over from an earlier map
		s_botDefendRoll[c] = s_botDefendHold[c] = 0;
	}
	if (s_botDefendRoll[c] <= level.time)
	{
		s_botDefendRoll[c] = level.time + 400;
		if (Q_irand(1, 100) <= hold_chance[Bot_SaberAISkill(bs)])
		{
			s_botDefendHold[c] = level.time + 400;
			if (g_DebugSaberCombat.integer)
			{
				Com_Printf("(%d) DEFEND: bot %s holds guard vs swing (enemy fatigue %d)\n", level.time,
					self->client->pers.netname, eps->saberFatigueChainCount);
			}
		}
	}
	return s_botDefendHold[c] > level.time ? qtrue : qfalse;
}

// Is the bot backing off or meditating to recover (g_saberAIRecover)? No dash in at the enemy then.
static qboolean Bot_SaberRecovering(const bot_state_t* bs)
{
	return g_saberAIRecover.integer
		&& (s_botRecoverUntil[bs->client] > level.time || s_botMeditateUntil[bs->client] > level.time) ? qtrue : qfalse;
}

// Swinging, in a special attack or a kick: busy (as Jedi_SaberBusy)
static qboolean Bot_SaberBusy(const gclient_t* cl)
{
	return PM_SaberInAttack(cl->ps.saberMove) || PM_SaberInStart(cl->ps.saberMove)
		|| PM_SaberInSpecialAttack(cl->ps.torsoAnim) || PM_KickMove(cl->ps.saberMove) ? qtrue : qfalse;
}

// Back off from the enemy, facing him: straight back, else back-left / back-right, else sideways, whichever has 64 units
// of room and floor under it. qfalse: cornered.
static qboolean Bot_SaberBackOffMove(const bot_state_t* bs, bot_input_t* bi)
{
	const gentity_t* self = &g_entities[bs->client];
	vec3_t away = { 0 }, side = { 0 }, dirs[5] = { 0 }, mins = { 0 }, maxs = { 0 }, end = { 0 }, down = { 0 };
	trace_t tr = { 0 };
	int i = 0;

	VectorSubtract(self->r.currentOrigin, bs->currentEnemy->r.currentOrigin, away);
	away[2] = 0.0f;
	if (VectorNormalize(away) < 0.001f)
	{
		return qfalse;
	}
	VectorSet(side, -away[1], away[0], 0.0f);
	if (bs->meleeStrafeDir)
	{
		VectorScale(side, -1.0f, side);
	}
	VectorCopy(away, dirs[0]);
	VectorAdd(away, side, dirs[1]);
	VectorSubtract(away, side, dirs[2]);
	VectorCopy(side, dirs[3]);
	VectorScale(side, -1.0f, dirs[4]);

	VectorCopy(self->r.mins, mins);
	VectorCopy(self->r.maxs, maxs);
	mins[2] += STEPSIZE; // steps are fine

	for (i = 0; i < 5; i++)
	{
		VectorNormalize(dirs[i]);
		VectorMA(self->r.currentOrigin, 64.0f, dirs[i], end);
		trap->Trace(&tr, self->r.currentOrigin, mins, maxs, end, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid || tr.fraction < 0.9f)
		{
			continue;
		}
		VectorCopy(end, down);
		down[2] -= 64.0f;
		trap->Trace(&tr, end, NULL, NULL, down, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.fraction >= 1.0f)
		{// a drop: not that way
			continue;
		}
		bi->actionflags &= ~(ACTION_ATTACK | ACTION_ALT_ATTACK | ACTION_KICK | ACTION_WALK | ACTION_MOVEFORWARD
			| ACTION_MOVEBACK | ACTION_MOVELEFT | ACTION_MOVERIGHT);
		VectorCopy(dirs[i], bi->dir);
		bi->speed = 400;
		return qtrue;
	}
	return qfalse;
}

// Meditate for block points, saber off (BOTH_MEDITATE: a rest anim, so w_force.c gives the fast block point regen and
// lowers the mishap level), when the enemy is far enough (> 256) - as the NPCs' Jedi_CombatDistance section 4.
static qboolean Bot_SaberMeditateStart(const bot_state_t* bs, const float enemy_dist)
{
	const int c = bs->client;
	gentity_t* self = &g_entities[c];
	gclient_t* cl = self->client;

	if (enemy_dist <= 256.0f || s_botMeditateNext[c] > level.time || cl->ps.fd.blockPoints >= BLOCKPOINTS_THIRTY
		|| bs->currentEnemy->client->ps.weapon != WP_SABER || cl->ps.weaponTime > 0
		|| cl->ps.groundEntityNum == ENTITYNUM_NONE || cl->ps.saberInFlight || PM_InKnockDown(&cl->ps)
		|| cl->ps.saberLockTime > level.time || cl->ps.m_iVehicleNum || Bot_SaberBusy(cl)
		|| cl->ps.fd.forceGripCripple || self->watertype == CONTENTS_WATER)
	{
		return qfalse;
	}
	if (cl->ps.saberHolstered == 1 && cl->saber[1].model[0])
	{// turn off the second saber
		G_Sound(self, CHAN_WEAPON, cl->saber[1].soundOff);
	}
	else if (cl->ps.saberHolstered == 0)
	{
		G_Sound(self, CHAN_WEAPON, cl->saber[0].soundOff);
	}
	cl->ps.saberHolstered = 2;
	NPC_SetAnim(self, SETANIM_BOTH, BOTH_MEDITATE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	VectorClear(cl->ps.velocity);
	cl->ps.powerups[PW_MEDITATE] = level.time + cl->ps.torsoTimer + 3000;
	s_botMeditateUntil[c] = level.time + BOT_MEDITATE_MAX;
	s_botMeditateNext[c] = level.time + Q_irand(15000, 25000);
	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("bot %s meditates (block points %d)\n", cl->pers.netname, cl->ps.fd.blockPoints);
	}
	return qtrue;
}

// g_saberAIRecover: a saber bot low on block points (< 30) or on health (<= 1/3, with Force Heal to use) backs off for
// up to 3-4 s, facing the enemy, until it is 320+ from him; there it meditates for block points (enemy > 256), and the
// usual bot Force Heal heals it. An enemy that runs it down (< 96, in front) is fought, meditation stops when the enemy
// comes within 192, and a back-off can only start once every 30 s (easy) down to 15 s (hardest). qtrue: it took over
// the bot's input this frame.
static qboolean Bot_SaberRecover(bot_state_t* bs, bot_input_t* bi)
{
	const int c = bs->client;
	gentity_t* self = &g_entities[c];
	gclient_t* cl = self->client;
	const gentity_t* enemy = bs->currentEnemy;

	if (s_botRecoverUntil[c] > level.time + 4000 || s_botRecoverNext[c] > level.time + 30000
		|| s_botMeditateUntil[c] > level.time + BOT_MEDITATE_MAX || s_botMeditateNext[c] > level.time + 25000)
	{// left over from an earlier map
		s_botRecoverUntil[c] = s_botRecoverNext[c] = s_botMeditateUntil[c] = s_botMeditateNext[c] = 0;
	}

	if (!g_saberAIRecover.integer || !cl || self->health <= 0 || cl->ps.weapon != WP_SABER
		|| !enemy || !enemy->client || enemy->health <= 0)
	{
		if (s_botMeditateUntil[c] && cl && self->health > 0)
		{// was meditating: saber back on
			WP_ActivateSaber(self);
		}
		s_botRecoverUntil[c] = s_botMeditateUntil[c] = 0;
		return qfalse;
	}

	{
		const float enemy_dist = Bot_SaberAIEnemyDist(bs);

		// meditating
		if (s_botMeditateUntil[c])
		{
			if (cl->ps.legsAnim != BOTH_MEDITATE || enemy_dist < 192.0f || s_botMeditateUntil[c] <= level.time
				|| cl->ps.fd.blockPoints >= BLOCKPOINTS_FULL)
			{// get up (the enemy is coming, or done): the next move or button ends the pose (BOTH_MEDITATE_END)
				s_botMeditateUntil[c] = 0;
				WP_ActivateSaber(self);
				return qfalse;
			}
			bi->actionflags = 0;
			VectorClear(bi->dir);
			bi->speed = 0;
			return qtrue;
		}

		if (PM_InKnockDown(&cl->ps) || cl->ps.saberLockTime > level.time || cl->ps.saberInFlight || Bot_SaberBusy(cl))
		{
			return qfalse;
		}

		if (s_botRecoverUntil[c] <= level.time)
		{
			// not backing off: meditate now (enemy far, low on block points), or should it start backing off?
			const qboolean low_bp = cl->ps.fd.blockPoints < BLOCKPOINTS_THIRTY ? qtrue : qfalse;
			const qboolean low_health = self->health <= cl->ps.stats[STAT_MAX_HEALTH] / 3
				&& cl->ps.fd.forcePowersKnown & 1 << FP_HEAL && cl->ps.fd.forcePowerLevel[FP_HEAL] > FORCE_LEVEL_1
				&& cl->ps.fd.forcePower >= 25 ? qtrue : qfalse;

			s_botRecoverUntil[c] = 0;
			if (Bot_SaberMeditateStart(bs, enemy_dist))
			{
				bi->actionflags = 0;
				VectorClear(bi->dir);
				bi->speed = 0;
				return qtrue;
			}
			if ((!low_bp && !low_health) || enemy_dist >= 320.0f || s_botRecoverNext[c] > level.time)
			{
				return qfalse;
			}
			s_botRecoverUntil[c] = level.time + Q_irand(3000, 4000);
			s_botRecoverNext[c] = level.time + 30000 - 5000 * Bot_SaberAISkill(bs);
			if (g_DebugSaberCombat.integer)
			{
				Com_Printf("bot %s backs off to recover (%s)\n", cl->pers.netname, low_bp ? "block points" : "health");
			}
		}

		// backing off
		if (enemy_dist >= 320.0f)
		{// far enough: meditate here (if low on block points) next frame
			s_botRecoverUntil[c] = 0;
			return qfalse;
		}
		if (enemy_dist < 96.0f)
		{
			vec3_t enemy_origin = { 0 }, my_origin = { 0 }, my_angles = { 0 };
			VectorCopy(enemy->r.currentOrigin, enemy_origin);
			VectorCopy(self->r.currentOrigin, my_origin);
			VectorCopy(cl->ps.viewangles, my_angles);
			if (InFront(enemy_origin, my_origin, my_angles, 0.3f))
			{// run down: stand and fight
				s_botRecoverUntil[c] = 0;
				return qfalse;
			}
		}
		if (cl->ps.saberHolstered)
		{
			WP_ActivateSaber(self);
		}
		if (!Bot_SaberBackOffMove(bs, bi))
		{// cornered: stand and fight
			s_botRecoverUntil[c] = 0;
			return qfalse;
		}
		return qtrue;
	}
}

// g_saberAITactics (2026-11-09, DH: bots spam the force pull attack swing at the start of combat): the bots' push / pull
// "spam" timer is renewed on every frame, so after its first push a bot pulled whenever its force was above 75, and
// with a saber every pull opens the pull attack swing (PM_CheckPullAttack, bg_saber.c). A saber bot now picks push or
// pull at random, then waits 10-16 s (easy) .. 7-13 s (hardest) before the next one. Off: the old behaviour.
static int s_botPushPullNext[MAX_CLIENTS];

static qboolean Bot_PushPullTactics(const bot_state_t* bs)
{
	return g_saberAITactics.integer && bs->cur_ps.weapon == WP_SABER ? qtrue : qfalse;
}

static qboolean Bot_PushPullAllowed(const bot_state_t* bs)
{
	const int c = bs->client;

	if (!Bot_PushPullTactics(bs))
	{
		return qtrue;
	}
	if (s_botPushPullNext[c] > level.time + 16000)
	{// left over from an earlier map
		s_botPushPullNext[c] = 0;
	}
	return s_botPushPullNext[c] <= level.time ? qtrue : qfalse;
}

static void Bot_PushPullUsed(const bot_state_t* bs)
{
	if (Bot_PushPullTactics(bs))
	{
		s_botPushPullNext[bs->client] = level.time + Q_irand(10000, 16000) - 1000 * Bot_SaberAISkill(bs);
	}
}

#define BOT_TIMED_ACTION_HOLD	250		// ms a timed action (kick) holds its button
#define BOT_MELEE_SWING_RANGE	80.0f	// melee bots punch only this close
static qboolean bot_try_timed_action(
	bot_state_t* bs,
	int* next_time,
	int base_ms,
	float range,
	int action_flag)
{
	if (bot_thinklevel.integer < 0)
		return qfalse;

	const int now = level.time;
	int check_val = bot_thinklevel.integer;
	if (check_val <= 0)
		check_val = 1;
	const int interval = base_ms / check_val;

	// No enemy ? nothing to do (the cooldown keeps running)
	if (!bs->currentEnemy ||
		!bs->currentEnemy->client ||
		bs->currentEnemy->health <= 0 ||
		bs->currentEnemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	// Distance and visibility, every frame: the action (a kick, a slap with the saber thrown) only within range.
	// The cooldown used to return true for the whole interval without these checks, so after one kick the bot kept
	// kicking from any distance.
	const float dist = VectorDistance(
		g_entities[bs->cur_ps.clientNum].r.currentOrigin,
		bs->currentEnemy->r.currentOrigin);

	if (dist >= range || !visible(&g_entities[bs->cur_ps.clientNum], bs->currentEnemy))
	{
		return qfalse;
	}

	// Cooldown: hold the button only for the start of it (long enough to register the press)
	if (*next_time > now)
		return (now < *next_time - interval + BOT_TIMED_ACTION_HOLD) ? qtrue : qfalse;

	// Passed all checks ? schedule next time
	*next_time = now + interval;
	return qtrue;
}

static qboolean bot_should_walk_saber(bot_state_t* bs, bot_input_t* bi)
{
	const int client = bs->cur_ps.clientNum;

	// Saber only
	if (bs->cur_ps.weapon != WP_SABER)
		return qfalse;

	const gentity_t* self = &g_entities[client];
	const gentity_t* enemy = bs->currentEnemy;

	// Validate enemy before doing ANY distance or visibility checks
	if (!enemy || !enemy->client || enemy->health <= 0)
	{
		walktime[client] = 0;
		bi->actionflags &= ~ACTION_WALK;
		return qfalse;
	}

	// Don’t walk if we’re mid‑jump
	if (bs->jumpTime > level.time)
	{
		walktime[client] = 0;
		bi->actionflags &= ~ACTION_WALK;
		return qfalse;
	}

	// Now safe to compute distance
	const float dist = Distance(self->r.currentOrigin, enemy->r.currentOrigin);

	const qboolean closeEnough =
		(dist < 300.0f) ||
		(walktime[client] > level.time);

	if (!closeEnough)
	{
		walktime[client] = 0;
		bi->actionflags &= ~ACTION_WALK;
		return qfalse;
	}

	// Visibility check
	if (visible(self, enemy) || walktime[client] > level.time)
	{
		bi->actionflags |= ACTION_WALK;
		walktime[client] = level.time + 2000;

		// Auto‑unholster saber
		if (bs->cur_ps.saberHolstered)
		{
			bs->cur_ps.saberHolstered = 0;
		}
		// schedule a style switch 1.2 seconds after walking
		bs->nextStyleSwitchTime = level.time + 1200;

		return qtrue;
	}

	// Not visible → stop walking
	walktime[client] = 0;
	bi->actionflags &= ~ACTION_WALK;
	return qfalse;
}

static qboolean bot_should_walk(bot_state_t* bs, bot_input_t* bi)
{
	const int client = bs->cur_ps.clientNum;

	const gentity_t* self = &g_entities[client];
	const gentity_t* enemy = bs->currentEnemy;

	// Validate enemy before doing ANY distance or visibility checks
	if (!enemy || !enemy->client || enemy->health <= 0)
	{
		walktime[client] = 0;
		bi->actionflags &= ~ACTION_WALK;
		return qfalse;
	}

	// Don’t walk if we’re mid‑jump
	if (bs->jumpTime > level.time)
	{
		walktime[client] = 0;
		bi->actionflags &= ~ACTION_WALK;
		return qfalse;
	}

	// Now safe to compute distance
	const float dist = Distance(self->r.currentOrigin, enemy->r.currentOrigin);

	const qboolean closeEnough =
		(dist < 300.0f) ||
		(walktime[client] > level.time);

	if (!closeEnough)
	{
		walktime[client] = 0;
		bi->actionflags &= ~ACTION_WALK;
		return qfalse;
	}

	// Visibility check
	if (visible(self, enemy) || walktime[client] > level.time)
	{
		bi->actionflags |= ACTION_WALK;
		walktime[client] = level.time + 2000;
		return qtrue;
	}

	// Not visible → stop walking
	walktime[client] = 0;
	bi->actionflags &= ~ACTION_WALK;
	return qfalse;
}

static qboolean bot_in_saber_engagement(bot_state_t* bs)
{
	if (bs->cur_ps.weapon != WP_SABER)
		return qfalse;

	gentity_t* self = &g_entities[bs->cur_ps.clientNum];
	gentity_t* enemy = bs->currentEnemy;

	if (!enemy || !enemy->client || enemy->health <= 0)
		return qfalse;

	if (bs->jumpTime > level.time)
		return qfalse;

	if (!visible(self, enemy))
		return qfalse;

	if (Distance(self->r.currentOrigin, enemy->r.currentOrigin) >= 300.0f)
		return qfalse;

	return qtrue;
}

// SJE: a droid bot (gonk, mouse droid, R2, R5, protocol droid: no weapon) has a droid's brain, like SP's droids (Droid_Patrol): it never
// takes an enemy or attacks, it walks the waypoints and now and then stops for a while. (It ran the fighter AI: it chased
// players, "fired" its no-weapon and slid along in strafe / combat anims a droid does not have.)
static qboolean bot_is_droid(const bot_state_t* bs)
{
	const int bc = g_entities[bs->client].s.botclass;
	return bc == BCLASS_GONK || bc == BCLASS_MOUSE || bc == BCLASS_R2D2 || bc == BCLASS_R5D2 || bc == BCLASS_PROTOCOL ? qtrue : qfalse;
}

static void bot_droid_input(const bot_state_t* bs, bot_input_t* bi)
{
	static int pauseUntil[MAX_CLIENTS], nextPause[MAX_CLIENTS];
	const int c = bs->client;

	bi->actionflags &= ~(ACTION_ATTACK | ACTION_ALT_ATTACK | ACTION_KICK | ACTION_FORCEPOWER | ACTION_BLOCK | ACTION_GLOAT
		| ACTION_FLOURISH | ACTION_GESTURE | ACTION_JUMP | ACTION_DELAYEDJUMP | ACTION_CROUCH);
	bi->actionflags |= ACTION_WALK;
	if (nextPause[c] > level.time + 60000 || pauseUntil[c] > level.time + 60000)
	{
		nextPause[c] = pauseUntil[c] = 0; // left over from an earlier map
	}
	if (level.time >= nextPause[c])
	{
		pauseUntil[c] = level.time + Q_irand(1500, 3500);
		nextPause[c] = pauseUntil[c] + Q_irand(6000, 14000);
	}
	if (level.time < pauseUntil[c])
	{
		bi->speed = 0;
		bi->actionflags &= ~(ACTION_MOVEFORWARD | ACTION_MOVEBACK | ACTION_MOVELEFT | ACTION_MOVERIGHT | ACTION_MOVEUP
			| ACTION_MOVEDOWN);
	}
}

extern qboolean WP_SaberBotBlockedWait(const gentity_t* bot); // w_saberblocking.c (2026-11-10)

qboolean Bot_StabDownWanted(const int client); // item 368, below
qboolean Bot_DFAWanted(const int client); // item 369, below

// Missions (GT_SINGLE_PLAYER, bot_missionRevive 1, 2026-11-22): a bot goes to the nearest downed teammate within 1536
// units and holds USE next to him until he is up (g_target.c: USE held 3 s within 96 units). Not while he is downed
// himself, or while an enemy is in sight within 768 units (he fights first).
static int bot_revive_hold[MAX_CLIENTS]; // client number + 1 of the teammate being revived this frame, 0 = none
static void bot_moveto(bot_state_t* bs, qboolean strafe);

static qboolean bot_mission_revive_think(bot_state_t* bs)
{
	const gentity_t* self = &g_entities[bs->client];
	int best = -1;
	float best_dist = 1536.0f;
	vec3_t dir = { 0 };

	if (!bot_missionRevive.integer || level.gametype != GT_SINGLE_PLAYER || !self->client || self->health < 1
		|| bot_is_droid(bs) || G_MissionIsDowned(bs->client))
	{
		return qfalse;
	}
	if (bs->currentEnemy && bs->frame_Enemy_Vis && bs->frame_Enemy_Len < 768)
	{
		return qfalse;
	}
	for (int i = 0; i < level.maxclients; i++)
	{
		const gentity_t* other = &g_entities[i];

		if (i == bs->client || !other->inuse || !other->client || !G_MissionIsDowned(i))
		{
			continue;
		}
		const float dist = Distance(bs->origin, other->client->ps.origin);

		if (dist < best_dist)
		{
			best_dist = dist;
			best = i;
		}
	}
	if (best < 0)
	{
		return qfalse;
	}

	VectorCopy(g_entities[best].client->ps.origin, bs->DestPosition);
	if (best_dist > 56.0f)
	{
		bot_moveto(bs, qfalse);
	}
	VectorSubtract(bs->DestPosition, bs->eye, dir);
	vectoangles(dir, bs->goalAngles);
	VectorCopy(bs->goalAngles, bs->ideal_viewangles);

	if (best_dist < 90.0f)
	{
		bot_revive_hold[bs->client] = best + 1;
	}
	return qtrue;
}

static void bot_update_input(bot_state_t* bs, const int time, const int elapsed_time)
{
	bot_input_t bi = { 0 };
	const int client = bs->cur_ps.clientNum;

	// Apply delta angles
	bot_apply_delta_angles(bs);

	// View angle update
	const float t = (bs->cur_ps.weapon == WP_SABER)
		? (2.0f * (float)elapsed_time / 1000.0f)
		: ((float)elapsed_time / 1000.0f);

	bot_change_view_angles(bs, t);

	// Retrieve bot input
	trap->EA_GetInput(bs->client, (float)time / 1000.0f, &bi);

	// Respawn hack
	if (bi.actionflags & ACTION_RESPAWN)
	{
		if (bs->lastucmd.buttons & BUTTON_ATTACK)
			bi.actionflags &= ~(ACTION_RESPAWN | ACTION_ATTACK);
	}

	// Saber walk logic

	// Timed actions (kick, gloat, flourish)
	if (bot_try_timed_action(bs, &next_kick[client], 20000, SABER_KICK_RANGE, ACTION_KICK))
		bi.actionflags |= ACTION_KICK;

	// Saber engagement emote system
	if (bot_in_saber_engagement(bs))
	{
		// Only choose an emote if:
		// 1) No emote chosen for this engagement
		// 2) Global cooldown expired
		if (bs->saberEngageEmote == 0 &&
			level.time >= bs->nextSaberEmoteTime)
		{
			bs->saberEngageStartTime = level.time;

			int r = rand() % 10;

			if (r < 3)
				bs->saberEngageEmote = ACTION_GLOAT;
			else if (r < 5)
				bs->saberEngageEmote = ACTION_FLOURISH;
			else
				bs->saberEngageEmote = 0; // no emote this time

			// Set global cooldown (2 minutes)
			bs->nextSaberEmoteTime = level.time + 120000;
		}

		// Trigger the chosen emote ONCE, only if not attacking
		if (bs->saberEngageEmote &&
			!bs->doAttack &&
			!bs->doAltAttack &&
			bs->jumpTime <= level.time)
		{
			bi.actionflags |= bs->saberEngageEmote;

			// Prevent repeating it every frame
			bs->saberEngageEmote = 0;
		}
	}
	else
	{
		// Left saber range → reset for next engagement
		bs->saberEngageEmote = 0;
	}

	// ------------------------------------------------------------
	// WALKING LOGIC
	// ------------------------------------------------------------

	// 1. Saber combat walking logic
	if (bs->cur_ps.weapon == WP_SABER)
	{
		bot_should_walk_saber(bs, &bi);
	}

	// 2. Force-only bots always use walking logic
	else if (g_entities[bs->client].client != NULL &&
		(g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER ||
			g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER))
	{
		bot_should_walk(bs, &bi);
	}

	// 3. Gun bots: walk when alt-firing
	// (Distance and visibility handled inside bot_should_walk)
	else if (bs->cur_ps.weapon != WP_MELEE &&
		bs->cur_ps.weapon != WP_SABER &&
		bs->doAltAttack == qtrue)
	{
		bot_should_walk(bs, &bi);
	}

	// Manual overrides
	if (bs->doWalk)       bi.actionflags |= ACTION_WALK;
	if (bs->doBotKick)    bi.actionflags |= ACTION_KICK;
	if (bi.actionflags & ACTION_KICK && !Bot_SaberKickGoodMoment(bs))
	{// g_saberAITactics: vs a human player only when he turtles or is low on block points (2026-11-09)
		bi.actionflags &= ~ACTION_KICK;
	}
	Bot_TooCloseShove(bs, &bi); // too close too long: kick / hilt bash / slap
	if (bs->doBotGesture) bi.actionflags |= ACTION_GESTURE;
	if (bs->doBotBlock && bs->cur_ps.weapon == WP_SABER)
		bi.actionflags |= ACTION_BLOCK;

	// saber bots (2026-11-09): recover (g_saberAIRecover) and defend first (g_saberAIDefend), as the saber NPCs
	if (!Bot_SaberRecover(bs, &bi) && bi.actionflags & (ACTION_ATTACK | ACTION_ALT_ATTACK) && Bot_SaberDefendFirst(bs))
	{// guard against his swing, don't attack into it
		bi.actionflags &= ~(ACTION_ATTACK | ACTION_ALT_ATTACK);
	}
	// g_saberClashParry (2026-12-12): a run of clashes: hold the swing and guard for his next one
	if (bi.actionflags & (ACTION_ATTACK | ACTION_ALT_ATTACK) && bs->cur_ps.weapon == WP_SABER
		&& WP_SaberClashParryHold(&g_entities[bs->client], bs->currentEnemy))
	{
		bi.actionflags &= ~(ACTION_ATTACK | ACTION_ALT_ATTACK);
	}

	// 2026-11-10 (DH: bots must not swing spam): a blocked bot doesn't swing again before the blocker has finished his
	// block animation (at most 1.5 s, WP_SaberBotBlockedWait in w_saberblocking.c)
	if (bi.actionflags & ACTION_ATTACK && bs->cur_ps.weapon == WP_SABER && WP_SaberBotBlockedWait(&g_entities[bs->client]))
	{
		bi.actionflags &= ~ACTION_ATTACK;
	}

	if (Bot_StabDownWanted(client))
	{// going for a ground stab (item 368): no kick, shove, block or alt attack
		bi.actionflags &= ~(ACTION_KICK | ACTION_BLOCK | ACTION_ALT_ATTACK);
	}

	if (Bot_DFAWanted(client))
	{// leaping into a DFA (item 369): attack only, no kick, shove, block or alt attack
		bi.actionflags &= ~(ACTION_KICK | ACTION_BLOCK | ACTION_ALT_ATTACK);
		bi.actionflags |= ACTION_ATTACK;
	}

	// Force selection
	bi.forcesel = level.clients[bs->client].ps.fd.forcePowerSelected;
	if (bot_is_droid(bs))
	{
		bot_droid_input(bs, &bi);
	}

	// Convert to usercmd
	BotInputToUserCommand(bs, &bi, &bs->lastucmd, bs->cur_ps.delta_angles, time, bs->noUseTime);

	// keep out of a laid det pack's blast (2026-12-03, shared/game/NPC.c)
	G_DetPackAvoidMove(&g_entities[bs->client], &bs->lastucmd);

	if (bot_revive_hold[bs->client])
	{// Missions revive (bot_mission_revive_think): hold USE next to the downed teammate (g_target.c G_MissionThink)
		bs->lastucmd.buttons |= BUTTON_USE;
	}

	if (Bot_StabDownWanted(client))
	{// the stab needs forward and no sideways move (bg_saber.c PM_SaberAttackForMovement), item 368
		bs->lastucmd.forwardmove = 127;
		bs->lastucmd.rightmove = 0;
		bs->lastucmd.upmove = 0;
	}

	if (Bot_DFAWanted(client))
	{// the DFA needs attack with forward and nothing else (PM_Can_Do_Kill_Move), item 369
		bs->lastucmd.forwardmove = 127;
		bs->lastucmd.rightmove = 0;
		bs->lastucmd.upmove = 0;
	}

	// Unapply delta angles
	bot_unapply_delta_angles(bs);
}

/*
==============
RemoveColorEscapeSequences
==============
*/
static void remove_color_escape_sequences(char* text)
{
	int l = 0;
	for (int i = 0; text[i]; i++)
	{
		if (Q_IsColorStringExt(&text[i]))
		{
			i++;
			continue;
		}
		if (text[i] > 0x7E)
			continue;
		text[l++] = text[i];
	}
	text[l] = '\0';
}

/*
=====================================================================================================================
Ragnos' scepter for the Possessed Tavion bot (2026-10-23)

SP's WP_SCEPTER (code/game/AI_Jedi.cpp: Tavion_StartScepterBeam, Tavion_StartScepterSlam, Tavion_ScepterDamage,
Tavion_ScepterSlam and the BOTH_SCEPTER_* / BOTH_TAVION_SCEPTERGROUND steps of the Jedi special anims) for MP bots.

MP has no free weapon number for it (MovieDuels' weapon bits are all used), so here the scepter is not a weapon:
EF2_SCEPTER on the bot (G_ScepterSpawnCheck, from ClientSpawn) says she holds it. The cgame puts its model in her
left hand and plays its warmup and beam effects on its tip (cg_players.c, CG_ScepterUpdate). The attacks are SP's:
- close in (enemy_dist <= SCEPTER_SLAM_DIST; SP: <= 0, 1 in 21): SCEPTER_SLAM_CHANCE every 100 ms of the ground slam,
  BOTH_TAVION_SCEPTERGROUND. 1.2 s before its end the scepter hits the ground: everything within 300 is thrown
  and knocked down, 20-30 damage within 150, breakables take 100
- at range (up to SCEPTER_BEAM_DIST; SP: 50-384, 1 in 21): SCEPTER_BEAM_CHANCE of the beam, BOTH_SCEPTER_START, _HOLD, _STOP: from the
  scepter's tip, 512 long, following the scepter as the anim sweeps it; a hit does 10-20 x (skill + 1) damage, throws
  and 1 time in 3 knocks down (SP's g_spskill: the bot's skill, 1-2 easy, 3 medium, 4-5 hard)
After each attack: SCEPTER_COOLDOWN ms with the sword only (DH 2026-10-24).
enemy_dist is SP's: the distance less her saber length, 1.5 x her width and 16. While an attack plays she stands
still and only turns to her enemy (SP: PMF_TIME_KNOCKBACK, pm_time and NPC_FaceEnemy; here her moves and buttons
are cleared, bot_scepter_cmd). The beam's loop sound is G_SetClientSound's (g_active.c).
Damage is MOD_FORCE_DARK (SP used MOD_SABER for the beam, but MP's MOD_SABER does 4x damage to non Jedi, and
MOD_EXPLOSIVE_SPLASH for the slam, which MP does not have). Teammates are left alone in team games.
The scepter's tip and handle come from her server model: the scepter model is in its slot 2 too, bolted to her left
hand as in the cgame, and its "*flash" / "*weapon" bolts are read straight off it (bot_scepter_bolt, 2026-10-24);
without the model they are her left hand and her view.
=====================================================================================================================
*/
#define SCEPTER_BEAM_RANGE		512.0f
#define SCEPTER_SLAM_RADIUS		300.0f
// her attack pattern (DH 2026-10-24): the beam is her ranged attack, the slam her close one, then a cooldown with the
// sword only. The rolls are every 100 ms while she can start an attack (SP rolled 1 in 21 for both)
#define SCEPTER_SLAM_DIST		50.0f		// enemy_dist (SP's: less saber length and widths) up to this: the slam
#define SCEPTER_BEAM_DIST		480.0f		// enemy_dist up to this (the beam reaches 512 from the tip): the beam
#define SCEPTER_SLAM_CHANCE		4			// 1 chance in 4 per roll
#define SCEPTER_BEAM_CHANCE		8			// 1 chance in 8 per roll
#define SCEPTER_COOLDOWN		6000		// ms of sword only after an attack ends
#define SCEPTER_BEAM_TURN		90.0f		// degrees a second her aim (and the beam) turns after her enemy while she attacks

extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
extern qboolean G_EntIsBreakable(int entityNum);
extern qboolean PM_InRoll(const playerState_t* ps);

static int scepterNextCheck[MAX_CLIENTS];		// next attack roll
static int scepterCooldown[MAX_CLIENTS];		// sword only until then (SCEPTER_COOLDOWN after her last attack)
static int scepterAimTime[MAX_CLIENTS];		// her last aim turn (bot_scepter_think)
static qboolean scepterWasAttacking[MAX_CLIENTS];	// she was in an attack last frame
static int scepterNextDamage[MAX_CLIENTS];		// next beam damage check
static qboolean scepterSlamDone[MAX_CLIENTS];	// this slam has hit the ground (SP: NPC->count)

static qboolean scepterModelTried = qfalse;
static void* scepterG2 = NULL;					// the scepter model, copied into her server ghoul2 slot 2 (bot_scepter_attach)
static int scepterFlashBolt = -1;				// its "*flash" bolt (the tip), in the copy too
static int scepterHandleBolt = -1;				// its "*weapon" bolt (the slam's handle)

static qboolean bot_scepter_model(const char* model)
{
	// the models that get the scepter (bots only): SP's tavion_sith_sword NPC (customSkin possessed)
	return model && !Q_stricmp(model, "tavion_new/possessed") ? qtrue : qfalse;
}

static qboolean bot_scepter_anim(const int anim)
{
	return anim == BOTH_SCEPTER_START || anim == BOTH_SCEPTER_HOLD || anim == BOTH_SCEPTER_STOP
		|| anim == BOTH_TAVION_SCEPTERGROUND ? qtrue : qfalse;
}

// SP's g_spskill for a bot: 0 (easy) for bot skill 1-2, 1 (medium) for 3, 2 (hard) for 4-5
static int bot_scepter_skill(const int clientNum)
{
	const bot_state_t* bs = clientNum >= 0 && clientNum < MAX_CLIENTS ? botstates[clientNum] : NULL;
	const float skill = bs && bs->inuse ? bs->settings.skill : 3.0f;

	if (skill <= 2.0f)
	{
		return 0;
	}
	if (skill < 4.0f)
	{
		return 1;
	}
	return 2;
}

// the scepter model: SP's WP_SCEPTER world model, models/weapons2/sith_scepter/sith_scepter_w.glm (its *weapon and *flash
// tags are the handle and the tip). weapons.dat's sith_scepter.md3 is the first person (view) model: an .md3 is not a
// Ghoul2 model, so it can't be bolted to her hand or carry the beam effects (MP's rule, as for every weapon: the world
// model is the .md3's name with _w.glm). If that file is not there, the scepter folders are searched for a .glm, a
// world model (_w) before others, never sith_scepter_only.glm (an unused model on its own skeleton) (2026-10-24)
static const char* bot_ScepterModelPath(void)
{
	static char path[MAX_QPATH];
	static qboolean searched = qfalse;
	static const char* const worldModel = "models/weapons2/sith_scepter/sith_scepter_w.glm";
	char list[4096] = { 0 };
	char dirList[8192] = { 0 };
	fileHandle_t f = 0;

	if (searched)
	{
		return path[0] ? path : NULL;
	}
	searched = qtrue;
	path[0] = '\0';

	if (trap->FS_Open(worldModel, &f, FS_READ) > 0)
	{
		Q_strncpyz(path, worldModel, sizeof path);
	}
	if (f)
	{
		trap->FS_Close(f);
	}

	for (int pass = 0; pass < 2 && !path[0]; pass++)
	{
		const int numDirs = pass ? trap->FS_GetFileList("models/weapons2", "/", dirList, sizeof dirList) : 1;
		const char* dirName = dirList;

		for (int d = 0; d < numDirs && !path[0]; d++)
		{
			char dir[MAX_QPATH] = { 0 };

			if (pass)
			{
				const char* name = dirName;
				dirName += strlen(dirName) + 1;
				if (!Q_stristr(name, "scepter") || !Q_stricmp(name, "sith_scepter"))
				{
					continue; // sith_scepter itself was the first pass
				}
				Com_sprintf(dir, sizeof dir, "models/weapons2/%s", name);
			}
			else
			{
				Q_strncpyz(dir, "models/weapons2/sith_scepter", sizeof dir);
			}

			const int numFiles = trap->FS_GetFileList(dir, ".glm", list, sizeof list);
			const char* file = list;
			const char* pick = NULL;
			int pickScore = -1;

			for (int i = 0; i < numFiles; i++, file += strlen(file) + 1)
			{
				if (Q_stristr(file, "_only"))
				{
					continue;
				}
				const int score = (Q_stristr(file, "_w.glm") ? 2 : 0) + (Q_stristr(file, "scepter") ? 1 : 0);
				if (score > pickScore)
				{
					pick = file;
					pickScore = score;
				}
			}
			if (pick)
			{
				Com_sprintf(path, sizeof path, "%s/%s", dir, pick);
			}
		}
	}

	if (path[0])
	{
		Com_Printf("sith_scepter: %s\n", path);
		return path;
	}
	Com_Printf(S_COLOR_YELLOW "sith_scepter: no scepter model found (%s)\n", worldModel);
	return NULL;
}

// the scepter model, once: bolted to bolt 1 of the model it is copied into (her "*l_hand", SetupGameGhoul2Model)
static void bot_scepter_load_model(void)
{
	if (scepterModelTried)
	{
		return;
	}
	scepterModelTried = qtrue;

	const char* model = bot_ScepterModelPath();
	if (model)
	{
		trap->G2API_InitGhoul2Model(&scepterG2, model, 0, 0, 0, 0, 0);
	}
	if (!scepterG2)
	{
		Com_Printf(S_COLOR_YELLOW "Scepter: no model, the beam and slam come from the left hand\n");
		return;
	}
	trap->G2API_SetBoltInfo(scepterG2, 0, 1);
	scepterFlashBolt = trap->G2API_AddBolt(scepterG2, 0, "*flash");
	scepterHandleBolt = trap->G2API_AddBolt(scepterG2, 0, "*weapon");
}

// G_ShutdownGame
void G_ScepterShutdown(void)
{
	if (scepterG2 && trap->G2API_HaveWeGhoul2Models(scepterG2))
	{
		trap->G2API_CleanGhoul2Models(&scepterG2);
	}
	scepterG2 = NULL;
	scepterModelTried = qfalse;
	scepterFlashBolt = scepterHandleBolt = -1;
}

// the scepter in her server model too, slot 2 (a single saber user's free slot, as in the cgame), so its tip and handle
// are the real ones as the anims move it (SP: the NPC's weaponModel[1] and genericBolt1). Her ghoul2 is rebuilt on
// a model change, so this is checked each time
static qboolean bot_scepter_attach(gentity_t* self)
{
	bot_scepter_load_model();
	if (!scepterG2 || !self->ghoul2 || self->client->saber[1].model[0])
	{
		return qfalse;
	}
	if (!trap->G2API_HasGhoul2ModelOnIndex(&self->ghoul2, 2))
	{
		trap->G2API_CopySpecificGhoul2Model(scepterG2, 0, self->ghoul2, 2);
	}
	return trap->G2API_HasGhoul2ModelOnIndex(&self->ghoul2, 2) ? qtrue : qfalse;
}

// where the scepter's tip (tip qtrue) or handle is at time, and which way the tip points (SP: the scepter model's
// "*flash" / "*weapon" bolt, ORIGIN and NEGATIVE_X); without the model, her left hand and her view
static qboolean bot_scepter_bolt(gentity_t* self, const int time, const qboolean tip, vec3_t org, vec3_t dir)
{
	mdxaBone_t bolt = { 0 };
	vec3_t angles = { 0 };
	int model = 2;
	int boltNum = tip ? scepterFlashBolt : scepterHandleBolt;

	if (!self->client || !self->ghoul2)
	{
		return qfalse;
	}

	if (!bot_scepter_attach(self) || boltNum < 0)
	{
		model = 0;
		boltNum = trap->G2API_AddBolt(self->ghoul2, 0, "*l_hand");
		if (boltNum < 0)
		{
			return qfalse;
		}
	}

	VectorSet(angles, 0.0f, self->client->ps.viewangles[YAW], 0.0f);
	if (!trap->G2API_GetBoltMatrix(self->ghoul2, model, boltNum, &bolt, angles, self->client->ps.origin, time, NULL,
		self->modelScale))
	{
		return qfalse;
	}

	BG_GiveMeVectorFromMatrix(&bolt, ORIGIN, org);
	if (dir)
	{
		// at what she looks at, not along the staff as SP: MD's hold anim points the staff up and away in MP and the
		// beam missed by far (DH 2026-10-24). Her view follows her enemy at SCEPTER_BEAM_TURN (bot_scepter_think),
		// and the cgame aims the beam the same way (CG_ScepterBeam)
		vec3_t eye = { 0 }, fwd = { 0 }, end = { 0 };
		trace_t tr = { 0 };

		VectorCopy(self->client->ps.origin, eye);
		eye[2] += self->client->ps.viewheight;
		AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
		VectorMA(eye, 2048.0f, fwd, end);
		trap->Trace(&tr, eye, NULL, NULL, end, self->s.number, MASK_SHOT, qfalse, 0, 0);
		VectorSubtract(tr.endpos, org, dir);
		if (VectorNormalize(dir) < 1.0f)
		{
			VectorCopy(fwd, dir);
		}
	}
	return qtrue;
}

qboolean G_ScepterBolt(gentity_t* self, const int time, const qboolean tip, vec3_t org, vec3_t dir)
{
	return bot_scepter_bolt(self, time, tip, org, dir);
}

// SP's Tavion_ScepterDamage: the beam, three samples 25 ms apart so its sweep doesn't skip past anyone
static void bot_scepter_beam_damage(gentity_t* self, const gentity_t* enemy)
{
	qboolean hit = qfalse;
	qboolean impact = qfalse;
	int lastHit = ENTITYNUM_NONE;
	const int skill = bot_scepter_skill(self->s.number);

	for (int time = level.time - 25; time <= level.time + 25 && !hit; time += 25)
	{
		vec3_t base = { 0 }, dir = { 0 }, tip = { 0 };
		trace_t trace = { 0 };

		if (!bot_scepter_bolt(self, time, qtrue, base, dir))
		{
			return;
		}
		VectorMA(base, SCEPTER_BEAM_RANGE, dir, tip);
		trap->Trace(&trace, base, vec3_origin, vec3_origin, tip, self->s.number, MASK_SHOT, qfalse, 0, 0);
		if (trace.fraction >= 1.0f || trace.entityNum == ENTITYNUM_NONE)
		{
			continue;
		}

		gentity_t* traceEnt = &g_entities[trace.entityNum];

		if (!impact)
		{
			// SP played this for every sample; once a check is plenty of events
			G_PlayEffectID(G_EffectIndex("scepter/impact.efx"), trace.endpos, trace.plane.normal);
			impact = qtrue;
		}

		if (traceEnt->takedamage
			&& trace.entityNum != lastHit
			&& traceEnt != self
			&& (!traceEnt->client || traceEnt == enemy || !OnSameTeam(self, traceEnt)))
		{
			const int dmg = Q_irand(10, 20) * (skill + 1);

			G_Damage(traceEnt, self, self, dir, trace.endpos, dmg, DAMAGE_NO_KNOCKBACK, MOD_FORCE_DARK);
			if (traceEnt->client && traceEnt->inuse)
			{
				G_Throw(traceEnt, dir, Q_flrand(50.0f, 80.0f));
				if (traceEnt->health > 0 && !Q_irand(0, 2))
				{
					G_Knockdown(traceEnt, self, dir, 300, qtrue);
				}
			}
			hit = qtrue;
			lastHit = trace.entityNum;
		}
	}
}

// SP's Tavion_ScepterSlam
static void bot_scepter_slam(gentity_t* self)
{
	static int radiusEnts[128];
	vec3_t handle = { 0 }, bottom = { 0 }, mins = { 0 }, maxs = { 0 };
	trace_t trace = { 0 };
	const float halfRad = SCEPTER_SLAM_RADIUS / 2.0f;
	const int skill = bot_scepter_skill(self->s.number);

	if (!bot_scepter_bolt(self, level.time, qfalse, handle, NULL))
	{
		return;
	}
	VectorCopy(handle, bottom);
	bottom[2] -= 128.0f;
	trap->Trace(&trace, handle, vec3_origin, vec3_origin, bottom, self->s.number, MASK_SHOT, qfalse, 0, 0);
	G_PlayEffectID(G_EffectIndex("scepter/slam.efx"), trace.endpos, trace.plane.normal);

	for (int i = 0; i < 3; i++)
	{
		mins[i] = trace.endpos[i] - SCEPTER_SLAM_RADIUS;
		maxs[i] = trace.endpos[i] + SCEPTER_SLAM_RADIUS;
	}

	const int numEnts = trap->EntitiesInBox(mins, maxs, radiusEnts, 128);

	for (int i = 0; i < numEnts; i++)
	{
		gentity_t* radiusEnt = NULL;
		vec3_t entDir = { 0 };

		if (radiusEnts[i] < 0 || radiusEnts[i] >= MAX_GENTITIES)
		{
			continue;
		}
		radiusEnt = &g_entities[radiusEnts[i]];

		if (!radiusEnt->inuse || radiusEnt == self || radiusEnt->flags & FL_NO_KNOCKBACK)
		{
			continue;
		}

		if (!radiusEnt->client)
		{
			// breakables in range take some damage too
			if (G_EntIsBreakable(radiusEnt->s.number))
			{
				G_Damage(radiusEnt, self, self, NULL, radiusEnt->r.currentOrigin, 100, 0, MOD_FORCE_DARK);
			}
			continue;
		}

		if (radiusEnt->client->ps.eFlags2 & EF2_HELD_BY_MONSTER || OnSameTeam(self, radiusEnt))
		{
			continue;
		}

		VectorSubtract(radiusEnt->r.currentOrigin, trace.endpos, entDir);
		const float dist = VectorNormalize(entDir);
		if (dist > SCEPTER_SLAM_RADIUS)
		{
			continue;
		}

		if (dist < halfRad)
		{
			// close enough to be hurt, too
			G_Damage(radiusEnt, self, self, NULL, radiusEnt->r.currentOrigin, Q_irand(20, 30), DAMAGE_NO_KNOCKBACK,
				MOD_FORCE_DARK);
			if (!radiusEnt->inuse || !radiusEnt->client)
			{
				continue;
			}
		}

		if (radiusEnt->client->NPC_class != CLASS_RANCOR && radiusEnt->client->NPC_class != CLASS_ATST)
		{
			float throwStr = 0;

			if (skill > 1)
			{
				throwStr = 10.0f + (SCEPTER_SLAM_RADIUS - dist) / 2.0f;
				if (throwStr > 150.0f)
				{
					throwStr = 150.0f;
				}
			}
			else
			{
				throwStr = 10.0f + (SCEPTER_SLAM_RADIUS - dist) / 4.0f;
				if (throwStr > 85.0f)
				{
					throwStr = 85.0f;
				}
			}
			entDir[2] += 0.1f;
			VectorNormalize(entDir);
			G_Throw(radiusEnt, entDir, throwStr);
			if (radiusEnt->health > 0
				&& (dist < halfRad || radiusEnt->client->ps.groundEntityNum != ENTITYNUM_NONE))
			{
				// within reach of the scepter, or on the shaking ground
				G_Knockdown(radiusEnt, self, vec3_origin, 500, qtrue);
			}
		}
	}
}

// SP: an NPC_SetAnim with OVERRIDE | HOLD, plus the stand-still lock (pm_time + PMF_TIME_KNOCKBACK, no velocity)
static void bot_scepter_set_anim(gentity_t* self, const int anim, const int addTime)
{
	gclient_t* cl = self->client;

	cl->ps.legsTimer = cl->ps.torsoTimer = 0;
	G_SetAnim(self, NULL, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	cl->ps.torsoTimer += addTime;
	cl->ps.pm_time = cl->ps.torsoTimer;
	cl->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	cl->ps.weaponTime = cl->ps.torsoTimer;
	cl->ps.saberMove = cl->ps.saberBounceMove = LS_READY;
	cl->ps.saberBlocked = BLOCKED_NONE;
	VectorClear(cl->ps.velocity);
	self->painDebounceTime = level.time + cl->ps.torsoTimer;
}

// is she in one of her scepter attacks (an anim that still plays, or a step still to take)
static qboolean bot_scepter_attacking(const gentity_t* self)
{
	const gclient_t* cl = self->client;

	if (!cl || !(cl->ps.eFlags2 & EF2_SCEPTER) || self->health <= 0 || cl->ps.pm_type == PM_DEAD)
	{
		return qfalse;
	}
	if (cl->ps.torsoAnim == BOTH_SCEPTER_START || cl->ps.torsoAnim == BOTH_SCEPTER_HOLD)
	{
		return qtrue; // the next step comes from bot_scepter_frame
	}
	return bot_scepter_anim(cl->ps.torsoAnim) && cl->ps.torsoTimer > 0 ? qtrue : qfalse;
}

// can she start an attack now (a free moment on the ground, as SP's Jedi_CombatDistance)
static qboolean bot_scepter_can_start(const gentity_t* self)
{
	const gclient_t* cl = self->client;
	const animation_t* anims = bgAllAnims[self->localAnimIndex].anims;

	if (cl->ps.weapon != WP_SABER
		|| cl->ps.saberInFlight
		|| cl->ps.groundEntityNum == ENTITYNUM_NONE
		|| cl->ps.m_iVehicleNum
		|| cl->ps.saberLockTime > level.time
		|| cl->ps.weaponTime > 0
		|| cl->ps.torsoTimer > 0
		|| cl->ps.legsTimer > 0
		|| cl->ps.fd.forceGripBeingGripped > level.time
		|| cl->ps.eFlags2 & EF2_HELD_BY_MONSTER
		|| cl->ps.userInt3 & 1 << FLAG_FROZEN
		|| PM_InKnockDown(&cl->ps)
		|| PM_InRoll(&cl->ps))
	{
		return qfalse;
	}

	// her model must have the scepter anims
	if (!anims[BOTH_SCEPTER_START].numFrames || !anims[BOTH_SCEPTER_HOLD].numFrames
		|| !anims[BOTH_SCEPTER_STOP].numFrames || !anims[BOTH_TAVION_SCEPTERGROUND].numFrames)
	{
		return qfalse;
	}
	return qtrue;
}

// SP's Jedi_CombatDistance: now and then, the slam close in or the beam at mid range
static void bot_scepter_try_attack(bot_state_t* bs, gentity_t* self)
{
	const int n = self->s.number;
	const gentity_t* enemy = bs->currentEnemy;
	vec3_t eye = { 0 }, enemyEye = { 0 };
	trace_t trace = { 0 };

	if (level.time < scepterNextCheck[n] || level.time < scepterCooldown[n])
	{
		return;
	}
	scepterNextCheck[n] = level.time + 100;

	if (!enemy || !enemy->inuse || !enemy->client || enemy->health <= 0 || enemy == self
		|| !bot_scepter_can_start(self))
	{
		return;
	}

	const float saberLength = self->client->saber[0].blade[0].lengthMax;
	const float enemyDist = Distance(self->client->ps.origin, enemy->r.currentOrigin)
		- (saberLength + self->r.maxs[0] * 1.5f + 16.0f);

	if (enemyDist > SCEPTER_BEAM_DIST)
	{
		return;
	}
	if (Q_irand(1, enemyDist <= SCEPTER_SLAM_DIST ? SCEPTER_SLAM_CHANCE : SCEPTER_BEAM_CHANCE) != 1)
	{
		return;
	}

	// she has to see him
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	VectorCopy(enemy->r.currentOrigin, enemyEye);
	if (enemy->client)
	{
		enemyEye[2] += enemy->client->ps.viewheight;
	}
	trap->Trace(&trace, eye, NULL, NULL, enemyEye, self->s.number, MASK_SOLID | CONTENTS_BODY, qfalse, 0, 0);
	if (trace.fraction < 1.0f && trace.entityNum != enemy->s.number)
	{
		return;
	}

	if (enemyDist <= SCEPTER_SLAM_DIST)
	{
		// SP's Tavion_StartScepterSlam
		G_SoundOnEnt(self, CHAN_ITEM, "sound/weapons/scepter/slam_warmup.wav");
		bot_scepter_set_anim(self, BOTH_TAVION_SCEPTERGROUND, 0);
		scepterSlamDone[n] = qfalse;
	}
	else
	{
		// SP's Tavion_StartScepterBeam
		G_SoundOnEnt(self, CHAN_ITEM, "sound/weapons/scepter/beam_warmup.wav");
		bot_scepter_set_anim(self, BOTH_SCEPTER_START, 200);
		scepterNextDamage[n] = 0;
	}
}

// every server frame, before her command: the attack steps (SP: NPC_Jedi's BOTH_SCEPTER_* / SCEPTERGROUND handling),
// or the roll for a new attack
static void bot_scepter_frame(bot_state_t* bs)
{
	gentity_t* self = &g_entities[bs->client];
	gclient_t* cl = self->client;
	const int n = bs->client;

	if (!cl || !(cl->ps.eFlags2 & EF2_SCEPTER) || self->health <= 0 || cl->ps.pm_type == PM_DEAD)
	{
		return;
	}

	if (!bot_scepter_attacking(self))
	{
		if (scepterWasAttacking[n])
		{
			// an attack just ended: the sword only for a while
			scepterWasAttacking[n] = qfalse;
			scepterCooldown[n] = level.time + SCEPTER_COOLDOWN;
		}
		bot_scepter_try_attack(bs, self);
		return;
	}
	scepterWasAttacking[n] = qtrue;
	if (cl->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		cl->ps.velocity[0] = cl->ps.velocity[1] = 0.0f;
	}

	switch (cl->ps.torsoAnim)
	{
	case BOTH_SCEPTER_START:
		if (cl->ps.torsoTimer <= 100)
		{
			// the beam starts (the cgame shows it while the hold plays)
			bot_scepter_set_anim(self, BOTH_SCEPTER_HOLD, 200);
		}
		break;
	case BOTH_SCEPTER_HOLD:
		if (cl->ps.torsoTimer <= 100)
		{
			bot_scepter_set_anim(self, BOTH_SCEPTER_STOP, 0);
		}
		else if (level.time >= scepterNextDamage[n] || scepterNextDamage[n] > level.time + 1000)
		{
			scepterNextDamage[n] = level.time + 100;
			bot_scepter_beam_damage(self, bs->currentEnemy);
		}
		break;
	case BOTH_TAVION_SCEPTERGROUND:
		if (cl->ps.torsoTimer <= 1200 && !scepterSlamDone[n])
		{
			scepterSlamDone[n] = qtrue;
			bot_scepter_slam(self);
		}
		break;
	default:
		break;
	}
}

// her think while she attacks: no other AI, she turns to her enemy (SP: NPC_FaceEnemy)
static qboolean bot_scepter_think(bot_state_t* bs)
{
	const gentity_t* self = &g_entities[bs->client];
	const gentity_t* enemy = bs->currentEnemy;

	if (!bot_scepter_attacking(self))
	{
		return qfalse;
	}

	if (enemy && enemy->inuse && enemy->client && enemy->health > 0)
	{
		vec3_t dir = { 0 }, angles = { 0 }, enemyChest = { 0 };
		const int n = bs->client;
		int dt = level.time - scepterAimTime[n];

		VectorCopy(enemy->r.currentOrigin, enemyChest);
		enemyChest[2] += enemy->client->ps.viewheight * 0.5f;
		VectorSubtract(enemyChest, bs->eye, dir);
		vectoangles(dir, angles);

		// the beam aims where she looks, so her aim turns at most SCEPTER_BEAM_TURN a second: it sweeps after a
		// target on the move instead of locking on
		if (dt <= 0 || dt > 200)
		{
			dt = 50;
		}
		scepterAimTime[n] = level.time;
		for (int i = PITCH; i <= YAW; i++)
		{
			const float maxTurn = SCEPTER_BEAM_TURN * dt / 1000.0f;
			float delta = AngleSubtract(angles[i], self->client->ps.viewangles[i]);

			if (delta > maxTurn)
			{
				delta = maxTurn;
			}
			else if (delta < -maxTurn)
			{
				delta = -maxTurn;
			}
			angles[i] = AngleMod(self->client->ps.viewangles[i] + delta);
		}
		angles[ROLL] = 0.0f;
		VectorCopy(angles, bs->goalAngles);
		VectorCopy(angles, bs->ideal_viewangles);
	}
	return qtrue;
}

// her command: no taunts while she holds the scepter (SP: Jedi_Taunt), and while she attacks she stands still and does
// nothing else (her view still turns)
static void bot_scepter_cmd(const bot_state_t* bs, usercmd_t* ucmd)
{
	const gentity_t* self = &g_entities[bs->client];

	if (!self->client || !(self->client->ps.eFlags2 & EF2_SCEPTER))
	{
		return;
	}
	ucmd->buttons &= ~(BUTTON_GLOAT | BUTTON_FLOURISH | BUTTON_GESTURE);
	if (!bot_scepter_attacking(self))
	{
		return;
	}
	ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
	ucmd->buttons = 0;
	ucmd->generic_cmd = 0;
}

// ClientSpawn: the scepter for the Possessed Tavion bot (EF2_SCEPTER), and her attack timers reset
void G_ScepterSpawnCheck(gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}

	gclient_t* cl = ent->client;
	const int n = ent->s.number;
	char userinfo[MAX_INFO_STRING] = { 0 };
	char model[MAX_QPATH] = { 0 };

	cl->ps.eFlags2 &= ~EF2_SCEPTER;

	// her model from her userinfo: client->modelname is still empty at a bot's first spawn
	trap->GetUserinfo(n, userinfo, sizeof userinfo);
	Q_strncpyz(model, Info_ValueForKey(userinfo, "model"), sizeof model);
	if (!model[0])
	{
		Q_strncpyz(model, cl->modelname, sizeof model);
	}
	if (n >= 0 && n < MAX_CLIENTS)
	{
		scepterNextCheck[n] = level.time + 2000; // not the moment she arrives
		scepterCooldown[n] = 0;
		scepterWasAttacking[n] = qfalse;
		scepterNextDamage[n] = 0;
		scepterSlamDone[n] = qtrue;
	}

	if (trap->Cvar_VariableIntegerValue("developer"))
	{
		Com_Printf("Scepter check: %s, model \"%s\", bot %i, saber2 \"%s\" -> %s\n", cl->pers.netname, model,
			ent->r.svFlags & SVF_BOT ? 1 : 0, cl->saber[1].model,
			ent->r.svFlags & SVF_BOT && bot_scepter_model(model) && !cl->saber[1].model[0] ? "scepter" : "none");
	}

	if (!(ent->r.svFlags & SVF_BOT) || !bot_scepter_model(model) || cl->saber[1].model[0])
	{
		// bots only (the attacks are AI), and her left hand must be free
		return;
	}

	cl->ps.eFlags2 |= EF2_SCEPTER;

	// SP's NPC_TavionScepter_Precache (the warmup and beam effects are the cgame's)
	G_EffectIndex("scepter/slam.efx");
	G_EffectIndex("scepter/impact.efx");
	G_SoundIndex("sound/weapons/scepter/loop.wav");
	G_SoundIndex("sound/weapons/scepter/slam_warmup.wav");
	G_SoundIndex("sound/weapons/scepter/beam_warmup.wav");
	bot_scepter_attach(ent);
}

void G_ScepterNPCSetup(gentity_t* ent)
{
	if (!ent || !ent->client || !(ent->client->ps.eFlags2 & EF2_SCEPTER))
	{
		return;
	}
	if (ent->client->saber[1].model[0])
	{
		ent->client->ps.eFlags2 &= ~EF2_SCEPTER;
		return;
	}

	G_EffectIndex("scepter/slam.efx");
	G_EffectIndex("scepter/impact.efx");
	G_SoundIndex("sound/weapons/scepter/loop.wav");
	G_SoundIndex("sound/weapons/scepter/slam_warmup.wav");
	G_SoundIndex("sound/weapons/scepter/beam_warmup.wav");
	bot_scepter_attach(ent);
}

/*
==============
BotAI
==============
*/

// Warzone port (2026-11-02), Jedi fall save for bots (same rules as the NPC one in NPC_AI_Jedi.c): a bot
// whose force powers include force jump and that walks or leaps off a ledge with no floor below force-leaps
// back at its enemy (on ground within 1024) or to the last ground it stood on. g_jediFallSave: 0 = off,
// 1 = not while pushed / thrown / knocked down (pit kills stay), 2 = always. One save per bot every 10 s.
static vec3_t s_botLastGround[MAX_CLIENTS];
static int s_botLastGroundTime[MAX_CLIENTS];
static int s_botFallSaveTime[MAX_CLIENTS];

static int bot_fall_save_mode(void)
{
	static vmCvar_t g_jediFallSave;
	static qboolean registered = qfalse;
	if (!registered)
	{
		trap->Cvar_Register(&g_jediFallSave, "g_jediFallSave", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	else
	{
		trap->Cvar_Update(&g_jediFallSave);
	}
	return g_jediFallSave.integer;
}

static qboolean bot_fall_save_deadly(const gentity_t* ent)
{
	//no floor within 512 below, or the floor is lava / slime / sky / a trigger_hurt
	trace_t trace = { 0 };
	vec3_t down = { 0 }, floorPos = { 0 };
	VectorCopy(ent->r.currentOrigin, down);
	down[2] -= 512.0f;
	trap->Trace(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, down, ent->s.number,
		MASK_PLAYERSOLID | CONTENTS_LAVA | CONTENTS_SLIME, qfalse, 0, 0);
	if (trace.startsolid || trace.allsolid)
	{
		return qfalse;
	}
	if (trace.fraction >= 1.0f || (trace.contents & (CONTENTS_LAVA | CONTENTS_SLIME)) || (trace.surfaceFlags & SURF_SKY))
	{
		return qtrue;
	}
	VectorCopy(trace.endpos, floorPos);
	trap->Trace(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, floorPos, ent->s.number, CONTENTS_TRIGGER, qfalse, 0, 0);
	if (trace.fraction < 1.0f && trace.entityNum >= 0 && trace.entityNum < ENTITYNUM_WORLD
		&& g_entities[trace.entityNum].classname && !Q_stricmp(g_entities[trace.entityNum].classname, "trigger_hurt"))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean bot_fall_save_arc(const gentity_t* ent, const vec3_t dest, const int goalNum, vec3_t outVel)
{
	//try a few flight times; take the first arc that is clear and lands near dest
	static const float times[] = { 0.7f, 0.9f, 1.1f, 1.35f };
	const float gravity = (float)ent->client->ps.gravity;
	int t = 0;
	for (t = 0; t < (int)ARRAY_LEN(times); t++)
	{
		const float ft = times[t];
		vec3_t vel = { 0 }, last = { 0 }, pos = { 0 };
		qboolean clear = qtrue;
		int step = 0;
		vel[0] = (dest[0] - ent->r.currentOrigin[0]) / ft;
		vel[1] = (dest[1] - ent->r.currentOrigin[1]) / ft;
		vel[2] = (dest[2] - ent->r.currentOrigin[2]) / ft + 0.5f * gravity * ft;
		if (vel[0] * vel[0] + vel[1] * vel[1] > 1000.0f * 1000.0f || vel[2] > 1200.0f)
		{
			continue;
		}
		VectorCopy(ent->r.currentOrigin, last);
		for (step = 1; step <= 6; step++)
		{
			trace_t trace = { 0 };
			const float st = ft * (float)step / 6.0f;
			pos[0] = ent->r.currentOrigin[0] + vel[0] * st;
			pos[1] = ent->r.currentOrigin[1] + vel[1] * st;
			pos[2] = ent->r.currentOrigin[2] + vel[2] * st - 0.5f * gravity * st * st;
			trap->Trace(&trace, last, ent->r.mins, ent->r.maxs, pos, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
			if (trace.startsolid || trace.allsolid)
			{
				clear = qfalse;
				break;
			}
			if (trace.fraction < 1.0f)
			{
				if (trace.entityNum == goalNum
					|| (trace.plane.normal[2] > 0.7f && DistanceSquared(trace.endpos, dest) < 96.0f * 96.0f))
				{
					break;	//landed on the target (or close enough)
				}
				clear = qfalse;
				break;
			}
			VectorCopy(pos, last);
		}
		if (clear)
		{
			VectorCopy(vel, outVel);
			return qtrue;
		}
	}
	return qfalse;
}

static void bot_fall_save(const bot_state_t* bs)
{
	gentity_t* ent = &g_entities[bs->client];
	gclient_t* client = ent->client;
	const int n = bs->client;
	if (!client || !ent->inuse || ent->health <= 0 || n < 0 || n >= MAX_CLIENTS)
	{
		return;
	}
	if (s_botFallSaveTime[n] > level.time + 10000 || s_botLastGroundTime[n] > level.time)
	{
		//new map: old times
		s_botFallSaveTime[n] = 0;
		s_botLastGroundTime[n] = 0;
	}

	if (client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		const int groundNum = client->ps.groundEntityNum;
		const gentity_t* ground = &g_entities[groundNum];
		if (ent->waterlevel < 2 && !(client->ps.pm_flags & PMF_TIME_KNOCKBACK)
			&& (groundNum == ENTITYNUM_WORLD || (!ground->client && ground->s.eType != ET_MOVER)))
		{
			VectorCopy(ent->r.currentOrigin, s_botLastGround[n]);
			s_botLastGroundTime[n] = level.time;
		}
		return;
	}
	if (client->ps.velocity[2] > -200.0f
		|| !(client->ps.fd.forcePowersKnown & (1 << FP_LEVITATION))
		|| client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1
		|| ent->waterlevel >= 2 || client->ps.fd.forceGripBeingGripped > level.time
		|| client->ps.m_iVehicleNum || level.time < s_botFallSaveTime[n])
	{
		return;
	}
	{
		const int mode = bot_fall_save_mode();
		if (mode <= 0)
		{
			return;
		}
		if (mode == 1 && (PM_InKnockDown(&client->ps) || (client->ps.pm_flags & PMF_TIME_KNOCKBACK)
			|| client->ps.otherKillerTime > level.time))
		{
			//pushed or thrown off: no save, pit kills stay
			return;
		}
	}
	if (!bot_fall_save_deadly(ent))
	{
		return;
	}
	{
		vec3_t dest = { 0 }, vel = { 0 };
		int goal = ENTITYNUM_NONE;
		const gentity_t* enemy = bs->currentEnemy;
		qboolean haveDest = qfalse;
		if (enemy && enemy->inuse && enemy->client && enemy->health > 0 && enemy->client->ps.groundEntityNum != ENTITYNUM_NONE
			&& enemy->r.currentOrigin[2] > ent->r.currentOrigin[2] - 64.0f
			&& DistanceSquared(enemy->r.currentOrigin, ent->r.currentOrigin) < 1024.0f * 1024.0f)
		{
			VectorCopy(enemy->r.currentOrigin, dest);
			goal = enemy->s.number;
			haveDest = bot_fall_save_arc(ent, dest, goal, vel);
		}
		if (!haveDest && s_botLastGroundTime[n] > 0 && level.time - s_botLastGroundTime[n] < 5000
			&& DistanceSquared(s_botLastGround[n], ent->r.currentOrigin) < 1024.0f * 1024.0f)
		{
			vec3_t back = { 0 };
			VectorCopy(s_botLastGround[n], dest);
			VectorSet(back, -client->ps.velocity[0], -client->ps.velocity[1], 0.0f);
			if (VectorNormalize(back) > 0.0f)
			{
				//a little away from the edge if there is floor there
				vec3_t inside = { 0 }, below = { 0 };
				trace_t trace = { 0 };
				VectorMA(dest, 48.0f, back, inside);
				VectorCopy(inside, below);
				below[2] -= 64.0f;
				trap->Trace(&trace, inside, ent->r.mins, ent->r.maxs, below, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
				if (!trace.startsolid && !trace.allsolid && trace.fraction < 1.0f && trace.plane.normal[2] > 0.7f)
				{
					VectorCopy(inside, dest);
				}
			}
			goal = ENTITYNUM_NONE;
			haveDest = bot_fall_save_arc(ent, dest, goal, vel);
		}
		if (!haveDest)
		{
			return;
		}
		VectorCopy(vel, client->ps.velocity);
		if (client->ps.pm_flags & PMF_TIME_KNOCKBACK)
		{
			client->ps.pm_flags &= ~PMF_TIME_KNOCKBACK;
			client->ps.pm_time = 0;
		}
		NPC_SetAnim(ent, SETANIM_BOTH, BOTH_FORCEJUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		client->ps.fd.forceJumpZStart = ent->r.currentOrigin[2];
		client->ps.pm_flags |= PMF_JUMPING;
		G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/weapons/force/jump.mp3"));
		s_botFallSaveTime[n] = level.time + 10000;
	}
}

static int bot_ai(const int client, const float thinktime)
{
	bot_state_t* bs = botstates[client];
	if (!bs || !bs->inuse)
		return qfalse;

	trap->EA_ResetInput(client);

	// Update client state
	bot_ai_get_client_state(client, &bs->cur_ps);

	// Process pending server commands
	char buf[1024] = { 0 };
	while (trap->BotGetServerCommand(client, buf, sizeof buf))
	{
		char* args = strchr(buf, ' ');
		if (!args)
			continue;

		*args++ = '\0';
		remove_color_escape_sequences(args);

		if (!Q_stricmp(buf, "cp"))
		{
			// CenterPrint ignored
		}
		else if (!Q_stricmp(buf, "cs"))
		{
			// ConfigStringModified ignored
		}
		else if (!Q_stricmp(buf, "scores"))
		{
			// Score parsing ignored
		}
		else if (!Q_stricmp(buf, "clientLevelShot"))
		{
			// Ignored
		}
	}

	// Apply delta angles
	for (int i = 0; i < 3; i++)
		bs->viewangles[i] = AngleMod(bs->viewangles[i] + SHORT2ANGLE(bs->cur_ps.delta_angles[i]));

	// Update bot timing
	bs->ltime += thinktime;
	bs->thinktime = thinktime;

	// Update origin and eye position
	VectorCopy(bs->cur_ps.origin, bs->origin);
	VectorCopy(bs->cur_ps.origin, bs->eye);
	bs->eye[2] += bs->cur_ps.viewheight;

#ifdef _DEBUG
	const int start = trap->Milliseconds();
#endif

	qboolean lowSkill = (bs->settings.skill <= 3 ? qtrue : qfalse);
	bot_revive_hold[bs->client] = 0;
	qboolean notSaber = (bs->cur_ps.weapon != WP_SABER ? qtrue : qfalse);

	if (bot_scepter_think(bs))
	{
		// in a scepter attack (the Possessed Tavion bot): she only turns to her enemy
	}
	else if (bot_mission_revive_think(bs))
	{
		// Missions: going to / reviving a downed teammate (bot_missionRevive)
	}
	else if (lowSkill == qtrue || notSaber == qtrue)
	{
		standard_bot_ai(bs);
	}
	else
	{
		Enhanced_bot_ai(bs);
	}
	bot_social_think(bs); // bot talk and taunts (2026-11-16): every bot frame, whatever the AI above did

	// Jedi fall save (Warzone port): force leap back from a deadly fall
	bot_fall_save(bs);

#ifdef _DEBUG
	const int end = trap->Milliseconds();
	trap->Cvar_Update(&bot_debugmessages);

	if (bot_debugmessages.integer)
		Com_Printf("Single AI frametime: %i\n", end - start);
#endif

	// Unapply delta angles
	for (int i = 0; i < 3; i++)
		bs->viewangles[i] = AngleMod(bs->viewangles[i] - SHORT2ANGLE(bs->cur_ps.delta_angles[i]));

	// Decay waypoint penalties
	for (int i = 0; i < MAX_WPARRAY_SIZE; i++)
	{
		if (bs->wpFailPenalty[i] > 0.0f)
			bs->wpFailPenalty[i] *= 0.95f;
	}

	return qtrue;
}

/*
==================
BotScheduleBotThink
==================
*/
static void bot_schedule_bot_think(void)
{
	int botnum = 0;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (!botstates[i] || !botstates[i]->inuse)
		{
			continue;
		}
		//initialize the bot think residual time
		botstates[i]->botthink_residual = BOT_THINK_TIME * botnum / numbots;
		botnum++;
	}
}

static int players_in_game(void)
{
	int i = 0;
	int pl = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && ent->client->pers.connected == CON_CONNECTED)
		{
			pl++;
		}

		i++;
	}

	return pl;
}

/*
==============
BotAISetupClient
==============
*/
int bot_ai_setup_client(const int client, const struct bot_settings_s* settings)
{
	// Validate settings pointer
	if (!settings)
	{
		return qfalse;
	}

	// Allocate bot state if needed
	if (!botstates[client])
	{
		botstates[client] = (bot_state_t*)B_Alloc(sizeof(bot_state_t));
		if (!botstates[client])
		{
			return qfalse; // allocation failed
		}
	}

	bot_state_t* bs = botstates[client];

	// If already in use, do NOT reinitialise
	if (bs->inuse)
	{
		return qfalse;
	}

	// Fully reset the bot state
	memset(bs, 0, sizeof(bot_state_t));

	// Copy settings safely
	memcpy(&bs->settings, settings, sizeof(bot_settings_t));

	bs->client = client;

	// Default weapon weights
	bs->botWeaponWeights[WP_NONE] = 0;
	bs->botWeaponWeights[WP_STUN_BATON] = 1;
	bs->botWeaponWeights[WP_MELEE] = 1;
	bs->botWeaponWeights[WP_SABER] = 10;
	bs->botWeaponWeights[WP_BRYAR_PISTOL] = 11;
	bs->botWeaponWeights[WP_BLASTER] = 12;
	bs->botWeaponWeights[WP_DISRUPTOR] = 13;
	bs->botWeaponWeights[WP_BOWCASTER] = 14;
	bs->botWeaponWeights[WP_REPEATER] = 15;
	bs->botWeaponWeights[WP_DEMP2] = 16;
	bs->botWeaponWeights[WP_FLECHETTE] = 17;
	bs->botWeaponWeights[WP_ROCKET_LAUNCHER] = 18;
	bs->botWeaponWeights[WP_THERMAL] = 14;
	bs->botWeaponWeights[WP_TRIP_MINE] = 0;
	bs->botWeaponWeights[WP_DET_PACK] = 0;
	bs->botWeaponWeights[WP_CONCUSSION] = 15;
	bs->botWeaponWeights[WP_DROIDEKA] = 12;
	bs->botWeaponWeights[WP_Z6_ROTARY_CANNON] = 12;
	bs->botWeaponWeights[WP_NOGHRI_STICK] = 0; // the noghri's weapon: only bots whose personality asks for it
	bs->botWeaponWeights[WP_TUSKEN_RIFLE] = 0; // the tuskens' weapons: only bots whose personality asks for them
	bs->botWeaponWeights[WP_TUSKEN_STAFF] = 0;
	bs->botWeaponWeights[WP_BRYAR_OLD] = 19;

	BotUtilizePersonality(bs);

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		bs->botWeaponWeights[WP_SABER] = 13;
	}

	// Allocate goal state
	bs->gs = trap->BotAllocGoalState(client);
	if (!bs->gs)
	{
		return qfalse;
	}

	// Allocate weapon state
	bs->ws = trap->BotAllocWeaponState();
	if (!bs->ws)
	{
		return qfalse;
	}

	// Allocate movement state
	bs->ms = trap->BotAllocMoveState();
	if (!bs->ms)
	{
		return qfalse;
	}

	bs->inuse = qtrue;
	bs->entityNum = client;
	bs->setupcount = 4;
	bs->entergame_time = FloatTime();

	// Reset timers
	bs->nextStyleSwitchTime = 0;
	bs->landingReleaseTime = 0;

	numbots++;

	bot_schedule_bot_think();

	if (players_in_game())
	{
		BotDoChat(bs, "GeneralGreetings", 0);
	}

	return qtrue;
}

/*
==============
BotAIShutdownClient
==============
*/
int BotAIShutdownClient(const int client)
{
	bot_state_t* bs = botstates[client];
	if (!bs || !bs->inuse)
	{
		return qfalse;
	}

	trap->BotFreeMoveState(bs->ms);
	//free the goal state`
	trap->BotFreeGoalState(bs->gs);
	//free the weapon weights
	trap->BotFreeWeaponState(bs->ws);
	//
	//clear the bot state
	memset(bs, 0, sizeof(bot_state_t));
	//set the inuse flag to qfalse
	bs->inuse = qfalse;
	//there's one bot less
	numbots--;
	//everything went ok
	return qtrue;
}

/*
==============
BotResetState

called when a bot enters the intermission or observer mode and
when the level is changed
==============
*/
void bot_reset_state(bot_state_t* bs)
{
	bot_settings_t settings = { 0 };
	playerState_t ps = { 0 }; //current player state

	//save some things that should not be reset here
	memcpy(&settings, &bs->settings, sizeof(bot_settings_t));
	memcpy(&ps, &bs->cur_ps, sizeof(playerState_t));
	const int inuse = bs->inuse;
	const int client = bs->client;
	const int entityNum = bs->entityNum;
	const int movestate = bs->ms;
	const int goalstate = bs->gs;
	const int weaponstate = bs->ws;
	const float entergame_time = bs->entergame_time;
	//reset the whole state
	memset(bs, 0, sizeof(bot_state_t));
	//copy back some state stuff that should not be reset
	bs->ms = movestate;
	bs->gs = goalstate;
	bs->ws = weaponstate;
	memcpy(&bs->cur_ps, &ps, sizeof(playerState_t));
	memcpy(&bs->settings, &settings, sizeof(bot_settings_t));
	bs->inuse = inuse;
	bs->client = client;
	bs->entityNum = entityNum;
	bs->entergame_time = entergame_time;
	//reset several states
	if (bs->ms) trap->BotResetMoveState(bs->ms);
	if (bs->gs) trap->BotResetGoalState(bs->gs);
	if (bs->ws) trap->BotResetWeaponState(bs->ws);
	if (bs->gs) trap->BotResetAvoidGoals(bs->gs);
	if (bs->ms) trap->BotResetAvoidReach(bs->ms);
}

/*
==============
BotAILoadMap
==============
*/
int BotAILoadMap()
{
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (botstates[i] && botstates[i]->inuse)
		{
			bot_reset_state(botstates[i]);
			botstates[i]->setupcount = 4;
		}
	}

	return qtrue;
}

//rww - bot ai

//standard visibility check
int org_visible(vec3_t org1, vec3_t org2, const int ignore)
{
	trace_t tr = { 0 };

	trap->Trace(&tr, org1, NULL, NULL, org2, ignore, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		return 1;
	}

	return 0;
}

//special waypoint visibility check
static int wp_org_visible(const gentity_t* bot, vec3_t org1, vec3_t org2, const int ignore)
{
	trace_t tr = { 0 };

	trap->Trace(&tr, org1, NULL, NULL, org2, ignore, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		trap->Trace(&tr, org1, NULL, NULL, org2, ignore, MASK_PLAYERSOLID, qfalse, 0, 0);

		if (tr.fraction != 1 && tr.entityNum != ENTITYNUM_NONE && g_entities[tr.entityNum].s.eType == ET_SPECIAL)
		{
			if (g_entities[tr.entityNum].parent && g_entities[tr.entityNum].parent->client)
			{
				const gentity_t* ownent = g_entities[tr.entityNum].parent;

				if (OnSameTeam(bot, ownent) || bot->s.number == ownent->s.number)
				{
					return 1;
				}
			}
			return 2;
		}

		return 1;
	}

	return 0;
}

//visibility check with hull trace
int org_visible_box(vec3_t org1, vec3_t mins, vec3_t maxs, vec3_t org2, const int ignore)
{
	trace_t tr = { 0 };

	if (RMG.integer)
	{
		trap->Trace(&tr, org1, NULL, NULL, org2, ignore, MASK_SOLID, qfalse, 0, 0);
	}
	else
	{
		trap->Trace(&tr, org1, mins, maxs, org2, ignore, MASK_SOLID, qfalse, 0, 0);
	}

	if (tr.fraction == 1 && !tr.startsolid && !tr.allsolid)
	{
		return 1;
	}

	return 0;
}

//see if there's a func_* ent under the given pos.
//kind of badly done, but this shouldn't happen
//often.
static int check_for_func(vec3_t org, const int ignore)
{
	vec3_t under = { 0 };
	trace_t tr = { 0 };

	VectorCopy(org, under);

	under[2] -= 64;

	trap->Trace(&tr, org, NULL, NULL, under, ignore, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		return 0;
	}

	const gentity_t* fent = &g_entities[tr.entityNum];

	if (!fent)
	{
		return 0;
	}

	if (strstr(fent->classname, "func_"))
	{
		return 1; //there's a func brush here
	}

	return 0;
}

//perform pvs check based on rmg or not
static qboolean bot_pvs_check(const vec3_t p1, const vec3_t p2)
{
	if (RMG.integer && bot_pvstype.integer)
	{
		vec3_t subPoint = { 0 };
		VectorSubtract(p1, p2, subPoint);

		if (VectorLength(subPoint) > 5000)
		{
			return qfalse;
		}
		return qtrue;
	}

	return trap->InPVS(p1, p2);
}

/*
=========================
START A* Pathfinding Code
=========================
*/

typedef struct node_waypoint_s
{
	int wpNum;
	float f;
	float g;
	float h;
	int pNum;
} node_waypoint_t;

//Don't use the 0 slot of this array.  It's a binary heap and it's based on 1 being the first slot.
node_waypoint_t open_list[MAX_WPARRAY_SIZE + 1];

node_waypoint_t close_list[MAX_WPARRAY_SIZE];

static qboolean open_list_empty(void)
{
	//since we're using a binary heap, in theory, if the first slot is empty, the heap
	//is empty.
	if (open_list[1].wpNum != -1)
	{
		return qfalse;
	}

	return qtrue;
}

//Scans for the given wp on the Open List and returns it's OpenList position.
//Returns -1 if not found.
static int find_open_list(const int wpNum)
{
	for (int i = 1; i < MAX_WPARRAY_SIZE + 1 && open_list[i].wpNum != -1; i++)
	{
		if (open_list[i].wpNum == wpNum)
		{
			return i;
		}
	}
	return -1;
}

//Scans for the given wp on the Close List and returns it's CloseList position.
//Returns -1 if not found.
static int find_close_list(const int wpNum)
{
	for (int i = 0; i < MAX_WPARRAY_SIZE && close_list[i].wpNum != -1; i++)
	{
		if (close_list[i].wpNum == wpNum)
		{
			return i;
		}
	}
	return -1;
}

static qboolean carrying_cap_objective(const bot_state_t* bs)
{
	//Carrying the Capture Objective?
	if (G_SiegeMissionRules()) // SJE (2026-10-16): also siege missions in Team FFA
	{
		if (bs->tacticEntity && bs->client == bs->tacticEntity->genericValue8)
			return qtrue;
	}
	else
	{
		if (g_entities[bs->client].client->ps.powerups[PW_REDFLAG]
			|| g_entities[bs->client].client->ps.powerups[PW_BLUEFLAG])
			return qtrue;
	}
	return qfalse;
}

static float route_randomize(const bot_state_t* bs, const float dest_dist)
{
	//this function randomizes the h value (distance to target location) to make the
	//bots take a random path instead of always taking the shortest route.
	//This should vary based on situation to prevent the bots from taking weird routes
	//for inapproprate situations.
	if (!carrying_cap_objective(bs))
	{
		//trying to capture something.  Fairly random paths to mix up the defending team.
		return dest_dist * Q_flrand(.5, 1.5);
	}

	//return shortest distance.
	return dest_dist;
}

//Add this wpNum to the open list.
static void add_open_list(const bot_state_t* bs, const int wp_num, const int parent, const int end)
{
	int i = 0;
	float g = 0.0f;

	if (gWPArray[wp_num]->flags & WPFLAG_REDONLY
		&& g_entities[bs->client].client->sess.sessionTeam != TEAM_RED)
	{
		//red only wp, can't use
		return;
	}

	if (gWPArray[wp_num]->flags & WPFLAG_BLUEONLY
		&& g_entities[bs->client].client->sess.sessionTeam != TEAM_BLUE)
	{
		//blue only wp, can't use
		return;
	}

	if (parent != -1 && gWPArray[wp_num]->flags & WPFLAG_JUMP)
	{
		if (force_jump_needed(gWPArray[parent]->origin, gWPArray[wp_num]->origin) > bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION])
		{
			//can't make this jump with our level of Force Jump
			return;
		}
	}

	if (parent == -1)
	{
		//This is the start point, just use zero for g
		g = 0;
	}
	else if (wp_num == parent + 1)
	{
		if (gWPArray[wp_num]->flags & WPFLAG_ONEWAY_BACK)
		{
			//can't go down this one way
			return;
		}
		i = find_close_list(parent);
		if (i != -1)
		{
			g = close_list[i].g + gWPArray[parent]->disttonext;
		}
		else
		{
			return;
		}
	}
	else if (wp_num == parent - 1)
	{
		if (gWPArray[wp_num]->flags & WPFLAG_ONEWAY_FWD)
		{
			//can't go down this one way
			return;
		}
		i = find_close_list(parent);
		if (i != -1)
		{
			g = close_list[i].g + gWPArray[wp_num]->disttonext;
		}
		else
		{
			return;
		}
	}
	else
	{
		//nonsequencal parent/wpNum
		//don't try to go thru oneways when you're doing neighbor moves
		if (gWPArray[wp_num]->flags & WPFLAG_ONEWAY_FWD || gWPArray[wp_num]->flags & WPFLAG_ONEWAY_BACK)
		{
			return;
		}

		i = find_close_list(parent);
		if (i != -1)
		{
			g = open_list[i].g + Distance(gWPArray[wp_num]->origin, gWPArray[parent]->origin);
		}
		else
		{
			return;
		}
	}

	//Find first open slot or the slot that this wpNum already occupies.
	for (i = 1; i < MAX_WPARRAY_SIZE + 1 && open_list[i].wpNum != -1; i++)
	{
		if (open_list[i].wpNum == wp_num)
		{
			break;
		}
	}

	float h = Distance(gWPArray[wp_num]->origin, gWPArray[end]->origin);

	//add a bit of a random factor to h to make the bots take a variety of paths.
	h = route_randomize(bs, h);

	const float f = g + h;
	open_list[i].f = f;
	open_list[i].g = g;
	open_list[i].h = h;
	open_list[i].pNum = parent;
	open_list[i].wpNum = wp_num;

	while (open_list[i].f <= open_list[i / 2].f && i != 1)
	{
		//binary parent has higher f than child
		const float ftemp = open_list[i / 2].f;
		const float gtemp = open_list[i / 2].g;
		const float htemp = open_list[i / 2].h;
		const int p_numtemp = open_list[i / 2].pNum;
		const int wptemp = open_list[i / 2].wpNum;

		open_list[i / 2].f = open_list[i].f;
		open_list[i / 2].g = open_list[i].g;
		open_list[i / 2].h = open_list[i].h;
		open_list[i / 2].pNum = open_list[i].pNum;
		open_list[i / 2].wpNum = open_list[i].wpNum;

		open_list[i].f = ftemp;
		open_list[i].g = gtemp;
		open_list[i].h = htemp;
		open_list[i].pNum = p_numtemp;
		open_list[i].wpNum = wptemp;

		i = i / 2;
	}
}

//Remove the first element from the OpenList.
static void remove_first_open_list(void)
{
	int i = 0;
	for (i = 1; i < MAX_WPARRAY_SIZE + 1 && open_list[i].wpNum != -1; i++)
	{
	}

	i--;
	if (open_list[i].wpNum == -1)
	{
		//
	}

	if (open_list[1].wpNum == open_list[i].wpNum)
	{
		//the first slot is the only thing on the list. blank it.
		open_list[1].f = -1;
		open_list[1].g = -1;
		open_list[1].h = -1;
		open_list[1].pNum = -1;
		open_list[1].wpNum = -1;
		return;
	}

	//shift last entry to start
	open_list[1].f = open_list[i].f;
	open_list[1].g = open_list[i].g;
	open_list[1].h = open_list[i].h;
	open_list[1].pNum = open_list[i].pNum;
	open_list[1].wpNum = open_list[i].wpNum;

	open_list[i].f = -1;
	open_list[i].g = -1;
	open_list[i].h = -1;
	open_list[i].pNum = -1;
	open_list[i].wpNum = -1;

	while (open_list[i].f >= open_list[i * 2].f && open_list[i * 2].wpNum != -1
		|| open_list[i].f >= open_list[i * 2 + 1].f && open_list[i * 2 + 1].wpNum != -1)
	{
		if (open_list[i * 2].f < open_list[i * 2 + 1].f || open_list[i * 2 + 1].wpNum == -1)
		{
			const float ftemp = open_list[i * 2].f;
			const float gtemp = open_list[i * 2].g;
			const float htemp = open_list[i * 2].h;
			const int p_numtemp = open_list[i * 2].pNum;
			const int wptemp = open_list[i * 2].wpNum;

			open_list[i * 2].f = open_list[i].f;
			open_list[i * 2].g = open_list[i].g;
			open_list[i * 2].h = open_list[i].h;
			open_list[i * 2].pNum = open_list[i].pNum;
			open_list[i * 2].wpNum = open_list[i].wpNum;

			open_list[i].f = ftemp;
			open_list[i].g = gtemp;
			open_list[i].h = htemp;
			open_list[i].pNum = p_numtemp;
			open_list[i].wpNum = wptemp;

			i = i * 2;
		}
		else if (open_list[i * 2 + 1].wpNum != -1)
		{
			const float ftemp = open_list[i * 2 + 1].f;
			const float gtemp = open_list[i * 2 + 1].g;
			const float htemp = open_list[i * 2 + 1].h;
			const int p_numtemp = open_list[i * 2 + 1].pNum;
			const int wptemp = open_list[i * 2 + 1].wpNum;

			open_list[i * 2 + 1].f = open_list[i].f;
			open_list[i * 2 + 1].g = open_list[i].g;
			open_list[i * 2 + 1].h = open_list[i].h;
			open_list[i * 2 + 1].pNum = open_list[i].pNum;
			open_list[i * 2 + 1].wpNum = open_list[i].wpNum;

			open_list[i].f = ftemp;
			open_list[i].g = gtemp;
			open_list[i].h = htemp;
			open_list[i].pNum = p_numtemp;
			open_list[i].wpNum = wptemp;

			i = i * 2 + 1;
		}
		else
		{
			return;
		}
	}
}

//Adds a given OpenList wp to the closed list
static void add_close_list(const int openListpos)
{
	if (open_list[openListpos].wpNum != -1)
	{
		for (int i = 0; i < MAX_WPARRAY_SIZE; i++)
		{
			if (close_list[i].wpNum == -1)
			{
				//open slot, fill it.  heheh.
				close_list[i].f = open_list[openListpos].f;
				close_list[i].g = open_list[openListpos].g;
				close_list[i].h = open_list[openListpos].h;
				close_list[i].pNum = open_list[openListpos].pNum;
				close_list[i].wpNum = open_list[openListpos].wpNum;
				return;
			}
		}
	}
}

//Clear out the Route
static void clear_route(int Route[MAX_WPARRAY_SIZE])
{
	for (int i = 0; i < MAX_WPARRAY_SIZE; i++)
	{
		Route[i] = -1;
	}
}

static void addto_route(const int wp_num, int route[MAX_WPARRAY_SIZE])
{
	int i = 0;
	for (i = 0; i < MAX_WPARRAY_SIZE && route[i] != -1; i++)
	{
	}

	if (route[i] == -1 && i < MAX_WPARRAY_SIZE)
	{
		//found the first empty slot
		while (i > 0)
		{
			route[i] = route[i - 1];
			i--;
		}
	}
	else
	{
		return;
	}
	if (i == 0)
	{
		route[0] = wp_num;
	}
}

//find a given wpNum on the given route and return it's address.  return -1 if not on route.
//use wpNum = -1 to find the last wp on route.
static int find_on_route(const int wp_num, int route[MAX_WPARRAY_SIZE])
{
	int i = 0;
	for (i = 0; i < MAX_WPARRAY_SIZE && route[i] != wp_num; i++)
	{
	}

	//Special find end route command stuff
	if (wp_num == -1)
	{
		i--;
		if (route[i] != -1)
		{
			//found it
			return i;
		}

		//otherwise, this is a empty route list
		return -1;
	}

	if (wp_num == route[i])
	{
		//Success!
		return i;
	}

	//Couldn't find it
	return -1;
}

//Copy Route
static void copy_route(bot_route_t routesource, bot_route_t routedest)
{
	for (int i = 0; i < MAX_WPARRAY_SIZE; i++)
	{
		routedest[i] = routesource[i];
	}
}

//Find the ideal (shortest) route between the start wp and the end wp
//badwp is for situations where you need to recalc a path when you dynamically discover
//that a wp is bad (door locked, blocked, etc).
//doRoute = actually set botRoute
static float find_ideal_pathto_wp(bot_state_t* bs, const int start, const int end, const int badwp, bot_route_t route)
{
	int i = 0;

	// Debounce: prevent repeated expensive searches
	if (bs->PathFindDebounce > level.time)
	{
		return -1;
	}

	// Start == end → trivial path
	if (start == end)
	{
		clear_route(route);
		addto_route(end, route);
		return 0;
	}

	// Safety: ensure indices are valid
	if (start < 0 || start >= MAX_WPARRAY_SIZE ||
		end < 0 || end >= MAX_WPARRAY_SIZE)
	{
		bs->PathFindDebounce = level.time + 3000;
		return -1;
	}

	// Safety: ensure waypoints exist
	if (!gWPArray[start] || !gWPArray[end])
	{
		bs->PathFindDebounce = level.time + 3000;
		return -1;
	}

	// Reset open/close lists
	for (i = 0; i < MAX_WPARRAY_SIZE; i++)
	{
		open_list[i].wpNum = -1;
		open_list[i].f = -1;
		open_list[i].g = -1;
		open_list[i].h = -1;
		open_list[i].pNum = -1;

		close_list[i].wpNum = -1;
		close_list[i].f = -1;
		close_list[i].g = -1;
		close_list[i].h = -1;
		close_list[i].pNum = -1;
	}

	add_open_list(bs, start, -1, end);

	// A*‑lite loop
	while (!open_list_empty() && find_open_list(end) == -1)
	{
		// Pop lowest f‑score node
		add_close_list(1);
		i = open_list[1].wpNum;
		remove_first_open_list();

		// Safety: ensure waypoint exists
		if (i < 0 || i >= MAX_WPARRAY_SIZE || !gWPArray[i])
		{
			continue;
		}

		// Add sequential next node
		if (i + 1 < MAX_WPARRAY_SIZE &&
			gWPArray[i + 1] &&
			gWPArray[i + 1]->inuse &&
			gWPArray[i]->disttonext < 1000 &&
			find_close_list(i + 1) == -1 &&
			(i + 1) != badwp)
		{
			add_open_list(bs, i + 1, i, end);
		}

		// Add sequential previous node
		if (i - 1 >= 0 &&
			gWPArray[i - 1] &&
			gWPArray[i - 1]->inuse &&
			gWPArray[i - 1]->disttonext < 1000 &&
			find_close_list(i - 1) == -1 &&
			(i - 1) != badwp)
		{
			add_open_list(bs, i - 1, i, end);
		}

		// Add neighbor nodes
		if (gWPArray[i]->neighbornum > 0)
		{
			for (int x = 0; x < gWPArray[i]->neighbornum; x++)
			{
				int n = gWPArray[i]->neighbors[x].num;

				// Safety: bounds + null + badwp + closed list
				if (n >= 0 && n < MAX_WPARRAY_SIZE &&
					gWPArray[n] &&
					gWPArray[n]->inuse &&
					n != badwp &&
					find_close_list(n) == -1)
				{
					add_open_list(bs, n, i, end);
				}
			}
		}
	}

	// Did we reach the goal?
	i = find_open_list(end);

	if (i != -1)
	{
		clear_route(route);
		addto_route(end, route);

		float dist = open_list[i].g;
		int parent = open_list[i].pNum;

		// Walk backwards through parents
		int ci = find_close_list(parent);
		while (ci != -1)
		{
			addto_route(close_list[ci].wpNum, route);
			ci = find_close_list(close_list[ci].pNum);
		}

		// SUCCESS → do NOT debounce
		return dist;
	}

	// FAILURE → debounce for 3 seconds
	bs->PathFindDebounce = level.time + 3000;
	return -1;
}

/*
=========================
END A* Pathfinding Code
=========================
*/

//get the index to the nearest visible waypoint in the global trail
int get_nearest_visible_wp(vec3_t org, const int ignore)
{
	float bestdist = 0.0f;
	vec3_t mins = { 0 }, maxs = { 0 };

	int i = 0;
	if (RMG.integer)
	{
		bestdist = 300;
	}
	else
	{
		bestdist = 800; //99999;
		//don't trace over 800 units away to avoid GIANT HORRIBLE SPEED HITS ^_^
	}
	int bestindex = -1;

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -1;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 1;

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse)
		{
			vec3_t a = { 0 };
			VectorSubtract(org, gWPArray[i]->origin, a);
			const float flLen = VectorLength(a);

			if (flLen < bestdist && (RMG.integer || bot_pvs_check(org, gWPArray[i]->origin)) && org_visible_box(
				org, mins, maxs, gWPArray[i]->origin, ignore))
			{
				bestdist = flLen;
				bestindex = i;
			}
		}

		i++;
	}

	return bestindex;
}

//visually scanning in the given direction.
static void bot_behave_visual_scan(bot_state_t* bs)
{
	VectorCopy(bs->VisualScanDir, bs->goalAngles);
	bs->wpCurrent = NULL;
}

//Just stand still
static void bot_be_still(bot_state_t* bs)
{
	VectorCopy(bs->origin, bs->goalPosition);
	bs->beStill = level.time + BOT_THINK_TIME;
	VectorClear(bs->DestPosition);
	bs->DestIgnore = -1;
	bs->wpCurrent = NULL;
}

//just like GetNearestVisibleWP except with a bad waypoint input
static int get_nearest_visible_wpsje(const bot_state_t* bs, vec3_t org, const int ignore, const int badwp)
{
	float bestdist = 0.0f;
	vec3_t mins = { 0 }, maxs = { 0 };

	if (RMG.integer)
	{
		bestdist = 300;
	}
	else
	{
		bestdist = 800; //99999;
		//don't trace over 800 units away to avoid GIANT HORRIBLE SPEED HITS ^_^
	}
	int bestindex = -1;

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -1;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 1;

	for (int i = 0; i < gWPNum; i++)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && i != badwp)
		{
			vec3_t a = { 0 };
			if (bs)
			{
				//check to make sure that this bot's team can use this waypoint
				if (gWPArray[i]->flags & WPFLAG_REDONLY
					&& g_entities[bs->client].client->sess.sessionTeam != TEAM_RED)
				{
					//red only wp, can't use
					continue;
				}

				if (gWPArray[i]->flags & WPFLAG_BLUEONLY
					&& g_entities[bs->client].client->sess.sessionTeam != TEAM_BLUE)
				{
					//blue only wp, can't use
					continue;
				}
			}

			VectorSubtract(org, gWPArray[i]->origin, a);
			float fl_len = VectorLength(a);

			if (gWPArray[i]->flags & WPFLAG_WAITFORFUNC
				|| gWPArray[i]->flags & WPFLAG_NOMOVEFUNC
				|| gWPArray[i]->flags & WPFLAG_DESTROY_FUNCBREAK
				|| gWPArray[i]->flags & WPFLAG_FORCEPUSH
				|| gWPArray[i]->flags & WPFLAG_FORCEPULL)
			{
				//boost the distance for these waypoints so that we will try to avoid using them
				//if at all possible
				fl_len = +500;
			}

			if (fl_len < bestdist && (RMG.integer || bot_pvs_check(org, gWPArray[i]->origin)) && org_visible_box(
				org, mins, maxs, gWPArray[i]->origin, ignore))
			{
				bestdist = fl_len;
				bestindex = i;
			}
		}
	}

	return bestindex;
}

//just like GetNearestVisibleWP except without visiblity checks
static int get_nearest_wp(const bot_state_t* bs, vec3_t org, const int badwp)
{
	float bestdist = 0.0f;

	if (RMG.integer)
	{
		bestdist = 300;
	}
	else
	{
		//We're not doing traces!
		bestdist = 99999;
	}
	int bestindex = -1;

	for (int i = 0; i < gWPNum; i++)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && i != badwp)
		{
			vec3_t a = { 0 };
			if (bs)
			{
				//check to make sure that this bot's team can use this waypoint
				if (gWPArray[i]->flags & WPFLAG_REDONLY
					&& g_entities[bs->client].client->sess.sessionTeam != TEAM_RED)
				{
					//red only wp, can't use
					continue;
				}

				if (gWPArray[i]->flags & WPFLAG_BLUEONLY
					&& g_entities[bs->client].client->sess.sessionTeam != TEAM_BLUE)
				{
					//blue only wp, can't use
					continue;
				}
			}

			VectorSubtract(org, gWPArray[i]->origin, a);
			float fl_len = VectorLength(a);

			if (gWPArray[i]->flags & WPFLAG_WAITFORFUNC
				|| gWPArray[i]->flags & WPFLAG_NOMOVEFUNC
				|| gWPArray[i]->flags & WPFLAG_DESTROY_FUNCBREAK
				|| gWPArray[i]->flags & WPFLAG_FORCEPUSH
				|| gWPArray[i]->flags & WPFLAG_FORCEPULL)
			{
				//boost the distance for these waypoints so that we will try to avoid using them
				//if at all possible
				fl_len = fl_len + 500;
			}

			if (fl_len < bestdist)
			{
				bestdist = fl_len;
				bestindex = i;
			}
		}
	}

	return bestindex;
}

static qboolean is_heavy_weapon(const bot_state_t* bs, const int weapon)
{
	//right now we only show positive for weapons that can do this in primary fire mode
	switch (weapon)
	{
	case WP_MELEE:
		if (G_HeavyMelee(&g_entities[bs->client]))
		{
			return qtrue;
		}
		break;

	case WP_SABER:
	case WP_ROCKET_LAUNCHER:
	case WP_THERMAL:
	case WP_DET_PACK:
	case WP_CONCUSSION:
	case WP_FLECHETTE:
		return qtrue;
	default:;
	}

	return qfalse;
}

//use Force push or pull on local func_doors
static qboolean use_forceon_local(bot_state_t* bs, vec3_t origin, const qboolean pull)
{
	gentity_t* test = NULL;
	vec3_t center = { 0 };
	qboolean skip_push_pull = qfalse;

	if (bs->DontSpamPushPull > level.time)
	{
		//pushed/pulled for this waypoint recently
		skip_push_pull = qtrue;
	}

	if (!skip_push_pull)
	{
		//Force Push/Pull
		while ((test = G_Find(test, FOFS(classname), "func_door")) != NULL)
		{
			vec3_t pos2 = { 0 };
			vec3_t pos1 = { 0 };
			if (!(test->spawnflags & 2))
			{
				//can't use the Force to move this door, ignore
				continue;
			}

			if (test->wait < 0 && test->moverState == MOVER_POS2)
			{
				//locked in position already, ignore.
				continue;
			}

			//find center, pos1, pos2
			if (VectorCompare(vec3_origin, test->s.origin))
			{
				vec3_t size = { 0 };
				//does not have an origin brush, so pos1 & pos2 are relative to world origin, need to calc center
				VectorSubtract(test->r.absmax, test->r.absmin, size);
				VectorMA(test->r.absmin, 0.5, size, center);
				if (test->spawnflags & 1 && test->moverState == MOVER_POS1)
				{
					//if at pos1 and started open, make sure we get the center where it *started* because we're going to add back in the relative values pos1 and pos2
					VectorSubtract(center, test->pos1, center);
				}
				else if (!(test->spawnflags & 1) && test->moverState == MOVER_POS2)
				{
					//if at pos2, make sure we get the center where it *started* because we're going to add back in the relative values pos1 and pos2
					VectorSubtract(center, test->pos2, center);
				}
				VectorAdd(center, test->pos1, pos1);
				VectorAdd(center, test->pos2, pos2);
			}
			else
			{
				//actually has an origin, pos1 and pos2 are absolute
				VectorCopy(test->r.currentOrigin, center);
				VectorCopy(test->pos1, pos1);
				VectorCopy(test->pos2, pos2);
			}

			if (Distance(origin, center) > 400)
			{
				//too far away
				continue;
			}

			if (Distance(pos1, bs->eye) < Distance(pos2, bs->eye))
			{
				//pos1 is closer
				if (test->moverState == MOVER_POS1)
				{
					//at the closest pos
					if (pull)
					{
						//trying to pull, but already at closest point, so screw it
						continue;
					}
				}
				else if (test->moverState == MOVER_POS2)
				{
					//at farthest pos
					if (!pull)
					{
						//trying to push, but already at farthest point, so screw it
						continue;
					}
				}
			}
			else
			{
				//pos2 is closer
				if (test->moverState == MOVER_POS1)
				{
					//at the farthest pos
					if (!pull)
					{
						//trying to push, but already at farthest point, so screw it
						continue;
					}
				}
				else if (test->moverState == MOVER_POS2)
				{
					//at closest pos
					if (pull)
					{
						//trying to pull, but already at closest point, so screw it
						continue;
					}
				}
			}
			//we have a winner!
			break;
		}

		if (test)
		{
			//have a push/pull able door
			vec3_t view_dir = { 0 };
			vec3_t ang = { 0 };

			//doing special wp move
			bs->wpSpecial = qtrue;

			VectorSubtract(center, bs->eye, view_dir);
			vectoangles(view_dir, ang);
			VectorCopy(ang, bs->goalAngles);

			if (in_field_of_vision(bs->viewangles, 5, ang))
			{
				//use the force
				if (pull)
				{
					bs->doForcePull = level.time + 700;
				}
				else
				{
					bs->doForcePush = level.time + 700;
				}
				//Only press the button once every 15 seconds
				//this way the bots will be able to go up/down a lift weither the elevator
				//was up or down.
				//This debounce only applies to this waypoint.
				bs->DontSpamPushPull = level.time + 15000;
			}
			return qtrue;
		}
	}

	if (bs->DontSpamButton > level.time)
	{
		//pressed a button recently
		if (bs->useTime > level.time)
		{
			//holding down button
			//update the hacking buttons to account for lag about crap
			if (g_entities[bs->client].client->isHacking)
			{
				bs->useTime = bs->cur_ps.hackingTime + 100;
				bs->DontSpamButton = bs->useTime + 15000;
				bs->wpSpecial = qtrue;
				return qtrue;
			}

			//lost hack target.  clear things out
			bs->useTime = level.time;
			return qfalse;
		}
		return qfalse;
	}

	//use button checking
	while ((test = G_Find(test, FOFS(classname), "trigger_multiple")) != NULL)
	{
		if (test->flags & FL_INACTIVE)
		{
			//set by target_deactivate
			continue;
		}

		if (!(test->spawnflags & 4))
		{
			//can't use button this trigger
			continue;
		}

		if (test->alliedTeam)
		{
			if (g_entities[bs->client].client->sess.sessionTeam != test->alliedTeam)
			{
				//not useable by this team
				continue;
			}
		}

		FindOrigin(test, center);

		if (Distance(origin, center) > 200)
		{
			//too far away
			continue;
		}

		break;
	}

	if (!test)
	{
		//not luck so far
		while ((test = G_Find(test, FOFS(classname), "trigger_once")) != NULL)
		{
			if (test->flags & FL_INACTIVE)
			{
				//set by target_deactivate
				continue;
			}

			if (!test->use)
			{
				//trigger already fired
				continue;
			}

			if (!(test->spawnflags & 4))
			{
				//can't use button this trigger
				continue;
			}

			if (test->alliedTeam)
			{
				if (g_entities[bs->client].client->sess.sessionTeam != test->alliedTeam)
				{
					//not useable by this team
					continue;
				}
			}

			FindOrigin(test, center);

			if (Distance(origin, center) > 200)
			{
				//too far away
				continue;
			}

			break;
		}
	}

	if (test)
	{
		if (level.gametype == GT_SIEGE && test->idealclass && test->idealclass[0])
		{
			if (!G_NameInTriggerClassList(bgSiegeClasses[g_entities[bs->client].client->siegeClass].name,
				test->idealclass))
			{
				//not the right class to use this button
				if (!switch_siege_ideal_class(bs, test->idealclass))
				{
					//didn't want to switch to the class that hacks this trigger, call
					//for help and then see if there's a local breakable to just
					//smash it open.
					request_siege_assistance(bs, SPC_SUPPORT);
					return AttackLocalBreakable(bs);
				}
				//switched classes to be able to hack this target
				return qtrue;
			}
		}

		{
			vec3_t view_dir = { 0 };
			vec3_t ang = { 0 };
			bs->wpSpecial = qtrue;

			//you can use use
			//set view angles.
			if (test->spawnflags & 2)
			{
				//you have to face in the direction of the trigger to have it work
				vectoangles(test->movedir, ang);
			}
			else
			{
				VectorSubtract(center, bs->eye, view_dir);
				vectoangles(view_dir, ang);
			}
			VectorCopy(ang, bs->goalAngles);

			if (G_PointInBounds(bs->origin, test->r.absmin, test->r.absmax))
			{
				//inside trigger zone, press use.
				bs->useTime = level.time + test->genericValue7 + 100;
				bs->DontSpamButton = bs->useTime + 15000;
			}
			else
			{
				//need to move closer
				VectorSubtract(center, bs->origin, view_dir);

				view_dir[2] = 0;
				VectorNormalize(view_dir);

				trap->EA_Move(bs->client, view_dir, 5000);
			}
			return qtrue;
		}
	}
	return qfalse;
}

//just returns the favorite weapon.
static int favorite_weapon(bot_state_t* bs, const gentity_t* target, const qboolean have_check, const qboolean ammoCheck,
	const int ignore_weaps)
{
	int bestweight = -1;
	int bestweapon = 0;

	for (int i = 0; i < WP_NUM_WEAPONS; i++)
	{
		if (have_check &&
			!(BG_HasWeapon(bs->cur_ps.stats, i)))
		{
			//check to see if we actually have this weapon.
			continue;
		}

		if (ammoCheck &&
			bs->cur_ps.ammo[weaponData[i].ammoIndex] < weaponData[i].energyPerShot)
		{
			//check to see if we have enough ammo for this weapon.
			continue;
		}

		if (WP_MASK_HAS(ignore_weaps, i))
		{
			//check to see if this weapon is on our ignored weapons list
			continue;
		}

		if (target && target->inuse)
		{
			//do additional weapon checks based on our target's attributes.
			if (target->flags & FL_DMG_BY_HEAVY_WEAP_ONLY)
			{
				//don't use weapons that can't damage this target
				if (!is_heavy_weapon(bs, i))
				{
					continue;
				}
			}

			//try to use explosives on breakables if we can.
			if (strcmp(target->classname, "func_breakable") == 0)
			{
				if (i == WP_DET_PACK)
				{
					bestweight = 100;
					bestweapon = i;
				}
				else if (i == WP_THERMAL)
				{
					bestweight = 99;
					bestweapon = i;
				}
				else if (i == WP_ROCKET_LAUNCHER)
				{
					bestweight = 99;
					bestweapon = i;
				}
				else if (bs->botWeaponWeights[i] > bestweight)
				{
					bestweight = bs->botWeaponWeights[i];
					bestweapon = i;
				}
			}
			else
			{
				//no special requirements for this target.
				if (bs->botWeaponWeights[i] > bestweight)
				{
					bestweight = bs->botWeaponWeights[i];
					bestweapon = i;
				}
			}
		}
		else
		{
			//no target
			if (bs->botWeaponWeights[i] > bestweight)
			{
				bestweight = bs->botWeaponWeights[i];
				bestweapon = i;
			}
		}
	}

	if (/*level.gametype == GT_SIEGE
		&&*/ bestweapon == WP_NONE
		&& target && target->flags & FL_DMG_BY_HEAVY_WEAP_ONLY)
	{
		//we don't have the weapons to damage this thingy. call for help!
		request_siege_assistance(bs, SPC_DEMOLITIONIST);
	}

	return bestweapon;
}

void reset_wp_timers(bot_state_t* bs);

static qboolean have_heavy_weapon(const int weapons)
{
	if (WP_MASK_HAS(weapons, WP_SABER)
		|| WP_MASK_HAS(weapons, WP_ROCKET_LAUNCHER)
		|| WP_MASK_HAS(weapons, WP_THERMAL)
		|| WP_MASK_HAS(weapons, WP_TRIP_MINE)
		|| WP_MASK_HAS(weapons, WP_DET_PACK)
		|| WP_MASK_HAS(weapons, WP_CONCUSSION)
		|| WP_MASK_HAS(weapons, WP_FLECHETTE))
	{
		return qtrue;
	}
	return qfalse;
}

qboolean AttackLocalBreakable(bot_state_t* bs)
{
	gentity_t* test = NULL;
	const gentity_t* valid = NULL;
	qboolean defend = qfalse;
	vec3_t testorigin = { 0 };

	while ((test = G_Find(test, FOFS(classname), "func_breakable")) != NULL)
	{
		FindOrigin(test, testorigin);

		if (TargetDistance(bs, test, testorigin) < 300)
		{
			if (test->teamnodmg && test->teamnodmg == g_entities[bs->client].client->sess.sessionTeam)
			{
				//on a team that can't damage this breakable, as such defend it from immediate harm
				defend = qtrue;
			}

			valid = test;
			break;
		}

		//reset for next check
		VectorClear(testorigin);
	}

	if (valid)
	{
		//due to crazy stack overflow issues, just attack wildly while moving towards the
		//breakable
		trace_t tr = { 0 };
		const int desiredweap = favorite_weapon(bs, valid, qtrue, qtrue, 0);

		//visual check

		trap->Trace(&tr, bs->eye, NULL, NULL, testorigin, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

		if (tr.entityNum == test->s.number || tr.fraction == 1.0)
		{
			//we can see the breakable
			//doing special wp move
			bs->wpSpecial = qtrue;

			if (defend)
			{
				//defend this target since we can assume that the other team is going to try to
				bot_behave_defend_basic(bs, testorigin);
			}
			else if (test->flags & FL_DMG_BY_HEAVY_WEAP_ONLY && !is_heavy_weapon(bs, desiredweap))
			{
				//we currently don't have a heavy weap that we can use to destroy this target
				if (have_heavy_weapon(bs->cur_ps.stats[STAT_WEAPONS]))
				{
					//we have a weapon that could destroy this target but we don't have ammo
					bot_behave_defend_basic(bs, testorigin);
				}
				else
				{
					//go hunting for a weapon that can destroy this object
					bot_behave_defend_basic(bs, testorigin);
				}
			}
			else
			{
				//ATTACK!
				//determine which weapon you want to use
				if (desiredweap != bs->virtualWeapon)
				{
					//need to switch to desired weapon
					bot_select_choice_weapon(bs, desiredweap, qtrue);
				}
				//set visible flag so we'll attack this.
				bs->frame_Enemy_Vis = 1;
				bot_behave_attack_basic(bs, valid);
			}

			return qtrue;
		}
	}
	return qfalse;
}

static void wp_visible_update(bot_state_t* bs)
{
	if (org_visible_box(bs->origin, NULL, NULL, bs->wpCurrent->origin, bs->client))
	{
		//see the waypoint hold the counter
		bs->wpSeenTime = level.time + 3000;
	}
}

static qboolean calculate_jump(vec3_t origin, vec3_t dest)
{
	vec3_t flatorigin = { 0 };
	vec3_t flatdest = { 0 };
	const float height_dif = dest[2] - origin[2];

	VectorCopy(origin, flatorigin);
	VectorCopy(dest, flatdest);

	const float dist = Distance(flatdest, flatorigin);

	if (height_dif > 30 && dist < 100)
	{
		return qtrue;
	}
	return qfalse;
}

static void bot_move(bot_state_t* bs, vec3_t dest, const qboolean wptravel, qboolean strafe)
{
	// ---------------------------------------------------------
	// STACK-SAFE VECTOR SET (reused scratch vectors)
	// ---------------------------------------------------------
	vec3_t moveDir = { 0 }, view_dir = { 0 }, ang = { 0 };
	vec3_t scratch1 = { 0 }, scratch2 = { 0 }; // replaces 10+ separate locals
	qboolean movetrace = qtrue;

	// ---------------------------------------------------------
	// COMBAT GATING (C1-B)
	// Disable jumps ONLY when:
	//   - enemy exists
	//   - weapon is saber or melee
	//   - enemy is within 256 units
	// ---------------------------------------------------------
	const qboolean inSaberCombat =
		(bs->currentEnemy != NULL) &&
		(bs->cur_ps.weapon == WP_SABER || bs->cur_ps.weapon == WP_MELEE) &&
		(bs->frame_Enemy_Len < 256.0f);

	// ---------------------------------------------------------
	// VIEW DIRECTION
	// ---------------------------------------------------------
	VectorSubtract(dest, bs->eye, view_dir);
	vectoangles(view_dir, ang);
	VectorCopy(ang, bs->goalAngles);

	if (wptravel && !bs->wpCurrent)
	{
		return;
	}

	if (wptravel)
	{
		bs->goalAngles[PITCH] = 0;
	}

	// ---------------------------------------------------------
	// MOVE DIRECTION (2D)
	// ---------------------------------------------------------
	VectorSubtract(dest, bs->origin, moveDir);
	moveDir[2] = 0;
	VectorNormalize(moveDir);

	// ---------------------------------------------------------
	// WAYPOINT SPECIAL LOGIC
	// ---------------------------------------------------------
	if (wptravel)
	{
		// BREAKABLE
		if (bs->wpCurrent->flags & WPFLAG_DESTROY_FUNCBREAK)
		{
			if (AttackLocalBreakable(bs))
			{
				bs->wpSeenTime = level.time + 3000;
				return;
			}
		}

		// FORCE PUSH
		if (bs->wpCurrent->flags & WPFLAG_FORCEPUSH)
		{
			if (use_forceon_local(bs, bs->wpCurrent->origin, qfalse))
			{
				bs->wpSeenTime = level.time + 3000;
				return;
			}
		}

		// FORCE PULL
		if (bs->wpCurrent->flags & WPFLAG_FORCEPULL)
		{
			if (use_forceon_local(bs, bs->wpCurrent->origin, qtrue))
			{
				wp_visible_update(bs);
				return;
			}
		}

		// ---------------------------------------------------------
		// JUMP WAYPOINT — DISABLED DURING SABER COMBAT
		// ---------------------------------------------------------
		if ((bs->wpCurrent->flags & WPFLAG_JUMP) && !inSaberCombat)
		{
			// (Original jump logic preserved, but gated)
			vec3_t flatorigin = { 0 }, flatstart = { 0 }, flatend = { 0 };
			VectorCopy(bs->origin, flatorigin);
			VectorCopy(bs->wpCurrentLoc, flatstart);
			VectorCopy(bs->wpCurrent->origin, flatend);

			flatorigin[2] = flatstart[2] = flatend[2] = 0;

			const float diststart = Distance(flatorigin, flatstart);
			const float distend = Distance(flatorigin, flatend);

			VectorSubtract(dest, bs->origin, scratch1);
			vectoangles(scratch1, ang);

			strafe = qfalse; // never strafe during jump

			if (bs->cur_ps.groundEntityNum != ENTITYNUM_NONE &&
				(diststart < distend || bs->origin[2] < bs->wpCurrent->origin[2]))
			{
				if (ForcePowerforJump[force_jump_needed(bs->origin, bs->wpCurrent->origin)]
				> bs->cur_ps.fd.forcePower)
				{
					bs->wpSpecial = qtrue;
					return;
				}
			}

			// Velocity analysis
			scratch1[2] = 0;
			VectorNormalize(scratch1);

			VectorCopy(bs->cur_ps.velocity, scratch2);
			scratch2[2] = 0;
			const float hor_velo = VectorNormalize(scratch2);

			if ((diststart < distend &&
				(VectorCompare(vec3_origin, scratch2) || DotProduct(scratch2, scratch1) > .7))
				|| bs->cur_ps.groundEntityNum == ENTITYNUM_NONE)
			{
				vec3_t to_dest_flat = { 0 };
				qboolean hold_jump = qtrue;

				VectorSubtract(flatend, flatorigin, to_dest_flat);
				VectorNormalize(to_dest_flat);

				const float velo_scaler = DotProduct(to_dest_flat, scratch2);

				if (hor_velo)
				{
					const float time_to_end = distend / (hor_velo * velo_scaler);
					const float estVert = bs->origin[2] +
						bs->cur_ps.velocity[2] * time_to_end -
						g_gravity.value * time_to_end * time_to_end;

					if (estVert >= bs->wpCurrent->origin[2])
					{
						hold_jump = qfalse;
					}
				}

				if (hold_jump)
				{
					bs->jumpTime = level.time + 100;
					bs->wpSpecial = qtrue;
					wp_visible_update(bs);
					trap->EA_Move(bs->client, moveDir, 5000);
					return;
				}
			}
		}

		bs->wpSpecial = qfalse;

		// WAITFORFUNC
		if (bs->wpCurrent->flags & WPFLAG_WAITFORFUNC)
		{
			if (!check_for_func(bs->wpCurrent->origin, bs->client))
			{
				wp_visible_update(bs);
				return;
			}
		}

		// NOMOVEFUNC
		if (bs->wpCurrent->flags & WPFLAG_NOMOVEFUNC)
		{
			if (check_for_func(bs->wpCurrent->origin, bs->client))
			{
				wp_visible_update(bs);
				return;
			}
		}

		// DUCK
		if (bs->wpCurrent->flags & WPFLAG_DUCK)
		{
			bs->duckTime = level.time + 100;
		}

		// VIS CHECK
		if (!(bs->wpCurrent->flags & WPFLAG_NOVIS))
		{
			wp_visible_update(bs);
		}
		else
		{
			movetrace = qfalse;
			strafe = qfalse;
		}
	}
	else
	{
		// ---------------------------------------------------------
		// NON-WAYPOINT JUMP — DISABLED DURING SABER COMBAT
		// ---------------------------------------------------------
		if (!inSaberCombat && calculate_jump(bs->origin, dest))
		{
			bot_obstacle_jump_time[bs->client] = level.time + 400; // the way goes up: this jump is allowed (bot_calm_movement)
			bs->jumpTime = level.time + 100;
		}
	}

	// ---------------------------------------------------------
	// STRAFING
	// ---------------------------------------------------------
	if (strafe)
	{
		if (bs->meleeStrafeTime < level.time)
		{
			bs->meleeStrafeDir = Q_irand(0, 2);
			bs->meleeStrafeTime = level.time + Q_irand(500, 1000);
		}

		adjustfor_strafe(bs, moveDir);
	}

	// ---------------------------------------------------------
	// TRACE MOVE
	// ---------------------------------------------------------
	if (movetrace)
	{
		trace_move(bs, moveDir, bs->DestIgnore);
	}

	// ---------------------------------------------------------
	// FINAL MOVEMENT
	// ---------------------------------------------------------
	if (DistanceHorizontal(bs->origin, dest) > 10)
	{
		trap->EA_Move(bs->client, moveDir, 5000);
	}
}

static qboolean dont_block_allies(bot_state_t* bs)
{
	for (int i = 0; i < level.maxclients; i++)
	{
		if (i != bs->client //not the bot
			&& g_entities[i].inuse && g_entities[i].client //valid player
			&& g_entities[i].client->pers.connected == CON_CONNECTED //who is connected
			&& !(g_entities[i].s.eFlags & EF_DEAD) //and isn't dead
			&& g_entities[i].client->sess.sessionTeam == g_entities[bs->client].client->sess.sessionTeam
			//is on our team
			&& Distance(g_entities[i].client->ps.origin, bs->origin) < 50) //and we're too close to them.
		{
			//on your team and too close
			vec3_t moveDir = { 0 }, dest_origin = { 0 };
			VectorSubtract(bs->origin, g_entities[i].client->ps.origin, moveDir);
			VectorAdd(bs->origin, moveDir, dest_origin);
			bot_move(bs, dest_origin, qfalse, qfalse);
			return qtrue;
		}
	}
	return qfalse;
}

static void wp_touch(bot_state_t* bs)
{
	//Touched the target WP
	int i = find_on_route(bs->wpCurrent->index, bs->botRoute);

	if (i == -1)
	{
		//This wp isn't on the route
		if (find_ideal_pathto_wp(bs, bs->wpCurrent->index, bs->wpDestination->index, -2, bs->botRoute) == -1)
		{
			//couldn't find new path to destination!
			bs->wpCurrent = NULL;
			bot_move(bs, bs->DestPosition, qfalse, qfalse);
			return;
		}
		//set wp timers
		reset_wp_timers(bs);
	}

	i = find_on_route(bs->wpCurrent->index, bs->botRoute);
	i++;

	if (i >= MAX_WPARRAY_SIZE || bs->botRoute[i] == -1)
	{
		//at destination wp
		bs->wpCurrent = bs->wpDestination;
		VectorCopy(bs->origin, bs->wpCurrentLoc);
		reset_wp_timers(bs);
		return;
	}
	if (!gWPArray[i] || !gWPArray[i]->inuse)
	{
		return;
	}

	bs->wpCurrent = gWPArray[bs->botRoute[i]];
	VectorCopy(bs->origin, bs->wpCurrentLoc);
	reset_wp_timers(bs);
}

void reset_wp_timers(bot_state_t* bs)
{
	if (bs->wpCurrent->flags & WPFLAG_WAITFORFUNC
		|| bs->wpCurrent->flags & WPFLAG_NOMOVEFUNC
		|| bs->wpCurrent->flags & WPFLAG_DESTROY_FUNCBREAK
		|| bs->wpCurrent->flags & WPFLAG_FORCEPUSH
		|| bs->wpCurrent->flags & WPFLAG_FORCEPULL)
	{
		//it's an elevator or something waypoint time needs to be longer.
		bs->wpSeenTime = level.time + 30000;
		bs->wpTravelTime = level.time + 30000;
	}
	else if (bs->wpCurrent->flags & WPFLAG_NOVIS)
	{
		//10 sec
		bs->wpSeenTime = level.time + 10000;
		bs->wpTravelTime = level.time + 10000;
	}
	else
	{
		//3 sec visual time
		bs->wpSeenTime = level.time + 3000;

		//10 sec move time
		bs->wpTravelTime = level.time + 10000;
	}

	if (bs->wpCurrent->index == bs->wpDestination->index)
	{
		//just touched our destination node
		bs->wpTouchedDest = qtrue;
	}
	else
	{
		//reset the final node touched flag
		bs->wpTouchedDest = qfalse;
	}

	bs->AltRouteCheck = qfalse;
	bs->DontSpamPushPull = 0;
}

//wpDirection
//0 == FORWARD
//1 == BACKWARD

//see if this is a valid waypoint to pick up in our
//current state (whatever that may be)
static int pass_way_check(const bot_state_t* bs, const int windex)
{
	if (!gWPArray[windex] || !gWPArray[windex]->inuse)
	{
		//bad point index
		return 0;
	}

	if (RMG.integer)
	{
		if (gWPArray[windex]->flags & WPFLAG_RED_FLAG ||
			gWPArray[windex]->flags & WPFLAG_BLUE_FLAG)
		{
			//red or blue flag, we'd like to get here
			return 1;
		}
	}

	if (bs->wpDirection && gWPArray[windex]->flags & WPFLAG_ONEWAY_FWD)
	{
		//we're not travelling in a direction on the trail that will allow us to pass this point
		return 0;
	}
	if (!bs->wpDirection && gWPArray[windex]->flags & WPFLAG_ONEWAY_BACK)
	{
		//we're not travelling in a direction on the trail that will allow us to pass this point
		return 0;
	}

	if (bs->wpCurrent && gWPArray[windex]->forceJumpTo &&
		gWPArray[windex]->origin[2] > bs->wpCurrent->origin[2] + 64 &&
		bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION] < gWPArray[windex]->forceJumpTo)
	{
		//waypoint requires force jump level greater than our current one to pass
		return 0;
	}

	return 1;
}

//tally up the distance between two waypoints
static float total_trail_distance(const int start, const int end)
{
	int beginat = 0;
	int endat = 0;

	float distancetotal = 0;

	if (start > end)
	{
		beginat = end;
		endat = start;
	}
	else
	{
		beginat = start;
		endat = end;
	}

	while (beginat < endat)
	{
		if (beginat >= gWPNum || !gWPArray[beginat] || !gWPArray[beginat]->inuse)
		{
			//invalid waypoint index
			return -1;
		}

		if (!RMG.integer)
		{
			if (end > start && gWPArray[beginat]->flags & WPFLAG_ONEWAY_BACK ||
				start > end && gWPArray[beginat]->flags & WPFLAG_ONEWAY_FWD)
			{
				//a one-way point, this means this path cannot be travelled to the final point
				return -1;
			}
		}

#if 0 //disabled force jump checks for now
		if (gWPArray[beginat]->forceJumpTo)
		{
			if (gWPArray[beginat - 1] && gWPArray[beginat - 1]->origin[2] + 64 < gWPArray[beginat]->origin[2])
			{
				gdif = gWPArray[beginat]->origin[2] - gWPArray[beginat - 1]->origin[2];
			}

			if (gdif)
			{
				if (bs && bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION] < gWPArray[beginat]->forceJumpTo)
				{
					return -1;
				}
			}
		}

		if (bs->wpCurrent && gWPArray[windex]->forceJumpTo &&
			gWPArray[windex]->origin[2] > (bs->wpCurrent->origin[2] + 64) &&
			bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION] < gWPArray[windex]->forceJumpTo)
		{
			return -1;
		}
#endif

		distancetotal += gWPArray[beginat]->disttonext;

		beginat++;
	}

	return distancetotal;
}

//see if there's a route shorter than our current one to get
//to the final destination we currently desire
static void check_for_shorter_routes(bot_state_t* bs, const int newwpindex)
{
	int i = 0;
	int fj = 0;

	if (!bs->wpDestination)
	{
		return;
	}

	//set our traversal direction based on the index of the point
	if (newwpindex < bs->wpDestination->index)
	{
		bs->wpDirection = 0;
	}
	else if (newwpindex > bs->wpDestination->index)
	{
		bs->wpDirection = 1;
	}

	//can't switch again yet
	if (bs->wpSwitchTime > level.time)
	{
		return;
	}

	//no neighboring points to check off of
	if (!gWPArray[newwpindex]->neighbornum)
	{
		return;
	}

	//get the trail distance for our wp
	int bestindex = newwpindex;
	float bestlen = total_trail_distance(newwpindex, bs->wpDestination->index);

	while (i < gWPArray[newwpindex]->neighbornum)
	{
		//now go through the neighbors and check the distance to the desired point from each neighbor
		const float checklen = total_trail_distance(gWPArray[newwpindex]->neighbors[i].num, bs->wpDestination->index);

		if (checklen < bestlen - 64 || bestlen == -1)
		{
			//this path covers less distance, let's take it instead
			if (bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION] >= gWPArray[newwpindex]->neighbors[i].forceJumpTo)
			{
				bestlen = checklen;
				bestindex = gWPArray[newwpindex]->neighbors[i].num;

				if (gWPArray[newwpindex]->neighbors[i].forceJumpTo)
				{
					fj = gWPArray[newwpindex]->neighbors[i].forceJumpTo;
				}
				else
				{
					fj = 0;
				}
			}
		}

		i++;
	}

	if (bestindex != newwpindex && bestindex != -1)
	{
		//we found a path we want to switch to, let's do it
		bs->wpCurrent = gWPArray[bestindex];
		bs->wpSwitchTime = level.time + 3000;

		if (fj)
		{
			//do we have to force jump to get to this neighbor?
#ifndef FORCEJUMP_INSTANTMETHOD
			bs->forceJumpChargeTime = level.time + 1000;
			bs->beStill = level.time + 1000;
			bs->forceJumping = bs->forceJumpChargeTime;
#else
			bs->beStill = level.time + 500;
			bs->jumpTime = level.time + fj * 1200;
			bs->jDelay = level.time + 200;
			bs->forceJumping = bs->jumpTime;
#endif
		}
	}
}

//Find the origin location of a given entity
static void find_origins(const gentity_t* ent, vec3_t origin)
{
	if (!ent->classname)
	{
		//some funky entity, just set vec3_origin
		VectorCopy(vec3_origin, origin);
		return;
	}

	if (ent->client)
	{
		VectorCopy(ent->client->ps.origin, origin);
	}
	else
	{
		if (strcmp(ent->classname, "func_breakable") == 0
			|| strcmp(ent->classname, "trigger_multiple") == 0
			|| strcmp(ent->classname, "trigger_once") == 0
			|| strcmp(ent->classname, "func_usable") == 0)
		{
			//func_breakable's don't have normal origin data
			origin[0] = (ent->r.absmax[0] + ent->r.absmin[0]) / 2;
			origin[1] = (ent->r.absmax[1] + ent->r.absmin[1]) / 2;
			origin[2] = (ent->r.absmax[2] + ent->r.absmin[2]) / 2;
		}
		else
		{
			VectorCopy(ent->r.currentOrigin, origin);
		}
	}
}

static float target_distances(const bot_state_t* bs, const gentity_t* target, vec3_t targetorigin)
{
	if (strcmp(target->classname, "misc_siege_item") == 0
		|| strcmp(target->classname, "func_breakable") == 0
		|| target->client && target->client->NPC_class == CLASS_RANCOR)
	{
		vec3_t enemy_origin = { 0 };
		//flatten origin heights and measure
		VectorCopy(targetorigin, enemy_origin);
		if (fabs(enemy_origin[2] - bs->eye[2]) < 150)
		{
			//don't flatten unless you're on the same relative plane
			enemy_origin[2] = bs->eye[2];
		}

		if (target->client && target->client->NPC_class == CLASS_RANCOR)
		{
			//Rancors are big and stuff
			return Distance(bs->eye, enemy_origin) - 60;
		}
		if (strcmp(target->classname, "misc_siege_item") == 0)
		{
			//assume this is a misc_siege_item.  These have absolute based mins/maxs.
			//Scale for the entity's bounding box
			float adjustor = 0.0f;
			const float x = fabs(bs->eye[0] - enemy_origin[0]);
			const float y = fabs(bs->eye[1] - enemy_origin[1]);
			const float z = fabs(bs->eye[2] - enemy_origin[2]);

			//find the general direction of the impact to determine which bbox length to
			//scale with
			if (x > y && x > z)
			{
				//x
				adjustor = target->r.maxs[0];
			}
			else if (y > x && y > z)
			{
				//y
				adjustor = target->r.maxs[1];
			}
			else
			{
				//z
				adjustor = target->r.maxs[2];
			}

			return Distance(bs->eye, enemy_origin) - adjustor + 15;
		}
		if (strcmp(target->classname, "func_breakable") == 0)
		{
			//Scale for the entity's bounding box
			float adjustor = 0.0f;

			//find the smallest min/max and use that.
			if (target->r.absmax[0] - enemy_origin[0] < target->r.absmax[1] - enemy_origin[1])
			{
				adjustor = target->r.absmax[0] - enemy_origin[0];
			}
			else
			{
				adjustor = target->r.absmax[1] - enemy_origin[1];
			}

			return Distance(bs->eye, enemy_origin) - adjustor + 15;
		}
		//func_breakable
		return Distance(bs->eye, enemy_origin);
	}
	//standard stuff
	return Distance(bs->eye, targetorigin);
}

static qboolean isa_heavy_weapon(const bot_state_t* bs, const int weapon)
{
	//right now we only show positive for weapons that can do this in primary fire mode
	switch (weapon)
	{
	case WP_MELEE:
		if (G_HeavyMelee(&g_entities[bs->client]))
		{
			return qtrue;
		}
		break;

	case WP_SABER:
	case WP_ROCKET_LAUNCHER:
	case WP_THERMAL:
	case WP_DET_PACK:
	case WP_CONCUSSION:
	case WP_FLECHETTE:
		return qtrue;
	default:;
	}

	return qfalse;
}

static int favorite_weapons(const bot_state_t* bs, const gentity_t* target, const qboolean have_check,
	const qboolean ammo_check,
	const int ignore_weaps)
{
	int bestweight = -1;
	int bestweapon = 0;

	for (int i = 0; i < WP_NUM_WEAPONS; i++)
	{
		if (have_check &&
			!(BG_HasWeapon(bs->cur_ps.stats, i)))
		{
			//check to see if we actually have this weapon.
			continue;
		}

		if (ammo_check &&
			bs->cur_ps.ammo[weaponData[i].ammoIndex] < weaponData[i].energyPerShot)
		{
			//check to see if we have enough ammo for this weapon.
			continue;
		}

		if (WP_MASK_HAS(ignore_weaps, i))
		{
			//check to see if this weapon is on our ignored weapons list
			continue;
		}

		if (target && target->inuse)
		{
			//do additional weapon checks based on our target's attributes.
			if (target->flags & FL_DMG_BY_HEAVY_WEAP_ONLY)
			{
				//don't use weapons that can't damage this target
				if (!isa_heavy_weapon(bs, i))
				{
					continue;
				}
			}

			//try to use explosives on breakables if we can.
			if (strcmp(target->classname, "func_breakable") == 0)
			{
				if (i == WP_DET_PACK)
				{
					bestweight = 100;
					bestweapon = i;
				}
				else if (i == WP_THERMAL)
				{
					bestweight = 99;
					bestweapon = i;
				}
				else if (i == WP_ROCKET_LAUNCHER)
				{
					bestweight = 99;
					bestweapon = i;
				}
				else if (bs->botWeaponWeights[i] > bestweight)
				{
					bestweight = bs->botWeaponWeights[i];
					bestweapon = i;
				}
			}
			else
			{
				//no special requirements for this target.
				if (bs->botWeaponWeights[i] > bestweight)
				{
					bestweight = bs->botWeaponWeights[i];
					bestweapon = i;
				}
			}
		}
		else
		{
			//no target
			if (bs->botWeaponWeights[i] > bestweight)
			{
				bestweight = bs->botWeaponWeights[i];
				bestweapon = i;
			}
		}
	}

	return bestweapon;
}

//Find the number of players useing this basic class on team.
static int numberof_siege_basic_classes(const int team, const int base_class)
{
	const siegeClass_t* hold_class = BG_GetClassOnBaseClass(team, base_class, 0);
	int num_players = 0;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (ent && ent->client && ent->client->pers.connected == CON_CONNECTED
			&& ent->client->sess.siegeClass && ent->client->sess.sessionTeam == team)
		{
			if (strcmp(ent->client->sess.siegeClass, hold_class->name) == 0)
			{
				num_players++;
			}
		}
	}
	return num_players;
}

static qboolean have_heavy_weapons(const int weapons)
{
	if (WP_MASK_HAS(weapons, WP_SABER)
		|| WP_MASK_HAS(weapons, WP_ROCKET_LAUNCHER)
		|| WP_MASK_HAS(weapons, WP_THERMAL)
		|| WP_MASK_HAS(weapons, WP_TRIP_MINE)
		|| WP_MASK_HAS(weapons, WP_DET_PACK)
		|| WP_MASK_HAS(weapons, WP_CONCUSSION)
		|| WP_MASK_HAS(weapons, WP_FLECHETTE))
	{
		return qtrue;
	}
	return qfalse;
}

static int find_heavy_weapon_classse(const int team, const int index, const qboolean saber)
{
	int num_heavy_weap_classes = 0;

	const siegeTeam_t* stm = BG_SiegeFindThemeForTeam(team);
	if (!stm)
	{
		return -1;
	}

	// Loop through all the classes for this team
	for (int i = 0; i < stm->numClasses; i++)
	{
		if (!saber)
		{
			if (have_heavy_weapons(stm->classes[i]->weapons))
			{
				if (index == num_heavy_weap_classes)
				{
					return stm->classes[i]->playerClass;
				}
				num_heavy_weap_classes++;
			}
		}
		else
		{
			//look for saber
			if (WP_MASK_HAS(stm->classes[i]->weapons, WP_SABER))
			{
				if (index == num_heavy_weap_classes)
				{
					return stm->classes[i]->playerClass;
				}
				num_heavy_weap_classes++;
			}
		}
	}

	//no heavy weapons/saber carrying units at this index
	return -1;
}

void request_siege_assistance(bot_state_t* bs, const int base_class)
{
	if (bs->vchatTime > level.time)
	{
		//recently did vchat, don't do it now.
		return;
	}

	if (level.gametype == GT_FFA || level.gametype == GT_HOLOCRON)
	{
		return;
	}

	switch (base_class)
	{
	case SPC_DEMOLITIONIST:
		trap->EA_Command(bs->client, "voice_cmd req_demo");
		bs->vchatTime = level.time + Q_irand(25000, 45000);
		break;
	case SPC_SUPPORT:
		trap->EA_Command(bs->client, "voice_cmd req_tech");
		bs->vchatTime = level.time + Q_irand(25000, 45000);
		break;
	case SPOTTED_SNIPER:
		trap->EA_Command(bs->client, "voice_cmd spot_sniper");
		bs->vchatTime = level.time + Q_irand(25000, 45000);
		break;
	case SPOTTED_TROOPS:
		trap->EA_Command(bs->client, "voice_cmd spot_troops");
		bs->vchatTime = level.time + Q_irand(12000, 30000);
		break;
	case REQUEST_SUPPLIES:
		trap->EA_Command(bs->client, "voice_cmd req_sup");
		bs->vchatTime = level.time + Q_irand(60000, 75000);
		break;
	case REQUEST_ASSISTANCE:
		trap->EA_Command(bs->client, "voice_cmd req_assist");
		bs->vchatTime = level.time + Q_irand(15000, 30000);
		break;
	case REQUEST_MEDIC:
		trap->EA_Command(bs->client, "voice_cmd req_medic");
		bs->vchatTime = level.time + Q_irand(5000, 10000);
		break;
	case TACTICAL_COVERME:
		trap->EA_Command(bs->client, "voice_cmd tac_cover");
		bs->vchatTime = level.time + Q_irand(10000, 25000);
		break;
	case TACTICAL_HOLDPOSITION:
		trap->EA_Command(bs->client, "voice_cmd tac_hold");
		bs->vchatTime = level.time + Q_irand(5000, 12000);
		break;
	case TACTICAL_FOLLOW:
		trap->EA_Command(bs->client, "voice_cmd tac_follow");
		bs->vchatTime = level.time + Q_irand(25000, 45000);
		break;
	case REPLY_YES:
		trap->EA_Command(bs->client, "voice_cmd reply_yes");
		bs->vchatTime = level.time + Q_irand(2000, 4000);
		break;
	case REPLY_COMING:
		trap->EA_Command(bs->client, "voice_cmd reply_coming");
		bs->vchatTime = level.time + Q_irand(2000, 4000);
		break;
	default:;
	}
}

//Should we switch classes to destroy this breakable or just call for help?
//saber = saber only destroyable?
static void should_switcha_siege_classes(bot_state_t* bs, const qboolean saber)
{
	int i = 0;

	int class_num = find_heavy_weapon_classse(g_entities[bs->client].client->sess.siegeDesiredTeam, i, saber);
	while (class_num != -1)
	{
		const int x = numberof_siege_basic_classes(g_entities[bs->client].client->sess.siegeDesiredTeam, class_num);
		if (x)
		{
			//request assistance for this class since we already have someone
			//playing that class
			request_siege_assistance(bs, SPC_DEMOLITIONIST);
			return;
		}

		//ok, noone is using that class check for the next
		//indexed heavy weapon class
		i++;
		class_num = find_heavy_weapon_classse(g_entities[bs->client].client->sess.siegeDesiredTeam, i, saber);
	}

	//ok, noone else is using a siege class with a heavyweapon.  Switch to
	//one ourselves
	i--;
	class_num = find_heavy_weapon_classse(g_entities[bs->client].client->sess.siegeDesiredTeam, i, saber);

	if (class_num == -1)
	{
		//what the?!
		//G_Printf("couldn't find a siege class with a heavy weapon in ShouldSwitchaSiegeClasses().\n");
	}
	else
	{
		//switch to this class
		siegeClass_t* hold_class = BG_GetClassOnBaseClass(g_entities[bs->client].client->sess.siegeDesiredTeam,
			class_num,
			0);
		trap->EA_Command(bs->client, va("siegeclass \"%s\"\n", hold_class->name));
	}
}

//check/select the chosen weapon
int bot_select_choice_weapon(bot_state_t* bs, const int weapon, const int doselection)
{
	int hasit = 0;
	int i = 0;

	// ------------------------------------------------------------
	// Force-only bot class: never selects or uses any weapon
	// ------------------------------------------------------------
	if (g_entities[bs->client].client &&
		(g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER ||
			g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER))
	{
		return 0; // explicit qfalse
	}

	// ------------------------------------------------------------
	// Check if bot has the weapon and enough ammo
	// ------------------------------------------------------------
	while (i < WP_NUM_WEAPONS)
	{
		if (i == weapon &&
			(BG_HasWeapon(bs->cur_ps.stats, i)) &&
			bs->cur_ps.ammo[weaponData[i].ammoIndex] >= weaponData[i].energyPerShot)
		{
			hasit = 1;
			break;
		}

		i++;
	}

	// ------------------------------------------------------------
	// If bot has the weapon and wants to switch to it
	// ------------------------------------------------------------
	if (hasit &&
		bs->cur_ps.weapon != weapon &&
		doselection &&
		bs->virtualWeapon != weapon)
	{
		bs->virtualWeapon = weapon;
		bot_select_weapon(bs->client, weapon);
		return 2; // explicit: weapon switched
	}

	// ------------------------------------------------------------
	// Bot has the weapon but no switch needed
	// ------------------------------------------------------------
	if (hasit)
	{
		return 1; // explicit: weapon available
	}

	// ------------------------------------------------------------
	// Bot does not have the weapon
	// ------------------------------------------------------------
	return 0; // explicit qfalse
}

static qboolean attack_local_breakables(bot_state_t* bs)
{
	gentity_t* test = NULL;
	const gentity_t* valid = NULL;
	qboolean defend = qfalse;
	vec3_t testorigin = { 0 };

	while ((test = G_Find(test, FOFS(classname), "func_breakable")) != NULL)
	{
		find_origins(test, testorigin);

		if (target_distances(bs, test, testorigin) < 300)
		{
			if (test->teamnodmg && test->teamnodmg == g_entities[bs->client].client->sess.sessionTeam)
			{
				//on a team that can't damage this breakable, as such defend it from immediate harm
				defend = qtrue;
			}

			valid = test;
			break;
		}

		//reset for next check
		VectorClear(testorigin);
	}

	if (valid)
	{
		//due to crazy stack overflow issues, just attack wildly while moving towards the
		//breakable
		trace_t tr = { 0 };
		const int desiredweap = favorite_weapons(bs, valid, qtrue, qtrue, 0);

		//visual check
		trap->Trace(&tr, bs->eye, NULL, NULL, testorigin, bs->client, MASK_SOLID, qfalse, 0, 0);

		if (tr.entityNum == test->s.number || tr.fraction == 1.0)
		{
			//we can see the breakable
			//doing special wp move
			bs->wpSpecial = qtrue;

			if (defend)
			{
				//defend this target since we can assume that the other team is going to try to
				//destroy this thingy
				siege_defend_from_attackers(bs);
			}
			else if (test->flags & FL_DMG_BY_HEAVY_WEAP_ONLY && !isa_heavy_weapon(bs, desiredweap))
			{
				//we currently don't have a heavy weap that we can use to destroy this target
				if (have_heavy_weapons(bs->cur_ps.stats[STAT_WEAPONS]))
				{
					//we have a weapon that could destroy this target but we don't have ammo
					//RAFIXME:  at this point we should have the bot go look for some ammo
					//but for now just defend this area.
					siege_defend_from_attackers(bs);
				}
				else if (level.gametype == GT_SIEGE)
				{
					//ok, check to see if we should switch classes if noone else can blast this
					should_switcha_siege_classes(bs, qfalse);
					siege_defend_from_attackers(bs);
				}
				else
				{
					//go hunting for a weapon that can destroy this object
					//RAFIXME:  Add this code
					siege_defend_from_attackers(bs);
				}
			}
			else if (test->flags & FL_DMG_BY_SABER_ONLY && !(BG_HasWeapon(bs->cur_ps.stats, WP_SABER)))
			{
				//This is only damaged by sabers and we don't have a saber
				should_switcha_siege_classes(bs, qtrue);
				siege_defend_from_attackers(bs);
			}
			else
			{
				//ATTACK!
				//determine which weapon you want to use
				if (desiredweap != bs->virtualWeapon)
				{
					//need to switch to desired weapon
					bot_select_choice_weapon(bs, desiredweap, qtrue);
				}
				//set visible flag so we'll attack this.
				bs->frame_Enemy_Vis = 1;
				trap->EA_Attack(bs->client);
			}

			return qtrue;
		}
	}
	return qfalse;
}

static qboolean use_forceon_locals(bot_state_t* bs, vec3_t origin, const qboolean pull)
{
	gentity_t* test = NULL;
	vec3_t center = { 0 };
	qboolean skip_push_pull = qfalse;

	if (bs->DontSpamPushPull > level.time)
	{
		//pushed/pulled for this waypoint recently
		skip_push_pull = qtrue;
	}

	if (!skip_push_pull)
	{
		//Force Push/Pull
		while ((test = G_Find(test, FOFS(classname), "func_door")) != NULL)
		{
			vec3_t pos2 = { 0 };
			vec3_t pos1 = { 0 };
			if (!(test->spawnflags & 2))
			{
				//can't use the Force to move this door, ignore
				continue;
			}

			if (test->wait < 0 && test->moverState == MOVER_POS2)
			{
				//locked in position already, ignore.
				continue;
			}

			//find center, pos1, pos2
			if (VectorCompare(vec3_origin, test->s.origin))
			{
				vec3_t size = { 0 };
				//does not have an origin brush, so pos1 & pos2 are relative to world origin, need to calc center
				VectorSubtract(test->r.absmax, test->r.absmin, size);
				VectorMA(test->r.absmin, 0.5, size, center);
				if (test->spawnflags & 1 && test->moverState == MOVER_POS1)
				{
					//if at pos1 and started open, make sure we get the center where it *started* because we're going to add back in the relative values pos1 and pos2
					VectorSubtract(center, test->pos1, center);
				}
				else if (!(test->spawnflags & 1) && test->moverState == MOVER_POS2)
				{
					//if at pos2, make sure we get the center where it *started* because we're going to add back in the relative values pos1 and pos2
					VectorSubtract(center, test->pos2, center);
				}
				VectorAdd(center, test->pos1, pos1);
				VectorAdd(center, test->pos2, pos2);
			}
			else
			{
				//actually has an origin, pos1 and pos2 are absolute
				VectorCopy(test->r.currentOrigin, center);
				VectorCopy(test->pos1, pos1);
				VectorCopy(test->pos2, pos2);
			}

			if (Distance(origin, center) > 400)
			{
				//too far away
				continue;
			}

			if (Distance(pos1, bs->eye) < Distance(pos2, bs->eye))
			{
				//pos1 is closer
				if (test->moverState == MOVER_POS1)
				{
					//at the closest pos
					if (pull)
					{
						//trying to pull, but already at closest point, so screw it
						continue;
					}
				}
				else if (test->moverState == MOVER_POS2)
				{
					//at farthest pos
					if (!pull)
					{
						//trying to push, but already at farthest point, so screw it
						continue;
					}
				}
			}
			else
			{
				//pos2 is closer
				if (test->moverState == MOVER_POS1)
				{
					//at the farthest pos
					if (!pull)
					{
						//trying to push, but already at farthest point, so screw it
						continue;
					}
				}
				else if (test->moverState == MOVER_POS2)
				{
					//at closest pos
					if (pull)
					{
						//trying to pull, but already at closest point, so screw it
						continue;
					}
				}
			}
			//we have a winner!
			break;
		}

		if (test)
		{
			//have a push/pull able door
			vec3_t view_dir = { 0 };
			vec3_t ang = { 0 };

			//doing special wp move
			bs->wpSpecial = qtrue;

			VectorSubtract(center, bs->eye, view_dir);
			vectoangles(view_dir, ang);
			VectorCopy(ang, bs->goalAngles);

			if (in_field_of_vision(bs->viewangles, 5, ang))
			{
				//use the force
				if (pull)
				{
					bs->doForcePull = level.time + 700;
				}
				else
				{
					bs->doForcePush = level.time + 700;
				}
				//Only press the button once every 15 seconds
				//this way the bots will be able to go up/down a lift weither the elevator
				//was up or down.
				//This debounce only applies to this waypoint.
				bs->DontSpamPushPull = level.time + 15000;
			}
			return qtrue;
		}
	}

	if (bs->DontSpamButton > level.time)
	{
		//pressed a button recently
		if (bs->useTime > level.time)
		{
			//holding down button
			//update the hacking buttons to account for lag about crap
			if (g_entities[bs->client].client->isHacking)
			{
				bs->useTime = bs->cur_ps.hackingTime + 100;
				bs->DontSpamButton = bs->useTime + 15000;
				bs->wpSpecial = qtrue;
				return qtrue;
			}

			//lost hack target.  clear things out
			bs->useTime = level.time;
			return qfalse;
		}
		return qfalse;
	}

	//use button checking
	while ((test = G_Find(test, FOFS(classname), "trigger_multiple")) != NULL)
	{
		if (test->flags & FL_INACTIVE)
		{
			//set by target_deactivate
			continue;
		}

		if (!(test->spawnflags & 4))
		{
			//can't use button this trigger
			continue;
		}

		if (test->alliedTeam)
		{
			if (g_entities[bs->client].client->sess.sessionTeam != test->alliedTeam)
			{
				//not useable by this team
				continue;
			}
		}

		find_origins(test, center);

		if (Distance(origin, center) > 200)
		{
			//too far away
			continue;
		}

		break;
	}

	if (!test)
	{
		//not luck so far
		while ((test = G_Find(test, FOFS(classname), "trigger_once")) != NULL)
		{
			if (test->flags & FL_INACTIVE)
			{
				//set by target_deactivate
				continue;
			}

			if (!test->use)
			{
				//trigger already fired
				continue;
			}

			if (!(test->spawnflags & 4))
			{
				//can't use button this trigger
				continue;
			}

			if (test->alliedTeam)
			{
				if (g_entities[bs->client].client->sess.sessionTeam != test->alliedTeam)
				{
					//not useable by this team
					continue;
				}
			}

			find_origins(test, center);

			if (Distance(origin, center) > 200)
			{
				//too far away
				continue;
			}

			break;
		}
	}

	if (test)
	{
		vec3_t view_dir = { 0 };
		vec3_t ang = { 0 };
		bs->wpSpecial = qtrue;

		//you can use use
		//set view angles.
		if (test->spawnflags & 2)
		{
			//you have to face in the direction of the trigger to have it work
			vectoangles(test->movedir, ang);
		}
		else
		{
			VectorSubtract(center, bs->eye, view_dir);
			vectoangles(view_dir, ang);
		}
		VectorCopy(ang, bs->goalAngles);

		if (G_PointInBounds(bs->origin, test->r.absmin, test->r.absmax))
		{
			//inside trigger zone, press use.
			bs->useTime = level.time + test->genericValue7 + 100;
			bs->DontSpamButton = bs->useTime + 15000;
		}
		else
		{
			//need to move closer
			VectorSubtract(center, bs->origin, view_dir);

			view_dir[2] = 0;
			VectorNormalize(view_dir);

			trap->EA_Move(bs->client, view_dir, 5000);
		}
		return qtrue;
	}
	return qfalse;
}

static void wp_visible_updates(bot_state_t* bs)
{
	if (org_visible_box(bs->origin, NULL, NULL, bs->wpCurrent->origin, bs->client))
	{
		//see the waypoint hold the counter
		bs->wpSeenTime = level.time + 3000;
	}
}

//check for flags on the waypoint we're currently traveling to
//and perform the desired behavior based on the flag
static void wp_constant_routine(bot_state_t* bs)
{
	if (!bs->wpCurrent)
	{
		return;
	}

	if (bs->wpCurrent->flags & WPFLAG_DUCK)
	{
		//duck while traveling to this point
		bs->duckTime = level.time + 100;
	}

	if (bs->wpCurrent->flags & WPFLAG_FORCEPUSH)
	{
		if (use_forceon_locals(bs, bs->wpCurrent->origin, qfalse))
		{
			//found something we can Force Push
			bs->wpSeenTime = level.time + 1000;
			return;
		}
	}
	if (bs->wpCurrent->flags & WPFLAG_FORCEPULL)
	{
		if (use_forceon_locals(bs, bs->wpCurrent->origin, qtrue))
		{
			//found something we can Force Pull
			wp_visible_updates(bs);
			return;
		}
	}

#ifndef FORCEJUMP_INSTANTMETHOD
	if (bs->wpCurrent->flags & WPFLAG_JUMP)
	{
		//jump while traveling to this point
		float height_dif = bs->wpCurrent->origin[2] - bs->origin[2] + 16;

		if (bs->origin[2] + 16 >= bs->wpCurrent->origin[2])
		{
			//don't need to jump, we're already higher than this point
			height_dif = 0;
		}
		if (height_dif > 128 && bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK)
		{
			// Jet packer.. Jetpack ON!
			bs->cur_ps.eFlags = PM_JETPACK;
			bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
			bs->cur_ps.eFlags |= EF_JETPACK_FLAMING;
			bs->cur_ps.eFlags |= EF3_JETPACK_HOVER;
			bs->jumpHoldTime = ((float)bs->forceJumpChargeTime + (float)level.time) * 0.5f + 50000.0f;
		}

		if (height_dif > 40 && bs->cur_ps.fd.forcePowersKnown & 1 << FP_LEVITATION && (bs->cur_ps.fd.forceJumpCharge
			< forceJumpStrength[bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION]] - 100 || bs->cur_ps.groundEntityNum ==
			ENTITYNUM_NONE))
		{
			//alright, let's jump
			bs->forceJumpChargeTime = level.time + 1000;
			if (bs->cur_ps.groundEntityNum != ENTITYNUM_NONE && bs->jumpPrep < level.time - 300)
			{
				bs->jumpPrep = level.time + 700;
			}
			bs->beStill = level.time + 300;
			bs->jumpTime = 0;

			if (bs->wpSeenTime < level.time + 600)
			{
				bs->wpSeenTime = level.time + 600;
			}
		}
		else if (height_dif > 64 && !(bs->cur_ps.fd.forcePowersKnown & 1 << FP_LEVITATION))
		{
			//this point needs force jump to reach and we don't have it
			//Kill the current point and turn around
			bs->wpCurrent = NULL;
			if (bs->wpDirection)
			{
				bs->wpDirection = 0;
			}
			else
			{
				bs->wpDirection = 1;
			}

			return;
		}
	}
#endif

	if (bs->wpCurrent->forceJumpTo)
	{
		if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & (1 << HI_JETPACK))
		{
			bs->cur_ps.eFlags = PM_JETPACK;
			bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
			bs->cur_ps.eFlags |= EF_JETPACK_FLAMING;
			bs->cur_ps.eFlags |= EF3_JETPACK_HOVER;
			bs->jumpHoldTime = ((float)bs->forceJumpChargeTime + (float)level.time) * 0.5f + 50000.0f;

			if (bs->origin[2] + 16 < bs->wpCurrent->origin[2])
			{
				bs->jumpTime = level.time + 100;
			}
		}
		else
		{
			if (bs->cur_ps.fd.forceJumpCharge < forceJumpStrength[bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION]] - 100)
			{
				bs->forceJumpChargeTime = level.time + 200;
			}
		}
	}
}

//check if our ctf state is to guard the base
static qboolean BotCTFGuardDuty(const bot_state_t* bs)
{
	if (level.gametype != GT_CTF && level.gametype != GT_CTY)
	{
		return qfalse;
	}

	if (bs->ctfState == CTFSTATE_DEFENDER)
	{
		return qtrue;
	}

	return qfalse;
}

//when we reach the waypoint we are travelling to,
//this function will be called. We will perform any
//checks for flags on the current wp and activate
//any "touch" events based on that.
static void WPTouchRoutine(bot_state_t* bs)
{
	if (!bs->wpCurrent)
	{
		return;
	}

	bs->wpTravelTime = level.time + 10000;

	if (bs->wpCurrent->flags & WPFLAG_NOMOVEFUNC)
	{
		//don't try to use any nearby map objects for a little while
		bs->noUseTime = level.time + 4000;
	}

#ifdef FORCEJUMP_INSTANTMETHOD
	if ((bs->wpCurrent->flags & WPFLAG_JUMP) && bs->wpCurrent->forceJumpTo)
	{ //jump if we're flagged to but not if this indicates a force jump point. Force jumping is
	  //handled elsewhere.
		if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & (1 << HI_JETPACK))
		{
			bs->cur_ps.eFlags = PM_JETPACK;
			bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
			bs->cur_ps.eFlags |= EF_JETPACK_FLAMING;
			bs->cur_ps.eFlags |= EF3_JETPACK_HOVER;
			bs->jumpHoldTime = ((float)bs->forceJumpChargeTime + (float)level.time) * 0.5f + 50000.0f;
		}
		bs->jumpTime = level.time + 100;
	}
#else
	if (bs->wpCurrent->flags & WPFLAG_JUMP && !bs->wpCurrent->forceJumpTo)
	{
		//jump if we're flagged to but not if this indicates a force jump point. Force jumping is
		//handled elsewhere.
		if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK)
		{
			bs->cur_ps.eFlags = PM_JETPACK;
			bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
			bs->cur_ps.eFlags |= EF_JETPACK_FLAMING;
			bs->cur_ps.eFlags |= EF3_JETPACK_HOVER;
			bs->jumpHoldTime = 50000;
		}
		bs->jumpTime = level.time + 100;
	}
#endif

	if (bs->isCamper && bot_camp.integer && (bot_is_a_chicken_wuss(bs) || BotCTFGuardDuty(bs) || bs->isCamper == 2) && (
		bs
		->wpCurrent->flags & WPFLAG_SNIPEORCAMP || bs->wpCurrent->flags & WPFLAG_SNIPEORCAMPSTAND) &&
		bs->cur_ps.weapon != WP_SABER && bs->cur_ps.weapon != WP_MELEE && bs->cur_ps.weapon != WP_STUN_BATON &&
		bs->cur_ps.weapon != WP_TUSKEN_STAFF)
	{
		int last_num = 0;
		//if we're a camper and a chicken then camp
		if (bs->wpDirection)
		{
			last_num = bs->wpCurrent->index + 1;
		}
		else
		{
			last_num = bs->wpCurrent->index - 1;
		}

		if (gWPArray[last_num] && gWPArray[last_num]->inuse && gWPArray[last_num]->index && bs->isCamping < level.time)
		{
			bs->isCamping = level.time + rand() % 15000 + 30000;
			bs->wpCamping = bs->wpCurrent;
			bs->wpCampingTo = gWPArray[last_num];

			if (bs->wpCurrent->flags & WPFLAG_SNIPEORCAMPSTAND)
			{
				bs->campStanding = qtrue;
			}
			else
			{
				bs->campStanding = qfalse;
			}
		}
	}
	else if ((bs->cur_ps.weapon == WP_SABER || bs->cur_ps.weapon == WP_STUN_BATON || bs->cur_ps.weapon == WP_MELEE ||
		bs->cur_ps.weapon == WP_TUSKEN_STAFF) && bs->isCamping > level.time)
	{
		//don't snipe/camp with a melee weapon, that would be silly
		bs->isCamping = 0;
		bs->wpCampingTo = NULL;
		bs->wpCamping = NULL;
	}

	if (bs->wpDestination)
	{
		if (bs->wpCurrent->index == bs->wpDestination->index)
		{
			bs->wpDestination = NULL;

			if (bs->runningLikeASissy)
			{
				//this obviously means we're scared and running, so we'll want to keep our navigational priorities less delayed
				bs->destinationGrabTime = level.time + 500;
			}
			else
			{
				bs->destinationGrabTime = level.time + 3500;
			}
		}
		else
		{
			check_for_shorter_routes(bs, bs->wpCurrent->index);
		}
	}
}

//could also slowly lerp toward, but for now
//just copying straight over.
static void move_toward_ideal_angles(bot_state_t* bs)
{
	VectorCopy(bs->goalAngles, bs->ideal_viewangles);
}

#define BOT_STRAFE_AVOIDANCE
#ifdef BOT_STRAFE_AVOIDANCE
#define STRAFEAROUND_RIGHT			1
#define STRAFEAROUND_LEFT			2

//do some trace checks for strafing to get an idea of where we
//are and if we should move to avoid obstacles.
static int bot_trace_strafe(const bot_state_t* bs, vec3_t traceto)
{
	const vec3_t playerMins = { -15, -15, -8 };
	const vec3_t playerMaxs = { 15, 15, DEFAULT_MAXS_2 };
	vec3_t from = { 0 }, to = { 0 };
	vec3_t dir_ang = { 0 }, dir_dif = { 0 };
	vec3_t forward = { 0 }, right = { 0 };
	trace_t tr = { 0 };

	if (bs->cur_ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//don't do this in the air, it can be.. dangerous.
		return 0;
	}

	VectorSubtract(traceto, bs->origin, dir_ang);
	VectorNormalize(dir_ang);
	vectoangles(dir_ang, dir_ang);

	if (angle_difference(bs->viewangles[YAW], dir_ang[YAW]) > 60 ||
		angle_difference(bs->viewangles[YAW], dir_ang[YAW]) < -60)
	{
		//If we aren't facing the direction we're going here, then we've got enough excuse to be too stupid to strafe around anyway
		return 0;
	}

	VectorCopy(bs->origin, from);
	VectorCopy(traceto, to);

	VectorSubtract(to, from, dir_dif);
	VectorNormalize(dir_dif);
	vectoangles(dir_dif, dir_dif);

	AngleVectors(dir_dif, forward, 0, 0);

	to[0] = from[0] + forward[0] * 32;
	to[1] = from[1] + forward[1] * 32;
	to[2] = from[2] + forward[2] * 32;

	trap->Trace(&tr, from, playerMins, playerMaxs, to, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		return 0;
	}

	AngleVectors(dir_ang, 0, right, 0);

	from[0] += right[0] * 32;
	from[1] += right[1] * 32;
	from[2] += right[2] * 16;

	to[0] += right[0] * 32;
	to[1] += right[1] * 32;
	to[2] += right[2] * 32;

	trap->Trace(&tr, from, playerMins, playerMaxs, to, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		return STRAFEAROUND_RIGHT;
	}

	from[0] -= right[0] * 64;
	from[1] -= right[1] * 64;
	from[2] -= right[2] * 64;

	to[0] -= right[0] * 64;
	to[1] -= right[1] * 64;
	to[2] -= right[2] * 64;

	trap->Trace(&tr, from, playerMins, playerMaxs, to, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		return STRAFEAROUND_LEFT;
	}

	return 0;
}
#endif

//Similar to the trace check, but we want to trace to see
//if there's anything we can jump over.
static int bot_trace_jump(bot_state_t* bs, vec3_t traceto)
{
	vec3_t mins = { 0 }, maxs = { 0 }, a = { 0 }, fwd = { 0 }, traceto_mod = { 0 }, tracefrom_mod = { 0 };
	trace_t tr = { 0 };

	VectorSubtract(traceto, bs->origin, a);
	vectoangles(a, a);

	AngleVectors(a, fwd, NULL, NULL);

	traceto_mod[0] = bs->origin[0] + fwd[0] * 4;
	traceto_mod[1] = bs->origin[1] + fwd[1] * 4;
	traceto_mod[2] = bs->origin[2] + fwd[2] * 4;

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -18;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 32;

	trap->Trace(&tr, bs->origin, mins, maxs, traceto_mod, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		return 0;
	}

	const int or_tr = tr.entityNum;

	VectorCopy(bs->origin, tracefrom_mod);

	tracefrom_mod[2] += 41;
	traceto_mod[2] += 41;

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = 0;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 8;

	trap->Trace(&tr, tracefrom_mod, mins, maxs, traceto_mod, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		if (or_tr >= 0 && or_tr < MAX_CLIENTS && botstates[or_tr] && botstates[or_tr]->jumpTime > level.time)
		{
			return 0; //so bots don't try to jump over each other at the same time
		}
		if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK)
		{
			bs->cur_ps.eFlags = PM_JETPACK;
			bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
			bs->cur_ps.eFlags |= EF_JETPACK_FLAMING;
			bs->cur_ps.eFlags |= EF3_JETPACK_HOVER;
			bs->jumpHoldTime = ((float)bs->forceJumpChargeTime + (float)level.time) * 0.5f + 50000.0f;
		}

		if (bs->currentEnemy && bs->currentEnemy->s.number == or_tr && (bot_get_weapon_range(bs) == BWEAPONRANGE_SABER
			||
			bot_get_weapon_range(bs) == BWEAPONRANGE_MELEE))
		{
			if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK)
			{
				bs->cur_ps.eFlags = PM_JETPACK;
				bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
				bs->cur_ps.eFlags |= EF_JETPACK_FLAMING;
				bs->cur_ps.eFlags |= EF3_JETPACK_HOVER;
				bs->jumpHoldTime = ((float)bs->forceJumpChargeTime + (float)level.time) * 0.5f + 50000.0f;
			}
			else
			{
				return 0;
			}
		}

		return 1;
	}

	return 0;
}

//And yet another check to duck under any obstacles.
static int bot_trace_duck(const bot_state_t* bs, vec3_t traceto)
{
	vec3_t mins = { 0 }, maxs = { 0 }, a = { 0 }, fwd = { 0 }, traceto_mod = { 0 }, tracefrom_mod = { 0 };
	trace_t tr = { 0 };

	VectorSubtract(traceto, bs->origin, a);
	vectoangles(a, a);

	AngleVectors(a, fwd, NULL, NULL);

	traceto_mod[0] = bs->origin[0] + fwd[0] * 4;
	traceto_mod[1] = bs->origin[1] + fwd[1] * 4;
	traceto_mod[2] = bs->origin[2] + fwd[2] * 4;

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -23;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 8;

	trap->Trace(&tr, bs->origin, mins, maxs, traceto_mod, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.fraction != 1)
	{
		return 0;
	}

	VectorCopy(bs->origin, tracefrom_mod);

	tracefrom_mod[2] += 31; //33;
	traceto_mod[2] += 31; //33;

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = 0;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 32;

	trap->Trace(&tr, tracefrom_mod, mins, maxs, traceto_mod, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.fraction != 1)
	{
		return 1;
	}

	return 0;
}

//check of the potential enemy is a valid one
static qboolean bot_vehicle_with_enemy(const bot_state_t* bs, const gentity_t* veh);

extern qboolean G_IsForceProjection(const gentity_t* ent); // w_force.c

// a Force Projection copy (an NPC, w_force.c) is fought like a player, unless it is this bot's own or (team games) its
// team mate's
static qboolean bot_projection_enemy(const bot_state_t* bs, const gentity_t* en)
{
	const gentity_t* bot = &g_entities[bs->client];

	if (!G_IsForceProjection(en) || en->health < 1 || !en->takedamage || en->client->ps.eFlags & EF_DEAD)
	{
		return qfalse;
	}
	if (!en->parent || en->parent == bot)
	{
		return qfalse;
	}
	if (level.gametype >= GT_TEAM && en->parent->client && OnSameTeam(bot, en->parent))
	{
		return qfalse;
	}
	return qtrue;
}

// A friendly NPC (on the bot's side, e.g. a Missions ally, or a neutral civilian / droid) is no target for a bot,
// unless that NPC is fighting him (2026-11-22: bots attacked every NPC, allies included).
static qboolean bot_npc_is_friendly(const bot_state_t* bs, const gentity_t* npc)
{
	const gentity_t* self = NULL;

	if (!bs || !npc || npc->s.eType != ET_NPC || !npc->client)
	{
		return qfalse;
	}
	self = &g_entities[bs->client];

	if (!self->client || npc->enemy == self)
	{
		return qfalse;
	}
	if (npc->client->playerTeam == NPCTEAM_NEUTRAL)
	{
		return qtrue;
	}
	if (npc->client->playerTeam == self->client->playerTeam)
	{
		return qtrue;
	}
	return qfalse;
}

static int pass_standard_enemy_checks(const bot_state_t* bs, const gentity_t* en)
{
	if (!bs || !en)
	{
		//shouldn't happen
		return 0;
	}
	if (bot_is_droid(bs))
	{
		return 0; // SJE: droids have no enemies
	}

	// SJE: a vehicle with an enemy pilot (droideka...) is a target of its own (bot_vehicle_with_enemy). It is an NPC
	// client with no pers.connected or session, so the player rules below dropped it again every frame and bots
	// stopped attacking a player once he boarded.
	if (en->s.eType == ET_NPC && en->s.NPC_class == CLASS_VEHICLE)
	{
		return bot_vehicle_with_enemy(bs, en) ? 1 : 0;
	}

	if (!en->client)
	{
		//not a client, don't care about him
		return 0;
	}

	if (G_IsForceProjection(en))
	{
		return bot_projection_enemy(bs, en) ? 1 : 0; // an NPC: the player rules below (connected, session) don't apply
	}

	if (en->client->ps.fd.forcePowersActive & 1 << FP_PROJECTION)
	{
		return 0; // Force Projection: nobody sees the caster while it lasts (w_force.c)
	}

	if (en->s.eType == ET_NPC)
	{
		// NPCs have no session / pers.connected, so the player rules below threw every NPC out again (a bot hurt by
		// an NPC never fought back, and standard bots dropped NPC enemies at the next scan). NPC rules instead:
		if (en->health < 1 || !en->takedamage || en->s.eFlags & EF_DEAD || en->client->ps.eFlags & EF_DEAD)
		{
			return 0;
		}
		if (bot_npc_is_friendly(bs, en))
		{
			return 0;
		}
		if (bs->cur_ps.duelInProgress)
		{
			return 0;
		}
		return 1;
	}

	if (en->health < 1)
	{
		//he's already dead
		return 0;
	}

	if (!en->takedamage)
	{
		//a client that can't take damage?
		return 0;
	}

	if (IsSurrendering(en))
	{
		// Ignore players surrendering
		return 0;
	}

	if (IsRespecting(en))
	{
		// Ignore players surrendering
		return 0;
	}

	if (IsCowering(en))
	{
		// Ignore players surrendering
		return 0;
	}

	if (bs->doingFallback &&
		gLevelFlags & LEVELFLAG_IGNOREINFALLBACK)
	{
		return 0;
	}

	if (en->client->ps.pm_type == PM_INTERMISSION ||
		en->client->ps.pm_type == PM_SPECTATOR ||
		en->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		//don't attack spectators
		return 0;
	}

	if (!en->client->pers.connected)
	{
		//a "zombie" client?
		return 0;
	}

	if (!en->s.solid)
	{
		//shouldn't happen
		return 0;
	}

	if (bs->client == en->s.number)
	{
		//don't attack yourself
		return 0;
	}

	if (OnSameTeam(&g_entities[bs->client], en))
	{
		//don't attack teammates
		return 0;
	}

	if (bot_mind_tricked(bs->client, en->s.number))
	{
		if (bs->currentEnemy && bs->currentEnemy->s.number == en->s.number)
		{
			//if mindtricked by this enemy, then be less "aware" of them, even though
			//we know they're there.
			vec3_t vs = { 0 };

			VectorSubtract(bs->origin, en->client->ps.origin, vs);
			const float v_len = VectorLength(vs);

			if (v_len > 64)
			{
				return 0;
			}
		}
	}

	if (en->s.number < MAX_CLIENTS && G_Pazaak_IsPlaying(en->s.number))
	{
		//he sits at a Pazaak board (and can't be hurt): leave him alone
		return 0;
	}

	if (en->client->ps.duelInProgress && en->client->ps.duelIndex != bs->client)
	{
		//don't attack duelists unless you're dueling them
		return 0;
	}

	if (bs->cur_ps.duelInProgress && en->s.number != bs->cur_ps.duelIndex)
	{
		//ditto, the other way around
		return 0;
	}

	if (level.gametype == GT_JEDIMASTER && !en->client->ps.isJediMaster && !bs->cur_ps.isJediMaster &&
		G_ThereIsAMaster())
	{
		//rules for attacking non-JM in JM mode
		vec3_t vs = { 0 };

		if (!g_friendlyFire.integer)
		{
			//can't harm non-JM in JM mode if FF is off
			return 0;
		}

		VectorSubtract(bs->origin, en->client->ps.origin, vs);
		const float v_len = VectorLength(vs);

		if (v_len > 350)
		{
			return 0;
		}
	}

	return 1;
}

//Notifies the bot that he has taken damage from "attacker".
void bot_damage_notification(const gclient_t* bot, gentity_t* attacker)
{
	int i = 0;

	if (!bot || !attacker || !attacker->client)
	{
		return;
	}

	if (bot->ps.clientNum >= MAX_CLIENTS)
	{
		//an NPC.. do nothing for them.
		return;
	}

	if (attacker->s.number >= MAX_CLIENTS)
	{
		//an NPC hurt us: fight back if we have no enemy in sight (bots used to ignore NPC attackers)
		bot_state_t* bs_n = botstates[bot->ps.clientNum];

		if (bs_n && attacker->s.eType == ET_NPC
			&& (!bs_n->currentEnemy || !bs_n->frame_Enemy_Vis)
			&& pass_standard_enemy_checks(bs_n, attacker))
		{
			bs_n->lastHurt = attacker;
			bs_n->currentEnemy = attacker;
			bs_n->enemySeenTime = level.time + ENEMY_FORGET_MS;
		}
		return;
	}

	if (botstates[bot->ps.clientNum] && bot_is_droid(botstates[bot->ps.clientNum]))
	{
		return; // SJE: a droid does not hit back
	}

	bot_state_t* bs_a = botstates[attacker->s.number];

	if (bs_a)
	{
		//if the client attacking us is a bot as well
		bs_a->lastAttacked = &g_entities[bot->ps.clientNum];
		i = 0;

		while (i < MAX_CLIENTS)
		{
			if (botstates[i] &&
				i != bs_a->client &&
				botstates[i]->lastAttacked == &g_entities[bot->ps.clientNum])
			{
				botstates[i]->lastAttacked = NULL;
			}

			i++;
		}
	}
	else //got attacked by a real client, so no one gets rights to lastAttacked
	{
		i = 0;

		while (i < MAX_CLIENTS)
		{
			if (botstates[i] &&
				botstates[i]->lastAttacked == &g_entities[bot->ps.clientNum])
			{
				botstates[i]->lastAttacked = NULL;
			}

			i++;
		}
	}

	bot_state_t* bs = botstates[bot->ps.clientNum];

	if (!bs)
	{
		return;
	}

	bs->lastHurt = attacker;

	if (bs->currentEnemy)
	{
		//we don't care about the guy attacking us if we have an enemy already
		return;
	}

	if (!pass_standard_enemy_checks(bs, attacker))
	{
		//the person that hurt us is not a valid enemy
		return;
	}

	if (pass_loved_one_check(bs, attacker))
	{
		//the person that hurt us is the one we love!
		bs->currentEnemy = attacker;
		bs->enemySeenTime = level.time + ENEMY_FORGET_MS;
	}
}

//how long a bot remembers a heard event (shot, saber swing, jump...): 0.8 s at skill 1 up to 1.6 s at skill 5
static int bot_hear_memory_ms(const bot_state_t* bs)
{
	float skill = bs->settings.skill;

	if (skill < 1)
	{
		skill = 1;
	}
	if (skill > 5)
	{
		skill = 5;
	}
	return 600 + (int)(skill * 200);
}

//perform cheap "hearing" checks based on the event catching
//system
static int bot_can_hear(const bot_state_t* bs, const gentity_t* en, const float endist)
{
	float minlen = 0.0f;

	if (!en || !en->client)
	{
		return 0;
	}

	if (en && en->client && en->client->ps.otherSoundTime > level.time)
	{
		//they made a noise in recent time
		minlen = en->client->ps.otherSoundLen;
		goto checkStep;
	}

	if (en && en->client && en->client->ps.footstepTime > level.time)
	{
		//they made a footstep
		minlen = 256;
		goto checkStep;
	}

	if (en->s.number >= MAX_CLIENTS)
	{
		//the event tracker only holds clients (it read past its end for NPCs)
		return 0;
	}

	if (level.time - gBotEventTracker[en->s.number].eventTime > bot_hear_memory_ms(bs))
	{
		//no recent events to check (an event used to count for one frame only: level.time + 0.5 in an int)
		return 0;
	}

	switch (gBotEventTracker[en->s.number].events[gBotEventTracker[en->s.number].eventSequence - 1 & MAX_PS_EVENTS - 1])
	{
		//did the last event contain a sound?
	case EV_GLOBAL_SOUND:
		minlen = 256;
		break;
	case EV_FIRE_WEAPON:
	case EV_ALTFIRE:
	case EV_SABER_ATTACK:
		minlen = 512;
		break;
	case EV_STEP_4:
	case EV_STEP_8:
	case EV_STEP_12:
	case EV_STEP_16:
	case EV_FOOTSTEP:
	case EV_FOOTSTEP_METAL:
	case EV_FOOTWADE:
		minlen = 256;
		break;
	case EV_JUMP:
	case EV_ROLL:
		minlen = 256;
		break;
	default:
		minlen = 999999;
		break;
	}
checkStep:
	if (bot_mind_tricked(bs->client, en->s.number))
	{
		//if mindtricked by this person, cut down on the minlen so they can't "hear" as well
		minlen /= 4;
	}

	if (endist <= minlen)
	{
		//we heard it
		return 1;
	}

	return 0;
}

//check for new events
static void update_event_tracker(void)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		if (gBotEventTracker[i].eventSequence != level.clients[i].ps.eventSequence)
		{
			//updated event
			gBotEventTracker[i].eventSequence = level.clients[i].ps.eventSequence;
			gBotEventTracker[i].events[0] = level.clients[i].ps.events[0];
			gBotEventTracker[i].events[1] = level.clients[i].ps.events[1];
			gBotEventTracker[i].eventTime = level.time; // when it happened (bot_can_hear keeps it bot_hear_memory_ms)
		}

		i++;
	}
}

//check if said angles are within our fov
int in_field_of_vision(vec3_t viewangles, const float fov, vec3_t angles)
{
	for (int i = 0; i < 2; i++)
	{
		const float angle = AngleMod(viewangles[i]);
		angles[i] = AngleMod(angles[i]);
		float diff = angles[i] - angle;
		if (angles[i] > angle)
		{
			if (diff > 180.0)
			{
				diff -= 360.0;
			}
		}
		else
		{
			if (diff < -180.0)
			{
				diff += 360.0;
			}
		}
		if (diff > 0)
		{
			if (diff > fov * 0.5)
			{
				return 0;
			}
		}
		else
		{
			if (diff < -fov * 0.5)
			{
				return 0;
			}
		}
	}
	return 1;
}

//We cannot hurt the ones we love. Unless of course this
//function says we can.
int pass_loved_one_check(const bot_state_t* bs, const gentity_t* ent)
{
	if (!bs->lovednum)
	{
		return 1;
	}

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		//There is no love in 1-on-1
		return 1;
	}

	int i = 0;

	// ent can be an NPC (attacker, projectile owner, enemy scan); botstates only has MAX_CLIENTS entries.
	if (ent->s.number < 0 || ent->s.number >= MAX_CLIENTS || !botstates[ent->s.number])
	{
		//not a bot
		return 1;
	}

	if (!bot_attachments.integer)
	{
		return 1;
	}

	const bot_state_t* loved = botstates[ent->s.number];

	while (i < bs->lovednum)
	{
		if (strcmp(level.clients[loved->client].pers.netname, bs->loved[i].name) == 0)
		{
			if (!is_teamplay() && bs->loved[i].level < 2)
			{
				//if FFA and level of love is not greater than 1, just don't care
				return 1;
			}
			if (is_teamplay() && !OnSameTeam(&g_entities[bs->client], &g_entities[loved->client]) && bs->loved[i].level
				< 2)
			{
				//is teamplay, but not on same team and level < 2
				return 1;
			}
			return 0;
		}

		i++;
	}

	return 1;
}

// A vehicle with an enemy aboard. The rider himself is no target while riding (g_vehicles.c hides him: SVF_NOCLIENT,
// EF_NODRAW, no contents, and a trace to him hits the vehicle) and vehicles were skipped in the scan, so bots ignored a
// player in a vehicle (droideka etc.), even in FFA. The team / loved-one checks are done on the pilot.
static qboolean bot_vehicle_with_enemy(const bot_state_t* bs, const gentity_t* veh)
{
	if (!veh->inuse || veh->s.eType != ET_NPC || veh->s.NPC_class != CLASS_VEHICLE || !veh->m_pVehicle
		|| veh->health < 1 || veh->s.eFlags & EF_DEAD)
	{
		return qfalse;
	}
	const gentity_t* pilot = (const gentity_t*)veh->m_pVehicle->m_pPilot;
	if (!pilot || !pilot->inuse || !pilot->client || pilot->s.number == bs->client
		|| pilot->client->sess.sessionTeam == TEAM_SPECTATOR || pilot->health < 1
		|| OnSameTeam(&g_entities[bs->client], pilot))
	{
		return qfalse;
	}
	return pass_loved_one_check(bs, pilot) ? qtrue : qfalse;
}

// Force Sight level 3 lets a bot sense enemies through walls; everyone else needs a clear line of sight (DH 2026-10-24)
#define BOT_FORCE_SIGHT_RANGE	2048.0f

static qboolean bot_sees_through_walls(const bot_state_t* bs)
{
	const playerState_t* ps = &level.clients[bs->client].ps;

	return (ps->fd.forcePowersKnown & (1 << FP_SEE)) && ps->fd.forcePowerLevel[FP_SEE] >= FORCE_LEVEL_3 ? qtrue : qfalse;
}

static qboolean bot_enemy_in_sight(bot_state_t* bs, vec3_t org)
{
	if (org_visible(bs->eye, org, -1))
	{
		return qtrue;
	}
	return bot_sees_through_walls(bs) && Distance(bs->eye, org) < BOT_FORCE_SIGHT_RANGE ? qtrue : qfalse;
}

//update the currentEnemy visual data for the current enemy.
static void enemy_visual_update(bot_state_t* bs)
{
	vec3_t a = { 0 };
	vec3_t enemy_origin = { 0 };
	vec3_t enemy_angles = { 0 };
	trace_t tr = { 0 };

	if (!bs->currentEnemy)
	{
		//bad!  This should never happen
		return;
	}

	FindOrigin(bs->currentEnemy, enemy_origin);
	find_angles(bs->currentEnemy, enemy_angles);

	VectorSubtract(enemy_origin, bs->eye, a);
	const float dist = VectorLength(a);
	vectoangles(a, a);
	a[PITCH] = a[ROLL] = 0;

	trap->Trace(&tr, bs->eye, NULL, NULL, enemy_origin, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	// hearing him only counts when nothing is in the way: no seeing through walls (DH 2026-10-24)
	if (tr.entityNum == bs->currentEnemy->s.number && (in_field_of_vision(bs->viewangles, 90, a) && !bot_mind_tricked(
		bs->client, bs->currentEnemy->s.number)
		|| bot_can_hear(bs, bs->currentEnemy, dist)))
	{
		//spotted him
		bs->frame_Enemy_Len = TargetDistance(bs, bs->currentEnemy, enemy_origin);
		bs->frame_Enemy_Vis = 1;
		VectorCopy(enemy_origin, bs->lastEnemySpotted);
		VectorCopy(bs->currentEnemy->s.angles, bs->lastEnemyAngles);
		bs->enemySeenTime = level.time + 2000;
	}
	else if (bot_sees_through_walls(bs) && dist < BOT_FORCE_SIGHT_RANGE)
	{
		// Force Sight 3: knows where he is behind the wall, but he is not in sight to shoot at
		bs->frame_Enemy_Len = TargetDistance(bs, bs->currentEnemy, enemy_origin);
		bs->frame_Enemy_Vis = 0;
		VectorCopy(enemy_origin, bs->lastEnemySpotted);
		VectorCopy(bs->currentEnemy->s.angles, bs->lastEnemyAngles);
		bs->enemySeenTime = level.time + 2000;
	}
	else
	{
		//can't see him
		bs->frame_Enemy_Vis = 0;
	}
}

//standard check to find a new enemy.
// CTF (2026-11-26, CTF bot plan; ideas from OJP's TABBot and the Quake 3 team AI, written into our bot code):
// a player on red or blue who counts for the team (not an empty client slot or a spectator)
static qboolean bot_ctf_team_member(const gentity_t* ent)
{
	return (qboolean)(ent && ent->inuse && ent->client && ent->client->pers.connected == CON_CONNECTED
		&& (ent->client->sess.sessionTeam == TEAM_RED || ent->client->sess.sessionTeam == TEAM_BLUE));
}

// an enemy who is carrying our flag
static qboolean bot_ctf_has_our_flag(const bot_state_t* bs, const gentity_t* ent)
{
	int my_flag = PW_BLUEFLAG;

	if ((level.gametype != GT_CTF && level.gametype != GT_CTY) || !ent || !ent->client)
	{
		return qfalse;
	}
	if (level.clients[bs->client].sess.sessionTeam == TEAM_RED)
	{
		my_flag = PW_REDFLAG;
	}
	return (qboolean)(ent->client->ps.powerups[my_flag] && !OnSameTeam(&g_entities[bs->client], ent));
}

// bot_sjeai 128 (2026-11-26, after the Open Battlefront Project's BotTargetDiversity): how much further than he
// is an enemy counts when a bot picks whom to fight - 200 for every other bot already on him (up to 3), 1000 if he
// just spawned (spawn protection). Not for the Jedi Master, a flag carrier or the one who just hurt us.
static float bot_target_spread(const bot_state_t* bs, const gentity_t* ent)
{
	float add = 0.0f;
	int others = 0;

	if (!(bot_sjeai.integer & BOT_SJEAI_TARGETS) || !ent || !ent->client || ent->s.number >= MAX_CLIENTS)
	{
		return 0.0f;
	}
	if (ent->client->ps.isJediMaster || ent->client->ps.powerups[PW_REDFLAG] || ent->client->ps.powerups[PW_BLUEFLAG]
		|| bs->lastHurt == ent)
	{
		return 0.0f;
	}
	for (int i = 0; i < MAX_CLIENTS && others < 3; i++)
	{
		if (i != bs->client && i != ent->s.number && botstates[i] && botstates[i]->inuse
			&& botstates[i]->currentEnemy == ent)
		{
			others++;
		}
	}
	add += (float)others * 200.0f;
	if (ent->client->ps.eFlags & EF_INVULNERABLE)
	{
		add += 1000.0f;
	}
	return add;
}

static int scan_for_enemies(bot_state_t* bs)
{
	if (bot_is_droid(bs))
	{
		bs->currentEnemy = NULL;
		return -1;
	}
	float has_enemy_dist = 0;
	qboolean no_attack_non_jm = qfalse;
	float closest = 999999;
	int i = 0;
	int bestindex = -1;

	if (bs->currentEnemy)
	{
		if (!pass_standard_enemy_checks(bs, bs->currentEnemy))
		{
			//target became invalid, move to next target
			bs->currentEnemy = NULL;
		}
		else
		{
			//only switch to a new enemy if he's significantly closer
			has_enemy_dist = bs->frame_Enemy_Len;
			if (bot_ctf_has_our_flag(bs, bs->currentEnemy))
			{
				has_enemy_dist = 1; // CTF: stay on the man with our flag
			}
		}
	}

	if (bs->currentEnemy && bs->currentEnemy->client &&
		bs->currentEnemy->client->ps.isJediMaster)
	{
		//The Jedi Master must die.
		enemy_visual_update(bs);

		//override the last seen locations because we can always see them
		FindOrigin(bs->currentEnemy, bs->lastEnemySpotted);
		find_angles(bs->currentEnemy, bs->lastEnemyAngles);
		return -1;
	}

	if (level.gametype == GT_JEDIMASTER)
	{
		if (G_ThereIsAMaster() && !bs->cur_ps.isJediMaster)
		{
			if (!g_friendlyFire.integer)
			{
				no_attack_non_jm = qtrue;
			}
			else
			{
				closest = 128; //only get mad at people if they get close enough to you to anger you, or hurt you
			}
		}
	}

	while (i < MAX_CLIENTS)
	{
		if (i != bs->client && g_entities[i].client && !OnSameTeam(&g_entities[bs->client], &g_entities[i]) &&
			pass_standard_enemy_checks(bs, &g_entities[i]) && bot_pvs_check(g_entities[i].client->ps.origin, bs->eye) &&
			pass_loved_one_check(bs, &g_entities[i]))
		{
			vec3_t a = { 0 };
			VectorSubtract(g_entities[i].client->ps.origin, bs->eye, a);
			float distcheck = VectorLength(a);
			vectoangles(a, a);

			if (g_entities[i].client->ps.isJediMaster)
			{
				//make us think the Jedi Master is close so we'll attack him above all
				distcheck = 1;
			}
			else if (bot_ctf_has_our_flag(bs, &g_entities[i]))
			{
				//CTF: the man with our flag comes before everyone else
				distcheck = 1;
			}

			if (g_entities[i].client->ps.weapon != WP_SABER && g_entities[bs->client].health < 30)
			{
				//Sniper!
				request_siege_assistance(bs, REQUEST_MEDIC);
			}
			else if (g_entities[i].client->ps.weapon == WP_DISRUPTOR &&
				g_entities[i].client->sess.sessionTeam != g_entities[bs->client].client->sess.sessionTeam)
			{
				//Sniper!
				request_siege_assistance(bs, SPOTTED_SNIPER);
			}
			else if ((g_entities[i].client->ps.weapon == WP_REPEATER ||
				g_entities[i].client->ps.weapon == WP_Z6_ROTARY_CANNON ||
				g_entities[i].client->ps.weapon == WP_BOWCASTER ||
				g_entities[i].client->ps.weapon == WP_FLECHETTE ||
				g_entities[i].client->ps.weapon == WP_THERMAL) &&
				(g_entities[bs->client].client->ps.weapon == WP_REPEATER ||
					g_entities[bs->client].client->ps.weapon == WP_Z6_ROTARY_CANNON ||
					g_entities[bs->client].client->ps.weapon == WP_BOWCASTER ||
					g_entities[bs->client].client->ps.weapon == WP_FLECHETTE))
			{
				//Troops, incoming
				request_siege_assistance(bs, SPOTTED_TROOPS);
			}
			else if (g_entities[i].client->ps.weapon == WP_ROCKET_LAUNCHER ||
				g_entities[i].client->ps.weapon == WP_CONCUSSION)
			{
				//Crap, he has a bigger gun than us.
				request_siege_assistance(bs, REQUEST_ASSISTANCE);
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_BLASTER ||
				g_entities[bs->client].client->ps.weapon == WP_BRYAR_PISTOL ||
				g_entities[bs->client].client->ps.weapon == WP_STUN_BATON ||
				g_entities[bs->client].client->ps.weapon == WP_DEMP2)
			{
				//Cover me, I have a shitty weapon.
				request_siege_assistance(bs, TACTICAL_COVERME);

				if (botstates[i] && g_entities[i].client->sess.sessionTeam == g_entities[bs->client].client->sess.
					sessionTeam)

					request_siege_assistance(bs, Q_irand(REPLY_YES, REPLY_COMING));
			}
			else if (g_entities[i].client->ps.weapon == WP_BLASTER ||
				g_entities[i].client->ps.weapon == WP_BRYAR_PISTOL ||
				g_entities[i].client->ps.weapon == WP_STUN_BATON ||
				g_entities[i].client->ps.weapon == WP_DEMP2)
			{
				//You have a shitty weapon. Follow me.
				request_siege_assistance(bs, TACTICAL_FOLLOW);

				if (botstates[i] && g_entities[i].client->sess.sessionTeam == g_entities[bs->client].client->sess.
					sessionTeam)

					request_siege_assistance(bs, Q_irand(REPLY_YES, REPLY_COMING));
			}
			else if (g_entities[i].client->ps.weapon == WP_DISRUPTOR)
			{
				//You have a sniper. Stay where you're at.
				request_siege_assistance(bs, TACTICAL_HOLDPOSITION);
				if (botstates[i] && g_entities[i].client->sess.sessionTeam == g_entities[bs->client].client->sess.
					sessionTeam)

					request_siege_assistance(bs, Q_irand(REPLY_YES, REPLY_COMING));
			}
			else if (level.gametype != GT_FFA && g_entities[i].client->ps.weapon == g_entities[bs->client].client->ps.
				weapon)
			{
				//We have the same weapon. Split up.
				request_siege_assistance(bs, TACTICAL_SPLIT);

				if (botstates[i] && g_entities[i].client->sess.sessionTeam == g_entities[bs->client].client->sess.
					sessionTeam)

					request_siege_assistance(bs, REPLY_YES);
			}

			const float pick = distcheck + bot_target_spread(bs, &g_entities[i]); // bot_sjeai 128: share out the enemies
			if (pick < closest && (in_field_of_vision(bs->viewangles, 90, a) && !bot_mind_tricked(bs->client, i) ||
				bot_can_hear(bs, &g_entities[i], distcheck)) && bot_enemy_in_sight(bs, g_entities[i].client->ps.origin))
			{
				if (bot_mind_tricked(bs->client, i))
				{
					if (distcheck < 256 || level.time - g_entities[i].client->dangerTime < 100)
					{
						if (!has_enemy_dist || pick < has_enemy_dist - 128)
						{
							//if we have an enemy, only switch to closer if he is 128+ closer to avoid flipping out
							if (!no_attack_non_jm || g_entities[i].client->ps.isJediMaster)
							{
								closest = pick;
								bestindex = i;
							}
						}
					}
				}
				else
				{
					if (!has_enemy_dist || pick < has_enemy_dist - 128)
					{
						//if we have an enemy, only switch to closer if he is 128+ closer to avoid flipping out
						if (!no_attack_non_jm || g_entities[i].client->ps.isJediMaster)
						{
							closest = pick;
							bestindex = i;
						}
					}
				}
			}
		}
		i++;
	}

	// the Force Projection copies (NPCs, above MAX_CLIENTS): a target like a player in sight
	for (int p = MAX_CLIENTS; p < level.num_entities; p++)
	{
		const gentity_t* copy = &g_entities[p];
		vec3_t a = { 0 };

		if (!copy->inuse || !copy->client || !bot_projection_enemy(bs, copy)
			|| !bot_pvs_check(copy->client->ps.origin, bs->eye))
		{
			continue;
		}
		VectorSubtract(copy->client->ps.origin, bs->eye, a);
		const float distcheck = VectorLength(a);
		vectoangles(a, a);

		if (distcheck < closest && (!has_enemy_dist || distcheck < has_enemy_dist - 128) && !no_attack_non_jm
			&& (in_field_of_vision(bs->viewangles, 90, a) || bot_can_hear(bs, copy, distcheck))
			&& bot_enemy_in_sight(bs, copy->client->ps.origin))
		{
			closest = distcheck;
			bestindex = p;
		}
	}

	return bestindex;
}

//the main scan regular scan for enemies for the TAB Bot
static void advanced_scanfor_enemies(bot_state_t* bs)
{
	if (bot_is_droid(bs))
	{
		bs->currentEnemy = NULL;
		return;
	}
	vec3_t a = { 0 }, enemy_origin = { 0 };
	int close_enemy_num = -1;
	float closestdist = 99999;
	int i = 0;
	float distcheck = 0.0f;
	float has_enemy_dist = 0;
	int current_enemy_num = -1;

	if (bs->currentEnemy)
	{
		if (bs->currentEnemy->health < 1
			|| bs->currentEnemy->client && bs->currentEnemy->client->sess.sessionTeam == TEAM_SPECTATOR
			|| bs->currentEnemy->s.eFlags & EF_DEAD
			|| bs->currentEnemy->client && bs->currentEnemy->client->ps.eFlags & EF_DEAD
			|| OnSameTeam(bs->currentEnemy, &g_entities[bs->cur_ps.clientNum])
			|| bot_npc_is_friendly(bs, bs->currentEnemy))
		{
			//target died or because invalid, move to next target
			bs->currentEnemy = NULL;
		}
		else
		{
			return;
		}
	}

	bs->enemyScanTime = level.time + 5000;

	if (bs->currentEnemy)
	{
		//we're already locked onto an enemy
		if (bs->frame_Enemy_Vis || bs->enemySeenTime > level.time - 2000)
		{
			return;
		}

		has_enemy_dist = bs->frame_Enemy_Len;
		current_enemy_num = bs->currentEnemy->s.number;
	}

	for (i = 0; i < level.num_entities; i++)
	{
		if (i != bs->client
			&& (g_entities[i].client && !OnSameTeam(&g_entities[bs->client], &g_entities[i]) &&
				pass_standard_enemy_checks(bs, &g_entities[i]) && pass_loved_one_check(bs, &g_entities[i])
				|| bot_vehicle_with_enemy(bs, &g_entities[i])
				|| g_entities[i].s.eType == ET_NPC && g_entities[i].s.NPC_class != CLASS_VEHICLE && g_entities[i].
				health > 0 && !(g_entities[i].s.eFlags & EF_DEAD)
				&& (!G_IsForceProjection(&g_entities[i]) || bot_projection_enemy(bs, &g_entities[i]))
				&& (G_IsForceProjection(&g_entities[i]) || !bot_npc_is_friendly(bs, &g_entities[i]))
				|| g_entities[i].s.weapon == WP_EMPLACED_GUN
				&& g_entities[i].teamnodmg != g_entities[bs->client].client->sess.sessionTeam
				&& g_entities[i].s.pos.trType == TR_STATIONARY))
		{
			FindOrigin(&g_entities[i], enemy_origin);

			VectorSubtract(enemy_origin, bs->eye, a);
			distcheck = VectorLength(a);
			vectoangles(a, a);
			a[PITCH] = a[ROLL] = 0;

			if (distcheck < closestdist && (in_field_of_vision(bs->viewangles, 90, a)
				&& !bot_mind_tricked(bs->client, i)
				|| bot_can_hear(bs, &g_entities[i], distcheck))
				&& bot_enemy_in_sight(bs, enemy_origin))
			{
				if (!has_enemy_dist || distcheck < has_enemy_dist - 128 || current_enemy_num == i)
				{
					//if we have an enemy, only switch to closer if he is 128+ closer to avoid flipping out
					closestdist = distcheck;
					close_enemy_num = i;
				}
			}
		}
	}

	// bot_focusFire: prefer the enemy our squad leader (a bot) fights, if we see him and he is at most 1.5x as far
	if (bot_focusFire.integer && close_enemy_num != -1 && bs->squadLeader && bs->squadLeader->s.number < MAX_CLIENTS
		&& bs->squadLeader->s.number != bs->client && botstates[bs->squadLeader->s.number]
		&& botstates[bs->squadLeader->s.number]->currentEnemy)
	{
		gentity_t* focus = botstates[bs->squadLeader->s.number]->currentEnemy;

		if (focus->s.number != close_enemy_num && focus->s.number != bs->client && pass_standard_enemy_checks(bs, focus))
		{
			FindOrigin(focus, enemy_origin);
			VectorSubtract(enemy_origin, bs->eye, a);
			distcheck = VectorLength(a);

			if (distcheck <= closestdist * 1.5f && bot_enemy_in_sight(bs, enemy_origin))
			{
				closestdist = distcheck;
				close_enemy_num = focus->s.number;
			}
		}
	}

	if (close_enemy_num == -1)
	{
		if (bs->currentEnemy)
		{
			//no enemies in the area but we were locked on previously.  Clear frame visual data so
			//we know that we should go go try to find them again.
			bs->frame_Enemy_Vis = 0;
		}
		else
		{
			//we're all along.  No real need to update stuff in this case.
		}
	}
	else
	{
		//have a target, update their data
		vec3_t enemy_angles = { 0 };
		FindOrigin(&g_entities[close_enemy_num], enemy_origin);
		find_angles(&g_entities[close_enemy_num], enemy_angles);

		bs->frame_Enemy_Len = closestdist;
		bs->frame_Enemy_Vis = 1;
		bs->currentEnemy = &g_entities[close_enemy_num];
		VectorCopy(enemy_origin, bs->lastEnemySpotted);
		VectorCopy(enemy_angles, bs->lastEnemyAngles);
		bs->lastEnemyAngles[PITCH] = bs->lastEnemyAngles[ROLL] = 0;
		bs->enemySeenTime = level.time + 2000;
	}

	while (i < MAX_CLIENTS)
	{
		if (i != bs->client && g_entities[i].client && !OnSameTeam(&g_entities[bs->client], &g_entities[i]) &&
			pass_standard_enemy_checks(bs, &g_entities[i]) && bot_pvs_check(g_entities[i].client->ps.origin, bs->eye) &&
			pass_loved_one_check(bs, &g_entities[i]))
		{
			VectorSubtract(g_entities[i].client->ps.origin, bs->eye, a);
			distcheck = VectorLength(a);
			vectoangles(a, a);

			if (g_entities[i].client->ps.isJediMaster)
			{
				//make us think the Jedi Master is close so we'll attack him above all
				distcheck = 1;
			}
			else if (bot_ctf_has_our_flag(bs, &g_entities[i]))
			{
				//CTF: the man with our flag comes before everyone else
				distcheck = 1;
			}

			if (g_entities[i].client->ps.weapon != WP_SABER && g_entities[bs->client].health < 30)
			{
				//Sniper!
				request_siege_assistance(bs, REQUEST_MEDIC);
			}
			else if (g_entities[i].client->ps.weapon == WP_DISRUPTOR &&
				g_entities[i].client->sess.sessionTeam != g_entities[bs->client].client->sess.sessionTeam)
			{
				//Sniper!
				request_siege_assistance(bs, SPOTTED_SNIPER);
			}
			else if ((g_entities[i].client->ps.weapon == WP_REPEATER ||
				g_entities[i].client->ps.weapon == WP_Z6_ROTARY_CANNON ||
				g_entities[i].client->ps.weapon == WP_BOWCASTER ||
				g_entities[i].client->ps.weapon == WP_FLECHETTE ||
				g_entities[i].client->ps.weapon == WP_THERMAL) &&
				(g_entities[bs->client].client->ps.weapon == WP_REPEATER ||
					g_entities[bs->client].client->ps.weapon == WP_Z6_ROTARY_CANNON ||
					g_entities[bs->client].client->ps.weapon == WP_BOWCASTER ||
					g_entities[bs->client].client->ps.weapon == WP_FLECHETTE))
			{
				//Troops, incoming
				request_siege_assistance(bs, SPOTTED_TROOPS);
			}
			else if (g_entities[i].client->ps.weapon == WP_ROCKET_LAUNCHER ||
				g_entities[i].client->ps.weapon == WP_CONCUSSION)
			{
				//Crap, he has a bigger gun than us.
				request_siege_assistance(bs, REQUEST_ASSISTANCE);
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_BLASTER ||
				g_entities[bs->client].client->ps.weapon == WP_BRYAR_PISTOL ||
				g_entities[bs->client].client->ps.weapon == WP_STUN_BATON ||
				g_entities[bs->client].client->ps.weapon == WP_DEMP2)
			{
				//Cover me, I have a shitty weapon.
				request_siege_assistance(bs, TACTICAL_COVERME);

				if (botstates[i] && g_entities[i].client->sess.sessionTeam == g_entities[bs->client].client->sess.
					sessionTeam)

					request_siege_assistance(bs, Q_irand(REPLY_YES, REPLY_COMING));
			}
			else if (g_entities[i].client->ps.weapon == WP_BLASTER ||
				g_entities[i].client->ps.weapon == WP_BRYAR_PISTOL ||
				g_entities[i].client->ps.weapon == WP_STUN_BATON ||
				g_entities[i].client->ps.weapon == WP_DEMP2)
			{
				//You have a shitty weapon. Follow me.
				request_siege_assistance(bs, TACTICAL_FOLLOW);

				if (botstates[i] && g_entities[i].client->sess.sessionTeam == g_entities[bs->client].client->sess.
					sessionTeam)

					request_siege_assistance(bs, Q_irand(REPLY_YES, REPLY_COMING));
			}
			else if (g_entities[i].client->ps.weapon == WP_DISRUPTOR)
			{
				//You have a sniper. Stay where you're at.
				request_siege_assistance(bs, TACTICAL_HOLDPOSITION);
				if (botstates[i] && g_entities[i].client->sess.sessionTeam == g_entities[bs->client].client->sess.
					sessionTeam)

					request_siege_assistance(bs, Q_irand(REPLY_YES, REPLY_COMING));
			}
			else if (level.gametype != GT_FFA && g_entities[i].client->ps.weapon == g_entities[bs->client].client->ps.
				weapon)
			{
				//We have the same weapon. Split up.
				request_siege_assistance(bs, TACTICAL_SPLIT);

				if (botstates[i] && g_entities[i].client->sess.sessionTeam == g_entities[bs->client].client->sess.
					sessionTeam)

					request_siege_assistance(bs, REPLY_YES);
			}

			if (distcheck < closestdist && (in_field_of_vision(bs->viewangles, 90, a) && !bot_mind_tricked(
				bs->client, i)
				|| bot_can_hear(bs, &g_entities[i], distcheck)) && bot_enemy_in_sight(bs, g_entities[i].client->ps.origin))
			{
				if (bot_mind_tricked(bs->client, i))
				{
					if (distcheck < 256 || level.time - g_entities[i].client->dangerTime < 100)
					{
						if (!has_enemy_dist || distcheck < has_enemy_dist - 128)
						{
							//if we have an enemy, only switch to closer if he is 128+ closer to avoid flipping out
							if (g_entities[i].client->ps.isJediMaster)
							{
								closestdist = distcheck;
							}
						}
					}
				}
				else
				{
					if (!has_enemy_dist || distcheck < has_enemy_dist - 128)
					{
						//if we have an enemy, only switch to closer if he is 128+ closer to avoid flipping out
						if (g_entities[i].client->ps.isJediMaster)
						{
							closestdist = distcheck;
						}
					}
				}
			}
		}
		i++;
	}
}

static int waiting_for_now(bot_state_t* bs, vec3_t goalpos)
{
	vec3_t xybot = { 0 };
	vec3_t xywp = { 0 };
	vec3_t a = { 0 };

	if (!bs->wpCurrent)
	{
		return 0;
	}

	if ((int)goalpos[0] != (int)bs->wpCurrent->origin[0] ||
		(int)goalpos[1] != (int)bs->wpCurrent->origin[1] ||
		(int)goalpos[2] != (int)bs->wpCurrent->origin[2])
	{
		return 0;
	}

	VectorCopy(bs->origin, xybot);
	VectorCopy(bs->wpCurrent->origin, xywp);

	xybot[2] = 0;
	xywp[2] = 0;

	VectorSubtract(xybot, xywp, a);

	if (VectorLength(a) < 16 && bs->frame_Waypoint_Len > 100)
	{
		if (check_for_func(bs->origin, bs->client))
		{
			return 1; //we're probably standing on an elevator and riding up/down. Or at least we hope so.
		}
	}
	else if (VectorLength(a) < 64 && bs->frame_Waypoint_Len > 64 &&
		check_for_func(bs->origin, bs->client))
	{
		bs->noUseTime = level.time + 2000;
	}

	return 0;
}

//get an ideal distance for us to be at in relation to our opponent
//based on our weapon.
int bot_get_weapon_range(const bot_state_t* bs)
{
	switch (bs->cur_ps.weapon)
	{
	case WP_STUN_BATON:
	case WP_MELEE:
	case WP_TUSKEN_STAFF:
		return BWEAPONRANGE_MELEE;
	case WP_SABER:
		return BWEAPONRANGE_SABER;
	case WP_BRYAR_PISTOL:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DROIDEKA:
		return BWEAPONRANGE_MID;
	case WP_BOWCASTER:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_TUSKEN_RIFLE:
		return BWEAPONRANGE_LONG;
	default:
		return BWEAPONRANGE_MID;
	}
}

//see if we want to run away from the opponent for whatever reason
int bot_is_a_chicken_wuss(bot_state_t* bs)
{
	if (gLevelFlags & LEVELFLAG_IMUSTNTRUNAWAY)
	{
		//The level says we mustn't run away!
		return 0;
	}

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		//"missions" (not really)
		return 0;
	}

	if (level.gametype == GT_JEDIMASTER && !bs->cur_ps.isJediMaster)
	{
		//Then you may know no fear.
		//Well, unless he's strong.
		if (bs->currentEnemy && bs->currentEnemy->client &&
			bs->currentEnemy->client->ps.isJediMaster &&
			bs->currentEnemy->health > 40 &&
			bs->cur_ps.weapon < WP_ROCKET_LAUNCHER)
		{
			//explosive weapons are most effective against the Jedi Master
			goto jmPass;
		}
		return 0;
	}

	if (level.gametype == GT_CTF && bs->currentEnemy && bs->currentEnemy->client)
	{
		if (bs->currentEnemy->client->ps.powerups[PW_REDFLAG] ||
			bs->currentEnemy->client->ps.powerups[PW_BLUEFLAG])
		{
			//don't be afraid of flag carriers, they must die!
			return 0;
		}
	}

jmPass:
	if (bs->chickenWussCalculationTime > level.time)
	{
		return 2; //don't want to keep going between two points...
	}

	if (bs->cur_ps.fd.forcePowersActive & 1 << FP_RAGE)
	{
		//don't run while raging
		return 0;
	}

	if (level.gametype == GT_JEDIMASTER && !bs->cur_ps.isJediMaster)
	{
		//be frightened of the jedi master? I guess in this case.
		return 1;
	}

	bs->chickenWussCalculationTime = level.time + MAX_CHICKENWUSS_TIME;

	if (g_entities[bs->client].health < BOT_RUN_HEALTH)
	{
		//we're low on health, let's get away
		return 1;
	}

	const int b_w_range = bot_get_weapon_range(bs);

	if (b_w_range == BWEAPONRANGE_MELEE || b_w_range == BWEAPONRANGE_SABER)
	{
		if (b_w_range != BWEAPONRANGE_SABER || !bs->saberSpecialist)
		{
			//run away if we're using melee, or if we're using a saber and not a "saber specialist"
			return 1;
		}
	}

	if (bs->cur_ps.weapon == WP_BRYAR_PISTOL)
	{
		//the bryar is a weak weapon, so just try to find a new one if it's what you're having to use
		return 1;
	}

	if (bs->currentEnemy && bs->currentEnemy->client &&
		bs->currentEnemy->client->ps.weapon == WP_SABER &&
		bs->frame_Enemy_Len < 512 && bs->cur_ps.weapon != WP_SABER)
	{
		//if close to an enemy with a saber and not using a saber, then try to back off
		return 1;
	}

	if (level.time - bs->cur_ps.electrifyTime < 16000)
	{
		//lightning is dangerous.
		return 1;
	}

	//didn't run, reset the timer
	bs->chickenWussCalculationTime = 0;

	return 0;
}

//look for "bad things". bad things include detpacks, thermal detonators,
//and other dangerous explodey items.
static gentity_t* get_nearest_bad_thing(bot_state_t* bs)
{
	int i = 0;
	float glen = 0.0f;
	int bestindex = 0;
	float bestdist = 800; //if not within a radius of 800, it's no threat anyway
	int foundindex = 0;
	float factor = 0.0f;
	trace_t tr = { 0 };

	while (i < level.num_entities)
	{
		vec3_t hold = { 0 };
		const gentity_t* ent = &g_entities[i];

		if (ent &&
			!ent->client &&
			ent->inuse &&
			ent->damage &&
			/*(ent->s.weapon == WP_THERMAL || ent->s.weapon == WP_FLECHETTE)*/
			ent->s.weapon &&
			ent->splashDamage ||
			ent &&
			ent->genericValue5 == 1000 &&
			ent->inuse &&
			ent->health > 0 &&
			ent->genericValue3 != bs->client &&
			g_entities[ent->genericValue3].client && !OnSameTeam(&g_entities[bs->client],
				&g_entities[ent->genericValue3]))
		{
			//try to escape from anything with a non-0 s.weapon and non-0 damage. This hopefully only means dangerous projectiles.
			//Or a sentry gun if bolt_Head == 1000. This is a terrible hack, yes.
			VectorSubtract(bs->origin, ent->r.currentOrigin, hold);
			glen = VectorLength(hold);

			if (ent->s.weapon != WP_THERMAL && ent->s.weapon != WP_FLECHETTE &&
				ent->s.weapon != WP_DET_PACK && ent->s.weapon != WP_TRIP_MINE)
			{
				factor = 0.5;

				if (ent->s.weapon && glen <= 256 && bs->settings.skill > 2)
				{
					//it's a projectile so push it away
					bs->doForcePush = level.time + 700;
					//trap->Print("PUSH PROJECTILE\n");
				}
			}
			else
			{
				factor = 1;
			}

			if (ent->s.weapon == WP_ROCKET_LAUNCHER &&
				(ent->r.ownerNum == bs->client ||
					ent->r.ownerNum > 0 && ent->r.ownerNum < MAX_CLIENTS &&
					g_entities[ent->r.ownerNum].client && OnSameTeam(
						&g_entities[bs->client], &g_entities[ent->r.ownerNum])))
			{
				//don't be afraid of your own rockets or your teammates' rockets
				factor = 0;
			}

			if (ent->s.weapon == WP_DET_PACK &&
				(ent->r.ownerNum == bs->client ||
					ent->r.ownerNum > 0 && ent->r.ownerNum < MAX_CLIENTS &&
					g_entities[ent->r.ownerNum].client && OnSameTeam(
						&g_entities[bs->client], &g_entities[ent->r.ownerNum])))
			{
				//don't be afraid of your own detpacks or your teammates' detpacks
				factor = 0;
			}

			if (ent->s.weapon == WP_TRIP_MINE &&
				(ent->r.ownerNum == bs->client ||
					ent->r.ownerNum > 0 && ent->r.ownerNum < MAX_CLIENTS &&
					g_entities[ent->r.ownerNum].client && OnSameTeam(
						&g_entities[bs->client], &g_entities[ent->r.ownerNum])))
			{
				//don't be afraid of your own trip mines or your teammates' trip mines
				factor = 0;
			}

			if (ent->s.weapon == WP_THERMAL &&
				(ent->r.ownerNum == bs->client ||
					ent->r.ownerNum > 0 && ent->r.ownerNum < MAX_CLIENTS &&
					g_entities[ent->r.ownerNum].client && OnSameTeam(
						&g_entities[bs->client], &g_entities[ent->r.ownerNum])))
			{
				//don't be afraid of your own thermals or your teammates' thermals
				factor = 0;
			}

			if (glen < bestdist * factor && bot_pvs_check(bs->origin, ent->s.pos.trBase))
			{
				trap->Trace(&tr, bs->origin, NULL, NULL, ent->s.pos.trBase, bs->client, MASK_SOLID, qfalse, 0, 0);

				if (tr.fraction == 1 || tr.entityNum == ent->s.number)
				{
					bestindex = i;
					bestdist = glen;
					foundindex = 1;
				}
			}
		}

		if (ent && !ent->client && ent->inuse && ent->damage && ent->s.weapon && ent->r.ownerNum < MAX_CLIENTS && ent->r
			.ownerNum >= 0)
		{
			//if we're in danger of a projectile belonging to someone and don't have an enemy, set the enemy to them
			gentity_t* proj_owner = &g_entities[ent->r.ownerNum];

			if (proj_owner && proj_owner->inuse && proj_owner->client)
			{
				if (!bs->currentEnemy)
				{
					if (pass_standard_enemy_checks(bs, proj_owner))
					{
						if (pass_loved_one_check(bs, proj_owner))
						{
							VectorSubtract(bs->origin, ent->r.currentOrigin, hold);
							glen = VectorLength(hold);

							if (glen < 512)
							{
								bs->currentEnemy = proj_owner;
								bs->enemySeenTime = level.time + ENEMY_FORGET_MS;
							}
						}
					}
				}
			}
		}

		i++;
	}

	if (foundindex)
	{
		bs->dontGoBack = level.time + 1500;
		return &g_entities[bestindex];
	}
	return NULL;
}

//Keep our CTF priorities on defending our team's flag
static int bot_defend_flag(bot_state_t* bs)
{
	wpobject_t* flag_point = NULL;
	vec3_t a = { 0 };

	if (level.clients[bs->client].sess.sessionTeam == TEAM_RED)
	{
		flag_point = flagRed;
	}
	else if (level.clients[bs->client].sess.sessionTeam == TEAM_BLUE)
	{
		flag_point = flagBlue;
	}
	else
	{
		return 0;
	}

	if (!flag_point)
	{
		return 0;
	}

	VectorSubtract(bs->origin, flag_point->origin, a);

	if (VectorLength(a) > BASE_GUARD_DISTANCE)
	{
		bs->wpDestination = flag_point;
	}

	return 1;
}

//Keep our CTF priorities on getting the other team's flag
static int bot_get_enemy_flag(bot_state_t* bs)
{
	wpobject_t* flagPoint = NULL;
	vec3_t a = { 0 };

	if (level.clients[bs->client].sess.sessionTeam == TEAM_RED)
	{
		flagPoint = flagBlue;
	}
	else if (level.clients[bs->client].sess.sessionTeam == TEAM_BLUE)
	{
		flagPoint = flagRed;
	}
	else
	{
		return 0;
	}

	if (!flagPoint)
	{
		return 0;
	}

	VectorSubtract(bs->origin, flagPoint->origin, a);

	if (VectorLength(a) > BASE_GETENEMYFLAG_DISTANCE)
	{
		bs->wpDestination = flagPoint;
	}

	return 1;
}

//Our team's flag is gone, so try to get it back
static int bot_get_flag_back(bot_state_t* bs)
{
	int i = 0;
	int my_flag = 0;
	int found_carrier = 0;
	const gentity_t* ent = NULL;

	if (level.clients[bs->client].sess.sessionTeam == TEAM_RED)
	{
		my_flag = PW_REDFLAG;
	}
	else
	{
		my_flag = PW_BLUEFLAG;
	}

	while (i < MAX_CLIENTS)
	{
		ent = &g_entities[i];

		if (ent && ent->client && ent->client->ps.powerups[my_flag] && !OnSameTeam(&g_entities[bs->client], ent))
		{
			found_carrier = 1;
			break;
		}

		i++;
	}

	if (!found_carrier)
	{
		return 0;
	}

	if (!ent)
	{
		return 0;
	}

	if (bs->wpDestSwitchTime < level.time)
	{
		vec3_t usethisvec = { 0 };
		if (ent->client)
		{
			VectorCopy(ent->client->ps.origin, usethisvec);
		}
		else
		{
			VectorCopy(ent->s.origin, usethisvec);
		}

		const int temp_int = get_nearest_visible_wp(usethisvec, 0);

		if (temp_int != -1 && total_trail_distance(bs->wpCurrent->index, temp_int) != -1)
		{
			bs->wpDestination = gWPArray[temp_int];
			bs->wpDestSwitchTime = level.time + Q_irand(1000, 5000);
		}
	}

	return 1;
}

//Someone else on our team has the enemy flag, so try to get
//to their assistance
static int bot_guard_flag_carrier(bot_state_t* bs)
{
	int i = 0;
	int enemy_flag = 0;
	int found_carrier = 0;
	const gentity_t* ent = NULL;

	if (level.clients[bs->client].sess.sessionTeam == TEAM_RED)
	{
		enemy_flag = PW_BLUEFLAG;
	}
	else
	{
		enemy_flag = PW_REDFLAG;
	}

	while (i < MAX_CLIENTS)
	{
		ent = &g_entities[i];

		if (ent && ent->client && ent->client->ps.powerups[enemy_flag] && OnSameTeam(&g_entities[bs->client], ent))
		{
			found_carrier = 1;
			break;
		}

		i++;
	}

	if (!found_carrier)
	{
		return 0;
	}

	if (!ent)
	{
		return 0;
	}

	if (bs->wpDestSwitchTime < level.time)
	{
		vec3_t usethisvec = { 0 };
		if (ent->client)
		{
			VectorCopy(ent->client->ps.origin, usethisvec);
		}
		else
		{
			VectorCopy(ent->s.origin, usethisvec);
		}

		const int temp_int = get_nearest_visible_wp(usethisvec, 0);

		if (temp_int != -1 && total_trail_distance(bs->wpCurrent->index, temp_int) != -1)
		{
			bs->wpDestination = gWPArray[temp_int];
			bs->wpDestSwitchTime = level.time + Q_irand(1000, 5000);
		}
	}

	return 1;
}

// CTF: the nearest health / shield / ammo pickup within range of org that we can take now (not a flag)
static const gentity_t* bot_ctf_wait_item(const bot_state_t* bs, const vec3_t org, const float range)
{
	const gentity_t* best = NULL;
	float best_dist = range;

	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		const gentity_t* ent = &g_entities[i];
		const gitem_t* item = NULL;

		if (!ent->inuse || ent->s.eType != ET_ITEM || ent->s.modelindex < 1 || ent->s.modelindex >= bg_numItems
			|| ent->s.eFlags & (EF_NODRAW | EF_ITEMPLACEHOLDER))
		{
			continue;
		}
		item = &bg_itemlist[ent->s.modelindex];
		if (item->giType != IT_HEALTH && item->giType != IT_ARMOR && item->giType != IT_AMMO)
		{
			continue;
		}
		if (!BG_CanItemBeGrabbed(level.gametype, &ent->s, &bs->cur_ps))
		{
			continue; // e.g. health when we have full health
		}
		const float dist = Distance(org, ent->r.currentOrigin);
		if (dist < best_dist)
		{
			best_dist = dist;
			best = ent;
		}
	}
	return best;
}

#define BOT_CTF_WAIT_RANGE 768.0f // carrier waiting for our flag: stays this close to our stand

//We have the flag, let's get it home.
static int bot_get_flag_home(bot_state_t* bs)
{
	wpobject_t* flag_point = NULL;
	vec3_t a = { 0 };

	if (level.clients[bs->client].sess.sessionTeam == TEAM_RED)
	{
		flag_point = flagRed;
	}
	else if (level.clients[bs->client].sess.sessionTeam == TEAM_BLUE)
	{
		flag_point = flagBlue;
	}
	else
	{
		return 0;
	}

	if (!flag_point)
	{
		return 0;
	}

	VectorSubtract(bs->origin, flag_point->origin, a);

	// CTF (2026-11-26, after OJP's TABBot): our flag is carried off, so we cannot score yet. Rather than
	// stand at the empty stand, wait in our base picking up health, shields and ammo near it. (A dropped
	// flag of ours has moved flag_point next to it, so then we go and touch it - that returns it.)
	if ((level.clients[bs->client].sess.sessionTeam == TEAM_RED ? teamgame.redStatus : teamgame.blueStatus) == FLAG_TAKEN
		&& VectorLength(a) <= BOT_CTF_WAIT_RANGE)
	{
		const gentity_t* item = bot_ctf_wait_item(bs, flag_point->origin, BOT_CTF_WAIT_RANGE);

		if (item && bs->wpCurrent && bs->wpDestSwitchTime < level.time)
		{
			vec3_t item_org = { 0 };
			VectorCopy(item->r.currentOrigin, item_org);
			const int wp = get_nearest_visible_wp(item_org, item->s.number);

			if (wp != -1 && gWPArray[wp] && gWPArray[wp]->inuse && total_trail_distance(bs->wpCurrent->index, wp) != -1)
			{
				bs->wpDestination = gWPArray[wp];
				bs->wpDestSwitchTime = level.time + 3000;
				return 1;
			}
		}
		if (bs->wpDestSwitchTime >= level.time && bs->wpDestination && bs->wpDestination != flag_point)
		{
			return 1; // on the way to a pickup
		}
	}

	if (VectorLength(a) > BASE_FLAGWAIT_DISTANCE)
	{
		bs->wpDestination = flag_point;
	}

	return 1;
}

// CTF (2026-11-26, after OJP's DefendCapture and the Quake 3 team AI): our flag lies dropped. Defenders and
// retrievers go to it wherever it is, anyone else within 1024 of it does too; touching it returns it
// (ctf_flag_movement walks the last bit). flagRed / flagBlue were moved next to the dropped flag already.
static qboolean bot_ctf_return_dropped_flag(bot_state_t* bs)
{
	const qboolean red = (qboolean)(level.clients[bs->client].sess.sessionTeam == TEAM_RED);
	const gentity_t* dropped = red ? droppedRedFlag : droppedBlueFlag;
	wpobject_t* point = red ? flagRed : flagBlue;

	if (!dropped || !dropped->inuse || !(dropped->flags & FL_DROPPED_ITEM) || !point
		|| (dropped->classname && !strcmp(dropped->classname, "freed")))
	{
		return qfalse;
	}
	if (bs->ctfState != CTFSTATE_DEFENDER && bs->ctfState != CTFSTATE_RETRIEVAL
		&& Distance(bs->origin, dropped->s.pos.trBase) > 1024.0f)
	{
		return qfalse;
	}
	bs->wpDestination = point;
	return qtrue;
}

static void get_new_flag_point(const wpobject_t* wp, const gentity_t* flag_ent, const int team)
{
	//get the nearest possible waypoint to the flag since it's not in its original position
	int i = 0;
	vec3_t a = { 0 }, mins = { 0 }, maxs = { 0 };
	int bestindex = 0;
	int foundindex = 0;
	trace_t tr = { 0 };

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -5;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 5;

	VectorSubtract(wp->origin, flag_ent->s.pos.trBase, a);

	float bestdist = VectorLength(a);

	if (bestdist <= WP_KEEP_FLAG_DIST)
	{
		trap->Trace(&tr, wp->origin, mins, maxs, flag_ent->s.pos.trBase, flag_ent->s.number, MASK_SOLID, qfalse, 0, 0);

		if (tr.fraction == 1)
		{
			//this point is good
			return;
		}
	}

	while (i < gWPNum)
	{
		VectorSubtract(gWPArray[i]->origin, flag_ent->s.pos.trBase, a);
		const float testdist = VectorLength(a);

		if (testdist < bestdist)
		{
			trap->Trace(&tr, gWPArray[i]->origin, mins, maxs, flag_ent->s.pos.trBase, flag_ent->s.number, MASK_SOLID,
				qfalse, 0, 0);

			if (tr.fraction == 1)
			{
				foundindex = 1;
				bestindex = i;
				bestdist = testdist;
			}
		}

		i++;
	}

	if (foundindex)
	{
		if (team == TEAM_RED)
		{
			flagRed = gWPArray[bestindex];
		}
		else
		{
			flagBlue = gWPArray[bestindex];
		}
	}
}

//See if our CTF state should take priority in our nav routines
static int ctf_takes_priority(bot_state_t* bs)
{
	gentity_t* ent = NULL;
	int enemy_flag = 0;
	int my_flag = 0;
	int enemy_has_our_flag = 0;
	//int weHaveEnemyFlag = 0;
	int num_on_my_team = 0;
	int num_on_enemy_team = 0;
	int num_attackers = 0;
	int num_defenders = 0;
	int i = 0;
	int dosw = 0;
	wpobject_t* dest_sw = NULL;
#ifdef BOT_CTF_DEBUG
	vec3_t t;

	trap->Print("CTFSTATE: %s\n", ctfStateNames[bs->ctfState]);
#endif

	if (level.gametype != GT_CTF && level.gametype != GT_CTY)
	{
		return 0;
	}

	if (bs->cur_ps.weapon == WP_BRYAR_PISTOL &&
		level.time - bs->lastDeadTime < BOT_MAX_WEAPON_GATHER_TIME)
	{
		//get the nearest weapon laying around base before heading off for battle
		const int idle_wp = get_best_idle_goal(bs);

		if (idle_wp != -1 && gWPArray[idle_wp] && gWPArray[idle_wp]->inuse)
		{
			if (bs->wpDestSwitchTime < level.time)
			{
				bs->wpDestination = gWPArray[idle_wp];
			}
			return 1;
		}
	}
	else if (bs->cur_ps.weapon == WP_BRYAR_PISTOL &&
		level.time - bs->lastDeadTime < BOT_MAX_WEAPON_CHASE_CTF &&
		bs->wpDestination && bs->wpDestination->weight)
	{
		dest_sw = bs->wpDestination;
		dosw = 1;
	}

	if (level.clients[bs->client].sess.sessionTeam == TEAM_RED)
	{
		my_flag = PW_REDFLAG;
	}
	else
	{
		my_flag = PW_BLUEFLAG;
	}

	if (level.clients[bs->client].sess.sessionTeam == TEAM_RED)
	{
		enemy_flag = PW_BLUEFLAG;
	}
	else
	{
		enemy_flag = PW_REDFLAG;
	}

	if (!flagRed || !flagBlue ||
		!flagRed->inuse || !flagBlue->inuse ||
		!eFlagRed || !eFlagBlue)
	{
		return 0;
	}

#ifdef BOT_CTF_DEBUG
	VectorCopy(flagRed->origin, t);
	t[2] += 128;
	G_TestLine(flagRed->origin, t, 0x0000ff, 500);

	VectorCopy(flagBlue->origin, t);
	t[2] += 128;
	G_TestLine(flagBlue->origin, t, 0x0000ff, 500);
#endif

	if (droppedRedFlag && droppedRedFlag->flags & FL_DROPPED_ITEM)
	{
		get_new_flag_point(flagRed, droppedRedFlag, TEAM_RED);
	}
	else
	{
		flagRed = oFlagRed;
	}

	if (droppedBlueFlag && droppedBlueFlag->flags & FL_DROPPED_ITEM)
	{
		get_new_flag_point(flagBlue, droppedBlueFlag, TEAM_BLUE);
	}
	else
	{
		flagBlue = oFlagBlue;
	}

	if (!bs->ctfState && !bs->cur_ps.powerups[enemy_flag])
	{
		// no role yet: only a dropped flag of ours near us
		if (bot_ctf_return_dropped_flag(bs))
		{
			goto success;
		}
		return 0;
	}

	i = 0;

	while (i < MAX_CLIENTS)
	{
		ent = &g_entities[i];

		if (bot_ctf_team_member(ent)) // CTF (2026-11-26): not empty client slots or spectators
		{
			/*if (ent->client->ps.powerups[enemyFlag] && OnSameTeam(&g_entities[bs->client], ent))
			{
				weHaveEnemyFlag = 1;
			}
			else */
			if (ent->client->ps.powerups[my_flag] && !OnSameTeam(&g_entities[bs->client], ent))
			{
				enemy_has_our_flag = 1;
			}

			if (OnSameTeam(&g_entities[bs->client], ent))
			{
				num_on_my_team++;
			}
			else
			{
				num_on_enemy_team++;
			}

			if (botstates[ent->s.number])
			{
				if (botstates[ent->s.number]->ctfState == CTFSTATE_ATTACKER ||
					botstates[ent->s.number]->ctfState == CTFSTATE_RETRIEVAL)
				{
					num_attackers++;
				}
				else
				{
					num_defenders++;
				}
			}
			else
			{
				//assume real players to be attackers in our logic
				num_attackers++;
			}
		}
		i++;
	}

	if (bs->cur_ps.powerups[enemy_flag])
	{
		if ((num_on_my_team < 2 || !num_attackers) && enemy_has_our_flag)
		{
			bs->ctfState = CTFSTATE_RETRIEVAL;
		}
		else
		{
			bs->ctfState = CTFSTATE_GETFLAGHOME;
		}
	}
	else if (bs->ctfState == CTFSTATE_GETFLAGHOME)
	{
		bs->ctfState = 0;
	}

	if (bs->state_Forced)
	{
		bs->ctfState = bs->state_Forced;
	}

	if (!bs->cur_ps.powerups[enemy_flag] && bot_ctf_return_dropped_flag(bs))
	{
		goto success;
	}

	if (bs->ctfState == CTFSTATE_DEFENDER)
	{
		if (bot_defend_flag(bs))
		{
			goto success;
		}
	}

	if (bs->ctfState == CTFSTATE_ATTACKER)
	{
		if (bot_get_enemy_flag(bs))
		{
			goto success;
		}
	}

	if (bs->ctfState == CTFSTATE_RETRIEVAL)
	{
		if (bot_get_flag_back(bs))
		{
			goto success;
		}
		//can't find anyone on another team being a carrier, so ignore this priority
		bs->ctfState = 0;
	}

	if (bs->ctfState == CTFSTATE_GUARDCARRIER)
	{
		if (bot_guard_flag_carrier(bs))
		{
			goto success;
		}
		//can't find anyone on our team being a carrier, so ignore this priority
		bs->ctfState = 0;
	}

	if (bs->ctfState == CTFSTATE_GETFLAGHOME)
	{
		if (bot_get_flag_home(bs))
		{
			goto success;
		}
	}

	return 0;

success:
	if (dosw)
	{
		//allow ctf code to run, but if after a particular item then keep going after it
		bs->wpDestination = dest_sw;
	}

	return 1;
}

static int entity_visible_box(vec3_t org1, vec3_t mins, vec3_t maxs, vec3_t org2, const int ignore, const int ignore2)
{
	trace_t tr = { 0 };

	trap->Trace(&tr, org1, mins, maxs, org2, ignore, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction == 1 && !tr.startsolid && !tr.allsolid)
	{
		return 1;
	}
	if (tr.entityNum != ENTITYNUM_NONE && tr.entityNum == ignore2)
	{
		return 1;
	}

	return 0;
}

//Get the closest objective for siege and go after it
static int siege_target_closest_objective(bot_state_t* bs, const int flag)
{
	int i = 0;
	int bestindex = -1;
	float testdistance = 0.0f;
	float bestdistance = 999999999.9f;
	vec3_t a = { 0 }, dif = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };
	gentity_t* goalent = NULL; // SJE (2026-10-16): set at hasPoint - read here it crashed a bot with no destination yet

	mins[0] = -1;
	mins[1] = -1;
	mins[2] = -1;

	maxs[0] = 1;
	maxs[1] = 1;
	maxs[2] = 1;

	if (bs->wpDestination && bs->wpDestination->flags & flag && bs->wpDestination->associated_entity != ENTITYNUM_NONE
		&&
		&g_entities[bs->wpDestination->associated_entity] && g_entities[bs->wpDestination->associated_entity].use)
	{
		goto hasPoint;
	}

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->flags & flag && gWPArray[i]->associated_entity !=
			ENTITYNUM_NONE &&
			&g_entities[gWPArray[i]->associated_entity] && g_entities[gWPArray[i]->associated_entity].use)
		{
			VectorSubtract(gWPArray[i]->origin, bs->origin, a);
			testdistance = VectorLength(a);

			if (testdistance < bestdistance)
			{
				bestdistance = testdistance;
				bestindex = i;
			}
		}

		i++;
	}

	if (bestindex != -1)
	{
		bs->wpDestination = gWPArray[bestindex];
	}
	else
	{
		return 0;
	}
hasPoint:

	if (!bs->wpDestination || bs->wpDestination->associated_entity == ENTITYNUM_NONE)
	{
		return 0;
	}
	goalent = &g_entities[bs->wpDestination->associated_entity];

	VectorSubtract(bs->origin, bs->wpDestination->origin, a);

	testdistance = VectorLength(a);

	dif[0] = (goalent->r.absmax[0] + goalent->r.absmin[0]) / 2;
	dif[1] = (goalent->r.absmax[1] + goalent->r.absmin[1]) / 2;
	dif[2] = (goalent->r.absmax[2] + goalent->r.absmin[2]) / 2;
	//brush models can have tricky origins, so this is our hacky method of getting the center point

	if (goalent->takedamage && testdistance < BOT_MIN_SIEGE_GOAL_SHOOT &&
		entity_visible_box(bs->origin, mins, maxs, dif, bs->client, goalent->s.number))
	{
		bs->shootGoal = goalent;
		bs->touchGoal = NULL;
	}
	else if (goalent->use && testdistance < BOT_MIN_SIEGE_GOAL_TRAVEL)
	{
		bs->shootGoal = NULL;
		bs->touchGoal = goalent;
	}
	else
	{
		//don't know how to handle this goal object!
		bs->shootGoal = NULL;
		bs->touchGoal = NULL;
	}

	if (bot_get_weapon_range(bs) == BWEAPONRANGE_MELEE ||
		bot_get_weapon_range(bs) == BWEAPONRANGE_SABER)
	{
		bs->shootGoal = NULL; //too risky
	}

	if (bs->touchGoal)
	{
		//trap->Print("Please, master, let me touch it!\n");
		VectorCopy(dif, bs->goalPosition);
	}

	return 1;
}

void siege_defend_from_attackers(bot_state_t* bs)
{
	//this may be a little cheap, but the best way to find our defending point is probably
	int i = 0;
	int bestindex = -1;
	float bestdist = 999999;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && ent->client->sess.sessionTeam != g_entities[bs->client].client->sess.sessionTeam &&
			ent->health > 0 && ent->client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			vec3_t a = { 0 };
			VectorSubtract(ent->client->ps.origin, bs->origin, a);

			const float testdist = VectorLength(a);

			if (testdist < bestdist)
			{
				bestindex = i;
				bestdist = testdist;
			}
		}

		i++;
	}

	if (bestindex == -1)
	{
		return;
	}

	const int wp_close = get_nearest_visible_wp(g_entities[bestindex].client->ps.origin, -1);

	if (wp_close != -1 && gWPArray[wp_close] && gWPArray[wp_close]->inuse)
	{
		bs->wpDestination = gWPArray[wp_close];
		bs->destinationGrabTime = level.time + 10000;
	}
}

//how many defenders on our team?
static int siege_count_defenders(const bot_state_t* bs)
{
	int i = 0;
	int num = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];
		const bot_state_t* bot = botstates[i];

		if (ent && ent->client && bot)
		{
			if (bot->siegeState == SIEGESTATE_DEFENDER &&
				ent->client->sess.sessionTeam == g_entities[bs->client].client->sess.sessionTeam)
			{
				num++;
			}
		}

		i++;
	}

	return num;
}

//how many other players on our team?
static int siege_count_teammates(const bot_state_t* bs)
{
	int i = 0;
	int num = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client)
		{
			if (ent->client->sess.sessionTeam == g_entities[bs->client].client->sess.sessionTeam)
			{
				num++;
			}
		}

		i++;
	}

	return num;
}

//see if siege objective completion should take priority in our
//nav routines.
static int siege_takes_priority(bot_state_t* bs)
{
	int attacker = 0;
	int flag_for_attackable_objective = 0;
	wpobject_t* dest_sw = NULL;
	int dosw = 0;
	vec3_t dif = { 0 };
	trace_t tr = { 0 };

	if (!G_SiegeMissionRules()) // SJE (2026-10-16): bots go for the siege objectives in Team FFA missions too
	{
		return 0;
	}

	const gclient_t* bcl = g_entities[bs->client].client;

	if (!bcl)
	{
		return 0;
	}

	if (bs->cur_ps.weapon == WP_BRYAR_PISTOL &&
		level.time - bs->lastDeadTime < BOT_MAX_WEAPON_GATHER_TIME)
	{
		//get the nearest weapon laying around base before heading off for battle
		const int idle_wp = get_best_idle_goal(bs);

		if (idle_wp != -1 && gWPArray[idle_wp] && gWPArray[idle_wp]->inuse)
		{
			if (bs->wpDestSwitchTime < level.time)
			{
				bs->wpDestination = gWPArray[idle_wp];
			}
			return 1;
		}
	}
	else if (bs->cur_ps.weapon == WP_BRYAR_PISTOL &&
		level.time - bs->lastDeadTime < BOT_MAX_WEAPON_CHASE_TIME &&
		bs->wpDestination && bs->wpDestination->weight)
	{
		dest_sw = bs->wpDestination;
		dosw = 1;
	}

	if (bcl->sess.sessionTeam == SIEGETEAM_TEAM1)
	{
		attacker = imperial_attackers;
		flag_for_attackable_objective = WPFLAG_SIEGE_IMPERIALOBJ;
	}
	else
	{
		attacker = rebel_attackers;
		flag_for_attackable_objective = WPFLAG_SIEGE_REBELOBJ;
	}

	if (attacker)
	{
		bs->siegeState = SIEGESTATE_ATTACKER;
	}
	else
	{
		bs->siegeState = SIEGESTATE_DEFENDER;
		const int defenders = siege_count_defenders(bs);
		const int teammates = siege_count_teammates(bs);

		if (defenders > teammates / 3 && teammates > 1)
		{
			//devote around 1/4 of our team to completing our own side goals even if we're a defender.
			//If we have no side goals we will realize that later on and join the defenders
			bs->siegeState = SIEGESTATE_ATTACKER;
		}
	}

	if (bs->state_Forced)
	{
		bs->siegeState = bs->state_Forced;
	}

	if (bs->siegeState == SIEGESTATE_ATTACKER)
	{
		if (!siege_target_closest_objective(bs, flag_for_attackable_objective))
		{
			//looks like we have no goals other than to keep the other team from completing objectives
			siege_defend_from_attackers(bs);
			if (bs->shootGoal)
			{
				dif[0] = (bs->shootGoal->r.absmax[0] + bs->shootGoal->r.absmin[0]) / 2;
				dif[1] = (bs->shootGoal->r.absmax[1] + bs->shootGoal->r.absmin[1]) / 2;
				dif[2] = (bs->shootGoal->r.absmax[2] + bs->shootGoal->r.absmin[2]) / 2;

				if (!bot_pvs_check(bs->origin, dif))
				{
					bs->shootGoal = NULL;
				}
				else
				{
					trap->Trace(&tr, bs->origin, NULL, NULL, dif, bs->client, MASK_SOLID, qfalse, 0, 0);

					if (tr.fraction != 1 && tr.entityNum != bs->shootGoal->s.number)
					{
						bs->shootGoal = NULL;
					}
				}
			}
		}
	}
	else if (bs->siegeState == SIEGESTATE_DEFENDER)
	{
		siege_defend_from_attackers(bs);
		if (bs->shootGoal)
		{
			dif[0] = (bs->shootGoal->r.absmax[0] + bs->shootGoal->r.absmin[0]) / 2;
			dif[1] = (bs->shootGoal->r.absmax[1] + bs->shootGoal->r.absmin[1]) / 2;
			dif[2] = (bs->shootGoal->r.absmax[2] + bs->shootGoal->r.absmin[2]) / 2;

			if (!bot_pvs_check(bs->origin, dif))
			{
				bs->shootGoal = NULL;
			}
			else
			{
				trap->Trace(&tr, bs->origin, NULL, NULL, dif, bs->client, MASK_SOLID, qfalse, 0, 0);

				if (tr.fraction != 1 && tr.entityNum != bs->shootGoal->s.number)
				{
					bs->shootGoal = NULL;
				}
			}
		}
	}
	else
	{
		//get busy!
		siege_target_closest_objective(bs, flag_for_attackable_objective);
		if (bs->shootGoal)
		{
			dif[0] = (bs->shootGoal->r.absmax[0] + bs->shootGoal->r.absmin[0]) / 2;
			dif[1] = (bs->shootGoal->r.absmax[1] + bs->shootGoal->r.absmin[1]) / 2;
			dif[2] = (bs->shootGoal->r.absmax[2] + bs->shootGoal->r.absmin[2]) / 2;

			if (!bot_pvs_check(bs->origin, dif))
			{
				bs->shootGoal = NULL;
			}
			else
			{
				trap->Trace(&tr, bs->origin, NULL, NULL, dif, bs->client, MASK_SOLID, qfalse, 0, 0);

				if (tr.fraction != 1 && tr.entityNum != bs->shootGoal->s.number)
				{
					bs->shootGoal = NULL;
				}
			}
		}
	}

	if (dosw)
	{
		//allow siege objective code to run, but if after a particular item then keep going after it
		bs->wpDestination = dest_sw;
	}

	return 1;
}

//see if jedi master priorities should take priority in our nav
//routines.
static int jm_takes_priority(bot_state_t* bs)
{
	int i = 0;
	gentity_t* the_important_entity = NULL;

	if (level.gametype != GT_JEDIMASTER)
	{
		return 0;
	}

	if (bs->cur_ps.isJediMaster)
	{
		return 0;
	}

	//jmState becomes the index for the one who carries the saber. If jmState is -1 then the saber is currently
	//without an owner
	bs->jmState = -1;

	while (i < MAX_CLIENTS)
	{
		if (g_entities[i].client && g_entities[i].inuse &&
			g_entities[i].client->ps.isJediMaster)
		{
			bs->jmState = i;
			break;
		}

		i++;
	}

	if (bs->jmState != -1)
	{
		the_important_entity = &g_entities[bs->jmState];
	}
	else
	{
		the_important_entity = gJMSaberEnt;
	}

	if (the_important_entity && the_important_entity->inuse && bs->destinationGrabTime < level.time)
	{
		int wp_close = 0;
		if (the_important_entity->client)
		{
			wp_close = get_nearest_visible_wp(the_important_entity->client->ps.origin, the_important_entity->s.number);
		}
		else
		{
			wp_close = get_nearest_visible_wp(the_important_entity->r.currentOrigin, the_important_entity->s.number);
		}

		if (wp_close != -1 && gWPArray[wp_close] && gWPArray[wp_close]->inuse)
		{
			bs->wpDestination = gWPArray[wp_close];
			bs->destinationGrabTime = level.time + 4000;
		}
	}

	return 1;
}

//see if we already have an item/powerup/etc. that is associated
//with this waypoint.
static int bot_has_associated(const bot_state_t* bs, const wpobject_t* wp)
{
	if (wp->associated_entity == ENTITYNUM_NONE)
	{
		//make it think this is an item we have so we don't go after nothing
		return 1;
	}

	const gentity_t* as = &g_entities[wp->associated_entity];

	if (!as || !as->item)
	{
		return 0;
	}

	if (as->item->giType == IT_WEAPON)
	{
		if (BG_HasWeapon(bs->cur_ps.stats, as->item->giTag))
		{
			return 1;
		}

		return 0;
	}
	if (as->item->giType == IT_HOLDABLE)
	{
		if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << as->item->giTag)
		{
			return 1;
		}

		return 0;
	}
	if (as->item->giType == IT_POWERUP)
	{
		if (bs->cur_ps.powerups[as->item->giTag])
		{
			return 1;
		}

		return 0;
	}
	if (as->item->giType == IT_AMMO)
	{
		if (bs->cur_ps.ammo[as->item->giTag] > 10) //hack
		{
			return 1;
		}

		return 0;
	}
	if (as->item->giType == IT_HEALTH || as->item->giType == IT_ARMOR)
	{
		// health / shield goal points (ai_wpnav.c CalculateWeightGoals, 2026-11-22): only wanted with bot_selfPreserve,
		// when he lacks it and the pickup is there (not taken and waiting to respawn)
		const int max = bs->cur_ps.stats[STAT_MAX_HEALTH] > 0 ? bs->cur_ps.stats[STAT_MAX_HEALTH] : 100;

		if (!bot_selfPreserve.integer || as->s.eFlags & EF_NODRAW || as->r.svFlags & SVF_NOCLIENT)
		{
			return 1;
		}
		if (as->item->giType == IT_HEALTH)
		{
			return bs->cur_ps.stats[STAT_HEALTH] >= max ? 1 : 0;
		}
		return bs->cur_ps.stats[STAT_ARMOR] >= max ? 1 : 0;
	}

	return 0;
}

// bot_selfPreserve: extra goal weight for a health (up to 8) or shield (up to 3) pickup, the more he lacks it
static float bot_goal_hurt_bonus(const bot_state_t* bs, const wpobject_t* wp)
{
	const gentity_t* as = NULL;
	int max = 0;

	if (!bot_selfPreserve.integer || wp->associated_entity == ENTITYNUM_NONE)
	{
		return 0.0f;
	}
	as = &g_entities[wp->associated_entity];

	if (!as->item)
	{
		return 0.0f;
	}
	max = bs->cur_ps.stats[STAT_MAX_HEALTH] > 0 ? bs->cur_ps.stats[STAT_MAX_HEALTH] : 100;

	if (as->item->giType == IT_HEALTH && bs->cur_ps.stats[STAT_HEALTH] < max)
	{
		return 8.0f * (float)(max - bs->cur_ps.stats[STAT_HEALTH]) / (float)max;
	}
	if (as->item->giType == IT_ARMOR && bs->cur_ps.stats[STAT_ARMOR] < max)
	{
		return 3.0f * (float)(max - bs->cur_ps.stats[STAT_ARMOR]) / (float)max;
	}
	return 0.0f;
}

static qboolean bot_badly_hurt(const bot_state_t* bs)
{
	const int max = bs->cur_ps.stats[STAT_MAX_HEALTH] > 0 ? bs->cur_ps.stats[STAT_MAX_HEALTH] : 100;

	return bot_selfPreserve.integer && bs->cur_ps.stats[STAT_HEALTH] * 2 < max ? qtrue : qfalse;
}

//we don't really have anything we want to do right now,
//let's just find the best thing to do given the current
//situation.
int get_best_idle_goal(bot_state_t* bs)
{
	int i = 0;
	int highestweight = 0;
	int desiredindex = -1;

	if (!bs->wpCurrent)
	{
		return -1;
	}

	if (bs->isCamper != 2)
	{
		if (bs->randomNavTime < level.time)
		{
			if (Q_irand(1, 10) < 5)
			{
				bs->randomNav = 1;
			}
			else
			{
				bs->randomNav = 0;
			}

			bs->randomNavTime = level.time + Q_irand(5000, 15000);
		}
	}

	if (bs->randomNav && !bot_badly_hurt(bs))
	{
		//stop looking for items and/or camping on them (bot_selfPreserve: not while badly hurt)
		return -1;
	}

	while (i < gWPNum)
	{
		if (gWPArray[i] &&
			gWPArray[i]->inuse &&
			gWPArray[i]->flags & WPFLAG_GOALPOINT &&
			gWPArray[i]->weight + bot_goal_hurt_bonus(bs, gWPArray[i]) > highestweight &&
			!bot_has_associated(bs, gWPArray[i]))
		{
			const int traildist = total_trail_distance(bs->wpCurrent->index, i);

			if (traildist != -1)
			{
				int dist_to_weight = traildist / 10000;
				dist_to_weight = (int)(gWPArray[i]->weight + bot_goal_hurt_bonus(bs, gWPArray[i])) - dist_to_weight;

				if (dist_to_weight > highestweight)
				{
					highestweight = dist_to_weight;
					desiredindex = i;
				}
			}
		}

		i++;
	}

	return desiredindex;
}

//go through the list of possible priorities for navigating
//and work out the best destination point.
static void get_ideal_destination(bot_state_t* bs)
{
	int temp_int = 0, idleWP = 0;
	float dist_change = 0.0f, plus_len = 0.0f, minus_len = 0.0f;
	vec3_t usethisvec = { 0 }, a = { 0 };
	gentity_t* badthing = NULL;

#ifdef _DEBUG
	trap->Cvar_Update(&bot_nogoals);

	if (bot_nogoals.integer)
	{
		return;
	}
#endif

	if (!bs->wpCurrent)
	{
		return;
	}

	if (level.time - bs->escapeDirTime > 4000)
	{
		badthing = get_nearest_bad_thing(bs);
	}
	else
	{
		badthing = NULL;
	}

	if (badthing && badthing->inuse &&
		badthing->health > 0 && badthing->takedamage)
	{
		bs->dangerousObject = badthing;
	}
	else
	{
		bs->dangerousObject = NULL;
	}

	if (!badthing && bs->wpDestIgnoreTime > level.time)
	{
		return;
	}

	if (!badthing && bs->dontGoBack > level.time)
	{
		if (bs->wpDestination)
		{
			bs->wpStoreDest = bs->wpDestination;
		}
		bs->wpDestination = NULL;
		return;
	}
	if (!badthing && bs->wpStoreDest)
	{
		//after we finish running away, switch back to our original destination
		bs->wpDestination = bs->wpStoreDest;
		bs->wpStoreDest = NULL;
	}

	if (badthing && bs->wpCamping)
	{
		bs->wpCamping = NULL;
	}

	if (bs->wpCamping)
	{
		bs->wpDestination = bs->wpCamping;
		return;
	}

	if (!badthing && ctf_takes_priority(bs))
	{
		if (bs->ctfState)
		{
			bs->runningToEscapeThreat = 1;
		}
		return;
	}
	if (!badthing && siege_takes_priority(bs))
	{
		if (bs->siegeState)
		{
			bs->runningToEscapeThreat = 1;
		}
		return;
	}
	if (!badthing && jm_takes_priority(bs))
	{
		bs->runningToEscapeThreat = 1;
	}

	if (badthing)
	{
		bs->runningLikeASissy = level.time + 100;

		if (bs->wpDestination)
		{
			bs->wpStoreDest = bs->wpDestination;
		}
		bs->wpDestination = NULL;

		if (bs->wpDirection)
		{
			temp_int = bs->wpCurrent->index + 1;
		}
		else
		{
			temp_int = bs->wpCurrent->index - 1;
		}

		if (temp_int >= 0 && temp_int < gWPNum && gWPArray[temp_int] && gWPArray[temp_int]->inuse
			&& bs->escapeDirTime < level.time)
		{
			VectorSubtract(badthing->s.pos.trBase, bs->wpCurrent->origin, a);
			plus_len = VectorLength(a);
			VectorSubtract(badthing->s.pos.trBase, gWPArray[temp_int]->origin, a);
			minus_len = VectorLength(a);

			if (plus_len < minus_len)
			{
				if (bs->wpDirection)
				{
					bs->wpDirection = 0;
				}
				else
				{
					bs->wpDirection = 1;
				}

				bs->wpCurrent = gWPArray[temp_int];

				bs->escapeDirTime = level.time + Q_irand(500, 1000);
			}
		}
		return;
	}

	dist_change = 0; //keep the compiler from complaining

	temp_int = bot_get_weapon_range(bs);

	if (temp_int == BWEAPONRANGE_MELEE)
	{
		dist_change = 1;
	}
	else if (temp_int == BWEAPONRANGE_SABER)
	{
		dist_change = 1;
	}
	else if (temp_int == BWEAPONRANGE_MID)
	{
		dist_change = 128;
	}
	else if (temp_int == BWEAPONRANGE_LONG)
	{
		dist_change = 300;
	}

	if (bs->revengeEnemy && bs->revengeEnemy->health > 0 &&
		bs->revengeEnemy->client && bs->revengeEnemy->client->pers.connected == CON_CONNECTED)
	{
		//if we hate someone, always try to get to them
		if (bs->wpDestSwitchTime < level.time)
		{
			if (bs->revengeEnemy->client)
			{
				VectorCopy(bs->revengeEnemy->client->ps.origin, usethisvec);
			}
			else
			{
				VectorCopy(bs->revengeEnemy->s.origin, usethisvec);
			}

			temp_int = get_nearest_visible_wp(usethisvec, 0);

			if (temp_int != -1 && total_trail_distance(bs->wpCurrent->index, temp_int) != -1)
			{
				bs->wpDestination = gWPArray[temp_int];
				bs->wpDestSwitchTime = level.time + Q_irand(5000, 10000);
			}
		}
	}
	else if (bs->squadLeader && bs->squadLeader->health > 0 &&
		bs->squadLeader->client && bs->squadLeader->client->pers.connected == CON_CONNECTED)
	{
		if (bs->wpDestSwitchTime < level.time)
		{
			if (bs->squadLeader->client)
			{
				VectorCopy(bs->squadLeader->client->ps.origin, usethisvec);
			}
			else
			{
				VectorCopy(bs->squadLeader->s.origin, usethisvec);
			}

			temp_int = get_nearest_visible_wp(usethisvec, 0);

			if (temp_int != -1 && total_trail_distance(bs->wpCurrent->index, temp_int) != -1)
			{
				bs->wpDestination = gWPArray[temp_int];
				bs->wpDestSwitchTime = level.time + Q_irand(5000, 10000);
			}
		}
	}
	else if (bs->currentEnemy)
	{
		if (bs->currentEnemy->client)
		{
			VectorCopy(bs->currentEnemy->client->ps.origin, usethisvec);
		}
		else
		{
			VectorCopy(bs->currentEnemy->s.origin, usethisvec);
		}

		const int b_chicken = bot_is_a_chicken_wuss(bs);
		bs->runningToEscapeThreat = b_chicken;

		if (bs->frame_Enemy_Len < dist_change || b_chicken && b_chicken != 2)
		{
			const int c_wp_index = bs->wpCurrent->index;

			if (bs->frame_Enemy_Len > 400)
			{
				//good distance away, start running toward a good place for an item or powerup or whatever
				idleWP = get_best_idle_goal(bs);

				if (idleWP != -1 && gWPArray[idleWP] && gWPArray[idleWP]->inuse)
				{
					bs->wpDestination = gWPArray[idleWP];
				}
			}
			else if (c_wp_index > 0 && c_wp_index + 1 < gWPNum &&
				gWPArray[c_wp_index - 1] && gWPArray[c_wp_index - 1]->inuse &&
				gWPArray[c_wp_index + 1] && gWPArray[c_wp_index + 1]->inuse)
			{
				VectorSubtract(gWPArray[c_wp_index + 1]->origin, usethisvec, a);
				plus_len = VectorLength(a);
				VectorSubtract(gWPArray[c_wp_index - 1]->origin, usethisvec, a);
				minus_len = VectorLength(a);

				if (bot_selfPreserve.integer && b_chicken)
				{// bot_selfPreserve (2026-11-22): running from the enemy, prefer the neighbour waypoint he can't see (cover)
					trace_t tr_plus = { 0 }, tr_minus = { 0 };
					trap->Trace(&tr_plus, usethisvec, NULL, NULL, gWPArray[c_wp_index + 1]->origin, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);
					trap->Trace(&tr_minus, usethisvec, NULL, NULL, gWPArray[c_wp_index - 1]->origin, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);
					if (tr_plus.fraction < 1.0f && tr_minus.fraction >= 1.0f)
					{
						minus_len = 0; // only the + one is out of his sight
					}
					else if (tr_minus.fraction < 1.0f && tr_plus.fraction >= 1.0f)
					{
						plus_len = 0; // only the - one is out of his sight
						minus_len = 1;
					}
				}

				if (minus_len > plus_len)
				{
					bs->wpDestination = gWPArray[c_wp_index - 1];
				}
				else
				{
					bs->wpDestination = gWPArray[c_wp_index + 1];
				}
			}
		}
		else if (b_chicken != 2 && bs->wpDestSwitchTime < level.time)
		{
			temp_int = get_nearest_visible_wp(usethisvec, 0);

			if (temp_int != -1 && total_trail_distance(bs->wpCurrent->index, temp_int) != -1)
			{
				bs->wpDestination = gWPArray[temp_int];

				if (level.gametype == GT_SINGLE_PLAYER)
				{
					//be more aggressive
					bs->wpDestSwitchTime = level.time + Q_irand(300, 1000);
				}
				else
				{
					bs->wpDestSwitchTime = level.time + Q_irand(1000, 5000);
				}
			}
		}
	}

	if (!bs->wpDestination && bs->wpDestSwitchTime < level.time)
	{
		//trap->Print("I need something to do\n");
		idleWP = get_best_idle_goal(bs);

		if (idleWP != -1 && gWPArray[idleWP] && gWPArray[idleWP]->inuse)
		{
			bs->wpDestination = gWPArray[idleWP];
		}
	}
}

//commander CTF AI - tell other bots in the so-called
//"squad" what to do.
static void commander_bot_ctfai(const bot_state_t* bs)
{
	// CTF (2026-11-26): counts only real team members, and splits attack / defence over the whole team
	// (after OJP's TABBot DetermineCTFGoal): about half defend, more when we lead on captures, fewer when we
	// trail; bots already defending keep it so the roles do not flip about. Real players count as attackers.
	int i = 0;
	gentity_t* ent = NULL;
	int squadmates = 0;
	gentity_t* squad[MAX_CLIENTS + 1] = { 0 };
	qboolean defender[MAX_CLIENTS + 1] = { 0 };
	int guard_defend_priority = 0; //0 == defend, 1 == guard
	int attack_retrieve_priority = 0; //0 == retrieve, 1 == attack
	int my_flag = 0;
	int enemy_flag = 0;
	int enemy_has_our_flag = 0;
	int we_have_enemy_flag = 0;
	int num_on_my_team = 0;
	int num_attackers = 0;
	int outside_defenders = 0; // defenders on our team not in this squad (other squads)
	int want_defenders = 0;
	int assigned = 0;
	const team_t my_team = level.clients[bs->client].sess.sessionTeam;
	const team_t enemy_team = my_team == TEAM_RED ? TEAM_BLUE : TEAM_RED;

	if (my_team == TEAM_RED)
	{
		my_flag = PW_REDFLAG;
		enemy_flag = PW_BLUEFLAG;
	}
	else
	{
		my_flag = PW_BLUEFLAG;
		enemy_flag = PW_REDFLAG;
	}

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		ent = &g_entities[i];

		if (!bot_ctf_team_member(ent))
		{
			continue;
		}
		if (ent->client->ps.powerups[enemy_flag] && OnSameTeam(&g_entities[bs->client], ent))
		{
			we_have_enemy_flag = 1;
		}
		else if (ent->client->ps.powerups[my_flag] && !OnSameTeam(&g_entities[bs->client], ent))
		{
			enemy_has_our_flag = 1;
		}

		if (!OnSameTeam(&g_entities[bs->client], ent))
		{
			continue;
		}
		num_on_my_team++;

		if (botstates[i])
		{
			const bot_state_t* bst = botstates[i];

			if (bst->ctfState == CTFSTATE_ATTACKER || bst->ctfState == CTFSTATE_RETRIEVAL)
			{
				num_attackers++;
			}
			if (i != bs->client && !(bst->squadLeader && bst->squadLeader->s.number == bs->client)
				&& (bst->ctfState == CTFSTATE_DEFENDER || bst->ctfState == CTFSTATE_GUARDCARRIER))
			{
				outside_defenders++;
			}
		}
		else
		{
			//assume real players to be attackers in our logic
			num_attackers++;
		}
	}

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		ent = &g_entities[i];

		if (ent && ent->client && botstates[i] && botstates[i]->squadLeader && botstates[i]->squadLeader->s.number == bs
			->client && i != bs->client)
		{
			squad[squadmates] = ent;
			squadmates++;
		}
	}

	squad[squadmates] = &g_entities[bs->client];
	squadmates++;

	// how many of the team should defend
	if (num_on_my_team >= 2)
	{
		const int ours = level.teamScores[my_team];
		const int theirs = level.teamScores[enemy_team];

		want_defenders = num_on_my_team / 2;
		if (ours > theirs)
		{
			want_defenders = (num_on_my_team + 1) / 2; // ahead: hold what we have
		}
		else if (ours < theirs)
		{
			want_defenders = num_on_my_team / 3; // behind: push
		}
		if (want_defenders < 1)
		{
			want_defenders = 1;
		}
		if (want_defenders > num_on_my_team - 1)
		{
			want_defenders = num_on_my_team - 1; // someone always goes for their flag
		}
	}
	want_defenders -= outside_defenders;

	// who defends: first those who already do, then the rest in squad order (never a flag carrier)
	for (int pass = 0; pass < 2; pass++)
	{
		for (i = 0; i < squadmates && assigned < want_defenders; i++)
		{
			const bot_state_t* bst = squad[i] && squad[i]->client ? botstates[squad[i]->s.number] : NULL;

			if (!bst || defender[i] || bst->ctfState == CTFSTATE_GETFLAGHOME)
			{
				continue;
			}
			if (pass == 0 && bst->ctfState != CTFSTATE_DEFENDER && bst->ctfState != CTFSTATE_GUARDCARRIER)
			{
				continue;
			}
			defender[i] = qtrue;
			assigned++;
		}
	}

	if (enemy_has_our_flag && !we_have_enemy_flag)
	{
		//start off with an attacker instead of a retriever if we don't have the enemy flag yet so that they can't capture it first.
		//after that we focus on getting our flag back.
		attack_retrieve_priority = 1;
	}

	for (i = 0; i < squadmates; i++)
	{
		bot_state_t* bst = squad[i] && squad[i]->client ? botstates[squad[i]->s.number] : NULL;

		if (!bst)
		{
			continue;
		}
		if (bst->ctfState != CTFSTATE_GETFLAGHOME)
		{
			//never tell a bot to stop trying to bring the flag to the base
			if (defender[i])
			{
				if (we_have_enemy_flag)
				{
					if (guard_defend_priority)
					{
						bst->ctfState = CTFSTATE_GUARDCARRIER;
						guard_defend_priority = 0;
					}
					else
					{
						bst->ctfState = CTFSTATE_DEFENDER;
						guard_defend_priority = 1;
					}
				}
				else
				{
					bst->ctfState = CTFSTATE_DEFENDER;
				}
			}
			else if (enemy_has_our_flag)
			{
				if (attack_retrieve_priority)
				{
					bst->ctfState = CTFSTATE_ATTACKER;
					attack_retrieve_priority = 0;
				}
				else
				{
					bst->ctfState = CTFSTATE_RETRIEVAL;
					attack_retrieve_priority = 1;
				}
			}
			else
			{
				bst->ctfState = CTFSTATE_ATTACKER;
			}
		}
		else if ((num_on_my_team < 2 || !num_attackers) && enemy_has_our_flag)
		{
			//I'm the only one on my team who will attack and the enemy has my flag, I have to go after him
			bst->ctfState = CTFSTATE_RETRIEVAL;
		}
	}
}

//similar to ctf ai, for siege
static void commander_bot_siege_ai(const bot_state_t* bs)
{
	int i = 0;
	int squadmates = 0;
	int commanded = 0;
	int teammates = 0;
	gentity_t* squad[MAX_CLIENTS] = { 0 };
	bot_state_t* bst = NULL;

	while (i < MAX_CLIENTS)
	{
		gentity_t* ent = &g_entities[i];

		if (ent && ent->client && OnSameTeam(&g_entities[bs->client], ent) && botstates[ent->s.number])
		{
			bst = botstates[ent->s.number];

			if (bst && !bst->isSquadLeader && !bst->state_Forced)
			{
				squad[squadmates] = ent;
				squadmates++;
			}
			else if (bst && !bst->isSquadLeader && bst->state_Forced)
			{
				//count them as commanded
				commanded++;
			}
		}

		if (ent && ent->client && OnSameTeam(&g_entities[bs->client], ent))
		{
			teammates++;
		}

		i++;
	}

	if (!squadmates)
	{
		return;
	}

	//tell squad mates to do what I'm doing, up to half of team, let the other half make their own decisions
	i = 0;

	while (i < squadmates && squad[i])
	{
		bst = botstates[squad[i]->s.number];

		if (commanded > teammates / 2)
		{
			break;
		}

		if (bst)
		{
			bst->state_Forced = bs->siegeState;
			bst->siegeState = bs->siegeState;
			commanded++;
		}

		i++;
	}
}

//teamplay ffa squad ai
static void bot_do_teamplay_ai(bot_state_t* bs)
{
	if (bs->state_Forced)
	{
		bs->teamplayState = bs->state_Forced;
	}

	if (bs->teamplayState == TEAMPLAYSTATE_REGROUP)
	{
		//force to find a new leader
		bs->squadLeader = NULL;
		bs->isSquadLeader = 0;
	}
}

//like ctf and siege commander ai, instruct the squad
static void commander_bot_teamplay_ai(bot_state_t* bs)
{
	int i = 0;
	int squadmates = 0;
	int teammates = 0;
	int teammate_indanger = -1;
	int teammate_helped = 0;
	int foundsquadleader = 0;
	int worsthealth = 50;
	gentity_t* squad[MAX_CLIENTS] = { 0 };
	bot_state_t* bst = NULL;

	while (i < MAX_CLIENTS)
	{
		gentity_t* ent = &g_entities[i];

		if (ent && ent->client && OnSameTeam(&g_entities[bs->client], ent) && botstates[ent->s.number])
		{
			bst = botstates[ent->s.number];

			if (foundsquadleader && bst && bst->isSquadLeader)
			{
				//never more than one squad leader
				bst->isSquadLeader = 0;
			}

			if (bst && !bst->isSquadLeader)
			{
				squad[squadmates] = ent;
				squadmates++;
			}
			else if (bst)
			{
				foundsquadleader = 1;
			}
		}

		if (ent && ent->client && OnSameTeam(&g_entities[bs->client], ent))
		{
			teammates++;

			if (ent->health < worsthealth && ent->health > 0 && i != bs->client
				&& !(ent->client->ps.eFlags & EF_DEAD))
			{
				teammate_indanger = ent->s.number;
				worsthealth = ent->health;
			}
		}

		i++;
	}

	if (!squadmates)
	{
		return;
	}

	i = 0;

	while (i < squadmates && squad[i])
	{
		bst = botstates[squad[i]->s.number];

		if (bst && !bst->state_Forced)
		{
			//only order if this guy is not being ordered directly by the real player team leader
			if (teammate_indanger >= 0 && !teammate_helped && squad[i]->s.number != teammate_indanger)
			{
				//send someone out to help whoever needs help most at the moment
				bst->teamplayState = TEAMPLAYSTATE_ASSISTING;
				bst->squadLeader = &g_entities[teammate_indanger];
				teammate_helped = 1;
			}
			else if ((teammate_indanger == -1 || teammate_helped) && bst->teamplayState == TEAMPLAYSTATE_ASSISTING)
			{
				//no teammates need help badly, but this guy is trying to help them anyway, so stop
				bst->teamplayState = TEAMPLAYSTATE_FOLLOWING;
				bst->squadLeader = &g_entities[bs->client];
			}

			if (bs->squadRegroupInterval < level.time && Q_irand(1, 10) < 5)
			{
				//every so often tell the squad to regroup for the sake of variation
				if (bst->teamplayState == TEAMPLAYSTATE_FOLLOWING)
				{
					bst->teamplayState = TEAMPLAYSTATE_REGROUP;
				}

				bs->isSquadLeader = 0;
				bs->squadCannotLead = level.time + 500;
				bs->squadRegroupInterval = level.time + Q_irand(45000, 65000);
			}
		}

		i++;
	}
}

//pick which commander ai to use based on gametype
static void commander_bot_ai(bot_state_t* bs)
{
	if (level.gametype == GT_CTF || level.gametype == GT_CTY)
	{
		commander_bot_ctfai(bs);
	}
	else if (level.gametype == GT_SIEGE)
	{
		commander_bot_siege_ai(bs);
	}
	else if (level.gametype == GT_TEAM)
	{
		commander_bot_teamplay_ai(bs);
	}
}

/*
===========================
Bot_SameGroundLevel

Determines whether the bot and its enemy are effectively on the
same ground level, using both:

1. Ground trace height comparison (handles slopes, uneven floors)
2. Vertical separation comparison (prevents mirror-jumping)

This helper is used by all melee/saber combat handlers.

Returns qtrue if the bot should treat the enemy as being on the
same ground level.
===========================
*/
static qboolean Bot_SameGroundLevel(bot_state_t* bs, const vec3_t enemyPos)
{
	if (!bs)
	{
		return qfalse;
	}

	// -----------------------------------------
	// CONSTANTS (tunable)
	// -----------------------------------------
	const float groundTolerance = 32.0f;  // uneven floors, slopes, brushwork
	const float verticalTolerance = 64.0f;  // how high enemy can hop before bot reacts

	// -----------------------------------------
	// TRACE SETUP
	// -----------------------------------------
	vec3_t mins = { -15.0f, -15.0f, -24.0f };
	vec3_t maxs = { 15.0f,  15.0f,  32.0f };
	vec3_t downvec = { 0 };
	trace_t tr = { 0 };

	// -----------------------------------------
	// GROUND TRACE: ENEMY
	// -----------------------------------------
	VectorCopy(enemyPos, downvec);
	downvec[2] -= 4096.0f;

	trap->Trace(&tr, enemyPos, mins, maxs, downvec, -1, MASK_SOLID, qfalse, 0, 0);
	const int en_down = (int)tr.endpos[2];

	// -----------------------------------------
	// GROUND TRACE: BOT
	// -----------------------------------------
	VectorCopy(bs->origin, downvec);
	downvec[2] -= 4096.0f;

	trap->Trace(&tr, bs->origin, mins, maxs, downvec, -1, MASK_SOLID, qfalse, 0, 0);
	const int me_down = (int)tr.endpos[2];

	// -----------------------------------------
	// MIDPOINT TRACE
	// -----------------------------------------
	vec3_t a = { 0 }, fwd = { 0 }, midorg = { 0 };

	VectorSubtract(enemyPos, bs->origin, a);
	if (VectorLength(a) < 0.001f)
	{
		VectorSet(a, 1.0f, 0.0f, 0.0f);
	}

	vectoangles(a, a);
	AngleVectors(a, fwd, NULL, NULL);

	VectorMA(bs->origin, bs->frame_Enemy_Len * 0.5f, fwd, midorg);

	VectorCopy(midorg, downvec);
	downvec[2] -= 4096.0f;

	trap->Trace(&tr, midorg, mins, maxs, downvec, -1, MASK_SOLID, qfalse, 0, 0);
	const int mid_down = (int)tr.endpos[2];

	// -----------------------------------------
	// VERTICAL SEPARATION CHECK
	// -----------------------------------------
	const float verticalDiff = fabsf(enemyPos[2] - bs->origin[2]);

	if (verticalDiff > verticalTolerance)
	{
		return qfalse; // enemy is too high → treat as different ground
	}

	// -----------------------------------------
	// GROUND HEIGHT COMPARISON
	// -----------------------------------------
	if (fabsf((float)me_down - (float)en_down) <= groundTolerance &&
		fabsf((float)en_down - (float)mid_down) <= groundTolerance)
	{
		return qtrue;
	}

	return qfalse;
}

// ---------------------------------------------------------
// CLOSE‑RANGE MELEE COMBAT HANDLING
// ---------------------------------------------------------
static void JediDirectionalDashDodge(bot_state_t* bs, const vec3_t enemyPos);

// ---------------------------------------------------------
// Bots' 2 dash rule (as the players' Dash_Count): 2 dashes (evade dashes and dash attacks alike), then no dash until
// the cooldown (5-10 s) is over. The counter was reset before every dash (the cooldown time was 0, so "expired"),
// so bots dashed without limit (Jace 2026-10-29)
// ---------------------------------------------------------
// Dash spacing (g_saberAITactics, 2026-11-10): two dashes at least 1.5 - 2.5 s apart, so a bot can't dash in and
// straight back out (the dash-in and the kata dash-out could come on the same or the next frame). By client number;
// a time left from an earlier map (more than 2.5 s ahead) is ignored.
static int s_botDashGap[MAX_CLIENTS];

static qboolean Bot_CanDash(bot_state_t* bs)
{
	if (g_saberAITactics.integer && bs->client >= 0 && bs->client < MAX_CLIENTS
		&& s_botDashGap[bs->client] > level.time && s_botDashGap[bs->client] - level.time <= 2500)
	{
		return qfalse; // too soon after the last dash
	}
	if (bs->DashOutTime > level.time)
	{
		return qfalse; // cooling down
	}
	if (bs->DashOutTime)
	{
		// the cooldown is over: 2 more dashes
		bs->DashOutTime = 0;
		bs->Dash_BOT_Count = 0;
	}
	return bs->Dash_BOT_Count < 2 ? qtrue : qfalse;
}

static void Bot_CountDash(bot_state_t* bs)
{
	if (bs->client >= 0 && bs->client < MAX_CLIENTS)
	{
		s_botDashGap[bs->client] = level.time + Q_irand(1500, 2500);
	}
	bs->Dash_BOT_Count++;
	if (bs->Dash_BOT_Count >= 2)
	{
		// the second dash: the cooldown starts
		bs->DashOutTime = level.time + Q_irand(5000, 10000);
	}
}
static void BotStartBackOff(bot_state_t* bs);
static qboolean BotEnemyInKata(const playerState_t* ps);
static void melee_combat_handling(bot_state_t* bs)
{
	if (!bs || !bs->currentEnemy)
	{
		return;
	}

	// -------------------------------------------------
	// GET ENEMY POSITION
	// -------------------------------------------------
	vec3_t enemyPos = { 0.0f, 0.0f, 0.0f };

	if (bs->currentEnemy->client)
	{
		VectorCopy(bs->currentEnemy->client->ps.origin, enemyPos);
	}
	else
	{
		VectorCopy(bs->currentEnemy->s.origin, enemyPos);
	}

	// -------------------------------------------------
	// STRAFE DIRECTION TIMER
	// -------------------------------------------------
	if (bs->meleeStrafeTime < level.time)
	{
		bs->meleeStrafeDir = (bs->meleeStrafeDir ? qfalse : qtrue);
		bs->meleeStrafeTime = level.time + Q_irand(500, 1800);
	}

	qboolean forceOnlyDark = (g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER);
	qboolean forceOnlyLight = (g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER);

	// -------------------------------------------------
	// EARLY-FRAME KATA REACTION (IMMEDIATE RETREAT)
	// -------------------------------------------------
	if (bs->currentEnemy &&
		bs->currentEnemy->client &&
		bs->currentEnemy->s.number < MAX_CLIENTS)
	{
		playerState_t* ps = &bs->currentEnemy->client->ps;

		const qboolean enemyInKata = BotEnemyInKata(ps);

		if ((forceOnlyDark || forceOnlyLight) &&
			enemyInKata == qtrue &&
			PM_InKnockDown(&bs->cur_ps) == qfalse)
		{
			// -----------------------------------------
			// The 2 dash rule (Bot_CanDash): 2 dashes, then the cooldown → NO DASH, back off
			// -----------------------------------------
			if (Bot_CanDash(bs) &&
				bs->cur_ps.fd.forcePower >= 50)
			{
				bs->cur_ps.fd.forcePower -= 35;
				g_entities[bs->client].client->ps.fd.forcePower -= 35; // cur_ps is a copy
				JediDirectionalDashDodge(bs, enemyPos);
				Bot_CountDash(bs);
				return;
			}
			else
			{
				BotStartBackOff(bs);
				return;
			}
		}
	}
	// -------------------------------------------------
	// SAME GROUND CHECK (UNIFIED HELPER)
	// -------------------------------------------------
	const qboolean sameGround = Bot_SameGroundLevel(bs, enemyPos);

	if (sameGround == qtrue)
	{
		// Melee bots simply close distance
		VectorCopy(enemyPos, bs->goalPosition);
	}

	// -------------------------------------------------
	// BUILD MOVEMENT VECTOR
	// -------------------------------------------------
	vec3_t moveDir = { 0 };
	VectorSubtract(bs->goalPosition, bs->origin, moveDir);
	moveDir[2] = 0.0f;

	if (VectorNormalize(moveDir) > 0.001f)
	{
		// Always drive movement → prevents botlib jumping
		trap->EA_Move(bs->client, moveDir, 5000);
	}

	// -------------------------------------------------
	// HARD BLOCK: NO JUMPING IN MELEE
	// -------------------------------------------------
	// Do NOT call EA_Jump here.
	// This prevents the botlib “unstick jump” from firing.
}

void adjustfor_strafe(const bot_state_t* bs, vec3_t moveDir)
{
	vec3_t right = { 0 };

	if (!bs->meleeStrafeDir || bs->meleeStrafeTime < level.time)
	{
		//no strafe
		return;
	}

	AngleVectors(g_entities[bs->client].client->ps.viewangles, NULL, right, NULL);

	//flaten up/down
	right[2] = 0;

	if (bs->meleeStrafeDir == 2)
	{
		//strafing left
		VectorScale(right, -1, right);
	}

	//We assume that moveDir has been normalized before this function.
	VectorAdd(moveDir, right, moveDir);
	VectorNormalize(moveDir);
}

static void movefor_attack_quad(const bot_state_t* bs, vec3_t moveDir, const int Quad)
{
	//set the moveDir to set our attack direction to be towards this Quad.
	vec3_t forward = { 0 }, right = { 0 };

	AngleVectors(bs->viewangles, forward, right, NULL);

	switch (Quad)
	{
	case Q_B: //down strike.
		VectorCopy(forward, moveDir);
		break;
	case Q_BR: //down right strike
		VectorAdd(forward, right, moveDir);
		VectorNormalize(moveDir);
		break;
	case Q_R: //right strike
		VectorCopy(right, moveDir);
		break;
	case Q_TR: //up right strike
		VectorScale(forward, -1, forward);
		VectorAdd(forward, right, moveDir);
		VectorNormalize(moveDir);
		break;
	case Q_T: //up strike
		VectorScale(forward, -1, forward);
		VectorCopy(forward, moveDir);
		break;
	case Q_TL: //up left strike
		VectorScale(forward, -1, forward);
		VectorScale(right, -1, right);
		VectorAdd(forward, right, moveDir);
		VectorNormalize(moveDir);
		break;
	case Q_L: //left strike
		VectorScale(right, -1, right);
		VectorCopy(right, moveDir);
		break;
	case Q_BL: //down left strike.
		VectorScale(right, -1, right);
		VectorAdd(forward, right, moveDir);
		VectorNormalize(moveDir);
		break;
	default:
		break;
	}
}

static qboolean bot_behave_check_backstab(bot_state_t* bs)
{
	// ------------------------------------------------------------------
	// Only saber users can perform backstabs.
	// ------------------------------------------------------------------
	if (bs->cur_ps.weapon != WP_SABER)
	{
		return qfalse;
	}

	vec3_t forward = { 0 };
	vec3_t cur_org = { 0 };
	vec3_t back_org = { 0 };
	vec3_t moveDir = { 0 };
	trace_t tr = { 0 };

	// Bot eye position
	VectorCopy(bs->cur_ps.origin, cur_org);
	cur_org[2] += 24.0f;

	// Forward direction
	AngleVectors(bs->cur_ps.viewangles, forward, NULL, NULL);

	// Trace 64 units behind the bot
	VectorMA(cur_org, -64.0f, forward, back_org);

	trap->Trace(&tr,
		cur_org,
		NULL,
		NULL,
		back_org,
		bs->client,
		MASK_SHOT,
		0,
		0,
		0);

	// Validate trace hit
	if (tr.entityNum < 0 || tr.entityNum > ENTITYNUM_MAX_NORMAL)
	{
		return qfalse;
	}

	const gentity_t* enemy = &g_entities[tr.entityNum];

	// ------------------------------------------------------------------
	// Validate enemy entity
	// ------------------------------------------------------------------
	if (enemy == NULL)
	{
		return qfalse;
	}

	if ((enemy->s.eType != ET_PLAYER) && (enemy->s.eType != ET_NPC))
	{
		return qfalse;
	}

	if (enemy->client == NULL)
	{
		return qfalse;
	}

	if (enemy->health < 1)
	{
		return qfalse;
	}

	if ((enemy->client->ps.eFlags & EF_DEAD) != 0)
	{
		return qfalse;
	}

	// Don’t attack teammates
	if (OnSameTeam(&g_entities[bs->client], enemy) == qtrue)
	{
		return qfalse;
	}

	// ------------------------------------------------------------------
	// Execute backstab movement
	// ------------------------------------------------------------------
	VectorCopy(bs->cur_ps.origin, cur_org);
	VectorMA(cur_org, -64.0f, forward, back_org);

	VectorSubtract(cur_org, bs->origin, moveDir);

	// Keep movement horizontal
	moveDir[2] = 0.0f;

	VectorNormalize(moveDir);

	// Adjust for strafing behaviour
	adjustfor_strafe(bs, moveDir);

	// Trace movement path
	trace_move(bs, moveDir, tr.entityNum);

	// Perform backstab attack
	trap->EA_Move(bs->client, moveDir, 5000);
	trap->EA_Attack(bs->client);

	return qtrue;
}

// ------------------------------------------------------------------
// Smart kata decision: bots kata when enemy is weak or vulnerable
// ------------------------------------------------------------------
// Bots' kata (Jace 2026-11-05: two bots close up kata'd over and over): every kata ends with a cooldown of 8 - 15 s
// before the next (counted from the end of the kata: it is pushed back on every frame the bot is in one).
static int s_botNextKata[MAX_CLIENTS];
static qboolean Bot_KataReady(const bot_state_t* bs)
{
	const int c = bs->client;

	if (PM_SaberInKata(bs->cur_ps.saberMove))
	{
		s_botNextKata[c] = level.time + Q_irand(8000, 15000);
		return qfalse;
	}
	if (s_botNextKata[c] > level.time + 15000)
	{
		s_botNextKata[c] = 0; // left over from an earlier map
	}
	return s_botNextKata[c] <= level.time ? qtrue : qfalse;
}

// The direction of the bot's next saber swing (the move direction picks the swing's direction): it was picked at random
// on every frame the saber was idle, bouncing or returning, so the bot stepped a new way every frame - the jerking when
// two bots duel close up (Jace 2026-11-05). Now one direction is kept 0.4 - 0.8 s.
static int s_botAttackQuad[MAX_CLIENTS];
static int s_botAttackQuadTime[MAX_CLIENTS];
static int Bot_HeldAttackQuad(const bot_state_t* bs)
{
	const int c = bs->client;

	if (s_botAttackQuadTime[c] < level.time || s_botAttackQuadTime[c] > level.time + 2000)
	{
		s_botAttackQuad[c] = Q_irand(Q_BR, Q_B);
		s_botAttackQuadTime[c] = level.time + Q_irand(400, 800);
	}
	return s_botAttackQuad[c];
}

static qboolean bot_behave_check_use_kata(bot_state_t* bs)
{
	// Must be using a saber, and no kata cooldown running
	if (bs->cur_ps.weapon != WP_SABER || !Bot_KataReady(bs))
	{
		return qfalse;
	}

	// BOT SMASHDOWN COOLDOWN CHECK
	// If bot is still in smashdown cooldown, do NOT allow smashdown.
	// Bot may still do normal kata.
	const qboolean smashdownCooling =
		(bs->SmashdownTryTime > level.time) ? qtrue : qfalse;

	vec3_t forward = { 0 }, cur_org = { 0 }, end_org = { 0 };
	trace_t tr = { 0 };

	// Bot eye position
	VectorCopy(bs->cur_ps.origin, cur_org);
	cur_org[2] += 24.0f;

	// Forward direction
	AngleVectors(bs->cur_ps.viewangles, forward, NULL, NULL);

	// Trace 64 units forward
	VectorMA(cur_org, 64.0f, forward, end_org);

	trap->Trace(
		&tr,
		cur_org,
		NULL,
		NULL,
		end_org,
		bs->client,
		MASK_SHOT,
		0, 0, 0);

	gentity_t* enemy = NULL;

	if (tr.entityNum >= 0 && tr.entityNum <= ENTITYNUM_MAX_NORMAL)
	{
		enemy = &g_entities[tr.entityNum];
	}
	else if (bs->currentEnemy && bs->currentEnemy->client)
	{
		// Nobody right in front: the current enemy a bit further away, in smashdown reach (a kata can't reach him
		// there, PM_CanDoSmashdown turns the kata into a smashdown), in front, roughly level and in sight
		vec3_t diff = { 0 };
		VectorSubtract(bs->currentEnemy->r.currentOrigin, bs->cur_ps.origin, diff);
		const float dz = diff[2];
		diff[2] = 0.0f;
		const float dist = VectorNormalize(diff);
		vec3_t flat_fwd = { 0 };
		VectorSet(flat_fwd, forward[0], forward[1], 0.0f);
		VectorNormalize(flat_fwd);
		// beyond kata reach it is only worth it as a smashdown, so not while that cools down
		if (dist <= PM_SMASHDOWN_REACH && fabs(dz) <= 72.0f && DotProduct(flat_fwd, diff) >= 0.7f
			&& (dist <= PM_KATA_REACH || !smashdownCooling))
		{
			trace_t sight = { 0 };
			trap->Trace(&sight, cur_org, NULL, NULL, bs->currentEnemy->r.currentOrigin, bs->client, MASK_SOLID,
				0, 0, 0);
			if (sight.fraction >= 1.0f || sight.entityNum == bs->currentEnemy->s.number)
			{
				enemy = bs->currentEnemy;
			}
		}
	}

	if (!enemy)
	{
		return qfalse;
	}

	// Validate enemy
	if (!enemy ||
		(enemy->s.eType != ET_PLAYER && enemy->s.eType != ET_NPC) ||
		!enemy->client ||
		enemy->health < 1 ||
		(enemy->client->ps.eFlags & EF_DEAD))
	{
		return qfalse;
	}

	// Don’t attack teammates
	if (OnSameTeam(&g_entities[bs->client], enemy))
	{
		return qfalse;
	}

	// ------------------------------------------------------------------
	// SMART KATA CONDITIONS
	// ------------------------------------------------------------------

	const int enemyHealth = enemy->health;
	const int enemyMishap = enemy->client->ps.saberFatigueChainCount;

	qboolean shouldKata = qfalse;

	// Enemy is weak
	if (enemyHealth <= 30)
	{
		shouldKata = qtrue;
	}

	// Enemy is highly fatigued / vulnerable
	if (enemyMishap >= MISHAPLEVEL_ELEVEN)
	{
		shouldKata = qtrue;
	}

	// Add a small random chance so bots don't kata every frame
	if (shouldKata && Q_irand(0, 4) == 0) // 20% chance
	{
		// Bot tries kata
		trap->EA_Attack(bs->client);
		trap->EA_Alt_Attack(bs->client);

		// Check what kata actually happened
		if (PM_SaberInSmashdown(bs->cur_ps.saberMove))
		{
			// If bot is allowed to smashdown
			if (smashdownCooling == qfalse)
			{
				// Count smashdown
				bs->SmashdownTryCount++;

				// Set cooldown (30 seconds)
				bs->SmashdownTryTime = level.time + 30000;
			}
			else
			{
				// Bot is in cooldown → force normal kata instead
				// We simply do nothing here; PM_KataAnimationStyle will
				// fall back to normal kata because smashdown is blocked.
			}
		}

		return qtrue;
	}

	return qfalse;
}

static qboolean bot_behave_check_use_crouch_attack(bot_state_t* bs)
{
	// ------------------------------------------------------------------
	// Only saber users can perform crouch attacks.
	// ------------------------------------------------------------------
	if (bs->cur_ps.weapon != WP_SABER)
	{
		return qfalse;
	}

	vec3_t forward = { 0 };
	vec3_t cur_org = { 0 };
	vec3_t end_org = { 0 };
	vec3_t moveDir = { 0 };
	trace_t tr = { 0 };

	// Bot eye position
	VectorCopy(bs->cur_ps.origin, cur_org);
	cur_org[2] += 24.0f;

	// Forward direction
	AngleVectors(bs->cur_ps.viewangles, forward, NULL, NULL);

	// Trace 64 units forward
	VectorMA(cur_org, 64.0f, forward, end_org);

	trap->Trace(&tr,
		cur_org,
		NULL,
		NULL,
		end_org,
		bs->client,
		MASK_SHOT,
		0,
		0,
		0);

	// Validate trace hit
	if (tr.entityNum < 0 || tr.entityNum > ENTITYNUM_MAX_NORMAL)
	{
		return qfalse;
	}

	const gentity_t* enemy = &g_entities[tr.entityNum];

	// ------------------------------------------------------------------
	// Validate enemy entity
	// ------------------------------------------------------------------
	if (enemy == NULL ||
		(enemy->s.eType != ET_PLAYER && enemy->s.eType != ET_NPC) ||
		enemy->client == NULL ||
		enemy->health < 1 ||
		(enemy->client->ps.eFlags & EF_DEAD))
	{
		return qfalse;
	}

	// Don’t attack teammates
	if (OnSameTeam(&g_entities[bs->client], enemy) == qtrue)
	{
		return qfalse;
	}

	// ------------------------------------------------------------------
	// Randomization to prevent constant crouch‑attack spam.
	// Behaviour preserved: same probability, but using Q_irand.
	// ------------------------------------------------------------------
	if (Q_irand(0, 200) > 10)
	{
		return qfalse;
	}

	// ------------------------------------------------------------------
	// Execute crouch‑attack movement
	// ------------------------------------------------------------------
	VectorCopy(bs->cur_ps.origin, cur_org);
	VectorMA(cur_org, 64.0f, forward, end_org);

	// Move direction from bot origin toward target
	VectorSubtract(cur_org, bs->origin, moveDir);

	// Keep movement horizontal
	moveDir[2] = 0.0f;

	VectorNormalize(moveDir);

	// Adjust for strafing behaviour
	adjustfor_strafe(bs, moveDir);

	// Trace movement path
	trace_move(bs, moveDir, tr.entityNum);

	// Perform crouch attack
	trap->EA_Crouch(bs->client);
	trap->EA_Move(bs->client, moveDir, 5000);
	trap->EA_Attack(bs->client);
	trap->EA_Alt_Attack(bs->client);

	return qtrue;
}

// 2026-11-15 (DH, item 368, g_saberAIStabDown 1): saber bots go in for the ground stab on a knocked-down enemy, as the
// saber NPCs do since item 367 (NPC_AI_Jedi.c Jedi_TryStabDownEnemy). A new knockdown is noticed after a reaction time
// by bot skill (1-2: 0.9 s, 3: 0.6 s, 4: 0.4 s, 5: 0.25 s, + 0-0.2 s); the bot walks straight at him and, within 64
// units and facing him, attacks with forward held and no sideways move (bot_update_input), which bg_saber.c turns into
// the stab (Jedi_StabDownWanted -> Bot_StabDownWanted skips the random quadrant attack). One try, then 1.5 - 2.5 s.
extern qboolean PM_InGetUp(const playerState_t* ps);

static int s_botStabDownGo[MAX_CLIENTS];
static int s_botStabDownSeen[MAX_CLIENTS];
static int s_botStabDownReact[MAX_CLIENTS];
static int s_botStabDownCooldown[MAX_CLIENTS];

qboolean Bot_StabDownWanted(const int client)
{
	if (!g_saberAIStabDown.integer || client < 0 || client >= MAX_CLIENTS)
	{
		return qfalse;
	}
	return s_botStabDownGo[client] > level.time ? qtrue : qfalse;
}

static qboolean Bot_EnemyLyingDown(const playerState_t* eps)
{
	switch (eps->legsAnim)
	{
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_RELEASED:
		return qtrue;
	default:
		return qfalse;
	}
}

static qboolean Bot_TryStabDown(bot_state_t* bs, const gentity_t* target)
{
	const int c = bs->client;
	const playerState_t* ps = &bs->cur_ps;
	const gentity_t* self = &g_entities[c];
	vec3_t to_enemy = { 0 }, fwd = { 0 }, yaw_angles = { 0 };
	float z_diff = 0, edge_dist = 0;
	int react = 0;

	// left over from an earlier map
	if (s_botStabDownGo[c] > level.time + 1000) s_botStabDownGo[c] = 0;
	if (s_botStabDownSeen[c] > level.time + 1000) s_botStabDownSeen[c] = 0;
	if (s_botStabDownReact[c] > level.time + 2000) s_botStabDownReact[c] = 0;
	if (s_botStabDownCooldown[c] > level.time + 5000) s_botStabDownCooldown[c] = 0;

	if (!g_saberAIStabDown.integer || !target || !target->client || target->health <= 0 || !self->client
		|| !Bot_EnemyLyingDown(&target->client->ps)
		|| ps->weapon != WP_SABER || ps->saberHolstered == 2 || ps->saberInFlight
		|| (self->client->saber[0].saberFlags & SFL_NO_STABDOWN)
		|| (self->client->saber[1].model[0] && (self->client->saber[1].saberFlags & SFL_NO_STABDOWN))
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| ps->saberLockTime > level.time)
	{
		s_botStabDownGo[c] = 0;
		return qfalse;
	}

	// he has to lie about on my level and not too far away
	z_diff = target->r.currentOrigin[2] - ps->origin[2];
	VectorSubtract(target->r.currentOrigin, ps->origin, to_enemy);
	to_enemy[2] = 0;
	edge_dist = VectorNormalize(to_enemy) - (self->r.maxs[0] + target->r.maxs[0]);

	if (z_diff > 20.0f || z_diff < -48.0f || edge_dist > 256.0f)
	{
		s_botStabDownGo[c] = 0;
		return qfalse;
	}

	// a new knockdown: react after a moment (seen runs out 0.3 s after he was last seen down)
	if (s_botStabDownSeen[c] <= level.time)
	{
		react = bs->settings.skill <= 2 ? 900 : bs->settings.skill <= 3 ? 600 : bs->settings.skill <= 4 ? 400 : 250;
		s_botStabDownReact[c] = level.time + react + Q_irand(0, 200);
	}
	s_botStabDownSeen[c] = level.time + 300;

	if (s_botStabDownReact[c] > level.time || s_botStabDownCooldown[c] > level.time)
	{
		return qfalse;
	}

	s_botStabDownGo[c] = level.time + 500;

	// straight at him (bot_update_input keeps it forward only)
	trap->EA_Move(c, to_enemy, 5000);

	VectorSet(yaw_angles, 0, bs->viewangles[YAW], 0);
	AngleVectors(yaw_angles, fwd, NULL, NULL);

	if (edge_dist <= 64.0f
		&& DotProduct(fwd, to_enemy) > 0.8f
		&& ps->weaponTime <= 0
		&& !PM_SaberInAttack(ps->saberMove)
		&& !PM_SaberInStart(ps->saberMove))
	{//in reach and facing him: stab down
		trap->EA_Attack(c);
		s_botStabDownCooldown[c] = level.time + Q_irand(1500, 2500);

		if (g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_GREEN"%s: enemy is down, stab down (%.0f away)\n", self->client->pers.netname, edge_dist);
		}
	}
	return qtrue;
}

// 2026-11-15 (DH, item 369, g_saberAIDFA 1): saber bots use the DFA jump attacks (overhead slash / flip slash / flip
// stab) at good moments, as the saber NPCs do (NPC_AI_Jedi.c Jedi_TryDFA): 16 - 112 units edge to edge, same level,
// clear path, and the enemy open (Jedi_DFAEnemyOpening: guard broken, staggered, swing bounced, low block points,
// worn out, back turned, recovering, no saber; never into his swing, never at a fresh blocker). A new opening is
// noticed after a reaction time by bot skill (1: 0.7 s .. 5: 0.25 s, + 0-0.15 s), then one roll by opening quality x
// bot skill; a failed roll waits 1.5 - 2.5 s, a DFA 4 - 12 s. The bot attacks with forward held and nothing else
// (bot_update_input) and bg_saber.c PM_NPCSmartDFAMove gives the DFA for its style.
extern qboolean PM_StaggerAnim(int anim);
extern qboolean PM_SaberInTransitionAny(int move);
extern qboolean PM_SaberInBrokenParry(int move);
extern qboolean Jedi_DFAStyle(const gentity_t* self); // NPC_AI_Jedi.c
extern int Jedi_DFAEnemyOpening(gentity_t* self, gentity_t* enemy, const char** why); // NPC_AI_Jedi.c
extern qboolean Jedi_DFAPathClear(gentity_t* self, const gentity_t* enemy); // NPC_AI_Jedi.c

static int s_botDFAGo[MAX_CLIENTS];
static int s_botDFASeen[MAX_CLIENTS];
static int s_botDFAReact[MAX_CLIENTS];
static int s_botDFAArmed[MAX_CLIENTS];
static int s_botDFARolled[MAX_CLIENTS];
static int s_botDFACooldown[MAX_CLIENTS];

qboolean Bot_DFAWanted(const int client)
{
	if (!g_saberAIDFA.integer || client < 0 || client >= MAX_CLIENTS)
	{
		return qfalse;
	}
	return s_botDFAGo[client] > level.time ? qtrue : qfalse;
}

static qboolean Bot_TryDFA(bot_state_t* bs, const gentity_t* target)
{
	const int c = bs->client;
	const playerState_t* ps = &bs->cur_ps;
	gentity_t* self = &g_entities[c];
	gentity_t* enemy = NULL;
	vec3_t to_enemy = { 0 }, fwd = { 0 }, yaw_angles = { 0 };
	float z_diff = 0, edge_dist = 0;
	const char* why = "";
	int opening = 0, skill = 0, chance = 0;
	static const int react_time[6] = { 700, 700, 550, 400, 300, 250 };
	static const int skill_pct[6] = { 30, 30, 50, 70, 85, 100 };
	static const int opening_pct[4] = { 0, 30, 60, 90 };
	static const int cooldown_min[6] = { 9000, 9000, 8000, 6500, 5000, 4000 };

	// left over from an earlier map
	if (s_botDFAGo[c] > level.time + 1000) s_botDFAGo[c] = 0;
	if (s_botDFASeen[c] > level.time + 1000) s_botDFASeen[c] = 0;
	if (s_botDFAReact[c] > level.time + 2000) s_botDFAReact[c] = 0;
	if (s_botDFAArmed[c] > level.time + 2000) s_botDFAArmed[c] = 0;
	if (s_botDFARolled[c] > level.time + 5000) s_botDFARolled[c] = 0;
	if (s_botDFACooldown[c] > level.time + 15000) s_botDFACooldown[c] = 0;

	if (!g_saberAIDFA.integer || !target || !target->client || target->health <= 0 || !self->client)
	{
		s_botDFAGo[c] = 0;
		return qfalse;
	}
	enemy = &g_entities[target->s.number];

	if (!Jedi_DFAStyle(self)
		|| enemy->client->ps.groundEntityNum == ENTITYNUM_NONE //he's in the air
		|| PM_InKnockDown(&enemy->client->ps) || PM_InRoll(&enemy->client->ps) //the ground stab (item 368) is for that
		|| enemy->r.maxs[2] <= 12 //too low to leap at
		|| ps->weapon != WP_SABER || ps->saberHolstered == 2 || ps->saberInFlight
		|| self->client->saber[0].jumpAtkFwdMove == LS_NONE //this saber cancels the jump attack
		|| ps->fd.forcePowerLevel[FP_LEVITATION] <= FORCE_LEVEL_1 //can't force jump
		|| ps->fd.forceRageRecoveryTime > level.time
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| PM_StaggerAnim(ps->torsoAnim) || PM_SaberInBrokenParry(ps->saberMove)
		|| ps->saberLockTime > level.time
		|| WP_SaberBotBlockedWait(self)) //my blocked swing waits for his block cycle (item 315)
	{
		s_botDFAGo[c] = 0;
		return qfalse;
	}

	if (s_botDFAGo[c] > level.time)
	{//committed: keep the attack held until the jump is on its way
		trap->EA_Attack(c);
		return qtrue;
	}

	// distance edge to edge, same level
	z_diff = enemy->r.currentOrigin[2] - ps->origin[2];
	VectorSubtract(enemy->r.currentOrigin, ps->origin, to_enemy);
	to_enemy[2] = 0;
	edge_dist = VectorNormalize(to_enemy) - (self->r.maxs[0] + enemy->r.maxs[0]);

	opening = edge_dist >= 16.0f && edge_dist <= 112.0f && z_diff <= 32.0f && z_diff >= -24.0f
		? Jedi_DFAEnemyOpening(self, enemy, &why) : 0;

	if (!opening)
	{
		return qfalse;
	}

	skill = (int)bs->settings.skill;
	skill = skill < 1 ? 1 : skill > 5 ? 5 : skill;

	// a new opening: react after a moment (seen runs out 0.3 s after it was last seen)
	if (s_botDFASeen[c] <= level.time)
	{
		s_botDFAReact[c] = level.time + react_time[skill] + Q_irand(0, 150);
		s_botDFAArmed[c] = 0;
	}
	s_botDFASeen[c] = level.time + 300;

	if (s_botDFAReact[c] > level.time || s_botDFACooldown[c] > level.time)
	{
		return qfalse;
	}

	// one roll per opening: quality x bot skill
	chance = opening_pct[opening] * skill_pct[skill] / 100;

	if (s_botDFAArmed[c] <= level.time)
	{//not decided yet
		if (s_botDFARolled[c] > level.time)
		{
			return qfalse;
		}
		if (Q_irand(1, 100) > chance)
		{
			s_botDFARolled[c] = level.time + Q_irand(1500, 2500);
			return qfalse;
		}
		s_botDFAArmed[c] = level.time + 800; //decided: leap as soon as I'm ready, while the opening lasts
	}

	if (!Jedi_DFAPathClear(self, enemy))
	{
		s_botDFAArmed[c] = 0;
		s_botDFARolled[c] = level.time + Q_irand(1500, 2500);
		return qfalse;
	}

	// face him (goalAngles is set by the caller), leap once facing
	VectorSet(yaw_angles, 0, bs->viewangles[YAW], 0);
	AngleVectors(yaw_angles, fwd, NULL, NULL);

	if (DotProduct(fwd, to_enemy) < 0.85f
		|| ps->weaponTime > 0
		|| PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove)
		|| PM_SaberInTransitionAny(ps->saberMove) || PM_SaberInSpecialAttack(ps->torsoAnim)
		|| PM_InSpecialJump(ps->legsAnim))
	{//not ready yet: the decision stands while the opening lasts
		return qfalse;
	}

	// leap: attack with forward held and nothing else (bot_update_input)
	s_botDFAGo[c] = level.time + 300;
	s_botDFAArmed[c] = 0;
	s_botDFACooldown[c] = level.time + Q_irand(cooldown_min[skill], cooldown_min[skill] + 3000);
	trap->EA_Attack(c);

	if (g_DebugSaberCombat.integer)
	{
		Com_Printf(S_COLOR_GREEN"%s: DFA, enemy %s (%.0f away, %d%%)\n", self->client->pers.netname, why, edge_dist, chance);
	}
	return qtrue;
}

void bot_behave_attack_basic(bot_state_t* bs, const gentity_t* target)
{
	vec3_t enemy_origin = { 0 }, view_dir = { 0 }, ang = { 0 }, moveDir = { 0 };

	FindOrigin(target, enemy_origin);

	const float dist = TargetDistance(bs, target, enemy_origin);

	//adjust angle for target leading.
	const float leadamount = bot_weapon_can_lead(bs);

	bot_aim_leading(bs, enemy_origin, leadamount);

	//face enemy
	VectorSubtract(enemy_origin, bs->eye, view_dir);
	vectoangles(view_dir, ang);
	ang[PITCH] = 0;
	ang[ROLL] = 0;
	VectorCopy(ang, bs->goalAngles);

	if (bs->cur_ps.weapon == WP_SABER && Bot_TryStabDown(bs, target))
	{//enemy is down: going in for the ground stab (item 368)
		return;
	}

	if (bs->cur_ps.weapon == WP_SABER && Bot_TryDFA(bs, target))
	{//the enemy is open and in leaping range: death from above (item 369)
		return;
	}

	//check to see if there's a detpack in the immediate area of the target.
	if (BG_HasWeapon(bs->cur_ps.stats, WP_DET_PACK))
	{
		//only check if you got det packs.
		bot_weapon_detpack(bs, target);
	}

	if (bs->cur_ps.fd.forcePower > 60 && bs->cur_ps.weapon == WP_SABER && dist < 128
		&& in_field_of_vision(bs->viewangles, 90, ang) && Bot_KataReady(bs)) // the kata cooldown (was a kata whenever possible)
	{
		//KATA!
		trap->EA_Attack(bs->client);
		trap->EA_Alt_Attack(bs->client);
		return;
	}

	if (bs->meleeStrafeTime < level.time)
	{
		//select a new strafing direction
		//0 = no strafe
		//1 = strafe right
		//2 = strafe left
		bs->meleeStrafeDir = Q_irand(0, 2);
		bs->meleeStrafeTime = level.time + Q_irand(500, 1800);
	}

	VectorSubtract(enemy_origin, bs->origin, moveDir);

	if (dist < MinimumAttackDistance[bs->virtualWeapon])
	{
		//move back
		VectorScale(moveDir, -1, moveDir);
	}
	else if (dist < IdealAttackDistance[bs->virtualWeapon])
	{
		//we're close enough, quit moving closer
		VectorClear(moveDir);
	}

	moveDir[2] = 0;
	VectorNormalize(moveDir);

	if (bs->virtualWeapon == WP_SABER)
	{
		// Added, backstab check...
		if (bot_behave_check_backstab(bs))
		{
			return;
		}

		// Added, kata check...
		if (bot_behave_check_use_kata(bs))
		{
			return;
		}

		// Added, special crouch attack check...
		if (bot_behave_check_use_crouch_attack(bs))
		{
			return;
		}
	}

	//adjust the moveDir to do strafing
	adjustfor_strafe(bs, moveDir);

	if (bs->cur_ps.weapon == bs->virtualWeapon
		&& bs->virtualWeapon == WP_SABER && in_field_of_vision(bs->viewangles, 100, ang))
	{
		//we're using a lightsaber
		if (PM_SaberInIdle(bs->cur_ps.saberMove)
			|| PM_SaberInBounce(bs->cur_ps.saberMove)
			|| PM_SaberInReturn(bs->cur_ps.saberMove))
		{
			//we want to attack, and we need to choose a new attack swing, pick randomly.
			movefor_attack_quad(bs, moveDir, Bot_HeldAttackQuad(bs)); // held 0.4 - 0.8 s (was a new random one every frame)
		}
		// (2026-11-09) The old attack fake here pressed alt attack in every wind-up / transition frame: that is no fake
		// in SJE (attack + use is), and with attack held while standing it started a kata past the bot kata cooldown.
		// Bots feint now through bg_saber.c, as the saber NPCs (WP_SaberAIFeintWanted, g_saberAITactics).
	}

	if (!VectorCompare(vec3_origin, moveDir))
	{
		trace_move(bs, moveDir, target->s.clientNum);
		trap->EA_Move(bs->client, moveDir, 5000);
	}

	if (bs->frame_Enemy_Vis && bs->cur_ps.weapon == bs->virtualWeapon
		&& (in_field_of_vision(bs->viewangles, 30, ang)
			|| bs->virtualWeapon == WP_SABER && in_field_of_vision(bs->viewangles, 100, ang)))
	{
		//not switching weapons so attack
		trap->EA_Attack(bs->client);
	}
}

// ---------------------------------------------------------
// RETREAT MODE STARTS HERE
// ---------------------------------------------------------
static qboolean BotEnemyInKata(const playerState_t* ps)
{
	if (!ps)
	{
		return qfalse;
	}

	const int torso = ps->torsoAnim;
	const int legs = ps->legsAnim;

	// Safety: ignore invalid animation indices
	if (torso >= 0 && PM_InKataBotDashDodgeAnim(torso))
	{
		return qtrue;
	}

	if (legs >= 0 && PM_InKataBotDashDodgeAnim(legs))
	{
		return qtrue;
	}

	return qfalse;
}

// Backing off from an enemy's kata when the bot can't dash (2 dash rule / not enough force). Called on every frame of
// the kata. It cleared the bot's whole velocity every frame, so the bot never got going and stood stuck in front of the
// kata (Jace 2026-11-05): now it runs straight away from the enemy, and only on the first frame of a retreat its speed
// towards the enemy is dropped.
static void BotStartBackOff(bot_state_t* bs)
{
	gentity_t* self = &g_entities[bs->client];
	vec3_t away = { 0.0f, 0.0f, 0.0f };
	qboolean haveAway = qfalse;

	if (bs->currentEnemy)
	{
		const float* enemyOrg = bs->currentEnemy->client ? bs->currentEnemy->client->ps.origin : bs->currentEnemy->s.origin;

		VectorSubtract(bs->origin, enemyOrg, away);
		away[2] = 0.0f;
		haveAway = VectorNormalize(away) > 0.001f ? qtrue : qfalse;
	}

	// run backwards, away from the enemy (full speed: no walk)
	if (haveAway)
	{
		trap->EA_Move(bs->client, away, 400);
	}
	trap->EA_MoveBack(bs->client);
	bs->forceNoWalk = qtrue;
	bs->doWalk = qfalse;

	// the first frame of this retreat: no more speed towards the enemy (the rest of the velocity stays)
	if (bs->kataRetreatChangeTime < level.time && haveAway)
	{
		const float toward = -DotProduct(self->client->ps.velocity, away);

		if (toward > 0.0f)
		{
			VectorMA(self->client->ps.velocity, toward, away, self->client->ps.velocity);
		}
	}

	// the retreat holds (no walk) 600 ms after the last call
	bs->kataRetreatChangeTime = level.time + 600;

	// defending: no attacks while backing off
	bs->saberDefending = 1;
}

static qboolean InFront_MP(const vec3_t from, const vec3_t to,
	const vec3_t viewangles, float dotMin)
{
	vec3_t fwd = { 0 }, dir = { 0 };
	AngleVectors(viewangles, fwd, NULL, NULL);

	VectorSubtract(to, from, dir);
	VectorNormalize(dir);

	return (DotProduct(dir, fwd) > dotMin);
}

extern void ForceDashAnimDash(gentity_t* self);
static void JediDirectionalDashDodge(bot_state_t* bs, const vec3_t enemyPos)
{
	gentity_t* self = &g_entities[bs->client];
	if (bs->Dash_BOT_Count > 2)
	{
		return;
	}
	// -------------------------------------------------
	// DETERMINE DODGE DIRECTION BASED ON ATTACK ANGLE
	// -------------------------------------------------
	vec3_t toEnemy = { 0 };
	VectorSubtract(enemyPos, bs->origin, toEnemy);
	VectorNormalize(toEnemy);

	vec3_t fwd = { 0 }, right = { 0 };
	AngleVectors(bs->viewangles, fwd, right, NULL);

	float rightdot = DotProduct(toEnemy, right);

	if (rightdot > 0.3f)      // left dodge
		bs->lastucmd.rightmove = -64;
	else if (rightdot < -0.3f) // right dodge
		bs->lastucmd.rightmove = 64;
	else                // backward dodge
		bs->lastucmd.forwardmove = -64;   // enemy in front → backward dodge ONLY

	// -------------------------------------------------
	// VELOCITY BURST
	// -------------------------------------------------
	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		self->client->ps.velocity[0] = self->client->ps.velocity[0] * 2.0f;
		self->client->ps.velocity[1] = self->client->ps.velocity[1] * 2.0f;

		// Kill any forward velocity (never dash into enemy)
		float forwardVel = DotProduct(self->client->ps.velocity, fwd);
		if (forwardVel > 0.0f)
		{
			vec3_t forwardPush = { 0 };
			VectorScale(fwd, forwardVel, forwardPush);
			VectorSubtract(self->client->ps.velocity, forwardPush, self->client->ps.velocity);
		}
		// -------------------------------------------------
		// DASH ANIMATION + SOUND
		// -------------------------------------------------

		bs->lastucmd.rightmove = bs->lastucmd.rightmove;
		bs->lastucmd.forwardmove = bs->lastucmd.forwardmove;

		ForceDashAnimDash(self);

		if (bs->kataDashSoundTime < level.time)
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/dash.mp3"));
			bs->kataDashSoundTime = level.time + 300;
		}

		// ensure saber state is restored to "ready"
		// set both current and next to avoid races with other logic
		bs->cur_ps.saberMove = bs->cur_ps.saberMove = LS_READY;
		Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
		bs->nextStyleSwitchTime = level.time + Q_irand(1200, 1800);
	}
}
// ---------------------------------------------------------
// RETREAT MODE ENDS HERE
// ---------------------------------------------------------

static void JediDirectionalDashAttack(bot_state_t* bs, const vec3_t enemyPos)
{
	if (bs == NULL)
	{
		return;
	}

	gentity_t* self = &g_entities[bs->client];

	if (self == NULL || self->client == NULL)
	{
		return;
	}

	// -------------------------------------------------
	// DETERMINE ATTACK DIRECTION (TOWARD ENEMY)
	// -------------------------------------------------
	vec3_t toEnemy = { 0 };
	VectorSubtract(enemyPos, bs->origin, toEnemy);
	VectorNormalize(toEnemy);

	vec3_t fwd = { 0 }, right = { 0 };
	AngleVectors(bs->viewangles, fwd, right, NULL);

	// Forward dash only (attack intent)
	bs->lastucmd.forwardmove = 127;
	bs->lastucmd.rightmove = 0;

	// -------------------------------------------------
	// START DASH
	// -------------------------------------------------
	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		// Store dash velocity for multi-frame sustain
		VectorScale(toEnemy, 600.0f, bs->dashVel);

		self->client->ps.velocity[0] = bs->dashVel[0];
		self->client->ps.velocity[1] = bs->dashVel[1];

		// -------------------------------------------------
		// DASH ANIMATION + SOUND
		// -------------------------------------------------
		self->client->pers.cmd.forwardmove = bs->lastucmd.forwardmove;
		self->client->pers.cmd.rightmove = bs->lastucmd.rightmove;

		ForceDashAnimDash(self);

		if (bs->kataDashSoundTime < level.time)
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/dash.mp3"));
			bs->kataDashSoundTime = level.time + 300;
		}

		self->client->ps.saberMove = LS_READY;
	}
}

// How far a bot's saber swing reaches (origin to origin): its longest blade plus arm and bodies. The attack triggers of
// the saber combat handlers swing only inside it - they ran for anything within SABER_ATTACK_RANGE (300, x3 in
// GT_SINGLE_PLAYER) and swung whenever the enemy was in view, so bots swung at the air from far away.
// bots: force lightning at most every 6-12 s (it was cast whenever possible, so dark side bots kept their enemy at bay
// with it instead of fighting)
#define BOT_LIGHTNING_MIN_DELAY	6000
#define BOT_LIGHTNING_MAX_DELAY	12000
static int s_botNextLightning[MAX_CLIENTS];

// bots and the SJE SP powers ported to MP (w_force.c): only bots whose force setup has the power, at most one new cast
// every 5-9 s (SP NPCs use them now and then, not as their main attack), with force to spare, the enemy in a narrow cone
// and at a range that suits the power. Grasp is held about 2 s, Repulse charged about 1.3 s (or until the enemy is
// close) and then released. Returns the power to select, or -1.
#define BOT_SPPOWER_MIN_DELAY	5000
#define BOT_SPPOWER_MAX_DELAY	9000
static int s_botNextSPPower[MAX_CLIENTS];

static qboolean bot_sp_power_ready(const bot_state_t* bs, const int fp, const int extra)
{
	const gclient_t* cl = &level.clients[bs->client];
	const int lvl = cl->ps.fd.forcePowerLevel[fp];

	return bs->cur_ps.fd.forcePowersKnown & 1 << fp && lvl > FORCE_LEVEL_0 && lvl <= FORCE_LEVEL_3
		&& cl->ps.fd.forcePower > forcePowerNeeded[lvl][fp] + extra && cl->ps.fd.forcePowerDebounce[fp] <= level.time
		? qtrue : qfalse;
}

static int bot_sp_power(bot_state_t* bs, vec3_t toEnemyAngles)
{
	const gclient_t* cl = &level.clients[bs->client];
	const gentity_t* enemy = bs->currentEnemy;
	const float dist = bs->frame_Enemy_Len;

	// keep holding a power already going
	if (cl->ps.fd.forcePowersActive & 1 << FP_GRASP)
	{
		return level.time - cl->graspStartTime < 2000 ? FP_GRASP : -1;
	}
	if (cl->repulseChargeStart)
	{
		return level.time - cl->repulseChargeStart < 1300 && dist > 96 ? FP_REPULSE : -1;
	}
	if (!enemy || !enemy->client || enemy->health <= 0 || s_botNextSPPower[bs->client] > level.time
		|| !in_field_of_vision(bs->viewangles, 30, toEnemyAngles))
	{
		return -1;
	}
	const qboolean enemyStunned = enemy->client->ps.userInt3 & 1 << FLAG_FROZEN
		|| enemy->client->ps.weaponTime > 500 ? qtrue : qfalse;

	int cand[NUM_FORCE_POWERS] = { 0 };
	int n = 0;
	if (!enemyStunned && dist < 700 && bot_sp_power_ready(bs, FP_STASIS, 10))
		cand[n++] = FP_STASIS;
	if (dist > 250 && dist < 1500 && bot_sp_power_ready(bs, FP_DESTRUCTION, 15))
		cand[n++] = FP_DESTRUCTION;
	if (dist > 128 && dist < 1000 && bot_sp_power_ready(bs, FP_BLAST, 10))
		cand[n++] = FP_BLAST;
	if (dist < 128 * cl->ps.fd.forcePowerLevel[FP_LIGHTNING_STRIKE] && bot_sp_power_ready(bs, FP_LIGHTNING_STRIKE, 10))
		cand[n++] = FP_LIGHTNING_STRIKE;
	if (!enemyStunned && dist < 1024 && bot_sp_power_ready(bs, FP_FEAR, 10))
		cand[n++] = FP_FEAR;
	if (!enemyStunned && dist < 1024 && bot_sp_power_ready(bs, FP_INSANITY, 10))
		cand[n++] = FP_INSANITY;
	if (!enemyStunned && dist < 1024 && bot_sp_power_ready(bs, FP_BLINDING, 10))
		cand[n++] = FP_BLINDING;
	if (dist < 1024 && !(cl->ps.fd.forcePowersActive & 1 << FP_DEADLYSIGHT) && bot_sp_power_ready(bs, FP_DEADLYSIGHT, 20))
		cand[n++] = FP_DEADLYSIGHT;
	if (dist < 200 && bot_sp_power_ready(bs, FP_GRASP, 20))
		cand[n++] = FP_GRASP;
	if (dist < 300 && bot_sp_power_ready(bs, FP_REPULSE, 20))
		cand[n++] = FP_REPULSE;
	if (!enemyStunned && dist < 512 && bot_sp_power_ready(bs, FP_DARK_STASIS, 10))
		cand[n++] = FP_DARK_STASIS;
	if (dist < 1024 && bot_sp_power_ready(bs, FP_PROJECTION, 20))
		cand[n++] = FP_PROJECTION;
	if (!n)
	{
		return -1;
	}
	s_botNextSPPower[bs->client] = level.time + Q_irand(BOT_SPPOWER_MIN_DELAY, BOT_SPPOWER_MAX_DELAY);
	return cand[Q_irand(0, n - 1)];
}

#define BOT_SABER_SWING_EXTRA	50.0f	// blade + this: about 80 (90 was out of contact)
#define BOT_SABER_IDEAL_MIN		65.0f	// the distance the saber combat handlers keep (was 85-130: the blades rarely touched)
#define BOT_SABER_IDEAL_MAX		100.0f
// saber duel spacing with hysteresis: -1 back off, 1 close in, 0 hold. It backed off below idealMin and closed in above
// idealMax at full run towards a goal 64 units away, and inside the band it kept running to the last (stale) goal - two
// bots duelling crossed the narrow band every few frames and flipped between running in and running out (the jerking
// when they come close). Now a bot that starts backing off / closing in keeps going only until the middle of the band,
// and holds its ground inside the band.
static int s_botSaberSpacing[MAX_CLIENTS];
static int Bot_SaberSpacing(const bot_state_t* bs, const float idealMin, const float idealMax)
{
	const float mid = 0.5f * (idealMin + idealMax);
	const float len = bs->frame_Enemy_Len;
	int* state = &s_botSaberSpacing[bs->client];

	if (len < idealMin)
	{
		*state = -1;
	}
	else if (len > idealMax)
	{
		*state = 1;
	}
	else if ((*state < 0 && len >= mid) || (*state > 0 && len <= mid))
	{
		*state = 0;
	}
	return *state;
}

static float Bot_SaberReach(const bot_state_t* bs)
{
	const gclient_t* client = g_entities[bs->client].client;
	float blade = 0.0f;

	if (client)
	{
		for (int s = 0; s < MAX_SABERS; s++)
		{
			for (int b = 0; b < client->saber[s].numBlades && b < MAX_BLADES; b++)
			{
				if (client->saber[s].blade[b].lengthMax > blade)
				{
					blade = client->saber[s].blade[b].lengthMax;
				}
			}
		}
	}
	if (blade <= 0.0f)
	{
		blade = 40.0f;
	}
	return blade + BOT_SABER_SWING_EXTRA;
}

// The far end of the saber duel band (Bot_SaberSpacing): inside the bot's own swing reach. The band went to 100 while
// the swing (Bot_SaberReach) reaches about 90, so two bots could stand 90 - 100 apart, both "in the band" (hold) and
// both out of reach (no swing): they faced each other and never attacked (Jace 2026-11-05).
static float Bot_SaberIdealMax(const bot_state_t* bs)
{
	float m = Bot_SaberReach(bs) - 10.0f;

	if (m > BOT_SABER_IDEAL_MAX)
	{
		m = BOT_SABER_IDEAL_MAX;
	}
	if (m < BOT_SABER_IDEAL_MIN + 10.0f)
	{
		m = BOT_SABER_IDEAL_MIN + 10.0f;
	}
	return m;
}

/*
==================
Bot fight reading (bot_sjeai 2 / 4 / 8 / 16, 2026-11-25, bot / NPC plan phase 2), with the NPC Jedi's shared helpers
(shared/game/AI_Utils.c: SHR_ReadMove, SHR_SwingThreat, SHR_CounterSaberStyle).
	2: where his enemy will be (jumps at him) comes from SHR_ReadMove: strafers, chargers, ones in the air.
	4: stepping out of a swing: once per enemy swing that will reach him he may step out of it (the side the blade
	   starts from, or back from one straight down), after a human-like reaction (380 ms at skill 0 down to 155 at 5)
	   for 320 ms, and doesn't swing while he does. Likely when he can't block it (in a swing of his own, or under
	   half block points): 25% + 12% a skill level, up to 85%; else 5% + 4% a skill level (he blocks).
	8: a threat from behind: a saber user swinging at him from behind, within 128, becomes his enemy (he turns).
	16: counter-stance: with a single saber against one, he cycles to the stance that does best against his enemy's
	   (if he may use it) and keeps it, before the old health / block point rules.
==================
*/
static int bot_so_start[MAX_CLIENTS];	// stepping out: from ...
static int bot_so_until[MAX_CLIENTS];	// ... until
static int bot_so_side[MAX_CLIENTS];	// 1 right, -1 left, 2 back
static int bot_so_move[MAX_CLIENTS];	// the enemy swing already decided on
static int bot_rear_next[MAX_CLIENTS];

// bot_sjeai 8: a saber user swinging at him from behind becomes his enemy
static void bot_rear_threat(bot_state_t* bs)
{
	gentity_t* self = &g_entities[bs->client];
	vec3_t fwd = { 0 }, ang = { 0 };

	if (!(bot_sjeai.integer & BOT_SJEAI_REAR) || bot_rear_next[bs->client] > level.time)
	{
		return;
	}
	bot_rear_next[bs->client] = level.time + 250;
	VectorSet(ang, 0.0f, bs->viewangles[YAW], 0.0f);
	AngleVectors(ang, fwd, NULL, NULL);

	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* other = &g_entities[i];
		vec3_t dir = { 0 };

		if (i == bs->client || other == bs->currentEnemy || !other->inuse || !other->client || other->health <= 0
			|| other->client->sess.sessionTeam == TEAM_SPECTATOR || OnSameTeam(self, other))
		{
			continue;
		}
		VectorSubtract(other->r.currentOrigin, bs->origin, dir);
		dir[2] = 0.0f;
		if (VectorNormalize(dir) > 128.0f || DotProduct(fwd, dir) > -0.3f)
		{
			continue; // not close, or not behind him
		}
		if (SHR_SwingThreat(self, other, 128.0f) && pass_standard_enemy_checks(bs, other))
		{
			bs->currentEnemy = other;
			bs->enemySeenTime = level.time + ENEMY_FORGET_MS;
			return;
		}
	}
}

// bot_sjeai 4: qtrue while he is stepping out of a swing (goalPosition set: no swing of his own this frame)
static qboolean bot_swing_stepout(bot_state_t* bs, const vec3_t enemy_pos)
{
	gentity_t* self = &g_entities[bs->client];
	const gentity_t* en = bs->currentEnemy;
	const int c = bs->client;
	vec3_t predicted = { 0 };

	if (!en || !en->client)
	{
		return qfalse;
	}
	SHR_ReadMove(self, en, 0.0f, predicted); // keeps his movement history up to date (bot_sjeai 2)
	if (!(bot_sjeai.integer & BOT_SJEAI_STEPOUT))
	{
		return qfalse;
	}

	if (bot_so_until[c] > level.time)
	{
		vec3_t back = { 0 }, right = { 0 }, ang = { 0 };

		if (bot_so_start[c] > level.time)
		{
			return qfalse; // still reacting
		}
		VectorSubtract(bs->origin, enemy_pos, back);
		back[2] = 0.0f;
		if (VectorNormalize(back) < 1.0f)
		{
			return qfalse;
		}
		vectoangles(back, ang);
		AngleVectors(ang, NULL, right, NULL);	// right of "away from him" = my left facing him
		if (bot_so_side[c] == 2)
		{
			VectorMA(bs->origin, 72.0f, back, bs->goalPosition);
		}
		else
		{
			VectorMA(bs->origin, 40.0f, back, bs->goalPosition);
			VectorMA(bs->goalPosition, -64.0f * bot_so_side[c], right, bs->goalPosition);
		}
		return qtrue;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE || PM_InKnockDown(&bs->cur_ps)
		|| PM_SaberInKata(bs->cur_ps.saberMove))
	{
		return qfalse;
	}
	{
		const int threat = SHR_SwingThreat(self, en, 112.0f);
		const float skill = bs->settings.skill < 0.0f ? 0.0f : bs->settings.skill > 5.0f ? 5.0f : bs->settings.skill;
		const qboolean cant_block = PM_SaberInAttack(bs->cur_ps.saberMove)
			|| bs->cur_ps.fd.blockPoints < BLOCKPOINTS_HALF ? qtrue : qfalse;
		float chance = cant_block ? 0.25f + 0.12f * skill : 0.05f + 0.04f * skill;
		int react = 380 - (int)(45.0f * skill);

		if (!threat)
		{
			bot_so_move[c] = -1;
			return qfalse;
		}
		if (en->client->ps.saberMove == bot_so_move[c])
		{
			return qfalse; // this swing is decided
		}
		bot_so_move[c] = en->client->ps.saberMove;
		if (chance > 0.85f)
		{
			chance = 0.85f;
		}
		if (Q_flrand(0.0f, 1.0f) >= chance)
		{
			return qfalse;
		}
		if (react < 120)
		{
			react = 120;
		}
		bot_so_side[c] = threat;
		bot_so_start[c] = level.time + react;
		bot_so_until[c] = bot_so_start[c] + 320;
	}
	return qfalse;
}

static void saber_combat_handling(bot_state_t* bs)
{
	/* Defensive: ensure bot state and enemy exist before any dereference */
	if (bs == NULL || bs->currentEnemy == NULL)
	{
		return;
	}
	bot_rear_threat(bs); // bot_sjeai 8: may make one swinging at him from behind his enemy

	/* Skill-level flag (explicit qboolean ternary) */
	const qboolean lowSkill = (bs->settings.skill <= 4) ? qtrue : qfalse;

	// -------------------------------------------------
	// GET ENEMY POSITION
	// -------------------------------------------------
	vec3_t enemyPos = { 0.0f, 0.0f, 0.0f };

	if (bs->currentEnemy->client != NULL)
	{
		VectorCopy(bs->currentEnemy->client->ps.origin, enemyPos);
	}
	else
	{
		VectorCopy(bs->currentEnemy->s.origin, enemyPos);
	}

	// -------------------------------------------------
	// STRAFE TIMER
	// -------------------------------------------------
	if (bs->meleeStrafeTime < level.time)
	{
		bs->meleeStrafeDir = (bs->meleeStrafeDir ? qfalse : qtrue);
		bs->meleeStrafeTime = level.time + Q_irand(500, 1800);
	}

	// -------------------------------------------------
// EARLY-FRAME KATA REACTION (IMMEDIATE RETREAT)
// -------------------------------------------------
	if (bs->currentEnemy != NULL &&
		bs->currentEnemy->client != NULL &&
		bs->currentEnemy->s.number < MAX_CLIENTS)
	{
		playerState_t* enemy_ps = &bs->currentEnemy->client->ps;

		const qboolean enemyInKata = (BotEnemyInKata(enemy_ps) == qtrue) ? qtrue : qfalse;

		if (enemyInKata == qtrue &&
			PM_SaberInMassiveBounce(bs->cur_ps.torsoAnim) == qfalse &&
			PM_SaberInBounce(bs->cur_ps.saberMove) == qfalse &&
			PM_SaberInBashedAnim(bs->cur_ps.torsoAnim) == qfalse &&
			PM_InKnockDown(&bs->cur_ps) == qfalse)
		{
			// -----------------------------------------
			// The 2 dash rule (Bot_CanDash): 2 dashes, then the cooldown → NO DASH, back off
			// -----------------------------------------
			if (Bot_CanDash(bs) &&
				bs->cur_ps.fd.forcePower >= 50)
			{
				bs->cur_ps.fd.forcePower -= 35;
				g_entities[bs->client].client->ps.fd.forcePower -= 35; // cur_ps is a copy
				JediDirectionalDashDodge(bs, enemyPos);
				Bot_CountDash(bs);
				return;
			}
			else
			{
				BotStartBackOff(bs);
				return;
			}
		}
	}

	// -------------------------------------------------
	// SAME GROUND CHECK (UNIFIED HELPER)
	// -------------------------------------------------
	const qboolean sameGround = Bot_SameGroundLevel(bs, enemyPos) ? qtrue : qfalse;

	// -------------------------------------------------
	// NORMAL DUEL LOGIC WHEN ON SAME GROUND
	// -------------------------------------------------
	if (sameGround == qtrue)
	{
		if (bs->frame_Enemy_Len > 128.0f)
		{
			bs->saberDefending = 0;
			bs->saberDefendDecideTime = level.time + Q_irand(1000, 2000);
		}
		else
		{
			if (bs->saberDefendDecideTime < level.time)
			{
				bs->saberDefending = (bs->saberDefending ? qfalse : qtrue);
				bs->saberDefendDecideTime = level.time + Q_irand(500, 2000);
			}
		}

		if (bs->frame_Enemy_Len < 64.0f)
		{
			VectorCopy(bs->origin, bs->goalPosition);
			bs->saberBFTime = 0;
		}
	}
	else if (bs->frame_Enemy_Len <= 64.0f)
	{
		if (lowSkill == qtrue)
		{
			trap->EA_Attack(bs->client);
		}
		else
		{
			bot_behave_attack(bs);
		}
		bs->saberDefending = 0;
	}

	// -------------------------------------------------
	// IDEAL SPACING FOR DUELS
	// -------------------------------------------------
	const float idealMin = BOT_SABER_IDEAL_MIN; // was 85: saber contact needs closer
	const float idealMax = Bot_SaberIdealMax(bs); // inside the swing reach (was BOT_SABER_IDEAL_MAX)
	const float MaxDashDist = 256.0f;
	const int spacing = Bot_SaberSpacing(bs, idealMin, idealMax);

	if (spacing < 0)
	{
		vec3_t back = { 0 };
		VectorSubtract(bs->origin, enemyPos, back);

		if (VectorNormalize(back) > 0.001f)
		{
			VectorMA(bs->origin, 64.0f, back, bs->goalPosition);
		}

		bs->beStill = level.time + 100;
	}
	else if (spacing > 0)
	{
		/* Only attempt dash attack if enemy is a client with a valid playerState */
		playerState_t* enemy_ps_for_dash = (bs->currentEnemy && bs->currentEnemy->client) ? &bs->currentEnemy->client->ps : NULL;

		if (lowSkill == qfalse &&
			!Bot_SaberRecovering(bs) && // g_saberAIRecover: backing off / meditating, no dash in
			bs->DashInTime <= level.time &&
			Bot_CanDash(bs) && // the 2 dash rule
			bs->frame_Enemy_Len < MaxDashDist &&
			bs->cur_ps.groundEntityNum != ENTITYNUM_NONE &&
			(enemy_ps_for_dash == NULL ? qfalse : (PM_InKnockDown(enemy_ps_for_dash) ? qtrue : qfalse)) == qfalse)
		{
			JediDirectionalDashAttack(bs, enemyPos);
			Bot_CountDash(bs);
			bs->DashInTime = level.time + Q_irand(3000, 6000);
		}
		else
		{
			vec3_t fwd_to_enemy = { 0 };
			VectorSubtract(enemyPos, bs->origin, fwd_to_enemy);

			if (VectorNormalize(fwd_to_enemy) > 0.001f)
			{
				VectorMA(bs->origin, 64.0f, fwd_to_enemy, bs->goalPosition);
			}
		}
	}
	else
	{
		VectorCopy(bs->origin, bs->goalPosition); // in the band: hold (was: kept running to the stale goal)
	}

	// bot_sjeai 4: stepping out of his swing (sets goalPosition; no swing of our own meanwhile)
	const qboolean stepping_out = bot_swing_stepout(bs, enemyPos);

	// -------------------------------------------------
	// MOVEMENT VECTOR
	// -------------------------------------------------
	vec3_t moveDir = { 0 };
	VectorSubtract(bs->goalPosition, bs->origin, moveDir);
	moveDir[2] = 0.0f;

	if (VectorNormalize(moveDir) > 0.001f)
	{
		trap->EA_Move(bs->client, moveDir, 5000);
	}

	// -------------------------------------------------
	// AIM ANGLES FOR FOV CHECK
	// -------------------------------------------------
	vec3_t a = { 0.0f, 0.0f, 0.0f };
	vec3_t ang = { 0.0f, 0.0f, 0.0f };

	VectorSubtract(enemyPos, bs->origin, a);
	if (VectorLength(a) < 0.001f)
	{
		VectorSet(a, 1.0f, 0.0f, 0.0f);
	}

	vectoangles(a, ang);

	// -------------------------------------------------
	// ATTACK TRIGGER
	// -------------------------------------------------
	const qboolean enemyInFOV =
		((in_field_of_vision(bs->viewangles, 30, ang) ||
			(bs->virtualWeapon == WP_SABER &&
				in_field_of_vision(bs->viewangles, 100, ang))) ? qtrue : qfalse);

	if (bs->frame_Enemy_Vis &&
		!stepping_out &&
		bs->cur_ps.weapon == bs->virtualWeapon &&
		enemyInFOV == qtrue &&
		(bs->virtualWeapon != WP_SABER || bs->frame_Enemy_Len <= Bot_SaberReach(bs))) // only within reach
	{
		trap->EA_Attack(bs->client);
	}
}

static void Enhanced_saber_combat_handling(bot_state_t* bs)
{
	// -------------------------------------------------
	// EARLY OUT: No enemy / invalid state
	// -------------------------------------------------
	if (bs == NULL || bs->currentEnemy == NULL)
	{
		return;
	}
	bot_rear_threat(bs); // bot_sjeai 8: may make one swinging at him from behind his enemy

	// -------------------------------------------------
	// GET ENEMY POSITION
	// -------------------------------------------------
	vec3_t enemyPos = { 0.0f, 0.0f, 0.0f };

	if (bs->currentEnemy->client != NULL)
	{
		VectorCopy(bs->currentEnemy->client->ps.origin, enemyPos);
	}
	else
	{
		VectorCopy(bs->currentEnemy->s.origin, enemyPos);
	}

	// -------------------------------------------------
	// STRAFE DIRECTION TIMER
	// -------------------------------------------------
	if (bs->meleeStrafeTime < level.time)
	{
		bs->meleeStrafeDir = (bs->meleeStrafeDir ? qfalse : qtrue);
		bs->meleeStrafeTime = level.time + Q_irand(500, 1800);
	}

	// -------------------------------------------------
// EARLY-FRAME KATA REACTION (IMMEDIATE RETREAT)
// -------------------------------------------------
	if (bs->currentEnemy != NULL &&
		bs->currentEnemy->client != NULL &&
		bs->currentEnemy->s.number < MAX_CLIENTS)
	{
		playerState_t* enemy_ps = &bs->currentEnemy->client->ps;

		const qboolean enemyInKata = (BotEnemyInKata(enemy_ps) == qtrue) ? qtrue : qfalse;

		if (enemyInKata == qtrue &&
			PM_SaberInMassiveBounce(bs->cur_ps.torsoAnim) == qfalse &&
			PM_SaberInBounce(bs->cur_ps.saberMove) == qfalse &&
			PM_SaberInBashedAnim(bs->cur_ps.torsoAnim) == qfalse &&
			PM_InKnockDown(&bs->cur_ps) == qfalse)
		{
			// -----------------------------------------
			// The 2 dash rule (Bot_CanDash): 2 dashes, then the cooldown → NO DASH, back off
			// -----------------------------------------
			if (Bot_CanDash(bs) &&
				bs->cur_ps.fd.forcePower >= 50)
			{
				bs->cur_ps.fd.forcePower -= 35;
				g_entities[bs->client].client->ps.fd.forcePower -= 35; // cur_ps is a copy
				JediDirectionalDashDodge(bs, enemyPos);
				Bot_CountDash(bs);
				return;
			}
			else
			{
				BotStartBackOff(bs);
				return;
			}
		}
	}

	// -------------------------------------------------
	// IDEAL SPACING FOR ENHANCED DUELS
	// -------------------------------------------------
	const float idealMin = BOT_SABER_IDEAL_MIN; // was 85: saber contact needs closer
	const float idealMax = Bot_SaberIdealMax(bs); // inside the swing reach (was BOT_SABER_IDEAL_MAX)
	const float MaxDashDist = 256.0f;
	const int spacing = Bot_SaberSpacing(bs, idealMin, idealMax);

	if (spacing < 0)
	{
		vec3_t back = { 0 };
		VectorSubtract(bs->origin, enemyPos, back);

		if (VectorNormalize(back) > 0.001f)
		{
			VectorMA(bs->origin, 64.0f, back, bs->goalPosition);
#ifdef _DEBUG
			//Com_Printf("Enhanced_close\n");
#endif
		}

		bs->beStill = level.time + 100;
	}
	else if (spacing > 0)
	{
		playerState_t* ps = &bs->currentEnemy->client->ps;
		// Dash cooldown using bot-local timer
		if (bs->DashInTime <= level.time &&
			!Bot_SaberRecovering(bs) && // g_saberAIRecover: backing off / meditating, no dash in
			Bot_CanDash(bs) && // the 2 dash rule
			bs->frame_Enemy_Len < MaxDashDist &&
			bs->cur_ps.groundEntityNum != ENTITYNUM_NONE &&
			PM_InKnockDown(ps) == qfalse)
		{
			JediDirectionalDashAttack(bs, enemyPos);
			Bot_CountDash(bs);
			bs->DashInTime = level.time + Q_irand(3000, 6000);
#ifdef _DEBUG
			//Com_Printf("Enhanced_dash_to_attack\n");
#endif
		}
		else
		{
			vec3_t fwd_to_enemy = { 0 };
			VectorSubtract(enemyPos, bs->origin, fwd_to_enemy);

			if (VectorNormalize(fwd_to_enemy) > 0.001f)
			{
				VectorMA(bs->origin, 64.0f, fwd_to_enemy, bs->goalPosition);
#ifdef _DEBUG
				//Com_Printf("Enhanced_far\n");
#endif
			}
		}
	}
	else
	{
		VectorCopy(bs->origin, bs->goalPosition); // in the band: hold (was: kept running to the stale goal)
	}

	// -------------------------------------------------
	// SAME GROUND CHECK
	// -------------------------------------------------
	const qboolean sameGround = Bot_SameGroundLevel(bs, enemyPos);

	// -------------------------------------------------
	// NORMAL DUEL LOGIC WHEN ON SAME GROUND
	// -------------------------------------------------
	if (sameGround == qtrue)
	{
		if (bs->frame_Enemy_Len > 128.0f)
		{
			bs->saberDefending = 0;
			bs->saberDefendDecideTime = level.time + Q_irand(1000, 2000);
		}

		if (bs->saberDefendDecideTime < level.time)
		{
			bs->saberDefending = (bs->saberDefending ? qfalse : qtrue);
			bs->saberDefendDecideTime = level.time + Q_irand(500, 2000);
		}

		if (bs->frame_Enemy_Len < 54.0f)
		{
			VectorCopy(bs->origin, bs->goalPosition);
			bs->saberBFTime = 0;
		}
	}
	else if (bs->frame_Enemy_Len <= 64.0f)
	{
		bot_behave_attack(bs);
		bs->saberDefending = 0;
	}

	// bot_sjeai 4: stepping out of his swing (sets goalPosition; no swing of our own meanwhile)
	const qboolean stepping_out = bot_swing_stepout(bs, enemyPos);

	// -------------------------------------------------
	// MOVEMENT VECTOR
	// -------------------------------------------------
	vec3_t moveDir = { 0 };
	VectorSubtract(bs->goalPosition, bs->origin, moveDir);
	moveDir[2] = 0.0f;

	if (VectorNormalize(moveDir) > 0.001f)
	{
		trap->EA_Move(bs->client, moveDir, 5000);
	}

	// -------------------------------------------------
	// AIM ANGLES FOR FOV CHECK
	// -------------------------------------------------
	vec3_t a = { 0.0f, 0.0f, 0.0f };
	vec3_t ang = { 0.0f, 0.0f, 0.0f };

	VectorSubtract(enemyPos, bs->origin, a);
	if (VectorLength(a) < 0.001f)
	{
		VectorSet(a, 1.0f, 0.0f, 0.0f);
	}

	vectoangles(a, ang);

	// -------------------------------------------------
	// ATTACK TRIGGER
	// -------------------------------------------------
	const qboolean enemyInFOV =
		(in_field_of_vision(bs->viewangles, 30, ang) ||
			(bs->virtualWeapon == WP_SABER &&
				in_field_of_vision(bs->viewangles, 100, ang)))
		? qtrue : qfalse;

	if (bs->frame_Enemy_Vis == qtrue &&
		!stepping_out &&
		bs->cur_ps.weapon == bs->virtualWeapon &&
		enemyInFOV == qtrue &&
		(bs->virtualWeapon != WP_SABER || bs->frame_Enemy_Len <= Bot_SaberReach(bs))) // only within reach
	{
		bot_behave_attack(bs);
	}
}

// the noghri stick's tactic (SJE): a saber user just deflects the darts, so a bot puts them at his feet instead,
// where the gas cloud they leave still gets him
static void bot_noghri_stick_aim(const bot_state_t* bs, vec3_t headlevel)
{
	const gentity_t* enemy = bs->currentEnemy;

	if (bs->cur_ps.weapon != WP_NOGHRI_STICK || !enemy || !enemy->client || bs->frame_Enemy_Len < 128)
	{
		return;
	}
	if (enemy->client->ps.weapon == WP_SABER && !enemy->client->ps.saberHolstered)
	{
		headlevel[2] = enemy->client->ps.origin[2] + enemy->r.mins[2] + 4.0f;
	}
}

//should we be "leading" our aim with this weapon? And if
//so, by how much?
float bot_weapon_can_lead(const bot_state_t* bs)
{
	switch (bs->cur_ps.weapon)
	{
	case WP_BRYAR_PISTOL:
		return 0.95f;
	case WP_BLASTER:
	case WP_DROIDEKA:
	case WP_Z6_ROTARY_CANNON:
		return 0.95f;
	case WP_NOGHRI_STICK:
		return 0.8f; // the darts are slow
	case WP_TUSKEN_RIFLE:
		return 0.95f;
	case WP_BOWCASTER:
		return 0.95f;
	case WP_REPEATER:
		return 0.95f;
	case WP_THERMAL:
		return 0.5f;
	case WP_DEMP2:
		return 0.35f;
	case WP_ROCKET_LAUNCHER:
		return 0.7f;
	default:
		return 0.0f;
	}
}

/*
==================
Bot movement helpers ported from Bot2 (RebirthMeow/Bot2, GPLv2; DH 2026-11-22)

bot_jumpCheck 1: before a bot leaves the ground on a jump of his own (not a route jump or a held force jump), the jump
	is flown ahead with player-hull traces (his speed, the jump speed, gravity, sliding along walls) and called off if
	it would end in a trigger_hurt, in lava or slime, nowhere within 2.5 s, or more than bot_jumpSafeDrop (512) below
	where he took off. (Bot2 runs the movement code itself on a copy of the bot; SJE's MP Pmove hurts, throws and
	sounds the real player on a hard landing, so this flies the arc with traces only.)
bot_movers 1: lifts and jump pads.
	- Lifts: the next waypoint well above or below (80+), over a func_plat or a func_door that moves up and down: he
	  waits off it until it stands at his level, gets on, and stands still while it carries him (a lift that doesn't
	  come within 10 s - one worked by a button - is let be for 10 s). The waypoint flags WAITFORFUNC / NOMOVEFUNC
	  work as before.
	- Jump pads: thrown by a trigger_push, he lets go of the keys until he lands, so the pad's arc takes him where
	  the map maker meant.
bot_aimBallistic 1: lead by the shot's flight time: each bot learns the speed of his own shots (per weapon and fire
	mode, his gun variant's speed included) from the missiles he fires; the target is moved on by his velocity over
	that time (twice), falling ones by gravity down to the floor below them; splash shots go to the feet of a target
	on the ground; shots that drop (thermals, the repeater's alt) are aimed up by their drop. Until a bot has seen his
	shot, the old lead is used. Instant hit weapons are aimed as before.
bot_aimHold 1: a bot with a gun pulls the trigger only when his view points at the spot he is aiming for (his lead and
	his skill's wobble included) closely enough to hit: the sideways miss at the target's range within a body's half
	width (16), plus 6 a skill level below 5, plus 32 for splash weapons, or within 5 degrees (+1 a skill level below
	5) of it, so a view trailing a moving target still fires. Before, any target within 30 degrees of his view (60
	closer than 128) was fired at while he was still turning to it. (Checked once his aim at the enemy is set: earlier
	in the frame goalAngles may still point at his next waypoint, and he never fired.) Charging weapons are let be (a charge
	fires when let go), and a target closer than 48 is always fired at. 0 = as before.
==================
*/
vmCvar_t bot_jumpCheck;
vmCvar_t bot_jumpSafeDrop;
vmCvar_t bot_movers;
vmCvar_t bot_aimBallistic;
vmCvar_t bot_aimHold;

#define BOT_JC_STEP_MS		50
#define BOT_JC_MAX_MS		2500
#define BOT_JC_HOLD_MS		300

static int bot_jc_until[MAX_CLIENTS];		// the last verdict holds until then
static qboolean bot_jc_safe[MAX_CLIENTS];

static qboolean bot_jc_hurt_between(const vec3_t a, const vec3_t b, const vec3_t mins, const vec3_t maxs)
{
	static int touch[MAX_GENTITIES]; // static: 4 KB off the stack (C6262)
	vec3_t bmins = { 0 }, bmaxs = { 0 };

	for (int k = 0; k < 3; k++)
	{
		bmins[k] = (a[k] < b[k] ? a[k] : b[k]) + mins[k];
		bmaxs[k] = (a[k] > b[k] ? a[k] : b[k]) + maxs[k];
	}
	const int num = trap->EntitiesInBox(bmins, bmaxs, touch, MAX_GENTITIES);
	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = &g_entities[touch[i]];
		if (hit->inuse && hit->r.linked && hit->classname && hit->r.contents & CONTENTS_TRIGGER
			&& !(hit->flags & FL_INACTIVE) && !Q_stricmp(hit->classname, "trigger_hurt"))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// qtrue: the jump he is about to make lands somewhere safe (or can't be judged)
static qboolean bot_jump_lands_safe(const bot_state_t* bs, const usercmd_t* ucmd)
{
	const gentity_t* ent = &g_entities[bs->client];
	const playerState_t* ps = &ent->client->ps;
	vec3_t pos = { 0 }, vel = { 0 }, fwd = { 0 }, right = { 0 }, ang = { 0 };
	const float gravity = ps->gravity > 0 ? (float)ps->gravity : g_gravity.value > 0 ? g_gravity.value : 800.0f;
	const float dt = BOT_JC_STEP_MS / 1000.0f;
	float safe_drop = bot_jumpSafeDrop.value;

	if (safe_drop < 64.0f)
	{
		safe_drop = 64.0f;
	}

	VectorCopy(ps->origin, pos);
	VectorCopy(ps->velocity, vel);
	vel[2] = 0;

	// his move keys: a jump from (nearly) standing still goes the way he is pressing at his run speed
	VectorSet(ang, 0, bs->viewangles[YAW], 0);
	AngleVectors(ang, fwd, right, NULL);
	{
		vec3_t wish = { 0 };
		VectorScale(fwd, (float)ucmd->forwardmove, wish);
		VectorMA(wish, (float)ucmd->rightmove, right, wish);
		wish[2] = 0;
		if (VectorNormalize(wish) > 0.0f && VectorLength(vel) < ps->speed * 0.5f)
		{
			VectorScale(wish, ps->speed > 0 ? (float)ps->speed : 250.0f, vel);
		}
	}
	vel[2] = ps->velocity[2] > 0 ? ps->velocity[2] + JUMP_VELOCITY : JUMP_VELOCITY;

	const float start_z = pos[2];

	for (int t = 0; t < BOT_JC_MAX_MS; t += BOT_JC_STEP_MS)
	{
		vec3_t next = { 0 };
		trace_t tr = { 0 };

		next[0] = pos[0] + vel[0] * dt;
		next[1] = pos[1] + vel[1] * dt;
		next[2] = pos[2] + vel[2] * dt - 0.5f * gravity * dt * dt;
		vel[2] -= gravity * dt;

		trap->Trace(&tr, pos, ent->r.mins, ent->r.maxs, next, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid)
		{
			return qtrue; // can't judge from here: leave it to him
		}
		if (bot_jc_hurt_between(pos, tr.endpos, ent->r.mins, ent->r.maxs))
		{
			return qfalse;
		}
		if (trap->PointContents(tr.endpos, bs->client) & (CONTENTS_LAVA | CONTENTS_SLIME))
		{
			return qfalse;
		}
		if (tr.fraction < 1.0f)
		{
			if (tr.plane.normal[2] >= 0.7f)
			{
				// landed
				return start_z - tr.endpos[2] > safe_drop ? qfalse : qtrue;
			}
			// a wall or a ceiling: slide along it
			const float into = DotProduct(vel, tr.plane.normal);
			VectorMA(vel, -1.001f * into, tr.plane.normal, vel);
			VectorCopy(tr.endpos, pos);
			continue;
		}
		VectorCopy(next, pos);
		if (start_z - pos[2] > safe_drop + 64.0f)
		{
			return qfalse; // already falling far too far
		}
	}
	return qfalse; // no floor within 2.5 s: a pit
}

// bot_jumpCheck: call his own jump off if it would end badly (after the other jump filters)
static void bot_jump_check(bot_state_t* bs, usercmd_t* ucmd)
{
	const int client = bs->client;
	const gentity_t* self = &g_entities[client];
	const playerState_t* ps = &self->client->ps;

	if (!bot_jumpCheck.integer || ucmd->upmove <= 0 || ps->groundEntityNum == ENTITYNUM_NONE
		|| ps->pm_flags & PMF_JUMP_HELD || self->waterlevel >= 2 || ps->eFlags & EF_JETPACK_ACTIVE
		|| ps->m_iVehicleNum)
	{
		return;
	}
	// a jump the route asks for, a held force jump or one he was told to make: as before
	if ((bs->wpCurrent && bs->wpCurrent->flags & WPFLAG_JUMP) || bs->jumpHoldTime > level.time
		|| bs->forceJumpChargeTime > level.time || bs->forceJumping > level.time || bs->forceMove_Up)
	{
		return;
	}
	if (bot_jc_until[client] <= level.time || bot_jc_until[client] - level.time > BOT_JC_HOLD_MS)
	{
		bot_jc_safe[client] = bot_jump_lands_safe(bs, ucmd);
		bot_jc_until[client] = level.time + BOT_JC_HOLD_MS;
	}
	if (!bot_jc_safe[client])
	{
		ucmd->upmove = 0;
		bs->jumpTime = 0;
	}
}

// ---- bot_movers: jump pads ----
#define BOT_MAX_PADS	64
static int bot_pad_ents[BOT_MAX_PADS];
static int bot_num_pads;
static int bot_pads_time = -1;		// when the list was made (made again every 5 s and on a new map)
static int bot_pad_time[MAX_CLIENTS];	// when he last touched a jump pad

static qboolean bot_on_jump_pad(const gentity_t* self)
{
	if (bot_pads_time < 0 || level.time < bot_pads_time || level.time - bot_pads_time > 5000)
	{
		gentity_t* push = NULL;
		bot_num_pads = 0;
		while ((push = G_Find(push, FOFS(classname), "trigger_push")) != NULL && bot_num_pads < BOT_MAX_PADS)
		{
			bot_pad_ents[bot_num_pads++] = push->s.number;
		}
		bot_pads_time = level.time;
	}
	for (int i = 0; i < bot_num_pads; i++)
	{
		const gentity_t* push = &g_entities[bot_pad_ents[i]];
		if (!push->inuse || !push->r.linked || push->flags & FL_INACTIVE)
		{
			continue;
		}
		if (self->r.absmax[0] >= push->r.absmin[0] && self->r.absmin[0] <= push->r.absmax[0]
			&& self->r.absmax[1] >= push->r.absmin[1] && self->r.absmin[1] <= push->r.absmax[1]
			&& self->r.absmax[2] >= push->r.absmin[2] && self->r.absmin[2] <= push->r.absmax[2])
		{
			return qtrue;
		}
	}
	return qfalse;
}

// thrown by a jump pad: hands off the keys until he lands
static void bot_jump_pad_flight(const bot_state_t* bs, usercmd_t* ucmd)
{
	const int client = bs->client;
	const gentity_t* self = &g_entities[client];

	if (!bot_movers.integer || bot_pad_time[client] > level.time)
	{
		bot_pad_time[client] = 0; // (off, or from an earlier map)
		if (!bot_movers.integer)
		{
			return;
		}
	}
	if (bot_on_jump_pad(self))
	{
		bot_pad_time[client] = level.time;
	}
	if (!bot_pad_time[client])
	{
		return;
	}
	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		if (level.time - bot_pad_time[client] > 300)
		{
			bot_pad_time[client] = 0; // landed
		}
		return;
	}
	if (level.time - bot_pad_time[client] > 4000)
	{
		bot_pad_time[client] = 0;
		return;
	}
	ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
}

// ---- bot_movers: lifts ----
static int bot_lift_ent[MAX_CLIENTS];		// the lift he is waiting for / riding (+1, 0 = none)
static int bot_lift_since[MAX_CLIENTS];
static int bot_lift_skip_ent[MAX_CLIENTS];	// a lift that didn't come (+1), let be until bot_lift_skip_until
static int bot_lift_skip_until[MAX_CLIENTS];

static qboolean bot_is_lift(const gentity_t* mover)
{
	if (!mover->inuse || !mover->r.linked || !mover->classname)
	{
		return qfalse;
	}
	if (!Q_stricmp(mover->classname, "func_plat"))
	{
		return qtrue;
	}
	if (!Q_stricmp(mover->classname, "func_door"))
	{
		// a door that moves (mostly) up and down
		const float dz = fabs(mover->pos2[2] - mover->pos1[2]);
		const float dxy = sqrt((mover->pos2[0] - mover->pos1[0]) * (mover->pos2[0] - mover->pos1[0])
			+ (mover->pos2[1] - mover->pos1[1]) * (mover->pos2[1] - mover->pos1[1]));
		return dz >= 80.0f && dxy <= 32.0f ? qtrue : qfalse;
	}
	return qfalse;
}

static qboolean bot_in_footprint(const gentity_t* mover, const vec3_t p, const float margin)
{
	return p[0] >= mover->r.absmin[0] - margin && p[0] <= mover->r.absmax[0] + margin
		&& p[1] >= mover->r.absmin[1] - margin && p[1] <= mover->r.absmax[1] + margin ? qtrue : qfalse;
}

// qtrue: stand still this frame (waiting for a lift, or riding one)
static qboolean bot_lift_wait(const bot_state_t* bs)
{
	const int client = bs->client;
	const gentity_t* self = &g_entities[client];
	const playerState_t* ps = &self->client->ps;

	if (!bot_movers.integer || !bs->wpCurrent)
	{
		bot_lift_ent[client] = 0;
		return qfalse;
	}

	// riding: he stands on a lift that is moving
	if (ps->groundEntityNum > 0 && ps->groundEntityNum < ENTITYNUM_WORLD)
	{
		const gentity_t* under = &g_entities[ps->groundEntityNum];
		if (bot_is_lift(under) && (under->moverState == MOVER_1TO2 || under->moverState == MOVER_2TO1))
		{
			bot_lift_ent[client] = under->s.number + 1;
			bot_lift_since[client] = level.time;
			return qtrue;
		}
	}

	const float dz = bs->wpCurrent->origin[2] - ps->origin[2];
	if (fabs(dz) < 80.0f)
	{
		bot_lift_ent[client] = 0;
		return qfalse;
	}

	// the next waypoint is over a lift near him
	gentity_t* lift = NULL;
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* m = &g_entities[i];
		if (m->s.eType != ET_MOVER || !bot_is_lift(m))
		{
			continue;
		}
		const float margin = !Q_stricmp(m->classname, "func_door") ? 64.0f : 20.0f;
		if (!bot_in_footprint(m, bs->wpCurrent->origin, margin) || !bot_in_footprint(m, ps->origin, 256.0f))
		{
			continue;
		}
		if (bot_lift_skip_ent[client] == i + 1 && bot_lift_skip_until[client] > level.time
			&& bot_lift_skip_until[client] - level.time <= 10000)
		{
			continue;
		}
		lift = m;
		break;
	}
	if (!lift)
	{
		bot_lift_ent[client] = 0;
		return qfalse;
	}
	if (bot_lift_ent[client] != lift->s.number + 1 || bot_lift_since[client] > level.time)
	{
		bot_lift_ent[client] = lift->s.number + 1;
		bot_lift_since[client] = level.time;
	}
	else if (level.time - bot_lift_since[client] > 10000)
	{
		// it doesn't come (a button works it?): let it be for a while
		bot_lift_skip_ent[client] = lift->s.number + 1;
		bot_lift_skip_until[client] = level.time + 10000;
		bot_lift_ent[client] = 0;
		return qfalse;
	}

	// at his level and standing still: get on
	const float feet = ps->origin[2] + self->r.mins[2];
	if ((lift->moverState == MOVER_POS1 || lift->moverState == MOVER_POS2) && fabs(lift->r.absmax[2] - feet) <= 24.0f)
	{
		return qfalse;
	}
	return qtrue; // it is away or on its way: wait for it
}

// ---- bot_aimBallistic: the speed of his own shots ----
typedef struct
{
	float speed;
	qboolean gravity;
	qboolean splash;
	float boost;	// upward speed the shot gets on top of the aim (thermals, the repeater's alt)
	int time;		// 0 = not seen yet
} botShot_t;
static botShot_t bot_shot[MAX_CLIENTS][WP_NUM_WEAPONS][2];
static int bot_shot_scan[MAX_CLIENTS];

static void bot_learn_shots(const bot_state_t* bs)
{
	const int client = bs->client;

	if (bot_shot_scan[client] > level.time && bot_shot_scan[client] - level.time <= 250)
	{
		return;
	}
	bot_shot_scan[client] = level.time + 250;
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		const gentity_t* m = &g_entities[i];
		if (!m->inuse || m->s.eType != ET_MISSILE || m->r.ownerNum != client
			|| m->s.weapon <= WP_NONE || m->s.weapon >= WP_NUM_WEAPONS
			|| level.time - m->s.pos.trTime > 1000 || (m->s.pos.trType != TR_LINEAR && m->s.pos.trType != TR_GRAVITY))
		{
			continue;
		}
		const int alt = m->s.eFlags & EF_ALT_FIRING ? 1 : 0;
		botShot_t* shot = &bot_shot[client][m->s.weapon][alt];
		const qboolean gravity = m->s.pos.trType == TR_GRAVITY ? qtrue : qfalse;
		float speed = VectorLength(m->s.pos.trDelta);
		float boost = 0.0f;
		if (gravity)
		{
			// the shot's rise beyond the aim: its upward speed less what the aim's pitch gave it
			vec3_t fwd = { 0 };
			AngleVectors(bs->viewangles, fwd, NULL, NULL);
			const float along = DotProduct(m->s.pos.trDelta, fwd);
			boost = m->s.pos.trDelta[2] - along * fwd[2];
			if (boost < 0.0f || boost > 300.0f)
			{
				boost = 0.0f;
			}
			if (along > 1.0f)
			{
				speed = along;
			}
		}
		if (speed < 100.0f)
		{
			continue;
		}
		shot->speed = shot->time ? shot->speed * 0.5f + speed * 0.5f : speed;
		shot->boost = shot->time ? shot->boost * 0.5f + boost * 0.5f : boost;
		shot->gravity = gravity;
		shot->splash = m->splashDamage > 0 && m->splashRadius > 0 ? qtrue : qfalse;
		shot->time = level.time;
	}
}

static const botShot_t* bot_known_shot(const bot_state_t* bs)
{
	const int weapon = bs->cur_ps.weapon;

	if (!bot_aimBallistic.integer || weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS || weapon == WP_SABER)
	{
		return NULL;
	}
	const botShot_t* shot = &bot_shot[bs->client][weapon][bs->doAltAttack ? 1 : 0];
	return shot->time ? shot : NULL;
}

// qtrue: bs->goalAngles aims his shot where it meets the target
static qboolean bot_ballistic_lead(bot_state_t* bs, const vec3_t headlevel)
{
	const gentity_t* target = bs->currentEnemy;
	const botShot_t* shot = bot_known_shot(bs);
	vec3_t offset = { 0 }, pred = { 0 }, aim = { 0 }, dir = { 0 }, ang = { 0 };
	float max_drop = 99999.0f;

	if (!shot || !target || !target->client)
	{
		return qfalse;
	}
	const playerState_t* tps = &target->client->ps;
	const qboolean airborne = tps->groundEntityNum == ENTITYNUM_NONE ? qtrue : qfalse;
	const float t_gravity = tps->gravity > 0 ? (float)tps->gravity : 800.0f;

	VectorSubtract(headlevel, tps->origin, offset); // the spot on him the caller picked

	if (airborne)
	{
		// how far he can fall before the floor stops him
		vec3_t down = { 0 };
		trace_t tr = { 0 };
		VectorCopy(tps->origin, down);
		down[2] -= 8192.0f;
		trap->Trace(&tr, tps->origin, target->r.mins, target->r.maxs, down, target->s.number, MASK_SOLID, qfalse, 0, 0);
		max_drop = tps->origin[2] - tr.endpos[2];
		if (max_drop < 0.0f)
		{
			max_drop = 0.0f;
		}
	}

	// two passes: the time to where he is, then to where he will be
	VectorAdd(tps->origin, offset, aim);
	float tof = Distance(bs->eye, aim) / shot->speed;
	for (int pass = 0; pass < 2; pass++)
	{
		if (tof > 1.5f)
		{
			tof = 1.5f;
		}
		VectorMA(tps->origin, tof, tps->velocity, pred);
		if (airborne)
		{
			float drop = 0.5f * t_gravity * tof * tof;
			if (drop > max_drop)
			{
				drop = max_drop;
			}
			pred[2] -= drop;
		}
		VectorAdd(pred, offset, aim);
		tof = Distance(bs->eye, aim) / shot->speed;
	}

	// a splash shot at a target on the ground: at his feet (when he can see the floor there)
	if (shot->splash && !airborne && bs->eye[2] > pred[2] + target->r.mins[2])
	{
		aim[2] = pred[2] + target->r.mins[2] + 4.0f;
	}

	// a shot that drops: aim up by the drop (less the rise it gets of its own)
	if (shot->gravity)
	{
		aim[2] += 0.5f * DEFAULT_GRAVITY * tof * tof - shot->boost * tof;
	}

	VectorSubtract(aim, bs->eye, dir);
	vectoangles(dir, ang);
	VectorCopy(ang, bs->goalAngles);
	return qtrue;
}

//offset the desired view angles with aim leading in mind
void bot_aim_leading(bot_state_t* bs, vec3_t headlevel, const float lead_amount)
{
	vec3_t predicted_spot = { 0 };
	vec3_t movement_vector = { 0 };
	vec3_t a = { 0 }, ang = { 0 };

	if (!bs->currentEnemy ||
		!bs->currentEnemy->client)
	{
		return;
	}

	bot_learn_shots(bs);
	if (bot_ballistic_lead(bs, headlevel))
	{
		return; // bot_aimBallistic: by his shot's flight time
	}

	if (!bs->frame_Enemy_Len)
	{
		return;
	}

	float vtotal = 0;

	if (bs->currentEnemy->client->ps.velocity[0] < 0)
	{
		vtotal += -bs->currentEnemy->client->ps.velocity[0];
	}
	else
	{
		vtotal += bs->currentEnemy->client->ps.velocity[0];
	}

	if (bs->currentEnemy->client->ps.velocity[1] < 0)
	{
		vtotal += -bs->currentEnemy->client->ps.velocity[1];
	}
	else
	{
		vtotal += bs->currentEnemy->client->ps.velocity[1];
	}

	if (bs->currentEnemy->client->ps.velocity[2] < 0)
	{
		vtotal += -bs->currentEnemy->client->ps.velocity[2];
	}
	else
	{
		vtotal += bs->currentEnemy->client->ps.velocity[2];
	}

	VectorCopy(bs->currentEnemy->client->ps.velocity, movement_vector);

	VectorNormalize(movement_vector);

	float x = 0.0f; //hardly calculated with an exact science, but it works

	if (vtotal > 400)
	{
		vtotal = 400;
	}

	if (vtotal)
	{
		x = bs->frame_Enemy_Len * 0.9 * lead_amount * (vtotal * 0.0012);
		//hardly calculated with an exact science, but it works
	}
	else
	{
		x = bs->frame_Enemy_Len * 0.9 * lead_amount; //hardly calculated with an exact science, but it works
	}

	predicted_spot[0] = headlevel[0] + movement_vector[0] * x;
	predicted_spot[1] = headlevel[1] + movement_vector[1] * x;
	predicted_spot[2] = headlevel[2] + movement_vector[2] * x;

	VectorSubtract(predicted_spot, bs->eye, a);
	vectoangles(a, ang);
	VectorCopy(ang, bs->goalAngles);
}

//wobble our aim around based on our sk1llz
static void bot_aim_offset_goal_angles(bot_state_t* bs)
{
	if (bs->skills.perfectaim)
	{
		bs->aimOffsetAmtYaw = 0.0f;
		bs->aimOffsetAmtPitch = 0.0f;

		return;
	}

	if (bs->aimOffsetTime > level.time)
	{
		int i = 0;
		if (bs->aimOffsetAmtYaw)
		{
			bs->goalAngles[YAW] += bs->aimOffsetAmtYaw;
		}

		if (bs->aimOffsetAmtPitch)
		{
			bs->goalAngles[PITCH] += bs->aimOffsetAmtPitch;
		}

		while (i <= 2)
		{
			if (bs->goalAngles[i] > 360)
			{
				bs->goalAngles[i] -= 360;
			}

			if (bs->goalAngles[i] < 0)
			{
				bs->goalAngles[i] += 360;
			}

			i++;
		}
		return;
	}

	float acc_val = bs->skills.accuracy / bs->settings.skill;

	if (bs->currentEnemy && bot_mind_tricked(bs->client, bs->currentEnemy->s.number))
	{
		//having to judge where they are by hearing them, so we should be quite inaccurate here
		acc_val *= 7;

		if (acc_val < 30)
		{
			acc_val = 30;
		}
	}

	if (bs->revengeEnemy && bs->revengeHateLevel &&
		bs->currentEnemy == bs->revengeEnemy)
	{
		//bot becomes more skilled as anger level raises
		acc_val = acc_val / bs->revengeHateLevel;
	}

	if (bs->currentEnemy && bs->frame_Enemy_Vis)
	{
		//assume our goal is aiming at the enemy, seeing as he's visible and all
		if (!bs->currentEnemy->s.pos.trDelta[0] &&
			!bs->currentEnemy->s.pos.trDelta[1] &&
			!bs->currentEnemy->s.pos.trDelta[2])
		{
			acc_val = 0; //he's not even moving, so he shouldn't really be hard to hit.
		}
		else
		{
			acc_val += acc_val * 0.25; //if he's moving he's this much harder to hit
		}

		if (g_entities[bs->client].s.pos.trDelta[0] ||
			g_entities[bs->client].s.pos.trDelta[1] ||
			g_entities[bs->client].s.pos.trDelta[2])
		{
			acc_val += acc_val * 0.15; //make it somewhat harder to aim if we're moving also
		}
	}

	if (acc_val > 90)
	{
		acc_val = 90;
	}
	if (acc_val < 1)
	{
		acc_val = 0;
	}

	if (!acc_val)
	{
		bs->aimOffsetAmtYaw = 0;
		bs->aimOffsetAmtPitch = 0;
		return;
	}

	if (rand() % 10 <= 5)
	{
		bs->aimOffsetAmtYaw = rand() % (int)acc_val;
	}
	else
	{
		bs->aimOffsetAmtYaw = -(rand() % (int)acc_val);
	}

	if (rand() % 10 <= 5)
	{
		bs->aimOffsetAmtPitch = rand() % (int)acc_val;
	}
	else
	{
		bs->aimOffsetAmtPitch = -(rand() % (int)acc_val);
	}

	bs->aimOffsetTime = level.time + rand() % 500 + 200;
}

//do we want to alt fire with this weapon?
static int should_secondary_fire(const bot_state_t* bs)
{
	const int weap = bs->cur_ps.weapon;

	if (bs->cur_ps.ammo[weaponData[weap].ammoIndex] < weaponData[weap].altEnergyPerShot)
	{
		return 0;
	}

	if (bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT && bs->cur_ps.weapon == WP_ROCKET_LAUNCHER)
	{
		const float held_time = level.time - bs->cur_ps.weaponChargeTime;

		float rTime = bs->cur_ps.rocketLockTime;

		if (rTime < 1)
		{
			rTime = bs->cur_ps.rocketLastValidTime;
		}

		if (held_time > 5000)
		{
			//just give up and release it if we can't manage a lock in 5 seconds
			return 2;
		}

		if (rTime > 0)
		{
			const int dif = (level.time - rTime) / (1200.0f / 16.0f);

			if (dif >= 10)
			{
				return 2;
			}
			if (bs->frame_Enemy_Len > 250)
			{
				return 1;
			}
		}
		else if (bs->frame_Enemy_Len > 250)
		{
			return 1;
		}
	}
	else if (bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT && level.time - bs->cur_ps.weaponChargeTime > bs->
		altChargeTime)
	{
		return 2;
	}
	else if (bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT)
	{
		return 1;
	}

	if (weap == WP_BRYAR_PISTOL && bs->frame_Enemy_Len < 300)
	{
		return 1;
	}
	if (weap == WP_BOWCASTER && bs->frame_Enemy_Len > 300)
	{
		return 1;
	}
	if ((weap == WP_REPEATER || weap == WP_Z6_ROTARY_CANNON) && bs->frame_Enemy_Len < 600 && bs->frame_Enemy_Len > 250)
	{
		return 1;
	}
	if (weap == WP_BLASTER && bs->frame_Enemy_Len < 300)
	{
		return 1;
	}
	if (weap == WP_NOGHRI_STICK && bs->frame_Enemy_Len < 80)
	{
		// up close: swing the stick
		return 1;
	}
	if (weap == WP_TUSKEN_RIFLE && bs->frame_Enemy_Len < 80)
	{
		// the tusken rifle: up close the alt fire bashes with the butt, further out the primary shoots
		return 1;
	}
	if (weap == WP_TUSKEN_STAFF && bs->frame_Enemy_Len > 80)
	{
		// the tusken staff: lunge in from a little further out, swing up close
		return 1;
	}
	if (weap == WP_ROCKET_LAUNCHER && bs->frame_Enemy_Len > 250)
	{
		return 1;
	}

	return 0;
}

// bot_aimHold: qtrue when his view is close enough to his aim (bs->goalAngles, just set to the enemy: called after
// bot_aim_offset_goal_angles - before that, goalAngles can still point at his next waypoint) for the shot to hit
static qboolean bot_aim_on_target(const bot_state_t* bs)
{
	vec3_t fwd = { 0 }, want = { 0 };

	if (!bot_aimHold.integer || !bs->currentEnemy
		|| bs->cur_ps.weaponstate == WEAPON_CHARGING || bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT)
	{
		return qtrue; // a held charge fires when let go: never cut it short
	}
	if (bot_get_weapon_range(bs) == BWEAPONRANGE_SABER || bot_get_weapon_range(bs) == BWEAPONRANGE_MELEE)
	{
		return qtrue; // guns only
	}
	const float dist = bs->frame_Enemy_Len;
	if (dist < 48.0f)
	{
		return qtrue;
	}
	AngleVectors(bs->viewangles, fwd, NULL, NULL);
	AngleVectors(bs->goalAngles, want, NULL, NULL);
	float dot = DotProduct(fwd, want);
	if (dot <= 0.0f)
	{
		return qfalse;
	}
	if (dot > 1.0f)
	{
		dot = 1.0f;
	}
	const float miss = dist * sqrtf(1.0f - dot * dot) / dot; // sideways, at the target's range
	float skill = bs->settings.skill;
	if (skill < 1.0f)
	{
		skill = 1.0f;
	}
	else if (skill > 5.0f)
	{
		skill = 5.0f;
	}
	float allowed = 16.0f + (5.0f - skill) * 6.0f;
	// a view that trails a moving target by a few degrees (as a player's does) may still fire
	const float trail = dist * tanf(DEG2RAD(5.0f + (5.0f - skill)));
	if (allowed < trail)
	{
		allowed = trail;
	}
	const int weapon = bs->cur_ps.weapon;
	if (weapon == WP_ROCKET_LAUNCHER || weapon == WP_THERMAL || weapon == WP_CONCUSSION
		|| (weapon == WP_FLECHETTE && bs->doAltAttack) || (weapon == WP_REPEATER && bs->doAltAttack))
	{
		allowed += 32.0f; // splash
	}
	return miss <= allowed ? qtrue : qfalse;
}

// Thermals (2026-11-26, after the Open Battlefront Project's BotHandleThermal; own code): a bot takes out and
// throws a thermal only with his enemy 256 - 800 away (not inside the blast with him), nothing solid within 96 on
// the way (it would bounce back at his feet) and, in team games, no teammate within 192 of the enemy.
static qboolean bot_thermal_ok(const bot_state_t* bs)
{
	vec3_t eorg = { 0 }, dir = { 0 }, end = { 0 }, start = { 0 };
	trace_t tr = { 0 };

	if (!bs->currentEnemy || bs->frame_Enemy_Len < 256.0f || bs->frame_Enemy_Len > 800.0f)
	{
		return qfalse;
	}
	VectorCopy(bs->currentEnemy->client ? bs->currentEnemy->client->ps.origin : bs->currentEnemy->r.currentOrigin, eorg);
	VectorCopy(bs->eye, start);
	VectorSubtract(eorg, start, dir);
	if (VectorNormalize(dir) < 1.0f)
	{
		return qfalse;
	}
	VectorMA(start, 96.0f, dir, end);
	trap->Trace(&tr, start, NULL, NULL, end, bs->client, MASK_SOLID, qfalse, 0, 0);
	if (tr.fraction < 1.0f || tr.startsolid)
	{
		return qfalse;
	}
	if (is_teamplay())
	{
		for (int i = 0; i < level.maxclients; i++)
		{
			const gentity_t* mate = &g_entities[i];

			if (i != bs->client && mate->inuse && mate->client && mate->health > 0
				&& OnSameTeam(&g_entities[bs->client], (gentity_t*)mate)
				&& DistanceSquared(mate->r.currentOrigin, eorg) < 192.0f * 192.0f)
			{
				return qfalse;
			}
		}
	}
	return qtrue;
}

static int combat_bot_ai(bot_state_t* bs)
{
	vec3_t eorg = { 0 };
	vec3_t a = { 0 };

	if (!bs->currentEnemy)
	{
		return 0;
	}

	// Get enemy origin (client or non-client)
	if (bs->currentEnemy->client)
	{
		VectorCopy(bs->currentEnemy->client->ps.origin, eorg);
	}
	else
	{
		VectorCopy(bs->currentEnemy->s.origin, eorg);
	}

	// Direction from our eye to enemy
	VectorSubtract(eorg, bs->eye, a);
	vectoangles(a, a);

	// Cache weapon range once
	const int weaponRange = bot_get_weapon_range(bs);

	// ------------------------------------------------------------
	// Close-range logic: saber / melee
	// ------------------------------------------------------------

	if (weaponRange == BWEAPONRANGE_SABER)
	{
		// Kick when slightly further (or as you tune it)
		if (bs->frame_Enemy_Len <= SABER_KICK_RANGE)
		{
			bs->doBotKick = 1;
		}
	}
	else if (weaponRange == BWEAPONRANGE_MELEE)
	{
		if (bs->frame_Enemy_Len <= BOT_MELEE_SWING_RANGE) // punches only within reach (MELEE_ATTACK_RANGE is the approach range)
		{
			bs->doAttack = 1;
		}
	}
	else
	{
		// --------------------------------------------------------
		// Ranged weapon logic
		// --------------------------------------------------------
		float fovcheck = 0.0f;

		if (bs->cur_ps.weapon == WP_THERMAL ||
			bs->cur_ps.weapon == WP_ROCKET_LAUNCHER)
		{
			// Be careful with explosives
			fovcheck = 40.0f;

			if (bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT &&
				bs->cur_ps.weapon == WP_ROCKET_LAUNCHER)
			{
				// While charging rockets, allow a bit more FOV
				fovcheck = 60.0f;
			}
		}
		else
		{
			fovcheck = 60.0f;
		}

		// While charging, allow very wide FOV
		if (bs->cur_ps.weaponstate == WEAPON_CHARGING ||
			bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT)
		{
			fovcheck = 160.0f;
		}

		// Very close → widen FOV
		if (bs->frame_Enemy_Len < 128.0f)
		{
			fovcheck *= 2.0f;
		}

		if (in_field_of_vision(bs->viewangles, fovcheck, a))
		{
			if (bs->cur_ps.weapon == WP_THERMAL)
			{
				// Thermal det logic
				if ((level.time - bs->cur_ps.weaponChargeTime < bs->frame_Enemy_Len * 2.0f &&
					level.time - bs->cur_ps.weaponChargeTime < 4000 &&
					bs->frame_Enemy_Len > 64.0f) ||
					(bs->cur_ps.weaponstate != WEAPON_CHARGING &&
						bs->cur_ps.weaponstate != WEAPON_CHARGING_ALT))
				{
					if (bs->cur_ps.weaponstate != WEAPON_CHARGING &&
						bs->cur_ps.weaponstate != WEAPON_CHARGING_ALT)
					{
						if (!bot_thermal_ok(bs))
						{
							// too close, a wall in the way or a teammate by him: no throw
						}
						else if (bs->frame_Enemy_Len > 512.0f &&
							bs->frame_Enemy_Len < 800.0f)
						{
							bs->doAltAttack = 1;
						}
						else
						{
							bs->doAttack = 1;
						}
					}

					if (bs->cur_ps.weaponstate == WEAPON_CHARGING)
					{
						bs->doAttack = 1;
					}
					else if (bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT)
					{
						bs->doAltAttack = 1;
					}
				}
			}
			else
			{
				const int sec_fire = should_secondary_fire(bs);

				if (bs->cur_ps.weaponstate != WEAPON_CHARGING_ALT &&
					bs->cur_ps.weaponstate != WEAPON_CHARGING)
				{
					bs->altChargeTime = Q_irand(500, 1000);
				}

				if (sec_fire == 1)
				{
					bs->doAltAttack = 1;
				}
				else if (sec_fire == 0)
				{
					if (bs->cur_ps.weapon != WP_THERMAL)
					{
						if (bs->cur_ps.weaponstate != WEAPON_CHARGING ||
							bs->altChargeTime > level.time - bs->cur_ps.weaponChargeTime)
						{
							bs->doAttack = 1;
						}
					}
					else
					{
						bs->doAttack = 1;
					}
				}

				if (sec_fire == 2)
				{
					// Released a charge
					return 1;
				}
			}
		}
	}

	return 0;
}

/*
==================
bot_sjeai 1 (2026-11-25): getting about with no waypoints (maps without a .wnt, or no waypoint in sight)

Replaces the old saber / gunner fallbacks (which walked saber bots to the map origin, picked a new spot while moving
and kept a blocked one while stuck, never went towards -x -y, walked gunners off ledges, and stood still whenever an
enemy was known). Ideas from the TaystJK "AI Improved Bots" fork (Niksata's BotFallbackNavigation / SmartExploration,
GPLv2), written again for SJE's bots.
	Where to go, in order: an enemy he can see; where his enemy was last seen (while he still remembers him); an item
	or spawn point (one he can see is preferred, ones near where he has just been are not); else the most open way out
	of where he stands, away from his own recent trail.
	How to get there: every 100 ms the way to the goal is probed 96 units ahead with his hull (steps up to 18 taken,
	the floor checked every 48 units: no floor within the safe drop, lava, slime or a trigger_hurt = blocked). Blocked
	ways are tried again 35, 70 and 105 degrees to either side, keeping to the side he turned to last (no flip-flop).
	A low wall or a gap with floor beyond is jumped (bot_jumpCheck still checks every jump of his own).
	Stuck (under 24 units in a second while trying to move): 1st time jump and turn the other way, 2nd time a new goal,
	3rd time a new goal and the old one is let be for 30 s.
0 = the old fallbacks.
==================
*/
#define BOT_EX_MAX_POI			128
#define BOT_EX_CRUMBS			8
#define BOT_EX_CRUMB_MS			2000
#define BOT_EX_STEER_MS			100
#define BOT_EX_STUCK_MS			1000
#define BOT_EX_GOAL_MS			15000
#define BOT_EX_BADGOAL_MS		30000
#define BOT_EX_ARRIVE			72.0f
#define BOT_EX_PROBE_STEP		48.0f
#define BOT_EX_STEER_PROBE		96.0f
#define BOT_EX_SCAN_PROBE		320.0f
#define BOT_EX_WALK_DROP		192.0f

enum
{
	BOT_EXG_NONE,
	BOT_EXG_ENEMY,
	BOT_EXG_LASTSEEN,
	BOT_EXG_POI,
	BOT_EXG_OPEN
};

typedef struct
{
	int levelStart;					// level.startTime this state belongs to
	vec3_t goal;
	int goalType;
	int goalUntil;
	vec3_t seenDone;				// the last-seen spot he already went to
	vec3_t badGoal;
	int badGoalUntil;
	float steerYaw;
	int steerUntil;
	int steerSide;					// 1 = right, -1 = left: the side tried first when the way is blocked
	int jumpWanted;
	vec3_t stuckPos;
	int stuckCheck;
	int stuckCount;
	vec3_t crumbs[BOT_EX_CRUMBS];
	int crumbNum;
	int crumbNext;
	int crumbTime;
} botExplore_t;

static botExplore_t bot_ex[MAX_CLIENTS];

static vec3_t bot_ex_poi[BOT_EX_MAX_POI];
static int bot_ex_poi_num;
static int bot_ex_poi_level = -1;

// items and spawn points of this map, once per map
static void bot_ex_build_poi(void)
{
	if (bot_ex_poi_level == level.startTime)
	{
		return;
	}
	bot_ex_poi_level = level.startTime;
	bot_ex_poi_num = 0;

	for (int i = MAX_CLIENTS; i < level.num_entities && bot_ex_poi_num < BOT_EX_MAX_POI; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (!ent->inuse || !ent->classname)
		{
			continue;
		}
		if (ent->s.eType == ET_ITEM || !Q_strncmp(ent->classname, "info_player_", 12)
			|| !Q_stricmp(ent->classname, "team_CTF_redspawn") || !Q_stricmp(ent->classname, "team_CTF_bluespawn")
			|| !Q_stricmp(ent->classname, "team_CTF_redplayer") || !Q_stricmp(ent->classname, "team_CTF_blueplayer"))
		{
			VectorCopy(ent->r.currentOrigin, bot_ex_poi[bot_ex_poi_num]);
			bot_ex_poi_num++;
		}
	}
}

// how close a spot is to his recent trail (0 = nowhere near, 1 = on it)
static float bot_ex_crumb_near(const botExplore_t* ex, const vec3_t spot)
{
	float nearest = 0.0f;

	for (int i = 0; i < ex->crumbNum; i++)
	{
		const float d = DistanceHorizontal(ex->crumbs[i], spot);
		if (d < 256.0f && 1.0f - d / 256.0f > nearest)
		{
			nearest = 1.0f - d / 256.0f;
		}
	}
	return nearest;
}

// qtrue: a bot can stand here (floor within the walking drop, no lava, slime or trigger_hurt)
static qboolean bot_ex_floor_safe(const gentity_t* self, const vec3_t at)
{
	trace_t tr = { 0 };
	vec3_t down = { 0 };
	float drop = bot_jumpSafeDrop.value;
	const vec3_t fmins = { -8.0f, -8.0f, 0.0f };
	const vec3_t fmaxs = { 8.0f, 8.0f, 8.0f };

	if (drop > BOT_EX_WALK_DROP || drop < 64.0f)
	{
		drop = BOT_EX_WALK_DROP;
	}
	VectorCopy(at, down);
	down[2] -= drop + 32.0f;

	trap->Trace(&tr, at, fmins, fmaxs, down, self->s.number, MASK_PLAYERSOLID | CONTENTS_LAVA | CONTENTS_SLIME, qfalse,
		0, 0);
	if (tr.startsolid || tr.allsolid)
	{
		return qtrue; // inside a step: the hull trace decides
	}
	if (tr.fraction >= 1.0f)
	{
		return qfalse; // no floor
	}
	if (tr.contents & (CONTENTS_LAVA | CONTENTS_SLIME)
		|| trap->PointContents(tr.endpos, self->s.number) & (CONTENTS_LAVA | CONTENTS_SLIME))
	{
		return qfalse;
	}
	if (bot_jc_hurt_between(at, tr.endpos, self->r.mins, self->r.maxs))
	{
		return qfalse;
	}
	return qtrue;
}

// walk a way ahead with his hull. Returns how far it is clear and safe; *jump: qtrue if what stops him can be jumped
static float bot_ex_probe(const gentity_t* self, const vec3_t from, const float yaw, const float max_dist,
	qboolean* jump)
{
	vec3_t fwd = { 0 }, ang = { 0 }, pos = { 0 }, mins = { 0 }, maxs = { 0 };
	float done = 0.0f;

	*jump = qfalse;
	VectorSet(ang, 0.0f, yaw, 0.0f);
	AngleVectors(ang, fwd, NULL, NULL);
	VectorCopy(self->r.mins, mins);
	VectorCopy(self->r.maxs, maxs);
	mins[2] += STEPSIZE; // steps are walked up
	if (maxs[2] < mins[2] + 1.0f)
	{
		maxs[2] = mins[2] + 1.0f;
	}
	VectorCopy(from, pos);

	while (done < max_dist)
	{
		trace_t tr = { 0 };
		vec3_t next = { 0 };

		VectorMA(pos, BOT_EX_PROBE_STEP, fwd, next);
		trap->Trace(&tr, pos, mins, maxs, next, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid)
		{
			return done;
		}
		if (tr.fraction < 1.0f)
		{
			// a wall: jumpable if it is clear 48 higher and there is floor on top
			trace_t up = { 0 };
			vec3_t hi = { 0 }, hinext = { 0 };

			VectorCopy(pos, hi);
			hi[2] += 48.0f;
			VectorCopy(next, hinext);
			hinext[2] += 48.0f;
			trap->Trace(&up, hi, mins, maxs, hinext, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
			if (!up.startsolid && !up.allsolid && up.fraction >= 1.0f && bot_ex_floor_safe(self, hinext))
			{
				*jump = qtrue;
			}
			return done + BOT_EX_PROBE_STEP * tr.fraction;
		}
		if (!bot_ex_floor_safe(self, next))
		{
			// a drop: jumpable if there is floor at about this height within 128 further on
			vec3_t over = { 0 };
			trace_t tr2 = { 0 };

			VectorMA(next, 128.0f, fwd, over);
			trap->Trace(&tr2, next, mins, maxs, over, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
			if (!tr2.startsolid && !tr2.allsolid && tr2.fraction >= 1.0f && bot_ex_floor_safe(self, over))
			{
				*jump = qtrue;
			}
			return done;
		}
		VectorCopy(next, pos);
		done += BOT_EX_PROBE_STEP;
	}
	return done;
}

static void bot_ex_set_goal(botExplore_t* ex, const vec3_t goal, const int type, const int ms)
{
	VectorCopy(goal, ex->goal);
	ex->goalType = type;
	ex->goalUntil = level.time + ms;
	ex->stuckCount = 0;
	ex->stuckCheck = 0;
}

// a new goal when he has none (no enemy to go for)
static void bot_ex_pick_goal(const bot_state_t* bs, botExplore_t* ex, const gentity_t* self)
{
	float best = -1.0f;
	vec3_t best_spot = { 0 };

	// 1. items and spawn points: up to 10 tried at random
	bot_ex_build_poi();
	if (bot_ex_poi_num > 0)
	{
		for (int n = 0; n < 10; n++)
		{
			const int i = Q_irand(0, bot_ex_poi_num - 1);
			const float d = DistanceHorizontal(bs->origin, bot_ex_poi[i]);
			vec3_t look = { 0 };
			vec3_t eye = { 0 };
			float score = 0.0f;

			if (d < 192.0f)
			{
				continue; // already here
			}
			if (ex->badGoalUntil > level.time && Distance(ex->badGoal, bot_ex_poi[i]) < 64.0f)
			{
				continue;
			}
			score = d < 2500.0f ? 1.0f : 2500.0f / d;
			score -= bot_ex_crumb_near(ex, bot_ex_poi[i]) * 0.75f;
			VectorCopy(bot_ex_poi[i], look);
			look[2] += 24.0f;
			VectorCopy(bs->eye, eye);
			if (org_visible(eye, look, bs->client))
			{
				score += 1.0f;
			}
			score += Q_flrand(0.0f, 0.5f);
			if (score > best)
			{
				best = score;
				VectorCopy(bot_ex_poi[i], best_spot);
			}
		}
		if (best > 0.5f)
		{
			bot_ex_set_goal(ex, best_spot, BOT_EXG_POI, BOT_EX_GOAL_MS);
			return;
		}
	}

	// 2. the most open way out of here, away from his recent trail
	{
		const float base = (float)Q_irand(0, 359);
		best = -1.0f;
		for (int n = 0; n < 8; n++)
		{
			const float yaw = AngleNormalize360(base + n * 45.0f);
			qboolean jump = qfalse;
			const float clear = bot_ex_probe(self, bs->origin, yaw, BOT_EX_SCAN_PROBE, &jump);
			vec3_t fwd = { 0 }, ang = { 0 }, end = { 0 };
			float score = 0.0f;

			VectorSet(ang, 0.0f, yaw, 0.0f);
			AngleVectors(ang, fwd, NULL, NULL);
			VectorMA(bs->origin, clear, fwd, end);
			score = clear / BOT_EX_SCAN_PROBE - bot_ex_crumb_near(ex, end) * 0.6f + Q_flrand(0.0f, 0.2f);
			if (jump)
			{
				score += 0.15f;
			}
			if (clear >= BOT_EX_PROBE_STEP && score > best)
			{
				best = score;
				VectorCopy(end, best_spot);
			}
		}
		if (best > -1.0f)
		{
			bot_ex_set_goal(ex, best_spot, BOT_EXG_OPEN, 6000);
			return;
		}
	}

	// 3. boxed in: turn round
	{
		vec3_t fwd = { 0 }, ang = { 0 }, end = { 0 };

		VectorSet(ang, 0.0f, AngleNormalize360(bs->viewangles[YAW] + 180.0f), 0.0f);
		AngleVectors(ang, fwd, NULL, NULL);
		VectorMA(bs->origin, 128.0f, fwd, end);
		bot_ex_set_goal(ex, end, BOT_EXG_OPEN, 2000);
	}
}

// bot_sjeai 1: sets goalPosition / goalAngles (and a jump) for the movement code. Always 0: he is not "lost"
static int bot_explore_navigation(bot_state_t* bs)
{
	gentity_t* self = &g_entities[bs->client];
	botExplore_t* ex = &bot_ex[bs->client];
	vec3_t to_goal = { 0 }, ang = { 0 }, fwd = { 0 };

	if (bs->client < 0 || bs->client >= MAX_CLIENTS || !self->client)
	{
		return 0;
	}
	if (ex->levelStart != level.startTime)
	{
		memset(ex, 0, sizeof(*ex));
		ex->levelStart = level.startTime;
		ex->steerSide = Q_irand(0, 1) ? 1 : -1;
	}

	// his recent trail
	if (ex->crumbTime < level.time)
	{
		VectorCopy(bs->origin, ex->crumbs[ex->crumbNext]);
		ex->crumbNext = (ex->crumbNext + 1) % BOT_EX_CRUMBS;
		if (ex->crumbNum < BOT_EX_CRUMBS)
		{
			ex->crumbNum++;
		}
		ex->crumbTime = level.time + BOT_EX_CRUMB_MS;
	}

	// ---- where to go ----
	if (bs->currentEnemy && bs->currentEnemy->client && bs->currentEnemy->health > 0 && bs->frame_Enemy_Vis
		&& !bs->currentEnemy->client->ps.fallingToDeath)
	{
		bot_ex_set_goal(ex, bs->currentEnemy->r.currentOrigin, BOT_EXG_ENEMY, 2000);
	}
	else if (bs->currentEnemy && bs->enemySeenTime > level.time && !VectorCompare(bs->lastEnemySpotted, vec3_origin)
		&& ex->goalType != BOT_EXG_LASTSEEN && DistanceHorizontal(bs->origin, bs->lastEnemySpotted) > BOT_EX_ARRIVE
		&& Distance(bs->lastEnemySpotted, ex->seenDone) > 64.0f)
	{
		bot_ex_set_goal(ex, bs->lastEnemySpotted, BOT_EXG_LASTSEEN, 8000);
	}
	else if (ex->goalType == BOT_EXG_NONE || ex->goalType == BOT_EXG_ENEMY || ex->goalUntil < level.time
		|| DistanceHorizontal(bs->origin, ex->goal) < BOT_EX_ARRIVE)
	{
		if (ex->goalType == BOT_EXG_LASTSEEN)
		{
			VectorCopy(ex->goal, ex->seenDone); // looked there: don't go back for the same spot
		}
		if (ex->goalType == BOT_EXG_POI && ex->goalUntil < level.time)
		{
			VectorCopy(ex->goal, ex->badGoal); // never got there
			ex->badGoalUntil = level.time + BOT_EX_BADGOAL_MS;
		}
		bot_ex_pick_goal(bs, ex, self);
	}

	// ---- stuck? ----
	if (ex->stuckCheck == 0)
	{
		VectorCopy(bs->origin, ex->stuckPos);
		ex->stuckCheck = level.time + BOT_EX_STUCK_MS;
	}
	else if (ex->stuckCheck < level.time)
	{
		if (DistanceHorizontal(bs->origin, ex->stuckPos) < 24.0f && self->client->ps.groundEntityNum != ENTITYNUM_NONE
			&& ex->goalType != BOT_EXG_ENEMY)
		{
			ex->stuckCount++;
			if (ex->stuckCount == 1)
			{
				ex->jumpWanted = 1;
				ex->steerSide = -ex->steerSide;
				ex->steerUntil = 0;
			}
			else
			{
				if (ex->stuckCount >= 3)
				{
					VectorCopy(ex->goal, ex->badGoal);
					ex->badGoalUntil = level.time + BOT_EX_BADGOAL_MS;
				}
				bot_ex_pick_goal(bs, ex, self);
			}
		}
		else
		{
			ex->stuckCount = 0;
		}
		VectorCopy(bs->origin, ex->stuckPos);
		ex->stuckCheck = level.time + BOT_EX_STUCK_MS;
	}

	// ---- which way: straight at the goal, or round what is in the way ----
	VectorSubtract(ex->goal, bs->origin, to_goal);
	to_goal[2] = 0.0f;
	if (VectorLength(to_goal) < 1.0f)
	{
		VectorCopy(bs->origin, bs->goalPosition);
		return 0;
	}
	if (ex->steerUntil < level.time)
	{
		const float want = vectoyaw(to_goal);
		static const float offsets[] = { 0.0f, 35.0f, 70.0f, 105.0f };
		qboolean found = qfalse;

		for (int o = 0; o < 4 && !found; o++)
		{
			for (int s = 0; s < (o ? 2 : 1) && !found; s++)
			{
				const int side = s == 0 ? ex->steerSide : -ex->steerSide;
				const float yaw = AngleNormalize360(want + offsets[o] * side);
				qboolean jump = qfalse;
				const float need = o ? 64.0f : BOT_EX_STEER_PROBE;
				const float clear = bot_ex_probe(self, bs->origin, yaw, BOT_EX_STEER_PROBE, &jump);

				if (clear >= need || (o == 0 && clear >= DistanceHorizontal(bs->origin, ex->goal)))
				{
					ex->steerYaw = yaw;
					found = qtrue;
					if (o)
					{
						ex->steerSide = side;
					}
				}
				else if (jump && clear < 32.0f)
				{
					ex->steerYaw = yaw;
					ex->jumpWanted = 1;
					found = qtrue;
				}
			}
		}
		if (!found)
		{
			ex->steerYaw = want; // nothing better: push on and let the stuck check deal with it
		}
		ex->steerUntil = level.time + BOT_EX_STEER_MS;
	}

	// ---- hand it to the movement code ----
	VectorSet(ang, 0.0f, ex->steerYaw, 0.0f);
	AngleVectors(ang, fwd, NULL, NULL);
	VectorMA(bs->origin, 96.0f, fwd, bs->goalPosition);
	if (ex->goalType != BOT_EXG_ENEMY)
	{
		bs->goalAngles[PITCH] = 0.0f;
		bs->goalAngles[YAW] = ex->steerYaw;
		bs->goalAngles[ROLL] = 0.0f;
	}
	if (ex->jumpWanted)
	{
		if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && bs->jumpTime < level.time)
		{
			bot_obstacle_jump_time[bs->client] = level.time + 400; // something in the way: this jump is allowed
			bs->jumpTime = level.time + 100;
		}
		ex->jumpWanted = 0;
	}
	return 0;
}

static int gunner_bot_fallback_navigation(bot_state_t* bs)
{
	const int client = bs->cur_ps.clientNum;

	if (bot_sjeai.integer & BOT_SJEAI_EXPLORE)
	{
		return bot_explore_navigation(bs);
	}

	vec3_t b_angle = { 0 }, fwd = { 0 }, trto = { 0 }, mins = { 0 }, maxs = { 0 };
	trace_t tr = { 0 };

	// If we see an enemy, just push forward aggressively
	if (bs->currentEnemy && bs->frame_Enemy_Vis)
	{
		trap->EA_MoveForward(client);
		return 0;
	}

	// Collision bounds
	mins[0] = -15; mins[1] = -15; mins[2] = 0;
	maxs[0] = 15; maxs[1] = 15; maxs[2] = 32;

	// Ensure pitch/roll are neutral
	bs->goalAngles[PITCH] = 0;
	bs->goalAngles[ROLL] = 0;

	// If we are still in a "turn lock", keep using the chosen yaw
	if (bs->fallbackTurnTime > level.time)
	{
		bs->goalAngles[YAW] = bs->fallbackTurnYaw;
	}
	else
	{
		// Time to pick a new random direction
		bs->fallbackTurnYaw = rand() % 360;
		bs->fallbackTurnTime = level.time + 600; // commit for 600ms
		bs->goalAngles[YAW] = bs->fallbackTurnYaw;
	}

	// Build forward vector from goalAngles
	VectorCopy(bs->goalAngles, b_angle);
	AngleVectors(b_angle, fwd, NULL, NULL);

	// Trace 16 units ahead
	trto[0] = bs->origin[0] + fwd[0] * 16;
	trto[1] = bs->origin[1] + fwd[1] * 16;
	trto[2] = bs->origin[2] + fwd[2] * 16;

	trap->Trace(&tr, bs->origin, mins, maxs, trto, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction == 1.0f)
	{
		// Path is clear → move forward
		trap->EA_MoveForward(client);
	}
	else
	{
		// Blocked → force immediate new direction next frame
		bs->fallbackTurnTime = 0;
	}

	return 0;
}

static int saber_bot_fallback_navigation(bot_state_t* bs)
{
	vec3_t b_angle = { 0 }, fwd = { 0 }, trto = { 0 }, mins = { 0 }, maxs = { 0 };
	trace_t tr = { 0 };
	vec3_t a = { 0 }, ang = { 0 };

	if (bot_sjeai.integer & BOT_SJEAI_EXPLORE)
	{
		return bot_explore_navigation(bs);
	}

	if (bs->currentEnemy && bs->frame_Enemy_Vis)
	{
		trap->EA_MoveForward(bs->client);
	}

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = 0;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 32;

	bs->goalAngles[PITCH] = 0;
	bs->goalAngles[ROLL] = 0;

	VectorCopy(bs->goalAngles, b_angle);

	AngleVectors(b_angle, fwd, NULL, NULL);

	if (bs->currentEnemy && bs->currentEnemy->health > 0
		&& bs->currentEnemy->client->ps.fallingToDeath == 0
		&& bs->frame_Enemy_Vis
		&& bs->currentEnemy->health > 0)
	{
		// head toward any enimies.
		VectorCopy(bs->currentEnemy->r.currentOrigin, trto);
	}
	else
	{
		// No current enemy. Randomize. Fallback code.
		if (next_point[bs->entityNum] < level.time
			|| VectorDistance(bs->goalPosition, bs->origin) < 64
			|| !(bs->velocity[0] < 32
				&& bs->velocity[1] < 32
				&& bs->velocity[2] < 32
				&& bs->velocity[0] > -32
				&& bs->velocity[1] > -32
				&& bs->velocity[2] > -32))
		{
			// Ready for a new point.
			const int choice = rand() % 4;
			qboolean found = qfalse;
			int tries = 0;

			//bounded: with the bot origin in solid or not a number no point is ever visible
			//and the server hung here forever (fix from MD 9)
			while (found == qfalse && tries++ < 256)
			{
				if (choice == 2)
				{
					trto[0] = bs->origin[0] - rand() % 1000;
					trto[1] = bs->origin[1] + rand() % 1000;
				}
				else if (choice == 3)
				{
					trto[0] = bs->origin[0] + rand() % 1000;
					trto[1] = bs->origin[1] - rand() % 1000;
				}
				else if (choice == 4)
				{
					trto[0] = bs->origin[0] - rand() % 1000;
					trto[1] = bs->origin[1] - rand() % 1000;
				}
				else
				{
					trto[0] = bs->origin[0] + rand() % 1000;
					trto[1] = bs->origin[1] + rand() % 1000;
				}

				trto[2] = bs->origin[2];

				if (org_visible(bs->origin, trto, -1))
					found = qtrue;
			}

			if (found == qfalse)
			{
				//nothing visible this frame, keep the old goal and try again next frame
				VectorCopy(bs->goalPosition, trto);
			}
			else
			{
				next_point[bs->entityNum] = level.time + 2000 + rand() % 5 * 1000;
			}
		}
		else
		{
			// Still moving to the last point.
			trap->EA_MoveForward(bs->client);
		}
	}

	// Set the angles forward for checks.
	VectorSubtract(trto, bs->origin, a);
	vectoangles(a, ang);
	VectorCopy(ang, bs->goalAngles);

	trap->Trace(&tr, bs->origin, mins, maxs, trto, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		// Visible point.
		if (check_fall_by_vectors(bs->origin, ang, &g_entities[bs->entityNum]) == qtrue)
		{
			// We would fall.
			VectorCopy(bs->origin, bs->goalPosition); // Stay still.
		}
		else
		{
			// Try to walk to "trto" if we won't fall.
			VectorCopy(trto, bs->goalPosition); // Original.

			VectorSubtract(bs->goalPosition, bs->origin, a);
			vectoangles(a, ang);
			VectorCopy(ang, bs->goalAngles);

			bot_change_view_angles(bs, bs->goalAngles[YAW]);
		}
	}
	else
	{
		int tries = 0;

		while (check_fall_by_vectors(bs->origin, ang, &g_entities[bs->entityNum]) == qtrue && tries <= bot_thinklevel.
			integer)
		{
			// Keep trying until we get something valid? Too much CPU maybe?
			bs->goalAngles[YAW] = rand() % 360; // Original.
			bot_change_view_angles(bs, bs->goalAngles[YAW]);
			tries++;

			bs->goalAngles[PITCH] = 0;
			bs->goalAngles[ROLL] = 0;

			VectorCopy(bs->goalAngles, b_angle);

			AngleVectors(b_angle, fwd, NULL, NULL);

			VectorCopy(b_angle, ang);

			trto[0] = bs->origin[0] + rand() % 4 * 64;
			trto[1] = bs->origin[1] + rand() % 4 * 64;
			trto[2] = bs->origin[2];

			VectorCopy(trto, bs->goalPosition); // Move to new goal.
		}

		if (tries > bot_thinklevel.integer)
		{
			// Ran out of random attempts.
			gunner_bot_fallback_navigation(bs);
		}
	}

	return 1; // Success!
}

/*
==================
BotTryAnotherWeapon
==================
*/
static int BotTryAnotherWeapon(bot_state_t* bs)
{
	int i = 1;

	while (i < WP_NUM_WEAPONS)
	{
		if (bs->cur_ps.ammo[weaponData[i].ammoIndex] >= weaponData[i].energyPerShot &&
			BG_HasWeapon(bs->cur_ps.stats, i))
		{
			bs->virtualWeapon = i;
			bot_select_weapon(bs->client, i);
			return 1;
		}

		i++;
	}

	if (bs->cur_ps.weapon != 1 && bs->virtualWeapon != 1)
	{
		//should always have this.. shouldn't we?
		bs->virtualWeapon = 1;
		bot_select_weapon(bs->client, 1);
		return 1;
	}

	return 0;
}

/*
==================
bot_select_ideal_weapon
==================
*/

static qboolean bot_weapon_selectable(const bot_state_t* bs, const int weapon)
{
	// ------------------------------------------------------------
	// WP_NONE is never selectable
	// ------------------------------------------------------------
	if (weapon == WP_NONE)
	{
		return qfalse;
	}

	// ------------------------------------------------------------
	// Check if bot has the weapon and enough ammo
	// ------------------------------------------------------------
	if (bs->cur_ps.ammo[weaponData[weapon].ammoIndex] >= weaponData[weapon].energyPerShot &&
		(BG_HasWeapon(bs->cur_ps.stats, weapon)))
	{
		return qtrue;
	}

	return qfalse;
}

static int bot_select_ideal_weapon(bot_state_t* bs)
{
	int bestweight = -1;
	int bestweapon = 0;

	int i = 0;

	while (i < WP_NUM_WEAPONS)
	{
		if (bs->cur_ps.ammo[weaponData[i].ammoIndex] >= weaponData[i].energyPerShot &&
			bs->botWeaponWeights[i] > bestweight &&
			BG_HasWeapon(bs->cur_ps.stats, i))
		{
			if (i == WP_THERMAL)
			{
				//special case..
				if (bot_thermal_ok(bs))
				{
					bestweight = bs->botWeaponWeights[i];
					bestweapon = i;
				}
			}
			else
			{
				bestweight = bs->botWeaponWeights[i];
				bestweapon = i;
			}
		}

		i++;
	}

	if (bs->currentEnemy && bs->frame_Enemy_Len < 300 && BG_HasWeapon(bs->cur_ps.stats, WP_SABER))
	{
		bestweapon = WP_SABER;
		bestweight = 1;
	}

	if (bs->currentEnemy &&
		bs->frame_Enemy_Len > 300 &&
		bs->currentEnemy->client &&
		bs->currentEnemy->client->ps.weapon != WP_SABER &&
		bestweapon == WP_SABER)
	{
		// Enemy is far away and using a ranged weapon.
		// We are a saber-only class. Close the distance.

		// Set spacing mode to CLOSE (0 = HOLD, 1 = BACKUP, 2 = CLOSE)
		bs->spacingState = 2;

		// Force movement toward the enemy
		bs->forceMove_Forward = 1;
		bs->forceMove_Right = 0;
		bs->forceMove_Up = 0;

		// Set the goal position to the enemy's current location
		VectorCopy(bs->currentEnemy->r.currentOrigin, bs->goalPosition);

		// Keep saber selected
		bestweight = 1;
	}

	if (bestweight != -1 && bs->cur_ps.weapon != bestweapon && bs->virtualWeapon != bestweapon)
	{
		bs->virtualWeapon = bestweapon;
		bot_select_weapon(bs->client, bestweapon);
		return 1;
	}

	return 0;
}

//override our standard weapon choice with a melee weapon
static int bot_select_melee(bot_state_t* bs)
{
	if (bs->cur_ps.weapon != 1 && bs->virtualWeapon != 1)
	{
		bs->virtualWeapon = 1;
		bot_select_weapon(bs->client, 1);
		return 1;
	}

	return 0;
}

//See if we our in love with the potential bot.
static int get_love_level(const bot_state_t* bs, const bot_state_t* love)
{
	int i = 0;

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		//There is no love in 1-on-1
		return 0;
	}

	if (!bs || !love || !g_entities[love->client].client)
	{
		return 0;
	}

	if (!bs->lovednum)
	{
		return 0;
	}

	if (!bot_attachments.integer)
	{
		return 1;
	}

	const char* lname = g_entities[love->client].client->pers.netname;

	if (!lname)
	{
		return 0;
	}

	while (i < bs->lovednum)
	{
		if (strcmp(bs->loved[i].name, lname) == 0)
		{
			return bs->loved[i].level;
		}

		i++;
	}

	return 0;
}

//Our loved one was killed. We must become infuriated!
static void bot_loved_one_died(bot_state_t* bs, const bot_state_t* loved, const int lovelevel)
{
	if (!loved->lastHurt || !loved->lastHurt->client ||
		loved->lastHurt->s.number == loved->client)
	{
		return;
	}

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		//There is no love in 1-on-1
		return;
	}

	if (!is_teamplay())
	{
		if (lovelevel < 2)
		{
			return;
		}
	}
	else if (OnSameTeam(&g_entities[bs->client], loved->lastHurt))
	{
		//don't hate teammates no matter what
		return;
	}

	if (loved->client == loved->lastHurt->s.number)
	{
		return;
	}

	if (bs->client == loved->lastHurt->s.number)
	{
		//oops!
		return;
	}

	if (!bot_attachments.integer)
	{
		return;
	}

	if (!pass_loved_one_check(bs, loved->lastHurt))
	{
		//a loved one killed a loved one.. you cannot hate them
		bs->chatObject = loved->lastHurt;
		bs->chatAltObject = &g_entities[loved->client];
		BotDoChat(bs, "LovedOneKilledLovedOne", 0);
		return;
	}

	if (bs->revengeEnemy == loved->lastHurt)
	{
		if (bs->revengeHateLevel < bs->loved_death_thresh)
		{
			bs->revengeHateLevel++;

			if (bs->revengeHateLevel == bs->loved_death_thresh)
			{
				//broke into the highest anger level
				//CHAT: Hatred section
				bs->chatObject = loved->lastHurt;
				bs->chatAltObject = NULL;
				BotDoChat(bs, "Hatred", 1);
			}
		}
	}
	else if (bs->revengeHateLevel < bs->loved_death_thresh - 1)
	{
		//only switch hatred if we don't hate the existing revenge-enemy too much
		//CHAT: BelovedKilled section
		bs->chatObject = &g_entities[loved->client];
		bs->chatAltObject = loved->lastHurt;
		BotDoChat(bs, "BelovedKilled", 0);
		bs->revengeHateLevel = 0;
		bs->revengeEnemy = loved->lastHurt;
	}
}

static void bot_death_notify(const bot_state_t* bs)
{
	//in case someone has an emotional attachment to us, we'll notify them
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		if (botstates[i] && botstates[i]->lovednum)
		{
			int ltest = 0;
			while (ltest < botstates[i]->lovednum)
			{
				if (strcmp(level.clients[bs->client].pers.netname, botstates[i]->loved[ltest].name) == 0)
				{
					bot_loved_one_died(botstates[i], bs, botstates[i]->loved[ltest].level);
					break;
				}

				ltest++;
			}
		}

		i++;
	}
}

//perform strafe trace checks
static void strafe_tracing(bot_state_t* bs)
{
	vec3_t mins = { 0 }, maxs = { 0 };
	vec3_t right = { 0 }, rorg = { 0 }, drorg = { 0 };
	trace_t tr = { 0 };

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -22;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 32;

	AngleVectors(bs->viewangles, NULL, right, NULL);

	if (bs->meleeStrafeDir)
	{
		rorg[0] = bs->origin[0] - right[0] * 32;
		rorg[1] = bs->origin[1] - right[1] * 32;
		rorg[2] = bs->origin[2] - right[2] * 32;
	}
	else
	{
		rorg[0] = bs->origin[0] + right[0] * 32;
		rorg[1] = bs->origin[1] + right[1] * 32;
		rorg[2] = bs->origin[2] + right[2] * 32;
	}

	trap->Trace(&tr, bs->origin, mins, maxs, rorg, bs->client, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction != 1)
	{
		bs->meleeStrafeDisable = level.time + Q_irand(500, 1500);
	}

	VectorCopy(rorg, drorg);

	drorg[2] -= 32;

	trap->Trace(&tr, rorg, NULL, NULL, drorg, bs->client, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction == 1)
	{
		//this may be a dangerous ledge, so don't strafe over it just in case
		bs->meleeStrafeDisable = level.time + Q_irand(500, 1500);
	}
}

//doing primary weapon fire
static int prim_firing(const bot_state_t* bs)
{
	// ------------------------------------------------------------
	// Force-only bot class: never fires primary weapon
	// ------------------------------------------------------------
	if (g_entities[bs->client].client &&
		(g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER ||
			g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER))
	{
		return 0; // explicit qfalse
	}

	// ------------------------------------------------------------
	// Original behaviour preserved
	// ------------------------------------------------------------
	if (bs->cur_ps.weaponstate != WEAPON_CHARGING &&
		bs->doAttack)
	{
		return 1;
	}

	if (bs->cur_ps.weaponstate == WEAPON_CHARGING &&
		!bs->doAttack)
	{
		return 1;
	}

	return 0;
}

//should we keep our primary weapon from firing?
static int keep_prim_from_firing(bot_state_t* bs)
{
	// ------------------------------------------------------------
	// Force-only bot class: prevent all primary weapon firing
	// ------------------------------------------------------------
	if (g_entities[bs->client].client &&
		(g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER ||
			g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER))
	{
		bs->doAttack = 0; // ensure no firing state remains
		return 0;
	}

	// ------------------------------------------------------------
	// Original behaviour preserved
	// ------------------------------------------------------------
	if (bs->cur_ps.weaponstate != WEAPON_CHARGING &&
		bs->doAttack)
	{
		bs->doAttack = 0;
	}

	if (bs->cur_ps.weaponstate == WEAPON_CHARGING &&
		!bs->doAttack)
	{
		bs->doAttack = 1;
	}

	return 0;
}

//doing secondary weapon fire
static int alt_firing(const bot_state_t* bs)
{
	if (bs->cur_ps.weaponstate != WEAPON_CHARGING_ALT &&
		bs->doAltAttack)
	{
		return 1;
	}

	if (bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT &&
		!bs->doAltAttack)
	{
		return 1;
	}

	return 0;
}

//should we keep our alt from firing?
static int keep_alt_from_firing(bot_state_t* bs)
{
	if (bs->cur_ps.weaponstate != WEAPON_CHARGING_ALT &&
		bs->doAltAttack)
	{
		bs->doAltAttack = 0;
	}

	if (bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT &&
		!bs->doAltAttack)
	{
		bs->doAltAttack = 1;
	}

	return 0;
}

//Try not to shoot our friends in the back. Or in the face. Or anywhere, really.
static gentity_t* check_for_friend_in_lof(const bot_state_t* bs)
{
	vec3_t fwd = { 0 };
	vec3_t trfrom = { 0 }, trto = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };
	trace_t tr = { 0 };

	mins[0] = -3;
	mins[1] = -3;
	mins[2] = -3;

	maxs[0] = 3;
	maxs[1] = 3;
	maxs[2] = 3;

	AngleVectors(bs->viewangles, fwd, NULL, NULL);

	VectorCopy(bs->eye, trfrom);

	trto[0] = trfrom[0] + fwd[0] * 2048;
	trto[1] = trfrom[1] + fwd[1] * 2048;
	trto[2] = trfrom[2] + fwd[2] * 2048;

	trap->Trace(&tr, trfrom, mins, maxs, trto, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.fraction != 1 && tr.entityNum <= MAX_CLIENTS)
	{
		gentity_t* trent = &g_entities[tr.entityNum];

		if (trent && trent->client)
		{
			if (is_teamplay() && OnSameTeam(&g_entities[bs->client], trent))
			{
				return trent;
			}

			if (trent->s.number < MAX_CLIENTS && botstates[trent->s.number] && get_love_level(bs, botstates[trent->s.number]) > 1)
			{
				return trent;
			}
		}
	}

	return NULL;
}

static void bot_scan_for_leader(bot_state_t* bs)
{
	//bots will only automatically obtain a leader if it's another bot using this method.
	int i = 0;

	if (bs->isSquadLeader)
	{
		return;
	}

	while (i < MAX_CLIENTS)
	{
		gentity_t* ent = &g_entities[i];

		if (ent && ent->client && botstates[i] && botstates[i]->isSquadLeader && bs->client != i)
		{
			if (OnSameTeam(&g_entities[bs->client], ent))
			{
				bs->squadLeader = ent;
				break;
			}
			if (get_love_level(bs, botstates[i]) > 1 && !is_teamplay())
			{
				//ignore love status regarding squad leaders if we're in teamplay
				bs->squadLeader = ent;
				break;
			}
		}

		i++;
	}
}

//w3rd to the p33pz.
static void bot_reply_greetings(const bot_state_t* bs)
{
	int i = 0;
	int numhello = 0;

	while (i < MAX_CLIENTS)
	{
		if (botstates[i] &&
			botstates[i]->canChat &&
			i != bs->client)
		{
			botstates[i]->chatObject = &g_entities[bs->client];
			botstates[i]->chatAltObject = NULL;
			if (BotDoChat(botstates[i], "ResponseGreetings", 0))
			{
				numhello++;
			}
		}

		if (numhello > 3)
		{
			//don't let more than 4 bots say hello at once
			return;
		}

		i++;
	}
}

//try to move in to grab a nearby flag
static void ctf_flag_movement(bot_state_t* bs)
{
	const gentity_t* desired_drop = NULL;
	vec3_t a = { 0 }, mins = { 0 }, maxs = { 0 };
	trace_t tr = { 0 };

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -7;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 7;

	if (bs->wantFlag && bs->wantFlag->flags & FL_DROPPED_ITEM)
	{
		if (bs->staticFlagSpot[0] == bs->wantFlag->s.pos.trBase[0] &&
			bs->staticFlagSpot[1] == bs->wantFlag->s.pos.trBase[1] &&
			bs->staticFlagSpot[2] == bs->wantFlag->s.pos.trBase[2])
		{
			VectorSubtract(bs->origin, bs->wantFlag->s.pos.trBase, a);

			if (VectorLength(a) <= BOT_FLAG_GET_DISTANCE)
			{
				VectorCopy(bs->wantFlag->s.pos.trBase, bs->goalPosition);
				return;
			}
			bs->wantFlag = NULL;
		}
		else
		{
			bs->wantFlag = NULL;
		}
	}
	else if (bs->wantFlag)
	{
		bs->wantFlag = NULL;
	}

	if (flagRed && flagBlue)
	{
		if (bs->wpDestination == flagRed ||
			bs->wpDestination == flagBlue)
		{
			int diddrop = 0;
			if (bs->wpDestination == flagRed && droppedRedFlag && droppedRedFlag->flags & FL_DROPPED_ITEM &&
				droppedRedFlag->classname && strcmp(droppedRedFlag->classname, "freed") != 0)
			{
				desired_drop = droppedRedFlag;
				diddrop = 1;
			}
			if (bs->wpDestination == flagBlue && droppedBlueFlag && droppedBlueFlag->flags & FL_DROPPED_ITEM &&
				droppedBlueFlag->classname && strcmp(droppedBlueFlag->classname, "freed") != 0)
			{
				desired_drop = droppedBlueFlag;
				diddrop = 1;
			}

			if (diddrop && desired_drop)
			{
				VectorSubtract(bs->origin, desired_drop->s.pos.trBase, a);

				if (VectorLength(a) <= BOT_FLAG_GET_DISTANCE)
				{
					trap->Trace(&tr, bs->origin, mins, maxs, desired_drop->s.pos.trBase, bs->client, MASK_SOLID, qfalse,
						0, 0);

					if (tr.fraction == 1 || tr.entityNum == desired_drop->s.number)
					{
						VectorCopy(desired_drop->s.pos.trBase, bs->goalPosition);
						VectorCopy(desired_drop->s.pos.trBase, bs->staticFlagSpot);
					}
				}
			}
		}
	}
}

//see if we want to make our detpacks blow up
static void bot_check_det_packs(bot_state_t* bs)
{
	gentity_t* dp = NULL;
	gentity_t* my_det = NULL;
	vec3_t a = { 0 };

	while ((dp = G_Find(dp, FOFS(classname), "detpack")) != NULL)
	{
		if (dp && dp->parent && dp->parent->s.number == bs->client)
		{
			my_det = dp;
			break;
		}
	}

	if (!my_det)
	{
		return;
	}

	if (!bs->currentEnemy || !bs->currentEnemy->client || !bs->frame_Enemy_Vis)
	{
		//require the enemy to be visilbe just to be fair..
		//unless..
		if (bs->currentEnemy && bs->currentEnemy->client &&
			level.time - bs->plantContinue < 5000)
		{
			//it's a fresh plant (within 5 seconds) so we should be able to guess
			goto stillmadeit;
		}
		return;
	}

stillmadeit:

	VectorSubtract(bs->currentEnemy->client->ps.origin, my_det->s.pos.trBase, a);
	const float en_len = VectorLength(a);

	VectorSubtract(bs->origin, my_det->s.pos.trBase, a);
	const float my_len = VectorLength(a);

	if (en_len > my_len)
	{
		return;
	}

	if (en_len < BOT_PLANT_BLOW_DISTANCE && org_visible(bs->currentEnemy->client->ps.origin, my_det->s.pos.trBase,
		bs->currentEnemy->s.number))
	{
		//we could just call the "blow all my detpacks" function here, but I guess that's cheating.
		bs->plantKillEmAll = level.time + 500;
	}
}

/*
==================
BotBuyItem
==================
*/
static qboolean bot_buy_item(bot_state_t* bs, const char* msg)
{
	gentity_t* botEnt = &g_entities[bs->client];

	if (!bs)
	{
		return qfalse;
	}

	// Cannot buy while dead
	if (bs->cur_ps.stats[STAT_HEALTH] <= 0)
	{
		return qfalse;
	}

	if (!g_AllowBotBuyItem.integer)
	{
		return qfalse;
	}

	if (bs->cur_ps.weapon == WP_SABER)
	{
		return qfalse;
	}

	if (bs->cur_ps.weapon == WP_MELEE)
	{
		return qfalse;
	}

	// Purchase cooldown
	if (level.time < bs->nextPurchase)
	{
		return qfalse;
	}

	bs->nextPurchase = level.time + 10000; // 10 seconds

	// Loop through buylist
	for (int i = 0; bg_buylist[i].text; i++)
	{
		// Require full prefix match, not just 1 letter
		if (Q_stricmpn(msg, bg_buylist[i].text, strlen(bg_buylist[i].text)) == 0)
		{
			// Check money
			if (bs->cur_ps.persistant[PERS_SCORE] < bg_buylist[i].price)
			{
				// Allow retry sooner if too expensive
				bs->nextPurchase = level.time + 6000;
				return qfalse;
			}

			int tag = bg_buylist[i].giTag;
			int type = bg_buylist[i].giType;
			int quantity = bg_buylist[i].quantity;
			int cost = bg_buylist[i].price;

			switch (type)
			{
				// ------------------------------------------------------------
				// WEAPON
				// ------------------------------------------------------------
			case IT_WEAPON:
				if (tag <= WP_NONE || tag >= WP_NUM_WEAPONS)
				{
					return qfalse;
				}

				// Already have weapon
				if (BG_HasWeapon(bs->cur_ps.stats, tag))
				{
					return qfalse;
				}

				// Give weapon
				BG_GiveWeapon(bs->cur_ps.stats, tag);

				// Fallthrough to ammo purchase for this weapon
				tag = (unsigned)tag < WP_NUM_WEAPONS ? weaponData[tag].ammoIndex : AMMO_NONE;
				// fallthrough

			// ------------------------------------------------------------
			// AMMO
			// ------------------------------------------------------------
			case IT_AMMO:
				if (tag == AMMO_NONE)
				{
					// Buy ammo for current weapon
					const int weapon = bs->cur_ps.weapon;

					if (weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS)
					{
						return qfalse;
					}

					const int ammo = weaponData[weapon].ammoIndex;

					if (ammo <= AMMO_NONE || ammo >= AMMO_MAX)
					{
						return qfalse;
					}

					// Find matching ammo entry in buylist
					for (int i1 = 0; bg_buylist[i1].text; i1++)
					{
						if (bg_buylist[i1].giType == IT_AMMO &&
							bg_buylist[i1].giTag == ammo)
						{
							tag = ammo;
							cost = bg_buylist[i1].price;   // FIXED
							quantity = bg_buylist[i1].quantity;
							break;
						}
					}
				}

				if (tag <= AMMO_NONE || tag >= AMMO_MAX)
				{
					return qfalse;
				}

				// Add ammo
				if (bs->cur_ps.ammo[tag] < ammoData[tag].max)
				{
					bs->cur_ps.ammo[tag] += quantity;

					if (bs->cur_ps.ammo[tag] > ammoData[tag].max)
					{
						bs->cur_ps.ammo[tag] = ammoData[tag].max;
					}
				}
				else
				{
					return qfalse; // full
				}
				break;

				// ------------------------------------------------------------
				// ARMOR
				// ------------------------------------------------------------
			case IT_ARMOR:
			{
				int value = bs->cur_ps.stats[STAT_ARMOR];
				const int max = 100 + 25 * tag; // your formula

				if (value >= max)
				{
					return qfalse;
				}

				value += quantity;
				if (value > max)
				{
					value = max;
				}

				bs->cur_ps.stats[STAT_ARMOR] = value;
			}
			break;

			// ------------------------------------------------------------
			// HEALTH
			// ------------------------------------------------------------
			case IT_HEALTH:
			{
				int value = bs->cur_ps.stats[STAT_HEALTH];
				const int max = bs->cur_ps.stats[STAT_MAX_HEALTH] + (25 * tag);

				if (value >= max)
				{
					return qfalse;
				}

				value += quantity;
				if (value > max)
				{
					value = max;
				}

				bs->cur_ps.stats[STAT_HEALTH] = value;
				g_entities[bs->client].health = value;
			}
			break;

			// ------------------------------------------------------------
			// HOLDABLE
			// ------------------------------------------------------------
			case IT_HOLDABLE:
				if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & (1 << tag))
				{
					return qfalse;
				}

				bs->cur_ps.stats[STAT_HOLDABLE_ITEM] =
					BG_GetItemIndexByTag(tag, IT_HOLDABLE);

				bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] |= (1 << tag);
				break;

				// ------------------------------------------------------------
				// Unsupported types
				// ------------------------------------------------------------
			case IT_POWERUP:
			case IT_PERSISTANT_POWERUP:
			case IT_TEAM:
				return qfalse;

			default:
				return qfalse;
			}

			// Deduct cost
			if (cost > 0)
			{
				bs->cur_ps.persistant[PERS_SCORE] -= cost;
			}

			// ------------------------------------------------------------
			// Fake item pickup event
			// ------------------------------------------------------------
			int j = 0;
			for (j = 0; j < bg_numItems; j++)
			{
				if (bg_itemlist[j].giType != bg_buylist[i].giType)
				{
					continue;
				}

				if (bg_buylist[i].giType == IT_HEALTH ||
					bg_buylist[i].giType == IT_ARMOR)
				{
					break;
				}

				if (bg_itemlist[j].giTag == bg_buylist[i].giTag)
				{
					break;
				}
			}

			if (j >= 0 && j < bg_numItems) // FIXED
			{
				gentity_t* te = G_TempEntity(g_entities[bs->client].s.pos.trBase, EV_ITEM_PICKUP);
				te->s.eventParm = te - g_entities;
				te->s.modelIndex = j;
				te->s.number = bs->client;

				NPC_SetAnim(botEnt, SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				G_SoundOnEnt(botEnt, CHAN_WEAPON, "sound/weapons/reload.mp3");
			}

			return qtrue;
		}
	}

	return qfalse;
}

//see if it would be beneficial at this time to use one of our inv items
static int bot_use_inventory_item(bot_state_t* bs)
{
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_MEDPAC)
	{
		if (g_entities[bs->client].health <= 75)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_MEDPAC, IT_HOLDABLE);
			goto wantuseitem;
		}
	}
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_MEDPAC_BIG)
	{
		if (g_entities[bs->client].health <= 50)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_MEDPAC_BIG, IT_HOLDABLE);
			goto wantuseitem;
		}
	}
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_SEEKER)
	{
		if (bs->currentEnemy && bs->frame_Enemy_Vis)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_SEEKER, IT_HOLDABLE);
			goto wantuseitem;
		}
	}
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_SPHERESHIELD)
	{
		if (bs->currentEnemy && bs->frame_Enemy_Vis)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_SPHERESHIELD, IT_HOLDABLE);
			goto wantuseitem;
		}
	}
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_SENTRY_GUN)
	{
		if (bs->currentEnemy && bs->frame_Enemy_Vis)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_SENTRY_GUN, IT_HOLDABLE);
			goto wantuseitem;
		}
	}
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_SHIELD)
	{
		if (bs->currentEnemy && bs->frame_Enemy_Vis && bs->runningToEscapeThreat)
		{
			//this will (hopefully) result in the bot placing the shield down while facing
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_SHIELD, IT_HOLDABLE);
			goto wantuseitem;
		}
	}

	// The Boba Fett classes use their jetpack and flamethrower in bot_boba_think / bot_boba_flight_cmd
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK && bs->cur_ps.jetpackFuel > 30 && !bot_is_jet_class(bs))
	{
		if (bs->currentEnemy && bs->frame_Enemy_Vis && bs->runningToEscapeThreat)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_JETPACK, IT_HOLDABLE);
			goto wantuseitem;
		}
		if (bs->currentEnemy && bs->frame_Enemy_Vis)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_JETPACK, IT_HOLDABLE);
			goto wantuseitem;
		}
		if (bs->iHaveNoIdeaWhereIAmGoing)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_JETPACK, IT_HOLDABLE);
			goto wantuseitem;
		}
		if (bs->cur_ps.groundEntityNum == ENTITYNUM_NONE)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_JETPACK, IT_HOLDABLE);
			goto wantuseitem;
		}
		if (g_entities[bs->client].health <= 75)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_JETPACK, IT_HOLDABLE);
			goto wantuseitem;
		}
	}
	// (an "if", not "else if": a bot with a jetpack too can still use the flamethrower)
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_FLAMETHROWER && !bot_is_boba_class(bs))
	{
		if (bs->currentEnemy && bs->frame_Enemy_Len <= MELEE_ATTACK_RANGE)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_FLAMETHROWER, IT_HOLDABLE);
			goto wantuseitem;
		}
		if (bs->currentEnemy && bs->frame_Enemy_Len <= MELEE_ATTACK_RANGE && bs->cur_ps.groundEntityNum ==
			ENTITYNUM_NONE)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_FLAMETHROWER, IT_HOLDABLE);
			goto wantuseitem;
		}
		if (bs->currentEnemy && bs->frame_Enemy_Len <= MELEE_ATTACK_RANGE && g_entities[bs->client].health <= 50)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_FLAMETHROWER, IT_HOLDABLE);
			goto wantuseitem;
		}
	}
	if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_CLOAK
		&& !PM_SaberInAttack(bs->cur_ps.saberMove)
		&& !bs->cur_ps.powerups[PW_CLOAKED]
		&& !(bs->cur_ps.communicatingflags & 1 << CF_CLOAK_CHARGE_RESTRICTION))
	{
		if (bs->currentEnemy && bs->frame_Enemy_Vis && bs->frame_Enemy_Len <= 1000)
		{
			bs->cur_ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_CLOAK, IT_HOLDABLE);
			goto wantuseitem;
		}
	}

	return 0;

wantuseitem:
	level.clients[bs->client].ps.stats[STAT_HOLDABLE_ITEM] = bs->cur_ps.stats[STAT_HOLDABLE_ITEM];

	return 1;
}

//trace forward to see if we can plant a detpack or something
static int bot_surface_near(const bot_state_t* bs)
{
	trace_t tr = { 0 };
	vec3_t fwd = { 0 };

	AngleVectors(bs->viewangles, fwd, NULL, NULL);

	fwd[0] = bs->origin[0] + fwd[0] * 64;
	fwd[1] = bs->origin[1] + fwd[1] * 64;
	fwd[2] = bs->origin[2] + fwd[2] * 64;

	trap->Trace(&tr, bs->origin, NULL, NULL, fwd, bs->client, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction != 1)
	{
		return 1;
	}

	return 0;
}

//could we block projectiles from the weapon potentially with a light saber?
static int bot_weapon_blockable(const int weapon)
{
	switch (weapon)
	{
	case WP_STUN_BATON:
	case WP_MELEE:
	case WP_TUSKEN_STAFF:
		return 0;
	case WP_DISRUPTOR:
		return 0;
	case WP_DEMP2:
		return 0;
	case WP_ROCKET_LAUNCHER:
		return 0;
	case WP_THERMAL:
		return 0;
	case WP_TRIP_MINE:
		return 0;
	case WP_DET_PACK:
		return 0;
	default:
		return 1;
	}
}

void Cmd_EngageDuel_f(gentity_t* ent);
void Cmd_ToggleSaber_f(gentity_t* ent);

//movement overrides
void bot_set_forced_movement(const int bot, const int forward, const int right, const int up)
{
	bot_state_t* bs = botstates[bot];

	if (!bs)
	{
		//not a bot
		return;
	}

	if (forward != -1)
	{
		if (bs->forceMove_Forward)
		{
			bs->forceMove_Forward = 0;
		}
		else
		{
			bs->forceMove_Forward = forward;
		}
	}
	if (right != -1)
	{
		if (bs->forceMove_Right)
		{
			bs->forceMove_Right = 0;
		}
		else
		{
			bs->forceMove_Right = right;
		}
	}
	if (up != -1)
	{
		if (bs->forceMove_Up)
		{
			bs->forceMove_Up = 0;
		}
		else
		{
			bs->forceMove_Up = up;
		}
	}
}

//check to see if the bot should switch player
qboolean switch_siege_ideal_class(const bot_state_t* bs, const char* idealclass)
{
	char cmp[MAX_STRING_CHARS] = { 0 };
	int i = 0;

	while (idealclass[i])
	{
		int j = 0;
		while (idealclass[i] && idealclass[i] != '|')
		{
			cmp[j] = idealclass[i];
			i++;
			j++;
		}
		cmp[j] = 0;

		if (numberof_siege_specific_class(g_entities[bs->client].client->sess.siegeDesiredTeam, cmp))
		{
			//found a player that can hack this trigger
			return qfalse;
		}

		if (idealclass[i] != '|')
		{
			//reached the end, so, switch to a unit that can hack this trigger.
			siegeClass_t* hold_class = BG_SiegeFindClassByName(cmp);
			if (hold_class)
			{
				trap->EA_Command(bs->client, va("siegeclass \"%s\"\n", hold_class->name));
				return qtrue;
			}
			return qfalse;
		}
		i++;
	}

	return qfalse;
}

//find a numberof a specific class on a team.
int numberof_siege_specific_class(const int team, const char* classname)
{
	int num_players = 0;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (ent && ent->client && ent->client->pers.connected == CON_CONNECTED
			&& ent->client->sess.siegeClass && ent->client->sess.siegeDesiredTeam == team)
		{
			if (strcmp(ent->client->sess.siegeClass, classname) == 0)
			{
				num_players++;
			}
		}
	}
	return num_players;
}

//has the bot select the siege class with the fewest number of players on this team.
static void select_best_siege_class(const int clientNum, const qboolean force_join)
{
	int best_num = MAX_CLIENTS;
	int best_base_class = -1;

	if (clientNum < 0 || clientNum > MAX_CLIENTS)
	{
		//bad clientNum
		return;
	}

	for (int i = 0; i < SPC_MAX; i++)
	{
		const int x = numberof_siege_basic_classes(g_entities[clientNum].client->sess.siegeDesiredTeam, i);
		if (x < best_num)
		{
			//this class has fewer players.
			best_num = x;
			best_base_class = i;
		}
	}

	if (best_base_class != -1)
	{
		//found one, join that class
		siegeClass_t* hold_class = BG_GetClassOnBaseClass(g_entities[clientNum].client->sess.siegeDesiredTeam,
			best_base_class, 0);
		if (Q_stricmp(g_entities[clientNum].client->sess.siegeClass, hold_class->name)
			|| force_join)
		{
			//we're not already this class.
			trap->EA_Command(clientNum, va("siegeclass \"%s\"\n", hold_class->name));
		}
	}
}

static qboolean bot_should_jump_to_enemy(bot_state_t* bs, float xy, qboolean will_fall)
{
	const gentity_t* enemy = bs->currentEnemy;

	if (!enemy || !enemy->client || enemy->health <= 0)
		return qfalse;

	// Never jump if saber-walking
	if (bs->cur_ps.weapon == WP_SABER && bs->doWalk)
		return qfalse;

	// Never jump if it risks falling
	if (will_fall)
		return qfalse;

	// Never jump if already jumping
	if (bs->BOTjumpState > JS_WAITING)
		return qfalse;

	// Only follow an enemy that is standing somewhere higher/lower (a ledge). An enemy in mid-jump is just
	// "above us" for a moment: don't mirror the jump, keep facing them and wait for them to land.
	if (enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
		return qfalse;

	// Jetpack bots prefer flight, not jumps
	const qboolean hasJetpack =
		(bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & (1 << HI_JETPACK));

	const float dz = enemy->r.currentOrigin[2] - bs->origin[2];

	// Enemy above us
	if (dz > 32 && xy < 300)
	{
		if (hasJetpack)
			return qfalse; // jetpack will handle vertical chase
		return qtrue;
	}

	// Enemy below us
	if (dz < -32 && xy > 1000)
	{
		if (hasJetpack)
			return qfalse; // jetpack handles descent
		return qtrue;
	}

	return qfalse;
}

// ------------------------------------------------------------
// Bot Fall‑Landing Prediction & Roll Preparation
// ------------------------------------------------------------
static void Bot_CheckFallLanding(bot_state_t* bs)
{
	// Must have a valid client entity
	if (!bs || bs->client < 0)
	{
		return;
	}

	const gentity_t* ent = &g_entities[bs->client];

	// --------------------------------------------------------
	// 1. Detect if bot has been airborne long enough
	// --------------------------------------------------------
	// If lastOnGround + 350ms < now → bot has been falling for a while
	const qboolean longFall =
		(bs->cur_ps.lastOnGround + 350 < level.time) ? qtrue : qfalse;

	if (longFall == qfalse)
	{
		return;
	}

	// --------------------------------------------------------
	// 2. Check if this is NOT a safe Force Jump landing
	// --------------------------------------------------------
	// If forceJumpZStart == 0 → not a force jump
	// OR if bot is below the jump start height → falling, not landing safely
	const qboolean unsafeForceJump =
		((!bs->cur_ps.fd.forceJumpZStart) ||
			(bs->origin[2] < bs->cur_ps.fd.forceJumpZStart))
		? qtrue : qfalse;

	if (unsafeForceJump == qfalse)
	{
		return;
	}

	// --------------------------------------------------------
	// 3. Determine fall speed
	// --------------------------------------------------------
	// the falling speed (down) - the full speed counted running and dashing too, so a bot running or dashing down
	// stairs crouched for a roll landing at every step
	const float speed = -bs->cur_ps.velocity[2];

	if (speed <= 0.0f)
	{// not falling
		return;
	}

	// Dynamic danger threshold:
	// speed >= (100 + health) AND not using saber
	// OR speed >= 700 (always dangerous)
	const qboolean dangerousFall =
		(((speed >= (100.0f + ent->health)) &&
			(bs->virtualWeapon != WP_SABER)) ||
			(speed >= 700.0f))
		? qtrue : qfalse;

	if (dangerousFall == qfalse)
	{
		return;
	}

	// --------------------------------------------------------
	// 4. Switch to saber or melee to allow roll‑landing
	// --------------------------------------------------------
	if (bs->virtualWeapon != WP_SABER)
	{
		// Try saber first
		const qboolean switchedToSaber =
			bot_select_choice_weapon(bs, WP_SABER, 1) ? qtrue : qfalse;

		if (switchedToSaber == qfalse)
		{
			// Try melee as fallback
			bot_select_choice_weapon(bs, WP_MELEE, 1);
		}
	}

	// --------------------------------------------------------
	// 5. If bot now has saber/melee, prepare crouch‑roll
	// --------------------------------------------------------
	const qboolean canRoll =
		((bs->virtualWeapon == WP_SABER) ||
			(bs->virtualWeapon == WP_MELEE))
		? qtrue : qfalse;

	if (canRoll == qtrue)
	{
		// Force crouch for 300ms → triggers roll on landing
		bs->duckTime = level.time + 300;

		// If bot is not moving, force forward movement
		if (!bs->lastucmd.forwardmove && !bs->lastucmd.rightmove)
		{
			trap->EA_MoveForward(bs->client);
		}
	}
}

/*
===========================================================================
Bots on vehicles (bot_vehicles 1), like singleplayer's NPCs (AI_Vehicle.cpp): a bot after an enemy that sees a free
swoop (any speeder, or a tauntaun or the like) near him runs to it and gets on, then rides it at his enemy - where he
will be in a moment - running him down and swinging at him as he passes. With nobody to go after for a while he gets
off again. (Ships and walkers are left alone: the space maps' ships have their own pilots, ai_fighter.c.)
===========================================================================
*/

#define BOT_VEH_SEARCH_DIST	1000.0f	// how far a bot looks for a free vehicle
#define BOT_VEH_USE_DIST	110.0f	// close enough to get on
#define BOT_VEH_REACH_TIME	8000	// a bot that cannot get to his vehicle in this long gives up on it

static int bot_veh_target[MAX_CLIENTS]; // the vehicle a bot runs to (+1, 0: none)
static int bot_veh_target_time[MAX_CLIENTS]; // until when he tries to get to it
static int bot_veh_skip[MAX_CLIENTS]; // one he gave up on (+1), until bot_veh_skip_time
static int bot_veh_skip_time[MAX_CLIENTS];
static int bot_veh_search_time[MAX_CLIENTS]; // when he looks for one next
static int bot_veh_idle_time[MAX_CLIENTS]; // riding with nobody to go after since when
static qboolean bot_veh_riding[MAX_CLIENTS]; // (for the developer messages: he was riding last think)

// a vehicle a bot can ride: a speeder or an animal, alive, nobody on it
static qboolean bot_vehicle_free(const gentity_t* veh)
{
	if (!veh->inuse || !veh->client || veh->s.eType != ET_NPC || veh->s.NPC_class != CLASS_VEHICLE || !veh->m_pVehicle
		|| !veh->m_pVehicle->m_pVehicleInfo || veh->health <= 0 || veh->m_pVehicle->m_pPilot
		|| veh->m_pVehicle->m_iBoarding)
	{
		return qfalse;
	}
	const int type = veh->m_pVehicle->m_pVehicleInfo->type;
	return type == VH_SPEEDER || type == VH_ANIMAL;
}

/*
===========================================================================
Bots in the space ships (ai_fighter.c): on a map with the ships' walk file (deathstar_trench_v1 / v2) a bot on foot
walks to a free ship standing in a hangar (his team's, or with no teams the nearest), along the hangar's walk
points, and gets in. From then on the fighter AI flies the ship for him (G_FighterAI_BotCmd, where his moves are
sent) and his own AI does nothing, until the ship is destroyed. With no free ship he plays on foot as usual.
===========================================================================
*/
#define BOT_FIGHTER_REACH_TIME	30000	// a bot that cannot get to his ship in this long is put in it

extern qboolean G_FighterAI_BotFighterMap(void);
extern gentity_t* G_FighterAI_BotShip(const gentity_t* bot, gentity_t* current);
extern void G_FighterAI_WalkGoal(const vec3_t pos, const gentity_t* ship, vec3_t goal);
extern qboolean G_FighterAI_BotAtShip(const gentity_t* bot, const gentity_t* ship);
extern qboolean G_FighterAI_BotBoard(gentity_t* bot, gentity_t* ship);
extern qboolean G_FighterAI_BotFlying(const gentity_t* bot);
extern void G_FighterAI_BotCmd(gentity_t* bot, usercmd_t* cmd);

static int bot_fighter_ship[MAX_CLIENTS]; // the ship a bot walks to (+1, 0: none)
static int bot_fighter_since[MAX_CLIENTS]; // since when

static qboolean bot_fighter_ai(bot_state_t* bs)
{
	gentity_t* bot = &g_entities[bs->client];
	const int n = bs->client;
	if (!G_FighterAI_BotFighterMap() || !bot->inuse || !bot->client || bot->health <= 0)
	{
		bot_fighter_ship[n] = 0;
		return qfalse;
	}
	if (bot->client->ps.m_iVehicleNum)
	{
		// in a ship the fighter AI flies for him: his own AI rests (G_FighterAI_BotCmd sends the ship's moves)
		bot_fighter_ship[n] = 0;
		if (G_FighterAI_BotFlying(bot))
		{
			bs->noUseTime = level.time + 5000; // (use would throw him out)
			return qtrue;
		}
		return qfalse;
	}

	gentity_t* current = bot_fighter_ship[n] ? &g_entities[bot_fighter_ship[n] - 1] : NULL;
	gentity_t* ship = G_FighterAI_BotShip(bot, current);
	if (!ship)
	{
		bot_fighter_ship[n] = 0;
		return qfalse; // no free ship: on foot as usual
	}
	if (ship != current)
	{
		bot_fighter_ship[n] = ship->s.number + 1;
		bot_fighter_since[n] = level.time;
		if (trap->Cvar_VariableIntegerValue("developer"))
		{
			Com_Printf("bot %s walks to %s %d\n", bot->client->pers.netname, ship->NPC_type, ship->s.number);
		}
	}

	// next to it (or too long on the way): in
	if (G_FighterAI_BotAtShip(bot, ship) || level.time - bot_fighter_since[n] > BOT_FIGHTER_REACH_TIME)
	{
		if (G_FighterAI_BotBoard(bot, ship))
		{
			bot_fighter_ship[n] = 0;
			bs->noUseTime = level.time + 5000;
			return qtrue;
		}
	}

	// walk there along the hangar's walk points
	vec3_t goal = { 0 }, dir = { 0 };
	G_FighterAI_WalkGoal(bs->origin, ship, goal);
	VectorSubtract(goal, bs->origin, dir);
	dir[2] = 0.0f;
	vectoangles(dir, bs->goalAngles);
	bs->goalAngles[PITCH] = 0.0f;
	move_toward_ideal_angles(bs);
	if (VectorNormalize(dir) > 8.0f)
	{
		trap->EA_Move(bs->client, dir, 5000.0f);
	}
	bs->noUseTime = level.time + 5000;
	return qtrue;
}

static qboolean bot_vehicle_ai(bot_state_t* bs)
{
	// the space ships first (bot_fighter_ai: on the maps with the ships' walk)
	if (bot_fighter_ai(bs))
	{
		return qtrue;
	}
	if (!bot_vehicles.integer)
	{
		return qfalse;
	}
	gentity_t* bot = &g_entities[bs->client];
	const int n = bs->client;
	if (!bot->inuse || !bot->client || bot->health <= 0)
	{
		bot_veh_target[n] = 0;
		return qfalse;
	}

	if (bot->client->ps.m_iVehicleNum)
	{
		// riding
		gentity_t* veh = &g_entities[bot->client->ps.m_iVehicleNum];
		bot_veh_target[n] = 0;
		if (!veh->inuse || !veh->client || !veh->m_pVehicle || !veh->m_pVehicle->m_pVehicleInfo
			|| veh->m_pVehicle->m_pPilot != (bgEntity_t*)bot)
		{
			return qfalse; // a passenger
		}
		const int type = veh->m_pVehicle->m_pVehicleInfo->type;
		if (type != VH_SPEEDER && type != VH_ANIMAL)
		{
			return qfalse;
		}
		bs->noUseTime = level.time + 5000; // no pressing use: that throws a rider off (TryUse)
		if (!bot_veh_riding[n] && trap->Cvar_VariableIntegerValue("developer"))
		{
			Com_Printf("bot %s rides %s %d\n", bot->client->pers.netname, veh->NPC_type, veh->s.number);
		}
		bot_veh_riding[n] = qtrue;

		const int e = scan_for_enemies(bs);
		if (e != -1)
		{
			bs->currentEnemy = &g_entities[e];
			bs->enemySeenTime = level.time + ENEMY_FORGET_MS;
		}
		const gentity_t* enemy = bs->currentEnemy;
		if (!enemy || !enemy->inuse || !enemy->client || enemy->health <= 0)
		{
			// nobody to go after: coast, and after a while get off (use: a rider's use throws him off, TryUse)
			if (!bot_veh_idle_time[n])
			{
				bot_veh_idle_time[n] = level.time;
			}
			else if (level.time - bot_veh_idle_time[n] > 4000)
			{
				bot_veh_idle_time[n] = 0;
				trap->EA_Use(bs->client);
				if (trap->Cvar_VariableIntegerValue("developer"))
				{
					Com_Printf("bot %s has nobody to go after: gets off\n", bot->client->pers.netname);
				}
			}
			return qtrue;
		}
		bot_veh_idle_time[n] = 0;

		// at where he will be in a moment (one on a vehicle too goes fast)
		vec3_t ahead = { 0 }, dir = { 0 };
		VectorMA(enemy->client->ps.origin, 0.4f, enemy->client->ps.velocity, ahead);
		VectorSubtract(ahead, veh->client->ps.origin, dir);
		dir[2] = 0.0f;
		const float dist = VectorNormalize(dir);
		vectoangles(dir, bs->goalAngles);
		bs->goalAngles[PITCH] = 0.0f;
		move_toward_ideal_angles(bs);

		// throttle all the time: a vehicle standing still does not turn, so one that has gone past him swings round at
		// speed and comes back
		trap->EA_MoveForward(bs->client);
		// close: swing (or shoot) at him as he passes
		if (dist < 350.0f)
		{
			trap->EA_Attack(bs->client);
		}
		return qtrue;
	}
	bot_veh_idle_time[n] = 0;
	bot_veh_riding[n] = qfalse;

	// on foot: only when after somebody
	const gentity_t* enemy = bs->currentEnemy;
	if (!enemy || !enemy->inuse || !enemy->client || enemy->health <= 0)
	{
		bot_veh_target[n] = 0;
		return qfalse;
	}

	gentity_t* veh = bot_veh_target[n] ? &g_entities[bot_veh_target[n] - 1] : NULL;
	if (veh && (!bot_vehicle_free(veh) || bot_veh_target_time[n] < level.time))
	{
		if (bot_vehicle_free(veh))
		{
			// could not get to it: not that one again for a while
			bot_veh_skip[n] = bot_veh_target[n];
			bot_veh_skip_time[n] = level.time + 20000;
		}
		bot_veh_target[n] = 0;
		veh = NULL;
	}
	if (!veh && bot_veh_search_time[n] < level.time)
	{
		bot_veh_search_time[n] = level.time + 1000;
		float best = BOT_VEH_SEARCH_DIST;
		for (int i = MAX_CLIENTS; i < level.num_entities; i++)
		{
			gentity_t* cand = &g_entities[i];
			if (!bot_vehicle_free(cand) || bot_veh_skip[n] == i + 1 && bot_veh_skip_time[n] > level.time)
			{
				continue;
			}
			const float d = Distance(bs->origin, cand->r.currentOrigin);
			if (d < best && fabs(cand->r.currentOrigin[2] - bs->origin[2]) < 128.0f
				&& org_visible(bs->eye, cand->r.currentOrigin, bs->client))
			{
				best = d;
				veh = cand;
			}
		}
		if (veh)
		{
			bot_veh_target[n] = veh->s.number + 1;
			bot_veh_target_time[n] = level.time + BOT_VEH_REACH_TIME;
			if (trap->Cvar_VariableIntegerValue("developer"))
			{
				Com_Printf("bot %s goes for %s %d to get at %s\n", bot->client->pers.netname, veh->NPC_type,
					veh->s.number, enemy->client->pers.netname);
			}
		}
	}
	if (!veh)
	{
		return qfalse;
	}

	// run to it, looking at it, and get on. Use reaches only a little way from the eyes (USE_DISTANCE, TryUse), and the
	// vehicle's own body keeps him off its middle: he goes for, and looks at, the nearest point of it
	vec3_t near_point = { 0 }, dir = { 0 };
	for (int axis = 0; axis < 3; axis++)
	{
		near_point[axis] = Com_Clamp(veh->r.absmin[axis] + 2.0f, veh->r.absmax[axis] - 2.0f, bs->eye[axis]);
	}
	VectorSubtract(near_point, bs->eye, dir);
	const float reach = VectorLength(dir);
	vectoangles(dir, bs->goalAngles);
	move_toward_ideal_angles(bs);
	dir[2] = 0.0f;
	if (VectorNormalize(dir) > 24.0f)
	{
		trap->EA_Move(bs->client, dir, 5000.0f);
	}
	if (reach < BOT_VEH_USE_DIST * 0.5f)
	{
		bs->noUseTime = level.time + 5000; // (no random use presses: this one is meant)
		trap->EA_Use(bs->client);
	}
	return qtrue;
}

/*
==================
Boba Fett AI for the jetpack bot classes (BCLASS_BOBAFETT and the Mandalorians)

The SP Boba Fett AI (code/game/AI_BobaFett.cpp, flight from AI_Seeker.cpp) for MP bots:
- tactics every 8-15 seconds: flamethrower when the enemy is close, otherwise the blaster, or rockets at range
  (more likely the more he has been hurt)
- he takes off when he chases an enemy that is near or above him, and sometimes a jump turns into a flight
- in the air he keeps to the enemy's eye level and strafes around him (the SP seeker pushes, every 100ms),
  advances when further than 200, and lands when the flight time is up (or he touches the ground)
- the flamethrower burns for BOBA_FLAMEDURATION, then waits twice as long; rockets only from more than 400
MP bots fly with the normal jetpack (Jetpack_On, PM_JETPACK, upmove for height), standard_bot_ai still aims.
==================
*/
#define BOBA_FLAMEDURATION			3000	// AI_BobaFett.cpp
#define BOBA_FLAMETHROWRANGE		128
#define BOBA_ROCKETRANGEMIN			300
#define BOBA_ROCKETRANGEMAX			2000
#define BOBA_ROCKET_MIN_FIRE_DIST	400		// Boba_FireDecide: no rockets closer than this
#define BOBA_SEEKER_THINK			100		// SP NPCs think every 100ms: the seeker pushes below are per think
#define BOBA_VELOCITY_DECAY			0.7f	// AI_Seeker.cpp
#define BOBA_STRAFE_VEL				(100 * 3)	// SEEKER_STRAFE_VEL, x3 for Boba
#define BOBA_STRAFE_DIS				200		// SEEKER_STRAFE_DIS
#define BOBA_UPWARD_PUSH			(32 * 4)	// SEEKER_UPWARD_PUSH, x4 for Boba
#define BOBA_FORWARD_BASE_SPEED		10		// SEEKER_FORWARD_BASE_SPEED
#define BOBA_FORWARD_MULTIPLIER		2		// SEEKER_FORWARD_MULTIPLIER
#define BOBA_ADVANCE_DIST			200		// Seeker_Attack: Boba advances when further than this

typedef enum
{
	BOBA_FLY_NONE,
	BOBA_FLY_TAKEOFF,	// jumping up, the jetpack goes on in the air
	BOBA_FLY_AIR,		// flying (seeker movement)
	BOBA_FLY_LAND		// going down to land
} bobaFly_t;

typedef enum
{
	BOBA_TAC_RIFLE,
	BOBA_TAC_MISSILE,
	BOBA_TAC_FLAME
} bobaTactic_t;

typedef struct
{
	int fly;			// bobaFly_t
	int flyStart;
	int flyUntil;		// SP jetPackTime
	int jetRecharge;	// SP "jetRecharge": no new take off before this
	int jumpChase;		// SP "jumpChaseDebounce"
	int heightChange;	// SP "heightChange"
	float targetZ;
	int standTime;		// SP NPCInfo->standTime: strafe again after this
	int nextSeekerThink;
	int tactic;			// bobaTactic_t
	int tacticTime;		// SP "Boba_TacticsSelect"
	int flameUntil;		// SP "flameTime"
	int nextFlame;		// SP "nextFlameDelay"
	int nextFlameCmd;
} bobaBot_t;

static bobaBot_t bobaBots[MAX_CLIENTS];

static qboolean bot_is_boba_class(const bot_state_t* bs)
{
	const int bc = g_entities[bs->client].client->pers.botclass;

	return bc == BCLASS_BOBAFETT || bc == BCLASS_MANDOLORIAN || bc == BCLASS_MANDOLORIAN1 || bc == BCLASS_MANDOLORIAN2
		? qtrue : qfalse;
}

// SJE: every jetpack class flies with this AI (the Boba classes and the rockettrooper, BG_ClassIsJetpackFlyer);
// the flamethrower part only runs for a bot that has the flamethrower item
static qboolean bot_is_jet_class(const bot_state_t* bs)
{
	return BG_ClassIsJetpackFlyer(g_entities[bs->client].client->pers.botclass);
}

// The flight numbers per class: Boba's (AI_BobaFett.cpp + AI_Seeker.cpp, above) or SP's flying rockettrooper
// (AI_RocketTrooper.cpp RT_Flying_*: slower strafes with an occasional upward push, a faster advance, calmer height
// changes, and a long flight - SP's rockettroopers keep flying until they land)
typedef struct
{
	float strafeVel;		// a regular strafe's push
	float sideStrafeCap;	// the most the "keep to his side" strafe may push (0: no cap)
	float upwardPush;
	int upwardChance;		// 1 in N strafes also push up (1: every strafe)
	float forwardBase;
	float forwardMult;		// per SP skill level
	float heightStep;		// the most one height change moves (x the factor)
	float heightJitter;		// the vertical velocity is scaled by 0.85 .. this after a height change
	int flyMin, flyMax;		// flight time
	float takeOffRange;		// chase an enemy closer than this with the jetpack (SP: Jedi_TryJump 550, the rockettrooper 1200)
	const char* takeOffSound;
} botJetParms_t;

static const botJetParms_t botJetParmsBoba = {
	BOBA_STRAFE_VEL, 0.0f, BOBA_UPWARD_PUSH, 1, BOBA_FORWARD_BASE_SPEED, BOBA_FORWARD_MULTIPLIER, 24.0f, 3.0f,
	3000, 10000, 550.0f, "sound/boba/jeton.wav"
};

static const botJetParms_t botJetParmsRocketTrooper = {
	60.0f, 60.0f * 4, 150.0f, 4, 50.0f, 10.0f, 20.0f, 1.25f,
	10000, 25000, 1200.0f, "sound/chars/boba/bf_blast-off.wav"
};

static const botJetParms_t* bot_jet_parms(const bot_state_t* bs)
{
	return g_entities[bs->client].client->pers.botclass == BCLASS_ROCKETTROOPER
		? &botJetParmsRocketTrooper : &botJetParmsBoba;
}

static qboolean bot_boba_has_weapon(const bot_state_t* bs, const int wp)
{
	if ((unsigned)wp >= WP_NUM_WEAPONS || !(BG_HasWeapon(bs->cur_ps.stats, wp)))
	{
		return qfalse;
	}
	return weaponData[wp].ammoIndex == AMMO_NONE
		|| bs->cur_ps.ammo[weaponData[wp].ammoIndex] >= weaponData[wp].energyPerShot ? qtrue : qfalse;
}

// The rifle tactic's weapon (SP: WP_BLASTER)
static int bot_boba_rifle(const bot_state_t* bs)
{
	if (bot_boba_has_weapon(bs, WP_BLASTER))
	{
		return WP_BLASTER;
	}
	if (bot_boba_has_weapon(bs, WP_BRYAR_PISTOL))
	{
		return WP_BRYAR_PISTOL;
	}
	return WP_NONE;
}

static void bot_boba_fly_stop(bobaBot_t* bb)
{
	// Boba_FlyStop
	bb->fly = BOBA_FLY_NONE;
	bb->jetRecharge = level.time + Q_irand(1000, 5000);
	bb->jumpChase = level.time + Q_irand(500, 2000);
}

// Boba_TacticsSelect
static void bot_boba_tactics_select(const bot_state_t* bs, bobaBot_t* bb, const float enemy_dist)
{
	const gentity_t* enemy = bs->currentEnemy;
	const qboolean has_flame = bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_FLAMETHROWER ? qtrue : qfalse;
	const qboolean in_rocket_range = enemy_dist > BOBA_ROCKETRANGEMIN && enemy_dist < BOBA_ROCKETRANGEMAX ? qtrue : qfalse;
	// SP: the more times he has been driven away (NPC->count), the more he goes for the rockets
	int driven_away = (100 - g_entities[bs->client].health) / 25;
	int tactic = 0;

	if (driven_away < 0)
	{
		driven_away = 0;
	}

	bb->tacticTime = level.time + Q_irand(8000, 15000);

	if (enemy->health <= 0)
	{
		tactic = BOBA_TAC_RIFLE;
	}
	else if (enemy_dist < BOBA_FLAMETHROWRANGE)
	{
		// close: torch him if the last blast was long enough ago, otherwise get clear of him
		tactic = has_flame && bb->nextFlame < level.time ? BOBA_TAC_FLAME : BOBA_TAC_RIFLE;
	}
	else
	{
		tactic = !in_rocket_range || Q_irand(0, driven_away) < 1 ? BOBA_TAC_RIFLE : BOBA_TAC_MISSILE;
	}

	if (tactic == BOBA_TAC_MISSILE && !bot_boba_has_weapon(bs, WP_ROCKET_LAUNCHER))
	{
		tactic = BOBA_TAC_RIFLE;
	}

	if (tactic == BOBA_TAC_FLAME && bb->tactic != BOBA_TAC_FLAME)
	{
		// Boba_StartFlameThrower
		bb->flameUntil = level.time + BOBA_FLAMEDURATION;
		bb->nextFlame = level.time + BOBA_FLAMEDURATION * 2;
		bb->tacticTime = level.time + BOBA_FLAMEDURATION;
		bb->nextFlameCmd = 0;
		G_Sound(&g_entities[bs->client], CHAN_WEAPON, G_SoundIndex("sound/weapons/boba/bf_flame.mp3"));
	}
	bb->tactic = tactic;
}

// The weapon for the tactic. Returns 1 when he is switching weapons (like bot_select_ideal_weapon).
static int bot_boba_select_weapon(bot_state_t* bs)
{
	const int wp = bobaBots[bs->client].tactic == BOBA_TAC_MISSILE ? WP_ROCKET_LAUNCHER : bot_boba_rifle(bs);

	if (wp == WP_NONE || !bot_boba_has_weapon(bs, wp))
	{
		return bot_select_ideal_weapon(bs);
	}
	return bot_select_choice_weapon(bs, wp, 1) == 2 ? 1 : 0;
}

// Seeker_Strafe (Boba version)
static void bot_boba_strafe(const bot_state_t* bs, bobaBot_t* bb, playerState_t* ps)
{
	const gentity_t* enemy = bs->currentEnemy;
	const botJetParms_t* jp = bot_jet_parms(bs);
	trace_t tr = { 0 };
	vec3_t end = { 0 }, right = { 0 }, dir = { 0 };
	const int side = rand() & 1 ? -1 : 1;

	if (flrand(0.0f, 1.0f) > 0.7f || !enemy->client)
	{
		// a regular strafe, if there is room for it
		AngleVectors(ps->viewangles, NULL, right, NULL);
		VectorMA(ps->origin, BOBA_STRAFE_DIS * side, right, end);
		trap->Trace(&tr, ps->origin, NULL, NULL, end, bs->client, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction > 0.9f)
		{
			VectorMA(ps->velocity, jp->strafeVel * side, right, ps->velocity);
			if (!Q_irand(0, jp->upwardChance - 1))
			{
				ps->velocity[2] += jp->upwardPush;
			}
			bb->standTime = level.time + 1000 + (int)(flrand(0.0f, 1.0f) * 500);
		}
	}
	else
	{
		// strafe to keep on the side of the enemy
		AngleVectors(enemy->client->ps.viewangles, dir, right, NULL);
		VectorMA(enemy->r.currentOrigin, BOBA_STRAFE_DIS * 2.0f * side, right, end);
		VectorMA(end, flrand(-1.0f, 1.0f) * 25, dir, end);
		trap->Trace(&tr, ps->origin, NULL, NULL, end, bs->client, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction > 0.9f)
		{
			VectorSubtract(tr.endpos, ps->origin, dir);
			dir[2] *= 0.25f; // less upward change
			float dis = VectorNormalize(dir);
			if (jp->sideStrafeCap > 0.0f && dis > jp->sideStrafeCap)
			{
				dis = jp->sideStrafeCap;
			}
			VectorMA(ps->velocity, dis, dir, ps->velocity);
			if (!Q_irand(0, jp->upwardChance - 1))
			{
				ps->velocity[2] += jp->upwardPush;
			}
			bb->standTime = level.time + 2500 + (int)(flrand(0.0f, 1.0f) * 500);
		}
	}
}

// Seeker_MaintainHeight + Seeker_Attack/Seeker_Hunt (Boba version), one SP think
static void bot_boba_seeker_think(const bot_state_t* bs, bobaBot_t* bb, playerState_t* ps, const float xy_dist)
{
	const gentity_t* enemy = bs->currentEnemy;
	const botJetParms_t* jp = bot_jet_parms(bs);

	// hover at, or a little above, the enemy's eye level
	if (bb->heightChange < level.time)
	{
		const float dif_factor = bb->flameUntil < level.time ? 10.0f : 1.0f; // flamethrower ready: big moves
		float dif = 0.0f;

		bb->heightChange = level.time + Q_irand(1000, 3000);
		bb->targetZ = enemy->r.currentOrigin[2] + flrand(enemy->r.maxs[2] / 2.0f, enemy->r.maxs[2] + 8.0f);
		dif = bb->targetZ - ps->origin[2];
		if (fabs(dif) > 2.0f * dif_factor)
		{
			if (fabs(dif) > jp->heightStep * dif_factor)
			{
				dif = dif < 0.0f ? -jp->heightStep * dif_factor : jp->heightStep * dif_factor;
			}
			ps->velocity[2] = (ps->velocity[2] + dif) * 0.5f;
		}
		ps->velocity[2] *= flrand(0.85f, jp->heightJitter); // jet movement jitter
	}

	ps->velocity[0] *= BOBA_VELOCITY_DECAY;
	ps->velocity[1] *= BOBA_VELOCITY_DECAY;

	if (!bs->frame_Enemy_Vis)
	{
		return; // can't see him: the bot's own route finding moves him (bot_boba_flight_cmd)
	}
	if (bb->standTime < level.time)
	{
		bot_boba_strafe(bs, bb, ps);
		return;
	}
	if (xy_dist > BOBA_ADVANCE_DIST)
	{
		vec3_t forward = { 0 }, end = { 0 };
		trace_t tr = { 0 };
		int skill = (bs->settings.skill - 1) / 2; // the bot skill 1-5 as SP's g_spskill 0-2
		if (skill > 2)
		{
			skill = 2;
		}
		VectorSubtract(enemy->r.currentOrigin, ps->origin, forward);
		VectorNormalize(forward);

		// don't fly into a wall on the way (SP has no check here, its NPC navigation steers around)
		VectorMA(ps->origin, 64, forward, end);
		trap->Trace(&tr, ps->origin, NULL, NULL, end, bs->client, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction == 1.0f && !tr.startsolid)
		{
			VectorMA(ps->velocity, jp->forwardBase + jp->forwardMult * skill, forward, ps->velocity);
		}
	}
}

// Called every AI think, before the weapon choice and the item use (standard_bot_ai).
static void bot_boba_think(bot_state_t* bs)
{
	bobaBot_t* bb = &bobaBots[bs->client];
	gentity_t* self = &g_entities[bs->client];
	playerState_t* ps = &self->client->ps;
	const qboolean on_ground = ps->groundEntityNum != ENTITYNUM_NONE ? qtrue : qfalse;
	const qboolean has_jet = ps->stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK ? qtrue : qfalse;
	const gentity_t* enemy = bs->currentEnemy;
	vec3_t diff = { 0 };

	if (self->health <= 0 || ps->pm_type == PM_DEAD)
	{
		memset(bb, 0, sizeof * bb);
		return;
	}

	if ((bb->fly == BOBA_FLY_AIR || bb->fly == BOBA_FLY_LAND) && on_ground)
	{
		bot_boba_fly_stop(bb); // landed (touching the ground turns the jetpack off)
	}

	if (!enemy || !enemy->inuse || enemy->health <= 0)
	{
		bb->tactic = BOBA_TAC_RIFLE;
		bb->flameUntil = 0;
		if (bb->fly == BOBA_FLY_AIR || bb->fly == BOBA_FLY_TAKEOFF)
		{
			bb->fly = BOBA_FLY_LAND;
		}
		return;
	}

	VectorSubtract(enemy->r.currentOrigin, ps->origin, diff);
	const float enemy_dist = VectorLength(diff);
	const float z_diff = diff[2];
	diff[2] = 0;
	const float xy_dist = VectorLength(diff);

	// tactics
	if (bb->tacticTime < level.time)
	{
		bot_boba_tactics_select(bs, bb, enemy_dist);
	}
	if (bb->tactic == BOBA_TAC_FLAME && bb->flameUntil < level.time)
	{
		// Boba_StopFlameThrower: think about the next tactic straight away
		bb->tactic = BOBA_TAC_RIFLE;
		bb->tacticTime = 0;
	}

	// take off
	if (has_jet && bb->fly == BOBA_FLY_NONE && bb->jetRecharge < level.time && bb->tactic != BOBA_TAC_FLAME)
	{
		qboolean take_off = qfalse;

		if (!on_ground)
		{
			// Boba_Update: occasionally a jump turns into a rocket fly
			take_off = ps->fd.forceJumpZStart && !Q_irand(0, 10) ? qtrue : qfalse;
		}
		else if (bb->jumpChase < level.time)
		{
			// Jedi_TryJump: chase an enemy that isn't far away (and not much lower) with the jetpack
			bb->jumpChase = level.time + Q_irand(500, 2000);
			if (xy_dist < bot_jet_parms(bs)->takeOffRange && z_diff > -400 && !(z_diff < 32 && xy_dist < 200))
			{
				take_off = z_diff > 64 || !Q_irand(0, 2) ? qtrue : qfalse;
			}
		}

		if (take_off)
		{
			bb->fly = BOBA_FLY_TAKEOFF;
			bb->flyStart = level.time;
			bb->flyUntil = level.time + Q_irand(bot_jet_parms(bs)->flyMin, bot_jet_parms(bs)->flyMax); // Boba_FlyStart (RT: long flights)
			bb->heightChange = 0;
			bb->standTime = 0;
			bb->targetZ = enemy->r.currentOrigin[2] + enemy->r.maxs[2];
			G_Sound(self, CHAN_ITEM, G_SoundIndex(bot_jet_parms(bs)->takeOffSound));
		}
	}

	if (bb->fly == BOBA_FLY_TAKEOFF && !on_ground)
	{
		// in the air: jetpack on
		Jetpack_On(self);
		if (self->client->jetPackOn)
		{
			bb->fly = BOBA_FLY_AIR;
		}
	}
	if (bb->fly == BOBA_FLY_TAKEOFF && level.time - bb->flyStart > 1500)
	{
		bot_boba_fly_stop(bb); // couldn't get off the ground
	}
	if (bb->fly == BOBA_FLY_AIR && !self->client->jetPackOn)
	{
		Jetpack_On(self); // something turned it off in the air
	}
	if (bb->fly == BOBA_FLY_AIR && bb->flyUntil < level.time)
	{
		bb->fly = BOBA_FLY_LAND; // flight time is up
	}

	// SP seeker flight, one push per SP think
	if (bb->fly == BOBA_FLY_AIR && bb->nextSeekerThink <= level.time)
	{
		bb->nextSeekerThink = level.time + BOBA_SEEKER_THINK;
		bot_boba_seeker_think(bs, bb, ps, xy_dist);
	}
}

// Called every frame with the finished usercmd (bot_ai_startframe): flight controls, flamethrower and rockets.
static void bot_boba_flight_cmd(bot_state_t* bs, usercmd_t* ucmd)
{
	bobaBot_t* bb = NULL;
	gentity_t* self = NULL;
	const playerState_t* ps = NULL;
	float enemy_dist = 0.0f;
	float xy_dist = 0.0f;

	if (!bot_is_jet_class(bs))
	{
		return;
	}
	bb = &bobaBots[bs->client];
	self = &g_entities[bs->client];
	ps = &self->client->ps;
	if (self->health <= 0)
	{
		return;
	}

	if (bs->currentEnemy && bs->currentEnemy->inuse)
	{
		vec3_t diff = { 0 };
		VectorSubtract(bs->currentEnemy->r.currentOrigin, ps->origin, diff);
		enemy_dist = VectorLength(diff);
		diff[2] = 0;
		xy_dist = VectorLength(diff);
	}

	// flamethrower: burn for the whole blast (SP), no shooting meanwhile
	if (bb->tactic == BOBA_TAC_FLAME && bb->flameUntil > level.time && bs->currentEnemy)
	{
		ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
		if (bb->nextFlameCmd <= level.time)
		{
			ucmd->generic_cmd = GENCMD_FLAMETHROWER; // keeps it burning for 300ms (ItemUse_FlameThrower)
			bb->nextFlameCmd = level.time + 200;
		}
		if (ps->groundEntityNum != ENTITYNUM_NONE)
		{
			// on foot: close in while further than 50 (Jedi_CombatDistance)
			ucmd->forwardmove = xy_dist > 50 ? 127 : 0;
			ucmd->rightmove = 0;
			ucmd->upmove = 0;
		}
	}

	// rockets only from further away (Boba_FireDecide)
	if (ps->weapon == WP_ROCKET_LAUNCHER && bs->currentEnemy && enemy_dist <= BOBA_ROCKET_MIN_FIRE_DIST)
	{
		ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
	}

	switch (bb->fly)
	{
	case BOBA_FLY_TAKEOFF:
		ucmd->upmove = 127; // jump, the jetpack goes on in the air (bot_boba_think)
		break;

	case BOBA_FLY_AIR:
	{
		const float dz = bb->targetZ - ps->origin[2];
		if (fabs(dz) < 16.0f)
		{
			ucmd->upmove = 0; // hover (PM_JETPACK holds the height while falling)
		}
		else
		{
			const float up = dz * 2.0f;
			ucmd->upmove = up > 127.0f ? 127 : up < -127.0f ? -127 : (signed char)up;
		}
		if (bs->frame_Enemy_Vis)
		{
			// the seeker pushes move him (bot_boba_seeker_think), not the route finding
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
		}
		break;
	}

	case BOBA_FLY_LAND:
		ucmd->upmove = -127; // down until he touches the ground, which turns the jetpack off
		ucmd->forwardmove = 0;
		ucmd->rightmove = 0;
		break;

	default:
		break;
	}
}

extern saberInfo_t* BG_MySaber(int clientNum, int saberNum);
void bot_check_speak(gentity_t* self, const qboolean moving);
void bot_social_think(bot_state_t* bs);
extern void AngleClamp(vec3_t ang);

/*
bot_sjeai 256: stalled on his route (2026-11-26, after the Open Battlefront Project's BotWaypointProgressStalled /
TrySwitchWPBranch; own code). A bot that has got no 16 units closer to his next waypoint for 2 s - and isn't
waiting for a lift or a func on purpose, riding a mover, in the air or fighting someone he can see - takes another
waypoint next to it instead: one he can see, that leads on to where he is going (shortest walk + trail), not the
one he just came from. With none, he drops the waypoint and finds the nearest one again. Before this he pushed
into the same spot until the 10 s travel time ran out.
*/
#define BOT_STALL_TIME		2000
#define BOT_STALL_PROGRESS	16.0f
static int bot_stall_wp[MAX_CLIENTS];		// waypoint watched (+1, 0 = none)
static int bot_stall_prev_wp[MAX_CLIENTS];	// the one before it (+1): not taken as the way round
static int bot_stall_since[MAX_CLIENTS];	// last time he got closer
static float bot_stall_best[MAX_CLIENTS];	// closest he got

static void bot_route_stall_check(bot_state_t* bs)
{
	const int c = bs->client;
	gentity_t* self = &g_entities[c];
	const playerState_t* ps = &self->client->ps;
	int best = -1;
	float best_score = 999999.0f;

	if (!(bot_sjeai.integer & BOT_SJEAI_STALL) || !bs->wpCurrent)
	{
		return;
	}
	if (bot_stall_wp[c] != bs->wpCurrent->index + 1 || bot_stall_since[c] > level.time)
	{
		// a new waypoint (or a new map)
		bot_stall_prev_wp[c] = bot_stall_wp[c];
		bot_stall_wp[c] = bs->wpCurrent->index + 1;
		bot_stall_since[c] = level.time;
		bot_stall_best[c] = bs->frame_Waypoint_Len;
		return;
	}
	if (bs->beStill > level.time || (bs->currentEnemy && bs->frame_Enemy_Vis) || ps->groundEntityNum == ENTITYNUM_NONE
		|| (ps->groundEntityNum < ENTITYNUM_WORLD && g_entities[ps->groundEntityNum].s.eType == ET_MOVER))
	{
		bot_stall_since[c] = level.time; // waiting, riding, jumping or fighting: not stalled
		bot_stall_best[c] = bs->frame_Waypoint_Len;
		return;
	}
	if (bs->frame_Waypoint_Len < bot_stall_best[c] - BOT_STALL_PROGRESS)
	{
		bot_stall_best[c] = bs->frame_Waypoint_Len;
		bot_stall_since[c] = level.time;
		return;
	}
	if (level.time - bot_stall_since[c] < BOT_STALL_TIME)
	{
		return;
	}

	{
		const int dest = bs->wpDestination ? bs->wpDestination->index : -1;

		for (int i = 0; i < bs->wpCurrent->neighbornum; i++)
		{
			const int n = bs->wpCurrent->neighbors[i].num;
			vec3_t org = { 0 };

			if (n < 0 || n >= gWPNum || !gWPArray[n] || !gWPArray[n]->inuse || n + 1 == bot_stall_prev_wp[c]
				|| n == bs->wpCurrent->index || !pass_way_check(bs, n))
			{
				continue;
			}
			VectorCopy(gWPArray[n]->origin, org);
			if (wp_org_visible(self, bs->origin, org, c) != 1)
			{
				continue;
			}
			float score = Distance(bs->origin, org);
			if (dest >= 0)
			{
				const float trail = total_trail_distance(n, dest);
				if (trail < 0)
				{
					continue; // doesn't lead on
				}
				score += trail * 0.35f;
			}
			if (score < best_score)
			{
				best_score = score;
				best = n;
			}
		}
	}

	if (best >= 0)
	{
		bs->wpCurrent = gWPArray[best];
		bs->wpTravelTime = level.time + 10000;
		bs->wpSeenTime = level.time + 1500;
	}
	else
	{
		bs->wpCurrent = NULL; // no way round: find the nearest waypoint again
	}
	bot_stall_since[c] = level.time;
}

/*
bot_sjeai 512: bot styles and cover (2026-11-26, after the Open Battlefront Project's BotStyle_* personalities and
BotFindNearbyCoverWaypoint cover / peek; own code).
Every bot gets a style from his name (so the same bot always fights the same way): steady, careful or aggressive.
A gunner (not saber or fists) in a fight at 300 - 1400 who is hurt - careful below 60 health or with more enemies
than friends round him, steady below 35, aggressive never - looks for cover: a waypoint within 900 he can walk
straight to, 220+ from his enemy, from which the enemy can't be seen (camp / snipe points preferred). He stays
there 2.5 s (careful 4 s), hiding and stepping out to shoot in turns, then fights as normal for 4 s at least.
An aggressive gunner instead goes in on an enemy below 35 health. Not while carrying a flag.
*/
#define BOT_STYLE_STEADY		0
#define BOT_STYLE_CAREFUL		1
#define BOT_STYLE_AGGRESSIVE	2
static int bot_cover_wp[MAX_CLIENTS];		// cover waypoint (+1, 0 = none)
static int bot_cover_until[MAX_CLIENTS];	// in cover until
static int bot_cover_next[MAX_CLIENTS];		// next search / cover not before
static int bot_cover_peek[MAX_CLIENTS];		// switch hide / peek at
static qboolean bot_cover_peeking[MAX_CLIENTS];

static int bot_style(const bot_state_t* bs)
{
	const char* name = g_entities[bs->client].client ? g_entities[bs->client].client->pers.netname : "";
	unsigned int h = 5381;

	for (; *name; name++)
	{
		h = h * 33u + (unsigned char)*name;
	}
	return (int)(h % 3u);
}

static int bot_find_cover_wp(const bot_state_t* bs, const vec3_t eye_enemy)
{
	int best = -1;
	float best_score = -999999.0f;

	for (int i = 0; i < gWPNum; i++)
	{
		const wpobject_t* wp = gWPArray[i];
		vec3_t org = { 0 }, from = { 0 };
		trace_t tr = { 0 };

		if (!wp || !wp->inuse || fabsf(wp->origin[2] - bs->origin[2]) > 96.0f)
		{
			continue;
		}
		const float d_me = Distance(wp->origin, bs->origin);
		const float d_enemy = Distance(wp->origin, eye_enemy);
		if (d_me > 900.0f || d_me < 48.0f || d_enemy < 220.0f)
		{
			continue;
		}
		// the enemy can't see it
		VectorCopy(wp->origin, from);
		from[2] += 32.0f;
		trap->Trace(&tr, from, NULL, NULL, eye_enemy, bs->client, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction >= 0.9f)
		{
			continue;
		}
		// and he can walk straight to it
		VectorCopy(wp->origin, org);
		VectorCopy(bs->eye, from);
		if (!org_visible(from, org, bs->client))
		{
			continue;
		}
		float score = 900.0f - d_me + (d_enemy > 400.0f ? 50.0f : 0.0f);
		if (wp->flags & (WPFLAG_SNIPEORCAMP | WPFLAG_SNIPEORCAMPSTAND))
		{
			score += 100.0f;
		}
		if (score > best_score)
		{
			best_score = score;
			best = i;
		}
	}
	return best;
}

static void bot_combat_cover(bot_state_t* bs)
{
	const int c = bs->client;
	const gentity_t* self = &g_entities[c];
	vec3_t eorg = { 0 }, to_enemy = { 0 };

	if (!(bot_sjeai.integer & BOT_SJEAI_COVER) || !self->client)
	{
		return;
	}
	if (bot_cover_next[c] - level.time > 60000 || bot_cover_until[c] - level.time > 60000)
	{
		bot_cover_next[c] = bot_cover_until[c] = 0; // a new map
		bot_cover_wp[c] = 0;
	}
	if (!bs->currentEnemy || bs->currentEnemy->health <= 0 || bs->cur_ps.weapon == WP_SABER
		|| bs->cur_ps.weapon == WP_MELEE || bs->cur_ps.weapon == WP_STUN_BATON
		|| bs->cur_ps.powerups[PW_REDFLAG] || bs->cur_ps.powerups[PW_BLUEFLAG] || bs->wpCamping)
	{
		bot_cover_wp[c] = 0;
		return;
	}
	VectorCopy(bs->currentEnemy->client ? bs->currentEnemy->client->ps.origin : bs->currentEnemy->r.currentOrigin, eorg);
	if (bs->currentEnemy->client)
	{
		eorg[2] += bs->currentEnemy->client->ps.viewheight;
	}
	VectorSubtract(eorg, bs->origin, to_enemy);
	to_enemy[2] = 0.0f;
	const float dist = VectorNormalize(to_enemy);
	const int style = bot_style(bs);

	// in cover: hide, step out, hide ...
	if (bot_cover_wp[c] && bot_cover_until[c] > level.time)
	{
		const wpobject_t* wp = gWPArray[bot_cover_wp[c] - 1];

		if (!wp || !wp->inuse)
		{
			bot_cover_wp[c] = 0;
			return;
		}
		if (bot_cover_peek[c] <= level.time)
		{
			bot_cover_peeking[c] = (qboolean)!bot_cover_peeking[c];
			bot_cover_peek[c] = level.time + (bot_cover_peeking[c] ? Q_irand(350, 500) : Q_irand(600, 900));
		}
		VectorCopy(wp->origin, bs->goalPosition);
		if (bot_cover_peeking[c])
		{
			VectorMA(bs->goalPosition, 96.0f, to_enemy, bs->goalPosition);
		}
		return;
	}
	if (bot_cover_wp[c])
	{
		bot_cover_wp[c] = 0; // time up: fight as normal for a while
		bot_cover_next[c] = level.time + 4000;
	}

	if (!bs->frame_Enemy_Vis || dist < 300.0f || dist > 1400.0f)
	{
		return;
	}
	if (style == BOT_STYLE_AGGRESSIVE)
	{
		if (bs->currentEnemy->health < 35)
		{
			VectorCopy(bs->currentEnemy->r.currentOrigin, bs->goalPosition); // go in and finish him
		}
		return;
	}
	if (bot_cover_next[c] > level.time)
	{
		return;
	}

	qboolean want = qfalse;
	if (self->health < (style == BOT_STYLE_CAREFUL ? 60 : 35))
	{
		want = qtrue;
	}
	else if (style == BOT_STYLE_CAREFUL && is_teamplay())
	{
		int friends = 0, enemies = 0;
		for (int i = 0; i < level.maxclients; i++)
		{
			const gentity_t* e = &g_entities[i];
			if (i == c || !e->inuse || !e->client || e->health <= 0 || e->client->sess.sessionTeam == TEAM_SPECTATOR
				|| DistanceSquared(e->r.currentOrigin, bs->origin) > 700.0f * 700.0f)
			{
				continue;
			}
			if (OnSameTeam((gentity_t*)self, (gentity_t*)e))
			{
				friends++;
			}
			else
			{
				enemies++;
			}
		}
		want = enemies > friends + 1 ? qtrue : qfalse;
	}
	if (!want)
	{
		return;
	}

	bot_cover_next[c] = level.time + 1500; // search at most this often
	const int wp = bot_find_cover_wp(bs, eorg);
	if (wp < 0)
	{
		return;
	}
	bot_cover_wp[c] = wp + 1;
	bot_cover_until[c] = level.time + (style == BOT_STYLE_CAREFUL ? 4000 : 2500);
	bot_cover_peeking[c] = qfalse;
	bot_cover_peek[c] = level.time + Q_irand(600, 900);
	VectorCopy(gWPArray[wp]->origin, bs->goalPosition);
}

//the main AI loop.
//please don't be too frightened.
/*
Bots go for the holocrons they can see, in every game mode (admins place them anywhere with addholocron) (DH 2026-10-24).
A bot spots a holocron in front of it within BOT_HOLOCRON_SIGHT, walks to it and picks it up. It only leaves a fight for
one that is closer than its enemy, and gives up on a holocron it can't get closer to (on a ledge, behind a gap).
*/
#define BOT_HOLOCRON_SIGHT		1024.0f	// how far a bot spots a holocron
#define BOT_HOLOCRON_GIVEUP		5000	// ms without getting closer before the bot gives that holocron up
#define BOT_HOLOCRON_IGNORE		15000	// ms a given up holocron is left alone

static int bot_holocron_target[MAX_CLIENTS];		// entity number + 1, 0 = none
static int bot_holocron_progress_time[MAX_CLIENTS];
static float bot_holocron_best_dist[MAX_CLIENTS];
static int bot_holocron_ignore[MAX_CLIENTS];		// entity number + 1
static int bot_holocron_ignore_time[MAX_CLIENTS];

// can this bot pick that holocron up right now (the same checks as HolocronTouch)
static qboolean bot_holocron_wanted(const bot_state_t* bs, const gentity_t* holo)
{
	const playerState_t* ps = &level.clients[bs->client].ps;

	if (!holo->inuse || holo->s.eType != ET_HOLOCRON || holo->s.modelIndex == 0 || holo->enemy)
	{
		return qfalse;
	}
	if (holo->count < 0 || holo->count >= NUM_FORCE_POWERS || ps->holocronsCarried[holo->count])
	{
		return qfalse;
	}
	if (ps->holocronCantTouch == holo->s.number && ps->holocronCantTouchTime > level.time)
	{
		return qfalse;
	}
	if (level.gametype != GT_HOLOCRON && ps->holocronGlobalCooldown > level.time)
	{
		return qfalse;
	}
	if (bot_holocron_ignore[bs->client] == holo->s.number + 1 && bot_holocron_ignore_time[bs->client] > level.time)
	{
		return qfalse;
	}
	return qtrue;
}

// sets goalPosition to a holocron the bot has seen and returns qtrue while it goes for one
static qboolean bot_holocron_goal(bot_state_t* bs)
{
	const int c = bs->client;
	gentity_t* holo = NULL;
	float dist = 0;

	if (c < 0 || c >= MAX_CLIENTS)
	{
		return qfalse;
	}
	if (g_entities[c].health < 1 || bs->cur_ps.pm_type == PM_DEAD || bs->cur_ps.m_iVehicleNum)
	{
		bot_holocron_target[c] = 0;
		return qfalse;
	}

	// keep going for the one it already saw while it can still take it
	if (bot_holocron_target[c])
	{
		holo = &g_entities[bot_holocron_target[c] - 1];

		if (!bot_holocron_wanted(bs, holo))
		{
			holo = NULL;
		}
	}

	if (!holo)
	{
		float best = BOT_HOLOCRON_SIGHT;

		bot_holocron_target[c] = 0;

		for (int i = MAX_CLIENTS; i < level.num_entities; i++)
		{
			gentity_t* ent = &g_entities[i];
			vec3_t dir = { 0 }, ang = { 0 };

			if (ent->s.eType != ET_HOLOCRON || !bot_holocron_wanted(bs, ent))
			{
				continue;
			}

			VectorSubtract(ent->r.currentOrigin, bs->eye, dir);
			dist = VectorLength(dir);

			if (dist >= best)
			{
				continue;
			}

			vectoangles(dir, ang);

			if (!in_field_of_vision(bs->viewangles, 180, ang) ||
				!org_visible(bs->eye, ent->r.currentOrigin, c))
			{
				continue;
			}

			best = dist;
			holo = ent;
		}

		if (!holo)
		{
			return qfalse;
		}

		bot_holocron_target[c] = holo->s.number + 1;
		bot_holocron_best_dist[c] = Distance(bs->origin, holo->r.currentOrigin);
		bot_holocron_progress_time[c] = level.time;
	}

	dist = Distance(bs->origin, holo->r.currentOrigin);

	if (dist < bot_holocron_best_dist[c] - 16.0f)
	{
		bot_holocron_best_dist[c] = dist;
		bot_holocron_progress_time[c] = level.time;
	}
	else if (level.time - bot_holocron_progress_time[c] > BOT_HOLOCRON_GIVEUP || dist > BOT_HOLOCRON_SIGHT * 1.5f)
	{
		// can't get to it: leave it alone for a while
		bot_holocron_ignore[c] = holo->s.number + 1;
		bot_holocron_ignore_time[c] = level.time + BOT_HOLOCRON_IGNORE;
		bot_holocron_target[c] = 0;
		return qfalse;
	}

	// in a fight only go for one that is closer than the enemy
	if (bs->currentEnemy && bs->currentEnemy->client && bs->currentEnemy->health > 0 &&
		Distance(bs->origin, bs->currentEnemy->r.currentOrigin) < dist)
	{
		bot_holocron_progress_time[c] = level.time;
		return qfalse;
	}

	VectorCopy(holo->r.currentOrigin, bs->goalPosition);
	bs->DestIgnore = holo->s.number;

	// sitting on something a little higher, close by: jump up to it
	if (holo->r.currentOrigin[2] - bs->origin[2] > 32.0f && holo->r.currentOrigin[2] - bs->origin[2] < 128.0f &&
		DistanceHorizontal(bs->origin, holo->r.currentOrigin) < 96.0f && bs->cur_ps.groundEntityNum != ENTITYNUM_NONE)
	{
		bot_obstacle_jump_time[c] = level.time + 400; // this jump is allowed (bot_calm_movement)
		bs->jumpTime = level.time + 100;
	}

	return qtrue;
}

/*
==================
bot_sjeai 32: force fighting (2026-11-25, bot / NPC plan phase 3: ideas from jaPRO's NewBotAI - ReactToBeingGripped,
Gripkick, saber throw timing - folded into the bots' own force choice, not a second AI)
	Gripped: the one gripping him becomes his enemy (the push / absorb that follows goes at him); without push (or
	the force for it) he pulls to break it.
	Gripping: after holding his enemy a second he kicks him if close (80), else pushes him away (throws him).
	Lightning on an enemy who is knocked down, without waiting for the lightning cooldown.
	The choice made here comes first; the old priority list runs when it chose nothing.
==================
*/
static int bot_grip_held_since[MAX_CLIENTS];

// qtrue: his enemy is backing off (SHR_ReadMove)
static qboolean bot_enemy_backing_off(const bot_state_t* bs)
{
	vec3_t predicted = { 0 };

	return SHR_ReadMove(&g_entities[bs->client], bs->currentEnemy, 0.0f, predicted) == BOT_READMOVE_RETREAT
		? qtrue : qfalse;
}

static void bot_force_tactics(bot_state_t* bs, int* use_force, int* hostile)
{
	gclient_t* cl = &level.clients[bs->client];
	const int c = bs->client;

	if (!(bot_sjeai.integer & BOT_SJEAI_FORCE) || !bs->currentEnemy || !bs->currentEnemy->client)
	{
		bot_grip_held_since[c] = 0;
		return;
	}

	// gripped
	if (bs->cur_ps.fd.forceGripBeingGripped > level.time)
	{
		for (int i = 0; i < level.maxclients; i++)
		{
			gentity_t* gripper = &g_entities[i];

			if (i != c && gripper->inuse && gripper->client && gripper->client->ps.fd.forcePowersActive & (1 << FP_GRIP)
				&& gripper->client->ps.fd.forceGripentity_num == c)
			{
				if (bs->currentEnemy != gripper && pass_standard_enemy_checks(bs, gripper))
				{
					bs->currentEnemy = gripper;
					bs->enemySeenTime = level.time + ENEMY_FORGET_MS;
				}
				break;
			}
		}
		if (!(bs->cur_ps.fd.forcePowersKnown & (1 << FP_PUSH)
			&& cl->ps.fd.forcePower > forcePowerNeeded[cl->ps.fd.forcePowerLevel[FP_PUSH]][FP_PUSH])
			&& bs->cur_ps.fd.forcePowersKnown & (1 << FP_PULL)
			&& cl->ps.fd.forcePower > forcePowerNeeded[cl->ps.fd.forcePowerLevel[FP_PULL]][FP_PULL])
		{
			cl->ps.fd.forcePowerSelected = FP_PULL;
			*use_force = 1;
			*hostile = 1;
		}
		bot_grip_held_since[c] = 0;
		return;
	}

	// gripping his enemy
	if (bs->cur_ps.fd.forcePowersActive & (1 << FP_GRIP)
		&& bs->cur_ps.fd.forceGripentity_num == bs->currentEnemy->s.number)
	{
		if (!bot_grip_held_since[c])
		{
			bot_grip_held_since[c] = level.time;
		}
		else if (level.time - bot_grip_held_since[c] > 1000)
		{
			if (bs->frame_Enemy_Len < 80.0f)
			{
				bs->doBotKick = 1;
			}
			else if (bs->cur_ps.fd.forcePowersKnown & (1 << FP_PUSH)
				&& cl->ps.fd.forcePower > forcePowerNeeded[cl->ps.fd.forcePowerLevel[FP_PUSH]][FP_PUSH])
			{
				cl->ps.fd.forcePowerSelected = FP_PUSH;
				*use_force = 1;
				*hostile = 1;
				bot_grip_held_since[c] = 0;
			}
		}
		return;
	}
	bot_grip_held_since[c] = 0;

	// lightning on one who is down
	if (bs->cur_ps.fd.forcePowersKnown & (1 << FP_LIGHTNING) && bs->cur_ps.fd.forceSide == FORCE_DARKSIDE
		&& PM_InKnockDown(&bs->currentEnemy->client->ps) && bs->frame_Enemy_Len < FORCE_LIGHTNING_RADIUS
		&& cl->ps.fd.forcePower > 50)
	{
		cl->ps.fd.forcePowerSelected = FP_LIGHTNING;
		s_botNextLightning[c] = level.time + Q_irand(BOT_LIGHTNING_MIN_DELAY, BOT_LIGHTNING_MAX_DELAY);
		*use_force = 1;
		*hostile = 1;
	}
}

void standard_bot_ai(bot_state_t* bs)
{
	const int saberNum = 0;
	int doing_fallback = 0;
	int fj_halt = 0;
	vec3_t a = { 0 };
	vec3_t ang = { 0 };
	vec3_t a_fo = { 0 };
	float reaction = 0.0f;
	int meleestrafe = 0;
	int use_the_force = qfalse;
	int forceHostile = 0;
	gentity_t* friend_in_lof = 0;
	vec3_t pre_frame_g_angles = { 0 };
	vec3_t moveDir = { 0 };
	const saberInfo_t* saber1 = BG_MySaber(bs->client, 0);
	const saberInfo_t* saber2 = BG_MySaber(bs->client, 1);
	gentity_t* botEnt = &g_entities[bs->client];

	if (bot_is_droid(bs))
	{
		bs->currentEnemy = NULL;
	}

	qboolean dualSabers = qfalse;
	qboolean staffSaber = qfalse;

	if (saber2 && saber2->model[0])
	{
		dualSabers = qtrue;
	}

	if (saber1->numBlades > 1)
	{
		staffSaber = qtrue;
	}

	//Reset the action states
	bs->doAttack = qfalse;
	bs->doAltAttack = qfalse;
	bs->doSaberThrow = qfalse;
	bs->doBotKick = qfalse;
	bs->doWalk = qfalse;
	bs->virtualWeapon = bs->cur_ps.weapon;

	if (gDeactivated || g_entities[bs->client].client->tempSpectate > level.time)
	{
		bs->wpCurrent = NULL;
		bs->currentEnemy = NULL;
		bs->wpDestination = NULL;
		bs->wpDirection = 0;
		clear_route(bs->botRoute);
		VectorClear(bs->lastDestPosition);
		bs->wpSpecial = qfalse;

		//reset tactical stuff
		bs->tacticEntity = NULL;
		bs->objectiveType = 0;
		bs->MiscBotFlags = 0;
		return;
	}

	if (g_entities[bs->client].inuse &&
		g_entities[bs->client].client &&
		g_entities[bs->client].client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		bs->wpCurrent = NULL;
		bs->currentEnemy = NULL;
		bs->wpDestination = NULL;
		bs->wpDirection = 0;
		return;
	}

	// a free swoop near and somebody to go after: get on it and ride him down
	if (bot_vehicle_ai(bs))
	{
		return;
	}

#ifndef FINAL_BUILD
	if (bot_getinthecarrr.integer)
	{ //stupid vehicle debug, I tire of having to connect another client to test passengers.
		if (botEnt->inuse && botEnt->client && botEnt->client->ps.m_iVehicleNum)
		{ //in a vehicle, so...
			bs->noUseTime = level.time + 5000;

			if (bot_getinthecarrr.integer != 2)
			{
				trap->EA_MoveForward(bs->client);

				if (bot_getinthecarrr.integer == 3)
				{ //use alt fire
					trap->EA_Alt_Attack(bs->client);
				}
			}
		}
		else
		{ //find one, get in
			int i = 0;
			gentity_t* vehicle = NULL;
			//find the nearest, manned vehicle
			while (i < MAX_GENTITIES)
			{
				vehicle = &g_entities[i];

				if (vehicle->inuse && vehicle->client && vehicle->s.eType == ET_NPC &&
					vehicle->s.NPC_class == CLASS_VEHICLE && vehicle->m_pVehicle &&
					(vehicle->client->ps.m_iVehicleNum || bot_getinthecarrr.integer == 2))
				{ //ok, this is a vehicle, and it has a pilot/passengers
					break;
				}
				i++;
			}
			if (i != MAX_GENTITIES && vehicle)
			{ //broke before end so we must've found something
				vec3_t v;

				VectorSubtract(vehicle->client->ps.origin, bs->origin, v);
				VectorNormalize(v);
				vectoangles(v, bs->goalAngles);
				move_toward_ideal_angles(bs);
				trap->EA_Move(bs->client, v, 5000.0f);

				if (bs->noUseTime < (level.time - 400))
				{
					bs->noUseTime = level.time + 500;
				}
			}
		}

		return;
	}
#endif

	if (bot_forgimmick.integer)
	{
		bs->wpCurrent = NULL;
		bs->currentEnemy = NULL;
		bs->wpDestination = NULL;
		bs->wpDirection = 0;

		if (bot_forgimmick.integer == 2)
		{
			//for debugging saber stuff, this is handy
			trap->EA_Attack(bs->client);
		}

		if (bot_forgimmick.integer == 3)
		{
			//for testing cpu usage moving around rmg terrain without AI
			vec3_t mdir = { 0 };

			VectorSubtract(bs->origin, vec3_origin, mdir);
			VectorNormalize(mdir);
			trap->EA_Attack(bs->client);
			trap->EA_Move(bs->client, mdir, 5000);
		}

		if (bot_forgimmick.integer == 4)
		{
			//constantly move toward client 0
			if (g_entities[0].client && g_entities[0].inuse)
			{
				vec3_t mdir = { 0 };

				VectorSubtract(g_entities[0].client->ps.origin, bs->origin, mdir);
				VectorNormalize(mdir);
				trap->EA_Move(bs->client, mdir, 5000);
			}
		}

		if (bs->forceMove_Forward)
		{
			if (bs->forceMove_Forward > 0)
			{
				trap->EA_MoveForward(bs->client);
			}
			else
			{
				trap->EA_MoveBack(bs->client);
			}
		}
		if (bs->forceMove_Right)
		{
			if (bs->forceMove_Right > 0)
			{
				trap->EA_MoveRight(bs->client);
			}
			else
			{
				trap->EA_MoveLeft(bs->client);
			}
		}
		if (bs->forceMove_Up)
		{
			trap->EA_Jump(bs->client);
		}
		return;
	}

	if (level.gametype == GT_SIEGE && level.time - level.startTime < 10000)
	{
		//make sure that the bots aren't all on the same team after map changes.
		select_best_siege_class(bs->client, qfalse);
	}

	if (bs->cur_ps.pm_type == PM_INTERMISSION
		|| g_entities[bs->client].client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		//in intermission
		//Mash the button to prevent the game from sticking on one level.
		if (level.gametype == GT_SIEGE)
		{
			//hack to get the bots to spawn into seige games after the game has started
			if (g_entities[bs->client].client->sess.siegeDesiredTeam != SIEGETEAM_TEAM1
				&& g_entities[bs->client].client->sess.siegeDesiredTeam != SIEGETEAM_TEAM2)
			{
				//we're not on a team, go onto the best team available.
				g_entities[bs->client].client->sess.siegeDesiredTeam = PickTeam(bs->client);
			}

			select_best_siege_class(bs->client, qtrue);
		}

		if (!(g_entities[bs->client].client->pers.cmd.buttons & BUTTON_ATTACK))
		{
			//only tap the button if it's not currently being pressed
			trap->EA_Attack(bs->client);
		}
		return;
	}

	if (!bs->lastDeadTime)
	{
		//just spawned in?
		bs->lastDeadTime = level.time;
		bs->MiscBotFlags = 0;
		bs->orderEntity = NULL;
		bs->ordererNum = bs->client;
		VectorClear(bs->DestPosition);
		bs->DestIgnore = -1;
	}

	if (g_entities[bs->client].health < 1 || g_entities[bs->client].client->ps.pm_type == PM_DEAD)
	{
		bs->lastDeadTime = level.time;

		if (!bs->deathActivitiesDone && bs->lastHurt && bs->lastHurt->client && bs->lastHurt->s.number != bs->client)
		{
			bot_death_notify(bs);
			if (pass_loved_one_check(bs, bs->lastHurt))
			{
				//CHAT: Died
				bs->chatObject = bs->lastHurt;
				bs->chatAltObject = NULL;
				BotDoChat(bs, "Died", 0);
			}
			else if (!pass_loved_one_check(bs, bs->lastHurt) &&
				botstates[bs->lastHurt->s.number] &&
				pass_loved_one_check(botstates[bs->lastHurt->s.number], &g_entities[bs->client]))
			{
				//killed by a bot that I love, but that does not love me
				bs->chatObject = bs->lastHurt;
				bs->chatAltObject = NULL;
				BotDoChat(bs, "KilledOnPurposeByLove", 0);
			}

			bs->deathActivitiesDone = 1;
		}

		bs->wpCurrent = NULL;
		bs->currentEnemy = NULL;
		bs->wpDestination = NULL;
		bs->wpCamping = NULL;
		bs->wpCampingTo = NULL;
		bs->wpStoreDest = NULL;
		bs->wpDestIgnoreTime = 0;
		bs->wpDestSwitchTime = 0;
		bs->wpSeenTime = 0;
		bs->wpDirection = 0;
		VectorClear(bs->lastDestPosition);
		clear_route(bs->botRoute);
		bs->tacticEntity = NULL;
		bs->objectiveType = 0;
		bs->MiscBotFlags = 0;
		bs->cur_ps.saberFatigueChainCount = MISHAPLEVEL_NONE;
		bs->cur_ps.fd.blockPoints = BLOCK_POINTS_MAX; //reset block points on death so bots don't get stuck in a bad block state after dying

		if (rand() % 10 < 5 &&
			(!bs->doChat || bs->chatTime < level.time))
		{
			trap->EA_Attack(bs->client);

			if (dualSabers && bs->cur_ps.fd.saberAnimLevel != SS_DUAL)
			{//dual sabers
				Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
			}

			if (staffSaber && bs->cur_ps.fd.saberAnimLevel != SS_STAFF)
			{//dual sabers
				Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
			}

			if (!dualSabers && !staffSaber
				&& (bs->cur_ps.fd.saberAnimLevel != SS_FAST &&
					bs->cur_ps.fd.saberAnimLevel != SS_TAVION &&
					bs->cur_ps.fd.saberAnimLevel != SS_MEDIUM &&
					bs->cur_ps.fd.saberAnimLevel != SS_STRONG &&
					bs->cur_ps.fd.saberAnimLevel != SS_DESANN &&
					bs->cur_ps.fd.saberAnimLevel != SS_BLASTER))
			{//using a single saber
				Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
			}
		}

		return;
	}

	bot_check_speak(&g_entities[bs->client], qfalse);

	if (PM_InLedgeMove(bs->cur_ps.legsAnim))
	{
		//we're in a ledge move, just pull up for now
		trap->EA_MoveForward(bs->client);
		return;
	}

	// Execute delayed saber-style switch if scheduled
	if (bs->nextStyleSwitchTime > 0 && bs->saberSpecialist &&
		level.time >= bs->nextStyleSwitchTime)
	{
		Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
		bs->nextStyleSwitchTime = 0;
	}

	if (bs->cur_ps.saberLockTime > level.time)
	{
		//bot is in a saber lock
		//AI cheats by knowing their enemy's fp level, if they're low on fP, try to super break finish them.
		if (g_entities[bs->cur_ps.saberLockEnemy].client->ps.fd.forcePower < 50)
		{
			trap->EA_Attack(bs->client);
		}
		if (g_entities[bs->cur_ps.saberLockEnemy].client->ps.fd.blockPoints < BLOCKPOINTS_HALF)
		{
			trap->EA_Attack(bs->client);
		}
		return;
	}

	VectorCopy(bs->goalAngles, pre_frame_g_angles);

	bs->doAttack = 0;
	bs->doAltAttack = 0;
	advanced_scanfor_enemies(bs);

	//determine which tactic we want to use.

	if (bs->isSquadLeader)
	{
		commander_bot_ai(bs);
	}
	else
	{
		bot_do_teamplay_ai(bs);
	}

	if (!bs->currentEnemy)
	{
		bs->frame_Enemy_Vis = 0;
	}

	if (bs->revengeEnemy && bs->revengeEnemy->client &&
		bs->revengeEnemy->client->pers.connected != CON_CONNECTED && bs->revengeEnemy->client->pers.connected !=
		CON_CONNECTING)
	{
		bs->revengeEnemy = NULL;
		bs->revengeHateLevel = 0;
	}

	if (bs->currentEnemy && bs->currentEnemy->client &&
		bs->currentEnemy->client->pers.connected != CON_CONNECTED && bs->currentEnemy->client->pers.connected !=
		CON_CONNECTING)
	{
		bs->currentEnemy = NULL;
	}

	fj_halt = 0;

#ifndef FORCEJUMP_INSTANTMETHOD
	if (bs->forceJumpChargeTime > level.time)
	{
		use_the_force = 1;
		forceHostile = 0;
	}

	if (bs->currentEnemy && bs->currentEnemy->client && bs->frame_Enemy_Vis && bs->forceJumpChargeTime < level.time)
#else
	if (bs->currentEnemy && bs->currentEnemy->client && bs->frame_Enemy_Vis)
#endif
	{
		// Compute angle to enemy once
		vec3_t toEnemyAngles = { 0 };
		vec3_t toEnemyVec = { 0 };
		qboolean forceOnlyDark = (g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER);
		qboolean forceOnlyLight = (g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER);
		qboolean GunnerRage = (g_entities[bs->client].client->pers.botclass == BCLASS_WOOKIEMELEE ||
			g_entities[bs->client].client->pers.botclass == BCLASS_WOOKIE ||
			g_entities[bs->client].client->pers.botclass == BCLASS_CHEWIE);
		VectorSubtract(bs->currentEnemy->client->ps.origin, bs->eye, toEnemyVec);
		vectoangles(toEnemyVec, toEnemyAngles);

		// bot_sjeai 32: force fighting (grip break / grip finisher / lightning on one who is down) comes first
		int sje_force_chosen = 0;
		bot_force_tactics(bs, &sje_force_chosen, &forceHostile);

		if (sje_force_chosen)
		{
			use_the_force = 1;
		}
		// -----------------------------
		// PRIORITY 1: PUSH (escape grip / emergency)
		// -----------------------------
		else if (bs->cur_ps.fd.forcePowersKnown & (1 << FP_PUSH) &&
			(bs->doForcePush > level.time || bs->cur_ps.fd.forceGripBeingGripped > level.time) &&
			level.clients[bs->client].ps.fd.forcePower > forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_PUSH]][FP_PUSH])
		{
			level.clients[bs->client].ps.fd.forcePowerSelected = FP_PUSH;
			use_the_force = 1;
			forceHostile = 1;
		}
		else if ((forceOnlyDark || forceOnlyLight) && bs->cur_ps.fd.forcePowersKnown & (1 << FP_PUSH) &&
			bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER_CLOSE &&
			level.clients[bs->client].ps.fd.forcePower > 30 &&
			in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
		{
			level.clients[bs->client].ps.fd.forcePowerSelected = FP_PUSH;
			use_the_force = 1;
			forceHostile = 1;
		}

		// -----------------------------
		// DARK SIDE LOGIC
		// -----------------------------
		else if (bs->cur_ps.fd.forceSide == FORCE_DARKSIDE)
		{
			// Maintain active grip
			if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_GRIP)) &&
				(bs->cur_ps.fd.forcePowersActive & (1 << FP_GRIP)) &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_GRIP;
				use_the_force = 1;
				forceHostile = 1;
			}
			// Lightning
			else if (forceOnlyDark && Q_irand(0, 3) && (bs->cur_ps.fd.forcePowersKnown & (1 << FP_LIGHTNING)) &&
				level.time >= s_botNextLightning[bs->client] && // cooldown between uses
				bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER &&
				level.clients[bs->client].ps.fd.forcePower > 50 &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_LIGHTNING;
				s_botNextLightning[bs->client] = level.time + Q_irand(BOT_LIGHTNING_MIN_DELAY, BOT_LIGHTNING_MAX_DELAY);
				use_the_force = 1;
				forceHostile = 1;
			}
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_LIGHTNING)) &&
				level.time >= s_botNextLightning[bs->client] && // cooldown between uses
				bs->frame_Enemy_Len < FORCE_LIGHTNING_RADIUS &&
				level.clients[bs->client].ps.fd.forcePower > 50 &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_LIGHTNING;
				s_botNextLightning[bs->client] = level.time + Q_irand(BOT_LIGHTNING_MIN_DELAY, BOT_LIGHTNING_MAX_DELAY);
				use_the_force = 1;
				forceHostile = 1;
			}
			// Grip (new attempt)
			else if (forceOnlyDark && Q_irand(0, 3) && (bs->cur_ps.fd.forcePowersKnown & (1 << FP_GRIP)) &&
				bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_GRIP]][FP_GRIP] &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_GRIP;
				use_the_force = 1;
				forceHostile = 1;
			}
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_GRIP)) &&
				bs->frame_Enemy_Len < MAX_GRIP_DISTANCE &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_GRIP]][FP_GRIP] &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_GRIP;
				use_the_force = 1;
				forceHostile = 1;
			}
			// Rage (low health)
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_RAGE)) &&
				g_entities[bs->client].health < 25 &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_RAGE]][FP_RAGE])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_RAGE;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Rage (bowcaster special case)
			else if (GunnerRage &&
				(bs->cur_ps.fd.forcePowersKnown & (1 << FP_RAGE)) &&
				g_entities[bs->client].health < 75 &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_RAGE]][FP_RAGE])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_RAGE;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Drain
			else if (forceOnlyDark && Q_irand(0, 3) && (bs->cur_ps.fd.forcePowersKnown & (1 << FP_DRAIN)) &&
				bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER &&
				level.clients[bs->client].ps.fd.forcePower > 50 &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles) &&
				bs->currentEnemy->client->ps.fd.forcePower > 10 &&
				bs->currentEnemy->client->ps.fd.forceSide == FORCE_LIGHTSIDE)
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_DRAIN;
				use_the_force = 1;
				forceHostile = 1;
			}
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_DRAIN)) &&
				bs->frame_Enemy_Len < MAX_DRAIN_DISTANCE &&
				level.clients[bs->client].ps.fd.forcePower > 50 &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles) &&
				bs->currentEnemy->client->ps.fd.forcePower > 10 &&
				bs->currentEnemy->client->ps.fd.forceSide == FORCE_LIGHTSIDE)
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_DRAIN;
				use_the_force = 1;
				forceHostile = 1;
			}
		}

		// -----------------------------
		// LIGHT SIDE LOGIC
		// -----------------------------
		else if (bs->cur_ps.fd.forceSide == FORCE_LIGHTSIDE)
		{
			// Absorb to escape grip
			if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_ABSORB)) &&
				bs->cur_ps.fd.forceGripCripple &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_ABSORB]][FP_ABSORB])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_ABSORB;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Absorb lightning
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_ABSORB)) &&
				bs->cur_ps.electrifyTime >= level.time &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_ABSORB]][FP_ABSORB])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_ABSORB;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Mind trick
			else if (forceOnlyLight && (bs->cur_ps.fd.forcePowersKnown & (1 << FP_TELEPATHY)) &&
				bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_TELEPATHY]][FP_TELEPATHY] &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles) &&
				!(bs->currentEnemy->client->ps.fd.forcePowersActive & (1 << FP_SEE)))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_TELEPATHY;
				use_the_force = 1;
				forceHostile = 1;
			}
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_TELEPATHY)) &&
				bs->frame_Enemy_Len < MAX_TRICK_DISTANCE &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_TELEPATHY]][FP_TELEPATHY] &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles) &&
				!(bs->currentEnemy->client->ps.fd.forcePowersActive & (1 << FP_SEE)))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_TELEPATHY;
				use_the_force = 1;
				forceHostile = 1;
			}
			// Absorb (low health vs dark side)
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_ABSORB)) &&
				g_entities[bs->client].health < 75 &&
				bs->currentEnemy->client->ps.fd.forceSide == FORCE_DARKSIDE &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_ABSORB]][FP_ABSORB])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_ABSORB;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Protect (low health)
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_PROTECT)) &&
				g_entities[bs->client].health < 35 &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_PROTECT]][FP_PROTECT])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_PROTECT;
				use_the_force = 1;
				forceHostile = 0;
			}
		}

		// -----------------------------
		// LOST SABER LOGIC
		// -----------------------------
		else if (!(g_entities[bs->client].client &&
			(g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER ||
				g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER)) &&
			bs->cur_ps.saberInFlight && !bs->cur_ps.saberEntityNum)
		{
			const gentity_t* saberEnt =
				&g_entities[g_entities[bs->client].client->saberStoredIndex];

			if (saberEnt->s.pos.trType == TR_STATIONARY)
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_SABERTHROW;
				use_the_force = 1;
				forceHostile = 0;
			}
		}

		if (!use_the_force)
		{
			//try neutral powers
			if (bs->cur_ps.fd.forcePowersKnown & 1 << FP_PUSH && bs->cur_ps.fd.forceGripBeingGripped > level.time &&
				level.clients[bs->client].ps.fd.forcePower > forcePowerNeeded[level.clients[bs->client].ps.fd.
				forcePowerLevel[FP_PUSH]][FP_PUSH] && in_field_of_vision(bs->viewangles, 50, a_fo))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_PUSH;
				use_the_force = 1;
				forceHostile = 1;
			}
			else if (bs->cur_ps.fd.forcePowersKnown & 1 << FP_SPEED && g_entities[bs->client].health < 25 && level.
				clients[bs->client].ps.fd.forcePower > forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[
					FP_SPEED]][FP_SPEED])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_SPEED;
				use_the_force = 1;
				forceHostile = 0;
			}
			else if (bs->cur_ps.fd.forcePowersKnown & 1 << FP_SEE &&
				bot_mind_tricked(bs->client, bs->currentEnemy->s.number) && level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_SEE]][FP_SEE])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_SEE;
				use_the_force = 1;
				forceHostile = 0;
			}
			else if (Bot_PushPullAllowed(bs)) // g_saberAITactics: a saber bot waits between pushes / pulls
			{
				if (Bot_PushPullTactics(bs) ? Q_irand(0, 1) == 0
					: rand() % 10 < 5 && bs->doForcePushPullSpamTime > level.time)
				{
					if (bs->cur_ps.fd.forcePowersKnown & 1 << FP_PULL && bs->frame_Enemy_Len < 256 && level.clients[
						bs->client].ps.fd.forcePower > 75 && in_field_of_vision(bs->viewangles, 50, a_fo))
					{
						level.clients[bs->client].ps.fd.forcePowerSelected = FP_PULL;
						use_the_force = 1;
						forceHostile = 1;
						Bot_PushPullUsed(bs);
					}

					bs->doForcePushPullSpamTime = level.time + 500;
				}
				else
				{
					if (bs->cur_ps.fd.forcePowersKnown & 1 << FP_PUSH && bs->frame_Enemy_Len < 256 && level.clients[
						bs->client].ps.fd.forcePower > 75 && in_field_of_vision(bs->viewangles, 50, a_fo))
					{
						level.clients[bs->client].ps.fd.forcePowerSelected = FP_PUSH;
						use_the_force = 1;
						forceHostile = 1;
						Bot_PushPullUsed(bs);
					}

					bs->doForcePushPullSpamTime = level.time + 500;
				}
			}
		}
	}

	if (!use_the_force)
	{
		//try powers that we don't care if we have an enemy for
		if (bs->cur_ps.fd.forcePowersKnown & 1 << FP_HEAL && g_entities[bs->client].health < 50 && level.clients[bs
			->client].ps.fd.forcePower > forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_HEAL]][
				FP_HEAL] && bs->cur_ps.fd.forcePowerLevel[FP_HEAL] > FORCE_LEVEL_1)
		{
			level.clients[bs->client].ps.fd.forcePowerSelected = FP_HEAL;
			use_the_force = 1;
			forceHostile = 0;
		}
		else if (bs->cur_ps.fd.forcePowersKnown & 1 << FP_HEAL && g_entities[bs->client].health < 50 && level.
			clients[bs->client].ps.fd.forcePower > forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[
				FP_HEAL]][FP_HEAL] && !bs->currentEnemy && bs->isCamping > level.time)
		{
			//only meditate and heal if we're camping
			level.clients[bs->client].ps.fd.forcePowerSelected = FP_HEAL;
			use_the_force = 1;
			forceHostile = 0;
		}
	}

	// the SJE SP powers (bot_sp_power): when nothing above was chosen
	if (!use_the_force && bs->currentEnemy && bs->currentEnemy->client && bs->frame_Enemy_Vis)
	{
		vec3_t toEnemyVec = { 0 }, toEnemyAngles = { 0 };
		VectorSubtract(bs->currentEnemy->client->ps.origin, bs->eye, toEnemyVec);
		vectoangles(toEnemyVec, toEnemyAngles);
		const int spPower = bot_sp_power(bs, toEnemyAngles);
		if (spPower != -1)
		{
			level.clients[bs->client].ps.fd.forcePowerSelected = spPower;
			use_the_force = 1;
			forceHostile = 1;
		}
	} // SS_BLASTER (2026-10-14)

	if (use_the_force && forceHostile)
	{
		if (bs->currentEnemy && bs->currentEnemy->client &&
			!ForcePowerUsableOn(&g_entities[bs->client], bs->currentEnemy,
				level.clients[bs->client].ps.fd.forcePowerSelected))
		{
			use_the_force = 0;
			forceHostile = 0;
		}
	}

	doing_fallback = 0;

	bs->deathActivitiesDone = 0;

	if (bot_is_jet_class(bs))
	{
		bot_boba_think(bs); // SP Boba Fett: tactics, jetpack flight, flamethrower
	}

	if (bot_use_inventory_item(bs))
	{
		if (rand() % 10 < 5)
		{
			trap->EA_Use(bs->client);
		}
	}

	if (g_AllowBotBuyItem.integer)
	{
		// HEALTH
		if (bs->cur_ps.stats[STAT_HEALTH] <= 50)
		{
			bot_buy_item(bs, "health");
		}
		// ARMOR
		else if (bs->cur_ps.stats[STAT_ARMOR] <= 50)
		{
			bot_buy_item(bs, "shield");
		}
		else
		{
			// Only run weapon logic if cooldown expired
			if (level.time >= bs->nextBuyTime)
			{
				int weaponCount = 0;
				for (int i = 0; i < WP_NUM_WEAPONS; i++)
				{
					if (BG_HasWeapon(bs->cur_ps.stats, i))
					{
						weaponCount++;
					}
				}

				if (weaponCount < 4)
				{
					switch (rand() % 35)
					{
					case 5:  bot_buy_item(bs, "pistol"); break;
					case 10: bot_buy_item(bs, "blaster"); break;
					case 15: bot_buy_item(bs, "bowcaster"); break;
					case 16: bot_buy_item(bs, "repeater"); break;
					case 20: bot_buy_item(bs, "flechette"); break;
					default: bot_buy_item(bs, "seeker"); break;
					}
				}

				// Set cooldown AFTER buying
				bs->nextBuyTime = level.time + Q_irand(120, 180) * 1000; // 2026-11-14: was Q_irand(120000, 180000), over the irand range limit (QRAND_MAX)
			}
		}
	}

	if (bs->cur_ps.ammo[weaponData[bs->cur_ps.weapon].ammoIndex] < weaponData[bs->cur_ps.weapon].energyPerShot)
	{
		if (g_AllowBotBuyItem.integer && level.time >= bs->nextBuyTime)
		{
			if (g_entities[bs->client].client->ps.weapon == WP_BLASTER ||
				g_entities[bs->client].client->ps.weapon == WP_BRYAR_PISTOL ||
				g_entities[bs->client].client->ps.weapon == WP_BRYAR_OLD)
			{
				bot_buy_item(bs, "energy");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_DISRUPTOR ||
				g_entities[bs->client].client->ps.weapon == WP_BOWCASTER ||
				g_entities[bs->client].client->ps.weapon == WP_DEMP2)
			{
				bot_buy_item(bs, "powercells");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_REPEATER ||
				g_entities[bs->client].client->ps.weapon == WP_Z6_ROTARY_CANNON ||
				g_entities[bs->client].client->ps.weapon == WP_FLECHETTE ||
				g_entities[bs->client].client->ps.weapon == WP_CONCUSSION)
			{
				bot_buy_item(bs, "bolts");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_ROCKET_LAUNCHER)
			{
				bot_buy_item(bs, "rockets");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_THERMAL)
			{
				bot_buy_item(bs, "thermal");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_TRIP_MINE)
			{
				bot_buy_item(bs, "mine");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_DET_PACK)
			{
				bot_buy_item(bs, "detpack");
			}

			// Set cooldown AFTER buying
			bs->nextBuyTime = level.time + Q_irand(120, 180) * 1000; // 2026-11-14: was Q_irand(120000, 180000), over the irand range limit (QRAND_MAX)
		}
		else
		{
			if (BotTryAnotherWeapon(bs))
			{
				return;
			}
		}
	}
	else
	{
		int sel_result = 0;
		if (bs->currentEnemy && bs->lastVisibleEnemyIndex == bs->currentEnemy->s.number &&
			bs->frame_Enemy_Vis && bs->forceWeaponSelect)
		{
			bs->forceWeaponSelect = 0;
		}

		if (bs->plantContinue > level.time)
		{
			bs->doAttack = 1;
			bs->destinationGrabTime = 0;
		}

		if (!bs->forceWeaponSelect && bs->cur_ps.hasDetPackPlanted && bs->plantKillEmAll > level.time)
		{
			bs->forceWeaponSelect = WP_DET_PACK;
		}

		if (bs->forceWeaponSelect)
		{
			sel_result = bot_select_choice_weapon(bs, bs->forceWeaponSelect, 1);
		}

		if (sel_result)
		{
			if (sel_result == 2)
			{
				//newly selected
				return;
			}
		}
		else if (bot_is_jet_class(bs) && bs->currentEnemy ? bot_boba_select_weapon(bs) : bot_select_ideal_weapon(bs))
		{
			return;
		}
	}

	reaction = bs->skills.reflex / bs->settings.skill;

	if (reaction < 0)
	{
		reaction = 0;
	}
	if (reaction > 2000)
	{
		reaction = 2000;
	}

	if (!bs->currentEnemy)
	{
		bs->timeToReact = level.time + reaction;
	}

	if (bs->cur_ps.weapon == WP_DET_PACK && bs->cur_ps.hasDetPackPlanted && bs->plantKillEmAll > level.time)
	{
		bs->doAltAttack = 1;
	}

	if (bs->wpCamping)
	{
		if (bs->isCamping < level.time)
		{
			bs->wpCamping = NULL;
			bs->isCamping = 0;
		}

		if (bs->currentEnemy && bs->frame_Enemy_Vis)
		{
			bs->wpCamping = NULL;
			bs->isCamping = 0;
		}
	}

	if (bs->wpCurrent &&
		(bs->wpSeenTime < level.time || bs->wpTravelTime < level.time))
	{
		bs->wpCurrent = NULL;
	}

	if (bs->currentEnemy)
	{
		if (bs->enemySeenTime < level.time ||
			!pass_standard_enemy_checks(bs, bs->currentEnemy))
		{
			if (bs->revengeEnemy == bs->currentEnemy &&
				bs->currentEnemy->health < 1 &&
				bs->lastAttacked && bs->lastAttacked == bs->currentEnemy)
			{
				bs->chatObject = bs->revengeEnemy;
				bs->chatAltObject = NULL;
				BotDoChat(bs, "KilledHatedOne", 1);
				bs->revengeEnemy = NULL;
				bs->revengeHateLevel = 0;
			}
			else if (bs->currentEnemy->health < 1 && pass_loved_one_check(bs, bs->currentEnemy) &&
				bs->lastAttacked && bs->lastAttacked == bs->currentEnemy)
			{
				bs->chatObject = bs->currentEnemy;
				bs->chatAltObject = NULL;
				BotDoChat(bs, "Killed", 0);
			}

			bs->currentEnemy = NULL;
		}
	}

	if (bot_honorableduelacceptance.integer)
	{
		if (bs->currentEnemy && bs->currentEnemy->client &&
			g_privateDuel.integer &&
			bs->frame_Enemy_Vis &&
			bs->frame_Enemy_Len < 400)

		{
			vec3_t e_ang_vec = { 0 };

			VectorSubtract(bs->currentEnemy->client->ps.origin, bs->eye, e_ang_vec);

			if (in_field_of_vision(bs->viewangles, 100, e_ang_vec))
			{
				if (bs->currentEnemy->client->ps.duelIndex == bs->client &&
					bs->currentEnemy->client->ps.duelTime > level.time &&
					!bs->cur_ps.duelInProgress)
				{
					Cmd_EngageDuel_f(&g_entities[bs->client]);
				}

				bs->doAttack = 0;
				bs->doAltAttack = 0;
				bs->doBotKick = 0;
				bs->botChallengingTime = level.time + 100;
			}
		}
	}

	if (!bs->wpCurrent)
	{
		int wp = 0;
		wp = get_nearest_visible_wp(bs->origin, bs->client);

		if (wp != -1)
		{
			bs->wpCurrent = gWPArray[wp];
			bs->wpSeenTime = level.time + 1500;
			bs->wpTravelTime = level.time + 10000; //never take more than 10 seconds to travel to a waypoint
		}
	}

	if (bs->enemySeenTime < level.time || !bs->frame_Enemy_Vis || !bs->currentEnemy ||
		bs->currentEnemy)
	{
		int enemy = 0;
		enemy = scan_for_enemies(bs);

		if (enemy != -1)
		{
			bs->currentEnemy = &g_entities[enemy];
			bs->enemySeenTime = level.time + ENEMY_FORGET_MS;
		}
	}

	if (!bs->squadLeader && !bs->isSquadLeader)
	{
		bot_scan_for_leader(bs);
	}

	if (!bs->squadLeader && bs->squadCannotLead < level.time)
	{
		//if still no leader after scanning, then become a squad leader
		bs->isSquadLeader = 1;
	}

	if (bs->isSquadLeader && bs->squadLeader)
	{
		//we don't follow anyone if we are a leader
		bs->squadLeader = NULL;
	}

	//ESTABLISH VISIBILITIES AND DISTANCES FOR THE WHOLE FRAME HERE
	if (bs->wpCurrent)
	{
		int vis_result = 0;
		if (RMG.integer)
		{
			//this is somewhat hacky, but in RMG we don't really care about vertical placement because points are scattered across only the terrain.
			vec3_t vec_b = { 0 }, vec_c = { 0 };

			vec_b[0] = bs->origin[0];
			vec_b[1] = bs->origin[1];
			vec_b[2] = bs->origin[2];

			vec_c[0] = bs->wpCurrent->origin[0];
			vec_c[1] = bs->wpCurrent->origin[1];
			vec_c[2] = vec_b[2];

			VectorSubtract(vec_c, vec_b, a);
		}
		else
		{
			VectorSubtract(bs->wpCurrent->origin, bs->origin, a);
		}
		bs->frame_Waypoint_Len = VectorLength(a);

		vis_result = wp_org_visible(&g_entities[bs->client], bs->origin, bs->wpCurrent->origin, bs->client);

		if (vis_result == 2)
		{
			bs->frame_Waypoint_Vis = 0;
			bs->wpSeenTime = 0;
			bs->wpDestination = NULL;
			bs->wpDestIgnoreTime = level.time + 5000;

			if (bs->wpDirection)
			{
				bs->wpDirection = 0;
			}
			else
			{
				bs->wpDirection = 1;
			}
		}
		else if (vis_result)
		{
			bs->frame_Waypoint_Vis = 1;
		}
		else
		{
			bs->frame_Waypoint_Vis = 0;
		}
	}

	if (bs->currentEnemy)
	{
		vec3_t eorg = { 0 };
		if (bs->currentEnemy->client)
		{
			VectorCopy(bs->currentEnemy->client->ps.origin, eorg);
			eorg[2] += bs->currentEnemy->client->ps.viewheight;
		}
		else
		{
			VectorCopy(bs->currentEnemy->s.origin, eorg);
		}

		VectorSubtract(eorg, bs->eye, a);
		bs->frame_Enemy_Len = VectorLength(a);

		if (org_visible(bs->eye, eorg, bs->client))
		{
			bs->frame_Enemy_Vis = 1;
			VectorCopy(eorg, bs->lastEnemySpotted);
			VectorCopy(bs->origin, bs->hereWhenSpotted);
			bs->lastVisibleEnemyIndex = bs->currentEnemy->s.number;
			bs->hitSpotted = 0;
		}
		else
		{
			bs->frame_Enemy_Vis = 0;
		}
	}
	else
	{
		bs->lastVisibleEnemyIndex = ENTITYNUM_NONE;
	}
	//END

	if (bs->frame_Enemy_Vis)
	{
		bs->enemySeenTime = level.time + ENEMY_FORGET_MS;
	}

	if (bs->wpCurrent)
	{
		int goal_wp_index = 0;
		int wp_touch_dist = BOT_WPTOUCH_DISTANCE;
		wp_constant_routine(bs);

		if (!bs->wpCurrent)
		{
			//WPConstantRoutine has the ability to nullify the waypoint if it fails certain checks, so..
			return;
		}

		if (bs->wpCurrent->flags & WPFLAG_WAITFORFUNC)
		{
			if (!check_for_func(bs->wpCurrent->origin, -1))
			{
				bs->beStill = level.time + 500; //no func brush under.. wait
			}
		}
		if (bs->wpCurrent->flags & WPFLAG_NOMOVEFUNC)
		{
			if (check_for_func(bs->wpCurrent->origin, -1))
			{
				bs->beStill = level.time + 500; //func brush under.. wait
			}
		}
		if (bot_lift_wait(bs))
		{
			bs->beStill = level.time + 100; // bot_movers: waiting for a lift, or riding it
		}
		bot_route_stall_check(bs); // bot_sjeai 256: no closer to this waypoint for a while: take another way
		if (!bs->wpCurrent)
		{
			return;
		}

		if (bs->frame_Waypoint_Vis || bs->wpCurrent->flags & WPFLAG_NOVIS)
		{
			if (RMG.integer)
			{
				bs->wpSeenTime = level.time + 5000;
				//if we lose sight of the point, we have 1.5 seconds to regain it before we drop it
			}
			else
			{
				bs->wpSeenTime = level.time + 1500;
				//if we lose sight of the point, we have 1.5 seconds to regain it before we drop it
			}
		}
		VectorCopy(bs->wpCurrent->origin, bs->goalPosition);
		if (bs->wpDirection)
		{
			goal_wp_index = bs->wpCurrent->index - 1;
		}
		else
		{
			goal_wp_index = bs->wpCurrent->index + 1;
		}

		if (bs->wpCamping)
		{
			VectorSubtract(bs->wpCampingTo->origin, bs->origin, a);
			vectoangles(a, ang);
			VectorCopy(ang, bs->goalAngles);

			VectorSubtract(bs->origin, bs->wpCamping->origin, a);
			if (VectorLength(a) < 64)
			{
				VectorCopy(bs->wpCamping->origin, bs->goalPosition);
				bs->beStill = level.time + 1000;

				if (!bs->campStanding)
				{
					bs->duckTime = level.time + 1000;
				}
			}
		}
		else if (gWPArray[goal_wp_index] && gWPArray[goal_wp_index]->inuse &&
			!(gLevelFlags & LEVELFLAG_NOPOINTPREDICTION))
		{
			VectorSubtract(gWPArray[goal_wp_index]->origin, bs->origin, a);
			vectoangles(a, ang);
			VectorCopy(ang, bs->goalAngles);
		}
		else
		{
			VectorSubtract(bs->wpCurrent->origin, bs->origin, a);
			vectoangles(a, ang);
			VectorCopy(ang, bs->goalAngles);
		}

		if (bs->destinationGrabTime < level.time)
		{
			get_ideal_destination(bs);
		}

		if (bs->wpCurrent && bs->wpDestination)
		{
			if (total_trail_distance(bs->wpCurrent->index, bs->wpDestination->index) == -1)
			{
				bs->wpDestination = NULL;
				bs->destinationGrabTime = level.time + 10000;
			}
		}

		if (RMG.integer)
		{
			if (bs->frame_Waypoint_Vis)
			{
				if (bs->wpCurrent && !bs->wpCurrent->flags)
				{
					wp_touch_dist *= 3;
				}
			}
		}

		if (bs->frame_Waypoint_Len < wp_touch_dist || RMG.integer && bs->frame_Waypoint_Len < wp_touch_dist * 2)
		{
			int desired_index = 0;
			WPTouchRoutine(bs);

			if (!bs->wpDirection)
			{
				desired_index = bs->wpCurrent->index + 1;
			}
			else
			{
				desired_index = bs->wpCurrent->index - 1;
			}

			if (gWPArray[desired_index] &&
				gWPArray[desired_index]->inuse &&
				desired_index < gWPNum &&
				desired_index >= 0 &&
				pass_way_check(bs, desired_index))
			{
				bs->wpCurrent = gWPArray[desired_index];
			}
			else
			{
				if (bs->wpDestination)
				{
					bs->wpDestination = NULL;
					bs->destinationGrabTime = level.time + 10000;
				}

				if (bs->wpDirection)
				{
					bs->wpDirection = 0;
				}
				else
				{
					bs->wpDirection = 1;
				}
			}
		}
	}
	else //We can't find a waypoint, going to need a fallback routine.
	{
		if (bs->cur_ps.weapon == WP_SABER)
		{
			doing_fallback = saber_bot_fallback_navigation(bs);
		}
		else
		{
			if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK)
			{
				// Jetpacker.. Jetpack ON
				bs->jumpTime = level.time + 1500;
				bs->jDelay = 0;
				bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
				bs->cur_ps.eFlags |= EF_JETPACK_FLAMING; //going up
				bs->jumpHoldTime = ((float)bs->forceJumpChargeTime + (float)level.time) * 0.5f + 50000.0f;
			}
			doing_fallback = gunner_bot_fallback_navigation(bs);
		}
	}

	if (bs->currentEnemy && bs->entityNum < MAX_CLIENTS)
	{
		if (g_entities[bs->entityNum].health <= 0 || bs->currentEnemy->health <= 0)
		{
			//dont do it if there dead...doh
		}
		else
		{
			vec3_t dir = { 0 };
			float xy = 0.0f;
			qboolean will_fall = qfalse;

			if (next_bot_fallcheck[bs->entityNum] < level.time)
			{
				vec3_t fwd = { 0 };
				// the way to his enemy (it was given a zero vector, i.e. always looked along +x): 2026-11-25
				VectorSubtract(bs->currentEnemy->r.currentOrigin, bs->origin, fwd);
				vectoangles(fwd, fwd);
				if (check_fall_by_vectors(bs->origin, fwd, &g_entities[bs->entityNum]) == qtrue)
				{
					will_fall = qtrue;
				}
				if (bot_will_fall[bs->entityNum])
				{
					next_bot_fallcheck[bs->entityNum] = level.time + 50;
					bot_will_fall[bs->entityNum] = will_fall;
				}
			}
			else
			{
				vec3_t p2 = { 0 };
				vec3_t p1 = { 0 };
				will_fall = bot_will_fall[bs->entityNum];
				if (bs->origin[2] > bs->currentEnemy->r.currentOrigin[2])
				{
					VectorCopy(bs->origin, p1);
					VectorCopy(bs->currentEnemy->r.currentOrigin, p2);
				}
				else if (bs->origin[2] < bs->currentEnemy->r.currentOrigin[2])
				{
					VectorCopy(bs->currentEnemy->r.currentOrigin, p1);
					VectorCopy(bs->origin, p2);
				}
				else
				{
					VectorCopy(bs->origin, p1);
					VectorCopy(bs->currentEnemy->r.currentOrigin, p2);
				}
				VectorSubtract(p2, p1, dir);
				dir[2] = 0;
			}
			//Get xy and z diffs
			xy = VectorNormalize(dir);

			// Jumping Stuff.
			if (bs->cur_ps.weapon == WP_SABER
				&& bs->BOTjumpState <= JS_WAITING // Not in a jump right now.
				&& xy < 300
				&& bs->currentEnemy->r.currentOrigin[2] > bs->origin[2] + 32
				&& bs->currentEnemy->health > 0
				&& bs->currentEnemy->client
				&& bs->currentEnemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				// Jump to enemy. NPC style! They are above us. Do a Jump.
				bs->BOTjumpState = JS_FACING;
				ai_mod_jump(bs);

				VectorCopy(bs->currentEnemy->r.currentOrigin, jumpPos[bs->cur_ps.clientNum]);
			}
			else if (bs->cur_ps.weapon == WP_SABER
				&& bs->BOTjumpState <= JS_WAITING // Not in a jump right now.
				&& xy > 1000
				&& bs->currentEnemy->r.currentOrigin[2] < bs->origin[2] - 32
				&& bs->currentEnemy->health > 0
				&& bs->currentEnemy->client
				&& bs->currentEnemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				// Jump to enemy. NPC style! They are below us.
				bs->BOTjumpState = JS_FACING;
				ai_mod_jump(bs);

				VectorCopy(bs->currentEnemy->r.currentOrigin, jumpPos[bs->cur_ps.clientNum]);
			}
			else if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK && !bot_is_jet_class(bs) // Boba flies instead (bot_boba_think)
				&& bs->BOTjumpState <= JS_WAITING // Not in a jump right now.
				&& xy < 300
				&& bs->currentEnemy->r.currentOrigin[2] > bs->origin[2] + 32
				&& bs->currentEnemy->health > 0
				&& bs->currentEnemy->client
				&& bs->currentEnemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				// Jump to enemy. NPC style! They are above us. Do a Jump.
				bs->BOTjumpState = JS_FACING;
				ai_mod_jump(bs);

				VectorCopy(bs->currentEnemy->r.currentOrigin, jumpPos[bs->cur_ps.clientNum]);
			}
			else if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK && !bot_is_jet_class(bs) // Boba flies instead (bot_boba_think)
				&& bs->BOTjumpState <= JS_WAITING // Not in a jump right now.
				&& xy > 1400
				&& bs->currentEnemy->r.currentOrigin[2] < bs->origin[2] - 32
				&& bs->currentEnemy->health > 0
				&& bs->currentEnemy->client
				&& bs->currentEnemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				// Jump to enemy. NPC style! They are below us.
				bs->BOTjumpState = JS_FACING;
				ai_mod_jump(bs);

				VectorCopy(bs->currentEnemy->r.currentOrigin, jumpPos[bs->cur_ps.clientNum]);
			}
			else if (bs->BOTjumpState >= JS_CROUCHING)
			{
				// Continue any jumps.
				ai_mod_jump(bs);
			}
		}
	}

	if (!VectorCompare(vec3_origin, moveDir))
	{
		trap->EA_Move(bs->client, moveDir, 5000);
	}

	if (RMG.integer)
	{
		//for RMG if the bot sticks around an area too long, jump around randomly some to spread to a new area (horrible hacky method)
		vec3_t v_sub_dif = { 0 };

		VectorSubtract(bs->origin, bs->lastSignificantAreaChange, v_sub_dif);
		if (VectorLength(v_sub_dif) > 1500)
		{
			VectorCopy(bs->origin, bs->lastSignificantAreaChange);
			bs->lastSignificantChangeTime = level.time + 20000;
		}

		if (bs->lastSignificantChangeTime < level.time)
		{
			bs->iHaveNoIdeaWhereIAmGoing = level.time + 17000;
		}
	}

	if (bs->iHaveNoIdeaWhereIAmGoing > level.time && !bs->currentEnemy)
	{
		VectorCopy(pre_frame_g_angles, bs->goalAngles);
		bs->wpCurrent = NULL;
		bs->wpSwitchTime = level.time + 150;
		if (bs->cur_ps.weapon == WP_SABER)
		{
			doing_fallback = saber_bot_fallback_navigation(bs);
		}
		else
		{
			if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK)
			{
				// Jetpacker.. Jetpack ON
				bs->jumpTime = level.time + 1500;
				bs->jDelay = 0;
				bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
				bs->cur_ps.eFlags |= EF_JETPACK_FLAMING; //going up
				bs->jumpHoldTime = ((float)bs->forceJumpChargeTime + (float)level.time) * 0.5f + 50000.0f;
			}
			doing_fallback = gunner_bot_fallback_navigation(bs);
		}
		bs->jumpTime = level.time + 150;
		bs->jumpHoldTime = level.time + 150;
		bs->jDelay = 0;
		bs->lastSignificantChangeTime = level.time + 25000;
	}

	if (bs->wpCurrent && RMG.integer)
	{
		qboolean do_j = qfalse;

		if (bs->wpCurrent->origin[2] - 192 > bs->origin[2])
		{
			do_j = qtrue;
		}
		else if (bs->wpTravelTime - level.time < 5000 && bs->wpCurrent->origin[2] - 64 > bs->origin[2])
		{
			do_j = qtrue;
		}
		else if (bs->wpTravelTime - level.time < 7000 && bs->wpCurrent->flags & WPFLAG_RED_FLAG)
		{
			if (level.time - bs->jumpTime > 200)
			{
				bs->jumpTime = level.time + 100;
				bs->jumpHoldTime = level.time + 100;
				bs->jDelay = 0;
			}
		}
		else if (bs->wpTravelTime - level.time < 7000 && bs->wpCurrent->flags & WPFLAG_BLUE_FLAG)
		{
			if (level.time - bs->jumpTime > 200)
			{
				bs->jumpTime = level.time + 100;
				bs->jumpHoldTime = level.time + 100;
				bs->jDelay = 0;
			}
		}
		else if (bs->wpCurrent->index > 0)
		{
			if (bs->wpTravelTime - level.time < 7000)
			{
				if (gWPArray[bs->wpCurrent->index - 1]->flags & WPFLAG_RED_FLAG ||
					gWPArray[bs->wpCurrent->index - 1]->flags & WPFLAG_BLUE_FLAG)
				{
					if (level.time - bs->jumpTime > 200)
					{
						bs->jumpTime = level.time + 100;
						bs->jumpHoldTime = level.time + 100;
						bs->jDelay = 0;
					}
				}
			}
		}

		if (do_j)
		{
			bs->jumpTime = level.time + 1500;
			bs->jumpHoldTime = level.time + 1500;
			bs->jDelay = 0;
		}
	}

	if (doing_fallback)
	{
		bs->doingFallback = qtrue;
	}
	else
	{
		bs->doingFallback = qfalse;
	}

	if (bs->timeToReact < level.time &&
		bs->currentEnemy &&
		bs->enemySeenTime > level.time - (ENEMY_FORGET_MS * 0.8f)) // FIXED
	{
		vec3_t headlevel = { 0 };

		if (bs->frame_Enemy_Vis)
		{
			combat_bot_ai(bs);
		}
		else if (bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT)
		{
			bs->doAltAttack = 1;
		}
		else if (bs->cur_ps.weaponstate == WEAPON_CHARGING)
		{
			bs->doAttack = 1;
		}

		if (bs->destinationGrabTime > level.time + 100)
		{
			bs->destinationGrabTime = level.time + 100;
		}

		// safe headlevel assignment
		if (bs->currentEnemy->client)
		{
			VectorCopy(bs->currentEnemy->client->ps.origin, headlevel);
			headlevel[2] += bs->currentEnemy->client->ps.viewheight;
		}
		else
		{
			VectorCopy(bs->currentEnemy->r.currentOrigin, headlevel);
		}
		bot_noghri_stick_aim(bs, headlevel);

		if (!bs->frame_Enemy_Vis)
		{
			if (org_visible(bs->eye, bs->lastEnemySpotted, -1))
			{
				VectorCopy(bs->lastEnemySpotted, headlevel);
				VectorSubtract(headlevel, bs->eye, a);
				vectoangles(a, ang);
				VectorCopy(ang, bs->goalAngles);

				// flechette logic
				if (bs->cur_ps.weapon == WP_FLECHETTE &&
					bs->cur_ps.weaponstate == WEAPON_READY &&
					bs->currentEnemy && bs->currentEnemy->client)
				{
					float m_len = VectorLength(a);
					if (m_len > 128 && m_len < 1024)
					{
						VectorSubtract(bs->currentEnemy->client->ps.origin,
							bs->lastEnemySpotted, a);

						if (VectorLength(a) < 300)
						{
							bs->doAltAttack = 1;
						}
					}
				}
			}
		}
		else
		{
			float b_lead_amount = bot_weapon_can_lead(bs);

			bot_learn_shots(bs);
			if ((bs->skills.accuracy / bs->settings.skill) <= 8 &&
				(b_lead_amount || bot_known_shot(bs))) // (bot_aimBallistic: any shot he has seen fly)
			{
				bot_aim_leading(bs, headlevel, b_lead_amount);
			}
			else
			{
				VectorSubtract(headlevel, bs->eye, a);
				vectoangles(a, ang);
				VectorCopy(ang, bs->goalAngles);
			}

			bot_aim_offset_goal_angles(bs);
			if (!bot_aim_on_target(bs))
			{
				// bot_aimHold: his gun doesn't point at his aim yet - no shot this frame (combat_bot_ai set it)
				bs->doAttack = 0;
				bs->doAltAttack = 0;
			}
		}
	}

	if (bs->cur_ps.saberInFlight)
	{
		bs->saberThrowTime = level.time + Q_irand(4000, 10000);
	}

	if (bs->currentEnemy && bs->currentEnemy->client)
	{
		if (bot_get_weapon_range(bs) == BWEAPONRANGE_SABER && bs->saberSpecialist)
		{
			int saber_range = SABER_ATTACK_RANGE;

			VectorSubtract(bs->currentEnemy->client->ps.origin, bs->eye, a_fo);
			vectoangles(a_fo, a_fo);

			if (bs->saberPowerTime < level.time)
			{
				//Don't just use strong attacks constantly, switch around a bit
				if (Q_irand(1, 10) <= 5)
				{
					bs->saberPower = qtrue;
				}
				else
				{
					bs->saberPower = qfalse;
				}

				bs->saberPowerTime = level.time + Q_irand(3000, 15000);
			}

			if (level.gametype == GT_SINGLE_PLAYER)
			{
				saber_range *= 3;
			}

			if (bs->frame_Enemy_Len <= saber_range)
			{
				if (!dualSabers && !staffSaber)
				{
					// Cooldown: switch styles at most once every 1.5 seconds
					if (level.time >= bs->nextStyleSwitchTime)
					{
						playerState_t* ps = &g_entities[bs->client].client->ps;
						playerState_t* enemyps = &bs->currentEnemy->client->ps;
						// bot_sjeai 16: counter-stance (2026-11-25): the stance that does best against his, kept
						const int counter = (bot_sjeai.integer & BOT_SJEAI_STANCE)
							? SHR_CounterSaberStyle(enemyps->fd.saberAnimLevel) : 0;

						if (counter && G_ValidSaberStyle(&g_entities[bs->client], counter))
						{
							if (ps->fd.saberAnimLevel != counter && !PM_SaberInAttack(ps->saberMove)
								&& !PM_SaberInKata(ps->saberMove))
							{
								Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
								bs->nextStyleSwitchTime = level.time + Q_irand(500, 900);
							}
						}
						// STRONG STYLE LOGIC
						else if ((bs->currentEnemy->health > 75 ||
							enemyps->fd.blockPoints > BLOCKPOINTS_FULL) &&
							ps->fd.saberAnimLevel != SS_STRONG &&
							(ps->fd.saberAnimLevel != SS_DESANN && ps->fd.saberAnimLevel != SS_BLASTER) &&
							bs->saberPower)
						{
							Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
							bs->nextStyleSwitchTime = level.time + Q_irand(1200, 1800);
						}

						// MEDIUM STYLE LOGIC
						else if ((bs->currentEnemy->health > 40 ||
							enemyps->fd.blockPoints > BLOCKPOINTS_HALF) &&
							ps->fd.saberAnimLevel != SS_MEDIUM)
						{
							Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
							bs->nextStyleSwitchTime = level.time + Q_irand(1200, 1800);
						}

						// RANDOM VARIETY SWITCH (much more reasonable chance)
						else if (bs->cur_ps.weapon == WP_SABER &&
							Q_irand(0, 1000) < 5) // 0.5% per frame ≈ every 3–6 seconds
						{
							Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
							bs->nextStyleSwitchTime = level.time + Q_irand(1500, 2500);
						}

						// FAST STYLE LOGIC
						else if (ps->fd.saberAnimLevel != SS_FAST &&
							ps->fd.saberAnimLevel != SS_TAVION)
						{
							Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
							bs->nextStyleSwitchTime = level.time + Q_irand(1200, 1800);
						}
					}
				}

				saber_combat_handling(bs);
#ifdef _DEBUG
				//Com_Printf("Basic_saber_combat_handling");
#endif

				if (bs->frame_Enemy_Len < 80)
				{
					meleestrafe = 1;
				}
			}
			else if (bs->saberThrowTime < level.time && !bs->cur_ps.saberInFlight &&
				bs->cur_ps.fd.forcePowersKnown & 1 << FP_SABERTHROW &&
				in_field_of_vision(bs->viewangles, 30, a_fo) &&
				(bs->frame_Enemy_Len > 512 && bs->frame_Enemy_Len < BOT_SABER_THROW_RANGE))
			{
				bs->doAltAttack = 1;
				bs->doAttack = 0;
			}
			else if (bs->cur_ps.saberInFlight && bs->frame_Enemy_Len > 300 && bs->frame_Enemy_Len <
				BOT_SABER_THROW_RANGE)
			{
				bs->doAltAttack = 1;
				bs->doAttack = 0;
			}
		}
		else if (bot_get_weapon_range(bs) == BWEAPONRANGE_MELEE)
		{
			if (bs->frame_Enemy_Len <= MELEE_ATTACK_RANGE)
			{
				melee_combat_handling(bs);
				meleestrafe = 1;
			}
		}
	}

	if (doing_fallback && bs->currentEnemy) //just stand and fire if we have no idea where we are
	{
		VectorCopy(bs->origin, bs->goalPosition);
	}

	if (bs->forceJumping > level.time)
	{
		vec3_t noz_y = { 0 };
		vec3_t noz_x = { 0 };
		VectorCopy(bs->origin, noz_x);
		VectorCopy(bs->goalPosition, noz_y);

		noz_x[2] = noz_y[2];

		VectorSubtract(noz_x, noz_y, noz_x);

		if (VectorLength(noz_x) < 32)
		{
			fj_halt = 1;
		}
	}

	Bot_CheckFallLanding(bs);

	if (bs->doChat && bs->chatTime > level.time && (!bs->currentEnemy || !bs->frame_Enemy_Vis))
	{
		return;
	}
	if (bs->doChat && bs->currentEnemy && bs->frame_Enemy_Vis)
	{
		bs->doChat = 0; //do we want to keep the bot waiting to chat until after the enemy is gone?
		bs->chatTeam = 0;
	}
	else if (bs->doChat && bs->chatTime <= level.time)
	{
		if (bs->chatTeam)
		{
			trap->EA_SayTeam(bs->client, bs->currentChat);
			bs->chatTeam = 0;
		}
		else
		{
			trap->EA_Say(bs->client, bs->currentChat);
		}
		if (bs->doChat == 2)
		{
			bot_reply_greetings(bs);
		}
		bs->doChat = 0;
	}

	ctf_flag_movement(bs);

	if (bs->shootGoal &&
		bs->shootGoal->health > 0 && bs->shootGoal->takedamage)
	{
		vec3_t dif = { 0 };
		dif[0] = (bs->shootGoal->r.absmax[0] + bs->shootGoal->r.absmin[0]) / 2;
		dif[1] = (bs->shootGoal->r.absmax[1] + bs->shootGoal->r.absmin[1]) / 2;
		dif[2] = (bs->shootGoal->r.absmax[2] + bs->shootGoal->r.absmin[2]) / 2;

		if (!bs->currentEnemy || bs->frame_Enemy_Len > 256)
		{
			//if someone is close then don't stop shooting them for this
			VectorSubtract(dif, bs->eye, a);
			vectoangles(a, a);
			VectorCopy(a, bs->goalAngles);

			if (in_field_of_vision(bs->viewangles, 30, a) &&
				entity_visible_box(bs->origin, NULL, NULL, dif, bs->client, bs->shootGoal->s.number))
			{
				bs->doAttack = 1;
			}
		}
	}

	if (bs->cur_ps.hasDetPackPlanted)
	{
		//check if our enemy gets near it and detonate if he does
		bot_check_det_packs(bs);
	}
	else if (bs->currentEnemy && bs->lastVisibleEnemyIndex == bs->currentEnemy->s.number && !bs->frame_Enemy_Vis && bs->
		plantTime < level.time &&
		!bs->doAttack && !bs->doAltAttack)
	{
		VectorSubtract(bs->origin, bs->hereWhenSpotted, a);

		if (bs->plantDecided > level.time || bs->frame_Enemy_Len < BOT_PLANT_DISTANCE * 2 && VectorLength(a) <
			BOT_PLANT_DISTANCE)
		{
			int det_select = 0;
			int mine_select = 0;
			mine_select = bot_select_choice_weapon(bs, WP_TRIP_MINE, 0);
			det_select = bot_select_choice_weapon(bs, WP_DET_PACK, 0);
			if (bs->cur_ps.hasDetPackPlanted)
			{
				det_select = 0;
			}

			if (bs->plantDecided > level.time && bs->forceWeaponSelect &&
				bs->cur_ps.weapon == bs->forceWeaponSelect)
			{
				bs->doAttack = 1;
				bs->plantDecided = 0;
				bs->plantTime = level.time + BOT_PLANT_INTERVAL;
				bs->plantContinue = level.time + 500;
				bs->beStill = level.time + 500;
			}
			else if (mine_select || det_select)
			{
				if (bot_surface_near(bs))
				{
					if (!mine_select)
					{
						//if no mines use detpacks, otherwise use mines
						mine_select = WP_DET_PACK;
					}
					else
					{
						mine_select = WP_TRIP_MINE;
					}

					det_select = bot_select_choice_weapon(bs, mine_select, 1);

					if (det_select && det_select != 2)
					{
						//We have it and it is now our weapon
						bs->plantDecided = level.time + 1000;
						bs->forceWeaponSelect = mine_select;
						return;
					}
					if (det_select == 2)
					{
						bs->forceWeaponSelect = mine_select;
						return;
					}
				}
			}
		}
	}
	else if (bs->plantContinue < level.time)
	{
		bs->forceWeaponSelect = 0;
	}

	if (level.gametype == GT_JEDIMASTER && !bs->cur_ps.isJediMaster && bs->jmState == -1 && gJMSaberEnt && gJMSaberEnt->
		inuse)
	{
		vec3_t saber_len = { 0 };
		float f_saber_len = 0;

		VectorSubtract(bs->origin, gJMSaberEnt->r.currentOrigin, saber_len);
		f_saber_len = VectorLength(saber_len);

		if (f_saber_len < 256)
		{
			if (org_visible(bs->origin, gJMSaberEnt->r.currentOrigin, bs->client))
			{
				VectorCopy(gJMSaberEnt->r.currentOrigin, bs->goalPosition);
			}
		}
	}

	// go for a holocron it can see, in any game mode (DH 2026-10-24)
	bot_holocron_goal(bs);
	bot_combat_cover(bs); // bot_sjeai 512: styles - cover when hurt, finishing off

	if (bs->beStill < level.time && !waiting_for_now(bs, bs->goalPosition) && !fj_halt)
	{
		VectorSubtract(bs->goalPosition, bs->origin, bs->goalMovedir);
		VectorNormalize(bs->goalMovedir);

		if (bs->jumpTime > level.time && bs->jDelay < level.time &&
			level.clients[bs->client].pers.cmd.upmove > 0)
		{
			bs->beStill = level.time + 200;
		}
		else
		{
			trap->EA_Move(bs->client, bs->goalMovedir, 5000);
		}

		if (meleestrafe && bs->meleeStrafeDisable < level.time)
		{
			strafe_tracing(bs);

			//StrafeTracing() can boost this level
			if (bs->meleeStrafeDisable < level.time)
			{
				if (bs->meleeStrafeDir)
				{
					trap->EA_MoveRight(bs->client);
				}
				else
				{
					trap->EA_MoveLeft(bs->client);
				}
			}
		}

		if (bot_trace_jump(bs, bs->goalPosition))
		{
			bot_obstacle_jump_time[bs->client] = level.time + 400; // something in the way: this jump is allowed (bot_calm_movement)
			bs->jumpTime = level.time + 100;
		}
		else if (bot_trace_duck(bs, bs->goalPosition))
		{
			bs->duckTime = level.time + 100;
		}
#ifdef BOT_STRAFE_AVOIDANCE
		else
		{
			int strafe_around = bot_trace_strafe(bs, bs->goalPosition);

			if (strafe_around == STRAFEAROUND_RIGHT)
			{
				trap->EA_MoveRight(bs->client);
			}
			else if (strafe_around == STRAFEAROUND_LEFT)
			{
				trap->EA_MoveLeft(bs->client);
			}
		}
#endif
	}

#ifndef FORCEJUMP_INSTANTMETHOD
	if (bs->forceJumpChargeTime > level.time)
	{
		bs->jumpTime = 0;
	}
#endif

	if (bs->jumpPrep > level.time)
	{
		bs->forceJumpChargeTime = 0;
	}

	if (bs->forceJumpChargeTime > level.time)
	{
		bs->jumpHoldTime = ((float)(bs->forceJumpChargeTime - level.time) * 0.5f) + level.time;
		bs->forceJumpChargeTime = 0;
	}

	if (bs->jumpHoldTime > level.time)
	{
		bs->jumpTime = bs->jumpHoldTime;
	}

	if (bs->jumpTime > level.time && bs->jDelay < level.time)
	{
		if (bs->jumpHoldTime > level.time)
		{
			trap->EA_Jump(bs->client);
			if (bs->wpCurrent)
			{
				if (bs->wpCurrent->origin[2] - bs->origin[2] < 64)
				{
					trap->EA_MoveForward(bs->client);
				}
			}
			else
			{
				trap->EA_MoveForward(bs->client);
			}
			if (g_entities[bs->client].client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				g_entities[bs->client].client->ps.pm_flags |= PMF_JUMP_HELD;
			}
		}
		else if (!(bs->cur_ps.pm_flags & PMF_JUMP_HELD))
		{
			trap->EA_Jump(bs->client);
		}
	}

	if (bs->duckTime > level.time)
	{
		trap->EA_Crouch(bs->client);
	}

	if (bs->dangerousObject && bs->dangerousObject->inuse && bs->dangerousObject->health > 0 &&
		bs->dangerousObject->takedamage && (!bs->frame_Enemy_Vis || !bs->currentEnemy) &&
		(bot_get_weapon_range(bs) == BWEAPONRANGE_MID || bot_get_weapon_range(bs) == BWEAPONRANGE_LONG) &&
		bs->cur_ps.weapon != WP_DET_PACK && bs->cur_ps.weapon != WP_TRIP_MINE &&
		!bs->shootGoal)
	{
		float dan_len = 0.0f;

		VectorSubtract(bs->dangerousObject->r.currentOrigin, bs->eye, a);

		dan_len = VectorLength(a);

		if (dan_len > 256)
		{
			vectoangles(a, a);
			VectorCopy(a, bs->goalAngles);

			if (Q_irand(1, 10) < 5)
			{
				bs->goalAngles[YAW] += Q_irand(0, 3);
				bs->goalAngles[PITCH] += Q_irand(0, 3);
			}
			else
			{
				bs->goalAngles[YAW] -= Q_irand(0, 3);
				bs->goalAngles[PITCH] -= Q_irand(0, 3);
			}

			if (in_field_of_vision(bs->viewangles, 30, a) &&
				entity_visible_box(bs->origin, NULL, NULL, bs->dangerousObject->r.currentOrigin, bs->client,
					bs->dangerousObject->s.number))
			{
				bs->doAttack = 1;
			}
		}
	}

	if (prim_firing(bs) ||
		alt_firing(bs))
	{
		friend_in_lof = check_for_friend_in_lof(bs);

		if (friend_in_lof)
		{
			if (prim_firing(bs))
			{
				keep_prim_from_firing(bs);
			}
			if (alt_firing(bs))
			{
				keep_alt_from_firing(bs);
			}
			if (use_the_force && forceHostile)
			{
				use_the_force = 0;
			}

			if (!use_the_force && friend_in_lof->client)
			{
				//we have a friend here and are not currently using force powers, see if we can help them out
				if (friend_in_lof->health <= 50 && level.clients[bs->client].ps.fd.forcePower > forcePowerNeeded[level.
					clients[bs->client].ps.fd.forcePowerLevel[FP_TEAM_HEAL]][FP_TEAM_HEAL])
				{
					level.clients[bs->client].ps.fd.forcePowerSelected = FP_TEAM_HEAL;
					use_the_force = 1;
					forceHostile = 0;
				}
				else if (friend_in_lof->client->ps.fd.forcePower <= 50 && level.clients[bs->client].ps.fd.forcePower >
					forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_TEAM_FORCE]][FP_TEAM_FORCE])
				{
					level.clients[bs->client].ps.fd.forcePowerSelected = FP_TEAM_FORCE;
					use_the_force = 1;
					forceHostile = 0;
				}
			}
		}
	}
	else if (level.gametype >= GT_TEAM)
	{
		//still check for anyone to help..
		friend_in_lof = check_for_friend_in_lof(bs);

		if (!use_the_force && friend_in_lof)
		{
			if (friend_in_lof->health <= 50 && level.clients[bs->client].ps.fd.forcePower > forcePowerNeeded[level.
				clients
				[bs->client].ps.fd.forcePowerLevel[FP_TEAM_HEAL]][FP_TEAM_HEAL])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_TEAM_HEAL;
				use_the_force = 1;
				forceHostile = 0;
			}
			else if (friend_in_lof->client->ps.fd.forcePower <= 50 && level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_TEAM_FORCE]][FP_TEAM_FORCE])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_TEAM_FORCE;
				use_the_force = 1;
				forceHostile = 0;
			}
		}
	}

	if (bs->doAttack && bs->cur_ps.weapon == WP_DET_PACK &&
		bs->cur_ps.hasDetPackPlanted)
	{
		//maybe a bit hackish, but bots only want to plant one of these at any given time to avoid complications
		bs->doAttack = 0;
	}

	if (bs->doAttack && bs->cur_ps.weapon == WP_SABER &&
		bs->saberDefending && bs->currentEnemy && bs->currentEnemy->client &&
		bot_weapon_blockable(bs->currentEnemy->client->ps.weapon))
	{
		bs->doAttack = 0;
	}

	if (bs->cur_ps.saberLockTime > level.time && bs->saberLockDebounce < level.time)
	{
		if (rand() % 10 < 5)
		{
			bs->doAttack = 1;
		}
		else
		{
			bs->doAttack = 0;
		}
		bs->saberLockDebounce = level.time + 50;
	}

	if (bs->botChallengingTime > level.time)
	{
		bs->doAttack = 0;
		bs->doAltAttack = 0;
		bs->doBotKick = 0;
	}

	if (bs->cur_ps.weapon == WP_SABER &&
		bs->cur_ps.saberInFlight &&
		!bs->cur_ps.saberEntityNum)
	{
		//saber knocked away, keep trying to get it back
		bs->doAttack = 1;
		bs->doAltAttack = 0;
	}

	// ------------------------------------------------------------
	// Block firing for Force-only bots OR frozen bots
	// ------------------------------------------------------------
	qboolean blockWeaponFire = qfalse;

	if (bs->cur_ps.userInt3 & (1 << FLAG_FROZEN))
	{
		blockWeaponFire = qtrue;
	}

	if (blockWeaponFire)
	{
		bs->doAttack = qfalse;
		bs->doAltAttack = qfalse;
		return;
	}

	if (use_the_force)
	{
		trap->EA_ForcePower(bs->client);
	}
	if (bs->doAttack)
	{
		trap->EA_Attack(bs->client);
	}
	else if (bs->doAltAttack)
	{
		trap->EA_Alt_Attack(bs->client);
	}

	if (use_the_force)
	{
		trap->EA_ForcePower(bs->client);
	}
	if (bs->doAttack)
	{
		trap->EA_Attack(bs->client);
	}
	else if (bs->doAltAttack)
	{
		trap->EA_Alt_Attack(bs->client);
	}

	if (use_the_force && forceHostile && bs->botChallengingTime > level.time)
	{
		use_the_force = qfalse;
	}

	// Only Force Jump if the waypoint requires it
	if (use_the_force && fj_halt > 0)
	{
		// Bot must have the required Force Jump level
		if (bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION] >= fj_halt)
		{
#ifndef FORCEJUMP_INSTANTMETHOD
			if (bs->forceJumpChargeTime > level.time)
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_LEVITATION;
				trap->EA_ForcePower(bs->client);
			}
			else
			{
#endif
				if (bot_forcepowers.integer && !g_forcePowerDisable.integer)
				{
					trap->EA_ForcePower(bs->client);
				}
#ifndef FORCEJUMP_INSTANTMETHOD
			}
#endif
		}
	}

	move_toward_ideal_angles(bs);
}

void Enhanced_bot_ai(bot_state_t* bs)
{
	const int saberNum = 0;
	int doing_fallback = 0;
	int fj_halt = 0;
	vec3_t a = { 0 };
	vec3_t ang = { 0 };
	vec3_t a_fo = { 0 };
	float reaction = 0.0f;
	int meleestrafe = 0;
	int use_the_force = 0;
	int forceHostile = 0;
	gentity_t* friend_in_lof = 0;
	vec3_t pre_frame_g_angles = { 0 };
	vec3_t moveDir = { 0 };
	const saberInfo_t* saber1 = BG_MySaber(bs->client, 0);
	const saberInfo_t* saber2 = BG_MySaber(bs->client, 1);
	qboolean highLevelThink = (qboolean)(bs->highThinkTime < level.time);
	gentity_t* botEnt = &g_entities[bs->client];

	qboolean dualSabers = qfalse;
	qboolean staffSaber = qfalse;

	if (saber2 && saber2->model[0])
	{
		dualSabers = qtrue;
	}

	if (saber1->numBlades > 1)
	{
		staffSaber = qtrue;
	}

	//Reset the action states
	bs->doAttack = qfalse;
	bs->doAltAttack = qfalse;
	bs->doSaberThrow = qfalse;
	bs->doBotKick = qfalse;
	bs->doWalk = qfalse;
	bs->virtualWeapon = bs->cur_ps.weapon;

	if (gDeactivated || g_entities[bs->client].client->tempSpectate > level.time)
	{
		bs->wpCurrent = NULL;
		bs->currentEnemy = NULL;
		bs->wpDestination = NULL;
		bs->wpDirection = 0;
		clear_route(bs->botRoute);
		VectorClear(bs->lastDestPosition);
		bs->wpSpecial = qfalse;

		//reset tactical stuff
		bs->tacticEntity = NULL;
		bs->objectiveType = 0;
		bs->MiscBotFlags = 0;
		return;
	}

	if (g_entities[bs->client].inuse &&
		g_entities[bs->client].client &&
		g_entities[bs->client].client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		bs->wpCurrent = NULL;
		bs->currentEnemy = NULL;
		bs->wpDestination = NULL;
		bs->wpDirection = 0;
		return;
	}

	// a free swoop near and somebody to go after: get on it and ride him down
	if (bot_vehicle_ai(bs))
	{
		return;
	}

#ifndef FINAL_BUILD
	if (bot_getinthecarrr.integer)
	{ //stupid vehicle debug, I tire of having to connect another client to test passengers.
		if (botEnt->inuse && botEnt->client && botEnt->client->ps.m_iVehicleNum)
		{ //in a vehicle, so...
			bs->noUseTime = level.time + 5000;

			if (bot_getinthecarrr.integer != 2)
			{
				trap->EA_MoveForward(bs->client);

				if (bot_getinthecarrr.integer == 3)
				{ //use alt fire
					trap->EA_Alt_Attack(bs->client);
				}
			}
		}
		else
		{ //find one, get in
			int i = 0;
			gentity_t* vehicle = NULL;
			//find the nearest, manned vehicle
			while (i < MAX_GENTITIES)
			{
				vehicle = &g_entities[i];

				if (vehicle->inuse && vehicle->client && vehicle->s.eType == ET_NPC &&
					vehicle->s.NPC_class == CLASS_VEHICLE && vehicle->m_pVehicle &&
					(vehicle->client->ps.m_iVehicleNum || bot_getinthecarrr.integer == 2))
				{ //ok, this is a vehicle, and it has a pilot/passengers
					break;
				}
				i++;
			}
			if (i != MAX_GENTITIES && vehicle)
			{ //broke before end so we must've found something
				vec3_t v;

				VectorSubtract(vehicle->client->ps.origin, bs->origin, v);
				VectorNormalize(v);
				vectoangles(v, bs->goalAngles);
				move_toward_ideal_angles(bs);
				trap->EA_Move(bs->client, v, 5000.0f);

				if (bs->noUseTime < (level.time - 400))
				{
					bs->noUseTime = level.time + 500;
				}
			}
		}

		return;
	}
#endif

	if (bot_forgimmick.integer)
	{
		bs->wpCurrent = NULL;
		bs->currentEnemy = NULL;
		bs->wpDestination = NULL;
		bs->wpDirection = 0;

		if (bot_forgimmick.integer == 2)
		{
			//for debugging saber stuff, this is handy
			trap->EA_Attack(bs->client);
		}

		if (bot_forgimmick.integer == 3)
		{
			//for testing cpu usage moving around rmg terrain without AI
			vec3_t mdir = { 0 };

			VectorSubtract(bs->origin, vec3_origin, mdir);
			VectorNormalize(mdir);
			trap->EA_Attack(bs->client);
			trap->EA_Move(bs->client, mdir, 5000);
		}

		if (bot_forgimmick.integer == 4)
		{
			//constantly move toward client 0
			if (g_entities[0].client && g_entities[0].inuse)
			{
				vec3_t mdir = { 0 };

				VectorSubtract(g_entities[0].client->ps.origin, bs->origin, mdir);
				VectorNormalize(mdir);
				trap->EA_Move(bs->client, mdir, 5000);
			}
		}

		if (bs->forceMove_Forward)
		{
			if (bs->forceMove_Forward > 0)
			{
				trap->EA_MoveForward(bs->client);
			}
			else
			{
				trap->EA_MoveBack(bs->client);
			}
		}
		if (bs->forceMove_Right)
		{
			if (bs->forceMove_Right > 0)
			{
				trap->EA_MoveRight(bs->client);
			}
			else
			{
				trap->EA_MoveLeft(bs->client);
			}
		}
		if (bs->forceMove_Up)
		{
			trap->EA_Jump(bs->client);
		}
		return;
	}

	if (level.gametype == GT_SIEGE && level.time - level.startTime < 10000)
	{
		//make sure that the bots aren't all on the same team after map changes.
		select_best_siege_class(bs->client, qfalse);
	}

	if (bs->cur_ps.pm_type == PM_INTERMISSION
		|| g_entities[bs->client].client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		//in intermission
		//Mash the button to prevent the game from sticking on one level.
		if (level.gametype == GT_SIEGE)
		{
			//hack to get the bots to spawn into seige games after the game has started
			if (g_entities[bs->client].client->sess.siegeDesiredTeam != SIEGETEAM_TEAM1
				&& g_entities[bs->client].client->sess.siegeDesiredTeam != SIEGETEAM_TEAM2)
			{
				//we're not on a team, go onto the best team available.
				g_entities[bs->client].client->sess.siegeDesiredTeam = PickTeam(bs->client);
			}

			select_best_siege_class(bs->client, qtrue);
		}

		if (!(g_entities[bs->client].client->pers.cmd.buttons & BUTTON_ATTACK))
		{
			//only tap the button if it's not currently being pressed
			trap->EA_Attack(bs->client);
		}
		return;
	}

	if (!bs->lastDeadTime)
	{
		//just spawned in?
		bs->lastDeadTime = level.time;
		bs->MiscBotFlags = 0;
		bs->orderEntity = NULL;
		bs->ordererNum = bs->client;
		VectorClear(bs->DestPosition);
		bs->DestIgnore = -1;
	}

	if (g_entities[bs->client].health < 1 || g_entities[bs->client].client->ps.pm_type == PM_DEAD)
	{
		bs->lastDeadTime = level.time;

		if (!bs->deathActivitiesDone && bs->lastHurt && bs->lastHurt->client && bs->lastHurt->s.number != bs->client)
		{
			bot_death_notify(bs);
			if (pass_loved_one_check(bs, bs->lastHurt))
			{
				//CHAT: Died
				bs->chatObject = bs->lastHurt;
				bs->chatAltObject = NULL;
				BotDoChat(bs, "Died", 0);
			}
			else if (!pass_loved_one_check(bs, bs->lastHurt) &&
				botstates[bs->lastHurt->s.number] &&
				pass_loved_one_check(botstates[bs->lastHurt->s.number], &g_entities[bs->client]))
			{
				//killed by a bot that I love, but that does not love me
				bs->chatObject = bs->lastHurt;
				bs->chatAltObject = NULL;
				BotDoChat(bs, "KilledOnPurposeByLove", 0);
			}

			bs->deathActivitiesDone = 1;
		}

		bs->wpCurrent = NULL;
		bs->currentEnemy = NULL;
		bs->wpDestination = NULL;
		bs->wpCamping = NULL;
		bs->wpCampingTo = NULL;
		bs->wpStoreDest = NULL;
		bs->wpDestIgnoreTime = 0;
		bs->wpDestSwitchTime = 0;
		bs->wpSeenTime = 0;
		bs->wpDirection = 0;
		VectorClear(bs->lastDestPosition);
		clear_route(bs->botRoute);
		bs->tacticEntity = NULL;
		bs->objectiveType = 0;
		bs->MiscBotFlags = 0;
		bs->cur_ps.saberFatigueChainCount = MISHAPLEVEL_NONE;
		bs->cur_ps.fd.blockPoints = BLOCK_POINTS_MAX; //reset block points on death so bots don't get stuck in a bad block state after dying

		if (dualSabers && bs->cur_ps.fd.saberAnimLevel != SS_DUAL)
		{//dual sabers
			Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
		}

		if (staffSaber && bs->cur_ps.fd.saberAnimLevel != SS_STAFF)
		{//dual sabers
			Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
		}

		if (!dualSabers && !staffSaber
			&& (bs->cur_ps.fd.saberAnimLevel != SS_MEDIUM))
		{//using a single saber
			Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
		}

		return;
	}

	bot_check_speak(&g_entities[bs->client], qfalse);

	if (PM_InLedgeMove(bs->cur_ps.legsAnim))
	{
		//we're in a ledge move, just pull up for now
		trap->EA_MoveForward(bs->client);
		return;
	}

	// Execute delayed saber-style switch if scheduled
	if (bs->nextStyleSwitchTime > 0 && bs->saberSpecialist &&
		level.time >= bs->nextStyleSwitchTime)
	{
		Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
		bs->nextStyleSwitchTime = 0;
	}

	if (bs->cur_ps.saberLockTime > level.time)
	{
		//bot is in a saber lock
		//AI cheats by knowing their enemy's fp level, if they're low on fP, try to super break finish them.
		if (g_entities[bs->cur_ps.saberLockEnemy].client->ps.fd.forcePower < 50)
		{
			trap->EA_Attack(bs->client);
		}
		if (g_entities[bs->cur_ps.saberLockEnemy].client->ps.fd.blockPoints < BLOCKPOINTS_HALF)
		{
			trap->EA_Attack(bs->client);
		}
		return;
	}

	VectorCopy(bs->goalAngles, pre_frame_g_angles);

	bs->doAttack = 0;
	bs->doAltAttack = 0;
	advanced_scanfor_enemies(bs);

	//determine which tactic we want to use.

	if (bs->isSquadLeader)
	{
		commander_bot_ai(bs);
	}
	else
	{
		bot_do_teamplay_ai(bs);
	}

	if (!bs->currentEnemy)
	{
		bs->frame_Enemy_Vis = 0;
	}

	if (bs->revengeEnemy && bs->revengeEnemy->client &&
		bs->revengeEnemy->client->pers.connected != CON_CONNECTED && bs->revengeEnemy->client->pers.connected !=
		CON_CONNECTING)
	{
		bs->revengeEnemy = NULL;
		bs->revengeHateLevel = 0;
	}

	if (bs->currentEnemy && bs->currentEnemy->client &&
		bs->currentEnemy->client->pers.connected != CON_CONNECTED && bs->currentEnemy->client->pers.connected !=
		CON_CONNECTING)
	{
		bs->currentEnemy = NULL;
	}

	fj_halt = 0;

#ifndef FORCEJUMP_INSTANTMETHOD
	if (bs->forceJumpChargeTime > level.time)
	{
		use_the_force = 1;
		forceHostile = 0;
	}

	if (bs->currentEnemy && bs->currentEnemy->client && bs->frame_Enemy_Vis && bs->forceJumpChargeTime < level.time)
#else
	if (bs->currentEnemy && bs->currentEnemy->client && bs->frame_Enemy_Vis)
#endif
	{
		// Compute angle to enemy once
		vec3_t toEnemyAngles = { 0 };
		vec3_t toEnemyVec = { 0 };
		qboolean forceOnlyDark = (g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER);
		qboolean forceOnlyLight = (g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER);
		qboolean GunnerRage = (g_entities[bs->client].client->pers.botclass == BCLASS_WOOKIEMELEE ||
			g_entities[bs->client].client->pers.botclass == BCLASS_WOOKIE ||
			g_entities[bs->client].client->pers.botclass == BCLASS_CHEWIE);
		VectorSubtract(bs->currentEnemy->client->ps.origin, bs->eye, toEnemyVec);
		vectoangles(toEnemyVec, toEnemyAngles);

		// bot_sjeai 32: force fighting (grip break / grip finisher / lightning on one who is down) comes first
		int sje_force_chosen = 0;
		bot_force_tactics(bs, &sje_force_chosen, &forceHostile);

		if (sje_force_chosen)
		{
			use_the_force = 1;
		}
		// -----------------------------
		// PRIORITY 1: PUSH (escape grip / emergency)
		// -----------------------------
		else if (bs->cur_ps.fd.forcePowersKnown & (1 << FP_PUSH) &&
			(bs->doForcePush > level.time || bs->cur_ps.fd.forceGripBeingGripped > level.time) &&
			level.clients[bs->client].ps.fd.forcePower > forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_PUSH]][FP_PUSH])
		{
			level.clients[bs->client].ps.fd.forcePowerSelected = FP_PUSH;
			use_the_force = 1;
			forceHostile = 1;
		}
		else if ((forceOnlyDark || forceOnlyLight) && bs->cur_ps.fd.forcePowersKnown & (1 << FP_PUSH) &&
			bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER_CLOSE &&
			level.clients[bs->client].ps.fd.forcePower > 50 &&
			in_field_of_vision(bs->viewangles, 30, toEnemyAngles))
		{
			level.clients[bs->client].ps.fd.forcePowerSelected = FP_PUSH;
			use_the_force = 1;
			forceHostile = 1;
		}

		// -----------------------------
		// DARK SIDE LOGIC
		// -----------------------------
		else if (bs->cur_ps.fd.forceSide == FORCE_DARKSIDE)
		{
			// Maintain active grip
			if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_GRIP)) &&
				(bs->cur_ps.fd.forcePowersActive & (1 << FP_GRIP)) &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_GRIP;
				use_the_force = 1;
				forceHostile = 1;
			}
			// Lightning
			else if (forceOnlyDark && Q_irand(0, 3) && (bs->cur_ps.fd.forcePowersKnown & (1 << FP_LIGHTNING)) &&
				level.time >= s_botNextLightning[bs->client] && // cooldown between uses
				bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER &&
				level.clients[bs->client].ps.fd.forcePower > 50 &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_LIGHTNING;
				s_botNextLightning[bs->client] = level.time + Q_irand(BOT_LIGHTNING_MIN_DELAY, BOT_LIGHTNING_MAX_DELAY);
				use_the_force = 1;
				forceHostile = 1;
			}
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_LIGHTNING)) &&
				level.time >= s_botNextLightning[bs->client] && // cooldown between uses
				bs->frame_Enemy_Len < FORCE_LIGHTNING_RADIUS &&
				level.clients[bs->client].ps.fd.forcePower > 50 &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_LIGHTNING;
				s_botNextLightning[bs->client] = level.time + Q_irand(BOT_LIGHTNING_MIN_DELAY, BOT_LIGHTNING_MAX_DELAY);
				use_the_force = 1;
				forceHostile = 1;
			}
			// Grip (new attempt)
			else if (forceOnlyDark && Q_irand(0, 3) && (bs->cur_ps.fd.forcePowersKnown & (1 << FP_GRIP)) &&
				bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_GRIP]][FP_GRIP] &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_GRIP;
				use_the_force = 1;
				forceHostile = 1;
			}
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_GRIP)) &&
				bs->frame_Enemy_Len < MAX_GRIP_DISTANCE &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_GRIP]][FP_GRIP] &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_GRIP;
				use_the_force = 1;
				forceHostile = 1;
			}
			// Rage (low health)
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_RAGE)) &&
				g_entities[bs->client].health < 25 &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_RAGE]][FP_RAGE])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_RAGE;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Rage (bowcaster special case)
			else if (GunnerRage &&
				(bs->cur_ps.fd.forcePowersKnown & (1 << FP_RAGE)) &&
				g_entities[bs->client].health < 75 &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_RAGE]][FP_RAGE])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_RAGE;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Drain
			else if (forceOnlyDark && Q_irand(0, 3) && (bs->cur_ps.fd.forcePowersKnown & (1 << FP_DRAIN)) &&
				bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER &&
				level.clients[bs->client].ps.fd.forcePower > 50 &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles) &&
				bs->currentEnemy->client->ps.fd.forcePower > 10 &&
				bs->currentEnemy->client->ps.fd.forceSide == FORCE_LIGHTSIDE)
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_DRAIN;
				use_the_force = 1;
				forceHostile = 1;
			}
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_DRAIN)) &&
				bs->frame_Enemy_Len < MAX_DRAIN_DISTANCE &&
				level.clients[bs->client].ps.fd.forcePower > 50 &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles) &&
				bs->currentEnemy->client->ps.fd.forcePower > 10 &&
				bs->currentEnemy->client->ps.fd.forceSide == FORCE_LIGHTSIDE)
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_DRAIN;
				use_the_force = 1;
				forceHostile = 1;
			}
		}

		// -----------------------------
		// LIGHT SIDE LOGIC
		// -----------------------------
		else if (bs->cur_ps.fd.forceSide == FORCE_LIGHTSIDE)
		{
			// Absorb to escape grip
			if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_ABSORB)) &&
				bs->cur_ps.fd.forceGripCripple &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_ABSORB]][FP_ABSORB])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_ABSORB;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Absorb lightning
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_ABSORB)) &&
				bs->cur_ps.electrifyTime >= level.time &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_ABSORB]][FP_ABSORB])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_ABSORB;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Mind trick
			else if (forceOnlyLight && (bs->cur_ps.fd.forcePowersKnown & (1 << FP_TELEPATHY)) &&
				bs->frame_Enemy_Len < FORCE_BCLASS_FORCE_NO_SABER &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_TELEPATHY]][FP_TELEPATHY] &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles) &&
				!(bs->currentEnemy->client->ps.fd.forcePowersActive & (1 << FP_SEE)))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_TELEPATHY;
				use_the_force = 1;
				forceHostile = 1;
			}
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_TELEPATHY)) &&
				bs->frame_Enemy_Len < MAX_TRICK_DISTANCE &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_TELEPATHY]][FP_TELEPATHY] &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles) &&
				!(bs->currentEnemy->client->ps.fd.forcePowersActive & (1 << FP_SEE)))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_TELEPATHY;
				use_the_force = 1;
				forceHostile = 1;
			}
			// Absorb (low health vs dark side)
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_ABSORB)) &&
				g_entities[bs->client].health < 75 &&
				bs->currentEnemy->client->ps.fd.forceSide == FORCE_DARKSIDE &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_ABSORB]][FP_ABSORB])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_ABSORB;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Protect (low health)
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_PROTECT)) &&
				g_entities[bs->client].health < 35 &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_PROTECT]][FP_PROTECT])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_PROTECT;
				use_the_force = 1;
				forceHostile = 0;
			}
		}

		// -----------------------------
		// LOST SABER LOGIC
		// -----------------------------
		else if (!(g_entities[bs->client].client &&
			(g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER ||
				g_entities[bs->client].client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER)) &&
			bs->cur_ps.saberInFlight && !bs->cur_ps.saberEntityNum)
		{
			const gentity_t* saberEnt =
				&g_entities[g_entities[bs->client].client->saberStoredIndex];

			if (saberEnt->s.pos.trType == TR_STATIONARY)
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_SABERTHROW;
				use_the_force = 1;
				forceHostile = 0;
			}
		}

		// -----------------------------
		// NEUTRAL POWERS
		// -----------------------------
		if (!use_the_force)
		{
			// Push to escape grip
			if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_PUSH)) &&
				bs->cur_ps.fd.forceGripBeingGripped > level.time &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_PUSH]][FP_PUSH] &&
				in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_PUSH;
				use_the_force = 1;
				forceHostile = 1;
			}
			// Speed (low health)
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_SPEED)) &&
				g_entities[bs->client].health < 25 &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_SPEED]][FP_SPEED])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_SPEED;
				use_the_force = 1;
				forceHostile = 0;
			}
			// See (counter mind trick)
			else if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_SEE)) &&
				bot_mind_tricked(bs->client, bs->currentEnemy->s.number) &&
				level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_SEE]][FP_SEE])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_SEE;
				use_the_force = 1;
				forceHostile = 0;
			}
			// Push/Pull spam logic (g_saberAITactics: a saber bot picks one at random, then waits, Bot_PushPullAllowed)
			else if (Bot_PushPullAllowed(bs))
			{
				const qboolean doPull = (rand() % 10 < 5);

				if (Bot_PushPullTactics(bs) ? doPull : bs->doForcePushPullSpamTime > level.time)
				{
					if (doPull &&
						(bs->cur_ps.fd.forcePowersKnown & (1 << FP_PULL)) &&
						bs->frame_Enemy_Len < 256 &&
						level.clients[bs->client].ps.fd.forcePower > 75 &&
						in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
					{
						level.clients[bs->client].ps.fd.forcePowerSelected = FP_PULL;
						use_the_force = 1;
						forceHostile = 1;
						Bot_PushPullUsed(bs);
					}
				}
				else
				{
					if ((bs->cur_ps.fd.forcePowersKnown & (1 << FP_PUSH)) &&
						bs->frame_Enemy_Len < 256 &&
						level.clients[bs->client].ps.fd.forcePower > 75 &&
						in_field_of_vision(bs->viewangles, 50, toEnemyAngles))
					{
						level.clients[bs->client].ps.fd.forcePowerSelected = FP_PUSH;
						use_the_force = 1;
						forceHostile = 1;
						Bot_PushPullUsed(bs);
					}
				}

				bs->doForcePushPullSpamTime = level.time + 500;
			}
		}
	}

	if (!use_the_force)
	{
		const int fpLevelHeal = bs->cur_ps.fd.forcePowerLevel[FP_HEAL];
		const int fpCurrent = level.clients[bs->client].ps.fd.forcePower;
		const int fpNeeded = forcePowerNeeded[fpLevelHeal][FP_HEAL];
		const int health = g_entities[bs->client].health;

		const qboolean canHeal =
			(bs->cur_ps.fd.forcePowersKnown & (1 << FP_HEAL)) &&
			fpLevelHeal > FORCE_LEVEL_1 &&
			fpCurrent > fpNeeded &&
			health < 50;

		if (canHeal)
		{
			// Heal normally
			level.clients[bs->client].ps.fd.forcePowerSelected = FP_HEAL;
			use_the_force = 1;
			forceHostile = 0;
		}
		else if (canHeal &&
			!bs->currentEnemy &&
			bs->isCamping > level.time)
		{
			// Heal while meditating during camping
			level.clients[bs->client].ps.fd.forcePowerSelected = FP_HEAL;
			use_the_force = 1;
			forceHostile = 0;
		}
	}

	if (use_the_force && forceHostile)
	{
		if (!bs->currentEnemy ||
			!bs->currentEnemy->client ||
			!ForcePowerUsableOn(&g_entities[bs->client],
				bs->currentEnemy,
				level.clients[bs->client].ps.fd.forcePowerSelected))
		{
			use_the_force = 0;
			forceHostile = 0;
		}
	}

	doing_fallback = 0;

	bs->deathActivitiesDone = 0;

	if (bot_is_jet_class(bs))
	{
		bot_boba_think(bs); // SP Boba Fett: tactics, jetpack flight, flamethrower
	}

	if (bot_use_inventory_item(bs))
	{
		if (rand() % 10 < 5)
		{
			trap->EA_Use(bs->client);
		}
	}

	if (g_AllowBotBuyItem.integer)
	{
		// HEALTH
		if (bs->cur_ps.stats[STAT_HEALTH] <= 50)
		{
			bot_buy_item(bs, "health");
		}
		// ARMOR
		else if (bs->cur_ps.stats[STAT_ARMOR] <= 50)
		{
			bot_buy_item(bs, "shield");
		}
		else
		{
			// Only run weapon logic if cooldown expired
			if (level.time >= bs->nextBuyTime)
			{
				int weaponCount = 0;
				for (int i = 0; i < WP_NUM_WEAPONS; i++)
				{
					if (BG_HasWeapon(bs->cur_ps.stats, i))
					{
						weaponCount++;
					}
				}

				if (weaponCount < 4)
				{
					switch (rand() % 35)
					{
					case 5:  bot_buy_item(bs, "pistol"); break;
					case 10: bot_buy_item(bs, "blaster"); break;
					case 15: bot_buy_item(bs, "bowcaster"); break;
					case 16: bot_buy_item(bs, "repeater"); break;
					case 20: bot_buy_item(bs, "flechette"); break;
					default: bot_buy_item(bs, "seeker"); break;
					}
				}

				// Set cooldown AFTER buying
				bs->nextBuyTime = level.time + Q_irand(120, 180) * 1000; // 2026-11-14: was Q_irand(120000, 180000), over the irand range limit (QRAND_MAX)
			}
		}
	}

	if (bs->cur_ps.ammo[weaponData[bs->cur_ps.weapon].ammoIndex] < weaponData[bs->cur_ps.weapon].energyPerShot)
	{
		if (g_AllowBotBuyItem.integer && level.time >= bs->nextBuyTime)
		{
			if (g_entities[bs->client].client->ps.weapon == WP_BLASTER ||
				g_entities[bs->client].client->ps.weapon == WP_BRYAR_PISTOL ||
				g_entities[bs->client].client->ps.weapon == WP_BRYAR_OLD)
			{
				bot_buy_item(bs, "energy");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_DISRUPTOR ||
				g_entities[bs->client].client->ps.weapon == WP_BOWCASTER ||
				g_entities[bs->client].client->ps.weapon == WP_DEMP2)
			{
				bot_buy_item(bs, "powercells");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_REPEATER ||
				g_entities[bs->client].client->ps.weapon == WP_Z6_ROTARY_CANNON ||
				g_entities[bs->client].client->ps.weapon == WP_FLECHETTE ||
				g_entities[bs->client].client->ps.weapon == WP_CONCUSSION)
			{
				bot_buy_item(bs, "bolts");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_ROCKET_LAUNCHER)
			{
				bot_buy_item(bs, "rockets");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_THERMAL)
			{
				bot_buy_item(bs, "thermal");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_TRIP_MINE)
			{
				bot_buy_item(bs, "mine");
			}
			else if (g_entities[bs->client].client->ps.weapon == WP_DET_PACK)
			{
				bot_buy_item(bs, "detpack");
			}

			// Set cooldown AFTER buying
			bs->nextBuyTime = level.time + Q_irand(120, 180) * 1000; // 2026-11-14: was Q_irand(120000, 180000), over the irand range limit (QRAND_MAX)
		}
		else
		{
			if (BotTryAnotherWeapon(bs))
			{
				return;
			}
		}
	}
	else
	{
		int sel_result = 0;
		if (bs->currentEnemy && bs->lastVisibleEnemyIndex == bs->currentEnemy->s.number &&
			bs->frame_Enemy_Vis && bs->forceWeaponSelect)
		{
			bs->forceWeaponSelect = 0;
		}

		if (bs->plantContinue > level.time)
		{
			bs->doAttack = 1;
			bs->destinationGrabTime = 0;
		}

		if (!bs->forceWeaponSelect && bs->cur_ps.hasDetPackPlanted && bs->plantKillEmAll > level.time)
		{
			bs->forceWeaponSelect = WP_DET_PACK;
		}

		if (bs->forceWeaponSelect)
		{
			sel_result = bot_select_choice_weapon(bs, bs->forceWeaponSelect, 1);
		}

		if (sel_result)
		{
			if (sel_result == 2)
			{
				//newly selected
				return;
			}
		}
		else if (bot_is_jet_class(bs) && bs->currentEnemy ? bot_boba_select_weapon(bs) : bot_select_ideal_weapon(bs))
		{
			return;
		}
	}

	reaction = bs->skills.reflex / bs->settings.skill;

	if (reaction < 0)
	{
		reaction = 0;
	}
	if (reaction > 2000)
	{
		reaction = 2000;
	}

	if (!bs->currentEnemy)
	{
		bs->timeToReact = level.time + reaction;
	}

	if (bs->cur_ps.weapon == WP_DET_PACK && bs->cur_ps.hasDetPackPlanted && bs->plantKillEmAll > level.time)
	{
		bs->doAltAttack = 1;
	}

	if (bs->wpCamping)
	{
		if (bs->isCamping < level.time)
		{
			bs->wpCamping = NULL;
			bs->isCamping = 0;
		}

		if (bs->currentEnemy && bs->frame_Enemy_Vis)
		{
			bs->wpCamping = NULL;
			bs->isCamping = 0;
		}
	}

	if (bs->wpCurrent &&
		(bs->wpSeenTime < level.time || bs->wpTravelTime < level.time))
	{
		bs->wpCurrent = NULL;
	}

	if (bs->currentEnemy)
	{
		if (bs->enemySeenTime < level.time ||
			!pass_standard_enemy_checks(bs, bs->currentEnemy))
		{
			if (bs->revengeEnemy == bs->currentEnemy &&
				bs->currentEnemy->health < 1 &&
				bs->lastAttacked && bs->lastAttacked == bs->currentEnemy)
			{
				bs->chatObject = bs->revengeEnemy;
				bs->chatAltObject = NULL;
				BotDoChat(bs, "KilledHatedOne", 1);
				bs->revengeEnemy = NULL;
				bs->revengeHateLevel = 0;
			}
			else if (bs->currentEnemy->health < 1 && pass_loved_one_check(bs, bs->currentEnemy) &&
				bs->lastAttacked && bs->lastAttacked == bs->currentEnemy)
			{
				bs->chatObject = bs->currentEnemy;
				bs->chatAltObject = NULL;
				BotDoChat(bs, "Killed", 0);
			}

			bs->currentEnemy = NULL;
		}
	}

	if (bot_honorableduelacceptance.integer)
	{
		if (bs->currentEnemy && bs->currentEnemy->client &&
			g_privateDuel.integer &&
			bs->frame_Enemy_Vis &&
			bs->frame_Enemy_Len < 400)

		{
			vec3_t e_ang_vec = { 0 };

			VectorSubtract(bs->currentEnemy->client->ps.origin, bs->eye, e_ang_vec);

			if (in_field_of_vision(bs->viewangles, 100, e_ang_vec))
			{
				if (bs->currentEnemy->client->ps.duelIndex == bs->client &&
					bs->currentEnemy->client->ps.duelTime > level.time &&
					!bs->cur_ps.duelInProgress)
				{
					Cmd_EngageDuel_f(&g_entities[bs->client]);
				}

				bs->doAttack = 0;
				bs->doAltAttack = 0;
				bs->doBotKick = 0;
				bs->botChallengingTime = level.time + 100;
			}
		}
	}

	if (!bs->wpCurrent)
	{
		int wp = 0;
		wp = get_nearest_visible_wp(bs->origin, bs->client);

		if (wp != -1)
		{
			bs->wpCurrent = gWPArray[wp];
			bs->wpSeenTime = level.time + 1500;
			bs->wpTravelTime = level.time + 10000; //never take more than 10 seconds to travel to a waypoint
		}
	}

	if (bs->enemySeenTime < level.time || !bs->frame_Enemy_Vis || !bs->currentEnemy ||
		bs->currentEnemy)
	{
		int enemy = 0;
		enemy = scan_for_enemies(bs);

		if (enemy != -1)
		{
			bs->currentEnemy = &g_entities[enemy];
			bs->enemySeenTime = level.time + ENEMY_FORGET_MS;
		}
	}

	if (!bs->squadLeader && !bs->isSquadLeader)
	{
		bot_scan_for_leader(bs);
	}

	if (!bs->squadLeader && bs->squadCannotLead < level.time)
	{
		//if still no leader after scanning, then become a squad leader
		bs->isSquadLeader = 1;
	}

	if (bs->isSquadLeader && bs->squadLeader)
	{
		//we don't follow anyone if we are a leader
		bs->squadLeader = NULL;
	}

	//ESTABLISH VISIBILITIES AND DISTANCES FOR THE WHOLE FRAME HERE
	if (bs->wpCurrent)
	{
		int vis_result = 0;
		if (RMG.integer)
		{
			//this is somewhat hacky, but in RMG we don't really care about vertical placement because points are scattered across only the terrain.
			vec3_t vec_b = { 0 }, vec_c = { 0 };

			vec_b[0] = bs->origin[0];
			vec_b[1] = bs->origin[1];
			vec_b[2] = bs->origin[2];

			vec_c[0] = bs->wpCurrent->origin[0];
			vec_c[1] = bs->wpCurrent->origin[1];
			vec_c[2] = vec_b[2];

			VectorSubtract(vec_c, vec_b, a);
		}
		else
		{
			VectorSubtract(bs->wpCurrent->origin, bs->origin, a);
		}
		bs->frame_Waypoint_Len = VectorLength(a);

		vis_result = wp_org_visible(&g_entities[bs->client], bs->origin, bs->wpCurrent->origin, bs->client);

		if (vis_result == 2)
		{
			bs->frame_Waypoint_Vis = 0;
			bs->wpSeenTime = 0;
			bs->wpDestination = NULL;
			bs->wpDestIgnoreTime = level.time + 5000;

			if (bs->wpDirection)
			{
				bs->wpDirection = 0;
			}
			else
			{
				bs->wpDirection = 1;
			}
		}
		else if (vis_result)
		{
			bs->frame_Waypoint_Vis = 1;
		}
		else
		{
			bs->frame_Waypoint_Vis = 0;
		}
	}

	if (bs->currentEnemy)
	{
		vec3_t eorg = { 0 };
		if (bs->currentEnemy->client)
		{
			VectorCopy(bs->currentEnemy->client->ps.origin, eorg);
			eorg[2] += bs->currentEnemy->client->ps.viewheight;
		}
		else
		{
			VectorCopy(bs->currentEnemy->s.origin, eorg);
		}

		VectorSubtract(eorg, bs->eye, a);
		bs->frame_Enemy_Len = VectorLength(a);

		if (org_visible(bs->eye, eorg, bs->client))
		{
			bs->frame_Enemy_Vis = 1;
			VectorCopy(eorg, bs->lastEnemySpotted);
			VectorCopy(bs->origin, bs->hereWhenSpotted);
			bs->lastVisibleEnemyIndex = bs->currentEnemy->s.number;
			bs->hitSpotted = 0;
		}
		else
		{
			bs->frame_Enemy_Vis = 0;
		}
	}
	else
	{
		bs->lastVisibleEnemyIndex = ENTITYNUM_NONE;
	}
	//END

	if (bs->frame_Enemy_Vis)
	{
		bs->enemySeenTime = level.time + ENEMY_FORGET_MS;
	}

	if (bs->wpCurrent)
	{
		int goal_wp_index = 0;
		int wp_touch_dist = BOT_WPTOUCH_DISTANCE;
		wp_constant_routine(bs);

		if (!bs->wpCurrent)
		{
			//WPConstantRoutine has the ability to nullify the waypoint if it fails certain checks, so..
			return;
		}

		if (bs->wpCurrent->flags & WPFLAG_WAITFORFUNC)
		{
			if (!check_for_func(bs->wpCurrent->origin, -1))
			{
				bs->beStill = level.time + 500; //no func brush under.. wait
			}
		}
		if (bs->wpCurrent->flags & WPFLAG_NOMOVEFUNC)
		{
			if (check_for_func(bs->wpCurrent->origin, -1))
			{
				bs->beStill = level.time + 500; //func brush under.. wait
			}
		}
		if (bot_lift_wait(bs))
		{
			bs->beStill = level.time + 100; // bot_movers: waiting for a lift, or riding it
		}
		bot_route_stall_check(bs); // bot_sjeai 256: no closer to this waypoint for a while: take another way
		if (!bs->wpCurrent)
		{
			return;
		}

		if (bs->frame_Waypoint_Vis || bs->wpCurrent->flags & WPFLAG_NOVIS)
		{
			if (RMG.integer)
			{
				bs->wpSeenTime = level.time + 5000;
				//if we lose sight of the point, we have 1.5 seconds to regain it before we drop it
			}
			else
			{
				bs->wpSeenTime = level.time + 1500;
				//if we lose sight of the point, we have 1.5 seconds to regain it before we drop it
			}
		}
		VectorCopy(bs->wpCurrent->origin, bs->goalPosition);
		if (bs->wpDirection)
		{
			goal_wp_index = bs->wpCurrent->index - 1;
		}
		else
		{
			goal_wp_index = bs->wpCurrent->index + 1;
		}

		if (bs->wpCamping)
		{
			VectorSubtract(bs->wpCampingTo->origin, bs->origin, a);
			vectoangles(a, ang);
			VectorCopy(ang, bs->goalAngles);

			VectorSubtract(bs->origin, bs->wpCamping->origin, a);
			if (VectorLength(a) < 64)
			{
				VectorCopy(bs->wpCamping->origin, bs->goalPosition);
				bs->beStill = level.time + 1000;

				if (!bs->campStanding)
				{
					bs->duckTime = level.time + 1000;
				}
			}
		}
		else if (gWPArray[goal_wp_index] && gWPArray[goal_wp_index]->inuse &&
			!(gLevelFlags & LEVELFLAG_NOPOINTPREDICTION))
		{
			VectorSubtract(gWPArray[goal_wp_index]->origin, bs->origin, a);
			vectoangles(a, ang);
			VectorCopy(ang, bs->goalAngles);
		}
		else
		{
			VectorSubtract(bs->wpCurrent->origin, bs->origin, a);
			vectoangles(a, ang);
			VectorCopy(ang, bs->goalAngles);
		}

		if (bs->destinationGrabTime < level.time)
		{
			get_ideal_destination(bs);
		}

		if (bs->wpCurrent && bs->wpDestination)
		{
			if (total_trail_distance(bs->wpCurrent->index, bs->wpDestination->index) == -1)
			{
				bs->wpDestination = NULL;
				bs->destinationGrabTime = level.time + 10000;
			}
		}

		if (RMG.integer)
		{
			if (bs->frame_Waypoint_Vis)
			{
				if (bs->wpCurrent && !bs->wpCurrent->flags)
				{
					wp_touch_dist *= 3;
				}
			}
		}

		if (bs->frame_Waypoint_Len < wp_touch_dist || RMG.integer && bs->frame_Waypoint_Len < wp_touch_dist * 2)
		{
			int desired_index = 0;
			WPTouchRoutine(bs);

			if (!bs->wpDirection)
			{
				desired_index = bs->wpCurrent->index + 1;
			}
			else
			{
				desired_index = bs->wpCurrent->index - 1;
			}

			if (gWPArray[desired_index] &&
				gWPArray[desired_index]->inuse &&
				desired_index < gWPNum &&
				desired_index >= 0 &&
				pass_way_check(bs, desired_index))
			{
				bs->wpCurrent = gWPArray[desired_index];
			}
			else
			{
				if (bs->wpDestination)
				{
					bs->wpDestination = NULL;
					bs->destinationGrabTime = level.time + 10000;
				}

				if (bs->wpDirection)
				{
					bs->wpDirection = 0;
				}
				else
				{
					bs->wpDirection = 1;
				}
			}
		}
	}
	else //We can't find a waypoint, going to need a fallback routine.
	{
		if (bs->cur_ps.weapon == WP_SABER)
		{
			doing_fallback = saber_bot_fallback_navigation(bs);
		}
		else
		{
			if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK)
			{
				// Jetpacker.. Jetpack ON
				bs->jumpTime = level.time + 1500;
				bs->jDelay = 0;
				bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
				bs->cur_ps.eFlags |= EF_JETPACK_FLAMING; //going up
				bs->jumpHoldTime = ((float)bs->forceJumpChargeTime + (float)level.time) * 0.5f + 50000.0f;
			}
			doing_fallback = gunner_bot_fallback_navigation(bs);
		}
	}

	if (bs->currentEnemy && bs->entityNum < MAX_CLIENTS)
	{
		if (g_entities[bs->entityNum].health > 0 &&
			bs->currentEnemy->health > 0)
		{
			vec3_t dir = { 0, 0, 0 };
			float xy = 0.0f;
			qboolean will_fall = qfalse;

			// Fall prediction
			if (next_bot_fallcheck[bs->entityNum] < level.time)
			{
				vec3_t fwd = { 0 };
				// the way to his enemy (it was given a zero vector, i.e. always looked along +x): 2026-11-25
				VectorSubtract(bs->currentEnemy->r.currentOrigin, bs->origin, fwd);
				vectoangles(fwd, fwd);
				will_fall = check_fall_by_vectors(bs->origin, fwd, &g_entities[bs->entityNum]);
				next_bot_fallcheck[bs->entityNum] = level.time + 50;
				bot_will_fall[bs->entityNum] = will_fall;
			}
			else
			{
				will_fall = bot_will_fall[bs->entityNum];
			}

			// Horizontal distance
			VectorSubtract(bs->currentEnemy->r.currentOrigin, bs->origin, dir);
			dir[2] = 0;
			xy = VectorNormalize(dir);

			// Decide if we should jump
			if (bot_should_jump_to_enemy(bs, xy, will_fall))
			{
				bs->BOTjumpState = JS_FACING;
				ai_mod_jump(bs);
				VectorCopy(bs->currentEnemy->r.currentOrigin, jumpPos[bs->cur_ps.clientNum]);
			}
			else if (bs->BOTjumpState >= JS_CROUCHING)
			{
				// Continue any jumps already in progress
				ai_mod_jump(bs);
			}
		}
	}

	if (!VectorCompare(vec3_origin, moveDir))
	{
		trap->EA_Move(bs->client, moveDir, 5000);
	}

	if (RMG.integer)
	{
		//for RMG if the bot sticks around an area too long, jump around randomly some to spread to a new area (horrible hacky method)
		vec3_t v_sub_dif = { 0 };

		VectorSubtract(bs->origin, bs->lastSignificantAreaChange, v_sub_dif);
		if (VectorLength(v_sub_dif) > 1500)
		{
			VectorCopy(bs->origin, bs->lastSignificantAreaChange);
			bs->lastSignificantChangeTime = level.time + 20000;
		}

		if (bs->lastSignificantChangeTime < level.time)
		{
			bs->iHaveNoIdeaWhereIAmGoing = level.time + 17000;
		}
	}

	if (bs->iHaveNoIdeaWhereIAmGoing > level.time && !bs->currentEnemy)
	{
		// Keep facing what we were facing last frame
		VectorCopy(pre_frame_g_angles, bs->goalAngles);

		// Reset waypoint logic
		bs->wpCurrent = NULL;
		bs->wpSwitchTime = level.time + 150;

		if (bs->cur_ps.weapon == WP_SABER)
		{
			// Saber bots: calm fallback, no forced jumps
			doing_fallback = saber_bot_fallback_navigation(bs);
			bs->BOTjumpState = JS_WAITING;
		}
		else
		{
			// Gunner bots: prefer jetpack if available, but don't fake jump timers
			if (bs->cur_ps.stats[STAT_HOLDABLE_ITEMS] & (1 << HI_JETPACK))
			{
				bs->cur_ps.eFlags |= EF_JETPACK_ACTIVE;
				bs->cur_ps.eFlags |= EF_JETPACK_FLAMING;
			}

			doing_fallback = gunner_bot_fallback_navigation(bs);
		}

		// Do NOT force jump timers here anymore
		bs->jumpTime = 0;
		bs->jumpHoldTime = 0;
		bs->jDelay = 0;

		// Shorter, sane debounce
		bs->lastSignificantChangeTime = level.time + 3000;
	}

	if (bs->wpCurrent && RMG.integer)
	{
		qboolean do_j = qfalse;

		if (bs->wpCurrent->origin[2] - 192 > bs->origin[2])
		{
			do_j = qtrue;
		}
		else if (bs->wpTravelTime - level.time < 5000 && bs->wpCurrent->origin[2] - 64 > bs->origin[2])
		{
			do_j = qtrue;
		}
		else if (bs->wpTravelTime - level.time < 7000 && bs->wpCurrent->flags & WPFLAG_RED_FLAG)
		{
			if (level.time - bs->jumpTime > 200)
			{
				bs->jumpTime = level.time + 100;
				bs->jumpHoldTime = level.time + 100;
				bs->jDelay = 0;
			}
		}
		else if (bs->wpTravelTime - level.time < 7000 && bs->wpCurrent->flags & WPFLAG_BLUE_FLAG)
		{
			if (level.time - bs->jumpTime > 200)
			{
				bs->jumpTime = level.time + 100;
				bs->jumpHoldTime = level.time + 100;
				bs->jDelay = 0;
			}
		}
		else if (bs->wpCurrent->index > 0)
		{
			if (bs->wpTravelTime - level.time < 7000)
			{
				if (gWPArray[bs->wpCurrent->index - 1]->flags & WPFLAG_RED_FLAG ||
					gWPArray[bs->wpCurrent->index - 1]->flags & WPFLAG_BLUE_FLAG)
				{
					if (level.time - bs->jumpTime > 200)
					{
						bs->jumpTime = level.time + 100;
						bs->jumpHoldTime = level.time + 100;
						bs->jDelay = 0;
					}
				}
			}
		}

		if (do_j)
		{
			bs->jumpTime = level.time + 1500;
			bs->jumpHoldTime = level.time + 1500;
			bs->jDelay = 0;
		}
	}

	if (doing_fallback)
	{
		bs->doingFallback = qtrue;
	}
	else
	{
		bs->doingFallback = qfalse;
	}

	if (bs->timeToReact < level.time &&
		bs->currentEnemy &&
		bs->enemySeenTime > level.time - (ENEMY_FORGET_MS * 0.8f)) // FIXED
	{
		vec3_t headlevel = { 0 };

		if (bs->frame_Enemy_Vis)
		{
			combat_bot_ai(bs);
		}
		else if (bs->cur_ps.weaponstate == WEAPON_CHARGING_ALT)
		{
			bs->doAltAttack = 1;
		}
		else if (bs->cur_ps.weaponstate == WEAPON_CHARGING)
		{
			bs->doAttack = 1;
		}

		if (bs->destinationGrabTime > level.time + 100)
		{
			bs->destinationGrabTime = level.time + 100;
		}

		// FIXED: safe headlevel assignment
		if (bs->currentEnemy->client)
		{
			VectorCopy(bs->currentEnemy->client->ps.origin, headlevel);
			headlevel[2] += bs->currentEnemy->client->ps.viewheight;
		}
		else
		{
			VectorCopy(bs->currentEnemy->r.currentOrigin, headlevel);
		}
		bot_noghri_stick_aim(bs, headlevel);

		if (!bs->frame_Enemy_Vis)
		{
			if (org_visible(bs->eye, bs->lastEnemySpotted, -1))
			{
				VectorCopy(bs->lastEnemySpotted, headlevel);
				VectorSubtract(headlevel, bs->eye, a);
				vectoangles(a, ang);
				VectorCopy(ang, bs->goalAngles);

				// FIXED: flechette logic
				if (bs->cur_ps.weapon == WP_FLECHETTE &&
					bs->cur_ps.weaponstate == WEAPON_READY &&
					bs->currentEnemy && bs->currentEnemy->client)
				{
					float m_len = VectorLength(a); // FIXED
					if (m_len > 128 && m_len < 1024)
					{
						VectorSubtract(bs->currentEnemy->client->ps.origin,
							bs->lastEnemySpotted, a);

						if (VectorLength(a) < 300)
						{
							bs->doAltAttack = 1;
						}
					}
				}
			}
		}
		else
		{
			float b_lead_amount = bot_weapon_can_lead(bs);

			bot_learn_shots(bs);
			if ((bs->skills.accuracy / bs->settings.skill) <= 8 &&
				(b_lead_amount || bot_known_shot(bs))) // (bot_aimBallistic: any shot he has seen fly)
			{
				bot_aim_leading(bs, headlevel, b_lead_amount);
			}
			else
			{
				VectorSubtract(headlevel, bs->eye, a);
				vectoangles(a, ang);
				VectorCopy(ang, bs->goalAngles);
			}

			bot_aim_offset_goal_angles(bs);
			if (!bot_aim_on_target(bs))
			{
				// bot_aimHold: his gun doesn't point at his aim yet - no shot this frame (combat_bot_ai set it)
				bs->doAttack = 0;
				bs->doAltAttack = 0;
			}
		}
	}

	if (bs->cur_ps.saberInFlight)
	{
		bs->saberThrowTime = level.time + Q_irand(4000, 10000);
	}

	if (bs->currentEnemy)
	{
		const int weapRange = bot_get_weapon_range(bs);

		// -----------------------------
		// SABER RANGE
		// -----------------------------
		if (weapRange == BWEAPONRANGE_SABER && bs->saberSpecialist)
		{
			int saber_range = SABER_ATTACK_RANGE;

			vec3_t toEnemy = { 0 };
			VectorSubtract(bs->currentEnemy->client->ps.origin, bs->eye, toEnemy);
			vectoangles(toEnemy, toEnemy);

			// Randomized "power" window for style biasing
			if (bs->saberPowerTime < level.time)
			{
				bs->saberPower = (Q_irand(1, 10) <= 5);
				bs->saberPowerTime = level.time + Q_irand(3000, 15000);
			}

			if (level.gametype == GT_SINGLE_PLAYER)
			{
				saber_range *= 3;
			}

			// Core saber combat
			if (bs->frame_Enemy_Len <= saber_range)
			{
				if (!dualSabers && !staffSaber)
				{
					// Cooldown: switch styles at most once every 1.5 seconds
					if (level.time >= bs->nextStyleSwitchTime)
					{
						playerState_t* ps = &g_entities[bs->client].client->ps;
						playerState_t* enemyps = &bs->currentEnemy->client->ps;
						// bot_sjeai 16: counter-stance (2026-11-25): the stance that does best against his, kept
						const int counter = (bot_sjeai.integer & BOT_SJEAI_STANCE)
							? SHR_CounterSaberStyle(enemyps->fd.saberAnimLevel) : 0;

						if (counter && G_ValidSaberStyle(&g_entities[bs->client], counter))
						{
							if (ps->fd.saberAnimLevel != counter && !PM_SaberInAttack(ps->saberMove)
								&& !PM_SaberInKata(ps->saberMove))
							{
								Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
								bs->nextStyleSwitchTime = level.time + Q_irand(500, 900);
							}
						}
						// STRONG STYLE LOGIC
						else if ((bs->currentEnemy->health > 75 ||
							enemyps->fd.blockPoints > BLOCKPOINTS_FULL) &&
							ps->fd.saberAnimLevel != SS_STRONG &&
							(ps->fd.saberAnimLevel != SS_DESANN && ps->fd.saberAnimLevel != SS_BLASTER) &&
							bs->saberPower)
						{
							Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
							bs->nextStyleSwitchTime = level.time + Q_irand(1200, 1800);
						}

						// MEDIUM STYLE LOGIC
						else if ((bs->currentEnemy->health > 40 ||
							enemyps->fd.blockPoints > BLOCKPOINTS_HALF) &&
							ps->fd.saberAnimLevel != SS_MEDIUM)
						{
							Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
							bs->nextStyleSwitchTime = level.time + Q_irand(1200, 1800);
						}

						// RANDOM VARIETY SWITCH (much more reasonable chance)
						else if (bs->cur_ps.weapon == WP_SABER &&
							Q_irand(0, 1000) < 5) // 0.5% per frame ≈ every 3–6 seconds
						{
							Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
							bs->nextStyleSwitchTime = level.time + Q_irand(1500, 2500);
						}

						// FAST STYLE LOGIC
						else if (ps->fd.saberAnimLevel != SS_FAST &&
							ps->fd.saberAnimLevel != SS_TAVION)
						{
							Cmd_SaberAttackCycle_f(&g_entities[bs->client]);
							bs->nextStyleSwitchTime = level.time + Q_irand(1200, 1800);
						}
					}
				}

				// -----------------------------------------
				// RUN ENHANCED SABER HANDLING HERE
				// -----------------------------------------
				if ((bs->currentEnemy && //  ensure currentEnemy is valid before accessing
					bs->currentEnemy->client && //  ensure currentEnemy has a client before accessing ps
					bs->currentEnemy->s.number < MAX_CLIENTS && bs->settings.skill >= 5) || //  ensure currentEnemy is a client
					bs->cur_ps.stats[STAT_HEALTH] < 50) //  also trigger on low health for desperation moves
				{// bots will only use Enhanced Saber AI if they are fighting a player or are low on health, to save CPU
					Enhanced_saber_combat_handling(bs);
#ifdef _DEBUG
					//Com_Printf("Enhanced_saber_combat_handling");
#endif
				}
				else
				{
					saber_combat_handling(bs);
#ifdef _DEBUG
					//Com_Printf("saber_combat_handling");
#endif
				}

				if (bs->frame_Enemy_Len < 80.0f)
				{
					meleestrafe = 1;
				}
			}
			// bot_sjeai 32: saber throw at one who is down or backing off, closer in (200 - 512)
			else if (bot_sjeai.integer & BOT_SJEAI_FORCE &&
				bs->saberThrowTime < level.time &&
				!bs->cur_ps.saberInFlight &&
				(bs->cur_ps.fd.forcePowersKnown & (1 << FP_SABERTHROW)) &&
				in_field_of_vision(bs->viewangles, 30, toEnemy) &&
				bs->frame_Enemy_Len > 200.0f && bs->frame_Enemy_Len <= 512.0f &&
				bs->currentEnemy->client &&
				(PM_InKnockDown(&bs->currentEnemy->client->ps) ||
					bot_enemy_backing_off(bs)))
			{
				bs->doAltAttack = 1;
				bs->doAttack = 0;
			}
			// Saber throw (mid‑range, not spammy)
			else if (bs->saberThrowTime < level.time &&
				!bs->cur_ps.saberInFlight &&
				(bs->cur_ps.fd.forcePowersKnown & (1 << FP_SABERTHROW)) &&
				in_field_of_vision(bs->viewangles, 30, toEnemy) &&
				bs->frame_Enemy_Len > 512.0f &&
				bs->frame_Enemy_Len < BOT_SABER_THROW_RANGE)
			{
				bs->doAltAttack = 1;
				bs->doAttack = 0;
			}
			else if (bs->cur_ps.saberInFlight &&
				bs->frame_Enemy_Len > 300.0f &&
				bs->frame_Enemy_Len < BOT_SABER_THROW_RANGE)
			{
				bs->doAltAttack = 1;
				bs->doAttack = 0;
			}
		}
		// -----------------------------
		// MELEE RANGE
		// -----------------------------
		else if (weapRange == BWEAPONRANGE_MELEE)
		{
			if (bs->frame_Enemy_Len <= MELEE_ATTACK_RANGE)
			{
				melee_combat_handling(bs);
				meleestrafe = 1;
			}
		}
	}

	if (doing_fallback && bs->currentEnemy) //just stand and fire if we have no idea where we are
	{
		VectorCopy(bs->origin, bs->goalPosition);
	}

	if (bs->forceJumping > level.time)
	{
		vec3_t horizDiff = { 0 };
		vec3_t origin2D = { bs->origin[0], bs->origin[1], 0 };
		vec3_t goal2D = { bs->goalPosition[0], bs->goalPosition[1], 0 };

		VectorSubtract(origin2D, goal2D, horizDiff);

		if (VectorLength(horizDiff) < 32.0f)
		{
			fj_halt = 1;
		}
	}

	Bot_CheckFallLanding(bs);

	if (bs->doChat && bs->chatTime > level.time && (!bs->currentEnemy || !bs->frame_Enemy_Vis))
	{
		return;
	}
	if (bs->doChat && bs->currentEnemy && bs->frame_Enemy_Vis)
	{
		bs->doChat = 0; //do we want to keep the bot waiting to chat until after the enemy is gone?
		bs->chatTeam = 0;
	}
	else if (bs->doChat && bs->chatTime <= level.time)
	{
		if (bs->chatTeam)
		{
			trap->EA_SayTeam(bs->client, bs->currentChat);
			bs->chatTeam = 0;
		}
		else
		{
			trap->EA_Say(bs->client, bs->currentChat);
		}
		if (bs->doChat == 2)
		{
			bot_reply_greetings(bs);
		}
		bs->doChat = 0;
	}

	ctf_flag_movement(bs);

	if (bs->shootGoal &&
		bs->shootGoal->health > 0 && bs->shootGoal->takedamage)
	{
		vec3_t dif = { 0 };
		dif[0] = (bs->shootGoal->r.absmax[0] + bs->shootGoal->r.absmin[0]) / 2;
		dif[1] = (bs->shootGoal->r.absmax[1] + bs->shootGoal->r.absmin[1]) / 2;
		dif[2] = (bs->shootGoal->r.absmax[2] + bs->shootGoal->r.absmin[2]) / 2;

		if (!bs->currentEnemy || bs->frame_Enemy_Len > 256)
		{
			//if someone is close then don't stop shooting them for this
			VectorSubtract(dif, bs->eye, a);
			vectoangles(a, a);
			VectorCopy(a, bs->goalAngles);

			if (in_field_of_vision(bs->viewangles, 30, a) &&
				entity_visible_box(bs->origin, NULL, NULL, dif, bs->client, bs->shootGoal->s.number))
			{
				bs->doAttack = 1;
			}
		}
	}

	if (bs->cur_ps.hasDetPackPlanted)
	{
		//check if our enemy gets near it and detonate if he does
		bot_check_det_packs(bs);
	}
	else if (bs->currentEnemy && bs->lastVisibleEnemyIndex == bs->currentEnemy->s.number && !bs->frame_Enemy_Vis && bs->
		plantTime < level.time &&
		!bs->doAttack && !bs->doAltAttack)
	{
		VectorSubtract(bs->origin, bs->hereWhenSpotted, a);

		if (bs->plantDecided > level.time || bs->frame_Enemy_Len < BOT_PLANT_DISTANCE * 2 && VectorLength(a) <
			BOT_PLANT_DISTANCE)
		{
			int det_select = 0;
			int mine_select = 0;
			mine_select = bot_select_choice_weapon(bs, WP_TRIP_MINE, 0);
			det_select = bot_select_choice_weapon(bs, WP_DET_PACK, 0);
			if (bs->cur_ps.hasDetPackPlanted)
			{
				det_select = 0;
			}

			if (bs->plantDecided > level.time && bs->forceWeaponSelect &&
				bs->cur_ps.weapon == bs->forceWeaponSelect)
			{
				bs->doAttack = 1;
				bs->plantDecided = 0;
				bs->plantTime = level.time + BOT_PLANT_INTERVAL;
				bs->plantContinue = level.time + 500;
				bs->beStill = level.time + 500;
			}
			else if (mine_select || det_select)
			{
				if (bot_surface_near(bs))
				{
					if (!mine_select)
					{
						//if no mines use detpacks, otherwise use mines
						mine_select = WP_DET_PACK;
					}
					else
					{
						mine_select = WP_TRIP_MINE;
					}

					det_select = bot_select_choice_weapon(bs, mine_select, 1);

					if (det_select && det_select != 2)
					{
						//We have it and it is now our weapon
						bs->plantDecided = level.time + 1000;
						bs->forceWeaponSelect = mine_select;
						return;
					}
					if (det_select == 2)
					{
						bs->forceWeaponSelect = mine_select;
						return;
					}
				}
			}
		}
	}
	else if (bs->plantContinue < level.time)
	{
		bs->forceWeaponSelect = 0;
	}

	if (level.gametype == GT_JEDIMASTER &&
		!bs->cur_ps.isJediMaster &&
		bs->jmState == -1 &&
		gJMSaberEnt && gJMSaberEnt->inuse)
	{
		vec3_t diff = { 0 };
		VectorSubtract(bs->origin, gJMSaberEnt->r.currentOrigin, diff);

		float dist = VectorLength(diff);

		// Only care if close enough to make a move
		if (dist < 256.0f)
		{
			// Visibility check
			if (org_visible(bs->origin, gJMSaberEnt->r.currentOrigin, bs->client))
			{
				// Safe copy of goal position
				VectorCopy(gJMSaberEnt->r.currentOrigin, bs->goalPosition);

				// Encourage movement toward the saber
				bs->DestIgnore = gJMSaberEnt->s.number;
			}
			else
			{
				// If not visible, gently nudge toward it anyway
				// (prevents bots freezing when saber is behind a crate)
				vec3_t dir = { 0 };
				VectorSubtract(gJMSaberEnt->r.currentOrigin, bs->origin, dir);

				if (VectorNormalize(dir) > 0.001f)
				{
					VectorMA(bs->origin, 64.0f, dir, bs->goalPosition);
				}
			}
		}
	}

	// go for a holocron it can see, in any game mode (DH 2026-10-24)
	bot_holocron_goal(bs);
	bot_combat_cover(bs); // bot_sjeai 512: styles - cover when hurt, finishing off

	if (bs->beStill < level.time &&
		!waiting_for_now(bs, bs->goalPosition) &&
		!fj_halt)
	{
		// ---------------------------------------------
		// SAFE GOAL MOVEMENT VECTOR
		// ---------------------------------------------
		vec3_t dir = { 0 };
		VectorSubtract(bs->goalPosition, bs->origin, dir);

		float len = VectorLength(dir);
		if (len > 0.001f)
		{
			VectorScale(dir, 1.0f / len, bs->goalMovedir);
		}
		else
		{
			// No movement needed
			VectorClear(bs->goalMovedir);
		}

		// ---------------------------------------------
		// JUMP PAUSE LOGIC
		// ---------------------------------------------
		if (bs->jumpTime > level.time &&
			bs->jDelay < level.time &&
			level.clients[bs->client].pers.cmd.upmove > 0)
		{
			bs->beStill = level.time + 200;
		}
		else if (VectorLength(bs->goalMovedir) > 0.001f)
		{
			// Saber bots walk, others run
			int speed = (bs->cur_ps.weapon == WP_SABER) ? 2000 : 5000;
			trap->EA_Move(bs->client, bs->goalMovedir, speed);
		}

		// ---------------------------------------------
		// MELEE STRAFING
		// ---------------------------------------------
		if (meleestrafe && bs->meleeStrafeDisable < level.time)
		{
			strafe_tracing(bs);

			if (bs->meleeStrafeDisable < level.time)
			{
				if (bs->meleeStrafeDir)
					trap->EA_MoveRight(bs->client);
				else
					trap->EA_MoveLeft(bs->client);
			}
		}

		// ---------------------------------------------
		// JUMP / DUCK TRIGGERS
		// ---------------------------------------------
		if (bot_trace_jump(bs, bs->goalPosition))
		{
			bot_obstacle_jump_time[bs->client] = level.time + 400; // something in the way: this jump is allowed (bot_calm_movement)
			bs->jumpTime = level.time + 100;
		}
		else if (bot_trace_duck(bs, bs->goalPosition))
		{
			bs->duckTime = level.time + 100;
		}

#ifdef BOT_STRAFE_AVOIDANCE
		// ---------------------------------------------
		// STRAFE AROUND OBSTACLES
		// ---------------------------------------------
		int around = bot_trace_strafe(bs, bs->goalPosition);

		if (around == STRAFEAROUND_RIGHT)
			trap->EA_MoveRight(bs->client);
		else if (around == STRAFEAROUND_LEFT)
			trap->EA_MoveLeft(bs->client);
#endif
	}

	// -----------------------------------------------------
	// JETPACK OVERRIDE (Rule #2)
	// Jetpack bots should not use ground jump logic
	// -----------------------------------------------------
	if (bs->cur_ps.eFlags & EF_JETPACK_ACTIVE)
	{
		return;
	}

	// -----------------------------------------------------
	// FORCE JUMP CHARGE CANCEL (Rule #6)
	// -----------------------------------------------------
#ifndef FORCEJUMP_INSTANTMETHOD
	if (bs->forceJumpChargeTime > level.time)
	{
		// While charging force jump, normal jump is disabled
		bs->jumpTime = 0;
	}
#endif

	// -----------------------------------------------------
	// PREP CANCELS FORCE JUMP (Rule #6)
	// -----------------------------------------------------
	if (bs->jumpPrep > level.time)
	{
		bs->forceJumpChargeTime = 0;
	}

	// -----------------------------------------------------
	// FORCE JUMP CHARGE → HOLD CONVERSION (Rule #6)
	// -----------------------------------------------------
	if (bs->forceJumpChargeTime > level.time)
	{
		bs->jumpHoldTime =
			((bs->forceJumpChargeTime - level.time) * 0.5f) + level.time;

		bs->forceJumpChargeTime = 0;
	}

	// -----------------------------------------------------
	// HOLD → JUMP WINDOW (Rule #6)
	// -----------------------------------------------------
	if (bs->jumpHoldTime > level.time)
	{
		bs->jumpTime = bs->jumpHoldTime;
	}

	// -----------------------------------------------------
	// EXECUTE JUMP (Rules #1, #4, #6, #7)
	// -----------------------------------------------------
	if (bs->jumpTime > level.time &&
		bs->jDelay < level.time &&
		!fj_halt)
	{
		// Held jump (force jump)
		if (bs->jumpHoldTime > level.time)
		{
			trap->EA_Jump(bs->client);

			// Move forward only if it helps reach the waypoint
			if (bs->wpCurrent &&
				bs->wpCurrent->origin[2] - bs->origin[2] < 64)
			{
				trap->EA_MoveForward(bs->client);
			}
			else if (!bs->wpCurrent)
			{
				trap->EA_MoveForward(bs->client);
			}

			// If airborne, keep jump held
			if (g_entities[bs->client].client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				g_entities[bs->client].client->ps.pm_flags |= PMF_JUMP_HELD;
			}
		}
		else
		{
			// Normal jump (not held)
			if (!(bs->cur_ps.pm_flags & PMF_JUMP_HELD))
			{
				trap->EA_Jump(bs->client);
			}
		}
	}

	if (bs->duckTime > level.time)
	{
		trap->EA_Crouch(bs->client);
	}

	if (bs->dangerousObject &&
		bs->dangerousObject->inuse &&
		bs->dangerousObject->health > 0 &&
		bs->dangerousObject->takedamage &&
		(!bs->frame_Enemy_Vis || !bs->currentEnemy) &&
		(bot_get_weapon_range(bs) == BWEAPONRANGE_MID ||
			bot_get_weapon_range(bs) == BWEAPONRANGE_LONG) &&
		bs->cur_ps.weapon != WP_DET_PACK &&
		bs->cur_ps.weapon != WP_TRIP_MINE &&
		!bs->shootGoal)
	{
		// Saber bots should NOT stand still and shoot explosives
		if (bs->cur_ps.weapon == WP_SABER)
			return;

		// Jetpack bots should dodge upward, not shoot
		if (bs->cur_ps.eFlags & EF_JETPACK_ACTIVE)
			return;

		vec3_t diff = { 0 };
		VectorSubtract(bs->dangerousObject->r.currentOrigin, bs->eye, diff);

		float dist = VectorLength(diff);

		// Only react if far enough to safely shoot
		if (dist > 256.0f)
		{
			// Safe angle conversion
			if (dist < 0.001f)
				VectorSet(diff, 1, 0, 0);

			vectoangles(diff, diff);

			// Apply small jitter safely
			bs->goalAngles[YAW] = diff[YAW] + Q_irand(-3, 3);
			bs->goalAngles[PITCH] = diff[PITCH] + Q_irand(-3, 3);

			// Clamp angles to avoid NaNs or wrap issues
			AngleClamp(bs->goalAngles);

			// Visibility check
			if (in_field_of_vision(bs->viewangles, 30, diff) &&
				entity_visible_box(bs->origin, NULL, NULL,
					bs->dangerousObject->r.currentOrigin,
					bs->client,
					bs->dangerousObject->s.number))
			{
				bs->doAttack = 1;
			}
			else
			{
				// Move sideways to get a better angle
				if (Q_irand(0, 1))
					trap->EA_MoveRight(bs->client);
				else
					trap->EA_MoveLeft(bs->client);
			}
		}
		else
		{
			// Too close to shoot → dodge backwards
			vec3_t away = { 0 };
			VectorSubtract(bs->origin, bs->dangerousObject->r.currentOrigin, away);

			if (VectorNormalize(away) > 0.001f)
				trap->EA_Move(bs->client, away, 5000);
		}
	}

	if (prim_firing(bs) ||
		alt_firing(bs))
	{
		friend_in_lof = check_for_friend_in_lof(bs);

		if (friend_in_lof)
		{
			if (prim_firing(bs))
			{
				keep_prim_from_firing(bs);
			}
			if (alt_firing(bs))
			{
				keep_alt_from_firing(bs);
			}
			if (use_the_force && forceHostile)
			{
				use_the_force = 0;
			}

			if (!use_the_force && friend_in_lof->client)
			{
				//we have a friend here and are not currently using force powers, see if we can help them out
				if (friend_in_lof->health <= 50 && level.clients[bs->client].ps.fd.forcePower > forcePowerNeeded[level.
					clients[bs->client].ps.fd.forcePowerLevel[FP_TEAM_HEAL]][FP_TEAM_HEAL])
				{
					level.clients[bs->client].ps.fd.forcePowerSelected = FP_TEAM_HEAL;
					use_the_force = 1;
					forceHostile = 0;
				}
				else if (friend_in_lof->client->ps.fd.forcePower <= 50 && level.clients[bs->client].ps.fd.forcePower >
					forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_TEAM_FORCE]][FP_TEAM_FORCE])
				{
					level.clients[bs->client].ps.fd.forcePowerSelected = FP_TEAM_FORCE;
					use_the_force = 1;
					forceHostile = 0;
				}
			}
		}
	}
	else if (level.gametype >= GT_TEAM)
	{
		//still check for anyone to help..
		friend_in_lof = check_for_friend_in_lof(bs);

		if (!use_the_force && friend_in_lof)
		{
			if (friend_in_lof->health <= 50 && level.clients[bs->client].ps.fd.forcePower > forcePowerNeeded[level.
				clients
				[bs->client].ps.fd.forcePowerLevel[FP_TEAM_HEAL]][FP_TEAM_HEAL])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_TEAM_HEAL;
				use_the_force = 1;
				forceHostile = 0;
			}
			else if (friend_in_lof->client->ps.fd.forcePower <= 50 && level.clients[bs->client].ps.fd.forcePower >
				forcePowerNeeded[level.clients[bs->client].ps.fd.forcePowerLevel[FP_TEAM_FORCE]][FP_TEAM_FORCE])
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_TEAM_FORCE;
				use_the_force = 1;
				forceHostile = 0;
			}
		}
	}

	if (bs->doAttack && bs->cur_ps.weapon == WP_DET_PACK &&
		bs->cur_ps.hasDetPackPlanted)
	{
		//maybe a bit hackish, but bots only want to plant one of these at any given time to avoid complications
		bs->doAttack = 0;
	}

	if (bs->doAttack && bs->cur_ps.weapon == WP_SABER &&
		bs->saberDefending && bs->currentEnemy && bs->currentEnemy->client &&
		bot_weapon_blockable(bs->currentEnemy->client->ps.weapon))
	{
		bs->doAttack = 0;
	}

	if (bs->cur_ps.saberLockTime > level.time && bs->saberLockDebounce < level.time)
	{
		if (rand() % 10 < 5)
		{
			bs->doAttack = 1;
		}
		else
		{
			bs->doAttack = 0;
		}
		bs->saberLockDebounce = level.time + 50;
	}

	if (bs->botChallengingTime > level.time)
	{
		bs->doAttack = 0;
		bs->doAltAttack = 0;
		bs->doBotKick = 0;
	}

	if (bs->cur_ps.weapon == WP_SABER &&
		bs->cur_ps.saberInFlight &&
		!bs->cur_ps.saberEntityNum)
	{
		//saber knocked away, keep trying to get it back
		bs->doAttack = 1;
		bs->doAltAttack = 0;
	}

	// ------------------------------------------------------------
	// Block firing for Force-only bots OR frozen bots
	// ------------------------------------------------------------
	qboolean blockWeaponFire = qfalse;

	if (bs->cur_ps.userInt3 & (1 << FLAG_FROZEN))
	{
		blockWeaponFire = qtrue;
	}

	if (blockWeaponFire)
	{
		bs->doAttack = qfalse;
		bs->doAltAttack = qfalse;
		return;
	}

	if (use_the_force)
	{
		trap->EA_ForcePower(bs->client);
	}
	if (bs->doAttack)
	{
		trap->EA_Attack(bs->client);
	}
	else if (bs->doAltAttack)
	{
		trap->EA_Alt_Attack(bs->client);
	}

	if (use_the_force && forceHostile && bs->botChallengingTime > level.time)
	{
		use_the_force = qfalse;
	}

	// Only Force Jump if the waypoint requires it
	if (use_the_force && fj_halt > 0)
	{
		// Bot must have the required Force Jump level
		if (bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION] >= fj_halt)
		{
#ifndef FORCEJUMP_INSTANTMETHOD
			if (bs->forceJumpChargeTime > level.time)
			{
				level.clients[bs->client].ps.fd.forcePowerSelected = FP_LEVITATION;
				trap->EA_ForcePower(bs->client);
			}
			else
			{
#endif
				if (bot_forcepowers.integer && !g_forcePowerDisable.integer)
				{
					trap->EA_ForcePower(bs->client);
				}
#ifndef FORCEJUMP_INSTANTMETHOD
			}
#endif
		}
	}

	move_toward_ideal_angles(bs);
}

static void movement_command(bot_state_t* bs, const int command, vec3_t moveDir)
{
	if (!command)
	{
		//don't need to do anything
		return;
	}
	if (command == 1)
	{
		//Force Jump
		bs->jumpTime = level.time + 100;
		return;
	}
	if (command == 2)
	{
		//crouch
		bs->duckTime = level.time + 100;
		return;
	}
	//can't move!
	VectorCopy(vec3_origin, moveDir);
}

static void adjust_move_direction(const bot_state_t* bs, vec3_t moveDir, const int quad)
{
	vec3_t fwd = { 0 }, right = { 0 };
	vec3_t addvect = { 0 };

	AngleVectors(bs->cur_ps.viewangles, fwd, right, NULL);
	fwd[2] = 0;
	right[2] = 0;

	VectorNormalize(fwd);
	VectorNormalize(right);

	switch (quad)
	{
	case 0:
		VectorCopy(fwd, addvect);
		break;
	case 1:
		VectorAdd(fwd, right, addvect);
		VectorNormalize(addvect);
		break;
	case 2:
		VectorCopy(right, addvect);
		break;
	case 3:
		VectorScale(fwd, -1, fwd);
		VectorAdd(fwd, right, addvect);
		VectorNormalize(addvect);
		break;
	case 4:
		VectorScale(fwd, -1, addvect);
		break;
	case 5:
		VectorScale(fwd, -1, fwd);
		VectorScale(right, -1, right);
		VectorAdd(fwd, right, addvect);
		VectorNormalize(addvect);
		break;
	case 6:
		VectorScale(right, -1, addvect);
		break;
	case 7:
		VectorScale(right, -1, right);
		VectorAdd(fwd, right, addvect);
		VectorNormalize(addvect);
		break;
	default:
		return;
	}

	VectorCopy(addvect, moveDir);
	VectorNormalize(moveDir);
}

static int adjust_quad(const int quad)
{
	int dir = quad;
	while (dir > 7)
	{
		//shift
		dir -= 8;
	}
	while (dir < 0)
	{
		//shift
		dir += 8;
	}

	return dir;
}

static int find_movement_quad(const playerState_t* ps, vec3_t moveDir)
{
	vec3_t viewfwd = { 0 }, viewright = { 0 };
	vec3_t move = { 0 };

	AngleVectors(ps->viewangles, viewfwd, viewright, NULL);

	VectorCopy(moveDir, move);

	viewfwd[2] = 0;
	viewright[2] = 0;
	move[2] = 0;

	VectorNormalize(viewfwd);
	VectorNormalize(viewright);
	VectorNormalize(move);

	const float x = DotProduct(viewright, move);
	const float y = DotProduct(viewfwd, move);

	if (x > .8)
	{
		//right
		return 2;
	}
	if (x < -0.8)
	{
		//left
		return 6;
	}
	if (x > .2)
	{
		//right forward/back
		if (y < 0)
		{
			//right back
			return 3;
		}
		//right forward
		return 1;
	}
	if (x < -0.2)
	{
		//left forward/back
		if (y < 0)
		{
			//left back
			return 5;
		}
		//left forward
		return 7;
	}
	//forward/back
	if (y < 0)
	{
		//back
		return 4;
	}
	//forward
	return 0;
}

// Returns:
//   0 = normal move
//   1 = jump
//   2 = crouch
//  -1 = blocked (caller will try strafing or evade)
static int trace_jump_crouch_fall(const bot_state_t* bs, vec3_t moveDir, const int target_num, vec3_t hit_normal)
{
	vec3_t mins = { 0 }, maxs = { 0 };
	vec3_t traceto_mod = { 0 };
	vec3_t tracefrom_mod = { 0 };
	vec3_t save_normal = { 0 };
	trace_t tr = { 0 };
	int move_command = -1;

	VectorClear(save_normal);

	// Standard player bounding box
	VectorCopy(g_entities[bs->client].r.maxs, maxs);
	VectorCopy(g_entities[bs->client].r.mins, mins);

	// Allow stepping up small ledges
	mins[2] += STEPSIZE;

	// Predict forward movement
	traceto_mod[0] = bs->origin[0] + moveDir[0] * 20;
	traceto_mod[1] = bs->origin[1] + moveDir[1] * 20;
	traceto_mod[2] = bs->origin[2] + moveDir[2] * 20;

	// Check for obstruction
	trap->Trace(&tr, bs->origin, mins, maxs, traceto_mod, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

	// ------------------------------------------------------------
	// CASE 1: Path is clear → normal movement
	// ------------------------------------------------------------
	if (tr.fraction == 1 ||
		tr.entityNum == target_num ||
		(bs->currentEnemy && bs->currentEnemy->s.number == tr.entityNum))
	{
		move_command = 0;
	}
	else if (tr.entityNum == ENTITYNUM_WORLD)
	{
		// Walkable slope
		if (tr.plane.normal[2] >= 0.7f)
			move_command = 0;
	}
	// ------------------------------------------------------------
	// CASE 2: Player blocking → maybe jump over them
	// (FIXED: only jump if VERY close)
	// ------------------------------------------------------------
	else if (tr.entityNum < MAX_CLIENTS &&
		bs->cur_ps.fd.forcePowerLevel[FP_LEVITATION] >= FORCE_LEVEL_1)
	{
		float dist2 = DistanceSquared(bs->origin, g_entities[tr.entityNum].r.currentOrigin);

		// FIX #1: Only hop if the player is right in front of us
		if (dist2 < 64.0f * 64.0f)
		{
			move_command = 1;
		}
	}

	// ------------------------------------------------------------
	// CASE 3: Try hopping over obstacle
	// ------------------------------------------------------------
	if (move_command == -1)
	{
		VectorCopy(tr.plane.normal, save_normal);

		VectorCopy(bs->origin, tracefrom_mod);
		tracefrom_mod[2] += 20;
		traceto_mod[2] += 20;

		trap->Trace(&tr, tracefrom_mod, mins, maxs, traceto_mod, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

		if (tr.fraction == 1 ||
			tr.entityNum == target_num ||
			(bs->currentEnemy && bs->currentEnemy->s.number == tr.entityNum))
		{
			move_command = 1;
		}
		else if (tr.entityNum == ENTITYNUM_WORLD && tr.plane.normal[2] >= 0.7f)
		{
			move_command = 1;
		}

		// ------------------------------------------------------------
		// CASE 4: Try crouching under obstacle
		// ------------------------------------------------------------
		if (move_command == -1)
		{
			traceto_mod[2] -= 20;
			maxs[2] = CROUCH_MAXS_2;

			trap->Trace(&tr, bs->origin, mins, maxs, traceto_mod, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

			if (tr.fraction == 1 ||
				tr.entityNum == target_num ||
				(bs->currentEnemy && bs->currentEnemy->s.number == tr.entityNum))
			{
				move_command = 2;
			}
			else if (tr.entityNum == ENTITYNUM_WORLD && tr.plane.normal[2] >= 0.7f)
			{
				move_command = 2;
			}
		}
	}

	// ------------------------------------------------------------
	// CLIFF CHECK — prevent walking off huge drops
	// ------------------------------------------------------------
	if (move_command != -1)
	{
		traceto_mod[0] = bs->origin[0] + moveDir[0] * 45;
		traceto_mod[1] = bs->origin[1] + moveDir[1] * 45;
		traceto_mod[2] = bs->origin[2] + moveDir[2] * 45;

		VectorCopy(traceto_mod, tracefrom_mod);
		traceto_mod[2] -= 532; // 50+ foot drop

		trap->Trace(&tr, tracefrom_mod, mins, maxs, traceto_mod, bs->client, MASK_PLAYERSOLID, qfalse, 0, 0);

		if (tr.fraction == 1 && !tr.startsolid)
		{
			move_command = -1; // cliff detected
		}

		// Avoid jumping into lava/slime
		if (bs->jumpTime < level.time)
		{
			int contents = trap->PointContents(tr.endpos, -1);
			if (contents & (CONTENTS_SLIME | CONTENTS_LAVA))
				move_command = -1;
		}
	}

	// ------------------------------------------------------------
	// FIX #2: Global jump cooldown
	// ------------------------------------------------------------
	if (move_command == 1 && bs->jumpTime > level.time)
	{
		move_command = -1; // too soon to jump again
	}

	// ------------------------------------------------------------
	// If blocked, return the surface normal for strafe logic
	// ------------------------------------------------------------
	if (move_command == -1)
	{
		VectorCopy(save_normal, hit_normal);
	}

	return move_command;
}

static qboolean try_move_around_obsticle(bot_state_t* bs, vec3_t moveDir, const int target_num, vec3_t hit_normal,
	const int try_num,
	const qboolean check_both_ways)
{
	//attempt to move around objects.

	if (try_num > 3)
	{
		//ok, don't get stuff in a loop
		return qfalse;
	}

	if (!VectorCompare(hit_normal, vec3_origin))
	{
		vec3_t cross = { 0 };

		//find the perpendicular vector to the normal.
		PerpendicularVector(cross, hit_normal);
		cross[2] = 0; //flatten the cross vector to 2d.
		VectorNormalize(cross);

		//determine initial movement direction.
		if (bs->evadeTime > level.time)
		{
			//already going a set direction, keep going that direction.
			if (bs->evadeDir > 3)
			{
				//going "left".  switch directions.
				VectorScale(cross, -1, cross);
			}
		}
		else
		{
			//otherwise, try to move in the direction that takes us in the direction we're
			//trying to move.
			const float dot = DotProduct(cross, moveDir);
			if (dot < 0)
			{
				//going in the wrong initial direction, switch!
				VectorScale(cross, -1, cross);
			}
		}

		VectorCopy(cross, moveDir);
		int movecom = trace_jump_crouch_fall(bs, moveDir, target_num, hit_normal);

		if (movecom != -1)
		{
			movement_command(bs, movecom, moveDir);
			return qtrue;
		}

		if (!VectorCompare(hit_normal, vec3_origin))
		{
			//hit another surface while trying to trace along this one, try to move along
			//it instead.
			if (try_move_around_obsticle(bs, moveDir, target_num, hit_normal, try_num + 1, qfalse))
			{
				//set the evade timer because this is often where we can get stuck if
				//tracing the wall sends us in some weird direction.
				bs->evadeTime = level.time + 10000;
				return qtrue;
			}
		}

		if (check_both_ways)
		{
			//try the other direction
			VectorScale(cross, -1, cross);

			//toggle the evadeDir since we want to continue moving this direction.
			if (bs->evadeDir > 3)
			{
				//was left, try right
				bs->evadeDir = 0;
			}
			else
			{
				//was right, try left
				bs->evadeDir = 7;
			}

			VectorCopy(cross, moveDir);
			movecom = trace_jump_crouch_fall(bs, moveDir, target_num, hit_normal);

			if (movecom != -1)
			{
				movement_command(bs, movecom, moveDir);
				//set the evade timer because this is often where we can get stuck if
				//tracing the wall sends us in some weird direction.
				bs->evadeTime = level.time + 10000;
				return qtrue;
			}

			//try recursively dealing with this.
			return try_move_around_obsticle(bs, moveDir, target_num, hit_normal, try_num + 1, qfalse);
		}
	}

	return qfalse;
}

// Attempts to move the bot in moveDir.
// Uses jump/crouch/fall logic first, then tries strafing and evasion.
// moveDir is modified if a better direction is found.
void trace_move(bot_state_t* bs, vec3_t moveDir, const int target_num)
{
	vec3_t dir = { 0 };
	vec3_t hit_normal = { 0 };
	int movecom = 0;
	int quad = 0;
	int i = 7; // number of alternative directions to try

	VectorClear(hit_normal);
	VectorCopy(moveDir, dir);

	// ------------------------------------------------------------
	// FIRST: Try moving directly (normal / jump / crouch)
	// ------------------------------------------------------------
	movecom = trace_jump_crouch_fall(bs, moveDir, target_num, hit_normal);

	if (movecom != -1)
	{
		movement_command(bs, movecom, moveDir);
		return;
	}

	// ------------------------------------------------------------
	// SECOND: Try sliding around the obstacle using its surface normal
	// ------------------------------------------------------------
	if (try_move_around_obsticle(bs, dir, target_num, hit_normal, 0, qtrue))
	{
		VectorCopy(dir, moveDir);
		return;
	}

	// Restore original direction
	VectorCopy(moveDir, dir);

	// ------------------------------------------------------------
	// THIRD: If recently evading, try the same evade direction again
	// ------------------------------------------------------------
	if (bs->evadeTime > level.time)
	{
		adjust_move_direction(bs, dir, bs->evadeDir);

		movecom = trace_jump_crouch_fall(bs, dir, target_num, hit_normal);
		if (movecom != -1)
		{
			movement_command(bs, movecom, dir);
			VectorCopy(dir, moveDir);
			bs->evadeTime = level.time + 500; // extend evade window
			return;
		}

		i--; // reduce remaining attempts
	}

	// ------------------------------------------------------------
	// FOURTH: Randomize melee strafe direction occasionally
	// ------------------------------------------------------------
	// Bug fix 2026-11-10: the test was "> level.time", i.e. WHILE the strafe time ran, so every blocked move picked a
	// new random strafe direction (0 none / 1 right / 2 left) and pushed the time on: with something in the way at close
	// saber range the bot's strafe flipped left / right from frame to frame (the jittery movement). Now only when the
	// strafe time is over, as everywhere else.
	if (bs->meleeStrafeTime < level.time)
	{
		bs->meleeStrafeDir = Q_irand(0, 2); // 0 = none, 1 = right, 2 = left
		bs->meleeStrafeTime = level.time + Q_irand(500, 1800);
	}

	// Determine the forward movement quadrant
	const int fwdstrafe = find_movement_quad(&bs->cur_ps, moveDir);

	// Pick left or right strafe first
	quad = (Q_irand(0, 1)) ? (fwdstrafe - 2) : (fwdstrafe + 2);
	quad = adjust_quad(quad);

	// ------------------------------------------------------------
	// FIFTH: Try first strafe direction
	// ------------------------------------------------------------
	VectorCopy(moveDir, dir);
	adjust_move_direction(bs, dir, quad);

	movecom = trace_jump_crouch_fall(bs, dir, target_num, hit_normal);
	if (movecom != -1)
	{
		movement_command(bs, movecom, dir);
		VectorCopy(dir, moveDir);
		bs->evadeDir = quad;
		bs->evadeTime = level.time + 100;
		return;
	}
	i--;

	// ------------------------------------------------------------
	// SIXTH: Try the opposite strafe direction
	// ------------------------------------------------------------
	quad += 4;
	quad = adjust_quad(quad);

	VectorCopy(moveDir, dir);
	adjust_move_direction(bs, dir, quad);

	movecom = trace_jump_crouch_fall(bs, dir, target_num, hit_normal);
	if (movecom != -1)
	{
		movement_command(bs, movecom, dir);
		VectorCopy(dir, moveDir);
		bs->evadeDir = quad;
		bs->evadeTime = level.time + 100;
		return;
	}
	i--;

	// ------------------------------------------------------------
	// SEVENTH: Try all remaining quadrants (full 360° sweep)
	// ------------------------------------------------------------
	for (; i > 0; i--)
	{
		quad++;
		quad = adjust_quad(quad);

		// Skip directions we've already tried
		if (quad == fwdstrafe ||
			quad == adjust_quad(fwdstrafe - 2) ||
			quad == adjust_quad(fwdstrafe + 2) ||
			(bs->evadeTime > level.time && quad == bs->evadeDir))
		{
			continue;
		}

		VectorCopy(moveDir, dir);
		adjust_move_direction(bs, dir, quad);

		movecom = trace_jump_crouch_fall(bs, dir, target_num, hit_normal);
		if (movecom != -1)
		{
			movement_command(bs, movecom, dir);
			VectorCopy(dir, moveDir);
			bs->evadeDir = quad;
			bs->evadeTime = level.time + 100;
			return;
		}
	}

	// If we reach here, no movement direction worked.
	// Caller will decide what to do next.
}

//---------------------------------------------------------------------------------------------------------------------
// Bot talk and taunts (2026-11-16, DH): bots use the NPC chatter (NPC.c, after Jedi Knight Galaxies) and taunt enemy bots.
// - Two bots on the same side (in FFA: any two) with no enemy in sight, close together (384 units, in view: bots seldom
//   stand still), talk: they take turns every 3.5-6 s with the talk anims, one or two exchanges. A bot whose class has a
//   chatter voice set (stormtroopers, Rodians...) says those lines; any other bot its own character's MP voice command
//   lines: the first asks (req_assist, tac_follow, spot_troops...), the other answers (reply_yes, reply_go...).
//   A bot whose voice has neither only gestures along (two such bots don't talk). 40-60 s rest afterwards.
// - A bot that sees an enemy bot 300-1500 units away taunts it now and then (G_SetTauntAnim: taunt, flourish or gloat,
//   with the character's taunt sound), and the other one taunts back a moment later. 25-45 s between taunts.
// g_botChatter 1 (0 = off). Humans are never picked.
//---------------------------------------------------------------------------------------------------------------------
extern void G_SetTauntAnim(gentity_t* ent, int taunt);
extern qboolean NPC_ChatterRandomLine(gentity_t* ent, char* out, int out_size);

static qboolean bot_social_idle(const gentity_t* ent)
{
	const bot_state_t* b = NULL;

	if (!ent || !ent->inuse || !ent->client || !(ent->r.svFlags & SVF_BOT) || ent->health <= 0
		|| ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return qfalse;
	}
	b = botstates[ent->s.number];
	return b && !(b->currentEnemy && b->enemySeenTime >= level.time - 3000) ? qtrue : qfalse;
}

// the bot's character voice folder (sound/chars/<model>/misc) when it has the MP voice command lines, "" = none
static const char* bot_social_voice(gentity_t* ent)
{
	if (!ent->botVoiceChecked)
	{
		char info[MAX_INFO_STRING] = { 0 };
		char model[MAX_QPATH] = { 0 };
		char* slash = NULL;
		fileHandle_t f = 0;

		ent->botVoiceChecked = 1;
		ent->botVoice[0] = 0;
		trap->GetUserinfo(ent->s.number, info, sizeof info);
		Q_strncpyz(model, Info_ValueForKey(info, "model"), sizeof model);
		slash = strchr(model, '/');
		if (slash)
		{
			*slash = 0;
		}
		if (model[0] && trap->FS_Open(va("sound/chars/%s/misc/reply_yes.mp3", model), &f, FS_READ) > 0)
		{
			Q_strncpyz(ent->botVoice, model, sizeof ent->botVoice);
		}
		if (f)
		{
			trap->FS_Close(f);
		}
	}
	return ent->botVoice;
}

// can this bot say anything (a chatter voice set or the voice command lines)
static qboolean bot_social_can_talk(gentity_t* ent)
{
	char file[MAX_QPATH] = { 0 };
	return NPC_ChatterRandomLine(ent, file, sizeof file) || bot_social_voice(ent)[0] ? qtrue : qfalse;
}

// a line: the chatter set's (troopers, aliens...), else a team voice command - the leader asks, the other answers
static void bot_social_say(gentity_t* speaker, const qboolean reply)
{
	char file[MAX_QPATH] = { 0 };
	static const char* const asks[] = { "req_assist", "tac_follow", "tac_together", "tac_split", "tac_hold", "tac_cover",
		"spot_troops", "att_attack", "def_position", "tac_fallback" };
	static const char* const replies[] = { "reply_yes", "reply_go", "reply_coming", "reply_stay", "reply_yes", "reply_no" };

	if (!NPC_ChatterRandomLine(speaker, file, sizeof file))
	{
		const char* voice = bot_social_voice(speaker);
		if (!voice[0])
		{
			// no lines for this voice: he only gestures along
			if (!speaker->client->ps.torsoTimer)
			{
				G_SetAnim(speaker, NULL, SETANIM_TORSO, Q_irand(0, 1) ? BOTH_TALK1 : BOTH_TALK2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
			return;
		}
		Q_strncpyz(file, va("sound/chars/%s/misc/%s.mp3", voice,
			reply ? replies[Q_irand(0, (int)ARRAY_LEN(replies) - 1)] : asks[Q_irand(0, (int)ARRAY_LEN(asks) - 1)]), sizeof file);
	}
	G_SoundOnEnt(speaker, CHAN_VOICE_ATTEN, file);
	if (g_botChatter.integer > 1)
	{
		Com_Printf("bot chatter: %s says %s\n", speaker->client->pers.netname, file);
	}
	if (!speaker->client->ps.torsoTimer)
	{
		G_SetAnim(speaker, NULL, SETANIM_TORSO, Q_irand(0, 1) ? BOTH_TALK1 : BOTH_TALK2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
}

static void bot_social_taunt(gentity_t* ent)
{
	static const int taunts[] = { 0, 3, 4 }; // TAUNT_TAUNT, TAUNT_FLOURISH, TAUNT_GLOAT (g_cmds.c tauntTypes_t)

	G_SetTauntAnim(ent, taunts[Q_irand(0, 2)]);
	if (g_botChatter.integer > 1)
	{
		Com_Printf("bot taunt: %s\n", ent->client->pers.netname);
	}
}

void bot_social_think(bot_state_t* bs)
{
	gentity_t* self = &g_entities[bs->client];
	gentity_t* other = NULL;
	int i = 0;

	if (!g_botChatter.integer || !self->client || self->health <= 0)
	{
		return;
	}

	// a taunt reply that is due
	if (self->botTauntReply && level.time >= self->botTauntReply)
	{
		self->botTauntReply = 0;
		bot_social_taunt(self);
	}

	// taunting an enemy bot in sight, not too close
	if (bs->currentEnemy && bs->enemySeenTime >= level.time && level.time >= self->botTauntNext)
	{
		gentity_t* enemy = bs->currentEnemy;

		self->botTauntNext = level.time + Q_irand(2000, 5000); // look again soon if not now
		if (enemy->inuse && enemy->client && enemy->r.svFlags & SVF_BOT && enemy->health > 0
			&& !OnSameTeam(self, enemy))
		{
			const float dist = Distance(self->r.currentOrigin, enemy->r.currentOrigin);
			if (dist > 200.0f && dist < 1500.0f)
			{
				bot_social_taunt(self);
				self->botTauntNext = level.time + Q_irand(25000, 45000);
				if (!enemy->botTauntReply && level.time >= enemy->botTauntNext)
				{
					enemy->botTauntReply = level.time + Q_irand(1000, 1800); // he answers
					enemy->botTauntNext = level.time + Q_irand(25000, 45000);
				}
			}
		}
	}

	// talking
	if (self->botChatPartner > 0)
	{
		other = &g_entities[self->botChatPartner - 1];
		if (!bot_social_idle(self) || !bot_social_idle(other) || other->botChatPartner != self->s.number + 1
			|| DistanceSquared(self->r.currentOrigin, other->r.currentOrigin) > 640.0f * 640.0f)
		{
			if (other->botChatPartner == self->s.number + 1)
			{
				other->botChatPartner = 0;
				other->botChatNext = level.time + Q_irand(40000, 60000);
			}
			self->botChatPartner = 0;
			self->botChatNext = level.time + Q_irand(40000, 60000);
			return;
		}
		if (self->botChatLead && level.time >= self->botChatTime)
		{
			if (self->botChatLine >= self->botChatLines)
			{
				other->botChatPartner = 0;
				other->botChatNext = level.time + Q_irand(40000, 60000);
				self->botChatPartner = 0;
				self->botChatNext = level.time + Q_irand(40000, 60000);
				return;
			}
			bot_social_say(self->botChatLine & 1 ? other : self, self->botChatLine & 1 ? qtrue : qfalse);
			self->botChatLine++;
			self->botChatTime = level.time + Q_irand(3500, 6000);
		}
		return;
	}

	// looking for a bot to talk to, every few seconds
	if (level.time < self->botChatNext)
	{
		return;
	}
	self->botChatNext = level.time + Q_irand(4000, 7000);
	if (!bot_social_idle(self))
	{
		return;
	}
	for (i = 0; i < level.maxclients; i++)
	{
		other = &g_entities[i];
		if (other == self || !bot_social_idle(other) || other->botChatPartner > 0 || other->botChatNext > level.time + 60000
			|| (!bot_social_can_talk(self) && !bot_social_can_talk(other))
			|| DistanceSquared(self->r.currentOrigin, other->r.currentOrigin) > 384.0f * 384.0f
			|| !trap->InPVS(self->r.currentOrigin, other->r.currentOrigin)
			|| (level.gametype >= GT_TEAM && !OnSameTeam(self, other)))
		{
			continue;
		}
		self->botChatPartner = other->s.number + 1;
		other->botChatPartner = self->s.number + 1;
		self->botChatLead = 1;
		other->botChatLead = 0;
		self->botChatLine = 0;
		self->botChatLines = Q_irand(1, 2) * 2; // one or two asks, each answered
		self->botChatTime = level.time + 500;
		return;
	}
}

extern void npc_conversation_animation(void);

void bot_check_speak(gentity_t* self, const qboolean moving)
{
	char filename[256] = { 0 };
	char npc_sound_dir[256] = { 0 };
	fileHandle_t f = 0;

	// ------------------------------------------------------------------
	// Speech cooldown
	// ------------------------------------------------------------------
	if (self->bot_check_speach_time > level.time)
	{
		return;
	}

	self->bot_check_speach_time = level.time + 5000 + Q_irand(0, 15000);

	// ------------------------------------------------------------------
	// Copy bot sound directory safely
	// ------------------------------------------------------------------
	Q_strncpyz(npc_sound_dir, self->client->botSoundDir, sizeof(npc_sound_dir));

	// ------------------------------------------------------------------
	// Determine whether bot currently has a visible enemy
	// ------------------------------------------------------------------
	const bot_state_t* bs = botstates[self->s.number];

	const qboolean hasEnemy =
		((bs->currentEnemy != NULL) &&
			(bs->enemySeenTime >= level.time))
		? qtrue
		: qfalse;

	// ------------------------------------------------------------------
	// Choose sound file
	// ------------------------------------------------------------------
	if (hasEnemy == qtrue)
	{
		const int rand_choice = Q_irand(0, 50);

		switch (rand_choice)
		{
		case 0:  Q_strncpyz(filename, va("sound/chars/%s/misc/anger1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 1:  Q_strncpyz(filename, va("sound/chars/%s/misc/anger2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 2:  Q_strncpyz(filename, va("sound/chars/%s/misc/anger3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 3:  Q_strncpyz(filename, va("sound/chars/%s/misc/chase1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 4:  Q_strncpyz(filename, va("sound/chars/%s/misc/chase2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 5:  Q_strncpyz(filename, va("sound/chars/%s/misc/chase3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 6:  Q_strncpyz(filename, va("sound/chars/%s/misc/combat1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 7:  Q_strncpyz(filename, va("sound/chars/%s/misc/combat2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 8:  Q_strncpyz(filename, va("sound/chars/%s/misc/combat3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 9:  Q_strncpyz(filename, va("sound/chars/%s/misc/confuse1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 10: Q_strncpyz(filename, va("sound/chars/%s/misc/confuse2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 11: Q_strncpyz(filename, va("sound/chars/%s/misc/confuse3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 12: Q_strncpyz(filename, va("sound/chars/%s/misc/cover1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 13: Q_strncpyz(filename, va("sound/chars/%s/misc/cover2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 14: Q_strncpyz(filename, va("sound/chars/%s/misc/cover3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 15: Q_strncpyz(filename, va("sound/chars/%s/misc/cover4.mp3", npc_sound_dir), sizeof(filename)); break;
		case 16: Q_strncpyz(filename, va("sound/chars/%s/misc/cover5.mp3", npc_sound_dir), sizeof(filename)); break;
		case 17: Q_strncpyz(filename, va("sound/chars/%s/misc/deflect1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 18: Q_strncpyz(filename, va("sound/chars/%s/misc/deflect2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 19: Q_strncpyz(filename, va("sound/chars/%s/misc/deflect3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 20: Q_strncpyz(filename, va("sound/chars/%s/misc/detected1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 21: Q_strncpyz(filename, va("sound/chars/%s/misc/detected2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 22: Q_strncpyz(filename, va("sound/chars/%s/misc/detected3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 23: Q_strncpyz(filename, va("sound/chars/%s/misc/detected4.mp3", npc_sound_dir), sizeof(filename)); break;
		case 24: Q_strncpyz(filename, va("sound/chars/%s/misc/detected5.mp3", npc_sound_dir), sizeof(filename)); break;
		case 25: Q_strncpyz(filename, va("sound/chars/%s/misc/escaping1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 26: Q_strncpyz(filename, va("sound/chars/%s/misc/escaping2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 27: Q_strncpyz(filename, va("sound/chars/%s/misc/escaping3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 28: Q_strncpyz(filename, va("sound/chars/%s/misc/giveup1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 29: Q_strncpyz(filename, va("sound/chars/%s/misc/giveup2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 30: Q_strncpyz(filename, va("sound/chars/%s/misc/giveup3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 31: Q_strncpyz(filename, va("sound/chars/%s/misc/giveup4.mp3", npc_sound_dir), sizeof(filename)); break;
		case 32: Q_strncpyz(filename, va("sound/chars/%s/misc/gloat1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 33: Q_strncpyz(filename, va("sound/chars/%s/misc/gloat2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 34: Q_strncpyz(filename, va("sound/chars/%s/misc/gloat3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 35: Q_strncpyz(filename, va("sound/chars/%s/misc/jchase1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 36: Q_strncpyz(filename, va("sound/chars/%s/misc/jchase2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 37: Q_strncpyz(filename, va("sound/chars/%s/misc/jchase3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 38: Q_strncpyz(filename, va("sound/chars/%s/misc/jdetected1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 39: Q_strncpyz(filename, va("sound/chars/%s/misc/jdetected2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 40: Q_strncpyz(filename, va("sound/chars/%s/misc/jdetected3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 41: Q_strncpyz(filename, va("sound/chars/%s/misc/jlost1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 42: Q_strncpyz(filename, va("sound/chars/%s/misc/jlost2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 43: Q_strncpyz(filename, va("sound/chars/%s/misc/jlost3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 44: Q_strncpyz(filename, va("sound/chars/%s/misc/outflank1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 45: Q_strncpyz(filename, va("sound/chars/%s/misc/outflank2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 46: Q_strncpyz(filename, va("sound/chars/%s/misc/outflank3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 47: Q_strncpyz(filename, va("sound/chars/%s/misc/taunt.mp3", npc_sound_dir), sizeof(filename)); break;
		case 48: Q_strncpyz(filename, va("sound/chars/%s/misc/taunt1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 49: Q_strncpyz(filename, va("sound/chars/%s/misc/taunt2.mp3", npc_sound_dir), sizeof(filename)); break;
		default:
			Q_strncpyz(filename, va("sound/chars/%s/misc/taunt3.mp3", npc_sound_dir), sizeof(filename));
			break;
		}
	}
	else
	{
		const int rand_choice = Q_irand(0, 10);

		switch (rand_choice)
		{
		case 0: Q_strncpyz(filename, va("sound/chars/%s/misc/sight1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 1: Q_strncpyz(filename, va("sound/chars/%s/misc/sight2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 2: Q_strncpyz(filename, va("sound/chars/%s/misc/sight3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 3: Q_strncpyz(filename, va("sound/chars/%s/misc/look1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 4: Q_strncpyz(filename, va("sound/chars/%s/misc/look2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 5: Q_strncpyz(filename, va("sound/chars/%s/misc/look3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 6: Q_strncpyz(filename, va("sound/chars/%s/misc/suspicious1.mp3", npc_sound_dir), sizeof(filename)); break;
		case 7: Q_strncpyz(filename, va("sound/chars/%s/misc/suspicious2.mp3", npc_sound_dir), sizeof(filename)); break;
		case 8: Q_strncpyz(filename, va("sound/chars/%s/misc/suspicious3.mp3", npc_sound_dir), sizeof(filename)); break;
		case 9: Q_strncpyz(filename, va("sound/chars/%s/misc/suspicious4.mp3", npc_sound_dir), sizeof(filename)); break;
		default:
			Q_strncpyz(filename, va("sound/chars/%s/misc/suspicious5.mp3", npc_sound_dir), sizeof(filename));
			break;
		}
	}

	// ------------------------------------------------------------------
	// Validate file exists
	// ------------------------------------------------------------------
	trap->FS_Open(filename, &f, FS_READ);

	if (f == 0)
	{
		trap->FS_Close(f);
		return;
	}

	trap->FS_Close(f);

	trap->Print("Bot sound file [%s] played.\n", filename);

	// ------------------------------------------------------------------
	// Play sound
	// ------------------------------------------------------------------
	G_SoundOnEnt(self, CHAN_VOICE_ATTEN, filename);

	// ------------------------------------------------------------------
	// NEW FEATURE:
	// Bots in the speaker's crosshair respond with speech.
	// ------------------------------------------------------------------
	{
		vec3_t forward = { 0 }, start = { 0 }, end = { 0 };
		trace_t tr = { 0 };

		AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);

		VectorCopy(self->client->ps.origin, start);
		start[2] += 24.0f;

		VectorMA(start, 128.0f, forward, end);

		trap->Trace(&tr,
			start,
			NULL,
			NULL,
			end,
			self->s.number,
			MASK_SHOT,
			0,
			0,
			0);

		if (tr.entityNum >= 0 && tr.entityNum < MAX_CLIENTS)
		{
			gentity_t* responder = &g_entities[tr.entityNum];

			if ((responder->r.svFlags & SVF_BOT) != 0)
			{
				char replyFile[256] = { 0 };
				fileHandle_t rf = 0;

				// Pick a reply sound
				const int replyChoice = Q_irand(1, 3);
				Q_strncpyz(replyFile,
					va("sound/chars/%s/misc/taunt%i.mp3",
						responder->client->botSoundDir,
						replyChoice),
					sizeof(replyFile));

				// Validate reply file exists
				trap->FS_Open(replyFile, &rf, FS_READ);
				if (rf != 0)
				{
					trap->FS_Close(rf);
					G_SoundOnEnt(responder, CHAN_VOICE_ATTEN, replyFile);
				}
				else
				{
					trap->FS_Close(rf);
				}

				// Optional: responder animation
				npc_conversation_animation();
			}
		}
	}

	// ------------------------------------------------------------------
	// Trigger animation if bot is idle
	// ------------------------------------------------------------------
	if (moving == qfalse)
	{
		npc_conversation_animation();
	}
}

// Behavior to move to the given DestPosition
// strafe = do some strafing while moving to this location
static void bot_moveto(bot_state_t* bs, const qboolean strafe)
{
	qboolean recalcroute = qfalse;
	qboolean findwp = qfalse;
	int      badwp = -2;

	// ------------------------------------------------------------------
	// Waypoint validity checks
	// ------------------------------------------------------------------
	if (bs->wpCurrent == NULL)
	{
		// We are not currently following a waypoint; find one.
		findwp = qtrue;
	}
	else if (bs->wpSeenTime < level.time)
	{
		// Lost track of the current waypoint.
		findwp = qtrue;
		badwp = bs->wpCurrent->index;
		bs->wpDestination = NULL;
		recalcroute = qtrue;
	}
	else if (bs->wpTravelTime < level.time)
	{
		// Spent too long traveling to this waypoint; re-evaluate.
		findwp = qtrue;
		badwp = bs->wpCurrent->index;
		bs->wpDestination = NULL;
		recalcroute = qtrue;
	}
	else if (bs->wpSpecial == qfalse)
	{
		// Check if we were knocked far off course.
		const float distthen = Distance(bs->wpCurrentLoc, bs->wpCurrent->origin);
		const float distnow = Distance(bs->wpCurrent->origin, bs->origin);

		if ((2.0f * distthen) < distnow)
		{
			findwp = qtrue;
		}
	}

	// ------------------------------------------------------------------
	// Destination waypoint selection
	// ------------------------------------------------------------------
	if (VectorCompare(bs->DestPosition, bs->lastDestPosition) == qfalse || bs->wpDestination == NULL)
	{
		int destwp = get_nearest_visible_wpsje(bs, bs->DestPosition, bs->client, badwp);

		if (destwp == -1)
		{
			// No waypoint can see the destination; fall back to nearest waypoint.
			destwp = get_nearest_wp(bs, bs->DestPosition, badwp);

			if (destwp == -1)
			{
				// No waypoints at all; fall back to direct movement.
				bot_move(bs, bs->DestPosition, qfalse, strafe);
				return;
			}
		}

		if (bs->wpDestination == NULL || bs->wpDestination->index != destwp)
		{
			bs->wpDestination = gWPArray[destwp];
			recalcroute = qtrue;
		}
	}

	// ------------------------------------------------------------------
	// Speech / chatter logic
	// ------------------------------------------------------------------
	bot_check_speak(&g_entities[bs->client], qtrue);

	// ------------------------------------------------------------------
	// Acquire or update current waypoint
	// ------------------------------------------------------------------
	if (findwp == qtrue)
	{
		int wp = get_nearest_visible_wpsje(bs, bs->origin, bs->client, badwp);

		if (wp == -1)
		{
			wp = get_nearest_wp(bs, bs->origin, badwp);

			if (wp == -1)
			{
				// No waypoints; move directly toward destination.
				bot_move(bs, bs->DestPosition, qfalse, strafe);
				return;
			}
		}

		bs->wpCurrent = gWPArray[wp];
		reset_wp_timers(bs);
		VectorCopy(bs->origin, bs->wpCurrentLoc);

		if (recalcroute == qfalse &&
			find_on_route(bs->wpCurrent->index, bs->botRoute) == -1)
		{
			recalcroute = qtrue;
		}
	}

	// ------------------------------------------------------------------
	// If we still lack a valid current or destination waypoint, fall back.
	// ------------------------------------------------------------------
	if (bs->wpCurrent == NULL || bs->wpDestination == NULL)
	{
		bot_move(bs, bs->DestPosition, qfalse, strafe);
		return;
	}

	// ------------------------------------------------------------------
	// Route recalculation
	// ------------------------------------------------------------------
	if (recalcroute == qtrue)
	{
		if (find_ideal_pathto_wp(bs,
			bs->wpCurrent->index,
			bs->wpDestination->index,
			badwp,
			bs->botRoute) == -1)
		{
			// Cannot reach destination waypoint from current waypoint; wing it.
			bs->wpCurrent = NULL;
			clear_route(bs->botRoute);
			bot_move(bs, bs->DestPosition, qfalse, strafe);
			return;
		}

		reset_wp_timers(bs);
	}

	// ------------------------------------------------------------------
	// Waypoint touch logic
	// ------------------------------------------------------------------
	if ((bs->wpCurrent->index != bs->wpDestination->index ||
		bs->wpTouchedDest == qfalse) &&
		Distance(bs->origin, bs->wpCurrent->origin) < BOT_WPTOUCH_DISTANCE &&
		bs->wpSpecial == qfalse)
	{
		wp_touch(bs);
	}

	// ------------------------------------------------------------------
	// Decide whether to move to DestPosition directly or via waypoint
	// ------------------------------------------------------------------
	const float distToCurrentWP = Distance(bs->origin, bs->wpCurrent->origin);
	const float distToDest = Distance(bs->origin, bs->DestPosition);

	const qboolean closerToDest =
		(distToCurrentWP > distToDest) ? qtrue : qfalse;

	const qboolean atFinalWPAndTouched =
		((bs->wpCurrent->index == bs->wpDestination->index) &&
			(bs->wpTouchedDest == qtrue))
		? qtrue
		: qfalse;

	if (bs->wpSpecial == qfalse &&
		(closerToDest == qtrue || atFinalWPAndTouched == qtrue))
	{
		// Move directly to destination.
		bot_move(bs, bs->DestPosition, qfalse, strafe);
	}
	else
	{
		// Move toward current waypoint.
		bot_move(bs, bs->wpCurrent->origin, qtrue, strafe);
	}
}

void bot_behave_defend_basic(bot_state_t* bs, vec3_t defpoint)
{
	const float dist = Distance(bs->origin, defpoint);

	if (bs->currentEnemy)
	{
		//see an enemy
		bot_behave_attack_basic(bs, bs->currentEnemy);
		if (dist > 500)
		{
			//attack move back into the defend range
			bot_move(bs, defpoint, qfalse, qfalse);
		}
		else if (dist > 500 * .9)
		{
			//nearing max distance hold here and attack
			trap->EA_Move(bs->client, vec3_origin, 0);
		}
		else
		{
			//just attack them
		}
	}
	else
	{
		//don't see an enemy
		if (dont_block_allies(bs))
		{
		}
		else if (dist < 200)
		{
			//just stand around and wait
		}
		else
		{
			//move closer to defend target
			bot_move(bs, defpoint, qfalse, qfalse);
		}
	}
}

void bot_behave_attack_move(bot_state_t* bs)
{
	vec3_t view_dir = { 0 };
	vec3_t ang = { 0 };
	vec3_t enemy_origin = { 0 };

	// ------------------------------------------------------------------
	// If we cannot currently see the enemy AND the last seen time expired,
	// we have lost track of the target.
	// ------------------------------------------------------------------
	if (bs->frame_Enemy_Vis == qfalse && bs->enemySeenTime < level.time)
	{
		bs->currentEnemy = NULL;
		return;
	}

	// ------------------------------------------------------------------
	// Determine enemy position and distance
	// ------------------------------------------------------------------
	FindOrigin(bs->currentEnemy, enemy_origin);

	const float range = TargetDistance(bs, bs->currentEnemy, enemy_origin);

	// ------------------------------------------------------------------
	// Move toward DestPosition
	// If velocity is low, use "precise" movement (qtrue), otherwise normal (qfalse)
	// ------------------------------------------------------------------
	if (VectorLength(bs->velocity) <= 16.0f)
	{
		bot_moveto(bs, qtrue);
	}
	else
	{
		bot_moveto(bs, qfalse);
	}

	// ------------------------------------------------------------------
	// If following a special waypoint, do not interrupt movement
	// ------------------------------------------------------------------
	if (bs->wpSpecial == qtrue)
	{
		return;
	}

	// ------------------------------------------------------------------
	// Aim leading
	// ------------------------------------------------------------------
	const float leadamount = bot_weapon_can_lead(bs);
	bot_aim_leading(bs, enemy_origin, leadamount);

	// ------------------------------------------------------------------
	// Face enemy
	// ------------------------------------------------------------------
	VectorSubtract(enemy_origin, bs->eye, view_dir);
	vectoangles(view_dir, ang);
	VectorCopy(ang, bs->goalAngles);

	// ------------------------------------------------------------------
	// Attack conditions:
	// 1. Enemy visible
	// 2. Using correct weapon
	// 3. Enemy within attack band
	// 4. Enemy within field of vision
	// ------------------------------------------------------------------
	const qboolean enemyVisible = (bs->frame_Enemy_Vis == qtrue) ? qtrue : qfalse;
	const qboolean correctWeapon = (bs->cur_ps.weapon == bs->virtualWeapon) ? qtrue : qfalse;

	const qboolean inFOV_Narrow =
		(in_field_of_vision(bs->viewangles, 30, ang) == qtrue) ? qtrue : qfalse;

	const qboolean inFOV_Wide =
		((bs->virtualWeapon == WP_SABER) &&
			(in_field_of_vision(bs->viewangles, 100, ang) == qtrue))
		? qtrue
		: qfalse;

	if (enemyVisible == qtrue &&
		correctWeapon == qtrue &&
		range < MaximumAttackDistance[bs->virtualWeapon] &&
		range > MinimumAttackDistance[bs->virtualWeapon] &&
		(inFOV_Narrow == qtrue || inFOV_Wide == qtrue))
	{
		// ------------------------------------------------------------------
		// Non‑saber weapons: avoid firing when wildly inaccurate
		// ------------------------------------------------------------------
		if (bs->virtualWeapon != WP_SABER &&
			bs->cur_ps.BlasterAttackChainCount >= MISHAPLEVEL_HEAVY)
		{
			return;
		}

		// ------------------------------------------------------------------
		// Fire weapon
		// ------------------------------------------------------------------
		trap->EA_Attack(bs->client);
	}
}

void bot_behave_attack(bot_state_t* bs)
{
	// ------------------------------------------------------------------
	// Determine the weapon the bot prefers for this enemy.
	// qtrue/qfalse explicitly used for qboolean parameters.
	// ------------------------------------------------------------------
	const int desiredweap = favorite_weapon(bs, bs->currentEnemy, qtrue, qtrue, 0);

	// ------------------------------------------------------------------
	// If the enemy is too far away for the desired weapon,
	// move toward the enemy instead of attacking in place.
	// ------------------------------------------------------------------
	if (bs->frame_Enemy_Len > MaximumAttackDistance[desiredweap])
	{
		vec3_t enemyOrigin = { 0 };
		FindOrigin(bs->currentEnemy, enemyOrigin);

		VectorCopy(enemyOrigin, bs->DestPosition);
		bs->DestIgnore = bs->currentEnemy->s.number;

		bot_behave_attack_move(bs);
		return;
	}

	// ------------------------------------------------------------------
	// We are close enough to attack.
	// Clear waypoint so it will be recalculated after combat.
	// ------------------------------------------------------------------
	bs->wpCurrent = NULL;

	// ------------------------------------------------------------------
	// Perform the basic attack behaviour.
	// ------------------------------------------------------------------
	bot_behave_attack_basic(bs, bs->currentEnemy);
}

int bot_weapon_detpack(bot_state_t* bs, const gentity_t* target)
{
	gentity_t* dp = NULL;
	const gentity_t* bestDet = NULL;
	vec3_t targ_origin = { 0 };
	float best_distance = 9999;

	FindOrigin(target, targ_origin);

	while ((dp = G_Find(dp, FOFS(classname), "detpack")) != NULL)
	{
		if (dp && dp->parent && dp->parent->s.number == bs->client)
		{
			const float tempDist = Distance(targ_origin, dp->s.pos.trBase);
			if (tempDist < best_distance)
			{
				best_distance = tempDist;
				bestDet = dp;
			}
		}
	}

	if (!bestDet || best_distance > 500)
	{
		return qfalse;
	}

	//check to see if the bot knows that the det is near the target.

	//found the closest det to the target and it is in blow distance.
	if (WP_DET_PACK != bs->cur_ps.weapon)
	{
		//need to switch to desired weapon
		bot_select_choice_weapon(bs, WP_DET_PACK, qtrue);
	}
	else
	{
		//blast it!
		bs->doAltAttack = 1;
	}

	return qtrue;
}

/*
==================
bot_calm_movement

The last word on a bot's move this frame, like a singleplayer NPC moves:
- bot_obstaclejumps: he only jumps to get somewhere - over something in the way, up to the next waypoint,
  to an enemy on a ledge, out of a spot he is stuck in, or in water / with a jetpack - not to hop about.
  A jump he is allowed to start he may hold (force jump); the rest of the time the jump key stays up.
- bot_idlewalk: he walks while he has no enemy (not in CTF / Siege, where he has somewhere to be).
==================
*/
// SS_BLASTER (2026-10-24): a bot on the blaster saber style shoots its left hand pistol at an enemy out of saber reach
// and in sight - a short burst through the player's own fire path (Walk + Dash: auto aim, clip, anim), then a pause
// (g_saberBlasterAIFire ms on average, shorter for better bots; 0 = never) - and reloads (Walk + Dash + Attack) when
// the clip is empty and nobody is in saber reach. Close up he fights with the saber as before.
// (2026-10-31) the pistol fires as Walk + Dash go up: a burst is a tap (a normal shot) or, now and then with enough
// left in the clip, a hold to a full charge (a charged shot, better bots more often)
#define BOT_BLASTER_SABER_REACH	128.0f
#define BOT_BLASTER_BURST		150
static int bot_blaster_burst_end[MAX_CLIENTS];
static int bot_blaster_next_burst[MAX_CLIENTS];

static void bot_saber_blaster(const bot_state_t* bs, usercmd_t* ucmd)
{
	const int client = bs->client;
	const playerState_t* ps = &g_entities[client].client->ps;

	if (G_SaberBlasterAIKeep(&g_entities[client]))
	{//a Kyle bot (g_saberAIBlaster, 2026-11-15, item 371): pistol out of saber reach, saber close up, with a reaction
		// time and a gap between the two distances (g_weapon.c G_SaberBlasterAI); bot skill 1..5 -> 0..3
		const int skill = bs->settings.skill <= 1.0f ? 0 : bs->settings.skill <= 2.0f ? 1 : bs->settings.skill <= 3.0f ? 2 : 3;
		bot_blaster_burst_end[client] = 0;
		G_SaberBlasterAI(&g_entities[client], bs->currentEnemy, skill, ucmd);
		return;
	}

	if (g_saberBlasterAIFire.integer <= 0 || ps->weapon != WP_SABER || ps->fd.saberAnimLevel != SS_BLASTER
		|| ps->saberInFlight || ps->saberLockTime >= level.time)
	{
		bot_blaster_burst_end[client] = 0;
		return;
	}

	const float dist = bs->currentEnemy && bs->currentEnemy->client
		? Distance(ps->origin, bs->currentEnemy->client->ps.origin) : 99999.0f;

	if (ps->ammo[SABERBLASTER_CLIP_SLOT] >= SABERBLASTER_CLIP_SIZE)
	{
		// empty clip: reload, unless someone is close enough to cut him down meanwhile
		bot_blaster_burst_end[client] = 0;
		if (dist > BOT_BLASTER_SABER_REACH && ps->weaponTime <= 0)
		{
			ucmd->buttons |= BUTTON_WALKING | BUTTON_DASH | BUTTON_ATTACK;
		}
		return;
	}

	if (!bs->currentEnemy || !bs->frame_Enemy_Vis || dist <= BOT_BLASTER_SABER_REACH)
	{
		bot_blaster_burst_end[client] = 0;
		return;
	}

	if (level.time >= bot_blaster_burst_end[client] && level.time >= bot_blaster_next_burst[client])
	{
		// skill 1..5: a skill 5 bot waits about half as long as a skill 3 one
		const float skill = bs->settings.skill < 1.0f ? 1.0f : bs->settings.skill > 5.0f ? 5.0f : bs->settings.skill;
		const int pause = (int)(g_saberBlasterAIFire.integer * (0.5f + (5.0f - skill) * 0.25f));

		int burst = BOT_BLASTER_BURST;
		if (SABERBLASTER_CLIP_SIZE - ps->ammo[SABERBLASTER_CLIP_SLOT] > SABERBLASTER_CHARGE_LEVELS
			&& Q_irand(0, 9) < (int)skill)
		{
			burst = SABERBLASTER_CHARGE_FULL + 100; // a charged shot
		}
		bot_blaster_burst_end[client] = level.time + burst;
		bot_blaster_next_burst[client] = bot_blaster_burst_end[client] + Q_irand(pause / 2, pause * 3 / 2);
	}

	if (level.time < bot_blaster_burst_end[client])
	{
		ucmd->buttons |= BUTTON_WALKING | BUTTON_DASH;
		ucmd->buttons &= ~BUTTON_ATTACK; // attack held too would reload instead
	}
}

// bot_sjeai 64 (2026-11-26, after the Open Battlefront Project's BotAvoidTeammates): a bot with no enemy that stands
// (or creeps) within 48 of a teammate steps away from him - straight away when he wasn't going anywhere, sideways
// when he was (so he gets past him instead of pushing into him).
#define BOT_SPREAD_RADIUS	48.0f
static void bot_spread_out(const bot_state_t* bs, const gentity_t* self, usercmd_t* ucmd)
{
	const gentity_t* closest = NULL;
	float best = BOT_SPREAD_RADIUS * BOT_SPREAD_RADIUS;
	vec3_t away = { 0 }, fwd = { 0 }, right = { 0 }, ang = { 0 };

	for (int i = 0; i < level.maxclients; i++)
	{
		const gentity_t* other = &g_entities[i];

		if (i == bs->client || !other->inuse || !other->client || other->client->pers.connected != CON_CONNECTED
			|| other->health <= 0 || !OnSameTeam((gentity_t*)self, (gentity_t*)other)
			|| fabsf(other->r.currentOrigin[2] - self->r.currentOrigin[2]) > 64.0f)
		{
			continue;
		}
		const float dx = other->r.currentOrigin[0] - self->r.currentOrigin[0];
		const float dy = other->r.currentOrigin[1] - self->r.currentOrigin[1];
		if (dx * dx + dy * dy < best)
		{
			best = dx * dx + dy * dy;
			closest = other;
		}
	}
	if (!closest)
	{
		return;
	}

	VectorSubtract(self->r.currentOrigin, closest->r.currentOrigin, away);
	away[2] = 0.0f;
	if (VectorNormalize(away) < 1.0f)
	{
		VectorSet(away, bs->client & 1 ? 1.0f : -1.0f, 0.0f, 0.0f); // right on top of him: any way
	}
	VectorSet(ang, 0.0f, self->client->ps.viewangles[YAW], 0.0f);
	AngleVectors(ang, fwd, right, NULL);

	if (!ucmd->forwardmove && !ucmd->rightmove)
	{
		ucmd->forwardmove = (signed char)(DotProduct(away, fwd) * 100.0f);
		ucmd->rightmove = (signed char)(DotProduct(away, right) * 100.0f);
	}
	else
	{
		ucmd->rightmove = DotProduct(away, right) >= 0.0f ? 100 : -100;
	}
}

#define BOT_IDLEWALK_STAIRS_HEIGHT	20.0f	// bot_idlewalk: a next waypoint this much higher / lower = stairs, run them
static void bot_calm_movement(bot_state_t* bs, usercmd_t* ucmd)
{
	const int client = bs->client;
	gentity_t* self = &g_entities[client];
	const playerState_t* ps = &self->client->ps;
	const qboolean on_ground = ps->groundEntityNum != ENTITYNUM_NONE ? qtrue : qfalse;
	vec3_t hvel = { 0 };

	// stuck: he wants to move but hardly does
	VectorSet(hvel, ps->velocity[0], ps->velocity[1], 0);
	if (on_ground && (ucmd->forwardmove || ucmd->rightmove) && VectorLength(hvel) < 40)
	{
		if (!bot_stuck_since[client])
		{
			bot_stuck_since[client] = level.time;
		}
	}
	else
	{
		bot_stuck_since[client] = 0;
	}

	// burning (2026-11-26): roll the fire out - running + crouch + dash makes a roll, and a roll puts it out
	// (G_BurnPutOut in w_saber.c)
	if (ps->PlayerEffectFlags & 1 << PEF_BURNING && on_ground && !PM_InRoll(ps) && self->waterlevel < 2
		&& self->health > 0)
	{
		ucmd->forwardmove = 127;
		ucmd->upmove = -127;
		ucmd->buttons &= ~BUTTON_WALKING;
		ucmd->buttons |= BUTTON_DASH;
		return;
	}

	if (bot_sjeai.integer & BOT_SJEAI_SPREAD && on_ground && !bs->currentEnemy && VectorLength(hvel) < 120.0f
		&& !(ps->pm_flags & PMF_STUCK_TO_WALL))
	{
		bot_spread_out(bs, self, ucmd);
	}

	if (bot_idlewalk.integer && !bs->currentEnemy && self->waterlevel < 2
		&& level.gametype != GT_CTF && level.gametype != GT_CTY && !G_SiegeMissionRules()
		// stairs / ramps (the next waypoint well above or below): he runs up and down them
		&& !(bs->wpCurrent && fabs(bs->wpCurrent->origin[2] - bs->origin[2]) > BOT_IDLEWALK_STAIRS_HEIGHT))
	{
		ucmd->buttons |= BUTTON_WALKING;
		if (ucmd->forwardmove > 46) ucmd->forwardmove = 46;
		if (ucmd->forwardmove < -46) ucmd->forwardmove = -46;
		if (ucmd->rightmove > 46) ucmd->rightmove = 46;
		if (ucmd->rightmove < -46) ucmd->rightmove = -46;
	}

	if (!bot_obstaclejumps.integer || self->waterlevel >= 2 || ps->eFlags & EF_JETPACK_ACTIVE)
	{
		return;
	}
	if (ucmd->upmove <= 0)
	{
		if (on_ground)
		{
			bot_allowed_jump[client] = qfalse;
		}
		return;
	}
	if (!on_ground)
	{
		// in the air: holding the jump (force jump) only for a jump he was allowed to start
		if (!bot_allowed_jump[client])
		{
			ucmd->upmove = 0;
		}
		return;
	}

	// on the ground and about to jump: is there a reason to?
	{
		qboolean allowed = qfalse;
		vec3_t flat = { 0 };

		if (bot_obstacle_jump_time[client] > level.time || bs->forceMove_Up)
		{
			allowed = qtrue; // something in the way, or he was told to
		}
		else if (bot_stuck_since[client] && level.time - bot_stuck_since[client] > 700)
		{
			allowed = qtrue; // stuck
		}
		else if (bs->wpCurrent)
		{
			VectorSubtract(bs->wpCurrent->origin, bs->origin, flat);
			flat[2] = 0;
			if (bs->wpCurrent->flags & WPFLAG_JUMP
				|| bs->wpCurrent->origin[2] - bs->origin[2] > 40 && VectorLength(flat) < 384)
			{
				allowed = qtrue; // the route jumps, or the next waypoint is up a ledge
			}
		}
		if (!allowed && bs->currentEnemy && bs->currentEnemy->client
			&& bs->currentEnemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			VectorSubtract(bs->currentEnemy->r.currentOrigin, bs->origin, flat);
			flat[2] = 0;
			if (bs->currentEnemy->r.currentOrigin[2] - bs->origin[2] > 48 && VectorLength(flat) < 384)
			{
				allowed = qtrue; // his enemy stands up on a ledge
			}
		}

		bot_allowed_jump[client] = allowed;
		if (!allowed)
		{
			ucmd->upmove = 0;
		}
	}
}

/*
==================
bot_obstacle_climb

Obstacle climb for bots (DH 2026-11-12, g_obstacleClimb 1; the NPC side is NPC_ObstacleClimb in NPC_move.c): a bot who
is trying to get somewhere but has stood pressed against something for BOC_STUCK_TIME looks at what is in his way
(OC_Probe):
- a ledge he can get onto (a plain jump, higher with force jump by his level) he jumps straight up beside it, the jump
  key held, and once his feet are over the top goes on over the edge (straight up first, so he never runs into the wall
  in the air and starts a wall run / flip). This even in a saber fight, where he otherwise never jumps;
- a wall too high, or a class / model that can't jump (droids, mark1...: as pmove): he steps round it to the open side,
  or backs off, and after a few of those picks a new route.
People in the way are left to the normal avoidance, and he only climbs toward where he is going.
Runs after bot_calm_movement, so it has the last word on the move while it is doing something.
==================
*/
#define BOC_STUCK_SPEED		60.0f	// a moving bot slower than this is pressed against something
#define BOC_STUCK_TIME		600		// ms pressed against it before he does something about it
#define BOC_HOP_HEIGHT		46.0f	// highest ledge a plain jump gets onto (31 up + a step)
#define BOC_PUSH_SPEED		200.0f	// speed over the edge once his feet are above it
#define BOC_CLIMB_TIMEOUT	1800

enum
{
	BOC_NONE,
	BOC_CLIMB,
	BOC_SIDESTEP,
	BOC_BACKOFF
};

typedef struct
{
	int lastSeen;
	int stuckSince;
	int mode;
	int modeStart;
	int modeEnd;
	int nextTry;
	int climbFails; // climbs in a row that didn't get him up
	int roundTries; // side steps / back offs in a row
	int lastEnd;
	vec3_t dir;
	float topZ;
	qboolean pushed;
	qboolean airborne;
} botObstacleClimb_t;

static botObstacleClimb_t bot_oc[MAX_CLIENTS];

// the bot's view yaw this frame (what forwardmove / rightmove are relative to)
static void bot_oc_axes(const playerState_t* ps, const usercmd_t* ucmd, vec3_t fwd, vec3_t right)
{
	vec3_t angles = { 0 };
	angles[PITCH] = 0.0f;
	angles[YAW] = SHORT2ANGLE(ucmd->angles[YAW] + ps->delta_angles[YAW]);
	angles[ROLL] = 0.0f;
	AngleVectors(angles, fwd, right, NULL);
}

static void bot_oc_move(const playerState_t* ps, usercmd_t* ucmd, const vec3_t dir)
{
	vec3_t fwd = { 0 }, right = { 0 };
	bot_oc_axes(ps, ucmd, fwd, right);
	float f = DotProduct(fwd, dir) * 127.0f;
	float r = DotProduct(right, dir) * 127.0f;
	if (f > 127.0f) f = 127.0f;
	if (f < -127.0f) f = -127.0f;
	if (r > 127.0f) r = 127.0f;
	if (r < -127.0f) r = -127.0f;
	ucmd->forwardmove = (signed char)f;
	ucmd->rightmove = (signed char)r;
	ucmd->upmove = 0;
	ucmd->buttons &= ~BUTTON_WALKING;
}

// highest ledge (feet to top) he can get onto
static float bot_oc_max_climb(const gentity_t* self)
{
	const playerState_t* ps = &self->client->ps;

	if (BG_ClassCantJump(ps->botclass) || BG_AnimSetCantJump(self->localAnimIndex))
	{
		return 0.0f; // pmove won't let him jump at all
	}
	if (!(ps->fd.forcePowersKnown & 1 << FP_LEVITATION))
	{
		return BOC_HOP_HEIGHT;
	}
	switch (ps->fd.forcePowerLevel[FP_LEVITATION])
	{
	case FORCE_LEVEL_0:
		return BOC_HOP_HEIGHT;
	case FORCE_LEVEL_1:
		return 104.0f; // force jump heights (96 / 192 / 384) + a step, less a margin
	case FORCE_LEVEL_2:
		return 200.0f;
	default:
		return 392.0f;
	}
}

static void bot_oc_end(botObstacleClimb_t* oc)
{
	oc->mode = BOC_NONE;
	oc->stuckSince = 0;
	oc->lastEnd = level.time;
	oc->nextTry = level.time + 300;
}

static void bot_obstacle_climb(bot_state_t* bs, usercmd_t* ucmd)
{
	const int client = bs->client;
	gentity_t* self = &g_entities[client];

	if (!g_obstacleClimb.integer || !self->client)
	{
		return;
	}
	botObstacleClimb_t* oc = &bot_oc[client];
	if (!oc->lastSeen || level.time < oc->lastSeen || level.time - oc->lastSeen > 1000)
	{
		memset(oc, 0, sizeof(*oc)); // a new bot in this slot, or a new level
	}
	oc->lastSeen = level.time;

	playerState_t* ps = &self->client->ps;
	const qboolean on_ground = ps->groundEntityNum != ENTITYNUM_NONE ? qtrue : qfalse;

	if (self->health <= 0 || ps->pm_type != PM_NORMAL || self->waterlevel >= 2 || self->watertype & CONTENTS_LADDER
		|| ps->eFlags & EF_JETPACK_ACTIVE || ps->eFlags2 & (EF2_FLYING | EF2_HELD_BY_MONSTER)
		|| ps->m_iVehicleNum || ps->emplacedIndex || ps->saberLockTime >= level.time
		|| ps->forceHandExtend == HANDEXTEND_KNOCKDOWN || BG_InRoll(ps, ps->legsAnim))
	{
		oc->mode = BOC_NONE;
		oc->stuckSince = 0;
		return;
	}

	const float feet = ps->origin[2] + self->r.mins[2];

	switch (oc->mode)
	{
	case BOC_CLIMB:
		if (!on_ground)
		{
			oc->airborne = qtrue;
		}
		if (level.time - oc->modeStart > BOC_CLIMB_TIMEOUT || (on_ground && oc->airborne)
			|| (on_ground && level.time - oc->modeStart > 400))
		{
			oc->climbFails = feet < oc->topZ - 4.0f ? oc->climbFails + 1 : 0; // up there, or back down where he started
			bot_oc_end(oc);
			return;
		}
		if (!oc->pushed)
		{
			if (feet >= oc->topZ + 1.0f)
			{
				// feet over the top: on over the edge
				ps->velocity[0] = oc->dir[0] * BOC_PUSH_SPEED;
				ps->velocity[1] = oc->dir[1] * BOC_PUSH_SPEED;
				oc->pushed = qtrue;
			}
			else
			{
				// jump and keep the key held, straight up: no move into the wall
				ucmd->forwardmove = 0;
				ucmd->rightmove = 0;
				ucmd->upmove = on_ground && ps->pm_flags & PMF_JUMP_HELD ? 0 : 127; // let go first if it was held
				if (!on_ground)
				{
					ps->velocity[0] = 0.0f;
					ps->velocity[1] = 0.0f;
					if (ps->velocity[2] > 0.0f && ps->gravity > 0)
					{
						// make sure the jump gets his feet over the top (a plain jump's 31 is short of a 46 ledge)
						const float need = sqrtf(2.0f * (float)ps->gravity * (oc->topZ + 12.0f - feet));
						if (ps->velocity[2] < need)
						{
							ps->velocity[2] = need;
						}
					}
				}
				return;
			}
		}
		bot_oc_move(ps, ucmd, oc->dir);
		return;

	case BOC_SIDESTEP:
	case BOC_BACKOFF:
		if (level.time >= oc->modeEnd)
		{
			bot_oc_end(oc);
			return;
		}
		bot_oc_move(ps, ucmd, oc->dir);
		return;

	default:
		break;
	}

	// pressed against something?
	vec3_t want = { 0 }, fwd = { 0 }, right = { 0 };
	const float hspeed = sqrtf(ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1]);
	bot_oc_axes(ps, ucmd, fwd, right);
	VectorScale(fwd, ucmd->forwardmove, want);
	VectorMA(want, ucmd->rightmove, right, want);
	want[2] = 0.0f;
	if (!on_ground || hspeed >= BOC_STUCK_SPEED || !(ucmd->forwardmove || ucmd->rightmove) || VectorNormalize(want) < 0.1f)
	{
		oc->stuckSince = 0;
		if (level.time - oc->lastEnd > 4000)
		{
			oc->climbFails = 0; // he has been moving freely a while
			oc->roundTries = 0;
		}
		return;
	}
	if (!oc->stuckSince)
	{
		oc->stuckSince = level.time;
	}
	if (level.time - oc->stuckSince < BOC_STUCK_TIME || level.time < oc->nextTry)
	{
		return;
	}
	oc->stuckSince = 0;
	oc->nextTry = level.time + 500;

	// climb only toward where he is going, and not after two climbs that didn't get him up
	float max_climb = oc->climbFails < 2 ? bot_oc_max_climb(self) : 0.0f;
	if (max_climb > 0.0f)
	{
		vec3_t to_goal = { 0 };
		VectorSubtract(bs->goalPosition, ps->origin, to_goal);
		to_goal[2] = 0.0f;
		if (VectorNormalize(to_goal) > 16.0f && DotProduct(to_goal, want) < 0.3f)
		{
			max_climb = 0.0f;
		}
	}

	float top_z = 0.0f;
	const int probe = OC_Probe(self, want, max_climb, &top_z);
	if (probe == OC_PROBE_CLEAR || probe == OC_PROBE_PERSON)
	{
		return;
	}
	if (probe == OC_PROBE_LEDGE)
	{
		ucmd->forwardmove = 0;
		ucmd->rightmove = 0;
		ucmd->upmove = ps->pm_flags & PMF_JUMP_HELD ? 0 : 127;
		VectorCopy(want, oc->dir);
		oc->topZ = top_z;
		oc->pushed = qfalse;
		oc->airborne = qfalse;
		oc->mode = BOC_CLIMB;
		oc->modeStart = level.time;
		return;
	}

	// can't get over it: round it, or back off
	vec3_t side = { 0 };
	if (OC_FindSideStep(self, want, side))
	{
		VectorCopy(side, oc->dir);
		oc->mode = BOC_SIDESTEP;
		oc->modeStart = level.time;
		oc->modeEnd = level.time + Q_irand(500, 800);
	}
	else
	{
		vec3_t back = { 0 };
		VectorMA(ps->origin, -32.0f, want, back);
		if (OC_GroundBelow(self, back, 48.0f))
		{
			VectorScale(want, -1.0f, oc->dir);
			oc->mode = BOC_BACKOFF;
			oc->modeStart = level.time;
			oc->modeEnd = level.time + 400;
		}
	}
	if (++oc->roundTries >= 3)
	{
		// he keeps ending up against it: a new route from the nearest waypoint, and leave it alone a while
		bs->wpCurrent = NULL;
		oc->nextTry = level.time + 3000;
		oc->roundTries = 0;
		oc->climbFails = 0;
	}
}

int gUpdateVars = 0;

/*
==================
BotAIStartFrame
==================
*/
int bot_ai_startframe(const int time)
{
	int i = 0;
	int thinktime = 0;
	static int local_time;
	static int lastbotthink_time;

	if (gUpdateVars < level.time)
	{
		trap->Cvar_Update(&bot_pvstype);
		trap->Cvar_Update(&bot_camp);
		trap->Cvar_Update(&bot_attachments);
		trap->Cvar_Update(&bot_forgimmick);
		trap->Cvar_Update(&bot_honorableduelacceptance);
		trap->Cvar_Update(&bot_obstaclejumps);
		trap->Cvar_Update(&bot_jumpCheck);
		trap->Cvar_Update(&bot_jumpSafeDrop);
		trap->Cvar_Update(&bot_selfPreserve);
		trap->Cvar_Update(&bot_missionRevive);
		trap->Cvar_Update(&bot_focusFire);
		trap->Cvar_Update(&bot_movers);
		trap->Cvar_Update(&bot_aimBallistic);
		trap->Cvar_Update(&bot_aimHold);
		trap->Cvar_Update(&bot_sjeai);
		trap->Cvar_Update(&bot_idlewalk);
		trap->Cvar_Update(&bot_vehicles);
#ifndef FINAL_BUILD
		trap->Cvar_Update(&bot_getinthecarrr);
#endif
		trap->Cvar_Update(&bot_fps);

		gUpdateVars = level.time + 1000;
	}

	G_CheckBotSpawn();

	//rww - addl bot frame functions
	if (gBotEdit)
	{
		trap->Cvar_Update(&bot_wp_info);
		BotWaypointRender();
	}

	update_event_tracker();
	//end rww

	//cap the bot think time
	//if the bot think time changed we should reschedule the bots
	if (BOT_THINK_TIME != lastbotthink_time)
	{
		lastbotthink_time = BOT_THINK_TIME;
		bot_schedule_bot_think();
	}

	const int elapsed_time = time - local_time;
	local_time = time;

	if (elapsed_time > BOT_THINK_TIME) thinktime = elapsed_time;
	else thinktime = BOT_THINK_TIME;

	// execute scheduled bot AI
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (!botstates[i] || !botstates[i]->inuse)
		{
			continue;
		}
		botstates[i]->botthink_residual += elapsed_time;

		if (botstates[i]->botthink_residual >= thinktime)
		{
			botstates[i]->botthink_residual -= thinktime;

			if (g_entities[i].client->pers.connected == CON_CONNECTED && !G_Pazaak_IsPlaying(i) && G_Shop_BotTalkingTo(i) < 0)
			{
				bot_ai(i, (float)thinktime / 1000);
			}
		}
	}

	// execute bot user commands every frame
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (!botstates[i] || !botstates[i]->inuse)
		{
			continue;
		}
		if (g_entities[i].client->pers.connected != CON_CONNECTED)
		{
			continue;
		}

		bot_state_t* bs = botstates[i];

		if (G_Pazaak_IsPlaying(i) || G_Shop_BotTalkingTo(i) >= 0)
		{
			// He sits in for the AI at a Pazaak match, or a player talks to him (talk question / shop, g_pazaak.c): he
			// stays still, facing him, with the talk balloon (2026-11-02)
			bs->lastucmd.serverTime = time;
			bs->lastucmd.forwardmove = bs->lastucmd.rightmove = bs->lastucmd.upmove = 0;
			bs->lastucmd.buttons = BUTTON_TALK;
			bs->lastucmd.generic_cmd = 0;
			trap->BotUserCommand(bs->client, &bs->lastucmd);
			continue;
		}

		// UNFREEZE LOGIC GOES HERE
		if ((bs->cur_ps.userInt3 & (1 << FLAG_FROZEN)) &&
			bs->cur_ps.frozenTime < level.time)
		{
			// Remove frozen flag
			bs->cur_ps.userInt3 &= ~(1 << FLAG_FROZEN);

			// Unlock weapon logic
			bs->cur_ps.weaponTime = 0;

			// Clear bot attack states
			bs->doAttack = qfalse;
			bs->doAltAttack = qfalse;

			// Optional: clear forced movement
			bs->forceMove_Forward = 0;
			bs->forceMove_Right = 0;
			bs->forceMove_Up = 0;
		}

		bot_scepter_frame(bs); // the Possessed Tavion bot's scepter attacks (their steps, or the roll for a new one)
		bot_update_input(botstates[i], time, elapsed_time);

		usercmd_t* ucmd = &bs->lastucmd;

		// ABSOLUTE NO-JUMP MODE FOR SABER/MELEE COMBAT
		if (bs->currentEnemy &&
			(bs->cur_ps.weapon == WP_SABER || bs->cur_ps.weapon == WP_MELEE))
		{
			// 1. Remove all jump input
			ucmd->upmove = 0;

			// 2. Clear engine jump states
			bs->cur_ps.pm_flags &= ~PMF_JUMP_HELD;
			bs->cur_ps.pm_flags &= ~PMF_JUMPING;
			bs->cur_ps.pm_flags &= ~PMF_BACKWARDS_JUMP;
			bs->cur_ps.pm_flags &= ~PMF_LADDER_JUMP;

			// 3. Clear impulse states that cause hop-like movement
			bs->cur_ps.pm_flags &= ~PMF_TIME_LAND;
			bs->cur_ps.pm_flags &= ~PMF_TIME_KNOCKBACK;

			// 4. Optional: reduces step-up impulses (helps stop micro-hops)
			// bs->cur_ps.pm_flags |= PMF_DUCKED;
		}

		bot_calm_movement(bs, ucmd);
		bot_obstacle_climb(bs, ucmd); // stuck against something on his way: climb onto it or go round it (g_obstacleClimb)
		bot_jump_pad_flight(bs, ucmd); // bot_movers: thrown by a jump pad, he lets the pad fly him
		bot_jump_check(bs, ucmd); // bot_jumpCheck: no jump of his own into a pit, lava or a trigger_hurt
		bot_saber_blaster(bs, ucmd); // SS_BLASTER (2026-10-24): the left hand pistol out of saber reach
		bot_boba_flight_cmd(bs, ucmd); // Boba Fett classes: jetpack flight, flamethrower (after the jump filters)
		G_FighterAI_BotCmd(&g_entities[bs->client], ucmd); // in a ship the fighter AI flies: its moves, not his own
		bot_scepter_cmd(bs, ucmd); // in a scepter attack she stands still

		trap->BotUserCommand(botstates[i]->client, &botstates[i]->lastucmd);
	}

	return qtrue;
}

/*
===========================
Bot_GiveStartingCredits
===========================
*/
void Bot_GiveStartingCredits(bot_state_t* bs)
{
	if (!bs)
	{
		return;
	}

	// Only give credits once
	if (bs->startingCreditsGiven == qtrue)
	{
		return;
	}

	// Read from cvar
	const int credits = bot_startcredits.integer;

	if (credits > 0)
	{
		bs->cur_ps.persistant[PERS_SCORE] += credits;
	}

	bs->startingCreditsGiven = qtrue;
}

/*
==============
BotAISetup
==============
*/
int bot_ai_setup(const int restart)
{
	//rww - new bot cvars..
	trap->Cvar_Register(&bot_forcepowers, "bot_forcepowers", "1", CVAR_CHEAT);
	trap->Cvar_Register(&bot_forgimmick, "bot_forgimmick", "0", CVAR_CHEAT);
	trap->Cvar_Register(&bot_honorableduelacceptance, "bot_honorableduelacceptance", "1", CVAR_CHEAT);
	trap->Cvar_Register(&bot_obstaclejumps, "bot_obstaclejumps", "1", CVAR_ARCHIVE);
	trap->Cvar_Register(&bot_jumpCheck, "bot_jumpCheck", "1", CVAR_ARCHIVE);	// no jump of his own into a pit, lava or a trigger_hurt
	trap->Cvar_Register(&bot_jumpSafeDrop, "bot_jumpSafeDrop", "512", CVAR_ARCHIVE);	// ... or further down than this
	trap->Cvar_Register(&bot_selfPreserve, "bot_selfPreserve", "1", CVAR_ARCHIVE);	// hurt bots go for health / shields
	trap->Cvar_Register(&bot_missionRevive, "bot_missionRevive", "1", CVAR_ARCHIVE);	// Missions: bots revive downed teammates
	trap->Cvar_Register(&bot_focusFire, "bot_focusFire", "1", CVAR_ARCHIVE);	// bots prefer their squad leader's enemy
	trap->Cvar_Register(&bot_movers, "bot_movers", "1", CVAR_ARCHIVE);	// bots wait for lifts and ride them, and let jump pads fly them
	trap->Cvar_Register(&bot_aimBallistic, "bot_aimBallistic", "1", CVAR_ARCHIVE);	// bots lead by their shot's flight time
	trap->Cvar_Register(&bot_aimHold, "bot_aimHold", "1", CVAR_ARCHIVE);	// bots fire only when their gun points at the target
	trap->Cvar_Register(&bot_sjeai, "bot_sjeai", "1023", CVAR_ARCHIVE);	// bitmask, see BOT_SJEAI_* (1023 = all)
	trap->Cvar_Register(&bot_idlewalk, "bot_idlewalk", "1", CVAR_ARCHIVE);
	trap->Cvar_Register(&bot_vehicles, "bot_vehicles", "1", CVAR_ARCHIVE);
	trap->Cvar_Register(&bot_pvstype, "bot_pvstype", "1", CVAR_CHEAT);
#ifndef FINAL_BUILD
	trap->Cvar_Register(&bot_getinthecarrr, "bot_getinthecarrr", "0", 0);
#endif

#ifdef _DEBUG
	trap->Cvar_Register(&bot_nogoals, "bot_nogoals", "0", CVAR_CHEAT);
	trap->Cvar_Register(&bot_debugmessages, "bot_debugmessages", "0", CVAR_CHEAT);
#endif

	trap->Cvar_Register(&bot_attachments, "bot_attachments", "1", 0);
	trap->Cvar_Register(&bot_camp, "bot_camp", "1", 0);

	trap->Cvar_Register(&bot_wp_info, "bot_wp_info", "1", 0);
	trap->Cvar_Register(&bot_wp_edit, "bot_wp_edit", "0", CVAR_CHEAT);
	trap->Cvar_Register(&bot_wp_clearweight, "bot_wp_clearweight", "1", 0);
	trap->Cvar_Register(&bot_wp_distconnect, "bot_wp_distconnect", "1", 0);
	trap->Cvar_Register(&bot_wp_visconnect, "bot_wp_visconnect", "1", 0);
	trap->Cvar_Register(&bot_fps, "bot_fps", "20", CVAR_ARCHIVE);

	trap->Cvar_Register(&bot_startcredits, "bot_startcredits", "5", CVAR_ARCHIVE);
	trap->Cvar_Update(&bot_startcredits);

	trap->Cvar_Update(&bot_forcepowers);
	//end rww

	//if the game is restarted for a tournament
	if (restart)
	{
		return qtrue;
	}

	//initialize the bot states
	memset(botstates, 0, sizeof botstates);

	if (!trap->BotLibSetup())
	{
		return qfalse; //wts?!
	}

	return qtrue;
}

/*
==============
BotAIShutdown
==============
*/
int bot_ai_shutdown(const int restart)
{
	//if the game is restarted for a tournament
	if (restart)
	{
		//shutdown all the bots in the botlib
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			if (botstates[i] && botstates[i]->inuse)
			{
				BotAIShutdownClient(botstates[i]->client);
			}
		}
		//don't shutdown the bot library
	}
	else
	{
		trap->BotLibShutdown();
	}
	return qtrue;
} // SS_BLASTER (2026-10-14)