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

#ifdef SP_GAME
//seems to be a compiler bug, it doesn't clean out the #ifdefs between dif-compiles
//or something, so the headers spew errors on these defs from the previous compile.
//this fixes that. -rww
#ifdef _JK2MP
//get rid of all the crazy defs we added for this file
#undef currentAngles
#undef currentOrigin
#undef mins
#undef maxs
#undef legsAnimTimer
#undef torsoAnimTimer
#undef bool
#undef false
#undef true

#undef sqrtf
#undef Q_flrand

#undef MOD_EXPLOSIVE
#endif

#ifdef _JK2 //SP does not have this preprocessor for game like MP does
#ifndef _JK2MP
#define _JK2MP
#endif
#endif

#ifndef _JK2MP //if single player
#ifndef QAGAME //I don't think we have a QAGAME define
#define QAGAME //but define it cause in sp we're always in the game
#endif
#endif

#ifdef QAGAME //including game headers on cgame is FORBIDDEN ^_^
#include "game/g_local.h"
#elif defined _JK2MP
#include "game/bg_public.h"
#endif

#ifndef _JK2MP
#include "game/g_vehicles.h"
#include "game/wp_saber.h"
#include "cgame/cg_local.h"
#else
#include "bg_vehicles.h"
#endif
#include "game/anims.h"

#ifdef _JK2MP
//this is really horrible, but it works! just be sure not to use any locals or anything
//with these names (exluding bool, false, true). -rww
#define currentAngles r.currentAngles
#define currentOrigin r.currentOrigin
#define mins r.mins
#define maxs r.maxs
#define legsAnimTimer legsTimer
#define torsoAnimTimer torsoTimer
#define bool qboolean
#define false qfalse
#define true qtrue

#define sqrtf sqrt
#define Q_flrand flrand

#define MOD_EXPLOSIVE MOD_SUICIDE
#else
#define bgEntity_t gentity_t
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags, int i_blend);
#endif

#ifdef QAGAME //SP or gameside MP
extern vmCvar_t cg_thirdPersonAlpha;
extern vec3_t playerMins;
extern vec3_t playerMaxs;
extern cvar_t* g_speederControlScheme;
extern void ChangeWeapon(const gentity_t* ent, int new_weapon);
extern void PM_SetAnim(const pmove_t* pm, int setAnimParts, int anim, int setAnimFlags, int blendTime);
extern int PM_AnimLength(const int index, const animNumber_t anim);
#endif

#ifdef _JK2MP

#include "../namespace_begin.h"

extern int BG_GetTime(void);
#endif

//Alright, actually, most of this file is shared between game and cgame for MP.
//I would like to keep it this way, so when modifying for SP please keep in
//mind the bgEntity restrictions imposed. -rww

constexpr auto STRAFERAM_DURATION = 8;
constexpr auto STRAFERAM_ANGLE = 8;

extern cvar_t* g_vehicleModernControls;
extern cvar_t* g_speederTurnScale;
constexpr float SPEEDER_MODERN_TURN_FACTOR = 48.0f;
constexpr float SPEEDER_MODERN_SLOW_TURN = 2.0f;
constexpr float SPEEDER_MODERN_MAX_TURN = 360.0f;
constexpr float SPEEDER_MODERN_TURN_GAIN = 10.0f;
constexpr float SPEEDER_MODERN_TOP_TAPER = 0.5f;
constexpr float SPEEDER_MODERN_BRAKE = 1.5f;
constexpr float SPEEDER_MODERN_BOOST_ACCEL = 3.0f;
constexpr float SPEEDER_MODERN_BOOST_EASE = 1.0f;

qboolean BG_VehicleModern(const Vehicle_t* p_veh)
{
	return static_cast<qboolean>(g_vehicleModernControls && g_vehicleModernControls->integer && p_veh
		&& p_veh->m_pVehicleInfo
		&& (p_veh->m_pVehicleInfo->type == VH_SPEEDER || p_veh->m_pVehicleInfo->type == VH_WALKER
			|| p_veh->m_pVehicleInfo->type == VH_ANIMAL || p_veh->m_pVehicleInfo->type == VH_FIGHTER)
		&& p_veh->m_pPilot && p_veh->m_pPilot->s.number < MAX_CLIENTS);
}
#else
#ifdef _GAME //including game headers on cgame is FORBIDDEN ^_^
#include "game/g_local.h"
#endif

#include "game/bg_public.h"
#include "game/bg_vehicles.h"
#include <qcommon\q_shared.h>
#include "game/bg_weapons.h"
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
#endif

qboolean BG_SpeederModern(const Vehicle_t* p_veh)
{
	return (qboolean)(BG_VehicleModern(p_veh) && p_veh->m_pVehicleInfo->type == VH_SPEEDER);
}

float BG_VehApproachAngle(const float cur, const float target, const float maxRate, const float gain, const float dt)
{
	const float dif = AngleSubtract(target, cur);
	float step = fabsf(dif) * (1.0f - expf(-gain * dt));
	const float maxStep = maxRate * dt;

#ifdef SP_GAME
	if (step > maxStep)
	{
		step = maxStep;
	}
	if (step < 0.01f)
	{
		step = fabsf(dif) < 0.01f ? fabsf(dif) : 0.01f;
	}
#else
	if (step > maxStep) step = maxStep;
	if (step < 0.01f) step = fabsf(dif) < 0.01f ? fabsf(dif) : 0.01f;
#endif
	return AngleNormalize180(cur + (dif > 0.0f ? step : -step));
}

float BG_VehModernTurnRate(const Vehicle_t* p_veh, const float speed, const float topRate, const float slowFactor)
{
	const float speedMax = p_veh->m_pVehicleInfo->speedMax > 1.0f ? p_veh->m_pVehicleInfo->speedMax : 1.0f;
	const float s = fabsf(speed);
	float frac = s / speedMax;

#ifdef SP_GAME
	if (frac > 1.0f)
	{
		frac = 1.0f;
	}
#else
	if (frac > 1.0f) frac = 1.0f;
#endif
	float rate = topRate * (slowFactor + (1.0f - slowFactor) * frac);
#ifdef SP_GAME
	if (s > speedMax)
	{
		rate *= sqrtf(speedMax / s);
	}
	if (rate > SPEEDER_MODERN_MAX_TURN)
	{
		rate = SPEEDER_MODERN_MAX_TURN;
	}
#else
	if (s > speedMax) rate *= sqrtf(speedMax / s);
	if (rate > SPEEDER_MODERN_MAX_TURN) rate = SPEEDER_MODERN_MAX_TURN;
#endif
	return rate > 0.0f ? rate : 0.0f;
}

