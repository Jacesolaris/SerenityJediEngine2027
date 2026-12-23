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

#pragma once

//B_local.h
//re-added by MCG

#include "game/g_local.h"
#ifndef SP_GAME
#include "game/b_public.h"
#endif
#include "game/say.h"

#include "game/ai.h"
#ifdef SP_GAME
#include <qcommon\q_math.h>
#include "game/b_public.h"
#include "game/g_shared.h"
#include <qcommon\q_shared.h>
#include "game/bstate.h"
#endif

#define	AI_TIMERS 0//turn on to see print-outs of AI/nav timing
//
// Navigation susbsystem
//

#ifdef SP_GAME
constexpr auto NAVF_DUCK = 0x00000001;
constexpr auto NAVF_JUMP = 0x00000002;
constexpr auto NAVF_HOLD = 0x00000004;
constexpr auto NAVF_SLOW = 0x00000008;

constexpr auto DEBUG_LEVEL_DETAIL = 4;
constexpr auto DEBUG_LEVEL_INFO = 3;
constexpr auto DEBUG_LEVEL_WARNING = 2;
constexpr auto DEBUG_LEVEL_ERROR = 1;
constexpr auto DEBUG_LEVEL_NONE = 0;

constexpr auto MAX_GOAL_REACHED_DIST_SQUARED = 256; //16 squared;
constexpr auto MIN_ANGLE_ERROR = 0.01f;

constexpr auto MIN_ROCKET_DIST_SQUARED = 16384; //128*128;
//
// NPC.cpp
//
// ai debug cvars
void SetNPCGlobals(gentity_t* ent);
void SaveNPCGlobals();
void RestoreNPCGlobals();
extern cvar_t* debugNPCAI; // used to print out debug info about the NPC AI
extern cvar_t* debugNPCFreeze; // set to disable NPC ai and temporarily freeze them in place
extern cvar_t* debugNPCName;
extern cvar_t* d_JediAI;
extern cvar_t* d_saberCombat;
extern cvar_t* d_saberInfo;
extern cvar_t* d_combatinfo;
extern cvar_t* d_blockinfo;
extern cvar_t* d_attackinfo;
extern cvar_t* d_npctalk;

extern void NPC_Think(gentity_t* self);
extern void pitch_roll_for_slope(gentity_t* forwhom, vec3_t pass_slope = nullptr, vec3_t store_angles = nullptr,
	qboolean keep_pitch = qfalse);

//NPC_reactions.cpp
extern void NPC_Pain(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, vec3_t point, int damage, int mod,
	int hit_loc);
#else
#define NAVF_DUCK			0x00000001
#define NAVF_JUMP			0x00000002
#define NAVF_HOLD			0x00000004
#define NAVF_SLOW			0x00000008

#define DEBUG_LEVEL_DETAIL	4
#define DEBUG_LEVEL_INFO	3
#define DEBUG_LEVEL_WARNING	2
#define DEBUG_LEVEL_ERROR	1
#define DEBUG_LEVEL_NONE	0

#define MAX_GOAL_REACHED_DIST_SQUARED	256//16 squared
#define MIN_ANGLE_ERROR 0.01f

#define MIN_ROCKET_DIST_SQUARED 16384//128*128
//
// NPC.cpp
//
// ai debug cvars
void SetNPCGlobals(gentity_t* ent);
void SaveNPCGlobals(void);
void RestoreNPCGlobals(void);
extern void NPC_Think(gentity_t* self);

//NPC_reactions.cpp
extern void NPC_Pain(gentity_t* self, gentity_t* attacker, int damage);
#endif
extern void NPC_Touch(gentity_t* self, gentity_t* other, trace_t* trace);
extern void NPC_Use(gentity_t* self, gentity_t* other, gentity_t* activator);
extern float NPC_GetPainChance(const gentity_t* self, int damage);

//
// NPC_misc.cpp
//
#ifdef SP_GAME
extern void Debug_Printf(const cvar_t* cv, int debugLevel, char* fmt, ...);
extern void Debug_NPCPrintf(const gentity_t* printNPC, const cvar_t* cv, int debugLevel, char* fmt, ...);

