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

#ifdef _GAME //including game headers on cgame is FORBIDDEN ^_^
#include "g_local.h"
#endif

#include "bg_public.h"
#include "bg_vehicles.h"
#include <qcommon\q_shared.h>
#include "bg_weapons.h"
#include <string.h>

#ifdef _GAME //SP or gameside MP
extern vec3_t playerMins;
extern vec3_t playerMaxs;
extern void ChangeWeapon(const gentity_t* ent, int newWeapon);
extern int PM_AnimLength(const animNumber_t anim);
#endif

extern void BG_SetAnim(playerState_t* ps, const animation_t* animations, int setAnimParts, int anim, int setAnimFlags);
extern int BG_GetTime(void);
extern qboolean BG_SabersOff(const playerState_t* ps);

//Alright, actually, most of this file is shared between game and cgame for MP.
//I would like to keep it this way, so when modifying for SP please keep in
//mind the bgEntity restrictions imposed. -rww

#define	STRAFERAM_DURATION	8
#define	STRAFERAM_ANGLE		8

extern vmCvar_t g_vehicleModernControls;
extern vmCvar_t g_speederTurnScale;
#define SPEEDER_MODERN_TURN_FACTOR	48.0f
#define SPEEDER_MODERN_SLOW_TURN	2.0f
#define SPEEDER_MODERN_MAX_TURN		360.0f
#define SPEEDER_MODERN_TURN_GAIN	10.0f
#define SPEEDER_MODERN_TOP_TAPER	0.5f
#define SPEEDER_MODERN_BRAKE		1.5f
#define SPEEDER_MODERN_BOOST_ACCEL	3.0f
#define SPEEDER_MODERN_BOOST_EASE	1.0f

qboolean BG_VehicleModern(const Vehicle_t* p_veh)
{
	return (qboolean)(g_vehicleModernControls.integer && p_veh && p_veh->m_pVehicleInfo
		&& (p_veh->m_pVehicleInfo->type == VH_SPEEDER || p_veh->m_pVehicleInfo->type == VH_WALKER
			|| p_veh->m_pVehicleInfo->type == VH_ANIMAL || p_veh->m_pVehicleInfo->type == VH_FIGHTER)
		&& p_veh->m_pPilot && p_veh->m_pPilot->s.number < MAX_CLIENTS);
}

qboolean BG_SpeederModern(const Vehicle_t* p_veh)
{
	return (qboolean)(BG_VehicleModern(p_veh) && p_veh->m_pVehicleInfo->type == VH_SPEEDER);
}

float BG_VehApproachAngle(const float cur, const float target, const float maxRate, const float gain, const float dt)
{
	const float dif = AngleSubtract(target, cur);
	float step = fabsf(dif) * (1.0f - expf(-gain * dt));
	const float maxStep = maxRate * dt;
	if (step > maxStep) step = maxStep;
	if (step < 0.01f) step = fabsf(dif) < 0.01f ? fabsf(dif) : 0.01f;
	return AngleNormalize180(cur + (dif > 0.0f ? step : -step));
}

float BG_VehModernTurnRate(const Vehicle_t* p_veh, const float speed, const float topRate, const float slowFactor)
{
	const float speedMax = p_veh->m_pVehicleInfo->speedMax > 1.0f ? p_veh->m_pVehicleInfo->speedMax : 1.0f;
	const float s = fabsf(speed);
	float frac = s / speedMax;
	if (frac > 1.0f) frac = 1.0f;
	float rate = topRate * (slowFactor + (1.0f - slowFactor) * frac);
	if (s > speedMax) rate *= sqrtf(speedMax / s);
	if (rate > SPEEDER_MODERN_MAX_TURN) rate = SPEEDER_MODERN_MAX_TURN;
	return rate > 0.0f ? rate : 0.0f;
}

float BG_SpeederModernTurnRate(const Vehicle_t* p_veh, const float speed)
{
	return BG_VehModernTurnRate(p_veh, speed, p_veh->m_pVehicleInfo->turningSpeed * SPEEDER_MODERN_TURN_FACTOR
		* g_speederTurnScale.value, SPEEDER_MODERN_SLOW_TURN);
}