float BG_SpeederModernTurnRate(const Vehicle_t* p_veh, const float speed)
{
#ifdef SP_GAME
	return BG_VehModernTurnRate(p_veh, speed, p_veh->m_pVehicleInfo->turningSpeed * SPEEDER_MODERN_TURN_FACTOR
		* (g_speederTurnScale ? g_speederTurnScale->value : 1.0f), SPEEDER_MODERN_SLOW_TURN);
#else
	return BG_VehModernTurnRate(p_veh, speed, p_veh->m_pVehicleInfo->turningSpeed * SPEEDER_MODERN_TURN_FACTOR
		* g_speederTurnScale.value, SPEEDER_MODERN_SLOW_TURN);
#endif
}

extern float BG_WalkerModernTurnRate(const Vehicle_t* p_veh);
extern float BG_AnimalModernTurnRate(const Vehicle_t* p_veh, float speed);
extern float BG_FighterArcadeTurnRate(const Vehicle_t* p_veh);
float BG_VehicleModernTurnRate(const Vehicle_t* p_veh, const float speed)
{
#ifdef SP_GAME
	if (!BG_VehicleModern(p_veh))
	{
		return 0.0f;
	}
#else
	if (!BG_VehicleModern(p_veh)) return 0.0f;
#endif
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

#ifdef SP_GAME
	if (boosting && p_veh->m_ucmd.forwardmove >= 0 && speedInc)
	{
		ps->speed += speedInc * SPEEDER_MODERN_BOOST_ACCEL;
	}
#else
	if (boosting && p_veh->m_ucmd.forwardmove >= 0 && speedInc)
		ps->speed += speedInc * SPEEDER_MODERN_BOOST_ACCEL;
#endif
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
#ifdef SP_GAME
	if (turnRate <= 0.0f || !p_veh->m_pPilot || !p_veh->m_pPilot->client) return 0.0f;
	float rate = AngleSubtract(p_veh->m_pPilot->client->ps.viewangles[YAW], p_veh->m_vOrientation[YAW])
		* SPEEDER_MODERN_TURN_GAIN;
#else
	if (turnRate <= 0.0f || !p_veh->m_pPilot || !p_veh->m_pPilot->playerState) return 0.0f;
	float rate = AngleSubtract(p_veh->m_pPilot->playerState->viewangles[YAW], p_veh->m_vOrientation[YAW])
		* SPEEDER_MODERN_TURN_GAIN;
#endif
	rate = Com_Clamp(-turnRate, turnRate, rate);
	return rate / turnRate;
}

float BG_SpeederModernStrafeSpeed(const Vehicle_t* p_veh)
{
	const float perc = Com_Clamp(0.0f, 0.4f, p_veh->m_pVehicleInfo->strafePerc * 0.6f);
	return perc * p_veh->m_pVehicleInfo->speedMax;
}

#ifdef SP_GAME
#ifndef _JK2MP
bool VEH_StartStrafeRam(Vehicle_t* p_veh, const bool Right)
{
	if (!(p_veh->m_ulFlags & VEH_STRAFERAM))
	{
		const float speed = VectorLength(p_veh->m_pParentEntity->client->ps.velocity);
		if (speed > 400.0f)
		{
			// Compute Pos3
			//--------------
			vec3_t right = {};
			AngleVectors(p_veh->m_vOrientation, nullptr, right, nullptr);
			VectorMA(p_veh->m_pParentEntity->client->ps.velocity, Right ? speed : -speed, right,
				p_veh->m_pParentEntity->pos3);

			p_veh->m_ulFlags |= VEH_STRAFERAM;
			p_veh->m_fStrafeTime = Right ? STRAFERAM_DURATION : -STRAFERAM_DURATION;

			if (p_veh->m_iSoundDebounceTimer < level.time && Q_irand(0, 1) == 0)
			{
				int shiftSound = Q_irand(1, 4);
				switch (shiftSound)
				{
				case 1: shiftSound = p_veh->m_pVehicleInfo->soundShift1;
					break;
				case 2: shiftSound = p_veh->m_pVehicleInfo->soundShift2;
					break;
				case 3: shiftSound = p_veh->m_pVehicleInfo->soundShift3;
					break;
				case 4: shiftSound = p_veh->m_pVehicleInfo->soundShift4;
					break;
				default:;
				}
				if (shiftSound)
				{
					p_veh->m_iSoundDebounceTimer = level.time + Q_irand(1000, 3000);
					G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, shiftSound);
				}
			}
			return true;
		}
	}
	return false;
}
#else
static bool	VEH_StartStrafeRam(Vehicle_t* p_veh, bool Right, int Duration)
{
	return false;
}
#endif

#ifdef QAGAME //game-only.. for now
// One of the vehicle's 8 shift sounds at random (0 if that one isn't set).
static int VEH_RandomShiftSound(const Vehicle_t* p_veh)
{
	const vehicleInfo_t* vi = p_veh->m_pVehicleInfo;
	const int sounds[8] = { vi->soundShift1, vi->soundShift2, vi->soundShift3, vi->soundShift4,
		vi->soundShift5, vi->soundShift6, vi->soundShift7, vi->soundShift8 };
	return sounds[Q_irand(0, 7)];
}