//MCG - Begin============================================================
//NPC_ai variables - shared by NPC.cpp andf the following modules
extern gentity_t* NPC;
extern gNPC_t* NPCInfo;
extern gclient_t* client;
extern usercmd_t ucmd;
extern visibility_t enemyVisibility;
#else
extern void Debug_Printf(const vmCvar_t* cv, int debug_level, char* fmt, ...);
extern void Debug_NPCPrintf(const gentity_t* printNPC, const vmCvar_t* cv, int debugLevel, char* fmt, ...);

//MCG - Begin============================================================
//NPC_ai variables - shared by NPC.cpp and the following modules
//OJKFIXME: Should probably construct these at the NPC entry points and pass as arguments to any function that needs them
typedef struct npcStatic_s
{
	gentity_t* NPC;
	gNPC_t* NPCInfo;
	gclient_t* client;
	usercmd_t ucmd;
	visibility_t enemyVisibility;
} npcStatic_t;

extern npcStatic_t NPCS;
#endif

//AI_Default
extern qboolean NPC_CheckInvestigate(int alert_event_num);
#ifdef SP_GAME
extern void NPC_BSIdle();
#else
extern qboolean NPC_StandTrackAndShoot(const gentity_t* npc, qboolean can_duck);
extern void NPC_BSIdle(void);
#endif
extern void NPC_BSPointShoot(qboolean shoot);
#ifdef SP_GAME
extern void NPC_BSStandGuard();
extern void NPC_BSPatrol();
extern void NPC_BSHuntAndKill();
extern void NPC_BSStandAndShoot();
extern void NPC_BSRunAndShoot();
extern void NPC_BSWait();
extern void NPC_BSDefault();

//NPC_behavior
extern void NPC_BSAdvanceFight();
extern void NPC_BSSleep();
extern void NPC_BSFollowLeader();
extern void NPC_BSJump();
extern void NPC_BSRemove();
extern void NPC_BSSearch();
extern void NPC_BSSearchStart(int home_wp, bState_t b_state);
extern void NPC_BSWander();
extern qboolean NPC_BSFlee();
#else
extern void NPC_BSStandGuard(void);
extern void NPC_BSPatrol(void);
extern void NPC_BSHuntAndKill(void);
extern void NPC_BSStandAndShoot(void);
extern void NPC_BSRunAndShoot(void);
extern void NPC_BSWait(void);
extern void NPC_BSDefault(void);

//NPC_behavior
extern void NPC_BSAdvanceFight(void);
extern void NPC_BSSleep(void);
extern void NPC_BSFlee(void);
extern void NPC_BSFollowLeader(void);
extern void NPC_BSJump(void);
extern void NPC_BSRemove(void);
extern void NPC_BSSearch(void);
extern void NPC_BSSearchStart(int homeWp, bState_t b_state);
extern void NPC_BSWander(void);
#endif
extern void NPC_StartFlee(gentity_t* enemy, vec3_t danger_point, int danger_level, int flee_time_min, int flee_time_max);
extern void G_StartFlee(gentity_t* self, gentity_t* enemy, vec3_t danger_point, int danger_level, int flee_time_min,
	int flee_time_max);

//NPC_combat
extern void NPC_ChangeWeapon(int new_weapon);
#ifdef SP_GAME
extern void ShootThink();
extern void WeaponThink();
#else
extern void ShootThink(void);
extern void WeaponThink(void);
#endif
extern qboolean HaveWeapon(int weapon);
extern qboolean CanShoot(const gentity_t* ent, const gentity_t* shooter);
extern void NPC_CheckPossibleEnemy(gentity_t* other, visibility_t vis);
extern gentity_t* NPC_PickEnemy(const gentity_t* closestTo, int enemyTeam, qboolean checkVis, qboolean findPlayersFirst,
	qboolean findClosest);
