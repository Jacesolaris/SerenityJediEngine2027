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

#include "common_headers.h"

#include "../rd-common/tr_public.h"

// bg_pmove.c -- both games player movement code
// takes a playerstate and a usercmd as input and returns a modified playerstate

// define GAME_INCLUDE so that g_public.h does not define the
// short, server-visible gclient_t and gentity_t structures,
// because we define the full size ones in this file

#define	GAME_INCLUDE
#include "../qcommon/q_shared.h"
#include "g_shared.h"
#include "bg_local.h"
#include "g_local.h"
#include "g_functions.h"
#include "anims.h"
#include "../cgame/cg_local.h"
#include "wp_saber.h"
#include "g_vehicles.h"
#include "game/bg_modelanims.h"
#include <cfloat>

extern qboolean G_DoDismemberment(gentity_t* self, vec3_t point, int mod, int hit_loc, qboolean force = qfalse);
extern qboolean G_EntIsUnlockedDoor(int entityNum);
extern qboolean G_EntIsDoor(int entityNum);
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold = 0.0f);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern qboolean Q3_TaskIDPending(const gentity_t* ent, taskID_t taskType);
extern qboolean WP_SaberLose(gentity_t* self, vec3_t throw_dir);
extern int Jedi_ReCalcParryTime(const gentity_t* self, evasionType_t evasionType);
extern qboolean PM_HasAnimation(const gentity_t* ent, int animation);
extern saberMoveName_t PM_SaberAnimTransitionMove(saberMoveName_t curmove, saberMoveName_t newmove);
extern saberMoveName_t PM_AttackMoveForQuad(int quad);
extern qboolean PM_SaberInTransition(int move);
extern qboolean PM_SaberInTransitionAny(int move);
extern qboolean PM_SaberInBounce(const int move);
extern qboolean PM_SaberInSpecialAttack(int anim);
extern qboolean PM_SaberInAttack(int move);
extern saberMoveName_t PM_SaberBounceForAttack(int move);
extern saberMoveName_t PM_SaberAttackForMovement(int forwardmove, int rightmove, int curmove);
extern saberMoveName_t PM_BrokenParryForParry(int move);
extern saberMoveName_t PM_KnockawayForParry(int move);
extern qboolean PM_SaberInbackblock(int move);
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_SaberInKnockaway(int move);
extern qboolean PM_SaberInBrokenParry(int move);
extern qboolean PM_SaberInReflect(int move);
extern qboolean PM_SaberInIdle(int move);
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInReturn(int move);
extern qboolean PM_SaberKataDone(const int curmove, const int newmove);
extern qboolean PM_SaberInSpecial(int move);
extern qboolean PM_InDeathAnim();
extern qboolean PM_StandingAnim(int anim);
extern qboolean PM_KickMove(int move);
extern qboolean PM_KickingAnim(int anim);
extern qboolean PM_InAirKickingAnim(int anim);
extern qboolean PM_SuperBreakLoseAnim(int anim);
extern qboolean PM_SuperBreakWinAnim(int anim);
extern qboolean PM_InCartwheel(int anim);
extern qboolean PM_InButterfly(int anim);
extern qboolean PM_CanRollFromSoulCal(const playerState_t* ps);
extern saberMoveName_t PM_SaberBackflipAttackMove();
extern qboolean PM_CheckBackflipAttackMove();
extern qboolean PM_SaberInDamageMove(int move);
extern saberMoveName_t PM_SaberLungeAttackMove(qboolean fallback_to_normal_lunge);
extern qboolean PM_InSecondaryStyle();
extern qboolean PM_KnockDownAnimExtended(int anim);
extern void G_StartMatrixEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
extern void G_StartStasisEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
extern void WP_ForcePowerStop(gentity_t* self, forcePowers_t force_power);
extern qboolean WP_ForcePowerAvailable(const gentity_t* self, forcePowers_t force_power, int override_amt);
extern void WP_ForcePowerDrain(const gentity_t* self, forcePowers_t force_power, int override_amt);
extern float G_ForceWallJumpStrength();
extern qboolean G_CheckRollSafety(const gentity_t* self, int anim, float test_dist);
extern saberMoveName_t PM_CheckPullAttack();
extern qboolean JET_Flying(const gentity_t* self);
extern void JET_FlyStart(gentity_t* self);
extern void jet_fly_stop(gentity_t* self);
extern qboolean PM_LockedAnim(int anim);
extern qboolean G_TryingKataAttack(const usercmd_t* cmd);
extern qboolean G_TryingCartwheel(const gentity_t* self, const usercmd_t* cmd);
extern qboolean G_TryingJumpAttack(gentity_t* self, usercmd_t* cmd);
extern qboolean G_TryingJumpForwardAttack(const gentity_t* self, const usercmd_t* cmd);
extern void WP_SaberSwingSound(const gentity_t* ent, int saberNum, swingType_t swing_type);
extern qboolean WP_UseFirstValidSaberStyle(const gentity_t* ent, int* saberAnimLevel);
extern qboolean PM_SaberInAttackPure(int move);
qboolean PM_InKnockDown(const playerState_t* ps);
qboolean PM_InGetUp(const playerState_t* ps);
qboolean PM_InRoll(const playerState_t* ps);
qboolean PM_SpinningSaberAnim(int anim);
qboolean PM_GettingUpFromKnockDown(const float standheight, const float crouchheight);
qboolean PM_SpinningAnim(int anim);
qboolean PM_FlippingAnim(int anim);
qboolean PM_PainAnim(int anim);
qboolean PM_RollingAnim(int anim);
qboolean PM_SwimmingAnim(int anim);
qboolean PM_InReboundJump(int anim);
qboolean PM_ForceJumpingAnim(int anim);
void PM_CmdForRoll(playerState_t* ps, usercmd_t* p_Cmd);
void PM_AddFatigue(playerState_t* ps, int fatigue);
extern qboolean PlayerAffectedByStasis();
extern void ForceDestruction(gentity_t* self);
extern qboolean WP_SaberStyleValidForSaber(const gentity_t* ent, int saberAnimLevel);
extern void ItemUse_Jetpack(const gentity_t* ent);
extern void Jetpack_Off(const gentity_t* ent);
extern qboolean IsSurrendering(const gentity_t* self);
extern qboolean PM_IsInBlockingAnim(int move);
extern qboolean PM_StandingidleAnim(int move);
extern qboolean PM_SaberDoDamageAnim(int anim);
extern qboolean PM_KnockDownAnim(int anim);
extern qboolean PM_SaberInKata(saberMoveName_t saberMove);
extern qboolean PM_InKataAnim(const int anim);
extern cvar_t* g_DebugSaberCombat;
extern cvar_t* g_allowslipping;
extern cvar_t* g_allowClimbing;
extern cvar_t* g_AllowLedgeGrab;
extern cvar_t* g_ledgeGrabMinAir;
extern cvar_t* g_saberAutoBlocking;
extern int parry_debounce[];
extern qboolean cg_usingInFrontOf;
extern qboolean player_locked;
extern qboolean MatrixMode;
qboolean waterForceJump;
extern cvar_t* g_timescale;
extern cvar_t* g_speederControlScheme;
extern cvar_t* d_slowmodeath;
extern cvar_t* g_longLeapCinematic;
extern cvar_t* d_slowmoaction;
extern cvar_t* g_saberNewControlScheme;
extern cvar_t* g_stepSlideFix;
extern cvar_t* g_noIgniteTwirl;
extern void TurnBarrierOff(gentity_t* ent);
extern cvar_t* g_HitTracking;
extern void PM_RemoveGunnerAimFlag(qboolean removeFlag);
extern qboolean PM_SaberInSmashdown(saberMoveName_t saberMove);

int PM_BlockingPoseForsaber_anim_levelDual(void);
int PM_BlockingPoseForsaber_anim_levelStaff(void);
int PM_BlockingPoseForsaber_anim_levelSingle(void);
int PM_IdlePoseForsaber_anim_level();
int PM_irand_timesync(const int val1, const int val2);

static void pm_set_water_level_at_point(vec3_t org, int* waterlevel, int* watertype);

constexpr auto FLY_NONE = 0;
constexpr auto FLY_NORMAL = 1;
constexpr auto FLY_VEHICLE = 2;
constexpr auto FLY_HOVER = 3;
int Flying = FLY_NONE;

pmove_t* pm;
pml_t pml;

// movement parameters
float pm_ladderScale = 0.7f;
constexpr float pm_stopspeed = 100.0f;
constexpr float pm_duckScale = 0.50f;
constexpr float pm_swimScale = 0.50f;
constexpr float pm_Laddeeraccelerate = 1.0f;
constexpr float pm_vehicleaccelerate = 36.0f;
constexpr float pm_accelerate = 12.0f;
constexpr float pm_airaccelerate = 4.0f;
constexpr float pm_wateraccelerate = 4.0f;
constexpr float pm_flyaccelerate = 8.0f;
constexpr float pm_friction = 6.0f;
constexpr float pm_waterfriction = 1.0f;
constexpr float pm_flightfriction = 3.0f;
constexpr float pm_airDecelRate = 1.35f; //Used for air deceleration away from current movement velocity

int c_pmove = 0;

extern void PM_SetTorsoAnimTimer(gentity_t* ent, int* torsoAnimTimer, int time);
extern void PM_SetLegsAnimTimer(gentity_t* ent, int* legsAnimTimer, int time);
extern void PM_TorsoAnimation();
extern int PM_TorsoAnimForFrame(gentity_t* ent, int torso_frame);
extern int PM_AnimLength(int index, animNumber_t anim);
extern qboolean PM_InOnGroundAnim(playerState_t* ps);
extern weaponInfo_t cg_weapons[WP_NUM_WEAPONS];
extern int PM_PickAnim(const gentity_t* self, int minAnim, int maxAnim);
extern void DoImpact(gentity_t* self, gentity_t* other, qboolean damageSelf, const trace_t* trace);
extern saberMoveName_t transitionMove[Q_NUM_QUADS][Q_NUM_QUADS];
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
extern qboolean G_ControlledByPlayer(const gentity_t* self);

static Vehicle_t* PM_RidingVehicle()
{
	return G_IsRidingVehicle(pm->gent);
}

qboolean PM_ControlledByPlayer()
{
	return G_ControlledByPlayer(pm->gent);
}

qboolean BG_UnrestrainedPitchRoll()
{
	return qfalse;
}

qboolean BG_AllowThirdPersonSpecialMove(const playerState_t* ps)
{
	return static_cast<qboolean>((cg.renderingThirdPerson || cg_trueguns.integer || ps->weapon == WP_SABER || ps->weapon == WP_MELEE) && !cg.zoomMode);
}

/*
===============
PM_AddEvent

===============
*/

void PM_AddEvent(const int new_event)
{
	AddEventToPlayerstate(new_event, 0, pm->ps);
}

void PM_AddEventWithParm(const int new_event, const int parm)
{
	AddEventToPlayerstate(new_event, parm, pm->ps);
}

static qboolean PM_PredictJumpSafe()
{
	return qtrue;
}

static void PM_GrabWallForJump(const int anim)
{
	//NOTE!!! assumes an appropriate anim is being passed in!!!
	PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_RESTART | SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	PM_AddEvent(EV_JUMP); //make sound for grab
	pm->ps->pm_flags |= PMF_STUCK_TO_WALL;
}

//The FP cost of Force Fall
constexpr auto FM_FORCEFALL = 10;

//the velocity to which Force Fall activates and tries to slow you to.
constexpr auto FORCEFALLVELOCITY = -250;

//Rate at which the player brakes
int ForceFallBrakeRate[NUM_FORCE_POWER_LEVELS] =
{
	0, //Can't brake with zero Force Jump skills
	60,
	80,
	100,
};

//time between Force Fall braking actions.
constexpr auto FORCEFALLDEBOUNCE = 100;

static qboolean PM_CanForceFall()
{
	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	if (!PM_InRoll(pm->ps) // not rolling
		&& !PM_InKnockDown(pm->ps) // not knocked down
		&& !PM_InDeathAnim() // not dead
		&& !PM_SaberInSpecialAttack(pm->ps->torsoAnim) // not doing special attack
		&& !PM_SaberInAttack(pm->ps->saberMove) // not attacking
		&& !(pm->ps->pm_flags & PMF_JUMP_HELD) // have to have released jump since last press
		&& pm->cmd.upmove > 10 // pressing the jump button
		&& pm->ps->velocity[2] < FORCEFALLVELOCITY // falling
		&& pm->ps->groundEntityNum == ENTITYNUM_NONE // in the air
		&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //have force jump level 2 or above
		&& pm->ps->forcePower > FM_FORCEFALL // have atleast 5 force power points
		&& pm->waterlevel < 2 // above water level
		&& pm->ps->gravity > 0) // not in zero-g
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean PM_InForceFall()
{
	const char* info = CG_ConfigString(CS_SERVERINFO);
	const char* s = Info_ValueForKey(info, "mapname");

	if (in_camera || strcmp(s, "doom_shields") == 0)
	{
		return qfalse;
	}
	const int ff_debounce = pm->ps->forcePowerDebounce[FP_LEVITATION] - pm->ps->forcePowerLevel[FP_LEVITATION] * 100;

	// can player force fall?
	if (PM_CanForceFall())
	{
		PM_SetAnim(pm, SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 150);

		// reduce falling velocity to a safe speed at set intervals
		if (ff_debounce + FORCEFALLDEBOUNCE < pm->cmd.serverTime)
		{
			if (pm->ps->velocity[2] < FORCEFALLVELOCITY)
			{
				if (FORCEFALLVELOCITY - pm->ps->velocity[2] < ForceFallBrakeRate[pm->ps->forcePowerLevel[
					FP_LEVITATION]])
				{
					pm->ps->velocity[2] = FORCEFALLVELOCITY;
				}
				else
				{
					pm->ps->velocity[2] += ForceFallBrakeRate[pm->ps->forcePowerLevel[FP_LEVITATION]];
				}
			}
		}

		pm->ps->powerups[PW_INVINCIBLE] = pm->cmd.serverTime + 100;

		// is it time to reduce the players force power
		if (pm->ps->forcePowerDebounce[FP_LEVITATION] < pm->cmd.serverTime)
		{
			int force_mana_modifier = 0;
			// reduced the use of force power for duel and power duel matches
			if (pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_2)
			{
				force_mana_modifier = -4;
			}
			WP_ForcePowerDrain(pm->gent, FP_HEAL, FM_FORCEFALL + force_mana_modifier);

			// removes force power at a rate of 0.1 secs * force jump level
			pm->ps->forcePowerDebounce[FP_LEVITATION] = pm->cmd.serverTime + pm->ps->forcePowerLevel[FP_LEVITATION] *
				100;
		}

		// player is force falling
		return qtrue;
	}

	// player is not force falling
	return qfalse;
}

qboolean PM_CheckGrabWall(const trace_t* trace)
{
	if (!pm->gent || !pm->gent->client)
	{
		return qfalse;
	}
	if (pm->gent->health <= 0)
	{
		//must be alive
		return qfalse;
	}
	if (pm->gent->client->ps.groundEntityNum != ENTITYNUM_NONE)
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
	if (pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1)
	{
		//must have at least FJ 1
		return qfalse;
	}
	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1)
	{
		//player must have force jump 3
		return qfalse;
	}
	if (pm->ps->saber[0].saberFlags & SFL_NO_WALL_GRAB)
	{
		return qfalse;
	}
	if (pm->ps->dualSabers
		&& pm->ps->saber[1].saberFlags & SFL_NO_WALL_GRAB)
	{
		return qfalse;
	}
	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		//player
		//only if we were in a longjump
		if (pm->ps->legsAnim != BOTH_FORCELONGLEAP_START
			&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_ATTACK
			&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START
			&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_ATTACK)
		{
			return qfalse;
		}
		//hit a flat wall during our long jump, see if we should grab it
		vec3_t moveDir = {};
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
		//grab it!
		//FIXME: stop Matrix effect!
		VectorClear(pm->ps->velocity);
		//FIXME: stop slidemove!
		//NOTE: we know it's forward, so...
		PM_GrabWallForJump(BOTH_FORCEWALLREBOUND_FORWARD);
		return qtrue;
	}
	//NPCs
	if (PM_InReboundJump(pm->ps->legsAnim))
	{
		//already in a rebound!
		return qfalse;
	}
	if (pm->ps->eFlags & EF_FORCE_GRIPPED)
	{
		//being gripped!
		return qfalse;
	}
	if (pm->ps->eFlags & EF_FORCE_GRASPED)
	{
		//being gripped!
		return qfalse;
	}
	if (pm->gent->NPC && pm->gent->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
	{
		//faling to our death!
		return qfalse;
	}
	//FIXME: random chance, based on skill/rank?
	if (pm->ps->legsAnim != BOTH_FORCELONGLEAP_START
		&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_ATTACK
		&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START
		&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_ATTACK)
	{
		//not in a long-jump
		if (!pm->gent->enemy)
		{
			//no enemy
			return qfalse;
		}
		//see if the enemy is in the direction of the wall or above us
		//if ( pm->gent->enemy->currentOrigin[2] < (pm->ps->origin[2]-128) )
		{
			//enemy is way below us
			vec3_t enemy_dir = {};
			VectorSubtract(pm->gent->enemy->currentOrigin, pm->ps->origin, enemy_dir);
			enemy_dir[2] = 0;
			VectorNormalize(enemy_dir);
			if (DotProduct(enemy_dir, trace->plane.normal) < 0.65f)
			{
				//jumping off this wall would not launch me in the general direction of my enemy
				return qfalse;
			}
		}
	}
	//FIXME: check for ground close beneath us?
	//FIXME: check for obstructions in the dir we're going to jump
	//		- including "do not enter" brushes!
	//hit a flat wall during our long jump, see if we should grab it
	vec3_t moveDir = {};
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
	vec3_t facing_angles = {}, wall_dir = {}, fwd_dir = {}, rt_dir = {};
	VectorSubtract(trace->endpos, pm->gent->lastOrigin, wall_dir);
	wall_dir[2] = 0;
	VectorNormalize(wall_dir);
	VectorSet(facing_angles, 0, pm->ps->viewangles[YAW], 0);
	AngleVectors(facing_angles, fwd_dir, rt_dir, nullptr);
	const float f_dot = DotProduct(fwd_dir, wall_dir);
	if (fabs(f_dot) >= 0.5f)
	{
		//hit a wall in front/behind
		if (f_dot > 0.0f)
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
	else if (DotProduct(rt_dir, wall_dir) > 0)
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
	//return qfalse;
}

/*
===============
qboolean PM_ClientImpact( trace_t *trace, qboolean damageSelf )

===============
*/
qboolean PM_ClientImpact(const trace_t* trace, const qboolean damageSelf)
{
	const int other_entity_num = trace->entityNum;

	if (!pm->gent)
	{
		return qfalse;
	}

	const gentity_t* traceEnt = &g_entities[other_entity_num];

	if (other_entity_num == ENTITYNUM_WORLD || traceEnt->bmodel && traceEnt->s.pos.trType == TR_STATIONARY)
	{
		//hit world or a non-moving brush
		if (PM_CheckGrabWall(trace))
		{
			//stopped on the wall
			return qtrue;
		}
	}

	if (VectorLength(pm->ps->velocity) * (pm->gent->mass / 10) >= 100 && (pm->gent->client->NPC_class == CLASS_VEHICLE
		|| pm->ps->lastOnGround + 100 < level.time))
	{
		DoImpact(pm->gent, &g_entities[other_entity_num], damageSelf, trace);
	}

	if (other_entity_num >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}

	if (!traceEnt || !(traceEnt->contents & pm->tracemask))
	{
		//it's dead or not in my way anymore
		return qtrue;
	}

	return qfalse;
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
	if (pm->numtouch == MAXTOUCH)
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
	pm->touchents[pm->numtouch] = entityNum;
	pm->numtouch++;
}

/*
==================
PM_ClipVelocity

Slide off of the impacting surface

  This will pull you down onto slopes if heading away from
  them and push you up them as you go up them.
  Also stops you when you hit walls.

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
	const float old_in_z = in[2];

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
	if (g_stepSlideFix->integer)
	{
		if (pm->ps->clientNum < MAX_CLIENTS //normal player
			&& normal[2] < MIN_WALK_NORMAL) //sliding against a steep slope
		{
			if (pm->ps->groundEntityNum != ENTITYNUM_NONE) //on the ground
			{
				//if walking on the ground, don't slide up slopes that are too steep to walk on
				out[2] = old_in_z;
			}
		}
	}
}

/*
==================
PM_Friction

Handles both ground friction and water friction
==================
*/
static void PM_Friction()
{
	vec3_t vec = {};
	float control = 0.0f;
	float friction = pm->ps->friction;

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
		// FIXME: still have z friction underwater?
		return;
	}

	float drop = 0;

	// apply ground friction, even if on ladder
	if (pm->gent
		&& pm->gent->client
		&& pm->gent->client->NPC_class == CLASS_VEHICLE && pm->gent->m_pVehicle
		&& pm->gent->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
	{
		friction = pm->gent->m_pVehicle->m_pVehicleInfo->friction;

		if (pm->gent->m_pVehicle && pm->gent->m_pVehicle->m_pVehicleInfo->hoverHeight > 0)
		{
			//in a hovering vehicle, have air control
			if (pm->gent->m_pVehicle->m_ulFlags & VEH_FLYING)
			{
				friction = 0.10f;
			}
		}

		if (!(pm->ps->pm_flags & PMF_TIME_KNOCKBACK) && !(pm->ps->pm_flags & PMF_TIME_NOFRICTION))
		{
			control = speed < pm_stopspeed ? pm_stopspeed : speed;
			drop += control * friction * pml.frametime;
		}
	}
	else if (Flying != FLY_NORMAL)
	{
		if (pm->watertype & CONTENTS_LADDER || pm->waterlevel <= 1)
		{
			if (pm->watertype & CONTENTS_LADDER || pml.walking && !(pml.groundTrace.surfaceFlags & SURF_SLICK))
			{
				// if getting knocked back, no friction
				if (!(pm->ps->pm_flags & PMF_TIME_KNOCKBACK) && !(pm->ps->pm_flags & PMF_TIME_NOFRICTION))
				{
					if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
						|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
						|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND
						|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START // the force jump dash slides as the long leap
						|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK
						|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND)
					{
						//super forward jump
						if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
						{
							//not in air
							if (pm->cmd.forwardmove < 0)
							{
								//trying to hold back some
								friction *= 0.5f; //0.25f;
							}
							else
							{
								//free slide
								friction *= 0.2f; //0.1f;
							}
							if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND)
							{
								//landing slide 20% shorter (slide distance scales with 1/friction: 1/0.8 = 1.25)
								friction *= 1.25f;
							}
							pm->cmd.forwardmove = pm->cmd.rightmove = 0;
							if (pml.groundPlane && (pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND))
							{
								G_PlayEffect("env/slide_dust", pml.groundTrace.endpos, pml.groundTrace.plane.normal);
							}
						}
					}
					control = speed < pm_stopspeed ? pm_stopspeed : speed;
					drop += control * friction * pml.frametime;
				}
			}
		}
	}
	else if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& pm->gent
		&& pm->gent->client
		&& (pm->gent->client->NPC_class == CLASS_BOBAFETT || pm->gent->client->NPC_class == CLASS_MANDO || pm->gent->
			client->NPC_class == CLASS_ROCKETTROOPER) && pm->gent->client->moveType == MT_FLYSWIM)
	{
		//player as Boba
		drop += speed * pm_waterfriction * pml.frametime;
	}

	if (Flying == FLY_VEHICLE)
	{
		if (!(pm->ps->pm_flags & PMF_TIME_KNOCKBACK) && !(pm->ps->pm_flags & PMF_TIME_NOFRICTION))
		{
			control = speed < pm_stopspeed ? pm_stopspeed : speed;
			drop += control * friction * pml.frametime;
		}
	}

	// apply water friction even if just wading
	if (!waterForceJump)
	{
		if (pm->waterlevel && !(pm->watertype & CONTENTS_LADDER))
		{
			drop += speed * pm_waterfriction * pm->waterlevel * pml.frametime;
		}
	}
	// If on a client then there is no friction
	else if (pm->ps->groundEntityNum < MAX_CLIENTS)
	{
		drop = 0;
	}

	// apply flying friction
	if (pm->ps->pm_type == PM_SPECTATOR)
	{
		drop += speed * pm_flightfriction * pml.frametime;
	}

	// scale the velocity
	float newspeed = speed - drop;
	if (newspeed < 0)
		newspeed = 0;

	newspeed /= speed;

	vel[0] = vel[0] * newspeed;
	vel[1] = vel[1] * newspeed;
	vel[2] = vel[2] * newspeed;
}

/*
==============
PM_Accelerate

Handles user intended acceleration
==============
*/

static void PM_Accelerate(vec3_t wishdir, const float wishspeed, const float accel)
{
	const float currentspeed = DotProduct(pm->ps->velocity, wishdir);

	const float addspeed = wishspeed - currentspeed;

	if (addspeed <= 0)
	{
		return;
	}
	float accelspeed = accel * pml.frametime * wishspeed;

	if (accelspeed > addspeed)
	{
		accelspeed = addspeed;
	}
	for (int i = 0; i < 3; i++)
	{
		pm->ps->velocity[i] += accelspeed * wishdir[i];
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
	int max = abs(cmd->forwardmove);

	if (abs(cmd->rightmove) > max)
	{
		max = abs(cmd->rightmove);
	}
	if (abs(cmd->upmove) > max)
	{
		max = abs(cmd->upmove);
	}
	if (!max)
	{
		return 0;
	}
	const float total = sqrt(static_cast<float>(cmd->forwardmove * cmd->forwardmove
		+ cmd->rightmove * cmd->rightmove
		+ cmd->upmove * cmd->upmove));

	const float scale = static_cast<float>(pm->ps->speed) * max / (127.0f * total);

	return scale;
}

/*
================
PM_SetMovementDir

Determine the rotation of the legs reletive
to the facing dir
================
*/
static void PM_SetMovementDir()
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

/*
=============
PM_CheckJump
=============
*/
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

qboolean PM_InWallHoldMove(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEWALLHOLD_BACK:
	case BOTH_FORCEWALLHOLD_FORWARD:
	case BOTH_FORCEWALLHOLD_LEFT:
	case BOTH_FORCEWALLHOLD_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InLedgeMove(const int anim)
{
	switch (anim)
	{
	case BOTH_LEDGE_WALL_IDLE: // (the two sets, 2026-12-13; 2026-12-17: missing here, the grab let go at once)
	case BOTH_LEDGE_WALL_LEFT:
	case BOTH_LEDGE_WALL_RIGHT:
	case BOTH_LEDGE_WALL_CLIMB:
	case BOTH_LEDGE_FREE_IDLE:
	case BOTH_LEDGE_FREE_LEFT:
	case BOTH_LEDGE_FREE_RIGHT:
	case BOTH_LEDGE_FREE_CLIMB1:
	case BOTH_LEDGE_FREE_CLIMB2:
	case BOTH_LEDGE_WALL_GRAB: // (the sets' own grabs, 2026-12-14)
	case BOTH_LEDGE_WALL_BIG_GRAB:
	case BOTH_LEDGE_FREE_GRAB:
	case BOTH_LEDGE_FREE_BIG_GRAB:
	case BOTH_LEDGE_GRAB_GALEN:
	case BOTH_LEDGE_HOLD_GALEN:
	case BOTH_LEDGE_HOLD_IDLE_GALEN:
	case BOTH_LEDGE_LEFT_GALEN:
	case BOTH_LEDGE_RIGHT_GALEN:
	case BOTH_LEDGE_MERCPULL_GALEN:
	case BOTH_LEDGE_JEDIPULL:
	case BOTH_LEDGE_JEDIPULL_GALEN:
	case BOTH_LEDGE_LEFT_MD9:
	case BOTH_LEDGE_RIGHT_MD9:
	case BOTH_LEDGE_MERCPULL_MD9:
	case BOTH_LEDGE_HOLD_MD9:
	case BOTH_LEDGE_GRAB_MD9:
	case BOTH_LEDGE_GRAB:
	case BOTH_LEDGE_HOLD:
	case BOTH_LEDGE_LEFT:
	case BOTH_LEDGE_RIGHT:
	case BOTH_LEDGE_MERCPULL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InAmputateMove(const int anim)
{
	switch (anim)
	{
	case BOTH_RIGHTHANDCHOPPEDOFF:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean In_LedgeIdle(const int anim)
{
	switch (anim)
	{
	case BOTH_LEDGE_WALL_IDLE: // (the two sets, 2026-12-13; 2026-12-17: missing here, the grab let go at once)
	case BOTH_LEDGE_WALL_LEFT:
	case BOTH_LEDGE_WALL_RIGHT:
	case BOTH_LEDGE_WALL_CLIMB:
	case BOTH_LEDGE_FREE_IDLE:
	case BOTH_LEDGE_FREE_LEFT:
	case BOTH_LEDGE_FREE_RIGHT:
	case BOTH_LEDGE_FREE_CLIMB1:
	case BOTH_LEDGE_FREE_CLIMB2:
	case BOTH_LEDGE_WALL_GRAB: // (the sets' own grabs, 2026-12-14)
	case BOTH_LEDGE_WALL_BIG_GRAB:
	case BOTH_LEDGE_FREE_GRAB:
	case BOTH_LEDGE_FREE_BIG_GRAB:
	case BOTH_LEDGE_LEFT:
	case BOTH_LEDGE_RIGHT:
	case BOTH_LEDGE_MERCPULL:
	case BOTH_LEDGE_GRAB_GALEN:
	case BOTH_LEDGE_HOLD_GALEN:
	case BOTH_LEDGE_HOLD_IDLE_GALEN:
	case BOTH_LEDGE_LEFT_GALEN:
	case BOTH_LEDGE_RIGHT_GALEN:
	case BOTH_LEDGE_MERCPULL_GALEN:
	case BOTH_LEDGE_JEDIPULL:
	case BOTH_LEDGE_JEDIPULL_GALEN:
	case BOTH_LEDGE_HOLD_MD9:
	case BOTH_LEDGE_GRAB_MD9:
	case BOTH_LEDGE_GRAB:
	case BOTH_LEDGE_HOLD:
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
	case BOTH_ALORA_FLIP_B_MD2_MD9:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_ALORA_FLIP_B_MD2:
	case BOTH_ALORA_FLIP_B:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InSpecialJump(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_ARIAL_LEFT_MD9:
	case BOTH_ARIAL_RIGHT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_LEFT:
	case BOTH_WALL_RUN_LEFT_STOP:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:

	case BOTH_FORCELONGLEAP_START:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCEJUMPDASH_START:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_FORCEWALLRUNFLIP_START:
	case BOTH_FORCEWALLRUNFLIP_END:
	case BOTH_FORCEWALLRUNFLIP_ALT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_FLIP_HOLD7:
	case BOTH_FLIP_LAND:
	case BOTH_A7_SOULCAL:
		return qtrue;
	default:;
	}
	if (PM_InReboundJump(anim))
	{
		return qtrue;
	}
	if (PM_InReboundHold(anim))
	{
		return qtrue;
	}
	if (PM_InReboundRelease(anim))
	{
		return qtrue;
	}
	if (PM_InBackFlip(anim))
	{
		return qtrue;
	}
	return qfalse;
}

extern void CG_PlayerLockedWeaponSpeech(int jumping);

qboolean PM_ForceJumpingUp(const gentity_t* gent)
{
	if (!gent || !gent->client)
	{
		return qfalse;
	}

	if (gent->NPC)
	{
		//this is ONLY for the player
		if (player
			&& player->client
			&& player->client->ps.viewEntity == gent->s.number)
		{
			//okay to jump if an NPC controlled by the player
		}
		else
		{
			return qfalse;
		}
	}

	if (!(gent->client->ps.forcePowersActive & 1 << FP_LEVITATION) && gent->client->ps.forceJumpCharge)
	{
		//already jumped and let go
		return qfalse;
	}

	if (PM_InSpecialJump(gent->client->ps.legsAnim))
	{
		return qfalse;
	}

	if (PM_InKnockDown(&gent->client->ps))
	{
		return qfalse;
	}

	if ((gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(gent)) && in_camera)
	{
		//player can't use force powers in cinematic
		return qfalse;
	}
	if (gent->client->ps.groundEntityNum == ENTITYNUM_NONE //in air
		&& (gent->client->ps.pm_flags & PMF_JUMPING && gent->client->ps.velocity[2] > 0)
		//jumped & going up or at water surface///*(gent->client->ps.waterHeightLevel==WHL_SHOULDERS&&gent->client->usercmd.upmove>0) ||*/
		&& gent->client->ps.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //force-jump capable
		&& !(gent->client->ps.pm_flags & PMF_TRIGGER_PUSHED)) //not pushed by a trigger
	{
		if (gent->flags & FL_LOCK_PLAYER_WEAPONS)
			// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		{
			CG_PlayerLockedWeaponSpeech(qtrue);
			return qfalse;
		}
		return qtrue;
	}
	return qfalse;
}

static void PM_JumpForDir()
{
	int anim = 0;
	if (pm->cmd.forwardmove > 0)
	{
		if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive()) //saber out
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
		if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive()) //saber out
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
	if (!PM_InDeathAnim())
	{
		PM_SetAnim(pm, SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE, 100); // Only blend over 100ms
	}
}

qboolean PM_GentCantJump(const gentity_t* gent)
{
	//FIXME: ugh, hacky, set a flag on NPC or something, please...
	if (gent && gent->client &&
		(gent->client->NPC_class == CLASS_ATST ||
			gent->client->NPC_class == CLASS_GONK ||
			gent->client->NPC_class == CLASS_MARK1 ||
			gent->client->NPC_class == CLASS_MARK2 ||
			gent->client->NPC_class == CLASS_MOUSE ||
			gent->client->NPC_class == CLASS_PROBE ||
			gent->client->NPC_class == CLASS_PROTOCOL ||
			gent->client->NPC_class == CLASS_R2D2 ||
			gent->client->NPC_class == CLASS_R5D2 ||
			gent->client->NPC_class == CLASS_SEEKER ||
			gent->client->NPC_class == CLASS_REMOTE ||
			gent->client->NPC_class == CLASS_SENTRY))
	{
		return qtrue;
	}
	return qfalse;
}

extern qboolean ValidAnimFileIndex(int index);

// a model with no real crouch anim: no BOTH_CROUCH1IDLE, or one that only repeats the stand pose (protocol droid,
// R2/R5, gonk, saber droid, the creatures). The player on it doesn't crouch (full height, PmoveSingle); the crouch key
// plays a taunt (G_NoCrouchTaunt, g_active.cpp)
qboolean PM_GentCantCrouch(const gentity_t* gent)
{
	if (!gent || !gent->client || !ValidAnimFileIndex(gent->client->clientInfo.animFileIndex))
	{
		return qfalse;
	}
	const animation_t* anims = level.knownAnimFileSets[gent->client->clientInfo.animFileIndex].animations;
	if (anims[BOTH_CROUCH1IDLE].numFrames <= 0)
	{
		return qtrue;
	}
	return anims[BOTH_CROUCH1IDLE].firstFrame == anims[BOTH_STAND1].firstFrame
		&& anims[BOTH_CROUCH1IDLE].numFrames == anims[BOTH_STAND1].numFrames ? qtrue : qfalse;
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

// Wall-runs only from a sprint (Jace/DH 2026-12-12): the player starts one (ground or air start) only while sprinting -
// PEF_SPRINTING / PEF_WEAPONSPRINTING, set by PM_Footsteps on the ground and kept through the jump. NPCs don't sprint:
// they keep their wall-runs. A wall-run that has started goes on without the sprint (and so does its wall-to-wall
// chain, PM_WallRunChain).
static qboolean PM_WallRunSprintOk()
{
	if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		return qtrue;
	}
	return pm->ps->PlayerEffectFlags & (1 << PEF_SPRINTING | 1 << PEF_WEAPONSPRINTING) ? qtrue : qfalse;
}

// a wall move (running up it, flipping or kicking off it) needs a wall: one that goes on up, past his head. What ends
// below that is a crate, a shelf or a ledge - he jumps on it or holds on to it. The wall was looked for from the feet
// to the hips only: a few units of a shelf's edge were a wall, and a jump at it threw him back off it.
// (2026-12-13, the team on kejim_post: "the crate pushes the character off". The short wall flip had this check.)
static qboolean PM_WallGoesOnUp(const vec3_t dir, const int contents)
{
	trace_t tr;
	vec3_t start = {}, end = {};
	// (a flat box, as wide as he is, 24 above his head)
	const vec3_t mins = { pm->mins[0], pm->mins[1], 0 }, maxs = { pm->maxs[0], pm->maxs[1], 0 };

	VectorCopy(pm->ps->origin, start);
	start[2] += 64.0f;
	VectorMA(start, 32.0f, dir, end);
	pm->trace(&tr, start, mins, maxs, end, pm->ps->clientNum, contents, static_cast<EG2_Collision>(0), 0);
	// (in solid there: no room above him)
	return !tr.allsolid && !tr.startsolid && tr.fraction < 1.0f ? qtrue : qfalse;
}

static qboolean PM_CheckJump()
{
	//Don't allow jump until all buttons are up
	if (pm->ps->pm_flags & PMF_RESPAWNED)
	{
		return qfalse;
	}

	if (PM_InKnockDown(pm->ps) || PM_InRoll(pm->ps))
	{
		//in knockdown
		return qfalse;
	}

	if (PM_GentCantJump(pm->gent))
	{
		return qfalse;
	}

	if (PM_KickingAnim(pm->ps->legsAnim) && !PM_InAirKickingAnim(pm->ps->legsAnim))
	{
		//can't jump when in a kicking anim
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

#if METROID_JUMP
	if (pm->ps->hookhasbeenfired || pm->cmd.buttons & BUTTON_GRAPPLE)
	{
		//  turn off force levitation if grapple is used
		// also remove protection from a fall
		pm->ps->forcePowersActive &= ~(1 << FP_LEVITATION);
		pm->ps->forceJumpZStart = 0;
	}
	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& pm->gent && pm->gent->client && pm->ps->jetpackFuel > 10
		&& (pm->gent->client->NPC_class == CLASS_BOBAFETT ||
			pm->gent->client->NPC_class == CLASS_MANDO ||
			pm->gent->client->NPC_class == CLASS_ROCKETTROOPER))
	{
		//player playing as boba fett
		if (pm->cmd.upmove > 0)
		{
			//turn on/go up
			if (pm->ps->groundEntityNum == ENTITYNUM_NONE && !(pm->ps->pm_flags & PMF_JUMP_HELD))
			{
				//double-tap - must activate while in air
				ItemUse_Jetpack(&g_entities[pm->ps->clientNum]);
				if (!JET_Flying(pm->gent))
				{
					JET_FlyStart(pm->gent);
				}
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
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND)
			{
				//in the middle of a force long-jump
				if ((pm->ps->legsAnim == BOTH_FORCELONGLEAP_START || pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK)
					&& pm->ps->legsAnimTimer > 0)
				{
					//in the air
					vec3_t j_fwd_angs = {}, j_fwd_vec = {};
					VectorSet(j_fwd_angs, 0, pm->ps->viewangles[YAW], 0);
					AngleVectors(j_fwd_angs, j_fwd_vec, nullptr, nullptr);
					float old_z_vel = pm->ps->velocity[2];
					if (pm->ps->legsAnimTimer > 150 && old_z_vel < 0)
					{
						old_z_vel = 0;
					}
					VectorScale(j_fwd_vec, FORCE_LONG_LEAP_SPEED, pm->ps->velocity);
					pm->ps->velocity[2] = old_z_vel;
					pm->ps->pm_flags |= PMF_JUMP_HELD;
					pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
					pm->ps->forcePowersActive |= 1 << FP_LEVITATION;
					return qtrue;
				}
				//landing-slide
				if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
					|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK)
				{
					//still in start anim, but it's run out
					pm->ps->forcePowersActive |= 1 << FP_LEVITATION;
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
					&& pm->ps->origin[2] < pm->ps->jumpZStart) //dropped below original jump start
				{
					//slow down
					pm->ps->velocity[0] *= 0.75f;
					pm->ps->velocity[1] *= 0.75f;
					if ((pm->ps->velocity[0] + pm->ps->velocity[1]) * 0.5f <= 10.0f)
					{
						//falling straight down
						PM_SetAnim(pm, SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE);
					}
				}
				return qfalse;
			}
			if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //player-only for now
				&& pm->ps->weapon == WP_SABER
				&& pm->cmd.upmove > 0 //trying to jump
				&& pm->ps->forcePowerLevel[FP_SPEED] >= FORCE_LEVEL_3 //force speed 3 or better
				&& pm->ps->forcePowerLevel[FP_LEVITATION] >= FORCE_LEVEL_3 //force jump 3 or better
				&& pm->ps->forcePower >= FORCE_LONGJUMP_POWER //this costs 20 force to do
				&& pm->ps->forcePowersActive & 1 << FP_SPEED //force-speed is on
				&& pm->cmd.forwardmove > 0 //pushing forward
				&& !pm->cmd.rightmove //not strafing
				&& pm->ps->groundEntityNum != ENTITYNUM_NONE //not in mid-air
				&& !(pm->ps->pm_flags & PMF_JUMP_HELD)
				&& level.time - pm->ps->forcePowerDebounce[FP_SPEED] <= 500
				//have to have just started the force speed within the last half second
				&& pm->gent)
			{
				//start a force long-jump!
				vec3_t j_fwd_angs = {}, j_fwd_vec = {};
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_FORCELONGLEAP_START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				VectorSet(j_fwd_angs, 0, pm->ps->viewangles[YAW], 0);
				AngleVectors(j_fwd_angs, j_fwd_vec, nullptr, nullptr);
				VectorScale(j_fwd_vec, FORCE_LONG_LEAP_SPEED, pm->ps->velocity);
				pm->ps->velocity[2] = 320;
				pml.groundPlane = qfalse;
				pml.walking = qfalse;
				pm->ps->groundEntityNum = ENTITYNUM_NONE;
				pm->ps->jumpZStart = pm->ps->origin[2];
				pm->ps->pm_flags |= PMF_JUMP_HELD;
				pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
				//start force jump
				pm->ps->forcePowersActive |= 1 << FP_LEVITATION;
				pm->cmd.upmove = 0;
				// keep track of force jump stat
				if (pm->ps->clientNum == 0)
				{
					if (pm->gent && pm->gent->client)
					{
						pm->gent->client->sess.missionStats.forceUsed[static_cast<int>(FP_LEVITATION)]++;
					}
				}

				if (pm->gent->client->ps.forcePowerLevel[FP_SPEED] < FORCE_LEVEL_3)
				{
					//short burst
					G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
				}
				else
				{
					//holding it
					G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
				}
				WP_ForcePowerStop(pm->gent, FP_SPEED);
				WP_ForcePowerDrain(pm->gent, FP_LEVITATION, FORCE_LONGJUMP_POWER); //drain the required force power
				if (g_longLeapCinematic && g_longLeapCinematic->integer)
				{// SP's spinning slow motion camera (default off: the camera eases back as MP, CG_LongLeapCameraBlend)
					G_StartMatrixEffect(pm->gent, 0, pm->ps->legsAnimTimer + 500);
				}
				return qtrue;
			}
			if (PM_InCartwheel(pm->ps->legsAnim)
				|| PM_InButterfly(pm->ps->legsAnim))
			{
				//can't keep jumping up in cartwheels, ariels and butterflies
			}
			else if (PM_ForceJumpingUp(pm->gent) && pm->ps->pm_flags & PMF_JUMP_HELD)
			{
				//force jumping && holding jump
				float cur_height = pm->ps->origin[2] - pm->ps->forceJumpZStart;
				//check for max force jump level and cap off & cut z vel
				if ((cur_height <= forceJumpHeight[0] || //still below minimum jump height
					pm->ps->forcePower && pm->cmd.upmove >= 10) &&
					////still have force power available and still trying to jump up
					cur_height < forceJumpHeight[pm->ps->forcePowerLevel[FP_LEVITATION]])
					//still below maximum jump height
				{
					//can still go up
					if (cur_height > forceJumpHeight[0])
					{
						//passed normal jump height  *2?
						if (!(pm->ps->forcePowersActive & 1 << FP_LEVITATION)) //haven't started forcejump yet
						{
							//start force jump
							pm->ps->forcePowersActive |= 1 << FP_LEVITATION;
							if (pm->gent)
							{
								if (pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
								{
									//short burst
									G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
								}
								else
								{
									//holding it
									G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
								}
								// keep track of force jump stat
								if (pm->ps->clientNum == 0 && pm->gent->client)
								{
									pm->gent->client->sess.missionStats.forceUsed[static_cast<int>(FP_LEVITATION)]++;
								}
							}
							//play flip
							//FIXME: do this only when they stop the jump (below) or when they're just about to hit the peak of the jump
							if (PM_InAirKickingAnim(pm->ps->legsAnim) && pm->ps->legsAnimTimer)
							{
								//still in kick
							}
							else if ((pm->cmd.forwardmove || pm->cmd.rightmove) && //pushing in a dir
								pm->ps->legsAnim != BOTH_FLIP_F &&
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
								&& BG_AllowThirdPersonSpecialMove(pm->ps) //third person only
								&& !cg.zoomMode //not zoomed in
								&& !(pm->ps->saber[0].saberFlags & SFL_NO_FLIPS) //okay to do flips with this saber
								&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_FLIPS)))
								//okay to do flips with this saber
							{
								//FIXME: this could end up playing twice if the jump is very long...
								int anim = BOTH_FORCEINAIR1;
								int parts = SETANIM_BOTH;

								if (pm->cmd.forwardmove > 0)
								{
									if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_ALORA &&
										Q_irand(0, 3))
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
									//FIXME: really only care if we're in a saber attack anim...
									parts = SETANIM_LEGS;
								}

								PM_SetAnim(pm, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
							{
								//FIXME: really want to know how far off ground we are, probably...
								vec3_t facing_fwd = {}, facing_right = {}, facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
								int anim = -1;
								AngleVectors(facing_angles, facing_fwd, facing_right, nullptr);
								float dot_r = DotProduct(facing_right, pm->ps->velocity);
								float dot_f = DotProduct(facing_fwd, pm->ps->velocity);
								if (fabs(dot_r) > fabs(dot_f) * 1.5)
								{
									if (dot_r > 150)
									{
										anim = BOTH_FORCEJUMPRIGHT1;
									}
									else if (dot_r < -150)
									{
										anim = BOTH_FORCEJUMPLEFT1;
									}
								}
								else
								{
									if (dot_f > 150)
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
									else if (dot_f < -150)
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

									PM_SetAnim(pm, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
						}
						else
						{
							if (!pm->ps->legsAnimTimer)
							{
								//not in the middle of a legsAnim
								int anim = pm->ps->legsAnim;
								int new_anim = -1;
								switch (anim)
								{
								case BOTH_FORCEJUMP1_VADER:
								case BOTH_FORCEJUMP1_PAL:
								case BOTH_FORCEJUMP1:
								case BOTH_FORCEJUMP2:
									new_anim = BOTH_FORCELAND1;
									break;
								case BOTH_FORCEJUMPBACK1:
									new_anim = BOTH_FORCELANDBACK1;
									break;
								case BOTH_FORCEJUMPLEFT1:
									new_anim = BOTH_FORCELANDLEFT1;
									break;
								case BOTH_FORCEJUMPRIGHT1:
									new_anim = BOTH_FORCELANDRIGHT1;
									break;
								default:;
								}
								if (new_anim != -1)
								{
									int parts = SETANIM_BOTH;
									if (pm->ps->weaponTime)
									{
										//FIXME: really only care if we're in a saber attack anim...
										parts = SETANIM_LEGS;
									}

									PM_SetAnim(pm, parts, new_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
						}
					}

					//need to scale this down, start with height velocity (based on max force jump height) and scale down to regular jump vel
					pm->ps->velocity[2] = (forceJumpHeight[pm->ps->forcePowerLevel[FP_LEVITATION]] - cur_height) /
						forceJumpHeight[pm->ps->forcePowerLevel[FP_LEVITATION]] * forceJumpStrength[pm->ps->
						forcePowerLevel[FP_LEVITATION]]; //JUMP_VELOCITY;
					pm->ps->velocity[2] /= 10;
					pm->ps->velocity[2] += JUMP_VELOCITY;
					pm->ps->pm_flags |= PMF_JUMP_HELD;
				}
				else if (cur_height > forceJumpHeight[0] && cur_height < forceJumpHeight[pm->ps->forcePowerLevel[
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
				if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
					&& pm->gent && pm->gent->client && pm->ps->jetpackFuel > 10
					&& (pm->gent->client->NPC_class == CLASS_BOBAFETT ||
						pm->gent->client->NPC_class == CLASS_MANDO ||
						pm->gent->client->NPC_class == CLASS_ROCKETTROOPER))
				{
					if (!g_entities[pm->ps->clientNum].client->jetPackOn)
					{
						ItemUse_Jetpack(&g_entities[pm->ps->clientNum]);
					}
				}
			}
		}
	}

#endif

	//Not jumping
	if (pm->cmd.upmove < 10)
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
		vec3_t forward = {}, back = {};
		trace_t trace;

		AngleVectors(pm->ps->viewangles, forward, nullptr, nullptr);
		VectorMA(pm->ps->origin, -8, forward, back);
		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, back, pm->ps->clientNum,
			pm->tracemask & ~(CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP), static_cast<EG2_Collision>(0), 0);

		pm->cmd.upmove = 0;

		if (trace.fraction < 1.0f)
		{
			if (pm->ps->weapon == WP_SABER)
			{
				VectorMA(pm->ps->velocity, JUMP_VELOCITY >> 1, forward, pm->ps->velocity); // half (112, as before)
				//FIXME: kicking off wall anim?  At least check what anim we're in?
				PM_SetAnim(pm, SETANIM_LEGS, BOTH_FORCEJUMP2,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
			}
			else
			{
				VectorMA(pm->ps->velocity, JUMP_VELOCITY >> 1, forward, pm->ps->velocity); // half (112, as before)
				//FIXME: kicking off wall anim?  At least check what anim we're in?
				PM_SetAnim(pm, SETANIM_LEGS, BOTH_FORCEJUMP1,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
			}
		}
		else
		{
			//else no surf close enough to push off of
			return qfalse;
		}

		if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
		{
			//need to set some things and return
			//Jumping
			pm->ps->forceJumpZStart = 0;
			pml.groundPlane = qfalse;
			pml.walking = qfalse;
			pm->ps->pm_flags |= PMF_JUMPING | PMF_JUMP_HELD;
			pm->ps->groundEntityNum = ENTITYNUM_NONE;
			pm->ps->jumpZStart = pm->ps->origin[2];

			if (pm->gent)
			{
				if (!Q3_TaskIDPending(pm->gent, TID_CHAN_VOICE))
				{
					PM_AddEvent(EV_JUMP);
				}
			}
			else
			{
				PM_AddEvent(EV_JUMP);
			}

			return qtrue;
		} //else no surf close enough to push off of
	}
	else if (pm->cmd.upmove > 0 //want to jump
		&& pm->waterlevel < 2 //not in water above ankles
		&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //have force jump ability
		&& !(pm->ps->pm_flags & PMF_JUMP_HELD) //not holding jump from a previous jump
		&& pm->ps->forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
		&& pm->gent && WP_ForcePowerAvailable(pm->gent, FP_LEVITATION, 0) //have enough force power to jump
		&& (pm->ps->clientNum && !PM_ControlledByPlayer() || (pm->ps->clientNum < MAX_CLIENTS ||
			PM_ControlledByPlayer()) && BG_AllowThirdPersonSpecialMove(pm->ps) && !cg.zoomMode && !(pm->gent->flags &
				FL_LOCK_PLAYER_WEAPONS)))
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
	{
		if (pm->gent->NPC && pm->gent->NPC->rank != RANK_CREWMAN && pm->gent->NPC->rank <= RANK_LT_JG)
		{
			//reborn who are not acrobats can't do any of these acrobatics
			//FIXME: extern these abilities in the .npc file!
		}
		else if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
		{
			//on the ground
			//check for left-wall and right-wall special jumps
			int anim = -1;
			float vert_push = 0;
			int force_power_cost_override = 0;

			// Cartwheels/ariels/butterflies
			if (pm->ps->weapon == WP_SABER && G_TryingCartwheel(pm->gent, &pm->cmd) && pm->cmd.buttons &
				BUTTON_ATTACK //using saber and holding focus + attack
				&& (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() && pm->cmd.upmove > 0 && pm->ps->
					velocity[2] >= 0 //jumping NPC, going up already
					|| (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
					G_TryingCartwheel(pm->gent, &pm->cmd)) //focus-holding player
				&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_LR)) // have enough power
			{
				//holding attack and jumping
				if (pm->cmd.rightmove > 0)
				{
					// If they're using the staff we do different anims.
					if (pm->ps->saberAnimLevel == SS_STAFF
						&& pm->ps->weapon == WP_SABER)
					{
						if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()
							|| pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_2)
						{
							anim = BOTH_BUTTERFLY_RIGHT;
							force_power_cost_override = G_CostForSpecialMove(SABER_ALT_ATTACK_POWER_LR);
						}
					}
					else if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()
						|| pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
					{
						if (!(pm->ps->saber[0].saberFlags & SFL_NO_CARTWHEELS)
							&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_CARTWHEELS)))
						{
							//okay to do cartwheels with this saber
							if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
							{
								//player: since we're on the ground, always do a cartwheel
								/*
								anim = BOTH_CARTWHEEL_RIGHT;
								forcePowerCostOverride = G_CostForSpecialMove( SABER_ALT_ATTACK_POWER_LR );
								*/
							}
							else
							{
								vert_push = JUMP_VELOCITY;
								if (Q_irand(0, 1))
								{
									anim = BOTH_ARIAL_RIGHT;
									force_power_cost_override = G_CostForSpecialMove(SABER_ALT_ATTACK_POWER_LR);
								}
								else
								{
									anim = BOTH_CARTWHEEL_RIGHT;
									force_power_cost_override = G_CostForSpecialMove(SABER_ALT_ATTACK_POWER_LR);
								}
							}
						}
					}
				}
				else if (pm->cmd.rightmove < 0)
				{
					// If they're using the staff we do different anims.
					if (pm->ps->saberAnimLevel == SS_STAFF
						&& pm->ps->weapon == WP_SABER)
					{
						if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()
							|| pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_2)
						{
							anim = BOTH_BUTTERFLY_LEFT;
							force_power_cost_override = G_CostForSpecialMove(SABER_ALT_ATTACK_POWER_LR);
						}
					}
					else if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()
						|| pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
					{
						if (!(pm->ps->saber[0].saberFlags & SFL_NO_CARTWHEELS)
							&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_CARTWHEELS)))
						{
							//okay to do cartwheels with this saber
							if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
							{
								//player: since we're on the ground, always do a cartwheel
								/*
								anim = BOTH_CARTWHEEL_LEFT;
								forcePowerCostOverride = G_CostForSpecialMove( SABER_ALT_ATTACK_POWER_LR );
								*/
							}
							else
							{
								vert_push = JUMP_VELOCITY;
								if (Q_irand(0, 1))
								{
									anim = BOTH_ARIAL_LEFT;
									force_power_cost_override = G_CostForSpecialMove(SABER_ALT_ATTACK_POWER_LR);
								}
								else
								{
									anim = BOTH_CARTWHEEL_LEFT;
									force_power_cost_override = G_CostForSpecialMove(SABER_ALT_ATTACK_POWER_LR);
								}
							}
						}
					}
				}
			}
			else if (pm->cmd.rightmove > 0 && pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
			{
				//strafing right
				if (pm->cmd.forwardmove > 0)
				{
					//wall-run
					if (!(pm->ps->saber[0].saberFlags & SFL_NO_WALL_RUNS)
						&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_WALL_RUNS))
						&& PM_WallRunSprintOk())
					{
						//okay to do wall-runs with this saber
						vert_push = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
						anim = BOTH_WALL_RUN_RIGHT;
					}
				}
				else if (pm->cmd.forwardmove == 0)
				{
					//wall-flip
					if (!(pm->ps->saber[0].saberFlags & SFL_NO_WALL_FLIPS)
						&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_WALL_FLIPS)))
					{
						//okay to do wall-flips with this saber
						vert_push = forceJumpStrength[FORCE_LEVEL_2] / 2.25f;
						anim = BOTH_WALL_FLIP_RIGHT;
					}
				}
			}
			else if (pm->cmd.rightmove < 0 && pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
			{
				//strafing left
				if (pm->cmd.forwardmove > 0)
				{
					//wall-run
					if (!(pm->ps->saber[0].saberFlags & SFL_NO_WALL_RUNS)
						&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_WALL_RUNS))
						&& PM_WallRunSprintOk())
					{
						//okay to do wall-runs with this saber
						vert_push = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
						anim = BOTH_WALL_RUN_LEFT;
					}
				}
				else if (pm->cmd.forwardmove == 0)
				{
					//wall-flip
					if (!(pm->ps->saber[0].saberFlags & SFL_NO_WALL_FLIPS)
						&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_WALL_FLIPS)))
					{
						//okay to do wall-flips with this saber
						vert_push = forceJumpStrength[FORCE_LEVEL_2] / 2.25f;
						anim = BOTH_WALL_FLIP_LEFT;
					}
				}
			}
			else if (/*pm->ps->clientNum >= MAX_CLIENTS//not the player
				&& !PM_ControlledByPlayer() //not controlled by player
				&&*/ pm->cmd.forwardmove > 0 //pushing forward
				&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1) //have jump 2 or higher
			{
				//step off wall, flip backwards
				if (VectorLengthSquared(pm->ps->velocity) > 40000 /*200*200*/)
				{
					//have to be moving... FIXME: make sure it's opposite the wall... or at least forward?
					if (pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_2)
					{
						//run all the way up wwall
						if (!(pm->ps->saber[0].saberFlags & SFL_NO_WALL_RUNS)
							&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_WALL_RUNS)))
						{
							//okay to do wall-runs with this saber
							vert_push = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
							anim = BOTH_FORCEWALLRUNFLIP_START;
						}
					}
					else
					{
						//run just a couple steps up
						if (!(pm->ps->saber[0].saberFlags & SFL_NO_WALL_FLIPS)
							&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_WALL_FLIPS)))
						{
							//okay to do wall-flips with this saber
							vert_push = forceJumpStrength[FORCE_LEVEL_2] / 2.25f;
							anim = BOTH_WALL_FLIP_BACK1;
						}
					}
				}
			}
			else if (pm->cmd.forwardmove < 0 && !(pm->cmd.buttons & BUTTON_ATTACK))
			{
				//back-jump does backflip... FIXME: always?!  What about just doing a normal jump backwards?
				if (pm->ps->velocity[2] >= 0)
				{
					//must be going up already
					if (!(pm->ps->saber[0].saberFlags & SFL_NO_FLIPS)
						&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_FLIPS)))
					{
						//okay to do backstabs with this saber
						vert_push = JUMP_VELOCITY;
						if (pm->gent->client && pm->gent->client->NPC_class == CLASS_ALORA && !Q_irand(0, 2))
						{
							anim = BOTH_ALORA_FLIP_B;
						}
						else
						{
							anim = PM_PickAnim(pm->gent, BOTH_FLIP_BACK1, BOTH_FLIP_BACK3);
							PM_AddFatigue(pm->ps, FATIGUE_BACKFLIP);
						}
					}
				}
			}
			else if (VectorLengthSquared(pm->ps->velocity) < 256)
			{
				//not moving
				if (pm->ps->weapon == WP_SABER && pm->cmd.buttons & BUTTON_ATTACK)
				{
					saberMoveName_t override_jump_attack_up_move = LS_INVALID;
					if (pm->ps->saber[0].jumpAtkUpMove != LS_INVALID)
					{
						if (pm->ps->saber[0].jumpAtkUpMove != LS_NONE)
						{
							//actually overriding
							override_jump_attack_up_move = static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkUpMove);
						}
						else if (pm->ps->dualSabers
							&& pm->ps->saber[1].jumpAtkUpMove > LS_NONE)
						{
							//would be cancelling it, but check the second saber, too
							override_jump_attack_up_move = static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkUpMove);
						}
						else
						{
							//nope, just cancel it
							override_jump_attack_up_move = LS_NONE;
						}
					}
					else if (pm->ps->dualSabers
						&& pm->ps->saber[1].jumpAtkUpMove != LS_INVALID)
					{
						//first saber not overridden, check second
						override_jump_attack_up_move = static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkUpMove);
					}
					if (override_jump_attack_up_move != LS_INVALID)
					{
						//do this move instead
						if (override_jump_attack_up_move != LS_NONE)
						{
							anim = saberMoveData[override_jump_attack_up_move].animToUse;
						}
					}
					else if (pm->ps->saberAnimLevel == SS_MEDIUM)
					{
						if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
							//NOTE: pretty much useless, so player never does these
						{
							//jump-spin FIXME: does direction matter?
							vert_push = forceJumpStrength[FORCE_LEVEL_2] / 1.5f;
							if (pm->gent->client && pm->gent->client->NPC_class == CLASS_ALORA)
							{
								anim = BOTH_ALORA_SPIN;
							}
							else
							{
								anim = Q_irand(BOTH_FJSS_TR_BL, BOTH_FJSS_TL_BR);
							}
						}
					}
				}
			}

			if (anim != -1 && PM_HasAnimation(pm->gent, anim))
			{
				vec3_t fwd = {}, right = {}, traceto = {}, mins = { pm->mins[0], pm->mins[1], 0 }, maxs = { pm->maxs[0], pm->maxs[1], 24 },
					fwdAngles = { 0, pm->ps->viewangles[YAW], 0 };
				trace_t trace;
				qboolean do_trace = qfalse;
				int contents = CONTENTS_SOLID;

				AngleVectors(fwdAngles, fwd, right, nullptr);

				//trace-check for a wall, if necc.
				switch (anim)
				{
				case BOTH_WALL_FLIP_LEFT:
					contents |= CONTENTS_BODY;
					//NOTE: purposely falls through to next case!
					[[fallthrough]];
				case BOTH_WALL_RUN_LEFT:
					do_trace = qtrue;
					VectorMA(pm->ps->origin, -16, right, traceto);
					break;

				case BOTH_WALL_FLIP_RIGHT:
					contents |= CONTENTS_BODY;
					//NOTE: purposely falls through to next case!
					[[fallthrough]];
				case BOTH_WALL_RUN_RIGHT:
					do_trace = qtrue;
					VectorMA(pm->ps->origin, 16, right, traceto);
					break;

				case BOTH_WALL_FLIP_BACK1:
					contents |= CONTENTS_BODY;
					do_trace = qtrue;
					VectorMA(pm->ps->origin, 32, fwd, traceto); //was 16
					break;

				case BOTH_FORCEWALLRUNFLIP_START:
					contents |= CONTENTS_BODY;
					do_trace = qtrue;
					VectorMA(pm->ps->origin, 32, fwd, traceto); //was 16
					break;
				default:;
				}

				vec3_t ideal_normal = { 0 }, wallNormal = { 0 };
				if (do_trace)
				{
					//FIXME: all these jump ones should check for head clearance
					pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, contents,
						static_cast<EG2_Collision>(0), 0);
					VectorCopy(trace.plane.normal, wallNormal);
					VectorNormalize(wallNormal);
					VectorSubtract(pm->ps->origin, traceto, ideal_normal);
					VectorNormalize(ideal_normal);
					if (anim == BOTH_WALL_FLIP_LEFT)
					{
						//sigh.. check for bottomless pit to the right
						static trace_t trace2; // static: PM_CheckJump used ~19 KB of stack (C6262); pm->trace fills it first
						VectorMA(pm->ps->origin, 128, right, traceto);
						pm->trace(&trace2, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, contents,
							static_cast<EG2_Collision>(0), 0);
						if (!trace2.allsolid && !trace2.startsolid)
						{
							vec3_t start = {};
							VectorCopy(trace2.endpos, traceto);
							VectorCopy(traceto, start);
							traceto[2] -= 384;
							pm->trace(&trace2, start, mins, maxs, traceto, pm->ps->clientNum, contents,
								static_cast<EG2_Collision>(0), 0);
							if (!trace2.allsolid && !trace2.startsolid && trace2.fraction >= 1.0f)
							{
								//bottomless pit!
								trace.fraction = 1.0f; //way to stop it from doing the side-flip
							}
						}
					}
					else if (anim == BOTH_WALL_FLIP_RIGHT)
					{
						//sigh.. check for bottomless pit to the left
						static trace_t trace2; // static: PM_CheckJump used ~19 KB of stack (C6262); pm->trace fills it first
						VectorMA(pm->ps->origin, -128, right, traceto);
						pm->trace(&trace2, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, contents,
							static_cast<EG2_Collision>(0), 0);
						if (!trace2.allsolid && !trace2.startsolid)
						{
							vec3_t start = {};
							VectorCopy(trace2.endpos, traceto);
							VectorCopy(traceto, start);
							traceto[2] -= 384;
							pm->trace(&trace2, start, mins, maxs, traceto, pm->ps->clientNum, contents,
								static_cast<EG2_Collision>(0), 0);
							if (!trace2.allsolid && !trace2.startsolid && trace2.fraction >= 1.0f)
							{
								//bottomless pit!
								trace.fraction = 1.0f; //way to stop it from doing the side-flip
							}
						}
					}
					else
					{
						if (anim == BOTH_WALL_FLIP_BACK1
							|| anim == BOTH_FORCEWALLRUNFLIP_START)
						{
							//trace up and forward a little to make sure the wall it at least 64 tall
							if (contents & CONTENTS_BODY //included entitied
								&& trace.contents & CONTENTS_BODY //hit an entity
								&& g_entities[trace.entityNum].client) //hit a client
							{
								//no need to trace up, it's all good...
								if (PM_InOnGroundAnim(&g_entities[trace.entityNum].client->ps)) //on the ground, no jump
								{
									//can't jump off guys on ground
									trace.fraction = 1.0f; //way to stop if from doing the jump
								}
								else if (anim == BOTH_FORCEWALLRUNFLIP_START)
								{
									//instead of wall-running up, do the backflip
									anim = BOTH_WALL_FLIP_BACK1;
									vert_push = forceJumpStrength[FORCE_LEVEL_2] / 2.25f;
								}
							}
							else // (2026-12-13: the run up the wall too, not the short flip only - see PM_WallGoesOnUp; MD9 fffdbe2)
							{
								static trace_t trace2; // static: PM_CheckJump used ~19 KB of stack (C6262); pm->trace fills it first
								vec3_t start = {};
								VectorCopy(pm->ps->origin, start);
								start[2] += 64;
								VectorMA(start, 32, fwd, traceto);
								pm->trace(&trace2, start, mins, maxs, traceto, pm->ps->clientNum, contents,
									static_cast<EG2_Collision>(0), 0);
								if (trace2.allsolid
									|| trace2.startsolid
									|| trace2.fraction >= 1.0f)
								{
									//no room above or no wall in front at that height
									trace.fraction = 1.0f; //way to stop if from doing the jump
								}
							}
						}
						if (trace.fraction < 1.0f)
						{
							//still valid to jump
							if (anim == BOTH_WALL_FLIP_BACK1)
							{
								//sigh.. check for bottomless pit to the rear
								static trace_t trace2; // static: PM_CheckJump used ~19 KB of stack (C6262); pm->trace fills it first
								VectorMA(pm->ps->origin, -128, fwd, traceto);
								pm->trace(&trace2, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, contents,
									static_cast<EG2_Collision>(0), 0);
								if (!trace2.allsolid && !trace2.startsolid)
								{
									vec3_t start = {};
									VectorCopy(trace2.endpos, traceto);
									VectorCopy(traceto, start);
									traceto[2] -= 384;
									pm->trace(&trace2, start, mins, maxs, traceto, pm->ps->clientNum, contents,
										static_cast<EG2_Collision>(0), 0);
									if (!trace2.allsolid && !trace2.startsolid && trace2.fraction >= 1.0f)
									{
										//bottomless pit!
										trace.fraction = 1.0f; //way to stop it from doing the side-flip
									}
								}
							}
						}
					}
				}
				gentity_t* traceEnt = &g_entities[trace.entityNum];

				if (!do_trace || trace.fraction < 1.0f && (trace.entityNum < ENTITYNUM_WORLD &&
					traceEnt && traceEnt->s.solid != SOLID_BMODEL || DotProduct(wallNormal, ideal_normal) > 0.7))
				{
					//there is a wall there
					if (anim != BOTH_WALL_RUN_LEFT
						&& anim != BOTH_WALL_RUN_RIGHT
						&& anim != BOTH_FORCEWALLRUNFLIP_START
						|| wallNormal[2] >= 0.0f && wallNormal[2] <= MAX_WALL_RUN_Z_NORMAL)
					{
						//wall-runs can only run on relatively flat walls, sorry.
						if (anim == BOTH_ARIAL_LEFT || anim == BOTH_CARTWHEEL_LEFT)
						{
							pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
							VectorMA(pm->ps->velocity, -185, right, pm->ps->velocity);
						}
						else if (anim == BOTH_ARIAL_RIGHT || anim == BOTH_CARTWHEEL_RIGHT)
						{
							pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
							VectorMA(pm->ps->velocity, 185, right, pm->ps->velocity);
						}
						else if (anim == BOTH_BUTTERFLY_LEFT)
						{
							pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
							VectorMA(pm->ps->velocity, -190, right, pm->ps->velocity);
						}
						else if (anim == BOTH_BUTTERFLY_RIGHT)
						{
							pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
							VectorMA(pm->ps->velocity, 190, right, pm->ps->velocity);
						}
						//move me to side
						else if (anim == BOTH_WALL_FLIP_LEFT)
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
							|| anim == BOTH_ALORA_FLIP_B_MD2
							|| anim == BOTH_ALORA_FLIP_B
							|| anim == BOTH_WALL_FLIP_BACK1)
						{
							pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
							VectorMA(pm->ps->velocity, -150, fwd, pm->ps->velocity);
						}
						//kick if jumping off an ent
						if (do_trace
							&& anim != BOTH_WALL_RUN_LEFT
							&& anim != BOTH_WALL_RUN_RIGHT
							&& anim != BOTH_FORCEWALLRUNFLIP_START)
						{
							if (pm->gent && trace.entityNum < ENTITYNUM_WORLD)
							{
								if (traceEnt
									&& traceEnt->client
									&& traceEnt->health > 0
									&& traceEnt->takedamage
									&& traceEnt->client->NPC_class != CLASS_GALAKMECH
									&& traceEnt->client->NPC_class != CLASS_DESANN
									&& traceEnt->client->NPC_class != CLASS_SITHLORD
									&& traceEnt->client->NPC_class != CLASS_VADER
									&& !(traceEnt->flags & FL_NO_KNOCKBACK))
								{
									//push them away and do pain
									vec3_t opp_dir = {}, fx_dir = {};
									float strength = VectorNormalize2(pm->ps->velocity, opp_dir);
									VectorScale(opp_dir, -1, opp_dir);
									//FIXME: need knockdown anim
									G_Damage(traceEnt, pm->gent, pm->gent, opp_dir, traceEnt->currentOrigin, 10,
										DAMAGE_NO_ARMOR | DAMAGE_NO_HIT_LOC | DAMAGE_NO_KNOCKBACK, MOD_MELEE);
									VectorCopy(fwd, fx_dir);
									VectorScale(fx_dir, -1, fx_dir);
									G_PlayEffect(G_EffectIndex("melee/kick_impact"), trace.endpos, fx_dir);
									if (traceEnt->health > 0)
									{
										//didn't kill him
										if (traceEnt->s.number == 0 && !Q_irand(0, g_spskill->integer)
											|| traceEnt->NPC != nullptr && Q_irand(RANK_CIVILIAN, traceEnt->NPC->rank)
											+ Q_irand(-2, 2) < RANK_ENSIGN)
										{
											NPC_SetAnim(traceEnt, SETANIM_BOTH, BOTH_KNOCKDOWN2,
												SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
											G_Throw(traceEnt, opp_dir, strength);
										}
									}
								}
							}
						}
						//up
						if (vert_push)
						{
							pm->ps->velocity[2] = vert_push;
						}
						//animate me
						if (anim == BOTH_BUTTERFLY_RIGHT)
						{
							PM_SetSaberMove(LS_BUTTERFLY_RIGHT);
						}
						else if (anim == BOTH_BUTTERFLY_LEFT)
						{
							PM_SetSaberMove(LS_BUTTERFLY_LEFT);
						}
						else
						{
							//not a proper saberMove, so do set all the details manually
							int parts = SETANIM_LEGS;
							if (anim == BOTH_FJSS_TR_BL ||
								anim == BOTH_FJSS_TL_BR)
							{
								parts = SETANIM_BOTH;
								pm->cmd.buttons &= ~BUTTON_ATTACK;
								pm->ps->saberMove = LS_NONE;
								pm->gent->client->ps.SaberActivateTrail(300);
							}
							else if (!pm->ps->weaponTime) //not firing
							{
								parts = SETANIM_BOTH;
							}
							PM_SetAnim(pm, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
							if (anim == BOTH_FJSS_TR_BL
								|| anim == BOTH_FJSS_TL_BR
								|| anim == BOTH_FORCEWALLRUNFLIP_START)
							{
								pm->ps->weaponTime = pm->ps->torsoAnimTimer;
							}
							else if (anim == BOTH_WALL_FLIP_LEFT
								|| anim == BOTH_WALL_FLIP_RIGHT
								|| anim == BOTH_WALL_FLIP_BACK1)
							{
								//let us do some more moves after this
								pm->ps->saberAttackChainCount = MISHAPLEVEL_NONE;
							}
						}
						pm->ps->forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height
						pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
						pm->cmd.upmove = 0;

						if (pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
						{
							//short burst
							G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
						}
						else
						{
							//holding it
							G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
						}
						WP_ForcePowerDrain(pm->gent, FP_LEVITATION, force_power_cost_override);
					}
				}
			}
		}
		else
		{
			//in the air
			int legs_anim = pm->ps->legsAnim;

			if (legs_anim == BOTH_WALL_RUN_LEFT || legs_anim == BOTH_WALL_RUN_RIGHT)
			{
				//running on a wall
				vec3_t right = {}, traceto = {}, mins = { pm->mins[0], pm->mins[0], 0 }, maxs = { pm->maxs[0], pm->maxs[0], 24 },
					fwdAngles = { 0, pm->ps->viewangles[YAW], 0 };
				trace_t trace;
				int anim = -1;

				AngleVectors(fwdAngles, nullptr, right, nullptr);

				if (legs_anim == BOTH_WALL_RUN_LEFT)
				{
					if (pm->ps->legsAnimTimer > 400)
					{
						//not at the end of the anim
						float anim_len = PM_AnimLength(pm->gent->client->clientInfo.animFileIndex, BOTH_WALL_RUN_LEFT) / WALL_RUN_ANIM_SCALE; // the wall-run anim plays slower
						if (pm->ps->legsAnimTimer < anim_len - 400)
						{
							//not at start of anim
							VectorMA(pm->ps->origin, -16, right, traceto);
							anim = BOTH_WALL_RUN_LEFT_FLIP;
						}
					}
				}
				else if (legs_anim == BOTH_WALL_RUN_RIGHT)
				{
					if (pm->ps->legsAnimTimer > 400)
					{
						//not at the end of the anim
						float anim_len = PM_AnimLength(pm->gent->client->clientInfo.animFileIndex, BOTH_WALL_RUN_RIGHT) / WALL_RUN_ANIM_SCALE; // the wall-run anim plays slower
						if (pm->ps->legsAnimTimer < anim_len - 400)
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
						CONTENTS_SOLID | CONTENTS_BODY, static_cast<EG2_Collision>(0), 0);
					if (trace.fraction < 1.0f)
					{
						//flip off wall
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
						PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
						pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
						pm->cmd.upmove = 0;
					}
				}
				if (pm->cmd.upmove != 0)
				{
					//jump failed, so don't try to do normal jump code, just return
					return qfalse;
				}
			}
			else if (pm->ps->legsAnim == BOTH_FORCEWALLRUNFLIP_START)
			{
				//want to jump off wall
				vec3_t fwd = {}, traceto = {}, mins = { pm->mins[0], pm->mins[0], 0 }, maxs = { pm->maxs[0], pm->maxs[0], 24 },
					fwdAngles = { 0, pm->ps->viewangles[YAW], 0 };
				trace_t trace;
				int anim = -1;

				AngleVectors(fwdAngles, fwd, nullptr, nullptr);

				float anim_len = PM_AnimLength(pm->gent->client->clientInfo.animFileIndex, BOTH_FORCEWALLRUNFLIP_START);
				if (pm->ps->legsAnimTimer < anim_len - 250) //was 400
				{
					//not at start of anim
					VectorMA(pm->ps->origin, 16, fwd, traceto);
					anim = BOTH_FORCEWALLRUNFLIP_END;
				}
				if (anim != -1)
				{
					pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum,
						CONTENTS_SOLID | CONTENTS_BODY, static_cast<EG2_Collision>(0), 0);
					if (trace.fraction < 1.0f)
					{
						//flip off wall
						pm->ps->velocity[0] *= 0.5f;
						pm->ps->velocity[1] *= 0.5f;
						VectorMA(pm->ps->velocity, WALL_RUN_UP_BACKFLIP_SPEED, fwd, pm->ps->velocity);
						pm->ps->velocity[2] += 200;
						int parts = SETANIM_LEGS;
						if (!pm->ps->weaponTime) //not firing
						{
							//not attacking, set anim on both
							parts = SETANIM_BOTH;
						}
						PM_SetAnim(pm, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
						//FIXME: do damage to traceEnt, like above?
						pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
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
			else if ((pm->ps->legsAnimTimer <= 100
				|| !PM_InSpecialJump(legs_anim) //not in a special jump anim
				|| PM_InReboundJump(legs_anim) //we're already in a rebound
				|| PM_InBackFlip(legs_anim)) //a backflip (needed so you can jump off a wall behind you)
				&& pm->ps->velocity[2] > -1200 //not falling down very fast
				&& !(pm->ps->pm_flags & PMF_JUMP_HELD) //have to have released jump since last press
				&& (pm->cmd.forwardmove || pm->cmd.rightmove) //pushing in a direction
				&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //level  jump 1 or better
				&& pm->ps->forcePower > 10 //have enough force power to do another one
				&& level.time - pm->ps->lastOnGround > 250 //haven't been on the ground in the last 1/4 of a second
				&& (!(pm->ps->pm_flags & PMF_JUMPING) //not jumping
					|| level.time - pm->ps->lastOnGround > 250
					//we are jumping, but have been in the air for at least half a second
					&& pm->ps->origin[2] - pm->ps->forceJumpZStart < forceJumpHeightMax[FORCE_LEVEL_3] -
					G_ForceWallJumpStrength() / 2.0f))
				//can fit at least one more wall jump in (yes, using "magic numbers"... for now)
			{
				//see if we're pushing at a wall and jump off it if so
				if (!(pm->ps->saber[0].saberFlags & SFL_NO_WALL_GRAB)
					&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_WALL_GRAB)))
				{
					//okay to do wall-grabs with this saber
					vec3_t check_dir = {}, mins = { pm->mins[0], pm->mins[1], 0 }, maxs = {
							   pm->maxs[0], pm->maxs[1], 24
					}, fwdAngles = { 0, pm->ps->viewangles[YAW], 0 };
					trace_t trace;
					int anim = -1;

					if (pm->cmd.rightmove)
					{
						if (pm->cmd.rightmove > 0)
						{
							anim = BOTH_FORCEWALLREBOUND_RIGHT;
							AngleVectors(fwdAngles, nullptr, check_dir, nullptr);
						}
						else if (pm->cmd.rightmove < 0)
						{
							anim = BOTH_FORCEWALLREBOUND_LEFT;
							AngleVectors(fwdAngles, nullptr, check_dir, nullptr);
							VectorScale(check_dir, -1, check_dir);
						}
					}
					else if (pm->cmd.forwardmove > 0)
					{
						anim = BOTH_FORCEWALLREBOUND_FORWARD;
						AngleVectors(fwdAngles, check_dir, nullptr, nullptr);
					}
					else if (pm->cmd.forwardmove < 0)
					{
						anim = BOTH_FORCEWALLREBOUND_BACK;
						AngleVectors(fwdAngles, check_dir, nullptr, nullptr);
						VectorScale(check_dir, -1, check_dir);
					}
					if (anim != -1)
					{
						vec3_t ideal_normal = {};
						vec3_t traceto = {};
						//trace in the dir we're pushing in and see if there's a vertical wall there
						VectorMA(pm->ps->origin, 16, check_dir, traceto); //was 8
						pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, CONTENTS_SOLID,
							static_cast<EG2_Collision>(0), 0); //FIXME: clip brushes too?
						VectorSubtract(pm->ps->origin, traceto, ideal_normal);
						VectorNormalize(ideal_normal);
						gentity_t* traceEnt = &g_entities[trace.entityNum];
						if (trace.fraction < 1.0f
							&& fabs(trace.plane.normal[2]) <= MAX_WALL_GRAB_SLOPE
							&& (trace.entityNum < ENTITYNUM_WORLD && traceEnt && traceEnt->s.solid != SOLID_BMODEL ||
								DotProduct(trace.plane.normal, ideal_normal) > 0.7)
							&& (traceEnt->client // (off a person: as before)
								|| PM_WallGoesOnUp(check_dir, CONTENTS_SOLID)))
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
		}
	}

	if (pm->gent
		&& pm->ps->forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
		&& pm->ps->weapon == WP_SABER
		&& (pm->ps->weaponTime > 0 || pm->cmd.buttons & BUTTON_ATTACK)
		&& (pm->ps->clientNum && !PM_ControlledByPlayer() || (pm->ps->clientNum < MAX_CLIENTS ||
			PM_ControlledByPlayer()) && BG_AllowThirdPersonSpecialMove(pm->ps) && !cg.zoomMode))
	{
		//okay, we just jumped and we're in an attack
		if (!PM_RollingAnim(pm->ps->legsAnim)
			&& !PM_InKnockDown(pm->ps)
			&& !PM_InDeathAnim()
			&& !PM_PainAnim(pm->ps->torsoAnim)
			&& !PM_FlippingAnim(pm->ps->legsAnim)
			&& !PM_SpinningAnim(pm->ps->legsAnim)
			&& !PM_SaberInSpecialAttack(pm->ps->torsoAnim))
		{
			//HMM... do NPCs need this logic?
			if (!PM_SaberInTransitionAny(pm->ps->saberMove) //not going to/from/between an attack anim
				&& !PM_SaberInAttack(pm->ps->saberMove) //not in attack anim
				&& pm->ps->weaponTime <= 0 //not busy
				&& pm->cmd.buttons & BUTTON_ATTACK) //want to attack
			{
				//not in an attack or finishing/starting/transitioning one
				if (PM_CheckBackflipAttackMove())
				{
					PM_SetSaberMove(PM_SaberBackflipAttackMove()); //backflip attack
				}
			}
		}
	}
	if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
	{
		if (!(pm->waterlevel == 1 && pm->cmd.upmove > 0 && pm->ps->forcePowerLevel[FP_LEVITATION] == FORCE_LEVEL_3 && pm
			->ps->forcePower >= 5))
		{
			return qfalse;
		}
		// jumping out of water uses some force
		pm->ps->forcePower -= 5;
	}

	if (pm->ps->forcePower < FATIGUE_JUMP)
	{
		//too tired to jump
		return qfalse;
	}

	PM_AddFatigue(pm->ps, FATIGUE_JUMP);

	if (pm->cmd.upmove > 0)
	{
		//no special jumps
		pm->ps->velocity[2] = JUMP_VELOCITY;
		pm->ps->forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height
		pm->ps->pm_flags |= PMF_JUMPING;
	}

	if (d_JediAI->integer || g_DebugSaberCombat->integer)
	{
		if (pm->ps->clientNum && pm->ps->weapon == WP_SABER)
		{
			Com_Printf("jumping\n");
		}
	}
	//Jumping
	pml.groundPlane = qfalse;
	pml.walking = qfalse;
	pm->ps->pm_flags |= PMF_JUMP_HELD;
	pm->ps->groundEntityNum = ENTITYNUM_NONE;
	pm->ps->jumpZStart = pm->ps->origin[2];

	if (pm->gent)
	{
		if (!Q3_TaskIDPending(pm->gent, TID_CHAN_VOICE))
		{
			PM_AddEvent(EV_JUMP);
		}
	}
	else
	{
		PM_AddEvent(EV_JUMP);
	}

	//Set the animations
	if (pm->ps->gravity > 0 && !PM_InSpecialJump(pm->ps->legsAnim) && !PM_InGetUp(pm->ps))
	{
		PM_JumpForDir();
	}

	return qtrue;
}

/*
=============
PM_CheckWaterJump
=============
*/
static qboolean PM_CheckWaterJump()
{
	vec3_t spot = {};
	vec3_t flatforward{};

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
	pm->ps->velocity[2] = 350 + (pm->ps->waterheight - pm->ps->origin[2]) * 2;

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
static void PM_WaterJumpMove()
{
	// waterjump has no control, but falls

	PM_StepSlideMove(1);

	pm->ps->velocity[2] -= pm->ps->gravity * pml.frametime;
	if (pm->ps->velocity[2] < 0)
	{
		// cancel as soon as we are falling down again
		pm->ps->pm_flags &= ~PMF_ALL_TIMES;
		pm->ps->pm_time = 0;
	}
}

extern float PM_WaterDeathFrame(const gentity_t* gent);

/*
===================
PM_WaterMove

===================
*/
static void PM_WaterMove()
{
	vec3_t wishvel{};
	float wishspeed = 0.0f;
	vec3_t wishdir = {};
	float scale = 0.0f;

	if (PM_CheckWaterJump())
	{
		PM_WaterJumpMove();
		return;
	}
	if (pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 && pm->waterlevel < 3)
	{
		if (PM_CheckJump())
		{
			// jumped away
			return;
		}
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
		&& (pm->ps->legsAnim == BOTH_DEATH19 ? PM_WaterDeathFrame(pm->gent) >= 20.0f : pm->ps->legsAnimTimer <= 0))	// BOTH_DEATH19: from its frame 20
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
		if (pm->watertype & CONTENTS_LADDER)
		{
			wishvel[2] = 0;
		}
		else
		{
			wishvel[2] = -60; // sink towards bottom
		}
	}
	else
	{
		for (int i = 0; i < 3; i++)
		{
			wishvel[i] = scale * pml.forward[i] * pm->cmd.forwardmove + scale * pml.right[i] * pm->cmd.rightmove;
		}
		wishvel[2] += scale * pm->cmd.upmove;
		if (!(pm->watertype & CONTENTS_LADDER)) //ladder
		{
			const float depth = pm->ps->origin[2] + pm->gent->client->standheight - pm->ps->waterheight;
			if (depth >= 12)
			{
				//too high!
				wishvel[2] -= 120; // sink towards bottom
				if (wishvel[2] > 0)
				{
					wishvel[2] = 0;
				}
			}
			else if (pm->ps->waterHeightLevel >= WHL_UNDER)
			{
			}
			else if (depth < 12)
			{
				//still deep
				wishvel[2] -= 60; // sink towards bottom
				if (wishvel[2] > 30)
				{
					wishvel[2] = 30;
				}
			}
		}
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
}

static qboolean PM_IsGunner()
{
	switch (pm->ps->weapon)
	{
	case WP_BLASTER_PISTOL:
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
	case WP_MELEE:
	case WP_STUN_BATON:
	case WP_BRYAR_PISTOL:
	case WP_TUSKEN_RIFLE:
	case WP_SBD_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

extern void G_SetWeapon(gentity_t* self, int wp);

static void PM_LadderMove()
{
	vec3_t wishvel{};
	float wishspeed = 0.0f;
	vec3_t wishdir = {};
	float scale = 0.0f;

	if (PM_CheckWaterJump())
	{
		PM_WaterJumpMove();
		return;
	}
	if (pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 && pm->waterlevel < 3)
	{
		if (PM_CheckJump())
		{
			// jumped away
			return;
		}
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
		if (pm->watertype & CONTENTS_LADDER)
		{
			wishvel[2] = 0;
		}
		else
		{
			wishvel[2] = -60; // sink towards bottom
		}
	}
	else
	{
		for (int i = 0; i < 3; i++)
		{
			wishvel[i] = scale * pml.forward[i] * pm->cmd.forwardmove + scale * pml.right[i] * pm->cmd.rightmove;
		}
		wishvel[2] += scale * pm->cmd.upmove;
		if (!(pm->watertype & CONTENTS_LADDER)) //ladder
		{
			const float depth = pm->ps->origin[2] + pm->gent->client->standheight - pm->ps->waterheight;
			if (depth >= 12)
			{
				//too high!
				wishvel[2] -= 120; // sink towards bottom
				if (wishvel[2] > 0)
				{
					wishvel[2] = 0;
				}
			}
			else if (pm->ps->waterHeightLevel >= WHL_UNDER)
			{
			}
			else if (depth < 12)
			{
				//still deep
				wishvel[2] -= 60; // sink towards bottom
				if (wishvel[2] > 30)
				{
					wishvel[2] = 30;
				}
			}
		}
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

	if (pm->ps->SaberActive())
	{
		pm->ps->SaberDeactivate();
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/saber/saberoff.mp3");
	}
	else
	{
		if (PM_IsGunner() == qtrue)
		{
			G_SetWeapon(pm->gent, WP_MELEE);
			G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/change.wav");
		}
	}
}

/*
===================
PM_FlyVehicleMove

===================
*/
static void PM_FlyVehicleMove()
{
	vec3_t wishvel = {};
	float wishspeed = 0.0f;
	vec3_t wishdir = {};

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
	if (pm->ps->clientNum)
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
			constexpr float smove = 0.0f;
			constexpr float fmove = 0.0f;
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
		VectorScale(wishvel, -1.0f, wishvel);
		VectorScale(wishdir, -1.0f, wishdir);
	}

	VectorCopy(wishvel, wishdir);
	wishspeed = VectorNormalize(wishdir);

	PM_Accelerate(wishdir, wishspeed, 100);

	PM_StepSlideMove(1);
}

static void PM_GrappleMove()
{
	vec3_t vel = {}, v = {};
	constexpr int anim = BOTH_FORCEINAIR1;

	VectorScale(pml.forward, -16, v);
	VectorAdd(pm->ps->lastHitLoc, v, v);
	VectorSubtract(v, pm->ps->origin, vel);
	const float vlen = VectorLength(vel);
	VectorNormalize(vel);

	if (pm->cmd.buttons & BUTTON_ATTACK || pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		return;
	}

	PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS, 350);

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
static void PM_FlyMove()
{
	vec3_t wishvel{};
	vec3_t wishdir = {};
	float accel = 0.0f;
	qboolean low_grav_move = qfalse;
	qboolean jet_pack_move = qfalse;

	// normal slowdown
	PM_Friction();

	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& pm->gent
		&& pm->gent->client
		&& (pm->gent->client->NPC_class == CLASS_BOBAFETT || pm->gent->client->NPC_class == CLASS_MANDO || pm->gent->
			client->NPC_class == CLASS_ROCKETTROOPER) && pm->gent->client->moveType == MT_FLYSWIM)
	{
		//jetpack accel
		accel = pm_flyaccelerate;
		jet_pack_move = qtrue;
	}
	else if (pm->ps->gravity <= 0
		&& (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() || pm->gent && pm->gent->client && pm->gent->
			client->moveType == MT_RUNJUMP))
	{
		PM_CheckJump();
		accel = 1.0f;
		pm->ps->velocity[2] -= pm->ps->gravity * pml.frametime;
		pm->ps->jumpZStart = pm->ps->origin[2]; //so we don't take a lot of damage when the gravity comes back on
		low_grav_move = qtrue;
	}
	else
	{
		accel = pm_flyaccelerate;
	}

	const float scale = PM_CmdScale(&pm->cmd);
	//
	// user intentions
	//
	if (!scale)
	{
		wishvel[0] = 0;
		wishvel[1] = 0;
		wishvel[2] = 0;
	}
	else
	{
		for (int i = 0; i < 3; i++)
		{
			wishvel[i] = scale * pml.forward[i] * pm->cmd.forwardmove + scale * pml.right[i] * pm->cmd.rightmove;
		}
		if (jet_pack_move)
		{
			wishvel[2] += pm->cmd.upmove;
		}
		else if (low_grav_move)
		{
			wishvel[2] += scale * pm->cmd.upmove;
			VectorScale(wishvel, 0.5f, wishvel);
		}
	}

	VectorCopy(wishvel, wishdir);
	const float wishspeed = VectorNormalize(wishdir);

	PM_Accelerate(wishdir, wishspeed, accel);

	PM_StepSlideMove(1);
}

qboolean PM_GroundSlideOkay(const float z_normal)
{
	if (z_normal > 0)
	{
		if (pm->ps->velocity[2] > 0)
		{
			if (pm->ps->legsAnim == BOTH_WALL_RUN_RIGHT
				|| pm->ps->legsAnim == BOTH_WALL_RUN_LEFT
				|| pm->ps->legsAnim == BOTH_WALL_RUN_RIGHT_STOP
				|| pm->ps->legsAnim == BOTH_WALL_RUN_LEFT_STOP
				|| pm->ps->legsAnim == BOTH_FORCEWALLRUNFLIP_START
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND
				|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START
				|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK
				|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND
				|| PM_InReboundJump(pm->ps->legsAnim))
			{
				return qfalse;
			}
		}
	}
	return qtrue;
}

/*
===================
PM_AirMove

===================
*/
void PM_CheckGrab();

// Wall-run from the air (Fallen Order style): jumping at a wall at an angle while holding forward starts the wall-run
// on it (the ground start is jump + strafe + forward next to a wall, PM_CheckJump). Player only (like the long leap),
// once per airtime. Same wall rules as the ground start (flat wall, Force Jump 2+, saber flags), same lift, cost, sound.
static qboolean s_airWallRan[MAX_CLIENTS]; // started one in this airtime (cleared on landing; not worth saving)
static qboolean s_airJumped[MAX_CLIENTS]; // jump was pressed in this airtime (cleared on landing): only a jump starts an air wall-run
static void PM_CheckAirWallRun()
{
	if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() || !pm->gent || !pm->gent->client)
	{
		return;
	}
	const int idx = pm->ps->clientNum < MAX_CLIENTS ? pm->ps->clientNum : 0;

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		s_airWallRan[idx] = qfalse;
		s_airJumped[idx] = qfalse;
		return;
	}

	// Only a jump (even a tap) lifts the player into a wall-run: running round a corner close to a wall, or dropping
	// off a step, leaves the ground for a moment too and must not pull the player onto the wall. The jump's own frame
	// counts (PM_CheckJump has already left the ground when this runs).
	if (pm->cmd.upmove > 0)
	{
		s_airJumped[idx] = qtrue;
	}

	if (s_airWallRan[idx]
		|| !s_airJumped[idx]
		|| pm->ps->pm_flags & (PMF_STUCK_TO_WALL | PMF_RESPAWNED | PMF_TRIGGER_PUSHED)
		|| pm->cmd.forwardmove <= 0
		|| pm->ps->forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_2
		|| pm->ps->pm_type != PM_NORMAL
		|| pm->waterlevel > 1
		|| pm->gent->s.m_iVehicleNum != 0
		|| pm->ps->velocity[2] < -AIR_WALL_RUN_MAX_FALL // falling fast: too late to catch the wall
		|| (PM_InSpecialJump(pm->ps->legsAnim) // wall-runs, flips, the long leap...
			&& !(pm->ps->pm_flags & PMF_AIR_DASHED && pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START)) // but the jump dash pose can catch a wall
		|| PM_InKnockDown(pm->ps)
		|| PM_InRoll(pm->ps)
		|| PM_InLedgeMove(pm->ps->legsAnim)
		|| !WP_ForcePowerAvailable(pm->gent, FP_LEVITATION, 0)
		|| !PM_WallRunSprintOk())
	{
		return;
	}

	if (pm->ps->weapon == WP_SABER
		&& (pm->ps->saber[0].saberFlags & SFL_NO_WALL_RUNS || pm->ps->dualSabers && pm->ps->saber[1].saberFlags & SFL_NO_WALL_RUNS))
	{
		return;
	}

	vec3_t hvel = {};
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

	vec3_t fwd = {}, right = {}, fwd_angles = {}, trace_to = {}, mins = {}, maxs = {};
	trace_t trace;
	VectorSet(fwd_angles, 0.0f, pm->ps->viewangles[YAW], 0.0f);
	AngleVectors(fwd_angles, fwd, right, nullptr);
	VectorSet(mins, pm->mins[0], pm->mins[1], 0.0f);
	VectorSet(maxs, pm->maxs[0], pm->maxs[1], 24.0f);

	for (int side = 0; side < 2; side++)
	{
		const float sign = side == 0 ? 1.0f : -1.0f; // right, then left
		VectorMA(pm->ps->origin, sign * wall_reach, right, trace_to);
		pm->trace(&trace, pm->ps->origin, mins, maxs, trace_to, pm->ps->clientNum, MASK_PLAYERSOLID,
			static_cast<EG2_Collision>(0), 0);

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

		// along the wall at least as fast as now, and the ground start's lift
		vec3_t along = {};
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
		pm->ps->forcePowersActive |= 1 << FP_LEVITATION;

		PM_SetAnim(pm, pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, side == 0 ? BOTH_WALL_RUN_RIGHT : BOTH_WALL_RUN_LEFT,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		pm->ps->forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height
		pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL | PMF_JUMP_HELD;
		s_airWallRan[idx] = qtrue;
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
		WP_ForcePowerDrain(pm->gent, FP_LEVITATION, 0);
		return;
	}
}

// Air dash chain (dash / jump / dash): a jump in the dash pose flips (BOTH_FLIP_F, the force jump's forward flip) and allows one more dash, still
// limited by Dash_Count (2, then the 2.5 s cooldown): with no dash left the flip just ends in a fall or landing. Once per
// jump (s_dashFlipped, cleared on landing). A dash that ends more than AIR_DASH_HIGH above the floor drops into
// BOTH_FORCEINAIR1 (normal landing); lower, the pose is held into BOTH_FORCEJUMPDASH_LAND and its slide.
static qboolean s_dashFlipped[MAX_GENTITIES];
#define AIR_DASH_HIGH	96.0f

static qboolean PM_AirDashTooHigh()
{
	trace_t tr;
	vec3_t end = {};
	VectorCopy(pm->ps->origin, end);
	end[2] -= AIR_DASH_HIGH;
	pm->trace(&tr, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum, MASK_PLAYERSOLID,
		static_cast<EG2_Collision>(0), 0);
	return tr.fraction >= 1.0f && !tr.startsolid && !tr.allsolid ? qtrue : qfalse;
}

// Air dash (Jedi Survivor style): the dash button in the air dashes in the move direction (forward if none), once until
// landing; the flying pose is the long leap start anim (attack with the saber: its leap attack). Rules: the double jump's (Force Jump 3, jump more than half
// done (rising or falling) - so jump, double jump, air dash chain) and the floor dash's count and timer. Holds the height
// while it lasts (AIR_DASH_TIME), then falls in the pose; the landing slides like the long leap (PM_GetLandingAnim).
static void PM_CheckAirDash()
{
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		pm->ps->pm_flags &= ~PMF_AIR_DASHED;
		return;
	}

	if (pm->ps->pm_flags & PMF_AIR_DASHED)
	{
		if (level.time - pm->ps->dashlaststartTime < AIR_DASH_TIME
			&& (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK))
		{// dashing: keep the speed and the height (only in the dash poses: a wall-run caught out of the dash takes over)
			vec3_t dir = {};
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
				if (!pm->ps->SaberActive())
				{
					pm->ps->SaberActivate();
				}
				PM_SetSaberMove(LS_JUMPDASH_ATTACK);
			}
		}
		if (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START
			&& level.time - pm->ps->dashlaststartTime >= AIR_DASH_TIME
			&& PM_AirDashTooHigh())
		{// the boost is over and the floor is far below: fall in BOTH_FORCEINAIR1 (normal landing, not the dash slide)
			PM_SetAnim(pm, pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START ? SETANIM_BOTH : SETANIM_LEGS, BOTH_FORCEINAIR1,
				SETANIM_FLAG_OVERRIDE, 100);
		}
		else if (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START)
		{// the pose is held until the landing, which goes into BOTH_FORCEJUMPDASH_LAND and its slide (as the long leap)
			if (pm->ps->legsAnimTimer < 100)
			{
				pm->ps->legsAnimTimer = 100;
			}
			if (pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START && pm->ps->torsoAnimTimer < 100)
			{
				pm->ps->torsoAnimTimer = 100;
			}
		}
		return;
	}

	if (pm->ps->Dash_Count >= 2 && level.time - pm->ps->dashlaststartTime >= 2500)
	{// the floor dash cooldown is over
		pm->ps->Dash_Count = 0;
	}

	if (!(pm->cmd.buttons & BUTTON_DASH)
		|| pm->ps->pm_flags & (PMF_DASH_HELD | PMF_RESPAWNED | PMF_STUCK_TO_WALL | PMF_TRIGGER_PUSHED) // one press = one dash
		// not out of the force long leap: it plays out as OpenJK SP (start / attack / landing slide)
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
		|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND
		// Force Jump 3; any time in the air (rising or falling)
		|| pm->ps->forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3
		// and the floor dash's count and timer (g_active.cpp): two dashes, then the 2.5 s cooldown
		|| pm->ps->Dash_Count >= 2
		|| level.time - pm->ps->dashlaststartTime < 100
		|| pm->ps->pm_type != PM_NORMAL
		|| pm->waterlevel > 1
		|| pm->gent && pm->gent->s.m_iVehicleNum != 0
		|| PM_InKnockDown(pm->ps)
		|| PM_InRoll(pm->ps)
		|| PM_InLedgeMove(pm->ps->legsAnim)
		|| pm->ps->legsAnim == BOTH_WALL_RUN_LEFT
		|| pm->ps->legsAnim == BOTH_WALL_RUN_RIGHT
		|| PM_SaberInAttack(pm->ps->saberMove)
		|| PM_KickMove(pm->ps->saberMove)
		|| (pm->cmd.forwardmove < 0
			|| pm->cmd.rightmove > 0
			|| pm->cmd.rightmove < 0))
	{
		return;
	}

	vec3_t fwd_angles = {}, fwd = {}, right = {}, dir = {};
	VectorSet(fwd_angles, 0.0f, pm->ps->viewangles[YAW], 0.0f);
	AngleVectors(fwd_angles, fwd, right, nullptr);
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
	pm->ps->dashlaststartTime = level.time;
	if (pm->ps->Dash_Count == 2 && pm->gent)
	{// the dash timer on the HUD, as the floor dash (g_active.cpp)
		gentity_t* te = G_TempEntity(pm->ps->origin, EV_DASHTIMER);
		te->s.time = level.time;
		te->s.time2 = 2500;
		te->owner = pm->gent;
		te->s.otherEntityNum = pm->ps->clientNum;
		gi.linkentity(te);
	}

	PM_SetAnim(pm, pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, BOTH_FORCEJUMPDASH_START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	pm->ps->legsAnimTimer = AIR_DASH_TIME;
	if (pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START)
	{
		pm->ps->torsoAnimTimer = AIR_DASH_TIME;
	}
	if (pm->gent)
	{
		G_Sound(pm->gent, G_SoundIndex("sound/weapons/force/air_dash.mp3")); // own air dash sound (DH 2026-11-01; the floor dash keeps dash.mp3)
	}
}

// Double jump (Fallen Order style): a second jump press in the air jumps again, once until landing (Force Jump 3).
// Runs after the normal in-air jump checks; anything they started (wall flips, wall-run jump-off...) comes first.
// the double jump's flip plays DOUBLE_JUMP_FLIP_ANIM_SCALE times as fast (bg_panimate.cpp PM_SaberStartTransAnim):
// set only while PM_CheckDoubleJump starts it
qboolean pm_doubleJumpFlipAnim = qfalse;

static void PM_CheckDoubleJump(const int legs_anim_before)
{
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		pm->ps->pm_flags &= ~PMF_DOUBLE_JUMPED;
		return;
	}

	if (pm->ps->pm_flags & (PMF_DOUBLE_JUMPED | PMF_JUMP_HELD | PMF_RESPAWNED | PMF_TRIGGER_PUSHED)
		|| pm->cmd.upmove <= 0
		|| pm->ps->velocity[2] <= 0.0f // not while falling: then the jump button is force fall
		|| pm->ps->velocity[2] > DOUBLE_JUMP_MAX_RISE // the first jump must be more than half done (rising slower than half a jump)
		|| pm->ps->legsAnim != legs_anim_before // an in-air jump move was just started
		|| pm->ps->pm_type != PM_NORMAL
		|| pm->ps->forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3
		|| pm->waterlevel > 1
		|| pm->gent && pm->gent->s.m_iVehicleNum != 0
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
	pm->ps->forceJumpZStart = pm->ps->origin[2]; // a force jump height limit counts from here
	pm->ps->pm_flags |= PMF_DOUBLE_JUMPED | PMF_JUMP_HELD | PMF_JUMPING;

	pm_doubleJumpFlipAnim = qtrue; // the flip plays faster (PM_SaberStartTransAnim)
	PM_SetAnim(pm, pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	pm_doubleJumpFlipAnim = qfalse;
	PM_AddEvent(EV_JUMP);
}

// Cancel the force jump dash (NOT the force long leap - OpenJK SP has no cancel for it) with +back while still in
// the air (pose BOTH_FORCEJUMPDASH_START or _ATTACK):
// the forward movement stops, the pose goes to BOTH_FORCEINAIR1 and the body only falls straight down until it lands:
// no forward, back or side movement (no air control, no air dash, no double jump), normal gravity, the leap attack
// ended, so force fall can be used while falling. Once the floor is touched (BOTH_FORCEJUMPDASH_LAND and its slide)
// it can't be cancelled: the slide plays out. The dash only goes forward (dash + forward, PM_CheckAirDash), so +back
// cancels it at any time in the air. Player only (s_leapCancelled is cleared on landing; not worth saving).
static qboolean s_leapCancelled[MAX_CLIENTS];

static void PM_CheckLeapCancel()
{
	if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		return;
	}
	const int idx = pm->ps->clientNum < MAX_CLIENTS ? pm->ps->clientNum : 0;

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE || pm->waterlevel > 1 || pm->ps->pm_type != PM_NORMAL)
	{
		s_leapCancelled[idx] = qfalse;
		return;
	}

	if (!s_leapCancelled[idx])
	{
		if (pm->cmd.forwardmove >= 0
			|| pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START && pm->ps->legsAnim != BOTH_FORCEJUMPDASH_ATTACK)
		{
			return;
		}

		// cancel: stop all forward movement and drop
		s_leapCancelled[idx] = qtrue;
		pm->ps->velocity[0] = 0.0f;
		pm->ps->velocity[1] = 0.0f;
		pm->ps->pm_flags &= ~PMF_SLOW_MO_FALL; // normal gravity
		pm->ps->pm_flags |= PMF_DOUBLE_JUMPED; // no double jump until landing
		if (pm->ps->saberMove == LS_JUMPDASH_ATTACK || PM_SaberInAttack(pm->ps->saberMove))
		{// end the dash attack (force fall isn't allowed during a saber attack)
			pm->ps->saberMove = LS_READY;
			pm->ps->weaponTime = 0;
		}
		PM_SetAnim(pm, SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE, 100);
	}

	// cancelled: only fall, no forward / back / side movement until landing (the jump button stays for force fall)
	pm->cmd.forwardmove = 0;
	pm->cmd.rightmove = 0;
	pm->cmd.buttons &= ~BUTTON_DASH;
	if ((pm->ps->legsAnim == BOTH_INAIR1 || pm->ps->legsAnim == BOTH_INAIR1_ANI) || (pm->ps->legsAnim == BOTH_JUMP1 || pm->ps->legsAnim == BOTH_JUMP1_MAUL || pm->ps->legsAnim == BOTH_JUMP1_VADER || pm->ps->legsAnim == BOTH_JUMP1_YODA) || (pm->ps->legsAnim == BOTH_FORCEJUMP1 || pm->ps->legsAnim == BOTH_FORCEJUMP1_VADER))
	{// keep the falling pose
		PM_SetAnim(pm, SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE, 100);
	}
}

// The dash chain's flip (see s_dashFlipped): jump in the dash pose (or falling out of it, BOTH_FORCEINAIR1) before landing.
static void PM_CheckAirDashFlip()
{
	const int idx = pm->ps->clientNum;

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		s_dashFlipped[idx] = qfalse;
		return;
	}
	if (s_dashFlipped[idx])
	{
		if (pm->ps->legsAnim == BOTH_FLIP_F && pm->ps->legsAnimTimer <= 50)
		{// the flip is over and no second dash: fall
			PM_SetAnim(pm, pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE, 100);
		}
		return;
	}
	if (!(pm->ps->pm_flags & PMF_AIR_DASHED)
		|| pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START && pm->ps->legsAnim != BOTH_FORCEINAIR1
		|| pm->cmd.upmove <= 0
		|| pm->ps->pm_flags & PMF_JUMP_HELD
		|| idx < MAX_CLIENTS && s_leapCancelled[idx] // cancelled with +back: only falls
		|| pm->ps->pm_type != PM_NORMAL
		|| pm->waterlevel > 1
		|| PM_SaberInAttack(pm->ps->saberMove))
	{
		return;
	}

	s_dashFlipped[idx] = qtrue;
	pm->ps->pm_flags &= ~PMF_AIR_DASHED; // one more dash, if Dash_Count allows it
	pm->ps->pm_flags |= PMF_DOUBLE_JUMPED | PMF_JUMP_HELD | PMF_JUMPING;
	if (pm->ps->velocity[2] < DOUBLE_JUMP_VELOCITY * 0.5f)
	{// a small hop
		pm->ps->velocity[2] = DOUBLE_JUMP_VELOCITY * 0.5f;
	}
	pm->ps->forceJumpZStart = pm->ps->origin[2]; // fall damage counts from here
	PM_SetAnim(pm, pm->ps->weaponTime ? SETANIM_LEGS : SETANIM_BOTH, BOTH_FLIP_F, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	PM_AddEvent(EV_JUMP);
}

extern qboolean BG_VehicleModern(const Vehicle_t* p_veh);
extern qboolean BG_SpeederModern(const Vehicle_t* p_veh);
extern float BG_SpeederModernStrafeSpeed(const Vehicle_t* p_veh);
extern float BG_SpeederModernTurnFrac(const Vehicle_t* p_veh, float speed);
extern float BG_VehApproachAngle(float cur, float target, float maxRate, float gain, float dt);
constexpr float SPEEDER_MODERN_GRIP = 8.0f;
constexpr float VEHICLE_MODERN_LEG_GRIP = 30.0f;
constexpr float SPEEDER_MODERN_TURN_BANK = 0.6f;
constexpr float SPEEDER_MODERN_BANK_SPEED = 0.5f;
constexpr float SPEEDER_MODERN_STRAFE_BANK = 0.4f;
constexpr float SPEEDER_MODERN_ROLL_RATE = 150.0f;
constexpr float SPEEDER_MODERN_PITCH_RATE = 90.0f;
constexpr float SPEEDER_MODERN_LEVEL_GAIN = 6.0f;

static void PM_VehicleModernGrip(const vec3_t wishdir, const float grip)
{
	vec3_t dir = { wishdir[0], wishdir[1], 0.0f };
	if (pml.frametime <= 0.0f || VectorNormalize(dir) < 0.001f)
	{
		return;
	}
	const float along = pm->ps->velocity[0] * dir[0] + pm->ps->velocity[1] * dir[1];
	const float k = 1.0f - expf(-grip * pml.frametime);
	pm->ps->velocity[0] -= (pm->ps->velocity[0] - along * dir[0]) * k;
	pm->ps->velocity[1] -= (pm->ps->velocity[1] - along * dir[1]) * k;
}

static void PM_AirMove()
{
	vec3_t wishvel = {};
	float fmove = 0.0f, smove = 0.0f;
	vec3_t wishdir = {};
	float wishspeed = 0.0f;
	usercmd_t cmd = {};
	float grav_mod = 1.0f;

	float jumpMultiplier = 0.0f;
	PM_CheckLeapCancel(); // +back cancels the long leap / air dash

	if (pm->ps->weapon == WP_MELEE)
	{
		jumpMultiplier = 5.0;
	}
	else
	{
		jumpMultiplier = 1.0;
	}

#if METROID_JUMP
	{
		PM_CheckAirDashFlip(); // dash / jump (flip) / dash
		const int legs_anim_before = pm->ps->legsAnim;
		PM_CheckJump();
		PM_CheckDoubleJump(legs_anim_before);
		PM_CheckAirDash();
		PM_CheckAirWallRun();
	}
#endif
	PM_CheckGrab();

	PM_Friction();

	fmove = pm->cmd.forwardmove;
	smove = pm->cmd.rightmove;

	cmd = pm->cmd;
	PM_CmdScale(&cmd);

	// set the movementDir so clients can rotate the legs for strafing
	PM_SetMovementDir();

	// project moves down to flat plane
	pml.forward[2] = 0;
	pml.right[2] = 0;
	VectorNormalize(pml.forward);
	VectorNormalize(pml.right);

	const Vehicle_t* p_veh = nullptr;

	if (pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE)
	{
		p_veh = pm->gent->m_pVehicle;
	}

	if (p_veh && p_veh->m_pVehicleInfo->hoverHeight > 0)
	{
		//in a hovering vehicle, have air control
		// Flying Or Breaking, No Control
		//--------------------------------
		if (p_veh->m_ulFlags & VEH_FLYING || p_veh->m_ulFlags & VEH_SLIDEBREAKING)
		{
			VectorClear(wishvel);
			VectorClear(wishdir);
		}

		// Out Of Control - Maintain pos3 Velocity
		//-----------------------------------------
		else if (p_veh->m_ulFlags & VEH_OUTOFCONTROL || p_veh->m_ulFlags & VEH_STRAFERAM)
		{
			VectorCopy(pm->gent->pos3, wishvel);
			VectorCopy(wishvel, wishdir);
		}

		// Boarding - Maintain Boarding Velocity
		//---------------------------------------
		else if (p_veh->m_iBoarding)
		{
			VectorCopy(p_veh->m_vBoardingVelocity, wishvel);
			VectorCopy(wishvel, wishdir);
		}

		// Otherwise, Normal Velocity
		//----------------------------
		else
		{
			VectorScale(pm->ps->moveDir, pm->ps->speed, wishvel);
			VectorCopy(pm->ps->moveDir, wishdir);
			if (BG_SpeederModern(p_veh) && p_veh->m_ucmd.rightmove)
			{
				vec3_t strafe_dir = {};
				const vec3_t yaw_only = { 0.0f, p_veh->m_vOrientation[YAW], 0.0f };
				AngleVectors(yaw_only, nullptr, strafe_dir, nullptr);
				VectorMA(wishvel, BG_SpeederModernStrafeSpeed(p_veh) * p_veh->m_ucmd.rightmove / 127.0f,
					strafe_dir, wishvel);
			}
		}
	}
	else if (pm->ps->pm_flags & PMF_SLOW_MO_FALL
		|| pm->ps->pm_flags & PMF_AIR_DASHED
		&& (pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK))
	{
		//no air-control (the jump dash too: the movement keys don't steer it, +back only stops it - PM_CheckLeapCancel)
		VectorClear(wishvel);
	}
	else
	{
		for (int i = 0; i < 2; i++)
		{
			wishvel[i] = pml.forward[i] * fmove + pml.right[i] * smove;
		}
		wishvel[2] = 0;
	}

	VectorCopy(wishvel, wishdir);
	wishspeed = VectorNormalize(wishdir);

	if (DotProduct(pm->ps->velocity, wishdir) < 0.0f)
	{
		//Encourage deceleration away from the current velocity
		wishspeed *= pm_airDecelRate;
	}

	// not on ground, so little effect on velocity
	float accelerate = pm_airaccelerate;
	if (p_veh && p_veh->m_pVehicleInfo->type == VH_SPEEDER)
	{
		//speeders have more control in air
		//in mid-air
		accelerate = p_veh->m_pVehicleInfo->acceleration;
		if (pml.groundPlane)
		{
			//on a slope of some kind, shouldn't have much control and should slide a lot
			accelerate *= 0.5f;
		}
		if (p_veh->m_ulFlags & VEH_SLIDEBREAKING)
		{
			VectorScale(pm->ps->velocity, 0.80f, pm->ps->velocity);
		}
		if (pm->ps->velocity[2] > 1000.0f)
		{
			pm->ps->velocity[2] = 1000.0f;
		}
	}
	PM_Accelerate(wishdir, wishspeed, accelerate);
	if (p_veh && p_veh->m_pVehicleInfo->hoverHeight > 0 && wishspeed > 0.0f && BG_SpeederModern(p_veh))
	{
		PM_VehicleModernGrip(wishdir, SPEEDER_MODERN_GRIP);
	}

	// we may have a ground plane that is very steep, even
	// though we don't have a groundentity
	// slide along the steep plane
	if (pml.groundPlane)
	{
		if (PM_GroundSlideOkay(pml.groundTrace.plane.normal[2]))
		{
			PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.plane.normal, pm->ps->velocity, OVERCLIP);
		}
	}

	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0
		&& pm->ps->forceJumpZStart
		&& pm->ps->velocity[2] > 0)
	{
		//I am force jumping and I'm not holding the button anymore
		const float cur_height = pm->ps->origin[2] - pm->ps->forceJumpZStart + pm->ps->velocity[2] * pml.frametime;
		float max_jump_height = forceJumpHeight[pm->ps->forcePowerLevel[FP_LEVITATION]] * jumpMultiplier;

		if (pm->ps->weapon == WP_MELEE)
		{
			max_jump_height *= 30;
		}
		if (cur_height >= max_jump_height)
		{
			//reached top, cut velocity
			pm->ps->velocity[2] = 0;
		}
	}

	if (pm->ps->pm_flags & PMF_STUCK_TO_WALL)
	{
		grav_mod = 0.0f;
	}
	// SJE: charging Force Repulse floats in place (PM_RepulseHover): no air dash / wall-run / jump speed carried on
	if (pm->ps->forcePowersActive & 1 << FP_REPULSE && pm->ps->repulseChargeStart && pm->ps->stats[STAT_HEALTH] > 0)
	{
		pm->ps->velocity[0] = pm->ps->velocity[1] = 0.0f;
	}
	PM_StepSlideMove(grav_mod);

	if (p_veh && pm->ps->pm_flags & PMF_BUMPED)
	{
		// Reduce "Bounce Up Wall" Velocity
		//----------------------------------
		if (pm->ps->velocity[2] > 0)
		{
			pm->ps->velocity[2] *= 0.1f;
		}
	}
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
static void PM_StepDown()
{
	trace_t trace;
	vec3_t down = {};

	if (pm->ps->groundEntityNum == ENTITYNUM_NONE || !pml.groundPlane || pm->ps->velocity[2] > 0
		|| pm->ps->gravity <= 0 || pm->ps->pm_flags & PMF_TIME_KNOCKBACK || pm->waterlevel > 1)
	{
		return;
	}
	if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE)
	{
		return; // vehicles do their own thing
	}
	VectorCopy(pm->ps->origin, down);
	down[2] -= STEPSIZE;
	pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask,
		static_cast<EG2_Collision>(0), 0);
	if (trace.allsolid || trace.startsolid || trace.fraction >= 1.0f || trace.fraction <= 0.0f
		|| trace.plane.normal[2] < MIN_WALK_NORMAL)
	{
		return; // still on the ground, or nothing walkable within a step: fall
	}
	if (trace.entityNum != ENTITYNUM_WORLD
		&& (trace.entityNum < 0 || trace.entityNum >= ENTITYNUM_WORLD || g_entities[trace.entityNum].s.eType != ET_MOVER))
	{
		return; // only the world and movers, not onto someone
	}
	VectorCopy(trace.endpos, pm->ps->origin);
	PM_ClipVelocity(pm->ps->velocity, trace.plane.normal, pm->ps->velocity, OVERCLIP);
}

/*
===================
PM_WalkMove

===================
*/
qboolean PM_CrouchAnim(int anim);

static void PM_WalkMove()
{
	int i = 0;
	vec3_t wishvel{};
	vec3_t wishdir = {};
	float wishspeed = 0.0f;
	usercmd_t cmd = {};
	float accelerate = 0.0f;

	if (pm->ps->gravity < 0)
	{
		//float away
		pm->ps->velocity[2] -= pm->ps->gravity * pml.frametime;
		pm->ps->groundEntityNum = ENTITYNUM_NONE;
		pml.groundPlane = qfalse;
		pml.walking = qfalse;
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

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE && //on ground
		pm->ps->velocity[2] <= 0 && //not going up
		pm->ps->pm_flags & PMF_TIME_KNOCKBACK) //knockback fimter on (stops friction)
	{
		pm->ps->pm_flags &= ~PMF_TIME_KNOCKBACK;
	}

	qboolean slide = qfalse;
	if (pm->ps->pm_type == PM_DEAD)
	{
		//corpse
		if (g_entities[pm->ps->groundEntityNum].client)
		{
			//on a client
			if (g_entities[pm->ps->groundEntityNum].health > 0)
			{
				//a living client
				//no friction
				slide = qtrue;
			}
		}
	}
	if (!slide)
	{
		PM_Friction();
	}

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
	if (pm->ps->clientNum)
	{
		//NPC
		// If The UCmds Were Set, But Never Converted Into A MoveDir, Then Make The WishDir From UCmds
		//--------------------------------------------------------------------------------------------
		if ((fmove != 0.0f || smove != 0.0f) && VectorCompare(pm->ps->moveDir, vec3_origin))
		{
			//gi.Printf("Generating MoveDir\n");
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
			wishspeed = pm->ps->speed;
			VectorScale(pm->ps->moveDir, pm->ps->speed, wishvel);
			VectorCopy(pm->ps->moveDir, wishdir);
		}
	}
	else
	{
		for (i = 0; i < 3; i++)
		{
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

	// clamp the speed lower if ducking
	if (pm->ps->pm_flags & PMF_DUCKED && !PM_InKnockDown(pm->ps))
	{
		if (wishspeed > pm->ps->speed * pm_duckScale)
		{
			wishspeed = pm->ps->speed * pm_duckScale;
		}
	}

	// clamp the speed lower if wading or walking on the bottom
	if (pm->waterlevel)
	{
		float water_scale = pm->waterlevel / 3.0;
		water_scale = 1.0 - (1.0 - pm_swimScale) * water_scale;
		if (wishspeed > pm->ps->speed * water_scale)
		{
			wishspeed = pm->ps->speed * water_scale;
		}
	}

	// when a player gets hit, they temporarily lose
	// full control, which allows them to be moved a bit
	if (Flying == FLY_HOVER)
	{
		accelerate = pm_vehicleaccelerate;
	}
	else if (pm->ps->pm_flags & PMF_TIME_KNOCKBACK || pm->ps->pm_flags & PMF_TIME_NOFRICTION)
	{
		accelerate = pm_airaccelerate;
	}
	else if (pml.groundTrace.surfaceFlags & SURF_SLICK)
	{
		if (g_allowslipping->integer && !(pm->cmd.buttons & BUTTON_WALKING))
		{
			accelerate = 0.1f;

			if (!PM_SpinningSaberAnim(pm->gent->client->ps.legsAnim)
				&& !PM_FlippingAnim(pm->gent->client->ps.legsAnim)
				&& !PM_RollingAnim(pm->gent->client->ps.legsAnim)
				&& !PM_InKnockDown(&pm->gent->client->ps))
			{
				int knock_anim = 0; //default knockdown
				if (Q_irand(0, 3) > 2)
				{
					knock_anim = BOTH_KNOCKDOWN1;
				}
				else
				{
					knock_anim = BOTH_KNOCKDOWN4;
				}

				PM_SetAnim(pm, SETANIM_BOTH, knock_anim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
				pm->gent->client->ps.legsAnimTimer += 1000;
				pm->gent->client->ps.torsoAnimTimer += 1000;

				if (PM_InOnGroundAnim(pm->ps) || PM_InKnockDown(pm->ps))
				{
					pm->gent->client->ps.legsAnimTimer += 1000;
					pm->gent->client->ps.torsoAnimTimer += 1000;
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
		accelerate = pm_accelerate;

		// Wind Affects Acceleration
		//===================================================
		if (wishspeed > 0.0f && pm->gent && !pml.walking)
		{
			if (gi.WE_GetWindGusting(pm->gent->currentOrigin))
			{
				vec3_t wind_dir = {};
				if (gi.WE_GetWindVector(wind_dir, pm->gent->currentOrigin))
				{
					if (gi.WE_IsOutside(pm->gent->currentOrigin))
					{
						VectorScale(wind_dir, -1.0f, wind_dir);
						accelerate *= 1.0f - DotProduct(wishdir, wind_dir) * 0.55f;
					}
				}
			}
		}
		//===================================================
	}

	PM_Accelerate(wishdir, wishspeed, accelerate);
	if (wishspeed > 0.0f && pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE
		&& pm->gent->m_pVehicle && (pm->gent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER
			|| pm->gent->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
		&& !(pm->ps->pm_flags & (PMF_TIME_KNOCKBACK | PMF_TIME_NOFRICTION))
		&& !(pml.groundTrace.surfaceFlags & SURF_SLICK) && BG_VehicleModern(pm->gent->m_pVehicle))
	{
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
			if (!(pm->ps->eFlags & EF_FORCE_GRIPPED) && !(pm->ps->eFlags & EF_FORCE_DRAINED) && !(pm->ps->eFlags &
				EF_FORCE_GRASPED))
			{
				pm->ps->velocity[2] -= pm->ps->gravity * pml.frametime;
			}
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
		PM_StepSlideMove(1);
	}
	else
	{
		PM_StepSlideMove(0);
		PM_StepDown(); // SJE 2026-12-02: stay on the stairs going down
	}
}

/*
==============
PM_DeadMove
==============
*/
static void PM_DeadMove()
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
static void PM_NoclipMove()
{
	vec3_t wishvel{};
	vec3_t wishdir = {};

	if (pm->gent && pm->gent->client)
	{
		pm->ps->viewheight = pm->gent->client->standheight + STANDARD_VIEWHEIGHT_OFFSET;

		VectorCopy(pm->gent->mins, pm->mins);
		VectorCopy(pm->gent->maxs, pm->maxs);
	}
	else
	{
		pm->ps->viewheight = DEFAULT_MAXS_2 + STANDARD_VIEWHEIGHT_OFFSET; //DEFAULT_VIEWHEIGHT;

		if (!DEFAULT_MINS_0 || !DEFAULT_MINS_1 || !DEFAULT_MAXS_0 || !DEFAULT_MAXS_1)
		{
			assert(0);
		}

		pm->mins[0] = DEFAULT_MINS_0;
		pm->mins[1] = DEFAULT_MINS_1;
		pm->mins[2] = DEFAULT_MINS_2;

		pm->maxs[0] = DEFAULT_MAXS_0;
		pm->maxs[1] = DEFAULT_MAXS_1;
		pm->maxs[2] = DEFAULT_MAXS_2;
	}

	// friction

	const float speed = VectorLength(pm->ps->velocity);
	if (speed < 1)
	{
		VectorCopy(vec3_origin, pm->ps->velocity);
	}
	else
	{
		float drop = 0;

		constexpr float friction = pm_friction * 1.5; // extra friction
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

/*
================
PM_FootstepForSurface

Returns an event number apropriate for the groundsurface
================
*/
static int PM_FootstepForSurface()
{
	if (pml.groundTrace.surfaceFlags & SURF_NOSTEPS)
	{
		return 0;
	}
	if (pml.groundTrace.surfaceFlags & SURF_METALSTEPS)
	{
		return EV_FOOTSTEP_METAL;
	}
	return EV_FOOTSTEP;
}

static float PM_DamageForDelta(const int delta)
{
	float damage = delta;
	if (pm->gent->NPC)
	{
		if (pm->ps->weapon == WP_SABER
			|| pm->gent->client && pm->gent->client->NPC_class == CLASS_REBORN)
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
	if (pm->gent)
	{
		int dflags = DAMAGE_NO_ARMOR;
		if (pm->gent->NPC && pm->gent->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
		{
			damage = 1000;
			dflags |= DAMAGE_DIE_ON_IMPACT;
		}
		else
		{
			damage = PM_DamageForDelta(damage);

			if (pm->gent->flags & FL_NO_IMPACT_DMG)
				return;
		}

		if (damage)
		{
			pm->gent->painDebounceTime = level.time + 200; // no normal pain sound
			G_Damage(pm->gent, nullptr, player, nullptr, nullptr, damage, dflags, MOD_FALLING);
		}
	}
}

static float PM_CrashLandDelta(vec3_t prev_vel)
{
	if (pm->waterlevel == 3)
	{
		return 0;
	}
	float delta = fabs(prev_vel[2]) / 10; //VectorLength( prev_vel )

	// reduce falling damage if there is standing water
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

static int PM_GetLandingAnim()
{
	int anim = pm->ps->legsAnim;

	//special cases:
	if (anim == BOTH_FLIP_ATTACK7
		|| anim == BOTH_FLIP_HOLD7)
	{
		return BOTH_FLIP_LAND;
	}
	if (anim == BOTH_FLIP_LAND)
	{
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		return BOTH_LAND1;
	}
	if (PM_InAirKickingAnim(anim))
	{
		switch (anim)
		{
		case BOTH_FLYING_KICK:
		case BOTH_FLYING_KICK_GALEN:
		case BOTH_FORCELEAP2_T__B__PAL:
		case BOTH_KICK_F_MD:
		case BOTH_KICK_F_MD_GALEN:
		case BOTH_SWEEP_KICK:
		case BOTH_SWEEP_KICK_GALEN:
		case BOTH_A7_SLAP_R_GALEN:
		case BOTH_A7_SLAP_L_GALEN:
		case BOTH_A1_SPECIAL_YODA:
		case BOTH_A2_SPECIAL_ANI:
		case BOTH_A6_SABERPROTECT_GRIEV:
		case BOTH_GRAPPLE_FIRE:
		case BOTH_A7_KICK_F_AIR2:
		case BOTH_A7_KICK_F_AIR:
			return BOTH_FORCELAND1;
		case BOTH_A7_KICK_B_AIR:
			return BOTH_FORCELANDBACK1;
		case BOTH_A7_KICK_R_AIR:
			return BOTH_FORCELANDRIGHT1;
		case BOTH_A7_KICK_L_AIR:
			return BOTH_FORCELANDLEFT1;
		default:;
		}
	}

	if (PM_SpinningAnim(anim) || PM_SaberInSpecialAttack(anim))
	{
		return -1;
	}
	switch (anim)
	{
	case BOTH_FORCEJUMPLEFT1:
	case BOTH_FORCEINAIRLEFT1:
		anim = BOTH_FORCELANDLEFT1;
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		break;
	case BOTH_FORCEJUMPRIGHT1:
	case BOTH_FORCEINAIRRIGHT1:
		anim = BOTH_FORCELANDRIGHT1;
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		break;
	case BOTH_FORCEJUMP1_VADER:
	case BOTH_FORCEJUMP1_PAL:
	case BOTH_GRAPPLE_PULL:
	case BOTH_FORCEJUMP1:
	case BOTH_FORCEJUMP2:
	case BOTH_FORCEINAIR1:
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		anim = BOTH_FORCELAND1;
		break;
	case BOTH_FORCEJUMPBACK1:
	case BOTH_FORCEINAIRBACK1:
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		anim = BOTH_FORCELANDBACK1;
		break;
	case BOTH_INAIRLEFT1_GALEN:
	case BOTH_INAIRLEFT1_MD9:
	case BOTH_JUMPLEFT1:
	case BOTH_INAIRLEFT1:
		anim = BOTH_LANDLEFT1;
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		break;
	case BOTH_INAIRRIGHT1_GALEN:
	case BOTH_INAIRRIGHT1_MD9:
	case BOTH_JUMPRIGHT1:
	case BOTH_INAIRRIGHT1:
		anim = BOTH_LANDRIGHT1;
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		break;
	case BOTH_JUMP1_ANI:
	case BOTH_JUMP1_YODA:
	case BOTH_JUMP1_VADER:
	case BOTH_JUMP1_GALEN:
	case BOTH_JUMP1_MAUL:
	case BOTH_INAIR1_ANI:
	case BOTH_INAIR1_GALEN:
	case BOTH_JUMP2_MD9:
	case BOTH_JUMP1:
	case BOTH_JUMP2:
	case BOTH_INAIR1:
		anim = BOTH_LAND1;
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		break;
	case BOTH_INAIRBACK1_MD9:
	case BOTH_JUMPBACK1:
	case BOTH_INAIRBACK1:
		anim = BOTH_LANDBACK1;
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		break;
	case BOTH_FLYING_KICK:
	case BOTH_FLYING_KICK_GALEN:
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_KICK_F_MD:
	case BOTH_KICK_F_MD_GALEN:
	case BOTH_SWEEP_KICK:
	case BOTH_SWEEP_KICK_GALEN:
	case BOTH_A7_SLAP_R_GALEN:
	case BOTH_A7_SLAP_L_GALEN:
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_ARIAL_LEFT_MD9:
	case BOTH_ARIAL_RIGHT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_STABDOWN_STAFF_MD9:
	case BOTH_A7_SLAP_R_MD9:
	case BOTH_A7_SLAP_L_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_A7_KICK_B3_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_STABDOWN_BACKHAND_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_A7_KICK_F:
	case BOTH_A7_KICK_F2:
	case BOTH_A7_KICK_B:
	case BOTH_A7_KICK_B2:
	case BOTH_A7_KICK_B3:
	case BOTH_A7_KICK_R:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_KICK_L:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
	case BOTH_A7_KICK_F_AIR:
	case BOTH_A7_KICK_F_AIR2:
	case BOTH_A7_KICK_B_AIR:
	case BOTH_A7_KICK_R_AIR:
	case BOTH_A7_KICK_L_AIR:
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
		anim = -1;
		break;
	case BOTH_FORCELONGLEAP_START:
	case BOTH_FORCELONGLEAP_ATTACK:
		return BOTH_FORCELONGLEAP_LAND;
	case BOTH_FORCEJUMPDASH_START:
	case BOTH_FORCEJUMPDASH_ATTACK:
		return BOTH_FORCEJUMPDASH_LAND;
	case BOTH_WALL_RUN_LEFT: //#
	case BOTH_WALL_RUN_RIGHT: //#
		if (pm->ps->legsAnimTimer > 500)
		{
			//only land at end of anim
			return -1;
		}
		//NOTE: falls through on purpose!
		[[fallthrough]];
	default:
		if (pm->ps->pm_flags & PMF_BACKWARDS_JUMP)
		{
			anim = BOTH_LANDBACK1;
		}
		else
		{
			anim = BOTH_LAND1;
		}
		if (!g_allowBunnyhopping->integer)
		{
			//stick landings some
			pm->ps->velocity[0] *= 0.5f;
			pm->ps->velocity[1] *= 0.5f;
		}
		break;
	}
	return anim;
}

void G_StartRoll(gentity_t* ent, const int anim)
{
	NPC_SetAnim(ent, SETANIM_BOTH, anim,
		SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
	ent->client->ps.weaponTime = ent->client->ps.torsoAnimTimer - 200;
	//just to make sure it's cleared when roll is done
	G_AddEvent(ent, EV_ROLL, 0);
	ent->client->ps.saberMove = LS_NONE;
}

static qboolean PM_TryRoll()
{
	constexpr float roll_dist = 192; //was 64;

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
			return qfalse;
		}
	}

	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && !BG_AllowThirdPersonSpecialMove(pm->ps))
	{
		//player can't do this in 1st person
		return qfalse;
	}
	if (!pm->gent)
	{
		return qfalse;
	}

	if (PM_InRoll(pm->ps))
	{
		return qfalse;
	}

	if (pm->gent->client->NPC_class == CLASS_VADER || pm->gent->client->NPC_class == CLASS_DESANN)
	{
		//no anim
		PM_SaberLungeAttackMove(qtrue);
	}

	if (pm->ps->saber[0].saberFlags & SFL_NO_ROLLS)
	{
		return qfalse;
	}
	if (pm->ps->dualSabers
		&& pm->ps->saber[1].saberFlags & SFL_NO_ROLLS)
	{
		return qfalse;
	}

	vec3_t fwd = {}, right = {}, traceto = {};
	const vec3_t fwdAngles = { 0, pm->ps->viewangles[YAW], 0 };
	const vec3_t maxs = { pm->maxs[0], pm->maxs[1], static_cast<float>(pm->gent->client->crouchheight) };
	const vec3_t mins = { pm->mins[0], pm->mins[1], pm->mins[2] + STEPSIZE };
	trace_t trace;
	int anim = -1;

	AngleVectors(fwdAngles, fwd, right, nullptr);

	gentity_t* npc = &g_entities[pm->ps->clientNum];

	if (npc->npc_roll_start)
	{
		if (npc->npc_roll_direction == EVASION_ROLL_DIR_BACK)
		{
			// backward roll
			anim = BOTH_ROLL_B;
			VectorMA(pm->ps->origin, -roll_dist, fwd, traceto);
		}
		else if (npc->npc_roll_direction == EVASION_ROLL_DIR_RIGHT)
		{
			//right
			anim = BOTH_ROLL_R;
			VectorMA(pm->ps->origin, roll_dist, right, traceto);
		}
		else if (npc->npc_roll_direction == EVASION_ROLL_DIR_LEFT)
		{
			//left
			anim = BOTH_ROLL_L;
			VectorMA(pm->ps->origin, -roll_dist, right, traceto);
		}
		// No matter what, re-initialize the roll flag, so we dont end up with npcs rolling all around the map :)
		npc->npc_roll_start = qfalse;
	}
	else if (pm->cmd.forwardmove)
	{
		if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
		{
			anim = BOTH_ROLL_B;
			VectorMA(pm->ps->origin, -roll_dist, fwd, traceto);
		}
		else
		{
			if (pm->ps->weapon == WP_SABER)
			{
				anim = BOTH_ROLL_F;
				VectorMA(pm->ps->origin, roll_dist, fwd, traceto);
			}
			else if (pm->ps->weapon == WP_MELEE)
			{
				anim = BOTH_ROLL_F2;
				VectorMA(pm->ps->origin, roll_dist, fwd, traceto);
			}
			else
			{
				//GUNNERS WILL DO THIS
				anim = BOTH_ROLL_F1;
				VectorMA(pm->ps->origin, roll_dist, fwd, traceto);
			}
		}
	}
	else if (pm->cmd.rightmove > 0)
	{
		anim = BOTH_ROLL_R;
		VectorMA(pm->ps->origin, roll_dist, right, traceto);
	}
	else if (pm->cmd.rightmove < 0)
	{
		anim = BOTH_ROLL_L;
		VectorMA(pm->ps->origin, -roll_dist, right, traceto);
	}
	else
	{
		//???
	}

	if (anim != -1)
	{
		qboolean roll = qfalse;
		int clipmask = CONTENTS_SOLID;
		if (pm->ps->clientNum)
		{
			clipmask |= CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
		}
		else
		{
			if (pm->gent && pm->gent->enemy && pm->gent->enemy->health > 0)
			{
				//player can always roll in combat
				roll = qtrue;
			}
			else
			{
				clipmask |= CONTENTS_PLAYERCLIP;
			}
		}
		if (!roll)
		{
			pm->trace(&trace, pm->ps->origin, mins, maxs, traceto, pm->ps->clientNum, clipmask,
				static_cast<EG2_Collision>(0), 0);
			if (trace.fraction >= 1.0f)
			{
				//okay, clear, check for a bottomless drop
				vec3_t top = {};
				VectorCopy(traceto, top);
				traceto[2] -= 256;
				pm->trace(&trace, top, mins, maxs, traceto, pm->ps->clientNum, CONTENTS_SOLID,
					static_cast<EG2_Collision>(0), 0);
				if (trace.fraction < 1.0f)
				{
					//not a bottomless drop
					roll = qtrue;
				}
			}
			else
			{
				//hit an architectural obstruction
				if (pm->ps->clientNum)
				{
					//NPCs don't care about rolling into walls, just off ledges
					if (!(trace.contents & CONTENTS_BOTCLIP))
					{
						roll = qtrue;
					}
				}
				else if (G_EntIsDoor(trace.entityNum))
				{
					//okay to roll into a door
					if (G_EntIsUnlockedDoor(trace.entityNum))
					{
						//if it's an auto-door
						roll = qtrue;
					}
				}
				else
				{
					//check other conditions
					const gentity_t* traceEnt = &g_entities[trace.entityNum];
					if (traceEnt && traceEnt->svFlags & SVF_GLASS_BRUSH)
					{
						//okay to roll through glass
						roll = qtrue;
					}
				}
			}
		}
		if (roll)
		{
			G_StartRoll(pm->gent, anim);
			return qtrue;
		}
	}
	return qfalse;
}

extern void CG_LandingEffect(vec3_t origin, vec3_t normal, int material);

static void PM_CrashLandEffect()
{
	if (pm->waterlevel)
	{
		return;
	}
	const float delta = fabs(pml.previous_velocity[2]) / 10; //VectorLength( pml.previous_velocity );?
	if (delta >= 30)
	{
		vec3_t bottom = { pm->ps->origin[0], pm->ps->origin[1], pm->ps->origin[2] + pm->mins[2] + 1 };
		CG_LandingEffect(bottom, pml.groundTrace.plane.normal, pml.groundTrace.surfaceFlags & MATERIAL_MASK);
	}
}

/*
=================
PM_CrashLand

Check for hard landings that generate sound events
=================
*/
// Landing within this many units under a jump's start height is landing at the same height (PM_CrashLand)
constexpr float MD_JUMP_SAME_HEIGHT = 1.0f;
qboolean PM_LandingAnim(int anim);

extern cvar_t* g_landKeepSpeed;

static void PM_CrashLand()
{
	float delta = 0;
	qboolean force_landing = qfalse;

	if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE)
	{
		if (pm->gent->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
		{
			const float dot = DotProduct(pm->ps->velocity, pml.groundTrace.plane.normal);
			//Com_Printf("%i:crashland %4.2f\n", c_pmove, pm->ps->velocity[2]);
			if (dot < -100.0f)
			{
				//NOTE: never hits this anyway
				if (pm->gent->m_pVehicle->m_pVehicleInfo->iImpactFX)
				{
					//make sparks
					if (!Q_irand(0, 3))
					{
						//FIXME: debounce
						G_PlayEffect(pm->gent->m_pVehicle->m_pVehicleInfo->iImpactFX, pm->ps->origin,
							pml.groundTrace.plane.normal);
					}
				}
				const int damage = floor(fabs(dot + 100) / 10.0f);
				if (damage >= 0)
				{
					G_Damage(pm->gent, nullptr, nullptr, nullptr, nullptr, damage, 0, MOD_FALLING);
				}
			}
		}
		return;
	}

	if (pm->ps->pm_flags & PMF_TRIGGER_PUSHED)
	{
		delta = 21; //?
		force_landing = qtrue;
	}
	else
	{
		if (pm->gent && pm->gent->NPC && pm->gent->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
		{
			//have to do death on impact if we are falling to our death, FIXME: should we avoid any additional damage this func?
			PM_CrashLandDamage(1000);
		}
		else if (pm->gent
			&& pm->gent->client
			&& (pm->gent->client->NPC_class == CLASS_BOBAFETT || pm->gent->client->NPC_class == CLASS_MANDO || pm->gent
				->client->NPC_class == CLASS_ROCKETTROOPER))
		{
			if (JET_Flying(pm->gent))
			{
				if (pm->gent->client->NPC_class == CLASS_BOBAFETT || pm->gent->client->NPC_class == CLASS_MANDO
					|| pm->gent->client->NPC_class == CLASS_ROCKETTROOPER && pm->gent->NPC && pm->gent->NPC->rank <
					RANK_LT)
				{
					jet_fly_stop(pm->gent);
				}
				else
				{
					pm->ps->velocity[2] += Q_flrand(100, 200);
				}
				PM_AddEvent(EV_FALL_SHORT);
			}
			if (pm->ps->forceJumpZStart)
			{
				//we were force-jumping
				force_landing = qtrue;
			}
			delta = 1;
		}
		else if (pm->ps->jumpZStart && (pm->ps->forcePowerLevel[FP_LEVITATION] >= FORCE_LEVEL_1 || (pm->ps->clientNum <
			MAX_CLIENTS || PM_ControlledByPlayer())))
		{
			//we were force-jumping
			// (back on the ground the jump began on, origin[2] comes out a hair under or over the start height by float
			// chance: with a bare >= the landing animation after such a jump was a coin toss - MD_JUMP_SAME_HEIGHT)
			if (pm->ps->origin[2] >= pm->ps->jumpZStart - MD_JUMP_SAME_HEIGHT)
			{
				//we landed at same height or higher than we landed
				if (pm->ps->forceJumpZStart)
				{
					//we were force-jumping
					force_landing = qtrue;
				}
				delta = 0;
			}
			else
			{
				//take off some of it, at least
				delta = pm->ps->jumpZStart - pm->ps->origin[2];
				float drop_allow = forceJumpHeight[pm->ps->forcePowerLevel[FP_LEVITATION]];
				if (drop_allow < 128)
				{
					//always allow a drop from 128, at least
					drop_allow = 128;
				}
				if (delta > forceJumpHeight[FORCE_LEVEL_1])
				{
					//will have to use force jump ability to absorb some of it
					force_landing = qtrue; //absorbed some - just to force the correct animation to play below
				}
				delta = (delta - drop_allow) / 2;
			}
			if (delta < 1)
			{
				delta = 1;
			}
		}

		if (!delta)
		{
			delta = PM_CrashLandDelta(pml.previous_velocity);
		}
	}

	// A force jump that comes down while its jump clip is still held lands in its landing animation, whatever the
	// drop: the clip is held for its whole length (a style's own can be 1.75 s), and without a landing nothing ended
	// it - the character stood (or slid on, running) in the jump's pose until the timer ran out.
	if (!force_landing && pm->ps->forceJumpZStart && pm->ps->legsAnimTimer > 0
		&& PM_ForceJumpingAnim(pm->ps->legsAnim) && !PM_LandingAnim(pm->ps->legsAnim))
	{
		force_landing = qtrue;
		if (delta < 1)
		{
			delta = 1;
		}
	}

	PM_CrashLandEffect();

	if (pm->ps->pm_flags & PMF_DUCKED && level.time - pm->ps->lastOnGround > 500
		&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_START && pm->ps->legsAnim != BOTH_FORCELONGLEAP_ATTACK // the leap lands in its slide
		&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_START && pm->ps->legsAnim != BOTH_FORCEJUMPDASH_ATTACK) // so does the jump dash
	{
		//must be crouched and have been inthe air for half a second minimum
		if (!PM_InOnGroundAnim(pm->ps) && !PM_InKnockDown(pm->ps))
		{
			//roll!
			if (PM_TryRoll())
			{
				//absorb some impact
				delta *= 0.5f;
			}
		}
	}

	// If he just entered the water (from a fall presumably), absorb some of the impact.
	if (pm->waterlevel >= 2)
	{
		delta *= 0.4f;
	}

	if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START || pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
		|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK)
	{// the long leap / jump dash pose always lands in its landing anim and slide, however short the drop
		// (the air dash holds the height, so its drop is often too short for a landing anim)
		force_landing = qtrue;
		if (delta < 1)
		{
			delta = 1;
		}
	}

	if (delta < 1)
	{
		AddSoundEvent(pm->gent, pm->ps->origin, 32, AEL_MINOR, qfalse, qtrue);
		return;
	}

	qboolean dead_fall_sound = qfalse;
	if (!PM_InDeathAnim())
	{
		if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START || pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
			|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK)
		{// the long leap / jump dash pose always lands in its landing anim and slide (as MP), crouched or not
			const int land_anim = pm->ps->legsAnim == BOTH_FORCEJUMPDASH_START || pm->ps->legsAnim == BOTH_FORCEJUMPDASH_ATTACK
				? BOTH_FORCEJUMPDASH_LAND : BOTH_FORCELONGLEAP_LAND;
			if (pm->gent)
			{
				G_SoundOnEnt(pm->gent, CHAN_AUTO, "sound/player/sand_land.mp3");
			}
			PM_SetAnim(pm, SETANIM_BOTH, land_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
			// Only blend over 100ms
		}
		else if (PM_InAirKickingAnim(pm->ps->legsAnim)
			&& pm->ps->torsoAnim == pm->ps->legsAnim)
		{
			const int anim = PM_GetLandingAnim();
			if (anim != -1)
			{
				//interrupting a kick clears everything
				PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
				// Only blend over 100ms
				pm->ps->saberMove = LS_READY;
				pm->ps->weaponTime = 0;
				if (!g_allowBunnyhopping->integer)
				{
					//stick landings some
					pm->ps->velocity[0] *= 0.5f;
					pm->ps->velocity[1] *= 0.5f;
				}
			}
		}
		else if (pm->gent
			&& pm->gent->client
			&& pm->gent->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			//rockettroopers are simpler
			const int anim = PM_GetLandingAnim();
			if (anim != -1)
			{
				if (pm->gent->NPC
					&& pm->gent->NPC->rank < RANK_LT)
				{
					//special case: ground-based rocket troopers *always* play land anim on whole body
					PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
					// Only blend over 100ms
				}
				else
				{
					PM_SetAnim(pm, SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
					// Only blend over 100ms
				}
			}
		}
		else if (pm->cmd.upmove >= 0 && !PM_InKnockDown(pm->ps) && !PM_InRoll(pm->ps))
		{
			//not crouching
			if (delta > 10
				|| pm->ps->pm_flags & PMF_BACKWARDS_JUMP
				|| pm->ps->forcePowersActive & 1 << FP_LEVITATION
				|| force_landing) //EV_FALL_SHORT or jumping back or force-land
			{
				// decide which landing animation to use
				if (pm->gent
					&& pm->gent->client
					&& (pm->gent->client->NPC_class == CLASS_RANCOR || pm->gent->client->NPC_class == CLASS_WAMPA))
				{
				}
				else
				{
					const int anim = PM_GetLandingAnim();
					if (anim != -1)
					{
						if (PM_FlippingAnim(pm->ps->torsoAnim)
							|| PM_SpinningAnim(pm->ps->torsoAnim)
							|| pm->ps->torsoAnim == BOTH_FLIP_LAND)
						{
							//interrupt these if we're going to play a land
							pm->ps->torsoAnimTimer = 0;
						}
						if (anim == BOTH_FORCELONGLEAP_LAND || anim == BOTH_FORCEJUMPDASH_LAND)
						{
							if (pm->gent)
							{
								G_SoundOnEnt(pm->gent, CHAN_AUTO, "sound/player/sand_land.mp3");
							}
							PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
							// Only blend over 100ms
						}
						else if (anim == BOTH_FLIP_LAND
							|| pm->ps->torsoAnim == BOTH_FLIP_LAND)
						{
							PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
							// Only blend over 100ms
						}
						else if (PM_InAirKickingAnim(pm->ps->legsAnim)
							&& pm->ps->torsoAnim == pm->ps->legsAnim)
						{
							//interrupting a kick clears everything
							PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
							// Only blend over 100ms
							pm->ps->saberMove = LS_READY;
							pm->ps->weaponTime = 0;
						}
						else if (PM_ForceJumpingAnim(pm->ps->legsAnim)
							&& pm->ps->torsoAnim == pm->ps->legsAnim)
						{
							//special case: if land during one of these, set the torso, too, if it's not doing something else
							PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
							// Only blend over 100ms
						}
						else
						{
							PM_SetAnim(pm, SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
							// Only blend over 100ms
						}
					}
				}
			}
		}
	}
	else
	{
		pm->ps->gravity = 1.0;
		if (pm->gent)
		{
			if (!(pml.groundTrace.surfaceFlags & SURF_NODAMAGE) &&
				//				(!(pml.groundTrace.contents & CONTENTS_NODROP)) &&
				!(pm->pointcontents(pm->ps->origin, pm->ps->clientNum) & CONTENTS_NODROP))
			{
				// a body that was not coming down has not fallen: no fall sound. Walking into a dead body
				// (G_CorpseTouchPush, g_main.cpp) lifts it by 60 and takes it off the ground; the ground trace puts
				// it back on in the same frame (it lets go only from 100 up), and that counted as a landing here:
				// a thud every 100 ms while somebody walked over a body that never moved
				const qboolean fell = pml.previous_velocity[2] < 0.0f ? qtrue : qfalse;

				if (pm->waterlevel < 2)
				{
					//don't play fallsplat when impact in the water
					dead_fall_sound = qtrue;
					if (!(pm->ps->eFlags & EF_NODRAW) && fell)
					{
						//no sound if no draw
						if (delta >= 75)
						{
							G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/player/fallsplat.wav");
						}
						else
						{
							G_SoundOnEnt(pm->gent, CHAN_BODY, va("sound/player/bodyfall_human%d.wav", Q_irand(1, 3)));
						}
					}
				}
				else if (fell)
				{
					G_SoundOnEnt(pm->gent, CHAN_BODY, va("sound/player/bodyfall_water%d.wav", Q_irand(1, 3)));
				}
				if (gi.VoiceVolume[pm->ps->clientNum]
					&& pm->gent->NPC && pm->gent->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
				{
					//I was talking, so cut it off... with a jump sound?
					if (!(pm->ps->eFlags & EF_NODRAW))
					{
						//no sound if no draw
						G_SoundOnEnt(pm->gent, CHAN_VOICE_ATTEN, "*pain100.wav");
					}
				}
			}
		}
		if (pm->ps->legsAnim == BOTH_FALLDEATH1 || pm->ps->legsAnim == BOTH_FALLDEATH1INAIR)
		{
			//FIXME: add a little bounce?
			//FIXME: cut voice channel?
			const int old_pm_type = pm->ps->pm_type;
			pm->ps->pm_type = PM_NORMAL;
			//Hack because for some reason PM_SetAnim just returns if you're dead...???
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_FALLDEATH1LAND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->pm_type = old_pm_type;
			AddSoundEvent(pm->gent, pm->ps->origin, 256, AEL_SUSPICIOUS, qfalse, qtrue);
			return;
		}
	}

	// create a local entity event to play the sound

	if (pm->gent && pm->gent->client && pm->gent->client->respawnTime >= level.time - 500)
	{
		//just spawned in, don't make a noise
		return;
	}

	if (delta >= 75)
	{
		if (!dead_fall_sound)
		{
			if (!(pm->ps->eFlags & EF_NODRAW))
			{
				//no sound if no draw
				PM_AddEvent(EV_FALL_FAR);
			}
		}
		if (!(pml.groundTrace.surfaceFlags & SURF_NODAMAGE))
		{
			PM_CrashLandDamage(delta);
		}
		if (pm->gent)
		{
			if (pm->gent->s.number == 0)
			{
				vec3_t bottom = {};

				VectorCopy(pm->ps->origin, bottom);
				bottom[2] += pm->mins[2];
				//	if ( pm->gent->client && pm->gent->client->playerTeam != TEAM_DISGUISE )
				{
					AddSoundEvent(pm->gent, bottom, 256, AEL_SUSPICIOUS, qfalse, qtrue);
				}
			}
			else if (pm->ps->stats[STAT_HEALTH] <= 0 && pm->gent && pm->gent->enemy)
			{
				AddSoundEvent(pm->gent->enemy, pm->ps->origin, 256, AEL_DISCOVERED, qfalse, qtrue);
			}
		}
	}
	else if (delta >= 50)
	{
		// this is a pain grunt, so don't play it if dead
		if (pm->ps->stats[STAT_HEALTH] > 0)
		{
			if (!dead_fall_sound)
			{
				if (!(pm->ps->eFlags & EF_NODRAW))
				{
					//no sound if no draw
					PM_AddEvent(EV_FALL_MEDIUM); //damage is dealt in g_active, ClientEvents
				}
			}
			if (pm->gent)
			{
				if (!(pml.groundTrace.surfaceFlags & SURF_NODAMAGE))
				{
					PM_CrashLandDamage(delta);
				}
				if (pm->gent->s.number == 0)
				{
					vec3_t bottom = {};

					VectorCopy(pm->ps->origin, bottom);
					bottom[2] += pm->mins[2];
					//	if ( pm->gent->client && pm->gent->client->playerTeam != TEAM_DISGUISE )
					{
						AddSoundEvent(pm->gent, bottom, 256, AEL_MINOR, qfalse, qtrue);
					}
				}
			}
		}
	}
	else if (delta >= 30)
	{
		if (!dead_fall_sound)
		{
			if (!(pm->ps->eFlags & EF_NODRAW))
			{
				//no sound if no draw
				PM_AddEvent(EV_FALL_SHORT);
			}
		}
		if (pm->gent)
		{
			if (pm->gent->s.number == 0)
			{
				vec3_t bottom = {};

				VectorCopy(pm->ps->origin, bottom);
				bottom[2] += pm->mins[2];
				//		if ( pm->gent->client && pm->gent->client->playerTeam != TEAM_DISGUISE )
				{
					AddSoundEvent(pm->gent, bottom, 128, AEL_MINOR, qfalse, qtrue);
				}
			}
			else
			{
				if (!(pml.groundTrace.surfaceFlags & SURF_NODAMAGE))
				{
					PM_CrashLandDamage(delta);
				}
			}
		}
	}
	else
	{
		if (!dead_fall_sound)
		{
			if (!(pm->ps->pm_flags & PMF_DUCKED) || !Q_irand(0, 3))
			{
				//only 25% chance of making landing alert when ducked
				AddSoundEvent(pm->gent, pm->ps->origin, 32, AEL_MINOR, qfalse, qtrue);
			}
			if (!(pm->ps->eFlags & EF_NODRAW))
			{
				//no sound if no draw
				if (force_landing)
				{
					//we were force-jumping
					PM_AddEvent(EV_FALL_SHORT);
				}
				else
				{
					PM_AddEvent(PM_FootstepForSurface());
				}
			}
		}
	}

	if (PM_InForceFall())
	{
		return;
	}

	if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND || pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND2
		|| pm->ps->legsAnim == BOTH_FORCEJUMPDASH_LAND)
	{// the force long leap (and the jump dash) lands sliding (PM_Friction: reduced friction, dust): keep the speed
		pm->ps->bobCycle = 0;
		if (pm->gent && pm->gent->client)
		{
			pm->gent->forcePushTime = 0;
		}
		return;
	}

	// MovieDuels (Bug 73, DH 2026-12-02): every landing ended here in a dead stop - also the "landing" after one step
	// of a staircase (a step of 8 units is delta 1.3). Down a flight of stairs he stopped and started again at every
	// landing (126 -> 0, then +15 a move; running 250 -> 0 at the bottom) and walked a fifth slower than on the flat.
	// A landing after walking or running off an edge - no jump of any kind before it - that is too small for a landing
	// animation now keeps the speed over the ground. Only the fall is taken out: left in, PM_WalkMove would turn it
	// into speed forward ("don't decrease velocity when going up or down a slope").
	if (g_landKeepSpeed && g_landKeepSpeed->integer
		&& !force_landing && delta <= 10.0f
		&& !(pm->ps->pm_flags & (PMF_JUMPING | PMF_BACKWARDS_JUMP | PMF_SLOW_MO_FALL | PMF_TRIGGER_PUSHED | PMF_TIME_KNOCKBACK | PMF_DUCKED
			| PMF_DOUBLE_JUMPED | PMF_AIR_DASHED))
		&& !pm->ps->forceJumpZStart // (jumpZStart says nothing: PM_GroundTraceMissed sets it whenever he leaves the ground)
		&& !(pm->ps->forcePowersActive & 1 << FP_LEVITATION)
		&& pm->ps->pm_type == PM_NORMAL && pm->ps->stats[STAT_HEALTH] > 0
		&& (pm->cmd.forwardmove || pm->cmd.rightmove)
		&& !PM_InKnockDown(pm->ps) && !PM_InRoll(pm->ps) && !PM_InDeathAnim())
	{
		pm->ps->velocity[2] = 0.0f;
	}
	else
	{
		VectorClear(pm->ps->velocity);
	}

	// start footstep cycle over
	pm->ps->bobCycle = 0;
	if (pm->gent && pm->gent->client)
	{
		//stop the force push effect when you land
		pm->gent->forcePushTime = 0;
	}
}

/*
=============
PM_CorrectAllSolid
=============
*/
static void PM_CorrectAllSolid()
{
	if (pm->debugLevel)
	{
		Com_Printf("%i:allsolid\n", c_pmove); //NOTENOTE: If this ever happens, I'd really like to see this print!
	}

	pm->ps->groundEntityNum = ENTITYNUM_NONE;
	pml.groundPlane = qfalse;
	pml.walking = qfalse;
}

qboolean FlyingCreature(const gentity_t* ent)
{
	if (ent->client->ps.gravity <= 0 && ent->svFlags & SVF_CUSTOM_GRAVITY)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean PM_RocketeersAvoidDangerousFalls()
{
	if (pm->gent->NPC
		&& pm->gent->client
		&& (pm->gent->client->NPC_class == CLASS_BOBAFETT ||
			pm->gent->client->NPC_class == CLASS_MANDO || pm->gent->client->NPC_class == CLASS_ROCKETTROOPER))
	{
		//fixme:  fall through if jetpack broken?
		if (JET_Flying(pm->gent))
		{
			if (pm->gent->client->NPC_class == CLASS_BOBAFETT || pm->gent->client->NPC_class == CLASS_MANDO)
			{
				pm->gent->client->jetPackTime = level.time + 2000;
			}
			else
			{
				pm->gent->client->jetPackTime = Q3_INFINITE;
			}
		}
		else
		{
			TIMER_Set(pm->gent, "jetRecharge", 0);
			JET_FlyStart(pm->gent);
		}
		return qtrue;
	}
	return qfalse;
}

static void PM_FallToDeath()
{
	if (!pm->gent)
	{
		return;
	}

	if (PM_RocketeersAvoidDangerousFalls())
	{
		return;
	}

	// If this is a vehicle, more precisely an animal...
	if (pm->gent->client->NPC_class == CLASS_VEHICLE && pm->gent->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
	{
		Vehicle_t* p_veh = pm->gent->m_pVehicle;
		p_veh->m_pVehicleInfo->EjectAll(p_veh);
	}
	else
	{
		if (PM_HasAnimation(pm->gent, BOTH_FALLDEATH1))
		{
			PM_SetAnim(pm, SETANIM_LEGS, BOTH_FALLDEATH1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
			PM_SetAnim(pm, SETANIM_LEGS, BOTH_DEATH1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		G_SoundOnEnt(pm->gent, CHAN_VOICE, "*falling1.wav"); //CHAN_VOICE_ATTEN
	}

	if (pm->gent->NPC)
	{
		pm->gent->NPC->aiFlags |= NPCAI_DIE_ON_IMPACT;
		pm->gent->NPC->nextBStateThink = Q3_INFINITE;
	}
	pm->ps->friction = 1;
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

static void PM_SetSpeederAnglesModern(Vehicle_t* p_veh, vec3_t normal)
{
	const float dt = pml.frametime;
	const float roll_limit = p_veh->m_pVehicleInfo->rollLimit > 0.0f ? p_veh->m_pVehicleInfo->rollLimit : 0.0f;
	const float pitch_limit = p_veh->m_pVehicleInfo->pitchLimit;
	vec3_t v_angles = {};
	if (dt <= 0.0f)
	{
		return;
	}
	if (normal)
	{
		pitch_roll_for_slope(pm->gent, normal, v_angles);
	}
	if (pitch_limit >= 0.0f)
	{
		v_angles[PITCH] = Com_Clamp(-pitch_limit, pitch_limit, v_angles[PITCH]);
	}
	p_veh->m_vOrientation[PITCH] = BG_VehApproachAngle(p_veh->m_vOrientation[PITCH], v_angles[PITCH],
		SPEEDER_MODERN_PITCH_RATE, SPEEDER_MODERN_LEVEL_GAIN, dt);
	if (roll_limit > 0.0f)
	{
		const float speed_max = p_veh->m_pVehicleInfo->speedMax > 1.0f ? p_veh->m_pVehicleInfo->speedMax : 1.0f;
		const float bank_scale = Com_Clamp(0.0f, 1.0f, fabsf(pm->ps->speed) / (SPEEDER_MODERN_BANK_SPEED * speed_max));
		float roll_target = v_angles[ROLL]
			- BG_SpeederModernTurnFrac(p_veh, pm->ps->speed) * bank_scale * roll_limit * SPEEDER_MODERN_TURN_BANK
			+ p_veh->m_ucmd.rightmove / 127.0f * roll_limit * SPEEDER_MODERN_STRAFE_BANK;
		roll_target = Com_Clamp(-roll_limit, roll_limit, roll_target);
		p_veh->m_vOrientation[ROLL] = BG_VehApproachAngle(p_veh->m_vOrientation[ROLL], roll_target,
			SPEEDER_MODERN_ROLL_RATE, SPEEDER_MODERN_LEVEL_GAIN, dt);
	}
}

static void PM_SetVehicleAngles(vec3_t normal)
{
	if (!pm->gent->client || pm->gent->client->NPC_class != CLASS_VEHICLE)
		return;

	Vehicle_t* p_veh = pm->gent->m_pVehicle;
	if (pm->waterlevel <= 0 && !(p_veh->m_ulFlags & (VEH_SPINNING | VEH_OUTOFCONTROL)) && BG_SpeederModern(p_veh))
	{
		PM_SetSpeederAnglesModern(p_veh, normal);
		return;
	}

	//float	curVehicleBankingSpeed;
	const float vehicle_banking_speed = p_veh->m_pVehicleInfo->bankingSpeed; //0.25f
	vec3_t v_angles = {};

	if (vehicle_banking_speed <= 0
		|| p_veh->m_pVehicleInfo->pitchLimit <= 0 && p_veh->m_pVehicleInfo->rollLimit <= 0)
	{
		//don't bother, this vehicle doesn't bank
		return;
	}

	VectorClear(v_angles);

	if (pm->waterlevel > 0 || normal && pml.groundTrace.contents & (CONTENTS_WATER | CONTENTS_SLIME |
		CONTENTS_LAVA))
	{
		//in water
		//	vAngles[PITCH] += (pm->ps->viewangles[PITCH]-vAngles[PITCH])*0.75f + (pitchBias*0.5);
	}
	else if (normal)
	{
		//have a valid surface below me
		pitch_roll_for_slope(pm->gent, normal, v_angles);
		const float delta_pitch = v_angles[PITCH] - p_veh->m_vOrientation[PITCH];
		if (delta_pitch < -10.0f)
		{
			v_angles[PITCH] = p_veh->m_vOrientation[PITCH] - 10.0f;
		}
		else if (delta_pitch > 10.0f)
		{
			v_angles[PITCH] = p_veh->m_vOrientation[PITCH] + 10.0f;
		}
	}
	else
	{
		//in air, let pitch match view...?
		//FIXME: take center of gravity into account
		v_angles[PITCH] = p_veh->m_vOrientation[PITCH] - 1;
		if (v_angles[PITCH] < -15)
		{
			v_angles[PITCH] = -15;
		}
	}
	//NOTE: if angles are flat and we're moving through air (not on ground),
	//		then pitch/bank?
	if (p_veh->m_ulFlags & VEH_SPINNING)
	{
		v_angles[ROLL] = p_veh->m_vOrientation[ROLL] - 25;
	}
	else if (p_veh->m_ulFlags & VEH_OUTOFCONTROL)
	{
		//vAngles[ROLL] = p_veh->m_vOrientation[ROLL] + 5;
	}
	else if (p_veh->m_pVehicleInfo->rollLimit > 0)
	{
		//roll when banking
		vec3_t velocity = {};
		VectorCopy(pm->ps->velocity, velocity);
		float speed = VectorNormalize(velocity);
		if (speed > 0.01f)
		{
			vec3_t rt = {}, temp_v_angles = {};

			VectorCopy(p_veh->m_vOrientation, temp_v_angles);
			temp_v_angles[ROLL] = 0;
			AngleVectors(temp_v_angles, nullptr, rt, nullptr);
			//if (fabsf(dotp)>0.5f)
			{
				const float dotp = DotProduct(velocity, rt);
				speed *= dotp;

				// Magic number fun!  Speed is used for banking, so modulate the speed by a sine wave
				//FIXME: this banks too early
				//speed *= sin( (150 + pml.frametime) * 0.003 );
				if (level.time < p_veh->m_iTurboTime)
				{
					speed /= p_veh->m_pVehicleInfo->turboSpeed;
				}
				else
				{
					speed /= p_veh->m_pVehicleInfo->speedMax;
				}
				if (p_veh->m_ulFlags & VEH_SLIDEBREAKING)
				{
					speed *= 3.0f;
				}

				const float side = speed * 75.0f;
				v_angles[ROLL] -= side;
			}
			if (fabsf(v_angles[ROLL]) < 0.001f)
			{
				v_angles[ROLL] = 0.0f;
			}
		}
	}

	//cap
	if (v_angles[PITCH] > p_veh->m_pVehicleInfo->pitchLimit)
	{
		v_angles[PITCH] = p_veh->m_pVehicleInfo->pitchLimit;
	}
	else if (v_angles[PITCH] < -p_veh->m_pVehicleInfo->pitchLimit)
	{
		v_angles[PITCH] = -p_veh->m_pVehicleInfo->pitchLimit;
	}

	if (!(p_veh->m_ulFlags & VEH_SPINNING))
	{
		if (v_angles[ROLL] > p_veh->m_pVehicleInfo->rollLimit)
		{
			v_angles[ROLL] = p_veh->m_pVehicleInfo->rollLimit;
		}
		else if (v_angles[ROLL] < -p_veh->m_pVehicleInfo->rollLimit)
		{
			v_angles[ROLL] = -p_veh->m_pVehicleInfo->rollLimit;
		}
	}

	//do it
	for (int i = 0; i < 3; i++)
	{
		if (i == YAW)
		{
			//yawing done elsewhere
			continue;
		}

		if (i == ROLL && p_veh->m_ulFlags & VEH_STRAFERAM)
		{
			//during strafe ram, roll is done elsewhere
			continue;
		}
		{
			{
				p_veh->m_vOrientation[i] = v_angles[i];
			}
		}
	}
}

void BG_VehicleTurnRateForSpeed(const Vehicle_t* p_veh, const float speed, float* mPitchOverride, float* mYawOverride)
{
	if (p_veh && p_veh->m_pVehicleInfo)
	{
		float speed_frac = 1.0f;
		if (p_veh->m_pVehicleInfo->speedDependantTurning)
		{
			if (p_veh->m_LandTrace.fraction >= 1.0f
				|| p_veh->m_LandTrace.plane.normal[2] < MIN_LANDING_SLOPE)
			{
				speed_frac = speed / (p_veh->m_pVehicleInfo->speedMax * 0.75f);
				if (speed_frac < 0.25f)
				{
					speed_frac = 0.25f;
				}
				else if (speed_frac > 1.0f)
				{
					speed_frac = 1.0f;
				}
			}
		}
		if (p_veh->m_pVehicleInfo->mousePitch)
		{
			*mPitchOverride = p_veh->m_pVehicleInfo->mousePitch * speed_frac;
		}
		if (p_veh->m_pVehicleInfo->mouseYaw)
		{
			*mYawOverride = p_veh->m_pVehicleInfo->mouseYaw * speed_frac;
		}
	}
}

/*
=============
PM_GroundTraceMissed

The ground trace didn't hit a surface, so we are in freefall
=============
*/
static void PM_GroundTraceMissed()
{
	trace_t trace;
	qboolean cliff_fall = qfalse;

	if (Flying != FLY_HOVER)
	{
		if (!(pm->ps->eFlags & EF_FORCE_DRAINED))
		{
			vec3_t point = {};
			//if in a contents_falldeath brush, play the falling death anim and sound?
			if (pm->ps->clientNum != 0 && pm->gent && pm->gent->NPC && pm->gent->client && pm->gent->client->NPC_class
				!= CLASS_SITHLORD
				&& pm->gent->client->NPC_class != CLASS_DESANN && pm->gent->client->NPC_class != CLASS_VADER)
				//desann never falls to his death
			{
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
				{
					if (pm->ps->stats[STAT_HEALTH] > 0
						&& !(pm->gent->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
						&& !(pm->gent->NPC->aiFlags & NPCAI_JUMP) // doing a path jump
						&& !(pm->gent->NPC->scriptFlags & SCF_NO_FALLTODEATH)
						&& pm->gent->NPC->behaviorState != BS_JUMP) //not being scripted to jump
					{
						if (level.time - pm->gent->client->respawnTime > 2000
							//been in the world for at least 2 seconds
							&& (!pm->gent->NPC->timeOfDeath || level.time - pm->gent->NPC->timeOfDeath < 1000) && pm->
							gent->e_ThinkFunc != thinkF_NPC_RemoveBody
							//Have to do this now because timeOfDeath is used by thinkF_NPC_RemoveBody to debounce removal checks
							&& !(pm->gent->client->ps.forcePowersActive & 1 << FP_LEVITATION))
						{
							if (!FlyingCreature(pm->gent)
								&& g_gravity->value > 0)
							{
								if (!(pm->gent->flags & FL_UNDYING)
									&& !(pm->gent->flags & FL_GODMODE))
								{
									if (!(pm->ps->eFlags & EF_FORCE_GRIPPED)
										&& !(pm->ps->eFlags & EF_FORCE_DRAINED)
										&& !(pm->ps->eFlags & EF_FORCE_GRASPED)
										&& !(pm->ps->pm_flags & PMF_TRIGGER_PUSHED))
									{
										if (!pm->ps->forceJumpZStart || pm->ps->forceJumpZStart > pm->ps->origin[2])
										{
											//New method: predict impact, 400 ahead
											vec3_t vel = {};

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

											pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, point,
												pm->ps->clientNum, pm->tracemask, static_cast<EG2_Collision>(0),
												0);

											if (trace.contents & CONTENTS_LAVA
												&& PM_RocketeersAvoidDangerousFalls())
											{
												//got out of it
											}
											else if (!trace.allsolid && !trace.startsolid && pm->ps->origin[2] - trace.
												endpos[2] >= 128) //>=128 so we don't die on steps!
											{
												if (trace.fraction == 1.0)
												{
													//didn't hit, we're probably going to die
													if (pm->ps->velocity[2] < 0 && pm->ps->origin[2] - point[2] > 256)
													{
														//going down, into a bottomless pit, apparently
														PM_FallToDeath();
														cliff_fall = qtrue;
													}
												}
												else if (trace.entityNum < ENTITYNUM_NONE
													&& pm->ps->weapon != WP_SABER
													&& (!pm->gent || !pm->gent->client || pm->gent->client->NPC_class
														!= CLASS_BOBAFETT && pm->gent->client->NPC_class != CLASS_MANDO
														&& pm->gent->client->NPC_class != CLASS_REBORN && pm->gent->
														client->NPC_class != CLASS_ROCKETTROOPER))
												{
													//Jedi don't scream and die if they're heading for a hard impact
													const gentity_t* traceEnt = &g_entities[trace.entityNum];
													if (trace.entityNum == ENTITYNUM_WORLD || traceEnt && traceEnt->
														bmodel)
													{
														//hit architecture, find impact force
														float dmg = 0.0f;

														VectorCopy(pm->ps->velocity, vel);
														time = Distance(trace.endpos, pm->ps->origin) / VectorLength(
															vel);
														vel[2] -= 0.5 * time * pm->ps->gravity;

														if (trace.plane.normal[2] > 0.5)
														{
															//use falling damage
															int waterlevel = 0, junk = 0;
															pm_set_water_level_at_point(
																trace.endpos, &waterlevel, &junk);
															dmg = PM_CrashLandDelta(vel);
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
															if (pm->gent->client && pm->gent->client->ps.
																forceJumpZStart)
															{
																//we were force-jumping
																if (pm->gent->currentOrigin[2] >= pm->gent->client->ps.
																	forceJumpZStart)
																{
																	//we landed at same height or higher than we landed
																	dmg = 0;
																}
																else
																{
																	//FIXME: take off some of it, at least?
																	dmg = (pm->gent->client->ps.forceJumpZStart - pm->
																		gent->currentOrigin[2]) / 3;
																}
															}
															dmg = 10 * VectorLength(pm->ps->velocity);
															if (pm->ps->clientNum < MAX_CLIENTS)
															{
																dmg /= 2;
															}
															dmg *= 0.01875f; //magic number
														}
														float max_dmg =
															pm->ps->stats[STAT_HEALTH] > 20
															? pm->ps->stats[STAT_HEALTH]
															: 20;
														//a fall that would do less than 20 points of damage should never make us scream to our deaths
														if (pm->gent && pm->gent->client && pm->gent->client->NPC_class
															== CLASS_HOWLER)
														{
															//howlers can survive long falls, despire their health
															max_dmg *= 5;
														}
														if (dmg >= pm->ps->stats[STAT_HEALTH])
														{
															PM_FallToDeath();
															cliff_fall = qtrue;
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
			if (!cliff_fall)
			{
				if (pm->ps->legsAnim == BOTH_FORCELONGLEAP_START
					|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK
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
				else if ((pm->ps->legsAnim == BOTH_WALL_RUN_RIGHT
					|| pm->ps->legsAnim == BOTH_WALL_RUN_LEFT
					|| pm->ps->legsAnim == BOTH_WALL_RUN_RIGHT_STOP
					|| pm->ps->legsAnim == BOTH_WALL_RUN_LEFT_STOP
					|| pm->ps->legsAnim == BOTH_WALL_RUN_RIGHT_FLIP
					|| pm->ps->legsAnim == BOTH_WALL_RUN_LEFT_FLIP
					|| pm->ps->legsAnim == BOTH_WALL_FLIP_RIGHT
					|| pm->ps->legsAnim == BOTH_WALL_FLIP_LEFT
					|| pm->ps->legsAnim == BOTH_FORCEWALLREBOUND_FORWARD
					|| pm->ps->legsAnim == BOTH_FORCEWALLREBOUND_LEFT
					|| pm->ps->legsAnim == BOTH_FORCEWALLREBOUND_BACK
					|| pm->ps->legsAnim == BOTH_FORCEWALLREBOUND_RIGHT
					|| (pm->ps->legsAnim == BOTH_CEILING_DROP || pm->ps->legsAnim == BOTH_CEILING_DROP_PAL))
					&& !pm->ps->legsAnimTimer)
				{
					//if flip anim is done, okay to use inair
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE, 350); // Only blend over 100ms
				}
				else if (pm->ps->legsAnim == BOTH_FLIP_ATTACK7
					|| pm->ps->legsAnim == BOTH_FLIP_HOLD7)
				{
					if (!pm->ps->legsAnimTimer)
					{
						//done?
						PM_SetAnim(pm, SETANIM_BOTH, BOTH_FLIP_HOLD7, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 350);
						// Only blend over 100ms
					}
				}
				else if (PM_InCartwheel(pm->ps->legsAnim))
				{
					if (pm->ps->legsAnimTimer > 0)
					{
						//still playing on bottom
					}
					else
					{
						PM_SetAnim(pm, SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_NORMAL, 350);
					}
				}
				else if (PM_InAirKickingAnim(pm->ps->legsAnim))
				{
					if (pm->ps->legsAnimTimer > 0)
					{
						//still playing on bottom
					}
					else
					{
						PM_SetAnim(pm, SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_NORMAL, 350);
						pm->ps->saberMove = LS_READY;
						pm->ps->weaponTime = 0;
					}
				}
				else if (!PM_InRoll(pm->ps)
					&& !PM_SpinningAnim(pm->ps->legsAnim)
					&& !PM_FlippingAnim(pm->ps->legsAnim)
					&& !PM_InSpecialJump(pm->ps->legsAnim))
				{
					if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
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

						pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, point, pm->ps->clientNum, pm->tracemask,
							static_cast<EG2_Collision>(0), 0);
						if (trace.fraction == 1.0)
						{
							//FIXME: if velocity[2] < 0 and didn't jump, use some falling anim
							if (pm->ps->velocity[2] <= 0 && !(pm->ps->pm_flags & PMF_JUMP_HELD))
							{
								if (!PM_InDeathAnim())
								{
									// If we're a vehicle, set our falling flag.
									if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE)
									{
										// We're flying in the air.
										if (pm->gent->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
										{
											pm->gent->m_pVehicle->m_ulFlags |= VEH_FLYING;
										}
									}
									else
									{
										vec3_t moveDir = {}, look_angles = {}, look_dir = {}, look_right = {};
										int anim = 0;

										VectorCopy(pm->ps->velocity, moveDir);
										moveDir[2] = 0;
										VectorNormalize(moveDir);

										VectorCopy(pm->ps->viewangles, look_angles);
										look_angles[PITCH] = look_angles[ROLL] = 0;
										AngleVectors(look_angles, look_dir, look_right, nullptr);

										float dot = DotProduct(moveDir, look_dir);
										if (dot > 0.5)
										{
											//redundant
											anim = BOTH_INAIR1;
										}
										else if (dot < -0.5)
										{
											anim = BOTH_INAIRBACK1;
										}
										else
										{
											dot = DotProduct(moveDir, look_right);
											if (dot > 0.5)
											{
												anim = BOTH_INAIRRIGHT1;
											}
											else if (dot < -0.5)
											{
												anim = BOTH_INAIRLEFT1;
											}
											else
											{
												//redundant
												anim = BOTH_INAIR1;
											}
										}
										if (pm->ps->forcePowersActive & 1 << FP_LEVITATION)
										{
											anim = PM_ForceJumpAnimForJumpAnim(anim);
										}
										PM_SetAnim(pm, SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE, 100);
										// Only blend over 100ms
									}
								}
								pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
							}
							else if (!(pm->ps->forcePowersActive & 1 << FP_LEVITATION))
							{
								if (pm->cmd.forwardmove >= 0)
								{
									if (!PM_InDeathAnim())
									{
										if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive()) //saber out
										{
											PM_SetAnim(pm, SETANIM_LEGS, BOTH_JUMP2, SETANIM_FLAG_OVERRIDE, 100);
											// Only blend over 100ms
										}
										else
										{
											PM_SetAnim(pm, SETANIM_LEGS, BOTH_JUMP1, SETANIM_FLAG_OVERRIDE, 100);
											// Only blend over 100ms
										}
									}
									pm->ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
								}
								else if (pm->cmd.forwardmove < 0)
								{
									if (!PM_InDeathAnim())
									{
										PM_SetAnim(pm, SETANIM_LEGS, BOTH_JUMPBACK1, SETANIM_FLAG_OVERRIDE, 100);
										// Only blend over 100ms
									}
									pm->ps->pm_flags |= PMF_BACKWARDS_JUMP;
								}
							}
						}
						else
						{
							// If we're a vehicle, set our falling flag.
							if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE)
							{
								// We're on the ground.
								if (pm->gent->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
								{
									pm->gent->m_pVehicle->m_ulFlags &= ~VEH_FLYING;
								}
							}
						}
					}
				}
			}
		}

		if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
		{
			pm->ps->jumpZStart = pm->ps->origin[2];
		}
	}
	pm->ps->groundEntityNum = ENTITYNUM_NONE;
	pml.groundPlane = qfalse;
	pml.walking = qfalse;
}

#ifdef _GAME
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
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

	if (pm->ps->saberMove == LS_LEAP_ATTACK || pm->ps->saberMove == LS_JUMPDASH_ATTACK)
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
static qboolean G_InDFA(gentity_t* ent)
{
	if (!ent || !ent->client) return qfalse;

	if (ent->client->ps.saberMove == LS_A_JUMP_T__B_
		|| ent->client->ps.saberMove == LS_A_JUMP_PALP_
		|| ent->client->ps.saberMove == LS_A_FLIP_STAB
		|| ent->client->ps.saberMove == LS_LEAP_ATTACK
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
static void PM_GroundTrace()
{
	vec3_t point{};
	trace_t trace;

	if (pm->ps->eFlags & EF_LOCKED_TO_WEAPON
		|| pm->ps->eFlags & EF_HELD_BY_RANCOR
		|| pm->ps->eFlags & EF_HELD_BY_WAMPA
		|| pm->ps->eFlags & EF_HELD_BY_SAND_CREATURE
		|| PM_RidingVehicle())
	{
		pml.groundPlane = qtrue;
		pml.walking = qtrue;
		pm->ps->groundEntityNum = ENTITYNUM_WORLD;
		pm->ps->lastOnGround = level.time;
		return;
	}
	if (pm->ps->legsAnimTimer > 300
		&& (pm->ps->legsAnim == BOTH_WALL_RUN_RIGHT
			|| pm->ps->legsAnim == BOTH_WALL_RUN_LEFT
			|| pm->ps->legsAnim == BOTH_FORCEWALLRUNFLIP_START))
	{
		//wall-running forces you to be in the air
		pml.groundPlane = qfalse;
		pml.walking = qfalse;
		pm->ps->groundEntityNum = ENTITYNUM_NONE;
		return;
	}

	float min_normal = static_cast<float>(MIN_WALK_NORMAL);
	if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE)
	{
		//FIXME: extern this as part of vehicle data
		min_normal = pm->gent->m_pVehicle->m_pVehicleInfo->maxSlope;
	}

	point[0] = pm->ps->origin[0];
	point[1] = pm->ps->origin[1];
	point[2] = pm->ps->origin[2] - 0.25f;

	pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, point, pm->ps->clientNum, pm->tracemask,
		static_cast<EG2_Collision>(0), 0);
	pml.groundTrace = trace;

	// do something corrective if the trace starts in a solid...
	if (trace.allsolid)
	{
		PM_CorrectAllSolid();
		return;
	}

	// if the trace didn't hit anything, we are in free fall
	if (trace.fraction == 1.0 || g_gravity->value <= 0)
	{
		PM_GroundTraceMissed();
		pml.groundPlane = qfalse;
		pml.walking = qfalse;
		return;
	}

	// Not a vehicle and not riding one.
	if (pm->gent
		&& pm->gent->client
		&& pm->gent->client->NPC_class != CLASS_SAND_CREATURE
		&& (pm->gent->client->NPC_class != CLASS_VEHICLE && !PM_RidingVehicle()))
	{
		// check if getting thrown off the ground
		if ((pm->ps->velocity[2] > 0 && pm->ps->pm_flags & PMF_TIME_KNOCKBACK || pm->ps->velocity[2] > 100) &&
			DotProduct(pm->ps->velocity, trace.plane.normal) > 10)
		{
			//either thrown off ground (PMF_TIME_KNOCKBACK) or going off the ground at a large velocity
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
			else if (pm->gent
				&& pm->gent->client
				&& (pm->gent->client->NPC_class == CLASS_RANCOR || pm->gent->client->NPC_class == CLASS_WAMPA))
			{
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
	}

	// slopes that are too steep will not be considered onground
	if (trace.plane.normal[2] < min_normal)
	{
		if (pm->debugLevel)
		{
			Com_Printf("%i:steep\n", c_pmove);
		}
		// FIXME: if they can't slide down the slope, let them
		// walk (sharp crevices)
		pm->ps->groundEntityNum = ENTITYNUM_NONE;
		pml.groundPlane = qtrue;
		pml.walking = qfalse;
		return;
	}

	//FIXME: if the ground surface is a "cover surface (like tall grass), add a "cover" flag to me
	pml.groundPlane = qtrue;
	pml.walking = qtrue;

	Jetpack_Off(&g_entities[pm->ps->clientNum]);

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
			vec3_t      pushdir;
			gentity_t* trEnt = &g_entities[trace.entityNum];

			if (trEnt->inuse && trEnt->client && !trEnt->item
				&& trEnt->s.NPC_class != CLASS_SEEKER && trEnt->s.NPC_class != CLASS_VEHICLE && !G_InDFA(trEnt))
			{//Player?
				trEnt->client->ps.legsAnim = trEnt->client->ps.torsoAnim = 0;
				g_entities[pm->ps->clientNum].client->ps.legsAnim = g_entities[pm->ps->clientNum].client->ps.torsoAnim = 0;
				VectorSubtract(g_entities[pm->ps->clientNum].client->ps.origin, trEnt->client->ps.origin, pushdir);
				G_Knockdown(trEnt, &g_entities[pm->ps->clientNum], pushdir, 0, qfalse);
				G_Knockdown(&g_entities[pm->ps->clientNum], trEnt, pushdir, 5, qfalse);
				G_Throw(&g_entities[pm->ps->clientNum], pushdir, 5);
				g_entities[pm->ps->clientNum].client->ps.velocity[2] = 50;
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
		if (!pm->cmd.forwardmove && !pm->cmd.rightmove)
		{
			if (Flying != FLY_HOVER)
			{
				pm->ps->velocity[2] = 0;
			}
		}
	}

	pm->ps->groundEntityNum = trace.entityNum;
	pm->ps->lastOnGround = level.time;
	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		//if a player, clear the jumping "flag" so can't double-jump
		pm->ps->forceJumpCharge = 0;
	}

	PM_AddTouchEnt(trace.entityNum);
}

int LastMatrixJumpTime = 0;
constexpr auto DEBUGMATRIXJUMP = 0;

static void PM_HoverTrace(void)
{
	if (!pm->gent || !pm->gent->client || pm->gent->client->NPC_class != CLASS_VEHICLE)
	{
		return;
	}

	Vehicle_t* p_veh = pm->gent->m_pVehicle;
	const float hover_height = p_veh->m_pVehicleInfo->hoverHeight;
	vec3_t v_ang{}, fx_axis[3]{};
	trace_t* trace = &pml.groundTrace;
	int trace_contents = pm->tracemask;

	pml.groundPlane = qfalse;

	const float relative_water_level = pm->ps->waterheight - (pm->ps->origin[2] + pm->mins[2]);
	if (pm->waterlevel && relative_water_level >= 0)
	{
		//in water
		if (p_veh->m_pVehicleInfo->bouyancy <= 0.0f)
		{
			//sink like a rock
		}
		else
		{
			//rise up
			const float float_height = p_veh->m_pVehicleInfo->bouyancy * ((pm->maxs[2] - pm->mins[2]) * 0.5f) -
				hover_height * 0.5f; //1.0f should make you float half-in, half-out of water
			if (relative_water_level > float_height)
			{
				//too low, should rise up
				pm->ps->velocity[2] += (relative_water_level - float_height) * p_veh->m_fTimeModifier;
			}
		}
		if (pm->ps->waterheight < pm->ps->origin[2] + pm->maxs[2])
		{
			//part of us is sticking out of water
			if (fabs(pm->ps->velocity[0]) + fabs(pm->ps->velocity[1]) > 100)
			{
				//moving at a decent speed
				if (Q_irand(pml.frametime, 100) >= 50)
				{
					//splash
					v_ang[PITCH] = v_ang[ROLL] = 0;
					v_ang[YAW] = p_veh->m_vOrientation[YAW];
					AngleVectors(v_ang, fx_axis[2], fx_axis[1], fx_axis[0]);
					vec3_t wake_org = {};
					VectorCopy(pm->ps->origin, wake_org);
					wake_org[2] = pm->ps->waterheight;
					if (p_veh->m_pVehicleInfo->iWakeFX)
					{
						G_PlayEffect(p_veh->m_pVehicleInfo->iWakeFX, wake_org, fx_axis);
					}
				}
			}
			pml.groundPlane = qtrue;
		}
	}
	else
	{
		vec3_t point{};

		const float min_normal = p_veh->m_pVehicleInfo->maxSlope;

		point[0] = pm->ps->origin[0];
		point[1] = pm->ps->origin[1];
		point[2] = pm->ps->origin[2] - hover_height * 3.0f;

		//FIXME: check for water, too?  If over water, go slower and make wave effect
		//		If *in* water, go really slow and use bouyancy stat to determine how far below surface to float

		//NOTE: if bouyancy is 2.0f or higher, you float over water like it's solid ground.
		//		if it's 1.0f, you sink halfway into water.  If it's 0, you sink...
		if (p_veh->m_pVehicleInfo->bouyancy >= 2.0f)
		{
			//sit on water
			trace_contents |= CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA;
		}
		pm->trace(trace, pm->ps->origin, pm->mins, pm->maxs, point, pm->ps->clientNum, trace_contents, static_cast<EG2_Collision>(0), 0);

		if (trace->plane.normal[2] >= min_normal)
		{
			//not a steep slope, so push us up
			if (trace->fraction < 0.3f)
			{
				//push up off ground
				const float hover_force = p_veh->m_pVehicleInfo->hoverStrength;
				pm->ps->velocity[2] += (0.3f - trace->fraction) * hover_force * p_veh->m_fTimeModifier;

				if (trace->contents & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
				{
					//hovering on water, make a spash if moving
					if (fabs(pm->ps->velocity[0]) + fabs(pm->ps->velocity[1]) > 100)
					{
						//moving at a decent speed
						if (Q_irand(pml.frametime, 100) >= 50)
						{
							//splash
							v_ang[PITCH] = v_ang[ROLL] = 0;
							v_ang[YAW] = p_veh->m_vOrientation[YAW];
							AngleVectors(v_ang, fx_axis[2], fx_axis[1], fx_axis[0]);
							if (p_veh->m_pVehicleInfo->iWakeFX)
							{
								G_PlayEffect(p_veh->m_pVehicleInfo->iWakeFX, trace->endpos, fx_axis);
							}
						}
					}
				}

				if (p_veh->m_ulFlags & VEH_SLIDEBREAKING)
				{
					if (Q_irand(pml.frametime, 100) >= 50)
					{
						//dust
						VectorClear(fx_axis[0]);
						fx_axis[0][2] = 1;

						VectorCopy(pm->ps->velocity, fx_axis[1]);
						fx_axis[1][2] *= 0.01f;
						VectorMA(pm->ps->origin, 0.25f, fx_axis[1], point);
						G_PlayEffect("ships/swoop_dust", point, fx_axis[0]);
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
		//		if (p_veh->m_ulFlags&VEH_FLYING && level.time<p_veh->m_iTurboTime)
		//		{
		//			p_veh->m_iTurboTime = 0;	// stop turbo
		//		}
		p_veh->m_ulFlags &= ~VEH_FLYING;
		p_veh->m_vAngularVelocity = 0.0f;
	}
	else
	{
		PM_SetVehicleAngles(nullptr);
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

			// BEGIN MATRIX MODE INIT FOR JUMP
			//=================================
			if (pm->gent &&
				pm->gent->owner &&
				(pm->gent->owner->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent->owner)) &&
				p_veh->m_pVehicleInfo->type == VH_SPEEDER &&
				level.time > LastMatrixJumpTime + 5000 && VectorLength(pm->ps->velocity) > 30.0f)
			{
				LastMatrixJumpTime = level.time;
				vec3_t predicted_apx = {};
				vec3_t predicted_fall_velocity = {};
				vec3_t predicted_land_position = {};

				VectorScale(pm->ps->velocity, 2.0f, predicted_fall_velocity); // take friction into account
				predicted_fall_velocity[2] = -(pm->ps->gravity * 1.1f); // take gravity into account

				VectorMA(pm->ps->origin, 0.25f, pm->ps->velocity, predicted_apx);
				VectorMA(predicted_apx, 0.25f, predicted_fall_velocity, predicted_land_position);

				trace_t trace2;
				gi.trace(&trace2, predicted_apx, pm->mins, pm->maxs, predicted_land_position, pm->ps->clientNum,
					trace_contents, static_cast<EG2_Collision>(0), 0);
				if (!trace2.startsolid && !trace2.allsolid && trace2.fraction > 0.75 && Q_irand(0, 3) == 0)
				{
					LastMatrixJumpTime += 20000;
					G_StartMatrixEffect(pm->gent, MEF_HIT_GROUND_STOP);
				}
			}
		}
		p_veh->m_vAngularVelocity *= 0.95f; // Angular Velocity Decays Over Time
	}
	PM_GroundTraceMissed();
}

/*
=============
PM_SetWaterLevelAtPoint	FIXME: avoid this twice?  certainly if not moving
=============
*/
static void pm_set_water_level_at_point(vec3_t org, int* waterlevel, int* watertype)
{
	vec3_t point{};

	//
	// get waterlevel, accounting for ducking
	//
	*waterlevel = 0;
	*watertype = 0;

	point[0] = org[0];
	point[1] = org[1];
	point[2] = org[2] + DEFAULT_MINS_2 + 1;
	if (gi.totalMapContents() & (MASK_WATER | CONTENTS_LADDER))
	{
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
}

static void PM_SetWaterHeight()
{
	pm->ps->waterHeightLevel = WHL_NONE;
	if (pm->waterlevel < 1)
	{
		pm->ps->waterheight = pm->ps->origin[2] + DEFAULT_MINS_2 - 4;
		return;
	}
	trace_t trace;
	vec3_t top = {}, bottom = {};

	VectorCopy(pm->ps->origin, top);
	VectorCopy(pm->ps->origin, bottom);
	top[2] += pm->gent->client->standheight;
	bottom[2] += DEFAULT_MINS_2;

	gi.trace(&trace, top, pm->mins, pm->maxs, bottom, pm->ps->clientNum, MASK_WATER, static_cast<EG2_Collision>(0), 0);

	if (trace.startsolid)
	{
		//under water
		pm->ps->waterheight = top[2] + 4;
	}
	else if (trace.fraction < 1.0f)
	{
		//partially in and partially out of water
		pm->ps->waterheight = trace.endpos[2] + pm->mins[2];
	}
	else if (trace.contents & MASK_WATER)
	{
		//water is above me
		pm->ps->waterheight = top[2] + 4;
	}
	else
	{
		//water is below me
		pm->ps->waterheight = bottom[2] - 4;
	}
	const float dist_from_eyes = pm->ps->origin[2] + pm->gent->client->standheight - pm->ps->waterheight;

	if (dist_from_eyes < 0)
	{
		pm->ps->waterHeightLevel = WHL_UNDER;
	}
	else if (dist_from_eyes < 6)
	{
		pm->ps->waterHeightLevel = WHL_HEAD;
	}
	else if (dist_from_eyes < 18)
	{
		pm->ps->waterHeightLevel = WHL_SHOULDERS;
	}
	else if (dist_from_eyes < pm->gent->client->standheight - 8)
	{
		//at least 8 above origin
		pm->ps->waterHeightLevel = WHL_TORSO;
	}
	else
	{
		const float dist_from_org = pm->ps->origin[2] - pm->ps->waterheight;
		if (dist_from_org < 6)
		{
			pm->ps->waterHeightLevel = WHL_WAIST;
		}
		else if (dist_from_org < 16)
		{
			pm->ps->waterHeightLevel = WHL_KNEES;
		}
		else if (dist_from_org > fabs(pm->mins[2]))
		{
			pm->ps->waterHeightLevel = WHL_NONE;
		}
		else
		{
			pm->ps->waterHeightLevel = WHL_ANKLES;
		}
	}
}

/*
==============
PM_SetBounds

Sets mins, maxs
==============
*/
static void PM_SetBounds()
{
	if (pm->gent && pm->gent->client)
	{
		if (!pm->gent->mins[0] || !pm->gent->mins[1] || !pm->gent->mins[2] || !pm->gent->maxs[0] || !pm->gent->maxs[1]
			|| !pm->gent->maxs[2])
		{
			//assert(0);
		}

		VectorCopy(pm->gent->mins, pm->mins);
		VectorCopy(pm->gent->maxs, pm->maxs);
	}
	else
	{
		if (!DEFAULT_MINS_0 || !DEFAULT_MINS_1 || !DEFAULT_MAXS_0 || !DEFAULT_MAXS_1)
		{
			assert(0);
		}

		pm->mins[0] = DEFAULT_MINS_0;
		pm->mins[1] = DEFAULT_MINS_1;

		pm->maxs[0] = DEFAULT_MAXS_0;
		pm->maxs[1] = DEFAULT_MAXS_1;

		pm->mins[2] = DEFAULT_MINS_2;
		pm->maxs[2] = DEFAULT_MAXS_2;
	}
}

/*
==============
PM_CheckDuck

Sets mins, maxs, and pm->ps->viewheight
==============
*/
static void PM_CheckDuck()
{
	trace_t trace;
	int standheight = 0;
	int crouchheight = 0;

	if (pm->gent && pm->gent->client)
	{
		if (!pm->gent->mins[0] || !pm->gent->mins[1] || !pm->gent->mins[2] || !pm->gent->maxs[0] || !pm->gent->maxs[1]
			|| !pm->gent->maxs[2])
		{
			//assert(0);
		}

		if (pm->ps->clientNum < MAX_CLIENTS
			&& (pm->gent->client->NPC_class == CLASS_ATST || pm->gent->client->NPC_class == CLASS_RANCOR || pm->gent->client->NPC_class == CLASS_DROIDEKA)
			&& !BG_AllowThirdPersonSpecialMove(pm->ps))
		{
			standheight = crouchheight = 128;
		}
		else
		{
			standheight = pm->gent->client->standheight;
			crouchheight = pm->gent->client->crouchheight;
		}
	}
	else
	{
		if (!DEFAULT_MINS_0 || !DEFAULT_MINS_1 || !DEFAULT_MAXS_0 || !DEFAULT_MAXS_1)
		{
			assert(0);
		}

		standheight = DEFAULT_MAXS_2;
		crouchheight = CROUCH_MAXS_2;
	}

	if (PM_RidingVehicle() || pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE)
	{
		//riding a vehicle or are a vehicle
		pm->ps->pm_flags &= ~PMF_DUCKED;
		pm->ps->eFlags &= ~EF_MEDITATING;
		pm->maxs[2] = standheight;
		pm->ps->viewheight = standheight + STANDARD_VIEWHEIGHT_OFFSET;
		return;
	}

	if (PM_InGetUp(pm->ps))
	{
		//can't do any kind of crouching when getting up
		if (pm->ps->legsAnim == BOTH_GETUP_CROUCH_B1 || pm->ps->legsAnim == BOTH_GETUP_CROUCH_F1)
		{
			//crouched still
			pm->ps->pm_flags |= PMF_DUCKED;
			pm->maxs[2] = crouchheight;
		}
		pm->ps->viewheight = crouchheight + STANDARD_VIEWHEIGHT_OFFSET;
		return;
	}

	const int old_height = pm->maxs[2];

	if (PM_InRoll(pm->ps))
	{
		pm->maxs[2] = crouchheight;
		pm->ps->viewheight = crouchheight + STANDARD_VIEWHEIGHT_OFFSET;
		pm->ps->pm_flags |= PMF_DUCKED;
		return;
	}
	if (PM_GettingUpFromKnockDown(standheight, crouchheight))
	{
		pm->ps->viewheight = crouchheight + STANDARD_VIEWHEIGHT_OFFSET;
		return;
	}
	if (PM_InKnockDown(pm->ps))
	{
		//forced crouch
		if (pm->gent && pm->gent->client)
		{
			//interrupted any potential delayed weapon fires
			pm->gent->client->fireDelay = 0;
		}
		pm->maxs[2] = crouchheight;
		pm->ps->viewheight = crouchheight + STANDARD_VIEWHEIGHT_OFFSET;
		pm->ps->pm_flags |= PMF_DUCKED;
		return;
	}
	if (pm->cmd.upmove < 0)
	{
		// trying to duck
		pm->maxs[2] = crouchheight;
		pm->ps->viewheight = crouchheight + STANDARD_VIEWHEIGHT_OFFSET; //CROUCH_VIEWHEIGHT;
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE && !PM_SwimmingAnim(pm->ps->legsAnim))
		{
			//Not ducked already and trying to duck in mid-air
			//will raise your feet, unducking whilst in air will drop feet
			if (!(pm->ps->pm_flags & PMF_DUCKED))
			{
				pm->ps->eFlags ^= EF_TELEPORT_BIT;
			}
			if (pm->gent)
			{
				pm->ps->origin[2] += old_height - pm->maxs[2]; //diff will be zero if were already ducking
				//Don't worry, we know we fit in a smaller size
			}
		}
		pm->ps->pm_flags |= PMF_DUCKED;
		if (d_JediAI->integer || g_DebugSaberCombat->integer)
		{
			if (pm->ps->clientNum && pm->ps->weapon == WP_SABER)
			{
				Com_Printf("ducking\n");
			}
		}
	}
	else
	{
		// want to stop ducking, stand up if possible
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			//Was ducking
			if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
			{
				//unducking whilst in air will try to drop feet
				pm->maxs[2] = standheight;
				pm->ps->origin[2] += old_height - pm->maxs[2];
				pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, pm->ps->origin, pm->ps->clientNum, pm->tracemask,
					static_cast<EG2_Collision>(0), 0);
				if (!trace.allsolid)
				{
					pm->ps->eFlags ^= EF_TELEPORT_BIT;
					pm->ps->pm_flags &= ~PMF_DUCKED;
				}
				else
				{
					//Put us back
					pm->ps->origin[2] -= old_height - pm->maxs[2];
				}
				//NOTE: this isn't the best way to check this, you may have room to unduck
				//while in air, but your feet are close to landing.  Probably won't be a
				//noticable shortcoming
			}
			else
			{
				// try to stand up
				pm->maxs[2] = standheight;
				pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, pm->ps->origin, pm->ps->clientNum, pm->tracemask,
					static_cast<EG2_Collision>(0), 0);
				if (!trace.allsolid)
				{
					pm->ps->pm_flags &= ~PMF_DUCKED;
				}
			}
		}

		if (pm->ps->eFlags & EF_MEDITATING)
		{
			pm->maxs[2] = crouchheight;
			pm->ps->viewheight = crouchheight + STANDARD_VIEWHEIGHT_OFFSET; //CROUCH_VIEWHEIGHT;
		}
		else if (pm->ps->pm_flags & PMF_DUCKED)
		{
			//Still ducking
			pm->maxs[2] = crouchheight;
			pm->ps->viewheight = crouchheight + STANDARD_VIEWHEIGHT_OFFSET; //CROUCH_VIEWHEIGHT;
		}
		else
		{
			//standing now
			pm->maxs[2] = standheight;
			//FIXME: have a crouchviewheight and standviewheight on ent?
			pm->ps->viewheight = standheight + STANDARD_VIEWHEIGHT_OFFSET; //DEFAULT_VIEWHEIGHT;
		}
	}
}

//===================================================================
static qboolean PM_SaberLockAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BF2LOCK: //#
	case BOTH_BF1LOCK: //#
	case BOTH_CWCIRCLELOCK: //#
	case BOTH_CCWCIRCLELOCK: //#
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_ForceAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEPUSH_YODA:
	case BOTH_FORCEPUSH_VADER:
	case BOTH_FORCEPUSH_GALEN:
	case BOTH_FORCEPUSH_OBI3:
	case BOTH_FORCEPUSH_REN:
	case BOTH_FORCEPUSH_CAL:
	case BOTH_FORCEPUSH_PAL:
	case BOTH_FORCEPUSH_DOOKU:
	case BOTH_FORCEPUSH_MAUL:
	case BOTH_DUAL_PUSH:
	case BOTH_DUAL_PUSH_GALEN:
	case BOTH_FORCEPULL_YODA:
	case BOTH_FORCEPULL_VADER:
	case BOTH_FORCEPULL_GALEN:
	case BOTH_FORCEPULL_DF2:
	case BOTH_FORCEPULL_OBI3:
	case BOTH_FORCEPULL_REN:
	case BOTH_FORCEPULL_CAL:
	case BOTH_FORCEPULL_PAL:
	case BOTH_FORCEPULL_DOOKU:
	case BOTH_FORCEPULL_MAUL:
	case BOTH_MINDTRICK1_YODA:
	case BOTH_MINDTRICK1_CAL:
	case BOTH_MINDTRICK2_YODA:
	case BOTH_MINDTRICK2_PAL:
	case BOTH_MINDTRICK2_DOOKU:
	case BOTH_MINDTRICK2_OBI3:
	case BOTH_MINDTRICK2_CAL:
	case BOTH_FORCELIGHTNING_GALEN:
	case BOTH_FORCELIGHTNING_PAL:
	case BOTH_FORCELIGHTNING_DOOKU:
	case BOTH_FORCELIGHTNING_HOLD_GALEN:
	case BOTH_FORCELIGHTNING_HOLD_DOOKU:
	case BOTH_FORCELIGHTNING_RELEASE_GALEN:
	case BOTH_FORCELIGHTNING_RELEASE_DOOKU:
	case BOTH_FORCEGRIP1_ANI:
	case BOTH_FORCEGRIP1_VADER:
	case BOTH_FORCEGRIP1_GALEN:
	case BOTH_FORCEGRIP1_REN:
	case BOTH_FORCEGRIP1_PAL:
	case BOTH_FORCEGRIP1_DOOKU:
	case BOTH_FORCEGRIP1_MAUL:
	case BOTH_FORCEGRIP_RELEASE_ANI:
	case BOTH_FORCEGRIP_RELEASE_GALEN:
	case BOTH_FORCEGRIP_RELEASE_MAUL:
	case BOTH_FORCE_2HANDEDLIGHTNING_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_PAL:
	case BOTH_FORCEGRIP1_MD9:
	case BOTH_FORCEGRIP3_MD9:
	case BOTH_FORCEHEAL_QUICK_MD9:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_MD9:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_MD9:
	case BOTH_CHOKE1: //being choked...???
	case BOTH_GESTURE1: //taunting...
	case BOTH_RESISTPUSH: //# plant yourself to resist force push/pulls.
	case BOTH_RESISTPUSH2: //# plant yourself to resist force push/pulls.
	case BOTH_YODA_RESISTFORCE: //# plant yourself to resist force push/pulls.
	case BOTH_FORCEPUSH: //# Use off-hand to do force power.
	case BOTH_FORCEPULL: //# Use off-hand to do force power.
	case BOTH_MINDTRICK1: //# Use off-hand to do mind trick
	case BOTH_MINDTRICK2: //# Use off-hand to do distraction
	case BOTH_FORCELIGHTNING: //# Use off-hand to do lightning
	case BOTH_FORCELIGHTNING_START:
	case BOTH_FORCELIGHTNING_HOLD: //# Use off-hand to do lightning
	case BOTH_FLAMETHROWER: //# Use off-hand to do lightning
	case BOTH_FLAMETHROWER_JANGO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_FORCELIGHTNING_RELEASE: //# Use off-hand to do lightning
	case BOTH_FORCEHEAL_START: //# Healing meditation pose start
	case BOTH_FORCEHEAL_STOP: //# Healing meditation pose end
	case BOTH_FORCEHEAL_QUICK: //# Healing meditation gesture
	case BOTH_FORCEGRIP1: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP_HOLD: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP_OLD: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP_RELEASE: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP3: //# force-gripping
	case BOTH_FORCE_RAGE:
	case BOTH_FORCE_2HANDEDLIGHTNING:
	case BOTH_FORCE_2HANDEDLIGHTNING_START:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD:
	case BOTH_FORCE_2HANDEDLIGHTNING_NEW:
	case BOTH_FORCE_2HANDEDLIGHTNING_OLD:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE:
	case BOTH_FORCE_DRAIN:
	case BOTH_FORCE_DRAIN_START:
	case BOTH_FORCE_DRAIN_HOLD:
	case BOTH_FORCE_DRAIN_GRAB_HOLD_OLD:
	case BOTH_FORCE_DRAIN_RELEASE:
	case BOTH_FORCE_ABSORB:
	case BOTH_FORCE_ABSORB_START:
	case BOTH_FORCE_ABSORB_END:
	case BOTH_FORCE_PROTECT:
	case BOTH_FORCE_PROTECT_FAST:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InSaberAnim(const int anim)
{
	if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_H1_S1_BR))
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInBashedAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BASHED1:
	case BOTH_PAIN3:
	case BOTH_PAIN2:
	case BOTH_PAIN5:
	case BOTH_PAIN7:
	case BOTH_PAIN12:
	case BOTH_PAIN15:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInMassiveBounce(const int anim)
{
	switch (anim)
	{
	case BOTH_B1_BL____MD9:
	case BOTH_B1_BR____MD9:
	case BOTH_B1_TL____MD9:
	case BOTH_B1_TR____MD9:
	case BOTH_B1_T_____MD9:
	case BOTH_B1__L____MD9:
	case BOTH_B1__R____MD9:
	case BOTH_B2_BL____MD9:
	case BOTH_B2_BR____MD9:
	case BOTH_B2_TL____MD9:
	case BOTH_B2_TR____MD9:
	case BOTH_B2_T_____MD9:
	case BOTH_B2__L____MD9:
	case BOTH_B2__R____MD9:
	case BOTH_B3_BL____MD9:
	case BOTH_B3_BR____MD9:
	case BOTH_B3_TL____MD9:
	case BOTH_B3_TR____MD9:
	case BOTH_B3_T_____MD9:
	case BOTH_B3__L____MD9:
	case BOTH_B3__R____MD9:
	case BOTH_K1_S1_T__MD9:
	case BOTH_K6_S6_T__MD9:
	case BOTH_K7_S7_B__MD9:
	case BOTH_K7_S7_T__MD9:
	case BOTH_BASHED1:
	case BOTH_H1_S1_T_:
	case BOTH_H1_S1_TR:
	case BOTH_H1_S1_TL:
	case BOTH_H1_S1_BL:
	case BOTH_H1_S1_B_:
	case BOTH_H1_S1_BR:
		//
	case BOTH_V1_BR_S1:
	case BOTH_V1__R_S1:
	case BOTH_V1_TR_S1:
	case BOTH_V1_T__S1:
	case BOTH_V1_TL_S1:
	case BOTH_V1__L_S1:
	case BOTH_V1_BL_S1:
	case BOTH_V1_B__S1:
		//
	case BOTH_V6_BR_S6:
	case BOTH_V6__R_S6:
	case BOTH_V6_TR_S6:
	case BOTH_V6_T__S6:
	case BOTH_V6_TL_S6:
	case BOTH_V6__L_S6:
	case BOTH_V6_BL_S6:
	case BOTH_V6_B__S6:
		//
	case BOTH_V7_BR_S7:
	case BOTH_V7__R_S7:
	case BOTH_V7_TR_S7:
	case BOTH_V7_T__S7:
	case BOTH_V7_TL_S7:
	case BOTH_V7__L_S7:
	case BOTH_V7_BL_S7:
	case BOTH_V7_B__S7:
		//
	case BOTH_B1_BL___:
	case BOTH_B1_BR___:
	case BOTH_B1_TL___:
	case BOTH_B1_TR___:
	case BOTH_B1_T____:
	case BOTH_B1__L___:
	case BOTH_B1__R___:
		//
	case BOTH_B2_BL___:
	case BOTH_B2_BR___:
	case BOTH_B2_TL___:
	case BOTH_B2_TR___:
	case BOTH_B2_T____:
	case BOTH_B2__L___:
	case BOTH_B2__R___:
		//
	case BOTH_B3_BL___:
	case BOTH_B3_BR___:
	case BOTH_B3_TL___:
	case BOTH_B3_TR___:
	case BOTH_B3_T____:
	case BOTH_B3__L___:
	case BOTH_B3__R___:
		//
	case BOTH_B4_BL___:
	case BOTH_B4_BR___:
	case BOTH_B4_TL___:
	case BOTH_B4_TR___:
	case BOTH_B4_T____:
	case BOTH_B4__L___:
	case BOTH_B4__R___:
		//
	case BOTH_B5_BL___:
	case BOTH_B5_BR___:
	case BOTH_B5_TL___:
	case BOTH_B5_TR___:
	case BOTH_B5_T____:
	case BOTH_B5__L___:
	case BOTH_B5__R___:
		//
	case BOTH_B6_BL___:
	case BOTH_B6_BR___:
	case BOTH_B6_TL___:
	case BOTH_B6_TR___:
	case BOTH_B6_T____:
	case BOTH_B6__L___:
	case BOTH_B6__R___:
		//
	case BOTH_B7_BL___:
	case BOTH_B7_BR___:
	case BOTH_B7_TL___:
	case BOTH_B7_TR___:
	case BOTH_B7_T____:
	case BOTH_B7__L___:
	case BOTH_B7__R___:
		//
	case BOTH_K1_S1_T_: //# knockaway saber top
	case BOTH_K1_S1_TR_OLD: //# knockaway saber top right
	case BOTH_K1_S1_TL_OLD: //# knockaway saber top left
	case BOTH_K1_S1_BL: //# knockaway saber bottom left
	case BOTH_K1_S1_B_: //# knockaway saber bottom
	case BOTH_K1_S1_BR: //# knockaway saber bottom right
		//
	case BOTH_K6_S6_T_: //# knockaway saber top
	case BOTH_K6_S6_TR: //# knockaway saber top right
	case BOTH_K6_S6_TL: //# knockaway saber top left
	case BOTH_K6_S6_BL: //# knockaway saber bottom left
	case BOTH_K6_S6_B_: //# knockaway saber bottom
	case BOTH_K6_S6_BR: //# knockaway saber bottom right
		//
	case BOTH_K7_S7_T_: //# knockaway saber top
	case BOTH_K7_S7_TR: //# knockaway saber top right
	case BOTH_K7_S7_TL: //# knockaway saber top left
	case BOTH_K7_S7_BL: //# knockaway saber bottom left
	case BOTH_K7_S7_B_: //# knockaway saber bottom
	case BOTH_K7_S7_BR: //# knockaway saber bottom right
		return qtrue;
	default:;
	}
	return qfalse;
}

int SabBeh_AnimateMassiveDualSlowBounce(const int anim)
{
	switch (anim)
	{
	case BOTH_H1_S1_T_:
		return BOTH_H6_S6_T_;
	case BOTH_H1_S1_TR:
		return BOTH_H6_S6_TR;
	case BOTH_H1_S1_TL:
		return BOTH_H6_S6_TL;
	case BOTH_H1_S1_BR:
		return BOTH_H6_S6_BR;
	case BOTH_H1_S1_BL:
		return BOTH_H6_S6_BL;
	case BOTH_H1_S1_B_:
		return BOTH_H6_S6_B_;
	default:;
	}
	return anim;
}

int SabBeh_AnimateMassiveStaffSlowBounce(const int anim)
{
	switch (anim)
	{
	case BOTH_H1_S1_T_:
		return BOTH_H7_S7_T_;
	case BOTH_H1_S1_TR:
		return BOTH_H7_S7_TR;
	case BOTH_H1_S1_TL:
		return BOTH_H7_S7_TL;
	case BOTH_H1_S1_BR:
		return BOTH_H7_S7_BR;
	case BOTH_H1_S1_BL:
		return BOTH_H7_S7_BL;
	case BOTH_H1_S1_B_:
		return BOTH_H7_S7_B_;
	default:;
	}
	return anim;
}

qboolean PM_InForceGetUp(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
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
		if (ps->legsAnimTimer)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}

qboolean PM_InGetUp(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		if (ps->legsAnimTimer)
		{
			return qtrue;
		}
		break;
	default:
		return PM_InForceGetUp(ps);
	}
	//what the hell, redundant, but...
	return qfalse;
}

qboolean PM_InGetUpNoRoll(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
		if (ps->legsAnimTimer)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}

qboolean PM_Dyinganim(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_DEATH14_SITUP_MD9:
	case BOTH_DEATH4_MD9:
	case BOTH_DEATH1: //# First Death anim
	case BOTH_DEATH2: //# Second Death anim
	case BOTH_DEATH3: //# Third Death anim
	case BOTH_DEATH4: //# Fourth Death anim
	case BOTH_DEATH5: //# Fifth Death anim
	case BOTH_DEATH6: //# Sixth Death anim
	case BOTH_DEATH7: //# Seventh Death anim
	case BOTH_DEATH8: //#
	case BOTH_DEATH9: //#
	case BOTH_DEATH10: //#
	case BOTH_DEATH11: //#
	case BOTH_DEATH12: //#
	case BOTH_DEATH13: //#
	case BOTH_DEATH14: //#
	case BOTH_DEATH14_UNGRIP: //# Desann's end death (cin #35)
	case BOTH_DEATH14_SITUP: //# Tavion sitting up after having been thrown (cin #23)
	case BOTH_DEATH15: //#
	case BOTH_DEATH16: //#
	case BOTH_DEATH17: //#
	case BOTH_DEATH18: //#
	case BOTH_DEATH19: //#
	case BOTH_DEATH20: //#
	case BOTH_DEATH21: //#
	case BOTH_DEATH22: //#
	case BOTH_DEATH23: //#
	case BOTH_DEATH24: //#
	case BOTH_DEATH25: //#
	case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
	case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
	case BOTH_DEATHFORWARD3: //# Tavion's falling in cin# 23
	case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
	case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward
	case BOTH_DEATH1IDLE: //# Idle while close to death
	case BOTH_LYINGDEATH1: //# Death to play when killed lying down
	case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
	case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
	case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
	case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
	case BOTH_DEAD1: //# First Death finished pose
	case BOTH_DEAD2: //# Second Death finished pose
	case BOTH_DEAD3: //# Third Death finished pose
	case BOTH_DEAD4: //# Fourth Death finished pose
	case BOTH_DEAD5: //# Fifth Death finished pose
	case BOTH_DEAD6: //# Sixth Death finished pose
	case BOTH_DEAD7: //# Seventh Death finished pose
	case BOTH_DEAD8: //#
	case BOTH_DEAD9: //#
	case BOTH_DEAD10: //#
	case BOTH_DEAD11: //#
	case BOTH_DEAD12: //#
	case BOTH_DEAD13: //#
	case BOTH_DEAD14: //#
	case BOTH_DEAD15: //#
	case BOTH_DEAD16: //#
	case BOTH_DEAD17: //#
	case BOTH_DEAD18: //#
	case BOTH_DEAD19: //#
	case BOTH_DEAD20: //#
	case BOTH_DEAD21: //#
	case BOTH_DEAD22: //#
	case BOTH_DEAD23: //#
	case BOTH_DEAD24: //#
	case BOTH_DEAD25: //#
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
	case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
	case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
	case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
	case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
	case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
	case BOTH_DEADFLOP1: //# React to being shot from First Death finished pose
	case BOTH_DEADFLOP2: //# React to being shot from Second Death finished pose
	case BOTH_DISMEMBER_HEAD1: //#
	case BOTH_DISMEMBER_TORSO1: //#
	case BOTH_DISMEMBER_LLEG: //#
	case BOTH_DISMEMBER_RLEG: //#
	case BOTH_DISMEMBER_RARM: //#
	case BOTH_DISMEMBER_LARM: //#
	case BOTH_DEATH_ROLL: //# Death anim from a roll
	case BOTH_DEATH_FLIP: //# Death anim from a flip
	case BOTH_DEATH_SPIN_90_R: //# Death anim when facing 90 degrees right
	case BOTH_DEATH_SPIN_90_L: //# Death anim when facing 90 degrees left
	case BOTH_DEATH_SPIN_180: //# Death anim when facing backwards
	case BOTH_DEATH_LYING_UP: //# Death anim when lying on back
	case BOTH_DEATH_LYING_DN: //# Death anim when lying on front
	case BOTH_DEATH_FALLING_DN: //# Death anim when falling on face
	case BOTH_DEATH_FALLING_UP: //# Death anim when falling on back
	case BOTH_DEATH_CROUCHED: //# Death anim when crouched
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean PM_InKnockDown(const playerState_t* ps)
{
	// Check the argument, not the global pm (stale outside Pmove, e.g. when called from ClientThink).
	if (!ps)
	{
		return qfalse;
	}

	switch (ps->legsAnim)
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
	case BOTH_LK_DL_ST_T_SB_1_L:
		if (ps->legsAnimTimer < 550)
		{
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsAnimTimer < 300)
		{
			return qtrue;
		}
		break;
	default:
		return PM_InGetUp(ps);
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

qboolean BG_InFlipBack(const int anim)
{
	switch (anim)
	{
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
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
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_BASHED1:
	case BOTH_PAIN2:
	case BOTH_PAIN3:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InSlapDown(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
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
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_BASHED1:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InKnockDownNoGetup(const playerState_t* ps)
{
	switch (ps->legsAnim)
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
		//special anims:
	case BOTH_RELEASED:
		return qtrue;
	case BOTH_LK_DL_ST_T_SB_1_L:
		if (ps->legsAnimTimer < 550)
		{
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsAnimTimer < 300)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}

qboolean PM_InKnockDownOnGround(playerState_t* ps)
{
	switch (ps->legsAnim)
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
	{
		//at end of fall down anim
		return qtrue;
	}
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
		if (PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ps->legsAnim)) - ps->legsAnimTimer < 500)
		{
			//at beginning of getup anim
			return qtrue;
		}
		break;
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
		if (PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ps->legsAnim)) - ps->legsAnimTimer < 500)
		{
			//at beginning of getup anim
			return qtrue;
		}
		break;
	case BOTH_LK_DL_ST_T_SB_1_L:
		if (ps->legsAnimTimer < 1000)
		{
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsAnimTimer < 300)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}

static qboolean PM_CrouchGetup(const float crouchheight)
{
	pm->maxs[2] = crouchheight;
	pm->ps->viewheight = crouchheight + STANDARD_VIEWHEIGHT_OFFSET;
	int anim = -1;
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
		pm->ps->legsAnimTimer = 100; //hold this anim for another 10th of a second
		return qfalse;
	}
	//get up into crouch anim
	if (PM_LockedAnim(pm->ps->torsoAnim))
	{
		//need to be able to override this anim
		pm->ps->torsoAnimTimer = 0;
	}
	if (PM_LockedAnim(pm->ps->legsAnim))
	{
		//need to be able to override this anim
		pm->ps->legsAnimTimer = 0;
	}
	PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
	pm->ps->saberMove = pm->ps->saberBounceMove = LS_READY; //don't finish whatever saber anim you may have been in
	pm->ps->saberBlocked = BLOCKED_NONE;
	return qtrue;
}

extern qboolean PM_GoingToAttackDown(const playerState_t* ps);

// Check if we should perform a roll getup from a knockdown state.
// Returns qtrue if a roll getup is started, qfalse otherwise.
static qboolean PM_CheckRollGetup(void)
{
	// Only valid from specific knockdown / slapdown / released animations
	if (pm->ps->legsAnim == BOTH_KNOCKDOWN1
		|| pm->ps->legsAnim == BOTH_KNOCKDOWN2
		|| pm->ps->legsAnim == BOTH_KNOCKDOWN3
		|| pm->ps->legsAnim == BOTH_KNOCKDOWN4
		|| pm->ps->legsAnim == BOTH_KNOCKDOWN5
		|| pm->ps->legsAnim == BOTH_SLAPDOWNRIGHT
		|| pm->ps->legsAnim == BOTH_SLAPDOWNLEFT
		|| pm->ps->legsAnim == BOTH_LK_DL_ST_T_SB_1_L
		|| pm->ps->legsAnim == BOTH_PLAYER_PA_3_FLY
		|| pm->ps->legsAnim == BOTH_RELEASED)
	{
		// lying on back or front

		// Player: must be client or controlled by player and pressing move with some levitation
		const qboolean isPlayerOrControlled =
			(pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

		const qboolean playerMoveInput =
			((pm->cmd.rightmove != 0) || ((pm->cmd.forwardmove != 0) && pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0)) ? qtrue : qfalse;

		// NPC: various conditions about fatigue, enemy, rank, etc.
		const qboolean npcCanRoll =
			(pm->ps->clientNum >= MAX_CLIENTS &&
				!PM_ControlledByPlayer() &&
				pm->gent &&
				pm->gent->NPC &&
				pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 &&
				!(pm->ps->userInt3 & (1 << FLAG_FATIGUED)) &&
				pm->gent->enemy &&
				pm->gent->enemy->client &&
				pm->gent->enemy->enemy == pm->gent &&
				(PM_GoingToAttackDown(&pm->gent->enemy->client->ps) || !Q_irand(0, 2)) &&
				((pm->gent->client && pm->gent->client->NPC_class == CLASS_ALORA) ||
					(Q_irand(0, RANK_CAPTAIN) < pm->gent->NPC->rank))) ? qtrue : qfalse;

		if ((isPlayerOrControlled == qtrue && playerMoveInput == qtrue) || npcCanRoll == qtrue)
		{
			// roll away!
			int anim = 0;
			qboolean force_get_up = qfalse;

			const qboolean onFront =
				(pm->ps->legsAnim == BOTH_KNOCKDOWN3 ||
					pm->ps->legsAnim == BOTH_KNOCKDOWN5 ||
					pm->ps->legsAnim == BOTH_SLAPDOWNRIGHT ||
					pm->ps->legsAnim == BOTH_SLAPDOWNLEFT ||
					pm->ps->legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
				? qtrue : qfalse;

			// Choose roll direction based on input
			if (pm->cmd.forwardmove > 0)
			{
				anim = (onFront == qtrue) ? BOTH_GETUP_FROLL_F : BOTH_GETUP_BROLL_F;
				force_get_up = qtrue;
			}
			else if (pm->cmd.forwardmove < 0)
			{
				anim = (onFront == qtrue) ? BOTH_GETUP_FROLL_B : BOTH_GETUP_BROLL_B;
				force_get_up = qtrue;
			}
			else if (pm->cmd.rightmove > 0)
			{
				anim = (onFront == qtrue) ? BOTH_GETUP_FROLL_R : BOTH_GETUP_BROLL_R;
			}
			else if (pm->cmd.rightmove < 0)
			{
				anim = (onFront == qtrue) ? BOTH_GETUP_FROLL_L : BOTH_GETUP_BROLL_L;
			}
			else
			{
				// No input: random roll direction
				anim = (onFront == qtrue)
					? Q_irand(BOTH_GETUP_FROLL_B, BOTH_GETUP_FROLL_R)
					: Q_irand(BOTH_GETUP_BROLL_B, BOTH_GETUP_BROLL_R);
			}

			// NPC safety check: ensure roll direction is safe
			if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
			{
				if (!G_CheckRollSafety(pm->gent, anim, 64))
				{
					// oops, try other one
					if (onFront == qtrue)
					{
						if (anim == BOTH_GETUP_FROLL_R)
						{
							anim = BOTH_GETUP_FROLL_L;
						}
						else if (anim == BOTH_GETUP_FROLL_F)
						{
							anim = BOTH_GETUP_FROLL_B;
						}
						else if (anim == BOTH_GETUP_FROLL_B)
						{
							anim = BOTH_GETUP_FROLL_F;
						}
						else
						{
							anim = BOTH_GETUP_FROLL_L;
						}

						if (!G_CheckRollSafety(pm->gent, anim, 64))
						{
							// neither side is clear, screw it
							return qfalse;
						}
					}
					else
					{
						if (anim == BOTH_GETUP_BROLL_R)
						{
							anim = BOTH_GETUP_BROLL_L;
						}
						else if (anim == BOTH_GETUP_BROLL_F)
						{
							anim = BOTH_GETUP_BROLL_B;
						}
						else if (anim == BOTH_GETUP_FROLL_B)
						{
							anim = BOTH_GETUP_BROLL_F;
						}
						else
						{
							anim = BOTH_GETUP_BROLL_L;
						}

						if (!G_CheckRollSafety(pm->gent, anim, 64))
						{
							// neither side is clear, screw it
							return qfalse;
						}
					}
				}
			}

			// Clear movement input so we don't keep sliding
			pm->cmd.rightmove = 0;
			pm->cmd.forwardmove = 0;

			// Need to be able to override locked anims
			if (PM_LockedAnim(pm->ps->torsoAnim))
			{
				pm->ps->torsoAnimTimer = 0;
			}
			if (PM_LockedAnim(pm->ps->legsAnim))
			{
				pm->ps->legsAnimTimer = 0;
			}

			// Apply roll getup animation
			PM_SetAnim(pm, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);

			// Don't attack until near end of this anim
			pm->ps->weaponTime = pm->ps->torsoAnimTimer - 300;

			// Reset saber state
			pm->ps->saberMove = LS_READY;
			pm->ps->saberBounceMove = LS_READY;
			pm->ps->saberBlocked = BLOCKED_NONE;

			if (force_get_up == qtrue)
			{
				// Optional combat bark for enemies
				if (pm->gent &&
					pm->gent->client &&
					pm->gent->client->playerTeam == TEAM_ENEMY &&
					pm->gent->NPC &&
					pm->gent->NPC->blockedSpeechDebounceTime < level.time &&
					!Q_irand(0, 1))
				{
					PM_AddEvent(Q_irand(EV_COMBAT1, EV_COMBAT3));
					pm->gent->NPC->blockedSpeechDebounceTime = level.time + 1000;
				}

				// Force jump sound, NULL-safe
				if (pm->gent && pm->gent->client)
				{
					const qboolean lowLevelJump = (pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3) ? qtrue : qfalse;

					if (lowLevelJump == qtrue)
					{
						// short burst
						G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
					}
					else
					{
						// holding it
						G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
					}
				}

				// launch off ground? ensure weaponTime is cleared
				pm->ps->weaponTime = 300;
			}

			return qtrue;
		}
	}

	return qfalse;
}

extern int G_MinGetUpTime(gentity_t* ent);

extern cvar_t* g_npcQuickGetUp;
constexpr int QUICK_GETUP_MIN_DOWN_TIME = 1200; //item 319: least time in a knockdown before a quick getup (the fall)
constexpr int QUICK_GETUP_MIN_FLOOR_TIME = 300; //item 319: least time left on the floor after the cut
//item 319: Force powers that make an NPC a Force user. Force jump (levitation) and the saber skills don't count:
//many gunner NPC files give force jump only so the AI can jump
constexpr int QUICK_GETUP_FORCE_USER_POWERS = ~(1 << FP_LEVITATION | 1 << FP_SABER_OFFENSE | 1 << FP_SABER_DEFENSE | 1 << FP_SABERTHROW);

qboolean PM_GettingUpFromKnockDown(const float standheight, const float crouchheight)
{
	const int legs_anim = pm->ps->legsAnim;

	if (legs_anim == BOTH_KNOCKDOWN1
		|| legs_anim == BOTH_KNOCKDOWN2
		|| legs_anim == BOTH_KNOCKDOWN3
		|| legs_anim == BOTH_KNOCKDOWN4
		|| legs_anim == BOTH_KNOCKDOWN5
		|| legs_anim == BOTH_SLAPDOWNRIGHT
		|| legs_anim == BOTH_SLAPDOWNLEFT
		|| legs_anim == BOTH_PLAYER_PA_3_FLY
		|| legs_anim == BOTH_LK_DL_ST_T_SB_1_L
		|| legs_anim == BOTH_RELEASED)
	{
		//in a knockdown
		const int min_time_left = G_MinGetUpTime(pm->gent);

		// Item 319 (DH 2026-11-10): gunners and other non-Force NPCs get up 1-2 s sooner after a knockdown (random
		// each time), so they don't lie on the floor waiting. Cut once per knockdown, never into the fall: at least
		// QUICK_GETUP_MIN_DOWN_TIME in the knockdown in all. Force users (any power but force jump / saber skills),
		// saber users and the player keep the full knockdown. g_npcQuickGetUp 0 = old behaviour, 2 = debug print.
		if (g_npcQuickGetUp && g_npcQuickGetUp->integer
			&& pm->gent && pm->gent->client && pm->gent->NPC
			&& pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()
			&& (legs_anim == BOTH_KNOCKDOWN1
				|| legs_anim == BOTH_KNOCKDOWN2
				|| legs_anim == BOTH_KNOCKDOWN3
				|| legs_anim == BOTH_KNOCKDOWN4
				|| legs_anim == BOTH_KNOCKDOWN5
				|| legs_anim == BOTH_SLAPDOWNRIGHT
				|| legs_anim == BOTH_SLAPDOWNLEFT)
			&& pm->ps->legsAnimTimer > 0
			&& (!TIMER_Exists(pm->gent, "quickGetUp") || TIMER_Done2(pm->gent, "quickGetUp", qtrue)))
		{
			const int old_timer = pm->ps->legsAnimTimer;
			const qboolean force_user = (pm->ps->weapon == WP_SABER
				|| (pm->ps->forcePowersKnown & QUICK_GETUP_FORCE_USER_POWERS) != 0) ? qtrue : qfalse;

			if (!force_user && pm->gent->health > 0)
			{
				const int anim_length = PM_AnimLength(pm->gent->client->clientInfo.animFileIndex, static_cast<animNumber_t>(legs_anim));
				const int time_down = anim_length - old_timer;
				int min_timer = QUICK_GETUP_MIN_DOWN_TIME - time_down;
				if (min_timer < QUICK_GETUP_MIN_FLOOR_TIME)
				{
					min_timer = QUICK_GETUP_MIN_FLOOR_TIME;
				}
				int new_timer = old_timer - Q_irand(1000, 2000);
				if (new_timer < min_timer)
				{
					new_timer = min_timer;
				}
				if (new_timer < old_timer)
				{
					if (pm->ps->torsoAnim == legs_anim)
					{
						pm->ps->torsoAnimTimer = new_timer;
					}
					pm->ps->legsAnimTimer = new_timer;
				}
			}
			if (g_npcQuickGetUp->integer > 1)
			{
				gi.Printf("quick getup: %s anim %d timer %d -> %d (force user %d, powers 0x%x, weapon %d, on ground %d)\n",
					pm->gent->NPC_type ? pm->gent->NPC_type : "?", legs_anim, old_timer, pm->ps->legsAnimTimer,
					static_cast<int>(force_user), static_cast<unsigned>(pm->ps->forcePowersKnown), pm->ps->weapon, pm->ps->groundEntityNum != ENTITYNUM_NONE ? 1 : 0);
			}
			//don't look at this knockdown again
			TIMER_Set(pm->gent, "quickGetUp", pm->ps->legsAnimTimer + 1000);
		}

		if (pm->ps->legsAnimTimer <= min_time_left)
		{
			//if only a quarter of a second left, allow roll-aways
			if (PM_CheckRollGetup())
			{
				pm->cmd.rightmove = pm->cmd.forwardmove = 0;
				return qtrue;
			}
		}

		if (TIMER_Exists(pm->gent, "noGetUpStraight"))
		{
			if (!TIMER_Done2(pm->gent, "noGetUpStraight", qtrue))
			{
				//not allowed to do straight get-ups for another few seconds
				if (pm->ps->legsAnimTimer <= min_time_left)
				{
					//hold it for a bit
					pm->ps->legsAnimTimer = min_time_left + 1;
				}
			}
		}
		if (!pm->ps->legsAnimTimer
			|| pm->ps->legsAnimTimer <= min_time_left
			&& (pm->cmd.upmove > 0 || pm->gent && pm->gent->client && pm->gent->client->NPC_class ==
				CLASS_ALORA))
		{
			if (pm->cmd.upmove < 0)
			{
				return PM_CrouchGetup(crouchheight);
			}
			trace_t trace;
			// try to stand up
			pm->maxs[2] = standheight;
			pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, pm->ps->origin, pm->ps->clientNum, pm->tracemask,
				static_cast<EG2_Collision>(0), 0);

			if (!trace.allsolid)
			{
				//stand up
				int anim = BOTH_GETUP1;
				qboolean force_get_up = qfalse;
				pm->maxs[2] = standheight;
				pm->ps->viewheight = standheight + STANDARD_VIEWHEIGHT_OFFSET;
				switch (pm->ps->legsAnim)
				{
				case BOTH_KNOCKDOWN1_MD9:
				case BOTH_KNOCKDOWN1:
					if (pm->ps->clientNum && pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 || (pm->ps->
						clientNum < MAX_CLIENTS || PM_ControlledByPlayer() && !(pm->ps->userInt3 & 1 <<
							FLAG_FATIGUED))
						&& pm->cmd.upmove > 0
						&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0)
					{
						anim = Q_irand(BOTH_FORCE_GETUP_B1, BOTH_FORCE_GETUP_B6);
						//NOTE: BOTH_FORCE_GETUP_B5 takes soe steps forward at end
						force_get_up = qtrue;
					}
					else
					{
						anim = BOTH_GETUP1;
					}
					break;
				case BOTH_KNOCKDOWN2_MD9:
				case BOTH_KNOCKDOWN2:
				case BOTH_PLAYER_PA_3_FLY:
					if (pm->ps->clientNum && pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 || (pm->ps->
						clientNum < MAX_CLIENTS || PM_ControlledByPlayer() && !(pm->ps->userInt3 & 1 <<
							FLAG_FATIGUED))
						&& pm->cmd.upmove > 0
						&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0)
					{
						anim = Q_irand(BOTH_FORCE_GETUP_B1, BOTH_FORCE_GETUP_B6);
						//NOTE: BOTH_FORCE_GETUP_B5 takes soe steps forward at end
						force_get_up = qtrue;
					}
					else
					{
						anim = BOTH_GETUP2;
					}
					break;
				case BOTH_KNOCKDOWN3_MD9:
				case BOTH_KNOCKDOWN3:
					if (pm->ps->clientNum && pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 || (pm->ps->
						clientNum < MAX_CLIENTS || PM_ControlledByPlayer() && !(pm->ps->userInt3 & 1 <<
							FLAG_FATIGUED))
						&& pm->cmd.upmove > 0
						&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0)
					{
						anim = Q_irand(BOTH_FORCE_GETUP_F1, BOTH_FORCE_GETUP_F2);
						force_get_up = qtrue;
					}
					else
					{
						anim = BOTH_GETUP3;
					}
					break;
				case BOTH_KNOCKDOWN4_MD9:
				case BOTH_KNOCKDOWN4:
				case BOTH_RELEASED:
					if (pm->ps->clientNum && pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 || (pm->ps->
						clientNum < MAX_CLIENTS || PM_ControlledByPlayer() && !(pm->ps->userInt3 & 1 <<
							FLAG_FATIGUED))
						&& pm->cmd.upmove > 0
						&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0)
					{
						anim = Q_irand(BOTH_FORCE_GETUP_B1, BOTH_FORCE_GETUP_B6);
						//NOTE: BOTH_FORCE_GETUP_B5 takes soe steps forward at end
						force_get_up = qtrue;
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
					if (pm->ps->clientNum && pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 || (pm->ps->
						clientNum < MAX_CLIENTS || PM_ControlledByPlayer() && !(pm->ps->userInt3 & 1 <<
							FLAG_FATIGUED))
						&& pm->cmd.upmove > 0
						&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0)
					{
						anim = Q_irand(BOTH_FORCE_GETUP_F1, BOTH_FORCE_GETUP_F2);
						force_get_up = qtrue;
					}
					else
					{
						anim = BOTH_GETUP5;
					}
					break;
				default:;
				}
				if (force_get_up)
				{
					if (pm->gent &&
						pm->gent->client &&
						pm->gent->client->playerTeam == TEAM_ENEMY &&
						pm->gent->NPC &&
						pm->gent->NPC->blockedSpeechDebounceTime < level.time &&
						!Q_irand(0, 1))
					{
						PM_AddEvent(Q_irand(EV_COMBAT1, EV_COMBAT3));
						pm->gent->NPC->blockedSpeechDebounceTime = level.time + 1000;
					}

					if (pm->gent &&
						pm->gent->client &&   // REQUIRED
						pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
					{
						//short burst
						G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
					}
					else
					{
						//holding it
						G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
					}
					//launch off ground?
					pm->ps->weaponTime = 300; //just to make sure it's cleared
				}
				if (PM_LockedAnim(pm->ps->torsoAnim))
				{
					//need to be able to override this anim
					pm->ps->torsoAnimTimer = 0;
				}
				if (PM_LockedAnim(pm->ps->legsAnim))
				{
					//need to be able to override this anim
					pm->ps->legsAnimTimer = 0;
				}
				PM_SetAnim(pm, SETANIM_BOTH, anim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
				pm->ps->saberMove = pm->ps->saberBounceMove = LS_READY;
				//don't finish whatever saber anim you may have been in
				pm->ps->saberBlocked = BLOCKED_NONE;
				return qtrue;
			}
			return PM_CrouchGetup(crouchheight);
		}
		if (pm->ps->legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
		{
			PM_CmdForRoll(pm->ps, &pm->cmd);
		}
		else
		{
			pm->cmd.rightmove = pm->cmd.forwardmove = 0;
		}
	}
	return qfalse;
}

void PM_CmdForRoll(playerState_t* ps, usercmd_t* p_Cmd)
{
	// Check the argument, not the global pm (stale outside Pmove, e.g. when called from ClientThink).
	if (!ps)
	{
		return;
	}

	switch (ps->legsAnim)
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
		//NOTE: speed is 400
		break;

	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP_FROLL_R:
		if (ps->legsAnimTimer <= 250)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = 0;
			p_Cmd->rightmove = 48;
			//NOTE: speed is 400
		}
		break;

	case BOTH_GETUP_BROLL_L:
		p_Cmd->forwardmove = 0;
		p_Cmd->rightmove = -48;
		//NOTE: speed is 400
		break;

	case BOTH_GETUP_FROLL_L:
		if (ps->legsAnimTimer <= 250)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = 0;
			p_Cmd->rightmove = -48;
			//NOTE: speed is 400
		}
		break;

	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_BROLL_B:
		if (ps->torsoAnimTimer <= 250)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else if (PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ps->legsAnim)) - ps->torsoAnimTimer < 350)
		{
			//beginning of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			//FIXME: ramp down over length of anim
			p_Cmd->forwardmove = -64;
			p_Cmd->rightmove = 0;
			//NOTE: speed is 400
		}
		break;

	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_B:
		if (ps->torsoAnimTimer <= 100)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else if (PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ps->legsAnim)) - ps->torsoAnimTimer < 200)
		{
			//beginning of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			//FIXME: ramp down over length of anim
			p_Cmd->forwardmove = -64;
			p_Cmd->rightmove = 0;
			//NOTE: speed is 400
		}
		break;

	case BOTH_GETUP_BROLL_F:
		if (ps->torsoAnimTimer <= 550)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else if (PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ps->legsAnim)) - ps->torsoAnimTimer < 150)
		{
			//beginning of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			p_Cmd->forwardmove = 64;
			p_Cmd->rightmove = 0;
			//NOTE: speed is 400
		}
		break;

	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_F:
		if (ps->torsoAnimTimer <= 100)
		{
			//end of anim
			p_Cmd->forwardmove = p_Cmd->rightmove = 0;
		}
		else
		{
			//FIXME: ramp down over length of anim
			p_Cmd->forwardmove = 64;
			p_Cmd->rightmove = 0;
			//NOTE: speed is 400
		}
		break;
	case BOTH_LK_DL_ST_T_SB_1_L:
		//kicked backwards
		if (ps->legsAnimTimer < 3050 //at least 10 frames in
			&& ps->legsAnimTimer > 550) //at least 6 frames from end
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

qboolean PM_InRollIgnoreTimer(const playerState_t* ps)
{
	// Check the argument, not the global pm (stale outside Pmove, e.g. when called from ClientThink).
	if (!ps)
	{
		return qfalse;
	}

	switch (ps->legsAnim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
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

qboolean PM_InRoll(const playerState_t* ps)
{
	// Check the argument, not the global pm: this is also called outside Pmove (e.g. G_CheckClampUcmd),
	// where pm still points at a finished Pmove's stack frame.
	if (!ps)
	{
		return qfalse;
	}
	if (ps->legsAnimTimer && PM_InRollIgnoreTimer(ps))
	{
		return qtrue;
	}

	return qfalse;
}

qboolean PM_CrouchAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SIT1: //# Normal chair sit.
	case BOTH_SIT2: //# Lotus position.
	case BOTH_SIT3: //# Sitting in tired position: elbows on knees
	case BOTH_CROUCH1: //# Transition from standing to crouch
	case BOTH_CROUCH1IDLE: //# Crouching idle
	case BOTH_CROUCH1WALK: //# Walking while crouched
	case BOTH_CROUCH1WALKBACK: //# Walking while crouched
	case BOTH_CROUCH2: //# Transition from standing to crouch
	case BOTH_CROUCH2TOSTAND1: //# going from crouch2 to stand1
	case BOTH_CROUCH3: //# Desann crouching down to Kyle (cin 9)
	case BOTH_KNEES1: //# Tavion on her knees
	case BOTH_CROUCHATTACKBACK1: //FIXME: not if in middle of anim?
	case BOTH_ROLL_STAB:
	case BOTH_STAND_TO_KNEEL:
	case BOTH_KNEEL_TO_STAND:
	case BOTH_TURNCROUCH1:
	case BOTH_CROUCH4:
	case BOTH_KNEES2: //# Tavion on her knees looking down
	case BOTH_KNEES2TO1: //# Transition of KNEES2 to KNEES1
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_CrouchingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_CROUCH1: //# Transition from standing to crouch
	case BOTH_CROUCH2: //# Transition from standing to crouch
	case BOTH_CROUCH1IDLE: //# Crouching idle
	case BOTH_CROUCH1WALK: //# Walking while crouched
	case BOTH_CROUCH1WALKBACK: //# Walking while crouched
	case BOTH_CROUCH2TOSTAND1: //# going from crouch2 to stand1
	case BOTH_CROUCH3: //# Desann crouching down to Kyle (cin 9)
	case BOTH_CROUCHATTACKBACK1: //FIXME: not if in middle of anim?
	case BOTH_TURNCROUCH1:
	case BOTH_CROUCH4:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_PainAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_PAIN19:
	case BOTH_PAIN1: //# First take pain anim
	case BOTH_PAIN2: //# Second take pain anim
	case BOTH_PAIN3: //# Third take pain anim
	case BOTH_PAIN4: //# Fourth take pain anim
	case BOTH_PAIN5: //# Fifth take pain anim - from behind
	case BOTH_PAIN6: //# Sixth take pain anim - from behind
	case BOTH_PAIN7: //# Seventh take pain anim - from behind
	case BOTH_PAIN8: //# Eigth take pain anim - from behind
	case BOTH_PAIN9: //#
	case BOTH_PAIN10: //#
	case BOTH_PAIN11: //#
	case BOTH_PAIN12: //#
	case BOTH_PAIN13: //#
	case BOTH_PAIN14: //#
	case BOTH_PAIN15: //#
	case BOTH_PAIN16: //#
	case BOTH_PAIN17: //#
	case BOTH_PAIN18: //#
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_EvasionHoldAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DODGE_HOLD_FL:
	case BOTH_DODGE_HOLD_FR:
	case BOTH_DODGE_HOLD_BL:
	case BOTH_DODGE_HOLD_BR:
	case BOTH_DODGE_HOLD_L:
	case BOTH_DODGE_HOLD_R:
	case BOTH_HOP_L: //# lean-dodge left
	case BOTH_HOP_R: //# lean-dodge right
	case BOTH_CROUCHDODGE: //# lean-dodge right
	case BOTH_DODGE_B:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_EvasionAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DODGE_FL: //# lean-dodge forward left
	case BOTH_DODGE_FR: //# lean-dodge forward right
	case BOTH_DODGE_BL: //# lean-dodge backwards left
	case BOTH_DODGE_BR: //# lean-dodge backwards right
	case BOTH_DODGE_L: //# lean-dodge left
	case BOTH_DODGE_R: //# lean-dodge right
	case BOTH_HOP_L: //# lean-dodge left
	case BOTH_HOP_R: //# lean-dodge right
	case BOTH_CROUCHDODGE: //# lean-dodge right
	case BOTH_DODGE_B:
		return qtrue;
	default:
		return PM_EvasionHoldAnim(anim);
	}
	//return qfalse;
}

qboolean PM_DodgeHoldAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DODGE_HOLD_FL:
	case BOTH_DODGE_HOLD_FR:
	case BOTH_DODGE_HOLD_BL:
	case BOTH_DODGE_HOLD_BR:
	case BOTH_DODGE_HOLD_L:
	case BOTH_DODGE_HOLD_R:
	case BOTH_CROUCHDODGE:
	case BOTH_DODGE_B:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_DodgeAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DASH_L_GALEN:
	case BOTH_DASH_R_GALEN:
	case BOTH_DODGE_FL: //# lean-dodge forward left
	case BOTH_DODGE_FR: //# lean-dodge forward right
	case BOTH_DODGE_BL: //# lean-dodge backwards left
	case BOTH_DODGE_BR: //# lean-dodge backwards right
	case BOTH_DODGE_L: //# lean-dodge left
	case BOTH_DODGE_R: //# lean-dodge right
	case BOTH_CROUCHDODGE:
	case BOTH_DODGE_B:
	case BOTH_HOP_L:
	case BOTH_HOP_R:
		return qtrue;
	default:
		return PM_DodgeHoldAnim(anim);
	}
}

qboolean PM_BlockHoldAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_BACK_HOLD_L_MD9:
	case BOTH_BLOCK_BACK_HOLD_R_MD9:
	case BOTH_BLOCK_HOLD_FL:
	case BOTH_BLOCK_HOLD_FR:
	case BOTH_BLOCK_HOLD_BL:
	case BOTH_BLOCK_HOLD_BR:
	case BOTH_BLOCK_HOLD_L:
	case BOTH_BLOCK_HOLD_R:
	case BOTH_BLOCK_BACK_HOLD_L:
	case BOTH_BLOCK_BACK_HOLD_R:
	case BOTH_BLOCK_HOLD_L_DUAL:
	case BOTH_BLOCK_HOLD_R_DUAL:
	case BOTH_BLOCK_HOLD_L_STAFF:
	case BOTH_BLOCK_HOLD_R_STAFF:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_BlockAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_L_STAFF_GALEN:
	case BOTH_BLOCK_R_STAFF_GALEN:
	case BOTH_BLOCK_FL:
	case BOTH_BLOCK_FR:
	case BOTH_BLOCK_BL:
	case BOTH_BLOCK_BR:
	case BOTH_BLOCK_L:
	case BOTH_BLOCK_R:
	case BOTH_BLOCK_BACK_L:
	case BOTH_BLOCK_BACK_R:
	case BOTH_BLOCK_L_DUAL:
	case BOTH_BLOCK_R_DUAL:
	case BOTH_BLOCK_L_STAFF:
	case BOTH_BLOCK_R_STAFF:
		return qtrue;
	default:
		return PM_BlockHoldAnim(anim);
	}
}

qboolean PM_BlockHoldDualAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_HOLD_L_DUAL:
	case BOTH_BLOCK_HOLD_R_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_BlockDualAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_L_DUAL:
	case BOTH_BLOCK_R_DUAL:
		return qtrue;
	default:
		return PM_BlockHoldDualAnim(anim);
	}
}

qboolean PM_BlockHoldStaffAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_HOLD_L_STAFF:
	case BOTH_BLOCK_HOLD_R_STAFF:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_BlockStaffAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_L_STAFF_GALEN:
	case BOTH_BLOCK_R_STAFF_GALEN:
	case BOTH_BLOCK_L_STAFF:
	case BOTH_BLOCK_R_STAFF:
		return qtrue;
	default:
		return PM_BlockHoldStaffAnim(anim);
	}
}

//melee kungfu==========================
qboolean PM_MeleeblockHoldAnim(const int anim)
{
	switch (anim)
	{
	case MELEE_STANCE_HOLD_LT:
	case MELEE_STANCE_HOLD_RT:
	case MELEE_STANCE_HOLD_BL:
	case MELEE_STANCE_HOLD_BR:
	case MELEE_STANCE_HOLD_B:
	case MELEE_STANCE_HOLD_T:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_MeleeblockAnim(const int anim)
{
	switch (anim)
	{
	case MELEE_STANCE_LT:
	case MELEE_STANCE_RT:
	case MELEE_STANCE_BL:
	case MELEE_STANCE_BR:
	case MELEE_STANCE_B:
	case MELEE_STANCE_T:
		return qtrue;
	default:
		return PM_MeleeblockHoldAnim(anim);
	}
}

qboolean PM_ForceJumpingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEJUMP1_VADER:
	case BOTH_FORCEJUMP1_PAL:
	case BOTH_FORCELAND1_VADER:
	case BOTH_FORCELAND1_PAL:
	case BOTH_GRAPPLE_PULL:
	case BOTH_FORCEJUMP1: //# Jump - wind-up and leave ground
	case BOTH_FORCEJUMP2: //# Jump - wind-up and leave ground
	case BOTH_FORCEINAIR1: //# In air loop (from jump)
	case BOTH_FORCELAND1: //# Landing (from in air loop)
	case BOTH_FORCEJUMPBACK1: //# Jump backwards - wind-up and leave ground
	case BOTH_FORCEINAIRBACK1: //# In air loop (from jump back)
	case BOTH_FORCELANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_FORCEJUMPLEFT1: //# Jump left - wind-up and leave ground
	case BOTH_FORCEINAIRLEFT1: //# In air loop (from jump left)
	case BOTH_FORCELANDLEFT1: //# Landing left(from in air loop)
	case BOTH_FORCEJUMPRIGHT1: //# Jump right - wind-up and leave ground
	case BOTH_FORCEINAIRRIGHT1: //# In air loop (from jump right)
	case BOTH_FORCELANDRIGHT1: //# Landing right(from in air loop)
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_JumpingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_JUMP1_ANI:
	case BOTH_JUMP1_YODA:
	case BOTH_JUMP1_VADER:
	case BOTH_JUMP1_GALEN:
	case BOTH_JUMP1_MAUL:
	case BOTH_INAIR1_ANI:
	case BOTH_INAIR1_GALEN:
	case BOTH_LAND1_ANI:
	case BOTH_LAND1_YODA:
	case BOTH_LAND1_VADER:
	case BOTH_LAND1_GALEN:
	case BOTH_LAND1_MAUL:
	case BOTH_INAIRLEFT1_GALEN:
	case BOTH_INAIRRIGHT1_GALEN:
	case BOTH_INAIRBACK1_MD9:
	case BOTH_INAIRLEFT1_MD9:
	case BOTH_INAIRRIGHT1_MD9:
	case BOTH_JUMP2_MD9:
	case BOTH_JUMP1: //# Jump - wind-up and leave ground
	case BOTH_JUMP2: //# Jump - wind-up and leave ground
	case BOTH_INAIR1: //# In air loop (from jump)
	case BOTH_LAND1: //# Landing (from in air loop)
	case BOTH_LAND2: //# Landing Hard (from a great height)
	case BOTH_JUMPBACK1: //# Jump backwards - wind-up and leave ground
	case BOTH_INAIRBACK1: //# In air loop (from jump back)
	case BOTH_LANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_JUMPLEFT1: //# Jump left - wind-up and leave ground
	case BOTH_INAIRLEFT1: //# In air loop (from jump left)
	case BOTH_LANDLEFT1: //# Landing left(from in air loop)
	case BOTH_JUMPRIGHT1: //# Jump right - wind-up and leave ground
	case BOTH_INAIRRIGHT1: //# In air loop (from jump right)
	case BOTH_LANDRIGHT1: //# Landing right(from in air loop)
		return qtrue;
	default:
		if (PM_InAirKickingAnim(anim))
		{
			return qtrue;
		}
		return PM_ForceJumpingAnim(anim);
	}
}

qboolean PM_LandingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LAND1_ANI:
	case BOTH_LAND1_YODA:
	case BOTH_LAND1_VADER:
	case BOTH_LAND1_GALEN:
	case BOTH_LAND1_MAUL:
	case BOTH_FORCELAND1_VADER:
	case BOTH_FORCELAND1_PAL:
	case BOTH_LAND1: //# Landing (from in air loop)
	case BOTH_LAND2: //# Landing Hard (from a great height)
	case BOTH_LANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_LANDLEFT1: //# Landing left(from in air loop)
	case BOTH_LANDRIGHT1: //# Landing right(from in air loop)
	case BOTH_FORCELAND1: //# Landing (from in air loop)
	case BOTH_FORCELANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_FORCELANDLEFT1: //# Landing left(from in air loop)
	case BOTH_FORCELANDRIGHT1: //# Landing right(from in air loop)
	case BOTH_FORCELONGLEAP_LAND: //# Landing right(from in air loop)
	case BOTH_FORCEJUMPDASH_LAND:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_FlippingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FLIP_B_ANI:
	case BOTH_FLIP_B_GALEN:
	case BOTH_FLIP_F_ANI:
	case BOTH_FLIP_F_GALEN:
	case BOTH_FLIP_L_ANI:
	case BOTH_FLIP_L_GALEN:
	case BOTH_FLIP_R_ANI:
	case BOTH_FLIP_R_GALEN:
	case BOTH_ARIAL_LEFT_MD9:
	case BOTH_ARIAL_RIGHT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FLIP_B_MD9:
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_ALORA_FLIP_2_MD2_MD9:
	case BOTH_ALORA_FLIP_B_MD2_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_FLIP_F: //# Flip forward
	case BOTH_FLIP_B: //# Flip backwards
	case BOTH_FLIP_L: //# Flip left
	case BOTH_FLIP_R: //# Flip right
	case BOTH_ALORA_FLIP_1_MD2:
	case BOTH_ALORA_FLIP_2_MD2:
	case BOTH_ALORA_FLIP_3_MD2:
	case BOTH_ALORA_FLIP_1:
	case BOTH_ALORA_FLIP_2:
	case BOTH_ALORA_FLIP_3:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_ALORA_FLIP_B_MD2:
	case BOTH_ALORA_FLIP_B:
		//Not really flips, but...
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_LEFT:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_LEFT_STOP:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_FORCEWALLRUNFLIP_END:
	case BOTH_FORCEWALLRUNFLIP_ALT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_A7_SOULCAL:
		return qtrue;
	default:;
	}
	return qfalse;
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
	case BOTH_WALK2: //# Normal walk with saber
	case BOTH_WALK2B:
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

qboolean PM_BoltBlockingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_P7_S1_B__GALEN:
	case BOTH_P6_S1_B__GALEN:
	case BOTH_P1_S1_B__GALEN:
	case BOTH_R7_TR_S7_GALEN:
	case BOTH_R7_TL_S7_GALEN:
	case BOTH_R1_TR_S1:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_DOOKU:
	case BOTH_B1_BL____MD9:
	case BOTH_B1_BR____MD9:
	case BOTH_K1_S1_T__MD9:
	case BOTH_K6_S6_T__MD9:
	case BOTH_K7_S7_T__MD9:
	case BOTH_R7_TL_S7_MD9:
	case BOTH_R7_TR_S7_MD9:
	case BOTH_P6_S1_B1__MD9:
	case BOTH_P7_S1_B_:
	case BOTH_P7_S1_B1_:
	case BOTH_P6_S1_B_:
	case BOTH_P6_S1_B1_:
	case BOTH_P1_S1_B_:
	case BOTH_P1_S1_B1_:
	case BOTH_R7_TR_S7:
	case BOTH_R6_TR_S6:
	case BOTH_R2_TR_S1:
	case BOTH_R7_TL_S7:
	case BOTH_R6_TL_S6:
	case BOTH_R1_TL_S1:
	case BOTH_K7_S7_T_:
	case BOTH_K6_S6_T_:
	case BOTH_K1_S1_T_:
		//
	case BOTH_B7_TR___:
	case BOTH_B6_TR___:
	case BOTH_K1_S1_TR_ALT:
	case BOTH_B7_TL___:
	case BOTH_B6_TL___:
	case BOTH_K1_S1_TL_ALT:
	case BOTH_B7_BR___:
	case BOTH_B6_BR___:
	case BOTH_B1_BR___:
	case BOTH_B7_BL___:
	case BOTH_B6_BL___:
	case BOTH_B1_BL___:
		//
	case BOTH_V7_T__S7:
	case BOTH_V6_T__S6:
	case BOTH_V1_T__S1:
	case BOTH_V7_TR_S7:
	case BOTH_V6_TR_S6:
	case BOTH_V1_TR_S1:
	case BOTH_V7_TL_S7:
	case BOTH_V6_TL_S6:
	case BOTH_V1_TL_S1:
	case BOTH_V7_BR_S7:
	case BOTH_V6_BR_S6:
	case BOTH_V1_BR_S1:
	case BOTH_V7_BL_S7:
	case BOTH_V6_BL_S6:
	case BOTH_V1_BL_S1:
		//New Bolt block anims
	case BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_BACKHAND_TOP_LEFT:
	case BOTH_BOLT_BLOCK_BACKHAND_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_BACKHAND_TOP_RIGHT:
		//
	case BOTH_BOLT_BLOCK_DUAL_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_DUAL_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_DUAL_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_DUAL_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_DUAL_TOP_LEFT:
	case BOTH_BOLT_BLOCK_DUAL_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_DUAL_TOP_RIGHT:
		//
	case BOTH_BOLT_BLOCK_STAFF_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_STAFF_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_STAFF_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_STAFF_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_STAFF_TOP_LEFT:
	case BOTH_BOLT_BLOCK_STAFF_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_STAFF_TOP_RIGHT:
		//
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT:
		//
	case BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_TWO_HAND_TOP_LEFT:
	case BOTH_BOLT_BLOCK_TWO_HAND_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_TWO_HAND_TOP_RIGHT:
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

qboolean PM_LeapingSaberAnim(const int anim)
{
	switch (anim)
	{
		//level 7
	case BOTH_T7_BR_TL:
	case BOTH_T7__L_BR:
	case BOTH_T7__L__R:
	case BOTH_T7_BL_BR:
	case BOTH_T7_BL__R:
	case BOTH_T7_BL_TR:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SpinningSaberAnim(const int anim)
{
	switch (anim)
	{
		//level 1 - FIXME: level 1 will have *no* spins
	case BOTH_T5__R__L_YODA:
	case BOTH_T5_BR_TL_YODA:
	case BOTH_T5_TL_BR_YODA:
	case BOTH_T5__L__R_YODA:
	case BOTH_T5_BL__R_YODA:
	case BOTH_T5_BL_TR_YODA:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_T1_BL_TR_MD9:
	case BOTH_T1_BL__R_MD9:
	case BOTH_T1_BR_TL_MD9:
	case BOTH_T1_TL_BR_MD9:
	case BOTH_T1_TR_BL_MD9:
	case BOTH_T1__L_BR_MD9:
	case BOTH_T1__L__R_MD9:
	case BOTH_T1__R__L_MD9:
	case BOTH_T6_BL_TR_MD9:
	case BOTH_T6_BL__R_MD9:
	case BOTH_T6__L_TR_MD9:
	case BOTH_T6__L__R_MD9:
	case BOTH_T6__R__L_MD9:
	case BOTH_T1_BR_BL:
	case BOTH_T1__R__L:
	case BOTH_T1__R_BL:
	case BOTH_T1_TR_BL:
	case BOTH_T1_BR_TL:
	case BOTH_T1_BR__L:
	case BOTH_T1_TL_BR:
	case BOTH_T1__L_BR:
	case BOTH_T1__L__R:
	case BOTH_T1_BL_BR:
	case BOTH_T1_BL__R:
	case BOTH_T1_BL_TR:
		//level 2
	case BOTH_T2_BR__L:
	case BOTH_T2_BR_BL:
	case BOTH_T2__R_BL:
	case BOTH_T2__L_BR:
	case BOTH_T2_BL_BR:
	case BOTH_T2_BL__R:
		//level 3
	case BOTH_T3_BR__L:
	case BOTH_T3_BR_BL:
	case BOTH_T3__R_BL:
	case BOTH_T3__L_BR:
	case BOTH_T3_BL_BR:
	case BOTH_T3_BL__R:
		//level 4
	case BOTH_T4_BR__L:
	case BOTH_T4_BR_BL:
	case BOTH_T4__R_BL:
	case BOTH_T4__L_BR:
	case BOTH_T4_BL_BR:
	case BOTH_T4_BL__R:
		//level 5
	case BOTH_T5_BR_BL:
	case BOTH_T5__R__L:
	case BOTH_T5__R_BL:
	case BOTH_T5_TR_BL:
	case BOTH_T5_BR_TL:
	case BOTH_T5_BR__L:
	case BOTH_T5_TL_BR:
	case BOTH_T5__L_BR:
	case BOTH_T5__L__R:
	case BOTH_T5_BL_BR:
	case BOTH_T5_BL__R:
	case BOTH_T5_BL_TR:
		//level 6
	case BOTH_T6_BR_TL:
	case BOTH_T6__R_TL:
	case BOTH_T6__R__L:
	case BOTH_T6__R_BL:
	case BOTH_T6_TR_TL:
	case BOTH_T6_TR__L:
	case BOTH_T6_TR_BL:
	case BOTH_T6_T__TL:
	case BOTH_T6_T__BL:
	case BOTH_T6_TL_BR:
	case BOTH_T6__L_BR:
	case BOTH_T6__L__R:
	case BOTH_T6_TL__R:
	case BOTH_T6_TL_TR:
	case BOTH_T6__L_TR:
	case BOTH_T6__L_T_:
	case BOTH_T6_BL_T_:
	case BOTH_T6_BR__L:
	case BOTH_T6_BR_BL:
	case BOTH_T6_BL_BR:
	case BOTH_T6_BL__R:
	case BOTH_T6_BL_TR:
		//level 7
	case BOTH_T7_BR_TL:
	case BOTH_T7_BR__L:
	case BOTH_T7_BR_BL:
	case BOTH_T7__R__L:
	case BOTH_T7__R_BL:
	case BOTH_T7_TR__L:
	case BOTH_T7_T___R:
	case BOTH_T7_TL_BR:
	case BOTH_T7__L_BR:
	case BOTH_T7__L__R:
	case BOTH_T7_BL_BR:
	case BOTH_T7_BL__R:
	case BOTH_T7_BL_TR:
	case BOTH_T7_TL_TR:
	case BOTH_T7_T__BR:
	case BOTH_T7__L_TR:
	case BOTH_V7_BL_S7:
		//special
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SpinningAnim(const int anim)
{
	return PM_SpinningSaberAnim(anim);
}

static void PM_AnglesForSlope(const float yaw, const vec3_t slope, vec3_t angles)
{
	vec3_t nvf = {}, ovf = {}, ovr = {}, new_angles = {};

	VectorSet(angles, 0, yaw, 0);
	AngleVectors(angles, ovf, ovr, nullptr);

	vectoangles(slope, new_angles);
	const float pitch = new_angles[PITCH] + 90;
	new_angles[ROLL] = new_angles[PITCH] = 0;

	AngleVectors(new_angles, nvf, nullptr, nullptr);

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
	vec3_t foot_l_org = {}, foot_r_org = {}, foot_l_bot = {}, foot_r_bot = {};
	trace_t trace;
	float diff = 0.0f, interval = 0.0f;
	if (pm->gent->client->NPC_class == CLASS_ATST)
	{
		interval = 10;
	}
	else
	{
		interval = 4; //?
	}

	if (pm->gent->footLBolt == -1 || pm->gent->footRBolt == -1)
	{
		if (p_diff != nullptr)
		{
			*p_diff = 0;
		}
		if (p_interval != nullptr)
		{
			*p_interval = interval;
		}
		return;
	}
#if 1
	for (int i = 0; i < 3; i++)
	{
		if (Q_isnan(pm->gent->client->renderInfo.footLPoint[i])
			|| Q_isnan(pm->gent->client->renderInfo.footRPoint[i]))
		{
			if (p_diff != nullptr)
			{
				*p_diff = 0;
			}
			if (p_interval != nullptr)
			{
				*p_interval = interval;
			}
			return;
		}
	}
#else

	//FIXME: these really should have been gotten on the cgame, but I guess sometimes they're not and we end up with qnan numbers!
	mdxaBone_t	boltMatrix;
	vec3_t		G2Angles = { 0, pm->gent->client->ps.legsYaw, 0 };
	//get the feet
	gi.G2API_GetBoltMatrix(pm->gent->ghoul2, pm->gent->playerModel, pm->gent->footLBolt,
		&boltMatrix, G2Angles, pm->ps->origin, (cg.time ? cg.time : level.time),
		nullptr, pm->gent->s.modelScale);
	gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, pm->gent->client->renderInfo.footLPoint);

	gi.G2API_GetBoltMatrix(pm->gent->ghoul2, pm->gent->playerModel, pm->gent->footRBolt,
		&boltMatrix, G2Angles, pm->ps->origin, (cg.time ? cg.time : level.time),
		nullptr, pm->gent->s.modelScale);
	gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, pm->gent->client->renderInfo.footRPoint);
#endif
	//get these on the cgame and store it, save ourselves a ghoul2 construct skel call
	VectorCopy(pm->gent->client->renderInfo.footLPoint, foot_l_org);
	VectorCopy(pm->gent->client->renderInfo.footRPoint, foot_r_org);

	//step 2: adjust foot tag z height to bottom of bbox+1
	foot_l_org[2] = pm->gent->currentOrigin[2] + pm->gent->mins[2] + 1;
	foot_r_org[2] = pm->gent->currentOrigin[2] + pm->gent->mins[2] + 1;
	VectorSet(foot_l_bot, foot_l_org[0], foot_l_org[1], foot_l_org[2] - interval * 10);
	VectorSet(foot_r_bot, foot_r_org[0], foot_r_org[1], foot_r_org[2] - interval * 10);

	//step 3: trace down from each, find difference
	vec3_t foot_mins = {}, foot_maxs = {};
	vec3_t foot_l_slope = {}, foot_r_slope = {};
	if (pm->gent->client->NPC_class == CLASS_ATST)
	{
		VectorSet(foot_mins, -16, -16, 0);
		VectorSet(foot_maxs, 16, 16, 1);
	}
	else
	{
		VectorSet(foot_mins, -3, -3, 0);
		VectorSet(foot_maxs, 3, 3, 1);
	}

	pm->trace(&trace, foot_l_org, foot_mins, foot_maxs, foot_l_bot, pm->ps->clientNum, pm->tracemask,
		static_cast<EG2_Collision>(0), 0);
	VectorCopy(trace.endpos, foot_l_bot);
	VectorCopy(trace.plane.normal, foot_l_slope);

	pm->trace(&trace, foot_r_org, foot_mins, foot_maxs, foot_r_bot, pm->ps->clientNum, pm->tracemask,
		static_cast<EG2_Collision>(0), 0);
	VectorCopy(trace.endpos, foot_r_bot);
	VectorCopy(trace.plane.normal, foot_r_slope);

	diff = foot_l_bot[2] - foot_r_bot[2];

	//optional step: for atst, tilt the footpads to match the slopes under it...
	if (pm->gent->client->NPC_class == CLASS_ATST)
	{
		vec3_t foot_angles = {};
		if (!VectorCompare(foot_l_slope, vec3_origin))
		{
			//rotate the ATST's left foot pad to match the slope
			PM_AnglesForSlope(pm->gent->client->renderInfo.legsYaw, foot_l_slope, foot_angles);
			//Hmm... lerp this?
			gi.G2API_SetBoneAnglesIndex(&pm->gent->ghoul2[0], pm->gent->footLBone, foot_angles, BONE_ANGLES_POSTMULT,
				POSITIVE_Z, NEGATIVE_Y, NEGATIVE_X, nullptr, 0, 0);
		}
		if (!VectorCompare(foot_r_slope, vec3_origin))
		{
			//rotate the ATST's right foot pad to match the slope
			PM_AnglesForSlope(pm->gent->client->renderInfo.legsYaw, foot_r_slope, foot_angles);
			//Hmm... lerp this?
			gi.G2API_SetBoneAnglesIndex(&pm->gent->ghoul2[0], pm->gent->footRBone, foot_angles, BONE_ANGLES_POSTMULT,
				POSITIVE_Z, NEGATIVE_Y, NEGATIVE_X, nullptr, 0, 0);
		}
	}

	if (p_diff != nullptr)
	{
		*p_diff = diff;
	}
	if (p_interval != nullptr)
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

qboolean PM_SaberStanceAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STAND1_BDROID:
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
	case BOTH_STANDYODA_STICK:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
	case BOTH_STAND1_REELO:
	case BOTH_SABER_REY_STANCE_MD9:
	case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
	case BOTH_SABEREADY_STANCE_MD9:
	case BOTH_SABERSTAFF_STANCE_ALT_MD9:
	case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
	case BOTH_SABERYODA_STANCE_MD9:
	case BOTH_STAND1: //not really a saberstance anim, actually... "saber off" stance
	case BOTH_STAND2: //single-saber, medium style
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
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_StabAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_ROLL_STAB:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_RestAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_MEDITATE: // default taunt
	case BOTH_MEDITATE1: // default taunt
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_ReloadAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_RIFLERELOAD:
	case BOTH_RIFLERELOAD_BDROID:
	case BOTH_RIFLERECHARGE:
	case BOTH_RIFLERECHARGE_BDROID:
	case BOTH_RIFLEFAIL:
	case BOTH_RIFLEFAIL_BDROID:
	case BOTH_ROCKETRELOAD:
	case BOTH_ROCKETCHARGE:
	case BOTH_ROCKETFAIL:
	case BOTH_PISTOLRELOAD:
	case BOTH_PISTOLRELOAD_JANGO:
	case BOTH_PISTOLCHARGE:
	case BOTH_PISTOLCHARGE_BEN:
	case BOTH_PISTOLFAIL:
	case BOTH_PISTOLFAIL_JANGO:
	case BOTH_RECHARGE:
	case BOTH_RELOAD:
	case BOTH_RELOADFAIL:
		return qtrue;
	default:;
	}
	return qfalse;
}

// His weapon gaits (since 26.11.2026, made after the other game's ones) hold the gun aimed forward: the player shoots
// out of them at once and his upper body plays the whole clip (DH 2026-11-29). The old jog / grenade / bazooka / battle
// droid clips hold it at rest (PM_WeponRestAnim)
qboolean PM_AimedWeaponGaitAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_RUN_BLASTER:
	case BOTH_RUN_DOUBLE_PISTOL:
	case BOTH_RUN_HEAVY:
	case BOTH_RUN_MINIGUN:
	case BOTH_RUN_PISTOL:
	case BOTH_RUNBACK_BLASTER:
	case BOTH_RUNBACK_DUALPISTOL:
	case BOTH_RUNBACK_HEAVY:
	case BOTH_RUNBACK_PISTOL:
	case BOTH_WALK_BLASTER:
	case BOTH_WALK_DOUBLE_PISTOL:
	case BOTH_WALK_HEAVY:
	case BOTH_WALK_MINIGUN:
	case BOTH_WALK_PISTOL:
	case BOTH_WALKBACK_BLASTER:
	case BOTH_WALKBACK_DUALPISTOL:
	case BOTH_WALKBACK_HEAVY:
	case BOTH_WALKBACK_PISTOL:
	case BOTH_RUNSTRAFE_LEFT_BLASTER:
	case BOTH_STRAFE_LEFT_BLASTER:
	case BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_STRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_RUNSTRAFE_LEFT_HEAVY:
	case BOTH_STRAFE_LEFT_HEAVY:
	case BOTH_RUNSTRAFE_LEFT_PISTOL:
	case BOTH_STRAFE_LEFT_PISTOL:
	case BOTH_RUNSTRAFE_RIGHT_BLASTER:
	case BOTH_STRAFE_RIGHT_BLASTER:
	case BOTH_RUNSTRAFE_RIGHT_DOUBLE_PISTOL:
	case BOTH_STRAFE_RIGHT_DOUBLE_PISTOL:
	case BOTH_RUNSTRAFE_RIGHT_HEAVY:
	case BOTH_STRAFE_RIGHT_HEAVY:
	case BOTH_RUNSTRAFE_RIGHT_PISTOL:
	case BOTH_STRAFE_RIGHT_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_WeponRestAnim(const int anim)
{
	// (his aimed weapon gaits are not in here since 2026-11-29 - PM_AimedWeaponGaitAnim)
	switch (anim)
	{
	case TORSO_WEAPONREST2:
	case TORSO_WEAPONREST2_JANGO:
	case TORSO_WEAPONREST2_CLO:
	case TORSO_WEAPONREST3:
	case TORSO_WEAPONREST3_BDROID:
	case TORSO_WEAPONREST4:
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
		// (MD9 PR #27: BOTH_WALK_BLASTER / _HEAVY / _PISTOL are aimed weapon gaits, PM_AimedWeaponGaitAnim - not rest anims)
	case BOTH_WALK_BAZOOKA:
	case BOTH_WALK_GRENADE:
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
	case BOTH_DUELPISTOL_STAND_MD9:
	case BOTH_STAND1IDLE1:
	case BOTH_STAND9IDLE1:
	case BOTH_STAND3IDLE1:
	case BOTH_STAND3IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_STAND3IDLE1_JANGO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_DUELPISTOL_STAND:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean PM_WeponFatiguedAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_H1_S1_TR:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_Saberinstab(const int move)
{
	switch (move)
	{
	case LS_ROLL_STAB:
	case LS_A_BACKSTAB:
	case LS_A_BACKSTAB_B:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
	case LS_PULL_ATTACK_SWING:
	case LS_A_JUMP_T__B_:
	case LS_A_JUMP_PALP_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberDrawPutawayAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STAND1TO2_YODA:
	case BOTH_STAND1TO2_VADER:
	case BOTH_STAND1TO2_REN:
	case BOTH_STAND1TO2_CAL:
	case BOTH_STAND1TO2_PAL:
	case BOTH_STAND1TO2_DOOKU:
	case BOTH_STAND1TO2_MAUL:
	case BOTH_STAND2TO1_YODA:
	case BOTH_STAND2TO1_VADER:
	case BOTH_STAND2TO1_REN:
	case BOTH_STAND2TO1_CAL:
	case BOTH_STAND2TO1_PAL:
	case BOTH_STAND2TO1_DOOKU:
	case BOTH_STAND2TO1_MAUL:
	case BOTH_S1_S7_GALEN:
	case BOTH_S1_S7_CAL:
	case BOTH_S1_S7_MAUL:
	case BOTH_S1_S7_AMD:
	case BOTH_S7_S1_GALEN:
	case BOTH_S7_S1_MAUL:
	case BOTH_S1_S6_GALEN:
	case BOTH_S1_S6_GRIEV:
	case BOTH_S1_S6_PAL:
	case BOTH_S1_S6_MAUL:
	case BOTH_S6_S1_GALEN:
	case BOTH_S6_S1_PAL:
	case BOTH_S6_S1_MAUL:
	case BOTH_SABER_BACKHAND_IGNITION_MD9:
	case BOTH_STAND1TO2:
	case BOTH_STAND2TO1:
	case BOTH_S1_S7:
	case BOTH_S7_S1:
	case BOTH_S1_S6:
	case BOTH_S6_S1:
	case BOTH_DOOKU_FULLDRAW:
	case BOTH_DOOKU_SMALLDRAW:
	case BOTH_SABER_IGNITION:
	case BOTH_SABER_IGNITION_JFA:
	case BOTH_SABER_BACKHAND_IGNITION:
	case BOTH_GRIEVOUS_SABERON:
		return qtrue;
	default:;
	}
	return qfalse;
}

constexpr auto SLOPE_RECALC_INT = 100;
// (MD team) At a ledge the slope stance flickered every frame: the stand has one foot on the ground and one over the
// drop, so a slope stance is taken; that pose draws the other foot in - over the drop as well, or back on to level
// ground -, the difference reads 0 and the stand comes back; and so on, 66 changes in 75 frames (Vader, saber lit, on
// t1_rail's roof edge: the whole body trembled). The pose changes what is measured, so at such a spot the two answers
// chase each other. When a slope stance is ended by a level reading twice within SLOPE_FLIP_TIME at the same place,
// the plain stance is kept until he moves or turns. (Not saved: after a load it simply starts afresh.)
constexpr auto SLOPE_FLIP_TIME = 1000;
struct slopeGuard_t
{
	vec3_t org;
	float yaw;
	int leaves, first_leave;
	qboolean locked;
};
static slopeGuard_t slope_guard[MAX_GENTITIES];
extern qboolean g_standard_humanoid(gentity_t* self);

extern qboolean CG_FootIKActive(int ent_num);
static qboolean PM_AdjustStandAnimForSlope()
{
	if (!pm->gent || !pm->gent->client)
	{
		return qfalse;
	}
	if (CG_FootIKActive(pm->gent->s.number))
	{
		return qfalse; // the foot IK puts this figure's feet on the ground (cg_players.cpp CG_FootIK)
	}
	if (pm->gent->client->NPC_class != CLASS_ATST
		&& (!pm->gent || !g_standard_humanoid(pm->gent)))
	{
		//only ATST and player does this
		return qfalse;
	}
	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& !BG_AllowThirdPersonSpecialMove(pm->ps))
	{
		//first person doesn't do this
		return qfalse;
	}
	if (pm->gent->footLBolt == -1 || pm->gent->footRBolt == -1)
	{
		//need these bolts!
		return qfalse;
	}
	// (MD team) the flip guard: the plain stance while it is locked at this place (see SLOPE_FLIP_TIME)
	slopeGuard_t& guard = slope_guard[pm->gent->s.number & (MAX_GENTITIES - 1)];
	const float guard_yaw = pm->gent->client->renderInfo.legsYaw;
	const bool guard_here = guard.leaves > 0 && DistanceSquared(pm->gent->currentOrigin, guard.org) < 4.0f
		&& fabsf(AngleSubtract(guard_yaw, guard.yaw)) < 5.0f;
	if (!guard_here)
	{
		guard.leaves = 0;
		guard.locked = qfalse;
	}
	else if (guard.locked)
	{
		return qfalse;
	}
	//step 1: find the 2 foot tags
	float diff = 0.0f;
	float interval = 0.0f;
	PM_FootSlopeTrace(&diff, &interval);

	//step 4: based on difference, choose one of the left/right slope-match intervals
	int dest_anim = 0;
	if (diff >= interval * 5)
	{
		dest_anim = LEGS_LEFTUP5;
	}
	else if (diff >= interval * 4)
	{
		dest_anim = LEGS_LEFTUP4;
	}
	else if (diff >= interval * 3)
	{
		dest_anim = LEGS_LEFTUP3;
	}
	else if (diff >= interval * 2)
	{
		dest_anim = LEGS_LEFTUP2;
	}
	else if (diff >= interval)
	{
		dest_anim = LEGS_LEFTUP1;
	}
	else if (diff <= interval * -5)
	{
		dest_anim = LEGS_RIGHTUP5;
	}
	else if (diff <= interval * -4)
	{
		dest_anim = LEGS_RIGHTUP4;
	}
	else if (diff <= interval * -3)
	{
		dest_anim = LEGS_RIGHTUP3;
	}
	else if (diff <= interval * -2)
	{
		dest_anim = LEGS_RIGHTUP2;
	}
	else if (diff <= interval * -1)
	{
		dest_anim = LEGS_RIGHTUP1;
	}
	else
	{
		if (PM_InSlopeAnim(pm->ps->legsAnim))
		{
			// (MD team) a slope stance ends on a level reading: the second time in a row at this place locks the plain stance
			if (guard_here && level.time - guard.first_leave >= 0 && level.time - guard.first_leave < SLOPE_FLIP_TIME)
			{
				if (++guard.leaves >= 2)
				{
					guard.locked = qtrue;
				}
			}
			else
			{
				VectorCopy(pm->gent->currentOrigin, guard.org);
				guard.yaw = guard_yaw;
				guard.leaves = 1;
				guard.first_leave = level.time;
			}
		}
		return qfalse;
	}

	int legs_anim = pm->ps->legsAnim;

	if (pm->gent->client->NPC_class != CLASS_ATST)
	{
		//adjust for current legs anim
		switch (legs_anim)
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
			dest_anim = LEGS_S1_LUP1 + (dest_anim - LEGS_LEFTUP1);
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
			dest_anim = LEGS_S3_LUP1 + (dest_anim - LEGS_LEFTUP1);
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
			dest_anim = LEGS_S4_LUP1 + (dest_anim - LEGS_LEFTUP1);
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
			dest_anim = LEGS_S5_LUP1 + (dest_anim - LEGS_LEFTUP1);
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
			dest_anim = LEGS_S6_LUP1 + (dest_anim - LEGS_LEFTUP1);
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
			dest_anim = LEGS_S7_LUP1 + (dest_anim - LEGS_LEFTUP1);
			break;
		case BOTH_STAND6:
		default:
			return qfalse;
		}
	}
	//step 5: based on the chosen interval and the current legsAnim, pick the correct anim
	//step 6: increment/decrement to the dest anim, not instant
	if (BG_InAnimRange(legs_anim, LEGS_LEFTUP1, LEGS_LEFTUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S1_LUP1, LEGS_S1_LUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S3_LUP1, LEGS_S3_LUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S4_LUP1, LEGS_S4_LUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S5_LUP1, LEGS_S5_LUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S6_LUP1, LEGS_S6_LUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S7_LUP1, LEGS_S7_LUP5))
	{
		//already in left-side up
		if (dest_anim > legs_anim && pm->gent->client->slopeRecalcTime < level.time)
		{
			legs_anim++;
			pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
		}
		else if (dest_anim < legs_anim && pm->gent->client->slopeRecalcTime < level.time)
		{
			legs_anim--;
			pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
		}
		else
		{
			dest_anim = legs_anim;
		}
	}
	else if (BG_InAnimRange(legs_anim, LEGS_RIGHTUP1, LEGS_RIGHTUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S1_RUP1, LEGS_S1_RUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S3_RUP1, LEGS_S3_RUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S4_RUP1, LEGS_S4_RUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S5_RUP1, LEGS_S5_RUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S6_RUP1, LEGS_S6_RUP5)
		|| BG_InAnimRange(legs_anim, LEGS_S7_RUP1, LEGS_S7_RUP5))
	{
		//already in right-side up
		if (dest_anim > legs_anim && pm->gent->client->slopeRecalcTime < level.time)
		{
			legs_anim++;
			pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
		}
		else if (dest_anim < legs_anim && pm->gent->client->slopeRecalcTime < level.time)
		{
			legs_anim--;
			pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
		}
		else
		{
			dest_anim = legs_anim;
		}
	}
	else
	{
		//in a stand of some sort?
		if (pm->gent->client->NPC_class == CLASS_ATST)
		{
			if ((legs_anim == BOTH_STAND1 || legs_anim == BOTH_STAND1_BDROID) || legs_anim == BOTH_STAND2 || legs_anim == BOTH_CROUCH1IDLE)
			{
				if (BG_InAnimRange(dest_anim, LEGS_LEFTUP1, LEGS_LEFTUP5))
				{
					//going into left side up
					dest_anim = LEGS_LEFTUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(dest_anim, LEGS_RIGHTUP1, LEGS_RIGHTUP5))
				{
					//going into right side up
					dest_anim = LEGS_RIGHTUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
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
			switch (legs_anim)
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
				if (BG_InAnimRange(dest_anim, LEGS_S1_LUP1, LEGS_S1_LUP5))
				{
					//going into left side up
					dest_anim = LEGS_S1_LUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(dest_anim, LEGS_S1_RUP1, LEGS_S1_RUP5))
				{
					//going into right side up
					dest_anim = LEGS_S1_RUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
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
				if (BG_InAnimRange(dest_anim, LEGS_LEFTUP1, LEGS_LEFTUP5))
				{
					//going into left side up
					dest_anim = LEGS_LEFTUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(dest_anim, LEGS_RIGHTUP1, LEGS_RIGHTUP5))
				{
					//going into right side up
					dest_anim = LEGS_RIGHTUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
				break;
			case BOTH_STAND3:
			case BOTH_GUARD_IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
				if (BG_InAnimRange(dest_anim, LEGS_S3_LUP1, LEGS_S3_LUP5))
				{
					//going into left side up
					dest_anim = LEGS_S3_LUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(dest_anim, LEGS_S3_RUP1, LEGS_S3_RUP5))
				{
					//going into right side up
					dest_anim = LEGS_S3_RUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else
				{
					//will never get here
					return qfalse;
				}
				break;
			case BOTH_STAND4:
				if (BG_InAnimRange(dest_anim, LEGS_S4_LUP1, LEGS_S4_LUP5))
				{
					//going into left side up
					dest_anim = LEGS_S4_LUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(dest_anim, LEGS_S4_RUP1, LEGS_S4_RUP5))
				{
					//going into right side up
					dest_anim = LEGS_S4_RUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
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
				if (BG_InAnimRange(dest_anim, LEGS_S5_LUP1, LEGS_S5_LUP5))
				{
					//going into left side up
					dest_anim = LEGS_S5_LUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(dest_anim, LEGS_S5_RUP1, LEGS_S5_RUP5))
				{
					//going into right side up
					dest_anim = LEGS_S5_RUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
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
				if (BG_InAnimRange(dest_anim, LEGS_S6_LUP1, LEGS_S6_LUP5))
				{
					//going into left side up
					dest_anim = LEGS_S6_LUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(dest_anim, LEGS_S6_RUP1, LEGS_S6_RUP5))
				{
					//going into right side up
					dest_anim = LEGS_S6_RUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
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
				if (BG_InAnimRange(dest_anim, LEGS_S7_LUP1, LEGS_S7_LUP5))
				{
					//going into left side up
					dest_anim = LEGS_S7_LUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
				}
				else if (BG_InAnimRange(dest_anim, LEGS_S7_RUP1, LEGS_S7_RUP5))
				{
					//going into right side up
					dest_anim = LEGS_S7_RUP1;
					pm->gent->client->slopeRecalcTime = level.time + SLOPE_RECALC_INT;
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
	PM_SetAnim(pm, SETANIM_LEGS, dest_anim, SETANIM_FLAG_NORMAL);

	return qtrue;
}

extern qboolean PM_Bobaspecialanim(int anim);
static qhandle_t flyLoopSound = 0;

// Two-handed guns keep their aim pose while jetpacking (as MD): only the legs play the jetpack anims,
// the side and back anims swung the arms around with the gun.
static qboolean PM_JetpackGunPose()
{
	switch (pm->ps->weapon)
	{
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_TUSKEN_RIFLE:
		return qtrue;
	default:
		return qfalse;
	}
}

// The guns the player can aim (walk + block) on the ground, as PM_CanAimGun in bg_panimate: aiming works while
// jetpacking too (the aim camera zooms in as on the ground)
static qboolean PM_JetpackCanAimGun()
{
	switch (pm->ps->weapon)
	{
	case WP_BLASTER_PISTOL:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_BRYAR_PISTOL:
	case WP_TUSKEN_RIFLE:
	case WP_SBD_PISTOL:
		return qtrue;
	default:
		return qfalse;
	}
}

static void PM_JetPackAnim()
{
	int anim = BOTH_FORCEJUMP1;
	static qboolean registered = qfalse;

	if (!registered)
	{
		flyLoopSound = G_SoundIndex("sound/chars/boba/bf_jetpack_lp.wav");
		registered = qtrue;
	}

	// a finished special anim (shots are in the list) no longer blocks the flight anims: held on its last frame it kept
	// the gun pose code below from running, and when weaponTime ran out the torso copied the flying legs anim from its
	// first frame for a frame (a "swim" flash after every shot)
	if (!PM_Bobaspecialanim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer <= 0)
	{
		if (pm->cmd.rightmove > 0)
		{
			if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING
				|| pm->ps->forcePowersActive & 1 << FP_GRIP
				|| (pm->cmd.buttons & BUTTON_USE_FORCE
					|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
					|| pm->cmd.buttons & BUTTON_FORCEGRIP))
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				anim = BOTH_FORCEJUMPRIGHT1;
			}
		}
		else if (pm->cmd.rightmove < 0)
		{
			if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING
				|| pm->ps->forcePowersActive & 1 << FP_GRIP
				|| (pm->cmd.buttons & BUTTON_USE_FORCE
					|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
					|| pm->cmd.buttons & BUTTON_FORCEGRIP))
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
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
				if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING
					|| pm->ps->forcePowersActive & 1 << FP_GRIP
					|| (pm->cmd.buttons & BUTTON_USE_FORCE
						|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
						|| pm->cmd.buttons & BUTTON_FORCEGRIP))
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					anim = BOTH_FORCEJUMP1; // SJE 2026-12-03: was BOTH_FORCEJUMP2; BOTH_FORCEJUMP1 as MD9 and MP
				}
			}
			else
			{
				if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING
					|| pm->ps->forcePowersActive & 1 << FP_GRIP
					|| (pm->cmd.buttons & BUTTON_USE_FORCE
						|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
						|| pm->cmd.buttons & BUTTON_FORCEGRIP))
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					anim = BOTH_FORCEJUMP1;
				}
			}
		}
		else // 2026-11-10 (audit): the "else if (pm->cmd.forwardmove < 0)" branch here was the same code; merged
		{
			if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING
				|| pm->ps->forcePowersActive & 1 << FP_GRIP
				|| (pm->cmd.buttons & BUTTON_USE_FORCE
					|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
					|| pm->cmd.buttons & BUTTON_FORCEGRIP))
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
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

		// aiming while jetpacking (walk + block with a gun, as on the ground): the aim flag zooms the camera in
		const qboolean is_player = pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() ? qtrue : qfalse;
		const qboolean jet_aiming = is_player
			&& pm->cmd.buttons & BUTTON_WALKING && pm->cmd.buttons & BUTTON_BLOCK
			&& PM_JetpackCanAimGun() ? qtrue : qfalse;

		if (jet_aiming)
		{
			if (!(pm->ps->communicatingflags & 1u << CF_AIMINGGUN))
			{
				pm->ps->communicatingflags |= 1u << CF_AIMINGGUN;
				if (pm->gent && pm->gent->client)
				{
					pm->gent->client->IsAiming = qtrue;
				}
			}
		}
		else if (is_player && pm->ps->communicatingflags & 1u << CF_AIMINGGUN)
		{
			PM_RemoveGunnerAimFlag(qtrue);
		}

		if (PM_JetpackGunPose() || jet_aiming)
		{
			// two-handed gun (or aiming any gun): legs only, the torso holds the gun's ready pose (shots still play
			// their own anim)
			parts = SETANIM_LEGS;

			// also once the shot's torso anim has run out while weaponTime still counts down: else the torso-from-legs
			// code put the flying anim (BOTH_FORCEJUMP1, from its first frame) on the torso for a frame after each shot
			if (is_player
				&& (pm->ps->weaponTime <= 0 || pm->ps->torsoAnimTimer <= 0)
				&& (pm->ps->torsoAnim != BOTH_FLAMETHROWER && pm->ps->torsoAnim != BOTH_FLAMETHROWER_JANGO))
			{
				const int pose = PM_JetpackGunPose() ? TORSO_WEAPONREADY3 : TORSO_WEAPONREADY2;

				if (pm->ps->torsoAnim != pose
					&& (pm->ps->torsoAnimTimer <= 0 || pm->ps->torsoAnim == pm->ps->legsAnim))
				{
					PM_SetAnim(pm, SETANIM_TORSO, pose, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				if (pm->ps->torsoAnim == pose && pm->ps->torsoAnimTimer < 100)
				{
					pm->ps->torsoAnimTimer = 100; // keep the torso-from-legs code from putting the flying anim back on the torso
				}
			}
		}

		PM_SetAnim(pm, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		// SJE 2026-12-03: the jet loop is cgame's now (CG_JetpackFlames: the hover loop, as MP), every frame of the flight
	}
}

static void PM_LadderAnim()
{
	const int legs_anim = pm->ps->legsAnim;
	//FIXME: no start or stop anims
	if (pm->cmd.forwardmove || pm->cmd.rightmove || pm->cmd.upmove)
	{
		PM_SetAnim(pm, SETANIM_LEGS, BOTH_LADDER_UP1, SETANIM_FLAG_NORMAL);
	}
	else
	{
		//stopping
		if (legs_anim == BOTH_SWIMFORWARD)
		{
			//I was swimming
			if (!pm->ps->legsAnimTimer)
			{
				PM_SetAnim(pm, SETANIM_LEGS, BOTH_LADDER_IDLE, SETANIM_FLAG_NORMAL);
			}
		}
		else
		{
			//idle
			if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
			{
				//not crouching
				PM_SetAnim(pm, SETANIM_LEGS, BOTH_LADDER_IDLE, SETANIM_FLAG_NORMAL);
			}
		}
	}
}

static void PM_SwimFloatAnim()
{
	const int legs_anim = pm->ps->legsAnim;
	pm->xyspeed = sqrt(pm->ps->velocity[0] * pm->ps->velocity[0] + pm->ps->velocity[1] * pm->ps->velocity[1]);

	if (pm->watertype & CONTENTS_LADDER)
	{
		PM_LadderAnim();
	}
	else
	{
		if (pm->cmd.forwardmove || pm->cmd.rightmove || pm->cmd.upmove || pm->xyspeed > 60)
		{
			PM_SetAnim(pm, SETANIM_LEGS, BOTH_SWIMFORWARD, SETANIM_FLAG_NORMAL);
		}
		else
		{
			//stopping
			if (legs_anim == BOTH_SWIMFORWARD)
			{
				//I was swimming
				if (!pm->ps->legsAnimTimer)
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_SWIM_IDLE1, SETANIM_FLAG_NORMAL);
				}
			}
			else
			{
				//idle
				if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
				{
					//not crouching
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_SWIM_IDLE1, SETANIM_FLAG_NORMAL);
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

// ============================================================================
// PM_CheckMoveBlocked (Bug 72, DH 2026-12-01)
//
// Sprint, its stamina and the leg animation follow the REAL movement, not the key: the player presses a move key on
// the ground but gets on with less than a fifth of the speed he asks for (a wall, a closed door, a figure in his
// way) for g_blockedStandTime ms -> pm_moveBlocked, and PM_Footsteps treats him as not moving: he stands, his sprint
// ends, no footsteps. He counts as moving again over a third of that speed (two limits: no flicker at the edge).
// Called after the move of this frame (pm->gent->resultspeed is this frame's real way), before the animation. The
// move input itself is not touched: turning away from the wall he walks off at once, and what reads the keys after
// this (saber attack directions) is as before. Raven's rule next to the call (1000 ms without real movement cancels
// the input, for everyone) is unchanged.
// ============================================================================
extern cvar_t* g_blockedStandTime;
static qboolean pm_moveBlocked = qfalse; // this Pmove's figure
static int s_moveBlockedSince[MAX_GENTITIES];
static qboolean s_moveBlockedOn[MAX_GENTITIES];

static void PM_CheckMoveBlocked()
{
	pm_moveBlocked = qfalse;
	if (pm == nullptr || pm->gent == nullptr || pm->gent->client == nullptr || pm->gent->s.number < 0
		|| pm->gent->s.number >= MAX_GENTITIES)
	{
		return;
	}
	const int num = pm->gent->s.number;
	const int wait = g_blockedStandTime ? g_blockedStandTime->integer : 0;
	const int push = abs(pm->cmd.forwardmove) > abs(pm->cmd.rightmove) ? abs(pm->cmd.forwardmove) : abs(pm->cmd.rightmove);
	const float wish = pm->ps->speed * static_cast<float>(push) / 127.0f; // the speed he asks for
	if (wait <= 0 || !pml.walking || pm->ps->pm_type != PM_NORMAL || wish < 20.0f
		|| !(pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
	{
		// not asked for, in the air, not his own master, no key, held in place by the game, or not the player
		s_moveBlockedSince[num] = 0;
		s_moveBlockedOn[num] = qfalse;
		return;
	}
	float limit = wish * (s_moveBlockedOn[num] ? 0.35f : 0.2f);
	if (limit < 10.0f)
	{
		limit = 10.0f;
	}
	if (pm->gent->resultspeed >= limit)
	{
		s_moveBlockedSince[num] = 0;
		s_moveBlockedOn[num] = qfalse;
		return;
	}
	if (!s_moveBlockedSince[num] || s_moveBlockedSince[num] > level.time)
	{
		s_moveBlockedSince[num] = level.time;
	}
	if (s_moveBlockedOn[num] || level.time - s_moveBlockedSince[num] >= wait)
	{
		s_moveBlockedOn[num] = qtrue;
		pm_moveBlocked = qtrue;
	}
}

// ============================================================================
// THE GUN STANCES (DH 2026-12-01; g_gunStance 1, 0 = Raven's split poses as before)
//
// His weapon set is made of WHOLE-BODY clips: a stance per gun (feet turned, pelvis turned back, the gun ahead), an
// idle version of it, a shot, a reload, a failed reload and a recharge that all start and end in that stance. On
// Raven's split - legs BOTH_STAND1, the torso an aim pose - they do not fit, so while the player STANDS with a gun
// both halves play the set's clip. Walking and running keep the gait clips (PM_AimedWeaponGaitAnim). That the shot
// hits whatever the pose is, is g_aimConverge (g_weapon.cpp).
// The player (or a figure he controls) only, for now.
// ============================================================================
extern cvar_t* g_gunStance;
extern bool in_camera;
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
	{ BOTH_STANCE_READY_BLASTER, BOTH_STANCE_READY_BLASTER_IDLE, BOTH_ATTACK_BLASTER, BOTH_ATTACK_BLASTER, BOTH_RELOAD_BLASTER, BOTH_RELOAD_FAIL_BLASTER, BOTH_RECHARGE_BLASTER }, // GUNSTANCE_BLASTER
	{ BOTH_STANCE_READY_PISTOL, BOTH_STANCE_READY_PISTOL_IDLE, BOTH_ATTACK_PISTOL, BOTH_ATTACK_PISTOL, BOTH_RELOAD_PISTOL, BOTH_RELOAD_FAIL_PISTOL, BOTH_RECHARGE_PISTOL }, // GUNSTANCE_PISTOL
	{ BOTH_STANCE_READY_DOUBLE_PISTOL, BOTH_STANCE_READY_DOUBLE_PISTOL_IDLE, BOTH_ATTACK_DOUBLE_PISTOL_RIGHT, BOTH_ATTACK_DOUBLE_PISTOL_LEFT, BOTH_RELOAD_DOUBLE_PISTOL, BOTH_RELOAD_FAIL_DOUBLE_PISTOL, BOTH_RECHARGE_DOUBLE_PISTOL }, // GUNSTANCE_DOUBLE_PISTOL
	{ BOTH_STANCE_READY_HEAVY, BOTH_STANCE_READY_HEAVY_IDLE, BOTH_ATTACK_HEAVY, BOTH_ATTACK_HEAVY, BOTH_RELOAD_HEAVY, BOTH_RELOAD_FAIL_HEAVY, BOTH_RECHARGE_HEAVY }, // GUNSTANCE_HEAVY
	{ BOTH_STANCE_READY_MINIGUN, BOTH_STANCE_READY_MINIGUN_IDLE, BOTH_ATTACK_MINIGUN, BOTH_ATTACK_MINIGUN, BOTH_RELOAD_MINIGUN, BOTH_RELOAD_FAIL_MINIGUN, BOTH_RECHARGE_MINIGUN }, // GUNSTANCE_MINIGUN
	{ BOTH_STANCE_READY_BAZOOKA, BOTH_STANCE_READY_BAZOOKA_IDLE, BOTH_ATTACK_BAZOOKA, BOTH_ATTACK_BAZOOKA, BOTH_RELOAD_BAZOOKA, BOTH_RELOAD_FAIL_BAZOOKA, BOTH_RECHARGE_BAZOOKA }, // GUNSTANCE_BAZOOKA
	{ BOTH_STANCE_READY_GRENADE, BOTH_STANCE_READY_GRENADE_IDLE, -1, -1, -1, -1, -1 }, // GUNSTANCE_GRENADE
};
constexpr int GUNSTANCE_IDLE_AFTER = 4000; // ms in the stance without a shot before the idle clip

static int pm_gunStanceEnt = -1, pm_gunStanceTime = -1, pm_gunStanceCls = GUNSTANCE_NONE; // PM_GunStanceUpdate's answer
qboolean pm_gunStanceTorsoLock = qfalse; // PM_TorsoAnimation runs for its flags only (PM_SetAnim, bg_panimate.cpp)
static int s_gunStanceSince[MAX_GENTITIES];
static int s_gunStanceLastShot[MAX_GENTITIES];
static int pm_gunShotEnt = -1, pm_gunShotTime = -1; // a fire event was added in this move (PM_Weapon)

// the set's clip of a class, or -1
int PM_GunStanceClip(const int gun_class, const int clip)
{
	if (gun_class <= GUNSTANCE_NONE || gun_class >= GUNSTANCE_COUNT || clip < 0 || clip >= GUNCLIP_COUNT)
	{
		return -1;
	}
	return s_gunStanceClips[gun_class][clip];
}

// a stance or its idle version
qboolean PM_GunStancePoseAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STANCE_READY_BLASTER:
	case BOTH_STANCE_READY_BLASTER_IDLE:
	case BOTH_STANCE_READY_PISTOL:
	case BOTH_STANCE_READY_PISTOL_IDLE:
	case BOTH_STANCE_READY_DOUBLE_PISTOL:
	case BOTH_STANCE_READY_DOUBLE_PISTOL_IDLE:
	case BOTH_STANCE_READY_HEAVY:
	case BOTH_STANCE_READY_HEAVY_IDLE:
	case BOTH_STANCE_READY_MINIGUN:
	case BOTH_STANCE_READY_MINIGUN_IDLE:
	case BOTH_STANCE_READY_BAZOOKA:
	case BOTH_STANCE_READY_BAZOOKA_IDLE:
	case BOTH_STANCE_READY_GRENADE:
	case BOTH_STANCE_READY_GRENADE_IDLE:
		return qtrue;
	default:
		return qfalse;
	}
}

// the set's clips that play once: shot, reload, failed reload, recharge
qboolean PM_GunStanceTimedAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_ATTACK_BLASTER:
	case BOTH_RELOAD_BLASTER:
	case BOTH_RELOAD_FAIL_BLASTER:
	case BOTH_RECHARGE_BLASTER:
	case BOTH_ATTACK_PISTOL:
	case BOTH_RELOAD_PISTOL:
	case BOTH_RELOAD_FAIL_PISTOL:
	case BOTH_RECHARGE_PISTOL:
	case BOTH_ATTACK_DOUBLE_PISTOL_LEFT:
	case BOTH_ATTACK_DOUBLE_PISTOL_RIGHT:
	case BOTH_RELOAD_DOUBLE_PISTOL:
	case BOTH_RELOAD_FAIL_DOUBLE_PISTOL:
	case BOTH_RECHARGE_DOUBLE_PISTOL:
	case BOTH_ATTACK_HEAVY:
	case BOTH_RELOAD_HEAVY:
	case BOTH_RELOAD_FAIL_HEAVY:
	case BOTH_RECHARGE_HEAVY:
	case BOTH_ATTACK_MINIGUN:
	case BOTH_RELOAD_MINIGUN:
	case BOTH_RELOAD_FAIL_MINIGUN:
	case BOTH_RECHARGE_MINIGUN:
	case BOTH_ATTACK_BAZOOKA:
	case BOTH_RELOAD_BAZOOKA:
	case BOTH_RELOAD_FAIL_BAZOOKA:
	case BOTH_RECHARGE_BAZOOKA:
		return qtrue;
	default:
		return qfalse;
	}
}

// DH 2026-12-02: the ready stance a clip of the set that plays once belongs to (the shot, the reload ... of its class), or
// -1. They begin and end in that stance and stand as it stands: turn in place gives them its turn clips (cg_players.cpp
// CG_TurnClips).
int PM_GunStanceOfClip(const int anim)
{
	if (!PM_GunStanceTimedAnim(anim))
	{
		return -1;
	}
	for (int cls = 0; cls < GUNSTANCE_COUNT; cls++)
	{
		for (int clip = GUNCLIP_ATTACK; clip < GUNCLIP_COUNT; clip++)
		{
			if (s_gunStanceClips[cls][clip] == anim)
			{
				return s_gunStanceClips[cls][GUNCLIP_READY];
			}
		}
	}
	return -1;
}

// Which class of the set this figure's gun is; GUNSTANCE_NONE: the stances are not for him / it.
static int PM_GunStanceClass(const gentity_t* ent)
{
	if (!g_gunStance || !g_gunStance->integer || !ent || !ent->client)
	{
		return GUNSTANCE_NONE;
	}
	if (ent->client->ps.stats[STAT_WEAPONS] & (1 << WP_SABER))
	{
		return GUNSTANCE_NONE; // (2026-12-04) a saber owner (Jedi player, NPC or bot) with a gun: the old SJE gun poses; the set is for true gunners
	}
	if (ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent))
	{
		// an NPC: in a fight only - a guard that stands around keeps Raven's relaxed poses
		if (g_gunStance->integer < 2 || !ent->NPC || !ent->enemy)
		{
			return GUNSTANCE_NONE;
		}
		switch (ent->client->NPC_class)
		{
		case CLASS_ROCKETTROOPER:
		case CLASS_ASSASSIN_DROID:
		case CLASS_SABER_DROID:
		case CLASS_TUSKEN:
			return GUNSTANCE_NONE; // their own ways of holding / using a gun
		default:
			break;
		}
		if (Q3_TaskIDPending(ent, TID_ANIM_UPPER) || Q3_TaskIDPending(ent, TID_ANIM_LOWER) || Q3_TaskIDPending(ent, TID_ANIM_BOTH))
		{
			return GUNSTANCE_NONE; // a script plays its clips on it
		}
	}
	// a cutscene (its camera), a scripted figure: as it was made
	if (in_camera || (ent->NPC && ent->NPC->behaviorState == BS_CINEMATIC))
	{
		return GUNSTANCE_NONE;
	}
	switch (ent->client->NPC_class)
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
		return GUNSTANCE_NONE;
	default:
		break;
	}
	if (ent->client->ps.eFlags & (EF_IN_ATST | EF_LOCKED_TO_WEAPON | EF_HELD_BY_WAMPA | EF_HELD_BY_RANCOR | EF_HELD_BY_SAND_CREATURE)
		|| ent->s.m_iVehicleNum != 0)
	{
		return GUNSTANCE_NONE;
	}
	if (ent->client->NPC_class == CLASS_BATTLEDROID || ent->client->NPC_class == CLASS_SBD)
	{
		return GUNSTANCE_NONE; // the battle droids have their own clips (SJE: by class; MD9 by its animation style)
	}
	switch (ent->client->ps.weapon)
	{
		// SJE's guns (MD9's extra pistols and rifles are SJE's WP_BLASTER_PISTOL / WP_BLASTER with other models)
	case WP_BLASTER_PISTOL:
	case WP_BRYAR_PISTOL:
	case WP_SBD_PISTOL:
		return ent->weaponModel[1] > 0 ? GUNSTANCE_DOUBLE_PISTOL : GUNSTANCE_PISTOL;
	case WP_DISRUPTOR:
	case WP_BLASTER:
	case WP_JAWA:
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

// Does he stand in a gun stance right now? (cmd: his move keys; the class is given back.)
qboolean PM_GunStanceStanding(const gentity_t* ent, const usercmd_t* cmd, int* gun_class)
{
	const int cls = PM_GunStanceClass(ent);
	if (cls == GUNSTANCE_NONE)
	{
		return qfalse;
	}
	const playerState_t* ps = &ent->client->ps;
	if (ps->groundEntityNum == ENTITYNUM_NONE || ps->pm_type != PM_NORMAL || ps->pm_flags & PMF_DUCKED || ent->health <= 0)
	{
		return qfalse;
	}
	if (PM_InKnockDown(ps) || PM_InRoll(ps))
	{
		return qfalse;
	}
	if (cmd && (cmd->forwardmove || cmd->rightmove || cmd->upmove) && !s_moveBlockedOn[ent->s.number])
	{
		return qfalse; // moving (pressed against a wall he stands: PM_CheckMoveBlocked)
	}
	if (ps->weaponstate == WEAPON_RAISING || ps->weaponstate == WEAPON_DROPPING)
	{
		return qfalse; // changing guns: Raven's lower / raise clips
	}
	if (cls == GUNSTANCE_GRENADE
		&& ((cmd && cmd->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)) || ps->weaponTime > 0
			|| ps->weaponstate == WEAPON_CHARGING || ps->weaponstate == WEAPON_CHARGING_ALT || ps->weaponstate == WEAPON_FIRING))
	{
		return qfalse; // the set has no throw: holding, throwing and the time after it keeps Raven's throw clips
	}
	if (ps->forcePowersActive & (1 << FP_GRIP | 1 << FP_LIGHTNING | 1 << FP_DRAIN | 1 << FP_GRASP))
	{
		return qfalse;
	}
	if (ps->stasisTime >= level.time || ps->stasisJediTime >= level.time)
	{
		return qfalse; // a script holds his clips / he is frozen
	}
	if (!PM_StandingAnim(ps->legsAnim) && !PM_GunStancePoseAnim(ps->legsAnim) && !PM_GunStanceTimedAnim(ps->legsAnim))
	{
		return qfalse; // a landing, a kick, a special move: as before, until the legs stand
	}
	if (!PM_HasAnimation(ent, s_gunStanceClips[cls][GUNCLIP_READY]))
	{
		return qfalse; // a skeleton without the set
	}
	if (gun_class)
	{
		*gun_class = cls;
	}
	return qtrue;
}

// Once per Pmove (PM_Weapon's start): is this figure in a gun stance? Everything after it asks PM_GunStanceOn.
static void PM_GunStanceUpdate()
{
	pm_gunStanceEnt = -1;
	pm_gunStanceCls = GUNSTANCE_NONE;
	if (pm && pm->gent && pm->gent->client && PM_GunStanceStanding(pm->gent, &pm->cmd, &pm_gunStanceCls))
	{
		pm_gunStanceEnt = pm->gent->s.number;
		pm_gunStanceTime = level.time;
	}
}

static qboolean PM_GunStanceOn()
{
	return pm && pm->gent && pm_gunStanceEnt == pm->gent->s.number && pm_gunStanceTime == level.time ? qtrue : qfalse;
}

// At the end of the animation step: the stance, its idle version, the shot.
static void PM_GunStance()
{
	if (!pm || !pm->gent || !pm->gent->client)
	{
		return;
	}
	const int num = pm->gent->s.number;
	if (!PM_GunStanceOn())
	{
		s_gunStanceSince[num] = 0;
		// he starts to move out of a shot / reload of the set: the legs go with the move at once (the clip held them)
		if ((pm->cmd.forwardmove || pm->cmd.rightmove) && pm->ps->legsAnimTimer > 0 && PM_GunStanceTimedAnim(pm->ps->legsAnim)
			&& g_gunStance && g_gunStance->integer)
		{
			pm->ps->legsAnimTimer = 0;
		}
		return;
	}
	if (!s_gunStanceSince[num] || s_gunStanceSince[num] > level.time)
	{
		s_gunStanceSince[num] = level.time;
	}
	const int cls = pm_gunStanceCls;
	// a shot has just left the gun (PM_Weapon): the set's shot, whole body. Two pistols: the gun that fires now.
	if (pm_gunShotEnt == num && pm_gunShotTime == level.time)
	{
		s_gunStanceLastShot[num] = level.time;
		const int fire = s_gunStanceClips[cls][pm->gent->count ? GUNCLIP_ATTACK_LEFT : GUNCLIP_ATTACK];
		if (fire >= 0 && PM_HasAnimation(pm->gent, fire))
		{
			PM_SetAnim(pm, SETANIM_BOTH, fire, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
			return;
		}
	}
	const int torso = pm->ps->torsoAnim;
	if (PM_GunStanceTimedAnim(torso) && pm->ps->torsoAnimTimer > 0)
	{
		return; // a shot / reload / recharge of the set plays out - it ends in the stance
	}
	int parts = SETANIM_BOTH;
	if (pm->ps->torsoAnimTimer > 0 && !PM_GunStancePoseAnim(torso) && !PM_WeponRestAnim(torso))
	{
		parts = SETANIM_LEGS; // something holds the upper body (pain, a gesture, a throw): the legs alone
	}
	if (s_gunStanceLastShot[num] > level.time)
	{
		s_gunStanceLastShot[num] = 0; // a new map
	}
	const int quiet_since = s_gunStanceLastShot[num] > s_gunStanceSince[num] ? s_gunStanceLastShot[num] : s_gunStanceSince[num];
	int pose = s_gunStanceClips[cls][GUNCLIP_READY];
	if (level.time - quiet_since > GUNSTANCE_IDLE_AFTER && !(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
		&& PM_HasAnimation(pm->gent, s_gunStanceClips[cls][GUNCLIP_IDLE]))
	{
		pose = s_gunStanceClips[cls][GUNCLIP_IDLE];
	}
	PM_SetAnim(pm, parts, pose, SETANIM_FLAG_NORMAL);
}

// WP_ReloadGun and FireWeapon's overheat fail call this right after they have put Raven's reload / recharge / fail
// clip on the torso: standing in a gun stance, the set's clip of the gun on both halves instead. (The no-fire time
// is the clip's length, as before: the callers take it from the torso timer.)
// A clip of the set by its kind (GUNCLIP_*), whole body, when this figure stands in a gun stance.
void G_GunStancePlay(gentity_t* ent, const int clip)
{
	int cls = GUNSTANCE_NONE;
	if (!ent || !ent->client || clip < 0 || clip >= GUNCLIP_COUNT || !PM_GunStanceStanding(ent, &ent->client->usercmd, &cls))
	{
		return;
	}
	const int anim = s_gunStanceClips[cls][clip];
	if (anim >= 0 && PM_HasAnimation(ent, anim))
	{
		NPC_SetAnim(ent, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

void G_GunStanceReloadClip(gentity_t* ent)
{
	int cls = GUNSTANCE_NONE;
	if (!ent || !ent->client || !PM_GunStanceStanding(ent, &ent->client->usercmd, &cls))
	{
		return;
	}
	int clip;
	switch (ent->client->ps.torsoAnim)
	{
	case BOTH_RELOAD: // (the NPCs' reload clip)
	case BOTH_RIFLERELOAD:
	case BOTH_ROCKETRELOAD:
	case BOTH_RELOAD_MINIGUN:
		clip = GUNCLIP_RELOAD;
		break;
	case BOTH_RIFLERECHARGE:
	case BOTH_PISTOLCHARGE:
	case BOTH_PISTOLCHARGE_JANGO:
	case BOTH_PISTOLCHARGE_BEN:
	case BOTH_2PISTOLCHARGE:
	case BOTH_2PISTOLCHARGE_JANGO:
	case BOTH_ROCKETCHARGE:
	case BOTH_RECHARGE_MINIGUN:
		clip = GUNCLIP_RECHARGE;
		break;
	case BOTH_RIFLEFAIL:
	case BOTH_PISTOLFAIL:
	case BOTH_PISTOLFAIL_JANGO:
	case BOTH_2PISTOLFAIL:
	case BOTH_2PISTOLFAIL_JANGO:
	case BOTH_ROCKETFAIL:
	case BOTH_RELOAD_FAIL_MINIGUN:
		clip = GUNCLIP_RELOAD_FAIL;
		break;
	default:
		return;
	}
	const int anim = s_gunStanceClips[cls][clip];
	if (anim < 0 || !PM_HasAnimation(ent, anim))
	{
		return;
	}
	NPC_SetAnim(ent, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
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

	// ----------------------------------------------------------------------
	// class restrictions: SBD and Jawa cannot sprint
	// ----------------------------------------------------------------------
	if (pm->gent->client->NPC_class == CLASS_SBD || pm->gent->client->NPC_class == CLASS_JAWA)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Force powers override sprinting: Rage and Speed
	// ----------------------------------------------------------------------
	if ((pm->ps->forcePowersActive & (1 << FP_RAGE)) || (pm->ps->forcePowersActive & (1 << FP_SPEED)))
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
				g_entities[pm->ps->clientNum].client->IsSprinting = qtrue;
				if (pm->ps->sprintFuel < 17)
				{
					pm->ps->sprintFuel = pm->ps->sprintFuel > 10 ? pm->ps->sprintFuel - 10 : 0;
				}
			}
		}
		else
		{
			if ((pm->ps->PlayerEffectFlags & (1 << PEF_SPRINTING)) == 0)
			{
				pm->ps->PlayerEffectFlags |= (1 << PEF_SPRINTING);
				g_entities[pm->ps->clientNum].client->IsSprinting = qtrue;
				if (pm->ps->sprintFuel < 17)
				{
					pm->ps->sprintFuel = pm->ps->sprintFuel > 10 ? pm->ps->sprintFuel - 10 : 0;
				}
			}
		}
		// cant sprint and aim at the same time
		if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
		{
			// Clear aiming gun flag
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
			g_entities[pm->ps->clientNum].client->IsSprinting = qfalse;
		}
	}
}

// bobCycle (footstep events, view bob) advanced by (int)(bobmove * msec): at high frame rates that is
// under 1 every pmove and was truncated to 0, so the cycle crawled or stopped (no footsteps, no bob).
// The fraction is carried per entity now, so the cycle runs at the same rate at any frame rate.
static int PM_BobCycleStep(const float bobmove)
{
	static float s_bobFraction[MAX_GENTITIES];
	const int n = pm->ps->clientNum;
	const float step = bobmove * pml.msec + (n >= 0 && n < MAX_GENTITIES ? s_bobFraction[n] : 0.0f);
	const int whole = static_cast<int>(step);
	if (n >= 0 && n < MAX_GENTITIES)
	{
		s_bobFraction[n] = step - static_cast<float>(whole);
	}
	return whole;
}

// SJE 2026-12-02: per-model animations (game/bg_modelanims.h). The model folder of this entity, from its ghoul2
// model (models/players/<folder>/model.glm), so it is right for NPCs, the player and after a character change
static const char* PM_ModelName()
{
	if (pm->gent && pm->gent->client && pm->gent->playerModel >= 0 && pm->gent->ghoul2.size() > pm->gent->playerModel)
	{
		return pm->gent->ghoul2[pm->gent->playerModel].mFileName;
	}
	return "";
}

// SJE 2026-12-02: the forward walk with the saber on (BOTH_WALK1 for the player, BOTH_WALK2 when he blocks and for
// NPCs): Kyle Katarn models walk with BOTH_WALK1_KYLE, Luke models with BOTH_WALK1_LUKE, Cal models with BOTH_WALK1_CAL instead. The dual and staff walks are not changed.
static int PM_ModelSaberWalkAnim(const int anim)
{
	if (anim == BOTH_WALK1 || anim == BOTH_WALK2)
	{
		// SJE 2026-12-02: the model groups' saber walks are in game/bg_modelanims.h (Kyle, Luke, Cal)
		const int model_anim = BG_ModelSaberWalkAnim(PM_ModelName());
		if (model_anim >= 0 && PM_HasAnimation(pm->gent, model_anim))
		{
			return model_anim;
		}
	}
	return anim;
}

// SJE 2026-12-03: the model group's own walk back / run / run back / sprint and saber-off walk (game/bg_modelanims.h
// BG_ModelMoveAnim: Yoda), for the move anims PM_Footsteps picks. Saber off only with no weapon / melee / a saber
// SJE 2026-12-03: the weapon's own move anims, as MD9's PM_Footsteps: walk / walk back / run (jog) / run back / sprint
// by weapon family - pistols (BOTH_*_PISTOL; two pistols BOTH_*_DOUBLE_PISTOL / BOTH_*_DUALPISTOL), rifles
// (BOTH_*_BLASTER), heavy weapons (BOTH_*_HEAVY) and explosives (BOTH_*_GRENADE). PM_ModelMoveAnim uses it first, so
// a model group's own weapon anims (BOTH_SPRINT_PISTOL_BDROID ...) still follow (game/bg_modelanims.h). Only when the
// model has the anim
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

	switch (pm->ps->weapon)
	{
	case WP_BLASTER_PISTOL:
	case WP_BRYAR_PISTOL:
	case WP_STUN_BATON:
		family = pm->gent && pm->gent->weaponModel[1] > 0 ? 1 : 0; // two pistols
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
	const int weapon_anim = weapon_moves[family][move];
	return PM_HasAnimation(pm->gent, weapon_anim) ? weapon_anim : anim;
}

static int PM_ModelMoveAnim(int anim)
{
	anim = PM_WeaponMoveAnim(anim); // SJE 2026-12-03: the weapon family's moves first (MD9)
	const qboolean saber_on = pm->ps->weapon == WP_SABER && pm->ps->SaberActive() ? qtrue : qfalse;
	// SJE 2026-12-03: every model group (Yoda, Vader, Cal, battle droids ...), with the saber on by saber style, or
	// with it off / any other weapon (as MD9)
	const int style = pm->ps->saberAnimLevel == SS_DUAL ? 1 : pm->ps->saberAnimLevel == SS_STAFF ? 2 : 0;
	const int model_anim = BG_ModelMoveAnim(PM_ModelName(), anim, saber_on, style);
	return model_anim >= 0 && PM_HasAnimation(pm->gent, model_anim) ? model_anim : anim;
}

// SJE 2026-12-03: the model group's own saber anims (game/bg_modelanims.h BG_ModelSaberAnim: Yoda's attacks,
// transitions, draw / put away, special, ready stance, saber catch), when the model has them
int PM_ModelSaberAnim(const int anim)
{
	if (anim < 0)
	{
		return anim;
	}
	const int model_anim = BG_ModelSaberAnim(PM_ModelName(), anim);
	return model_anim >= 0 && PM_HasAnimation(pm->gent, model_anim) ? model_anim : anim;
}

// SJE (MD9 PR #27 port): does this character play its own version of anim - its model group's anim in place of the
// base one (game/bg_modelanims.h)? Used where a figure's own animation must win over a base one (PM_StrafeLegsAnim:
// its own side step). MD9 asks its animation-style sets; SJE asks its model groups.
qboolean G_AnimSetHasOwnVersion(const gentity_t* ent, const int anim)
{
	if (!ent || !ent->client || anim < 0 || anim >= MAX_ANIMATIONS || ent->playerModel < 0
		|| ent->playerModel >= ent->ghoul2.size())
	{
		return qfalse;
	}
	const int own = BG_ModelAnim(ent->ghoul2[ent->playerModel].mFileName, anim);
	return own >= 0 && own != anim && PM_HasAnimation(ent, own) ? qtrue : qfalse;
}

// A side step (PM_StrafeLegsAnim): cgame keeps the legs to the front for it, the move is in the animation
qboolean PM_StrafeAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STRAFE_LEFT1:
	case BOTH_STRAFE_RIGHT1:
	case BOTH_RUNSTRAFE_LEFT1:
	case BOTH_RUNSTRAFE_RIGHT1:
	case BOTH_STRAFE_LEFT2:
	case BOTH_STRAFE_RIGHT2:
	case BOTH_RUNSTRAFE_LEFT2:
	case BOTH_RUNSTRAFE_RIGHT2:
	case BOTH_STRAFE_LEFT_BLASTER:
	case BOTH_STRAFE_RIGHT_BLASTER:
	case BOTH_STRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_STRAFE_RIGHT_DOUBLE_PISTOL:
	case BOTH_STRAFE_LEFT_HEAVY:
	case BOTH_STRAFE_RIGHT_HEAVY:
	case BOTH_STRAFE_LEFT_PISTOL:
	case BOTH_STRAFE_RIGHT_PISTOL:
	case BOTH_RUNSTRAFE_LEFT_BLASTER:
	case BOTH_RUNSTRAFE_RIGHT_BLASTER:
	case BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL:
	case BOTH_RUNSTRAFE_RIGHT_DOUBLE_PISTOL:
	case BOTH_RUNSTRAFE_LEFT_HEAVY:
	case BOTH_RUNSTRAFE_RIGHT_HEAVY:
	case BOTH_RUNSTRAFE_LEFT_PISTOL:
	case BOTH_RUNSTRAFE_RIGHT_PISTOL:
		return qtrue;
	default:
		return qfalse;
	}
}

// ... a side step to the left
qboolean PM_StrafeLeftAnim(const int anim)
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
	default:
		return qfalse;
	}
}

extern qboolean G_AnimSetHasOwnVersion(const gentity_t* ent, int anim);

// Moving only sideways - A or D alone, or an NPC whose move is nearly square to its facing - plays a side step: the
// animation set's BOTH_STRAFE_LEFT1 / _RIGHT1 walking, BOTH_RUNSTRAFE_LEFT1 / _RIGHT1 running (the style system gives
// each character its set's version), with the saber lit the saber side steps BOTH_STRAFE_LEFT2 ... (as the forward
// run takes BOTH_RUN2), with a gun its own (BOTH_STRAFE_LEFT_PISTOL ...), in place of the run / walk with the legs
// turned towards the move. -1: none here, the run / walk as before - sprinting, walking on block, two sabers or a
// staff, grenades, the classes the run code handles itself, battle droids, riders, a cutscene, a scripted NPC.
static int PM_StrafeLegsAnim(const qboolean is_holding_block_button)
{
	if (!pm->gent || !pm->gent->client || pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->ps->pm_flags & PMF_DUCKED)
	{
		return -1;
	}
	// Sideways by the keys OR by the way he really moves (his velocity against his facing): square to the facing - within
	// 22.5 degrees of it to start, within 35 to stay (an NPC's move turns a little). By the keys alone a reversal from left
	// to right jumped to the other side at once; by the move alone a change from backwards to sideways ran on the
	// backward move into the FORWARD branch (the keys no longer said backwards) - a forward run for a tenth of a second,
	// the upper body twitched. Both: the side step starts with the keys, and stays while the move is still sideways.
	vec3_t move_fwd, move_right;
	const vec3_t yaw_only = { 0.0f, pm->ps->viewangles[YAW], 0.0f };
	AngleVectors(yaw_only, move_fwd, move_right, nullptr);
	const float vel_fwd = DotProduct(pm->ps->velocity, move_fwd), vel_side = DotProduct(pm->ps->velocity, move_right);
	const qboolean moving = vel_fwd * vel_fwd + vel_side * vel_side >= 60.0f * 60.0f ? qtrue : qfalse;
	const float need = PM_StrafeAnim(pm->ps->legsAnim) ? 1.43f : 2.41f;
	const qboolean keys_side = pm->cmd.rightmove && abs(pm->cmd.rightmove) >= need * abs(pm->cmd.forwardmove) ? qtrue : qfalse;
	// the move counts only while the keys do not ask for forward or a back diagonal: with W + D held the run starts at
	// once - by the move the side step lasted until the move had turned (0.2 s), its legs turned 33 degrees the other way
	// and then the run's legs 45 back: a twitch. S alone keeps the move's rule: the run back's legs follow a sideways
	// move out to 60 degrees and back, the side step running out first turns them less.
	const qboolean keys_front = !keys_side && (pm->cmd.forwardmove > 0 || pm->cmd.forwardmove < 0 && pm->cmd.rightmove) ? qtrue : qfalse;
	const qboolean move_side = !keys_front && moving && vel_side != 0.0f && fabsf(vel_side) >= need * fabsf(vel_fwd) ? qtrue : qfalse;
	if (!keys_side && !move_side)
	{
		return -1;
	}
	// which side: the move's while it goes sideways at all (a reversal: the old side until he has turned), else the keys'
	const float side = moving && fabsf(vel_side) >= 60.0f ? vel_side : (pm->cmd.rightmove ? static_cast<float>(pm->cmd.rightmove) : vel_side);
	// a cutscene (its camera), a scripted NPC: as before, a cutscene looks as it was made
	if (in_camera || pm->gent->NPC && pm->gent->NPC->behaviorState == BS_CINEMATIC)
	{
		return -1;
	}
	switch (pm->gent->client->NPC_class)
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
	case CLASS_GONK: // (the one creature set with side steps of its own: it moves as before, as every creature does)
		return -1;
	default:
		break;
	}
	if (pm->ps->eFlags & EF_IN_ATST || G_IsRidingVehicle(pm->gent))
	{
		return -1;
	}
	if (pm->gent->client->NPC_class == CLASS_BATTLEDROID || pm->gent->client->NPC_class == CLASS_SBD)
	{
		return -1; // (SJE: by class; MD9 by its battle droid animation style)
	}
	const qboolean walk = pm->cmd.buttons & BUTTON_WALKING ? qtrue : qfalse;
	const qboolean left = side < 0.0f ? qtrue : qfalse;
	const int weapon = pm->ps->weapon;
	int anim;
	if (weapon == WP_SABER)
	{
		if (pm->ps->SaberActive() && (pm->ps->saberAnimLevel == SS_DUAL || pm->ps->saberAnimLevel == SS_STAFF || pm->ps->dualSabers))
		{
			return -1;
		}
		if (!walk && (is_holding_block_button || pm->cmd.buttons & BUTTON_BLOCK) && pm->ps->sprintFuel > 15)
		{
			return -1; // sprint
		}
		if (walk && is_holding_block_button && pm->ps->SaberActive())
		{
			return -1; // walking on block
		}
		// the saber lit (not being drawn / put away): the saber side step, as the forward run takes BOTH_RUN2
		anim = pm->ps->SaberActive() && !PM_SaberDrawPutawayAnim(pm->ps->torsoAnim) ? -3 : -2;
	}
	else
	{
		if (!walk && pm->cmd.buttons & BUTTON_BLOCK && pm->ps->sprintFuel > 15)
		{
			return -1; // sprint
		}
		if (weapon == WP_BLASTER_PISTOL || weapon == WP_BRYAR_PISTOL || weapon == WP_SBD_PISTOL || weapon == WP_STUN_BATON)
		{
			if (pm->gent->weaponModel[1] > 0)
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
		else if (weapon == WP_DISRUPTOR || weapon == WP_BLASTER || weapon == WP_JAWA || weapon == WP_TUSKEN_RIFLE
			|| weapon == WP_REPEATER)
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
		// the saber side step - unless the character's set has its own side step and no own saber one: each figure
		// keeps its own
		anim = anim == -3 && PM_HasAnimation(pm->gent, saber)
			&& (G_AnimSetHasOwnVersion(pm->gent, saber) || !G_AnimSetHasOwnVersion(pm->gent, plain)) ? saber : plain;
	}
	return PM_HasAnimation(pm->gent, anim) ? anim : -1;
}

// After a jump: the take-off (set without a timer) has played out in the air - its last frame stood still until
// landing before. The figure's in-air anim for it, or -1 (DH 2026-11-28, g_jumpAirLoop)
extern cvar_t* g_jumpAirLoop;

static int PM_InAirLoopForTakeOff(const int anim)
{
	switch (anim)
	{
	case BOTH_JUMP1:
		return BOTH_INAIR1;
	case BOTH_JUMP1_ANI:
		return BOTH_INAIR1_ANI;
	case BOTH_JUMP1_YODA:
		return BOTH_INAIR1_YODA;
	case BOTH_JUMP1_VADER:
		return BOTH_INAIR1_VADER;
	case BOTH_JUMP1_GALEN:
		return BOTH_INAIR1_GALEN;
	case BOTH_JUMP1_MAUL:
		return BOTH_INAIR1_MAUL;
	case BOTH_JUMPBACK1:
		return BOTH_INAIRBACK1;
	case BOTH_JUMPLEFT1:
		return BOTH_INAIRLEFT1;
	case BOTH_JUMPRIGHT1:
		return BOTH_INAIRRIGHT1;
	case BOTH_FLIP_F:
	case BOTH_FLIP_F_ANI:
	case BOTH_FLIP_F_GALEN:
		// a forward flip ends facing forward: the figure's own in-air loop (SJE: its model group's BOTH_INAIR1,
		// game/bg_modelanims.h; MD9 asks its animation style)
	{
		const int own = BG_ModelAnim(PM_ModelName(), BOTH_INAIR1);
		return own >= 0 && PM_HasAnimation(pm->gent, own) ? own : BOTH_INAIR1;
	}
	default:
		return -1;
	}
}

static void PM_JumpIntoAirLoop(void)
{
	if (!g_jumpAirLoop || g_jumpAirLoop->integer <= 0 || in_camera
		|| !pm->gent || !pm->gent->client || pm->gent->playerModel < 0 || pm->gent->rootBone == -1
		|| !ValidAnimFileIndex(pm->gent->client->clientInfo.animFileIndex)
		|| pm->ps->legsAnimTimer > 0)
	{
		return;
	}
	const int legs_anim = pm->ps->legsAnim;
	const int loop_anim = PM_InAirLoopForTakeOff(legs_anim);
	if (loop_anim < 0 || loop_anim >= MAX_ANIMATIONS)
	{
		return;
	}
	const animation_t* animations = level.knownAnimFileSets[pm->gent->client->clientInfo.animFileIndex].animations;
	if (animations[loop_anim].numFrames <= 2 || animations[loop_anim].loopFrames < 0 || animations[legs_anim].frameLerp <= 0)
	{
		// no real in-air loop in this set (JKA's 2-frame BOTH_INAIR1): the take-off's last frame stays, as before
		return;
	}
	// the take-off has reached its last frame (Ghoul2 time base of PM_SetAnimFinal)
	float current = 0.0f;
	int start = 0, end = 0;
	if (!gi.G2API_GetBoneAnimIndex(&pm->gent->ghoul2[pm->gent->playerModel], pm->gent->rootBone,
		cg.time ? cg.time : level.time, &current, &start, &end, nullptr, nullptr, nullptr)
		|| start != animations[legs_anim].firstFrame || current < static_cast<float>(end) - 1.5f)
	{
		return;
	}
	// the upper body goes along when it only follows the legs
	const int parts = pm->ps->torsoAnim == legs_anim && pm->ps->torsoAnimTimer <= 0 ? SETANIM_BOTH : SETANIM_LEGS;
	PM_SetAnim(pm, parts, loop_anim, SETANIM_FLAG_OVERRIDE, g_jumpAirLoop->integer);
}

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

	if (pm->ps->groundEntityNum == ENTITYNUM_NONE || torso == legs || !PM_IsSprintAnim(torso) || PM_IsSprintAnim(legs))
	{
		return;
	}
	PM_SetAnim(pm, SETANIM_TORSO, legs, SETANIM_FLAG_OVERRIDE);
}

static void PM_Footsteps(void)
{
	float bobmove = 0.0f;
	int old = 0;
	qboolean footstep = qfalse;
	qboolean valid_npc = qfalse;
	qboolean flipping = qfalse;
	int setAnimFlags = SETANIM_FLAG_NORMAL;

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean is_wanting_sprint = ((pm->cmd.forwardmove || pm->cmd.rightmove) && (pm->cmd.buttons & BUTTON_BLOCK) && ((!(pm->cmd.buttons & BUTTON_WALKING))) && (pm->ps->sprintFuel > 15)) ? qtrue : qfalse;

	if (pm->gent == nullptr || pm->gent->client == nullptr)
	{
		return;
	}

	if (pm->ps->eFlags & EF_HELD_BY_WAMPA)
	{
		PM_SetAnim(pm, SETANIM_BOTH, BOTH_HANG_IDLE, SETANIM_FLAG_NORMAL);
		if (pm->ps->legsAnim == BOTH_HANG_IDLE)
		{
			if (pm->ps->torsoAnimTimer < 100)
			{
				pm->ps->torsoAnimTimer = 100;
			}
			if (pm->ps->legsAnimTimer < 100)
			{
				pm->ps->legsAnimTimer = 100;
			}
		}
		return;
	}

	if (PM_SpinningSaberAnim(pm->ps->legsAnim) && pm->ps->legsAnimTimer)
	{
		//spinning
		return;
	}
	if (PM_InKnockDown(pm->ps) || PM_InRoll(pm->ps))
	{
		//in knockdown
		return;
	}
	if (pm->ps->eFlags & EF_FORCE_DRAINED)
	{
		//being drained
		return;
	}
	if (pm->ps->forcePowersActive & 1 << FP_DRAIN && pm->ps->forceDrainentity_num < ENTITYNUM_WORLD)
	{
		//draining
		return;
	}
	if (pm->gent->NPC && pm->gent->NPC->aiFlags & NPCAI_KNEEL)
	{
		//kneeling
		return;
	}

	if (pm->gent->NPC != nullptr)
	{
		valid_npc = qtrue;
	}

	pm->gent->client->renderInfo.legsFpsMod = 1.0f;

	pm->xyspeed = sqrt(pm->ps->velocity[0] * pm->ps->velocity[0] + pm->ps->velocity[1] * pm->ps->velocity[1]);

	if (pm->ps->legsAnim == BOTH_FLIP_F ||
		pm->ps->legsAnim == BOTH_FLIP_F2 ||
		pm->ps->legsAnim == BOTH_FLIP_B ||
		pm->ps->legsAnim == BOTH_FLIP_L ||
		pm->ps->legsAnim == BOTH_FLIP_R ||
		pm->ps->legsAnim == BOTH_ALORA_FLIP_1_MD2 ||
		pm->ps->legsAnim == BOTH_ALORA_FLIP_2_MD2 ||
		pm->ps->legsAnim == BOTH_ALORA_FLIP_3_MD2 ||
		pm->ps->legsAnim == BOTH_ALORA_FLIP_1 ||
		pm->ps->legsAnim == BOTH_ALORA_FLIP_2 ||
		pm->ps->legsAnim == BOTH_ALORA_FLIP_3)
	{
		flipping = qtrue;
	}

	if (pm->ps->groundEntityNum == ENTITYNUM_NONE
		|| pm->watertype & CONTENTS_LADDER
		|| pm->ps->waterHeightLevel >= WHL_TORSO)
	{
		//in air or submerged in water or in ladder
		// airborne leaves position in cycle intact, but doesn't advance
		if (pm->waterlevel > 0)
		{
			if (pm->watertype & CONTENTS_LADDER)
			{
				//FIXME: check for watertype, save waterlevel for whether to play
				//the get off ladder transition anim!
				if (pm->ps->velocity[2])
				{
					if (pm->ps->SaberActive())
					{
						pm->ps->SaberDeactivate();
						G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/saber/saberoff.mp3");
					}
					else
					{
						if (PM_IsGunner() == qtrue)
						{
							G_SetWeapon(pm->gent, WP_MELEE);
							G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/change.wav");
						}
					}
					//going up or down it
					int anim = 0;
					if (pm->ps->velocity[2] > 0)
					{
						anim = BOTH_LADDER_UP1;
					}
					else
					{
						anim = BOTH_LADDER_DWN1;
					}
					PM_SetAnim(pm, SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					if (pm->waterlevel >= 2) //arms on ladder
					{
						PM_SetAnim(pm, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					if (fabs(pm->ps->velocity[2]) > 5)
					{
						bobmove = 0.005 * fabs(pm->ps->velocity[2]); // climbing bobs slow
						if (bobmove > 0.3)
							bobmove = 0.3f;

						goto DoFootSteps;
					}
				}
				else
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_LADDER_IDLE,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
					pm->ps->legsAnimTimer += 300;
					if (pm->waterlevel >= 2) //arms on ladder
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_LADDER_IDLE,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
						pm->ps->torsoAnimTimer += 300;
					}
				}
				return;
			}
			if (pm->ps->waterHeightLevel >= WHL_TORSO
				&& (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()
					|| pm->ps->weapon == WP_SABER || pm->ps->weapon == WP_NONE || pm->ps->weapon == WP_MELEE))
			{
				if (!PM_ForceJumpingUp(pm->gent))
				{
					if (pm->ps->groundEntityNum != ENTITYNUM_NONE && pm->ps->pm_flags & PMF_DUCKED)
					{
						if (!flipping)
						{
							//you can crouch under water if feet are on ground
							if (pm->cmd.forwardmove || pm->cmd.rightmove)
							{
								if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
								{
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH1WALKBACK, setAnimFlags);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH1WALK, setAnimFlags);
								}
							}
							else
							{
								if (pm->ps->weapon == WP_MELEE ||
									pm->ps->weapon == WP_BLASTER_PISTOL ||
									pm->ps->weapon == WP_BRYAR_PISTOL ||
									pm->ps->weapon == WP_SBD_PISTOL ||
									pm->ps->weapon == WP_BLASTER ||
									pm->ps->weapon == WP_DISRUPTOR ||
									pm->ps->weapon == WP_TUSKEN_RIFLE ||
									pm->ps->weapon == WP_BOWCASTER ||
									pm->ps->weapon == WP_DEMP2 ||
									pm->ps->weapon == WP_FLECHETTE ||
									pm->ps->weapon == WP_ROCKET_LAUNCHER ||
									pm->ps->weapon == WP_CONCUSSION ||
									pm->ps->weapon == WP_REPEATER ||
									pm->ps->weapon == WP_Z6_ROTARY_CANNON)
								{
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH2, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH1, SETANIM_FLAG_NORMAL);
								}
							}
							return;
						}
					}
					PM_SwimFloatAnim();
					if (pm->ps->legsAnim != BOTH_SWIM_IDLE1)
					{
						//moving
						old = pm->ps->bobCycle;
						bobmove = 0.15f; // swim is a slow cycle
						pm->ps->bobCycle = (old + PM_BobCycleStep(bobmove)) & 255;

						// if we just crossed a cycle boundary, play an apropriate footstep event
						if ((old + 64 ^ pm->ps->bobCycle + 64) & 128)
						{
							PM_AddEvent(EV_SWIM);
						}
					}
				}
				return;
			}
			//hmm, in water, but not high enough to swim
			//fall through to walk/run/stand
			if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
			{
				//unless in the air
				if (pm->ps->pm_flags & PMF_DUCKED)
				{
					if (!flipping)
					{
						if (pm->ps->weapon == WP_MELEE ||
							pm->ps->weapon == WP_BLASTER_PISTOL ||
							pm->ps->weapon == WP_BRYAR_PISTOL ||
							pm->ps->weapon == WP_SBD_PISTOL ||
							pm->ps->weapon == WP_BLASTER ||
							pm->ps->weapon == WP_DISRUPTOR ||
							pm->ps->weapon == WP_TUSKEN_RIFLE ||
							pm->ps->weapon == WP_BOWCASTER ||
							pm->ps->weapon == WP_DEMP2 ||
							pm->ps->weapon == WP_FLECHETTE ||
							pm->ps->weapon == WP_ROCKET_LAUNCHER ||
							pm->ps->weapon == WP_CONCUSSION ||
							pm->ps->weapon == WP_REPEATER ||
							pm->ps->weapon == WP_Z6_ROTARY_CANNON)
						{
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH2, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH1, SETANIM_FLAG_NORMAL);
						}
					}
				}
				else if (pm->ps->gravity <= 0) //FIXME: or just less than normal?
				{
					if (pm->gent
						&& pm->gent->client
						&& (pm->gent->client->NPC_class == CLASS_BOBAFETT
							|| pm->gent->client->NPC_class == CLASS_MANDO
							|| pm->gent->client->NPC_class == CLASS_ROCKETTROOPER)
						&& pm->gent->client->moveType == MT_FLYSWIM)
					{
						//flying around with jetpack
						//do something else?
						if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING
							|| pm->ps->forcePowersActive & 1 << FP_GRIP
							|| (pm->cmd.buttons & BUTTON_USE_FORCE
								|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
								|| pm->cmd.buttons & BUTTON_FORCEGRIP))
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_FLAMETHROWER,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							PM_JetPackAnim();
						}
					}
					else
					{
						PM_SwimFloatAnim();
					}
				}
				return;
			}
		}
		else
		{
			if (pm->ps->pm_flags & PMF_DUCKED)
			{
				if (!flipping)
				{
					if (pm->ps->weapon == WP_MELEE ||
						pm->ps->weapon == WP_BLASTER_PISTOL ||
						pm->ps->weapon == WP_BRYAR_PISTOL ||
						pm->ps->weapon == WP_SBD_PISTOL ||
						pm->ps->weapon == WP_BLASTER ||
						pm->ps->weapon == WP_DISRUPTOR ||
						pm->ps->weapon == WP_TUSKEN_RIFLE ||
						pm->ps->weapon == WP_BOWCASTER ||
						pm->ps->weapon == WP_DEMP2 ||
						pm->ps->weapon == WP_FLECHETTE ||
						pm->ps->weapon == WP_ROCKET_LAUNCHER ||
						pm->ps->weapon == WP_CONCUSSION ||
						pm->ps->weapon == WP_REPEATER ||
						pm->ps->weapon == WP_Z6_ROTARY_CANNON)
					{
						PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH2, SETANIM_FLAG_NORMAL);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH1, SETANIM_FLAG_NORMAL);
					}
				}
			}
			else if (pm->ps->gravity <= 0) //FIXME: or just less than normal?
			{
				if (pm->gent
					&& pm->gent->client
					&& (pm->gent->client->NPC_class == CLASS_BOBAFETT || pm->gent->client->NPC_class == CLASS_MANDO
						|| pm->gent->client->NPC_class == CLASS_ROCKETTROOPER)
					&& pm->gent->client->moveType == MT_FLYSWIM)
				{
					//flying around with jetpack
					//do something else?
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING
						|| pm->ps->forcePowersActive & 1 << FP_GRIP
						|| (pm->cmd.buttons & BUTTON_USE_FORCE
							|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
							|| pm->cmd.buttons & BUTTON_FORCEGRIP))
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						PM_JetPackAnim();
					}
				}
				else
				{
					PM_SwimFloatAnim();
				}
			}
			else
			{
				PM_JumpIntoAirLoop();
			}
			return;
		}
	}

	if (PM_SwimmingAnim(pm->ps->legsAnim) && pm->waterlevel < 2)
	{
		//legs are in swim anim, and not swimming, be sure to override it
		setAnimFlags |= SETANIM_FLAG_OVERRIDE;
	}

	if (!pm->cmd.forwardmove && !pm->cmd.rightmove || pm->ps->speed == 0)
		// if not trying to move - or pressing against something without getting on (the player; PM_CheckMoveBlocked)
		if ((!pm->cmd.forwardmove && !pm->cmd.rightmove) || pm_moveBlocked)
		{
			// standing: no sprint. (The sprint flags were cleared in the moving branches below only: they stayed set, and the
			// stamina went on draining, when he stopped by letting go of forward first or stood at a wall; Bug 72, DH 2026-12-01)
			PM_RemoveSprintFlag(qtrue);
			if (PM_GunStanceOn())
			{
				return; // a gun stance takes the legs too (PM_GunStance, at the end of the animation step)
			}
			if (pm->gent && pm->gent->client && (pm->gent->client->NPC_class == CLASS_ATST || pm->gent->client->NPC_class == CLASS_DROIDEKA))
			{
				if (!PM_AdjustStandAnimForSlope())
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND1, SETANIM_FLAG_NORMAL);
				}
			}
			else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
			{
				if (!PM_AdjustStandAnimForSlope())
				{
					PM_SetAnim(pm, SETANIM_LEGS, SBD_WEAPON_STANDING, SETANIM_FLAG_NORMAL);
				}
			}
			else if (pm->ps->pm_flags & PMF_DUCKED)
			{
				if (!PM_InOnGroundAnim(pm->ps))
				{
					if (!PM_AdjustStandAnimForSlope())
					{
						if (!flipping)
						{
							if (pm->ps->weapon == WP_MELEE ||
								pm->ps->weapon == WP_BLASTER_PISTOL ||
								pm->ps->weapon == WP_BRYAR_PISTOL ||
								pm->ps->weapon == WP_SBD_PISTOL ||
								pm->ps->weapon == WP_BLASTER ||
								pm->ps->weapon == WP_DISRUPTOR ||
								pm->ps->weapon == WP_TUSKEN_RIFLE ||
								pm->ps->weapon == WP_BOWCASTER ||
								pm->ps->weapon == WP_DEMP2 ||
								pm->ps->weapon == WP_FLECHETTE ||
								pm->ps->weapon == WP_ROCKET_LAUNCHER ||
								pm->ps->weapon == WP_CONCUSSION ||
								pm->ps->weapon == WP_REPEATER ||
								pm->ps->weapon == WP_Z6_ROTARY_CANNON)
							{
								PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH2, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH1, SETANIM_FLAG_NORMAL);
							}
						}
					}
				}
			}
			else
			{
				if (pm->ps->legsAnimTimer && PM_LandingAnim(pm->ps->legsAnim))
				{
					//still in a landing anim, let it play
					return;
				}
				if (pm->ps->legsAnimTimer
					&& (pm->ps->legsAnim == BOTH_THERMAL_READY
						|| pm->ps->legsAnim == BOTH_THERMAL_THROW
						|| pm->ps->legsAnim == BOTH_ATTACK10))
				{
					//still in a thermal anim, let it play
					return;
				}
				qboolean saber_in_air = qtrue;

				if (pm->ps->saberInFlight)
				{
					if (PM_SaberInBrokenParry(pm->ps->saberMove) ||
						pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
						PM_DodgeAnim(pm->ps->torsoAnim))
					{
						saber_in_air = qfalse;
					}

					int entNum = pm->ps->saberEntityNum;

					if (entNum > 0 && entNum < ENTITYNUM_WORLD)
					{
						gentity_t* saberEnt = &g_entities[entNum];

						if (saberEnt->inuse && saberEnt->s.pos.trType == TR_STATIONARY)
						{
							saber_in_air = qfalse;
						}
					}
				}
				if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
				{
					//NOTE: stand1 is with the helmet retracted, stand1to2 is the helmet going into place
					PM_SetAnim(pm, SETANIM_BOTH, BOTH_STAND2, SETANIM_FLAG_NORMAL);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
				{
					PM_SetAnim(pm, SETANIM_BOTH, SBD_WEAPON_STANDING, SETANIM_FLAG_NORMAL);
				}
				else if (pm->ps->weapon == WP_SABER
					&& pm->ps->saberInFlight
					&& saber_in_air
					&& (!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
				{
					if (!PM_AdjustStandAnimForSlope())
					{
						if (pm->ps->legsAnim != BOTH_LOSE_SABER && !PM_SaberInMassiveBounce(pm->ps->torsoAnim) || !pm->
							ps->legsAnimTimer)
						{
							switch (pm->gent->client->ps.saberAnimLevel)
							{
							case SS_FAST:
							case SS_TAVION:
							case SS_MEDIUM:
							case SS_STRONG:
							case SS_DESANN:
							case SS_DUAL:
								PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							case SS_BLASTER: // SS_BLASTER (2026-10-14)
								PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							case SS_STAFF:
								PM_SetAnim(pm, SETANIM_LEGS, BOTH_SABERPULL_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							default:;
							}
						}
					}
				}
				else if (pm->ps->weapon == WP_SABER
					&& pm->ps->SaberLength() > 0
					&& (pm->ps->SaberActive() || !g_noIgniteTwirl->integer
						&& !is_holding_block_button_and_attack
						&& !is_holding_block_button)
					&& !pm->ps->saberInFlight
					&& !PM_SaberDrawPutawayAnim(pm->ps->legsAnim))
				{
					if (!PM_AdjustStandAnimForSlope())
					{
						int legs_anim = 0;
						if (((pm->ps->torsoAnim == BOTH_SPINATTACK6 || pm->ps->torsoAnim == BOTH_SPINATTACK6_GRIEV)
							|| pm->ps->torsoAnim == BOTH_SPINATTACK7
							|| pm->ps->torsoAnim == BOTH_SPINATTACKGRIEVOUS
							|| PM_SaberInAttack(pm->ps->saberMove)
							|| PM_SaberInTransitionAny(pm->ps->saberMove))
							&& pm->ps->legsAnim != BOTH_FORCELONGLEAP_LAND
							&& pm->ps->legsAnim != BOTH_FORCEJUMPDASH_LAND
							&& (pm->ps->groundEntityNum == ENTITYNUM_NONE //in air
								|| !PM_JumpingAnim(pm->ps->torsoAnim) && !PM_InAirKickingAnim(pm->ps->torsoAnim)))
						{
							legs_anim = pm->ps->torsoAnim;
						}
						else
						{
							if (is_holding_block_button)
							{
								if ((pm->ps->saberAnimLevel == SS_DUAL)) // SS_BLASTER (2026-10-14)
								{
									legs_anim = PM_BlockingPoseForsaber_anim_levelDual();
								}
								else if (pm->ps->saberAnimLevel == SS_STAFF)
								{
									legs_anim = PM_BlockingPoseForsaber_anim_levelStaff();
								}
								else // 2026-11-10 (audit): the "else if (pm->ps->saberAnimLevel == SS_BLASTER)" branch here was the same code; merged
								{
									legs_anim = PM_BlockingPoseForsaber_anim_levelSingle();
								}
							}
							else
							{
								legs_anim = PM_IdlePoseForsaber_anim_level();
							}
						}
						PM_SetAnim(pm, SETANIM_LEGS, legs_anim, SETANIM_FLAG_NORMAL);
					}
				}
				else if (valid_npc && pm->ps->weapon > WP_SABER && pm->ps->weapon < WP_DET_PACK)
					//Being careful or carrying a 2-handed weapon
				{
					//Squadmates use BOTH_STAND3
					const int old_anim = pm->ps->legsAnim;
					if (old_anim != BOTH_GUARD_LOOKAROUND1 && (old_anim != BOTH_GUARD_IDLE1 && old_anim != BOTH_GUARD_IDLE1_BDROID)
						&& old_anim != BOTH_STAND2TO4
						&& old_anim != BOTH_STAND4TO2 && old_anim != BOTH_STAND4)
					{
						//Don't auto-override the guard idles
						if (!PM_AdjustStandAnimForSlope())
						{
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND3, SETANIM_FLAG_NORMAL);
						}
					}
				}
				else
				{
					if (!PM_AdjustStandAnimForSlope())
					{
						// FIXME: Do we need this here... The imps stand is 4, not 1...
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_IMPERIAL)
						{
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND4, SETANIM_FLAG_NORMAL);
						}
						else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
						{
							PM_SetAnim(pm, SETANIM_LEGS, SBD_WEAPON_STANDING, SETANIM_FLAG_NORMAL);
						}
						else if (pm->ps->weapon == WP_TUSKEN_STAFF)
						{
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND1, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
							{
								if (pm->gent->count)
								{
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND4, SETANIM_FLAG_NORMAL);
								}
								else if (pm->gent->enemy || pm->gent->wait)
								{
									//have an enemy or have had one since we spawned
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND2, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
							else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_WAMPA)
							{
								if (pm->gent->count)
								{
									//holding a victim
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_HOLD_IDLE, SETANIM_FLAG_NORMAL);
								}
								else
								{
									//not holding a victim
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
							else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
							{
								PM_SetAnim(pm, SETANIM_LEGS, SBD_WEAPON_STANDING, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND1, SETANIM_FLAG_NORMAL);
							}
						}
					}
				}
			}
			return;
		}

	//maybe call this every frame, even when moving?
	if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_ATST)
	{
		PM_FootSlopeTrace(nullptr, nullptr);
	}

	//trying to move laterally
	if (pm->ps->eFlags & EF_IN_ATST
		|| pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR
		//does this catch NPCs, too?
		|| pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_WAMPA)
		//does this catch NPCs, too?
	{
		//atst, Rancor & Wampa, only override turn anims on legs (no torso)
		if (pm->ps->legsAnim == BOTH_TURN_LEFT1 || pm->ps->legsAnim == BOTH_TURN_RIGHT1)
		{
			//moving overrides turning
			setAnimFlags |= SETANIM_FLAG_OVERRIDE;
		}
	}
	else
	{
		//all other NPCs...
		if (PM_InSaberAnim(pm->ps->legsAnim)
			&& !PM_SpinningSaberAnim(pm->ps->legsAnim)
			&& !PM_SaberInBrokenParry(pm->ps->saberMove)
			|| PM_SaberStanceAnim(pm->ps->legsAnim)
			|| PM_SaberDrawPutawayAnim(pm->ps->legsAnim)
			|| (pm->ps->legsAnim == BOTH_SPINATTACK6 || pm->ps->legsAnim == BOTH_SPINATTACK6_GRIEV) //not a full-body spin, just spinning the saber
			|| pm->ps->legsAnim == BOTH_SPINATTACK7 //not a full-body spin, just spinning the saber
			|| pm->ps->legsAnim == BOTH_SPINATTACKGRIEVOUS //not a full-body spin, just spinning the saber
			|| pm->ps->legsAnim == BOTH_BUTTON_HOLD
			|| pm->ps->legsAnim == BOTH_BUTTON_RELEASE
			|| pm->ps->legsAnim == BOTH_THERMAL_READY
			|| pm->ps->legsAnim == BOTH_THERMAL_THROW
			|| pm->ps->legsAnim == BOTH_ATTACK10
			|| PM_LandingAnim(pm->ps->legsAnim)
			|| PM_PainAnim(pm->ps->legsAnim)
			|| PM_ForceAnim(pm->ps->legsAnim))
		{
			//legs are in a saber anim, and not spinning, be sure to override it
			setAnimFlags |= SETANIM_FLAG_OVERRIDE;
		}
	}

#define OVERRIDE_ROLL_CHECK g_entities[pm->ps->clientNum].npc_roll_start
	int strafe_anim; // (no initializer: a goto above jumps past it)

	if (pm->ps->pm_flags & PMF_DUCKED || OVERRIDE_ROLL_CHECK)
	{
		bobmove = 0.5f; // ducked characters bob much faster

		if (!PM_InOnGroundAnim(pm->ps) //not on the ground
			&& (!PM_InRollIgnoreTimer(pm->ps) || !pm->ps->legsAnimTimer && pm->cmd.upmove < 0))
		{
			qboolean rolled = qfalse;

			if (PM_RunningAnim(pm->ps->legsAnim)
				|| pm->ps->legsAnim == BOTH_FORCEHEAL_START
				|| PM_CanRollFromSoulCal(pm->ps))
			{
				//roll!
				rolled = PM_TryRoll();
			}
			else if (PM_CrouchAnim(pm->gent->client->ps.legsAnim) &&
				(pm->cmd.buttons & BUTTON_DASH))
			{
				//roll!
				rolled = PM_TryRoll();
			}

			if (OVERRIDE_ROLL_CHECK)
			{
				//roll!
				rolled = PM_TryRoll();
			}

			if (!rolled)
			{
				if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH1WALKBACK, setAnimFlags);
				}
				else
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_CROUCH1WALK, setAnimFlags);
				}
				if (!Q_irand(0, 19))
				{
					//5% chance of making an alert
					AddSoundEvent(pm->gent, pm->ps->origin, 16, AEL_MINOR, qtrue, qtrue);
				}
			}
			else
			{
				//rolling is a little noisy
				AddSoundEvent(pm->gent, pm->ps->origin, 128, AEL_MINOR, qtrue, qtrue);
			}
		}
		// ducked characters never play footsteps

		PM_RemoveSprintFlag(qtrue);
	}
	else if ((strafe_anim = PM_StrafeLegsAnim(is_holding_block_button)) != -1)
	{
		// moving only sideways: a side step (PM_StrafeLegsAnim), not a run / walk with the legs turned
		const qboolean strafe_walk = pm->cmd.buttons & BUTTON_WALKING ? qtrue : qfalse;
		bobmove = strafe_walk ? 0.3f : 0.4f;
		PM_SetAnim(pm, SETANIM_LEGS, strafe_anim, setAnimFlags);
		footstep = strafe_walk ? qfalse : qtrue;
		PM_RemoveSprintFlag(qtrue);
	}
	else if (pm->ps->pm_flags & PMF_BACKWARDS_RUN)
	{
		//running backwards
		if (!(pm->cmd.buttons & BUTTON_WALKING))
		{
			//running backwards
			bobmove = 0.4f; // faster speeds bob faster

			if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
			{
				//This controls saber movement anims //JaceSolaris
				PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUNBACK2), setAnimFlags);
			}
			else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
			{
				//no run anim
				PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALKBACK1), setAnimFlags);
			}
			else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
			{
				//no run anim
				PM_SetAnim(pm, SETANIM_LEGS, SBD_RUNBACK_NORMAL, setAnimFlags);
			}
			else if (!in_camera && pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_DROIDEKA)
			{
				if (pm->ps->legsAnim != BOTH_RUNBACK1)
				{
					if (pm->ps->legsAnim != BOTH_RUN1START)
					{
						//Hmm, he should really start slow and have to accelerate... also need to do this for stopping
						PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN1START, setAnimFlags | SETANIM_FLAG_HOLD);

						if (pm->ps->powerups[PW_GALAK_SHIELD] || pm->gent->flags & FL_SHIELDED)
						{
							TurnBarrierOff(pm->gent);
						}
					}
					else if (!pm->ps->legsAnimTimer)
					{
						PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUNBACK1), setAnimFlags);
					}
				}
				else
				{
					PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUNBACK1), setAnimFlags);
				}
			}
			else
			{
				PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUNBACK1), setAnimFlags);
			}
			footstep = qtrue;
		}
		else
		{
			//walking backwards
			bobmove = 0.3f; // faster speeds bob faster

			if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
			{
				//This controls saber movement anims //JaceSolaris
				// 2026-11-10 (audit): "if (PM_SaberDrawPutawayAnim(pm->ps->torsoAnim))" had the same code in both branches; kept one
				PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALKBACK1), setAnimFlags);
			}
			else if (!in_camera && pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_DROIDEKA)
			{
				if (pm->ps->legsAnim != BOTH_WALKBACK1)
				{
					if (pm->ps->legsAnim != BOTH_RUN1STOP && pm->ps->legsAnim == BOTH_RUNBACK1)
					{
						//Hmm, he should really start slow and have to accelerate... also need to do this for stopping
						PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN1STOP, setAnimFlags | SETANIM_FLAG_HOLD);
					}
					else if (!pm->ps->legsAnimTimer)
					{
						PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALKBACK1), setAnimFlags);
					}
				}
				else
				{
					PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALKBACK1), setAnimFlags);
				}
			}
			else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
			{
				//no run anim
				PM_SetAnim(pm, SETANIM_LEGS, SBD_WALKBACK_NORMAL, setAnimFlags);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALKBACK1), setAnimFlags);
			}
			if (!Q_irand(0, 9))
			{
				//10% chance of a small alert, mainly for the sand_creature
				AddSoundEvent(pm->gent, pm->ps->origin, 16, AEL_MINOR, qtrue, qtrue);
			}
		}

		PM_RemoveSprintFlag(qtrue);
	}
	else
	{
		if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
		{
			bobmove = 0.3f; // walking bobs slow
			if (pm->ps->weapon == WP_NONE)
			{
				//helmet retracted
				PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_WALK1), SETANIM_FLAG_NORMAL);
			}
			else
			{
				//helmet in place
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_WALK2, SETANIM_FLAG_NORMAL);
			}
			AddSoundEvent(pm->gent, pm->ps->origin, 128, AEL_SUSPICIOUS, qtrue, qtrue);
		}
		else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD && pm->cmd.buttons & BUTTON_WALKING)
		{
			// SJE 2026-12-02: walking only; when running the SBD now gets SBD_RUNING_WEAPON below (this caught running too,
			// so the SBD never got its run anim)
			PM_SetAnim(pm, SETANIM_LEGS, SBD_WALK_NORMAL, setAnimFlags);
		}
		else
		{
			if (!(pm->cmd.buttons & BUTTON_WALKING))
			{
				//running
				bobmove = 0.4f; // faster speeds bob faster

				////////////////////////////////////////////// saber running anims ///////////////////////////////////////////
				if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
				{
					if (pm->ps->saberAnimLevel == SS_STAFF)
					{
						if ((pm->ps->forcePowersActive & (1 << FP_SPEED)) != 0)
						{
							PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT), setAnimFlags);
						}
						else
						{
							if (is_wanting_sprint) // staff sprint here
							{
								PM_SetAnim(pm, SETANIM_BOTH, BOTH_RUN_STAFF, setAnimFlags);

								PM_HandleSprint(qtrue);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);

								PM_RemoveSprintFlag(qtrue);
							}
						}
					}
					else if (pm->ps->saberAnimLevel == SS_DUAL)
					{
						if ((pm->ps->forcePowersActive & (1 << FP_SPEED)) != 0)
						{
							PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT), setAnimFlags);
						}
						else
						{
							if (is_wanting_sprint) //dual sprint here
							{
								if (pm->ps->saber[0].type == SABER_DUAL_GRIE)
								{
									PM_SetAnim(pm, SETANIM_BOTH, BOTH_RUN7, setAnimFlags);
								}
								else if (pm->ps->saber[0].type == SABER_DUAL_GRIE4)
								{
									PM_SetAnim(pm, SETANIM_BOTH, BOTH_RUN7, setAnimFlags);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_BOTH, BOTH_RUN_DUAL, setAnimFlags);
								}

								PM_HandleSprint(qtrue);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);

								PM_RemoveSprintFlag(qtrue);
							}
						}
					}
					else if (pm->ps->saberAnimLevel == SS_FAST
						|| pm->ps->saberAnimLevel == SS_MEDIUM
						|| pm->ps->saberAnimLevel == SS_STRONG
						|| pm->ps->saberAnimLevel == SS_DESANN
						|| pm->ps->saberAnimLevel == SS_BLASTER // SS_BLASTER (2026-10-14)
						|| pm->ps->saberAnimLevel == SS_TAVION)
					{
						if ((pm->ps->forcePowersActive & (1 << FP_SPEED)) != 0)
						{
							PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT), setAnimFlags);
						}
						else
						{
							if (is_wanting_sprint)
							{
								PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT_SABER), setAnimFlags);

								PM_HandleSprint(qtrue);
							}
							else
							{
								if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND || pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)
								{
									PM_SetAnim(pm, SETANIM_BOTH, BOTH_RUN_STAFF, setAnimFlags);
								}
								else if (pm->ps->saber[0].type == SABER_SINGLE_YODA) //saber yoda
								{
									PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_RUN10), setAnimFlags);
								}
								else if (pm->ps->saber[0].type == SABER_DUAL_GRIE) //saber kylo
								{
									PM_SetAnim(pm, SETANIM_BOTH, BOTH_RUN7, setAnimFlags);
								}
								else if (pm->ps->saber[0].type == SABER_DUAL_GRIE4) //saber kylo
								{
									PM_SetAnim(pm, SETANIM_BOTH, BOTH_RUN7, setAnimFlags);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);
								}
								PM_RemoveSprintFlag(qtrue);
							}
						}
					}
				} // NON SABER WEAPONS RUNNING
				else if (pm->ps &&
					(pm->ps->weapon == WP_BLASTER_PISTOL || pm->ps->weapon == WP_BRYAR_PISTOL))
				{
					if (is_wanting_sprint)
					{
						if (!pm->ps->weaponTime) //not firing
						{
							PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT_PISTOL), setAnimFlags); // full sprint anim (SJE 2026-12-02: was BOTH_SPRINT)
						}
						else
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);// sprinting and firing, so use legs anim
						}

						PM_HandleSprint(qtrue);
					}
					else
					{
						if (!pm->ps->weaponTime) //not firing and not sprinting
						{
							PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_JOG_PISTOL), setAnimFlags); // run anim (SJE 2026-12-02: was BOTH_RUN5)
						}
						else
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags); // running and firing, so use legs anim
						}

						PM_RemoveSprintFlag(qtrue);
					}
				}
				else if (pm->ps &&
					(pm->ps->weapon == WP_BOWCASTER ||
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
						pm->ps->weapon == WP_THERMAL || // SJE 2026-12-03: explosives jog / sprint too (BOTH_JOG_GRENADE ..., MD9)
						pm->ps->weapon == WP_DET_PACK ||
						pm->ps->weapon == WP_TRIP_MINE))
				{
					if (!in_camera && pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_DROIDEKA)
					{
						if (pm->ps->legsAnim != BOTH_RUN1)
						{
							if (pm->ps->legsAnim != BOTH_RUN1START)
							{
								//Hmm, he should really start slow and have to accelerate... also need to do this for stopping
								PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN1START, setAnimFlags | SETANIM_FLAG_HOLD);

								TurnBarrierOff(pm->gent);
							}
							else if (!pm->ps->legsAnimTimer)
							{
								PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);
						}
					}
					else
					{
						if (is_wanting_sprint)
						{
							if (!pm->ps->weaponTime) //not firing
							{
								PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT_BLASTER), setAnimFlags); // full sprint anim (SJE 2026-12-02: was BOTH_RUN3_MP)
							}
							else
							{
								PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_JOG_BLASTER), setAnimFlags);// sprinting and firing, so use legs anim (SJE 2026-12-02: was BOTH_RUN3)
							}

							PM_HandleSprint(qtrue);
						}
						else
						{
							if (!pm->ps->weaponTime) //not firing and not sprinting
							{
								PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_JOG_BLASTER), setAnimFlags); // run anim (SJE 2026-12-02: was BOTH_RUN3)
							}
							else
							{
								PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_JOG_BLASTER), setAnimFlags); // running and firing, so use legs anim (SJE 2026-12-02: was BOTH_RUN3)
							}

							PM_RemoveSprintFlag(qtrue);
						}
					}
				}
				else if (pm->ps->weapon == WP_SBD_PISTOL)
				{
					PM_SetAnim(pm, SETANIM_LEGS, SBD_RUNING_WEAPON, setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_JAWA)
				{
					PM_SetAnim(pm, SETANIM_BOTH, BOTH_RUN4, setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VADER)
				{
					PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_VADERRUN1), setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
				{
					//no run anim
					PM_SetAnim(pm, SETANIM_LEGS, SBD_RUNING_WEAPON, setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
				{
					//no run anim
					PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALK1), setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->ps.forcePowersActive & 1 << FP_SPEED
					&& pm->gent->client->ps.forcePowerLevel[FP_SPEED] > FORCE_LEVEL_1)
				{
					//in force speed
					PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_SPRINT), setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_WOOKIE)
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN7, setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GRAN)
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN7, setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->ps.forcePowersActive & 1 << FP_RAGE)
				{
					//in force rage
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN7, setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_TUSKEN)
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN7, setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_NOGHRI)
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN8, setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_MARK1)
				{
					PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_MARK2)
				{
					PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_ATST)
				{
					if (pm->ps->legsAnim != BOTH_RUN1)
					{
						if (pm->ps->legsAnim != BOTH_RUN1START)
						{
							//Hmm, he should really start slow and have to accelerate... also need to do this for stopping
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN1START, setAnimFlags | SETANIM_FLAG_HOLD);
						}
						else if (!pm->ps->legsAnimTimer)
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);
					}
				}
				else if (!in_camera && pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_DROIDEKA)
				{
					if (pm->ps->legsAnim != BOTH_RUN1)
					{
						if (pm->ps->legsAnim != BOTH_RUN1START)
						{
							//Hmm, he should really start slow and have to accelerate... also need to do this for stopping
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN1START, setAnimFlags | SETANIM_FLAG_HOLD);

							TurnBarrierOff(pm->gent);
						}
						else if (!pm->ps->legsAnimTimer)
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);
					}
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_WAMPA)
				{
					if (pm->gent->NPC && pm->gent->NPC->stats.runSpeed == 300)
					{
						//full on run, on all fours
						PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), SETANIM_FLAG_NORMAL);
					}
					else
					{
						//regular, upright run
						PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN2), SETANIM_FLAG_NORMAL);
					}
				}
				else if (pm->gent &&
					pm->gent->client &&
					pm->gent->client->NPC_class != CLASS_WAMPA &&
					pm->gent->client->NPC_class != CLASS_RANCOR &&
					pm->gent->client->NPC_class != CLASS_DROIDEKA)
				{
					// SJE 2026-12-02: fists, no weapon, explosives, saber off - and now every other weapon without a run anim
					// of its own above (e.g. the Noghri stick or Tusken staff on another class), which got no anim at all
					// (the legs kept their last anim); as MP
					if ((pm->ps->forcePowersActive & (1 << FP_SPEED)) != 0)
					{
						PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_SPRINT), setAnimFlags);
					}
					else
					{
						if (is_wanting_sprint)
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_SPRINT_SABER_MP), setAnimFlags);

							PM_HandleSprint(qtrue);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_RUN1), setAnimFlags);

							PM_RemoveSprintFlag(qtrue);
						}
					}
				}
				footstep = qtrue;
			}
			else
			{
				if (((pm->ps->PlayerEffectFlags & (1 << PEF_SPRINTING)) != 0) ||
					((pm->ps->PlayerEffectFlags & (1 << PEF_WEAPONSPRINTING)) != 0))
				{
					PM_RemoveSprintFlag(qtrue);
				}
				//walking forward saber
				bobmove = 0.3f; // walking bobs slow

				if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
				{
					if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
					{
						//player
						if (pm->ps->saberAnimLevel == SS_DUAL)
						{
							if (PM_SaberDrawPutawayAnim(pm->ps->torsoAnim))
							{
								PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK1), setAnimFlags);
							}
							else
							{
								if (is_holding_block_button)
								{
									PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK2), setAnimFlags);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK1), setAnimFlags);
								}
							}
						}
						else if (pm->ps->saberAnimLevel == SS_STAFF)
						{
							if (PM_SaberDrawPutawayAnim(pm->ps->torsoAnim))
							{
								PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK1), setAnimFlags);
							}
							else
							{
								if (is_holding_block_button)
								{
									PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK2), setAnimFlags);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_LEGS, BOTH_WALK_STAFF, setAnimFlags);
								}
							}
						}
						else if (pm->ps->saberAnimLevel == SS_TAVION ||
							pm->ps->saberAnimLevel == SS_DESANN ||
							pm->ps->saberAnimLevel == SS_BLASTER || // SS_BLASTER (2026-10-14)
							pm->ps->saberAnimLevel == SS_STRONG ||
							pm->ps->saberAnimLevel == SS_MEDIUM ||
							pm->ps->saberAnimLevel == SS_FAST)
						{
							if (PM_SaberDrawPutawayAnim(pm->ps->torsoAnim))
							{
								PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK1), setAnimFlags);
							}
							else
							{
								if (is_holding_block_button)
								{
									PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK2), setAnimFlags);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK1), setAnimFlags);
								}
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK1), setAnimFlags);
						}
						PM_RemoveSprintFlag(qtrue);
					}
					else
					{
						if (pm->ps->saberAnimLevel == SS_DUAL)
						{
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_WALK_DUAL, setAnimFlags);
						}
						else if (pm->ps->saberAnimLevel == SS_STAFF)
						{
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_WALK_STAFF, setAnimFlags);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelSaberWalkAnim(BOTH_WALK2), setAnimFlags);
						}
					}
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_WAMPA)
				{
					if (pm->gent->health <= 50)
					{
						//hurt walk
						PM_SetAnim(pm, SETANIM_LEGS, BOTH_WALK2, SETANIM_FLAG_NORMAL);
					}
					else
					{
						//normal walk
						PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALK1), SETANIM_FLAG_NORMAL);
					}
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_MARK1)
				{
					//no run anim
					PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_WALK1), setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_MARK2)
				{
					//no run anim
					PM_SetAnim(pm, SETANIM_BOTH, PM_ModelMoveAnim(BOTH_WALK1), setAnimFlags);
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
				{
					//no run anim
					PM_SetAnim(pm, SETANIM_BOTH, SBD_WALK_NORMAL, setAnimFlags);
				}
				else if (!in_camera && pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_DROIDEKA)
				{
					if (pm->ps->legsAnim != BOTH_WALK1 && pm->cmd.forwardmove > 0)
					{
						if (pm->ps->legsAnim != BOTH_RUN1STOP && pm->ps->legsAnim == BOTH_RUN1)
						{
							//Hmm, he should really start slow and have to accelerate... also need to do this for stopping
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_RUN1STOP, setAnimFlags | SETANIM_FLAG_HOLD);
						}
						else if (!pm->ps->legsAnimTimer)
						{
							PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALK1), setAnimFlags);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALK1), setAnimFlags);
					}
				}
				else
				{
					// add gun walk animas somehow
					PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(BOTH_WALK1), SETANIM_FLAG_OVERRIDE);
				}
				//Enemy NPCs always make footsteps for the benefit of the player
				if (pm->gent
					&& pm->gent->NPC
					&& pm->gent->client
					&& pm->gent->client->playerTeam != TEAM_PLAYER)
				{
					footstep = qtrue;
				}
				else if (!Q_irand(0, 9))
				{
					//10% chance of a small alert, mainly for the sand_creature
					AddSoundEvent(pm->gent, pm->ps->origin, 16, AEL_MINOR, qtrue, qtrue);
				}

				PM_RemoveSprintFlag(qtrue);
			}
		}
	}

	if (pm->gent != nullptr)
	{
		if (pm->gent->client->renderInfo.legsFpsMod > 2)
		{
			pm->gent->client->renderInfo.legsFpsMod = 2;
		}
		else if (pm->gent->client->renderInfo.legsFpsMod < 0.5)
		{
			pm->gent->client->renderInfo.legsFpsMod = 0.5;
		}
	}

DoFootSteps:

	PM_TorsoLeaveSprint(); // (DH 2026-12-10) the torso out of the sprint when the legs are (the stun baton)

	// check for footstep / splash sounds
	old = pm->ps->bobCycle;
	bobmove = 0.3F;
	pm->ps->bobCycle = (old + PM_BobCycleStep(bobmove)) & 255;

	// if we just crossed a cycle boundary, play an apropriate footstep event
	if ((old + 64 ^ pm->ps->bobCycle + 64) & 128)
	{
		if (pm->watertype & CONTENTS_LADDER)
		{
			if (!pm->noFootsteps)
			{
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
				{
					// on ladder
					PM_AddEvent(EV_FOOTSTEP_METAL);
				}
				else
				{
					PM_AddEvent(PM_FootstepForSurface()); //still on ground
				}
			}
			if (pm->gent && pm->gent->s.number == 0)
			{
				AddSoundEvent(pm->gent, pm->ps->origin, 128, AEL_MINOR, qtrue);
			}
		}
		else if (pm->waterlevel == 0)
		{
			// on ground will only play sounds if running
			if (footstep)
			{
				if (!pm->noFootsteps)
				{
					PM_AddEvent(PM_FootstepForSurface());
				}
				if (pm->gent && pm->gent->s.number == 0)
				{
					vec3_t bottom = {};

					VectorCopy(pm->ps->origin, bottom);
					bottom[2] += pm->mins[2];
					AddSoundEvent(pm->gent, bottom, 256, AEL_MINOR, qtrue, qtrue);
				}
			}
		}
		else if (pm->waterlevel == 1)
		{
			// splashing
			if (pm->ps->waterHeightLevel >= WHL_KNEES)
			{
				PM_AddEvent(EV_FOOTWADE);
			}
			else
			{
				PM_AddEvent(EV_FOOTSPLASH);
			}
			if (pm->gent && pm->gent->s.number == 0)
			{
				vec3_t bottom = {};

				VectorCopy(pm->ps->origin, bottom);
				bottom[2] += pm->mins[2];
				AddSoundEvent(pm->gent, pm->ps->origin, 384, AEL_SUSPICIOUS, qfalse, qtrue); //was bottom
				AddSightEvent(pm->gent, pm->ps->origin, 512, AEL_MINOR);
			}
		}
		else if (pm->waterlevel == 2)
		{
			PM_AddEvent(EV_FOOTWADE);
			if (pm->gent && pm->gent->s.number == 0)
			{
				AddSoundEvent(pm->gent, pm->ps->origin, 256, AEL_MINOR, qfalse, qtrue);
				AddSightEvent(pm->gent, pm->ps->origin, 512, AEL_SUSPICIOUS);
			}
		}
		else
		{
			// or no sound when completely underwater...?
			PM_AddEvent(EV_SWIM);
		}
	}
}

/*
==============
PM_WaterEvents

Generate sound events for entering and leaving water
==============
*/
static void PM_WaterEvents()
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
		if (pm->gent)
		{
			if (VectorLengthSquared(pm->ps->velocity) > 40000)
			{
				impact_splash = qtrue;
			}

			if (pm->ps->clientNum < MAX_CLIENTS)
			{
				AddSoundEvent(pm->gent, pm->ps->origin, 384, AEL_SUSPICIOUS);
				AddSightEvent(pm->gent, pm->ps->origin, 512, AEL_SUSPICIOUS);
			}
		}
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
		if (pm->gent && VectorLengthSquared(pm->ps->velocity) > 40000)
		{
			impact_splash = qtrue;
		}
		if (pm->gent && pm->ps->clientNum < MAX_CLIENTS)
		{
			AddSoundEvent(pm->gent, pm->ps->origin, 384, AEL_SUSPICIOUS);
			AddSightEvent(pm->gent, pm->ps->origin, 512, AEL_SUSPICIOUS);
		}
	}

	if (impact_splash)
	{
		//play the splash effect
		trace_t tr;
		vec3_t axis[3]{}, angs = {}, start = {}, end = {};

		VectorSet(angs, 0, pm->gent->currentAngles[YAW], 0);
		AngleVectors(angs, axis[2], axis[1], axis[0]);

		VectorCopy(pm->ps->origin, start);
		VectorCopy(pm->ps->origin, end);

		// FIXME: set start and end better
		start[2] += 10;
		end[2] -= 40;

		gi.trace(&tr, start, vec3_origin, vec3_origin, end, pm->gent->s.number, MASK_WATER,
			static_cast<EG2_Collision>(0), 0);

		if (tr.fraction < 1.0f)
		{
			if (tr.contents & CONTENTS_LAVA)
			{
				G_PlayEffect("env/lava_splash", tr.endpos, axis);
			}
			else if (tr.contents & CONTENTS_SLIME)
			{
				G_PlayEffect("env/acid_splash", tr.endpos, axis);
			}
			else //must be water
			{
				G_PlayEffect("env/water_impact", tr.endpos, axis);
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

		if (pm->gent && pm->ps->clientNum < MAX_CLIENTS)
		{
			AddSoundEvent(pm->gent, pm->ps->origin, 256, AEL_MINOR);
			AddSightEvent(pm->gent, pm->ps->origin, 384, AEL_MINOR);
		}
	}

	//
	// check for head just coming out of water
	//
	if (pml.previous_waterlevel == 3 && pm->waterlevel != 3)
	{
		if (!pm->gent || !pm->gent->client || pm->gent->client->airOutTime < level.time + 2000)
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
		if (pm->gent && pm->ps->clientNum < MAX_CLIENTS)
		{
			AddSoundEvent(pm->gent, pm->ps->origin, 256, AEL_MINOR);
			AddSightEvent(pm->gent, pm->ps->origin, 384, AEL_SUSPICIOUS);
		}
	}
}

/*
===============
PM_BeginWeaponChange
===============
*/
static void PM_BeginWeaponChange(const int weapon)
{
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean is_sprinting = ((pm->ps->PlayerEffectFlags & 1 << PEF_SPRINTING) != 0) ? qtrue : qfalse;

	gentity_t* gent = pm->gent;
	gclient_t* gcl = gent ? gent->client : NULL;

	if (gent && gent->client && gent->client->pers.enterTime >= level.time - 500)
	{
		//just entered map
		if (weapon == WP_NONE && pm->ps->weapon != weapon)
		{
			//don't switch to weapon none if just entered map
			return;
		}
	}

	if (weapon < WP_NONE || weapon >= WP_NUM_WEAPONS)
	{
		return;
	}

	if (!BG_HasWeapon(pm->ps, weapon))
	{
		return;
	}

	if (pm->ps->weaponstate == WEAPON_DROPPING || pm->ps->weaponstate == WEAPON_RELOADING)
	{
		return;
	}

	if (pm->ps->weapon != WP_BLASTER_PISTOL)
	{
		//Changing weaps, remove dual weaps
		pm->ps->eFlags &= ~EF2_DUAL_WEAPONS;
	}

	if (pm->ps->weapon == WP_SABER && (is_holding_block_button || is_holding_block_button_and_attack || is_sprinting))
	{
		return;
	}

	if (gent && gent->client && gent->client->NPC_class == CLASS_SBD)
	{ // SBD is stuck with 1 weapon
		return;
	}

	if (cg.time > 0)
	{
		//this way we don't get that annoying change weapon sound every time a map starts
		PM_AddEvent(EV_CHANGE_WEAPON);
	}

	if ((pm->ps->communicatingflags & (1u << CF_AIMINGGUN)) != 0u)
	{
		PM_RemoveGunnerAimFlag(qtrue);
	}

	pm->ps->weaponstate = WEAPON_DROPPING;
	pm->ps->weaponTime += 200;

	if (gent && gent->client && gent->client->NPC_class == CLASS_GALAKMECH)
	{
		if (gent->alt_fire)
		{
			//FIXME: attack delay?
			PM_SetAnim(pm, SETANIM_TORSO, TORSO_DROPWEAP3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
			//FIXME: attack delay?
			PM_SetAnim(pm, SETANIM_TORSO, TORSO_DROPWEAP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else
	{
		if (!(pm->ps->eFlags & EF_HELD_BY_WAMPA)
			&& (!gent || !G_IsRidingVehicle(gent))
			&& (!gcl || !PM_InLedgeMove(gcl->ps.torsoAnim)))
		{
			PM_SetAnim(pm, SETANIM_TORSO, TORSO_DROPWEAP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}

	// turn of any kind of zooming when weapon switching....except the LA Goggles
	if (pm->ps->clientNum == 0 && cg.weaponSelect != WP_NONE)
	{
		if (cg.zoomMode > 0 && cg.zoomMode < 3)
		{
			cg.zoomMode = 0;
			cg.zoomTime = cg.time;
		}
	}

	if (gent
		&& gent->client
		&& (gent->client->NPC_class == CLASS_ATST || gent->client->NPC_class == CLASS_RANCOR || gent->client->NPC_class == CLASS_DROIDEKA))
	{
		if (pm->ps->clientNum < MAX_CLIENTS)
		{
			gi.cvar_set("cg_thirdperson", "1");
		}
	}
	else if (weapon == WP_SABER)
	{
		//going to switch to lightsaber
	}
	else
	{
		if (pm->ps->weapon == WP_SABER)
		{
			//going to switch away from saber
			if (gent)
			{
				if (pm->ps->SaberActive())
				{
					G_SoundOnEnt(gent, CHAN_WEAPON, "sound/weapons/saber/saberoffquick.mp3");
				}
			}
			if (!G_IsRidingVehicle(gent))
			{
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					PM_SetSaberMove(LS_PUTAWAY);
				}
				else
				{
					if (!g_noIgniteTwirl->integer && !IsSurrendering(gent))
					{
						if (PM_RunningAnim(pm->ps->legsAnim) ||
							pm->ps->groundEntityNum == ENTITYNUM_NONE ||
							in_camera)
						{
							PM_SetSaberMove(LS_PUTAWAY);
						}
						else if (PM_WalkingAnim(pm->ps->legsAnim))
						{
							PM_SetSaberMove(LS_PUTAWAY);
						}
					}
				}
			}
		}
		//put this back in because saberActive isn't being set somewhere else anymore
		pm->ps->SaberDeactivate();
		pm->ps->SetSaberLength(0.0f);
	}
}

/*
===============
PM_FinishWeaponChange
===============
*/
static void PM_FinishWeaponChange()
{
	qboolean true_switch = qtrue;

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;

	if (pm->gent && pm->gent->client && pm->gent->client->pers.enterTime >= level.time - 500)
	{
		//just entered map
		if (pm->cmd.weapon == WP_NONE && pm->ps->weapon != pm->cmd.weapon)
		{
			//don't switch to weapon none if just entered map
			return;
		}
	}
	int weapon = pm->cmd.weapon;

	if (weapon < WP_NONE || weapon >= WP_NUM_WEAPONS)
	{
		weapon = WP_NONE;
	}

	if (!BG_HasWeapon(pm->ps, weapon))
	{
		weapon = WP_NONE;
	}

	if (pm->ps->weapon == weapon)
	{
		true_switch = qfalse;
	}

	pm->ps->weapon = weapon;
	pm->ps->weaponstate = WEAPON_RAISING;
	pm->ps->weaponTime += 250;

	if (pm->gent && pm->gent->client && (pm->gent->client->NPC_class == CLASS_ATST || pm->gent->client->NPC_class == CLASS_DROIDEKA))
	{
		//do nothing
	}
	else if (weapon == WP_EMPLACED_GUN && !(pm->ps->eFlags & EF_LOCKED_TO_WEAPON))
	{
		if (pm->gent)
		{
			// remove the sabre if we had it.
			G_RemoveWeaponModels(pm->gent);
			//holster sabers
			wp_saber_add_holstered_g2_saber_models(pm->gent);
			G_CreateG2AttachedWeaponModel(pm->gent, "models/map_objects/hoth/eweb_model.glm",
				pm->gent->handRBolt, 0);
		}

		if (!(pm->ps->eFlags & EF_HELD_BY_WAMPA))
		{
			if (pm->ps->weapon != WP_THERMAL
				&& pm->ps->weapon != WP_TRIP_MINE
				&& pm->ps->weapon != WP_DET_PACK
				&& !G_IsRidingVehicle(pm->gent))
			{
				PM_SetAnim(pm, SETANIM_TORSO, TORSO_RAISEWEAP1, SETANIM_FLAG_HOLD);
			}
		}

		if (pm->ps->clientNum < MAX_CLIENTS
			&& cg_gunAutoFirst.integer
			&& !PM_RidingVehicle()
			//			&& oldWeap == WP_SABER
			&& weapon != WP_NONE)
		{
			gi.cvar_set("cg_thirdperson", "0");
		}
		pm->ps->saberMove = LS_NONE;
		pm->ps->saberBlocking = BLK_NO;
		pm->ps->saberBlocked = BLOCKED_NONE;
	}
	else if (weapon == WP_SABER)
	{
		//turn on the lightsaber
		if (pm->gent)
		{
			// remove gun if we had it.
			G_RemoveWeaponModels(pm->gent);
			//and remove holstered saber models
			G_RemoveHolsterModels(pm->gent);
		}

		if (!pm->ps->saberInFlight || pm->ps->dualSabers)
		{
			//if it's not in flight or lying around, turn it on!
			if (true_switch)
			{
				//actually did switch weapons, turn it on
				if (PM_RidingVehicle())
				{
					//only turn on the first saber's first blade...?
					pm->ps->SaberBladeActivate(0, 0);
				}
				else
				{
					pm->ps->SaberActivate();
					if (pm->gent && pm->ps->dualSabers && pm->gent->weaponModel[1] == -1)
					{
						G_RemoveHolsterModels(pm->gent);
						WP_SaberAddG2SaberModels(pm->gent, qtrue);
					}
				}
				pm->ps->SetSaberLength(0.0f);
			}

			if (pm->gent)
			{
				WP_SaberAddG2SaberModels(pm->gent);
			}
		}
		else
		{
			//
		}

		if (pm->gent)
		{
			wp_saber_init_blade_data(pm->gent);
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
			{
				gi.cvar_set("cg_thirdperson", "1");
			}
		}
		if (true_switch)
		{
			//actually did switch weapons, play anim
			if (!G_IsRidingVehicle(pm->gent))
			{
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					PM_SetSaberMove(LS_DRAW);
				}
				else
				{
					if (!g_noIgniteTwirl->integer &&
						!IsSurrendering(pm->gent) &&
						!is_holding_block_button_and_attack &&
						!is_holding_block_button)
					{
						if (PM_RunningAnim(pm->ps->legsAnim) ||
							pm->ps->groundEntityNum == ENTITYNUM_NONE ||
							in_camera)
						{
							//running or in air or in camera
							PM_SetSaberMove(LS_DRAW);
						}
						else if (PM_WalkingAnim(pm->ps->legsAnim))
						{
							//walking
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							//standing
							if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
								|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND) //saber backhand
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_DOOKU_SMALLDRAW,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_UNSTABLE ||
								pm->ps->saber[0].type == SABER_SINGLE_KYLO_REN)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERSTANCE_STANCE_ALT,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_SINGLE_OBIWAN) //saber kylo
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SHOWOFF_OBI,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_SFX || pm->ps->saber[0].type == SABER_SINGLE_REY)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_DUAL_GRIE || pm->ps->saber[0].type == SABER_DUAL_GRIE4)
							{
								PM_SetSaberMove(LS_DRAW3);
							}
							else
							{
								PM_SetSaberMove(LS_DRAW2);
							}
						}
					}
					else
					{
						if ((PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim))
							&& pm->ps->saberBlockingTime < cg.time && !IsSurrendering(pm->gent))
						{
							//running w/1-handed weapon uses full-body anim
							int set_flags = SETANIM_FLAG_NORMAL;
							if (PM_LandingAnim(pm->ps->torsoAnim))
							{
								set_flags = SETANIM_FLAG_OVERRIDE;
							}
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
						}
						else
						{
							if (!IsSurrendering(pm->gent))
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
					}
				}
			}
		}
	}
	else
	{
		//switched away from saber
		if (pm->gent)
		{
			// remove the sabre if we had it.
			G_RemoveWeaponModels(pm->gent);
			//holster sabers
			wp_saber_add_holstered_g2_saber_models(pm->gent);
			if (weaponData[weapon].weaponMdl[0])
			{
				//might be NONE, so check if it has a model
				G_CreateG2AttachedWeaponModel(pm->gent, weaponData[weapon].weaponMdl, pm->gent->handRBolt, 0);

				if (weapon == WP_BLASTER_PISTOL && (pm->gent && pm->gent->client && pm->gent->client->NPC_class ==
					CLASS_MANDO))
				{
					G_CreateG2AttachedWeaponModel(pm->gent, weaponData[WP_BLASTER_PISTOL].weaponMdl,
						pm->gent->handLBolt, 1);
					pm->ps->eFlags |= EF2_DUAL_WEAPONS;
				}
				else
				{
					pm->ps->eFlags &= ~EF2_DUAL_WEAPONS;
				}

				if (pm->gent->client->NPC_class == CLASS_DROIDEKA)
				{
					G_CreateG2AttachedWeaponModel(pm->gent, weaponData[WP_DROIDEKA].weaponMdl, pm->gent->handLBolt, 1);
				}
			}
		}

		if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
		{
			if (pm->gent->alt_fire)
			{
				//FIXME: attack delay?
				PM_SetAnim(pm, SETANIM_TORSO, TORSO_RAISEWEAP3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				//FIXME: attack delay?
				PM_SetAnim(pm, SETANIM_TORSO, TORSO_RAISEWEAP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
		else
		{
			if (!(pm->ps->eFlags & EF_HELD_BY_WAMPA))
			{
				if (pm->ps->weapon != WP_THERMAL
					&& pm->ps->weapon != WP_TRIP_MINE
					&& pm->ps->weapon != WP_DET_PACK
					&& !G_IsRidingVehicle(pm->gent))
				{
					PM_SetAnim(pm, SETANIM_TORSO, TORSO_RAISEWEAP1, SETANIM_FLAG_HOLD);
				}
			}
		}

		if (pm->ps->clientNum < MAX_CLIENTS
			&& cg_gunAutoFirst.integer
			&& !PM_RidingVehicle()
			//			&& oldWeap == WP_SABER
			&& weapon != WP_NONE)
		{
			gi.cvar_set("cg_thirdperson", "0");
		}
		pm->ps->saberMove = LS_NONE;
		pm->ps->saberBlocking = BLK_NO;
		pm->ps->saberBlocked = BLOCKED_NONE;
	}

	if (weapon != WP_BLASTER_PISTOL)
	{
		pm->ps->eFlags &= ~EF2_DUAL_WEAPONS;
	}
}

static qboolean PM_EnemyInFrontCloseRange(void)
{
	gentity_t* self = pm->gent;

	if (!self || !self->client)
	{
		return qfalse;
	}

	vec3_t start = {};
	VectorCopy(self->currentOrigin, start);
	start[2] += 24.0f; // NPC eye height

	// 350 units = close range
	const float range = 350.0f;

	// widen arc: trace forward, 45° left, 45° right
	const float arcDegrees = 45.0f;

	// angles to test
	float baseAngles[3] = {};
	VectorCopy(self->client->ps.viewangles, baseAngles);

	float testAngles[3] = {};

	// three directions: center, left, right
	const int numTests = 3;
	float yawOffsets[numTests] = { 0.0f, -arcDegrees, arcDegrees };

	for (int i = 0; i < numTests; i++)
	{
		VectorCopy(baseAngles, testAngles);
		testAngles[YAW] += yawOffsets[i];

		vec3_t forward = {}, end = {};
		AngleVectors(testAngles, forward, NULL, NULL);
		VectorMA(start, range, forward, end);

		trace_t tr;

		gi.trace(&tr, start, vec3_origin, vec3_origin, end, self->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);

		if (tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_MAX_NORMAL)
		{
			continue;
		}

		gentity_t* hit = &g_entities[tr.entityNum];

		if (!hit || !hit->client)
		{
			continue;
		}

		if (hit->health <= 0)
		{
			continue;
		}

		// must be enemy
		if (hit->client->playerTeam == self->client->playerTeam)
		{
			continue;
		}

		// enemy detected in widened arc
		return qtrue;
	}

	return qfalse;
}

static int PM_ReadyPoseForSaberAnimLevelNPC()
{
	int anim = BOTH_STAND2;

	qboolean enemyInFront = PM_EnemyInFrontCloseRange();
	const qboolean enemy_far = (enemyInFront == qfalse) ? qtrue : qfalse; // 3.0 meters = 300 units

	if (PM_RidingVehicle())
	{
		return -1;
	}

	switch (pm->ps->saberAnimLevel)
	{
	case SS_DUAL:
		anim = BOTH_SABERDUAL_STANCE;
		break;
	case SS_STAFF:
	case SS_BLASTER: // SS_BLASTER (2026-10-14)
		anim = BOTH_SABERSTAFF_STANCE;
		break;
	case SS_TAVION:
		if (enemy_far == qtrue)
		{
			if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_UNSTABLE || pm->ps->saber[0].type == SABER_SINGLE_KYLO_REN)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_OBIWAN))
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_REY) //saber backhand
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
	case SS_FAST:
		if (enemy_far == qtrue)
		{
			if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_UNSTABLE || pm->ps->saber[0].type == SABER_SINGLE_KYLO_REN)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_OBIWAN))
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_REY) //saber backhand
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
	case SS_STRONG:
		if (enemy_far == qtrue)
		{
			if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_UNSTABLE || pm->ps->saber[0].type == SABER_SINGLE_KYLO_REN)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_OBIWAN))
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_REY) //saber backhand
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
			if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_UNSTABLE || pm->ps->saber[0].type == SABER_SINGLE_KYLO_REN)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_OBIWAN))
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_REY) //saber backhand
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
			if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_UNSTABLE || pm->ps->saber[0].type == SABER_SINGLE_KYLO_REN)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_OBIWAN))
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_REY) //saber backhand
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
			anim = BOTH_STAND2;
		}
		break;
	case SS_NONE:
	default:
		if (enemy_far == qtrue)
		{
			if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
			{
				anim = BOTH_SABERYODA_STANCE;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)) //saber backhand
			{
				anim = BOTH_SABERBACKHAND_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_UNSTABLE || pm->ps->saber[0].type == SABER_SINGLE_KYLO_REN)) //saber kylo
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else if ((pm->ps->saber[0].type == SABER_SINGLE_OBIWAN))
			{
				anim = BOTH_SABEROBI_STANCE;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_REY) //saber backhand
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
	return PM_ModelSaberAnim(anim); // SJE 2026-12-03: Yoda's ready stance
}

int PM_ReadyPoseForSaberAnimLevel()
{
	int anim = 0;

	if (PM_RidingVehicle())
	{
		return -1;
	}
	switch (pm->ps->saberAnimLevel)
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
	return PM_ModelSaberAnim(anim); // SJE 2026-12-03: Yoda's ready stance
}

int PM_IdlePoseForsaber_anim_level()
{
	int anim = 0;

	if (PM_RidingVehicle())
	{
		return -1;
	}

	if (pm->ps->clientNum && !PM_ControlledByPlayer())
	{
		anim = PM_ReadyPoseForSaberAnimLevelNPC();
	}
	else if (pm->ps->pm_flags & PMF_DUCKED)
	{
		anim = PM_ReadyPoseForSaberAnimLevel();
	}
	else
	{
		switch (pm->ps->saberAnimLevel)
		{
		case SS_DUAL:
		case SS_STAFF:
		case SS_FAST:
		case SS_TAVION:
		case SS_STRONG:
		case SS_NONE:
		case SS_MEDIUM:
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
		default:

			if (pm->ps->blockPoints < BLOCKPOINTS_FULL)
			{
				anim = BOTH_SABERSTANCE_STANCE_ALT;
			}
			else
			{
				anim = BOTH_STAND1;
			}
			break;
		}
	}
	return anim;
}

int PM_BlockingPoseForsaber_anim_levelDual(void)
{
	int anim = PM_ReadyPoseForSaberAnimLevel();

	const qboolean is_holding_block_button_and_attack = pm->ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK ? qtrue : qfalse; //Holding Block and attack Buttons

	const signed char forwardmove = pm->cmd.forwardmove;
	const signed char rightmove = pm->cmd.rightmove;

	if (PM_RidingVehicle())
	{
		return -1;
	}

	if (pm->ps->clientNum && !PM_ControlledByPlayer())
	{
		anim = PM_ReadyPoseForSaberAnimLevelNPC();
	}
	else
	{
		if (pm->cmd.upmove <= 0)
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
						// 2026-11-10 (audit): "if (pm->ps->pm_flags & PMF_DUCKED)" had the same code in both branches; kept one
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
			}
		}
	}
	return anim;
}

int PM_BlockingPoseForsaber_anim_levelStaff(void)
{
	int anim = PM_ReadyPoseForSaberAnimLevel();

	const qboolean is_holding_block_button_and_attack = pm->ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK ? qtrue : qfalse; //Holding Block and attack Buttons

	const signed char forwardmove = pm->cmd.forwardmove;
	const signed char rightmove = pm->cmd.rightmove;

	if (PM_RidingVehicle())
	{
		return -1;
	}

	if (pm->ps->clientNum && !PM_ControlledByPlayer())
	{
		anim = PM_ReadyPoseForSaberAnimLevelNPC();
	}
	else
	{
		if (pm->cmd.upmove <= 0)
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
						anim = PM_ReadyPoseForSaberAnimLevel();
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
						anim = PM_ReadyPoseForSaberAnimLevel();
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
						anim = BOTH_P7_S7_BL;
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
						anim = BOTH_P7_S7_BR;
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
						anim = BOTH_P7_S7_T_;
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
						anim = BOTH_P7_S7_TL;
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
						anim = BOTH_P7_S7_TR;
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
							anim = PM_ReadyPoseForSaberAnimLevel();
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

int PM_BlockingPoseForsaber_anim_levelSingle(void)
{
	int anim = PM_ReadyPoseForSaberAnimLevel();

	const qboolean is_holding_block_button_and_attack = pm->ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK ? qtrue : qfalse; //Holding Block and attack Buttons

	const signed char forwardmove = pm->cmd.forwardmove;
	const signed char rightmove = pm->cmd.rightmove;

	if (PM_RidingVehicle())
	{
		return -1;
	}

	if (PM_InKnockDown(pm->ps) || PM_InSlapDown(pm->ps) || PM_InRoll(pm->ps))
	{
		return -1;
	}

	if (pm->ps->clientNum && !PM_ControlledByPlayer())
	{
		anim = PM_ReadyPoseForSaberAnimLevelNPC();
	}
	else
	{
		if (pm->cmd.upmove <= 0)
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
						anim = PM_ReadyPoseForSaberAnimLevel();
					}
				}
			}
		}
	}
	return anim;
}

static qboolean PM_CanDoDualDoubleAttacks()
{
	if (pm->ps->saber[0].saberFlags & SFL_NO_MIRROR_ATTACKS)
	{
		return qfalse;
	}
	if (pm->ps->dualSabers
		&& pm->ps->saber[1].saberFlags & SFL_NO_MIRROR_ATTACKS)
	{
		return qfalse;
	}
	//NOTE: assumes you're using SS_DUAL style and have both sabers on...
	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		//player
		return qtrue;
	}
	if (pm->gent && pm->gent->NPC && pm->gent->NPC->rank >= Q_irand(RANK_LT_COMM, RANK_CAPTAIN + 2))
	{
		//high-rank NPC
		return qtrue;
	}
	if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_ALORA)
	{
		//Alora
		return qtrue;
	}
	return qfalse;
}

void PM_SetJumped(const float height, const qboolean force)
{
	pm->ps->velocity[2] = height;
	pml.groundPlane = qfalse;
	pml.walking = qfalse;
	pm->ps->groundEntityNum = ENTITYNUM_NONE;
	pm->ps->pm_flags |= PMF_JUMP_HELD;
	pm->ps->pm_flags |= PMF_JUMPING;
	pm->cmd.upmove = 0;

	if (force)
	{
		pm->ps->jumpZStart = pm->ps->origin[2];
		pm->ps->pm_flags |= PMF_SLOW_MO_FALL;
		//start force jump
		pm->ps->forcePowersActive |= 1 << FP_LEVITATION;

		if (pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			//short burst
			G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
		}
		else
		{
			//holding it
			G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
		}
	}
	else
	{
		PM_AddEvent(EV_JUMP);
	}
}

//Add Fatigue to a player
void PM_AddFatigue(playerState_t* ps, const int fatigue)
{
	//For now, all saber attacks cost one FP.
	if (ps->forcePower > fatigue)
	{
		ps->forcePower -= fatigue;
	}
	else
	{
		//don't have enough so just completely drain FP then.
		ps->forcePower = 0;
	}

	if (ps->forcePower < BLOCKPOINTS_HALF)
	{
		ps->userInt3 |= 1 << FLAG_BLOCKDRAINED;
	}

	if (ps->forcePower <= ps->forcePowerMax * FATIGUEDTHRESHHOLD)
	{
		//Pop the Fatigued flag
		ps->userInt3 |= 1 << FLAG_FATIGUED;
	}
}

//Add Fatigue to a player
void PM_AddBlockFatigue(playerState_t* ps, const int fatigue)
{
	//For now, all saber attacks cost one BP.
	if (ps->blockPoints > fatigue)
	{
		ps->blockPoints -= fatigue;
	}
	else
	{
		//don't have enough so just completely drain FP then.
		ps->blockPoints = 0;
	}

	if (ps->blockPoints < BLOCKPOINTS_HALF)
	{
		ps->userInt3 |= 1 << FLAG_BLOCKDRAINED;
	}

	if (ps->blockPoints <= ps->blockPointsMax * FATIGUEDTHRESHHOLD)
	{
		//Pop the Fatigued flag
		ps->userInt3 |= 1 << FLAG_FATIGUED;
	}
}

static int Fatigue_SaberAttack()
{
	//returns the FP cost for a saber attack by this player.
	return FATIGUE_SABERATTACK;
}

//Add Fatigue for all the sabermoves.
extern qboolean PM_KnockAwayStaffAndDuels(int move);

static void PM_SaberFatigue(playerState_t* ps, const int new_move)
{
	if (ps->saberMove != new_move)
	{//wasn't playing that attack before
		if (PM_SaberInAttackPure(new_move))
		{//simple saber attack
			PM_AddBlockFatigue(ps, Fatigue_SaberAttack());
		}
		else if (PM_SaberInTransition(new_move) && pm->ps->userInt3 & 1 << FLAG_ATTACKFAKE)
		{//attack fakes cost fatigue as well (2026-11-10: +1 for every feint, all styles; was free)
			if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
			{
				pm->ps->saberFatigueChainCount++;
			}
		}
	}

	return;
}

static void PM_NPCFatigue(playerState_t* ps, const int new_move)
{
	if (ps->saberMove != new_move)
	{
		//wasn't playing that attack before
		if (PM_KnockAwayStaffAndDuels(new_move))
		{
			//simple saber attack
			PM_AddBlockFatigue(ps, Fatigue_SaberAttack());
		}
		else if (PM_KnockawayForParry(new_move))
		{
			//simple saber attack
			PM_AddBlockFatigue(ps, Fatigue_SaberAttack());
		}
		else if (PM_SaberInbackblock(new_move))
		{
			//simple block
			PM_AddBlockFatigue(ps, Fatigue_SaberAttack());
		}
		else if (PM_SaberInTransition(new_move) && pm->ps->userInt3 & 1 << FLAG_ATTACKFAKE)
		{
			//attack fakes cost fatigue as well (2026-11-10: all styles, as for players)
			if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
			{
				pm->ps->saberFatigueChainCount++;
			}
		}
	}
}

void PM_SaberFakeFlagUpdate(const int new_move);
void PM_SaberPerfectBlockUpdate(const int new_move);

// The playerState_t versions are for game code outside Pmove (g_active.cpp), where the global pm is not
// the entity being updated (it is stale or null) - using it regenerated the wrong entity or crashed.
void WP_SaberFatigueRegenerate(playerState_t* ps, const int override_amt)
{
	if (ps->saberFatigueChainCount >= MISHAPLEVEL_NONE)
	{
		if (override_amt)
		{
			ps->saberFatigueChainCount -= override_amt;
		}
		else
		{
			ps->saberFatigueChainCount--;
		}
		if (ps->saberFatigueChainCount > MISHAPLEVEL_MAX)
		{
			ps->saberFatigueChainCount = MISHAPLEVEL_MAX;
		}
		// 2026-11-10 (audit): a 2-point regen from 1 left the meter at -1 (one free swing before fatigue counted)
		if (ps->saberFatigueChainCount < MISHAPLEVEL_NONE)
		{
			ps->saberFatigueChainCount = MISHAPLEVEL_NONE;
		}
	}
}

void WP_SaberFatigueRegenerate(const int override_amt)
{
	WP_SaberFatigueRegenerate(pm->ps, override_amt);
}

void WP_BlasterFatigueRegenerate(playerState_t* ps, const int override_amt)
{
	if (ps->BlasterAttackChainCount >= BLASTERMISHAPLEVEL_NONE)
	{
		if (override_amt)
		{
			ps->BlasterAttackChainCount -= override_amt;
		}
		else
		{
			ps->BlasterAttackChainCount--;
		}
		if (ps->BlasterAttackChainCount > BLASTERMISHAPLEVEL_MAX)
		{
			ps->BlasterAttackChainCount = BLASTERMISHAPLEVEL_MAX;
		}
	}
}

void WP_BlasterFatigueRegenerate(const int override_amt)
{
	WP_BlasterFatigueRegenerate(pm->ps, override_amt);
}

// SJE 2026-12-02: SS_BLASTER's MD9 saber anims. It uses the SS_DESANN saber anims (and SS_DUAL's parries), but the
// one-handed BOTH_T1_*_MD9 transitions suit a saber in one hand and the pistol in the other, so SS_DESANN's transitions
// (BOTH_T4_*) are swapped for them; every other anim it uses that has an MD9 version uses that (only when the model
// has the anim)
static const int pmSaberBlasterMD9[][2] =
{
	{ BOTH_T4_BL_TR, BOTH_T1_BL_TR_MD9 },
	{ BOTH_T4_BL__R, BOTH_T1_BL__R_MD9 },
	{ BOTH_T4_BR_TL, BOTH_T1_BR_TL_MD9 },
	{ BOTH_T4_TL_BR, BOTH_T1_TL_BR_MD9 },
	{ BOTH_T4_TR_BL, BOTH_T1_TR_BL_MD9 },
	{ BOTH_T4__L_BR, BOTH_T1__L_BR_MD9 },
	{ BOTH_T4__L__R, BOTH_T1__L__R_MD9 },
	{ BOTH_T4__R_TL, BOTH_T1__R_TL_MD9 },
	{ BOTH_T4_TL__R, BOTH_T1_TL__R_MD9 },
	{ BOTH_T4__R__L, BOTH_T1__R__L_MD9 },
	// the same anim's MD9 version
	{ BOTH_T4_BR_TR, BOTH_T4_BR_TR_MD9 },
	{ BOTH_R4_TR_S1, BOTH_R4_TR_S1_MD9 },
	{ BOTH_K6_S6_T_, BOTH_K6_S6_T__MD9 },
	{ BOTH_H6_S6_T_, BOTH_H6_S6_T__MD9 },
	{ BOTH_SMASHDOWN_SINGLE, BOTH_SMASHDOWN_SINGLE_MD9 },
};

static int PM_SaberBlasterMD9Anim(const int anim)
{
	for (const auto& pair : pmSaberBlasterMD9)
	{
		if (pair[0] == anim)
		{
			return PM_HasAnimation(pm->gent, pair[1]) ? pair[1] : anim;
		}
	}
	return anim;
}

extern cvar_t* g_saberPerfectParry;
extern void WP_SaberAIAdaptRecord(const gentity_t* ent, int move); // wp_saberblocking.cpp

void PM_SetSaberMove(saberMoveName_t new_move)
{
	// 2026-11-10 (audit): range check moved up, saberMoveData[new_move] was read before it
	if (new_move < LS_NONE || new_move >= LS_MOVE_MAX)
	{
		assert(0);
		return;
	}

	unsigned int setflags = saberMoveData[new_move].animSetFlags;
	int anim = saberMoveData[new_move].animToUse;
	int parts = SETANIM_TORSO;
	qboolean manual_blocking = qfalse;

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (is_holding_block_button)) ? qtrue : qfalse;

	if (pm->ps->eFlags & EF_HELD_BY_WAMPA)
	{
		//no anim
		return;
	}

	if (cg_debugSaber.integer & 0x01 && new_move != LS_READY)
	{
		Com_Printf("SetSaberMove:  From '%s' to '%s'\n", saberMoveData[pm->ps->saberMove].name, saberMoveData[new_move].name);
	}

	if (new_move == LS_READY || new_move == LS_A_FLIP_STAB || new_move == LS_A_FLIP_SLASH)
	{
		//finished with a kata (or in a special move) reset attack counter
		pm->ps->saberAttackChainCount = 0;
	}
	else if (PM_SaberInAttack(new_move))
	{
		//continuing with a kata, increment attack counter
		pm->ps->saberAttackChainCount++;

		if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
		{
			pm->ps->saberFatigueChainCount++;
		}
	}

	// Riposte (g_saberPerfectParry, 2026-11-09). saberRiposteTime > now: the 500 ms window after a perfect parry is
	// open (WP_SaberPerfectParryBonus, wp_saberblocking.cpp). The first attack started in it is the riposte:
	// saberRiposteTime becomes -(end time), the swing plays 15% faster (PM_SaberStartTransAnim, bg_panimate.cpp) and
	// can't be perfect-parried (sab_beh_attack_vs_block). The next move that is not that attack ends it.
	// This replaces a riposte that cut torsoAnimTimer to 87%, which only chopped the end off the swing.
	if (pm->ps->saberRiposteTime > 0)
	{
		if (pm->ps->saberRiposteTime <= level.time || !g_saberPerfectParry->integer)
		{
			pm->ps->saberRiposteTime = 0;
		}
		else if (PM_SaberInAttack(new_move))
		{
			pm->ps->saberRiposteTime = -(level.time + 1500);
		}
	}
	else if (pm->ps->saberRiposteTime < 0)
	{
		if (-pm->ps->saberRiposteTime <= level.time
			|| !PM_SaberInAttack(new_move)
			|| (new_move != pm->ps->saberMove && PM_SaberInAttack(pm->ps->saberMove)))
		{
			pm->ps->saberRiposteTime = 0;
		}
	}

	// Adaptive duel AI (g_saberAIAdapt, 2026-11-09): saber NPCs remember the player's swing directions
	if (pm->gent && PM_SaberInAttack(new_move) && new_move != pm->ps->saberMove)
	{
		WP_SaberAIAdaptRecord(pm->gent, new_move);
	}

	if (pm->ps->saberFatigueChainCount >= MISHAPLEVEL_OVERLOAD)
	{
		//for the sake of being able to send the value over the net within a reasonable bit count
		pm->ps->saberFatigueChainCount = MISHAPLEVEL_MAX;
	}

	if (pm->ps->saberFatigueChainCount > MISHAPLEVEL_HUDFLASH)
	{
		pm->ps->userInt3 |= 1 << FLAG_ATTACKFATIGUE;
	}
	else
	{
		pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFATIGUE);
	}

	if (pm->ps->blockPoints >= BLOCK_POINTS_MAX)
	{
		//for the sake of being able to send the value over the net within a reasonable bit count
		pm->ps->blockPoints = BLOCK_POINTS_MAX;
	}

	if (pm->ps->blockPoints <= BLOCK_POINTS_MIN)
	{
		//for the sake of being able to send the value over the net within a reasonable bit count
		pm->ps->blockPoints = BLOCK_POINTS_MIN;
	}

	if (pm->ps->blockPoints < BLOCKPOINTS_HALF)
	{
		pm->ps->userInt3 |= 1 << FLAG_BLOCKDRAINED;
	}
	else if (pm->ps->blockPoints > BLOCKPOINTS_HALF)
	{
		//CANCEL THE BLOCKDRAINED FLAG
		pm->ps->userInt3 &= ~(1 << FLAG_BLOCKDRAINED);
	}

	if (pm->ps->forcePower < BLOCKPOINTS_HALF)
	{
		pm->ps->userInt3 |= 1 << FLAG_BLOCKDRAINED;
	}
	else if (pm->ps->forcePower > BLOCKPOINTS_HALF)
	{
		//CANCEL THE BLOCKDRAINED FLAG
		pm->ps->userInt3 &= ~(1 << FLAG_BLOCKDRAINED);
	}

	if (new_move == LS_READY)
	{
		if (pm->ps->saberBlockingTime > cg.time)
		{
			manual_blocking = qtrue;

			if (!pm->ps->SaberActive())
			{
				//turn on all blades and sabers if none are currently on
				pm->ps->SaberActivate();
			}

			if (pm->ps->saber[0].type == SABER_CLAW ||
				(pm->ps->dualSabers && pm->ps->saber[1].Active())// Both sabers active duels
				|| ((pm->ps->SaberStaff() && (!pm->ps->saber[0].singleBladeStyle ||
					pm->ps->saber[0].blade[1].active)) //saber staff with more than first blade active
					|| pm->ps->saber[0].type == SABER_ARC))
			{
				if (is_holding_block_button)
				{
					if ((pm->ps->saberAnimLevel == SS_DUAL)) // SS_BLASTER (2026-10-14)
					{
						anim = PM_BlockingPoseForsaber_anim_levelDual();
					}
					else if (pm->ps->saberAnimLevel == SS_STAFF)
					{
						anim = PM_BlockingPoseForsaber_anim_levelStaff();
					}
					else // 2026-11-10 (audit): the "else if (pm->ps->saberAnimLevel == SS_BLASTER)" branch here was the same code; merged
					{
						anim = PM_BlockingPoseForsaber_anim_levelSingle();
					}
				}
				else
				{
					anim = PM_IdlePoseForsaber_anim_level();
				}
			}
		}
		else if (pm->ps->saber[0].readyAnim != -1)
		{
			if (is_holding_block_button)
			{
				if ((pm->ps->saberAnimLevel == SS_DUAL)) // SS_BLASTER (2026-10-14)
				{
					anim = PM_BlockingPoseForsaber_anim_levelDual();
				}
				else if (pm->ps->saberAnimLevel == SS_STAFF)
				{
					anim = PM_BlockingPoseForsaber_anim_levelStaff();
				}
				else // 2026-11-10 (audit): the "else if (pm->ps->saberAnimLevel == SS_BLASTER)" branch here was the same code; merged
				{
					anim = PM_BlockingPoseForsaber_anim_levelSingle();
				}
			}
			else
			{
				anim = pm->ps->saber[0].readyAnim;
			}
		}
		else if (pm->ps->dualSabers && pm->ps->saber[1].readyAnim != -1)
		{
			if (is_holding_block_button)
			{
				if ((pm->ps->saberAnimLevel == SS_DUAL)) // SS_BLASTER (2026-10-14)
				{
					anim = PM_BlockingPoseForsaber_anim_levelDual();
				}
				else if (pm->ps->saberAnimLevel == SS_STAFF)
				{
					anim = PM_BlockingPoseForsaber_anim_levelStaff();
				}
				else // 2026-11-10 (audit): the "else if (pm->ps->saberAnimLevel == SS_BLASTER)" branch here was the same code; merged
				{
					anim = PM_BlockingPoseForsaber_anim_levelSingle();
				}
			}
			else
			{
				anim = pm->ps->saber[1].readyAnim;
			}
		}
		else // 2026-11-10 (audit): the "else if (pm->ps->saber[0].type == SABER_LANCE || pm->ps->saber[0].type == SABER_TRIDENT || ((pm-...)" branch here was the same code; merged
		{
			if (is_holding_block_button)
			{
				if ((pm->ps->saberAnimLevel == SS_DUAL)) // SS_BLASTER (2026-10-14)
				{
					anim = PM_BlockingPoseForsaber_anim_levelDual();
				}
				else if (pm->ps->saberAnimLevel == SS_STAFF)
				{
					anim = PM_BlockingPoseForsaber_anim_levelStaff();
				}
				else // 2026-11-10 (audit): the "else if (pm->ps->saberAnimLevel == SS_BLASTER)" branch here was the same code; merged
				{
					anim = PM_BlockingPoseForsaber_anim_levelSingle();
				}
			}
			else
			{
				anim = PM_IdlePoseForsaber_anim_level();
			}
		}
	}
	else if (new_move == LS_DRAW || new_move == LS_DRAW2 || new_move == LS_DRAW3)
	{
		if (PM_RunningAnim(pm->ps->torsoAnim))
		{
			pm->ps->saberMove = new_move;
			return;
		}
		if (pm->ps->saberAnimLevel == SS_BLASTER && !pm->ps->dualSabers)
		{
			anim = BOTH_STAND1TO2; // SS_BLASTER (2026-10-14): draw anim placeholder
		}
		else if (pm->ps->saber[0].holsterPlace == HOLSTER_LHIP && !pm->ps->dualSabers && pm->ps->saber[0].drawAnim == -1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_DOOKU_SMALLDRAW, SETANIM_AFLAG_PACE);
		}
		else if (pm->ps->saber[0].holsterPlace == HOLSTER_LHIP
			&& pm->ps->dualSabers
			&& (pm->ps->saber[1].holsterPlace == HOLSTER_LHIP || pm->ps->saber[1].holsterPlace == HOLSTER_HIPS)
			&& !(pm->ps->saber[0].stylesForbidden & 1 << SS_DUAL)
			&& !(pm->ps->saber[1].stylesForbidden & 1 << SS_DUAL))
		{
			anim = BOTH_S1_S6;
		}
		else if (pm->ps->saber[0].drawAnim != -1)
		{
			anim = pm->ps->saber[0].drawAnim;
		}
		else if (pm->ps->dualSabers
			&& pm->ps->saber[1].drawAnim != -1)
		{
			anim = pm->ps->saber[1].drawAnim;
		}
		else if (pm->ps->saber[0].holsterPlace == HOLSTER_BACK)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_S1_S7, SETANIM_AFLAG_PACE);
		}
		else if (pm->ps->saber[0].stylesLearned == 1 << SS_STAFF)
		{
			if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND) //saber backhand
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_AFLAG_PACE);
			}
			else
			{
				// 2026-11-10 (audit): "if (pm->ps->saber[0].type == SABER_STAFF_MAUL)" had the same code in both branches; kept one
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_S1_S7, SETANIM_AFLAG_PACE);
			}
		}
		else if (pm->ps->dualSabers
			&& !(pm->ps->saber[0].stylesForbidden & 1 << SS_DUAL)
			&& !(pm->ps->saber[1].stylesForbidden & 1 << SS_DUAL))
		{
			if (pm->ps->saber[0].type == SABER_DUAL_GRIE || pm->ps->saber[0].type == SABER_DUAL_GRIE4)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_AFLAG_PACE);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_S1_S6, SETANIM_AFLAG_PACE);
			}
		}
		if ((pm->ps->torsoAnim == BOTH_STAND1IDLE1 || pm->ps->torsoAnim == BOTH_STAND1IDLE1_BDROID || pm->ps->torsoAnim == BOTH_STAND1IDLE1_CAL || pm->ps->torsoAnim == BOTH_STAND1IDLE1_GRIEV || pm->ps->torsoAnim == BOTH_STAND1IDLE1_JANGO || pm->ps->torsoAnim == BOTH_STAND1IDLE1_MAUL || pm->ps->torsoAnim == BOTH_STAND1IDLE1_VADER || pm->ps->torsoAnim == BOTH_STAND1IDLE1_YODA))
		{
			setflags |= SETANIM_FLAG_OVERRIDE;
		}
	}
	else if (new_move == LS_PUTAWAY)
	{
		if (pm->ps->saberAnimLevel == SS_BLASTER && !pm->ps->dualSabers)
		{
			anim = BOTH_STAND2TO1; // SS_BLASTER (2026-10-14): put-away anim placeholder
		}
		else if (pm->ps->saber[0].holsterPlace == HOLSTER_LHIP && !pm->ps->dualSabers && pm->ps->saber[0].putawayAnim == -1)
		{
			//TODO: left hip putaway anim
		}
		else if (pm->ps->saber[0].holsterPlace == HOLSTER_LHIP
			&& pm->ps->dualSabers
			&& (pm->ps->saber[1].holsterPlace == HOLSTER_LHIP || pm->ps->saber[1].holsterPlace == HOLSTER_HIPS)
			&& !(pm->ps->saber[0].stylesForbidden & 1 << SS_DUAL)
			&& !(pm->ps->saber[1].stylesForbidden & 1 << SS_DUAL)
			&& pm->ps->saber[1].Active())
		{
			if (pm->ps->saber[0].type == SABER_DUAL_GRIE || pm->ps->saber[0].type == SABER_DUAL_GRIE4)
			{
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_STAND2TO1, SETANIM_AFLAG_PACE);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_S6_S1, SETANIM_AFLAG_PACE);
			}
		}
		else if (pm->ps->saber[0].putawayAnim != -1)
		{
			anim = pm->ps->saber[0].putawayAnim;
		}
		else if (pm->ps->dualSabers
			&& pm->ps->saber[1].putawayAnim != -1)
		{
			anim = pm->ps->saber[1].putawayAnim;
		}
		else if (pm->ps->saber[0].holsterPlace == HOLSTER_BACK)
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_S7_S1, SETANIM_AFLAG_PACE);
		}
		else if (pm->ps->saber[0].stylesLearned == 1 << SS_STAFF
			&& pm->ps->saber[0].blade[1].active)
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_S7_S1, SETANIM_AFLAG_PACE);
		}
		else if (pm->ps->dualSabers
			&& !(pm->ps->saber[0].stylesForbidden & 1 << SS_DUAL)
			&& !(pm->ps->saber[1].stylesForbidden & 1 << SS_DUAL)
			&& pm->ps->saber[1].Active())
		{
			if (pm->ps->saber[0].type == SABER_DUAL_GRIE || pm->ps->saber[0].type == SABER_DUAL_GRIE4)
			{
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_STAND2TO1, SETANIM_AFLAG_PACE);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_S6_S1, SETANIM_AFLAG_PACE);
			}
		}
		if (PM_SaberStanceAnim(pm->ps->legsAnim) && (pm->ps->legsAnim != BOTH_STAND1 && pm->ps->legsAnim != BOTH_STAND1_BDROID))
		{
			parts = SETANIM_BOTH;
		}
		else
		{
			if (PM_RunningAnim(pm->ps->torsoAnim))
			{
				pm->ps->saberMove = new_move;
				return;
			}
			parts = SETANIM_TORSO;
		}
	}
	//different styles use different animations for the DFA move.
	else if (new_move == LS_A_JUMP_T__B_ && (pm->ps->saberAnimLevel == SS_DESANN)) // SS_BLASTER (2026-10-14)
	{
		anim = Q_irand(BOTH_FJSS_TR_BL, BOTH_FJSS_TL_BR);
	}
	else if (new_move == LS_A_JUMP_T__B_ && (pm->ps->saberAnimLevel == SS_BLASTER)) // SS_BLASTER (2026-10-14)
	{
		// SS_BLASTER (Jace 2026-10-31): the flip-over stab (BOTH_JUMPFLIPSTABDOWN) as its jump attack, launched as
		// PM_SaberFlipOverAttackMove launches LS_A_FLIP_STAB: up as well as forward. Setting only the forward velocity
		// wiped PM_SaberJumpAttackMove's upward one, so he dropped straight back down and stabbed the floor. Also
		// ent->angle = his facing: PM_AdjustAnglesForSpinningFlip (bg_pangles.cpp) turns him 180 from it during the
		// flip and pushes him along it, and it was left over from whatever set it last
		vec3_t fwdAngles = {}, jumpFwd = {};

		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, nullptr, nullptr);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 250;
		pm->ps->forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height
		pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
		pm->cmd.upmove = 0;
		if (pm->gent)
		{
			pm->gent->angle = pm->ps->viewangles[YAW];
		}
		PM_AddEvent(EV_JUMP);
		anim = BOTH_JUMPFLIPSTABDOWN;
	}
	else if (pm->ps->saberAnimLevel == SS_BLASTER && new_move >= LS_V1_BR && new_move < LS_REFLECT_LL)
	{
		// SS_BLASTER (2026-10-14): knockaways, parries, broken parries and reflects use the SS_DUAL set
		anim = BOTH_P6_S6_T_ + (anim - BOTH_P1_S1_T_);
	}
	else if (pm->ps->saberAnimLevel == SS_BLASTER
		&& !PM_SaberInIdle(new_move) && !PM_SaberInParry(new_move) && !PM_SaberInKnockaway(new_move)
		&& !PM_SaberInBrokenParry(new_move) && !PM_SaberInReflect(new_move) && !PM_SaberInSpecial(new_move))
	{
		// SS_BLASTER (2026-10-14): the SS_DESANN anims, except the top-to-bottom attack, which uses the staff one
		anim += (SS_DESANN - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		if (anim == BOTH_A4_T__B_)
		{
			anim = BOTH_PULL_IMPALE_STAB;
		}
	}
	else if (pm->ps->saberAnimLevel == SS_STAFF && new_move >= LS_S_TL2BR && new_move < LS_REFLECT_LL)
	{
		//staff has an entirely new set of anims, besides special attacks
		if (new_move >= LS_V1_BR && new_move <= LS_REFLECT_LL)
		{
			//there aren't 1-7, just 1, 6 and 7, so just set it
			anim = BOTH_P7_S7_T_ + (anim - BOTH_P1_S1_T_); //shift it up to the proper set
		}
		else
		{
			//add the appropriate animLevel
			anim += (pm->ps->saberAnimLevel - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		}
	}
	else if ((pm->ps->saberAnimLevel == SS_DUAL || pm->ps->dualSabers && pm->ps->saber[1].Active()) && new_move >=
		LS_S_TL2BR && new_move < LS_REFLECT_LL)
	{
		//staff has an entirely new set of anims, besides special attacks
		if (new_move >= LS_V1_BR && new_move <= LS_REFLECT_LL)
		{
			//there aren't 1-7, just 1, 6 and 7, so just set it
			anim = BOTH_P6_S6_T_ + (anim - BOTH_P1_S1_T_); //shift it up to the proper set
		}
		else if ((new_move == LS_A_R2L || new_move == LS_S_R2L
			|| new_move == LS_A_L2R || new_move == LS_S_L2R)
			&& PM_CanDoDualDoubleAttacks()
			&& G_CheckEnemyPresence(pm->gent, DIR_RIGHT, 150.0f)
			&& G_CheckEnemyPresence(pm->gent, DIR_LEFT, 150.0f))
		{
			//enemy both on left and right
			new_move = LS_DUAL_LR;
			anim = saberMoveData[new_move].animToUse;
			//probably already moved, but...
			pm->cmd.rightmove = 0;
		}
		else if ((new_move == LS_A_T2B || new_move == LS_S_T2B
			|| new_move == LS_A_BACK || new_move == LS_A_BACK_CR)
			&& PM_CanDoDualDoubleAttacks()
			&& G_CheckEnemyPresence(pm->gent, DIR_FRONT, 150.0f)
			&& G_CheckEnemyPresence(pm->gent, DIR_BACK, 150.0f))
		{
			//enemy both in front and back
			new_move = LS_DUAL_FB;
			anim = saberMoveData[new_move].animToUse;
			//probably already moved, but...
			pm->cmd.forwardmove = 0;
		}
		else
		{
			//add the appropriate animLevel
			anim += (pm->ps->saberAnimLevel - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		}
	}
	else if (pm->ps->saberAnimLevel > FORCE_LEVEL_1 &&
		!PM_SaberInIdle(new_move) && !PM_SaberInParry(new_move) && !PM_SaberInKnockaway(new_move) && !
		PM_SaberInBrokenParry(new_move) && !PM_SaberInReflect(new_move) && !PM_SaberInSpecial(new_move))
	{
		//readies, parries and reflections have only 1 level
		if (pm->ps->saber[0].type == SABER_LANCE || pm->ps->saber[0].type == SABER_TRIDENT)
		{
			//FIXME: hack for now - these use the fast anims, but slowed down.  Should have own style
		}
		else
		{
			//increment the anim to the next level of saber anims
			anim += (pm->ps->saberAnimLevel - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		}
	}
	else if (new_move == LS_KICK_F_AIR
		|| new_move == LS_KICK_F_AIR2
		|| new_move == LS_KICK_B_AIR
		|| new_move == LS_KICK_R_AIR
		|| new_move == LS_KICK_L_AIR)
	{
		if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
		{
			PM_SetJumped(200, qtrue);
		}
	}

	if (pm->ps->saberAnimLevel == SS_BLASTER)
	{
		anim = PM_SaberBlasterMD9Anim(anim); // SJE 2026-12-02: SS_BLASTER's MD9 saber anims
	}
	anim = PM_ModelSaberAnim(anim); // SJE 2026-12-03: the model's own saber anims (Yoda)

	if ((pm->ps->torsoAnim == anim || pm->ps->legsAnim == anim) && new_move > LS_PUTAWAY)
	{
		setflags |= SETANIM_FLAG_RESTART;
	}

	if ((anim == BOTH_STAND1 || anim == BOTH_STAND1_BDROID) && (pm->ps->saber[0].type == SABER_ARC
		|| pm->ps->dualSabers && pm->ps->saber[1].Active())
		|| anim == BOTH_STAND2
		|| (anim == BOTH_SABERDUAL_STANCE || anim == BOTH_SABERDUAL_STANCE_JKA_CAL || anim == BOTH_SABERDUAL_STANCE_JKA_DF2 || anim == BOTH_SABERDUAL_STANCE_JKA_GRIEV || anim == BOTH_SABERDUAL_STANCE_JKA_KOTOR || anim == BOTH_SABERDUAL_STANCE_JKA_MAUL)
		|| anim == BOTH_SABERDUAL_STANCE_GRIEVOUS
		|| anim == BOTH_SABERDUAL_STANCE_IDLE
		|| (anim == BOTH_SABERFAST_STANCE || anim == BOTH_SABERFAST_STANCE_JKA_CAL || anim == BOTH_SABERFAST_STANCE_JKA_DF2 || anim == BOTH_SABERFAST_STANCE_JKA_KOTOR || anim == BOTH_SABERFAST_STANCE_JKA_LUKE || anim == BOTH_SABERFAST_STANCE_JKA_MACE || anim == BOTH_SABERFAST_STANCE_JKA_MAUL || anim == BOTH_SABERFAST_STANCE_JKA_VADER || anim == BOTH_SABERTAVION_STANCE_JKA_YODA)
		|| (anim == BOTH_SABERTAVION_STANCE || anim == BOTH_SABERTAVION_STANCE_JKA_DF2 || anim == BOTH_SABERTAVION_STANCE_JKA_MACE || anim == BOTH_SABERTAVION_STANCE_JKA_MAUL || anim == BOTH_SABERTAVION_STANCE_JKA_VADER)
		|| (anim == BOTH_SABERDESANN_STANCE || anim == BOTH_SABERDESANN_STANCE_JKA_CAL || anim == BOTH_SABERDESANN_STANCE_JKA_DF2 || anim == BOTH_SABERDESANN_STANCE_JKA_MACE)
		|| (anim == BOTH_SABERSLOW_STANCE || anim == BOTH_SABERSLOW_STANCE_JKA_DF2 || anim == BOTH_SABERSLOW_STANCE_JKA_KOTOR || anim == BOTH_SABERSLOW_STANCE_JKA_LUKE || anim == BOTH_SABERSLOW_STANCE_JKA_MAUL || anim == BOTH_SABERSLOW_STANCE_JKA_VADER)
		|| anim == BOTH_SABERSTANCE_STANCE
		|| (anim == BOTH_SABERYODA_STANCE)
		|| anim == BOTH_SABERBACKHAND_STANCE
		|| anim == BOTH_SABERDUAL_STANCE_ALT
		|| anim == BOTH_SABERSTANCE_STANCE_ALT
		|| anim == BOTH_SABEROBI_STANCE
		|| anim == BOTH_SABEREADY_STANCE
		|| anim == BOTH_SABER_REY_STANCE)
	{
		//match torso anim to walk/run anim if newMove is just LS_READY
		switch (pm->ps->legsAnim)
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
		case BOTH_WALKBACK_PISTOL:
		case BOTH_WALKBACK_BLASTER:
		case BOTH_WALKBACK_HEAVY:
		case BOTH_WALKBACK_GRENADE:
		case BOTH_WALKBACK2_YODA:
		case BOTH_WALKBACK2_GRIEV:
		case BOTH_WALKBACK_STAFF_MAUL:
		case BOTH_WALKBACK_DUAL_GALEN:
		case BOTH_WALKBACK_DUAL_MAUL:
		case BOTH_WALKBACK_DUALPISTOL:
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
		case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
		case BOTH_SPRINT_STAFF_LIGHTSABER:
		case BOTH_SPRINT_DUAL_LIGHTSABER:
		case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
		case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
		case BOTH_RUN2_YODA:
		case BOTH_RUN_STAFF_MAUL:
		case BOTH_RUN_STAFF_BDROID:
		case BOTH_RUNBACK1_VADER:
		case BOTH_RUNBACK2_YODA:
		case BOTH_RUNBACK2_GALEN:
		case BOTH_RUNBACK2_GRIEV:
		case BOTH_RUNBACK_DUAL_GALEN:
		case BOTH_RUNBACK_STAFF_MAUL:
		case BOTH_WALK1_STICK_YODA:
		case BOTH_WALK1_LUKE:
		case BOTH_WALK1_KYLE:
		case BOTH_WALK_DUAL_ANI:
		case BOTH_WALK_DUAL_GALEN:
		case BOTH_WALK_DUAL_MAUL:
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
		case BOTH_WALK_STAFF:
		case BOTH_WALK_DUAL:
		case BOTH_WALKBACK1:
		case BOTH_WALKBACK2:
		case BOTH_WALKBACK_STAFF:
		case BOTH_WALKBACK_DUAL:
		case SBD_WALKBACK_NORMAL:
		case SBD_WALKBACK_WEAPON:
		case SBD_WALK_WEAPON:
		case SBD_WALK_NORMAL:
		case BOTH_VADERWALK1:
		case BOTH_VADERWALK2:
		case BOTH_PARRY_WALK:
		case BOTH_PARRY_WALK_DUAL:
		case BOTH_PARRY_WALK_STAFF:
		case BOTH_RUN1:
		case BOTH_RUN2:
		case BOTH_JOG_BLASTER: // SJE 2026-12-02: the gun run / sprint (was BOTH_RUN3 / BOTH_RUN3_MP)
		case BOTH_SPRINT_BLASTER: // SJE 2026-12-02: the gun run / sprint (was BOTH_RUN3 / BOTH_RUN3_MP)
		case BOTH_RUN3:
		case BOTH_RUN3_MP:
		case BOTH_RUN4:
		case BOTH_JOG_PISTOL: // SJE 2026-12-02: the pistol run / sprint (was BOTH_RUN5 / BOTH_SPRINT)
		case BOTH_SPRINT_PISTOL: // SJE 2026-12-02: the pistol run / sprint (was BOTH_RUN5 / BOTH_SPRINT)
		case BOTH_SPRINT_PISTOL_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
		case BOTH_RUN5:
		case BOTH_RUN6:
		case BOTH_RUN7:
		case BOTH_RUN8:
		case BOTH_RUN9:
		case BOTH_RUN10:
		case BOTH_SPRINT:
		case BOTH_SPRINT_SABER:
		case BOTH_RUN_STAFF:
		case BOTH_RUN_DUAL:
		case BOTH_RUNBACK1:
		case BOTH_RUNBACK2:
		case BOTH_RUNBACK_STAFF:
		case BOTH_RUNINJURED1:
		case BOTH_VADERRUN1:
		case BOTH_VADERRUN2:
		case BOTH_MENUIDLE1:
			anim = pm->ps->legsAnim;
			break;
		default:;
		}
	}

	if (!PM_RidingVehicle())
	{
		if (!manual_blocking)
		{
			if (new_move == LS_A_LUNGE
				|| new_move == LS_A_JUMP_T__B_
				|| new_move == LS_A_JUMP_PALP_
				|| new_move == LS_A_BACKSTAB
				|| new_move == LS_A_BACKSTAB_B
				|| new_move == LS_A_BACK
				|| new_move == LS_A_BACK_CR
				|| new_move == LS_ROLL_STAB
				|| new_move == LS_A_FLIP_STAB
				|| new_move == LS_A_FLIP_SLASH
				|| new_move == LS_JUMPATTACK_DUAL
				|| new_move == LS_GRIEVOUS_LUNGE
				|| new_move == LS_JUMPATTACK_ARIAL_LEFT
				|| new_move == LS_JUMPATTACK_ARIAL_RIGHT
				|| new_move == LS_JUMPATTACK_CART_LEFT
				|| new_move == LS_JUMPATTACK_CART_RIGHT
				|| new_move == LS_JUMPATTACK_STAFF_LEFT
				|| new_move == LS_JUMPATTACK_STAFF_RIGHT
				|| new_move == LS_BUTTERFLY_LEFT
				|| new_move == LS_BUTTERFLY_RIGHT
				|| new_move == LS_A_BACKFLIP_ATK
				|| new_move == LS_STABDOWN
				|| new_move == LS_STABDOWN_BACKHAND
				|| new_move == LS_STABDOWN_STAFF
				|| new_move == LS_STABDOWN_DUAL
				|| new_move == LS_SMASHDOWN_SINGLE
				|| new_move == LS_SMASHDOWN_STAFF
				|| new_move == LS_SMASHDOWN_DUAL
				|| new_move == LS_DUAL_SPIN_PROTECT
				|| new_move == LS_DUAL_SPIN_PROTECT_GRIE
				|| new_move == LS_STAFF_SOULCAL
				|| new_move == LS_YODA_SPECIAL
				|| new_move == LS_A1_SPECIAL
				|| new_move == LS_A2_SPECIAL
				|| new_move == LS_A3_SPECIAL
				|| new_move == LS_A4_SPECIAL
				|| new_move == LS_A5_SPECIAL
				|| new_move == LS_GRIEVOUS_SPECIAL
				|| new_move == LS_UPSIDE_DOWN_ATTACK
				|| new_move == LS_PULL_ATTACK_STAB
				|| new_move == LS_PULL_ATTACK_SWING
				|| PM_SaberInBrokenParry(new_move)
				|| PM_KickMove(new_move))
			{
				parts = SETANIM_BOTH;
			}
			else if (PM_SpinningSaberAnim(anim) && !((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0))
			{
				//spins must be played on entire body
				parts = SETANIM_BOTH;
			}
			//coming out of a spin, force full body setting
			else if (PM_SpinningSaberAnim(pm->ps->legsAnim) && !((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0))
			{
				//spins must be played on entire body
				parts = SETANIM_BOTH;
				pm->ps->legsAnimTimer = pm->ps->torsoAnimTimer = 0;
			}
			else if (!pm->cmd.forwardmove && !pm->cmd.rightmove && !pm->cmd.upmove && !(pm->ps->pm_flags & PMF_DUCKED)
				|| is_walking_and_blocking)
			{
				//not trying to run, duck or jump
				if (is_walking_and_blocking
					&& !PM_SaberInParry(new_move)
					&& !PM_SaberInKnockaway(new_move)
					&& !PM_SaberInBrokenParry(new_move)
					&& !PM_SaberInReflect(new_move)
					&& !PM_SaberInSpecial(new_move))
				{
					parts = SETANIM_TORSO;
					if ((pm->ps->saberAnimLevel == SS_DUAL)) // SS_BLASTER (2026-10-14)
					{
						anim = PM_BlockingPoseForsaber_anim_levelDual();
					}
					else if (pm->ps->saberAnimLevel == SS_STAFF)
					{
						anim = PM_BlockingPoseForsaber_anim_levelStaff();
					}
					else // 2026-11-10 (audit): the "else if (pm->ps->saberAnimLevel == SS_BLASTER)" branch here was the same code; merged
					{
						anim = PM_BlockingPoseForsaber_anim_levelSingle();
					}
				}
				else if (!PM_FlippingAnim(pm->ps->legsAnim)
					&& !PM_InRoll(pm->ps)
					&& !PM_InKnockDown(pm->ps)
					&& !PM_JumpingAnim(pm->ps->legsAnim)
					&& !PM_PainAnim(pm->ps->legsAnim)
					&& !PM_InSpecialJump(pm->ps->legsAnim)
					&& !PM_InSlopeAnim(pm->ps->legsAnim)
					&& pm->ps->groundEntityNum != ENTITYNUM_NONE
					&& !(pm->ps->pm_flags & PMF_DUCKED)
					&& new_move != LS_PUTAWAY)
				{
					parts = SETANIM_BOTH;
				}
				else if (!(pm->ps->pm_flags & PMF_DUCKED)
					&& (new_move == LS_SPINATTACK_DUAL || new_move == LS_SPINATTACK || new_move ==
						LS_SPINATTACK_GRIEV
						|| new_move == LS_GRIEVOUS_SPECIAL))
				{
					parts = SETANIM_BOTH;
				}
			}
		}
	}
	else
	{
		if (!pm->ps->saberBlocked)
		{
			parts = SETANIM_BOTH;
			setflags &= ~SETANIM_FLAG_RESTART;
		}
	}

	if (anim != -1)
	{
		PM_SetAnim(pm, parts, anim, setflags, saberMoveData[new_move].blendTime);
	}

	if (pm->ps->torsoAnim == anim)
	{
		//successfully changed anims
		if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
		{
			if (pm->gent && (pm->gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent)))
			{
				PM_SaberFatigue(pm->ps, new_move); //drain blockpoints low cost
			}
			else
			{
				PM_NPCFatigue(pm->ps, new_move); //drainblockpoints low cost
			}

			//update the flag
			PM_SaberFakeFlagUpdate(new_move);

			PM_SaberPerfectBlockUpdate(new_move);

			if (!PM_SaberInBounce(new_move) && !PM_SaberInReturn(new_move)) //or new move isn't slowbounce move
			{
				//switched away from a slow bounce move, remove the flags.
				pm->ps->userInt3 &= ~(1 << FLAG_SLOWBOUNCE);
				pm->ps->userInt3 &= ~(1 << FLAG_OLDSLOWBOUNCE);
				pm->ps->userInt3 &= ~(1 << FLAG_PARRIED);
				pm->ps->userInt3 &= ~(1 << FLAG_BLOCKING);
				pm->ps->userInt3 &= ~(1 << FLAG_BLOCKED);
			}

			if (!PM_SaberInMassiveBounce(pm->ps->torsoAnim))
			{
				//cancel out pre-block flag
				pm->ps->userInt3 &= ~(1 << FLAG_MBLOCKBOUNCE);
			}

			if (!PM_SaberInParry(new_move))
			{
				//cancel out pre-block flag
				pm->ps->userInt3 &= ~(1 << FLAG_PREBLOCK);
			}

			if (PM_SaberInAttack(new_move) || PM_SaberInSpecialAttack(anim))
			{
				//playing an attack
				if (pm->ps->saberMove != new_move)
				{
					//wasn't playing that attack before
					if (PM_SaberInSpecialAttack(anim))
					{
						WP_SaberSwingSound(pm->gent, 0, SWING_FAST);
						if (!PM_InCartwheel(pm->ps->torsoAnim))
						{
							//can still attack during a cartwheel/arial
							pm->ps->weaponTime = pm->ps->torsoAnimTimer; //so we know our weapon is busy
						}
					}
					else
					{
						switch (pm->ps->saberAnimLevel)
						{
						case SS_DESANN:
						case SS_BLASTER: // SS_BLASTER (2026-10-14)
						case SS_STRONG:
							WP_SaberSwingSound(pm->gent, 0, SWING_STRONG);
							break;
						case SS_MEDIUM:
						case SS_DUAL:
						case SS_STAFF:
							WP_SaberSwingSound(pm->gent, 0, SWING_MEDIUM);
							break;
						case SS_TAVION:
						case SS_FAST:
							WP_SaberSwingSound(pm->gent, 0, SWING_FAST);
							break;
						default:;
						}
					}
				}
				else if (setflags & SETANIM_FLAG_RESTART && PM_SaberInSpecialAttack(anim))
				{
					//sigh, if restarted a special, then set the weaponTime *again*
					if (!PM_InCartwheel(pm->ps->torsoAnim))
					{
						//can still attack during a cartwheel/arial
						pm->ps->weaponTime = pm->ps->torsoAnimTimer; //so we know our weapon is busy
					}
				}
			}
			// 2026-11-10 (audit, harmless): removed the "start anim damage delay" stub here. It worked out a delay and then
			// threw it away (the line that used it, saberDamageDebounceTime, was already commented out in base JKA).
			if (pm->ps->saberAnimLevel == SS_STRONG)
			{
				WP_SaberSwingSound(pm->gent, 0, SWING_FAST);
			}
		}

		//Some special attacks can be started when sabers are off, make sure we turn them on, first!
		switch (new_move)
		{
			//make sure the saber is on!
		case LS_A_LUNGE:
		case LS_ROLL_STAB:
			if (PM_InSecondaryStyle())
			{
				//staff as medium or dual as fast
				if (pm->ps->dualSabers)
				{
					//only force on the first saber
					pm->ps->saber[0].Activate();
				}
				else if (pm->ps->saber[0].numBlades > 1)
				{
					//only force on the first saber's first blade
					pm->ps->SaberBladeActivate(0, 0);
				}
			}
			else
			{
				//turn on all blades on all sabers
				pm->ps->SaberActivate();
			}
			break;
		case LS_SPINATTACK_ALORA:
		case LS_SPINATTACK_DUAL:
		case LS_SPINATTACK_GRIEV:
		case LS_SPINATTACK:
		case LS_YODA_SPECIAL:
		case LS_A1_SPECIAL:
		case LS_A2_SPECIAL:
		case LS_A3_SPECIAL:
		case LS_A4_SPECIAL:
		case LS_A5_SPECIAL:
		case LS_GRIEVOUS_SPECIAL:
		case LS_DUAL_SPIN_PROTECT:
		case LS_DUAL_SPIN_PROTECT_GRIE:
		case LS_STAFF_SOULCAL:
		case LS_SMASHDOWN_SINGLE:
		case LS_SMASHDOWN_STAFF:
		case LS_SMASHDOWN_DUAL:
			//FIXME: probably more...
			pm->ps->SaberActivate();
			if (pm->ps->dualSabers && pm->gent->weaponModel[1] == -1)
			{
				G_RemoveHolsterModels(pm->gent);
				WP_SaberAddG2SaberModels(pm->gent, qtrue);
			}
			break;
		default:
			break;
		}

		pm->ps->saberMove = new_move;
		pm->ps->saberBlocking = saberMoveData[new_move].blocking;

		if (pm->ps->clientNum == 0 || PM_ControlledByPlayer())
		{
			if (pm->ps->saberBlocked >= BLOCKED_UPPER_RIGHT_PROJ && pm->ps->saberBlocked <= BLOCKED_TOP_PROJ
				&& new_move >= LS_REFLECT_UP && new_move <= LS_REFLECT_LL)
			{
				//don't clear it when blocking projectiles
			}
			else
			{
				pm->ps->saberBlocked = BLOCKED_NONE;
			}
		}
		else if (pm->ps->saberBlocked <= BLOCKED_ATK_BOUNCE || !pm->ps->SaberActive() || (new_move < LS_PARRY_UR ||
			new_move > LS_REFLECT_LL))
		{
			//NPCs only clear blocked if not blocking?
			pm->ps->saberBlocked = BLOCKED_NONE;
		}

		if (pm->gent && pm->gent->client)
		{
			if (saberMoveData[new_move].trailLength > 0)
			{
				pm->gent->client->ps.SaberActivateTrail(saberMoveData[new_move].trailLength);
				// saber trail lasts for 75ms...feel free to change this if you want it longer or shorter
			}
			else
			{
				pm->gent->client->ps.SaberDeactivateTrail(0);
			}
		}
	}
}

/*
==============
PM_Use

Generates a use event
==============
*/
constexpr auto USE_DELAY = 250;

static void PM_Use()
{
	if (pm->ps->useTime > 0)
	{
		pm->ps->useTime -= pml.msec;
		if (pm->ps->useTime < 0)
		{
			pm->ps->useTime = 0;
		}
	}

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

extern saberMoveName_t PM_AttackForEnemyPos(qboolean allow_fb, qboolean allow_stab_down);
extern saberMoveName_t PM_NPC_Force_Leap_Attack(void);
extern saberMoveName_t PM_SaberFlipOverAttackMove(void);
extern qboolean PM_Can_Do_Kill_Lunge(void);
extern qboolean PM_Can_Do_Kill_Lunge_back(void);
int Next_Kill_Attack_Move_Check[MAX_GENTITIES]; // Next special move check. Indexed by NPC entity number: was [MAX_CLIENTS] (= 1 in SP), so every NPC wrote past the end (overwrote pm -> crash).
saberMoveName_t PM_DoAI_Fake(const int curmove);

extern qboolean Jedi_StabDownWanted(gentity_t* self); // AI_Jedi.cpp, item 367

extern qboolean PM_NPCRandomDFAAllowed(); // bg_panimate.cpp, item 369
extern saberMoveName_t PM_NPCSmartDFAMove(); // bg_panimate.cpp, item 369

saberMoveName_t PM_NPCSaberAttackFromQuad(const int quad)
{
	saberMoveName_t auto_move = LS_NONE;

	if (pm->gent &&
		(pm->gent->NPC && pm->gent->NPC->rank != RANK_ENSIGN && pm->gent->NPC->rank != RANK_CIVILIAN
			|| Jedi_StabDownWanted(pm->gent) // going for a ground stab on purpose (item 367)
			|| pm->gent->client && (pm->gent->client->NPC_class == CLASS_TAVION || pm->gent->client->NPC_class == CLASS_ALORA)))
	{
		auto_move = PM_AttackForEnemyPos(qtrue, qtrue);
	}

	if (auto_move != LS_NONE && PM_SaberInSpecial(auto_move))
	{
		//if have opportunity to do a special attack, do one
		return auto_move;
	}
	//pick another one
	saberMoveName_t newmove = LS_NONE;

	switch (quad)
	{
	case Q_T: //blocked top
		if (Q_irand(0, 1))
		{
			newmove = LS_A_T2B;
		}
		else
		{
			newmove = LS_A_TR2BL;
		}
		break;
	case Q_TR:
		if (!Q_irand(0, 2))
		{
			newmove = LS_A_R2L;
		}
		else if (!Q_irand(0, 1))
		{
			newmove = LS_A_TR2BL;
		}
		else
		{
			newmove = LS_T1_TR_BR;
		}
		break;
	case Q_TL:
		if (!Q_irand(0, 2))
		{
			newmove = LS_A_L2R;
		}
		else if (!Q_irand(0, 1))
		{
			newmove = LS_A_TL2BR;
		}
		else
		{
			newmove = LS_T1_TL_BL;
		}
		break;
	case Q_BR:
		if (!Q_irand(0, 2))
		{
			newmove = LS_A_BR2TL;
		}
		else if (!Q_irand(0, 1))
		{
			newmove = LS_T1_BR_TR;
		}
		else
		{
			newmove = LS_A_R2L;
		}
		break;
	case Q_BL:
		if (!Q_irand(0, 2))
		{
			newmove = LS_A_BL2TR;
		}
		else if (!Q_irand(0, 1))
		{
			newmove = LS_T1_BL_TL;
		}
		else
		{
			newmove = LS_A_L2R;
		}
		break;
	case Q_L:
		if (!Q_irand(0, 2))
		{
			newmove = LS_A_L2R;
		}
		else if (!Q_irand(0, 1))
		{
			newmove = LS_T1__L_T_;
		}
		else
		{
			newmove = LS_A_R2L;
		}
		break;
	case Q_R:
		if (!Q_irand(0, 2))
		{
			newmove = LS_A_R2L;
		}
		else if (!Q_irand(0, 1))
		{
			newmove = LS_T1__R_T_;
		}
		else
		{
			newmove = LS_A_L2R;
		}
		break;
	case Q_B:
		newmove = PM_SaberLungeAttackMove(qtrue);
		break;
	default:
		break;
	}

	if (g_spskill->integer > 1
		&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER, qtrue) &&
		!pm->ps->forcePowersActive && !in_camera)
	{
		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{// Some special bot stuff.
			if (Next_Kill_Attack_Move_Check[pm->ps->clientNum] <= level.time && g_attackskill->integer >= 0)
			{
				int check_val = 0; // Times 500 for next check interval.

				if (PM_Can_Do_Kill_Lunge_back())
				{ //BACKSTAB
					if ((pm->ps->pm_flags & PMF_DUCKED) || pm->cmd.upmove < 0)
					{
						newmove = LS_A_BACK_CR;
					}
					else
					{
						int choice = rand() % 3;

						if (choice == 1)
						{
							newmove = LS_A_BACK;
						}
						else if (choice == 2)
						{
							newmove = PM_SaberBackflipAttackMove();
						}
						else if (choice == 3)
						{
							newmove = LS_A_BACKFLIP_ATK;
						}
						else
						{
							newmove = LS_A_BACKSTAB;
						}
					}
				}
				else if (PM_Can_Do_Kill_Lunge())
				{
					if (pm->ps->pm_flags & PMF_DUCKED)
					{
						newmove = PM_SaberLungeAttackMove(qtrue);

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 0\n");
						}
					}
					else
					{
						const int choice = rand() % 9;

						switch (choice)
						{
						case 0:
							newmove = pm->ps->saberAnimLevel == SS_DUAL || pm->ps->saberAnimLevel == SS_STAFF || PM_NPCRandomDFAAllowed() ? PM_NPC_Force_Leap_Attack() : LS_A_T2B; // item 369: DFAs only when the AI chose one

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 1\n");
							}
							break;
						case 1:
							newmove = PM_DoAI_Fake(qtrue);

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 2\n");
							}
							break;
						case 2:
							newmove = LS_A1_SPECIAL;

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 3\n");
							}
							break;
						case 3:
							newmove = LS_A2_SPECIAL;

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 4\n");
							}
							break;
						case 4:
							newmove = LS_A3_SPECIAL;

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 5\n");
							}
							break;
						case 5:
							newmove = LS_A4_SPECIAL;

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 6\n");
							}
							break;
						case 6:
							newmove = LS_A5_SPECIAL;

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 7\n");
							}
							break;
						case 7:
							if (pm->ps->saberAnimLevel == SS_DUAL)
							{
								newmove = LS_DUAL_SPIN_PROTECT;
							}
							else if (pm->ps->saberAnimLevel == SS_STAFF)
							{
								newmove = LS_STAFF_SOULCAL;
							}
							else
							{
								newmove = PM_NPCRandomDFAAllowed() ? LS_A_JUMP_T__B_ : LS_A_T2B; // item 369
							}

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 8\n");
							}
							break;
						case 8:
							if (pm->ps->saberAnimLevel == SS_DUAL)
							{
								newmove = LS_JUMPATTACK_DUAL;
							}
							else if (pm->ps->saberAnimLevel == SS_STAFF)
							{
								newmove = LS_JUMPATTACK_STAFF_RIGHT;
							}
							else
							{
								newmove = LS_SPINATTACK;
							}

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 9\n");
							}
							break;
						default:
							newmove = PM_NPCRandomDFAAllowed() ? PM_SaberFlipOverAttackMove() : LS_A_T2B; // item 369

							if (d_attackinfo->integer)
							{
								gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 10\n");
							}
							break;
						}
					}
					pm->ps->weaponstate = WEAPON_FIRING;
					WP_ForcePowerDrain(pm->gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
				}

				check_val = g_attackskill->integer;

				if (check_val <= 0)
				{
					check_val = 1;
				}

				Next_Kill_Attack_Move_Check[pm->ps->clientNum] = level.time + (40000 / check_val); // 20 secs / g_attackskill->integer
			}
		}
	}

	return newmove;
}

static int PM_saberMoveQuadrantForMovement(const usercmd_t* ucmd)
{
	if (ucmd->rightmove > 0)
	{
		//moving right
		if (ucmd->forwardmove > 0)
		{
			//forward right = TL2BR slash
			return Q_TL;
		}
		if (ucmd->forwardmove < 0)
		{
			//backward right = BL2TR uppercut
			return Q_BL;
		}
		//just right is a left slice
		return Q_L;
	}
	if (ucmd->rightmove < 0)
	{
		//moving left
		if (ucmd->forwardmove > 0)
		{
			//forward left = TR2BL slash
			return Q_TR;
		}
		if (ucmd->forwardmove < 0)
		{
			//backward left = BR2TL uppercut
			return Q_BR;
		}
		//just left is a right slice
		return Q_R;
	}
	//not moving left or right
	if (ucmd->forwardmove > 0)
	{
		//forward= T2B slash
		return Q_T;
	}
	if (ucmd->forwardmove < 0)
	{
		//backward= T2B slash	//or B2T uppercut?
		return Q_T;
	}
	//if ( curmove == LS_READY )//???
	//Not moving at all
	return Q_R;
	//return Q_R;//????
}

void PM_SetAnimFrame(gentity_t* gent, const int frame, const qboolean torso, const qboolean legs)
{
	if (!gi.G2API_HaveWeGhoul2Models(gent->ghoul2))
	{
		return;
	}
	const int actualTime = cg.time ? cg.time : level.time;
	if (torso && gent->lowerLumbarBone != -1) //gent->upperLumbarBone
	{
		gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], gent->lowerLumbarBone, //gent->upperLumbarBone
			frame, frame + 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND, 1, actualTime,
			frame, 150);
		if (gent->motionBone != -1)
		{
			gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], gent->motionBone, //gent->upperLumbarBone
				frame, frame + 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND, 1, actualTime,
				frame, 150);
		}
	}
	if (legs && gent->rootBone != -1)
	{
		gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], gent->rootBone,
			frame, frame + 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND, 1, actualTime,
			frame, 150);
	}
}

static int pm_saber_lock_win_anim(const saberLockResult_t result, const int break_type)
{
	int win_anim = -1;
	switch (pm->ps->torsoAnim)
	{
	case BOTH_BF2LOCK:
		if (break_type == SABER_LOCK_SUPER_BREAK)
		{
			win_anim = BOTH_LK_S_S_T_SB_1_W;
		}
		else if (result == LOCK_DRAW)
		{
			win_anim = BOTH_BF1BREAK;
		}
		else
		{
			pm->ps->saberMove = LS_A_T2B;
			win_anim = BOTH_A3_T__B_;
		}
		break;
	case BOTH_BF1LOCK:
		if (break_type == SABER_LOCK_SUPER_BREAK)
		{
			win_anim = BOTH_LK_S_S_T_SB_1_W;
		}
		else if (result == LOCK_DRAW)
		{
			win_anim = BOTH_KNOCKDOWN4;
		}
		else
		{
			pm->ps->saberMove = LS_K1_T_;
			win_anim = BOTH_K1_S1_T_;
		}
		break;
	case BOTH_CWCIRCLELOCK:
		if (break_type == SABER_LOCK_SUPER_BREAK)
		{
			win_anim = BOTH_LK_S_S_S_SB_1_W;
		}
		else if (result == LOCK_DRAW)
		{
			pm->ps->saberMove = pm->ps->saberBounceMove = LS_V1_BL;
			pm->ps->saberBlocked = BLOCKED_PARRY_BROKEN;
			win_anim = BOTH_V1_BL_S1;
		}
		else
		{
			win_anim = BOTH_CWCIRCLEBREAK;
		}
		break;
	case BOTH_CCWCIRCLELOCK:
		if (break_type == SABER_LOCK_SUPER_BREAK)
		{
			win_anim = BOTH_LK_S_S_S_SB_1_W;
		}
		else if (result == LOCK_DRAW)
		{
			pm->ps->saberMove = pm->ps->saberBounceMove = LS_V1_BR;
			pm->ps->saberBlocked = BLOCKED_PARRY_BROKEN;
			win_anim = BOTH_V1_BR_S1;
		}
		else
		{
			win_anim = BOTH_CCWCIRCLEBREAK;
		}
		break;
	default:
		//must be using new system:
		break;
	}
	if (win_anim != -1)
	{
		PM_SetAnim(pm, SETANIM_BOTH, win_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		pm->ps->weaponTime = pm->ps->torsoAnimTimer;
		pm->ps->saberBlocked = BLOCKED_NONE;
		pm->ps->weaponstate = WEAPON_FIRING;
	}
	return win_anim;
}

static int PM_SaberLockLoseAnim(gentity_t* genemy, const saberLockResult_t result, const int break_type)
{
	int lose_anim = -1;
	switch (genemy->client->ps.torsoAnim)
	{
	case BOTH_BF2LOCK:
		if (break_type == SABER_LOCK_SUPER_BREAK)
		{
			lose_anim = BOTH_LK_S_S_T_SB_1_L;
		}
		else if (result == LOCK_DRAW)
		{
			lose_anim = BOTH_BF1BREAK;
		}
		else
		{
			if (result == LOCK_STALEMATE)
			{
				//no-one won
				genemy->client->ps.saberMove = LS_K1_T_;
				lose_anim = BOTH_K1_S1_T_;
			}
			else
			{
				//FIXME: this anim needs to transition back to ready when done
				lose_anim = BOTH_BF1BREAK;
			}
		}
		break;
	case BOTH_BF1LOCK:
		if (break_type == SABER_LOCK_SUPER_BREAK)
		{
			lose_anim = BOTH_LK_S_S_T_SB_1_L;
		}
		else if (result == LOCK_DRAW)
		{
			lose_anim = BOTH_KNOCKDOWN4;
		}
		else
		{
			if (result == LOCK_STALEMATE)
			{
				//no-one won
				genemy->client->ps.saberMove = LS_A_T2B;
				lose_anim = BOTH_A3_T__B_;
			}
			else
			{
				lose_anim = BOTH_KNOCKDOWN4;
			}
		}
		break;
	case BOTH_CWCIRCLELOCK:
		if (break_type == SABER_LOCK_SUPER_BREAK)
		{
			lose_anim = BOTH_LK_S_S_S_SB_1_L;
		}
		else if (result == LOCK_DRAW)
		{
			genemy->client->ps.saberMove = genemy->client->ps.saberBounceMove = LS_V1_BL;
			genemy->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;
			lose_anim = BOTH_V1_BL_S1;
		}
		else
		{
			if (result == LOCK_STALEMATE)
			{
				//no-one won
				lose_anim = BOTH_CCWCIRCLEBREAK;
			}
			else
			{
				genemy->client->ps.saberMove = genemy->client->ps.saberBounceMove = LS_V1_BL;
				genemy->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;
				lose_anim = BOTH_V1_BL_S1;
			}
		}
		break;
	case BOTH_CCWCIRCLELOCK:
		if (break_type == SABER_LOCK_SUPER_BREAK)
		{
			lose_anim = BOTH_LK_S_S_S_SB_1_L;
		}
		else if (result == LOCK_DRAW)
		{
			genemy->client->ps.saberMove = genemy->client->ps.saberBounceMove = LS_V1_BR;
			genemy->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;
			lose_anim = BOTH_V1_BR_S1;
		}
		else
		{
			if (result == LOCK_STALEMATE)
			{
				//no-one won
				lose_anim = BOTH_CWCIRCLEBREAK;
			}
			else
			{
				genemy->client->ps.saberMove = genemy->client->ps.saberBounceMove = LS_V1_BR;
				genemy->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;
				lose_anim = BOTH_V1_BR_S1;
			}
		}
		break;
	default:;
	}
	if (lose_anim != -1)
	{
		NPC_SetAnim(genemy, SETANIM_BOTH, lose_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		genemy->client->ps.weaponTime = genemy->client->ps.torsoAnimTimer; // + 250;
		genemy->client->ps.saberBlocked = BLOCKED_NONE;
		genemy->client->ps.weaponstate = WEAPON_READY;
	}
	return lose_anim;
}

static int PM_SaberLockResultAnim(gentity_t* duelist, const int lock_or_break_or_super_break, const int win_or_lose)
{
	int base_anim = duelist->client->ps.torsoAnim;
	switch (base_anim)
	{
	case BOTH_LK_S_S_S_L_2: //lock if I'm using single vs. a single and other intitiated
		base_anim = BOTH_LK_S_S_S_L_1;
		break;
	case BOTH_LK_S_S_T_L_2: //lock if I'm using single vs. a single and other initiated
		base_anim = BOTH_LK_S_S_T_L_1;
		break;
	case BOTH_LK_DL_DL_S_L_2: //lock if I'm using dual vs. dual and other initiated
		base_anim = BOTH_LK_DL_DL_S_L_1;
		break;
	case BOTH_LK_DL_DL_T_L_2: //lock if I'm using dual vs. dual and other initiated
		base_anim = BOTH_LK_DL_DL_T_L_1;
		break;
	case BOTH_LK_ST_ST_S_L_2: //lock if I'm using staff vs. a staff and other initiated
		base_anim = BOTH_LK_ST_ST_S_L_1;
		break;
	case BOTH_LK_ST_ST_T_L_2: //lock if I'm using staff vs. a staff and other initiated
		base_anim = BOTH_LK_ST_ST_T_L_1;
		break;
	default:;
	}
	//what kind of break?
	if (lock_or_break_or_super_break == SABER_LOCK_BREAK)
	{
		base_anim -= 2;
	}
	else if (lock_or_break_or_super_break == SABER_LOCK_SUPER_BREAK)
	{
		base_anim += 1;
	}
	else
	{
		//WTF?  Not a valid result
		return -1;
	}
	//win or lose?
	if (win_or_lose == SABER_LOCK_WIN)
	{
		base_anim += 1;
	}
	//play the anim and hold it
	NPC_SetAnim(duelist, SETANIM_BOTH, base_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

	if (lock_or_break_or_super_break == SABER_LOCK_SUPER_BREAK
		&& win_or_lose == SABER_LOCK_LOSE)
	{
		//if you lose a superbreak, you're defenseless
		//make saberent not block
		gentity_t* saberent = &g_entities[duelist->client->ps.saberEntityNum];
		if (saberent)
		{
			VectorClear(saberent->mins);
			VectorClear(saberent->maxs);
			G_SetOrigin(saberent, duelist->currentOrigin);
		}
		//set sabermove to none
		duelist->client->ps.saberMove = LS_NONE;
		//Hold the anim a little longer than it is
		duelist->client->ps.torsoAnimTimer += 250;
	}

	//no attacking during this anim
	duelist->client->ps.weaponTime = duelist->client->ps.torsoAnimTimer;
	duelist->client->ps.saberBlocked = BLOCKED_NONE;

	return base_anim;
}

extern void CGCam_BlockShakeSP(float intensity, int duration);
constexpr auto AMPUTATE_DAMAGE = 100;

static void PM_SaberLockBreak(gentity_t* gent, gentity_t* genemy, const saberLockResult_t result, int victory_strength)
{
	// Hard guard: if either side is missing a client, bail
	if (!gent || !gent->client || !genemy || !genemy->client)
	{
		return;
	}

	int break_type = 0;
	qboolean single_vs_single = qtrue;

	pm->ps->userInt3 &= ~(1 << FLAG_SABERLOCK_ATTACKER);
	genemy->userInt3 &= ~(1 << FLAG_SABERLOCK_ATTACKER);

	if (result == LOCK_VICTORY
		&& victory_strength > 3
		&& Q_irand(0, 7) < victory_strength)
	{
		if (genemy
			&& genemy->NPC
			&& (genemy->NPC->aiFlags & NPCAI_BOSS_CHARACTER
				|| genemy->NPC->aiFlags & NPCAI_SUBBOSS_CHARACTER
				|| genemy->client && genemy->client->NPC_class == CLASS_SHADOWTROOPER)
			&& Q_irand(0, 4))
		{
			//less of a chance of getting a superbreak against a boss
			break_type = SABER_LOCK_BREAK;
		}
		else
		{
			break_type = SABER_LOCK_SUPER_BREAK;
		}
	}
	else
	{
		break_type = SABER_LOCK_BREAK;
	}

	int win_anim = pm_saber_lock_win_anim(result, break_type);

	if (win_anim != -1)
	{
		//a single vs. single break
		if (genemy && genemy->client)
		{
			PM_SaberLockLoseAnim(genemy, result, break_type);
		}
	}
	else
	{
		//must be a saberlock that's not between single and single...
		single_vs_single = qfalse;
		win_anim = PM_SaberLockResultAnim(gent, break_type, SABER_LOCK_WIN);
		pm->ps->weaponstate = WEAPON_FIRING;
		if (genemy && genemy->client)
		{
			PM_SaberLockResultAnim(genemy, break_type, SABER_LOCK_LOSE);
			genemy->client->ps.weaponstate = WEAPON_READY;
		}
	}

	pm->ps->saberLockTime = 0;
	genemy->client->ps.saberLockTime = 0;
	pm->ps->saberLockEnemy = ENTITYNUM_NONE;
	genemy->client->ps.saberLockEnemy = ENTITYNUM_NONE;
	pm->ps->saberMoveNext = LS_NONE;
	genemy->client->ps.saberMoveNext = LS_NONE;

	PM_AddEvent(EV_JUMP);

	if (result == LOCK_STALEMATE)
	{
		//no-one won
		G_AddEvent(genemy, EV_JUMP, 0);
	}
	else
	{
		if (pm->ps->clientNum)
		{
			//an NPC
			pm->ps->saberEventFlags |= SEF_LOCK_WON; //tell the winner to press the advantage
		}
		//painDebounceTime will stop them from doing anything
		genemy->painDebounceTime = level.time + genemy->client->ps.torsoAnimTimer + 500;
		if (Q_irand(0, 1))
		{
			G_AddEvent(genemy, EV_PAIN, Q_irand(0, 75));
		}
		else
		{
			if (genemy->NPC)
			{
				genemy->NPC->blockedSpeechDebounceTime = 0;
			}
			G_AddVoiceEvent(genemy, Q_irand(EV_PUSHED1, EV_PUSHED3), 500);
		}
		if (result == LOCK_VICTORY)
		{
			//one person won
			if (Q_irand(FORCE_LEVEL_1, FORCE_LEVEL_2) < pm->ps->forcePowerLevel[FP_SABER_OFFENSE])
			{
				vec3_t throw_dir = { 0, 0, 350 };
				int win_move = pm->ps->saberMove;

				if (!single_vs_single)
				{
					//all others have their own super breaks
					//so it doesn't try to set some other anim below
					win_anim = -1;
				}
				else if (win_anim == BOTH_LK_S_S_S_SB_1_W
					|| win_anim == BOTH_LK_S_S_T_SB_1_W)
				{
					//doing a superbreak on single-vs-single, don't do the old superbreaks this time
					//so it doesn't try to set some other anim below
					win_anim = -1;
				}
				else
				{
					//JK2-style
					switch (win_anim)
					{
					case BOTH_A3_T__B_:
						win_anim = BOTH_D1_TL___;
						win_move = LS_D1_TL;
						//FIXME: mod throwDir?
						break;
					case BOTH_K1_S1_T__MD9:
					case BOTH_K1_S1_T_:
						//FIXME: mod throwDir?
						break;
					case BOTH_CWCIRCLEBREAK:
						//FIXME: mod throwDir?
						break;
					case BOTH_CCWCIRCLEBREAK:
						win_anim = BOTH_A1_BR_TL;
						win_move = LS_A_BR2TL;
						//FIXME: mod throwDir?
						break;
					default:;
					}
					if (win_anim != BOTH_CCWCIRCLEBREAK)
					{
						if ((!genemy->s.number && genemy->health <= 25) ||
							(genemy->s.number &&
								genemy->client->NPC_class != CLASS_KYLE &&
								genemy->client->NPC_class != CLASS_LUKE &&
								genemy->client->NPC_class != CLASS_YODA &&
								genemy->client->NPC_class != CLASS_TAVION &&
								genemy->client->NPC_class != CLASS_ALORA &&
								genemy->client->NPC_class != CLASS_SITHLORD &&
								genemy->client->NPC_class != CLASS_VADER &&
								genemy->client->NPC_class != CLASS_DESANN) ||
							(genemy->s.number && genemy->health <= 50))
						{
							//possibly knock saber out of hand OR cut hand off!
							if (Q_irand(0, 25) < victory_strength
								&& (!genemy->s.number && genemy->health <= 10 || genemy->s.number))
							{
								NPC_SetAnim(genemy, SETANIM_BOTH, BOTH_RIGHTHANDCHOPPEDOFF,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //force this
								genemy->client->dismembered = false;

								G_DoDismemberment(genemy, genemy->client->renderInfo.handRPoint, MOD_SABER,
									HL_HAND_RT,
									qtrue);

								if (genemy->health >= 100)
								{
									G_Damage(genemy, gent, gent, throw_dir, genemy->client->renderInfo.handRPoint,
										genemy->health + AMPUTATE_DAMAGE,
										DAMAGE_NO_PROTECTION | DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK |
										DAMAGE_NO_HIT_LOC, MOD_SABER, HL_NONE);
								}
								else
								{
									G_Damage(genemy, gent, gent, throw_dir, genemy->client->renderInfo.handRPoint,
										genemy->health + 10,
										DAMAGE_NO_PROTECTION | DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK |
										DAMAGE_NO_HIT_LOC, MOD_SABER, HL_NONE);
								}

								if (gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(gent))
								{
									if (d_slowmoaction->integer)
									{
										G_StartStasisEffect(gent, MEF_NO_SPIN, 200, 0.3f, 0);
									}
									CGCam_BlockShakeSP(0.45f, 100);
								}

								if (genemy->s.number && genemy->health > 1)
								{
									if (genemy->s.number && genemy->health > 100)
									{
										genemy->client->AmputateDamage = 200;
										genemy->client->AmputateTime = level.time + 1000;
									}
									else
									{
										genemy->client->AmputateDamage = 20;
										genemy->client->AmputateTime = level.time + 1000;
									}
								}

								PM_SetAnim(pm, SETANIM_BOTH, win_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								pm->ps->weaponTime = pm->ps->torsoAnimTimer + 500;
								pm->ps->saberMove = win_move;
								pm->ps->saberBlocked = BLOCKED_NONE;
								pm->ps->weaponstate = WEAPON_FIRING;
								return;
							}
						}
					}
				}
				//else see if we can knock the saber out of their hand
				if (!(genemy->client->ps.saber[0].saberFlags & SFL_NOT_DISARMABLE))
				{
					//add disarmBonus into this check
					victory_strength += pm->ps->SaberDisarmBonus(0) * 2;
					if (genemy->client->ps.saber[0].saberFlags & SFL_TWO_HANDED
						|| genemy->client->ps.dualSabers && genemy->client->ps.saber[1].Active())
					{
						//defender gets a bonus for using a 2-handed saber or 2 sabers
						victory_strength -= 2;
					}
					if (pm->ps->forcePowersActive & 1 << FP_RAGE)
					{
						victory_strength += gent->client->ps.forcePowerLevel[FP_RAGE];
					}
					else if (pm->ps->forceRageRecoveryTime > pm->cmd.serverTime)
					{
						victory_strength--;
					}
					if (genemy->client->ps.forceRageRecoveryTime > pm->cmd.serverTime)
					{
						victory_strength++;
					}
					if (Q_irand(0, 10) < victory_strength)
					{
						if (!(genemy->client->ps.saber[0].saberFlags & SFL_TWO_HANDED)
							|| !Q_irand(0, 1))
						{
							//if it's a two-handed saber, it has a 50% chance of resisting a disarming
							WP_SaberLose(genemy, throw_dir);
							if (win_anim != -1)
							{
								PM_SetAnim(pm, SETANIM_BOTH, win_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								pm->ps->weaponTime = pm->ps->torsoAnimTimer;
								pm->ps->saberMove = win_move;
								pm->ps->saberBlocked = BLOCKED_NONE;
								pm->ps->weaponstate = WEAPON_FIRING;
							}
						}
					}
				}
			}
		}
	}
}

static int G_SaberLockStrength(const gentity_t* gent)
{
	int strength = gent->client->ps.saber[0].lockBonus;

	if (gent->client->ps.saberLockHitCheckTime < level.time)
	{//have moved to next frame since last lock push
		if (gent->s.number >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			gent->client->ps.saberLockHitCheckTime = level.time + 25; //check for AI pushes much slower.

			if (gent->client->ps.saberLockHitIncrementTime < level.time)
			{//have moved to next frame since last saberlock attack button press
				gent->client->ps.saberLockHitIncrementTime = level.time + 150;//so we don't register an attack key press more than once per server frame

				if (gent->client->NPC_class == CLASS_DESANN || gent->client->NPC_class == CLASS_VADER || gent->client->NPC_class == CLASS_LUKE)
				{
					strength += 2 + gent->client->ps.forcePowerLevel[FP_SABER_OFFENSE] + Q_irand(0, g_spskill->integer);
				}
				else
				{
					strength += gent->client->ps.forcePowerLevel[FP_SABER_OFFENSE] + Q_irand(0, g_spskill->integer);
				}
			}
		}
		else
		{
			gent->client->ps.saberLockHitCheckTime = level.time + 25;//so we don't push more than once per server frame

			//player
			if (gent->client->ps.saberLockHitIncrementTime < level.time)
			{//have moved to next frame since last saberlock attack button press
				gent->client->ps.saberLockHitIncrementTime = level.time + 50;//so we don't register an attack key press more than once per server frame

				if (pm->ps->communicatingflags & 1 << CF_SABERLOCK_ADVANCE)
				{
					strength += gent->client->ps.forcePowerLevel[FP_SABER_OFFENSE] + Q_irand(0, g_spskill->integer) + Q_irand(0, pm->cmd.buttons & BUTTON_ATTACK);
				}
				else
				{
					// 2026-11-25: was "buttons & BUTTON_ATTACK + Q_irand(...)", i.e. buttons & (1 + rand): + binds before &, so a
					// player tapping attack without pushing forward / right pushed with about 1 (and won with 1: no super break)
					strength += (pm->cmd.buttons & BUTTON_ATTACK) + Q_irand(0, g_spskill->integer);
				}
			}
		}
	}
	return strength;
}

static qboolean PM_InSaberLockOld(const int anim)
{
	switch (anim)
	{
	case BOTH_BF2LOCK:
	case BOTH_BF1LOCK:
	case BOTH_CWCIRCLELOCK:
	case BOTH_CCWCIRCLELOCK:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InSaberLock(const int anim)
{
	switch (anim)
	{
	case BOTH_LK_S_DL_S_L_1: //lock if I'm using single vs. a dual
	case BOTH_LK_S_DL_T_L_1: //lock if I'm using single vs. a dual
	case BOTH_LK_S_ST_S_L_1: //lock if I'm using single vs. a staff
	case BOTH_LK_S_ST_T_L_1: //lock if I'm using single vs. a staff
	case BOTH_LK_S_S_S_L_1: //lock if I'm using single vs. a single and I initiated
	case BOTH_LK_S_S_T_L_1: //lock if I'm using single vs. a single and I initiated
	case BOTH_LK_DL_DL_S_L_1: //lock if I'm using dual vs. dual and I initiated
	case BOTH_LK_DL_DL_T_L_1: //lock if I'm using dual vs. dual and I initiated
	case BOTH_LK_DL_ST_S_L_1: //lock if I'm using dual vs. a staff
	case BOTH_LK_DL_ST_T_L_1: //lock if I'm using dual vs. a staff
	case BOTH_LK_DL_S_S_L_1: //lock if I'm using dual vs. a single
	case BOTH_LK_DL_S_T_L_1: //lock if I'm using dual vs. a single
	case BOTH_LK_ST_DL_S_L_1: //lock if I'm using staff vs. dual
	case BOTH_LK_ST_DL_T_L_1: //lock if I'm using staff vs. dual
	case BOTH_LK_ST_ST_S_L_1: //lock if I'm using staff vs. a staff and I initiated
	case BOTH_LK_ST_ST_T_L_1: //lock if I'm using staff vs. a staff and I initiated
	case BOTH_LK_ST_S_S_L_1: //lock if I'm using staff vs. a single
	case BOTH_LK_ST_S_T_L_1: //lock if I'm using staff vs. a single
	case BOTH_LK_S_S_S_L_2:
	case BOTH_LK_S_S_T_L_2:
	case BOTH_LK_DL_DL_S_L_2:
	case BOTH_LK_DL_DL_T_L_2:
	case BOTH_LK_ST_ST_S_L_2:
	case BOTH_LK_ST_ST_T_L_2:
		return qtrue;
	default:
		return PM_InSaberLockOld(anim);
	}
	//return qfalse;
}

extern qboolean ValidAnimFileIndex(int index);
extern qboolean BG_CheckIncrementLockAnim(int anim, int win_or_lose);

extern qboolean WP_SaberBlasterLockCharge(gentity_t* ent, gentity_t* enemy); // SS_BLASTER (2026-10-14)

static qboolean PM_SaberLocked()
{
	if (pm->ps->saberLockEnemy == ENTITYNUM_NONE)
	{
		if (PM_InSaberLock(pm->ps->torsoAnim))
		{
			//wtf?  Maybe enemy died?
			pm_saber_lock_win_anim(LOCK_STALEMATE, SABER_LOCK_BREAK);
		}
		return qfalse;
	}
	gentity_t* gent = pm->gent;
	const int index_end = Q_irand(1, 5);
	if (!gent)
	{
		return qfalse;
	}

	gentity_t* genemy = &g_entities[pm->ps->saberLockEnemy];

	if (!genemy)
	{
		return qfalse;
	}

	if (PM_InSaberLock(pm->ps->torsoAnim) && PM_InSaberLock(genemy->client->ps.torsoAnim))
	{
		if (pm->ps->saberAnimLevel == SS_BLASTER && WP_SaberBlasterLockCharge(gent, genemy))
		{
			// SS_BLASTER (2026-10-14): the charged pistol shot ends the lock, the blaster user wins
			PM_SaberLockBreak(gent, genemy, LOCK_VICTORY, 0);
			G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
			return qtrue;
		}
		if (pm->ps->saberLockTime <= level.time + 500
			&& pm->ps->saberLockEnemy != ENTITYNUM_NONE)
		{
			//lock just ended
			const int strength = G_SaberLockStrength(gent);
			const int e_strength = G_SaberLockStrength(genemy);

			if (strength > 1 && e_strength > 1 && !Q_irand(0, abs(strength - e_strength) + 1))
			{
				//both knock each other down!
				PM_SaberLockBreak(gent, genemy, LOCK_DRAW, 0);
				G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
			}
			else
			{
				//both "win"
				PM_SaberLockBreak(gent, genemy, LOCK_STALEMATE, 0);
				G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
			}
			return qtrue;
		}

		if (pm->ps->saberLockTime < level.time)
		{
			//done... tie breaker above should have handled this, but...?
			if (PM_InSaberLock(pm->ps->torsoAnim) && pm->ps->torsoAnimTimer > 0)
			{
				pm->ps->torsoAnimTimer = 0;
				G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
			}
			if (PM_InSaberLock(pm->ps->legsAnim) && pm->ps->legsAnimTimer > 0)
			{
				pm->ps->legsAnimTimer = 0;
				G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
			}
			return qfalse;
		}

		if (pm->cmd.buttons & BUTTON_ATTACK)
		{
			//holding attack
			if (!(pm->ps->pm_flags & PMF_ATTACK_HELD))
			{
				//tapping
				int remaining = 0;
				if (ValidAnimFileIndex(gent->client->clientInfo.animFileIndex))
				{
					float currentFrame = 0.0f, junk2 = 0.0f;
					int cur_frame = 0, junk = 0;
					int strength = G_SaberLockStrength(gent);
					const animation_t* anim = &level.knownAnimFileSets[gent->client->clientInfo.animFileIndex].animations[pm->ps->torsoAnim];
#ifdef _DEBUG
					const qboolean ret =
#endif
						gi.G2API_GetBoneAnimIndex(&gent->ghoul2[gent->playerModel], gent->lowerLumbarBone,
							cg.time ? cg.time : level.time, &currentFrame, &junk, &junk,
							&junk, &junk2, nullptr);
#ifdef _DEBUG
					assert(ret); // this would be pretty bad, the below code seems to assume the call succeeds. -gil
#endif

					if (PM_InSaberLockOld(pm->ps->torsoAnim))
					{
						//old locks
						if (pm->ps->torsoAnim == BOTH_CCWCIRCLELOCK ||
							pm->ps->torsoAnim == BOTH_BF2LOCK)
						{
							cur_frame = floor(currentFrame) - strength;
							//drop my frame one
							if (cur_frame <= anim->firstFrame)
							{
								//I won!  Break out
								PM_SaberLockBreak(gent, genemy, LOCK_VICTORY, strength);
								G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
								return qtrue;
							}
							PM_SetAnimFrame(gent, cur_frame, qtrue, qtrue);
							remaining = cur_frame - anim->firstFrame;
							if (d_saberCombat->integer || g_DebugSaberCombat->integer)
							{
								Com_Printf("%s pushing in saber lock, %d frames to go!\n", gent->NPC_type,
									remaining);
							}
						}
						else
						{
							cur_frame = ceil(currentFrame) + strength;
							//advance my frame one
							if (cur_frame >= anim->firstFrame + anim->numFrames)
							{
								//I won!  Break out
								PM_SaberLockBreak(gent, genemy, LOCK_VICTORY, strength);
								G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
								return qtrue;
							}
							PM_SetAnimFrame(gent, cur_frame, qtrue, qtrue);
							remaining = anim->firstFrame + anim->numFrames - cur_frame;
							if (d_saberCombat->integer || g_DebugSaberCombat->integer)
							{
								Com_Printf("%s pushing in saber lock, %d frames to go!\n", gent->NPC_type,
									remaining);
							}
						}
					}
					else
					{
						//new locks
						if (BG_CheckIncrementLockAnim(pm->ps->torsoAnim, SABER_LOCK_WIN))
						{
							cur_frame = ceil(currentFrame) + strength;
							//advance my frame one
							if (cur_frame >= anim->firstFrame + anim->numFrames)
							{
								//I won!  Break out
								PM_SaberLockBreak(gent, genemy, LOCK_VICTORY, strength);
								G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
								return qtrue;
							}
							PM_SetAnimFrame(gent, cur_frame, qtrue, qtrue);
							remaining = anim->firstFrame + anim->numFrames - cur_frame;
							if (d_saberCombat->integer || g_DebugSaberCombat->integer)
							{
								Com_Printf("%s pushing in saber lock, %d frames to go!\n", gent->NPC_type,
									remaining);
							}
						}
						else
						{
							cur_frame = floor(currentFrame) - strength;
							//drop my frame one
							if (cur_frame <= anim->firstFrame)
							{
								//I won!  Break out
								PM_SaberLockBreak(gent, genemy, LOCK_VICTORY, strength);
								G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
								return qtrue;
							}
							PM_SetAnimFrame(gent, cur_frame, qtrue, qtrue);
							remaining = cur_frame - anim->firstFrame;
							if (d_saberCombat->integer || g_DebugSaberCombat->integer)
							{
								Com_Printf("%s pushing in saber lock, %d frames to go!\n", gent->NPC_type,
									remaining);
							}
						}
					}
					if (!Q_irand(0, 2))
					{
						if (pm->ps->clientNum < MAX_CLIENTS && g_saberLockCinematicCamera->integer < 1)
						{
							if (!Q_irand(0, 3))
							{
								//PM_AddEvent(EV_JUMP);
							}
							else
							{
								PM_AddEvent(Q_irand(EV_PUSHED1, EV_PUSHED3));
							}
						}
						else
						{
							if (gent->NPC && gent->NPC->blockedSpeechDebounceTime < level.time)
							{
								switch (Q_irand(0, 3))
								{
								case 0:
									PM_AddEvent(EV_JUMP);
									gent->NPC->blockedSpeechDebounceTime = level.time + 10000;
									break;
								case 1:
									PM_AddEvent(Q_irand(EV_ANGER1, EV_ANGER3));
									gent->NPC->blockedSpeechDebounceTime = level.time + 10000;
									break;
								case 2:
									PM_AddEvent(Q_irand(EV_TAUNT1, EV_TAUNT3));
									gent->NPC->blockedSpeechDebounceTime = level.time + 10000;
									break;
								case 3:
									PM_AddEvent(Q_irand(EV_GLOAT1, EV_GLOAT3));
									gent->NPC->blockedSpeechDebounceTime = level.time + 10000;
									break;
								default:;
								}
							}
						}
					}
				}
				else
				{
					return qfalse;
				}

				if (ValidAnimFileIndex(genemy->client->clientInfo.animFileIndex))
				{
					const animation_t* anim = &level.knownAnimFileSets[genemy->client->clientInfo.animFileIndex].animations[genemy->client->ps.torsoAnim];

					if (!Q_irand(0, 2) && genemy->NPC && genemy->NPC->blockedSpeechDebounceTime < level.time)
					{
						switch (Q_irand(0, 3))
						{
						case 0:
							G_AddEvent(genemy, EV_PAIN, floor(static_cast<float>(genemy->health) / genemy->max_health * 100.0f));
							genemy->NPC->blockedSpeechDebounceTime = level.time + 10000;
							break;
						case 1:
							G_AddVoiceEvent(genemy, Q_irand(EV_PUSHED1, EV_PUSHED3), 10000);
							genemy->NPC->blockedSpeechDebounceTime = level.time + 10000;
							break;
						case 2:
							G_AddVoiceEvent(genemy, Q_irand(EV_CHOKE1, EV_CHOKE3), 10000);
							genemy->NPC->blockedSpeechDebounceTime = level.time + 10000;
							break;
						case 3:
							G_AddVoiceEvent(genemy, EV_PUSHFAIL, 10000);
							genemy->NPC->blockedSpeechDebounceTime = level.time + 10000;
							break;
						default:;
						}
					}

					if (PM_InSaberLockOld(genemy->client->ps.torsoAnim))
					{
						if (genemy->client->ps.torsoAnim == BOTH_CCWCIRCLELOCK ||
							genemy->client->ps.torsoAnim == BOTH_BF2LOCK)
						{
							PM_SetAnimFrame(genemy, anim->firstFrame + anim->numFrames - remaining, qtrue, qtrue);
						}
						else
						{
							PM_SetAnimFrame(genemy, anim->firstFrame + remaining, qtrue, qtrue);
						}
					}
					else
					{
						if (BG_CheckIncrementLockAnim(genemy->client->ps.torsoAnim, SABER_LOCK_LOSE))
						{
							PM_SetAnimFrame(genemy, anim->firstFrame + anim->numFrames - remaining, qtrue, qtrue);
						}
						else
						{
							PM_SetAnimFrame(genemy, anim->firstFrame + remaining, qtrue, qtrue);
						}
					}
				}
			}
		}
		else
		{
			//FIXME: other ways out of a saberlock?
		}
	}
	else
	{
		//something broke us out of it
		if (gent->painDebounceTime > level.time && genemy->painDebounceTime > level.time)
		{
			PM_SaberLockBreak(gent, genemy, LOCK_DRAW, 0);
			G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
		}
		else if (gent->painDebounceTime > level.time)
		{
			PM_SaberLockBreak(genemy, gent, LOCK_VICTORY, 0);
			G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
		}
		else if (genemy->painDebounceTime > level.time)
		{
			PM_SaberLockBreak(gent, genemy, LOCK_VICTORY, 0);
			G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
		}
		else
		{
			PM_SaberLockBreak(gent, genemy, LOCK_STALEMATE, 0);
			G_Sound(pm->gent, G_SoundIndex(va("sound/weapons/saber/saber_locking_end%d.mp3", index_end)));
		}
	}
	return qtrue;
}

static qboolean G_EnemyInKickRange(const gentity_t* self, const gentity_t* enemy)
{
	if (!self || !enemy)
	{
		return qfalse;
	}
	if (fabs(self->currentOrigin[2] - enemy->currentOrigin[2]) < 32)
	{
		//generally at same height
		if (DistanceHorizontal(self->currentOrigin, enemy->currentOrigin) <= STAFF_KICK_RANGE + 8.0f + self->maxs[
			0] * 1.5f + enemy->maxs[0] * 1.5f)
		{
			//within kicking range!
			return qtrue;
		}
	}
	return qfalse;
}

qboolean G_CanKickEntity(const gentity_t* self, const gentity_t* target)
{
	if (target && target->client
		&& !PM_InKnockDown(&target->client->ps)
		&& !PM_SaberInMassiveBounce(self->client->ps.torsoAnim)
		&& !PM_SaberInBashedAnim(self->client->ps.torsoAnim)
		&& G_EnemyInKickRange(self, target))
	{
		return qtrue;
	}
	return qfalse;
}

float PM_GroundDistance()
{
	trace_t tr;
	vec3_t down = {};

	VectorCopy(pm->ps->origin, down);

	down[2] -= 4096;

	pm->trace(&tr, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask,
		static_cast<EG2_Collision>(0), 0);

	VectorSubtract(pm->ps->origin, tr.endpos, down);

	return VectorLength(down);
}

float G_GroundDistance(const gentity_t* self)
{
	if (!self)
	{
		//wtf?!!
		return Q3_INFINITE;
	}
	trace_t tr;
	vec3_t down = {};

	VectorCopy(self->currentOrigin, down);

	down[2] -= 4096;

	gi.trace(&tr, self->currentOrigin, self->mins, self->maxs, down, self->s.number, self->clipmask,
		static_cast<EG2_Collision>(0), 0);

	VectorSubtract(self->currentOrigin, tr.endpos, down);

	return VectorLength(down);
}

saberMoveName_t G_PickAutoKick(const gentity_t* self, const gentity_t* enemy, const qboolean store_move)
{
	saberMoveName_t kick_move = LS_NONE;
	if (!self || !self->client)
	{
		return LS_NONE;
	}
	if (!enemy)
	{
		return LS_NONE;
	}
	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return LS_NONE;
	}
	vec3_t v_fwd = {}, v_rt = {}, enemy_dir = {};
	const vec3_t fwd_angs = { 0, self->client->ps.viewangles[YAW], 0 };
	VectorSubtract(enemy->currentOrigin, self->currentOrigin, enemy_dir);
	VectorNormalize(enemy_dir); //not necessary, I guess, but doesn't happen often
	AngleVectors(fwd_angs, v_fwd, v_rt, nullptr);
	const float f_dot = DotProduct(enemy_dir, v_fwd);
	const float r_dot = DotProduct(enemy_dir, v_rt);
	if (fabs(r_dot) > 0.5f && fabs(f_dot) < 0.5f)
	{
		//generally to one side
		if (r_dot > 0)
		{
			//kick right
			if (self->client->ps.weapon == WP_SABER && self->client->ps.SaberActive())
			{
				kick_move = LS_SLAP_R;
			}
			else
			{
				kick_move = LS_KICK_R;
			}
		}
		else
		{
			//kick left
			if (self->client->ps.weapon == WP_SABER && self->client->ps.SaberActive())
			{
				kick_move = LS_SLAP_L;
			}
			else
			{
				kick_move = LS_KICK_L;
			}
		}
	}
	else if (fabs(f_dot) > 0.5f && fabs(r_dot) < 0.5f)
	{
		//generally in front or behind us
		if (f_dot > 0)
		{
			//kick fwd
			if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && self->client->ps.weapon == WP_SABER && self->
				client->ps.SaberActive())
			{
				kick_move = LS_KICK_F2;
			}
			else
			{
				kick_move = LS_KICK_F;
			}
		}
		else
		{
			//kick back
			if (PM_CrouchingAnim(self->client->ps.legsAnim))
			{
				kick_move = LS_KICK_B3;
			}
			else
			{
				kick_move = LS_KICK_B;
			}
		}
	}
	else
	{
		//diagonal to us, kick would miss
	}
	if (kick_move != LS_NONE)
	{
		//have a valid one to do
		if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			//if in air, convert kick to an in-air kick
			const float gDist = G_GroundDistance(self);
			//let's only allow air kicks if a certain distance from the ground
			//it's silly to be able to do them right as you land.
			//also looks wrong to transition from a non-complete flip anim...
			if ((!PM_FlippingAnim(self->client->ps.legsAnim) || self->client->ps.legsAnimTimer <= 0) &&
				gDist > 64.0f && //strict minimum
				gDist > -self->client->ps.velocity[2] - 64.0f)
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
					kick_move = LS_NONE;
					break;
				}
			}
			else
			{
				//leave it as a normal kick unless we're too high up
				if (gDist > 128.0f || self->client->ps.velocity[2] >= 0)
				{
					//off ground, but too close to ground
					kick_move = LS_NONE;
				}
			}
		}
		if (store_move)
		{
			self->client->ps.saberMoveNext = kick_move;
		}
	}
	return kick_move;
}

static saberMoveName_t PM_PickAutoKick(const gentity_t* enemy)
{
	return G_PickAutoKick(pm->gent, enemy, qfalse);
}

saberMoveName_t g_pick_auto_multi_kick(gentity_t* self, const qboolean allow_singles, const qboolean store_move)
{
	// Static to avoid 4–8 KB stack allocation
	static gentity_t* entity_list[MAX_GENTITIES];

	if (!self || !self->client)
	{
		return LS_NONE;
	}

	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) ||
		PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return LS_NONE;
	}

	vec3_t center = {};
	VectorCopy(self->currentOrigin, center);

	const float half_width = self->maxs[0] * 1.5f;
	const float radius = half_width + half_width + STAFF_KICK_RANGE + 24.0f;
	const float radius_sq = radius * radius;

	vec3_t mins = { 0 }, maxs = { 0 };
	for (int i = 0; i < 3; i++)
	{
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}

	const int num_listed_entities = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	saberMoveName_t best_kick = LS_NONE;
	gentity_t* best_ent = nullptr;
	float            best_dist_to_ent = Q3_INFINITE;

	int enemies_front = 0;
	int enemies_back = 0;
	int enemies_right = 0;
	int enemies_left = 0;
	int enemies_spin = 0;

	for (int e = 0; e < num_listed_entities; e++)
	{
		gentity_t* ent = entity_list[e];
		if (!ent || ent == self)
		{
			continue;
		}

		if (ent->owner == self)
		{
			continue;
		}

		if (!ent->inuse)
		{
			continue;
		}

		if (!ent->client)
		{
			continue;
		}

		if (ent->client->playerTeam == self->client->playerTeam)
		{
			continue;
		}

		if (ent->health <= 0)
		{
			continue;
		}

		const float dist_to_ent = DistanceSquared(ent->currentOrigin, center);
		if (dist_to_ent > radius_sq)
		{
			continue;
		}

		saberMoveName_t kick_move = G_PickAutoKick(self, ent, qfalse);

		if (kick_move == LS_KICK_F_AIR ||
			kick_move == LS_KICK_F_AIR2 ||
			kick_move == LS_KICK_B_AIR ||
			kick_move == LS_KICK_R_AIR ||
			kick_move == LS_KICK_L_AIR)
		{
			// Can't do multikicks in air
		}
		else
		{
			switch (kick_move)
			{
			case LS_KICK_F:
			case LS_HILT_BASH:
				enemies_front++;
				break;

			case LS_KICK_B:
			case LS_KICK_B3:
				enemies_back++;
				break;

			case LS_KICK_R:
			case LS_SLAP_R:
				enemies_right++;
				break;

			case LS_KICK_L:
			case LS_SLAP_L:
				enemies_left++;
				break;

			default:
				if (kick_move != LS_NONE)
				{
					enemies_spin++;
				}
				break;
			}
		}

		// Corrected: pick the closest valid single‑kick target
		if (allow_singles && kick_move != LS_NONE)
		{
			if (dist_to_ent < best_dist_to_ent)
			{
				best_dist_to_ent = dist_to_ent;
				best_kick = kick_move;
				best_ent = ent;
			}
		}
	}

	saberMoveName_t kick_move = LS_NONE;

	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		if (enemies_front && enemies_back &&
			enemies_front + enemies_back - (enemies_right + enemies_left) > 1)
		{
			kick_move = (self->client->NPC_class == CLASS_VADER) ? LS_KICK_F : LS_KICK_BF;
		}
		else if (enemies_right && enemies_left &&
			enemies_right + enemies_left - (enemies_front + enemies_back) > 1)
		{
			kick_move = (self->client->NPC_class == CLASS_VADER) ? LS_KICK_R : LS_KICK_RL;
		}
		else if ((enemies_front || enemies_back) && (enemies_right || enemies_left))
		{
			kick_move = (self->client->NPC_class == CLASS_VADER) ? LS_KICK_B3 : LS_KICK_S;
		}
		else if (enemies_spin > 1)
		{
			kick_move = (self->client->NPC_class == CLASS_VADER) ? LS_KICK_B3 : LS_KICK_S;
		}
	}

	if (kick_move == LS_NONE && best_kick != LS_NONE)
	{
		kick_move = best_kick;

		if ((self->s.number < MAX_CLIENTS || G_ControlledByPlayer(self)) &&
			best_ent != nullptr)
		{
			G_SetEnemy(self, best_ent);
		}
	}

	if (kick_move != LS_NONE && store_move)
	{
		self->client->ps.saberMoveNext = kick_move;
	}

	return kick_move;
}

static qboolean PM_PickAutoMultiKick(const qboolean allow_singles)
{
	const saberMoveName_t kick_move = g_pick_auto_multi_kick(pm->gent, allow_singles, qfalse);
	if (kick_move != LS_NONE)
	{
		PM_SetSaberMove(kick_move);
		return qtrue;
	}
	return qfalse;
}

static qboolean PM_CheckKickAttack()
{
	if (pm->cmd.buttons & BUTTON_KICK
		&& !(pm->cmd.buttons & BUTTON_DASH)
		&& pm->gent->client->NPC_class != CLASS_DROIDEKA
		&& !(pm->ps->forcePowersActive & 1 << FP_LIGHTNING)
		&& (!PM_FlippingAnim(pm->ps->legsAnim) || pm->ps->legsAnimTimer <= 250))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean PM_CheckAltKickAttack()
{
	if (pm->cmd.buttons & BUTTON_ALT_ATTACK || pm->cmd.buttons & BUTTON_KICK
		&& !(pm->cmd.buttons & BUTTON_DASH)
		&& pm->gent->client->NPC_class != CLASS_DROIDEKA
		&& (!PM_FlippingAnim(pm->ps->legsAnim) || pm->ps->legsAnimTimer <= 250))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean PM_CheckUpsideDownAttack()
{
	if (pm->ps->saberMove != LS_READY)
	{
		return qfalse;
	}
	if (!(pm->cmd.buttons & BUTTON_ATTACK))
	{
		return qfalse;
	}
	if (pm->ps->saberAnimLevel < SS_FAST
		|| pm->ps->saberAnimLevel > SS_STRONG)
	{
		return qfalse;
	}
	if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		//FIXME: check ranks?
		return qfalse;
	}

	switch (pm->ps->legsAnim)
	{
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_ALORA_FLIP_B_MD2_MD9:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_ALORA_FLIP_B_MD2:
	case BOTH_ALORA_FLIP_B:
	case BOTH_FORCEWALLRUNFLIP_END:
	{
		const float anim_length = PM_AnimLength(pm->gent->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(pm->ps->legsAnim));
		const float elapsed_time = anim_length - pm->ps->legsAnimTimer;
		const float mid_point = anim_length / 2.0f;
		if (elapsed_time < mid_point - 100.0f
			|| elapsed_time > mid_point + 100.0f)
		{
			//only a 200ms window (in middle of anim) of opportunity to do this move in these anims
			return qfalse;
		}
	}
	[[fallthrough]];
	case BOTH_FLIP_HOLD7:
		pm->ps->pm_flags |= PMF_SLOW_MO_FALL;
		PM_SetSaberMove(LS_UPSIDE_DOWN_ATTACK);
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean PM_saberMoveOkayForKata()
{
	if (g_saberNewControlScheme->integer)
	{
		if (pm->ps->saberMove == LS_READY //not doing anything
			|| PM_SaberInReflect(pm->ps->saberMove)) //interrupt a projectile blocking move
		{
			return qtrue;
		}
		return qfalse;
	}
	//old control scheme, allow it to interrupt a start or ready
	if (pm->ps->saberMove == LS_READY
		|| PM_SaberInReflect(pm->ps->saberMove) //interrupt a projectile blocking move
		|| PM_SaberInStart(pm->ps->saberMove))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean PM_CanDoKata()
{
	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

	if (!pm->ps->saberInFlight //not throwing saber
		&& PM_saberMoveOkayForKata()
		&& !PM_SaberInKata(static_cast<saberMoveName_t>(pm->ps->saberMove))
		&& !PM_InKataAnim(pm->ps->legsAnim)
		&& !PM_InKataAnim(pm->ps->torsoAnim)
		&& pm->ps->groundEntityNum != ENTITYNUM_NONE //not in the air
		&& pm->cmd.buttons & BUTTON_ATTACK //pressing attack
		&& pm->cmd.forwardmove >= 0 //not moving back (used to be !pm->cmd.forwardmove)
		&& !pm->cmd.rightmove //not moving r/l
		&& pm->cmd.upmove <= 0 //not jumping...?
		&& G_TryingKataAttack(&pm->cmd)
		&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_KATA_ATTACK_POWER, qtrue, isPlayer)) // have enough power
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean PM_CanDoRollStab()
{
	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

	if (!pm->ps->saberInFlight //not throwing saber
		&& pm->ps->groundEntityNum != ENTITYNUM_NONE //not in the air
		&& pm->cmd.buttons & BUTTON_ATTACK //pressing attack
		&& pm->cmd.forwardmove >= 0 //not moving back (used to be !pm->cmd.forwardmove)
		&& !pm->cmd.rightmove //not moving r/l
		&& pm->cmd.upmove <= 0 //not jumping...?
		&& (!(pm->ps->saber[0].saberFlags & SFL_NO_ROLL_STAB)
			&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_ROLL_STAB)))
		&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_KATA_ATTACK_POWER, qtrue, isPlayer)) // have enough power
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_Can_Do_Kill_Move()
{
	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

	if (!pm->ps->saberInFlight //not throwing saber
		&& pm->cmd.buttons & BUTTON_ATTACK //pressing attack
		&& pm->cmd.forwardmove >= 0 //not moving back (used to be !pm->cmd.forwardmove)
		&& !pm->cmd.rightmove //not moving r/l
		&& !in_camera //not in camera mode
		&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_FB, qtrue, isPlayer)) // have enough power
	{
		return qtrue;
	}
	return qfalse;
}

static void PM_SaberDroidWeapon()
{
	// make weapon function
	if (pm->ps->weaponTime > 0)
	{
		pm->ps->weaponTime -= pml.msec;
		if (pm->ps->weaponTime <= 0)
		{
			pm->ps->weaponTime = 0;
		}
	}

	// Now we saberdroids to a block action by the player's lightsaber.
	if (pm->ps->saberBlocked)
	{
		switch (pm->ps->saberBlocked)
		{
		case BLOCKED_PARRY_BROKEN:
			PM_SetAnim(pm, SETANIM_BOTH, Q_irand(BOTH_PAIN1, BOTH_PAIN3),
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_ATK_BOUNCE:
			PM_SetAnim(pm, SETANIM_BOTH, Q_irand(BOTH_PAIN1, BOTH_PAIN3),
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_UPPER_RIGHT:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_UPPER_RIGHT_PROJ:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_BLOCKATTACK_RIGHT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_LOWER_RIGHT:
		case BLOCKED_LOWER_RIGHT_PROJ:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P1_S1_BR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_UPPER_LEFT:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P1_S1_TL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_UPPER_LEFT_PROJ:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_BLOCKATTACK_LEFT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_LOWER_LEFT:
		case BLOCKED_LOWER_LEFT_PROJ:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P1_S1_BL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_TOP:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P1_S1_T_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_TOP_PROJ:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P1_S1_T_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_FRONT:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P1_S1_T1_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_FRONT_PROJ:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P1_S1_T1_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_BLOCKATTACK_LEFT:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_BLOCKATTACK_LEFT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_BLOCKATTACK_RIGHT:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_BLOCKATTACK_RIGHT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_BLOCKATTACK_FRONT:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P7_S7_T_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		case BLOCKED_BACK:
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_P1_S1_B_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			pm->ps->legsAnimTimer += Q_irand(200, 1000);
			pm->ps->weaponTime = pm->ps->legsAnimTimer;
			break;
		default:
			pm->ps->saberBlocked = BLOCKED_NONE;
			break;
		}

		pm->ps->saberBlocked = BLOCKED_NONE;
		pm->ps->saberBounceMove = LS_NONE;
		pm->ps->weaponstate = WEAPON_READY;
	}
}

static void PM_TryGrab()
{
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE && pm->ps->weaponTime <= 0)
	{
		PM_SetAnim(pm, SETANIM_BOTH, BOTH_KYLE_GRAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		pm->ps->torsoAnimTimer += 200;
		pm->ps->weaponTime = pm->ps->torsoAnimTimer;
		pm->ps->saberMove = pm->ps->saberMoveNext = LS_READY;
		VectorClear(pm->ps->velocity);
		VectorClear(pm->ps->moveDir);
		pm->cmd.rightmove = pm->cmd.forwardmove = pm->cmd.upmove = 0;
		if (pm->gent)
		{
			pm->gent->painDebounceTime = level.time + pm->ps->torsoAnimTimer;
		}
		pm->ps->SaberDeactivate();
	}
}

static void PM_TryAirKick(const saberMoveName_t kick_move)
{
	if (pm->ps->groundEntityNum < ENTITYNUM_NONE)
	{
		//just do it
		PM_SetSaberMove(kick_move);
	}
	else
	{
		const float g_dist = PM_GroundDistance();
		//let's only allow air kicks if a certain distance from the ground
		//it's silly to be able to do them right as you land.
		//also looks wrong to transition from a non-complete flip anim...
		if ((!PM_FlippingAnim(pm->ps->legsAnim) || pm->ps->legsAnimTimer <= 0) &&
			g_dist > 64.0f && //strict minimum
			g_dist > -pm->ps->velocity[2] - 64.0f)
			//make sure we are high to ground relative to downward velocity as well
		{
			PM_SetSaberMove(kick_move);
		}
		else
		{
			//leave it as a normal kick unless we're too high up
			if (g_dist > 128.0f || pm->ps->velocity[2] >= 0)
			{
				//off ground, but too close to ground
			}
			else
			{
				//high close enough to ground to do a normal kick, convert it
				switch (kick_move)
				{
				case LS_KICK_F_AIR:
					PM_SetSaberMove(LS_KICK_F);
					break;
				case LS_KICK_F_AIR2:
					PM_SetSaberMove(LS_KICK_F2);
					break;
				case LS_KICK_B_AIR:
					PM_SetSaberMove(LS_KICK_B);
					break;
				case LS_KICK_R_AIR:
					PM_SetSaberMove(LS_KICK_R);
					break;
				case LS_KICK_L_AIR:
					PM_SetSaberMove(LS_KICK_L);
					break;
				default:
					break;
				}
			}
		}
	}
}

void PM_SetMeleeBlock()
{
	if (pm->ps->ManualBlockingFlags & 1 << MBF_MELEEBLOCK)
	{
		//only in the real meleeblock pmove
		if (pm->cmd.rightmove || pm->cmd.forwardmove) //pushing a direction
		{
			int anim = -1;

			if (pm->cmd.rightmove > 0)
			{
				//lean right
				if (pm->cmd.forwardmove > 0)
				{
					//lean forward right
					if (pm->ps->torsoAnim == MELEE_STANCE_HOLD_RT)
					{
						anim = pm->ps->torsoAnim;
					}
					else
					{
						anim = MELEE_STANCE_RT;
					}
					pm->cmd.rightmove = 0;
					pm->cmd.forwardmove = 0;
				}
				else if (pm->cmd.forwardmove < 0)
				{
					//lean backward right
					if (pm->ps->torsoAnim == MELEE_STANCE_HOLD_BR)
					{
						anim = pm->ps->torsoAnim;
					}
					else
					{
						anim = MELEE_STANCE_BR;
					}
					pm->cmd.rightmove = 0;
					pm->cmd.forwardmove = 0;
				}
				else
				{
					//lean right
					if (pm->ps->torsoAnim == MELEE_STANCE_HOLD_RT)
					{
						anim = pm->ps->torsoAnim;
					}
					else
					{
						anim = MELEE_STANCE_RT;
					}
					pm->cmd.rightmove = 0;
					pm->cmd.forwardmove = 0;
				}
			}
			else if (pm->cmd.rightmove < 0)
			{
				//lean left
				if (pm->cmd.forwardmove > 0)
				{
					//lean forward left
					if (pm->ps->torsoAnim == MELEE_STANCE_HOLD_LT)
					{
						anim = pm->ps->torsoAnim;
					}
					else
					{
						anim = MELEE_STANCE_LT;
					}
					pm->cmd.rightmove = 0;
					pm->cmd.forwardmove = 0;
				}
				else if (pm->cmd.forwardmove < 0)
				{
					//lean backward left
					if (pm->ps->torsoAnim == MELEE_STANCE_HOLD_BL)
					{
						anim = pm->ps->torsoAnim;
					}
					else
					{
						anim = MELEE_STANCE_BL;
					}
					pm->cmd.rightmove = 0;
					pm->cmd.forwardmove = 0;
				}
				else
				{
					//lean left
					if (pm->ps->torsoAnim == MELEE_STANCE_HOLD_LT)
					{
						anim = pm->ps->torsoAnim;
					}
					else
					{
						anim = MELEE_STANCE_LT;
					}
					pm->cmd.rightmove = 0;
					pm->cmd.forwardmove = 0;
				}
			}
			else
			{
				//not pressing either side
				if (pm->cmd.forwardmove > 0)
				{
					//lean forward
					if (PM_MeleeblockAnim(pm->ps->torsoAnim))
					{
						anim = pm->ps->torsoAnim;
					}
					else // 2026-11-10 (audit): the "else if (Q_irand(0, 1))" branch here was the same code; merged
					{
						anim = MELEE_STANCE_T;
					}
					pm->cmd.rightmove = 0;
					pm->cmd.forwardmove = 0;
				}
				else if (pm->cmd.forwardmove < 0)
				{
					//lean backward
					if (PM_MeleeblockAnim(pm->ps->torsoAnim))
					{
						anim = pm->ps->torsoAnim;
					}
					else // 2026-11-10 (audit): the "else if (Q_irand(0, 1))" branch here was the same code; merged
					{
						anim = MELEE_STANCE_B;
					}
					pm->cmd.rightmove = 0;
					pm->cmd.forwardmove = 0;
				}
			}
			if (anim != -1)
			{
				int extra_hold_time = 0;
				if (PM_MeleeblockAnim(pm->ps->torsoAnim) && !PM_MeleeblockHoldAnim(pm->ps->torsoAnim))
				{
					//use the hold pose, don't start it all over again
					anim = MELEE_STANCE_HOLD_LT + (anim - MELEE_STANCE_LT);
					extra_hold_time = 600;
				}
				if (anim == pm->ps->torsoAnim)
				{
					if (pm->ps->torsoAnimTimer < 600)
					{
						pm->ps->torsoAnimTimer = 600;
					}
				}
				else
				{
					PM_SetAnim(pm, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					pm->cmd.forwardmove = 0;
					pm->cmd.rightmove = 0;
					pm->cmd.upmove = 0;
				}
				if (extra_hold_time && pm->ps->torsoAnimTimer < extra_hold_time)
				{
					pm->ps->torsoAnimTimer += extra_hold_time;
					pm->cmd.forwardmove = 0;
					pm->cmd.rightmove = 0;
					pm->cmd.upmove = 0;
				}
				if (pm->ps->groundEntityNum != ENTITYNUM_NONE && !pm->cmd.upmove)
				{
					PM_SetAnim(pm, SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					pm->ps->legsAnimTimer = pm->ps->torsoAnimTimer;
					pm->cmd.forwardmove = 0;
					pm->cmd.rightmove = 0;
					pm->cmd.upmove = 0;
				}
				else
				{
					PM_SetAnim(pm, SETANIM_LEGS, anim, SETANIM_FLAG_NORMAL);
					pm->cmd.forwardmove = 0;
					pm->cmd.rightmove = 0;
					pm->cmd.upmove = 0;
				}
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
		}
	}
}

static qboolean InSaberDelayAnimation(const int move)
{
	if (move >= 665 && move <= 669
		|| move >= 690 && move <= 694
		|| move >= 715 && move <= 719)
	{
		return qtrue;
	}
	return qfalse;
}

void PM_CheckKick()
{
	if (!PM_SaberInBounce(pm->ps->saberMove)
		&& !PM_SaberInKnockaway(pm->ps->saberMove)
		&& !PM_SaberInBrokenParry(pm->ps->saberMove)
		&& !PM_KickMove(pm->ps->saberMove)
		&& !PM_KickingAnim(pm->ps->torsoAnim)
		&& !PM_KickingAnim(pm->ps->legsAnim)
		&& !PM_InRoll(pm->ps)
		&& !PM_InKnockDown(pm->ps)) //not already in a kick
	{
		//player kicks
		if (pm->cmd.rightmove)
		{
			//kick to side
			if (pm->cmd.rightmove > 0)
			{
				//kick right
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
				{
					PM_TryAirKick(LS_KICK_R_AIR);
				}
				else
				{
					if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
					{
						PM_SetSaberMove(LS_SLAP_R);
					}
					else
					{
						PM_SetSaberMove(LS_KICK_R);
					}
				}
			}
			else
			{
				//kick left
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
				{
					PM_TryAirKick(LS_KICK_L_AIR);
				}
				else
				{
					if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
					{
						PM_SetSaberMove(LS_SLAP_L);
					}
					else
					{
						PM_SetSaberMove(LS_KICK_L);
					}
				}
			}
			pm->cmd.rightmove = 0;
		}
		else if (pm->cmd.forwardmove)
		{
			//kick front/back
			if (pm->cmd.forwardmove > 0)
			{
				//kick fwd
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
				{
					PM_TryAirKick(LS_KICK_F_AIR);
				}
				else if (pm->ps->groundEntityNum != ENTITYNUM_NONE && pm->ps->weapon == WP_SABER && pm->ps->
					SaberActive())
				{
					if (G_CheckEnemyPresence(pm->gent, DIR_FRONT, 64.0f, 12.0f))
					{
						if (pm->ps->saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
						{
							PM_SetSaberMove(LS_HILT_BASH);
						}
						else
						{
							PM_SetSaberMove(LS_SMACK_L);
						}
					}
					else
					{
						PM_SetSaberMove(LS_KICK_F2);
					}
				}
				else
				{
					PM_SetSaberMove(LS_KICK_F);
				}
			}
			else if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
			{
				PM_TryAirKick(LS_KICK_B_AIR);
			}
			else
			{
				//kick back
				if (PM_CrouchingAnim(pm->ps->legsAnim))
				{
					PM_SetSaberMove(LS_KICK_B3);
				}
				else
				{
					PM_SetSaberMove(LS_KICK_B2);
				}
			}
			pm->cmd.forwardmove = 0;
		}
		else if (pm->gent
			&& pm->gent->enemy
			&& G_CanKickEntity(pm->gent, pm->gent->enemy))
		{
			//auto-pick?
			if (PM_PickAutoMultiKick(qfalse))
			{
				//kicked!
				if (pm->ps->saberMove == LS_KICK_RL)
				{
					//just pull back
					if (d_slowmodeath->integer > 3)
					{
						G_StartMatrixEffect(pm->gent, MEF_NO_SPIN, pm->ps->legsAnimTimer + 500);
					}
					else
					{
						if (d_slowmoaction->integer && (pm->gent->owner->s.number < MAX_CLIENTS ||
							G_ControlledByPlayer(pm->gent->owner)))
						{
							G_StartStasisEffect(pm->gent, MEF_NO_SPIN, pm->ps->legsAnimTimer + 500);
						}
					}
				}
				else
				{
					//normal spin
					if (d_slowmodeath->integer > 3)
					{
						G_StartMatrixEffect(pm->gent, 0, pm->ps->legsAnimTimer + 500);
					}
				}
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE
					&& (pm->ps->saberMove == LS_KICK_S
						|| pm->ps->saberMove == LS_KICK_BF
						|| pm->ps->saberMove == LS_KICK_RL))
				{
					//in the air and doing a jump-kick, which is a ground anim, so....
					//cut z velocity...?
					pm->ps->velocity[2] = 0;
				}
				pm->cmd.upmove = 0;
			}
			else
			{
				const saberMoveName_t kick_move = PM_PickAutoKick(pm->gent->enemy);
				if (kick_move != LS_NONE)
				{
					//Matrix?
					PM_SetSaberMove(kick_move);
					int meFlags = 0;
					switch (kick_move)
					{
					case LS_KICK_B: //just pull back
					case LS_KICK_B_AIR: //just pull back
						meFlags = MEF_NO_SPIN;
						break;
					case LS_KICK_L: //spin to the left
					case LS_KICK_L_AIR: //spin to the left
						meFlags = MEF_REVERSE_SPIN;
						break;
					default:
						break;
					}
					if (d_slowmodeath->integer > 3)
					{
						G_StartMatrixEffect(pm->gent, meFlags, pm->ps->legsAnimTimer + 500);
					}
				}
			}
		}
		else
		{
			if (PM_PickAutoMultiKick(qtrue))
			{
				int me_flags = 0;
				switch (pm->ps->saberMove)
				{
				case LS_KICK_RL: //just pull back
				case LS_KICK_B: //just pull back
				case LS_KICK_B_AIR: //just pull back
					me_flags = MEF_NO_SPIN;
					break;
				case LS_KICK_L: //spin to the left
				case LS_KICK_L_AIR: //spin to the left
					me_flags = MEF_REVERSE_SPIN;
					break;
				default:
					break;
				}
				if (d_slowmodeath->integer > 3)
				{
					G_StartMatrixEffect(pm->gent, me_flags, pm->ps->legsAnimTimer + 500);
				}
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE
					&& (pm->ps->saberMove == LS_KICK_S
						|| pm->ps->saberMove == LS_KICK_BF
						|| pm->ps->saberMove == LS_KICK_RL))
				{
					//in the air and doing a jump-kick, which is a ground anim, so....
					//cut z velocity...?
					pm->ps->velocity[2] = 0;
				}
				pm->cmd.upmove = 0;
			}
		}
	}
}

static void PM_MeleeKickForConditions()
{
	if (!PM_SaberInBounce(pm->ps->saberMove)
		&& !PM_SaberInKnockaway(pm->ps->saberMove)
		&& !PM_SaberInBrokenParry(pm->ps->saberMove)
		&& !PM_KickMove(pm->ps->saberMove)
		&& !PM_KickingAnim(pm->ps->torsoAnim)
		&& !PM_KickingAnim(pm->ps->legsAnim)
		&& !PM_InRoll(pm->ps)
		&& !PM_InKnockDown(pm->ps)) //not already in a kick
	{
		//player kicks
		if (pm->cmd.rightmove)
		{
			//kick to side
			if (pm->cmd.rightmove > 0)
			{
				//kick right
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
				{
					PM_TryAirKick(LS_KICK_R_AIR);
				}
				else
				{
					if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
					{
						PM_SetSaberMove(LS_SLAP_R);
					}
					else
					{
						PM_SetSaberMove(LS_KICK_R);
					}
				}
			}
			else
			{
				//kick left
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
				{
					PM_TryAirKick(LS_KICK_L_AIR);
				}
				else
				{
					if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
					{
						PM_SetSaberMove(LS_SLAP_L);
					}
					else
					{
						PM_SetSaberMove(LS_KICK_L);
					}
				}
			}
			pm->cmd.rightmove = 0;
		}
		else if (pm->cmd.forwardmove)
		{
			//kick front/back
			if (pm->cmd.forwardmove > 0)
			{
				//kick fwd
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
				{
					PM_TryAirKick(LS_KICK_F_AIR);
				}
				else if (pm->ps->groundEntityNum != ENTITYNUM_NONE && pm->ps->weapon == WP_SABER && pm->ps->
					SaberActive())
				{
					if (G_CheckEnemyPresence(pm->gent, DIR_FRONT, 64.0f, 12.0f))
					{
						if (pm->ps->saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
						{
							PM_SetSaberMove(LS_HILT_BASH);
						}
						else
						{
							PM_SetSaberMove(LS_SMACK_L);
						}
					}
					else
					{
						PM_SetSaberMove(LS_KICK_F2);
					}
				}
				else
				{
					PM_SetSaberMove(LS_KICK_F);
				}
			}
			else if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
			{
				PM_TryAirKick(LS_KICK_B_AIR);
			}
			else
			{
				//kick back
				if (PM_CrouchingAnim(pm->ps->legsAnim))
				{
					PM_SetSaberMove(LS_KICK_B3);
				}
				else
				{
					PM_SetSaberMove(LS_KICK_B2);
				}
			}
			pm->cmd.forwardmove = 0;
		}
		else if (pm->gent
			&& pm->gent->enemy
			&& G_CanKickEntity(pm->gent, pm->gent->enemy))
		{
			//auto-pick?
			if (PM_PickAutoMultiKick(qfalse))
			{
				//kicked!
				if (pm->ps->saberMove == LS_KICK_RL)
				{
					//just pull back
					if (d_slowmodeath->integer > 3)
					{
						G_StartMatrixEffect(pm->gent, MEF_NO_SPIN, pm->ps->legsAnimTimer + 500);
					}
					else
					{
						if (d_slowmoaction->integer && (pm->gent->owner->s.number < MAX_CLIENTS ||
							G_ControlledByPlayer(pm->gent->owner)))
						{
							G_StartStasisEffect(pm->gent, MEF_NO_SPIN, pm->ps->legsAnimTimer + 500);
						}
					}
				}
				else
				{
					//normal spin
					if (d_slowmodeath->integer > 3)
					{
						G_StartMatrixEffect(pm->gent, 0, pm->ps->legsAnimTimer + 500);
					}
				}
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE
					&& (pm->ps->saberMove == LS_KICK_S
						|| pm->ps->saberMove == LS_KICK_BF
						|| pm->ps->saberMove == LS_KICK_RL))
				{
					//in the air and doing a jump-kick, which is a ground anim, so....
					//cut z velocity...?
					pm->ps->velocity[2] = 0;
				}
				pm->cmd.upmove = 0;
			}
			else
			{
				const saberMoveName_t kick_move = PM_PickAutoKick(pm->gent->enemy);
				if (kick_move != LS_NONE)
				{
					//Matrix?
					PM_SetSaberMove(kick_move);
					int meFlags = 0;
					switch (kick_move)
					{
					case LS_KICK_B: //just pull back
					case LS_KICK_B_AIR: //just pull back
						meFlags = MEF_NO_SPIN;
						break;
					case LS_KICK_L: //spin to the left
					case LS_KICK_L_AIR: //spin to the left
						meFlags = MEF_REVERSE_SPIN;
						break;
					default:
						break;
					}
					if (d_slowmodeath->integer > 3)
					{
						G_StartMatrixEffect(pm->gent, meFlags, pm->ps->legsAnimTimer + 500);
					}
				}
			}
		}
		else
		{
			if (PM_PickAutoMultiKick(qtrue))
			{
				int me_flags = 0;
				switch (pm->ps->saberMove)
				{
				case LS_KICK_RL: //just pull back
				case LS_KICK_B: //just pull back
				case LS_KICK_B_AIR: //just pull back
					me_flags = MEF_NO_SPIN;
					break;
				case LS_KICK_L: //spin to the left
				case LS_KICK_L_AIR: //spin to the left
					me_flags = MEF_REVERSE_SPIN;
					break;
				default:
					break;
				}
				if (d_slowmodeath->integer > 3)
				{
					G_StartMatrixEffect(pm->gent, me_flags, pm->ps->legsAnimTimer + 500);
				}
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE
					&& (pm->ps->saberMove == LS_KICK_S
						|| pm->ps->saberMove == LS_KICK_BF
						|| pm->ps->saberMove == LS_KICK_RL))
				{
					//in the air and doing a jump-kick, which is a ground anim, so....
					//cut z velocity...?
					pm->ps->velocity[2] = 0;
				}
				pm->cmd.upmove = 0;
			}
		}
	}
}

void PM_MeleeMoveForConditions()
{
	if (!PM_SaberInBounce(pm->ps->saberMove)
		&& !PM_SaberInKnockaway(pm->ps->saberMove)
		&& !PM_SaberInBrokenParry(pm->ps->saberMove)
		&& !PM_KickMove(pm->ps->saberMove)
		&& !PM_KickingAnim(pm->ps->torsoAnim)
		&& !PM_KickingAnim(pm->ps->legsAnim)
		&& !PM_InRoll(pm->ps)
		&& !PM_InKnockDown(pm->ps)) //not already in a kick
	{
		//player kicks
		if (pm->cmd.rightmove)
		{
			//kick to side
			if (pm->cmd.rightmove > 0)
			{
				//kick right
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
				{
					PM_TryAirKick(LS_KICK_R_AIR);
				}
				else
				{
					if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
					{
						PM_SetSaberMove(LS_SLAP_R);
					}
					else
					{
						PM_SetSaberMove(LS_KICK_R);
					}
				}
			}
			else
			{
				//kick left
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
				{
					PM_TryAirKick(LS_KICK_L_AIR);
				}
				else
				{
					if (pm->ps->weapon == WP_SABER && pm->ps->SaberActive())
					{
						PM_SetSaberMove(LS_SLAP_L);
					}
					else
					{
						PM_SetSaberMove(LS_KICK_L);
					}
				}
			}
			pm->cmd.rightmove = 0;
		}
		else if (pm->cmd.forwardmove)
		{
			//kick front/back
			if (pm->cmd.forwardmove > 0)
			{
				//kick fwd
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
				{
					PM_TryAirKick(LS_KICK_F_AIR);
				}
				else if (pm->ps->groundEntityNum != ENTITYNUM_NONE && pm->ps->weapon == WP_SABER && pm->ps->
					SaberActive())
				{
					if (G_CheckEnemyPresence(pm->gent, DIR_FRONT, 64.0f, 12.0f))
					{
						if (pm->ps->saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
						{
							PM_SetSaberMove(LS_HILT_BASH);
						}
						else
						{
							PM_SetSaberMove(LS_SMACK_L);
						}
					}
					else
					{
						PM_SetSaberMove(LS_KICK_F2);
					}
				}
				else
				{
					PM_SetSaberMove(LS_KICK_F);
				}
			}
			else if (pm->ps->groundEntityNum == ENTITYNUM_NONE || pm->cmd.upmove > 0)
			{
				PM_TryAirKick(LS_KICK_B_AIR);
			}
			else
			{
				//kick back
				if (PM_CrouchingAnim(pm->ps->legsAnim))
				{
					PM_SetSaberMove(LS_KICK_B3);
				}
				else
				{
					PM_SetSaberMove(LS_KICK_B2);
				}
			}
			pm->cmd.forwardmove = 0;
		}
		else if (pm->gent
			&& pm->gent->enemy
			&& G_CanKickEntity(pm->gent, pm->gent->enemy))
		{
			//auto-pick?
			if (PM_PickAutoMultiKick(qfalse))
			{
				//kicked!
				if (pm->ps->saberMove == LS_KICK_RL)
				{
					//just pull back
					if (d_slowmodeath->integer > 3)
					{
						G_StartMatrixEffect(pm->gent, MEF_NO_SPIN, pm->ps->legsAnimTimer + 500);
					}
					else
					{
						if (d_slowmoaction->integer && (pm->gent->owner->s.number < MAX_CLIENTS ||
							G_ControlledByPlayer(pm->gent->owner)))
						{
							G_StartStasisEffect(pm->gent, MEF_NO_SPIN, pm->ps->legsAnimTimer + 500);
						}
					}
				}
				else
				{
					//normal spin
					if (d_slowmodeath->integer > 3)
					{
						G_StartMatrixEffect(pm->gent, 0, pm->ps->legsAnimTimer + 500);
					}
				}
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE
					&& (pm->ps->saberMove == LS_KICK_S
						|| pm->ps->saberMove == LS_KICK_BF
						|| pm->ps->saberMove == LS_KICK_RL))
				{
					//in the air and doing a jump-kick, which is a ground anim, so....
					//cut z velocity...?
					pm->ps->velocity[2] = 0;
				}
				pm->cmd.upmove = 0;
			}
			else
			{
				const saberMoveName_t kick_move = PM_PickAutoKick(pm->gent->enemy);
				if (kick_move != LS_NONE)
				{
					//Matrix?
					PM_SetSaberMove(kick_move);
					int meFlags = 0;
					switch (kick_move)
					{
					case LS_KICK_B: //just pull back
					case LS_KICK_B_AIR: //just pull back
						meFlags = MEF_NO_SPIN;
						break;
					case LS_KICK_L: //spin to the left
					case LS_KICK_L_AIR: //spin to the left
						meFlags = MEF_REVERSE_SPIN;
						break;
					default:
						break;
					}
					if (d_slowmodeath->integer > 3)
					{
						G_StartMatrixEffect(pm->gent, meFlags, pm->ps->legsAnimTimer + 500);
					}
				}
			}
		}
		else
		{
			if (PM_PickAutoMultiKick(qtrue))
			{
				int me_flags = 0;
				switch (pm->ps->saberMove)
				{
				case LS_KICK_RL: //just pull back
				case LS_KICK_B: //just pull back
				case LS_KICK_B_AIR: //just pull back
					me_flags = MEF_NO_SPIN;
					break;
				case LS_KICK_L: //spin to the left
				case LS_KICK_L_AIR: //spin to the left
					me_flags = MEF_REVERSE_SPIN;
					break;
				default:
					break;
				}
				if (d_slowmodeath->integer > 3)
				{
					G_StartMatrixEffect(pm->gent, me_flags, pm->ps->legsAnimTimer + 500);
				}
				if (pm->ps->groundEntityNum == ENTITYNUM_NONE
					&& (pm->ps->saberMove == LS_KICK_S
						|| pm->ps->saberMove == LS_KICK_BF
						|| pm->ps->saberMove == LS_KICK_RL))
				{
					//in the air and doing a jump-kick, which is a ground anim, so....
					//cut z velocity...?
					pm->ps->velocity[2] = 0;
				}
				pm->cmd.upmove = 0;
			}
		}
	}
}

void PM_CheckClearSaberBlock()
{
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		//player
		if (pm->ps->saberBlocked >= BLOCKED_FRONT && pm->ps->saberBlocked <= BLOCKED_FRONT_PROJ)
		{
			//blocking a projectile
			if (pm->ps->forcePowerDebounce[FP_SABER_DEFENSE] < level.time)
			{
				//block is done or breaking out of it with an attack
				pm->ps->weaponTime = 0;
				pm->ps->saberBlocked = BLOCKED_NONE;
			}
			else if (pm->cmd.buttons & BUTTON_ATTACK && !(is_holding_block_button))
			{
				//block is done or breaking out of it with an attack
				pm->ps->weaponTime = 0;
				pm->ps->saberBlocked = BLOCKED_NONE;
			}
		}
	}
}

static qboolean PM_SaberBlocking()
{
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;

	// Now we react to a block action by the player's lightsaber.
	if (pm->ps->saberBlocked)
	{
		qboolean was_attacked_by_gun = qfalse;

		if (pm->ps->saberMove > LS_PUTAWAY && pm->ps->saberMove <= LS_A_BL2TR && pm->ps->saberBlocked !=
			BLOCKED_PARRY_BROKEN &&
			(pm->ps->saberBlocked < BLOCKED_FRONT || pm->ps->saberBlocked > BLOCKED_FRONT_PROJ))
		{
			//we parried another lightsaber while attacking, so treat it as a bounce
			pm->ps->saberBlocked = BLOCKED_ATK_BOUNCE;
		}
		else
		{
			if (pm->ps->saberBlocked >= BLOCKED_FRONT && pm->ps->saberBlocked <= BLOCKED_FRONT_PROJ)
			{
				//blocking a projectile
				if (is_holding_block_button_and_attack)
				{
					//trying to attack
					if (pm->ps->saberMove == LS_READY || PM_SaberInReflect(pm->ps->saberMove))
					{
						pm->ps->saberBlocked = BLOCKED_NONE;
						pm->ps->saberBounceMove = LS_NONE;
						pm->ps->weaponstate = WEAPON_READY;
						if (PM_SaberInReflect(pm->ps->saberMove) && pm->ps->weaponTime > 0)
						{
							pm->ps->weaponTime = 0;
						}
						return qfalse;
					}
				}
				else if (pm->cmd.buttons & BUTTON_ATTACK && !(is_holding_block_button))
				{
					//block is done or breaking out of it with an attack
					pm->ps->weaponTime = 0;
					pm->ps->saberBlocked = BLOCKED_NONE;
				}
			}
		}

		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			if (pm->ps->saberBlocked != BLOCKED_ATK_BOUNCE)
			{
				//can't attack for twice whatever your skill level's parry debounce time is
				if (pm->gent)
				{
					pm->ps->weaponTime = Jedi_ReCalcParryTime(pm->gent, EVASION_PARRY);
				}
				else
				{
					pm->ps->weaponTime = parry_debounce[pm->ps->forcePowerLevel[FP_SABER_DEFENSE]] * 2;
				}
			}
		}

		switch (pm->ps->saberBlocked)
		{
		case BLOCKED_BOUNCE_MOVE:
		{
			//act as a bounceMove and reset the saberMove instead of using a seperate value for it
			pm->ps->torsoAnimTimer = 0;
			PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberMove));
			pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			pm->ps->saberBlocked = 0;
		}
		break;
		case BLOCKED_PARRY_BROKEN:
			//whatever parry we were is in now broken, play the appropriate knocked-away anim
		{
			saberMoveName_t next_move = LS_NONE;

			if (PM_SaberInBrokenParry(pm->ps->saberMove))
			{
				//already have one...?
				next_move = static_cast<saberMoveName_t>(pm->ps->saberBounceMove);
			}
			else if (pm->ps->saberMove == LS_PARRY_UP || pm->ps->saberMove == LS_PARRY_FRONT || pm->ps->saberMove == LS_PARRY_WALK
				|| pm->ps->saberMove == LS_PARRY_WALK_DUAL || pm->ps->saberMove == LS_PARRY_WALK_STAFF)
			{
				// PM_BrokenParryForParry draws Q_irand for these: in the pmove the same on the server and in the
				// client's prediction (each drew its own, and the player's own swing changed when the server's came)
				next_move = PM_irand_timesync(0, 1) ? LS_H1_B_ : LS_H1_T_;
			}
			else
			{
				next_move = PM_BrokenParryForParry(pm->ps->saberMove);
			}
			if (next_move != LS_NONE)
			{
				PM_SetSaberMove(next_move);
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else
			{
				//Maybe in a knockaway?
			}
		}
		break;
		case BLOCKED_ATK_BOUNCE:
			if (pm->ps->saberMove >= LS_T1_BR__R
				|| PM_SaberInBounce(pm->ps->saberMove)
				|| PM_SaberInReturn(pm->ps->saberMove)
				|| PM_SaberInMassiveBounce(pm->ps->torsoAnim))
			{
				//an actual bounce?  Other bounces before this are actually transitions?
				pm->ps->saberBlocked = BLOCKED_NONE;
			}
			else if (pm->ps->userInt3 & 1 << FLAG_SLOWBOUNCE
				&& !(pm->ps->userInt3 & 1 << FLAG_OLDSLOWBOUNCE)
				|| !PM_SaberInAttack(pm->ps->saberMove) && !PM_SaberInStart(pm->ps->saberMove))
			{
				//already in the bounce, go into an attack or transition to ready.. should never get here since can't be blocked in a bounce!
				int next_move = 0;

				if (pm->cmd.buttons & BUTTON_ATTACK)
				{
					//transition to a new attack
					if (pm->ps->clientNum && !PM_ControlledByPlayer())
					{
						//NPC
						next_move = saberMoveData[pm->ps->saberMove].chain_attack;
					}
					else
					{
						//player
						int newQuad = PM_saberMoveQuadrantForMovement(&pm->cmd);
						while (newQuad == saberMoveData[pm->ps->saberMove].startQuad)
						{
							//player is still in same attack quad, don't repeat that attack because it looks bad,
							newQuad = Q_irand(Q_BR, Q_BL);
						}
						next_move = transitionMove[saberMoveData[pm->ps->saberMove].startQuad][newQuad];
					}
				}
				else
				{
					//return to ready
					if (pm->ps->clientNum && !PM_ControlledByPlayer())
					{
						//NPC
						next_move = saberMoveData[pm->ps->saberMove].chain_idle;
					}
					else
					{
						//player
						if (saberMoveData[pm->ps->saberMove].startQuad == Q_T)
						{
							next_move = Q_irand(LS_R_BL2TR, LS_R_BR2TL);
						}
						else if (saberMoveData[pm->ps->saberMove].startQuad < Q_T)
						{
							next_move = LS_R_TL2BR + static_cast<saberMoveName_t>(saberMoveData[pm->ps->
								saberMove].startQuad - Q_BR);
						}
						else
						{
							next_move = LS_R_BR2TL + static_cast<saberMoveName_t>(saberMoveData[pm->ps->
								saberMove].startQuad - Q_TL);
						}
					}
				}
				PM_SetSaberMove(static_cast<saberMoveName_t>(next_move));
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else
			{
				//start the bounce move
				saberMoveName_t bounce_move = LS_NONE;
				if (pm->ps->saberBounceMove != LS_NONE)
				{
					bounce_move = static_cast<saberMoveName_t>(pm->ps->saberBounceMove);
				}
				else
				{
					bounce_move = PM_SaberBounceForAttack(pm->ps->saberMove);
				}
				PM_SetSaberMove(bounce_move);
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			break;
		case BLOCKED_UPPER_RIGHT:
			if (pm->ps->saberBounceMove != LS_NONE)
			{
				PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberBounceMove));
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_BLOCK_BACK_HAND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->torsoAnimTimer += Q_irand(200, 1000);
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else
			{
				PM_SetSaberMove(LS_PARRY_UR);
			}
			break;
		case BLOCKED_UPPER_RIGHT_PROJ:
			if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU
				|| pm->ps->saber[0].type == SABER_SINGLE_ANAKIN
				|| pm->ps->saber[0].type == SABER_SINGLE_REY
				|| pm->ps->saber[0].type == SABER_SINGLE_PALP && pm->ps->userInt3 & 1 << FLAG_BLOCKDRAINED)
			{
				PM_SetSaberMove(LS_K1_TR);
			}
			else
			{
				PM_SetSaberMove(LS_REFLECT_UR);
			}
			was_attacked_by_gun = qtrue;
			break;
		case BLOCKED_UPPER_LEFT:
			if (pm->ps->saberBounceMove != LS_NONE)
			{
				PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberBounceMove));
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_BLOCK_BACK_HAND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->torsoAnimTimer += Q_irand(200, 1000);
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else
			{
				PM_SetSaberMove(LS_PARRY_UL);
			}
			break;
		case BLOCKED_UPPER_LEFT_PROJ:
			if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU
				|| pm->ps->saber[0].type == SABER_SINGLE_ANAKIN
				|| pm->ps->saber[0].type == SABER_SINGLE_REY
				|| pm->ps->saber[0].type == SABER_SINGLE_PALP && pm->ps->userInt3 & 1 << FLAG_BLOCKDRAINED)
			{
				PM_SetSaberMove(LS_K1_TL);
			}
			else
			{
				PM_SetSaberMove(LS_REFLECT_UL);
			}
			was_attacked_by_gun = qtrue;
			break;
		case BLOCKED_LOWER_RIGHT:
			if (pm->ps->saberBounceMove != LS_NONE)
			{
				PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberBounceMove));
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else
			{
				PM_SetSaberMove(LS_PARRY_LR);
			}
			break;
		case BLOCKED_LOWER_RIGHT_PROJ:
			PM_SetSaberMove(LS_REFLECT_LR);
			was_attacked_by_gun = qtrue;
			break;
		case BLOCKED_LOWER_LEFT:
			if (pm->ps->saberBounceMove != LS_NONE)
			{
				PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberBounceMove));
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else
			{
				PM_SetSaberMove(LS_PARRY_LL);
			}
			break;
		case BLOCKED_LOWER_LEFT_PROJ:
			PM_SetSaberMove(LS_REFLECT_LL);
			was_attacked_by_gun = qtrue;
			break;
		case BLOCKED_TOP:
			if (pm->ps->saberBounceMove != LS_NONE)
			{
				PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberBounceMove));
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_BLOCK_BACK_HAND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->torsoAnimTimer += Q_irand(200, 1000);
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else
			{
				PM_SetSaberMove(LS_PARRY_UP);
			}
			break;
		case BLOCKED_TOP_PROJ:
			PM_SetSaberMove(LS_REFLECT_UP);
			was_attacked_by_gun = qtrue;
			break;
		case BLOCKED_FRONT:
			if (pm->ps->saberBounceMove != LS_NONE)
			{
				PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberBounceMove));
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_BLOCK_BACK_HAND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->torsoAnimTimer += Q_irand(200, 1000);
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU
				|| pm->ps->saber[0].type == SABER_SINGLE_ANAKIN
				|| pm->ps->saber[0].type == SABER_SINGLE_REY
				|| pm->ps->saber[0].type == SABER_SINGLE_PALP && pm->ps->userInt3 & 1 << FLAG_BLOCKDRAINED)
			{
				PM_SetSaberMove(LS_REFLECT_ATTACK_FRONT);
			}
			else
			{
				if (pm->ps->saberAnimLevel == SS_DUAL)
				{
					PM_SetSaberMove(LS_PARRY_UP);
				}
				else if (pm->ps->saberAnimLevel == SS_STAFF)
				{
					PM_SetSaberMove(LS_PARRY_UP);
				}
				else
				{
					PM_SetSaberMove(LS_PARRY_FRONT);
				}
			}
			break;
		case BLOCKED_FRONT_PROJ:
			if (pm->ps->saberBounceMove != LS_NONE)
			{
				PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberBounceMove));
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_BLOCK_BACK_HAND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->torsoAnimTimer += Q_irand(200, 1000);
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU
				|| pm->ps->saber[0].type == SABER_SINGLE_ANAKIN
				|| pm->ps->saber[0].type == SABER_SINGLE_REY
				|| pm->ps->saber[0].type == SABER_SINGLE_PALP)
			{
				PM_SetSaberMove(LS_REFLECT_ATTACK_FRONT);
			}
			else
			{
				PM_SetSaberMove(LS_REFLECT_FRONT);
			}
			was_attacked_by_gun = qtrue;
			break;
		case BLOCKED_BLOCKATTACK_LEFT:
			PM_SetSaberMove(LS_REFLECT_ATTACK_LEFT);
			break;
		case BLOCKED_BLOCKATTACK_RIGHT:
			PM_SetSaberMove(LS_REFLECT_ATTACK_RIGHT);
			break;
		case BLOCKED_BLOCKATTACK_FRONT:
			PM_SetSaberMove(LS_REFLECT_ATTACK_FRONT);
			break;
		case BLOCKED_BACK:
			if (pm->ps->saberAnimLevel == SS_DUAL)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_P6_S1_B_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (pm->ps->saberAnimLevel == SS_STAFF)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_P7_S1_B_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_P1_S1_B_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			break;
		default:
			pm->ps->saberBlocked = BLOCKED_NONE;
			break;
		}
		if (InSaberDelayAnimation(pm->ps->torsoAnim) && pm->cmd.buttons & BUTTON_ATTACK && was_attacked_by_gun)
		{
			pm->ps->weaponTime += 700;
			pm->ps->torsoAnimTimer += 1500;
			if (pm->ps->saberBlocked >= BLOCKED_UPPER_RIGHT && pm->ps->saberBlocked < BLOCKED_UPPER_RIGHT_PROJ)
			{
				//hold the parry for a bit
				if (pm->ps->torsoAnimTimer < pm->ps->weaponTime)
				{
					pm->ps->torsoAnimTimer = pm->ps->weaponTime;
				}
			}
		}

		//clear block
		pm->ps->saberBlocked = 0;

		// Charging is like a lead-up before attacking again.  This is an appropriate use, or we can create a new weaponstate for blocking
		pm->ps->saberBounceMove = LS_NONE;
		pm->ps->weaponstate = WEAPON_READY;

		// Done with block, so stop these active weapon branches.
		return qtrue;
	}
	return qfalse;
}

static qboolean PM_NPCCheckAttackRoll()
{
	if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() //NPC
		&& pm->gent
		&& pm->gent->NPC
		&& (pm->gent->NPC->rank > RANK_CREWMAN && !Q_irand(0, 3 - g_spskill->integer))
		&& pm->gent->enemy
		&& fabs(pm->gent->enemy->currentOrigin[2] - pm->ps->origin[2]) < 32
		&& DistanceHorizontalSquared(pm->gent->enemy->currentOrigin, pm->ps->origin) < 128.0f * 128.0f
		&& InFOV(pm->gent->enemy->currentOrigin, pm->ps->origin, pm->ps->viewangles, 30, 90))
	{
		//stab!
		return qtrue;
	}
	return qfalse;
}

int PM_ReturnforQuad(const int quad)
{
	switch (quad)
	{
	case Q_BR:
		return LS_R_TL2BR;
	case Q_R:
		return LS_R_L2R;
	case Q_TR:
		return LS_R_BL2TR;
	case Q_T:
	{
		if (!Q_irand(0, 1))
		{
			return LS_R_BL2TR;
		}
		return LS_R_BR2TL;
	}
	case Q_TL:
		return LS_R_BR2TL;
	case Q_L:
		return LS_R_R2L;
	case Q_BL:
		return LS_R_TR2BL;
	case Q_B:
		return LS_R_T2B;
	default:
		return LS_READY;
	}
}

int blockedfor_quad(const int quad)
{
	//returns the saberBlocked direction for given quad.
	switch (quad)
	{
	case Q_BR:
		return BLOCKED_LOWER_RIGHT;
	case Q_R:
		return BLOCKED_UPPER_RIGHT;
	case Q_TR:
		return BLOCKED_UPPER_RIGHT;
	case Q_T:
		return BLOCKED_TOP;
	case Q_TL:
		return BLOCKED_UPPER_LEFT;
	case Q_L:
		return BLOCKED_UPPER_LEFT;
	case Q_BL:
		return BLOCKED_LOWER_LEFT;
	case Q_B:
		return BLOCKED_LOWER_LEFT;
	default:
		return BLOCKED_FRONT;
	}
}

int invert_quad(const int quad)
{
	//Returns the reflection quad for the given quad.
	//This is used for setting a player's block direction based on his attacker's move's start/end quad.
	switch (quad)
	{
	case Q_B:
		return Q_B;
	case Q_BR:
		return Q_BL;
	case Q_R:
		return Q_L;
	case Q_TR:
		return Q_TL;
	case Q_T:
		return Q_T;
	case Q_TL:
		return Q_TR;
	case Q_L:
		return Q_R;
	case Q_BL:
		return Q_BR;
	default:
		return quad;
	}
}

int PM_irand_timesync(const int val1, const int val2)
{
	int i = val1 - 1 + Q_random(&pm->cmd.serverTime) * (val2 - val1) + 1;
	if (i < val1)
	{
		i = val1;
	}
	if (i > val2)
	{
		i = val2;
	}

	return i;
}

extern qboolean WP_SaberAIFeintWanted(gentity_t* npc);

static saberMoveName_t PM_DoFake(const int curmove)
{
	int new_quad = -1;

	if (pm->ps->userInt3 & 1 << FLAG_ATTACKFAKE)
	{
		//already attack faking, can't do another one until this one is over.
		return LS_NONE;
	}

	if (pm->cmd.rightmove > 0)
	{
		//moving right
		if (pm->cmd.forwardmove > 0)
		{
			//forward right = TL2BR slash
			new_quad = Q_TL;
		}
		else if (pm->cmd.forwardmove < 0)
		{
			//backward right = BL2TR uppercut
			new_quad = Q_BL;
		}
		else
		{
			//just right is a left slice
			new_quad = Q_L;
		}
	}
	else if (pm->cmd.rightmove < 0)
	{
		//moving left
		if (pm->cmd.forwardmove > 0)
		{
			//forward left = TR2BL slash
			new_quad = Q_TR;
		}
		else if (pm->cmd.forwardmove < 0)
		{
			//backward left = BR2TL uppercut
			new_quad = Q_BR;
		}
		else
		{
			//just left is a right slice
			new_quad = Q_R;
		}
	}
	else
	{
		//not moving left or right
		if (pm->cmd.forwardmove > 0)
		{
			//forward= T2B slash
			new_quad = Q_T;
		}
		else if (pm->cmd.forwardmove < 0)
		{
			//backward= T2B slash	//or B2T uppercut?
			new_quad = Q_T;
		}
		else
		{
			//Not moving at all
		}
	}

	if (new_quad == -1)
	{
		//assume that we're trying to fake in our current direction so we'll automatically fake
		//in the completely opposite direction.  This allows the player to do a fake while standing still.
		new_quad = saberMoveData[curmove].endQuad;
	}

	if (new_quad == saberMoveData[curmove].endQuad)
	{
		//player is attempting to do a fake move to the same quadrant
		//as such, fake to the completely opposite quad
		new_quad += 4;
		if (new_quad > Q_B)
		{
			//rotated past Q_B, shift back to get the proper quadrant
			new_quad -= Q_NUM_QUADS;
		}
	}

	if (new_quad == Q_B)
	{
		//attacks can't be launched from this quad, just randomly fake to the bottom left/right
		if (PM_irand_timesync(0, 9) <= 4)
		{
			new_quad = Q_BL;
		}
		else
		{
			new_quad = Q_BR;
		}
	}

	//add faking flag
	pm->ps->userInt3 |= 1 << FLAG_ATTACKFAKE;
	return transitionMove[saberMoveData[curmove].endQuad][new_quad];
}

saberMoveName_t PM_DoAI_Fake(const int curmove)
{
	int new_quad = -1;

	if (in_camera)
	{
		return LS_NONE;
	}

	if (pm->ps->userInt3 & 1 << FLAG_ATTACKFAKE)
	{
		//already attack faking, can't do another one until this one is over.
		return LS_NONE;
	}

	if (pm->cmd.rightmove > 0)
	{
		//moving right
		if (pm->cmd.forwardmove > 0)
		{
			//forward right = TL2BR slash
			new_quad = Q_TL;
		}
		else if (pm->cmd.forwardmove < 0)
		{
			//backward right = BL2TR uppercut
			new_quad = Q_BL;
		}
		else
		{
			//just right is a left slice
			new_quad = Q_L;
		}
	}
	else if (pm->cmd.rightmove < 0)
	{
		//moving left
		if (pm->cmd.forwardmove > 0)
		{
			//forward left = TR2BL slash
			new_quad = Q_TR;
		}
		else if (pm->cmd.forwardmove < 0)
		{
			//backward left = BR2TL uppercut
			new_quad = Q_BR;
		}
		else
		{
			//just left is a right slice
			new_quad = Q_R;
		}
	}
	else
	{
		//not moving left or right
		if (pm->cmd.forwardmove > 0)
		{
			//forward= T2B slash
			new_quad = Q_T;
		}
		else if (pm->cmd.forwardmove < 0)
		{
			//backward= T2B slash	//or B2T uppercut?
			new_quad = Q_T;
		}
		else
		{
			//Not moving at all
		}
	}

	if (new_quad == -1)
	{
		//assume that we're trying to fake in our current direction so we'll automatically fake
		//in the completely opposite direction.  This allows the player to do a fake while standing still.
		new_quad = saberMoveData[curmove].endQuad;
	}

	if (new_quad == saberMoveData[curmove].endQuad)
	{
		//player is attempting to do a fake move to the same quadrant
		//as such, fake to the completely opposite quad
		new_quad += 4;
		if (new_quad > Q_B)
		{
			//rotated past Q_B, shift back to get the proper quadrant
			new_quad -= Q_NUM_QUADS;
		}
	}

	if (new_quad == Q_B)
	{
		//attacks can't be launched from this quad, just randomly fake to the bottom left/right
		if (PM_irand_timesync(0, 9) <= 4)
		{
			new_quad = Q_BL;
		}
		else
		{
			new_quad = Q_BR;
		}
	}

	//add faking flag
	pm->ps->userInt3 |= 1 << FLAG_ATTACKFAKE;
	return transitionMove[saberMoveData[curmove].endQuad][new_quad];
}

/*
=================
Kata Animationstyles
=================
*/
static qboolean PM_EnemyCloseEnoughForNormalKata(void)
{
	gentity_t* self = pm->gent;

	if (!self || !self->client)
	{
		return qfalse;
	}

	vec3_t start = {};
	VectorCopy(self->currentOrigin, start);
	start[2] += 24.0f; // NPC eye height

	// 300 units = close range
	const float range = 150.0f;

	// widen arc: trace forward, 45° left, 45° right
	const float arcDegrees = 45.0f;

	// angles to test
	float baseAngles[3] = {};
	VectorCopy(self->client->ps.viewangles, baseAngles);

	float testAngles[3] = {};

	// three directions: center, left, right
	const int numTests = 3;
	float yawOffsets[numTests] = { 0.0f, -arcDegrees, arcDegrees };

	for (int i = 0; i < numTests; i++)
	{
		VectorCopy(baseAngles, testAngles);
		testAngles[YAW] += yawOffsets[i];

		vec3_t forward = {}, end = {};
		AngleVectors(testAngles, forward, NULL, NULL);
		VectorMA(start, range, forward, end);

		trace_t tr;

		gi.trace(
			&tr,
			start,
			vec3_origin,
			vec3_origin,
			end,
			self->s.number,
			MASK_SHOT,
			static_cast<EG2_Collision>(0),
			0
		);

		if (tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_MAX_NORMAL)
		{
			continue;
		}

		gentity_t* hit = &g_entities[tr.entityNum];

		if (!hit || !hit->client)
		{
			continue;
		}

		if (hit->health <= 0)
		{
			continue;
		}

		// must be enemy
		if (hit->client->playerTeam == self->client->playerTeam)
		{
			continue;
		}

		// enemy detected in widened arc
		return qtrue;
	}

	return qfalse;
}

static qboolean PM_SaberSmashOnCooldown(const playerState_t* ps)
{
	if (!ps)
	{
		return qfalse;
	}

	if (ps->Smash_Count > 0 && (level.time - ps->SaberSmashLastStartTime) < SABER_SMASH_COOLDOWN_MS)
	{
		return qtrue;
	}
	return qfalse;
}

// Kata or smashdown (NPCs): the kata only hits an enemy close by; the smashdown reaches further. Distances between
// the two origins, horizontally (tune here).
#define PM_KATA_REACH		100.0f	// a kata reaches an enemy this close
#define PM_SMASHDOWN_REACH	240.0f	// a smashdown reaches an enemy this close

// The NPC's enemy: horizontal distance, height difference and how much in front (dot); qfalse = no enemy to measure
static qboolean PM_KataEnemyDistance(float* dist, float* dz, float* dot)
{
	const gentity_t* self = pm->gent;
	if (!self || !self->client || !self->enemy)
	{
		return qfalse;
	}
	const gentity_t* enemy = self->enemy;
	if (!enemy->inuse || !enemy->client || enemy->health <= 0)
	{
		return qfalse;
	}
	vec3_t diff = {}, fwd = {};
	const vec3_t yaw_angles = { 0.0f, pm->ps->viewangles[YAW], 0.0f };
	VectorSubtract(enemy->currentOrigin, pm->ps->origin, diff);
	*dz = diff[2];
	diff[2] = 0.0f;
	*dist = VectorNormalize(diff);
	AngleVectors(yaw_angles, fwd, nullptr, nullptr);
	*dot = DotProduct(fwd, diff);
	return qtrue;
}

// Smart smashdown (DH 2026-11-10). The smashdown is a ground slam: every enemy within 300 units of it is thrown and
// knocked down, those within 150 also take damage (G_PlayerSaberSmash). An NPC / bot that wants a kata now does the
// smashdown when that pays off (PM_SmashdownWorthIt). It used to need the enemy 100 - 240 units away, but NPCs only
// start a kata while swinging at a close enemy, and it needed 99% force, so it never happened.
#define PM_SMASHDOWN_CROWD_RANGE	200.0f	// enemies this close count as "surrounded"
#define PM_SMASHDOWN_TURTLE_MS		1500	// an enemy holding block this long is turtling

// Living enemies of the NPC within range (horizontally, roughly level): its enemy, anyone on its enemy team and
// anyone after it
static int PM_SmashdownEnemiesNear(const float range)
{
	const gentity_t* self = pm->gent;
	gentity_t* ents[128] = {};
	vec3_t mins = {}, maxs = {};
	for (int i = 0; i < 3; i++)
	{
		mins[i] = pm->ps->origin[i] - range;
		maxs[i] = pm->ps->origin[i] + range;
	}
	const int num = gi.EntitiesInBox(mins, maxs, ents, 128);
	int count = 0;
	for (int i = 0; i < num; i++)
	{
		const gentity_t* ent = ents[i];
		if (!ent || ent == self || !ent->inuse || !ent->client || ent->health <= 0)
		{
			continue;
		}
		if (ent != self->enemy && ent->enemy != self && ent->client->playerTeam != self->client->enemyTeam)
		{
			continue;
		}
		vec3_t diff = {};
		VectorSubtract(ent->currentOrigin, pm->ps->origin, diff);
		if (fabs(diff[2]) > 72.0f)
		{
			continue;
		}
		diff[2] = 0.0f;
		if (VectorLength(diff) <= range)
		{
			count++;
		}
	}
	return count;
}

// Smashdown or kata? The smashdown when it pays off:
// - 2 or more enemies close by (surrounded),
// - the enemy turtles (holds block 1.5 s or more) or is worn out (30 block points or less, or fatigue at the flash
//   level), so the slam knocks him over,
// - the kata can't reach the enemy but the smashdown can (100 - 240 units, in front),
// never when the enemy is already knocked down or on another level. No enemy known: the old check (no enemy in the
// kata's arc).
static qboolean PM_SmashdownWorthIt(void)
{
	float dist = 0.0f, dz = 0.0f, dot = 0.0f;
	if (!PM_KataEnemyDistance(&dist, &dz, &dot))
	{
		return PM_EnemyCloseEnoughForNormalKata() ? qfalse : qtrue;
	}
	const playerState_t* eps = &pm->gent->enemy->client->ps;
	if (PM_InKnockDown(eps) || dist > PM_SMASHDOWN_REACH || fabs(dz) > 72.0f)
	{
		return qfalse;
	}
	if (PM_SmashdownEnemiesNear(PM_SMASHDOWN_CROWD_RANGE) >= 2)
	{
		return qtrue;
	}
	const qboolean turtling = eps->ManualblockStartTime > 0
		&& level.time - eps->ManualblockStartTime >= PM_SMASHDOWN_TURTLE_MS ? qtrue : qfalse;
	const qboolean worn_out = eps->blockPoints <= BLOCKPOINTS_THIRTY
		|| eps->saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH ? qtrue : qfalse;
	if (turtling || worn_out)
	{
		return qtrue;
	}
	return dist > PM_KATA_REACH && dot >= 0.7f ? qtrue : qfalse;
}

static qboolean PM_CanDoSmashdown(const pmove_t* pm)
{
	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	// Difficulty chance
	int roll = Q_irand(0, 99);
	int chanceThreshold = 0;

	switch (pm->ps->saberAnimLevel)
	{// chance based on saber style NPC is using.
	case SS_DUAL:
	case SS_STAFF:
		chanceThreshold = 75;
		break;
	case SS_FAST:
	case SS_TAVION:
	case SS_STRONG:
	case SS_DESANN:
	case SS_BLASTER: // SS_BLASTER (2026-10-14)
	case SS_MEDIUM:
		chanceThreshold = 95;
		break;
	case SS_NONE:
	default:
		chanceThreshold = 50;
		break;
	}

	const qboolean Chance = (roll < chanceThreshold) ? qtrue : qfalse;

	// Force requirements
	// (Jace 2026-12-17: players need no Force Push level any more - a full Force pool, the Use key with the special attack)
	const int NPCMustHaveForceSaberOffense = pm->ps->forcePowerLevel[FP_SABER_OFFENSE];
	const int forceCurrent = pm->ps->forcePower;
	const int forceMax = pm->ps->forcePowerMax;

	const qboolean hasEnoughForce = (forceCurrent >= (int)(forceMax * 0.99f)) ? qtrue : qfalse;
	// NPCs / bots: half their force (the kata cost is checked in PM_CanDoKata); was 99%, which they hardly ever had
	const qboolean npcHasEnoughForce = (forceCurrent >= forceMax / 2) ? qtrue : qfalse;
	const qboolean smashReady = (PM_SaberSmashOnCooldown(pm->ps) == qfalse) ? qtrue : qfalse;
	const qboolean ButtonUse = (pm->cmd.buttons & BUTTON_USE) ? qtrue : qfalse;

	if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		// Final combined rule
		if (smashReady == qtrue &&                 // Not on cooldown
			NPCMustHaveForceSaberOffense >= FORCE_LEVEL_1 &&  // Must have Force saber offense level 1
			npcHasEnoughForce == qtrue &&             // Must have enough Force
			Chance == qtrue &&                     // style chance (was worked out but never used)
			PM_SmashdownWorthIt() == qtrue)        // it pays off (PM_SmashdownWorthIt)
		{
			return qtrue;
		}
	}
	else
	{
		// Final combined rule
		if (smashReady == qtrue &&                 // Not on cooldown
			hasEnoughForce == qtrue &&             // Must have enough Force power
			ButtonUse == qtrue)
		{
			return qtrue;
		}
	}

	return qfalse;
}

static void PM_KataAnimationStyle(void)
{
	// Safety
	if (pm == nullptr ||
		pm->ps == nullptr ||
		pm->gent == nullptr ||
		pm->gent->client == nullptr)
	{
		return;
	}

	// 2026-11-10: removed six unused locals here (one ran a 3-way trace on every kata)

	saberMoveName_t overrideMove = LS_INVALID;

	//see if we have an overridden (or cancelled) kata move
	if (pm->ps->saber[0].kataMove != LS_INVALID)
	{
		if (pm->ps->saber[0].kataMove != LS_NONE)
		{
			overrideMove = static_cast<saberMoveName_t>(pm->ps->saber[0].kataMove);
		}
	}
	if (overrideMove == LS_INVALID)
	{//not overridden by first saber, check second
		if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].kataMove != LS_INVALID)
			{
				if (pm->ps->saber[1].kataMove != LS_NONE)
				{
					overrideMove = static_cast<saberMoveName_t>(pm->ps->saber[1].kataMove);
				}
			}
		}
	}
	//no overrides, cancelled?
	if (overrideMove == LS_INVALID)
	{
		if (pm->ps->saber[0].kataMove == LS_NONE)
		{
			overrideMove = LS_NONE;
		}
		else if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].kataMove == LS_NONE)
			{
				overrideMove = LS_NONE;
			}
		}
	}

	if (overrideMove == LS_INVALID)
	{
		switch (pm->ps->saberAnimLevel)
		{
		case SS_BLASTER:
		case SS_FAST:
		{
			if (pm->ps->dualSabers && pm->ps->saber[1].Active())
			{
				PM_SetSaberMove(LS_DUAL_SPIN_PROTECT);
			}
			else
			{
				if (PM_CanDoSmashdown(pm) == qtrue)
				{
					// 2026-11-10 (audit): "if (pm->ps->saberAnimLevel == SS_BLASTER)" had the same code in both branches; kept one
					PM_SetSaberMove(LS_SMASHDOWN_SINGLE);
				}
				else if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
				{
					PM_SetSaberMove(LS_YODA_SPECIAL);
				}
				else
				{
					PM_SetSaberMove(LS_A1_SPECIAL);
				}
			}
		}
		break;

		case SS_MEDIUM:
		{
			if (PM_CanDoSmashdown(pm) == qtrue)
			{
				PM_SetSaberMove(LS_SMASHDOWN_SINGLE);
			}
			else
			{
				PM_SetSaberMove(LS_A2_SPECIAL);
			}
		}
		break;

		case SS_STRONG:
		{
			if (PM_CanDoSmashdown(pm) == qtrue)
			{
				PM_SetSaberMove(LS_SMASHDOWN_SINGLE);
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_PALP)
			{
				PM_SetSaberMove(LS_A_JUMP_PALP_);
			}
			else
			{
				PM_SetSaberMove(LS_A3_SPECIAL);
			}
		}
		break;

		case SS_DESANN:
		{
			if (PM_CanDoSmashdown(pm) == qtrue)
			{
				PM_SetSaberMove(LS_SMASHDOWN_SINGLE);
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_PALP)
			{
				PM_SetSaberMove(LS_A_JUMP_PALP_);
			}
			else
			{
				PM_SetSaberMove(LS_A5_SPECIAL);
			}
		}
		break;

		case SS_TAVION:
		{
			if (PM_CanDoSmashdown(pm) == qtrue)
			{
				PM_SetSaberMove(LS_SMASHDOWN_SINGLE);
			}
			else if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
			{
				PM_SetSaberMove(LS_YODA_SPECIAL);
			}
			else
			{
				PM_SetSaberMove(LS_A4_SPECIAL);
			}
		}
		break;

		case SS_DUAL:
		{
			if (PM_CanDoSmashdown(pm) == qtrue)
			{
				PM_SetSaberMove(LS_SMASHDOWN_DUAL);
			}
			else if (pm->ps->saber[0].type == SABER_DUAL_GRIE ||
				pm->ps->saber[0].type == SABER_DUAL_GRIE4)
			{
				PM_SetSaberMove(LS_DUAL_SPIN_PROTECT_GRIE);
			}
			else if (pm->ps->saber[0].type == SABER_DAGGER ||
				pm->ps->saber[0].type == SABER_SINGLE_BACKHAND ||
				pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)
			{
				PM_SetSaberMove(LS_STAFF_SOULCAL);
			}
			else
			{
				PM_SetSaberMove(LS_DUAL_SPIN_PROTECT);
			}
		}
		break;
		case SS_STAFF:
		{
			if (PM_CanDoSmashdown(pm) == qtrue)
			{
				PM_SetSaberMove(LS_SMASHDOWN_STAFF);
			}
			else
			{
				PM_SetSaberMove(LS_STAFF_SOULCAL);
			}
		}
		break;
		default:;
			break;
		}
		pm->ps->weaponstate = WEAPON_FIRING;

		if (pm->ps)
		{
			if (PM_SaberInSmashdown(static_cast<saberMoveName_t>(pm->ps->saberMove)))
			{
				G_DrainPowerForSpecialMove(pm->gent, FP_PUSH, SABER_KATA_ATTACK_POWER, qtrue);
			}
			else
			{
				G_DrainPowerForSpecialMove(pm->gent, FP_PUSH, SABER_ALT_ATTACK_POWER, qfalse);
			}
		}
	}
	else if (overrideMove != LS_NONE)
	{
		PM_SetSaberMove(overrideMove);
		pm->ps->weaponstate = WEAPON_FIRING;

		if (pm->ps)
		{
			if (PM_SaberInSmashdown(static_cast<saberMoveName_t>(pm->ps->saberMove)))
			{
				G_DrainPowerForSpecialMove(pm->gent, FP_PUSH, SABER_KATA_ATTACK_POWER, qtrue);
			}
			else
			{
				G_DrainPowerForSpecialMove(pm->gent, FP_PUSH, SABER_ALT_ATTACK_POWER, qfalse);
			}
		}
	}
	if (overrideMove != LS_NONE)
	{
		//not cancelled
		return;
	}
}

/*
=================
PM_WeaponLightsaber

Consults a chart to choose what to do with the lightsaber.
=================
*/

static void PM_WeaponLightsaber(void)
{
	// ----------------------------------------------------------------------
	// Local state and precomputed flags
	// ----------------------------------------------------------------------
	qboolean delayed_fire = qfalse;
	qboolean anim_level_overridden = qfalse;
	int      anim = -1;
	int      newmove = LS_NONE;

	const qboolean is_holding_block_button = (pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = (pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (is_holding_block_button)) ? qtrue : qfalse;

	// Defensive: ensure pm and pm->ps exist before any dereference.
	if (!pm || !pm->ps)
	{
		return;
	}

	// Defensive: ensure gent exists before any gent-based logic.
	if (!pm->gent)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Special NPC classes that use their own saber logic
	// ----------------------------------------------------------------------
	if (pm->gent
		&& pm->gent->client
		&& (pm->gent->client->NPC_class == CLASS_SABER_DROID || pm->gent->client->NPC_class == CLASS_SBD))
	{
		//Saber droid does it's own attack logic
		PM_SaberDroidWeapon();
		return;
	}

	// ----------------------------------------------------------------------
	// Don't allow attack until all buttons are up after respawn.
	// ----------------------------------------------------------------------
	if (pm->ps->pm_flags & PMF_RESPAWNED)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Camera / preblock interruption logic
	// ----------------------------------------------------------------------
	if (!in_camera)
	{
		// Preblocks can be interrupted by attack input.
		if (PM_SaberInParry(pm->ps->saberMove) &&
			(pm->ps->userInt3 & (1 << FLAG_PREBLOCK)) &&
			((pm->cmd.buttons & BUTTON_ALT_ATTACK) || (pm->cmd.buttons & BUTTON_ATTACK)))
		{
			// Interrupting a preblock.
			pm->ps->weaponTime = 0;
			pm->ps->torsoAnimTimer = 0;
		}

		// NPCs: always return to ready when attack is released and not in special states.
		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			if (!(pm->cmd.buttons & BUTTON_ATTACK) &&
				!PM_SaberInSpecial(pm->ps->saberMove) &&
				!PM_SaberInStart(pm->ps->saberMove) &&
				!PM_SaberInTransition(pm->ps->saberMove) &&
				!PM_SaberInAttack(pm->ps->saberMove) &&
				pm->ps->saberMove > LS_PUTAWAY)
			{
				// Always return to ready when attack is released...
				PM_SetSaberMove(LS_READY);
				return;
			}
		}
	}

	// ----------------------------------------------------------------------
	// Dead player: stop saber sounds and exit.
	// ----------------------------------------------------------------------
	if (pm->ps->stats[STAT_HEALTH] <= 0)
	{
		if (pm->gent)
		{
			pm->gent->s.loopSound = 0;
		}
		return;
	}

	// ----------------------------------------------------------------------
	// WeaponTime handling and special pull attack while busy.
	// ----------------------------------------------------------------------
	if (pm->ps->weaponTime > 0)
	{
		const saberMoveName_t pullmove = PM_CheckPullAttack();
		if (pullmove != LS_NONE)
		{
			pm->ps->weaponTime = 0;
			pm->ps->torsoAnimTimer = 0;
			pm->ps->legsAnimTimer = 0;

			pm->ps->weaponstate = WEAPON_READY;
			PM_SetSaberMove(pullmove);
			return;
		}

		pm->ps->weaponTime -= pml.msec;

		if (is_holding_block_button)
		{ // keep him in the blocking pose until he can attack again
			PM_SetAnim(pm, SETANIM_FLAG_NORMAL, saberMoveData[pm->ps->saberMove].animToUse, saberMoveData[pm->ps->saberMove].animSetFlags | SETANIM_FLAG_HOLD);
			return;
		}
	}
	else
	{
		// Allow kicks when weaponTime is clear.
		if ((pm->cmd.buttons & BUTTON_KICK) &&
			(pm->ps->communicatingflags & (1 << CF_KICKING)) &&
			pm->gent->client &&
			pm->gent->client->NPC_class != CLASS_DROIDEKA)
		{
			pm->ps->weaponTime = 0;
			PM_MeleeMoveForConditions();
			return;
		}

		pm->ps->weaponstate = WEAPON_READY;
	}

	// ----------------------------------------------------------------------
	// Saber style overrides based on weapons and saber configuration.
	// ----------------------------------------------------------------------
	if ((pm->ps->stats[STAT_WEAPONS] & (1 << WP_SCEPTER)) &&
		!pm->ps->dualSabers &&
		pm->gent &&
		pm->gent->weaponModel[1])
	{
		// Holding scepter in left hand, use dual style.
		pm->ps->saberAnimLevel = SS_DUAL;
		anim_level_overridden = qtrue;
	}
	else if (pm->ps->saber[0].singleBladeStyle != SS_NONE &&
		!pm->ps->dualSabers &&
		pm->ps->saber[0].blade[0].active &&
		!pm->ps->saber[0].blade[1].active)
	{
		// Single-blade staff: force specified single-blade style.
		pm->ps->saberAnimLevel = pm->ps->saber[0].singleBladeStyle;
		anim_level_overridden = qtrue;
	}
	else if (pm->gent
		&& (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) // bug fix 2026-11-10: cg.saberAnimLevelPending is the player's style; for NPCs it skipped the checks below, so a dual / staff NPC kept a single-saber style (e.g. fast) whenever the player used dual or staff
		&& cg.saberAnimLevelPending != pm->ps->saberAnimLevel
		&& WP_SaberStyleValidForSaber(pm->gent, cg.saberAnimLevelPending))
	{
		// Pending style is valid; do not treat as override.
		anim_level_overridden = qfalse;
	}
	else if (pm->gent
		&& (WP_SaberStyleValidForSaber(pm->gent, pm->ps->saberAnimLevel)
			|| WP_UseFirstValidSaberStyle(pm->gent, &pm->ps->saberAnimLevel)))
	{
		// Current style invalid; switched to a valid one.
		anim_level_overridden = qtrue;
	}
	else if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].Active())
		{
			//if second saber is on, must use dual style
			pm->ps->saberAnimLevel = SS_DUAL;
			anim_level_overridden = qtrue;
		}
		else if (pm->ps->saber[0].Active())
		{
			//with only one saber on, use fast style
			pm->ps->saberAnimLevel = SS_FAST;
			anim_level_overridden = qtrue;
		}
	}

	// ----------------------------------------------------------------------
	// Pending style changes from cgame (player-controlled only).
	// ----------------------------------------------------------------------
	if (!anim_level_overridden)
	{
		if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
			cg.saberAnimLevelPending > SS_NONE &&
			cg.saberAnimLevelPending != pm->ps->saberAnimLevel)
		{
			if (!PM_SaberInStart(pm->ps->saberMove) &&
				!PM_SaberInTransition(pm->ps->saberMove) &&
				!PM_SaberInAttack(pm->ps->saberMove))
			{
				//don't allow changes when in the middle of an attack set...(or delay the change until it's done)
				pm->ps->saberAnimLevel = cg.saberAnimLevelPending;
			}
		}
	}
	else if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		// Inform cgame of overridden saberAnimLevel.
		cg.saberAnimLevelPending = pm->ps->saberAnimLevel;
	}

	// ----------------------------------------------------------------------
	// Knockdown / roll logic and roll-stab.
	// ----------------------------------------------------------------------
	if (PM_InKnockDown(pm->ps) || PM_InRoll(pm->ps))
	{
		if ((pm->ps->legsAnim == BOTH_ROLL_F ||
			pm->ps->legsAnim == BOTH_ROLL_F1 ||
			pm->ps->legsAnim == BOTH_ROLL_F2) &&
			pm->ps->legsAnimTimer <= 250)
		{
			if ((pm->cmd.buttons & BUTTON_ATTACK) || PM_NPCCheckAttackRoll())
			{
				if (PM_CanDoRollStab())
				{
					//okay to do roll-stab
					PM_SetSaberMove(LS_ROLL_STAB);
					WP_ForcePowerDrain(pm->gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
				}
			}
		}
		return;
	}

	// ----------------------------------------------------------------------
	// Saber lock: clear move and exit.
	// ----------------------------------------------------------------------
	if (PM_SaberLocked())
	{
		pm->ps->saberMove = LS_NONE;
		return;
	}

	// ----------------------------------------------------------------------
	// Long jump / upside-down hold restrictions.
	// ----------------------------------------------------------------------
	if (pm->ps->torsoAnim == BOTH_FORCELONGLEAP_LAND ||
		pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_LAND ||
		(pm->ps->torsoAnim == BOTH_FORCELONGLEAP_START &&
			!(pm->cmd.buttons & BUTTON_ATTACK)) ||
		(pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START &&
			!(pm->cmd.buttons & BUTTON_ATTACK)))
	{
		//if you're in the long-jump and you're not attacking (or are landing), you're not doing anything
		if (pm->ps->torsoAnimTimer)
		{
			return;
		}
	}

	if (pm->ps->legsAnim == BOTH_FLIP_HOLD7 &&
		!(pm->cmd.buttons & BUTTON_ATTACK))
	{
		//if you're in the upside-down attack hold, don't do anything unless you're attacking
		return;
	}

	// ----------------------------------------------------------------------
	// Kicking anims: no interruptions until legsAnimTimer clears.
	// ----------------------------------------------------------------------
	if (PM_KickingAnim(pm->ps->legsAnim) ||
		PM_KickingAnim(pm->ps->torsoAnim))
	{
		if (pm->ps->legsAnimTimer > 0)
		{
			return;
		}

		pm->ps->saberMove = LS_READY;
		pm->ps->weaponTime = 0;
	}

	// ----------------------------------------------------------------------
	// Forced next saber move (saberMoveNext).
	// ----------------------------------------------------------------------
	if (pm->ps->saberMoveNext != LS_NONE &&
		(pm->ps->saberMove == LS_READY || pm->ps->saberMove == LS_NONE))
	{
		//something is forcing us to set a specific next saberMove
		PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberMoveNext));
		pm->ps->saberMoveNext = LS_NONE;
		return;
	}

	// ----------------------------------------------------------------------
	// Saber in water: clear attack-related buttons.
	// ----------------------------------------------------------------------
	if (pm->ps->saberEventFlags & SEF_INWATER)
	{
		pm->cmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS | BUTTON_DASH);
	}

	// ----------------------------------------------------------------------
	// Saber-in-flight / guiding logic (pre-attack).
	// ----------------------------------------------------------------------
	qboolean saber_in_air = qtrue;

	if (!PM_SaberInBrokenParry(pm->ps->saberMove) &&
		pm->ps->saberBlocked != BLOCKED_PARRY_BROKEN &&
		!PM_DodgeAnim(pm->ps->torsoAnim) &&
		pm->ps->weaponstate != WEAPON_CHARGING_ALT &&
		pm->ps->weaponstate != WEAPON_CHARGING)
	{
		if (pm->ps->saberInFlight)
		{
			const int entNum = pm->ps->saberEntityNum;

			// Valid entity index (avoid world entity and invalid slots)
			if (entNum > 0 && entNum < ENTITYNUM_WORLD)
			{
				gentity_t* saberEnt = &g_entities[entNum];

				if (saberEnt->inuse &&
					saberEnt->s.pos.trType == TR_STATIONARY)
				{
					saber_in_air = qfalse;
				}
			}

			if (pm->ps->weaponTime <= 0 ||
				pm->ps->weaponstate != WEAPON_FIRING)
			{
				if (pm->ps->weapon != pm->cmd.weapon)
				{
					PM_BeginWeaponChange(pm->cmd.weapon);
				}
			}
			else if (pm->ps->weapon == WP_SABER &&
				(!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
			{
				if (saber_in_air)
				{
					if (!PM_ForceAnim(pm->ps->torsoAnim) ||
						pm->ps->torsoAnimTimer < 300)
					{
						if ((pm->ps->torsoAnim != BOTH_LOSE_SABER &&
							!PM_SaberInMassiveBounce(pm->ps->torsoAnim)) ||
							!pm->ps->torsoAnimTimer)
						{
							if (pm->gent->client)
							{
								switch (pm->gent->client->ps.saberAnimLevel)
								{
								case SS_FAST:
								case SS_TAVION:
								case SS_MEDIUM:
								case SS_STRONG:
								case SS_DESANN:
								case SS_DUAL:
									PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
									break;
								case SS_BLASTER: // SS_BLASTER (2026-10-14)
									PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
									break;
								case SS_STAFF:
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
									break;
								default:
									break;
								}
							}
						}
					}
				}
				return;
			}
		}
	}

	// ----------------------------------------------------------------------
	// Fire delay logic (delayed_fire flag).
	// ----------------------------------------------------------------------
	if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
	{
		pm->gent->client->fireDelay -= pml.msec;
		if (pm->gent->client->fireDelay <= 0)
		{
			//just finished delay timer
			pm->gent->client->fireDelay = 0;
			delayed_fire = qtrue;
		}
	}

	// ----------------------------------------------------------------------
	// Clear saber block state and check locked anims / blocking.
	// ----------------------------------------------------------------------
	PM_CheckClearSaberBlock();

	if (PM_LockedAnim(pm->ps->torsoAnim) &&
		pm->ps->torsoAnimTimer)
	{
		//can't interrupt these anims ever
		return;
	}

	if ((PM_SuperBreakLoseAnim(pm->ps->torsoAnim) ||
		PM_SuperBreakWinAnim(pm->ps->torsoAnim))
		&& pm->ps->torsoAnimTimer)
	{
		//don't interrupt these anims
		if (PM_SuperBreakWinAnim(pm->ps->torsoAnim))
		{
			// 2026-11-25 (as MP WP_SaberPositionUpdate): the super break win swing does its damage only while firing
			pm->ps->weaponstate = WEAPON_FIRING;
		}
		return;
	}

	if (PM_SaberBlocking())
	{
		//busy blocking, don't do attacks
		return;
	}

	// ----------------------------------------------------------------------
	// Weapon change logic (when not firing/charging).
	// ----------------------------------------------------------------------
	if (pm->ps->saberEntityNum)
	{ //only check if we have our saber with us
		if (pm->ps->weaponTime <= 0 && pm->ps->torsoAnimTimer <= 0)
		{
			if (pm->ps->weapon != pm->cmd.weapon)
			{
				PM_BeginWeaponChange(pm->cmd.weapon);
			}
		}
	}

	// ----------------------------------------------------------------------
	// WeaponTime > 0: special kick / pull-attack handling.
	// ----------------------------------------------------------------------
	if (pm->ps->weaponTime > 0)
	{
		if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
			PM_SaberInReturn(pm->ps->saberMove) &&
			pm->ps->saberBlocked == BLOCKED_NONE &&
			!(pm->cmd.buttons & BUTTON_ATTACK) &&
			(pm->cmd.forwardmove || pm->cmd.rightmove) &&
			(pm->ps->communicatingflags & (1 << CF_KICKING)))
		{
			if (PM_CheckAltKickAttack())
			{
				//allow them to do the kick now!
				pm->ps->weaponTime = 0;
				PM_CheckKick();
				return;
			}
		}
		else
		{
			if (!pm->cmd.rightmove &&
				!pm->cmd.forwardmove &&
				(pm->cmd.buttons & BUTTON_ATTACK))
			{
				if (!g_saberNewControlScheme->integer)
				{
					const saberMoveName_t pullAtk = PM_CheckPullAttack();
					if (pullAtk != LS_NONE)
					{
						PM_SetSaberMove(pullAtk);
						pm->ps->weaponstate = WEAPON_FIRING;
						return;
					}
				}
			}
			else
			{
				return;
			}
		}
	}

	// *********************************************************
	// WEAPON_DROPPING
	// *********************************************************

	// change weapon if time
	if (pm->ps->weaponstate == WEAPON_DROPPING)
	{
		PM_FinishWeaponChange();
		return;
	}

	// *********************************************************
	// WEAPON_RAISING
	// *********************************************************
	if (pm->ps->weaponstate == WEAPON_RAISING)
	{
		//Just selected the weapon
		pm->ps->weaponstate = WEAPON_IDLE;

		if (pm->gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent))
		{// player only
			if (!(is_holding_block_button))
			{
				switch (pm->ps->legsAnim)
				{
				case BOTH_WALK1_MDA:
				case BOTH_WALK1_MDA_PAL:
				case BOTH_WALK1_MDA_BDROID:
				case BOTH_WALK2_YODA:
				case BOTH_WALK2_VADER:
				case BOTH_WALK2_GALEN:
				case BOTH_WALK2_OBI3:
				case BOTH_WALK2_REN:
				case BOTH_WALK2_BDROID:
				case BOTH_WALK2_CAL:
				case BOTH_WALK2_GRIEV:
				case BOTH_WALK2_DOOKU:
				case BOTH_WALK1_VADER:
				case BOTH_WALK1_GALEN:
				case BOTH_WALK1_CAL:
				case BOTH_WALK1_GRIEV:
				case BOTH_WALK1_DOOKU:
				case BOTH_WALK1_MAUL:
				case BOTH_WALK_STAFF_MAUL:
				case BOTH_WALKBACK1_VADER:
				case BOTH_WALKBACK1_GRIEV:
				case BOTH_WALKBACK_PISTOL:
				case BOTH_WALKBACK_BLASTER:
				case BOTH_WALKBACK_HEAVY:
				case BOTH_WALKBACK_GRENADE:
				case BOTH_WALKBACK2_YODA:
				case BOTH_WALKBACK2_GRIEV:
				case BOTH_WALKBACK_STAFF_MAUL:
				case BOTH_WALKBACK_DUAL_GALEN:
				case BOTH_WALKBACK_DUAL_MAUL:
				case BOTH_WALKBACK_DUALPISTOL:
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
				case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
				case BOTH_SPRINT_STAFF_LIGHTSABER:
				case BOTH_SPRINT_DUAL_LIGHTSABER:
				case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
				case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
				case BOTH_RUN2_YODA:
				case BOTH_RUN_STAFF_MAUL:
				case BOTH_RUN_STAFF_BDROID:
				case BOTH_RUNBACK1_VADER:
				case BOTH_RUNBACK2_YODA:
				case BOTH_RUNBACK2_GALEN:
				case BOTH_RUNBACK2_GRIEV:
				case BOTH_RUNBACK_DUAL_GALEN:
				case BOTH_RUNBACK_STAFF_MAUL:
				case BOTH_WALK1_STICK_YODA:
				case BOTH_WALK1_LUKE:
				case BOTH_WALK1_KYLE:
				case BOTH_WALK_DUAL_ANI:
				case BOTH_WALK_DUAL_GALEN:
				case BOTH_WALK_DUAL_MAUL:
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
				case BOTH_WALK2_BEN:
				case BOTH_WALK_DUAL_MD9:
				case BOTH_WALK10_MD9:
				case BOTH_WALK9_MD9:
				case BOTH_WALK8_MD9:
				case BOTH_WALK1:
				case BOTH_WALK1TALKCOMM1:
				case BOTH_WALK2:
				case BOTH_WALK2B:
				case BOTH_WALK3:
				case BOTH_WALK4:
				case BOTH_WALK5:
				case BOTH_WALK6:
				case BOTH_WALK7:
				case BOTH_WALK8:
				case BOTH_WALK9:
				case BOTH_WALK10:
				case BOTH_WALK_STAFF:
				case BOTH_WALK_DUAL:
				case BOTH_WALKBACK1:
				case BOTH_WALKBACK2:
				case BOTH_WALKBACK_STAFF:
				case BOTH_WALKBACK_DUAL:
				case BOTH_VADERWALK1:
				case BOTH_VADERWALK2:
				case BOTH_RUN1:
				case BOTH_RUN2:
				case BOTH_JOG_BLASTER: // SJE 2026-12-02: the gun run / sprint (was BOTH_RUN3 / BOTH_RUN3_MP)
				case BOTH_SPRINT_BLASTER: // SJE 2026-12-02: the gun run / sprint (was BOTH_RUN3 / BOTH_RUN3_MP)
				case BOTH_RUN3:
				case BOTH_RUN3_MP:
				case BOTH_RUN4:
				case BOTH_JOG_PISTOL: // SJE 2026-12-02: the pistol run / sprint (was BOTH_RUN5 / BOTH_SPRINT)
				case BOTH_SPRINT_PISTOL: // SJE 2026-12-02: the pistol run / sprint (was BOTH_RUN5 / BOTH_SPRINT)
				case BOTH_SPRINT_PISTOL_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
				case BOTH_RUN5:
				case BOTH_RUN6:
				case BOTH_RUN7:
				case BOTH_RUN8:
				case BOTH_RUN9:
				case BOTH_RUN10:
				case BOTH_SPRINT:
				case BOTH_SPRINT_SABER:
				case BOTH_RUN_STAFF:
				case BOTH_RUN_DUAL:
				case BOTH_RUNBACK1:
				case BOTH_RUNBACK2:
				case BOTH_RUNBACK_STAFF:
				case SBD_WALK_WEAPON:
				case SBD_WALK_NORMAL:
				case SBD_WALKBACK_NORMAL:
				case SBD_WALKBACK_WEAPON:
				case SBD_RUNBACK_NORMAL:
				case SBD_RUNING_WEAPON:
				case SBD_RUNBACK_WEAPON:
				case BOTH_VADERRUN1:
				case BOTH_VADERRUN2:
				case BOTH_MENUIDLE1:
				case BOTH_PARRY_WALK:
				case BOTH_PARRY_WALK_DUAL:
				case BOTH_PARRY_WALK_STAFF:
					PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					break;
				default:;
					anim = PM_IdlePoseForsaber_anim_level();
					if (anim != -1)
					{
						PM_SetAnim(pm, SETANIM_TORSO, anim, SETANIM_FLAG_NORMAL);
					}
					break;
				}
			}
			else
			{
				// 2026-11-10 (audit): holding block. The blocking code sets the pose. The calls that were here worked out a
				// blocking / idle pose and threw the result away (and the SS_BLASTER branch was the same as the else).
			}
		}
		else
		{
			qboolean in_air = qtrue;

			if (pm->ps->saberInFlight)
			{
				if (PM_SaberInBrokenParry(pm->ps->saberMove) ||
					pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
					PM_DodgeAnim(pm->ps->torsoAnim))
				{
					in_air = qfalse;
				}

				const int entNum = pm->ps->saberEntityNum;

				if (entNum > 0 && entNum < ENTITYNUM_WORLD)
				{
					gentity_t* saberEnt = &g_entities[entNum];

					if (saberEnt->inuse &&
						saberEnt->s.pos.trType == TR_STATIONARY)
					{
						in_air = qfalse;
					}
				}
			}

			if (pm->ps->weapon == WP_SABER &&
				pm->ps->saberInFlight &&
				in_air &&
				(!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
			{
				if (!PM_ForceAnim(pm->ps->torsoAnim) ||
					pm->ps->torsoAnimTimer < 300)
				{
					if ((pm->ps->torsoAnim != BOTH_LOSE_SABER &&
						!PM_SaberInMassiveBounce(pm->ps->torsoAnim)) ||
						!pm->ps->torsoAnimTimer)
					{
						if (pm->gent->client)
						{
							switch (pm->gent->client->ps.saberAnimLevel)
							{
							case SS_FAST:
							case SS_TAVION:
							case SS_MEDIUM:
							case SS_STRONG:
							case SS_DESANN:
							case SS_DUAL:
								PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							case SS_BLASTER: // SS_BLASTER (2026-10-14)
								PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							case SS_STAFF:
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							default:
								break;
							}
						}
					}
				}
			}
			else
			{
				PM_SetSaberMove(LS_READY);
			}
		}
		return;
	}

	// *********************************************************
	// Check for WEAPON ATTACK (Kata, kicks, upside-down attacks)
	// *********************************************************
	if (PM_CanDoKata())
	{
		PM_KataAnimationStyle();
	}

	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
		PM_CheckAltKickAttack() &&
		(pm->ps->communicatingflags & (1 << CF_KICKING)))
	{
		//trying to do a kick
		if (pm->ps->saberAnimLevel == SS_STAFF)
		{
			PM_SetSaberMove(LS_SPINATTACK);
			return;
		}

		PM_CheckKick();
		return;
	}

	if (PM_CheckUpsideDownAttack())
	{
		return;
	}

	// *********************************************************
	// Main saber attack logic (only if not in delayed-fire state)
	// *********************************************************
	if (!delayed_fire)
	{
		// Current saber move index (logical saber state).
		int curmove = 0;

		// Start with the current move, and cross-index it with the current control states.
		if (pm->ps->saberMove > LS_NONE && pm->ps->saberMove < LS_MOVE_MAX)
		{
			// Valid saber move in range, use it as our current move.
			curmove = (int)pm->ps->saberMove;
		}
		else
		{
			// No valid saber move, default to ready stance.
			curmove = LS_READY;
		}

		// ----------------------------------------------------------------------
		// Special case: certain jump/leap attacks must always transition back to
		// a ready state when this block runs.
		// ----------------------------------------------------------------------
		if (curmove == LS_A_JUMP_T__B_ ||
			curmove == LS_A_JUMP_PALP_ ||
			pm->ps->torsoAnim == BOTH_FORCELEAP2_T__B_ ||
			pm->ps->torsoAnim == BOTH_FORCELEAP_PALP)
		{
			// Must transition back to ready from these animations.
			newmove = LS_R_T2B;
		}
		// ----------------------------------------------------------------------
		// Attack release / non-attacking logic:
		// This section dictates what happens when you stop holding down attack
		// or are blocking/walking-blocking instead of attacking.
		// ----------------------------------------------------------------------
		else if (!(pm->cmd.buttons & BUTTON_ATTACK) ||
			is_holding_block_button ||
			is_walking_and_blocking ||
			is_holding_block_button_and_attack)
		{
			// Not attacking: clear weaponTime so we can transition cleanly.
			pm->ps->weaponTime = 0;

			// keep the weapon in the firing state.
			if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
			{
				// Still firing.
				pm->ps->weaponstate = WEAPON_FIRING;
			}
			else if (pm->ps->weaponstate != WEAPON_READY)
			{
				// Not firing and not ready, so go to idle.
				pm->ps->weaponstate = WEAPON_IDLE;
			}

			// ------------------------------------------------------------------
			// Check for finishing an animation if necessary.
			// ------------------------------------------------------------------

			// Case 1: We started a swing (LS_S_*), must continue from here.
			if (curmove >= LS_S_TL2BR && curmove <= LS_S_T2B)
			{
				// NPCs never do attack fakes, they always follow through.
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					// NPC: convert start-swing to actual attack swing.
					newmove = LS_A_TL2BR + (curmove - LS_S_TL2BR);
				}
				else
				{
					// Player: perform an attack fake, returning to a block/ready quad.
					newmove = PM_ReturnforQuad(saberMoveData[curmove].endQuad);

					// 2026-11-10: a feint (letting go of attack in the wind-up) costs 1 fatigue, as a swing does
					if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
					{
						pm->ps->saberFatigueChainCount++;
					}
				}
			}
			// Case 2: We finished an attack (LS_A_*), must continue into a return move.
			else if (curmove >= LS_A_TL2BR && curmove <= LS_A_T2B)
			{
				// Finished an attack, must continue from here into the matching ready move.
				newmove = LS_R_TL2BR + (curmove - LS_A_TL2BR);
			}
			// Case 3: We are in a transition move.
			else if (PM_SaberInTransition(curmove))
			{
				// In a transition, must play sequential attack or exit.
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					// NPCs never stop attacking mid-attack, just follow through.
					newmove = saberMoveData[curmove].chain_attack;
				}
				else
				{
					// Player: exit out of transition without attacking, return to quad.
					newmove = PM_ReturnforQuad(saberMoveData[curmove].endQuad);
				}
			}
			// Case 4: We are in a bounce state.
			else if (PM_SaberInBounce(curmove))
			{
				// In a bounce, not attacking: return to idle. 2026-11-10 (DH: NPCs must not swing spam): NPCs chained
				// straight into another attack here with no attack input; now they follow their input as players do
				// (their AI holds the next swing until the blocker's block has finished, AI_Jedi.cpp).
				newmove = saberMoveData[curmove].chain_idle; // Not attacking, so don't chain.
			}
			// Case 5: No special state, just return to ready and exit.
			else
			{
				// No valid continuation state, reset saber move to ready and exit.
				if (pm->ps->saberBlockingTime > cg.time)
				{
					PM_SetSaberMove(LS_READY);
				}
				return;
			}
		}
		// ----------------------------------------------------------------------
		// Attack + Use: fancy faking logic (attack fakes while holding USE).
		// Only applies to players (clients) or controlled entities.
		// ----------------------------------------------------------------------
		// Saber NPCs (g_saberAITactics 1, 2026-11-09) sometimes feint the same way when their wind-up ends and the player
		// turtles: WP_SaberAIFeintWanted (wp_saberblocking.cpp) rolls the chance and keeps the cooldown.
		else if ((pm->cmd.buttons & BUTTON_ATTACK) &&
			(((pm->cmd.buttons & BUTTON_USE) &&
				(pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
				|| (curmove >= LS_S_TL2BR && curmove <= LS_S_T2B
					&& pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()
					&& pm->gent && pm->gent->NPC
					&& WP_SaberAIFeintWanted(pm->gent))))
		{
			// Do some fancy faking stuff.
			// If we are not in weapon-ready state, go to idle before faking.
			if (pm->ps->weaponstate != WEAPON_READY)
			{
				pm->ps->weaponstate = WEAPON_IDLE;
			}

			// Check for finishing an animation if necessary.

			// Case 1: Started a swing (LS_S_*), allow the player to fake into another transition.
			if (curmove >= LS_S_TL2BR && curmove <= LS_S_T2B)
			{
				// Attempt to fake from the current move.
				newmove = PM_DoFake(curmove);

				if (newmove == LS_NONE)
				{
					// No fake movement available, just do the actual attack.
					newmove = LS_A_TL2BR + (curmove - LS_S_TL2BR);
				}
			}
			// Case 2: Finished an attack (LS_A_*), let attack code handle the next step.
			else if (curmove >= LS_A_TL2BR && curmove <= LS_A_T2B)
			{
				// Finished attack, let the main attack code handle chaining/returns.
				// (No explicit newmove here.)
			}
			// Case 3: In a transition, allow faking or normal chain attack.
			else if (PM_SaberInTransition(curmove))
			{
				// In a transition, must play sequential attack or fake.
				newmove = PM_DoFake(curmove);

				if (newmove == LS_NONE)
				{
					// No fake movement, use the normal chain attack.
					newmove = saberMoveData[curmove].chain_attack;
				}
			}
			// Case 4: In a bounce, but attack+use faking does not change bounce here.
			else if (PM_SaberInBounce(curmove))
			{
				// In a bounce; faking logic does not alter bounce in this branch.
			}
			// Case 5: Likely returning from a parry; no special fake logic.
			else
			{
				// Returning from a parry or neutral state; no fake transition here.
			}
		}

		// -----------------------------------------------------
		// Saber-in-flight guiding logic during attack press.
		// -----------------------------------------------------
		qboolean in_air = qtrue;

		if (pm->ps->saberInFlight)
		{
			if (PM_SaberInBrokenParry(pm->ps->saberMove) ||
				pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
				PM_DodgeAnim(pm->ps->torsoAnim))
			{
				in_air = qfalse;
			}

			const int entNum = pm->ps->saberEntityNum;

			if (entNum > 0 && entNum < ENTITYNUM_WORLD)
			{
				gentity_t* saberEnt = &g_entities[entNum];

				if (saberEnt->inuse &&
					saberEnt->s.pos.trType == TR_STATIONARY)
				{
					in_air = qfalse;
				}
			}
		}

		// If the saber is in flight and we are allowed to guide it, handle saber pull logic.
		if (pm->ps->weapon == WP_SABER &&
			pm->ps->saberInFlight &&
			in_air &&
			(!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
		{
			// Guiding saber (pulling it back to the hand).
			if (!PM_ForceAnim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer < 300)
			{
				// Don't interrupt a force power anim unless it's near the end.
				if ((pm->ps->torsoAnim != BOTH_LOSE_SABER &&
					!PM_SaberInMassiveBounce(pm->ps->torsoAnim)) ||
					!pm->ps->torsoAnimTimer)
				{
					// Choose the appropriate saber pull animation based on saber style.
					if (pm->gent && pm->gent->client)
					{
						switch (pm->gent->client->ps.saberAnimLevel)
						{
						case SS_FAST:
						case SS_TAVION:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_DESANN:
						case SS_DUAL:
							PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_BLASTER: // SS_BLASTER (2026-10-14)
							PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_STAFF:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						default:
							// No specific pull anim for this style.
							break;
						}
					}
				}
			}
		}

		// ***************************************************
		// Pressing attack, so we must look up the proper attack move.
		// ***************************************************

		// If the previous attack is still in progress, keep firing and exit.
		else if (pm->ps->weaponTime > 0)
		{
			// Last attack is not yet complete.
			if (is_walking_and_blocking == qtrue)
			{
				if ((pm->ps->saberAnimLevel == SS_DUAL)) // SS_BLASTER (2026-10-14)
				{
					PM_SetAnim(pm, SETANIM_TORSO, PM_BlockingPoseForsaber_anim_levelDual(), SETANIM_FLAG_OVERRIDE);
					return;
				}
				if (pm->ps->saberAnimLevel == SS_STAFF)
				{
					PM_SetAnim(pm, SETANIM_TORSO, PM_BlockingPoseForsaber_anim_levelStaff(), SETANIM_FLAG_OVERRIDE);
					return;
				}
				if ((pm->ps->saberAnimLevel == SS_BLASTER)) // SS_BLASTER (2026-10-14)
				{
					PM_SetAnim(pm, SETANIM_TORSO, PM_BlockingPoseForsaber_anim_levelSingle(), SETANIM_FLAG_OVERRIDE);
					return;
				}
				PM_SetAnim(pm, SETANIM_TORSO, PM_BlockingPoseForsaber_anim_levelSingle(), SETANIM_FLAG_OVERRIDE);
				return;
			}
			pm->ps->weaponstate = WEAPON_FIRING;
			return;
		}
		else
		{
			// If true, we will apply the chosen anim to both torso and legs.
			qboolean both = qfalse;

			// ----------------------------------------------------------------------
			// Long-leap animations: restrict attacks during certain leap states.
			// ----------------------------------------------------------------------
			if (pm->ps->torsoAnim == BOTH_FORCELONGLEAP_ATTACK ||
				pm->ps->torsoAnim == BOTH_FORCELONGLEAP_ATTACK2 ||
				pm->ps->torsoAnim == BOTH_FORCELONGLEAP_LAND ||
				pm->ps->torsoAnim == BOTH_FORCELONGLEAP_LAND2 ||
				pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_ATTACK ||
				pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_LAND)
			{
				// Can't attack in these anims; exit early.
				return;
			}

			if (pm->ps->torsoAnim == BOTH_FORCELONGLEAP_START)
			{
				// Only one attack can be done from this anim, and only if timed correctly.
				if (pm->ps->torsoAnimTimer >= 200)
				{
					// Hit it early enough to do the leap attack.
					if (!pm->ps->SaberActive())
					{
						pm->ps->SaberActivate();
					}
					PM_SetSaberMove(LS_LEAP_ATTACK);
				}
				return;
			}

			if (pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START)
			{
				// The force jump dash: its own one attack, the same timing as the leap attack.
				if (pm->ps->torsoAnimTimer >= 200)
				{
					if (!pm->ps->SaberActive())
					{
						pm->ps->SaberActivate();
					}
					PM_SetSaberMove(LS_JUMPDASH_ATTACK);
				}
				return;
			}

			// ----------------------------------------------------------------------
			// From a parry or reflection, we can go directly into an attack.
			// ----------------------------------------------------------------------
			if (curmove >= LS_PARRY_UP && curmove <= LS_REFLECT_LL)
			{
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					// NPCs: choose an attack based on the ending quad of the parry.
					newmove = PM_NPCSaberAttackFromQuad(saberMoveData[curmove].endQuad);
				}
				else
				{
					// Players: map the ending quad to a specific attack direction.
					switch (saberMoveData[curmove].endQuad)
					{
					case Q_T:
						newmove = LS_A_T2B;
						break;
					case Q_TR:
						newmove = LS_A_TR2BL;
						break;
					case Q_TL:
						newmove = LS_A_TL2BR;
						break;
					case Q_BR:
						newmove = LS_A_BR2TL;
						break;
					case Q_BL:
						newmove = LS_A_BL2TR;
						break;
					default:
						// Shouldn't be a parry that ends at L, R or B.
						break;
					}
				}
			}

			// If we already have a valid final LS_ move picked, try to get its anim.
			if (newmove != LS_NONE)
			{
				if (pm->gent && PM_HasAnimation(pm->gent, saberMoveData[newmove].animToUse))
				{
					anim = saberMoveData[newmove].animToUse;
				}
			}

			// ----------------------------------------------------------------------
			// If no anim has been chosen yet, determine the next move based on
			// current saber state, bounce/parry state, and movement input.
			// ----------------------------------------------------------------------
			if (anim == -1)
			{
				if (PM_SaberInTransition(curmove))
				{
					// In a transition, must play sequential attack.
					newmove = saberMoveData[curmove].chain_attack;
				}
				else if (curmove >= LS_S_TL2BR && curmove <= LS_S_T2B)
				{
					// Started a swing, must continue from here into the matching attack.
					newmove = LS_A_TL2BR + (curmove - LS_S_TL2BR);
				}
				else if (PM_SaberInBrokenParry(curmove))
				{
					// Broken parries must always return to ready.
					newmove = LS_READY;
				}
				else if (PM_SaberInBounce(curmove) && (pm->ps->userInt3 & (1 << FLAG_PARRIED)))
				{
					// Can't combo if we were parried; return to ready.
					newmove = LS_READY;
				}
				else
				{
					// ------------------------------------------------------------------
					// Get attack move from movement command and NPC/player logic.
					// ------------------------------------------------------------------
					const saberMoveName_t smart_dfa = PM_NPCSmartDFAMove(); // the AI chose a DFA (g_saberAIDFA, item 369)
					if (smart_dfa != LS_NONE)
					{
						newmove = smart_dfa;
					}
					else if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() &&
						(Q_irand(0, pm->ps->forcePowerLevel[FP_SABER_OFFENSE] - 1) ||
							(pm->gent && pm->gent->enemy && pm->gent->enemy->client &&
								PM_InKnockDownOnGround(&pm->gent->enemy->client->ps)) ||
							(pm->ps->saberAnimLevel == SS_FAST && Q_irand(0, 1))))
					{
						// NPCs use more randomized attacks the more skilled they are.
						newmove = PM_NPCSaberAttackFromQuad(saberMoveData[curmove].endQuad);
					}
					else
					{
						// Players: choose attack based on movement input and current move.
						newmove = PM_SaberAttackForMovement(pm->cmd.forwardmove, pm->cmd.rightmove, curmove);

						// ------------------------------------------------------------------
						// Prevent repeating blocked attacks when fatigue is low.
						// ------------------------------------------------------------------
						if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_TEN)
						{
							if ((PM_SaberInBounce(curmove) || PM_SaberInBrokenParry(curmove)) &&
								saberMoveData[newmove].startQuad == saberMoveData[curmove].endQuad)
							{
								// This attack would repeat the last blocked direction; use default chain attack instead.
								newmove = saberMoveData[curmove].chain_attack;
							}
						}
						else
						{
							// ------------------------------------------------------------------
							// When fatigue is high, prevent similar attack directions to avoid
							// lightning-like bounce attacks.
							// ------------------------------------------------------------------
							if ((PM_SaberInBounce(curmove) || PM_SaberInParry(curmove)) &&
								newmove >= LS_A_TL2BR && newmove <= LS_A_T2B)
							{
								if (saberMoveData[newmove].startQuad == saberMoveData[curmove].endQuad)
								{
									// Can't attack in the same direction; force ready.
									newmove = LS_READY;
								}
							}
						}

						// Starting a new attack: remove the attack fake flag if set.
						if (pm && pm->ps && (pm->ps->userInt3 & (1 << FLAG_ATTACKFAKE)))
						{
							pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFAKE);
						}
					}

					// If kata is done, cannot chain this time; go to chain_idle.
					if (PM_SaberKataDone(curmove, newmove))
					{
						newmove = saberMoveData[curmove].chain_idle;
					}
				}

				// ----------------------------------------------------------------------
				// If we have a valid new move, possibly transition via a saber anim
				// transition move, unless we are cartwheeling.
				// ----------------------------------------------------------------------
				if (newmove != LS_NONE)
				{
					if (!PM_InCartwheel(pm->ps->legsAnim))
					{
						// Don't do transitions when cartwheeling - could make you spin!
						newmove = PM_SaberAnimTransitionMove(
							static_cast<saberMoveName_t>(curmove),
							static_cast<saberMoveName_t>(newmove));

						if (pm->gent && PM_HasAnimation(pm->gent, saberMoveData[newmove].animToUse))
						{
							anim = saberMoveData[newmove].animToUse;
						}
					}
				}
			}

			// ----------------------------------------------------------------------
			// If no anim has been chosen yet, pick a neutral attack anim based on
			// cartwheel state or default chain attack.
			// ----------------------------------------------------------------------
			if (anim == -1)
			{
				// Not side-stepping, pick neutral anim.
				if (PM_InCartwheel(pm->ps->legsAnim) && pm->ps->legsAnimTimer > 100)
				{
					// If in the middle of a cartwheel, the chain attack is just a normal attack.
					switch (pm->ps->legsAnim)
					{
					case BOTH_ARIAL_LEFT_MD9:
					case BOTH_ARIAL_LEFT: // swing from L to R
					case BOTH_CARTWHEEL_LEFT:
						newmove = LS_A_L2R;
						break;

					case BOTH_ARIAL_RIGHT_MD9:
					case BOTH_ARIAL_RIGHT: // swing from R to L
					case BOTH_CARTWHEEL_RIGHT:
						newmove = LS_A_R2L;
						break;

					case BOTH_ARIAL_F1: // random L/R attack
						if (Q_irand(0, 1))
						{
							newmove = LS_A_L2R;
						}
						else
						{
							newmove = LS_A_R2L;
						}
						break;
					default:;
						// Other cartwheel/arial anims do not define a special chain attack.
						break;
					}
				}
				else
				{
					// Not cartwheeling: use the default chain attack from the current move.
					newmove = saberMoveData[curmove].chain_attack;
				}

				// If we have a valid new move, try to get its animation.
				if (newmove != LS_NONE)
				{
					if (pm->gent && PM_HasAnimation(pm->gent, saberMoveData[newmove].animToUse))
					{
						anim = saberMoveData[newmove].animToUse;
					}
				}

				// If the player is not moving at all and is on the ground, apply the anim to the whole body.
				if (!pm->cmd.forwardmove &&
					!pm->cmd.rightmove &&
					pm->cmd.upmove >= 0 &&
					pm->ps->groundEntityNum != ENTITYNUM_NONE)
				{
					// Not moving at all, so set the anim on entire body.
					both = qtrue;
				}
			}

			// ----------------------------------------------------------------------
			// If we still have no anim, fall back to using the current legs anim
			// or a blocking/idle pose based on block state and saber style.
			// ----------------------------------------------------------------------
			if (anim == -1)
			{
				if (!(is_holding_block_button))
				{
					switch (pm->ps->legsAnim)
					{
					case BOTH_WALK1_MDA:
					case BOTH_WALK1_MDA_PAL:
					case BOTH_WALK1_MDA_BDROID:
					case BOTH_WALK2_YODA:
					case BOTH_WALK2_VADER:
					case BOTH_WALK2_GALEN:
					case BOTH_WALK2_OBI3:
					case BOTH_WALK2_REN:
					case BOTH_WALK2_BDROID:
					case BOTH_WALK2_CAL:
					case BOTH_WALK2_GRIEV:
					case BOTH_WALK2_DOOKU:
					case BOTH_WALK1_VADER:
					case BOTH_WALK1_GALEN:
					case BOTH_WALK1_CAL:
					case BOTH_WALK1_GRIEV:
					case BOTH_WALK1_DOOKU:
					case BOTH_WALK1_MAUL:
					case BOTH_WALK_STAFF_MAUL:
					case BOTH_WALKBACK1_VADER:
					case BOTH_WALKBACK1_GRIEV:
					case BOTH_WALKBACK_PISTOL:
					case BOTH_WALKBACK_BLASTER:
					case BOTH_WALKBACK_HEAVY:
					case BOTH_WALKBACK_GRENADE:
					case BOTH_WALKBACK2_YODA:
					case BOTH_WALKBACK2_GRIEV:
					case BOTH_WALKBACK_STAFF_MAUL:
					case BOTH_WALKBACK_DUAL_GALEN:
					case BOTH_WALKBACK_DUAL_MAUL:
					case BOTH_WALKBACK_DUALPISTOL:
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
					case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
					case BOTH_SPRINT_STAFF_LIGHTSABER:
					case BOTH_SPRINT_DUAL_LIGHTSABER:
					case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
					case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
					case BOTH_RUN2_YODA:
					case BOTH_RUN_STAFF_MAUL:
					case BOTH_RUN_STAFF_BDROID:
					case BOTH_RUNBACK1_VADER:
					case BOTH_RUNBACK2_YODA:
					case BOTH_RUNBACK2_GALEN:
					case BOTH_RUNBACK2_GRIEV:
					case BOTH_RUNBACK_DUAL_GALEN:
					case BOTH_RUNBACK_STAFF_MAUL:
					case BOTH_WALK1_STICK_YODA:
					case BOTH_WALK1_LUKE:
					case BOTH_WALK1_KYLE:
					case BOTH_WALK_DUAL_ANI:
					case BOTH_WALK_DUAL_GALEN:
					case BOTH_WALK_DUAL_MAUL:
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
					case BOTH_WALK2_BEN:
					case BOTH_WALK_DUAL_MD9:
					case BOTH_WALK10_MD9:
					case BOTH_WALK9_MD9:
					case BOTH_WALK8_MD9:
					case BOTH_WALK1:
					case BOTH_WALK1TALKCOMM1:
					case BOTH_WALK2:
					case BOTH_WALK2B:
					case BOTH_WALK3:
					case BOTH_WALK4:
					case BOTH_WALK5:
					case BOTH_WALK6:
					case BOTH_WALK7:
					case BOTH_WALK8:
					case BOTH_WALK9:
					case BOTH_WALK10:
					case BOTH_WALK_STAFF:
					case BOTH_WALK_DUAL:
					case BOTH_WALKBACK1:
					case BOTH_WALKBACK2:
					case BOTH_WALKBACK_STAFF:
					case BOTH_WALKBACK_DUAL:
					case BOTH_VADERWALK1:
					case BOTH_VADERWALK2:
					case BOTH_RUN1:
					case BOTH_RUN2:
					case BOTH_JOG_BLASTER: // SJE 2026-12-02: the gun run / sprint (was BOTH_RUN3 / BOTH_RUN3_MP)
					case BOTH_SPRINT_BLASTER: // SJE 2026-12-02: the gun run / sprint (was BOTH_RUN3 / BOTH_RUN3_MP)
					case BOTH_RUN3:
					case BOTH_RUN3_MP:
					case BOTH_RUN4:
					case BOTH_JOG_PISTOL: // SJE 2026-12-02: the pistol run / sprint (was BOTH_RUN5 / BOTH_SPRINT)
					case BOTH_SPRINT_PISTOL: // SJE 2026-12-02: the pistol run / sprint (was BOTH_RUN5 / BOTH_SPRINT)
					case BOTH_SPRINT_PISTOL_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
					case BOTH_RUN5:
					case BOTH_RUN6:
					case BOTH_RUN7:
					case BOTH_RUN8:
					case BOTH_RUN9:
					case BOTH_RUN10:
					case BOTH_SPRINT:
					case BOTH_SPRINT_SABER:
					case BOTH_RUN_STAFF:
					case BOTH_RUN_DUAL:
					case BOTH_RUNBACK1:
					case BOTH_RUNBACK2:
					case BOTH_RUNBACK_STAFF:
					case SBD_WALK_WEAPON:
					case SBD_WALK_NORMAL:
					case SBD_WALKBACK_NORMAL:
					case SBD_WALKBACK_WEAPON:
					case SBD_RUNBACK_NORMAL:
					case SBD_RUNING_WEAPON:
					case SBD_RUNBACK_WEAPON:
					case BOTH_VADERRUN1:
					case BOTH_VADERRUN2:
					case BOTH_MENUIDLE1:
					case BOTH_PARRY_WALK:
					case BOTH_PARRY_WALK_DUAL:
					case BOTH_PARRY_WALK_STAFF:
						// Use the current legs anim as the attack anim.
						anim = pm->ps->legsAnim;
						break;
					default:;
						anim = PM_IdlePoseForsaber_anim_level();
						break;
					}
				}
				else
				{
					// 2026-11-10 (audit): holding block. The blocking code sets the pose. The calls that were here worked out a
					// blocking / idle pose and threw the result away (and the SS_BLASTER branch was the same as the else).
				}

				newmove = LS_READY;
			}

			// ----------------------------------------------------------------------
			// Ensure the saber is active before performing the chosen move.
			// ----------------------------------------------------------------------
			if (!pm->ps->SaberActive() && pm->watertype != CONTENTS_WATER)
			{
				// Turn on the saber if it's not on and we are not underwater.
				pm->ps->SaberActivate();
			}

			// Set the final saber move state.
			PM_SetSaberMove(static_cast<saberMoveName_t>(newmove));

			// If we decided to apply the anim to both torso and legs, sync legs to torso.
			if (both && pm->ps->legsAnim != pm->ps->torsoAnim)
			{
				PM_SetAnim(pm, SETANIM_LEGS, pm->ps->torsoAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}

			// ----------------------------------------------------------------------
			// Set weaponTime based on the torso anim timer, unless we are in a
			// cartwheel where attacks are handled differently.
			// ----------------------------------------------------------------------
			if (!PM_InCartwheel(pm->ps->torsoAnim))
			{
				// Can still attack during a cartwheel/arial, but here we are not in one.
				// Don't fire again until the current torso anim is done.
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
		}
	}

	// *********************************************************
	// WEAPON_FIRING
	// *********************************************************

	// We are in a firing state for the weapon.
	pm->ps->weaponstate = WEAPON_FIRING;

	if (((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) || pm->gent->NPC) &&
		!is_holding_block_button && !is_walking_and_blocking && !is_holding_block_button_and_attack)
	{// player only
		if (g_HitTracking->integer && (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
		{
			Com_Printf(S_COLOR_RED "Save the current torso anim as the saber attack sequence\n");
		}
		pm->ps->saberAttackSequence = pm->ps->torsoAnim; // Save the current torso anim as the saber attack sequence.
	}

	// If we are still in weaponTime and holding block, with enough BP force a blocking pose.
	if (pm->ps->weaponTime > 0 && (is_walking_and_blocking))
	{
		if (pm->ps->saberAnimLevel == SS_STAFF)
		{
			PM_SetAnim(pm, SETANIM_TORSO, PM_BlockingPoseForsaber_anim_levelStaff(), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if ((pm->ps->saberAnimLevel == SS_DUAL)) // SS_BLASTER (2026-10-14)
		{
			PM_SetAnim(pm, SETANIM_TORSO, PM_BlockingPoseForsaber_anim_levelDual(), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else // 2026-11-10 (audit): the "else if ((pm->ps->saberAnimLevel == SS_BLASTER))" branch here was the same code; merged
		{
			PM_SetAnim(pm, SETANIM_TORSO, PM_BlockingPoseForsaber_anim_levelSingle(), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		PM_SetSaberMove(LS_READY);
	}

	// If this entity has a fireDelay, we are not actually firing yet.
	if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
	{
		// Clear these out since we're not actually firing yet.
		pm->ps->eFlags &= ~EF_FIRING;
		pm->ps->eFlags &= ~EF_ALT_FIRING;
		return;
	}

	// ----------------------------------------------------------------------
	// Base additional time on current weaponTime.
	// ----------------------------------------------------------------------
	int add_time = pm->ps->weaponTime;

	// ----------------------------------------------------------------------
	// ALT FIRE: handle alt-fire timing and timescale/force-speed interactions.
	// ----------------------------------------------------------------------
	if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		// Generate alt-fire event.
		PM_AddEvent(EV_ALTFIRE);

		if (!add_time)
		{
			// Use weapon's alt-fire time if we have no existing weaponTime.
			add_time = weaponData[pm->ps->weapon].altFireTime;

			// Timescale adjustment for Matrix-style slow motion and force speed.
			if (g_timescale != nullptr)
			{
				if (g_timescale->value < 1.0f)
				{
					if (!MatrixMode)
					{
						// Special test for Matrix Mode (tm).
						if (pm->ps->clientNum == 0 &&
							!player_locked &&
							!PlayerAffectedByStasis() &&
							(pm->ps->forcePowersActive & (1 << FP_SPEED)))
						{
							// Player always fires at normal speed while in force speed.
							add_time *= g_timescale->value;
						}
						else if (g_entities[pm->ps->clientNum].client &&
							(pm->ps->forcePowersActive & (1 << FP_SPEED)))
						{
							// Other clients with force speed also adjust fire time by timescale.
							add_time *= g_timescale->value;
						}
					}
				}
			}
		}
	}
	// ----------------------------------------------------------------------
	// PRIMARY FIRE: handle normal fire timing and timescale/force-speed interactions.
	// ----------------------------------------------------------------------
	else
	{
		// Generate primary fire event.
		PM_AddEvent(EV_FIRE_WEAPON);

		if (!add_time)
		{
			// Use weapon's primary fire time if we have no existing weaponTime.
			add_time = weaponData[pm->ps->weapon].fireTime;

			// Timescale adjustment for Matrix-style slow motion and force speed.
			if (g_timescale != nullptr)
			{
				if (g_timescale->value < 1.0f)
				{
					if (!MatrixMode)
					{
						// Special test for Matrix Mode (tm).
						if (pm->ps->clientNum == 0 &&
							!player_locked &&
							!PlayerAffectedByStasis() &&
							(pm->ps->forcePowersActive & (1 << FP_SPEED)))
						{
							// Player always fires at normal speed while in force speed.
							add_time *= g_timescale->value;
						}
						else if (g_entities[pm->ps->clientNum].client &&
							(pm->ps->forcePowersActive & (1 << FP_SPEED)))
						{
							// Other clients with force speed also adjust fire time by timescale.
							add_time *= g_timescale->value;
						}
					}
				}
			}
		}
	}

	// ----------------------------------------------------------------------
	// NPC refire logic: NPCs may have their own refire handling and should
	// not use the standard player weaponTime logic.
	// ----------------------------------------------------------------------
	if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		if (pm->gent && pm->gent->NPC != nullptr)
		{
			// NPCs have their own refire logic; do not modify weaponTime here.
			return;
		}
	}

	// ----------------------------------------------------------------------
	// Finally, set weaponTime for the next refire, unless we are in a cartwheel
	// where attacks are handled differently.
	// ----------------------------------------------------------------------
	if (!PM_InCartwheel(pm->ps->torsoAnim))
	{
		// Can still attack during a cartwheel/arial, but here we are not in one.
		// Set weaponTime to the computed add_time.
		pm->ps->weaponTime = add_time;
	}
}

//---------------------------------------
static bool PM_DoChargedWeapons()
//---------------------------------------
{
	qboolean charging = qfalse,
		alt_fire = qfalse;

	//FIXME: make jedi aware they're being aimed at with a charged-up weapon (strafe and be evasive?)
	// If you want your weapon to be a charging weapon, just set this bit up
	switch (pm->ps->weapon)
	{
		//------------------
	case WP_BRYAR_PISTOL:
	case WP_BLASTER_PISTOL:

		// alt-fire charges the weapon
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
		{
			charging = qtrue;
			alt_fire = qtrue;
		}
		break;

		//------------------
	case WP_DISRUPTOR:

		// alt-fire charges the weapon...but due to zooming being controlled by the alt-button, the main button actually charges...but only when zoomed.
		//	lovely, eh?
		if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		{
			if (cg.zoomMode == 2)
			{
				if (pm->cmd.buttons & BUTTON_ATTACK)
				{
					charging = qtrue;
					alt_fire = qtrue; // believe it or not, it really is an alt-fire in this case!
				}
			}
		}
		else if (pm->gent && pm->gent->NPC)
		{
			if (pm->gent->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				if (pm->gent->fly_sound_debounce_time > level.time)
				{
					charging = qtrue;
					alt_fire = qtrue;
				}
			}
		}
		break;

		//------------------
	case WP_BOWCASTER:

		// main-fire charges the weapon
		if (pm->cmd.buttons & BUTTON_ATTACK)
		{
			charging = qtrue;
		}
		break;

		//------------------
	case WP_DEMP2:

		// alt-fire charges the weapon
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
		{
			charging = qtrue;
			alt_fire = qtrue;
		}
		break;

		//------------------
	case WP_ROCKET_LAUNCHER:

		// Not really a charge weapon, but we still want to delay fire until the button comes up so that we can
		//	implement our alt-fire locking stuff
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
		{
			charging = qtrue;
			alt_fire = qtrue;
		}
		break;

		//------------------
	case WP_THERMAL:
		//			FIXME: Really should have a wind-up anim for player
		//			as he holds down the fire button to throw, then play
		//			the actual throw when he lets go...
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
	default:;
	} // end switch

	// set up the appropriate weapon state based on the button that's down.
	//	Note that we ALWAYS return if charging is set ( meaning the buttons are still down )
	if (charging)
	{
		if (alt_fire)
		{
			if (pm->ps->weaponstate != WEAPON_CHARGING_ALT && pm->ps->weaponstate != WEAPON_DROPPING)
			{
				if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] <= 0)
				{
					PM_AddEvent(EV_NOAMMO);
					pm->ps->weaponTime += 500;
					return true;
				}

				// charge isn't started, so do it now
				pm->ps->weaponstate = WEAPON_CHARGING_ALT;
				pm->ps->weaponChargeTime = level.time;

				if (cg_weapons[pm->ps->weapon].altChargeSound)
				{
					G_SoundOnEnt(pm->gent, CHAN_WEAPON, weaponData[pm->ps->weapon].altChargeSnd);
				}
			}
		}
		else
		{
			if (pm->ps->weaponstate != WEAPON_CHARGING && pm->ps->weaponstate != WEAPON_DROPPING)
			{
				if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] <= 0)
				{
					PM_AddEvent(EV_NOAMMO);
					pm->ps->weaponTime += 500;
					return true;
				}

				// charge isn't started, so do it now
				pm->ps->weaponstate = WEAPON_CHARGING;
				pm->ps->weaponChargeTime = level.time;

				if (cg_weapons[pm->ps->weapon].chargeSound && pm->gent && !pm->gent->NPC)
					// HACK: !NPC mostly for bowcaster and weequay
				{
					G_SoundOnEnt(pm->gent, CHAN_WEAPON, weaponData[pm->ps->weapon].chargeSnd);
				}
			}
		}

		return true; // short-circuit rest of weapon code
	}

	// Only charging weapons should be able to set these states...so....
	//	let's see which fire mode we need to set up now that the buttons are up
	if (pm->ps->weaponstate == WEAPON_CHARGING)
	{
		// weapon has a charge, so let us do an attack
		// dumb, but since we shoot a charged weapon on button-up, we need to repress this button for now
		pm->cmd.buttons |= BUTTON_ATTACK;
		pm->ps->eFlags |= EF_FIRING;
	}
	else if (pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		// weapon has a charge, so let us do an alt-attack
		// dumb, but since we shoot a charged weapon on button-up, we need to repress this button for now
		pm->cmd.buttons |= BUTTON_ALT_ATTACK;
		pm->ps->eFlags |= EF_FIRING | EF_ALT_FIRING;
	}

	return false; // continue with the rest of the weapon code
}

// Specific weapons can opt to modify the ammo usage based on charges, otherwise if no special case code
//	is handled below, regular ammo usage will happen
//---------------------------------------
static int PM_DoChargingAmmoUsage(int* amount)
//---------------------------------------
{
	int count = 0;

	if (pm->ps->weapon == WP_BOWCASTER && !(pm->cmd.buttons & BUTTON_ALT_ATTACK))
	{
		// this code is duplicated ( I know, I know ) in G_weapon.cpp for the bowcaster alt-fire
		count = (level.time - pm->ps->weaponChargeTime) / BOWCASTER_CHARGE_UNIT;

		if (count < 1)
		{
			count = 1;
		}
		else if (count > 5)
		{
			count = 5;
		}

		if (!(count & 1))
		{
			// if we aren't odd, knock us down a level
			count--;
		}

		// Only bother with these checks if we don't have infinite ammo
		if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] != -1)
		{
			const int dif = pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] - *amount * count;

			// If we have enough ammo to do the full charged shot, we are ok
			if (dif < 0)
			{
				// we are not ok, so hack our chargetime and ammo usage, note that DIF is going to be negative
				count += floor(dif / static_cast<float>(*amount));

				if (count < 1)
				{
					count = 1;
				}

				// now get a real chargeTime so the duplicated code in g_weapon doesn't get freaked
				pm->ps->weaponChargeTime = level.time - count * BOWCASTER_CHARGE_UNIT;
			}
		}

		// now that count is cool, get the real ammo usage
		*amount *= count;
	}
	else if (pm->ps->weapon == WP_BRYAR_PISTOL && pm->cmd.buttons & BUTTON_ALT_ATTACK
		|| pm->ps->weapon == WP_BLASTER_PISTOL && pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		// this code is duplicated ( I know, I know ) in G_weapon.cpp for the bryar alt-fire
		count = (level.time - pm->ps->weaponChargeTime) / BRYAR_CHARGE_UNIT;

		if (count < 1)
		{
			count = 1;
		}
		else if (count > 5)
		{
			count = 5;
		}

		// Only bother with these checks if we don't have infinite ammo
		if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] != -1)
		{
			const int dif = pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] - *amount * count;

			// If we have enough ammo to do the full charged shot, we are ok
			if (dif < 0)
			{
				// we are not ok, so hack our chargetime and ammo usage, note that DIF is going to be negative
				count += floor(dif / static_cast<float>(*amount));

				if (count < 1)
				{
					count = 1;
				}

				// now get a real chargeTime so the duplicated code in g_weapon doesn't get freaked
				pm->ps->weaponChargeTime = level.time - count * BRYAR_CHARGE_UNIT;
			}
		}

		// now that count is cool, get the real ammo usage
		*amount *= count;
	}
	else if (pm->ps->weapon == WP_DEMP2 && pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		// this code is duplicated ( I know, I know ) in G_weapon.cpp for the demp2 alt-fire
		count = (level.time - pm->ps->weaponChargeTime) / DEMP2_CHARGE_UNIT;

		if (count < 1)
		{
			count = 1;
		}
		else if (count > 3)
		{
			count = 3;
		}

		// Only bother with these checks if we don't have infinite ammo
		if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] != -1)
		{
			const int dif = pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] - *amount * count;

			// If we have enough ammo to do the full charged shot, we are ok
			if (dif < 0)
			{
				// we are not ok, so hack our chargetime and ammo usage, note that DIF is going to be negative
				count += floor(dif / static_cast<float>(*amount));

				if (count < 1)
				{
					count = 1;
				}

				// now get a real chargeTime so the duplicated code in g_weapon doesn't get freaked
				pm->ps->weaponChargeTime = level.time - count * DEMP2_CHARGE_UNIT;
			}
		}

		// now that count is cool, get the real ammo usage
		*amount *= count;

		// this is an after-thought.  should probably re-write the function to do this naturally.
		if (*amount > pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex])
		{
			*amount = pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex];
		}
	}
	else if (pm->ps->weapon == WP_DISRUPTOR && pm->cmd.buttons & BUTTON_ALT_ATTACK)
		// BUTTON_ATTACK will have been mapped to BUTTON_ALT_ATTACK if we are zoomed
	{
		// this code is duplicated ( I know, I know ) in G_weapon.cpp for the disruptor alt-fire
		count = (level.time - pm->ps->weaponChargeTime) / DISRUPTOR_CHARGE_UNIT;

		if (count < 1)
		{
			count = 1;
		}
		else if (count > 10)
		{
			count = 10;
		}

		// Only bother with these checks if we don't have infinite ammo
		if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] != -1)
		{
			const int dif = pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] - *amount * count;

			// If we have enough ammo to do the full charged shot, we are ok
			if (dif < 0)
			{
				// we are not ok, so hack our chargetime and ammo usage, note that DIF is going to be negative
				count += floor(dif / static_cast<float>(*amount));

				if (count < 1)
				{
					count = 1;
				}

				// now get a real chargeTime so the duplicated code in g_weapon doesn't get freaked
				pm->ps->weaponChargeTime = level.time - count * DISRUPTOR_CHARGE_UNIT;
			}
		}

		// now that count is cool, get the real ammo usage
		*amount *= count;

		// this is an after-thought.  should probably re-write the function to do this naturally.
		if (*amount > pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex])
		{
			*amount = pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex];
		}
	}

	return count;
}

qboolean PM_DroidMelee(const int npc_class)
{
	if (npc_class == CLASS_PROBE
		|| npc_class == CLASS_SEEKER
		|| npc_class == CLASS_INTERROGATOR
		|| npc_class == CLASS_SENTRY
		|| npc_class == CLASS_REMOTE)
	{
		return qtrue;
	}
	return qfalse;
}

static void PM_WeaponWampa()
{
	// make weapon function
	if (pm->ps->weaponTime > 0)
	{
		pm->ps->weaponTime -= pml.msec;
		if (pm->ps->weaponTime <= 0)
		{
			pm->ps->weaponTime = 0;
		}
	}

	// check for weapon change
	// can't change if weapon is firing, but can change again if lowering or raising
	if (pm->ps->weaponTime <= 0 || pm->ps->weaponstate != WEAPON_FIRING)
	{
		if (pm->ps->weapon != pm->cmd.weapon)
		{
			PM_BeginWeaponChange(pm->cmd.weapon);
		}
	}

	if (pm->ps->weaponTime > 0)
	{
		return;
	}

	// change weapon if time
	if (pm->ps->weaponstate == WEAPON_DROPPING)
	{
		PM_FinishWeaponChange();
		return;
	}

	if (pm->ps->weapon == WP_SABER
		&& pm->cmd.buttons & BUTTON_ATTACK
		&& pm->ps->torsoAnim == BOTH_HANG_IDLE)
	{
		pm->ps->SaberActivate();
		if (pm->ps->dualSabers && pm->gent->weaponModel[1] == -1)
		{
			G_RemoveHolsterModels(pm->gent);
			WP_SaberAddG2SaberModels(pm->gent, qtrue);
		}
		pm->ps->SaberActivateTrail(150);
		PM_SetAnim(pm, SETANIM_BOTH, BOTH_HANG_ATTACK, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		pm->ps->weaponstate = WEAPON_FIRING;
		pm->ps->saberBlocked = BLOCKED_NONE;
		pm->ps->saberMove = LS_READY;
		pm->ps->saberMoveNext = LS_NONE;
	}
	else if (pm->ps->torsoAnim == BOTH_HANG_IDLE)
	{
		pm->ps->SaberDeactivateTrail(0);
		pm->ps->weaponstate = WEAPON_READY;
		pm->ps->saberMove = LS_READY;
		pm->ps->saberMoveNext = LS_NONE;
	}
}

static qboolean PM_MercIsGunner()
{
	switch (pm->ps->weapon)
	{
	case WP_BLASTER_PISTOL:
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
		//case WP_CONCUSSION:
	case WP_STUN_BATON:
	case WP_BRYAR_PISTOL:
	case WP_TUSKEN_RIFLE:
	case WP_SBD_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

/*
==============
PM_Weapon

Generates weapon events and modifes the weapon counter
==============
*/
static void PM_Weapon(void)
{
	PM_GunStanceUpdate(); // is he in a gun stance this move? (g_gunStance) (MD9 PR #27)
	int add_time = 0, amount = 0, true_count = 1;
	qboolean delayed_fire = qfalse;

	// Defensive: ensure pm and pm->ps exist before any dereference.
	if (!pm || !pm->ps)
	{
		return;
	}

	// Defensive: ensure gent exists before any gent-based logic.
	if (!pm->gent)
	{
		return;
	}

	if (pm->ps->eFlags & EF_HELD_BY_WAMPA)
	{
		PM_WeaponWampa();
		return;
	}
	if (pm->ps->eFlags & EF_FORCE_DRAINED)
	{
		//being drained
		return;
	}
	if (pm->ps->forcePowersActive & 1 << FP_DRAIN
		&& pm->ps->forceDrainentity_num < ENTITYNUM_WORLD)
	{
		//draining
		return;
	}
	if (pm->ps->weapon == WP_SABER && (cg.zoomMode == 3 || !cg.zoomMode || pm->ps->clientNum)) // WP_LIGHTSABER
	{
		// Separate logic for lightsaber, but not for player when zoomed
		PM_WeaponLightsaber();
		if (pm->gent && pm->gent->client && pm->ps->saber[0].Active() && pm->ps->saberInFlight)
		{
			//FIXME: put saberTrail in playerState
			if (pm->gent->client->ps.saberEntityState == SES_RETURNING)
			{
				//turn off the saber trail
				pm->gent->client->ps.SaberDeactivateTrail(75);
			}
			else
			{
				//turn on the saber trail
				pm->gent->client->ps.SaberActivateTrail(150);
			}
		}
		return;
	}

	// A kick with a gun (or any non-saber weapon) sets saberMove to LS_KICK_*, but only PM_WeaponLightsaber ever
	// moves a saberMove on, so it stayed a kick after the anim ended and blocked the dash/roll (IsPressingDashButton,
	// ForceSpeedDash), further kicks and the air dash until a weapon change. Clear it once the kick anim is over.
	if (pm->ps->weapon != WP_SABER
		&& PM_KickMove(pm->ps->saberMove)
		&& !PM_KickingAnim(pm->ps->legsAnim)
		&& !PM_KickingAnim(pm->ps->torsoAnim))
	{
		pm->ps->saberMove = LS_NONE;
	}

	if (PM_InKnockDown(pm->ps) || PM_InRoll(pm->ps))
	{
		//in knockdown
		if (pm->ps->weaponTime > 0)
		{
			pm->ps->weaponTime -= pml.msec;
			if (pm->ps->weaponTime <= 0)
			{
				pm->ps->weaponTime = 0;
			}
		}
		return;
	}

	if (pm->gent && pm->gent->client)
	{
		if (pm->gent->client->fireDelay > 0)
		{
			//FIXME: this is going to fire off one frame before you expect, actually
			pm->gent->client->fireDelay -= pml.msec;
			if (pm->gent->client->fireDelay <= 0)
			{
				//just finished delay timer
				if (pm->ps->clientNum && pm->ps->weapon == WP_ROCKET_LAUNCHER)
				{
					G_SoundOnEnt(pm->gent, CHAN_WEAPON, "sound/weapons/rocket/lock.wav");
					pm->cmd.buttons |= BUTTON_ALT_ATTACK;
				}
				pm->gent->client->fireDelay = 0;
				delayed_fire = qtrue;
				if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
					&& pm->ps->weapon == WP_THERMAL
					&& pm->gent->alt_fire)
				{
					pm->cmd.buttons |= BUTTON_ALT_ATTACK;
				}
			}
			else
			{
				if (pm->ps->clientNum && pm->ps->weapon == WP_ROCKET_LAUNCHER && Q_irand(0, 1))
				{
					G_SoundOnEnt(pm->gent, CHAN_WEAPON, "sound/weapons/rocket/tick.wav");
				}
			}
		}
	}

	// don't allow attack until all buttons are up
	if (pm->ps->pm_flags & PMF_RESPAWNED)
	{
		return;
	}

	// check for dead player
	if (pm->ps->stats[STAT_HEALTH] <= 0)
	{
		if (pm->gent && pm->gent->client)
		{
			pm->ps->weapon = WP_NONE;
		}

		if (pm->gent)
		{
			pm->gent->s.loopSound = 0;
		}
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
			return;
		}

		if (pm->cmd.buttons & BUTTON_KICK && pm->ps->communicatingflags & 1 << CF_KICKING
			&& pm->gent->client->NPC_class != CLASS_DROIDEKA)
		{
			//allow them to do the kick now!
			if (PM_CheckKickAttack()) //trying to do a kick
			{
				//allow them to do the kick now!
				pm->ps->weaponTime = 0;
				PM_MeleeKickForConditions();
				return;
			}
		}
	}

	// check for weapon change
	// can't change if weapon is firing, but can change again if lowering or raising
	if ((pm->ps->weaponTime <= 0 || pm->ps->weaponstate != WEAPON_FIRING) && pm->ps->weaponstate !=
		WEAPON_CHARGING_ALT && pm->ps->weaponstate != WEAPON_CHARGING)
	{
		if (pm->ps->weapon != pm->cmd.weapon && (!pm->ps->viewEntity || pm->ps->viewEntity >= ENTITYNUM_WORLD) && !
			PM_DoChargedWeapons())
		{
			PM_BeginWeaponChange(pm->cmd.weapon);
		}
	}

	if (pm->ps->weaponTime > 0)
	{
		return;
	}

	// change weapon if time
	if (pm->ps->weaponstate == WEAPON_DROPPING)
	{
		PM_FinishWeaponChange();
		return;
	}

	if (pm->ps->weapon == WP_NONE)
	{
		return;
	}

	if (pm->ps->weaponstate == WEAPON_RAISING)
	{
		//Just selected the weapon
		pm->ps->weaponstate = WEAPON_IDLE;

		if (pm->gent && (pm->gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent)))
		{
			if (pm->gent->client->NPC_class == CLASS_SITHLORD)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND9, SETANIM_FLAG_NORMAL);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
			}
		}
		else
		{
			switch (pm->ps->weapon)
			{
			case WP_BLASTER_PISTOL:
			case WP_BRYAR_PISTOL:
				if (pm->gent
					&& pm->gent->weaponModel[1] > 0)
				{
					//dual pistols
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_DUELPISTOL_STAND, SETANIM_FLAG_NORMAL);
				}
				else
				{
					//single pistol
					PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
				}
				break;

			case WP_SBD_PISTOL: //SBD WEAPON
				PM_SetAnim(pm, SETANIM_TORSO, SBD_WEAPON_STANDING, SETANIM_FLAG_NORMAL);
				break;

			case WP_ROCKET_LAUNCHER:
				PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
				break;
			case WP_DROIDEKA:
				if (pm->gent && pm->gent->weaponModel[1] > 0)
				{
					//dual pistols
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
				}
				else
				{
					//single pistol
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2, SETANIM_FLAG_NORMAL);
				}
				break;
			default:
				PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
				break;
			}
		}
		return;
	}

	if (pm->gent)
	{
		//ready to throw thermal again, add it
		if (pm->ps->weapon == WP_THERMAL
			&& pm->gent->weaponModel[0] == -1)
		{
			//add the thermal model back in our hand
			// remove anything if we have anything already
			G_RemoveWeaponModels(pm->gent);
			if (weaponData[pm->ps->weapon].weaponMdl[0])
			{
				//might be NONE, so check if it has a model
				G_CreateG2AttachedWeaponModel(pm->gent, weaponData[pm->ps->weapon].weaponMdl,
					pm->gent->handRBolt, 0);
				//make it sound like we took another one out from... uh.. somewhere...
				if (cg.time > 0)
				{
					//this way we don't get that annoying change weapon sound every time a map starts
					PM_AddEvent(EV_CHANGE_WEAPON);
				}
			}
		}
	}

	if (!delayed_fire)
	{
		//didn't just finish a fire delay
		if (PM_DoChargedWeapons())
		{
			return;
		}

		if (pm->gent && pm->gent->client)
		{
			const qboolean is_player = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

			if (!pm->gent->client->fireDelay
				&& is_player
				&& pm->ps->weapon == WP_THERMAL
				&& (pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
			{
				//delay the actual firing of the missile until the anim has played some
				if (PM_StandingAnim(pm->ps->legsAnim) || pm->ps->legsAnim == BOTH_THERMAL_READY)
				{
					PM_SetAnim(pm, SETANIM_LEGS, BOTH_THERMAL_THROW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_THERMAL_THROW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);

				pm->gent->client->fireDelay = 300;
				pm->ps->weaponstate = WEAPON_FIRING;
				pm->gent->alt_fire = static_cast<qboolean>(pm->cmd.buttons & BUTTON_ALT_ATTACK);
				return;
			}

			if (!pm->gent->client->fireDelay
				&& is_player
				&& PM_WeponFatiguedAnim(pm->gent->client->ps.torsoAnim)
				&& PM_MercIsGunner()
				&& (pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
			{
				//delay the actual firing of the missile until the anim has played some
				pm->gent->client->fireDelay = 200;
				pm->ps->weaponstate = WEAPON_FIRING;
				pm->gent->alt_fire = static_cast<qboolean>(pm->cmd.buttons & BUTTON_ALT_ATTACK);
				return;
			}
		}
	}

	if (!delayed_fire)
	{
		if (pm->ps->weapon == WP_MELEE && (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
		{
			//melee
			if ((pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)) != (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
			{
				//not holding both buttons
				if (pm->cmd.buttons & BUTTON_ATTACK && pm->ps->pm_flags & PMF_ATTACK_HELD)
				{
					//held button
					//clear it
					pm->cmd.buttons &= ~BUTTON_ATTACK;
				}
				if (pm->cmd.buttons & BUTTON_ALT_ATTACK && pm->ps->pm_flags & PMF_ALT_ATTACK_HELD)
				{
					//held button
					//clear it
					pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
				}
			}
		}
		// check for fire
		if (!(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
		{
			pm->ps->weaponTime = 0;

			if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
			{
				//Still firing
				pm->ps->weaponstate = WEAPON_FIRING;
			}
			else if (pm->ps->weaponstate != WEAPON_READY)
			{
				if (!pm->gent || !pm->gent->NPC || pm->gent->attackDebounceTime < level.time)
				{
					pm->ps->weaponstate = WEAPON_IDLE;
				}
			}

			if (pm->ps->weapon == WP_MELEE
				&& (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
				&& PM_KickMove(pm->ps->saberMove))
			{
				//melee, not attacking, clear move
				pm->ps->saberMove = LS_NONE;
			}
			return;
		}

		if (pm->gent->s.m_iVehicleNum != 0
			|| PM_GunStanceOn() && PM_GunStanceClip(pm_gunStanceCls, GUNCLIP_ATTACK) >= 0)
		{
			// No Anims if on Veh / a gun stance: the set's whole-body shot, PM_GunStance; a class without one - grenades -
			// keeps Raven's throw clips (MD9 PR #27). (SJE, Jace 2026-12-04: shooting out of an aimed weapon gait plays the
			// fire anim as before - MD9 keeps the gait clip on the upper body, DH 2026-11-29)
		}

		// start the animation even if out of ammo
		else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			if (pm->gent->client->moveType == MT_FLYSWIM)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK2,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK1,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
			}
		}
		else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_HAZARD_TROOPER)
		{
			// Kneel attack
			//--------------
			if (pm->cmd.upmove == -127)
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_KNEELATTACK,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK1,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
			}

			// Standing attack
			//-----------------
		}
		else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_ASSASSIN_DROID)
		{
			// Crouched Attack
			if (PM_CrouchAnim(pm->gent->client->ps.legsAnim))
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK2,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLDLESS);
			}

			// Standing Attack
			//-----------------
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK3,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLDLESS);
			}
		}
		else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_DROIDEKA)
		{
			// Crouched Attack
			if (PM_CrouchAnim(pm->gent->client->ps.legsAnim))
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK1,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLDLESS);
			}

			// Standing Attack
			//-----------------
			else
			{
				if (pm->gent && pm->gent->weaponModel[1] > 0)
				{
					//dual pistols
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				}
				else
				{
					//single pistol
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				}
			}
		}
		else
		{ // Attacking / firing
			switch (pm->ps->weapon)
			{
			case WP_BRYAR_PISTOL:
			case WP_BLASTER_PISTOL:
			case WP_JAWA:
				if (pm->gent && pm->gent->weaponModel[1] > 0)
				{
					//dual pistols
					if (pm->gent && pm->gent->client &&
						(pm->gent->client->NPC_class == CLASS_REBORN ||
							pm->gent->client->NPC_class == CLASS_BOBAFETT ||
							pm->gent->client->NPC_class == CLASS_MANDO))
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUNSIT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
					}
				}
				else
				{//single pistol
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				}
				break;

			case WP_SBD_PISTOL: //SBD WEAPON
				PM_SetAnim(pm, SETANIM_TORSO, SBD_WEAPON_OUT_STANDING,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				break;

			case WP_DROIDEKA: //1-handed
				if (pm->gent && pm->gent->weaponModel[1] > 0)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				}
				else
				{
					//single pistol
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK2,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				}
				break;

			case WP_MELEE:

				// since there's no RACE_BOTS, I listed all the droids that have might have melee attacks - dmv
				if (pm->gent && pm->gent->client)
				{
					if (PM_DroidMelee(pm->gent->client->NPC_class))
					{
						if (rand() & 1)
						{
							PM_SetAnim(pm, SETANIM_BOTH, BOTH_MELEE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_BOTH, BOTH_MELEE2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
					else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
					{
						if (rand() & 1)
						{
							PM_SetAnim(pm, SETANIM_BOTH, BOTH_A7_KICK_L, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_BOTH, BOTH_A7_KICK_R, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
					else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_WOOKIE)
					{
						if (rand() & 1)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_WOOKIE_SLAP,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_MELEEUP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
					else
					{
						int anim = -1;
						if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
						{
							if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
							{
								if (pm->cmd.buttons & BUTTON_ATTACK)
								{
									PM_TryGrab();
								}
								else if (!(pm->ps->pm_flags & PMF_ALT_ATTACK_HELD) &&
									pm->ps->communicatingflags & 1 << CF_KICKING
									&& pm->gent->client->NPC_class != CLASS_DROIDEKA)
								{
									PM_CheckKick();
								}
							}
							else if (pm->cmd.buttons & BUTTON_KICK && pm->ps->communicatingflags & 1 << CF_KICKING
								&& pm->gent->client->NPC_class != CLASS_DROIDEKA)
							{
								PM_MeleeKickForConditions();
							}
							else if (!(pm->ps->pm_flags & PMF_ATTACK_HELD))
							{
								anim = PM_PickAnim(pm->gent, BOTH_MELEE1, BOTH_MELEE2);
							}
						}
						else
						{
							anim = PM_PickAnim(pm->gent, BOTH_MELEE1, BOTH_MELEE2);
						}
						if (anim != -1)
						{
							if (VectorCompare(pm->ps->velocity, vec3_origin) && pm->cmd.upmove >= 0)
							{
								PM_SetAnim(pm, SETANIM_BOTH, anim,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, anim,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
							}
						}
					}
				}
				break;

			case WP_TUSKEN_RIFLE:
				if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
				{
					//shoot
					//in alt-fire, sniper mode
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					//melee
					const int anim = PM_PickAnim(pm->gent, BOTH_TUSKENATTACK1, BOTH_TUSKENATTACK3); // Rifle
					if (VectorCompare(pm->ps->velocity, vec3_origin) && pm->cmd.upmove >= 0)
					{
						PM_SetAnim(pm, SETANIM_BOTH, anim,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, anim,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
					}
				}
				break;

			case WP_TUSKEN_STAFF:

				if (pm->gent && pm->gent->client)
				{
					int anim = 0;
					int flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART;
					if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
					{
						//player
						if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
						{
							if (pm->cmd.buttons & BUTTON_ATTACK)
							{
								anim = BOTH_TUSKENATTACK3;
							}
							else
							{
								anim = BOTH_TUSKENATTACK2;
							}
						}
						else
						{
							anim = BOTH_TUSKENATTACK1;
						}
					}
					else
					{
						// npc
						if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
						{
							anim = BOTH_TUSKENLUNGE1;
							if (pm->ps->torsoAnimTimer > 0)
							{
								flags &= ~SETANIM_FLAG_RESTART;
							}
						}
						else
						{
							anim = PM_PickAnim(pm->gent, BOTH_TUSKENATTACK1, BOTH_TUSKENATTACK3);
						}
					}
					if (VectorCompare(pm->ps->velocity, vec3_origin) && pm->cmd.upmove >= 0)
					{
						PM_SetAnim(pm, SETANIM_BOTH, anim, flags, 0);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, anim, flags, 0);
					}
				}
				break;

			case WP_NOGHRI_STICK:

				if (pm->gent && pm->gent->client)
				{
					int anim = 0;
					if (pm->cmd.buttons & BUTTON_ATTACK)
					{
						anim = BOTH_ATTACK3;
					}
					else
					{
						anim = PM_PickAnim(pm->gent, BOTH_TUSKENATTACK1, BOTH_TUSKENATTACK3);
					}
					if ((anim != BOTH_ATTACK3 && anim != BOTH_ATTACK3_BDROID) && VectorCompare(pm->ps->velocity, vec3_origin) && pm->cmd.upmove >= 0)
					{
						PM_SetAnim(pm, SETANIM_BOTH, anim,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, anim,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
					}
				}
				break;

			case WP_STUN_BATON:
			case WP_BLASTER:
			case WP_BOWCASTER:
			case WP_DEMP2:
			case WP_FLECHETTE:
			case WP_REPEATER:
			case WP_Z6_ROTARY_CANNON:
			case WP_CONCUSSION:
			case WP_ROCKET_LAUNCHER:
			case WP_DISRUPTOR:
				if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
				{
					if (pm->gent->alt_fire)
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
					}
				}
				else
				{
					if (pm->gent->alt_fire || pm->gent->client->NPC_class == CLASS_BATTLEDROID)
					{ //alt fire
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);// from hip
					}
					else
					{ //normal fire
						if (cg.renderingThirdPerson)
						{ //third person
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD); // from shoulder
						}
						else
						{ // first person
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
						}
					}
				}
				break;

			case WP_BOT_LASER:
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK1,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				break;

			case WP_THERMAL:
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					if (PM_StandingAnim(pm->ps->legsAnim))
					{
						PM_SetAnim(pm, SETANIM_LEGS, BOTH_ATTACK10, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK10,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				}
				else
				{
					if (BG_AllowThirdPersonSpecialMove(pm->ps))
					{
						if (PM_StandingAnim(pm->ps->legsAnim) || pm->ps->legsAnim == BOTH_THERMAL_READY)
						{
							PM_SetAnim(pm, SETANIM_LEGS, BOTH_THERMAL_THROW,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_THERMAL_THROW,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //|SETANIM_FLAG_RESTART
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK2,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
					}
				}
				break;

			case WP_EMPLACED_GUN:
				// Guess we don't play an attack animation?  Maybe we should have a custom one??
				break;

			case WP_NONE:
				// no anim
				break;

			case WP_TRIP_MINE:
			case WP_DET_PACK:
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK11,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				break;

			default: //2-handed heavy weapon
				if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK3,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
				}
				else
				{
					if (cg.renderingThirdPerson)
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK4,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
					}
				}
				break;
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

	if (pm->ps->weaponstate == WEAPON_CHARGING || pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		// charging weapons may want to do their own ammo logic.
		true_count = PM_DoChargingAmmoUsage(&amount);
	}

	pm->ps->weaponstate = WEAPON_FIRING;

	// take an ammo away if not infinite
	if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] != -1)
	{
		// enough energy to fire this weapon?
		if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] - amount >= 0)
		{
			pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] -= amount;
		}
		else // Not enough energy
		{
			if (!(pm->ps->eFlags & EF_LOCKED_TO_WEAPON))
			{
				// Switch weapons
				PM_AddEvent(EV_NOAMMO);
				pm->ps->weaponTime += 500;
			}
			return;
		}
	}

	if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
	{
		//FIXME: this is going to fire off one frame before you expect, actually
		// Clear these out since we're not actually firing yet
		pm->ps->eFlags &= ~EF_FIRING;
		pm->ps->eFlags &= ~EF_ALT_FIRING;
		return;
	}

	if (pm->gent)
	{
		// a fire event follows (for PM_GunStance: NPCs leave this function before ps.lastShotTime is set)
		pm_gunShotEnt = pm->gent->s.number;
		pm_gunShotTime = level.time;
	}
	if (pm->ps->weapon == WP_EMPLACED_GUN)
	{
		if (pm->gent
			&& pm->gent->owner
			&& pm->gent->owner->e_UseFunc == useF_eweb_use)
		{
			//eweb always shoots alt-fire, for proper effects and sounds
			PM_AddEvent(EV_ALTFIRE);
			add_time = weaponData[pm->ps->weapon].altFireTime;
		}
		else
		{
			//emplaced gun always shoots normal fire
			PM_AddEvent(EV_FIRE_WEAPON);
			add_time = weaponData[pm->ps->weapon].fireTime;
		}
	}
	else if (pm->ps->weapon == WP_MELEE && pm->ps->clientNum >= MAX_CLIENTS
		|| pm->ps->weapon == WP_TUSKEN_STAFF
		|| pm->ps->weapon == WP_TUSKEN_RIFLE && !(pm->cmd.buttons & BUTTON_ALT_ATTACK))
	{
		PM_AddEvent(EV_FIRE_WEAPON);
		add_time = pm->ps->torsoAnimTimer;
	}
	else if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		PM_AddEvent(EV_ALTFIRE);
		add_time = weaponData[pm->ps->weapon].altFireTime;
		if (pm->ps->weapon == WP_THERMAL)
		{
			//threw our thermal
			if (pm->gent)
			{
				// remove the thermal model if we had it.
				G_RemoveWeaponModels(pm->gent);
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPCs need to know when to put the thermal back in their hand
					pm->ps->weaponTime = pm->ps->torsoAnimTimer - 500;
				}
			}
		}
	}
	else
	{
		if (pm->ps->clientNum //NPC
			&& !PM_ControlledByPlayer() //not under player control
			&& pm->ps->weapon == WP_THERMAL //using thermals
			&& pm->ps->torsoAnim != BOTH_ATTACK10) //not in the throw anim
		{
			//oops, got knocked out of the anim, don't throw the thermal
			return;
		}
		PM_AddEvent(EV_FIRE_WEAPON);
		add_time = weaponData[pm->ps->weapon].fireTime;

		switch (pm->ps->weapon)
		{
		case WP_MELEE:
			if (pm->ps->forcePowerLevel[FP_SABER_OFFENSE] <= 1)
			{
				add_time *= 1.2;
			}
			else if (pm->ps->forcePowerLevel[FP_SABER_OFFENSE] == 3)
			{
				add_time *= 0.85;
			}

			if (pm->ps->forcePowersActive & 1 << FP_SPEED && pm->ps->forcePowerLevel[FP_SPEED] > 1)
			{
				add_time *= 0.5; //speed punching bonus
			}
			break;
		case WP_REPEATER:
		case WP_Z6_ROTARY_CANNON:
			// repeater is supposed to do smoke after sustained bursts
			pm->ps->weaponShotCount++;
			break;
		case WP_BOWCASTER:
			add_time *= true_count < 3 ? 0.35f : 1.0f;
			// if you only did a small charge shot with the bowcaster, use less time between shots
			break;
		case WP_THERMAL:
			if (pm->gent)
			{
				// remove the thermal model if we had it.
				G_RemoveWeaponModels(pm->gent);
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPCs need to know when to put the thermal back in their hand
					pm->ps->weaponTime = pm->ps->torsoAnimTimer - 500;
				}
			}
			break;
		default:;
		}
	}

	if (!PM_ControlledByPlayer())
	{
		if (pm->gent && pm->gent->NPC != nullptr)
		{
			//NPCs have their own refire logic
			return;
		}
	}

	if (g_timescale != nullptr)
	{
		if (g_timescale->value < 1.0f)
		{
			if (!MatrixMode)
			{
				//Special test for Matrix Mode (tm)
				if (pm->ps->clientNum == 0 && !player_locked && !PlayerAffectedByStasis() && pm->ps->
					forcePowersActive & 1 << FP_SPEED /*|| pm->ps->forcePowersActive & (1 << FP_RAGE)*/)
				{
					//player always fires at normal speed
					add_time *= g_timescale->value;
				}
				else if (g_entities[pm->ps->clientNum].client
					&& pm->ps->forcePowersActive & 1 << FP_SPEED)
				{
					add_time *= g_timescale->value;
				}
			}
		}
	}

	pm->ps->weaponTime += add_time;
	pm->ps->lastShotTime = level.time; //so we know when the last time we fired our gun is

	// HACK!!!!!
	if (pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] <= 0)
	{
		if (pm->ps->weapon == WP_THERMAL || pm->ps->weapon == WP_TRIP_MINE)
		{
			// because these weapons have the ammo attached to the hand, we should switch weapons when the last one is thrown, otherwise it will look silly
			//	NOTE: could also switch to an empty had version, but was told we aren't getting any new models at this point
			CG_OutOfAmmoChange();
			PM_SetAnim(pm, SETANIM_TORSO, TORSO_DROPWEAP1 + 2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			// hack weapon down!
			pm->ps->weaponTime = 50;
		}
	}
}

/*
==============
PM_VehicleWeapon

Generates weapon events and modifies the weapon counter
==============
*/
static void PM_VehicleWeapon()
{
	int add_time = 0;
	qboolean delayed_fire = qfalse;

	if (pm->ps->weapon == WP_NONE)
	{
		return;
	}

	if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
	{
		//FIXME: this is going to fire off one frame before you expect, actually
		pm->gent->client->fireDelay -= pml.msec;
		if (pm->gent->client->fireDelay <= 0)
		{
			//just finished delay timer
			if (pm->ps->clientNum && pm->ps->weapon == WP_ROCKET_LAUNCHER)
			{
				G_SoundOnEnt(pm->gent, CHAN_WEAPON, "sound/weapons/rocket/lock.wav");
				pm->cmd.buttons |= BUTTON_ALT_ATTACK;
			}
			pm->gent->client->fireDelay = 0;
			delayed_fire = qtrue;
		}
		else
		{
			if (pm->ps->clientNum && pm->ps->weapon == WP_ROCKET_LAUNCHER && Q_irand(0, 1))
			{
				G_SoundOnEnt(pm->gent, CHAN_WEAPON, "sound/weapons/rocket/tick.wav");
			}
		}
	}

	// don't allow attack until all buttons are up
	if (pm->ps->pm_flags & PMF_RESPAWNED)
	{
		return;
	}

	// check for dead player
	if (pm->ps->stats[STAT_HEALTH] <= 0)
	{
		if (pm->gent)
		{
			pm->gent->s.loopSound = 0;
		}
		return;
	}

	// make weapon function
	if (pm->ps->weaponTime > 0)
	{
		pm->ps->weaponTime -= pml.msec;
		if (pm->ps->weaponTime <= 0)
		{
			pm->ps->weaponTime = 0;
		}
	}

	if (pm->ps->weaponTime > 0)
	{
		return;
	}

	// change weapon if time
	if (pm->ps->weaponstate == WEAPON_DROPPING)
	{
		PM_FinishWeaponChange();
		return;
	}

	if (PM_DoChargedWeapons())
	{
		// In some cases the charged weapon code may want us to short circuit the rest of the firing code
		return;
	}

	if (!delayed_fire)
	{
		// check for fire
		if (!(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
		{
			pm->ps->weaponTime = 0;

			if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
			{
				//Still firing
				pm->ps->weaponstate = WEAPON_FIRING;
			}
			else if (pm->ps->weaponstate != WEAPON_READY)
			{
				if (!pm->gent || !pm->gent->NPC || pm->gent->attackDebounceTime < level.time)
				{
					pm->ps->weaponstate = WEAPON_IDLE;
				}
			}

			return;
		}
	}

	pm->ps->weaponstate = WEAPON_FIRING;

	if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
	{
		//FIXME: this is going to fire off one frame before you expect, actually
		// Clear these out since we're not actually firing yet
		pm->ps->eFlags &= ~EF_FIRING;
		pm->ps->eFlags &= ~EF_ALT_FIRING;
		return;
	}

	if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		PM_AddEvent(EV_ALTFIRE);
	}
	else
	{
		PM_AddEvent(EV_FIRE_WEAPON);
	}

	if (g_timescale != nullptr)
	{
		if (g_timescale->value < 1.0f)
		{
			if (!MatrixMode)
			{
				//Special test for Matrix Mode (tm)
				if (pm->ps->clientNum == 0 && !player_locked && !PlayerAffectedByStasis() && pm->ps->
					forcePowersActive & 1 << FP_SPEED /*|| pm->ps->forcePowersActive & (1 << FP_RAGE)*/)
				{
					//player always fires at normal speed
					add_time *= g_timescale->value;
				}
				else if (g_entities[pm->ps->clientNum].client
					&& pm->ps->forcePowersActive & 1 << FP_SPEED)
				{
					add_time *= g_timescale->value;
				}
			}
		}
	}

	pm->ps->weaponTime += add_time;
	pm->ps->lastShotTime = level.time; //so we know when the last time we fired our gun is
}

extern void ForceHeal(gentity_t* self);
extern void ForceTelepathy(gentity_t* self);
extern void ForceRage(gentity_t* self);
extern void ForceProtect(gentity_t* self);
extern void ForceAbsorb(gentity_t* self);
extern void ForceSeeing(gentity_t* self);
extern void ForceStasis(gentity_t* self);
extern void ForceDarkStasis(gentity_t* self);
extern void ForceProjection(gentity_t* self);
extern void ForceFear(gentity_t* self);
extern void ForceRepulse(gentity_t* self);
extern void ForceLightningStrike(gentity_t* self);
extern void ForceDeadlySight(gentity_t* self);
extern void ForceBlast(gentity_t* self);
extern void ForceInsanity(gentity_t* self);
extern void ForceBlinding(gentity_t* self);

void PM_CheckForceUseButton(gentity_t* ent, usercmd_t* ucmd)
{
	if (!ent)
	{
		return;
	}

	if (ucmd->buttons & BUTTON_USE_FORCE && !ent->client->ps.forcePowersKnown)
	{
		// no force powers: the key uses the selected inventory item once per press
		// (sent every frame it toggled the binoculars on and off while the key was held)
		if (!(ent->client->ps.pm_flags & PMF_USEFORCE_HELD))
		{
			gi.SendConsoleCommand("invuse");
		}
		ent->client->ps.pm_flags |= PMF_USEFORCE_HELD;
		return;
	}

	if (ucmd->buttons & BUTTON_USE_FORCE)
	{
		if (!(ent->client->ps.pm_flags & PMF_USEFORCE_HELD))
		{
			//impulse one shot
			switch (showPowers[cg.forcepowerSelect])
			{
			case FP_HEAL:
				ForceHeal(ent);
				break;
			case FP_SPEED:
				ForceSpeed(ent);
				break;
			case FP_PUSH:
				ForceThrow(ent, qfalse);
				break;
			case FP_PULL:
				ForceThrow(ent, qtrue);
				break;
			case FP_TELEPATHY:
				ForceTelepathy(ent);
				break;
			case FP_RAGE:
				//duration - speed, invincibility and extra damage for short period, drains your health and leaves you weak and slow afterwards.
				ForceRage(ent);
				break;
			case FP_PROTECT:
				//duration - protect against physical/energy (level 1 stops blaster/energy bolts, level 2 stops projectiles, level 3 protects against explosions)
				ForceProtect(ent);
				break;
			case FP_ABSORB:
				//duration - protect against dark force powers (grip, lightning, drain - maybe push/pull, too?)
				ForceAbsorb(ent);
				break;
			case FP_SEE: //duration - detect/see hidden enemies
				ForceSeeing(ent);
				break;
			case FP_STASIS:
				ForceStasis(ent);
				break;
			case FP_DESTRUCTION:
				ForceDestruction(ent);
				break;
			case FP_FEAR:
				ForceFear(ent);
				break;
			case FP_LIGHTNING_STRIKE:
				ForceLightningStrike(ent);
				break;
			case FP_DEADLYSIGHT:
				ForceDeadlySight(ent);
				break;
			case FP_DARK_STASIS:
				ForceDarkStasis(ent);
				break;
			case FP_BLAST:
				ForceBlast(ent);
				break;
			case FP_INSANITY:
				ForceInsanity(ent);
				break;
			case FP_BLINDING:
				ForceBlinding(ent);
				break;
			case FP_PROJECTION:
				ForceProjection(ent);
				break;
			default:;
			}
		}
		//these stay are okay to call every frame button is down
		switch (showPowers[cg.forcepowerSelect])
		{
		case FP_LEVITATION:
			ucmd->upmove = 127;
			break;
		case FP_GRIP:
			ucmd->buttons |= BUTTON_FORCEGRIP;
			break;
		case FP_LIGHTNING:
			ucmd->buttons |= BUTTON_FORCE_LIGHTNING;
			break;
		case FP_DRAIN:
			ucmd->buttons |= BUTTON_FORCE_DRAIN;
			break;
		case FP_GRASP:
			ucmd->buttons |= BUTTON_FORCEGRASP;
			break;
		case FP_REPULSE:
			ucmd->buttons |= BUTTON_REPULSE;
			break;
		default:;
		}
		ent->client->ps.pm_flags |= PMF_USEFORCE_HELD;
	}
	else
	{
		ent->client->ps.pm_flags &= ~PMF_USEFORCE_HELD;
	}
}

/*
================
PM_DropTimers
================
*/
static void PM_DropTimers()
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

	// drop legs animation counter
	if (pm->ps->legsAnimTimer > 0)
	{
		int new_time = pm->ps->legsAnimTimer - pml.msec;

		if (new_time < 0)
		{
			new_time = 0;
		}

		PM_SetLegsAnimTimer(pm->gent, &pm->ps->legsAnimTimer, new_time);
	}

	// drop torso animation counter
	if (pm->ps->torsoAnimTimer > 0)
	{
		int newTime = pm->ps->torsoAnimTimer - pml.msec;

		if (newTime < 0)
		{
			newTime = 0;
		}

		PM_SetTorsoAnimTimer(pm->gent, &pm->ps->torsoAnimTimer, newTime);
	}
}

static void PM_SetSpecialMoveValues()
{
	Flying = 0;
	if (pm->gent)
	{
		if (pm->gent->client && pm->gent->client->moveType == MT_FLYSWIM)
		{
			Flying = FLY_NORMAL;
		}
		else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE)
		{
			if (pm->gent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				Flying = FLY_VEHICLE;
			}
			else if (pm->gent->m_pVehicle->m_pVehicleInfo->hoverHeight > 0)
			{
				//FIXME: or just check for hoverHeight?
				Flying = FLY_HOVER;
			}
		}
	}

	if (g_timescale != nullptr)
	{
		if (g_timescale->value < 1.0f)
		{
			if (!MatrixMode)
			{
				if (pm->ps->clientNum == 0 && !player_locked && !PlayerAffectedByStasis() && pm->ps->
					forcePowersActive & 1 << FP_SPEED /*|| pm->ps->forcePowersActive & (1 << FP_RAGE)*/)
				{
					pml.frametime *= 1.0f / g_timescale->value;
				}
				else if (g_entities[pm->ps->clientNum].client
					&& pm->ps->forcePowersActive & 1 << FP_SPEED)
				{
					pml.frametime *= 1.0f / g_timescale->value;
				}
			}
		}
	}
}

extern float cg_zoomFov; //from cg_view.cpp

//-------------------------------------------
static void PM_AdjustAttackStates(pmove_t* pm)
//-------------------------------------------
{
	int amount = 0;
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	if (!g_saberAutoBlocking->integer
		&& !g_saberNewControlScheme->integer
		&& (pm->cmd.buttons & BUTTON_FORCE_FOCUS || is_holding_block_button))
	{
		pm->ps->saberBlockingTime = pm->cmd.serverTime + 100;
		pm->cmd.buttons &= ~BUTTON_ATTACK;
		pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
	}
	// get ammo usage
	if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		amount = pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] - weaponData[pm->ps->weapon].altEnergyPerShot;
	}
	else
	{
		amount = pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] - weaponData[pm->ps->weapon].energyPerShot;
	}

	if (pm->ps->weapon == WP_SABER && (!cg.zoomMode || pm->ps->clientNum))
	{
		//don't let the alt-attack be interpreted as an actual attack command
		if (pm->ps->saberInFlight)
		{
			pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
			//FIXME: what about alt-attack modifier button?
			if (!pm->ps->dualSabers || !pm->ps->saber[1].Active())
			{
				//saber not in hand, can't swing it
				pm->cmd.buttons &= ~BUTTON_ATTACK;
			}
		}
		//saber staff alt-attack does a special attack anim, non-throwable sabers do kicks
		if (!(pm->ps->saber[0].saberFlags & SFL_NOT_THROWABLE))
		{
			//using a throwable saber, so remove the saber throw button
			if (!g_saberNewControlScheme->integer
				&& PM_CanDoKata())
			{
				//old control scheme - alt-attack + attack does kata
			}
			else
			{
				//new control scheme - alt-attack doesn't have anything to do with katas, safe to clear it here
				pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
			}
		}
	}

	// disruptor alt-fire should toggle the zoom mode, but only bother doing this for the player?
	if (pm->ps->weapon == WP_DISRUPTOR && pm->gent && (pm->gent->s.number < MAX_CLIENTS ||
		G_ControlledByPlayer(pm->gent)) && pm->ps->weaponstate != WEAPON_DROPPING)
	{
		// we are not alt-firing yet, but the alt-attack button was just pressed and
		//	we either are ducking ( in which case we don't care if they are moving )...or they are not ducking...and also not moving right/forward.
		if (!(pm->ps->eFlags & EF_ALT_FIRING) && pm->cmd.buttons & BUTTON_ALT_ATTACK
			&& (pm->cmd.upmove < 0 || !pm->cmd.forwardmove && !pm->cmd.rightmove))
		{
			// We just pressed the alt-fire key
			if (cg.zoomMode == 0 || cg.zoomMode == 3)
			{
				G_SoundOnEnt(pm->gent, CHAN_AUTO, "sound/weapons/disruptor/zoomstart.wav");
				// not already zooming, so do it now
				cg.zoomMode = 2;
				cg.zoomLocked = qfalse;
				cg_zoomFov = 80.0f;
			}
			else if (cg.zoomMode == 2)
			{
				G_SoundOnEnt(pm->gent, CHAN_AUTO, "sound/weapons/disruptor/zoomend.wav");
				// already zooming, so must be wanting to turn it off
				cg.zoomMode = 0;
				cg.zoomTime = cg.time;
				cg.zoomLocked = qfalse;
			}
		}
		else if (!(pm->cmd.buttons & BUTTON_ALT_ATTACK))
		{
			// Not pressing zoom any more
			if (cg.zoomMode == 2)
			{
				// were zooming in, so now lock the zoom
				cg.zoomLocked = qtrue;
			}
		}

		if (pm->cmd.buttons & BUTTON_ATTACK)
		{
			// If we are zoomed, we should switch the ammo usage to the alt-fire, otherwise, we'll
			//	just use whatever ammo was selected from above
			if (cg.zoomMode == 2)
			{
				amount = pm->ps->ammo[weaponData[pm->ps->weapon].ammoIndex] -
					weaponData[pm->ps->weapon].altEnergyPerShot;
			}
		}
		else
		{
			// alt-fire button pressing doesn't use any ammo
			amount = 0;
		}
	}

	// Check for binocular specific mode
	if (cg.zoomMode == 1 && pm->gent && (pm->gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent))) //
	{
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK && pm->ps->batteryCharge)
		{
			// zooming out
			cg.zoomLocked = qfalse;
			cg.zoomDir = 1;
		}
		else if (pm->cmd.buttons & BUTTON_ATTACK && pm->ps->batteryCharge)
		{
			// zooming in
			cg.zoomLocked = qfalse;
			cg.zoomDir = -1;
		}
		else
		{
			// if no buttons are down, we should be in a locked state
			cg.zoomLocked = qtrue;
		}

		// kill buttons and associated firing flags so we can't fire
		pm->ps->eFlags &= ~EF_FIRING;
		pm->ps->eFlags &= ~EF_ALT_FIRING;
		pm->cmd.buttons &= ~(BUTTON_ALT_ATTACK | BUTTON_ATTACK);
	}

	// set the firing flag for continuous beam weapons, phaser will fire even if out of ammo
	if ((pm->cmd.buttons & BUTTON_ATTACK || pm->cmd.buttons & BUTTON_ALT_ATTACK) && (amount >= 0 || pm->ps->weapon
		== WP_SABER))
	{
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
		{
			pm->ps->eFlags |= EF_ALT_FIRING;
			if (pm->ps->clientNum < MAX_CLIENTS && pm->gent && pm->ps->eFlags & EF_IN_ATST)
			{
				//switch ATST barrels
				pm->gent->alt_fire = qtrue;
			}
		}
		else
		{
			pm->ps->eFlags &= ~EF_ALT_FIRING;
			if (pm->ps->clientNum < MAX_CLIENTS && pm->gent && pm->ps->eFlags & EF_IN_ATST)
			{
				//switch ATST barrels
				pm->gent->alt_fire = qfalse;
			}
		}

		// This flag should always get set, even when alt-firing
		pm->ps->eFlags |= EF_FIRING;
	}
	else
	{
		// Clear 'em out
		pm->ps->eFlags &= ~EF_FIRING;
		pm->ps->eFlags &= ~EF_ALT_FIRING;
	}

	// disruptor should convert a main fire to an alt-fire if the gun is currently zoomed
	if (pm->ps->weapon == WP_DISRUPTOR && pm->gent && (pm->gent->s.number < MAX_CLIENTS ||
		G_ControlledByPlayer(pm->gent)))
	{
		if (pm->cmd.buttons & BUTTON_ATTACK && cg.zoomMode == 2)
		{
			// converting the main fire to an alt-fire
			pm->cmd.buttons |= BUTTON_ALT_ATTACK;
			pm->ps->eFlags |= EF_ALT_FIRING;
		}
		else
		{
			// don't let an alt-fire through
			pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
		}
	}
}

static qboolean PM_WeaponOkOnVehicle(const int weapon)
{
	switch (weapon)
	{
	case WP_NONE:
	case WP_SABER:
	case WP_BLASTER:
		//
	case WP_BLASTER_PISTOL:
	case WP_BRYAR_PISTOL:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_DEMP2:
	case WP_FLECHETTE:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void PM_CheckInVehicleSaberAttackAnim()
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
			if (!pm->ps->torsoAnimTimer)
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
						pm->ps->weaponTime = pm->ps->torsoAnimTimer;
					}
				}
			}
		}
		else if (pm->ps->torsoAnimTimer
			&& !pm->ps->weaponTime)
		{
			PM_SetSaberMove(LS_READY);
			pm->ps->saberMove = LS_READY;
			pm->ps->weaponstate = WEAPON_IDLE;
			PM_SetSaberMove(saberMove);
			pm->ps->weaponstate = WEAPON_FIRING;
			pm->ps->weaponTime = pm->ps->torsoAnimTimer;
		}
	}
	pm->ps->saberBlocking = saberMoveData[pm->ps->saberMove].blocking;
}

//force the vehicle to turn and travel to its forced destination point
static void PM_VehForcedTurning(const gentity_t* veh)
{
	const gentity_t* dst = &g_entities[pm->ps->vehTurnaroundIndex];
	vec3_t dir = {};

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

	VectorSubtract(dst->s.origin, veh->currentOrigin, dir);
	vectoangles(dir, dir);

	float yaw_d = AngleSubtract(pm->ps->viewangles[YAW], dir[YAW]);
	float pitch_d = AngleSubtract(pm->ps->viewangles[PITCH], dir[PITCH]);

	yaw_d *= 0.2f * pml.frametime;
	pitch_d *= 0.6f * pml.frametime;

	pm->ps->viewangles[YAW] = AngleSubtract(pm->ps->viewangles[YAW], yaw_d);
	pm->ps->viewangles[PITCH] = AngleSubtract(pm->ps->viewangles[PITCH], pitch_d);

	SetClientViewAngle(pm->gent, pm->ps->viewangles);
}

static void PM_VehFaceHyperspacePoint(const gentity_t* veh)
{
	if (!veh || !veh->m_pVehicle)
	{
		return;
	}
	// level.time, like hyperspace_touch and the fighter code. The rider's command time can be well behind it: then
	// the jump looked "not teleported yet" here after the teleport, which raised EF2_HYPERSPACE again.
	const float time_frac = static_cast<float>(level.time - veh->client->ps.hyperSpaceTime) / HYPERSPACE_TIME;
	int matched_axes = 0;

	pm->cmd.upmove = veh->m_pVehicle->m_ucmd.upmove = 127;
	pm->cmd.forwardmove = veh->m_pVehicle->m_ucmd.forwardmove = 0;
	pm->cmd.rightmove = veh->m_pVehicle->m_ucmd.rightmove = 0;

	const float turn_rate = 90.0f * pml.frametime;
	for (int i = 0; i < 3; i++)
	{
		float a_delta = AngleSubtract(veh->client->ps.hyperSpaceAngles[i], veh->m_pVehicle->m_vOrientation[i]);
		if (fabs(a_delta) < turn_rate)
		{
			//all is good
			pm->ps->viewangles[i] = veh->client->ps.hyperSpaceAngles[i];
			matched_axes++;
		}
		else
		{
			a_delta = AngleSubtract(veh->client->ps.hyperSpaceAngles[i], pm->ps->viewangles[i]);
			if (fabs(a_delta) < turn_rate)
			{
				pm->ps->viewangles[i] = veh->client->ps.hyperSpaceAngles[i];
			}
			else if (a_delta > 0)
			{
				if (i == YAW)
				{
					pm->ps->viewangles[i] = AngleNormalize360(pm->ps->viewangles[i] + turn_rate);
				}
				else
				{
					pm->ps->viewangles[i] = AngleNormalize180(pm->ps->viewangles[i] + turn_rate);
				}
			}
			else
			{
				if (i == YAW)
				{
					pm->ps->viewangles[i] = AngleNormalize360(pm->ps->viewangles[i] - turn_rate);
				}
				else
				{
					pm->ps->viewangles[i] = AngleNormalize180(pm->ps->viewangles[i] - turn_rate);
				}
			}
		}
	}

	SetClientViewAngle(pm->gent, pm->ps->viewangles);

	if (time_frac < HYPERSPACE_TELEPORT_FRAC)
	{
		//haven't gone through yet
		if (matched_axes < 3)
		{
			//not facing the right dir yet
			//keep hyperspace time up to date
			//(the jump starts when it faces its course. This added pml.msec, which runs ahead of level.time here: the
			//start moved into the future by as long as the turn took, and the ship then flew that much longer - and
			//further - before it was sent through)
			veh->client->ps.hyperSpaceTime = level.time;
		}
		else if (!(veh->client->ps.eFlags2 & EF2_HYPERSPACE))
		{
			//flag us as ready to hyperspace!
			veh->client->ps.eFlags2 |= EF2_HYPERSPACE;
		}
	}
}

/*
================
Pmove

Can be called by either the server or the client
================
*/
void PM_AdjustAngleForWallGrab(playerState_t* ps, usercmd_t* ucmd);

static void PM_SetPMViewAngle(playerState_t* ps, vec3_t angle, const usercmd_t* ucmd)
{
	for (int i = 0; i < 3; i++)
	{
		const int cmd_angle = ANGLE2SHORT(angle[i]);
		ps->delta_angles[i] = cmd_angle - ucmd->angles[i];
	}
	VectorCopy(angle, ps->viewangles);
}

// An NPC a script noclips (BS_NOCLIP) is moved by PM_NoclipMove with no anim code after it, so he slid along in the pose
// he had (Jace 2026-12-20: doom_comm's intro, the old JKO port's cinematic27 walks Kyle in BS_NOCLIP - his legs stood
// while he moved). His legs now go with the move as on foot: his walk or run (by his walking flag) while he moves, his
// stand when he stops after walking. An anim of the script's own that is not a move (a talk, a sit) is left alone.
// MP never noclips an NPC (its PmoveSingle: players only).
static void PM_NoclipNPCLegs()
{
	if (!pm->gent || !pm->gent->client || !pm->gent->NPC || pm->ps->clientNum == 0)
	{
		return;
	}
	const float speed = sqrtf(pm->ps->velocity[0] * pm->ps->velocity[0] + pm->ps->velocity[1] * pm->ps->velocity[1]);
	const qboolean moving_anim = PM_WalkingAnim(pm->ps->legsAnim) || PM_RunningAnim(pm->ps->legsAnim) ? qtrue : qfalse;
	int anim;

	if (speed < 10.0f)
	{
		if (!moving_anim)
		{
			return;
		}
		anim = BOTH_STAND1;
	}
	else
	{
		if (moving_anim)
		{
			return;
		}
		anim = pm->cmd.buttons & BUTTON_WALKING || speed < 180.0f ? BOTH_WALK1 : BOTH_RUN1;
	}
	PM_SetAnim(pm, SETANIM_LEGS, PM_ModelMoveAnim(anim), SETANIM_FLAG_OVERRIDE);
}

static void PmoveSingle()
{
	PM_AdjustAngleForWallGrab(pm->ps, &pm->cmd);
}

// Force Repulse charge (2026-10-12, DH: as The Force Unleashed): the charging player rises smoothly (g_repulseHoverHeight)
// off the ground and hovers there, no gravity, no walking; the push (wp_saber.cpp, at release or after g_repulseMaxCharge)
// ends the charge and gravity takes him down again.
static float PM_RepulseHoverHeight()
{// g_repulseHoverHeight: 24 - 128, default 80
	static cvar_t* g_repulseHoverHeight = nullptr;
	if (!g_repulseHoverHeight)
	{
		g_repulseHoverHeight = gi.cvar("g_repulseHoverHeight", "90", CVAR_ARCHIVE);
	}
	return Com_Clamp(24.0f, 128.0f, g_repulseHoverHeight->value);
}

extern qboolean WP_RepulseHoverHeld(const gentity_t* ent);
static void PM_RepulseHover()
{
	// charging, or released and the blast has not gone off yet (he floats through the throw, wp_saber.cpp)
	const qboolean charging = pm->ps->forcePowersActive & 1 << FP_REPULSE && pm->ps->repulseChargeStart ? qtrue : qfalse;
	if (!(charging || WP_RepulseHoverHeld(pm->gent)) || pm->ps->stats[STAT_HEALTH] <= 0)
	{
		return;
	}
	trace_t tr;
	vec3_t end = {};
	VectorCopy(pm->ps->origin, end);
	// SJE: the feet box (pm->mins / maxs are only set later this frame, PM_CheckDuck: here they were still empty, so
	// a player on the floor measured 24 up, rose at 68 - under the ground check's 100 kick-off - and never left the floor)
	static const vec3_t hoverMins = { -15.0f, -15.0f, -24.0f }, hoverMaxs = { 15.0f, 15.0f, 0.0f };
	const float hoverHeight = PM_RepulseHoverHeight();
	end[2] -= hoverHeight + 8.0f;
	pm->trace(&tr, pm->ps->origin, hoverMins, hoverMaxs, end, pm->ps->clientNum, pm->tracemask & ~CONTENTS_BODY,
		static_cast<EG2_Collision>(0), 0);
	// (world only: a body in the box made the trace start solid, fraction 0 read as "on the floor", and he shot up for good)
	const float height = tr.startsolid || tr.allsolid ? hoverHeight : tr.fraction * (hoverHeight + 8.0f);

	pm->ps->gravity = 0;
	pm->ps->velocity[0] = pm->ps->velocity[1] = 0.0f;
	// up while below the hover height (slowing down as he gets there), then still
	pm->ps->velocity[2] = height < hoverHeight ? (hoverHeight - height) * 3.0f + 20.0f : 0.0f;
	pm->cmd.forwardmove = pm->cmd.rightmove = pm->cmd.upmove = 0;
}

static void Pmove_Internal(pmove_t* pmove);

// Pmove can re-enter itself (something done during one entity's move, e.g. a spawn from a script, can run
// another entity's Pmove). The inner call repoints the globals pm/pml at its own stack data, so a nested call
// restores them on return; otherwise the outer move would carry on with a dangling pm. A top-level call leaves
// pm as before (pointing at the caller's pmove_t), since code after Pmove in ClientThink_real still uses it.
void Pmove(pmove_t* pmove)
{
	static int depth = 0;

	if (depth == 0)
	{
		depth++;
		Pmove_Internal(pmove);
		depth--;
		return;
	}

	pmove_t* const outerPm = pm;
	const pml_t outerPml = pml;

	depth++;
	Pmove_Internal(pmove);
	depth--;

	pm = outerPm;
	pml = outerPml;
}

static void Pmove_Internal(pmove_t* pmove)
{
	Vehicle_t* p_veh = nullptr;

	pm = pmove;

	// this counter lets us debug movement problems with a journal by setting a conditional breakpoint fot the previous frame
	c_pmove++;

	// clear results
	pm->numtouch = 0;
	pm->watertype = 0;
	pm->waterlevel = 0;

	// Clear the blocked flag
	//pm->ps->pm_flags &= ~PMF_BLOCKED;
	pm->ps->pm_flags &= ~PMF_BUMPED;

	// In certain situations, we may want to control which attack buttons are pressed and what kind of functionality
	//	is attached to them
	PM_AdjustAttackStates(pm);

	// clear the respawned flag if attack and use are cleared
	if (pm->ps->stats[STAT_HEALTH] > 0 &&
		!(pm->cmd.buttons & BUTTON_ATTACK))
	{
		pm->ps->pm_flags &= ~PMF_RESPAWNED;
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

	PmoveSingle();

	// save old org in case we get stuck
	VectorCopy(pm->ps->origin, pml.previous_origin);

	// save old velocity for crashlanding
	VectorCopy(pm->ps->velocity, pml.previous_velocity);

	pml.frametime = pml.msec * 0.001;

	PM_RepulseHover();

	if (pm->ps->clientNum >= MAX_CLIENTS &&
		pm->gent &&
		pm->gent->client &&
		pm->gent->client->NPC_class == CLASS_VEHICLE)
	{
		//we are a vehicle
		p_veh = pm->gent->m_pVehicle;
		assert(p_veh);
		if (p_veh)
		{
			p_veh->m_fTimeModifier = pml.frametime * 60.0f; //at 16.67ms (60fps), should be 1.0f
		}
	}
	else if (pm->gent && PM_RidingVehicle())
	{
		gentity_t* veh = &g_entities[pm->gent->s.m_iVehicleNum];
		if (veh->client
			&& veh->client->ps.hyperSpaceTime // 0 = never hyperspaced (else the first 4 s of a map forced it)
			&& level.time - veh->client->ps.hyperSpaceTime < HYPERSPACE_TIME)
		{
			//going into hyperspace, turn to face the right angles
			PM_VehFaceHyperspacePoint(veh);
		}
		else if (veh->client && veh->client->ps.vehTurnaroundIndex
			&& veh->client->ps.vehTurnaroundTime > pm->cmd.serverTime)
		{
			//riding this vehicle, turn my view too
			PM_VehForcedTurning(veh);
		}
	}

	PM_SetSpecialMoveValues();

	// update the viewangles
	PM_UpdateViewAngles(pm->ps->saberAnimLevel, pm->ps, &pm->cmd, pm->gent);

	AngleVectors(pm->ps->viewangles, pml.forward, pml.right, pml.up);

	if (pm->cmd.upmove < 10)
	{
		// not holding jump
		pm->ps->pm_flags &= ~PMF_JUMP_HELD;
	}

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		// landed: the double jump and the air dash can be used again
		pm->ps->pm_flags &= ~(PMF_DOUBLE_JUMPED | PMF_AIR_DASHED);
		s_dashFlipped[pm->ps->clientNum] = qfalse; // the dash chain's flip can be used again
		if (pm->ps->clientNum < MAX_CLIENTS)
		{
			s_leapCancelled[pm->ps->clientNum] = qfalse; // the +back leap cancel ends on landing
		}
	}

	// disable attacks when using grappling hook
	if (pmove->cmd.buttons & BUTTON_GRAPPLE)
	{
		pmove->cmd.buttons &= ~BUTTON_ATTACK;
		pmove->cmd.buttons &= ~BUTTON_ALT_ATTACK;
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
		if (pm->ps->viewheight > -12)
		{
			//slowly sink view to ground
			pm->ps->viewheight -= 1;
		}
	}

	if (pm->ps->pm_type == PM_SPECTATOR)
	{
		PM_CheckDuck();
		PM_FlyMove();
		PM_DropTimers();
		return;
	}

	if (pm->ps->pm_type == PM_NOCLIP)
	{
		PM_NoclipMove();
		PM_NoclipNPCLegs(); // (a scripted NPC's legs go with the move)
		PM_DropTimers();
		return;
	}

	if (pm->ps->pm_type == PM_FREEZE)
	{
		return; // no movement at all
	}

	if (pm->ps->pm_type == PM_INTERMISSION)
	{
		return; // no movement at all
	}

	if (pm->ps->pm_flags & PMF_SLOW_MO_FALL)
	{
		//half grav
		pm->ps->gravity *= 0.5;
	}

	// set watertype, and waterlevel
	pm_set_water_level_at_point(pm->ps->origin, &pm->waterlevel, &pm->watertype);

	PM_SetWaterHeight();

	if (!(pm->watertype & CONTENTS_LADDER))
	{
		//Don't want to remember this for ladders, is only for waterlevel change events (sounds)
		pml.previous_waterlevel = pmove->waterlevel;
	}

	waterForceJump = qfalse;
	if (pmove->waterlevel && pm->ps->clientNum)
	{
		if (pm->ps->forceJumpZStart //force jumping
			|| pm->gent && pm->gent->NPC && level.time < pm->gent->NPC->jumpTime)
			//TIMER_Done(pm->gent, "forceJumpChasing" )) )//force-jumping
		{
			waterForceJump = qtrue;
		}
	}

	if (pm->cmd.upmove < 0
		&& !Flying
		&& pm->ps->pm_type == PM_NORMAL
		&& pm->waterlevel < 2
		&& !(pm->watertype & CONTENTS_LADDER)
		&& pm->gent && pm->gent->client
		&& pm->gent->client->NPC_class != CLASS_VEHICLE
		&& (pm->ps->clientNum < MAX_CLIENTS || G_ControlledByPlayer(pm->gent))
		&& PM_GentCantCrouch(pm->gent))
	{
		// no crouch anim (protocol droid, R2/R5, gonk...): the player stays standing at full height, the press plays
		// a taunt (G_NoCrouchTaunt). Swimming / climbing down still work.
		pm->cmd.upmove = 0;
	}

	// set mins, maxs, and viewheight
	PM_SetBounds();

	if (!Flying && !(pm->watertype & CONTENTS_LADDER) && pm->ps->pm_type != PM_DEAD)
	{
		//NOTE: noclippers shouldn't jump or duck either, no?
		PM_CheckDuck();
	}

	// set groundentity
	PM_GroundTrace();

	if (Flying == FLY_HOVER)
	{
		//never stick to the ground
		PM_HoverTrace();
	}

	if (pm->ps->pm_type == PM_DEAD)
	{
		PM_DeadMove();
	}

	PM_DropTimers();

	if ((pm->ps->eFlags & EF_LOCKED_TO_WEAPON
		|| pm->ps->eFlags & EF_HELD_BY_RANCOR
		|| pm->ps->eFlags & EF_HELD_BY_WAMPA
		|| pm->ps->eFlags & EF_HELD_BY_SAND_CREATURE))
	{
		//in an emplaced gun
		PM_NoclipMove();
	}
	else if (Flying == FLY_NORMAL)
	{
		// flight powerup doesn't allow jump and has different friction
		PM_FlyMove();
	}
	else if (Flying == FLY_VEHICLE)
	{
		PM_FlyVehicleMove();
	}
	else if (pm->ps->pm_flags & PMF_TIME_WATERJUMP)
	{
		PM_WaterJumpMove();
	}
	else if (pm->waterlevel > 1 //in water
		&& (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() || !waterForceJump))
		//player or NPC not force jumping
	{
		//force-jumping NPCs should
		// swimming or in ladder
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
	else if (pm->gent && pm->gent->NPC && pm->gent->NPC->jumpTime != 0)
	{
		ucmd.forwardmove = 0;
		ucmd.rightmove = 0;
		ucmd.upmove = 0;
		pm->ps->speed = 0;
		VectorClear(pm->ps->moveDir);

		PM_AirMove();
	}
	else if (pm->ps->pm_flags & PMF_GRAPPLE_PULL)
	{
		PM_GrappleMove();
		PM_AirMove();
	}
	else if (pml.walking)
	{
		// walking on ground
		vec3_t old_org = {};

		VectorCopy(pm->ps->origin, old_org);

		PM_WalkMove();

		float thresh_hold = 0.001f;
		const float moved_dist = DistanceSquared(old_org, pm->ps->origin);
		if (PM_StandingAnim(pm->ps->legsAnim) || pm->ps->legsAnim == BOTH_CROUCH1)
		{
			thresh_hold = 0.005f;
		}

		if (moved_dist < thresh_hold)
		{
			//didn't move, play no legs anim
			//	pm->cmd.forwardmove = pm->cmd.rightmove = 0;
		}
	}
	else
	{
		if (pm->ps->gravity <= 0)
		{
			PM_FlyMove();
		}
		else
		{
			// airborne
			PM_AirMove();
		}
	}

	// If we didn't move at all, then why bother doing this again -MW.
	if (!VectorCompare(pm->ps->origin, pml.previous_origin))
	{
		PM_GroundTrace();
		if (Flying == FLY_HOVER)
		{
			//never stick to the ground
			PM_HoverTrace();
		}
	}

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		//on ground
		pm->ps->forceJumpZStart = 0;
		pm->ps->jumpZStart = 0;
		pm->ps->pm_flags &= ~PMF_JUMPING;
		pm->ps->pm_flags &= ~PMF_TRIGGER_PUSHED;
		pm->ps->pm_flags &= ~PMF_SLOW_MO_FALL;
	}

	// If we didn't move at all, then why bother doing this again -MW.
	// Note: ok, so long as we don't have water levels that change.
	if (!VectorCompare(pm->ps->origin, pml.previous_origin))
	{
		pm_set_water_level_at_point(pm->ps->origin, &pm->waterlevel, &pm->watertype);
		PM_SetWaterHeight();
	}

	// If we're a vehicle, do our special weapon function.
	if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE)
	{
		p_veh = pm->gent->m_pVehicle;
		PM_VehicleWeapon();
	}
	// If we are riding a vehicle...
	else if (PM_RidingVehicle())
	{
		if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
		{
			// alt attack always does other stuff when riding a vehicle (turbo)
		}
		else if (pm->ps->eFlags & EF_NODRAW)
		{
			//inside a vehicle?  don't do any weapon stuff
		}
		else if (pm->ps->weapon == WP_NONE
			|| pm->ps->weapon == WP_SABER
			|| pm->ps->weapon == WP_BLASTER
			//
			|| pm->ps->weapon == WP_BLASTER_PISTOL
			|| pm->ps->weapon == WP_BRYAR_PISTOL
			|| pm->ps->weapon == WP_BOWCASTER
			|| pm->ps->weapon == WP_REPEATER
			|| pm->ps->weapon == WP_Z6_ROTARY_CANNON
			|| pm->ps->weapon == WP_DEMP2
			|| pm->ps->weapon == WP_FLECHETTE
			//
			|| pm->ps->weaponstate == WEAPON_DROPPING //changing weapon - dropping
			|| pm->ps->weaponstate == WEAPON_RAISING //changing weapon - raising
			|| pm->cmd.weapon != pm->ps->weapon && PM_WeaponOkOnVehicle(pm->cmd.weapon))
		{
			PM_Weapon();
		}
	}
	// otherwise do the normal weapon function.
	else
	{
		PM_Weapon();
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
	if (pm->cmd.buttons & BUTTON_FORCE_FOCUS)
	{
		pm->ps->pm_flags |= PMF_FORCE_FOCUS_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_FORCE_FOCUS_HELD;
	}
	if (pm->cmd.buttons & BUTTON_DASH && !(pm->cmd.buttons & BUTTON_KICK))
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

	if (pm->cmd.buttons & BUTTON_WALKING)
	{
		pm->ps->pm_flags |= PMF_WALKING_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_WALKING_HELD;
	}

	if (pm->cmd.buttons & BUTTON_KICK && !(pm->cmd.buttons & BUTTON_DASH))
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

	if (pm->cmd.buttons & BUTTON_USE)
	{
		pm->ps->pm_flags |= PMF_USE_HELD;
	}
	else
	{
		pm->ps->pm_flags &= ~PMF_USE_HELD;
	}

	if (pm->gent)
	{
		PM_Use();
	}

	// Calculate the resulting speed of the last pmove
	//-------------------------------------------------
	if (pm->gent)
	{
		pm->gent->resultspeed = Distance(pm->ps->origin, pm->gent->currentOrigin) / pml.msec * 1000;
		if (pm->gent->resultspeed > 5.0f)
		{
			pm->gent->lastMoveTime = level.time;
		}

		// If Have Not Been Moving For A While, Stop
		//-------------------------------------------
		if (pml.walking && level.time - pm->gent->lastMoveTime > 1000)
		{
			pm->cmd.forwardmove = pm->cmd.rightmove = 0;
		}
	}
	PM_CheckMoveBlocked(); // the player pressing against something stands much sooner - for PM_Footsteps only (Bug 72)

	// ANIMATION
	//================================

	// TEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMP
	if (pm->gent && pm->ps->eFlags & EF_LOCKED_TO_WEAPON)
	{
		if (pm->gent->owner && pm->gent->owner->e_UseFunc == useF_emplaced_gun_use) //ugly way to tell, but...
		{
			//full body
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_GUNSIT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
			//stand (or could be overridden by strafe anims)
			PM_SetAnim(pm, SETANIM_LEGS, BOTH_STAND1, SETANIM_FLAG_NORMAL);
		}
	}
	else if (pm->gent && pm->ps->eFlags & EF_HELD_BY_RANCOR)
	{
		PM_SetAnim(pm, SETANIM_LEGS, BOTH_SWIM_IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	// If we are a vehicle, animate...
	else if (p_veh)
	{
		p_veh->m_pVehicleInfo->Animate(p_veh);
	}
	// If we're riding a vehicle, don't do anything!.
	else if ((p_veh = PM_RidingVehicle()) != nullptr)
	{
		PM_CheckInVehicleSaberAttackAnim();
	}
	else // TEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMPTEMP
	{
		// footstep events / legs animations
		if (pm->ps->stasisTime < level.time)
		{
			PM_Footsteps();
		}
		else if (pm->ps->stasisJediTime < level.time)
		{
			PM_Footsteps();
		}
	}
	// torso animation
	if (!p_veh)
	{
		//not riding a vehicle
		if (pm->ps->stasisTime < level.time)
		{
			pm_gunStanceTorsoLock = PM_GunStanceOn(); // in a gun stance: for its flags only, its clip choices are off
			PM_TorsoAnimation();
			pm_gunStanceTorsoLock = qfalse;
		}
		else if (pm->ps->stasisJediTime < level.time)
		{
			pm_gunStanceTorsoLock = PM_GunStanceOn(); // in a gun stance: for its flags only, its clip choices are off
			PM_TorsoAnimation();
			pm_gunStanceTorsoLock = qfalse;
		}
	}

	if (!p_veh)
	{
		PM_GunStance(); // the stance / its idle / the shot of the weapon set, both halves (g_gunStance)
	}

	// entering / leaving water splashes
	PM_WaterEvents();

	if (!pm->cmd.rightmove && !pm->cmd.forwardmove && pm->cmd.upmove <= 0)
	{
		if (VectorCompare(pm->ps->velocity, vec3_origin))
		{
			pm->ps->lastStationary = level.time;
		}
	}

	if (pm->ps->pm_flags & PMF_SLOW_MO_FALL)
	{
		//half grav
		pm->ps->gravity *= 2;
	}
}

void PM_SaberFakeFlagUpdate(const int new_move)
{
	//checks to see if the attack fake flag needs to be removed.
	if (!PM_SaberInTransition(new_move) && !PM_SaberInStart(new_move) && !PM_SaberInAttackPure(new_move))
	{
		//not going into an attack move, clear the flag
		pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFAKE);
	}
}

void PM_SaberPerfectBlockUpdate(const int new_move)
{
	// This is the manual blocking state.
	const qboolean is_manual_blocking = (pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) ? qtrue : qfalse;

	// Conditions that cancel perfect block
	if (is_manual_blocking == qfalse ||
		PM_SaberInBounce(new_move) == qtrue ||
		PM_SaberInMassiveBounce(pm->ps->torsoAnim) == qtrue ||
		PM_SaberInAttack(new_move) == qtrue)
	{
		pm->ps->userInt3 &= ~(1 << FLAG_PERFECTBLOCK); // Clear perfect block flag
	}
}

// Progress (0.0 - 1.0) of the torso animation of the entity that owns ps.
// This used to call CG_GetSelfTorsoAnimPoint(), which reads the torso of the
// *camera* entity (usually the player) - wrong for NPC attackers, and it
// crashed when that entity had no gent/ghoul2 (e.g. right after loading a save).
static float PM_GetTorsoAnimPoint(const playerState_t* ps)
{
	if (ps->clientNum < 0 || ps->clientNum >= MAX_GENTITIES)
	{
		return 0.0f;
	}
	const gentity_t* ent = &g_entities[ps->clientNum];
	if (!ent->inuse || !ent->client || &ent->client->ps != ps
		|| ent->playerModel < 0 || ent->playerModel >= ent->ghoul2.size() || ent->lowerLumbarBone < 0)
	{
		return 0.0f;
	}

	float current = 0.0f;
	int start = 0;
	int end = 0;
	if (gi.G2API_GetBoneAnimIndex(const_cast<CGhoul2Info*>(&ent->ghoul2[ent->playerModel]), ent->lowerLumbarBone,
		level.time, &current, &start, &end, nullptr, nullptr, nullptr) && end != start)
	{
		return (current - start) / (end - start);
	}
	return 0.0f;
}

//saber status utility tools
static qboolean PM_SaberInFullDamageMove(const playerState_t* ps)
{
	if (ps == NULL)
	{
		return qfalse;
	}

	const float torso_anim_point = PM_GetTorsoAnimPoint(ps);

	// Full damage conditions
	const qboolean inAttack = (PM_SaberInAttack(ps->saberMove) == qtrue) ? qtrue : qfalse;
	const qboolean inDamage = (PM_SaberInDamageMove(ps->saberMove) == qtrue) ? qtrue : qfalse;
	const qboolean inSpecial = (PM_SaberInSpecialAttack(ps->torsoAnim) == qtrue) ? qtrue : qfalse;
	const qboolean inDoDamageAnim = (PM_SaberDoDamageAnim(ps->torsoAnim) == qtrue) ? qtrue : qfalse;
	const qboolean inKick = (PM_KickMove(ps->saberMove) == qtrue) ? qtrue : qfalse;
	const qboolean inLock = (PM_InSaberLock(ps->torsoAnim) == qtrue) ? qtrue : qfalse;
	const qboolean inSuperBreak = (PM_SuperBreakWinAnim(ps->torsoAnim) == qtrue) ? qtrue : qfalse;

	if (inAttack == qtrue ||
		inDamage == qtrue ||
		inSpecial == qtrue ||
		(inDoDamageAnim == qtrue && inKick == qfalse && inLock == qfalse) ||
		inSuperBreak == qtrue)
	{
		// Invert BG partial windows → PM full windows
		switch (ps->torsoAnim)
		{
		case BOTH_ATTACK_BACK:
			if (torso_anim_point >= 0.30f && torso_anim_point <= 0.80f) { return qtrue; }
			break;

		case BOTH_A2_STABBACK1:
			if (torso_anim_point >= 0.40f && torso_anim_point <= 0.65f) { return qtrue; }
			break;

		case BOTH_CROUCHATTACKBACK1:
			if (torso_anim_point >= 0.25f && torso_anim_point <= 0.75f) { return qtrue; }
			break;

		case BOTH_BUTTERFLY_FL1_MD9:
		case BOTH_FJSS_TR_BL_MD9:
		case BOTH_BUTTERFLY_LEFT:
		case BOTH_BUTTERFLY_RIGHT:
		case BOTH_BUTTERFLY_FL1:
		case BOTH_BUTTERFLY_FR1:
		case BOTH_FJSS_TR_BL:
		case BOTH_FJSS_TL_BR:
			if (torso_anim_point >= 0.25f && torso_anim_point <= 0.90f) { return qtrue; }
			break;

		case BOTH_FORCELEAP2_T__B__PAL:
		case BOTH_FORCELEAP2_T__B_:
			if (torso_anim_point >= 0.50f && torso_anim_point <= 0.75f) { return qtrue; }
			break;

		case BOTH_JUMPFLIPSTABDOWN:
		case BOTH_JUMPFLIPSLASHDOWN1:
			if (torso_anim_point >= 0.20f && torso_anim_point <= 0.80f) { return qtrue; }
			break;

		case BOTH_ROLL_STAB:
			if (torso_anim_point >= 0.30f && torso_anim_point <= 0.75f) { return qtrue; }
			break;

		case BOTH_JUMPATTACK6:
			if (torso_anim_point >= 0.25f && torso_anim_point <= 0.90f) { return qtrue; }
			break;

		case BOTH_JUMPATTACK7:
			if (torso_anim_point >= 0.35f && torso_anim_point <= 0.90f) { return qtrue; }
			break;

		case BOTH_SPINATTACK6_GRIEV:
		case BOTH_SPINATTACK6:
			if (torso_anim_point >= 0.35f && torso_anim_point <= 0.80f) { return qtrue; }
			break;

		case BOTH_SPINATTACK7:
			if (torso_anim_point >= 0.45f && torso_anim_point <= 0.85f) { return qtrue; }
			break;

		case BOTH_FORCELONGLEAP_ATTACK:
		case BOTH_FORCEJUMPDASH_ATTACK:
			if (torso_anim_point >= 0.20f && torso_anim_point <= 0.80f) { return qtrue; }
			break;

		case BOTH_STABDOWN_STAFF_MD9:
		case BOTH_STABDOWN_BACKHAND_MD9:
		case BOTH_STABDOWN:
		case BOTH_STABDOWN_STAFF:
		case BOTH_STABDOWN_DUAL:
		case BOTH_STABDOWN_BACKHAND:
			if (torso_anim_point >= 0.50f && torso_anim_point <= 0.80f) { return qtrue; }
			break;

		case BOTH_SMASHDOWN_SINGLE_MD9:
		case BOTH_SMASHDOWN_SINGLE:
			if (torso_anim_point >= 0.10f && torso_anim_point <= 0.80f) { return qtrue; }
			break;

		case BOTH_SMASHDOWN_DUAL:
			if (torso_anim_point >= 0.45f && torso_anim_point <= 0.80f) { return qtrue; }
			break;

		case BOTH_SMASHDOWN_STAFF_MD9:
		case BOTH_SMASHDOWN_STAFF:
			if (torso_anim_point >= 0.20f && torso_anim_point <= 0.80f) { return qtrue; }
			break;

		case BOTH_A6_SABERPROTECT:
		case BOTH_A6_SABERPROTECT_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			if (torso_anim_point >= 0.30f && torso_anim_point <= 0.90f) { return qtrue; }
			break;

		case BOTH_A7_SOULCAL:
			if (torso_anim_point >= 0.25f && torso_anim_point <= 0.90f) { return qtrue; }
			break;

		case BOTH_A1_SPECIAL:
		case BOTH_A1_SPECIAL_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
		case BOTH_A2_SPECIAL:
		case BOTH_A3_SPECIAL:
			if (torso_anim_point >= 0.20f && torso_anim_point <= 0.90f) { return qtrue; }
			break;

		case BOTH_FLIP_ATTACK7:
			if (torso_anim_point >= 0.40f && torso_anim_point <= 0.90f) { return qtrue; }
			break;

		case BOTH_PULL_IMPALE_STAB:
		case BOTH_PULL_IMPALE_SWING:
			if (torso_anim_point >= 0.40f && torso_anim_point <= 0.70f) { return qtrue; }
			break;

		case BOTH_ALORA_SPIN_SLASH:
			if (torso_anim_point >= 0.22f && torso_anim_point <= 0.90f) { return qtrue; }
			break;

		case BOTH_A6_FB_MD9:
		case BOTH_A6_LR_MD9:
		case BOTH_A6_FB:
		case BOTH_A6_LR:
			if (torso_anim_point >= 0.45f && torso_anim_point <= 0.80f) { return qtrue; }
			break;

		default:
			break;
		}

		// If not blocked, full damage
		if (ps->saberBlocked == BLOCKED_NONE)
		{
			return qtrue;
		}
	}

	return qfalse;
}

qboolean PM_SaberInTransitionDamageMove(const playerState_t* ps)
{
	if (ps == NULL)
	{
		return qfalse;
	}

	// Transitional saber moves do damage only during transition
	const qboolean inTransition = (PM_SaberInTransition(ps->saberMove) == qtrue) ? qtrue : qfalse;

	if (inTransition == qtrue)
	{
		if (ps->saberBlocked == BLOCKED_NONE)
		{
			return qtrue;
		}
	}

	return qfalse;
}

qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps)
{
	if (ps == NULL)
	{
		return qfalse;
	}

	return (PM_SaberInFullDamageMove(ps) == qtrue) ? qtrue : qfalse;
}

extern qboolean PM_BounceAnim(int anim);
extern qboolean PM_SaberReturnAnim(int anim);

qboolean BG_InSlowBounce(const playerState_t* ps)
{
	//checks for a bounce/return animation in combination with the slow bounce flag
	if (ps->userInt3 & 1 << FLAG_SLOWBOUNCE
		&& (PM_BounceAnim(ps->torsoAnim) || PM_SaberReturnAnim(ps->torsoAnim)))
	{
		//in slow bounce
		return qtrue;
	}
	if (PM_SaberInBounce(ps->saberMove))
	{
		//in slow bounce
		return qtrue;
	}
	return qfalse;
}

qboolean PM_InSlowBounce(const playerState_t* ps)
{
	//checks for a bounce/return animation in combination with the slow bounce flag
	if (ps->userInt3 & 1 << FLAG_SLOWBOUNCE && (PM_BounceAnim(ps->torsoAnim)))
	{
		//in slow bounce
		return qtrue;
	}
	if (PM_SaberInBounce(ps->saberMove))
	{
		//in slow bounce
		return qtrue;
	}
	return qfalse;
}

///////////////////////////////////////// ledge grab /////////////////////////////////////////////////

//The height level at which you grab ledges.  In terms of player origin
constexpr auto LEDGEGRABMAXHEIGHT = 70.0f;
constexpr auto LEDGEGRABHEIGHT = 52.4f;
#define LEDGEVERTOFFSET			LEDGEGRABHEIGHT
constexpr auto LEDGEGRABMINHEIGHT = 40.0f;

//max distance you can be from the ledge for ledge grabbing to work
constexpr auto LEDGEGRABDISTANCE = 40.0f;

//min distance you can be from the ledge for ledge grab to work
constexpr auto LEDGEGRABMINDISTANCE = 22.0f;

//distance at which the animation grabs the ledge
constexpr auto LEDGEHOROFFSET = 22.3f;

//ledge grab size compensation:
//cg_players scales the model about the entity origin and then raises it by 24 * (scale - 1) so the feet stay on
//the bbox floor (origin - 24).  A point that is h above the origin on a normal size model therefore ends up
//(h + 24) * scale - 24 above the origin, and a point d in front of it ends up d * scale in front of it.
//The ledge offsets above are the hand position of the normal size model, so they are converted the same way.
constexpr auto LEDGEMODELFEETOFFSET = 24.0f;

static float PM_LedgeModelScale()
{
	if (!pm->gent)
	{
		return 1.0f;
	}
	const float scale = pm->gent->s.modelScale[2];

	if (scale <= 0.0f || scale == 1.0f)
	{
		//not scaled (0 is "no scale" for the renderer too)
		return 1.0f;
	}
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
static float PM_LedgeScaledHorOffset()
{
	const float scale = PM_LedgeModelScale();

	if (scale == 1.0f)
	{
		return LEDGEHOROFFSET;
	}
	const float min_offset = pm->maxs[0] + 1.0f;
	const float offset = LEDGEHOROFFSET * scale;
	return offset < min_offset ? min_offset : offset;
}

//how far in front of us the ledge may be (bigger models reach further)
static float PM_LedgeScaledDistance()
{
	const float scale = PM_LedgeModelScale();
	return scale > 1.0f ? LEDGEGRABDISTANCE * scale : LEDGEGRABDISTANCE;
}

//vertical climb speed factor for the pull up (bigger models have further to climb; smaller ones keep the normal
//speed so they also get up when the old, unscaled hang position had to be used)
static float PM_LedgeClimbScale()
{
	const float scale = PM_LedgeModelScale();
	return scale > 1.0f ? scale : 1.0f;
}

//Get the point in the leg animation and return a percentage of the current point in the anim between 0 and the total anim length (0.0f - 1.0f)
static float GetSelfLegAnimPointforLedge()
{
	float current = 0.0f;
	int end = 0;
	int start = 0;

	if (!!gi.G2API_GetBoneAnimIndex(&pm->gent->ghoul2[pm->gent->playerModel],
		pm->gent->rootBone,
		level.time,
		&current,
		&start,
		&end,
		nullptr,
		nullptr,
		nullptr))
	{
		const float percent_complete = (current - start) / (end - start);

		return percent_complete;
	}

	return 0.0f;
}

void G_LetGoOfWall(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}
	ent->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;

	if (PM_InReboundJump(ent->client->ps.legsAnim)
		|| PM_InReboundHold(ent->client->ps.legsAnim))
	{
		ent->client->ps.legsAnimTimer = 0;
	}
	if (PM_InReboundJump(ent->client->ps.torsoAnim)
		|| PM_InReboundHold(ent->client->ps.torsoAnim))
	{
		ent->client->ps.torsoAnimTimer = 0;
	}
}

void G_LetGoOfLedge(const gentity_t* ent)
{
	ent->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
	ent->client->ps.legsAnimTimer = 0;
	ent->client->ps.torsoAnimTimer = 0;
}

//lets go of a ledge
static void BG_LetGoofLedge(playerState_t* ps)
{
	ps->pm_flags &= ~PMF_STUCK_TO_WALL;
	ps->torsoAnimTimer = 0;
	ps->legsAnimTimer = 0;
}

static qboolean LedgeGrabableEntity(const int entityNum)
{
	//indicates if the given entity is an entity that can be ledgegrabbed.
	const gentity_t* ent = &g_entities[entityNum];

	switch (ent->s.eType)
	{
	case ET_PLAYER:
	case ET_ITEM:
	case ET_MISSILE:
		return qfalse;
	default:
		return qtrue;
	}
}

static void PM_SetVelocityforLedgeMove(playerState_t* ps, const int anim)
{
	vec3_t fwdAngles = {}, moveDir = {};
	const float animationpoint = GetSelfLegAnimPointforLedge();

	switch (anim)
	{
	case BOTH_LEDGE_GRAB_GALEN:
	case BOTH_LEDGE_HOLD_GALEN:
	case BOTH_LEDGE_HOLD_IDLE_GALEN:
	case BOTH_LEDGE_HOLD_MD9:
	case BOTH_LEDGE_GRAB_MD9:
	case BOTH_LEDGE_GRAB:
	case BOTH_LEDGE_HOLD:
		VectorClear(ps->velocity);
		return;
	case BOTH_LEDGE_LEFT_GALEN:
	case BOTH_LEDGE_LEFT_MD9:
	case BOTH_LEDGE_LEFT:
		if (animationpoint > .333 && animationpoint < .666)
		{
			VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);
			AngleVectors(fwdAngles, nullptr, moveDir, nullptr);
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
		if (animationpoint > .333 && animationpoint < .666)
		{
			VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);
			AngleVectors(fwdAngles, nullptr, moveDir, nullptr);
			VectorScale(moveDir, 30, moveDir);
			VectorCopy(moveDir, ps->velocity);
		}
		else
		{
			VectorClear(ps->velocity);
		}
		break;
	case BOTH_LEDGE_MERCPULL_GALEN:
	case BOTH_LEDGE_MERCPULL_MD9:
	case BOTH_LEDGE_MERCPULL:
		if (animationpoint > 0.8f && animationpoint < 0.925f)
		{
			vec3_t fwdAngles = {};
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
	}
}

// =====================================================================================================================
// Modern ledge grab (g_ledgeGrabModern 1, DH 2026-12-12: "er landet nie richtig" - make it as modern games do it;
// 0 = the old one). Same rules as MP (codemp/game/bg_pmove.c).
// - the ledge: the wall ahead and its top - level, at least LEDGE_DEPTH_MIN deep, with room to stand on it. The
//   hands' window is swept over the height this move covers, so a fast fall can't skip it. The player must be going at
//   it (pushing or moving that way; the old test looked at the world X speed only - no grab when running along Y)
// - no snap: the body goes from where the hands met the ledge to the hang spot in LEDGE_ALIGN_MS and turns to the wall
// - hanging: every move the body follows the edge (distance, height, facing). Shimmy moves while the clip's reaching
//   hand comes back (ledgeShimmyLeft / Right) and stops where the ledge ends, turns a corner or something is in the way
// - pull up: the box follows the clip (root motion tables from the clip's hands and feet, ledgeMercPull / Jedi) and
//   ends standing on the top, on the ground (no landing); cg_players draws the model off the box by what the clip moves
//   itself (BG_LedgeClimbDrawOffset), so nothing pops back at the end and the feet stay on the ledge
// - the mantle (DH 2026-12-13, g_ledgeGrabModern 1; 2 = without it): a top too low to hang from - less than a body's
//   length above the floor - is climbed straight onto. It is the merc pull up entered where its box is as high above
//   the hang spot as his is now (PM_CheckMantle); the rest of the clip takes him up and over as from a hang
// - back lets go (he drops where he hangs, nothing pushes him off the wall), back + jump kicks off the wall (the wall rebound)
// - scaled models: all of it scales with the model (as the old one)
// =====================================================================================================================
extern cvar_t* g_ledgeGrabModern;
extern cvar_t* g_ledgeGrabBigSpeed;
extern float pm_setAnimStartQ; // bg_panimate.cpp: the next anim set starts this far (0..1) through its clip
extern float PM_GetTimeScaleMod(const gentity_t* gent);

constexpr auto LEDGE_ALIGN_MS = 150.0f;		// grab: from where the hands met the ledge to the hang spot in this time
constexpr auto LEDGE_GRAB_GRACE = 8.0f;		// falling, the hands still catch a top this far below their window
constexpr auto LEDGE_DEPTH_MIN = 16.0f;		// the top must go this far back from the edge (a rail or a fence top: no grab)
constexpr auto LEDGE_TOP_STEP = 4.0f;		// ... and stay level within this
constexpr auto LEDGE_SHIMMY_STEP = 10.0f;	// one shimmy cycle moves this far along the edge (as the old shimmy)
constexpr auto LEDGE_HAND_WALL = 13.0f;		// the hands hold the edge this far to either side of the origin, to their outer edge:
constexpr auto LEDGE_HAND_FREE = 11.0f;		// the WALL set and the FREE set (their hand tags in the idles: 11.6 and 9.4)
constexpr auto LEDGE_SLIDE_SPEED = 30.0f;	// less than a shimmy step to the ledge's end: the hands slide there at this speed
constexpr auto LEDGE_CLIMB_UP = 77.4f;		// the box crosses the edge this high above the hang spot (1 over the top) ...
constexpr auto LEDGE_CLIMB_END_UP = 76.4f;	// ... and ends here, the feet on the top (LEDGEVERTOFFSET + 24) ...
constexpr auto LEDGE_CLIMB_END_FWD = 39.1f;	// ... this far past the hang spot, where the clip's last frame has the body
constexpr auto LEDGE_MANTLE_MIN_TOP = 18.0f;	// mantle: the top is this far above the feet or more (lower: the jump steps onto it) ...
constexpr auto LEDGE_MANTLE_RISE_MAX = 40.0f;	// ... and he rises no faster than this (a jump that still goes up may land on it)
constexpr auto LEDGE_MANTLE_ALIGN = 160.0f;		// while its box rises it comes to the hang distance at this speed ...
constexpr auto LEDGE_MANTLE_TURN = 480.0f;		// ... and he turns to the wall at this many degrees a second

struct ledgeSpot_t
{
	vec3_t face;	// the wall just under the top
	vec3_t normal;	// its normal, flat
	float top;		// the top's height
	float dist;		// origin to the wall, flat
};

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

// Galen's ledge anims do the same as the others
static int PM_LedgeBaseAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LEDGE_GRAB_GALEN:
		return BOTH_LEDGE_GRAB;
	case BOTH_LEDGE_HOLD_GALEN:
	case BOTH_LEDGE_HOLD_IDLE_GALEN:
		return BOTH_LEDGE_HOLD;
	case BOTH_LEDGE_LEFT_GALEN:
		return BOTH_LEDGE_LEFT;
	case BOTH_LEDGE_RIGHT_GALEN:
		return BOTH_LEDGE_RIGHT;
	case BOTH_LEDGE_MERCPULL_GALEN:
		return BOTH_LEDGE_MERCPULL;
	case BOTH_LEDGE_JEDIPULL_GALEN:
		return BOTH_LEDGE_JEDIPULL;
	default:
		return anim;
	}
}

static qboolean PM_LedgeGalen()
{
	// (SJE has no MD9 animation styles - g_ActivateAnimationStyle / PM_Animationstyletable: the plain sets for all)
	return qfalse;
}

// a value of a per-frame table at q = 0..1 through the clip (between frames: linear)
static float BG_LedgeTable(const float* tab, const int stride, const int frames, const float q)
{
	const float f = q * (frames - 1);
	const int i = static_cast<int>(f);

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
constexpr auto LEDGE_SET_FEET = 5.0f;		// the WALL set's balls of the feet are this far above the hang origin ...
constexpr auto LEDGE_SET_KNEES = 21.0f;		// ... its knees here ...
constexpr auto LEDGE_SET_REACH = 14.0f;		// ... and the FREE set swings this far in behind the wall's face
constexpr auto LEDGE_SET_GRAB_BLEND = 300;	// msec from the old grab clip to the WALL hang pose (the legs swing to the wall) ...
constexpr auto LEDGE_SET_FREE_BLEND = 200;	// ... and between the FREE set's clips, and out of a climb that ends crouched

struct ledgeClimb_t
{
	int anim;
	float up0, up1;			// 0..1 through the clip: the box rises between these ...
	float fwd, fwd0, fwd1;	// ... and goes this far past the hang spot between these
};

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
struct ledgeGrab_t
{
	int anim;
	int idle;		// the hang pose it ends in
	int free_ms;	// both hands hold the edge from here on
};

static const ledgeGrab_t ledgeGrabs[4] = {
	{ BOTH_LEDGE_WALL_GRAB, BOTH_LEDGE_WALL_IDLE, 930 },		// 37 frames, 1.20 s: the hands go on the top, then hold the edge
	{ BOTH_LEDGE_WALL_BIG_GRAB, BOTH_LEDGE_WALL_IDLE, 750 },	// 32 frames, 1.03 s: he falls onto the edge
	{ BOTH_LEDGE_FREE_GRAB, BOTH_LEDGE_FREE_IDLE, 1070 },		// 54 frames, 1.77 s
	{ BOTH_LEDGE_FREE_BIG_GRAB, BOTH_LEDGE_FREE_IDLE, 750 },	// 42 frames, 1.37 s: a run-up, the legs swing through
};
constexpr auto LEDGE_GRAB_SWING = 28.5f;	// the FREE grabs' feet swing this far in behind the wall's face ...
constexpr auto LEDGE_GRAB_SWING_LOW = -22.0f;	// ... from here above the hang origin (the box's bottom) up to the knees

static const ledgeGrab_t* BG_LedgeSetGrab(const int anim)
{
	for (int i = 0; i < 4; i++)
	{
		if (ledgeGrabs[i].anim == anim)
		{
			return &ledgeGrabs[i];
		}
	}
	return nullptr;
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

struct ledgeShimmy_t
{
	int anim;
	float side;			// -1 to his left, 1 to his right
	float step;			// the box goes this far along the edge in one cycle
	const float* tab;	// 0..1 of it per clip frame (nullptr: at a steady pace)
	int frames;
};

static const ledgeShimmy_t ledgeShimmies[6] = {
	{ BOTH_LEDGE_LEFT, -1.0f, LEDGE_SHIMMY_STEP, ledgeShimmyLeft, 41 },
	{ BOTH_LEDGE_RIGHT, 1.0f, LEDGE_SHIMMY_STEP, ledgeShimmyRight, 41 },
	{ BOTH_LEDGE_WALL_LEFT, -1.0f, 17.56f, ledgeWallLeft, 36 },
	{ BOTH_LEDGE_WALL_RIGHT, 1.0f, 17.43f, ledgeWallRight, 36 },
	{ BOTH_LEDGE_FREE_LEFT, -1.0f, 12.74f, nullptr, 0 },
	{ BOTH_LEDGE_FREE_RIGHT, 1.0f, 13.50f, nullptr, 0 },
};

static const ledgeShimmy_t* BG_LedgeShimmy(const int anim)
{
	const int base = PM_LedgeBaseAnim(anim);

	for (int i = 0; i < 6; i++)
	{
		if (ledgeShimmies[i].anim == base)
		{
			return &ledgeShimmies[i];
		}
	}
	return nullptr;
}

static float BG_LedgeShimmyAt(const ledgeShimmy_t* sh, const float q)
{
	return sh->tab ? BG_LedgeTable(sh->tab, 1, sh->frames, q) : Com_Clamp(0.0f, 1.0f, q);
}

static const ledgeClimb_t* BG_LedgeSetClimb(const int anim)
{
	for (int i = 0; i < 3; i++)
	{
		if (ledgeClimbs[i].anim == anim)
		{
			return &ledgeClimbs[i];
		}
	}
	return nullptr;
}

// a climb of the sets (these end on their origin and blend into what comes next)
qboolean BG_LedgeSetClimbAnim(const int anim)
{
	return BG_LedgeSetClimb(anim) ? qtrue : qfalse;
}

// the blend into a clip of the sets where the usual 100 msec show a jump (0: the usual); bg_panimate.cpp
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
	if (new_anim == BOTH_LEDGE_WALL_IDLE && PM_LedgeBaseAnim(old_anim) == BOTH_LEDGE_GRAB)
	{
		return LEDGE_SET_GRAB_BLEND;
	}
	if ((new_free && (old_free || PM_InLedgeMove(old_anim))) || (old_free && PM_InLedgeMove(new_anim))
		|| (BG_LedgeSetClimbAnim(old_anim) && !PM_InLedgeMove(new_anim)))
	{
		return LEDGE_SET_FREE_BLEND;
	}
	return 0;
}

static const float* BG_LedgePullTable(const int anim, int* frames)
{
	switch (PM_LedgeBaseAnim(anim))
	{
	case BOTH_LEDGE_JEDIPULL:
		*frames = 46;
		return &ledgeJediPull[0][0];
	case BOTH_LEDGE_MERCPULL:
		*frames = 40;
		return &ledgeMercPull[0][0];
	default:
		*frames = 0;
		return nullptr;
	}
}

// how far through a pull up (0..1) its box is 'up' (model units) above the hang spot: where the mantle enters the clip
static float BG_LedgePullProgressAt(const float* tab, const int frames, const float up)
{
	for (int i = 0; i < frames - 1; i++)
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
	const ledgeClimb_t* climb = tab ? nullptr : BG_LedgeSetClimb(anim);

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

// cg_players (modern ledge grab): how far to draw the model off its origin in a pull up, q = 0..1 through the clip -
// the box goes its own way (up, then over the edge), the drawn clip keeps its hands and feet on the ledge
void BG_LedgeClimbDrawOffset(const int anim, const float q, const float scale, float* up, float* fwd)
{
	float at[4] = {};

	*up = *fwd = 0.0f;
	if (!BG_LedgePullAt(anim, q, at))
	{
		return;
	}
	*up = (at[2] - at[0]) * scale;
	*fwd = (at[3] - at[1]) * scale;
}

static qboolean PM_LedgeModern()
{
	return g_ledgeGrabModern && g_ledgeGrabModern->integer ? qtrue : qfalse;
}

// (g_ledgeGrabModern 2: the modern ledge grab without the mantle)
static qboolean PM_LedgeMantleOn()
{
	return g_ledgeGrabModern && g_ledgeGrabModern->integer == 1 ? qtrue : qfalse;
}

// the box the ledge moves trace with: the standing box (the hold and the pull up run at the start of the move, before
// PM_SetBounds / PM_CheckDuck have set pm->mins / maxs - they are 0 there)
static float PM_LedgeHalfWidth()
{
	return pm->gent && pm->gent->maxs[0] > 0.0f ? pm->gent->maxs[0] : DEFAULT_MAXS_0;
}

static void PM_LedgeBoxTrace(trace_t* tr, const vec3_t from, const vec3_t to)
{
	vec3_t mins = { DEFAULT_MINS_0, DEFAULT_MINS_1, DEFAULT_MINS_2 }, maxs = { DEFAULT_MAXS_0, DEFAULT_MAXS_1, DEFAULT_MAXS_2 };

	if (pm->gent && pm->gent->client && pm->gent->maxs[0] > 0.0f)
	{
		VectorSet(mins, pm->gent->mins[0], pm->gent->mins[1], pm->gent->mins[2] < 0.0f ? pm->gent->mins[2] : DEFAULT_MINS_2);
		VectorSet(maxs, pm->gent->maxs[0], pm->gent->maxs[1],
			pm->gent->client->standheight > 0 ? pm->gent->client->standheight : DEFAULT_MAXS_2);
	}
	pm->trace(tr, from, mins, maxs, to, pm->ps->clientNum, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0), 0);
}

// distance from the wall at which the (scaled) model's hands are on the ledge - never inside the box. The box does
// not turn with him: at a wall that runs at a slant across the map's axes its corner comes first, and it needs up to
// 1.41 half widths of room. (2026-12-14, DH at the turned crate of duel_hangar: SP's box is 16 wide and stops 22.6
// from a wall at 45 degrees, the hang spot was 22.3 from it - in the wall, so nothing between about 35 and 55
// degrees could be hung on.)
static float PM_LedgeHangOffset(const vec3_t normal)
{
	const float min_offset = PM_LedgeHalfWidth() * (fabsf(normal[0]) + fabsf(normal[1])) + 1.0f;
	const float offset = LEDGEHOROFFSET * PM_LedgeModelScale();

	return offset < min_offset ? min_offset : offset;
}

// how far below the top the box hangs (the scaled model's hands on it)
static float PM_LedgeHangHeight()
{
	return PM_LedgeScaledHeight(LEDGEVERTOFFSET);
}

// the two sets: his animation set has all nine clips (a set without them - a Master set before 2026-12-13 - plays
// the old clips). Galen's hang pose is his own (the blades turned round): he plays the sets only in his own
// versions of all nine (his style's copy of the Master set has them), else his old clips
static qboolean PM_LedgeHasClips(const int first, const int last)
{
	if (!pm->gent || !pm->gent->client || !ValidAnimFileIndex(pm->gent->client->clientInfo.animFileIndex))
	{
		return qfalse;
	}
	const animation_t* animations = level.knownAnimFileSets[pm->gent->client->clientInfo.animFileIndex].animations;
	const qboolean own = PM_LedgeGalen();

	for (int i = first; i <= last; i++)
	{
		if (animations[i].numFrames < 2 || own && !G_AnimSetHasOwnVersion(pm->gent, i))
		{
			return qfalse;
		}
	}
	return qtrue;
}

static qboolean PM_LedgeSetsOn()
{
	return PM_LedgeHasClips(BOTH_LEDGE_WALL_IDLE, BOTH_LEDGE_FREE_CLIMB2);
}

// the sets' own grabs: all four of them too
static qboolean PM_LedgeGrabsOn()
{
	return PM_LedgeSetsOn() && PM_LedgeHasClips(BOTH_LEDGE_WALL_GRAB, BOTH_LEDGE_FREE_BIG_GRAB) ? qtrue : qfalse;
}

// What is a wall under a ledge: all he cannot go through but a body standing there - and the box of a crate (a solid
// thing that is no figure counts as a body to a trace: CONTENTS_THINGBOX meets it). 2026-12-19, DH: on a crate the game
// had made a thing (duel_hangar) he hung with the FREE set, his legs inside the crate.
#define LEDGE_WALL_MASK ((pm->tracemask & ~CONTENTS_BODY) | CONTENTS_THINGBOX)

// a wall under the ledge for the WALL set's feet: from the hang spot into the wall, at the balls of its feet and at its
// knees, as far as the FREE set swings in behind the wall's face (a body standing there is no wall)
static qboolean PM_LedgeWallUnder(const vec3_t hang, const vec3_t normal)
{
	const float reach = PM_LedgeHangOffset(normal) + LEDGE_SET_REACH * PM_LedgeModelScale();

	for (int i = 0; i < 2; i++)
	{
		trace_t tr;
		vec3_t from = {}, to = {};

		VectorCopy(hang, from);
		from[2] += PM_LedgeScaledHeight(i ? LEDGE_SET_KNEES : LEDGE_SET_FEET);
		VectorMA(from, -reach, normal, to);
		pm->trace(&tr, from, nullptr, nullptr, to, pm->ps->clientNum, LEDGE_WALL_MASK,
			static_cast<EG2_Collision>(0), 0);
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

	for (int i = 0; i < 4; i++)
	{
		trace_t tr;
		vec3_t from = {}, to = {};

		VectorCopy(hang, from);
		from[2] += PM_LedgeScaledHeight(heights[i]);
		VectorMA(from, -reach, normal, to);
		pm->trace(&tr, from, nullptr, nullptr, to, pm->ps->clientNum, LEDGE_WALL_MASK,
			static_cast<EG2_Collision>(0), 0);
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
		const float speed = sqrtf((into > 0.0f ? into * into : 0.0f) + (fall > 0.0f ? fall * fall : 0.0f));
		const float big_speed = g_ledgeGrabBigSpeed ? g_ledgeGrabBigSpeed->value : 0.0f;
		const qboolean big = big_speed > 0.0f && speed >= big_speed ? qtrue : qfalse;

		if (PM_LedgeWallUnder(hang, normal))
		{
			return big ? BOTH_LEDGE_WALL_BIG_GRAB : BOTH_LEDGE_WALL_GRAB;
		}
		if (!PM_LedgeSwingBlocked(hang, normal))
		{
			return big ? BOTH_LEDGE_FREE_BIG_GRAB : BOTH_LEDGE_FREE_GRAB;
		}
	}
	return PM_LedgeGalen() ? BOTH_LEDGE_GRAB_GALEN : BOTH_LEDGE_GRAB;
}

// the hang pose there (the sets' loop on; set again while it plays, it is not started again)
static int PM_LedgeHoldAnim(const vec3_t hang, const vec3_t normal)
{
	if (PM_LedgeSetsOn())
	{
		return PM_LedgeWallUnder(hang, normal) ? BOTH_LEDGE_WALL_IDLE : BOTH_LEDGE_FREE_IDLE;
	}
	// (Galen with his idle loop, the others with the hold pose)
	return PM_LedgeGalen() ? BOTH_LEDGE_HOLD_IDLE_GALEN : BOTH_LEDGE_HOLD;
}

// (anim: PM_LedgeBaseAnim's)
static qboolean PM_LedgeHolding(const int anim)
{
	return anim == BOTH_LEDGE_HOLD || anim == BOTH_LEDGE_WALL_IDLE || anim == BOTH_LEDGE_FREE_IDLE ? qtrue : qfalse;
}

// a shimmy step there, to his left (-1) or right
static int PM_LedgeShimmyAnim(const vec3_t hang, const vec3_t normal, const int side)
{
	if (!PM_LedgeSetsOn())
	{
		if (PM_LedgeGalen())
		{
			return side < 0 ? BOTH_LEDGE_LEFT_GALEN : BOTH_LEDGE_RIGHT_GALEN;
		}
		return side < 0 ? BOTH_LEDGE_LEFT : BOTH_LEDGE_RIGHT;
	}
	if (PM_LedgeWallUnder(hang, normal))
	{
		return side < 0 ? BOTH_LEDGE_WALL_LEFT : BOTH_LEDGE_WALL_RIGHT;
	}
	return side < 0 ? BOTH_LEDGE_FREE_LEFT : BOTH_LEDGE_FREE_RIGHT;
}

// the pull up there (as the old one: the jedi's with the saber off, else the merc's; the WALL set has one for both)
static int PM_LedgePullUpAnim(const vec3_t hang, const vec3_t normal)
{
	const qboolean jedi = pm->ps->weapon == WP_SABER && !pm->ps->SaberActive() ? qtrue : qfalse;

	if (!PM_LedgeSetsOn())
	{
		if (PM_LedgeGalen())
		{
			return jedi ? BOTH_LEDGE_JEDIPULL_GALEN : BOTH_LEDGE_MERCPULL_GALEN;
		}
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

// the legs anim's length as its timer counts it down (a held anim's timer starts at (frames - 1) * frame time)
static float PM_LedgeAnimDur(const playerState_t* ps)
{
	if (!pm->gent || !pm->gent->client || !ValidAnimFileIndex(pm->gent->client->clientInfo.animFileIndex)
		|| ps->legsAnim < 0 || ps->legsAnim >= MAX_ANIMATIONS)
	{
		return 0.0f;
	}
	const animation_t& anim = level.knownAnimFileSets[pm->gent->client->clientInfo.animFileIndex].animations[ps->legsAnim];
	const float time_scale_mod = PM_GetTimeScaleMod(pm->gent);
	return (anim.numFrames - 1) * fabsf(static_cast<float>(anim.frameLerp)) / (time_scale_mod > 0.0f ? time_scale_mod : 1.0f);
}

// 0..1 through the legs anim, msec later
static float PM_LedgeAnimProgress(const playerState_t* ps, const int msec)
{
	const float dur = PM_LedgeAnimDur(ps);

	if (dur <= 0.0f)
	{
		return 1.0f;
	}
	return Com_Clamp(0.0f, 1.0f, (dur - ps->legsAnimTimer + msec) / dur);
}

// a grab of the sets, so far through it that both hands hold the edge: it counts as hanging
static qboolean PM_LedgeGrabFree(const playerState_t* ps, const ledgeGrab_t* grab)
{
	return PM_LedgeAnimDur(ps) - ps->legsAnimTimer >= grab->free_ms ? qtrue : qfalse;
}

// the ledge of the wall a trace ahead has met ('wall'): its top lo..hi above the origin, deep and level enough to be held
static qboolean PM_LedgeAt(const vec3_t origin, const vec3_t dir, const float lo, const float hi, const trace_t* wall,
	ledgeSpot_t* ls)
{
	trace_t tr;
	vec3_t from = {}, to = {}, in = {};
	const float reach = PM_LedgeScaledDistance();

	// its top: down from the top of the window, just inside the wall
	VectorMA(wall->endpos, 1.0f, dir, in);
	VectorSet(from, in[0], in[1], origin[2] + hi);
	VectorSet(to, in[0], in[1], origin[2] + lo);
	pm->trace(&tr, from, nullptr, nullptr, to, pm->ps->clientNum, pm->tracemask, static_cast<EG2_Collision>(0), 0);
	if (tr.startsolid || tr.fraction >= 1.0f || tr.plane.normal[2] < 0.7f || !LedgeGrabableEntity(tr.entityNum))
	{
		return qfalse;
	}
	ls->top = tr.endpos[2];
	// the wall just under the top: where the hands go, and which way it faces
	VectorSet(from, origin[0], origin[1], ls->top - 1.0f);
	VectorMA(from, reach + 8.0f, dir, to);
	pm->trace(&tr, from, nullptr, nullptr, to, pm->ps->clientNum, pm->tracemask, static_cast<EG2_Collision>(0), 0);
	if (tr.startsolid || tr.fraction >= 1.0f || fabsf(tr.plane.normal[2]) > 0.3f || !LedgeGrabableEntity(tr.entityNum))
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
	pm->trace(&tr, from, nullptr, nullptr, to, pm->ps->clientNum, pm->tracemask, static_cast<EG2_Collision>(0), 0);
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
	vec3_t from = {}, to = {}, mins = {}, maxs = {};
	const float reach = PM_LedgeScaledDistance();

	for (int i = 0; i < 3; i++)
	{
		VectorCopy(origin, from);
		from[2] += i == 1 ? (lo + hi) * 0.5f : lo;
		VectorMA(from, reach, dir, to);
		maxs[2] = i == 2 ? hi - lo : 0.0f;
		pm->trace(&tr, from, i == 2 ? mins : nullptr, i == 2 ? maxs : nullptr, to, pm->ps->clientNum, pm->tracemask,
			static_cast<EG2_Collision>(0), 0);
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
	vec3_t from = {}, up = {}, over = {}, down = {};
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
	vec3_t to = {};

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
	PM_SetAnim(pm, SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_OVERRIDE);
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
	vec3_t p = {};
	const float vert = PM_LedgeHangHeight();

	VectorMA(ps->origin, out, side, p);
	return PM_LedgeFind(p, fwd, vert - 12.0f, vert + 12.0f, &there)
		&& fabsf(there.top - here->top) <= LEDGE_TOP_STEP * 2.0f
		&& DotProduct(there.normal, here->normal) >= 0.95f ? qtrue : qfalse;
}

// how far the shimmy can still go that way (side: along the wall), 0..max: until the leading hand is at the ledge's end
// or where it turns a corner (there are no corner clips), or the box meets something
// (2026-12-13: it looked for the ledge 23 to the side of the origin and stopped a hand's width and more short of the end)
static float PM_LedgeWayOn(const playerState_t* ps, const vec3_t fwd, const vec3_t side, const vec3_t hang,
	const ledgeSpot_t* here, const float max)
{
	trace_t tr;
	vec3_t p = {};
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

// A pull up entered from the air (the mantle) starts where he met the wall: while its box is still below the edge
// (box_up above the hang spot) it comes to the hang distance and he turns to the wall, at a steady pace, so the clip
// takes him straight over the edge and far enough onto the top. From a hang he is there already: nothing moves.
static void PM_LedgeMantleAlign(playerState_t* ps, const float box_up, vec3_t move)
{
	ledgeSpot_t ls;
	vec3_t fwd_angles = {}, fwd = {}, hang = {}, flat = {};
	const float top = PM_LedgeHangHeight() - box_up; // the top above the origin now

	VectorSet(fwd_angles, 0, ps->viewangles[YAW], 0);
	AngleVectors(fwd_angles, fwd, nullptr, nullptr);
	if (!PM_LedgeFind(ps->origin, fwd, top - 12.0f, top + 12.0f, &ls))
	{
		return;
	}
	PM_LedgeHangSpot(ps->origin, &ls, hang);
	VectorSet(flat, hang[0] - ps->origin[0], hang[1] - ps->origin[1], 0.0f);
	const float len = VectorNormalize(flat);
	if (len > 0.5f)
	{
		// (by pml.msec: pml.frametime is not set yet where the ledge move runs - PmoveSingle, before the move's own set-up)
		const float step = LEDGE_MANTLE_ALIGN * pml.msec * 0.001f;
		VectorMA(move, len < step ? len : step, flat, move);
	}
	const float turn = AngleSubtract(vectoyaw(ls.normal) + 180.0f, ps->viewangles[YAW]);
	if (fabsf(turn) > 0.5f)
	{
		const float step = LEDGE_MANTLE_TURN * pml.msec * 0.001f;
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
	const float end_fwd = PM_LedgePullEndFwd(PM_LedgePullUpAnim(hang, ls->normal), hang, ls->normal);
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
			vec3_t side = {}, there = {};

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
	const int anim = PM_LedgeBaseAnim(ps->legsAnim);
	const ledgeGrab_t* grab = BG_LedgeSetGrab(anim);	// (a grab of the sets)
	const float scale = PM_LedgeModelScale();
	const float vert = PM_LedgeHangHeight();
	// (the grab window starts no higher than a normal sized one's, PM_CheckGrabModern: so does the align window)
	const float align_lo = (vert < LEDGEVERTOFFSET ? vert : LEDGEVERTOFFSET) - 40.0f;
	vec3_t fwd_angles = {}, fwd = {}, right = {}, move = {}, hang = {};
	ledgeSpot_t ls;
	qboolean aligned = qtrue;
	float frac = 1.0f;

	VectorSet(fwd_angles, 0, ps->viewangles[YAW], 0);
	AngleVectors(fwd_angles, fwd, right, nullptr);

	if (BG_LedgePullAnim(anim))
	{
		// pulling up: the box follows the clip's own root motion (the sets' climbs: the path of their parts)
		const qboolean done = ps->legsAnimTimer <= 50 ? qtrue : qfalse;
		const float q0 = PM_LedgeAnimProgress(ps, 0);
		const float q1 = done ? 1.0f : PM_LedgeAnimProgress(ps, pml.msec);
		float at0[4] = {}, at1[4] = {};
		const qboolean tab = BG_LedgePullAt(ps->legsAnim, q0, at0) && BG_LedgePullAt(ps->legsAnim, q1, at1)
			? qtrue : qfalse;

		if (tab && at0[1] <= 0.0f)
		{
			// still below the edge (the mantle: to the hang distance, facing the wall)
			const float yaw_was = ps->viewangles[YAW];
			PM_LedgeMantleAlign(ps, at0[0] * scale, move);
			if (pm->gent && ps->viewangles[YAW] != yaw_was)
			{
				// (the turn stays, as the hang's: by the client's own angles)
				SetClientViewAngle(pm->gent, ps->viewangles);
				ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
			}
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
			vec3_t down = {};

			VectorCopy(ps->origin, down);
			down[2] -= (LEDGE_CLIMB_UP - LEDGE_CLIMB_END_UP) * scale + 2.0f;
			PM_LedgeBoxTrace(&tr, ps->origin, down);
			if (!tr.startsolid && tr.fraction < 1.0f && tr.plane.normal[2] >= 0.7f)
			{
				VectorCopy(tr.endpos, ps->origin);
				ps->groundEntityNum = tr.entityNum;
			}
			ps->pm_flags &= ~PMF_STUCK_TO_WALL;
			ps->legsAnimTimer = ps->torsoAnimTimer = ps->weaponTime = 0;
			VectorClear(ps->velocity);
		}
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		return;
	}

	// hanging: the ledge again, every move (while the body still comes to the hang spot: a wider window)
	if (anim == BOTH_LEDGE_GRAB || grab)
	{
		const float elapsed = PM_LedgeAnimDur(ps) - ps->legsAnimTimer;
		if (elapsed < LEDGE_ALIGN_MS)
		{
			aligned = qfalse;
			frac = Com_Clamp(0.0f, 1.0f, pml.msec / (LEDGE_ALIGN_MS - elapsed));
		}
	}
	{
		// (still turning to a ledge grabbed to the side or behind: that way)
		qboolean found = PM_LedgeFind(ps->origin, fwd, aligned ? vert - 12.0f : align_lo, aligned ? vert + 12.0f : vert + 40.0f, &ls);

		for (int i = 0; i < 3 && !found && !aligned; i++)
		{
			vec3_t dir = {};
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
			|| ucmd->buttons & (BUTTON_USE_FORCE | BUTTON_FORCE_LIGHTNING
				| BUTTON_FORCE_DRAIN | BUTTON_FORCEGRIP | BUTTON_KICK | BUTTON_DASH)
			|| PM_LedgeBlockPressed(ps, ucmd)
			|| pm->gent && pm->gent->painDebounceTime > level.time
			|| ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			// lost the ledge, or a force power / block / kick / dash / pain: let go
			PM_LedgeLetGoModern(ps);
			return;
		}
	}
	PM_LedgeHangSpot(ps->origin, &ls, hang);
	VectorSubtract(hang, ps->origin, move);
	VectorScale(move, frac, move);
	{
		// face the wall (turning with the align)
		const float wall_yaw = vectoyaw(ls.normal) + 180.0f;
		ps->viewangles[YAW] = aligned ? wall_yaw : AngleNormalize360(ps->viewangles[YAW] + AngleSubtract(wall_yaw, ps->viewangles[YAW]) * frac);
		ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
		if (pm->gent)
		{
			SetClientViewAngle(pm->gent, ps->viewangles);
		}
	}

	if (aligned)
	{
		const ledgeShimmy_t* sh = BG_LedgeShimmy(anim);

		if (sh)
		{
			// shimmy: the body follows the reaching hand along the wall
			const float q0 = PM_LedgeAnimProgress(ps, 0);
			const float q1 = ps->legsAnimTimer <= 50 ? 1.0f : PM_LedgeAnimProgress(ps, pml.msec);
			const float left = (1.0f - BG_LedgeShimmyAt(sh, q0)) * sh->step * scale;
			vec3_t side = {};

			VectorScale(right, sh->side, side);
			{
				// (no further than the ledge holds the leading hand and the box has room)
				const float go = (BG_LedgeShimmyAt(sh, q1) - BG_LedgeShimmyAt(sh, q0)) * sh->step * scale;
				const float way = PM_LedgeWayOn(ps, fwd, side, hang, &ls, left > 2.0f ? left : 2.0f);

				VectorMA(move, go < way ? go : way, side, move);
			}
		}

		if (ps->legsAnimTimer <= 50)
		{
			// the grab or a shimmy cycle is over: hang on (the sets: by the wall under the ledge here)
			PM_SetAnim(pm, SETANIM_BOTH, PM_LedgeHoldAnim(hang, ls.normal), SETANIM_FLAG_OVERRIDE);
			ps->torsoAnimTimer = 500;
			ps->legsAnimTimer = 500;
			ps->weaponTime = ps->legsAnimTimer;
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
				// back: let go (not crouch: crouching in the air pulls the legs up, the body jumped up 24)
				PM_LedgeLetGoModern(ps);
				return;
			}
			if (ucmd->rightmove)
			{
				vec3_t side = {};
				const int step_anim = PM_LedgeShimmyAnim(hang, ls.normal, ucmd->rightmove < 0 ? -1 : 1);

				VectorScale(right, ucmd->rightmove < 0 ? -1.0f : 1.0f, side);
				if (PM_LedgeWayOn(ps, fwd, side, hang, &ls, BG_LedgeShimmy(step_anim)->step * scale)
					>= BG_LedgeShimmy(step_anim)->step * scale - 0.5f)
				{
					PM_SetAnim(pm, SETANIM_BOTH, step_anim, AFLAG_LEDGE);
					// (the timers still drop by this move's msec, with the box where it is: the step starts with the next move)
					ps->legsAnimTimer += pml.msec;
					ps->torsoAnimTimer += pml.msec;
				}
				else
				{
					// less than a step to the ledge's end (or to what is in the way): the hands slide the rest of it
					const float way = PM_LedgeWayOn(ps, fwd, side, hang, &ls, BG_LedgeShimmy(step_anim)->step * scale);
					const float go = LEDGE_SLIDE_SPEED * scale * pml.msec * 0.001f;	// (pml.frametime is not set yet here)

					VectorMA(move, go < way ? go : way, side, move);
					if (!grab)
					{
						ps->torsoAnimTimer = ps->legsAnimTimer = 500;
					}
				}
				ps->weaponTime = ps->legsAnimTimer;
			}
			else if ((ucmd->forwardmove > 0 || ucmd->upmove > 0) && PM_LedgeRoomToClimb(hang, &ls, 0.0f,
				PM_LedgePullEndFwd(PM_LedgePullUpAnim(hang, ls.normal), hang, ls.normal)))
			{
				// pull up (as the old one: the jedi pull up with the saber off, else the merc pull up; the sets: their climbs)
				PM_SetAnim(pm, SETANIM_BOTH, PM_LedgePullUpAnim(hang, ls.normal),
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
				ps->weaponTime = ps->legsAnimTimer;
			}
			else if ((ucmd->forwardmove > 0 || ucmd->upmove > 0) && PM_LedgeSideToClimb(ps, fwd, right, hang, &ls, move))
			{
				// no room to pull up here, but next to it (this move puts him there): pull up
				PM_SetAnim(pm, SETANIM_BOTH, PM_LedgePullUpAnim(hang, ls.normal),
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
				ps->weaponTime = ps->legsAnimTimer;
			}
			else
			{
				// (no room to pull up, but close by: PM_LedgeSideToClimb has him slide there)
				if (!grab)
				{
					ps->torsoAnimTimer = ps->legsAnimTimer = 500;
				}
				ps->weaponTime = ps->legsAnimTimer;
			}
		}
	}
	PM_LedgeMoveBox(ps, move);
	ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
}

// both hands go on the ledge: the saber off, a gun away (as the old ledge grab)
static void PM_LedgeHandsFree()
{
	pm->ps->weaponTime = 0;
	pm->ps->saberMove = 0;
	pm->cmd.upmove = 0;
	//We are clear to latch to the wall
	if (pm->ps->SaberActive())
	{
		pm->ps->SaberDeactivate();
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/saber/saberoff.mp3");
	}
	else if (PM_IsGunner() == qtrue)
	{
		G_SetWeapon(pm->gent, WP_NONE);
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/change.wav");
	}
}

// The mantle keeps a gun in his hand - it is over in a second, and with the hang's rule he stood on the crate with
// nothing in his hand. A lightsaber goes off as at the hang (DH 2026-12-13): both hands are on the top. A swing ends.
static void PM_LedgeMantleHands()
{
	pm->ps->weaponTime = 0;
	pm->cmd.upmove = 0;
	if (pm->ps->weapon == WP_SABER)
	{
		pm->ps->saberMove = LS_NONE;
		pm->ps->saberBlocked = BLOCKED_NONE;
		if (pm->ps->SaberActive())
		{
			pm->ps->SaberDeactivate();
			G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/saber/saberoff.mp3");
		}
	}
}

// The mantle (DH 2026-12-13): the top ahead is too low to hang from - his feet would be in the floor -, but more than
// a step above his feet: he climbs straight onto it. The hands go on the top where he is, and the merc pull up takes
// him up from there: the clip is entered at the frame its box is as high above the hang spot as his is now
// (pm_setAnimStartQ), PM_LedgeMoveModern does the rest as after a hang. In the air only, pushing forward, by the ledge
// grab's rules (PM_CheckGrab); not while the jump still takes him up - it may land on the top.
static qboolean PM_CheckMantle(const vec3_t fwd)
{
	ledgeSpot_t ls;
	trace_t tr;
	vec3_t hang = {}, spot = {};
	const float scale = PM_LedgeModelScale();
	const float vert = PM_LedgeHangHeight();
	const int pull = PM_LedgeGalen() ? BOTH_LEDGE_MERCPULL_GALEN : BOTH_LEDGE_MERCPULL;
	int frames = 0;
	const float* tab = BG_LedgePullTable(BOTH_LEDGE_MERCPULL, &frames);

	if (!PM_LedgeMantleOn() || !tab || pm->cmd.forwardmove <= 0 || pm->ps->velocity[2] > LEDGE_MANTLE_RISE_MAX
		|| !PM_HasAnimation(pm->gent, pull))
	{
		return qfalse;
	}
	// a top from a step above his feet up to where he would hang with his feet on the floor
	if (!PM_LedgeFind(pm->ps->origin, fwd, DEFAULT_MINS_2 + LEDGE_MANTLE_MIN_TOP, vert, &ls))
	{
		return qfalse;
	}
	const float up = pm->ps->origin[2] - (ls.top - vert); // his box is this far above the hang spot
	const float q = BG_LedgePullProgressAt(tab, frames, up / scale);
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
	pm_setAnimStartQ = q;
	PM_SetAnim(pm, SETANIM_BOTH, pull, SETANIM_FLAG_RESTART | SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	pm_setAnimStartQ = -1.0f;
	PM_AddEvent(EV_JUMP); // the grab's sound
	pm->ps->pm_flags |= PMF_STUCK_TO_WALL;
	// the rest of the clip (PM_LedgeAnimProgress reads the progress off the timer)
	pm->ps->legsAnimTimer = pm->ps->torsoAnimTimer = static_cast<int>(PM_LedgeAnimDur(pm->ps) * (1.0f - q) + 0.5f);
	pm->ps->weaponTime = pm->ps->legsAnimTimer;
	return qtrue;
}

// the hang spot holds the ledge: from there, facing the wall, the search the hang makes every move
// (PM_LedgeMoveModern, once the body is there) finds a ledge again. (2026-12-14, kejim_post: a wall with a trim
// 8 under its top and 8 out - the grab found the wall below the trim, the hang found the trim, which is no
// ledge, and let go 0.2 s after the grab started)
static qboolean PM_LedgeHeldAt(const vec3_t hang, const ledgeSpot_t* ls)
{
	const float vert = PM_LedgeHangHeight();
	vec3_t to_wall = {};
	ledgeSpot_t held;

	VectorScale(ls->normal, -1.0f, to_wall);
	return PM_LedgeFind(hang, to_wall, vert - 12.0f, vert + 12.0f, &held);
}

// modern ledge grab: grab the ledge the player is going at (see PM_LedgeMoveModern)
static void PM_CheckGrabModern()
{
	vec3_t fwd_angles = {}, fwd = {}, right = {}, dirs[2] = {}, hang = {};
	ledgeSpot_t ls;
	trace_t tr;
	float lo = PM_LedgeScaledHeight(LEDGEGRABMINHEIGHT);
	float hi = PM_LedgeScaledHeight(LEDGEGRABMAXHEIGHT);
	const float dz = pm->ps->velocity[2] * pml.frametime;
	int num_dirs = 0, i;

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
	VectorSet(fwd_angles, 0, pm->ps->viewangles[YAW], 0);
	AngleVectors(fwd_angles, fwd, right, nullptr);
	if (pm->cmd.forwardmove > 0 || pm->ps->velocity[0] * fwd[0] + pm->ps->velocity[1] * fwd[1] > 50.0f)
	{
		VectorCopy(fwd, dirs[num_dirs]);
		num_dirs++;
	}
	if (pm->cmd.rightmove)
	{
		VectorScale(right, pm->cmd.rightmove > 0 ? 1.0f : -1.0f, dirs[num_dirs]);
		num_dirs++;
	}
	else if (pm->cmd.forwardmove < 0)
	{
		VectorScale(fwd, -1.0f, dirs[num_dirs]);
		num_dirs++;
	}
	for (i = 0; i < num_dirs; i++)
	{
		if (PM_LedgeFind(pm->ps->origin, dirs[i], lo, hi, &ls))
		{
			break;
		}
	}
	if (i < num_dirs)
	{
		// room to hang there (the body goes there in LEDGE_ALIGN_MS) and to pull up from there, and the hang there
		// holds the ledge
		PM_LedgeHangSpot(pm->ps->origin, &ls, hang);
		PM_LedgeBoxTrace(&tr, pm->ps->origin, hang);
		if (tr.fraction < 1.0f || tr.startsolid
			|| !PM_LedgeRoomToClimb(hang, &ls, 0.0f, PM_LedgePullEndFwd(-1, hang, ls.normal))
			|| !PM_LedgeHeldAt(hang, &ls))
		{
			i = num_dirs;
		}
	}
	if (i == num_dirs)
	{
		// nothing to hang from: a lower top ahead is climbed straight onto (the mantle)
		PM_CheckMantle(fwd);
		return;
	}

	// (the sets' own grabs: by the speed he meets the ledge with)
	const int grab_anim = PM_LedgeGrabAnim(hang, ls.normal);

	PM_LedgeHandsFree();
	// no snap and no turn here: PM_LedgeMoveModern takes him to the hang spot, facing the wall
	VectorClear(pm->ps->velocity);
	PM_RemoveSprintFlag(qtrue); // (2026-12-14) on the ledge he no longer sprints
	PM_GrabWallForJump(grab_anim);
	pm->ps->weaponTime = pm->ps->legsAnimTimer;
}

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
			vec3_t traceTo = {}, trace_from = {}, fwd = {}, fwdAngles = {};
			trace_t trace;

			VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);
			AngleVectors(fwdAngles, fwd, nullptr, nullptr);
			VectorNormalize(fwd);

			VectorCopy(ps->origin, trace_from);
			{
				//scaled models hang at their scaled hand height (or at the normal one if that spot was blocked
				//when grabbing), so check just below the lower of the two - it is below the ledge in both cases
				const float scaled_height = PM_LedgeScaledHeight(LEDGEGRABHEIGHT);
				trace_from[2] += (scaled_height < LEDGEGRABHEIGHT ? scaled_height : LEDGEGRABHEIGHT) - 1;
			}

			VectorMA(trace_from, PM_LedgeScaledDistance(), fwd, traceTo);

			gi.trace(&trace, trace_from, nullptr, nullptr, traceTo, ps->clientNum, pm->tracemask,
				static_cast<EG2_Collision>(0), 0);

			if (trace.fraction == 1 || !LedgeGrabableEntity(trace.entityNum)
				|| pm->cmd.buttons & BUTTON_USE_FORCE
				|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
				|| pm->cmd.buttons & BUTTON_FORCE_DRAIN
				|| pm->cmd.buttons & BUTTON_FORCEGRIP
				|| PM_LedgeBlockPressed(pm->ps, &pm->cmd)
				|| pm->cmd.buttons & BUTTON_KICK
				|| pm->cmd.buttons & BUTTON_DASH
				|| pm->gent->painDebounceTime > level.time
				|| pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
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

		if (ps->legsAnimTimer <= 50)
		{
			//Try switching to idle
			if (ps->legsAnim == BOTH_LEDGE_MERCPULL)
			{
				//pull up done, bail.
				ps->pm_flags &= ~PMF_STUCK_TO_WALL;
			}
			else
			{
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_LEDGE_HOLD, SETANIM_FLAG_OVERRIDE);
				ps->torsoAnimTimer = 500;
				ps->legsAnimTimer = 500;
				//hold weapontime so people can't do attacks while in ledgegrab
				ps->weaponTime = ps->legsAnimTimer;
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
					PM_SetAnim(pm, SETANIM_BOTH, BOTH_LEDGE_LEFT, AFLAG_LEDGE);
					//hold weapontime so people can't do attacks while in ledgegrab
					ps->weaponTime = ps->legsAnimTimer;
				}
				else
				{
					//shimmy right
					PM_SetAnim(pm, SETANIM_BOTH, BOTH_LEDGE_RIGHT, AFLAG_LEDGE);
					//hold weapontime so people can't do attacks while in ledgegrab
					ps->weaponTime = ps->legsAnimTimer;
				}
			}
			else if (ucmd->forwardmove < 0 || pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()
				|| pm->cmd.buttons & BUTTON_USE_FORCE
				|| pm->cmd.buttons & BUTTON_FORCE_LIGHTNING
				|| pm->cmd.buttons & BUTTON_FORCE_DRAIN
				|| pm->cmd.buttons & BUTTON_FORCEGRIP
				|| PM_LedgeBlockPressed(pm->ps, &pm->cmd)
				|| pm->cmd.buttons & BUTTON_KICK
				|| pm->cmd.buttons & BUTTON_DASH
				|| pm->gent->painDebounceTime > level.time)
			{
				//letting go
				BG_LetGoofLedge(ps);
			}
			else if (ucmd->forwardmove > 0)
			{
				//Pull up
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_LEDGE_MERCPULL,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS);
				//hold weapontime so people can't do attacks while in ledgegrab
				ps->weaponTime = ps->legsAnimTimer;
			}
			else
			{
				//keep holding on
				ps->torsoAnimTimer = 500;
				ps->legsAnimTimer = 500;
				//hold weapontime so people can't do attacks while in ledgegrab
				ps->weaponTime = ps->legsAnimTimer;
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

static qboolean LedgeTrace(trace_t* trace, vec3_t dir, float* lerpup, float* lerpfwd, float* lerpyaw)
{
	//scan for for a ledge in the given direction
	vec3_t traceTo = {}, trace_from = {}, wallangles = {};
	//the grab heights are where the hands are; scale them with the model (normal size: unchanged).
	//Bigger models keep the normal lowest grab height so they can still grab ledges at chest height
	//(they hang lower then, or as before if their body does not fit below the ledge).
	float grab_min_height = PM_LedgeScaledHeight(LEDGEGRABMINHEIGHT);

	if (grab_min_height > LEDGEGRABMINHEIGHT)
	{
		grab_min_height = LEDGEGRABMINHEIGHT;
	}
	float grab_max_height = PM_LedgeScaledHeight(LEDGEGRABMAXHEIGHT);

	if (grab_max_height - grab_min_height < LEDGEGRABMAXHEIGHT - LEDGEGRABMINHEIGHT)
	{
		//small models keep the normal size search window so they still find ledges
		grab_max_height = grab_min_height + (LEDGEGRABMAXHEIGHT - LEDGEGRABMINHEIGHT);
	}
	VectorMA(pm->ps->origin, PM_LedgeScaledDistance(), dir, traceTo);
	VectorCopy(pm->ps->origin, trace_from);

	trace_from[2] += grab_min_height;
	traceTo[2] += grab_min_height;

	gi.trace(trace, trace_from, nullptr, nullptr, traceTo, pm->ps->clientNum, pm->tracemask,
		static_cast<EG2_Collision>(0), 0);

	if (trace->fraction < 1 && LedgeGrabableEntity(trace->entityNum))
	{
		//hit a wall, pop into the wall and fire down to find top of wall
		VectorMA(trace->endpos, 0.5, dir, traceTo);

		VectorCopy(traceTo, trace_from);

		trace_from[2] += grab_max_height - grab_min_height;

		gi.trace(trace, trace_from, nullptr, nullptr, traceTo, pm->ps->clientNum, pm->tracemask,
			static_cast<EG2_Collision>(0), 0);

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

	VectorCopy(pm->ps->origin, trace_from);
	traceTo[2] -= 1;

	trace_from[2] = traceTo[2];

	gi.trace(trace, trace_from, nullptr, nullptr, traceTo, pm->ps->clientNum, pm->tracemask,
		static_cast<EG2_Collision>(0), 0);

	vectoangles(trace->plane.normal, wallangles);
	if (trace->fraction == 1.0
		|| wallangles[PITCH] > 20 || wallangles[PITCH] < -20
		|| !LedgeGrabableEntity(trace->entityNum))
	{
		//no ledge or too steep of a ledge
		return qfalse;
	}

	*lerpfwd = Distance(trace->endpos, trace_from) - PM_LedgeScaledHorOffset();
	*lerpyaw = vectoyaw(trace->plane.normal) + 180;
	return qtrue;
}

//check for ledge grab
// DH 2026-10-26: no ledge grab from the ground or a small hop (running past a ledge at head height, off a step or over a
// bump grabbed it): the feet must be g_ledgeGrabMinAir units or more above the floor, so a ledge has to be jumped up to.
// 0 = the old behaviour.
static qboolean PM_LedgeGrabHighEnough()
{
	const float min_air = g_ledgeGrabMinAir ? g_ledgeGrabMinAir->value : 0.0f;
	trace_t tr;
	vec3_t down = {};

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
	pm->trace(&tr, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask,
		static_cast<EG2_Collision>(0), 0);
	return tr.fraction < 1.0f || tr.startsolid ? qfalse : qtrue;
}

void PM_CheckGrab()
{
	vec3_t check_dir = {}, trace_to = {}, fwdAngles = {};
	trace_t trace;
	float lerpup = 0;
	float lerpfwd = 0;
	float lerpyaw = 0;
	qboolean skip_Cmdtrace = qfalse;
	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		//not in the air don't attempt a ledge grab
		return;
	}

	if (g_entities[pm->ps->clientNum].client->jetPackOn)
	{
		//don't do ledgegrab checks while using the jetpack
		return;
	}

	if (pm->gent->client->NPC_class == CLASS_SBD || pm->gent->client->NPC_class == CLASS_DROIDEKA)
	{
		//no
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

	if (!g_allowClimbing->integer)
	{
		return;
	}

	if (PM_InLedgeMove(pm->gent->client->ps.legsAnim)
		|| PM_InSpecialJump(pm->gent->client->ps.legsAnim)
		|| PM_CrouchAnim(pm->gent->client->ps.legsAnim)
		|| pm->ps->pm_flags & PMF_DUCKED)
	{
		//already on ledge, a spectator, or in a special jump
		return;
	}

	if (is_holding_block_button)
	{
		return;
	}

	if (pm->ps->velocity[0] == 0 && !PM_LedgeModern())
	{
		//Not moving forward
		return;
	}

	if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		return;
	}

	if (g_AllowLedgeGrab->integer == 0)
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
	AngleVectors(fwdAngles, check_dir, nullptr, nullptr);

	if (!VectorCompare(pm->ps->velocity, vec3_origin))
	{
		//player is moving
		if (LedgeTrace(&trace, check_dir, &lerpup, &lerpfwd, &lerpyaw))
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
				AngleVectors(fwdAngles, nullptr, check_dir, nullptr);
				VectorNormalize(check_dir);
			}
			else if (pm->cmd.rightmove < 0)
			{
				AngleVectors(fwdAngles, nullptr, check_dir, nullptr);
				VectorScale(check_dir, -1, check_dir);
				VectorNormalize(check_dir);
			}
		}
		else if (pm->cmd.forwardmove > 0)
		{
			//already tried this direction.
			return;
		}
		else if (pm->cmd.forwardmove < 0)
		{
			AngleVectors(fwdAngles, check_dir, nullptr, nullptr);
			VectorScale(check_dir, -1, check_dir);
			VectorNormalize(check_dir);
		}

		if (!LedgeTrace(&trace, check_dir, &lerpup, &lerpfwd, &lerpyaw))
		{
			//no dice
			return;
		}
	}

	VectorCopy(pm->ps->origin, trace_to);
	VectorMA(pm->ps->origin, lerpfwd, check_dir, trace_to);
	trace_to[2] += lerpup;

	//check to see if we can actually latch to that position.
	gi.trace(&trace, pm->ps->origin, pm->mins, pm->maxs, trace_to, pm->ps->clientNum, MASK_PLAYERSOLID,
		static_cast<EG2_Collision>(0), 0);

	if ((trace.fraction != 1 || trace.startsolid) && PM_LedgeModelScale() != 1.0f)
	{
		//the size compensated hang position is blocked, try the normal size one instead
		lerpup += PM_LedgeScaledHeight(LEDGEVERTOFFSET) - LEDGEVERTOFFSET;
		lerpfwd += PM_LedgeScaledHorOffset() - LEDGEHOROFFSET;

		VectorMA(pm->ps->origin, lerpfwd, check_dir, trace_to);
		trace_to[2] += lerpup;

		gi.trace(&trace, pm->ps->origin, pm->mins, pm->maxs, trace_to, pm->ps->clientNum, MASK_PLAYERSOLID,
			static_cast<EG2_Collision>(0), 0);
	}

	if (trace.fraction != 1 || trace.startsolid)
	{
		return;
	}

	//turn to face wall
	pm->ps->viewangles[YAW] = lerpyaw;
	PM_SetPMViewAngle(pm->ps, pm->ps->viewangles, &pm->cmd);
	pm->cmd.angles[YAW] = ANGLE2SHORT(pm->ps->viewangles[YAW]) - pm->ps->delta_angles[YAW];

	// you couldnt move
	pm->ps->weaponTime = 0;
	pm->ps->saberMove = 0;
	pm->cmd.upmove = 0;

	//We are clear to latch to the wall
	if (pm->ps->SaberActive())
	{
		pm->ps->SaberDeactivate();
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/saber/saberoff.mp3");
	}
	else
	{
		if (PM_IsGunner() == qtrue)
		{
			G_SetWeapon(pm->gent, WP_NONE);
			G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/change.wav");
		}
	}

	VectorCopy(trace.endpos, pm->ps->origin);
	VectorCopy(vec3_origin, pm->ps->velocity);
	PM_RemoveSprintFlag(qtrue);
	PM_GrabWallForJump(BOTH_LEDGE_GRAB);
	pm->ps->weaponTime = pm->ps->legsAnimTimer;
}