// Like a think or move command, this updates various vehicle properties.
static bool update(Vehicle_t* p_veh, const usercmd_t* p_ucmd)
{
	if (!g_vehicleInfo[VEHICLE_BASE].Update(p_veh, p_ucmd))
	{
		return false;
	}

	// See whether this vehicle should be exploding.
	if (p_veh->m_iDieTime != 0)
	{
		p_veh->m_pVehicleInfo->DeathUpdate(p_veh);
	}

	// Update move direction.
#ifndef _JK2MP //this makes prediction unhappy, and rightfully so.
	const auto parent = p_veh->m_pParentEntity;

	if (p_veh->m_ulFlags & VEH_FLYING)
	{
		vec3_t vVehAngles = {};
		VectorSet(vVehAngles, 0, p_veh->m_vOrientation[YAW], 0);
		AngleVectors(vVehAngles, parent->client->ps.moveDir, nullptr, nullptr);
	}
	else
	{
		vec3_t vVehAngles = {};
		VectorSet(vVehAngles, p_veh->m_vOrientation[PITCH], p_veh->m_vOrientation[YAW], 0);
		AngleVectors(vVehAngles, parent->client->ps.moveDir, nullptr, nullptr);
	}

	// Check For A Strafe Ram
	//------------------------
	if (BG_SpeederModern(p_veh))
	{
		p_veh->m_fStrafeTime = 0;
		p_veh->m_ulFlags &= ~VEH_STRAFERAM;
	}
	else if (!(p_veh->m_ulFlags & VEH_STRAFERAM) && !(p_veh->m_ulFlags & VEH_FLYING))
	{
		// Started A Strafe
		//------------------
		if (p_veh->m_ucmd.rightmove && !p_veh->m_fStrafeTime)
		{
			p_veh->m_fStrafeTime = p_veh->m_ucmd.rightmove > 0 ? level.time : -1 * level.time;
		}

		// Ended A Strafe
		//----------------
		else if (!p_veh->m_ucmd.rightmove && p_veh->m_fStrafeTime)
		{
			// If It Was A Short Burst, Start The Strafe Ram
			//-----------------------------------------------
			if (level.time - abs(p_veh->m_fStrafeTime) < 300)
			{
				if (!VEH_StartStrafeRam(p_veh, p_veh->m_fStrafeTime > 0))
				{
					p_veh->m_fStrafeTime = 0;
				}
			}

			// Otherwise, Clear The Timer
			//----------------------------
			else
			{
				p_veh->m_fStrafeTime = 0;
			}
		}
	}

	// If Currently In A StrafeRam, Check To See If It Is Done (Timed Out)
	//---------------------------------------------------------------------
	else if (!p_veh->m_fStrafeTime)
	{
		p_veh->m_ulFlags &= ~VEH_STRAFERAM;
	}

	// Exhaust Effects Start And Stop When The Accelerator Is Pressed
	//----------------------------------------------------------------
	if (p_veh->m_pVehicleInfo->iExhaustFX)
	{
		// Start It On Each Exhaust Bolt
		//-------------------------------
		if (p_veh->m_ucmd.forwardmove && !(p_veh->m_ulFlags & VEH_ACCELERATORON))
		{
			p_veh->m_ulFlags |= VEH_ACCELERATORON;
			for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
			{
				G_PlayEffect(p_veh->m_pVehicleInfo->iExhaustFX, parent->playerModel, p_veh->m_iExhaustTag[i],
					parent->s.number, parent->currentOrigin, 1, qtrue);
			}

			const int shift_sound = VEH_RandomShiftSound(p_veh);
			if (shift_sound)
			{
				G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, shift_sound);
			}
		}

		// Stop It On Each Exhaust Bolt
		//------------------------------
		else if (!p_veh->m_ucmd.forwardmove && p_veh->m_ulFlags & VEH_ACCELERATORON)
		{
			p_veh->m_ulFlags &= ~VEH_ACCELERATORON;
			for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
			{
				G_StopEffect(p_veh->m_pVehicleInfo->iExhaustFX, parent->playerModel, p_veh->m_iExhaustTag[i],
					parent->s.number);
			}
			// one shift sound per release (it was inside the exhaust loop: one per exhaust at once)
			const int shift_sound = VEH_RandomShiftSound(p_veh);
			if (shift_sound)
			{
				G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, shift_sound);
			}
		}
		else
		{
			if (p_veh->m_ucmd.forwardmove)
			{
				if (p_veh->m_iSoundDebounceTimer < level.time && Q_irand(0, 1) == 0)
				{
					const int shift_sound = VEH_RandomShiftSound(p_veh);
					if (shift_sound)
					{
						p_veh->m_iSoundDebounceTimer = level.time + Q_irand(1000, 4000);
						G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, shift_sound);
					}
				}
			}
		}
	}

	if (!(p_veh->m_ulFlags & VEH_ARMORLOW) && p_veh->m_iArmor <= p_veh->m_pVehicleInfo->armor / 3)
	{
		p_veh->m_ulFlags |= VEH_ARMORLOW;
	}

	// Armor Gone Effects (Fire)
	//---------------------------
	if (p_veh->m_pVehicleInfo->iArmorGoneFX)
	{
		if (!(p_veh->m_ulFlags & VEH_ARMORGONE) && p_veh->m_iArmor <= 0)
		{
			p_veh->m_ulFlags |= VEH_ARMORGONE;
			G_PlayEffect(p_veh->m_pVehicleInfo->iArmorGoneFX, parent->playerModel, parent->crotchBolt, parent->s.number,
				parent->currentOrigin, 1, qtrue);
			parent->s.loopSound = G_SoundIndex("sound/vehicles/common/fire_lp.wav");
		}
	}
#endif

	return true;
}
#endif //QAGAME
#else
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
#endif