extern float BG_WalkerModernTurnRate(const Vehicle_t* p_veh);
extern float BG_AnimalModernTurnRate(const Vehicle_t* p_veh, float speed);
extern float BG_FighterArcadeTurnRate(const Vehicle_t* p_veh);
float BG_VehicleModernTurnRate(const Vehicle_t* p_veh, const float speed)
{
	if (!BG_VehicleModern(p_veh)) return 0.0f;
	switch (p_veh->m_pVehicleInfo->type)
	{
	case VH_SPEEDER: return BG_SpeederModernTurnRate(p_veh, speed);
	case VH_WALKER: return BG_WalkerModernTurnRate(p_veh);
	case VH_ANIMAL: return BG_AnimalModernTurnRate(p_veh, speed);
	case VH_FIGHTER: return BG_FighterArcadeTurnRate(p_veh);
	default: return 0.0f;
	}
}

void BG_VehModernThrottle(const Vehicle_t* p_veh, playerState_t* ps, const float speedInc, const float speedIdleDec,
	const float speedIdle, const float speedMin, const qboolean boosting, float* speedMax)
{
	const float topSpeed = p_veh->m_pVehicleInfo->speedMax;
	float frac = topSpeed > 0.0f ? ps->speed / topSpeed : 1.0f;
	frac = Com_Clamp(0.0f, 1.0f, frac);
	if (boosting && p_veh->m_ucmd.forwardmove >= 0 && speedInc)
		ps->speed += speedInc * SPEEDER_MODERN_BOOST_ACCEL;
	else if (p_veh->m_ucmd.forwardmove > 0 && speedInc)
	{
		const float want = p_veh->m_ucmd.forwardmove >= 127 ? topSpeed : topSpeed * p_veh->m_ucmd.forwardmove / 127.0f;
		if (ps->speed < want)
		{
			ps->speed += speedInc * (1.0f - (1.0f - SPEEDER_MODERN_TOP_TAPER) * frac * frac);
			if (ps->speed > want) ps->speed = want;
		}
		else if (ps->speed > want && ps->speed <= topSpeed)
		{
			ps->speed -= speedIdleDec;
			if (ps->speed < want) ps->speed = want;
		}
	}
	else if (p_veh->m_ucmd.forwardmove < 0)
	{
		if (ps->speed > speedIdle)
		{
			ps->speed -= speedInc * SPEEDER_MODERN_BRAKE * -p_veh->m_ucmd.forwardmove / 127.0f;
			if (ps->speed < speedIdle) ps->speed = speedIdle;
		}
		else if (ps->speed > speedMin) ps->speed -= speedIdleDec;
	}
	else if (ps->speed > 0.0f)
	{
		ps->speed -= speedIdleDec;
		if (ps->speed < 0.0f) ps->speed = 0.0f;
	}
	else if (ps->speed < 0.0f)
	{
		ps->speed += speedIdleDec;
		if (ps->speed > 0.0f) ps->speed = 0.0f;
	}
	if (!boosting && ps->speed > topSpeed)
	{
		ps->speed -= p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier * SPEEDER_MODERN_BOOST_EASE;
		if (ps->speed < topSpeed) ps->speed = topSpeed;
		if (speedMax && *speedMax < ps->speed) *speedMax = ps->speed;
	}
}

float BG_SpeederModernTurnFrac(const Vehicle_t* p_veh, const float speed)
{
	const float turnRate = BG_SpeederModernTurnRate(p_veh, speed);
	if (turnRate <= 0.0f || !p_veh->m_pPilot || !p_veh->m_pPilot->playerState) return 0.0f;
	float rate = AngleSubtract(p_veh->m_pPilot->playerState->viewangles[YAW], p_veh->m_vOrientation[YAW])
		* SPEEDER_MODERN_TURN_GAIN;
	rate = Com_Clamp(-turnRate, turnRate, rate);
	return rate / turnRate;
}

float BG_SpeederModernStrafeSpeed(const Vehicle_t* p_veh)
{
	const float perc = Com_Clamp(0.0f, 0.4f, p_veh->m_pVehicleInfo->strafePerc * 0.6f);
	return perc * p_veh->m_pVehicleInfo->speedMax;
}

static qboolean VEH_StartStrafeRam(Vehicle_t* p_veh, qboolean Right, int Duration)
{
	return qfalse;
}