#ifdef SP_GAME
extern gentity_t* NPC_CheckEnemy(qboolean find_new, qboolean too_far_ok, qboolean set_enemy = qtrue);
#else
extern gentity_t* NPC_CheckEnemy(qboolean find_new, qboolean too_far_ok, qboolean set_enemy); //setEnemy = qtrue
#endif
extern qboolean NPC_CheckAttack(float scale);
extern qboolean NPC_CheckDefend(float scale);
extern qboolean NPC_CheckCanAttack(float attack_scale, qboolean stationary);
#ifdef SP_GAME
extern int NPC_AttackDebounceForWeapon();
#else
extern int NPC_AttackDebounceForWeapon(void);
#endif
extern qboolean EntIsGlass(const gentity_t* check);
extern qboolean ShotThroughGlass(trace_t* tr, const gentity_t* target, vec3_t spot, int mask);
#ifdef SP_GAME
extern void G_ClearEnemy(gentity_t* self);
extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);
#else
extern qboolean ValidEnemy(const gentity_t* ent);
extern void G_ClearEnemy(gentity_t* self);
#endif
extern gentity_t* NPC_PickAlly(qboolean facingEachOther, float range, qboolean ignoreGroup, qboolean movingOnly);
#ifdef SP_GAME
extern void NPC_LostEnemyDecideChase();
extern float NPC_MaxDistSquaredForWeapon();
#else
extern void NPC_LostEnemyDecideChase(void);
extern float NPC_MaxDistSquaredForWeapon(void);
#endif
extern qboolean NPC_EvaluateShot(int hit, qboolean glassOK);
#ifdef SP_GAME
extern int NPC_ShotEntity(const gentity_t* ent, vec3_t impactPos = nullptr);

//NPC_formation
extern qboolean NPC_SlideMoveToGoal();

constexpr auto COLLISION_RADIUS = 32;
constexpr auto NUM_POSITIONS = 30;

//NPC spawnflags
constexpr auto SFB_RIFLEMAN = 2;
constexpr auto SFB_PHASER = 4;

constexpr auto SFB_CINEMATIC = 32;
constexpr auto SFB_NOTSOLID = 64;
constexpr auto SFB_STARTINSOLID = 128;

constexpr auto SFB_TROOPERAI = 1 << 9;
#else
extern int NPC_ShotEntity(const gentity_t* ent, vec3_t impactPos); //impactedPos = NULL
extern int NPC_HaveBetterWeapon(int weapon);

//NPC_formation
extern qboolean NPC_SlideMoveToGoal(void);

#define COLLISION_RADIUS 32
#define NUM_POSITIONS 30

//NPC spawnflags
#define SFB_RIFLEMAN	2
#define SFB_PHASER		4

#define	SFB_CINEMATIC	32
#define	SFB_NOTSOLID	64
#define	SFB_STARTINSOLID 128
#endif

//NPC_goal
extern void SetGoal(gentity_t* goal, float rating);
extern void NPC_SetGoal(gentity_t* goal, float rating);
#ifdef SP_GAME
extern void NPC_ClearGoal();
extern void NPC_ReachedGoal();
extern gentity_t* UpdateGoal();
#else
extern void NPC_ClearGoal(void);
extern void NPC_ReachedGoal(void);
extern gentity_t* UpdateGoal(void);
extern qboolean NPC_ClearPathToGoal(gentity_t* goal);
#endif
extern qboolean NPC_MoveToGoal(qboolean tryStraight);

//NPC_move
#ifdef SP_GAME
qboolean NPC_Jumping();
qboolean NPC_JumpBackingUp();

qboolean NPC_TryJump(gentity_t* goal, float max_xy_dist = 0.0f, float max_z_diff = 0.0f);
qboolean NPC_TryJump(const vec3_t& pos, float max_xy_dist = 0.0f, float max_z_diff = 0.0f);

//NPC_reactions

//NPC_senses
constexpr auto ALERT_CLEAR_TIME = 200;
constexpr auto CHECK_PVS = 1;
constexpr auto CHECK_360 = 2;
constexpr auto CHECK_FOV = 4;
constexpr auto CHECK_SHOOT = 8;
constexpr auto CHECK_VISRANGE = 16;
#else
qboolean NPC_Jumping(void);
qboolean NPC_JumpBackingUp(void);

//NPC_reactions