//MP RULE - ALL PROCESSMOVECOMMANDS FUNCTIONS MUST BE BG-COMPATIBLE!!!
//If you really need to violate this rule for SP, then use ifdefs.
//By BG-compatible, I mean no use of game-specific data - ONLY use
//stuff available in the MP bgEntity (in SP, the bgEntity is #defined
//as a gentity, but the MP-compatible access restrictions are based
//on the bgEntity structure in the MP codebase) -rww
// ProcessMoveCommands the Vehicle.
static void ProcessMoveCommands(Vehicle_t* p_veh)
{
#ifdef SP_GAME
	/************************************************************************************/
	/*	BEGIN	Here is where we move the vehicle (forward or back or whatever). BEGIN	*/
	/************************************************************************************/
	//Client sets ucmds and such for speed alterations
	float speedInc = 0.0f, speedIdleDec = 0.0f, speedIdle = 0.0f, /*speedIdleAccel, */speedMin = 0.0f, speedMax = 0.0f;
	playerState_t* parent_ps = nullptr;
	//playerState_t *pilotPS = NULL;
	int curTime = 0;

#ifdef _JK2MP
	parent_ps = p_veh->m_pParentEntity->playerState;
	if (p_veh->m_pPilot)
	{
		//pilotPS = p_veh->m_pPilot->playerState;
	}
#else
	parent_ps = &p_veh->m_pParentEntity->client->ps;
	if (p_veh->m_pPilot)
	{
		//pilotPS = &p_veh->m_pPilot->client->ps;
	}
#endif
#else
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
#endif

	// If we're flying, make us accelerate at 40% (about half) acceleration rate, and restore the pitch
	// to origin (straight) position (at 5% increments).
	if (p_veh->m_ulFlags & VEH_FLYING)
	{
		speedInc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier * 0.4f;
	}
#ifdef SP_GAME
#ifdef _JK2MP
	else if (!parent_ps->m_iVehicleNum)
#else
	else if (!p_veh->m_pVehicleInfo->Inhabited(p_veh))
#endif
	{
		//drifts to a stop
		speedInc = 0;
#else
	else if (!parent_ps->m_iVehicleNum)
	{
		// Drifts to a stop
		speedInc = 0.0f;
#endif
		//p_veh->m_ucmd.forwardmove = 127;
	}
	else
	{
		speedInc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
	}

#ifdef SP_GAME
	speedIdleDec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;

#ifndef _JK2MP//SP
	curTime = level.time;
#elif defined QAGAME//MP GAME
	curTime = level.time;
#elif defined CGAME//MP CGAME
	//FIXME: pass in ucmd?  Not sure if this is reliable...
	curTime = pm->cmd.serverTime;
#endif
#else
	const float speedIdleDec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;

#ifdef _GAME
	curTime = level.time;
#elif _CGAME
	// FIXME: pass in ucmd? Not sure if this is reliable...
	curTime = pm->cmd.serverTime;
#endif
#endif
	const qboolean modern = BG_SpeederModern(p_veh);
	if (modern)
	{
		curTime = p_veh->m_ucmd.serverTime;
	}

#ifdef SP_GAME
	if (p_veh->m_pPilot && p_veh->m_ucmd.buttons & BUTTON_ALT_ATTACK && p_veh->m_pVehicleInfo->turboSpeed
#ifdef _JK2MP
		||
		(parent_ps && parent_ps->electrifyTime > curTime && p_veh->m_pVehicleInfo->turboSpeed) //make them go!
#endif
		)
	{
#ifdef _JK2MP
		if ((parent_ps && parent_ps->electrifyTime > curTime) ||
			(p_veh->m_pPilot->playerState &&
				(p_veh->m_pPilot->playerState->weapon == WP_MELEE ||
					(p_veh->m_pPilot->playerState->weapon == WP_SABER && p_veh->m_pPilot->playerState->saberHolstered))))
		{
#endif
#else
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
#endif
			if (curTime - p_veh->m_iTurboTime > p_veh->m_pVehicleInfo->turboRecharge)
			{
				p_veh->m_iTurboTime = curTime + p_veh->m_pVehicleInfo->turboDuration;
				if (p_veh->m_pVehicleInfo->iTurboStartFX)
				{
					for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
					{
#ifdef SP_GAME
#ifndef _JK2MP//SP
						// Start The Turbo Fx Start
						//--------------------------
						G_PlayEffect(p_veh->m_pVehicleInfo->iTurboStartFX, p_veh->m_pParentEntity->playerModel,
							p_veh->m_iExhaustTag[i], p_veh->m_pParentEntity->s.number,
							p_veh->m_pParentEntity->currentOrigin);

						// Start The Looping Effect
						//--------------------------
						if (p_veh->m_pVehicleInfo->iTurboFX)
						{
							G_PlayEffect(p_veh->m_pVehicleInfo->iTurboFX, p_veh->m_pParentEntity->playerModel,
								p_veh->m_iExhaustTag[i], p_veh->m_pParentEntity->s.number,
								p_veh->m_pParentEntity->currentOrigin, p_veh->m_pVehicleInfo->turboDuration, qtrue);
						}

#else
#ifdef QAGAME
						if (p_veh->m_pParentEntity &&
							p_veh->m_pParentEntity->ghoul2 &&
							p_veh->m_pParentEntity->playerState)
						{ //fine, I'll use a tempent for this, but only because it's played only once at the start of a turbo.
							vec3_t bolt_org, boltDir;
							mdxaBone_t boltMatrix;

							VectorSet(boltDir, 0.0f, p_veh->m_pParentEntity->playerState->viewangles[YAW], 0.0f);

							trap_G2API_GetBoltMatrix(p_veh->m_pParentEntity->ghoul2, 0, p_veh->m_iExhaustTag[i], &boltMatrix, boltDir, p_veh->m_pParentEntity->playerState->origin, level.time, nullptr, p_veh->m_pParentEntity->modelScale);
							BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_org);
							BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, boltDir);
							G_PlayEffectID(p_veh->m_pVehicleInfo->iTurboStartFX, bolt_org, boltDir);
						}
#endif
#endif
					}
				}
#ifndef _JK2MP //kill me now
				if (p_veh->m_pVehicleInfo->soundTurbo)
				{
					G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundTurbo);
				}
#endif
#else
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
#endif
				if (!modern)
				{
					parent_ps->speed = p_veh->m_pVehicleInfo->turboSpeed;
				}
			}
#ifdef SP_GAME
#ifdef _JK2MP
		}
#endif
#else
		}
#endif
	}

	// Slide Breaking
	if (modern)
	{
		p_veh->m_ulFlags &= ~VEH_SLIDEBREAKING;
	}
	else if (p_veh->m_ulFlags & VEH_SLIDEBREAKING)
	{
#ifdef SP_GAME
		if (p_veh->m_ucmd.forwardmove >= 0
#ifndef _JK2MP
			|| level.time - p_veh->m_pParentEntity->lastMoveTime > 500
#endif
			)
		{
			p_veh->m_ulFlags &= ~VEH_SLIDEBREAKING;
		}
		parent_ps->speed = 0;
#else
		if (p_veh->m_ucmd.forwardmove >= 0)
		{
			p_veh->m_ulFlags &= ~VEH_SLIDEBREAKING;
		}
		parent_ps->speed = 0.0f;
#endif
	}
	else if (
		curTime > p_veh->m_iTurboTime &&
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
#ifdef SP_GAME
		if (parent_ps)
		{
			parent_ps->eFlags |= EF_JETPACK_ACTIVE;
		}
	}
#else
		parent_ps->eFlags |= EF_JETPACK_ACTIVE;
	}
#endif
	else
	{
		speedMax = p_veh->m_pVehicleInfo->speedMax;
#ifdef SP_GAME
		if (parent_ps)
		{
			parent_ps->eFlags &= ~EF_JETPACK_ACTIVE;
		}
	}
#else
		parent_ps->eFlags &= ~EF_JETPACK_ACTIVE;
	}