#ifdef _GAME //game-only.. for now
// Like a think or move command, this updates various vehicle properties.
static qboolean Update(Vehicle_t* p_veh, const usercmd_t* pUcmd)
{
	if (!g_vehicleInfo[VEHICLE_BASE].Update(p_veh, pUcmd))
	{
		return qfalse;
	}

	// See whether this vehicle should be exploding.
	if (p_veh->m_iDieTime != 0)
	{
		p_veh->m_pVehicleInfo->DeathUpdate(p_veh);
	}

	// Update move direction.

	return qtrue;
}
#endif //_GAME

//MP RULE - ALL PROCESSMOVECOMMANDS FUNCTIONS MUST BE BG-COMPATIBLE!!!
//If you really need to violate this rule for SP, then use ifdefs.
//By BG-compatible, I mean no use of game-specific data - ONLY use
//stuff available in the MP bgEntity (in SP, the bgEntity is #defined
//as a gentity, but the MP-compatible access restrictions are based
//on the bgEntity structure in the MP codebase) -rww
// ProcessMoveCommands the Vehicle.
static void ProcessMoveCommands(Vehicle_t* p_veh)
{
	/************************************************************************************/
	/*  BEGIN   Here is where we move the vehicle (forward or back or whatever). BEGIN  */
	/************************************************************************************/

	// Basic safety: vehicle and parent entity/playerState must exist
	if (!p_veh || !p_veh->m_pParentEntity || !p_veh->m_pParentEntity->playerState)
	{
		Com_Printf("ProcessMoveCommands WARNING: invalid vehicle or parent playerState\n");
		return;
	}

	float speedInc = 0.0f, speedIdle = 0.0f, speedMin = 0.0f, speedMax = 0.0f;
	int   curTime = 0;

	playerState_t* parent_ps = p_veh->m_pParentEntity->playerState;

	// If we're flying, make us accelerate at 40% (about half) acceleration rate.
	if (p_veh->m_ulFlags & VEH_FLYING)
	{
		speedInc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier * 0.4f;
	}
	else if (!parent_ps->m_iVehicleNum)
	{
		// Drifts to a stop
		speedInc = 0.0f;
	}
	else
	{
		speedInc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
	}

	const float speedIdleDec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;

#ifdef _GAME
	curTime = level.time;
#elif _CGAME
	// FIXME: pass in ucmd? Not sure if this is reliable...
	curTime = pm->cmd.serverTime;
#endif
	const qboolean modern = BG_SpeederModern(p_veh);
	if (modern)
	{
		curTime = p_veh->m_ucmd.serverTime;
	}

	// Turbo trigger: pilot holding alt‑attack, vehicle supports turbo
	if (p_veh->m_pPilot &&
		(p_veh->m_ucmd.buttons & BUTTON_ALT_ATTACK) &&
		p_veh->m_pVehicleInfo->turboSpeed)
	{
		if ((parent_ps && parent_ps->electrifyTime > curTime) ||
			(p_veh->m_pPilot->playerState &&
				(p_veh->m_pPilot->playerState->weapon == WP_MELEE ||
					(p_veh->m_pPilot->playerState->weapon == WP_SABER))))
		{
			if (curTime - p_veh->m_iTurboTime > p_veh->m_pVehicleInfo->turboRecharge)
			{
				p_veh->m_iTurboTime = curTime + p_veh->m_pVehicleInfo->turboDuration;

				if (p_veh->m_pVehicleInfo->iTurboStartFX)
				{
					for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
					{
#ifdef _GAME
						if (p_veh->m_pParentEntity &&
							p_veh->m_pParentEntity->ghoul2 &&
							p_veh->m_pParentEntity->playerState)
						{
							// Play a one‑shot turbo start effect at each exhaust
							vec3_t     bolt_org = { 0 }, boltDir = { 0 };
							mdxaBone_t boltMatrix = { 0 };

							VectorSet(boltDir, 0.0f, p_veh->m_pParentEntity->playerState->viewangles[YAW], 0.0f);

							trap->G2API_GetBoltMatrix(p_veh->m_pParentEntity->ghoul2, 0, p_veh->m_iExhaustTag[i],
								&boltMatrix, boltDir, p_veh->m_pParentEntity->playerState->origin,
								level.time, NULL, p_veh->m_pParentEntity->modelScale);
							BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_org);
							BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, boltDir);
							G_PlayEffectID(p_veh->m_pVehicleInfo->iTurboStartFX, bolt_org, boltDir);
						}
#endif
					}
				}

				if (!modern)
				{
					parent_ps->speed = p_veh->m_pVehicleInfo->turboSpeed;
				}
			}
		}
	}

	// Slide breaking
	if (modern)
	{
		p_veh->m_ulFlags &= ~VEH_SLIDEBREAKING;
	}
	else if (p_veh->m_ulFlags & VEH_SLIDEBREAKING)
	{
		if (p_veh->m_ucmd.forwardmove >= 0)
		{
			p_veh->m_ulFlags &= ~VEH_SLIDEBREAKING;
		}
		parent_ps->speed = 0.0f;
	}
	else if (curTime > p_veh->m_iTurboTime &&
		!(p_veh->m_ulFlags & VEH_FLYING) &&
		p_veh->m_ucmd.forwardmove < 0 &&
		fabs(p_veh->m_vOrientation[ROLL]) > 25.0f)
	{
		p_veh->m_ulFlags |= VEH_SLIDEBREAKING;
	}

	// Determine max speed and jetpack flag based on turbo state
	if (curTime < p_veh->m_iTurboTime)
	{
		speedMax = p_veh->m_pVehicleInfo->turboSpeed;
		parent_ps->eFlags |= EF_JETPACK_ACTIVE;
	}
	else
	{
		speedMax = p_veh->m_pVehicleInfo->speedMax;
		parent_ps->eFlags &= ~EF_JETPACK_ACTIVE;
	}

	speedIdle = p_veh->m_pVehicleInfo->speedIdle;
	speedMin = p_veh->m_pVehicleInfo->speedMin;

	// Only adjust speed if we're moving or airborne
	if (modern && (parent_ps->speed || p_veh->m_ucmd.forwardmove || p_veh->m_ucmd.upmove > 0
		|| parent_ps->groundEntityNum == ENTITYNUM_NONE))
	{
		BG_VehModernThrottle(p_veh, parent_ps, speedInc, speedIdleDec, speedIdle, speedMin,
			curTime < p_veh->m_iTurboTime ? qtrue : qfalse, &speedMax);
	}
	else if (parent_ps->speed ||
		p_veh->m_ucmd.forwardmove ||
		p_veh->m_ucmd.upmove > 0 ||
		parent_ps->groundEntityNum == ENTITYNUM_NONE)
	{
		if (p_veh->m_ucmd.forwardmove > 0 && speedInc > 0.0f)
		{
			parent_ps->speed += speedInc;
		}
		else if (p_veh->m_ucmd.forwardmove < 0)
		{
			if (parent_ps->speed > speedIdle)
			{
				parent_ps->speed -= speedInc;
			}
			else if (parent_ps->speed > speedMin)
			{
				parent_ps->speed -= speedIdleDec;
			}
		}
		// No input, so coast to stop.
		else if (parent_ps->speed > 0.0f)
		{
			parent_ps->speed -= speedIdleDec;
			if (parent_ps->speed < 0.0f)
			{
				parent_ps->speed = 0.0f;
			}
		}
		else if (parent_ps->speed < 0.0f)
		{
			parent_ps->speed += speedIdleDec;
			if (parent_ps->speed > 0.0f)
			{
				parent_ps->speed = 0.0f;
			}
		}
	}
	else
	{
		if (!p_veh->m_pVehicleInfo->strafePerc)
		{
			// If in a strafe‑capable vehicle, clear strafing unless using alternate control scheme
			// p_veh->m_ucmd.rightmove = 0;
		}
	}

	// Clamp speed to allowed range
	if (parent_ps->speed > speedMax)
	{
		parent_ps->speed = speedMax;
	}
	else if (parent_ps->speed < speedMin)
	{
		parent_ps->speed = speedMin;
	}

