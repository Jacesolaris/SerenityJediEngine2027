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

// bg_pmove.c -- both games player movement code
// takes a playerstate and a usercmd as input and returns a modifed playerstate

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

#include "qcommon/q_shared.h"
#include "bg_public.h"
#include "bg_local.h"
#include "ghoul2/G2.h"

#ifdef _GAME
#include "g_local.h"
#elif _CGAME
#include "cgame/cg_local.h"
#elif UI_BUILD
#include "ui/ui_local.h"
#endif
#include <assert.h>
#include "anims.h"
#include "bg_weapons.h"
#include "game/bg_modelanims.h"
#include <qcommon\q_math.h>
#include <stdlib.h>

#define MAX_WEAPON_CHARGE_TIME 5000

int GROUND_TIME[MAX_GENTITIES];

#ifdef _GAME
extern void G_CheapWeaponFire(int entNum, int ev);
extern qboolean TryGrapple(gentity_t* ent); //g_cmds.c
extern qboolean g_standard_humanoid(gentity_t* self);
#endif // _GAME

extern qboolean BG_FullBodyTauntAnim(int anim);
extern qboolean PM_StandingAnim(int anim); // bg_panimate.c
extern float PM_WalkableGroundDistance(void);
extern qboolean PM_GroundSlideOkay(float z_normal);
extern saberInfo_t* BG_MySaber(int clientNum, int saberNum);
extern qboolean PM_DodgeAnim(int anim);
extern qboolean PM_DodgeHoldAnim(int anim);
extern qboolean PM_BlockAnim(int anim);
extern qboolean PM_BlockHoldAnim(int anim);
extern qboolean PM_BlockDualAnim(int anim);
extern qboolean PM_BlockHoldDualAnim(int anim);
extern qboolean PM_BlockStaffAnim(int anim);
extern qboolean PM_BlockHoldStaffAnim(int anim);
qboolean PM_SaberWalkAnim(int anim);
extern void PM_SetMeleeBlock(void);
extern qboolean PM_MeleeblockAnim(int anim);
extern qboolean PM_ForceAnim(int anim);
extern qboolean BG_SprintAnim(int anim);
qboolean PM_CrouchAnim(int anim);
extern qboolean in_camera;
extern qboolean PM_InRoll(const playerState_t* ps);
extern qboolean PM_InAirKickingAnim(int anim);
extern qboolean PM_InCartwheel(int anim);
extern qboolean PM_InButterfly(int anim);
extern vmCvar_t bg_fighterAltControl;
extern qboolean PM_SaberStanceAnim(int anim);
extern qboolean PM_SaberDrawPutawayAnim(int anim);
extern qboolean PM_ForceJumpingAnim(int anim);
extern void PM_AddBlockFatigue(playerState_t* ps, int fatigue);
extern qboolean BG_FullBodyEmoteAnim(int anim);
extern qboolean BG_FullBodyCowerAnim(int anim);
qboolean PM_StandingidleAnim(int anim);
extern qboolean PM_BoltBlockingAnim(int anim);
extern qboolean PM_SaberInBounce(const int move);
extern qboolean PM_InSlapDown(const playerState_t* ps);
qboolean PM_RollingAnim(int anim);
extern qboolean PM_MeleeblockHoldAnim(int anim);
extern int PM_InGrappleMove(int anim);
extern qboolean PM_SaberInMassiveBounce(const int anim);
extern int PM_ThrownSaberAnim(void);
extern qboolean PM_InRollIgnoreTimer(const playerState_t* ps);
extern qboolean PM_SaberInBashedAnim(const int anim);
extern qboolean BG_SaberSprintAnim(int anim);
//perform player anim overrides while on vehicle.
extern int PM_irand_timesync(int val1, int val2);

pmove_t* pm;
pml_t pml;

bgEntity_t* pm_entSelf = NULL;
bgEntity_t* pm_entVeh = NULL;

qboolean gPMDoSlowFall = qfalse;

qboolean pm_cancelOutZoom = qfalse;

// movement parameters
float pm_stopspeed = 100.0f;
float pm_duckScale = 0.50f;
float pm_swimScale = 0.50f;
float pm_wadeScale = 0.70f;
float pm_ladderScale = 0.7f;
float pm_Laddeeraccelerate = 1.0f;

float pm_vehicleaccelerate = 36.0f;
float pm_accelerate = 10.0f;
static const float pm_npcAccelerate = 12.0f; // NPCs on the ground: SP's pm_accelerate (PM_WalkMove)
float pm_airaccelerate = 1.0f;
float pm_wateraccelerate = 4.0f;
float pm_flyaccelerate = 8.0f;

float pm_friction = 6.0f;
float pm_waterfriction = 1.0f;
float pm_spectatorfriction = 5.0f;

int c_pmove = 0;

float forceSpeedLevels[4] =
{
	1, //rank 0?
	1.25,
	1.5,
	1.75
};

int forcePowerNeeded[NUM_FORCE_POWER_LEVELS][NUM_FORCE_POWERS] =
{
	{
		//nothing should be usable at rank 0..
		999, //FP_HEAL,//instant
		999, //FP_LEVITATION,//hold/duration
		999, //FP_SPEED,//duration
		999, //FP_PUSH,//hold/duration
		999, //FP_PULL,//hold/duration
		999, //FP_TELEPATHY,//instant
		999, //FP_GRIP,//hold/duration
		999, //FP_LIGHTNING,//hold/duration
		999, //FP_RAGE,//duration
		999, //FP_PROTECT,//duration
		999, //FP_ABSORB,//duration
		999, //FP_TEAM_HEAL,//instant
		999, //FP_TEAM_FORCE,//instant
		999, //FP_DRAIN,//hold/duration
		999, //FP_SEE,//duration
		999, //FP_SABER_OFFENSE,
		999, //FP_SABER_DEFENSE,
		999, //FP_SABERTHROW,
		999, //FP_STASIS
		999, //FP_DESTRUCTION
		999, //FP_GRASP
		999, //FP_REPULSE
		999, //FP_LIGHTNING_STRIKE
		999, //FP_FEAR
		999, //FP_DEADLYSIGHT
		999, //FP_BLAST
		999, //FP_INSANITY
		999, //FP_BLINDING
		999, //FP_DARK_STASIS
		999 //FP_PROJECTION
		//NUM_FORCE_POWERS
	},
	{
		65, //FP_HEAL,//instant //was 25, but that was way too little
		10, //FP_LEVITATION,//hold/duration
		10, //FP_SPEED,//duration
		20, //FP_PUSH,//hold/duration
		20, //FP_PULL,//hold/duration
		20, //FP_TELEPATHY,//instant
		30, //FP_GRIP,//hold/duration
		1, //FP_LIGHTNING,//hold/duration
		50, //FP_RAGE,//duration
		50, //FP_PROTECT,//duration
		50, //FP_ABSORB,//duration
		50, //FP_TEAM_HEAL,//instant
		50, //FP_TEAM_FORCE,//instant
		20, //FP_DRAIN,//hold/duration
		20, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		2, //FP_SABER_DEFENSE,
		20, //FP_SABERTHROW,
		35, //FP_STASIS
		40, //FP_DESTRUCTION
		1, //FP_GRASP
		30, //FP_REPULSE
		30, //FP_LIGHTNING_STRIKE
		20, //FP_FEAR
		90, //FP_DEADLYSIGHT
		30, //FP_BLAST
		50, //FP_INSANITY
		20, //FP_BLINDING
		50, //FP_DARK_STASIS
		20 //FP_PROJECTION (MD 9 SP)
		//NUM_FORCE_POWERS
	},
	{
		60, //FP_HEAL,//instant
		10, //FP_LEVITATION,//hold/duration
		20, //FP_SPEED,//duration
		20, //FP_PUSH,//hold/duration
		20, //FP_PULL,//hold/duration
		20, //FP_TELEPATHY,//instant
		30, //FP_GRIP,//hold/duration
		1, //FP_LIGHTNING,//hold/duration
		50, //FP_RAGE,//duration
		25, //FP_PROTECT,//duration
		25, //FP_ABSORB,//duration
		33, //FP_TEAM_HEAL,//instant
		33, //FP_TEAM_FORCE,//instant
		20, //FP_DRAIN,//hold/duration
		20, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		1, //FP_SABER_DEFENSE,
		20, //FP_SABERTHROW,
		35, //FP_STASIS
		40, //FP_DESTRUCTION
		1, //FP_GRASP
		30, //FP_REPULSE
		30, //FP_LIGHTNING_STRIKE
		20, //FP_FEAR
		90, //FP_DEADLYSIGHT
		30, //FP_BLAST
		50, //FP_INSANITY
		20, //FP_BLINDING
		50, //FP_DARK_STASIS
		20 //FP_PROJECTION (MD 9 SP)
		//NUM_FORCE_POWERS
	},
	{
		50, //FP_HEAL,//instant //You get 5 points of health.. for 50 force points!
		10, //FP_LEVITATION,//hold/duration
		50, //FP_SPEED,//duration
		20, //FP_PUSH,//hold/duration
		20, //FP_PULL,//hold/duration
		20, //FP_TELEPATHY,//instant
		60, //FP_GRIP,//hold/duration
		1, //FP_LIGHTNING,//hold/duration
		50, //FP_RAGE,//duration
		10, //FP_PROTECT,//duration
		10, //FP_ABSORB,//duration
		25, //FP_TEAM_HEAL,//instant
		25, //FP_TEAM_FORCE,//instant
		20, //FP_DRAIN,//hold/duration
		20, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		0, //FP_SABER_DEFENSE,
		20, //FP_SABERTHROW,
		35, //FP_STASIS
		40, //FP_DESTRUCTION
		1, //FP_GRASP
		30, //FP_REPULSE
		30, //FP_LIGHTNING_STRIKE
		20, //FP_FEAR
		90, //FP_DEADLYSIGHT
		30, //FP_BLAST
		50, //FP_INSANITY
		20, //FP_BLINDING
		50, //FP_DARK_STASIS
		20 //FP_PROJECTION (MD 9 SP)
		//NUM_FORCE_POWERS
	}
};

int forcePowerNeededlevel1[NUM_FORCE_POWER_LEVELS][NUM_FORCE_POWERS] =
{
	{
		//nothing should be usable at rank 0..
		999, //FP_HEAL,//instant
		999, //FP_LEVITATION,//hold/duration
		999, //FP_SPEED,//duration
		999, //FP_PUSH,//hold/duration
		999, //FP_PULL,//hold/duration
		999, //FP_TELEPATHY,//instant
		999, //FP_GRIP,//hold/duration
		999, //FP_LIGHTNING,//hold/duration
		999, //FP_RAGE,//duration
		999, //FP_PROTECT,//duration
		999, //FP_ABSORB,//duration
		999, //FP_TEAM_HEAL,//instant
		999, //FP_TEAM_FORCE,//instant
		999, //FP_DRAIN,//hold/duration
		999, //FP_SEE,//duration
		999, //FP_SABER_OFFENSE,
		999, //FP_SABER_DEFENSE,
		999, //FP_SABERTHROW,
		999, //FP_STASIS
		999, //FP_DESTRUCTION
		999, //FP_GRASP
		999, //FP_REPULSE
		999, //FP_LIGHTNING_STRIKE
		999, //FP_FEAR
		999, //FP_DEADLYSIGHT
		999, //FP_BLAST
		999, //FP_INSANITY
		999, //FP_BLINDING
		999, //FP_DARK_STASIS
		999 //FP_PROJECTION
		//NUM_FORCE_POWERS
	},
	{
		65, //FP_HEAL,//instant //was 25, but that was way too little
		10, //FP_LEVITATION,//hold/duration
		10, //FP_SPEED,//duration
		20, //FP_PUSH,//hold/duration
		20, //FP_PULL,//hold/duration
		20, //FP_TELEPATHY,//instant
		30, //FP_GRIP,//hold/duration
		1, //FP_LIGHTNING,//hold/duration
		50, //FP_RAGE,//duration
		50, //FP_PROTECT,//duration
		50, //FP_ABSORB,//duration
		50, //FP_TEAM_HEAL,//instant
		50, //FP_TEAM_FORCE,//instant
		20, //FP_DRAIN,//hold/duration
		20, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		2, //FP_SABER_DEFENSE,
		20, //FP_SABERTHROW,
		35, //FP_STASIS
		40, //FP_DESTRUCTION
		1, //FP_GRASP
		30, //FP_REPULSE
		30, //FP_LIGHTNING_STRIKE
		20, //FP_FEAR
		90, //FP_DEADLYSIGHT
		30, //FP_BLAST
		50, //FP_INSANITY
		20, //FP_BLINDING
		50, //FP_DARK_STASIS
		20 //FP_PROJECTION (MD 9 SP)
		//NUM_FORCE_POWERS
	},
	{
		60, //FP_HEAL,//instant
		10, //FP_LEVITATION,//hold/duration
		20, //FP_SPEED,//duration
		20, //FP_PUSH,//hold/duration
		20, //FP_PULL,//hold/duration
		20, //FP_TELEPATHY,//instant
		30, //FP_GRIP,//hold/duration
		1, //FP_LIGHTNING,//hold/duration
		50, //FP_RAGE,//duration
		25, //FP_PROTECT,//duration
		25, //FP_ABSORB,//duration
		33, //FP_TEAM_HEAL,//instant
		33, //FP_TEAM_FORCE,//instant
		20, //FP_DRAIN,//hold/duration
		20, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		1, //FP_SABER_DEFENSE,
		20, //FP_SABERTHROW,
		35, //FP_STASIS
		40, //FP_DESTRUCTION
		1, //FP_GRASP
		30, //FP_REPULSE
		30, //FP_LIGHTNING_STRIKE
		20, //FP_FEAR
		90, //FP_DEADLYSIGHT
		30, //FP_BLAST
		50, //FP_INSANITY
		20, //FP_BLINDING
		50, //FP_DARK_STASIS
		20 //FP_PROJECTION (MD 9 SP)
		//NUM_FORCE_POWERS
	},
	{
		50, //FP_HEAL,//instant //You get 5 points of health.. for 50 force points!
		10, //FP_LEVITATION,//hold/duration
		50, //FP_SPEED,//duration
		20, //FP_PUSH,//hold/duration
		20, //FP_PULL,//hold/duration
		20, //FP_TELEPATHY,//instant
		60, //FP_GRIP,//hold/duration
		1, //FP_LIGHTNING,//hold/duration
		50, //FP_RAGE,//duration
		10, //FP_PROTECT,//duration
		10, //FP_ABSORB,//duration
		25, //FP_TEAM_HEAL,//instant
		25, //FP_TEAM_FORCE,//instant
		20, //FP_DRAIN,//hold/duration
		20, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		0, //FP_SABER_DEFENSE,
		20, //FP_SABERTHROW,
		35, //FP_STASIS
		40, //FP_DESTRUCTION
		1, //FP_GRASP
		30, //FP_REPULSE
		30, //FP_LIGHTNING_STRIKE
		20, //FP_FEAR
		90, //FP_DEADLYSIGHT
		30, //FP_BLAST
		50, //FP_INSANITY
		20, //FP_BLINDING
		50, //FP_DARK_STASIS
		20 //FP_PROJECTION (MD 9 SP)
		//NUM_FORCE_POWERS
	}
};

int forcePowerNeededlevel2[NUM_FORCE_POWER_LEVELS][NUM_FORCE_POWERS] =
{
	{
		//nothing should be usable at rank 0..
		999, //FP_HEAL,//instant
		999, //FP_LEVITATION,//hold/duration
		999, //FP_SPEED,//duration
		999, //FP_PUSH,//hold/duration
		999, //FP_PULL,//hold/duration
		999, //FP_TELEPATHY,//instant
		999, //FP_GRIP,//hold/duration
		999, //FP_LIGHTNING,//hold/duration
		999, //FP_RAGE,//duration
		999, //FP_PROTECT,//duration
		999, //FP_ABSORB,//duration
		999, //FP_TEAM_HEAL,//instant
		999, //FP_TEAM_FORCE,//instant
		999, //FP_DRAIN,//hold/duration
		999, //FP_SEE,//duration
		999, //FP_SABER_OFFENSE,
		999, //FP_SABER_DEFENSE,
		999, //FP_SABERTHROW,
		999, //FP_STASIS
		999, //FP_DESTRUCTION
		999, //FP_GRASP
		999, //FP_REPULSE
		999, //FP_LIGHTNING_STRIKE
		999, //FP_FEAR
		999, //FP_DEADLYSIGHT
		999, //FP_BLAST
		999, //FP_INSANITY
		999, //FP_BLINDING
		999, //FP_DARK_STASIS
		999 //FP_PROJECTION
		//NUM_FORCE_POWERS
	},
	{
		65, //FP_HEAL,//instant //was 25, but that was way too little
		10, //FP_LEVITATION,//hold/duration
		10, //FP_SPEED,//duration
		20, //FP_PUSH,//hold/duration
		20, //FP_PULL,//hold/duration
		20, //FP_TELEPATHY,//instant
		30, //FP_GRIP,//hold/duration
		1, //FP_LIGHTNING,//hold/duration
		50, //FP_RAGE,//duration
		50, //FP_PROTECT,//duration
		50, //FP_ABSORB,//duration
		50, //FP_TEAM_HEAL,//instant
		50, //FP_TEAM_FORCE,//instant
		20, //FP_DRAIN,//hold/duration
		20, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		2, //FP_SABER_DEFENSE,
		20, //FP_SABERTHROW,
		35, //FP_STASIS
		40, //FP_DESTRUCTION
		1, //FP_GRASP
		30, //FP_REPULSE
		30, //FP_LIGHTNING_STRIKE
		20, //FP_FEAR
		90, //FP_DEADLYSIGHT
		30, //FP_BLAST
		50, //FP_INSANITY
		20, //FP_BLINDING
		50, //FP_DARK_STASIS
		20 //FP_PROJECTION (MD 9 SP)
		//NUM_FORCE_POWERS
	},
	{
		60, //FP_HEAL,//instant
		10, //FP_LEVITATION,//hold/duration
		20, //FP_SPEED,//duration
		20, //FP_PUSH,//hold/duration
		20, //FP_PULL,//hold/duration
		20, //FP_TELEPATHY,//instant
		30, //FP_GRIP,//hold/duration
		1, //FP_LIGHTNING,//hold/duration
		50, //FP_RAGE,//duration
		25, //FP_PROTECT,//duration
		25, //FP_ABSORB,//duration
		33, //FP_TEAM_HEAL,//instant
		33, //FP_TEAM_FORCE,//instant
		20, //FP_DRAIN,//hold/duration
		20, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		1, //FP_SABER_DEFENSE,
		20, //FP_SABERTHROW,
		35, //FP_STASIS
		40, //FP_DESTRUCTION
		1, //FP_GRASP
		30, //FP_REPULSE
		30, //FP_LIGHTNING_STRIKE
		20, //FP_FEAR
		90, //FP_DEADLYSIGHT
		30, //FP_BLAST
		50, //FP_INSANITY
		20, //FP_BLINDING
		50, //FP_DARK_STASIS
		20 //FP_PROJECTION (MD 9 SP)
		//NUM_FORCE_POWERS
	},
	{
		50, //FP_HEAL,//instant //You get 5 points of health.. for 50 force points!
		10, //FP_LEVITATION,//hold/duration
		50, //FP_SPEED,//duration
		20, //FP_PUSH,//hold/duration
		20, //FP_PULL,//hold/duration
		20, //FP_TELEPATHY,//instant
		60, //FP_GRIP,//hold/duration
		1, //FP_LIGHTNING,//hold/duration
		50, //FP_RAGE,//duration
		10, //FP_PROTECT,//duration
		10, //FP_ABSORB,//duration
		25, //FP_TEAM_HEAL,//instant
		25, //FP_TEAM_FORCE,//instant
		20, //FP_DRAIN,//hold/duration
		20, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		0, //FP_SABER_DEFENSE,
		20, //FP_SABERTHROW,
		35, //FP_STASIS
		40, //FP_DESTRUCTION
		1, //FP_GRASP
		30, //FP_REPULSE
		30, //FP_LIGHTNING_STRIKE
		20, //FP_FEAR
		90, //FP_DEADLYSIGHT
		30, //FP_BLAST
		50, //FP_INSANITY
		20, //FP_BLINDING
		50, //FP_DARK_STASIS
		20 //FP_PROJECTION (MD 9 SP)
		//NUM_FORCE_POWERS
	}
};

float forceJumpHeight[NUM_FORCE_POWER_LEVELS] =
{
	32, //normal jump (+stepheight+crouchdiff = 66)
	96, //(+stepheight+crouchdiff = 130)
	192, //(+stepheight+crouchdiff = 226)
	384 //(+stepheight+crouchdiff = 418)
};

float forceJumpStrength[NUM_FORCE_POWER_LEVELS] =
{
	JUMP_VELOCITY, //normal jump
	420,
	590,
	840
};

static qboolean PM_InEmplacedChair(void);

//rww - Get a pointer to the bgEntity by the index
bgEntity_t* PM_BGEntForNum(const int num)
{
	if (!pm)
	{
		assert(!"You cannot call PM_BGEntForNum outside of pm functions!");
		return NULL;
	}

	if (!pm->baseEnt)
	{
		assert(!"Base entity address not set");
		return NULL;
	}

	if (!pm->entSize)
	{
		assert(!"sizeof(ent) is 0, impossible (not set?)");
		return NULL;
	}

	assert(num >= 0 && num < MAX_GENTITIES);

	bgEntity_t* ent = (bgEntity_t*)((byte*)pm->baseEnt + pm->entSize * num);

	return ent;
}

// sitting in an SP emplaced gun chair (g_weapon.c SP_emplaced_gun_chair, 2026-11-18): the gun's s.origin2[1] is 1
static qboolean PM_InEmplacedChair(void)
{
	const bgEntity_t* gun = NULL;

	if (!pm || !pm->ps || pm->ps->emplacedIndex <= 0 || pm->ps->emplacedIndex >= ENTITYNUM_WORLD || !pm->baseEnt)
	{
		return qfalse;
	}
	gun = PM_BGEntForNum(pm->ps->emplacedIndex);
	return gun && gun->s.origin2[1] > 0.5f ? qtrue : qfalse;
}

// the same for a player state that need not be pm's (the cgame's view angle updates, cg_predict.c)
static qboolean PM_StateInEmplacedChair(const playerState_t* ps)
{
	const bgEntity_t* gun = NULL;

	if (!pm || !pm->baseEnt || !ps || ps->emplacedIndex <= 0 || ps->emplacedIndex >= ENTITYNUM_WORLD
		|| ps->weapon != WP_EMPLACED_GUN)
	{
		return qfalse;
	}
	gun = PM_BGEntForNum(ps->emplacedIndex);
	return gun && gun->s.origin2[1] > 0.5f ? qtrue : qfalse;
}

// The emplaced gun's torso anim. MP's stand-behind gun restarts BOTH_GUNSIT1 at every call (PM_StartTorsoAnim flips the
// torso). In an SP chair the whole body sits in it and holds its last frame, as SP: it is set once (the chair's
// SETANIM_BOTH in PmoveSingle) and not restarted. The restarts kept the upper body in the clip's first frames, blended
// from what he did before: leaned back, the hands at his lap (DH 2026-12-10)
static void PM_EmplacedTorsoAnim(void)
{
	if (PM_InEmplacedChair())
	{
		return;
	}
	PM_StartTorsoAnim(BOTH_GUNSIT1);
}

qboolean PM_WalkingAnim(int anim);
qboolean PM_RunningAnim(int anim);

static qboolean PM_CanSetWeaponReadyAnim(void)
{ // rww - this is a hack to prevent the weapon from going into the ready anim when the player is in a state that doesn't allow it (like jumping, falling, etc)
	// While walking the torso plays the walk, as in SP (the movement code sets it on a free torso); the ready pose only
	// when aiming (walk + block). Setting the ready pose here while the movement code set the walk again flipped the
	// torso anim every frame, so it restarted all the time.
	if (pm->ps->pm_type != PM_JETPACK // no weapon ready anim while jetpacking
		&& pm->ps->weaponstate != WEAPON_FIRING // no weapon ready anim while firing
		&& (!pm->cmd.forwardmove && !pm->cmd.rightmove // no weapon ready anim while moving
			|| (pm->ps->groundEntityNum == ENTITYNUM_NONE // no weapon ready anim while in air
				|| pm->cmd.buttons & BUTTON_WALKING && pm->cmd.buttons & BUTTON_BLOCK && pm->cmd.forwardmove > 0) // aiming while walking forward
			&& (PM_WalkingAnim(pm->ps->torsoAnim) || PM_RunningAnim(pm->ps->torsoAnim)))) // no weapon ready anim while walking or running
	{
		return qtrue;
	}

	return qfalse;
}

static qboolean PM_CanSetWeaponAimingAnim(void)
{
	if (!pm->ps->weaponTime)
	{
		return qtrue;
	}

	return qfalse;
}

qboolean BG_SabersOff(const playerState_t* ps)
{
	if (!ps->saberHolstered)
	{ // if the saber is not holstered, then it is on
		return qfalse;
	}
	if (ps->fd.saber_anim_levelBase == SS_DUAL
		|| ps->fd.saber_anim_levelBase == SS_STAFF)
	{// if the saber is dual or staff, then it is on
		if (ps->saberHolstered < 2)
		{
			return qfalse;
		}
	}
	return qtrue;
}

qboolean BG_KnockDownable(const playerState_t* ps)
{
	if (!ps)
	{
		//just for safety
		return qfalse;
	}

	if (ps->m_iVehicleNum)
	{
		//riding a vehicle, don't knock me down
		return qfalse;
	}

	if (ps->emplacedIndex)
	{
		//using emplaced gun or eweb, can't be knocked down
		return qfalse;
	}

	//ok, I guess?
	return qtrue;
}

//hacky assumption check, assume any client non-humanoid is a rocket trooper
static QINLINE qboolean PM_IsRocketTrooper(void)
{
	return qfalse;
}

// a battle droid (player / bot class or NPC) with a blaster rifle: as in SP (PM_TorsoAnimation / PM_Weapon, alt_fire ||
// CLASS_BATTLEDROID) it fires and aims from the hip, the rifle's alt-fire poses, never from the shoulder (DH 2026-11-08)
static qboolean PM_BattleDroidHipGun(const int weapon)
{
	if (weapon != WP_BLASTER)
	{
		return qfalse;
	}
	if (pm->ps->clientNum < MAX_CLIENTS)
	{
		return pm->ps->botclass == BCLASS_BATTLEDROID ? qtrue : qfalse;
	}
	return pm_entSelf && pm_entSelf->s.NPC_class == CLASS_BATTLEDROID ? qtrue : qfalse;
}

extern int PM_irand_timesync(int val1, int val2);

// The back flip of a jump backwards: SP picks one of the three by chance (PM_PickAnim), of those the set has. MP
// always took the first. (The same draw in the client's prediction as on the server.)
static int PM_BackFlipAnim(void)
{
	const int anim = BOTH_FLIP_BACK1 + PM_irand_timesync(0, 2);

	return pm->animations && pm->animations[anim].numFrames > 0 ? anim : BOTH_FLIP_BACK1;
}

// How long the legs stay in what they play at a landing. SP holds a landing for the length of its clip (BOTH_LAND1:
// 0.36 s, the side landings 0.15 s) unless a step ends it earlier (PM_Footsteps); Raven's MP cut every landing to
// TIMER_LAND, 130 ms, so the figure was upright again before it had bent its knees. Other anims keep TIMER_LAND.
static int PM_LandingHoldTime(void)
{
	const int anim = pm->ps->legsAnim;

	if (PM_LandingAnim(anim) && pm->animations && anim >= 0 && anim < MAX_ANIMATIONS && pm->animations[anim].numFrames > 1)
	{
		const int clipTime = (int)((pm->animations[anim].numFrames - 1) * fabs((float)pm->animations[anim].frameLerp));

		return clipTime > TIMER_LAND ? clipTime : TIMER_LAND;
	}
	return TIMER_LAND;
}

// The landing after a plain jump, as SP (PM_GetLandingAnim): by the jump the legs are in - a jump to the side lands
// with the landing of that side, a jump backwards with the backwards one; these three have no version of a set.
// Everything else lands with BOTH_LAND1 (SJE: the model's own set has its own clip under that name).
static int PM_PlainLandingAnim(void)
{
	switch (BG_UnstyleAnim(pm->ps->legsAnim))
	{
	case BOTH_JUMPLEFT1:
	case BOTH_INAIRLEFT1:
		return BOTH_LANDLEFT1;
	case BOTH_JUMPRIGHT1:
	case BOTH_INAIRRIGHT1:
		return BOTH_LANDRIGHT1;
	case BOTH_JUMPBACK1:
	case BOTH_INAIRBACK1:
		return BOTH_LANDBACK1;
	default:
		break;
	}
	if ((pm->ps->pm_flags & PMF_BACKWARDS_JUMP) != 0)
	{
		return BOTH_LANDBACK1;
	}
	return BOTH_LAND1;
}

// A weapon pose on the torso, the character's own version of it. Already in that one: nothing - the callers compare
// the torso anim with the plain pose, and setting it again would start it again every frame. (An anim the torso or
// the legs play already is passed on as it is: PM_GetWeaponReadyAnim gives the torso's own anim back while aiming.)
static void PM_StartGunTorsoPose(const int anim)
{
	if (pm->ps->torsoTimer == -1)
	{// (2026-12-17) a script's held torso anim (SET_ANIM_HOLDTIME -1) plays on, as in SP: its PM_TorsoAnimation sets
		// the weapon's ready / aim / rest poses with SETANIM_FLAG_NORMAL, which a hold blocks. Here they went past it in
		// every move, and the hold's watchdog (G_ScriptHeldAnimThink) put the script anim back after each NPC think -
		// restarted: an armed actor of an intro scene (demo's imperial at his console) stayed in its first frames.
		return;
	}
	if (anim == pm->ps->torsoAnim || anim == pm->ps->legsAnim)
	{
		PM_StartTorsoAnim(anim);
		return;
	}
	const int own = PM_OwnGunAnim(anim);

	if (own != anim && pm->ps->torsoAnim == own)
	{
		return;
	}
	PM_StartTorsoAnim(own);
}

static animNumber_t QINLINE PM_GetWeaponAimAnim(void)
{
	if (PM_BattleDroidHipGun(pm->ps->weapon))
	{
		return WeaponAltAimAnim[pm->ps->weapon];
	}
	if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{// Alternate weapon firing
		if (pm->ps->eFlags & EF3_DUAL_WEAPONS && (pm->ps->weapon == WP_BRYAR_PISTOL))
		{
			return WeaponAltAimAnim2[pm->ps->weapon];
		}
#ifdef _GAME
		// Skill-based dual pistols
		else if (g_entities[pm->ps->clientNum].client->skillLevel[SK_PISTOL] >= FORCE_LEVEL_3 &&
			(pm->ps->weapon == WP_BRYAR_PISTOL))
		{
			return WeaponAltAimAnim2[pm->ps->weapon];
		}
#endif
		else
		{
			return WeaponAltAimAnim[pm->ps->weapon];
		}
	}
	else
	{ // Normal weapon firing
		if (pm->ps->eFlags & EF3_DUAL_WEAPONS && (pm->ps->weapon == WP_BRYAR_PISTOL))
		{
			return WeaponAimAnim2[pm->ps->weapon];
		}
#ifdef _GAME
		// Skill-based dual pistols
		else if (g_entities[pm->ps->clientNum].client->skillLevel[SK_PISTOL] >= FORCE_LEVEL_3 &&
			(pm->ps->weapon == WP_BRYAR_PISTOL))
		{
			return WeaponAimAnim2[pm->ps->weapon];
		}
#endif
		else
		{
			return WeaponAimAnim[pm->ps->weapon];
		}
	}
}

// the swings of the noghri stick, the tusken staff and the tusken rifle's butt (as SP: one of the tusken staff
// attacks, with the whole body when standing)
static void PM_StartStickSwingAnim(const int anim)
{
	if (VectorCompare(pm->ps->velocity, vec3_origin) && pm->cmd.upmove >= 0)
	{
		PM_SetAnim(SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
	}
	else
	{
		PM_SetAnim(SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
	}
}

static qboolean PM_CanAimGun(void)
{
	switch (pm->ps->weapon)
	{
	case WP_BRYAR_PISTOL:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
		// (no WP_STUN_BATON: SJE SP's stun baton does not aim - Jace 2026-12-12; MD9 SP's does)
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_NOGHRI_STICK:
	case WP_TUSKEN_RIFLE:
	case WP_BRYAR_OLD:
		return qtrue;
	default:;
	}
	return qfalse;
}

// bots: after a shot the gun stays up (the weapon's aim pose) for BOT_GUN_AIM_HOLD msec, instead of the ready / idle
// pose between shots (their torso went up / down / up all through a fight). Jace 2026-10-29
#define BOT_GUN_AIM_HOLD	2500

// (Jace 2026-11-04) players too: after the last shot the gun stays up in the aim pose for PLAYER_GUN_AIM_HOLD msec
// instead of dropping to the ready / idle pose between shots (it jerked up and down all through a fight).
// lastShotTime is networked now (msg.cpp), so the client predicts the same hold as the server.
#define PLAYER_GUN_AIM_HOLD	2000

static qboolean PM_HoldsGunAim(void)
{
	const int since = pm->cmd.serverTime - pm->ps->lastShotTime;
	int hold = PLAYER_GUN_AIM_HOLD;

#ifdef _GAME
	if (pm->ps->clientNum < MAX_CLIENTS && g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT)
	{
		hold = BOT_GUN_AIM_HOLD;
	}
#endif

	if (pm->ps->clientNum < MAX_CLIENTS
		&& pm->ps->stats[STAT_HEALTH] > 0 && pm->ps->pm_type == PM_NORMAL
		&& PM_CanAimGun() && pm->ps->weapon != WP_NOGHRI_STICK && pm->ps->weapon != WP_TUSKEN_RIFLE
		&& pm->ps->weapon != WP_BRYAR_OLD && !(pm_entSelf && pm_entSelf->s.botclass == BCLASS_SBD)
		&& !(pm->ps->weapon == WP_DISRUPTOR && pm->ps->zoomMode == 1)
		&& !(pm->ps->PlayerEffectFlags & (1 << PEF_SPRINTING | 1 << PEF_WEAPONSPRINTING)) // sprinting lowers the gun
		&& pm->ps->lastShotTime > 0 && since >= 0 && since < hold)
	{
		return qtrue;
	}
	return qfalse;
}

static void PM_HandleGunnerAim(qboolean is_walking_and_blocking)
{
	// Only apply to gunner-type weapons
	if (PM_CanAimGun() == qfalse)
	{
		return;
	}

	if (is_walking_and_blocking)
	{// If the player is walking and blocking, we want to apply any aim adjustments
		if (PM_CanSetWeaponAimingAnim() == qtrue)
		{
			// Only when the torso is not in the aim pose yet (2026-12-12). PM_StartTorsoAnim of the anim the torso
			// already plays restarts it (BG_FlipPart), and this runs every move while aiming (PM_GetWeaponReadyAnim is
			// asked in the torso code's checks): the aim clip started again and again and its blend in never finished -
			// out of a sprint the upper body stayed half way between the walk and the aim until block was pressed again
			const int aim = PM_GetWeaponAimAnim();

			if (pm->ps->torsoAnim != aim)
			{
				PM_StartTorsoAnim(aim); // (a model's own version of it: PM_StartTorsoAnim does not restart that either)
			}
		}

		if (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
		{
			pm->ps->communicatingflags |= (1u << CF_AIMINGGUN);

#ifdef _GAME
			if (pm->ps->clientNum >= 0 && pm->ps->clientNum < MAX_CLIENTS)
			{
				g_entities[pm->ps->clientNum].client->IsAiming = qtrue;
			}
#endif
		}
	}
}

// ============================================================================
// PM_RemoveGunnerAimFlag
//
// Clears all gunner aim-related flags (CF_AIMINGGUN).
// This helper is called whenever gunner aiming should stop.
// ============================================================================
static void PM_RemoveGunnerAimFlag(qboolean removeFlag)
{
	// ----------------------------------------------------------------------
	// Safety: validate pm and pm->ps
	// ----------------------------------------------------------------------
	if (pm == NULL || pm->ps == NULL)
	{
		Com_Printf("PM_RemoveGunnerAimFlag ERROR: pm or pm->ps is NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Only remove sprint flags when explicitly requested
	// ----------------------------------------------------------------------
	if (removeFlag == qtrue)
	{
		// Check if any gunner aim flag is active
		if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
		{
			// Clear aiming gun flag
			pm->ps->communicatingflags &= ~(1 << CF_AIMINGGUN);
#ifdef _GAME
			g_entities[pm->ps->clientNum].client->IsAiming = qfalse;
#endif
		}
	}
}

// (Jace 2026-10-31) the aim flag - and with it the aiming camera (cg_view.c) - goes as soon as walk + block are let
// go or the weapon can't aim. Only the walking branch of PM_GetWeaponReadyAnim cleared it, so letting go of walk
// first (or that function not running this pmove) left the camera zoomed in over the shoulder
static void PM_CheckGunnerAimRelease(void)
{
	if (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
	{
		return;
	}
	if (!(pm->cmd.buttons & BUTTON_WALKING) || !(pm->cmd.buttons & BUTTON_BLOCK) || !PM_CanAimGun())
	{
		PM_RemoveGunnerAimFlag(qtrue);
	}
}

// ============================================================================
// PM_GetWeaponReadyAnim
//
// Returns the appropriate weapon "ready" animation based on movement state,
// dual-weapon status, and skill level. Also manages gunner aiming when
// walking and blocking.
// ============================================================================
static animNumber_t QINLINE PM_GetWeaponReadyAnim(void)
{
	// ----------------------------------------------------------------------
	// Precompute walking + blocking state
	// ----------------------------------------------------------------------
	const qboolean is_walking = (pm->cmd.buttons & BUTTON_WALKING) ? qtrue : qfalse;
	const qboolean is_blocking = (pm->cmd.buttons & BUTTON_BLOCK) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking =
		(is_walking == qtrue && is_blocking == qtrue) ? qtrue : qfalse;

	// ----------------------------------------------------------------------
	// Walking state
	// ----------------------------------------------------------------------
	if (is_walking == qtrue)
	{
		// Walking + blocking → handle gunner aim
		if (is_walking_and_blocking == qtrue)
		{
			PM_HandleGunnerAim(qtrue);
			// Return the current torso animation instead.
			return pm->ps->torsoAnim;
		}

		// Walking but NOT blocking
		// Dual-weapon ready anims first
		if ((pm->ps->eFlags & EF3_DUAL_WEAPONS) &&
			(pm->ps->weapon == WP_BRYAR_PISTOL))
		{
			if ((pm->ps->communicatingflags & (1u << CF_AIMINGGUN)) != 0)
			{
				PM_RemoveGunnerAimFlag(qtrue);
			}

			return WeaponReadyAnim2[pm->ps->weapon];
		}

#ifdef _GAME
		// Skill-based dual pistols (server-side only)
		if (g_entities[pm->ps->clientNum].client->skillLevel[SK_PISTOL] >= FORCE_LEVEL_3 &&
			(pm->ps->weapon == WP_BRYAR_PISTOL))
		{
			if ((pm->ps->communicatingflags & (1u << CF_AIMINGGUN)) != 0)
			{
				PM_RemoveGunnerAimFlag(qtrue);
			}

			return WeaponReadyAnim2[pm->ps->weapon];
		}
#endif

		// Default walking ready anim
		if ((pm->ps->communicatingflags & (1u << CF_AIMINGGUN)) != 0)
		{
			PM_RemoveGunnerAimFlag(qtrue);
		}

		return WeaponReadyAnim[pm->ps->weapon];
	}

	// ----------------------------------------------------------------------
	// Not walking → idle weapon anim
	// ----------------------------------------------------------------------
	return WeaponIdleAnim[pm->ps->weapon];
}

int PM_ReadyPoseForSaberAnimLevelBOT(void);
int PM_ModelSaberAnim(const int anim); // SJE 2026-12-03: Yoda (game/bg_modelanims.h)

int PM_ReadyPoseForSaberAnimLevel(void)
{
	int anim = BOTH_STAND2;
	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	if (!pm->ps->saberEntityNum)
	{
		//lost it
		return BOTH_STAND1;
	}

	if (BG_SabersOff(pm->ps))
	{
		return BOTH_STAND1;
	}

	if (PM_BoltBlockingAnim(pm->ps->torsoAnim)
		|| PM_SaberInBounce(pm->ps->saberMove))
	{
		//
	}
	else
	{
		if (saber1
			&& saber1->readyAnim != -1)
		{
			return saber1->readyAnim;
		}

		if (saber2
			&& saber2->readyAnim != -1)
		{
			return saber2->readyAnim;
		}

		if (saber1
			&& saber2
			&& !pm->ps->saberHolstered)
		{
			//dual sabers, both on
			return BOTH_SABERDUAL_STANCE;
		}
		switch (pm->ps->fd.saberAnimLevel)
		{
		case SS_DUAL:
			anim = BOTH_SABERDUAL_STANCE;
			break;
		case SS_STAFF:
			anim = BOTH_SABERSTAFF_STANCE;
			break;
		case SS_TAVION:
			anim = BOTH_SABERTAVION_STANCE;
			break;
		case SS_FAST:
			anim = BOTH_SABERFAST_STANCE;
			break;
		case SS_STRONG:
			anim = BOTH_SABERSLOW_STANCE;
			break;
		case SS_DESANN:
			anim = BOTH_SABERDESANN_STANCE;
			break;
		case SS_NONE:
		case SS_MEDIUM:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
		default:
			anim = BOTH_STAND2;
			break;
		}
	}
	return PM_ModelSaberAnim(anim); // SJE 2026-12-03: Yoda's ready stance, as SP
}

// SJE 2026-12-02: the torso's walk pose is the legs' saber walk of this model (Kyle: BOTH_WALK1_KYLE, Luke: BOTH_WALK1_LUKE, Cal: BOTH_WALK1_CAL), as SP where
// the torso follows the legs (PM_Footsteps)
static int PM_ModelSaberWalkAnim(const int anim);
static int PM_ModelMoveAnim(const int anim); // SJE 2026-12-03: Yoda (game/bg_modelanims.h)
int PM_ModelSaberAnim(const int anim);

int PM_IdlePoseForsaber_anim_level(void)
{
	int anim = BOTH_STAND2;

	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse; //Holding Block and attack Buttons

	if (!pm->ps->saberEntityNum)
	{
		//lost it
		return BOTH_STAND1;
	}

	if (BG_SabersOff(pm->ps))
	{
		return BOTH_STAND1;
	}

	if (pm->ps->fd.blockPoints <= BLOCKPOINTS_FAIL)
	{
		return BOTH_STAND1;
	}

#ifdef _GAME
	if ((g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT) || (pm_entSelf->s.eType == ET_NPC))
	{
		anim = PM_ReadyPoseForSaberAnimLevelBOT();
	}
#endif
	if (PM_BoltBlockingAnim(pm->ps->torsoAnim)
		|| PM_SaberInBounce(pm->ps->saberMove))
	{
		//
	}
	else
	{
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			anim = PM_ReadyPoseForsaber_anim_levelDucked();
		}
		else
		{
			if (pm->cmd.buttons & BUTTON_WALKING &&
				PM_SaberWalkAnim(pm->ps->legsAnim) &&
				!is_holding_block_button &&
				pm->cmd.forwardmove > 0 ||
				pm->cmd.rightmove > 0 ||
				pm->cmd.rightmove < 0)
			{
				if (pm->ps->fd.saberAnimLevel == SS_DUAL)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_STAFF)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_TAVION)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if ((pm->ps->fd.saberAnimLevel == SS_DESANN || pm->ps->fd.saberAnimLevel == SS_BLASTER)) // SS_BLASTER (2026-10-14)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_STRONG)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_MEDIUM)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_FAST)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				return PM_ModelSaberWalkAnim(BOTH_WALK1);
			}
			if (pm->cmd.buttons & BUTTON_WALKING &&
				PM_SaberWalkAnim(pm->ps->legsAnim) &&
				!is_holding_block_button &&
				pm->cmd.forwardmove > 0)
			{
				if (pm->ps->fd.saberAnimLevel == SS_DUAL)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_STAFF)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_TAVION)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if ((pm->ps->fd.saberAnimLevel == SS_DESANN || pm->ps->fd.saberAnimLevel == SS_BLASTER)) // SS_BLASTER (2026-10-14)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_STRONG)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_MEDIUM)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_FAST)
				{
					return PM_ModelSaberWalkAnim(BOTH_WALK1);
				}
				return PM_ModelSaberWalkAnim(BOTH_WALK1);
			}
			if (pm->cmd.buttons & BUTTON_WALKING &&
				PM_SaberWalkAnim(pm->ps->legsAnim) &&
				!is_holding_block_button &&
				pm->cmd.forwardmove < 0 ||
				pm->cmd.rightmove > 0 ||
				pm->cmd.rightmove < 0)
			{
				if (pm->ps->fd.saberAnimLevel == SS_DUAL)
				{
					return PM_ModelMoveAnim(BOTH_WALKBACK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_STAFF)
				{
					return PM_ModelMoveAnim(BOTH_WALKBACK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_TAVION)
				{
					return PM_ModelMoveAnim(BOTH_WALKBACK1);
				}
				if ((pm->ps->fd.saberAnimLevel == SS_DESANN || pm->ps->fd.saberAnimLevel == SS_BLASTER)) // SS_BLASTER (2026-10-14)
				{
					return PM_ModelMoveAnim(BOTH_WALKBACK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_STRONG)
				{
					return PM_ModelMoveAnim(BOTH_WALKBACK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_MEDIUM)
				{
					return PM_ModelMoveAnim(BOTH_WALKBACK1);
				}
				if (pm->ps->fd.saberAnimLevel == SS_FAST)
				{
					return PM_ModelMoveAnim(BOTH_WALKBACK1);
				}
				return PM_ModelMoveAnim(BOTH_WALKBACK1);
			}

			switch (pm->ps->fd.saberAnimLevel)
			{
			case SS_DUAL:
				if (pm->ps->fd.blockPoints < BLOCKPOINTS_FULL)
				{
					anim = BOTH_SABERDUAL_STANCE_ALT;
				}
				else
				{
					//simple saber attack
					if (is_holding_block_button)
					{
						if (saber1 && saber1->type == SABER_DUAL_GRIE)
						{
							return BOTH_SABERDUAL_STANCE_GRIEVOUS;
						}
						if (saber1 && saber1->type == SABER_DUAL_GRIE4)
						{
							anim = BOTH_SABERDUAL_STANCE_GRIEVOUS;
						}
						else
						{
							if (is_holding_block_button_and_attack)
							{
								anim = BOTH_SABERDUAL_STANCE_ALT;
							}
							else
							{
								anim = BOTH_SABERDUAL_STANCE;
							}
						}
					}
					else
					{
						anim = BOTH_SABERDUAL_STANCE_IDLE;
					}
				}
				break;
			case SS_STAFF:
				if (pm->ps->fd.blockPoints < BLOCKPOINTS_FULL)
				{
					anim = BOTH_SABERSTAFF_STANCE_ALT;
				}
				else
				{
					if (is_holding_block_button)
					{
						if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND
							|| saber1->type == SABER_SINGLE_ASBACKHAND)) //saber backhand
						{
							anim = BOTH_SABERBACKHAND_STANCE;
						}
						else
						{
							if (is_holding_block_button_and_attack)
							{
								anim = BOTH_SABERSTAFF_STANCE_ALT;
							}
							else
							{
								anim = BOTH_SABERSTAFF_STANCE;
							}
						}
					}
					else
					{
						anim = BOTH_SABERSTAFF_STANCE_IDLE;
					}
				}
				break;
			case SS_FAST:
				if (is_holding_block_button)
				{
					if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU) // MD->SJE parity (2026-10-13): MD's Dooku class stands as Dooku's saber does
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_YODA) //yoda
					{
						anim = BOTH_SABERYODA_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN) //saber obi
					{
						anim = BOTH_SABEROBI_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_REY) //saber ray
					{
						anim = BOTH_SABER_REY_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_DOOKU) //dooku
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN)) //saber kylo
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_WINDU) //saber windu
					{
						anim = BOTH_SABEREADY_STANCE;
					}
					else
					{
						if (is_holding_block_button_and_attack)
						{
							anim = BOTH_SABEREADY_STANCE;
						}
						else
						{
							anim = BOTH_SABERFAST_STANCE;
						}
					}
				}
				else
				{
					if (pm->ps->fd.blockPoints < BLOCKPOINTS_FULL)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else
					{
						anim = BOTH_STAND1;
					}
				}
				break;
			case SS_MEDIUM:
			case SS_BLASTER: // SS_BLASTER (2026-10-14)
				if (is_holding_block_button)
				{
					if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_YODA) //yoda
					{
						anim = BOTH_SABERYODA_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN) //saber obi
					{
						anim = BOTH_SABEROBI_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_REY) //saber ray
					{
						anim = BOTH_SABER_REY_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_DOOKU) //dooku
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN)) //saber kylo
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_WINDU) //saber windu
					{
						anim = BOTH_SABEREADY_STANCE;
					}
					else
					{
						if (is_holding_block_button_and_attack)
						{
							anim = BOTH_SABEREADY_STANCE;
						}
						else
						{
							anim = BOTH_STAND2;
						}
					}
				}
				else
				{
					if (pm->ps->fd.blockPoints < BLOCKPOINTS_FULL)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else
					{
						anim = BOTH_STAND1;
					}
				}
				break;
			case SS_STRONG:
				if (is_holding_block_button)
				{
					if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_YODA) //yoda
					{
						anim = BOTH_SABERYODA_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN) //saber obi
					{
						anim = BOTH_SABEROBI_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_REY) //saber ray
					{
						anim = BOTH_SABER_REY_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_DOOKU) //dooku
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN)) //saber kylo
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_WINDU) //saber windu
					{
						anim = BOTH_SABEREADY_STANCE;
					}
					else
					{
						if (is_holding_block_button_and_attack)
						{
							anim = BOTH_SABEREADY_STANCE;
						}
						else
						{
							anim = BOTH_SABERSLOW_STANCE;
						}
					}
				}
				else
				{
					if (pm->ps->fd.blockPoints < BLOCKPOINTS_FULL)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else
					{
						anim = BOTH_STAND1;
					}
				}
				break;
			case SS_TAVION:
				if (is_holding_block_button)
				{
					if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_YODA) //yoda
					{
						anim = BOTH_SABERYODA_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN) //saber obi
					{
						anim = BOTH_SABEROBI_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_REY) //saber ray
					{
						anim = BOTH_SABER_REY_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_DOOKU) //dooku
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN)) //saber kylo
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_WINDU) //saber windu
					{
						anim = BOTH_SABEREADY_STANCE;
					}
					else
					{
						if (is_holding_block_button_and_attack)
						{
							anim = BOTH_SABEREADY_STANCE;
						}
						else
						{
							anim = BOTH_SABERTAVION_STANCE;
						}
					}
				}
				else
				{
					if (pm->ps->fd.blockPoints < BLOCKPOINTS_FULL)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else
					{
						anim = BOTH_STAND1;
					}
				}
				break;
			case SS_DESANN:
				if (is_holding_block_button)
				{
					if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_YODA) //yoda
					{
						anim = BOTH_SABERYODA_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN) //saber obi
					{
						anim = BOTH_SABEROBI_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_REY) //saber ray
					{
						anim = BOTH_SABER_REY_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_DOOKU) //dooku
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN)) //saber kylo
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_WINDU) //saber windu
					{
						anim = BOTH_SABEREADY_STANCE;
					}
					else
					{
						if (is_holding_block_button_and_attack)
						{
							anim = BOTH_SABEREADY_STANCE;
						}
						else
						{
							anim = BOTH_SABERDESANN_STANCE;
						}
					}
				}
				else
				{
					if (pm->ps->fd.blockPoints < BLOCKPOINTS_FULL)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else
					{
						anim = BOTH_STAND1;
					}
				}
				break;
			case SS_NONE:
			default:
				if (is_holding_block_button)
				{
					if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_YODA) //yoda
					{
						anim = BOTH_SABERYODA_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN) //saber obi
					{
						anim = BOTH_SABEROBI_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_REY) //saber ray
					{
						anim = BOTH_SABER_REY_STANCE;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_DOOKU) //dooku
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN)) //saber kylo
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else if (saber1 && saber1->type == SABER_SINGLE_WINDU) //saber windu
					{
						anim = BOTH_SABEREADY_STANCE;
					}
					else
					{
						if (is_holding_block_button_and_attack)
						{
							anim = BOTH_SABEREADY_STANCE;
						}
						else
						{
							anim = BOTH_STAND2;
						}
					}
				}
				else
				{
					if (pm->ps->fd.blockPoints < BLOCKPOINTS_FULL)
					{
						anim = BOTH_SABERSTANCE_STANCE_ALT;
					}
					else
					{
						anim = BOTH_STAND1;
					}
				}
				break;
			}
		}
	}
	return PM_ModelSaberAnim(anim); // SJE 2026-12-03: Yoda's ready stance, as SP
}

static qboolean PM_EnemyInFrontCloseRange(void)
{
#ifdef _GAME
	// safety checks
	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	int selfNum = pm->ps->clientNum;
	if (selfNum < 0 || selfNum >= MAX_GENTITIES)
	{
		return qfalse;
	}

	gentity_t* self = &g_entities[selfNum];
	if (!self || !self->client)
	{
		return qfalse;
	}

	vec3_t start = { 0 };
	VectorCopy(pm->ps->origin, start);
	start[2] += 24.0f; // eye height

	const float range = 350.0f;    // close range
	const float arcDegrees = 45.0f; // arc to each side

	vec3_t baseAngles = { 0 };
	baseAngles[0] = pm->ps->viewangles[PITCH];
	baseAngles[1] = pm->ps->viewangles[YAW];
	baseAngles[2] = pm->ps->viewangles[ROLL];

	float yawOffsets[3] = { 0.0f, -arcDegrees, arcDegrees };

	for (int i = 0; i < 3; i++)
	{
		vec3_t testAngles = { 0 };
		VectorCopy(baseAngles, testAngles);
		testAngles[YAW] += yawOffsets[i];

		vec3_t forward = { 0 }, end = { 0 };
		AngleVectors(testAngles, forward, NULL, NULL);
		VectorMA(start, range, forward, end);

		trace_t tr = { 0 };
		// use the player's entity number as the passEntity parameter
		pm->trace(&tr, start, vec3_origin, vec3_origin, end, selfNum, MASK_SHOT);

		if (tr.fraction < 1.0f && tr.entityNum >= 0 && tr.entityNum < MAX_GENTITIES)
		{
			gentity_t* hit = &g_entities[tr.entityNum];
			if (!hit)
			{
				continue;
			}

			// must be a client and alive
			if (!hit->client || hit->health <= 0)
			{
				continue;
			}

			// must be an enemy
			if (hit->client->playerTeam != self->client->playerTeam)
			{
				return qtrue;
			}
		}
	}
#endif

	return qfalse;
}

int PM_ReadyPoseForSaberAnimLevelBOT(void)
{
	int anim = BOTH_STAND2;

	qboolean enemyInFront = PM_EnemyInFrontCloseRange();
	const qboolean enemy_far = (enemyInFront == qfalse) ? qtrue : qfalse; // 3.5 meters = 350 units

	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	if (!pm->ps->saberEntityNum)
	{
		//lost it
		return BOTH_STAND1;
	}

	if (BG_SabersOff(pm->ps))
	{
		return BOTH_STAND1;
	}

	if (saber1
		&& saber1->readyAnim != -1)
	{
		return saber1->readyAnim;
	}

	if (saber2
		&& saber2->readyAnim != -1)
	{
		return saber2->readyAnim;
	}

	if (saber1
		&& saber2
		&& !pm->ps->saberHolstered)
	{
		//dual sabers, both on
		if (saber1 && saber1->type == SABER_DUAL_GRIE)
		{
			return BOTH_SABERDUAL_STANCE_GRIEVOUS;
		}
		if (saber1 && saber1->type == SABER_DUAL_GRIE4)
		{
			return BOTH_SABERDUAL_STANCE_GRIEVOUS;
		}
		return BOTH_SABERDUAL_STANCE;
	}

	switch (pm->ps->fd.saberAnimLevel)
	{
	case SS_DUAL:
		anim = BOTH_SABERDUAL_STANCE;
		break;
	case SS_STAFF:
	case SS_BLASTER: // SS_BLASTER (2026-10-14)
		anim = BOTH_SABERSTAFF_STANCE;
		break;
	case SS_FAST:
		if (enemy_far == qtrue)
		{
			if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU) // MD->SJE parity (2026-10-13): MD's Dooku class stands as Dooku's saber does
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_YODA && (enemy_far == qtrue))
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND ||
				saber1->type == SABER_SINGLE_ASBACKHAND) && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_DOOKU && (enemy_far == qtrue))
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN) && (enemy_far == qtrue)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN && (enemy_far == qtrue)) //saber obi
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_REY && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABER_REY_STANCE;
			}
			else
			{
				anim = BOTH_SABERSTANCE_STANCE;
			}
		}
		else
		{
			anim = BOTH_SABERFAST_STANCE;
		}
		break;
	case SS_TAVION:

		if (enemy_far == qtrue)
		{
			if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_YODA && (enemy_far == qtrue))
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND ||
				saber1->type == SABER_SINGLE_ASBACKHAND) && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_DOOKU && (enemy_far == qtrue))
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN) && (enemy_far == qtrue)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN && (enemy_far == qtrue)) //saber obi
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_REY && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABER_REY_STANCE;
			}
			else
			{
				anim = BOTH_SABERSTANCE_STANCE;
			}
		}
		else
		{
			anim = BOTH_SABERTAVION_STANCE;
		}
		break;
	case SS_STRONG:
		if (enemy_far == qtrue)
		{
			if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_YODA && (enemy_far == qtrue))
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND ||
				saber1->type == SABER_SINGLE_ASBACKHAND) && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_DOOKU && (enemy_far == qtrue))
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN) && (enemy_far == qtrue)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN && (enemy_far == qtrue)) //saber obi
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_REY && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABER_REY_STANCE;
			}
			else
			{
				anim = BOTH_SABERSTANCE_STANCE;
			}
		}
		else
		{
			anim = BOTH_SABERSLOW_STANCE;
		}
		break;
	case SS_DESANN:
		if (enemy_far == qtrue)
		{
			if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_YODA && (enemy_far == qtrue))
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND ||
				saber1->type == SABER_SINGLE_ASBACKHAND) && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_DOOKU && (enemy_far == qtrue))
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN) && (enemy_far == qtrue)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN && (enemy_far == qtrue)) //saber obi
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_REY && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABER_REY_STANCE;
			}
			else
			{
				anim = BOTH_SABERSTANCE_STANCE;
			}
		}
		else
		{
			anim = BOTH_SABERDESANN_STANCE;
		}
		break;
	case SS_MEDIUM:
		if (enemy_far == qtrue)
		{
			if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_YODA && (enemy_far == qtrue))
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND ||
				saber1->type == SABER_SINGLE_ASBACKHAND) && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_DOOKU && (enemy_far == qtrue))
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN) && (enemy_far == qtrue)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN && (enemy_far == qtrue)) //saber obi
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_REY && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABER_REY_STANCE;
			}
			else
			{
				anim = BOTH_SABERSTANCE_STANCE;
			}
		}
		else
		{
			anim = BOTH_SABERSTANCE_STANCE;
		}
		break;
	case SS_NONE:
	default:
		if (enemy_far == qtrue)
		{
			if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_YODA && (enemy_far == qtrue))
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND ||
				saber1->type == SABER_SINGLE_ASBACKHAND) && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_DOOKU && (enemy_far == qtrue))
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && (saber1->type == SABER_UNSTABLE || saber1->type == SABER_SINGLE_KYLO_REN) && (enemy_far == qtrue)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_OBIWAN && (enemy_far == qtrue)) //saber obi
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (saber1 && saber1->type == SABER_SINGLE_REY && (enemy_far == qtrue)) //saber backhand
			{
				anim = BOTH_SABER_REY_STANCE;
			}
			else
			{
				anim = BOTH_SABERSTANCE_STANCE;
			}
		}
		else
		{
			anim = BOTH_SABERSTANCE_STANCE;
		}

		break;
	}
	return PM_ModelSaberAnim(anim); // SJE 2026-12-03: Yoda's ready stance, as SP
}

int PM_ReadyPoseForsaber_anim_levelDucked(void)
{
	int anim = 0;

	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	if (!pm->ps->saberEntityNum)
	{
		//lost it
		return BOTH_STAND1;
	}

	if (BG_SabersOff(pm->ps))
	{
		return BOTH_STAND1;
	}

	if (saber1
		&& saber1->readyAnim != -1)
	{
		return saber1->readyAnim;
	}

	if (saber2
		&& saber2->readyAnim != -1)
	{
		return saber2->readyAnim;
	}

	if (saber1
		&& saber2
		&& !pm->ps->saberHolstered)
	{
		//dual sabers, both on
		if (saber1 && saber1->type == SABER_DUAL_GRIE)
		{
			return BOTH_SABERDUAL_STANCE_GRIEVOUS;
		}
		if (saber1 && saber1->type == SABER_DUAL_GRIE4)
		{
			return BOTH_SABERDUAL_STANCE_GRIEVOUS;
		}
		return BOTH_SABERDUALCROUCH;
	}

	switch (pm->ps->fd.saberAnimLevel)
	{
	case SS_DUAL:
	case SS_BLASTER: // SS_BLASTER (2026-10-14)
		anim = BOTH_SABERDUALCROUCH;
		break;
	case SS_STAFF:
		anim = BOTH_SABERSTAFFCROUCH;
		break;
	case SS_FAST:
		anim = BOTH_SABERSINGLECROUCH;
		break;
	case SS_TAVION:
		anim = BOTH_SABERSINGLECROUCH;
		break;
	case SS_STRONG:
		anim = BOTH_SABERSINGLECROUCH;
		break;
	case SS_MEDIUM:
		anim = BOTH_SABERSINGLECROUCH;
		break;
	case SS_DESANN:
		anim = BOTH_SABERSINGLECROUCH;
		break;
	case SS_NONE:
	default:
		anim = BOTH_SABERSINGLECROUCH;
		break;
	}
	return anim;
}

int PM_BlockingPoseForsaber_anim_levelSingle(void)
{
	int anim = PM_ReadyPoseForSaberAnimLevel();

	const qboolean is_holding_block_button_and_attack = pm->ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK ? qtrue : qfalse;//Active Blocking

	const signed char forwardmove = pm->cmd.forwardmove;
	const signed char rightmove = pm->cmd.rightmove;

	if (pm->ps->fd.blockPoints < BLOCKPOINTS_DANGER)
	{// too tired to block: the ready pose (this returned 0 = BOTH_1CRUFTFORGIL, a real anim in the animation set)
		return anim;
	}

	if (PM_InKnockDown(pm->ps) || PM_InSlapDown(pm->ps) || PM_InRoll(pm->ps))
	{// leave the torso as it is
		return pm->ps->torsoAnim;
	}

	if (PM_BoltBlockingAnim(pm->ps->torsoAnim)
		|| PM_SaberInBounce(pm->ps->saberMove))
	{
		//
	}
	else
	{
#ifdef _GAME
		if ((g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT) || (pm_entSelf->s.eType == ET_NPC))
		{
			anim = PM_ReadyPoseForSaberAnimLevelBOT();
		}
		else if (pm->cmd.upmove <= 0)
#endif
		{
			if (forwardmove < 0)
			{
				//walking backwards
				if (rightmove < 0)
				{
					//back left
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P1_S1_TL;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else if (rightmove > 0)
				{
					//Back right
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P1_S1_TR;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else
				{
					//straight back
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P1_S1_T_;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
			}
			else if (forwardmove > 0)
			{
				//walking forwards
				if (rightmove < 0)
				{
					//forwards left
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P1_S1_BL;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else if (rightmove > 0)
				{
					//forwards right
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P1_S1_BR;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else
				{
					//Top Block
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P1_S1_T_;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
			}
			else
			{
				//STANDING STILL
				if (rightmove < 0)
				{
					//left block
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P1_S1_TL;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else if (rightmove > 0)
				{
					//right block
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P1_S1_TR;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else
				{
					if (is_holding_block_button_and_attack)
					{
						if (pm->cmd.buttons & BUTTON_WALKING)
						{
							anim = BOTH_P1_S1_T_;
						}
						else
						{
							anim = BOTH_SABEREADY_STANCE;
						}
					}

					else
					{
						if (pm->ps->pm_flags & PMF_DUCKED)
						{
							anim = PM_ReadyPoseForsaber_anim_levelDucked();
						}
						else
						{
							anim = PM_ReadyPoseForSaberAnimLevel();
						}
					}
				}
			}
		}
	}
	return anim;
}

int PM_BlockingPoseForsaber_anim_levelDual(void)
{
	//Sets your saber block position based on your current movement commands.
	int anim = PM_ReadyPoseForSaberAnimLevel();
	const qboolean is_holding_block_button_and_attack = pm->ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK ? qtrue : qfalse;
	//Active Blocking

	const signed char forwardmove = pm->cmd.forwardmove;
	const signed char rightmove = pm->cmd.rightmove;

	if (pm->ps->fd.blockPoints < BLOCKPOINTS_DANGER)
	{// too tired to block: the ready pose (this returned 0 = BOTH_1CRUFTFORGIL, a real anim in the animation set)
		return anim;
	}

	if (PM_InKnockDown(pm->ps) || PM_InSlapDown(pm->ps) || PM_InRoll(pm->ps))
	{// leave the torso as it is
		return pm->ps->torsoAnim;
	}

	if (PM_BoltBlockingAnim(pm->ps->torsoAnim)
		|| PM_SaberInBounce(pm->ps->saberMove))
	{
		//
	}
	else if (pm->ps->fd.saberAnimLevel != SS_DUAL) // SJE: was "!level == SS_DUAL" (always false)
	{
		anim = PM_BlockingPoseForsaber_anim_levelSingle();
	}
	else
	{
#ifdef _GAME
		if ((g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT) || (pm_entSelf->s.eType == ET_NPC))
		{
			anim = PM_ReadyPoseForSaberAnimLevelBOT();
		}
		else if (pm->cmd.upmove <= 0)
#endif
		{
			if (forwardmove < 0)
			{
				//walking backwards
				if (rightmove < 0)
				{
					//back left
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P6_S6_TL;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else if (rightmove > 0)
				{
					//Back right
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P6_S6_TR;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else
				{
					//straight back
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P6_S6_T_;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
			}
			else if (forwardmove > 0)
			{
				//walking forwards
				if (rightmove < 0)
				{
					//forwards left
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P6_S6_BL;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else if (rightmove > 0)
				{
					//forwards right
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P6_S6_BR;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else
				{
					//Top Block
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P6_S6_T_;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
			}
			else
			{
				//STANDING STILL
				if (rightmove < 0)
				{
					//left block
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P6_S6_TL;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else if (rightmove > 0)
				{
					//right block
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P6_S6_TR;
					}
					else
					{
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
				else
				{
					if (is_holding_block_button_and_attack)
					{
						if (pm->cmd.buttons & BUTTON_WALKING)
						{
							anim = BOTH_P6_S6_T_;
						}
						else
						{
							anim = BOTH_SABERDUAL_STANCE_ALT;
						}
					}
					else
					{
						if (pm->ps->pm_flags & PMF_DUCKED)
						{
							anim = PM_ReadyPoseForsaber_anim_levelDucked();
						}
						else
						{
							anim = PM_ReadyPoseForSaberAnimLevel();
						}
					}
				}
			}
		}
	}
	return anim;
}

int PM_BlockingPoseForsaber_anim_levelStaff(void)
{
	//Sets your saber block position based on your current movement commands.
	int anim = PM_ReadyPoseForSaberAnimLevel();
	const qboolean is_holding_block_button_and_attack = pm->ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK ? qtrue : qfalse;
	//Active Blocking

	const signed char forwardmove = pm->cmd.forwardmove;
	const signed char rightmove = pm->cmd.rightmove;

	if (pm->ps->fd.blockPoints < BLOCKPOINTS_DANGER)
	{// too tired to block: the ready pose (this returned 0 = BOTH_1CRUFTFORGIL, a real anim in the animation set)
		return anim;
	}

	if (PM_InKnockDown(pm->ps) || PM_InSlapDown(pm->ps) || PM_InRoll(pm->ps))
	{// leave the torso as it is
		return pm->ps->torsoAnim;
	}

	if (PM_BoltBlockingAnim(pm->ps->torsoAnim)
		|| PM_SaberInBounce(pm->ps->saberMove))
	{
		//
	}
	else if (pm->ps->fd.saberAnimLevel != SS_STAFF) // SJE: was "!level == SS_STAFF" (always false)
	{
		anim = PM_BlockingPoseForsaber_anim_levelSingle();
	}
	else
	{
#ifdef _GAME
		if ((g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT) || (pm_entSelf->s.eType == ET_NPC))
		{
			anim = PM_ReadyPoseForSaberAnimLevelBOT();
		}
		else if (pm->cmd.upmove <= 0)
#endif
		{
			if (forwardmove < 0)
			{
				//walking backwards
				if (rightmove < 0)
				{
					//back left
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P7_S7_TL;
					}
					else
					{
						anim = BOTH_SABERSTAFF_STANCE;
					}
				}
				else if (rightmove > 0)
				{
					//Back right
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P7_S7_TR;
					}
					else
					{
						anim = BOTH_SABERSTAFF_STANCE;
					}
				}
				else
				{
					//straight back
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P7_S7_T_;
					}
					else
					{
						anim = BOTH_SABERSTAFF_STANCE;
					}
				}
			}
			else if (forwardmove > 0)
			{
				//walking forwards
				if (rightmove < 0)
				{
					//forwards left
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P7_S7_BL;
					}
					else
					{
						anim = BOTH_SABERSTAFF_STANCE;
					}
				}
				else if (rightmove > 0)
				{
					//forwards right
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P7_S7_BR;
					}
					else
					{
						anim = BOTH_SABERSTAFF_STANCE;
					}
				}
				else
				{
					//Top Block
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P7_S7_T_;
					}
					else
					{
						anim = BOTH_SABERSTAFF_STANCE;
					}
				}
			}
			else
			{
				//STANDING STILL
				if (rightmove < 0)
				{
					//left block
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P7_S7_TL;
					}
					else
					{
						anim = BOTH_SABERSTAFF_STANCE;
					}
				}
				else if (rightmove > 0)
				{
					//right block
					if (is_holding_block_button_and_attack)
					{
						anim = BOTH_P7_S7_TR;
					}
					else
					{
						anim = BOTH_SABERSTAFF_STANCE;
					}
				}
				else
				{
					if (is_holding_block_button_and_attack)
					{
						if (pm->cmd.buttons & BUTTON_WALKING)
						{
							anim = BOTH_P7_S7_T_;
						}
						else
						{
							anim = BOTH_SABERSTAFF_STANCE_ALT;
						}
					}
					else
					{
						if (pm->ps->pm_flags & PMF_DUCKED)
						{
							anim = PM_ReadyPoseForsaber_anim_levelDucked();
						}
						else
						{
							anim = BOTH_SABERSTAFF_STANCE;
						}
					}
				}
			}
		}
	}
	return anim;
}

static qboolean PM_DoSlowFall(void)
{
	if ((pm->ps->legsAnim == BOTH_WALL_RUN_RIGHT || pm->ps->legsAnim == BOTH_WALL_RUN_LEFT) && pm->ps->legsTimer > 500)
	{
		return qtrue;
	}

	return qfalse;
}

//begin vehicle functions crudely ported from sp -rww
/*
====================================================================
void pitch_roll_for_slope (edict_t *forwhom, vec3_t *slope, vec3_t storeAngles )

MG

This will adjust the pitch and roll of a monster to match
a given slope - if a non-'0 0 0' slope is passed, it will
use that value, otherwise it will use the ground underneath
the monster.  If it doesn't find a surface, it does nothinh\g
and returns.
====================================================================
*/

static void PM_pitch_roll_for_slope(const bgEntity_t* forwhom, vec3_t pass_slope, vec3_t storeAngles)
{
	vec3_t slope = { 0 };
	vec3_t nvf = { 0 }, ovf = { 0 }, ovr = { 0 }, new_angles = { 0, 0, 0 };

	//if we don't have a slope, get one
	if (!pass_slope || VectorCompare(vec3_origin, pass_slope))
	{
		vec3_t endspot = { 0 };
		vec3_t startspot = { 0 };
		trace_t trace = { 0 };

		VectorCopy(pm->ps->origin, startspot);
		startspot[2] += pm->mins[2] + 4;
		VectorCopy(startspot, endspot);
		endspot[2] -= 300;
		pm->trace(&trace, pm->ps->origin, vec3_origin, vec3_origin, endspot, forwhom->s.number, MASK_SOLID);

		if (trace.fraction >= 1.0)
			return;

		if (VectorCompare(vec3_origin, trace.plane.normal))
			return;

		VectorCopy(trace.plane.normal, slope);
	}
	else
	{
		VectorCopy(pass_slope, slope);
	}

	if (forwhom->s.NPC_class == CLASS_VEHICLE)
	{
		//special code for vehicles
		const Vehicle_t* p_veh = forwhom->m_pVehicle;
		vec3_t temp_angles = { 0 };

		temp_angles[PITCH] = temp_angles[ROLL] = 0;
		temp_angles[YAW] = p_veh->m_vOrientation[YAW];
		AngleVectors(temp_angles, ovf, ovr, NULL);
	}
	else
	{
		AngleVectors(pm->ps->viewangles, ovf, ovr, NULL);
	}

	vectoangles(slope, new_angles);
	const float pitch = new_angles[PITCH] + 90;
	new_angles[ROLL] = new_angles[PITCH] = 0;

	AngleVectors(new_angles, nvf, NULL, NULL);

	float mod = DotProduct(nvf, ovr);

	if (mod < 0)
		mod = -1;
	else
		mod = 1;

	const float dot = DotProduct(nvf, ovf);

	if (storeAngles)
	{
		storeAngles[PITCH] = dot * pitch;
		storeAngles[ROLL] = (1 - Q_fabs(dot)) * pitch * mod;
	}
	else
	{
		pm->ps->viewangles[PITCH] = dot * pitch;
		pm->ps->viewangles[ROLL] = (1 - Q_fabs(dot)) * pitch * mod;
		const float oldmins2 = pm->mins[2];
		pm->mins[2] = -24 + 12 * fabs(pm->ps->viewangles[PITCH]) / 180.0f;
		//FIXME: if it gets bigger, move up
		if (oldmins2 > pm->mins[2])
		{
			//our minimum_mins is now lower, need to move up
			//FIXME: trace?
			pm->ps->origin[2] += oldmins2 - pm->mins[2];
		}
	}
}

#define		FLY_NONE	0
#define		FLY_NORMAL	1
#define		FLY_VEHICLE	2
#define		FLY_HOVER	3
static int pm_flying = FLY_NONE;

static void PM_SetSpecialMoveValues(void)
{
	if (pm->ps->clientNum < MAX_CLIENTS)
	{
		//we know that real players aren't vehs
		pm_flying = FLY_NONE;
		return;
	}

	//default until we decide otherwise
	pm_flying = FLY_NONE;

	const bgEntity_t* pEnt = pm_entSelf;

	if (pEnt)
	{
		if (pm->ps->eFlags2 & EF2_FLYING)
		{
			pm_flying = FLY_NORMAL;
		}
		else if (pEnt->s.NPC_class == CLASS_VEHICLE)
		{
			if (pEnt->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				pm_flying = FLY_VEHICLE;
			}
			else if (pEnt->m_pVehicle->m_pVehicleInfo->hoverHeight > 0)
			{
				pm_flying = FLY_HOVER;
			}
		}
	}
}

#ifdef _GAME

//extern qboolean JET_Flying(gentity_t *self);
//
//qboolean PM_RocketeersAvoidDangerousFalls(void)
//{
//	bgEntity_t *pEnt;
//
//	pEnt = pm_entSelf;
//
//	if (pEnt->s.NPC_class == == CLASS_BOBAFETT || pEnt->s.NPC_class == == CLASS_ROCKETTROOPER)
//	{
//		if (JET_Flying(pEnt))
//		{
//			if (pEnt->s.NPC_class == == CLASS_BOBAFETT)
//			{
//				pEnt->jetPackTime = level.time + 2000;
//			}
//			else
//			{
//				pEnt->jetPackTime = Q3_INFINITE;
//			}
//		}
//		else
//		{
//			TIMER_Set(pEnt, "jetRecharge", 0);
//			JET_FlyStart(pEnt);
//		}
//		return qtrue;
//	}
//	return qfalse;
//}

extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);

static void PM_FallToDeath(gentity_t* self)
{
	if (!self)
	{
		return;
	}

	// (2026-12-22) not while a script waits for the legs anim it just set: the fall death anim took its place, the NPC hit
	// the ground and died before that one was over, and the script never went on (yavin_swamp's intro: Kyle's jump off the
	// ledge, the cutscene never ended). SP counts a frame less for a held anim, so there the script is done in time.
	if (self->client->ps.legsTimer > 0
		&& trap->ICARUS_TaskIDPending((sharedEntity_t*)self, TID_ANIM_LOWER))
	{
		return;
	}

	/*if ( PM_RocketeersAvoidDangerousFalls() )
	{
		return;
	}*/

	// If this is a vehicle, more precisely an animal...
	if (self->client->NPC_class == CLASS_VEHICLE && self->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
	{
		Vehicle_t* p_veh = self->m_pVehicle;
		p_veh->m_pVehicleInfo->EjectAll(p_veh);
	}
	else
	{
		if (BG_HasAnimation(self->localAnimIndex, BOTH_FALLDEATH1))
		{
			PM_SetAnim(SETANIM_LEGS, BOTH_FALLDEATH1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
			PM_SetAnim(SETANIM_LEGS, BOTH_DEATH1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}

		G_SoundOnEnt(self, CHAN_VOICE, "*falling1.wav");
	}

	if (self->NPC)
	{
		self->NPC->aiFlags |= NPCAI_DIE_ON_IMPACT;
		self->NPC->nextBStateThink = Q3_INFINITE;
	}
}
#endif

// (2026-12-12) g_vehicleModernControls (SpeederNPC.c)
extern qboolean BG_VehicleModern(const Vehicle_t* p_veh);
extern qboolean BG_SpeederModern(const Vehicle_t* p_veh);
extern float BG_VehApproachAngle(float cur, float target, float maxRate, float gain, float dt);
extern float BG_SpeederModernTurnFrac(const Vehicle_t* p_veh, float speed);
extern float BG_SpeederModernStrafeSpeed(const Vehicle_t* p_veh);
#define SPEEDER_MODERN_TURN_BANK	0.6f	// part of the roll limit the bike leans into a turn at its full turn rate
#define SPEEDER_MODERN_BANK_SPEED	0.5f	// the full lean from this part of the top speed up (less when slower: none standing)
#define SPEEDER_MODERN_STRAFE_BANK	0.4f	// part of the roll limit it leans into a full strafe
#define SPEEDER_MODERN_ROLL_RATE	150.0f	// deg/s leaning in and levelling out (runs twice a move: the hover trace before and after it)
#define SPEEDER_MODERN_PITCH_RATE	90.0f	// deg/s following the ground's slope, or back to level in the air
#define SPEEDER_MODERN_LEVEL_GAIN	6.0f	// 1/s: the last degrees of a lean or a pitch ease out
#define SPEEDER_MODERN_GRIP			8.0f	// 1/s: the sideways slide dies out this quickly (one value: the bike hovers at
// the edge of its hover trace, pml.groundPlane comes and goes from frame to frame)
#define VEHICLE_MODERN_LEG_GRIP		30.0f	// 1/s: walkers and animals on their feet (PM_WalkMove) - legs do not slide

// (2026-12-12) the modern vehicles: take away the part of the level velocity across the way it is pushed (wishdir: the
// heading, with a strafe in it), frame rate independent
static void PM_VehicleModernGrip(const vec3_t wishdir, const float grip)
{
	vec3_t dir = { wishdir[0], wishdir[1], 0.0f };

	if (pml.frametime <= 0.0f || VectorNormalize(dir) < 0.001f)
	{
		return;
	}
	{
		const float along = pm->ps->velocity[0] * dir[0] + pm->ps->velocity[1] * dir[1];
		const float k = 1.0f - expf(-grip * pml.frametime);
		pm->ps->velocity[0] -= (pm->ps->velocity[0] - along * dir[0]) * k;
		pm->ps->velocity[1] -= (pm->ps->velocity[1] - along * dir[1]) * k;
	}
}

// (2026-12-12) the modern swoop / speeder: leans into turns and strafes, follows the ground's slope and levels out by
// itself (in the air too), at rates in deg/s - the old rolled from the sideways drift only, its banking speed tied to
// the frame time in the air
static void PM_SetSpeederAnglesModern(const Vehicle_t* p_veh, vec3_t normal)
{
	const float dt = pml.frametime;
	const float rollLimit = p_veh->m_pVehicleInfo->rollLimit > 0.0f ? p_veh->m_pVehicleInfo->rollLimit : 0.0f;
	const float pitchLimit = p_veh->m_pVehicleInfo->pitchLimit;
	vec3_t vAngles = { 0 };

	if (dt <= 0.0f)
	{
		return;
	}
	if (normal)
	{
		//on the ground: its slope
		PM_pitch_roll_for_slope(pm_entSelf, normal, vAngles);
	}
	if (pitchLimit >= 0.0f)
	{
		if (vAngles[PITCH] > pitchLimit)
		{
			vAngles[PITCH] = pitchLimit;
		}
		else if (vAngles[PITCH] < -pitchLimit)
		{
			vAngles[PITCH] = -pitchLimit;
		}
	}
	p_veh->m_vOrientation[PITCH] = BG_VehApproachAngle(p_veh->m_vOrientation[PITCH], vAngles[PITCH],
		SPEEDER_MODERN_PITCH_RATE, SPEEDER_MODERN_LEVEL_GAIN, dt);

	if (rollLimit > 0.0f)
	{
		const float speedMax = p_veh->m_pVehicleInfo->speedMax > 1.0f ? p_veh->m_pVehicleInfo->speedMax : 1.0f;
		float bankScale = fabsf(pm->ps->speed) / (SPEEDER_MODERN_BANK_SPEED * speedMax);
		float rollTarget = vAngles[ROLL];

		if (bankScale > 1.0f)
		{
			bankScale = 1.0f;
		}
		//into the turn (turning left, yaw going up, rolls negative as the old banking), less when slow
		rollTarget -= BG_SpeederModernTurnFrac(p_veh, pm->ps->speed) * bankScale * rollLimit * SPEEDER_MODERN_TURN_BANK;
		//... and into a strafe (right = positive)
		rollTarget += p_veh->m_ucmd.rightmove / 127.0f * rollLimit * SPEEDER_MODERN_STRAFE_BANK;
		if (rollTarget > rollLimit)
		{
			rollTarget = rollLimit;
		}
		else if (rollTarget < -rollLimit)
		{
			rollTarget = -rollLimit;
		}
		p_veh->m_vOrientation[ROLL] = BG_VehApproachAngle(p_veh->m_vOrientation[ROLL], rollTarget,
			SPEEDER_MODERN_ROLL_RATE, SPEEDER_MODERN_LEVEL_GAIN, dt);
	}
}

static void PM_SetVehicleAngles(vec3_t normal)
{
	const bgEntity_t* pEnt = pm_entSelf;
	vec3_t vAngles = { 0 };
	float pitchBias = 0.0f;

	if (!pEnt || pEnt->s.NPC_class != CLASS_VEHICLE)
	{
		return;
	}

	const Vehicle_t* p_veh = pEnt->m_pVehicle;

	if (pm->waterlevel <= 0 && BG_SpeederModern(p_veh))
	{
		//(2026-12-12) g_vehicleModernControls (in water as the old)
		PM_SetSpeederAnglesModern(p_veh, normal);
		return;
	}

	//float	curVehicleBankingSpeed;
	float vehicleBankingSpeed = p_veh->m_pVehicleInfo->bankingSpeed * 32.0f * pml.frametime; //0.25f

	if (vehicleBankingSpeed <= 0
		|| p_veh->m_pVehicleInfo->pitchLimit == 0 && p_veh->m_pVehicleInfo->rollLimit == 0)
	{
		//don't bother, this vehicle doesn't bank
		return;
	}

	if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
	{
		pitchBias = 0.0f;
	}
	else
	{
		//FIXME: gravity does not matter in SPACE!!!
		//center of gravity affects pitch in air/water (FIXME: what about roll?)
		pitchBias = 90.0f * p_veh->m_pVehicleInfo->centerOfGravity[0];
		//if centerOfGravity is all the way back (-1.0f), vehicle pitches up 90 degrees when in air
	}

	VectorClear(vAngles);
	if (pm->waterlevel > 0)
	{
		//in water
		//view pitch has some influence when in water
		//FIXME: take center of gravity into account?
		vAngles[PITCH] += (pm->ps->viewangles[PITCH] - vAngles[PITCH]) * 0.75f + pitchBias * 0.5;
	}
	else if (normal)
	{
		//have a valid surface below me
		PM_pitch_roll_for_slope(pEnt, normal, vAngles);
		if (pml.groundTrace.contents & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
		{
			//on water
			//view pitch has some influence when on a fluid surface
			//FIXME: take center of gravity into account
			vAngles[PITCH] += (pm->ps->viewangles[PITCH] - vAngles[PITCH]) * 0.5f + pitchBias * 0.5f;
		}
	}
	else
	{
		//in air, let pitch match view...?
		//FIXME: take center of gravity into account
		vAngles[PITCH] = pm->ps->viewangles[PITCH] * 0.5f + pitchBias;
		//don't bank so fast when in the air
		vehicleBankingSpeed *= 0.125f * pml.frametime;
	}
	//NOTE: if angles are flat and we're moving through air (not on ground),
	//		then pitch/bank?
	if (p_veh->m_pVehicleInfo->rollLimit > 0)
	{
		//roll when banking
		vec3_t velocity = { 0 };
		VectorCopy(pm->ps->velocity, velocity);
		velocity[2] = 0.0f;
		float speed = VectorNormalize(velocity);
		if (speed > 32.0f || speed < -32.0f)
		{
			vec3_t rt = { 0 }, tempVAngles = { 0 };

			// Magic number fun!  Speed is used for banking, so modulate the speed by a sine wave
			//FIXME: this banks too early
			speed *= sin((150 + pml.frametime) * 0.003);

			// Clamp to prevent harsh rolling
			if (speed > 60)
				speed = 60;

			VectorCopy(p_veh->m_vOrientation, tempVAngles);
			tempVAngles[ROLL] = 0;
			AngleVectors(tempVAngles, NULL, rt, NULL);
			const float dp = DotProduct(velocity, rt);
			const float side = speed * dp;
			vAngles[ROLL] -= side;
		}
	}

	//cap
	if (p_veh->m_pVehicleInfo->pitchLimit != -1)
	{
		if (vAngles[PITCH] > p_veh->m_pVehicleInfo->pitchLimit)
		{
			vAngles[PITCH] = p_veh->m_pVehicleInfo->pitchLimit;
		}
		else if (vAngles[PITCH] < -p_veh->m_pVehicleInfo->pitchLimit)
		{
			vAngles[PITCH] = -p_veh->m_pVehicleInfo->pitchLimit;
		}
	}

	if (vAngles[ROLL] > p_veh->m_pVehicleInfo->rollLimit)
	{
		vAngles[ROLL] = p_veh->m_pVehicleInfo->rollLimit;
	}
	else if (vAngles[ROLL] < -p_veh->m_pVehicleInfo->rollLimit)
	{
		vAngles[ROLL] = -p_veh->m_pVehicleInfo->rollLimit;
	}

	//do it
	for (int i = 0; i < 3; i++)
	{
		if (i == YAW)
		{
			//yawing done elsewhere
			continue;
		}
		if (p_veh->m_vOrientation[i] >= vAngles[i] + vehicleBankingSpeed)
		{
			p_veh->m_vOrientation[i] -= vehicleBankingSpeed;
		}
		else if (p_veh->m_vOrientation[i] <= vAngles[i] - vehicleBankingSpeed)
		{
			p_veh->m_vOrientation[i] += vehicleBankingSpeed;
		}
		else
		{
			p_veh->m_vOrientation[i] = vAngles[i];
		}
	}
}

void BG_VehicleTurnRateForSpeed(const Vehicle_t* p_veh, const float speed, float* mPitchOverride, float* mYawOverride)
{
	if (p_veh && p_veh->m_pVehicleInfo)
	{
		float speedFrac = 1.0f;
		if (p_veh->m_pVehicleInfo->speedDependantTurning)
		{
			if (p_veh->m_LandTrace.fraction >= 1.0f
				|| p_veh->m_LandTrace.plane.normal[2] < MIN_LANDING_SLOPE)
			{
				speedFrac = speed / (p_veh->m_pVehicleInfo->speedMax * 0.75f);
				if (speedFrac < 0.25f)
				{
					speedFrac = 0.25f;
				}
				else if (speedFrac > 1.0f)
				{
					speedFrac = 1.0f;
				}
			}
		}
		if (p_veh->m_pVehicleInfo->mousePitch)
		{
			*mPitchOverride = p_veh->m_pVehicleInfo->mousePitch * speedFrac;
		}
		if (p_veh->m_pVehicleInfo->mouseYaw)
		{
			*mYawOverride = p_veh->m_pVehicleInfo->mouseYaw * speedFrac;
		}
	}
}

// Following couple things don't belong in the DLL namespace!
#ifdef _GAME
#if !defined(MACOS_X) && !defined(__GCC__) && !defined(__GNUC__)
typedef struct gentity_s gentity_t;
#endif
gentity_t* G_PlayEffectID(int fxID, vec3_t org, vec3_t ang);
#endif

static void PM_GroundTraceMissed(void);

#ifdef _GAME
/*
-------------------------
PM_SPJumpZStart

g_missionSPFall (DH 2026-12-09): SP's ps.jumpZStart for a player - the height his fall is counted from
(PM_SPFallDamage). SP sets it where he leaves the ground (PM_GroundTraceMissed: walking off an edge, the floor gone
from under him, put into the air by a teleport), at a jump, the long leap, without gravity, at the kicked flip and
where a script moves him, and clears it on the ground. It is set at the same places here and stays on the server:
MP's own fd.forceJumpZStart follows other rules (the double jump and the flips move it, the ground trace leaves it).
-------------------------
*/
void PM_SPJumpZStart(const float z)
{
	if (pm->ps->clientNum < MAX_CLIENTS && g_entities[pm->ps->clientNum].client)
	{
		g_entities[pm->ps->clientNum].client->spJumpZStart = z;
	}
}
#endif

static void PM_HoverTrace(void)
{
	vec3_t vAng = { 0 };
	vec3_t fxAxis[3] = { 0 };

	bgEntity_t* pEnt = pm_entSelf;
	if (!pEnt || pEnt->s.NPC_class != CLASS_VEHICLE)
	{
		return;
	}

	Vehicle_t* p_veh = pEnt->m_pVehicle;
	const float hoverHeight = p_veh->m_pVehicleInfo->hoverHeight;
	trace_t* trace = &pml.groundTrace;

	pml.groundPlane = qfalse;

	//relativeWaterLevel = (pm->ps->waterheight - (pm->ps->origin[2]+pm->minimum_mins[2]));
	// (2026-12-12, DH: "ich bin stuck im Wasser" - t2_trip's shallow water) as SP: how high the water stands over the
	// vehicle's bottom, in units (SP's ps.waterheight; MP took pm->waterlevel 0..3 for it, so a swoop - float height
	// 1 unit - never rose, sank to the bottom and, without SP's "on the ground" in the water below, could not drive out)
	float relativeWaterLevel = 0.0f;
	float waterHeight = pm->ps->origin[2] + pm->mins[2];
	if (pm->waterlevel)
	{
		trace_t waterTrace;
		vec3_t top = { 0 }, bottom = { 0 };

		VectorSet(top, pm->ps->origin[0], pm->ps->origin[1], pm->ps->origin[2] + pm->maxs[2]);
		VectorSet(bottom, pm->ps->origin[0], pm->ps->origin[1], pm->ps->origin[2] + pm->mins[2]);
		pm->trace(&waterTrace, top, NULL, NULL, bottom, pm->ps->clientNum, CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA);
		waterHeight = waterTrace.startsolid ? top[2] : waterTrace.endpos[2]; // (all under water: at least its top)
		relativeWaterLevel = waterHeight - bottom[2];
	}
	if (pm->waterlevel && relativeWaterLevel >= 0)
	{
		//in water
		if (p_veh->m_pVehicleInfo->bouyancy <= 0.0f)
		{
			//sink like a rock
		}
		else
		{
			//rise up
			const float floatHeight = p_veh->m_pVehicleInfo->bouyancy * ((pm->maxs[2] - pm->mins[2]) * 0.5f) -
				hoverHeight * 0.5f; //1.0f should make you float half-in, half-out of water
			if (relativeWaterLevel > floatHeight)
			{
				//too low, should rise up
				pm->ps->velocity[2] += (relativeWaterLevel - floatHeight) * p_veh->m_fTimeModifier;
			}
		}
		if (waterHeight < pm->ps->origin[2] + pm->maxs[2]) // (as SP; was pm->waterlevel <= 1)
		{
			//part of us is sticking out of water
			if (fabs(pm->ps->velocity[0]) + fabs(pm->ps->velocity[1]) > 100)
			{
				//moving at a decent speed
				if (Q_irand(pml.frametime, 100) >= 50)
				{
					//splash
					vec3_t wakeOrg = { 0 };

					vAng[PITCH] = vAng[ROLL] = 0;
					vAng[YAW] = p_veh->m_vOrientation[YAW];
					AngleVectors(vAng, fxAxis[2], fxAxis[1], fxAxis[0]);
					VectorCopy(pm->ps->origin, wakeOrg);
					//wakeOrg[2] = pm->ps->waterheight;
					if (pm->waterlevel >= 2)
					{
						wakeOrg[2] = pm->ps->origin[2] + 16;
					}
					else
					{
						wakeOrg[2] = pm->ps->origin[2];
					}
#ifdef _GAME //yeah, this is kind of crappy and makes no use of prediction whatsoever
					if (p_veh->m_pVehicleInfo->iWakeFX)
					{
						G_AddEvent((gentity_t*)pEnt, EV_PLAY_EFFECT_ID, p_veh->m_pVehicleInfo->iWakeFX);
					}
#endif
				}
			}
			pml.groundPlane = qtrue; // (as SP: it rides on the water, not "flying" - it can drive)
		}
	}
	else
	{
		vec3_t point = { 0 };
		const float minNormal = p_veh->m_pVehicleInfo->maxSlope;

		point[0] = pm->ps->origin[0];
		point[1] = pm->ps->origin[1];
		point[2] = pm->ps->origin[2] - hoverHeight;

		//FIXME: check for water, too?  If over water, go slower and make wave effect
		//		If *in* water, go really slow and use bouyancy stat to determine how far below surface to float

		//NOTE: if bouyancy is 2.0f or higher, you float over water like it's solid ground.
		//		if it's 1.0f, you sink halfway into water.  If it's 0, you sink...
		int traceContents = pm->tracemask;
		if (p_veh->m_pVehicleInfo->bouyancy >= 2.0f)
		{
			//sit on water
			traceContents |= CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA;
		}
		pm->trace(trace, pm->ps->origin, pm->mins, pm->maxs, point, pm->ps->clientNum, traceContents);
		if (trace->plane.normal[0] > 0.5f || trace->plane.normal[0] < -0.5f ||
			trace->plane.normal[1] > 0.5f || trace->plane.normal[1] < -0.5f)
		{
			//steep slanted hill, don't go up it.
			float d = fabs(trace->plane.normal[0]);
			const float e = fabs(trace->plane.normal[1]);
			if (e > d)
			{
				d = e;
			}
			pm->ps->velocity[2] = -300.0f * d;
		}
		else if (trace->plane.normal[2] >= minNormal)
		{
			//not a steep slope, so push us up
			if (trace->fraction < 1.0f)
			{
				//push up off ground
				const float hoverForce = p_veh->m_pVehicleInfo->hoverStrength;
				if (trace->fraction > 0.5f)
				{
					pm->ps->velocity[2] += (1.0f - trace->fraction) * hoverForce * p_veh->m_fTimeModifier;
				}
				else
				{
					pm->ps->velocity[2] += (0.5f - trace->fraction * trace->fraction) * hoverForce * 2.0f * p_veh->
						m_fTimeModifier;
				}
				if (trace->contents & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
				{
					//hovering on water, make a spash if moving
					if (fabs(pm->ps->velocity[0]) + fabs(pm->ps->velocity[1]) > 100)
					{
						//moving at a decent speed
						if (Q_irand(pml.frametime, 100) >= 50)
						{
							//splash
							vAng[PITCH] = vAng[ROLL] = 0;
							vAng[YAW] = p_veh->m_vOrientation[YAW];
							AngleVectors(vAng, fxAxis[2], fxAxis[1], fxAxis[0]);
#ifdef _GAME
							if (p_veh->m_pVehicleInfo->iWakeFX)
							{
								G_PlayEffectID(p_veh->m_pVehicleInfo->iWakeFX, trace->endpos, fxAxis[0]);
							}
#endif
						}
					}
				}
				pml.groundPlane = qtrue;
			}
		}
	}
	if (pml.groundPlane)
	{
		PM_SetVehicleAngles(pml.groundTrace.plane.normal);
		// We're on the ground.
		p_veh->m_ulFlags &= ~VEH_FLYING;

		p_veh->m_vAngularVelocity = 0.0f;
	}
	else
	{
		PM_SetVehicleAngles(NULL);
		// We're flying in the air.
		p_veh->m_ulFlags |= VEH_FLYING;
		//groundTrace

		if (p_veh->m_vAngularVelocity == 0.0f)
		{
			p_veh->m_vAngularVelocity = p_veh->m_vOrientation[YAW] - p_veh->m_vPrevOrientation[YAW];
			if (p_veh->m_vAngularVelocity < -15.0f)
			{
				p_veh->m_vAngularVelocity = -15.0f;
			}
			if (p_veh->m_vAngularVelocity > 15.0f)
			{
				p_veh->m_vAngularVelocity = 15.0f;
			}
		}
		if (p_veh->m_vAngularVelocity > 0.0f)
		{
			p_veh->m_vAngularVelocity -= pml.frametime;
			if (p_veh->m_vAngularVelocity < 0.0f)
			{
				p_veh->m_vAngularVelocity = 0.0f;
			}
		}
		else if (p_veh->m_vAngularVelocity < 0.0f)
		{
			p_veh->m_vAngularVelocity += pml.frametime;
			if (p_veh->m_vAngularVelocity > 0.0f)
			{
				p_veh->m_vAngularVelocity = 0.0f;
			}
		}
	}
	PM_GroundTraceMissed();
}

//end vehicle functions crudely ported from sp -rww

/*
=============
PM_SetWaterLevelAtPoint
=============
*/
#ifdef _GAME
static void PM_SetWaterLevelAtPoint(vec3_t org, int* waterlevel, int* watertype)
{
	vec3_t point = { 0 };

	//
	// get waterlevel, accounting for ducking
	//
	*waterlevel = 0;
	*watertype = 0;

	point[0] = org[0];
	point[1] = org[1];
	point[2] = org[2] + DEFAULT_MINS_2 + 1;
	int cont = pm->pointcontents(point, pm->ps->clientNum);

	if (cont & (MASK_WATER | CONTENTS_LADDER))
	{
		const int sample2 = pm->ps->viewheight - DEFAULT_MINS_2;
		const int sample1 = sample2 / 2;

		*watertype = cont;
		*waterlevel = 1;
		point[2] = org[2] + DEFAULT_MINS_2 + sample1;
		cont = pm->pointcontents(point, pm->ps->clientNum);
		if (cont & (MASK_WATER | CONTENTS_LADDER))
		{
			*waterlevel = 2;
			point[2] = org[2] + DEFAULT_MINS_2 + sample2;
			cont = pm->pointcontents(point, pm->ps->clientNum);
			if (cont & (MASK_WATER | CONTENTS_LADDER))
			{
				*waterlevel = 3;
			}
		}
	}
}
#endif

/*
===============
PM_AddEvent

===============
*/
void PM_AddEvent(const int new_event)
{
	BG_AddPredictableEventToPlayerstate(new_event, 0, pm->ps);
}

void PM_AddEventWithParm(const int new_event, const int parm)
{
	BG_AddPredictableEventToPlayerstate(new_event, parm, pm->ps);
}

/*
===============
PM_AddTouchEnt
===============
*/
void PM_AddTouchEnt(const int entityNum)
{
	if (entityNum == ENTITYNUM_WORLD)
	{
		return;
	}
	if (pm->numtouch >= MAXTOUCH)
	{
		return;
	}

	// see if it is already added
	for (int i = 0; i < pm->numtouch; i++)
	{
		if (pm->touchents[i] == entityNum)
		{
			return;
		}
	}

	// add it
	pm->touchents[pm->numtouch++] = entityNum;
}

/*
==================
PM_ClipVelocity

Slide off of the impacting surface
==================
*/
void PM_ClipVelocity(vec3_t in, vec3_t normal, vec3_t out, const float overbounce)
{
	if (pm->ps->pm_flags & PMF_STUCK_TO_WALL)
	{
		//no sliding!
		VectorCopy(in, out);
		return;
	}
	const float oldInZ = in[2];

	float backoff = DotProduct(in, normal);

	if (backoff < 0)
	{
		backoff *= overbounce;
	}
	else
	{
		backoff /= overbounce;
	}

	for (int i = 0; i < 3; i++)
	{
		const float change = normal[i] * backoff;
		out[i] = in[i] - change;
	}
	if (pm->stepSlideFix)
	{
		if (pm->ps->clientNum < MAX_CLIENTS //normal player
			&& pm->ps->groundEntityNum != ENTITYNUM_NONE //on the ground
			&& normal[2] < MIN_WALK_NORMAL) //sliding against a steep slope
		{
			//if walking on the ground, don't slide up slopes that are too steep to walk on
			out[2] = oldInZ;
		}
	}
}

/*
==================
PM_Friction

Handles both ground friction and water friction
==================
*/
static void PM_Friction(void)
{
	vec3_t vec = { 0 };
	float control = 0.0f;
	float friction = pm_friction;
	const bgEntity_t* pEnt = NULL;

	float* vel = pm->ps->velocity;

	VectorCopy(vel, vec);
	if (pml.walking)
	{
		vec[2] = 0; // ignore slope movement
	}

	const float speed = VectorLength(vec);
	if (speed < 1)
	{
		vel[0] = 0;
		vel[1] = 0; // allow sinking underwater
		if (pm->ps->pm_type == PM_SPECTATOR)
		{
			vel[2] = 0;
		}
		return;
	}

	float drop = 0;

	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		pEnt = pm_entSelf;
	}

	// apply ground friction, even if on ladder
	if (pm_flying != FLY_VEHICLE &&
		pEnt &&
		pEnt->s.NPC_class == CLASS_VEHICLE &&
		pEnt->m_pVehicle &&
		pEnt->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL &&
		pEnt->m_pVehicle->m_pVehicleInfo->type != VH_WALKER &&
		pEnt->m_pVehicle->m_pVehicleInfo->friction)
	{
		const float friction1 = pEnt->m_pVehicle->m_pVehicleInfo->friction;
		if (!(pm->ps->pm_flags & PMF_TIME_KNOCKBACK) && !(pm->ps->pm_flags & PMF_TIME_NOFRICTION))
		{
			control = speed < pm_stopspeed ? pm_stopspeed : speed;
			drop += control * friction1 * pml.frametime;
		}
	}
	else if (pm_flying != FLY_NORMAL && pm_flying != FLY_VEHICLE)
	{
		// apply ground friction
		if (pm->waterlevel <= 1)
		{
			if (pml.walking && !(pml.groundTrace.surfaceFlags & SURF_SLICK))
			{
				// if getting knocked back, no friction
				if (!(pm->ps->pm_flags & PMF_TIME_KNOCKBACK) && !(pm->ps->pm_flags & PMF_TIME_NOFRICTION))
				{
					if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
						|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
						|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK2
						|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND
						|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND2
						|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START // the force jump dash slides as the long leap
						|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK
						|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND)
					{
						//super forward jump
						if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
						{
							//not in air
							// the landing slide is as long as SP's (SP: 0.5f / 0.2f, then * 1.25f for the landing);
							// the leap itself keeps MP's half slide when it touches the ground (user, MP maps)
							const qboolean landing_slide = (pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND
								|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND2
								|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND) ? qtrue : qfalse;
							if (pm->cmd.forwardmove < 0)
							{
								//trying to hold back some
								friction *= landing_slide ? 0.625f : 1.0f; // SP 0.5f * 1.25f landing
							}
							else
							{
								//free slide
								friction *= landing_slide ? 0.25f : 0.4f; // SP 0.2f * 1.25f landing
							}
							pm->cmd.forwardmove = pm->cmd.rightmove = 0;
							if (pml.groundPlane && (pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND || pm->ps->legsAnim ==
								BOTH_FORCELONGLEAP_LAND2 || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND))
							{
#ifdef _GAME
								//the same dust as SP, about 20 times a second (SP's frame rate) and not every usercmd
								if (pm->cmd.serverTime / 50 != (pm->cmd.serverTime - pml.msec) / 50)
								{
									G_PlayEffectID(G_EffectIndex("env/slide_dust"), pml.groundTrace.endpos,
										pml.groundTrace.plane.normal);
								}
#endif
							}
						}
					}
					control = speed < pm_stopspeed ? pm_stopspeed : speed;
					drop += control * friction * pml.frametime; // as SP: the reduced long leap slide friction
				}
			}
		}
	}
	else if (pm->ps->clientNum < MAX_CLIENTS && pm->ps->eFlags2 & EF2_FLYING)
	{
		drop += speed * pm_waterfriction * pml.frametime;
	}

	if (pm_flying == FLY_VEHICLE)
	{
		if (!(pm->ps->pm_flags & PMF_TIME_KNOCKBACK) && !(pm->ps->pm_flags & PMF_TIME_NOFRICTION))
		{
			control = speed < pm_stopspeed ? pm_stopspeed : speed;
			drop += control * pm_friction * pml.frametime;
		}
	}

	// apply water friction even if just wading
	if (pm->waterlevel)
	{
		drop += speed * pm_waterfriction * pm->waterlevel * pml.frametime;
	}
	// If on a client then there is no friction
	else if (pm->ps->groundEntityNum < MAX_CLIENTS)
	{
		drop = 0;
	}

	if (pm->ps->pm_type == PM_SPECTATOR || pm->ps->pm_type == PM_FLOAT)
	{
		if (pm->ps->pm_type == PM_FLOAT)
		{
			//almost no friction while floating
			drop += speed * 0.1 * pml.frametime;
		}
		else
		{
			drop += speed * pm_spectatorfriction * pml.frametime;
		}
	}

	// scale the velocity
	float newspeed = speed - drop;
	if (newspeed < 0)
	{
		newspeed = 0;
	}
	newspeed /= speed;

	VectorScale(vel, newspeed, vel);
}

/*
==============
PM_Accelerate

Handles user intended acceleration
==============
*/
static void PM_Accelerate(vec3_t wishdir, const float wishspeed, const float accel)
{
	if (pm->gametype != GT_SIEGE
		|| pm->ps->m_iVehicleNum
		|| pm->ps->clientNum >= MAX_CLIENTS
		|| pm->ps->pm_type != PM_NORMAL)
	{
		float accelspeed = 0.0f;

		const float currentspeed = DotProduct(pm->ps->velocity, wishdir);
		const float addspeed = wishspeed - currentspeed;
		if (addspeed <= 0 && pm->ps->clientNum < MAX_CLIENTS)
		{
			return;
		}

		if (addspeed < 0)
		{
			accelspeed = -accel * pml.frametime * wishspeed;
			if (accelspeed < addspeed)
			{
				accelspeed = addspeed;
			}
		}
		else
		{
			accelspeed = accel * pml.frametime * wishspeed;
			if (accelspeed > addspeed)
			{
				accelspeed = addspeed;
			}
		}

		for (int i = 0; i < 3; i++)
		{
			pm->ps->velocity[i] += accelspeed * wishdir[i];
		}
	}
	else
	{
		//use the proper way for siege
		vec3_t wish_velocity = { 0 };
		vec3_t push_dir = { 0 };

		VectorScale(wishdir, wishspeed, wish_velocity);
		VectorSubtract(wish_velocity, pm->ps->velocity, push_dir);
		const float push_len = VectorNormalize(push_dir);

		float canPush = accel * pml.frametime * wishspeed;
		if (canPush > push_len)
		{
			canPush = push_len;
		}

		VectorMA(pm->ps->velocity, canPush, push_dir, pm->ps->velocity);
	}
}

/*
============
PM_CmdScale

Returns the scale factor to apply to cmd movements
This allows the clients to use axial -127 to 127 values for all directions
without getting a sqrt(2) distortion in speed.
============
*/
static float PM_CmdScale(const usercmd_t* cmd)
{
	const int umove = 0; //cmd->upmove;
	//don't factor upmove into scaling speed

	int max = abs(cmd->forwardmove);
	if (abs(cmd->rightmove) > max)
	{
		max = abs(cmd->rightmove);
	}
	if (abs(umove) > max)
	{
		max = abs(umove);
	}
	if (!max)
	{
		return 0;
	}

	const float total = sqrt(
		(float)(cmd->forwardmove * cmd->forwardmove + cmd->rightmove * cmd->rightmove + umove * umove));
	const float scale = pm->ps->speed * max / (127.0 * total);

	return scale;
}

/*
================
PM_SetMovementDir

Determine the rotation of the legs reletive
to the facing dir
================
*/
static void PM_SetMovementDir(void)
{
	if (pm->cmd.forwardmove || pm->cmd.rightmove)
	{
		if (pm->cmd.rightmove == 0 && pm->cmd.forwardmove > 0)
		{
			pm->ps->movementDir = 0;
		}
		else if (pm->cmd.rightmove < 0 && pm->cmd.forwardmove > 0)
		{
			pm->ps->movementDir = 1;
		}
		else if (pm->cmd.rightmove < 0 && pm->cmd.forwardmove == 0)
		{
			pm->ps->movementDir = 2;
		}
		else if (pm->cmd.rightmove < 0 && pm->cmd.forwardmove < 0)
		{
			pm->ps->movementDir = 3;
		}
		else if (pm->cmd.rightmove == 0 && pm->cmd.forwardmove < 0)
		{
			pm->ps->movementDir = 4;
		}
		else if (pm->cmd.rightmove > 0 && pm->cmd.forwardmove < 0)
		{
			pm->ps->movementDir = 5;
		}
		else if (pm->cmd.rightmove > 0 && pm->cmd.forwardmove == 0)
		{
			pm->ps->movementDir = 6;
		}
		else if (pm->cmd.rightmove > 0 && pm->cmd.forwardmove > 0)
		{
			pm->ps->movementDir = 7;
		}
	}
	else
	{
		// if they aren't actively going directly sideways,
		// change the animation to the diagonal so they
		// don't stop too crooked
		if (pm->ps->movementDir == 2)
		{
			pm->ps->movementDir = 1;
		}
		else if (pm->ps->movementDir == 6)
		{
			pm->ps->movementDir = 7;
		}
	}
}

#define METROID_JUMP 1

qboolean PM_InReboundJump(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEWALLREBOUND_FORWARD:
	case BOTH_FORCEWALLREBOUND_LEFT:
	case BOTH_FORCEWALLREBOUND_BACK:
	case BOTH_FORCEWALLREBOUND_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InReboundHold(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEWALLHOLD_FORWARD:
	case BOTH_FORCEWALLHOLD_LEFT:
	case BOTH_FORCEWALLHOLD_BACK:
	case BOTH_FORCEWALLHOLD_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InReboundRelease(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEWALLRELEASE_FORWARD:
	case BOTH_FORCEWALLRELEASE_LEFT:
	case BOTH_FORCEWALLRELEASE_BACK:
	case BOTH_FORCEWALLRELEASE_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InBackFlip(const int anim)
{
	switch (anim)
	{
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_ALORA_FLIP_B:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean PM_ForceJumpingUp(void)
{
	if (pm->gametype == GT_SINGLE_PLAYER && (pm->ps->userInt1 & USERINT1_TRIGGERPUSHED))
	{
		// Thrown by a push trigger (SP's PM_ForceJumpingUp: "not pushed by a trigger"). Going up with the jump key held
		// counted as holding a force jump, which sets the upward speed from the jump's own height every move - the
		// throw was gone the move after the trigger gave it. bespin_undercity's updrafts stand free over the pit, the
		// players jump into them: "the wind blew, it just had no effect" (the team, 2026-12-13).
		return qfalse;
	}
	if (!(pm->ps->fd.forcePowersActive & 1 << FP_LEVITATION) && pm->ps->fd.forceJumpCharge)
	{
		//already jumped and let go
		return qfalse;
	}

	if (PM_InSpecialJump(pm->ps->legsAnim))
	{
		return qfalse;
	}

	if (PM_SaberInSpecial(pm->ps->saberMove))
	{
		return qfalse;
	}

	if (PM_SaberInSpecialAttack(pm->ps->legsAnim))
	{
		return qfalse;
	}

	if (BG_HasYsalamiri(pm->gametype, pm->ps))
	{
		return qfalse;
	}

	if (!BG_CanUseFPNow(pm->gametype, pm->ps, pm->cmd.serverTime, FP_LEVITATION))
	{
		return qfalse;
	}

	if (pm->ps->groundEntityNum == ENTITYNUM_NONE && //in air
		pm->ps->pm_flags & PMF_JUMP_HELD && //jumped
		pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 && //force-jump capable
		pm->ps->velocity[2] > 0) //going up
	{
		return qtrue;
	}
	return qfalse;
}

static void PM_JumpForDir(void)
{
	int anim = 0;
	if (pm->cmd.forwardmove > 0)
	{
		if (pm->ps->weapon == WP_SABER && !pm->ps->saberHolstered) //saber out
		{
			anim = BOTH_JUMP2;
			pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
		}
		else
		{
			anim = BOTH_JUMP1;
			pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
		}
	}
	else if (pm->cmd.forwardmove < 0)
	{
		anim = BOTH_JUMPBACK1;
		pm->ps->pm_flags |= PMF_BACKWARDS_JUMP;
	}
	else if (pm->cmd.rightmove > 0)
	{
		anim = BOTH_JUMPRIGHT1;
		pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
	}
	else if (pm->cmd.rightmove < 0)
	{
		anim = BOTH_JUMPLEFT1;
		pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
	}
	else
	{
		if (pm->ps->weapon == WP_SABER && !pm->ps->saberHolstered) //saber out
		{
			anim = BOTH_JUMP2;
			pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
		}
		else
		{
			anim = BOTH_JUMP1;
			pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
		}
	}
	if (!BG_InDeathAnim(pm->ps->legsAnim))
	{
		PM_SetAnim(SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE);
	}
}

static void PM_SetPMViewAngle(playerState_t* ps, vec3_t angle, const usercmd_t* ucmd)
{
	for (int i = 0; i < 3; i++)
	{
		const int cmdAngle = ANGLE2SHORT(angle[i]);
		ps->delta_angles[i] = cmdAngle - ucmd->angles[i];
	}
	VectorCopy(angle, ps->viewangles);
}

// Can this player be moved by the wall run this frame? Bots/NPCs always, players unless frozen.
// Runs in both game and cgame so client prediction matches the server.
static qboolean PM_WallRunCanMove(const playerState_t* ps)
{
#ifdef _GAME
	if (g_entities[ps->clientNum].r.svFlags & SVF_BOT || (pm_entSelf && pm_entSelf->s.eType == ET_NPC))
	{
		return qtrue;
	}
#endif
	return (ps->userInt3 & 1 << FLAG_FROZEN) ? qfalse : qtrue;
}

// Wall-runs only from a sprint (Jace/DH 2026-12-12): a player starts one (ground or air start) only while sprinting -
// PEF_SPRINTING / PEF_WEAPONSPRINTING, set by PM_Footsteps on the ground and kept through the jump, sent with the
// playerState, so the prediction agrees. Bots and NPCs don't sprint: they keep their wall-runs. A wall-run that has
// started goes on without the sprint (and so does its wall-to-wall chain, PM_WallRunChain).
static qboolean PM_WallRunSprintOk(void)
{
	if (pm->ps->PlayerEffectFlags & (1 << PEF_SPRINTING | 1 << PEF_WEAPONSPRINTING))
	{
		return qtrue;
	}
	if (pm->ps->clientNum >= MAX_CLIENTS || (pm_entSelf && pm_entSelf->s.eType == ET_NPC))
	{
		return qtrue;
	}
#ifdef _GAME
	if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT)
	{
		return qtrue;
	}
#endif
	return qfalse;
}

// Original Jedi Academy wall run, used for Force Levitation levels 0-2.
// Uses the SP movement (pull to wall + forward push) so MP plays the same as SP.
// Fallen Order wall run (PM_AdjustAngleForWallRun) is only used at Levitation 3.
static qboolean PM_AdjustAngleForWallRunold(playerState_t* ps, usercmd_t* ucmd, const qboolean doMove)
{
	if ((ps->legsAnim == BOTH_WALL_RUN_RIGHT || ps->legsAnim == BOTH_WALL_RUN_LEFT) && ps->legsTimer > 500)
	{//wall-running and not at end of anim
		//stick to wall, if there is one
		vec3_t fwd = { 0 }, rt = { 0 }, trace_to = { 0 };
		const vec3_t fwd_angles = { 0, ps->viewangles[YAW], 0 };
		const vec3_t maxs = { ps->maxs[0], ps->maxs[1], 24 };
		const vec3_t mins = { ps->mins[0], ps->mins[1], 0 };
		trace_t trace = { 0 };
		float dist = 0.0f, yaw_adjust = 0.0f;

		AngleVectors(fwd_angles, fwd, rt, NULL);

		if (ps->legsAnim == BOTH_WALL_RUN_RIGHT)
		{
			dist = 128.0f;
			yaw_adjust = -90.0f;
		}
		else
		{
			dist = -128.0f;
			yaw_adjust = 90.0f;
		}
		VectorMA(ps->origin, dist, rt, trace_to);
		pm->trace(&trace, ps->origin, mins, maxs, trace_to, ps->clientNum, MASK_PLAYERSOLID);

		if (trace.fraction < 1.0f
			&& (trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f))
		{
			trace_t trace2 = { 0 };
			vec3_t trace_to2 = { 0 };
			vec3_t wallRunFwd = { 0 }, wallRunAngles = { 0 };

			wallRunAngles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			AngleVectors(wallRunAngles, wallRunFwd, NULL, NULL);

			VectorMA(ps->origin, 32.0f, wallRunFwd, trace_to2);
			pm->trace(&trace2, ps->origin, mins, maxs, trace_to2, ps->clientNum, MASK_PLAYERSOLID);
			if (trace2.fraction < 1.0f && DotProduct(trace2.plane.normal, wallRunFwd) <= -0.999f)
			{//wall we can't run on in front of us
				trace.fraction = 1.0f;//just a way to get it to kick us off the wall below
			}
		}

		if (trace.fraction < 1.0f
			&& (trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f))
		{//still a vertical wall there
			const qboolean canMove = PM_WallRunCanMove(ps);

			if (canMove == qtrue)
			{
				if (ps->legsAnim == BOTH_WALL_RUN_RIGHT)
				{
					ucmd->rightmove = 127;
				}
				else
				{
					ucmd->rightmove = -127;
				}
			}
			if (ucmd->upmove < 0)
			{
				ucmd->upmove = 0;
			}
			//make me face perpendicular to the wall
			ps->viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			if (ps->viewEntity <= 0 || ps->viewEntity >= ENTITYNUM_WORLD)
			{//don't clamp angles when looking through a viewEntity
				PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
			}
			ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];

			if (canMove == qtrue && doMove == qtrue)
			{
				//push me forward
				float zVel = ps->velocity[2];
				if (zVel > forceJumpStrength[FORCE_LEVEL_2] / 2.0f)
				{
					zVel = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
				}
				//pull me toward the wall
				VectorScale(trace.plane.normal, -128.0f, ps->velocity);
				if (ps->legsTimer > 500)
				{//not at end of anim yet, pushing forward
					float speed = 175.0f;
					if (ucmd->forwardmove < 0)
					{//slower
						speed = 100.0f;
					}
					else if (ucmd->forwardmove > 0)
					{
						speed = 250.0f;//running speed
					}
					VectorMA(ps->velocity, speed, fwd, ps->velocity);
				}
				ps->velocity[2] = zVel;//preserve z velocity
			}
			ucmd->forwardmove = 0;
			return qtrue;
		}
		if (doMove == qtrue)
		{//stop it
			if (ps->legsAnim == BOTH_WALL_RUN_RIGHT)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_WALL_RUN_RIGHT_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (ps->legsAnim == BOTH_WALL_RUN_LEFT)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_WALL_RUN_LEFT_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
	return qfalse;
}

static qboolean PM_AdjustAngleForWallRun(playerState_t* ps, usercmd_t* ucmd, const qboolean doMove)
{//Jedi Fallen order wall run code, adapted for Jedi Knight: Jedi Academy
	// ----------------------------------------------------------------------
	// Safety:
	// ----------------------------------------------------------------------
	if (!ps)
	{
		Com_Printf("PM_AdjustAngleForWallRun: NULL ps\n");
		return qfalse;
	}

	// ----------------------------------------------------------------------
	// Force-level-specific wall-run choice
	// ----------------------------------------------------------------------
	const int levitationLevel = ps->fd.forcePowerLevel[FP_LEVITATION];

	// Levitation 0-2: original Jedi Academy wall run
	if (levitationLevel < FORCE_LEVEL_3)
	{
		return PM_AdjustAngleForWallRunold(ps, ucmd, doMove);
	}

	// Levitation 3: Fallen Order wall run
	const int minWallRunTime = 50;          // longest usable window
	const float wallRunSpeedBase = 225.0f;  // forward push
	const float wallRunSpeedRun = 300.0f;   // forward push when running

	// ----------------------------------------------------------------------
	// Only operate while wall‑running AND not near end of animation
	// ----------------------------------------------------------------------
	if ((ps->legsAnim == BOTH_WALL_RUN_RIGHT ||
		ps->legsAnim == BOTH_WALL_RUN_LEFT) &&
		ps->legsTimer > minWallRunTime)
	{
		//wall-running and not at end of anim
		vec3_t fwd = { 0 }, rt = { 0 }, trace_to = { 0 };
		const vec3_t fwdAngles = { 0, ps->viewangles[YAW], 0 };
		const vec3_t maxs = { ps->maxs[0], ps->maxs[1], 24 };
		const vec3_t mins = { ps->mins[0], ps->mins[1], 0 };
		trace_t trace = { 0 };
		float dist = 0.0f, yaw_adjust = 0.0f;

		AngleVectors(fwdAngles, fwd, rt, NULL);

		if (ps->legsAnim == BOTH_WALL_RUN_RIGHT)
		{
			dist = 128.0f;
			yaw_adjust = -90.0f;
		}
		else
		{
			dist = -128.0f;
			yaw_adjust = 90.0f;
		}

		VectorMA(ps->origin, dist, rt, trace_to);

		pm->trace(&trace, ps->origin, mins, maxs, trace_to, ps->clientNum, MASK_PLAYERSOLID);

		// ----------------------------------------------------------------------
		// Check wall validity
		// ----------------------------------------------------------------------
		if (trace.fraction < 1.0f &&
			(trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f))
		{
			trace_t trace2 = { 0 };
			vec3_t traceTo2 = { 0 };
			vec3_t wallRunFwd = { 0 }, wallRunAngles = { 0 };

			wallRunAngles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			AngleVectors(wallRunAngles, wallRunFwd, NULL, NULL);

			VectorMA(ps->origin, 32.0f, wallRunFwd, traceTo2);

			pm->trace(&trace2, ps->origin, mins, maxs, traceTo2, ps->clientNum, MASK_PLAYERSOLID);

			if (trace2.fraction < 1.0f &&
				DotProduct(trace2.plane.normal, wallRunFwd) <= -0.999f)
			{
				trace.fraction = 1.0f; //kick off wall
			}
		}

		// ----------------------------------------------------------------------
		// Valid wall found
		// ----------------------------------------------------------------------
		if (trace.fraction < 1.0f &&
			(trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f))
		{
			//still a vertical wall there
			if (PM_WallRunCanMove(ps) == qtrue)
			{
				// Maintain right/left movement
				if (ps->legsAnim == BOTH_WALL_RUN_RIGHT)
				{
					ucmd->rightmove = 127;
				}
				else
				{
					ucmd->rightmove = -127;
				}
			}

			if (ucmd->upmove < 0)
			{
				ucmd->upmove = 0;
			}

			// Face perpendicular to wall
			ps->viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;

			if (ps->viewEntity <= 0 || ps->viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
			}

			ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];

			// ------------------------------------------------------------------
			// Movement: forward push + wall pull
			// ------------------------------------------------------------------
			if (PM_WallRunCanMove(ps) == qtrue)
			{
				if (doMove == qtrue)
				{
					float zVel = ps->velocity[2];

					if (zVel > forceJumpStrength[FORCE_LEVEL_2] / 2.0f)
					{
						zVel = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
					}

					// Fallen Order style: hold the height (no falling down the wall), only a slight sink at the end
					if (ps->legsTimer - minWallRunTime > WALL_RUN_SINK_TIME)
					{
						if (zVel < 0.0f)
						{
							zVel = 0.0f;
						}
					}
					else if (zVel > -WALL_RUN_SINK_SPEED)
					{
						zVel = -WALL_RUN_SINK_SPEED;
					}

					//pull toward wall
					VectorScale(trace.plane.normal, -128.0f, ps->velocity);

					if (ps->legsTimer > minWallRunTime)
					{
						//force‑level‑specific forward push
						float speed = wallRunSpeedBase;

						if (ucmd->forwardmove < 0)
						{
							speed = wallRunSpeedBase - 75.0f;
						}
						else if (ucmd->forwardmove > 0)
						{
							speed = wallRunSpeedRun;
						}

						VectorMA(ps->velocity, speed, fwd, ps->velocity);
					}

					ps->velocity[2] = zVel;
				}
			}

			ucmd->forwardmove = 0;
			return qtrue;
		}

		// ----------------------------------------------------------------------
		// Wall‑run ended → play stop animation
		// ----------------------------------------------------------------------
		if (doMove == qtrue)
		{
			if (ps->legsAnim == BOTH_WALL_RUN_RIGHT)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_WALL_RUN_RIGHT_STOP,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (ps->legsAnim == BOTH_WALL_RUN_LEFT)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_WALL_RUN_LEFT_STOP,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}

	return qfalse;
}

static qboolean PM_AdjustAnglesForWallRunUpFlipAlt(const usercmd_t* ucmd)
{
	PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, ucmd);
	return qtrue;
}

// Wall-to-wall jump (Fallen Order style, as SP PM_WallRunChain): after jumping off a wall-run (the WALL_RUN_*_FLIP),
// a wall close on the side the player flies to starts a new wall-run on it, so wall-runs can be chained.
static void PM_WallRunChain(playerState_t* ps, const usercmd_t* ucmd)
{
	const int legs_anim = ps->legsAnim;
	if (legs_anim != BOTH_WALL_RUN_LEFT_FLIP && legs_anim != BOTH_WALL_RUN_RIGHT_FLIP)
	{
		return;
	}

	if (ps->groundEntityNum != ENTITYNUM_NONE
		|| ps->fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_2
		|| ucmd->forwardmove <= 0)
	{
		return;
	}

	// not while still pushing off the old wall
	if (ps->legsTimer > PM_AnimLength((animNumber_t)legs_anim) - 150)
	{
		return;
	}

	vec3_t right = { 0 }, trace_to = { 0 };
	const vec3_t fwd_angles = { 0, ps->viewangles[YAW], 0 };
	const vec3_t maxs = { ps->maxs[0], ps->maxs[1], 24 };
	const vec3_t mins = { ps->mins[0], ps->mins[1], 0 };
	trace_t trace = { 0 };

	AngleVectors(fwd_angles, NULL, right, NULL);

	// jumped off a wall on the left = flying to the right, and the other way round
	const qboolean wall_on_right = (qboolean)(legs_anim == BOTH_WALL_RUN_LEFT_FLIP);
	VectorMA(ps->origin, wall_on_right ? WALL_RUN_CHAIN_DIST : -WALL_RUN_CHAIN_DIST, right, trace_to);

	pm->trace(&trace, ps->origin, mins, maxs, trace_to, ps->clientNum, MASK_PLAYERSOLID);

	if (trace.fraction < 1.0f && trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f)
	{
		PM_SetAnim(SETANIM_BOTH, wall_on_right ? BOTH_WALL_RUN_RIGHT : BOTH_WALL_RUN_LEFT,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		if (ps->velocity[2] < 0.0f)
		{
			ps->velocity[2] = 0.0f;
		}
		PM_AddEvent(EV_JUMP);
	}
}

static qboolean PM_AdjustAngleForWallRunUp(playerState_t* ps, usercmd_t* ucmd, const qboolean doMove)
{
	if (ps->legsAnim == BOTH_FORCEWALLRUNFLIP_START)
	{
		//wall-running up
		//stick to wall, if there is one
		vec3_t fwd = { 0 }, traceTo = { 0 }, mins = { 0 }, maxs = { 0 }, fwdAngles = { 0 };
		trace_t trace = { 0 };
		const float dist = 128;

		VectorSet(mins, -15, -15, 0);
		VectorSet(maxs, 15, 15, 24);
		VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);

		AngleVectors(fwdAngles, fwd, NULL, NULL);
		VectorMA(ps->origin, dist, fwd, traceTo);
		pm->trace(&trace, ps->origin, mins, maxs, traceTo, ps->clientNum, MASK_PLAYERSOLID);
		if (trace.fraction > 0.5f)
		{
			//hmm, some room, see if there's a floor right here
			trace_t trace2 = { 0 };
			vec3_t top = { 0 }, bottom = { 0 };

			VectorCopy(trace.endpos, top);
			top[2] += pm->mins[2] * -1 + 4.0f;
			VectorCopy(top, bottom);
			bottom[2] -= 64.0f;
			pm->trace(&trace2, top, pm->mins, pm->maxs, bottom, ps->clientNum, MASK_PLAYERSOLID);
			if (!trace2.allsolid
				&& !trace2.startsolid
				&& trace2.fraction < 1.0f
				&& trace2.plane.normal[2] > 0.7f) //slope we can stand on
			{
				//cool, do the alt-flip and land on whetever it is we just scaled up
				VectorScale(fwd, 100, pm->ps->velocity);
				pm->ps->velocity[2] += 400;
				PM_SetAnim(SETANIM_BOTH, BOTH_FORCEWALLRUNFLIP_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->pm_flags |= PMF_JUMP_HELD;
				PM_AddEvent(EV_JUMP);
				ucmd->upmove = 0;
				return qfalse;
			}
		}

		if ( //ucmd->upmove <= 0 &&
			ps->legsTimer > 0 &&
			ucmd->forwardmove > 0 &&
			trace.fraction < 1.0f &&
			(trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f/*MAX_WALL_RUN_Z_NORMAL*/))
		{
			//still a vertical wall there
			//make sure there's not a ceiling above us!
			trace_t trace2 = { 0 };
			VectorCopy(ps->origin, traceTo);
			traceTo[2] += 64;
			pm->trace(&trace2, ps->origin, mins, maxs, traceTo, ps->clientNum, MASK_PLAYERSOLID);
			if (trace2.fraction < 1.0f)
			{
				//will hit a ceiling, so force jump-off right now
				//NOTE: hits any entity or clip brush in the way, too, not just architecture!
			}
			else
			{
				//all clear, keep going
				//FIXME: don't pull around 90 turns
				//FIXME: simulate stepping up steps here, somehow?
				ucmd->forwardmove = 127;
				if (ucmd->upmove < 0)
				{
					ucmd->upmove = 0;
				}
				//make me face the wall
				ps->viewangles[YAW] = vectoyaw(trace.plane.normal) + 180;
				PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
				ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
				//if ( ent->s.number || !player_locked )
				if (1) //aslkfhsakf
				{
					if (doMove)
					{
						//pull me toward the wall
						VectorScale(trace.plane.normal, -dist * trace.fraction, ps->velocity);
						//push me up
						if (ps->legsTimer > 200)
						{
							//not at end of anim yet
							const float speed = 300;
							ps->velocity[2] = speed; //preserve z velocity
						}
					}
				}
				ucmd->forwardmove = 0;
				return qtrue;
			}
		}
		//failed!
		if (doMove)
		{
			//stop it
			VectorScale(fwd, -300.0f, ps->velocity);
			ps->velocity[2] += 200;
			PM_SetAnim(SETANIM_BOTH, BOTH_FORCEWALLRUNFLIP_END, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			ps->pm_flags |= PMF_JUMP_HELD;
			PM_AddEvent(EV_JUMP);
			ucmd->upmove = 0;
		}
	}
	return qfalse;
}

#define	FORCE_LONG_LEAP_SPEED	356.0f // MP: 75% of SP's 475 (MP map sizes and play)
#define	JUMP_OFF_WALL_SPEED	200.0f
//nice...
static float BG_ForceWallJumpStrength(void)
{
	return forceJumpStrength[FORCE_LEVEL_3] / 2.5f;
}

static qboolean PM_AdjustAngleForWallJump(playerState_t* ps, usercmd_t* ucmd, const qboolean doMove)
{
	if (PM_InLedgeMove(ps->legsAnim))
	{
		//Ledge movin'  Let the ledge move function handle it.
		return qfalse;
	}
	if ((PM_InReboundJump(ps->legsAnim) || PM_InReboundHold(ps->legsAnim))
		&& (PM_InReboundJump(ps->torsoAnim) || PM_InReboundHold(ps->torsoAnim))
		|| pm->ps->pm_flags & PMF_STUCK_TO_WALL)
	{
		//hugging wall, getting ready to jump off
		//stick to wall, if there is one
		vec3_t checkDir = { 0 }, traceTo = { 0 }, mins = { 0 }, maxs = { 0 }, fwdAngles = { 0 };
		trace_t trace = { 0 };
		const float dist = 128.0f;
		float yaw_adjust = 0.0f;

		VectorSet(mins, pm->mins[0], pm->mins[1], 0);
		VectorSet(maxs, pm->maxs[0], pm->maxs[1], 24);
		VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);

		switch (ps->legsAnim)
		{
		case BOTH_FORCEWALLREBOUND_RIGHT:
		case BOTH_FORCEWALLHOLD_RIGHT:
			AngleVectors(fwdAngles, NULL, checkDir, NULL);
			yaw_adjust = -90;
			break;
		case BOTH_FORCEWALLREBOUND_LEFT:
		case BOTH_FORCEWALLHOLD_LEFT:
			AngleVectors(fwdAngles, NULL, checkDir, NULL);
			VectorScale(checkDir, -1, checkDir);
			yaw_adjust = 90;
			break;
		case BOTH_FORCEWALLREBOUND_FORWARD:
		case BOTH_FORCEWALLHOLD_FORWARD:
			AngleVectors(fwdAngles, checkDir, NULL, NULL);
			yaw_adjust = 180;
			break;
		case BOTH_FORCEWALLREBOUND_BACK:
		case BOTH_FORCEWALLHOLD_BACK:
			AngleVectors(fwdAngles, checkDir, NULL, NULL);
			VectorScale(checkDir, -1, checkDir);
			yaw_adjust = 0;
			break;
		default:
			//WTF???
			pm->ps->pm_flags &= ~PMF_STUCK_TO_WALL;
			return qfalse;
		}
		if (pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1) //must have force jump to hold walls
		{
			//uber-skillz
			if (ucmd->upmove > 0)
			{
				//hold on until you let go manually
				if (PM_InReboundHold(ps->legsAnim))
				{
					//keep holding
					if (ps->legsTimer < 150)
					{
						ps->legsTimer = 150;
					}
				}
				else
				{
					//if got to hold part of anim, play hold anim
					if (ps->legsTimer <= 300)
					{
						ps->saberHolstered = 2;
						PM_SetAnim(
							SETANIM_BOTH, BOTH_FORCEWALLRELEASE_FORWARD + (ps->legsAnim - BOTH_FORCEWALLHOLD_FORWARD),
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						ps->legsTimer = ps->torsoTimer = 150;
					}
				}
			}
		}
		VectorMA(ps->origin, dist, checkDir, traceTo);
		pm->trace(&trace, ps->origin, mins, maxs, traceTo, ps->clientNum, MASK_PLAYERSOLID);
		if (ps->legsTimer > 100 &&
			trace.fraction < 1.0f &&
			fabs(trace.plane.normal[2]) <= 0.2f)
		{
			//still a vertical wall there
			if (ucmd->upmove < 0)
			{
				ucmd->upmove = 0;
			}
			//align me to the wall
			ps->viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
			ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
			if (1)
			{
				if (doMove)
				{
					//pull me toward the wall
					VectorScale(trace.plane.normal, -128.0f, ps->velocity);
				}
			}
			ucmd->upmove = 0;
			ps->pm_flags |= PMF_STUCK_TO_WALL;
			return qtrue;
		}
		if (doMove
			&& ps->pm_flags & PMF_STUCK_TO_WALL)
		{
			//jump off
			//push off of it!
			ps->pm_flags &= ~PMF_STUCK_TO_WALL;
			ps->velocity[0] = ps->velocity[1] = 0;
			VectorScale(checkDir, -JUMP_OFF_WALL_SPEED, ps->velocity);
			ps->velocity[2] = BG_ForceWallJumpStrength();
			ps->pm_flags |= PMF_JUMP_HELD;
			ps->fd.forceJumpSound = 1; //this is a stupid thing, i should fix it.
			if (ps->origin[2] < ps->fd.forceJumpZStart)
			{
				ps->fd.forceJumpZStart = ps->origin[2];
			}
			//FIXME do I need this?

			WP_ForcePowerDrain(ps, FP_LEVITATION, 10);
			//no control for half a second
			ps->pm_flags |= PMF_TIME_KNOCKBACK;
			ps->pm_time = 500;
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
			ucmd->upmove = 127;

			if (PM_InReboundHold(ps->legsAnim))
			{
				//if was in hold pose, release now
				PM_SetAnim(SETANIM_BOTH, BOTH_FORCEWALLRELEASE_FORWARD + (ps->legsAnim - BOTH_FORCEWALLHOLD_FORWARD),
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				if (pm->ps->weapon == WP_SABER)
				{
					PM_SetAnim(SETANIM_LEGS, BOTH_FORCEJUMP2,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
				}
				else
				{
					PM_SetAnim(SETANIM_LEGS, BOTH_FORCEJUMP1,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
				}
			}
		}
	}
	ps->pm_flags &= ~PMF_STUCK_TO_WALL;
	return qfalse;
}

//The height level at which you grab ledges.  In terms of player origin
#define LEDGEGRABMAXHEIGHT		70
#define LEDGEGRABHEIGHT			52.4
#define LEDGEVERTOFFSET			LEDGEGRABHEIGHT
#define LEDGEGRABMINHEIGHT		40

//max distance you can be from the ledge for ledge grabbing to work
#define LEDGEGRABDISTANCE		40

//min distance you can be from the ledge for ledge grab to work
#define LEDGEGRABMINDISTANCE	22

//distance at which the animation grabs the ledge
#define LEDGEHOROFFSET			22.3

//ledge grab size compensation:
//cg_players scales the model about the entity origin and then raises it by 24 * (scale - 1) so the feet stay on
//the bbox floor (origin - 24).  A point that is h above the origin on a normal size model therefore ends up
//(h + 24) * scale - 24 above the origin, and a point d in front of it ends up d * scale in front of it.
//The ledge offsets above are the hand position of the normal size model, so they are converted the same way.
//The scale is ps->iModelScale (percent, 0 = normal; bots: botclass scale, NPCs: npc file "scale"), which is in the
//playerState so the server and the client prediction compute the same positions.
#define LEDGEMODELFEETOFFSET	24.0f

static float PM_LedgeModelScale(void)
{
	float scale = 0.0f;

	if (pm->ps->iModelScale <= 0 || pm->ps->iModelScale == 100)
	{
		//not scaled
		return 1.0f;
	}
	scale = pm->ps->iModelScale / 100.0f;

	if (scale < 0.1f)
	{
		return 0.1f;
	}
	if (scale > 4.0f)
	{
		return 4.0f;
	}
	return scale;
}

//height above the origin of a point that is height above the origin on a normal size model
static float PM_LedgeScaledHeight(const float height)
{
	const float scale = PM_LedgeModelScale();

	if (scale == 1.0f)
	{
		return height;
	}
	return (height + LEDGEMODELFEETOFFSET) * scale - LEDGEMODELFEETOFFSET;
}

//horizontal distance from the wall at which the scaled model's hands are on the ledge (never inside the bbox)
static float PM_LedgeScaledHorOffset(void)
{
	const float scale = PM_LedgeModelScale();
	float min_offset = 0.0f, offset = 0.0f;

	if (scale == 1.0f)
	{
		return LEDGEHOROFFSET;
	}
	min_offset = pm->maxs[0] + 1.0f;
	offset = LEDGEHOROFFSET * scale;
	return offset < min_offset ? min_offset : offset;
}

//how far in front of us the ledge may be (bigger models reach further)
static float PM_LedgeScaledDistance(void)
{
	const float scale = PM_LedgeModelScale();
	return scale > 1.0f ? LEDGEGRABDISTANCE * scale : LEDGEGRABDISTANCE;
}

//vertical climb speed factor for the pull up (bigger models have further to climb; smaller ones keep the normal
//speed so they also get up when the old, unscaled hang position had to be used)
static float PM_LedgeClimbScale(void)
{
	const float scale = PM_LedgeModelScale();
	return scale > 1.0f ? scale : 1.0f;
}

//lets go of a ledge
static void BG_LetGoofLedge(playerState_t* ps)
{
	ps->pm_flags &= ~PMF_STUCK_TO_WALL;
	ps->torsoTimer = 0;
	ps->legsTimer = 0;
}

static void PM_SetVelocityforLedgeMove(playerState_t* ps, const int anim)
{
	vec3_t fwdAngles = { 0 }, moveDir = { 0 };
	const float animationpoint = BG_GetLegsAnimPoint(ps, pm_entSelf->localAnimIndex);

	switch (anim)
	{
	case BOTH_LEDGE_GRAB_GALEN:
	case BOTH_LEDGE_HOLD_GALEN:
	case BOTH_LEDGE_HOLD_IDLE_GALEN:
	case BOTH_LEDGE_HOLD_IDLE:
	case BOTH_LEDGE_HOLD_MD9:
	case BOTH_LEDGE_GRAB_MD9:
	case BOTH_LEDGE_GRAB:
	case BOTH_LEDGE_HOLD:
		VectorClear(ps->velocity);
		return;

	case BOTH_LEDGE_LEFT_GALEN:
	case BOTH_LEDGE_LEFT_MD9:
	case BOTH_LEDGE_LEFT:
		if (animationpoint > .333f && animationpoint < .666f)
		{
			VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);
			AngleVectors(fwdAngles, NULL, moveDir, NULL);
			VectorScale(moveDir, -30, moveDir);
			VectorCopy(moveDir, ps->velocity);
		}
		else
		{
			VectorClear(ps->velocity);
		}
		break;

	case BOTH_LEDGE_RIGHT_GALEN:
	case BOTH_LEDGE_RIGHT_MD9:
	case BOTH_LEDGE_RIGHT:
		if (animationpoint > .333f && animationpoint < .666f)
		{
			VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);
			AngleVectors(fwdAngles, NULL, moveDir, NULL);
			VectorScale(moveDir, 30, moveDir);
			VectorCopy(moveDir, ps->velocity);
		}
		else
		{
			VectorClear(ps->velocity);
		}
		break;

	case BOTH_LEDGE_MERCPULL_GALEN:
	case BOTH_LEDGE_JEDIPULL:
	case BOTH_LEDGE_MERCPULL_MD9:
	case BOTH_LEDGE_MERCPULL:
		if (animationpoint > 0.8f && animationpoint < 0.925f)
		{
			vec3_t fwdAngles = { 0 };
			VectorSet(fwdAngles, 0.0f, pm->ps->viewangles[YAW], 0);
			AngleVectors(fwdAngles, moveDir, NULL, NULL);  // moveDir is forward (z ≈ 0)
			VectorScale(moveDir, 70.0f, moveDir);         // small forward nudge (tweak 30.0f)
			ps->velocity[0] = moveDir[0];
			ps->velocity[1] = moveDir[1];
			ps->velocity[2] = 154.0f * PM_LedgeClimbScale(); // keep upward velocity (scaled models climb further)
		}
		else if (animationpoint > .7f && animationpoint < .75f)
		{
			ps->velocity[0] = 0.0f;
			ps->velocity[1] = 0.0f;
			ps->velocity[2] = 26.0f * PM_LedgeClimbScale();
		}
		else if (animationpoint > .375 && animationpoint < .7)
		{
			ps->velocity[0] = 0.0f;
			ps->velocity[1] = 0.0f;
			ps->velocity[2] = 140.0f * PM_LedgeClimbScale();
		}
		else if (animationpoint < .375)
		{
			VectorSet(fwdAngles, 0.0f, pm->ps->viewangles[YAW], 0);
			AngleVectors(fwdAngles, NULL, NULL, moveDir);
			VectorScale(moveDir, 200.0f * PM_LedgeClimbScale(), moveDir);
			VectorCopy(moveDir, ps->velocity);
		}
		else
		{
			VectorClear(ps->velocity);
		}
		break;

	default:
		VectorClear(ps->velocity);
		break;
	}
}

static qboolean LedgeGrabableEntity(const int entityNum)
{
	//indicates if the given entity is an entity that can be ledgegrabbed.
	const bgEntity_t* ent = PM_BGEntForNum(entityNum);

	switch (ent->s.eType)
	{
	case ET_PLAYER:
	case ET_ITEM:
	case ET_MISSILE:
	case ET_SPECIAL:
	case ET_HOLOCRON:
	case ET_NPC:
		return qfalse;
	default:
		return qtrue;
	}
}

// =====================================================================================================================
// Modern ledge grab (g_ledgeGrabModern 1, DH 2026-12-12: "er landet nie richtig" - make it as modern games do it;
// 0 = the old one). Same rules as SP (code/game/bg_pmove.cpp).
// - the ledge: the wall ahead and its top - level, at least LEDGE_DEPTH_MIN deep, with room to stand on it. The
//   hands' window is swept over the height this move covers, so a fast fall can't skip it. The player must be going at
//   it (pushing or moving that way; the old test looked at the world X speed only - no grab when running along Y)
// - no snap: the body goes from where the hands met the ledge to the hang spot in LEDGE_ALIGN_MS and turns to the wall
// - hanging: every move the body follows the edge (distance, height, facing). Shimmy moves while the clip's reaching
//   hand comes back (ledgeShimmyLeft / Right) and stops where the ledge ends, turns a corner or something is in the way
// - pull up: the box follows the clip (root motion tables from the clip's hands and feet, ledgeMercPull / Jedi) and
//   ends standing on the top, on the ground (no landing); the cgame draws the model off the box by what the clip moves
//   itself (BG_LedgeClimbDrawOffset), so nothing pops back at the end and the feet stay on the ledge
// - the mantle (DH 2026-12-13, g_ledgeGrabModern 1; 2 = without it): a top too low to hang from - less than a body's
//   length above the floor - is climbed straight onto. It is the merc pull up entered where its box is as high above
//   the hang spot as his is now (PM_CheckMantle); the rest of the clip takes him up and over as from a hang
// - back lets go (he drops where he hangs, nothing pushes him off the wall), back + jump kicks off the wall (the wall rebound)
// - scaled models: all of it scales with the model (as the old one)
// Only playerState values and traces: the server and the client prediction make the same moves.
// =====================================================================================================================
#define LEDGE_ALIGN_MS		150		// grab: from where the hands met the ledge to the hang spot in this time
#define LEDGE_GRAB_GRACE	8.0f	// falling, the hands still catch a top this far below their window
#define LEDGE_DEPTH_MIN		16.0f	// the top must go this far back from the edge (a rail or a fence top: no grab)
#define LEDGE_TOP_STEP		4.0f	// ... and stay level within this
#define LEDGE_SHIMMY_STEP	10.0f	// one shimmy cycle moves this far along the edge (as the old shimmy)
#define LEDGE_HAND_WALL		13.0f	// the hands hold the edge this far to either side of the origin, to their outer edge:
#define LEDGE_HAND_FREE		11.0f	// the WALL set and the FREE set (their hand tags in the idles: 11.6 and 9.4)
#define LEDGE_SLIDE_SPEED	30.0f	// less than a shimmy step to the ledge's end: the hands slide there at this speed
#define LEDGE_CLIMB_UP		77.4f	// the box crosses the edge this high above the hang spot (1 over the top) ...
#define LEDGE_CLIMB_END_UP	76.4f	// ... and ends here, the feet on the top (LEDGEVERTOFFSET + 24) ...
#define LEDGE_CLIMB_END_FWD	39.1f	// ... this far past the hang spot, where the clip's last frame has the body
#define LEDGE_MANTLE_MIN_TOP	18.0f	// mantle: the top is this far above the feet or more (lower: the jump steps onto it) ...
#define LEDGE_MANTLE_RISE_MAX	40.0f	// ... and he rises no faster than this (a jump that still goes up may land on it)
#define LEDGE_MANTLE_ALIGN		160.0f	// while its box rises it comes to the hang distance at this speed ...
#define LEDGE_MANTLE_TURN		480.0f	// ... and he turns to the wall at this many degrees a second

typedef struct
{
	vec3_t face;	// the wall just under the top
	vec3_t normal;	// its normal, flat
	float top;		// the top's height
	float dist;		// origin to the wall, flat
} ledgeSpot_t;

// Root motion of the pull ups, per clip frame (offline from the Master GLA's hands and feet): the box's lift and
// forward move from the hang spot, and the lift the drawn clip wants (hands, then feet on the ledge). The box rises
// first and goes over the edge 1 above the top while the body goes forward in the clip, then sets down on the top.
// BOTH_LEDGE_MERCPULL: 40 frames; over the edge from frame 25
static const float ledgeMercPull[40][3] = { // box up, box forward, drawn clip up
	{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.7f, 0.0f, 0.7f },
	{ 2.2f, 0.0f, 2.2f },{ 4.9f, 0.0f, 4.9f },{ 8.8f, 0.0f, 8.8f },{ 13.5f, 0.0f, 13.5f },{ 18.7f, 0.0f, 18.7f },
	{ 23.8f, 0.0f, 23.8f },{ 28.1f, 0.0f, 28.1f },{ 29.9f, 0.0f, 29.9f },{ 29.9f, 0.0f, 29.9f },{ 33.7f, 0.0f, 33.7f },
	{ 43.6f, 0.0f, 43.6f },{ 50.2f, 0.0f, 50.2f },{ 57.5f, 0.0f, 57.5f },{ 66.5f, 0.0f, 66.5f },{ 74.6f, 0.0f, 74.6f },
	{ 77.4f, 0.0f, 79.2f },{ 77.4f, 0.7f, 79.1f },{ 77.4f, 1.5f, 78.9f },{ 77.4f, 2.3f, 78.8f },{ 77.4f, 2.8f, 78.8f },
	{ 77.4f, 3.3f, 78.9f },{ 77.4f, 5.0f, 79.0f },{ 77.4f, 10.3f, 79.1f },{ 77.4f, 18.6f, 79.2f },{ 77.4f, 25.9f, 79.2f },
	{ 77.4f, 31.1f, 79.3f },{ 77.4f, 35.3f, 79.3f },{ 77.4f, 38.0f, 79.4f },{ 77.4f, 39.0f, 79.1f },{ 76.4f, 39.1f, 78.8f },
};
// BOTH_LEDGE_JEDIPULL: 46 frames (a flip, no hands or feet on anything from frame 22 to 37); over the edge from frame 32
static const float ledgeJediPull[46][3] = { // box up, box forward, drawn clip up
	{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f },{ 0.1f, 0.0f, 0.1f },
	{ 0.4f, 0.0f, 0.4f },{ 0.5f, 0.0f, 0.5f },{ 1.1f, 0.0f, 1.1f },{ 3.8f, 0.0f, 3.8f },{ 8.4f, 0.0f, 8.4f },
	{ 14.0f, 0.0f, 14.0f },{ 19.3f, 0.0f, 19.3f },{ 22.9f, 0.0f, 22.9f },{ 26.1f, 0.0f, 26.1f },{ 32.9f, 0.0f, 32.9f },
	{ 42.4f, 0.0f, 42.4f },{ 47.5f, 0.0f, 47.5f },{ 47.9f, 0.0f, 47.9f },{ 49.1f, 0.0f, 49.1f },{ 50.9f, 0.0f, 50.9f },
	{ 53.4f, 0.0f, 53.4f },{ 56.2f, 0.0f, 56.2f },{ 59.5f, 0.0f, 59.5f },{ 63.0f, 0.0f, 63.0f },{ 66.7f, 0.0f, 66.7f },
	{ 70.4f, 0.0f, 70.4f },{ 74.0f, 0.0f, 74.0f },{ 77.4f, 0.0f, 77.5f },{ 77.4f, 2.3f, 80.8f },{ 77.4f, 4.5f, 83.6f },
	{ 77.4f, 9.6f, 86.1f },{ 77.4f, 14.6f, 87.9f },{ 77.4f, 20.0f, 89.1f },{ 77.4f, 26.9f, 89.5f },{ 77.4f, 33.8f, 89.6f },
	{ 77.4f, 37.5f, 89.5f },{ 77.4f, 38.3f, 89.6f },{ 77.4f, 38.7f, 89.6f },{ 77.4f, 39.0f, 89.5f },{ 77.4f, 39.1f, 89.5f },
	{ 76.4f, 39.1f, 89.5f },
};
// shimmy: the reaching hand comes back while the body follows it (0..1 of LEDGE_SHIMMY_STEP per cycle)
static const float ledgeShimmyLeft[41] = { // BOTH_LEDGE_LEFT: the left hand reaches 6.4 out by frame 16
	0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f,
	0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.01f, 0.02f, 0.06f,
	0.10f, 0.15f, 0.21f, 0.26f, 0.31f, 0.37f, 0.41f, 0.47f, 0.52f, 0.58f,
	0.62f, 0.67f, 0.72f, 0.77f, 0.82f, 0.86f, 0.91f, 0.94f, 0.98f, 0.99f,
	1.00f,
};
static const float ledgeShimmyRight[41] = { // BOTH_LEDGE_RIGHT: the right hand reaches 6.9 out by frame 13
	0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f,
	0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.01f, 0.03f, 0.06f, 0.09f, 0.13f,
	0.17f, 0.21f, 0.26f, 0.31f, 0.36f, 0.41f, 0.47f, 0.53f, 0.59f, 0.64f,
	0.69f, 0.74f, 0.79f, 0.83f, 0.87f, 0.91f, 0.94f, 0.97f, 0.99f, 0.99f,
	1.00f,
};

// a value of a per-frame table at q = 0..1 through the clip (between frames: linear)
static float BG_LedgeTable(const float* tab, const int stride, const int frames, const float q)
{
	const float f = q * (frames - 1);
	const int i = (int)f;

	if (q <= 0.0f)
	{
		return tab[0];
	}
	if (i >= frames - 1)
	{
		return tab[(frames - 1) * stride];
	}
	return tab[i * stride] + (tab[(i + 1) * stride] - tab[i * stride]) * (f - i);
}

// ---------------------------------------------------------------------------------------------------------------------
// The two ledge sets (DH 2026-12-13; clips from Mixamo on the JKA rig): WALL - the feet on the wall under the ledge -
// and FREE - hanging free, for a ledge with no wall under it (an overhang, a bridge, a beam). Which one: two lines from
// the hang spot into the wall, at the WALL set's balls of the feet and at its knees (PM_LedgeWallUnder), looked at
// again whenever the hang pose starts, a shimmy step starts or he pulls up - the set changes where the wall under the
// ledge ends. The set is told by the legs anim, nothing else is kept. The hang poses loop until he shimmies, climbs or
// lets go. The grab: one of the sets' own four (below), else the one there was. A set without the clips plays the one
// set there was. Galen's style plays its own versions of the sets (the blades turned round; BOTH_LEDGE_WALL_IDLE_GALEN
// ... take the plain clips' place in his style's copy of the Master set), and the one set there was without them.
// The sets' climbs have no root motion of their own and their lengths differ a lot (1.2 s and 3.9 s): the box rises
// LEDGE_CLIMB_END_UP while the clip goes through its 'up' part and then goes 'fwd' over the edge in its 'fwd' part,
// each at a steady pace. (The old pull ups: tables per frame, and the drawn clip moves forward by itself.)
// ---------------------------------------------------------------------------------------------------------------------
#define LEDGE_SET_FEET		5.0f	// the WALL set's balls of the feet are this far above the hang origin ...
#define LEDGE_SET_KNEES		21.0f	// ... its knees here ...
#define LEDGE_SET_REACH		14.0f	// ... and the FREE set swings this far in behind the wall's face
#define LEDGE_SET_GRAB_BLEND	300		// msec from the old grab clip to the WALL hang pose (the legs swing to the wall) ...
#define LEDGE_SET_FREE_BLEND	200		// ... and between the FREE set's clips, and out of a climb that ends crouched

typedef struct
{
	int anim;
	float up0, up1;			// 0..1 through the clip: the box rises between these ...
	float fwd, fwd0, fwd1;	// ... and goes this far past the hang spot between these
} ledgeClimb_t;

static const ledgeClimb_t ledgeClimbs[3] = {
	{ BOTH_LEDGE_WALL_CLIMB, 0.12f, 0.53f, 29.3f, 0.53f, 0.91f },	// 35 frames, ends crouched on the edge
	{ BOTH_LEDGE_FREE_CLIMB1, 0.12f, 0.90f, 43.4f, 0.90f, 0.98f },	// 117 frames, ends standing
	{ BOTH_LEDGE_FREE_CLIMB2, 0.17f, 0.65f, 31.5f, 0.70f, 0.93f },	// 116 frames, ends crouched
};

// The sets' own grabs (DH 2026-12-14: a heavier grab after a big jump than after a small one; clips from Mixamo on the
// JKA rig, the hands on the edge from the first frame). A small one and a big one per set, each ends in the first
// frame of its set's hang pose - nothing to blend there. Which set: the wall under the ledge at the hang spot, as for
// the hang pose. Small or big: how fast he meets the ledge - his speed into the wall and his fall, a rise does not
// count - against g_ledgeGrabBigSpeed (0: never the big one). The clips are longer than the old grab (1.0 to 1.8 s,
// the old one 0.75 s): from 'free_ms' on, both hands hold the edge and a grab counts as hanging - he shimmies, pulls
// up, lets go or kicks off out of it (a blend of LEDGE_SET_GRAB_BLEND). The grab there was (BOTH_LEDGE_GRAB) is
// played by an animation set without all four clips, and at a FREE ledge with something where the FREE grabs' legs
// swing (they go further in behind the wall's face than the hang pose). Galen's style: his own versions, as the sets.
typedef struct
{
	int anim;
	int idle;		// the hang pose it ends in
	int free_ms;	// both hands hold the edge from here on
} ledgeGrab_t;

static const ledgeGrab_t ledgeGrabs[4] = {
	{ BOTH_LEDGE_WALL_GRAB, BOTH_LEDGE_WALL_IDLE, 930 },		// 37 frames, 1.20 s: the hands go on the top, then hold the edge
	{ BOTH_LEDGE_WALL_BIG_GRAB, BOTH_LEDGE_WALL_IDLE, 750 },	// 32 frames, 1.03 s: he falls onto the edge
	{ BOTH_LEDGE_FREE_GRAB, BOTH_LEDGE_FREE_IDLE, 1070 },		// 54 frames, 1.77 s
	{ BOTH_LEDGE_FREE_BIG_GRAB, BOTH_LEDGE_FREE_IDLE, 750 },	// 42 frames, 1.37 s: a run-up, the legs swing through
};
#define LEDGE_GRAB_SWING		28.5f	// the FREE grabs' feet swing this far in behind the wall's face ...
#define LEDGE_GRAB_SWING_LOW	-22.0f	// ... from here above the hang origin (the box's bottom) up to the knees

static const ledgeGrab_t* BG_LedgeSetGrab(const int anim)
{
	int i;

	for (i = 0; i < 4; i++)
	{
		if (ledgeGrabs[i].anim == anim)
		{
			return &ledgeGrabs[i];
		}
	}
	return NULL;
}

// a shimmy step of the WALL set: the box along the edge per clip frame, 0..1 of the step (it keeps the holding hand
// where it is; the FREE set's steps go at a steady pace)
static const float ledgeWallLeft[36] = { // BOTH_LEDGE_WALL_LEFT: 17.56 in the cycle
	0.000f, 0.033f, 0.070f, 0.106f, 0.142f, 0.176f, 0.211f, 0.244f, 0.269f, 0.286f,
	0.302f, 0.321f, 0.343f, 0.355f, 0.354f, 0.391f, 0.432f, 0.474f, 0.511f, 0.539f,
	0.562f, 0.585f, 0.611f, 0.640f, 0.670f, 0.695f, 0.719f, 0.739f, 0.767f, 0.804f,
	0.846f, 0.886f, 0.923f, 0.953f, 0.977f, 1.000f,
};
static const float ledgeWallRight[36] = { // BOTH_LEDGE_WALL_RIGHT: 17.43 in the cycle
	0.000f, 0.032f, 0.067f, 0.102f, 0.133f, 0.158f, 0.182f, 0.207f, 0.227f, 0.244f,
	0.262f, 0.284f, 0.309f, 0.328f, 0.329f, 0.368f, 0.412f, 0.456f, 0.493f, 0.523f,
	0.546f, 0.567f, 0.593f, 0.622f, 0.654f, 0.683f, 0.709f, 0.731f, 0.761f, 0.799f,
	0.841f, 0.883f, 0.920f, 0.951f, 0.976f, 1.000f,
};

typedef struct
{
	int anim;
	float side;			// -1 to his left, 1 to his right
	float step;			// the box goes this far along the edge in one cycle
	const float* tab;	// 0..1 of it per clip frame (NULL: at a steady pace)
	int frames;
} ledgeShimmy_t;

static const ledgeShimmy_t ledgeShimmies[6] = {
	{ BOTH_LEDGE_LEFT, -1.0f, LEDGE_SHIMMY_STEP, ledgeShimmyLeft, 41 },
	{ BOTH_LEDGE_RIGHT, 1.0f, LEDGE_SHIMMY_STEP, ledgeShimmyRight, 41 },
	{ BOTH_LEDGE_WALL_LEFT, -1.0f, 17.56f, ledgeWallLeft, 36 },
	{ BOTH_LEDGE_WALL_RIGHT, 1.0f, 17.43f, ledgeWallRight, 36 },
	{ BOTH_LEDGE_FREE_LEFT, -1.0f, 12.74f, NULL, 0 },
	{ BOTH_LEDGE_FREE_RIGHT, 1.0f, 13.50f, NULL, 0 },
};

static const ledgeShimmy_t* BG_LedgeShimmy(const int anim)
{
	const int base = BG_UnstyleAnim(anim);
	int i;

	for (i = 0; i < 6; i++)
	{
		if (ledgeShimmies[i].anim == base)
		{
			return &ledgeShimmies[i];
		}
	}
	return NULL;
}

static float BG_LedgeShimmyAt(const ledgeShimmy_t* sh, const float q)
{
	return sh->tab ? BG_LedgeTable(sh->tab, 1, sh->frames, q) : Com_Clamp(0.0f, 1.0f, q);
}

static const ledgeClimb_t* BG_LedgeSetClimb(const int anim)
{
	int i;

	for (i = 0; i < 3; i++)
	{
		if (ledgeClimbs[i].anim == anim)
		{
			return &ledgeClimbs[i];
		}
	}
	return NULL;
}

// a climb of the sets (the cgame: these end on their origin and blend into what comes next)
qboolean BG_LedgeSetClimbAnim(const int anim)
{
	return BG_LedgeSetClimb(anim) ? qtrue : qfalse;
}

// the cgame's blend into a clip of the sets where the usual 100 msec show a jump (0: the usual)
int BG_LedgeSetBlend(const int old_anim, const int new_anim)
{
	const qboolean new_free = new_anim >= BOTH_LEDGE_FREE_IDLE && new_anim <= BOTH_LEDGE_FREE_CLIMB2 ? qtrue : qfalse;
	const qboolean old_free = old_anim >= BOTH_LEDGE_FREE_IDLE && old_anim <= BOTH_LEDGE_FREE_CLIMB2 ? qtrue : qfalse;
	const ledgeGrab_t* grab = BG_LedgeSetGrab(old_anim);

	if (grab)
	{
		// a grab of the sets ends in its hang pose (the same frame); left before its end - a shimmy, a climb, the other
		// set's pose, he lets go - it blends as the old grab
		return new_anim == grab->idle ? 0 : LEDGE_SET_GRAB_BLEND;
	}
	if (new_anim == BOTH_LEDGE_WALL_IDLE && BG_UnstyleAnim(old_anim) == BOTH_LEDGE_GRAB)
	{
		return LEDGE_SET_GRAB_BLEND;
	}
	if (new_free && (old_free || PM_InLedgeMove(old_anim)) || old_free && PM_InLedgeMove(new_anim)
		|| BG_LedgeSetClimbAnim(old_anim) && !PM_InLedgeMove(new_anim))
	{
		return LEDGE_SET_FREE_BLEND;
	}
	return 0;
}

static const float* BG_LedgePullTable(const int anim, int* frames)
{
	switch (BG_UnstyleAnim(anim))
	{
	case BOTH_LEDGE_JEDIPULL:
		*frames = 46;
		return &ledgeJediPull[0][0];
	case BOTH_LEDGE_MERCPULL:
		*frames = 40;
		return &ledgeMercPull[0][0];
	default:
		*frames = 0;
		return NULL;
	}
}

// how far through a pull up (0..1) its box is 'up' (model units) above the hang spot: where the mantle enters the clip
static float BG_LedgePullProgressAt(const float* tab, const int frames, const float up)
{
	int i;

	for (i = 0; i < frames - 1; i++)
	{
		if (tab[(i + 1) * 3] > up)
		{
			const float span = tab[(i + 1) * 3] - tab[i * 3];
			return (i + (span > 0.0f ? Com_Clamp(0.0f, 1.0f, (up - tab[i * 3]) / span) : 0.0f)) / (frames - 1);
		}
	}
	return 1.0f;
}

// where a pull up is at q = 0..1 through its clip, from the hang spot (model units): at[0] the box up, at[1] the box
// forward, and where the drawn clip wants its origin: at[2] up, at[3] forward. An old pull up moves the body forward by
// itself (at[3] 0); a climb of the sets stays on its origin, so that goes with the box - but for the 1 the box clears
// the edge by on its way over it (it sets down behind the 'fwd' part).
static qboolean BG_LedgePullAt(const int anim, const float q, float* at)
{
	int frames = 0;
	const float* tab = BG_LedgePullTable(anim, &frames);
	const ledgeClimb_t* climb = tab ? NULL : BG_LedgeSetClimb(anim);

	at[0] = at[1] = at[2] = at[3] = 0.0f;
	if (tab)
	{
		at[0] = BG_LedgeTable(tab, 3, frames, q);
		at[1] = BG_LedgeTable(tab + 1, 3, frames, q);
		at[2] = BG_LedgeTable(tab + 2, 3, frames, q);
		return qtrue;
	}
	if (climb)
	{
		const float up = Com_Clamp(0.0f, 1.0f, (q - climb->up0) / (climb->up1 - climb->up0));
		const float fwd = Com_Clamp(0.0f, 1.0f, (q - climb->fwd0) / (climb->fwd1 - climb->fwd0));
		const float down = Com_Clamp(0.0f, 1.0f, (q - climb->fwd1) / (1.0f - climb->fwd1));

		at[0] = LEDGE_CLIMB_UP * up - (LEDGE_CLIMB_UP - LEDGE_CLIMB_END_UP) * down;
		at[1] = climb->fwd * fwd;
		at[2] = LEDGE_CLIMB_END_UP * up;
		at[3] = at[1];
		return qtrue;
	}
	return qfalse;
}

qboolean BG_LedgePullAnim(const int anim)
{
	int frames = 0;
	return BG_LedgePullTable(anim, &frames) || BG_LedgeSetClimb(anim) ? qtrue : qfalse;
}

// cgame (modern ledge grab): how far to draw the model off its origin in a pull up, q = 0..1 through the clip - the
// box goes its own way (up, then over the edge), the drawn clip keeps its hands and feet on the ledge
void BG_LedgeClimbDrawOffset(const int anim, const float q, const float scale, float* up, float* fwd)
{
	float at[4] = { 0 };

	*up = *fwd = 0.0f;
	if (!BG_LedgePullAt(anim, q, at))
	{
		return;
	}
	*up = (at[2] - at[0]) * scale;
	*fwd = (at[3] - at[1]) * scale;
}

static qboolean PM_LedgeModern(void)
{
	return g_ledgeGrabModern.integer ? qtrue : qfalse;
}

// (g_ledgeGrabModern 2: the modern ledge grab without the mantle)
static qboolean PM_LedgeMantleOn(void)
{
	return g_ledgeGrabModern.integer == 1 ? qtrue : qfalse;
}

// the box the ledge moves trace with: the standing box of PM_CheckDuck. The hold and the pull up run before
// PM_CheckDuck, when the server's pm->mins / maxs are not set yet (the prediction's still have the last move's)
static float PM_LedgeHalfWidth(void)
{
	float half_width = 8.0f;
	int stand = 0, crouch = 0;

	if (pm->gametype != GT_SIEGE && pm->ps->clientNum < MAX_CLIENTS)
	{
		BG_ClassCreatureSize(pm->ps->botclass, &half_width, &stand, &crouch);
	}
	return half_width;
}

static void PM_LedgeBoxTrace(trace_t* tr, const vec3_t from, const vec3_t to)
{
	const float half_width = PM_LedgeHalfWidth();
	vec3_t mins = { 0 }, maxs = { 0 };

	VectorSet(mins, -half_width, -half_width, MINS_Z);
	VectorSet(maxs, half_width, half_width, pm->ps->standheight > 0 ? pm->ps->standheight : DEFAULT_MAXS_2);
	pm->trace(tr, from, mins, maxs, to, pm->ps->clientNum, MASK_PLAYERSOLID);
}

// distance from the wall at which the (scaled) model's hands are on the ledge - never inside the box. The box does
// not turn with him: at a wall that runs at a slant across the map's axes its corner comes first, and it needs up to
// 1.41 half widths of room. (2026-12-14, DH at the turned crate of duel_hangar: SP's box is 16 wide and stops 22.6
// from a wall at 45 degrees, the hang spot was 22.3 from it - in the wall, so nothing between about 35 and 55
// degrees could be hung on.)
static float PM_LedgeHangOffset(const vec3_t normal)
{
	const float scale = PM_LedgeModelScale();
	const float min_offset = PM_LedgeHalfWidth() * ((float)fabs(normal[0]) + (float)fabs(normal[1])) + 1.0f;
	const float offset = LEDGEHOROFFSET * scale;

	return offset < min_offset ? min_offset : offset;
}

// how far below the top the box hangs (the scaled model's hands on it)
static float PM_LedgeHangHeight(void)
{
	return PM_LedgeScaledHeight(LEDGEVERTOFFSET);
}

// the two sets: his animation set has all nine clips (a set without them - a Master set before 2026-12-13 - plays
// the old clips). A style with a hang pose of its own (Galen's: the blades turned round) plays the sets only in
// its own versions of all nine (its style's copy of the Master set has them), else its old clips
static qboolean PM_LedgeHasClips(const int first, const int last)
{
	int i;

	if (!pm->animations)
	{
		return qfalse;
	}
	// (SJE has no MD9 animation styles: no style plays its own versions - own stays qfalse)
	for (i = first; i <= last; i++)
	{
		if (pm->animations[i].numFrames < 2)
		{
			return qfalse;
		}
	}
	return qtrue;
}

static qboolean PM_LedgeSetsOn(void)
{
	return PM_LedgeHasClips(BOTH_LEDGE_WALL_IDLE, BOTH_LEDGE_FREE_CLIMB2);
}

// the sets' own grabs: all four of them too
static qboolean PM_LedgeGrabsOn(void)
{
	return PM_LedgeSetsOn() && PM_LedgeHasClips(BOTH_LEDGE_WALL_GRAB, BOTH_LEDGE_FREE_BIG_GRAB) ? qtrue : qfalse;
}

// What is a wall under a ledge: all he cannot go through but a body standing there - and the box of a crate (a solid
// thing that is no figure counts as a body to a trace: CONTENTS_THINGBOX meets it). 2026-12-19, DH: on a crate the game
// had made a thing (duel_hangar) he hung with the FREE set, his legs inside the crate. As SP.
#define LEDGE_WALL_MASK ((pm->tracemask & ~CONTENTS_BODY) | CONTENTS_THINGBOX)

// a wall under the ledge for the WALL set's feet: from the hang spot into the wall, at the balls of its feet and at its
// knees, as far as the FREE set swings in behind the wall's face (a body standing there is no wall)
static qboolean PM_LedgeWallUnder(const vec3_t hang, const vec3_t normal)
{
	const float reach = PM_LedgeHangOffset(normal) + LEDGE_SET_REACH * PM_LedgeModelScale();
	int i;

	for (i = 0; i < 2; i++)
	{
		trace_t tr;
		vec3_t from = { 0 }, to = { 0 };

		VectorCopy(hang, from);
		from[2] += PM_LedgeScaledHeight(i ? LEDGE_SET_KNEES : LEDGE_SET_FEET);
		VectorMA(from, -reach, normal, to);
		pm->trace(&tr, from, NULL, NULL, to, pm->ps->clientNum, LEDGE_WALL_MASK);
		if (tr.startsolid || tr.fraction < 1.0f)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// something where the FREE grabs' legs swing: they go further in behind the wall's face than the FREE hang pose
static qboolean PM_LedgeSwingBlocked(const vec3_t hang, const vec3_t normal)
{
	static const float heights[4] = { LEDGE_GRAB_SWING_LOW, -8.0f, LEDGE_SET_FEET, LEDGE_SET_KNEES };
	const float reach = PM_LedgeHangOffset(normal) + LEDGE_GRAB_SWING * PM_LedgeModelScale();
	int i;

	for (i = 0; i < 4; i++)
	{
		trace_t tr;
		vec3_t from = { 0 }, to = { 0 };

		VectorCopy(hang, from);
		from[2] += PM_LedgeScaledHeight(heights[i]);
		VectorMA(from, -reach, normal, to);
		pm->trace(&tr, from, NULL, NULL, to, pm->ps->clientNum, LEDGE_WALL_MASK);
		if (tr.startsolid || tr.fraction < 1.0f)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the grab for the ledge he hangs on at 'hang', by the speed he meets it with (asked before the grab stops him)
static int PM_LedgeGrabAnim(const vec3_t hang, const vec3_t normal)
{
	if (PM_LedgeGrabsOn())
	{
		const float into = -(pm->ps->velocity[0] * normal[0] + pm->ps->velocity[1] * normal[1]);
		const float fall = -pm->ps->velocity[2];
		const float speed = (float)sqrt((into > 0.0f ? into * into : 0.0f) + (fall > 0.0f ? fall * fall : 0.0f));
		const qboolean big = g_ledgeGrabBigSpeed.value > 0.0f && speed >= g_ledgeGrabBigSpeed.value ? qtrue : qfalse;

		if (PM_LedgeWallUnder(hang, normal))
		{
			return big ? BOTH_LEDGE_WALL_BIG_GRAB : BOTH_LEDGE_WALL_GRAB;
		}
		if (!PM_LedgeSwingBlocked(hang, normal))
		{
			return big ? BOTH_LEDGE_FREE_BIG_GRAB : BOTH_LEDGE_FREE_GRAB;
		}
	}
	return BOTH_LEDGE_GRAB;
}

// the hang pose there (the sets' loop on; set again while it plays, it is not started again)
static int PM_LedgeHoldAnim(const vec3_t hang, const vec3_t normal)
{
	if (PM_LedgeSetsOn())
	{
		return PM_LedgeWallUnder(hang, normal) ? BOTH_LEDGE_WALL_IDLE : BOTH_LEDGE_FREE_IDLE;
	}
	return BOTH_LEDGE_HOLD;
}

static qboolean PM_LedgeHolding(const int anim)
{
	return anim == BOTH_LEDGE_HOLD || anim == BOTH_LEDGE_HOLD_IDLE || anim == BOTH_LEDGE_WALL_IDLE
		|| anim == BOTH_LEDGE_FREE_IDLE ? qtrue : qfalse;
}

// a shimmy step there, to his left (-1) or right
static int PM_LedgeShimmyAnim(const vec3_t hang, const vec3_t normal, const int side)
{
	if (!PM_LedgeSetsOn())
	{
		return side < 0 ? BOTH_LEDGE_LEFT : BOTH_LEDGE_RIGHT;
	}
	if (PM_LedgeWallUnder(hang, normal))
	{
		return side < 0 ? BOTH_LEDGE_WALL_LEFT : BOTH_LEDGE_WALL_RIGHT;
	}
	return side < 0 ? BOTH_LEDGE_FREE_LEFT : BOTH_LEDGE_FREE_RIGHT;
}

// the pull up there (as the old one: the jedi's with the saber off, else the merc's; the WALL set has one for both)
static int PM_LedgePullUpAnim(const playerState_t* ps, const vec3_t hang, const vec3_t normal)
{
	const qboolean jedi = ps->weapon == WP_SABER && BG_SabersOff(ps) ? qtrue : qfalse;

	if (!PM_LedgeSetsOn())
	{
		return jedi ? BOTH_LEDGE_JEDIPULL : BOTH_LEDGE_MERCPULL;
	}
	if (PM_LedgeWallUnder(hang, normal))
	{
		return BOTH_LEDGE_WALL_CLIMB;
	}
	return jedi ? BOTH_LEDGE_FREE_CLIMB1 : BOTH_LEDGE_FREE_CLIMB2;
}

// how far past the hang spot a pull up ends (model units); anim -1: the furthest he may get from there
static float PM_LedgePullEndFwd(const int anim, const vec3_t hang, const vec3_t normal)
{
	const ledgeClimb_t* climb = BG_LedgeSetClimb(anim);

	if (climb)
	{
		return climb->fwd;
	}
	if (anim < 0 && PM_LedgeSetsOn())
	{
		return PM_LedgeWallUnder(hang, normal) ? ledgeClimbs[0].fwd : ledgeClimbs[1].fwd;
	}
	return LEDGE_CLIMB_END_FWD;
}

// 0..1 through the legs anim (a held anim's timer counts down from (frames - 1) * frame time), msec later
static float PM_LedgeAnimProgress(const playerState_t* ps, const int msec)
{
	float dur;

	if (!pm->animations || ps->legsAnim < 0 || ps->legsAnim >= MAX_TOTALANIMATIONS)
	{
		return 1.0f;
	}
	dur = (pm->animations[ps->legsAnim].numFrames - 1) * fabs((float)pm->animations[ps->legsAnim].frameLerp);
	if (dur <= 0.0f)
	{
		return 1.0f;
	}
	return Com_Clamp(0.0f, 1.0f, (dur - ps->legsTimer + msec) / dur);
}

// a grab of the sets, so far through it that both hands hold the edge: it counts as hanging
static qboolean PM_LedgeGrabFree(const playerState_t* ps, const ledgeGrab_t* grab)
{
	if (!pm->animations || ps->legsAnim < 0 || ps->legsAnim >= MAX_TOTALANIMATIONS)
	{
		return qtrue;
	}
	return (pm->animations[ps->legsAnim].numFrames - 1) * fabs((float)pm->animations[ps->legsAnim].frameLerp)
		- ps->legsTimer >= grab->free_ms ? qtrue : qfalse;
}

// the ledge of the wall a trace ahead has met ('wall'): its top lo..hi above the origin, deep and level enough to be held
static qboolean PM_LedgeAt(const vec3_t origin, const vec3_t dir, const float lo, const float hi, const trace_t* wall,
	ledgeSpot_t* ls)
{
	trace_t tr;
	vec3_t from = { 0 }, to = { 0 }, in = { 0 };
	const float reach = PM_LedgeScaledDistance();

	// its top: down from the top of the window, just inside the wall
	VectorMA(wall->endpos, 1.0f, dir, in);
	VectorSet(from, in[0], in[1], origin[2] + hi);
	VectorSet(to, in[0], in[1], origin[2] + lo);
	pm->trace(&tr, from, NULL, NULL, to, pm->ps->clientNum, pm->tracemask);
	if (tr.startsolid || tr.fraction >= 1.0f || tr.plane.normal[2] < 0.7f || !LedgeGrabableEntity(tr.entityNum))
	{
		return qfalse;
	}
	ls->top = tr.endpos[2];
	// the wall just under the top: where the hands go, and which way it faces
	VectorSet(from, origin[0], origin[1], ls->top - 1.0f);
	VectorMA(from, reach + 8.0f, dir, to);
	pm->trace(&tr, from, NULL, NULL, to, pm->ps->clientNum, pm->tracemask);
	if (tr.startsolid || tr.fraction >= 1.0f || fabs(tr.plane.normal[2]) > 0.3f || !LedgeGrabableEntity(tr.entityNum))
	{
		return qfalse;
	}
	VectorCopy(tr.endpos, ls->face);
	VectorSet(ls->normal, tr.plane.normal[0], tr.plane.normal[1], 0.0f);
	VectorNormalize(ls->normal);
	if (DotProduct(ls->normal, dir) > -0.5f)
	{
		// a wall at a slant: not one we are facing
		return qfalse;
	}
	ls->dist = (origin[0] - ls->face[0]) * ls->normal[0] + (origin[1] - ls->face[1]) * ls->normal[1];
	// deep enough: the top goes on behind the edge (a rail, a fence top or a thin wall can't be hung on)
	VectorMA(ls->face, -LEDGE_DEPTH_MIN, ls->normal, from);
	VectorCopy(from, to);
	from[2] = ls->top + LEDGE_TOP_STEP + 1.0f;
	to[2] = ls->top - LEDGE_TOP_STEP;
	pm->trace(&tr, from, NULL, NULL, to, pm->ps->clientNum, pm->tracemask);
	return !tr.startsolid && tr.fraction < 1.0f && tr.plane.normal[2] >= 0.7f ? qtrue : qfalse;
}

// the ledge ahead (dir: flat, unit) with its top lo..hi above the origin, deep and level enough to be held.
// The wall is looked for straight ahead at the bottom of the window, then half way up (a wall that leans back below the
// top), then with a line from the bottom of the window to its top, moved ahead: a shelf, a board or a thin platform has
// nothing at those two heights. (2026-12-13, the team on kejim_post's shelves - 8 thick: the grab found one by chance of
// the middle line, the next move's narrower window did not, and he was let go again, pushed off the wall.)
static qboolean PM_LedgeFind(const vec3_t origin, const vec3_t dir, const float lo, const float hi, ledgeSpot_t* ls)
{
	trace_t tr;
	vec3_t from = { 0 }, to = { 0 }, mins = { 0 }, maxs = { 0 };
	const float reach = PM_LedgeScaledDistance();
	int i;

	for (i = 0; i < 3; i++)
	{
		VectorCopy(origin, from);
		from[2] += i == 1 ? (lo + hi) * 0.5f : lo;
		VectorMA(from, reach, dir, to);
		maxs[2] = i == 2 ? hi - lo : 0.0f;
		pm->trace(&tr, from, i == 2 ? mins : NULL, i == 2 ? maxs : NULL, to, pm->ps->clientNum, pm->tracemask);
		if (tr.fraction < 1.0f && !tr.startsolid && LedgeGrabableEntity(tr.entityNum) && PM_LedgeAt(origin, dir, lo, hi, &tr, ls))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// where the box hangs from this ledge (the hands on it), level with the origin along the wall
static void PM_LedgeHangSpot(const vec3_t origin, const ledgeSpot_t* ls, vec3_t hang)
{
	VectorMA(origin, PM_LedgeHangOffset(ls->normal) - ls->dist, ls->normal, hang);
	hang[2] = ls->top - PM_LedgeHangHeight();
}

// room to pull up from the hang spot (the mantle: from from_up above it): up, over the edge, and a floor to stand on
// (end_fwd: how far past the hang spot the pull up ends, PM_LedgePullEndFwd)
static qboolean PM_LedgeRoomToClimb(const vec3_t hang, const ledgeSpot_t* ls, const float from_up, const float end_fwd)
{
	trace_t tr;
	vec3_t from = { 0 }, up = { 0 }, over = { 0 }, down = { 0 };
	const float scale = PM_LedgeModelScale();

	VectorCopy(hang, from);
	from[2] += from_up;
	VectorCopy(hang, up);
	up[2] += LEDGE_CLIMB_UP * scale;
	PM_LedgeBoxTrace(&tr, from, up);
	if (tr.startsolid || tr.fraction < 1.0f)
	{
		return qfalse;
	}
	VectorMA(up, -end_fwd * scale, ls->normal, over);
	PM_LedgeBoxTrace(&tr, up, over);
	if (tr.startsolid || tr.fraction < 1.0f)
	{
		return qfalse;
	}
	VectorCopy(over, down);
	down[2] -= (LEDGE_CLIMB_UP - LEDGE_CLIMB_END_UP) * scale + LEDGE_TOP_STEP;
	PM_LedgeBoxTrace(&tr, over, down);
	return !tr.startsolid && tr.fraction < 1.0f && tr.plane.normal[2] >= 0.7f ? qtrue : qfalse;
}

// moves the box (no gravity, no velocity left over) as far as it can go
static void PM_LedgeMoveBox(playerState_t* ps, const vec3_t move)
{
	trace_t tr;
	vec3_t to = { 0 };

	VectorClear(ps->velocity);
	if (VectorLengthSquared(move) < 0.0001f)
	{
		return;
	}
	VectorAdd(ps->origin, move, to);
	PM_LedgeBoxTrace(&tr, ps->origin, to);
	if (!tr.startsolid && !tr.allsolid)
	{
		VectorCopy(tr.endpos, ps->origin);
	}
}

// lets go and falls (the hang pose stayed on all the way down, and as a ledge anim it kept him from grabbing the ledge
// again on the way down). He drops where he hangs - his box is clear of the wall there. (Until 2026-12-13 with a push of
// 60 off the wall; DH: "ich verstehe nicht warum es ein abstossen im generellen gibt" - a ledge lost over a floor threw
// him back off that floor. Back + jump is the kick off the wall.)
static void PM_LedgeLetGoModern(playerState_t* ps)
{
	BG_LetGoofLedge(ps);
	PM_SetAnim(SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_OVERRIDE);
	VectorClear(ps->velocity);
}

// how far to either side of the origin the hands hold the edge, to their outer edge
static float PM_LedgeHandSide(const vec3_t hang, const vec3_t normal)
{
	if (!PM_LedgeSetsOn())
	{
		// (the old clips: as it was)
		return PM_LedgeHalfWidth() + 8.0f;
	}
	return (PM_LedgeWallUnder(hang, normal) ? LEDGE_HAND_WALL : LEDGE_HAND_FREE) * PM_LedgeModelScale();
}

// the same ledge is there for the hand 'out' to the side of the origin
static qboolean PM_LedgeHolds(const playerState_t* ps, const vec3_t fwd, const vec3_t side, const ledgeSpot_t* here,
	const float out)
{
	ledgeSpot_t there;
	vec3_t p = { 0 };
	const float vert = PM_LedgeHangHeight();

	VectorMA(ps->origin, out, side, p);
	return PM_LedgeFind(p, fwd, vert - 12.0f, vert + 12.0f, &there)
		&& fabs(there.top - here->top) <= LEDGE_TOP_STEP * 2.0f
		&& DotProduct(there.normal, here->normal) >= 0.95f ? qtrue : qfalse;
}

// how far the shimmy can still go that way (side: along the wall), 0..max: until the leading hand is at the ledge's end
// or where it turns a corner (there are no corner clips), or the box meets something
// (2026-12-13: it looked for the ledge 23 to the side of the origin and stopped a hand's width and more short of the end)
static float PM_LedgeWayOn(const playerState_t* ps, const vec3_t fwd, const vec3_t side, const vec3_t hang,
	const ledgeSpot_t* here, const float max)
{
	trace_t tr;
	vec3_t p = { 0 };
	const float hand = PM_LedgeHandSide(hang, here->normal);
	float way, good, bad;
	int i;

	VectorMA(ps->origin, max, side, p);
	PM_LedgeBoxTrace(&tr, ps->origin, p);
	if (tr.startsolid || !PM_LedgeHolds(ps, fwd, side, here, hand))
	{
		return 0.0f;
	}
	way = max * tr.fraction;
	if (way <= 0.0f)
	{
		return 0.0f;
	}
	if (PM_LedgeHolds(ps, fwd, side, here, hand + way * 0.5f))
	{
		if (PM_LedgeHolds(ps, fwd, side, here, hand + way))
		{
			return way;
		}
		good = way * 0.5f;
		bad = way;
	}
	else
	{
		good = 0.0f;
		bad = way * 0.5f;
	}
	// the ledge ends on the way: where
	for (i = 0; i < 6; i++)
	{
		const float mid = (good + bad) * 0.5f;

		if (PM_LedgeHolds(ps, fwd, side, here, hand + mid))
		{
			good = mid;
		}
		else
		{
			bad = mid;
		}
	}
	return good;
}

static void PM_GrabWallForJump(int anim);

// A pull up entered from the air (the mantle) starts where he met the wall: while its box is still below the edge
// (box_up above the hang spot) it comes to the hang distance and he turns to the wall, at a steady pace, so the clip
// takes him straight over the edge and far enough onto the top. From a hang he is there already: nothing moves.
static void PM_LedgeMantleAlign(playerState_t* ps, const float box_up, vec3_t move)
{
	ledgeSpot_t ls;
	vec3_t fwdAngles = { 0 }, fwd = { 0 }, hang = { 0 }, flat = { 0 };
	const float top = PM_LedgeHangHeight() - box_up; // the top above the origin now
	float len, turn;

	VectorSet(fwdAngles, 0, ps->viewangles[YAW], 0);
	AngleVectors(fwdAngles, fwd, NULL, NULL);
	if (!PM_LedgeFind(ps->origin, fwd, top - 12.0f, top + 12.0f, &ls))
	{
		return;
	}
	PM_LedgeHangSpot(ps->origin, &ls, hang);
	VectorSet(flat, hang[0] - ps->origin[0], hang[1] - ps->origin[1], 0.0f);
	len = VectorNormalize(flat);
	if (len > 0.5f)
	{
		const float step = LEDGE_MANTLE_ALIGN * pml.frametime;
		VectorMA(move, len < step ? len : step, flat, move);
	}
	turn = AngleSubtract(vectoyaw(ls.normal) + 180.0f, ps->viewangles[YAW]);
	if (fabs(turn) > 0.5f)
	{
		const float step = LEDGE_MANTLE_TURN * pml.frametime;
		ps->viewangles[YAW] = AngleNormalize360(ps->viewangles[YAW] + Com_Clamp(-step, step, turn));
	}
}

// No room to pull up where he hangs, but a little along the ledge: that way (into 'move').
// (The hands go to the very end of a ledge and his box is wider than they are: beside a higher wall there, or where the
// top ends ahead of him, the box has no room to go up or no floor to end on - forward did nothing.)
// As far as the box is wider than the hands he is put there with this move and can pull up at once (true); further, he
// slides that way while the key is held.
static qboolean PM_LedgeSideToClimb(const playerState_t* ps, const vec3_t fwd, const vec3_t right, const vec3_t hang,
	const ledgeSpot_t* ls, vec3_t move)
{
	const float scale = PM_LedgeModelScale();
	const float end_fwd = PM_LedgePullEndFwd(PM_LedgePullUpAnim(ps, hang, ls->normal), hang, ls->normal);
	const float go = LEDGE_SLIDE_SPEED * scale * pml.msec * 0.001f;
	float dist[4];
	int i, j;

	// (the first: as far as the box is wider than the hands)
	dist[0] = PM_LedgeHalfWidth() - PM_LedgeHandSide(hang, ls->normal) + 1.0f;
	dist[1] = 6.0f * scale;
	dist[2] = 12.0f * scale;
	dist[3] = 18.0f * scale;
	for (i = 0; i < 4; i++)
	{
		if (dist[i] <= 0.0f || i && dist[i] <= dist[0])
		{
			continue;
		}
		for (j = 0; j < 2; j++)
		{
			vec3_t side = { 0 }, there = { 0 };

			VectorScale(right, j ? 1.0f : -1.0f, side);
			VectorMA(hang, dist[i], side, there);
			if (PM_LedgeWayOn(ps, fwd, side, hang, ls, dist[i]) >= dist[i] - 0.01f
				&& PM_LedgeRoomToClimb(there, ls, 0.0f, end_fwd))
			{
				VectorMA(move, i && go < dist[i] ? go : dist[i], side, move);
				return i ? qfalse : qtrue;
			}
		}
	}
	return qfalse;
}

// (2026-12-14) block lets go of a ledge only when pressed while hanging. Held since before the grab - the sprint key
// is the block key, held through the jump - it did not hold on: he let go at once and grabbed again, every frame.
// (PMF_BLOCK_HELD is still the last move's button here: Pmove_Internal sets it after the move.)
static qboolean PM_LedgeBlockPressed(const playerState_t* ps, const usercmd_t* ucmd)
{
	return ucmd->buttons & BUTTON_BLOCK && !(ps->pm_flags & PMF_BLOCK_HELD) ? qtrue : qfalse;
}

// hanging, shimmying and pulling up (modern ledge grab)
static void PM_LedgeMoveModern(playerState_t* ps, usercmd_t* ucmd)
{
	const int anim = BG_UnstyleAnim(ps->legsAnim);
	const ledgeGrab_t* grab = BG_LedgeSetGrab(anim);	// (a grab of the sets)
	const float scale = PM_LedgeModelScale();
	const float vert = PM_LedgeHangHeight();
	// (the grab window starts no higher than a normal sized one's, PM_CheckGrabModern: so does the align window)
	const float align_lo = (vert < LEDGEVERTOFFSET ? vert : LEDGEVERTOFFSET) - 40.0f;
	vec3_t fwdAngles = { 0 }, fwd = { 0 }, right = { 0 }, move = { 0 }, hang = { 0 };
	ledgeSpot_t ls;
	qboolean aligned = qtrue;
	float frac = 1.0f;

	VectorSet(fwdAngles, 0, ps->viewangles[YAW], 0);
	AngleVectors(fwdAngles, fwd, right, NULL);

	if (BG_LedgePullAnim(anim))
	{
		// pulling up: the box follows the clip's own root motion (the sets' climbs: the path of their parts)
		const qboolean done = ps->legsTimer <= 50 ? qtrue : qfalse;
		const float q0 = PM_LedgeAnimProgress(ps, 0);
		const float q1 = done ? 1.0f : PM_LedgeAnimProgress(ps, pml.msec);
		float at0[4] = { 0 }, at1[4] = { 0 };
		const qboolean tab = BG_LedgePullAt(ps->legsAnim, q0, at0) && BG_LedgePullAt(ps->legsAnim, q1, at1)
			? qtrue : qfalse;

		if (tab && at0[1] <= 0.0f)
		{
			// still below the edge (the mantle: to the hang distance, facing the wall)
			PM_LedgeMantleAlign(ps, at0[0] * scale, move);
		}
		PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
		ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
		if (tab)
		{
			VectorMA(move, (at1[1] - at0[1]) * scale, fwd, move);
			move[2] += (at1[0] - at0[0]) * scale;
			PM_LedgeMoveBox(ps, move);
		}
		if (done)
		{
			// up: standing on the top, on the ground already (no landing)
			trace_t tr;
			vec3_t down = { 0 };

			VectorCopy(ps->origin, down);
			down[2] -= (LEDGE_CLIMB_UP - LEDGE_CLIMB_END_UP) * scale + 2.0f;
			PM_LedgeBoxTrace(&tr, ps->origin, down);
			if (!tr.startsolid && tr.fraction < 1.0f && tr.plane.normal[2] >= 0.7f)
			{
				VectorCopy(tr.endpos, ps->origin);
				ps->groundEntityNum = tr.entityNum;
			}
			ps->pm_flags &= ~PMF_STUCK_TO_WALL;
			ps->legsTimer = ps->torsoTimer = ps->weaponTime = 0;
			VectorClear(ps->velocity);
		}
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		return;
	}

	// hanging: the ledge again, every move (while the body still comes to the hang spot: a wider window)
	if (anim == BOTH_LEDGE_GRAB || grab)
	{
		const float elapsed = PM_LedgeAnimProgress(ps, 0) * (pm->animations
			? (pm->animations[ps->legsAnim].numFrames - 1) * fabs((float)pm->animations[ps->legsAnim].frameLerp) : 0.0f);
		if (elapsed < LEDGE_ALIGN_MS)
		{
			aligned = qfalse;
			frac = Com_Clamp(0.0f, 1.0f, pml.msec / (LEDGE_ALIGN_MS - elapsed));
		}
	}
	{
		// (still turning to a ledge grabbed to the side or behind: that way)
		qboolean found = PM_LedgeFind(ps->origin, fwd, aligned ? vert - 12.0f : align_lo, aligned ? vert + 12.0f : vert + 40.0f, &ls);
		int i;

		for (i = 0; i < 3 && !found && !aligned; i++)
		{
			vec3_t dir = { 0 };
			if (i == 2)
			{
				VectorScale(fwd, -1.0f, dir);
			}
			else
			{
				VectorScale(right, i == 0 ? 1.0f : -1.0f, dir);
			}
			found = PM_LedgeFind(ps->origin, dir, align_lo, vert + 40.0f, &ls);
		}
		if (!found
			|| ps->clientNum >= MAX_CLIENTS
			|| ucmd->buttons & (BUTTON_FORCEPOWER | BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN | BUTTON_FORCEGRIP
				| BUTTON_KICK | BUTTON_DASH)
			|| PM_LedgeBlockPressed(ps, ucmd))
		{
			// lost the ledge, or a force power / block / kick / dash: let go
			PM_LedgeLetGoModern(ps);
			return;
		}
	}
	PM_LedgeHangSpot(ps->origin, &ls, hang);
	VectorSubtract(hang, ps->origin, move);
	VectorScale(move, frac, move);
	{
		// face the wall (turning with the align)
		const float wallYaw = vectoyaw(ls.normal) + 180.0f;
		ps->viewangles[YAW] = aligned ? wallYaw : AngleNormalize360(ps->viewangles[YAW] + AngleSubtract(wallYaw, ps->viewangles[YAW]) * frac);
		PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
		ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
	}

	if (aligned)
	{
		const ledgeShimmy_t* sh = BG_LedgeShimmy(anim);

		if (sh)
		{
			// shimmy: the body follows the reaching hand along the wall
			const float q0 = PM_LedgeAnimProgress(ps, 0);
			const float q1 = ps->legsTimer <= 50 ? 1.0f : PM_LedgeAnimProgress(ps, pml.msec);
			const float left = (1.0f - BG_LedgeShimmyAt(sh, q0)) * sh->step * scale;
			vec3_t side = { 0 };

			VectorScale(right, sh->side, side);
			{
				// (no further than the ledge holds the leading hand and the box has room)
				const float go = (BG_LedgeShimmyAt(sh, q1) - BG_LedgeShimmyAt(sh, q0)) * sh->step * scale;
				const float way = PM_LedgeWayOn(ps, fwd, side, hang, &ls, left > 2.0f ? left : 2.0f);

				VectorMA(move, go < way ? go : way, side, move);
			}
		}

		if (ps->legsTimer <= 50)
		{
			// the grab or a shimmy cycle is over: hang on (the sets: by the wall under the ledge here)
			PM_SetAnim(SETANIM_BOTH, PM_LedgeHoldAnim(hang, ls.normal), SETANIM_FLAG_OVERRIDE);
			ps->torsoTimer = 500;
			ps->legsTimer = 500;
			ps->weaponTime = ps->legsTimer;
		}
		else if (PM_LedgeHolding(anim) || grab && PM_LedgeGrabFree(ps, grab))
		{
			// (a grab of the sets with both hands on the edge: as hanging, but its clip goes on - its timers stay)
			if (ucmd->forwardmove < 0 && ucmd->upmove > 0)
			{
				// back + jump: kick off the wall (the wall rebound takes it from here)
				PM_GrabWallForJump(BOTH_FORCEWALLREBOUND_FORWARD);
				ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
				return;
			}
			if (ucmd->forwardmove < 0)
			{
				// back: let go (not crouch: SP pulls the legs up when crouching in the air, the body jumped up 24)
				PM_LedgeLetGoModern(ps);
				return;
			}
			if (ucmd->rightmove)
			{
				vec3_t side = { 0 };
				const int step_anim = PM_LedgeShimmyAnim(hang, ls.normal, ucmd->rightmove < 0 ? -1 : 1);

				VectorScale(right, ucmd->rightmove < 0 ? -1.0f : 1.0f, side);
				if (PM_LedgeWayOn(ps, fwd, side, hang, &ls, BG_LedgeShimmy(step_anim)->step * scale)
					>= BG_LedgeShimmy(step_anim)->step * scale - 0.5f)
				{
					PM_SetAnim(SETANIM_BOTH, step_anim, AFLAG_LEDGE);
					// (the timers still drop by this move's msec, with the box where it is: the step starts with the next move)
					ps->legsTimer += pml.msec;
					ps->torsoTimer += pml.msec;
				}
				else
				{
					// less than a step to the ledge's end (or to what is in the way): the hands slide the rest of it
					const float way = PM_LedgeWayOn(ps, fwd, side, hang, &ls, BG_LedgeShimmy(step_anim)->step * scale);
					const float go = LEDGE_SLIDE_SPEED * scale * pml.msec * 0.001f;	// (pml.frametime is not set yet here)

					VectorMA(move, go < way ? go : way, side, move);
					if (!grab)
					{
						ps->torsoTimer = ps->legsTimer = 500;
					}
				}
				ps->weaponTime = ps->legsTimer;
			}
			else if ((ucmd->forwardmove > 0 || ucmd->upmove > 0) && PM_LedgeRoomToClimb(hang, &ls, 0.0f,
				PM_LedgePullEndFwd(PM_LedgePullUpAnim(ps, hang, ls.normal), hang, ls.normal)))
			{
				// pull up (as the old one: the jedi pull up with the saber off, else the merc pull up; the sets: their climbs)
				PM_SetAnim(SETANIM_BOTH, PM_LedgePullUpAnim(ps, hang, ls.normal),
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
				ps->weaponTime = ps->legsTimer;
			}
			else if ((ucmd->forwardmove > 0 || ucmd->upmove > 0) && PM_LedgeSideToClimb(ps, fwd, right, hang, &ls, move))
			{
				// no room to pull up here, but next to it (this move puts him there): pull up
				PM_SetAnim(SETANIM_BOTH, PM_LedgePullUpAnim(ps, hang, ls.normal),
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
				ps->weaponTime = ps->legsTimer;
			}
			else
			{
				// (no room to pull up, but close by: PM_LedgeSideToClimb has him slide there)
				if (!grab)
				{
					ps->torsoTimer = ps->legsTimer = 500;
				}
				ps->weaponTime = ps->legsTimer;
			}
		}
	}
	PM_LedgeMoveBox(ps, move);
	ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
}

//Switch to this animation and keep repeating this animation while updating its timers
void PM_AdjustAngleForWallGrab(playerState_t* ps, usercmd_t* ucmd)
{
	if (ps->pm_flags & PMF_STUCK_TO_WALL && PM_InLedgeMove(ps->legsAnim) && PM_LedgeModern())
	{
		PM_LedgeMoveModern(ps, ucmd);
		return;
	}
	if (ps->pm_flags & PMF_STUCK_TO_WALL && PM_InLedgeMove(ps->legsAnim))
	{
		//still holding onto the ledge stick our view to the wall angles
		if (ps->legsAnim != BOTH_LEDGE_MERCPULL)
		{
			vec3_t traceTo = { 0 }, traceFrom = { 0 }, fwd = { 0 }, fwdAngles = { 0 };
			trace_t trace = { 0 };

			VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);
			AngleVectors(fwdAngles, fwd, NULL, NULL);
			VectorNormalize(fwd);

			VectorCopy(ps->origin, traceFrom);
			{
				//scaled models hang at their scaled hand height (or at the normal one if that spot was blocked
				//when grabbing), so check just below the lower of the two - it is below the ledge in both cases
				const float scaled_height = PM_LedgeScaledHeight(LEDGEGRABHEIGHT);
				traceFrom[2] += (scaled_height < LEDGEGRABHEIGHT ? scaled_height : LEDGEGRABHEIGHT) - 1;
			}

			VectorMA(traceFrom, PM_LedgeScaledDistance(), fwd, traceTo);

			pm->trace(&trace, traceFrom, NULL, NULL, traceTo, ps->clientNum, pm->tracemask);

			if (trace.fraction == 1 || !LedgeGrabableEntity(trace.entityNum) || pm->ps->clientNum >= MAX_CLIENTS
				|| pm->cmd.buttons & BUTTON_FORCEPOWER
				|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
				|| pm->cmd.buttons & BUTTON_FORCE_DRAIN
				|| pm->cmd.buttons & BUTTON_FORCEGRIP
				|| PM_LedgeBlockPressed(pm->ps, &pm->cmd)
				|| pm->cmd.buttons & BUTTON_KICK
				|| pm->cmd.buttons & BUTTON_DASH)
			{
				//that's not good, we lost the ledge so let go.
				BG_LetGoofLedge(ps);
				return;
			}

			//lock the view viewangles
			ps->viewangles[YAW] = vectoyaw(trace.plane.normal) + 180;
			PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
			ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
		}
		else
		{
			//lock viewangles
			PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
			ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
		}

		if (ps->legsTimer <= 50)
		{
			//Try switching to idle
			if (ps->legsAnim == BOTH_LEDGE_MERCPULL)
			{
				//pull up done, bail.
				ps->pm_flags &= ~PMF_STUCK_TO_WALL;
			}
			else
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_LEDGE_HOLD, SETANIM_FLAG_OVERRIDE);
				ps->torsoTimer = 500;
				ps->legsTimer = 500;
				//hold weapontime so people can't do attacks while in ledgegrab
				ps->weaponTime = ps->legsTimer;
			}
		}
		else if (ps->legsAnim == BOTH_LEDGE_HOLD)
		{
			if (ucmd->rightmove)
			{
				//trying to move left/right
				if (ucmd->rightmove < 0)
				{
					//shimmy left
					PM_SetAnim(SETANIM_BOTH, BOTH_LEDGE_LEFT, AFLAG_LEDGE);
					//hold weapontime so people can't do attacks while in ledgegrab
					ps->weaponTime = ps->legsTimer;
				}
				else
				{
					//shimmy right
					PM_SetAnim(SETANIM_BOTH, BOTH_LEDGE_RIGHT, AFLAG_LEDGE);
					//hold weapontime so people can't do attacks while in ledgegrab
					ps->weaponTime = ps->legsTimer;
				}
			}
			else if (ucmd->forwardmove < 0 || pm->ps->clientNum >= MAX_CLIENTS
				|| pm->cmd.buttons & BUTTON_FORCEPOWER
				|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
				|| pm->cmd.buttons & BUTTON_FORCE_DRAIN
				|| pm->cmd.buttons & BUTTON_FORCEGRIP
				|| PM_LedgeBlockPressed(pm->ps, &pm->cmd)
				|| pm->cmd.buttons & BUTTON_KICK
				|| pm->cmd.buttons & BUTTON_DASH)
			{
				//letting go
				BG_LetGoofLedge(ps);
			}
			else if (ucmd->forwardmove > 0)
			{
				//Pull up
				PM_SetAnim(SETANIM_BOTH, BOTH_LEDGE_MERCPULL,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
				//hold weapontime so people can't do attacks while in ledgegrab
				ps->weaponTime = ps->legsTimer;
			}
			else
			{
				//keep holding on
				ps->torsoTimer = 500;
				ps->legsTimer = 500;
				//hold weapontime so people can't do attacks while in ledgegrab
				ps->weaponTime = ps->legsTimer;
			}
		}

		//set movement velocity
		PM_SetVelocityforLedgeMove(ps, ps->legsAnim);

		//clear movement commands to prevent movement
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
}
extern qboolean PM_InForceGetUp(const playerState_t* ps);
int G_MinGetUpTime(playerState_t* ps);

static qboolean PM_AdjustAnglesForKnockdown(playerState_t* ps, usercmd_t* ucmd)
{
	if (PM_InKnockDown(ps))
	{
		//being knocked down or getting up, can't do anything!
		if (!PM_InForceGetUp(ps) && (ps->legsTimer > G_MinGetUpTime(ps)
			|| ps->clientNum >= MAX_CLIENTS
			|| ps->legsAnim == BOTH_GETUP1
			|| ps->legsAnim == BOTH_GETUP2
			|| ps->legsAnim == BOTH_GETUP3
			|| ps->legsAnim == BOTH_GETUP4
			|| ps->legsAnim == BOTH_GETUP5))
		{
			//can't get up yet
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
		}

		if (ps->clientNum >= MAX_CLIENTS)
		{
			VectorClear(ps->moveDir);
		}

		if (!PM_InForceGetUp(ps) || (ps->legsTimer > 800 || pm->ps->weapon != WP_SABER) &&
			BG_GetSelfTorsoAnimPoint(ps, pm_entSelf->localAnimIndex) < .9f && ps->stats[STAT_HEALTH] > 0)
		{
			//can only attack if you've started a force-getup and are using the saber
			ucmd->buttons = 0;
		}
		//allow players to continue to move unless they're actually on lying on the ground.
		if (!PM_InForceGetUp(ps))
		{
			//can't turn unless in a force getup
			if (ps->viewEntity <= 0 || ps->viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
			}
			ucmd->angles[PITCH] = ANGLE2SHORT(ps->viewangles[PITCH]) - ps->delta_angles[PITCH];
			ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean PM_AdjustAnglesForLongJump(playerState_t* ps, usercmd_t* ucmd)
{
	if (ps->legsAnim == BOTH_FORCELONGLEAP_START
		|| ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
		|| ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK2
		|| ps->legsAnim == BOTH_FORCELONGLEAP_LAND
		|| ps->legsAnim == BOTH_FORCEJUMPDASH_START // nor in the force jump dash
		|| ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK
		|| ps->legsAnim == BOTH_FORCEJUMPDASH_LAND)
	{
		//can't turn
		if (ps->viewEntity <= 0 || ps->viewEntity >= ENTITYNUM_WORLD)
		{
			//don't clamp angles when looking through a viewEntity
			PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
		}
		ucmd->angles[PITCH] = ANGLE2SHORT(ps->viewangles[PITCH]) - ps->delta_angles[PITCH];
		ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
		return qtrue;
	}
	return qfalse;
}

float G_ForceWallJumpStrength(void)
{
	return forceJumpStrength[FORCE_LEVEL_3] / 2.5f;
}

//Set the height for when a force jump was started. If it's 0, nuge it up (slight hack to prevent holding jump over slopes)
void PM_SetForceJumpZStart(const float value)
{
	pm->ps->fd.forceJumpZStart = value;
	if (!pm->ps->fd.forceJumpZStart)
	{
		pm->ps->fd.forceJumpZStart -= 0.1f;
	}
}

float forceJumpHeightMax[NUM_FORCE_POWER_LEVELS] =
{
	66, //normal jump (32+stepheight(18)+crouchdiff(24) = 74)
	130, //(96+stepheight(18)+crouchdiff(24) = 138)
	226, //(192+stepheight(18)+crouchdiff(24) = 234)
	418 //(384+stepheight(18)+crouchdiff(24) = 426)
};

static qboolean PM_PredictJumpSafe()
{
	return qtrue;
}

static void PM_GrabWallForJump(const int anim)
{
	//NOTE!!! assumes an appropriate anim is being passed in!!!
	PM_SetAnim(SETANIM_BOTH, anim, SETANIM_FLAG_RESTART | SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	PM_AddEvent(EV_JUMP); //make sound for grab
	pm->ps->pm_flags |= PMF_STUCK_TO_WALL;
}

qboolean PM_CheckGrabWall(const trace_t* trace)
{
	if (!pm->ps)
	{
		return qfalse;
	}
	if (pm->ps->stats[STAT_HEALTH] <= 0)
	{
		//must be alive
		return qfalse;
	}
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		//must be in air
		return qfalse;
	}
	if (trace->plane.normal[2] != 0)
	{
		//must be a flat wall
		return qfalse;
	}
	if (!trace->plane.normal[0] && !trace->plane.normal[1])
	{
		//invalid normal
		return qfalse;
	}
	if (trace->contents & (CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP))
	{
		//can't jump off of clip brushes
		return qfalse;
	}
	if (pm->ps->fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1)
	{
		//must have at least FJ 1
		return qfalse;
	}
	if (pm->ps->clientNum < MAX_CLIENTS
		&& pm->ps->fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1)
	{
		//player must have force jump 3
		return qfalse;
	}

	if (pm->ps->clientNum < MAX_CLIENTS)
	{
		//player
		//only if we were in a longjump
		if (pm->ps->legsAnim != BOTH_FORCELONGLEAP_START
			&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_ATTACK
			&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_ATTACK2
			&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START
			&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_ATTACK)
		{
			return qfalse;
		}
		//hit a flat wall during our long jump, see if we should grab it
		vec3_t moveDir = { 0 };
		VectorCopy(pm->ps->velocity, moveDir);
		VectorNormalize(moveDir);
		if (DotProduct(moveDir, trace->plane.normal) > (pm->ps->pm_flags & PMF_AIR_DASHED ? -0.9f : -0.65f)) // air dash: only a near head-on hit (~25 deg) sticks; shallower hits are the wall-run's (PM_CheckAirWallRun)
		{
			//not enough of a direct impact, just slide off
			return qfalse;
		}
		if (fabs(trace->plane.normal[2]) > MAX_WALL_GRAB_SLOPE)
		{
			return qfalse;
		}
		VectorClear(pm->ps->velocity);
		PM_GrabWallForJump(BOTH_FORCEWALLREBOUND_FORWARD);
		return qtrue;
	}
	//NPCs
	if (PM_InReboundJump(pm->ps->legsAnim))
	{
		//already in a rebound!
		return qfalse;
	}

	if (pm->ps->legsAnim != BOTH_FORCELONGLEAP_START
		&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_ATTACK
		&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_ATTACK2
		&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START
		&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_ATTACK)
	{
		//not in a long-jump
		vec3_t enemyDir = { 0 };
		enemyDir[2] = 0;
		VectorNormalize(enemyDir);
		if (DotProduct(enemyDir, trace->plane.normal) < 0.65f)
		{
			//jumping off this wall would not launch me in the general direction of my enemy
			return qfalse;
		}
	}
	//hit a flat wall during our long jump, see if we should grab it
	vec3_t moveDir = { 0 };
	VectorCopy(pm->ps->velocity, moveDir);
	VectorNormalize(moveDir);
	if (DotProduct(moveDir, trace->plane.normal) > (pm->ps->pm_flags & PMF_AIR_DASHED ? -0.9f : -0.65f)) // air dash: only a near head-on hit (~25 deg) sticks; shallower hits are the wall-run's (PM_CheckAirWallRun)
	{
		//not enough of a direct impact, just slide off
		return qfalse;
	}

	//Okay, now see if jumping off this thing would send us into a do not enter brush
	if (!PM_PredictJumpSafe())
	{
		//we would hit a do not enter brush, so don't grab the wall
		return qfalse;
	}

	//grab it!
	//Pick the proper anim
	int anim = 0;
	vec3_t facingAngles = { 0 }, wallDir = { 0 }, fwdDir = { 0 }, rtDir = { 0 };
	wallDir[2] = 0;
	VectorNormalize(wallDir);
	VectorSet(facingAngles, 0, pm->ps->viewangles[YAW], 0);
	AngleVectors(facingAngles, fwdDir, rtDir, NULL);
	const float fDot = DotProduct(fwdDir, wallDir);
	if (fabs(fDot) >= 0.5f)
	{
		//hit a wall in front/behind
		if (fDot > 0.0f)
		{
			//in front
			anim = BOTH_FORCEWALLREBOUND_FORWARD;
		}
		else
		{
			//behind
			anim = BOTH_FORCEWALLREBOUND_BACK;
		}
	}
	else if (DotProduct(rtDir, wallDir) > 0)
	{
		//hit a wall on the right
		anim = BOTH_FORCEWALLREBOUND_RIGHT;
	}
	else
	{
		//hit a wall on the left
		anim = BOTH_FORCEWALLREBOUND_LEFT;
	}
	VectorClear(pm->ps->velocity);
	//FIXME: stop slidemove!
	PM_GrabWallForJump(anim);
	return qtrue;
}

//The FP cost of Force Fall
#define FM_FORCEFALL			10

//the velocity to which Force Fall activates and tries to slow you to.
#define FORCEFALLVELOCITY		-250

//Rate at which the player brakes
int ForceFallBrakeRate[NUM_FORCE_POWER_LEVELS] =
{
	0, //Can't brake with zero Force Jump skills
	60,
	80,
	100,
};

//time between Force Fall braking actions.
#define FORCEFALLDEBOUNCE		100

static qboolean PM_CanForceFall()
{
	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	return !BG_InRoll(pm->ps, pm->ps->legsAnim) // not rolling
		&& !PM_InKnockDown(pm->ps) // not knocked down
		&& !BG_InDeathAnim(pm->ps->legsAnim) // not dead
		&& !PM_SaberInSpecialAttack(pm->ps->torsoAnim) // not doing special attack
		&& !PM_SaberInAttack(pm->ps->saberMove) // not attacking
		&& BG_CanUseFPNow(pm->gametype, pm->ps, pm->cmd.serverTime, FP_HEAL) // can use force power
		&& !(pm->ps->pm_flags & PMF_JUMP_HELD) // have to have released jump since last press
		&& pm->cmd.upmove > 10 // pressing the jump button
		&& pm->ps->velocity[2] < FORCEFALLVELOCITY // falling
		&& pm->ps->groundEntityNum == ENTITYNUM_NONE // in the air
		&& pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //have force jump level 2 or above
		&& pm->ps->fd.forcePower > FM_FORCEFALL // have atleast 5 force power points
		&& pm->waterlevel < 2 // above water level
		&& pm->ps->gravity > 0; // not in zero-g
}

static qboolean PM_InForceFall()
{
	const int FFDebounce = pm->ps->fd.forcePowerDebounce[FP_LEVITATION] - pm->ps->fd.forcePowerLevel[FP_LEVITATION] *
		100;

	// can player force fall?
	if (PM_CanForceFall())
	{
		PM_SetAnim(SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		// reduce falling velocity to a safe speed at set intervals
		if (FFDebounce + FORCEFALLDEBOUNCE < pm->cmd.serverTime)
		{
			if (pm->ps->velocity[2] < FORCEFALLVELOCITY)
			{
				if (FORCEFALLVELOCITY - pm->ps->velocity[2] < ForceFallBrakeRate[pm->ps->fd.forcePowerLevel[
					FP_LEVITATION]])
				{
					pm->ps->velocity[2] = FORCEFALLVELOCITY;
				}
				else
				{
					pm->ps->velocity[2] += ForceFallBrakeRate[pm->ps->fd.forcePowerLevel[FP_LEVITATION]];
				}
			}
		}

		pm->ps->powerups[PW_INVINCIBLE] = pm->cmd.serverTime + 100;

		// is it time to reduce the players force power
		if (pm->ps->fd.forcePowerDebounce[FP_LEVITATION] < pm->cmd.serverTime)
		{
			int force_mana_modifier = 0;
			// reduced the use of force power for duel and power duel matches
			if (pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_2)
			{
				force_mana_modifier = -4;
			}

			WP_ForcePowerDrain(pm->ps, FP_HEAL, FM_FORCEFALL + force_mana_modifier);

			// removes force power at a rate of 0.1 secs * force jump level
			pm->ps->fd.forcePowerDebounce[FP_LEVITATION] = pm->cmd.serverTime + pm->ps->fd.forcePowerLevel[
				FP_LEVITATION] * 100;
		}

		// player is force falling
		return qtrue;
	}

	// player is not force falling
	return qfalse;
}

static qboolean PM_Is_A_Dash_Anim(const int anim)
{
	switch (anim)
	{
	case BOTH_DASH_R_GALEN:
	case BOTH_DASH_L_GALEN:
	case BOTH_DASH_B_GALEN:
	case BOTH_DASH_F_GALEN:
	case BOTH_DASH_F_MD9:
	case BOTH_DASH_B_MD9:
	case BOTH_DASH_L_MD9:
	case BOTH_DASH_R_MD9:
	case BOTH_DASH_R:
	case BOTH_DASH_L:
	case BOTH_DASH_B:
	case BOTH_DASH_F:
	case BOTH_HOP_R:
	case BOTH_HOP_L:
	case BOTH_HOP_B:
	case BOTH_HOP_F:
		return qtrue;
	default:;
	}
	return qfalse;
}

/*
=============
PM_CheckJump
=============
*/
extern qboolean BG_EnoughForcePowerForMove(int cost, const qboolean play_sound);
extern void PM_AddFatigue(playerState_t* ps, int fatigue);

// a wall move (running up it, flipping or kicking off it) needs a wall: one that goes on up, past his head. What ends
// below that is a crate, a shelf or a ledge - he jumps on it or holds on to it. The wall was looked for from the feet
// to the hips only: a few units of a shelf's edge were a wall, and a second jump press at it threw him back off it.
// (2026-12-13, the team on kejim_post: "the crate pushes the character off". SP has this check for the short wall flip.)
static qboolean PM_WallGoesOnUp(const vec3_t dir, const int contents)
{
	trace_t tr;
	vec3_t start = { 0 }, end = { 0 }, mins = { 0 }, maxs = { 0 };

	// (a flat box, as wide as he is, 24 above his head)
	VectorSet(mins, pm->mins[0], pm->mins[1], 0.0f);
	VectorSet(maxs, pm->maxs[0], pm->maxs[1], 0.0f);
	VectorCopy(pm->ps->origin, start);
	start[2] += 64.0f;
	VectorMA(start, 32.0f, dir, end);
	pm->trace(&tr, start, mins, maxs, end, pm->ps->clientNum, contents);
	// (in solid there: no room above him)
	return !tr.allsolid && !tr.startsolid && tr.fraction < 1.0f ? qtrue : qfalse;
}

static qboolean PM_CheckJump(void)
{
	qboolean allowFlips = qtrue;

	saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS) ? qtrue : qfalse;

	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		bgEntity_t* pEnt = pm_entSelf;

		if (pEnt->s.eType == ET_NPC &&
			pEnt->s.NPC_class == CLASS_VEHICLE)
		{
			//no!
			return qfalse;
		}
	}

	if (isPlayer && pm->gametype != GT_SIEGE && BG_ClassCantJump(pm->ps->botclass))
	{
		// SJE: as SP PM_GentCantJump (gonk, protocol droid, R2/R5)
		return qfalse;
	}

	if (pm_entSelf && BG_AnimSetCantJump(pm_entSelf->localAnimIndex))
	{
		// no jump anim on this skeleton (galak_mech, mark1...): no jump; the press plays a taunt (G_NoJumpTaunt)
		return qfalse;
	}

	if (pm->ps->forceHandExtend == HANDEXTEND_KNOCKDOWN ||
		pm->ps->forceHandExtend == HANDEXTEND_PRETHROWN ||
		pm->ps->forceHandExtend == HANDEXTEND_POSTTHROWN)
	{
		return qfalse;
	}

	if (PM_InKnockDown(pm->ps))
	{
		return qfalse;
	}

	if (pm->ps->pm_type == PM_JETPACK)
	{
		//there's no actual jumping while we jetpack
		return qfalse;
	}

	//Don't allow jump until all buttons are up
	if (pm->ps->pm_flags & PMF_RESPAWNED)
	{
		return qfalse;
	}

	if (PM_InKnockDown(pm->ps) || BG_InRoll(pm->ps, pm->ps->legsAnim))
	{
		//in knockdown
		return qfalse;
	}

	if (PM_InForceFall())
	{
		return qfalse;
	}

	if ((pm->ps->communicatingflags & (1u << CF_DASHING)) != 0u || PM_Is_A_Dash_Anim(pm->ps->torsoAnim))
	{
		return qfalse;
	}

	// The character's saber flags apply regardless of the weapon currently held, as in SP.
	{
		if (saber1
			&& saber1->saberFlags & SFL_NO_FLIPS)
		{
			allowFlips = qfalse;
		}
		if (saber2
			&& saber2->saberFlags & SFL_NO_FLIPS)
		{
			allowFlips = qfalse;
		}
	}
	if (pm_entSelf && (pm_entSelf->s.NPC_class == CLASS_VADER || pm_entSelf->s.botclass == BCLASS_VADER))
	{
		allowFlips = qfalse;
	}

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE || pm->ps->origin[2] < pm->ps->fd.forceJumpZStart)
	{
		pm->ps->fd.forcePowersActive &= ~(1 << FP_LEVITATION);
	}

	if (pm->cmd.buttons & BUTTON_GRAPPLE)
	{
		// turn off force levitation if grapple is used
		// also remove protection from a fall
		pm->ps->fd.forcePowersActive &= ~(1 << FP_LEVITATION);
		pm->ps->fd.forceJumpZStart = 0;
	}

	if (pm->ps->fd.forcePowersActive & 1 << FP_LEVITATION)
	{
		//Force jump is already active.. continue draining power appropriately until we land.
		if (pm->ps->fd.forcePowerDebounce[FP_LEVITATION] < pm->cmd.serverTime)
		{
			if (pm->gametype == GT_DUEL
				|| pm->gametype == GT_POWERDUEL)
			{
				//jump takes less power
				WP_ForcePowerDrain(pm->ps, FP_LEVITATION, 1);
			}
			else
			{
				WP_ForcePowerDrain(pm->ps, FP_LEVITATION, 5);
			}
			if (pm->ps->fd.forcePowerLevel[FP_LEVITATION] >= FORCE_LEVEL_2)
			{
				pm->ps->fd.forcePowerDebounce[FP_LEVITATION] = pm->cmd.serverTime + 300;
			}
			else
			{
				pm->ps->fd.forcePowerDebounce[FP_LEVITATION] = pm->cmd.serverTime + 200;
			}
		}
	}

	if (pm->ps->forceJumpFlip)
	{
		//Forced jump anim
		int anim = BOTH_FORCEINAIR1;
		int parts = SETANIM_BOTH;
		if (allowFlips)
		{
			if (pm->cmd.forwardmove > 0)
			{
				anim = BOTH_FLIP_F;
			}
			else if (pm->cmd.forwardmove < 0)
			{
				anim = BOTH_FLIP_B;
			}
			else if (pm->cmd.rightmove > 0)
			{
				anim = BOTH_FLIP_R;
			}
			else if (pm->cmd.rightmove < 0)
			{
				anim = BOTH_FLIP_L;
			}
		}
		else
		{
			if (pm->cmd.forwardmove > 0)
			{
				anim = BOTH_FORCEINAIR1;
			}
			else if (pm->cmd.forwardmove < 0)
			{
				anim = BOTH_FORCEINAIRBACK1;
			}
			else if (pm->cmd.rightmove > 0)
			{
				anim = BOTH_FORCEINAIRRIGHT1;
			}
			else if (pm->cmd.rightmove < 0)
			{
				anim = BOTH_FORCEINAIRLEFT1;
			}
		}
		if (pm->ps->weaponTime)
		{
			//FIXME: really only care if we're in a saber attack anim...
			parts = SETANIM_LEGS;
		}

		PM_SetAnim(parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		pm->ps->forceJumpFlip = qfalse;
		return qtrue;
	}
#if METROID_JUMP
	if (pm->cmd.buttons & BUTTON_GRAPPLE)
	{
		//  turn off force levitation if grapple is used
		// also remove protection from a fall
		pm->ps->fd.forcePowersActive &= ~(1 << FP_LEVITATION);
		pm->ps->fd.forceJumpZStart = 0;
	}

	if (pm_entSelf && BG_ClassIsJetpackFlyer(pm_entSelf->s.botclass)) // Boba, the Mandalorians and (as SP) the rockettrooper
	{
		//player playing as boba fett
		if (pm->cmd.upmove > 0 && pm->ps->jetpackFuel > 10)
		{
			//turn on/go up
			if (pm->ps->groundEntityNum == ENTITYNUM_NONE && !(pm->ps->pm_flags & PMF_JUMP_HELD))
			{
				//double-tap - must activate while in air
#ifdef _GAME
				ItemUse_Jetpack(&g_entities[pm->ps->clientNum]);
#endif
			}
		}
		else if (pm->cmd.upmove < 0)
		{
			//turn it off (or should we just go down)?
		}
	}
	else if (pm->waterlevel < 3)
	{
		if (pm->ps->gravity > 0)
		{
			//can't do this in zero-G
			if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK2
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND2)
			{
				//in the middle of a force long-jump
				if ((pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
					|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
					|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK2)
					&& pm->ps->legsTimer > 0)
				{
					float oldZVel = 0.0f;
					//in the air
					vec3_t jFwdAngs = { 0 }, jFwdVec = { 0 };
					VectorSet(jFwdAngs, 0, pm->ps->viewangles[YAW], 0);
					AngleVectors(jFwdAngs, jFwdVec, NULL, NULL);
					oldZVel = pm->ps->velocity[2];
					if (pm->ps->legsTimer > 150 && oldZVel < 0)
					{
						oldZVel = 0;
					}
					VectorScale(jFwdVec, FORCE_LONG_LEAP_SPEED, pm->ps->velocity);
					pm->ps->velocity[2] = oldZVel;
					pm->ps->pm_flags |= PMF_JUMP_HELD;
					pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
					pm->ps->fd.forcePowersActive |= 1 << FP_LEVITATION;
					return qtrue;
				}
				//landing-slide
				if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
					|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
					|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK2)
				{
					//still in anim, but it's run out
					pm->ps->fd.forcePowersActive |= 1 << FP_LEVITATION;
					if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
					{
						//still in air?
						//hold it for another 50ms
					}
				}
				else
				{
					//in land-slide anim
					//FIXME: force some forward movement?  Less if holding back?
				}
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE //still in air
					&& pm->ps->origin[2] < pm->ps->fd.forceJumpZStart) //dropped below original jump start
				{
					//slow down
					pm->ps->velocity[0] *= 0.75f;
					pm->ps->velocity[1] *= 0.75f;
					if ((pm->ps->velocity[0] + pm->ps->velocity[1]) * 0.5f <= 10.0f)
					{
						//falling straight down
						PM_SetAnim(SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE);
					}
				}
				return qfalse;
			}
			if (pm->ps->clientNum < MAX_CLIENTS //players and bots (SP: player-only)
				&& pm->cmd.upmove > 0 //trying to jump
				&& pm->ps->weapon == WP_SABER
				&& pm->ps->fd.forcePowerLevel[FP_SPEED] >= FORCE_LEVEL_3 //force speed 3 or better
				&& pm->ps->fd.forcePowerLevel[FP_LEVITATION] >= FORCE_LEVEL_3 //force jump 3 or better
				&& pm->ps->fd.forcePowersActive & 1 << FP_SPEED //force-speed is on
				&& pm->cmd.forwardmove > 0 //pushing forward
				&& !pm->cmd.rightmove //not strafing
				&& pm->ps->groundEntityNum != ENTITYNUM_NONE //not in mid-air
				&& !(pm->ps->pm_flags & PMF_JUMP_HELD)
				&& pm->cmd.serverTime - pm->ps->fd.forcePowerDebounce[FP_SPEED] <= 500)
				//have to have just started the force speed within the last half second (set in WP_ForcePowerStart)
			{
				vec3_t fwdAngles = { 0 };
				vec3_t jumpFwd = { 0 };
				//start a force long-jump! The same as SP: the leap starts with the start anim, the leap attack is
				//done from it by attacking while it plays (PM_WeaponLightsaber, bg_saber.c).
				PM_SetAnim(SETANIM_BOTH, BOTH_FORCELONGLEAP_START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);
				AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
				VectorScale(jumpFwd, FORCE_LONG_LEAP_SPEED, pm->ps->velocity); //speed
				pm->ps->velocity[2] = 320;
				pml.groundPlane = qfalse;
				pml.walking = qfalse;
				pm->ps->groundEntityNum = ENTITYNUM_NONE;
				pm->ps->fd.forceJumpZStart = pm->ps->origin[2];
				PM_SPJumpZStart(pm->ps->origin[2]); // (SP: jumpZStart)
				pm->ps->pm_flags |= PMF_JUMP_HELD;
				pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
				//start force jump
				pm->ps->fd.forcePowersActive |= 1 << FP_LEVITATION;
				pm->cmd.upmove = 0;
				// keep track of force jump stat
				pm->ps->fd.forceJumpSound = 1;
				BG_ForcePowerKill(pm->ps);
				// MP: no cost of its own - the Force Speed it needs costs 50 to switch on (SP: FORCE_LONGJUMP_POWER more)
				return qtrue;
			}
			if (PM_InCartwheel(pm->ps->legsAnim)
				|| PM_InButterfly(pm->ps->legsAnim))
			{
				//can't keep jumping up in cartwheels, ariels and butterflies
			}
			else if (PM_ForceJumpingUp() && pm->ps->pm_flags & PMF_JUMP_HELD)
			{
				//holding jump in air
				float curHeight = pm->ps->origin[2] - pm->ps->fd.forceJumpZStart;
				//check for max force jump level and cap off & cut z vel
				if ((curHeight <= forceJumpHeight[0] || //still below minimum jump height
					pm->ps->fd.forcePower && pm->cmd.upmove >= 10) &&
					////still have force power available and still trying to jump up
					curHeight < forceJumpHeight[pm->ps->fd.forcePowerLevel[FP_LEVITATION]] &&
					pm->ps->fd.forceJumpZStart) //still below maximum jump height
				{
					//can still go up
					if (curHeight > forceJumpHeight[0])
					{
						//passed normal jump height  *2?
						if (!(pm->ps->fd.forcePowersActive & 1 << FP_LEVITATION)) //haven't started forcejump yet
						{
							//start force jump
							pm->ps->fd.forcePowersActive |= 1 << FP_LEVITATION;
							pm->ps->fd.forceJumpSound = 1;
							//play flip
							if (PM_InAirKickingAnim(pm->ps->legsAnim) && pm->ps->legsTimer)
							{
								//still in kick
							}
							else if ((pm->cmd.forwardmove || pm->cmd.rightmove) && //pushing in a dir
								pm->ps->legsAnim != BOTH_FLIP_F && //not already flipping
								pm->ps->legsAnim != BOTH_FLIP_F2 &&
								pm->ps->legsAnim != BOTH_FLIP_B &&
								pm->ps->legsAnim != BOTH_FLIP_R &&
								pm->ps->legsAnim != BOTH_FLIP_L &&
								pm->ps->legsAnim != BOTH_ALORA_FLIP_1_MD2 &&
								pm->ps->legsAnim != BOTH_ALORA_FLIP_2_MD2 &&
								pm->ps->legsAnim != BOTH_ALORA_FLIP_3_MD2 &&
								pm->ps->legsAnim != BOTH_ALORA_FLIP_1 &&
								pm->ps->legsAnim != BOTH_ALORA_FLIP_2 &&
								pm->ps->legsAnim != BOTH_ALORA_FLIP_3
								&& allowFlips)
							{
								int anim = BOTH_FORCEINAIR1;
								int parts = SETANIM_BOTH;

								if (pm->cmd.forwardmove > 0)
								{
									if (pm_entSelf->s.NPC_class == CLASS_ALORA && Q_irand(0, 3))
									{
										anim = Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3);
									}
									else
									{
										anim = BOTH_FLIP_F;
									}
								}
								else if (pm->cmd.forwardmove < 0)
								{
									anim = BOTH_FLIP_B;
								}
								else if (pm->cmd.rightmove > 0)
								{
									anim = BOTH_FLIP_R;
								}
								else if (pm->cmd.rightmove < 0)
								{
									anim = BOTH_FLIP_L;
								}
								if (pm->ps->weaponTime)
								{
									parts = SETANIM_LEGS;
								}

								PM_SetAnim(parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
							{
								vec3_t facingFwd = { 0 }, facingRight = { 0 }, facingAngles = { 0 };
								int anim = -1;
								float dotR = 0.0f, dotF = 0.0f;

								VectorSet(facingAngles, 0, pm->ps->viewangles[YAW], 0);

								AngleVectors(facingAngles, facingFwd, facingRight, NULL);
								dotR = DotProduct(facingRight, pm->ps->velocity);
								dotF = DotProduct(facingFwd, pm->ps->velocity);

								if (fabs(dotR) > fabs(dotF) * 1.5)
								{
									if (dotR > 150)
									{
										anim = BOTH_FORCEJUMPRIGHT1;
									}
									else if (dotR < -150)
									{
										anim = BOTH_FORCEJUMPLEFT1;
									}
								}
								else
								{
									if (dotF > 150)
									{
										if (pm->ps->weapon == WP_SABER) //saber out
										{
											anim = BOTH_FORCEJUMP2;
										}
										else
										{
											anim = BOTH_FORCEJUMP1;
										}
									}
									else if (dotF < -150)
									{
										anim = BOTH_FORCEJUMPBACK1;
									}
								}
								if (anim != -1)
								{
									int parts = SETANIM_BOTH;
									if (pm->ps->weaponTime)
									{
										//FIXME: really only care if we're in a saber attack anim...
										parts = SETANIM_LEGS;
									}

									PM_SetAnim(parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
						}
						else
						{
							//jump is already active (the anim has started)
							if (pm->ps->legsTimer < 1)
							{
								//not in the middle of a legsAnim
								int anim = pm->ps->legsAnim;
								int newAnim = -1;
								switch (anim)
								{
								case BOTH_FORCEJUMP1_VADER:
								case BOTH_FORCEJUMP1_PAL:
								case BOTH_FORCEJUMP1:
								case BOTH_FORCEJUMP2:
									newAnim = BOTH_FORCELAND1;
									break;
								case BOTH_FORCEJUMPBACK1:
									newAnim = BOTH_FORCELANDBACK1;
									break;
								case BOTH_FORCEJUMPLEFT1:
									newAnim = BOTH_FORCELANDLEFT1;
									break;
								case BOTH_FORCEJUMPRIGHT1:
									newAnim = BOTH_FORCELANDRIGHT1;
									break;
								default:;
								}
								if (newAnim != -1)
								{
									int parts = SETANIM_BOTH;
									if (pm->ps->weaponTime)
									{
										parts = SETANIM_LEGS;
									}

									PM_SetAnim(parts, newAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
						}
					}

					//need to scale this down, start with height velocity (based on max force jump height) and scale down to regular jump vel
					pm->ps->velocity[2] = (forceJumpHeight[pm->ps->fd.forcePowerLevel[FP_LEVITATION]] - curHeight) /
						forceJumpHeight[pm->ps->fd.forcePowerLevel[FP_LEVITATION]] * forceJumpStrength[pm->ps->fd.
						forcePowerLevel[FP_LEVITATION]]; //JUMP_VELOCITY;
					pm->ps->velocity[2] /= 10;
					pm->ps->velocity[2] += JUMP_VELOCITY;
					pm->ps->pm_flags |= PMF_JUMP_HELD;
				}
				else if (curHeight > forceJumpHeight[0] && curHeight < forceJumpHeight[pm->ps->fd.forcePowerLevel[
					FP_LEVITATION]] - forceJumpHeight[0])
				{
					//still have some headroom, don't totally stop it
					if (pm->ps->velocity[2] > JUMP_VELOCITY)
					{
						pm->ps->velocity[2] = JUMP_VELOCITY;
					}
				}
				else
				{
					pm->ps->velocity[2] = 0;
				}
				pm->cmd.upmove = 0;
				return qfalse;
			}
			else if (pm->cmd.upmove > 0 && pm->ps->velocity[2] < -10)
			{
				//can't keep jumping, turn on jetpack?
#ifdef _GAME
				if (g_entities[pm->ps->clientNum].client && pm->ps->stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK
					&& !g_entities[pm->ps->clientNum].client->jetPackOn && pm->ps->jetpackFuel > 10)
				{
					ItemUse_Jetpack(&g_entities[pm->ps->clientNum]);
				}
#endif
			}
		}
	}

#endif

	//Not jumping
	if (pm->cmd.upmove < 10 && pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		return qfalse;
	}

	// must wait for jump to be released
	if (pm->ps->pm_flags & PMF_JUMP_HELD)
	{
		// clear upmove so cmdscale doesn't lower running speed
		pm->cmd.upmove = 0;
		return qfalse;
	}

	if (pm->ps->gravity <= 0)
	{
		//in low grav, you push in the dir you're facing as long as there is something behind you to shove off of
		vec3_t forward = { 0 }, back = { 0 };
		trace_t trace = { 0 };

		AngleVectors(pm->ps->viewangles, forward, NULL, NULL);
		VectorMA(pm->ps->origin, -8, forward, back);
		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, back, pm->ps->clientNum, pm->tracemask);

		if (trace.fraction <= 1.0f)
		{
			if (pm->ps->weapon == WP_SABER)
			{
				VectorMA(pm->ps->velocity, JUMP_VELOCITY * 2, forward, pm->ps->velocity);
				PM_SetAnim(SETANIM_LEGS, BOTH_FORCEJUMP2,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
			}
			else
			{
				VectorMA(pm->ps->velocity, JUMP_VELOCITY * 2, forward, pm->ps->velocity);
				PM_SetAnim(SETANIM_LEGS, BOTH_FORCEJUMP1,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
			}
		} //else no surf close enough to push off of
		pm->cmd.upmove = 0;
	}
	else if (pm->cmd.upmove > 0 && pm->waterlevel < 2 &&
		pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 &&
		!(pm->ps->pm_flags & PMF_JUMP_HELD) &&
		!PM_IsRocketTrooper() &&
		!BG_HasYsalamiri(pm->gametype, pm->ps) &&
		BG_CanUseFPNow(pm->gametype, pm->ps, pm->cmd.serverTime, FP_LEVITATION))
	{
		qboolean allowWallRuns = qtrue;
		qboolean allowWallFlips = qtrue;
		qboolean allowWallGrabs = qtrue;

		// The character's saber flags apply regardless of the weapon currently held, as in SP.
		{
			if (saber1 && saber1->saberFlags & SFL_NO_WALL_RUNS)
			{
				allowWallRuns = qfalse;
			}
			if (saber2 && saber2->saberFlags & SFL_NO_WALL_RUNS)
			{
				allowWallRuns = qfalse;
			}
			if (saber1 && saber1->saberFlags & SFL_NO_WALL_FLIPS)
			{
				allowWallFlips = qfalse;
			}
			if (saber2 && saber2->saberFlags & SFL_NO_WALL_FLIPS)
			{
				allowWallFlips = qfalse;
			}
			if (saber1 && saber1->saberFlags & SFL_NO_FLIPS)
			{
				allowFlips = qfalse;
			}
			if (saber2 && saber2->saberFlags & SFL_NO_FLIPS)
			{
				allowFlips = qfalse;
			}
			if (saber1 && saber1->saberFlags & SFL_NO_WALL_GRAB)
			{
				allowWallGrabs = qfalse;
			}
			if (saber2 && saber2->saberFlags & SFL_NO_WALL_GRAB)
			{
				allowWallGrabs = qfalse;
			}
		}

		if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
		{
			//on the ground
			//check for left-wall and right-wall special jumps
			int anim = -1;
			float vertPush = 0;
			if (pm->cmd.rightmove > 0 && pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
			{
				//strafing right
				if (pm->cmd.forwardmove > 0)
				{
					//wall-run
					if (allowWallRuns && PM_WallRunSprintOk())
					{
						vertPush = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
						anim = BOTH_WALL_RUN_RIGHT;
					}
				}
				else if (pm->cmd.forwardmove == 0)
				{
					//wall-flip
					if (allowWallFlips)
					{
						vertPush = forceJumpStrength[FORCE_LEVEL_2] / 2.25f;
						anim = BOTH_WALL_FLIP_RIGHT;
					}
				}
			}
			else if (pm->cmd.rightmove < 0 && pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
			{
				//strafing left
				if (pm->cmd.forwardmove > 0)
				{
					//wall-run
					if (allowWallRuns && PM_WallRunSprintOk())
					{
						vertPush = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
						anim = BOTH_WALL_RUN_LEFT;
					}
				}
				else if (pm->cmd.forwardmove == 0)
				{
					//wall-flip
					if (allowWallFlips)
					{
						vertPush = forceJumpStrength[FORCE_LEVEL_2] / 2.25f;
						anim = BOTH_WALL_FLIP_LEFT;
					}
				}
			}
			else if (pm->cmd.forwardmove < 0 && !(pm->cmd.buttons & BUTTON_ATTACK))
			{
				//backflip
				if (allowFlips && BG_EnoughForcePowerForMove(FATIGUE_BACKFLIP_ATARU, isPlayer)
					&& saber1 && !saber2 && pm->ps->fd.saberAnimLevel == SS_DUAL)
				{
					vertPush = JUMP_VELOCITY;
					anim = PM_BackFlipAnim();
					PM_AddFatigue(pm->ps, FATIGUE_BACKFLIP_ATARU);
				}
				else if (allowFlips && BG_EnoughForcePowerForMove(FATIGUE_BACKFLIP, isPlayer))
				{
					vertPush = JUMP_VELOCITY;
					anim = PM_BackFlipAnim();
					PM_AddFatigue(pm->ps, FATIGUE_BACKFLIP);
				}
			}

			vertPush += 128; //give them an extra shove

			if (anim != -1)
			{
				vec3_t fwd = { 0 }, right = { 0 }, traceto = { 0 }, mins = { 0 }, maxs = { 0 }, fwdAngles = { 0 };
				vec3_t idealNormal = { 0 }, wallNormal = { 0 };
				trace_t trace = { 0 };
				qboolean doTrace = qfalse;
				int contents = MASK_SOLID;
				int playercontents = MASK_PLAYERSOLID;

				VectorSet(mins, pm->mins[0], pm->mins[1], 0);
				VectorSet(maxs, pm->maxs[0], pm->maxs[1], 24);
				VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);

				memset(&trace, 0, sizeof trace); //to shut the compiler up

				AngleVectors(fwdAngles, fwd, right, NULL);

				//trace-check for a wall, if necc.
				switch (anim)
				{
				case BOTH_WALL_FLIP_LEFT:
					//NOTE: purposely falls through to next case!
				case BOTH_WALL_RUN_LEFT:
					doTrace = qtrue;
					VectorMA(pm->ps->origin, -16, right, traceto);
					break;

				case BOTH_WALL_FLIP_RIGHT:
					//NOTE: purposely falls through to next case!
				case BOTH_WALL_RUN_RIGHT:
					doTrace = qtrue;
					VectorMA(pm->ps->origin, 16, right, traceto);
					break;

				case BOTH_WALL_FLIP_BACK1:
					doTrace = qtrue;
					VectorMA(pm->ps->origin, 16, fwd, traceto);
					break;
				default:;
				}

				if (doTrace)
				{
					if (pm->ps->userInt2 == 0)
					{
						pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, contents);
					}
					else
					{
						pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, playercontents);
					}

					VectorCopy(trace.plane.normal, wallNormal);
					VectorNormalize(wallNormal);
					VectorSubtract(pm->ps->origin, traceto, idealNormal);
					VectorNormalize(idealNormal);
				}

				if (!doTrace || trace.fraction < 1.0f && (trace.entityNum < MAX_CLIENTS || DotProduct(
					wallNormal, idealNormal) > 0.7))
				{
					//there is a wall there.. or hit a client
					if (anim != BOTH_WALL_RUN_LEFT
						&& anim != BOTH_WALL_RUN_RIGHT
						&& anim != BOTH_FORCEWALLRUNFLIP_START
						|| wallNormal[2] >= 0.0f && wallNormal[2] <= 0.4f/*MAX_WALL_RUN_Z_NORMAL*/)
					{
						//wall-runs can only run on perfectly flat walls, sorry.
						int parts = 0;
						//move me to side
						if (anim == BOTH_WALL_FLIP_LEFT)
						{
							pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
							VectorMA(pm->ps->velocity, 150, right, pm->ps->velocity);
						}
						else if (anim == BOTH_WALL_FLIP_RIGHT)
						{
							pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
							VectorMA(pm->ps->velocity, -150, right, pm->ps->velocity);
						}
						else if (anim == BOTH_FLIP_BACK1
							|| anim == BOTH_FLIP_BACK2
							|| anim == BOTH_FLIP_BACK3
							|| anim == BOTH_WALL_FLIP_BACK1)
						{
							pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
							VectorMA(pm->ps->velocity, -150, fwd, pm->ps->velocity);
						}

						if (pm->ps->userInt2 == 1)
						{
							if (doTrace && anim != BOTH_WALL_RUN_LEFT && anim != BOTH_WALL_RUN_RIGHT)
							{
								if (trace.entityNum < MAX_CLIENTS)
								{
									pm->ps->forceKickFlip = trace.entityNum + 1;
									//let the server know that this person gets kicked by this client
								}
							}
						}

						//up
						if (vertPush)
						{
							pm->ps->velocity[2] = vertPush;
							pm->ps->fd.forcePowersActive |= 1 << FP_LEVITATION;
						}
						//animate me
						parts = SETANIM_LEGS;
						if (anim == BOTH_BUTTERFLY_LEFT)
						{
							parts = SETANIM_BOTH;
							pm->cmd.buttons &= ~BUTTON_ATTACK;
							pm->ps->saberMove = LS_NONE;
						}
						else if (!pm->ps->weaponTime) //not firing
						{
							parts = SETANIM_BOTH;
						}
						PM_SetAnim(parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						if (anim == BOTH_BUTTERFLY_LEFT)
						{
							pm->ps->weaponTime = pm->ps->torsoTimer;
						}
						PM_SetForceJumpZStart(pm->ps->origin[2]); //so we don't take damage if we land at same height
						pm->ps->pm_flags |= PMF_JUMP_HELD;
						pm->cmd.upmove = 0;
						pm->ps->fd.forceJumpSound = 1;
					}
				}
			}
		}
		else
		{
			//in the air
			int legsAnim = pm->ps->legsAnim;

			if (legsAnim == BOTH_WALL_RUN_LEFT || legsAnim == BOTH_WALL_RUN_RIGHT)
			{
				//running on a wall
				vec3_t right = { 0 }, traceto = { 0 }, mins = { 0 }, maxs = { 0 }, fwdAngles = { 0 };
				trace_t trace = { 0 };
				int anim = -1;

				VectorSet(mins, pm->mins[0], pm->mins[0], 0);
				VectorSet(maxs, pm->maxs[0], pm->maxs[0], 24);
				VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);

				AngleVectors(fwdAngles, NULL, right, NULL);

				if (legsAnim == BOTH_WALL_RUN_LEFT)
				{
					if (pm->ps->legsTimer > 400)
					{
						//not at the end of the anim
						float anim_len = PM_AnimLength((animNumber_t)BOTH_WALL_RUN_LEFT) / WALL_RUN_ANIM_SCALE; // the wall-run anim plays slower
						if (pm->ps->legsTimer < anim_len - 400)
						{
							//not at start of anim
							VectorMA(pm->ps->origin, -16, right, traceto);
							anim = BOTH_WALL_RUN_LEFT_FLIP;
						}
					}
				}
				else if (legsAnim == BOTH_WALL_RUN_RIGHT)
				{
					if (pm->ps->legsTimer > 400)
					{
						//not at the end of the anim
						float anim_len = PM_AnimLength((animNumber_t)BOTH_WALL_RUN_RIGHT) / WALL_RUN_ANIM_SCALE; // the wall-run anim plays slower
						if (pm->ps->legsTimer < anim_len - 400)
						{
							//not at start of anim
							VectorMA(pm->ps->origin, 16, right, traceto);
							anim = BOTH_WALL_RUN_RIGHT_FLIP;
						}
					}
				}
				if (anim != -1)
				{
					pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum,
						CONTENTS_SOLID | CONTENTS_BODY);
					if (trace.fraction < 1.0f)
					{
						//flip off wall
						int parts = 0;

						if (anim == BOTH_WALL_RUN_LEFT_FLIP)
						{
							pm->ps->velocity[0] *= 0.5f;
							pm->ps->velocity[1] *= 0.5f;
							VectorMA(pm->ps->velocity, WALL_RUN_FLIP_PUSH, right, pm->ps->velocity); // far enough to reach the opposite wall (wall-to-wall jump)
						}
						else if (anim == BOTH_WALL_RUN_RIGHT_FLIP)
						{
							pm->ps->velocity[0] *= 0.5f;
							pm->ps->velocity[1] *= 0.5f;
							VectorMA(pm->ps->velocity, -WALL_RUN_FLIP_PUSH, right, pm->ps->velocity); // far enough to reach the opposite wall (wall-to-wall jump)
						}
						if (pm->ps->velocity[2] < WALL_RUN_FLIP_LIFT)
						{//a little lift for the wall-to-wall jump
							pm->ps->velocity[2] = WALL_RUN_FLIP_LIFT;
						}
						parts = SETANIM_LEGS;
						if (!pm->ps->weaponTime) //not firing
						{
							parts = SETANIM_BOTH;
						}
						PM_SetAnim(parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						pm->cmd.upmove = 0;
					}
				}
				if (pm->cmd.upmove != 0)
				{
					//jump failed, so don't try to do normal jump code, just return
					return qfalse;
				}
			}
			//NEW JKA
			else if (pm->ps->legsAnim == BOTH_FORCEWALLRUNFLIP_START)
			{
				vec3_t fwd = { 0 }, traceto = { 0 }, mins = { 0 }, maxs = { 0 }, fwdAngles = { 0 };
				trace_t trace = { 0 };
				int anim = -1;
				float anim_len = 0.0f;

				VectorSet(mins, pm->mins[0], pm->mins[0], 0.0f);
				VectorSet(maxs, pm->maxs[0], pm->maxs[0], 24.0f);
				//hmm, did you mean [1] and [1]?
				VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0.0f);
				AngleVectors(fwdAngles, fwd, NULL, NULL);

				assert(pm_entSelf); //null pm_entSelf would be a Bad Thing<tm>
				anim_len = BG_AnimLength(pm_entSelf->localAnimIndex, BOTH_FORCEWALLRUNFLIP_START);
				if (pm->ps->legsTimer < anim_len - 400)
				{
					//not at start of anim
					VectorMA(pm->ps->origin, 16, fwd, traceto);
					anim = BOTH_FORCEWALLRUNFLIP_END;
				}
				if (anim != -1)
				{
					pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum,
						CONTENTS_SOLID | CONTENTS_BODY);
					if (trace.fraction < 1.0f)
					{
						//flip off wall
						int parts = SETANIM_LEGS;

						pm->ps->velocity[0] *= 0.5f;
						pm->ps->velocity[1] *= 0.5f;
						VectorMA(pm->ps->velocity, -300, fwd, pm->ps->velocity);
						pm->ps->velocity[2] += 200;
						if (!pm->ps->weaponTime) //not firing
						{
							//not attacking, set anim on both
							parts = SETANIM_BOTH;
						}
						PM_SetAnim(parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						pm->cmd.upmove = 0;
						PM_AddEvent(EV_JUMP);
					}
				}
				if (pm->cmd.upmove != 0)
				{
					//jump failed, so don't try to do normal jump code, just return
					return qfalse;
				}
			}
			else if (pm->cmd.forwardmove > 0 //pushing forward
				&& pm->ps->fd.forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
				&& pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1
				&& PM_WalkableGroundDistance() <= 80
				//unfortunately we do not have a happy ground timer like SP (this would use up more bandwidth if we wanted prediction workign right), so we'll just use the actual ground distance.
				&& ((pm->ps->legsAnim == BOTH_JUMP1 || pm->ps->legsAnim == BOTH_JUMP1_MAUL || pm->ps->legsAnim == BOTH_JUMP1_VADER || pm->ps->legsAnim == BOTH_JUMP1_YODA) || pm->ps->legsAnim == BOTH_JUMP2 || pm->ps->legsAnim ==
					BOTH_INAIR1)) //not in a flip or spin or anything
			{
				//run up wall, flip backwards
				vec3_t fwd = { 0 }, traceto = { 0 }, mins = { 0 }, maxs = { 0 }, fwdAngles = { 0 };
				trace_t trace = { 0 };
				vec3_t idealNormal = { 0 };

				VectorSet(mins, pm->mins[0], pm->mins[1], pm->mins[2]);
				VectorSet(maxs, pm->maxs[0], pm->maxs[1], pm->maxs[2]);
				VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);

				AngleVectors(fwdAngles, fwd, NULL, NULL);
				VectorMA(pm->ps->origin, 32, fwd, traceto);

				pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, MASK_PLAYERSOLID);
				//FIXME: clip brushes too?
				VectorSubtract(pm->ps->origin, traceto, idealNormal);
				VectorNormalize(idealNormal);

				if (pm->ps->userInt2 == 1 && pm->ps->velocity[2] > 200 && !PM_InSpecialJump(pm->ps->legsAnim))
				{
					if (trace.fraction < 1.0f && trace.entityNum < MAX_CLIENTS)
					{
						int parts = SETANIM_LEGS;

						pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
						VectorMA(pm->ps->velocity, -150, fwd, pm->ps->velocity);
						pm->ps->velocity[2] += 128;

						if (!pm->ps->weaponTime) //not firing
						{
							parts = SETANIM_BOTH;
						}
						PM_SetAnim(parts, BOTH_WALL_FLIP_BACK1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

						pm->ps->legsTimer -= 600;
						//I force this anim to play to the end to prevent landing on your head and suddenly flipping over.
						//It is a bit too long at the end though, so I'll just shorten it.

						PM_SetForceJumpZStart(pm->ps->origin[2]); //so we don't take damage if we land at same height
						pm->cmd.upmove = 0;
						pm->ps->fd.forceJumpSound = 1;
						WP_ForcePowerDrain(pm->ps, FP_LEVITATION, 5);

						if (trace.entityNum < MAX_CLIENTS)
						{
							pm->ps->forceKickFlip = trace.entityNum + 1;
							//let the server know that this person gets kicked by this client
						}
					}
				}

				if (allowWallRuns)
				{
					//FIXME: have to be moving... make sure it's opposite the wall... or at least forward?
					int wallWalkAnim = BOTH_WALL_FLIP_BACK1;
					int parts = SETANIM_LEGS;
					int contents = MASK_PLAYERSOLID;
					if (pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_2)
					{
						wallWalkAnim = BOTH_FORCEWALLRUNFLIP_START;
						parts = SETANIM_BOTH;
					}
					else
					{
						if (!pm->ps->weaponTime) //not firing
						{
							parts = SETANIM_BOTH;
						}
					}
					if (1) //sure, we have it! Because I SAID SO.
					{
						vec3_t forward = { 0 }, trace_to = { 0 }, minimum_mins = { 0 }, maximum_maxs = { 0 }, angles = { 0 };
						trace_t trace_s = { 0 };
						vec3_t ideal_normal = { 0 };
						bgEntity_t* traceEnt = NULL;

						VectorSet(minimum_mins, pm->mins[0], pm->mins[1], 0.0f);
						VectorSet(maximum_maxs, pm->maxs[0], pm->maxs[1], 24.0f);
						VectorSet(angles, 0, pm->ps->viewangles[YAW], 0.0f);

						AngleVectors(angles, forward, NULL, NULL);
						VectorMA(pm->ps->origin, 32, forward, trace_to);

						pm->trace(&trace_s, pm->ps->origin, minimum_mins, maximum_maxs, trace_to, pm->ps->clientNum,
							contents);
						//FIXME: clip brushes too?
						VectorSubtract(pm->ps->origin, trace_to, ideal_normal);
						VectorNormalize(ideal_normal);

						traceEnt = PM_BGEntForNum(trace_s.entityNum);

						if (trace_s.fraction < 1.0f
							&& (trace_s.entityNum < ENTITYNUM_WORLD && traceEnt && traceEnt->s.solid != SOLID_BMODEL ||
								DotProduct(trace_s.plane.normal, ideal_normal) > 0.7)
							&& (traceEnt && (traceEnt->s.eType == ET_PLAYER || traceEnt->s.eType == ET_NPC) // (off a person: as before)
								|| PM_WallGoesOnUp(forward, contents)))
						{
							//there is a wall there
							pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
							if (wallWalkAnim == BOTH_FORCEWALLRUNFLIP_START)
							{
								pm->ps->velocity[2] = forceJumpStrength[FORCE_LEVEL_3] / 2.0f;
							}
							else
							{
								VectorMA(pm->ps->velocity, -150, forward, pm->ps->velocity);
								pm->ps->velocity[2] += 150.0f;
							}
							//animate me
							PM_SetAnim(parts, wallWalkAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							PM_SetForceJumpZStart(pm->ps->origin[2]);
							//so we don't take damage if we land at same height
							pm->cmd.upmove = 0;
							pm->ps->fd.forceJumpSound = 1;
							WP_ForcePowerDrain(pm->ps, FP_LEVITATION, 5);

							if (pm->ps->userInt2 == 1)
							{
								if (traceEnt && (traceEnt->s.eType == ET_PLAYER || traceEnt->s.eType == ET_NPC))
								{
									//kick that thang!
									pm->ps->forceKickFlip = traceEnt->s.number + 1;
								}
							}
							pm->cmd.rightmove = pm->cmd.forwardmove = 0;
						}
					}
				}
			}
			else if ((!PM_InSpecialJump(legsAnim) //not in a special jump anim
				|| PM_InReboundJump(legsAnim) //we're already in a rebound
				|| PM_InBackFlip(legsAnim)) //a backflip (needed so you can jump off a wall behind you)
				&& pm->ps->velocity[2] > -1200 //not falling down very fast
				&& !(pm->ps->pm_flags & PMF_JUMP_HELD) //have to have released jump since last press
				&& (pm->cmd.forwardmove || pm->cmd.rightmove) //pushing in a direction
				&& pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //level 1 jump or better
				&& BG_CanUseFPNow(pm->gametype, pm->ps, pm->cmd.serverTime, FP_LEVITATION)
				&& pm->ps->origin[2] - pm->ps->fd.forceJumpZStart < forceJumpHeightMax[FORCE_LEVEL_3] -
				BG_ForceWallJumpStrength() / 2.0f)
				//can fit at least one more wall jump in (yes, using "magic numbers"... for now)
			{
				//see if we're pushing at a wall and jump off it if so
				if (allowWallGrabs)
				{
					vec3_t checkDir = { 0 }, mins = { 0 }, maxs = { 0 }, fwdAngles = { 0 };
					trace_t trace = { 0 };
					int anim = -1;

					VectorSet(mins, pm->mins[0], pm->mins[1], 0.0f);
					VectorSet(maxs, pm->maxs[0], pm->maxs[1], 24.0f);
					VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0.0f);

					if (pm->cmd.rightmove)
					{
						if (pm->cmd.rightmove > 0)
						{
							anim = BOTH_FORCEWALLREBOUND_RIGHT;
							AngleVectors(fwdAngles, NULL, checkDir, NULL);
						}
						else if (pm->cmd.rightmove < 0)
						{
							anim = BOTH_FORCEWALLREBOUND_LEFT;
							AngleVectors(fwdAngles, NULL, checkDir, NULL);
							VectorScale(checkDir, -1, checkDir);
						}
					}
					else if (pm->cmd.forwardmove > 0)
					{
						anim = BOTH_FORCEWALLREBOUND_FORWARD;
						AngleVectors(fwdAngles, checkDir, NULL, NULL);
					}
					else if (pm->cmd.forwardmove < 0)
					{
						anim = BOTH_FORCEWALLREBOUND_BACK;
						AngleVectors(fwdAngles, checkDir, NULL, NULL);
						VectorScale(checkDir, -1, checkDir);
					}
					if (anim != -1)
					{
						vec3_t idealNormal = { 0 };
						vec3_t traceto = { 0 };
						//trace in the dir we're pushing in and see if there's a vertical wall there
						bgEntity_t* traceEnt = NULL;

						VectorMA(pm->ps->origin, 8, checkDir, traceto);
						pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, CONTENTS_SOLID);
						//FIXME: clip brushes too?
						VectorSubtract(pm->ps->origin, traceto, idealNormal);
						VectorNormalize(idealNormal);
						traceEnt = PM_BGEntForNum(trace.entityNum);
						if (trace.fraction < 1.0f
							&& fabs(trace.plane.normal[2]) <= 0.2f /*MAX_WALL_GRAB_SLOPE*/
							&& (trace.entityNum < ENTITYNUM_WORLD && traceEnt && traceEnt->s.solid != SOLID_BMODEL ||
								DotProduct(trace.plane.normal, idealNormal) > 0.7)
							&& (traceEnt && (traceEnt->s.eType == ET_PLAYER || traceEnt->s.eType == ET_NPC) // (off a person: as before)
								|| PM_WallGoesOnUp(checkDir, CONTENTS_SOLID)))
						{
							//there is a wall there
							float dot = DotProduct(pm->ps->velocity, trace.plane.normal);
							if (dot < 1.0f)
							{
								//can't be heading *away* from the wall!
								//grab it!
								PM_GrabWallForJump(anim);
							}
						}
					}
				}
			}
			else
			{
				//FIXME: if in a butterfly, kick people away?
			}
			//END NEW JKA
		}
	}

	if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
	{
		if (!(pm->waterlevel == 1 && pm->cmd.upmove > 0 && pm->ps->fd.forcePowerLevel[FP_LEVITATION] == FORCE_LEVEL_3 &&
			pm->ps->fd.forcePower >= 5))
		{
			return qfalse;
		}
		// jumping out of water uses some force
		pm->ps->fd.forcePower -= 5;
	}

	if (pm->ps->fd.forcePower < FATIGUE_JUMP)
	{
		//too tired to jump
		return qfalse;
	}

	PM_AddFatigue(pm->ps, FATIGUE_JUMP);

	if (pm->cmd.upmove > 0)
	{
		//no special jumps
		pm->ps->velocity[2] = JUMP_VELOCITY;
#ifdef _GAME
		if (g_entities[pm->ps->clientNum].client->skillLevel[SK_ACROBATICS])
			pm->ps->velocity[2] += 155;
#endif
		PM_SetForceJumpZStart(pm->ps->origin[2]); //so we don't take damage if we land at same height
		pm->ps->pm_flags |= PMF_JUMP_HELD;
	}

	//Jumping
	pml.groundPlane = qfalse;
	pml.walking = qfalse;
	pm->ps->pm_flags |= PMF_JUMP_HELD;
	pm->ps->groundEntityNum = ENTITYNUM_NONE;
	PM_SetForceJumpZStart(pm->ps->origin[2]);
	PM_SPJumpZStart(pm->ps->origin[2]); // (SP: jumpZStart)

	PM_AddEvent(EV_JUMP);

	//Set the animations
	if (pm->ps->gravity > 0 && !PM_InSpecialJump(pm->ps->legsAnim))
	{
		PM_JumpForDir();
	}

	return qtrue;
}

static qboolean LedgeTrace(trace_t* trace, vec3_t dir, float* lerpup, float* lerpfwd, float* lerpyaw)
{
	//scan for for a ledge in the given direction
	vec3_t traceTo = { 0 }, traceFrom = { 0 }, wallangles = { 0 };
	//the grab heights are where the hands are; scale them with the model (normal size: unchanged).
	//Bigger models keep the normal lowest grab height so they can still grab ledges at chest height
	//(they hang lower then, or as before if their body does not fit below the ledge).
	float grab_min_height = PM_LedgeScaledHeight(LEDGEGRABMINHEIGHT);
	float grab_max_height = PM_LedgeScaledHeight(LEDGEGRABMAXHEIGHT);

	if (grab_min_height > LEDGEGRABMINHEIGHT)
	{
		grab_min_height = LEDGEGRABMINHEIGHT;
	}
	if (grab_max_height - grab_min_height < LEDGEGRABMAXHEIGHT - LEDGEGRABMINHEIGHT)
	{
		//small models keep the normal size search window so they still find ledges
		grab_max_height = grab_min_height + (LEDGEGRABMAXHEIGHT - LEDGEGRABMINHEIGHT);
	}
	VectorMA(pm->ps->origin, PM_LedgeScaledDistance(), dir, traceTo);
	VectorCopy(pm->ps->origin, traceFrom);

	traceFrom[2] += grab_min_height;
	traceTo[2] += grab_min_height;

	pm->trace(trace, traceFrom, NULL, NULL, traceTo, pm->ps->clientNum, pm->tracemask);

	if (trace->fraction < 1 && LedgeGrabableEntity(trace->entityNum))
	{
		//hit a wall, pop into the wall and fire down to find top of wall
		VectorMA(trace->endpos, 0.5, dir, traceTo);

		VectorCopy(traceTo, traceFrom);

		traceFrom[2] += grab_max_height - grab_min_height;

		pm->trace(trace, traceFrom, NULL, NULL, traceTo, pm->ps->clientNum, pm->tracemask);

		if (trace->fraction == 1.0 || trace->startsolid || !LedgeGrabableEntity(trace->entityNum))
		{
			return qfalse;
		}
	}

	//check to make sure we found a good top surface and go from there
	vectoangles(trace->plane.normal, wallangles);
	if (wallangles[PITCH] > -45)
	{
		//no ledge or the ledge is too steep
		return qfalse;
	}
	VectorCopy(trace->endpos, traceTo);
	//hang so the (scaled) model's hands are on the ledge
	*lerpup = trace->endpos[2] - pm->ps->origin[2] - PM_LedgeScaledHeight(LEDGEVERTOFFSET);

	VectorCopy(pm->ps->origin, traceFrom);
	traceTo[2] -= 1;

	traceFrom[2] = traceTo[2];

	pm->trace(trace, traceFrom, NULL, NULL, traceTo, pm->ps->clientNum, pm->tracemask);

	vectoangles(trace->plane.normal, wallangles);
	if (trace->fraction == 1.0
		|| wallangles[PITCH] > 20 || wallangles[PITCH] < -20
		|| !LedgeGrabableEntity(trace->entityNum))
	{
		//no ledge or too steep of a ledge
		return qfalse;
	}

	*lerpfwd = Distance(trace->endpos, traceFrom) - PM_LedgeScaledHorOffset();
	*lerpyaw = vectoyaw(trace->plane.normal) + 180;
	return qtrue;
}

//check for ledge grab

static qboolean PM_IsGunner(void)
{
	switch (pm->ps->weapon)
	{
	case WP_NOGHRI_STICK:
	case WP_TUSKEN_RIFLE:
	case WP_TUSKEN_STAFF:
	case WP_STUN_BATON:
	case WP_MELEE:
	case WP_BRYAR_PISTOL:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_CONCUSSION:
	case WP_DROIDEKA:
	case WP_BRYAR_OLD:
		return qtrue;
	default:;
	}
	return qfalse;
}

// DH 2026-10-26: no ledge grab from the ground or a small hop (running past a ledge at head height, off a step or over a
// bump grabbed it): the feet must be g_ledgeGrabMinAir units or more above the floor, so a ledge has to be jumped up to.
// 0 = the old behaviour.
static qboolean PM_LedgeGrabHighEnough(void)
{
	const float min_air = g_ledgeGrabMinAir.value;
	trace_t tr = { 0 };
	vec3_t down = { 0 };

	if (min_air <= 0.0f)
	{
		return qtrue;
	}
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		return qfalse;
	}
	VectorCopy(pm->ps->origin, down);
	down[2] -= min_air;
	pm->trace(&tr, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask);
	return tr.fraction < 1.0f || tr.startsolid ? qfalse : qtrue;
}

static void PM_RemoveSprintFlag(qboolean removeFlag);

// both hands go on the ledge: the saber off, a gun away (as the old ledge grab)
static void PM_LedgeHandsFree(void)
{
	pm->ps->weaponTime = 0;
	pm->ps->saberMove = 0;
	pm->cmd.upmove = 0;
	//We are clear to latch to the wall
	// (any lit blade: with one of two sabers on - saberHolstered 1 - it stayed lit at the ledge)
	if (pm->ps->weapon == WP_SABER && pm->ps->saberHolstered < 2)
	{
		pm->ps->saberHolstered = 2;
#ifdef _GAME
		G_Sound(&g_entities[pm->ps->clientNum], CHAN_BODY, G_SoundIndex("sound/weapons/saber/saberoff.mp3"));
#endif
	}
	else if (PM_IsGunner() == qtrue)
	{
		pm->ps->weapon = WP_MELEE;
#ifdef _GAME
		G_Sound(&g_entities[pm->ps->clientNum], CHAN_BODY, G_SoundIndex("sound/weapons/change.wav"));
#endif
	}
}

// The mantle keeps a gun in his hand - it is over in a second, and with the hang's rule the gun came back by itself
// half way up and its clips played over the climb. A lightsaber goes off as at the hang (DH 2026-12-13): both hands
// are on the top. A swing ends.
static void PM_LedgeMantleHands(void)
{
	pm->ps->weaponTime = 0;
	pm->cmd.upmove = 0;
	if (pm->ps->weapon == WP_SABER)
	{
		pm->ps->saberMove = LS_NONE;
		pm->ps->saberBlocked = BLOCKED_NONE;
		if (pm->ps->saberHolstered < 2)
		{
			pm->ps->saberHolstered = 2;
#ifdef _GAME
			G_Sound(&g_entities[pm->ps->clientNum], CHAN_BODY, G_SoundIndex("sound/weapons/saber/saberoff.mp3"));
#endif
		}
	}
}

// The mantle (DH 2026-12-13): the top ahead is too low to hang from - his feet would be in the floor -, but more than
// a step above his feet: he climbs straight onto it. The hands go on the top where he is, and the merc pull up takes
// him up from there: the clip is entered at the frame its box is as high above the hang spot as his is now
// (EV_LEDGE_MANTLE tells the cgame where), PM_LedgeMoveModern does the rest as after a hang. In the air only, pushing
// forward, by the ledge grab's rules (PM_CheckGrab); not while the jump still takes him up - it may land on the top.
static qboolean PM_CheckMantle(const vec3_t fwd)
{
	ledgeSpot_t ls;
	trace_t tr;
	vec3_t hang = { 0 }, spot = { 0 };
	const float scale = PM_LedgeModelScale();
	const float vert = PM_LedgeHangHeight();
	int frames = 0;
	const float* tab = BG_LedgePullTable(BOTH_LEDGE_MERCPULL, &frames);
	float up, q, dur;

	if (!PM_LedgeMantleOn() || !tab || pm->cmd.forwardmove <= 0 || pm->ps->velocity[2] > LEDGE_MANTLE_RISE_MAX
		|| !pm->animations || pm->animations[BOTH_LEDGE_MERCPULL].numFrames < 2)
	{
		return qfalse;
	}
	// a top from a step above his feet up to where he would hang with his feet on the floor
	if (!PM_LedgeFind(pm->ps->origin, fwd, MINS_Z + LEDGE_MANTLE_MIN_TOP, vert, &ls))
	{
		return qfalse;
	}
	up = pm->ps->origin[2] - (ls.top - vert); // his box is this far above the hang spot
	q = BG_LedgePullProgressAt(tab, frames, up / scale);
	if (up < 0.0f || q >= 1.0f)
	{
		return qfalse;
	}
	// room: to the hang distance where he is, from there up, over the edge, and a floor to stand on
	PM_LedgeHangSpot(pm->ps->origin, &ls, hang);
	VectorSet(spot, hang[0], hang[1], pm->ps->origin[2]);
	PM_LedgeBoxTrace(&tr, pm->ps->origin, spot);
	if (tr.fraction < 1.0f || tr.startsolid || !PM_LedgeRoomToClimb(hang, &ls, up, LEDGE_CLIMB_END_FWD))
	{
		return qfalse;
	}

	PM_LedgeMantleHands();
	VectorClear(pm->ps->velocity);
	PM_SetAnim(SETANIM_BOTH, BOTH_LEDGE_MERCPULL, SETANIM_FLAG_RESTART | SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	pm->ps->pm_flags |= PMF_STUCK_TO_WALL;
	// the rest of the clip (PM_LedgeAnimProgress reads the progress off the timer)
	dur = (pm->animations[pm->ps->legsAnim].numFrames - 1) * fabs((float)pm->animations[pm->ps->legsAnim].frameLerp);
	pm->ps->legsTimer = pm->ps->torsoTimer = (int)(dur * (1.0f - q) + 0.5f);
	pm->ps->weaponTime = pm->ps->legsTimer;
	PM_AddEventWithParm(EV_LEDGE_MANTLE, (int)(q * 255.0f + 0.5f)); // (and the grab's sound, as EV_JUMP)
	return qtrue;
}

// the hang spot holds the ledge: from there, facing the wall, the search the hang makes every move
// (PM_LedgeMoveModern, once the body is there) finds a ledge again. (2026-12-14, kejim_post: a wall with a trim
// 8 under its top and 8 out - the grab found the wall below the trim, the hang found the trim, which is no
// ledge, and let go 0.2 s after the grab started)
static qboolean PM_LedgeHeldAt(const vec3_t hang, const ledgeSpot_t* ls)
{
	const float vert = PM_LedgeHangHeight();
	vec3_t toWall = { 0 };
	ledgeSpot_t held;

	VectorScale(ls->normal, -1.0f, toWall);
	return PM_LedgeFind(hang, toWall, vert - 12.0f, vert + 12.0f, &held);
}

// modern ledge grab: grab the ledge the player is going at (see PM_LedgeMoveModern)
static void PM_RemoveSprintFlag(qboolean removeFlag);

static void PM_CheckGrabModern(void)
{
	vec3_t fwdAngles = { 0 }, fwd = { 0 }, right = { 0 }, dirs[2] = { { 0 } }, hang = { 0 };
	ledgeSpot_t ls;
	trace_t tr;
	float lo = PM_LedgeScaledHeight(LEDGEGRABMINHEIGHT);
	float hi = PM_LedgeScaledHeight(LEDGEGRABMAXHEIGHT);
	const float dz = pm->ps->velocity[2] * pml.frametime;
	int numDirs = 0, i, grabAnim;

	// the hands' window (as the old one), over the height this move covers: a fast fall can't skip a ledge, and
	// falling the hands still catch a top a bit below it
	if (lo > LEDGEGRABMINHEIGHT)
	{
		lo = LEDGEGRABMINHEIGHT;
	}
	if (hi - lo < LEDGEGRABMAXHEIGHT - LEDGEGRABMINHEIGHT)
	{
		hi = lo + (LEDGEGRABMAXHEIGHT - LEDGEGRABMINHEIGHT);
	}
	if (dz < 0.0f)
	{
		lo += dz - LEDGE_GRAB_GRACE;
	}
	else
	{
		hi += dz;
	}

	// which way: where he is going (pushing forward, or moving that way), else where he is pushing to
	VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);
	AngleVectors(fwdAngles, fwd, right, NULL);
	if (pm->cmd.forwardmove > 0 || pm->ps->velocity[0] * fwd[0] + pm->ps->velocity[1] * fwd[1] > 50.0f)
	{
		VectorCopy(fwd, dirs[numDirs]);
		numDirs++;
	}
	if (pm->cmd.rightmove)
	{
		VectorScale(right, pm->cmd.rightmove > 0 ? 1.0f : -1.0f, dirs[numDirs]);
		numDirs++;
	}
	else if (pm->cmd.forwardmove < 0)
	{
		VectorScale(fwd, -1.0f, dirs[numDirs]);
		numDirs++;
	}
	for (i = 0; i < numDirs; i++)
	{
		if (PM_LedgeFind(pm->ps->origin, dirs[i], lo, hi, &ls))
		{
			break;
		}
	}
	if (i < numDirs)
	{
		// room to hang there (the body goes there in LEDGE_ALIGN_MS) and to pull up from there, and the hang there
		// holds the ledge
		PM_LedgeHangSpot(pm->ps->origin, &ls, hang);
		PM_LedgeBoxTrace(&tr, pm->ps->origin, hang);
		if (tr.fraction < 1.0f || tr.startsolid
			|| !PM_LedgeRoomToClimb(hang, &ls, 0.0f, PM_LedgePullEndFwd(-1, hang, ls.normal))
			|| !PM_LedgeHeldAt(hang, &ls))
		{
			i = numDirs;
		}
	}
	if (i == numDirs)
	{
		// nothing to hang from: a lower top ahead is climbed straight onto (the mantle)
		PM_CheckMantle(fwd);
		return;
	}

	// (the sets' own grabs: by the speed he meets the ledge with)
	grabAnim = PM_LedgeGrabAnim(hang, ls.normal);

	PM_LedgeHandsFree();
	// no snap and no turn here: PM_LedgeMoveModern takes him to the hang spot, facing the wall
	VectorClear(pm->ps->velocity);
	PM_RemoveSprintFlag(qtrue); // (2026-12-14) on the ledge he no longer sprints
	PM_GrabWallForJump(grabAnim);
	pm->ps->weaponTime = pm->ps->legsTimer;
}

void PM_CheckGrab(void)
{
	vec3_t checkDir = { 0 }, traceTo = { 0 }, fwdAngles = { 0 };
	trace_t trace = { 0 };
	float lerpup = 0;
	float lerpfwd = 0;
	float lerpyaw = 0;
	qboolean skip_Cmdtrace = qfalse;
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE && pm->ps->inAirAnim)
	{
		//not in the air don't attempt a ledge grab
		return;
	}

	if (pm->ps->pm_type == PM_JETPACK)
	{
		//don't do ledgegrab checks while using the jetpack
		return;
	}

	if (pm->watertype & CONTENTS_LADDER)
	{
		//no
		return;
	}

	if (pm->waterlevel > 1)
	{
		//no
		return;
	}

	if (PM_InLedgeMove(pm->ps->legsAnim) || pm->ps->pm_type == PM_SPECTATOR
		|| PM_InSpecialJump(pm->ps->legsAnim)
		|| PM_CrouchAnim(pm->ps->legsAnim)
		|| pm->ps->pm_flags & PMF_DUCKED)
	{
		//already on ledge, a spectator, or in a special jump
		return;
	}

	// (2026-12-14, as SP) no sprint check here any more: the sprint flag stays on through the whole jump, so a jump out
	// of a sprint never grabbed a ledge. The grab ends the sprint. An overheated blaster still may not grab.
	if (is_holding_block_button ||
		pm->ps->BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		return;
	}

	if (pm->ps->velocity[0] == 0 && !PM_LedgeModern())
	{
		//Not moving forward
		return;
	}

#ifdef _GAME
	if (pm_entSelf->s.eType == ET_NPC)
	{
		return;
	}
#endif

	if (g_AllowLedgeGrab.integer == 0)
	{
		//Not allowed
		return;
	}

	if (!PM_LedgeGrabHighEnough())
	{
		//the ledge must be jumped up to (g_ledgeGrabMinAir)
		return;
	}

	if (PM_LedgeModern())
	{
		PM_CheckGrabModern();
		return;
	}

	//try looking in front of us first
	VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0.0f);
	AngleVectors(fwdAngles, checkDir, NULL, NULL);

	if (!VectorCompare(pm->ps->velocity, vec3_origin))
	{
		//player is moving
		if (LedgeTrace(&trace, checkDir, &lerpup, &lerpfwd, &lerpyaw))
		{
			skip_Cmdtrace = qtrue;
		}
	}

	if (!skip_Cmdtrace)
	{
		//no luck finding a ledge to grab based on movement.  Try looking for a ledge based on where the player is
		//TRYING to go.
		if (!pm->cmd.rightmove && !pm->cmd.forwardmove)
		{
			//no dice abort
			return;
		}
		if (pm->cmd.rightmove)
		{
			if (pm->cmd.rightmove > 0)
			{
				AngleVectors(fwdAngles, NULL, checkDir, NULL);
				VectorNormalize(checkDir);
			}
			else if (pm->cmd.rightmove < 0)
			{
				AngleVectors(fwdAngles, NULL, checkDir, NULL);
				VectorScale(checkDir, -1, checkDir);
				VectorNormalize(checkDir);
			}
		}
		else if (pm->cmd.forwardmove > 0)
		{
			//already tried this direction.
			return;
		}
		else if (pm->cmd.forwardmove < 0)
		{
			AngleVectors(fwdAngles, checkDir, NULL, NULL);
			VectorScale(checkDir, -1, checkDir);
			VectorNormalize(checkDir);
		}

		if (!LedgeTrace(&trace, checkDir, &lerpup, &lerpfwd, &lerpyaw))
		{
			//no dice
			return;
		}
	}

	VectorCopy(pm->ps->origin, traceTo);
	VectorMA(pm->ps->origin, lerpfwd, checkDir, traceTo);
	traceTo[2] += lerpup;

	//check to see if we can actually latch to that position.
	pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, traceTo, pm->ps->clientNum, MASK_PLAYERSOLID);
	if ((trace.fraction != 1 || trace.startsolid) && PM_LedgeModelScale() != 1.0f)
	{
		//the size compensated hang position is blocked, try the normal size one instead
		lerpup += PM_LedgeScaledHeight(LEDGEVERTOFFSET) - LEDGEVERTOFFSET;
		lerpfwd += PM_LedgeScaledHorOffset() - LEDGEHOROFFSET;

		VectorMA(pm->ps->origin, lerpfwd, checkDir, traceTo);
		traceTo[2] += lerpup;

		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, traceTo, pm->ps->clientNum, MASK_PLAYERSOLID);
	}
	if (trace.fraction != 1 || trace.startsolid)
	{
		return;
	}

	//turn to face wall
	pm->ps->viewangles[YAW] = lerpyaw;
	PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
	pm->cmd.angles[YAW] = ANGLE2SHORT(pm->ps->viewangles[YAW]) - pm->ps->delta_angles[YAW];
	pm->ps->weaponTime = 0;
	pm->ps->saberMove = 0;
	pm->cmd.upmove = 0;
	//We are clear to latch to the wall
	if (pm->ps->weapon == WP_SABER && !pm->ps->saberHolstered)
	{
		pm->ps->saberHolstered = 2;
#ifdef _GAME
		gentity_t* self = &g_entities[pm->ps->clientNum];
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/saber/saberoff.mp3"));
#endif
	}
	else
	{
		if (PM_IsGunner() == qtrue)
		{
			pm->ps->weapon = WP_MELEE;
#ifdef _GAME
			gentity_t* self = &g_entities[pm->ps->clientNum];
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/change.wav"));
#endif
		}
	}
	VectorCopy(trace.endpos, pm->ps->origin);
	VectorCopy(vec3_origin, pm->ps->velocity);
	PM_RemoveSprintFlag(qtrue); // (2026-12-14) on the ledge he no longer sprints
	PM_GrabWallForJump(BOTH_LEDGE_GRAB);
	pm->ps->weaponTime = pm->ps->legsTimer;
}

/*
=============
PM_CheckWaterJump
=============
*/
static qboolean PM_CheckWaterJump(void)
{
	vec3_t spot = { 0 };
	vec3_t flatforward = { 0 };

	if (pm->ps->pm_time)
	{
		return qfalse;
	}

	if (pm->cmd.forwardmove <= 0 && pm->cmd.upmove <= 0)
	{
		//they must not want to get out?
		return qfalse;
	}

	// check for water jump
	if (pm->waterlevel != 2)
	{
		return qfalse;
	}

	if (pm->watertype & CONTENTS_LADDER)
	{
		if (pm->ps->velocity[2] <= 0)
			return qfalse;
	}

	flatforward[0] = pml.forward[0];
	flatforward[1] = pml.forward[1];
	flatforward[2] = 0;
	VectorNormalize(flatforward);

	VectorMA(pm->ps->origin, 30, flatforward, spot);
	spot[2] += 24;
	int cont = pm->pointcontents(spot, pm->ps->clientNum);
	if (!(cont & CONTENTS_SOLID))
	{
		return qfalse;
	}

	spot[2] += 16;
	cont = pm->pointcontents(spot, pm->ps->clientNum);
	if (cont & (CONTENTS_SOLID | CONTENTS_PLAYERCLIP | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA | CONTENTS_BODY))
	{
		return qfalse;
	}

	// jump out of water
	VectorScale(pml.forward, 200, pm->ps->velocity);
	pm->ps->velocity[2] = 350 + (pm->waterlevel - pm->ps->origin[2]) * 2;

	pm->ps->pm_flags |= PMF_TIME_WATERJUMP;
	pm->ps->pm_time = 2000;

	return qtrue;
}

//============================================================================

/*
===================
PM_WaterJumpMove

Flying out of the water
===================
*/
static void PM_WaterJumpMove(void)
{
	// waterjump has no control, but falls

	PM_StepSlideMove(qtrue);

	pm->ps->velocity[2] -= pm->ps->gravity * pml.frametime;
	if (pm->ps->velocity[2] < 0)
	{
		// cancel as soon as we are falling down again
		pm->ps->pm_flags &= ~PMF_ALL_TIMES;
		pm->ps->pm_time = 0;
	}
}

extern float BG_WaterDeathFrame(const playerState_t* ps, const animation_t* anims);

/*
===================
PM_WaterMove

===================
*/
static void PM_WaterMove(void)
{
	vec3_t wishvel = { 0 };
	float wishspeed = 0.0f;
	vec3_t wishdir = { 0 };
	float scale = 0.0f;

	if (PM_CheckWaterJump())
	{
		PM_WaterJumpMove();
		return;
	}
#if 0
	// jump = head for surface
	if (pm->cmd.upmove >= 10) {
		if (pm->ps->velocity[2] > -300) {
			if (pm->watertype == CONTENTS_WATER) {
				pm->ps->velocity[2] = 100;
			}
			else if (pm->watertype == CONTENTS_SLIME) {
				pm->ps->velocity[2] = 80;
			}
			else {
				pm->ps->velocity[2] = 50;
			}
		}
	}
#endif
	PM_Friction();

	// a dead body in water floats up to the surface and drifts about slowly once the death anim is done; it
	// ragdolls there (DH 2026-10-25)
	if (pm->ps->pm_type == PM_DEAD
		&& (pm->ps->legsAnim == BOTH_DEATH19 ? BG_WaterDeathFrame(pm->ps, pm->animations) >= 20.0f : pm->ps->legsTimer <= 0))	// BOTH_DEATH19: from its frame 20
	{
		const float drift = pm->cmd.serverTime * 0.00025f + pm->ps->clientNum * 1.7f;

		wishvel[0] = cosf(drift) * 8.0f;
		wishvel[1] = sinf(drift) * 8.0f;
		wishvel[2] = pm->waterlevel >= 3 ? 60.0f : 8.0f;	// up while under, then bob at the surface
		VectorCopy(wishvel, wishdir);
		wishspeed = VectorNormalize(wishdir);
		PM_Accelerate(wishdir, wishspeed, pm_wateraccelerate);
		PM_SlideMove(qfalse);
		return;
	}

	scale = PM_CmdScale(&pm->cmd);
	//
	// user intentions
	//
	if (!scale)
	{
		wishvel[0] = 0;
		wishvel[1] = 0;
		wishvel[2] = -60; // sink towards bottom
	}
	else
	{
		for (int i = 0; i < 3; i++)
			wishvel[i] = scale * pml.forward[i] * pm->cmd.forwardmove + scale * pml.right[i] * pm->cmd.rightmove;

		wishvel[2] += scale * pm->cmd.upmove;
	}

	VectorCopy(wishvel, wishdir);
	wishspeed = VectorNormalize(wishdir);

	if (pm->watertype & CONTENTS_LADDER) //ladder
	{
		if (wishspeed > pm->ps->speed * pm_ladderScale)
		{
			wishspeed = pm->ps->speed * pm_ladderScale;
		}
		PM_Accelerate(wishdir, wishspeed, pm_Laddeeraccelerate);
	}
	else
	{
		if (pm->ps->gravity < 0)
		{
			//float up
			pm->ps->velocity[2] -= pm->ps->gravity * pml.frametime;
		}

		if (wishspeed > pm->ps->speed * pm_swimScale)
		{
			wishspeed = pm->ps->speed * pm_swimScale;
		}

		PM_Accelerate(wishdir, wishspeed, pm_wateraccelerate);
	}

	// make sure we can go up slopes easily under water
	if (pml.groundPlane && DotProduct(pm->ps->velocity, pml.groundTrace.plane.normal) < 0)
	{
		const float vel = VectorLength(pm->ps->velocity);
		// slide along the ground plane
		PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.plane.normal,
			pm->ps->velocity, OVERCLIP);

		VectorNormalize(pm->ps->velocity);
		VectorScale(pm->ps->velocity, vel, pm->ps->velocity);
	}

	PM_SlideMove(qfalse);

	if (pm->ps->weapon == WP_SABER && !pm->ps->saberHolstered)
	{
		pm->ps->saberHolstered = 2;
#ifdef _GAME
		gentity_t* self = &g_entities[pm->ps->clientNum];
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/saber/saberoff.mp3"));
#endif
	}
	else
	{
		if (PM_IsGunner() == qtrue)
		{
#ifdef _GAME
			gentity_t* self = &g_entities[pm->ps->clientNum];
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/change.wav"));
#endif
		}
	}
}

static void PM_LadderMove(void)
{
	vec3_t wishvel = { 0 };
	float wishspeed = 0.0f;
	vec3_t wishdir = { 0 };
	float scale = 0.0f;

	if (PM_CheckWaterJump())
	{
		PM_WaterJumpMove();
		return;
	}
#if 0
	// jump = head for surface
	if (pm->cmd.upmove >= 10) {
		if (pm->ps->velocity[2] > -300) {
			if (pm->watertype == CONTENTS_WATER) {
				pm->ps->velocity[2] = 100;
			}
			else if (pm->watertype == CONTENTS_SLIME) {
				pm->ps->velocity[2] = 80;
			}
			else {
				pm->ps->velocity[2] = 50;
			}
		}
	}
#endif
	PM_Friction();

	scale = PM_CmdScale(&pm->cmd);
	//
	// user intentions
	//
	if (!scale)
	{
		wishvel[0] = 0;
		wishvel[1] = 0;
		wishvel[2] = -60; // sink towards bottom
	}
	else
	{
		for (int i = 0; i < 3; i++)
			wishvel[i] = scale * pml.forward[i] * pm->cmd.forwardmove + scale * pml.right[i] * pm->cmd.rightmove;

		wishvel[2] += scale * pm->cmd.upmove;
	}

	VectorCopy(wishvel, wishdir);
	wishspeed = VectorNormalize(wishdir);

	if (pm->watertype & CONTENTS_LADDER) //ladder
	{
		if (wishspeed > pm->ps->speed * pm_ladderScale)
		{
			wishspeed = pm->ps->speed * pm_ladderScale;
		}
		PM_Accelerate(wishdir, wishspeed, pm_Laddeeraccelerate);
	}
	else
	{
		if (pm->ps->gravity < 0)
		{
			//float up
			pm->ps->velocity[2] -= pm->ps->gravity * pml.frametime;
		}

		if (wishspeed > pm->ps->speed * pm_swimScale)
		{
			wishspeed = pm->ps->speed * pm_swimScale;
		}

		PM_Accelerate(wishdir, wishspeed, pm_wateraccelerate);
	}

	// make sure we can go up slopes easily under water
	if (pml.groundPlane && DotProduct(pm->ps->velocity, pml.groundTrace.plane.normal) < 0)
	{
		const float vel = VectorLength(pm->ps->velocity);
		// slide along the ground plane
		PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.plane.normal,
			pm->ps->velocity, OVERCLIP);

		VectorNormalize(pm->ps->velocity);
		VectorScale(pm->ps->velocity, vel, pm->ps->velocity);
	}

	PM_SlideMove(qfalse);

	if (pm->ps->weapon == WP_SABER && !pm->ps->saberHolstered)
	{
		pm->ps->saberHolstered = 2;
#ifdef _GAME
		gentity_t* self = &g_entities[pm->ps->clientNum];
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/saber/saberoff.mp3"));
#endif
	}
	else
	{
		if (PM_IsGunner() == qtrue)
		{
#ifdef _GAME
			gentity_t* self = &g_entities[pm->ps->clientNum];
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/change.wav"));
#endif
		}
	}
}

/*
===================
PM_FlyVehicleMove

===================
*/
static void PM_FlyVehicleMove(void)
{
	vec3_t wishvel = { 0 };
	float wishspeed = 0.0f;
	vec3_t wishdir = { 0 };

	// We don't use these here because we pre-calculate the movedir in the vehicle update anyways, and if
	// you leave this, you get strange motion during boarding (the player can move the vehicle).
	//fmove = pm->cmd.forwardmove;
	//smove = pm->cmd.rightmove;

	// normal slowdown
	if (pm->ps->gravity && pm->ps->velocity[2] < 0 && pm->ps->groundEntityNum == ENTITYNUM_NONE)
	{
		//falling
		const float zVel = pm->ps->velocity[2];
		PM_Friction();
		pm->ps->velocity[2] = zVel;
	}
	else
	{
		PM_Friction();
		if (pm->ps->velocity[2] < 0 && pm->ps->groundEntityNum != ENTITYNUM_NONE)
		{
			pm->ps->velocity[2] = 0; // ignore slope movement
		}
	}

	const float scale = PM_CmdScale(&pm->cmd);

	// Get The WishVel And WishSpeed
	//-------------------------------
	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		//NPC
		// If The UCmds Were Set, But Never Converted Into A MoveDir, Then Make The WishDir From UCmds
		//--------------------------------------------------------------------------------------------
		{
			wishspeed = pm->ps->speed;
			VectorScale(pm->ps->moveDir, pm->ps->speed, wishvel);
			VectorCopy(pm->ps->moveDir, wishdir);
		}
	}
	else
	{
		for (int i = 0; i < 3; i++)
		{
			const float smove = 0.0f;
			const float fmove = 0.0f;
			wishvel[i] = pml.forward[i] * fmove + pml.right[i] * smove;
		}
		// when going up or down slopes the wish velocity should Not be zero
		//	wishvel[2] = 0;

		VectorCopy(wishvel, wishdir);
		wishspeed = VectorNormalize(wishdir);
		wishspeed *= scale;
	}

	// Handle negative speed.
	if (wishspeed < 0)
	{
		wishspeed = wishspeed * -1.0f;
		VectorScale(wishvel, -1.0f, wishvel);
		VectorScale(wishdir, -1.0f, wishdir);
	}

	VectorCopy(wishvel, wishdir);
	wishspeed = VectorNormalize(wishdir);

	PM_Accelerate(wishdir, wishspeed, 100);

	PM_StepSlideMove(qtrue);
}

/*
===================
PM_GrappleMove

===================
*/
static void PM_GrappleMove(void)
{
	vec3_t vel = { 0 }, v = { 0 };
	const int anim = BOTH_FORCEINAIR1;

	VectorScale(pml.forward, -16, v);
	VectorAdd(pm->ps->lastHitLoc, v, v);
	VectorSubtract(v, pm->ps->origin, vel);
	const float vlen = VectorLength(vel);
	VectorNormalize(vel);

	if (pm->cmd.buttons & BUTTON_ATTACK || pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		return;
	}

	PM_SetAnim(SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS);

	if (pm->ps->userFloat1 == 0)
	{
		if (vlen <= 100)
		{
			VectorScale(vel, 10 * vlen, vel);
		}
		else
		{
			VectorScale(vel, 800, vel);
		}

		VectorCopy(vel, pm->ps->velocity);
		pml.groundPlane = qfalse;
	}
	else
	{
		if (vlen > pm->ps->userFloat1 && !(PM_InSpecialJump(pm->ps->torsoAnim) || pm->ps->pm_flags &
			PMF_STUCK_TO_WALL))
		{
			VectorSubtract(pm->ps->lastHitLoc, pm->ps->origin, vel);
			VectorNormalize(vel);
			VectorMA(pm->ps->origin, vlen - pm->ps->userFloat1, vel, pm->ps->origin);
			VectorScale(vel, vlen - pm->ps->userFloat1, vel);
			VectorAdd(pm->ps->velocity, vel, pm->ps->velocity);
			pm->ps->velocity[2] = 0;
		}
	}
}

/*
===================
PM_FlyMove

Only with the flight powerup
===================
*/
static void PM_FlyMove(void)
{
	vec3_t wishvel = { 0 };
	vec3_t wishdir = { 0 };

	// normal slowdown
	PM_Friction();

	float scale = PM_CmdScale(&pm->cmd);

	if (pm->ps->pm_type == PM_SPECTATOR && pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		//turbo boost
		scale *= 10;
	}

	//
	// user intentions
	//
	if (!scale)
	{
		wishvel[0] = 0;
		wishvel[1] = 0;
		wishvel[2] = pm->ps->speed * (pm->cmd.upmove / 127.0f);
	}
	else
	{
		for (int i = 0; i < 3; i++)
		{
			wishvel[i] = scale * pml.forward[i] * pm->cmd.forwardmove + scale * pml.right[i] * pm->cmd.rightmove;
		}

		wishvel[2] += scale * pm->cmd.upmove;
	}

	VectorCopy(wishvel, wishdir);
	const float wishspeed = VectorNormalize(wishdir);

	PM_Accelerate(wishdir, wishspeed, pm_flyaccelerate);

	PM_StepSlideMove(qfalse);
}

// human players fly the jetpack SP style; the botclass "hold jump to jet" block in PmoveSingle is only for bots and NPCs
static qboolean PM_HumanJetpackPilot(void)
{
	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		return qfalse;
	}
#ifdef _GAME
	if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT)
	{
		return qfalse;
	}
#endif
	return qtrue;
}

// SP jetpack flight, ported from SP PM_FlyMove's MT_FLYSWIM branch (Boba_FlyStart): zero gravity the whole flight,
// SP's jetpack friction (speed * pm_waterfriction 1.0 * frametime) damps the velocity on every axis, and the thrust
// accelerates at pm_flyaccelerate toward the move keys along the full view (look up + forward climbs); jump/crouch
// climb/descend at the raw upmove speed. Letting go of the keys slows to a hover instead of drifting off.
static void PM_JetpackFlyMove(void)
{
	vec3_t wishvel = { 0 };
	vec3_t wishdir = { 0 };
	float scale = 0.0f;
	const float speed = VectorLength(pm->ps->velocity);

	// SP jetpack friction
	if (speed < 1.0f)
	{
		VectorClear(pm->ps->velocity);
	}
	else
	{
		float newspeed = speed - speed * 1.0f * pml.frametime;
		if (newspeed < 0)
		{
			newspeed = 0;
		}
		VectorScale(pm->ps->velocity, newspeed / speed, pm->ps->velocity);
	}

	// SP PM_CmdScale (counts upmove, unlike MP's)
	{
		int max = abs(pm->cmd.forwardmove);
		if (abs(pm->cmd.rightmove) > max)
		{
			max = abs(pm->cmd.rightmove);
		}
		if (abs(pm->cmd.upmove) > max)
		{
			max = abs(pm->cmd.upmove);
		}
		if (max)
		{
			const float total = sqrt((float)(pm->cmd.forwardmove * pm->cmd.forwardmove
				+ pm->cmd.rightmove * pm->cmd.rightmove + pm->cmd.upmove * pm->cmd.upmove));
			scale = pm->ps->speed * max / (127.0f * total);
		}
	}

	if (!scale)
	{
		VectorClear(wishvel);
	}
	else
	{
		for (int i = 0; i < 3; i++)
		{
			wishvel[i] = scale * pml.forward[i] * pm->cmd.forwardmove + scale * pml.right[i] * pm->cmd.rightmove;
		}
		wishvel[2] += pm->cmd.upmove;
	}

	VectorCopy(wishvel, wishdir);
	const float wishspeed = VectorNormalize(wishdir);

	PM_Accelerate(wishdir, wishspeed, pm_flyaccelerate);

	PM_StepSlideMove(qtrue);
}

/*
===================
PM_AirMove

===================
*/
// Wall-run from the air (Fallen Order style): jumping at a wall at an angle while holding forward starts the wall-run
// on it (the ground start is jump + strafe + forward next to a wall, pm_check_jump). Once per airtime; the wall-to-wall
// chain (PM_WallRunChain) is separate. Same wall rules as the ground start (flat wall, Force Jump 2+, saber flags).
static void PM_CheckAirWallRun(void)
{
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		pm->ps->pm_flags &= ~(PMF_AIR_WALL_RAN | PMF_JUMPING);
		return;
	}

	// Only a jump (even a tap) lifts the player into a wall-run: running round a corner close to a wall, or dropping
	// off a step, leaves the ground for a moment too and must not pull the player onto the wall. The jump's own frame
	// counts (PM_CheckJump has already left the ground when this runs). PMF_JUMPING is the "jumped in this airtime"
	// flag here (set by the jumps, never read anywhere else in MP; cleared on the ground above). Predicted with pm_flags.
	if (pm->cmd.upmove > 0)
	{
		pm->ps->pm_flags |= PMF_JUMPING;
	}

	if (!(pm->ps->pm_flags & PMF_JUMPING)
		|| pm->ps->pm_flags & (PMF_AIR_WALL_RAN | PMF_STUCK_TO_WALL | PMF_RESPAWNED)
		|| pm->cmd.forwardmove <= 0
		|| pm->ps->fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_2
		|| pm->ps->pm_type != PM_NORMAL
		|| pm->waterlevel > 1
		|| pm->ps->m_iVehicleNum
		|| pm->ps->velocity[2] < -AIR_WALL_RUN_MAX_FALL // falling fast: too late to catch the wall
		|| (PM_InSpecialJump(pm->ps->legsAnim) // wall-runs, flips, the long leap...
			&& !(pm->ps->pm_flags & PMF_AIR_DASHED && pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START)) // but the jump dash pose can catch a wall
		|| PM_InKnockDown(pm->ps)
		|| PM_InRoll(pm->ps)
		|| PM_InLedgeMove(pm->ps->legsAnim)
		|| BG_HasYsalamiri(pm->gametype, pm->ps)
		|| !BG_CanUseFPNow(pm->gametype, pm->ps, pm->cmd.serverTime, FP_LEVITATION)
		|| !PM_WallRunSprintOk())
	{
		return;
	}

	{
		const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
		const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);
		if (saber1 && saber1->saberFlags & SFL_NO_WALL_RUNS || saber2 && saber2->saberFlags & SFL_NO_WALL_RUNS)
		{
			return;
		}
	}

	vec3_t hvel = { 0 };
	VectorSet(hvel, pm->ps->velocity[0], pm->ps->velocity[1], 0.0f);
	const float hspeed = VectorNormalize(hvel);
	if (hspeed < AIR_WALL_RUN_MIN_SPEED)
	{
		return;
	}

	// Coming out of an air dash (dash pose): easier limits, since the dash meets the wall fast and at a sharper angle.
	// Every other case keeps the normal limits.
	const qboolean from_air_dash = pm->ps->pm_flags & PMF_AIR_DASHED && pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START ? qtrue : qfalse;
	const float wall_reach = from_air_dash ? 40.0f : AIR_WALL_RUN_REACH; // side reach (normal 28)
	const float max_face_into = from_air_dash ? 0.9f : 0.75f; // facing into the wall: ~65 deg (normal ~49)
	const float max_move_into = from_air_dash ? 0.9f : 0.8f; // moving into the wall: ~65 deg (normal ~53)

	vec3_t fwd = { 0 }, right = { 0 }, fwdAngles = { 0 }, traceTo = { 0 }, mins = { 0 }, maxs = { 0 };
	trace_t trace = { 0 };
	VectorSet(fwdAngles, 0.0f, pm->ps->viewangles[YAW], 0.0f);
	AngleVectors(fwdAngles, fwd, right, NULL);
	VectorSet(mins, pm->mins[0], pm->mins[1], 0.0f);
	VectorSet(maxs, pm->maxs[0], pm->maxs[1], 24.0f);

	for (int side = 0; side < 2; side++)
	{
		const float sign = side == 0 ? 1.0f : -1.0f; // right, then left
		VectorMA(pm->ps->origin, sign * wall_reach, right, traceTo);
		pm->trace(&trace, pm->ps->origin, mins, maxs, traceTo, pm->ps->clientNum, MASK_PLAYERSOLID);

		if (trace.startsolid || trace.allsolid || trace.fraction >= 1.0f || trace.entityNum < MAX_CLIENTS)
		{
			continue;
		}
		if (trace.plane.normal[2] < 0.0f || trace.plane.normal[2] > 0.4f)
		{// wall-runs only on (near) vertical walls, as the ground start
			continue;
		}
		if (DotProduct(trace.plane.normal, right) * sign > -0.7f)
		{// not a wall on that side
			continue;
		}
		if (fabs(DotProduct(fwd, trace.plane.normal)) > max_face_into || fabs(DotProduct(hvel, trace.plane.normal)) > max_move_into)
		{// heading straight into it: that's not running along it
			continue;
		}

		// along the wall at least as fast as now, and a lift like the ground start
		vec3_t along = { 0 };
		VectorMA(pm->ps->velocity, -DotProduct(pm->ps->velocity, trace.plane.normal), trace.plane.normal, along);
		along[2] = 0.0f;
		if (VectorNormalize(along) > 0.0f)
		{
			pm->ps->velocity[0] = along[0] * hspeed;
			pm->ps->velocity[1] = along[1] * hspeed;
		}
		if (pm->ps->velocity[2] < forceJumpStrength[FORCE_LEVEL_2] / 2.0f)
		{
			pm->ps->velocity[2] = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
		}
		pm->ps->fd.forcePowersActive |= 1 << FP_LEVITATION;

		PM_SetAnim(pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, side == 0 ? BOTH_WALL_RUN_RIGHT : BOTH_WALL_RUN_LEFT,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		PM_SetForceJumpZStart(pm->ps->origin[2]); //so we don't take damage if we land at same height
		pm->ps->pm_flags |= PMF_JUMP_HELD | PMF_AIR_WALL_RAN;
		pm->ps->fd.forceJumpSound = 1;
		return;
	}
}

// Air dash chain (dash / jump / dash): a jump in the dash pose flips (BOTH_FLIP_F, the force jump's forward flip) and allows one more dash, still
// limited by Dash_Count (2, then the 2.5 s cooldown): with no dash left the flip just ends in a fall or landing. Once per
// jump (PMF_DASH_FLIPPED, cleared on landing). A dash that ends more than AIR_DASH_HIGH above the floor drops into
// BOTH_FORCEINAIR1 (normal landing); lower, the pose is held into BOTH_FORCEJUMPDASH_LAND and its slide. (as SP)
#define AIR_DASH_HIGH	96.0f

static qboolean PM_AirDashTooHigh(void)
{
	trace_t tr = { 0 };
	vec3_t end = { 0 };
	VectorCopy(pm->ps->origin, end);
	end[2] -= AIR_DASH_HIGH;
	pm->trace(&tr, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum, MASK_PLAYERSOLID);
	return tr.fraction >= 1.0f && !tr.startsolid && !tr.allsolid ? qtrue : qfalse;
}

// Air dash (Jedi Survivor style): the dash button in the air dashes in the move direction (forward if none), once until
// landing; the flying pose is the long leap start anim (attack with the saber: its leap attack). Rules: the double jump's (Force Jump 3, jump more than half
// done (rising or falling) - so jump, double jump, air dash chain) and the floor dash's count and timer. Holds the height
// while it lasts (AIR_DASH_TIME), then falls in the pose; the landing slides like the long leap (PM_CrashLand).
static void PM_CheckAirDash(void)
{
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		pm->ps->pm_flags &= ~PMF_AIR_DASHED;
		return;
	}

	if (pm->ps->pm_flags & PMF_AIR_DASHED)
	{
		if (pm->cmd.serverTime - pm->ps->dashlaststartTime < AIR_DASH_TIME
			&& (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK))
		{// dashing: keep the speed and the height (only in the dash poses: a wall-run caught out of the dash takes over)
			vec3_t dir = { 0 };
			VectorSet(dir, pm->ps->velocity[0], pm->ps->velocity[1], 0.0f);
			if (VectorNormalize(dir) > 1.0f)
			{
				pm->ps->velocity[0] = dir[0] * AIR_DASH_SPEED;
				pm->ps->velocity[1] = dir[1] * AIR_DASH_SPEED;
			}
			if (pm->ps->velocity[2] < 0.0f)
			{
				pm->ps->velocity[2] = 0.0f;
			}
			if (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START
				&& pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START
				&& pm->cmd.buttons & BUTTON_ATTACK
				&& pm->ps->weapon == WP_SABER)
			{// attack during the dash: its own attack (LS_JUMPDASH_ATTACK, BOTH_FORCEJUMPDASH_ATTACK)
				if (pm->ps->saberHolstered == 2)
				{
					pm->ps->saberHolstered = 0;
					PM_AddEvent(EV_SABER_UNHOLSTER);
				}
				PM_SetSaberMove(LS_JUMPDASH_ATTACK);
			}
		}
		if (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START
			&& pm->cmd.serverTime - pm->ps->dashlaststartTime >= AIR_DASH_TIME
			&& PM_AirDashTooHigh())
		{// the boost is over and the floor is far below: fall in BOTH_FORCEINAIR1 (normal landing, not the dash slide)
			PM_SetAnim(pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START ? SETANIM_BOTH : SETANIM_LEGS, BOTH_FORCEINAIR1,
				SETANIM_FLAG_OVERRIDE);
		}
		else if (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START)
		{// the pose is held until the landing, which goes into BOTH_FORCEJUMPDASH_LAND and its slide (as the long leap)
			if (pm->ps->legsTimer < 100)
			{
				pm->ps->legsTimer = 100;
			}
			if (pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START && pm->ps->torsoTimer < 100)
			{
				pm->ps->torsoTimer = 100;
			}
		}
		return;
	}

	if (pm->ps->Dash_Count >= 2 && pm->cmd.serverTime - pm->ps->dashlaststartTime >= 2500)
	{// the floor dash cooldown is over (g_active.c resets it too, on releasing the dash button)
		pm->ps->Dash_Count = 0;
	}

	if (!(pm->cmd.buttons & BUTTON_DASH)
		|| pm->ps->pm_flags & (PMF_DASH_HELD | PMF_RESPAWNED | PMF_STUCK_TO_WALL) // one press = one dash
		// not out of the force long leap: it plays out as OpenJK SP (start / attack / landing slide)
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK2
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND2
		// Force Jump 3; any time in the air (rising or falling)
		|| pm->ps->fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3
		// and the floor dash's count and timer (g_active.c): two dashes, then the 2.5 s cooldown
		|| pm->ps->Dash_Count >= 2
		|| pm->cmd.serverTime - pm->ps->dashlaststartTime < 100
		|| pm->ps->pm_type != PM_NORMAL
		|| pm->waterlevel > 1
		|| pm->ps->m_iVehicleNum
		|| pm->ps->forceHandExtend == HANDEXTEND_KNOCKDOWN
		|| PM_InKnockDown(pm->ps)
		|| PM_InRoll(pm->ps)
		|| PM_InLedgeMove(pm->ps->legsAnim)
		|| PM_InWallRunAnim(pm->ps->legsAnim)
		|| PM_SaberInAttack(pm->ps->saberMove)
		|| PM_KickMove(pm->ps->saberMove)
		|| (pm->cmd.forwardmove < 0
			|| pm->cmd.rightmove > 0
			|| pm->cmd.rightmove < 0))
	{
		return;
	}

	{// only AIR_DASH_MIN_HEIGHT above the ground: going down steps or off a ledge is a floor dash, not an air dash
		trace_t tr = { 0 };
		vec3_t down = { 0 };

		VectorCopy(pm->ps->origin, down);
		down[2] -= AIR_DASH_MIN_HEIGHT;
		pm->trace(&tr, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, MASK_PLAYERSOLID);
		if (tr.fraction < 1.0f || tr.startsolid || tr.allsolid)
		{
			return;
		}
	}

	vec3_t fwdAngles = { 0 }, fwd = { 0 }, right = { 0 }, dir = { 0 };
	VectorSet(fwdAngles, 0.0f, pm->ps->viewangles[YAW], 0.0f);
	AngleVectors(fwdAngles, fwd, right, NULL);
	VectorScale(fwd, pm->cmd.forwardmove, dir);
	VectorMA(dir, pm->cmd.rightmove, right, dir);
	dir[2] = 0.0f;
	if (VectorNormalize(dir) < 1.0f)
	{
		VectorCopy(fwd, dir);
	}

	pm->ps->velocity[0] = dir[0] * AIR_DASH_SPEED;
	pm->ps->velocity[1] = dir[1] * AIR_DASH_SPEED;
	if (pm->ps->velocity[2] < 0.0f)
	{
		pm->ps->velocity[2] = 0.0f;
	}
	pm->ps->pm_flags |= PMF_AIR_DASHED;
	pm->ps->Dash_Count++;
	pm->ps->dashlaststartTime = pm->cmd.serverTime;
#ifdef _GAME
	if (pm->ps->Dash_Count == 2)
	{// the dash timer on the HUD, as the floor dash (g_active.c)
		gentity_t* te = G_TempEntity(pm->ps->origin, EV_DASHTIMER);
		te->s.time = pm->cmd.serverTime;
		te->s.time2 = 2500;
		te->owner = &g_entities[pm->ps->clientNum];
		te->s.otherEntityNum = pm->ps->clientNum;
		trap->LinkEntity((sharedEntity_t*)te);
	}
#endif

	PM_SetAnim(pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, BOTH_FORCEJUMPDASH_START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	pm->ps->legsTimer = AIR_DASH_TIME;
	if (pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START)
	{
		pm->ps->torsoTimer = AIR_DASH_TIME;
	}
#ifdef _GAME
	G_Sound(&g_entities[pm->ps->clientNum], CHAN_BODY, G_SoundIndex("sound/weapons/force/air_dash.mp3")); // own air dash sound (DH 2026-11-01; the floor dash keeps dash.mp3)
#endif
}

// Double jump (Fallen Order style): a second jump press in the air jumps again, once until landing (Force Jump 3).
// Runs after the normal in-air jump checks; anything they started (wall flips, wall-run jump-off...) comes first.
static void PM_CheckDoubleJump(const int legsAnimBefore)
{
	if (pm->ps->legsAnim != BOTH_FLIP_F || pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{// the double jump's flip is over
		pm->ps->userInt3 &= ~(1 << FLAG_DOUBLEJUMPFLIP);
	}

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		pm->ps->pm_flags &= ~PMF_DOUBLE_JUMPED;
		return;
	}

	if (pm->ps->pm_flags & (PMF_DOUBLE_JUMPED | PMF_JUMP_HELD | PMF_RESPAWNED)
		|| pm->cmd.upmove <= 0
		|| pm->ps->velocity[2] <= 0.0f // not while falling: then the jump button is force fall
		|| pm->ps->velocity[2] > DOUBLE_JUMP_MAX_RISE // the first jump must be more than half done (rising slower than half a jump)
		|| pm->ps->legsAnim != legsAnimBefore // an in-air jump move was just started
		|| pm->ps->pm_type != PM_NORMAL
		|| pm->ps->fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3
		|| pm->waterlevel > 1
		|| pm->ps->m_iVehicleNum
		|| pm->ps->forceHandExtend == HANDEXTEND_KNOCKDOWN
		|| PM_InKnockDown(pm->ps)
		|| PM_InRoll(pm->ps)
		|| PM_InLedgeMove(pm->ps->legsAnim)
		|| PM_InSpecialJump(pm->ps->legsAnim)) // flips, wall-runs, wall-flips...
	{
		return;
	}

	// the forward flip (BOTH_FLIP_F, as the jump dash's flip); the air dash can still follow it
	const int anim = BOTH_FLIP_F;

	if (pm->ps->velocity[2] < DOUBLE_JUMP_VELOCITY)
	{
		pm->ps->velocity[2] = DOUBLE_JUMP_VELOCITY;
	}
	pm->ps->fd.forceJumpZStart = pm->ps->origin[2]; // a force jump height limit counts from here
	pm->ps->pm_flags |= PMF_DOUBLE_JUMPED | PMF_JUMP_HELD | PMF_JUMPING;

	pm->ps->userInt3 |= 1 << FLAG_DOUBLEJUMPFLIP; // the flip plays twice as fast (PM_SaberStartTransAnim, every client)
	PM_SetAnim(pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	PM_AddEvent(EV_JUMP);
}

// Cancel the force jump dash (NOT the force long leap - OpenJK SP has no cancel for it) with +back while still in
// the air (the dash pose BOTH_FORCEJUMPDASH_START or _ATTACK, PMF_AIR_DASHED):
// the forward movement stops, the pose goes to BOTH_FORCEINAIR1 and the body only falls straight down until it lands:
// no forward, back or side movement (no air control, no air dash, no double jump), normal gravity, the leap attack
// ended, so force fall can be used while falling. Once the floor is touched (BOTH_FORCEJUMPDASH_LAND and its slide)
// it can't be cancelled: the slide plays out. The dash only goes forward (dash + forward, PM_CheckAirDash), so +back
// cancels it at any time in the air. PMF_LEAP_CANCELLED is cleared on landing. (as SP PM_CheckLeapCancel)
static void PM_CheckLeapCancel(void)
{
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE || pm->waterlevel > 1 || pm->ps->pm_type != PM_NORMAL)
	{
		pm->ps->pm_flags &= ~PMF_LEAP_CANCELLED;
		return;
	}

	if (!(pm->ps->pm_flags & PMF_LEAP_CANCELLED))
	{
		if (pm->cmd.forwardmove >= 0
			|| !(pm->ps->pm_flags & PMF_AIR_DASHED) // only the jump dash: the force long leap can't be cancelled (OpenJK SP)
			|| pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START
			&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_ATTACK)
		{
			return;
		}

		// cancel: stop all forward movement and drop
		pm->ps->pm_flags |= PMF_LEAP_CANCELLED | PMF_DOUBLE_JUMPED; // no double jump until landing
		pm->ps->velocity[0] = 0.0f;
		pm->ps->velocity[1] = 0.0f;
		pm->ps->pm_flags &= ~PMF_SLOW_MO_FALL; // normal gravity
		if (pm->ps->saberMove == LS_JUMPDASH_ATTACK || PM_SaberInAttack(pm->ps->saberMove))
		{// end the dash attack (force fall isn't allowed during a saber attack)
			pm->ps->saberMove = LS_READY;
			pm->ps->weaponTime = 0;
		}
		PM_SetAnim(SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE);
	}

	// cancelled: only fall, no forward / back / side movement until landing (the jump button stays for force fall)
	pm->cmd.forwardmove = 0;
	pm->cmd.rightmove = 0;
	pm->cmd.buttons &= ~BUTTON_DASH;
	if ((pm->ps->legsAnim == BOTH_INAIR1 || pm->ps->legsAnim == BOTH_INAIR1_ANI) || (pm->ps->legsAnim == BOTH_JUMP1 || pm->ps->legsAnim == BOTH_JUMP1_MAUL || pm->ps->legsAnim == BOTH_JUMP1_VADER || pm->ps->legsAnim == BOTH_JUMP1_YODA) || (pm->ps->legsAnim == BOTH_FORCEJUMP1 || pm->ps->legsAnim == BOTH_FORCEJUMP1_VADER))
	{// keep the falling pose
		PM_SetAnim(SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE);
	}
}

// The dash chain's flip (see PMF_DASH_FLIPPED): jump in the dash pose (or falling out of it, BOTH_FORCEINAIR1) before
// landing. (as SP PM_CheckAirDashFlip)
static void PM_CheckAirDashFlip(void)
{
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		pm->ps->pm_flags &= ~PMF_DASH_FLIPPED;
		return;
	}
	if (pm->ps->pm_flags & PMF_DASH_FLIPPED)
	{
		if (pm->ps->legsAnim == BOTH_FLIP_F && pm->ps->legsTimer <= 50)
		{// the flip is over and no second dash: fall
			PM_SetAnim(pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE);
		}
		return;
	}
	if (!(pm->ps->pm_flags & PMF_AIR_DASHED)
		|| pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START && pm->ps->legsAnim != BOTH_FORCEINAIR1
		|| pm->cmd.upmove <= 0
		|| pm->ps->pm_flags & (PMF_JUMP_HELD | PMF_LEAP_CANCELLED) // cancelled with +back: only falls
		|| pm->ps->pm_type != PM_NORMAL
		|| pm->waterlevel > 1
		|| PM_SaberInAttack(pm->ps->saberMove))
	{
		return;
	}

	pm->ps->pm_flags &= ~PMF_AIR_DASHED; // one more dash, if Dash_Count allows it
	pm->ps->pm_flags |= PMF_DASH_FLIPPED | PMF_DOUBLE_JUMPED | PMF_JUMP_HELD | PMF_JUMPING;
	if (pm->ps->velocity[2] < DOUBLE_JUMP_VELOCITY * 0.5f)
	{// a small hop
		pm->ps->velocity[2] = DOUBLE_JUMP_VELOCITY * 0.5f;
	}
	pm->ps->fd.forceJumpZStart = pm->ps->origin[2]; // fall damage counts from here
	PM_SetAnim(pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, BOTH_FLIP_F, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	PM_AddEvent(EV_JUMP);
}

static void PM_AirMove(void)
{
	int i = 0;
	vec3_t wishvel = { 0 };
	vec3_t wishdir = { 0 };
	float wishspeed = 0.0f;
	usercmd_t cmd = { 0 };
	Vehicle_t* p_veh = NULL;

	PM_CheckLeapCancel(); // +back cancels the long leap / air dash

	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		const bgEntity_t* pEnt = pm_entSelf;

		if (pEnt && pEnt->s.NPC_class == CLASS_VEHICLE)
		{
			p_veh = pEnt->m_pVehicle;
		}
	}

	float jumpMultiplier = 0.0f;
	if (pm->ps->weapon == WP_MELEE)
	{
		jumpMultiplier = 5.0;
	}
	else
	{
		jumpMultiplier = 1.0;
	}

	if (pm->ps->pm_type != PM_SPECTATOR)
	{
#if METROID_JUMP
		{
			PM_CheckAirDashFlip(); // dash / jump (flip) / dash
			const int legsAnimBefore = pm->ps->legsAnim;
			PM_CheckJump();
			PM_CheckDoubleJump(legsAnimBefore);
			PM_CheckAirDash();
			PM_CheckAirWallRun();
		}
#else
		if (pm->ps->fd.forceJumpZStart &&
			pm->ps->forceJumpFlip)
		{
			PM_CheckJump();
		}
#endif
		PM_CheckGrab();
	}
	if (pm->ps->gravity <= 0)
	{
		PM_SPJumpZStart(pm->ps->origin[2]); // (SP PM_AirMove: so he does not take a lot of damage when the gravity comes back on)
	}
	PM_Friction();

	float fmove = pm->cmd.forwardmove;
	float smove = pm->cmd.rightmove;

	cmd = pm->cmd;
	float scale = PM_CmdScale(&cmd);

	// set the movementDir so clients can rotate the legs for strafing
	PM_SetMovementDir();

	// project moves down to flat plane
	pml.forward[2] = 0;
	pml.right[2] = 0;
	VectorNormalize(pml.forward);
	VectorNormalize(pml.right);

	if (p_veh && p_veh->m_pVehicleInfo->hoverHeight > 0)
	{
		//in a hovering vehicle, have air control
		if (1)
		{
			wishspeed = pm->ps->speed;
			VectorScale(pm->ps->moveDir, pm->ps->speed, wishvel);
			VectorCopy(pm->ps->moveDir, wishdir);
			scale = 1.0f;
			if (BG_SpeederModern(p_veh) && p_veh->m_ucmd.rightmove)
			{
				//(2026-12-12) g_vehicleModernControls: A/D strafe (the pilot's command: the game clears the
				//vehicle's own rightmove)
				vec3_t strafeDir = { 0 };
				const vec3_t yawOnly = { 0.0f, p_veh->m_vOrientation[YAW], 0.0f };

				AngleVectors(yawOnly, NULL, strafeDir, NULL);
				VectorMA(wishvel, BG_SpeederModernStrafeSpeed(p_veh) * p_veh->m_ucmd.rightmove / 127.0f, strafeDir,
					wishvel);
			}
		}
#if 0
		else
		{
			float controlMod = 1.0f;
			if (pml.groundPlane)
			{//on a slope of some kind, shouldn't have much control and should slide a lot
				controlMod = pml.groundTrace.plane.normal[2];
			}

			vec3_t	vfwd, vrt;
			vec3_t	vAngles;

			VectorCopy(p_veh->m_vOrientation, vAngles);
			vAngles[ROLL] = 0;//since we're a hovercraft, we really don't want to stafe up into the air if we're banking
			AngleVectors(vAngles, vfwd, vrt, NULL);

			float speed = pm->ps->speed;
			float strafeSpeed = 0;

			if (fmove < 0)
			{//going backwards
				if (speed < 0)
				{//speed is negative, but since our command is reverse, make speed positive
					speed = fabs(speed);
				}
				else if (speed > 0)
				{//trying to move back but speed is still positive, so keep moving forward (we'll slow down eventually)
					speed = 0;
				}
			}

			if (pm->ps->clientNum < MAX_CLIENTS)
			{//do normal adding to wishvel
				VectorScale(vfwd, speed * controlMod * (fmove / 127.0f), wishvel);
				//just add strafing
				if (p_veh->m_pVehicleInfo->strafePerc)
				{//we can strafe
					if (smove)
					{//trying to strafe
						float minSpeed = p_veh->m_pVehicleInfo->speedMax * 0.5f * p_veh->m_pVehicleInfo->strafePerc;
						strafeSpeed = fabs(DotProduct(pm->ps->velocity, vfwd)) * p_veh->m_pVehicleInfo->strafePerc;
						if (strafeSpeed < minSpeed)
						{
							strafeSpeed = minSpeed;
						}
						strafeSpeed *= controlMod * ((float)(smove)) / 127.0f;
						if (strafeSpeed < 0)
						{//pm_accelerate does not understand negative numbers
							strafeSpeed *= -1;
							VectorScale(vrt, -1, vrt);
						}
						//now just add it to actual velocity
						PM_Accelerate(vrt, strafeSpeed, p_veh->m_pVehicleInfo->traction);
					}
				}
			}
			else
			{
				if (p_veh->m_pVehicleInfo->strafePerc)
				{//we can strafe
					if (pm->ps->clientNum)
					{//alternate control scheme: can strafe
						if (smove)
						{
							strafeSpeed = ((float)(smove)) / 127.0f;
						}
					}
				}
				//strafing takes away from forward speed
				VectorScale(vfwd, (fmove / 127.0f) * (1.0f - p_veh->m_pVehicleInfo->strafePerc), wishvel);
				if (strafeSpeed)
				{
					VectorMA(wishvel, strafeSpeed * p_veh->m_pVehicleInfo->strafePerc, vrt, wishvel);
				}
				VectorNormalize(wishvel);
				VectorScale(wishvel, speed * controlMod, wishvel);
			}
		}
#endif
	}
	else if (gPMDoSlowFall || pm->ps->pm_flags & PMF_SLOW_MO_FALL // as SP: no air control in the force long leap
		|| pm->ps->pm_flags & PMF_AIR_DASHED
		&& (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK))
	{
		//no air-control (the jump dash too: the movement keys don't steer it, +back only stops it - PM_CheckLeapCancel)
		VectorClear(wishvel);
	}
	else if (pm->ps->pm_type == PM_JETPACK)
	{
		//reduced air control while not jetting
		if (!scale)
		{
			//just up/down movement
			wishvel[0] = 0;
			wishvel[1] = 0;
			wishvel[2] = pm->ps->speed * (pm->cmd.upmove / 127.0f) * 1.5;
		}
		else
		{
			//some x/y movement
			for (i = 0; i < 3; i++)
			{
				if (i == 2)
				{
					wishvel[i] = scale * pml.forward[i] * pm->cmd.forwardmove + scale * pml.right[i] * pm->cmd.rightmove
						* 1.6;
				}
				else
				{
					wishvel[i] = scale * pml.forward[i] * pm->cmd.forwardmove + scale * pml.right[i] * pm->cmd.rightmove
						* 1.2;
				}
			}

			wishvel[2] += scale * pm->cmd.upmove;
		}

		VectorScale(wishvel, 1.5f, wishvel);
	}
	else
	{
		for (i = 0; i < 2; i++)
		{
			wishvel[i] = pml.forward[i] * fmove + pml.right[i] * smove;
		}
		wishvel[2] = 0;
	}

	VectorCopy(wishvel, wishdir);
	wishspeed = VectorNormalize(wishdir);

	if (pm->ps->pm_type != PM_JETPACK || scale)
	{
		wishspeed *= scale;
	}

	float accelerate = pm_airaccelerate;
	if (p_veh && p_veh->m_pVehicleInfo->type == VH_SPEEDER)
	{
		//speeders have more control in air
		//in mid-air
		accelerate = p_veh->m_pVehicleInfo->traction;
		if (pml.groundPlane)
		{
			//on a slope of some kind, shouldn't have much control and should slide a lot
			accelerate *= 0.5f;
		}
	}
	// not on ground, so little effect on velocity
	PM_Accelerate(wishdir, wishspeed, accelerate);

	if (p_veh && p_veh->m_pVehicleInfo->hoverHeight > 0 && BG_SpeederModern(p_veh) && wishspeed > 0.0f)
	{
		//(2026-12-12) g_vehicleModernControls: grip - the sideways slide of the old (the velocity kept its
		//direction through a turn and only the push along the heading changed) dies out quickly over the ground
		PM_VehicleModernGrip(wishdir, SPEEDER_MODERN_GRIP);
	}

	// we may have a ground plane that is very steep, even
	// though we don't have a groundentity
	// slide along the steep plane
	if (pml.groundPlane)
	{
		if (!(pm->ps->pm_flags & PMF_STUCK_TO_WALL))
		{
			//don't slide when stuck to a wall
			if (PM_GroundSlideOkay(pml.groundTrace.plane.normal[2]))
			{
				PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.plane.normal, pm->ps->velocity, OVERCLIP);
			}
		}
	}

	if (pm->ps->clientNum < MAX_CLIENTS
		&& pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0
		&& pm->ps->fd.forceJumpZStart
		&& pm->ps->velocity[2] > 0
		// (not thrown by a push trigger: SP's trigger sets forceJumpZStart 0. After a jump into bespin_undercity's updraft
		// the throw ended at the jump's own height limit over where he had jumped off, 2026-12-13)
		&& !(pm->ps->userInt1 & USERINT1_TRIGGERPUSHED))
	{
		//I am force jumping and I'm not holding the button anymore
		const float curHeight = pm->ps->origin[2] - pm->ps->fd.forceJumpZStart + pm->ps->velocity[2] * pml.frametime;
		float maxJumpHeight = forceJumpHeight[pm->ps->fd.forcePowerLevel[FP_LEVITATION]] * jumpMultiplier;

		if (pm->ps->weapon == WP_MELEE)
		{
			maxJumpHeight *= 30;
		}
		if (curHeight >= maxJumpHeight)
		{
			//reached top, cut velocity
			pm->ps->velocity[2] = 0;
		}
	}

	// SJE: charging Force Repulse floats in place (PM_RepulseHover): the air dash / jump / wall-run checks above put
	// the run speed back on along the old moving direction, and he slid across the map while charging
	if (pm->ps->fd.forcePowersActive & 1 << FP_REPULSE && pm->ps->stats[STAT_HEALTH] > 0 && !pm->ps->m_iVehicleNum)
	{
		pm->ps->velocity[0] = pm->ps->velocity[1] = 0.0f;
	}
	if (pm->ps->pm_flags & PMF_STUCK_TO_WALL)
	{
		//no grav when stuck to wall
		PM_StepSlideMove(qfalse);
	}
	else
	{
		PM_StepSlideMove(qtrue);
	}
}

extern qboolean PM_Bobaspecialanim(int anim);

// Two-handed guns keep their aim pose while jetpacking (as MD and SP): only the legs play the jetpack anims,
// the side and back anims swung the arms around with the gun.
static qboolean PM_JetpackGunPose(void)
{
	if (pm->ps->weapon <= WP_NONE || pm->ps->weapon >= WP_NUM_WEAPONS)
	{
		return qfalse;
	}
	return (WeaponReadyAnim[pm->ps->weapon] == TORSO_WEAPONREADY3 || WeaponReadyAnim[pm->ps->weapon] == TORSO_WEAPONREADY3_BDROID) ? qtrue : qfalse;
}

static void PM_JetPackAnim(void)
{
	int anim = BOTH_FORCEJUMP1;

	// a finished special anim (shots are in the list) no longer blocks the flight anims (as SP: one-frame flash after shots)
	if (!PM_Bobaspecialanim(pm->ps->torsoAnim) || pm->ps->torsoTimer <= 0)
	{
		if (pm->cmd.rightmove > 0)
		{
			if (pm->ps->fd.forcePowersActive & 1 << FP_LIGHTNING
				|| pm->ps->fd.forcePowersActive & 1 << FP_GRIP
				|| (pm->cmd.buttons & BUTTON_FORCEPOWER
					|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
					|| pm->cmd.buttons & BUTTON_FORCEGRIP))
			{
				PM_SetAnim(SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				anim = BOTH_FORCEJUMPRIGHT1;
			}
		}
		else if (pm->cmd.rightmove < 0)
		{
			if (pm->ps->fd.forcePowersActive & 1 << FP_LIGHTNING
				|| pm->ps->fd.forcePowersActive & 1 << FP_GRIP
				|| (pm->cmd.buttons & BUTTON_FORCEPOWER
					|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
					|| pm->cmd.buttons & BUTTON_FORCEGRIP))
			{
				PM_SetAnim(SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				anim = BOTH_FORCEJUMPLEFT1;
			}
		}
		else if (pm->cmd.forwardmove > 0)
		{
			if (pm->ps->weapon == WP_SABER) //saber out
			{
				if (pm->ps->fd.forcePowersActive & 1 << FP_LIGHTNING
					|| pm->ps->fd.forcePowersActive & 1 << FP_GRIP
					|| (pm->cmd.buttons & BUTTON_FORCEPOWER
						|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
						|| pm->cmd.buttons & BUTTON_FORCEGRIP))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					anim = BOTH_FORCEJUMP1;
				}
			}
			else
			{
				if (pm->ps->fd.forcePowersActive & 1 << FP_LIGHTNING
					|| pm->ps->fd.forcePowersActive & 1 << FP_GRIP
					|| (pm->cmd.buttons & BUTTON_FORCEPOWER
						|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
						|| pm->cmd.buttons & BUTTON_FORCEGRIP))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					anim = BOTH_FORCEJUMP1;
				}
			}
		}
		else if (pm->cmd.forwardmove < 0)
		{
			if (pm->ps->fd.forcePowersActive & 1 << FP_LIGHTNING
				|| pm->ps->fd.forcePowersActive & 1 << FP_GRIP
				|| (pm->cmd.buttons & BUTTON_FORCEPOWER
					|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
					|| pm->cmd.buttons & BUTTON_FORCEGRIP))
			{
				PM_SetAnim(SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				anim = BOTH_FORCEJUMP1; // was BOTH_INAIRBACK1: that crouched jump-back pose looked bad flying backwards (as MD)
			}
		}
		else
		{
			if (pm->ps->fd.forcePowersActive & 1 << FP_LIGHTNING
				|| pm->ps->fd.forcePowersActive & 1 << FP_GRIP
				|| (pm->cmd.buttons & BUTTON_FORCEPOWER
					|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
					|| pm->cmd.buttons & BUTTON_FORCEGRIP))
			{
				PM_SetAnim(SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				anim = BOTH_FORCEJUMP1;
			}
		}
		int parts = SETANIM_BOTH;

		if (pm->ps->weaponTime)
		{
			parts = SETANIM_LEGS;
		}

		// aiming while jetpacking (walk + block with a gun, as on the ground): the gunner aim (aim anim, and the aim
		// flag zooms the camera in)
		const qboolean jet_aiming = pm->cmd.buttons & BUTTON_WALKING && pm->cmd.buttons & BUTTON_BLOCK
			&& PM_CanAimGun() ? qtrue : qfalse;

		if (jet_aiming)
		{
			PM_HandleGunnerAim(qtrue);
			parts = SETANIM_LEGS; // the torso holds the aim
		}
		else if (pm->ps->communicatingflags & 1u << CF_AIMINGGUN)
		{
			PM_RemoveGunnerAimFlag(qtrue);
		}

		// SJE: the rockettrooper skeleton has its own whole-body flight anims (its cfg: BOTH_FORCEJUMP1 = fly forward,
		// BOTH_FORCEJUMPBACK1 = fly back, BOTH_INAIR1 / BOTH_FORCEJUMPLEFT1/RIGHT1 = hover, all with the gun held),
		// and its TORSO_WEAPONREADY3 is the standing idle: so no humanoid gun pose on the torso, the flight anim
		// plays on the whole body (legs only while a shot plays BOTH_ATTACK2), as SP's flying rockettrooper
		if (pm_entSelf && BG_AnimSetIsRocketTrooper(pm_entSelf->localAnimIndex) && !jet_aiming)
		{
			if ((anim == BOTH_FORCEJUMP1 || anim == BOTH_FORCEJUMP1_VADER) && pm->cmd.forwardmove <= 0)
			{
				anim = pm->cmd.forwardmove < 0 ? BOTH_FORCEJUMPBACK1 : BOTH_INAIR1;
			}
			parts = pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH;
		}
		else if (PM_JetpackGunPose())
		{
			// two-handed gun: legs only, the torso holds the gun's ready pose (shots and aiming play their own anim)
			parts = SETANIM_LEGS;

			// also once the shot's torso anim has run out while weaponTime still counts down (as SP)
			if (!jet_aiming
				&& (pm->ps->weaponTime <= 0 || pm->ps->torsoTimer <= 0)
				&& (pm->ps->torsoAnim != BOTH_FLAMETHROWER && pm->ps->torsoAnim != BOTH_FLAMETHROWER_JANGO))
			{
				if ((pm->ps->torsoAnim != TORSO_WEAPONREADY3 && pm->ps->torsoAnim != TORSO_WEAPONREADY3_BDROID)
					&& (pm->ps->torsoTimer <= 0 || pm->ps->torsoAnim == pm->ps->legsAnim))
				{
					PM_SetAnim(SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				if ((pm->ps->torsoAnim == TORSO_WEAPONREADY3 || pm->ps->torsoAnim == TORSO_WEAPONREADY3_BDROID) && pm->ps->torsoTimer < 100)
				{
					pm->ps->torsoTimer = 100; // nothing else puts the flying anim back on the torso
				}
			}
		}

		PM_SetAnim(parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

static int PM_ForceJumpAnimForJumpAnim(int anim)
{
	switch (anim)
	{
	case BOTH_JUMP1: //# Jump - wind-up and leave ground
	case BOTH_JUMP1_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_JUMP1_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_JUMP1_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
		if (pm->ps->weapon == WP_SABER) //saber out
		{
			anim = BOTH_FORCEJUMP2; //# Jump - wind-up and leave ground
		}
		else
		{
			anim = BOTH_FORCEJUMP1; //# Jump - wind-up and leave ground
		}
		break;
	case BOTH_JUMP2_MD9:
	case BOTH_JUMP2: //# Jump - wind-up and leave ground
		if (pm->ps->weapon == WP_SABER) //saber out
		{
			anim = BOTH_FORCEJUMP2; //# Jump - wind-up and leave ground
		}
		else
		{
			anim = BOTH_FORCEJUMP1; //# Jump - wind-up and leave ground
		}
		break;
	case BOTH_INAIR1_ANI:
	case BOTH_INAIR1_GALEN:
	case BOTH_INAIR1: //# In air loop (from jump)
		anim = BOTH_FORCEINAIR1; //# In air loop (from jump)
		break;
	case BOTH_LAND1_ANI:
	case BOTH_LAND1: //# Landing (from in air loop)
	case BOTH_LAND1_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_LAND1_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_LAND1_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
		anim = BOTH_FORCELAND1; //# Landing (from in air loop)
		break;
	case BOTH_JUMPBACK1: //# Jump backwards - wind-up and leave ground
		anim = BOTH_FORCEJUMPBACK1; //# Jump backwards - wind-up and leave ground
		break;
	case BOTH_INAIRBACK1_MD9:
	case BOTH_INAIRBACK1: //# In air loop (from jump back)
		anim = BOTH_FORCEINAIRBACK1; //# In air loop (from jump back)
		break;
	case BOTH_LANDBACK1: //# Landing backwards(from in air loop)
		anim = BOTH_FORCELANDBACK1; //# Landing backwards(from in air loop)
		break;
	case BOTH_JUMPLEFT1: //# Jump left - wind-up and leave ground
		anim = BOTH_FORCEJUMPLEFT1; //# Jump left - wind-up and leave ground
		break;
	case BOTH_INAIRLEFT1_GALEN:
	case BOTH_INAIRLEFT1_MD9:
	case BOTH_INAIRLEFT1: //# In air loop (from jump left)
		anim = BOTH_FORCEINAIRLEFT1; //# In air loop (from jump left)
		break;
	case BOTH_LANDLEFT1: //# Landing left(from in air loop)
		anim = BOTH_FORCELANDLEFT1; //# Landing left(from in air loop)
		break;
	case BOTH_JUMPRIGHT1: //# Jump right - wind-up and leave ground
		anim = BOTH_FORCEJUMPRIGHT1; //# Jump right - wind-up and leave ground
		break;
	case BOTH_INAIRRIGHT1_GALEN:
	case BOTH_INAIRRIGHT1_MD9:
	case BOTH_INAIRRIGHT1: //# In air loop (from jump right)
		anim = BOTH_FORCEINAIRRIGHT1; //# In air loop (from jump right)
		break;
	case BOTH_LANDRIGHT1: //# Landing right(from in air loop)
		anim = BOTH_FORCELANDRIGHT1; //# Landing right(from in air loop)
		break;
	default:;
	}
	return anim;
}

qboolean BG_AllowThirdPersonSpecialMove(const playerState_t* ps)
{
	return (ps->weapon == WP_SABER || ps->weapon == WP_MELEE) && !pm->ps->zoomMode;
}

/*
==============
PM_StepDown

SJE 2026-12-02: walking down stairs (or off anything up to a step high) left the ground for a frame or two at
every step: in the air (no ground friction or walk acceleration, the in-air legs) and then landing again, so the
move started and stopped. As going up (PM_StepSlideMove), a walker that was on the ground and finds walkable
ground (the world or a mover) within a step below now stays on it. A bigger drop is still a fall.
==============
*/
static void PM_StepDown(void)
{
	trace_t trace;
	vec3_t down = { 0 };
	const bgEntity_t* hit = NULL;

	if (pm->ps->groundEntityNum == ENTITYNUM_NONE || !pml.groundPlane || pm->ps->velocity[2] > 0
		|| pm->ps->gravity <= 0 || pm->ps->pm_flags & PMF_TIME_KNOCKBACK || pm->waterlevel > 1)
	{
		return;
	}
	if (pm_entSelf && pm_entSelf->s.NPC_class == CLASS_VEHICLE)
	{
		return; // vehicles do their own thing
	}
	VectorCopy(pm->ps->origin, down);
	down[2] -= STEPSIZE;
	pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask);
	if (trace.allsolid || trace.startsolid || trace.fraction >= 1.0f || trace.fraction <= 0.0f
		|| trace.plane.normal[2] < MIN_WALK_NORMAL)
	{
		return; // still on the ground, or nothing walkable within a step: fall
	}
	if (trace.entityNum != ENTITYNUM_WORLD)
	{
		if (trace.entityNum < 0 || trace.entityNum >= ENTITYNUM_WORLD)
		{
			return;
		}
		hit = PM_BGEntForNum(trace.entityNum);
		if (!hit || hit->s.eType != ET_MOVER)
		{
			return; // only the world and movers, not onto someone
		}
	}
	VectorCopy(trace.endpos, pm->ps->origin);
	PM_ClipVelocity(pm->ps->velocity, trace.plane.normal, pm->ps->velocity, OVERCLIP);
}

/*
===================
PM_WalkMove

===================
*/
static void PM_WalkMove(void)
{
	int i = 0;
	vec3_t wishvel = { 0 };
	vec3_t wishdir = { 0 };
	float wishspeed = 0.0f;
	usercmd_t cmd = { 0 };
	float accelerate = 0.0f;
	qboolean npcMovement = qfalse;

	if (pm->waterlevel > 2 && DotProduct(pml.forward, pml.groundTrace.plane.normal) > 0)
	{
		if (pm->watertype & CONTENTS_LADDER)
		{
			// begin climbing
			PM_LadderMove();
		}
		else
		{
			// begin swimming
			PM_WaterMove();
		}
		return;
	}

	if (pm->ps->pm_type != PM_SPECTATOR)
	{
		if (PM_CheckJump())
		{
			// jumped away
			if (pm->waterlevel > 1)
			{
				if (pm->watertype & CONTENTS_LADDER)
				{
					// begin climbing
					PM_LadderMove();
				}
				else
				{
					// begin swimming
					PM_WaterMove();
				}
			}
			else
			{
				PM_AirMove();
			}
			return;
		}
	}

	PM_Friction();

	const float fmove = pm->cmd.forwardmove;
	const float smove = pm->cmd.rightmove;

	cmd = pm->cmd;
	const float scale = PM_CmdScale(&cmd);

	// set the movementDir so clients can rotate the legs for strafing
	PM_SetMovementDir();

	// project moves down to flat plane
	pml.forward[2] = 0;
	pml.right[2] = 0;

	// project the forward and right directions onto the ground plane
	PM_ClipVelocity(pml.forward, pml.groundTrace.plane.normal, pml.forward, OVERCLIP);
	PM_ClipVelocity(pml.right, pml.groundTrace.plane.normal, pml.right, OVERCLIP);
	//
	VectorNormalize(pml.forward);
	VectorNormalize(pml.right);

	// Get The WishVel And WishSpeed
	//-------------------------------
	if (pm->ps->clientNum >= MAX_CLIENTS && !VectorCompare(pm->ps->moveDir, vec3_origin))
	{
		//NPC
		const bgEntity_t* pEnt = pm_entSelf;

		// (the sand creature as in SP, where every NPC moves along its move direction: on its straight way under the
		// sand its AI sets the direction, not keys - AI_SandCreature.c)
		if (pEnt && (pEnt->s.NPC_class == CLASS_VEHICLE || pEnt->s.NPC_class == CLASS_SAND_CREATURE))
		{
			// If The UCmds Were Set, But Never Converted Into A MoveDir, Then Make The WishDir From UCmds
			//--------------------------------------------------------------------------------------------
			if ((fmove != 0.0f || smove != 0.0f) && VectorCompare(pm->ps->moveDir, vec3_origin))
			{
				//trap->Printf("Generating MoveDir\n");
				for (i = 0; i < 3; i++)
				{
					wishvel[i] = pml.forward[i] * fmove + pml.right[i] * smove;
				}

				VectorCopy(wishvel, wishdir);
				wishspeed = VectorNormalize(wishdir);
				wishspeed *= scale;
			}
			// Otherwise, Use The Move Dir
			//-----------------------------
			else
			{
				//wishspeed = pm->ps->speed;
				VectorScale(pm->ps->moveDir, pm->ps->speed, wishvel);
				VectorCopy(wishvel, wishdir);
				wishspeed = VectorNormalize(wishdir);
			}

			npcMovement = qtrue;
		}
	}

	if (!npcMovement)
	{
		for (i = 0; i < 3; i++)
		{
			wishvel[i] = pml.forward[i] * fmove + pml.right[i] * smove;
		}
		// when going up or down slopes the wish velocity should Not be zero

		VectorCopy(wishvel, wishdir);
		wishspeed = VectorNormalize(wishdir);
		wishspeed *= scale;
	}

	// clamp the speed lower if ducking
	if (pm->ps->pm_flags & PMF_DUCKED)
	{
		if (wishspeed > pm->ps->speed * pm_duckScale)
		{
			wishspeed = pm->ps->speed * pm_duckScale;
		}
	}
	else if (pm->ps->pm_flags & PMF_ROLLING && !BG_InRoll(pm->ps, pm->ps->legsAnim) &&
		!PM_InRollComplete(pm->ps, pm->ps->legsAnim))
	{
		if (wishspeed > pm->ps->speed * pm_duckScale)
		{
			wishspeed = pm->ps->speed * pm_duckScale;
		}
	}

	// clamp the speed lower if wading or walking on the bottom
	if (pm->waterlevel)
	{
		float waterScale = pm->waterlevel / 3.0;
		waterScale = 1.0 - (1.0 - pm_swimScale) * waterScale;
		if (wishspeed > pm->ps->speed * waterScale)
		{
			wishspeed = pm->ps->speed * waterScale;
		}
	}

	// when a player gets hit, they temporarily lose
	// full control, which allows them to be moved a bit
	if (pm_flying == FLY_HOVER)
	{
		accelerate = pm_vehicleaccelerate;
	}
	else if (pm->ps->pm_flags & PMF_TIME_KNOCKBACK || pm->ps->pm_flags & PMF_TIME_NOFRICTION)
	{
		accelerate = pm_airaccelerate;
	}
	else if (pml.groundTrace.surfaceFlags & SURF_SLICK)
	{
		if (!(pm->cmd.buttons & BUTTON_WALKING))
		{
			accelerate = 0.1f;

			if (!PM_SpinningSaberAnim(pm->ps->legsAnim)
				&& !PM_FlippingAnim(pm->ps->legsAnim)
				&& !PM_RollingAnim(pm->ps->legsAnim)
				&& !PM_InKnockDown(pm->ps))
			{
				int knock_anim = 0; //default knockdown
				if (PM_irand_timesync(0, 3) > 2) // the same fall in the client's prediction as on the server
				{
					knock_anim = BOTH_KNOCKDOWN1;
				}
				else
				{
					knock_anim = BOTH_KNOCKDOWN4;
				}

				PM_SetAnim(SETANIM_BOTH, knock_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
				pm->ps->legsTimer += 1000;
				pm->ps->torsoTimer += 1000;

				if (PM_InOnGroundAnim(pm->ps->legsAnim) || PM_InKnockDown(pm->ps))
				{
					pm->ps->legsTimer += 1000;
					pm->ps->torsoTimer += 1000;
				}
			}
		}
		else
		{
			accelerate = pm_airaccelerate;
		}
	}
	else
	{
		// NPCs: SP's acceleration (12; players in MP have 10). The ground's friction takes at least pm_stopspeed * 6 a
		// second, and 10 only makes up for that at a wished speed of 60 or more: an NPC walking at its file's walkSpeed
		// (stormtrooper 51) moved at about 26, half as fast as in SP, with its walk anim slowed to match.
		accelerate = pm->ps->clientNum >= MAX_CLIENTS ? pm_npcAccelerate : pm_accelerate;

		// Wind Affects Acceleration
		//===================================================
		/*if (wishspeed > 0.0f && pm->gent && !pml.walking)
		{
			if (gi.WE_GetWindGusting(pm->gent->r.currentOrigin))
			{
				vec3_t	windDir;
				if (gi.WE_GetWindVector(windDir, pm->gent->r.currentOrigin))
				{
					if (gi.WE_IsOutside(pm->gent->r.currentOrigin))
					{
						VectorScale(windDir, -1.0f, windDir);
						accelerate *= (1.0f - (DotProduct(wishdir, windDir) * 0.55f));
					}
				}
			}
		}*/
	}

	PM_Accelerate(wishdir, wishspeed, accelerate);

	if (wishspeed > 0.0f && pm->ps->clientNum >= MAX_CLIENTS && pm_entSelf && pm_entSelf->s.NPC_class == CLASS_VEHICLE
		&& pm_entSelf->m_pVehicle && (pm_entSelf->m_pVehicle->m_pVehicleInfo->type == VH_WALKER
			|| pm_entSelf->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
		&& !(pm->ps->pm_flags & (PMF_TIME_KNOCKBACK | PMF_TIME_NOFRICTION))
		&& !(pml.groundTrace.surfaceFlags & SURF_SLICK) && BG_VehicleModern(pm_entSelf->m_pVehicle))
	{
		//(2026-12-12) g_vehicleModernControls: legs grip - the old walker and animal kept part of their way through
		//a turn and slid sideways (the tauntaun 13 deg at a 90 deg/s turn); knocked back or on ice they still slide
		PM_VehicleModernGrip(wishdir, VEHICLE_MODERN_LEG_GRIP);
	}

	if (pml.groundTrace.surfaceFlags & SURF_SLICK || pm->ps->pm_flags & PMF_TIME_KNOCKBACK || pm->ps->pm_flags &
		PMF_TIME_NOFRICTION)
	{
		if (pm->ps->gravity >= 0 && pm->ps->groundEntityNum != ENTITYNUM_NONE && !VectorLengthSquared(pm->ps->velocity)
			&& pml.groundTrace.plane.normal[2] == 1.0)
		{
			//on ground and not moving and on level ground, no reason to do stupid fucking gravity with the clipvelocity!!!!
		}
		else
		{
			//if (!(pm->ps->eFlags & EF_FORCE_GRIPPED) && !(pm->ps->eFlags & EF_FORCE_DRAINED) && !(pm->ps->eFlags & EF_FORCE_GRASPED))
			//{
			pm->ps->velocity[2] -= pm->ps->gravity * pml.frametime;
			//}
		}
	}

	const float vel = VectorLength(pm->ps->velocity);

	// slide along the ground plane
	PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.plane.normal,
		pm->ps->velocity, OVERCLIP);

	// don't decrease velocity when going up or down a slope
	VectorNormalize(pm->ps->velocity);
	VectorScale(pm->ps->velocity, vel, pm->ps->velocity);

	// don't do anything if standing still
	if (!pm->ps->velocity[0] && !pm->ps->velocity[1])
	{
		return;
	}

	if (pm->ps->gravity <= 0)
	{
		//need to apply gravity since we're going to float up from ground
		PM_StepSlideMove(qtrue);
	}
	else
	{
		PM_StepSlideMove(qfalse);
		PM_StepDown(); // SJE 2026-12-02: stay on the stairs going down, as SP
	}
}

/*
==============
PM_DeadMove
==============
*/
static void PM_DeadMove(void)
{
	if (!pml.walking)
	{
		return;
	}

	// extra friction

	float forward = VectorLength(pm->ps->velocity);
	forward -= 20;
	if (forward <= 0)
	{
		VectorClear(pm->ps->velocity);
	}
	else
	{
		VectorNormalize(pm->ps->velocity);
		VectorScale(pm->ps->velocity, forward, pm->ps->velocity);
	}
}

/*
===============
PM_NoclipMove
===============
*/
static void PM_NoclipMove(void)
{
	vec3_t wishvel = { 0 };
	vec3_t wishdir = { 0 };

	pm->ps->viewheight = DEFAULT_VIEWHEIGHT;

	// friction

	const float speed = VectorLength(pm->ps->velocity);
	if (speed < 1)
	{
		VectorCopy(vec3_origin, pm->ps->velocity);
	}
	else
	{
		float drop = 0;

		const float friction = pm_friction * 1.5; // extra friction
		const float control = speed < pm_stopspeed ? pm_stopspeed : speed;
		drop += control * friction * pml.frametime;

		// scale the velocity
		float newspeed = speed - drop;
		if (newspeed < 0)
			newspeed = 0;
		newspeed /= speed;

		VectorScale(pm->ps->velocity, newspeed, pm->ps->velocity);
	}

	// accelerate
	float scale = PM_CmdScale(&pm->cmd);
	if (pm->cmd.buttons & BUTTON_ATTACK)
	{
		//turbo boost
		scale *= 10;
	}
	if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		//turbo boost
		scale *= 10;
	}

	const float fmove = pm->cmd.forwardmove;
	const float smove = pm->cmd.rightmove;

	for (int i = 0; i < 3; i++)
		wishvel[i] = pml.forward[i] * fmove + pml.right[i] * smove;
	wishvel[2] += pm->cmd.upmove;

	VectorCopy(wishvel, wishdir);
	float wishspeed = VectorNormalize(wishdir);
	wishspeed *= scale;

	PM_Accelerate(wishdir, wishspeed, pm_accelerate);

	// move
	VectorMA(pm->ps->origin, pml.frametime, pm->ps->velocity, pm->ps->origin);
}

//============================================================================

#ifdef _GAME
static float PM_DamageForDelta(const int delta)
{
	float damage = delta;
	const gentity_t* self = &g_entities[pm->ps->clientNum];
	if (self->NPC)
	{
		if (pm->ps->weapon == WP_SABER || self->client && self->client->NPC_class == CLASS_REBORN)
		{
			//FIXME: for now Jedi take no falling damage, but really they should if pushed off?
			damage = 0;
		}
	}
	else if (pm->ps->clientNum < MAX_CLIENTS)
	{
		if (damage < 50)
		{
			if (damage > 24)
			{
				damage = damage - 25;
			}
		}
		else
		{
			damage *= 0.5f;
		}
	}
	return damage * 0.5f;
}

static void PM_CrashLandDamage(int damage)
{
	gentity_t* self = &g_entities[pm_entSelf->s.number];
	if (self)
	{
		if (self->NPC && self->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
		{
			damage = 1000;
		}
		else if (!(self->flags & FL_NO_IMPACT_DMG))
		{
			damage = PM_DamageForDelta(damage);
		}

		if (damage)
		{
			const int dflags = DAMAGE_NO_ARMOR;
			self->painDebounceTime = level.time + 200;
			G_Damage(self, NULL, NULL, NULL, NULL, damage, dflags, MOD_FALLING);
		}
	}
}

static float PM_CrashLandDelta(vec3_t prev_vel, int waterlevel)
{
	if (pm->waterlevel == 3)
	{
		return 0;
	}
	float delta = fabs(prev_vel[2]) / 10;

	if (pm->waterlevel == 2)
	{
		delta *= 0.25;
	}
	if (pm->waterlevel == 1)
	{
		delta *= 0.5;
	}

	return delta;
}

/*
-------------------------
PM_SPFallDamage

g_missionSPFall (DH 2026-12-09): what this landing costs a player by SP's rule (code/game/bg_pmove.cpp PM_CrashLand,
PM_CrashLandDelta, PM_CrashLandDamage, PM_DamageForDelta). MP's own rule takes the square of the landing speed, times
1.5, as damage, and SP's maps are built for SP's rule. Measured in both games, the same drops: 315 down costs 75 by
MP's rule and 0 / 15 / 23 by SP's (force jump level 3 / 2 / 1 and 0); 515 down 123 by MP's, 16 / 40 / 48 by SP's.
SP: the height he came down counts - from where he left the ground or jumped (PM_SPJumpZStart) - less what his
force jump level carries (128 at least), halved. Only where that height was never set (thrown off the ground by a
hit, some special jumps) a tenth of the landing speed counts. A roll and standing water take some off. Under 50 it
costs nothing, from there a quarter of it (PM_DamageForDelta). Nothing after a push trigger threw him, with a
jetpack (SP: its classes never take any), in a force fall, or within half a second of his spawn.
-------------------------
*/
static int PM_SPFallDamage(const qboolean didRoll)
{
	const gentity_t* self = &g_entities[pm->ps->clientNum];
	float delta = 0.0f;

	if (pm->ps->clientNum >= MAX_CLIENTS || !self->client || self->flags & FL_NO_IMPACT_DMG)
	{
		return 0;
	}
	if (self->client->triggerPushed // (SP: PMF_TRIGGER_PUSHED, delta = 21)
		|| pm->ps->stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK // (SP: the jetpack classes, delta = 1)
		|| self->client->respawnTime >= level.time - 500) // just spawned in
	{
		return 0;
	}

	const float z_start = self->client->spJumpZStart;

	if (z_start)
	{
		// the height he left the ground at, or jumped from (SP: jumpZStart)
		int jump_level = pm->ps->fd.forcePowerLevel[FP_LEVITATION];
		float drop_allow = 0.0f;

		if (pm->ps->origin[2] >= z_start - 1.0f) // (SP: MD_JUMP_SAME_HEIGHT)
		{
			return 0; // landed at the height it began at, or higher
		}
		jump_level = jump_level < FORCE_LEVEL_0 ? FORCE_LEVEL_0 : jump_level > FORCE_LEVEL_3 ? FORCE_LEVEL_3 : jump_level;
		drop_allow = forceJumpHeight[jump_level];
		if (drop_allow < 128.0f)
		{
			drop_allow = 128.0f; // always allow a drop from 128, at least
		}
		delta = (z_start - pm->ps->origin[2] - drop_allow) / 2.0f;
		if (delta < 1.0f)
		{
			delta = 1.0f;
		}
	}
	else
	{
		delta = PM_CrashLandDelta(pml.previous_velocity, pm->waterlevel);
	}

	if (didRoll)
	{
		delta *= 0.5f; // the roll absorbs some impact
	}
	if (pm->waterlevel >= 2)
	{
		delta *= 0.4f; // he just entered the water
	}
	if (delta < 50.0f || PM_CanForceFall())
	{
		return 0;
	}
	return (int)PM_DamageForDelta((int)delta);
}
#endif

/*
================
PM_FootstepForSurface

Returns an event number appropriate for the groundsurface
================
*/
static int PM_FootstepForSurface(void)
{
	if (pml.groundTrace.surfaceFlags & SURF_NOSTEPS)
	{
		return 0;
	}
	return pml.groundTrace.surfaceFlags & MATERIAL_MASK;
}

extern qboolean PM_CanRollFromSoulCal(const playerState_t* ps);

static int PM_TryRoll(void)
{
	trace_t trace = { 0 };
	int anim = -1;
	vec3_t fwd = { 0 }, right = { 0 }, traceto = { 0 }, mins = { 0 }, maxs = { 0 }, fwdAngles = { 0 };
	const float rollDist = 192; //was 64;

	if (PM_SaberInAttack(pm->ps->saberMove) || PM_SaberInSpecialAttack(pm->ps->torsoAnim)
		|| PM_SpinningSaberAnim(pm->ps->legsAnim)
		|| PM_SaberInStart(pm->ps->saberMove))
	{
		//attacking or spinning (or, if player, starting an attack)
		if (PM_CanRollFromSoulCal(pm->ps))
		{
			//hehe
		}
		else
		{
			return 0;
		}
	}

	if (PM_InRoll(pm->ps))
	{
		return qfalse;
	}

	if (PM_IsRocketTrooper())
	{
		//Not using saber, or can't use jump
		return 0;
	}
	if (pm_entSelf && (pm_entSelf->s.NPC_class == CLASS_VADER || pm_entSelf->s.botclass == BCLASS_VADER))
	{
		return 0;
	}

	// The character's saber flags apply regardless of the weapon currently held, as in SP.
	{
		const saberInfo_t* saber = BG_MySaber(pm->ps->clientNum, 0);
		if (saber
			&& saber->saberFlags & SFL_NO_ROLLS)
		{
			return 0;
		}
		saber = BG_MySaber(pm->ps->clientNum, 1);
		if (saber
			&& saber->saberFlags & SFL_NO_ROLLS)
		{
			return 0;
		}
	}

	VectorSet(mins, pm->mins[0], pm->mins[1], pm->mins[2] + STEPSIZE);
	VectorSet(maxs, pm->maxs[0], pm->maxs[1], pm->ps->crouchheight);
	VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);

	AngleVectors(fwdAngles, fwd, right, NULL);

#ifdef _GAME
	gentity_t* npc = &g_entities[pm->ps->clientNum];

	if (npc->npc_roll_start)
	{
		if (npc->npc_roll_direction == EVASION_ROLL_DIR_BACK)
		{
			// backward roll
			anim = BOTH_ROLL_B;
			VectorMA(pm->ps->origin, -rollDist, fwd, traceto);
		}
		else if (npc->npc_roll_direction == EVASION_ROLL_DIR_RIGHT)
		{
			//right
			anim = BOTH_ROLL_R;
			VectorMA(pm->ps->origin, rollDist, right, traceto);
		}
		else if (npc->npc_roll_direction == EVASION_ROLL_DIR_LEFT)
		{
			//left
			anim = BOTH_ROLL_L;
			VectorMA(pm->ps->origin, -rollDist, right, traceto);
		}
		// No matter what, re-initialize the roll flag, so we dont end up with npcs rolling all around the map :)
		npc->npc_roll_start = qfalse;
	}
#endif //_GAME

	if (pm->cmd.forwardmove)
	{
		if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
		{
			anim = BOTH_ROLL_B;
			VectorMA(pm->ps->origin, -rollDist, fwd, traceto);
		}
		else
		{
			if (pm->ps->weapon == WP_SABER)
			{
				anim = BOTH_ROLL_F;
				VectorMA(pm->ps->origin, rollDist, fwd, traceto);
			}
			else if (pm->ps->weapon == WP_MELEE)
			{
				anim = BOTH_ROLL_F2;
				VectorMA(pm->ps->origin, rollDist, fwd, traceto);
			}
			else
			{
				//GUNNERS WILL DO THIS
				anim = BOTH_ROLL_F1;
				VectorMA(pm->ps->origin, rollDist, fwd, traceto);
			}
		}
	}
	else if (pm->cmd.rightmove > 0)
	{
		anim = BOTH_ROLL_R;
		VectorMA(pm->ps->origin, rollDist, right, traceto);
	}
	else if (pm->cmd.rightmove < 0)
	{
		anim = BOTH_ROLL_L;
		VectorMA(pm->ps->origin, -rollDist, right, traceto);
	}
	else
	{
		//???
	}

	if (anim != -1)
	{
		//We want to roll. Perform a trace to see if we can, and if so, send us into one.
		pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, CONTENTS_SOLID);
		if (trace.fraction >= 1.0f)
		{
			pm->ps->saberMove = LS_NONE;
			return anim;
		}
	}
	return 0;
}

#ifdef _GAME
static void PM_CrashLandEffect(void)
{
	if (pm->waterlevel)
	{
		return;
	}
	const float delta = fabs(pml.previous_velocity[2]) / 10;
	if (delta >= 30)
	{
		vec3_t bottom = { 0 };
		int effectID = -1;
		const int material = pml.groundTrace.surfaceFlags & MATERIAL_MASK;
		VectorSet(bottom, pm->ps->origin[0], pm->ps->origin[1], pm->ps->origin[2] + pm->mins[2] + 1);
		switch (material)
		{
		case MATERIAL_MUD:
			effectID = EFFECT_LANDING_MUD;
			break;
		case MATERIAL_SAND:
			effectID = EFFECT_LANDING_SAND;
			break;
		case MATERIAL_DIRT:
			effectID = EFFECT_LANDING_DIRT;
			break;
		case MATERIAL_SNOW:
			effectID = EFFECT_LANDING_SNOW;
			break;
		case MATERIAL_GRAVEL:
			effectID = EFFECT_LANDING_GRAVEL;
			break;
		case MATERIAL_LAVA:
			effectID = EFFECT_LANDING_DIRT;
			break;
		default:;
		}

		if (effectID != -1)
		{
			G_PlayEffect(effectID, bottom, pml.groundTrace.plane.normal);
		}
	}
}
#endif

#ifdef _GAME
extern int Bot_CurrentEnemy(int client);

// Bot auto-roll on landing: only when the roll can end in a roll stab (the roll-stab window in bg_saber.c) -
// a saber bot moving forward (pm_try_roll gives BOTH_ROLL_F) with its enemy ahead and in reach of the stab.
#define BOT_ROLL_STAB_MIN_DIST		64.0f	// any closer and the roll carries the bot past / into the enemy
#define BOT_ROLL_STAB_MAX_DIST		256.0f	// the roll (~192) + the stab's reach
#define BOT_ROLL_STAB_MIN_FACING	0.8f	// enemy within ~37 degrees of where the bot faces
#define BOT_ROLL_STAB_MAX_HEIGHT	64.0f	// enemy about level with the bot

static qboolean PM_BotRollStabPossible(void)
{
	vec3_t to_enemy = { 0 }, fwd = { 0 }, fwd_angles = { 0 };

	const int enemy_num = Bot_CurrentEnemy(pm->ps->clientNum);
	if (enemy_num < 0 || enemy_num >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	const gentity_t* enemy = &g_entities[enemy_num];
	if (!enemy->inuse || enemy->health <= 0)
	{
		return qfalse;
	}

	// the roll stab itself must be allowed (as the roll-stab window: saber, not thrown, not in water, power, saber flags)
	if (pm->ps->weapon != WP_SABER
		|| pm->ps->saberInFlight
		|| pm->watertype == CONTENTS_WATER
		|| pm->ps->userInt3 & 1 << FLAG_DODGEROLL
		|| pm->ps->fd.forcePower < SABER_KATA_ATTACK_POWER)
	{
		return qfalse;
	}
	for (int i = 0; i < 2; i++)
	{
		const saberInfo_t* saber = BG_MySaber(pm->ps->clientNum, i);
		if (saber && saber->saberFlags & (SFL_NO_ROLLS | SFL_NO_ROLL_STAB))
		{
			return qfalse;
		}
	}

	// only a forward roll ends in the stab
	if (pm->cmd.forwardmove <= 0 || pm->ps->pm_flags & PMF_BACKWARDS_RUN)
	{
		return qfalse;
	}

	VectorSubtract(enemy->r.currentOrigin, pm->ps->origin, to_enemy);
	if (fabs(to_enemy[2]) > BOT_ROLL_STAB_MAX_HEIGHT)
	{
		return qfalse;
	}
	to_enemy[2] = 0.0f;
	const float dist = VectorNormalize(to_enemy);
	if (dist < BOT_ROLL_STAB_MIN_DIST || dist > BOT_ROLL_STAB_MAX_DIST)
	{
		return qfalse;
	}

	VectorSet(fwd_angles, 0, pm->ps->viewangles[YAW], 0);
	AngleVectors(fwd_angles, fwd, NULL, NULL);
	if (DotProduct(fwd, to_enemy) < BOT_ROLL_STAB_MIN_FACING)
	{
		return qfalse;
	}

	return qtrue;
}
#endif

/*
=================
PM_CrashLand

Check for hard landings that generate sound events
=================
*/

// The legs play a plain jump clip: the take-off or the in-air loop of a jump forwards, backwards or to a side
// (PM_PlainLandingAnim has the landing that belongs to each)
static qboolean PM_LegsInPlainJump(void)
{
	switch (BG_UnstyleAnim(pm->ps->legsAnim))
	{
	case BOTH_JUMP1:
	case BOTH_INAIR1:
	case BOTH_JUMPBACK1:
	case BOTH_INAIRBACK1:
	case BOTH_JUMPLEFT1:
	case BOTH_INAIRLEFT1:
	case BOTH_JUMPRIGHT1:
	case BOTH_INAIRRIGHT1:
		return qtrue;
	default:
		return qfalse;
	}
}

static void PM_CrashLand(void)
{
	float    delta = 0.0f;
	float    dist = 0.0f;
	float    vel = 0.0f, acc = 0.0f;
	float    t = 0.0f;
	float    a = 0.0f, b = 0.0f, c = 0.0f, den = 0.0f;
	qboolean didRoll = qfalse;
	const qboolean wasInAirAnim = pm->ps->inAirAnim; // (he got into an in-air animation: this landing plays a landing animation)
	// SP PM_CrashLand (force_landing): a player who comes down from a jump at the height it began at, or higher, plays
	// the landing clip - after the small jump of a figure without force jump too. MP played a landing only after an
	// in-air animation (the ground more than 64 below him at some point of the flight), so the plain jump of a figure
	// with a gun ended without one. Only out of a plain jump clip: flips, cartwheels and attacks play out as before.
	const qboolean landsAfterJump = pm->ps->clientNum < MAX_CLIENTS && pm->ps->fd.forceJumpZStart
		&& pm->ps->origin[2] >= pm->ps->fd.forceJumpZStart - 1.0f // (SP: MD_JUMP_SAME_HEIGHT)
		&& pm->cmd.upmove >= 0 && !PM_InKnockDown(pm->ps) && PM_LegsInPlainJump() ? qtrue : qfalse;
	// The long leap / jump dash pose always lands in its landing anim (BOTH_FORCELONGLEAP_LAND / BOTH_FORCEJUMPDASH_LAND)
	// and its slide, crouched or not - no roll (as SP)
	const qboolean isJumpDashLanding = (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START ||
		pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK) ? qtrue : qfalse;
	const qboolean isLeapLanding = (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START ||
		pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK ||
		pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK2 || isJumpDashLanding) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (pm->cmd.buttons & BUTTON_BLOCK)) ? qtrue : qfalse;
	// (DH 2026-12-06, as SP) the end of a jetpack flight (still PM_JETPACK this frame: the ground trace switched it off)
	// or of its fall: the landing clip in the direction he steers or still glides
	/*const int jetLand = (pm->ps->pm_type == PM_JETPACK || pm->ps->legsAnim == BOTH_JETPACK_FALL)
		&& !PM_InKnockDown(pm->ps) && !BG_InRoll(pm->ps, pm->ps->legsAnim) ? PM_JetpackLandAnim() : -1;*/

	const qboolean isBotWithSaber =
#ifdef _GAME
	((g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT) && (pm->ps->weapon == WP_SABER)) ? qtrue : qfalse;
#else
		qfalse;
#endif

	const qboolean isBot =
#ifdef _GAME
	(g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT) ? qtrue : qfalse;
#else
		qfalse;
#endif

#ifdef _GAME
	// NPCs flagged to die on impact: smear on pavement
	if (g_entities[pm->ps->clientNum].NPC &&
		(g_entities[pm->ps->clientNum].NPC->aiFlags & NPCAI_DIE_ON_IMPACT))
	{
		PM_CrashLandDamage(1000);
	}
#endif

	// ------------------------------------------------------------
	// Compute vertical velocity at impact
	// ------------------------------------------------------------
	dist = pm->ps->origin[2] - pml.previous_origin[2];
	vel = pml.previous_velocity[2];
	acc = -pm->ps->gravity;

	a = acc * 0.5f;
	b = vel;
	c = -dist;
	den = b * b - 4.0f * a * c;

	if (den < 0.0f)
	{
		pm->ps->inAirAnim = qfalse;
		if (isLeapLanding)
		{
			// The jump dash holds the height (velocity[2] = 0), so stepping up onto a ledge at the end of a dash
			// lands with no fall to measure - still land in the slide with its sound (as SP's force_landing).
#ifdef _GAME
			G_Sound(&g_entities[pm->ps->clientNum], CHAN_AUTO, G_SoundIndex("sound/player/sand_land.mp3"));
#endif
			PM_SetAnim(SETANIM_BOTH, isJumpDashLanding ? BOTH_FORCEJUMPDASH_LAND : BOTH_FORCELONGLEAP_LAND,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		return;
	}

	t = (-b - sqrtf(den)) / (2.0f * a);

	delta = vel + t * acc;
	delta = delta * delta * 0.0001f; // scale into damage-ish units

#ifdef _GAME
	PM_CrashLandEffect();
#endif

	//Get rid of queued buttons
	pm->cmd.buttons &= ~BUTTON_ATTACK;
	pm->cmd.buttons &= ~BUTTON_BLOCK;
	pm->cmd.buttons &= ~BUTTON_KICK;

	// Ducking while falling doubles damage (before rolls, etc.)
	if ((pm->ps->pm_flags & PMF_DUCKED) != 0)
	{
		delta *= 2.0f;
	}

	// ------------------------------------------------------------
	// Landing anims for special air moves
	// ------------------------------------------------------------
	if (isLeapLanding)
	{
		// The same as SP (PM_GetLandingAnim, PM_CrashLand): a force long leap / jump dash lands with the slide
		// (the slide friction and the floor dust are in PM_Friction).
#ifdef _GAME
		G_Sound(&g_entities[pm->ps->clientNum], CHAN_AUTO, G_SoundIndex("sound/player/sand_land.mp3"));
#endif
		PM_SetAnim(SETANIM_BOTH, isJumpDashLanding ? BOTH_FORCEJUMPDASH_LAND : BOTH_FORCELONGLEAP_LAND,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	else if (pm->ps->legsAnim == BOTH_A7_KICK_F_AIR ||
		pm->ps->legsAnim == BOTH_A7_KICK_B_AIR ||
		pm->ps->legsAnim == BOTH_A7_KICK_R_AIR ||
		pm->ps->legsAnim == BOTH_A7_KICK_L_AIR)
	{
		int landAnim = -1;

		switch (pm->ps->legsAnim)
		{
		case BOTH_A7_KICK_F_AIR:
			landAnim = BOTH_FORCELAND1;
			break;
		case BOTH_A7_KICK_B_AIR:
			landAnim = BOTH_FORCELANDBACK1;
			break;
		case BOTH_A7_KICK_R_AIR:
			landAnim = BOTH_FORCELANDRIGHT1;
			break;
		case BOTH_A7_KICK_L_AIR:
			landAnim = BOTH_FORCELANDLEFT1;
			break;
		default:
			break;
		}

		if (landAnim != -1)
		{
			if (pm->ps->torsoAnim == pm->ps->legsAnim)
			{
				PM_SetAnim(SETANIM_BOTH, landAnim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				PM_SetAnim(SETANIM_LEGS, landAnim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
	else if (pm->ps->legsAnim == BOTH_FORCEJUMPLEFT1 ||
		pm->ps->legsAnim == BOTH_FORCEJUMPRIGHT1 ||
		pm->ps->legsAnim == BOTH_FORCEJUMPBACK1 ||
		(pm->ps->legsAnim == BOTH_FORCEJUMP1 || pm->ps->legsAnim == BOTH_FORCEJUMP1_VADER) ||
		pm->ps->legsAnim == BOTH_FORCEJUMP2)
	{
		int fjAnim = 0;

		switch (pm->ps->legsAnim)
		{
		case BOTH_FORCEJUMPLEFT1:
			fjAnim = BOTH_LANDLEFT1;
			break;
		case BOTH_FORCEJUMPRIGHT1:
			fjAnim = BOTH_LANDRIGHT1;
			break;
		case BOTH_FORCEJUMPBACK1:
			fjAnim = BOTH_LANDBACK1;
			break;
		default:
			fjAnim = BOTH_LAND1;
			break;
		}

		PM_SetAnim(SETANIM_BOTH, fjAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

#ifdef _GAME
		// Bot saber follow‑up after force jump land
		if (isBotWithSaber == qtrue && (fjAnim == BOTH_LAND1 || fjAnim == BOTH_LAND1_MAUL || fjAnim == BOTH_LAND1_VADER || fjAnim == BOTH_LAND1_YODA))
		{
			g_entities[pm->ps->clientNum].client->botPendingFlags |= BOT_SABER_PENDING_MASK;
			pm->ps->botPendingStyleTime = pm->cmd.serverTime + BOT_SABER_PENDING_DELAY_MS;
		}
#endif
	}
	else if (!BG_InRoll(pm->ps, pm->ps->legsAnim) &&
		(pm->ps->inAirAnim == qtrue || landsAfterJump) &&
		pm->ps->m_iVehicleNum == 0)
	{
		// Only play a land anim if we transitioned into an in‑air anim
		if (PM_SaberInSpecial(pm->ps->saberMove) == qfalse)
		{
			// the landing of the jump the legs are in, and the character's own BOTH_LAND1, as in SP (this setter goes
			// past the place where a set's own version of an anim is taken, BG_SetAnim)
			const int landingAnim = PM_PlainLandingAnim();

			PM_ForceLegsAnim(landingAnim);

#ifdef _GAME
			if (isBotWithSaber == qtrue && (landingAnim == BOTH_LAND1 || landingAnim == BOTH_LAND1_MAUL || landingAnim == BOTH_LAND1_VADER || landingAnim == BOTH_LAND1_YODA))
			{
				g_entities[pm->ps->clientNum].client->botPendingFlags |= BOT_SABER_PENDING_MASK;
				pm->ps->botPendingStyleTime = pm->cmd.serverTime + BOT_SABER_PENDING_DELAY_MS;
			}
#endif
		}
	}

	// ------------------------------------------------------------
	// Return to weapon‑ready torso (non‑saber)
	// ------------------------------------------------------------
	if (pm->ps->weapon != WP_SABER &&
		pm->ps->weapon != WP_MELEE &&
		PM_IsRocketTrooper() == qfalse &&
		pm->ps->torsoTimer != -1) // (2026-12-17, MD9 5634172) a script's held torso anim plays on (SP sets no pose on landing)
	{
		if (pm->ps->weapon == WP_NONE)
		{// (2026-12-17, MD9 a16150c) no weapon, no weapon pose: WeaponReadyAnim[WP_NONE] is TORSO_DROPWEAP1, the put-away
			// clip - an intro actor who landed after his script anim began stood bent over his holstered hilt. As SP: the
			// torso goes with the legs, a held torso anim plays on.
			PM_SetAnim(SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->weapon == WP_DISRUPTOR && pm->ps->zoomMode == 1)
		{
			PM_StartTorsoAnim(TORSO_WEAPONREADY4);
		}
		else if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_SBD || pm->ps->weapon == WP_BRYAR_OLD)
		{
			PM_StartTorsoAnim(SBD_WEAPON_STANDING);
		}
		else
		{
			if (pm->ps->weapon == WP_EMPLACED_GUN)
			{
				PM_EmplacedTorsoAnim();
			}
			else
			{ // set the weapon anims
				if (PM_CanSetWeaponReadyAnim() == qtrue)
				{
					PM_StartTorsoAnim(PM_GetWeaponReadyAnim());
				}
			}
		}
	}

	// ------------------------------------------------------------
	// Land timer for interruptible in‑air anims
	// ------------------------------------------------------------
	if (PM_InSpecialJump(pm->ps->legsAnim) == qfalse ||
		pm->ps->legsTimer < 1 ||
		pm->ps->legsAnim == BOTH_WALL_RUN_LEFT ||
		pm->ps->legsAnim == BOTH_WALL_RUN_RIGHT)
	{
		if (!BG_InRoll(pm->ps, pm->ps->legsAnim) &&
			(pm->ps->inAirAnim == qtrue || landsAfterJump))
		{
			if (PM_SaberInSpecial(pm->ps->saberMove) == qfalse ||
				pm->ps->weapon != WP_SABER)
			{
				if ((pm->ps->legsAnim != BOTH_FORCELAND1 && pm->ps->legsAnim != BOTH_FORCELAND1_VADER) &&
					pm->ps->legsAnim != BOTH_FORCELANDBACK1 &&
					pm->ps->legsAnim != BOTH_FORCELANDRIGHT1 &&
					pm->ps->legsAnim != BOTH_FORCELANDLEFT1 &&
					pm->ps->legsAnim != BOTH_FORCELONGLEAP_LAND && // the long leap / air dash landing slide plays out
					pm->ps->legsAnim != BOTH_FORCELONGLEAP_LAND2 && // in full, as SP (TIMER_LAND cut it to 130 ms)
					pm->ps->legsAnim != BOTH_FORCEJUMPDASH_LAND)
				{
					pm->ps->legsTimer = PM_LandingHoldTime();
				}
			}
		}
	}

	pm->ps->inAirAnim = qfalse;

	// No fall stuff while on a vehicle
	if (pm->ps->m_iVehicleNum != 0)
	{
		return;
	}

	// Never take falling damage if completely underwater
	if (pm->waterlevel == 3)
	{
#ifdef _GAME
		// g_missionSPFall (DH 2026-12-12: "wie in SP"): SP has no such return (code/game/bg_pmove.cpp PM_CrashLand) - a
		// high fall to the bottom of deep water still costs, the water takes 0.6 of it off (PM_SPFallDamage)
		if (pm->ps->clientNum < MAX_CLIENTS && G_SPFallRule())
		{
			const int sp_damage = PM_SPFallDamage(qfalse);

			if (sp_damage > 0)
			{
				g_entities[pm->ps->clientNum].client->spFallDamage = sp_damage;
				PM_AddEventWithParm(EV_FALL, 0); // ClientEvents deals it (g_active.c G_SPFallHurt)
			}
		}
#endif
		return;
	}

	// Standing water reduces damage
	if (pm->waterlevel == 2)
	{
		delta *= 0.25f;
	}
	else if (pm->waterlevel == 1)
	{
		delta *= 0.5f;
	}

	// ------------------------------------------------------------
	// BOT LANDING AUTO‑ROLL (bots only): only when the roll can end in a roll stab on the bot's enemy
	// ------------------------------------------------------------
#ifdef _GAME
	if (isLeapLanding == qfalse &&
		(isBot == qtrue || isBotWithSaber == qtrue) &&
		PM_InOnGroundAnim(pm->ps->legsAnim) == qfalse &&
		PM_InKnockDown(pm->ps) == qfalse &&
		BG_InRoll(pm->ps, pm->ps->legsAnim) == qfalse &&
		pm->ps->forceHandExtend == HANDEXTEND_NONE &&
		PM_BotRollStabPossible() == qtrue)
	{
		// Bot rolls in for a roll stab (the roll still absorbs some of the landing damage)
		int rollAnim = PM_TryRoll();

		if (PM_InRollComplete(pm->ps, pm->ps->legsAnim) == qtrue)
		{
			rollAnim = 0;
			pm->ps->legsTimer = 0;
			pm->ps->legsAnim = 0;
			PM_SetAnim(SETANIM_BOTH, BOTH_LAND1,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsTimer = TIMER_LAND;
		}

		if (rollAnim == BOTH_FORCELONGLEAP_LAND)
		{
			PM_SetAnim(SETANIM_BOTH, rollAnim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}

		if (rollAnim != 0)
		{
			// Roll absorbs impact
			pm->ps->legsTimer = 0;
			delta /= 3.0f; // same as original roll logic
			pm->ps->legsAnim = 0;

			if (pm->ps->torsoAnim == BOTH_A7_SOULCAL)
			{
				pm->ps->torsoTimer = 0;
			}

			PM_SetAnim(SETANIM_BOTH, rollAnim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			didRoll = qtrue;
		}
	}
#endif

	// Original crouch‑roll logic (players + bots if not already rolled)
	if ((pm->ps->pm_flags & PMF_DUCKED) != 0 &&
		didRoll == qfalse &&
		isLeapLanding == qfalse)
	{
		if (delta >= 2.0f &&
			PM_InOnGroundAnim(pm->ps->legsAnim) == qfalse &&
			PM_InKnockDown(pm->ps) == qfalse &&
			BG_InRoll(pm->ps, pm->ps->legsAnim) == qfalse &&
			pm->ps->forceHandExtend == HANDEXTEND_NONE)
		{
			int anim = PM_TryRoll();

			if (PM_InRollComplete(pm->ps, pm->ps->legsAnim) == qtrue)
			{
				anim = 0;
				pm->ps->legsTimer = 0;
				pm->ps->legsAnim = 0;
				PM_SetAnim(SETANIM_BOTH, BOTH_LAND1,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->legsTimer = TIMER_LAND;
			}

			if (anim == BOTH_FORCELONGLEAP_LAND)
			{
				PM_SetAnim(SETANIM_BOTH, anim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}

			if (anim != 0)
			{
				pm->ps->legsTimer = 0;
				delta /= 3.0f;
				pm->ps->legsAnim = 0;

				if (pm->ps->torsoAnim == BOTH_A7_SOULCAL)
				{
					pm->ps->torsoTimer = 0;
				}

				PM_SetAnim(SETANIM_BOTH, anim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				didRoll = qtrue;
			}
		}
	}

	// ------------------------------------------------------------
	// SURFACE / FORCE JUMP LANDING ASSIST
	// ------------------------------------------------------------
	if ((pml.groundTrace.surfaceFlags & SURF_NODAMAGE) == 0)
	{
		if (delta > 7.0f)
		{
			int delta_send = (int)delta;

			if (delta_send > 600)
			{
				delta_send = 600;
			}

			// Force jump landing assist (players + bots)
			if (pm->ps->fd.forceJumpZStart != 0)
			{
				if ((int)pm->ps->origin[2] >= (int)pm->ps->fd.forceJumpZStart)
				{
					// Landed at or above jump start height → treat as safe jump
					if (delta_send > 8)
					{
						delta_send = 8;
					}
				}
				else
				{
					if (delta_send > 8)
					{
						const int dif =
							(int)pm->ps->fd.forceJumpZStart - (int)pm->ps->origin[2];
						int dmgLess =
							forceJumpHeight[pm->ps->fd.forcePowerLevel[FP_LEVITATION]] - dif;

						if (dmgLess < 0)
						{
							dmgLess = 0;
						}

						delta_send -= (int)(dmgLess * 0.3f);

						if (delta_send < 8)
						{
							delta_send = 8;
						}
					}
				}
			}

			// Base scaling
			delta_send /= 2;
			delta_send *= 3;

#ifdef _GAME
			// BOT‑ONLY: reduce damage from normal jump landings,
			// but still allow big falls to hurt.
			if (isBot == qtrue || isBotWithSaber == qtrue)
			{
				if (delta_send < 80)
				{
					// Normal jump / moderate fall → heavily reduced
					delta_send = (int)(delta_send * 0.35f);
				}
				else
				{
					// Huge falls still hurt, but slightly softened
					delta_send = (int)(delta_send * 0.75f);
				}
			}

			if (pm->ps->clientNum < MAX_CLIENTS && G_SPFallRule())
			{
				// g_missionSPFall: what this landing costs by SP's rule - ClientEvents (g_active.c) deals that in place
				// of MP's own damage for the EV_FALL / EV_ROLL below
				g_entities[pm->ps->clientNum].client->spFallDamage = PM_SPFallDamage(didRoll);
			}
#endif

			if (didRoll == qtrue)
			{
				PM_AddEventWithParm(EV_ROLL, delta_send);
			}
			else
			{
				PM_AddEventWithParm(EV_FALL, delta_send);
			}
		}
		else
		{
			if (didRoll == qtrue)
			{
				PM_AddEventWithParm(EV_ROLL, 0);
			}
			else
			{
				PM_AddEventWithParm(EV_FOOTSTEP, PM_FootstepForSurface());
			}
		}
	}

	if (PM_InForceFall() == qtrue)
	{
		return;
	}

	if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND || pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND2
		|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND)
	{// the force long leap (and the jump dash) lands sliding (PM_Friction): keep the speed, as SP
		pm->ps->bobCycle = 0;
		return;
	}

	// MovieDuels (Bug 73), as SP: every landing ended here in a dead stop - also the "landing" after one step of a
	// staircase; down a flight of stairs he stopped and started again at every landing. A landing after walking or
	// running off an edge - no jump before it - that plays no landing animation keeps the speed over the ground. Only
	// the fall is taken out (left in, PM_WalkMove would turn it into speed forward).
	if (wasInAirAnim == qfalse && didRoll == qfalse && isLeapLanding == qfalse && delta <= 10.0f
		&& !pm->ps->fd.forceJumpZStart
		&& !(pm->ps->pm_flags & (PMF_BACKWARDS_JUMP | PMF_TIME_KNOCKBACK | PMF_DUCKED))
		&& pm->ps->pm_type == PM_NORMAL && pm->ps->stats[STAT_HEALTH] > 0
		&& pm->ps->m_iVehicleNum == 0
		&& (pm->cmd.forwardmove || pm->cmd.rightmove)
		&& !PM_InKnockDown(pm->ps) && !PM_InSlapDown(pm->ps) && !PM_InRoll(pm->ps))
	{
		pm->ps->velocity[2] = 0.0f;
	}
	else
	{
		VectorClear(pm->ps->velocity);
	}
	pm->ps->bobCycle = 0;
}

/*
=============
PM_CorrectAllSolid
=============
*/
static int PM_CorrectAllSolid(trace_t* trace)
{
	vec3_t point = { 0 };

	if (pm->debugLevel)
	{
		Com_Printf("%i:allsolid\n", c_pmove);
	}

	// jitter around
	for (int i = -1; i <= 1; i++)
	{
		for (int j = -1; j <= 1; j++)
		{
			for (int k = -1; k <= 1; k++)
			{
				VectorCopy(pm->ps->origin, point);
				point[0] += (float)i;
				point[1] += (float)j;
				point[2] += (float)k;
				pm->trace(trace, point, pm->mins, pm->maxs, point, pm->ps->clientNum, pm->tracemask);
				if (!trace->allsolid)
				{
					point[0] = pm->ps->origin[0];
					point[1] = pm->ps->origin[1];
					point[2] = pm->ps->origin[2] - 0.25;

					pm->trace(trace, pm->ps->origin, pm->mins, pm->maxs, point, pm->ps->clientNum, pm->tracemask);
					pml.groundTrace = *trace;
					return qtrue;
				}
			}
		}
	}

	pm->ps->groundEntityNum = ENTITYNUM_NONE;
	pml.groundPlane = qfalse;
	pml.walking = qfalse;

	return qfalse;
}

/*
=============
PM_GroundTraceMissed

The ground trace didn't hit a surface, so we are in freefall
=============
*/
qboolean PM_KnockDownAnimExtended(int anim);
#ifdef _GAME
extern void NPC_RemoveBody(gentity_t* self);
extern qboolean FlyingCreature(const gentity_t* ent);

// (2026-12-14) not a fall to death: an NPC on a vehicle (it carries him) or a fighter (it flies). A TIE let go from
// its rack on siege_destroyer2 drops about 1800 units: its pilot was taken for one falling into a pit, and
// PM_FallToDeath stopped his thinking for good, so the Empire's AI ships flew on straight and never fought. (A ridden
// animal still throws its riders off over a pit, as before.)
static qboolean PM_NPCNoFallDeath(const gentity_t* self)
{
	if (self->client->NPC_class == CLASS_VEHICLE)
	{
		return self->m_pVehicle && self->m_pVehicle->m_pVehicleInfo
			&& self->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER ? qtrue : qfalse;
	}
	return self->client->ps.m_iVehicleNum ? qtrue : qfalse;
}
#endif

static void PM_GroundTraceMissed(void)
{
	trace_t trace = { 0 };
	vec3_t point = { 0 };

	//while still holding your throat.
	if (pm->ps->pm_type == PM_FLOAT)
	{
		//we're assuming this is because you're being choked
		const int parts = SETANIM_LEGS;

		if (pm->ps->stats[STAT_HEALTH] > 50)
		{
			PM_SetAnim(parts, BOTH_CHOKE4, SETANIM_FLAG_OVERRIDE);
		}
		else if (pm->ps->stats[STAT_HEALTH] > 30)
		{
			PM_SetAnim(parts, BOTH_CHOKE3, SETANIM_FLAG_OVERRIDE);
		}
		else
		{
			PM_SetAnim(parts, BOTH_CHOKE1, SETANIM_FLAG_OVERRIDE);
		}
	}
	else if (pm->ps->pm_type == PM_JETPACK)
	{
		//jetpacking
	}
	//If the anim is choke3, act like we just went into the air because we aren't in a float
	else if (pm->ps->groundEntityNum != ENTITYNUM_NONE || pm->ps->legsAnim == BOTH_CHOKE3 || pm->ps->legsAnim ==
		BOTH_CHOKE4)
	{
		// we just transitioned into freefall
		if (pm->debugLevel)
		{
			Com_Printf("%i:lift\n", c_pmove);
		}
		// if they aren't in a jumping animation and the ground is a ways away, force into it
		// if we didn't do the trace, the player would be backflipping down staircases
		VectorCopy(pm->ps->origin, point);
		point[2] -= 64;

		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, point, pm->ps->clientNum, pm->tracemask);
		if (trace.fraction == 1.0 || pm->ps->pm_type == PM_FLOAT)
		{
			if (pm->ps->velocity[2] <= 0 && !(pm->ps->pm_flags & PMF_JUMP_HELD))
			{
				PM_SetAnim(SETANIM_LEGS, BOTH_INAIR1, 0);
				pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
			}
			else if (pm->cmd.forwardmove >= 0)
			{
				PM_SetAnim(SETANIM_LEGS, BOTH_JUMP1, SETANIM_FLAG_OVERRIDE);
				pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
			}
			else
			{
				PM_SetAnim(SETANIM_LEGS, BOTH_JUMPBACK1, SETANIM_FLAG_OVERRIDE);
				pm->ps->pm_flags |= PMF_BACKWARDS_JUMP;
			}

			pm->ps->inAirAnim = qtrue;
		}
	}
	else if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK2
		|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START
		|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK
		|| pm->ps->legsAnim == BOTH_FORCEWALLRUNFLIP_START
		|| pm->ps->legsAnim == BOTH_FLIP_LAND)
	{
		//let it stay on this anim
	}
	else if (PM_KnockDownAnimExtended(pm->ps->legsAnim))
	{
		//no in-air anims when in knockdown anim
	}
	//handle NPCs falling to their deaths.
#ifdef _GAME
	else if (pm->ps->clientNum >= MAX_CLIENTS
		&& g_entities[pm->ps->clientNum].NPC
		&& g_entities[pm->ps->clientNum].client
		&& g_entities[pm->ps->clientNum].client->NPC_class != CLASS_DESANN //desann never falls to his death
		&& !PM_NPCNoFallDeath(&g_entities[pm->ps->clientNum])) // (2026-12-14) nor one on a vehicle, nor a fighter
	{
		gentity_t* self = &g_entities[pm->ps->clientNum];
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
		{
			if (pm->ps->stats[STAT_HEALTH] > 0
				&& !(self->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
				&& self->NPC->jumpState != JS_JUMPING
				&& self->NPC->jumpState != JS_LANDING
				&& !(self->NPC->scriptFlags & SCF_NO_FALLTODEATH)
				&& self->NPC->behaviorState != BS_JUMP) //not being scripted to jump
			{
				if (level.time - self->client->respawnTime > 2000 //been in the world for at least 2 seconds
					&& (!self->NPC->timeOfDeath || level.time - self->NPC->timeOfDeath < 1000)
					&& self->think != NPC_RemoveBody
					//Have to do this now because timeOfDeath is used by NPC_RemoveBody to debounce removal checks
					&& !(self->client->ps.fd.forcePowersActive & 1 << FP_LEVITATION))
				{
					if (!FlyingCreature(self) && g_gravity.value > 0)
					{
						if (!(self->flags & FL_UNDYING) && !(self->flags & FL_GODMODE))
						{
							if (1)
							{
								if (!pm->ps->fd.forceJumpZStart || pm->ps->fd.forceJumpZStart > pm->ps->origin[2])
								{
									vec3_t vel = { 0 };

									VectorCopy(pm->ps->velocity, vel);
									float speed = VectorLength(vel);
									if (!speed)
									{
										//damn divide by zero
										speed = 1;
									}
									float time = 400 / speed;
									vel[2] -= 0.5 * time * pm->ps->gravity;
									speed = VectorLength(vel);
									if (!speed)
									{
										//damn divide by zero
										speed = 1;
									}
									time = 400 / speed;
									VectorScale(vel, time, vel);
									VectorAdd(pm->ps->origin, vel, point);

									pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, point, pm->ps->clientNum,
										pm->tracemask);

									if (trace.contents & CONTENTS_LAVA)
									{
										//got out of it
									}
									else if (!trace.allsolid && !trace.startsolid && pm->ps->origin[2] - trace.endpos[2]
										>= 128) //>=128 so we don't die on steps!
									{
										if (trace.fraction == 1.0)
										{
											//didn't hit, we're probably going to die
											if (pm->ps->velocity[2] < 0 && pm->ps->origin[2] - point[2] > 256)
											{
												//going down, into a bottomless pit, apparently
												PM_FallToDeath(self);
											}
										}
										else if (trace.entityNum < ENTITYNUM_NONE
											&& pm->ps->weapon != WP_SABER
											&& (!self || !self->client || self->client->NPC_class != CLASS_BOBAFETT
												&& self->client->NPC_class != CLASS_REBORN
												&& self->client->NPC_class != CLASS_ROCKETTROOPER))
										{
											//Jedi don't scream and die if they're heading for a hard impact
											if (trace.entityNum == ENTITYNUM_WORLD)
											{
												//hit architecture, find impact force
												float dmg = 0.0f;

												VectorCopy(pm->ps->velocity, vel);
												time = Distance(trace.endpos, pm->ps->origin) / VectorLength(vel);
												vel[2] -= 0.5 * time * pm->ps->gravity;

												if (trace.plane.normal[2] > 0.5)
												{
													//use falling damage
													int waterlevel = 0, junk = 0;
													PM_SetWaterLevelAtPoint(trace.endpos, &waterlevel, &junk);
													dmg = PM_CrashLandDelta(vel, waterlevel);
													if (dmg >= 30)
													{
														//there is a minimum fall threshhold
														dmg = PM_DamageForDelta(dmg);
													}
													else
													{
														dmg = 0;
													}
												}
												else
												{
													//use impact damage
													//guestimate
													if (self->client && self->client->ps.fd.forceJumpZStart)
													{
														//we were force-jumping
														if (self->r.currentOrigin[2] >= self->client->ps.fd.
															forceJumpZStart)
														{
															//we landed at same height or higher than we landed
															dmg = 0;
														}
														else
														{
															//FIXME: take off some of it, at least?
															dmg = (self->client->ps.fd.forceJumpZStart - self->r.
																currentOrigin[2]) / 3;
														}
													}
													dmg = 10 * VectorLength(pm->ps->velocity);
													if (pm->ps->clientNum < MAX_CLIENTS)
													{
														dmg /= 2;
													}
													dmg *= 0.01875f; //magic number
												}
												float maxDmg = pm->ps->stats[STAT_HEALTH] > 20
													? pm->ps->stats[STAT_HEALTH]
													: 20;
												//a fall that would do less than 20 points of damage should never make us scream to our deaths
												if (self && self->client && self->client->NPC_class == CLASS_HOWLER)
												{
													//howlers can survive long falls, despire their health
													maxDmg *= 5;
												}
												if (dmg >= pm->ps->stats[STAT_HEALTH]) //armor?
												{
													PM_FallToDeath(self);
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
#endif
	else if (!pm->ps->inAirAnim)
	{
		// if they aren't in a jumping animation and the ground is a ways away, force into it
		// if we didn't do the trace, the player would be backflipping down staircases
		VectorCopy(pm->ps->origin, point);
		point[2] -= 64;

		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, point, pm->ps->clientNum, pm->tracemask);
		if (trace.fraction == 1.0 || pm->ps->pm_type == PM_FLOAT)
		{
			pm->ps->inAirAnim = qtrue;
		}
	}

	if (PM_InRollComplete(pm->ps, pm->ps->legsAnim))
	{
		//Client won't catch an animation restart because it only checks frame against incoming frame, so if you roll when you land after rolling
		//off of something it won't replay the roll anim unless we switch it off in the air. This fixes that.
		PM_SetAnim(SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		pm->ps->inAirAnim = qtrue;
	}

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE && pm_flying != FLY_HOVER)
	{
		PM_SPJumpZStart(pm->ps->origin[2]); // he leaves the ground here (SP: jumpZStart) - PM_SPFallDamage counts from it
	}
	pm->ps->groundEntityNum = ENTITYNUM_NONE;
	pml.groundPlane = qfalse;
	pml.walking = qfalse;
}

#ifdef _GAME
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
#endif

static qboolean BG_InDFA()
{
	if (pm->ps->saberMove == LS_A_JUMP_T__B_)
	{
		return qtrue;
	}
	if (pm->ps->saberMove == LS_A_JUMP_PALP_)
	{
		return qtrue;
	}

	if (pm->ps->saberMove == LS_LEAP_ATTACK)
	{
		return qtrue;
	}

	if (pm->ps->saberMove == LS_LEAP_ATTACK2 || pm->ps->saberMove == LS_JUMPDASH_ATTACK)
	{
		return qtrue;
	}

	if (pm->ps->torsoAnim == saberMoveData[16].animToUse)
	{
		return qtrue;
	}

	if (pm->ps->torsoAnim == 1252)
	{
		return qtrue;
	}

	return qfalse;
}

#ifdef _GAME
static qboolean G_InDFA(const gentity_t* ent)
{
	if (!ent || !ent->client) return qfalse;

	if (ent->client->ps.saberMove == LS_A_JUMP_T__B_
		|| ent->client->ps.saberMove == LS_A_JUMP_PALP_
		|| ent->client->ps.saberMove == LS_A_FLIP_STAB
		|| ent->client->ps.saberMove == LS_LEAP_ATTACK
		|| ent->client->ps.saberMove == LS_LEAP_ATTACK2
		|| ent->client->ps.saberMove == LS_JUMPDASH_ATTACK
		|| ent->client->ps.saberMove == LS_A_FLIP_SLASH
		|| ent->client->ps.saberMove == LS_R_BL2TR)
	{
		return qtrue;
	}

	if (ent->client->ps.torsoAnim == saberMoveData[16].animToUse)
	{
		return qtrue;
	}

	if (ent->client->ps.torsoAnim == 1252)
	{
		return qtrue;
	}

	return qfalse;
}

#endif

/*
=============
PM_GroundTrace
=============
*/
static void PM_GroundTrace(void)
{
	vec3_t point = { 0 };
	trace_t trace = { 0 };
	float minNormal = MIN_WALK_NORMAL;

	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		const bgEntity_t* pEnt = pm_entSelf;

		if (pEnt && pEnt->s.NPC_class == CLASS_VEHICLE)
		{
			minNormal = pEnt->m_pVehicle->m_pVehicleInfo->maxSlope;
		}
	}

	point[0] = pm->ps->origin[0];
	point[1] = pm->ps->origin[1];
	point[2] = pm->ps->origin[2] - 0.25;

	pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, point, pm->ps->clientNum, pm->tracemask);
	pml.groundTrace = trace;

	// do something corrective if the trace starts in a solid...
	if (trace.allsolid)
	{
		if (!PM_CorrectAllSolid(&trace))
			return;
	}

	if (pm->ps->pm_type == PM_FLOAT)
	{
		PM_GroundTraceMissed();
		pml.groundPlane = qfalse;
		pml.walking = qfalse;
		return;
	}

	// if the trace didn't hit anything, we are in free fall
	if (trace.fraction == 1.0)
	{
		PM_GroundTraceMissed();
		pml.groundPlane = qfalse;
		pml.walking = qfalse;
		return;
	}

	// check if getting thrown off the ground
	if ((pm->ps->velocity[2] > 0 && pm->ps->pm_flags & PMF_TIME_KNOCKBACK || pm->ps->velocity[2] > 100) &&
		DotProduct(pm->ps->velocity, trace.plane.normal) > 10)
	{
		if (pm->debugLevel)
		{
			Com_Printf("%i:kickoff\n", c_pmove);
		}
		// go into jump animation
		if (PM_FlippingAnim(pm->ps->legsAnim))
		{
			//we're flipping
		}
		else if (PM_InSpecialJump(pm->ps->legsAnim))
		{
			//special jumps
		}
		else if (PM_InKnockDown(pm->ps))
		{
			//in knockdown
		}
		else if (PM_InRoll(pm->ps))
		{
			//in knockdown
		}
		else if (PM_KickingAnim(pm->ps->legsAnim))
		{
			//in kick
		}
		else
		{
			PM_JumpForDir();
		}

		pm->ps->groundEntityNum = ENTITYNUM_NONE;
		pml.groundPlane = qfalse;
		pml.walking = qfalse;
		return;
	}

	// slopes that are too steep will not be considered onground
	if (trace.plane.normal[2] < minNormal)
	{
		if (pm->debugLevel)
		{
			Com_Printf("%i:steep\n", c_pmove);
		}
		pm->ps->groundEntityNum = ENTITYNUM_NONE;
		pml.groundPlane = qtrue;
		pml.walking = qfalse;
		return;
	}

	pml.groundPlane = qtrue;
	pml.walking = qtrue;

#ifdef _GAME
	if (pm->ps->pm_type == PM_JETPACK && (g_entities[pm->ps->clientNum].client || pm->cmd.buttons & BUTTON_USE))
	{
		//turn off jetpack if we touch the ground.
		Jetpack_Off(&g_entities[pm->ps->clientNum]);
	}
#endif

	// hitting solid ground will end a waterjump
	if (pm->ps->pm_flags & PMF_TIME_WATERJUMP)
	{
		pm->ps->pm_flags &= ~(PMF_TIME_WATERJUMP | PMF_TIME_LAND);
		pm->ps->pm_time = 0;
	}

	if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
	{
		// just hit the ground
		if (pm->debugLevel)
		{
			Com_Printf("%i:Land\n", c_pmove);
		}

		PM_CrashLand();

#ifdef _GAME
		if (trace.entityNum != ENTITYNUM_WORLD
			&& Q_stricmp(g_entities[pm->ps->clientNum].NPC_type, "seeker")
			&& g_entities[pm->ps->clientNum].s.NPC_class != CLASS_VEHICLE
			&& !G_InDFA(&g_entities[pm->ps->clientNum]))
		{
			gentity_t* trEnt = &g_entities[trace.entityNum];

			// Not when the one below is already knocked down: landing on him again (every frame while lying on
			// top of him, after the little throw below) would restart both knockdowns over and over.
			if (trEnt->inuse && trEnt->client && !trEnt->item
				&& trEnt->s.NPC_class != CLASS_SEEKER && trEnt->s.NPC_class != CLASS_VEHICLE && !G_InDFA(trEnt)
				&& trEnt->s.NPC_class != CLASS_RANCOR // (2026-12-15) as SP: the Rancor bucks him off (g_active.c)
				&& !PM_InKnockDown(&trEnt->client->ps))
			{
				vec3_t pushdir = { 0 };
				//Player?
				trEnt->client->ps.legsAnim = trEnt->client->ps.torsoAnim = 0;
				g_entities[pm->ps->clientNum].client->ps.legsAnim = g_entities[pm->ps->clientNum].client->ps.torsoAnim
					=
					0;
				VectorSubtract(g_entities[pm->ps->clientNum].client->ps.origin, trEnt->client->ps.origin, pushdir);
				G_Knockdown(trEnt, &g_entities[pm->ps->clientNum], pushdir, 0, qfalse);
				G_Knockdown(&g_entities[pm->ps->clientNum], trEnt, pushdir, 5, qfalse);
				G_Throw(&g_entities[pm->ps->clientNum], pushdir, 5);
				g_entities[pm->ps->clientNum].client->ps.velocity[2] = 10;
			}
		}
		if (pm->ps->clientNum < MAX_CLIENTS &&
			!pm->ps->m_iVehicleNum &&
			trace.entityNum < ENTITYNUM_WORLD &&
			trace.entityNum >= MAX_CLIENTS &&
			!pm->ps->zoomMode &&
			pm_entSelf)
		{
			//check if we landed on a vehicle
			const gentity_t* trEnt = &g_entities[trace.entityNum];
			if (trEnt->inuse && trEnt->client &&
				trEnt->s.eType == ET_NPC &&
				trEnt->s.NPC_class == CLASS_VEHICLE &&
				!trEnt->client->ps.m_iVehicleNum &&
				trEnt->m_pVehicle &&
				trEnt->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER)
			{
				//it's a vehicle alright, let's board it.. if it's not an atst or ship
				if (!PM_SaberInSpecial(pm->ps->saberMove) &&
					pm->ps->forceHandExtend == HANDEXTEND_NONE &&
					pm->ps->weaponTime <= 0)
				{
					const gentity_t* servEnt = (gentity_t*)pm_entSelf;
					if (level.gametype < GT_TEAM ||
						!trEnt->alliedTeam ||
						trEnt->alliedTeam == servEnt->client->sess.sessionTeam)
					{
						//not belonging to a team, or client is on same team
						trEnt->m_pVehicle->m_pVehicleInfo->Board(trEnt->m_pVehicle, pm_entSelf);
					}
				}
			}
		}
#endif

		// don't do landing time if we were just going down a slope
		if (pml.previous_velocity[2] < -200)
		{
			// don't allow another jump for a little while
			pm->ps->pm_flags |= PMF_TIME_LAND;
			pm->ps->pm_time = 250;
		}
	}

	pm->ps->groundEntityNum = trace.entityNum;
	pm->ps->lastOnGround = pm->cmd.serverTime;

	if (!pm->ps->clientNum)
	{
		//if a player, clear the jumping "flag" so can't double-jump
		pm->ps->fd.forceJumpCharge = 0;
	}

	PM_AddTouchEnt(trace.entityNum);
}

/*
=============
PM_SetWaterLevel
=============
*/
static void PM_SetWaterLevel(void)
{
	vec3_t point = { 0 };

	//
	// get waterlevel, accounting for ducking
	//
	pm->waterlevel = 0;
	pm->watertype = 0;

	point[0] = pm->ps->origin[0];
	point[1] = pm->ps->origin[1];
	point[2] = pm->ps->origin[2] + MINS_Z + 1;
	int cont = pm->pointcontents(point, pm->ps->clientNum);

	if (cont & (MASK_WATER | CONTENTS_LADDER))
	{
		const int sample2 = pm->ps->viewheight - MINS_Z;
		const int sample1 = sample2 / 2;

		pm->watertype = cont;
		pm->waterlevel = 1;
		point[2] = pm->ps->origin[2] + MINS_Z + sample1;
		cont = pm->pointcontents(point, pm->ps->clientNum);
		if (cont & MASK_WATER)
		{
			pm->waterlevel = 2;
			point[2] = pm->ps->origin[2] + MINS_Z + sample2;
			cont = pm->pointcontents(point, pm->ps->clientNum);
			if (cont & MASK_WATER)
			{
				pm->waterlevel = 3;
			}
		}
	}
}

//void PM_SetWaterHeight(void)
//{
//	pm->ps->waterHeightLevel = WHL_NONE;
//	if (pm->waterlevel < 1)
//	{
//		pm->ps->waterheight = pm->ps->origin[2] + DEFAULT_MINS_2 - 4;
//		return;
//	}
//	trace_t trace;
//	vec3_t	top, bottom;
//
//	VectorCopy(pm->ps->origin, top);
//	VectorCopy(pm->ps->origin, bottom);
//	top[2] += pm->gent->client->standheight;
//	bottom[2] += DEFAULT_MINS_2;
//
//	gi.trace(&trace, top, pm->minimum_mins, pm->maximum_maxs, bottom, pm->ps->clientNum, (CONTENTS_WATER | CONTENTS_SLIME), G2_NOCOLLIDE, 0);
//
//	if (trace.startsolid)
//	{//under water
//		pm->ps->waterheight = top[2] + 4;
//	}
//	else if (trace.fraction < 1.0f)
//	{//partially in and partially out of water
//		pm->ps->waterheight = trace.endpos[2] + pm->minimum_mins[2];
//	}
//	else if (trace.contents & (CONTENTS_WATER | CONTENTS_SLIME))
//	{//water is above me
//		pm->ps->waterheight = top[2] + 4;
//	}
//	else
//	{//water is below me
//		pm->ps->waterheight = bottom[2] - 4;
//	}
//	float distFromEyes = (pm->ps->origin[2] + pm->gent->client->standheight) - pm->ps->waterheight;
//
//	if (distFromEyes < 0)
//	{
//		pm->ps->waterHeightLevel = WHL_UNDER;
//	}
//	else if (distFromEyes < 6)
//	{
//		pm->ps->waterHeightLevel = WHL_HEAD;
//	}
//	else if (distFromEyes < 18)
//	{
//		pm->ps->waterHeightLevel = WHL_SHOULDERS;
//	}
//	else if (distFromEyes < pm->gent->client->standheight - 8)
//	{//at least 8 above origin
//		pm->ps->waterHeightLevel = WHL_TORSO;
//	}
//	else
//	{
//		float distFromOrg = pm->ps->origin[2] - pm->ps->waterheight;
//		if (distFromOrg < 6)
//		{
//			pm->ps->waterHeightLevel = WHL_WAIST;
//		}
//		else if (distFromOrg < 16)
//		{
//			pm->ps->waterHeightLevel = WHL_KNEES;
//		}
//		else if (distFromOrg > fabs(pm->minimum_mins[2]))
//		{
//			pm->ps->waterHeightLevel = WHL_NONE;
//		}
//		else
//		{
//			pm->ps->waterHeightLevel = WHL_ANKLES;
//		}
//	}
//}

static qboolean PM_CheckDualForwardJumpDuck(void)
{
	qboolean resized = qfalse;
	if (pm->ps->legsAnim == BOTH_JUMPATTACK6)
	{
		//dynamically reduce bounding box to let character sail over heads of enemies
		if (pm->ps->legsTimer >= 1450
			&& PM_AnimLength((animNumber_t)BOTH_JUMPATTACK6) - pm->ps->legsTimer >= 400
			|| pm->ps->legsTimer >= 400
			&& PM_AnimLength((animNumber_t)BOTH_JUMPATTACK6) - pm->ps->legsTimer >= 1100)
		{
			//in a part of the anim that we're pretty much sideways in, raise up the minimum_mins
			pm->mins[2] = 0;
			pm->ps->pm_flags |= PMF_FIX_MINS;
			resized = qtrue;
		}
	}
	return resized;
}

static void PM_CheckFixMins(void)
{
	if (pm->ps->legsAnim == BOTH_JUMPATTACK6
		&& (pm->ps->legsTimer >= 1450
			&& PM_AnimLength((animNumber_t)BOTH_JUMPATTACK6) - pm->ps->legsTimer >= 400
			|| pm->ps->legsTimer >= 400
			&& PM_AnimLength((animNumber_t)BOTH_JUMPATTACK6) - pm->ps->legsTimer >= 1100))
	{
		//dynamically reduce bounding box to let character sail over heads of enemies
		//in a part of the anim that we're pretty much sideways in, raise up the minimum_mins
		pm->mins[2] = 0;
		pm->ps->pm_flags |= PMF_FIX_MINS;
	}
	else // as SP (g_active.cpp G_CheckClampUcmd / G_FixMins): the bbox goes back down between the two sideways parts too,
		 // not only after the anim - after landing the trace starts in the floor and the player stayed sunk in it
	{
		if (pm->ps->pm_flags & PMF_FIX_MINS)
		{
			//drop the minimum_mins back down
			//do a trace to make sure it's okay
			trace_t trace = { 0 };
			vec3_t end = { 0 }, curMins = { 0 }, curMaxs = { 0 };

			VectorSet(end, pm->ps->origin[0], pm->ps->origin[1], pm->ps->origin[2] + MINS_Z);
			VectorSet(curMins, pm->mins[0], pm->mins[1], 0);
			VectorSet(curMaxs, pm->maxs[0], pm->maxs[1], pm->ps->standheight);

			pm->trace(&trace, pm->ps->origin, curMins, curMaxs, end, pm->ps->clientNum, pm->tracemask);
			if (!trace.allsolid && !trace.startsolid)
			{
				//should never start in solid
				if (trace.fraction >= 1.0f)
				{
					//all clear
					//drop the bottom of my bbox back down
					pm->mins[2] = MINS_Z;
					pm->ps->pm_flags &= ~PMF_FIX_MINS;
				}
				else
				{
					//move me up so the bottom of my bbox will be where the trace ended, at least
					//need to trace up, too
					const float updist = (1.0f - trace.fraction) * -MINS_Z;
					end[2] = pm->ps->origin[2] + updist;
					pm->trace(&trace, pm->ps->origin, curMins, curMaxs, end, pm->ps->clientNum, pm->tracemask);
					if (!trace.allsolid && !trace.startsolid)
					{
						//should never start in solid
						if (trace.fraction >= 1.0f)
						{
							//all clear
							//move me up
							pm->ps->origin[2] += updist;
							//drop the bottom of my bbox back down
							pm->mins[2] = MINS_Z;
							pm->ps->pm_flags &= ~PMF_FIX_MINS;
						}
						else
						{
							//crap, no room to expand, so just crouch us
							if (pm->ps->legsAnim != BOTH_JUMPATTACK6 && pm->ps->legsAnim != BOTH_GRIEVOUS_LUNGE
								|| pm->ps->legsTimer <= 200)
							{
								//at the end of the anim, and we can't leave ourselves like this
								//so drop the maximum_maxs, put the minimum_mins back and move us up
								pm->maxs[2] += MINS_Z;
								pm->ps->origin[2] -= MINS_Z;
								pm->mins[2] = MINS_Z;
								//this way we'll be in a crouch when we're done
								if (pm->ps->legsAnim == BOTH_JUMPATTACK6 || pm->ps->legsAnim == BOTH_GRIEVOUS_LUNGE)
								{
									pm->ps->legsTimer = pm->ps->torsoTimer = 0;
								}
								pm->ps->pm_flags |= PMF_DUCKED;
								pm->ps->pm_flags &= ~PMF_FIX_MINS;
							}
						}
					} //crap, stuck
				}
			} //crap, stuck!
			else
			{// the trace starts in the floor (the raised bbox sank into it): try the full bbox one step up
				vec3_t up = { 0 }, fullMins = { 0 }, fullMaxs = { 0 };

				VectorSet(up, pm->ps->origin[0], pm->ps->origin[1], pm->ps->origin[2] - MINS_Z);
				VectorSet(fullMins, pm->mins[0], pm->mins[1], MINS_Z);
				VectorSet(fullMaxs, pm->maxs[0], pm->maxs[1], pm->ps->standheight);
				pm->trace(&trace, up, fullMins, fullMaxs, up, pm->ps->clientNum, pm->tracemask);
				if (!trace.allsolid && !trace.startsolid)
				{
					pm->ps->origin[2] = up[2];
					pm->mins[2] = MINS_Z;
					pm->ps->pm_flags &= ~PMF_FIX_MINS;
				}
			}
		}
	}
}

static qboolean PM_CanStand(void)
{
	qboolean canStand = qtrue;
	trace_t trace = { 0 };

	const vec3_t lineMins = { -5.0f, -5.0f, -2.5f };
	const vec3_t lineMaxs = { 5.0f, 5.0f, 0.0f };

	for (float x = pm->mins[0] + 5.0f; canStand && x <= pm->maxs[0] - 5.0f; x += 10.0f)
	{
		for (float y = pm->mins[1] + 5.0f; y <= pm->maxs[1] - 5.0f; y += 10.0f)
		{
			vec3_t start = { 0 }, end = { 0 }; //
			VectorSet(start, x, y, pm->maxs[2]);
			VectorSet(end, x, y, pm->ps->standheight);

			VectorAdd(start, pm->ps->origin, start);
			VectorAdd(end, pm->ps->origin, end);

			pm->trace(&trace, start, lineMins, lineMaxs, end, pm->ps->clientNum, pm->tracemask);
			if (trace.allsolid || trace.fraction < 1.0f)
			{
				canStand = qfalse;
				break;
			}
		}
	}

	return canStand;
}

// MovieDuels (the team, 2026-12-13): MP keeps the standing eye height in a roll, and after one for as long as the
// player cannot stand up (PMF_ROLLING stays: he crawls on without being ducked). Rolled into a vent, the eye point
// was inside the ceiling for the whole crawl, and the third person camera - it starts at the eye point - came out
// above the vent, outside the map. Under a ceiling too low to stand under, the eye is at the crouch height, as when
// ducking in. (Call with pm->maxs[2] at the crouch height.)
static int PM_RollViewHeight(void)
{
	return PM_CanStand() ? DEFAULT_VIEWHEIGHT : CROUCH_VIEWHEIGHT;
}

/*
==============
PM_CheckDuck

Sets minimum_mins, maximum_maxs, and pm->ps->viewheight
==============
*/
qboolean PM_GettingUpFromKnockDown(const float standheight, const float crouchheight);

static void PM_CheckDuck(void)
{
	if (pm->ps->m_iVehicleNum > 0 && pm->ps->m_iVehicleNum < ENTITYNUM_NONE)
	{
		//riding a vehicle or are a vehicle
		pm->ps->pm_flags &= ~PMF_DUCKED;
		pm->ps->pm_flags &= ~PMF_ROLLING;

		if (pm->ps->clientNum >= MAX_CLIENTS)
		{
			return;
		}

		if (pm_entVeh && pm_entVeh->m_pVehicle &&
			(pm_entVeh->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
				pm_entVeh->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL))
		{
			trace_t solidTr = { 0 };

			pm->mins[0] = -16;
			pm->mins[1] = -16;
			pm->mins[2] = MINS_Z;

			pm->maxs[0] = 16;
			pm->maxs[1] = 16;
			pm->maxs[2] = pm->ps->standheight;
			pm->ps->viewheight = DEFAULT_VIEWHEIGHT;

			pm->trace(&solidTr, pm->ps->origin, pm->mins, pm->maxs, pm->ps->origin, pm->ps->m_iVehicleNum,
				pm->tracemask);
			if (solidTr.startsolid || solidTr.allsolid || solidTr.fraction != 1.0f)
			{
				//whoops, can't fit here. Down to 0!
				VectorClear(pm->mins);
				VectorClear(pm->maxs);
#ifdef _GAME
				{
					const gentity_t* me = &g_entities[pm->ps->clientNum];
					if (me->inuse && me->client)
					{
						//yeah, this is a really terrible hack.
						me->client->solidHack = level.time + 200;
					}
				}
#endif
			}
		}
	}
	else
	{
		if (pm->ps->clientNum < MAX_CLIENTS)
		{
			if (pm->ps->pm_flags & PMF_DUCKED)
			{
				pm->maxs[2] = pm->ps->crouchheight;
				pm->maxs[1] = 8;
				pm->maxs[0] = 8;
				pm->mins[1] = -8;
				pm->mins[0] = -8;
			}
			else if (!(pm->ps->pm_flags & PMF_DUCKED))
			{
				pm->maxs[2] = pm->ps->standheight - 8;
				pm->maxs[1] = 8;
				pm->maxs[0] = 8;
				pm->mins[1] = -8;
				pm->mins[0] = -8;
			}
		}

		if (PM_CheckDualForwardJumpDuck())
		{
			//special anim resizing us
		}
		else
		{
			PM_CheckFixMins();

			if (!pm->mins[2])
			{
				pm->mins[2] = MINS_Z;
			}
		}

		if (pm->ps->pm_type == PM_DEAD && pm->ps->clientNum < MAX_CLIENTS)
		{
			pm->maxs[2] = -8;
			pm->ps->viewheight = DEAD_VIEWHEIGHT;
			return;
		}

		if (BG_InRoll(pm->ps, pm->ps->legsAnim) && !PM_KickingAnim(pm->ps->legsAnim))
		{
			pm->maxs[2] = pm->ps->crouchheight; //CROUCH_MAXS_2;
			pm->ps->viewheight = PM_RollViewHeight();
			pm->ps->pm_flags &= ~PMF_DUCKED;
			pm->ps->pm_flags |= PMF_ROLLING;
			return;
		}
		if (pm->ps->pm_flags & PMF_ROLLING)
		{
			if (PM_CanStand())
			{
				pm->maxs[2] = pm->ps->standheight;
				pm->ps->userInt3 &= ~(1 << FLAG_DODGEROLL);
				pm->ps->pm_flags &= ~PMF_ROLLING;
			}
		}
		else if (PM_GettingUpFromKnockDown(pm->ps->standheight, pm->ps->crouchheight))
		{
			//we're attempting to get up from a knockdown.
			pm->ps->viewheight = pm->ps->crouchheight + STANDARD_VIEWHEIGHT_OFFSET;
			return;
		}
		else if (PM_InKnockDown(pm->ps))
		{
			//forced crouch
			pm->maxs[2] = pm->ps->crouchheight;
			pm->ps->viewheight = pm->ps->crouchheight + STANDARD_VIEWHEIGHT_OFFSET;
			pm->ps->pm_flags |= PMF_DUCKED;
			return;
		}
		else if (pm->cmd.upmove < 0 ||
			pm->ps->forceHandExtend == HANDEXTEND_KNOCKDOWN ||
			pm->ps->forceHandExtend == HANDEXTEND_PRETHROWN ||
			pm->ps->forceHandExtend == HANDEXTEND_POSTTHROWN)
		{
			// duck
			pm->ps->pm_flags |= PMF_DUCKED;
		}
		else
		{
			// stand up if possible
			if (pm->ps->pm_flags & PMF_DUCKED)
			{
				if (PM_CanStand())
				{
					pm->maxs[2] = pm->ps->standheight;
					pm->ps->pm_flags &= ~PMF_DUCKED;
				}
			}
		}
	}

	if (pm->ps->pm_flags & PMF_DUCKED)
	{
		pm->maxs[2] = pm->ps->crouchheight; //CROUCH_MAXS_2;
		pm->ps->viewheight = CROUCH_VIEWHEIGHT;
	}
	else if (pm->ps->pm_flags & PMF_ROLLING)
	{
		pm->maxs[2] = pm->ps->crouchheight; //CROUCH_MAXS_2;
		pm->ps->viewheight = PM_RollViewHeight();
	}
	else
	{
		pm->maxs[2] = pm->ps->standheight; //DEFAULT_MAXS_2;
		pm->ps->viewheight = DEFAULT_VIEWHEIGHT;
	}

	// SJE: creature/droid player classes: the width of their SP .npc file and a view height from their own height
	// (as SP: viewheight = standheight / crouchheight + STANDARD_VIEWHEIGHT_OFFSET; the heights come from ClientSpawn,
	// ps.standheight / ps.crouchheight). From ps.botclass, so server and client prediction agree.
	if (pm->ps->clientNum < MAX_CLIENTS && pm->gametype != GT_SIEGE)
	{
		float halfWidth = 0.0f;
		int standheight = 0, crouchheight = 0;

		if (BG_ClassCreatureSize(pm->ps->botclass, &halfWidth, &standheight, &crouchheight))
		{
			pm->mins[0] = pm->mins[1] = -halfWidth;
			pm->maxs[0] = pm->maxs[1] = halfWidth;
			pm->ps->viewheight = (pm->ps->pm_flags & PMF_DUCKED ? pm->ps->crouchheight : pm->ps->standheight) +
				STANDARD_VIEWHEIGHT_OFFSET;
		}
	}
}

//===================================================================

/*
==============
PM_Use

Generates a use event
==============
*/
#define USE_DELAY 2000

static void PM_Use(void)
{
	if (pm->ps->useTime > 0)
		pm->ps->useTime -= 100; //pm->cmd.msec;

	if (pm->ps->useTime > 0)
	{
		return;
	}

	if (!(pm->cmd.buttons & BUTTON_USE))
	{
		pm->useEvent = 0;
		pm->ps->useTime = 0;
		return;
	}

	pm->useEvent = EV_USE;
	pm->ps->useTime = USE_DELAY;
}

qboolean PM_SaberWalkAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_WALK1_VADER:
	case BOTH_WALK1_GALEN:
	case BOTH_WALK1_CAL:
	case BOTH_WALK1_GRIEV:
	case BOTH_WALK1_DOOKU:
	case BOTH_WALK1_MAUL:
	case BOTH_WALK1_MDA:
	case BOTH_WALK1_MDA_PAL:
	case BOTH_WALK1_MDA_BDROID:
	case BOTH_WALK2_VADER:
	case BOTH_WALK2_GALEN:
	case BOTH_WALK2_OBI3:
	case BOTH_WALK2_REN:
	case BOTH_WALK2_BDROID:
	case BOTH_WALK2_CAL:
	case BOTH_WALK2_GRIEV:
	case BOTH_WALK2_DOOKU:
	case BOTH_WALK2_YODA:
	case BOTH_WALK_STAFF_MAUL:
	case BOTH_WALKBACK1_VADER:
	case BOTH_WALKBACK1_GRIEV:
	case BOTH_WALKBACK2_YODA:
	case BOTH_WALKBACK2_GRIEV:
	case BOTH_WALKBACK_STAFF_MAUL:
	case BOTH_WALKBACK_DUAL_GALEN:
	case BOTH_WALKBACK_DUAL_MAUL:
	case BOTH_WALK1_STICK_YODA:
	case BOTH_WALK1_KYLE:
	case BOTH_WALK1_LUKE:
	case BOTH_WALK_DUAL_ANI:
	case BOTH_WALK_DUAL_GALEN:
	case BOTH_WALK_DUAL_MAUL:
	case BOTH_WALK2_BEN:
	case BOTH_WALK_DUAL_MD9:
	case BOTH_WALK1:
	case BOTH_WALK2:
	case BOTH_WALK2B: //# Normal walk with saber
	case BOTH_WALK_STAFF: //# Normal walk with staff
	case BOTH_WALK_DUAL: //# Normal walk with staff
	case BOTH_WALKBACK1: //# Walk1 backwards
	case BOTH_WALKBACK2: //# Walk2 backwards
	case BOTH_WALKBACK_STAFF: //# Walk backwards with staff
	case BOTH_WALKBACK_DUAL: //# Walk backwards with dual
	case BOTH_VADERWALK1:
	case BOTH_VADERWALK2:
	case BOTH_MENUIDLE1:
	case BOTH_PARRY_WALK:
	case BOTH_PARRY_WALK_DUAL:
	case BOTH_PARRY_WALK_STAFF:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_WindAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_WIND:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_WalkingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_WALK1_MDA:
	case BOTH_WALK1_MDA_PAL:
	case BOTH_WALK1_MDA_BDROID:
	case BOTH_WALK1_VADER:
	case BOTH_WALK1_GALEN:
	case BOTH_WALK1_CAL:
	case BOTH_WALK1_GRIEV:
	case BOTH_WALK1_DOOKU:
	case BOTH_WALK1_MAUL:
	case BOTH_WALK2_VADER:
	case BOTH_WALK2_GALEN:
	case BOTH_WALK2_OBI3:
	case BOTH_WALK2_REN:
	case BOTH_WALK2_BDROID:
	case BOTH_WALK2_CAL:
	case BOTH_WALK2_GRIEV:
	case BOTH_WALK2_DOOKU:
	case BOTH_WALK2_YODA:
	case BOTH_WALK_STAFF_MAUL:
	case BOTH_WALKBACK1_VADER:
	case BOTH_WALKBACK1_GRIEV:
	case BOTH_WALKBACK2_YODA:
	case BOTH_WALKBACK2_GRIEV:
	case BOTH_WALKBACK_STAFF_MAUL:
	case BOTH_WALKBACK_DUAL_GALEN:
	case BOTH_WALKBACK_DUAL_MAUL:
	case BOTH_WALK1_STICK_YODA:
	case BOTH_WALKBACK_PISTOL:
	case BOTH_WALKBACK_BLASTER:
	case BOTH_WALKBACK_HEAVY:
	case BOTH_WALKBACK_GRENADE:
	case BOTH_WALKBACK_DUALPISTOL:
	case BOTH_WALK_BAZOOKA:
	case BOTH_WALK_BLASTER:
	case BOTH_WALK_DOUBLE_PISTOL:
	case BOTH_WALK_GRENADE:
	case BOTH_WALK_HEAVY:
	case BOTH_WALK_MINIGUN:
	case BOTH_WALK_PISTOL:
	case BOTH_WALK1_LUKE:
	case BOTH_WALK1_KYLE:
	case BOTH_WALK_DUAL_ANI:
	case BOTH_WALK_DUAL_GALEN:
	case BOTH_WALK_DUAL_MAUL:
	case BOTH_WALK2_BEN:
	case BOTH_WALK_DUAL_MD9:
	case BOTH_WALK10_MD9:
	case BOTH_WALK9_MD9:
	case BOTH_WALK8_MD9:
	case BOTH_WALK1: //# Normal walk
	case BOTH_WALK1TALKCOMM1:
	case BOTH_WALK2: //# Normal walk with saber
	case BOTH_WALK2B: //# Normal walk with saber
	case BOTH_WALK3:
	case BOTH_WALK4:
	case BOTH_WALK5: //# Tavion taunting Kyle (cin 22)
	case BOTH_WALK6: //# Slow walk for Luke (cin 12)
	case BOTH_WALK7: //# Fast walk
	case BOTH_WALK8: //# pistolwalk
	case BOTH_WALK9: //# riflewalk
	case BOTH_WALK10: //# grenadewalk
	case BOTH_WALK_STAFF: //# Normal walk with staff
	case BOTH_WALK_DUAL: //# Normal walk with staff
	case BOTH_WALKBACK1: //# Walk1 backwards
	case BOTH_WALKBACK2: //# Walk2 backwards
	case BOTH_WALKBACK_STAFF: //# Walk backwards with staff
	case BOTH_WALKBACK_DUAL: //# Walk backwards with dual
	case SBD_WALKBACK_NORMAL:
	case SBD_WALKBACK_WEAPON:
	case SBD_WALK_WEAPON:
	case SBD_WALK_NORMAL:
		// SP: the walked side steps (MD9 PR #27)
	case BOTH_STRAFE_LEFT1:
	case BOTH_STRAFE_RIGHT1:
	case BOTH_STRAFE_LEFT2:
	case BOTH_STRAFE_RIGHT2:
	case BOTH_STRAFE_LEFT_BLASTER:
	case BOTH_STRAFE_RIGHT_BLASTER:
	case BOTH_STRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_STRAFE_RIGHT_DOUBLE_PISTOL:
	case BOTH_STRAFE_LEFT_HEAVY:
	case BOTH_STRAFE_RIGHT_HEAVY:
	case BOTH_STRAFE_LEFT_PISTOL:
	case BOTH_STRAFE_RIGHT_PISTOL:
	case BOTH_VADERWALK1:
	case BOTH_VADERWALK2:
	case BOTH_MENUIDLE1:
	case BOTH_PARRY_WALK:
	case BOTH_PARRY_WALK_DUAL:
	case BOTH_PARRY_WALK_STAFF:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_RunningAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_RUN1_YODA:
	case BOTH_RUN1_VADER:
	case BOTH_RUN1_PAL:
	case BOTH_RUN1_MAUL:
	case BOTH_RUN1_BDROID:
	case BOTH_RUN1_GRIEV:
	case BOTH_SPRINT_VADER:
	case BOTH_SPRINT_BDROID:
	case BOTH_SPRINT_GRIEV:
	case BOTH_SPRINT_PAL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
	case BOTH_SPRINT_STAFF_LIGHTSABER:
	case BOTH_SPRINT_DUAL_LIGHTSABER:
	case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
	case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
	case BOTH_SPRINT_BAZOOKA:
	case BOTH_SPRINT_BAZOOKA_BDROID:
	case BOTH_SPRINT_BLASTER:
	case BOTH_SPRINT_DOUBLE_PISTOL:
	case BOTH_SPRINT_DOUBLE_PISTOL_BDROID:
	case BOTH_SPRINT_GRENADE:
	case BOTH_SPRINT_GRENADE_BDROID:
	case BOTH_SPRINT_HEAVY:
	case BOTH_SPRINT_HEAVY_BDROID:
	case BOTH_SPRINT_MINIGUN:
	case BOTH_SPRINT_MINIGUN_BDROID:
	case BOTH_SPRINT_PISTOL:
	case BOTH_SPRINT_PISTOL_BDROID:
	case BOTH_RUN2_YODA:
	case BOTH_RUN_STAFF_MAUL:
	case BOTH_RUN_STAFF_BDROID:
	case BOTH_RUNBACK1_VADER:
	case BOTH_RUNBACK2_YODA:
	case BOTH_RUNBACK2_GALEN:
	case BOTH_RUNBACK2_GRIEV:
	case BOTH_RUNBACK_DUAL_GALEN:
	case BOTH_RUNBACK_STAFF_MAUL:
	case BOTH_RUNBACK_PISTOL:
	case BOTH_RUNBACK_BLASTER:
	case BOTH_RUNBACK_HEAVY:
	case BOTH_RUNBACK_GRENADE:
	case BOTH_RUNBACK_DUALPISTOL:
	case BOTH_JOG_BAZOOKA:
	case BOTH_JOG_BAZOOKA_GALEN:
	case BOTH_JOG_BLASTER:
	case BOTH_JOG_BLASTER_GALEN:
	case BOTH_JOG_DOUBLE_PISTOL:
	case BOTH_JOG_DOUBLE_PISTOL_GALEN:
	case BOTH_JOG_GRENADE:
	case BOTH_JOG_GRENADE_GALEN:
	case BOTH_JOG_HEAVY:
	case BOTH_JOG_HEAVY_GALEN:
	case BOTH_JOG_MINIGUN:
	case BOTH_JOG_MINIGUN_GALEN:
	case BOTH_JOG_PISTOL:
	case BOTH_JOG_PISTOL_GALEN:
	case BOTH_RUN_BLASTER:
	case BOTH_RUN_DOUBLE_PISTOL:
	case BOTH_RUN_HEAVY:
	case BOTH_RUN_MINIGUN:
	case BOTH_RUN_PISTOL:
	case BOTH_RUN1_ANI:
	case BOTH_RUN2_ANI:
	case BOTH_RUN2_GALEN:
	case BOTH_RUN2_OBI3:
	case BOTH_RUN2_REN:
	case BOTH_RUN2_BDROID:
	case BOTH_RUN2_CAL:
	case BOTH_RUN2_GRIEV:
	case BOTH_RUN2_DOOKU:
	case BOTH_RUN_DUAL_ANI:
	case BOTH_RUN_DUAL_GALEN:
	case BOTH_RUN_DUAL_BDROID:
	case BOTH_RUN_STAFF_ANI:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_ANI:
	case BOTH_SPRINT_STAFF_LIGHTSABER_ANI:
	case BOTH_SPRINT_STAFF_LIGHTSABER_GALEN:
	case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL:
	case BOTH_RUNBACK_DUAL_MD9:
	case BOTH_RUN1:
	case BOTH_RUN2:
	case BOTH_RUN3:
	case BOTH_RUN3_MP:
	case BOTH_RUN4:
	case BOTH_RUN5:
	case BOTH_RUN6:
	case BOTH_RUN7:
	case BOTH_RUN8:
	case BOTH_RUN9:
	case BOTH_RUN10:
	case BOTH_SPRINT:
	case BOTH_SPRINT_SABER:
	case BOTH_SPRINT_MP:
	case BOTH_SPRINT_SABER_MP:
	case SBD_RUNBACK_NORMAL:
	case SBD_RUNING_WEAPON:
	case SBD_RUNBACK_WEAPON:
	case BOTH_RUN_STAFF:
	case BOTH_RUN_DUAL:
	case BOTH_RUNBACK1:
	case BOTH_RUNBACK2:
	case BOTH_RUNBACK_STAFF:
	case BOTH_RUNBACK_DUAL:
	case BOTH_RUN1START: //# Start into full run1
	case BOTH_RUN1STOP: //# Stop from full run1
	case BOTH_RUNSTRAFE_LEFT1: //# Sidestep left: should loop
	case BOTH_RUNSTRAFE_RIGHT1: //# Sidestep right: should loop
		// SP: the run side steps (MD9 PR #27)
	case BOTH_RUNSTRAFE_LEFT2:
	case BOTH_RUNSTRAFE_RIGHT2:
	case BOTH_RUNSTRAFE_LEFT_BLASTER:
	case BOTH_RUNSTRAFE_RIGHT_BLASTER:
	case BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_RUNSTRAFE_RIGHT_DOUBLE_PISTOL:
	case BOTH_RUNSTRAFE_LEFT_HEAVY:
	case BOTH_RUNSTRAFE_RIGHT_HEAVY:
	case BOTH_RUNSTRAFE_LEFT_PISTOL:
	case BOTH_RUNSTRAFE_RIGHT_PISTOL:
	case BOTH_RUNINJURED1:
	case BOTH_VADERRUN1:
	case BOTH_VADERRUN2:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SwimmingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SWIM_IDLE1: //# Swimming Idle 1
	case BOTH_SWIMFORWARD: //# Swim forward loop
	case BOTH_SWIMBACKWARD: //# Swim backward loop
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_RollingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_ROLL_F: //# Roll forward
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B: //# Roll backward
	case BOTH_ROLL_L: //# Roll left
	case BOTH_ROLL_R: //# Roll right
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_WalkingOrRunningAnim(const int anim)
{
	//mainly for checking if we can guard well
	if (PM_WalkingAnim(anim)
		|| PM_RunningAnim(anim)
		|| PM_RollingAnim(anim)
		|| PM_SaberWalkAnim(anim))
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_StandingidleAnim(const int anim)
{
	//NOTE: does not check idles or special (cinematic) stands
	switch (anim)
	{
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_SABERFAST_STANCE_JKA:
	case BOTH_SABERFAST_STANCE_JKA_ANI:
	case BOTH_SABERFAST_STANCE_JKA_BEN:
	case BOTH_SABERFAST_STANCE_JKA_VADER:
	case BOTH_SABERFAST_STANCE_JKA_PAL:
	case BOTH_SABERFAST_STANCE_JKA_DOOKU:
	case BOTH_SABERFAST_STANCE_JKA_MAUL:
	case BOTH_SABERFAST_STANCE_JKA_LUKE:
	case BOTH_SABERFAST_STANCE_JKA_MACE:
	case BOTH_SABERFAST_STANCE_JKA_OBI:
	case BOTH_SABERFAST_STANCE_JKA_KOTOR:
	case BOTH_SABERFAST_STANCE_JKA_DF2:
	case BOTH_SABERFAST_STANCE_JKA_OBI3:
	case BOTH_SABERFAST_STANCE_JKA_REN:
	case BOTH_SABERFAST_STANCE_JKA_REY:
	case BOTH_SABERFAST_STANCE_JKA_CAL:
	case BOTH_SABERSLOW_STANCE_JKA:
	case BOTH_SABERSLOW_STANCE_JKA_ANI:
	case BOTH_SABERSLOW_STANCE_JKA_BEN:
	case BOTH_SABERSLOW_STANCE_JKA_VADER:
	case BOTH_SABERSLOW_STANCE_JKA_GALEN:
	case BOTH_SABERSLOW_STANCE_JKA_LUKE:
	case BOTH_SABERSLOW_STANCE_JKA_GON:
	case BOTH_SABERSLOW_STANCE_JKA_OBI:
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
	case BOTH_SABERSLOW_STANCE_JKA_DF2:
	case BOTH_SABERSLOW_STANCE_JKA_OBI3:
	case BOTH_SABERSLOW_STANCE_JKA_REN:
	case BOTH_SABERSLOW_STANCE_JKA_REY:
	case BOTH_SABERSLOW_STANCE_JKA_PAL:
	case BOTH_SABERSLOW_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERSTAFF_STANCE_JKA_MD:
	case BOTH_SABERSTAFF_STANCE_JKA_KOTOR:
	case BOTH_SABERSTAFF_STANCE_JKA_DF2:
	case BOTH_SABERSTAFF_STANCE_JKA_BDROID:
	case BOTH_SABERSTAFF_STANCE_JKA_CAL:
	case BOTH_SABERSTAFF_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_WALK_STANCE:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA_GALEN:
	case BOTH_SABERDUAL_STANCE_JKA_MD:
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
	case BOTH_SABERDUAL_STANCE_JKA_DF2:
	case BOTH_SABERDUAL_STANCE_JKA_CAL:
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
	case BOTH_SABERDUAL_STANCE_JKA_PAL:
	case BOTH_SABERDUAL_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_BEN:
	case BOTH_SABERTAVION_STANCE_JKA_YODA:
	case BOTH_SABERTAVION_STANCE_JKA_VADER:
	case BOTH_SABERTAVION_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_MACE:
	case BOTH_SABERTAVION_STANCE_JKA_DF2:
	case BOTH_SABERTAVION_STANCE_JKA_OBI3:
	case BOTH_SABERTAVION_STANCE_JKA_REN:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERDESANN_STANCE_JKA_ANI:
	case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
	case BOTH_SABERDESANN_STANCE_JKA_MACE:
	case BOTH_SABERDESANN_STANCE_JKA_DF2:
	case BOTH_SABERDESANN_STANCE_JKA_CAL:
	case BOTH_STAND1_BDROID:
	case BOTH_STAND1IDLE1_YODA:
	case BOTH_STAND1IDLE1_VADER:
	case BOTH_STAND1IDLE1_GALEN:
	case BOTH_STAND1IDLE1_JANGO:
	case BOTH_STAND1IDLE1_BDROID:
	case BOTH_STAND1IDLE1_CAL:
	case BOTH_STAND1IDLE1_GRIEV:
	case BOTH_STAND1IDLE1_PAL:
	case BOTH_STAND1IDLE1_MAUL:
	case BOTH_STAND9IDLE1_ANI:
	case BOTH_STAND9IDLE1_MD:
	case BOTH_STAND2IDLE1_ANI:
	case BOTH_STAND2IDLE1_VADER:
	case BOTH_STAND2IDLE1_GALEN:
	case BOTH_STAND2IDLE1_LUKE:
	case BOTH_STAND2IDLE1_GON:
	case BOTH_STAND2IDLE1_MACE:
	case BOTH_STAND2IDLE1_OBI:
	case BOTH_STAND2IDLE1_KOTOR:
	case BOTH_STAND2IDLE1_DF2:
	case BOTH_STAND2IDLE1_OBI3:
	case BOTH_STAND2IDLE1_REN:
	case BOTH_STAND2IDLE1_REY:
	case BOTH_STAND2IDLE1_PAL:
	case BOTH_STAND3IDLE1_BDROID:
	case BOTH_STAND3IDLE1_JANGO:
	case BOTH_ATTACK3_BDROID:
	case BOTH_STANDYODA_STICK:
	case BOTH_STANDYODAIDLE_STICK:
	case BOTH_STANDYODAIDLE_STICK_YODA:
	case TORSO_WEAPONIDLE2_JANGO:
	case TORSO_WEAPONIDLE2_CLO:
	case TORSO_WEAPONIDLE2_REB:
	case TORSO_WEAPONIDLE2P:
	case TORSO_WEAPONIDLE3_BDROID:
	case TORSO_WEAPONIDLE4_BDROID:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STAND1_REELO:
	case BOTH_STAND5_REELO:
	case BOTH_STAND5_MD9:
	case TORSO_WEAPONIDLE2_MD9:
	case BOTH_SABER_REY_STANCE_MD9:
	case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
	case BOTH_SABEREADY_STANCE_MD9:
	case BOTH_SABERSTAFF_STANCE_ALT_MD9:
	case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
	case BOTH_SABERYODA_STANCE_MD9:
	case BOTH_STANDMELEE:
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERSTANCE_STANCE: //similar to stand2
	case BOTH_SABERYODA_STANCE: //YODA saber style
	case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
	case BOTH_SABERDUAL_STANCE_ALT: //alt dual
	case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
	case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
	case BOTH_SABEROBI_STANCE: //obiwan
	case BOTH_SABEREADY_STANCE: //ready
	case BOTH_SABER_REY_STANCE: //rey
	case BOTH_STAND1:
	case BOTH_STAND1IDLE1:
	case BOTH_STAND2:
	case BOTH_STAND2IDLE1:
	case BOTH_STAND2IDLE2:
	case BOTH_STAND3:
	case BOTH_GUARD_IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_STAND3IDLE1:
	case BOTH_STAND4:
	case BOTH_STAND5:
	case BOTH_STAND5IDLE1:
	case BOTH_ATTACK3:
	case BOTH_ATTACK5:
	case BOTH_ATTACK6:
	case BOTH_MENUIDLE1:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE4:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void PM_AnglesForSlope(const float yaw, const vec3_t slope, vec3_t angles)
{
	vec3_t nvf = { 0 }, ovf = { 0 }, ovr = { 0 }, new_angles = { 0 };

	VectorSet(angles, 0, yaw, 0);
	AngleVectors(angles, ovf, ovr, NULL);

	vectoangles(slope, new_angles);
	const float pitch = new_angles[PITCH] + 90;
	new_angles[ROLL] = new_angles[PITCH] = 0;

	AngleVectors(new_angles, nvf, NULL, NULL);

	float mod = DotProduct(nvf, ovr);

	if (mod < 0)
		mod = -1;
	else
		mod = 1;

	const float dot = DotProduct(nvf, ovf);

	angles[YAW] = 0;
	angles[PITCH] = dot * pitch;
	angles[ROLL] = (1 - Q_fabs(dot)) * pitch * mod;
}

static void PM_FootSlopeTrace(float* p_diff, float* p_interval)
{
	vec3_t footLOrg = { 0 }, footROrg = { 0 }, footLBot = { 0 }, footRBot = { 0 };
	vec3_t footLPoint = { 0 }, footRPoint = { 0 };
	vec3_t footMins = { 0 }, footMaxs = { 0 };
	vec3_t footLSlope = { 0 }, footRSlope = { 0 };

	trace_t trace = { 0 };

	mdxaBone_t boltMatrix = { 0 };
	vec3_t G2Angles = { 0 };

	VectorSet(G2Angles, 0, pm->ps->viewangles[YAW], 0);

	const float interval = 4; //?

	trap->G2API_GetBoltMatrix(pm->ghoul2, 0, pm->g2Bolts_LFoot, &boltMatrix, G2Angles, pm->ps->origin,
		pm->cmd.serverTime, NULL, pm->modelScale);
	footLPoint[0] = boltMatrix.matrix[0][3];
	footLPoint[1] = boltMatrix.matrix[1][3];
	footLPoint[2] = boltMatrix.matrix[2][3];

	trap->G2API_GetBoltMatrix(pm->ghoul2, 0, pm->g2Bolts_RFoot, &boltMatrix, G2Angles, pm->ps->origin,
		pm->cmd.serverTime, NULL, pm->modelScale);
	footRPoint[0] = boltMatrix.matrix[0][3];
	footRPoint[1] = boltMatrix.matrix[1][3];
	footRPoint[2] = boltMatrix.matrix[2][3];

	//get these on the cgame and store it, save ourselves a ghoul2 construct skel call
	VectorCopy(footLPoint, footLOrg);
	VectorCopy(footRPoint, footROrg);

	//step 2: adjust foot tag z height to bottom of bbox+1
	footLOrg[2] = pm->ps->origin[2] + pm->mins[2] + 1;
	footROrg[2] = pm->ps->origin[2] + pm->mins[2] + 1;
	VectorSet(footLBot, footLOrg[0], footLOrg[1], footLOrg[2] - interval * 10);
	VectorSet(footRBot, footROrg[0], footROrg[1], footROrg[2] - interval * 10);

	//step 3: trace down from each, find difference
	VectorSet(footMins, -3, -3, 0);
	VectorSet(footMaxs, 3, 3, 1);

	pm->trace(&trace, footLOrg, footMins, footMaxs, footLBot, pm->ps->clientNum, pm->tracemask);
	VectorCopy(trace.endpos, footLBot);
	VectorCopy(trace.plane.normal, footLSlope);

	pm->trace(&trace, footROrg, footMins, footMaxs, footRBot, pm->ps->clientNum, pm->tracemask);
	VectorCopy(trace.endpos, footRBot);
	VectorCopy(trace.plane.normal, footRSlope);

	const float diff = footLBot[2] - footRBot[2];

	if (p_diff != NULL)
	{
		*p_diff = diff;
	}
	if (p_interval != NULL)
	{
		*p_interval = interval;
	}
}

qboolean PM_InSlopeAnim(const int anim)
{
	switch (anim)
	{
	case LEGS_LEFTUP1: //# On a slope with left foot 4 higher than right
	case LEGS_LEFTUP2: //# On a slope with left foot 8 higher than right
	case LEGS_LEFTUP3: //# On a slope with left foot 12 higher than right
	case LEGS_LEFTUP4: //# On a slope with left foot 16 higher than right
	case LEGS_LEFTUP5: //# On a slope with left foot 20 higher than right
	case LEGS_RIGHTUP1: //# On a slope with RIGHT foot 4 higher than left
	case LEGS_RIGHTUP2: //# On a slope with RIGHT foot 8 higher than left
	case LEGS_RIGHTUP3: //# On a slope with RIGHT foot 12 higher than left
	case LEGS_RIGHTUP4: //# On a slope with RIGHT foot 16 higher than left
	case LEGS_RIGHTUP5: //# On a slope with RIGHT foot 20 higher than left
	case LEGS_S1_LUP1:
	case LEGS_S1_LUP2:
	case LEGS_S1_LUP3:
	case LEGS_S1_LUP4:
	case LEGS_S1_LUP5:
	case LEGS_S1_RUP1:
	case LEGS_S1_RUP2:
	case LEGS_S1_RUP3:
	case LEGS_S1_RUP4:
	case LEGS_S1_RUP5:
	case LEGS_S3_LUP1:
	case LEGS_S3_LUP2:
	case LEGS_S3_LUP3:
	case LEGS_S3_LUP4:
	case LEGS_S3_LUP5:
	case LEGS_S3_RUP1:
	case LEGS_S3_RUP2:
	case LEGS_S3_RUP3:
	case LEGS_S3_RUP4:
	case LEGS_S3_RUP5:
	case LEGS_S4_LUP1:
	case LEGS_S4_LUP2:
	case LEGS_S4_LUP3:
	case LEGS_S4_LUP4:
	case LEGS_S4_LUP5:
	case LEGS_S4_RUP1:
	case LEGS_S4_RUP2:
	case LEGS_S4_RUP3:
	case LEGS_S4_RUP4:
	case LEGS_S4_RUP5:
	case LEGS_S5_LUP1:
	case LEGS_S5_LUP2:
	case LEGS_S5_LUP3:
	case LEGS_S5_LUP4:
	case LEGS_S5_LUP5:
	case LEGS_S5_RUP1:
	case LEGS_S5_RUP2:
	case LEGS_S5_RUP3:
	case LEGS_S5_RUP4:
	case LEGS_S5_RUP5:
	case LEGS_S6_LUP1:
	case LEGS_S6_LUP2:
	case LEGS_S6_LUP3:
	case LEGS_S6_LUP4:
	case LEGS_S6_LUP5:
	case LEGS_S6_RUP1:
	case LEGS_S6_RUP2:
	case LEGS_S6_RUP3:
	case LEGS_S6_RUP4:
	case LEGS_S6_RUP5:
	case LEGS_S7_LUP1:
	case LEGS_S7_LUP2:
	case LEGS_S7_LUP3:
	case LEGS_S7_LUP4:
	case LEGS_S7_LUP5:
	case LEGS_S7_RUP1:
	case LEGS_S7_RUP2:
	case LEGS_S7_RUP3:
	case LEGS_S7_RUP4:
	case LEGS_S7_RUP5:
		return qtrue;
	default:;
	}
	return qfalse;
}

#define	SLOPE_RECALC_INT 100
// (MD team, 2026-11-26, as SP 78cc405) At a ledge the slope stance flickered every frame: one foot on the ground and
// one over the drop takes a slope stance; that pose draws the other foot in - over the drop as well, or back on to
// level ground -, the difference reads 0 and the stand comes back; and so on (the whole body trembled). The pose
// changes what is measured, so at such a spot the two answers chase each other. When a slope stance is ended by a
// level reading twice within SLOPE_FLIP_TIME at the same place, the plain stance is kept until he moves or turns.
// (Each module - game, cgame prediction - keeps its own table; both see the same moves, so they agree.)
#define SLOPE_FLIP_TIME 1000
typedef struct
{
	vec3_t org;
	float yaw;
	int leaves, firstLeave;
	qboolean locked;
} slopeGuard_t;
static slopeGuard_t slopeGuard[MAX_GENTITIES];

// (MD team, SP CG_FootIKActive) the clients put this figure's feet on the ground (cgame cg_players.c CG_FootIK): no
// slope pose then. SP asks its cgame per figure; in MP the server cannot know what a client draws, so the server's
// bg_footIK (systeminfo, 1) decides for every client: on for a humanoid that stands (not ducking - the foot IK is off
// for a crouch, the slope poses stay there, as SP), not for the AT-ST, Galak's mech and vehicles. bg_footIK 0: the
// slope poses as before (and the clients' foot IK is off)
// BG_FootIKOddClass: the NPC classes the clients' foot IK leaves alone (cg_players.c CG_FootIKMode, as SP: skeletons
// with bones of their own - BG_ClassHasBadBones - and the big walkers). The server asks the same list, so such an NPC
// keeps its slope poses: an NPC of one of these classes on the plain humanoid skeleton (an NPC file can give any model
// any class) got neither the slope pose nor the foot IK and stood on one level on a step (MP's stand slope poses are
// only for saber holders, so it shows with a saber)
qboolean BG_FootIKOddClass(const int npc_class)
{
	switch (npc_class)
	{
	case CLASS_WAMPA:
	case CLASS_ROCKETTROOPER:
	case CLASS_SABER_DROID:
	case CLASS_HAZARD_TROOPER:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
	case CLASS_RANCOR:
	case CLASS_ATST:
	case CLASS_GALAKMECH:
	case CLASS_VEHICLE:
		return qtrue;
	default:;
	}
	return qfalse;
}

// bg_gunStance / bg_footIK (systeminfo cvars the bg code asks on every move of every client and NPC, on both sides):
// read through the engine once per frame of this module (level.time / cg.time), not on every call; def: the value
// when it is not set. A change still counts from the next frame on.
static int BG_FrameCvarInt(const char* name, int* cacheTime, int* cacheValue, const int def)
{
#ifdef _GAME
	const int now = level.time;
#elif defined(_CGAME)
	const int now = cg.time;
#else
	const int now = *cacheTime + 1; // (no frame clock here: every call reads)
#endif
	if (*cacheTime != now)
	{
		char buf[8] = { 0 };
		trap->Cvar_VariableStringBuffer(name, buf, sizeof buf);
		*cacheValue = buf[0] ? atoi(buf) : def;
		*cacheTime = now;
	}
	return *cacheValue;
}

static qboolean PM_FootIKStands(void)
{
	static int cacheTime = -1, cacheValue = 1;
	if (BG_FrameCvarInt("bg_footIK", &cacheTime, &cacheValue, 1) <= 0)
	{
		return qfalse;
	}
	if (pm->ps->pm_flags & PMF_DUCKED || !pm->animations || !BG_IsHumanoidAnims(pm->animations))
	{
		return qfalse;
	}
	if (pm_entSelf && (pm_entSelf->s.NPC_class == CLASS_ATST || pm_entSelf->s.NPC_class == CLASS_GALAKMECH
		|| pm_entSelf->s.NPC_class == CLASS_VEHICLE || pm_entSelf->s.eType == ET_NPC && BG_FootIKOddClass(pm_entSelf->s.NPC_class)))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean PM_AdjustStandAnimForSlope(void)
{
	float diff = 0.0f;
	float interval = 0.0f;
	int destAnim = 0;
	const bgEntity_t* pEnt = pm_entSelf;
#define SLOPERECALCVAR pm->ps->slopeRecalcTime //this is purely convenience

	if (!pm->ghoul2)
	{
		//probably just changed models and not quite in sync yet
		return qfalse;
	}

	if (pm->g2Bolts_LFoot == -1 || pm->g2Bolts_RFoot == -1)
	{
		//need these bolts!
		return qfalse;
	}
	if (PM_FootIKStands())
	{
		return qfalse; // the foot IK puts this figure's feet on the ground (cgame CG_FootIK, bg_footIK)
	}
	// (MD team) the flip guard: the plain stance while it is locked at this place (see SLOPE_FLIP_TIME)
	slopeGuard_t* guard = &slopeGuard[pm->ps->clientNum & (MAX_GENTITIES - 1)];
	const float guardYaw = pm->ps->viewangles[YAW];
	const qboolean guardHere = guard->leaves > 0 && DistanceSquared(pm->ps->origin, guard->org) < 4.0f
		&& fabs(AngleSubtract(guardYaw, guard->yaw)) < 5.0f ? qtrue : qfalse;
	if (!guardHere)
	{
		guard->leaves = 0;
		guard->locked = qfalse;
	}
	else if (guard->locked)
	{
		return qfalse;
	}

	//step 1: find the 2 foot tags
	PM_FootSlopeTrace(&diff, &interval);

	//step 4: based on difference, choose one of the left/right slope-match intervals
	if (diff >= interval * 5)
	{
		destAnim = LEGS_LEFTUP5;
	}
	else if (diff >= interval * 4)
	{
		destAnim = LEGS_LEFTUP4;
	}
	else if (diff >= interval * 3)
	{
		destAnim = LEGS_LEFTUP3;
	}
	else if (diff >= interval * 2)
	{
		destAnim = LEGS_LEFTUP2;
	}
	else if (diff >= interval)
	{
		destAnim = LEGS_LEFTUP1;
	}
	else if (diff <= interval * -5)
	{
		destAnim = LEGS_RIGHTUP5;
	}
	else if (diff <= interval * -4)
	{
		destAnim = LEGS_RIGHTUP4;
	}
	else if (diff <= interval * -3)
	{
		destAnim = LEGS_RIGHTUP3;
	}
	else if (diff <= interval * -2)
	{
		destAnim = LEGS_RIGHTUP2;
	}
	else if (diff <= interval * -1)
	{
		destAnim = LEGS_RIGHTUP1;
	}
	else
	{
		if (PM_InSlopeAnim(pm->ps->legsAnim))
		{
			// (MD team) a slope stance ends on a level reading: the second time in a row at this place locks the plain stance
			if (guardHere && pm->cmd.serverTime - guard->firstLeave >= 0 && pm->cmd.serverTime - guard->firstLeave < SLOPE_FLIP_TIME)
			{
				if (++guard->leaves >= 2)
				{
					guard->locked = qtrue;
				}
			}
			else
			{
				VectorCopy(pm->ps->origin, guard->org);
				guard->yaw = guardYaw;
				guard->leaves = 1;
				guard->firstLeave = pm->cmd.serverTime;
			}
		}
		return qfalse;
	}

	int legsAnim = pm->ps->legsAnim;
	//adjust for current legs anim

	if (pEnt->s.NPC_class != CLASS_ATST)
	{
		//adjust for current legs anim
		switch (legsAnim)
		{
		case BOTH_STAND1_BDROID:
		case BOTH_STANDYODA_STICK:
		case BOTH_STAND_SABER_ON_DUELS:
		case BOTH_STAND_SABER_ON_STAFF:
		case BOTH_STAND1_REELO:
		case BOTH_STAND1:
		case LEGS_S1_LUP1:
		case LEGS_S1_LUP2:
		case LEGS_S1_LUP3:
		case LEGS_S1_LUP4:
		case LEGS_S1_LUP5:
		case LEGS_S1_RUP1:
		case LEGS_S1_RUP2:
		case LEGS_S1_RUP3:
		case LEGS_S1_RUP4:
		case LEGS_S1_RUP5:
			destAnim = LEGS_S1_LUP1 + (destAnim - LEGS_LEFTUP1);
			break;
		case BOTH_STAND_BLOCKING_ON:
		case BOTH_STAND_BLOCKING_ON_ANI:
		case BOTH_STAND_BLOCKING_ON_VADER:
		case BOTH_STAND_BLOCKING_ON_GALEN:
		case BOTH_STAND_BLOCKING_ON_REY:
		case BOTH_STAND_BLOCKING_ON_CAL:
		case BOTH_STAND_BLOCKING_ON_GRIEV:
		case BOTH_STAND_BLOCKING_ON_DOOKU:
		case BOTH_STAND_BLOCKING_ON_DUAL:
		case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
		case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
		case BOTH_STAND_BLOCKING_ON_STAFF:
		case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
		case BOTH_STAND_BLOCKING_ON_BEN:
		case BOTH_STAND_BLOCKING_ON_FORWARD:
		case BOTH_STAND_BLOCKING_ON_FORWARD_ANI:
		case BOTH_STAND_BLOCKING_ON_FORWARD_VADER:
		case BOTH_STAND_BLOCKING_ON_FORWARD_GALEN:
		case BOTH_STAND_BLOCKING_ON_FORWARD_REY:
		case BOTH_STAND_BLOCKING_ON_FORWARD_CAL:
		case BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV:
		case BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU:
		case BOTH_STAND_BLOCKING_ON_BACK:
		case BOTH_STAND_BLOCKING_ON_BACK_ANI:
		case BOTH_STAND_BLOCKING_ON_BACK_VADER:
		case BOTH_STAND_BLOCKING_ON_BACK_GALEN:
		case BOTH_STAND_BLOCKING_ON_BACK_REY:
		case BOTH_STAND_BLOCKING_ON_BACK_CAL:
		case BOTH_STAND_BLOCKING_ON_BACK_GRIEV:
		case BOTH_STAND_BLOCKING_ON_BACK_DOOKU:
		case BOTH_STAND_BLOCKING_ON_RIGHT:
		case BOTH_STAND_BLOCKING_ON_RIGHT_VADER:
		case BOTH_STAND_BLOCKING_ON_RIGHT_GALEN:
		case BOTH_STAND_BLOCKING_ON_RIGHT_REY:
		case BOTH_STAND_BLOCKING_ON_RIGHT_CAL:
		case BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV:
		case BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU:
		case BOTH_STAND_BLOCKING_ON_LEFT:
		case BOTH_STAND_BLOCKING_ON_LEFT_ANI:
		case BOTH_STAND_BLOCKING_ON_LEFT_VADER:
		case BOTH_STAND_BLOCKING_ON_LEFT_GALEN:
		case BOTH_STAND_BLOCKING_ON_LEFT_REY:
		case BOTH_STAND_BLOCKING_ON_LEFT_CAL:
		case BOTH_STAND_BLOCKING_ON_LEFT_GRIEV:
		case BOTH_STAND_BLOCKING_ON_LEFT_DOOKU:
		case BOTH_STAND_BLOCKING_ON_RIGHT_ANI:
		case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD:
		case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN:
		case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV:
		case BOTH_STAND_BLOCKING_ON_DUAL_BACK:
		case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN:
		case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV:
		case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT:
		case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN:
		case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV:
		case BOTH_STAND_BLOCKING_ON_DUAL_LEFT:
		case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN:
		case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV:
		case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD:
		case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL:
		case BOTH_STAND_BLOCKING_ON_STAFF_BACK:
		case BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL:
		case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT:
		case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL:
		case BOTH_STAND_BLOCKING_ON_STAFF_LEFT:
		case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL:
		case BOTH_SABERFAST_STANCE_JKA:
		case BOTH_SABERFAST_STANCE_JKA_ANI:
		case BOTH_SABERFAST_STANCE_JKA_BEN:
		case BOTH_SABERFAST_STANCE_JKA_VADER:
		case BOTH_SABERFAST_STANCE_JKA_PAL:
		case BOTH_SABERFAST_STANCE_JKA_DOOKU:
		case BOTH_SABERFAST_STANCE_JKA_MAUL:
		case BOTH_SABERFAST_STANCE_JKA_LUKE:
		case BOTH_SABERFAST_STANCE_JKA_MACE:
		case BOTH_SABERFAST_STANCE_JKA_OBI:
		case BOTH_SABERFAST_STANCE_JKA_KOTOR:
		case BOTH_SABERFAST_STANCE_JKA_DF2:
		case BOTH_SABERFAST_STANCE_JKA_OBI3:
		case BOTH_SABERFAST_STANCE_JKA_REN:
		case BOTH_SABERFAST_STANCE_JKA_REY:
		case BOTH_SABERFAST_STANCE_JKA_CAL:
		case BOTH_SABERSLOW_STANCE_JKA:
		case BOTH_SABERSLOW_STANCE_JKA_ANI:
		case BOTH_SABERSLOW_STANCE_JKA_BEN:
		case BOTH_SABERSLOW_STANCE_JKA_VADER:
		case BOTH_SABERSLOW_STANCE_JKA_GALEN:
		case BOTH_SABERSLOW_STANCE_JKA_LUKE:
		case BOTH_SABERSLOW_STANCE_JKA_GON:
		case BOTH_SABERSLOW_STANCE_JKA_OBI:
		case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
		case BOTH_SABERSLOW_STANCE_JKA_DF2:
		case BOTH_SABERSLOW_STANCE_JKA_OBI3:
		case BOTH_SABERSLOW_STANCE_JKA_REN:
		case BOTH_SABERSLOW_STANCE_JKA_REY:
		case BOTH_SABERSLOW_STANCE_JKA_PAL:
		case BOTH_SABERSLOW_STANCE_JKA_MAUL:
		case BOTH_SABERTAVION_STANCE_JKA_BEN:
		case BOTH_SABERTAVION_STANCE_JKA_YODA:
		case BOTH_SABERTAVION_STANCE_JKA_VADER:
		case BOTH_SABERTAVION_STANCE_JKA_MAUL:
		case BOTH_SABERTAVION_STANCE_JKA_MACE:
		case BOTH_SABERTAVION_STANCE_JKA_DF2:
		case BOTH_SABERTAVION_STANCE_JKA_OBI3:
		case BOTH_SABERTAVION_STANCE_JKA_REN:
		case BOTH_SABERDESANN_STANCE_JKA:
		case BOTH_SABERDESANN_STANCE_JKA_ANI:
		case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
		case BOTH_SABERDESANN_STANCE_JKA_MACE:
		case BOTH_SABERDESANN_STANCE_JKA_DF2:
		case BOTH_SABERDESANN_STANCE_JKA_CAL:
		case BOTH_STAND_SABER_ON_IDLE_DUELS:
		case BOTH_STAND_SABER_ON_IDLE_STAFF:
		case BOTH_SABER_REY_STANCE_MD9:
		case BOTH_SABEREADY_STANCE_MD9:
		case BOTH_SABERYODA_STANCE_MD9:
		case BOTH_STAND2:
		case BOTH_SABERFAST_STANCE:
		case BOTH_SABERSLOW_STANCE:
		case BOTH_SABERTAVION_STANCE:
		case BOTH_SABERDESANN_STANCE:
		case BOTH_SABERSTANCE_STANCE:
		case BOTH_SABERYODA_STANCE: //YODA saber style
		case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
		case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
		case BOTH_SABEROBI_STANCE: //obiwan
		case BOTH_SABEREADY_STANCE: //ready
		case BOTH_SABER_REY_STANCE: //rey
		case BOTH_CROUCH1IDLE:
		case BOTH_CROUCH1:
		case LEGS_LEFTUP1: //# On a slope with left foot 4 higher than right
		case LEGS_LEFTUP2: //# On a slope with left foot 8 higher than right
		case LEGS_LEFTUP3: //# On a slope with left foot 12 higher than right
		case LEGS_LEFTUP4: //# On a slope with left foot 16 higher than right
		case LEGS_LEFTUP5: //# On a slope with left foot 20 higher than right
		case LEGS_RIGHTUP1: //# On a slope with RIGHT foot 4 higher than left
		case LEGS_RIGHTUP2: //# On a slope with RIGHT foot 8 higher than left
		case LEGS_RIGHTUP3: //# On a slope with RIGHT foot 12 higher than left
		case LEGS_RIGHTUP4: //# On a slope with RIGHT foot 16 higher than left
		case LEGS_RIGHTUP5: //# On a slope with RIGHT foot 20 higher than left
			//fine
			break;
		case BOTH_STAND3:
		case BOTH_GUARD_IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
		case LEGS_S3_LUP1:
		case LEGS_S3_LUP2:
		case LEGS_S3_LUP3:
		case LEGS_S3_LUP4:
		case LEGS_S3_LUP5:
		case LEGS_S3_RUP1:
		case LEGS_S3_RUP2:
		case LEGS_S3_RUP3:
		case LEGS_S3_RUP4:
		case LEGS_S3_RUP5:
			destAnim = LEGS_S3_LUP1 + (destAnim - LEGS_LEFTUP1);
			break;
		case BOTH_STAND4:
		case LEGS_S4_LUP1:
		case LEGS_S4_LUP2:
		case LEGS_S4_LUP3:
		case LEGS_S4_LUP4:
		case LEGS_S4_LUP5:
		case LEGS_S4_RUP1:
		case LEGS_S4_RUP2:
		case LEGS_S4_RUP3:
		case LEGS_S4_RUP4:
		case LEGS_S4_RUP5:
			destAnim = LEGS_S4_LUP1 + (destAnim - LEGS_LEFTUP1);
			break;
		case BOTH_STAND5_REELO:
		case BOTH_STAND5_MD9:
		case BOTH_STAND5:
		case LEGS_S5_LUP1:
		case LEGS_S5_LUP2:
		case LEGS_S5_LUP3:
		case LEGS_S5_LUP4:
		case LEGS_S5_LUP5:
		case LEGS_S5_RUP1:
		case LEGS_S5_RUP2:
		case LEGS_S5_RUP3:
		case LEGS_S5_RUP4:
		case LEGS_S5_RUP5:
			destAnim = LEGS_S5_LUP1 + (destAnim - LEGS_LEFTUP1);
			break;
		case BOTH_SABERDUAL_STANCE_JKA:
		case BOTH_SABERDUAL_STANCE_JKA_GALEN:
		case BOTH_SABERDUAL_STANCE_JKA_MD:
		case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
		case BOTH_SABERDUAL_STANCE_JKA_DF2:
		case BOTH_SABERDUAL_STANCE_JKA_CAL:
		case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
		case BOTH_SABERDUAL_STANCE_JKA_PAL:
		case BOTH_SABERDUAL_STANCE_JKA_MAUL:
		case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
		case BOTH_SABERDUAL_STANCE_ALT: //alt dual
		case BOTH_SABERDUAL_STANCE:
		case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
		case BOTH_SABERDUAL_STANCE_IDLE:
		case LEGS_S6_LUP1:
		case LEGS_S6_LUP2:
		case LEGS_S6_LUP3:
		case LEGS_S6_LUP4:
		case LEGS_S6_LUP5:
		case LEGS_S6_RUP1:
		case LEGS_S6_RUP2:
		case LEGS_S6_RUP3:
		case LEGS_S6_RUP4:
		case LEGS_S6_RUP5:
			destAnim = LEGS_S6_LUP1 + (destAnim - LEGS_LEFTUP1);
			break;
		case BOTH_SABERSTAFF_STANCE_JKA:
		case BOTH_SABERSTAFF_STANCE_JKA_MD:
		case BOTH_SABERSTAFF_STANCE_JKA_KOTOR:
		case BOTH_SABERSTAFF_STANCE_JKA_DF2:
		case BOTH_SABERSTAFF_STANCE_JKA_BDROID:
		case BOTH_SABERSTAFF_STANCE_JKA_CAL:
		case BOTH_SABERSTAFF_STANCE_JKA_MAUL:
		case BOTH_SABERSTAFF_WALK_STANCE:
		case BOTH_SABERSTAFF_STANCE_ALT_MD9:
		case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
		case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
		case BOTH_SABERSTAFF_STANCE:
		case BOTH_SABERSTAFF_STANCE_IDLE:
		case LEGS_S7_LUP1:
		case LEGS_S7_LUP2:
		case LEGS_S7_LUP3:
		case LEGS_S7_LUP4:
		case LEGS_S7_LUP5:
		case LEGS_S7_RUP1:
		case LEGS_S7_RUP2:
		case LEGS_S7_RUP3:
		case LEGS_S7_RUP4:
		case LEGS_S7_RUP5:
			destAnim = LEGS_S7_LUP1 + (destAnim - LEGS_LEFTUP1);
			break;
		case BOTH_STAND6:
		default:
			return qfalse;
		}
	}

	//step 5: based on the chosen interval and the current legsAnim, pick the correct anim
	//step 6: increment/decrement to the dest anim, not instant
	if (BG_InAnimRange(legsAnim, LEGS_LEFTUP1, LEGS_LEFTUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S1_LUP1, LEGS_S1_LUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S3_LUP1, LEGS_S3_LUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S4_LUP1, LEGS_S4_LUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S5_LUP1, LEGS_S5_LUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S6_LUP1, LEGS_S6_LUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S7_LUP1, LEGS_S7_LUP5))
	{
		//already in left-side up
		if (destAnim > legsAnim && SLOPERECALCVAR < pm->cmd.serverTime)
		{
			legsAnim++;
			SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
		}
		else if (destAnim < legsAnim && SLOPERECALCVAR < pm->cmd.serverTime)
		{
			legsAnim--;
			SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
		}
		else
		{
			legsAnim = destAnim;
		}

		destAnim = legsAnim;
	}
	else if (BG_InAnimRange(legsAnim, LEGS_RIGHTUP1, LEGS_RIGHTUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S1_RUP1, LEGS_S1_RUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S3_RUP1, LEGS_S3_RUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S4_RUP1, LEGS_S4_RUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S5_RUP1, LEGS_S5_RUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S6_RUP1, LEGS_S6_RUP5)
		|| BG_InAnimRange(legsAnim, LEGS_S7_RUP1, LEGS_S7_RUP5))
	{
		//already in right-side up
		if (destAnim > legsAnim && SLOPERECALCVAR < pm->cmd.serverTime)
		{
			legsAnim++;
			SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
		}
		else if (destAnim < legsAnim && SLOPERECALCVAR < pm->cmd.serverTime)
		{
			legsAnim--;
			SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
		}
		else
		{
			legsAnim = destAnim;
		}

		destAnim = legsAnim;
	}
	else
	{
		//in a stand of some sort?
		if (pEnt->s.NPC_class == CLASS_ATST)
		{
			if ((legsAnim == BOTH_STAND1 || legsAnim == BOTH_STAND1_BDROID) || legsAnim == BOTH_STAND2 || legsAnim == BOTH_CROUCH1IDLE)
			{
				if (BG_InAnimRange(destAnim, LEGS_LEFTUP1, LEGS_LEFTUP5))
				{
					//going into left side up
					destAnim = LEGS_LEFTUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(destAnim, LEGS_RIGHTUP1, LEGS_RIGHTUP5))
				{
					//going into right side up
					destAnim = LEGS_RIGHTUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
			}
		}
		else
		{
			switch (legsAnim)
			{
			case BOTH_STAND1_BDROID:
			case BOTH_STANDYODA_STICK:
			case BOTH_STAND_SABER_ON_DUELS:
			case BOTH_STAND_SABER_ON_STAFF:
			case BOTH_STAND1_REELO:
			case TORSO_WEAPONREADY2_MD9:
			case BOTH_STAND1:
			case TORSO_WEAPONREADY1:
			case TORSO_WEAPONREADY2:
			case TORSO_WEAPONREADY2_CLO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			case TORSO_WEAPONREADY2_JANGO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			case TORSO_WEAPONREADY3:
			case TORSO_WEAPONREADY3_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			case TORSO_WEAPONREADY10:

				if (BG_InAnimRange(destAnim, LEGS_S1_LUP1, LEGS_S1_LUP5))
				{
					//going into left side up
					destAnim = LEGS_S1_LUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(destAnim, LEGS_S1_RUP1, LEGS_S1_RUP5))
				{
					//going into right side up
					destAnim = LEGS_S1_RUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
				break;
			case BOTH_STAND_BLOCKING_ON:
			case BOTH_STAND_BLOCKING_ON_ANI:
			case BOTH_STAND_BLOCKING_ON_VADER:
			case BOTH_STAND_BLOCKING_ON_GALEN:
			case BOTH_STAND_BLOCKING_ON_REY:
			case BOTH_STAND_BLOCKING_ON_CAL:
			case BOTH_STAND_BLOCKING_ON_GRIEV:
			case BOTH_STAND_BLOCKING_ON_DOOKU:
			case BOTH_STAND_BLOCKING_ON_DUAL:
			case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
			case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
			case BOTH_STAND_BLOCKING_ON_STAFF:
			case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
			case BOTH_STAND_BLOCKING_ON_BEN:
			case BOTH_STAND_BLOCKING_ON_FORWARD:
			case BOTH_STAND_BLOCKING_ON_FORWARD_ANI:
			case BOTH_STAND_BLOCKING_ON_FORWARD_VADER:
			case BOTH_STAND_BLOCKING_ON_FORWARD_GALEN:
			case BOTH_STAND_BLOCKING_ON_FORWARD_REY:
			case BOTH_STAND_BLOCKING_ON_FORWARD_CAL:
			case BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV:
			case BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU:
			case BOTH_STAND_BLOCKING_ON_BACK:
			case BOTH_STAND_BLOCKING_ON_BACK_ANI:
			case BOTH_STAND_BLOCKING_ON_BACK_VADER:
			case BOTH_STAND_BLOCKING_ON_BACK_GALEN:
			case BOTH_STAND_BLOCKING_ON_BACK_REY:
			case BOTH_STAND_BLOCKING_ON_BACK_CAL:
			case BOTH_STAND_BLOCKING_ON_BACK_GRIEV:
			case BOTH_STAND_BLOCKING_ON_BACK_DOOKU:
			case BOTH_STAND_BLOCKING_ON_RIGHT:
			case BOTH_STAND_BLOCKING_ON_RIGHT_VADER:
			case BOTH_STAND_BLOCKING_ON_RIGHT_GALEN:
			case BOTH_STAND_BLOCKING_ON_RIGHT_REY:
			case BOTH_STAND_BLOCKING_ON_RIGHT_CAL:
			case BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV:
			case BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU:
			case BOTH_STAND_BLOCKING_ON_LEFT:
			case BOTH_STAND_BLOCKING_ON_LEFT_ANI:
			case BOTH_STAND_BLOCKING_ON_LEFT_VADER:
			case BOTH_STAND_BLOCKING_ON_LEFT_GALEN:
			case BOTH_STAND_BLOCKING_ON_LEFT_REY:
			case BOTH_STAND_BLOCKING_ON_LEFT_CAL:
			case BOTH_STAND_BLOCKING_ON_LEFT_GRIEV:
			case BOTH_STAND_BLOCKING_ON_LEFT_DOOKU:
			case BOTH_STAND_BLOCKING_ON_RIGHT_ANI:
			case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD:
			case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN:
			case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV:
			case BOTH_STAND_BLOCKING_ON_DUAL_BACK:
			case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN:
			case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV:
			case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT:
			case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN:
			case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV:
			case BOTH_STAND_BLOCKING_ON_DUAL_LEFT:
			case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN:
			case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV:
			case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD:
			case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL:
			case BOTH_STAND_BLOCKING_ON_STAFF_BACK:
			case BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL:
			case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT:
			case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL:
			case BOTH_STAND_BLOCKING_ON_STAFF_LEFT:
			case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL:
			case BOTH_SABERFAST_STANCE_JKA:
			case BOTH_SABERFAST_STANCE_JKA_ANI:
			case BOTH_SABERFAST_STANCE_JKA_BEN:
			case BOTH_SABERFAST_STANCE_JKA_VADER:
			case BOTH_SABERFAST_STANCE_JKA_PAL:
			case BOTH_SABERFAST_STANCE_JKA_DOOKU:
			case BOTH_SABERFAST_STANCE_JKA_MAUL:
			case BOTH_SABERFAST_STANCE_JKA_LUKE:
			case BOTH_SABERFAST_STANCE_JKA_MACE:
			case BOTH_SABERFAST_STANCE_JKA_OBI:
			case BOTH_SABERFAST_STANCE_JKA_KOTOR:
			case BOTH_SABERFAST_STANCE_JKA_DF2:
			case BOTH_SABERFAST_STANCE_JKA_OBI3:
			case BOTH_SABERFAST_STANCE_JKA_REN:
			case BOTH_SABERFAST_STANCE_JKA_REY:
			case BOTH_SABERFAST_STANCE_JKA_CAL:
			case BOTH_SABERSLOW_STANCE_JKA:
			case BOTH_SABERSLOW_STANCE_JKA_ANI:
			case BOTH_SABERSLOW_STANCE_JKA_BEN:
			case BOTH_SABERSLOW_STANCE_JKA_VADER:
			case BOTH_SABERSLOW_STANCE_JKA_GALEN:
			case BOTH_SABERSLOW_STANCE_JKA_LUKE:
			case BOTH_SABERSLOW_STANCE_JKA_GON:
			case BOTH_SABERSLOW_STANCE_JKA_OBI:
			case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
			case BOTH_SABERSLOW_STANCE_JKA_DF2:
			case BOTH_SABERSLOW_STANCE_JKA_OBI3:
			case BOTH_SABERSLOW_STANCE_JKA_REN:
			case BOTH_SABERSLOW_STANCE_JKA_REY:
			case BOTH_SABERSLOW_STANCE_JKA_PAL:
			case BOTH_SABERSLOW_STANCE_JKA_MAUL:
			case BOTH_SABERTAVION_STANCE_JKA_BEN:
			case BOTH_SABERTAVION_STANCE_JKA_YODA:
			case BOTH_SABERTAVION_STANCE_JKA_VADER:
			case BOTH_SABERTAVION_STANCE_JKA_MAUL:
			case BOTH_SABERTAVION_STANCE_JKA_MACE:
			case BOTH_SABERTAVION_STANCE_JKA_DF2:
			case BOTH_SABERTAVION_STANCE_JKA_OBI3:
			case BOTH_SABERTAVION_STANCE_JKA_REN:
			case BOTH_SABERDESANN_STANCE_JKA:
			case BOTH_SABERDESANN_STANCE_JKA_ANI:
			case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
			case BOTH_SABERDESANN_STANCE_JKA_MACE:
			case BOTH_SABERDESANN_STANCE_JKA_DF2:
			case BOTH_SABERDESANN_STANCE_JKA_CAL:
			case BOTH_STAND_SABER_ON_IDLE_DUELS:
			case BOTH_STAND_SABER_ON_IDLE_STAFF:
			case BOTH_SABER_REY_STANCE_MD9:
			case BOTH_SABEREADY_STANCE_MD9:
			case BOTH_SABERYODA_STANCE_MD9:
			case BOTH_STAND2: //single-saber, medium style
			case BOTH_SABERFAST_STANCE: //single-saber, fast style
			case BOTH_SABERSLOW_STANCE: //single-saber, strong style
			case BOTH_SABERTAVION_STANCE: //tavion saberstyle
			case BOTH_SABERDESANN_STANCE: //desann saber style
			case BOTH_SABERSTANCE_STANCE: //similar to stand2
			case BOTH_SABERYODA_STANCE: //YODA saber style
			case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
			case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
			case BOTH_SABEROBI_STANCE: //obiwan
			case BOTH_SABEREADY_STANCE: //ready
			case BOTH_SABER_REY_STANCE: //rey
			case BOTH_CROUCH1IDLE:
				if (BG_InAnimRange(destAnim, LEGS_LEFTUP1, LEGS_LEFTUP5))
				{
					//going into left side up
					destAnim = LEGS_LEFTUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(destAnim, LEGS_RIGHTUP1, LEGS_RIGHTUP5))
				{
					//going into right side up
					destAnim = LEGS_RIGHTUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
				break;
			case BOTH_STAND3:
			case BOTH_GUARD_IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
				if (BG_InAnimRange(destAnim, LEGS_S3_LUP1, LEGS_S3_LUP5))
				{
					//going into left side up
					destAnim = LEGS_S3_LUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(destAnim, LEGS_S3_RUP1, LEGS_S3_RUP5))
				{
					//going into right side up
					destAnim = LEGS_S3_RUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
				break;
			case BOTH_STAND4:
				if (BG_InAnimRange(destAnim, LEGS_S4_LUP1, LEGS_S4_LUP5))
				{
					//going into left side up
					destAnim = LEGS_S4_LUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(destAnim, LEGS_S4_RUP1, LEGS_S4_RUP5))
				{
					//going into right side up
					destAnim = LEGS_S4_RUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
				break;
			case BOTH_STAND5_REELO:
			case BOTH_STAND5_MD9:
			case BOTH_STAND5:
				if (BG_InAnimRange(destAnim, LEGS_S5_LUP1, LEGS_S5_LUP5))
				{
					//going into left side up
					destAnim = LEGS_S5_LUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(destAnim, LEGS_S5_RUP1, LEGS_S5_RUP5))
				{
					//going into right side up
					destAnim = LEGS_S5_RUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
				break;
			case BOTH_SABERDUAL_STANCE_JKA:
			case BOTH_SABERDUAL_STANCE_JKA_GALEN:
			case BOTH_SABERDUAL_STANCE_JKA_MD:
			case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
			case BOTH_SABERDUAL_STANCE_JKA_DF2:
			case BOTH_SABERDUAL_STANCE_JKA_CAL:
			case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
			case BOTH_SABERDUAL_STANCE_JKA_PAL:
			case BOTH_SABERDUAL_STANCE_JKA_MAUL:
			case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
			case BOTH_SABERDUAL_STANCE_ALT: //alt dual
			case BOTH_SABERDUAL_STANCE:
			case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
			case BOTH_SABERDUAL_STANCE_IDLE:
				if (BG_InAnimRange(destAnim, LEGS_S6_LUP1, LEGS_S6_LUP5))
				{
					//going into left side up
					destAnim = LEGS_S6_LUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(destAnim, LEGS_S6_RUP1, LEGS_S6_RUP5))
				{
					//going into right side up
					destAnim = LEGS_S6_RUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
				break;
			case BOTH_SABERSTAFF_STANCE_JKA:
			case BOTH_SABERSTAFF_STANCE_JKA_MD:
			case BOTH_SABERSTAFF_STANCE_JKA_KOTOR:
			case BOTH_SABERSTAFF_STANCE_JKA_DF2:
			case BOTH_SABERSTAFF_STANCE_JKA_BDROID:
			case BOTH_SABERSTAFF_STANCE_JKA_CAL:
			case BOTH_SABERSTAFF_STANCE_JKA_MAUL:
			case BOTH_SABERSTAFF_WALK_STANCE:
			case BOTH_SABERSTAFF_STANCE_ALT_MD9:
			case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
			case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
			case BOTH_SABERSTAFF_STANCE:
			case BOTH_SABERSTAFF_STANCE_IDLE:
				if (BG_InAnimRange(destAnim, LEGS_S7_LUP1, LEGS_S7_LUP5))
				{
					//going into left side up
					destAnim = LEGS_S7_LUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(destAnim, LEGS_S7_RUP1, LEGS_S7_RUP5))
				{
					//going into right side up
					destAnim = LEGS_S7_RUP1;
					SLOPERECALCVAR = pm->cmd.serverTime + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
				break;
			case BOTH_STAND6:
			default:
				return qfalse;
			}
		}
	}
	//step 7: set the anim
	PM_ContinueLegsAnim(destAnim);

	return qtrue;
}

extern int WeaponReadyLegsAnim[WP_NUM_WEAPONS];

//rww - slowly back out of slope leg anims, to prevent skipping between slope anims and general jittering
static int PM_LegsSlopeBackTransition(const int desiredAnim)
{
	const int anim = pm->ps->legsAnim;
	int resultingAnim = desiredAnim;

	switch (anim)
	{
	case LEGS_LEFTUP2: //# On a slope with left foot 8 higher than right
	case LEGS_LEFTUP3: //# On a slope with left foot 12 higher than right
	case LEGS_LEFTUP4: //# On a slope with left foot 16 higher than right
	case LEGS_LEFTUP5: //# On a slope with left foot 20 higher than right
	case LEGS_RIGHTUP2: //# On a slope with RIGHT foot 8 higher than left
	case LEGS_RIGHTUP3: //# On a slope with RIGHT foot 12 higher than left
	case LEGS_RIGHTUP4: //# On a slope with RIGHT foot 16 higher than left
	case LEGS_RIGHTUP5: //# On a slope with RIGHT foot 20 higher than left
	case LEGS_S1_LUP2:
	case LEGS_S1_LUP3:
	case LEGS_S1_LUP4:
	case LEGS_S1_LUP5:
	case LEGS_S1_RUP2:
	case LEGS_S1_RUP3:
	case LEGS_S1_RUP4:
	case LEGS_S1_RUP5:
	case LEGS_S3_LUP2:
	case LEGS_S3_LUP3:
	case LEGS_S3_LUP4:
	case LEGS_S3_LUP5:
	case LEGS_S3_RUP2:
	case LEGS_S3_RUP3:
	case LEGS_S3_RUP4:
	case LEGS_S3_RUP5:
	case LEGS_S4_LUP2:
	case LEGS_S4_LUP3:
	case LEGS_S4_LUP4:
	case LEGS_S4_LUP5:
	case LEGS_S4_RUP2:
	case LEGS_S4_RUP3:
	case LEGS_S4_RUP4:
	case LEGS_S4_RUP5:
	case LEGS_S5_LUP2:
	case LEGS_S5_LUP3:
	case LEGS_S5_LUP4:
	case LEGS_S5_LUP5:
	case LEGS_S5_RUP2:
	case LEGS_S5_RUP3:
	case LEGS_S5_RUP4:
	case LEGS_S5_RUP5:
		if (pm->ps->slopeRecalcTime < pm->cmd.serverTime)
		{
			resultingAnim = anim - 1;
			pm->ps->slopeRecalcTime = pm->cmd.serverTime + 8; //SLOPE_RECALC_INT;
		}
		else
		{
			resultingAnim = anim;
		}
		VectorClear(pm->ps->velocity);
		break;
	default:;
	}

	return resultingAnim;
}

static void PM_LadderAnim(void)
{
	const int legsAnim = pm->ps->legsAnim;
	//FIXME: no start or stop anims
	if (pm->cmd.forwardmove || pm->cmd.rightmove || pm->cmd.upmove)
	{
		PM_SetAnim(SETANIM_LEGS, BOTH_LADDER_UP1, SETANIM_FLAG_NORMAL);
	}
	else
	{
		//stopping
		if (legsAnim == BOTH_SWIMFORWARD)
		{
			//I was swimming
			if (!pm->ps->legsTimer)
			{
				PM_SetAnim(SETANIM_LEGS, BOTH_LADDER_IDLE, SETANIM_FLAG_NORMAL);
			}
		}
		else
		{
			//idle
			if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
			{
				//not crouching
				PM_SetAnim(SETANIM_LEGS, BOTH_LADDER_IDLE, SETANIM_FLAG_NORMAL);
			}
		}
	}
}

static void PM_SwimFloatAnim(void)
{
	const int legsAnim = pm->ps->legsAnim;
	pm->xyspeed = sqrt(pm->ps->velocity[0] * pm->ps->velocity[0] + pm->ps->velocity[1] * pm->ps->velocity[1]);

	if (pm->ps->weapon == WP_SABER && !pm->ps->saberHolstered)
	{
		pm->ps->saberHolstered = 2;
#ifdef _GAME
		gentity_t* self = &g_entities[pm->ps->clientNum];
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/saber/saberoff.mp3"));
#endif
	}
	else
	{
		if (PM_IsGunner() == qtrue)
		{
#ifdef _GAME
			gentity_t* self = &g_entities[pm->ps->clientNum];
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/change.wav"));
#endif
		}
	}

	if (pm->watertype & CONTENTS_LADDER)
	{
		PM_LadderAnim();
	}
	else
	{
		if (pm->cmd.forwardmove || pm->cmd.rightmove || pm->cmd.upmove || pm->xyspeed > 60)
		{
			PM_SetAnim(SETANIM_LEGS, BOTH_SWIMFORWARD, SETANIM_FLAG_NORMAL);
		}
		else
		{
			//stopping
			if (legsAnim == BOTH_SWIMFORWARD)
			{
				//I was swimming
				if (!pm->ps->legsTimer)
				{
					PM_SetAnim(SETANIM_LEGS, BOTH_SWIM_IDLE1, SETANIM_FLAG_NORMAL);
				}
			}
			else
			{
				//idle
				if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
				{
					//not crouching
					PM_SetAnim(SETANIM_LEGS, BOTH_SWIM_IDLE1, SETANIM_FLAG_NORMAL);
				}
			}
		}
	}
}

/*
===============
PM_Footsteps
===============
*/

extern qboolean PM_SaberInBrokenParry(int move);

// ============================================================================
// PM_CheckMoveBlocked (Bug 72, DH 2026-12-01; as SP)
//
// Sprint, its stamina and the leg animation follow the REAL movement, not the key: a player on the ground presses a
// move key but gets on with less than a fifth of the speed he asks for (a wall, a door, a figure in his way) for
// PM_BLOCKED_STAND_MS -> pm_moveBlocked, and PM_Footsteps treats him as not moving: he stands and his sprint ends.
// He counts as moving again over a third of that speed (two limits: no flicker at the edge). The real way is this
// move's: ps->origin against pml.previous_origin. Timed by the command's serverTime - the client predicts with this
// same code and runs commands again; an earlier time only moves the start back. The move input is not touched.
// ============================================================================
#define PM_BLOCKED_STAND_MS 200
static qboolean pm_moveBlocked = qfalse; // this move's figure
static int pm_moveBlockedSince[MAX_CLIENTS];
static qboolean pm_moveBlockedOn[MAX_CLIENTS];

// ============================================================================
// THE GUN STANCES (SP 0a92e94, 64e7e27, c6cf5b9; bg_gunStance 2, 0 = Raven's split poses as before)
//
// The weapon set is made of WHOLE-BODY clips: a stance per gun, an idle version of it, a shot, a reload, a failed
// reload and a recharge that all start and end in that stance. On Raven's split (legs BOTH_STAND1, the torso an aim
// pose) they do not fit, so while a figure STANDS with a gun both halves play the set's clip. Walking and running keep
// the gait clips. 1 = players, 2 = bots and NPCs in a fight too. bg_gunStance is a systeminfo cvar, so the
// prediction plays what the server plays.
// ============================================================================
enum
{
	GUNSTANCE_NONE = -1,
	GUNSTANCE_BLASTER,
	GUNSTANCE_PISTOL,
	GUNSTANCE_DOUBLE_PISTOL,
	GUNSTANCE_HEAVY,
	GUNSTANCE_MINIGUN,
	GUNSTANCE_BAZOOKA,
	GUNSTANCE_GRENADE,
	GUNSTANCE_COUNT
};
enum
{
	GUNCLIP_READY, GUNCLIP_IDLE, GUNCLIP_ATTACK, GUNCLIP_ATTACK_LEFT, GUNCLIP_RELOAD, GUNCLIP_RELOAD_FAIL, GUNCLIP_RECHARGE, GUNCLIP_COUNT
};
static const int s_gunStanceClips[GUNSTANCE_COUNT][GUNCLIP_COUNT] =
{
	{ BOTH_STANCE_READY_BLASTER, BOTH_STANCE_READY_BLASTER_IDLE, BOTH_ATTACK_BLASTER, BOTH_ATTACK_BLASTER, BOTH_RELOAD_BLASTER, BOTH_RELOAD_FAIL_BLASTER, BOTH_RECHARGE_BLASTER },
	{ BOTH_STANCE_READY_PISTOL, BOTH_STANCE_READY_PISTOL_IDLE, BOTH_ATTACK_PISTOL, BOTH_ATTACK_PISTOL, BOTH_RELOAD_PISTOL, BOTH_RELOAD_FAIL_PISTOL, BOTH_RECHARGE_PISTOL },
	{ BOTH_STANCE_READY_DOUBLE_PISTOL, BOTH_STANCE_READY_DOUBLE_PISTOL_IDLE, BOTH_ATTACK_DOUBLE_PISTOL_RIGHT, BOTH_ATTACK_DOUBLE_PISTOL_LEFT, BOTH_RELOAD_DOUBLE_PISTOL, BOTH_RELOAD_FAIL_DOUBLE_PISTOL, BOTH_RECHARGE_DOUBLE_PISTOL },
	{ BOTH_STANCE_READY_HEAVY, BOTH_STANCE_READY_HEAVY_IDLE, BOTH_ATTACK_HEAVY, BOTH_ATTACK_HEAVY, BOTH_RELOAD_HEAVY, BOTH_RELOAD_FAIL_HEAVY, BOTH_RECHARGE_HEAVY },
	{ BOTH_STANCE_READY_MINIGUN, BOTH_STANCE_READY_MINIGUN_IDLE, BOTH_ATTACK_MINIGUN, BOTH_ATTACK_MINIGUN, BOTH_RELOAD_MINIGUN, BOTH_RELOAD_FAIL_MINIGUN, BOTH_RECHARGE_MINIGUN },
	{ BOTH_STANCE_READY_BAZOOKA, BOTH_STANCE_READY_BAZOOKA_IDLE, BOTH_ATTACK_BAZOOKA, BOTH_ATTACK_BAZOOKA, BOTH_RELOAD_BAZOOKA, BOTH_RELOAD_FAIL_BAZOOKA, BOTH_RECHARGE_BAZOOKA },
	{ BOTH_STANCE_READY_GRENADE, BOTH_STANCE_READY_GRENADE_IDLE, -1, -1, -1, -1, -1 },
};
#define GUNSTANCE_IDLE_AFTER 4000 // ms in the stance without a shot before the idle clip

extern qboolean PM_WeponRestAnim(int anim); // bg_panimate.c
qboolean pm_gunStanceLock = qfalse; // the stance holds both halves: PM_SetAnim & co. set nothing (bg_panimate.c)
static int pm_gunStanceNum = -1, pm_gunStanceTime = -1, pm_gunStanceCls = GUNSTANCE_NONE; // PM_GunStanceUpdate's answer
static int s_gunStanceSince[MAX_GENTITIES];
static int s_gunStanceLastShot[MAX_GENTITIES];
static int pm_gunShotNum = -1, pm_gunShotTime = -1; // a shot left the gun in this move (PM_Weapon)

static int BG_GunStanceLevel(void)
{
	static int cacheTime = -1, cacheValue = 2;
	return BG_FrameCvarInt("bg_gunStance", &cacheTime, &cacheValue, 2);
}

// a stance or its idle version
qboolean BG_GunStancePoseAnim(int anim)
{
	anim = BG_UnstyleAnim(anim);
	for (int cls = 0; cls < GUNSTANCE_COUNT; cls++)
	{
		if (anim == s_gunStanceClips[cls][GUNCLIP_READY] || anim == s_gunStanceClips[cls][GUNCLIP_IDLE])
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the set's clips that play once: shot, reload, failed reload, recharge
qboolean BG_GunStanceTimedAnim(int anim)
{
	anim = BG_UnstyleAnim(anim);
	for (int cls = 0; cls < GUNSTANCE_COUNT; cls++)
	{
		for (int clip = GUNCLIP_ATTACK; clip < GUNCLIP_COUNT; clip++)
		{
			if (anim >= 0 && anim == s_gunStanceClips[cls][clip])
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// SP PM_GunStanceOfClip: the ready stance a clip of the set that plays once belongs to, or -1 (turn in place)
int BG_GunStanceOfClip(int anim)
{
	anim = BG_UnstyleAnim(anim);
	for (int cls = 0; cls < GUNSTANCE_COUNT; cls++)
	{
		for (int clip = GUNCLIP_ATTACK; clip < GUNCLIP_COUNT; clip++)
		{
			if (anim >= 0 && anim == s_gunStanceClips[cls][clip])
			{
				return s_gunStanceClips[cls][GUNCLIP_READY];
			}
		}
	}
	return -1;
}

static int BG_GunStanceClass(const playerState_t* ps, const bgEntity_t* ent)
{
	const int level = BG_GunStanceLevel();
	if (level <= 0 || !ent)
	{
		return GUNSTANCE_NONE;
	}
	if (ps->stats[STAT_WEAPONS] & (1 << WP_SABER))
	{
		return GUNSTANCE_NONE; // (2026-12-04) a saber owner (Jedi player, NPC or bot) with a gun: the old SJE gun poses; the set is for true gunners
	}
#ifdef _GAME
	{
		const gentity_t* self = &g_entities[ps->clientNum];
		if (ps->clientNum >= MAX_CLIENTS || self->r.svFlags & SVF_BOT)
		{
			// an NPC (in a fight only - a guard that stands around keeps Raven's relaxed poses) or a bot: level 2
			if (level < 2 || ps->clientNum >= MAX_CLIENTS && (!self->NPC || !self->enemy))
			{
				return GUNSTANCE_NONE;
			}
			if (trap->ICARUS_TaskIDPending((sharedEntity_t*)self, TID_ANIM_UPPER)
				|| trap->ICARUS_TaskIDPending((sharedEntity_t*)self, TID_ANIM_LOWER)
				|| trap->ICARUS_TaskIDPending((sharedEntity_t*)self, TID_ANIM_BOTH))
			{
				return GUNSTANCE_NONE; // a script plays its clips on it
			}
		}
		if (self->NPC && self->NPC->behaviorState == BS_CINEMATIC)
		{
			return GUNSTANCE_NONE; // a scripted figure: as it was made
		}
	}
#endif
	if (in_camera)
	{
		return GUNSTANCE_NONE; // a cutscene: as it was made
	}
	switch (ent->s.NPC_class)
	{
	case CLASS_ATST:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_DROIDEKA:
	case CLASS_GALAKMECH:
	case CLASS_SBD:
	case CLASS_JAWA:
	case CLASS_HAZARD_TROOPER:
	case CLASS_SAND_CREATURE:
	case CLASS_VEHICLE:
	case CLASS_GONK:
	case CLASS_ROCKETTROOPER:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
	case CLASS_TUSKEN:
		return GUNSTANCE_NONE; // (the last four: their own ways of holding / using a gun)
	default:
		break;
	}
	if (ent->s.botclass == BCLASS_SBD || ent->s.botclass == BCLASS_JAWA || ent->s.botclass == BCLASS_DROIDEKA
		|| ent->s.botclass == BCLASS_WAMPA || ent->s.botclass == BCLASS_RANCOR)
	{
		return GUNSTANCE_NONE;
	}
	if (ps->m_iVehicleNum || ps->weapon == WP_BRYAR_OLD || ps->weapon == WP_EMPLACED_GUN)
	{
		return GUNSTANCE_NONE;
	}
	if (ent->s.NPC_class == CLASS_BATTLEDROID || ent->s.NPC_class == CLASS_SBD)
	{
		return GUNSTANCE_NONE; // the battle droids have their own clips (SJE: by class; MD9 by its animation style)
	}
	switch (ps->weapon)
	{
		// SJE MP's guns (MD9's extra pistols and rifles are not weapons of their own here)
	case WP_BRYAR_PISTOL:
		return ps->eFlags & EF3_DUAL_WEAPONS ? GUNSTANCE_DOUBLE_PISTOL : GUNSTANCE_PISTOL;
	case WP_DISRUPTOR:
	case WP_BLASTER:
	case WP_TUSKEN_RIFLE:
	case WP_REPEATER:
		return GUNSTANCE_BLASTER;
	case WP_CONCUSSION:
	case WP_BOWCASTER:
	case WP_FLECHETTE:
	case WP_DEMP2:
		return GUNSTANCE_HEAVY;
	case WP_Z6_ROTARY_CANNON:
		return GUNSTANCE_MINIGUN;
	case WP_ROCKET_LAUNCHER:
		return GUNSTANCE_BAZOOKA;
	case WP_THERMAL:
	case WP_DET_PACK:
	case WP_TRIP_MINE:
		return GUNSTANCE_GRENADE;
	default:
		return GUNSTANCE_NONE;
	}
}

// SP PM_GunStanceStanding: does he stand in a gun stance right now? (cmd: his move keys; the class is given back.)
qboolean BG_GunStanceStanding(const playerState_t* ps, const bgEntity_t* ent, const usercmd_t* cmd, const animation_t* animations, int* gunClass)
{
	const int cls = BG_GunStanceClass(ps, ent);
	if (cls == GUNSTANCE_NONE || !animations)
	{
		return qfalse;
	}
	if (ps->groundEntityNum == ENTITYNUM_NONE || ps->pm_type != PM_NORMAL || ps->pm_flags & PMF_DUCKED || ps->stats[STAT_HEALTH] <= 0)
	{
		return qfalse;
	}
	if (PM_InKnockDown((playerState_t*)ps) || BG_InRoll((playerState_t*)ps, ps->legsAnim))
	{
		return qfalse;
	}
	if (cmd && (cmd->forwardmove || cmd->rightmove || cmd->upmove)
		&& !(ps->clientNum >= 0 && ps->clientNum < MAX_CLIENTS && pm_moveBlockedOn[ps->clientNum]))
	{
		return qfalse; // moving (pressed against a wall he stands: PM_CheckMoveBlocked)
	}
	if (ps->weaponstate == WEAPON_RAISING || ps->weaponstate == WEAPON_DROPPING)
	{
		return qfalse; // changing guns: Raven's lower / raise clips
	}
	if (cls == GUNSTANCE_GRENADE
		&& (cmd && cmd->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK) || ps->weaponTime > 0
			|| ps->weaponstate == WEAPON_CHARGING || ps->weaponstate == WEAPON_CHARGING_ALT || ps->weaponstate == WEAPON_FIRING))
	{
		return qfalse; // the set has no throw: holding, throwing and the time after it keep Raven's throw clips
	}
	if (ps->fd.forcePowersActive & (1 << FP_GRIP | 1 << FP_LIGHTNING | 1 << FP_DRAIN | 1 << FP_GRASP))
	{
		return qfalse;
	}
	// a force hand anim (push, pull, mind trick, a taunt, held by a grip, a knockdown...): MP plays these in PM_Weapon
	// from forceHandExtend, inside the stance's lock - the lock ate them and the stance stood on (SP sets them from the
	// game code, outside the lock). HANDEXTEND_WEAPONREADY too: Raven's raise clip after it, as before
	if (ps->forceHandExtend != HANDEXTEND_NONE)
	{
		return qfalse;
	}
	if (!PM_StandingAnim(ps->legsAnim) && !BG_GunStancePoseAnim(ps->legsAnim) && !BG_GunStanceTimedAnim(ps->legsAnim))
	{
		return qfalse; // a landing, a kick, a special move: as before, until the legs stand
	}
	if (animations[s_gunStanceClips[cls][GUNCLIP_READY]].numFrames <= 0)
	{
		return qfalse; // a skeleton without the set
	}
	if (gunClass)
	{
		*gunClass = cls;
	}
	return qtrue;
}

// Once per Pmove (before PM_Weapon): is this figure in a gun stance? Everything after it asks PM_GunStanceOn.
static void PM_GunStanceUpdate(void)
{
	pm_gunStanceNum = -1;
	pm_gunStanceCls = GUNSTANCE_NONE;
	if (pm_entSelf && BG_GunStanceStanding(pm->ps, pm_entSelf, &pm->cmd, pm->animations, &pm_gunStanceCls))
	{
		pm_gunStanceNum = pm->ps->clientNum;
		pm_gunStanceTime = pm->cmd.serverTime;
	}
}

static qboolean PM_GunStanceOn(void)
{
	return pm_gunStanceNum == pm->ps->clientNum && pm_gunStanceTime == pm->cmd.serverTime ? qtrue : qfalse;
}

// At the end of the move: the stance, its idle version, the shot - both halves.
static void PM_GunStance(void)
{
	const int num = pm->ps->clientNum;
	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	if (!PM_GunStanceOn())
	{
		s_gunStanceSince[num] = 0;
		// he starts to move out of a shot / reload of the set: the legs go with the move at once (the clip held them)
		if ((pm->cmd.forwardmove || pm->cmd.rightmove) && pm->ps->legsTimer > 0 && BG_GunStanceTimedAnim(pm->ps->legsAnim)
			&& BG_GunStanceLevel() > 0)
		{
			pm->ps->legsTimer = 0;
		}
		return;
	}
	if (pm->ps->weaponstate == WEAPON_RAISING || pm->ps->weaponstate == WEAPON_DROPPING)
	{
		s_gunStanceSince[num] = 0;
		return; // a weapon change began in this move (PM_BeginWeaponChange): its lower clip plays, not the stance
	}
	const int now = pm->cmd.serverTime;
	if (!s_gunStanceSince[num] || s_gunStanceSince[num] > now)
	{
		s_gunStanceSince[num] = now;
	}
	const int cls = pm_gunStanceCls;
	// a shot has just left the gun (PM_Weapon): the set's shot, whole body. Two pistols: left and right in turn
	if (pm_gunShotNum == num && pm_gunShotTime == now)
	{
		s_gunStanceLastShot[num] = now;
		const int fire = s_gunStanceClips[cls][pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] & 1 ? GUNCLIP_ATTACK_LEFT : GUNCLIP_ATTACK];
		if (fire >= 0 && pm->animations[fire].numFrames > 0)
		{
			PM_SetAnim(SETANIM_BOTH, fire, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
			return;
		}
	}
	const int torso = pm->ps->torsoAnim;
	if (BG_GunStanceTimedAnim(torso) && pm->ps->torsoTimer > 0)
	{
		return; // a shot / reload / recharge of the set plays out - it ends in the stance
	}
	int parts = SETANIM_BOTH;
	if (pm->ps->torsoTimer > 0 && !BG_GunStancePoseAnim(torso) && !PM_WeponRestAnim(torso))
	{
		parts = SETANIM_LEGS; // something holds the upper body (pain, a gesture, a throw): the legs alone
	}
	if (s_gunStanceLastShot[num] > now)
	{
		s_gunStanceLastShot[num] = 0; // a new map
	}
	const int quietSince = s_gunStanceLastShot[num] > s_gunStanceSince[num] ? s_gunStanceLastShot[num] : s_gunStanceSince[num];
	int pose = s_gunStanceClips[cls][GUNCLIP_READY];
	// (the idle clip that already plays stays: the time above is this module's own - after a cgame restart its prediction
	// started the 4 s again and showed the ready stance while the server's playerstate had the idle one)
	if ((now - quietSince > GUNSTANCE_IDLE_AFTER || BG_UnstyleAnim(pm->ps->legsAnim) == s_gunStanceClips[cls][GUNCLIP_IDLE])
		&& !(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
		&& pm->animations[s_gunStanceClips[cls][GUNCLIP_IDLE]].numFrames > 0)
	{
		pose = s_gunStanceClips[cls][GUNCLIP_IDLE];
	}
	PM_SetAnim(parts, pose, SETANIM_FLAG_NORMAL);
}

#ifdef _GAME
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
// SP G_GunStancePlay: a clip of the set by its kind (GUNCLIP_*), whole body, when this figure stands in a gun stance
void G_GunStancePlay(gentity_t* ent, const int clip)
{
	int cls = GUNSTANCE_NONE;
	if (!ent || !ent->client || clip < 0 || clip >= GUNCLIP_COUNT
		|| !BG_GunStanceStanding(&ent->client->ps, (bgEntity_t*)ent, &ent->client->pers.cmd, G_EntAnims(ent), &cls))
	{
		return;
	}
	const int anim = s_gunStanceClips[cls][clip];
	if (anim >= 0 && G_EntAnims(ent)[anim].numFrames > 0)
	{
		NPC_SetAnim(ent, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

#endif

static void PM_CheckMoveBlocked(void)
{
	int num, push, now;
	float wish, limit, real;

	pm_moveBlocked = qfalse;
	if (pm == NULL || pm->ps == NULL || pm->ps->clientNum < 0 || pm->ps->clientNum >= MAX_CLIENTS)
	{
		return; // players only
	}
	num = pm->ps->clientNum;
	push = abs(pm->cmd.forwardmove) > abs(pm->cmd.rightmove) ? abs(pm->cmd.forwardmove) : abs(pm->cmd.rightmove);
	wish = pm->ps->speed * (float)push / 127.0f; // the speed he asks for
	if (!pml.walking || pm->ps->pm_type != PM_NORMAL || wish < 20.0f || pm->ps->m_iVehicleNum || pml.msec <= 0)
	{
		// in the air, not his own master, no key, held in place by the game, riding
		pm_moveBlockedSince[num] = 0;
		pm_moveBlockedOn[num] = qfalse;
		return;
	}
	real = Distance(pm->ps->origin, pml.previous_origin) * 1000.0f / (float)pml.msec;
	limit = wish * (pm_moveBlockedOn[num] ? 0.35f : 0.2f);
	if (limit < 10.0f)
	{
		limit = 10.0f;
	}
	if (real >= limit)
	{
		pm_moveBlockedSince[num] = 0;
		pm_moveBlockedOn[num] = qfalse;
		return;
	}
	now = pm->cmd.serverTime;
	if (!pm_moveBlockedSince[num] || pm_moveBlockedSince[num] > now)
	{
		pm_moveBlockedSince[num] = now;
	}
	if (pm_moveBlockedOn[num] || now - pm_moveBlockedSince[num] >= PM_BLOCKED_STAND_MS)
	{
		pm_moveBlockedOn[num] = qtrue;
		pm_moveBlocked = qtrue;
	}
}

// ============================================================================
// PM_HandleSprint
//
// Handles activation of sprint state for players and NPCs, respecting
// botclass restrictions and active force powers. This helper only
// *enables* sprint; disabling/clearing sprint flags is handled elsewhere.
// ============================================================================
static void PM_HandleSprint(qboolean is_wanting_sprint)
{
	// ----------------------------------------------------------------------
	// Safety: validate pm and pm_entSelf before use
	// ----------------------------------------------------------------------
	if (pm == NULL || pm->ps == NULL)
	{
		Com_Printf("PM_HandleSprint ERROR: pm or pm->ps is NULL\n");
		return;
	}

	if (pm_entSelf == NULL)
	{
		Com_Printf("PM_HandleSprint ERROR: pm_entSelf is NULL (client %d)\n", pm->ps->clientNum);
		return;
	}

	// ----------------------------------------------------------------------
	// Botclass restrictions: SBD and Jawa cannot sprint
	// ----------------------------------------------------------------------
	if (pm_entSelf->s.NPC_class == CLASS_SBD || pm_entSelf->s.botclass == BCLASS_SBD ||
		pm_entSelf->s.NPC_class == CLASS_JAWA || pm_entSelf->s.botclass == BCLASS_JAWA)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Force powers override sprinting: Rage and Speed
	// ----------------------------------------------------------------------
	if ((pm->ps->fd.forcePowersActive & (1 << FP_RAGE)) || (pm->ps->fd.forcePowersActive & (1 << FP_SPEED)))
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Sprint activation
	// ----------------------------------------------------------------------
	if (is_wanting_sprint == qtrue)
	{
		if (PM_IsGunner() == qtrue)
		{
			if ((pm->ps->PlayerEffectFlags & (1 << PEF_WEAPONSPRINTING)) == 0)
			{
				pm->ps->PlayerEffectFlags |= (1 << PEF_WEAPONSPRINTING);
#ifdef _GAME
				g_entities[pm->ps->clientNum].client->IsSprinting = qtrue;
				if (pm->ps->sprintFuel < 17)
				{
					pm->ps->sprintFuel = pm->ps->sprintFuel > 10 ? pm->ps->sprintFuel - 10 : 0;
				}
#endif
			}
		}
		else
		{
			if ((pm->ps->PlayerEffectFlags & (1 << PEF_SPRINTING)) == 0)
			{
				pm->ps->PlayerEffectFlags |= (1 << PEF_SPRINTING);
#ifdef _GAME
				g_entities[pm->ps->clientNum].client->IsSprinting = qtrue;
				if (pm->ps->sprintFuel < 17)
				{
					pm->ps->sprintFuel = pm->ps->sprintFuel > 10 ? pm->ps->sprintFuel - 10 : 0;
				}
#endif
			}
		}
		// cant sprint and aim at the same time
		if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
		{
			PM_RemoveGunnerAimFlag(qtrue);
		}
	}
}

// ============================================================================
// PM_RemoveSprintFlag
//
// Clears all sprint-related flags (PEF_SPRINTING and PEF_WEAPONSPRINTING and CF_AIMINGGUN).
// This helper is called whenever sprinting should stop.
// ============================================================================
static void PM_RemoveSprintFlag(qboolean removeFlag)
{
	// ----------------------------------------------------------------------
	// Safety: validate pm and pm->ps
	// ----------------------------------------------------------------------
	if (pm == NULL || pm->ps == NULL)
	{
		Com_Printf("PM_RemoveSprintFlag ERROR: pm or pm->ps is NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Only remove sprint flags when explicitly requested
	// ----------------------------------------------------------------------
	if (removeFlag == qtrue)
	{
		// Check if any sprint flag is active
		if (((pm->ps->PlayerEffectFlags & (1 << PEF_SPRINTING)) != 0) ||
			((pm->ps->PlayerEffectFlags & (1 << PEF_WEAPONSPRINTING)) != 0))
		{
			// Clear both sprint flags
			pm->ps->PlayerEffectFlags &= ~(1 << PEF_SPRINTING);
			pm->ps->PlayerEffectFlags &= ~(1 << PEF_WEAPONSPRINTING);

#ifdef _GAME
			g_entities[pm->ps->clientNum].client->IsSprinting = qfalse;
#endif
		}
	}
}

// Is this the wampa / rancor (NPC class, or the botclass of an NPC as before)? SJE: also a player or bot of that
// botclass drawn on the creature's own skeleton, so the SP creature stand / run / turn anims work for them too.
static qboolean PM_IsCreatureOf(const int npcClass, const int botclass)
{
	if (!pm_entSelf)
	{
		return qfalse;
	}
	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		return pm_entSelf->s.NPC_class == npcClass || pm_entSelf->s.botclass == botclass ? qtrue : qfalse;
	}
	return pm->gametype != GT_SIEGE && pm->ps->botclass == botclass &&
		!BG_AnimSetIsHumanoidLike(pm_entSelf->localAnimIndex) ? qtrue : qfalse;
}

// SP PM_StrafeLegsAnim (MD9 PR #27 PM_SPStrafeLegsAnim, SJE MP 2026-12-04): moving only sideways - a side step, not a run /
// walk with the legs turned. Sideways by the keys OR by the way he really moves (his velocity against his facing): within
// 22.5 degrees of the side to start, 35 to stay. The side step starts with the keys and stays while the move is still
// sideways. -1: not a side step (or this figure / weapon has none)
static int PM_StrafeLegsAnimMP(const qboolean is_holding_block_button)
{
	if (!pm_entSelf || !pm->animations || pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->ps->pm_flags & PMF_DUCKED)
	{
		return -1;
	}
	vec3_t moveFwd, moveRight;
	const vec3_t yawOnly = { 0.0f, pm->ps->viewangles[YAW], 0.0f };
	AngleVectors(yawOnly, moveFwd, moveRight, NULL);
	const float velFwd = DotProduct(pm->ps->velocity, moveFwd), velSide = DotProduct(pm->ps->velocity, moveRight);
	const qboolean moving = velFwd * velFwd + velSide * velSide >= 60.0f * 60.0f ? qtrue : qfalse;
	const float need = BG_StrafeAnim(pm->ps->legsAnim) ? 1.43f : 2.41f;
	const qboolean keysSide = pm->cmd.rightmove && abs(pm->cmd.rightmove) >= need * abs(pm->cmd.forwardmove) ? qtrue : qfalse;
	// with forward or a back diagonal held (W + D, S + A) the keys decide at once
	const qboolean keysFront = !keysSide && (pm->cmd.forwardmove > 0 || (pm->cmd.forwardmove < 0 && pm->cmd.rightmove)) ? qtrue : qfalse;
	const qboolean moveSide = !keysFront && moving && velSide != 0.0f && fabsf(velSide) >= need * fabsf(velFwd) ? qtrue : qfalse;
	if (!keysSide && !moveSide)
	{
		return -1;
	}
	// which side: the move's while it goes sideways at all (a reversal: the old side until he has turned), else the keys'
	const float side = moving && fabsf(velSide) >= 60.0f ? velSide : (pm->cmd.rightmove ? (float)pm->cmd.rightmove : velSide);
	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		switch (pm_entSelf->s.NPC_class)
		{
		case CLASS_ATST:
		case CLASS_RANCOR:
		case CLASS_WAMPA:
		case CLASS_GALAKMECH:
		case CLASS_SBD:
		case CLASS_BATTLEDROID:
		case CLASS_JAWA:
		case CLASS_HAZARD_TROOPER:
		case CLASS_SAND_CREATURE:
		case CLASS_VEHICLE:
		case CLASS_GONK:
			return -1; // creatures, droids and the like move as before
		default:
			break;
		}
	}
	if (PM_IsCreatureOf(CLASS_WAMPA, BCLASS_WAMPA) || PM_IsCreatureOf(CLASS_RANCOR, BCLASS_RANCOR)
		|| PM_IsCreatureOf(CLASS_SBD, BCLASS_SBD) || PM_IsCreatureOf(CLASS_JAWA, BCLASS_JAWA)
		|| PM_IsCreatureOf(CLASS_DROIDEKA, BCLASS_DROIDEKA)
		|| BG_AnimSetIsGonk(pm_entSelf->localAnimIndex)) // a player or bot drawn as the gonk moves as before (MD9 fe3e34e)
	{
		return -1;
	}
	if (pm->ps->m_iVehicleNum || pm->ps->weapon == WP_BRYAR_OLD)
	{
		return -1;
	}
	const qboolean walk = pm->cmd.buttons & BUTTON_WALKING ? qtrue : qfalse;
	const qboolean left = side < 0.0f ? qtrue : qfalse;
	const int weapon = pm->ps->weapon;
	int anim;
	if (weapon == WP_SABER)
	{
		const qboolean lit = BG_SabersOff(pm->ps) ? qfalse : qtrue;
		if (lit && (pm->ps->fd.saberAnimLevel == SS_DUAL || pm->ps->fd.saberAnimLevel == SS_STAFF))
		{
			return -1;
		}
		if (!walk && (is_holding_block_button || pm->cmd.buttons & BUTTON_BLOCK) && pm->ps->sprintFuel > 15)
		{
			return -1; // sprint
		}
		if (walk && is_holding_block_button && lit)
		{
			return -1; // walking on block
		}
		// the saber lit (not being drawn / put away): the saber side step, as the forward run takes BOTH_RUN2
		anim = lit && !PM_SaberDrawPutawayAnim(pm->ps->torsoAnim) ? -3 : -2;
	}
	else
	{
		if (!walk && pm->cmd.buttons & BUTTON_BLOCK && pm->ps->sprintFuel > 15)
		{
			return -1; // sprint
		}
		if (weapon == WP_BRYAR_PISTOL || weapon == WP_STUN_BATON)
		{
			if (pm->ps->eFlags & EF3_DUAL_WEAPONS && weapon == WP_BRYAR_PISTOL)
			{
				anim = walk ? (left ? BOTH_STRAFE_LEFT_DOUBLE_PISTOL : BOTH_STRAFE_RIGHT_DOUBLE_PISTOL)
					: (left ? BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL : BOTH_RUNSTRAFE_RIGHT_DOUBLE_PISTOL);
			}
			else
			{
				anim = walk ? (left ? BOTH_STRAFE_LEFT_PISTOL : BOTH_STRAFE_RIGHT_PISTOL)
					: (left ? BOTH_RUNSTRAFE_LEFT_PISTOL : BOTH_RUNSTRAFE_RIGHT_PISTOL);
			}
		}
		else if (weapon == WP_DISRUPTOR || weapon == WP_BLASTER || weapon == WP_TUSKEN_RIFLE || weapon == WP_REPEATER)
		{
			anim = walk ? (left ? BOTH_STRAFE_LEFT_BLASTER : BOTH_STRAFE_RIGHT_BLASTER)
				: (left ? BOTH_RUNSTRAFE_LEFT_BLASTER : BOTH_RUNSTRAFE_RIGHT_BLASTER);
		}
		else if (weapon == WP_CONCUSSION || weapon == WP_ROCKET_LAUNCHER || weapon == WP_BOWCASTER || weapon == WP_FLECHETTE
			|| weapon == WP_DEMP2 || weapon == WP_Z6_ROTARY_CANNON)
		{
			anim = walk ? (left ? BOTH_STRAFE_LEFT_HEAVY : BOTH_STRAFE_RIGHT_HEAVY)
				: (left ? BOTH_RUNSTRAFE_LEFT_HEAVY : BOTH_RUNSTRAFE_RIGHT_HEAVY);
		}
		else if (weapon == WP_THERMAL || weapon == WP_DET_PACK || weapon == WP_TRIP_MINE)
		{
			return -1;
		}
		else
		{
			anim = -2;
		}
	}
	if (anim == -2 || anim == -3)
	{
		const int plain = walk ? (left ? BOTH_STRAFE_LEFT1 : BOTH_STRAFE_RIGHT1) : (left ? BOTH_RUNSTRAFE_LEFT1 : BOTH_RUNSTRAFE_RIGHT1);
		const int saber = walk ? (left ? BOTH_STRAFE_LEFT2 : BOTH_STRAFE_RIGHT2) : (left ? BOTH_RUNSTRAFE_LEFT2 : BOTH_RUNSTRAFE_RIGHT2);
		anim = anim == -3 && pm->animations[saber].numFrames > 0 ? saber : plain;
	}
	return anim >= 0 && anim < MAX_ANIMATIONS && pm->animations[anim].numFrames > 0 ? anim : -1;
}

// SJE 2026-12-02 (SP -> MP unification): SP PM_Footsteps picks some anims by NPC_class; in MP that is an NPC of the
// class or a bot / player of the matching botclass.
#define PM_SJE_CLASS(npcClass, botClass) (pm_entSelf && (pm_entSelf->s.NPC_class == (npcClass) || pm_entSelf->s.botclass == (botClass)))

// SP PM_Footsteps gives NPCs some anims of their own (the saber walks, the gun stand); in MP those are for NPCs and bots
static qboolean PM_FootstepsAsNPC(void)
{
	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		return qtrue;
	}
#ifdef _GAME
	if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT)
	{
		return qtrue;
	}
#endif
	return qfalse;
}

// SJE 2026-12-02: per-model animations (game/bg_modelanims.h), as SP. The model of this client or NPC: game
// client->modelname ("kyle/default", NPCs "kyle"), cgame clientinfo modelName
static const char* BG_ModelNameForClient(const int n)
{
#ifdef _GAME
	if (n >= 0 && n < MAX_GENTITIES && g_entities[n].client)
	{
		return g_entities[n].client->modelname;
	}
#elif defined(_CGAME)
	if (n >= 0 && n < MAX_CLIENTS)
	{
		return cgs.clientinfo[n].modelName;
	}
	if (n >= MAX_CLIENTS && n < MAX_GENTITIES && cg_entities[n].npcClient)
	{
		return cg_entities[n].npcClient->modelName;
	}
#endif
	(void)n;
	return "";
}

static const char* PM_ModelName(void)
{
	return BG_ModelNameForClient(pm->ps->clientNum);
}

// SJE 2026-12-03: the model group's own version of anim (game/bg_modelanims.h BG_ModelAnim: Yoda, Vader, Cal, battle
// droids ...), when the model has it. BG_SetAnim (bg_panimate.c) calls it for every anim set, as SP's PM_SetAnimFinal
int BG_ModelRemapAnim(const playerState_t* ps, const animation_t* animations, const int anim)
{
	int model_anim;

	if (!ps || !animations || anim < 0 || anim >= MAX_ANIMATIONS || !BG_ModelAnimRemapped(anim))
	{
		return anim;
	}
	model_anim = BG_ModelAnim(BG_ModelNameForClient(ps->clientNum), anim);
	if (model_anim >= 0 && animations[model_anim].numFrames > 0)
	{
		return model_anim;
	}
	return anim;
}

// SJE 2026-12-02: the forward walk with the saber on (BOTH_WALK1 for the player, BOTH_WALK2 when he blocks and for
// NPCs / bots): Kyle Katarn models walk with BOTH_WALK1_KYLE, Luke models with BOTH_WALK1_LUKE, Cal models with BOTH_WALK1_CAL instead. The dual and staff walks are not
// changed. As SP
static int PM_ModelSaberWalkAnim(const int anim)
{
	if ((anim == BOTH_WALK1 || anim == BOTH_WALK2) && pm_entSelf)
	{
		// SJE 2026-12-02: the model groups' saber walks are in game/bg_modelanims.h (Kyle, Luke, Cal), as SP
		const int model_anim = BG_ModelSaberWalkAnim(PM_ModelName());
		if (model_anim >= 0 && BG_HasAnimation(pm_entSelf->localAnimIndex, model_anim))
		{
			return model_anim;
		}
	}
	return anim;
}

// SJE 2026-12-03: the model group's own walk back / run / run back / sprint and saber-off walk (game/bg_modelanims.h
// BG_ModelMoveAnim: Yoda), for the move anims PM_Footsteps picks. Saber off only with no weapon / melee / a saber. As SP
// SJE 2026-12-03: the weapon's own move anims, as MD9's PM_Footsteps: walk / walk back / run (jog) / run back / sprint
// by weapon family - pistols (BOTH_*_PISTOL; two pistols BOTH_*_DOUBLE_PISTOL / BOTH_*_DUALPISTOL), rifles
// (BOTH_*_BLASTER), heavy weapons (BOTH_*_HEAVY) and explosives (BOTH_*_GRENADE). PM_ModelMoveAnim uses it first, so
// a model group's own weapon anims (BOTH_SPRINT_PISTOL_BDROID ...) still follow (game/bg_modelanims.h). Only when the
// model has the anim. As SP
static int PM_WeaponMoveAnim(const int anim)
{
	static const int weapon_moves[5][5] =
	{
		// walk, walk back, run, run back, sprint
		{ BOTH_WALK_PISTOL, BOTH_WALKBACK_PISTOL, BOTH_JOG_PISTOL, BOTH_RUNBACK_PISTOL, BOTH_SPRINT_PISTOL },
		{ BOTH_WALK_DOUBLE_PISTOL, BOTH_WALKBACK_DUALPISTOL, BOTH_JOG_DOUBLE_PISTOL, BOTH_RUNBACK_DUALPISTOL, BOTH_SPRINT_DOUBLE_PISTOL },
		{ BOTH_WALK_BLASTER, BOTH_WALKBACK_BLASTER, BOTH_JOG_BLASTER, BOTH_RUNBACK_BLASTER, BOTH_SPRINT_BLASTER },
		{ BOTH_WALK_HEAVY, BOTH_WALKBACK_HEAVY, BOTH_JOG_HEAVY, BOTH_RUNBACK_HEAVY, BOTH_SPRINT_HEAVY },
		{ BOTH_WALK_GRENADE, BOTH_WALKBACK_GRENADE, BOTH_JOG_GRENADE, BOTH_RUNBACK_GRENADE, BOTH_SPRINT_GRENADE },
	};
	int family = 0;
	int move = 0;
	int weapon_anim;

	if (!pm_entSelf)
	{
		return anim;
	}
	switch (pm->ps->weapon)
	{
	case WP_BRYAR_PISTOL:
	case WP_STUN_BATON:
		family = 0;
		break;
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_REPEATER:
	case WP_TUSKEN_RIFLE:
		family = 2;
		break;
	case WP_BOWCASTER:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_Z6_ROTARY_CANNON:
		family = 3;
		break;
	case WP_THERMAL:
	case WP_DET_PACK:
	case WP_TRIP_MINE:
		family = 4;
		break;
	default:
		return anim;
	}
	switch (anim)
	{
	case BOTH_WALK1:
	case BOTH_WALK2:
		move = 0;
		break;
	case BOTH_WALKBACK1:
	case BOTH_WALKBACK2:
		move = 1;
		break;
	case BOTH_JOG_PISTOL:
	case BOTH_JOG_BLASTER:
		move = 2;
		break;
	case BOTH_RUNBACK1:
	case BOTH_RUNBACK2:
		move = 3;
		break;
	case BOTH_SPRINT_PISTOL:
	case BOTH_SPRINT_BLASTER:
		move = 4;
		break;
	default:
		return anim;
	}
	weapon_anim = weapon_moves[family][move];
	return BG_HasAnimation(pm_entSelf->localAnimIndex, weapon_anim) ? weapon_anim : anim;
}

static int PM_GaitThisSetHas(const int anim, const qboolean running, const qboolean backwards)
{
	if (anim < 0 || anim >= MAX_ANIMATIONS || !pm->animations || BG_IsHumanoidAnims(pm->animations)
		|| pm->animations[anim].numFrames > 0)
	{
		return anim;
	}
	const int plain = backwards ? (running ? BOTH_RUNBACK1 : BOTH_WALKBACK1) : (running ? BOTH_RUN1 : BOTH_WALK1);
	return plain >= 0 && plain < MAX_ANIMATIONS && pm->animations[plain].numFrames > 0 ? plain : anim;
}

static int PM_ModelMoveAnim(const int anim_in)
{
	const int anim = PM_WeaponMoveAnim(anim_in); // SJE 2026-12-03: the weapon family's moves first (MD9), as SP
	const qboolean saber_on = pm->ps->weapon == WP_SABER && !BG_SabersOff(pm->ps) ? qtrue : qfalse;
	// SJE 2026-12-03: every model group, with the saber on by saber style, or off / any other weapon (as SP, MD9)
	const int style = pm->ps->fd.saberAnimLevel == SS_DUAL ? 1 : pm->ps->fd.saberAnimLevel == SS_STAFF ? 2 : 0;
	int model_anim;
	int resolved_anim;

	if (!pm_entSelf || anim < 0)
	{
		return anim;
	}
	model_anim = BG_ModelMoveAnim(PM_ModelName(), anim, saber_on, style);
	resolved_anim = model_anim >= 0 && BG_HasAnimation(pm_entSelf->localAnimIndex, model_anim) ? model_anim : anim;

	switch (anim)
	{
	case BOTH_WALK_PISTOL:
	case BOTH_WALK_DOUBLE_PISTOL:
	case BOTH_WALK_BLASTER:
	case BOTH_WALK_HEAVY:
	case BOTH_WALK_GRENADE:
		return PM_GaitThisSetHas(resolved_anim, qfalse, qfalse);
	case BOTH_WALKBACK_PISTOL:
	case BOTH_WALKBACK_DUALPISTOL:
	case BOTH_WALKBACK_BLASTER:
	case BOTH_WALKBACK_HEAVY:
	case BOTH_WALKBACK_GRENADE:
		return PM_GaitThisSetHas(resolved_anim, qfalse, qtrue);
	case BOTH_JOG_PISTOL:
	case BOTH_JOG_DOUBLE_PISTOL:
	case BOTH_JOG_BLASTER:
	case BOTH_JOG_HEAVY:
	case BOTH_JOG_GRENADE:
	case BOTH_SPRINT_PISTOL:
	case BOTH_SPRINT_DOUBLE_PISTOL:
	case BOTH_SPRINT_BLASTER:
	case BOTH_SPRINT_HEAVY:
	case BOTH_SPRINT_GRENADE:
		return PM_GaitThisSetHas(resolved_anim, qtrue, qfalse);
	case BOTH_RUNBACK_PISTOL:
	case BOTH_RUNBACK_DUALPISTOL:
	case BOTH_RUNBACK_BLASTER:
	case BOTH_RUNBACK_HEAVY:
	case BOTH_RUNBACK_GRENADE:
		return PM_GaitThisSetHas(resolved_anim, qtrue, qtrue);
	default:
		return resolved_anim;
	}
}

// SJE 2026-12-03: the model group's own saber anims (game/bg_modelanims.h BG_ModelSaberAnim: Yoda's attacks,
// transitions, draw / put away, special, ready stance, saber catch), when the model has them. As SP
int PM_ModelSaberAnim(const int anim)
{
	int model_anim;

	if (!pm_entSelf || anim < 0)
	{
		return anim;
	}
	model_anim = BG_ModelSaberAnim(PM_ModelName(), anim);
	return model_anim >= 0 && BG_HasAnimation(pm_entSelf->localAnimIndex, model_anim) ? model_anim : anim;
}

// SP PM_Footsteps: crouched and not moving, BOTH_CROUCH2 with fists or a gun, BOTH_CROUCH1 otherwise
static int PM_CrouchIdleAnimForWeapon(void)
{
	switch (pm->ps->weapon)
	{
	case WP_MELEE:
	case WP_BRYAR_PISTOL:
	case WP_BRYAR_OLD:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_TUSKEN_RIFLE:
	case WP_BOWCASTER:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
		return BOTH_CROUCH2;
	default:
		return BOTH_CROUCH1;
	}
}

// a side step (MD9 PR #27; SJE MP plays JKA's own run side steps, the others when a set has them)
qboolean BG_StrafeAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_RUNSTRAFE_LEFT1:
	case BOTH_RUNSTRAFE_RIGHT1:
	case BOTH_STRAFE_LEFT1:
	case BOTH_STRAFE_RIGHT1:
	case BOTH_STRAFE_LEFT2:
	case BOTH_STRAFE_RIGHT2:
	case BOTH_STRAFE_LEFT_BLASTER:
	case BOTH_STRAFE_RIGHT_BLASTER:
	case BOTH_STRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_STRAFE_RIGHT_DOUBLE_PISTOL:
	case BOTH_STRAFE_LEFT_HEAVY:
	case BOTH_STRAFE_RIGHT_HEAVY:
	case BOTH_STRAFE_LEFT_PISTOL:
	case BOTH_STRAFE_RIGHT_PISTOL:
	case BOTH_RUNSTRAFE_LEFT2:
	case BOTH_RUNSTRAFE_RIGHT2:
	case BOTH_RUNSTRAFE_LEFT_BLASTER:
	case BOTH_RUNSTRAFE_RIGHT_BLASTER:
	case BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_RUNSTRAFE_RIGHT_DOUBLE_PISTOL:
	case BOTH_RUNSTRAFE_LEFT_HEAVY:
	case BOTH_RUNSTRAFE_RIGHT_HEAVY:
	case BOTH_RUNSTRAFE_LEFT_PISTOL:
	case BOTH_RUNSTRAFE_RIGHT_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

// SP PM_StrafeLeftAnim: ... a side step to the left
qboolean BG_StrafeLeftAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STRAFE_LEFT1:
	case BOTH_RUNSTRAFE_LEFT1:
	case BOTH_STRAFE_LEFT2:
	case BOTH_RUNSTRAFE_LEFT2:
	case BOTH_STRAFE_LEFT_BLASTER:
	case BOTH_STRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_STRAFE_LEFT_HEAVY:
	case BOTH_STRAFE_LEFT_PISTOL:
	case BOTH_RUNSTRAFE_LEFT_BLASTER:
	case BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_RUNSTRAFE_LEFT_HEAVY:
	case BOTH_RUNSTRAFE_LEFT_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

// After a jump: the take-off (set without a timer) has played out in the air - its last frame stood still until
// landing before (as SP's PM_JumpIntoAirLoop, DH 2026-11-29). MP's shared code cannot ask Ghoul2 for the frame: the
// time each client's legs took their anim is kept here (game and cgame each keep their own; both see the same commands)
// (SJE port of MD9 PR #27: no animation styles here - the set's own BOTH_INAIR* clips)
static int pm_airLoopLegsAnim[MAX_GENTITIES];
static int pm_airLoopLegsTime[MAX_GENTITIES];

static int PM_InAirLoopForTakeOff(const int base_anim)
{
	switch (base_anim)
	{
	case BOTH_JUMP1:
	case BOTH_JUMP2:
	case BOTH_FLIP_F: // a forward flip ends facing forward
		return BOTH_INAIR1;
	case BOTH_JUMPBACK1:
		return BOTH_INAIRBACK1;
	case BOTH_JUMPLEFT1:
		return BOTH_INAIRLEFT1;
	case BOTH_JUMPRIGHT1:
		return BOTH_INAIRRIGHT1;
	default:
		return -1;
	}
}

// every pmove: when did the legs take the anim they are in
static void PM_NoteLegsAnimTime(void)
{
	const int num = pm->ps->clientNum;
	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	if (pm_airLoopLegsAnim[num] != pm->ps->legsAnim || pm_airLoopLegsTime[num] > pm->cmd.serverTime)
	{
		pm_airLoopLegsAnim[num] = pm->ps->legsAnim;
		pm_airLoopLegsTime[num] = pm->cmd.serverTime;
	}
}

static void PM_JumpIntoAirLoop(void)
{
	const int num = pm->ps->clientNum;
	if (num < 0 || num >= MAX_GENTITIES || !pm->animations || pm->ps->legsTimer > 0
		|| pm->ps->legsAnim < 0 || pm->ps->legsAnim >= MAX_ANIMATIONS)
	{
		return;
	}
	const int base = pm->ps->legsAnim;
	const int loop_anim = PM_InAirLoopForTakeOff(base);
	if (loop_anim < 0 || loop_anim >= MAX_ANIMATIONS
		|| pm->animations[loop_anim].numFrames <= 2 || pm->animations[loop_anim].loopFrames < 0)
	{
		// not a take-off, or no real in-air loop in this set (JKA's 2-frame BOTH_INAIR1): the take-off's last frame
		// stays, as before
		return;
	}
	const animation_t* take_off = &pm->animations[pm->ps->legsAnim];
	const int played = (take_off->numFrames - 1) * abs(take_off->frameLerp);
	if (pm_airLoopLegsAnim[num] != pm->ps->legsAnim || pm->cmd.serverTime - pm_airLoopLegsTime[num] < played)
	{
		return;
	}
	// the upper body goes along when it only follows the legs
	const int parts = pm->ps->torsoAnim == base && pm->ps->torsoTimer <= 0 ? SETANIM_BOTH : SETANIM_LEGS;
	PM_SetAnim(parts, loop_anim, SETANIM_FLAG_OVERRIDE);
}

static int pm_rollCmdAnim = -1; // the roll clip whose move command PmoveSingle put into pm->cmd in this move, or -1

extern stringID_table_t animTable[MAX_ANIMATIONS + 1];

// (DH 2026-12-10) A sprint clip by its name (BOTH_SPRINT, BOTH_SPRINT_PISTOL, BOTH_SPRINT_BLASTER_BDROID ...)
static qboolean PM_IsSprintAnim(const int anim)
{
	return anim >= 0 && anim < MAX_ANIMATIONS && animTable[anim].name && strstr(animTable[anim].name, "SPRINT") ? qtrue : qfalse;
}

// (DH 2026-12-10) On the ground the legs have left the sprint, but the upper body still plays it: nothing put a new torso
// anim over it (the stun baton has no aim / ready pose of its own for the walk), so the torso sprinted on while the legs
// walked. The torso goes with the legs again; the torso code sets its weapon pose over that as usual.
static void PM_TorsoLeaveSprint(void)
{
	const int torso = pm->ps->torsoAnim;
	const int legs = pm->ps->legsAnim;

	if (pm->ps->groundEntityNum == ENTITYNUM_NONE || torso == legs)
	{
		return;
	}
	// The pistol walk (Jace 2026-12-12, the same in SP and MP): the legs walk with BOTH_WALK_PISTOL, the upper body plays
	// BOTH_WALK8 over it. One pistol (two have their own walk), not while aiming (walk + block), shooting, a held torso
	// anim or a grip / lightning; anyone who walks with it (players, bots, NPCs). Also straight out of a run or sprint
	if (legs == BOTH_WALK_PISTOL && pm->ps->weapon == WP_BRYAR_PISTOL && !(pm->ps->eFlags & EF3_DUAL_WEAPONS)
		&& !(pm->cmd.buttons & BUTTON_WALKING && pm->cmd.buttons & BUTTON_BLOCK)
		&& !(pm->ps->fd.forcePowersActive & (1 << FP_GRIP | 1 << FP_LIGHTNING))
		&& pm->ps->weaponTime <= 0 && pm->ps->torsoTimer <= 0 && !(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
		&& pm->animations && pm->animations[BOTH_WALK8].numFrames > 0)
	{
		if (torso != BOTH_WALK8)
		{
			PM_SetAnim(SETANIM_TORSO, BOTH_WALK8, SETANIM_FLAG_NORMAL);
		}
		return;
	}
	if (PM_IsSprintAnim(torso) && !PM_IsSprintAnim(legs))
	{
		PM_SetAnim(SETANIM_TORSO, legs, SETANIM_FLAG_OVERRIDE);
		return;
	}
	// (2026-12-12, Jace) Aiming while walking, then block let go and walking on: the aim pose stayed on the upper body
	// until walk was let go and pressed again (the torso code sets no pose while he moves). Now it goes to the gun's
	// walking pose (PM_GetWeaponReadyAnim, as from a stop; the pistol's BOTH_WALK8 above). Not while still aiming, nor
	// while the gun holds its aim after a shot (PM_HoldsGunAim), a shot or another torso anim plays
	if (PM_WalkingAnim(legs) && pm->ps->weapon > WP_NONE && pm->ps->weapon < WP_NUM_WEAPONS
		&& pm->ps->weapon != WP_SABER && pm->ps->weapon != WP_MELEE && pm->ps->weapon != WP_EMPLACED_GUN
		&& !(pm->cmd.buttons & BUTTON_WALKING && pm->cmd.buttons & BUTTON_BLOCK)
		&& !(pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
		&& !PM_HoldsGunAim()
		&& !(pm->ps->weapon == WP_DISRUPTOR && pm->ps->zoomMode == 1) // (the scope holds its own pose)
		&& pm->ps->weaponTime <= 0 && pm->ps->torsoTimer <= 0
		&& (torso == WeaponAimAnim[pm->ps->weapon] || torso == WeaponAimAnim2[pm->ps->weapon]
			|| torso == WeaponAltAimAnim[pm->ps->weapon] || torso == WeaponAltAimAnim2[pm->ps->weapon]))
	{
		const int pose = PM_GetWeaponReadyAnim();

		if (pose != torso)
		{
			PM_StartTorsoAnim(pose);
		}
		return;
	}
	// (2026-12-12, Jace's video) From a run into a walk with a gun: the run / jog clip is set on the whole body
	// (BOTH_JOG_BLASTER, BOTH_JOG_PISTOL ...), the walk on the legs only, and the torso code sets no pose while he moves
	// (PM_CanSetWeaponReadyAnim) - the upper body went on in the run's lean until walk was let go and pressed again. Now
	// it takes the gun's walking pose (PM_GetWeaponReadyAnim: as when he starts to walk from a stop). Not with the saber,
	// fists or no weapon (their own torso code), nor while aiming (walk + block: the aim pose), a shot or another torso
	// anim plays
	if (pm->ps->weapon != WP_SABER && pm->ps->weapon != WP_NONE && pm->ps->weapon != WP_MELEE
		&& pm->ps->weapon != WP_EMPLACED_GUN
		&& !(pm->cmd.buttons & BUTTON_WALKING && pm->cmd.buttons & BUTTON_BLOCK)
		&& PM_RunningAnim(torso) && PM_WalkingAnim(legs) && !PM_RunningAnim(legs)
		&& pm->ps->weaponTime <= 0 && pm->ps->torsoTimer <= 0)
	{
		const int pose = PM_GetWeaponReadyAnim();

		if (pose != torso)
		{
			PM_StartTorsoAnim(pose);
		}
	}
}

static void PM_Footsteps(void)
{
	float bobmove = 0.0f;
	int old = 0;
	int setAnimFlags = 0;

	// Safety: ensure pm and pm->ps exist before accessing them
	if (!pm || !pm->ps)
	{
		Com_Printf("PM_Footsteps: pm or pm->ps was NULL\n");
		return;
	}

	//Holding Block Button
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (pm->cmd.buttons & BUTTON_BLOCK)) ? qtrue : qfalse;
	const qboolean is_wanting_sprint = ((pm->cmd.forwardmove || pm->cmd.rightmove) && (pm->cmd.buttons & BUTTON_BLOCK) && ((!(pm->cmd.buttons & BUTTON_WALKING))) && (pm->ps->sprintFuel > 15)) ? qtrue : qfalse;

	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);

	if (PM_SpinningSaberAnim(pm->ps->legsAnim) && pm->ps->legsTimer)
	{
		//spinning
		return;
	}
	if ((pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND || pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND2
		|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND) && pm->ps->legsTimer > 0)
	{// the force long leap's landing slide plays out, as SP (MP lands after the move, so the run key was still seen here)
		return;
	}
	if (PM_InKnockDown(pm->ps) || BG_InRoll(pm->ps, pm->ps->legsAnim))
	{
		//don't interrupt knockdowns with footstep stuff.
		return;
	}
	if (pm_rollCmdAnim != -1 && pm->ps->legsAnim == pm_rollCmdAnim)
	{// The roll's hold has run out in this move: pm->cmd still holds the roll's own move command (PM_CmdForRoll), not
		// the player's keys. MP started the run with it for one move, also when he stood after the roll. SP goes from
		// the roll to the stand, or to the gait of the keys he holds - as the next move does here.
		return;
	}

	// trying to move laterally
	if (PM_IsCreatureOf(CLASS_RANCOR, BCLASS_RANCOR) || PM_IsCreatureOf(CLASS_WAMPA, BCLASS_WAMPA))
	{
		// Rancor & Wampa: only override turn anims on legs (no torso)
		if (pm->ps->legsAnim == BOTH_TURN_LEFT1 ||
			pm->ps->legsAnim == BOTH_TURN_RIGHT1)
		{
			setAnimFlags |= SETANIM_FLAG_OVERRIDE;
		}
	}
	else
	{
		// all other NPCs
		if (((PM_InSaberAnim(pm->ps->legsAnim) == qtrue &&
			PM_SpinningSaberAnim(pm->ps->legsAnim) == qfalse &&
			PM_SaberInBrokenParry(pm->ps->saberMove) == qfalse) ||
			PM_SaberStanceAnim(pm->ps->legsAnim) == qtrue ||
			PM_SaberDrawPutawayAnim(pm->ps->legsAnim) == qtrue ||
			PM_LandingAnim(pm->ps->legsAnim) == qtrue ||
			PM_PainAnim(pm->ps->legsAnim) == qtrue ||
			PM_ForceAnim(pm->ps->legsAnim) == qtrue) ||
			pm->ps->legsAnim == BOTH_BUTTON_HOLD ||
			pm->ps->legsAnim == BOTH_BUTTON_RELEASE ||
			(pm->ps->legsAnim == BOTH_STAND1TO2 || pm->ps->legsAnim == BOTH_S1_S6_GRIEV || pm->ps->legsAnim == BOTH_STAND1TO2_CAL || pm->ps->legsAnim == BOTH_STAND1TO2_MAUL || pm->ps->legsAnim == BOTH_STAND1TO2_VADER || pm->ps->legsAnim == BOTH_STAND1TO2_YODA) ||
			(pm->ps->legsAnim == BOTH_STAND2TO1 || pm->ps->legsAnim == BOTH_STAND2TO1_CAL || pm->ps->legsAnim == BOTH_STAND2TO1_MAUL || pm->ps->legsAnim == BOTH_STAND2TO1_VADER || pm->ps->legsAnim == BOTH_STAND2TO1_YODA) ||
			is_wanting_sprint)
		{
			// legs are in a saber anim, and not spinning — override it
			setAnimFlags |= SETANIM_FLAG_OVERRIDE;
		}
	}

	//
	// calculate speed and cycle to be used for
	// all cyclic walking effects
	//
	pm->xyspeed = sqrt(pm->ps->velocity[0] * pm->ps->velocity[0] + pm->ps->velocity[1] * pm->ps->velocity[1]);
	PM_NoteLegsAnimTime();

	if (pm->ps->groundEntityNum == ENTITYNUM_NONE) //not on the ground
	{
		// airborne leaves position in cycle intact, but doesn't advance
		if (pm->waterlevel > 1) // swimming
		{
			if (pm->ps->weapon == WP_SABER && !pm->ps->saberHolstered)
			{//rww - force saber to holster when swimming
				pm->ps->saberHolstered = 2;
#ifdef _GAME
				gentity_t* self = &g_entities[pm->ps->clientNum];
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/saber/saberoff.mp3"));
#endif
			}
			else
			{
				if (PM_IsGunner() == qtrue)
				{
#ifdef _GAME
					gentity_t* self = &g_entities[pm->ps->clientNum];
					G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/change.wav"));
#endif
				}
			}
			pm->cmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER | BUTTON_DASH);//don't allow attacks while swimming

			if (pm->ps->pm_flags & PMF_LADDER || pm->watertype & CONTENTS_LADDER)
			{//on a ladder
				PM_LadderAnim();
			}
			else
			{//not on a ladder
				PM_SwimFloatAnim();
			}
		}
		else
		{// after a jump: the take-off played out -> the figure's in-air loop
			PM_JumpIntoAirLoop();
		}
		return;
	}
	// if not trying to move - or pressing against something without getting on (PM_CheckMoveBlocked)
	else if ((!pm->cmd.forwardmove && !pm->cmd.rightmove) || pm->ps->speed == 0 || pm_moveBlocked)
	{// not trying to move
		// standing: no sprint. (The sprint flags were cleared in the moving branches below only: they stayed set, and the
		// stamina went on draining, when he stopped by letting go of forward first or stood at a wall; Bug 72, DH 2026-12-01)
		PM_RemoveSprintFlag(qtrue);
		// as SP: no move input = the stand anim at once (MP waited for xyspeed < 5, and meanwhile the walk / run
		// anim, played at the moving speed (CG_NoFootSlideScale), slowed down to a freeze while stopping)
		if (qtrue)
		{
			pm->ps->bobCycle = 0; // start at beginning of cycle again

			if (PM_IsCreatureOf(CLASS_RANCOR, BCLASS_RANCOR))
			{
				if (pm->ps->eFlags2 & EF2_USE_ALT_ANIM)
				{//holding someone
					PM_ContinueLegsAnim(BOTH_STAND4);
				}
				else if (pm->ps->eFlags2 & EF2_ALERTED)
				{//have an enemy or have had one since we spawned
					PM_ContinueLegsAnim(BOTH_STAND2);
				}
				else
				{//just stand there
					PM_ContinueLegsAnim(BOTH_STAND1);
				}
			}
			else if (PM_IsCreatureOf(CLASS_WAMPA, BCLASS_WAMPA))
			{
				if (pm->ps->eFlags2 & EF2_USE_ALT_ANIM)
				{//holding a victim
					PM_ContinueLegsAnim(BOTH_HOLD_IDLE); // as SP
				}
				else
				{//not holding a victim
					PM_ContinueLegsAnim(BOTH_STAND1);
				}
			}
			else if (pm->ps->pm_flags & PMF_DUCKED || pm->ps->pm_flags & PMF_ROLLING)
			{// SJE 2026-12-02 (SP -> MP unification): as SP, BOTH_CROUCH2 with fists or a gun, BOTH_CROUCH1 otherwise
				if (!PM_InOnGroundAnim(pm->ps->legsAnim) && !PM_AdjustStandAnimForSlope())
				{
					const int crouchAnim = PM_CrouchIdleAnimForWeapon();

					if (pm->ps->legsAnim != crouchAnim)
					{
						PM_SetAnim(SETANIM_LEGS, crouchAnim, setAnimFlags);
					}
					else
					{
						PM_ContinueLegsAnim(crouchAnim);
					}
				}
			}
			else
			{// SJE 2026-12-02 (SP -> MP unification): the same stand anims as SP PM_Footsteps
				if (PM_SJE_CLASS(CLASS_GALAKMECH, BCLASS_GALAKMECH))
				{//NOTE: stand1 is with the helmet retracted, stand1to2 is the helmet going into place
					PM_SetAnim(SETANIM_BOTH, BOTH_STAND2, SETANIM_FLAG_NORMAL);
				}
				else if (PM_SJE_CLASS(CLASS_SBD, BCLASS_SBD))
				{
					PM_ContinueLegsAnim(SBD_WEAPON_STANDING);
				}
				else if (pm->ps->weapon == WP_SABER && !BG_SabersOff(pm->ps))
				{//saber is on, so use the idle stance
					if (!PM_AdjustStandAnimForSlope())
					{//not on a slope, so use the normal stance
						if (is_holding_block_button)
						{//blocking
							if (pm->ps->fd.saberAnimLevel == SS_DUAL)
							{
								PM_ContinueLegsAnim(PM_LegsSlopeBackTransition(PM_BlockingPoseForsaber_anim_levelDual()));
							}
							else if (pm->ps->fd.saberAnimLevel == SS_STAFF)
							{
								PM_ContinueLegsAnim(PM_LegsSlopeBackTransition(PM_BlockingPoseForsaber_anim_levelStaff()));
							}
							else
							{
								PM_ContinueLegsAnim(PM_LegsSlopeBackTransition(PM_BlockingPoseForsaber_anim_levelSingle()));
							}
						}
						else
						{
							PM_ContinueLegsAnim(PM_LegsSlopeBackTransition(PM_IdlePoseForsaber_anim_level()));
						}
					}
				}
				else if (PM_FootstepsAsNPC()
					&& (pm->ps->weapon == WP_BRYAR_PISTOL || pm->ps->weapon == WP_BLASTER || pm->ps->weapon == WP_DISRUPTOR
						|| pm->ps->weapon == WP_BOWCASTER || pm->ps->weapon == WP_REPEATER || pm->ps->weapon == WP_DEMP2
						|| pm->ps->weapon == WP_FLECHETTE || pm->ps->weapon == WP_ROCKET_LAUNCHER || pm->ps->weapon == WP_THERMAL
						|| pm->ps->weapon == WP_TRIP_MINE))
				{//NPC (and bot) being careful or carrying a 2-handed weapon: BOTH_STAND3 (don't auto-override the guard idles)
					const int old_anim = pm->ps->legsAnim;
					if (old_anim != BOTH_GUARD_LOOKAROUND1 && (old_anim != BOTH_GUARD_IDLE1 && old_anim != BOTH_GUARD_IDLE1_BDROID)
						&& old_anim != BOTH_STAND2TO4 && old_anim != BOTH_STAND4TO2 && old_anim != BOTH_STAND4)
					{
						if (!PM_AdjustStandAnimForSlope())
						{
							PM_ContinueLegsAnim(PM_LegsSlopeBackTransition(BOTH_STAND3));
						}
					}
				}
				else if (!PM_AdjustStandAnimForSlope())
				{
					if (PM_SJE_CLASS(CLASS_IMPERIAL, BCLASS_IMPERIAL))
					{// the imps stand is 4, not 1
						PM_ContinueLegsAnim(PM_LegsSlopeBackTransition(BOTH_STAND4));
					}
					else
					{// saber off, fists, no weapon, explosives, and the player with a gun
						PM_ContinueLegsAnim(PM_LegsSlopeBackTransition(BOTH_STAND1));
					}
				}
			}
		}
		return;
	}

	if (pm->ps->pm_flags & PMF_DUCKED)
	{// ducked
		int rolled = 0;

		bobmove = 0.5; // ducked characters bob much faster

		if (!PM_InOnGroundAnim(pm->ps->legsAnim) //not on the ground
			&& (!PM_InRollIgnoreTimer(pm->ps) ||
				(!pm->ps->legsTimer && pm->cmd.upmove < 0)))//not in a roll (or you just finished one and you're still holding crouch)
		{
			if ((PM_RunningAnim(pm->ps->legsAnim)
				|| pm->ps->legsAnim == BOTH_FORCEHEAL_START
				|| PM_CanRollFromSoulCal(pm->ps)
				|| pm->cmd.buttons & BUTTON_DASH) && !BG_InRoll(pm->ps, pm->ps->legsAnim))
			{
				//roll!
				rolled = PM_TryRoll();
			}

			if (!rolled)
			{
				//if the roll failed or didn't attempt, do standard crouching anim stuff.
				if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
				{
					if (pm->ps->legsAnim != BOTH_CROUCH1WALKBACK)
					{
						PM_SetAnim(SETANIM_LEGS, BOTH_CROUCH1WALKBACK, setAnimFlags);
					}
					else
					{
						PM_ContinueLegsAnim(BOTH_CROUCH1WALKBACK);
					}
				}
				else
				{
					if (pm->ps->legsAnim != BOTH_CROUCH1WALK)
					{
						PM_SetAnim(SETANIM_LEGS, BOTH_CROUCH1WALK, setAnimFlags);
					}
					else
					{
						PM_ContinueLegsAnim(BOTH_CROUCH1WALK);
					}
				}
#ifdef _GAME
				if (!Q_irand(0, 19))
				{
					//5% chance of making an alert
					AddSoundEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 16, AEL_MINOR, qtrue, qtrue);
				}
#endif
			}
			else
			{
				//otherwise send us into the roll
				pm->ps->legsTimer = 0;
				pm->ps->legsAnim = 0;
				PM_SetAnim(SETANIM_BOTH, rolled, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				PM_AddEventWithParm(EV_ROLL, 0);
				pm->maxs[2] = pm->ps->crouchheight; //CROUCH_MAXS_2;
				pm->ps->viewheight = DEFAULT_VIEWHEIGHT;
				pm->ps->pm_flags &= ~PMF_DUCKED;
				pm->ps->pm_flags |= PMF_ROLLING;
#ifdef _GAME
				AddSoundEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 128, AEL_MINOR, qtrue, qtrue);
#endif
			}
		}
		// ducked characters can't sprint (as SP)
		PM_RemoveSprintFlag(qtrue);
	}
	else if (pm->ps->pm_flags & PMF_ROLLING &&
		!BG_InRoll(pm->ps, pm->ps->legsAnim) &&
		!PM_InRollComplete(pm->ps, pm->ps->legsAnim))
	{// rolling
		bobmove = 0.5; // ducked characters bob much faster

		if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
		{
			if (pm->ps->legsAnim != BOTH_CROUCH1WALKBACK)
			{
				PM_SetAnim(SETANIM_LEGS, BOTH_CROUCH1WALKBACK, setAnimFlags);
			}
			else
			{
				PM_ContinueLegsAnim(BOTH_CROUCH1WALKBACK);
			}
		}
		else
		{
			if (pm->ps->legsAnim != BOTH_CROUCH1WALK)
			{
				PM_SetAnim(SETANIM_LEGS, BOTH_CROUCH1WALK, setAnimFlags);
			}
			else
			{
				PM_ContinueLegsAnim(BOTH_CROUCH1WALK);
			}
		}
	}
	else
	{// not ducked or rolling
		int desiredAnim = -1;
		int strafeAnim = -1;

		if (((pm->ps->legsAnim == BOTH_FORCELAND1 || pm->ps->legsAnim == BOTH_FORCELAND1_VADER) ||
			pm->ps->legsAnim == BOTH_FORCELANDBACK1 ||
			pm->ps->legsAnim == BOTH_FORCELANDRIGHT1 ||
			pm->ps->legsAnim == BOTH_FORCELANDLEFT1) &&
			pm->ps->legsTimer > 0)
		{
			//let it finish first
			bobmove = 0.2f;
		}
		else if ((strafeAnim = PM_StrafeLegsAnimMP(is_holding_block_button)) != -1)
		{// SP: moving only sideways - a side step (PM_StrafeLegsAnimMP), not a run / walk with the legs turned (MD9 PR #27)
			bobmove = pm->cmd.buttons & BUTTON_WALKING ? 0.3f : 0.4f;
			desiredAnim = strafeAnim;
			PM_RemoveSprintFlag(qtrue);
		}
		else if (!(pm->cmd.buttons & BUTTON_WALKING))
		{//running
			bobmove = 0.4f; // faster speeds bob faster

			if (PM_IsCreatureOf(CLASS_WAMPA, BCLASS_WAMPA) && !(pm->ps->pm_flags & PMF_BACKWARDS_RUN))
			{
				if (pm->ps->eFlags2 & EF2_USE_ALT_ANIM)
				{
					//full on run, on all fours
					desiredAnim = BOTH_RUN1;
				}
				else
				{
					//regular, upright run
					desiredAnim = BOTH_RUN2;
				}
			}
			else if (PM_IsCreatureOf(CLASS_RANCOR, BCLASS_RANCOR))
			{
				//no run anims
				if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
				{
					desiredAnim = BOTH_WALKBACK1;
				}
				else
				{
					desiredAnim = BOTH_WALK1;
				}
			}
			else if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
			{ //backpedaling
				if (pm->ps->weapon != WP_SABER)
				{
					if (PM_SJE_CLASS(CLASS_SBD, BCLASS_SBD)) // as SP: the SBD class (not the weapon)
					{
						desiredAnim = SBD_RUNBACK_NORMAL;
					}
					else
					{
						desiredAnim = BOTH_RUNBACK1;
					}
				}
				else
				{
					switch (pm->ps->fd.saberAnimLevel)
					{
					case SS_STAFF:
						if (pm->ps->saberHolstered > 1)
						{
							//saber off
							desiredAnim = BOTH_RUNBACK1;
						}
						else
						{
							desiredAnim = BOTH_RUNBACK2;
						}
						break;
					case SS_DUAL:
						if (pm->ps->saberHolstered > 1)
						{
							//sabers off
							desiredAnim = BOTH_RUNBACK1;
						}
						else
						{
							desiredAnim = BOTH_RUNBACK2;
						}
						break;
					case SS_FAST:
					case SS_MEDIUM:
					case SS_STRONG:
					case SS_DESANN:
					case SS_BLASTER: // SS_BLASTER (2026-10-14)
					case SS_TAVION:
						if (pm->ps->saberHolstered)
						{
							//saber off
							desiredAnim = BOTH_RUNBACK1;
						}
						else
						{
							desiredAnim = BOTH_RUNBACK2;
						}
						break;
					default:
						if (pm->ps->saberHolstered)
						{
							//saber off
							desiredAnim = BOTH_RUNBACK1;
						}
						else
						{
							desiredAnim = BOTH_RUNBACK2;
						}
						break;
					}
				}
			}
			else
			{//forward running or sprinting. SJE 2026-12-02 (SP -> MP unification): the same anims as SP PM_Footsteps
				const qboolean sjeSaberOn = pm->ps->weapon == WP_SABER && !BG_SabersOff(pm->ps) ? qtrue : qfalse;
				const qboolean sjeNotFiring = !pm->ps->weaponTime && !PM_HoldsGunAim() ? qtrue : qfalse; //not firing (nor holding the aim after a shot)

				if (PM_SJE_CLASS(CLASS_GALAKMECH, BCLASS_GALAKMECH))
				{
					PM_SetAnim(SETANIM_BOTH, pm->ps->weapon == WP_NONE ? BOTH_WALK1 : BOTH_WALK2, SETANIM_FLAG_NORMAL); // no run anim
					PM_RemoveSprintFlag(qtrue);
				}
				else if (sjeSaberOn)
				{// saber running anims
					if (pm->ps->fd.forcePowersActive & (1 << FP_SPEED))
					{
						PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT), SETANIM_FLAG_NORMAL);
					}
					else if (pm->ps->fd.saberAnimLevel == SS_STAFF)
					{
						if (is_wanting_sprint) // staff sprint here
						{
							PM_SetAnim(SETANIM_BOTH, BOTH_RUN_STAFF, SETANIM_FLAG_NORMAL);
							PM_HandleSprint(qtrue);
						}
						else
						{
							PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_RUN1), SETANIM_FLAG_NORMAL);
							PM_RemoveSprintFlag(qtrue);
						}
					}
					else if (pm->ps->fd.saberAnimLevel == SS_DUAL)
					{
						if (is_wanting_sprint) //dual sprint here
						{
							if (saber1 && (saber1->type == SABER_DUAL_GRIE || saber1->type == SABER_DUAL_GRIE4))
							{
								PM_SetAnim(SETANIM_BOTH, BOTH_RUN7, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(SETANIM_BOTH, BOTH_RUN_DUAL, SETANIM_FLAG_NORMAL);
							}
							PM_HandleSprint(qtrue);
						}
						else
						{
							PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_RUN1), SETANIM_FLAG_NORMAL);
							PM_RemoveSprintFlag(qtrue);
						}
					}
					else
					{// single saber styles
						if (is_wanting_sprint) // single sprint here
						{
							PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT_SABER), SETANIM_FLAG_NORMAL);
							PM_HandleSprint(qtrue);
						}
						else
						{
							if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND || saber1->type == SABER_SINGLE_ASBACKHAND)) //saber backhand
							{
								PM_SetAnim(SETANIM_BOTH, BOTH_RUN_STAFF, SETANIM_FLAG_NORMAL);
							}
							else if (saber1 && saber1->type == SABER_SINGLE_YODA) //saber yoda
							{
								PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_RUN10), SETANIM_FLAG_NORMAL);
							}
							else if (saber1 && (saber1->type == SABER_DUAL_GRIE || saber1->type == SABER_DUAL_GRIE4)) //saber kylo
							{
								PM_SetAnim(SETANIM_BOTH, BOTH_RUN7, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_RUN1), SETANIM_FLAG_NORMAL);
							}
							PM_RemoveSprintFlag(qtrue);
						}
					}
				}
				else if (pm->ps->weapon == WP_BRYAR_PISTOL)
				{// pistols (SP WP_BLASTER_PISTOL / WP_BRYAR_PISTOL)
					if (is_wanting_sprint)
					{
						if (sjeNotFiring)
						{
							PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT_PISTOL), SETANIM_FLAG_NORMAL); // full sprint anim (SJE 2026-12-02: was BOTH_SPRINT), as SP
						}
						else
						{
							desiredAnim = BOTH_RUN1; // sprinting and firing, so use legs anim
						}
						PM_HandleSprint(qtrue);
					}
					else
					{
						if (sjeNotFiring)
						{
							PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_JOG_PISTOL), SETANIM_FLAG_NORMAL); // run anim (SJE 2026-12-02: was BOTH_RUN5), as SP
						}
						else
						{
							desiredAnim = BOTH_RUN1; // running and firing, so use legs anim
						}
						PM_RemoveSprintFlag(qtrue);
					}
				}
				else if (pm->ps->weapon == WP_BOWCASTER ||
					pm->ps->weapon == WP_FLECHETTE ||
					pm->ps->weapon == WP_DISRUPTOR ||
					pm->ps->weapon == WP_TUSKEN_RIFLE ||
					pm->ps->weapon == WP_DEMP2 ||
					pm->ps->weapon == WP_REPEATER ||
					pm->ps->weapon == WP_Z6_ROTARY_CANNON ||
					pm->ps->weapon == WP_BLASTER ||
					pm->ps->weapon == WP_CONCUSSION ||
					pm->ps->weapon == WP_ROCKET_LAUNCHER ||
					pm->ps->weapon == WP_STUN_BATON ||
					pm->ps->weapon == WP_THERMAL || // SJE 2026-12-03: explosives jog / sprint too (BOTH_JOG_GRENADE ..., MD9), as SP
					pm->ps->weapon == WP_DET_PACK ||
					pm->ps->weapon == WP_TRIP_MINE)
				{// rifles and heavy weapons (and the stun baton, as SP)
					if (is_wanting_sprint)
					{
						if (sjeNotFiring)
						{
							PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT_BLASTER), SETANIM_FLAG_NORMAL); // full sprint anim (SJE 2026-12-02: was BOTH_RUN3_MP), as SP
						}
						else
						{
							desiredAnim = BOTH_JOG_BLASTER; // sprinting and firing, so use legs anim (SJE 2026-12-02: was BOTH_RUN3), as SP
						}
						PM_HandleSprint(qtrue);
					}
					else
					{
						if (sjeNotFiring)
						{
							PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_JOG_BLASTER), SETANIM_FLAG_NORMAL); // run anim (SJE 2026-12-02: was BOTH_RUN3), as SP
						}
						else
						{
							desiredAnim = BOTH_JOG_BLASTER; // running and firing, so use legs anim (SJE 2026-12-02: was BOTH_RUN3), as SP
						}
						PM_RemoveSprintFlag(qtrue);
					}
				}
				else
				{// fists, no weapon, explosives, saber off, the SBD pistol: the class runs first, as SP
					if (pm->ps->weapon == WP_BRYAR_OLD)
					{// SP WP_SBD_PISTOL
						if (sjeNotFiring)
						{
							PM_SetAnim(SETANIM_BOTH, SBD_RUNING_WEAPON, setAnimFlags);
						}
						else
						{
							desiredAnim = SBD_RUNING_WEAPON;
						}
						PM_RemoveSprintFlag(qtrue);
					}
					else if (PM_SJE_CLASS(CLASS_JAWA, BCLASS_JAWA))
					{
						PM_SetAnim(SETANIM_BOTH, BOTH_RUN4, setAnimFlags);
						bobmove = 0.2f;
						PM_RemoveSprintFlag(qtrue);
					}
					else if (PM_SJE_CLASS(CLASS_VADER, BCLASS_VADER))
					{
						PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_VADERRUN1), setAnimFlags);
						PM_RemoveSprintFlag(qtrue);
					}
					else if (PM_SJE_CLASS(CLASS_SBD, BCLASS_SBD))
					{
						desiredAnim = SBD_RUNING_WEAPON;
						PM_RemoveSprintFlag(qtrue);
					}
					else if (pm->ps->fd.forcePowersActive & (1 << FP_SPEED) && pm->ps->fd.forcePowerLevel[FP_SPEED] > FORCE_LEVEL_1)
					{// in force speed
						desiredAnim = BOTH_SPRINT;
						PM_RemoveSprintFlag(qtrue);
					}
					else if (PM_SJE_CLASS(CLASS_WOOKIE, BCLASS_WOOKIE) || PM_SJE_CLASS(CLASS_WOOKIE, BCLASS_WOOKIEMELEE)
						|| PM_SJE_CLASS(CLASS_WOOKIE, BCLASS_CHEWIE)
						|| PM_SJE_CLASS(CLASS_GRAN, BCLASS_GRAN) || PM_SJE_CLASS(CLASS_GRAN, BCLASS_GRAN_SHOOTER)
						|| pm->ps->fd.forcePowersActive & (1 << FP_RAGE)
						|| PM_SJE_CLASS(CLASS_TUSKEN, BCLASS_TUSKEN_RAIDER) || PM_SJE_CLASS(CLASS_TUSKEN, BCLASS_TUSKEN_SNIPER))
					{// wookie, gran, force rage, tusken
						desiredAnim = BOTH_RUN7;
						PM_RemoveSprintFlag(qtrue);
					}
					else if (PM_SJE_CLASS(CLASS_NOGHRI, BCLASS_NOGHRI))
					{
						desiredAnim = BOTH_RUN8;
						PM_RemoveSprintFlag(qtrue);
					}
					else if (PM_SJE_CLASS(CLASS_MARK1, BCLASS_MARK1) || PM_SJE_CLASS(CLASS_MARK2, BCLASS_MARK2))
					{
						desiredAnim = BOTH_RUN1;
						PM_RemoveSprintFlag(qtrue);
					}
					else
					{
						const qboolean sjeBothAnim = pm->ps->weapon == WP_SABER || pm->ps->weapon == WP_MELEE || pm->ps->weapon == WP_THERMAL
							|| pm->ps->weapon == WP_DET_PACK || pm->ps->weapon == WP_TRIP_MINE ? qtrue : qfalse; // as before: the torso follows the legs

						if (pm->ps->fd.forcePowersActive & (1 << FP_SPEED))
						{
							PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT), SETANIM_FLAG_NORMAL);
						}
						else if (is_wanting_sprint)
						{
							if (sjeBothAnim)
							{
								PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT_SABER_MP), SETANIM_FLAG_NORMAL);
							}
							else
							{
								desiredAnim = BOTH_SPRINT_SABER_MP;
							}
							PM_HandleSprint(qtrue);
						}
						else
						{
							if (sjeBothAnim)
							{
								PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_RUN1), SETANIM_FLAG_NORMAL);
							}
							else
							{
								desiredAnim = BOTH_RUN1;
							}
							PM_RemoveSprintFlag(qtrue);
						}
					}
				}
				//////////////////////////////// end running anims /////////////////////////////////
			}
		}
		else
		{// walking starts here
			bobmove = 0.2f; // walking bobs slow

			if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
			{
				if (pm->ps->weapon != WP_SABER)
				{
					if (PM_SJE_CLASS(CLASS_SBD, BCLASS_SBD)) // as SP: the SBD class (not the weapon)
					{
						desiredAnim = SBD_WALKBACK_NORMAL;
					}
					else
					{
						desiredAnim = BOTH_WALKBACK1;
					}
				}
				else
				{
#ifdef _GAME
					if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT || pm_entSelf->s.eType == ET_NPC)
					{
						desiredAnim = BOTH_WALKBACK1;
					}
					else
#endif
					{
						desiredAnim = BOTH_WALKBACK1;
					}
				}
			}
			else
			{// walking forward. SJE 2026-12-02 (SP -> MP unification): the same anims as SP PM_Footsteps
				PM_RemoveSprintFlag(qtrue);

				if (PM_SJE_CLASS(CLASS_GALAKMECH, BCLASS_GALAKMECH))
				{
					PM_SetAnim(SETANIM_BOTH, pm->ps->weapon == WP_NONE ? BOTH_WALK1 : BOTH_WALK2, SETANIM_FLAG_NORMAL); // helmet retracted / in place
				}
				else if (PM_SJE_CLASS(CLASS_SBD, BCLASS_SBD))
				{
					desiredAnim = SBD_WALK_NORMAL;
				}
				else if (pm->ps->weapon == WP_SABER && !BG_SabersOff(pm->ps))
				{// saber on
					if (!PM_FootstepsAsNPC())
					{// player
						if (PM_SaberDrawPutawayAnim(pm->ps->torsoAnim))
						{
							desiredAnim = BOTH_WALK1;
						}
						else if (is_holding_block_button)
						{
							desiredAnim = BOTH_WALK2;
						}
						else if (pm->ps->fd.saberAnimLevel == SS_STAFF)
						{
							desiredAnim = BOTH_WALK_STAFF;
						}
						else
						{
							desiredAnim = BOTH_WALK1;
						}
					}
					else
					{// NPC / bot
						if (pm->ps->fd.saberAnimLevel == SS_DUAL)
						{
							desiredAnim = BOTH_WALK_DUAL;
						}
						else if (pm->ps->fd.saberAnimLevel == SS_STAFF)
						{
							desiredAnim = BOTH_WALK_STAFF;
						}
						else
						{
							desiredAnim = BOTH_WALK2;
						}
					}
					desiredAnim = PM_ModelSaberWalkAnim(desiredAnim); // SJE 2026-12-02: Kyle Katarn models
				}
				else if (PM_IsCreatureOf(CLASS_WAMPA, BCLASS_WAMPA))
				{
					desiredAnim = pm->ps->stats[STAT_HEALTH] <= 50 ? BOTH_WALK2 : BOTH_WALK1; // hurt walk / normal walk
				}
				else if (PM_SJE_CLASS(CLASS_MARK1, BCLASS_MARK1) || PM_SJE_CLASS(CLASS_MARK2, BCLASS_MARK2))
				{
					PM_SetAnim(SETANIM_BOTH, PM_ModelMoveAnim(BOTH_WALK1), SETANIM_FLAG_NORMAL); // no run anim
				}
				else
				{// every other weapon (no weapon, fists, a gun, saber off)
					desiredAnim = BOTH_WALK1;
				}
			}
#ifdef _GAME
			if (!Q_irand(0, 9))
			{
				//10% chance of a small alert, mainly for the sand_creature
				AddSoundEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 16, AEL_MINOR, qtrue, qtrue);
			}
#endif
		}

		// SJE: no weapon (gonk, protocol droid, an unarmed player): none of the weapon cases above picks a legs anim,
		// so the legs kept the stand anim from the last stop and he slid along
		if (desiredAnim == -1 && pm->ps->weapon == WP_NONE && !(pm->ps->pm_flags & PMF_DUCKED))
		{
			if (pm->cmd.buttons & BUTTON_WALKING)
			{
				desiredAnim = pm->ps->pm_flags & PMF_BACKWARDS_RUN ? BOTH_WALKBACK1 : BOTH_WALK1;
			}
			else
			{
				desiredAnim = pm->ps->pm_flags & PMF_BACKWARDS_RUN ? BOTH_RUNBACK1 : BOTH_RUN1;
			}
		}
		if (desiredAnim != -1)
		{
			desiredAnim = PM_ModelMoveAnim(desiredAnim); // SJE 2026-12-03: the model's own move anims (Yoda), as SP
			const int ires = PM_LegsSlopeBackTransition(desiredAnim);

			if (pm->ps->legsAnim != desiredAnim && ires == desiredAnim)
			{
				PM_SetAnim(SETANIM_LEGS, desiredAnim, setAnimFlags);
			}
			else
			{
				PM_ContinueLegsAnim(ires);
			}
		}
	}

	PM_TorsoLeaveSprint(); // (DH 2026-12-10) the torso out of the sprint when the legs are (the stun baton)

	// check for footstep / splash sounds
	old = pm->ps->bobCycle;
	pm->ps->bobCycle = (int)(old + bobmove * pml.msec) & 255;

	// if we just crossed a cycle boundary, play an appropriate footstep event
	if ((old + 64 ^ pm->ps->bobCycle + 64) & 128)
	{
		pm->ps->footstepTime = pm->cmd.serverTime + 300;
		//footstep sound event
#ifdef _GAME
		qboolean footstep = qfalse;

		if (pm->waterlevel == 0 && footstep && !pm->noFootsteps)
		{
			// on ground will only play sounds if running
			vec3_t bottom = { 0 };

			VectorCopy(pm->ps->origin, bottom);
			bottom[2] += pm->mins[2];
			{
				AddSoundEvent(&g_entities[pm->ps->clientNum], bottom, 256, AEL_MINOR, qtrue, qtrue);
			}
		}
#endif
		if (pm->waterlevel == 1)
		{
			// splashing
			PM_AddEvent(EV_FOOTSPLASH);
			//sound/sight events for foot splashing
#ifdef _GAME
			AddSoundEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 384, AEL_SUSPICIOUS, qfalse, qtrue);
			//was bottom
			AddSightEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 512, AEL_MINOR, 0.0f);
#endif
		}
		else if (pm->waterlevel == 2)
		{
			// wading / swimming at surface
			PM_AddEvent(EV_SWIM);
			//sound/sight events for wading
#ifdef _GAME
			AddSoundEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 256, AEL_MINOR, qfalse, qtrue);
			AddSightEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 512, AEL_SUSPICIOUS, 0);
#endif
		}
		else if (pm->waterlevel == 3)
		{
			// no sound when completely underwater
		}
	}
}

/*
==============
PM_WaterEvents

Generate sound events for entering and leaving water
==============
*/
static void PM_WaterEvents(void)
{
	qboolean impact_splash = qfalse;

	if (pm->watertype & CONTENTS_LADDER) //fake water for ladder
	{
		return;
	}

	// if just entered a water volume, play a sound

	if (!pml.previous_waterlevel && pm->waterlevel)
	{
		if (pm->watertype & CONTENTS_LAVA)
		{
			PM_AddEvent(EV_LAVA_TOUCH);
		}
		else
		{
			PM_AddEvent(EV_WATER_TOUCH);
		}

		if (VectorLengthSquared(pm->ps->velocity) > 40000)
		{
			impact_splash = qtrue;
		}
		//sight/sound event for water touching
#ifdef _GAME
		AddSoundEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 384, AEL_SUSPICIOUS, qfalse, qfalse);
		AddSightEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 512, AEL_SUSPICIOUS, 0);
#endif
	}

	//
	// if just completely exited a water volume, play a sound
	//
	if (pml.previous_waterlevel && !pm->waterlevel)
	{
		if (pm->watertype & CONTENTS_LAVA)
		{
			PM_AddEvent(EV_LAVA_LEAVE);
		}
		else
		{
			PM_AddEvent(EV_WATER_LEAVE);
		}
		if (VectorLengthSquared(pm->ps->velocity) > 40000)
		{
			impact_splash = qtrue;
		}
		//sight/sound event for leaving water
#ifdef _GAME
		AddSoundEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 384, AEL_SUSPICIOUS, qfalse, qfalse);
		AddSightEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 512, AEL_SUSPICIOUS, 0);
#endif
	}

	if (impact_splash)
	{
		trace_t tr = { 0 };
		vec3_t start = { 0 }, end = { 0 };

		VectorCopy(pm->ps->origin, start);
		VectorCopy(pm->ps->origin, end);

		start[2] += 10;
		end[2] -= 40;

		pm->trace(&tr, start, vec3_origin, vec3_origin, end, pm->ps->clientNum, MASK_WATER);

		if (tr.fraction < 1.0f)
		{
			if (tr.contents & CONTENTS_LAVA)
			{
#ifdef _GAME
				G_PlayEffect(EFFECT_LAVA_SPLASH, tr.endpos, tr.plane.normal);
#endif
			}
			else if (tr.contents & CONTENTS_SLIME)
			{
#ifdef _GAME
				G_PlayEffect(EFFECT_ACID_SPLASH, tr.endpos, tr.plane.normal);
#endif
			}
			else //must be water
			{
#ifdef _GAME
				G_PlayEffect(EFFECT_WATER_SPLASH, tr.endpos, tr.plane.normal);
#endif
			}
		}
	}

	//
	// check for head just going under water
	//
	if (pml.previous_waterlevel != 3 && pm->waterlevel == 3)
	{
		if (pm->watertype & CONTENTS_LAVA)
		{
			PM_AddEvent(EV_LAVA_UNDER);
		}
		else
		{
			PM_AddEvent(EV_WATER_UNDER);
		}

		if (pm->ps->weapon == WP_SABER && !pm->ps->saberHolstered) //saber out
		{
			pm->ps->saberHolstered = 2;
		}
		//sight/sound event for head just going under water.
#ifdef _GAME
		AddSoundEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 256, AEL_MINOR, qfalse, qfalse);
		AddSightEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 384, AEL_MINOR, 0);
#endif
	}

	//
	// check for head just coming out of water
	//
	if (pml.previous_waterlevel == 3 && pm->waterlevel != 3)
	{
		if (pm->ps->stats[STAT_HEALTH] <= 70)
		{
			//only do this if we were drowning or about to start drowning
			PM_AddEvent(EV_WATER_CLEAR);
		}
		else
		{
			if (pm->watertype & CONTENTS_LAVA)
			{
				PM_AddEvent(EV_LAVA_LEAVE);
			}
			else
			{
				PM_AddEvent(EV_WATER_LEAVE);
			}
		}
		//sight/sound event for head just coming of water.
#ifdef _GAME
		AddSoundEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 256, AEL_MINOR, qfalse, qfalse);
		AddSightEvent(&g_entities[pm->ps->clientNum], pm->ps->origin, 384, AEL_SUSPICIOUS, 0);
#endif
	}
}

void BG_ClearRocketLock(playerState_t* ps)
{
	if (ps)
	{
		ps->rocketLockIndex = ENTITYNUM_NONE;
		ps->rocketLastValidTime = 0;
		ps->rocketLockTime = -1;
		ps->rocketTargetTime = 0;
	}
}

/*
===============
PM_BeginWeaponChange
===============
*/// Begin a weapon change, handling blocking, aiming, dual-weapon flags, zoom, and events.
// Behaviour preserved; only safety and structure improved.
void PM_BeginWeaponChange(const int weapon)
{
	pm_gunStanceLock = qfalse; // (a weapon change out of a gun stance plays Raven's lower clip)
	// Manual blocking state
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean is_sprinting = ((pm->ps->PlayerEffectFlags & 1 << PEF_SPRINTING) != 0) ? qtrue : qfalse;

	// Invalid weapon index
	if (weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS)
	{
		return;
	}

	// Player does not have this weapon
	if ((BG_HasWeapon(pm->ps->stats, weapon)) == 0)
	{
		return;
	}

	// Already dropping a weapon
	if (pm->ps->weaponstate == WEAPON_DROPPING)
	{
		return;
	}

	// Cannot change from saber while holding block
	if (pm->ps->weapon == WP_SABER && (is_holding_block_button == qtrue || is_holding_block_button_and_attack == qtrue || is_sprinting == qtrue))
	{
		return;
	}

	// Clear aiming state when changing weapon
	if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
	{
		PM_RemoveGunnerAimFlag(qtrue);
	}

	// Turn off any kind of zooming when weapon switching
	if (pm->ps->zoomMode != 0)
	{
		pm->ps->zoomMode = 0;
		pm->ps->zoomTime = pm->ps->commandTime;
	}

	if (pm->ps->weapon == WP_BRYAR_OLD || (pm_entSelf &&
		(pm_entSelf->s.botclass == BCLASS_SBD)))
	{// SBD is stuck with 1 weapon
		return;
	}

	// Handle dual pistol logic when holding pistol
	if (pm->ps->weapon == WP_BRYAR_PISTOL)
	{
		qboolean allowDual = qfalse;

		// Boba/Mando classes always have duals
		if (pm_entSelf &&
			(pm_entSelf->s.botclass == BCLASS_BOBAFETT ||
				pm_entSelf->s.botclass == BCLASS_MANDOLORIAN ||
				pm_entSelf->s.botclass == BCLASS_MANDOLORIAN1 ||
				pm_entSelf->s.botclass == BCLASS_JANGO_NOJP ||
				pm_entSelf->s.botclass == BCLASS_MANDOLORIAN2))
		{
			allowDual = qtrue;
		}
#ifdef _GAME
		// Skill-based dual pistols
		else if (g_entities[pm->ps->clientNum].client->skillLevel[SK_PISTOL] >= FORCE_LEVEL_3)
		{
			allowDual = qtrue;
		}
#else
		// cgame can't see skill levels: keep the server's flag so the prediction doesn't strip the second pistol
		else if (pm->ps->eFlags & EF3_DUAL_WEAPONS)
		{
			allowDual = qtrue;
		}
#endif

		if (allowDual == qtrue)
		{
			pm->ps->eFlags |= EF3_DUAL_WEAPONS;
		}
		else
		{
			pm->ps->eFlags &= ~EF3_DUAL_WEAPONS;
		}
	}
	else
	{
		// Not holding pistol → no dual pistols
		pm->ps->eFlags &= ~EF3_DUAL_WEAPONS;
	}

	// Trigger weapon change event and state
	PM_AddEventWithParm(EV_CHANGE_WEAPON, weapon);
	pm->ps->weaponstate = WEAPON_DROPPING;
	pm->ps->weaponTime += 200;

	if (!(PM_InLedgeMove(pm->ps->torsoAnim)))
	{
		PM_SetAnim(SETANIM_TORSO, TORSO_DROPWEAP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}

	// Clear any active rocket lock
	BG_ClearRocketLock(pm->ps);
}

/*
===============
PM_FinishWeaponChange
===============
*/
void PM_FinishWeaponChange(void)
{
	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	int weapon = pm->cmd.weapon;
	if (weapon < WP_NONE || weapon >= WP_NUM_WEAPONS)
	{
		weapon = WP_NONE;
	}

	if (!(BG_HasWeapon(pm->ps->stats, weapon)))
	{
		weapon = WP_NONE;
	}

	if (weapon == WP_BRYAR_PISTOL)
	{
		qboolean allowDual = qfalse;

		// Boba/Mando classes always have duals
		if (pm_entSelf &&
			(pm_entSelf->s.botclass == BCLASS_BOBAFETT ||
				pm_entSelf->s.botclass == BCLASS_MANDOLORIAN ||
				pm_entSelf->s.botclass == BCLASS_MANDOLORIAN1 ||
				pm_entSelf->s.botclass == BCLASS_JANGO_NOJP ||
				pm_entSelf->s.botclass == BCLASS_MANDOLORIAN2))
		{
			allowDual = qtrue;
		}
#ifdef _GAME
		// Skill-based dual pistols
		else if (g_entities[pm->ps->clientNum].client->skillLevel[SK_PISTOL] >= FORCE_LEVEL_3)
		{
			allowDual = qtrue;
		}
#else
		// cgame can't see skill levels: keep the server's flag so the prediction doesn't strip the second pistol
		else if (pm->ps->eFlags & EF3_DUAL_WEAPONS)
		{
			allowDual = qtrue;
		}
#endif

		if (allowDual == qtrue)
		{
			pm->ps->eFlags |= EF3_DUAL_WEAPONS;
		}
		else
		{
			pm->ps->eFlags &= ~EF3_DUAL_WEAPONS;
		}
	}
	else
	{
		// Not holding pistol → no dual pistols
		pm->ps->eFlags &= ~EF3_DUAL_WEAPONS;
	}

	if (weapon == WP_SABER)
	{
		if (!pm->ps->saberEntityNum && pm->ps->saberInFlight && !PM_InLedgeMove(pm->ps->legsAnim) && !PM_InLedgeMove(pm->ps->torsoAnim))
		{// saber is in flight, but we don't have it yet, so wait to switch until we do have it
			//our saber is currently dropped.  Don't allow the dropped blade to be activated.
			if (pm->ps->fd.saberAnimLevel == SS_DUAL)
			{// dual saber, so we can still switch to single saber
				pm->ps->saberHolstered = 1;
				PM_SetAnim(SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{//not holding any sabers, make sure all our blades are all off.
				pm->ps->saberHolstered = 2;
			}
		}
		else if (!pm->ps->saberInFlight && !BG_FullBodyEmoteAnim(pm->ps->torsoAnim))
		{
			//have saber(s)
#ifdef _GAME
			if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT || pm_entSelf->s.eType == ET_NPC)
			{
				// Some special bot stuff.
				PM_SetSaberMove(LS_DRAW);
			}
			else
#endif
			{
				if (!g_noIgniteTwirl.integer && !is_holding_block_button &&
					!PM_InLedgeMove(pm->ps->legsAnim) &&
					!PM_InLedgeMove(pm->ps->torsoAnim))
				{// twirl if we aren't already doing a ledge move
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| pm->ps->groundEntityNum == ENTITYNUM_NONE
						|| in_camera)
					{
						switch (pm->ps->fd.saberAnimLevel)
						{
						case SS_DUAL:
							PM_SetAnim(SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_STAFF:
							PM_SetAnim(SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_NONE:
						case SS_FAST:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_TAVION:
						case SS_DESANN:
							PM_SetAnim(SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_BLASTER: // SS_BLASTER (2026-10-14)
							PM_SetAnim(SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						default:
							PM_SetAnim(SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						}
					}
					else if (PM_WalkingAnim(pm->ps->legsAnim))
					{
						switch (pm->ps->fd.saberAnimLevel)
						{
						case SS_DUAL:
							PM_SetAnim(SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_STAFF:
							PM_SetAnim(SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_NONE:
						case SS_FAST:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_TAVION:
						case SS_DESANN:
							PM_SetAnim(SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_BLASTER: // SS_BLASTER (2026-10-14): draw anim placeholder
							PM_SetAnim(SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						default:
							PM_SetAnim(SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						}
					}
					else
					{
						switch (pm->ps->fd.saberAnimLevel)
						{
						case SS_DUAL:
							PM_SetAnim(SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_STAFF:
							PM_SetAnim(SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_BLASTER: // SS_BLASTER (2026-10-14): draw anim placeholder
							PM_SetAnim(SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_NONE:
						case SS_FAST:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_TAVION:
						case SS_DESANN:
						default:
							PM_SetAnim(SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						}
					}
				}
				else if (!pm->ps->m_iVehicleNum
					&& !PM_InLedgeMove(pm->ps->legsAnim)
					&& !PM_InLedgeMove(pm->ps->torsoAnim))
				{
					PM_SetSaberMove(LS_DRAW);
				}
			}
		}
	}
	else
	{
		PM_SetAnim(SETANIM_TORSO, TORSO_RAISEWEAP1, SETANIM_FLAG_OVERRIDE);
	}
	pm->ps->weapon = weapon;
	pm->ps->weaponstate = WEAPON_RAISING;
	if (pm->ps->weapon == WP_MELEE)
	{
		pm->ps->weaponTime += 500;
	}
	else
	{
		pm->ps->weaponTime += 250;
	}
}

#ifdef _GAME
extern void WP_GetVehicleCamPos(const gentity_t* ent, const gentity_t* pilot, vec3_t camPos);
#else
extern void CG_GetVehicleCamPos(vec3_t camPos);
#endif
#define MAX_XHAIR_DIST_ACCURACY	20000.0f

int BG_VehTraceFromCamPos(trace_t* cam_trace, const bgEntity_t* bg_ent, const vec3_t ent_org, const vec3_t shot_start,
	const vec3_t end, vec3_t new_end, vec3_t shot_dir, const float best_dist)
{
	//NOTE: this MUST stay up to date with the method used in CG_ScanForCrosshairEntity (where it checks the doExtraVehTraceFromViewPos bool)
	vec3_t viewDir2End = { 0 }, extraEnd = { 0 }, camPos = { 0 };
	float minAutoAimDist = 0.0f;

#ifdef _GAME
	WP_GetVehicleCamPos((gentity_t*)bg_ent, (gentity_t*)bg_ent->m_pVehicle->m_pPilot, camPos);
#else
	CG_GetVehicleCamPos(camPos);
#endif

	minAutoAimDist = Distance(ent_org, camPos) + bg_ent->m_pVehicle->m_pVehicleInfo->length / 2.0f + 200.0f;

	VectorCopy(end, new_end);
	VectorSubtract(end, camPos, viewDir2End);
	VectorNormalize(viewDir2End);
	VectorMA(camPos, MAX_XHAIR_DIST_ACCURACY, viewDir2End, extraEnd);

	pm->trace(cam_trace, camPos, vec3_origin, vec3_origin, extraEnd, bg_ent->s.number, CONTENTS_SOLID | CONTENTS_BODY);

	if (!cam_trace->allsolid
		&& !cam_trace->startsolid
		&& cam_trace->fraction < 1.0f
		&& cam_trace->fraction * MAX_XHAIR_DIST_ACCURACY > minAutoAimDist
		&& cam_trace->fraction * MAX_XHAIR_DIST_ACCURACY - Distance(ent_org, camPos) < best_dist)
	{
		//this trace hit *something* that's closer than the thing the main trace hit, so use this result instead
		VectorCopy(cam_trace->endpos, new_end);
		VectorSubtract(new_end, shot_start, shot_dir);
		VectorNormalize(shot_dir);
		return cam_trace->entityNum + 1;
	}
	return 0;
}

static void PM_RocketLock(const float lockDist, const qboolean vehicleLock)
{
	// Not really a charge weapon, but we still want to delay fire until the button comes up so that we can
	//	implement our alt-fire locking stuff
	vec3_t ang = { 0 };
	trace_t tr = { 0 };

	vec3_t muzzlePoint = { 0 }, forward = { 0 }, right = { 0 }, up = { 0 };

	if (vehicleLock)
	{
		AngleVectors(pm->ps->viewangles, forward, right, up);
		VectorCopy(pm->ps->origin, muzzlePoint);
		VectorMA(muzzlePoint, lockDist, forward, ang);
	}
	else
	{
		vec3_t muzzleOffPoint = { 0 };
		AngleVectors(pm->ps->viewangles, forward, right, up);

		AngleVectors(pm->ps->viewangles, ang, NULL, NULL);

		VectorCopy(pm->ps->origin, muzzlePoint);
		VectorCopy(WP_muzzlePoint[WP_ROCKET_LAUNCHER], muzzleOffPoint);

		VectorMA(muzzlePoint, muzzleOffPoint[0], forward, muzzlePoint);
		VectorMA(muzzlePoint, muzzleOffPoint[1], right, muzzlePoint);
		muzzlePoint[2] += pm->ps->viewheight + muzzleOffPoint[2];
		ang[0] = muzzlePoint[0] + ang[0] * lockDist;
		ang[1] = muzzlePoint[1] + ang[1] * lockDist;
		ang[2] = muzzlePoint[2] + ang[2] * lockDist;
	}

	pm->trace(&tr, muzzlePoint, NULL, NULL, ang, pm->ps->clientNum, MASK_PLAYERSOLID);

	if (vehicleLock)
	{
		//vehicles also do a trace from the camera point if the main one misses
		if (tr.fraction >= 1.0f)
		{
			trace_t camTrace = { 0 };
			vec3_t newEnd = { 0 }, shotDir = { 0 };
			if (BG_VehTraceFromCamPos(&camTrace, PM_BGEntForNum(pm->ps->clientNum), pm->ps->origin, muzzlePoint,
				tr.endpos, newEnd, shotDir, tr.fraction * lockDist))
			{
				memcpy(&tr, &camTrace, sizeof tr);
			}
		}
	}

	if (tr.fraction != 1 && tr.entityNum < ENTITYNUM_NONE && tr.entityNum != pm->ps->clientNum)
	{
		const bgEntity_t* bgEnt = PM_BGEntForNum(tr.entityNum);
		if (bgEnt && bgEnt->s.powerups & PW_CLOAKED)
		{
			pm->ps->rocketLockIndex = ENTITYNUM_NONE;
			pm->ps->rocketLockTime = 0;
		}
		else if (bgEnt && (bgEnt->s.eType == ET_PLAYER || bgEnt->s.eType == ET_NPC))
		{
			if (pm->ps->rocketLockIndex == ENTITYNUM_NONE)
			{
				pm->ps->rocketLockIndex = tr.entityNum;
				pm->ps->rocketLockTime = pm->cmd.serverTime;
			}
			else if (pm->ps->rocketLockIndex != tr.entityNum && pm->ps->rocketTargetTime < pm->cmd.serverTime)
			{
				pm->ps->rocketLockIndex = tr.entityNum;
				pm->ps->rocketLockTime = pm->cmd.serverTime;
			}
			else if (pm->ps->rocketLockIndex == tr.entityNum)
			{
				if (pm->ps->rocketLockTime == -1)
				{
					pm->ps->rocketLockTime = pm->ps->rocketLastValidTime;
				}
			}

			if (pm->ps->rocketLockIndex == tr.entityNum)
			{
				pm->ps->rocketTargetTime = pm->cmd.serverTime + 500;
			}
		}
		else if (!vehicleLock)
		{
			if (pm->ps->rocketTargetTime < pm->cmd.serverTime)
			{
				pm->ps->rocketLockIndex = ENTITYNUM_NONE;
				pm->ps->rocketLockTime = 0;
			}
		}
	}
	else if (pm->ps->rocketTargetTime < pm->cmd.serverTime)
	{
		pm->ps->rocketLockIndex = ENTITYNUM_NONE;
		pm->ps->rocketLockTime = 0;
	}
	else
	{
		if (pm->ps->rocketLockTime != -1)
		{
			pm->ps->rocketLastValidTime = pm->ps->rocketLockTime;
		}
		pm->ps->rocketLockTime = -1;
	}
}

//---------------------------------------
static qboolean PM_DoChargedWeapons(const qboolean vehicleRocketLock, const bgEntity_t* veh)
//---------------------------------------
{
	qboolean charging = qfalse, alt_fire = qfalse;
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (pm->cmd.buttons & BUTTON_BLOCK)) ? qtrue : qfalse;

	if (vehicleRocketLock)
	{
		if (pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
		{
			//actually charging
			if (veh
				&& veh->m_pVehicle)
			{
				//just make sure we have this veh info
				if (pm->cmd.buttons & BUTTON_ATTACK
					&& g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID].fHoming
					&& pm->ps->ammo[0] >= g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID].
					iAmmoPerShot
					||
					pm->cmd.buttons & BUTTON_ALT_ATTACK
					&& g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID].fHoming
					&& pm->ps->ammo[1] >= g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID].
					iAmmoPerShot)
				{
					//pressing the appropriate fire button for the lock-on/charging weapon
					PM_RocketLock(16384, qtrue);
					charging = qtrue;
				}
				if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
				{
					alt_fire = qtrue;
				}
			}
		}
		//else, let go and should fire now
	}
	else
	{
		// If you want your weapon to be a charging weapon, just set this bit up
		switch (pm->ps->weapon)
		{
			//------------------
		case WP_BRYAR_PISTOL:

			// alt-fire charges the weapon
			if (1)
			{
				if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
				{
					charging = qtrue;
					alt_fire = qtrue;
				}
			}
			break;

		case WP_CONCUSSION:
			if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
			{
				alt_fire = qtrue;
			}
			break;

		case WP_BRYAR_OLD:

			// alt-fire charges the weapon
			if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
			{
				charging = qtrue;
				alt_fire = qtrue;
			}
			break;

			//------------------
		case WP_BOWCASTER:

			// primary fire charges the weapon
			if (pm->cmd.buttons & BUTTON_ATTACK)
			{
				charging = qtrue;
			}
			break;

			//------------------
		case WP_ROCKET_LAUNCHER:
			if (pm->cmd.buttons & BUTTON_ALT_ATTACK
				&& pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] >= weaponData[pm->ps->weapon].altEnergyPerShot)
			{
				PM_RocketLock(2048, qfalse);
				charging = qtrue;
				alt_fire = qtrue;
			}
			break;

			//------------------
		case WP_THERMAL:

			if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
			{
				alt_fire = qtrue; // override default of not being an alt-fire
				charging = qtrue;
			}
			else if (pm->cmd.buttons & BUTTON_ATTACK)
			{
				charging = qtrue;
			}
			break;

		case WP_DEMP2:
			if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
			{
				alt_fire = qtrue; // override default of not being an alt-fire
				charging = qtrue;
			}
			break;

		case WP_DISRUPTOR:
			if (pm->cmd.buttons & BUTTON_ATTACK &&
				pm->ps->zoomMode == 1 &&
				pm->ps->zoomLocked)
			{
				if (!pm->cmd.forwardmove &&
					!pm->cmd.rightmove &&
					pm->cmd.upmove <= 0)
				{
					charging = qtrue;
					alt_fire = qtrue;
				}
				else
				{
					charging = qfalse;
					alt_fire = qfalse;
				}
			}

			if (pm->ps->zoomMode != 1 &&
				pm->ps->weaponstate == WEAPON_CHARGING_ALT)
			{
				pm->ps->weaponstate = WEAPON_READY;
				charging = qfalse;
				alt_fire = qfalse;
			}
		default:;
		}
		// end switch
	}

	// set up the appropriate weapon state based on the button that's down.
	//	Note that we ALWAYS return if charging is set ( meaning the buttons are still down )
	if (charging)
	{
		if (alt_fire)
		{
			if (pm->ps->weaponstate != WEAPON_CHARGING_ALT)
			{
				// charge isn't started, so do it now
				pm->ps->weaponstate = WEAPON_CHARGING_ALT;
				pm->ps->weaponChargeTime = pm->cmd.serverTime;
				pm->ps->weaponChargeSubtractTime = pm->cmd.serverTime + weaponData[pm->ps->weapon].altChargeSubTime;

#ifdef _DEBUG
				//	Com_Printf("Starting charge\n");
#endif
#ifdef _DEBUG
				// (not worth stopping the game for: a ship locking its homing missiles holds no weapon, and the event is
				// harmless without one)
				if (!vehicleRocketLock && pm->ps->weapon <= WP_NONE)
				{
					static qboolean warned;
					if (!warned)
					{
						warned = qtrue;
						Com_Printf(S_COLOR_YELLOW "WARNING: entity %d charges an alt fire with no weapon\n", pm->ps->clientNum);
					}
				}
#endif
				BG_AddPredictableEventToPlayerstate(EV_WEAPON_CHARGE_ALT, pm->ps->weapon, pm->ps);
			}

			// Bryar alt-charge: export charge level to ps->generic1 for client glow
			if (pm->ps->weapon == WP_BRYAR_PISTOL || pm->ps->weapon == WP_BRYAR_OLD)
			{
				int count = (pm->cmd.serverTime - pm->ps->weaponChargeTime) / 200.0f;

				if (count < 1)
					count = 1;
				else if (count > 5)
					count = 5;

				pm->ps->generic1 = count;
			}

			if (vehicleRocketLock)
			{
				//check vehicle ammo
				if (veh && pm->ps->ammo[1] < g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID].
					iAmmoPerShot)
				{
					pm->ps->weaponstate = WEAPON_CHARGING_ALT;
					goto rest;
				}
			}
			else if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] < weaponData[pm->ps->weapon].altChargeSub +
				weaponData[pm->ps->weapon].altEnergyPerShot)
			{
				pm->ps->weaponstate = WEAPON_CHARGING_ALT;

				goto rest;
			}
			else if (pm->cmd.serverTime - pm->ps->weaponChargeTime < weaponData[pm->ps->weapon].altMaxCharge)
			{
				if (pm->ps->weaponChargeSubtractTime < pm->cmd.serverTime)
				{
					pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] -= weaponData[pm->ps->weapon].altChargeSub;
					pm->ps->weaponChargeSubtractTime = pm->cmd.serverTime + weaponData[pm->ps->weapon].altChargeSubTime;
				}
			}
		}
		else
		{
			if (pm->ps->weaponstate != WEAPON_CHARGING)
			{
				// charge isn't started, so do it now
				pm->ps->weaponstate = WEAPON_CHARGING;
				pm->ps->weaponChargeTime = pm->cmd.serverTime;
				pm->ps->weaponChargeSubtractTime = pm->cmd.serverTime + weaponData[pm->ps->weapon].chargeSubTime;

#ifdef _DEBUG
				//	Com_Printf("Starting charge\n");
#endif
				BG_AddPredictableEventToPlayerstate(EV_WEAPON_CHARGE, pm->ps->weapon, pm->ps);
			}

			if (vehicleRocketLock)
			{
				if (veh && pm->ps->ammo[0] < g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID].
					iAmmoPerShot)
				{
					//check vehicle ammo
					pm->ps->weaponstate = WEAPON_CHARGING;
					goto rest;
				}
			}
			else if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] < weaponData[pm->ps->weapon].chargeSub +
				weaponData[pm->ps->weapon].energyPerShot)
			{
				pm->ps->weaponstate = WEAPON_CHARGING;

				goto rest;
			}
			else if (pm->cmd.serverTime - pm->ps->weaponChargeTime < weaponData[pm->ps->weapon].maxCharge)
			{
				if (pm->ps->weaponChargeSubtractTime < pm->cmd.serverTime)
				{
					pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] -= weaponData[pm->ps->weapon].chargeSub;
					pm->ps->weaponChargeSubtractTime = pm->cmd.serverTime + weaponData[pm->ps->weapon].chargeSubTime;
				}
			}
		}

		return qtrue; // short-circuit rest of weapon code
	}
rest:
	if (pm->ps->weaponstate == WEAPON_CHARGING)
	{
#ifdef _DEBUG
		//Com_Printf("Charging Firing.  Charge time=%d\n", pm->cmd.serverTime - pm->ps->weaponChargeTime);
#endif
		if (pm->ps->weapon == WP_BOWCASTER)
		{// set the weapon anims
			PM_StartTorsoAnim(WeaponAltAttackAnim[pm->ps->weapon]);
		}
		// dumb, but since we shoot a charged weapon on button-up, we need to repress this button for now
		pm->cmd.buttons |= BUTTON_ATTACK;
		pm->ps->eFlags |= EF_FIRING;
	}
	else if (pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		// weapon has a charge, so let us do an alt-attack
#ifdef _DEBUG
		//Com_Printf("Alt Charging Firing.  Charge time=%d\n", pm->cmd.serverTime - pm->ps->weaponChargeTime);
#endif
		// reset Bryar charge level on fire
		if (pm->ps->weapon == WP_BRYAR_PISTOL || pm->ps->weapon == WP_BRYAR_OLD)
		{
			if (pm->ps->eFlags & EF3_DUAL_WEAPONS)
			{
				PM_StartTorsoAnim(WeaponAimingAnim2[pm->ps->weapon]);
			}
			else
			{
				PM_StartTorsoAnim(WeaponAimingAnim[pm->ps->weapon]);
			}
			pm->ps->generic1 = 0;
		}

		// dumb, but since we shoot a charged weapon on button-up, we need to repress this button for now
		pm->cmd.buttons |= BUTTON_ALT_ATTACK;
		pm->ps->eFlags |= EF_FIRING | EF_ALT_FIRING;
	}

	return qfalse; // continue with the rest of the weapon code
}

static int PM_ItemUsable(const playerState_t* ps, int forcedUse)
{
	vec3_t fwd = { 0 }, fwdorg = { 0 }, dest = { 0 };
	vec3_t yawonly = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };
	vec3_t trtest = { 0 };
	trace_t tr = { 0 };

	if (ps->m_iVehicleNum)
	{
		return 0;
	}

	if (ps->pm_flags & PMF_USE_ITEM_HELD && bg_itemlist[ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_FLAMETHROWER)
	{
		//force to let go first
		return 0;
	}

	if (ps->duelInProgress)
	{
		//not allowed to use holdables while in a private duel.
		return 0;
	}

	if (!forcedUse)
	{
		forcedUse = bg_itemlist[ps->stats[STAT_HOLDABLE_ITEM]].giTag;
	}

	if (!BG_IsItemSelectable(forcedUse))
	{
		return 0;
	}

	switch (forcedUse)
	{
	case HI_SEEKER:
		if (ps->eFlags & EF_SEEKERDRONE)
		{
			PM_AddEventWithParm(EV_ITEMUSEFAIL, SEEKER_ALREADYDEPLOYED);
			return 0;
		}
		return 1;
	case HI_SHIELD:
		mins[0] = -8;
		mins[1] = -8;
		mins[2] = 0;

		maxs[0] = 8;
		maxs[1] = 8;
		maxs[2] = 8;

		AngleVectors(ps->viewangles, fwd, NULL, NULL);
		fwd[2] = 0;
		VectorMA(ps->origin, 64, fwd, dest);
		pm->trace(&tr, ps->origin, mins, maxs, dest, ps->clientNum, MASK_SHOT);
		if (tr.fraction > 0.9 && !tr.startsolid && !tr.allsolid)
		{
			vec3_t pos = { 0 };
			VectorCopy(tr.endpos, pos);
			VectorSet(dest, pos[0], pos[1], pos[2] - 4096);
			pm->trace(&tr, pos, mins, maxs, dest, ps->clientNum, MASK_SOLID);
			if (!tr.startsolid && !tr.allsolid)
			{
				return 1;
			}
		}
		PM_AddEventWithParm(EV_ITEMUSEFAIL, SHIELD_NOROOM);
		return 0;
	case HI_MEDPAC:
	case HI_MEDPAC_BIG:
		if (ps->stats[STAT_HEALTH] >= ps->stats[STAT_MAX_HEALTH])
		{
			return 0;
		}
		if (ps->stats[STAT_HEALTH] <= 0 ||
			ps->eFlags & EF_DEAD)
		{
			return 0;
		}

		return 1;
	case HI_BINOCULARS:
		return 1;
	case HI_SENTRY_GUN:
		if (ps->fd.sentryDeployed)
		{
			PM_AddEventWithParm(EV_ITEMUSEFAIL, SENTRY_ALREADYPLACED);
			return 0;
		}

		yawonly[ROLL] = 0;
		yawonly[PITCH] = 0;
		yawonly[YAW] = ps->viewangles[YAW];

		VectorSet(mins, -8, -8, 0);
		VectorSet(maxs, 8, 8, 24);

		AngleVectors(yawonly, fwd, NULL, NULL);

		fwdorg[0] = ps->origin[0] + fwd[0] * 64;
		fwdorg[1] = ps->origin[1] + fwd[1] * 64;
		fwdorg[2] = ps->origin[2] + fwd[2] * 64;

		trtest[0] = fwdorg[0] + fwd[0] * 16;
		trtest[1] = fwdorg[1] + fwd[1] * 16;
		trtest[2] = fwdorg[2] + fwd[2] * 16;

		pm->trace(&tr, ps->origin, mins, maxs, trtest, ps->clientNum, MASK_PLAYERSOLID);

		if (tr.fraction != 1 && tr.entityNum != ps->clientNum || tr.startsolid || tr.allsolid)
		{
			PM_AddEventWithParm(EV_ITEMUSEFAIL, SENTRY_NOROOM);
			return 0;
		}

		return 1;
	case HI_JETPACK: //done dont show
		return 1;
	case HI_HEALTHDISP:
		return 1;
	case HI_AMMODISP:
		return 1;
	case HI_EWEB:
		return 1;
	case HI_CLOAK: //check for stuff here?
		return 1;
	case HI_FLAMETHROWER: //check for stuff here?
		if (pm->ps->jetpackFuel < 15)
		{
			//not enough fuel to fire the weapon.
			return 0;
		}
		if (PM_InGrappleMove(pm->ps->torsoAnim))
		{
			//In grapple
			return 0;
		}
		return 1;
	case HI_SWOOP:
		return 1;
	case HI_DROIDEKA:
		return 1;
	case HI_SPHERESHIELD: //check for stuff here?
		return 1;
	case HI_GRAPPLE://done dont show
		return 1;
	default:
		return 1;
	}
}

//cheesy vehicle weapon hackery
static qboolean PM_CanSetWeaponAnims(void)
{
	return qtrue;
}

static void PM_VehicleWeaponAnimate(void)
{
	const bgEntity_t* veh = pm_entVeh;
	int iFlags = 0, Anim = -1;

	if (!veh ||
		!veh->m_pVehicle ||
		!veh->m_pVehicle->m_pPilot ||
		!veh->m_pVehicle->m_pPilot->playerState ||
		pm->ps->clientNum != veh->m_pVehicle->m_pPilot->playerState->clientNum)
	{
		//make sure the vehicle exists, and its pilot is this player
		return;
	}

	const Vehicle_t* p_veh = veh->m_pVehicle;

	if (p_veh->m_pVehicleInfo->type == VH_WALKER ||
		p_veh->m_pVehicleInfo->type == VH_FIGHTER)
	{
		//slightly hacky I guess, but whatever.
		return;
	}
backAgain:
	// If they're firing, play the right fire animation.
	if (pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
	{
		iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

		switch (pm->ps->weapon)
		{
		case WP_SABER:
			if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
			{
				//don't do anything.. I guess.
				pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
				goto backAgain;
			}
			// If we're already in an attack animation, leave (let it continue).
			if (pm->ps->torsoTimer <= 0)
			{
				//we'll be starting a new attack
				PM_AddEvent(EV_SABER_ATTACK);
			}

			//just set it to something so we have a proper trail. This is a stupid
			//hack (much like the rest of this function)
			pm->ps->saberMove = LS_R_TL2BR;

			if (pm->ps->torsoTimer > 0 && (pm->ps->torsoAnim == BOTH_VS_ATR_S ||
				pm->ps->torsoAnim == BOTH_VS_ATL_S))
			{
				return;
			}

			// Start the attack.
			if (pm->cmd.rightmove > 0) //right side attack
			{
				Anim = BOTH_VS_ATR_S;
			}
			else if (pm->cmd.rightmove < 0) //left-side attack
			{
				Anim = BOTH_VS_ATL_S;
			}
			else //random
			{
				if (!PM_irand_timesync(0, 1))
				{
					Anim = BOTH_VS_ATR_S;
				}
				else
				{
					Anim = BOTH_VS_ATL_S;
				}
			}

			if (pm->ps->torsoTimer <= 0)
			{
				//restart the anim if we are already in it (and finished)
				iFlags |= SETANIM_FLAG_RESTART;
			}
			break;

		case WP_BLASTER:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_STUN_BATON:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_BRYAR_PISTOL:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_DISRUPTOR:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_BOWCASTER:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_REPEATER:
		case WP_Z6_ROTARY_CANNON:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK4 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_FLECHETTE:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_ROCKET_LAUNCHER:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_CONCUSSION:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_DEMP2:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_THERMAL:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_TRIP_MINE:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_DET_PACK:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		case WP_BRYAR_OLD:
			// Override the shoot anim.
			if ((pm->ps->torsoAnim == BOTH_ATTACK3 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID))
			{
				if (pm->cmd.rightmove > 0) //right side attack
				{
					Anim = BOTH_VS_ATR_G;
				}
				else if (pm->cmd.rightmove < 0) //left side
				{
					Anim = BOTH_VS_ATL_G;
				}
				else //frontal
				{
					Anim = BOTH_VS_ATF_G;
				}
			}
			break;

		default:
			Anim = BOTH_VS_IDLE;
			break;
		}
	}
	else if (veh->playerState && veh->playerState->speed < 0 &&
		p_veh->m_pVehicleInfo->type == VH_ANIMAL)
	{
		//tauntaun is going backwards
		Anim = BOTH_VT_WALK_REV;
	}
	else if (veh->playerState && veh->playerState->speed < 0 &&
		p_veh->m_pVehicleInfo->type == VH_SPEEDER)
	{
		//speeder is going backwards
		Anim = BOTH_VS_REV;
	}
	// They're not firing so play the Idle for the weapon.
	else
	{
		iFlags = SETANIM_FLAG_NORMAL;

		switch (pm->ps->weapon)
		{
		case WP_SABER:
			if (BG_SabersOff(pm->ps))
			{
				//saber holstered, normal idle
				Anim = BOTH_VS_IDLE;
			}
			// In the Air.
			//else if ( p_veh->m_ulFlags & VEH_FLYING )
			else
			{
				Anim = BOTH_VS_IDLE_SR;
			}
			break;

		case WP_BLASTER:
			// In the Air.
			//if ( p_veh->m_ulFlags & VEH_FLYING )
		{
			Anim = BOTH_VS_IDLE_G;
		}
		break;

		default:
			Anim = BOTH_VS_IDLE;
			break;
		}
	}

	if (Anim != -1)
	{
		//override it
		if (p_veh->m_pVehicleInfo->type == VH_ANIMAL)
		{
			//agh.. remap anims for the tauntaun
			switch (Anim)
			{
			case BOTH_VS_IDLE:
				if (veh->playerState && veh->playerState->speed > 0)
				{
					if (veh->playerState->speed > p_veh->m_pVehicleInfo->speedMax)
					{
						//turbo
						Anim = BOTH_VT_TURBO;
					}
					else
					{
						Anim = BOTH_VT_RUN_FWD;
					}
				}
				else
				{
					Anim = BOTH_VT_IDLE;
				}
				break;
			case BOTH_VS_ATR_S:
				Anim = BOTH_VT_ATR_S;
				break;
			case BOTH_VS_ATL_S:
				Anim = BOTH_VT_ATL_S;
				break;
			case BOTH_VS_ATR_G:
				Anim = BOTH_VT_ATR_G;
				break;
			case BOTH_VS_ATL_G:
				Anim = BOTH_VT_ATL_G;
				break;
			case BOTH_VS_ATF_G:
				Anim = BOTH_VT_ATF_G;
				break;
			case BOTH_VS_IDLE_SL:
				Anim = BOTH_VT_IDLE_S;
				break;
			case BOTH_VS_IDLE_SR:
				Anim = BOTH_VT_IDLE_S;
				break;
			case BOTH_VS_IDLE_G:
				Anim = BOTH_VT_IDLE_G;
				break;

				//should not happen for tauntaun:
			case BOTH_VS_AIR_G:
			case BOTH_VS_LAND_SL:
			case BOTH_VS_LAND_SR:
			case BOTH_VS_LAND_G:
				return;
			default:
				break;
			}
		}

		PM_SetAnim(SETANIM_BOTH, Anim, iFlags);
	}
}

/*
==============
PM_Weapon

Generates weapon events and modifes the weapon counter
==============
*/
extern int PM_MeleeMoveForConditions(void);
extern int PM_CheckKick(void);

// The wall run anims (running along the wall, its stop and the flip off it).
static qboolean PM_InWallRunAnim(const int anim)
{
	return anim == BOTH_WALL_RUN_RIGHT || anim == BOTH_WALL_RUN_LEFT
		|| anim == BOTH_WALL_RUN_RIGHT_STOP || anim == BOTH_WALL_RUN_LEFT_STOP
		|| anim == BOTH_WALL_RUN_RIGHT_FLIP || anim == BOTH_WALL_RUN_LEFT_FLIP ? qtrue : qfalse;
}

// SP remembers how a figure shot last (gent->alt_fire: an alt shot sets it, a primary shot clears it) and aims the
// blaster's group from the hip (BOTH_ATTACK3) after an alt shot - also much later, when he ducks or runs with the gun
// busy -, from the shoulder (BOTH_ATTACK4) after a primary one. MP always aimed from the shoulder. MP's memory is the
// lowest bit of the playerstate's lastShotTime (PM_Weapon), so the server and the client's prediction agree on it.
static qboolean PM_SPGunLastShotAlt(void)
{
	return pm->ps->clientNum < MAX_CLIENTS && pm->ps->lastShotTime > 0 && pm->ps->lastShotTime & 1 ? qtrue : qfalse;
}

static void PM_Weapon(void)
{
	int addTime = 0;
	int amount = 0;
	int killAfterItem = 0;
	bgEntity_t* veh = NULL;
	qboolean vehicleRocketLock = qfalse;

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (pm->cmd.buttons & BUTTON_BLOCK)) ? qtrue : qfalse;

	// Prevent frozen players/bots from firing any weapon logic
	if (pm->ps->userInt3 & (1 << FLAG_FROZEN))
	{
		pm->ps->weaponTime = 999999; // lock weapon completely
		return;
	}

#if 0
#ifdef _GAME
	if (pm->ps->clientNum >= MAX_CLIENTS &&
		pm->ps->weapon == WP_NONE &&
		pm->cmd.weapon == WP_NONE &&
		pm_entSelf)
	{ //npc with no weapon
		gentity_t* gent = (gentity_t*)pm_entSelf;
		if (gent->inuse && gent->client &&
			BG_AnimSetIsHumanoid(gent->localAnimIndex))
		{ //humanoid
			pm->ps->torsoAnim = pm->ps->legsAnim;
			pm->ps->torsoTimer = pm->ps->legsTimer;
			return;
		}
	}
#endif
#endif //0

	if (!pm->ps->emplacedIndex &&
		pm->ps->weapon == WP_EMPLACED_GUN)
	{
		//oh no!
		int i = 0;
		int weap = -1;

		while (i < WP_NUM_WEAPONS)
		{
			if (BG_HasWeapon(pm->ps->stats, i) && i != WP_NONE)
			{
				//this one's good
				weap = i;
				break;
			}
			i++;
		}

		if (weap != -1)
		{
			pm->cmd.weapon = weap;
			pm->ps->weapon = weap;
			return;
		}
	}

	if (pm_entSelf && pm_entSelf->s.NPC_class != CLASS_VEHICLE
		&& pm->ps->m_iVehicleNum)
	{
		//riding a vehicle
		if (((veh = pm_entVeh)) &&
			(veh->m_pVehicle && (veh->m_pVehicle->m_pVehicleInfo->type == VH_WALKER || veh->m_pVehicle->m_pVehicleInfo->
				type == VH_FIGHTER)))
		{
			//riding a walker/fighter
			//keep saber off, do no weapon stuff at all!
			pm->ps->saberHolstered = 2;
#ifdef _GAME
			pm->cmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
#else
			if (g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID].fHoming
				|| g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID].fHoming)
			{
				//our vehicle uses a rocket launcher, so do the normal checks
				vehicleRocketLock = qtrue;
				pm->cmd.buttons &= ~BUTTON_ATTACK;
			}
			else
			{
				pm->cmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
			}
#endif
		}
	}

	if (pm->ps->weapon != WP_DISRUPTOR //not using disruptor
		&& pm->ps->weapon != WP_ROCKET_LAUNCHER //not using rocket launcher
		&& pm->ps->weapon != WP_THERMAL //not using thermals
		&& !pm->ps->m_iVehicleNum) //not a vehicle or in a vehicle
	{
		//check for exceeding max charge time if not using disruptor or rocket launcher or thermals
		if (pm->ps->weaponstate == WEAPON_CHARGING_ALT)
		{
			int time_dif = pm->cmd.serverTime - pm->ps->weaponChargeTime;

			if (time_dif > MAX_WEAPON_CHARGE_TIME)
			{
				pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
			}
		}

		if (pm->ps->weaponstate == WEAPON_CHARGING)
		{
			int time_dif = pm->cmd.serverTime - pm->ps->weaponChargeTime;

			if (time_dif > MAX_WEAPON_CHARGE_TIME)
			{
				pm->cmd.buttons &= ~BUTTON_ATTACK;
			}
		}
	}
	//we handle the flame thrower item useage seperately to allow it to be held down and used continously (ignores PMF_USE_ITEM_HELD)
	//it's also processed before the handextend stuff so we can continue to use it even when the player's already in the
	//handextend animation for the flamethrower.
	if (pm->cmd.buttons & BUTTON_USE_HOLDABLE && bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag == HI_FLAMETHROWER)
	{
		if (pm_entSelf && pm_entSelf->s.NPC_class != CLASS_VEHICLE && pm->ps->m_iVehicleNum)
		{
			//riding a vehicle, can't use holdable items, this button operates as the weapon link/unlink toggle
		}
		else if (!PM_ItemUsable(pm->ps, 0))
		{
		}
		else
		{
			//use flamethrower
			PM_AddEvent(EV_USE_ITEM0 + bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag);
		}
	}

	if (pm->ps->forceHandExtend == HANDEXTEND_WEAPONREADY && PM_CanSetWeaponAnims())
	{
		// SP (WP_ForcePowerStop): when the lightning ends, the arm comes back with the release clip - out of the hold
		// pose the upper body is still in here
		const int heldAnim = BG_UnstyleAnim(pm->ps->torsoAnim);
		const int releaseAnim = heldAnim == BOTH_FORCELIGHTNING_HOLD ? BOTH_FORCELIGHTNING_RELEASE
			: heldAnim == BOTH_FORCE_2HANDEDLIGHTNING_HOLD ? BOTH_FORCE_2HANDEDLIGHTNING_RELEASE : -1;

		if (releaseAnim != -1)
		{
			PM_SetAnim(SETANIM_TORSO, releaseAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		//reset into weapon stance
		else if (pm->ps->weapon != WP_SABER && pm->ps->weapon != WP_MELEE && !PM_IsRocketTrooper())
		{
			//saber handles its own anims
			if (pm->ps->weapon == WP_DISRUPTOR && pm->ps->zoomMode == 1)
			{
				PM_StartTorsoAnim(TORSO_RAISEWEAP1);
			}
			else if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_SBD)
			{
				PM_StartTorsoAnim(BOTH_ATTACK2);
			}
			else if (pm->ps->weapon == WP_BRYAR_OLD)
			{
				PM_StartTorsoAnim(BOTH_ATTACK2);
			}
			else
			{
				if (pm->ps->weapon == WP_EMPLACED_GUN)
				{
					PM_EmplacedTorsoAnim();
				}
				else
				{
					PM_StartTorsoAnim(TORSO_RAISEWEAP1);
				}
			}
		}

		//we now go into a weapon raise anim after every force hand extend.
		//this is so that my holster-view-weapon-when-hand-extend stuff works.
		pm->ps->weaponstate = WEAPON_RAISING;
		pm->ps->weaponTime += 250;

		pm->ps->forceHandExtend = HANDEXTEND_NONE;
	}
	else if (pm->ps->forceHandExtend != HANDEXTEND_NONE)
	{
		//nothing else should be allowed to happen during this time, including weapon fire
		int desiredAnim = 0;
		qboolean seperateOnTorso = qfalse;
		qboolean playFullBody = qfalse;
		int desiredOnTorso = 0;

		switch (pm->ps->forceHandExtend)
		{
		case HANDEXTEND_FORCEPUSH:
			if (pm->ps->weapon == WP_MELEE ||
				pm->ps->weapon == WP_NONE ||
				pm->ps->weapon == WP_SABER && pm->ps->saberHolstered)
			{
				//2-handed PUSH
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
				{
					desiredAnim = BOTH_SUPERPUSH;

					pm->ps->powerups[PW_INVINCIBLE] = pm->cmd.serverTime + pm->ps->torsoTimer + 2000;
				}
				else
				{
					desiredAnim = pm->animations && pm->animations[BOTH_DUAL_PUSH].numFrames > 0 ? BOTH_DUAL_PUSH : BOTH_2HANDPUSH; // SP's push with fists when the set has it (MD9 12a8246)

					pm->ps->powerups[PW_FORCE_PUSH_RHAND] = pm->cmd.serverTime + pm->ps->torsoTimer + 1000;
				}
			}
			else
			{
				desiredAnim = BOTH_FORCEPUSH;

				pm->ps->powerups[PW_FORCE_PUSH] = pm->cmd.serverTime + pm->ps->torsoTimer + 1000;
			}
			break;
		case HANDEXTEND_FORCEPULL:
			desiredAnim = BOTH_FORCEPULL;
			break;
		case HANDEXTEND_FORCE_HOLD:
			if (pm->ps->fd.forcePowersActive & 1 << FP_GRIP)
			{
				//gripping
				if (pm->ps->weapon == WP_MELEE ||
					pm->ps->weapon == WP_NONE ||
					pm->ps->weapon == WP_SABER && pm->ps->saberHolstered)
				{
					//2-handed
					desiredAnim = BOTH_FORCEGRIP_HOLD;
				}
				else
				{
					desiredAnim = BOTH_FORCEGRIP_OLD;
				}
			}
			else if (pm->ps->fd.forcePowersActive & 1 << FP_LIGHTNING)
			{
				//lightning
				if (pm->ps->weapon == WP_MELEE ||
					pm->ps->weapon == WP_NONE ||
					pm->ps->weapon == WP_SABER && pm->ps->saberHolstered)
				{
					//2-handed lightning
					desiredAnim = BOTH_FORCE_2HANDEDLIGHTNING_HOLD;
				}
				else
				{
					desiredAnim = BOTH_FORCELIGHTNING_HOLD;
				}
			}
			else if (pm->ps->fd.forcePowersActive & 1 << FP_DRAIN)
			{
				//draining
				if (pm->ps->weapon == WP_MELEE ||
					pm->ps->weapon == WP_NONE ||
					pm->ps->weapon == WP_SABER && pm->ps->saberHolstered)
				{
					//2-handed draining
					desiredAnim = BOTH_FORCE_2HANDEDLIGHTNING_NEW;
				}
				else
				{
					desiredAnim = BOTH_FORCE_DRAIN_HOLD;
				}
			}
			else
			{
				//???
				desiredAnim = BOTH_FORCELIGHTNING_HOLD;
			}
			break;
		case HANDEXTEND_SABERPULL:
			// the figure's own pull pose first (its model's), MP's staff pose only where it has none (bg_saber.c, MD9 e92ac00)
			desiredAnim = PM_ThrownSaberAnim();
			break;
		case HANDEXTEND_SABERCATCH:

			switch (pm->ps->fd.saberAnimLevel)
			{
			case SS_FAST:
			case SS_TAVION:
			case SS_MEDIUM:
			case SS_STRONG:
			case SS_DESANN:
			case SS_BLASTER: // SS_BLASTER (2026-10-14)
				desiredAnim = BOTH_STAND1TO2;
				break;
			case SS_DUAL:
				desiredAnim = BOTH_SABERTHROW2STOP;
				break;
			case SS_STAFF:
				desiredAnim = BOTH_SABERTHROW1STOP;
				break;
			default:;
			}
			break;
		case HANDEXTEND_CHOKE:
			if (pm->ps->stats[STAT_HEALTH] > 50)
			{
				desiredAnim = BOTH_CHOKE4;
			}
			else if (pm->ps->stats[STAT_HEALTH] > 30)
			{
				desiredAnim = BOTH_CHOKE3;
			}
			else
			{
				desiredAnim = BOTH_CHOKE1;
			}
			break;
		case HANDEXTEND_DODGE:
			desiredAnim = pm->ps->forceDodgeAnim;
			break;
		case HANDEXTEND_KNOCKDOWN:
			if (pm->ps->forceDodgeAnim)
			{
				if (pm->ps->forceDodgeAnim > 4)
				{
					//this means that we want to play a sepereate anim on the torso
					int originalDAnim = pm->ps->forceDodgeAnim - 8; //-8 is the original legs anim
					if (originalDAnim == 2)
					{
						desiredAnim = BOTH_FORCE_GETUP_B1;
					}
					else if (originalDAnim == 3)
					{
						desiredAnim = BOTH_FORCE_GETUP_B3;
					}
					else
					{
						desiredAnim = BOTH_GETUP1;
					}

					//now specify the torso anim
					seperateOnTorso = qtrue;
					desiredOnTorso = BOTH_FORCEPUSH;
				}
				else if (pm->ps->forceDodgeAnim == 2)
				{
					desiredAnim = BOTH_FORCE_GETUP_B1;
				}
				else if (pm->ps->forceDodgeAnim == 3)
				{
					desiredAnim = BOTH_FORCE_GETUP_B3;
				}
				else
				{
					desiredAnim = BOTH_GETUP1;
				}
			}
			else
			{
				//Allow different animation for the headlock knockdown
				if (pm->ps->torsoAnim == BOTH_PLAYER_PA_3_FLY &&
					pm->ps->legsAnim == BOTH_PLAYER_PA_3_FLY)
				{
					desiredAnim = BOTH_PLAYER_PA_3_FLY;
				}
				else
				{
					desiredAnim = BOTH_KNOCKDOWN1;
				}
			}
			break;
		case HANDEXTEND_DUELCHALLENGE:
			desiredAnim = BOTH_ENGAGETAUNT;
			break;
		case HANDEXTEND_TAUNT:
			if (pm->ps->weapon == WP_DISRUPTOR)
			{
				//2-handed PUSH
				desiredAnim = BOTH_TUSKENTAUNT1;
			}
			else
			{
				desiredAnim = BOTH_ENGAGETAUNT;
			}
			break;
		case HANDEXTEND_PRETHROW:
			desiredAnim = BOTH_A3_TL_BR;
			playFullBody = qtrue;
			break;
		case HANDEXTEND_POSTTHROW:
			desiredAnim = BOTH_D3_TL___;
			playFullBody = qtrue;
			break;
		case HANDEXTEND_PRETHROWN:
			desiredAnim = BOTH_KNEES1;
			playFullBody = qtrue;
			break;
		case HANDEXTEND_POSTTHROWN:
			if (pm->ps->forceDodgeAnim)
			{
				desiredAnim = BOTH_FORCE_GETUP_F2;
			}
			else
			{
				desiredAnim = BOTH_KNOCKDOWN5;
			}
			playFullBody = qtrue;
			break;
		case HANDEXTEND_DRAGGING:
			desiredAnim = BOTH_B1_BL___;
			break;
		case HANDEXTEND_JEDITAUNT:
			if (pm->ps->weapon == WP_DISRUPTOR)
			{
				//2-handed PUSH
				desiredAnim = BOTH_TUSKENTAUNT1;
			}
			else
			{
				desiredAnim = BOTH_GESTURE1;
			}
			break;
		case HANDEXTEND_FLAMETHROWER_HOLD:
			desiredAnim = BOTH_FLAMETHROWER;
			break;
		default:
			if (pm->ps->weapon == WP_MELEE ||
				pm->ps->weapon == WP_NONE ||
				pm->ps->weapon == WP_SABER && pm->ps->saberHolstered)
			{
				//2-handed PUSH
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
				{
					desiredAnim = BOTH_SUPERPUSH;
				}
				else
				{
					desiredAnim = pm->animations && pm->animations[BOTH_DUAL_PUSH].numFrames > 0 ? BOTH_DUAL_PUSH : BOTH_2HANDPUSH; // SP's push with fists when the set has it (MD9 12a8246)
				}
			}
			else
			{
				desiredAnim = BOTH_FORCEPUSH;
			}
			break;
		}

		if (!seperateOnTorso)
		{
			//of seperateOnTorso, handle it after setting the legs
			const int torsoAnimBefore = pm->ps->torsoAnim;

			PM_SetAnim(SETANIM_TORSO, desiredAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			// (2026-12-15) SP (ForceThrow) holds a push / pull anim on the torso for its whole length; an attack ends it.
			// MP set the timer to 1 here in every frame, so a saber / melee figure dropped into its stance when the hand
			// extend ended while its legs still played the anim (Anakin's BF2 pull: torso 0.85 s of 2.86 s). Such a
			// figure now keeps the timer the anim got when it started (the same anim does not restart it); guns go on as
			// before, into their raise anim at the end of the hand extend.
			if (!((pm->ps->forceHandExtend == HANDEXTEND_FORCEPUSH || pm->ps->forceHandExtend == HANDEXTEND_FORCEPULL)
				&& (pm->ps->weapon == WP_SABER || pm->ps->weapon == WP_MELEE)
				&& pm->ps->torsoAnim == desiredAnim && PM_ForceAnim(desiredAnim)))
			{
				pm->ps->torsoTimer = 1;
			}

			// SP (ForceThrow): a figure that stands still, not crouched, pushes / pulls with its whole body - its legs
			// play the anim too, once; a step cuts it (PM_Footsteps: moving overrides a force anim on the legs). MP
			// played it on the torso only. Decided in the frame the anim starts on the torso, as SP decides at the throw.
			// (PW_DISINT_4 is set by the push / pull itself: the mind trick extends the same hand without it.)
			if (pm->ps->torsoAnim != torsoAnimBefore
				&& (pm->ps->forceHandExtend == HANDEXTEND_FORCEPUSH || pm->ps->forceHandExtend == HANDEXTEND_FORCEPULL)
				&& pm->ps->powerups[PW_DISINT_4] > pm->cmd.serverTime
				&& PM_ForceAnim(pm->ps->torsoAnim)
				&& pm->ps->groundEntityNum != ENTITYNUM_NONE
				&& !pm->ps->velocity[0] && !pm->ps->velocity[1] && !pm->ps->velocity[2]
				&& !(pm->ps->pm_flags & PMF_DUCKED)
				&& !PM_InKnockDown(pm->ps))
			{
				PM_SetAnim(SETANIM_LEGS, desiredAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}

		if (playFullBody)
		{
			//sorry if all these exceptions are getting confusing. This one just means play on both legs and torso.
			PM_SetAnim(SETANIM_BOTH, desiredAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsTimer = pm->ps->torsoTimer = 1;
		}
		else if (pm->ps->forceHandExtend == HANDEXTEND_DODGE || pm->ps->forceHandExtend == HANDEXTEND_KNOCKDOWN ||
			pm->ps->forceHandExtend == HANDEXTEND_CHOKE && pm->ps->groundEntityNum == ENTITYNUM_NONE)
		{
			//special case, play dodge anim on whole body, choke anim too if off ground
			if (seperateOnTorso)
			{
				PM_SetAnim(SETANIM_LEGS, desiredAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->legsTimer = 1;

				PM_SetAnim(SETANIM_TORSO, desiredOnTorso, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->torsoTimer = 1;
			}
			else
			{
				PM_SetAnim(SETANIM_LEGS, desiredAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->legsTimer = 1;
			}
		}
		//reset the saberMove so we don't hang at the end of the handextend if we were in a saber move.
		pm->ps->saberMove = LS_READY;

		if (pm->ps->fd.forcePowersActive & 1 << FP_GRIP)
			PM_WeaponLightsaber();

		return;
	}

	// Wall runs are special jumps too, but SP has no weapon lock for them: the saber can swing (on the torso)
	// while the legs run along the wall, and the flip off the wall can attack.
	// Nor for the force long leap: SP attacks out of its start anim (the leap attack, PM_WeaponLightsaber), and
	// PM_WeaponLightsaber itself keeps the saber still during the rest of the leap.
	if ((PM_InSpecialJump(pm->ps->legsAnim) && !PM_InWallRunAnim(pm->ps->legsAnim)
		&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_START && pm->ps->legsAnim != BOTH_FORCELONGLEAP_ATTACK
		&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_ATTACK2 && pm->ps->legsAnim != BOTH_FORCELONGLEAP_LAND
		&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START && pm->ps->legsAnim != BOTH_FORCEJUMPDASH_ATTACK
		&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_LAND) ||
		BG_InRoll(pm->ps, pm->ps->legsAnim) ||
		PM_InRollComplete(pm->ps, pm->ps->legsAnim))
	{
		if (pm->ps->weaponTime < pm->ps->legsTimer)
		{
			pm->ps->weaponTime = pm->ps->legsTimer;
		}
	}

	if (pm->ps->duelInProgress)
	{
		pm->cmd.weapon = WP_SABER;
		pm->ps->weapon = WP_SABER;

		if (pm->ps->duelTime >= pm->cmd.serverTime)
		{
			pm->cmd.upmove = 0;
			pm->cmd.forwardmove = 0;
			pm->cmd.rightmove = 0;
			pm->cmd.buttons &= ~BUTTON_ATTACK;
			pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
			pm->cmd.buttons &= ~BUTTON_GRAPPLE;
			pm->cmd.buttons &= ~BUTTON_KICK;
		}
	}

	if (pm->ps->weapon == WP_SABER && pm->ps->saberMove != LS_READY && pm->ps->saberMove != LS_NONE)
	{
		pm->cmd.weapon = WP_SABER; //don't allow switching out mid-attack
	}

	if (pm->ps->weapon == WP_SABER)
	{
		//rww - we still need the item stuff, so we won't return immediately
		PM_WeaponLightsaber();
		killAfterItem = 1;
	}
	else if (pm->ps->weapon != WP_EMPLACED_GUN)
	{
		pm->ps->saberHolstered = 0;
	}

	if (PM_CanSetWeaponAnims())
	{
		if (pm->ps->weapon == WP_THERMAL ||
			pm->ps->weapon == WP_TRIP_MINE ||
			pm->ps->weapon == WP_DET_PACK)
		{// set the weapon anims
			if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
			{
				PM_RemoveGunnerAimFlag(qtrue);
			}
			if (pm->ps->weapon == WP_THERMAL)
			{
				if (pm->ps->torsoAnim == WeaponAttackAnim[pm->ps->weapon] && pm->ps->weaponTime - 200 <= 0)
				{
					PM_StartTorsoAnim(WeaponReadyAnim[pm->ps->weapon]);
				}
			}
			else
			{
				if (pm->ps->torsoAnim == WeaponAttackAnim[pm->ps->weapon] && pm->ps->weaponTime - 700 <= 0)
				{
					PM_StartTorsoAnim(WeaponReadyAnim[pm->ps->weapon]);
				}
			}
		}
	}

	// don't allow attack until all buttons are up
	if (pm->ps->pm_flags & PMF_RESPAWNED)
	{
		return;
	}

	// ignore if spectator
	if (pm->ps->clientNum < MAX_CLIENTS && pm->ps->persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		return;
	}

	// check for dead player
	if (pm->ps->stats[STAT_HEALTH] <= 0)
	{
		pm->ps->weapon = WP_NONE;
		return;
	}

	// check for item using
	if (pm->cmd.buttons & BUTTON_USE_HOLDABLE)
	{
		// fix: rocket lock bug, one of many...
		BG_ClearRocketLock(pm->ps);

		if (!(pm->ps->pm_flags & PMF_USE_ITEM_HELD))
		{
			if (!pm->ps->stats[STAT_HOLDABLE_ITEM])
			{
				return;
			}

			if (bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag == HI_FLAMETHROWER)
			{
				//flame thrower is handled earlier, just terminate out
				return;
			}

			if (!PM_ItemUsable(pm->ps, 0))
			{
				pm->ps->pm_flags |= PMF_USE_ITEM_HELD;
				return;
			}
			// These things never get used up or run out
			if (pm->ps->stats[STAT_HOLDABLE_ITEMS] & 1 << bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag)
			{
				if (bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_BINOCULARS &&
					bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_JETPACK &&    //done dont show
					bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_HEALTHDISP &&
					bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_AMMODISP &&
					bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_EWEB &&
					bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_CLOAK &&
					bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_FLAMETHROWER &&
					bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_SPHERESHIELD &&     //done dont show
					bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_GRAPPLE)
				{
					//never use up the binoculars or jetpack or dispensers or cloak or ...
					pm->ps->stats[STAT_HOLDABLE_ITEMS] -= 1 << bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag;
				}
			}
			else
			{
				return; //this should not happen...
			}

			pm->ps->pm_flags |= PMF_USE_ITEM_HELD;
			PM_AddEvent(EV_USE_ITEM0 + bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag);

			if (bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_BINOCULARS &&
				bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_JETPACK &&    //done dont show
				bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_HEALTHDISP &&
				bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_AMMODISP &&
				bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_EWEB &&
				bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_CLOAK &&
				bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_FLAMETHROWER &&
				bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_SPHERESHIELD &&     //done dont show
				bg_itemlist[pm->ps->stats[STAT_HOLDABLE_ITEM]].giTag != HI_GRAPPLE)
			{
				pm->ps->stats[STAT_HOLDABLE_ITEM] = 0;
				BG_CycleInven(pm->ps, 1);
			}
			return;
		}
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_USE_ITEM_HELD;
	}

	if (killAfterItem)
	{
		return;
	}

	// make weapon function
	if (pm->ps->weaponTime > 0)
	{
		pm->ps->weaponTime -= pml.msec;
	}
	else
	{
		if (pm->ps->ManualBlockingFlags & 1 << MBF_MELEEBLOCK)
		{
			//set up the block position
			PM_SetMeleeBlock();
			return; // as SP: no attack while melee blocking
		}
		else if (pm->cmd.buttons & BUTTON_KICK && pm->ps->communicatingflags & 1 << CF_KICKING)
		{
			//ok, try a kick I guess.//allow them to do the kick now!
			if (!PM_SaberInBounce(pm->ps->saberMove)
				&& !PM_SaberInKnockaway(pm->ps->saberMove)
				&& !PM_SaberInBrokenParry(pm->ps->saberMove)
				&& !PM_KickMove(pm->ps->saberMove)
				&& !PM_KickingAnim(pm->ps->torsoAnim)
				&& !PM_KickingAnim(pm->ps->legsAnim)
				&& !BG_InRoll(pm->ps, pm->ps->legsAnim)
				&& !PM_InKnockDown(pm->ps)) //not already in a kick
			{
				//player kicks
				int kick_move = PM_MeleeMoveForConditions();

				if (kick_move != -1)
				{
					if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
					{
						//if in air, convert kick to an in-air kick
						float gDist = PM_GroundDistance();

						if ((!PM_FlippingAnim(pm->ps->legsAnim) || pm->ps->legsTimer <= 0) &&
							gDist > 64.0f && //strict minimum
							gDist > -pm->ps->velocity[2] - 64.0f)
						{
							switch (kick_move)
							{
							case LS_KICK_F:
								kick_move = LS_KICK_F_AIR;
								break;
							case LS_KICK_F2:
								kick_move = LS_KICK_F_AIR2;
								break;
							case LS_KICK_B:
								kick_move = LS_KICK_B_AIR;
								break;
							case LS_KICK_B2:
								kick_move = LS_KICK_B_AIR;
								break;
							case LS_KICK_B3:
								kick_move = LS_KICK_B_AIR;
								break;
							case LS_SLAP_R:
								kick_move = LS_KICK_R_AIR;
								break;
							case LS_SMACK_R:
								kick_move = LS_KICK_R_AIR;
								break;
							case LS_KICK_R:
								kick_move = LS_KICK_R_AIR;
								break;
							case LS_SLAP_L:
								kick_move = LS_KICK_L_AIR;
								break;
							case LS_SMACK_L:
								kick_move = LS_KICK_L_AIR;
								break;
							case LS_KICK_L:
								kick_move = LS_KICK_L_AIR;
								break;
							default: //oh well, can't do any other kick move while in-air
								kick_move = -1;
								break;
							}
						}
						else
						{
							//off ground, but too close to ground
							kick_move = -1;
						}
					}
				}
				if (kick_move != -1)
				{
					int kickAnim = saberMoveData[kick_move].animToUse;

					if (kickAnim != -1)
					{
						PM_SetAnim(SETANIM_BOTH, kickAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						if (pm->ps->legsAnim == kickAnim)
						{
							pm->ps->weaponTime = pm->ps->legsTimer;
							return;
						}
					}
				}
			}
			//if got here then no move to do so put torso into leg idle or whatever
			if (pm->ps->torsoAnim != pm->ps->legsAnim)
			{
				PM_SetAnim(SETANIM_BOTH, pm->ps->legsAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			pm->ps->weaponTime = 0;
			return;
		}
	}

	if (pm->ps->isJediMaster && pm->ps->emplacedIndex)
	{
		pm->ps->emplacedIndex = 0;
		pm->ps->saberHolstered = 0;
	}

	if (pm->ps->duelInProgress && pm->ps->emplacedIndex)
	{
		pm->ps->emplacedIndex = 0;
		pm->ps->saberHolstered = 0;
	}

	if (pm->ps->weapon == WP_EMPLACED_GUN && pm->ps->emplacedIndex)
	{
		pm->cmd.weapon = WP_EMPLACED_GUN; //No switch for you!
		PM_EmplacedTorsoAnim();
	}

	if (pm->ps->isJediMaster || pm->ps->duelInProgress)
	{
		pm->cmd.weapon = WP_SABER;
		pm->ps->weapon = WP_SABER;

		if (pm->ps->isJediMaster)
		{
			BG_SetOnlyWeapon(pm->ps->stats, WP_SABER);
		}
	}
	else if (pm->ps->trueJedi)
	{
		// Jedi vs Merc (2026-11-18, DH): a Jedi keeps his saber and may also use the guns he bought in the shop. He can
		// never pick one up (BG_CanItemBeGrabbed) and spawns with the saber only, so a gun he carries came from the shop.
		BG_GiveWeapon(pm->ps->stats, WP_SABER);
		if (pm->cmd.weapon <= WP_NONE || pm->cmd.weapon >= WP_NUM_WEAPONS || !BG_HasWeapon(pm->ps->stats, pm->cmd.weapon))
		{
			pm->cmd.weapon = WP_SABER;
		}
		if (pm->ps->weapon <= WP_NONE || pm->ps->weapon >= WP_NUM_WEAPONS || !BG_HasWeapon(pm->ps->stats, pm->ps->weapon))
		{
			pm->ps->weapon = WP_SABER;
		}
	}

	amount = weaponData[pm->ps->weapon].energyPerShot;

	// take an ammo away if not infinite
	if (pm->ps->weapon != WP_NONE && pm->ps->weapon == pm->cmd.weapon &&
		(pm->ps->weaponTime <= 0 || pm->ps->weaponstate != WEAPON_FIRING))
	{
		if (pm->ps->clientNum < MAX_CLIENTS && pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] != -1)
		{
			if (pm->ps->eFlags & EF3_DUAL_WEAPONS)
			{
				if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] < weaponData[pm->ps->weapon].energyPerShot * 2 &&
					pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] < weaponData[pm->ps->weapon].altEnergyPerShot * 2)
				{
					if (pm->ps->weapon == WP_BRYAR_PISTOL)
					{
						PM_AddEventWithParm(EV_NOAMMO, WP_NUM_WEAPONS + pm->ps->weapon);

						if (pm->ps->weaponTime < 500)
						{
							pm->ps->weaponTime += 500;
						}
					}
					else
					{
						if (pm->ps->weaponTime < 50)
						{
							pm->ps->weaponTime += 50;
						}
					}
					return;
				}
			}
			else
			{
				// enough energy to fire this weapon?
				if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] < weaponData[pm->ps->weapon].energyPerShot &&
					pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] < weaponData[pm->ps->weapon].altEnergyPerShot)
				{
					PM_AddEventWithParm(EV_NOAMMO, WP_NUM_WEAPONS + pm->ps->weapon);

					if (pm->ps->weaponTime < 500)
					{
						pm->ps->weaponTime += 500;
					}
					return;
				}

				if (pm->ps->weapon == WP_DET_PACK && !pm->ps->hasDetPackPlanted &&
					pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] < 1)
				{
					PM_AddEventWithParm(EV_NOAMMO, WP_NUM_WEAPONS + pm->ps->weapon);

					if (pm->ps->weaponTime < 500)
					{
						pm->ps->weaponTime += 500;
					}
					return;
				}
			}
		}
	}

	// check for weapon change
	// can't change if weapon is firing, but can change
	// again if lowering or raising
	if (pm->ps->weaponTime <= 0 || pm->ps->weaponstate != WEAPON_FIRING && !(is_holding_block_button))
	{
		if (pm->ps->weapon != pm->cmd.weapon)
		{
			PM_BeginWeaponChange(pm->cmd.weapon);
		}
	}

	if (pm->ps->weaponTime > 0 && pm->ps->weapon != WP_FLECHETTE)
	{
		return;
	}
	if (pm->ps->weapon == WP_FLECHETTE)
	{
		if (!(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)) && pm->ps->weaponTime > 50000)
		{
			pm->ps->weaponTime = 0;
			pm->ps->weaponstate = WEAPON_READY;
			return;
		}
		if (pm->ps->weaponTime > 0)
		{
			return;
		}
	}

	if (pm->ps->weapon == WP_DISRUPTOR &&
		pm->ps->zoomMode == 1)
	{
		if (pm_cancelOutZoom)
		{
			pm->ps->zoomMode = 0;
			pm->ps->zoomFov = 0;
			pm->ps->zoomLocked = qfalse;
			pm->ps->zoomLockTime = 0;
			PM_AddEvent(EV_DISRUPTOR_ZOOMSOUND);
			return;
		}

		if (pm->cmd.forwardmove ||
			pm->cmd.rightmove ||
			pm->cmd.upmove > 0)
		{
			return;
		}
	}

	// change weapon if time
	if (pm->ps->weaponstate == WEAPON_DROPPING)
	{
		PM_FinishWeaponChange();
		return;
	}

	// Handle dual pistol logic when holding pistol
	if (pm->ps->weapon == WP_BRYAR_PISTOL)
	{
		qboolean allowDual = qfalse;

		// Boba/Mando classes always have duals
		if (pm_entSelf &&
			(pm_entSelf->s.botclass == BCLASS_BOBAFETT ||
				pm_entSelf->s.botclass == BCLASS_MANDOLORIAN ||
				pm_entSelf->s.botclass == BCLASS_MANDOLORIAN1 ||
				pm_entSelf->s.botclass == BCLASS_JANGO_NOJP ||
				pm_entSelf->s.botclass == BCLASS_MANDOLORIAN2))
		{
			allowDual = qtrue;
		}
#ifdef _GAME
		// Skill-based dual pistols
		else if (g_entities[pm->ps->clientNum].client->skillLevel[SK_PISTOL] >= FORCE_LEVEL_3)
		{
			allowDual = qtrue;
		}
#else
		// cgame can't see skill levels: keep the server's flag so the prediction doesn't strip the second pistol
		else if (pm->ps->eFlags & EF3_DUAL_WEAPONS)
		{
			allowDual = qtrue;
		}
#endif

		if (allowDual == qtrue)
		{
			pm->ps->eFlags |= EF3_DUAL_WEAPONS;
		}
		else
		{
			pm->ps->eFlags &= ~EF3_DUAL_WEAPONS;
		}
	}
	else
	{
		// Not holding pistol → no dual pistols
		pm->ps->eFlags &= ~EF3_DUAL_WEAPONS;
	}

	if (pm->ps->weaponstate == WEAPON_RAISING)
	{// wait until the weapon is up before allowing a fire
		pm->ps->weaponstate = WEAPON_READY;

		if (PM_CanSetWeaponAnims())
		{ // set the weapon anims
			if (pm->ps->weapon == WP_SABER)
			{
				if (is_walking_and_blocking == qtrue)
				{
					if ((pm->ps->fd.saberAnimLevel == SS_DUAL)) // SS_BLASTER (2026-10-14)
					{
						PM_StartTorsoAnim(PM_BlockingPoseForsaber_anim_levelDual());
					}
					else if (pm->ps->fd.saberAnimLevel == SS_STAFF)
					{
						PM_StartTorsoAnim(PM_BlockingPoseForsaber_anim_levelStaff());
					}
					else if (pm->ps->fd.saberAnimLevel == SS_BLASTER)
					{
						PM_StartTorsoAnim(PM_BlockingPoseForsaber_anim_levelSingle());
					}
					else
					{
						PM_StartTorsoAnim(PM_BlockingPoseForsaber_anim_levelSingle());
					}
				}
				else
				{
					PM_StartTorsoAnim(PM_IdlePoseForsaber_anim_level());
				}
			}
			else if (pm->ps->weapon == WP_MELEE || PM_IsRocketTrooper() == qtrue)
			{
				PM_StartTorsoAnim(pm->ps->legsAnim);
			}
			else
			{
				if (pm->ps->weapon == WP_DISRUPTOR && pm->ps->zoomMode == 1)
				{ // set the zoom anims
					PM_StartTorsoAnim(TORSO_WEAPONREADY4);
				}
				else if ((pm_entSelf && pm_entSelf->s.botclass == BCLASS_SBD) || (pm->ps->weapon == WP_BRYAR_OLD))
				{ // set SBD anims
					PM_StartTorsoAnim(SBD_WEAPON_STANDING);
				}
				else
				{
					if (pm->ps->weapon == WP_EMPLACED_GUN)
					{
						PM_EmplacedTorsoAnim();
					}
					else
					{ // set the weapon anims
						if (PM_CanSetWeaponReadyAnim() == qtrue)
						{
							PM_StartTorsoAnim(PM_GetWeaponReadyAnim());
						}
					}
				}
			}
		}

		return;
	}

	if (PM_HoldsGunAim())
	{
		// a player or bot keeps his gun up after a shot: the attack anim, then the aim pose (not the ready / idle pose)
		if (PM_CanSetWeaponAnims() && pm->ps->weaponTime <= 0 && pm->ps->torsoTimer <= 0
			&& pm->ps->torsoAnim != PM_GetWeaponAimAnim() && PM_CanSetWeaponReadyAnim() == qtrue)
		{
			PM_StartTorsoAnim(PM_GetWeaponAimAnim());
		}
	}
	else if (PM_CanSetWeaponAnims() &&
		!PM_IsRocketTrooper() &&
		pm->ps->weaponstate == WEAPON_READY && pm->ps->weaponTime <= 0 &&
		(pm->ps->weapon >= WP_BRYAR_PISTOL || pm->ps->weapon == WP_STUN_BATON) &&
		pm->ps->torsoTimer <= 0 &&
		pm->ps->torsoAnim != PM_GetWeaponReadyAnim() &&
		(pm->ps->torsoAnim != TORSO_WEAPONIDLE3 && pm->ps->torsoAnim != TORSO_WEAPONIDLE3_BDROID) &&
		pm->ps->weapon != WP_EMPLACED_GUN)
	{ // set the weapon anims
		if (PM_CanSetWeaponReadyAnim() == qtrue)
		{
			PM_StartTorsoAnim(PM_GetWeaponReadyAnim());
		}
	}
	else if (PM_CanSetWeaponAnims() && pm->ps->weapon == WP_MELEE)
	{
		if (pm->ps->weaponTime <= 0 && pm->ps->forceHandExtend == HANDEXTEND_NONE && pm->ps->torsoTimer == 0) // a taunt (or other held torso anim, a script's too: timer -1) plays out first
		{
			int desTAnim = pm->ps->legsAnim;

			if ((desTAnim == BOTH_STAND1 || desTAnim == BOTH_STAND1_BDROID) || desTAnim == BOTH_STAND2)
			{
				//remap the standard standing anims for melee stance
				desTAnim = BOTH_STAND6;
			}

			if (!(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
			{
				//don't do this while holding attack
				if (pm->ps->torsoAnim != desTAnim)
				{
					PM_StartTorsoAnim(desTAnim);
				}
			}
		}
	}
	else if (PM_CanSetWeaponAnims() && PM_IsRocketTrooper())
	{
		int desTAnim = pm->ps->legsAnim;

		if (!(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
		{
			//don't do this while holding attack
			if (pm->ps->torsoAnim != desTAnim)
			{
				PM_StartTorsoAnim(desTAnim);
			}
		}
	}

	if (((pm->ps->torsoAnim == TORSO_WEAPONREADY4 || pm->ps->torsoAnim == TORSO_WEAPONREADY3_BDROID) || (pm->ps->torsoAnim == BOTH_ATTACK4 || pm->ps->torsoAnim == BOTH_ATTACK3_BDROID)) &&
		(pm->ps->weapon != WP_DISRUPTOR || pm->ps->zoomMode != 1) &&
		!PM_HoldsGunAim()) // the gun holds the aim after a shot
	{
		if (pm->ps->weapon == WP_EMPLACED_GUN)
		{
			PM_EmplacedTorsoAnim();
		} // set the weapon anims
		else
		{
			if (PM_CanSetWeaponReadyAnim() == qtrue)
			{
				PM_StartTorsoAnim(PM_GetWeaponReadyAnim());
			}
		}
	}
	else if ((pm->ps->torsoAnim != TORSO_WEAPONREADY4 && pm->ps->torsoAnim != TORSO_WEAPONREADY3_BDROID) &&
		(pm->ps->torsoAnim != BOTH_ATTACK4 && pm->ps->torsoAnim != BOTH_ATTACK3_BDROID) &&
		PM_CanSetWeaponAnims() &&
		(pm->ps->weapon == WP_DISRUPTOR && pm->ps->zoomMode == 1))
	{
		PM_StartTorsoAnim(TORSO_WEAPONREADY4);
	}

	if (pm->ps->clientNum >= MAX_CLIENTS &&
		pm_entSelf &&
		pm_entSelf->s.NPC_class == CLASS_VEHICLE)
	{
		//we are a vehicle
		veh = pm_entSelf;
	}
	if (veh
		&& veh->m_pVehicle)
	{
		if (g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID].fHoming
			|| g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID].fHoming)
		{
			//don't clear the rocket locking ever?
			vehicleRocketLock = qtrue;
		}
	}

	if (!vehicleRocketLock)
	{
		if (pm->ps->weapon != WP_ROCKET_LAUNCHER)
		{
			if (pm_entSelf && pm_entSelf->s.NPC_class != CLASS_VEHICLE && pm->ps->m_iVehicleNum)
			{
				//riding a vehicle, the vehicle will tell me my rocketlock stuff...
			}
			else
			{
				pm->ps->rocketLockIndex = ENTITYNUM_NONE;
				pm->ps->rocketLockTime = 0;
				pm->ps->rocketTargetTime = 0;
			}
		}
	}

	if (PM_DoChargedWeapons(vehicleRocketLock, veh))
	{
		// In some cases the charged weapon code may want us to short circuit the rest of the firing code
		return;
	}

	// check for fire
	if (!(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
	{
		pm->ps->weaponTime = 0;
		pm->ps->weaponstate = WEAPON_READY;
		return;
	}

	if (pm->ps->weapon == WP_EMPLACED_GUN)
	{
		addTime = weaponData[pm->ps->weapon].fireTime;
		pm->ps->weaponTime += addTime;
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
		{
			PM_AddEvent(EV_ALTFIRE);
		}
		else
		{
			PM_AddEvent(EV_FIRE_WEAPON);
		}
		return;
	}
	if (pm->ps->m_iVehicleNum && pm_entSelf && pm_entSelf->s.NPC_class == CLASS_VEHICLE)
	{
		//a vehicle NPC that has a pilot
		pm->ps->weaponstate = WEAPON_FIRING;
		pm->ps->weaponTime += 100;
#ifdef _GAME //hack, only do it game-side. vehicle weapons don't really need predicting I suppose.
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
		{
			G_CheapWeaponFire(pm->ps->clientNum, EV_ALTFIRE);
		}
		else
		{
			G_CheapWeaponFire(pm->ps->clientNum, EV_FIRE_WEAPON);
		}
#endif
		return;
	}

	if (pm->ps->weapon == WP_DISRUPTOR &&
		pm->cmd.buttons & BUTTON_ALT_ATTACK &&
		!pm->ps->zoomLocked)
	{
		return;
	}

	if (pm->ps->weapon == WP_DISRUPTOR &&
		pm->cmd.buttons & BUTTON_ALT_ATTACK &&
		pm->ps->zoomMode == 2)
	{
		//can't use disruptor secondary while zoomed binoculars
		return;
	}
	//special fire animation overrides for NPCs
	// SJE: and for rockettrooper players/bots drawn with the rockettrooper skeleton: its cfg only has these two fire
	// anims (SP: attack1 on the ground, attack2 in the air); a player flies with the jetpack (PM_JETPACK)
	if (pm_entSelf && (pm_entSelf->s.NPC_class == CLASS_ROCKETTROOPER
		|| pm_entSelf->s.botclass == BCLASS_ROCKETTROOPER && BG_AnimSetIsRocketTrooper(pm_entSelf->localAnimIndex)))
	{
		if (pm->ps->eFlags2 & EF2_FLYING || pm->ps->pm_type == PM_JETPACK)
		{
			PM_StartTorsoAnim(BOTH_ATTACK2);
		}
		else
		{
			PM_StartTorsoAnim(BOTH_ATTACK1);
		}
	}
	else if (pm_entSelf && pm_entSelf->s.NPC_class == CLASS_ASSASSIN_DROID)
	{
		// Crouched Attack
		if (PM_CrouchAnim(pm->ps->legsAnim))
		{
			PM_StartTorsoAnim(BOTH_ATTACK2);
		}
		// Standing Attack
		//-----------------
		else
		{
			PM_StartTorsoAnim(BOTH_ATTACK3);
		}
	}
	else if (pm->ps->clientNum < MAX_CLIENTS && pm_entSelf && pm->gametype != GT_SIEGE &&
		!BG_AnimSetIsHumanoidLike(pm_entSelf->localAnimIndex) &&
		BG_ClassCreatureAttackAnim(pm->ps->botclass, pm->ps->weapon, pm->cmd.buttons & BUTTON_ALT_ATTACK ? qtrue : qfalse) != -1)
	{
		// SJE: creature / droid players attack with the whole-body anims their SP AI plays (wampa slash / backhand,
		// rancor smash / bite, howler lunge / tongue, mine monster bites, R2/R5 stun zap); the hit itself is the
		// usual melee / stun trace (FireWeapon), and the next attack waits for the anim
		const int attackAnim = BG_ClassCreatureAttackAnim(pm->ps->botclass, pm->ps->weapon,
			pm->cmd.buttons & BUTTON_ALT_ATTACK ? qtrue : qfalse);

		PM_SetAnim(SETANIM_BOTH, attackAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
		if (pm->ps->torsoAnim == attackAnim && pm->ps->torsoTimer > 0)
		{
			pm->ps->weaponTime = pm->ps->torsoTimer;
		}
	}
	else if (pm->ps->weapon == WP_DISRUPTOR && pm->ps->zoomMode == 1)
	{
		PM_StartTorsoAnim(BOTH_ATTACK4);
	}
	else if (pm_entSelf && pm_entSelf->s.botclass == BCLASS_SBD)
	{
		PM_StartTorsoAnim(SBD_WEAPON_OUT_STANDING);
	}
	else if (pm->ps->weapon == WP_BRYAR_OLD)
	{
		PM_StartTorsoAnim(SBD_WEAPON_OUT_STANDING);
	}
	else if (pm->ps->weapon == WP_MELEE)
	{
		if (pm->ps->ManualBlockingFlags & 1 << MBF_MELEEBLOCK)
		{
			PM_SetMeleeBlock();
			return; // as SP: no punch / grapple while melee blocking
		}
		//special anims for standard melee attacks
		if (!pm->ps->m_iVehicleNum)
		{
			//if riding a vehicle don't do this stuff at all
			if (pm->cmd.buttons & BUTTON_ATTACK && pm->cmd.buttons & BUTTON_ALT_ATTACK)
			{
				//ok, grapple time
#if 0 //eh, I want to try turning the saber off, but can't do that reliably for prediction..
				qboolean icandoit = qtrue;

				if (pm->ps->weaponTime > 0)
				{ //weapon busy
					icandoit = qfalse;
				}
				if (pm->ps->forceHandExtend != HANDEXTEND_NONE)
				{ //force power or knockdown or something
					icandoit = qfalse;
				}
				if (pm->ps->weapon != WP_SABER && pm->ps->weapon != WP_MELEE)
				{
					icandoit = qfalse;
				}

				if (icandoit)
				{
					PM_SetAnim(SETANIM_BOTH, BOTH_KYLE_GRAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					if (pm->ps->torsoAnim == BOTH_KYLE_GRAB)
					{ //providing the anim set succeeded..
						pm->ps->torsoTimer += 500; //make the hand stick out a little longer than it normally would
						if (pm->ps->legsAnim == pm->ps->torsoAnim)
						{
							pm->ps->legsTimer = pm->ps->torsoTimer;
						}
						pm->ps->weaponTime = pm->ps->torsoTimer;
						return;
					}
				}
#else
#ifdef _GAME
				if (pm_entSelf)
				{
					if (TryGrapple((gentity_t*)pm_entSelf))
					{
						return;
					}
				}
#else
				return;
#endif
#endif
			}
			if (pm->cmd.buttons & BUTTON_ALT_ATTACK && pm->ps->weapon == WP_MELEE)
			{
				//kicks
				if (!PM_KickingAnim(pm->ps->torsoAnim) &&
					!PM_KickingAnim(pm->ps->legsAnim) &&
					!BG_InRoll(pm->ps, pm->ps->legsAnim) &&
					pm->ps->communicatingflags & 1 << CF_KICKING)
				{
					int kick_move = PM_CheckKick();
					if (kick_move == LS_HILT_BASH)
					{
						//yeah.. no hilt to bash with!
						kick_move = LS_KICK_F;
					}

					if (kick_move != -1)
					{
						if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
						{
							//if in air, convert kick to an in-air kick
							float gDist = PM_GroundDistance();
							//let's only allow air kicks if a certain distance from the ground
							//it's silly to be able to do them right as you land.
							//also looks wrong to transition from a non-complete flip anim...
							if ((!PM_FlippingAnim(pm->ps->legsAnim) || pm->ps->legsTimer <= 0) &&
								gDist > 64.0f && //strict minimum
								gDist > -pm->ps->velocity[2] - 64.0f)
								//make sure we are high to ground relative to downward velocity as well
							{
								switch (kick_move)
								{
								case LS_KICK_F:
									kick_move = LS_KICK_F_AIR;
									break;
								case LS_KICK_F2:
									kick_move = LS_KICK_F_AIR2;
									break;
								case LS_KICK_B:
									kick_move = LS_KICK_B_AIR;
									break;
								case LS_KICK_B2:
									kick_move = LS_KICK_B_AIR;
									break;
								case LS_KICK_B3:
									kick_move = LS_KICK_B_AIR;
									break;
								case LS_SLAP_R:
									kick_move = LS_KICK_R_AIR;
									break;
								case LS_SMACK_R:
									kick_move = LS_KICK_R_AIR;
									break;
								case LS_KICK_R:
									kick_move = LS_KICK_R_AIR;
									break;
								case LS_SLAP_L:
									kick_move = LS_KICK_L_AIR;
									break;
								case LS_SMACK_L:
									kick_move = LS_KICK_L_AIR;
									break;
								case LS_KICK_L:
									kick_move = LS_KICK_L_AIR;
									break;
								default: //oh well, can't do any other kick move while in-air
									kick_move = -1;
									break;
								}
							}
							else
							{
								//off ground, but too close to ground
								kick_move = -1;
							}
						}
					}

					if (kick_move != -1)
					{
						int kickAnim = saberMoveData[kick_move].animToUse;

						if (kickAnim != -1)
						{
							PM_SetAnim(SETANIM_BOTH, kickAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							if (pm->ps->legsAnim == kickAnim)
							{
								pm->ps->weaponTime = pm->ps->legsTimer;
								return;
							}
						}
					}
				}

				//if got here then no move to do so put torso into leg idle or whatever
				if (pm->ps->torsoAnim != pm->ps->legsAnim)
				{
					PM_SetAnim(SETANIM_BOTH, pm->ps->legsAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				pm->ps->weaponTime = 0;
				return;
			}
			if (pm->cmd.buttons & BUTTON_KICK && pm->ps->communicatingflags & 1 << CF_KICKING)
			{
				//kicks
				if (!PM_SaberInBounce(pm->ps->saberMove)
					&& !PM_SaberInKnockaway(pm->ps->saberMove)
					&& !PM_SaberInBrokenParry(pm->ps->saberMove)
					&& !PM_KickMove(pm->ps->saberMove)
					&& !PM_KickingAnim(pm->ps->torsoAnim)
					&& !PM_KickingAnim(pm->ps->legsAnim)
					&& !BG_InRoll(pm->ps, pm->ps->legsAnim)
					&& !PM_InKnockDown(pm->ps)) //not already in a kick
				{
					//player kicks
					int kick_move = PM_MeleeMoveForConditions();

					if (kick_move == LS_HILT_BASH)
					{
						//yeah.. no hilt to bash with!
						kick_move = LS_KICK_F2;
					}

					if (kick_move != -1)
					{
						if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
						{
							//if in air, convert kick to an in-air kick
							float gDist = PM_GroundDistance();

							if ((!PM_FlippingAnim(pm->ps->legsAnim) || pm->ps->legsTimer <= 0) &&
								gDist > 64.0f && //strict minimum
								gDist > -pm->ps->velocity[2] - 64.0f)
								//make sure we are high to ground relative to downward velocity as well
							{
								switch (kick_move)
								{
								case LS_KICK_F:
									kick_move = LS_KICK_F_AIR;
									break;
								case LS_KICK_F2:
									kick_move = LS_KICK_F_AIR2;
									break;
								case LS_KICK_B:
									kick_move = LS_KICK_B_AIR;
									break;
								case LS_KICK_B2:
									kick_move = LS_KICK_B_AIR;
									break;
								case LS_KICK_B3:
									kick_move = LS_KICK_B_AIR;
									break;
								case LS_SLAP_R:
									kick_move = LS_KICK_R_AIR;
									break;
								case LS_SMACK_R:
									kick_move = LS_KICK_R_AIR;
									break;
								case LS_KICK_R:
									kick_move = LS_KICK_R_AIR;
									break;
								case LS_SLAP_L:
									kick_move = LS_KICK_L_AIR;
									break;
								case LS_SMACK_L:
									kick_move = LS_KICK_L_AIR;
									break;
								case LS_KICK_L:
									kick_move = LS_KICK_L_AIR;
									break;
								default: //oh well, can't do any other kick move while in-air
									kick_move = -1;
									break;
								}
							}
							else
							{
								//off ground, but too close to ground
								kick_move = -1;
							}
						}
					}

					if (kick_move != -1)
					{
						int kickAnim = saberMoveData[kick_move].animToUse;

						if (kickAnim != -1)
						{
							PM_SetAnim(SETANIM_BOTH, kickAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							if (pm->ps->legsAnim == kickAnim)
							{
								pm->ps->weaponTime = pm->ps->legsTimer;
								return;
							}
						}
					}
				}

				//if got here then no move to do so put torso into leg idle or whatever
				if (pm->ps->torsoAnim != pm->ps->legsAnim)
				{
					PM_SetAnim(SETANIM_BOTH, pm->ps->legsAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				pm->ps->weaponTime = 0;
				return;
			}
			//just punch
			int desTAnim = BOTH_MELEE1;

			if (pm->ps->torsoAnim == BOTH_MELEE1)
			{
				desTAnim = BOTH_MELEE2;
			}
			PM_StartTorsoAnim(desTAnim);

			if (pm->ps->torsoAnim == desTAnim)
			{
				pm->ps->weaponTime = pm->ps->torsoTimer;
			}
		}
	}
	else if (PM_GunStanceOn())
	{// SP g_gunStance: the shot of the weapon set, whole body (PM_GunStance at the end of the move)
		pm_gunShotNum = pm->ps->clientNum;
		pm_gunShotTime = pm->cmd.serverTime;
	}
	else
	{// set the weapon anims
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
		{// Alternate weapon firing
			if (pm->ps->eFlags & EF3_DUAL_WEAPONS && pm->ps->weapon == WP_BRYAR_PISTOL)
			{
				PM_StartTorsoAnim(WeaponAltAttackAnim2[pm->ps->weapon]);
			}
#ifdef _GAME
			// Skill-based dual pistols
			else if (g_entities[pm->ps->clientNum].client->skillLevel[SK_PISTOL] >= FORCE_LEVEL_3 &&
				(pm->ps->weapon == WP_BRYAR_PISTOL))
			{
				PM_StartTorsoAnim(WeaponAltAttackAnim2[pm->ps->weapon]);
			}
#endif
			else if (pm->ps->weapon == WP_NOGHRI_STICK)
			{
				// the noghri stick's swing
				PM_StartStickSwingAnim(BOTH_TUSKENATTACK1 + pm->cmd.serverTime / 50 % 3);
			}
			else if (pm->ps->weapon == WP_TUSKEN_RIFLE)
			{
				// the tusken rifle's butt bash
				PM_StartStickSwingAnim(BOTH_TUSKENATTACK1 + pm->cmd.serverTime / 50 % 3);
			}
			else if (pm->ps->weapon == WP_TUSKEN_STAFF)
			{
				// the tusken staff's lunge (as SP)
				PM_StartStickSwingAnim(BOTH_TUSKENLUNGE1);
			}
			else
			{
				PM_StartTorsoAnim(WeaponAltAttackAnim[pm->ps->weapon]);
			}
		}
		else
		{ // Normal weapon firing
			if (pm->ps->eFlags & EF3_DUAL_WEAPONS && pm->ps->weapon == WP_BRYAR_PISTOL)
			{
				PM_StartTorsoAnim(WeaponAttackAnim2[pm->ps->weapon]);
			}
#ifdef _GAME
			// Skill-based dual pistols
			else if (g_entities[pm->ps->clientNum].client->skillLevel[SK_PISTOL] >= FORCE_LEVEL_3 &&
				(pm->ps->weapon == WP_BRYAR_PISTOL))
			{
				PM_StartTorsoAnim(WeaponAttackAnim2[pm->ps->weapon]);
			}
#endif
			else if (pm->ps->weapon == WP_TUSKEN_STAFF)
			{
				// the tusken staff's swing
				PM_StartStickSwingAnim(BOTH_TUSKENATTACK1 + pm->cmd.serverTime / 50 % 3);
			}
			else
			{
				PM_StartTorsoAnim(PM_BattleDroidHipGun(pm->ps->weapon) ? WeaponAltAttackAnim[pm->ps->weapon]
					: WeaponAttackAnim[pm->ps->weapon]); // SP: battle droids fire from the hip
			}
		}
	}

	if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		amount = weaponData[pm->ps->weapon].altEnergyPerShot;
	}
	else
	{
		amount = weaponData[pm->ps->weapon].energyPerShot;
	}

	if (pm->ps->eFlags & EF3_DUAL_WEAPONS && pm->ps->weapon == WP_BRYAR_PISTOL)
	{
		amount *= 2;
	}
	pm->ps->weaponstate = WEAPON_FIRING;

	// take an ammo away if not infinite
	if (pm->ps->clientNum < MAX_CLIENTS && pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] != -1)
	{
		// enough energy to fire this weapon?
		if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] - amount >= 0)
		{
			pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] -= amount;
		}
		else // Not enough energy
		{
			// Switch weapons
			if (pm->ps->weapon != WP_DET_PACK || !pm->ps->hasDetPackPlanted)
			{
				PM_AddEventWithParm(EV_NOAMMO, WP_NUM_WEAPONS + pm->ps->weapon);
				if (pm->ps->weaponTime < 500)
				{
					pm->ps->weaponTime += 500;
				}
			}
			return;
		}
	}

	if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		if (pm->ps->weapon == WP_DISRUPTOR && pm->ps->zoomMode != 1)
		{
			PM_AddEvent(EV_FIRE_WEAPON);
			addTime = weaponData[pm->ps->weapon].fireTime;
		}
		else
		{
			if (pm->ps->weapon != WP_MELEE || !pm->ps->m_iVehicleNum)
			{
				//do not fire melee events at all when on vehicle
				PM_AddEvent(EV_ALTFIRE);
			}
			addTime = weaponData[pm->ps->weapon].altFireTime;
		}
	}
	else
	{
		if (pm->ps->weapon != WP_MELEE || !pm->ps->m_iVehicleNum)
		{
			//do not fire melee events at all when on vehicle
			PM_AddEvent(EV_FIRE_WEAPON);
		}

		addTime = weaponData[pm->ps->weapon].fireTime;

#ifdef _GAME
		if (1)
		{
			gentity_t* ent = &g_entities[pm->ps->clientNum];

			if (ent->client->ps.weapon == WP_BLASTER && ent->client->skillLevel[SK_BLASTERRATEOFFIREUPGRADE] > FORCE_LEVEL_0)
			{
				addTime = 350;
			}
		}
#endif

		if (pm->gametype == GT_SIEGE && pm->ps->weapon == WP_DET_PACK)
		{
			// were far too spammy before?  So says Rick.
			addTime *= 2;
		}
	}
	if (BG_MissionWeaponsSP() && pm->ps->eFlags & EF3_DUAL_WEAPONS && pm->ps->weapon == WP_BRYAR_PISTOL)
	{
		// SP fires two pistols in turn, one bolt per delay; double the interval to match the same bolt rate.
		addTime *= 2;
	}
	// weapon variants (2026-10-31): each gun its own rate of fire (x the base weapon's time between shots)
	addTime = BG_WeaponVariantFireTime(pm->ps->weaponVariant, pm->ps->weapon, addTime,
		(pm->cmd.buttons & BUTTON_ALT_ATTACK) ? qtrue : qfalse);
	pm->ps->weaponTime += addTime;
	pm->ps->lastShotTime = pm->cmd.serverTime; // when we last fired our gun (the gun holds the aim after it: PM_HoldsGunAim)

	if ((pm->ps->weapon == WP_NOGHRI_STICK && pm->cmd.buttons & BUTTON_ALT_ATTACK
		|| pm->ps->weapon == WP_TUSKEN_RIFLE && pm->cmd.buttons & BUTTON_ALT_ATTACK
		|| pm->ps->weapon == WP_TUSKEN_STAFF) && pm->ps->torsoTimer > pm->ps->weaponTime)
	{
		// no dart or new swing until the swing is done
		pm->ps->weaponTime = pm->ps->torsoTimer;
	}
}

/*
================
PM_Animate
================
*/

extern qboolean BG_IsAlreadyinTauntAnim(int anim);
static void PM_BotGesture(void)
{
	if (BG_IsAlreadyinTauntAnim(pm->ps->torsoAnim))
	{
		return;
	}

#ifdef _GAME
	if (!(g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT))
	{
		return;
	}
#endif

	if (pm->ps->stats[STAT_HEALTH] <= 1)
	{
		return;
	}

	if (PM_SaberInAttack(pm->ps->saberMove) || pm->ps->saberLockTime >= pm->cmd.serverTime)
	{
		return;
	}

	if (!pm->ps->m_iVehicleNum)
	{
		if (pm->cmd.buttons & BUTTON_GESTURE)
		{
			PM_AddEvent(EV_TAUNT);

			if (pm->ps->weapon != WP_SABER) //MP
			{
				if (pm_entSelf->s.botclass == BCLASS_VADER || pm_entSelf->s.botclass == BCLASS_DESANN || BG_ModelVaderTaunt(PM_ModelName()))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					if (pm->ps->weapon == WP_DISRUPTOR)
					{
						PM_SetAnim(SETANIM_TORSO, BOTH_TUSKENTAUNT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						PM_SetAnim(SETANIM_TORSO, TORSO_HANDSIGNAL4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
			}
			else if (pm->ps->weapon == WP_MELEE) //MP
			{
				if (pm_entSelf->s.botclass == BCLASS_VADER || pm_entSelf->s.botclass == BCLASS_DESANN || BG_ModelVaderTaunt(PM_ModelName()))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					PM_SetAnim(SETANIM_TORSO, TORSO_HANDSIGNAL4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
			else
			{
				switch (pm->ps->fd.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
				case SS_MEDIUM:
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER (2026-10-14)
					PM_SetAnim(SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_DUAL:
					pm->ps->saberHolstered = 0;
					PM_SetAnim(SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_STAFF:
					pm->ps->saberHolstered = 0;
					PM_SetAnim(SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				default:;
				}
			}

			pm->ps->forceHandExtendTime = pm->cmd.serverTime + 1000;
		}
		else if (pm->cmd.buttons & BUTTON_RESPECT)
		{
			PM_AddEvent(EV_TAUNT);

			if (pm->ps->weapon != WP_SABER) //MP
			{
				if (pm_entSelf->s.botclass == BCLASS_VADER || pm_entSelf->s.botclass == BCLASS_DESANN || BG_ModelVaderTaunt(PM_ModelName()))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					if (pm->ps->weapon == WP_DISRUPTOR)
					{
						PM_SetAnim(SETANIM_TORSO, BOTH_TUSKENTAUNT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						PM_SetAnim(SETANIM_TORSO, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
			}
			else if (pm->ps->weapon == WP_MELEE) //MP
			{
				if (pm_entSelf->s.botclass == BCLASS_VADER || pm_entSelf->s.botclass == BCLASS_DESANN || BG_ModelVaderTaunt(PM_ModelName()))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					PM_SetAnim(SETANIM_TORSO, TORSO_HANDSIGNAL4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
			else
			{
				pm->ps->saberHolstered = 2;
				if (pm_entSelf->s.botclass == BCLASS_VADER || pm_entSelf->s.botclass == BCLASS_DESANN || BG_ModelVaderTaunt(PM_ModelName()))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}

			pm->ps->forceHandExtendTime = pm->cmd.serverTime + 1000;
		}
		else if (pm->cmd.buttons & BUTTON_FLOURISH)
		{
			PM_AddEvent(EV_TAUNT);

			if (pm->ps->weapon != WP_SABER) //MP
			{
				if (pm_entSelf->s.botclass == BCLASS_VADER || pm_entSelf->s.botclass == BCLASS_DESANN || BG_ModelVaderTaunt(PM_ModelName()))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					if (pm->ps->weapon == WP_DISRUPTOR)
					{
						PM_SetAnim(SETANIM_TORSO, BOTH_TUSKENTAUNT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						PM_SetAnim(SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
			}
			else if (pm->ps->weapon == WP_MELEE) //MP
			{
				if (pm_entSelf->s.botclass == BCLASS_VADER || pm_entSelf->s.botclass == BCLASS_DESANN || BG_ModelVaderTaunt(PM_ModelName()))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					PM_SetAnim(SETANIM_TORSO, TORSO_HANDSIGNAL4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
			else
			{
				switch (pm->ps->fd.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
					PM_SetAnim(SETANIM_TORSO, BOTH_VICTORY_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_MEDIUM:
					PM_SetAnim(SETANIM_TORSO, BOTH_VICTORY_MEDIUM, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER (2026-10-14)
					pm->ps->saberHolstered = 0;
					PM_SetAnim(SETANIM_TORSO, BOTH_VICTORY_STRONG, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_DUAL:
					pm->ps->saberHolstered = 0;
					PM_SetAnim(SETANIM_TORSO, BOTH_VICTORY_DUAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_STAFF:
					pm->ps->saberHolstered = 0;
					PM_SetAnim(SETANIM_TORSO, BOTH_VICTORY_STAFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				default:;
				}
			}

			pm->ps->forceHandExtendTime = pm->cmd.serverTime + 1000;
		}
		else if (pm->cmd.buttons & BUTTON_GLOAT)
		{
			PM_AddEvent(EV_TAUNT);

			if (pm->ps->weapon != WP_SABER) //MP
			{
				if (pm_entSelf->s.botclass == BCLASS_VADER || pm_entSelf->s.botclass == BCLASS_DESANN || BG_ModelVaderTaunt(PM_ModelName()))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					if (pm->ps->weapon == WP_DISRUPTOR)
					{
						PM_SetAnim(SETANIM_TORSO, BOTH_TUSKENTAUNT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						PM_SetAnim(SETANIM_TORSO, TORSO_HANDSIGNAL2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
			}
			else if (pm->ps->weapon == WP_MELEE) //MP
			{
				if (pm_entSelf->s.botclass == BCLASS_VADER || pm_entSelf->s.botclass == BCLASS_DESANN || BG_ModelVaderTaunt(PM_ModelName()))
				{
					PM_SetAnim(SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					PM_SetAnim(SETANIM_TORSO, TORSO_HANDSIGNAL4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
			else
			{
				switch (pm->ps->fd.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
					PM_SetAnim(SETANIM_TORSO, BOTH_SHOWOFF_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_MEDIUM:
					PM_SetAnim(SETANIM_TORSO, BOTH_SHOWOFF_MEDIUM, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER (2026-10-14)
					PM_SetAnim(SETANIM_TORSO, BOTH_SHOWOFF_STRONG, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_DUAL:
					PM_SetAnim(SETANIM_TORSO, BOTH_SHOWOFF_DUAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_STAFF:
					PM_SetAnim(SETANIM_TORSO, BOTH_SHOWOFF_STAFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				default:;
				}
			}

			pm->ps->forceHandExtendTime = pm->cmd.serverTime + 1000;
		}
	}
}

/*
================
PM_DropTimers
================
*/
void BG_SetLegsAnimTimer(playerState_t* ps, int time); // bg_panimate.c
void BG_SetTorsoAnimTimer(playerState_t* ps, int time);

static void PM_DropTimers(void)
{
	// drop misc timing counter
	if (pm->ps->pm_time)
	{
		if (pml.msec >= pm->ps->pm_time)
		{
			pm->ps->pm_flags &= ~PMF_ALL_TIMES;
			pm->ps->pm_time = 0;
		}
		else
		{
			pm->ps->pm_time -= pml.msec;
		}
	}

	// drop animation counter
	// (through BG_SetLegsAnimTimer / BG_SetTorsoAnimTimer, as SP's PM_DropTimers, 2026-11-18: an anim a script waits for
	// (SET_ANIM_BOTH / UPPER / LOWER in a dowait or a task) is done when its timer runs out. Counting it down here
	// directly never told ICARUS, so the script waited until some other anim replaced it - forever for a cinematic NPC:
	// kejim_post's intro stopped after Jan's first line.)
	if (pm->ps->legsTimer > 0)
	{
		const int new_time = pm->ps->legsTimer - pml.msec;
		BG_SetLegsAnimTimer(pm->ps, new_time > 0 ? new_time : 0);
	}

	if (pm->ps->torsoTimer > 0)
	{
		const int new_time = pm->ps->torsoTimer - pml.msec;
		BG_SetTorsoAnimTimer(pm->ps, new_time > 0 ? new_time : 0);
	}
}

// Following function is stateless (at the moment). And hoisting it out
// of the namespace here is easier than fixing all the places it's used,
// which includes files that are also compiled in SP. We do need to make
// sure we only get one copy in the linker, though.

qboolean BG_UnrestrainedPitchRoll(const playerState_t* ps, const Vehicle_t* p_veh)
{
	if (bg_fighterAltControl.integer
		&& ps->clientNum < MAX_CLIENTS //real client
		&& ps->m_iVehicleNum //in a vehicle
		&& p_veh //valid vehicle data pointer
		&& p_veh->m_pVehicleInfo //valid vehicle info
		&& p_veh->m_pVehicleInfo->type == VH_FIGHTER) //fighter
	{
		//can roll and pitch without limitation!
		return qtrue;
	}
	return qfalse;
}

// Which of the two dodge leans straight forward / back (PM_UpdateViewAngles): it was Q_irand, so the server and the
// client's prediction each drew their own - the dodging player saw one lean and then the server's other one. Now from the
// command's time and the client, the same on both sides (PM_UpdateViewAngles also runs outside a pmove: not pm).
static qboolean PM_DodgeLeanFirst(const playerState_t* ps, const usercmd_t* cmd)
{
	int seed = cmd->serverTime * 31 + ps->clientNum * 1103;
	Q_random(&seed); // mix the seed once
	return Q_random(&seed) >= 0.5f ? qtrue : qfalse;
}

qboolean G_OkayToLean(const playerState_t* ps, const usercmd_t* uscmd, const qboolean interruptOkay)
{
	if (ps->clientNum < MAX_CLIENTS //player
		&& ps->groundEntityNum != ENTITYNUM_NONE //on ground
		&& (interruptOkay //okay to interrupt a lean
			&& !PM_CrouchAnim(ps->legsAnim)
			&& PM_DodgeAnim(ps->torsoAnim)
			|| PM_BlockAnim(ps->torsoAnim) || PM_BlockDualAnim(ps->torsoAnim) || PM_BlockStaffAnim(ps->torsoAnim)
			|| PM_MeleeblockAnim(ps->torsoAnim) //already leaning
			|| !ps->weaponTime //not attacking or being prevented from attacking
			&& !ps->legsTimer //not in any held legs anim
			&& !ps->torsoTimer) //not in any held torso anim
		&& !(uscmd->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_LIGHTNING | BUTTON_FORCEPOWER |
			BUTTON_DASH | BUTTON_FORCE_DRAIN | BUTTON_FORCEGRIP)) //not trying to attack
		&& !(ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
		&& VectorCompare(ps->velocity, vec3_origin))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean G_OkayToDoStandingBlock(const playerState_t* ps, const usercmd_t* uscmd, const qboolean interruptOkay)
{
	if ((ps->clientNum < MAX_CLIENTS) // player
		&& ps->groundEntityNum != ENTITYNUM_NONE // on ground
		&& ((interruptOkay
			&& !in_camera
			&& !PM_SaberInMassiveBounce(ps->torsoAnim)
			&& !PM_SaberInBashedAnim(ps->torsoAnim)
			&& !PM_InKataAnim(ps->torsoAnim)
			&& (PM_BlockAnim(ps->torsoAnim)
				|| PM_BlockDualAnim(ps->torsoAnim)
				|| PM_BlockStaffAnim(ps->torsoAnim)
				|| PM_MeleeblockAnim(ps->torsoAnim)))
			|| (!ps->weaponTime
				&& !ps->legsTimer
				&& !ps->torsoTimer))
		&& !(uscmd->buttons & (BUTTON_ALT_ATTACK | BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN | BUTTON_DASH | BUTTON_FORCEGRIP))
		&& VectorCompare(ps->velocity, vec3_origin))
	{
		return qtrue;
	}
	return qfalse;
}

/*
================
PM_UpdateViewAngles

This can be used as another entry point when only the viewangles
are being updated isntead of a full move
================
*/
extern qboolean in_camera;

void PM_UpdateViewAngles(int saberAnimLevel, playerState_t* ps, const usercmd_t* cmd)
{
	short temp = 0;
	int i = 0;
	vec3_t start = { 0 }, end = { 0 }, tmins = { 0 }, tmaxs = { 0 }, right = { 0 };
	trace_t trace = { 0 };

	saberInfo_t* saber1 = BG_MySaber(ps->clientNum, 0);

	if (ps->pm_type == PM_INTERMISSION || ps->pm_type == PM_SPINTERMISSION)
	{
		return; // no view changes at all
	}

	if (ps->pm_type != PM_SPECTATOR && ps->stats[STAT_HEALTH] <= 0)
	{
		return; // no view changes at all
	}

	//don't do any updating during cutscenes
	if (in_camera && ps->clientNum < MAX_CLIENTS)
	{
		return;
	}

	if (ps->userInt1 & ~USERINT1_KEEP) // (the view lock bits only)
	{
		short angle = 0;
		//have some sort of lock in place
		if (ps->userInt1 & LOCK_UP)
		{
			temp = cmd->angles[PITCH] + ps->delta_angles[PITCH];
			angle = ANGLE2SHORT(ps->viewangles[PITCH]);

			if (temp < angle)
			{
				//cancel out the cmd angles with the delta_angles if the resulting sum
				//is in the banned direction
				ps->delta_angles[PITCH] = angle - cmd->angles[PITCH];
			}
		}

		if (ps->userInt1 & LOCK_DOWN)
		{
			temp = cmd->angles[PITCH] + ps->delta_angles[PITCH];
			angle = ANGLE2SHORT(ps->viewangles[PITCH]);

			if (temp > angle)
			{
				//cancel out the cmd angles with the delta_angles if the resulting sum
				//is in the banned direction
				ps->delta_angles[PITCH] = angle - cmd->angles[PITCH];
			}
		}

		if (ps->userInt1 & LOCK_RIGHT)
		{
			temp = cmd->angles[YAW] + ps->delta_angles[YAW];
			angle = ANGLE2SHORT(ps->viewangles[YAW]);

			if (temp < angle)
			{
				//cancel out the cmd angles with the delta_angles if the resulting sum
				//is in the banned direction
				ps->delta_angles[YAW] = angle - cmd->angles[YAW];
			}
		}

		if (ps->userInt1 & LOCK_LEFT)
		{
			temp = cmd->angles[YAW] + ps->delta_angles[YAW];
			angle = ANGLE2SHORT(ps->viewangles[YAW]);

			if (temp > angle)
			{
				//cancel out the cmd angles with the delta_angles if the resulting sum
				//is in the banned direction
				ps->delta_angles[YAW] = angle - cmd->angles[YAW];
			}
		}
	}

	// circularly clamp the angles with deltas
	const qboolean in_chair = PM_StateInEmplacedChair(ps);
	for (i = 0; i < 3; i++)
	{
		temp = cmd->angles[i] + ps->delta_angles[i];
#ifdef VEH_CONTROL_SCHEME_4
		if (pm_entVeh
			&& pm_entVeh->m_pVehicle
			&& pm_entVeh->m_pVehicle->m_pVehicleInfo
			&& pm_entVeh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER
			&& (cmd->serverTime - pm_entVeh->playerState->hyperSpaceTime) >= HYPERSPACE_TIME)
		{//in a vehicle and not hyperspacing
			if (i == PITCH)
			{
				int pitchClamp = ANGLE2SHORT(AngleNormalize180(pm_entVeh->m_pVehicle->m_vPrevRiderViewAngles[PITCH] + 10.0f));
				// don't let the player look up or down more than 22.5 degrees
				if (temp > pitchClamp)
				{
					ps->delta_angles[i] = pitchClamp - cmd->angles[i];
					temp = pitchClamp;
				}
				else if (temp < -pitchClamp)
				{
					ps->delta_angles[i] = -pitchClamp - cmd->angles[i];
					temp = -pitchClamp;
				}
			}
			if (i == YAW)
			{
				int yawClamp = ANGLE2SHORT(AngleNormalize180(pm_entVeh->m_pVehicle->m_vPrevRiderViewAngles[YAW] + 10.0f));
				// don't let the player look left or right more than 22.5 degrees
				if (temp > yawClamp)
				{
					ps->delta_angles[i] = yawClamp - cmd->angles[i];
					temp = yawClamp;
				}
				else if (temp < -yawClamp)
				{
					ps->delta_angles[i] = -yawClamp - cmd->angles[i];
					temp = -yawClamp;
				}
			}
		}
#else //VEH_CONTROL_SCHEME_4
		if (pm_entVeh && BG_UnrestrainedPitchRoll(ps, pm_entVeh->m_pVehicle))
		{
			//in a fighter
			if (i == ROLL)
			{
				//get roll from vehicle
				ps->viewangles[ROLL] = pm_entVeh->playerState->viewangles[ROLL];
				continue;
			}
		}
#endif // VEH_CONTROL_SCHEME_4
		else
		{
			if (i == PITCH)
			{
				// don't let the player look up or down more than 90 degrees; in an SP emplaced gun chair 35 up and 30
				// down, as SP (bg_pangles.cpp PM_UpdateViewAngles): the chair and he in it pitch with the view
				const short pitch_up = in_chair ? (short)(-35.0f * 65536.0f / 360.0f) : -16000;
				const short pitch_down = in_chair ? (short)(30.0f * 65536.0f / 360.0f) : 16000;
				if (temp > pitch_down)
				{
					ps->delta_angles[i] = pitch_down - cmd->angles[i];
					temp = pitch_down;
				}
				else if (temp < pitch_up)
				{
					ps->delta_angles[i] = pitch_up - cmd->angles[i];
					temp = pitch_up;
				}
			}
		}
		ps->viewangles[i] = SHORT2ANGLE(temp);
	}

	//manual dodge
	if (ps->ManualBlockingFlags & 1 << MBF_MELEEDODGE)
	{
		//check leaning
		if (G_OkayToLean(ps, &pm->cmd, qtrue) && (cmd->rightmove || cmd->forwardmove)) //pushing a direction
		{
			int anim = -1;
			if (cmd->rightmove > 0)
			{
				//lean right
				if (cmd->forwardmove > 0)
				{
					//lean forward right
					if (ps->torsoAnim == BOTH_DODGE_HOLD_FR)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_FR;
					}
				}
				else if (cmd->forwardmove < 0)
				{
					//lean backward right
					if (ps->torsoAnim == BOTH_DODGE_HOLD_BR)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_BR;
					}
				}
				else
				{
					//lean right
					if (ps->torsoAnim == BOTH_DODGE_HOLD_R)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_R;
					}
				}
			}
			else if (cmd->rightmove < 0)
			{
				//lean left
				if (cmd->forwardmove > 0)
				{
					//lean forward left
					if (ps->torsoAnim == BOTH_DODGE_HOLD_FL)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_FL;
					}
				}
				else if (cmd->forwardmove < 0)
				{
					//lean backward left
					if (ps->torsoAnim == BOTH_DODGE_HOLD_BL)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_BL;
					}
				}
				else
				{
					//lean left
					if (ps->torsoAnim == BOTH_DODGE_HOLD_L)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_L;
					}
				}
			}
			else
			{
				//not pressing either side
				if (cmd->forwardmove > 0)
				{
					//lean forward
					if (PM_DodgeAnim(ps->torsoAnim))
					{
						anim = ps->torsoAnim;
					}
					else if (PM_DodgeLeanFirst(ps, cmd))
					{
						anim = BOTH_DODGE_FL;
					}
					else
					{
						anim = BOTH_DODGE_FR;
					}
				}
				else if (cmd->forwardmove < 0)
				{
					//lean backward
					if (PM_DodgeAnim(ps->torsoAnim))
					{
						anim = ps->torsoAnim;
					}
					else if (PM_DodgeLeanFirst(ps, cmd))
					{
						anim = BOTH_DODGE_B;
					}
					else
					{
						anim = BOTH_DODGE_B;
					}
				}
			}
			if (anim != -1)
			{
				int extraHoldTime = 0;
				if (PM_DodgeAnim(ps->torsoAnim) && !PM_DodgeHoldAnim(ps->torsoAnim))
				{
					//already in a dodge
					//use the hold pose, don't start it all over again
					anim = BOTH_DODGE_HOLD_FL + (anim - BOTH_DODGE_FL);
					extraHoldTime = 300;
				}
				if (anim == ps->torsoAnim)
				{
					if (ps->torsoTimer < 200)
					{
						ps->torsoTimer = 200;
					}
				}
				else
				{
					PM_SetAnim(SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				if (extraHoldTime && ps->torsoTimer < extraHoldTime)
				{
					ps->torsoTimer += extraHoldTime;
				}
				if (ps->groundEntityNum != ENTITYNUM_NONE && !pm->cmd.upmove)
				{
					PM_SetAnim(SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					ps->legsTimer = ps->torsoTimer;
				}
				else
				{
					PM_SetAnim(SETANIM_LEGS, anim, SETANIM_FLAG_NORMAL);
				}
				ps->weaponTime = ps->torsoTimer;
				ps->leanStopDebounceTime = ceil((float)ps->torsoTimer / 50.0f); //20;
			}
		}
		else if (!ps->zoomMode && cmd->rightmove != 0 && !cmd->forwardmove && cmd->upmove <= 0)
		{
			//Only lean if holding use button, strafing and not moving forward or back and not jumping
			int leanofs = 0;
			vec3_t viewangles = { 0 };

			if (cmd->rightmove > 0)
			{
				if (ps->leanofs <= 28)
				{
					leanofs = ps->leanofs + 4;
				}
				else
				{
					leanofs = 32;
				}
			}
			else
			{
				if (ps->leanofs >= -28)
				{
					leanofs = ps->leanofs - 4;
				}
				else
				{
					leanofs = -32;
				}
			}

			VectorCopy(ps->origin, start);
			start[2] += ps->viewheight;
			VectorCopy(ps->viewangles, viewangles);
			viewangles[ROLL] = 0;
			AngleVectors(ps->viewangles, NULL, right, NULL);
			VectorNormalize(right);
			right[2] = leanofs < 0 ? 0.25 : -0.25;
			VectorMA(start, leanofs, right, end);
			VectorSet(tmins, -8, -8, -4);
			VectorSet(tmaxs, 8, 8, 4);
			pm->trace(&trace, start, tmins, tmaxs, end, ps->clientNum, MASK_PLAYERSOLID);

			ps->leanofs = floor((float)leanofs * trace.fraction);

			ps->leanStopDebounceTime = 20;
		}
		else
		{
			if (cmd->forwardmove || cmd->upmove > 0)
			{
				if (ps->legsAnim == LEGS_LEAN_RIGHT1 ||
					ps->legsAnim == LEGS_LEAN_LEFT1)
				{
					ps->legsTimer = 0; //Force it to stop the anim
				}

				if (ps->leanofs > 0)
				{
					ps->leanofs -= 4;
					if (ps->leanofs < 0)
					{
						ps->leanofs = 0;
					}
				}
				else if (ps->leanofs < 0)
				{
					ps->leanofs += 4;
					if (ps->leanofs > 0)
					{
						ps->leanofs = 0;
					}
				}
			}
		}
	}
	else //BUTTON_USE
	{
		if (ps->leanofs > 0)
		{
			ps->leanofs -= 4;
			if (ps->leanofs < 0)
			{
				ps->leanofs = 0;
			}
		}
		else if (ps->leanofs < 0)
		{
			ps->leanofs += 4;
			if (ps->leanofs > 0)
			{
				ps->leanofs = 0;
			}
		}
	}

	//standing block
	if (ps->weapon == WP_SABER
		&& !BG_SabersOff(ps)
		&& !ps->saberInFlight
		&& !PM_KickMove(ps->saberMove)
		&& cmd->forwardmove >= 0
		&& !PM_WalkingOrRunningAnim(ps->legsAnim)
		&& !PM_WalkingOrRunningAnim(ps->torsoAnim)
		&& !(ps->pm_flags & PMF_DUCKED)
		&& ps->fd.blockPoints > BLOCKPOINTS_FAIL
		&& ps->fd.forcePower > BLOCKPOINTS_FAIL
		&& ps->fd.forcePowersKnown & 1 << FP_SABER_DEFENSE)
	{
		if (cmd->buttons & BUTTON_BLOCK && !(cmd->buttons & BUTTON_USE) && !(cmd->buttons & BUTTON_WALKING))
		{
			//check leaning
			int anim = -1;

			if (G_OkayToDoStandingBlock(ps, &pm->cmd, qtrue)) //pushing a direction
			{
				//third person lean
				if (cmd->upmove <= 0)
				{
					if (cmd->rightmove > 0)
					{
						//lean right
						if (saberAnimLevel == SS_DUAL)
						{
							if (ps->torsoAnim == BOTH_BLOCK_HOLD_R_DUAL)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = BOTH_BLOCK_R_DUAL;
							}
						}
						else if (saberAnimLevel == SS_STAFF)
						{
							if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND
								|| saber1->type == SABER_SINGLE_ASBACKHAND)) //saber backhand
							{
								if (ps->torsoAnim == BOTH_BLOCK_HOLD_L_STAFF)
								{
									anim = ps->torsoAnim;
								}
								else
								{
									anim = BOTH_BLOCK_L_STAFF;
								}
							}
							else
							{
								if (ps->torsoAnim == BOTH_BLOCK_HOLD_R_STAFF)
								{
									anim = ps->torsoAnim;
								}
								else
								{
									anim = BOTH_BLOCK_R_STAFF;
								}
							}
						}
						else
						{
							if (ps->torsoAnim == BOTH_BLOCK_HOLD_R)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = BOTH_BLOCK_R;
							}
						}
					}
					else if (cmd->rightmove < 0)
					{
						//lean left
						if (saberAnimLevel == SS_DUAL)
						{
							if (ps->torsoAnim == BOTH_BLOCK_HOLD_L_DUAL)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = BOTH_BLOCK_L_DUAL;
							}
						}
						else if (saberAnimLevel == SS_STAFF)
						{
							if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND
								|| saber1->type == SABER_SINGLE_ASBACKHAND)) //saber backhand
							{
								if (ps->torsoAnim == BOTH_BLOCK_HOLD_R_STAFF)
								{
									anim = ps->torsoAnim;
								}
								else
								{
									anim = BOTH_BLOCK_R_STAFF;
								}
							}
							else
							{
								if (ps->torsoAnim == BOTH_BLOCK_HOLD_L_STAFF)
								{
									anim = ps->torsoAnim;
								}
								else
								{
									anim = BOTH_BLOCK_L_STAFF;
								}
							}
						}
						else
						{
							if (ps->torsoAnim == BOTH_BLOCK_HOLD_L)
							{
								anim = pm->ps->torsoAnim;
							}
							else
							{
								anim = BOTH_BLOCK_L;
							}
						}
					}
				}
				else if (!cmd->forwardmove && !cmd->rightmove && cmd->buttons & BUTTON_ATTACK)
				{
					ps->saberBlocked = BLOCKED_TOP;
				}
				if (anim != -1)
				{
					int extraHoldTime = 0;

					if (saberAnimLevel == SS_DUAL)
					{
						if (PM_BlockDualAnim(ps->torsoAnim) && !PM_BlockHoldDualAnim(ps->torsoAnim))
						{
							//already in a dodge
							//use the hold pose, don't start it all over again
							anim = BOTH_BLOCK_HOLD_L_DUAL + (anim - BOTH_BLOCK_L_DUAL);
							extraHoldTime = 100;
						}
					}
					else if (saberAnimLevel == SS_STAFF)
					{
						if (PM_BlockStaffAnim(ps->torsoAnim) && !PM_BlockHoldStaffAnim(ps->torsoAnim))
						{
							//already in a dodge
							//use the hold pose, don't start it all over again
							anim = BOTH_BLOCK_HOLD_L_STAFF + (anim - BOTH_BLOCK_L_STAFF);
							extraHoldTime = 100;
						}
					}
					else
					{
						if (PM_BlockAnim(ps->torsoAnim) && !PM_BlockHoldAnim(ps->torsoAnim))
						{
							//already in a dodge
							//use the hold pose, don't start it all over again
							anim = BOTH_BLOCK_HOLD_L + (anim - BOTH_BLOCK_L);
							extraHoldTime = 100;
						}
					}
					if (anim == ps->torsoAnim)
					{
						if (ps->torsoTimer < 100)
						{
							ps->torsoTimer = 100;
						}
					}
					else
					{
						PM_SetAnim(SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					if (extraHoldTime && ps->torsoTimer < extraHoldTime)
					{
						ps->torsoTimer += extraHoldTime;
					}
					if (ps->groundEntityNum != ENTITYNUM_NONE && !pm->cmd.upmove)
					{
						PM_SetAnim(SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						ps->legsTimer = ps->torsoTimer;
					}
					else
					{
						PM_SetAnim(SETANIM_LEGS, anim, SETANIM_FLAG_NORMAL);
					}
					ps->weaponTime = ps->torsoTimer;
					ps->leanStopDebounceTime = ceil((float)ps->torsoTimer / 50.0f); //20;
				}
			}
			else if (!ps->zoomMode && cmd->rightmove != 0 && !cmd->forwardmove && cmd->upmove <= 0)
			{
				//Only lean if holding use button, strafing and not moving forward or back and not jumping
				int leanofs = 0;
				vec3_t viewangles = { 0 };

				if (cmd->rightmove > 0)
				{
					if (ps->leanofs <= 28)
					{
						leanofs = ps->leanofs + 4;
					}
					else
					{
						leanofs = 32;
					}
				}
				else
				{
					if (ps->leanofs >= -28)
					{
						leanofs = ps->leanofs - 4;
					}
					else
					{
						leanofs = -32;
					}
				}

				VectorCopy(ps->origin, start);
				start[2] += ps->viewheight;
				VectorCopy(ps->viewangles, viewangles);
				viewangles[ROLL] = 0;
				AngleVectors(ps->viewangles, NULL, right, NULL);
				VectorNormalize(right);
				right[2] = leanofs < 0 ? 0.25 : -0.25;
				VectorMA(start, leanofs, right, end);
				VectorSet(tmins, -8, -8, -4);
				VectorSet(tmaxs, 8, 8, 4);
				pm->trace(&trace, start, tmins, tmaxs, end, ps->clientNum, MASK_PLAYERSOLID);

				ps->leanofs = floor((float)leanofs * trace.fraction);

				ps->leanStopDebounceTime = 20;
			}
			else
			{
				if (cmd->forwardmove || cmd->upmove > 0)
				{
					if (ps->legsAnim == LEGS_LEAN_RIGHT1 ||
						ps->legsAnim == LEGS_LEAN_LEFT1)
					{
						ps->legsTimer = 0; //Force it to stop the anim
					}

					if (ps->leanofs > 0)
					{
						ps->leanofs -= 4;
						if (ps->leanofs < 0)
						{
							ps->leanofs = 0;
						}
					}
					else if (ps->leanofs < 0)
					{
						ps->leanofs += 4;
						if (ps->leanofs > 0)
						{
							ps->leanofs = 0;
						}
					}
				}
			}
		}
		else //BUTTON_USE
		{
			if (ps->leanofs > 0)
			{
				ps->leanofs -= 4;
				if (ps->leanofs < 0)
				{
					ps->leanofs = 0;
				}
			}
			else if (ps->leanofs < 0)
			{
				ps->leanofs += 4;
				if (ps->leanofs > 0)
				{
					ps->leanofs = 0;
				}
			}
		}
	}

	if (ps->leanStopDebounceTime)
	{
		ps->leanStopDebounceTime -= 1;
		pm->cmd.rightmove = 0;
		pm->cmd.buttons &= ~BUTTON_USE;
		pm->cmd.buttons &= ~BUTTON_BLOCK;
	}
}

//-------------------------------------------
static void PM_AdjustAttackStates(pmove_t* pmove)
//-------------------------------------------
{
	int amount = 0;

	if (pm_entSelf->s.NPC_class != CLASS_VEHICLE
		&& pmove->ps->m_iVehicleNum)
	{
		//riding a vehicle
		const bgEntity_t* veh = pm_entVeh;
		if (veh &&
			(veh->m_pVehicle && (veh->m_pVehicle->m_pVehicleInfo->type == VH_WALKER || veh->m_pVehicle->m_pVehicleInfo->
				type == VH_FIGHTER)))
		{
			//riding a walker/fighter
			//not firing, ever
			pmove->ps->eFlags &= ~(EF_FIRING | EF_ALT_FIRING);
			return;
		}
	}
	// get ammo usage
	if (pmove->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		amount = pmove->ps->ammo[weaponData[pmove->ps->weapon].ammoIndex] - weaponData[pmove->ps->weapon].
			altEnergyPerShot;
	}
	else
	{
		amount = pmove->ps->ammo[weaponData[pmove->ps->weapon].ammoIndex] - weaponData[pmove->ps->weapon].energyPerShot;
	}

	// disruptor alt-fire should toggle the zoom mode, but only bother doing this for the player?
	if (pmove->ps->weapon == WP_DISRUPTOR && pmove->ps->weaponstate == WEAPON_READY)
	{
		if (!(pmove->ps->eFlags & EF_ALT_FIRING) && pmove->cmd.buttons & BUTTON_ALT_ATTACK /*&&
			pmove->cmd.upmove <= 0 && !pmove->cmd.forwardmove && !pmove->cmd.rightmove*/)
		{
			// We just pressed the alt-fire key
			if (!pmove->ps->zoomMode && pmove->ps->pm_type != PM_DEAD)
			{
				// not already zooming, so do it now
				pmove->ps->zoomMode = 1;
				pmove->ps->zoomLocked = qfalse;
				pmove->ps->zoomFov = 80.0f; //cg_fov.value;
				pmove->ps->zoomLockTime = pmove->cmd.serverTime + 50;
				PM_AddEvent(EV_DISRUPTOR_ZOOMSOUND);
			}
			else if (pmove->ps->zoomMode == 1 && pmove->ps->zoomLockTime < pmove->cmd.serverTime)
			{
				//check for == 1 so we can't turn binoculars off with disruptor alt fire
				// already zooming, so must be wanting to turn it off
				pmove->ps->zoomMode = 0;
				pmove->ps->zoomTime = pmove->ps->commandTime;
				pmove->ps->zoomLocked = qfalse;
				PM_AddEvent(EV_DISRUPTOR_ZOOMSOUND);
				pmove->ps->weaponTime = 1000;
			}
		}
		else if (!(pmove->cmd.buttons & BUTTON_ALT_ATTACK) && pmove->ps->zoomLockTime < pmove->cmd.serverTime)
		{
			// Not pressing zoom any more
			if (pmove->ps->zoomMode)
			{
				if (pmove->ps->zoomMode == 1 && !pmove->ps->zoomLocked)
				{
					//approximate what level the client should be zoomed at based on how long zoom was held
					pmove->ps->zoomFov = (pmove->cmd.serverTime + 50 - pmove->ps->zoomLockTime) * 0.035f;
					if (pmove->ps->zoomFov > 50)
					{
						pmove->ps->zoomFov = 50;
					}
					if (pmove->ps->zoomFov < 1)
					{
						pmove->ps->zoomFov = 1;
					}
				}
				// were zooming in, so now lock the zoom
				pmove->ps->zoomLocked = qtrue;
			}
		}
		//This seemed like a good idea, but apparently it confuses people. So disabled for now.
		/*
		else if (!(pmove->ps->eFlags & EF_ALT_FIRING) && (pmove->cmd.buttons & BUTTON_ALT_ATTACK) &&
			(pmove->cmd.upmove > 0 || pmove->cmd.forwardmove || pmove->cmd.rightmove))
		{ //if you try to zoom while moving, just convert it into a primary attack
			pmove->cmd.buttons &= ~BUTTON_ALT_ATTACK;
			pmove->cmd.buttons |= BUTTON_ATTACK;
		}
		*/

		/*
		if (pmove->cmd.upmove > 0 || pmove->cmd.forwardmove || pmove->cmd.rightmove)
		{
			if (pmove->ps->zoomMode == 1 && pmove->ps->zoomLockTime < pmove->cmd.serverTime)
			{ //check for == 1 so we can't turn binoculars off with disruptor alt fire
				pmove->ps->zoomMode = 0;
				pmove->ps->zoomTime = pmove->ps->commandTime;
				pmove->ps->zoomLocked = qfalse;
				PM_AddEvent(EV_DISRUPTOR_ZOOMSOUND);
			}
		}
		*/

		if (pmove->cmd.buttons & BUTTON_ATTACK)
		{
			// If we are zoomed, we should switch the ammo usage to the alt-fire, otherwise, we'll
			//	just use whatever ammo was selected from above
			if (pmove->ps->zoomMode)
			{
				amount = pmove->ps->ammo[weaponData[pmove->ps->weapon].ammoIndex] -
					weaponData[pmove->ps->weapon].altEnergyPerShot;
			}
		}
		else
		{
			// alt-fire button pressing doesn't use any ammo
			amount = 0;
		}
	}
	/*
	else if (pmove->ps->weapon == WP_DISRUPTOR) //still perform certain checks, even if the weapon is not ready
	{
		if (pmove->cmd.upmove > 0 || pmove->cmd.forwardmove || pmove->cmd.rightmove)
		{
			if (pmove->ps->zoomMode == 1 && pmove->ps->zoomLockTime < pmove->cmd.serverTime)
			{ //check for == 1 so we can't turn binoculars off with disruptor alt fire
				pmove->ps->zoomMode = 0;
				pmove->ps->zoomTime = pmove->ps->commandTime;
				pmove->ps->zoomLocked = qfalse;
				PM_AddEvent(EV_DISRUPTOR_ZOOMSOUND);
			}
		}
	}
	*/

	// set the firing flag for continuous beam weapons, saber will fire even if out of ammo
	if (!(pmove->ps->pm_flags & PMF_RESPAWNED) &&
		pmove->ps->pm_type != PM_INTERMISSION &&
		pmove->ps->pm_type != PM_NOCLIP &&
		pmove->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK) &&
		(amount >= 0 || pmove->ps->weapon == WP_SABER))
	{
		if (pmove->cmd.buttons & BUTTON_ALT_ATTACK)
		{
			pmove->ps->eFlags |= EF_ALT_FIRING;
		}
		else
		{
			pmove->ps->eFlags &= ~EF_ALT_FIRING;
		}

		// This flag should always get set, even when alt-firing
		pmove->ps->eFlags |= EF_FIRING;
	}
	else
	{
		// Clear 'em out
		pmove->ps->eFlags &= ~(EF_FIRING | EF_ALT_FIRING);
	}

	// disruptor should convert a main fire to an alt-fire if the gun is currently zoomed
	if (pmove->ps->weapon == WP_DISRUPTOR)
	{
		if (pmove->cmd.buttons & BUTTON_ATTACK && pmove->ps->zoomMode == 1 && pmove->ps->zoomLocked)
		{
			// converting the main fire to an alt-fire
			pmove->cmd.buttons |= BUTTON_ALT_ATTACK;
			pmove->ps->eFlags |= EF_ALT_FIRING;
		}
		else if (pmove->cmd.buttons & BUTTON_ALT_ATTACK && pmove->ps->zoomMode == 1 && pmove->ps->zoomLocked)
		{
			pmove->cmd.buttons &= ~BUTTON_ALT_ATTACK;
			pmove->ps->eFlags &= ~EF_ALT_FIRING;
		}
	}
}

static void PM_CmdForRoll(playerState_t* ps, const int anim, usercmd_t* p_Cmd)
{
	// Check the argument, not the global pm (stale outside Pmove, e.g. when called from ClientThink).
	if (!ps)
	{
		return;
	}
	// (was server only: the client's prediction kept the flag until the next snapshot, and the saber and roll checks
	// that read it predicted the roll as still running)
	if (ps->userInt3 & 1 << FLAG_DODGEROLL)
	{
		//remove the FLAG_DODGEROLL at the end of the rolls
		const float animationpoint = BG_GetLegsAnimPoint(ps, pm_entSelf->localAnimIndex);

		if (animationpoint <= .1)
		{
			ps->userInt3 &= ~(1 << FLAG_DODGEROLL);
		}
	}
	switch (anim)
	{
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
		p_Cmd->forwardmove = 127;
		p_Cmd->rightmove = 0;
		break;
	case BOTH_ROLL_B:
		p_Cmd->forwardmove = -127;
		p_Cmd->rightmove = 0;
		break;
	case BOTH_ROLL_R:
		p_Cmd->forwardmove = 0;
		p_Cmd->rightmove = 127;
		break;
	case BOTH_ROLL_L:
		p_Cmd->forwardmove = 0;
		p_Cmd->rightmove = -127;
		break;
	case BOTH_GETUP_BROLL_R:
		p_Cmd->forwardmove = 0;
		p_Cmd->rightmove = 48;
		break;

	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP_FROLL_R:
		if (ps->legsTimer <= 250)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = 0;
			p_Cmd->rightmove = 64;
		}
		break;

	case BOTH_GETUP_BROLL_L:
		p_Cmd->forwardmove = 0;
		p_Cmd->rightmove = -48;
		break;

	case BOTH_GETUP_FROLL_L:
		if (ps->legsTimer <= 250)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = 0;
			p_Cmd->rightmove = -64;
		}
		break;

	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_BROLL_B:
		if (ps->torsoTimer <= 250)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else if (PM_AnimLength((animNumber_t)ps->legsAnim) - ps->torsoTimer < 350)
		{
			//beginning of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = -64;
			p_Cmd->rightmove = 0;
		}
		break;

	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_B:
		if (ps->torsoTimer <= 100)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else if (PM_AnimLength((animNumber_t)ps->legsAnim) - ps->torsoTimer < 200)
		{
			//beginning of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = -64;
			p_Cmd->rightmove = 0;
		}
		break;

	case BOTH_GETUP_BROLL_F:
		if (ps->torsoTimer <= 550)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else if (PM_AnimLength((animNumber_t)ps->legsAnim) - ps->torsoTimer < 150)
		{
			//beginning of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = 64;
			p_Cmd->rightmove = 0;
		}
		break;
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_F:
		if (ps->torsoTimer <= 100)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = 64;
			p_Cmd->rightmove = 0;
		}
		break;
	case BOTH_LK_DL_ST_T_SB_1_L:
		//kicked backwards
		if (ps->legsTimer < 3050 //at least 10 frames in
			&& ps->legsTimer > 550) //at least 6 frames from end
		{
			//move backwards
			p_Cmd->forwardmove = -64;
			p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		break;
	default:;
	}
	p_Cmd->upmove = 0;
}

qboolean PM_SaberInTransition(int move);

static void BG_AdjustClientSpeed(playerState_t* ps, const usercmd_t* cmd, const int svTime)
{
	saberInfo_t* saber = NULL;
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	if (ps->clientNum >= MAX_CLIENTS)
	{
		const bgEntity_t* bgEnt = pm_entSelf;

		if (bgEnt && bgEnt->s.NPC_class == CLASS_VEHICLE)
		{
			//vehicles manage their own speed
			return;
		}
	}

	//For prediction, always reset speed back to the last known server base speed
	//If we didn't do this, under lag we'd eventually dwindle speed down to 0 even though
	//that would not be the correct predicted value.
	ps->speed = ps->basespeed;

	if (ps->userInt1 & ~USERINT1_KEEP) // (the view lock bits only)
	{
		ps->speed = 0;
	}

	if (ps->forceHandExtend == HANDEXTEND_KNOCKDOWN ||
		ps->forceHandExtend == HANDEXTEND_PRETHROWN ||
		ps->forceHandExtend == HANDEXTEND_POSTTHROWN)
	{
		ps->speed = 0;
	}

	if (cmd->forwardmove < 0 && !(cmd->buttons & BUTTON_WALKING) && pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		//running backwards is slower than running forwards (like SP)
		ps->speed *= 0.75f;
	}
	if (cmd->forwardmove < 0 && cmd->buttons & BUTTON_WALKING && pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		//walking backwards also makes a player move a little slower
		if (is_holding_block_button)
		{
			ps->speed *= 0.75f + 0.2f;
		}
		else
		{
			ps->speed *= 0.70f;
		}
	}

	if (!cmd->forwardmove
		&& cmd->rightmove
		&& !(cmd->buttons & BUTTON_WALKING)
		&& pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		//pure strafe running is slower.
		ps->speed *= 0.75f;
	}

	if (ps->fd.forcePowersActive & 1 << FP_GRIP)
	{
		ps->speed *= 0.4f;
	}

	if (ps->fd.forcePowersActive & 1 << FP_SPEED)
	{
		ps->speed *= 1.7f;
	}
	else if (ps->fd.forceRageRecoveryTime > svTime)
	{
		ps->speed *= 0.75f;
	}

	if (pm->ps->weapon == WP_DISRUPTOR &&
		pm->ps->zoomMode == 1 && pm->ps->zoomLockTime < pm->cmd.serverTime)
	{
		ps->speed *= 0.5f;
	}

	if (ps->fd.forceGripCripple && pm->ps->persistant[PERS_TEAM] != TEAM_SPECTATOR)
	{
		if (ps->fd.forcePowersActive & 1 << FP_SPEED)
			ps->speed *= 0.8f;
		else
			ps->speed *= 0.2f;
	}

	if ((pm->ps->stats[STAT_HEALTH] <= 25 && pm->ps->stats[STAT_MAX_HEALTH] >= 100) ||
		(pm->ps->stats[STAT_HEALTH] <= (pm->ps->stats[STAT_MAX_HEALTH] / 3) && pm->ps->stats[STAT_MAX_HEALTH] < 100))
	{
		//move slower when low on health
		ps->speed *= 0.85f;
	}
	else if ((pm->ps->stats[STAT_HEALTH] <= 40 && pm->ps->stats[STAT_MAX_HEALTH] >= 100) ||
		(pm->ps->stats[STAT_HEALTH] <= (pm->ps->stats[STAT_MAX_HEALTH] / 2) && pm->ps->stats[STAT_MAX_HEALTH] < 100))
	{
		//move slower when low on health
		ps->speed *= 0.90f;
	}
	else if (PM_SaberInAttack(ps->saberMove) && cmd->forwardmove < 0)
	{
		//if running backwards while attacking, don't run as fast.
		switch (ps->fd.saberAnimLevel)
		{
		case SS_TAVION:
		case SS_FAST:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
			ps->speed *= 0.85f;
			break;
		case SS_MEDIUM:
		case SS_DUAL:
		case SS_STAFF:
			ps->speed *= 0.70f;
			break;
		case SS_DESANN:
		case SS_STRONG:
			ps->speed *= 0.55f;
			break;
		default:
			break;
		}
	}
	else if (PM_SpinningSaberAnim(ps->legsAnim))
	{
		ps->speed *= 0.5f;
	}
	else if (ps->weapon == WP_SABER && PM_SaberInAttack(ps->saberMove))
	{
		//if attacking with saber while running, drop your speed
		switch (ps->fd.saberAnimLevel)
		{
		case SS_TAVION:
		case SS_FAST:
			ps->speed *= 0.80f;
			break;
		case SS_MEDIUM:
		case SS_DUAL:
		case SS_STAFF:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
			ps->speed *= 0.85f;
			break;
		case SS_DESANN:
		case SS_STRONG:
			ps->speed *= 0.75f;
			break;
		default:
			break;
		}
	}
	else if (ps->weapon == WP_SABER && ps->fd.saberAnimLevel == FORCE_LEVEL_3 &&
		PM_SaberInTransition(ps->saberMove))
	{
		//Now, we want to even slow down in transitions for level 3 (since it has chains and stuff)
		if (cmd->forwardmove < 0)
		{
			ps->speed *= 0.4f;
		}
		else
		{
			ps->speed *= 0.6f;
		}
	}

#ifdef _GAME
	if (!(dmflags.integer & DF_JK2ROLL))
#else
	if (!(cgs.dmflags & DF_JK2ROLL))
#endif
	{
		if (BG_InRoll(ps, ps->legsAnim) && ps->speed > 50)
		{
			//can't roll unless you're able to move normally
#ifdef _GAME
			if (ps->legsAnim == BOTH_ROLL_B)
			{
				//backwards roll is pretty fast, should also be slower
				if (m_nerf.integer & 1 << EOC_ROLL)
				{
					if (ps->legsTimer > 800)
					{
						ps->speed = ps->legsTimer / 2.5;
					}
					else
					{
						ps->speed = ps->legsTimer / 6.0;
					}
				}
				else
				{
					ps->speed = ps->legsTimer / 4.5; // slow up the roll?
				}
			}
			else
			{
				if (m_nerf.integer & 1 << EOC_ROLL)
				{
					if (ps->legsTimer > 800)
					{
						ps->speed = ps->legsTimer / 1.5;
					}
					else
					{
						ps->speed = ps->legsTimer / 5.0;
					}
				}
				else
				{
					ps->speed = ps->legsTimer / 2.0; // slow up the roll?
				}
			}
#else
			if (ps->legsAnim == BOTH_ROLL_B)
			{
				//backwards roll is pretty fast, should also be slower
				if (cgs.m_nerf & 1 << EOC_ROLL)
				{
					if (ps->legsTimer > 800)
					{
						ps->speed = ps->legsTimer / 2.5;
					}
					else
					{
						ps->speed = ps->legsTimer / 6.0; //450;
					}
				}
				else
				{
					ps->speed = ps->legsTimer / 4.5; // slow up the roll?
				}
			}
			else
			{
				if (cgs.m_nerf & 1 << EOC_ROLL)
				{
					if (ps->legsTimer > 800)
					{
						ps->speed = ps->legsTimer / 1.5; //450;
					}
					else
					{
						ps->speed = ps->legsTimer / 5.0; //450;
					}
				}
				else
				{
					ps->speed = ps->legsTimer / 2.0; //450; // slow up the roll?
				}
			}
#endif
			if (ps->speed > 600)
			{
				ps->speed = 600;
			}
			//Automatically slow down as the roll ends.
		}
	}

	saber = BG_MySaber(ps->clientNum, 0);

	if (saber && saber->moveSpeedScale != 1.0f)
	{
		ps->speed *= saber->moveSpeedScale;
	}
	saber = BG_MySaber(ps->clientNum, 1);

	if (saber && saber->moveSpeedScale != 1.0f)
	{
		ps->speed *= saber->moveSpeedScale;
	}
}

static qboolean BG_InRollAnim(const entityState_t* cent)
{
	switch (cent->legsAnim)
	{
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_InKnockDown(const int anim)
{
	switch (anim)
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
		return qtrue;
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean BG_InRollES(entityState_t* ps, const int anim)
{
	switch (anim)
	{
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

void BG_IK_MoveArm(void* ghoul2, const int lHandBolt, const int time, const entityState_t* ent, const int basePose,
	vec3_t desiredPos, qboolean* ikInProgress, vec3_t origin, vec3_t angles, vec3_t scale, const int blendTime, const qboolean forceHalt)
{
	mdxaBone_t l_hand_matrix = { 0 };

	if (!ghoul2)
	{
		return;
	}

	assert(bgHumanoidAnimations[basePose].firstFrame > 0);

	if (!*ikInProgress && !forceHalt)
	{
		const int basepose_anim = basePose;
		sharedSetBoneIKStateParams_t ikP = { 0 };

		//restrict the shoulder joint
		//VectorSet(ikP.pcjMins,-50.0f,-80.0f,-15.0f);
		//VectorSet(ikP.pcjMaxs,15.0f,40.0f,15.0f);

		//for now, leaving it unrestricted, but restricting elbow joint.
		//This lets us break the arm however we want in order to fling people
		//in throws, and doesn't look bad.
		VectorSet(ikP.pcjMins, 0, 0, 0);
		VectorSet(ikP.pcjMaxs, 0, 0, 0);

		//give the info on our entity.
		ikP.blendTime = blendTime;
		VectorCopy(origin, ikP.origin);
		VectorCopy(angles, ikP.angles);
		ikP.angles[PITCH] = 0;
		ikP.pcjOverrides = 0;
		ikP.radius = 10.0f;
		VectorCopy(scale, ikP.scale);

		//base pose frames for the limb
		ikP.startFrame = bgHumanoidAnimations[basepose_anim].firstFrame + bgHumanoidAnimations[basepose_anim].numFrames;
		ikP.endFrame = bgHumanoidAnimations[basepose_anim].firstFrame + bgHumanoidAnimations[basepose_anim].numFrames;

		ikP.forceAnimOnBone = qfalse; //let it use existing anim if it's the same as this one.

		//we want to call with a null bone name first. This will init all of the
		//ik system stuff on the g2 instance, because we need ragdoll effectors
		//in order for our pcj's to know how to angle properly.
		if (!trap->G2API_SetBoneIKState(ghoul2, time, NULL, IKS_DYNAMIC, &ikP))
		{
			assert(!"Failed to init IK system for g2 instance!");
		}

		//Now, create our IK bone state.
		if (trap->G2API_SetBoneIKState(ghoul2, time, "lhumerus", IKS_DYNAMIC, &ikP))
		{
			//restrict the elbow joint
			VectorSet(ikP.pcjMins, -90.0f, -20.0f, -20.0f);
			VectorSet(ikP.pcjMaxs, 30.0f, 20.0f, -20.0f);

			if (trap->G2API_SetBoneIKState(ghoul2, time, "lradius", IKS_DYNAMIC, &ikP))
			{
				//everything went alright.
				*ikInProgress = qtrue;
			}
		}
	}

	if (*ikInProgress && !forceHalt)
	{
		vec3_t torg = { 0 };
		vec3_t lHand = { 0 };
		//actively update our ik state.
		sharedIKMoveParams_t ikM = { 0 };
		sharedRagDollUpdateParams_t tuParms = { 0 };
		vec3_t tAngles = { 0 };

		//set the argument struct up
		VectorCopy(desiredPos, ikM.desiredOrigin); //we want the bone to move here.. if possible

		VectorCopy(angles, tAngles);
		tAngles[PITCH] = tAngles[ROLL] = 0;

		trap->G2API_GetBoltMatrix(ghoul2, 0, lHandBolt, &l_hand_matrix, tAngles, origin, time, 0, scale);

		//Get the point position from the matrix.
		lHand[0] = l_hand_matrix.matrix[0][3];
		lHand[1] = l_hand_matrix.matrix[1][3];
		lHand[2] = l_hand_matrix.matrix[2][3];

		VectorSubtract(lHand, desiredPos, torg);
		const float distToDest = VectorLength(torg);

		//closer we are, more we want to keep updated.
		//if we're far away we don't want to be too fast or we'll start twitching all over.
		if (distToDest < 2)
		{
			//however if we're this close we want very precise movement
			ikM.movementSpeed = 0.4f;
		}
		else if (distToDest < 16)
		{
			ikM.movementSpeed = 0.9f; //8.0f;
		}
		else if (distToDest < 32)
		{
			ikM.movementSpeed = 0.8f; //4.0f;
		}
		else if (distToDest < 64)
		{
			ikM.movementSpeed = 0.7f; //2.0f;
		}
		else
		{
			ikM.movementSpeed = 0.6f;
		}
		VectorCopy(origin, ikM.origin); //our position in the world.

		ikM.boneName[0] = 0;
		if (trap->G2API_IKMove(ghoul2, time, &ikM))
		{
			//now do the standard model animate stuff with ragdoll update params.
			VectorCopy(angles, tuParms.angles);
			tuParms.angles[PITCH] = 0;

			VectorCopy(origin, tuParms.position);
			VectorCopy(scale, tuParms.scale);

			tuParms.me = ent->number;
			VectorClear(tuParms.velocity);

			trap->G2API_AnimateG2Models(ghoul2, time, &tuParms);
		}
		else
		{
			*ikInProgress = qfalse;
		}
	}
	else if (*ikInProgress)
	{
		//kill it
		float cFrame = 0.0f, animSpeed = 0.0f;
		int sFrame = 0, eFrame = 0, flags = 0;

		trap->G2API_SetBoneIKState(ghoul2, time, "lhumerus", IKS_NONE, NULL);
		trap->G2API_SetBoneIKState(ghoul2, time, "lradius", IKS_NONE, NULL);

		//then reset the angles/anims on these PCJs
		trap->G2API_SetBoneAngles(ghoul2, 0, "lhumerus", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, NULL, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "lradius", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, NULL, 0, time);

		//Get the anim/frames that the pelvis is on exactly, and match the left arm back up with them again.
		trap->G2API_GetBoneAnim(ghoul2, "pelvis", time, &cFrame, &sFrame, &eFrame, &flags, &animSpeed, 0, 0);
		trap->G2API_SetBoneAnim(ghoul2, 0, "lhumerus", sFrame, eFrame, flags, animSpeed, time, sFrame, 300);
		trap->G2API_SetBoneAnim(ghoul2, 0, "lradius", sFrame, eFrame, flags, animSpeed, time, sFrame, 300);

		//And finally, get rid of all the ik state effector data by calling with null bone name (similar to how we init it).
		trap->G2API_SetBoneIKState(ghoul2, time, NULL, IKS_NONE, NULL);

		*ikInProgress = qfalse;
	}
}

//used to make sure NPCs with weird bone structures get they skeletons used correctly
static qboolean BG_ClassHasBadBones(const int NPC_class)
{
	switch (NPC_class)
	{
	case CLASS_WAMPA:
	case CLASS_ROCKETTROOPER:
	case CLASS_SABER_DROID:
	case CLASS_HAZARD_TROOPER:
	case CLASS_ASSASSIN_DROID:
	case CLASS_RANCOR:
		return qtrue;
	default:;
	}
	return qfalse;
}

//used to set the proper orientations for the funky NPC class bone structures.
static void BG_BoneOrientationsForClass(const int NPC_class, const char* boneName, int* oUp, int* oRt, int* oFwd)
{
	//defaults
	*oUp = POSITIVE_X;
	*oRt = NEGATIVE_Y;
	*oFwd = NEGATIVE_Z;
	//switch off class
	switch (NPC_class)
	{
	case CLASS_RANCOR:
		if (Q_stricmp("pelvis", boneName) == 0
			|| Q_stricmp("lower_lumbar", boneName) == 0
			|| Q_stricmp("upper_lumbar", boneName) == 0)
		{
			//only these 3 bones on them are wrong
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	case CLASS_ROCKETTROOPER:
	case CLASS_HAZARD_TROOPER:
		if (Q_stricmp("pelvis", boneName) == 0)
		{
			//child of root
			//actual, when differences with root are accounted for:
			*oUp = POSITIVE_Z;
			*oRt = NEGATIVE_X;
			*oFwd = NEGATIVE_Y;
		}
		else
		{
			//all the rest are the same, children of root (not pelvis)
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	case CLASS_SABER_DROID:
		if (Q_stricmp("pelvis", boneName) == 0
			|| Q_stricmp("thoracic", boneName) == 0)
		{
			*oUp = NEGATIVE_X;
			*oRt = NEGATIVE_Z;
			*oFwd = NEGATIVE_Y;
		}
		else
		{
			*oUp = NEGATIVE_X; //POSITIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	case CLASS_WAMPA:
		if (Q_stricmp("pelvis", boneName) == 0)
		{
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = NEGATIVE_Z;
		}
		else
		{
			//kinda worked
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	case CLASS_ASSASSIN_DROID:
		if (Q_stricmp("pelvis", boneName) == 0
			|| Q_stricmp("lower_lumbar", boneName) == 0
			|| Q_stricmp("upper_lumbar", boneName) == 0)
		{
			//only these 3 bones on them are wrong
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	default:;
	}
}

//Adjust the head/neck desired angles
static void BG_UpdateLookAngles(const int lookingDebounceTime, vec3_t lastHeadAngles, const int time, vec3_t lookAngles,
	const float lookSpeed,
	const float minPitch, const float maxPitch, const float minYaw, const float maxYaw,
	const float minRoll, const float maxRoll)
{
	if (lookingDebounceTime > time)
	{
		static int ang;
		static vec3_t lookAnglesDiff;
		static vec3_t oldLookAngles;
		//clamp so don't get "Exorcist" effect
		if (lookAngles[PITCH] > maxPitch)
		{
			lookAngles[PITCH] = maxPitch;
		}
		else if (lookAngles[PITCH] < minPitch)
		{
			lookAngles[PITCH] = minPitch;
		}
		if (lookAngles[YAW] > maxYaw)
		{
			lookAngles[YAW] = maxYaw;
		}
		else if (lookAngles[YAW] < minYaw)
		{
			lookAngles[YAW] = minYaw;
		}
		if (lookAngles[ROLL] > maxRoll)
		{
			lookAngles[ROLL] = maxRoll;
		}
		else if (lookAngles[ROLL] < minRoll)
		{
			lookAngles[ROLL] = minRoll;
		}

		//slowly lerp to this new value
		//Remember last headAngles
		VectorCopy(lastHeadAngles, oldLookAngles);
		VectorSubtract(lookAngles, oldLookAngles, lookAnglesDiff);

		for (ang = 0; ang < 3; ang++)
		{
			lookAnglesDiff[ang] = AngleNormalize180(lookAnglesDiff[ang]);
		}

		if (VectorLengthSquared(lookAnglesDiff))
		{
			static const float fFrameInter = 0.1f;
			lookAngles[PITCH] = AngleNormalize180(
				oldLookAngles[PITCH] + lookAnglesDiff[PITCH] * fFrameInter * lookSpeed);
			lookAngles[YAW] = AngleNormalize180(oldLookAngles[YAW] + lookAnglesDiff[YAW] * fFrameInter * lookSpeed);
			lookAngles[ROLL] =
				AngleNormalize180(oldLookAngles[ROLL] + lookAnglesDiff[ROLL] * fFrameInter * lookSpeed);
		}
	}
	//Remember current lookAngles next time
	VectorCopy(lookAngles, lastHeadAngles);
}

//for setting visual look (headturn) angles
static void BG_G2ClientNeckAngles(void* ghoul2, const int time, const vec3_t lookAngles, vec3_t headAngles,
	vec3_t neckAngles,
	vec3_t thoracicAngles, vec3_t headClampMinAngles, vec3_t headClampMaxAngles,
	const entityState_t* cent, const int skelClass)
{
	vec3_t lA = { 0 };

	if (skelClass == CLASS_HAZARD_TROOPER)
	{
		//don't use upper bones
		return;
	}

	VectorCopy(lookAngles, lA);
	//clamp the headangles (which should now be relative to the cervical (neck) angles
	if (lA[PITCH] < headClampMinAngles[PITCH])
	{
		lA[PITCH] = headClampMinAngles[PITCH];
	}
	else if (lA[PITCH] > headClampMaxAngles[PITCH])
	{
		lA[PITCH] = headClampMaxAngles[PITCH];
	}

	if (lA[YAW] < headClampMinAngles[YAW])
	{
		lA[YAW] = headClampMinAngles[YAW];
	}
	else if (lA[YAW] > headClampMaxAngles[YAW])
	{
		lA[YAW] = headClampMaxAngles[YAW];
	}

	if (lA[ROLL] < headClampMinAngles[ROLL])
	{
		lA[ROLL] = headClampMinAngles[ROLL];
	}
	else if (lA[ROLL] > headClampMaxAngles[ROLL])
	{
		lA[ROLL] = headClampMaxAngles[ROLL];
	}

	if (skelClass == CLASS_ASSASSIN_DROID)
	{
		//each bone has only 1 axis of rotation!
		//thoracic only pitches, split with cervical
		if (thoracicAngles[PITCH])
		{
			//already been set above, blend them
			thoracicAngles[PITCH] = (thoracicAngles[PITCH] + lA[PITCH] * 0.5f) * 0.5f;
		}
		else
		{
			thoracicAngles[PITCH] = lA[PITCH] * 0.5f;
		}
		thoracicAngles[YAW] = thoracicAngles[ROLL] = 0.0f;
		//cervical only pitches, split with thoracis
		neckAngles[PITCH] = lA[PITCH] * 0.5f;
		neckAngles[YAW] = 0.0f;
		neckAngles[ROLL] = 0.0f;
		//cranium only yaws
		headAngles[PITCH] = 0.0f;
		headAngles[YAW] = lA[YAW];
		headAngles[ROLL] = 0.0f;
		//no bones roll
	}
	else if (skelClass == CLASS_SABER_DROID)
	{
		//each bone has only 1 axis of rotation!
		//no thoracic
		VectorClear(thoracicAngles);
		//cervical only yaws
		neckAngles[PITCH] = 0.0f;
		neckAngles[YAW] = lA[YAW];
		neckAngles[ROLL] = 0.0f;
		//cranium only pitches
		headAngles[PITCH] = lA[PITCH];
		headAngles[YAW] = 0.0f;
		headAngles[ROLL] = 0.0f;
		//none of the bones roll
	}
	else
	{
		//normal humaniod
		if (PM_InLedgeMove(cent->legsAnim))
		{
			//lock arm parent bone to animation
			thoracicAngles[PITCH] = 0;
		}
		else if (thoracicAngles[PITCH])
		{
			//already been set above, blend them
			thoracicAngles[PITCH] = (thoracicAngles[PITCH] + lA[PITCH] * 0.4) * 0.5f;
		}
		else
		{
			thoracicAngles[PITCH] = lA[PITCH] * 0.4;
		}
		if (thoracicAngles[YAW])
		{
			//already been set above, blend them
			thoracicAngles[YAW] = (thoracicAngles[YAW] + lA[YAW] * 0.1) * 0.5f;
		}
		else
		{
			thoracicAngles[YAW] = lA[YAW] * 0.1;
		}
		if (thoracicAngles[ROLL])
		{
			//already been set above, blend them
			thoracicAngles[ROLL] = (thoracicAngles[ROLL] + lA[ROLL] * 0.1) * 0.5f;
		}
		else
		{
			thoracicAngles[ROLL] = lA[ROLL] * 0.1;
		}

		if (PM_InLedgeMove(cent->legsAnim))
		{
			//lock the neckAngles to prevent the head from acting weird
			VectorClear(neckAngles);
			VectorClear(headAngles);
		}
		else
		{
			neckAngles[PITCH] = lA[PITCH] * 0.2f;
			neckAngles[YAW] = lA[YAW] * 0.3f;
			neckAngles[ROLL] = lA[ROLL] * 0.3f;

			headAngles[PITCH] = lA[PITCH] * 0.4;
			headAngles[YAW] = lA[YAW] * 0.6;
			headAngles[ROLL] = lA[ROLL] * 0.6;
		}
	}

	if (BG_ClassHasBadBones(skelClass))
	{
		int oUp = 0, oRt = 0, oFwd = 0;
		if (skelClass != CLASS_RANCOR)
		{
			//Rancor doesn't use cranium and cervical
			BG_BoneOrientationsForClass(skelClass, "cranium", &oUp, &oRt, &oFwd);
			trap->G2API_SetBoneAngles(ghoul2, 0, "cranium", headAngles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, 0, 0,
				time);
			BG_BoneOrientationsForClass(skelClass, "cervical", &oUp, &oRt, &oFwd);
			trap->G2API_SetBoneAngles(ghoul2, 0, "cervical", neckAngles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, 0, 0,
				time);
		}
		if (skelClass != CLASS_SABER_DROID)
		{
			//saber droid doesn't use thoracic
			if (skelClass == CLASS_RANCOR)
			{
				thoracicAngles[YAW] = thoracicAngles[ROLL] = 0.0f;
			}
			BG_BoneOrientationsForClass(skelClass, "thoracic", &oUp, &oRt, &oFwd);
			trap->G2API_SetBoneAngles(ghoul2, 0, "thoracic", thoracicAngles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, 0, 0,
				time);
		}
	}
	else
	{
		//normal humanoid
		trap->G2API_SetBoneAngles(ghoul2, 0, "cranium", headAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "cervical", neckAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "thoracic", thoracicAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
	}
}

//rww - Finally decided to convert all this stuff to BG form.
// SS_BLASTER (2026-10-16): BOTH_PULL_IMPALE_STAB is the SS_BLASTER top-to-bottom swing, an ordinary attack there: it keeps
// the motion bone correction (as in SP), without it the torso followed the anim's own body turn and twisted to the right.
// Everywhere else (the real pull-stab special) it counts as a special attack as before.
static qboolean BG_SpecialAttackNoMotionComp(const entityState_t* cent, const int anim)
{
	if (anim == BOTH_PULL_IMPALE_STAB && cent->fireflag == SS_BLASTER)
	{
		return qfalse;
	}
	return PM_SaberInSpecialAttack(anim);
}

static void BG_G2ClientSpineAngles(void* ghoul2, const int motionBolt, vec3_t cent_lerpOrigin, vec3_t cent_lerpAngles,
	entityState_t* cent,
	int time, vec3_t viewAngles, int ciLegs, int ciTorso, const vec3_t angles,
	vec3_t thoracicAngles,
	vec3_t ulAngles, vec3_t llAngles, vec3_t modelScale, float* tPitchAngle,
	float* tYawAngle, int* corrTime, const int NPC_class)
{
	qboolean doCorr = qfalse;

	viewAngles[YAW] = AngleDelta(cent_lerpAngles[YAW], angles[YAW]);

	if (NPC_class == CLASS_SABER_DROID)
	{
		//don't use lower bones
		VectorClear(thoracicAngles);
		VectorClear(ulAngles);
		VectorClear(llAngles);
		return;
	}

#if 1
	if (!PM_FlippingAnim(cent->legsAnim) &&
		!PM_SpinningSaberAnim(cent->legsAnim) &&
		!PM_SpinningSaberAnim(cent->torsoAnim) &&
		!PM_InSpecialJump(cent->legsAnim) &&
		!PM_InSpecialJump(cent->torsoAnim) &&
		!BG_InDeathAnim(cent->legsAnim) &&
		!BG_InDeathAnim(cent->torsoAnim) &&
		!BG_InRollES(cent, cent->legsAnim) &&
		!BG_InRollAnim(cent) &&
		!PM_SaberInSpecial(cent->saberMove) &&
		!BG_SpecialAttackNoMotionComp(cent, cent->torsoAnim) &&
		!BG_SpecialAttackNoMotionComp(cent, cent->legsAnim) &&

		!BG_InKnockDown(cent->torsoAnim) &&
		!BG_InKnockDown(cent->legsAnim) &&
		!BG_InKnockDown(ciTorso) &&
		!BG_InKnockDown(ciLegs) &&

		!PM_FlippingAnim(ciLegs) &&
		!PM_SpinningSaberAnim(ciLegs) &&
		!PM_SpinningSaberAnim(ciTorso) &&
		!PM_InSpecialJump(ciLegs) &&
		!PM_InSpecialJump(ciTorso) &&
		!BG_InDeathAnim(ciLegs) &&
		!BG_InDeathAnim(ciTorso) &&
		!BG_SpecialAttackNoMotionComp(cent, ciTorso) &&
		!BG_SpecialAttackNoMotionComp(cent, ciLegs) &&

		!(cent->eFlags & EF_DEAD) &&
		cent->legsAnim != cent->torsoAnim &&
		ciLegs != ciTorso &&
		!BG_ClassHasBadBones(NPC_class) &&
		//these guys' bones are so fucked up we shouldn't even bother with this motion bone comp...
		!cent->m_iVehicleNum)
	{
		doCorr = qtrue;
	}
#else
	if (((!PM_FlippingAnim(cent->legsAnim)
		&& !PM_SpinningSaberAnim(cent->legsAnim)
		&& !PM_SpinningSaberAnim(cent->torsoAnim)
		&& (cent->legsAnim) != (cent->torsoAnim)) //NOTE: presumes your legs & torso are on the same frame, though they *should* be because PM_SetAnimFinal tries to keep them in synch
		||
		(!PM_FlippingAnim(ciLegs)
			&& !PM_SpinningSaberAnim(ciLegs)
			&& !PM_SpinningSaberAnim(ciTorso)
			&& (ciLegs) != (ciTorso)))
		||
		ciLegs != cent->legsAnim
		||
		ciTorso != cent->torsoAnim)
	{
		doCorr = qtrue;
		*corrTime = time + 1000; //continue correcting for a second after to smooth things out. SP doesn't need this for whatever reason but I can't find a way around it.
	}
	else if (*corrTime >= time)
	{
		if (!PM_FlippingAnim(cent->legsAnim)
			&& !PM_SpinningSaberAnim(cent->legsAnim)
			&& !PM_SpinningSaberAnim(cent->torsoAnim)
			&& !PM_FlippingAnim(ciLegs)
			&& !PM_SpinningSaberAnim(ciLegs)
			&& !PM_SpinningSaberAnim(ciTorso))
		{
			doCorr = qtrue;
		}
	}
#endif

	if (doCorr)
	{
		//FIXME: no need to do this if legs and torso on are same frame
		//adjust for motion offset
		mdxaBone_t boltMatrix = { 0 };
		vec3_t motionFwd = { 0 }, motionAngles = { 0 };
		vec3_t motionRt = { 0 }, tempAng = { 0 };

		trap->G2API_GetBoltMatrix_NoRecNoRot(ghoul2, 0, motionBolt, &boltMatrix, vec3_origin, cent_lerpOrigin, time, 0,
			modelScale);
		motionFwd[0] = -boltMatrix.matrix[0][1];
		motionFwd[1] = -boltMatrix.matrix[1][1];
		motionFwd[2] = -boltMatrix.matrix[2][1];

		vectoangles(motionFwd, motionAngles);

		motionRt[0] = -boltMatrix.matrix[0][0];
		motionRt[1] = -boltMatrix.matrix[1][0];
		motionRt[2] = -boltMatrix.matrix[2][0];

		vectoangles(motionRt, tempAng);
		motionAngles[ROLL] = -tempAng[PITCH];

		for (int ang = 0; ang < 3; ang++)
		{
			viewAngles[ang] = AngleNormalize180(viewAngles[ang] - AngleNormalize180(motionAngles[ang]));
		}
	}

	//distribute the angles differently up the spine
	//added in different bone handling support for some of NPCs
	if (NPC_class == CLASS_HAZARD_TROOPER)
	{
		//only uses lower_lumbar and upper_lumbar to look around
		VectorClear(thoracicAngles);
		ulAngles[PITCH] = viewAngles[PITCH] * 0.50f;
		llAngles[PITCH] = viewAngles[PITCH] * 0.50f;

		ulAngles[YAW] = viewAngles[YAW] * 0.45f;
		llAngles[YAW] = viewAngles[YAW] * 0.55f;

		ulAngles[ROLL] = viewAngles[ROLL] * 0.45f;
		llAngles[ROLL] = viewAngles[ROLL] * 0.55f;
	}
	else if (NPC_class == CLASS_ASSASSIN_DROID)
	{
		//each bone has only 1 axis of rotation!
		//upper lumbar does not pitch
		thoracicAngles[PITCH] = viewAngles[PITCH] * 0.40f;
		ulAngles[PITCH] = 0.0f;
		llAngles[PITCH] = viewAngles[PITCH] * 0.60f;
		//only upper lumbar yaws
		thoracicAngles[YAW] = 0.0f;
		ulAngles[YAW] = viewAngles[YAW];
		llAngles[YAW] = 0.0f;
		//no bone is capable of rolling
		thoracicAngles[ROLL] = 0.0f;
		ulAngles[ROLL] = 0.0f;
		llAngles[ROLL] = 0.0f;
	}
	else
	{
		//use all 3 bones (normal humanoid models)
		if (PM_InLedgeMove(cent->legsAnim))
		{
			//lock spine to animation
			thoracicAngles[PITCH] = 0;
			llAngles[PITCH] = 0;
			ulAngles[PITCH] = 0;
		}
		else
		{
			thoracicAngles[PITCH] = viewAngles[PITCH] * 0.20f;
			llAngles[PITCH] = viewAngles[PITCH] * 0.40f;
			ulAngles[PITCH] = viewAngles[PITCH] * 0.40f;
		}
		thoracicAngles[YAW] = viewAngles[YAW] * 0.20f;
		ulAngles[YAW] = viewAngles[YAW] * 0.35f;
		llAngles[YAW] = viewAngles[YAW] * 0.45f;

		thoracicAngles[ROLL] = viewAngles[ROLL] * 0.20f;
		ulAngles[ROLL] = viewAngles[ROLL] * 0.35f;
		llAngles[ROLL] = viewAngles[ROLL] * 0.45f;
	}
}

/*
==================
CG_SwingAngles
==================
*/
static float BG_SwingAngles(const float destination, const float swingTolerance, const float clampTolerance,
	const float speed, float* angle, qboolean* swinging, const int frametime)
{
	float swing = 0.0f;
	float move = 0.0f;

	if (!*swinging)
	{
		// see if a swing should be started
		swing = AngleSubtract(*angle, destination);
		if (swing > swingTolerance || swing < -swingTolerance)
		{
			*swinging = qtrue;
		}
	}

	if (!*swinging)
	{
		return 0;
	}

	// modify the speed depending on the delta
	// so it doesn't seem so linear
	swing = AngleSubtract(destination, *angle);
	float scale = fabs(swing);
	if (scale < swingTolerance * 0.5)
	{
		scale = 0.5;
	}
	else if (scale < swingTolerance)
	{
		scale = 1.0;
	}
	else
	{
		scale = 2.0;
	}

	// swing towards the destination angle
	if (swing >= 0)
	{
		move = frametime * scale * speed;
		if (move >= swing)
		{
			move = swing;
			*swinging = qfalse;
		}
		*angle = AngleMod(*angle + move);
	}
	else if (swing < 0)
	{
		move = frametime * scale * -speed;
		if (move <= swing)
		{
			move = swing;
			*swinging = qfalse;
		}
		*angle = AngleMod(*angle + move);
	}

	// clamp to no more than tolerance
	swing = AngleSubtract(destination, *angle);
	if (swing > clampTolerance)
	{
		*angle = AngleMod(destination - (clampTolerance - 1));
	}
	else if (swing < -clampTolerance)
	{
		*angle = AngleMod(destination + (clampTolerance - 1));
	}

	return swing;
}

//I apologize for this function
static qboolean BG_InRoll2(const entityState_t* es)
{
	switch (es->legsAnim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

extern qboolean PM_SaberLockBreakAnim(int anim); //bg_panimate.c
#ifdef _CGAME
// cg_players.c - turn in place (DH 2026-12-02): the client's drawing only
extern qboolean CG_TurnInPlace(void* ghoul2, const entityState_t* es, int time, float viewYaw, float* legsYaw, int animIndex);
#endif

void BG_G2PlayerAngles(void* ghoul2, const int motionBolt, entityState_t* cent, int time, vec3_t cent_lerpOrigin,
	vec3_t cent_lerpAngles, matrix3_t legs, vec3_t legsAngles, qboolean* tYawing,
	qboolean* tPitching, qboolean* lYawing, float* tYawAngle, float* tPitchAngle,
	float* lYawAngle, const int frametime, vec3_t turAngles, vec3_t modelScale, const int ciLegs,
	const int ciTorso, int* corrTime, vec3_t lookAngles, vec3_t lastHeadAngles, const int lookTime,
	const entityState_t* emplaced, int* crazySmoothFactor, int ManualBlockingFlags, const int animIndex)
{
	static int dir;
	static int i;
	static float dif;
	static float dest;
	static float speed; //, speed_dif, speed_desired;
	static const float lookSpeed = 1.5f;
#ifdef BONE_BASED_LEG_ANGLES
	static float		legBoneYaw;
#endif
	static vec3_t eyeAngles;
	static vec3_t neckAngles;
	static vec3_t velocity;
	static vec3_t torsoAngles, headAngles;
	static vec3_t velPos, velAng;
	static vec3_t ulAngles, llAngles, viewAngles, angles, thoracicAngles = { 0, 0, 0 };
	static vec3_t headClampMinAngles = { -25, -55, -10 }, headClampMaxAngles = { 50, 50, 10 };
	// SJE: the bone layout comes from the skeleton: NPCs by class as before, a player/bot on the rockettrooper
	// skeleton gets the rockettrooper bone orientations (the humanoid ones twisted his head and torso)
	const int skelClass = BG_SkeletonClass(cent->NPC_class, animIndex);

	if (cent->eType == ET_NPC && cent->eFlags2 & EF2_NO_ANGLES && cent->NPC_class != CLASS_RANCOR)
	{
		// a script set SET_NO_ANGLES on this NPC (SP's FL_NO_ANGLES, CG_G2PlayerAngles): no pitch, no roll and none of
		// the head and spine turns - the anim alone poses him
		VectorSet(legsAngles, 0, cent_lerpAngles[YAW], 0);
		*lYawAngle = *tYawAngle = legsAngles[YAW];
		*tPitchAngle = 0;
		VectorCopy(legsAngles, turAngles);
		AnglesToAxis(legsAngles, legs);
		trap->G2API_SetBoneAngles(ghoul2, 0, "lower_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "upper_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "thoracic", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "cervical", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "cranium", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		return;
	}

	if (cent->m_iVehicleNum || cent->forceFrame || PM_SaberLockBreakAnim(cent->legsAnim) || PM_SaberLockBreakAnim(
		cent->torsoAnim))
	{
		//a vehicle or riding a vehicle - in either case we don't need to be in here
		vec3_t forcedAngles = { 0 };

		VectorClear(forcedAngles);
		forcedAngles[YAW] = cent_lerpAngles[YAW];
		forcedAngles[ROLL] = cent_lerpAngles[ROLL];
		AnglesToAxis(forcedAngles, legs);
		VectorCopy(forcedAngles, legsAngles);
		VectorCopy(legsAngles, turAngles);

		if (cent->number < MAX_CLIENTS)
		{
			trap->G2API_SetBoneAngles(ghoul2, 0, "lower_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
				NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);
			trap->G2API_SetBoneAngles(ghoul2, 0, "upper_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
				NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);
			trap->G2API_SetBoneAngles(ghoul2, 0, "cranium", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
				NEGATIVE_Z, 0, 0, time);
			trap->G2API_SetBoneAngles(ghoul2, 0, "thoracic", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
				NEGATIVE_Z, 0, 0, time);
			trap->G2API_SetBoneAngles(ghoul2, 0, "cervical", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
				NEGATIVE_Z, 0, 0, time);
		}
		return;
	}

	if (time + 2000 < *corrTime)
	{
		*corrTime = 0;
	}

	VectorCopy(cent_lerpAngles, headAngles);
	headAngles[YAW] = AngleMod(headAngles[YAW]);
	VectorClear(legsAngles);
	VectorClear(torsoAngles);
	// --------- yaw -------------

	// allow yaw to drift a bit
	if ((cent->legsAnim != BOTH_STAND1 && cent->legsAnim != BOTH_STAND1_BDROID) ||
		(cent->torsoAnim != WeaponReadyAnim[cent->weapon] && !(cent->eFlags & EF3_DUAL_WEAPONS) ||
			cent->torsoAnim != WeaponReadyAnim2[cent->weapon] && cent->eFlags & EF3_DUAL_WEAPONS))
	{
		// if not standing still, always point all in the same direction
		//cent->pe.torso.yawing = qtrue;	// always center
		*tYawing = qtrue;
		//cent->pe.torso.pitching = qtrue;	// always center
		*tPitching = qtrue;
		//cent->pe.legs.yawing = qtrue;	// always center
		*lYawing = qtrue;
	}

	// adjust legs for movement dir
	if (cent->eFlags & EF_DEAD)
	{
		// don't let dead bodies twitch
		dir = 0;
	}
	else
	{
		dir = cent->angles2[YAW];
		if (dir < 0 || dir > 7)
		{
			Com_Error(ERR_DROP, "Bad player movement angle (%i)", dir);
		}
	}

	torsoAngles[YAW] = headAngles[YAW];

	//for now, turn torso instantly and let the legs swing to follow
	*tYawAngle = torsoAngles[YAW];

	// --------- pitch -------------

	VectorCopy(cent->pos.trDelta, velocity);

	if (BG_InRoll2(cent))
	{
		//don't affect angles based on vel then
		VectorClear(velocity);
	}
	else if (cent->weapon == WP_SABER &&
		PM_SaberInSpecial(cent->saberMove))
	{
		VectorClear(velocity);
	}

	speed = VectorNormalize(velocity);

	if (!speed)
	{
		torsoAngles[YAW] = headAngles[YAW];
	}

	// only show a fraction of the pitch angle in the torso
	if (headAngles[PITCH] > 180)
	{
		dest = (-360 + headAngles[PITCH]) * 0.75;
	}
	else
	{
		dest = headAngles[PITCH] * 0.75;
	}

	if (cent->m_iVehicleNum)
	{
		//swing instantly on vehicles
		*tPitchAngle = dest;
	}
	else
	{
		BG_SwingAngles(dest, 15, 30, 0.1f, tPitchAngle, tPitching, frametime);
	}
	torsoAngles[PITCH] = *tPitchAngle;

	// --------- roll -------------

	if (speed)
	{
		matrix3_t axis = { 0 };

		speed *= 0.05f;

		AnglesToAxis(legsAngles, axis);
		float side = speed * DotProduct(velocity, axis[1]);
		legsAngles[ROLL] -= side;

		side = speed * DotProduct(velocity, axis[0]);
		legsAngles[PITCH] += side;
	}

	//legsAngles[YAW] = headAngles[YAW] + (movementOffsets[ dir ]*speed_dif);

	//rww - crazy velocity-based leg angle calculation
	legsAngles[YAW] = headAngles[YAW];
	velPos[0] = cent_lerpOrigin[0] + velocity[0];
	velPos[1] = cent_lerpOrigin[1] + velocity[1];
	velPos[2] = cent_lerpOrigin[2]; // + velocity[2];

	if (cent->groundEntityNum == ENTITYNUM_NONE ||
		cent->forceFrame ||
		cent->weapon == WP_EMPLACED_GUN && emplaced)
	{
		//off the ground, no direction-based leg angles (same if in saberlock)
		VectorCopy(cent_lerpOrigin, velPos);
	}

	VectorSubtract(cent_lerpOrigin, velPos, velAng);

	if (!VectorCompare(velAng, vec3_origin))
	{
		float degrees_positive = 0.0f;
		float degrees_negative = 0.0f;
		int adddir = 0;
		vectoangles(velAng, velAng);

		if (velAng[YAW] <= legsAngles[YAW])
		{
			degrees_negative = legsAngles[YAW] - velAng[YAW];
			degrees_positive = 360 - legsAngles[YAW] + velAng[YAW];
		}
		else
		{
			degrees_negative = legsAngles[YAW] + (360 - velAng[YAW]);
			degrees_positive = velAng[YAW] - legsAngles[YAW];
		}

		if (degrees_negative < degrees_positive)
		{
			dif = degrees_negative;
			adddir = 0;
		}
		else
		{
			dif = degrees_positive;
			adddir = 1;
		}

		if (dif > 90)
		{
			dif = 180 - dif;
		}

		if (dif > 60)
		{
			dif = 60;
		}

		//Slight hack for when playing is running backward
		// (DH 2026-12-10) straight back (4) as well: running back the legs face away from the move, as in SP
		// (cg_players.cpp CG_PlayerLegsYawFromMovement). Without it a view turn while running straight back swung the
		// legs to the other side of the move - twice as far as the move lagged behind the view - and the feet slid
		if (dir == 3 || dir == 4 || dir == 5)
		{
			dif = -dif;
		}

		if (adddir)
		{
			legsAngles[YAW] -= dif;
		}
		else
		{
			legsAngles[YAW] += dif;
		}
	}

	// SP CG_StrafeLegsYaw: a side step - the animation steps to the side, the legs face the front and turn only by how far
	// the move is off his exact side (at most 35 degrees); only for a real move to that side (60 units/s, within 45
	// degrees of the side), and not over to that side while they are still turned the other way (a run's, after a change
	// of keys). Stopping out of one (half a second) the legs stay to the front
	if (cent->groundEntityNum != ENTITYNUM_NONE && !cent->forceFrame && !cent->m_iVehicleNum && cent->number >= 0
		&& cent->number < MAX_GENTITIES)
	{
		static int strafeLegsTime[MAX_GENTITIES];
		if (BG_StrafeAnim(cent->legsAnim))
		{
			float off = 0.0f;
			if (cent->pos.trDelta[0] * cent->pos.trDelta[0] + cent->pos.trDelta[1] * cent->pos.trDelta[1] >= 60.0f * 60.0f)
			{
				const float sideYaw = headAngles[YAW] + (BG_StrafeLeftAnim(cent->legsAnim) ? 90.0f : -90.0f);
				const float delta = AngleDelta(vectoyaw(cent->pos.trDelta), sideYaw);
				if (fabsf(delta) <= 45.0f)
				{
					off = delta > 35.0f ? 35.0f : delta < -35.0f ? -35.0f : delta;
				}
				const float legsNow = AngleDelta(*lYawAngle, headAngles[YAW]);
				if (legsNow * off < 0.0f && fabsf(legsNow) > 5.0f)
				{
					off = 0.0f;
				}
			}
			legsAngles[YAW] = headAngles[YAW] + off;
			strafeLegsTime[cent->number] = time;
		}
		else if (strafeLegsTime[cent->number] && time >= strafeLegsTime[cent->number] && time - strafeLegsTime[cent->number] < 500
			&& !PM_WalkingAnim(cent->legsAnim) && !PM_RunningAnim(cent->legsAnim))
		{
			legsAngles[YAW] = headAngles[YAW];
		}
	}

	if (cent->m_iVehicleNum)
	{
		//swing instantly on vehicles
		*lYawAngle = legsAngles[YAW];
	}
	else
	{
		// kjk Q-0013: a strafe reversal moves the legs' aim 120 degrees at once; a 90 clamp snapped them 30
		// degrees in one frame. 130 lets them swing the whole way.
		BG_SwingAngles(legsAngles[YAW], /*40*/0, 130, 0.65f, lYawAngle, lYawing, frametime);
	}
	legsAngles[YAW] = *lYawAngle;

#ifdef _CGAME
	// DH 2026-12-02 - turn in place (cg_players.c CG_TurnInPlace): standing still, the legs stay where they stand while
	// he looks round and step round with a turn clip. The client's drawing only - the server's pose of a figure
	// (w_saber.c) is as before.
	if (CG_TurnInPlace(ghoul2, cent, time, headAngles[YAW], &legsAngles[YAW], animIndex))
	{
		*lYawAngle = legsAngles[YAW];
	}
#endif

	legsAngles[ROLL] = 0;
	torsoAngles[ROLL] = 0;

	// pull the angles back out of the hierarchial chain
	AnglesSubtract(headAngles, torsoAngles, headAngles);
	AnglesSubtract(torsoAngles, legsAngles, torsoAngles);

	legsAngles[PITCH] = 0;

	if (cent->heldByClient)
	{
		//keep the base angles clear when doing the IK stuff, it doesn't compensate for it.
		//rwwFIXMEFIXME: Store leg angles off and add them to all the fed in angles for G2 functions?
		VectorClear(legsAngles);
		legsAngles[YAW] = cent_lerpAngles[YAW];
	}

#ifdef BONE_BASED_LEG_ANGLES
	legBoneYaw = legsAngles[YAW];
	VectorClear(legsAngles);
	legsAngles[YAW] = cent_lerpAngles[YAW];
#endif

	VectorCopy(legsAngles, turAngles);

	AnglesToAxis(legsAngles, legs);

	VectorCopy(cent_lerpAngles, viewAngles);
	viewAngles[YAW] = viewAngles[ROLL] = 0;
	viewAngles[PITCH] *= 0.5;

	VectorSet(angles, 0, legsAngles[1], 0);

	angles[0] = legsAngles[0];
	if (angles[0] > 30)
	{
		angles[0] = 30;
	}
	else if (angles[0] < -30)
	{
		angles[0] = -30;
	}

	if (cent->weapon == WP_EMPLACED_GUN && emplaced && emplaced->origin2[1] > 0.5f)
	{
		// sitting in an SP emplaced gun chair (2026-11-18): he faces the way the chair (and he) looks, spine straight.
		// The whole body also takes the view's pitch, as SP draws him (cg_players.cpp: the axis of lerpAngles): the chair's
		// seat pitches with it (swivel_bone, cg_ents.c) and he stays in it - upright, looking up the chair lay back
		// without him and his legs went through its seat (DH 2026-12-10)
		VectorSet(legsAngles, AngleNormalize180(cent_lerpAngles[PITCH]), cent_lerpAngles[YAW], 0);
		*lYawAngle = legsAngles[YAW];
		VectorCopy(legsAngles, turAngles);
		AnglesToAxis(legsAngles, legs);
		trap->G2API_SetBoneAngles(ghoul2, 0, "lower_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "upper_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "thoracic", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "cervical", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "cranium", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		return;
	}

	if (cent->weapon == WP_EMPLACED_GUN &&
		emplaced)
	{
		//if using an emplaced gun, then we want to make sure we're angled to "hold" it right
		vec3_t facingAngles = { 0 };

		VectorSubtract(emplaced->pos.trBase, cent_lerpOrigin, facingAngles);
		vectoangles(facingAngles, facingAngles);

		if (emplaced->weapon == WP_NONE)
		{
			//e-web
			VectorCopy(facingAngles, legsAngles);
			AnglesToAxis(legsAngles, legs);
		}
		else
		{
			//misc emplaced
			const float emplacedDif = AngleSubtract(cent_lerpAngles[YAW], facingAngles[YAW]);

			VectorSet(facingAngles, -16.0f, -emplacedDif, 0.0f);

			if (cent->legsAnim == BOTH_STRAFE_LEFT1 || cent->legsAnim == BOTH_STRAFE_RIGHT1)
			{
				//try to adjust so it doesn't look wrong
				if (crazySmoothFactor)
				{
					//want to smooth a lot during this because it chops around and looks like ass
					*crazySmoothFactor = time + 1000;
				}

				BG_G2ClientSpineAngles(ghoul2, motionBolt, cent_lerpOrigin, cent_lerpAngles, cent, time, viewAngles,
					ciLegs, ciTorso, angles, thoracicAngles, ulAngles, llAngles, modelScale,
					tPitchAngle, tYawAngle, corrTime, skelClass);
				trap->G2API_SetBoneAngles(ghoul2, 0, "lower_lumbar", llAngles, BONE_ANGLES_POSTMULT, POSITIVE_X,
					NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);
				trap->G2API_SetBoneAngles(ghoul2, 0, "upper_lumbar", ulAngles, BONE_ANGLES_POSTMULT, POSITIVE_X,
					NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);
				trap->G2API_SetBoneAngles(ghoul2, 0, "cranium", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
					NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);

				VectorAdd(facingAngles, thoracicAngles, facingAngles);

				if (cent->legsAnim == BOTH_STRAFE_LEFT1)
				{
					//this one needs some further correction
					facingAngles[YAW] -= 32.0f;
				}
			}
			else
			{
				trap->G2API_SetBoneAngles(ghoul2, 0, "cranium", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
					NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);
			}

			VectorScale(facingAngles, 0.6f, facingAngles);
			trap->G2API_SetBoneAngles(ghoul2, 0, "lower_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
				NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);
			VectorScale(facingAngles, 0.8f, facingAngles);
			trap->G2API_SetBoneAngles(ghoul2, 0, "upper_lumbar", facingAngles, BONE_ANGLES_POSTMULT, POSITIVE_X,
				NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);
			VectorScale(facingAngles, 0.8f, facingAngles);
			trap->G2API_SetBoneAngles(ghoul2, 0, "thoracic", facingAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
				NEGATIVE_Z, 0, 0, time);

			//Now we want the head angled toward where we are facing
			VectorSet(facingAngles, 0.0f, dif, 0.0f);
			VectorScale(facingAngles, 0.6f, facingAngles);
			trap->G2API_SetBoneAngles(ghoul2, 0, "cervical", facingAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
				NEGATIVE_Z, 0, 0, time);

			return; //don't have to bother with the rest then
		}
	}

	BG_G2ClientSpineAngles(ghoul2, motionBolt, cent_lerpOrigin, cent_lerpAngles, cent, time,
		viewAngles, ciLegs, ciTorso, angles, thoracicAngles, ulAngles, llAngles, modelScale,
		tPitchAngle, tYawAngle, corrTime, skelClass);

	VectorCopy(cent_lerpAngles, eyeAngles);

	for (i = 0; i < 3; i++)
	{
		lookAngles[i] = AngleNormalize180(lookAngles[i]);
		eyeAngles[i] = AngleNormalize180(eyeAngles[i]);
	}
	AnglesSubtract(lookAngles, eyeAngles, lookAngles);

	BG_UpdateLookAngles(lookTime, lastHeadAngles, time, lookAngles, lookSpeed, -50.0f, 50.0f, -70.0f, 70.0f, -30.0f,
		30.0f);

	BG_G2ClientNeckAngles(ghoul2, time, lookAngles, headAngles, neckAngles, thoracicAngles, headClampMinAngles,
		headClampMaxAngles, cent, skelClass);

#ifdef BONE_BASED_LEG_ANGLES
	{
		vec3_t bLAngles;
		VectorClear(bLAngles);
		bLAngles[ROLL] = AngleNormalize180((legBoneYaw - cent_lerpAngles[YAW]));
		strap_G2API_SetBoneAngles(ghoul2, 0, "model_root", bLAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);

		if (!llAngles[YAW])
		{
			llAngles[YAW] -= bLAngles[ROLL];
		}
	}
#endif

	if (BG_ClassHasBadBones(skelClass))
	{
		int oUp = 0, oRt = 0, oFwd = 0;
		if (skelClass == CLASS_RANCOR)
		{
			llAngles[YAW] = llAngles[ROLL] = 0.0f;
			ulAngles[YAW] = ulAngles[ROLL] = 0.0f;
		}
		BG_BoneOrientationsForClass(skelClass, "upper_lumbar", &oUp, &oRt, &oFwd);
		trap->G2API_SetBoneAngles(ghoul2, 0, "lower_lumbar", ulAngles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, 0, 0,
			time);
		BG_BoneOrientationsForClass(skelClass, "lower_lumbar", &oUp, &oRt, &oFwd);
		trap->G2API_SetBoneAngles(ghoul2, 0, "upper_lumbar", llAngles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, 0, 0,
			time);
	}
	else
	{
		trap->G2API_SetBoneAngles(ghoul2, 0, "lower_lumbar", llAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
		trap->G2API_SetBoneAngles(ghoul2, 0, "upper_lumbar", ulAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
			NEGATIVE_Z, 0, 0, time);
	}
	//trap->G2API_SetBoneAngles(ghoul2, 0, "thoracic", thoracicAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, 0, 0, time);
}

void BG_G2ATSTAngles(void* ghoul2, const int time, vec3_t cent_lerpAngles)
{
	trap->G2API_SetBoneAngles(ghoul2, 0, "thoracic", cent_lerpAngles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
		NEGATIVE_Z, 0, 0, time);
}

static qboolean PM_AdjustAnglesForDualJumpAttack(playerState_t* ps, usercmd_t* ucmd)
{
	return qtrue;
}

static QINLINE void PM_CmdForSaberMoves(usercmd_t* ucmd)
{
	//DUAL FORWARD+JUMP+ATTACK
	if (pm->ps->legsAnim == BOTH_JUMPATTACK6 && pm->ps->saberMove == LS_JUMPATTACK_DUAL ||
		// (pm->ps->legsAnim == BOTH_GRIEVOUS_LUNGE   && pm->ps->saberMove == LS_GRIEVOUS_LUNGE) ||
		pm->ps->legsAnim == BOTH_BUTTERFLY_FL1 && pm->ps->saberMove == LS_JUMPATTACK_STAFF_LEFT ||
		pm->ps->legsAnim == BOTH_BUTTERFLY_FR1 && pm->ps->saberMove == LS_JUMPATTACK_STAFF_RIGHT ||
		pm->ps->legsAnim == BOTH_BUTTERFLY_RIGHT && pm->ps->saberMove == LS_BUTTERFLY_RIGHT ||
		pm->ps->legsAnim == BOTH_BUTTERFLY_LEFT && pm->ps->saberMove == LS_BUTTERFLY_LEFT)
	{
		int aLen = PM_AnimLength((animNumber_t)BOTH_JUMPATTACK6);

		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;

		if (pm->ps->legsAnim == BOTH_JUMPATTACK6 /*|| pm->ps->legsAnim == BOTH_GRIEVOUS_LUNGE*/)
		{
			//dual stance attack
			if (pm->ps->legsTimer >= 100 //not at end
				&& aLen - pm->ps->legsTimer >= 250) //not in beginning
			{
				//middle of anim
				//push forward
				ucmd->forwardmove = 127;
			}

			if (pm->ps->legsTimer >= 900 //not at end
				&& aLen - pm->ps->legsTimer >= 950 //not in beginning
				|| pm->ps->legsTimer >= 1600
				&& aLen - pm->ps->legsTimer >= 400) //not in beginning
			{
				//one of the two jumps
				if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
				{
					//still on ground?
					if (pm->ps->groundEntityNum >= MAX_CLIENTS)
					{
						//jump!
						pm->ps->velocity[2] = 250; //400;
						pm->ps->fd.forceJumpZStart = pm->ps->origin[2];
						//so we don't take damage if we land at same height
						//pm->ps->pm_flags |= PMF_JUMPING;
						//FIXME: NPCs yell?
						PM_AddEvent(EV_JUMP);
					}
				}
				else
				{
					//FIXME: if this is the second jump, maybe we should just stop the anim?
				}
			}
		}
		else
		{
			//saberstaff attacks
			float lenMin = 1700.0f;
			float lenMax = 1800.0f;

			aLen = PM_AnimLength((animNumber_t)pm->ps->legsAnim);

			if (pm->ps->legsAnim == BOTH_BUTTERFLY_LEFT)
			{
				lenMin = 1200.0f;
				lenMax = 1400.0f;
			}

			//FIXME: don't slide off people/obstacles?
			if (pm->ps->legsAnim == BOTH_BUTTERFLY_RIGHT
				|| pm->ps->legsAnim == BOTH_BUTTERFLY_LEFT)
			{
				if (pm->ps->legsTimer > 450)
				{
					switch (pm->ps->legsAnim)
					{
					case BOTH_BUTTERFLY_LEFT:
						ucmd->rightmove = -127;
						break;
					case BOTH_BUTTERFLY_RIGHT:
						ucmd->rightmove = 127;
						break;
					default:
						break;
					}
				}
			}
			else
			{
				if (pm->ps->legsTimer >= 100 //not at end
					&& aLen - pm->ps->legsTimer >= 250) //not in beginning
				{
					//middle of anim
					//push forward
					ucmd->forwardmove = 127;
				}
			}

			if (pm->ps->legsTimer >= lenMin && pm->ps->legsTimer < lenMax)
			{
				//one of the two jumps
				if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
				{
					//still on ground?
					//jump!
					if (pm->ps->legsAnim == BOTH_BUTTERFLY_LEFT)
					{
						pm->ps->velocity[2] = 350;
					}
					else
					{
						pm->ps->velocity[2] = 250;
					}
					pm->ps->fd.forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height
					PM_AddEvent(EV_JUMP);
				}
				else
				{
					//FIXME: if this is the second jump, maybe we should just stop the anim?
				}
			}
		}

		if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
		{
			//can only turn when your feet hit the ground
			if (PM_AdjustAnglesForDualJumpAttack(pm->ps, ucmd))
			{
				PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, ucmd);
			}
		}
	}
	//STAFF BACK+JUMP+ATTACK
	else if (pm->ps->saberMove == LS_A_BACKFLIP_ATK &&
		pm->ps->legsAnim == BOTH_JUMPATTACK7)
	{
		const int aLen = PM_AnimLength((animNumber_t)BOTH_JUMPATTACK7);

		if (pm->ps->legsTimer > 800 //not at end
			&& aLen - pm->ps->legsTimer >= 400) //not in beginning
		{
			//middle of anim
			if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
			{
				//still on ground?
				vec3_t yawAngles = { 0 }, backDir = { 0 };

				//push backwards some?
				VectorSet(yawAngles, 0, pm->ps->viewangles[YAW] + 180, 0);
				AngleVectors(yawAngles, backDir, 0, 0);
				VectorScale(backDir, 100, pm->ps->velocity);

				//jump!
				pm->ps->velocity[2] = 300;
				pm->ps->fd.forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height

				//FIXME: NPCs yell?
				PM_AddEvent(EV_JUMP);
				ucmd->upmove = 0; //clear any actual jump command
			}
		}
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
	}
	else if (PM_SaberInBrokenParry(pm->ps->saberMove))
	{
		//you can't move while stunned.
		switch (pm->ps->torsoAnim)
		{
		case BOTH_H1_S1_T_:
		case BOTH_H1_S1_TR:
		case BOTH_H1_S1_TL:
		case BOTH_H1_S1_BL:
		case BOTH_H1_S1_B_:
		case BOTH_H1_S1_BR:
			//slight backwards stumble
			if (BG_GetSelfTorsoAnimPoint(pm->ps, pm_entSelf->localAnimIndex) >= .5f)
			{
				//past the stumble part of the animation
				ucmd->forwardmove = -46;
			}
			else
			{
				ucmd->forwardmove = 0;
			}
			break;

		case BOTH_H6_S6_BL:
			//slight back hop
			ucmd->forwardmove = -30;
			break;

		case BOTH_H7_S7_T_:
		case BOTH_H7_S7_TR:
			//two small steps back
			ucmd->forwardmove = -30;
			break;

		default: //don't know this one.
			ucmd->forwardmove = 0;
			break;
		}

		ucmd->rightmove = 0;
		ucmd->upmove = 0;
	}
	else if (pm->ps->torsoAnim == BOTH_HOP_F)
	{
		ucmd->forwardmove = 127;
		ucmd->rightmove = 0;
	}
	else if (pm->ps->torsoAnim == BOTH_HOP_R)
	{
		ucmd->forwardmove = 0;
		ucmd->rightmove = 75;
	}
	else if (pm->ps->torsoAnim == BOTH_HOP_L)
	{
		ucmd->forwardmove = 0;
		ucmd->rightmove = -75;
	}
	else if (pm->ps->torsoAnim == BOTH_HOP_B)
	{
		ucmd->forwardmove = -127;
		ucmd->rightmove = 0;
	}
}

//constrain him based on the angles of his vehicle and the caps
static void PM_VehicleViewAngles(playerState_t* ps, const bgEntity_t* veh, const usercmd_t* ucmd)
{
	const Vehicle_t* p_veh = veh->m_pVehicle;
	qboolean setAngles = qfalse;
	vec3_t clampMin = { 0 };
	vec3_t clampMax = { 0 };
	int i = 0;

	if (veh->m_pVehicle->m_pPilot
		&& veh->m_pVehicle->m_pPilot->s.number == ps->clientNum)
	{
		//set the pilot's viewangles to the vehicle's viewangles
#ifdef VEH_CONTROL_SCHEME_4
		if (1)
#else //VEH_CONTROL_SCHEME_4
		if (!BG_UnrestrainedPitchRoll(ps, veh->m_pVehicle))
#endif //VEH_CONTROL_SCHEME_4
		{
			//only if not if doing special free-roll/pitch control
			setAngles = qtrue;
			clampMin[PITCH] = -p_veh->m_pVehicleInfo->lookPitch;
			clampMax[PITCH] = p_veh->m_pVehicleInfo->lookPitch;
			clampMin[YAW] = clampMax[YAW] = 0;
			clampMin[ROLL] = clampMax[ROLL] = -1;
		}
	}
	else
	{
		//NOTE: passengers can look around freely, UNLESS they're controlling a turret!
		for (i = 0; i < MAX_VEHICLE_TURRETS; i++)
		{
			if (veh->m_pVehicle->m_pVehicleInfo->turret[i].passengerNum == ps->generic1)
			{
				//this turret is my station
				return;
			}
		}
	}
	if (setAngles)
	{
		for (i = 0; i < 3; i++)
		{
			//clamp viewangles
			if (clampMin[i] == -1 || clampMax[i] == -1)
			{
				//no clamp
			}
			else if (!clampMin[i] && !clampMax[i])
			{
				//no allowance
				//ps->viewangles[i] = veh->playerState->viewangles[i];
			}
			else
			{
				//allowance
				if (ps->viewangles[i] > clampMax[i])
				{
					ps->viewangles[i] = clampMax[i];
				}
				else if (ps->viewangles[i] < clampMin[i])
				{
					ps->viewangles[i] = clampMin[i];
				}
			}
		}

		PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
	}
}

//see if a weapon is ok to use on a vehicle
static qboolean PM_WeaponOkOnVehicle(const int weapon)
{
	switch (weapon)
	{
	case WP_NONE:
	case WP_MELEE:
	case WP_SABER:
	case WP_BLASTER:
	case WP_STUN_BATON:
	case WP_BRYAR_PISTOL:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_CONCUSSION:
	case WP_DROIDEKA:
	case WP_BRYAR_OLD:
		return qtrue;
	default:;
	}
	return qfalse;
}

extern void PM_CheckClearSaberBlock(void);

static void PM_CheckInVehicleSaberAttackAnim(void)
{
	//A bit of a hack, but makes the vehicle saber attacks act like any other saber attack...
	// make weapon function
	if (pm->ps->weaponTime > 0)
	{
		pm->ps->weaponTime -= pml.msec;
		if (pm->ps->weaponTime <= 0)
		{
			pm->ps->weaponTime = 0;
		}
	}

	PM_CheckClearSaberBlock();

	saberMoveName_t saberMove = LS_INVALID;
	switch (pm->ps->torsoAnim)
	{
	case BOTH_VS_ATR_S:
		saberMove = LS_SWOOP_ATTACK_RIGHT;
		break;
	case BOTH_VS_ATL_S:
		saberMove = LS_SWOOP_ATTACK_LEFT;
		break;
	case BOTH_VT_ATR_S:
		saberMove = LS_TAUNTAUN_ATTACK_RIGHT;
		break;
	case BOTH_VT_ATL_S:
		saberMove = LS_TAUNTAUN_ATTACK_LEFT;
		break;
	default:;
	}
	if (saberMove != LS_INVALID)
	{
		if (pm->ps->saberMove == saberMove)
		{
			//already playing it
			if (!pm->ps->torsoTimer)
			{
				//anim was done, set it back to ready
				PM_SetSaberMove(LS_READY);
				pm->ps->saberMove = LS_READY;
				pm->ps->weaponstate = WEAPON_IDLE;
				if (pm->cmd.buttons & BUTTON_ATTACK)
				{
					if (!pm->ps->weaponTime) //not firing
					{
						PM_SetSaberMove(saberMove);
						pm->ps->weaponstate = WEAPON_FIRING;
						pm->ps->weaponTime = pm->ps->torsoTimer;
					}
				}
			}
		}
		else if (pm->ps->torsoTimer
			&& !pm->ps->weaponTime)
		{
			PM_SetSaberMove(LS_READY);
			pm->ps->saberMove = LS_READY;
			pm->ps->weaponstate = WEAPON_IDLE;
			PM_SetSaberMove(saberMove);
			pm->ps->weaponstate = WEAPON_FIRING;
			pm->ps->weaponTime = pm->ps->torsoTimer;
		}
	}
	else if (pm->ps->saberMove == LS_SWOOP_ATTACK_RIGHT || pm->ps->saberMove == LS_SWOOP_ATTACK_LEFT
		|| pm->ps->saberMove == LS_TAUNTAUN_ATTACK_RIGHT || pm->ps->saberMove == LS_TAUNTAUN_ATTACK_LEFT)
	{
		// (2026-12-16) the torso has left the vehicle attack anim (the animal's rider anims put it back to its riding
		// idle when the attack ended, before the torsoTimer check above saw it run out): the attack is over. It stayed
		// the saber move until he got off, and PM_Weapon's "don't allow switching out mid-attack" kept the saber in his
		// hand. (No anim here: the riding idle stays.)
		pm->ps->saberMove = LS_READY;
		if (pm->ps->weaponstate == WEAPON_FIRING)
		{
			pm->ps->weaponstate = WEAPON_IDLE;
		}
	}
	pm->ps->saberBlocking = saberMoveData[pm->ps->saberMove].blocking;
}

//do we have a weapon that's ok for using on the vehicle?
static int PM_GetOkWeaponForVehicle(void)
{
	int i = 0;

	while (i < WP_NUM_WEAPONS)
	{
		if (BG_HasWeapon(pm->ps->stats, i) &&
			PM_WeaponOkOnVehicle(i))
		{
			//this one's good
			return i;
		}

		i++;
	}

	//oh dear!
	//assert(!"No valid veh weaps");
	return -1;
}

//force the vehicle to turn and travel to its forced destination point
static void PM_VehForcedTurning(bgEntity_t* veh)
{
	const bgEntity_t* dst = PM_BGEntForNum(veh->playerState->vehTurnaroundIndex);
	vec3_t dir = { 0 };

	if (!veh || !veh->m_pVehicle)
	{
		return;
	}

	if (!dst)
	{
		//can't find dest ent?
		return;
	}

	pm->cmd.upmove = veh->m_pVehicle->m_ucmd.upmove = 127;
	pm->cmd.forwardmove = veh->m_pVehicle->m_ucmd.forwardmove = 0;
	pm->cmd.rightmove = veh->m_pVehicle->m_ucmd.rightmove = 0;

	VectorSubtract(dst->s.origin, veh->playerState->origin, dir);
	vectoangles(dir, dir);

	float yawD = AngleSubtract(pm->ps->viewangles[YAW], dir[YAW]);
	float pitchD = AngleSubtract(pm->ps->viewangles[PITCH], dir[PITCH]);

	yawD *= 0.6f * pml.frametime;
	pitchD *= 0.6f * pml.frametime;

#ifdef VEH_CONTROL_SCHEME_4
	veh->playerState->viewangles[YAW] = AngleSubtract(veh->playerState->viewangles[YAW], yawD);
	veh->playerState->viewangles[PITCH] = AngleSubtract(veh->playerState->viewangles[PITCH], pitchD);
	pm->ps->viewangles[YAW] = veh->playerState->viewangles[YAW];
	pm->ps->viewangles[PITCH] = 0;

	PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
	PM_SetPMViewAngle(veh->playerState, veh->playerState->viewangles, &pm->cmd);
	VectorClear(veh->m_pVehicle->m_vPrevRiderViewAngles);
	veh->m_pVehicle->m_vPrevRiderViewAngles[YAW] = AngleNormalize180(pm->ps->viewangles[YAW]);

#else //VEH_CONTROL_SCHEME_4

	pm->ps->viewangles[YAW] = AngleSubtract(pm->ps->viewangles[YAW], yawD);
	pm->ps->viewangles[PITCH] = AngleSubtract(pm->ps->viewangles[PITCH], pitchD);

	PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
#endif //VEH_CONTROL_SCHEME_4
}

#ifdef VEH_CONTROL_SCHEME_4
static void PM_VehFaceHyperspacePoint(bgEntity_t* veh)
{
	if (!veh || !veh->m_pVehicle)
	{
		return;
	}
	else
	{
		float timeFrac = ((float)(pm->cmd.serverTime - veh->playerState->hyperSpaceTime)) / HYPERSPACE_TIME;
		float	turnRate, aDelta;
		int		i, matchedAxes = 0;

		pm->cmd.upmove = veh->m_pVehicle->m_ucmd.upmove = 127;
		pm->cmd.forwardmove = veh->m_pVehicle->m_ucmd.forwardmove = 0;
		pm->cmd.rightmove = veh->m_pVehicle->m_ucmd.rightmove = 0;

		turnRate = (90.0f * pml.frametime);
		for (i = 0; i < 3; i++)
		{
			aDelta = AngleSubtract(veh->playerState->hyperSpaceAngles[i], veh->m_pVehicle->m_vOrientation[i]);
			if (fabs(aDelta) < turnRate)
			{//all is good
				veh->playerState->viewangles[i] = veh->playerState->hyperSpaceAngles[i];
				matchedAxes++;
			}
			else
			{
				aDelta = AngleSubtract(veh->playerState->hyperSpaceAngles[i], veh->playerState->viewangles[i]);
				if (fabs(aDelta) < turnRate)
				{
					veh->playerState->viewangles[i] = veh->playerState->hyperSpaceAngles[i];
				}
				else if (aDelta > 0)
				{
					if (i == YAW)
					{
						veh->playerState->viewangles[i] = AngleNormalize360(veh->playerState->viewangles[i] + turnRate);
					}
					else
					{
						veh->playerState->viewangles[i] = AngleNormalize180(veh->playerState->viewangles[i] + turnRate);
					}
				}
				else
				{
					if (i == YAW)
					{
						veh->playerState->viewangles[i] = AngleNormalize360(veh->playerState->viewangles[i] - turnRate);
					}
					else
					{
						veh->playerState->viewangles[i] = AngleNormalize180(veh->playerState->viewangles[i] - turnRate);
					}
				}
			}
		}

		pm->ps->viewangles[YAW] = veh->playerState->viewangles[YAW];
		pm->ps->viewangles[PITCH] = 0.0f;

		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
		PM_SetPMViewAngle(veh->playerState, veh->playerState->viewangles, &pm->cmd);
		VectorClear(veh->m_pVehicle->m_vPrevRiderViewAngles);
		veh->m_pVehicle->m_vPrevRiderViewAngles[YAW] = AngleNormalize180(pm->ps->viewangles[YAW]);

		if (timeFrac < HYPERSPACE_TELEPORT_FRAC)
		{//haven't gone through yet
			if (matchedAxes < 3)
			{//not facing the right dir yet
				//keep hyperspace time up to date
				veh->playerState->hyperSpaceTime += pml.msec;
			}
			else if (!(veh->playerState->eFlags2 & EF2_HYPERSPACE))
			{//flag us as ready to hyperspace!
				veh->playerState->eFlags2 |= EF2_HYPERSPACE;
			}
		}
	}
}

#else //VEH_CONTROL_SCHEME_4

static void PM_VehFaceHyperspacePoint(const bgEntity_t* veh)
{
	if (!veh || !veh->m_pVehicle)
	{
		return;
	}
	const float timeFrac = (float)(pm->cmd.serverTime - veh->playerState->hyperSpaceTime) / HYPERSPACE_TIME;
	int matchedAxes = 0;

	pm->cmd.upmove = veh->m_pVehicle->m_ucmd.upmove = 127;
	pm->cmd.forwardmove = veh->m_pVehicle->m_ucmd.forwardmove = 0;
	pm->cmd.rightmove = veh->m_pVehicle->m_ucmd.rightmove = 0;

	const float turnRate = 90.0f * pml.frametime;
	for (int i = 0; i < 3; i++)
	{
		float aDelta = AngleSubtract(veh->playerState->hyperSpaceAngles[i], veh->m_pVehicle->m_vOrientation[i]);
		if (fabs(aDelta) < turnRate)
		{
			//all is good
			pm->ps->viewangles[i] = veh->playerState->hyperSpaceAngles[i];
			matchedAxes++;
		}
		else
		{
			aDelta = AngleSubtract(veh->playerState->hyperSpaceAngles[i], pm->ps->viewangles[i]);
			if (fabs(aDelta) < turnRate)
			{
				pm->ps->viewangles[i] = veh->playerState->hyperSpaceAngles[i];
			}
			else if (aDelta > 0)
			{
				if (i == YAW)
				{
					pm->ps->viewangles[i] = AngleNormalize360(pm->ps->viewangles[i] + turnRate);
				}
				else
				{
					pm->ps->viewangles[i] = AngleNormalize180(pm->ps->viewangles[i] + turnRate);
				}
			}
			else
			{
				if (i == YAW)
				{
					pm->ps->viewangles[i] = AngleNormalize360(pm->ps->viewangles[i] - turnRate);
				}
				else
				{
					pm->ps->viewangles[i] = AngleNormalize180(pm->ps->viewangles[i] - turnRate);
				}
			}
		}
	}

	PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);

	if (timeFrac < HYPERSPACE_TELEPORT_FRAC)
	{
		//haven't gone through yet
		if (matchedAxes < 3)
		{
			//not facing the right dir yet
			//keep hyperspace time up to date
			veh->playerState->hyperSpaceTime += pml.msec;
		}
		else if (!(veh->playerState->eFlags2 & EF2_HYPERSPACE))
		{
			//flag us as ready to hyperspace!
			veh->playerState->eFlags2 |= EF2_HYPERSPACE;
		}
	}
}

#endif //VEH_CONTROL_SCHEME_4

void bg_vehicle_adjust_b_box_for_orientation(const Vehicle_t* veh, vec3_t origin, vec3_t mins, vec3_t maxs,
	const int clientNum, const int tracemask,
	void (*local_trace)(trace_t* results, const vec3_t start,
		const vec3_t minimum_mins, const vec3_t maximum_maxs,
		const vec3_t end, int passEntityNum,
		int content_mask))
{
	if (!veh
		|| !veh->m_pVehicleInfo->length
		|| !veh->m_pVehicleInfo->width
		|| !veh->m_pVehicleInfo->height)
		//|| veh->m_LandTrace.fraction < 1.0f )
	{
		return;
	}
	if (veh->m_pVehicleInfo->type != VH_FIGHTER
		//&& veh->m_pVehicleInfo->type != VH_SPEEDER
		&& veh->m_pVehicleInfo->type != VH_FLIER)
	{
		//only those types of vehicles have dynamic bboxes, the rest just use a static bbox
		VectorSet(maxs, veh->m_pVehicleInfo->width / 2.0f, veh->m_pVehicleInfo->width / 2.0f,
			veh->m_pVehicleInfo->height + DEFAULT_MINS_2);
		VectorSet(mins, veh->m_pVehicleInfo->width / -2.0f, veh->m_pVehicleInfo->width / -2.0f, DEFAULT_MINS_2);
		return;
	}
	matrix3_t axis = { 0 };
	vec3_t point[8] = { 0 }, newMins = { 0 }, newMaxs = { 0 };
	trace_t trace = { 0 };

	AnglesToAxis(veh->m_vOrientation, axis);
	VectorMA(origin, veh->m_pVehicleInfo->length / 2.0f, axis[0], point[0]);
	VectorMA(origin, -veh->m_pVehicleInfo->length / 2.0f, axis[0], point[1]);
	//extrapolate each side up and down
	VectorMA(point[0], veh->m_pVehicleInfo->height / 2.0f, axis[2], point[0]);
	VectorMA(point[0], -veh->m_pVehicleInfo->height, axis[2], point[2]);
	VectorMA(point[1], veh->m_pVehicleInfo->height / 2.0f, axis[2], point[1]);
	VectorMA(point[1], -veh->m_pVehicleInfo->height, axis[2], point[3]);

	VectorMA(origin, veh->m_pVehicleInfo->width / 2.0f, axis[1], point[4]);
	VectorMA(origin, -veh->m_pVehicleInfo->width / 2.0f, axis[1], point[5]);
	//extrapolate each side up and down
	VectorMA(point[4], veh->m_pVehicleInfo->height / 2.0f, axis[2], point[4]);
	VectorMA(point[4], -veh->m_pVehicleInfo->height, axis[2], point[6]);
	VectorMA(point[5], veh->m_pVehicleInfo->height / 2.0f, axis[2], point[5]);
	VectorMA(point[5], -veh->m_pVehicleInfo->height, axis[2], point[7]);
	/*
		VectorMA( origin, veh->m_pVehicleInfo->height/2.0f, axis[2], point[4] );
		VectorMA( origin, -veh->m_pVehicleInfo->height/2.0f, axis[2], point[5] );
		*/
		//Now inflate a bbox around these points
	VectorCopy(origin, newMins);
	VectorCopy(origin, newMaxs);
	for (int cur_axis = 0; cur_axis < 3; cur_axis++)
	{
		for (int i = 0; i < 8; i++)
		{
			if (point[i][cur_axis] > newMaxs[cur_axis])
			{
				newMaxs[cur_axis] = point[i][cur_axis];
			}
			else if (point[i][cur_axis] < newMins[cur_axis])
			{
				newMins[cur_axis] = point[i][cur_axis];
			}
		}
	}
	VectorSubtract(newMins, origin, newMins);
	VectorSubtract(newMaxs, origin, newMaxs);
	//now see if that's a valid way to be
	if (local_trace)
	{
		local_trace(&trace, origin, newMins, newMaxs, origin, clientNum, tracemask);
	}
	else
	{
		//don't care about solid stuff then
		trace.startsolid = trace.allsolid = 0;
	}
	if (!trace.startsolid && !trace.allsolid)
	{
		//let's use it!
		VectorCopy(newMins, mins);
		VectorCopy(newMaxs, maxs);
	}
	//else: just use the last one, I guess...?
	//FIXME: make it as close as possible?  Or actually prevent the change in m_vOrientation?  Or push away from anything we hit?
}

/*
================
PmoveSingle

================
*/
extern int BG_EmplacedView(vec3_t base_angles, vec3_t angles, float* new_yaw, float constraint);
extern qboolean BG_FighterUpdate(Vehicle_t* p_veh, const usercmd_t* pUcmd, vec3_t trMins, vec3_t trMaxs, float gravity, void (*traceFunc)
	(trace_t* results, const vec3_t start, const vec3_t lmins, const vec3_t lmaxs, const vec3_t end, int passEntityNum, int content_mask)); //FighterNPC.c

#define JETPACK_HOVER_HEIGHT	64

//#define _TESTING_VEH_PREDICTION

static void PM_MoveForKata(usercmd_t* ucmd)
{
	if (pm->ps->legsAnim == BOTH_A7_SOULCAL
		&& pm->ps->saberMove == LS_STAFF_SOULCAL)
	{
		//forward spinning staff attack
		ucmd->upmove = 0;

		if (PM_CanRollFromSoulCal(pm->ps))
		{
			ucmd->upmove = -127;
			ucmd->rightmove = 0;
			if (ucmd->forwardmove < 0)
			{
				ucmd->forwardmove = 0;
			}
		}
		else
		{
			ucmd->rightmove = 0;
			//FIXME: don't slide off people/obstacles?
			if (pm->ps->legsTimer >= 2750)
			{
				//not at end
				//push forward
				ucmd->forwardmove = 64;
			}
			else
			{
				ucmd->forwardmove = 0;
			}
		}
		if (pm->ps->legsTimer >= 2650
			&& pm->ps->legsTimer < 2850)
		{
			//the jump
			if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
			{
				//still on ground?
				//jump!
				pm->ps->velocity[2] = 250;
				pm->ps->fd.forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height
				PM_AddEvent(EV_JUMP);
			}
		}
	}
	else if (pm->ps->legsAnim == BOTH_A2_SPECIAL || pm->ps->legsAnim == BOTH_GRIEVOUS_SPIN)
	{
		//medium kata
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
		if (pm->ps->legsTimer < 2700 && pm->ps->legsTimer > 2300)
		{
			pm->cmd.forwardmove = 127;
		}
		else if (pm->ps->legsTimer < 900 && pm->ps->legsTimer > 500)
		{
			pm->cmd.forwardmove = 127;
		}
		else
		{
			pm->cmd.forwardmove = 0;
		}
	}
	else if (pm->ps->legsAnim == BOTH_A3_SPECIAL)
	{
		//strong kata
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
		if (pm->ps->legsTimer < 1700 && pm->ps->legsTimer > 1000)
		{
			pm->cmd.forwardmove = 127;
		}
		else
		{
			pm->cmd.forwardmove = 0;
		}
	}
	else if (pm->ps->legsAnim == BOTH_A4_SPECIAL)
	{
		//palpatine spin
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
		if (pm->ps->legsTimer < 1700 && pm->ps->legsTimer > 1000)
		{
			pm->cmd.forwardmove = 127;
		}
		else
		{
			pm->cmd.forwardmove = 0;
		}
	}
	else if (pm->ps->legsAnim == BOTH_A5_SPECIAL)
	{
		//palpatine spin
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
		if (pm->ps->legsTimer < 1700 && pm->ps->legsTimer > 1000)
		{
			pm->cmd.forwardmove = 127;
		}
		else
		{
			pm->cmd.forwardmove = 0;
		}
	}
	else
	{
		pm->cmd.forwardmove = 0;
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
	}
}

extern qboolean PM_InAmputateMove(int anim);

// Force Repulse charge (2026-10-12, DH: as The Force Unleashed): the charging player rises smoothly (g_repulseHoverHeight)
// off the ground and hovers there, no gravity, no walking. Here in pmove (from the networked forcePowersActive bit, which
// in MP is set only while charging) so the client predicts the float; the push (w_force.c) clears the bit, gravity is back.
// g_repulseHoverHeight: server cvar sent to the clients (CVAR_SYSTEMINFO) so the prediction matches; 24 - 128, default 80
extern vmCvar_t g_repulseHoverHeight;
static void PM_RepulseHover(void)
{
	trace_t tr = { 0 };
	vec3_t end = { 0 };

	if (!(pm->ps->fd.forcePowersActive & 1 << FP_REPULSE) || pm->ps->stats[STAT_HEALTH] <= 0 || pm->ps->m_iVehicleNum)
	{
		return;
	}
	VectorCopy(pm->ps->origin, end);
	// SJE: the feet box (pm->mins / maxs are only set later this frame, PM_CheckDuck: here they were still empty, so
	// a player on the floor measured 24 up, rose at 68 - under the ground check's 100 kick-off - and never left the floor)
	static const vec3_t hoverMins = { -15.0f, -15.0f, -24.0f }, hoverMaxs = { 15.0f, 15.0f, 0.0f };
	const float hoverHeight = Com_Clamp(24.0f, 128.0f, g_repulseHoverHeight.value);
	end[2] -= hoverHeight + 8.0f;
	pm->trace(&tr, pm->ps->origin, hoverMins, hoverMaxs, end, pm->ps->clientNum, pm->tracemask & ~CONTENTS_BODY);
	// (world only: a body in the box made the trace start solid, fraction 0 read as "on the floor", and he shot up for good)
	const float height = tr.startsolid || tr.allsolid ? hoverHeight : tr.fraction * (hoverHeight + 8.0f);

	pm->ps->gravity = 0;
	pm->ps->velocity[0] = pm->ps->velocity[1] = 0.0f;
	// up while below the hover height (slowing down as he gets there), then still
	pm->ps->velocity[2] = height < hoverHeight ? (hoverHeight - height) * 3.0f + 20.0f : 0.0f;
	pm->cmd.forwardmove = pm->cmd.rightmove = pm->cmd.upmove = 0;
}

//SS_BLASTER (2026-10-14)===================================================================
// Saber in the right hand, a bryar pistol in the left hand (visual only, not an inventory weapon). Predicted here:
// alt attack fires (torso BOTH_FORCELIGHTNING, clip in ps->ammo[SABERBLASTER_CLIP_SLOT] = shots used), alt attack +
// attack reloads, no saber throw / kata. The server spawns the bolt on EV_SABERBLASTER (g_active.c ClientEvents).
qboolean pm_saberBlasterAlt = qfalse; // walk + dash held this pmove (not a reload), read by PM_SaberLocked (bg_saber.c)
static qboolean pm_saberBlasterReload = qfalse;
// the shot leaves the pistol once the gun arm is out (SABERBLASTER_AIM_RAISE, item 404; was the 6th frame of
// BOTH_FORCELIGHTNING), not as the anim starts (2026-10-15). Predicted: SBE_FIRE goes out on the pmove where weaponTime (set to the bryar's
// fireTime as the shot starts) passes fireTime - the delay; pm_saberBlasterPrevWeaponTime = weaponTime as this pmove began
static int pm_saberBlasterPrevWeaponTime = 0;
// the charged shot (Jace 2026-10-31, replaces the 2026-10-30 arm delay): walk + dash fire on release - a tap a normal
// shot; held past SABERBLASTER_CHARGE_START the left arm holds out (BOTH_FORCEGRIP_HOLD) and the shot charges
// (bryar glow + charge sound), full at SABERBLASTER_CHARGE_FULL; attack while they are held reloads and drops the shot.
// Outside a saberlock ps->weaponChargeTime is the hold start (0 = not held, -1 = dropped until walk + dash go up); it
// goes out as entityState constantLight, so other clients see the charge too
static int pm_saberBlasterRelease = -1; // walk + dash went up this pmove: the shot's charge level (0 = normal), -1 = none
static int pm_saberBlasterHeld = 0; // ms walk + dash have been held this pmove (0 = not held / dropped)

// the level of a shot held this long (0 = a normal shot), no more than the clip has left to pay for it
int BG_SaberBlasterChargeLevel(const int held, const int clip_used)
{
	if (held < SABERBLASTER_CHARGE_START)
	{
		return 0;
	}
	int level = 1 + (held - SABERBLASTER_CHARGE_START) * (SABERBLASTER_CHARGE_LEVELS - 1)
		/ (SABERBLASTER_CHARGE_FULL - SABERBLASTER_CHARGE_START);
	if (level > SABERBLASTER_CHARGE_LEVELS)
	{
		level = SABERBLASTER_CHARGE_LEVELS;
	}
	const int left = SABERBLASTER_CLIP_SIZE - clip_used;
	if (level > left - 1)
	{
		level = left - 1; // the shot itself + 1 a level
	}
	return level > 0 ? level : 0;
}

// item 404: a shot / charge anim of SS_BLASTER (see SABERBLASTER_AIM_RAISE); charge_start = ps weaponChargeTime /
// entityState constantLight
qboolean BG_SaberBlasterAimAnim(const int torso_anim, const int weapon, const int saber_anim_level, const int charge_start)
{
	return weapon == WP_SABER && saber_anim_level == SS_BLASTER
		&& (torso_anim == BOTH_FORCELIGHTNING || torso_anim == BOTH_FORCELIGHTNING_RELEASE
			|| torso_anim == BOTH_FORCEGRIP_HOLD && charge_start > 0)
		? qtrue
		: qfalse;
}

// the anim the torso shows: its legs anim in place of a shot / charge anim (item 404)
int BG_SaberBlasterTorsoAnim(const int torso_anim, const int legs_anim, const int weapon, const int saber_anim_level,
	const int charge_start)
{
	return BG_SaberBlasterAimAnim(torso_anim, weapon, saber_anim_level, charge_start) ? legs_anim : torso_anim;
}

static int PM_SaberBlasterFireDelay(void)
{
	int delay = SABERBLASTER_AIM_RAISE; // item 404: the gun arm out (was the 6th frame of BOTH_FORCELIGHTNING)

	if (delay > weaponData[WP_BRYAR_PISTOL].fireTime - 50)
	{
		delay = weaponData[WP_BRYAR_PISTOL].fireTime - 50;
	}
	return delay > 0 ? delay : 0;
}

static qboolean PM_SaberBlasterActive(void)
{
	// SS_BLASTER (Jace 2026-10-29): only with the saber on; saber off = the pistol is holstered
	return pm->ps->weapon == WP_SABER && pm->ps->fd.saberAnimLevel == SS_BLASTER && pm->ps->saberHolstered != 2 ? qtrue : qfalse;
}

static void PM_SaberBlasterFilterCmd(void)
{
	const qboolean is_Ready_to_Reload = ((pm->cmd.buttons & BUTTON_WALKING) && (pm->cmd.buttons & BUTTON_DASH)) ? qtrue : qfalse;

	pm_saberBlasterAlt = qfalse;
	pm_saberBlasterReload = qfalse;
	pm_saberBlasterRelease = -1;
	pm_saberBlasterHeld = 0;
	pm_saberBlasterPrevWeaponTime = pm->ps->weaponTime;

	if (!PM_SaberBlasterActive() || pm->ps->weaponstate == WEAPON_RAISING || pm->ps->weaponstate == WEAPON_DROPPING)
	{
		if (pm->ps->weapon == WP_SABER && pm->ps->saberLockTime < pm->cmd.serverTime)
		{
			pm->ps->weaponChargeTime = 0; // no stale hold (a gun's charge start) fires a shot later
		}
		return;
	}

	const qboolean alt = is_Ready_to_Reload;
	const qboolean reload = alt && pm->cmd.buttons & BUTTON_ATTACK ? qtrue : qfalse;

	if (reload)
	{
		// alt attack + attack reloads the pistol instead of a kata
		// SS_BLASTER (2026-10-24): test the reload flag, not the button (it is cleared here)
		pm_saberBlasterReload = qtrue;
		pm->cmd.buttons &= ~BUTTON_ATTACK;
	}
	// alt attack belongs to the pistol: no saber throw in this style
	pm->cmd.buttons &= ~BUTTON_BOTSABERTHROW;

	if (pm->ps->saberLockTime >= pm->cmd.serverTime)
	{
		// in a saberlock weaponChargeTime is PM_SaberLocked's charge start (bg_saber.c): walk + dash held charge the
		// lock shot. A hold dropped by a reload doesn't block it (-1 would read as a finished charge there); a charge
		// already going as the lock starts carries on into it
		if (pm->ps->weaponChargeTime < 0)
		{
			pm->ps->weaponChargeTime = 0;
		}
		pm_saberBlasterAlt = alt && !reload ? qtrue : qfalse;
		return;
	}

	if (!alt)
	{
		if (pm->ps->weaponChargeTime > 0 && pm->ps->weaponChargeTime <= pm->cmd.serverTime)
		{
			// walk + dash went up: the shot goes, charged if they were held long enough
			pm_saberBlasterRelease = BG_SaberBlasterChargeLevel(pm->cmd.serverTime - pm->ps->weaponChargeTime,
				pm->ps->ammo[SABERBLASTER_CLIP_SLOT]);
		}
		pm->ps->weaponChargeTime = 0;
		return;
	}

	if (reload)
	{
		pm->ps->weaponChargeTime = -1; // the shot is dropped until walk + dash go up
		return;
	}
	if (pm->ps->weaponChargeTime < 0)
	{
		return;
	}
	if (!pm->ps->weaponChargeTime)
	{
		if (pm->ps->weaponTime > 0)
		{
			return; // still busy (the last shot, a swing): the hold starts once he is free
		}
		pm->ps->weaponChargeTime = pm->cmd.serverTime; // walk + dash just went down
	}
	pm_saberBlasterAlt = qtrue;
	pm_saberBlasterHeld = pm->cmd.serverTime - pm->ps->weaponChargeTime;
}

static void WP_SaberBlasterThink(void)
{
	// a shot started earlier goes now, its arm fully out - unless he was knocked down / killed / the anim was cut
	if (PM_SaberBlasterActive()
		&& pm->ps->torsoAnim == BOTH_FORCELIGHTNING
		&& pm->ps->stats[STAT_HEALTH] > 0
		&& pm->ps->pm_type != PM_DEAD
		&& !PM_InKnockDown(pm->ps))
	{
		const int delay = PM_SaberBlasterFireDelay();
		const int fire_at = weaponData[WP_BRYAR_PISTOL].fireTime - delay;

		if (delay > 0 && pm_saberBlasterPrevWeaponTime > fire_at && pm->ps->weaponTime <= fire_at)
		{
			PM_AddEventWithParm(EV_SABERBLASTER, SBE_FIRE);
		}
	}

	if (!PM_SaberBlasterActive()
		|| pm->ps->weaponTime > 0
		|| pm->ps->saberLockTime >= pm->cmd.serverTime //the lock is handled in PM_SaberLocked
		|| pm->ps->saberInFlight
		|| pm->ps->pm_type == PM_DEAD
		|| pm->ps->stats[STAT_HEALTH] <= 0
		|| PM_InKnockDown(pm->ps))
	{
		return;
	}

	if (pm_saberBlasterReload)
	{
		if (pm->ps->ammo[SABERBLASTER_CLIP_SLOT] > 0)
		{
			pm->ps->ammo[SABERBLASTER_CLIP_SLOT] = 0;
			if (pm_entSelf && BG_HasAnimation(pm_entSelf->localAnimIndex, BOTH_RELOAD))
			{
				PM_SetAnim(SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
				pm->ps->torsoTimer = SABERBLASTER_RELOAD_TIME;
			}
			pm->ps->weaponTime = SABERBLASTER_RELOAD_TIME;
			PM_AddEventWithParm(EV_SABERBLASTER, SBE_RELOAD);
		}
		return;
	}

	if (pm_saberBlasterAlt)
	{
		// held: once it is a charged shot the arm holds out, aiming the pistol, while it charges
		if (BG_SaberBlasterChargeLevel(pm_saberBlasterHeld, pm->ps->ammo[SABERBLASTER_CLIP_SLOT]) > 0
			&& pm->ps->saberBlocked == BLOCKED_NONE)
		{
			if (pm_saberBlasterHeld - pml.msec < SABERBLASTER_CHARGE_START)
			{
				PM_AddEventWithParm(EV_SABERBLASTER, SBE_CHARGE); // the charge starts: its sound
			}
			PM_SetAnim(SETANIM_TORSO, BOTH_FORCEGRIP_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->torsoTimer = 150;
		}
		return;
	}

	if (pm_saberBlasterRelease < 0)
	{
		return;
	}

	if (pm->ps->ammo[SABERBLASTER_CLIP_SLOT] >= SABERBLASTER_CLIP_SIZE)
	{
		// empty clip: click
		pm->ps->weaponTime = 500;
		PM_AddEventWithParm(EV_SABERBLASTER, SBE_EMPTY);
		return;
	}

	pm->ps->saberBlocked = BLOCKED_NONE;
	if (pm_saberBlasterRelease > 0)
	{
		// a charged shot: the arm is already out, it goes at once and costs 1 + its level
		pm->ps->ammo[SABERBLASTER_CLIP_SLOT] += 1 + pm_saberBlasterRelease;
		if (pm->ps->ammo[SABERBLASTER_CLIP_SLOT] > SABERBLASTER_CLIP_SIZE)
		{
			pm->ps->ammo[SABERBLASTER_CLIP_SLOT] = SABERBLASTER_CLIP_SIZE;
		}
		PM_SetAnim(SETANIM_TORSO, BOTH_FORCELIGHTNING_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
		pm->ps->weaponTime = weaponData[WP_BRYAR_PISTOL].fireTime;
		pm->ps->torsoTimer = pm->ps->weaponTime;
		PM_AddEventWithParm(EV_SABERBLASTER, SBE_CHARGED1 + pm_saberBlasterRelease - 1);
		return;
	}

	pm->ps->ammo[SABERBLASTER_CLIP_SLOT]++;
	PM_SetAnim(SETANIM_TORSO, BOTH_FORCELIGHTNING, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
	pm->ps->weaponTime = weaponData[WP_BRYAR_PISTOL].fireTime;
	pm->ps->torsoTimer = pm->ps->weaponTime;
	if (PM_SaberBlasterFireDelay() <= 0)
	{
		PM_AddEventWithParm(EV_SABERBLASTER, SBE_FIRE);
	}
	// else: SBE_FIRE once the gun arm is out (PM_SaberBlasterFireDelay) (top of this function, a later pmove)
}

// BOTH_WIND, as SP (bg_panimate.cpp TorsoAgainstWindTest): a client standing still outside in a strong gust,
// facing into it, braces against it with the torso. Runs after PM_Weapon, so it wins over the idle weapon pose, and
// puts that pose back when the gust is over.
// The wind is the server's weather at the move's time (bg_weather.c BG_WeatherGust: the changing winds are a function of
// the server time), so the server and the client predicting its own move agree, and a dedicated server has it too. It
// used to come from each machine's own renderer (WE_GetWindGust): the host's gusts decided what everybody saw, each
// client predicted its own brace from its own random gusts, a dedicated server had none.
// g_windAnim 0 = off (systeminfo: the clients have the server's value).
static qboolean PM_WindAnimOn(void)
{
	static int cacheTime = -1, cacheValue = 1;
	return BG_FrameCvarInt("g_windAnim", &cacheTime, &cacheValue, 1) > 0 ? qtrue : qfalse;
}

static qboolean PM_WindBraceTest(void)
{
	vec3_t windDir = { 0 }, fwd = { 0 }, angs = { 0 };
	qboolean brace = qfalse;

	if (pm->ps->clientNum < MAX_CLIENTS
		&& pm->ps->pm_type == PM_NORMAL
		&& pm->ps->stats[STAT_HEALTH] > 0
		&& pm->ps->groundEntityNum != ENTITYNUM_NONE
		&& !pm->ps->m_iVehicleNum
		&& !pm->cmd.forwardmove && !pm->cmd.rightmove && !pm->cmd.upmove
		&& !(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_BLOCK))
		&& pm->ps->weaponTime <= 0
		&& pm->ps->torsoTimer <= 0
		// not during a force hand anim (push, pull, mind trick, grip / lightning held, held by a grip, a taunt...): PM_Weapon
		// plays it from forceHandExtend - the brace's hold ate it, and the torso stayed in BOTH_WIND
		&& pm->ps->forceHandExtend == HANDEXTEND_NONE
		&& !(pm->ps->PlayerEffectFlags & (1 << PEF_SPRINTING | 1 << PEF_WEAPONSPRINTING))
		&& !(pm->ps->communicatingflags & 1 << CF_AIMINGGUN)
		&& !(pm->ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
		&& (pm->ps->weapon != WP_SABER || pm->ps->saberMove == LS_READY || pm->ps->saberMove == LS_NONE)
		// SP 8e267d8: not with the blade lit (SP MD / MDA mode, which MP always plays): the brace pose took the place of
		// the saber stance for as long as he faced the wind - the upper body stood still with the saber held up in one
		// hand. Saber off and other weapons brace as before
		&& (pm->ps->weapon != WP_SABER || BG_SabersOff(pm->ps))
		&& pm->animations && pm->animations[BOTH_WIND].numFrames > 0
		&& PM_WindAnimOn()
		&& BG_WeatherGust(pm->ps->origin, pm->cmd.serverTime, pm->ps->clientNum, windDir))
	{
		VectorSet(angs, 0.0f, pm->ps->viewangles[YAW], 0.0f);
		AngleVectors(angs, fwd, NULL, NULL);
		brace = -DotProduct(fwd, windDir) > 0.65f ? qtrue : qfalse;	// facing into the wind
	}
	return brace;
}

static void PM_TorsoAgainstWind(void)
{
	const qboolean brace = PM_WindBraceTest();

	if (brace)
	{
		if (pm->ps->torsoAnim != BOTH_WIND)
		{
			PM_StartTorsoAnim(BOTH_WIND);
		}
	}
	else if (pm->ps->torsoAnim == BOTH_WIND && pm->ps->torsoTimer <= 0)
	{
		// the gust is over (or we moved): back to the idle pose
		if (pm->ps->weapon == WP_SABER)
		{
			PM_SetSaberMove(LS_READY);
		}
		else if (pm->ps->weapon == WP_MELEE)
		{
			PM_StartTorsoAnim(pm->ps->legsAnim);
		}
		else
		{
			PM_StartTorsoAnim(PM_GetWeaponReadyAnim());
		}
	}
}

extern void PM_DekaSyncTorso(void); //bg_panimate.c
static void PmoveSingle(pmove_t* pmove)
{
	qboolean stiffenedUp = qfalse;
	qboolean noAnimate = qfalse;
	int savedGravity = 0;
	qboolean slowMoFallGravity = qfalse; // SP PMF_SLOW_MO_FALL (force long leap): half gravity this pmove

	pm = pmove;

	if (pm->cmd.buttons & BUTTON_ATTACK && pm->cmd.buttons & BUTTON_USE_HOLDABLE)
	{
		pm->cmd.buttons &= ~BUTTON_ATTACK;
		pm->cmd.buttons &= ~BUTTON_USE_HOLDABLE;
	}
	if (pm->cmd.buttons & BUTTON_ALT_ATTACK && pm->cmd.buttons & BUTTON_USE_HOLDABLE)
	{
		pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
		pm->cmd.buttons &= ~BUTTON_USE_HOLDABLE;
	}

	if (pm->ps->emplacedIndex)
	{
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
		{
			//hackerrific.
			pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
			pm->cmd.buttons |= BUTTON_ATTACK;
		}
	}

	//set up these "global" bg ents
	pm_entSelf = PM_BGEntForNum(pm->ps->clientNum);
	if (!pm_entSelf)
	{
		// every client and NPC has one; the code below reads it without checking
		return;
	}
	if (pm->ps->m_iVehicleNum)
	{
		// a rider (player or NPC) has his vehicle's number, a vehicle its pilot's + 1 (MP only checked for players, so an
		// NPC rider got the entity before his vehicle and none of the riding anims: T-pose on t2_trip's swoops, DH 2026-11-23)
		if (pm->ps->clientNum < MAX_CLIENTS || pm_entSelf->s.NPC_class != CLASS_VEHICLE)
		{
			//player riding vehicle
			pm_entVeh = PM_BGEntForNum(pm->ps->m_iVehicleNum);
		}
		else
		{
			//vehicle with player pilot
			pm_entVeh = PM_BGEntForNum(pm->ps->m_iVehicleNum - 1);
		}
	}
	else
	{
		//no vehicle ent
		pm_entVeh = NULL;
	}

	gPMDoSlowFall = PM_DoSlowFall();

	PM_SaberBlasterFilterCmd(); // SS_BLASTER (2026-10-14)
	PM_CheckGunnerAimRelease(); // the aiming camera goes when walk + block are let go (2026-10-31)

	// this counter lets us debug movement problems with a journal
	// by setting a conditional breakpoint fot the previous frame
	c_pmove++;

	// clear results
	pm->numtouch = 0;
	pm->watertype = 0;
	pm->waterlevel = 0;

	if (PM_IsRocketTrooper())
	{
		//kind of nasty, don't let them crouch or anything if nonhumanoid (probably a rockettrooper)
		if (pm->cmd.upmove < 0)
		{
			pm->cmd.upmove = 0;
		}
	}

	if (pm->ps->pm_type == PM_FLOAT)
	{
		//You get no control over where you go in grip movement
		stiffenedUp = qtrue;
	}
	else if (pm->ps->eFlags & EF_DISINTEGRATION)
	{
		stiffenedUp = qtrue;
	}
	else if (PM_SaberLockBreakAnim(pm->ps->legsAnim)
		|| PM_SaberLockBreakAnim(pm->ps->torsoAnim)
		|| pm->ps->saberLockTime >= pm->cmd.serverTime)
	{
		//can't move or turn
		stiffenedUp = qtrue;
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
	}
	else if (pm->ps->saberMove == LS_A_BACK || pm->ps->saberMove == LS_A_BACK_CR ||
		pm->ps->saberMove == LS_A_BACKSTAB || pm->ps->saberMove == LS_A_BACKSTAB_B ||
		pm->ps->saberMove == LS_A_FLIP_STAB || pm->ps->saberMove == LS_A_FLIP_SLASH ||
		pm->ps->saberMove == LS_DUAL_LR || pm->ps->saberMove == LS_DUAL_FB
		// SS_BLASTER (2026-10-31): its jump attack is the flip-over stab: the same turn in the air
		|| pm->ps->saberMove == LS_A_JUMP_T__B_ && pm->ps->legsAnim == BOTH_JUMPFLIPSTABDOWN)
	{
		// this pmove's step: pml.frametime is only set further down, so it still held the previous pmove's - on the
		// server often a bot's or an NPC's (50 ms). The server turned the flip about three times as fast as the
		// client's prediction (16 ms steps), and the camera jumped back at every snapshot.
		const float flipTurnStep = Com_Clampi(1, 200, pm->cmd.serverTime - pm->ps->commandTime) * 0.001f;

		if (pm->ps->fd.saberAnimLevel == SS_FAST || pm->ps->fd.saberAnimLevel == SS_TAVION)
		{
			if (pm->ps->legsAnim == BOTH_JUMPFLIPSTABDOWN)
			{ //flipover fast stance attack
				if (pm->ps->legsTimer < 1600 && pm->ps->legsTimer > 900)
				{
					pm->ps->viewangles[YAW] += flipTurnStep * 180.0f;
					PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
				}
			}
		}
		else
		{
			if ((pm->ps->legsAnim == BOTH_JUMPFLIPSTABDOWN && pm->ps->legsTimer < 1600 && pm->ps->legsTimer > 1150)
				|| (pm->ps->legsAnim == BOTH_JUMPFLIPSLASHDOWN1 && pm->ps->legsTimer < 1600 && pm->ps->legsTimer > 900))
			{ //flipover medium stance attack
				pm->ps->viewangles[YAW] += pml.frametime * 180.0f;
				PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
			}
		}
		stiffenedUp = qtrue;
	}
	else if (pm->ps->legsAnim == BOTH_A2_STABBACK1 ||
		pm->ps->legsAnim == BOTH_A2_STABBACK1B ||
		pm->ps->legsAnim == BOTH_ATTACK_BACK ||
		pm->ps->legsAnim == BOTH_CROUCHATTACKBACK1 ||
		pm->ps->legsAnim == BOTH_FORCELEAP2_T__B_ ||
		pm->ps->legsAnim == BOTH_FORCELEAP_PALP ||
		pm->ps->legsAnim == BOTH_JUMPFLIPSTABDOWN ||
		pm->ps->legsAnim == BOTH_JUMPFLIPSLASHDOWN1)
	{
		stiffenedUp = qtrue;
	}
	else if (pm->ps->legsAnim == BOTH_ROLL_STAB)
	{
		stiffenedUp = qtrue;
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
	}
	else if (pm->ps->heldByClient)
	{
		stiffenedUp = qtrue;
	}
	else if (PM_KickMove(pm->ps->saberMove) || PM_KickingAnim(pm->ps->legsAnim))
	{
		stiffenedUp = qtrue;
		if (pm->ps->legsTimer <= 0)
		{
			//done?  be immeditately ready to do an attack
			pm->ps->saberMove = LS_READY;
		}
	}
	else if (PM_InGrappleMove(pm->ps->torsoAnim))
	{
		stiffenedUp = qtrue;
	}
	else if (pm->ps->saberMove == LS_STABDOWN_DUAL ||
		pm->ps->saberMove == LS_STABDOWN_STAFF ||
		pm->ps->saberMove == LS_STABDOWN_BACKHAND ||
		pm->ps->saberMove == LS_STABDOWN)
	{
		//FIXME: need to only move forward until we bump into our target...?
		if (pm->ps->legsTimer < 800)
		{
			//freeze movement near end of anim
			stiffenedUp = qtrue;
			PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
		}
		else
		{
			//force forward til then
			pm->cmd.rightmove = 0;
			pm->cmd.upmove = 0;
			pm->cmd.forwardmove = 64;
		}
	}
	else if (pm->ps->saberMove == LS_PULL_ATTACK_STAB || pm->ps->saberMove == LS_PULL_ATTACK_SWING)
	{
		stiffenedUp = qtrue;
	}
	else if (PM_SaberInKata(pm->ps->saberMove) ||
		PM_InKataAnim(pm->ps->torsoAnim) ||
		PM_InKataAnim(pm->ps->legsAnim))
	{
		PM_MoveForKata(&pm->cmd);
	}
	else if (BG_FullBodyTauntAnim(pm->ps->legsAnim))
	{
		if (pm->cmd.buttons & BUTTON_ATTACK
			|| pm->cmd.buttons & BUTTON_ALT_ATTACK
			|| pm->cmd.buttons & BUTTON_FORCEPOWER
			|| pm->cmd.buttons & BUTTON_FORCEGRIP
			|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
			|| pm->cmd.buttons & BUTTON_FORCE_DRAIN
			|| pm->cmd.buttons & BUTTON_BLOCK
			|| pm->cmd.buttons & BUTTON_KICK
			|| pm->cmd.buttons & BUTTON_USE
			|| pm->cmd.buttons & BUTTON_DASH
			|| pm->cmd.rightmove
			|| pm->cmd.upmove
			|| pm->cmd.forwardmove)
		{
			//stop the anim
			if (pm->ps->legsAnim == BOTH_MEDITATE)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_MEDITATE_END, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (pm->ps->legsAnim == BOTH_MEDITATE1)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_MEDITATE_END1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				pm->ps->legsTimer = pm->ps->torsoTimer = 0;
			}
		}
		else
		{
			if (pm->ps->legsAnim == BOTH_MEDITATE)
			{
				if (pm->ps->legsTimer < 100)
				{
					pm->ps->legsTimer = 100;
				}
			}
			if (pm->ps->legsAnim == BOTH_MEDITATE1)
			{
				if (pm->ps->legsTimer < 100)
				{
					pm->ps->legsTimer = 100;
				}
			}
			if (pm->ps->legsTimer > 0 || pm->ps->torsoTimer > 0)
			{
				stiffenedUp = qtrue;
				PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
				pm->cmd.rightmove = 0;
				pm->cmd.upmove = 0;
				pm->cmd.forwardmove = 0;
				pm->cmd.buttons = 0;
			}
		}
	}
	else if (pm->ps->legsAnim == BOTH_MEDITATE_END && pm->ps->legsTimer > 0)
	{
		stiffenedUp = qtrue;
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
		pm->cmd.forwardmove = 0;
		pm->cmd.buttons = 0;
	}
	else if (pm->ps->legsAnim == BOTH_MEDITATE_END1 && pm->ps->legsTimer > 0)
	{
		stiffenedUp = qtrue;
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
		pm->cmd.forwardmove = 0;
		pm->cmd.buttons = 0;
	}
	else if ((pm->ps->legsAnim == BOTH_FORCELAND1 || pm->ps->legsAnim == BOTH_FORCELAND1_VADER) ||
		pm->ps->legsAnim == BOTH_FORCELANDBACK1 ||
		pm->ps->legsAnim == BOTH_FORCELANDRIGHT1 ||
		pm->ps->legsAnim == BOTH_FORCELANDLEFT1)
	{
		//can't move while in a force land
		stiffenedUp = qtrue;
	}
	//EMOTE SYSTEM
	else if (BG_FullBodyEmoteAnim(pm->ps->torsoAnim))
	{
		if (pm->cmd.buttons & BUTTON_ATTACK
			|| pm->cmd.buttons & BUTTON_ALT_ATTACK
			|| pm->cmd.buttons & BUTTON_FORCEPOWER
			|| pm->cmd.buttons & BUTTON_FORCEGRIP
			|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
			|| pm->cmd.buttons & BUTTON_FORCE_DRAIN
			|| pm->cmd.buttons & BUTTON_BLOCK
			|| pm->cmd.buttons & BUTTON_KICK
			|| pm->cmd.buttons & BUTTON_USE
			|| pm->cmd.buttons & BUTTON_DASH
			|| pm->cmd.rightmove
			|| pm->cmd.upmove
			|| pm->cmd.forwardmove)
		{
			//stop the anim
			if (pm->ps->torsoAnim == PLAYER_SURRENDER_START)
			{
				PM_SetAnim(SETANIM_TORSO, PLAYER_SURRENDER_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				pm->ps->legsTimer = pm->ps->torsoTimer = 0;
			}
		}
		else
		{
			if (pm->ps->torsoAnim == PLAYER_SURRENDER_START)
			{
				if (pm->ps->torsoTimer < 100)
				{
					pm->ps->legsTimer = 100;
				}
			}
			if (pm->ps->legsTimer > 0 || pm->ps->torsoTimer > 0)
			{
				stiffenedUp = qtrue;
				PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
				pm->cmd.rightmove = 0;
				pm->cmd.upmove = 0;
				pm->cmd.forwardmove = 0;
				pm->cmd.buttons = 0;
			}
		}
	}
	else if (pm->ps->torsoAnim == PLAYER_SURRENDER_STOP && pm->ps->torsoTimer > 0)
	{
		stiffenedUp = qtrue;
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
		pm->cmd.forwardmove = 0;
		pm->cmd.buttons = 0;
	} //stiffenedup
	else if (!in_camera && (PM_SaberInAttack(pm->ps->saberMove)
		|| PM_SaberInSpecialAttack(pm->ps->torsoAnim)
		|| PM_SpinningSaberAnim(pm->ps->legsAnim)
		|| PM_SaberInStart(pm->ps->saberMove)
		|| PM_SaberInMassiveBounce(pm->ps->torsoAnim) && pm->ps->torsoTimer))
	{
		//attacking or spinning (or, if player, starting an attack)
#ifdef _GAME
		// bots stand still only for the special attacks (lunges, flips...); through normal swings, the transitions between
		// them (PM_SpinningSaberAnim counts those) and hit bounces they keep moving like the player (SP's player too) -
		// frozen in all of them they stuttered in saber fights
		if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT && PM_SaberInSpecialAttack(pm->ps->torsoAnim))
		{
			stiffenedUp = qtrue;
		}
#endif
	}
	else if (BG_FullBodyCowerAnim(pm->ps->torsoAnim))
	{
		if (pm->cmd.buttons & BUTTON_ATTACK
			|| pm->cmd.buttons & BUTTON_ALT_ATTACK
			|| pm->cmd.buttons & BUTTON_FORCEPOWER
			|| pm->cmd.buttons & BUTTON_FORCEGRIP
			|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
			|| pm->cmd.buttons & BUTTON_FORCE_DRAIN
			|| pm->cmd.buttons & BUTTON_BLOCK
			|| pm->cmd.buttons & BUTTON_KICK
			|| pm->cmd.buttons & BUTTON_USE
			|| pm->cmd.buttons & BUTTON_DASH
			|| pm->cmd.rightmove
			|| pm->cmd.upmove
			|| pm->cmd.forwardmove)
		{
			//stop the anim
			if (pm->ps->torsoAnim == BOTH_COWER1_START)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_COWER1_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (pm->ps->torsoAnim == BOTH_COWER1)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_COWER1_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				pm->ps->legsTimer = pm->ps->torsoTimer = 0;
			}
		}
		else
		{
			if (pm->ps->torsoAnim == BOTH_COWER1)
			{
				if (pm->ps->torsoTimer < 100)
				{
					pm->ps->legsTimer = 100;
				}
			}
			if (pm->ps->torsoAnim == BOTH_COWER1_START)
			{
				if (pm->ps->torsoTimer < 100)
				{
					pm->ps->legsTimer = 100;
				}
			}
			if (pm->ps->legsTimer > 0 || pm->ps->torsoTimer > 0)
			{
				stiffenedUp = qtrue;
				PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
				pm->cmd.rightmove = 0;
				pm->cmd.upmove = 0;
				pm->cmd.forwardmove = 0;
				pm->cmd.buttons = 0;
			}
		}
	}
	else if (pm->ps->torsoAnim == BOTH_COWER1_STOP && pm->ps->torsoTimer > 0)
	{
		stiffenedUp = qtrue;
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
		pm->cmd.forwardmove = 0;
		pm->cmd.buttons = 0;
	}
	// END EMOTE
	else if (pm->ps->saberMove == LS_GRIEVOUS_SPECIAL || pm->ps->legsAnim == BOTH_GRIEVOUS_SPIN)
	{
		stiffenedUp = qtrue;
	}
	else if (pm->ps->legsAnim == BOTH_GRIEVOUS_LUNGE)
	{
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
		if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
		{
			//hit the ground
			pm->cmd.forwardmove = 0;
		}
	}
	else if (PM_InLedgeMove(pm->ps->torsoAnim))
	{
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
	}

	if (pm->ps->saberMove == LS_A_LUNGE)
	{
		//can't move during lunge
		pm->cmd.rightmove = pm->cmd.upmove = 0;
		if (pm->ps->legsTimer > 500)
		{
			pm->cmd.forwardmove = 127;
		}
		else
		{
			pm->cmd.forwardmove = 0;
		}
	}

	if (pm->ps->saberMove == LS_A_JUMP_T__B_ || pm->ps->saberMove == LS_A_JUMP_PALP_)
	{
		//can't move during leap
		if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
		{
			//hit the ground
			pm->cmd.forwardmove = 0;
		}
	}

	if (pm->ps->legsAnim == BOTH_KISSER1LOOP ||
		pm->ps->legsAnim == BOTH_KISSEE1LOOP)
	{
		stiffenedUp = qtrue;
	}

	if (pm->ps->torsoAnim == BOTH_CONSOLE1 && pm->ps->torsoTimer == 0)
	{
		// The hold of the anim has run out: he is free again, and the torso goes with the legs, as SP
		// (PM_TorsoAnimation). With a weapon in hand its ready pose takes the torso out of the anim; one without a
		// weapon stayed in it and stood stiff for ever - the ugnaught of bespin_undercity works at his console, and
		// tricked he could not take the step to its switch (his script takes the hold off the anim first).
		if (pm->ps->weapon == WP_NONE)
		{
			PM_SetAnim(SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
		}
	}
	else if (pm->ps->torsoAnim == BOTH_CONSOLE1)
	{
		stiffenedUp = qtrue;
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
	}

	if (pm->ps->emplacedIndex)
	{
		// (a chair: back or jump gets him off, as SP; its seat is off the ground)
		if (pm->cmd.forwardmove < 0 || (PM_InEmplacedChair() ? pm->cmd.upmove > 0 : PM_GroundDistance() > 32.0f))
		{
			pm->ps->emplacedIndex = 0;
			pm->ps->saberHolstered = 0;
		}
		else
		{
			stiffenedUp = qtrue;
		}
	}

	if (pm->ps->legsAnim == BOTH_DODGE_HOLD_BL ||
		pm->ps->legsAnim == BOTH_DODGE_HOLD_BR ||
		pm->ps->legsAnim == BOTH_DODGE_HOLD_FL ||
		pm->ps->legsAnim == BOTH_DODGE_HOLD_L ||
		pm->ps->legsAnim == BOTH_DODGE_HOLD_R ||
		pm->ps->legsAnim == BOTH_DODGE_HOLD_FR)
	{
		//can't move while in a dodge
		stiffenedUp = qtrue;
	} // manualdodge
	else if (pm->ps->legsAnim == BOTH_DODGE_BL ||
		pm->ps->legsAnim == BOTH_DODGE_BR ||
		pm->ps->legsAnim == BOTH_DODGE_FL ||
		pm->ps->legsAnim == BOTH_DODGE_L ||
		pm->ps->legsAnim == BOTH_DODGE_R ||
		pm->ps->legsAnim == BOTH_DODGE_FR)
	{
		//can't move while in a dodge
		stiffenedUp = qtrue;
	}
	else if (pm->ps->legsAnim == BOTH_DODGE_MANUAL_BL ||
		pm->ps->legsAnim == BOTH_DODGE_MANUAL_BR ||
		pm->ps->legsAnim == BOTH_DODGE_MANUAL_FL ||
		pm->ps->legsAnim == BOTH_DODGE_MANUAL_L ||
		pm->ps->legsAnim == BOTH_DODGE_MANUAL_R ||
		pm->ps->legsAnim == BOTH_CROUCHDODGE ||
		pm->ps->legsAnim == BOTH_DODGE_MANUAL_FR)
	{
		//can't move while in a dodge
		stiffenedUp = qtrue;
	} // manualdodge
	else if (pm->ps->legsAnim == BOTH_MANUAL_BL ||
		pm->ps->legsAnim == BOTH_MANUAL_BR ||
		pm->ps->legsAnim == BOTH_MANUAL_FL ||
		pm->ps->legsAnim == BOTH_MANUAL_L ||
		pm->ps->legsAnim == BOTH_MANUAL_R ||
		pm->ps->legsAnim == BOTH_DODGE_B ||
		pm->ps->legsAnim == BOTH_MANUAL_FR)
	{
		//can't move while in a dodge
		stiffenedUp = qtrue;
	}
	else if (pm->ps->legsAnim == MELEE_STANCE_HOLD_BL ||
		pm->ps->legsAnim == MELEE_STANCE_HOLD_BR ||
		pm->ps->legsAnim == MELEE_STANCE_HOLD_LT ||
		pm->ps->legsAnim == MELEE_STANCE_HOLD_RT ||
		pm->ps->legsAnim == MELEE_STANCE_HOLD_T ||
		pm->ps->legsAnim == MELEE_STANCE_HOLD_B)
	{ //can't move while in a dodge
		stiffenedUp = qtrue;
	}
	else if (pm->ps->legsAnim == MELEE_STANCE_BL ||
		pm->ps->legsAnim == MELEE_STANCE_BR ||
		pm->ps->legsAnim == MELEE_STANCE_LT ||
		pm->ps->legsAnim == MELEE_STANCE_RT ||
		pm->ps->legsAnim == MELEE_STANCE_T ||
		pm->ps->legsAnim == MELEE_STANCE_B)
	{ //can't move while in a dodge
		stiffenedUp = qtrue;
	}
	else if (pm->cmd.buttons & BUTTON_GRAPPLE)
	{
		stiffenedUp = qtrue;
	}
	else if (PM_InAmputateMove(pm->ps->legsAnim))
	{
		//can't move
		stiffenedUp = qtrue;
	}

	if (pm->ps->weapon == WP_DISRUPTOR && pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		//not allowed to move while charging the disruptor
		if (pm->cmd.forwardmove ||
			pm->cmd.rightmove ||
			pm->cmd.upmove > 0)
		{
			//get out
			pm->ps->weaponstate = WEAPON_READY;
			pm->ps->weaponTime = 1000;
			PM_AddEventWithParm(EV_WEAPON_CHARGE, WP_DISRUPTOR); //cut the weapon charge sound
			pm->cmd.upmove = 0;
		}
	}
	else if (pm->ps->weapon == WP_DISRUPTOR && pm->ps->zoomMode == 1)
	{
		//can't jump
		if (pm->cmd.upmove > 0)
		{
			pm->cmd.upmove = 0;
		}
	}

	if (stiffenedUp)
	{
		pm->cmd.forwardmove = 0;
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
	}

	if (pm->ps->fd.forceGripCripple)
	{
		//don't let attack or alt attack if being gripped I guess
		pm->cmd.buttons &= ~BUTTON_ATTACK;
		pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
		pm->cmd.buttons &= ~BUTTON_GRAPPLE;
	}

	if (pm->ps->userInt3 == qtrue)
	{
		pm->cmd.buttons &= ~BUTTON_ATTACK;
		pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
		pm->cmd.buttons &= ~BUTTON_GRAPPLE;
	}

	pm_rollCmdAnim = -1;

	if (BG_InRoll(pm->ps, pm->ps->legsAnim))
	{
		//can't roll unless you're able to move normally
#ifdef _GAME
		if (!(dmflags.integer & DF_JK2ROLL))
#else
		if (!(cgs.dmflags & DF_JK2ROLL))
#endif
			PM_CmdForRoll(pm->ps, pm->ps->legsAnim, &pm->cmd);
		pm_rollCmdAnim = pm->ps->legsAnim; // (PM_Footsteps: pm->cmd holds the roll's move command in this move)
	}

	PM_CmdForSaberMoves(&pm->cmd);

	BG_AdjustClientSpeed(pm->ps, &pm->cmd, pm->cmd.serverTime);

	if (pm->ps->stats[STAT_HEALTH] <= 0)
	{
		pm->tracemask &= ~CONTENTS_BODY; // corpses can fly through bodies
		pm->tracemask |= CONTENTS_THINGBOX;
	}

	// make sure walking button is clear if they are running, to avoid
	// proxy no-footsteps cheats (players only: as SP, NPCs move with full cmd values and walk via ps->speed,
	// so clearing it here made them play run anims at walk speed)
	if (pm->ps->clientNum < MAX_CLIENTS && (abs(pm->cmd.forwardmove) > 64 || abs(pm->cmd.rightmove) > 64))
	{
		pm->cmd.buttons &= ~BUTTON_WALKING;
	}

	// set the talk balloon flag
	if (pm->cmd.buttons & BUTTON_TALK)
	{
		pm->ps->eFlags |= EF_TALK;
	}
	else
	{
		pm->ps->eFlags &= ~EF_TALK;
	}

	pm_cancelOutZoom = qfalse;
	if (pm->ps->weapon == WP_DISRUPTOR &&
		pm->ps->zoomMode == 1)
	{
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK &&
			!(pm->cmd.buttons & BUTTON_ATTACK) &&
			pm->ps->zoomLocked)
		{
			pm_cancelOutZoom = qtrue;
		}
	}
	// In certain situations, we may want to control which attack buttons are pressed and what kind of functionality
	//	is attached to them
	PM_AdjustAttackStates(pm);

	// clear the respawned flag if attack and use are cleared
	if (pm->ps->stats[STAT_HEALTH] > 0 &&
		!(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_USE_HOLDABLE)))
	{
		pm->ps->pm_flags &= ~PMF_RESPAWNED;
	}

	// if talk button is down, dissallow all other input
	// this is to prevent any possible intercept proxy from
	// adding fake talk balloons
	if (pmove->cmd.buttons & BUTTON_TALK)
	{
		// keep the talk button set tho for when the cmd.serverTime > 66 msec
		// and the same cmd is used multiple times in Pmove
		pmove->cmd.buttons = BUTTON_TALK;
		pmove->cmd.forwardmove = 0;
		pmove->cmd.rightmove = 0;
		pmove->cmd.upmove = 0;
	}

	// clear all pmove local vars
	memset(&pml, 0, sizeof pml);

	// determine the time
	pml.msec = pmove->cmd.serverTime - pm->ps->commandTime;
	if (pml.msec < 1)
	{
		pml.msec = 1;
	}
	else if (pml.msec > 200)
	{
		pml.msec = 200;
	}

	pm->ps->commandTime = pmove->cmd.serverTime;

	// save old org in case we get stuck
	VectorCopy(pm->ps->origin, pml.previous_origin);

	// save old velocity for crashlanding
	VectorCopy(pm->ps->velocity, pml.previous_velocity);

	pml.frametime = pml.msec * 0.001;

	PM_RepulseHover();

	if (pm->ps->clientNum >= MAX_CLIENTS &&
		pm_entSelf &&
		pm_entSelf->s.NPC_class == CLASS_VEHICLE)
	{
		//we are a vehicle
		bgEntity_t* veh = pm_entSelf;
		assert(veh && veh->m_pVehicle);
		if (veh && veh->m_pVehicle)
		{
			veh->m_pVehicle->m_fTimeModifier = pml.frametime * 60.0f;
		}
	}
	else if ((!pm_entSelf || pm_entSelf->s.NPC_class != CLASS_VEHICLE)
		&& pm->ps->m_iVehicleNum)
	{
		bgEntity_t* veh = pm_entVeh;

		if (veh && veh->playerState
			&& veh->playerState->hyperSpaceTime // 0 = never hyperspaced (else the first 4 s of a map forced it)
			&& pm->cmd.serverTime - veh->playerState->hyperSpaceTime < HYPERSPACE_TIME)
		{
			//going into hyperspace, turn to face the right angles
			PM_VehFaceHyperspacePoint(veh);
		}
		else if (veh && veh->playerState &&
			veh->playerState->vehTurnaroundIndex &&
			veh->playerState->vehTurnaroundTime > pm->cmd.serverTime)
		{
			//riding this vehicle, turn my view too
			PM_VehForcedTurning(veh);
		}
	}

	if (pm->ps->legsAnim == BOTH_FORCEWALLRUNFLIP_ALT &&
		pm->ps->legsTimer > 0)
	{
		vec3_t vFwd = { 0 }, fwdAng = { 0 };
		VectorSet(fwdAng, 0.0f, pm->ps->viewangles[YAW], 0.0f);

		AngleVectors(fwdAng, vFwd, NULL, NULL);
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
		{
			const float savZ = pm->ps->velocity[2];
			VectorScale(vFwd, 100, pm->ps->velocity);
			pm->ps->velocity[2] = savZ;
		}
		pm->cmd.forwardmove = pm->cmd.rightmove = pm->cmd.upmove = 0;
		PM_AdjustAnglesForWallRunUpFlipAlt(&pm->cmd);
	}
	PM_AdjustAngleForWallJump(pm->ps, &pm->cmd, qtrue);
	PM_AdjustAngleForWallRunUp(pm->ps, &pm->cmd, qtrue);
	PM_AdjustAngleForWallRun(pm->ps, &pm->cmd, qtrue);
	PM_WallRunChain(pm->ps, &pm->cmd); // wall-to-wall jump: a new wall-run on the far wall
	PM_AdjustAnglesForKnockdown(pm->ps, &pm->cmd);
	PM_AdjustAngleForWallGrab(pm->ps, &pm->cmd);
	PM_AdjustAnglesForLongJump(pm->ps, &pm->cmd);

	if (pm->ps->saberMove == LS_A_LUNGE ||
		pm->ps->saberMove == LS_A_BACK_CR || pm->ps->saberMove == LS_A_BACK ||
		pm->ps->saberMove == LS_A_BACKSTAB || pm->ps->saberMove == LS_A_BACKSTAB_B)
	{
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
	}

	if (pm->ps->legsAnim == BOTH_KISSER1LOOP ||
		pm->ps->legsAnim == BOTH_KISSEE1LOOP)
	{
		pm->ps->viewangles[PITCH] = 0;
		PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
	}

	PM_SetSpecialMoveValues();

	// update the viewangles
	PM_UpdateViewAngles(pm->ps->fd.saberAnimLevel, pm->ps, &pm->cmd);

	AngleVectors(pm->ps->viewangles, pml.forward, pml.right, pml.up);

	if (pm->cmd.upmove < 10 && !(pm->ps->pm_flags & PMF_STUCK_TO_WALL))
	{
		// not holding jump
		pm->ps->pm_flags &= ~PMF_JUMP_HELD;
	}

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		// landed: the double jump, the air dash and the air wall-run can be used again
		pm->ps->pm_flags &= ~(PMF_DOUBLE_JUMPED | PMF_AIR_DASHED | PMF_AIR_WALL_RAN | PMF_LEAP_CANCELLED | PMF_DASH_FLIPPED);
	}
	if (pm->ps->legsAnim != BOTH_FLIP_F || pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{// the double jump's flip is over (its 2x speed only for it: FLAG_DOUBLEJUMPFLIP)
		pm->ps->userInt3 &= ~(1 << FLAG_DOUBLEJUMPFLIP);
	}

	// decide if backpedaling animations should be used
	if (pm->cmd.forwardmove < 0)
	{
		pm->ps->pm_flags |= PMF_BACKWARDS_RUN;
	}
	else if (pm->cmd.forwardmove > 0 || pm->cmd.forwardmove == 0 && pm->cmd.rightmove)
	{
		pm->ps->pm_flags &= ~PMF_BACKWARDS_RUN;
	}

	if (pm->ps->pm_type >= PM_DEAD)
	{
		pm->cmd.forwardmove = 0;
		pm->cmd.rightmove = 0;
		pm->cmd.upmove = 0;
	}

	if (pm->ps->saberLockTime >= pm->cmd.serverTime)
	{
		pm->cmd.upmove = 0;
		pm->cmd.forwardmove = 0; //50;
		pm->cmd.rightmove = 0; //*= 0.1;
	}

	if (pm->ps->pm_type == PM_SPECTATOR)
	{
		PM_CheckDuck();
		if (!pm->noSpecMove)
		{
			PM_FlyMove();
		}
		PM_DropTimers();
		return;
	}

	if (pm->ps->pm_type == PM_NOCLIP)
	{
		if (pm->ps->clientNum < MAX_CLIENTS)
		{
			PM_NoclipMove();
			PM_DropTimers();
			return;
		}
	}

	if (pm->ps->pm_type == PM_FREEZE)
	{
		return; // no movement at all
	}

	if (pm->ps->pm_type == PM_INTERMISSION || pm->ps->pm_type == PM_SPINTERMISSION)
	{
		return; // no movement at all
	}

	// set watertype, and waterlevel
	PM_SetWaterLevel();
	pml.previous_waterlevel = pmove->waterlevel;

	if (pm->cmd.upmove < 0
		&& pm->ps->clientNum < MAX_CLIENTS
		&& pm->ps->pm_type == PM_NORMAL
		&& pm->waterlevel < 2
		&& BG_AnimSetCantCrouch(pm_entSelf->localAnimIndex))
	{
		// no crouch anim on this skeleton (protocol droid, R2/R5, gonk...): players and bots stay standing at full
		// height; a player's press plays a taunt (G_NoJumpTaunt). Swimming down still works.
		pm->cmd.upmove = 0;
	}

	// set minimum_mins, maximum_maxs, and viewheight
	PM_CheckDuck();
	savedGravity = pm->ps->gravity; // restored at the end whenever pm_type is PM_JETPACK, also when the bot block below sets it
	if (pm->ps->pm_type == PM_JETPACK)
	{
		savedGravity = pm->ps->gravity;
		// as SP (Boba_FlyStart): no gravity for the whole flight, letting go of the keys hovers
		pm->ps->gravity = 0.0f;
	}
	else if (gPMDoSlowFall)
	{
		savedGravity = pm->ps->gravity;
		pm->ps->gravity *= 0.5;
	}
	else if (pm->ps->pm_flags & PMF_SLOW_MO_FALL)
	{// as SP: the force long leap falls at half gravity until it lands
		savedGravity = pm->ps->gravity;
		pm->ps->gravity *= 0.5;
		slowMoFallGravity = qtrue;
	}

	//if we're in jetpack mode then see if we should be jetting around
	if (pm->ps->pm_type == PM_JETPACK)
	{
		//flying around with jetpack
		PM_JetPackAnim();

		if (pm->ps->weapon == WP_SABER && PM_SpinningSaberAnim(pm->ps->legsAnim))
		{
			//make him stir around since he shouldn't have any real control when spinning
			// (drawn alike on the server and in the client's prediction: with Q_irand each drew its own push)
			pm->ps->velocity[0] += PM_irand_timesync(-100, 100);
			pm->ps->velocity[1] += PM_irand_timesync(-100, 100);
		}

		// as SP (Boba_FlyStart): the jets stay lit for the whole flight, hovering with no keys held included
		// (EF3_JETPACK_HOVER is the same bit as EF_JETPACK_ACTIVE in eFlags, so clearing it put the jets out)
		pm->ps->eFlags |= EF_JETPACK_FLAMING;
		pm->ps->eFlags |= EF_JETPACK_ACTIVE;
	}

	if (pm->ps->clientNum >= MAX_CLIENTS &&
		pm_entSelf && pm_entSelf->m_pVehicle)
	{
		//Now update our minimum_mins/maximum_maxs to match our m_vOrientation based on our length, width & height
		bg_vehicle_adjust_b_box_for_orientation(pm_entSelf->m_pVehicle, pm->ps->origin, pm->mins, pm->maxs,
			pm->ps->clientNum, pm->tracemask, pm->trace);
	}

	// set groundentity
	if (PM_InEmplacedChair())
	{
		// in an SP emplaced gun chair: the server keeps him in the seat; no ground trace, fall or move (as SP)
		pml.groundPlane = qtrue;
		pml.walking = qtrue;
		pm->ps->groundEntityNum = ENTITYNUM_WORLD;
		VectorClear(pm->ps->velocity);
	}
	else
	{
		PM_GroundTrace();
	}

	if (pm->ps->groundEntityNum == ENTITYNUM_WORLD)
	{
		GROUND_TIME[pm->ps->clientNum] = pm->cmd.serverTime;
	}

	// bots only: human players fly the jetpack SP style (jump in the air turns it on, landing turns it off)
	if (!PM_HumanJetpackPilot() && BG_ClassIsJetpackFlyer(pm_entSelf->s.botclass))
	{
		if (pm->ps->eFlags & EF_DEAD || pm->ps->pm_type == PM_DEAD)
		{
			pm->ps->eFlags &= ~EF_JETPACK_ACTIVE;
			pm->ps->eFlags &= ~EF_JETPACK_FLAMING;
			pm->ps->pm_type = PM_DEAD;
		}
		else if (GROUND_TIME[pm->ps->clientNum] >= pm->cmd.serverTime - 500
			&& pm->cmd.upmove > 0)
		{
			// Have jetpack and jumping, but not activated yet. Make sure jetpack is not active...
			pm->ps->eFlags &= ~EF_JETPACK_ACTIVE;
			pm->ps->eFlags &= ~EF_JETPACK_FLAMING;
			pm->ps->pm_type = PM_NORMAL;
		}
		else if (pm->ps->eFlags & EF_JETPACK
			&& pm->ps->groundEntityNum != ENTITYNUM_WORLD
			&& pm->cmd.upmove > 0)
		{
			// Have jetpack and jumping, make sure jetpack is active...
			pm->ps->eFlags |= EF_JETPACK_ACTIVE;

			if (pm->ps->velocity[2] > 10)
			{
				// Also hit the afterburner...
				pm->ps->eFlags |= EF_JETPACK_FLAMING;
			}

			pm->ps->pm_type = PM_JETPACK;
		}
		else if (pm->ps->eFlags & EF_JETPACK
			&& pm->ps->pm_type == PM_JETPACK
			&& pm->ps->groundEntityNum != ENTITYNUM_WORLD
			&& pm->ps->velocity[2] < 0
			&& pm->cmd.upmove == 0)
		{
			// Hover at this height...
			pm->ps->eFlags |= EF3_JETPACK_HOVER;
			pm->ps->eFlags &= ~EF_JETPACK_ACTIVE;
			pm->ps->eFlags &= ~EF_JETPACK_FLAMING;
			pm->ps->pm_type = PM_JETPACK;
			pm->cmd.upmove = 0; // zero gravity + jetpack friction hold the height (150 wrapped to -106 in the signed char)
		}
		else if (GROUND_TIME[pm->ps->clientNum] >= pm->cmd.serverTime)
		{
			// On the ground. Make sure jetpack is deactivated...
			pm->ps->eFlags &= ~EF_JETPACK_ACTIVE;
			pm->ps->eFlags &= ~EF_JETPACK_FLAMING;
			pm->ps->eFlags &= ~EF3_JETPACK_HOVER;
			pm->ps->pm_type = PM_NORMAL;
		}
	}

	if (pm->ps->pm_type == PM_JETPACK)
	{// as SP: no gravity while flying (also for the bots the block above puts in PM_JETPACK)
		pm->ps->gravity = 0.0f;
	}

	if (pm_flying == FLY_HOVER)
	{
		//never stick to the ground
		PM_HoverTrace();
	}

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		//on ground
		pm->ps->fd.forceJumpZStart = 0;
		PM_SPJumpZStart(0.0f); // (SP: jumpZStart)
		pm->ps->pm_flags &= ~PMF_SLOW_MO_FALL; // as SP
	}

	if (pm->ps->pm_type == PM_DEAD)
	{
		if (pm->ps->clientNum >= MAX_CLIENTS &&
			pm_entSelf &&
			pm_entSelf->s.NPC_class == CLASS_VEHICLE &&
			pm_entSelf->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
		{
			//vehicles don't use deadmove
		}
		else
		{
			PM_DeadMove();
		}
	}

	PM_DropTimers();

#ifdef _TESTING_VEH_PREDICTION
#ifndef _GAME
	{
		vec3_t blah;
		VectorMA(pm->ps->origin, 128.0f, pm->ps->moveDir, blah);
		CG_TestLine(pm->ps->origin, blah, 1, 0x0000ff, 1);

		VectorMA(pm->ps->origin, 1.0f, pm->ps->velocity, blah);
		CG_TestLine(pm->ps->origin, blah, 1, 0xff0000, 1);
	}
#endif
#endif

	if (pm_entSelf->s.NPC_class != CLASS_VEHICLE
		&& pm->ps->m_iVehicleNum)
	{
		//a player riding a vehicle
		bgEntity_t* veh = pm_entVeh;

		if (veh && veh->m_pVehicle &&
			(veh->m_pVehicle->m_pVehicleInfo->type == VH_WALKER || veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER))
		{
			//*sigh*, until we get forced weapon-switching working?
			pm->cmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
			pm->ps->eFlags &= ~(EF_FIRING | EF_ALT_FIRING);
			//pm->cmd.weapon = pm->ps->weapon;
		}
	}

	if (!pm->ps->m_iVehicleNum &&
		pm_entSelf->s.NPC_class != CLASS_VEHICLE &&
		pm_entSelf->s.NPC_class != CLASS_RANCOR &&
		pm->ps->groundEntityNum < ENTITYNUM_WORLD &&
		pm->ps->groundEntityNum >= MAX_CLIENTS)
	{
		//I am a player client, not riding on a vehicle, and potentially standing on an NPC
		bgEntity_t* pEnt = PM_BGEntForNum(pm->ps->groundEntityNum);

		if (pEnt && pEnt->s.eType == ET_NPC &&
			pEnt->s.NPC_class != CLASS_VEHICLE) //don't bounce on vehicles
		{
			//this is actually an NPC, let's try to bounce of its head to make sure we can't just stand around on top of it.
			if (pm->ps->velocity[2] < 270)
			{
				//try forcing velocity up and also force him to jump
				pm->ps->velocity[2] = 270; //seems reasonable
				pm->cmd.upmove = 127;
			}
		}
#ifdef _GAME
		else if (!pm->ps->zoomMode &&
			pm_entSelf //I exist
			&& pEnt->m_pVehicle) //ent has a vehicle
		{
			const gentity_t* gEnt = (gentity_t*)pEnt;
			if (gEnt->client
				&& !gEnt->client->ps.m_iVehicleNum //vehicle is empty
				&& (gEnt->spawnflags & 2 //SUSPENDED
					// (Missions, 2026-12-12: as SP's g_active.cpp - standing on a speeder or an animal = on it; SP's
					// t2_trip drops the player onto his swoop at the start, MP's landing did not take him at a spawn,
					// with his weapon still coming up - he stood on the swoop)
					|| level.gametype == GT_SINGLE_PLAYER && !pm->ps->fd.forceJumpCharge
					&& (pEnt->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER
						|| pEnt->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)))
			{
				//it's a vehicle, see if we should get in it
				//if land on an empty, suspended vehicle, get in it
				pEnt->m_pVehicle->m_pVehicleInfo->Board(pEnt->m_pVehicle, pm_entSelf);
			}
		}
#endif
	}

	if (pm->ps->clientNum >= MAX_CLIENTS &&
		pm_entSelf &&
		pm_entSelf->s.NPC_class == CLASS_VEHICLE)
	{
		//we are a vehicle
		bgEntity_t* veh = pm_entSelf;

		assert(veh && veh->playerState && veh->m_pVehicle && veh->s.number >= MAX_CLIENTS);

		if (veh->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER)
		{
			//kind of hacky, don't want to do this for flying vehicles
			veh->m_pVehicle->m_vOrientation[PITCH] = pm->ps->viewangles[PITCH];
		}

		if (!pm->ps->m_iVehicleNum)
		{
			//no one is driving, just update and get out
#ifdef _GAME
			veh->m_pVehicle->m_pVehicleInfo->Update(veh->m_pVehicle, &pm->cmd);
			veh->m_pVehicle->m_pVehicleInfo->Animate(veh->m_pVehicle);
#endif
		}
		else
		{
			bgEntity_t* self = pm_entVeh;
#ifdef _GAME
			int i = 0;
#endif

			assert(self && self->playerState); // a player, or an NPC pilot (ai_fighter.c)

			if (pm->ps->pm_type == PM_DEAD &&
				veh->m_pVehicle->m_ulFlags & VEH_CRASHING)
			{
				veh->m_pVehicle->m_ulFlags &= ~VEH_CRASHING;
			}

			if (self->playerState->m_iVehicleNum)
			{
				//only do it if they still have a vehicle (didn't get ejected this update or something)
				PM_VehicleViewAngles(self->playerState, veh, &veh->m_pVehicle->m_ucmd);
			}

#ifdef _GAME
			veh->m_pVehicle->m_pVehicleInfo->Update(veh->m_pVehicle, &veh->m_pVehicle->m_ucmd);
			veh->m_pVehicle->m_pVehicleInfo->Animate(veh->m_pVehicle);

			veh->m_pVehicle->m_pVehicleInfo->UpdateRider(veh->m_pVehicle, self, &veh->m_pVehicle->m_ucmd);
			//update the passengers
			while (i < veh->m_pVehicle->m_iNumPassengers)
			{
				if (veh->m_pVehicle->m_ppPassengers[i])
				{
					const gentity_t* thePassenger = (gentity_t*)veh->m_pVehicle->m_ppPassengers[i];
					//yes, this is, in fact, ass.
					if (thePassenger->inuse && thePassenger->client)
					{
						veh->m_pVehicle->m_pVehicleInfo->UpdateRider(veh->m_pVehicle,
							veh->m_pVehicle->m_ppPassengers[i],
							&thePassenger->client->pers.cmd);
					}
				}
				i++;
			}
#else
			if (!veh->playerState->vehBoarding) //|| veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				if (veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
				{
					//client must explicitly call this for prediction
					BG_FighterUpdate(veh->m_pVehicle, &veh->m_pVehicle->m_ucmd, pm->mins, pm->maxs,
						self->playerState->gravity, pm->trace);
				}

				if (veh->m_pVehicle->m_iBoarding == 0)
				{
					vec3_t vRollAng = { 0 };

					//make sure we are set as its pilot cgame side
					veh->m_pVehicle->m_pPilot = self;

					// Keep track of the old orientation.
					VectorCopy(veh->m_pVehicle->m_vOrientation, veh->m_pVehicle->m_vPrevOrientation);

					veh->m_pVehicle->m_pVehicleInfo->ProcessOrientCommands(veh->m_pVehicle);
					PM_SetPMViewAngle(veh->playerState, veh->m_pVehicle->m_vOrientation, &veh->m_pVehicle->m_ucmd);
					veh->m_pVehicle->m_pVehicleInfo->ProcessMoveCommands(veh->m_pVehicle);

					vRollAng[YAW] = self->playerState->viewangles[YAW];
					vRollAng[PITCH] = self->playerState->viewangles[PITCH];
					vRollAng[ROLL] = veh->m_pVehicle->m_vOrientation[ROLL];
					PM_SetPMViewAngle(self->playerState, vRollAng, &pm->cmd);

					// Setup the move direction.
					if (veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
					{
						AngleVectors(veh->m_pVehicle->m_vOrientation, veh->playerState->moveDir, NULL, NULL);
					}
					else
					{
						vec3_t vVehAngles;

						VectorSet(vVehAngles, 0, veh->m_pVehicle->m_vOrientation[YAW], 0);
						AngleVectors(vVehAngles, veh->playerState->moveDir, NULL, NULL);
					}
				}
			}
			else if (veh->playerState)
			{
				veh->playerState->speed = 0.0f;
				if (veh->m_pVehicle)
				{
					PM_SetPMViewAngle(self->playerState, veh->m_pVehicle->m_vOrientation, &pm->cmd);
					PM_SetPMViewAngle(veh->playerState, veh->m_pVehicle->m_vOrientation, &pm->cmd);
				}
			}
#endif
		}
		noAnimate = qtrue;
	}

	if (pm_entSelf->s.NPC_class != CLASS_VEHICLE
		&& pm->ps->m_iVehicleNum)
	{
		//don't even run physics on a player if he's on a vehicle - he goes where the vehicle goes
	}
	else
	{
		//don't even run physics on a player if he's on a vehicle - he goes where the vehicle goes
		if (pm->ps->pm_type == PM_FLOAT
			|| pm_flying == FLY_NORMAL)
		{
			PM_FlyMove();
		}
		else if (pm_flying == FLY_VEHICLE)
		{
			PM_FlyVehicleMove();
		}
		else
		{
			if (pm->ps->pm_flags & PMF_TIME_WATERJUMP)
			{
				PM_WaterJumpMove();
			}
			else if (pm->ps->pm_flags & PMF_GRAPPLE_PULL)
			{
				PM_GrappleMove();
				PM_AirMove();
			}
			else if (pm->waterlevel > 1)
			{
				if (pm->watertype & CONTENTS_LADDER)
				{
					// begin climbing
					PM_LadderMove();
				}
				else
				{
					// begin swimming
					PM_WaterMove();
				}
			}
			else if (pm->ps->pm_type == PM_JETPACK)
			{
				// SP jetpack flight (MT_FLYSWIM -> PM_FlyMove)
				PM_JetpackFlyMove();
			}
			else if (pml.walking)
			{
				// walking on ground
				PM_WalkMove();
			}
			else
			{
				// airborne
				PM_AirMove();
			}
		}
	}

	if (!noAnimate)
	{
		PM_BotGesture();
	}

	// set groundentity, watertype, and waterlevel
	PM_GroundTrace();

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		// back on the ground: a push trigger's throw is over (after this move's ground trace - who stood on the ground
		// when the trigger threw him is in the air by now)
		pm->ps->userInt1 &= ~USERINT1_TRIGGERPUSHED;
	}

	if (pm_flying == FLY_HOVER)
	{
		//never stick to the ground
		PM_HoverTrace();
	}

	PM_SetWaterLevel();

	if (pm->cmd.forcesel != (byte)-1 && pm->ps->fd.forcePowersKnown & 1 << pm->cmd.forcesel)
	{
		pm->ps->fd.forcePowerSelected = pm->cmd.forcesel;
	}
	if (pm->cmd.invensel != (byte)-1 && pm->ps->stats[STAT_HOLDABLE_ITEMS] & 1 << pm->cmd.invensel)
	{
		pm->ps->stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(pm->cmd.invensel, IT_HOLDABLE);
	}

	if (pm->ps->m_iVehicleNum
		&& pm->ps->clientNum < MAX_CLIENTS)
	{
		//a client riding a vehicle
		if (pm->ps->eFlags & EF_NODRAW)
		{
			//inside the vehicle, do nothing
		}
		else if (!PM_WeaponOkOnVehicle(pm->cmd.weapon) || !PM_WeaponOkOnVehicle(pm->ps->weapon))
		{
			//this weapon is not legal for the vehicle, force to our current one
			if (!PM_WeaponOkOnVehicle(pm->ps->weapon))
			{
				//uh-oh!
				const int weap = PM_GetOkWeaponForVehicle();

				if (weap != -1)
				{
					pm->cmd.weapon = weap;
					pm->ps->weapon = weap;
				}
			}
			else
			{
				pm->cmd.weapon = pm->ps->weapon;
			}
		}
	}

	if (!pm->ps->m_iVehicleNum //not a vehicle and not riding one
		|| pm_entSelf->s.NPC_class == CLASS_VEHICLE //you are a vehicle NPC
		|| !(pm->ps->eFlags & EF_NODRAW) && PM_WeaponOkOnVehicle(pm->cmd.weapon))
		//you're not inside the vehicle and the weapon you're holding can be used when riding this vehicle
	{
		//only run weapons if a valid weapon is selected
		// weapons
		PM_GunStanceUpdate(); // is he in a gun stance this move? (bg_gunStance)
		pm_gunStanceLock = PM_GunStanceOn(); // the stance holds both halves: no weapon poses / fire anims over it
		// a brace against the wind that goes on holds the torso too: PM_Weapon put the idle pose back on it every move and
		// PM_TorsoAgainstWind BOTH_WIND again - a change there and back within one move restarts the clip (the torso flip),
		// so the brace stood on its first frames
		const qboolean windHold = !pm_gunStanceLock && pm->ps->torsoAnim == BOTH_WIND && PM_WindBraceTest() ? qtrue : qfalse;
		if (windHold)
		{
			pm_gunStanceLock = qtrue;
		}
		PM_Weapon();
		WP_SaberBlasterThink(); // SS_BLASTER (2026-10-14)
		if (windHold)
		{
			pm_gunStanceLock = qfalse;
		}
		PM_TorsoAgainstWind();	// BOTH_WIND against strong gusts, as in SP
		pm_gunStanceLock = qfalse;
	}
	else
	{
		pm_gunStanceNum = -1;
	}

	PM_Use();

	if (!pm->ps->m_iVehicleNum &&
		(pm->ps->clientNum < MAX_CLIENTS ||
			!pm_entSelf ||
			pm_entSelf->s.NPC_class != CLASS_VEHICLE))
	{
		//don't do this if we're on a vehicle, or we are one
		// footstep events / legs animations
		if (PM_InEmplacedChair())
		{
			// sitting in an SP emplaced gun chair: the whole body sits (as SP)
			PM_SetAnim(SETANIM_BOTH, BOTH_GUNSIT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
			PM_CheckMoveBlocked(); // pressing against something he stands and his sprint ends (Bug 72)
			pm_gunStanceLock = PM_GunStanceOn(); // (standing: the stance holds the legs)
			PM_Footsteps();
			pm_gunStanceLock = qfalse;
			PM_GunStance(); // the stance / its idle / the shot of the weapon set, both halves (bg_gunStance)
		}
		// a rolling droideka's torso stays on its legs anim (game code may have set another one since the last pmove)
		PM_DekaSyncTorso();
	}
	else
	{
		PM_CheckInVehicleSaberAttackAnim();
	}

	// entering / leaving water splashes
	PM_WaterEvents();

	// DH 2026-10-26: a whole-body creature / droid player on its own skeleton (wampa, rancor...): the torso always plays
	// the legs anim. The cgame drives its whole body (model_root) with the torso anim too, so a different torso anim
	// (weapon ready / idle) bent it double, alive and dead.
	if (pm->ps->clientNum < MAX_CLIENTS && pm_entSelf && pm->gametype != GT_SIEGE
		&& BG_ClassIsWholeBody(pm->ps->botclass) && !BG_AnimSetIsHumanoidLike(pm_entSelf->localAnimIndex))
	{
		pm->ps->torsoAnim = pm->ps->legsAnim;
		pm->ps->torsoTimer = pm->ps->legsTimer;
	}

	// snap velocity to integer coordinates to save network bandwidth
	if (!pm->pmove_float)
		trap->SnapVector(pm->ps->velocity);

	if (pm->ps->pm_type == PM_JETPACK || gPMDoSlowFall || slowMoFallGravity)
	{
		pm->ps->gravity = savedGravity;
	}

	if ( //pm->ps->m_iVehicleNum &&
		pm->ps->clientNum >= MAX_CLIENTS &&
		pm_entSelf &&
		pm_entSelf->s.NPC_class == CLASS_VEHICLE)
	{
		bgEntity_t* veh = pm_entSelf;

		assert(veh->m_pVehicle);

		//this could be kind of "inefficient" because it's called after every passenger pmove too.
		//Maybe instead of AttachRiders we should have each rider call attach for himself?
		if (veh->m_pVehicle && veh->ghoul2)
		{
			veh->m_pVehicle->m_pVehicleInfo->AttachRiders(veh->m_pVehicle);
		}
	}

	if (pm_entSelf->s.NPC_class != CLASS_VEHICLE
		&& pm->ps->m_iVehicleNum)
	{
		//riding a vehicle, see if we should do some anim overrides
		PM_VehicleWeaponAnimate();
	}
}

/*
================
Pmove

Can be called by either the server or the client
================
*/
static void Pmove_Internal(pmove_t* pmove);

// Pmove can re-enter itself (something done during one entity's move can run another entity's Pmove).
// The inner call repoints the globals pm/pml at its own stack data, leaving the outer move with a
// dangling pm, so a nested call restores them on return (same fix as SP). A top-level call leaves pm as
// before, since code after Pmove in the caller still uses it.
static int pmove_depth = 0;

void Pmove(pmove_t* pmove)
{
	if (pmove_depth == 0)
	{
		pmove_depth++;
		Pmove_Internal(pmove);
		pmove_depth--;
		return;
	}

	pmove_t* const outerPm = pm;
	const pml_t outerPml = pml;

	pmove_depth++;
	Pmove_Internal(pmove);
	pmove_depth--;

	pm = outerPm;
	pml = outerPml;
}

static void Pmove_Internal(pmove_t* pmove)
{
	pm = pmove;

	const int finalTime = pmove->cmd.serverTime;

	if (finalTime < pmove->ps->commandTime)
	{
		return; // should not happen
	}

	if (finalTime > pmove->ps->commandTime + 1000)
	{
		pmove->ps->commandTime = finalTime - 1000;
	}

	if (pmove->ps->fallingToDeath)
	{
		pmove->cmd.forwardmove = 0;
		pmove->cmd.rightmove = 0;
		pmove->cmd.upmove = 0;
		pmove->cmd.buttons = 0;
	}

	pmove->ps->pmove_framecount = pmove->ps->pmove_framecount + 1 & (1 << PS_PMOVEFRAMECOUNTBITS) - 1;

	// disable attacks when using grappling hook
	if (pmove->cmd.buttons & BUTTON_GRAPPLE)
	{
		pmove->cmd.buttons &= ~BUTTON_ATTACK;
		pmove->cmd.buttons &= ~BUTTON_ALT_ATTACK;
	}

	// chop the move up if it is too long, to prevent framerate
	// dependent behavior
	while (pmove->ps->commandTime != finalTime)
	{
		int msec = finalTime - pmove->ps->commandTime;

		if (pmove->pmove_fixed)
		{
			if (msec > pmove->pmove_msec)
			{
				msec = pmove->pmove_msec;
			}
		}
		else
		{
			if (msec > 66)
			{
				msec = 66;
			}
		}
		pmove->cmd.serverTime = pmove->ps->commandTime + msec;

		PmoveSingle(pmove);

		if (pmove->ps->pm_flags & PMF_JUMP_HELD)
		{
			pmove->cmd.upmove = 20;
		}
	}
	if (pm->cmd.buttons & BUTTON_ATTACK)
	{
		pm->ps->pm_flags |= PMF_ATTACK_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_ATTACK_HELD;
	}
	if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		pm->ps->pm_flags |= PMF_ALT_ATTACK_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_ALT_ATTACK_HELD;
	}
	if (pm->cmd.buttons & BUTTON_DASH)
	{
		pm->ps->pm_flags |= PMF_DASH_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_DASH_HELD;
	}

	if (pm->cmd.buttons & BUTTON_BLOCK)
	{
		pm->ps->pm_flags |= PMF_BLOCK_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_BLOCK_HELD;
	}

	if (pm->cmd.buttons & BUTTON_BLOCK)
	{
		pm->ps->pm_flags |= PMF_BLOCK_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_BLOCK_HELD;
	}

	if (pm->cmd.buttons & BUTTON_WALKING)
	{
		pm->ps->pm_flags |= PMF_WALKING_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_WALKING_HELD;
	}

	if (pm->cmd.buttons & BUTTON_KICK)
	{
		pm->ps->pm_flags |= PMF_KICK_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_KICK_HELD;
	}

	if (pm->cmd.buttons & BUTTON_WALKING && pm->cmd.buttons & BUTTON_BLOCK && pm->cmd.buttons & BUTTON_ATTACK)
	{
		pm->ps->pm_flags |= PMF_ACCURATE_MISSILE_BLOCK_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_ACCURATE_MISSILE_BLOCK_HELD;
	}
}

int G_MinGetUpTime(playerState_t* ps)
{
#ifdef _GAME
	// (his own entity and state, not pmove's: this is asked outside a move too - G_RagFallKnocked, g_combat.c -, where
	// 'pm' and 'pm_entSelf' are the last move's: another's, or gone. 2026-12-13: the dedicated server crashed here in
	// a mission, reading through a null 'pm->ps', when a shot stormtrooper was knocked down.)
	const bgEntity_t* pEnt = (const bgEntity_t*)&g_entities[ps->clientNum];
#else
	const bgEntity_t* pEnt = pm_entSelf;
#endif
	const int npcget_up_time = NPC_KNOCKDOWN_HOLD_EXTRA_TIME;

	if (ps->legsAnim == BOTH_PLAYER_PA_3_FLY
		|| ps->legsAnim == BOTH_LK_DL_ST_T_SB_1_L
		|| ps->legsAnim == BOTH_RELEASED)
	{
		return 200;
	}
	if (pEnt->s.NPC_class == CLASS_ALORA)
	{
		return 1000;
	}
	if (pEnt->s.NPC_class == CLASS_STORMTROOPER)
	{
		return npcget_up_time + 100;
	}
	if (pEnt->s.NPC_class == CLASS_CLONETROOPER)
	{
		return npcget_up_time + 100;
	}
	if (pEnt->s.NPC_class == CLASS_STORMCOMMANDO)
	{
		return npcget_up_time + 100;
	}

#ifdef _GAME
	if (g_entities[ps->clientNum].r.svFlags & SVF_BOT)
	{
		if (ps->weapon == WP_SABER) //saber out
		{
			const int jedi_bot_get_up_time = BOT_KNOCKDOWN_HOLD_EXTRA_TIME;
			return jedi_bot_get_up_time + 400;
		}
		const int gunner_get_up_time = PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
		return gunner_get_up_time + 100;
	}
#endif
	if (ps->clientNum < MAX_CLIENTS)
	{
		const int get_up_time = PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;

		if (ps->fd.forcePowerLevel[FP_LEVITATION] >= FORCE_LEVEL_3)
		{
			return get_up_time + 400;
		}
		if (ps->fd.forcePowerLevel[FP_LEVITATION] == FORCE_LEVEL_2)
		{
			return get_up_time + 200;
		}
		if (ps->fd.forcePowerLevel[FP_LEVITATION] <= FORCE_LEVEL_2)
		{
			return get_up_time + 100;
		}
		return get_up_time;
	}
	return 200;
}

qboolean PM_InAttackRoll(const int anim)
{
	//racc - anim in a melee attack roll.
	switch (anim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean PM_CheckRollSafety(const int anim, const float testDist)
{
	vec3_t forward = { 0 };
	vec3_t right = { 0 };
	vec3_t testPos = { 0 };
	vec3_t angles = { 0 };
	trace_t trace = { 0 };
	int contents = CONTENTS_SOLID | CONTENTS_BOTCLIP;

	if (pm->ps->clientNum < MAX_CLIENTS)
	{
		//player
		contents |= CONTENTS_PLAYERCLIP;
	}
	else
	{
		//NPC
		contents |= CONTENTS_MONSTERCLIP;
	}
	if (PM_InAttackRoll(pm->ps->legsAnim))
	{
		//we don't care if people are in the way, we'll knock them down!
		contents &= ~CONTENTS_BODY;
	}
	angles[PITCH] = angles[ROLL] = 0;
	angles[YAW] = pm->ps->viewangles[YAW]; //Add ucmd.angles[YAW]?
	AngleVectors(angles, forward, right, NULL);

	switch (anim)
	{
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_R:
		VectorMA(pm->ps->origin, testDist, right, testPos);
		break;
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_FROLL_L:
		VectorMA(pm->ps->origin, -testDist, right, testPos);
		break;
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_FROLL_F:
		VectorMA(pm->ps->origin, testDist, forward, testPos);
		break;
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_FROLL_B:
		VectorMA(pm->ps->origin, -testDist, forward, testPos);
		break;
	default: //FIXME: add normal rolls?  Make generic for any forced-movement anim?
		return qtrue;
	}

	pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, testPos, pm->ps->clientNum, contents);
	if (trace.fraction < 1.0f
		|| trace.allsolid
		|| trace.startsolid)
	{
		//inside something or will hit something
		return qfalse;
	}
	return qtrue;
}

extern qboolean BG_StabDownAnim(int anim);

qboolean PM_GoingToAttackDown(const playerState_t* ps)
{
	//racc - is the given ps in an animation that is about to attack the ground?
	if (BG_StabDownAnim(ps->torsoAnim) //stabbing downward
		|| ps->saberMove == LS_A_LUNGE //lunge
		|| ps->saberMove == LS_A_JUMP_T__B_ //death from above
		|| ps->saberMove == LS_A_JUMP_PALP_ //death from above
		|| ps->saberMove == LS_A_T2B //attacking top to bottom
		|| ps->saberMove == LS_S_T2B //starting at attack downward
		|| PM_SaberInTransition(ps->saberMove) && saberMoveData[ps->saberMove].endQuad == Q_T)
		//transitioning to a top to bottom attack
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_ForceUsingSaberAnim(const int anim)
{
	//saber/acrobatic anims that should prevent you from recharging force power while you're in them...
	switch (anim)
	{
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_FORCEJUMP1_VADER:
	case BOTH_FORCEJUMP1_PAL:
	case BOTH_FORCELAND1_VADER:
	case BOTH_FORCELAND1_PAL:
	case BOTH_FLIP_F_ANI:
	case BOTH_FLIP_F_GALEN:
	case BOTH_FLIP_L_ANI:
	case BOTH_FLIP_L_GALEN:
	case BOTH_FLIP_R_ANI:
	case BOTH_FLIP_R_GALEN:
	case BOTH_DASH_L_GALEN:
	case BOTH_DASH_R_GALEN:
	case BOTH_GRAPPLE_PULL:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_ARIAL_LEFT_MD9:
	case BOTH_ARIAL_RIGHT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_FLIP_B_MD9:
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_ALORA_FLIP_2_MD2_MD9:
	case BOTH_ALORA_FLIP_B_MD2_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_FORCELONGLEAP_START:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCEJUMPDASH_START:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_FORCEWALLRUNFLIP_START:
	case BOTH_FORCEWALLRUNFLIP_END:
	case BOTH_FORCEWALLRUNFLIP_ALT:
	case BOTH_FORCEWALLREBOUND_FORWARD:
	case BOTH_FORCEWALLREBOUND_LEFT:
	case BOTH_FORCEWALLREBOUND_BACK:
	case BOTH_FORCEWALLREBOUND_RIGHT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_FLIP_HOLD7:
	case BOTH_FLIP_LAND:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_YODA_SPECIAL:
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
	case BOTH_FLIP_LEFT:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_ALORA_FLIP_B_MD2:
	case BOTH_ALORA_FLIP_B:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_LEFT:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_RUN_LEFT_STOP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_FORCEJUMP1:
	case BOTH_FORCEJUMP2:
	case BOTH_FORCEINAIR1:
	case BOTH_FORCELAND1:
	case BOTH_FORCEJUMPBACK1:
	case BOTH_FORCEINAIRBACK1:
	case BOTH_FORCELANDBACK1:
	case BOTH_FORCEJUMPLEFT1:
	case BOTH_FORCEINAIRLEFT1:
	case BOTH_FORCELANDLEFT1:
	case BOTH_FORCEJUMPRIGHT1:
	case BOTH_FORCEINAIRRIGHT1:
	case BOTH_FORCELANDRIGHT1:
	case BOTH_FLIP_F:
	case BOTH_FLIP_B:
	case BOTH_FLIP_L:
	case BOTH_FLIP_R:
	case BOTH_ALORA_FLIP_1_MD2:
	case BOTH_ALORA_FLIP_2_MD2:
	case BOTH_ALORA_FLIP_3_MD2:
	case BOTH_ALORA_FLIP_1:
	case BOTH_ALORA_FLIP_2:
	case BOTH_ALORA_FLIP_3:
	case BOTH_DODGE_FL:
	case BOTH_DODGE_FR:
	case BOTH_DODGE_BL:
	case BOTH_DODGE_BR:
	case BOTH_DODGE_L:
	case BOTH_DODGE_R:
	case BOTH_DODGE_HOLD_FL:
	case BOTH_DODGE_HOLD_FR:
	case BOTH_DODGE_HOLD_BL:
	case BOTH_DODGE_HOLD_BR:
	case BOTH_DODGE_HOLD_L:
	case BOTH_DODGE_HOLD_R:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_WALL_FLIP_BACK2:
	case BOTH_SPIN1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_DEFLECTSLASH__R__L_FIN:
	case BOTH_ARIAL_F1:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_LockedAnim(int anim);

static qboolean PM_CrouchGetup(const float crouchheight)
{
	//racc - recover from our current knockdown state into a crouch.
	//This should work as long as we're in a known knockdown state.
	int anim = -1;
	pm->maxs[2] = crouchheight;
	pm->ps->viewheight = crouchheight + STANDARD_VIEWHEIGHT_OFFSET;

	switch (pm->ps->legsAnim)
	{
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN4:
	case BOTH_RELEASED:
	case BOTH_PLAYER_PA_3_FLY:
		anim = BOTH_GETUP_CROUCH_B1;
		break;
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_LK_DL_ST_T_SB_1_L:
		anim = BOTH_GETUP_CROUCH_F1;
		break;
	default:;
	}
	if (anim == -1)
	{
		//WTF? stay down?
		pm->ps->legsTimer = 100; //hold this anim for another 10th of a second
		return qfalse;
	}
	//get up into crouch anim
	if (PM_LockedAnim(pm->ps->torsoAnim))
	{
		//need to be able to override this anim
		pm->ps->torsoTimer = 0;
	}
	if (PM_LockedAnim(pm->ps->legsAnim))
	{
		//need to be able to override this anim
		pm->ps->legsTimer = 0;
	}
	PM_SetAnim(SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
	pm->ps->saberMove = pm->ps->saberBounceMove = LS_READY; //don't finish whatever saber anim you may have been in
	pm->ps->saberBlocked = BLOCKED_NONE;
	return qtrue;
}

extern qboolean PM_LockedAnim(int anim);

static qboolean PM_CheckRollGetup(void)
{
#ifdef _GAME
	gentity_t* self = &g_entities[pm->ps->clientNum];
#endif

	// ------------------------------------------------------------
	// VALID KNOCKDOWN STATES
	// ------------------------------------------------------------
	if (pm->ps->legsAnim == BOTH_KNOCKDOWN1 ||
		pm->ps->legsAnim == BOTH_KNOCKDOWN2 ||
		pm->ps->legsAnim == BOTH_KNOCKDOWN3 ||
		pm->ps->legsAnim == BOTH_KNOCKDOWN4 ||
		pm->ps->legsAnim == BOTH_KNOCKDOWN5 ||
		pm->ps->legsAnim == BOTH_SLAPDOWNRIGHT ||
		pm->ps->legsAnim == BOTH_SLAPDOWNLEFT ||
		pm->ps->legsAnim == BOTH_LK_DL_ST_T_SB_1_L ||
		pm->ps->legsAnim == BOTH_PLAYER_PA_3_FLY ||
		pm->ps->legsAnim == BOTH_RELEASED)
	{
		// ------------------------------------------------------------
		// PLAYER ROLL CONDITIONS
		// ------------------------------------------------------------
		qboolean canPlayerRoll =
			(pm->ps->clientNum < MAX_CLIENTS) ? qtrue : qfalse;

		qboolean notFatigued =
			((pm->ps->userInt3 & (1 << FLAG_FATIGUED)) == 0) ? qtrue : qfalse;

		qboolean movePressed =
			(pm->cmd.rightmove != 0) ? qtrue : qfalse;

		qboolean forwardMoveWithForce =
			((pm->cmd.forwardmove != 0) &&
				(pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0))
			? qtrue : qfalse;

		// ------------------------------------------------------------
		// NPC ROLL CONDITIONS
		// ------------------------------------------------------------
		qboolean npcRoll = qfalse;

#ifdef _GAME
		if (pm->ps->clientNum >= MAX_CLIENTS &&
			self && self->NPC)
		{
			if (pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 &&
				self->enemy &&
				self->enemy->client &&
				self->enemy->enemy == self &&
				(PM_GoingToAttackDown(&self->enemy->client->ps) || !Q_irand(0, 2)) &&
				((self->client && self->client->NPC_class == CLASS_ALORA) ||
					(Q_irand(0, RANK_CAPTAIN) < self->NPC->rank)))
			{
				npcRoll = qtrue;
			}
		}
#endif

		// ------------------------------------------------------------
		// FINAL ROLL PERMISSION CHECK
		// ------------------------------------------------------------
		if ((canPlayerRoll && notFatigued && (movePressed || forwardMoveWithForce)) ||
			(npcRoll == qtrue))
		{
			int anim = BOTH_GETUP_BROLL_F;
			qboolean forceGetUp = qfalse;

			// ------------------------------------------------------------
			// DETERMINE ROLL DIRECTION
			// ------------------------------------------------------------
			qboolean onFront =
				(pm->ps->legsAnim == BOTH_KNOCKDOWN3 ||
					pm->ps->legsAnim == BOTH_KNOCKDOWN5 ||
					pm->ps->legsAnim == BOTH_SLAPDOWNRIGHT ||
					pm->ps->legsAnim == BOTH_SLAPDOWNLEFT ||
					pm->ps->legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
				? qtrue : qfalse;

			// Forward roll
			if (pm->cmd.forwardmove > 0)
			{
				anim = onFront ? BOTH_GETUP_FROLL_F : BOTH_GETUP_BROLL_F;
				forceGetUp = qtrue;
			}
			// Backward roll
			else if (pm->cmd.forwardmove < 0)
			{
				anim = onFront ? BOTH_GETUP_FROLL_B : BOTH_GETUP_BROLL_B;
				forceGetUp = qtrue;
			}
			// Right roll
			else if (pm->cmd.rightmove > 0)
			{
				anim = onFront ? BOTH_GETUP_FROLL_R : BOTH_GETUP_BROLL_R;
			}
			// Left roll
			else if (pm->cmd.rightmove < 0)
			{
				anim = onFront ? BOTH_GETUP_FROLL_L : BOTH_GETUP_BROLL_L;
			}
			// NPC random roll
			else
			{
				anim = onFront
					? PM_irand_timesync(BOTH_GETUP_FROLL_B, BOTH_GETUP_FROLL_R)
					: PM_irand_timesync(BOTH_GETUP_BROLL_B, BOTH_GETUP_BROLL_R);
			}

			// ------------------------------------------------------------
			// NPC SAFETY CHECKS
			// ------------------------------------------------------------
			if (pm->ps->clientNum >= MAX_CLIENTS)
			{
				if (!PM_CheckRollSafety(anim, 64))
				{
					// Try alternate direction
					if (onFront)
					{
						if (anim == BOTH_GETUP_FROLL_R) anim = BOTH_GETUP_FROLL_L;
						else if (anim == BOTH_GETUP_FROLL_F) anim = BOTH_GETUP_FROLL_B;
						else if (anim == BOTH_GETUP_FROLL_B) anim = BOTH_GETUP_FROLL_F;
						else anim = BOTH_GETUP_FROLL_L;

						if (!PM_CheckRollSafety(anim, 64))
						{
							return qfalse;
						}
					}
					else
					{
						if (anim == BOTH_GETUP_BROLL_R) anim = BOTH_GETUP_BROLL_L;
						else if (anim == BOTH_GETUP_BROLL_F) anim = BOTH_GETUP_BROLL_B;
						else if (anim == BOTH_GETUP_FROLL_B) anim = BOTH_GETUP_BROLL_F;
						else anim = BOTH_GETUP_BROLL_L;

						if (!PM_CheckRollSafety(anim, 64))
						{
							return qfalse;
						}
					}
				}
			}

			// ------------------------------------------------------------
			// APPLY ANIMATION
			// ------------------------------------------------------------
			pm->cmd.rightmove = 0;
			pm->cmd.forwardmove = 0;

			if (PM_LockedAnim(pm->ps->torsoAnim))
			{
				pm->ps->torsoTimer = 0;
			}
			if (PM_LockedAnim(pm->ps->legsAnim))
			{
				pm->ps->legsTimer = 0;
			}

			PM_SetAnim(SETANIM_BOTH, anim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);

			pm->ps->weaponTime = pm->ps->torsoTimer - 300;
			pm->ps->saberMove = LS_READY;
			pm->ps->saberBounceMove = LS_READY;
			pm->ps->saberBlocked = BLOCKED_NONE;

			// ------------------------------------------------------------
			// FORCE‑GETUP EFFECTS
			// ------------------------------------------------------------
			if (forceGetUp == qtrue)
			{
#ifdef _GAME
				// Safety guard to avoid C6011
				if (self && self->client)
				{
					if (self->client->playerTeam == NPCTEAM_ENEMY &&
						self->NPC &&
						self->NPC->blockedSpeechDebounceTime < level.time &&
						!Q_irand(0, 1))
					{
						PM_AddEvent(Q_irand(EV_COMBAT1, EV_COMBAT3));
						self->NPC->blockedSpeechDebounceTime = level.time + 1000;
					}

					if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
					{
						G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
					}
					else
					{
						G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEJUMP);
					}
				}
#endif
				pm->ps->weaponTime = 300;
			}

			return qtrue;
		}
	}

	return qfalse;
}

#ifdef _GAME
extern vmCvar_t g_npcQuickGetUp;
#endif
#define QUICK_GETUP_MIN_DOWN_TIME	1200 //item 319: least time in a knockdown before a quick getup (the fall)
#define QUICK_GETUP_MIN_FLOOR_TIME	300 //item 319: least time left on the floor after the cut
//item 319: Force powers that make an NPC a Force user. Force jump (levitation) and the saber skills don't count:
//many gunner NPC files give force jump only so the AI can jump
#define QUICK_GETUP_FORCE_USER_POWERS	(~(1 << FP_LEVITATION | 1 << FP_SABER_OFFENSE | 1 << FP_SABER_DEFENSE | 1 << FP_SABERTHROW))

qboolean PM_GettingUpFromKnockDown(const float standheight, const float crouchheight)
{
	const bgEntity_t* pEnt = pm_entSelf;
	const int legsAnim = pm->ps->legsAnim;

	// The MP knockdown (HANDEXTEND_KNOCKDOWN: vehicle hits, kicks, close range knockback) plays its knockdown
	// anim itself every frame (PM_Weapon) and does its own getup (forceDodgeAnim, w_force.c). Starting a getup
	// or roll here as well fights it: the knockdown anim restarts over and over until that getup.
	if (pm->ps->forceHandExtend == HANDEXTEND_KNOCKDOWN)
	{
		return qfalse;
	}

	// ------------------------------------------------------------
	// VALID KNOCKDOWN STATES
	// ------------------------------------------------------------
	if (legsAnim == BOTH_KNOCKDOWN1 ||
		legsAnim == BOTH_KNOCKDOWN2 ||
		legsAnim == BOTH_KNOCKDOWN3 ||
		legsAnim == BOTH_KNOCKDOWN4 ||
		legsAnim == BOTH_KNOCKDOWN5 ||
		legsAnim == BOTH_SLAPDOWNRIGHT ||
		legsAnim == BOTH_SLAPDOWNLEFT ||
		legsAnim == BOTH_PLAYER_PA_3_FLY ||
		legsAnim == BOTH_LK_DL_ST_T_SB_1_L ||
		legsAnim == BOTH_RELEASED)
	{
		const int minTimeLeft = G_MinGetUpTime(pm->ps);

#ifdef _GAME
		// Item 319 (DH 2026-11-10): gunners and other non-Force NPCs get up 1-2 s sooner after a knockdown (random
		// each time), so they don't lie on the floor waiting. Cut once per knockdown, never into the fall: at least
		// QUICK_GETUP_MIN_DOWN_TIME in the knockdown in all. Force users (any power but force jump / saber skills),
		// saber users, players and bots keep the full knockdown. g_npcQuickGetUp 0 = old behaviour, 2 = debug print.
		// Server only: NPCs are not predicted.
		if (g_npcQuickGetUp.integer
			&& pm->ps->clientNum >= MAX_CLIENTS && pm->ps->clientNum < ENTITYNUM_WORLD
			&& pEnt && pEnt->s.eType == ET_NPC
			&& (legsAnim == BOTH_KNOCKDOWN1 ||
				legsAnim == BOTH_KNOCKDOWN2 ||
				legsAnim == BOTH_KNOCKDOWN3 ||
				legsAnim == BOTH_KNOCKDOWN4 ||
				legsAnim == BOTH_KNOCKDOWN5 ||
				legsAnim == BOTH_SLAPDOWNRIGHT ||
				legsAnim == BOTH_SLAPDOWNLEFT)
			&& pm->ps->legsTimer > 0)
		{
			const gentity_t* quickEnt = &g_entities[pm->ps->clientNum];

			if (!TIMER_Exists(quickEnt, "quickGetUp") || TIMER_Done2(quickEnt, "quickGetUp", qtrue))
			{
				const int oldTimer = pm->ps->legsTimer;
				const qboolean forceUser = (pm->ps->weapon == WP_SABER
					|| (pm->ps->fd.forcePowersKnown & QUICK_GETUP_FORCE_USER_POWERS) != 0) ? qtrue : qfalse;

				if (!forceUser && pm->ps->stats[STAT_HEALTH] > 0)
				{
					const int animLength = BG_AnimLength(pEnt->localAnimIndex, (animNumber_t)legsAnim);
					const int timeDown = animLength - oldTimer;
					int minTimer = QUICK_GETUP_MIN_DOWN_TIME - timeDown;
					int newTimer = oldTimer - Q_irand(1000, 2000);

					if (minTimer < QUICK_GETUP_MIN_FLOOR_TIME)
					{
						minTimer = QUICK_GETUP_MIN_FLOOR_TIME;
					}
					if (newTimer < minTimer)
					{
						newTimer = minTimer;
					}
					if (newTimer < oldTimer)
					{
						if (pm->ps->torsoAnim == legsAnim)
						{
							pm->ps->torsoTimer = newTimer;
						}
						pm->ps->legsTimer = newTimer;
					}
				}
				if (g_npcQuickGetUp.integer > 1)
				{
					Com_Printf("quick getup: %s anim %d timer %d -> %d (force user %d, powers 0x%x, weapon %d, on ground %d)\n",
						quickEnt->NPC_type ? quickEnt->NPC_type : "?", legsAnim, oldTimer, pm->ps->legsTimer,
						(int)forceUser, (unsigned)pm->ps->fd.forcePowersKnown, pm->ps->weapon, pm->ps->groundEntityNum != ENTITYNUM_NONE ? 1 : 0);
				}
				//don't look at this knockdown again
				TIMER_Set(quickEnt, "quickGetUp", pm->ps->legsTimer + 1000);
			}
		}
#endif

		// ------------------------------------------------------------
		// ROLL GETUP OPTION (only when timer is nearly done)
		// ------------------------------------------------------------
		if (pm->ps->legsTimer <= minTimeLeft)
		{
			if (PM_CheckRollGetup() == qtrue)
			{
				pm->cmd.rightmove = 0;
				pm->cmd.forwardmove = 0;
				return qtrue;
			}
		}

#ifdef _GAME
		// ------------------------------------------------------------
		// NPC "no straight getup" timer
		// ------------------------------------------------------------
		if (TIMER_Exists(&g_entities[pm->ps->clientNum], "noGetUpStraight"))
		{
			if (!TIMER_Done2(&g_entities[pm->ps->clientNum], "noGetUpStraight", qtrue))
			{
				if (pm->ps->legsTimer <= minTimeLeft)
				{
					pm->ps->legsTimer = minTimeLeft + 1;
				}
			}
		}
#endif

		// ------------------------------------------------------------
		// STRAIGHT GETUP CONDITIONS
		// ------------------------------------------------------------
		qboolean knockdownOver =
			(pm->ps->legsTimer == 0) ? qtrue : qfalse;

		qboolean strongEnoughEarly =
			(pm->ps->legsTimer <= minTimeLeft) ? qtrue : qfalse;

		qboolean tryingToGetUp =
			((pm->cmd.upmove > 0) || (pEnt->s.NPC_class == CLASS_ALORA))
			? qtrue : qfalse;

		if (knockdownOver == qtrue ||
			(strongEnoughEarly == qtrue && tryingToGetUp == qtrue))
		{
			// ------------------------------------------------------------
			// CROUCH GETUP
			// ------------------------------------------------------------
			if (pm->cmd.upmove < 0)
			{
				return PM_CrouchGetup(crouchheight);
			}

			// ------------------------------------------------------------
			// TRY TO STAND UP
			// ------------------------------------------------------------
			trace_t trace = { 0 };
			pm->maxs[2] = standheight;

			pm->trace(&trace,
				pm->ps->origin,
				pm->mins,
				pm->maxs,
				pm->ps->origin,
				pm->ps->clientNum,
				pm->tracemask);

			if (trace.allsolid == qfalse)
			{
				// ------------------------------------------------------------
				// SELECT GETUP ANIMATION
				// ------------------------------------------------------------
				int anim = BOTH_GETUP1;
				qboolean forceGetUp = qfalse;

				pm->maxs[2] = standheight;
				pm->ps->viewheight = standheight + STANDARD_VIEWHEIGHT_OFFSET;

				switch (legsAnim)
				{
				case BOTH_KNOCKDOWN1_MD9:
				case BOTH_KNOCKDOWN1:
					if ((pm->ps->clientNum && pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0) ||
						(pm->ps->clientNum < MAX_CLIENTS &&
							!(pm->ps->userInt3 & (1 << FLAG_FATIGUED)) &&
							pm->cmd.upmove > 0 &&
							pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0))
					{
						anim = PM_irand_timesync(BOTH_FORCE_GETUP_B1, BOTH_FORCE_GETUP_B6);
						forceGetUp = qtrue;
					}
					else
					{
						anim = BOTH_GETUP1;
					}
					break;

				case BOTH_KNOCKDOWN2_MD9:
				case BOTH_KNOCKDOWN2:
				case BOTH_PLAYER_PA_3_FLY:
					if ((pm->ps->clientNum && pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0) ||
						(pm->ps->clientNum < MAX_CLIENTS &&
							!(pm->ps->userInt3 & (1 << FLAG_FATIGUED)) &&
							pm->cmd.upmove > 0 &&
							pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0))
					{
						anim = PM_irand_timesync(BOTH_FORCE_GETUP_B1, BOTH_FORCE_GETUP_B6);
						forceGetUp = qtrue;
					}
					else
					{
						anim = BOTH_GETUP2;
					}
					break;

				case BOTH_KNOCKDOWN3_MD9:
				case BOTH_KNOCKDOWN3:
					if ((pm->ps->clientNum && pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0) ||
						(pm->ps->clientNum < MAX_CLIENTS &&
							!(pm->ps->userInt3 & (1 << FLAG_FATIGUED)) &&
							pm->cmd.upmove > 0 &&
							pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0))
					{
						anim = PM_irand_timesync(BOTH_FORCE_GETUP_F1, BOTH_FORCE_GETUP_F2);
						forceGetUp = qtrue;
					}
					else
					{
						anim = BOTH_GETUP3;
					}
					break;

				case BOTH_KNOCKDOWN4_MD9:
				case BOTH_KNOCKDOWN4:
				case BOTH_RELEASED:
					if ((pm->ps->clientNum && pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0) ||
						(pm->ps->clientNum < MAX_CLIENTS &&
							!(pm->ps->userInt3 & (1 << FLAG_FATIGUED)) &&
							pm->cmd.upmove > 0 &&
							pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0))
					{
						anim = PM_irand_timesync(BOTH_FORCE_GETUP_B1, BOTH_FORCE_GETUP_B6);
						forceGetUp = qtrue;
					}
					else
					{
						anim = BOTH_GETUP4;
					}
					break;

				case BOTH_KNOCKDOWN5:
				case BOTH_SLAPDOWNRIGHT:
				case BOTH_SLAPDOWNLEFT:
				case BOTH_LK_DL_ST_T_SB_1_L:
					if ((pm->ps->clientNum && pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0) ||
						(pm->ps->clientNum < MAX_CLIENTS &&
							!(pm->ps->userInt3 & (1 << FLAG_FATIGUED)) &&
							pm->cmd.upmove > 0 &&
							pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0))
					{
						anim = PM_irand_timesync(BOTH_FORCE_GETUP_F1, BOTH_FORCE_GETUP_F2);
						forceGetUp = qtrue;
					}
					else
					{
						anim = BOTH_GETUP5;
					}
					break;

				default:
					break;
				}

				// ------------------------------------------------------------
				// FORCE‑GETUP EFFECTS
				// ------------------------------------------------------------
				if (forceGetUp == qtrue)
				{
#ifdef _GAME
					gentity_t* self = &g_entities[pm->ps->clientNum];

					// Safety guard for C6011
					if (self && self->client)
					{
						if (self->client->playerTeam == NPCTEAM_ENEMY &&
							self->NPC &&
							self->NPC->blockedSpeechDebounceTime < level.time &&
							!Q_irand(0, 1))
						{
							PM_AddEvent(Q_irand(EV_COMBAT1, EV_COMBAT3));
							self->NPC->blockedSpeechDebounceTime = level.time + 1000;
						}

						if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
						{
							G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
						}
						else
						{
							G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEJUMP);
						}
					}
#endif
					pm->ps->weaponTime = 300;
				}

				// ------------------------------------------------------------
				// APPLY ANIMATION
				// ------------------------------------------------------------
				if (PM_LockedAnim(pm->ps->torsoAnim))
				{
					pm->ps->torsoTimer = 0;
				}
				if (PM_LockedAnim(pm->ps->legsAnim))
				{
					pm->ps->legsTimer = 0;
				}

				PM_SetAnim(SETANIM_BOTH, anim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);

				pm->ps->saberMove = LS_READY;
				pm->ps->saberBounceMove = LS_READY;
				pm->ps->saberBlocked = BLOCKED_NONE;

				return qtrue;
			}

			// Standing blocked → try crouch getup
			return PM_CrouchGetup(crouchheight);
		}

		// ------------------------------------------------------------
		// SPECIAL ROLL CMD FOR THIS ANIM
		// ------------------------------------------------------------
		if (legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
		{
			PM_CmdForRoll(pm->ps, legsAnim, &pm->cmd);
		}
		else
		{
			pm->cmd.rightmove = 0;
			pm->cmd.forwardmove = 0;
		}
	}

	return qfalse;
}