#endif

	speedIdle = p_veh->m_pVehicleInfo->speedIdle;
	//speedIdleAccel = p_veh->m_pVehicleInfo->accelIdle * p_veh->m_fTimeModifier;
	speedMin = p_veh->m_pVehicleInfo->speedMin;

#ifdef SP_GAME
	if (modern && (parent_ps->speed || parent_ps->groundEntityNum == ENTITYNUM_NONE ||
		p_veh->m_ucmd.forwardmove || p_veh->m_ucmd.upmove > 0))
	{
		BG_VehModernThrottle(p_veh, parent_ps, speedInc, speedIdleDec, speedIdle, speedMin,
			static_cast<qboolean>(curTime < p_veh->m_iTurboTime), &speedMax);
	}
	else if (parent_ps->speed || parent_ps->groundEntityNum == ENTITYNUM_NONE ||
		p_veh->m_ucmd.forwardmove || p_veh->m_ucmd.upmove > 0)
	{
		if (p_veh->m_ucmd.forwardmove > 0 && speedInc)
		{
#else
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
#endif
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
#ifdef SP_GAME
		if (!p_veh->m_pVehicleInfo->strafePerc
#ifdef _JK2MP
			|| (0 && p_veh->m_pParentEntity->s.number < MAX_CLIENTS))
#else
			|| !g_speederControlScheme->value && !p_veh->m_pParentEntity->s.number)
#endif
		{
#else
		if (!p_veh->m_pVehicleInfo->strafePerc)
		{
#endif
			//if in a strafe-capable vehicle, clear strafing unless using alternate control scheme
			//p_veh->m_ucmd.rightmove = 0;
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

#ifdef SP_GAME
#ifndef _JK2MP
	// In SP, The AI Pilots Can Directly Control The Speed Of Their Bike In Order To
	// Match The Speed Of The Person They Are Trying To Chase
	//-------------------------------------------------------------------------------
	if (p_veh->m_pPilot && p_veh->m_ucmd.buttons & BUTTON_VEH_SPEED)
	{
		parent_ps->speed = p_veh->m_pPilot->client->ps.speed;
	}
#endif

	/********************************************************************************/
	/*	END Here is where we move the vehicle (forward or back or whatever). END	*/
	/********************************************************************************/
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
static void ProcessOrientCommands(Vehicle_t* p_veh)
{
	/********************************************************************************/
	/*	BEGIN	Here is where make sure the vehicle is properly oriented.	BEGIN	*/
	/********************************************************************************/
	playerState_t* rider_ps = nullptr;

#ifdef _JK2MP
	playerState_t* parent_ps;
	float angDif;

	if (p_veh->m_pPilot)
	{
		rider_ps = p_veh->m_pPilot->playerState;
	}
	else
	{
		rider_ps = p_veh->m_pParentEntity->playerState;
	}
	//parent_ps = p_veh->m_pParentEntity->playerState;

	//p_veh->m_vOrientation[YAW] = 0.0f;//rider_ps->viewangles[YAW];
	angDif = AngleSubtract(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW]);
	if (parent_ps && parent_ps->speed)
	{
		float s = parent_ps->speed;
		float maxDif = p_veh->m_pVehicleInfo->turningSpeed * 4.0f; //magic number hackery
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
		p_veh->m_vOrientation[YAW] = AngleNormalize180(p_veh->m_vOrientation[YAW] - angDif * (p_veh->m_fTimeModifier * 0.2f));

		if (parent_ps->electrifyTime > pm->cmd.serverTime)
		{ //do some crazy stuff
			p_veh->m_vOrientation[YAW] += (sin(pm->cmd.serverTime / 1000.0f) * 3.0f) * p_veh->m_fTimeModifier;
		}
	}

#else
	const gentity_t* rider = p_veh->m_pParentEntity->owner;
	if (!rider || !rider->client)
	{
		rider_ps = &p_veh->m_pParentEntity->client->ps;
	}
	else
	{
		rider_ps = &rider->client->ps;
	}
	//parent_ps = &p_veh->m_pParentEntity->client->ps;

	if (BG_SpeederModern(p_veh) && !(p_veh->m_ulFlags & VEH_OUTOFCONTROL))
	{
		const float dt = p_veh->m_fTimeModifier / 60.0f;
		if (dt > 0.0f)
		{
			const playerState_t* parent_ps = &p_veh->m_pParentEntity->client->ps;
			p_veh->m_vOrientation[YAW] = BG_VehApproachAngle(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW],
				BG_SpeederModernTurnRate(p_veh, parent_ps->speed), SPEEDER_MODERN_TURN_GAIN, dt);
		}
	}
	else if (p_veh->m_ulFlags & VEH_FLYING)
	{
		p_veh->m_vOrientation[YAW] += p_veh->m_vAngularVelocity;
	}
	else if (
		p_veh->m_ulFlags & VEH_SLIDEBREAKING || // No Angles Control While Out Of Control
		p_veh->m_ulFlags & VEH_OUTOFCONTROL // No Angles Control While Out Of Control
		)
	{
		// Any ability to change orientation?
	}
	else if (
		p_veh->m_ulFlags & VEH_STRAFERAM // No Angles Control While Strafe Ramming
		)
	{
		if (p_veh->m_fStrafeTime > 0)
		{
			p_veh->m_fStrafeTime--;
			p_veh->m_vOrientation[ROLL] += p_veh->m_fStrafeTime < STRAFERAM_DURATION / 2
				? -STRAFERAM_ANGLE
				: STRAFERAM_ANGLE;
		}
		else if (p_veh->m_fStrafeTime < 0)
		{
			p_veh->m_fStrafeTime++;
			p_veh->m_vOrientation[ROLL] += p_veh->m_fStrafeTime > -STRAFERAM_DURATION / 2
				? STRAFERAM_ANGLE
				: -STRAFERAM_ANGLE;
		}
	}
	else
	{
		p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW];
	}
#endif

	/********************************************************************************/
	/*	END	Here is where make sure the vehicle is properly oriented.	END			*/
	/********************************************************************************/
}

#ifdef QAGAME

extern void PM_SetAnim(const pmove_t* pm, int setAnimParts, int anim, int setAnimFlags, int blendTime);
extern int PM_AnimLength(const int index, const animNumber_t anim);

// This function makes sure that the vehicle is properly animated.
static void AnimateVehicle(Vehicle_t* p_veh)
{}

#endif //QAGAME

//rest of file is shared