#ifdef _GAME
	// as SP: an AI pilot can set his bike's speed himself, to keep up with whom he chases (AI_Vehicle.c)
	{
		extern qboolean Pilot_MatchSpeed(const gentity_t * pilot);
		if (p_veh->m_pPilot && Pilot_MatchSpeed((gentity_t*)p_veh->m_pPilot))
		{
			parent_ps->speed = ((gentity_t*)p_veh->m_pPilot)->client->ps.speed;
		}
	}
#endif

	// Electrified: slow movement
	if (parent_ps->electrifyTime > curTime)
	{
		parent_ps->speed *= p_veh->m_fTimeModifier / 60.0f;
	}

	/********************************************************************************/
	/*  END Here is where we move the vehicle (forward or back or whatever). END    */
	/************************************************************************************/
}

//MP RULE - ALL PROCESSORIENTCOMMANDS FUNCTIONS MUST BE BG-COMPATIBLE!!!
//If you really need to violate this rule for SP, then use ifdefs.
//By BG-compatible, I mean no use of game-specific data - ONLY use
//stuff available in the MP bgEntity (in SP, the bgEntity is #defined
//as a gentity, but the MP-compatible access restrictions are based
//on the bgEntity structure in the MP codebase) -rww
//Oh, and please, use "< MAX_CLIENTS" to check for "player" and not
//"!s.number", this is a universal check that will work for both SP
//and MP. -rww
// ProcessOrientCommands the Vehicle.