//NPC_senses
#define	ALERT_CLEAR_TIME	200
#define CHECK_PVS		1
#define CHECK_360		2
#define CHECK_FOV		4
#define CHECK_SHOOT		8
#define CHECK_VISRANGE	16
#endif
extern qboolean CanSee(const gentity_t* ent);
extern qboolean NPC_SeesThroughWalls(const gentity_t* self);
extern qboolean NPC_FollowerMayFight(const gentity_t* enemy);
extern qboolean NPC_FollowerHoldsBack(void);
extern qboolean NPC_FollowerGivesUp(void);
extern void NPC_FollowerThink(void);
extern void NPC_FollowerOrdered(const gentity_t* ally, const gentity_t* enemy);
extern qboolean InFOV(const gentity_t* ent, const gentity_t* from, int hFOV, int vFOV);
#ifdef SP_GAME
extern qboolean InFOV(vec3_t origin, const gentity_t* from, int hFOV, int vFOV);
extern qboolean InFOV(vec3_t spot, vec3_t from, vec3_t fromAngles, int hFOV, int vFOV);
#else
extern qboolean InFOV2(vec3_t origin, const gentity_t* from, int hFOV, int vFOV);
extern qboolean InFOV3(vec3_t spot, vec3_t from, vec3_t fromAngles, int hFOV, int vFOV);
#endif
extern visibility_t NPC_CheckVisibility(const gentity_t* ent, int flags);
extern qboolean InVisrange(const gentity_t* ent);

//NPC_spawn
extern void NPC_Spawn(gentity_t* ent, const gentity_t* other, gentity_t* activator);

#ifdef SP_GAME
//NPC_stats
extern int NPC_ReactionTime();
#else
extern float G_GroundDistance(const gentity_t* self);

//NPC_stats
extern int NPC_ReactionTime(void);
#endif
extern qboolean NPC_ParseParms(const char* npc_name, gentity_t* npc);
#ifdef SP_GAME
extern void NPC_LoadParms(); //academy
extern void NPC_LoadParms1(); //outcast
extern void NPC_LoadParms2(); //mods/DF/CW
extern void NPC_LoadParms3(); //yavinIV
extern void NPC_LoadParms4(); //DrakForces
extern void NPC_LoadParms5(); //kotor
extern void NPC_LoadParms6(); //survival
extern void NPC_LoadParms7(); //nina
extern void NPC_LoadParms8(); //veng
#else
extern void NPC_LoadParms(void);
#endif

//NPC_utils
extern int teamNumbers[TEAM_NUM_TEAMS];
extern int teamStrength[TEAM_NUM_TEAMS];
extern int teamCounter[TEAM_NUM_TEAMS];
extern void CalcEntitySpot(const gentity_t* ent, spot_t spot, vec3_t point);
extern qboolean NPC_UpdateAngles(qboolean do_pitch, qboolean do_yaw);
extern void NPC_UpdateShootAngles(vec3_t angles, qboolean do_pitch, qboolean do_yaw);
extern qboolean NPC_UpdateFiringAngles(qboolean do_pitch, qboolean do_yaw);
#ifdef SP_GAME
extern void SetTeamNumbers();
#else
extern void SetTeamNumbers(void);
#endif
extern qboolean G_ActivateBehavior(gentity_t* self, int bset);
extern void NPC_AimWiggle(vec3_t enemy_org);
#ifndef SP_GAME
extern void NPC_ClearLookTarget(const gentity_t* self);
#endif
extern void NPC_SetLookTarget(const gentity_t* self, int entNum, int clear_time);

#ifdef SP_GAME
//other modules
extern void calcmuzzlePoint(gentity_t* const ent, vec3_t forward_vec, vec3_t muzzlePoint, const float lead_in);

//g_combat
extern void ExplodeDeath(gentity_t* self);
extern void ExplodeDeath_Wait(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath,
	int dflags, int hit_loc);
extern void GoExplodeDeath(gentity_t* self, gentity_t* other, gentity_t* activator);
extern float ideal_distance();

//GClient
extern qboolean SpotWouldTelefrag(const gentity_t* spot, team_t checkteam);
#else
//g_nav.cpp
extern int NAV_FindClosestWaypointForEnt(gentity_t* ent, int targWp);
extern qboolean NAV_CheckAhead(const gentity_t* self, vec3_t end, trace_t* trace, int clipmask);

//NPC_combat
extern float ideal_distance();
#endif

//g_utils
extern qboolean G_CheckInSolid(gentity_t* self, qboolean fix);

#ifdef SP_GAME
extern qboolean infront(const gentity_t* from, const gentity_t* to);

//MCG - End============================================================

// NPC.cpp
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags,
	int i_blend = SETANIM_BLEND_DEFAULT);
#else
//MCG - End============================================================

// NPC.cpp
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
#endif
extern qboolean NPC_EnemyTooFar(const gentity_t* enemy, float dist, qboolean toShoot);