#ifndef	_JK2MP
extern void CG_ChangeWeapon(int num);
#endif

#ifndef _JK2MP
extern void G_StartMatrixEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f,
	int spin_time = 0);
#endif
#else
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
#endif

//NOTE NOTE NOTE NOTE NOTE NOTE
//I want to keep this function BG too, because it's fairly generic already, and it
//would be nice to have proper prediction of animations. -rww
// This function makes sure that the rider's in this vehicle are properly animated.
static void AnimateRiders(Vehicle_t* p_veh)
{
	animNumber_t Anim = BOTH_VS_IDLE;
#ifdef SP_GAME
	int i_flags = 0;
	int i_blend = 300;
	playerState_t* pilotPS = nullptr;
	//playerState_t *parent_ps;
	int curTime = 0;
#endif

	// Boarding animation.
	if (p_veh->m_iBoarding != 0)
	{
		// We've just started moarding, set the amount of time it will take to finish moarding.
		if (p_veh->m_iBoarding < 0)
		{
#ifdef SP_GAME
			int iAnimLen = 0;
#endif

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
#ifdef SP_GAME
				i_blend = 0;
#endif
				Anim = BOTH_VS_MOUNTTHROW_R;
			}
			else if (p_veh->m_iBoarding == VEH_MOUNT_THROW_RIGHT)
			{
#ifdef SP_GAME
				i_blend = 0;
				Anim = BOTH_VS_MOUNTTHROW_L;
			}

			// Set the delay time (which happens to be the time it takes for the animation to complete).
			// NOTE: Here I made it so the delay is actually 40% (0.4f) of the animation time.

			iAnimLen = PM_AnimLength(p_veh->m_pPilot->client->clientInfo.animFileIndex, Anim);
			if (p_veh->m_iBoarding != VEH_MOUNT_THROW_LEFT && p_veh->m_iBoarding != VEH_MOUNT_THROW_RIGHT)
			{
				p_veh->m_iBoarding = level.time + iAnimLen * 0.4f;
			}
			else
			{
				p_veh->m_iBoarding = level.time + iAnimLen;
			}
			// Set the animation, which won't be interrupted until it's completed.
			// TODO: But what if he's killed? Should the animation remain persistant???
			i_flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

			NPC_SetAnim(p_veh->m_pPilot, SETANIM_BOTH, Anim, i_flags, i_blend);
			if (p_veh->m_pOldPilot)
			{
				iAnimLen = PM_AnimLength(p_veh->m_pPilot->client->clientInfo.animFileIndex, BOTH_VS_MOUNTTHROWEE);
				NPC_SetAnim(p_veh->m_pOldPilot, SETANIM_BOTH, BOTH_VS_MOUNTTHROWEE, i_flags, i_blend);
			}
		}

#ifndef _JK2MP
		if (p_veh->m_pOldPilot && p_veh->m_pOldPilot->client->ps.torsoAnimTimer <= 0)
		{
			if (Q_irand(0, player->count) == 0)
			{
				player->count++;
				player->lastEnemy = p_veh->m_pOldPilot;
				G_StartMatrixEffect(player, MEF_LOOK_AT_ENEMY | MEF_NO_RANGEVAR | MEF_NO_VERTBOB | MEF_NO_SPIN, 1000);
			}

			gentity_t* oldPilot = p_veh->m_pOldPilot;
			p_veh->m_pVehicleInfo->Eject(p_veh, p_veh->m_pOldPilot, qtrue); // will set pointer to zero

			// Kill Him
			//----------
			oldPilot->client->noRagTime = -1; // no ragdoll for you
			G_Damage(oldPilot, p_veh->m_pPilot, p_veh->m_pPilot, p_veh->m_pPilot->currentAngles,
				p_veh->m_pPilot->currentOrigin, 1000, 0, MOD_CRUSH);

			// Compute THe Throw Direction As Backwards From The Vehicle's Velocity
			//----------------------------------------------------------------------
			vec3_t throwDir = {};
			VectorScale(p_veh->m_pParentEntity->client->ps.velocity, -1.0f, throwDir);
			VectorNormalize(throwDir);
			throwDir[2] += 0.3f; // up a little

			// Now Throw Him Out
			//-------------------
			G_Throw(oldPilot, throwDir, VectorLength(p_veh->m_pParentEntity->client->ps.velocity) / 10.0f);
			NPC_SetAnim(oldPilot, SETANIM_BOTH, BOTH_DEATHBACKWARD1, SETANIM_FLAG_OVERRIDE, i_blend);
		}
#endif

		return;
	}

#ifdef _JK2MP //fixme
	if (1) return;
#endif

#ifdef _JK2MP
	pilotPS = p_veh->m_pPilot->playerState;
	//parent_ps = p_veh->m_pPilot->playerState;
#else
	pilotPS = &p_veh->m_pPilot->client->ps;
	//parent_ps = &p_veh->m_pParentEntity->client->ps;
#endif

#ifndef _JK2MP//SP
	curTime = level.time;
#elif defined QAGAME//MP GAME
	curTime = level.time;
#elif defined CGAME//MP CGAME
	//FIXME: pass in ucmd?  Not sure if this is reliable...
	curTime = pm->cmd.serverTime;