static void ProcessOrientCommands(const Vehicle_t* p_veh)
{
	/********************************************************************************/
	/*	BEGIN	Here is where make sure the vehicle is properly oriented.	BEGIN	*/
	/********************************************************************************/
	playerState_t* rider_ps = NULL;

	if (p_veh->m_pPilot)
	{
		rider_ps = p_veh->m_pPilot->playerState;
	}
	else
	{
		rider_ps = p_veh->m_pParentEntity->playerState;
	}
	const playerState_t* parent_ps = p_veh->m_pParentEntity->playerState;

#ifdef _GAME
	// as SP: an AI swoop pilot points his bike where he looks, moving or not (AI_Vehicle.c); players keep MP's handling
	{
		extern qboolean Pilot_AISteers(const bgEntity_t * pilot);
		if (p_veh->m_pPilot && Pilot_AISteers(p_veh->m_pPilot) && !(p_veh->m_ulFlags & (VEH_SLIDEBREAKING | VEH_OUTOFCONTROL)))
		{
			p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW];
			return;
		}
	}
#endif

	if (BG_SpeederModern(p_veh) && !(p_veh->m_ulFlags & VEH_OUTOFCONTROL))
	{
		const float dt = p_veh->m_fTimeModifier / 60.0f;
		if (dt > 0.0f)
		{
			p_veh->m_vOrientation[YAW] = BG_VehApproachAngle(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW],
				BG_SpeederModernTurnRate(p_veh, parent_ps->speed), SPEEDER_MODERN_TURN_GAIN, dt);
			if (parent_ps->electrifyTime > p_veh->m_ucmd.serverTime)
			{
				p_veh->m_vOrientation[YAW] += sin(p_veh->m_ucmd.serverTime / 1000.0f) * 3.0f * p_veh->m_fTimeModifier;
			}
		}
		return;
	}

	//p_veh->m_vOrientation[YAW] = 0.0f;//rider_ps->viewangles[YAW];
	float angDif = AngleSubtract(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW]);
	if (parent_ps && parent_ps->speed)
	{
		float s = parent_ps->speed;
		const float maxDif = p_veh->m_pVehicleInfo->turningSpeed * 4.0f; //magic number hackery
		if (s < 0.0f)
		{
			s = -s;
		}
		angDif *= s / p_veh->m_pVehicleInfo->speedMax;
		if (angDif > maxDif)
		{
			angDif = maxDif;
		}
		else if (angDif < -maxDif)
		{
			angDif = -maxDif;
		}
		p_veh->m_vOrientation[YAW] = AngleNormalize180(
			p_veh->m_vOrientation[YAW] - angDif * (p_veh->m_fTimeModifier * 0.2f));

		if (parent_ps->electrifyTime > pm->cmd.serverTime)
		{
			//do some crazy stuff
			p_veh->m_vOrientation[YAW] += sin(pm->cmd.serverTime / 1000.0f) * 3.0f * p_veh->m_fTimeModifier;
		}
	}

	/********************************************************************************/
	/*	END	Here is where make sure the vehicle is properly oriented.	END			*/
	/********************************************************************************/
}

#ifdef _GAME

extern int PM_AnimLength(const animNumber_t anim);

// This function makes sure that the vehicle is properly animated.
static void AnimateVehicle(Vehicle_t* p_veh)
{}

#endif //_GAME

//rest of file is shared