#ifdef SP_GAME
// ==================================================================

inline qboolean NPC_ClearLOS(const vec3_t start, const vec3_t end)
{
	return G_ClearLOS(NPC, start, end);
}

inline qboolean NPC_ClearLOS(const vec3_t end)
{
	return G_ClearLOS(NPC, end);
}

inline qboolean NPC_ClearLOS(const gentity_t* ent)
{
	return G_ClearLOS(NPC, ent);
}

inline qboolean NPC_ClearLOS(const vec3_t start, const gentity_t* ent)
{
	return G_ClearLOS(NPC, start, ent);
}

inline qboolean NPC_ClearLOS(const gentity_t* ent, const vec3_t end)
{
	return G_ClearLOS(NPC, ent, end);
}
#else
// ==================================================================

//rww - special system for sync'ing bone angles between client and server.
void NPC_SetBoneAngles(gentity_t* ent, const char* bone, vec3_t angles);

//rww - and another method of automatically managing surface status for the client and server at once
void NPC_SetSurfaceOnOff(gentity_t* ent, const char* surfaceName, int surfaceFlags);

extern qboolean NPC_ClearLOS(const vec3_t start, const vec3_t end);
extern qboolean NPC_ClearLOS5(const vec3_t end);
extern qboolean NPC_ClearLOS4(gentity_t* ent);
extern qboolean NPC_ClearLOS3(const vec3_t start, gentity_t* ent);
extern qboolean NPC_ClearLOS2(gentity_t* ent, const vec3_t end);
#endif

extern qboolean NPC_ClearShot(const gentity_t* ent);

#ifdef SP_GAME
extern int NPC_FindCombatPoint(const vec3_t position, const vec3_t avoidPosition, vec3_t dest_position, int flags,
	float avoidDist, int ignorePoint = -1);
#else
extern int NPC_FindCombatPoint(const vec3_t position, const vec3_t avoidPosition, vec3_t dest_position, int flags,
	float avoidDist, int ignorePoint); //ignorePoint = -1
#endif
extern int NPC_FindCombatPointRetry(const vec3_t position,
	const vec3_t avoidPosition,
	vec3_t dest_position,
	int* cpFlags,
	float avoidDist,
	int ignorePoint);

extern qboolean NPC_ReserveCombatPoint(int combatPointID);
#ifdef SP_GAME
extern qboolean NPC_FreeCombatPoint(int combatPointID, qboolean failed = qfalse);
#else
extern qboolean NPC_FreeCombatPoint(int combatPointID, qboolean failed); //failed = qfalse
#endif
extern qboolean NPC_SetCombatPoint(int combatPointID);

#ifdef SP_GAME
constexpr auto CP_ANY = 0; //No flags;
constexpr auto CP_COVER = 0x00000001; //The enemy cannot currently shoot this position;
constexpr auto CP_CLEAR = 0x00000002; //This cover point has a clear shot to the enemy;
constexpr auto CP_FLEE = 0x00000004; //This cover point is marked as a flee point;
constexpr auto CP_DUCK = 0x00000008; //This cover point is marked as a duck point;
constexpr auto CP_NEAREST = 0x00000010; //Find the nearest combat point;
constexpr auto CP_AVOID_ENEMY = 0x00000020; //Avoid our enemy;
constexpr auto CP_INVESTIGATE = 0x00000040; //A special point worth enemy investigation if searching;
constexpr auto CP_SQUAD = 0x00000080; //Squad path;
constexpr auto CP_AVOID = 0x00000100; //Avoid supplied position;
constexpr auto CP_APPROACH_ENEMY = 0x00000200; //Try to get closer to enemy;
constexpr auto CP_CLOSEST = 0x00000400; //Take the closest combatPoint to the enemy that's available;
constexpr auto CP_FLANK = 0x00000800; //Pick a combatPoint behind the enemy;
constexpr auto CP_HAS_ROUTE = 0x00001000; //Pick a combatPoint that we have a route to;
constexpr auto CP_SNIPE = 0x00002000; //Pick a combatPoint that is marked as a sniper spot;
constexpr auto CP_SAFE = 0x00004000; //Pick a combatPoint that is not have dangerTime;
constexpr auto CP_HORZ_DIST_COLL = 0x00008000; //Collect combat points within *horizontal* dist;
constexpr auto CP_NO_PVS = 0x00010000; //A combat point out of the PVS of enemy pos;
constexpr auto CP_RETREAT = 0x00020000; //Try to get farther from enemy;
constexpr auto CP_SHORTEST_PATH = 0x0004000; //Shortest path from me to combat point to enemy;
constexpr auto CP_TRYFAR = 0x00080000;