#endif

	// Percentage of maximum speed relative to current speed.
	//fSpeedPercToMax = parent_ps->speed / p_veh->m_pVehicleInfo->speedMax;

	/*	// Going in reverse...
	#ifdef _JK2MP
		if ( p_veh->m_ucmd.forwardmove < 0 && !(p_veh->m_ulFlags & VEH_SLIDEBREAKING))
	#else
		if ( fSpeedPercToMax < -0.018f && !(p_veh->m_ulFlags & VEH_SLIDEBREAKING))
	#endif
		{
			Anim = BOTH_VS_REV;
			i_blend = 500;
			bool		HasWeapon	= ((pilotPS->weapon != WP_NONE) && (pilotPS->weapon != WP_MELEE));
			if (HasWeapon)
			{
				if (p_veh->m_pPilot->s.number<MAX_CLIENTS)
				{
					CG_ChangeWeapon(WP_NONE);
				}

				p_veh->m_pPilot->client->ps.weapon = WP_NONE;
				G_RemoveWeaponModels(p_veh->m_pPilot);
			}
		}
		else
	*/
	{
		const bool HasWeapon = pilotPS->weapon != WP_NONE && pilotPS->weapon != WP_MELEE;
		const bool Attacking = HasWeapon && !!(p_veh->m_ucmd.buttons & BUTTON_ATTACK);
#ifdef _JK2MP //fixme: flying tends to spaz out a lot
		bool		Flying = false;
		bool		Crashing = false;
#else
		bool Flying = !!(p_veh->m_ulFlags & VEH_FLYING);
		bool Crashing = !!(p_veh->m_ulFlags & VEH_CRASHING);
#endif
		bool Right = p_veh->m_ucmd.rightmove > 0;
		bool Left = p_veh->m_ucmd.rightmove < 0;
		const bool Turbo = curTime < p_veh->m_iTurboTime;
		EWeaponPose WeaponPose = WPOSE_NONE;

		// Remove Crashing Flag
		//----------------------
		p_veh->m_ulFlags &= ~VEH_CRASHING;

		// Put Away Saber When It Is Not Active
		//--------------------------------------
#ifndef _JK2MP
		if (HasWeapon &&
			(p_veh->m_pPilot->s.number >= MAX_CLIENTS || cg.weaponSelectTime + 500 < cg.time) &&
			(Turbo || pilotPS->weapon == WP_SABER && !pilotPS->SaberActive()))
		{
			if (p_veh->m_pPilot->s.number < MAX_CLIENTS)
			{
				p_veh->m_pPilot->client->ps.stats[STAT_WEAPONS] |= 1; // Riding means you get WP_NONE
				CG_ChangeWeapon(WP_NONE);
			}

			p_veh->m_pPilot->client->ps.weapon = WP_NONE;
			G_RemoveWeaponModels(p_veh->m_pPilot);
		}
#endif

		// Don't Interrupt Attack Anims
		//------------------------------
#ifdef _JK2MP
		if (pilotPS->weaponTime > 0)
		{
			return;
		}
#else
		if (BG_InAnimRange(pilotPS->torsoAnim, BOTH_VS_ATL_S, BOTH_VS_ATF_G))
		{
			float bodyCurrent = 0.0f;
			int bodyEnd = 0;
			if (!!gi.G2API_GetBoneAnimIndex(&p_veh->m_pPilot->ghoul2[p_veh->m_pPilot->playerModel],
				p_veh->m_pPilot->rootBone, level.time, &bodyCurrent, nullptr, &bodyEnd,
				nullptr, nullptr, nullptr))
			{
				if (bodyCurrent <= static_cast<float>(bodyEnd) - 1.5f)
				{
					return;
				}
			}
		}
#endif

		// Compute The Weapon Pose
		//--------------------------
		if (pilotPS->weapon == WP_BLASTER_PISTOL ||
			pilotPS->weapon == WP_BLASTER ||
			pilotPS->weapon == WP_BRYAR_PISTOL ||
			pilotPS->weapon == WP_BOWCASTER ||
			pilotPS->weapon == WP_REPEATER ||
			pilotPS->weapon == WP_Z6_ROTARY_CANNON ||
			pilotPS->weapon == WP_DEMP2 ||
			pilotPS->weapon == WP_FLECHETTE)
		{
			WeaponPose = WPOSE_BLASTER;
		}
		else if (pilotPS->weapon == WP_SABER)
		{
			if (p_veh->m_ulFlags & VEH_SABERINLEFTHAND && pilotPS->torsoAnim == BOTH_VS_ATL_TO_R_S)
			{
				p_veh->m_ulFlags &= ~VEH_SABERINLEFTHAND;
			}
			if (!(p_veh->m_ulFlags & VEH_SABERINLEFTHAND) && pilotPS->torsoAnim == BOTH_VS_ATR_TO_L_S)
			{
				p_veh->m_ulFlags |= VEH_SABERINLEFTHAND;
			}
			WeaponPose = p_veh->m_ulFlags & VEH_SABERINLEFTHAND ? WPOSE_SABERLEFT : WPOSE_SABERRIGHT;
		}

		if (Attacking && WeaponPose)
		{
			// Attack!
			i_blend = 100;
			i_flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART;

			// Auto Aiming
			//===============================================
			if (!Left && !Right) // Allow player strafe keys to override
			{
#ifndef _JK2MP
				if (p_veh->m_pPilot->enemy)
				{
					vec3_t toEnemy = {};
					//float	toEnemyDistance;
					vec3_t actorRight = {};

					VectorSubtract(p_veh->m_pPilot->currentOrigin, p_veh->m_pPilot->enemy->currentOrigin, toEnemy);
					/*toEnemyDistance = */
					VectorNormalize(toEnemy);

					AngleVectors(p_veh->m_pParentEntity->currentAngles, nullptr, actorRight, nullptr);
					const float actorRightDot = DotProduct(toEnemy, actorRight);

					if (fabsf(actorRightDot) > 0.5f || pilotPS->weapon == WP_SABER)
					{
						Left = actorRightDot > 0.0f;
						Right = !Left;
					}
					else
					{
						Right = Left = false;
					}
				}
				else
#endif
					if (pilotPS->weapon == WP_SABER && !Left && !Right)
					{
						Left = WeaponPose == WPOSE_SABERLEFT;
						Right = !Left;
					}
			}

			if (Left)
			{
				// Attack Left
				switch (WeaponPose)
				{
				case WPOSE_BLASTER: Anim = BOTH_VS_ATL_G;
					break;
				case WPOSE_SABERLEFT: Anim = BOTH_VS_ATL_S;
					break;
				case WPOSE_SABERRIGHT: Anim = BOTH_VS_ATR_TO_L_S;
					break;
				default: assert(0);
				}
			}
			else if (Right)
			{
				// Attack Right
				switch (WeaponPose)
				{
				case WPOSE_BLASTER: Anim = BOTH_VS_ATR_G;
					break;
				case WPOSE_SABERLEFT: Anim = BOTH_VS_ATL_TO_R_S;
					break;
				case WPOSE_SABERRIGHT: Anim = BOTH_VS_ATR_S;
					break;
				default: assert(0);
				}
			}
			else
			{
				// Attack Ahead
				switch (WeaponPose)
				{
				case WPOSE_BLASTER: Anim = BOTH_VS_ATF_G;
					break;
				default: assert(0);
				}
			}
		}
		else if (Left && p_veh->m_ucmd.buttons & BUTTON_USE)
		{
			// Look To The Left Behind
			i_blend = 400;
			i_flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;
			switch (WeaponPose)
			{
			case WPOSE_SABERLEFT: Anim = BOTH_VS_IDLE_SL;
				break;
			case WPOSE_SABERRIGHT: Anim = BOTH_VS_IDLE_SR;
				break;
			default: Anim = BOTH_VS_LOOKLEFT;
			}
		}
		else if (Right && p_veh->m_ucmd.buttons & BUTTON_USE)
		{
			// Look To The Right Behind
			i_blend = 400;
			i_flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;
			switch (WeaponPose)
			{
			case WPOSE_SABERLEFT: Anim = BOTH_VS_IDLE_SL;
				break;
			case WPOSE_SABERRIGHT: Anim = BOTH_VS_IDLE_SR;
				break;
			default: Anim = BOTH_VS_LOOKRIGHT;
			}
		}
		else if (Turbo)
		{
			// Kicked In Turbo
			i_blend = 50;
			i_flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS;
			Anim = BOTH_VS_TURBO;
		}
		else if (Flying)
		{
			// Off the ground in a jump
			i_blend = 800;
			i_flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

			switch (WeaponPose)
			{
			case WPOSE_NONE: Anim = BOTH_VS_AIR;
				break;
			case WPOSE_BLASTER: Anim = BOTH_VS_AIR_G;
				break;
			case WPOSE_SABERLEFT: Anim = BOTH_VS_AIR_SL;
				break;
			case WPOSE_SABERRIGHT: Anim = BOTH_VS_AIR_SR;
				break;
			default: assert(0);
			}
		}
		else if (Crashing)
		{
			// Hit the ground!
			i_blend = 100;
			i_flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS;

			switch (WeaponPose)
			{
			case WPOSE_NONE: Anim = BOTH_VS_LAND;
				break;
			case WPOSE_BLASTER: Anim = BOTH_VS_LAND_G;
				break;
			case WPOSE_SABERLEFT: Anim = BOTH_VS_LAND_SL;
				break;
			case WPOSE_SABERRIGHT: Anim = BOTH_VS_LAND_SR;
				break;
			default: assert(0);
			}
		}
		else
		{
			// No Special Moves
			i_blend = 300;
			i_flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS;

			if (p_veh->m_vOrientation[ROLL] <= -20)
			{
				// Lean Left
				switch (WeaponPose)
				{
				case WPOSE_NONE: Anim = BOTH_VS_LEANL;
					break;
				case WPOSE_BLASTER: Anim = BOTH_VS_LEANL_G;
					break;
				case WPOSE_SABERLEFT: Anim = BOTH_VS_LEANL_SL;
					break;
				case WPOSE_SABERRIGHT: Anim = BOTH_VS_LEANL_SR;
					break;
				default: assert(0);
				}
			}
			else if (p_veh->m_vOrientation[ROLL] >= 20)
			{
				// Lean Right
				switch (WeaponPose)
				{
				case WPOSE_NONE: Anim = BOTH_VS_LEANR;
					break;
				case WPOSE_BLASTER: Anim = BOTH_VS_LEANR_G;
					break;
				case WPOSE_SABERLEFT: Anim = BOTH_VS_LEANR_SL;
					break;
				case WPOSE_SABERRIGHT: Anim = BOTH_VS_LEANR_SR;
					break;
				default: assert(0);
				}
			}
			else
			{
				// No Lean
				switch (WeaponPose)
				{
				case WPOSE_NONE: Anim = BOTH_VS_IDLE;
					break;
				case WPOSE_BLASTER: Anim = BOTH_VS_IDLE_G;
					break;
				case WPOSE_SABERLEFT: Anim = BOTH_VS_IDLE_SL;
					break;
				case WPOSE_SABERRIGHT: Anim = BOTH_VS_IDLE_SR;
					break;
				default: assert(0);
				}
			}
		} // No Special Moves
	} // Going backwards?
	NPC_SetAnim(p_veh->m_pPilot, SETANIM_BOTH, Anim, i_flags, i_blend);
}
#else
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
#endif