//NOTE NOTE NOTE NOTE NOTE NOTE
//I want to keep this function BG too, because it's fairly generic already, and it
//would be nice to have proper prediction of animations. -rww
// This function makes sure that the rider's in this vehicle are properly animated.
static void AnimateRiders(Vehicle_t* p_veh)
{
	animNumber_t Anim = BOTH_VS_IDLE;

	// Boarding animation.
	if (p_veh->m_iBoarding != 0)
	{
		// We've just started moarding, set the amount of time it will take to finish moarding.
		if (p_veh->m_iBoarding < 0)
		{
			// Boarding from left...
			if (p_veh->m_iBoarding == -1)
			{
				Anim = BOTH_VS_MOUNT_L;
			}
			else if (p_veh->m_iBoarding == -2)
			{
				Anim = BOTH_VS_MOUNT_R;
			}
			else if (p_veh->m_iBoarding == -3)
			{
				Anim = BOTH_VS_MOUNTJUMP_L;
			}
			else if (p_veh->m_iBoarding == VEH_MOUNT_THROW_LEFT)
			{
				Anim = BOTH_VS_MOUNTTHROW_R;
			}
			else if (p_veh->m_iBoarding == VEH_MOUNT_THROW_RIGHT)
			{
				Anim = BOTH_VS_MOUNTTHROW_L;
			}

			// Set the delay time (which happens to be the time it takes for the animation to complete).
			// NOTE: Here I made it so the delay is actually 40% (0.4f) of the animation time.
			const int iAnimLen = BG_AnimLength(p_veh->m_pPilot->localAnimIndex, Anim) * 0.4f;
			p_veh->m_iBoarding = BG_GetTime() + iAnimLen;
			// Set the animation, which won't be interrupted until it's completed.
			// TODO: But what if he's killed? Should the animation remain persistant???
			const int iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

			BG_SetAnim(p_veh->m_pPilot->playerState, bgAllAnims[p_veh->m_pPilot->localAnimIndex].anims,
				SETANIM_BOTH, Anim, iFlags);
		}

		return;
	}

	if (1)
		return;
}

#ifndef _GAME
void AttachRidersGeneric(const Vehicle_t* p_veh);
#endif

void G_SetSpeederVehicleFunctions(vehicleInfo_t* pVehInfo)
{
#ifdef _GAME
	pVehInfo->AnimateVehicle = AnimateVehicle;
	pVehInfo->AnimateRiders = AnimateRiders;
	//	pVehInfo->ValidateBoard				=		ValidateBoard;
	//	pVehInfo->SetParent					=		SetParent;
	//	pVehInfo->SetPilot					=		SetPilot;
	//	pVehInfo->AddPassenger				=		AddPassenger;
	//	pVehInfo->Animate					=		Animate;
	//	pVehInfo->Board						=		Board;
	//	pVehInfo->Eject						=		Eject;
	//	pVehInfo->EjectAll					=		EjectAll;
	//	pVehInfo->StartDeathDelay			=		StartDeathDelay;
	//	pVehInfo->DeathUpdate				=		DeathUpdate;
	//	pVehInfo->RegisterAssets			=		RegisterAssets;
	//	pVehInfo->Initialize				=		Initialize;
	pVehInfo->Update = Update;
	//	pVehInfo->UpdateRider				=		UpdateRider;
#endif

	//shared
	pVehInfo->ProcessMoveCommands = ProcessMoveCommands;
	pVehInfo->ProcessOrientCommands = ProcessOrientCommands;

#ifndef _GAME //cgame prediction attachment func
	pVehInfo->AttachRiders = AttachRidersGeneric;
#endif
	//	pVehInfo->AttachRiders				=		AttachRiders;
	//	pVehInfo->Ghost						=		Ghost;
	//	pVehInfo->UnGhost					=		UnGhost;
	//	pVehInfo->Inhabited					=		Inhabited;
}

// Following is only in game, not in namespace

#ifdef _GAME
extern void G_AllocateVehicleObject(Vehicle_t** p_veh);
#endif

// Create/Allocate a new Animal Vehicle (initializing it as well).
void G_CreateSpeederNPC(Vehicle_t** p_veh, const char* strType)
{
#ifdef _GAME
	//these will remain on entities on the client once allocated because the pointer is
	//never stomped. on the server, however, when an ent is freed, the entity struct is
	//memset to 0, so this memory would be lost..
	G_AllocateVehicleObject(p_veh);
#else
	if (!*p_veh)
	{
		//only allocate a new one if we really have to
		*p_veh = (Vehicle_t*)BG_Alloc(sizeof(Vehicle_t));
	}
#endif
	memset(*p_veh, 0, sizeof(Vehicle_t));
	(*p_veh)->m_pVehicleInfo = &g_vehicleInfo[BG_VehicleGetIndex(strType)];
}