constexpr auto CPF_NONE = 0;
constexpr auto CPF_DUCK = 0x00000001;
constexpr auto CPF_FLEE = 0x00000002;
constexpr auto CPF_INVESTIGATE = 0x00000004;
constexpr auto CPF_SQUAD = 0x00000008;
constexpr auto CPF_LEAN = 0x00000010;
constexpr auto CPF_SNIPE = 0x00000020;

constexpr auto MAX_COMBAT_POINT_CHECK = 32;
#else
#define	CP_ANY			0			//No flags
#define	CP_COVER		0x00000001	//The enemy cannot currently shoot this position
#define CP_CLEAR		0x00000002	//This cover point has a clear shot to the enemy
#define CP_FLEE			0x00000004	//This cover point is marked as a flee point
#define CP_DUCK			0x00000008	//This cover point is marked as a duck point
#define CP_NEAREST		0x00000010	//Find the nearest combat point
#define CP_AVOID_ENEMY	0x00000020	//Avoid our enemy
#define CP_INVESTIGATE	0x00000040	//A special point worth enemy investigation if searching
#define	CP_SQUAD		0x00000080	//Squad path
#define	CP_AVOID		0x00000100	//Avoid supplied position
#define	CP_APPROACH_ENEMY 0x00000200	//Try to get closer to enemy
#define	CP_CLOSEST		0x00000400	//Take the closest combatPoint to the enemy that's available
#define	CP_FLANK		0x00000800	//Pick a combatPoint behind the enemy
#define	CP_HAS_ROUTE	0x00001000	//Pick a combatPoint that we have a route to
#define	CP_SNIPE		0x00002000	//Pick a combatPoint that is marked as a sniper spot
#define	CP_SAFE			0x00004000	//Pick a combatPoint that is not have dangerTime
#define	CP_HORZ_DIST_COLL 0x00008000	//Collect combat points within *horizontal* dist
#define	CP_NO_PVS		0x00010000	//A combat point out of the PVS of enemy pos
#define	CP_RETREAT		0x00020000	//Try to get farther from enemy
#define CP_SHORTEST_PATH 0x0004000	//Shortest path from me to combat point to enemy
#define CP_TRYFAR		0x00080000

#define CPF_NONE		0
#define	CPF_DUCK		0x00000001
#define	CPF_FLEE		0x00000002
#define	CPF_INVESTIGATE	0x00000004
#define	CPF_SQUAD		0x00000008
#define	CPF_LEAN		0x00000010
#define	CPF_SNIPE		0x00000020

#define	MAX_COMBAT_POINT_CHECK	32
#endif

extern qboolean NPC_ValidEnemy(const gentity_t* ent);
#ifdef SP_GAME
extern qboolean NPC_CheckEnemyExt(qboolean check_alerts = qfalse);
extern qboolean NPC_FindPlayer();
extern qboolean NPC_CheckCanAttackExt();

extern int NPC_CheckAlertEvents(qboolean checkSight, qboolean checkSound, int ignoreAlert = -1,
	qboolean mustHaveOwner = qfalse, int minAlertLevel = AEL_MINOR,
	qboolean onGroundOnly = qfalse);
#else
extern qboolean NPC_CheckEnemyExt(qboolean check_alerts); //checkAlerts = qfalse
extern qboolean NPC_FindPlayer(void);
extern qboolean NPC_CheckCanAttackExt(void);

extern int NPC_CheckAlertEvents(qboolean checkSight, qboolean checkSound, int ignoreAlert, qboolean mustHaveOwner,
	int minAlertLevel);
#endif
//ignoreAlert = -1, mustHaveOwner = qfalse, minAlertLevel = AEL_MINOR
extern qboolean NPC_CheckForDanger(int alert_event);
extern void G_AlertTeam(const gentity_t* victim, gentity_t* attacker, const float radius, const float sound_dist);

extern int NPC_FindSquadPoint(vec3_t position);