void G_SetSpeederVehicleFunctions(vehicleInfo_t* pVehInfo)
{
#ifdef SP_GAME
#ifdef QAGAME
	pVehInfo->AnimateVehicle = AnimateVehicle;
	pVehInfo->AnimateRiders = AnimateRiders;
	pVehInfo->Update = update;
#endif
#else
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
#endif

	//shared
	pVehInfo->ProcessMoveCommands = ProcessMoveCommands;
	pVehInfo->ProcessOrientCommands = ProcessOrientCommands;

#ifdef SP_GAME
}

// Following is only in game, not in namespace
#ifdef _JK2MP
#include "../namespace_end.h"
#endif

#ifdef QAGAME
extern void G_AllocateVehicleObject(Vehicle_t** p_veh);
#endif

#ifdef _JK2MP
#include "../namespace_begin.h"
#endif
#else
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
#endif

// Create/Allocate a new Animal Vehicle (initializing it as well).
void G_CreateSpeederNPC(Vehicle_t** p_veh, const char* strType)
{
#ifdef SP_GAME
#ifdef _JK2MP
#ifdef QAGAME
	//these will remain on entities on the client once allocated because the pointer is
	//never stomped. on the server, however, when an ent is freed, the entity struct is
	//memset to 0, so this memory would be lost..
	G_AllocateVehicleObject(p_veh);
#else
	if (!*p_veh)
	{ //only allocate a new one if we really have to
		(*p_veh) = (Vehicle_t*)BG_Alloc(sizeof(Vehicle_t));
	}
#endif
	memset(*p_veh, 0, sizeof(Vehicle_t));
	(*p_veh)->m_pVehicleInfo = &g_vehicleInfo[BG_VehicleGetIndex(strType)];
#else
	// Allocate the Vehicle.
	* p_veh = static_cast<Vehicle_t*>(gi.Malloc(sizeof(Vehicle_t), TAG_G_ALLOC, qtrue));
	(*p_veh)->m_pVehicleInfo = &g_vehicleInfo[BG_VehicleGetIndex(strType)];
#endif
}

#ifdef _JK2MP

#include "../namespace_end.h"

//get rid of all the crazy defs we added for this file
#undef currentAngles
#undef currentOrigin
#undef mins
#undef maxs
#undef legsAnimTimer
#undef torsoAnimTimer
#undef bool
#undef false
#undef true

#undef sqrtf
#undef Q_flrand

#undef MOD_EXPLOSIVE
#endif
#else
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
#endif
