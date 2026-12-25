/*
===========================================================================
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

#include "game/shr_names.h"

#ifdef SP_GAME
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/serenityjediengine-20											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

//b_spawn.cpp
//added by MCG

#include "cgame/cg_local.h"
#include "game/Q3_Interface.h"
#endif
//b_spawn.cpp
//added by MCG
#include "game/b_local.h"
#include "game/anims.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include <qcommon\q_platform.h>
#include <qcommon\q_shared.h>
#include "game/surfaceflags.h"
#include "game/g_local.h"
#else
#include "game/w_saber.h"
#include "game/bg_saga.h"
#include "game/bg_vehicles.h"
#include "game/g_nav.h"

extern void G_DebugPrint(int level, const char* format, ...);
#endif

extern qboolean G_CheckInSolid(gentity_t* self, qboolean fix);
#ifdef SP_GAME
extern void client_userinfo_changed(int clientNum);
#else
extern qboolean client_userinfo_changed(int clientNum);
#endif
extern qboolean SpotWouldTelefrag2(const gentity_t* mover, vec3_t dest);
extern void Jedi_Cloak(gentity_t* self);
#ifdef SP_GAME
extern void Saboteur_Cloak(gentity_t* self);
extern cvar_t* com_outcast;
extern int WP_SetSaberModel(gclient_t* client, class_t npc_class);
extern qboolean is_outcast_map();
extern qboolean PM_SaberInAttack(int move);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern void G_MatchPlayerWeapon(gentity_t* ent);
#endif
extern void Q3_SetParm(int entID, int parmNum, const char* parmValue);
#ifdef SP_GAME
extern void PM_SetTorsoAnimTimer(gentity_t* ent, int* torsoAnimTimer, int time);
extern void PM_SetLegsAnimTimer(gentity_t* ent, int* legsAnimTimer, int time);
extern int wp_saber_init_blade_data(gentity_t* ent);
#else
extern char* TeamNames[TEAM_NUM_TEAMS];
extern void bubble_shield_update(void);
#endif
extern void ST_ClearTimers(const gentity_t* ent);
#ifdef SP_GAME
extern void jedi_clear_timers(const gentity_t* ent);
#else
extern void Jedi_ClearTimers(const gentity_t* ent);
extern void npc_shadow_trooper_precache(void);
extern void NPC_Gonk_Precache(void);
extern void NPC_Mouse_Precache(void);
extern void NPC_Seeker_Precache(void);
extern void NPC_Remote_Precache(void);
extern void NPC_R2D2_Precache(void);
extern void NPC_R5D2_Precache(void);
extern void NPC_Probe_Precache(void);
extern void NPC_Interrogator_Precache(void);
extern void NPC_MineMonster_Precache(void);
extern void NPC_Howler_Precache(void);
extern void NPC_ATST_Precache(void);
extern void NPC_Sentry_Precache(void);
extern void NPC_Mark1_Precache(void);
extern void NPC_Mark2_Precache(void);
extern void NPC_GalakMech_Precache(void);
extern void NPC_GalakMech_Init(gentity_t* ent);
extern void NPC_Protocol_Precache(void);
extern void Boba_Precache(void);
extern void NPC_Wampa_Precache(void);
extern void npc_rosh_dark_precache(void);
gentity_t* NPC_SpawnType(const gentity_t* ent, const char* npc_type, const char* targetname, qboolean isVehicle);
#endif
extern void Howler_ClearTimers(const gentity_t* self);
#ifdef SP_GAME
extern void NPC_GalakMech_Precache();
constexpr auto NSF_DROP_TO_FLOOR = 16;
extern void npc_sbd_precache();
extern void npc_droideka_init(gentity_t* ent);

/*
-------------------------
NPC_PainFunc
-------------------------
*/

static painFunc_t NPC_PainFunc(const gentity_t* ent)
{
	painFunc_t func = painF_NULL;

	if (ent->client->ps.weapon == WP_SABER)
	{
		func = painF_NPC_Jedi_Pain;
	}
	else
	{
		switch (ent->client->NPC_class)
		{
			// troopers get special pain
		case CLASS_SABOTEUR:
		case CLASS_STORMTROOPER:
		case CLASS_CLONETROOPER:
		case CLASS_STORMCOMMANDO:
		case CLASS_SWAMPTROOPER:
		case CLASS_NOGHRI:
			func = painF_NPC_ST_Pain;
			break;

		case CLASS_SEEKER:
			func = painF_NPC_Seeker_Pain;
			break;

		case CLASS_REMOTE:
			func = painF_NPC_Remote_Pain;
			break;

		case CLASS_MINEMONSTER:
			func = painF_NPC_MineMonster_Pain;
			break;

		case CLASS_HOWLER:
			func = painF_NPC_Howler_Pain;
			break;

		case CLASS_RANCOR:
			func = painF_NPC_Rancor_Pain;
			break;

		case CLASS_WAMPA:
			func = painF_NPC_Wampa_Pain;
			break;

		case CLASS_SAND_CREATURE:
			func = painF_NPC_SandCreature_Pain;
#else
extern void RT_FlyStart(gentity_t* self);

extern void Rancor_SetBolts(const gentity_t* self);
extern void Wampa_SetBolts(gentity_t* self);

#define	NSF_DROP_TO_FLOOR	16

// PAIN functions...
//
extern void funcBBrushPain(gentity_t* self, gentity_t* attacker, int damage);
extern void misc_model_breakable_pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void station_pain(gentity_t* self, gentity_t* attacker, int damage);
extern void func_usable_pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_ATST_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_ST_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Jedi_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Droid_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Probe_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_MineMonster_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Howler_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Seeker_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Remote_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void emplaced_gun_pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Mark1_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_GM_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Sentry_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Mark2_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void PlayerPain(gentity_t* self, int damage);
extern void GasBurst(gentity_t* self, gentity_t* attacker, int damage);
extern void CrystalCratePain(gentity_t* self, gentity_t* attacker, int damage);
extern void TurretPain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Wampa_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_Rancor_Pain(gentity_t* self, gentity_t* attacker, int damage);
extern void NPC_SandCreature_Pain(gentity_t* self, gentity_t* attacker, int damage);

int WP_SetSaberModel(gclient_t* client, class_t npcClass)
{
	//if (client)
	//{
	//	switch (npcClass)
	//	{
	//	case CLASS_DESANN://Desann
	//		client->ps.saber[0].model = "models/weapons2/saber_desann/saber_w.glm";
	//		break;
	//	case CLASS_VADER://Desann
	//		client->ps.saber[0].model = "models/weapons2/saber_VaderEp5/saber_w.glm";
	//		break;
	//	case CLASS_LUKE://Luke
	//		client->ps.saber[0].model = "models/weapons2/saber_luke/saber_w.glm";
	//		break;
	//	case CLASS_YODA://YODA
	//		client->ps.saber[0].model = "models/weapons2/saber_yoda/saber_w.glm";
	//		break;
	//	case CLASS_PLAYER://Kyle NPC and player
	//	case CLASS_KYLE://Kyle NPC and player
	//		client->ps.saber[0].model = DEFAULT_SABER_MODEL;
	//		break;
	//	default://reborn and tavion and everyone else
	//		client->ps.saber[0].model = DEFAULT_SABER_MODEL;
	//		break;
	//	}
	//	return (G_model_index(client->ps.saber[0].model));
	//}
	//else
	//{
	//	switch (npcClass)
	//	{
	//	case CLASS_DESANN://Desann
	//		return (G_model_index("models/weapons2/saber_desann/saber_w.glm"));
	//		break;
	//	case CLASS_VADER://Desann
	//		return (G_model_index("models/weapons2/saber_VaderEp5/saber_w.glm"));
	//		break;
	//	case CLASS_LUKE://Luke
	//		return (G_model_index("models/weapons2/saber_luke/saber_w.glm"));
	//		break;
	//	case CLASS_YODA://Luke
	//		return (G_model_index("models/weapons2/saber_yoda/saber_w.glm"));
	//		break;
	//	case CLASS_PLAYER://Kyle NPC and player
	//	case CLASS_KYLE://Kyle NPC and player
	//		return (G_model_index(DEFAULT_SABER_MODEL));
	//		break;
	//	default://reborn and tavion and everyone else
	//		return (G_model_index(DEFAULT_SABER_MODEL));
	//		break;
	//	}
	//}
	return 1;
}

/*
-------------------------
NPC_PainFunc
-------------------------
*/
typedef void (PAIN_FUNC)(gentity_t* self, gentity_t* attacker, int damage);

static PAIN_FUNC* NPC_PainFunc(const gentity_t* ent)
{
	void (*func)(gentity_t * self, gentity_t * attacker, int damage) = NULL;

	if (ent->client->ps.weapon == WP_SABER)
	{
		func = NPC_Jedi_Pain;
	}
	else
	{
		switch (ent->client->NPC_class)
		{
			// troopers get special pain
		case CLASS_STORMTROOPER:
		case CLASS_STORMCOMMANDO:
		case CLASS_CLONETROOPER:
		case CLASS_SWAMPTROOPER:
			func = NPC_ST_Pain;
			break;

		case CLASS_SEEKER:
			func = NPC_Seeker_Pain;
			break;

		case CLASS_REMOTE:
			func = NPC_Remote_Pain;
			break;

		case CLASS_MINEMONSTER:
			func = NPC_MineMonster_Pain;
			break;

		case CLASS_HOWLER:
			func = NPC_Howler_Pain;
#endif
			break;

			// all other droids, did I miss any?
		case CLASS_GONK:
		case CLASS_R2D2:
		case CLASS_R5D2:
		case CLASS_MOUSE:
		case CLASS_PROTOCOL:
		case CLASS_INTERROGATOR:
		case CLASS_SBD:
#ifdef SP_GAME
		case CLASS_BATTLEDROID:
			func = painF_NPC_Droid_Pain;
			break;
		case CLASS_PROBE:
			func = painF_NPC_Probe_Pain;
			break;

		case CLASS_SENTRY:
			func = painF_NPC_Sentry_Pain;
			break;
		case CLASS_MARK1:
			func = painF_NPC_Mark1_Pain;
			break;
		case CLASS_MARK2:
			func = painF_NPC_Mark2_Pain;
			break;
		case CLASS_ATST:
			func = painF_NPC_ATST_Pain;
			break;
		case CLASS_GALAKMECH:
			func = painF_NPC_GM_Pain;
			break;
		case CLASS_DROIDEKA:
			func = painF_npc_droideka_pain;
			break;
			// everyone else gets the normal pain func
		default:
			func = painF_NPC_Pain;
			break;
		}
	}

	return func;
}

/*
-------------------------
NPC_TouchFunc
-------------------------
*/

static touchFunc_t NPC_TouchFunc(gentity_t* ent)
{
	return touchF_NPC_Touch;
}
#else
		case CLASS_DROIDEKA:
			func = NPC_Droid_Pain;
			break;
		case CLASS_PROBE:
			func = NPC_Probe_Pain;
			break;

		case CLASS_SENTRY:
			func = NPC_Sentry_Pain;
			break;
		case CLASS_MARK1:
			func = NPC_Mark1_Pain;
			break;
		case CLASS_MARK2:
			func = NPC_Mark2_Pain;
			break;
		case CLASS_ATST:
			func = NPC_ATST_Pain;
			break;
		case CLASS_GALAKMECH:
			func = NPC_GM_Pain;
			break;
		case CLASS_RANCOR:
			func = NPC_Rancor_Pain;
			break;
		case CLASS_WAMPA:
			func = NPC_Wampa_Pain;
			break;
		case CLASS_SAND_CREATURE:
			func = NPC_SandCreature_Pain;
			break;
			// everyone else gets the normal pain func
		default:
			func = NPC_Pain;
			break;
		}
	}

	return func;
}

/*
-------------------------
NPC_TouchFunc
-------------------------
*/
typedef void (TOUCH_FUNC)(gentity_t* self, gentity_t* other, trace_t* trace);

static TOUCH_FUNC* NPC_TouchFunc(gentity_t* ent)
{
	void(*func)(gentity_t * self, gentity_t * other, trace_t * trace) = NPC_Touch;

	return func;
}
#endif

/*
-------------------------
NPC_SetMiscDefaultData
-------------------------
*/
static void G_ClassSetDontFlee(const gentity_t* self)
{
	if (!self || !self->client || !self->NPC)
	{
		return;
	}
	switch (self->client->NPC_class)
	{
#ifdef SP_GAME
	case CLASS_SITHLORD:
#endif
	case CLASS_ATST:
	case CLASS_CLAW:
	case CLASS_DESANN:
#ifdef SP_GAME
	case CLASS_VADER:
#endif
	case CLASS_FISH:
	case CLASS_FLIER2:
	case CLASS_GALAK:
	case CLASS_GLIDER:
	case CLASS_RANCOR:
	case CLASS_SAND_CREATURE:
	case CLASS_INTERROGATOR: // droid
	case CLASS_JAN:
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LANDO:
	case CLASS_LIZARD:
	case CLASS_LUKE:
	case CLASS_MARK1: // droid
	case CLASS_MARK2: // droid
	case CLASS_GALAKMECH: // droid
	case CLASS_MONMOTHA:
	case CLASS_MORGANKATARN:
	case CLASS_MURJJ:
	case CLASS_PROBE: // droid
	case CLASS_REBORN:
	case CLASS_REELO:
	case CLASS_REMOTE:
	case CLASS_SEEKER: // droid
	case CLASS_SENTRY:
	case CLASS_SHADOWTROOPER:
	case CLASS_SWAMP:
	case CLASS_TAVION:
	case CLASS_ALORA:
	case CLASS_BOBAFETT:
	case CLASS_SABER_DROID:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
	case CLASS_PLAYER:
	case CLASS_VEHICLE:
	case CLASS_MANDO:
	case CLASS_SBD:
	case CLASS_WOOKIE:
#ifdef SP_GAME
	case CLASS_YODA:
#endif
		self->NPC->scriptFlags |= SCF_DONT_FLEE;
		break;
	default:
		break;
	}
#ifdef SP_GAME
	if (NPC_IsSJEBoss(self))
	{
		self->NPC->scriptFlags |= SCF_DONT_FLEE;
	}
#endif
	if (self->NPC->aiFlags & NPCAI_BOSS_CHARACTER)
	{
		self->NPC->scriptFlags |= SCF_DONT_FLEE;
	}
	if (self->NPC->aiFlags & NPCAI_SUBBOSS_CHARACTER)
	{
		self->NPC->scriptFlags |= SCF_DONT_FLEE;
	}
	if (self->NPC->aiFlags & NPCAI_ROSH)
	{
		self->NPC->scriptFlags |= SCF_DONT_FLEE;
	}
	if (self->NPC->aiFlags & NPCAI_HEAL_ROSH)
	{
		self->NPC->scriptFlags |= SCF_DONT_FLEE;
	}
}

#ifdef SP_GAME
extern void Vehicle_Register(gentity_t* ent);
extern void RT_FlyStart(gentity_t* self);
#endif
extern void SandCreature_ClearTimers(void);
#ifdef SP_GAME
extern void NPC_GalakMech_Init(gentity_t* ent);
extern cvar_t* g_noAutoFollow;
extern qboolean droideka_npc(const gentity_t* ent);
#else
extern void Boba_SetBolts(const gentity_t* ent);
void DetermineDodgeMax(const gentity_t* ent);
extern void Saboteur_Cloak(gentity_t* self);

// a player who is in the game (not just connecting, not a spectator)
static qboolean NPC_SpawnPlayerInGame(const gentity_t* player)
{
	return player->inuse && player->client && player->client->pers.connected == CON_CONNECTED
		&& player->client->sess.sessionTeam != TEAM_SPECTATOR ? qtrue : qfalse;
}

// The player a companion follows from its spawn on. SP: the player. Here the one nearest to it; when he dies the follow
// behaviour looks for another one (NPC_BSFollowLeader_UpdateLeader).
static gentity_t* NPC_SpawnLeader(const gentity_t* ent)
{
	gentity_t* nearest = NULL;
	float nearestDist = 0;

	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* player = &g_entities[i];

		if (NPC_SpawnPlayerInGame(player) && player->health > 0)
		{
			const float dist = DistanceSquared(player->r.currentOrigin, ent->r.currentOrigin);

			if (!nearest || dist < nearestDist)
			{
				nearest = player;
				nearestDist = dist;
			}
		}
	}
	return nearest ? nearest : &g_entities[0];
}

extern qboolean NPC_UseSPParms(void); // NPC_stats.c

// (2026-12-22) who has a pistol in each hand, as SP (NPC_SetMiscDefaultData): "dualPistols" in the .npc file, and the commando
// of the cult with his blaster pistols. MP's own file (no mission) has the four Fetts of SP's list without that key.
qboolean NPC_IsPistolCommando(const gentity_t* ent)
{
	return ent->client->ps.weapon == WP_BRYAR_PISTOL && ent->client->NPC_class == CLASS_REBORN
		&& ent->NPC->rank >= RANK_LT_COMM ? qtrue : qfalse;
}

static qboolean NPC_TwoPistols(const gentity_t* ent)
{
	return ent->NPC->aiFlags2 & NPCAI2_DUAL_PISTOLS || NPC_IsPistolCommando(ent)
		|| ent->client->NPC_class == CLASS_BOBAFETT && !NPC_UseSPParms() ? qtrue : qfalse;
}

// (2026-12-23) the enemies who start with the second fire in SJE's SP (its NPC_SetMiscDefaultData), on every mission map
static qboolean NPC_SPAltFire(const gentity_t* ent)
{
	return ent->client->ps.weapon == WP_REPEATER && !Q_stricmp("StormTrooper_red", ent->NPC_type)
		|| ent->client->ps.weapon == WP_FLECHETTE && !Q_stricmp("StormTrooper_blue", ent->NPC_type) ? qtrue : qfalse;
}
#endif
static void NPC_SetMiscDefaultData(gentity_t* ent)
{
	if (ent->spawnflags & SFB_CINEMATIC)
	{
		//if a cinematic guy, default us to wait b_state
		ent->NPC->behaviorState = BS_CINEMATIC;
	}
#ifdef SP_GAME
	if (ent->client->NPC_class == CLASS_RANCOR)
	{
		if (Q_stricmp("mutant_rancor", ent->NPC_type) == 0)
		{
			ent->spawnflags |= 1; //just so I know it's a mutant rancor as opposed to a normal one
			ent->NPC->aiFlags |= NPCAI_NAV_THROUGH_BREAKABLES;
			ent->mass = 2000;
		}
		else
		{
			ent->NPC->aiFlags |= NPCAI_NAV_THROUGH_BREAKABLES;
			ent->mass = 1000;
		}
		ent->flags |= FL_NO_KNOCKBACK;
	}
	else if (ent->client->NPC_class == CLASS_SAND_CREATURE)
	{
		//???
		ent->clipmask = CONTENTS_SOLID | CONTENTS_MONSTERCLIP; //it can go through others
		ent->contents = 0; //can't be hit?
		ent->takedamage = qfalse; //can't be killed
		ent->flags |= FL_NO_KNOCKBACK;
		SandCreature_ClearTimers();
	}
	else if (ent->client->NPC_class == CLASS_BOBAFETT)
	{
		//set some stuff, precache
		ent->client->ps.forcePowersKnown |= 1 << FP_LEVITATION;
		ent->client->ps.forcePowerLevel[FP_LEVITATION] = FORCE_LEVEL_3;
		ent->client->ps.forcePower = 100;
		ent->NPC->scriptFlags |= SCF_NAV_CAN_FLY | SCF_FLY_WITH_JET | SCF_NAV_CAN_JUMP;
		NPC->flags |= FL_UNDYING; // Can't Kill Boba, he's got plot armor!

		if (Q_stricmp("boba_fett", ent->NPC_type) == 0)
		{
			ent->flags |= FL_BOBAFETT; //low-level shots bounce off, no knockback
		}
		ent->flags |= FL_SABERDAMAGE_RESIST; //Partially resistant to sabers
	}
	else if (ent->client->NPC_class == CLASS_LUKE &&
		com_outcast && com_outcast->integer == 1 &&
		(ent->s.number >= MAX_CLIENTS && G_ControlledByPlayer(ent) == qfalse) &&
		(Q_stricmp(level.mapname, "cairn_bay") == 0))
	{
		// AI Luke is unkillable on cairn_bay when Outcast mode is active
		NPC->flags |= FL_UNDYING;
	}
	else if (ent->client->NPC_class == CLASS_OBJECT)
	{
		//set some stuff, precache
		NPC->flags |= FL_UNDYING; // Can't Kill
		ent->flags |= FL_SHIELDED; //reflect normal shots
	}
	else if (ent->client->NPC_class == CLASS_MANDO)
	{
#else
	if (ent->client->NPC_class == CLASS_BOBAFETT)
	{
		//set some stuff, precache
		Boba_Precache();
#endif
		//set some stuff, precache
		ent->client->ps.SHR_forcePowersKnown |= 1 << FP_LEVITATION;
		ent->client->ps.SHR_forcePowerLevel[FP_LEVITATION] = FORCE_LEVEL_3;
		ent->client->ps.SHR_forcePower = 100;
#ifdef SP_GAME
		ent->NPC->scriptFlags |= SCF_NAV_CAN_FLY | SCF_FLY_WITH_JET | SCF_NAV_CAN_JUMP;
		ent->flags |= FL_DINDJARIN; //low-level shots bounce off, no knockback
		ent->flags |= FL_SABERDAMAGE_RESIST; //Partially resistant to sabers

		ent->behaviorSet[BSET_FLEE] = nullptr;
	}
	else if (ent->client->NPC_class == CLASS_SHADOWTROOPER)
	{
		if (Q_stricmpn("shadowtrooper", ent->NPC_type, 13) == 0 || Q_stricmpn("ShadowTrooper2", ent->NPC_type, 13) == 0)
		{
			if (g_spskill->integer >= 1)
			{
				ent->flags |= FL_DINDJARIN; //low-level shots bounce off, no knockback
				ent->flags |= FL_SABERDAMAGE_RESIST; //Partially resistant to sabers
			}
#else
		ent->NPC->scriptFlags |= SCF_NO_GROUPS;
		if (!NPC_UseSPParms())
		{
			ent->NPC->scriptFlags |= SCF_ALT_FIRE; // (2026-12-22: a mission: as SP, his own AI)
#endif
		}
	}
	else if (ent->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		//set some stuff, precache
		ent->client->ps.SHR_forcePowersKnown |= 1 << FP_LEVITATION;
		ent->client->ps.SHR_forcePowerLevel[FP_LEVITATION] = FORCE_LEVEL_3;
		ent->client->ps.SHR_forcePower = 100;
#ifdef SP_GAME
		ent->NPC->scriptFlags |= SCF_NAV_CAN_FLY | SCF_FLY_WITH_JET | SCF_NAV_CAN_JUMP; //no groups, no combat points!
		if (Q_stricmp("rockettrooper2Officer", ent->NPC_type) == 0)
		{
			//start in the air, use spotlight
			//ent->NPC->scriptFlags |= SCF_NO_GROUPS;
			ent->NPC->scriptFlags &= ~SCF_FLY_WITH_JET;
			RT_FlyStart(ent);
			NPC_SetMoveGoal(ent, ent->currentOrigin, 16, qfalse, -1, nullptr);
			VectorCopy(ent->currentOrigin, ent->pos1);
		}
		if (ent->spawnflags & 2)
		{
			//spotlight
			ent->client->ps.eFlags |= EF_SPOTLIGHT;
		}
	}
	else if (ent->client->NPC_class == CLASS_SABER_DROID)
	{
		ent->flags |= FL_NO_KNOCKBACK;
	}
	else if (ent->client->NPC_class == CLASS_SABOTEUR)
	{
		//can cloak
		ent->NPC->aiFlags |= NPCAI_SHIELDS; //give them the ability to cloak
		if (ent->spawnflags & 16)
		{
			//start cloaked
			Saboteur_Cloak(ent);
		}
	}
	else if (ent->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		ent->client->ps.stats[STAT_ARMOR] = 250; // start with full armor
		if (ent->s.weapon == WP_BLASTER)
		{
			ent->NPC->scriptFlags |= SCF_ALT_FIRE;
		}
		ent->flags |= FL_NO_KNOCKBACK;
	}
	else if (ent->client->NPC_class == CLASS_DROIDEKA)
	{
		if (ent->s.weapon == WP_DROIDEKA && droideka_npc(ent))
		{
			ent->NPC->scriptFlags |= SCF_ALT_FIRE;
		}
		ent->client->ps.stats[STAT_ARMOR] = 250; // start with full armor
		ent->flags |= FL_NO_KNOCKBACK;//low-level shots bounce off, no knockback
		ent->NPC->scriptFlags = SCF_CHASE_ENEMIES | SCF_LOOK_FOR_ENEMIES | SCF_DONT_FLEE;
	}
	else if (ent->client->NPC_class == CLASS_SBD)
	{
		ent->client->ps.stats[STAT_ARMOR] = 250; // start with full armor
		ent->flags |= FL_DINDJARIN; //low-level shots bounce off, no knockback
		ent->NPC->scriptFlags = SCF_CHASE_ENEMIES | SCF_LOOK_FOR_ENEMIES;
		ent->NPC->scriptFlags |= SCF_DONT_FLEE;
	}
	if (Q_stricmp("md_dindjarin", ent->NPC_type) == 0
		|| Q_stricmp("dindjarin", ent->NPC_type) == 0
		/*|| Q_stricmp("boba_fettclass", ent->NPC_type) == 0*/)
	{
		ent->flags |= FL_DINDJARIN; //low-level shots bounce off, no knockback
		ent->flags |= FL_SABERDAMAGE_RESIST; //Partially resistant to sabers
	}

	if (ent->spawnflags & 4096)
	{
		ent->NPC->scriptFlags |= SCF_NO_GROUPS; //don't use combat points or group AI
	}

	if (Q_stricmp("DKothos", ent->NPC_type) == 0
		|| Q_stricmp("VKothos", ent->NPC_type) == 0)
	{
		ent->NPC->scriptFlags |= SCF_DONT_FIRE;
		ent->NPC->aiFlags |= NPCAI_HEAL_ROSH;
		ent->count = 100;
	}
	else if (Q_stricmp("rosh_dark", ent->NPC_type) == 0)
	{
		ent->NPC->aiFlags |= NPCAI_ROSH;
#else
		ent->NPC->scriptFlags |= SCF_NAV_CAN_FLY | SCF_NAV_CAN_JUMP;
		if (!Q_stricmp("rockettrooper2Officer", ent->NPC_type))
		{
			//start in the air
			RT_FlyStart(ent);
			NPC_SetMoveGoal(ent, ent->client->ps.origin, 16, qfalse, -1, NULL);
			VectorCopy(ent->client->ps.origin, ent->pos1);
		}
	}
	if (ent->s.NPC_class == CLASS_VEHICLE && ent->m_pVehicle)
	{
		ent->s.g2radius = 255; //MAX for this value, was (ent->r.maxs[2]-ent->r.mins[2]), which is 272 or something

		if (ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
		{
			ent->mass = 2000; //???
			ent->flags |= FL_SHIELDED | FL_NO_KNOCKBACK;
			ent->pain = NPC_ATST_Pain;
		}
		//turn the damn hatch cover on and LEAVE it on
		trap->G2API_SetSurfaceOnOff(ent->ghoul2, "head_hatchcover", 0/*TURN_ON*/);
	}
	if (!Q_stricmp("wampa", ent->NPC_type))
	{
		//FIXME: extern this into NPC.cfg?
		Wampa_SetBolts(ent);
		ent->s.g2radius = 80; //???
		ent->mass = 300; //???
		ent->flags |= FL_NO_KNOCKBACK;
		ent->pain = NPC_Wampa_Pain;
	}
	if (ent->client->NPC_class == CLASS_RANCOR)
	{
		Rancor_SetBolts(ent);
		ent->s.g2radius = 255; //MAX for this value, was (ent->r.maxs[2]-ent->r.mins[2]), which is 272 or something
		ent->mass = 1000; //???
		ent->flags |= FL_NO_KNOCKBACK;
		ent->pain = NPC_Rancor_Pain;
		ent->health *= 4;
		ent->NPC->aiFlags |= NPCAI_NAV_THROUGH_BREAKABLES; // (SP)
		if (Q_stricmp("mutant_rancor", ent->NPC_type) == 0)
		{
			ent->spawnflags |= 1; //just so I know it's a mutant rancor as opposed to a normal one (SP: breath attack, NPC_AI_Rancor.c)
			ent->mass = 2000;
		}
	}
	if (ent->client->NPC_class == CLASS_SAND_CREATURE)
	{
		//???
		ent->clipmask = CONTENTS_SOLID | CONTENTS_MONSTERCLIP; //it can go through others
		ent->r.contents = 0; //can't be hit?
		ent->takedamage = qfalse; //can't be killed
		ent->flags |= FL_NO_KNOCKBACK;
		SandCreature_ClearTimers();
		Rancor_SetBolts(ent); //racc - need for the MP system for getting picked up by monsters.
		// The size its model is drawn with, as SP (256, g_client.cpp; this field holds 255 at most). Without it the
		// model counted as 64 units around its origin on the ground: whoever looked up at the risen creature without the
		// ground under it in view saw no creature - its victim hung in the air alone (the team, 2026-12-08).
		ent->s.g2radius = 255;
#endif
	}

	if (Q_stricmpn(ent->NPC_type, "hazardtrooper", 13) == 0)
	{
		//hazard trooper
		ent->NPC->scriptFlags |= SCF_NO_GROUPS; //don't use combat points or group AI
		ent->flags |= FL_SHIELDED | FL_NO_KNOCKBACK; //low-level shots bounce off, no knockback
	}
#ifdef SP_GAME
	if (!Q_stricmp("Yoda", ent->NPC_type) || !Q_stricmp("Ep1_Yoda", ent->NPC_type) ||
		!Q_stricmp("Ep2_Yoda", ent->NPC_type) || !Q_stricmp("Ep3_Yoda", ent->NPC_type)
		|| !Q_stricmp("t_yoda", ent->NPC_type)
		|| ent->client->NPC_class == CLASS_YODA)
	{
#else
	if (!Q_stricmp("Yoda", ent->NPC_type) || !Q_stricmp("Ep1_Yoda", ent->NPC_type) ||
		!Q_stricmp("Ep2_Yoda", ent->NPC_type) || !Q_stricmp("Ep3_Yoda", ent->NPC_type))
	{
#endif
		//FIXME: extern this into NPC.cfg?
		ent->NPC->scriptFlags |= SCF_NO_FORCE; //force powers don't work on him
		ent->NPC->aiFlags |= NPCAI_BOSS_CHARACTER; // (SJE boss: NPC_IsSJEBoss)
	}
#ifdef SP_GAME
	if (!Q_stricmp("emperor", ent->NPC_type)
		|| !Q_stricmp("cultist_grip", ent->NPC_type)
		|| !Q_stricmp("cultist_drain", ent->NPC_type)
		|| !Q_stricmp("cultist_lightning", ent->NPC_type)
		|| !Q_stricmp("cultist_destroyer", ent->NPC_type))
	{
#else
	if (!Q_stricmp("emperor", ent->NPC_type)
		|| !Q_stricmp("cultist_grip", ent->NPC_type)
		|| !Q_stricmp("cultist_drain", ent->NPC_type)
		|| !Q_stricmp("cultist_destroyer", ent->NPC_type)
		|| !Q_stricmp("cultist_lightning", ent->NPC_type))
	{
#endif
		//FIXME: extern this into NPC.cfg?
		ent->NPC->scriptFlags |= SCF_DONT_FIRE; //so he uses only force powers
	}
#ifdef SP_GAME
	if (!Q_stricmp("Valkorion", ent->NPC_type) ||
		!Q_stricmp("Ep7_Snoke", ent->NPC_type) ||
		!Q_stricmp("Ep8_Snoke", ent->NPC_type) ||
		!Q_stricmp("Emperor_Palpatine", ent->NPC_type))
	{
		ent->NPC->scriptFlags |= SCF_DONT_FIRE | SCF_NO_FORCE;
		ent->flags |= FL_SHIELDED;
		ent->NPC->aiFlags |= NPCAI_BOSS_CHARACTER;
	}
	if (!Q_stricmp("Captain_Phasma", ent->NPC_type))
	{
		ent->NPC->scriptFlags |= SCF_ALT_FIRE;
		ent->flags |= FL_SHIELDED;
	}
	if (!Q_stricmp("ShadowTrooper", ent->NPC_type) ||
		!Q_stricmp("ShadowTrooper2", ent->NPC_type) ||
		!Q_stricmp("ShadowTrooperclass", ent->NPC_type))
	{
		ent->flags |= FL_SHIELDED;
	}
	if (!Q_stricmp("Rax", ent->NPC_type))
	{
		ent->NPC->scriptFlags |= SCF_DONT_FLEE;
#else
	if (ent->NPC->aiFlags2 & NPCAI2_FORCE_USER)
	{
		ent->NPC->scriptFlags |= SCF_NO_FORCE | SCF_DONT_FIRE;
#endif
	}
	if (!Q_stricmp("cultist_destroyer", ent->NPC_type))
	{
		ent->splashDamage = 1000;
		ent->splashRadius = 384;
#ifdef SP_GAME
		ent->fxID = G_EffectIndex("explosions/droidexplosion1");
#endif
		//ent->fxID = G_EffectIndex("explosions/droidexplosion1");
		ent->NPC->scriptFlags |= SCF_DONT_FLEE | SCF_IGNORE_ALERTS;
		ent->NPC->ignorePain = qtrue;
	}
#ifdef SP_GAME
	// Q_stricmp is 0 on a match: without "== 0" this chain was true for every NPC, so all of them
	// had heavy melee (4x punch damage + dismemberment)
	if (Q_stricmp("chewie", ent->NPC_type) == 0 ||
		Q_stricmp("chewie2", ent->NPC_type) == 0 ||
		Q_stricmp("chewie_cin", ent->NPC_type) == 0 ||
		Q_stricmp("chewieclass", ent->NPC_type) == 0
		|| ent->client->NPC_class == CLASS_WOOKIE
		|| ent->client->NPC_class == CLASS_GRAN
		|| ent->client->NPC_class == CLASS_TRANDOSHAN)
	{
		//in case chewie ever loses his gun...
		ent->NPC->aiFlags |= NPCAI_HEAVY_MELEE;
	}
	//==================
	if (ent->client->ps.saber[0].type != SABER_NONE
		&& (!(ent->NPC->aiFlags & NPCAI_MATCHPLAYERWEAPON) || !ent->weaponModel[0]))
	{
		//if I'm equipped with a saber, initialize it (them)
		ent->client->ps.SaberDeactivate();
		ent->client->ps.SetSaberLength(0);
		wp_saber_init_blade_data(ent);
#else
	if (ent->client->NPC_class == CLASS_BOBAFETT)
	{
		Boba_SetBolts(ent);
	}
	//==================
	if (ent->client->ps.weapon == WP_SABER)
	{
		//if I'm equipped with a saber, initialize it (them)
		wp_saber_init_blade_data(ent);
		ent->client->ps.saberHolstered = 2;
		Jedi_ClearTimers(ent);
#endif
		ent->client->ps.SHR_blockPoints = BLOCK_POINTS_MAX;
#ifdef SP_GAME
		if (ent->client->ps.weapon == WP_SABER)
		{
			//this is our current weapon, add the models now
			WP_SaberAddG2SaberModels(ent);
			G_RemoveHolsterModels(ent);
		}
		jedi_clear_timers(ent);
#endif
	}
	if (ent->client->ps.SHR_forcePowersKnown != 0)
	{
#ifdef SP_GAME
		WP_InitForcePowers(ent);
		if (ent->client->ps.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0)
		{
			ent->NPC->scriptFlags |= SCF_NAV_CAN_JUMP; // anyone who has any force jump can jump
		}
	}
#else
		// (2026-12-21) WP_InitForcePowers puts the session's saber level (a player's) over the style of his NPC file
		const int file_style = ent->client->ps.fd.saberAnimLevel;

		WP_InitForcePowers(ent);
		WP_SpawnInitForcePowers(ent); //rww
		ent->client->ps.fd.saberAnimLevel = file_style;
	}
	//allocate the NPC's skills based on their weapon selection
	if (ent->client->ps.weapon == WP_BLASTER)
	{
		ent->client->skillLevel[SK_BLASTER] = FORCE_LEVEL_3;
	}
	if (ent->client->ps.weapon == WP_BOWCASTER)
	{
		ent->client->skillLevel[SK_BOWCASTER] = FORCE_LEVEL_3;
	}
	if (ent->client->ps.weapon == WP_ROCKET_LAUNCHER)
	{
		ent->client->skillLevel[SK_ROCKET] = FORCE_LEVEL_3;
	}
	if (ent->client->ps.weapon == WP_THERMAL)
	{
		ent->client->skillLevel[SK_THERMAL] = FORCE_LEVEL_3;
		ent->client->skillLevel[SK_CRYOBAN] = FORCE_LEVEL_3;
	}
	if (ent->client->ps.weapon == WP_BRYAR_PISTOL || ent->client->ps.weapon == WP_BRYAR_OLD)
	{
		// (2026-12-22) one pistol, as SP: at 3 every officer drew a second one (bg_pmove.c). Two: NPC_TwoPistols
		ent->client->skillLevel[SK_PISTOL] = FORCE_LEVEL_2;
	}
	if (NPC_TwoPistols(ent))
	{
		ent->client->skillLevel[SK_PISTOL] = FORCE_LEVEL_3;
		if (ent->client->ps.weapon == WP_BRYAR_PISTOL)
		{
			ent->client->ps.eFlags |= EF3_DUAL_WEAPONS;
		}
	}
	if (ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] > 0)
	{
		//just bump all the NPC's other saber styles to their saber offense skill level
		for (int count = SK_BLUESTYLE; count <= SK_STAFFSTYLE; count++)
		{
			ent->client->skillLevel[count] = ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE];
		}
	}
	//determine DodgeMax since NPCs kick out of InitForcePowers early.
	DetermineDodgeMax(ent);
#endif
	if (ent->client->NPC_class == CLASS_HOWLER)
	{
		Howler_ClearTimers(ent);
		ent->NPC->scriptFlags |= SCF_NO_FALLTODEATH;
		ent->flags |= FL_NO_IMPACT_DMG;
		ent->NPC->scriptFlags |= SCF_NAV_CAN_JUMP; // These jokers can jump
	}
#ifndef SP_GAME
	// Missions, as SP: "anyone who has any force jump can jump", and the jetpack classes - he uses the map's jump links
	// (NPC_JumpRoute_Direction, NPC_move.c). Free play: only the howlers and rocket troopers, as before. (2026-12-22)
	if (level.gametype == GT_SINGLE_PLAYER
		&& (ent->client->ps.fd.forcePowersKnown && ent->client->ps.fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0
			|| ent->client->NPC_class == CLASS_BOBAFETT || ent->client->NPC_class == CLASS_MANDO
			|| ent->client->NPC_class == CLASS_JANGO || ent->client->NPC_class == CLASS_JANGODUAL))
	{
		ent->NPC->scriptFlags |= SCF_NAV_CAN_JUMP;
	}
#endif
	// (Desann, Tavion, Luke, Kyle, tavion_scepter, alora_dual: SJE bosses, see NPC_IsSJEBoss)
	if (ent->client->NPC_class == CLASS_DESANN
		|| ent->client->NPC_class == CLASS_VADER
		|| ent->client->NPC_class == CLASS_SITHLORD
		|| ent->client->NPC_class == CLASS_ALORA
		|| ent->client->NPC_class == CLASS_TAVION
		|| ent->client->NPC_class == CLASS_LUKE
		|| ent->client->NPC_class == CLASS_KYLE
		|| ent->client->NPC_class == CLASS_REBORN
		|| Q_stricmp("tavion_scepter", ent->NPC_type) == 0
		|| Q_stricmp("alora_dual", ent->NPC_type) == 0)
	{
		//boss character flag set
		ent->NPC->aiFlags |= NPCAI_BOSS_CHARACTER;
	}
	else if (Q_stricmp("alora", ent->NPC_type) == 0
		|| Q_stricmp("rosh_dark", ent->NPC_type) == 0)
	{
		//sub-boss character flag set
		ent->NPC->aiFlags |= NPCAI_SUBBOSS_CHARACTER;
	}
#ifdef SP_GAME
	if (ent->client->NPC_class == CLASS_TUSKEN)
	{
		if (g_spskill->integer > 1)
		{
			//on hard, tusken raiders are faster than you
			ent->NPC->stats.runSpeed = 280;
			ent->NPC->stats.walkSpeed = 65;
		}
	}
#else
	if (ent->client->NPC_class == CLASS_SABER_DROID)
	{
		ent->flags |= FL_NO_KNOCKBACK;
	}
	else if (ent->client->NPC_class == CLASS_SABOTEUR)
	{
		//can cloak
		ent->NPC->aiFlags |= NPCAI_SHIELDS; //give them the ability to cloak
		if (ent->spawnflags & 16)
		{
			//start cloaked
			Saboteur_Cloak(ent);
		}
	}
	else if (ent->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		ent->client->ps.stats[STAT_ARMOR] = 250; // start with full armor
		if (ent->s.weapon == WP_BLASTER)
		{
			ent->NPC->scriptFlags |= SCF_ALT_FIRE;
		}
		ent->flags |= FL_NO_KNOCKBACK;
	}
	else if (ent->client->NPC_class == CLASS_SBD)
	{
		ent->client->ps.stats[STAT_ARMOR] = 250; // start with full armor
		ent->flags |= FL_NO_KNOCKBACK;
		ent->NPC->scriptFlags = SCF_CHASE_ENEMIES | SCF_LOOK_FOR_ENEMIES;
		ent->NPC->scriptFlags |= SCF_DONT_FLEE;
	}
	else if (ent->client->NPC_class == CLASS_DROIDEKA)
	{
		ent->client->ps.stats[STAT_ARMOR] = 250; // start with full armor
		ent->flags |= FL_NO_KNOCKBACK;
		ent->NPC->scriptFlags = SCF_CHASE_ENEMIES | SCF_LOOK_FOR_ENEMIES;
		ent->NPC->scriptFlags |= SCF_DONT_FLEE;
	}
	//rosh boss special flags
	if (Q_stricmp("DKothos", ent->NPC_type) == 0
		|| Q_stricmp("VKothos", ent->NPC_type) == 0)
	{
		//flags for the force healer dudes.
		ent->NPC->scriptFlags |= SCF_DONT_FIRE;
		ent->NPC->aiFlags |= NPCAI_HEAL_ROSH;
		ent->count = 100;
	}
	else if (Q_stricmp("rosh_dark", ent->NPC_type) == 0)
	{
		//boss flag for Rosh
		ent->NPC->aiFlags |= NPCAI_ROSH;
	}
	if (ent->client->NPC_class == CLASS_SEEKER)
	{
		ent->NPC->defaultBehavior = BS_DEFAULT;
		ent->client->ps.gravity = 0;
		ent->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
		ent->client->ps.eFlags2 |= EF2_FLYING;
		if (ent->client->leader //has leader
			&& ent->client->leader->client //leader is a client
			&& ent->client->leader->client->remote == ent) //has us as their remote.
		{
			//player's seeker item
			ent->count = -1;
		}
		else
		{
			//normal NPC seeker
			ent->count = 30; // SEEKER shot ammo count
		}
	}
	if (ent->client->NPC_class == CLASS_GONK)
	{
		// I guess we generically make them player usable
		ent->r.svFlags |= SVF_PLAYER_USABLE;
	}

	//***I'm not sure whether I should leave this as a TEAM_ switch, I think NPC_class may be more appropriate - dmv
	const int ownAltFire = ent->NPC->scriptFlags & SCF_ALT_FIRE; // (his class's, set above)
#endif
	//***I'm not sure whether I should leave this as a TEAM_ switch, I think NPC_class may be more appropriate - dmv
	switch (ent->client->playerTeam)
	{
#ifdef SP_GAME
	case TEAM_PLAYER:
#else
	case NPCTEAM_PLAYER:
	{
#endif
		if (ent->client->NPC_class == CLASS_SEEKER)
		{
			ent->NPC->defaultBehavior = BS_DEFAULT;
			ent->client->ps.gravity = 0;
#ifdef SP_GAME
			ent->svFlags |= SVF_CUSTOM_GRAVITY;
#else
			ent->client->ps.eFlags2 |= EF2_FLYING;
#endif
			ent->client->moveType = MT_FLYSWIM;
			ent->count = 30; // SEEKER shot ammo count
			return;
		}
#ifdef SP_GAME
		if (ent->client->NPC_class == CLASS_JEDI
			|| ent->client->NPC_class == CLASS_KYLE
			|| ent->client->NPC_class == CLASS_LUKE
			|| ent->client->NPC_class == CLASS_YODA)
		{
			//good jedi
			ent->client->enemyTeam = TEAM_ENEMY;
#else
		if (ent->client->NPC_class == CLASS_JEDI
			|| ent->client->NPC_class == CLASS_KYLE
			|| ent->client->NPC_class == CLASS_LUKE)
		{
			//good jedi
			ent->client->enemyTeam = NPCTEAM_ENEMY;
#endif
			if (ent->spawnflags & JSF_AMBUSH)
			{
				//ambusher
				ent->NPC->scriptFlags |= SCF_IGNORE_ALERTS;
#ifdef SP_GAME
				ent->client->noclip = true; //hang
			}
			if (ent->client->ps.weapon != WP_SABER)
			{
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handRBolt,
					0);
			}
		}
		else
		{
			if (ent->client->ps.weapon != WP_NONE
				&& ent->client->ps.weapon != WP_SABER //sabers done above
				&& (!(ent->NPC->aiFlags & NPCAI_MATCHPLAYERWEAPON) || !ent->weaponModel[0]))
				//they do this themselves
			{
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handRBolt,
					0);
				wp_saber_add_holstered_g2_saber_models(ent);
			}
#else
				ent->client->noclip = qtrue; //hang
			}
		}
		else
		{
#endif
			switch (ent->client->ps.weapon)
			{
			case WP_BRYAR_PISTOL: //FIXME: new weapon: imp blaster pistol
#ifdef SP_GAME
			case WP_SBD_PISTOL:
			case WP_BLASTER_PISTOL:
#endif
			case WP_DISRUPTOR:
			case WP_BOWCASTER:
			case WP_REPEATER:
#ifdef SP_GAME
			case WP_Z6_ROTARY_CANNON:
#endif
			case WP_DEMP2:
			case WP_FLECHETTE:
			case WP_ROCKET_LAUNCHER:
#ifdef SP_GAME
			case WP_CONCUSSION:
				NPCInfo->scriptFlags |= SCF_PILOT;
				break;
			default:
				break;

			case WP_DROIDEKA:
				if (ent->client->NPC_class == CLASS_DROIDEKA
					&& (!(ent->NPC->aiFlags & NPCAI_MATCHPLAYERWEAPON) || !ent->weaponModel[0]))
					//they do this themselves
				{
					//dual blaster pistols, so add the left-hand one, too
					G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handLBolt, 1);
				}
				break;
#else
			default:
				break;
#endif
			case WP_THERMAL:
			case WP_BLASTER:
				ST_ClearTimers(ent);
				if (ent->NPC->rank >= RANK_LT || ent->client->ps.weapon == WP_THERMAL)
				{
					//officers, grenade-throwers use alt-fire
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
#ifdef SP_GAME
				NPCInfo->scriptFlags |= SCF_PILOT;
				break;
			}
			if (ent->client->NPC_class == CLASS_DROIDEKA)
			{
				//starts with armor
				npc_droideka_init(ent);
			}
#else
				break;
			}
#endif
			if (!Q_stricmp("galak_mech", ent->NPC_type))
			{
				//starts with armor
				NPC_GalakMech_Init(ent);
#ifndef SP_GAME
				bubble_shield_update();
			}
#endif
			}
		}
	// (2026-12-22) SP asks for CLASS_PLAYER here. MP asked for CLASS_KYLE, so an ally of that class without the CINEMATIC
	// flag never followed anybody and never fought: he stood in the middle of the battle until he was dead
		if (ent->client->NPC_class == CLASS_PLAYER || ent->client->NPC_class == CLASS_VEHICLE || ent->spawnflags &
			SFB_CINEMATIC)
		{
			ent->NPC->defaultBehavior = BS_CINEMATIC;
		}
#ifdef SP_GAME
		else
		{
			if (g_noAutoFollow->integer)
			{
#else
	else if (g_noAutoFollow.integer)
	{
#endif
		// (2026-12-15) SP's switch: the ally follows nobody, it stands guard
				ent->NPC->defaultBehavior = BS_STAND_GUARD;
				ent->client->leader = NULL;
			}
			else
			{
				ent->NPC->defaultBehavior = BS_FOLLOW_LEADER;
#ifdef SP_GAME
				ent->client->leader = &g_entities[0]; //player
			}
		}
		break;

	case TEAM_NEUTRAL:
#else
		ent->client->leader = NPC_SpawnLeader(ent); //player
	}
	break;

	case NPCTEAM_NEUTRAL:
#endif

		if (Q_stricmp(ent->NPC_type, "gonk") == 0)
		{
			// I guess we generically make them player usable
			ent->SHR_svFlags |= SVF_PLAYER_USABLE;

			// Not even sure if we want to give different levels of batteries?  ...Or even that these are the values we'd want to use.
#ifdef SP_GAME
			switch (g_spskill->integer)
			{
#else
			switch (g_npcspskill.integer)
			{
#endif
			case 0: //	EASY
				ent->client->ps.batteryCharge = MAX_BATTERIES * 0.8f;
				break;
			case 1: //	MEDIUM
				ent->client->ps.batteryCharge = MAX_BATTERIES * 0.75f;
				break;
			default:
			case 2: //	HARD
				ent->client->ps.batteryCharge = MAX_BATTERIES * 0.5f;
				break;
			}
		}
		break;

#ifdef SP_GAME
	case TEAM_ENEMY:
#else
	case NPCTEAM_ENEMY:
#endif
	{
		ent->NPC->defaultBehavior = BS_DEFAULT;

		if (ent->client->NPC_class == CLASS_SHADOWTROOPER && Q_stricmpn("shadowtrooper", ent->NPC_type, 13) == 0)
		{
			if (!PM_SaberInAttack(ent->client->ps.saberMove))
			{
				Jedi_Cloak(ent);
			}
		}
		if (ent->client->NPC_class == CLASS_TAVION ||
			ent->client->NPC_class == CLASS_ALORA ||
			ent->client->NPC_class == CLASS_SBD ||
			ent->client->NPC_class == CLASS_REBORN && ent->client->ps.weapon == WP_SABER ||
			ent->client->NPC_class == CLASS_DESANN ||
			ent->client->NPC_class == CLASS_SITHLORD ||
			ent->client->NPC_class == CLASS_VADER ||
			ent->client->NPC_class == CLASS_SHADOWTROOPER)
		{
#ifdef SP_GAME
			ent->client->enemyTeam = TEAM_PLAYER;
			NPCInfo->scriptFlags |= SCF_PILOT;
#else
			ent->client->enemyTeam = NPCTEAM_PLAYER;
#endif

			if (ent->spawnflags & JSF_AMBUSH)
			{
				//ambusher
				ent->NPC->scriptFlags |= SCF_IGNORE_ALERTS;
#ifdef SP_GAME
				ent->client->noclip = true; //hang
			}
			if (ent->client->ps.weapon != WP_SABER)
			{
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handRBolt,
					0);
#else
				ent->client->noclip = qtrue; //hang
#endif
			}
		}
		else if (ent->client->NPC_class == CLASS_PROBE ||
			ent->client->NPC_class == CLASS_REMOTE ||
			ent->client->NPC_class == CLASS_GLIDER ||
			ent->client->NPC_class == CLASS_INTERROGATOR ||
			ent->client->NPC_class == CLASS_SENTRY)
		{
			ent->NPC->defaultBehavior = BS_DEFAULT;
			ent->client->ps.gravity = 0;
#ifdef SP_GAME
			ent->svFlags |= SVF_CUSTOM_GRAVITY;
			ent->client->moveType = MT_FLYSWIM;
		}
		else
		{
			if (ent->client->ps.weapon != WP_NONE
				&& ent->client->ps.weapon != WP_SABER //sabers done above
				&& (!(ent->NPC->aiFlags & NPCAI_MATCHPLAYERWEAPON) || !ent->weaponModel[0]))
				//they do this themselves
			{
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handRBolt,
					0);
				wp_saber_add_holstered_g2_saber_models(ent);
			}
#else
			ent->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
			ent->client->ps.eFlags2 |= EF2_FLYING;
		}
		else
		{
#endif
			switch (ent->client->ps.weapon)
			{
			case WP_BRYAR_PISTOL:
#ifdef SP_GAME
				NPCInfo->scriptFlags |= SCF_PILOT;
				break;
			case WP_SBD_PISTOL:
			case WP_JAWA:
				break;
			case WP_BLASTER_PISTOL:
				NPCInfo->scriptFlags |= SCF_PILOT;
				if (ent->client->NPC_class == CLASS_REBORN
					&& ent->NPC->rank >= RANK_LT_COMM
					&& (!(ent->NPC->aiFlags & NPCAI_MATCHPLAYERWEAPON) || !ent->weaponModel[0]))
					//they do this themselves
				{
					//dual blaster pistols, so add the left-hand one, too
					G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl,
						ent->handLBolt, 1);
				}
				break;
			case WP_DROIDEKA:
				if (ent->client->NPC_class == CLASS_DROIDEKA
					&& (!(ent->NPC->aiFlags & NPCAI_MATCHPLAYERWEAPON) || !ent->weaponModel[0]))
					//they do this themselves
				{
					//dual blaster pistols, so add the left-hand one, too
					G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handLBolt, 1);
				}
				break;
			case WP_DISRUPTOR:
				NPCInfo->scriptFlags |= SCF_PILOT;
				/*if (!Q_stricmp("saboteursniper", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}*/
				break;
			case WP_BOWCASTER:
				NPCInfo->scriptFlags |= SCF_PILOT;
				/*if (!Q_stricmp("human_merc_bow", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}*/
				break;
			case WP_REPEATER:
				NPCInfo->scriptFlags |= SCF_PILOT;
#else
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				if (!Q_stricmp("Imperial", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				if (!Q_stricmp("StormPilot", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				break;
			case WP_DISRUPTOR:
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				if (!Q_stricmp("saboteursniper", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				break;
			case WP_BOWCASTER:
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				if (!Q_stricmp("human_merc_bow", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				break;
			case WP_REPEATER:
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				if (!Q_stricmp("human_merc_rep", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
#endif
				/*if (!Q_stricmp("human_merc_rep", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}*/
				if (!Q_stricmp("StormTrooper_red", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				break;
			case WP_DEMP2:
#ifdef SP_GAME
				NPCInfo->scriptFlags |= SCF_PILOT;
				break;
			case WP_FLECHETTE:
				NPCInfo->scriptFlags |= SCF_PILOT;
#else
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				break;
			case WP_FLECHETTE:
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				//shotgunner
				if (!Q_stricmp("stofficeralt", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				if (!Q_stricmp("STOfficer", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				if (!Q_stricmp("STOfficer2", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				if (!Q_stricmp("human_merc_flc", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
#endif
				/*if (!Q_stricmp("stofficeralt", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				if (!Q_stricmp("human_merc_flc", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}*/
				if (!Q_stricmp("StormTrooper_blue", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				break;
			case WP_ROCKET_LAUNCHER:
#ifdef SP_GAME
				break;
			case WP_CONCUSSION:
				NPCInfo->scriptFlags |= SCF_PILOT;
				/*if (!Q_stricmp("human_merc_cnc", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}*/
				break;
			case WP_THERMAL:
				NPCInfo->scriptFlags |= SCF_PILOT;
				break;
			case WP_MELEE:
				NPCInfo->scriptFlags |= SCF_PILOT;
				break;
			case WP_NOGHRI_STICK:
				break;
			default:
			case WP_BLASTER:
				NPCInfo->scriptFlags |= SCF_PILOT;
				ST_ClearTimers(ent);
				break;
			}
			if (ent->client->NPC_class == CLASS_DROIDEKA)
			{
				//starts with armor
				npc_droideka_init(ent);
#else
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				break;
			case WP_CONCUSSION:
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				if (!Q_stricmp("human_merc_cnc", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				break;
			case WP_THERMAL:
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				break;
			case WP_STUN_BATON:
				break;
			default:
			case WP_BLASTER:
				NPCS.NPCInfo->scriptFlags |= SCF_PILOT;
				ST_ClearTimers(ent);
				if (ent->NPC->rank >= RANK_COMMANDER)
				{
					//commanders use alt-fire
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				if (ent->client->NPC_class == CLASS_IMPERIAL)
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				if (ent->client->NPC_class == CLASS_RODIAN)
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				if (!Q_stricmp("human_merc", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				if (!Q_stricmp("rodian2", ent->NPC_type))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
				break;
			}
			if (NPC_UseSPParms())
			{
				// (2026-12-22) in a mission the second fire is for whom SP gives it to. The names above are for the other
				// games: a mission's imperials stunned the player with every shot of their pistols, SP's never do
				ent->NPC->scriptFlags = ent->NPC->scriptFlags & ~SCF_ALT_FIRE | ownAltFire;
				if (NPC_SPAltFire(ent))
				{
					ent->NPC->scriptFlags |= SCF_ALT_FIRE;
				}
#endif
			}
			if (!Q_stricmp("galak_mech", ent->NPC_type))
			{
				//starts with armor
				NPC_GalakMech_Init(ent);
#ifndef SP_GAME
				bubble_shield_update();
#endif
			}
		}
	}
	break;

	default:
		ent->NPC->defaultBehavior = BS_DEFAULT;
#ifdef SP_GAME
		if (ent->client->ps.weapon != WP_NONE
			&& ent->client->ps.weapon != WP_MELEE
			&& ent->client->ps.weapon != WP_SABER //sabers done above
			&& (!(ent->NPC->aiFlags & NPCAI_MATCHPLAYERWEAPON) || !ent->weaponModel[0])) //they do this themselves
		{
			G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handRBolt, 0);
			wp_saber_add_holstered_g2_saber_models(ent);
		}
#endif
		break;
	}

	if (ent->client->NPC_class == CLASS_ATST || ent->client->NPC_class == CLASS_MARK1)
		// chris/steve/kevin requested that the mark1 be shielded also
	{
		ent->flags |= FL_SHIELDED | FL_NO_KNOCKBACK;
	}

#ifndef SP_GAME
	// (DH 2026-11-03: SP NPC_spawn.cpp NPC_SetMiscDefaultData - the per-NPC flags MP's combat code reads)
	if (ent->client->NPC_class == CLASS_BOBAFETT)
	{
		if (level.gametype == GT_SINGLE_PLAYER)
		{
			ent->flags |= FL_UNDYING; // Missions: he can't be killed - he flees and comes back, his scripts end the fight (SP)
		}
		if (!Q_stricmp("boba_fett", ent->NPC_type))
		{
			ent->flags |= FL_BOBAFETT; //low-level shots bounce off, no knockback
		}
	}
	else if (ent->client->NPC_class == CLASS_JANGO || ent->client->NPC_class == CLASS_JANGODUAL
		|| ent->client->NPC_class == CLASS_MANDO)
	{
		ent->behaviorSet[BSET_FLEE] = NULL;
		ent->flags |= FL_SABERDAMAGE_RESIST; //Partially resistant to sabers
	}
	if (ent->NPC->aiFlags2 & NPCAI2_BESKAR)
	{
		ent->flags |= FL_DINDJARIN | FL_SABERDAMAGE_RESIST;
	}
	if (!Q_stricmp("Ep7_Snoke", ent->NPC_type) || !Q_stricmp("Ep8_Snoke", ent->NPC_type)
		|| !Q_stricmp("Emperor_Palpatine", ent->NPC_type))
	{
		ent->NPC->scriptFlags |= SCF_DONT_FIRE | SCF_NO_FORCE;
		ent->flags |= FL_SHIELDED;
	}
	if (!Q_stricmp("Captain_Phasma", ent->NPC_type))
	{
		ent->flags |= FL_SHIELDED;
	}
	if (ent->client->NPC_class == CLASS_TUSKEN && g_npcspskill.integer > 1)
	{
		ent->NPC->stats.runSpeed = 280;
		ent->NPC->stats.walkSpeed = 65;
	}
#endif

	// Set CAN FLY Flag for Navigation On The Following Classes
	//----------------------------------------------------------
	if (ent->client->NPC_class == CLASS_PROBE ||
		ent->client->NPC_class == CLASS_REMOTE ||
		ent->client->NPC_class == CLASS_SEEKER ||
		ent->client->NPC_class == CLASS_SENTRY ||
		ent->client->NPC_class == CLASS_GLIDER ||
		ent->client->NPC_class == CLASS_IMPWORKER ||
		ent->client->NPC_class == CLASS_BOBAFETT ||
		ent->client->NPC_class == CLASS_MANDO ||
		ent->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		ent->NPC->scriptFlags |= SCF_NAV_CAN_FLY;
	}

#ifdef SP_GAME
	if (ent->client->NPC_class == CLASS_VEHICLE)
	{
		Vehicle_Register(ent);
	}

	if (ent->client->ps.stats[STAT_WEAPONS] & 1 << WP_SCEPTER)
	{
		if (!ent->weaponModel[1])
		{
			//we have the scepter, so put it in our left hand if we don't already have a second weapon
			G_CreateG2AttachedWeaponModel(ent, weaponData[WP_SCEPTER].weaponMdl, ent->handLBolt, 1);
		}
		ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->weaponModel[1]], "*flash");
	}

	if (ent->client->ps.saber[0].type == SABER_SITH_SWORD)
	{
		ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->weaponModel[0]], "*flash");
		G_PlayEffect(G_EffectIndex("scepter/sword.efx"), ent->weaponModel[0], ent->genericBolt1, ent->s.number,
			ent->currentOrigin, qtrue, qtrue);
		//how many times can she recharge?
		ent->count = g_spskill->integer * 2;
		//To make sure she can do it at least once
		if (!Q_stricmp("tavion_ragnos", ent->targetname))
		{
			ent->flags |= FL_UNDYING;
		}
	}

	if (ent->client->ps.weapon == WP_NOGHRI_STICK
		&& ent->weaponModel[0])
	{
		ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->weaponModel[0]], "*flash");
	}

	G_ClassSetDontFlee(ent);
}

/*
-------------------------
NPC_WeaponsForTeam
-------------------------
*/

int NPC_WeaponsForTeam(const team_t team, const int spawnflags, const char* NPC_type)
{
	//*** not sure how to handle this, should I pass in class instead of team and go from there? - dmv
	switch (team)
	{
		// no longer exists

	case TEAM_ENEMY:
		if (Q_stricmp("tavion", NPC_type) == 0 ||
			Q_stricmpn("reborn", NPC_type, 6) == 0 ||
			Q_stricmp("desann", NPC_type) == 0 ||
			Q_stricmpn("shadowtrooper", NPC_type, 13) == 0)
			return 1 << WP_SABER;
		//NOTENOTE: Falls through if not a knife user

		//FIXME: default weapon in npc config?
		if (Q_stricmpn("stofficer", NPC_type, 9) == 0)
		{
			return 1 << WP_TUSKEN_RIFLE;
		}
		if (Q_stricmpn("stofficer2", NPC_type, 9) == 0)
		{
#else
	if (ent->client->NPC_class == CLASS_SEEKER && ent->activator)
	{
		//assume my teams are already set correctly
	}
	else
	{
		//for siege, want "bad" npc's allied with the "bad" team
		if (G_SiegeMissionRules() && ent->s.NPC_class != CLASS_VEHICLE) // SJE (2026-10-16): also Team FFA missions
		{
			if (ent->client->enemyTeam == NPCTEAM_PLAYER)
			{
				ent->client->sess.sessionTeam = SIEGETEAM_TEAM1;
			}
			else if (ent->client->enemyTeam == NPCTEAM_ENEMY)
			{
				ent->client->sess.sessionTeam = SIEGETEAM_TEAM2;
			}
			else
			{
				ent->client->sess.sessionTeam = TEAM_FREE;
			}
		}
	}
	G_ClassSetDontFlee(ent);
}

/*
-------------------------
NPC_WeaponsForTeam
-------------------------
*/

int NPC_WeaponsForTeam(const npcteam_t team, const int spawnflags, const char* NPC_type)
{
	// a Force Projection copy (w_force.c) whose definition has no weapon line: as a rebel it got a blaster (2026-12-22)
	if (NPC_type && !Q_stricmpn(NPC_type, "projection_", 11))
	{
		return 1 << WP_SABER;
	}

	//*** not sure how to handle this, should I pass in class instead of team and go from there? - dmv
	switch (team)
	{
	case (npcteam_t)NPCTEAM_ENEMY:
		if (Q_stricmp("tavion", NPC_type) == 0 ||
			Q_strncmp("reborn", NPC_type, 6) == 0 ||
			Q_stricmp("desann", NPC_type) == 0 ||
			Q_strncmp("shadowtrooper", NPC_type, 13) == 0)
			return 1 << WP_SABER;

		if (Q_strncmp("stofficer", NPC_type, 9) == 0)
		{
			return 1 << WP_FLECHETTE;
		}
		if (Q_strncmp("stofficer2", NPC_type, 9) == 0)
		{
#endif
			return 1 << WP_FLECHETTE;
		}
		if (Q_stricmp("stcommander", NPC_type) == 0)
		{
			return 1 << WP_REPEATER;
		}
		if (Q_stricmp("swamptrooper", NPC_type) == 0)
		{
			return 1 << WP_FLECHETTE;
		}
		if (Q_stricmp("swamptrooper2", NPC_type) == 0)
		{
			return 1 << WP_REPEATER;
		}
		if (Q_stricmp("rockettrooper", NPC_type) == 0)
		{
			return 1 << WP_ROCKET_LAUNCHER;
		}
#ifdef SP_GAME
		if (Q_stricmpn("shadowtrooper", NPC_type, 13) == 0)
		{
#else
		if (Q_strncmp("shadowtrooper", NPC_type, 13) == 0)
		{
#endif
			return 1 << WP_SABER; //|( 1 << WP_RAPID_CONCUSSION)?
		}
		if (Q_stricmp("imperial", NPC_type) == 0)
		{
#ifdef SP_GAME
			return 1 << WP_BLASTER_PISTOL;
		}
		if (Q_stricmpn("impworker", NPC_type, 9) == 0)
		{
			return 1 << WP_BLASTER_PISTOL;
#else
			return 1 << WP_BRYAR_PISTOL;
		}
		if (Q_strncmp("impworker", NPC_type, 9) == 0)
		{
			return 1 << WP_BRYAR_PISTOL;
#endif
		}
		if (Q_stricmp("stormpilot", NPC_type) == 0)
		{
#ifdef SP_GAME
			return 1 << WP_BLASTER_PISTOL;
		}
		if (Q_stricmp("stormpilot2", NPC_type) == 0)
		{
			return 1 << WP_BLASTER_PISTOL;
#else
			return 1 << WP_BRYAR_PISTOL;
#endif
		}
		if (Q_stricmp("galak", NPC_type) == 0)
		{
			return 1 << WP_BLASTER;
		}
		if (Q_stricmp("galak_mech", NPC_type) == 0)
		{
			return 1 << WP_REPEATER;
		}
#ifdef SP_GAME
		if (Q_stricmpn("ugnaught", NPC_type, 8) == 0)
		{
#else
		if (Q_strncmp("ugnaught", NPC_type, 8) == 0)
		{
#endif
			return WP_NONE;
		}
		if (Q_stricmp("ragnos", NPC_type) == 0)
		{
			// the ghost (WP_NONE in his file, 2026-12-23): the blaster he got as an enemy hung in the air once he was
			// gone, in the middle scene of kor2's light side
			return WP_NONE;
		}
		if (Q_stricmp("granshooter", NPC_type) == 0)
		{
			return 1 << WP_BLASTER;
		}
		if (Q_stricmp("granboxer", NPC_type) == 0)
		{
			return 1 << WP_MELEE;
		}
#ifdef SP_GAME
		if (Q_stricmpn("gran", NPC_type, 4) == 0)
		{
#else
		if (Q_strncmp("gran", NPC_type, 4) == 0)
		{
#endif
			return 1 << WP_THERMAL | 1 << WP_MELEE;
		}
		if (Q_stricmp("rodian", NPC_type) == 0)
		{
			return 1 << WP_DISRUPTOR;
		}
		if (Q_stricmp("rodian2", NPC_type) == 0)
		{
			return 1 << WP_BLASTER;
		}

#ifdef SP_GAME
		if (Q_stricmp("interrogator", NPC_type) == 0 || Q_stricmp("sentry", NPC_type) == 0 || Q_stricmpn(
			"protocol", NPC_type, 8) == 0)
		{
			return WP_NONE;
		}

		if (Q_stricmpn("weequay", NPC_type, 7) == 0)
		{
#else
		if (Q_stricmp("interrogator", NPC_type) == 0 || Q_stricmp("sentry", NPC_type) == 0 || Q_strncmp(
			"protocol", NPC_type, 8) == 0)
		{
			return WP_NONE;
		}

		if (Q_strncmp("weequay", NPC_type, 7) == 0)
		{
#endif
			return 1 << WP_BOWCASTER; //|( 1 << WP_STAFF )(FIXME: new weap?)
		}
		if (Q_stricmp("impofficer", NPC_type) == 0)
		{
			return 1 << WP_BLASTER;
		}
		if (Q_stricmp("impcommander", NPC_type) == 0)
		{
			return 1 << WP_BLASTER;
		}
		if (Q_stricmp("probe", NPC_type) == 0 || Q_stricmp("seeker", NPC_type) == 0)
		{
#ifdef SP_GAME
			return 1 << WP_BOT_LASER;
		}
		if (Q_stricmpn("remote", NPC_type, 6) == 0)
		{
			return 1 << WP_BOT_LASER;
#else
			//return ( 1 << WP_BOT_LASER);
			return 0;
		}
		if (Q_stricmp("remote", NPC_type) == 0)
		{
			//return ( 1 << WP_BOT_LASER );
			return 0;
#endif
		}
		if (Q_stricmp("trandoshan", NPC_type) == 0)
		{
			return 1 << WP_REPEATER;
		}
		if (Q_stricmp("atst", NPC_type) == 0)
		{
#ifdef SP_GAME
			return 1 << WP_ATST_MAIN | 1 << WP_ATST_SIDE;
		}
		if (Q_stricmp("mark1", NPC_type) == 0)
		{
			return 1 << WP_BOT_LASER;
		}
		if (Q_stricmp("mark2", NPC_type) == 0)
		{
			return 1 << WP_BOT_LASER;
#else
			//return (( 1 << WP_ATST_MAIN)|( 1 << WP_ATST_SIDE));
			return 0;
		}
		if (Q_stricmp("mark1", NPC_type) == 0)
		{
			//return ( 1 << WP_BOT_LASER);
			return 0;
		}
		if (Q_stricmp("mark2", NPC_type) == 0)
		{
			//return ( 1 << WP_BOT_LASER);
			return 0;
#endif
		}
		if (Q_stricmp("minemonster", NPC_type) == 0)
		{
			return 1 << WP_MELEE;
		}
		if (Q_stricmp("howler", NPC_type) == 0)
		{
			return 1 << WP_MELEE;
		}
		//Stormtroopers, etc.
		return 1 << WP_BLASTER;

#ifdef SP_GAME
	case TEAM_PLAYER:
#else
	case  (npcteam_t)NPCTEAM_PLAYER:
#endif

		if (spawnflags & SFB_RIFLEMAN)
			return 1 << WP_REPEATER;

#ifdef SP_GAME
		if (spawnflags & SFB_PHASER)
			return 1 << WP_BLASTER_PISTOL;

		if (Q_stricmpn("jedi", NPC_type, 4) == 0 || Q_stricmp("luke", NPC_type) == 0)
			return 1 << WP_SABER;

		if (Q_stricmpn("prisoner", NPC_type, 8) == 0
			|| Q_stricmpn("elder", NPC_type, 5) == 0)
		{
			return WP_NONE;
		}

		if (Q_stricmpn("bespincop", NPC_type, 9) == 0)
		{
			return 1 << WP_BLASTER_PISTOL;
#else
		if (spawnflags & SFB_PHASER)
			return 1 << WP_BRYAR_PISTOL;

		if (Q_strncmp("jedi", NPC_type, 4) == 0 || Q_stricmp("luke", NPC_type) == 0)
			return 1 << WP_SABER;

		if (Q_strncmp("prisoner", NPC_type, 8) == 0
			|| Q_strncmp("elder", NPC_type, 5) == 0)
		{
			return WP_NONE;
		}
		if (Q_strncmp("bespincop", NPC_type, 9) == 0)
		{
			return 1 << WP_BRYAR_PISTOL;
#endif
		}

		if (Q_stricmp("MonMothma", NPC_type) == 0)
		{
			return WP_NONE;
		}

		//rebel
		return 1 << WP_BLASTER;

#ifdef SP_GAME
	case TEAM_NEUTRAL:
#else
	case  (npcteam_t)NPCTEAM_NEUTRAL:
#endif

		if (Q_stricmp("mark1", NPC_type) == 0)
		{
			return WP_NONE;
		}
		if (Q_stricmp("mark2", NPC_type) == 0)
		{
			return WP_NONE;
		}
#ifdef SP_GAME
		if (Q_stricmpn("ugnaught", NPC_type, 8) == 0)
		{
#else
		if (Q_strncmp("ugnaught", NPC_type, 8) == 0)
		{
#endif
			return WP_NONE;
		}
		if (Q_stricmp("bartender", NPC_type) == 0)
		{
			return WP_NONE;
		}
		if (Q_stricmp("morgankatarn", NPC_type) == 0)
		{
			return WP_NONE;
		}

		break;

	default:
		break;
	}

	return WP_NONE;
}

extern void ChangeWeapon(const gentity_t* ent, int new_weapon);

/*
-------------------------
NPC_SetWeapons
-------------------------
*/

#ifdef SP_GAME
static void NPC_SetWeapons(const gentity_t* ent)
{
#else
static void NPC_SetWeapons(gentity_t* ent)
{
#endif
	int bestWeap = WP_NONE;
	const int weapons = NPC_WeaponsForTeam(ent->client->playerTeam, ent->spawnflags, ent->NPC_type);

#ifdef SP_GAME
	ent->client->ps.stats[STAT_WEAPONS] = 0;
	ent->client->ps.stats[STAT_WEAPONS2] = 0;
	for (int curWeap = WP_SABER; curWeap < WP_NUM_WEAPONS && curWeap < 32; curWeap++) // the team weapons are a 32-bit mask
	{
		if (weapons & 1 << curWeap)
		{
			BG_GiveWeapon(&ent->client->ps, curWeap);
			RegisterItem(FindItemForWeapon(static_cast<weapon_t>(curWeap))); //precache the weapon
#else
	BG_ClearWeapons(ent->client->ps.stats);
	for (int curWeap = WP_SABER; curWeap < WP_NUM_WEAPONS; curWeap++)
	{
		if (WP_MASK_HAS(weapons, curWeap))
		{
			BG_GiveWeapon(ent->client->ps.stats, curWeap);
			RegisterItem(BG_FindItemForWeapon(curWeap)); //precache the weapon
#endif
			//rwwFIXMEFIXME: Precache
			ent->NPC->currentAmmo = ent->client->ps.ammo[weaponData[curWeap].ammoIndex] = 100; //FIXME: max ammo

			if (bestWeap == WP_SABER)
			{
				// still want to register other weapons -- force saber to be best weap
				continue;
			}

			if (curWeap == WP_MELEE)
			{
				if (bestWeap == WP_NONE)
				{
					// We'll only consider giving Melee since we haven't found anything better yet.
					bestWeap = curWeap;
				}
			}
			else if (curWeap > bestWeap || bestWeap == WP_MELEE)
			{
				// This will never override saber as best weap.  Also will override WP_MELEE if something better comes later in the list
				bestWeap = curWeap;
			}
		}
	}

	ent->client->ps.weapon = bestWeap;
#ifndef SP_GAME
	G_AddEvent(ent, EV_WEAPINVCHANGE, ent->client->ps.stats[STAT_WEAPONS]);
#endif
}

/*
-------------------------
NPC_SpawnEffect

  NOTE:  Make sure any effects called here have their models, tga's and sounds precached in
			CG_RegisterNPCEffects in cg_player.cpp
-------------------------
*/

static void NPC_SpawnEffect(gentity_t* ent)
{}

//--------------------------------------------------------------
// NPC_SetFX_SpawnStates
//
// Set up any special parms for spawn effects
//--------------------------------------------------------------
static void NPC_SetFX_SpawnStates(const gentity_t* ent)
{
#ifndef SP_GAME
	if (!(ent->NPC->aiFlags & NPCAI_CUSTOM_GRAVITY))
	{
#endif
	ent->client->ps.gravity = SHR_CVAR(g_gravity).value;
}

#ifdef SP_GAME
//--------------------------------------------------------------
extern qboolean stop_icarus;

gentity_t* NPC_Spawn_Do(gentity_t* ent, qboolean fullSpawnNow);

/*
-------------------------
NPC_SpawnDroidUnit

A vehicle with a *droidunit tag gets its droid (R2/R5) NPC, as in MP (NPC_Begin in codemp NPC_spawn.c):
type from the spawner's model2, else the .veh droidNPC; "random"/"default" = r2d2 or r5d2.
The droid rides the vehicle (AttachRiders keeps it on the tag) and can't die on its own.
-------------------------
*/
static void NPC_SpawnDroidUnit(gentity_t* veh)
{
	Vehicle_t* p_veh = veh->m_pVehicle;
	if (!p_veh || !p_veh->m_pVehicleInfo || p_veh->m_iDroidUnitTag == -1 || p_veh->m_pDroidUnit)
	{
		return;
	}

	const char* droid_type = nullptr;
	if (veh->model2 && veh->model2[0])
	{
		droid_type = veh->model2; //specified on the NPC_Vehicle spawner
	}
	else if (p_veh->m_pVehicleInfo->droidNPC && p_veh->m_pVehicleInfo->droidNPC[0])
	{
		droid_type = p_veh->m_pVehicleInfo->droidNPC; //specified in the .veh file
	}
	if (!droid_type)
	{
		return;
	}
	if (!Q_stricmp("random", droid_type) || !Q_stricmp("default", droid_type))
	{
		droid_type = Q_irand(0, 1) ? "r2d2" : "r5d2";
	}

	// spawn it right now through a one-shot spawner (count 1 frees it); not solid, or it would
	// "telefrag"-block against the vehicle it sits in and never begin
	gentity_t* spawner = G_Spawn();
	if (!spawner)
	{
		return;
	}
	G_SetOrigin(spawner, veh->currentOrigin);
	VectorCopy(veh->currentAngles, spawner->s.angles);
	spawner->NPC_type = G_NewString(droid_type);
	spawner->count = 1;
	spawner->spawnflags |= SFB_NOTSOLID;
	gentity_t* droid = NPC_Spawn_Do(spawner, qtrue);
	if (!droid)
	{
		return;
	}
	if (!droid->client)
	{
		G_FreeEntity(droid);
		return;
	}

	droid->s.m_iVehicleNum = veh->s.number;
	droid->client->ps.m_iVehicleNum = veh->s.number;
	droid->owner = veh;
	p_veh->m_pDroidUnit = droid;
	if (veh->client)
	{
		droid->client->playerTeam = veh->client->playerTeam;
		droid->client->enemyTeam = veh->client->enemyTeam;
	}
	G_SetOrigin(droid, veh->currentOrigin);
	VectorCopy(veh->currentOrigin, droid->client->ps.origin);
	G_SetAngles(droid, veh->currentAngles);
	if (droid->NPC)
	{
		droid->NPC->desiredYaw = veh->currentAngles[YAW];
		droid->NPC->desiredPitch = veh->currentAngles[PITCH];
	}
	droid->flags |= FL_UNDYING;
	gi.linkentity(droid);
#else
}

/*
================
NPC_SpotWouldTelefrag

================
*/
// Check whether placing an NPC at its current origin would telefrag another entity.
// Behaviour preserved; only stack usage and safety improved.
static qboolean NPC_SpotWouldTelefrag(const gentity_t* npc)
{
	// SAFETY FIX: npc must exist
	if (npc == NULL)
	{
		return qfalse;
	}

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int touch[MAX_GENTITIES];

	vec3_t mins = { 0 }, maxs = { 0 };

	// Compute bounding box for telefrag check
	VectorAdd(npc->r.currentOrigin, npc->r.mins, mins);
	VectorAdd(npc->r.currentOrigin, npc->r.maxs, maxs);

	// Query entities inside bounding box
	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	for (int i = 0; i < num; i++)
	{
		const int entNum = touch[i];

		// Validate index
		if (entNum < 0 || entNum >= MAX_GENTITIES)
		{
			continue;
		}

		const gentity_t* hit = &g_entities[entNum];

		// Telefrag conditions:
		// - entity is in use
		// - entity has a client
		// - entity is not the NPC itself
		// - entity is solid to NPCs
		// - entity is not owned by NPC and NPC is not owned by entity
		if (hit->inuse &&
			hit->client &&
			hit->s.number != npc->s.number &&
			(hit->r.contents & MASK_NPCSOLID) &&
			hit->s.number != npc->r.ownerNum &&
			hit->r.ownerNum != npc->s.number)
		{
			return qtrue;
		}
	}

	return qfalse;
}

extern qboolean G_MissionSkipsCutscenes(void);
extern qboolean G_MissionSceneActor(const gentity_t* ent); // g_ICARUScb.c

/*
Missions, co-op (2026-12-14): a script's stand-in for the player (NPC_type "player") does not wait for a player to
leave its spot, and it kills nobody there. In SP the player is not solid while a cutscene runs (cg_camera.cpp
CGCam_Enable), so the stand-in spawns right on him - most stand at the trigger that starts their cutscene. Here
the cutscene plays out unseen and the players stay where they are, solid: the spawn waited, the script's affect()
on the stand-in found nobody and that block was dropped for good (t2_rancor hurry1c: the rancor never woke, the
map could not go on). The stand-in is hidden and solid to nobody in co-op anyway (g_ICARUScb.c
G_MissionStandInsThink), so nobody gets stuck in it. A cutscene that is shown holds the players at its camera:
nothing changes there.
*/
static qboolean NPC_MissionStandInUnseen(const gentity_t* ent)
{
	return G_MissionSceneActor(ent) && G_MissionSkipsCutscenes() ? qtrue : qfalse;
}

extern qboolean G_ValidSaberStyle(const gentity_t* ent, int saber_style);
extern qboolean WP_SaberCanTurnOffSomeBlades(const saberInfo_t* saber);
extern qboolean WP_SaberStyleValidForSaber(const saberInfo_t* saber1, const saberInfo_t* saber2, int saberHolstered, int saberAnimLevel);

/*
-------------------------
npc_start_saber_style

(2026-12-21) The saber style an NPC starts in, as SP: the last saberStyle of his NPC file; without one, by his class and
rank (WP_SaberInitBladeData). His sabers may not allow it: two sabers then need the dual style, a double blade the staff one.
-------------------------
*/
static int npc_start_saber_style(const gentity_t* ent)
{
	const gclient_t* client = ent->client;
	int style = client->ps.fd.saberAnimLevel;

	if (style < SS_FAST || style >= SS_NUM_SABER_STYLES)
	{
		const qboolean enemy = client->playerTeam == NPCTEAM_ENEMY ? qtrue : qfalse;
		const int rank = ent->NPC ? ent->NPC->rank : RANK_CIVILIAN;

		if (client->NPC_class == CLASS_DESANN || client->NPC_class == CLASS_VADER)
		{
			style = SS_DESANN;
		}
		else if (client->NPC_class == CLASS_TAVION || client->NPC_class == CLASS_YODA)
		{
			style = SS_TAVION;
		}
		else if (client->NPC_class == CLASS_ALORA)
		{
			style = SS_DUAL;
		}
		else if (client->NPC_class == CLASS_GALEN)
		{
			style = SS_STAFF;
		}
		else if (ent->NPC_type && !Q_stricmpn("cultist", ent->NPC_type, 7))
		{
			style = Q_irand(SS_FAST, SS_STRONG);
		}
		else if (enemy && (rank == RANK_CIVILIAN || rank == RANK_LT_JG))
		{
			//grunt and fencer always uses quick attacks
			style = SS_FAST;
		}
		else if (enemy && (rank == RANK_CREWMAN || rank == RANK_ENSIGN))
		{
			//acrobat & force-users always use medium attacks
			style = SS_MEDIUM;
		}
		else if (enemy && client->NPC_class != CLASS_SHADOWTROOPER && rank == RANK_LT)
		{
			//boss always starts with strong attacks
			style = SS_STRONG;
		}
		else
		{
			style = Q_irand(SS_FAST, SS_STRONG);
		}
	}

	if (!WP_SaberStyleValidForSaber(&client->saber[0], &client->saber[1], 0, style))
	{
		if (client->saber[0].model[0] && client->saber[1].model[0])
		{
			style = SS_DUAL;
		}
		else if (client->saber[0].numBlades > 1 && WP_SaberCanTurnOffSomeBlades(&client->saber[0]))
		{
			style = SS_STAFF;
		}
	}
	return style;
}

//--------------------------------------------------------------
/*
-------------------------
The NPCs' names for the crosshair (cg_drawCrosshairNames, Jace 2026-12-22: "add the SP code to enable NPC names")

As SP (cg_draw.cpp CG_DrawCrosshairNames): an NPC's own name - "fullName" of his NPC file, of the map or of a script
(SET_FULLNAME) -, else one by his class and type (CG_DrawCrosshairBackupNames). MP's clients know neither his fullName
nor his type, so the server picks the name: it goes out once as a configstring (CS_NPC_NAMES), the NPC has its number in
s.userInt1. No room left there: 0, and the client goes by his class alone.
-------------------------
*/
#define NPC_DEFAULT_FULLNAME "Humanoid Lifeform" // SP_NPC_spawner's filler, not a name (SP has none there)

static const char* NPC_ClassNameFor(const gentity_t* ent)
{
	const char* name = NULL;

	switch (ent->client->NPC_class)
	{
	case CLASS_REBEL:
		if (Q_stricmp("rosh_penin_noforce", ent->NPC_type) == 0)
		{
			name = "Rosh Penin";
		}
		else if (Q_stricmp("rosh_penin", ent->NPC_type) == 0)
		{
			name = "Jedi Rosh";
		}
		else if (Q_stricmp("rosh_dark", ent->NPC_type) == 0)
		{
			name = "Dark Rosh";
		}
		else if (Q_stricmp("chewie", ent->NPC_type) == 0)
		{
			name = "Chewbacca";
		}
		else if (Q_stricmp("chewie_cin", ent->NPC_type) == 0)
		{
			name = "Chewbacca";
		}
		else
		{
			name = "Rebel";
		}
		break;
	case CLASS_JEDI:
		if (Q_stricmp("rosh_penin_noforce", ent->NPC_type) == 0)
		{
			name = "Rosh Penin";
		}
		else if (Q_stricmp("rosh_penin", ent->NPC_type) == 0)
		{
			name = "Jedi Rosh";
		}
		else if (Q_stricmp("rosh_dark", ent->NPC_type) == 0)
		{
			name = "Dark Rosh";
		}
		else
		{
			name = "Jedi Knight";
		}
		break;
	case CLASS_KYLE:
		if (Q_stricmp("kyle", ent->NPC_type) == 0)
		{
			name = "kyle Katarn";
		}
		else if (Q_stricmp("kyle2", ent->NPC_type) == 0)
		{
			name = "kyle Katarn";
		}
		else if (Q_stricmp("Kyle_boss", ent->NPC_type) == 0)
		{
			name = "kyle Katarn";
		}
		else if (Q_stricmp("KyleJK2", ent->NPC_type) == 0)
		{
			name = "kyle Katarn";
		}
		else if (Q_stricmp("Kyle_JKA", ent->NPC_type) == 0)
		{
			name = "kyle Katarn";
		}
		else if (Q_stricmp("Kyle_MOD", ent->NPC_type) == 0)
		{
			name = "kyle Katarn";
		}
		else if (Q_stricmp("jedi_kyle", ent->NPC_type) == 0)
		{
			name = "Master Katarn";
		}
		else
		{
			name = "Jedi Master";
		}
		break;
	case CLASS_WOOKIE:
		name = "Chewie";
		break;
	case CLASS_YODA:
		name = "Master Yoda";
		break;
	case CLASS_LUKE:
		if (Q_stricmp("luke", ent->NPC_type) == 0)
		{
			name = "Luke Skywalker";
		}
		else if (Q_stricmp("luke2", ent->NPC_type) == 0)
		{
			name = "Luke Skywalker";
		}
		else if (Q_stricmp("Luke_JKA1", ent->NPC_type) == 0)
		{
			name = "Luke Skywalker";
		}
		else if (Q_stricmp("Luke_JKA2", ent->NPC_type) == 0)
		{
			name = "Luke Skywalker";
		}
		else if (Q_stricmp("LukeJK2", ent->NPC_type) == 0)
		{
			name = "Luke Skywalker";
		}
		else if (Q_stricmp("Luke_MOD1", ent->NPC_type) == 0)
		{
			name = "Luke Skywalker";
		}
		else if (Q_stricmp("Luke_MOD2", ent->NPC_type) == 0)
		{
			name = "Luke Skywalker";
		}
		else if (Q_stricmp("Luke_EOC1", ent->NPC_type) == 0)
		{
			name = "Luke Skywalker";
		}
		else if (Q_stricmp("Luke_EOC2", ent->NPC_type) == 0)
		{
			name = "Luke Skywalker";
		}
		else if (Q_stricmp("jedi_luke", ent->NPC_type) == 0)
		{
			name = "Master Skywalker";
		}
		else
		{
			name = "Jedi GrandMaster";
		}
		break;
	case CLASS_JAN:
		name = "Jan Ors";
		break;
	case CLASS_MONMOTHA:
		name = "Monmothma";
		break;
	case CLASS_MORGANKATARN:
		name = "Morgan Katarn";
		break;
	case CLASS_GONK:
		if (Q_stricmp("gonk", ent->NPC_type) == 0)
		{
			name = "gonk";
		}
		else if (Q_stricmp("gonk2", ent->NPC_type) == 0)
		{
			name = "gonk";
		}
		else
		{
			name = "gonk";
		}
		break;
	case CLASS_CLONETROOPER:
		name = "CloneTrooper";
		break;
	case CLASS_STORMCOMMANDO:
		name = "StormCommando";
		break;
	case CLASS_OBJECT:
		//
		break;
	case CLASS_STORMTROOPER:
		if (Q_stricmp("human_merc", ent->NPC_type) == 0
			|| Q_stricmp("human_merc_bow", ent->NPC_type) == 0
			|| Q_stricmp("human_merc_rep", ent->NPC_type) == 0
			|| Q_stricmp("human_merc_flc", ent->NPC_type) == 0
			|| Q_stricmp("human_merc_cnc", ent->NPC_type) == 0
			|| Q_stricmp("human_merc2", ent->NPC_type) == 0
			|| Q_stricmp("human_merc_bow2", ent->NPC_type) == 0
			|| Q_stricmp("human_merc_rep2", ent->NPC_type) == 0
			|| Q_stricmp("human_merc_flc2", ent->NPC_type) == 0
			|| Q_stricmp("human_merc_key", ent->NPC_type) == 0)
		{
			name = "Mercenary";
		}
		else if (Q_stricmp("lannik_racto", ent->NPC_type) == 0)
		{
			name = "lannik racto";
		}
		else if (Q_stricmp("STCommander", ent->NPC_type) == 0)
		{
			name = "Storm Commander";
		}
		else if (Q_stricmp("STOfficer", ent->NPC_type) == 0
			|| Q_stricmp("STOfficer2", ent->NPC_type) == 0)
		{
			name = "Storm Officer";
		}
		else if (Q_stricmp("StormPilot", ent->NPC_type) == 0
			|| Q_stricmp("StormPilot2", ent->NPC_type) == 0)
		{
			name = "Storm Pilot";
		}
		else
		{
			name = "Stormtrooper";
		}
		break;
	case CLASS_SWAMPTROOPER:
		name = "Swamptrooper";
		break;
	case CLASS_IMPWORKER:
		name = "ImpWorker";
		break;
	case CLASS_IMPERIAL:
		if (Q_stricmp("Galak", ent->NPC_type) == 0)
		{
			name = "Galak";
		}
		else
		{
			name = "Imperial";
		}
		break;
	case CLASS_GALAKMECH:
		name = "GalakMech";
		break;
	case CLASS_SHADOWTROOPER:
		name = "Shadowtrooper";
		break;
	case CLASS_COMMANDO:
		name = "Commando";
		break;
	case CLASS_TAVION:
		if (Q_stricmp("Tavion", ent->NPC_type) == 0)
		{
			name = "Master Tavion";
		}
		else if (Q_stricmp("Tavion2", ent->NPC_type) == 0)
		{
			name = "Darth Tavion";
		}
		else if (Q_stricmp("Sith6", ent->NPC_type) == 0)
		{
			name = "Tavion";
		}
		else
		{
			name = "Sith Boss";
		}
		break;
	case CLASS_ALORA:
		if (Q_stricmp("alora", ent->NPC_type) == 0)
		{
			name = "Master alora";
		}
		else if (Q_stricmp("Sith5", ent->NPC_type) == 0)
		{
			name = "Alora";
		}
		else
		{
			name = "Sith Warrior";
		}
		break;
	case CLASS_DESANN:
		if (Q_stricmp("Desann", ent->NPC_type) == 0)
		{
			name = "Lord Desann";
		}
		else if (Q_stricmp("Sith7", ent->NPC_type) == 0)
		{
			name = "Desann";
		}
		else if (Q_stricmp("Darth_Vader", ent->NPC_type) == 0)
		{
			name = "Darth Vader";
		}
		else
		{
			name = "Sith Master";
		}
		break;
	case CLASS_VADER:
		if (Q_stricmp("Darth Vader", ent->NPC_type) == 0)
		{
			name = "Lord Vader";
		}
		else if (Q_stricmp("Darth_Vader", ent->NPC_type) == 0)
		{
			name = "Darth Vader";
		}
		else
		{
			name = "Darth Vader";
		}
		break;
	case CLASS_REBORN:
		if (Q_stricmp("human_merc", ent->NPC_type) == 0)
		{
			name = "scout";
		}
		else if (Q_stricmp("cultist_saber2", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_throw2", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_med2", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_med_throw2", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_strong2", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_strong_throw2", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_all2", ent->NPC_type) == 0
			|| Q_stricmp("Sith1", ent->NPC_type) == 0
			|| Q_stricmp("Sith2", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_all_throw2", ent->NPC_type) == 0)
		{
			name = "Dark cultist";
		}
		else if (Q_stricmp("cultist_saber", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_throw", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_med", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_med_throw", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_strong", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_strong_throw", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_all", ent->NPC_type) == 0
			|| Q_stricmp("cultist_saber_all_throw", ent->NPC_type) == 0)
		{
			name = "Dark Cultist";
		}
		else if (Q_stricmp("Sith3", ent->NPC_type) == 0)
		{
			name = "RebornChiss";
		}
		else if (Q_stricmp("cultist", ent->NPC_type) == 0)
		{
			name = "Cultist Commando";
		}
		else if (Q_stricmp("RebornBoss", ent->NPC_type) == 0)
		{
			name = "Reborn Boss";
		}
		else if (Q_stricmp("Sith8", ent->NPC_type) == 0)
		{
			name = "Reborn Boss";
		}
		else if (Q_stricmp("Sith9", ent->NPC_type) == 0)
		{
			name = "Reborn Rodian";
		}
		else if (Q_stricmp("RebornRodian", ent->NPC_type) == 0)
		{
			name = "Reborn";
		}
		else if (Q_stricmp("Sith10", ent->NPC_type) == 0)
		{
			name = "Reborn Trandoshan";
		}
		else if (Q_stricmp("RebornTrandoshan", ent->NPC_type) == 0)
		{
			name = "Reborn";
		}
		else if (Q_stricmp("Sith11", ent->NPC_type) == 0)
		{
			name = "Reborn Acrobat";
		}
		else if (Q_stricmp("RebornAcrobat", ent->NPC_type) == 0)
		{
			name = "Reborn Acrobat";
		}
		else if (Q_stricmp("Sith12", ent->NPC_type) == 0)
		{
			name = "Reborn Fencer";
		}
		else if (Q_stricmp("RebornFencer", ent->NPC_type) == 0)
		{
			name = "Reborn Fencer";
		}
		else if (Q_stricmp("rosh_penin_noforce", ent->NPC_type) == 0)
		{
			name = "Rosh Penin";
		}
		else if (Q_stricmp("rosh_penin", ent->NPC_type) == 0)
		{
			name = "Jedi Rosh";
		}
		else if (Q_stricmp("Sith4", ent->NPC_type) == 0)
		{
			name = "Dark Rosh";
		}
		else if (Q_stricmp("rosh_dark", ent->NPC_type) == 0)
		{
			name = "Dark Rosh";
		}
		else if (Q_stricmp("RebornForceUser", ent->NPC_type) == 0)
		{
			name = "Reborn ForceUser";
		}
		else if (Q_stricmp("RebornWeequay", ent->NPC_type) == 0)
		{
			name = "Reborn";
		}
		else if (Q_stricmp("Reborn", ent->NPC_type) == 0)
		{
			name = "Reborn";
		}
		else if (Q_stricmp("reborn_dual", ent->NPC_type) == 0)
		{
			name = "Reborn";
		}
		else if (Q_stricmp("reborn_dual2", ent->NPC_type) == 0)
		{
			name = "Reborn";
		}
		else if (Q_stricmp("reborn_new", ent->NPC_type) == 0
			|| Q_stricmp("reborn_new2", ent->NPC_type) == 0
			|| Q_stricmp("reborn_staff", ent->NPC_type) == 0
			|| Q_stricmp("reborn_staff2", ent->NPC_type) == 0)
		{
			name = "Reborn";
		}
		else if (Q_stricmp("DKothos", ent->NPC_type) == 0)
		{
			name = "DKothos";
		}
		else if (Q_stricmp("VKothos", ent->NPC_type) == 0)
		{
			name = "VKothos";
		}
		else if (Q_stricmp("RebornMaster", ent->NPC_type) == 0
			|| Q_stricmp("RebornMasterDual", ent->NPC_type) == 0
			|| Q_stricmp("RebornMasterStaff", ent->NPC_type) == 0)
		{
			name = "Reborn Master";
		}
		else
		{
			name = "Sith";
		}
		break;
	case CLASS_BOBAFETT:
		name = "Bobafett";
		break;
	case CLASS_MANDO:
		if (Q_stricmp("human_merc2", ent->NPC_type) == 0)
		{
			name = "Mandolorian";
		}
		else if (Q_stricmp("human_merc_bow2", ent->NPC_type) == 0)
		{
			name = "Mandolorian";
		}
		else if (Q_stricmp("human_merc_rep2", ent->NPC_type) == 0)
		{
			name = "Mandolorian";
		}
		else if (Q_stricmp("human_merc_flc2", ent->NPC_type) == 0)
		{
			name = "Mandolorian";
		}
		else
		{
			name = "Mandolorian";
		}
		break;
	case CLASS_ATST:
		name = "Vehicle";
		break;
	case CLASS_CLAW:
		name = "Animal";
		break;
	case CLASS_FISH:
		name = "Animal";
		break;
	case CLASS_FLIER2:
		name = "Animal";
		break;
	case CLASS_GLIDER:
		name = "Animal";
		break;
	case CLASS_HOWLER:
		name = "Howler";
		break;
	case CLASS_MINEMONSTER:
		name = "MineMonster";
		break;
	case CLASS_LIZARD:
		name = "Animal";
		break;
	case CLASS_SWAMP:
		name = "Animal";
		break;
	case CLASS_RANCOR:
		name = "Rancor";
		break;
	case CLASS_WAMPA:
		name = "Wampa";
		break;
	case CLASS_VEHICLE:
		name = "Vehicle";
		break;
	case CLASS_BESPIN_COP:
		name = "Bespin Cop";
		break;
	case CLASS_LANDO:
		name = "Lando";
		break;
	case CLASS_PRISONER:
		name = "Prisoner";
		break;
	case CLASS_GALAK:
		name = "Galak";
		break;
	case CLASS_GRAN:
		name = "Gran";
		break;
	case CLASS_REELO:
		name = "Reelo";
		break;
	case CLASS_MURJJ:
		name = "Murjj";
		break;
	case CLASS_RODIAN:
		name = "Rodian";
		break;
	case CLASS_TRANDOSHAN:
		name = "Trandoshan";
		break;
	case CLASS_UGNAUGHT:
		name = "Ugnaught";
		break;
	case CLASS_WEEQUAY:
		name = "Weequay";
		break;
	case CLASS_BARTENDER:
		name = "Bartender";
		break;
	case CLASS_JAWA:
		name = "Jawa";
		break;
	case CLASS_REMOTE:
		name = "Remote Droid";
		break;
	case CLASS_SEEKER:
		name = "Seeker Droid";
		break;
	case CLASS_PROTOCOL:
		name = "Protocol Droid";
		break;
	case CLASS_R2D2:
		name = "R2 Astromech Droid";
		break;
	case CLASS_PROBE:
		name = "Probe Droid";
		break;
	case CLASS_R5D2:
		name = "R5 Astromech Droid";
		break;
	case CLASS_ASSASSIN_DROID:
		name = "Assassin droid";
		break;
	case CLASS_SABER_DROID:
		name = "Saber Droid";
		break;
	case CLASS_TUSKEN:
		name = "Tusken";
		break;
	case CLASS_MARK1:
		name = "Droid";
		break;
	case CLASS_MARK2:
		name = "Droid";
		break;
	case CLASS_DROIDEKA:
		if (Q_stricmp("Droideka_trooper", ent->NPC_type) == 0)
		{
			name = "Droideka";
		}
		else
		{
			name = "Droideka";
		}
		break;
	case CLASS_BATTLEDROID:
		if (Q_stricmp("Battle_Trooper", ent->NPC_type) == 0)
		{
			name = "Battle Droid";
		}
		else
		{
			name = "Battle Droid";
		}
		break;
	case CLASS_SBD:
		if (Q_stricmp("SBD_Trooper", ent->NPC_type) == 0)
		{
			name = "Super Battle Droid";
		}
		else
		{
			name = "Super Battle Droid";
		}
		break;
	default:
		name = "Unknown";
		break;
	}
	return name;
}

void NPC_NameUpdate(gentity_t* ent)
{
	int own = 0;
	const char* name;

	if (!ent || !ent->inuse || !ent->client || !ent->NPC || ent->s.number < MAX_CLIENTS)
	{
		return;
	}
	ent->s.userInt1 &= NPC_LIMBS_CUT_MASK;
	if (ent->fullName && ent->fullName[0] && Q_stricmp(ent->fullName, NPC_DEFAULT_FULLNAME))
	{
		name = ent->fullName;
		own = NPC_NAME_OWN;
	}
	else
	{
		name = NPC_ClassNameFor(ent);
	}
	if (!name || !name[0])
	{
		return;
	}
	for (int i = 0; i < MAX_NPC_NAMES; i++)
	{
		char known[MAX_STRING_CHARS] = { 0 };

		trap->GetConfigstring(CS_NPC_NAMES + i, known, sizeof known);
		if (!known[0])
		{
			trap->SetConfigstring(CS_NPC_NAMES + i, name);
		}
		else if (strcmp(known, name))
		{
			continue;
		}
		ent->s.userInt1 |= i + 1 | own;
		return;
	}
#endif
}

void NPC_Begin(gentity_t* ent)
{
	vec3_t spawn_origin = { 0 }, spawn_angles = { 0 };
	usercmd_t ucmd = { 0 };
	gentity_t* spawnPoint = NULL;

	memset(&ucmd, 0, sizeof ucmd);

#ifdef SP_GAME
	if (!(ent->spawnflags & SFB_NOTSOLID))
	{
		//No NPCs should telefrag
		if (Q_stricmp(ent->NPC_type, "nullDriver") == 0)
		{
			//FIXME: should be a better way to check this
		}
		else if (SpotWouldTelefrag(ent, TEAM_FREE)) //(team_t)(ent->client->playerTeam)
		{
			if (ent->wait < 0)
			{
				//remove yourself
				Quake3Game()->DebugPrint(IGameInterface::WL_ERROR,
					"NPC %s could not spawn, firing target3 (%s) and removing self\n",
					ent->targetname, ent->target3);
				//Fire off our target3
				G_UseTargets2(ent, ent, ent->target3);

				//Kill us
				ent->e_ThinkFunc = thinkF_G_FreeEntity;
				ent->nextthink = level.time + 100;
			}
			else
			{
				Quake3Game()->DebugPrint(IGameInterface::WL_ERROR,
					"NPC %s at (%5.0f %5.0f %5.0f) couldn't spawn, waiting %4.2f secs to try again\n",
					ent->targetname, ent->s.origin[0], ent->s.origin[1], ent->s.origin[2],
					ent->wait / 1000.0f);
				ent->e_ThinkFunc = thinkF_NPC_Begin;
#else
	if (!(ent->spawnflags & SFB_NOTSOLID) && !NPC_MissionStandInUnseen(ent))
	{
		//No NPCs should telefrag
		if (NPC_SpotWouldTelefrag(ent))
		{
			if (ent->wait < 0)
			{
				//remove yourself
				G_DebugPrint(WL_DEBUG, "NPC %s could not spawn, firing target3 (%s) and removing self\n",
					ent->targetname, ent->target3);
				//Fire off our target3
				G_UseTargets2(ent, ent, ent->target3);

				//Kill us
				ent->think = G_FreeEntity;
				ent->nextthink = level.time + 100;
			}
			else
			{
				G_DebugPrint(WL_DEBUG, "NPC %s could not spawn, waiting %4.2 secs to try again\n", ent->targetname,
					ent->wait / 1000.0f);
				ent->think = NPC_Begin;
#endif
				ent->nextthink = level.time + ent->wait; //try again in half a second
			}
			return;
		}
	}
#ifndef SP_GAME
	NPC_NameUpdate(ent); // (his name for the crosshair)
#endif
	//Spawn effect
	NPC_SpawnEffect(ent);

	VectorCopy(ent->client->ps.origin, spawn_origin);
	VectorCopy(ent->s.angles, spawn_angles);
	spawn_angles[YAW] = ent->NPC->desiredYaw;

	gclient_t* client = ent->client;

	// increment the spawncount so the client will detect the respawn
	client->ps.persistant[PERS_SPAWN_COUNT]++;

	client->airOutTime = level.time + 12000;

	client->ps.clientNum = ent->s.number;
	// clear entity values

	if (ent->health) // Was health supplied in map
	{
#ifdef SP_GAME
		ent->max_health = client->pers.maxHealth = client->ps.stats[STAT_MAX_HEALTH] = ent->health;
#else
		client->pers.maxHealth = client->ps.stats[STAT_MAX_HEALTH] = ent->health;
#endif
	}
	else if (ent->NPC->stats.health) // Was health supplied in NPC.cfg?
	{
#ifdef SP_GAME
		// Affect all NPCs - 75% on easy, 100% on medium, 125% on hard
		ent->NPC->stats.health = ceil(static_cast<float>(ent->NPC->stats.health) * 0.75f + static_cast<float>(ent->NPC->stats.health) / 4.0f * g_spskill->value);

		ent->max_health = client->pers.maxHealth = client->ps.stats[STAT_MAX_HEALTH] = ent->NPC->stats.health;
	}
	else
	{
		ent->max_health = client->pers.maxHealth = client->ps.stats[STAT_MAX_HEALTH] = 100;
#else
		// (2026-12-22) as SP: all NPCs alike, no class and no boss is an exception - 75 % on easy, 100 % on medium, 125 % on
		// hard, 150 % on MP's hardest (g_npcspskill 3). It was 100 / 125 / 150 %, and never more for Jedi and reborn.
		ent->NPC->stats.health = ceil((float)ent->NPC->stats.health * 0.75f
			+ (float)ent->NPC->stats.health / 4.0f * g_npcspskill.integer);

		client->pers.maxHealth = client->ps.stats[STAT_MAX_HEALTH] = ent->NPC->stats.health;
	}
	else
	{
		client->pers.maxHealth = client->ps.stats[STAT_MAX_HEALTH] = 100;
#endif
	}

	if (!Q_stricmp("rodian", ent->NPC_type))
	{
#ifdef SP_GAME
		switch (g_spskill->integer)
		{
#else
		//sniper
		//NOTE: this will get overridden by any aim settings in their spawnscripts
		switch (g_npcspskill.integer)
		{
#endif
		case 0:
			ent->NPC->stats.aim = 1;
			break;
		case 1:
			ent->NPC->stats.aim = Q_irand(2, 3);
			break;
		case 2:
			ent->NPC->stats.aim = Q_irand(3, 4);
			break;
		default:;
		}
	}
	else if (ent->client->NPC_class == CLASS_STORMTROOPER
		|| ent->client->NPC_class == CLASS_CLONETROOPER
		|| ent->client->NPC_class == CLASS_STORMCOMMANDO
		|| ent->client->NPC_class == CLASS_SBD
		|| ent->client->NPC_class == CLASS_DROIDEKA
		|| ent->client->NPC_class == CLASS_SWAMPTROOPER
		|| ent->client->NPC_class == CLASS_IMPWORKER
		|| !Q_stricmp("rodian2", ent->NPC_type))
	{
		//tweak yawspeed for these NPCs based on difficulty
#ifdef SP_GAME
		switch (g_spskill->integer)
		{
#else
		switch (g_npcspskill.integer)
		{
#endif
		case 0:
			ent->NPC->stats.yawSpeed *= 0.75f;
			if (ent->client->NPC_class == CLASS_IMPWORKER)
			{
				ent->NPC->stats.aim -= Q_irand(3, 6);
			}
			break;
		case 1:
			if (ent->client->NPC_class == CLASS_IMPWORKER)
			{
				ent->NPC->stats.aim -= Q_irand(2, 4);
			}
			break;
		case 2:
			ent->NPC->stats.yawSpeed *= 1.5f;
			if (ent->client->NPC_class == CLASS_IMPWORKER)
			{
				ent->NPC->stats.aim -= Q_irand(0, 2);
			}
			break;
		default:;
		}
	}
	else if (ent->client->NPC_class == CLASS_REBORN
		|| ent->client->NPC_class == CLASS_SHADOWTROOPER)
	{
#ifdef SP_GAME
		switch (g_spskill->integer)
		{
#else
		switch (g_npcspskill.integer)
		{
#endif
		case 1:
			ent->NPC->stats.yawSpeed *= 1.25f;
			break;
		case 2:
			ent->NPC->stats.yawSpeed *= 1.5f;
			break;
		default:;
		}
	}

	ent->s.groundEntityNum = ENTITYNUM_NONE;
	ent->mass = 10;
	ent->takedamage = qtrue;

#ifdef SP_GAME
	assert(ent->inuse);
	assert(ent->m_iIcarusID == IIcarusInterface::ICARUS_INVALID);
#else
	ent->inuse = qtrue;
#endif

	if (!ent->classname || Q_stricmp(ent->classname, "noclass") == 0)
		ent->classname = "NPC";

	if (!(ent->spawnflags & SFB_NOTSOLID))
	{
		ent->SHR_contents = CONTENTS_BODY;
		ent->clipmask = MASK_NPCSOLID;
	}
	else
	{
		ent->SHR_contents = 0;
		ent->clipmask = MASK_NPCSOLID & ~CONTENTS_BODY;
	}

	if (!ent->client->moveType) //Static?
	{
		ent->client->moveType = MT_RUNJUMP;
	}
#ifdef SP_GAME
	ent->e_DieFunc = dieF_player_die;
	ent->waterlevel = 0;
	ent->watertype = 0;
#else
	ent->die = player_die;
	ent->waterlevel = 0;
	ent->watertype = 0;
	ent->client->ps.rocketLockIndex = ENTITYNUM_NONE;
	ent->client->ps.rocketLockTime = 0;
#endif

	//visible to player and NPCs
	if (ent->client->NPC_class != CLASS_R2D2 &&
		ent->client->NPC_class != CLASS_R5D2 &&
		ent->client->NPC_class != CLASS_MOUSE &&
		ent->client->NPC_class != CLASS_GONK &&
		ent->client->NPC_class != CLASS_PROTOCOL)
	{
		ent->flags &= ~FL_NOTARGET;
	}
	ent->s.eFlags &= ~EF_NODRAW;

	NPC_SetFX_SpawnStates(ent);

#ifdef SP_GAME
	client->ps.friction = 6;
#endif

#ifndef SP_GAME
	if (ent->client->ps.weapon == WP_NONE
		&& ent->client->NPC_class != CLASS_PROTOCOL
		&& ent->client->NPC_class != CLASS_R2D2
		&& ent->client->NPC_class != CLASS_R5D2
		&& ent->client->NPC_class != CLASS_GONK
		&& ent->client->NPC_class != CLASS_MOUSE)
#else
	if (ent->client->ps.weapon == WP_NONE)
#endif
	{
		//not set by the NPCs.cfg
#ifndef SP_GAME
		// (unarmed droids keep WP_NONE, as SP (2026-12-23): NPC_WeaponsForTeam gives every NPCTEAM_PLAYER NPC a
		// blaster, so md_c3po_char walked about with one)
#endif
		NPC_SetWeapons(ent);
	}
	//select the weapon
	ent->NPC->currentAmmo = ent->client->ps.ammo[weaponData[ent->client->ps.weapon].ammoIndex];
	ent->client->ps.weaponstate = WEAPON_IDLE;
	ChangeWeapon(ent, ent->client->ps.weapon);

	VectorCopy(spawn_origin, client->ps.origin);

	// the respawned flag will be cleared after the attack and jump keys come up
	client->ps.pm_flags |= PMF_RESPAWNED;

	// clear entity state values
#ifdef SP_GAME
	ent->s.eType = ET_PLAYER;
#else
	ent->s.eType = ET_NPC;
#endif

	VectorCopy(spawn_origin, ent->s.origin);

	SetClientViewAngle(ent, spawn_angles);
	client->renderInfo.lookTarget = ENTITYNUM_NONE;
	//clear IK grabbing stuff
	client->ps.heldClient = client->ps.heldByClient = ENTITYNUM_NONE;

	if (!(ent->spawnflags & 64))
	{
		if (Q_stricmp(ent->NPC_type, "nullDriver") == 0)
		{
			//FIXME: should be a better way to check this
		}
#ifdef SP_GAME
		else
		{
#else
		else if (!NPC_MissionStandInUnseen(ent)) // (in co-op a stand-in kills nobody at its spot: above)
		{
#endif
			g_kill_box(ent);
		}
		SHR_LinkEntity(ent);
	}

	// don't allow full run speed for a bit
	client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	client->ps.pm_time = 100;

	client->respawnTime = level.time;
#ifdef SP_GAME
	client->latched_buttons = 0;
#else
	client->inactivityTime = level.time + g_inactivity.value * 1000;
	client->latched_buttons = 0;

	if (ent->s.m_iVehicleNum)
	{
		//I'm an NPC in a vehicle (or a vehicle), I already have owner set
	}
	else if (client->NPC_class == CLASS_SEEKER && ent->activator != NULL)
	{
		//somebody else "owns" me
		ent->s.owner = ent->r.ownerNum = ent->activator->s.number;
	}
	else
	{
		ent->s.owner = ENTITYNUM_NONE;
	}
#endif

	// set default animations
	if (ent->client->NPC_class != CLASS_VEHICLE)
	{
		// set default animations
		NPC_SetAnim(ent, SETANIM_BOTH, BOTH_STAND1, SETANIM_FLAG_NORMAL);
	}

	if (spawnPoint)
	{
		// fire the targets of the spawn point
		G_UseTargets(spawnPoint, ent);
	}

#ifdef SP_GAME
	//ICARUS include
	// NOTE! Does this need to be called here? It seems to be getting called twice...
	// Once before the level starts, then once again when the entity is spawned!
	Quake3Game()->InitEntity(ent);

	//==NPC initialization
	SetNPCGlobals(ent);

	ent->enemy = NPCInfo->eventualGoal;
	NPCInfo->timeOfDeath = 0;
	NPCInfo->shotTime = 0;
#else
	//ICARUS include
	trap->ICARUS_InitEnt((sharedEntity_t*)ent);

	//==NPC initialization
	SetNPCGlobals(ent);

	ent->enemy = NULL;
	NPCS.NPCInfo->timeOfDeath = 0;
	NPCS.NPCInfo->shotTime = 0;
#endif
	NPC_ClearGoal();
	NPC_ChangeWeapon(ent->client->ps.weapon);

	//==Final NPC initialization
#ifdef SP_GAME
	ent->e_PainFunc = NPC_PainFunc(ent); //painF_NPC_Pain;
	ent->e_TouchFunc = NPC_TouchFunc(ent); //touchF_NPC_Touch;
#else
	ent->pain = NPC_PainFunc(ent); //painF_NPC_Pain;
	ent->touch = NPC_TouchFunc(ent); //touchF_NPC_Touch;
#endif
	//	ent->NPC->side = 1;

	ent->client->ps.ping = ent->NPC->stats.reactions * 50;

#ifndef SP_GAME
	//MCG - Begin: NPC hacks
	//FIXME: Set the team correctly
	if (ent->s.NPC_class != CLASS_VEHICLE || level.gametype != GT_SIEGE)
	{
#endif

	//MCG - Begin: NPC hacks
	//FIXME: Set the team correctly
	ent->client->ps.persistant[PERS_TEAM] = ent->client->playerTeam;

#ifdef SP_GAME
	ent->e_UseFunc = useF_NPC_Use;
	ent->e_ThinkFunc = thinkF_NPC_Think;
#else
	}

	ent->use = NPC_Use;
	ent->think = NPC_Think;
#endif
	ent->nextthink = level.time + FRAMETIME + Q_irand(0, 100);

	NPC_SetMiscDefaultData(ent);
#ifdef SP_GAME
	if (ent->health <= 0)
	{
		//ORIGINAL ID: health will count down towards max_health
		ent->health = client->ps.stats[STAT_HEALTH] = ent->max_health;
	}
	else
	{
		client->ps.stats[STAT_HEALTH] = ent->max_health = ent->health;
#else
	G_ScepterNPCSetup(ent);
	if (ent->health <= 0)
	{
		//ORIGINAL ID: health will count down towards max_health
		ent->health = client->ps.stats[STAT_HEALTH] = ent->client->pers.maxHealth;
	}
	else
	{
		client->ps.stats[STAT_HEALTH] = ent->health;
	}

	if (ent->s.shouldtarget)
	{
		ent->maxHealth = ent->health;
		G_ScaleNetHealth(ent);
#endif
	}
	ChangeWeapon(ent, ent->client->ps.weapon); //yes, again... sigh

#ifndef SP_GAME
	//set saber_anim_levelBase
	if (ent->client->saber[0].model[0] && ent->client->saber[1].model[0])
	{
		ent->client->ps.fd.saber_anim_levelBase = ent->client->ps.fd.saberAnimLevel = SS_DUAL;
	}
	else if (ent->client->saber[0].numBlades > 1
		&& WP_SaberCanTurnOffSomeBlades(&ent->client->saber[0]))
	{
		ent->client->ps.fd.saber_anim_levelBase = ent->client->ps.fd.saberAnimLevel = SS_STAFF;
	}
	else if (ent->client->saberStylesKnown)
	{
		// (2026-10-15) the NPC file gave it its styles: start in the one it set last (NPC_ParseParms), else the first known
		int newLevel = ent->client->ps.fd.saberAnimLevel;

		if (!G_ValidSaberStyle(ent, newLevel))
		{
			for (newLevel = SS_FAST; newLevel < SS_NUM_SABER_STYLES; newLevel++)
			{
				if (G_ValidSaberStyle(ent, newLevel))
				{
					break;
				}
			}
			if (newLevel >= SS_NUM_SABER_STYLES)
			{
				newLevel = SS_MEDIUM;
			}
		}
		ent->client->ps.fd.saber_anim_levelBase = ent->client->ps.fd.saberAnimLevel = newLevel;
	}
	else
	{
		// (2026-12-21) no style of his own: by his class and rank, as SP. He got a random one of all seven, the dual and the
		// staff style too, and the AI does not switch away from these two: many with a single saber stood in the staff style
		const int style = npc_start_saber_style(ent);

		ent->client->ps.fd.saberAnimLevel = style;
		ent->client->ps.fd.saber_anim_levelBase = style == SS_DUAL || style == SS_STAFF ? style : SS_MEDIUM;
	}
#endif

	if (!(ent->spawnflags & SFB_STARTINSOLID))
	{
		//Not okay to start in solid
		G_CheckInSolid(ent, qtrue);
	}
	VectorClear(ent->NPC->lastClearOrigin);

	//Run a script if you have one assigned to you
	if (G_ActivateBehavior(ent, BSET_SPAWN))
	{
#ifdef SP_GAME
		if (ent->m_iIcarusID != IIcarusInterface::ICARUS_INVALID/*ent->task_manager*/ && !stop_icarus)
		{
			IIcarusInterface::GetIcarus()->Update(ent->m_iIcarusID);
		}
#else
		trap->ICARUS_MaintainTaskManager(ent->s.number);
#endif
	}

	VectorCopy(ent->SHR_currentOrigin, ent->client->renderInfo.eyePoint);

	// run a client frame to drop exactly to the floor,
	// initialize animations and other things
	memset(&ucmd, 0, sizeof ucmd);
#ifdef SP_GAME
	VectorCopyM(client->pers.cmd_angles, ucmd.angles);
#else
	//_VectorCopy( client->pers.cmd_angles, ucmd.angles );
	VectorCopyM(client->pers.cmd.angles, ucmd.angles);
#endif

	ent->client->ps.groundEntityNum = ENTITYNUM_NONE;

	if (ent->NPC->aiFlags & NPCAI_MATCHPLAYERWEAPON)
	{
#ifdef SP_GAME
		G_MatchPlayerWeapon(ent);
	}
#else
		//G_MatchPlayerWeapon( ent );
		//rwwFIXMEFIXME: Use this? Probably doesn't really matter for MP.
	}

	// (2026-12-22) as in SP, where a client frame is never longer than 200 ms: this one stamped 0 left his clock a second
	// behind, and Pmove, which catches up with up to 1000 ms, let him run that second in his next frame - who had
	// somewhere to go when he spawned jumped 150 to 235 units at once (prisoners of artus_topside: one over an edge)
	ucmd.serverTime = level.time - 50; // (the stamp of an NPC's own commands, NPC_Think)
	ent->client->ps.commandTime = ucmd.serverTime - 200;
#endif

	ClientThink(ent->s.number, &ucmd);

	SHR_LinkEntity(ent);

#ifdef SP_GAME
	if (ent->client->playerTeam == TEAM_ENEMY || ent->client->playerTeam == TEAM_FREE)
	{
#else
	if (ent->client->playerTeam == NPCTEAM_ENEMY)
	{
#endif
		//valid enemy spawned
		if (!(ent->spawnflags & SFB_CINEMATIC) && ent->NPC->behaviorState != BS_CINEMATIC)
		{
			//not a cinematic enemy
			if (g_entities[0].client)
			{
#ifdef SP_GAME
				g_entities[0].client->sess.missionStats.enemiesSpawned++;
			}
		}
	}

	// a vehicle: give it its droid unit (R2/R5) if the model and .veh want one (as MP)
	if (ent->m_pVehicle)
	{
		NPC_SpawnDroidUnit(ent);
	}
}
#else
				//g_entities[0].client->sess.missionStats.enemiesSpawned++;
				//rwwFIXMEFIXME: Do something here? And this is a rather strange place to be storing
				//this sort of data.
			}
		}
	}
	ent->waypoint = ent->NPC->homeWp = WAYPOINT_NONE;

	if (ent->m_pVehicle)
	{
		//a vehicle
		//check for droidunit
		if (ent->m_pVehicle->m_iDroidUnitTag != -1)
		{
			char* droidNPCType = NULL;
			if (ent->model2
				&& ent->model2[0])
			{
				//specified on the NPC_Vehicle spawner ent
				droidNPCType = ent->model2;
			}
			else if (ent->m_pVehicle->m_pVehicleInfo->droidNPC
				&& ent->m_pVehicle->m_pVehicleInfo->droidNPC[0])
			{
				//specified in the vehicle's .veh file
				droidNPCType = ent->m_pVehicle->m_pVehicleInfo->droidNPC;
			}

			if (droidNPCType != NULL)
			{
				if (Q_stricmp("random", droidNPCType) == 0
					|| Q_stricmp("default", droidNPCType) == 0)
				{
					//use default - R2D2 or R5D2
					if (Q_irand(0, 1))
					{
						droidNPCType = "r2d2";
					}
					else
					{
						droidNPCType = "r5d2";
					}
				}
				gentity_t* droidEnt = NPC_SpawnType(ent, droidNPCType, NULL, qfalse);
				if (droidEnt != NULL)
				{
					if (droidEnt->client)
					{
						droidEnt->client->ps.m_iVehicleNum =
							droidEnt->s.m_iVehicleNum =
							//droidEnt->s.otherentityNum2 =
							droidEnt->s.owner =
							droidEnt->r.ownerNum = ent->s.number;
						ent->m_pVehicle->m_pDroidUnit = (bgEntity_t*)droidEnt;
						//set team
						droidEnt->alliedTeam = ent->alliedTeam;
						droidEnt->teamnodmg = ent->teamnodmg;
						droidEnt->client->sess.sessionTeam = ent->client->sess.sessionTeam;
						droidEnt->client->ps.persistant[PERS_TEAM] = ent->client->ps.persistant[PERS_TEAM];
						//position
						VectorCopy(ent->r.currentOrigin, droidEnt->s.origin);
						VectorCopy(ent->r.currentOrigin, droidEnt->client->ps.origin);
						G_SetOrigin(droidEnt, droidEnt->s.origin);
						trap->LinkEntity((sharedEntity_t*)droidEnt);
						VectorCopy(ent->r.currentAngles, droidEnt->s.angles);
						G_SetAngles(droidEnt, droidEnt->s.angles);
						if (droidEnt->NPC)
						{
							droidEnt->NPC->desiredYaw = droidEnt->s.angles[YAW];
							droidEnt->NPC->desiredPitch = droidEnt->s.angles[PITCH];
						}
						droidEnt->flags |= FL_UNDYING;
					}
					else
					{
						//wtf?
						G_FreeEntity(droidEnt);
					}
				}
			}
		}
	}
}

gNPC_t* gNPCPtrs[MAX_GENTITIES];

static gNPC_t* New_NPC_t(const int entNum)
{
	if (!gNPCPtrs[entNum])
	{
		gNPCPtrs[entNum] = (gNPC_t*)BG_Alloc(sizeof(gNPC_t));
	}

	gNPC_t* ptr = gNPCPtrs[entNum];

	if (ptr)
	{
		// clear it...
		//
		memset(ptr, 0, sizeof * ptr);
	}

	return ptr;
}
#endif

static void NPC_DefaultScriptFlags(const gentity_t* ent)
{
	if (!ent || !ent->NPC)
	{
		return;
	}
	//Set up default script flags
	ent->NPC->scriptFlags = SCF_CHASE_ENEMIES | SCF_LOOK_FOR_ENEMIES;
}

#ifdef SP_GAME
constexpr auto MAX_SAFESPAWN_ENTS = 4;

static bool NPC_SafeSpawn(const gentity_t* ent, const float safeRadius)
{
	gentity_t* radius_ents[MAX_SAFESPAWN_ENTS] = {};
	vec3_t safeMins{}, safeMaxs{};
	const float safeRadiusSquared = safeRadius * safeRadius;
	int i = 0;

	if (!ent)
	{
		return false;
#else
/*
-------------------------
NPC_Spawn_Go
-------------------------
*/
extern void G_CreateAnimalNPC(Vehicle_t** p_veh, const char* strAnimalType);
extern void G_CreateSpeederNPC(Vehicle_t** p_veh, const char* strType);
extern void G_CreateWalkerNPC(Vehicle_t** p_veh, const char* strAnimalType);
extern void G_CreateFighterNPC(Vehicle_t** p_veh, const char* strType);

#define TURN_ON				0x00000000
#define TURN_OFF			0x00000100
#define MAX_SAFESPAWN_ENTS 4

static qboolean NPC_SafeSpawn(const gentity_t* ent, const float safeRadius)
{
	int radius_ents[MAX_SAFESPAWN_ENTS] = { 0 };
	vec3_t safeMins = { 0 }, safeMaxs = { 0 };
	int i = 0;
	const float safeRadiusSquared = safeRadius * safeRadius;

	if (!ent)
	{
		return qfalse;
#endif
	}

	//Setup the bbox to search in
	for (i = 0; i < 3; i++)
	{
		safeMins[i] = ent->SHR_currentOrigin[i] - safeRadius;
		safeMaxs[i] = ent->SHR_currentOrigin[i] + safeRadius;
	}

	//Get a number of entities in a given space
#ifdef SP_GAME
	const int num_ents = gi.EntitiesInBox(safeMins, safeMaxs, radius_ents, MAX_SAFESPAWN_ENTS);

	for (i = 0; i < num_ents; i++)
	{
		if (!radius_ents[i])
			continue;
		//Don't consider self
		if (radius_ents[i] == ent)
			continue;

		if (radius_ents[i]->NPC && radius_ents[i]->health == 0)
		{
			// ignore dead guys
			continue;
		}

		const float distance = DistanceSquared(ent->currentOrigin, radius_ents[i]->currentOrigin);

		//Found one too close to us
		if (distance < safeRadiusSquared)
		{
			return false;
		}
	}
	return true;
}

/*
-------------------------
NPC_Spawn_Go
-------------------------
*/

gentity_t* NPC_Spawn_Do(gentity_t* ent, const qboolean fullSpawnNow)
{
	vec3_t saveOrg = {};
#else
	const int num_ents = trap->EntitiesInBox(safeMins, safeMaxs, radius_ents, MAX_SAFESPAWN_ENTS);

	for (i = 0; i < num_ents; i++)
	{
		const gentity_t* FoundEnt = &g_entities[radius_ents[i]];

		//Don't consider self
		if (FoundEnt == ent)
			continue;

		if (FoundEnt->NPC && FoundEnt->health <= 0)
		{
			// ignore dead guys
			continue;
		}

		const float distance = DistanceSquared(ent->r.currentOrigin, FoundEnt->r.currentOrigin);

		//Found one too close to us
		if (distance < safeRadiusSquared)
		{
			return qfalse;
		}
	}
	return qtrue;
}

extern void G_MissionStateNPCSpawned(const gentity_t* spawner, gentity_t* npc);
extern qboolean G_MissionStateSpawnBlocked(const gentity_t* spawner);
gentity_t* NPC_Spawn_Do(gentity_t* ent)
{
	vec3_t saveOrg = { 0 };

	if (level.gametype == GT_SINGLE_PLAYER && ent->missionSpawnIndex > 0)
	{
		// Missions: a map start that went back to a checkpoint - what the map's start spawned then is there already
		if (G_MissionStateSpawnBlocked(ent))
		{
			return NULL;
		}
	}
#endif

	if (ent->spawnflags & 4096)
	{
		if (!NPC_SafeSpawn(ent, 64))
		{
			return NULL;
		}
	}

	//Test for drop to floor
	if (ent->spawnflags & NSF_DROP_TO_FLOOR)
	{
#ifdef SP_GAME
		trace_t tr;
#else
		trace_t tr = { 0 };
#endif
		vec3_t bottom = { 0 };

		VectorCopy(ent->SHR_currentOrigin, saveOrg);
		VectorCopy(ent->SHR_currentOrigin, bottom);
		bottom[2] = MIN_WORLD_COORD;
		SHR_Trace(&tr, ent->SHR_currentOrigin, ent->SHR_mins, ent->SHR_maxs, bottom, ent->s.number, MASK_NPCSOLID);
		if (!tr.allsolid && !tr.startsolid && tr.fraction < 1.0)
		{
			G_SetOrigin(ent, tr.endpos);
		}
	}

	//Check the spawner's count
	if (ent->count != -1)
	{
		ent->count--;

		if (ent->count <= 0)
		{
#ifdef SP_GAME
			ent->e_UseFunc = useF_NULL; //never again
#else
			ent->use = 0; //never again
#endif
			//will be removed below
		}
	}

	gentity_t* newent = G_Spawn();

	if (newent == NULL)
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_RED"ERROR: NPC G_Spawn failed\n");

		if (ent->spawnflags & NSF_DROP_TO_FLOOR)
		{
			G_SetOrigin(ent, saveOrg);
		}
		return nullptr;
	}

	newent->client = static_cast<gclient_t*>(gi.Malloc(sizeof(gclient_t), TAG_G_ALLOC, qtrue));

	newent->svFlags |= SVF_NPC;
	newent->fullName = ent->fullName;
#else
		Com_Printf(S_COLOR_RED "ERROR: NPC G_Spawn failed\n");
		return NULL;
	}

	newent->fullName = ent->fullName;

	newent->NPC = New_NPC_t(newent->s.number);
	if (newent->NPC == NULL)
	{
		Com_Printf(S_COLOR_RED "ERROR: NPC G_Alloc NPC failed\n");
		goto finish;
		//	return NULL;
	}

	G_CreateFakeClient(newent->s.number, &newent->client);

	newent->NPC->tempGoal = G_Spawn();

	if (newent->NPC->tempGoal == NULL)
	{
		newent->NPC = NULL;
		goto finish;
		//	return NULL;
	}

	newent->NPC->tempGoal->classname = "NPC_goal";
	newent->NPC->tempGoal->parent = newent;
	newent->NPC->tempGoal->r.svFlags |= SVF_NOCLIENT;

	if (newent->client == NULL)
	{
		Com_Printf(S_COLOR_RED "ERROR: NPC BG_Alloc client failed\n");
		goto finish;
		//	return NULL;
	}

	memset(newent->client, 0, sizeof * newent->client);

	//Assign the pointer for bg entity access
	newent->playerState = &newent->client->ps;
#endif

	//==NPC_Connect( newent, net_name );===================================

	if (ent->NPC_type == NULL)
	{
		ent->NPC_type = "random";
#ifdef SP_GAME
		newent->NPC_type = "random";
	}
	else
	{
		newent->NPC_type = Q_strlwr(G_NewString(ent->NPC_type)); //get my own copy so i can free it when i die
	}

	newent->NPC = static_cast<gNPC_t*>(gi.Malloc(sizeof(gNPC_t), TAG_G_ALLOC, qtrue));

	newent->NPC->tempGoal = G_Spawn();

	newent->NPC->tempGoal->classname = "NPC_goal";
	newent->NPC->tempGoal->owner = newent;
	newent->NPC->tempGoal->svFlags |= SVF_NOCLIENT;
#else
	}
	else
	{
		ent->NPC_type = Q_strlwr(G_NewString(ent->NPC_type));
	}
#endif

	//==NPC_Connect( newent, net_name );===================================

	if (ent->SHR_svFlags & SVF_NO_BASIC_SOUNDS)
	{
		newent->SHR_svFlags |= SVF_NO_BASIC_SOUNDS;
	}
	if (ent->SHR_svFlags & SVF_NO_COMBAT_SOUNDS)
	{
		newent->SHR_svFlags |= SVF_NO_COMBAT_SOUNDS;
	}
	if (ent->SHR_svFlags & SVF_NO_EXTRA_SOUNDS)
	{
		newent->SHR_svFlags |= SVF_NO_EXTRA_SOUNDS;
	}

	if (ent->message)
	{
		//has a key
#ifdef SP_GAME
		newent->message = G_NewString(ent->message); //copy the key name
#else
		newent->message = ent->message; //transfer the key name
#endif
		newent->flags |= FL_NO_KNOCKBACK; //don't fall off ledges
#ifdef SP_GAME
	}

	if (ent->radarIcon && ent->radarIcon[0])
	{
		newent->svFlags |= SVF_BROADCAST;
		newent->s.eFlags2 |= EF2_RADAROBJECT;
		newent->s.radarIcon = G_IconIndex(ent->radarIcon);
#else
		newent->client->ps.generic1 = 100;
#endif
	}

	// If this is a vehicle we need to see what kind it is so we properlly allocate it.
	if (Q_stricmp(ent->classname, "NPC_Vehicle") == 0)
	{
		// Get the vehicle entry index.
#ifdef SP_GAME
		const int iVehIndex = BG_VehicleGetIndex(newent->NPC_type);

		if (iVehIndex == -1)
		{
			Com_Printf(S_COLOR_RED"ERROR: Attempting to Spawn an unrecognized Vehicle! - %s\n", newent->NPC_type);
			G_FreeEntity(newent);
			if (ent->spawnflags & NSF_DROP_TO_FLOOR)
			{
				G_SetOrigin(ent, saveOrg);
			}
			return nullptr;
		}
		newent->soundSet = G_NewString(ent->soundSet); //get my own copy so i can free it when i die
#else
		const int iVehIndex = BG_VehicleGetIndex(ent->NPC_type);

		if (iVehIndex == VEHICLE_NONE)
		{
			G_FreeEntity(newent);
			//get rid of the spawner, too, I guess
			G_FreeEntity(ent);
			return NULL;
		}
#endif

		// NOTE: If you change/add any of these, update NPC_Spawn_f for the new vehicle you
		// want to be able to spawn in manually.

		// See what kind of vehicle this is and allocate it properly.
		switch (g_vehicleInfo[iVehIndex].type)
		{
		case VH_ANIMAL:
			// Create the animal (making sure all it's data is initialized).
#ifdef SP_GAME
			G_CreateAnimalNPC(&newent->m_pVehicle, newent->NPC_type);
			break;

		case VH_SPEEDER:
			// Create the speeder (making sure all it's data is initialized).
			G_CreateSpeederNPC(&newent->m_pVehicle, newent->NPC_type);
			break;

		case VH_FIGHTER:
			// Create the fighter (making sure all it's data is initialized).
			G_CreateFighterNPC(&newent->m_pVehicle, newent->NPC_type);
			break;
		case VH_WALKER:
			// Create the animal (making sure all it's data is initialized).
			G_CreateWalkerNPC(&newent->m_pVehicle, newent->NPC_type);
			break;

		default:
			Com_Printf(S_COLOR_RED"ERROR: Attempting to Spawn an unrecognized Vehicle Type! - %s\n", newent->NPC_type);
			G_FreeEntity(newent);
			if (ent->spawnflags & NSF_DROP_TO_FLOOR)
			{
				G_SetOrigin(ent, saveOrg);
			}
			return nullptr;
		}

		//grab this from the spawner
		if (ent->spawnflags & 1)
		{
			//wants to explode when not in vis of player
			newent->endFrame = ent->endFrame;
		}

		// Setup the vehicle.
		newent->m_pVehicle->m_pParentEntity = newent;
#else
			G_CreateAnimalNPC(&newent->m_pVehicle, ent->NPC_type);
			break;
		case VH_SPEEDER:
			// Create the speeder (making sure all it's data is initialized).
			G_CreateSpeederNPC(&newent->m_pVehicle, ent->NPC_type);
			break;
		case VH_FIGHTER:
			// Create the fighter (making sure all it's data is initialized).
			G_CreateFighterNPC(&newent->m_pVehicle, ent->NPC_type);
			break;
		case VH_WALKER:
			// Create the walker (making sure all it's data is initialized).
			G_CreateWalkerNPC(&newent->m_pVehicle, ent->NPC_type);
			break;

		default:
			Com_Printf(S_COLOR_RED "ERROR: Couldn't spawn NPC %s\n", ent->NPC_type);
			G_FreeEntity(newent);
			//get rid of the spawner, too, I guess
			G_FreeEntity(ent);
			return NULL;
		}

		assert(newent->m_pVehicle &&
			newent->m_pVehicle->m_pVehicleInfo &&
			newent->m_pVehicle->m_pVehicleInfo->Initialize);

		//set up my happy prediction hack
		newent->m_pVehicle->m_vOrientation = &newent->client->ps.vehOrientation[0];

		// Setup the vehicle.
		newent->m_pVehicle->m_pParentEntity = (bgEntity_t*)newent;
#endif
		newent->m_pVehicle->m_pVehicleInfo->Initialize(newent->m_pVehicle);

#ifndef SP_GAME
		//cache all the assets
		newent->m_pVehicle->m_pVehicleInfo->RegisterAssets(newent->m_pVehicle);
#endif
		//set the class
		newent->client->NPC_class = CLASS_VEHICLE;
		if (g_vehicleInfo[iVehIndex].type == VH_FIGHTER)
		{
			//FIXME: EXTERN!!!
#ifdef SP_GAME
			newent->flags |= FL_NO_KNOCKBACK | FL_SHIELDED; //don't get pushed around, blasters bounce off
#else
			newent->flags |= FL_NO_KNOCKBACK | FL_SHIELDED | FL_DMG_BY_HEAVY_WEAP_ONLY;
#endif
			//don't get pushed around, blasters bounce off, only damage from heavy weaps
		}
		//WTF?!!! Ships spawning in pointing straight down!
		//set them up to start landed
		newent->m_pVehicle->m_vOrientation[YAW] = ent->s.angles[YAW];
		newent->m_pVehicle->m_vOrientation[PITCH] = newent->m_pVehicle->m_vOrientation[ROLL] = 0.0f;
		G_SetAngles(newent, newent->m_pVehicle->m_vOrientation);
		SetClientViewAngle(newent, newent->m_pVehicle->m_vOrientation);

		//For SUSPEND spawnflag, the amount of time to drop like a rock after SUSPEND turns off
		newent->fly_sound_debounce_time = ent->fly_sound_debounce_time;

		//for no-pilot-death delay
		newent->damage = ent->damage;

		//no-pilot-death distance
		newent->speed = ent->speed;

#ifndef SP_GAME
		//for veh transfer all healy stuff
		newent->healingclass = ent->healingclass;
		newent->healingsound = ent->healingsound;
		newent->healingrate = ent->healingrate;
#endif

		newent->model2 = ent->model2; //for droidNPC
	}
	else
	{
		newent->client->ps.weapon = WP_NONE; //init for later check in NPC_Begin
	}

#ifdef SP_GAME
	newent->classname = "NPC";
#endif
	VectorCopy(ent->s.origin, newent->s.origin);
	VectorCopy(ent->s.origin, newent->client->ps.origin);
	VectorCopy(ent->s.origin, newent->SHR_currentOrigin);
	G_SetOrigin(newent, ent->s.origin); //just to be sure!
	//NOTE: on vehicles, anything in the .npc file will STOMP data on the NPC that's set by the vehicle
	if (!NPC_ParseParms(ent->NPC_type, newent))
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_RED "ERROR: Couldn't spawn NPC %s\n", ent->NPC_type);
		G_FreeEntity(newent);
		if (ent->spawnflags & NSF_DROP_TO_FLOOR)
		{
			G_SetOrigin(ent, saveOrg);
		}
#else
		Com_Printf(S_COLOR_RED "ERROR: Couldn't spawn NPC %s\n", ent->NPC_type);
		G_FreeEntity(newent);
		//get rid of the spawner, too, I guess
		G_FreeEntity(ent);
#endif
		return NULL;
	}

	if (ent->NPC_type)
	{
		if (!Q_stricmp(ent->NPC_type, "player"))
		{
			// Or check NPC_type against player's NPC_type?
			newent->NPC->aiFlags |= NPCAI_MATCHPLAYERWEAPON;
		}
		else if (!Q_stricmp(ent->NPC_type, "test"))
		{
			for (int n = 0; n < 1; n++)
			{
#ifdef SP_GAME
				if (!(g_entities[n].svFlags & SVF_NPC) && g_entities[n].client)
				{
#else
				if (g_entities[n].s.eType != ET_NPC && g_entities[n].client)
				{
#endif
					VectorCopy(g_entities[n].s.origin, newent->s.origin);
#ifdef SP_GAME
					newent->client->playerTeam = g_entities[n].client->playerTeam;
#else
					newent->client->playerTeam = newent->s.teamowner = g_entities[n].client->playerTeam;
#endif
					break;
				}
			}
			newent->NPC->defaultBehavior = newent->NPC->behaviorState = BS_WAIT;
#ifdef SP_GAME
		}
	}
	//=====================================================================
	//set the info we want
	newent->health = ent->health;
	newent->wait = ent->wait;

	//copy strings so we can safely free them
	newent->script_targetname = G_NewString(ent->NPC_targetname);
	newent->targetname = G_NewString(ent->NPC_targetname);
	newent->target = G_NewString(ent->NPC_target); //death
	newent->target2 = G_NewString(ent->target2); //knocked out death
	newent->target3 = G_NewString(ent->target3); //???
	newent->target4 = G_NewString(ent->target4); //ffire death
	newent->paintarget = G_NewString(ent->paintarget);
	newent->opentarget = G_NewString(ent->opentarget);
	newent->radius = ent->radius;

	newent->NPC->eventualGoal = ent->enemy;
#else
			newent->classname = "NPC";
		}
	}
	//=====================================================================
	//set the info we want
	if (!newent->health)
	{
		newent->health = ent->health;
	}
	newent->script_targetname = ent->NPC_targetname;
	newent->targetname = ent->NPC_targetname;
	newent->target = ent->NPC_target; //death
	newent->target2 = ent->target2; //knocked out death
	newent->target3 = ent->target3; //???
	newent->target4 = ent->target4; //ffire death
	newent->wait = ent->wait;
	// As SP: the mapper's "radius" of the spawner, the turf a sand creature stays in (0 = none). The NPC file's "height"
	// had been written into this field (NPC_ParseParms; SP keeps it in s.radius), so every sand creature had a turf of
	// its own height, 24 units around its spawn point, and never reached anyone (the team, 2026-12-08).
	newent->radius = ent->radius;
	// As SP: the spawner's bounceCount holds AI flags for its NPC ("nodelay", SP_NPC_spawner)
	newent->NPC->aiFlags |= ent->bounceCount;
#endif

	for (int index = BSET_FIRST; index < NUM_BSETS; index++)
	{
		if (ent->behaviorSet[index])
		{
			newent->behaviorSet[index] = ent->behaviorSet[index];
		}
	}

#ifndef SP_GAME
	newent->classname = "NPC";
	newent->NPC_type = ent->NPC_type;
	trap->UnlinkEntity((sharedEntity_t*)newent);
#endif

	VectorCopy(ent->s.angles, newent->s.angles);
	VectorCopy(ent->s.angles, newent->SHR_currentAngles);
	VectorCopy(ent->s.angles, newent->client->ps.viewangles);
	newent->NPC->desiredYaw = ent->s.angles[YAW];

#ifdef SP_GAME
	//gi.linkentity(newent);  //check: don't need this here?
	newent->spawnflags = ent->spawnflags;

	//==New stuff=====================================================================
	newent->s.eType = ET_PLAYER;
#else
	trap->LinkEntity((sharedEntity_t*)newent);
	newent->spawnflags = ent->spawnflags;

	if (ent->paintarget)
	{
		//safe to point at owner's string since memory is never freed during game
		newent->paintarget = ent->paintarget;
	}
	if (ent->opentarget)
	{
		newent->opentarget = ent->opentarget;
	}

	//==New stuff=====================================================================
	newent->s.eType = ET_NPC; //ET_PLAYER;
#endif

	//FIXME: Call CopyParms
	if (ent->parms)
	{
		for (int parmNum = 0; parmNum < MAX_PARMS; parmNum++)
		{
#ifdef SP_GAME
			if (ent->parms->parm[parmNum] && ent->parms->parm[parmNum][0])
			{
#else
			if (ent->parms->parm[parmNum][0])
			{
#endif
				Q3_SetParm(newent->s.number, parmNum, ent->parms->parm[parmNum]);
			}
		}
	}
	//FIXME: copy cameraGroup, store mine in message or other string field

	//set origin
	newent->s.pos.trType = TR_INTERPOLATE;
	newent->s.pos.trTime = level.time;
	VectorCopy(newent->SHR_currentOrigin, newent->s.pos.trBase);
	VectorClear(newent->s.pos.trDelta);
	newent->s.pos.trDuration = 0;
	//set angles
	newent->s.apos.trType = TR_INTERPOLATE;
	newent->s.apos.trTime = level.time;
#ifdef SP_GAME
	VectorCopy(newent->currentOrigin, newent->s.apos.trBase);
#else
	//VectorCopy( newent->r.currentOrigin, newent->s.apos.trBase );
	//Why was the origin being used as angles? Typo I'm assuming -rww
	VectorCopy(newent->s.angles, newent->s.apos.trBase);
#endif
	VectorClear(newent->s.apos.trDelta);
	newent->s.apos.trDuration = 0;

	newent->NPC->combatPoint = -1;
#ifdef SP_GAME
	newent->NPC->aiFlags |= ent->bounceCount; //ai flags
#endif

	newent->flags |= FL_NOTARGET; //So he's ignored until he's fully spawned
	newent->s.eFlags |= EF_NODRAW; //So he's ignored until he's fully spawned

#ifdef SP_GAME
	if (fullSpawnNow)
	{
		newent->owner = ent->owner;
	}
	else
	{
		newent->e_ThinkFunc = thinkF_NPC_Begin;
		newent->nextthink = level.time + FRAMETIME;
	}
	NPC_DefaultScriptFlags(newent);
#else
	newent->think = NPC_Begin;
	newent->nextthink = level.time + FRAMETIME;
	NPC_DefaultScriptFlags(newent);

	//copy over team variables, too
	newent->s.shouldtarget = ent->s.shouldtarget;
	newent->s.teamowner = ent->s.teamowner;
	newent->alliedTeam = ent->alliedTeam;
	newent->teamnodmg = ent->teamnodmg;

	//allow the NPC's default team to override if the team isn't set and you're in CoOp mode
	if (ent->s.teamowner != TEAM_FREE || level.gametype != GT_SINGLE_PLAYER)
	{
		newent->s.teamowner = ent->s.teamowner;
	}

	if (!newent->message && newent->client->NPC_class == CLASS_IMPERIAL)
	{
		//the imperial model has a key by default, remove it since we don't have a key
		NPC_SetSurfaceOnOff(newent, "l_arm_key", TURN_OFF);
	}

	if (ent->team && ent->team[0])
	{
		//specified team directly?
		newent->client->sess.sessionTeam = atoi(ent->team);
	}
	else if (newent->s.teamowner != TEAM_FREE)
	{
		newent->client->sess.sessionTeam = newent->s.teamowner;
	}
	else if (newent->alliedTeam != TEAM_FREE)
	{
		newent->client->sess.sessionTeam = newent->alliedTeam;
	}
	else if (newent->teamnodmg != TEAM_FREE)
	{
		newent->client->sess.sessionTeam = newent->teamnodmg;
	}
	else
	{
		newent->client->sess.sessionTeam = TEAM_FREE;
	}
	newent->client->ps.persistant[PERS_TEAM] = newent->client->sess.sessionTeam;

	// the client sees the NPC's own team (s.teamowner: the crosshair's green ally / red enemy, the radar) when the map
	// gave it none; NPC_Think keeps it up as scripts or the force change it (2026-11-18). Not siege, vehicles or
	// shouldtarget ones, whose teamowner means a side (and sessionTeam is left as it was).
	if (newent->s.teamowner == TEAM_FREE && level.gametype != GT_SIEGE && !newent->s.shouldtarget
		&& newent->client->NPC_class != CLASS_VEHICLE)
	{
		newent->NPC->teamownerIsTeam = qtrue;
		newent->s.teamowner = newent->client->playerTeam;
	}
#endif

	SHR_LinkEntity(newent);

#ifdef SP_GAME
	if (ent->e_UseFunc == useF_NULL)
	{
#else
	if (level.gametype == GT_SINGLE_PLAYER && ent->missionSpawnIndex > 0)
	{
		// Missions: whose NPC this is (a checkpoint's state brings it back from its spawner, g_missionstate.c)
		G_MissionStateNPCSpawned(ent, newent);
	}

	if (!ent->use)
	{
#endif
		if (ent->target)
		{
			//use any target we're pointed at
			G_UseTargets(ent, ent);
		}
		if (ent->closetarget)
		{
			//last guy should fire this target when he dies
#ifdef SP_GAME
			if (newent->target)
			{
				//zap
				gi.Free(newent->target);
			}
			newent->target = G_NewString(ent->closetarget);
		}
		G_FreeEntity(ent); //bye!
	}
	else if (ent->spawnflags & NSF_DROP_TO_FLOOR)
	{
		G_SetOrigin(ent, saveOrg);
	}
	if (fullSpawnNow)
	{
		NPC_Begin(newent);
	}
#else
			newent->target = ent->closetarget;
		}
		ent->targetname = NULL;
		//why not remove me...?  Because of all the string pointers?  Just do G_NewStrings?
		G_FreeEntity(ent); //bye!
	}

finish:
	if (ent->spawnflags & NSF_DROP_TO_FLOOR)
	{
		G_SetOrigin(ent, saveOrg);
	}
#endif

	// added some attributes initialization
	if (newent && newent->client)
	{
		newent->client->cloakDebReduce = 0;
#ifdef SP_GAME
		newent->client->jetPackDebReduce = 0;
		newent->client->BarrierDebReduce = 0;
#endif

		// saboteur npcs start with cloak
		if (Q_stristr(newent->NPC_type, "saboteur"))
		{
			Saboteur_Cloak(newent);
		}
	}
	return newent;
}

void NPC_Spawn_Go(gentity_t* ent)
{
#ifdef SP_GAME
	NPC_Spawn_Do(ent, qfalse);
}

/*
-------------------------
NPC_ShySpawn
-------------------------
*/

constexpr auto SHY_THINK_TIME = 1000;
constexpr auto SHY_SPAWN_DISTANCE = 128;
#else
	NPC_Spawn_Do(ent);
}

/*
-------------------------
NPC_ShySpawn
-------------------------
*/

#define SHY_THINK_TIME			1000
#define SHY_SPAWN_DISTANCE		128
#endif
#define SHY_SPAWN_DISTANCE_SQR	( SHY_SPAWN_DISTANCE * SHY_SPAWN_DISTANCE )

#ifdef SP_GAME
void NPC_ShySpawn(gentity_t* ent)
{
	ent->nextthink = level.time + SHY_THINK_TIME;
	ent->e_ThinkFunc = thinkF_NPC_ShySpawn;

	if (DistanceSquared(g_entities[0].currentOrigin, ent->currentOrigin) <= SHY_SPAWN_DISTANCE_SQR)
		return;

	if (InFOV(ent, &g_entities[0], 80, 64)) // FIXME: hardcoded fov
		if (NPC_ClearLOS(&g_entities[0], ent->currentOrigin))
			return;

	// 4/18/03 kef -- don't let guys spawn into other guys
	if (ent->spawnflags & 4096)
	{
		if (!NPC_SafeSpawn(ent, 64))
		{
			return;
		}
	}

	ent->e_ThinkFunc = thinkF_NULL;
	ent->nextthink = 0;

	NPC_Spawn_Go(ent);
}
#else
void NPC_ShySpawn(gentity_t* ent)
{
	ent->nextthink = level.time + SHY_THINK_TIME;
	ent->think = NPC_ShySpawn;

	// (SP: the player. Here every player in the game: it appears neither next to one of them nor before his eyes.
	// It asked client 0 only - a slot that can be empty - so it could pop up in front of the other players.)
	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* player = &g_entities[i];

		if (!NPC_SpawnPlayerInGame(player))
		{
			continue;
		}
		if (DistanceSquared(player->r.currentOrigin, ent->r.currentOrigin) <= SHY_SPAWN_DISTANCE_SQR)
			return;

		if (InFOV(ent, player, 80, 64)) // FIXME: hardcoded fov
			if (NPC_ClearLOS2(player, ent->r.currentOrigin))
				return;
	}

	ent->think = 0;
	ent->nextthink = 0;

	NPC_Spawn_Go(ent);
}
#endif

/*
-------------------------
NPC_Spawn
-------------------------
*/

void NPC_Spawn(gentity_t* ent, const gentity_t* other, gentity_t* activator)
{
	//delay before spawning NPC
#ifdef SP_GAME
	if (other->spawnflags & 32)
	{
		ent->enemy = activator;
	}
	if (ent->delay)
	{
		if (ent->spawnflags & 2048) // SHY
			ent->e_ThinkFunc = thinkF_NPC_ShySpawn;
		else
			ent->e_ThinkFunc = thinkF_NPC_Spawn_Go;
#else
	if (ent->delay)
	{
		if (ent->spawnflags & 2048) // SHY
		{
			ent->think = NPC_ShySpawn;
		}
		else
		{
			ent->think = NPC_Spawn_Go;
		}
#endif

		ent->nextthink = level.time + ent->delay;
	}
	else
	{
#ifdef SP_GAME
		if (ent->spawnflags & 2048) // SHY
			NPC_ShySpawn(ent);
		else
			NPC_Spawn_Go(ent);
	}
}

/*QUAKED NPC_spawner (1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY SAFE

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
SAFE - Won't spawn if an entity is within 64 units

NPC_type - name of NPC (in npcs.cfg) to spawn in

targetname - name this NPC goes by for targetting
target - NPC will fire this when it spawns it's last NPC (should this be when the last NPC it spawned dies?)
target2 - Fired by stasis spawners when they try to spawn while their spawner model is broken
target3 - Fired by spawner if they try to spawn and are blocked and have a wait < 0 (removes them)

If targeted, will only spawn a NPC when triggered
count - how many NPCs to spawn (only if targetted) default = 1
delay - how long to wait to spawn after used
wait - if trying to spawn and blocked, how many seconds to wait before trying again (default = 0.5, < 0 = never try again and fire target2)

NPC_targetname - NPC's targetname AND script_targetname
NPC_target - NPC's target to fire when killed
NPC_target2 - NPC's target to fire when knocked out
NPC_target4 - NPC's target to fire when killed by friendly fire
NPC_type - type of NPC ("Borg" (default), "Xian", etc)
health - starting health (default = 100)

"noBasicSounds" - set to 1 to prevent loading and usage of basic sounds (pain, death, etc)
"noCombatSounds" - set to 1 to prevent loading and usage of combat sounds (anger, victory, etc.)
"noExtraSounds" - set to 1 to prevent loading and usage of "extra" sounds (chasing the enemy - detecting them, flanking them... also jedi combat sounds)

spawnscript - default script to run once spawned (none by default)
usescript - default script to run when used (none by default)
awakescript - default script to run once awoken (none by default)
angerscript - default script to run once angered (none by default)
painscript - default script to run when hit (none by default)
fleescript - default script to run when hit and below 50% health (none by default)
deathscript - default script to run when killed (none by default)
These strings can be used to activate behaviors instead of scripts - these are checked
first and so no scripts should be names with these names:
	default - 0: whatever
	idle - 1: Stand around, do abolutely nothing
	roam - 2: Roam around, collect stuff
	walk - 3: Crouch-Walk toward their goals
	run - 4: Run toward their goals
	standshoot - 5: Stay in one spot and shoot- duck when neccesary
	standguard - 6: Wait around for an enemy
	patrol - 7: Follow a path, looking for enemies
	huntkill - 8: Track down enemies and kill them
	evade - 9: Run from enemies
	evadeshoot - 10: Run from enemies, shoot them if they hit you
	runshoot - 11: Run to your goal and shoot enemy when possible
	defend - 12: Defend an entity or spot?
	snipe - 13: Stay hidden, shoot enemy only when have perfect shot and back turned
	combat - 14: Attack, evade, use cover, move about, etc.  Full combat AI - id NPC code
	medic - 15: Go for lowest health buddy, hide and heal him.
	takecover - 16: Find nearest cover from enemies
	getammo - 17: Go get some ammo
	advancefight - 18: Go somewhere and fight along the way
	face - 19: turn until facing desired angles
	wait - 20: do nothing
	formation - 21: Maintain a formation
	crouch - 22: Crouch-walk toward their goals

delay - after spawned or triggered, how many seconds to wait to spawn the NPC
*/
extern qboolean spawning; // the G_Spawn*() functions are valid  (only turned on during one function)
extern void NPC_PrecacheByClassName(const char*);
extern void NPC_PrecacheAnimationCFG(const char* NPC_type);

// ---------------------------------------------------------------------------------------------------------------------
// Force Projection (FP_PROJECTION, light side; ported from MD 9 SP, 2026-11-09)
// The power (ForceProjection, wp_saber.cpp) makes a copy of the player appear: the NPC projection_close / _near / _far
// (ext_data/npcs/projection.npc, levels 1 / 2 / 3: 50 / 75 / 100 health) 96 / 192 / 256 units in front of him, else
// 48 to a side or behind. It looks exactly like him (G_InitPlayerLookFromPlayer, g_client.cpp), is on his team and
// goes for his enemy. It fades: 1 health every 250 ms, and at 1 it is disintegrated (about 12 / 19 / 25 s).
// ---------------------------------------------------------------------------------------------------------------------
extern bool in_camera;

qboolean G_IsForceProjection(const gentity_t* ent)
{
	return ent && ent->client && ent->NPC_type && !Q_stricmpn(ent->NPC_type, "projection_", 11) ? qtrue : qfalse;
}

static qboolean G_ProjectionSpawnSpot(const vec3_t org, const vec3_t fwd, const vec3_t right, const float dist,
	const int skip, vec3_t spot)
{
	const vec3_t mins = { -16, -16, -24 };
	const vec3_t maxs = { 16, 16, 40 };
	vec3_t start = {}, eye = {}, ends[5] = {};
	trace_t tr;

	VectorCopy(org, start);
	start[2] += 8; // off the floor a bit
	VectorCopy(org, eye);
	eye[2] += 32; // about the caster's eyes

	VectorMA(start, dist, fwd, ends[0]); // in front, a little to the left
	VectorMA(ends[0], -8, right, ends[0]);
	VectorMA(start, dist * 0.5f, fwd, ends[1]); // half as far in front
	VectorMA(start, 48, right, ends[2]); // right
	VectorMA(start, -48, right, ends[3]); // left
	VectorMA(start, -48, fwd, ends[4]); // behind

	for (const auto& end : ends)
	{
		// a clear way there for a body
		gi.trace(&tr, start, mins, maxs, end, skip, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0), 0);
		if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
		{
			continue;
		}

		// down onto the floor with the same box, so the copy stands on it (not NSF_DROP_TO_FLOOR: that traces
		// with the spawner's empty box and puts the NPC's origin, its middle, on the floor = feet in the ground)
		vec3_t down = {}, mid = {};
		VectorCopy(tr.endpos, spot);
		VectorCopy(spot, down);
		down[2] -= 128;
		gi.trace(&tr, spot, mins, maxs, down, skip, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0), 0);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
		{
			continue; // no floor under it (a drop) or stuck
		}
		VectorCopy(tr.endpos, spot);

		// the body fits there (NPC clip too), and the caster can see the spot
		gi.trace(&tr, spot, mins, maxs, spot, skip, MASK_NPCSOLID, static_cast<EG2_Collision>(0), 0);
		if (tr.startsolid || tr.allsolid)
		{
			continue;
		}
		VectorCopy(spot, mid);
		mid[2] += 24;
		gi.trace(&tr, eye, nullptr, nullptr, mid, skip, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
		if (tr.startsolid || tr.fraction < 1.0f)
		{
			continue;
		}
		return qtrue;
	}
	return qfalse;
}

void G_SpawnForceProjection(gentity_t* caster)
{
	static const char* const projection_types[NUM_FORCE_POWER_LEVELS] =
	{
		"projection_close", "projection_close", "projection_near", "projection_far"
	};
	static constexpr float projection_dist[NUM_FORCE_POWER_LEVELS] = { 96, 96, 192, 256 };

	if (!caster || !caster->client || caster->health < 1 || in_camera)
	{
		return;
	}

	int lvl = caster->client->ps.forcePowerLevel[FP_PROJECTION];
	if (lvl < FORCE_LEVEL_1)
	{
		return;
	}
	if (lvl > FORCE_LEVEL_3)
	{
		lvl = FORCE_LEVEL_3;
	}

	vec3_t angles = { 0, caster->client->ps.viewangles[YAW], 0 }, fwd = {}, right = {}, spot = {};
	AngleVectors(angles, fwd, right, nullptr);

	if (!G_ProjectionSpawnSpot(caster->currentOrigin, fwd, right, projection_dist[lvl], caster->s.number, spot))
	{
		return; // no room
	}

	gentity_t* spawner = G_Spawn();
	if (!spawner)
	{
		return;
	}
	spawner->classname = "NPC_spawner";
	spawner->NPC_type = const_cast<char*>(projection_types[lvl]); // NPC_Spawn_Do takes its own copy
	spawner->count = 1; // freed by NPC_Spawn_Do
	G_SetOrigin(spawner, spot); // already on the floor (G_ProjectionSpawnSpot)
	VectorCopy(spot, spawner->s.origin); // NPC_Spawn_Do reads s.origin; G_SetOrigin doesn't set it (DH: copy in the map-origin pillar)
	G_SetAngles(spawner, angles);
	VectorCopy(angles, spawner->s.angles);

	NPC_PrecacheAnimationCFG(spawner->NPC_type);

	gentity_t* copy = NPC_Spawn_Do(spawner, qtrue);
	if (!copy)
	{
		G_FreeEntity(spawner); // only freed by NPC_Spawn_Do when the NPC was made
		return;
	}

	// on the caster's side, with his saber skill
	copy->client->playerTeam = caster->client->playerTeam;
	copy->client->enemyTeam = caster->client->enemyTeam;
	for (const int fp : { FP_SABER_OFFENSE, FP_SABER_DEFENSE })
	{
		copy->client->ps.forcePowersKnown |= caster->client->ps.forcePowersKnown & 1 << fp;
		copy->client->ps.forcePowerLevel[fp] = caster->client->ps.forcePowerLevel[fp];
	}
	copy->client->ps.saberAnimLevel = caster->client->ps.saberAnimLevel;

	if (caster->enemy && caster->enemy->inuse && caster->enemy->health > 0 && caster->enemy != copy)
	{
		G_SetEnemy(copy, caster->enemy);
	}

	// nobody sees the caster while it lasts (DH): the NPCs after him go for his copy instead
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* npc = &g_entities[i];

		if (npc != copy && npc->inuse && npc->NPC && npc->client && npc->health > 0 && npc->enemy == caster)
		{
			G_ClearEnemy(npc);
			if (npc->client->playerTeam != copy->client->playerTeam)
			{
				G_SetEnemy(npc, copy);
			}
		}
	}

	TIMER_Set(copy, "projectionFade", 250);
}

// disintegrated, as the charged disruptor kill (a saber is never dropped, a gun isn't with MOD_SNIPER)
static void G_ForceProjectionVanish(gentity_t* ent)
{
	G_Damage(ent, nullptr, nullptr, nullptr, ent->currentOrigin, 100000, DAMAGE_NO_PROTECTION | DAMAGE_NO_KNOCKBACK,
		MOD_SNIPER);
}

void G_ForceProjectionThink(gentity_t* ent)
{
	if (ent->health <= 0)
	{
		return;
	}

	const gentity_t* caster = &g_entities[0];
	if (!caster->client || caster->health <= 0 || !(caster->client->ps.forcePowersActive & 1 << FP_PROJECTION))
	{
		G_ForceProjectionVanish(ent); // the power's time is up (DH): it goes with it
		return;
	}

	// never goes for the player (a stray hit, a sound)
	if (ent->enemy == caster)
	{
		G_ClearEnemy(ent);
	}

	if (!TIMER_Done(ent, "projectionFade"))
	{
		return;
	}
	TIMER_Set(ent, "projectionFade", 250);

	if (ent->health > 1)
	{
		ent->health--;
		ent->client->ps.stats[STAT_HEALTH] = ent->health;
		return;
	}

	G_ForceProjectionVanish(ent); // faded out
}

void SP_NPC_spawner(gentity_t* self)
{
	float fDelay = 0.0f;

	if (!self->count)
	{
		self->count = 1;
	}

	self->bounceCount = 0;
#else
		if (ent->spawnflags & 2048) // SHY
		{
			NPC_ShySpawn(ent);
		}
		else
		{
			NPC_Spawn_Do(ent);
		}
	}
}

/*QUAKED NPC_spawner (1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

NPC_type - name of NPC (in npcs.cfg) to spawn in

targetname - name this NPC goes by for targetting
target - NPC will fire this when it spawns it's last NPC (should this be when the last NPC it spawned dies?)
target2 - Fired by stasiss spawners when they try to spawn while their spawner model is broken
target3 - Fired by spawner if they try to spawn and are blocked and have a wait < 0 (removes them)

If targeted, will only spawn a NPC when triggered
count - how many NPCs to spawn (only if targetted) default = 1
delay - how long to wait to spawn after used
wait - if trying to spawn and blocked, how many seconds to wait before trying again (default = 0.5, < 0 = never try again and fire target2)

NPC_targetname - NPC's targetname AND script_targetname
NPC_target - NPC's target to fire when killed
NPC_target2 - NPC's target to fire when knocked out
NPC_target4 - NPC's target to fire when killed by friendly fire
NPC_type - type of NPC ("Borg" (default), "Xian", etc)
health - starting health (default = 100)

spawnscript - default script to run once spawned (none by default)
usescript - default script to run when used (none by default)
awakescript - default script to run once awoken (none by default)
angerscript - default script to run once angered (none by default)
painscript - default script to run when hit (none by default)
fleescript - default script to run when hit and below 50% health (none by default)
deathscript - default script to run when killed (none by default)
These strings can be used to activate behaviors instead of scripts - these are checked
first and so no scripts should be names with these names:
	default - 0: whatever
	idle - 1: Stand around, do abolutely nothing
	roam - 2: Roam around, collect stuff
	walk - 3: Crouch-Walk toward their goals
	run - 4: Run toward their goals
	standshoot - 5: Stay in one spot and shoot- duck when neccesary
	standguard - 6: Wait around for an enemy
	patrol - 7: Follow a path, looking for enemies
	huntkill - 8: Track down enemies and kill them
	evade - 9: Run from enemies
	evadeshoot - 10: Run from enemies, shoot them if they hit you
	runshoot - 11: Run to your goal and shoot enemy when possible
	defend - 12: Defend an entity or spot?
	snipe - 13: Stay hidden, shoot enemy only when have perfect shot and back turned
	combat - 14: Attack, evade, use cover, move about, etc.  Full combat AI - id NPC code
	medic - 15: Go for lowest health buddy, hide and heal him.
	takecover - 16: Find nearest cover from enemies
	getammo - 17: Go get some ammo
	advancefight - 18: Go somewhere and fight along the way
	face - 19: turn until facing desired angles
	wait - 20: do nothing
	formation - 21: Maintain a formation
	crouch - 22: Crouch-walk toward their goals

delay - after spawned or triggered, how many seconds to wait to spawn the NPC

showhealth - set to 1 to show health bar on this entity when crosshair is over it

teamowner - crosshair shows green for this team, red for opposite team
	0 - none
	1 - red
	2 - blue

teamuser - only this team can use this NPC
	0 - none
	1 - red
	2 - blue

teamnodmg - team that NPC does not take damage from (turrets and other auto-defenses that have "alliedTeam" set to this team won't target this NPC)
	0 - none
	1 - red
	2 - blue

"noBasicSounds" - set to 1 to prevent loading and usage of basic sounds (pain, death, etc)
"noCombatSounds" - set to 1 to prevent loading and usage of combat sounds (anger, victory, etc.)
"noExtraSounds" - set to 1 to prevent loading and usage of "extra" sounds (chasing the enemy - detecting them, flanking them... also jedi combat sounds)
*/
extern void NPC_PrecacheAnimationCFG(const char* npc_type);
void NPC_Precache(gentity_t* spawner);

static void NPC_PrecacheType(char* NPC_type)
{
	gentity_t* fakespawner = G_Spawn();
	if (fakespawner)
	{
		fakespawner->NPC_type = NPC_type;
		NPC_Precache(fakespawner);
		//NOTE: does the spawner have to stay around to send any precached info to the clients...?
		G_FreeEntity(fakespawner);
	}
}

extern void NPC_PrecacheByClassName(const char* type);
extern void Precashe_Key(void);

/*
-------------------------
Missions: cutscene-only actors never spawn (DH 2026-11-03)

A cutscene in a mission is not shown in co-op (g_ICARUScb.c), so the NPCs that only play in a map's start cutscene (Kyle and the
masters at academy1, the fake players...) would just stand there. ext_data/mission_cutscene_actors.dat lists them per
map: <map> NPC_targetname ... (built from the campaign scripts: named by the start cutscene's scripts only, targeted by
no entity, their killing fires nothing; only maps whose start cutscene has a skip script). A listed spawner whose killing
fires something is kept all the same.
-------------------------
*/
#define MISSION_ACTORS_FILE		"ext_data/mission_cutscene_actors.dat"
#define MISSION_ACTORS_MAXSIZE	16384
extern qboolean G_MissionShowsCutscenes(void);

extern qboolean G_MissionSolo(void);

static qboolean NPC_MissionCutsceneActor(const gentity_t* self)
{
	static char buf[MISSION_ACTORS_MAXSIZE];
	static int loadedLevel = -1;
	char mapname[MAX_QPATH] = { 0 };
	char* s = NULL;

	if (level.gametype != GT_SINGLE_PLAYER || !self->NPC_targetname || !self->NPC_targetname[0])
	{
		return qfalse;
	}
	// (Jace 2026-12-17: a SOLO game only - G_MissionSolo, not md_soloGame: a server made in the menu or the launcher with
	// only the host in it was taken as solo, its cutscenes and their actors were on)
	if (G_MissionShowsCutscenes() || G_MissionSolo())
	{
		return qfalse; // (2026-12-12: the cutscenes are watched - g_missionCutscenes 1, g_mdMapCutscenes on an md_ map, a solo game: G_MissionSoloThink -
		// so they have their actors; without them the start cutscene's camera never went off)
	}
	if (G_SpawnString("deathtarget", "", &s) && s[0] || self->target && self->target[0]
		|| self->target2 && self->target2[0])
	{
		return qfalse;
	}

	if (loadedLevel != level.startTime)
	{
		fileHandle_t f = 0;
		const int len = trap->FS_Open(MISSION_ACTORS_FILE, &f, FS_READ);
		loadedLevel = level.startTime;
		buf[0] = 0;
		if (f)
		{
			if (len > 0 && len < (int)sizeof buf)
			{
				trap->FS_Read(buf, len, f);
				buf[len] = 0;
			}
			trap->FS_Close(f);
		}
	}
	if (!buf[0])
	{
		return qfalse;
	}

	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	const char* p = buf;
	while (1)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			return qfalse;
		}
		if (Q_stricmp(token, mapname))
		{
			SkipRestOfLine(&p);
			continue;
		}
		while ((token = COM_ParseExt(&p, qfalse))[0])
		{
			if (!Q_stricmp(token, self->NPC_targetname))
			{
				return qtrue;
			}
		}
		return qfalse;
	}
}

void SP_NPC_spawner(gentity_t* self)
{
	int fDelay = 0;

	if (NPC_MissionCutsceneActor(self))
	{
		// (Missions: an NPC only the start cutscene uses, above)
		self->think = G_FreeEntity;
		self->nextthink = level.time;
		return;
	}

	// (Missions, DH 2026-12-10: every NPC of the map spawns, as in SP - g_allowNPC 0 kept only the ones a script or a
	// counter needs, 39 of kejim_post's 128, half the level was empty. That g_allowNPC 0 stood in his MP profile.)
	if (level.gametype != GT_SINGLE_PLAYER) //not single player so no npcs
	{
		self->think = G_FreeEntity;
		self->nextthink = level.time;
		return;
	}
	// (2026-11-25, Jace: the per-map NPC bans here - t1_fatal, t3_hevil, vjun3, t3_rift, t1_rail, t1_sour, t2_rouge,
	// t3_byss - were old crash workarounds for problems that no longer exist: gone, every NPC of the map spawns)

	if (!self->fullName || !self->fullName[0])
	{
		//FIXME: make an index into an external string table for localization
		self->fullName = NPC_DEFAULT_FULLNAME;
	}

	if (!self->count)
	{
		self->count = 1;
	}
#endif

	{
		//Stop loading of certain extra sounds
		static int garbage;
		//Stop loading of certain extra sounds
		if (G_SpawnInt("noBasicSounds", "0", &garbage))
		{
			self->SHR_svFlags |= SVF_NO_BASIC_SOUNDS;
		}
		if (G_SpawnInt("noCombatSounds", "0", &garbage))
		{
			self->SHR_svFlags |= SVF_NO_COMBAT_SOUNDS;
		}
		if (G_SpawnInt("noExtraSounds", "0", &garbage))
		{
			self->SHR_svFlags |= SVF_NO_EXTRA_SOUNDS;
		}
#ifndef SP_GAME
		// As SP: "nodelay" on a Reborn or a cultist - he attacks at once, without the wait before a duel.
		// (bounceCount goes into the spawned NPC's aiFlags, NPC_Spawn_Do; a map's "bouncecount" key is not for NPCs)
		self->bounceCount = 0;
#endif
		if (G_SpawnInt("nodelay", "0", &garbage))
		{
			self->bounceCount |= NPCAI_NO_JEDI_DELAY;
		}
	}

	if (!self->wait)
	{
		self->wait = 500;
	}
	else
	{
#ifdef SP_GAME
		self->wait *= 1000; //1 = 1 msec, 1000 = 1 sec
	}

	G_SpawnFloat("delay", "0", &fDelay);
	if (fDelay)
	{
		self->delay = ceil(1000.0f * fDelay); //1 = 1 msec, 1000 = 1 sec
	}

	if (self->delay > 0)
	{
		self->svFlags |= SVF_NPC_PRECACHE;
	}

	if (self->radarIcon && self->radarIcon[0])
	{
		G_IconIndex(self->radarIcon);
#else
		if (!(self->spawnflags & 65536)) // dont multiply if has this flag
		{
			self->wait *= 1000; //1 = 1 msec, 1000 = 1 sec
		}
	}
	// As SP: the seconds become milliseconds once (2026-12-12). A second "wait *= 1000" here made the half second an
	// NPC waits when his spot is taken (NPC_Begin) 500 s, and a map's own wait a thousand times its seconds: an NPC
	// that spawned onto one of his squad came only after eight minutes (ns_starpad: the hangar squads 2 and 3, 8 units
	// apart - Lando's path counters never got their deaths, he never went into the ship, the fuel panels stayed off)

	self->spawnflags |= 65536;

	G_SpawnInt("showhealth", "0", &fDelay);
	if (fDelay)
	{
		self->s.shouldtarget = qtrue;
#endif
	}

	//We have to load the animation.cfg now because spawnscripts are going to want to set anims and we need to know their length and if they're valid
	NPC_PrecacheAnimationCFG(self->NPC_type);

#ifdef SP_GAME
	if (self->targetname)
	{
		//Wait for triggering
		self->e_UseFunc = useF_NPC_Spawn;
#else
	//rww - can't cheat and do this on the client like in SP, so I'm doing this.
	NPC_Precache(self);

	if (self->targetname)
	{
		//Wait for triggering
		self->use = NPC_Spawn;
#endif
		self->SHR_svFlags |= SVF_NPC_PRECACHE; //FIXME: precache my weapons somehow?
	}
	else
	{
		//NOTE: auto-spawners never check for shy spawning
#ifdef SP_GAME
		if (spawning)
		{
			//in entity spawn stage - map starting up
			self->e_ThinkFunc = thinkF_NPC_Spawn_Go;
#else
		if (1) //just gonna always do this I suppose.
		{
			//in entity spawn stage - map starting up
			self->think = NPC_Spawn_Go;
#endif
			self->nextthink = level.time + START_TIME_REMOVE_ENTS + 50;
		}
#ifdef SP_GAME
		else
		{
			//else spawn right now
			NPC_Spawn(self, self, self);
		}
	}

	if (!(self->svFlags & SVF_NPC_PRECACHE))
	{
#else
	}
#endif
	NPC_PrecacheByClassName(self->NPC_type); //precashe additional fx/sounds/models/etc
#ifdef SP_GAME
	}

	//FIXME: store cameraGroup somewhere else and apply to spawned NPCs' cameraGroup
	//Or just don't include NPC_spawners in cameraGroupings

	if (self->message)
	{
		//may drop a key, precache the key model and pickup sound
		G_SoundIndex("sound/weapons/key_pkup.wav");
		if (!Q_stricmp("goodie", self->message))
		{
			RegisterItem(FindItemForInventory(INV_GOODIE_KEY));
		}
		else
		{
			RegisterItem(FindItemForInventory(INV_SECURITY_KEY));
		}
	}
}
#else
	//for special NPC classes
	if (self->message)
	{
		//precashe key stuff if we're set to carry a key.
		Precashe_Key();
	}
}

extern void G_VehicleSpawn(gentity_t* self);
/*QUAKED NPC_Vehicle (1 0 0) (-16 -16 -24) (16 16 32) NO_PILOT_DIE SUSPENDED x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
NO_PILOT_DIE - die after certain amount of time of not having a pilot
SUSPENDED - Fighters: Don't drop until someone gets in it (this only works as long as no-nw has *ever* ridden the vehicle, to simulate ships that are suspended-docked) - note: ships inside trigger_spaces do not drop when unoccupied
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

set NPC_type to vehicle name in vehicles.dat

"dropTime" use with SUSPENDED - if set, the vehicle will drop straight down for this number of seconds before flying forward
"dmg" use with NO_PILOT_DIE - delay in milliseconds for ship to explode if no pilot (default 10000)
"speed" use with NO_PILOT_DIE - distance for pilot to get away from ship after dismounting before it starts counting down the death timer
"model2" - if the vehicle can have a droid (has "*droidunit" tag), this NPC will be spawned and placed there - note: game will automatically use the one specified in the .veh file (if any) or, absent that, it will use an R2D2 or R5D2 NPC)

showhealth - set to 1 to show health bar on this entity when crosshair is over it

teamowner - crosshair shows green for this team, red for opposite team
	0 - none
	1 - red
	2 - blue

teamuser - only this team can use this NPC
	0 - none
	1 - red
	2 - blue

teamnodmg - team that NPC does not take damage from (turrets and other auto-defenses that have "alliedTeam" set to this team won't target this NPC)
	0 - none
	1 - red
	2 - blue
*/
static qboolean NPC_VehiclePrecache(const gentity_t* spawner)
{
	char* droidNPCType = NULL;
	const int iVehIndex = BG_VehicleGetIndex(spawner->NPC_type);
	if (iVehIndex == VEHICLE_NONE)
	{
		//fixme: error msg?
		return qfalse;
	}

	G_model_index(va("$%s", spawner->NPC_type)); //make sure the thing is frickin precached
	//now cache his model/skin/anim config
	const vehicleInfo_t* pVehInfo = &g_vehicleInfo[iVehIndex];
	if (pVehInfo->model && pVehInfo->model[0])
	{
		void* tempG2 = NULL;
		int skin = 0;
		if (pVehInfo->skin && pVehInfo->skin[0])
		{
			skin = trap->R_RegisterSkin(va("models/players/%s/model_%s.skin", pVehInfo->model, pVehInfo->skin));
		}
		trap->G2API_InitGhoul2Model(&tempG2, va("models/players/%s/model.glm", pVehInfo->model), 0, skin, 0, 0, 0);
		if (tempG2)
		{
			//now, cache the anim config.
			char GLAName[1024] = { 0 };

			GLAName[0] = 0;
			trap->G2API_GetGLAName(tempG2, 0, GLAName);

			if (GLAName[0])
			{
				char* slash = Q_strrchr(GLAName, '/');
				if (slash)
				{
					strcpy(slash, "/animation.cfg");

					bg_parse_animation_file(GLAName, NULL, qfalse);
				}
			}
			trap->G2API_CleanGhoul2Models(&tempG2);
		}
	}

	//also precache the droid NPC if there is one
	if (spawner->model2
		&& spawner->model2[0])
	{
		droidNPCType = spawner->model2;
	}
	else if (g_vehicleInfo[iVehIndex].droidNPC
		&& g_vehicleInfo[iVehIndex].droidNPC[0])
	{
		droidNPCType = g_vehicleInfo[iVehIndex].droidNPC;
	}

	if (droidNPCType)
	{
		if (Q_stricmp("random", droidNPCType) == 0
			|| Q_stricmp("default", droidNPCType) == 0)
		{
			//precache both r2 and r5, as defaults
			NPC_PrecacheType("r2d2");
			NPC_PrecacheType("r5d2");
		}
		else
		{
			NPC_PrecacheType(droidNPCType);
		}
	}
	return qtrue;
}
#endif

//=============================================================================================
//VEHICLES
//=============================================================================================
/*QUAKED NPC_Vehicle (1 0 0) (-16 -16 -24) (16 16 32) NO_VIS_DIE x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY SAFE
set NPC_type to vehicle name in vehicles.dat

NO_VIS_DIE - die after certain amount of time of not having a LOS to the Player (default time is 10 seconds, change by setting "noVisTime")
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
SAFE - Won't spawn if an entity is within 64 units

"noVisTime" - how long to wait after spawning/last being seen by the player beforw blowing ourselves up (default is 10 seconds)
"skin" - which skin to set "red" for example - If no skin it is random
*/
void NPC_VehicleSpawnUse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
#ifdef SP_GAME
	if (self->noDamageTeam != TEAM_FREE && self->delay > 0)
	{
		// an MP map's ship spawner (it has a side): its "delay" is in seconds, a lost ship is replaced after it
		self->e_ThinkFunc = thinkF_G_VehicleSpawn;
		self->nextthink = level.time + self->delay * 1000;
		return;
	}
	G_VehicleSpawn(self);
}

void SP_NPC_Vehicle(gentity_t* self)
{
#else
	if (self->delay)
	{
		self->think = G_VehicleSpawn;
		self->nextthink = level.time + self->delay;
	}
	else
	{
		G_VehicleSpawn(self);
	}
}

void SP_NPC_Vehicle(gentity_t* self)
{
	float drop_time = 0.0f;
	int t = 0;
#endif
	if (!self->NPC_type)
	{
		self->NPC_type = "swoop";
	}

	if (!self->classname)
	{
		self->classname = "NPC_Vehicle";
	}

#ifndef SP_GAME
	if (!self->wait)
	{
		self->wait = 500;
	}
	else
	{
		self->wait *= 1000; //1 = 1 msec, 1000 = 1 sec
	}
	self->delay *= 1000; //1 = 1 msec, 1000 = 1 sec
#endif

	G_SetOrigin(self, self->s.origin);
	G_SetAngles(self, self->s.angles);
#ifdef SP_GAME
	G_SpawnString("skin", "", &self->soundSet);

	// MP maps: the side its ships are on, "teamowner" 1 (red / siege team 1: the player's, he starts at that team's
	// spawn points) or 2 (blue / siege team 2: the enemy), kept in noDamageTeam (a spawner takes no damage), see
	// G_FighterAI_VehicleSpawned. There spawnflag 1 is "die without a pilot", not this "die out of the player's
	// sight": the ships waiting in a hangar would keep blowing up and being replaced
	int team_owner = 0;
	if (G_SpawnInt("teamowner", "0", &team_owner) && (team_owner == 1 || team_owner == 2))
	{
		self->noDamageTeam = team_owner == 1 ? TEAM_PLAYER : TEAM_ENEMY;
		self->spawnflags &= ~1;
	}
	// "dropTime": a SUSPENDED (docked) ship let go drops like a rock this many seconds first (as in MP); its
	// ships get it as fly_sound_debounce_time (NPC_Spawn_Do), Board starts it
	float drop_time = 0.0f;
	if (G_SpawnFloat("dropTime", "0", &drop_time) && drop_time > 0.0f)
	{
		self->fly_sound_debounce_time = static_cast<int>(ceil(drop_time * 1000.0f));
	}

	//grab this from the spawner
	if (self->spawnflags & 1)
	{
		//wants to explode when not in vis of player
		if (!self->endFrame)
		{
			self->endFrame = NO_PILOT_DIE_TIME;
		}
	}

	if (self->targetname)
	{
		self->svFlags |= SVF_NPC_PRECACHE; // Precache The Bike when all other npcs are precached
		self->e_UseFunc = useF_NPC_VehicleSpawnUse;
		//we're not spawning until later, so precache us now
		BG_VehicleGetIndex(self->NPC_type);
	}
	else
	{
		G_VehicleSpawn(self);
	}
}

//=============================================================================================
//CHARACTERS
//=============================================================================================

/*QUAKED NPC_Player (1 0 0) (-16 -16 -24) (16 16 32) x RIFLEMAN PHASER TRICORDER DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Player(gentity_t* self)
{
	self->NPC_type = "Player";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Kyle (1 0 0) (-16 -16 -24) (16 16 32) BOSS x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
BOSS - Uses Boss AI
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Kyle(gentity_t* self)
{
	const char* info = CG_ConfigString(CS_SERVERINFO);
	const char* s = Info_ValueForKey(info, "mapname");

	if (self->spawnflags & 1)
	{
		self->NPC_type = "Kyle_boss";
	}
	else
	{
		if (is_outcast_map() || ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4))) //playing outcast
		{
			if (com_outcast && com_outcast->integer == 4) //playing dark forces
			{
				self->NPC_type = "df2_kyle"; //dark forces
			}
			else
			{
				self->NPC_type = "Kyle"; //jko normal kyle
			}
			WP_SetSaberModel(nullptr, CLASS_KYLE);
		}
		else
		{
			if (strcmp(s, "academy1") == 0 ||
				strcmp(s, "academy2") == 0 ||
				strcmp(s, "academy3") == 0 ||
				strcmp(s, "academy4") == 0 ||
				strcmp(s, "academy5") == 0 ||
				strcmp(s, "academy6") == 0 ||
				strcmp(s, "t1_inter") == 0)
			{
				self->NPC_type = "Kyle"; // no cloak
			}
			else if (strcmp(s, "yavin1") == 0 ||
				strcmp(s, "yavin1b") == 0 ||
				strcmp(s, "t1_sour") == 0 ||
				strcmp(s, "t1_suprise") == 0 ||
				strcmp(s, "t1_rail") == 0 ||
				strcmp(s, "t3_byss") == 0 ||
				strcmp(s, "vjun1") == 0 ||
				strcmp(s, "vjun2") == 0 ||
				strcmp(s, "vjun3") == 0 ||
				strcmp(s, "kor2") == 0)
			{
				self->NPC_type = "Kyle2"; // with cloak
			}
			else
			{
				if (Q_irand(0, 1))
				{
					self->NPC_type = "Kyle";
				}
				else
				{
					self->NPC_type = "Kyle2";
				}
			}
		}
	}

	SP_NPC_spawner(self);
}
#else
	G_SpawnFloat("dropTime", "0", &drop_time);
	if (drop_time)
	{
		self->fly_sound_debounce_time = ceil(drop_time * 1000.0);
	}

	G_SpawnInt("showhealth", "0", &t);
	if (t)
	{
		self->s.shouldtarget = qtrue;
	}

	if (self->targetname)
	{
		if (!NPC_VehiclePrecache(self))
		{
			//FIXME: err msg?
			G_FreeEntity(self);
			return;
		}
		self->use = NPC_VehicleSpawnUse;
	}
	else
	{
		if (self->delay)
		{
			if (!NPC_VehiclePrecache(self))
			{
				//FIXME: err msg?
				G_FreeEntity(self);
				return;
			}
			self->think = G_VehicleSpawn;
			self->nextthink = level.time + self->delay;
		}
		else
		{
			G_VehicleSpawn(self);
		}
	}
}

/*QUAKED NPC_Player
Creates a clone of the player

DROPTOFLOOR (16) - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC (32) - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID (64) - Starts not solid
STARTINSOLID (128) - Don't try to fix if spawn in solid
SHY (256) - Spawner is shy
*/
void SP_NPC_Player(gentity_t* self)
{
	self->NPC_type = "player";
	SP_NPC_spawner(self);
}

//Characters

//STAR WARS NPCs============================================================================

//=============================================================================================
//CHARACTERS
//=============================================================================================

/*QUAKED NPC_Kyle (1 0 0) (-16 -16 -24) (16 16 32) x RIFLEMAN PHASER TRICORDER DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Kyle(gentity_t* self)
{
	// as SP's SP_NPC_Kyle (2026-12-12): JKO's Kyle in a Jedi Outcast game (Dark Forces: df2_kyle), else the map's - no
	// cloak at the academy, with the cloak on the maps SP gives it, either one elsewhere
	if (self->spawnflags & 1)
	{
		self->NPC_type = "Kyle_boss";
	}
	else if (NPC_OutcastGame())
	{
		self->NPC_type = com_outcast.integer == 4 ? "df2_kyle" : "Kyle";
	}
	else
	{
		static const char* noCloak[] = { "academy1", "academy2", "academy3", "academy4", "academy5", "academy6", "t1_inter" };
		static const char* cloak[] = { "yavin1", "yavin1b", "t1_sour", "t1_suprise", "t1_rail", "t3_byss", "vjun1", "vjun2",
			"vjun3", "kor2" };
		int i = 0;

		self->NPC_type = NULL;
		for (i = 0; i < (int)ARRAY_LEN(noCloak) && !self->NPC_type; i++)
		{
			if (!Q_stricmp(level.sjemapname, noCloak[i]))
			{
				self->NPC_type = "Kyle";
			}
		}
		for (i = 0; i < (int)ARRAY_LEN(cloak) && !self->NPC_type; i++)
		{
			if (!Q_stricmp(level.sjemapname, cloak[i]))
			{
				self->NPC_type = "Kyle2";
			}
		}
		if (!self->NPC_type)
		{
			self->NPC_type = Q_irand(0, 1) ? "Kyle" : "Kyle2";
		}
	}

	WP_SetSaberModel(NULL, CLASS_KYLE);

	SP_NPC_spawner(self);
}
#endif

/*QUAKED NPC_Lando(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Lando(gentity_t* self)
{
	self->NPC_type = "Lando";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Jan(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Jan(gentity_t* self)
{
#ifdef SP_GAME
	if (Q_irand(0, 1))
	{
		self->NPC_type = "Jan";
	}
	else
	{
		self->NPC_type = "Jan2";
	}
#else
	self->NPC_type = "Jan";
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Luke(1 0 0) (-16 -16 -24) (16 16 40) x x x x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Luke(gentity_t* self)
{
#ifdef SP_GAME
	if (Q_irand(0, 1))
	{
		self->NPC_type = "Luke";
	}
	else
	{
		self->NPC_type = "Luke2";
	}
#else
	self->NPC_type = "Luke";

	WP_SetSaberModel(NULL, CLASS_LUKE);
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_MonMothma(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_MonMothma(gentity_t* self)
{
	self->NPC_type = "MonMothma";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Rosh_Penin (1 0 0) (-16 -16 -24) (16 16 32) DARKSIDE NOFORCE x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
Good Rosh
DARKSIDE - Evil Rosh
NOFORCE - Can't jump, starts with no saber
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Rosh_Penin(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		self->NPC_type = "rosh_dark";
#ifndef SP_GAME
		npc_rosh_dark_precache();
#endif
	}
	else if (self->spawnflags & 2)
	{
		self->NPC_type = "rosh_penin_noforce";
	}
	else
	{
		self->NPC_type = "rosh_penin";
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Tavion (1 0 0) (-16 -16 -24) (16 16 32) x x x x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Tavion(gentity_t* self)
{
#ifdef SP_GAME
	if (Q_irand(0, 1))
	{
		self->NPC_type = "Tavion";
	}
	else
	{
		self->NPC_type = "Tavion2";
	}
#else
	self->NPC_type = "Tavion";

	WP_SetSaberModel(NULL, CLASS_TAVION);
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Tavion_New (1 0 0) (-16 -16 -24) (16 16 32) SCEPTER SITH_SWORD x x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
Has a red lightsaber and force powers, uses her saber style from JK2

SCEPTER - Has a red lightsaber and force powers, Ragnos' Scepter in left hand, uses dual saber style and occasionally attacks with Scepter
SITH_SWORD - Has Ragnos' Sith Sword in right hand and force powers, uses strong style
CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Tavion_New(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		self->NPC_type = "tavion_scepter";
	}
	else if (self->spawnflags & 2)
	{
		self->NPC_type = "tavion_sith_sword";
	}
	else
	{
		self->NPC_type = "tavion_new";
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Alora (1 0 0) (-16 -16 -24) (16 16 32) DUAL x x x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
Lightsaber and level 2 force powers, 300 health

DUAL - Dual sabers and level 3 force powers, 500 health
CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Alora(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		self->NPC_type = "alora_dual";
	}
	else
	{
		self->NPC_type = "alora";
	}

	SP_NPC_spawner(self);
}

#ifndef SP_GAME
/*QUAKED NPC_Cultist_Saber(1 0 0) (-16 -16 -24) (16 16 40) MED STRONG ALL THROW CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
Uses a saber and no force powers.  100 health.

default fencer uses fast style - weak, but can attack rapidly.  Good defense.

MED - Uses medium style - average speed and attack strength, average defense.
STRONG - Uses strong style, slower than others, but can do a lot of damage with one blow.  Weak defense.
ALL - Knows all 3 styles, switches between them, good defense.
THROW - can throw their saber (level 2) - reduces their defense some (can use this spawnflag alone or in combination with any *one* of the previous 3 spawnflags)

CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Cultist_Saber(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_med_throw";
			}
			else
			{
				self->NPC_type = "cultist_saber_med";
			}
		}
		else if (self->spawnflags & 2)
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_strong_throw";
			}
			else
			{
				self->NPC_type = "cultist_saber_strong";
			}
		}
		else if (self->spawnflags & 4)
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_all_throw";
			}
			else
			{
				self->NPC_type = "cultist_saber_all";
			}
		}
		else
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_throw";
			}
			else
			{
				self->NPC_type = "cultist_saber";
			}
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Sith(1 0 0) (-16 -16 -24) (16 16 40) FORCE FENCER RANDOM x x CINEMATIC NOTSOLID STARTINSOLID SHY
(2026-12-03: from SP, MP maps use it)
FORCE - a Reborn force user
FENCER - a Reborn fencer
RANDOM - one of the Sith1 - Sith12 NPCs
else a Reborn acrobat, boss or plain Reborn
*/
void SP_NPC_Sith(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 4)
		{
			self->NPC_type = G_NewString(va("Sith%d", Q_irand(1, 12)));
		}
		else if (self->spawnflags & 2)
		{
			self->NPC_type = "RebornFencer";
		}
		else if (self->spawnflags & 1)
		{
			self->NPC_type = "RebornForceUser";
		}
		else if (!Q_irand(0, 2))
		{
			self->NPC_type = "RebornAcrobat";
		}
		else if (Q_irand(0, 1))
		{
			self->NPC_type = "RebornBoss";
		}
		else
		{
			self->NPC_type = "Reborn";
		}
	}

	WP_SetSaberModel(NULL, CLASS_REBORN);
	SP_NPC_spawner(self);
}
#endif

/*QUAKED NPC_Reelo(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Reelo(gentity_t* self)
{
	self->NPC_type = "Reelo";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Galak(1 0 0) (-16 -16 -24) (16 16 40) MECH x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
MECH - will be the armored Galak

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Galak(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		self->NPC_type = "Galak_Mech";
		NPC_GalakMech_Precache();
	}
	else
	{
#ifdef SP_GAME
		if (com_outcast && com_outcast->integer == 7) //playing nina
		{
			self->NPC_type = "Galak2";
		}
		else
		{
			self->NPC_type = "Galak";
		}
	}
#else
		self->NPC_type = "Galak";
	}
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Desann(1 0 0) (-16 -16 -24) (16 16 40) x x x x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Desann(gentity_t* self)
{
#ifdef SP_GAME
	if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
		self->NPC_type = "Desann";
	}
	else
	{
		if (com_outcast && com_outcast->integer == 8) //playing veng
		{
			self->NPC_type = "Desann2_veng";
		}
		else
		{
			self->NPC_type = "Desann2";
		}
	}
#else
	self->NPC_type = "Desann";

	WP_SetSaberModel(NULL, CLASS_DESANN);
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Rax(1 0 0) (-16 -16 -24) (16 16 40) FUN x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
FUN - Makes him magically the funnest thing ever in any game ever made. (actually does nothing, it'll just be fun by the power of suggestion).
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Rax(gentity_t* self)
{
#ifdef SP_GAME
	if (com_outcast && com_outcast->integer == 4) //playing DarkForces
	{
		self->NPC_type = "Rax2";
	}
	else
	{
		self->NPC_type = "Rax";
	}
#else
	self->NPC_type = "Rax";
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_BobaFett(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_BobaFett(gentity_t* self)
{
	self->NPC_type = "Boba_Fett";
	SP_NPC_spawner(self);
}

void SP_NPC_BobaFett2(gentity_t* self)
{
	self->NPC_type = "Boba_Fett2";
	SP_NPC_spawner(self);
}

void SP_NPC_BobaFett3(gentity_t* self)
{
	self->NPC_type = "Boba_Fett3";
	SP_NPC_spawner(self);
}

void SP_NPC_BobaFett4(gentity_t* self)
{
	self->NPC_type = "Boba_Fett4";
	SP_NPC_spawner(self);
}

/*QUAKED NPC_Ragnos(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
/*QUAKED NPC_Ragnos(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
(2026-12-03: from SP, MP maps use it)
*/
void SP_NPC_Ragnos(gentity_t* self)
{
	self->NPC_type = "Ragnos";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Lannik_Racto(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Lannik_Racto(gentity_t* self)
{
#ifdef SP_GAME
	if (com_outcast && com_outcast->integer == 7) //playing nina
	{
		self->NPC_type = "lannik_racto_nina";
	}
	else
	{
		self->NPC_type = "lannik_racto";
	}
#else
	self->NPC_type = "lannik_racto";
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Kothos(1 0 0) (-16 -16 -24) (16 16 40) VIL x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
VIL - spawns Vil Kothos instead of Dasariah (can anyone tell them apart anyway...?)

Force only... will (eventually) be set up to re-inforce their leader (use SET_LEADER) by healing them, recharging them, keeping the player away, etc.

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Kothos(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		self->NPC_type = "VKothos";
	}
	else
	{
		self->NPC_type = "DKothos";
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Chewbacca(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Chewbacca(gentity_t* self)
{
#ifdef SP_GAME
	if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
		self->NPC_type = "Chewie2";
	}
	else
	{
		self->NPC_type = "Chewie";
	}
#else
	self->NPC_type = "chewie";
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Bartender(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Bartender(gentity_t* self)
{
	self->NPC_type = "Bartender";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_MorganKatarn(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_MorganKatarn(gentity_t* self)
{
	self->NPC_type = "MorganKatarn";

	SP_NPC_spawner(self);
}

#ifdef SP_GAME
//=============================================================================================
//ALLIES
//=============================================================================================

/*QUAKED NPC_Jedi(1 0 0) (-16 -16 -24) (16 16 40) TRAINER MASTER RANDOM x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
TRAINER - Special Jedi- instructor
MASTER - Special Jedi- master
RANDOM - creates a random Jedi student using the available player models/skins (excludes the current model of the player)
CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Ally Jedi NPC Buddy - tags along with player
*/
extern cvar_t* g_char_model;
#endif

//=============================================================================================
//ALLIES
//=============================================================================================

/*QUAKED NPC_Jedi(1 0 0) (-16 -16 -24) (16 16 40) TRAINER MASTER RANDOM x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
TRAINER - Special Jedi- instructor
MASTER - Special Jedi- master
RANDOM - creates a random Jedi student using the available player models/skins
CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Ally Jedi NPC Buddy - tags along with player
*/
void SP_NPC_Jedi(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 4)
		{
			//random!
			int sanityCheck = 20; //just in case
			while (sanityCheck--)
			{
				switch (Q_irand(0, 11))
				{
				case 0:
					self->NPC_type = "jedi_hf1";
					break;
				case 1:
					self->NPC_type = "jedi_hf2";
					break;
				case 2:
					self->NPC_type = "jedi_hm1";
					break;
				case 3:
					self->NPC_type = "jedi_hm2";
					break;
				case 4:
					self->NPC_type = "jedi_kdm1";
					break;
				case 5:
					self->NPC_type = "jedi_kdm2";
					break;
				case 6:
					self->NPC_type = "jedi_rm1";
					break;
				case 7:
					self->NPC_type = "jedi_rm2";
					break;
				case 8:
					self->NPC_type = "jedi_tf1";
					break;
				case 9:
					self->NPC_type = "jedi_tf2";
					break;
				case 10:
					self->NPC_type = "jedi_zf1";
					break;
				case 11:
				default: //just in case
					self->NPC_type = "jedi_zf2";
					break;
				}
#ifdef SP_GAME
				if (strstr(self->NPC_type, g_char_model->string) != nullptr)
				{
					//bah, we're using this one, try again
					continue;
				}
				break; //get out of the while
#endif
			}
		}
		else if (self->spawnflags & 2)
		{
			switch (Q_irand(0, 2))
			{
			case 0:
				self->NPC_type = "jedimaster";
				break;
			case 1:
				self->NPC_type = "jedimaster2";
				break;
			case 2:
				self->NPC_type = "jedimaster3";
				break;
			default:;
			}
		}
		else if (self->spawnflags & 1)
		{
#ifdef SP_GAME
			switch (Q_irand(0, 3))
			{
#else
			// Missions: as SP, the trainer only (2026-12-13). MP's other three are no SP types, and jeditrainer4's
			// model (t_yoda) is in no package.
			switch (level.gametype == GT_SINGLE_PLAYER ? 0 : Q_irand(0, 3))
			{
#endif
			case 0:
				self->NPC_type = "jeditrainer";
				break;
			case 1:
				self->NPC_type = "jeditrainer2";
				break;
			case 2:
				self->NPC_type = "jeditrainer3";
				break;
			case 3:
				self->NPC_type = "jeditrainer4";
				break;
			default:;
			}
		}
		else
		{
#ifdef SP_GAME
			switch (Q_irand(0, 3))
			{
#else
			// Missions: as SP, "Jedi" or "Jedi2" (2026-12-13; yavin_courtyard had a white Jedi: Jedi3's skin parts,
			// head_if5|torso_if4|lower_if1, are in no package. SP's spawner picks neither Jedi3 nor JediF.)
			switch (level.gametype == GT_SINGLE_PLAYER ? Q_irand(1, 2) : Q_irand(0, 3))
			{
#endif
			case 0:
				self->NPC_type = "JediF";
				break;
			case 1:
				self->NPC_type = "Jedi";
				break;
			case 2:
				self->NPC_type = "Jedi2";
				break;
			case 3:
				self->NPC_type = "Jedi3";
				break;
			default:;
			}
		}
	}

	SP_NPC_spawner(self);
}

#ifdef SP_GAME
void SP_NPC_Sith(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 4)
		{
			//random!
			int sanityCheck = 20; //just in case
			while (sanityCheck--)
			{
				switch (Q_irand(0, 11))
				{
				case 0:
					self->NPC_type = "Sith1";
					break;
				case 1:
					self->NPC_type = "Sith2";
					break;
				case 2:
					self->NPC_type = "Sith3";
					break;
				case 3:
					self->NPC_type = "Sith4";
					break;
				case 4:
					self->NPC_type = "Sith5";
					break;
				case 5:
					self->NPC_type = "Sith6";
					break;
				case 6:
					self->NPC_type = "Sith7";
					break;
				case 7:
					self->NPC_type = "Sith8";
					break;
				case 8:
					self->NPC_type = "Sith9";
					break;
				case 9:
					self->NPC_type = "Sith10";
					break;
				case 10:
					self->NPC_type = "Sith11";
					break;
				case 11:
				default: //just in case
					self->NPC_type = "Sith12";
					break;
				}
				if (strstr(self->NPC_type, g_char_model->string) != nullptr)
				{
					//bah, we're using this one, try again
					continue;
				}
				break; //get out of the while
			}
		}
		else if (self->spawnflags & 2)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "RebornFencer_nina";
			}
			else
			{
				self->NPC_type = "RebornFencer";
			}
		}
		else if (self->spawnflags & 1)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "RebornForceUser_nina";
			}
			else
			{
				self->NPC_type = "RebornForceUser";
			}
		}
		else
		{
			if (!Q_irand(0, 2))
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "RebornAcrobat_nina";
				}
				else
				{
					self->NPC_type = "RebornAcrobat";
				}
			}
			else if (Q_irand(0, 1))
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "RebornBoss_nina";
				}
				else
				{
					self->NPC_type = "RebornBoss";
				}
			}
			else
			{
				self->NPC_type = "Reborn";
			}
		}
	}

	SP_NPC_spawner(self);
}

static void SP_NPC_Random_Object(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 4)
		{
			//random!
			int sanityCheck = 20; //just in case
			while (sanityCheck--)
			{
				switch (Q_irand(0, 11))
				{
				case 0:
					self->NPC_type = "toss_crate01";
					break;
				case 1:
					self->NPC_type = "toss_crate02";
					break;
				case 2:
					self->NPC_type = "toss_crate03";
					break;
				case 3:
					self->NPC_type = "toss_crate04";
					break;
				case 4:
					self->NPC_type = "toss_bunk";
					break;
				case 5:
					self->NPC_type = "toss_heater";
					break;
				case 6:
					self->NPC_type = "toss_core";
					break;
				case 7:
					self->NPC_type = "toss_barrel";
					break;
				case 8:
					self->NPC_type = "toss_pillarbase";
					break;
				case 9:
					self->NPC_type = "toss_statue01";
					break;
				case 10:
					self->NPC_type = "toss_cache";
					break;
				case 11:
				default: //just in case
					self->NPC_type = "toss_barrel";
					break;
				}
				if (strstr(self->NPC_type, g_char_model->string) != nullptr)
				{
					//bah, we're using this one, try again
					continue;
				}
				break; //get out of the while
			}
		}
		else if (self->spawnflags & 2)
		{
			self->NPC_type = "toss_cargo_big";
		}
		else if (self->spawnflags & 1)
		{
			self->NPC_type = "toss_cargo_sm";
		}
		else
		{
			if (!Q_irand(0, 2))
			{
				self->NPC_type = "toss_table";
			}
			else if (Q_irand(0, 1))
			{
				self->NPC_type = "toss_emod";
			}
			else
			{
				self->NPC_type = "toss_crate01";
			}
		}
	}

	SP_NPC_spawner(self);
}
#endif

/*QUAKED NPC_Prisoner(1 0 0) (-16 -16 -24) (16 16 40) ELDER x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Prisoner(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
#ifdef SP_GAME
			if (Q_irand(0, 1))
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "elder3";
				}
				else
				{
#endif
					int sanityCheck = 10; //just in case
					while (sanityCheck--)
					{
						switch (Q_irand(0, 8))
						{
						case 0:
							self->NPC_type = "elder";
							break;
						case 1:
							self->NPC_type = "elder2";
							break;
						case 2:
							self->NPC_type = "elder3";
							break;
						case 3:
							self->NPC_type = "elder4";
							break;
						case 4:
							self->NPC_type = "elder5";
							break;
						case 5:
							self->NPC_type = "elder6";
							break;
						case 6:
							self->NPC_type = "elder7";
							break;
						case 7:
							self->NPC_type = "elder8";
							break;
						case 8:
						default: //just in case
							self->NPC_type = "elder";
							break;
						}
					}
				}
#ifdef SP_GAME
			}
			else
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "elder4";
				}
				else
				{
					int sanityCheck = 10; //just in case
					while (sanityCheck--)
					{
						switch (Q_irand(0, 8))
						{
						case 0:
							self->NPC_type = "elder";
							break;
						case 1:
							self->NPC_type = "elder2";
							break;
						case 2:
							self->NPC_type = "elder3";
							break;
						case 3:
							self->NPC_type = "elder4";
							break;
						case 4:
							self->NPC_type = "elder5";
							break;
						case 5:
							self->NPC_type = "elder6";
							break;
						case 6:
							self->NPC_type = "elder7";
							break;
						case 7:
							self->NPC_type = "elder8";
							break;
						case 8:
						default: //just in case
							self->NPC_type = "elder";
							break;
						}
					}
				}
			}
		}
		else
		{
			if (Q_irand(0, 1))
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "Prisoner_nina";
				}
#endif
				else
				{
					int sanityCheck = 10; //just in case
					while (sanityCheck--)
					{
						switch (Q_irand(0, 8))
						{
						case 0:
							self->NPC_type = "Prisoner";
							break;
						case 1:
							self->NPC_type = "Prisoner2";
							break;
						case 2:
							self->NPC_type = "Prisoner3";
							break;
						case 3:
							self->NPC_type = "Prisoner4";
							break;
						case 4:
							self->NPC_type = "Prisoner5";
							break;
						case 5:
							self->NPC_type = "Prisoner6";
							break;
						case 6:
							self->NPC_type = "Prisoner7";
							break;
						case 7:
							self->NPC_type = "Prisoner8";
							break;
						case 8:
						default: //just in case
							self->NPC_type = "Prisoner";
							break;
						}
					}
				}
			}
#ifdef SP_GAME
			else
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "Prisoner_nina2";
				}
				else
				{
					int sanityCheck = 10; //just in case
					while (sanityCheck--)
					{
						switch (Q_irand(0, 8))
						{
						case 0:
							self->NPC_type = "Prisoner2";
							break;
						case 1:
							self->NPC_type = "Prisoner3";
							break;
						case 2:
							self->NPC_type = "Prisoner4";
							break;
						case 3:
							self->NPC_type = "Prisoner5";
							break;
						case 4:
							self->NPC_type = "Prisoner6";
							break;
						case 5:
							self->NPC_type = "Prisoner7";
							break;
						case 6:
							self->NPC_type = "Prisoner8";
							break;
						case 8:
						default: //just in case
							self->NPC_type = "Prisoner2";
							break;
						}
					}
				}
			}
		}
	}
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Merchant(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Merchant(gentity_t* self)
{
	self->NPC_type = "merchant";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Rebel(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Rebel(gentity_t* self)
{
	if (!self->NPC_type)
	{
		switch (Q_irand(0, 3))
		{
		case 0:
			self->NPC_type = "Rebel";
			break;
		case 1:
			self->NPC_type = "Rebel2";
			break;
		case 2:
			self->NPC_type = "Rebel_Pilot";
			break;
		case 3:
			self->NPC_type = "Rebel3";
			break;
		default:;
		}
	}

	SP_NPC_spawner(self);
}

//=============================================================================================
//ENEMIES
//=============================================================================================

/*QUAKED NPC_Human_Merc(1 0 0) (-16 -16 -24) (16 16 40) BOWCASTER REPEATER FLECHETTE CONCUSSION DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
100 health, blaster rifle

BOWCASTER - Starts with a Bowcaster
REPEATER - Starts with a Repeater
FLECHETTE - Starts with a Flechette gun
CONCUSSION - Starts with a Concussion Rifle

If you want them to start with any other kind of weapon, make a spawnscript for them that sets their weapon.

"message" - turns on his key surface.  This is the name of the key you get when you walk over his body.  This must match the "message" field of the func_security_panel you want this key to open.  Set to "goodie" to have him carrying a goodie key that player can use to operate doors with "GOODIE" spawnflag.  NOTE: this overrides all the weapon spawnflags

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Human_Merc(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->message)
		{
			self->NPC_type = "human_merc_key";
		}
		else if (self->spawnflags & 1)
		{
#ifdef SP_GAME
			if (com_outcast && com_outcast->integer != 2)
			{
#endif
				if (Q_irand(0, 1))
				{
					self->NPC_type = "human_merc_bow";
				}
				else
				{
					self->NPC_type = "human_merc_bow2";
				}
			}
#ifdef SP_GAME
			else
			{
				const int npc_pick = Q_irand(0, 6);
				switch (npc_pick)
				{
				case 0:
				case 1:
					self->NPC_type = "boba_fett2";
					break;
				case 2:
				case 3:
					self->NPC_type = "boba_fett3";
					break;
				case 4:
				case 5:
					self->NPC_type = "human_merc_bow";
					break;
				case 6:
					self->NPC_type = "boba_fett4";
					break;
				default:
					self->NPC_type = "human_merc_bow";
					break;
				}
			}
		}
		else if (self->spawnflags & 2)
		{
			if (com_outcast && com_outcast->integer != 2)
			{
#else
		else if (self->spawnflags & 2)
		{
#endif
				if (Q_irand(0, 1))
				{
					self->NPC_type = "human_merc_rep";
				}
				else
				{
					self->NPC_type = "human_merc_rep2";
				}
			}
#ifdef SP_GAME
			else
			{
				const int npc_pick = Q_irand(0, 6);
				switch (npc_pick)
				{
				case 0:
				case 1:
					self->NPC_type = "SBD";
					break;
				case 2:
				case 3:
					self->NPC_type = "battledroid";
					break;
				case 4:
				case 5:
					self->NPC_type = "human_merc_rep";
					break;
				case 6:
					self->NPC_type = "droideka2";
					break;
				default:
					self->NPC_type = "human_merc_rep2";
					break;
				}
			}
		}
		else if (self->spawnflags & 4)
		{
			if (com_outcast && com_outcast->integer != 2)
			{
#else
		else if (self->spawnflags & 4)
		{
#endif
				if (Q_irand(0, 1))
				{
					self->NPC_type = "human_merc_flc";
				}
				else
				{
					self->NPC_type = "human_merc_flc2";
				}
			}
#ifdef SP_GAME
			else
			{
				const int npc_pick = Q_irand(0, 6);
				switch (npc_pick)
				{
				case 0:
				case 1:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "RebornAcrobat_nina";
					}
					else
					{
						self->NPC_type = "RebornAcrobat";
					}
					break;
				case 2:
				case 3:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "RebornFencer_nina";
					}
					else
					{
						self->NPC_type = "RebornFencer";
					}
					break;
				case 4:
				case 5:
					self->NPC_type = "human_merc_flc";
					break;
				case 6:
					self->NPC_type = "reborn_new";
					break;
				default:
					self->NPC_type = "human_merc_flc2";
					break;
				}
			}
		}
#endif
		else if (self->spawnflags & 8)
		{
			self->NPC_type = "human_merc_cnc";
		}
		else
		{
			if (Q_irand(0, 1))
			{
				self->NPC_type = "human_merc";
			}
			else
			{
				self->NPC_type = "human_merc2";
			}
		}
	}
#ifndef SP_GAME
	RegisterItem(BG_FindItemForWeapon(WP_ROCKET_LAUNCHER));
#endif
	SP_NPC_spawner(self);
}

//TROOPERS=============================================================================

/*QUAKED NPC_Stormtrooper(1 0 0) (-16 -16 -24) (16 16 40) OFFICER COMMANDER ALTOFFICER ROCKET DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY COMMANDO
30 health, blaster

OFFICER - 60 health, flechette
COMMANDER - 60 health, heavy repeater
ALTOFFICER - 60 health, alt-fire flechette (grenades)
ROCKET - 60 health, rocket launcher

COMMANDO - Causes character to use Hazard Trooper (move in formation AI)

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Stormtrooper(gentity_t* self)
{
#ifdef SP_GAME
	if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
		if (self->spawnflags & 8)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "RocketTrooper_nina";
			}
			else
			{
				self->NPC_type = "RocketTrooper";
			}
		}
		else if (self->spawnflags & 4)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				//alt-officer
				self->NPC_type = "stofficeralt_nina";
			}
			else
			{
				//alt-officer
				self->NPC_type = "stofficeralt";
			}
		}
		else if (self->spawnflags & 2)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				//commander
				self->NPC_type = "STCommander_nina";
			}
			else
			{
				//commander
				self->NPC_type = "STCommander";
			}
		}
		else if (self->spawnflags & 1)
		{
			//officer
			if (Q_irand(0, 1))
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "stofficer_nina";
				}
				else
				{
					self->NPC_type = "stofficer";
				}
			}
			else
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "stofficer2_nina";
				}
				else
				{
					self->NPC_type = "stofficer2";
				}
			}
		}
		else
		{
			//regular trooper
			if (!g_newgameplusJKO->integer)
			{
				if (Q_irand(0, 1))
				{
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper";
					}
				}
				else
				{
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper2_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper2";
					}
				}
			}
			else
			{
				switch (Q_irand(0, 7))
				{
				case 0:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper";
					}
					break;
				case 1:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper2_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper2";
					}
					break;
				case 2:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_red_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper_red";
					}
					break;
				case 3:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_blue_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper_blue";
					}
					break;
				case 4:
					self->NPC_type = "droideka2";
					break;
				case 5:
					self->NPC_type = "battledroid";
					break;
				case 6:
					self->NPC_type = "SBD";
					break;
				case 7:
				default: //just in case
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper";
					}
					break;
				}
			}
		}
	}
	else
	{
		if (self->spawnflags & 8)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "RocketTrooper_nina";
			}
			else
			{
				self->NPC_type = "RocketTrooper";
			}
		}
		else if (self->spawnflags & 4)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				//alt-officer
				self->NPC_type = "stofficeralt_nina";
			}
			else
			{
				//alt-officer
				self->NPC_type = "stofficeralt";
			}
		}
		else if (self->spawnflags & 2)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				//commander
				self->NPC_type = "STCommander_nina";
			}
			else
			{
				//commander
				self->NPC_type = "STCommander";
			}
		}
		else if (self->spawnflags & 1)
		{
			//officer
			if (Q_irand(0, 1))
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "stofficer_nina";
				}
				else
				{
					self->NPC_type = "stofficer";
				}
			}
			else
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "stofficer2_nina";
				}
				else
				{
					self->NPC_type = "stofficer2";
				}
			}
		}
		else
		{
			//regular trooper
			if (!g_newgameplusJKA->integer)
			{
				switch (Q_irand(0, 7))
				{
				case 0:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper";
					}
					break;
				case 1:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper2_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper2";
					}
					break;
				case 2:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_red_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper_red";
					}
					break;
				case 3:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_blue_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper_blue";
					}
					break;
				case 4:
					self->NPC_type = "Droideka_trooper";
					break;
				case 5:
					self->NPC_type = "Battle_Trooper";
					break;
				case 6:
					self->NPC_type = "SBD_Trooper";
					break;
				case 7:
				default: //just in case
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper";
					}
					break;
				}
			}
			else
			{
				switch (Q_irand(0, 7))
				{
				case 0:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper";
					}
					break;
				case 1:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper2_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper2";
					}
					break;
				case 2:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_red_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper_red";
					}
					break;
				case 3:
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_blue_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper_blue";
					}
					break;
				case 4:
					self->NPC_type = "droideka2";
					break;
				case 5:
					self->NPC_type = "battledroid";
					break;
				case 6:
					self->NPC_type = "SBD";
					break;
				case 7:
				default: //just in case
					if (com_outcast && com_outcast->integer == 7) //playing nina
					{
						self->NPC_type = "StormTrooper_nina";
					}
					else
					{
						self->NPC_type = "StormTrooper";
					}
					break;
				}
			}
		}
#else
	if (self->spawnflags & 8)
	{
		//rocketer
		self->NPC_type = "rockettrooper";
	}
	else if (self->spawnflags & 4)
	{
		//alt-officer
		self->NPC_type = "stofficeralt";
	}
	else if (self->spawnflags & 2)
	{
		//commander
		self->NPC_type = "stcommander";
	}
	else if (self->spawnflags & 1)
	{
		//officer
		self->NPC_type = "stofficer";
	}
	else
	{
		//regular trooper
		if (Q_irand(0, 1))
		{
			self->NPC_type = "StormTrooper";
		}
		else
		{
			self->NPC_type = "StormTrooper2";
		}
#endif
	}

	SP_NPC_spawner(self);
}

void SP_NPC_StormtrooperOfficer(gentity_t* self)
{
	self->spawnflags |= 1;
	SP_NPC_Stormtrooper(self);
}

#ifdef SP_GAME
/*QUAKED NPC_Snowtrooper(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
30 health, blaster

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Snowtrooper(gentity_t* self)
{
	if (Q_irand(0, 1))
	{
		self->NPC_type = "SnowTrooper";
	}
	else
	{
		self->NPC_type = "SnowTrooper2";
	}
#else
/*QUAKED NPC_Rosh_Penin (1 0 0) (-16 -16 -24) (16 16 32) DARKSIDE NOFORCE x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
Good Rosh
DARKSIDE (1) - Evil Rosh
NOFORCE (2) - Can't jump, starts with no saber
DROPTOFLOOR (16) - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC (32) - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID (64) - Starts not solid
STARTINSOLID (128) - Don't try to fix if spawn in solid
SHY (256) - Spawner is shy
*/
extern void npc_rosh_dark_precache(void);

/*QUAKED NPC_Snowtrooper(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
30 health, blaster

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Snowtrooper(gentity_t* self)
{
	self->NPC_type = "snowtrooper";
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Tie_Pilot(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
30 health, blaster

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Tie_Pilot(gentity_t* self)
{
	if (Q_irand(0, 1))
	{
		self->NPC_type = "stormpilot";
	}
	else
	{
		self->NPC_type = "stormpilot2";
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_RocketTrooper(1 0 0) (-16 -16 -24) (16 16 40) OFFICER SPOTLIGHT x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
200 health, flies, rockets

OFFICER - starts flying, uses concussion rifle instead of rockets
SPOTLIGHT - uses a shoulder-mounted spotlight

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_RocketTrooper(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			self->NPC_type = "rockettrooper2Officer";
		}
		else
		{
			self->NPC_type = "rockettrooper2";
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_HazardTrooper(1 0 0) (-16 -16 -24) (16 16 40) OFFICER CONCUSSION x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
250 health, repeater

OFFICER - 400 health, flechette
CONCUSSION - 400 health, concussion rifle
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_HazardTrooper(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
#ifdef SP_GAME
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "hazardtrooperofficer_nina";
			}
			else
			{
				self->NPC_type = "hazardtrooperofficer";
			}
		}
		else if (self->spawnflags & 2)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "hazardtrooperconcussion_nina";
			}
			else
			{
#else
			self->NPC_type = "hazardtrooperofficer";
		}
		else if (self->spawnflags & 2)
		{
#endif
				self->NPC_type = "hazardtrooperconcussion";
			}
#ifdef SP_GAME
		}
		else
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "hazardtrooper_nina";
			}
			else
			{
				self->NPC_type = "hazardtrooper";
			}
		}
	}
#else
		else
		{
			self->NPC_type = "hazardtrooper";
		}
	}
#endif

	SP_NPC_spawner(self);
}

//OTHERS=============================================================================

/*QUAKED NPC_Ugnaught(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Ugnaught(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (Q_irand(0, 1))
		{
			self->NPC_type = "Ugnaught";
		}
		else
		{
			self->NPC_type = "Ugnaught2";
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Jawa(1 0 0) (-16 -16 -24) (16 16 40) ARMED x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
ARMED - starts with the Jawa gun in-hand

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Jawa(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			self->NPC_type = "jawa_armed";
		}
		else
		{
			self->NPC_type = "jawa";
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Gran(1 0 0) (-16 -16 -24) (16 16 40) SHOOTER BOXER x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
Uses grenade

SHOOTER - uses blaster instead of
BOXER - uses fists only
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Gran(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			self->NPC_type = "granshooter";
		}
		else if (self->spawnflags & 2)
		{
			self->NPC_type = "granboxer";
		}
		else
		{
			if (Q_irand(0, 1))
			{
				self->NPC_type = "gran";
			}
			else
			{
				self->NPC_type = "gran2";
			}
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Rodian(1 0 0) (-16 -16 -24) (16 16 40) BLASTER NO_HIDE x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
BLASTER uses a blaster instead of sniper rifle, different skin
NO_HIDE (only applicable with snipers) does not duck and hide between shots
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Rodian(gentity_t* self)
{
	if (!self->NPC_type)
	{
#ifdef SP_GAME
		if (com_outcast && com_outcast->integer == 0) //playing academy
		{
			if (self->spawnflags & 1)
			{
				self->NPC_type = "Rodian2";
			}
			else
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "Rodian_nina";
				}
				else
				{
					self->NPC_type = "Rodian";
				}
			}
		}
		else if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
		{
#endif
			if (self->spawnflags & 1)
			{
				self->NPC_type = "rodian2";
			}
			else
			{
				self->NPC_type = "rodian";
			}
		}
#ifdef SP_GAME
		else
		{
			if (self->spawnflags & 1)
			{
				self->NPC_type = "RebornRodian";
			}
			else
			{
				self->NPC_type = "rodian";
			}
		}
	}
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Weequay(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Weequay(gentity_t* self)
{
	if (!self->NPC_type)
	{
#ifdef SP_GAME
		if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
		{
			switch (Q_irand(0, 4))
			{
			case 0:
				self->NPC_type = "Weequay";
				break;
			case 1:
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "Weequay2_nina";
				}
				else
				{
					self->NPC_type = "Weequay2";
				}
				break;
			case 2:
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "Weequay3_nina";
				}
				else
				{
					self->NPC_type = "Weequay3";
				}
				break;
			case 3:
				self->NPC_type = "Weequay4";
				break;
			case 4:
				self->NPC_type = "RebornWeequay";
				break;
			default:;
			}
		}
		else
		{
#endif
			switch (Q_irand(0, 3))
			{
			case 0:
				self->NPC_type = "Weequay";
				break;
			case 1:
#ifdef SP_GAME
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "Weequay2_nina";
				}
				else
				{
					self->NPC_type = "Weequay2";
				}
				break;
			case 2:
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "Weequay3_nina";
				}
				else
				{
					self->NPC_type = "Weequay3";
				}
#else
			self->NPC_type = "Weequay2";
			break;
		case 2:
			self->NPC_type = "Weequay3";
#endif
				break;
			case 3:
				self->NPC_type = "Weequay4";
				break;
			default:;
			}
		}
#ifdef SP_GAME
	}
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Trandoshan(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Trandoshan(gentity_t* self)
{
	if (!self->NPC_type)
	{
#ifdef SP_GAME
		if (com_outcast && com_outcast->integer == 1) //playing outcast
		{
			self->NPC_type = "RebornTrandoshan";
		}
		else
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "Trandoshan_nina";
			}
			else
			{
				self->NPC_type = "Trandoshan";
			}
		}
	}
#else
		self->NPC_type = "Trandoshan";
	}
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Tusken(1 0 0) (-16 -16 -24) (16 16 40) SNIPER x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Tusken(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			self->NPC_type = "tuskensniper";
		}
		else
		{
#ifdef SP_GAME
			if (!Q_irand(0, 1))
			{
				self->NPC_type = "tusken";
			}
			else
			{
				self->NPC_type = "tusken2";
			}
		}
#else
			self->NPC_type = "tusken";
		}
#endif
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Noghri(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Noghri(gentity_t* self)
{
	if (!self->NPC_type)
	{
		self->NPC_type = "noghri";
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_SwampTrooper(1 0 0) (-16 -16 -24) (16 16 40) REPEATER x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
REPEATER - Swaptrooper who uses the repeater
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_SwampTrooper(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			self->NPC_type = "SwampTrooper2";
		}
		else
		{
			self->NPC_type = "SwampTrooper";
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Imperial(1 0 0) (-16 -16 -24) (16 16 40) OFFICER COMMANDER x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY

Greyshirt grunt, uses blaster pistol, 20 health.

OFFICER - Brownshirt Officer, uses blaster rifle, 40 health
COMMANDER - Blackshirt Commander, uses rapid-fire blaster rifle, 80 healt

"message" - if a COMMANDER, turns on his key surface.  This is the name of the key you get when you walk over his body.  This must match the "message" field of the func_security_panel you want this key to open.  Set to "goodie" to have him carrying a goodie key that player can use to operate doors with "GOODIE" spawnflag.

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Imperial(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
#ifdef SP_GAME
			int sanityCheck = 20; //just in case
			while (sanityCheck--)
			{
				switch (Q_irand(0, 6))
				{
				case 0:
					self->NPC_type = "impofficer";
					break;
				case 1:
					self->NPC_type = "impofficer2";
					break;
				case 2:
					self->NPC_type = "impofficer3";
					break;
				case 3:
					self->NPC_type = "impofficer4";
					break;
				case 4:
					self->NPC_type = "impofficer5";
					break;
				case 5:
					self->NPC_type = "impofficer6";
					break;
				case 6:
				default: //just in case
					self->NPC_type = "impofficer";
					break;
				}
				if (strstr(self->NPC_type, g_char_model->string) != nullptr)
				{
					//bah, we're using this one, try again
					continue;
				}
				break; //get out of the while
			}
		}
		else if (self->spawnflags & 2)
		{
			int sanityCheck = 20; //just in case
			while (sanityCheck--)
			{
				switch (Q_irand(0, 6))
				{
				case 0:
					self->NPC_type = "impcommander";
					break;
				case 1:
					self->NPC_type = "impcommander2";
					break;
				case 2:
					self->NPC_type = "impcommander3";
					break;
				case 3:
					self->NPC_type = "impcommander4";
					break;
				case 4:
					self->NPC_type = "impcommander5";
					break;
				case 5:
					self->NPC_type = "impcommander6";
					break;
				case 6:
				default: //just in case
					self->NPC_type = "impofficer";
					break;
				}
				if (strstr(self->NPC_type, g_char_model->string) != nullptr)
				{
					//bah, we're using this one, try again
					continue;
				}
				break; //get out of the while
			}
		}
		else
		{
			int sanityCheck = 20; //just in case
			while (sanityCheck--)
			{
				switch (Q_irand(0, 6))
				{
				case 0:
					self->NPC_type = "imperial1";
					break;
				case 1:
					self->NPC_type = "imperial2";
					break;
				case 2:
					self->NPC_type = "imperial3";
					break;
				case 3:
					self->NPC_type = "imperial4";
					break;
				case 4:
					self->NPC_type = "imperial5";
					break;
				case 5:
					self->NPC_type = "imperial6";
					break;
				case 6:
				default: //just in case
					self->NPC_type = "imperial";
					break;
				}
				if (strstr(self->NPC_type, g_char_model->string) != nullptr)
				{
					//bah, we're using this one, try again
					continue;
				}
				break; //get out of the while
			}
#else
			self->NPC_type = "ImpOfficer";
		}
		else if (self->spawnflags & 2)
		{
			self->NPC_type = "ImpCommander";
		}
		else
		{
			self->NPC_type = "Imperial";
#endif
		}
	}
	//rwwFIXMEFIXME: Allow goodie keys
	SP_NPC_spawner(self);
}

/*QUAKED NPC_ImpWorker(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_ImpWorker(gentity_t* self)
{
#ifdef SP_GAME
	if (!Q_irand(0, 2))
	{
		self->NPC_type = "ImpWorker3";
#else
	if (!self->NPC_type)
	{
		if (!Q_irand(0, 2))
		{
			self->NPC_type = "ImpWorker";
#endif
	}
	else if (Q_irand(0, 1))
	{
		self->NPC_type = "ImpWorker2";
	}
	else
	{
#ifdef SP_GAME
		self->NPC_type = "ImpWorker";
#else
			self->NPC_type = "ImpWorker3";
		}
#endif
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_BespinCop(1 0 0) (-16 -16 -24) (16 16 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_BespinCop(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (!Q_irand(0, 1))
		{
			self->NPC_type = "BespinCop";
		}
		else
		{
			self->NPC_type = "BespinCop2";
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Reborn(1 0 0) (-16 -16 -24) (16 16 40) FORCE FENCER ACROBAT BOSS CEILING CINEMATIC NOTSOLID STARTINSOLID SHY

Default Reborn is A poor lightsaber fighter, acrobatic and uses no force powers.  40 health.

FORCE - Uses force powers but is not the best lightsaber fighter and not acrobatic.  75 health.
FENCER - A good lightsaber fighter, but not acrobatic and uses no force powers.  100 health.
ACROBAT - quite acrobatic, but not the best lightsaber fighter and uses no force powers.  100 health.
BOSS - quite acrobatic, good lightsaber fighter and uses force powers.  150 health.

CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

nodelay - set to "1" to make the Reborn not stand around and taunt the player before attacking
*/
void SP_NPC_Reborn(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
#ifdef SP_GAME
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "RebornForceUser_nina";
			}
			else
			{
				self->NPC_type = "RebornForceUser";
			}
		}
		else if (self->spawnflags & 2)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "RebornFencer_nina";
			}
			else
			{
				self->NPC_type = "RebornFencer";
			}
		}
		else if (self->spawnflags & 4)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "RebornAcrobat_nina";
			}
			else
			{
				self->NPC_type = "RebornAcrobat";
			}
		}
		else if (self->spawnflags & 8)
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "RebornBoss_nina";
			}
			else
			{
				self->NPC_type = "RebornBoss";
			}
		}
		else
		{
			if (com_outcast && com_outcast->integer == 7) //playing nina
			{
				self->NPC_type = "reborn_nina";
			}
			else
			{
				self->NPC_type = "reborn";
			}
		}
	}
#else
			self->NPC_type = "rebornforceuser";
		}
		else if (self->spawnflags & 2)
		{
			self->NPC_type = "rebornfencer";
		}
		else if (self->spawnflags & 4)
		{
			self->NPC_type = "rebornacrobat";
		}
		else if (self->spawnflags & 8)
		{
			self->NPC_type = "rebornboss";
		}
		else
		{
			self->NPC_type = "reborn";
		}
	}

	WP_SetSaberModel(NULL, CLASS_REBORN);
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Reborn_New(1 0 0) (-16 -16 -24) (16 16 40) DUAL STAFF WEAK MASTER CEILING CINEMATIC NOTSOLID STARTINSOLID SHY

Reborn is an excellent lightsaber fighter, acrobatic and uses force powers.  Full-length red saber, 200 health.

DUAL - Use 2 shorter sabers
STAFF - Uses a saber staff
WEAK - Is a bit less tough
MASTER - Is SUPER tough
CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

nodelay - set to "1" to make the Reborn not stand around and taunt the player before attacking
*/
void SP_NPC_Reborn_New(gentity_t* self)
{
	if (!self->NPC_type)
	{
#ifdef SP_GAME
		if (self->spawnflags & 8)
		{
			//tougher guys
			if (self->spawnflags & 1)
			{
				self->NPC_type = "RebornMasterDual";
			}
			else if (self->spawnflags & 2)
			{
				self->NPC_type = "RebornMasterStaff";
			}
			else
			{
				self->NPC_type = "RebornMaster";
			}
		}
		else if (self->spawnflags & 4)
		{
			//weaker guys
			if (self->spawnflags & 1)
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "reborn_dual2_nina";
				}
				else
				{
					self->NPC_type = "reborn_dual2";
				}
			}
			else if (self->spawnflags & 2)
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "reborn_staff2_nina";
				}
				else
				{
					self->NPC_type = "reborn_staff2";
				}
			}
			else
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "reborn_new2_nina";
				}
				else
				{
					self->NPC_type = "reborn_new2";
				}
			}
		}
		else
		{
			if (self->spawnflags & 1)
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "reborn_dual_nina";
				}
				else
				{
					self->NPC_type = "reborn_dual";
				}
			}
			else if (self->spawnflags & 2)
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "reborn_staff_nina";
				}
				else
				{
					self->NPC_type = "reborn_staff";
				}
			}
			else
			{
				if (com_outcast && com_outcast->integer == 7) //playing nina
				{
					self->NPC_type = "reborn_new_nina";
				}
				else
				{
					self->NPC_type = "reborn_new";
				}
			}
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Cultist_Saber(1 0 0) (-16 -16 -24) (16 16 40) MED STRONG ALL THROW CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
Uses a saber and no force powers.  100 health.

default fencer uses fast style - weak, but can attack rapidly.  Good defense.

MED - Uses medium style - average speed and attack strength, average defense.
STRONG - Uses strong style, slower than others, but can do a lot of damage with one blow.  Weak defense.
ALL - Knows all 3 styles, switches between them, good defense.
THROW - can throw their saber (level 2) - reduces their defense some (can use this spawnflag alone or in combination with any *one* of the previous 3 spawnflags)

CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

nodelay - set to "1" to make the Cultist not stand around and taunt the player before attacking
*/
void SP_NPC_Cultist_Saber(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_med_throw";
			}
			else
			{
				self->NPC_type = "cultist_saber_med";
			}
		}
		else if (self->spawnflags & 2)
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_strong_throw";
			}
			else
			{
				self->NPC_type = "cultist_saber_strong";
			}
		}
		else if (self->spawnflags & 2)
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_all_throw";
			}
			else
			{
				if (!Q_irand(0, 1))
				{
					self->NPC_type = "cultist_drain";
				}
				else
				{
					if (com_outcast && com_outcast->integer == 0) //playing academy
					{
						if (!g_newgameplusJKA->integer)
						{
							self->NPC_type = "cultist_saber_all";
						}
						else
						{
							if (!self->NPC_type)
							{
								if (!Q_irand(0, 1))
								{
									self->NPC_type = "cultist_destroyer";
								}
								else
								{
									self->NPC_type = "ShadowTrooper";
								}
							}
						}
					}
					else if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
					{
						if (!g_newgameplusJKO->integer)
						{
							self->NPC_type = "cultist_saber_all";
						}
						else
						{
							if (!self->NPC_type)
							{
								if (!Q_irand(0, 1))
								{
									self->NPC_type = "cultist_destroyer";
								}
								else
								{
									self->NPC_type = "ShadowTrooper";
								}
							}
						}
					}
					else //anything else
					{
						self->NPC_type = "cultist_saber_all";
					}
				}
			}
		}
		else
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_throw";
			}
			else
			{
				if (com_outcast && com_outcast->integer == 0) //playing academy
				{
					if (!g_newgameplusJKA->integer)
					{
						self->NPC_type = "cultist_saber";
					}
					else
					{
						if (!self->NPC_type)
						{
							if (!Q_irand(0, 1))
							{
								self->NPC_type = "cultist_destroyer";
							}
							else
							{
								self->NPC_type = "ShadowTrooper";
							}
						}
					}
				}
				else if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
				{
					if (!g_newgameplusJKO->integer)
					{
						self->NPC_type = "cultist_saber";
					}
					else
					{
						if (!self->NPC_type)
						{
							if (!Q_irand(0, 1))
							{
								self->NPC_type = "cultist_destroyer";
							}
							else
							{
								self->NPC_type = "ShadowTrooper";
							}
						}
					}
				}
				else //anything else
				{
					self->NPC_type = "cultist_saber";
				}
			}
		}
	}

	SP_NPC_spawner(self);
}
#else
		if (self->spawnflags & 4)
		{
			//weaker guys
			if (self->spawnflags & 1)
			{
				self->NPC_type = "reborn_dual2";
			}
			else if (self->spawnflags & 2)
			{
				self->NPC_type = "reborn_staff2";
			}
			else
			{
				self->NPC_type = "reborn_new2";
			}
		}
		else
		{
			if (self->spawnflags & 1)
			{
				self->NPC_type = "reborn_dual";
			}
			else if (self->spawnflags & 2)
			{
				self->NPC_type = "reborn_staff";
			}
			else
			{
				self->NPC_type = "reborn_new";
			}
		}
	}

	SP_NPC_spawner(self);
}
#endif

/*QUAKED NPC_Cultist_Saber_Powers(1 0 0) (-16 -16 -24) (16 16 40) MED STRONG ALL THROW CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
Uses a saber and has a couple low-level powers.  150 health.

default fencer uses fast style - weak, but can attack rapidly.  Good defense.

MED - Uses medium style - average speed and attack strength, average defense.
STRONG - Uses strong style, slower than others, but can do a lot of damage with one blow.  Weak defense.
ALL - Knows all 3 styles, switches between them, good defense.
THROW - can throw their saber (level 2) - reduces their defense some (can use this spawnflag alone or in combination with any *one* of the previous 3 spawnflags)

CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

nodelay - set to "1" to make the Cultist not stand around and taunt the player before attacking
*/
void SP_NPC_Cultist_Saber_Powers(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_med_throw2";
			}
			else
			{
				self->NPC_type = "cultist_saber_med2";
			}
		}
		else if (self->spawnflags & 2)
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_strong_throw2";
			}
			else
			{
				self->NPC_type = "cultist_saber_strong2";
			}
		}
#ifdef SP_GAME
		else if (self->spawnflags & 2)
		{
#else
		else if (self->spawnflags & 4)
		{
#endif
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_all_throw2";
			}
			else
			{
#ifdef SP_GAME
				if (com_outcast && com_outcast->integer == 0) //playing academy
				{
					if (!g_newgameplusJKA->integer)
					{
						self->NPC_type = "cultist_saber_all2";
					}
					else
					{
						if (!self->NPC_type)
						{
							if (!Q_irand(0, 1))
							{
								self->NPC_type = "cultist_destroyer";
							}
							else
							{
								self->NPC_type = "ShadowTrooper2";
							}
						}
					}
				}
				else if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
				{
					if (!g_newgameplusJKO->integer)
					{
						self->NPC_type = "cultist_saber_all2";
					}
					else
					{
						if (!self->NPC_type)
						{
							if (!Q_irand(0, 1))
							{
								self->NPC_type = "cultist_destroyer";
							}
							else
							{
								self->NPC_type = "ShadowTrooper2";
							}
						}
					}
				}
				else //anything else
				{
					self->NPC_type = "cultist_saber_all2";
				}
			}
#else
				self->NPC_type = "cultist_saber_all2";
			}
#endif
		}
		else
		{
			if (self->spawnflags & 8)
			{
				self->NPC_type = "cultist_saber_throw";
			}
			else
			{
				self->NPC_type = "cultist_saber2";
			}
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Cultist(1 0 0) (-16 -16 -24) (16 16 40) SABER GRIP LIGHTNING DRAIN CEILING CINEMATIC NOTSOLID STARTINSOLID SHY

Cultist uses a blaster and force powers.  40 health.

SABER - Uses a saber and no force powers
GRIP - Uses no weapon and grip, push and pull
LIGHTNING - Uses no weapon and lightning and push
DRAIN - Uses no weapons and drain and push

CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

nodelay - set to "1" to make the Cultist not stand around and taunt the player before attacking
*/
void SP_NPC_Cultist(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			self->NPC_type = NULL;
			self->spawnflags = 0; //fast, no throw
			switch (Q_irand(0, 2))
			{
			case 0: //medium
				self->spawnflags |= 1;
				break;
			case 1: //strong
				self->spawnflags |= 2;
				break;
			case 2: //all
				self->spawnflags |= 4;
				break;
			default:;
			}
			if (Q_irand(0, 1))
			{
				//throw
				self->spawnflags |= 8;
			}
			SP_NPC_Cultist_Saber(self);
			return;
		}
		if (self->spawnflags & 2)
		{
			self->NPC_type = "cultist_grip";
		}
		else if (self->spawnflags & 4)
		{
			self->NPC_type = "cultist_lightning";
		}
		else if (self->spawnflags & 8)
		{
			if (!Q_irand(0, 1))
			{
				self->NPC_type = "cultist_drain";
			}
			else
			{
				self->NPC_type = "cultist_destroyer";
			}
		}
		else
		{
			self->NPC_type = "cultist";
		}
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Cultist_Commando(1 0 0) (-16 -16 -24) (16 16 40) x x x x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY

Cultist uses dual blaster pistols and force powers.  40 health.

CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

nodelay - set to "1" to make the Cultist not stand around and taunt the player before attacking
*/
void SP_NPC_Cultist_Commando(gentity_t* self)
{
	if (!self->NPC_type)
	{
		self->NPC_type = "cultistcommando";
	}
	SP_NPC_spawner(self);
}

/*QUAKED NPC_Cultist_Destroyer(1 0 0) (-16 -16 -24) (16 16 40) x x x x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY

Cultist has no weapons, runs up to you chanting & building up a Force Destruction blast - when gets to you, screams & explodes

CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Cultist_Destroyer(gentity_t* self)
{
	self->NPC_type = "cultist_destroyer"; //"cultist_explode";
	SP_NPC_spawner(self);
}

/*QUAKED NPC_ShadowTrooper(1 0 0) (-16 -16 -24) (16 16 40) x x x x CEILING CINEMATIC NOTSOLID STARTINSOLID SHY
CEILING - Sticks to the ceiling until he sees an enemy or takes pain
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

nodelay - set to "1" to make the Cultist not stand around and taunt the player before attacking
*/
void SP_NPC_ShadowTrooper(gentity_t* self)
{
	if (!self->NPC_type)
	{
#ifdef SP_GAME
		if (com_outcast && com_outcast->integer == 7) //nina version
		{
			self->NPC_type = "ShadowTrooper3";
		}
		else
		{
#endif
			if (!Q_irand(0, 1))
			{
				self->NPC_type = "ShadowTrooper";
			}
			else
			{
				self->NPC_type = "ShadowTrooper2";
			}
		}

#ifdef SP_GAME
	}
#else
	npc_shadow_trooper_precache();
	WP_SetSaberModel(NULL, CLASS_SHADOWTROOPER);
#endif
	SP_NPC_spawner(self);
}

/*QUAKED NPC_Saboteur(1 0 0) (-16 -16 -24) (16 16 40) SNIPER PISTOL x x CLOAKED CINEMATIC NOTSOLID STARTINSOLID SHY
Has a blaster rifle, can cloak and roll

SNIPER - Has a sniper rifle, no acrobatics, but can dodge
PISTOL - Just has a pistol, can roll
COMMANDO - Has 2 pistols and can roll & dodge

CLOAKED - Starts cloaked
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Saboteur(gentity_t* self)
{
#ifdef SP_GAME
	if (!self->NPC_type)
	{
#endif
		if (self->spawnflags & 1)
		{
			self->NPC_type = "saboteursniper";
		}
		else if (self->spawnflags & 2)
		{
			self->NPC_type = "saboteurpistol";
		}
		else if (self->spawnflags & 4)
		{
			self->NPC_type = "saboteurcommando";
		}
		else
		{
			self->NPC_type = "saboteur";
		}
#ifdef SP_GAME
	}
#endif
	SP_NPC_spawner(self);
}

//=============================================================================================
//MONSTERS
//=============================================================================================

/*QUAKED NPC_Monster_Murjj (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Murjj(gentity_t* self)
{
	self->NPC_type = "Murjj";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Swamp (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Swamp(gentity_t* self)
{
	self->NPC_type = "Swamp";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Howler (1 0 0) (-16 -16 -24) (16 16 8) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Howler(gentity_t* self)
{
#ifdef SP_GAME
	if (com_outcast && com_outcast->integer == 0) //playing academy
	{
		if (!g_newgameplusJKA->integer)
		{
			self->NPC_type = "howler";
		}
		else
		{
			if (!self->NPC_type)
			{
				if (!Q_irand(0, 1))
				{
					self->NPC_type = "ShadowTrooper";
				}
				else
				{
					self->NPC_type = "ShadowTrooper2";
				}
			}
		}
	}
	else if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
		if (!g_newgameplusJKO->integer)
		{
			self->NPC_type = "howler";
		}
		else
		{
			if (!self->NPC_type)
			{
				if (!Q_irand(0, 1))
				{
					self->NPC_type = "ShadowTrooper";
				}
				else
				{
					self->NPC_type = "ShadowTrooper2";
				}
			}
		}
	}
	else //anything else
	{
		self->NPC_type = "howler";
	}
#else
	self->NPC_type = "howler";
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Rancor (1 0 0) (-30 -30 -24) (30 30 136) MUTANT FASTKILL x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
2000 health, picks people up and eats them

MUTANT - Bigger, meaner, nastier, Frencher.  Breath attack, pound attack.
FASTKILL - Kills NPCs faster
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Rancor(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		self->NPC_type = "mutant_rancor"; // (SP: MUTANT spawnflag)
	}
	else
	{
		self->NPC_type = "rancor";
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Mutant_Rancor (1 0 0) (-60 -60 -24) (60 60 360) x FASTKILL x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
Bigger, meaner, nastier, Frencher.  Breath attack, pound attack.

FASTKILL - Kills NPCs faster
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
/*QUAKED NPC_Monster_Mutant_Rancor (1 0 0) (-60 -60 -24) (60 60 360) x FASTKILL x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
Bigger, meaner, nastier, Frencher.  Breath attack, pound attack. (SP, DH 2026-11-03)

DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Mutant_Rancor(gentity_t* self)
{
	self->NPC_type = "mutant_rancor";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Wampa (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Wampa(gentity_t* self)
{
	self->NPC_type = "wampa";

#ifndef SP_GAME
	NPC_Wampa_Precache();
#endif

	SP_NPC_spawner(self);
}

/*QUAKED NPC_MineMonster (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_MineMonster(gentity_t* self)
{
#ifdef SP_GAME
	if (com_outcast && com_outcast->integer == 0) //playing academy
	{
		if (!g_newgameplusJKA->integer)
		{
			self->NPC_type = "minemonster";
		}
		else
		{
			if (!self->NPC_type)
			{
				if (!Q_irand(0, 1))
				{
					self->NPC_type = "ShadowTrooper";
				}
				else
				{
					self->NPC_type = "ShadowTrooper2";
				}
			}
		}
	}
	else if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
		if (!g_newgameplusJKO->integer)
		{
			self->NPC_type = "minemonster";
		}
		else
		{
			if (!self->NPC_type)
			{
				if (!Q_irand(0, 1))
				{
					self->NPC_type = "minemonster";
				}
				else
				{
					self->NPC_type = "howler2";
				}
			}
		}
	}
	else //anything else
	{
		self->NPC_type = "minemonster";
	}

	SP_NPC_spawner(self);
#else
	self->NPC_type = "minemonster";

	SP_NPC_spawner(self);
	NPC_MineMonster_Precache();
#endif
}

/*QUAKED NPC_Monster_Claw (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Claw(gentity_t* self)
{
	self->NPC_type = "Claw";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Glider (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Glider(gentity_t* self)
{
	self->NPC_type = "Glider";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Flier2 (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Flier2(gentity_t* self)
{
	self->NPC_type = "Flier2";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Lizard (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Lizard(gentity_t* self)
{
	self->NPC_type = "Lizard";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Fish (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Monster_Fish(gentity_t* self)
{
	self->NPC_type = "Fish";

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Monster_Sand_Creature (1 0 0) (-24 -24 -24) (24 24 0) FAST x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

turfrange - if set, they will not go beyond this dist from their spawn position
*/
void SP_NPC_Monster_Sand_Creature(gentity_t* self) //wahoo sand creature
{
	if (self->spawnflags & 1)
	{
		self->NPC_type = "sand_creature_fast";
	}
	else
	{
		self->NPC_type = "sand_creature";
	}

	SP_NPC_spawner(self);
}

//=============================================================================================
//DROIDS
//=============================================================================================

/*QUAKED NPC_Droid_Interrogator (1 0 0) (-12 -12 -24) (12 12 0) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Droid_Interrogator(gentity_t* self)
{
	self->NPC_type = "interrogator";

	SP_NPC_spawner(self);

#ifndef SP_GAME
	NPC_Interrogator_Precache();
#endif
}

/*QUAKED NPC_Droid_Probe (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Imperial Probe Droid - the multilegged floating droid that Han and Chewie shot on the ice planet Hoth
*/
void SP_NPC_Droid_Probe(gentity_t* self)
{
	self->NPC_type = "probe";

	SP_NPC_spawner(self);

#ifndef SP_GAME
	NPC_Probe_Precache();
#endif
}

/*QUAKED NPC_Droid_Mark1 (1 0 0) (-36 -36 -24) (36 36 80) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Big walking droid

*/
void SP_NPC_Droid_Mark1(gentity_t* self)
{
	self->NPC_type = "mark1";

	SP_NPC_spawner(self);

#ifndef SP_GAME
	NPC_Mark1_Precache();
#endif
}

/*QUAKED NPC_Droid_Mark2 (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Small rolling droid with one gun.

*/
void SP_NPC_Droid_Mark2(gentity_t* self)
{
	self->NPC_type = "mark2";

	SP_NPC_spawner(self);

#ifdef SP_GAME
}

/*QUAKED NPC_Droid_ATST (1 0 0) (-40 -40 -24) (40 40 248) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Droid_ATST(gentity_t* self)
{
	self->NPC_type = "atst";

	SP_NPC_spawner(self);
#else
	NPC_Mark2_Precache();
}

/*QUAKED NPC_Droid_ATST (1 0 0) (-40 -40 -24) (40 40 248) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Droid_ATST(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		self->NPC_type = "atst_vehicle";
	}
	else
	{
		self->NPC_type = "atst";
	}

	SP_NPC_spawner(self);

	NPC_ATST_Precache();
#endif
}

/*QUAKED NPC_Droid_Remote (1 0 0) (-4 -4 -24) (4 4 8) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Remote Droid - the floating round droid used by Obi Wan to train Luke about the force while on the Millenium Falcon.
*/
void SP_NPC_Droid_Remote(gentity_t* self)
{
	self->NPC_type = "remote_sp";

	SP_NPC_spawner(self);

#ifndef SP_GAME
	NPC_Remote_Precache();
#endif
}

/*QUAKED NPC_Droid_Seeker (1 0 0) (-4 -4 -24) (4 4 8) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Seeker Droid - floating round droids that shadow troopers spawn
*/
void SP_NPC_Droid_Seeker(gentity_t* self)
{
	self->NPC_type = "seeker";

	SP_NPC_spawner(self);

#ifndef SP_GAME
	NPC_Seeker_Precache();
#endif
}

/*QUAKED NPC_Droid_Sentry (1 0 0) (-24 -24 -24) (24 24 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Sentry Droid - Large, armored floating Imperial droids with 3 forward-facing gun turrets
*/
void SP_NPC_Droid_Sentry(gentity_t* self)
{
	self->NPC_type = "sentry";

	SP_NPC_spawner(self);

#ifndef SP_GAME
	NPC_Sentry_Precache();
#endif
}

/*QUAKED NPC_Droid_Gonk (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Gonk Droid - the droid that looks like a walking ice machine. Was in the Jawa land crawler, walking around talking to itself.

NOTARGET by default
*/
void SP_NPC_Droid_Gonk(gentity_t* self)
{
	self->NPC_type = "gonk";

	SP_NPC_spawner(self);

#ifndef SP_GAME
	//precache the Gonk sounds
	NPC_Gonk_Precache();
#endif
}

/*QUAKED NPC_Droid_Mouse (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

Mouse Droid - small, box shaped droid, first seen on the Death Star. Chewie yelled at it and it backed up and ran away.

NOTARGET by default
*/
void SP_NPC_Droid_Mouse(gentity_t* self)
{
	// (In a mission "mouse" is SP's mouse droid - NPC_stats.c NPC_ParmsFor. MP's own "mouse" is a Reborn with a red
	// saber; the SP maps have one that drives round - kejim_post, t1_fatal - and kejim_base one the player steers.)
	self->NPC_type = "mouse";

	SP_NPC_spawner(self);

#ifndef SP_GAME
	//precache the Mouse sounds
	NPC_Mouse_Precache();
#endif
}

/*QUAKED NPC_Droid_R2D2 (1 0 0) (-12 -12 -24) (12 12 40) IMPERIAL x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

R2D2 Droid - you probably know this one already.

NOTARGET by default
*/
void SP_NPC_Droid_R2D2(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		//imperial skin
		self->NPC_type = "r2d2_imp";
	}
	else
	{
		self->NPC_type = "r2d2";
	}

	SP_NPC_spawner(self);

#ifndef SP_GAME
	NPC_R2D2_Precache();
#endif
}

/*QUAKED NPC_Droid_R5D2 (1 0 0) (-12 -12 -24) (12 12 40) IMPERIAL ALWAYSDIE x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
ALWAYSDIE - won't go into spinning zombie AI when at low health.
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

R5D2 Droid - the droid originally chosen by Uncle Owen until it blew a bad motivator, and they took R2D2 instead.

NOTARGET by default
*/
void SP_NPC_Droid_R5D2(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		//imperial skin
		self->NPC_type = "r5d2_imp";
	}
	else
	{
		self->NPC_type = "r5d2";
	}

	SP_NPC_spawner(self);

#ifndef SP_GAME
	NPC_R5D2_Precache();
#endif
}

/*QUAKED NPC_Droid_Protocol (1 0 0) (-12 -12 -24) (12 12 40) IMPERIAL x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy

NOTARGET by default
*/
void SP_NPC_Droid_Protocol(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		//imperial skin
		self->NPC_type = "protocol_imp";
	}
	else
	{
		self->NPC_type = "protocol";
	}

	SP_NPC_spawner(self);
#ifndef SP_GAME
	NPC_Protocol_Precache();
#endif
}

/*QUAKED NPC_Droid_Assassin (1 0 0) (-12 -12 -24) (12 12 40) x x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Droid_Assassin(gentity_t* self)
{
	if (!self->NPC_type)
	{
		self->NPC_type = "assassin_droid";
	}

	SP_NPC_spawner(self);
}

/*QUAKED NPC_Droid_Saber (1 0 0) (-12 -12 -24) (12 12 40) TRAINING x x x DROPTOFLOOR CINEMATIC NOTSOLID STARTINSOLID SHY
DROPTOFLOOR - NPC can be in air, but will spawn on the closest floor surface below it
CINEMATIC - Will spawn with no default AI (BS_CINEMATIC)
NOTSOLID - Starts not solid
STARTINSOLID - Don't try to fix if spawn in solid
SHY - Spawner is shy
*/
void SP_NPC_Droid_Saber(gentity_t* self)
{
	if (!self->NPC_type)
	{
		if (self->spawnflags & 1)
		{
			self->NPC_type = "saber_droid_training";
		}
		else
		{
			self->NPC_type = "saber_droid";
		}
	}

	SP_NPC_spawner(self);
}

//NPC console commands
/*
NPC_Spawn_f
*/

#ifdef SP_GAME
static void NPC_Spawn_f()
{
	gentity_t* NPCspawner = G_Spawn();
	vec3_t forward = {}, end = {};
	trace_t trace;
	qboolean isVehicle = qfalse;
	char* target = nullptr;

	if (!NPCspawner)
	{
		gi.Printf(S_COLOR_RED"NPC_Spawn Error: Out of entities!\n");
		return;
	}

	NPCspawner->e_ThinkFunc = thinkF_G_FreeEntity;
	NPCspawner->nextthink = level.time + FRAMETIME;

	const char* npc_type = gi.argv(2);
	if (!npc_type || !npc_type[0])
	{
		gi.Printf(S_COLOR_RED"Error, expected:\n NPC spawn [NPC type (from NCPCs.cfg)]\n");
		return;
	}

	if (!Q_stricmp("vehicle", npc_type))
	{
		//spawning a vehicle
		isVehicle = qtrue;
		npc_type = gi.argv(3);
		if (!npc_type || !npc_type[0])
		{
			gi.Printf(S_COLOR_RED"Error, expected:\n NPC spawn vehicle [NPC type (from NCPCs.cfg)]\n");
			return;
		}
		target = gi.argv(4);
	}
	else if (!Q_stricmp("random", npc_type))
	{
		npc_type = gi.argv(Q_irand(3, gi.argc() - 1));
		if (!npc_type || !npc_type[0])
		{
			gi.Printf(S_COLOR_RED"Error, expected:\n NPC spawn random [npc 1] [npc 2] [npc 3] ...\n");
			return;
		}
		target = "";
	}
	else
	{
		target = G_NewString(gi.argv(3));
	}

	//Spawn it at spot of first player
	//FIXME: will gib them!
	AngleVectors(g_entities[0].client->ps.viewangles, forward, nullptr, nullptr);
	VectorNormalize(forward);
	VectorMA(g_entities[0].currentOrigin, 128, forward, end);
	gi.trace(&trace, g_entities[0].currentOrigin, nullptr, nullptr, end, 0, MASK_SOLID, static_cast<EG2_Collision>(0),
		0);
	VectorCopy(trace.endpos, end);
	end[2] -= 24;
	gi.trace(&trace, trace.endpos, nullptr, nullptr, end, 0, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
	VectorCopy(trace.endpos, end);
	end[2] += 24;
	G_SetOrigin(NPCspawner, end);
	VectorCopy(NPCspawner->currentOrigin, NPCspawner->s.origin);
	//set the yaw so that they face away from player
	NPCspawner->s.angles[1] = g_entities[0].client->ps.viewangles[1];

	gi.linkentity(NPCspawner);

	NPCspawner->NPC_type = Q_strlwr(G_NewString(npc_type));
	NPCspawner->NPC_targetname = target;

	NPCspawner->count = 1;

	NPCspawner->delay = 0;

	NPCspawner->wait = 500;

	if (isVehicle)
	{
		//must let NPC spawn func know this is a vehicle we're trying to spawn
		NPCspawner->classname = "NPC_Vehicle";
	}

	NPC_PrecacheByClassName(NPCspawner->NPC_type);
	if (!Q_stricmp("kyle_boss", NPCspawner->NPC_type))
	{
		//bah
		NPCspawner->spawnflags |= 1;
	}

	if (!Q_stricmp("key", NPCspawner->NPC_type))
	{
		//bah
		NPCspawner->message = "key";
		NPCspawner->NPC_type = "imperial";
	}
	if (!Q_stricmp("jedi_random", NPCspawner->NPC_type))
	{
		//special case, for testing
		NPCspawner->NPC_type = nullptr;
		NPCspawner->spawnflags |= 4;
		SP_NPC_Jedi(NPCspawner);
	}
	else if (!Q_stricmp("sith_random", NPCspawner->NPC_type))
	{
		//special case, for testing
		NPCspawner->NPC_type = nullptr;
		NPCspawner->spawnflags |= 4;
		SP_NPC_Sith(NPCspawner);
	}
	else if (!Q_stricmp("imperial", NPCspawner->NPC_type))
	{
		//special case, for testing
		NPCspawner->NPC_type = nullptr;
		NPCspawner->spawnflags |= 0;
		SP_NPC_Imperial(NPCspawner);
	}
	else if (!Q_stricmp("impofficer", NPCspawner->NPC_type))
	{
		//special case, for testing
		NPCspawner->NPC_type = nullptr;
		NPCspawner->spawnflags |= 1;
		SP_NPC_Imperial(NPCspawner);
	}
	else if (!Q_stricmp("impcommander", NPCspawner->NPC_type))
	{
		//special case, for testing
		NPCspawner->NPC_type = nullptr;
		NPCspawner->spawnflags |= 2;
		SP_NPC_Imperial(NPCspawner);
	}
	else if (!Q_stricmp("Random_Object", NPCspawner->NPC_type))
	{
		//special case, for testing
		NPCspawner->NPC_type = nullptr;
		NPCspawner->spawnflags |= 4;
		SP_NPC_Random_Object(NPCspawner);
	}
	else if (isVehicle)
	{
		SP_NPC_Vehicle(NPCspawner);
	}
	else
	{
		NPC_Spawn(NPCspawner, NPCspawner, NPCspawner);
	}
}

/*
NPC_Kill_f
*/

static void NPC_Kill_f()
{
	int n = 0;
	team_t killTeam = TEAM_FREE;
	qboolean killNonSF = qfalse;

	char* name = gi.argv(2);

	if (!*name || !name[0])
	{
		gi.Printf(S_COLOR_RED"Error, Expected:\n");
		gi.Printf(S_COLOR_RED"NPC kill '[NPC targetname]' - kills NPCs with certain targetname\n");
		gi.Printf(S_COLOR_RED"or\n");
		gi.Printf(S_COLOR_RED"NPC kill 'all' - kills all NPCs\n");
		gi.Printf(S_COLOR_RED"or\n");
		gi.Printf(
			S_COLOR_RED"NPC team '[teamname]' - kills all NPCs of a certain team ('nonally' is all but your allies)\n");
		return;
	}

	if (Q_stricmp("team", name) == 0)
	{
		name = gi.argv(3);

		if (!*name || !name[0])
		{
			gi.Printf(S_COLOR_RED"NPC_Kill Error: 'npc kill team' requires a team name!\n");
			gi.Printf(S_COLOR_RED"Valid team names are:\n");
#else
gentity_t* NPC_SpawnType(const gentity_t* ent, const char* npc_type, const char* targetname, const qboolean isVehicle)
{
	gentity_t* NPCspawner = G_Spawn();
	vec3_t forward = { 0 }, end = { 0 };
	trace_t trace = { 0 };

	if (!NPCspawner)
	{
		Com_Printf(S_COLOR_RED"NPC_Spawn Error: Out of entities!\n");
		return NULL;
	}

	NPCspawner->think = G_FreeEntity;
	NPCspawner->nextthink = level.time + FRAMETIME;

	if (!npc_type)
	{
		return NULL;
	}

	if (!npc_type[0])
	{
		Com_Printf(
			S_COLOR_RED"Error, expected one of:\n"S_COLOR_WHITE
			" NPC spawn [NPC type (from ext_data/mpnpcs)]\n NPC spawn vehicle [VEH type (from ext_data/vehicles)]\n");
		return NULL;
	}

	if (!ent || !ent->client)
	{
		//screw you, go away
		return NULL;
	}

	//rwwFIXMEFIXME: Care about who is issuing this command/other clients besides 0?
	//Spawn it at spot of first player
	//FIXME: will gib them!
	AngleVectors(ent->client->ps.viewangles, forward, NULL, NULL);
	VectorNormalize(forward);
	VectorMA(ent->r.currentOrigin, 128, forward, end);
	trap->Trace(&trace, ent->r.currentOrigin, NULL, NULL, end, 0, MASK_SOLID, qfalse, 0, 0);
	VectorCopy(trace.endpos, end);
	end[2] -= 24;
	trap->Trace(&trace, trace.endpos, NULL, NULL, end, 0, MASK_SOLID, qfalse, 0, 0);
	VectorCopy(trace.endpos, end);
	end[2] += 24;
	G_SetOrigin(NPCspawner, end);
	VectorCopy(NPCspawner->r.currentOrigin, NPCspawner->s.origin);
	//set the yaw so that they face away from player
	NPCspawner->s.angles[1] = ent->client->ps.viewangles[1];

	trap->LinkEntity((sharedEntity_t*)NPCspawner);

	NPCspawner->NPC_type = G_NewString(npc_type);

	if (targetname)
	{
		NPCspawner->NPC_targetname = G_NewString(targetname);
	}

	NPCspawner->count = 1;

	NPCspawner->delay = 0;

	if (isVehicle)
	{
		NPCspawner->classname = "NPC_Vehicle";
	}

	//call precache funcs for James' builds
	if (!Q_stricmp("gonk", NPCspawner->NPC_type))
	{
		NPC_Gonk_Precache();
	}
	else if (!Q_stricmp("mouse", NPCspawner->NPC_type))
	{
		NPC_Mouse_Precache();
	}
	else if (!Q_strncmp("r2d2", NPCspawner->NPC_type, 4))
	{
		NPC_R2D2_Precache();
	}
	else if (!Q_stricmp("atst", NPCspawner->NPC_type))
	{
		NPC_ATST_Precache();
	}
	else if (!Q_strncmp("r5d2", NPCspawner->NPC_type, 4))
	{
		NPC_R5D2_Precache();
	}
	else if (!Q_stricmp("mark1", NPCspawner->NPC_type))
	{
		NPC_Mark1_Precache();
	}
	else if (!Q_stricmp("mark2", NPCspawner->NPC_type))
	{
		NPC_Mark2_Precache();
	}
	else if (!Q_stricmp("interrogator", NPCspawner->NPC_type))
	{
		NPC_Interrogator_Precache();
	}
	else if (!Q_stricmp("rosh_dark", NPCspawner->NPC_type))
	{
		npc_rosh_dark_precache();
	}
	else if (!Q_stricmp("probe", NPCspawner->NPC_type))
	{
		NPC_Probe_Precache();
	}
	else if (!Q_stricmp("seeker", NPCspawner->NPC_type))
	{
		NPC_Seeker_Precache();
	}
	else if (!Q_stricmp("remote", NPCspawner->NPC_type))
	{
		NPC_Remote_Precache();
	}
	else if (!Q_strncmp("shadowtrooper", NPCspawner->NPC_type, 13))
	{
		npc_shadow_trooper_precache();
	}
	else if (!Q_stricmp("minemonster", NPCspawner->NPC_type))
	{
		NPC_MineMonster_Precache();
	}
	else if (!Q_stricmp("howler", NPCspawner->NPC_type))
	{
		NPC_Howler_Precache();
	}
	else if (!Q_stricmp("sentry", NPCspawner->NPC_type))
	{
		NPC_Sentry_Precache();
	}
	else if (!Q_stricmp("protocol", NPCspawner->NPC_type))
	{
		NPC_Protocol_Precache();
	}
	else if (!Q_stricmp("galak_mech", NPCspawner->NPC_type))
	{
		NPC_GalakMech_Precache();
	}
	else if (!Q_stricmp("wampa", NPCspawner->NPC_type))
	{
		NPC_Wampa_Precache();
	}
	else
	{
		NPC_PrecacheByClassName(NPCspawner->NPC_type);
	}

	return NPC_Spawn_Do(NPCspawner);
}

static void NPC_Spawn_f(gentity_t* ent)
{
	char npc_type[1024] = { 0 };
	char targetname[1024] = { 0 };
	qboolean isVehicle = qfalse;

	trap->Argv(2, npc_type, 1024);
	if (Q_stricmp("vehicle", npc_type) == 0)
	{
		isVehicle = qtrue;
		trap->Argv(3, npc_type, 1024);
		trap->Argv(4, targetname, 1024);
	}
	else
	{
		trap->Argv(3, targetname, 1024);
	}

	NPC_SpawnType(ent, npc_type, targetname, isVehicle);
}

/*
NPC_Kill_f
*/
extern stringID_table_t TeamTable[];

static void NPC_Kill_f(void)
{
	int n = 0;
	char name[1024] = { 0 };
	npcteam_t killTeam = NPCTEAM_FREE;
	qboolean killNonSF = qfalse;

	trap->Argv(2, name, 1024);

	if (!name[0])
	{
		Com_Printf(S_COLOR_RED"Error, Expected:\n");
		Com_Printf(S_COLOR_RED"NPC kill '[NPC targetname]' - kills NPCs with certain targetname\n");
		Com_Printf(S_COLOR_RED"or\n");
		Com_Printf(S_COLOR_RED"NPC kill 'all' - kills all NPCs\n");
		Com_Printf(S_COLOR_RED"or\n");
		Com_Printf(
			S_COLOR_RED"NPC team '[teamname]' - kills all NPCs of a certain team ('nonally' is all but your allies)\n");
		return;
	}

	if (Q_stricmp("team", name) == 0)
	{
		trap->Argv(3, name, 1024);

		if (!name[0])
		{
			Com_Printf(S_COLOR_RED"NPC_Kill Error: 'npc kill team' requires a team name!\n");
			Com_Printf(S_COLOR_RED"Valid team names are:\n");
#endif
			for (n = TEAM_FREE + 1; n < TEAM_NUM_TEAMS; n++)
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_RED"%s\n", GetStringForID(TeamTable, n));
			}
			gi.Printf(S_COLOR_RED"nonally - kills all but your teammates\n");
#else
				Com_Printf(S_COLOR_RED"%s\n", TeamNames[n]);
			}
			Com_Printf(S_COLOR_RED"nonally - kills all but your teammates\n");
#endif
			return;
		}

		if (Q_stricmp("nonally", name) == 0)
		{
			killNonSF = qtrue;
		}
		else
		{
#ifdef SP_GAME
			killTeam = static_cast<team_t>(GetIDForString(TeamTable, name));

			if (killTeam == static_cast<team_t>(-1))
			{
				gi.Printf(S_COLOR_RED"NPC_Kill Error: team '%s' not recognized\n", name);
				gi.Printf(S_COLOR_RED"Valid team names are:\n");
#else
			killTeam = GetIDForString(TeamTable, name);

			if (killTeam == NPCTEAM_FREE)
			{
				Com_Printf(S_COLOR_RED"NPC_Kill Error: team '%s' not recognized\n", name);
				Com_Printf(S_COLOR_RED"Valid team names are:\n");
#endif
				for (n = TEAM_FREE + 1; n < TEAM_NUM_TEAMS; n++)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_RED"%s\n", GetStringForID(TeamTable, n));
				}
				gi.Printf(S_COLOR_RED"nonally - kills all but your teammates\n");
#else
					Com_Printf(S_COLOR_RED"%s\n", TeamNames[n]);
				}
				Com_Printf(S_COLOR_RED"nonally - kills all but your teammates\n");
#endif
				return;
			}
		}
	}

	for (n = 1; n < ENTITYNUM_MAX_NORMAL; n++)
	{
		gentity_t* player = &g_entities[n];
		if (!player->inuse)
		{
			continue;
		}
		if (killNonSF)
		{
			if (player)
			{
				if (player->client)
				{
#ifdef SP_GAME
					if (player->client->playerTeam != TEAM_PLAYER)
					{
						gi.Printf(S_COLOR_GREEN"Killing NPC %s named %s\n", player->NPC_type, player->targetname);
						player->health = 0;
						GEntity_DieFunc(player, player, player, player->max_health, MOD_UNKNOWN);
#else
					if (player->client->playerTeam != NPCTEAM_PLAYER)
					{
						Com_Printf(S_COLOR_GREEN"Killing NPC %s named %s\n", player->NPC_type, player->targetname);
						player->health = 0;

						if (player->die && player->client)
						{
							player->die(player, player, player, player->client->pers.maxHealth, MOD_UNKNOWN);
						}
#endif
					}
				}
				else if (player->NPC_type && player->classname && player->classname[0] && Q_stricmp(
					"NPC_starfleet", player->classname) != 0)
				{
					//A spawner, remove it
#ifdef SP_GAME
					gi.Printf(S_COLOR_GREEN"Removing NPC spawner %s with NPC named %s\n", player->NPC_type,
						player->NPC_targetname);
#else
					Com_Printf(S_COLOR_GREEN"Removing NPC spawner %s with NPC named %s\n", player->NPC_type,
						player->NPC_targetname);
#endif
					G_FreeEntity(player);
				}
			}
		}
		else if (player && player->NPC && player->client)
		{
#ifdef SP_GAME
			if (killTeam != TEAM_FREE)
			{
#else
			if (killTeam != NPCTEAM_FREE)
			{
#endif
				if (player->client->playerTeam == killTeam)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_GREEN"Killing NPC %s named %s\n", player->NPC_type, player->targetname);
					player->health = 0;
					GEntity_DieFunc(player, player, player, player->max_health, MOD_UNKNOWN);
#else
					Com_Printf(S_COLOR_GREEN"Killing NPC %s named %s\n", player->NPC_type, player->targetname);
					player->health = 0;
					if (player->die)
					{
						player->die(player, player, player, player->client->pers.maxHealth, MOD_UNKNOWN);
					}
#endif
				}
			}
			else if (player->targetname && Q_stricmp(name, player->targetname) == 0
				|| Q_stricmp(name, "all") == 0)
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_GREEN"Killing NPC %s named %s\n", player->NPC_type, player->targetname);
				player->client->ps.stats[STAT_HEALTH] = 0;
				player->health = 0;
				GEntity_DieFunc(player, player, player, 100, MOD_UNKNOWN);
#else
				Com_Printf(S_COLOR_GREEN"Killing NPC %s named %s\n", player->NPC_type, player->targetname);
				player->health = 0;
				player->client->ps.stats[STAT_HEALTH] = 0;
				if (player->die)
				{
					player->die(player, player, player, 100, MOD_UNKNOWN);
				}
#endif
			}
		}
		else if (player && player->SHR_svFlags & SVF_NPC_PRECACHE)
		{
			//a spawner
			if (player->targetname && Q_stricmp(name, player->targetname) == 0
				|| Q_stricmp(name, "all") == 0)
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_GREEN"Removing NPC spawner %s named %s\n", player->NPC_type, player->targetname);
#else
				Com_Printf(S_COLOR_GREEN"Removing NPC spawner %s named %s\n", player->NPC_type, player->targetname);
#endif
				G_FreeEntity(player);
			}
		}
	}
}

static void NPC_PrintScore(const gentity_t* ent)
{
#ifdef SP_GAME
	gi.Printf("%s: %d\n", ent->targetname, ent->client->ps.persistant[PERS_SCORE]);
}

/*
Svcmd_NPC_f

parse and dispatch bot commands
*/
qboolean showBBoxes = qfalse;

void Svcmd_NPC_f()
{
	const char* cmd = gi.argv(1);

	if (!*cmd)
	{
		gi.Printf("Valid NPC commands are:\n");
		gi.Printf(" spawn [NPC type (from *.npc files)]\n");
		gi.Printf(
			" spawn vehicle [NPC type (from *.npc files, only for NPCs that are CLASS_VEHICLE and have a .veh file)]\n");
		gi.Printf(" kill [NPC targetname] or [all(kills all NPCs)] or 'team [teamname]'\n");
		gi.Printf(" showbounds (draws exact bounding boxes of NPCs)\n");
		gi.Printf(" score [NPC targetname] (prints number of kills per NPC)\n");
	}
	else if (Q_stricmp(cmd, "spawn") == 0)
	{
		// npc_spawn_recent (ported from MD 9, 2026-11-10): remember the last "npc spawn ..." line so
		// that "vstr npc_spawn_recent" (bindable in the controls list) spawns the same NPC again.
		if (gi.argc() > 2 && gi.argv(2)[0])
		{
			char recent[MAX_STRING_CHARS] = {};
			Q_strncpyz(recent, "npc spawn", sizeof recent);
			for (int i = 2; i < gi.argc(); i++)
			{
				Q_strcat(recent, sizeof recent, " ");
				Q_strcat(recent, sizeof recent, gi.argv(i));
			}
			gi.cvar_set("npc_spawn_recent", recent);
		}
		NPC_Spawn_f();
#else
	Com_Printf("%s: %d\n", ent->targetname, ent->client->ps.persistant[PERS_SCORE]);
}

/*
Svcmd_NPC_f

parse and dispatch bot commands
*/
qboolean showBBoxes = qfalse;

void Cmd_NPC_f(gentity_t* ent)
{
	char cmd[1024] = { 0 };

	trap->Argv(1, cmd, 1024);

	if (!cmd[0])
	{
		Com_Printf("Valid NPC commands are:\n");
		Com_Printf(" spawn [NPC type (from NPCs.cfg)]\n");
		Com_Printf(" kill [NPC targetname] or [all(kills all NPCs)] or 'team [teamname]'\n");
		Com_Printf(" showbounds (draws exact bounding boxes of NPCs)\n");
		Com_Printf(" score [NPC targetname] (prints number of kills per NPC)\n");
	}
	else if (Q_stricmp(cmd, "spawn") == 0)
	{
		NPC_Spawn_f(ent);
#endif
	}
	else if (Q_stricmp(cmd, "kill") == 0)
	{
		NPC_Kill_f();
	}
	else if (Q_stricmp(cmd, "showbounds") == 0)
	{
		//Toggle on and off
		showBBoxes = showBBoxes ? qfalse : qtrue;
	}
	else if (Q_stricmp(cmd, "score") == 0)
	{
#ifdef SP_GAME
		char* cmd2 = gi.argv(2);
		gentity_t* ent = nullptr;

		if (!cmd2 || !cmd2[0])
		{
			//Show the score for all NPCs
			gi.Printf("SCORE LIST:\n");
			for (int i = 0; i < ENTITYNUM_WORLD; i++)
			{
				ent = &g_entities[i];
				if (!ent || !ent->client)
				{
					continue;
				}
				NPC_PrintScore(ent);
			}
		}
		else
		{
			if ((ent = G_Find(nullptr, FOFS(targetname), cmd2)) != nullptr && ent->client)
			{
				NPC_PrintScore(ent);
			}
			else
			{
				gi.Printf("ERROR: NPC score - no such NPC %s\n", cmd2);
			}
		}
	}
}

// The rancor that lives on mp/duel7 (2026-10-26): when the map starts a rancor NPC spawns in the pit, and
// g_rancorPitRespawn seconds after it dies a new one spawns, over and over. g_rancorPit 0 = off,
// g_rancorPitMap = the map (default mp/duel7). Called every frame from G_RunFrame.
// 2026-11-26: the snow maps get a wampa the same way: g_wampaPitMaps = the maps (default "mp/ctf2 mp/duel9",
// a list split by spaces; g_rancorPitMap may be a list too). g_rancorPit and g_rancorPitRespawn cover both.
// 2026-11-26: more animals, a few of each, at spawn points round the map (not one in the middle): howlers
// (g_howlerMaps "mp/duel6 mp/ctf3"), mine monsters (g_mineMonsterMaps "mp/ctf_bonus1 mp/ctf4 mp/ffa_bonus
// mp/ffa_bonus4 mp/ffa3") and mouse droids (g_mouseMaps "mp/ctf1 mp/ctf5 mp/ffa1 mp/ffa4"), g_howlerCount /
// g_mineMonsterCount / g_mouseCount of them (3, at most 8). Each kind is looked after on its own (pitCreatures).
static cvar_t* g_rancorPit = nullptr;
static cvar_t* g_rancorPitMap = nullptr;
static cvar_t* g_rancorPitRespawn = nullptr;
#else
		char cmd2[1024] = { 0 };
		const gentity_t* thisent = NULL;

		trap->Argv(2, cmd2, sizeof cmd2);

		if (!cmd2[0])
		{
			//Show the score for all NPCs

			Com_Printf("SCORE LIST:\n");
			for (int i = 0; i < ENTITYNUM_WORLD; i++)
			{
				thisent = &g_entities[i];
				if (!thisent || !thisent->client)
				{
					continue;
				}
				NPC_PrintScore(thisent);
			}
		}
		else
		{
			if ((thisent = G_Find(NULL, FOFS(targetname), cmd2)) != NULL && thisent->client)
			{
				NPC_PrintScore(thisent);
			}
			else
			{
				Com_Printf("ERROR: NPC score - no such NPC %s\n", cmd2);
			}
		}
	}
}

void Cmd_AdminNPC_f(gentity_t* ent)
{
	char cmd[1024] = { 0 };

	if (!(ent->r.svFlags & SVF_ADMIN))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Must login with /adminlogin (password)\n\"");
		return;
	}

	trap->Argv(1, cmd, 1024);

	if (!cmd[0])
	{
		Com_Printf("Valid NPC commands are:\n");
		Com_Printf(" spawn [NPC type (from NPCs.cfg)]\n");
		Com_Printf(" kill [NPC targetname] or [all(kills all NPCs)] or 'team [teamname]'\n");
	}
	else if (Q_stricmp(cmd, "spawn") == 0)
	{
		NPC_Spawn_f(ent);
	}
	else if (Q_stricmp(cmd, "kill") == 0)
	{
		NPC_Kill_f();
	}
}
#endif

// The rancor that lives on mp/duel7 (2026-10-26): when the map starts a rancor NPC spawns in the pit, and
// g_rancorPitRespawn seconds after it dies a new one spawns, over and over. g_rancorPit 0 = off,
// g_rancorPitMap = the map (default mp/duel7). Called every frame from G_RunFrame.
// 2026-11-26: the snow maps get a wampa the same way: g_wampaPitMaps = the maps (default "mp/ctf2 mp/duel9",
// a list split by spaces; g_rancorPitMap may be a list too). g_rancorPit and g_rancorPitRespawn cover both.
// 2026-11-26: more animals, a few of each, at spawn points round the map (not one in the middle): howlers
// (g_howlerMaps "mp/duel6 mp/ctf3"), mine monsters (g_mineMonsterMaps "mp/ctf_bonus1 mp/ctf4 mp/ffa_bonus
// mp/ffa_bonus4 mp/ffa3") and mouse droids (g_mouseMaps "mp/ctf1 mp/ctf5 mp/ffa1 mp/ffa4"), g_howlerCount /
// g_mineMonsterCount / g_mouseCount of them (3, at most 8). Each kind is looked after on its own (pitCreatures).
static int rancorPitNextCheck = 0;

// the animals (rancor and wampa: one, in the middle of the spawn points; the others: a few, round the map)
typedef struct
{
	const char* npcType;
	int npcClass;
	const char* mapsCvar;		// maps it lives on (a list)
	const char* mapsDefault;
	const char* countCvar;		// how many (NULL = one)
	float halfWidth;			// room it needs to spawn
	float height;
	qboolean middle;			// in the middle of the spawn points (else at one of them)
} pitCreature_t;

static const pitCreature_t pitCreatures[] = {
	{ "rancor", CLASS_RANCOR, "g_rancorPitMap", "mp/duel7", NULL, 72.0f, 150.0f, qtrue },
	{ "wampa", CLASS_WAMPA, "g_wampaPitMaps", "mp/ctf2 mp/duel9", NULL, 40.0f, 110.0f, qtrue },
	{ "howler", CLASS_HOWLER, "g_howlerMaps", "mp/duel6 mp/ctf3", "g_howlerCount", 24.0f, 56.0f, qfalse },
	{ "minemonster", CLASS_MINEMONSTER, "g_mineMonsterMaps", "mp/ctf_bonus1 mp/ctf4 mp/ffa_bonus mp/ffa_bonus4 mp/ffa3",
		"g_mineMonsterCount", 24.0f, 48.0f, qfalse },
	{ "mouse", CLASS_MOUSE, "g_mouseMaps", "mp/ctf1 mp/ctf5 mp/ffa1 mp/ffa4", "g_mouseCount", 16.0f, 32.0f, qfalse },
};
#define NUM_PIT_CREATURES ((int)(sizeof pitCreatures / sizeof pitCreatures[0]))
#ifdef SP_GAME
static cvar_t* pitMapsCvar[NUM_PIT_CREATURES];
static cvar_t* pitCountCvar[NUM_PIT_CREATURES];
static cvar_t* g_ambientMax = nullptr;
static cvar_t* g_ambientLife = nullptr;
#define PIT_MAPS_STRING(t) (pitMapsCvar[t] ? pitMapsCvar[t]->string : "")
#define PIT_COUNT_INT(t) (pitCountCvar[t] ? pitCountCvar[t]->integer : 3)
#else
static vmCvar_t pitMapsCvar[NUM_PIT_CREATURES];
static vmCvar_t pitCountCvar[NUM_PIT_CREATURES];
static vmCvar_t ambientMaxCvar;
static vmCvar_t ambientLifeCvar;
static qboolean pitCvarsRegistered = qfalse;
#define PIT_MAPS_STRING(t) (trap->Cvar_Update(&pitMapsCvar[t]), pitMapsCvar[t].string)
#define PIT_COUNT_INT(t) (trap->Cvar_Update(&pitCountCvar[t]), pitCountCvar[t].integer)
#endif

// is the map in list ("mp/duel7" or "mp/ctf2 mp/duel9"; maps/ and .bsp are optional both sides)
static qboolean G_RancorPitMapListed(const char* list)
{
	const char* name = level.mapname;
	const char* p = list;
	size_t nameLen = 0;

	if (!p || !p[0])
	{
		return qfalse;
	}
	if (!Q_stricmpn(name, "maps/", 5))
	{
		name += 5;
	}
	nameLen = strlen(name);
	if (nameLen > 4 && !Q_stricmp(name + nameLen - 4, ".bsp"))
	{
		nameLen -= 4;
	}
	while (*p)
	{
		const char* word = NULL;
		size_t len = 0;

		while (*p == ' ' || *p == ',' || *p == ';' || *p == '\t')
		{
			p++;
		}
		word = p;
		while (*p && *p != ' ' && *p != ',' && *p != ';' && *p != '\t')
		{
			p++;
		}
		len = (size_t)(p - word);
		if (len > 5 && !Q_stricmpn(word, "maps/", 5))
		{
			word += 5;
			len -= 5;
		}
		if (len > 4 && !Q_stricmpn(word + len - 4, ".bsp", 4))
		{
			len -= 4;
		}
		if (len && len == nameLen && !Q_stricmpn(name, word, (int)len))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// 2026-11-26: map life from a data file. ext_data/sje_ambient.dat says what lives on each map: a block per map (or
// "mapA mapB" in quotes for several) with "npc" lines ("<NPC type> <how many> [middle] [calm] [respawn <s>]") and
// "civilians" / "civilianTypes" for the wandering civilians. Only when the file is missing do the cvar lists above
// (g_rancorPitMap, g_wampaPitMaps, g_howlerMaps ...) still decide. Everything spawned here is named sje_ambient:
// killing it scores nothing (MP), and "calm" ones have no side and no gun and wander, like the civilians.
// g_ambientMax caps how many of them are about at once (24).
#define AMBIENT_FILE		"ext_data/sje_ambient.dat"
#define AMBIENT_NAME		"sje_ambient"
#define MAX_AMBIENT_SLOTS	16

typedef struct
{
	char npcType[64];
	int count;				// how many (0-8)
	float halfWidth;		// room it needs to spawn
	float height;
	qboolean middle;		// one spot in the middle of the spawn points (else round one of them)
	qboolean calm;			// no side, no weapon, wanders
	int respawn;			// seconds before a dead one comes back (0 = g_rancorPitRespawn)
	int fails;				// spawns that came back with no NPC (a bad type: given up after 5)
	qboolean neutral;		// keeps its weapon, leaves everyone alone until hurt (or called by an alarm)
	qboolean spectate;		// stands round the middle and watches the fight
	qboolean scavenge;		// picks up dropped weapons and items (calm as well)
	qboolean alarm;			// when it has an enemy, calls the "neutral" ones near it
} ambientSlot_t;

static ambientSlot_t ambientSlots[MAX_AMBIENT_SLOTS];
static int numAmbientSlots = 0;
static int ambientCivilians = -1;			// civilians the map wants (-1 = it says nothing: g_civilians)
static char ambientCivilianTypes[512];	// "" = g_civilianTypes
static char ambientMapName[MAX_QPATH];
static int ambientLastTime = 0;
static int pitRespawnTime[MAX_AMBIENT_SLOTS];	// when the next missing one spawns (0 = not set)
static qboolean pitSpawnedAll[MAX_AMBIENT_SLOTS];	// all of them have been there once (respawns wait)
static qboolean pitPrecached[MAX_AMBIENT_SLOTS];
static int rancorPitCreature = 0; // the slot being looked after (index into ambientSlots)
static void G_CivilianCalm(gentity_t* civ);
static void G_AmbientRegisterCvars(void);
static qboolean G_AmbientReadFile(void);

// the room an NPC type needs (the big ones by name, else a person, or a big unknown creature in the middle)
static void G_AmbientSize(ambientSlot_t* slot)
{
	static const struct { const char* type; float half, height; } sizes[] = {
		{ "rancor", 72.0f, 150.0f },{ "mutant_rancor", 72.0f, 150.0f },{ "wampa", 40.0f, 110.0f },
		{ "howler", 24.0f, 56.0f },{ "minemonster", 24.0f, 48.0f },{ "mouse", 16.0f, 32.0f },
		{ "gonk", 16.0f, 40.0f },{ "r2d2", 16.0f, 48.0f },{ "r5d2", 16.0f, 48.0f },
		{ "probe", 24.0f, 48.0f },{ "interrogator", 16.0f, 32.0f },{ "sentry", 24.0f, 48.0f },
	};
	int i = 0;

	for (i = 0; i < (int)(sizeof sizes / sizeof sizes[0]); i++)
	{
		if (!Q_stricmp(slot->npcType, sizes[i].type))
		{
			slot->halfWidth = sizes[i].half;
			slot->height = sizes[i].height;
			return;
		}
	}
	slot->halfWidth = slot->middle && !slot->spectate ? 40.0f : 20.0f;
	slot->height = slot->middle && !slot->spectate ? 110.0f : 64.0f;
}

// an "npc" line: "<NPC type> <how many> [middle] [calm] [respawn <seconds>]"
static void G_AmbientAddSlot(const char* line)
{
	char buf[256] = { 0 };
	char* words[12] = { 0 };
	char* s = NULL;
	int n = 0, i = 0;
	ambientSlot_t* slot = NULL;

	if (numAmbientSlots >= MAX_AMBIENT_SLOTS)
	{
		Com_Printf(S_COLOR_YELLOW "%s: more than %d npc lines for %s, the rest are left out\n", AMBIENT_FILE, MAX_AMBIENT_SLOTS, level.mapname);
		return;
	}
	Q_strncpyz(buf, line, sizeof buf);
	for (s = strtok(buf, " \t,"); s && n < 12; s = strtok(NULL, " \t,"))
	{
		words[n++] = s;
	}
	if (!n)
	{
		return;
	}
	slot = &ambientSlots[numAmbientSlots];
	memset(slot, 0, sizeof * slot);
	Q_strncpyz(slot->npcType, words[0], sizeof slot->npcType);
	slot->count = 1;
	for (i = 1; i < n; i++)
	{
		if (words[i][0] >= '0' && words[i][0] <= '9')
		{
			slot->count = atoi(words[i]);
		}
		else if (!Q_stricmp(words[i], "middle"))
		{
			slot->middle = qtrue;
		}
		else if (!Q_stricmp(words[i], "calm"))
		{
			slot->calm = qtrue;
		}
		else if (!Q_stricmp(words[i], "neutral"))
		{
			slot->neutral = qtrue;
		}
		else if (!Q_stricmp(words[i], "spectate"))
		{
			slot->spectate = qtrue;
			slot->middle = qtrue; // round the middle of the map
		}
		else if (!Q_stricmp(words[i], "scavenge"))
		{
			slot->scavenge = qtrue;
			slot->calm = qtrue;
		}
		else if (!Q_stricmp(words[i], "alarm"))
		{
			slot->alarm = qtrue;
		}
		else if (!Q_stricmp(words[i], "respawn") && i + 1 < n)
		{
			slot->respawn = atoi(words[++i]);
		}
		else
		{
			Com_Printf(S_COLOR_YELLOW "%s: \"%s\" in npc \"%s\" is not known (count, middle, calm, neutral, spectate, scavenge, alarm, respawn <s>)\n", AMBIENT_FILE, words[i], line);
		}
	}
	slot->count = slot->count < 0 ? 0 : slot->count > 8 ? 8 : slot->count;
	G_AmbientSize(slot);
	numAmbientSlots++;
}

// "sound" and "effect" lines (see G_AmbientExtrasThink)
#define MAX_AMBIENT_SOUNDS			8
#define MAX_AMBIENT_EFFECTS			8
#define MAX_AMBIENT_EFFECT_SPOTS	8
typedef struct
{
	int index;
	int minMs, maxMs;
	int next;
} ambientSound_t;
typedef struct
{
	int index;
	int count;
	int minMs, maxMs;
	int numSpots;
	vec3_t spots[MAX_AMBIENT_EFFECT_SPOTS];
	int next[MAX_AMBIENT_EFFECT_SPOTS];
} ambientEffect_t;
static ambientSound_t ambientSounds[MAX_AMBIENT_SOUNDS];
static int numAmbientSounds = 0;
static ambientEffect_t ambientEffects[MAX_AMBIENT_EFFECTS];
static int numAmbientEffects = 0;
static void G_AmbientResetLife(void);
static void G_AmbientTag(const gentity_t* ent, int slot);

// splits a value into words (at most max), returns how many
static int G_AmbientWords(const char* line, char* buf, const int bufSize, char** words, const int max)
{
	char* s = NULL;
	int n = 0;

	Q_strncpyz(buf, line, bufSize);
	for (s = strtok(buf, " \t,"); s && n < max; s = strtok(NULL, " \t,"))
	{
		words[n++] = s;
	}
	return n;
}

// a "sound" line: "<sound file> [<min seconds> <max seconds>]" (30 - 90 when left out)
static void G_AmbientAddSound(const char* line)
{
	char buf[256] = { 0 };
	char* words[4] = { 0 };
	const int n = G_AmbientWords(line, buf, sizeof buf, words, 4);
	ambientSound_t* snd = NULL;

	if (!n)
	{
		return;
	}
	if (numAmbientSounds >= MAX_AMBIENT_SOUNDS)
	{
		Com_Printf(S_COLOR_YELLOW "%s: more than %d sound lines for %s, the rest are left out\n", AMBIENT_FILE, MAX_AMBIENT_SOUNDS, level.mapname);
		return;
	}
	snd = &ambientSounds[numAmbientSounds];
	memset(snd, 0, sizeof * snd);
	snd->minMs = (n > 1 ? atoi(words[1]) : 30) * 1000;
	snd->maxMs = (n > 2 ? atoi(words[2]) : 90) * 1000;
	snd->minMs = snd->minMs < 2000 ? 2000 : snd->minMs;
	snd->maxMs = snd->maxMs < snd->minMs ? snd->minMs : snd->maxMs;
	snd->index = G_SoundIndex(words[0]);
	numAmbientSounds++;
}

// an "effect" line: "<effect file> [<how many spots> [<min seconds> <max seconds>]]" (3 spots, 4 - 10 s when left out)
static void G_AmbientAddEffect(const char* line)
{
	char buf[256] = { 0 };
	char* words[5] = { 0 };
	const int n = G_AmbientWords(line, buf, sizeof buf, words, 5);
	ambientEffect_t* fx = NULL;

	if (!n)
	{
		return;
	}
	if (numAmbientEffects >= MAX_AMBIENT_EFFECTS)
	{
		Com_Printf(S_COLOR_YELLOW "%s: more than %d effect lines for %s, the rest are left out\n", AMBIENT_FILE, MAX_AMBIENT_EFFECTS, level.mapname);
		return;
	}
	fx = &ambientEffects[numAmbientEffects];
	memset(fx, 0, sizeof * fx);
	fx->count = n > 1 ? atoi(words[1]) : 3;
	fx->count = fx->count < 1 ? 1 : fx->count > MAX_AMBIENT_EFFECT_SPOTS ? MAX_AMBIENT_EFFECT_SPOTS : fx->count;
	fx->minMs = (n > 2 ? atoi(words[2]) : 4) * 1000;
	fx->maxMs = (n > 3 ? atoi(words[3]) : 10) * 1000;
	fx->minMs = fx->minMs < 500 ? 500 : fx->minMs;
	fx->maxMs = fx->maxMs < fx->minMs ? fx->minMs : fx->maxMs;
	fx->index = G_EffectIndex(words[0]);
	numAmbientEffects++;
}

#ifdef SP_GAME
#define AMB_MODEL_INDEX(m)	G_ModelIndex(m)
#else
#define AMB_MODEL_INDEX(m)	G_model_index(m)
#endif
// "flyby" lines: a ship model crossing the sky now and then (see G_AmbientFlybyThink)
#define MAX_AMBIENT_FLYBYS		6
#define MAX_ACTIVE_FLYBYS		4
typedef struct
{
	int model;
	int loopSound;			// engine loop on the ship
	int passSound;			// played as it goes over
	float speed;
	int minMs, maxMs;
	int next;
} ambientFlyby_t;
typedef struct
{
	int ent;				// entity number + 1
	int passTime;			// when it is over the middle (the pass sound)
	int endTime;
} ambientFlyer_t;
static ambientFlyby_t ambientFlybys[MAX_AMBIENT_FLYBYS];
static int numAmbientFlybys = 0;
static ambientFlyer_t ambientFlyers[MAX_ACTIVE_FLYBYS];
static int ambientSkyChecked = 0;	// 0 = not yet, 1 = the map has open sky, -1 = none (indoors)
static vec3_t ambientSkyCenter;
static float ambientSkyHeight;
static void G_AmbientFlybyThink(void);
static void G_AmbientFreeStrayFlyers(void);
static char ambientFlybyClass[] = "sje_ambient_flyby";

// a "flyby" line: "<ship> [<min seconds> <max seconds>]" (60 - 150 when left out). Ships: tie, xwing, falcon,
// shuttle; or your own: "<model.md3> <sound folder (with loop.wav and flyby.mp3)> [<min> <max>]"
static void G_AmbientAddFlyby(const char* line)
{
	static const struct { const char* name; const char* model; const char* sounds; float speed; } ships[] = {
		{ "tie", "models/map_objects/ships/tie_vader.md3", "sound/vehicles/tie-advanced", 2200.0f },
		{ "xwing", "models/map_objects/ships/x_wing.md3", "sound/vehicles/a-wing", 2000.0f },
		{ "falcon", "models/map_objects/ships/falcon.md3", "sound/vehicles/yt-1300", 1500.0f },
		{ "shuttle", "models/map_objects/cinematics/shuttle.md3", "sound/vehicles/Y-wing", 900.0f },
	};
	char buf[256] = { 0 };
	char* words[5] = { 0 };
	const int n = G_AmbientWords(line, buf, sizeof buf, words, 5);
	const char* model = NULL;
	const char* sounds = NULL;
	float speed = 1800.0f;
	int timeWord = 1, k = 0;
	ambientFlyby_t* fb = NULL;

	if (!n)
	{
		return;
	}
	if (numAmbientFlybys >= MAX_AMBIENT_FLYBYS)
	{
		Com_Printf(S_COLOR_YELLOW "%s: more than %d flyby lines for %s, the rest are left out\n", AMBIENT_FILE, MAX_AMBIENT_FLYBYS, level.mapname);
		return;
	}
	for (k = 0; k < (int)(sizeof ships / sizeof ships[0]); k++)
	{
		if (!Q_stricmp(words[0], ships[k].name))
		{
			model = ships[k].model;
			sounds = ships[k].sounds;
			speed = ships[k].speed;
		}
	}
	if (!model)
	{
		if (!strchr(words[0], '/') || n < 2)
		{
			Com_Printf(S_COLOR_YELLOW "%s: flyby \"%s\": ships are tie, xwing, falcon, shuttle, or \"<model.md3> <sound folder>\"\n", AMBIENT_FILE, line);
			return;
		}
		model = words[0];
		sounds = words[1];
		timeWord = 2;
	}
	fb = &ambientFlybys[numAmbientFlybys];
	memset(fb, 0, sizeof * fb);
	fb->model = AMB_MODEL_INDEX(model);
	fb->loopSound = G_SoundIndex(va("%s/loop.wav", sounds));
	fb->passSound = G_SoundIndex(va("%s/flyby.mp3", sounds));
	fb->speed = speed;
	fb->minMs = (n > timeWord ? atoi(words[timeWord]) : 60) * 1000;
	fb->maxMs = (n > timeWord + 1 ? atoi(words[timeWord + 1]) : 150) * 1000;
	fb->minMs = fb->minMs < 5000 ? 5000 : fb->minMs;
	fb->maxMs = fb->maxMs < fb->minMs ? fb->minMs : fb->maxMs;
	numAmbientFlybys++;
}

// reads the blocks for this map out of the file (qfalse = no file)
static qboolean G_AmbientParse(const char* buf)
{
	const char* p = buf;

	COM_BeginParseSession(AMBIENT_FILE);
	while (p)
	{
		char maps[256] = { 0 };
		qboolean ours = qfalse;
		const char* token = COM_ParseExt(&p, qtrue);

		if (!token[0])
		{
			break;
		}
		Q_strncpyz(maps, token, sizeof maps);
		token = COM_ParseExt(&p, qtrue);
		if (Q_stricmp(token, "{"))
		{
			Com_Printf(S_COLOR_YELLOW "%s: no { after %s\n", AMBIENT_FILE, maps);
			break;
		}
		ours = G_RancorPitMapListed(maps);
		while (1)
		{
			char key[32] = { 0 };

			token = COM_ParseExt(&p, qtrue);
			if (!token[0] || !Q_stricmp(token, "}"))
			{
				break;
			}
			Q_strncpyz(key, token, sizeof key);
			token = COM_ParseExt(&p, qfalse);
			if (!Q_stricmp(key, "npc"))
			{
				if (ours)
				{
					G_AmbientAddSlot(token);
				}
			}
			else if (!Q_stricmp(key, "sound"))
			{
				if (ours)
				{
					G_AmbientAddSound(token);
				}
			}
			else if (!Q_stricmp(key, "flyby"))
			{
				if (ours)
				{
					G_AmbientAddFlyby(token);
				}
			}
			else if (!Q_stricmp(key, "effect"))
			{
				if (ours)
				{
					G_AmbientAddEffect(token);
				}
			}
			else if (!Q_stricmp(key, "civilians"))
			{
				if (ours)
				{
					ambientCivilians = atoi(token);
				}
			}
			else if (!Q_stricmp(key, "civilianTypes"))
			{
				if (ours)
				{
					Q_strncpyz(ambientCivilianTypes, token, sizeof ambientCivilianTypes);
				}
			}
			else
			{
				Com_Printf(S_COLOR_YELLOW "%s: unknown key \"%s\" in %s (npc, sound, effect, flyby, civilians, civilianTypes)\n", AMBIENT_FILE, key, maps);
			}
		}
	}
	return qtrue;
}

// no file: the old cvar lists (rancor, wampa, howlers, mine monsters, mice)
static void G_AmbientFromCvars(void)
{
	int t = 0;

	for (t = 0; t < NUM_PIT_CREATURES && numAmbientSlots < MAX_AMBIENT_SLOTS; t++)
	{
		ambientSlot_t* slot = &ambientSlots[numAmbientSlots];

		if (!G_RancorPitMapListed(PIT_MAPS_STRING(t)))
		{
			continue;
		}
		memset(slot, 0, sizeof * slot);
		Q_strncpyz(slot->npcType, pitCreatures[t].npcType, sizeof slot->npcType);
		slot->count = 1;
		if (pitCreatures[t].countCvar)
		{
			const int c = PIT_COUNT_INT(t);
			slot->count = c < 0 ? 0 : c > 8 ? 8 : c;
		}
		slot->halfWidth = pitCreatures[t].halfWidth;
		slot->height = pitCreatures[t].height;
		slot->middle = pitCreatures[t].middle;
		numAmbientSlots++;
	}
}

// a new map (or map_restart / loaded game): read what lives here
static void G_AmbientMapCheck(void)
{
	if (level.time >= ambientLastTime && !Q_stricmp(level.mapname, ambientMapName))
	{
		ambientLastTime = level.time;
		return;
	}
	ambientLastTime = level.time;
	Q_strncpyz(ambientMapName, level.mapname, sizeof ambientMapName);
	numAmbientSlots = 0;
	ambientCivilians = -1;
	ambientCivilianTypes[0] = 0;
	memset(ambientSlots, 0, sizeof ambientSlots);
	numAmbientSounds = 0;
	numAmbientEffects = 0;
	numAmbientFlybys = 0;
	G_AmbientFreeStrayFlyers(); // map_restart / loaded game: ships nobody looks after
	ambientSkyChecked = 0;
	G_AmbientResetLife();
	memset(pitRespawnTime, 0, sizeof pitRespawnTime);
	memset(pitSpawnedAll, 0, sizeof pitSpawnedAll);
	memset(pitPrecached, 0, sizeof pitPrecached);
	rancorPitNextCheck = 0;
	G_AmbientRegisterCvars();
	if (!G_AmbientReadFile())
	{
		G_AmbientFromCvars();
	}
}

// MP: killing these scores nothing (g_combat.c)
qboolean G_IsAmbientNPC(const gentity_t* ent)
{
	return ent && ent->s.number >= MAX_CLIENTS && ent->NPC && ent->targetname
		&& (!Q_stricmp(ent->targetname, AMBIENT_NAME) || !Q_stricmp(ent->targetname, "sje_civilian")) ? qtrue : qfalse;
}

#ifdef SP_GAME
static void G_AmbientRegisterCvars(void)
{
	if (g_rancorPit)
	{
		return;
	}
	g_rancorPit = gi.cvar("g_rancorPit", "1", CVAR_ARCHIVE);
	g_rancorPitRespawn = gi.cvar("g_rancorPitRespawn", "30", CVAR_ARCHIVE);
	g_ambientMax = gi.cvar("g_ambientMax", "24", CVAR_ARCHIVE);
	g_ambientLife = gi.cvar("g_ambientLife", "1", CVAR_ARCHIVE); // the setup menu's "Ambient Life"
	for (int t = 0; t < NUM_PIT_CREATURES; t++)
	{
		pitMapsCvar[t] = gi.cvar(pitCreatures[t].mapsCvar, pitCreatures[t].mapsDefault, CVAR_ARCHIVE);
		pitCountCvar[t] = pitCreatures[t].countCvar ? gi.cvar(pitCreatures[t].countCvar, "3", CVAR_ARCHIVE) : nullptr;
	}
	g_rancorPitMap = pitMapsCvar[0];
}

static qboolean G_AmbientReadFile(void)
{
	char* file = nullptr;
	qboolean ok = qfalse;

	if (gi.FS_ReadFile(AMBIENT_FILE, reinterpret_cast<void**>(&file)) <= 0 || !file)
	{
		return qfalse;
	}
	ok = G_AmbientParse(file);
	gi.FS_FreeFile(file);
	return ok;
}

static const char* G_RancorPitNPCType()
{
#else
static void G_AmbientRegisterCvars(void)
{
	int t = 0;

	if (pitCvarsRegistered)
	{
		return;
	}
	for (t = 0; t < NUM_PIT_CREATURES; t++)
	{
		trap->Cvar_Register(&pitMapsCvar[t], pitCreatures[t].mapsCvar, pitCreatures[t].mapsDefault, CVAR_ARCHIVE);
		if (pitCreatures[t].countCvar)
		{
			trap->Cvar_Register(&pitCountCvar[t], pitCreatures[t].countCvar, "3", CVAR_ARCHIVE);
		}
	}
	trap->Cvar_Register(&ambientMaxCvar, "g_ambientMax", "24", CVAR_ARCHIVE);
	trap->Cvar_Register(&ambientLifeCvar, "g_ambientLife", "1", CVAR_ARCHIVE); // the setup menu's "Ambient Life"
	pitCvarsRegistered = qtrue;
}

static qboolean G_AmbientReadFile(void)
{
	static char ambient_buf[65536];
	fileHandle_t f = 0;
	const int len = trap->FS_Open(AMBIENT_FILE, &f, FS_READ);

	if (len <= 0 || len >= (int)sizeof ambient_buf)
	{
		if (f)
		{
			trap->FS_Close(f);
		}
		if (len >= (int)sizeof ambient_buf)
		{
			Com_Printf(S_COLOR_YELLOW "%s is too big (%d bytes, %d at most)\n", AMBIENT_FILE, len, (int)sizeof ambient_buf - 1);
		}
		return qfalse;
	}
	trap->FS_Read(ambient_buf, len, f);
	trap->FS_Close(f);
	ambient_buf[len] = 0;
	return G_AmbientParse(ambient_buf);
}

static const char* G_RancorPitNPCType(void)
{
#endif
	return ambientSlots[rancorPitCreature].npcType;
}

#ifdef SP_GAME
static int G_RancorPitAlive()
{
	int alive = 0;

	for (int i = 1; i < globals.num_entities; i++)
	{
#else
static int G_RancorPitAlive(void)
{
	int i = 0, alive = 0;

	for (i = MAX_CLIENTS; i < level.num_entities; i++)
	{
#endif
		gentity_t* ent = &g_entities[i];
		if (ent->inuse && ent->NPC && ent->client && ent->health > 0 && ent->targetname && !Q_stricmp(ent->targetname, AMBIENT_NAME)
			&& ent->NPC_type && !Q_stricmp(ent->NPC_type, ambientSlots[rancorPitCreature].npcType))
		{
			alive++;
			G_AmbientTag(ent, rancorPitCreature);
		}
	}
	return alive;
}

// Rancor-sized room (2026-10-26 fix: the first version checked a box smaller than the rancor,
// so it could spawn half inside a wall or a doorway). Solid + monster clip, not players.
#define RANCORPIT_MASK (MASK_SOLID | CONTENTS_MONSTERCLIP)
#define RANCORPIT_HALFWIDTH 72.0f
#define RANCORPIT_HEIGHT 150.0f

// drops spot onto the floor below it; qfalse when there is no floor within 512 units
static qboolean G_RancorPitFloor(vec3_t spot)
{
	vec3_t start = { 0 }, end = { 0 };
#ifdef SP_GAME
	trace_t tr;
#else
	trace_t tr = { 0 };
#endif

	VectorCopy(spot, start);
	start[2] += 32;
	VectorCopy(spot, end);
	end[2] -= 512;
	SHR_Trace(&tr, start, NULL, NULL, end, ENTITYNUM_NONE, RANCORPIT_MASK);
	if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
	{
		return qfalse;
	}
	VectorCopy(tr.endpos, spot);
	return qtrue;
}

// pos = a floor point: room for the whole rancor standing there
static qboolean G_RancorPitRoom(const vec3_t pos)
{
	const float half = ambientSlots[rancorPitCreature].halfWidth;
	const float height = ambientSlots[rancorPitCreature].height;
	vec3_t mins = { 0 }, maxs = { 0 };
	vec3_t start = { 0 };
#ifdef SP_GAME
	trace_t tr;
#else
	trace_t tr = { 0 };
#endif

	VectorSet(mins, -half, -half, 0);
	VectorSet(maxs, half, half, height);
	VectorCopy(pos, start);
	start[2] += 18; // step height, so a bumpy floor does not count as a wall
	SHR_Trace(&tr, start, mins, maxs, start, ENTITYNUM_NONE, RANCORPIT_MASK);
	return (qboolean)!(tr.startsolid || tr.allsolid);
}

static qboolean G_RancorPitNobodyNear(const vec3_t spot)
{
	int i = 0;

#ifdef SP_GAME
	for (i = 0; i < globals.num_entities; i++)
	{
#else
	for (i = 0; i < level.num_entities; i++)
	{
#endif
		const gentity_t* ent = &g_entities[i];
		if (ent->inuse && ent->client && ent->health > 0)
		{
			const float dx = ent->SHR_currentOrigin[0] - spot[0];
			const float dy = ent->SHR_currentOrigin[1] - spot[1];
#ifdef SP_GAME
			if (dx * dx + dy * dy < 192.0f * 192.0f && fabsf(ent->currentOrigin[2] - spot[2]) < 160.0f)
			{
#else
			if (dx * dx + dy * dy < 192.0f * 192.0f && fabs(ent->r.currentOrigin[2] - spot[2]) < 160.0f)
			{
#endif
				return qfalse;
			}
		}
	}
	return qtrue;
}

// a straight, open line between the two floor points (so the spot is in the same pit, not behind a wall)
static qboolean G_RancorPitClearLine(const vec3_t a, const vec3_t b)
{
	vec3_t start = { 0 }, end = { 0 };
#ifdef SP_GAME
	trace_t tr;
#else
	trace_t tr = { 0 };
#endif

	VectorCopy(a, start);
	start[2] += 64;
	VectorCopy(b, end);
	end[2] += 64;
	SHR_Trace(&tr, start, NULL, NULL, end, ENTITYNUM_NONE, RANCORPIT_MASK);
	return (qboolean)(tr.fraction >= 1.0f && !tr.startsolid && !tr.allsolid);
}

#ifdef SP_GAME
// SP / MP differences for the map life code below (the MP copy has its own)
#define AMB_ORG(e)			((e)->currentOrigin)
#define AMB_MINS(e)			((e)->mins)
#define AMB_MAXS(e)			((e)->maxs)
#define AMB_NUM_ENTS		(globals.num_entities)
#define AMB_FIRST_NPC		1
#define AMB_TRACE(tr, s, mn, mx, en, pass, mask) gi.trace((tr), (s), (mn), (mx), (en), (pass), (mask), static_cast<EG2_Collision>(0), 0)
#define AMB_NEUTRAL			TEAM_NEUTRAL
#define AMB_SABER_ON(e)		((e)->client->ps.weapon == WP_SABER && (e)->client->ps.SaberActive())
#define AMB_HAS_ANIM(e, a)	PM_HasAnimation((e), (a))
#define AMB_IS_PLAYER(e)	((e)->s.number == 0 && (e)->client)
#define AMB_LIFE_ON			(g_ambientLife && g_ambientLife->integer)
#define AMB_SOUND_AT(org, idx) G_SoundAtSpot((org), (idx), qfalse)
#define AMB_EFFECT_AT(fx, org) do { const vec3_t amb_up = { 0, 0, 1 }; G_PlayEffect((fx), (org), amb_up); } while (0)
#define AMB_LAUNCH(item, org, vel) LaunchItem((item), (org), (vel), nullptr)
#define AMB_LAST_ATTACKER(e)	((e)->client->ps.persistant[PERS_ATTACKER])
#define AMB_SVFLAGS(e)		((e)->svFlags)
#define AMB_LINK(e)			gi.linkentity(e)
#define AMB_SOUND_ON(e, idx)	G_Sound((e), (idx))
#define AMB_EVAL_TRAJ(tr, t, out)	EvaluateTrajectory((tr), (t), (out))
extern void G_SoundAtSpot(vec3_t org, int sound_index, qboolean broadcast);
extern void G_PlayEffect(int fx_id, const vec3_t origin, const vec3_t fwd);
extern gentity_t* LaunchItem(gitem_t* item, const vec3_t origin, const vec3_t velocity, const char* target);
extern qboolean PM_HasAnimation(const gentity_t* ent, int animation);
#else
// SP / MP differences for the map life code below (the SP copy has its own)
#define AMB_ORG(e)			((e)->r.currentOrigin)
#define AMB_MINS(e)			((e)->r.mins)
#define AMB_MAXS(e)			((e)->r.maxs)
#define AMB_NUM_ENTS		(level.num_entities)
#define AMB_FIRST_NPC		MAX_CLIENTS
#define AMB_TRACE(tr, s, mn, mx, en, pass, mask) trap->Trace((tr), (s), (mn), (mx), (en), (pass), (mask), qfalse, 0, 0)
#define AMB_NEUTRAL			NPCTEAM_NEUTRAL
#define AMB_SABER_ON(e)		((e)->client->ps.weapon == WP_SABER && (e)->client->ps.saberHolstered < 2)
#define AMB_HAS_ANIM(e, a)	BG_HasAnimation((e)->localAnimIndex, (a))
#define AMB_IS_PLAYER(e)	((e)->s.number < MAX_CLIENTS && (e)->client && (e)->client->pers.connected == CON_CONNECTED \
							&& (e)->client->sess.sessionTeam != TEAM_SPECTATOR)
#define AMB_LIFE_ON			(ambientLifeCvar.integer)
#define AMB_SOUND_AT(org, idx) G_SoundAtLoc((org), CHAN_AUTO, (idx))
#define AMB_EFFECT_AT(fx, org) do { vec3_t amb_up = { -90, 0, 0 }; G_PlayEffectID((fx), (org), amb_up); } while (0)
#define AMB_LAUNCH(item, org, vel) LaunchItem((item), (org), (vel))
#define AMB_LAST_ATTACKER(e)	((e)->client->lasthurt_client)
#define AMB_SVFLAGS(e)		((e)->r.svFlags)
#define AMB_LINK(e)			trap->LinkEntity((sharedEntity_t*)(e))
#define AMB_SOUND_ON(e, idx)	G_Sound((e), CHAN_AUTO, (idx))
#define AMB_EVAL_TRAJ(tr, t, out)	BG_EvaluateTrajectory((tr), (t), (out))
extern void G_SoundAtLoc(vec3_t loc, int channel, int soundIndex);
extern gentity_t* G_PlayEffectID(int fxID, vec3_t org, vec3_t ang);
extern gentity_t* LaunchItem(gitem_t* item, vec3_t origin, vec3_t velocity);
extern void NPC_SetMoveGoal(const gentity_t* ent, vec3_t point, int radius, qboolean isNavGoal, int combatPoint, gentity_t* targetEnt);
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
#endif

//---------------------------------------------------------------------------------------------------------------------
// Map life that does things (2026-11-26). Flags on an "npc" line in ext_data/sje_ambient.dat:
//   calm      no side, no weapon, wanders
//   neutral   keeps its weapon and walks about, leaves everyone alone until somebody hurts it (or an alarm calls it),
//             then fights back for a while
//   spectate  stands round the middle of the map and watches the fight (duel maps), now and then a gesture
//   scavenge  (calm as well) walks to dropped weapons and items and picks them up; killing it drops them again
//   alarm     when it has an enemy, every "neutral" one within 1500 joins in (a probe droid calling the troopers)
// And for all of them: the calm ones, spectators, scavengers, wandering civilians and mice run from a lit saber,
// gunfire, a big creature or an explosion (people with nowhere to run cower), rancors and wampas hunt the smaller
// animals, and "sound" / "effect" lines give the map random sounds and effects.
// g_ambientLife 0 turns all of it off and takes away what is there (the setup menu has it as "Ambient Life").
//---------------------------------------------------------------------------------------------------------------------
#define AMBIENT_FLEE_SABER		220.0f	// a lit saber this close
#define AMBIENT_FLEE_FIRE		400.0f	// somebody shooting this close
#define AMBIENT_FLEE_BEAST		420.0f	// a rancor, wampa, howler ... this close
#define AMBIENT_FLEE_DIST		400.0f	// how far they try to run
#define AMBIENT_HUNT_RANGE		700.0f
#define AMBIENT_ALARM_RANGE		1500.0f
#define AMBIENT_SCAVENGE_RANGE	900.0f
#define AMBIENT_MAX_CARRY		3
#define AMBIENT_ANGRY_TIME		20000	// ms a hurt "neutral" one stays angry

static int ambientSlotOf[MAX_GENTITIES];			// slot + 1 of an NPC spawned here (0 = not ours)
static const char* ambientTag[MAX_GENTITIES];		// its NPC_type pointer then (a reused entity has another)
static int ambientFleeUntil[MAX_GENTITIES];		// no new flee check before this
static int ambientAngryUntil[MAX_GENTITIES];
static int ambientLastHealth[MAX_GENTITIES];
static int ambientAlarmNext[MAX_GENTITIES];
static gitem_t* ambientCarry[MAX_GENTITIES][AMBIENT_MAX_CARRY];
static int ambientCarryNum[MAX_GENTITIES];
static int ambientFleeNext = 0;
static int ambientExtrasNext = 0;
static qboolean ambientEffectsPlaced = qfalse;
static qboolean ambientLifeWas = qtrue;
static vec3_t ambientSpawnPts[64];
static int numAmbientSpawnPts = -1;			// -1 = not looked up yet
static int ambientStrollNext[MAX_GENTITIES];
static int ambientStillSince[MAX_GENTITIES];
static vec3_t ambientLastPos[MAX_GENTITIES];
static int ambientTalkNext[MAX_GENTITIES];
static qboolean ambientStroll[MAX_GENTITIES];	// stands still in BS_WANDER (no nav): strolls to spots

static void G_AmbientResetLife(void)
{
	memset(ambientSlotOf, 0, sizeof ambientSlotOf);
	memset((void*)ambientTag, 0, sizeof ambientTag);
	memset(ambientFleeUntil, 0, sizeof ambientFleeUntil);
	memset(ambientAngryUntil, 0, sizeof ambientAngryUntil);
	memset(ambientLastHealth, 0, sizeof ambientLastHealth);
	memset(ambientAlarmNext, 0, sizeof ambientAlarmNext);
	memset(ambientCarry, 0, sizeof ambientCarry);
	memset(ambientCarryNum, 0, sizeof ambientCarryNum);
	ambientFleeNext = 0;
	ambientExtrasNext = 0;
	ambientEffectsPlaced = qfalse;
	numAmbientSpawnPts = -1;
	memset(ambientStrollNext, 0, sizeof ambientStrollNext);
	memset(ambientStillSince, 0, sizeof ambientStillSince);
	memset(ambientLastPos, 0, sizeof ambientLastPos);
	memset(ambientStroll, 0, sizeof ambientStroll);
	memset(ambientTalkNext, 0, sizeof ambientTalkNext);
}

static ambientSlot_t* G_AmbientSlotOf(const gentity_t* ent)
{
	const int n = ent->s.number;

	if (n < 0 || n >= MAX_GENTITIES || !ambientSlotOf[n] || ambientTag[n] != ent->NPC_type || ambientSlotOf[n] > numAmbientSlots)
	{
		return NULL;
	}
	return &ambientSlots[ambientSlotOf[n] - 1];
}

static void G_AmbientTag(const gentity_t* ent, const int slot)
{
	const int n = ent->s.number;

	if (n >= 0 && n < MAX_GENTITIES && (ambientSlotOf[n] != slot + 1 || ambientTag[n] != ent->NPC_type))
	{
		ambientSlotOf[n] = slot + 1;
		ambientTag[n] = ent->NPC_type;
		ambientAngryUntil[n] = 0;
		ambientLastHealth[n] = ent->health;
		ambientCarryNum[n] = 0;
	}
}

static qboolean G_AmbientIsBeast(const gentity_t* ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_HOWLER:
	case CLASS_MINEMONSTER:
	case CLASS_SAND_CREATURE:
		return qtrue;
	default:
		return qfalse;
	}
}

static qboolean G_AmbientIsDroid(const gentity_t* ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_MOUSE:
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_PROTOCOL:
		return qtrue;
	default:
		return qfalse;
	}
}

// does this one run from danger (the calm ones, spectators, scavengers, civilians, little droids)
static qboolean G_AmbientFlees(const gentity_t* ent)
{
	const ambientSlot_t* slot = NULL;

	if (!G_IsAmbientNPC(ent))
	{
		return qfalse;
	}
	if (ent->targetname && !Q_stricmp(ent->targetname, "sje_civilian"))
	{
		return qtrue;
	}
	slot = G_AmbientSlotOf(ent);
	if (slot && slot->neutral)
	{
		return qfalse; // armed, fights back
	}
	if (slot && (slot->calm || slot->spectate || slot->scavenge))
	{
		return qtrue;
	}
	return G_AmbientIsDroid(ent);
}

// any danger near self? danger = where it is
static qboolean G_AmbientDanger(const gentity_t* self, vec3_t danger)
{
	const float* org = AMB_ORG(self);
	int i = 0;

	for (i = 0; i < AMB_NUM_ENTS; i++)
	{
		const gentity_t* ent = &g_entities[i];
		float range = 0.0f;

		if (ent == self || !ent->inuse || !ent->client || ent->health <= 0)
		{
			continue;
		}
		if (!ent->NPC && !AMB_IS_PLAYER(ent))
		{
			continue;
		}
		if (ent->NPC && G_AmbientFlees(ent))
		{
			continue; // another frightened one is no danger
		}
		if (G_AmbientIsBeast(ent) && ent->client->NPC_class != self->client->NPC_class)
		{
			range = AMBIENT_FLEE_BEAST;
		}
		if (AMB_SABER_ON(ent) && range < AMBIENT_FLEE_SABER)
		{
			range = AMBIENT_FLEE_SABER;
		}
		if (ent->client->ps.weaponstate == WEAPON_FIRING && ent->client->ps.weapon != WP_SABER
			&& ent->client->ps.weapon != WP_NONE && ent->client->ps.weapon != WP_MELEE && range < AMBIENT_FLEE_FIRE)
		{
			range = AMBIENT_FLEE_FIRE;
		}
		if (range <= 0.0f || fabs(AMB_ORG(ent)[2] - org[2]) > 192.0f)
		{
			continue;
		}
		if (DistanceSquared(AMB_ORG(ent), org) < range * range)
		{
			VectorCopy(AMB_ORG(ent), danger);
			return qtrue;
		}
	}
	// shots, explosions, things breaking (the NPC alert events)
	for (i = 0; i < level.numAlertEvents; i++)
	{
		const float r = level.alertEvents[i].radius < 600.0f ? level.alertEvents[i].radius : 600.0f;

		if (level.alertEvents[i].level < AEL_DANGER || level.time - level.alertEvents[i].timestamp > 600
			|| level.alertEvents[i].owner == self)
		{
			continue;
		}
		if (DistanceSquared(level.alertEvents[i].position, org) < r * r)
		{
			VectorCopy(level.alertEvents[i].position, danger);
			return qtrue;
		}
	}
	return qfalse;
}

// an open spot on the floor away from the danger (straight away first, then up to 90 degrees off it)
static qboolean G_AmbientFleeSpot(const gentity_t* self, const vec3_t danger, vec3_t out)
{
	static const float offs[7] = { 0.0f, 30.0f, -30.0f, 60.0f, -60.0f, 90.0f, -90.0f };
	vec3_t away = { 0 }, start = { 0 }, end = { 0 }, mins = { 0 }, maxs = { 0 };
	float best = 0.0f, baseYaw = 0.0f;
	int k = 0;

	VectorSubtract(AMB_ORG(self), danger, away);
	away[2] = 0;
	if (VectorNormalize(away) < 1.0f)
	{
		away[0] = Q_flrand(-1.0f, 1.0f);
		away[1] = Q_flrand(-1.0f, 1.0f);
	}
	baseYaw = atan2f(away[1], away[0]);
	VectorCopy(AMB_MINS(self), mins);
	VectorCopy(AMB_MAXS(self), maxs);
	mins[2] += 18.0f; // steps
	if (mins[2] > maxs[2] - 1.0f)
	{
		mins[2] = maxs[2] - 1.0f;
	}
	VectorCopy(AMB_ORG(self), start);
	for (k = 0; k < 7; k++)
	{
		const float yaw = baseYaw + offs[k] * ((float)M_PI / 180.0f);
		trace_t tr;
		trace_t down;
		vec3_t spot = { 0 }, below = { 0 };
		float dist = 0.0f, score = 0.0f;

		VectorCopy(start, end);
		end[0] += cosf(yaw) * AMBIENT_FLEE_DIST;
		end[1] += sinf(yaw) * AMBIENT_FLEE_DIST;
		AMB_TRACE(&tr, start, mins, maxs, end, self->s.number, MASK_NPCSOLID);
		if (tr.allsolid)
		{
			continue;
		}
		dist = tr.fraction * AMBIENT_FLEE_DIST - 16.0f;
		if (dist < 96.0f)
		{
			continue;
		}
		VectorCopy(start, spot);
		spot[0] += cosf(yaw) * dist;
		spot[1] += sinf(yaw) * dist;
		VectorCopy(spot, below);
		below[2] -= 96.0f;
		AMB_TRACE(&down, spot, NULL, NULL, below, self->s.number, MASK_NPCSOLID);
		if (down.fraction >= 1.0f || down.allsolid)
		{
			continue; // a ledge
		}
		score = dist - k * 12.0f;
		if (score > best)
		{
			best = score;
			VectorCopy(spot, out);
		}
	}
	return best > 0.0f ? qtrue : qfalse;
}

static void G_AmbientStartFlee(gentity_t* self, const vec3_t danger)
{
	vec3_t spot = { 0 };
	const int n = self->s.number;

	if (G_AmbientFleeSpot(self, danger, spot))
	{
		NPC_SetMoveGoal(self, spot, 24, qfalse, -1, NULL);
		self->NPC->tempBehavior = BS_FLEE;
		self->NPC->scriptFlags &= ~SCF_WALKING;
		TIMER_Set(self, "flee", Q_irand(3000, 5000));
		TIMER_Set(self, "panic", 6000);
		ambientFleeUntil[n] = level.time + 1500;
		return;
	}
	// nowhere to run: people cower, droids just stay put
	if (!G_AmbientIsDroid(self) && AMB_HAS_ANIM(self, BOTH_COWER1))
	{
		NPC_SetAnim(self, SETANIM_BOTH, BOTH_COWER1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	ambientFleeUntil[n] = level.time + 3000;
}

// four times a second: everything that runs from danger looks about
static void G_AmbientFleeThink(void)
{
	int i = 0;

	if (level.time < ambientFleeNext)
	{
		return;
	}
	ambientFleeNext = level.time + 250;
	for (i = AMB_FIRST_NPC; i < AMB_NUM_ENTS && i < MAX_GENTITIES; i++)
	{
		gentity_t* ent = &g_entities[i];
		vec3_t danger = { 0 };

		if (!ent->inuse || !ent->client || !ent->NPC || ent->health <= 0 || level.time < ambientFleeUntil[i])
		{
			continue;
		}
		if (!G_AmbientFlees(ent))
		{
			continue;
		}
		if (G_AmbientDanger(ent, danger))
		{
			G_AmbientStartFlee(ent, danger);
		}
	}
}

// a random player (or bot) to put a sound near; NULL = none
static const gentity_t* G_AmbientRandomPlayer(void)
{
	const gentity_t* pick = NULL;
	int i = 0, seen = 0;

	for (i = 0; i < MAX_CLIENTS && i < AMB_NUM_ENTS; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (ent->inuse && ent->client && ent->health > 0 && AMB_IS_PLAYER(ent) && Q_irand(0, seen++) == 0)
		{
			pick = ent;
		}
	}
	return pick;
}

// the map's spawn points (deathmatch, single player, team), at most max
static int G_AmbientSpawnPoints(vec3_t* spots, const int max)
{
	static const char* names[] = { "info_player_deathmatch", "info_player_start", "team_CTF_redplayer",
		"team_CTF_blueplayer", "team_CTF_redspawn", "team_CTF_bluespawn" };
	int num = 0, k = 0;

	for (k = 0; k < (int)(sizeof names / sizeof names[0]) && num < max; k++)
	{
		gentity_t* found = NULL;
		while ((found = G_Find(found, FOFS(classname), names[k])) != NULL && num < max)
		{
			VectorCopy(found->s.origin, spots[num]);
			num++;
		}
	}
	return num;
}

// the "effect" lines get their spots once: round the spawn points, on the floor, in the same room
static void G_AmbientPlaceEffects(void)
{
	vec3_t spawns[64];
	const int numSpawns = G_AmbientSpawnPoints(spawns, 64);
	int e = 0;

	ambientEffectsPlaced = qtrue;
	if (!numSpawns)
	{
		return;
	}
	for (e = 0; e < numAmbientEffects; e++)
	{
		ambientEffect_t* fx = &ambientEffects[e];
		int k = 0, tries = 0;

		fx->numSpots = 0;
		for (k = 0; k < fx->count && fx->numSpots < MAX_AMBIENT_EFFECT_SPOTS; k++)
		{
			for (tries = 0; tries < 8; tries++)
			{
				vec3_t from = { 0 }, spot = { 0 };
				const float yaw = Q_flrand(0.0f, 2.0f * (float)M_PI), dist = Q_flrand(64.0f, 384.0f);

				VectorCopy(spawns[Q_irand(0, numSpawns - 1)], from);
				if (!G_RancorPitFloor(from))
				{
					continue;
				}
				VectorCopy(from, spot);
				spot[0] += cosf(yaw) * dist;
				spot[1] += sinf(yaw) * dist;
				spot[2] += 48.0f;
				if (!G_RancorPitFloor(spot) || !G_RancorPitClearLine(from, spot))
				{
					continue;
				}
				spot[2] += 4.0f;
				VectorCopy(spot, fx->spots[fx->numSpots]);
				fx->next[fx->numSpots] = level.time + Q_irand(500, fx->maxMs);
				fx->numSpots++;
				break;
			}
		}
	}
}

// sounds and effects (every frame, cheap)
static void G_AmbientExtrasThink(void)
{
	int i = 0, k = 0;

	if (level.time < ambientExtrasNext)
	{
		return;
	}
	ambientExtrasNext = level.time + 200;
	G_AmbientFlybyThink();
	if (!ambientEffectsPlaced)
	{
		G_AmbientPlaceEffects();
	}
	for (i = 0; i < numAmbientSounds; i++)
	{
		ambientSound_t* snd = &ambientSounds[i];

		if (!snd->next)
		{
			snd->next = level.time + Q_irand(snd->minMs / 2, snd->maxMs / 2 + 1);
			continue;
		}
		if (level.time < snd->next)
		{
			continue;
		}
		snd->next = level.time + Q_irand(snd->minMs, snd->maxMs);
		{
			const gentity_t* near_ent = G_AmbientRandomPlayer();
			vec3_t spot = { 0 };
			const float yaw = Q_flrand(0.0f, 2.0f * (float)M_PI), dist = Q_flrand(300.0f, 700.0f);

			if (!near_ent)
			{
				continue;
			}
			VectorCopy(AMB_ORG(near_ent), spot);
			spot[0] += cosf(yaw) * dist;
			spot[1] += sinf(yaw) * dist;
			spot[2] += 64.0f;
			AMB_SOUND_AT(spot, snd->index);
		}
	}
	for (i = 0; i < numAmbientEffects; i++)
	{
		ambientEffect_t* fx = &ambientEffects[i];

		for (k = 0; k < fx->numSpots; k++)
		{
			if (level.time >= fx->next[k])
			{
				fx->next[k] = level.time + Q_irand(fx->minMs, fx->maxMs);
				AMB_EFFECT_AT(fx->index, fx->spots[k]);
			}
		}
	}
}

// "neutral": peaceful until hurt (or called), then it fights whoever it has for a while
static void G_AmbientNeutral(gentity_t* ent, const int n)
{
	if (ent->health < ambientLastHealth[n])
	{
		ambientAngryUntil[n] = level.time + AMBIENT_ANGRY_TIME; // hurt
	}
	ambientLastHealth[n] = ent->health;
	if (level.time < ambientAngryUntil[n] && (!ent->enemy || !ent->enemy->inuse || ent->enemy->health <= 0))
	{
		// go for whoever hurt it last (its side was neutral, so the NPC AI may have dropped him as an enemy)
		const int att = AMB_LAST_ATTACKER(ent);
		gentity_t* who = att >= 0 && att < ENTITYNUM_WORLD ? &g_entities[att] : NULL;

		if (who && who != ent && who->inuse && who->client && who->health > 0)
		{
			ent->client->enemyTeam = who->client->playerTeam;
			G_SetEnemy(ent, who);
		}
	}
	if (level.time < ambientAngryUntil[n] && ent->enemy && ent->enemy->inuse && ent->enemy->client && ent->enemy->health > 0)
	{
		// fighting back: the enemy's side is its enemy now, and the default AI does the fighting
		ent->client->enemyTeam = ent->enemy->client->playerTeam;
		ent->NPC->defaultBehavior = BS_DEFAULT;
		if (ent->NPC->behaviorState == BS_WANDER || ent->NPC->behaviorState == BS_CINEMATIC)
		{
			ent->NPC->behaviorState = BS_DEFAULT;
		}
		ent->NPC->scriptFlags &= ~SCF_WALKING;
		return;
	}
	ambientAngryUntil[n] = 0;
	ent->client->playerTeam = AMB_NEUTRAL;
	ent->client->enemyTeam = AMB_NEUTRAL;
	ent->enemy = NULL;
	ent->NPC->defaultBehavior = BS_WANDER;
	if (ent->NPC->behaviorState == BS_DEFAULT)
	{
		ent->NPC->behaviorState = BS_WANDER;
	}
}

// "alarm": has an enemy, so the neutral ones near it join in
static void G_AmbientAlarm(const gentity_t* ent, const int n)
{
	int i = 0;

	if (!ent->enemy || !ent->enemy->inuse || !ent->enemy->client || ent->enemy->health <= 0 || level.time < ambientAlarmNext[n])
	{
		return;
	}
	ambientAlarmNext[n] = level.time + 3000;
	for (i = AMB_FIRST_NPC; i < AMB_NUM_ENTS && i < MAX_GENTITIES; i++)
	{
		gentity_t* other = &g_entities[i];
		const ambientSlot_t* slot = NULL;

		if (other == ent || !other->inuse || !other->client || !other->NPC || other->health <= 0)
		{
			continue;
		}
		slot = G_AmbientSlotOf(other);
		if (!slot || !slot->neutral || other->enemy || DistanceSquared(AMB_ORG(other), AMB_ORG(ent)) > AMBIENT_ALARM_RANGE * AMBIENT_ALARM_RANGE)
		{
			continue;
		}
		other->client->enemyTeam = ent->enemy->client->playerTeam;
		G_SetEnemy(other, ent->enemy);
		ambientAngryUntil[i] = level.time + AMBIENT_ANGRY_TIME;
	}
}

// "spectate": stand and watch the nearest fight, the odd gesture
static void G_AmbientSpectate(gentity_t* ent)
{
	const gentity_t* watch = NULL;
	float best = 2000.0f * 2000.0f;
	int i = 0;

	ent->NPC->defaultBehavior = BS_DEFAULT;
	if (ent->NPC->behaviorState == BS_WANDER)
	{
		ent->NPC->behaviorState = BS_DEFAULT;
	}
	if (ent->NPC->tempBehavior == BS_FLEE)
	{
		return; // running off
	}
	for (i = 0; i < AMB_NUM_ENTS && i < MAX_GENTITIES; i++)
	{
		const gentity_t* other = &g_entities[i];
		float d = 0.0f;

		if (other == ent || !other->inuse || !other->client || other->health <= 0 || (!AMB_IS_PLAYER(other) && !other->NPC))
		{
			continue;
		}
		if (other->NPC && G_IsAmbientNPC(other))
		{
			continue;
		}
		d = DistanceSquared(AMB_ORG(other), AMB_ORG(ent));
		if (d < best && G_RancorPitClearLine(AMB_ORG(ent), AMB_ORG(other)))
		{
			best = d;
			watch = other;
		}
	}
	if (watch)
	{
		vec3_t dir = { 0 };
		VectorSubtract(AMB_ORG(watch), AMB_ORG(ent), dir);
		ent->NPC->desiredYaw = vectoyaw(dir);
		if (!Q_irand(0, 7))
		{
			const int anim = Q_irand(0, 1) ? BOTH_TALKGESTURE1 : BOTH_GESTURE1;
			if (AMB_HAS_ANIM(ent, anim))
			{
				NPC_SetAnim(ent, SETANIM_TORSO, anim, SETANIM_FLAG_NORMAL);
			}
		}
	}
}

// "scavenge": go to the nearest dropped weapon / item and pick it up
static void G_AmbientScavenge(gentity_t* ent, const int n)
{
	gentity_t* best = NULL;
	float bestDist = AMBIENT_SCAVENGE_RANGE * AMBIENT_SCAVENGE_RANGE;
	int i = 0;

	if (ambientCarryNum[n] >= AMBIENT_MAX_CARRY || level.time < ambientFleeUntil[n])
	{
		// full, or just ran from danger
		return;
	}
	for (i = MAX_CLIENTS; i < AMB_NUM_ENTS && i < MAX_GENTITIES; i++)
	{
		gentity_t* it = &g_entities[i];
		float d = 0.0f;

		if (!it->inuse || it->s.eType != ET_ITEM || !it->item || !(it->flags & FL_DROPPED_ITEM))
		{
			continue;
		}
		if (it->item->giType != IT_WEAPON && it->item->giType != IT_AMMO && it->item->giType != IT_HEALTH
			&& it->item->giType != IT_ARMOR && it->item->giType != IT_HOLDABLE)
		{
			continue; // not flags, holocrons ...
		}
		if (fabs(AMB_ORG(it)[2] - AMB_ORG(ent)[2]) > 128.0f)
		{
			continue;
		}
		d = DistanceSquared(AMB_ORG(it), AMB_ORG(ent));
		if (d < bestDist && G_RancorPitClearLine(AMB_ORG(ent), AMB_ORG(it)))
		{
			bestDist = d;
			best = it;
		}
	}
	if (!best)
	{
		return;
	}
	if (bestDist < 48.0f * 48.0f)
	{
		ambientCarry[n][ambientCarryNum[n]++] = best->item;
		G_FreeEntity(best);
		return;
	}
	// walk (scurry) over to it
	NPC_SetMoveGoal(ent, AMB_ORG(best), 16, qfalse, -1, NULL);
	ent->NPC->tempBehavior = BS_FLEE;
	TIMER_Set(ent, "flee", 2500);
	TIMER_Set(ent, "panic", 3000);
}

// a scavenger that died drops what it picked up
static void G_AmbientDropCarried(void)
{
	int n = 0, k = 0;

	for (n = 0; n < MAX_GENTITIES; n++)
	{
		gentity_t* ent = &g_entities[n];

		if (!ambientCarryNum[n])
		{
			continue;
		}
		if (n >= AMB_NUM_ENTS || !ent->inuse || ambientTag[n] != ent->NPC_type)
		{
			ambientCarryNum[n] = 0; // gone without dying (taken away)
			continue;
		}
		if (ent->health > 0)
		{
			continue;
		}
		for (k = 0; k < ambientCarryNum[n] && k < AMBIENT_MAX_CARRY; k++)
		{
			vec3_t org = { 0 }, vel = { 0 };

			VectorCopy(AMB_ORG(ent), org);
			org[2] += 16.0f;
			vel[0] = Q_flrand(-80.0f, 80.0f);
			vel[1] = Q_flrand(-80.0f, 80.0f);
			vel[2] = Q_flrand(120.0f, 200.0f);
			if (ambientCarry[n][k])
			{
				AMB_LAUNCH(ambientCarry[n][k], org, vel);
			}
			ambientCarry[n][k] = NULL;
		}
		ambientCarryNum[n] = 0;
	}
}

// rancors and wampas go after the smaller animals near them, howlers and mine monsters after mice
static void G_AmbientHunt(gentity_t* ent)
{
	const int cls = ent->client->NPC_class;
	gentity_t* prey = NULL;
	float best = AMBIENT_HUNT_RANGE * AMBIENT_HUNT_RANGE;
	int i = 0;

	if (cls != CLASS_RANCOR && cls != CLASS_WAMPA && cls != CLASS_HOWLER && cls != CLASS_MINEMONSTER)
	{
		return;
	}
	if (ent->enemy && ent->enemy->inuse && ent->enemy->health > 0)
	{
		return; // busy
	}
	for (i = AMB_FIRST_NPC; i < AMB_NUM_ENTS && i < MAX_GENTITIES; i++)
	{
		gentity_t* other = &g_entities[i];
		int ocls = 0;
		float d = 0.0f;

		if (other == ent || !other->inuse || !other->client || !other->NPC || other->health <= 0 || !G_IsAmbientNPC(other))
		{
			continue;
		}
		ocls = other->client->NPC_class;
		if (cls == CLASS_RANCOR || cls == CLASS_WAMPA)
		{
			if (ocls != CLASS_HOWLER && ocls != CLASS_MINEMONSTER && ocls != CLASS_MOUSE)
			{
				continue;
			}
		}
		else if (ocls != CLASS_MOUSE)
		{
			continue;
		}
		d = DistanceSquared(AMB_ORG(other), AMB_ORG(ent));
		if (d < best && G_RancorPitClearLine(AMB_ORG(ent), AMB_ORG(other)))
		{
			best = d;
			prey = other;
		}
	}
	if (prey)
	{
		G_SetEnemy(ent, prey);
	}
}

// the map's spawn points, once a map (players must never spawn into one of ours)
static qboolean G_AmbientNearSpawn(const vec3_t spot)
{
	int i = 0;

	if (numAmbientSpawnPts < 0)
	{
		numAmbientSpawnPts = G_AmbientSpawnPoints(ambientSpawnPts, 64);
	}
	for (i = 0; i < numAmbientSpawnPts; i++)
	{
		const float dx = ambientSpawnPts[i][0] - spot[0];
		const float dy = ambientSpawnPts[i][1] - spot[1];
		if (dx * dx + dy * dy < 112.0f * 112.0f && fabs(ambientSpawnPts[i][2] - spot[2]) < 128.0f)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// Ships over the map (2026-11-26): every so often a ship from a "flyby" line crosses the sky in a straight line,
// from wall to wall at a good height under the sky, engine loop on it and its flyby sound as it goes over. Just
// a model moving on its own (TR_LINEAR, sent to everyone): nothing hits it, nothing thinks for it. A map with no
// open sky over its middle / spawn points gets none.
static qboolean G_AmbientFindSky(void)
{
	vec3_t spots[64];
	const int numSpots = G_AmbientSpawnPoints(spots, 64);
	int i = 0;

	ambientSkyChecked = -1;
	for (i = 0; i < numSpots && i < 16; i++)
	{
		trace_t tr;
		vec3_t start = { 0 }, end = { 0 };

		VectorCopy(spots[(i * 7) % numSpots], start);
		start[2] += 64.0f;
		VectorCopy(start, end);
		end[2] += 8192.0f;
		AMB_TRACE(&tr, start, NULL, NULL, end, ENTITYNUM_NONE, MASK_SOLID);
		if (tr.fraction < 1.0f && tr.surfaceFlags & SURF_SKY && tr.endpos[2] - start[2] > 384.0f)
		{
			VectorCopy(start, ambientSkyCenter);
			// high enough to be in the sky, under the sky brush
			ambientSkyHeight = tr.endpos[2] - 160.0f;
			if (ambientSkyHeight > start[2] + 2400.0f)
			{
				ambientSkyHeight = start[2] + 2400.0f;
			}
			ambientSkyChecked = 1;
			return qtrue;
		}
	}
	return qfalse;
}

static void G_AmbientLaunchFlyby(const ambientFlyby_t* fb)
{
	vec3_t mid = { 0 }, dir = { 0 }, start = { 0 }, end = { 0 }, angles = { 0 };
	trace_t tr;
	float back = 0.0f, ahead = 0.0f;
	const float yaw = Q_flrand(0.0f, 2.0f * (float)M_PI);
	int slot = -1, i = 0;
	gentity_t* ship = NULL;

	for (i = 0; i < MAX_ACTIVE_FLYBYS; i++)
	{
		if (!ambientFlyers[i].ent)
		{
			slot = i;
			break;
		}
	}
	if (slot < 0)
	{
		return;
	}
	VectorCopy(ambientSkyCenter, mid);
	mid[0] += Q_flrand(-512.0f, 512.0f);
	mid[1] += Q_flrand(-512.0f, 512.0f);
	mid[2] = ambientSkyHeight - Q_flrand(0.0f, 256.0f);
	dir[0] = cosf(yaw);
	dir[1] = sinf(yaw);
	// from wall to wall (or 6000 each way in open sky)
	VectorMA(mid, -6000.0f, dir, end);
	AMB_TRACE(&tr, mid, NULL, NULL, end, ENTITYNUM_NONE, MASK_SOLID);
	if (tr.startsolid || tr.allsolid)
	{
		return;
	}
	back = tr.fraction * 6000.0f;
	VectorMA(mid, 6000.0f, dir, end);
	AMB_TRACE(&tr, mid, NULL, NULL, end, ENTITYNUM_NONE, MASK_SOLID);
	ahead = tr.fraction * 6000.0f;
	if (back + ahead < 1500.0f)
	{
		return; // too small a sky
	}
	VectorMA(mid, -(back - 64.0f), dir, start);
	VectorMA(mid, ahead - 64.0f, dir, end);

	ship = G_Spawn();
	if (!ship)
	{
		return;
	}
	ship->classname = ambientFlybyClass;
	ship->s.eType = ET_GENERAL;
	ship->s.modelindex = fb->model;
	ship->s.loopSound = fb->loopSound;
	vectoangles(dir, angles);
	VectorCopy(angles, ship->s.angles);
	VectorCopy(angles, ship->s.apos.trBase);
	ship->s.apos.trType = TR_STATIONARY;
	ship->s.pos.trType = TR_LINEAR;
	ship->s.pos.trTime = level.time;
	VectorCopy(start, ship->s.pos.trBase);
	VectorScale(dir, fb->speed, ship->s.pos.trDelta);
	VectorCopy(start, AMB_ORG(ship));
	VectorCopy(start, ship->s.origin);
	AMB_SVFLAGS(ship) |= SVF_BROADCAST; // seen and heard from everywhere, whatever its origin says
	AMB_LINK(ship);
	ambientFlyers[slot].ent = ship->s.number + 1;
	ambientFlyers[slot].passTime = level.time + (int)(back / fb->speed * 1000.0f);
	ambientFlyers[slot].endTime = level.time + (int)((back + ahead) / fb->speed * 1000.0f);
	ambientFlyers[slot].passTime = -ambientFlyers[slot].passTime; // negative = pass sound still to play
}

static void G_AmbientFreeFlyers(void)
{
	int i = 0;

	for (i = 0; i < MAX_ACTIVE_FLYBYS; i++)
	{
		if (ambientFlyers[i].ent)
		{
			gentity_t* ship = &g_entities[ambientFlyers[i].ent - 1];
			if (ship->inuse && ship->classname && !Q_stricmp(ship->classname, "sje_ambient_flyby"))
			{
				G_FreeEntity(ship);
			}
		}
	}
	memset(ambientFlyers, 0, sizeof ambientFlyers);
}

// ships left from before (a loaded game, map_restart) that nothing looks after any more
static void G_AmbientFreeStrayFlyers(void)
{
	int i = 0;

	for (i = 0; i < AMB_NUM_ENTS && i < MAX_GENTITIES; i++)
	{
		gentity_t* ship = &g_entities[i];
		if (ship->inuse && ship->classname && !Q_stricmp(ship->classname, "sje_ambient_flyby"))
		{
			G_FreeEntity(ship);
		}
	}
	memset(ambientFlyers, 0, sizeof ambientFlyers);
}

static void G_AmbientFlybyThink(void)
{
	int i = 0;

	if (!numAmbientFlybys)
	{
		return;
	}
	if (!ambientSkyChecked && !G_AmbientFindSky())
	{
		return;
	}
	if (ambientSkyChecked < 0)
	{
		return; // no sky here
	}
	// the ones in the air
	for (i = 0; i < MAX_ACTIVE_FLYBYS; i++)
	{
		ambientFlyer_t* fl = &ambientFlyers[i];
		gentity_t* ship = NULL;

		if (!fl->ent)
		{
			continue;
		}
		ship = &g_entities[fl->ent - 1];
		if (!ship->inuse || !ship->classname || Q_stricmp(ship->classname, "sje_ambient_flyby"))
		{
			fl->ent = 0;
			continue;
		}
		if (fl->passTime < 0 && level.time >= -fl->passTime)
		{
			int k = 0;
			fl->passTime = -fl->passTime;
			for (k = 0; k < numAmbientFlybys; k++)
			{
				if (ambientFlybys[k].model == ship->s.modelindex)
				{
					AMB_SOUND_ON(ship, ambientFlybys[k].passSound);
					break;
				}
			}
		}
		if (level.time >= fl->endTime)
		{
			G_FreeEntity(ship);
			fl->ent = 0;
		}
		else
		{
			AMB_EVAL_TRAJ(&ship->s.pos, level.time, AMB_ORG(ship));
			AMB_LINK(ship);
		}
	}
	// time for the next one of each kind
	for (i = 0; i < numAmbientFlybys; i++)
	{
		ambientFlyby_t* fb = &ambientFlybys[i];

		if (!fb->next)
		{
			fb->next = level.time + Q_irand(fb->minMs / 4, fb->minMs);
			continue;
		}
		if (level.time >= fb->next)
		{
			fb->next = level.time + Q_irand(fb->minMs, fb->maxMs);
			G_AmbientLaunchFlyby(fb);
		}
	}
}

// droids say something now and then as they go (the sounds their patrol AI plays)
static void G_AmbientDroidTalk(gentity_t* ent, const int n)
{
	const char* snd = NULL;

	if (level.time < ambientTalkNext[n])
	{
		return;
	}
	ambientTalkNext[n] = level.time + Q_irand(3000, 9000);
	switch (ent->client->NPC_class)
	{
	case CLASS_MOUSE:
		snd = va("sound/chars/mouse/misc/mousego%d.wav", Q_irand(1, 3));
		break;
	case CLASS_R2D2:
		snd = va("sound/chars/r2d2/misc/r2d2talk0%d.wav", Q_irand(1, 3));
		break;
	case CLASS_R5D2:
		snd = va("sound/chars/r5d2/misc/r5talk%d.wav", Q_irand(1, 4));
		break;
	case CLASS_GONK:
		snd = va("sound/chars/gonk/misc/gonktalk%d.wav", Q_irand(1, 2));
		break;
	default:
		return; // protocol droids talk in the NPC chatter
	}
	AMB_SOUND_ON(ent, G_SoundIndex(snd));
}

// gonks are power droids: half the time they go to a charger on the wall (or a floor unit) near them
static qboolean G_AmbientGonkCharger(const gentity_t* ent, vec3_t spot)
{
	static const char* chargers[] = { "misc_model_shield_power_converter", "misc_model_ammo_power_converter",
		"misc_model_health_power_converter", "misc_shield_floor_unit", "misc_ammo_floor_unit" };
	float best = 1500.0f * 1500.0f;
	qboolean found = qfalse;
	int k = 0;

	for (k = 0; k < (int)(sizeof chargers / sizeof chargers[0]); k++)
	{
		gentity_t* ch = NULL;
		while ((ch = G_Find(ch, FOFS(classname), chargers[k])) != NULL)
		{
			const float d = DistanceSquared(AMB_ORG(ch), AMB_ORG(ent));
			if (d > 96.0f * 96.0f && d < best && fabs(AMB_ORG(ch)[2] - AMB_ORG(ent)[2]) < 128.0f
				&& G_RancorPitClearLine(AMB_ORG(ent), AMB_ORG(ch)))
			{
				best = d;
				VectorCopy(AMB_ORG(ch), spot);
				found = qtrue;
			}
		}
	}
	return found;
}

// Ours walk about (2026-11-26): droids and creatures only move to a goal, and on a map with no NPC nav (an MP map
// in SP) people stand still in BS_WANDER. So every few seconds each one of ours that is not busy (fighting, running,
// spectating) gets an open spot nearby to go to: droids in their own AI (BS_DEFAULT), creatures in their patrol
// (looking for enemies as they go), people (once they have stood still 5 s) walking in BS_CINEMATIC.
static void G_AmbientStroll(gentity_t* ent, const ambientSlot_t* slot, const int n)
{
	const qboolean droid = G_AmbientIsDroid(ent);
	const qboolean beast = G_AmbientIsBeast(ent);
	vec3_t dir = { 0 }, from = { 0 }, spot = { 0 };

	if (slot->spectate || (ent->enemy && ent->enemy->inuse && ent->enemy->health > 0) || ent->NPC->tempBehavior == BS_FLEE
		|| (slot->neutral && level.time < ambientAngryUntil[n]))
	{
		ambientStillSince[n] = 0;
		return;
	}
	if (DistanceSquared(AMB_ORG(ent), ambientLastPos[n]) > 16.0f * 16.0f)
	{
		VectorCopy(AMB_ORG(ent), ambientLastPos[n]);
		ambientStillSince[n] = level.time;
	}
	else if (!ambientStillSince[n])
	{
		ambientStillSince[n] = level.time;
	}
	if (droid)
	{
		G_AmbientDroidTalk(ent, n);
		// the droid AI (Droid_Run) goes to its goal in BS_DEFAULT; BS_WANDER would leave it standing
		ent->NPC->defaultBehavior = BS_DEFAULT;
		if (ent->NPC->behaviorState == BS_WANDER)
		{
			ent->NPC->behaviorState = BS_DEFAULT;
		}
	}
	else if (beast)
	{
		ent->NPC->scriptFlags |= SCF_LOOK_FOR_ENEMIES; // its patrol: walks to the goal, looking for prey
	}
	else if (!slot->calm && !slot->neutral)
	{
		return; // a fighter with no flags: left to its own AI
	}
	else
	{
		if (!ambientStroll[n])
		{
			if (level.time - ambientStillSince[n] < 5000)
			{
				return; // its own wandering works here
			}
			ambientStroll[n] = qtrue;
		}
		ent->NPC->defaultBehavior = BS_CINEMATIC; // stands, and walks to its goal when it has one
		ent->NPC->behaviorState = BS_CINEMATIC;
		ent->NPC->scriptFlags |= SCF_WALKING;
	}
	// a new spot every few seconds, sooner when it got there (stood still 2 s)
	if (level.time < ambientStrollNext[n] && level.time - ambientStillSince[n] < 2000)
	{
		return;
	}
	ambientStrollNext[n] = level.time + (droid ? Q_irand(2500, 6000) : Q_irand(4000, 9000));
	if (!Q_irand(0, droid ? 6 : 4))
	{
		return; // stand a while
	}
	if (ent->client->NPC_class == CLASS_GONK && Q_irand(0, 1) && G_AmbientGonkCharger(ent, spot))
	{
		NPC_SetMoveGoal(ent, spot, 56, qfalse, -1, NULL); // off to a charger
		ambientStillSince[n] = level.time;
		ambientStrollNext[n] = level.time + Q_irand(8000, 14000); // and stays a while
		return;
	}
	dir[0] = Q_flrand(-1.0f, 1.0f);
	dir[1] = Q_flrand(-1.0f, 1.0f);
	VectorNormalize(dir);
	VectorMA(AMB_ORG(ent), -64.0f, dir, from); // "away from" a point behind it
	if (G_AmbientFleeSpot(ent, from, spot))
	{
		NPC_SetMoveGoal(ent, spot, 24, qfalse, -1, NULL);
		ambientStillSince[n] = level.time;
	}
}

// once a second: what each one of ours does
static void G_AmbientBehaveAll(void)
{
	int i = 0;

	for (i = AMB_FIRST_NPC; i < AMB_NUM_ENTS && i < MAX_GENTITIES; i++)
	{
		gentity_t* ent = &g_entities[i];
		const ambientSlot_t* slot = NULL;

		if (!ent->inuse || !ent->client || !ent->NPC || ent->health <= 0)
		{
			continue;
		}
		slot = G_AmbientSlotOf(ent);
		if (!slot)
		{
			continue;
		}
		if (slot->neutral)
		{
			G_AmbientNeutral(ent, i);
		}
		else if (slot->calm || slot->spectate)
		{
			G_CivilianCalm(ent);
			if (slot->spectate)
			{
				G_AmbientSpectate(ent);
			}
		}
		if (slot->scavenge)
		{
			G_AmbientScavenge(ent, i);
		}
		if (slot->alarm)
		{
			G_AmbientAlarm(ent, i);
		}
		G_AmbientHunt(ent);
		G_AmbientStroll(ent, slot, i);
	}
	G_AmbientDropCarried();
}

// a new one of ours: tag it and set it up at once, before its first think
static void G_AmbientSpawned(gentity_t* npc)
{
	const ambientSlot_t* slot = &ambientSlots[rancorPitCreature];

	G_AmbientTag(npc, rancorPitCreature);
	if (slot->neutral)
	{
		G_AmbientNeutral(npc, npc->s.number);
	}
	else if (slot->calm || slot->spectate)
	{
		G_CivilianCalm(npc);
		if (slot->spectate)
		{
			npc->NPC->defaultBehavior = BS_DEFAULT;
			npc->NPC->behaviorState = BS_DEFAULT;
		}
	}
}

// g_ambientLife 0: take away everything this file spawned (once), and do nothing more
static qboolean G_AmbientLifeCheck(void)
{
	int i = 0;

	if (AMB_LIFE_ON)
	{
		ambientLifeWas = qtrue;
		return qtrue;
	}
	if (ambientLifeWas)
	{
		ambientLifeWas = qfalse;
		for (i = AMB_FIRST_NPC; i < AMB_NUM_ENTS && i < MAX_GENTITIES; i++)
		{
			gentity_t* ent = &g_entities[i];
			if (ent->inuse && ent->NPC && ent->targetname && !Q_stricmp(ent->targetname, AMBIENT_NAME))
			{
				G_FreeEntity(ent);
			}
		}
		G_AmbientFreeFlyers();
		G_AmbientResetLife();
		memset(pitRespawnTime, 0, sizeof pitRespawnTime);
		memset(pitSpawnedAll, 0, sizeof pitSpawnedAll);
	}
	return qfalse;
}

#ifdef SP_GAME
// SP: no bot waypoints
#define AMB_MORE_ANCHORS(cand, num, max) do { } while (0)
#else
extern wpobject_t* gWPArray[];
extern int gWPNum;
// MP: up to 32 random bot waypoints as more places to put map life
#define AMB_MORE_ANCHORS(cand, num, max) do { int amb_k; \
	for (amb_k = 0; amb_k < 32 && gWPNum > 0 && (num) < (max); amb_k++) { \
		const wpobject_t* amb_wp = gWPArray[Q_irand(0, gWPNum - 1)]; \
		if (amb_wp && amb_wp->inuse) { VectorCopy(amb_wp->origin, (cand)[(num)]); (num)++; } } } while (0)
#endif

// Where the next small one goes (2026-11-26): spread over the map and random looking, never all in one place.
// CTF: first the red flag, the blue flag and the middle between them (one each, in random order); after that,
// of the spawn points, the flags, the middle and (MP) some random bot waypoints, the spot farthest from all of
// ours already there - most of the time the farthest, now and then the second or third, so it is not laid out.
#define AMBIENT_MAX_ANCHORS		128
#define AMBIENT_ZONE_TAKEN		600.0f	// one of ours this close = that flag / middle has its one

static float G_AmbientNearestOurs(const vec3_t spot, vec3_t* ours, const int numOurs)
{
	float best = 999999.0f * 999999.0f;
	int i = 0;

	for (i = 0; i < numOurs; i++)
	{
		const float d = DistanceSquared(spot, ours[i]);
		if (d < best)
		{
			best = d;
		}
	}
	return best;
}

static void G_AmbientPickAnchor(vec3_t* spots, const int numSpots, vec3_t out)
{
	static vec3_t cand[AMBIENT_MAX_ANCHORS];
	static vec3_t ours[MAX_GENTITIES / 4];
	vec3_t flags[3] = { { 0 } };
	int numCand = 0, numOurs = 0, numFlags = 0, i = 0, best[3] = { -1, -1, -1 };
	float bestScore[3] = { -1.0f, -1.0f, -1.0f };
	gentity_t* red = G_Find(NULL, FOFS(classname), "team_CTF_redflag");
	gentity_t* blue = G_Find(NULL, FOFS(classname), "team_CTF_blueflag");

	// where ours are now (any kind)
	for (i = AMB_FIRST_NPC; i < AMB_NUM_ENTS && i < MAX_GENTITIES && numOurs < MAX_GENTITIES / 4; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (ent->inuse && ent->NPC && ent->health > 0 && ent->targetname && !Q_stricmp(ent->targetname, AMBIENT_NAME))
		{
			VectorCopy(AMB_ORG(ent), ours[numOurs]);
			numOurs++;
		}
	}

	// CTF: one at each flag and one in the middle first
	if (red && blue)
	{
		VectorCopy(red->s.origin, flags[0]);
		VectorCopy(blue->s.origin, flags[1]);
		VectorAdd(flags[0], flags[1], flags[2]);
		VectorScale(flags[2], 0.5f, flags[2]);
		numFlags = 3;
		{
			const int first = Q_irand(0, 2);
			for (i = 0; i < 3; i++)
			{
				const int k = (first + i) % 3;
				if (G_AmbientNearestOurs(flags[k], ours, numOurs) > AMBIENT_ZONE_TAKEN * AMBIENT_ZONE_TAKEN)
				{
					VectorCopy(flags[k], out);
					return;
				}
			}
		}
	}

	// the candidates
	for (i = 0; i < numFlags && numCand < AMBIENT_MAX_ANCHORS; i++)
	{
		VectorCopy(flags[i], cand[numCand]);
		numCand++;
	}
	for (i = 0; i < numSpots && numCand < AMBIENT_MAX_ANCHORS; i++)
	{
		VectorCopy(spots[i], cand[numCand]);
		numCand++;
	}
	AMB_MORE_ANCHORS(cand, numCand, AMBIENT_MAX_ANCHORS);
	if (!numCand)
	{
		VectorCopy(spots[Q_irand(0, numSpots - 1)], out);
		return;
	}
	if (!numOurs)
	{
		VectorCopy(cand[Q_irand(0, numCand - 1)], out); // the first one: anywhere
		return;
	}

	// the three farthest from ours (a little random in the scores too)
	for (i = 0; i < numCand; i++)
	{
		const float score = G_AmbientNearestOurs(cand[i], ours, numOurs) * Q_flrand(0.8f, 1.2f);
		if (score > bestScore[0])
		{
			bestScore[2] = bestScore[1]; best[2] = best[1];
			bestScore[1] = bestScore[0]; best[1] = best[0];
			bestScore[0] = score; best[0] = i;
		}
		else if (score > bestScore[1])
		{
			bestScore[2] = bestScore[1]; best[2] = best[1];
			bestScore[1] = score; best[1] = i;
		}
		else if (score > bestScore[2])
		{
			bestScore[2] = score; best[2] = i;
		}
	}
	{
		const int roll = Q_irand(0, 99);
		int pick = roll < 60 ? 0 : roll < 85 ? 1 : 2;
		while (pick > 0 && best[pick] < 0)
		{
			pick--;
		}
#ifdef SP_GAME
		VectorCopy(cand[best[pick] >= 0 ? best[pick] : 0], out); // scores are >= 0, so best[0] is always set (C6385)
	}
}

static qboolean G_RancorPitSpawn()
{
#else
		VectorCopy(cand[best[pick]], out);
	}
}

static qboolean G_RancorPitSpawn(void)
{
#endif
	vec3_t spots[64] = { 0 }, center = { 0 }, spot = { 0 }, face = { 0 };
	int numSpots = 0, i = 0, ring = 0, step = 0;
	gentity_t* found = NULL;
#ifndef SP_GAME
	gentity_t* spawner = NULL;
#endif
	qboolean ok = qfalse;

	// the middle of the deathmatch spawn points is the middle of the pit
	while ((found = G_Find(found, FOFS(classname), "info_player_deathmatch")) != NULL && numSpots < 64)
	{
		VectorCopy(found->s.origin, spots[numSpots]);
		numSpots++;
	}
	if (!numSpots)
	{
		while ((found = G_Find(found, FOFS(classname), "info_player_start")) != NULL && numSpots < 64)
		{
			VectorCopy(found->s.origin, spots[numSpots]);
			numSpots++;
		}
	}
	if (!numSpots)
	{
		// a team map with no deathmatch spawns (ctf): the middle of all the team spawns is mid field
		static const char* teamSpawns[] = { "team_CTF_redplayer", "team_CTF_blueplayer", "team_CTF_redspawn", "team_CTF_bluespawn" };
		int t = 0;
		for (t = 0; t < 4; t++)
		{
			found = NULL;
			while ((found = G_Find(found, FOFS(classname), teamSpawns[t])) != NULL && numSpots < 64)
			{
				VectorCopy(found->s.origin, spots[numSpots]);
				numSpots++;
			}
		}
	}
	if (!numSpots)
	{
		return qfalse;
	}

	VectorClear(center);
	if (!ambientSlots[rancorPitCreature].middle)
	{
		// the smaller ones: spread over the map (flags / middle / spawn points / waypoints), random looking
		G_AmbientPickAnchor(spots, numSpots, center);
	}
	else
	{
		for (i = 0; i < numSpots; i++)
		{
			VectorAdd(center, spots[i], center);
		}
		VectorScale(center, 1.0f / numSpots, center);
	}
	if (!G_RancorPitFloor(center))
	{
		// no floor under the middle: start from the spawn point nearest to it
		int best = 0;
		float bestDist = -1.0f;
		for (i = 0; i < numSpots; i++)
		{
			const float d = DistanceSquared(spots[i], center);
			if (bestDist < 0.0f || d < bestDist)
			{
				bestDist = d;
				best = i;
			}
		}
		VectorCopy(spots[best], center);
		if (!G_RancorPitFloor(center))
		{
			return qfalse;
		}
	}

	// open floor nearest the middle: the middle itself, then rings further out (16 directions each),
	// with room for the whole creature, nobody close by and a clear line back to the middle
	for (ring = ambientSlots[rancorPitCreature].spectate ? 6 : ambientSlots[rancorPitCreature].middle ? 0 : 3; ring <= (ambientSlots[rancorPitCreature].spectate ? 16 : 10) && !ok; ring++)
	{
		const float radius = ring * 40.0f;
		const int dirs = ring ? 16 : 1;
		const int first = Q_irand(0, 15);
		for (step = 0; step < dirs; step++)
		{
			const float ang = (float)((first + step) % 16) * (2.0f * (float)(M_PI) / 16.0f);
			VectorCopy(center, spot);
			spot[0] += cosf(ang) * radius;
			spot[1] += sinf(ang) * radius;
			spot[2] += 48;
#ifdef SP_GAME
			if (!G_RancorPitFloor(spot) || fabsf(spot[2] - center[2]) > 96.0f)
			{
#else
			if (!G_RancorPitFloor(spot) || fabs(spot[2] - center[2]) > 96.0f)
			{
#endif
				continue;
			}
			if (G_RancorPitRoom(spot) && G_RancorPitNobodyNear(spot) && !G_AmbientNearSpawn(spot)
				&& (!ring || G_RancorPitClearLine(center, spot)))
			{
				ok = qtrue;
				break;
			}
		}
	}

	// (2026-11-26: no longer falls back to a spawn point itself - a player spawning there landed inside the
	// animal and was thrown up; it tries again next second round another spawn point)
	if (!ok)
	{
		return qfalse; // try again next second
	}

	spot[2] += 40; // NPC origin above the floor; the spawn code settles it down
	VectorSubtract(center, spot, face);
	if (VectorLengthSquared(face) < 1.0f)
	{
		face[0] = Q_flrand(-1.0f, 1.0f);
		face[1] = Q_flrand(-1.0f, 1.0f);
	}
	face[2] = 0;

#ifdef SP_GAME
	gentity_t* spawner = G_Spawn();
	if (!spawner)
	{
		return qfalse;
	}
	G_SetOrigin(spawner, spot);
	VectorCopy(spot, spawner->s.origin); // SP NPC_Spawn_Do reads s.origin, which G_SetOrigin only sets for clients (rancor spawned at the map origin)
#else
	spawner = G_Spawn();
	if (!spawner)
	{
		return qfalse;
	}
	spawner->think = G_FreeEntity;
	spawner->nextthink = level.time + FRAMETIME;
	G_SetOrigin(spawner, spot);
	VectorCopy(spawner->r.currentOrigin, spawner->s.origin);
#endif
	spawner->s.angles[YAW] = vectoyaw(face);
	spawner->NPC_type = G_NewString(G_RancorPitNPCType());
	spawner->NPC_targetname = G_NewString(AMBIENT_NAME);
	spawner->count = 1; // NPC_Spawn_Do frees the spawner
	spawner->delay = 0;

#ifdef SP_GAME
	gentity_t* npc = NPC_Spawn_Do(spawner, qfalse);
#else
	{
		gentity_t* npc = NPC_Spawn_Do(spawner);
#endif
	if (!npc)
	{
		ambientSlot_t* slot = &ambientSlots[rancorPitCreature];
		if (++slot->fails == 5)
		{
			Com_Printf(S_COLOR_YELLOW "%s: NPC \"%s\" on %s would not spawn, left out\n", AMBIENT_FILE, slot->npcType, level.mapname);
		}
		return qfalse;
	}
	G_AmbientSpawned(npc);
#ifdef SP_GAME
	return qtrue;
}

void G_RancorPitThink()
{
	int total = 0;

	G_AmbientMapCheck();
	if (!G_AmbientLifeCheck())
	{
#else
	}
	return qtrue;
}

void G_RancorPitThink(void)
{
	int t = 0, total = 0;

	G_AmbientMapCheck();
	trap->Cvar_Update(&ambientLifeCvar);
	if (!G_AmbientLifeCheck() || level.intermissiontime)
	{
#endif
		return; // g_ambientLife 0
	}
	G_AmbientFleeThink();
	G_AmbientExtrasThink();
	if (level.time < rancorPitNextCheck)
	{
		return;
	}
	rancorPitNextCheck = level.time + 1000;
	G_AmbientBehaveAll();
#ifdef SP_GAME
	if (!g_rancorPit->integer)
	{
		return;
	}

	for (int t = 0; t < numAmbientSlots; t++)
	{
#else
	if (!g_rancorPit.integer)
	{
		return;
	}
	trap->Cvar_Update(&ambientMaxCvar);

	for (t = 0; t < numAmbientSlots; t++)
	{
#endif
		rancorPitCreature = t;
		total += G_RancorPitAlive();
	}
#ifdef SP_GAME
	for (int t = 0; t < numAmbientSlots; t++)
	{
#else
	for (t = 0; t < numAmbientSlots; t++)
	{
#endif
		ambientSlot_t* slot = &ambientSlots[t];
		const int want = slot->fails >= 5 ? 0 : slot->count;

		rancorPitCreature = t;
		if (!want)
		{
			continue;
		}
		if (!pitPrecached[t])
		{
			NPC_PrecacheByClassName(G_RancorPitNPCType());
			pitPrecached[t] = qtrue;
		}
		if (G_RancorPitAlive() >= want)
		{
			pitSpawnedAll[t] = qtrue;
			pitRespawnTime[t] = 0;
			continue;
		}
#ifdef SP_GAME
		if (total >= g_ambientMax->integer)
		{
#else
		if (total >= ambientMaxCvar.integer)
		{
#endif
			continue; // g_ambientMax about already
		}
		if (!pitRespawnTime[t])
		{
#ifdef SP_GAME
			pitRespawnTime[t] = level.time + (pitSpawnedAll[t] ? (slot->respawn > 0 ? slot->respawn : g_rancorPitRespawn->integer) * 1000 : 2000);
#else
			pitRespawnTime[t] = level.time + (pitSpawnedAll[t] ? (slot->respawn > 0 ? slot->respawn : g_rancorPitRespawn.integer) * 1000 : 2000);
#endif
		}
		if (level.time >= pitRespawnTime[t] && G_RancorPitSpawn())
		{
			pitRespawnTime[t] = 0; // the next missing one gets its own time
			total++;
		}
	}
}

#ifdef SP_GAME
extern cvar_t* g_civilians;
extern bool in_camera;
extern cvar_t* g_civilianTypes;
#endif

//---------------------------------------------------------------------------------------------------------------------
// Wandering civilians (2026-11-16, DH; after Jedi Knight Galaxies' civilian spawner, g_bot.cpp G_CheckCivilianNPCs):
// g_civilians N keeps N civilian NPCs (types from g_civilianTypes) around the players. They appear out of sight
// 500-1400 units away, walk the map's NPC waypoints (BS_WANDER; on a map without them they stand about), never pick a
// fight, and the NPC chatter makes them talk to each other. One that drifts over 3000 units from every player while
// out of sight is taken away again. 0 = off (default): campaign maps keep their own NPCs only.
//---------------------------------------------------------------------------------------------------------------------
#define MAX_CIVILIANS		32
#define CIVILIAN_NEAR		500.0f
#define CIVILIAN_FAR		1400.0f
#define CIVILIAN_DESPAWN	3000.0f

static int civilianEnts[MAX_CIVILIANS]; // entity number + 1
static int civilianNextSpawn;
static unsigned civilianBadTypes; // types that failed to spawn (bit per position in g_civilianTypes)

// can any player see this spot (or is one closer than near)
static qboolean G_CivilianSeen(const vec3_t pos, const float near, float* closest)
{
	int p = 0;
#ifdef SP_GAME
	trace_t tr;

	*closest = 999999.0f;
	for (p = 0; p < 1; p++)
	{
		const gentity_t* pl = &g_entities[p];
		if (!pl->inuse || !pl->client)
		{
#else
	trace_t tr = { 0 };

	*closest = 999999.0f;
	for (p = 0; p < level.maxclients; p++)
	{
		const gentity_t* pl = &g_entities[p];
		if (!pl->inuse || !pl->client || pl->client->pers.connected != CON_CONNECTED || pl->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
#endif
			continue;
		}
		{
			vec3_t eye = { 0 }, top = { 0 };
			const float d = Distance(pl->SHR_currentOrigin, pos);

			if (d < *closest)
			{
				*closest = d;
			}
			if (d < near)
			{
				return qtrue;
			}
			VectorCopy(pl->SHR_currentOrigin, eye);
			eye[2] += pl->client->ps.viewheight;
			VectorCopy(pos, top);
			top[2] += 32.0f;
			SHR_Trace(&tr, eye, NULL, NULL, top, pl->s.number, MASK_OPAQUE);
			if (tr.fraction >= 1.0f)
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// a free spot on the ground out of sight near a random player, qfalse = none found this time
static qboolean G_CivilianSpot(vec3_t out)
{
	int tries = 0, p = 0, count = 0, pick = 0;
	const gentity_t* around = NULL;
	vec3_t mins = { -16, -16, -24 }, maxs = { 16, 16, 40 };

#ifdef SP_GAME
	for (p = 0; p < 1; p++)
	{
		const gentity_t* pl = &g_entities[p];
		if (!pl->inuse || !pl->client)
		{
#else
	for (p = 0; p < level.maxclients; p++)
	{
		const gentity_t* pl = &g_entities[p];
		if (!pl->inuse || !pl->client || pl->client->pers.connected != CON_CONNECTED || pl->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
#endif
			continue;
		}
		count++;
	}
	if (!count)
	{
		return qfalse;
	}
	pick = Q_irand(1, count);
#ifdef SP_GAME
	for (p = 0; p < 1; p++)
	{
		const gentity_t* pl = &g_entities[p];
		if (!pl->inuse || !pl->client)
		{
#else
	for (p = 0; p < level.maxclients; p++)
	{
		const gentity_t* pl = &g_entities[p];
		if (!pl->inuse || !pl->client || pl->client->pers.connected != CON_CONNECTED || pl->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
#endif
			continue;
		}
		if (--pick == 0)
		{
			around = pl;
			break;
		}
	}
	if (!around)
	{
		return qfalse;
	}
	for (tries = 0; tries < 8; tries++)
	{
#ifdef SP_GAME
		trace_t tr;
#else
		trace_t tr = { 0 };
#endif
		vec3_t start = { 0 }, end = { 0 };
		float closest = 0;
		const float yaw = Q_flrand(0.0f, 2.0f * M_PI), dist = Q_flrand(CIVILIAN_NEAR, CIVILIAN_FAR);

		VectorCopy(around->SHR_currentOrigin, start);
		start[0] += cosf(yaw) * dist;
		start[1] += sinf(yaw) * dist;
		start[2] += 64.0f;
		VectorCopy(start, end);
		end[2] -= 512.0f;
		SHR_Trace(&tr, start, mins, maxs, end, ENTITYNUM_NONE, MASK_NPCSOLID);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f || tr.plane.normal[2] < 0.7f)
		{
			continue;
		}
		if (G_CivilianSeen(tr.endpos, CIVILIAN_NEAR, &closest))
		{
			continue;
		}
		VectorCopy(tr.endpos, out);
		return qtrue;
	}
	return qfalse;
}

// a civilian: no side, no gun, wanders (the NPC file may have given it a team and a weapon)
static void G_CivilianCalm(gentity_t* civ)
{
	if (!civ->client || !civ->NPC)
	{
		return;
	}
#ifdef SP_GAME
	civ->client->playerTeam = TEAM_NEUTRAL;
	civ->client->enemyTeam = TEAM_NEUTRAL;
#else
	civ->client->playerTeam = NPCTEAM_NEUTRAL;
	civ->client->enemyTeam = NPCTEAM_NEUTRAL;
#endif
	civ->enemy = NULL;
	if (civ->client->ps.weapon != WP_NONE)
	{
		civ->client->ps.weapon = WP_NONE;
		civ->client->ps.stats[STAT_WEAPONS] = 0;
		civ->s.weapon = WP_NONE;
	}
	civ->NPC->defaultBehavior = BS_WANDER;
	if (civ->NPC->behaviorState == BS_DEFAULT)
	{
		civ->NPC->behaviorState = BS_WANDER;
	}
}

static void G_CivilianSpawn(void)
{
	char list[512] = { 0 };
	char* types[32] = { 0 };
	int num_types = 0, i = 0, pick = 0;
	char* s = NULL;
	gentity_t* spawner = NULL;
	gentity_t* civ = NULL;
	vec3_t pos = { 0 };

#ifdef SP_GAME
	Q_strncpyz(list, ambientCivilianTypes[0] ? ambientCivilianTypes : g_civilianTypes ? g_civilianTypes->string : "", sizeof list);
#else
	Q_strncpyz(list, ambientCivilianTypes[0] ? ambientCivilianTypes : g_civilianTypes.string, sizeof list);
#endif
	for (s = strtok(list, " ,;"); s && num_types < 32; s = strtok(NULL, " ,;"))
	{
		types[num_types++] = s;
	}
	if (!num_types || !G_CivilianSpot(pos))
	{
		return;
	}
	pick = Q_irand(0, num_types - 1);
	for (i = 0; i < num_types && civilianBadTypes & 1u << pick; i++)
	{
		pick = (pick + 1) % num_types;
	}
	if (civilianBadTypes & 1u << pick)
	{
		return; // none of them spawns
	}

	spawner = G_Spawn();
	if (!spawner)
	{
		return;
	}
#ifdef SP_GAME
	spawner->e_ThinkFunc = thinkF_G_FreeEntity;
#else
	spawner->think = G_FreeEntity;
#endif
	spawner->nextthink = level.time + 100;
	G_SetOrigin(spawner, pos);
	VectorCopy(pos, spawner->s.origin);
	spawner->s.angles[YAW] = Q_flrand(0.0f, 360.0f);
	SHR_LinkEntity(spawner);
	spawner->NPC_type = G_NewString(types[pick]);
	Q_strlwr(spawner->NPC_type);
	spawner->NPC_targetname = G_NewString("sje_civilian");
	spawner->count = 1;
	spawner->delay = 0;
#ifdef SP_GAME
	NPC_PrecacheByClassName(spawner->NPC_type);
	civ = NPC_Spawn_Do(spawner, qtrue);
#else
	civ = NPC_Spawn_Do(spawner);
#endif
	if (!civ)
	{
		civilianBadTypes |= 1u << pick;
		return;
	}
	G_CivilianCalm(civ); // at once, before its first think
	for (i = 0; i < MAX_CIVILIANS; i++)
	{
		if (!civilianEnts[i])
		{
			civilianEnts[i] = civ->s.number + 1;
			break;
		}
	}
}

// every server frame: keep g_civilians civilians about, make them peaceful wanderers, take far ones away
void G_CivilianThink(void)
{
	int want = 0, i = 0, have = 0;

	G_AmbientMapCheck(); // the map may say how many (ext_data/sje_ambient.dat)
#ifdef SP_GAME
	want = ambientCivilians >= 0 && AMB_LIFE_ON ? ambientCivilians : g_civilians ? g_civilians->integer : 0;
#else
	want = ambientCivilians >= 0 && AMB_LIFE_ON ? ambientCivilians : g_civilians.integer;
#endif
	want = want < 0 ? 0 : want > MAX_CIVILIANS ? MAX_CIVILIANS : want;

#ifdef SP_GAME
	if (level.time < civilianNextSpawn || in_camera)
	{
#else
	if (level.time < civilianNextSpawn)
	{
#endif
		return; // not during cutscenes
	}
	civilianNextSpawn = level.time + 1000;

	for (i = 0; i < MAX_CIVILIANS; i++)
	{
		gentity_t* civ = NULL;
		float closest = 0;

		if (!civilianEnts[i])
		{
			continue;
		}
		civ = &g_entities[civilianEnts[i] - 1];
		if (!civ->inuse || !civ->client || !civ->NPC || civ->health <= 0 || !civ->targetname
			|| Q_stricmp(civ->targetname, "sje_civilian"))
		{
			civilianEnts[i] = 0; // gone (killed, removed)
			continue;
		}
		// over the limit, or wandered far off, and nobody sees it: take it away
		if (!G_CivilianSeen(civ->SHR_currentOrigin, CIVILIAN_NEAR, &closest) && (have >= want || closest > CIVILIAN_DESPAWN))
		{
			civilianEnts[i] = 0;
			G_FreeEntity(civ);
			continue;
		}
		have++;
		G_CivilianCalm(civ);
	}
	if (have < want)
	{
		G_CivilianSpawn();
	}
}

void G_CivilianReset(void)
{
	memset(civilianEnts, 0, sizeof civilianEnts);
	civilianNextSpawn = 0;
	civilianBadTypes = 0;
}

#ifdef SP_GAME
// The "SJE boss" (lightning absorb, boss saber reach, kick / push immunity ... in AI_Jedi.cpp and wp_saber.cpp): Yoda,
// Desann, Tavion, Luke, Kyle, tavion_scepter, alora_dual, as the old NPCAI_BOSS_SERENITYJEDIENGINE spawn lists meant.
qboolean NPC_IsSJEBoss(const gentity_t* ent)
{
	if (!ent || !ent->client || !ent->NPC)
	{
		return qfalse;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_YODA:
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_LUKE:
	case CLASS_KYLE:
		return qtrue;
	default:
		break;
	}
	if (!ent->NPC_type)
	{
		return qfalse;
	}
	return !Q_stricmp("Yoda", ent->NPC_type) || !Q_stricmp("Ep1_Yoda", ent->NPC_type) || !Q_stricmp("Ep2_Yoda", ent->NPC_type)
		|| !Q_stricmp("Ep3_Yoda", ent->NPC_type) || !Q_stricmp("t_yoda", ent->NPC_type) || !Q_stricmp("emperor", ent->NPC_type)
		|| !Q_stricmp("tavion_scepter", ent->NPC_type) || !Q_stricmp("alora_dual", ent->NPC_type) ? qtrue : qfalse;
}
#endif