#ifdef SP_GAME
extern void ClearPlayerAlertEvents();
#else
extern void ClearPlayerAlertEvents(void);
#endif

extern qboolean G_BoundsOverlap(const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2);

#ifdef SP_GAME
extern void NPC_SetMoveGoal(const gentity_t* ent, vec3_t point, int radius, qboolean isNavGoal = qfalse,
	int combatPoint = -1,
	gentity_t* targetEnt = nullptr);

extern void NPC_ApplyWeaponFireDelay();

//NPC_FaceXXX suite
extern qboolean NPC_FacePosition(vec3_t position, qboolean do_pitch = qtrue);
extern qboolean NPC_FaceEntity(const gentity_t* ent, qboolean do_pitch = qtrue);
extern qboolean NPC_FaceEnemy(qboolean do_pitch = qtrue);

//Skill level cvar
extern cvar_t* g_spskill;
extern cvar_t* g_attackskill;
extern cvar_t* g_newgameplusJKA;
extern cvar_t* g_newgameplusJKO;
extern cvar_t* g_saberLockCinematicCamera;
extern cvar_t* g_AimingCinematicCamera;

constexpr auto NIF_NONE = 0x00000000;
constexpr auto NIF_FAILED = 0x00000001; //failed to find a way to the goal;
constexpr auto NIF_MACRO_NAV = 0x00000002; //using macro navigation;
constexpr auto NIF_COLLISION = 0x00000004; //resolving collision with an entity;
constexpr auto NIF_BLOCKED = 0x00000008; //blocked from moving;

/*
-------------------------
struct navInfo_s
-------------------------
*/using navInfo_t = struct navInfo_s
{
#else
extern qboolean NAV_HitNavGoal(vec3_t point, vec3_t mins, vec3_t maxs, vec3_t dest, int radius, qboolean flying);

extern void NPC_SetMoveGoal(const gentity_t* ent, vec3_t point, int radius, qboolean isNavGoal, int combatPoint, gentity_t* targetEnt);

extern qboolean NAV_ClearPathToPoint(gentity_t* self, vec3_t pmins, vec3_t pmaxs, vec3_t point, int clipmask,
	int ok_to_hit_ent_num);
extern void NPC_ApplyWeaponFireDelay(void);

//NPC_FaceXXX suite
extern qboolean NPC_FacePosition(vec3_t position, qboolean do_pitch); //doPitch = qtrue
extern qboolean NPC_FaceEntity(const gentity_t* ent, qboolean do_pitch); //doPitch = qtrue
extern qboolean NPC_FaceEnemy(qboolean do_pitch); //doPitch = qtrue

//Skill level cvar
extern vmCvar_t g_npcspskill;

#define	NIF_NONE		0x00000000
#define	NIF_FAILED		0x00000001	//failed to find a way to the goal
#define	NIF_MACRO_NAV	0x00000002	//using macro navigation
#define	NIF_COLLISION	0x00000004	//resolving collision with an entity
#define NIF_BLOCKED		0x00000008	//blocked from moving

/*
-------------------------
struct navInfo_s
-------------------------
*/

typedef struct navInfo_s
{
#endif
	// ---------------------------------------------------------
	// Navigation blocker information
	// ---------------------------------------------------------
	gentity_t* blocker;      // Entity blocking the path (may be nullptr)
	vec3_t     direction;    // Direction from NPC to blocker
	vec3_t     pathDirection;// Direction NPC is trying to move
	float      distance;     // Distance to blocker
	trace_t    trace;        // Collision trace result
	int        flags;        // Navigation flags

#ifdef SP_GAME
	// ---------------------------------------------------------
	// Constructor — safe initialization, no behaviour change
	// ---------------------------------------------------------
	navInfo_s()
		: blocker(nullptr),
		distance(0.0f),
		flags(0)
	{
		VectorClear(direction);
		VectorClear(pathDirection);
		// trace is intentionally left uninitialized — trace_t is POD and
		// its fields are filled by the trace system before use.
	}
};

extern void NAV_GetLastMove(navInfo_t& info);
#else
} navInfo_t;

extern int NAV_MoveToGoal(gentity_t* self, navInfo_t* info);
extern void NAV_GetLastMove(navInfo_t* info);
extern qboolean NAV_AvoidCollision(gentity_t* self, gentity_t* goal, navInfo_t* info);
#endif
