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

#include "qcommon/q_shared.h"
#include "game/g_local.h"

#ifdef SP_GAME
#ifdef _JK2 //SP does not have this preprocessor for game like MP does
#ifndef _JK2MP
#define _JK2MP
#endif
#endif

#ifndef _JK2MP
#include "game/g_functions.h"
#include "game/g_vehicles.h"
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

#define MOD_EXPLOSIVE MOD_SUICIDE
#endif

#ifndef _JK2MP
#define bgEntity_t gentity_t
#endif

#ifdef _JK2MP
extern gentity_t* NPC_Spawn_Do(gentity_t* ent);
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
#else
extern gentity_t* NPC_Spawn_Do(gentity_t* pEnt, qboolean fullSpawnNow);
extern qboolean G_ClearLineOfSight(const vec3_t point1, const vec3_t point2, int ignore, int clipmask);

extern qboolean G_SetG2PlayerModelInfo(gentity_t* pEnt, const char* modelName,
	const char* surf_off, const char* surf_on);
extern void G_RemovePlayerModel(gentity_t* pEnt);
extern void G_ChangePlayerModel(gentity_t* pEnt, const char* newModel);
extern void G_RemoveWeaponModels(gentity_t* ent);
extern void CG_ChangeWeapon(int num);
extern qboolean Q3_TaskIDPending(const gentity_t* ent, taskID_t taskType);
extern void SetClientViewAngle(gentity_t* ent, vec3_t angle);

extern vmCvar_t cg_thirdPersonAlpha;
extern vec3_t playerMins;
extern vec3_t playerMaxs;
extern cvar_t* g_speederControlScheme;
extern cvar_t* in_joystick;
extern void PM_SetAnim(const pmove_t* pm, int setAnimParts, int anim, int setAnimFlags, int blendTime);
extern int PM_AnimLength(const int index, const animNumber_t anim);
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags, int i_blend);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
#endif

#ifdef _JK2MP
#include "../namespace_begin.h"
extern void BG_SetLegsAnimTimer(playerState_t* ps, int time);
extern void BG_SetTorsoAnimTimer(playerState_t* ps, int time);
#include "../namespace_end.h"
void G_VehUpdateShields(gentity_t* targ);
#ifdef QAGAME
extern void VEH_TurretThink(Vehicle_t* p_veh, gentity_t* parent, int turretNum);
#endif
#else
extern void PM_SetTorsoAnimTimer(gentity_t* ent, int* torsoAnimTimer, int time);
extern void PM_SetLegsAnimTimer(gentity_t* ent, int* legsAnimTimer, int time);
extern void VEH_TurretThink(Vehicle_t* p_veh, gentity_t* parent, int turret_num); // g_vehicleTurret.cpp
#endif

extern qboolean BG_UnrestrainedPitchRoll();
extern qboolean BG_VehicleModern(const Vehicle_t* p_veh);
extern float BG_WalkerHeadYaw(const vehicleInfo_t* info, float viewYaw, float bodyYaw);

void Vehicle_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags, const int i_blend)
{
	NPC_SetAnim(ent, setAnimParts, anim, setAnimFlags, i_blend);
}

void G_VehicleTrace(trace_t* results, const vec3_t start, const vec3_t tMins, const vec3_t tMaxs, const vec3_t end,
	int passEntityNum, int contentmask)
{
#ifdef _JK2MP
	trap_Trace(results, start, tMins, tMaxs, end, passEntityNum, contentmask);
#else
	gi.trace(results, start, tMins, tMaxs, end, passEntityNum, contentmask, static_cast<EG2_Collision>(0), 0);
#endif
}
#else
#include "game/bg_vehicles.h"

extern gentity_t* NPC_Spawn_Do(gentity_t* ent);
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
extern void G_DamageFromKiller(gentity_t* pEnt, const gentity_t* p_veh_ent, gentity_t* attacker, vec3_t org,
	int damage,
	int dflags, int mod);

extern void BG_SetAnim(playerState_t* ps, const animation_t* animations, int setAnimParts, int anim, int setAnimFlags);
extern void BG_SetLegsAnimTimer(playerState_t* ps, int time);
extern void BG_SetTorsoAnimTimer(playerState_t* ps, int time);
void G_VehUpdateShields(const gentity_t* targ);
#ifdef _GAME
extern void VEH_TurretThink(Vehicle_t* p_veh, gentity_t* parent, int turretNum);
#endif

extern qboolean BG_UnrestrainedPitchRoll(const playerState_t* ps, const Vehicle_t* p_veh);

void Vehicle_SetAnim(gentity_t* ent, const int setAnimParts, const int anim, const int setAnimFlags, int i_blend)
{
	assert(ent->client);
	BG_SetAnim(&ent->client->ps, bgAllAnims[ent->localAnimIndex].anims, setAnimParts, anim, setAnimFlags);
	ent->s.legsAnim = ent->client->ps.legsAnim;
}

void G_VehicleTrace(trace_t* results, const vec3_t start, const vec3_t tMins, const vec3_t tMaxs, const vec3_t end,
	const int passEntityNum, const int contentmask)
{
	trap->Trace(results, start, tMins, tMaxs, end, passEntityNum, contentmask, qfalse, 0, 0);
}

// a rider who has left the game: gone, or a player no longer connected (an NPC rider - the AI pilots of ai_fighter.c -
// never "connects")
static qboolean G_VehRiderGone(const gentity_t* ent)
{
	return !ent->inuse || !ent->client
		|| ent->s.number < MAX_CLIENTS && ent->client->pers.connected != CON_CONNECTED;
}
#endif

Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt)
{
	const gentity_t* ent = pEnt;

	if (ent && ent->client && ent->client->NPC_class != CLASS_VEHICLE && ent->s.m_iVehicleNum != 0)
	{
		return g_entities[ent->s.m_iVehicleNum].m_pVehicle;
	}
	return NULL;
}

#ifdef SP_GAME
bool G_IsRidingTurboVehicle(const gentity_t* pEnt)
{
	const gentity_t* ent = pEnt;

	if (ent && ent->client && ent->client->NPC_class != CLASS_VEHICLE && ent->s.m_iVehicleNum != 0)
		//ent->client && ( ent->client->ps.eFlags & EF_IN_VEHICLE ) && ent->owner )
	{
		return level.time < g_entities[ent->s.m_iVehicleNum].m_pVehicle->m_iTurboTime;
	}
	return false;
}
#endif

float G_CanJumpToEnemyVeh(Vehicle_t* p_veh, const usercmd_t* pUcmd)
{
#ifdef SP_GAME
#ifndef _JK2MP
	const gentity_t* rider = p_veh->m_pPilot;

	// If There Is An Enemy And We Are At The Same Z Height
	//------------------------------------------------------
	if (rider &&
		rider->enemy &&
		pUcmd->rightmove &&
		fabsf(rider->enemy->currentOrigin[2] - rider->currentOrigin[2]) < 50.0f)
	{
		// If The Enemy Is Riding Another Vehicle
		//----------------------------------------
		const Vehicle_t* enemyVeh = G_IsRidingVehicle(rider->enemy);
		if (enemyVeh)
		{
			// the cached "safe to jump" window only counts while the enemy is still riding
			// (it was returned before this check, and the caller then used a NULL enemy vehicle)
			if (level.time < p_veh->m_safeJumpMountTime)
			{
				return p_veh->m_safeJumpMountRightDot;
			}

			vec3_t toEnemy = {};

			// If He Is Close Enough And Going The Same Speed
			//------------------------------------------------
			VectorSubtract(rider->enemy->currentOrigin, rider->currentOrigin, toEnemy);
			const float toEnemyDistance = VectorNormalize(toEnemy);
			if (toEnemyDistance < 70.0f &&
				p_veh->m_pParentEntity->resultspeed > 100.0f &&
				fabsf(p_veh->m_pParentEntity->resultspeed - enemyVeh->m_pParentEntity->resultspeed) < 100.0f)
			{
				vec3_t riderRight = {};
				vec3_t riderFwd = {};
				// If He Is Either To The Left Or Right Of Me
				//--------------------------------------------
				AngleVectors(rider->currentAngles, riderFwd, riderRight, nullptr);
				const float riderRightDot = DotProduct(riderRight, toEnemy);
				if (pUcmd->rightmove > 0 && riderRightDot > 0.2 || pUcmd->rightmove < 0 && riderRightDot < -0.2)
				{
					vec3_t enemyFwd = {};
					// If We Are Both Going About The Same Direction
					//-----------------------------------------------
					AngleVectors(rider->enemy->currentAngles, enemyFwd, nullptr, nullptr);
					if (DotProduct(enemyFwd, riderFwd) > 0.2f)
					{
						p_veh->m_safeJumpMountTime = level.time + Q_irand(3000, 4000); // Ok, now you get a 3 sec window
						p_veh->m_safeJumpMountRightDot = riderRightDot;
						return riderRightDot;
					} // Same Direction?
				} // To Left Or Right?
			} // Close Enough & Same Speed?
		} // Enemy Riding A Vehicle?
	} // Has Enemy And On Same Z-Height
#endif
	return 0.0f;
}

// Spawn this vehicle into the world.
void G_VehicleSpawn(gentity_t* self)
{
	float yaw = 0.0f;
	gentity_t* vehEnt = nullptr;
#else
	return 0.0f;
}

extern void G_FighterAI_ShipSpawned(const gentity_t* ship);
// Spawn this vehicle into the world.
void G_VehicleSpawn(gentity_t* self)
{
#endif

	VectorCopy(self->SHR_currentOrigin, self->s.origin);

#ifdef SP_GAME
#ifdef _JK2MP
	trap_LinkEntity(self);
#else
	gi.linkentity(self);
#endif

	if (!self->count)
	{
		self->count = 1;
	}

	//save this because self gets removed in next func
	yaw = self->s.angles[YAW];

#ifdef _JK2MP
	vehEnt = NPC_Spawn_Do(self);
#else
	vehEnt = NPC_Spawn_Do(self, qtrue);
#endif

	if (!vehEnt)
	{
		return; //return NULL;
	}
#else
	trap->LinkEntity((sharedEntity_t*)self);

	if (!self->count)
	{
		self->count = 1;
	}

	//save this because self gets removed in next func
	const float yaw = self->s.angles[YAW];

	gentity_t* vehEnt = NPC_Spawn_Do(self);

	if (!vehEnt)
	{
		return; //return NULL;
	}

	if (!vehEnt->m_pVehicle || !vehEnt->NPC)
	{
		//the spawn did not make it a vehicle (not a vehicle type, or the game ran out of memory): nothing to set up
		Com_Printf(S_COLOR_YELLOW "G_VehicleSpawn: '%s' did not spawn as a vehicle\n", vehEnt->NPC_type ? vehEnt->NPC_type : "?");
		return;
	}

	// a new ship nobody has flown: one an AI pilot may take when its side has it to spare (ai_fighter.c)
	G_FighterAI_ShipSpawned(vehEnt);
#endif

	vehEnt->s.angles[YAW] = yaw;
	if (vehEnt->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
	{
		vehEnt->NPC->behaviorState = BS_CINEMATIC;
	}

#ifdef SP_GAME
#ifdef _JK2MP //special check in case someone disconnects/dies while boarding
	if (vehEnt->spawnflags & 1)
	{ //die without pilot
		if (!vehEnt->damage)
		{ //default 10 sec
			vehEnt->damage = 10000;
		}
		if (!vehEnt->speed)
		{ //default 512 units
			vehEnt->speed = 512.0f;
		}
		vehEnt->m_pVehicle->m_iPilotTime = level.time + vehEnt->damage;
	}
#else
	if (vehEnt->spawnflags & 1)
	{
		//die without pilot
		vehEnt->m_pVehicle->m_iPilotTime = level.time + vehEnt->endFrame;
	}

	// an MP map's ship: its side, and maybe an AI pilot (AI_Fighter.cpp)
	extern void G_FighterAI_VehicleSpawned(const gentity_t * spawner, gentity_t * veh);
	G_FighterAI_VehicleSpawned(self, vehEnt);
#endif
	//return vehEnt;
}

// The angles a vehicle's model stands at, for working out where its tags are. A walker stands level at its yaw and
// only its head - a bone - follows the pilot's pitch (as in MP); every other vehicle is its whole orientation.
static void G_VehicleModelAngles(const Vehicle_t* p_veh, vec3_t angles)
{
	VectorCopy(p_veh->m_vOrientation, angles);
	if (p_veh->m_pVehicleInfo && p_veh->m_pVehicleInfo->type == VH_WALKER)
	{
		angles[PITCH] = angles[ROLL] = 0.0f;
	}
}

// A walker looks up and down with its head alone: the "thoracic" bone takes the pitch (as MP's BG_G2ATSTAngles).
// The cgame draws this same ghoul2 model, so this is all it takes.
static void G_WalkerHeadPitch(const Vehicle_t* p_veh, gentity_t* parent)
{
	if (!p_veh->m_pVehicleInfo || p_veh->m_pVehicleInfo->type != VH_WALKER
		|| !parent->ghoul2.size() || parent->playerModel < 0)
	{
		return;
	}
	//(2026-12-12) g_vehicleModernControls: the head also turns toward the pilot's view, as far as lookYaw (WalkerNPC.cpp)
	const float head_yaw = BG_VehicleModern(p_veh) && p_veh->m_pPilot && p_veh->m_pPilot->client
		? BG_WalkerHeadYaw(p_veh->m_pVehicleInfo, p_veh->m_pPilot->client->ps.viewangles[YAW], p_veh->m_vOrientation[YAW])
		: 0.0f;
	const vec3_t head_angles = { p_veh->m_vOrientation[PITCH], head_yaw, 0.0f };
	gi.G2API_SetBoneAngles(&parent->ghoul2[parent->playerModel], "thoracic", head_angles, BONE_ANGLES_POSTMULT,
		POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, cg.time ? cg.time : level.time);
}
#else
	if (vehEnt->spawnflags & 1)
	{
		//die without pilot
		if (!vehEnt->damage)
		{
			//default 10 sec
			vehEnt->damage = 10000;
		}
		if (!vehEnt->speed)
		{
			//default 512 units
			vehEnt->speed = 512.0f;
		}
		vehEnt->m_pVehicle->m_iPilotTime = level.time + vehEnt->damage;
	}
	//return vehEnt;
}
#endif

// Attachs an entity to the vehicle it's riding (it's owner).
void G_AttachToVehicle(gentity_t* pEnt, usercmd_t** ucmd)
{
#ifdef SP_GAME
	gentity_t* vehEnt = nullptr;
	mdxaBone_t boltMatrix = {};
	gentity_t* ent = nullptr;
	vec3_t model_angles = {};

	if (!pEnt || !ucmd)
		return;

	ent = pEnt;
	vehEnt = ent->owner;
#else
	mdxaBone_t boltMatrix = { 0 };

	if (!pEnt || !ucmd)
		return;

	gentity_t* ent = pEnt;

	gentity_t* vehEnt = &g_entities[ent->r.ownerNum];
#endif
	ent->waypoint = vehEnt->waypoint; // take the veh's waypoint as your own

	if (!vehEnt->m_pVehicle)
		return;

#ifdef SP_GAME
	// Get the driver tag.
	G_VehicleModelAngles(vehEnt->m_pVehicle, model_angles);
	gi.G2API_GetBoltMatrix(vehEnt->ghoul2, vehEnt->playerModel, vehEnt->crotchBolt, &boltMatrix, model_angles, vehEnt->currentOrigin, cg.time ? cg.time : level.time, nullptr, vehEnt->s.modelScale);
	gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent->client->ps.origin);
#else
	const int crotchBolt = trap->G2API_AddBolt(vehEnt->ghoul2, 0, "*driver");

	// Get the driver tag.
	trap->G2API_GetBoltMatrix(vehEnt->ghoul2, 0, crotchBolt, &boltMatrix,
		vehEnt->m_pVehicle->m_vOrientation, vehEnt->r.currentOrigin,
		level.time, NULL, vehEnt->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, ent->client->ps.origin);
	G_SetOrigin(ent, ent->client->ps.origin);
#endif
	SHR_LinkEntity(ent);
}

#ifdef SP_GAME
void G_KnockOffVehicle(gentity_t* pRider, const gentity_t* self, const qboolean bPull)
{
	vec3_t riderAngles = {}, fDir = {}, rDir = {}, dir2Me = {};

	if (!pRider || !pRider->client)
	{
		return;
	}

	Vehicle_t* p_veh = G_IsRidingVehicle(pRider);

	if (!p_veh || !p_veh->m_pVehicleInfo)
	{
		return;
	}

	VectorCopy(pRider->currentAngles, riderAngles);
	riderAngles[0] = 0;
	AngleVectors(riderAngles, fDir, rDir, nullptr);
	VectorSubtract(self->currentOrigin, pRider->currentOrigin, dir2Me);
	dir2Me[2] = 0;
	VectorNormalize(dir2Me);
	const float fDot = DotProduct(fDir, dir2Me);
	if (fDot >= 0.5f)
	{
		//I'm in front of them
		if (bPull)
		{
			//pull them foward
			p_veh->m_EjectDir = VEH_EJECT_FRONT;
		}
		else
		{
			//push them back
			p_veh->m_EjectDir = VEH_EJECT_REAR;
		}
	}
	else if (fDot <= -0.5f)
	{
		//I'm behind them
		if (bPull)
		{
			//pull them back
			p_veh->m_EjectDir = VEH_EJECT_REAR;
		}
		else
		{
			//push them forward
			p_veh->m_EjectDir = VEH_EJECT_FRONT;
		}
	}
	else
	{
		//to the side of them
		const float rDot = DotProduct(rDir, dir2Me);
		if (rDot >= 0.0f)
		{
			//to the right
			if (bPull)
			{
				//pull them right
				p_veh->m_EjectDir = VEH_EJECT_RIGHT;
			}
			else
			{
				//push them left
				p_veh->m_EjectDir = VEH_EJECT_LEFT;
			}
		}
		else
		{
			//to the left
			if (bPull)
			{
				//pull them left
				p_veh->m_EjectDir = VEH_EJECT_LEFT;
			}
			else
			{
				//push them right
				p_veh->m_EjectDir = VEH_EJECT_RIGHT;
			}
		}
	}
	//now forcibly eject them
	p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qtrue);
}

//#ifndef _JK2MP //don't want this in mp at least for now
void G_DrivableATSTDie(gentity_t* self)
{}

void G_DriveATST(gentity_t* pEnt, gentity_t* atst)
{
	// SAFETY FIX: pEnt or pEnt->client may be NULL in edge cases
	if (pEnt == NULL || pEnt->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "G_DriveATST: NULL pEnt or pEnt->client\n");
		return;
	}

	if (pEnt->NPC_type && pEnt->client->NPC_class == CLASS_ATST)
	{
		//already an atst, switch back
		G_RemovePlayerModel(pEnt);
		pEnt->NPC_type = "player";
		pEnt->client->NPC_class = CLASS_PLAYER;
		pEnt->flags &= ~FL_SHIELDED;
		pEnt->client->ps.eFlags &= ~EF_IN_ATST;

		VectorCopy(playerMins, pEnt->mins);
		VectorCopy(playerMaxs, pEnt->maxs);
		pEnt->client->crouchheight = CROUCH_MAXS_2;
		pEnt->client->standheight = DEFAULT_MAXS_2;

		G_ChangePlayerModel(pEnt, pEnt->NPC_type);

		pEnt->client->ps.stats[STAT_WEAPONS] &= ~(1 << WP_ATST_MAIN | 1 << WP_ATST_SIDE);
		pEnt->client->ps.ammo[weaponData[WP_ATST_MAIN].ammoIndex] = 0;
		pEnt->client->ps.ammo[weaponData[WP_ATST_SIDE].ammoIndex] = 0;

		if (pEnt->client->ps.stats[STAT_WEAPONS] & (1 << WP_BLASTER))
		{
			CG_ChangeWeapon(WP_BLASTER);
			if (cg_gunAutoFirst.integer)
			{
				gi.cvar_set("cg_thirdperson", "0");
			}
		}
		else
		{
			CG_ChangeWeapon(WP_NONE);
		}

		cg.overrides.active &= ~(CG_OVERRIDE_3RD_PERSON_RNG |
			CG_OVERRIDE_3RD_PERSON_VOF |
			CG_OVERRIDE_3RD_PERSON_POF |
			CG_OVERRIDE_3RD_PERSON_APH);

		cg.overrides.thirdPersonRange =
			cg.overrides.thirdPersonVertOffset =
			cg.overrides.thirdPersonPitchOffset = 0;

		cg.overrides.thirdPersonAlpha = cg_thirdPersonAlpha.value;

		pEnt->client->ps.viewheight = pEnt->maxs[2] + STANDARD_VIEWHEIGHT_OFFSET;
	}
	else
	{
		//become an atst
		pEnt->NPC_type = "atst";
		pEnt->client->NPC_class = CLASS_ATST;
		pEnt->client->ps.eFlags |= EF_IN_ATST;
		pEnt->flags |= FL_SHIELDED;

		VectorSet(pEnt->mins, ATST_MINS0, ATST_MINS1, ATST_MINS2);
		VectorSet(pEnt->maxs, ATST_MAXS0, ATST_MAXS1, ATST_MAXS2);

		pEnt->client->crouchheight = ATST_MAXS2;
		pEnt->client->standheight = ATST_MAXS2;

		if (!atst)
		{
			G_ChangePlayerModel(pEnt, "atst");
			NPC_SetAnim(pEnt, SETANIM_BOTH, BOTH_STAND1, SETANIM_FLAG_OVERRIDE, 200);
		}
		else
		{
			G_RemovePlayerModel(pEnt);
			G_RemoveWeaponModels(pEnt);

			gi.G2API_CopyGhoul2Instance(atst->ghoul2, pEnt->ghoul2, -1);
			pEnt->playerModel = 0;

			G_SetG2PlayerModelInfo(pEnt, "atst", NULL, NULL);

			gi.G2API_SetSurfaceOnOff(&pEnt->ghoul2[pEnt->playerModel],
				"head_hatchcover",
				0x00000002);

			G_Sound(pEnt, G_SoundIndex("sound/chars/atst/atst_hatch_close"));
		}

		pEnt->s.radius = 320;

		const gitem_t* item = FindItemForWeapon(WP_ATST_MAIN);
		CG_RegisterItemSounds(item - bg_itemlist);
		CG_RegisterItemVisuals(item - bg_itemlist);

		item = FindItemForWeapon(WP_ATST_SIDE);
		CG_RegisterItemSounds(item - bg_itemlist);
		CG_RegisterItemVisuals(item - bg_itemlist);

		pEnt->client->ps.stats[STAT_WEAPONS] |= (1 << WP_ATST_MAIN | 1 << WP_ATST_SIDE);

		pEnt->client->ps.ammo[weaponData[WP_ATST_MAIN].ammoIndex] = ammoData[weaponData[WP_ATST_MAIN].ammoIndex].max;

		pEnt->client->ps.ammo[weaponData[WP_ATST_SIDE].ammoIndex] = ammoData[weaponData[WP_ATST_SIDE].ammoIndex].max;

		CG_ChangeWeapon(WP_ATST_MAIN);

		item = FindItemForWeapon(WP_EMPLACED_GUN);
		CG_RegisterItemSounds(item - bg_itemlist);
		CG_RegisterItemVisuals(item - bg_itemlist);

		item = FindItemForWeapon(WP_ROCKET_LAUNCHER);
		CG_RegisterItemSounds(item - bg_itemlist);
		CG_RegisterItemVisuals(item - bg_itemlist);

		item = FindItemForWeapon(WP_BOWCASTER);
		CG_RegisterItemSounds(item - bg_itemlist);
		CG_RegisterItemVisuals(item - bg_itemlist);

		gi.cvar_set("cg_thirdperson", "1");
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_RNG;
		cg.overrides.thirdPersonRange = 240;

		pEnt->client->ps.viewheight = 120;
	}
}
#endif

//#endif //_JK2MP

// Animate the vehicle and it's riders.
static void Animate(Vehicle_t* p_veh)
{
	// Validate a pilot rider.
	if (p_veh->m_pPilot)
	{
		if (p_veh->m_pVehicleInfo->AnimateRiders)
		{
			p_veh->m_pVehicleInfo->AnimateRiders(p_veh);
		}
	}

	p_veh->m_pVehicleInfo->AnimateVehicle(p_veh);
}

// Determine whether this entity is able to board this vehicle or not.
#ifdef SP_GAME
static bool ValidateBoard(Vehicle_t* p_veh, bgEntity_t* pEnt)
{
#else
static qboolean ValidateBoard(Vehicle_t* p_veh, bgEntity_t* pEnt)
{
#endif
	// Determine where the entity is entering the vehicle from (left, right, or back).
	vec3_t v_veh_to_ent = { 0 };
	vec3_t v_veh_dir = { 0 };
#ifdef SP_GAME
	const gentity_t* parent = p_veh->m_pParentEntity;
	const gentity_t* ent = pEnt;
#else
	const gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
	const gentity_t* ent = (gentity_t*)pEnt;
#endif
	vec3_t v_veh_angles = { 0 };

	if (p_veh->m_iDieTime > 0)
	{
#ifdef SP_GAME
		return false;
	}

	if (ent->health <= 0)
	{
		//dead men can't ride vehicles
		return false;
#else
		return qfalse;
#endif
	}

	if (p_veh->m_pPilot != NULL)
	{
		//already have a driver!
		if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//I know, I know, this should by in the fighters's validateboard()
			//can never steal a fighter from it's pilot
#ifdef SP_GAME
			return false;
#else
			if (p_veh->m_iNumPassengers < p_veh->m_pVehicleInfo->maxPassengers)
			{
				return qtrue;
			}
			return qfalse;
#endif
		}
		if (p_veh->m_pVehicleInfo->type == VH_WALKER)
		{
			//I know, I know, this should by in the walker's validateboard()
			if (!ent->client || ent->client->ps.groundEntityNum != parent->s.number)
			{
				//can only steal an occupied AT-ST if you're on top (by the hatch)
#ifdef SP_GAME
				return false;
#else
				return qfalse;
#endif
			}
		}
		else if (p_veh->m_pVehicleInfo->type == VH_SPEEDER)
		{
			//you can only steal the bike from the driver if you landed on the driver or bike
			return p_veh->m_iBoarding == VEH_MOUNT_THROW_LEFT || p_veh->m_iBoarding == VEH_MOUNT_THROW_RIGHT;
		}
	}
	// Yes, you shouldn't have put this here (you 'should' have made an 'overriden' ValidateBoard func), but in this
	// instance it's more than adequate (which is why I do it too :-). Making a whole other function for this is silly.
	else if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
	{
		// If you're a fighter, you allow everyone to enter you from all directions.
#ifdef SP_GAME
		return true;
#else
		return qtrue;
#endif
	}

	// Clear out all orientation axis except for the yaw.
	VectorSet(v_veh_angles, 0, parent->SHR_currentAngles[YAW], 0);

	// Vector from Entity to Vehicle.
	VectorSubtract(ent->SHR_currentOrigin, parent->SHR_currentOrigin, v_veh_to_ent);
	v_veh_to_ent[2] = 0;
	VectorNormalize(v_veh_to_ent);

	// Get the right vector.
	AngleVectors(v_veh_angles, NULL, v_veh_dir, NULL);
	VectorNormalize(v_veh_dir);

	// Find the angle between the vehicle right vector and the vehicle to entity vector.
	const float fDot = DotProduct(v_veh_to_ent, v_veh_dir);

	// If the entity is within a certain angle to the left of the vehicle...
	if (fDot >= 0.5f)
	{
		// Right board.
		p_veh->m_iBoarding = -2;
	}
	else if (fDot <= -0.5f)
	{
		// Left board.
		p_veh->m_iBoarding = -1;
	}
	// Maybe they're trying to board from the back...
	else
	{
		// The forward vector of the vehicle.
		//	AngleVectors( vVehAngles, vVehDir, NULL, NULL );
		//	VectorNormalize( vVehDir );

		// Find the angle between the vehicle forward and the vehicle to entity vector.
		//	fDot = DotProduct( vVehToEnt, vVehDir );

		// If the entity is within a certain angle behind the vehicle...
		//if ( fDot <= -0.85f )
		{
			// Jump board.
			p_veh->m_iBoarding = -3;
		}
	}

	// If for some reason we couldn't board, leave...
#ifdef SP_GAME
	if (p_veh->m_iBoarding > -1)
		return false;

	return true;
}

// Board this Vehicle (get on). The first entity to board an empty vehicle becomes the Pilot.
static bool Board(Vehicle_t* p_veh, bgEntity_t* pEnt)
{
	vec3_t vPlayerDir = {};
	auto ent = pEnt;
	auto parent = p_veh->m_pParentEntity;

	// If it's not a valid entity, OR if the vehicle is blowing up (it's dead), OR it's not
	// empty, OR we're already being boarded, OR the person trying to get on us is already
	// in a vehicle (that was a fun bug :-), leave!
	if (!ent || parent->health <= 0 /*|| !( parent->client->ps.eFlags & EF_EMPTY_VEHICLE )*/ || p_veh->m_iBoarding > 0 ||
#ifdef _JK2MP
	(ent->client->ps.m_iVehicleNum))
#else
		ent->s.m_iVehicleNum != 0)
#endif
		return false;

	// Bucking so we can't do anything (NOTE: Should probably be a better name since fighters don't buck...).
	if (p_veh->m_ulFlags & VEH_BUCKING)
		return false;

	// Validate the entity's ability to board this vehicle.
	if (!p_veh->m_pVehicleInfo->ValidateBoard(p_veh, pEnt))
		return false;
#else
	if (p_veh->m_iBoarding > -1)
		return qfalse;

	return qtrue;
}

#ifdef VEH_CONTROL_SCHEME_4
static void FighterStorePilotViewAngles(Vehicle_t* p_veh, bgEntity_t* parent)
{
	playerState_t* rider_ps;
	bgEntity_t* rider = NULL;
	if (parent->s.owner != ENTITYNUM_NONE)
	{
		rider = PM_BGEntForNum(parent->s.owner); //&g_entities[parent->r.ownerNum];
	}

	if (!rider)
	{
		rider = parent;
	}

	rider_ps = rider->playerState;
	VectorClear(p_veh->m_vPrevRiderViewAngles);
	p_veh->m_vPrevRiderViewAngles[YAW] = AngleNormalize180(rider_ps->viewangles[YAW]);
}
#endif// VEH_CONTROL_SCHEME_4

// Board this Vehicle (get on). The first entity to board an empty vehicle becomes the Pilot.
static qboolean Board(Vehicle_t* p_veh, bgEntity_t* pEnt)
{
	vec3_t vPlayerDir = { 0 };

	// SAFETY: ent must be valid (fixes C6011)
	gentity_t* ent = (gentity_t*)pEnt;
	if (!ent || !ent->client)
	{
		Com_Printf(S_COLOR_RED "Board: ent or ent->client is NULL\n");
		return qfalse;
	}

	gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;

	// If it's not a valid entity, OR if the vehicle is blowing up (it's dead), OR it's not
	// empty, OR we're already being boarded, OR the person trying to get on us is already
	// in a vehicle, leave!
	if (parent->health <= 0 ||
		p_veh->m_iBoarding > 0 ||
		ent->client->ps.m_iVehicleNum)
	{
		return qfalse;
	}

	// Bucking so we can't do anything
	if (p_veh->m_ulFlags & VEH_BUCKING)
	{
		return qfalse;
	}

	// Validate the entity's ability to board this vehicle.
	if (!p_veh->m_pVehicleInfo->ValidateBoard(p_veh, pEnt))
	{
		return qfalse;
	}
#endif

	// FIXME FIXME!!! Ask Mike monday where ent->client->ps.eFlags might be getting changed!!! It is always 0 (when it should
	// be 1024) so a person riding a vehicle is able to ride another vehicle!!!!!!!!

	// Tell everybody their status.
	// ALWAYS let the player be the pilot.
	if (ent->s.number < MAX_CLIENTS)
	{
		p_veh->m_pOldPilot = p_veh->m_pPilot;

#ifdef SP_GAME
#ifdef _JK2MP
		if (!p_veh->m_pPilot)
		{ //become the pilot, if there isn't one now
			p_veh->m_pVehicleInfo->SetPilot(p_veh, (bgEntity_t*)ent);
		}
		// If we're not yet full...
		else if (p_veh->m_iNumPassengers < p_veh->m_pVehicleInfo->maxPassengers)
		{
			int i;
			// Find an empty slot and put that passenger here.
			for (i = 0; i < p_veh->m_pVehicleInfo->maxPassengers; i++)
			{
				if (p_veh->m_ppPassengers[i] == nullptr)
				{
					p_veh->m_ppPassengers[i] = (bgEntity_t*)ent;
#ifdef QAGAME
					//Server just needs to tell client which passengernum he is
					if (ent->client)
					{
						ent->client->ps.generic1 = i + 1;
					}
#endif
					break;
				}
			}
			p_veh->m_iNumPassengers++;
		}
		// We're full, sorry...
		else
		{
			return false;
		}
		ent->s.m_iVehicleNum = parent->s.number;
		if (ent->client)
		{
			ent->client->ps.m_iVehicleNum = ent->s.m_iVehicleNum;
		}
		if (p_veh->m_pPilot == (bgEntity_t*)ent)
		{
			parent->r.ownerNum = ent->s.number;
			parent->s.owner = parent->r.ownerNum; //for prediction
		}
#else
		p_veh->m_pVehicleInfo->SetPilot(p_veh, ent);
		ent->s.m_iVehicleNum = parent->s.number;
		parent->owner = ent;
#endif

#if defined(QAGAME) || !defined(_JK2MP) // SP too: QAGAME is never defined in this file, so SP never released docked ships
		{
			gentity_t* gParent = (gentity_t*)parent;
			if ((gParent->spawnflags & 2))
			{//was being suspended
				gParent->spawnflags &= ~2;//SUSPENDED - clear this spawnflag, no longer docked, okay to free-fall if not in space
#ifdef _JK2MP
				G_Sound(gParent, CHAN_AUTO, G_SoundIndex("sound/vehicles/common/release.wav"));
#else
				G_Sound(gParent, G_SoundIndex("sound/vehicles/common/release.wav"));
#endif
				if (gParent->fly_sound_debounce_time)
				{//we should drop like a rock for a few seconds
					p_veh->m_iDropTime = level.time + gParent->fly_sound_debounce_time;
				}
			}
		}
#endif

#ifndef _JK2MP
		gi.cvar_set("cg_thirdperson", "1"); //go to third person
		if (p_veh->m_pVehicleInfo->type != VH_FIGHTER && p_veh->m_pVehicleInfo->type != VH_WALKER)
		{
			//tell them how to get out! (Not in a ship or a walker: jump does not leave those - use does - and in a ship
			//jump is the turbo.)
			CG_CenterPrint("@SP_INGAME_EXIT_VIEW", SCREEN_HEIGHT * 0.86);
		}
#endif

		//FIXME: rider needs to look in vehicle's direction when he gets in
		// Clear these since they're used to turn the vehicle now.
		/*SetClientViewAngle( ent, p_veh->m_vOrientation );
		memset( &parent->client->usercmd, 0, sizeof( usercmd_t ) );
		memset( &p_veh->m_ucmd, 0, sizeof( usercmd_t ) );
		VectorClear( parent->client->ps.viewangles );
		VectorClear( parent->client->ps.delta_angles );*/

		// Set the looping sound only when there is a pilot (when the vehicle is "on").
		if (p_veh->m_pVehicleInfo->soundLoop)
		{
#ifdef _JK2MP
			parent->client->ps.loopSound = parent->s.loopSound = p_veh->m_pVehicleInfo->soundLoop;
#else

			parent->s.loopSound = p_veh->m_pVehicleInfo->soundLoop;
#endif
		}
	}
	else
	{
		// If there's no pilot, try to drive this vehicle.
		if (p_veh->m_pPilot == nullptr)
		{
#ifdef _JK2MP
			p_veh->m_pVehicleInfo->SetPilot(p_veh, (bgEntity_t*)ent);
			// TODO: Set pilot should do all this stuff....
			parent->r.ownerNum = ent->s.number;
			parent->s.owner = parent->r.ownerNum; //for prediction
#else
			p_veh->m_pVehicleInfo->SetPilot(p_veh, ent);
			// TODO: Set pilot should do all this stuff....
			parent->owner = ent;
#endif
			// Set the looping sound only when there is a pilot (when the vehicle is "on").
			if (p_veh->m_pVehicleInfo->soundLoop)
			{
#ifdef _JK2MP
				parent->client->ps.loopSound = parent->s.loopSound = p_veh->m_pVehicleInfo->soundLoop;
#else
				parent->s.loopSound = p_veh->m_pVehicleInfo->soundLoop;
#endif
#else
		if (!p_veh->m_pPilot)
		{
			// become the pilot
			p_veh->m_pVehicleInfo->SetPilot(p_veh, (bgEntity_t*)ent);
		}
		else if (p_veh->m_iNumPassengers < p_veh->m_pVehicleInfo->maxPassengers)
		{
			// Find an empty passenger slot
			qboolean seated = qfalse;
			for (int i = 0; i < p_veh->m_pVehicleInfo->maxPassengers && i < VEH_MAX_PASSENGERS; i++)
			{
				if (p_veh->m_ppPassengers[i] == NULL)
				{
					p_veh->m_ppPassengers[i] = (bgEntity_t*)ent;
#ifdef _GAME
					ent->client->ps.generic1 = i + 1;
#endif
					seated = qtrue;
					break;
				}
			}
			if (!seated)
			{
				return qfalse; // no free slot: don't count a passenger that isn't aboard
			}
			p_veh->m_iNumPassengers++;
		}
		else
		{
			return qfalse; // full
		}

		ent->s.m_iVehicleNum = parent->s.number;
		ent->client->ps.m_iVehicleNum = ent->s.m_iVehicleNum;

		if (p_veh->m_pPilot == (bgEntity_t*)ent)
		{
			parent->r.ownerNum = ent->s.number;
			parent->s.owner = parent->r.ownerNum;
		}

#ifdef _GAME
		gentity_t* gParent = parent;
		if (gParent->spawnflags & 2)
		{
			gParent->spawnflags &= ~2;
			G_Sound(gParent, CHAN_AUTO, G_SoundIndex("sound/vehicles/common/release.wav"));

			if (gParent->fly_sound_debounce_time)
			{
				p_veh->m_iDropTime = level.time + gParent->fly_sound_debounce_time;
			}
		}
#endif

		if (p_veh->m_pVehicleInfo->soundLoop)
		{
			parent->client->ps.loopSound = parent->s.loopSound = p_veh->m_pVehicleInfo->soundLoop;
		}
	}
	else
	{
		// NPC boarding logic
		if (!p_veh->m_pPilot)
		{
			p_veh->m_pVehicleInfo->SetPilot(p_veh, (bgEntity_t*)ent);

			parent->r.ownerNum = ent->s.number;
			parent->s.owner = parent->r.ownerNum;

			if (p_veh->m_pVehicleInfo->soundLoop)
			{
				parent->client->ps.loopSound = parent->s.loopSound = p_veh->m_pVehicleInfo->soundLoop;
#endif
			}

			parent->client->ps.speed = 0;
			memset(&p_veh->m_ucmd, 0, sizeof(usercmd_t));
		}
#ifdef SP_GAME
		// We're full, sorry...
		else
		{
			return false;
		}
	}

	// Make sure the entity knows it's in a vehicle.
#ifdef _JK2MP
	ent->client->ps.m_iVehicleNum = parent->s.number;
	ent->r.ownerNum = parent->s.number;
	ent->s.owner = ent->r.ownerNum; //for prediction
	if (p_veh->m_pPilot == (bgEntity_t*)ent)
	{
		parent->client->ps.m_iVehicleNum = ent->s.number + 1; //always gonna be under MAX_CLIENTS so no worries about 1 byte overflow
	}
#else
	ent->s.m_iVehicleNum = parent->s.number;
	ent->owner = parent;
	parent->s.m_iVehicleNum = ent->s.number + 1;
	// Same playerState fields as MP: cgame uses them for "my vehicle" (hyperspace, camera, HUD)
	if (ent->client)
	{
		ent->client->ps.m_iVehicleNum = parent->s.number;
	}
	if (parent->client)
	{
		parent->client->ps.m_iVehicleNum = ent->s.number + 1;
	}
#endif

	if (p_veh->m_pVehicleInfo->numHands == 2 && ent->client)
	{
		//switch to vehicle weapon
#ifndef _JK2MP
		if (ent->s.number < MAX_CLIENTS)
		{
			// Riding means you get WP_NONE
			ent->client->ps.stats[STAT_WEAPONS] |= 1 << WP_NONE;
		}
		//PM_WeaponOkOnVehicle
		if (ent->client->ps.weapon != WP_SABER
			&& ent->client->ps.weapon != WP_BLASTER_PISTOL
			&& ent->client->ps.weapon != WP_BLASTER
			&& ent->client->ps.weapon != WP_BRYAR_PISTOL
			&& ent->client->ps.weapon != WP_BOWCASTER
			&& ent->client->ps.weapon != WP_REPEATER
			&& ent->client->ps.weapon != WP_DEMP2
			&& ent->client->ps.weapon != WP_FLECHETTE
			|| !(p_veh->m_pVehicleInfo->type == VH_ANIMAL || p_veh->m_pVehicleInfo->type == VH_SPEEDER))
		{
			//switch to weapon none?
			if (ent->s.number < MAX_CLIENTS)
			{
				CG_ChangeWeapon(WP_NONE);
			}
			ent->client->ps.weapon = WP_NONE;
			G_RemoveWeaponModels(ent);
		}
#endif
	}

	if (p_veh->m_pVehicleInfo->hideRider)
	{
		//hide the rider
		p_veh->m_pVehicleInfo->Ghost(p_veh, ent);
	}

	// Play the start sounds
	if (p_veh->m_pVehicleInfo->soundOn)
	{
#ifdef _JK2MP
		G_Sound(parent, CHAN_AUTO, p_veh->m_pVehicleInfo->soundOn);
#else
		// NOTE: Use this type so it's spatialized and updates play origin as bike moves - MCG
		G_SoundIndexOnEnt(parent, CHAN_AUTO, p_veh->m_pVehicleInfo->soundOn);
#endif
	}
#else
		else if (p_veh->m_iNumPassengers < p_veh->m_pVehicleInfo->maxPassengers)
		{
			qboolean seated = qfalse;
			for (int i = 0; i < p_veh->m_pVehicleInfo->maxPassengers && i < VEH_MAX_PASSENGERS; i++)
			{
				if (p_veh->m_ppPassengers[i] == NULL)
				{
					p_veh->m_ppPassengers[i] = (bgEntity_t*)ent;
#ifdef _GAME
					ent->client->ps.generic1 = i + 1;
#endif
					seated = qtrue;
					break;
				}
			}
			if (!seated)
			{
				return qfalse; // no free slot
			}
			p_veh->m_iNumPassengers++;
		}
		else
		{
			return qfalse;
		}
	}

	// Make sure the entity knows it's in a vehicle.
	ent->client->ps.m_iVehicleNum = parent->s.number;
	ent->r.ownerNum = parent->s.number;
	ent->s.owner = ent->r.ownerNum;

	if (p_veh->m_pPilot == (bgEntity_t*)ent)
	{
		parent->client->ps.m_iVehicleNum = ent->s.number + 1;
	}

	if (p_veh->m_pVehicleInfo->numHands == 2)
	{
		// switch to vehicle weapon (FIXME)
	}

	if (p_veh->m_pVehicleInfo->hideRider)
	{
		p_veh->m_pVehicleInfo->Ghost(p_veh, (bgEntity_t*)ent);
	}

	if (p_veh->m_pVehicleInfo->soundOn)
	{
		G_Sound(parent, CHAN_AUTO, p_veh->m_pVehicleInfo->soundOn);
	}

#ifdef VEH_CONTROL_SCHEME_4
	if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
	{
		FighterStorePilotViewAngles(p_veh, (bgEntity_t*)parent);
	}
#endif
#endif

	VectorCopy(p_veh->m_vOrientation, vPlayerDir);
	vPlayerDir[ROLL] = 0;
	SetClientViewAngle(ent, vPlayerDir);

#ifdef SP_GAME
	return true;
}

static bool VEH_TryEject(const Vehicle_t* p_veh,
	gentity_t* parent,
	gentity_t* ent,
	const int ejectDir,
	vec3_t vExitPos)
{
	float fEntDiag = 0.0f;
#else
	return qtrue;
}

static qboolean VEH_TryEject(const Vehicle_t* p_veh,
	const gentity_t* parent,
	gentity_t* ent,
	const int ejectDir,
	vec3_t vExitPos)
{
#endif
	vec3_t vEntMins = { 0 }, vEntMaxs = { 0 }, vVehLeaveDir = { 0 }, vVehAngles = { 0 };
#ifdef SP_GAME
	trace_t m_ExitTrace;
#else
	trace_t m_ExitTrace = { 0 };
#endif

	// Make sure that the entity is not 'stuck' inside the vehicle (since their bboxes will now intersect).
	// This makes the entity leave the vehicle from the right side.
	VectorSet(vVehAngles, 0, parent->SHR_currentAngles[YAW], 0);
	switch (ejectDir)
	{
		// Left.
	case VEH_EJECT_LEFT:
		AngleVectors(vVehAngles, NULL, vVehLeaveDir, NULL);
		vVehLeaveDir[0] = -vVehLeaveDir[0];
		vVehLeaveDir[1] = -vVehLeaveDir[1];
		vVehLeaveDir[2] = -vVehLeaveDir[2];
		break;
		// Right.
	case VEH_EJECT_RIGHT:
		AngleVectors(vVehAngles, NULL, vVehLeaveDir, NULL);
		break;
		// Front.
	case VEH_EJECT_FRONT:
		AngleVectors(vVehAngles, vVehLeaveDir, NULL, NULL);
		break;
		// Rear.
	case VEH_EJECT_REAR:
		AngleVectors(vVehAngles, vVehLeaveDir, NULL, NULL);
		vVehLeaveDir[0] = -vVehLeaveDir[0];
		vVehLeaveDir[1] = -vVehLeaveDir[1];
		vVehLeaveDir[2] = -vVehLeaveDir[2];
		break;
		// Top.
	case VEH_EJECT_TOP:
		AngleVectors(vVehAngles, NULL, NULL, vVehLeaveDir);
		break;
		// Bottom?.
	case VEH_EJECT_BOTTOM:
		break;
	default:;
	}
	VectorNormalize(vVehLeaveDir);
	//NOTE: not sure why following line was needed - MCG
	//p_veh->m_EjectDir = VEH_EJECT_LEFT;

	// Since (as of this time) the collidable geometry of the entity is just an axis
	// aligned box, we need to get the diagonal length of it in case we come out on that side.
	// Diagonal Length == squareroot( squared( Sidex / 2 ) + squared( Sidey / 2 ) );

	// TODO: DO diagonal for entity.

	float fBias = 1.0f;
	if (p_veh->m_pVehicleInfo->type == VH_WALKER)
	{
		//hacktastic!
		fBias += 0.2f;
	}
	VectorCopy(ent->SHR_currentOrigin, vExitPos);
	const float fVehDiag = sqrtf(parent->SHR_maxs[0] * parent->SHR_maxs[0] + parent->SHR_maxs[1] * parent->SHR_maxs[1]);
	VectorCopy(ent->SHR_maxs, vEntMaxs);
#ifdef SP_GAME
#ifdef _JK2MP
	if (ent->s.number < MAX_CLIENTS)
	{//for some reason, in MP, player client mins and maxs are never stored permanently, just set to these hardcoded numbers in PMove
		vEntMaxs[0] = 15;
		vEntMaxs[1] = 15;
	}
#endif
	fEntDiag = sqrtf(vEntMaxs[0] * vEntMaxs[0] + vEntMaxs[1] * vEntMaxs[1]);
#else
	if (ent->s.number < MAX_CLIENTS)
	{
		//for some reason, in MP, player client mins and maxs are never stored permanently, just set to these hardcoded numbers in PMove
		vEntMaxs[0] = 15;
		vEntMaxs[1] = 15;
	}
	const float fEntDiag = sqrtf(vEntMaxs[0] * vEntMaxs[0] + vEntMaxs[1] * vEntMaxs[1]);
#endif
	vVehLeaveDir[0] *= (fVehDiag + fEntDiag) * fBias; // x
	vVehLeaveDir[1] *= (fVehDiag + fEntDiag) * fBias; // y
	vVehLeaveDir[2] *= (fVehDiag + fEntDiag) * fBias;
	VectorAdd(vExitPos, vVehLeaveDir, vExitPos);

	//we actually could end up *not* getting off if the trace fails...
	// Check to see if this new position is a valid place for our entity to go.
#ifdef SP_GAME
#ifdef _JK2MP
	VectorSet(vEntMins, -15.0f, -15.0f, DEFAULT_MINS_2);
	VectorSet(vEntMaxs, 15.0f, 15.0f, DEFAULT_MAXS_2);
#else
	VectorCopy(ent->mins, vEntMins);
	VectorCopy(ent->maxs, vEntMaxs);
#endif
#else
	VectorSet(vEntMins, -15.0f, -15.0f, DEFAULT_MINS_2);
	VectorSet(vEntMaxs, 15.0f, 15.0f, DEFAULT_MAXS_2);
	const int oldOwner = ent->r.ownerNum;
	ent->r.ownerNum = ENTITYNUM_NONE;
#endif
	G_VehicleTrace(&m_ExitTrace, ent->SHR_currentOrigin, vEntMins, vEntMaxs, vExitPos, ent->s.number, ent->clipmask);
#ifndef SP_GAME
	ent->r.ownerNum = oldOwner;
#endif

	if (m_ExitTrace.allsolid //in solid
		|| m_ExitTrace.startsolid)
	{
#ifdef SP_GAME
		return false;
	}
	// If the trace hit something, we can't go there!
	if (m_ExitTrace.fraction < 1.0f)
	{
		//not totally clear
#ifdef _JK2MP
		if ((parent->clipmask & ent->r.contents))//vehicle could actually get stuck on body
#else
		if (parent->clipmask & ent->contents) //vehicle could actually get stuck on body
#endif
		{
			//the trace hit the vehicle, don't let them get out, just in case
			return false;
#else
		return qfalse;
	}
	// If the trace hit something, we can't go there!
	if (m_ExitTrace.fraction < 1.0f)
	{
		//not totally clear
		if (parent->clipmask & ent->r.contents) //vehicle could actually get stuck on body
		{
			//the trace hit the vehicle, don't let them get out, just in case
			return qfalse;
#endif
		}
		//otherwise, use the trace.endpos
		VectorCopy(m_ExitTrace.endpos, vExitPos);
	}
#ifdef SP_GAME
	return true;
}

// Take the droid unit (R2/R5) off the vehicle; kill it too if asked (vehicle died, killRiderOnDeath).
static void G_EjectDroidUnit(Vehicle_t* p_veh, qboolean kill)
{
	gentity_t* droidEnt = p_veh->m_pDroidUnit;
	if (!droidEnt)
	{
		return;
	}
	p_veh->m_pDroidUnit = nullptr;

	droidEnt->s.m_iVehicleNum = 0; // 0 = not in a vehicle (ENTITYNUM_NONE made "!= 0" checks look up entity 1023)
	droidEnt->owner = nullptr;
	droidEnt->flags &= ~FL_UNDYING;
	if (droidEnt->client)
	{
		droidEnt->client->ps.m_iVehicleNum = 0;
	}
	if (kill && droidEnt->inuse && droidEnt->health > 0)
	{//Kill them, too
		G_Damage(droidEnt, nullptr, nullptr, nullptr, droidEnt->currentOrigin, 10000, 0, MOD_SUICIDE);
	}
}

// Eject the pilot from the vehicle.
static bool Eject(Vehicle_t* p_veh, bgEntity_t* pEnt, const qboolean forceEject)
{
#else
	return qtrue;
}

static void G_EjectDroidUnit(Vehicle_t* p_veh, const qboolean kill)
{
	if (!p_veh->m_pDroidUnit)
	{
		return;
	}
	p_veh->m_pDroidUnit->s.m_iVehicleNum = 0; // 0 = not in a vehicle (ENTITYNUM_NONE made "!= 0" checks look up entity 1023)
	p_veh->m_pDroidUnit->s.owner = ENTITYNUM_NONE;
	//	p_veh->m_pDroidUnit->s.otherentityNum2 = ENTITYNUM_NONE;
#ifdef _GAME
	{
		gentity_t* droidEnt = (gentity_t*)p_veh->m_pDroidUnit;
		droidEnt->flags &= ~FL_UNDYING;
		droidEnt->r.ownerNum = ENTITYNUM_NONE;
		if (droidEnt->client)
		{
			droidEnt->client->ps.m_iVehicleNum = 0;
		}
		if (kill)
		{
			//Kill them, too
			//FIXME: proper origin, MOD and attacker (for credit/death message)?  Get from vehicle?
			G_MuteSound(droidEnt->s.number, CHAN_VOICE);
			G_Damage(droidEnt, NULL, NULL, NULL, droidEnt->s.origin, 10000, 0, MOD_SUICIDE);
			//FIXME: proper MOD?  Get from vehicle?
		}
	}
#endif
	p_veh->m_pDroidUnit = NULL;
}

// Eject the pilot from the vehicle.
static qboolean Eject(Vehicle_t* p_veh, bgEntity_t* pEnt, const qboolean forceEject)
{
#endif
	gentity_t* parent = NULL;
	vec3_t vExitPos = { 0 };
#ifdef SP_GAME
#ifndef _JK2MP
	vec3_t vPlayerDir = {};
#endif
	auto ent = pEnt;
	int firstEjectDir = 0;

#ifdef _JK2MP
	qboolean	taintedRider = qfalse;
	qboolean	deadRider = qfalse;

	if (pEnt == p_veh->m_pDroidUnit)
	{
		G_EjectDroidUnit(p_veh, qfalse);
		return true;
	}

	if (ent)
	{
		if (!ent->inuse || !ent->client || ent->client->pers.connected != CON_CONNECTED)
		{
			taintedRider = qtrue;
			parent = (gentity_t*)p_veh->m_pParentEntity;
			goto getItOutOfMe;
		}
		else if (ent->health < 1)
		{
			deadRider = qtrue;
		}
	}
#endif

	// Validate.
	if (!ent)
	{
		return false;
	}
#ifndef _JK2MP
	if (ent == p_veh->m_pDroidUnit)
	{
		// the droid unit leaves through its own path (MP checks this at the top of Eject too)
		G_EjectDroidUnit(p_veh, qfalse);
		return true;
	}
#endif
#else
	gentity_t* ent = (gentity_t*)pEnt;

	qboolean taintedRider = qfalse;
	qboolean deadRider = qfalse;

	if (pEnt && pEnt == p_veh->m_pDroidUnit) // both NULL (no droid, no rider) crashed in G_EjectDroidUnit
	{
		G_EjectDroidUnit(p_veh, qfalse);
		return qtrue;
	}

	if (ent)
	{
		if (G_VehRiderGone(ent))
		{
			taintedRider = qtrue;
			parent = (gentity_t*)p_veh->m_pParentEntity;
			goto getItOutOfMe;
		}
		if (ent->health < 1)
		{
			deadRider = qtrue;
		}
	}

	// Validate.
	if (!ent)
	{
		return qfalse;
	}
#endif
	if (!forceEject)
	{
		if (!(p_veh->m_iBoarding == 0 || p_veh->m_iBoarding == -999 || p_veh->m_iBoarding < -3 && p_veh->m_iBoarding >= -9))
		{
#ifdef SP_GAME
#ifdef _JK2MP //I don't care, if he's dead get him off even if he died while boarding
			deadRider = qtrue;
			p_veh->m_iBoarding = 0;
			p_veh->m_bWasBoarding = false;
#else
			return false;
#endif
		}
	}

	parent = p_veh->m_pParentEntity;
#else
			deadRider = qtrue;
			p_veh->m_iBoarding = 0;
			p_veh->m_bWasBoarding = qfalse;
		}
	}

	parent = (gentity_t*)p_veh->m_pParentEntity;
#endif

	//Try ejecting in every direction
	if (p_veh->m_EjectDir < VEH_EJECT_LEFT)
	{
		p_veh->m_EjectDir = VEH_EJECT_LEFT;
	}
	else if (p_veh->m_EjectDir > VEH_EJECT_BOTTOM)
	{
		p_veh->m_EjectDir = VEH_EJECT_BOTTOM;
	}
#ifdef SP_GAME
	firstEjectDir = p_veh->m_EjectDir;
#else
	const int firstEjectDir = p_veh->m_EjectDir;
#endif
	while (!VEH_TryEject(p_veh, parent, ent, p_veh->m_EjectDir, vExitPos))
	{
		p_veh->m_EjectDir++;
		if (p_veh->m_EjectDir > VEH_EJECT_BOTTOM)
		{
			p_veh->m_EjectDir = VEH_EJECT_LEFT;
		}
		if (p_veh->m_EjectDir == firstEjectDir)
		{
			//they all failed
#ifdef SP_GAME
#ifdef _JK2MP
			if (!deadRider)
			{ //if he's dead.. just shove him in solid, who cares.
				return false;
			}
#endif
#else
			if (!deadRider)
			{
				//if he's dead.. just shove him in solid, who cares.
				return qfalse;
			}
#endif
			if (forceEject)
			{
				//we want to always get out, just eject him here
				VectorCopy(ent->SHR_currentOrigin, vExitPos);
				break;
			}
			//can't eject
#ifdef SP_GAME
			return false;
		}
	}
	if (p_veh->m_pVehicleInfo->soundOff)
	{
		G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundOff);
	}

	// Move them to the exit position.
	G_SetOrigin(ent, vExitPos);
#ifdef _JK2MP
	VectorCopy(ent->currentOrigin, ent->client->ps.origin);
	trap_LinkEntity(ent);
#else
	gi.linkentity(ent);
#endif

	// If it's the player, stop overrides.
	if (ent->s.number < MAX_CLIENTS)
	{
#ifndef _JK2MP
		cg.overrides.active = 0;
#else

#endif
	}

#ifdef _JK2MP //in MP if someone disconnects on us, we still have to clear our owner
	getItOutOfMe :
#endif

	// If he's the pilot...
	if (p_veh->m_pPilot == ent)
	{
#ifdef _JK2MP
		int j = 0;
#endif

		p_veh->m_pPilot = nullptr;
#ifdef _JK2MP
		parent->r.ownerNum = ENTITYNUM_NONE;
		parent->s.owner = parent->r.ownerNum; //for prediction

		//keep these current angles
		//SetClientViewAngle( parent, p_veh->m_vOrientation );
		memset(&parent->client->pers.cmd, 0, sizeof(usercmd_t));
#else
		parent->owner = nullptr;

		//keep these current angles
		//SetClientViewAngle( parent, p_veh->m_vOrientation );
		memset(&parent->client->usercmd, 0, sizeof(usercmd_t));
#endif
#else
			return qfalse;
		}
	}

	// Move them to the exit position.
	G_SetOrigin(ent, vExitPos);
	VectorCopy(ent->r.currentOrigin, ent->client->ps.origin);
	trap->LinkEntity((sharedEntity_t*)ent);

	// If it's the player, stop overrides.
	if (ent->s.number < MAX_CLIENTS)
	{
	}

getItOutOfMe:

	// If he's the pilot...
	if ((gentity_t*)p_veh->m_pPilot == ent)
	{
		int j = 0;

		p_veh->m_pPilot = NULL;
		parent->r.ownerNum = ENTITYNUM_NONE;
		parent->s.owner = parent->r.ownerNum; //for prediction

		//keep these current angles
		//SetClientViewAngle( parent, p_veh->m_vOrientation );
		memset(&parent->client->pers.cmd, 0, sizeof(usercmd_t));
#endif
		memset(&p_veh->m_ucmd, 0, sizeof(usercmd_t));

#ifdef SP_GAME
#ifdef _JK2MP //if there are some passengers, promote the first passenger to pilot
		while (j < p_veh->m_iNumPassengers)
		{
			if (p_veh->m_ppPassengers[j])
			{
				int k = 1;
				p_veh->m_pVehicleInfo->SetPilot(p_veh, p_veh->m_ppPassengers[j]);
				parent->r.ownerNum = p_veh->m_ppPassengers[j]->s.number;
				parent->s.owner = parent->r.ownerNum; //for prediction
				parent->client->ps.m_iVehicleNum = p_veh->m_ppPassengers[j]->s.number + 1;

				//rearrange the passenger slots now..
#ifdef QAGAME
				//Server just needs to tell client he's not a passenger anymore
				if (((gentity_t*)p_veh->m_ppPassengers[j])->client)
				{
					((gentity_t*)p_veh->m_ppPassengers[j])->client->ps.generic1 = 0;
				}
#endif
				p_veh->m_ppPassengers[j] = nullptr;
				while (k < p_veh->m_iNumPassengers)
				{
					if (!p_veh->m_ppPassengers[k - 1])
					{ //move down
						p_veh->m_ppPassengers[k - 1] = p_veh->m_ppPassengers[k];
						p_veh->m_ppPassengers[k] = nullptr;
#ifdef QAGAME
						//Server just needs to tell client which passenger he is
						if (((gentity_t*)p_veh->m_ppPassengers[k - 1])->client)
						{
							((gentity_t*)p_veh->m_ppPassengers[k - 1])->client->ps.generic1 = k;
						}
#endif
					}
					k++;
				}
				p_veh->m_iNumPassengers--;

				break;
			}
			j++;
		}
#endif
	}
	else if (ent == p_veh->m_pOldPilot)
	{
		p_veh->m_pOldPilot = nullptr;
	}

#ifdef _JK2MP //I hate adding these!
	if (!taintedRider)
	{
#endif
		if (p_veh->m_pVehicleInfo->hideRider)
		{
			p_veh->m_pVehicleInfo->UnGhost(p_veh, ent);
		}
#ifdef _JK2MP
	}
#endif

	// If the vehicle now has no pilot...
	if (p_veh->m_pPilot == nullptr)
	{
#ifdef _JK2MP
		parent->client->ps.loopSound = parent->s.loopSound = 0;
#else
		parent->s.loopSound = 0;
#endif
		// Completely empty vehicle...?
#ifdef _JK2MP
		parent->client->ps.m_iVehicleNum = 0;
#else
		parent->s.m_iVehicleNum = 0;
		if (parent->client)
		{
			parent->client->ps.m_iVehicleNum = 0;
		}
#endif
	}

#ifdef _JK2MP
	if (taintedRider)
	{ //you can go now
		p_veh->m_iBoarding = level.time + 1000;
		return true;
	}
#endif

	// Client not in a vehicle.
#ifdef _JK2MP
	ent->client->ps.m_iVehicleNum = 0;
	ent->r.ownerNum = ENTITYNUM_NONE;
	ent->s.owner = ent->r.ownerNum; //for prediction

	ent->client->ps.viewangles[PITCH] = 0.0f;
	ent->client->ps.viewangles[ROLL] = 0.0f;
	ent->client->ps.viewangles[YAW] = p_veh->m_vOrientation[YAW];
	SetClientViewAngle(ent, ent->client->ps.viewangles);

	if (ent->client->solidHack)
	{
		ent->client->solidHack = 0;
		ent->r.contents = CONTENTS_BODY;
	}
#else
	ent->owner = nullptr;
	if (ent->client)
	{
		ent->client->ps.m_iVehicleNum = 0;
	}
#endif
	ent->s.m_iVehicleNum = 0;

	// Jump out.
	/*	if ( ent->client->ps.velocity[2] < JUMP_VELOCITY )
		{
			ent->client->ps.velocity[2] = JUMP_VELOCITY;
		}
		else
		{
			ent->client->ps.velocity[2] += JUMP_VELOCITY;
		}*/

		// Make sure entity is facing the direction it got off at.
#ifndef _JK2MP
	VectorCopy(p_veh->m_vOrientation, vPlayerDir);
	vPlayerDir[ROLL] = 0;
	SetClientViewAngle(ent, vPlayerDir);
#endif

	//if was using vehicle weapon, remove it and switch to normal weapon when hop out...
	if (ent->client && ent->client->ps.weapon == WP_NONE)
	{
		//FIXME: check against this vehicle's gun from the g_vehicleInfo table
		//remove the vehicle's weapon from me
		//ent->client->ps.stats[STAT_WEAPONS] &= ~( 1 << WP_EMPLACED_GUN );
		//ent->client->ps.ammo[weaponData[WP_EMPLACED_GUN].ammoIndex] = 0;//maybe store this ammo on the vehicle before clearing it?
		//switch back to a normal weapon we're carrying

		//FIXME: store the weapon we were using when we got on and restore that when hop off
		/*		if ( (ent->client->ps.stats[STAT_WEAPONS]&(1<<WP_SABER)) )
				{
					CG_ChangeWeapon( WP_SABER );
				}
				else
				{//go through all weapons and switch to highest held
					for ( int checkWp = WP_NUM_WEAPONS-1; checkWp > WP_NONE; checkWp-- )
					{
						if ( (ent->client->ps.stats[STAT_WEAPONS]&(1<<checkWp)) )
						{
							CG_ChangeWeapon( checkWp );
						}
					}
					if ( checkWp == WP_NONE )
					{
						CG_ChangeWeapon( WP_NONE );
					}
				}*/
	}
	else
	{
		//FIXME: if they have their saber out:
		//if dualSabers, add the second saber into the left hand
		//saber[0] has more than one blade, turn them all on
		//NOTE: this is because you're only allowed to use your first saber's first blade on a vehicle
	}

	/*	if ( !ent->s.number && ent->client->ps.weapon != WP_SABER
			&& cg_gunAutoFirst.value )
		{
			gi.cvar_set( "cg_thirdperson", "0" );
		}*/
#ifdef _JK2MP
	BG_SetLegsAnimTimer(&ent->client->ps, 0);
	BG_SetTorsoAnimTimer(&ent->client->ps, 0);
#else
	if (ent->client)
	{
		PM_SetLegsAnimTimer(ent, &ent->client->ps.legsAnimTimer, 0);
		PM_SetTorsoAnimTimer(ent, &ent->client->ps.torsoAnimTimer, 0);
	}
#endif

	// Set how long until this vehicle can be boarded again.
	p_veh->m_iBoarding = level.time + 1000;

	return true;
}

// Eject all the inhabitants of this vehicle.
bool EjectAll(Vehicle_t* p_veh)
{
#else
		while (j < p_veh->m_pVehicleInfo->maxPassengers && j < VEH_MAX_PASSENGERS) // seats can be sparse: scan them all
		{
			if (p_veh->m_ppPassengers[j])
			{
				int k = 1;
				p_veh->m_pVehicleInfo->SetPilot(p_veh, p_veh->m_ppPassengers[j]);
				parent->r.ownerNum = p_veh->m_ppPassengers[j]->s.number;
				parent->s.owner = parent->r.ownerNum; //for prediction
				parent->client->ps.m_iVehicleNum = p_veh->m_ppPassengers[j]->s.number + 1;

				//rearrange the passenger slots now..
#ifdef _GAME
				//Server just needs to tell client he's not a passenger anymore
				if (((gentity_t*)p_veh->m_ppPassengers[j])->client)
				{
					((gentity_t*)p_veh->m_ppPassengers[j])->client->ps.generic1 = 0;
				}
#endif
				p_veh->m_ppPassengers[j] = NULL;
				while (k < p_veh->m_pVehicleInfo->maxPassengers && k < VEH_MAX_PASSENGERS)
				{
					if (!p_veh->m_ppPassengers[k - 1])
					{
						//move down
						p_veh->m_ppPassengers[k - 1] = p_veh->m_ppPassengers[k];
						p_veh->m_ppPassengers[k] = NULL;
#ifdef _GAME
						//Server just needs to tell client which passenger he is
						if (p_veh->m_ppPassengers[k - 1] && ((gentity_t*)p_veh->m_ppPassengers[k - 1])->client)
						{
							((gentity_t*)p_veh->m_ppPassengers[k - 1])->client->ps.generic1 = k;
						}
#endif
					}
					k++;
				}
				p_veh->m_iNumPassengers--;

				break;
			}
			j++;
		}
	}
	else if (ent == (gentity_t*)p_veh->m_pOldPilot)
	{
		p_veh->m_pOldPilot = 0;
	}
	else
	{
		int i = 0;
		// Look for this guy in the passenger list.
		for (i = 0; i < p_veh->m_pVehicleInfo->maxPassengers; i++)
		{
			// If we found him...
			if ((gentity_t*)p_veh->m_ppPassengers[i] == ent)
			{
#ifdef _GAME
				//Server just needs to tell client he's not a passenger anymore
				if (((gentity_t*)p_veh->m_ppPassengers[i])->client)
				{
					((gentity_t*)p_veh->m_ppPassengers[i])->client->ps.generic1 = 0;
				}
#endif
				p_veh->m_ppPassengers[i] = NULL;
				p_veh->m_iNumPassengers--;
				break;
			}
		}

		// Didn't find him, can't eject because they aren't in the vehicle (hopefully)!
		if (i == p_veh->m_pVehicleInfo->maxPassengers)
		{
			return qfalse;
		}
	}

	//if (!taintedRider)
	{
		if (p_veh->m_pVehicleInfo->hideRider)
		{
			p_veh->m_pVehicleInfo->UnGhost(p_veh, (bgEntity_t*)ent);
		}
	}

	// If the vehicle now has no pilot...
	if (p_veh->m_pPilot == NULL)
	{
		parent->client->ps.loopSound = parent->s.loopSound = 0;
		// Completely empty vehicle...?
		if (p_veh->m_iNumPassengers == 0)
		{
			parent->client->ps.m_iVehicleNum = 0;
		}
	}

	if (taintedRider)
	{
		//you can go now
		p_veh->m_iBoarding = level.time + 1000;
		return qtrue;
	}

	// Client not in a vehicle.
	ent->client->ps.m_iVehicleNum = 0;
	ent->r.ownerNum = ENTITYNUM_NONE;
	ent->s.owner = ent->r.ownerNum; //for prediction

	ent->client->ps.viewangles[PITCH] = 0.0f;
	ent->client->ps.viewangles[ROLL] = 0.0f;
	ent->client->ps.viewangles[YAW] = p_veh->m_vOrientation[YAW];
	SetClientViewAngle(ent, ent->client->ps.viewangles);

	if (ent->client->solidHack)
	{
		ent->client->solidHack = 0;
		ent->r.contents = CONTENTS_BODY;
	}
	ent->s.m_iVehicleNum = 0;

	//if was using vehicle weapon, remove it and switch to normal weapon when hop out...
	if (ent->client->ps.weapon == WP_NONE)
	{
		//FIXME: check against this vehicle's gun from the g_vehicleInfo table
	}
	else
	{
		//FIXME: if they have their saber out:
	}
	BG_SetLegsAnimTimer(&ent->client->ps, 0);
	BG_SetTorsoAnimTimer(&ent->client->ps, 0);

	// Set how long until this vehicle can be boarded again.
	p_veh->m_iBoarding = level.time + 1000;

	return qtrue;
}

// Eject all the inhabitants of this vehicle.
qboolean EjectAll(Vehicle_t* p_veh)
{
#endif
	// TODO: Setup a default escape for ever vehicle type.

	p_veh->m_EjectDir = VEH_EJECT_TOP;
	// Make sure no other boarding calls exist. We MUST exit.
	p_veh->m_iBoarding = 0;
#ifdef SP_GAME
	p_veh->m_bWasBoarding = false;

	// Throw them off.
	if (p_veh->m_pPilot)
	{
		// killRiderOnDeath (.veh): these blocks were "#ifdef QAGAME", which this file never defines in SP,
		// so SP ignored the setting. No attacker (as MP), so the player doesn't get the kill credit.
		gentity_t* pilot = p_veh->m_pPilot;
#else
	p_veh->m_bWasBoarding = qfalse;

	// Throw them off.
	if (p_veh->m_pPilot)
	{
#ifdef _GAME
		gentity_t* pilot = (gentity_t*)p_veh->m_pPilot;
#endif
#endif
		p_veh->m_pVehicleInfo->Eject(p_veh, p_veh->m_pPilot, qtrue);
#ifdef SP_GAME
		if (p_veh->m_pVehicleInfo->killRiderOnDeath && pilot)
		{//Kill them, too
			G_Damage(pilot, nullptr, nullptr, nullptr, pilot->s.origin, 10000, 0, MOD_SUICIDE);
		}
	}
	if (p_veh->m_pOldPilot)
	{
		gentity_t* pilot = p_veh->m_pOldPilot;
#else
#ifdef _GAME
		if (p_veh->m_pVehicleInfo->killRiderOnDeath && pilot)
		{
			//Kill them, too
			//FIXME: proper origin, MOD and attacker (for credit/death message)?  Get from vehicle?
			G_MuteSound(pilot->s.number, CHAN_VOICE);
			G_Damage(pilot, NULL, NULL, NULL, pilot->s.origin, 10000, 0, MOD_SUICIDE);
		}
#endif
	}
	if (p_veh->m_pOldPilot)
	{
#ifdef _GAME
		gentity_t* pilot = (gentity_t*)p_veh->m_pOldPilot;
#endif
#endif
		p_veh->m_pVehicleInfo->Eject(p_veh, p_veh->m_pOldPilot, qtrue);
#ifdef SP_GAME
		if (p_veh->m_pVehicleInfo->killRiderOnDeath && pilot)
		{//Kill them, too
			G_Damage(pilot, nullptr, nullptr, nullptr, pilot->s.origin, 10000, 0, MOD_SUICIDE);
		}
#else
#ifdef _GAME
		if (p_veh->m_pVehicleInfo->killRiderOnDeath && pilot)
		{
			//Kill them, too
			//FIXME: proper origin, MOD and attacker (for credit/death message)?  Get from vehicle?
			G_MuteSound(pilot->s.number, CHAN_VOICE);
			G_Damage(pilot, NULL, NULL, NULL, pilot->s.origin, 10000, 0, MOD_SUICIDE);
		}
#endif
	}
	if (p_veh->m_iNumPassengers)
	{
		for (int i = 0; i < p_veh->m_pVehicleInfo->maxPassengers; i++)
		{
			if (p_veh->m_ppPassengers[i])
			{
#ifdef _GAME
				gentity_t* rider = (gentity_t*)p_veh->m_ppPassengers[i];
#endif
				p_veh->m_pVehicleInfo->Eject(p_veh, p_veh->m_ppPassengers[i], qtrue);
#ifdef _GAME
				if (p_veh->m_pVehicleInfo->killRiderOnDeath && rider)
				{
					//Kill them, too
					//FIXME: proper origin, MOD and attacker (for credit/death message)?  Get from vehicle?
					G_MuteSound(rider->s.number, CHAN_VOICE);
					G_Damage(rider, NULL, NULL, NULL, rider->s.origin, 10000, 0, MOD_SUICIDE);
					//FIXME: proper MOD?  Get from vehicle?
				}
#endif
			}
		}
		p_veh->m_iNumPassengers = 0;
#endif
	}

	if (p_veh->m_pDroidUnit)
	{
		G_EjectDroidUnit(p_veh, p_veh->m_pVehicleInfo->killRiderOnDeath);
	}

#ifdef SP_GAME
	return true;
#else
	return qtrue;
#endif
}

// Start a delay until the vehicle explodes.
static void StartDeathDelay(Vehicle_t* p_veh, const int iDelayTimeOverride)
{
#ifdef SP_GAME
	auto parent = p_veh->m_pParentEntity;
#else
	gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
#endif

	if (iDelayTimeOverride)
	{
		p_veh->m_iDieTime = level.time + iDelayTimeOverride;
	}
	else
	{
		p_veh->m_iDieTime = level.time + p_veh->m_pVehicleInfo->explosionDelay;
	}

#ifdef SP_GAME
#ifdef _JK2MP
	if (p_veh->m_pVehicleInfo->flammable)
	{
		parent->client->ps.loopSound = parent->s.loopSound = G_SoundIndex("sound/vehicles/common/fire_lp.wav");
	}
#else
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
#else
	if (p_veh->m_pVehicleInfo->flammable)
	{
		parent->client->ps.loopSound = parent->s.loopSound = G_SoundIndex("sound/vehicles/common/fire_lp.wav");
	}
#endif
}

// Decide whether to explode the vehicle or not.
static void DeathUpdate(Vehicle_t* p_veh)
{
#ifdef SP_GAME
	auto parent = p_veh->m_pParentEntity;
#else
	gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
#endif

	if (level.time >= p_veh->m_iDieTime)
	{
		// If the vehicle is not empty.
		if (p_veh->m_pVehicleInfo->Inhabited(p_veh))
		{
#ifdef SP_GAME
#ifndef _JK2MP
			if (p_veh->m_pPilot)
			{
				p_veh->m_pPilot->client->noRagTime = -1; // no ragdoll for you
			}
#endif

			p_veh->m_pVehicleInfo->EjectAll(p_veh);
#ifdef _JK2MP
			if (p_veh->m_pVehicleInfo->Inhabited(p_veh))
			{ //if we've still got people in us, just kill the bastards
				if (p_veh->m_pPilot)
				{
					//FIXME: does this give proper credit to the enemy who shot you down?
					G_Damage((gentity_t*)p_veh->m_pPilot, (gentity_t*)p_veh->m_pParentEntity, (gentity_t*)p_veh->m_pParentEntity,
						nullptr, p_veh->m_pParentEntity->playerState->origin, 999, DAMAGE_NO_PROTECTION, MOD_EXPLOSIVE);
				}
				if (p_veh->m_iNumPassengers)
				{
					int i;

					for (i = 0; i < p_veh->m_pVehicleInfo->maxPassengers; i++)
					{
						if (p_veh->m_ppPassengers[i])
						{
							//FIXME: does this give proper credit to the enemy who shot you down?
							G_Damage((gentity_t*)p_veh->m_ppPassengers[i], (gentity_t*)p_veh->m_pParentEntity, (gentity_t*)p_veh->m_pParentEntity,
								nullptr, p_veh->m_pParentEntity->playerState->origin, 999, DAMAGE_NO_PROTECTION, MOD_EXPLOSIVE);
						}
					}
				}
			}
#endif
#else
			p_veh->m_pVehicleInfo->EjectAll(p_veh);
			if (p_veh->m_pVehicleInfo->Inhabited(p_veh))
			{
				//if we've still got people in us, just kill the bastards
				if (p_veh->m_pPilot)
				{
					//FIXME: does this give proper credit to the enemy who shot you down?
					G_Damage((gentity_t*)p_veh->m_pPilot, (gentity_t*)p_veh->m_pParentEntity,
						(gentity_t*)p_veh->m_pParentEntity,
						NULL, p_veh->m_pParentEntity->playerState->origin, 999, DAMAGE_NO_PROTECTION, MOD_SUICIDE);
				}
				if (p_veh->m_iNumPassengers)
				{
					for (int i = 0; i < p_veh->m_pVehicleInfo->maxPassengers; i++)
					{
						if (p_veh->m_ppPassengers[i])
						{
							//FIXME: does this give proper credit to the enemy who shot you down?
							G_Damage((gentity_t*)p_veh->m_ppPassengers[i], (gentity_t*)p_veh->m_pParentEntity,
								(gentity_t*)p_veh->m_pParentEntity,
								NULL, p_veh->m_pParentEntity->playerState->origin, 999, DAMAGE_NO_PROTECTION,
								MOD_SUICIDE);
						}
					}
				}
			}
#endif
		}

		if (!p_veh->m_pVehicleInfo->Inhabited(p_veh))
		{
			//explode now as long as we managed to kick everyone out
			vec3_t bottom = { 0 };
#ifdef SP_GAME
			trace_t trace;

#ifndef _JK2MP
			// The droid unit goes down with the ship (as MP); Inhabited() doesn't count it in SP,
			// so it was left pointing at the freed vehicle
			if (p_veh->m_pDroidUnit)
			{
				G_EjectDroidUnit(p_veh, qtrue);
			}

			// Kill All Client Side Looping Effects
			//--------------------------------------
			if (p_veh->m_pVehicleInfo->iExhaustFX)
			{
				for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
				{
					G_StopEffect(p_veh->m_pVehicleInfo->iExhaustFX, parent->playerModel, p_veh->m_iExhaustTag[i],
						parent->s.number);
					if (p_veh->m_pVehicleInfo->iTrailFX)
					{
						G_StopEffect(p_veh->m_pVehicleInfo->iTrailFX, parent->playerModel, p_veh->m_iExhaustTag[i],
							parent->s.number);
					}
				}
				p_veh->m_ulFlags &= ~(VEH_EXHAUSTON | VEH_ACCELERATORON);
			}
			if (p_veh->m_pVehicleInfo->iArmorLowFX)
			{
				G_StopEffect(p_veh->m_pVehicleInfo->iArmorLowFX, parent->playerModel, parent->crotchBolt,
					parent->s.number);
			}
			if (p_veh->m_pVehicleInfo->iArmorGoneFX)
			{
				G_StopEffect(p_veh->m_pVehicleInfo->iArmorGoneFX, parent->playerModel, parent->crotchBolt,
					parent->s.number);
			}
			//--------------------------------------
#endif
			if (p_veh->m_pVehicleInfo->iExplodeFX)
			{
				vec3_t fxAng = { 0.0f, -1.0f, 0.0f };
				G_PlayEffect(p_veh->m_pVehicleInfo->iExplodeFX, parent->currentOrigin, fxAng);
#else
			trace_t trace = { 0 };

			if (p_veh->m_pVehicleInfo->iExplodeFX)
			{
				vec3_t fxAng = { 0 };

				VectorSet(fxAng, -90.0f, 0.0f, 0.0f);
				G_PlayEffectID(p_veh->m_pVehicleInfo->iExplodeFX, parent->r.currentOrigin, fxAng);
#endif

				//trace down and place mark
				VectorCopy(parent->SHR_currentOrigin, bottom);
				bottom[2] -= 80;
				G_VehicleTrace(&trace, parent->SHR_currentOrigin, vec3_origin, vec3_origin, bottom, parent->s.number,
					CONTENTS_SOLID);
				if (trace.fraction < 1.0f)
				{
					VectorCopy(trace.endpos, bottom);
					bottom[2] += 2;
#ifdef SP_GAME
#ifdef _JK2MP
					VectorSet(fxAng, -90.0f, 0.0f, 0.0f);
					G_PlayEffectID(G_EffectIndex("ships/ship_explosion_mark"), trace.endpos, fxAng);
#else
					G_PlayEffect("ships/ship_explosion_mark", trace.endpos);
#endif
#else
					VectorSet(fxAng, -90.0f, 0.0f, 0.0f);
					G_PlayEffectID(G_EffectIndex("ships/ship_explosion_mark"), trace.endpos, fxAng);
#endif
				}
			}

			parent->takedamage = qfalse; //so we don't recursively damage ourselves
			if (p_veh->m_pVehicleInfo->explosionRadius > 0 && p_veh->m_pVehicleInfo->explosionDamage > 0)
			{
				vec3_t lMaxs = { 0 };
				vec3_t lMins = { 0 };
				VectorCopy(parent->SHR_mins, lMins);
				lMins[2] = -4; //to keep it off the ground a *little*
				VectorCopy(parent->SHR_maxs, lMaxs);
				VectorCopy(parent->SHR_currentOrigin, bottom);
				bottom[2] += parent->SHR_mins[2] - 32;
				G_VehicleTrace(&trace, parent->SHR_currentOrigin, lMins, lMaxs, bottom, parent->s.number, CONTENTS_SOLID);
#ifdef SP_GAME
#ifdef _JK2MP
				G_RadiusDamage(trace.endpos, nullptr, p_veh->m_pVehicleInfo->explosionDamage, p_veh->m_pVehicleInfo->explosionRadius, nullptr, nullptr, MOD_EXPLOSIVE);//FIXME: extern damage and radius or base on fuel
#else
				G_RadiusDamage(trace.endpos, player, p_veh->m_pVehicleInfo->explosionDamage,
					p_veh->m_pVehicleInfo->explosionRadius, nullptr, MOD_EXPLOSIVE);
				//FIXME: extern damage and radius or base on fuel
#endif
			}

#ifdef _JK2MP
			parent->think = G_FreeEntity;
#else
			parent->e_ThinkFunc = thinkF_G_FreeEntity;
#endif
#else
				g_radius_damage(trace.endpos, NULL, p_veh->m_pVehicleInfo->explosionDamage,
					p_veh->m_pVehicleInfo->explosionRadius, NULL, NULL, MOD_SUICIDE);
				//FIXME: extern damage and radius or base on fuel
			}

			parent->think = G_FreeEntity;
#endif
			parent->nextthink = level.time + FRAMETIME;
		}
	}
#ifdef SP_GAME
#ifndef _JK2MP
	else
	{
		//let everyone around me know I'm gonna blow!
		if (!Q_irand(0, 10))
		{
			//not so often...
			AddSoundEvent(parent, parent->currentOrigin, 512, AEL_DANGER);
			AddSightEvent(parent, parent->currentOrigin, 512, AEL_DANGER, 100);
		}
	}
#endif
#endif
}

// Register all the assets used by this vehicle.
static void RegisterAssets(Vehicle_t* p_veh)
{}

extern void ChangeWeapon(const gentity_t* ent, int new_weapon);

// Initialize the vehicle.
#ifdef SP_GAME
static bool Initialize(Vehicle_t* p_veh)
{
	auto parent = p_veh->m_pParentEntity;
	int i = 0;

	if (!parent || !parent->client)
		return false;
#else
static qboolean Initialize(Vehicle_t* p_veh)
{
	gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
	int i = 0;

	if (!parent || !parent->client)
		return qfalse;
#endif

	parent->client->ps.m_iVehicleNum = 0;
	parent->s.m_iVehicleNum = 0;
	{
		p_veh->m_iArmor = p_veh->m_pVehicleInfo->armor;
		parent->client->pers.maxHealth = parent->client->ps.stats[STAT_MAX_HEALTH] = parent->NPC->stats.health = parent
			->health = parent->client->ps.stats[STAT_HEALTH] = p_veh->m_iArmor;
		p_veh->m_iShields = p_veh->m_pVehicleInfo->shields;
#ifdef SP_GAME
#ifdef _JK2MP
		G_VehUpdateShields(parent);
#endif
#else
		G_VehUpdateShields(parent);
#endif
		parent->client->ps.stats[STAT_ARMOR] = p_veh->m_iShields;
	}
	parent->mass = p_veh->m_pVehicleInfo->mass;
	//initialize the ammo to max
	for (i = 0; i < MAX_VEHICLE_WEAPONS; i++)
	{
		parent->client->ps.ammo[i] = p_veh->weaponStatus[i].ammo = p_veh->m_pVehicleInfo->weapon[i].ammoMax;
	}
	for (i = 0; i < MAX_VEHICLE_TURRETS; i++)
	{
		p_veh->turretStatus[i].nextMuzzle = p_veh->m_pVehicleInfo->turret[i].iMuzzle[0] - 1; // first muzzle (was iMuzzle[i]: turret 2 started on its 2nd muzzle, -1 if unset)
		parent->client->ps.ammo[MAX_VEHICLE_WEAPONS + i] = p_veh->turretStatus[i].ammo = p_veh->m_pVehicleInfo->turret[i].
			iAmmoMax;
		if (p_veh->m_pVehicleInfo->turret[i].bAI)
		{
			//they're going to be finding enemies, init this to NONE
			p_veh->turretStatus[i].enemyEntNum = ENTITYNUM_NONE;
		}
	}
	//begin stopped...?
	parent->client->ps.speed = 0;

	VectorClear(p_veh->m_vOrientation);
	p_veh->m_vOrientation[YAW] = parent->s.angles[YAW];

#ifdef SP_GAME
#ifdef _JK2MP
	if (p_veh->m_pVehicleInfo->gravity &&
		p_veh->m_pVehicleInfo->gravity != g_gravity.value)
	{//not normal gravity
		if (parent->NPC)
		{
			parent->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
		}
		parent->client->ps.gravity = p_veh->m_pVehicleInfo->gravity;
	}
#else
	if (p_veh->m_pVehicleInfo->gravity &&
		p_veh->m_pVehicleInfo->gravity != g_gravity->value)
	{
		//not normal gravity
		parent->svFlags |= SVF_CUSTOM_GRAVITY;
		parent->client->ps.gravity = p_veh->m_pVehicleInfo->gravity;
	}
#endif
#else
	if (p_veh->m_pVehicleInfo->gravity &&
		p_veh->m_pVehicleInfo->gravity != g_gravity.value)
	{
		//not normal gravity
		if (parent->NPC)
		{
			parent->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
		}
		parent->client->ps.gravity = p_veh->m_pVehicleInfo->gravity;
	}

	if (p_veh->m_pVehicleInfo->maxPassengers > 0)
	{
		// Allocate an array of entity pointers.
		for (i = 0; i < p_veh->m_pVehicleInfo->maxPassengers; i++)
		{
			p_veh->m_ppPassengers[i] = NULL;
		}
	}

	p_veh->m_iNumPassengers = 0;
#endif

	/*
	if ( p_veh->m_iVehicleTypeID == VH_FIGHTER )
	{
		p_veh->m_ulFlags = VEH_GEARSOPEN;
	}
	else
	*/
	//why?! -rww
	{
		p_veh->m_ulFlags = 0;
	}
	p_veh->m_fTimeModifier = 1.0f;
	p_veh->m_iBoarding = 0;
#ifdef SP_GAME
	p_veh->m_bWasBoarding = false;
#else
	p_veh->m_bWasBoarding = qfalse;
#endif
	p_veh->m_pOldPilot = NULL;
	VectorClear(p_veh->m_vBoardingVelocity);
	p_veh->m_pPilot = NULL;
	memset(&p_veh->m_ucmd, 0, sizeof(usercmd_t));
	p_veh->m_iDieTime = 0;
	p_veh->m_EjectDir = VEH_EJECT_LEFT;

	//p_veh->m_iDriverTag = -1;
	//p_veh->m_iLeftExhaustTag = -1;
	//p_veh->m_iRightExhaustTag = -1;
	//p_veh->m_iGun1Tag = -1;
	//p_veh->m_iGun1Bone = -1;
	//p_veh->m_iLeftWingBone = -1;
	//p_veh->m_iRightWingBone = -1;
	memset(p_veh->m_iExhaustTag, -1, sizeof(int) * MAX_VEHICLE_EXHAUSTS);
	memset(p_veh->m_iMuzzleTag, -1, sizeof(int) * MAX_VEHICLE_MUZZLES);
#ifdef SP_GAME
	// FIXME! Use external values read from the vehicle data file!
#ifndef _JK2MP //blargh, fixme
	memset(p_veh->m_Muzzles, 0, sizeof(Muzzle) * MAX_VEHICLE_MUZZLES);
#endif
#endif
	// FIXME! Use external values read from the vehicle data file!
	p_veh->m_iDroidUnitTag = -1;

	//initialize to blaster, just since it's a basic weapon and there's no lightsaber crap...?
	parent->client->ps.weapon = WP_BLASTER;
	parent->client->ps.weaponstate = WEAPON_READY;
#ifdef SP_GAME
	parent->client->ps.stats[STAT_WEAPONS] |= 1 << WP_BLASTER;

	//Initialize to landed (wings closed, gears down) animation
	{
		int iFlags = SETANIM_FLAG_NORMAL;
		constexpr int i_blend = 300;

		NPC_SetAnim(p_veh->m_pParentEntity, SETANIM_BOTH, BOTH_VS_IDLE, iFlags, i_blend);
	}

	return true;
}

static bool update(Vehicle_t* p_veh, const usercmd_t* p_umcd)
{
	// Validate first (as MP does): parent->client->ps is used right below, the old check came much later
	if (!p_veh || !p_veh->m_pParentEntity || !p_veh->m_pParentEntity->client || !p_veh->m_pVehicleInfo)
	{
		return false;
	}

	auto parent = p_veh->m_pParentEntity;
#else
	BG_GiveWeapon(parent->client->ps.stats, WP_BLASTER);

	//Initialize to landed (wings closed, gears down) animation
	{
		const int iFlags = SETANIM_FLAG_NORMAL;

		p_veh->m_ulFlags |= VEH_GEARSOPEN;
		BG_SetAnim(p_veh->m_pParentEntity->playerState, bgAllAnims[p_veh->m_pParentEntity->localAnimIndex].anims,
			SETANIM_BOTH, BOTH_VS_IDLE, iFlags);
	}

	return qtrue;
}

// Like a think or move command, this updates various vehicle properties.
void G_VehicleDamageBoxSizing(const Vehicle_t* p_veh); //declared below
static qboolean Update(Vehicle_t* p_veh, const usercmd_t* p_umcd)
{
	// SAFETY: validate vehicle and parent entity (fixes C6011)
	if (!p_veh || !p_veh->m_pParentEntity)
	{
		Com_Printf(S_COLOR_RED "Update: NULL vehicle or parent entity\n");
		return qfalse;
	}

	gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;

	if (!parent->client || !parent->playerState)
	{
		Com_Printf(S_COLOR_RED "Update: parent->client or parent->playerState is NULL\n");
		return qfalse;
	}

	playerState_t* parent_ps = parent->playerState;

	gentity_t* pilotEnt = NULL;
#endif
	vec3_t v_veh_angles = { 0 };
	int i = 0;
	int prev_speed = 0;
	int next_speed = 0;
#ifdef SP_GAME
	int half_max_speed = 0;

	playerState_t* parent_ps = &p_veh->m_pParentEntity->client->ps;

	const int curTime = level.time;
#else
	int curTime = 0;
	int half_max_speed = 0;
	qboolean linkHeld = qfalse;

#ifdef _GAME
	curTime = level.time;
#elif _CGAME
	curTime = pm->cmd.serverTime;
#endif
#endif

	//increment the ammo for all rechargeable weapons
	for (i = 0; i < MAX_VEHICLE_WEAPONS; i++)
	{
		if (p_veh->m_pVehicleInfo->weapon[i].ID > VEH_WEAPON_BASE //have a weapon in this slot
			&& p_veh->m_pVehicleInfo->weapon[i].ammoRechargeMS //its ammo is rechargeable
			&& p_veh->weaponStatus[i].ammo < p_veh->m_pVehicleInfo->weapon[i].ammoMax //its ammo is below max
			&& p_umcd->serverTime - p_veh->weaponStatus[i].lastAmmoInc >= p_veh->m_pVehicleInfo->weapon[i].
			ammoRechargeMS)
			//enough time has passed
		{
			//add 1 to the ammo
			p_veh->weaponStatus[i].lastAmmoInc = p_umcd->serverTime;
			p_veh->weaponStatus[i].ammo++;
			//NOTE: in order to send the vehicle's ammo info to the client, we copy the ammo into the first 2 ammo slots on the vehicle NPC's client->ps.ammo array
			if (parent && parent->client)
			{
				parent->client->ps.ammo[i] = p_veh->weaponStatus[i].ammo;
			}
		}
	}
	for (i = 0; i < MAX_VEHICLE_TURRETS; i++)
	{
		if (p_veh->m_pVehicleInfo->turret[i].iWeapon > VEH_WEAPON_BASE //have a weapon in this slot
			&& p_veh->m_pVehicleInfo->turret[i].iAmmoRechargeMS //its ammo is rechargeable
			&& p_veh->turretStatus[i].ammo < p_veh->m_pVehicleInfo->turret[i].iAmmoMax //its ammo is below max
			&& p_umcd->serverTime - p_veh->turretStatus[i].lastAmmoInc >= p_veh->m_pVehicleInfo->turret[i].
			iAmmoRechargeMS)
			//enough time has passed
		{
			//add 1 to the ammo
			p_veh->turretStatus[i].lastAmmoInc = p_umcd->serverTime;
			p_veh->turretStatus[i].ammo++;
			//NOTE: in order to send the vehicle's ammo info to the client, we copy the ammo into the first 2 ammo slots on the vehicle NPC's client->ps.ammo array
			if (parent && parent->client)
			{
				parent->client->ps.ammo[MAX_VEHICLE_WEAPONS + i] = p_veh->turretStatus[i].ammo;
			}
		}
	}

	//increment shields for rechargeable shields
	if (p_veh->m_pVehicleInfo->shieldRechargeMS
		&& parent_ps->stats[STAT_ARMOR] > 0 //still have some shields left
		&& parent_ps->stats[STAT_ARMOR] < p_veh->m_pVehicleInfo->shields //its below max
		&& p_umcd->serverTime - p_veh->lastShieldInc >= p_veh->m_pVehicleInfo->shieldRechargeMS)
		//enough time has passed
	{
		parent_ps->stats[STAT_ARMOR]++;
		if (parent_ps->stats[STAT_ARMOR] > p_veh->m_pVehicleInfo->shields)
		{
			parent_ps->stats[STAT_ARMOR] = p_veh->m_pVehicleInfo->shields;
		}
		p_veh->m_iShields = parent_ps->stats[STAT_ARMOR];
#ifndef SP_GAME
		G_VehUpdateShields(parent);
#endif
		p_veh->lastShieldInc = p_umcd->serverTime; // was never set: shields regained +1 every frame
	}

#ifndef SP_GAME
	if (parent && parent->r.ownerNum != parent->s.owner)
	{
		parent->s.owner = parent->r.ownerNum;
	}

	//keep the PS value in sync. set it up here in case we return below at some point.
	if (p_veh->m_iBoarding)
	{
		parent->client->ps.vehBoarding = qtrue;
	}
	else
	{
		parent->client->ps.vehBoarding = qfalse;
	}
#endif

	// See whether this vehicle should be dieing or dead.
	if (p_veh->m_iDieTime != 0)
	{
		//NOTE!!!: This HAS to be consistent with cgame!!!
		// Keep track of the old orientation.
		VectorCopy(p_veh->m_vOrientation, p_veh->m_vPrevOrientation);

		// Process the orient commands.
		p_veh->m_pVehicleInfo->ProcessOrientCommands(p_veh);
		// Need to copy orientation to our entity's viewangles so that it renders at the proper angle and currentAngles is correct.
		SetClientViewAngle(parent, p_veh->m_vOrientation);
		if (p_veh->m_pPilot)
		{
#ifdef SP_GAME
			SetClientViewAngle(p_veh->m_pPilot, p_veh->m_vOrientation);
#else
			SetClientViewAngle((gentity_t*)p_veh->m_pPilot, p_veh->m_vOrientation);
#endif
		}

		// Process the move commands.
		p_veh->m_pVehicleInfo->ProcessMoveCommands(p_veh);

		// Setup the move direction.
		if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
		{
			AngleVectors(p_veh->m_vOrientation, parent->client->ps.moveDir, NULL, NULL);
		}
		else
		{
			VectorSet(v_veh_angles, 0, p_veh->m_vOrientation[YAW], 0);
			AngleVectors(v_veh_angles, parent->client->ps.moveDir, NULL, NULL);
		}
		p_veh->m_pVehicleInfo->DeathUpdate(p_veh);
#ifdef SP_GAME
		return false;
	}

	if (parent->spawnflags & 1)
	{
		//NOTE: in SP, this actually just checks LOS to the Player
		if (p_veh->m_iPilotTime < level.time)
		{
			//do another check?
			if (!player || G_ClearLineOfSight(p_veh->m_pParentEntity->currentOrigin, player->currentOrigin,
				p_veh->m_pParentEntity->s.number, MASK_OPAQUE))
			{
				p_veh->m_iPilotTime = level.time + p_veh->m_pParentEntity->endFrame;
			}
		}
		if (p_veh->m_iPilotTime && p_veh->m_iPilotTime < level.time)
		{
			G_Damage(parent, player, player, nullptr, parent->client->ps.origin, 99999, DAMAGE_NO_PROTECTION,
				MOD_SUICIDE);
#else
		return qfalse;
	}
	// Vehicle dead!
	if (parent->health <= 0)
	{
		// Instant kill.
		if (p_veh->m_pVehicleInfo->type == VH_FIGHTER &&
			p_veh->m_iLastImpactDmg > 500)
		{
			//explode instantly in inferno-y death
			p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, -1/* -1 causes instant death */);
		}
		else
		{
			p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, 0);
		}
		p_veh->m_pVehicleInfo->DeathUpdate(p_veh);
		return qfalse;
	}

#ifdef _GAME
	if (parent->spawnflags & 1)
	{
		if (p_veh->m_pPilot || !p_veh->m_bHasHadPilot)
		{
			if (p_veh->m_pPilot && !p_veh->m_bHasHadPilot)
			{
				p_veh->m_bHasHadPilot = qtrue;
				p_veh->m_iPilotLastIndex = p_veh->m_pPilot->s.number;
			}
			p_veh->m_iPilotTime = level.time + parent->damage;
		}
		else if (p_veh->m_iPilotTime)
		{
			//die
			const gentity_t* oldPilot = &g_entities[p_veh->m_iPilotLastIndex];

			if (G_VehRiderGone(oldPilot))
			{
				//no longer in the game?
				G_Damage(parent, parent, parent, NULL, parent->client->ps.origin, 99999, DAMAGE_NO_PROTECTION,
					MOD_SUICIDE);
			}
			else
			{
				vec3_t v = { 0 };
				VectorSubtract(parent->client->ps.origin, oldPilot->client->ps.origin, v);

				if (VectorLength(v) < parent->speed)
				{
					//they are still within the minimum distance to their vehicle
					p_veh->m_iPilotTime = level.time + parent->damage;
				}
				else if (p_veh->m_iPilotTime < level.time)
				{
					//dying time
					G_Damage(parent, parent, parent, NULL, parent->client->ps.origin, 99999, DAMAGE_NO_PROTECTION,
						MOD_SUICIDE);
				}
			}
		}
	}
#endif

	if (p_veh->m_iBoarding != 0)
	{
		pilotEnt = (gentity_t*)p_veh->m_pPilot;
		if (pilotEnt)
		{
			if (G_VehRiderGone(pilotEnt) || pilotEnt->health <= 0)
			{
				p_veh->m_pVehicleInfo->Eject(p_veh, p_veh->m_pPilot, qtrue);
				return qfalse;
			}
#endif
		}
	}

	// If we're not done mounting, can't do anything.
	if (p_veh->m_iBoarding != 0)
	{
		if (!p_veh->m_bWasBoarding)
		{
			VectorCopy(parent_ps->velocity, p_veh->m_vBoardingVelocity);
#ifdef SP_GAME
			p_veh->m_bWasBoarding = true;
#else
			p_veh->m_bWasBoarding = qtrue;
#endif
		}

		// See if we're done boarding.
		if (p_veh->m_iBoarding > -1 && p_veh->m_iBoarding <= level.time)
		{
#ifdef SP_GAME
			p_veh->m_bWasBoarding = false;
			p_veh->m_iBoarding = 0;
		}
		else
		{
			return false;
		}
	}

	parent = p_veh->m_pParentEntity;

	// Validate vehicle.
	if (!parent || !parent->client || parent->health <= 0)
		return false;

	// See if any of the riders are dead and if so kick em off.
	if (p_veh->m_pPilot)
	{
		const gentity_t* pilotEnt = p_veh->m_pPilot;
		if (pilotEnt->health <= 0)
		{
#else
			p_veh->m_bWasBoarding = qfalse;
			p_veh->m_iBoarding = 0;
		}
		else
		{
			goto maintainSelfDuringBoarding;
		}
	}

	parent = (gentity_t*)p_veh->m_pParentEntity;

	// Validate vehicle.
	if (!parent || !parent->client || parent->health <= 0)
		return qfalse;

	// See if any of the riders are dead and if so kick em off.
	if (p_veh->m_pPilot)
	{
		pilotEnt = (gentity_t*)p_veh->m_pPilot;

		if (G_VehRiderGone(pilotEnt) || pilotEnt->health <= 0)
		{
#endif
			p_veh->m_pVehicleInfo->Eject(p_veh, p_veh->m_pPilot, qtrue);
		}
	}
#ifdef SP_GAME
	// Copy over the commands for local storage.
	memcpy(&p_veh->m_ucmd, p_umcd, sizeof(usercmd_t));
	memcpy(&parent->client->pers.lastCommand, p_umcd, sizeof(usercmd_t));
#else
	// If we're not empty...
	if (p_veh->m_iNumPassengers > 0)
	{
		// See if any of these suckers are dead.
		for (i = 0; i < p_veh->m_pVehicleInfo->maxPassengers; i++)
		{
			const gentity_t* psngr = (gentity_t*)p_veh->m_ppPassengers[i];

			if (psngr && (G_VehRiderGone(psngr) || psngr->health <= 0))
			{
				// Eject removes the passenger and decrements m_iNumPassengers itself (it was counted down twice)
				p_veh->m_pVehicleInfo->Eject(p_veh, p_veh->m_ppPassengers[i], qtrue);
			}
		}
	}

	// Copy over the commands for local storage.
	memcpy(&parent->client->pers.cmd, &p_veh->m_ucmd, sizeof(usercmd_t));
	p_veh->m_ucmd.buttons &= ~BUTTON_TALK;
#endif

	//check for weapon linking/unlinking command
	for (i = 0; i < MAX_VEHICLE_WEAPONS; i++)
	{
		//HMM... can't get a seperate command for each weapon, so do them all...?
		if (p_veh->m_pVehicleInfo->weapon[i].linkable == 2)
		{
			//always linked
			//FIXME: just set this once, on Initialize...?
			if (!p_veh->weaponStatus[i].linked)
			{
				p_veh->weaponStatus[i].linked = qtrue;
			}
		}
#ifdef SP_GAME
	}
	p_veh->linkWeaponToggleHeld = qfalse;

#if defined(QAGAME) || !defined(_JK2MP) // SP too: QAGAME is never defined in this file, so an SP ship never used its turrets
	for (i = 0; i < MAX_VEHICLE_TURRETS; i++)
	{//HMM... can't get a separate command for each weapon, so do them all...?
		VEH_TurretThink(p_veh, parent, i);
	}
#endif
#else
		else if (p_veh->m_ucmd.buttons & BUTTON_USE_HOLDABLE)
		{
			//pilot pressed the "weapon link" toggle button
			if (!p_veh->linkWeaponToggleHeld) //so we don't hold it down and toggle it back and forth
			{
				//okay to toggle
				if (p_veh->m_pVehicleInfo->weapon[i].linkable == 1)
				{
					//link-toggleable
					p_veh->weaponStatus[i].linked = !p_veh->weaponStatus[i].linked;
				}
			}
			linkHeld = qtrue;
		}
	}
	if (linkHeld)
	{
		//so we don't hold it down and toggle it back and forth
		p_veh->linkWeaponToggleHeld = qtrue;
	}
	else
	{
		//so we don't hold it down and toggle it back and forth
		p_veh->linkWeaponToggleHeld = qfalse;
	}
	//now pass it over the network so cgame knows about it
	//NOTE: SP can just cheat and check directly
	parent_ps->vehWeaponsLinked = qfalse;
	for (i = 0; i < MAX_VEHICLE_WEAPONS; i++)
	{
		//HMM... can't get a seperate command for each weapon, so do them all...?
		if (p_veh->weaponStatus[i].linked)
		{
			parent_ps->vehWeaponsLinked = qtrue;
		}
	}

#ifdef _GAME
	for (i = 0; i < MAX_VEHICLE_TURRETS; i++)
	{
		//HMM... can't get a seperate command for each weapon, so do them all...?
		VEH_TurretThink(p_veh, parent, i);
	}
#endif

maintainSelfDuringBoarding:

	if (p_veh->m_pPilot && p_veh->m_pPilot->playerState && p_veh->m_iBoarding != 0)
	{
		VectorCopy(p_veh->m_vOrientation, p_veh->m_pPilot->playerState->viewangles);
		p_veh->m_ucmd.buttons = 0;
		p_veh->m_ucmd.forwardmove = 0;
		p_veh->m_ucmd.rightmove = 0;
		p_veh->m_ucmd.upmove = 0;
	}
#endif

	// Keep track of the old orientation.
	VectorCopy(p_veh->m_vOrientation, p_veh->m_vPrevOrientation);

	// Process the orient commands.
	p_veh->m_pVehicleInfo->ProcessOrientCommands(p_veh);
	// Need to copy orientation to our entity's viewangles so that it renders at the proper angle and currentAngles is correct.
	SetClientViewAngle(parent, p_veh->m_vOrientation);
	if (p_veh->m_pPilot)
	{
#ifdef SP_GAME
		if (BG_VehicleModern(p_veh) && p_veh->m_pVehicleInfo->type != VH_FIGHTER)
		{
			vec3_t pilotView;
			const float lookPitch = p_veh->m_pVehicleInfo->lookPitch;
			VectorCopy(p_veh->m_pPilot->client->ps.viewangles, pilotView);
			if (lookPitch > 0.0f)
			{
				pilotView[PITCH] = Com_Clamp(-lookPitch, lookPitch, pilotView[PITCH]);
			}
			pilotView[ROLL] = p_veh->m_vOrientation[ROLL];
			SetClientViewAngle(p_veh->m_pPilot, pilotView);
		}
		else if (!BG_UnrestrainedPitchRoll())
		{
			SetClientViewAngle(p_veh->m_pPilot, p_veh->m_vOrientation);
		}
	}
	G_WalkerHeadPitch(p_veh, parent);
#else
		if (!BG_UnrestrainedPitchRoll(p_veh->m_pPilot->playerState, p_veh))
		{
			vec3_t newVAngle = { 0 };
			newVAngle[PITCH] = p_veh->m_pPilot->playerState->viewangles[PITCH];
			newVAngle[YAW] = p_veh->m_pPilot->playerState->viewangles[YAW];
			newVAngle[ROLL] = p_veh->m_vOrientation[ROLL];
			SetClientViewAngle((gentity_t*)p_veh->m_pPilot, newVAngle);
		}
	}
#endif

	// Process the move commands.
	prev_speed = parent_ps->speed;
	p_veh->m_pVehicleInfo->ProcessMoveCommands(p_veh);
	next_speed = parent_ps->speed;
	half_max_speed = p_veh->m_pVehicleInfo->speedMax * 0.5f;

	// Shifting Sounds
	//=====================================================================
	if (p_veh->m_iTurboTime < curTime &&
		p_veh->m_iSoundDebounceTimer < curTime &&
		(next_speed > prev_speed && next_speed > half_max_speed && prev_speed < half_max_speed || next_speed >
			half_max_speed && !
			Q_irand(0, 1000)))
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
			p_veh->m_iSoundDebounceTimer = curTime + Q_irand(1000, 4000);
#ifdef SP_GAME
			// NOTE: Use this type so it's spatialized and updates play origin as bike moves - MCG
			G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, shiftSound);
#endif
			// TODO: MP Shift Sound Playback
		}
	}
	//=====================================================================

	// Setup the move direction.
	if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
	{
		AngleVectors(p_veh->m_vOrientation, parent->client->ps.moveDir, NULL, NULL);
	}
	else
	{
		VectorSet(v_veh_angles, 0, p_veh->m_vOrientation[YAW], 0);
		AngleVectors(v_veh_angles, parent->client->ps.moveDir, NULL, NULL);
	}

#ifdef SP_GAME
	if (p_veh->m_pPilot)
	{
		if (p_veh->m_pVehicleInfo->type == VH_WALKER)
		{
			parent->s.loopSound = G_SoundIndex("sound/vehicles/shuttle/loop.wav");
		}
	}

	return true;
}

// Update the properties of a Rider (that may reflect what happens to the vehicle).
static bool UpdateRider(Vehicle_t* p_veh, bgEntity_t* pRider, usercmd_t* pUmcd)
{
	if (p_veh->m_iBoarding != 0 && p_veh->m_iDieTime == 0)
		return true;

	auto parent = p_veh->m_pParentEntity;
	auto rider = pRider;
#ifdef _JK2MP
	//MG FIXME !! Single player needs update!
	if (rider && rider->client
		&& parent && parent->client)
	{//so they know who we're locking onto with our rockets, if anyone
		rider->client->ps.rocketLockIndex = parent->client->ps.rocketLockIndex;
		rider->client->ps.rocketLockTime = parent->client->ps.rocketLockTime;
		rider->client->ps.rocketTargetTime = parent->client->ps.rocketTargetTime;
	}
#endif
#else
	if (p_veh->m_pVehicleInfo->surfDestruction)
	{
		if (p_veh->m_iRemovedSurfaces)
		{
			G_VehicleDamageBoxSizing(p_veh);

			// 3 seconds max on death.
			const float dmg = (float)parent->client->ps.stats[STAT_MAX_HEALTH] * p_veh->m_fTimeModifier / 180.0f;
			//FIXME: aside from bypassing shields, maybe set m_iShields to 0, too... ?
			G_DamageFromKiller(parent, parent, parent, parent->client->ps.origin, dmg,
				DAMAGE_NO_SELF_PROTECTION | DAMAGE_NO_HIT_LOC | DAMAGE_NO_PROTECTION | DAMAGE_NO_ARMOR,
				MOD_SUICIDE);
		}

		//make sure playerstate value stays in sync
		parent->client->ps.vehSurfaces = p_veh->m_iRemovedSurfaces;
	}

	//keep the PS value in sync
	if (p_veh->m_iBoarding)
	{
		parent->client->ps.vehBoarding = qtrue;
	}
	else
	{
		parent->client->ps.vehBoarding = qfalse;
	}

	return qtrue;
}

// Update the properties of a Rider (that may reflect what happens to the vehicle).
static qboolean UpdateRider(Vehicle_t* p_veh, bgEntity_t* pRider, const usercmd_t* pUmcd)
{
	// SAFETY: rider must be valid (fixes C6011)
	gentity_t* rider = (gentity_t*)pRider;
	if (!rider || !rider->client)
	{
		Com_Printf(S_COLOR_RED "UpdateRider: rider or rider->client is NULL\n");
		return qfalse;
	}

	// SAFETY: parent must be valid
	const gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
	if (!parent || !parent->client)
	{
		Com_Printf(S_COLOR_RED "UpdateRider: parent or parent->client is NULL\n");
		return qfalse;
	}

	if (p_veh->m_iBoarding != 0 && p_veh->m_iDieTime == 0)
		return qtrue;

	// MG FIXME !! Single player needs update!
	// Rocket lock sync
	rider->client->ps.rocketLockIndex = parent->client->ps.rocketLockIndex;
	rider->client->ps.rocketLockTime = parent->client->ps.rocketLockTime;
	rider->client->ps.rocketTargetTime = parent->client->ps.rocketTargetTime;
#endif
	// Regular exit.
	if (pUmcd->buttons & BUTTON_USE && p_veh->m_pVehicleInfo->type != VH_SPEEDER)
	{
		if (p_veh->m_pVehicleInfo->type == VH_WALKER)
		{
			//just get the fuck out
			p_veh->m_EjectDir = VEH_EJECT_REAR;
#ifdef SP_GAME
			if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
				return false;
#else
			if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
				return qfalse;
#endif
		}
		else if (!(p_veh->m_ulFlags & VEH_FLYING))
		{
			// If going too fast, roll off.
			if (parent->client->ps.speed <= 600 && pUmcd->rightmove != 0)
			{
				if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
				{
					animNumber_t Anim = FACE_TALK0;
#ifdef SP_GAME
					constexpr int iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS, i_blend =
						300;
#else
					const int iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS;
					const int i_blend = 300;
#endif
					if (pUmcd->rightmove > 0)
					{
						Anim = BOTH_ROLL_R;
						p_veh->m_EjectDir = VEH_EJECT_RIGHT;
					}
					else
					{
						Anim = BOTH_ROLL_L;
						p_veh->m_EjectDir = VEH_EJECT_LEFT;
					}
					VectorScale(parent->client->ps.velocity, 0.25f, rider->client->ps.velocity);
#ifdef SP_GAME
#if 1
					Vehicle_SetAnim(rider, SETANIM_BOTH, Anim, iFlags, i_blend);
#else

#endif
#else
					Vehicle_SetAnim(rider, SETANIM_BOTH, Anim, iFlags, i_blend);
#endif
					//PM_SetAnim(pm,SETANIM_BOTH,anim,SETANIM_FLAG_OVERRIDE|SETANIM_FLAG_HOLD|SETANIM_FLAG_HOLDLESS);
					rider->client->ps.weaponTime = rider->client->ps.SHR_torsoAnimTimer - 200;
					//just to make sure it's cleared when roll is done
					G_AddEvent(rider, EV_ROLL, 0);
#ifdef SP_GAME
					return false;
				}
			}
			else
			{
				// FIXME: Check trace to see if we should start playing the animation.
				animNumber_t Anim = FACE_TALK0;
				constexpr int iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, i_blend = 500;
#else
					return qfalse;
				}
			}
			else
			{
				animNumber_t Anim = FACE_TALK0;
				const int iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;
				const int i_blend = 500;
#endif
				if (pUmcd->rightmove > 0)
				{
					Anim = BOTH_VS_DISMOUNT_R;
					p_veh->m_EjectDir = VEH_EJECT_RIGHT;
				}
				else
				{
					Anim = BOTH_VS_DISMOUNT_L;
					p_veh->m_EjectDir = VEH_EJECT_LEFT;
				}

				if (p_veh->m_iBoarding <= 1)
				{
#ifdef SP_GAME
					int iAnimLen = 0;
					// NOTE: I know I shouldn't reuse p_veh->m_iBoarding so many times for so many different
					// purposes, but it's not used anywhere else right here so why waste memory???

					iAnimLen = PM_AnimLength(pRider->client->clientInfo.animFileIndex, Anim);
					p_veh->m_iBoarding = level.time + iAnimLen;

					// Weird huh? Well I wanted to reuse flags and this should never be set in an
					// entity, so what the heck.
					rider->client->ps.eFlags |= EF_VEH_BOARDING;
#else
					const int iAnimLen = BG_AnimLength(rider->localAnimIndex, Anim);
					p_veh->m_iBoarding = level.time + iAnimLen;
					rider->flags |= FL_VEH_BOARDING;
#endif

					// Make sure they can't fire when leaving.
					rider->client->ps.weaponTime = iAnimLen;
				}

				VectorScale(parent->client->ps.velocity, 0.25f, rider->client->ps.velocity);

				Vehicle_SetAnim(rider, SETANIM_BOTH, Anim, iFlags, i_blend);
			}
		}
		// Flying, so just fall off.
		else
		{
			p_veh->m_EjectDir = VEH_EJECT_LEFT;
#ifdef SP_GAME
			if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
				return false;
		}
	}

	// Getting off animation complete (if we had one going)?
#ifdef _JK2MP
	if (p_veh->m_iBoarding < level.time && (rider->flags & FL_VEH_BOARDING))
	{
		rider->flags &= ~FL_VEH_BOARDING;
#else
	if (p_veh->m_iBoarding < level.time && rider->client->ps.eFlags & EF_VEH_BOARDING)
	{
		rider->client->ps.eFlags &= ~EF_VEH_BOARDING;
#endif
		// Eject this guy now.
		if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
		{
			return false;
		}
#else
			if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
				return qfalse;
		}
	}

	// Getting off animation complete?
	if (p_veh->m_iBoarding < level.time && (rider->flags & FL_VEH_BOARDING))
	{
		rider->flags &= ~FL_VEH_BOARDING;
		if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
			return qfalse;
#endif
	}

	// Jump off
	if (p_veh->m_pVehicleInfo->type != VH_FIGHTER
		&& p_veh->m_pVehicleInfo->type != VH_WALKER)
	{
		// Jump off.
		if (pUmcd->upmove > 0)
		{
#ifdef SP_GAME
			// NOT IN MULTI PLAYER!
			//===================================================================
#ifndef _JK2MP
			const float riderRightDot = G_CanJumpToEnemyVeh(p_veh, pUmcd);
			Vehicle_t* enemyVeh = riderRightDot != 0.0f && rider->enemy ? G_IsRidingVehicle(rider->enemy) : nullptr;
			if (enemyVeh && enemyVeh->m_pVehicleInfo) // check the target vehicle BEFORE ejecting from ours
			{
				// Eject Player From Current Vehicle
				//-----------------------------------
				p_veh->m_EjectDir = VEH_EJECT_TOP;
				p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qtrue);

				// Send Current Vehicle Spinning Out Of Control
				//----------------------------------------------
				p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, 10000);
				p_veh->m_ulFlags |= VEH_OUTOFCONTROL;
				VectorScale(p_veh->m_pParentEntity->client->ps.velocity, 1.0f, p_veh->m_pParentEntity->pos3);

				// Todo: Throw Old Vehicle Away From The New Vehicle Some
				//-------------------------------------------------------
				vec3_t toEnemy = {};
				VectorSubtract(p_veh->m_pParentEntity->currentOrigin, rider->enemy->currentOrigin, toEnemy);
				VectorNormalize(toEnemy);
				G_Throw(p_veh->m_pParentEntity, toEnemy, 50);

				// Start Boarding On Enemy's Vehicle
				//-----------------------------------
				enemyVeh->m_iBoarding = riderRightDot > 0 ? VEH_MOUNT_THROW_RIGHT : VEH_MOUNT_THROW_LEFT;
				enemyVeh->m_pVehicleInfo->Board(enemyVeh, rider);
			}

			// Don't Jump Off If Holding Strafe Key and Moving Fast
			else if (pUmcd->rightmove && parent->client->ps.speed >= 10)
			{
				return true;
			}
#endif
#endif
			//===================================================================

			if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
			{
				// Allow them to force jump off.
				VectorScale(parent->client->ps.velocity, 0.5f, rider->client->ps.velocity);
				rider->client->ps.velocity[2] += JUMP_VELOCITY;
#ifdef SP_GAME
#ifdef _JK2MP
				rider->client->ps.fd.forceJumpZStart = rider->client->ps.origin[2];

				if (!trap_ICARUS_TaskIDPending(rider, TID_CHAN_VOICE))
#else
				rider->client->ps.pm_flags |= PMF_JUMPING | PMF_JUMP_HELD;
				rider->client->ps.forceJumpZStart = rider->client->ps.origin[2];

				if (!Q3_TaskIDPending(rider, TID_CHAN_VOICE))
#endif
				{
					G_AddEvent(rider, EV_JUMP, 0);
				}
#if 1
				Vehicle_SetAnim(rider, SETANIM_BOTH, BOTH_JUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 300);
#else

#endif
				return false;
			}
		}

		// Roll off.
#ifdef _JK2MP
		if (pUmcd->upmove < 0)
		{
			animNumber_t Anim = BOTH_ROLL_B;
			p_veh->m_EjectDir = VEH_EJECT_REAR;
			if (pUmcd->rightmove > 0)
			{
				Anim = BOTH_ROLL_R;
				p_veh->m_EjectDir = VEH_EJECT_RIGHT;
			}
			else if (pUmcd->rightmove < 0)
			{
				Anim = BOTH_ROLL_L;
				p_veh->m_EjectDir = VEH_EJECT_LEFT;
			}
			else if (pUmcd->forwardmove < 0)
			{
				Anim = BOTH_ROLL_B;
				p_veh->m_EjectDir = VEH_EJECT_REAR;
			}
			else if (pUmcd->forwardmove > 0)
			{
				Anim = BOTH_ROLL_F;
				p_veh->m_EjectDir = VEH_EJECT_FRONT;
			}

			if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
			{
				if (!(p_veh->m_ulFlags & VEH_FLYING))
				{
					VectorScale(parent->client->ps.velocity, 0.25f, rider->client->ps.velocity);
#if 1
					Vehicle_SetAnim(rider, SETANIM_BOTH, Anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS, 300);
#else

#endif
					//PM_SetAnim(pm,SETANIM_BOTH,anim,SETANIM_FLAG_OVERRIDE|SETANIM_FLAG_HOLD|SETANIM_FLAG_HOLDLESS);
					rider->client->ps.weaponTime = rider->client->ps.torsoAnimTimer - 200;//just to make sure it's cleared when roll is done
					G_AddEvent(rider, EV_ROLL, 0);
				}
				return false;
			}
		}
#endif
	}

	return true;
	}

// Attachs all the riders of this vehicle to their appropriate tag (*driver, *pass1, *pass2, whatever...).
static void AttachRiders(Vehicle_t * p_veh)
{
	vec3_t model_angles = {};
	G_VehicleModelAngles(p_veh, model_angles);

	// If we have a pilot, attach him to the driver tag.
	if (p_veh->m_pPilot)
	{
		gentity_t* const parent = p_veh->m_pParentEntity;
		gentity_t* const pilot = p_veh->m_pPilot;
		mdxaBone_t boltMatrix = {};

		pilot->waypoint = parent->waypoint; // take the veh's waypoint as your own

		// Get the driver tag.
		gi.G2API_GetBoltMatrix(parent->ghoul2, parent->playerModel, parent->crotchBolt, &boltMatrix,
			model_angles, parent->currentOrigin,
			cg.time ? cg.time : level.time, nullptr, parent->s.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, pilot->client->ps.origin);
		G_SetOrigin(pilot, pilot->client->ps.origin);
		gi.linkentity(pilot);
	}
	// If we have a pilot, attach him to the driver tag.
	if (p_veh->m_pOldPilot)
	{
		gentity_t* const parent = p_veh->m_pParentEntity;
		gentity_t* const pilot = p_veh->m_pOldPilot;
		mdxaBone_t boltMatrix = {};

		pilot->waypoint = parent->waypoint; // take the veh's waypoint as your own

		// Get the driver tag.
		gi.G2API_GetBoltMatrix(parent->ghoul2, parent->playerModel, parent->crotchBolt, &boltMatrix,
			model_angles, parent->currentOrigin,
			cg.time ? cg.time : level.time, nullptr, parent->s.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, pilot->client->ps.origin);
		G_SetOrigin(pilot, pilot->client->ps.origin);
		gi.linkentity(pilot);
	}

	// Keep the droid unit (R2/R5) on its *droidunit tag (as MP; full vehicle orientation, like the pilot)
	if (p_veh->m_pDroidUnit && p_veh->m_iDroidUnitTag != -1)
	{
		gentity_t* const parent = p_veh->m_pParentEntity;
		gentity_t* const droid = p_veh->m_pDroidUnit;
		if (parent && parent->ghoul2.size() && droid->inuse && droid->client)
		{
			mdxaBone_t boltMatrix = {};
			vec3_t fwd = {};

			gi.G2API_GetBoltMatrix(parent->ghoul2, parent->playerModel, p_veh->m_iDroidUnitTag, &boltMatrix,
				p_veh->m_vOrientation, parent->currentOrigin,
				cg.time ? cg.time : level.time, nullptr, parent->s.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, droid->client->ps.origin);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, fwd);
			vectoangles(fwd, droid->client->ps.viewangles);

			G_SetOrigin(droid, droid->client->ps.origin);
			G_SetAngles(droid, droid->client->ps.viewangles);
			SetClientViewAngle(droid, droid->client->ps.viewangles);
			gi.linkentity(droid);

			if (droid->NPC)
			{
				NPC_SetAnim(droid, SETANIM_BOTH, BOTH_STAND2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				droid->client->ps.legsAnimTimer = 500;
				droid->client->ps.torsoAnimTimer = 500;
			}
		}
	}
}

// Make someone invisible and un-collidable.
static void Ghost(Vehicle_t * p_veh, bgEntity_t * pEnt)
{
	if (!pEnt)
		return;

	auto ent = pEnt;

	ent->s.eFlags |= EF_NODRAW;
	if (ent->client)
	{
		ent->client->ps.eFlags |= EF_NODRAW;
	}
#ifdef _JK2MP
	ent->r.contents = 0;
#else
	ent->contents = 0;
#endif
}

// Make someone visible and collidable.
static void UnGhost(Vehicle_t * p_veh, bgEntity_t * pEnt)
{
	if (!pEnt)
		return;

	auto ent = pEnt;

	ent->s.eFlags &= ~EF_NODRAW;
	if (ent->client)
	{
		ent->client->ps.eFlags &= ~EF_NODRAW;
	}
#ifdef _JK2MP
	ent->r.contents = CONTENTS_BODY;
#else
	ent->contents = CONTENTS_BODY;
#endif
}

#ifdef _JK2MP
//try to resize the bounding box around a torn apart ship
void G_VehicleDamageBoxSizing(Vehicle_t * p_veh)
{
	vec3_t fwd, right, up;
	vec3_t nose; //maxs
	vec3_t back; //mins
	trace_t trace;
	const float fDist = 256.0f; //estimated distance to nose from origin
	const float bDist = 256.0f; //estimated distance to back from origin
	const float wDist = 32.0f; //width on each side from origin
	const float hDist = 32.0f; //height on each side from origin
	gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;

	if (!parent->ghoul2 || !parent->m_pVehicle || !parent->client)
	{ //shouldn't have gotten in here then
		return;
	}

	//for now, let's only do anything if all wings are stripped off.
	//this is because I want to be able to tear my wings off and fling
	//myself down narrow hallways to my death. Because it's fun! -rww
	if (!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_C) ||
		!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_D) ||
		!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_E) ||
		!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_F))
	{
		return;
	}

	//get directions based on orientation
	AngleVectors(p_veh->m_vOrientation, fwd, right, up);

	//get the nose and back positions (relative to 0, they're gonna be mins/maxs)
	VectorMA(vec3_origin, fDist, fwd, nose);
	VectorMA(vec3_origin, -bDist, fwd, back);

	//move the nose and back to opposite right/left, they will end up as our relative mins and maxs
	VectorMA(nose, wDist, right, nose);
	VectorMA(nose, -wDist, right, back);

	//use the same concept for up/down now
	VectorMA(nose, hDist, up, nose);
	VectorMA(nose, -hDist, up, back);

	//and now, let's trace and see if our new mins/maxs are safe..
	trap_Trace(&trace, parent->client->ps.origin, back, nose, parent->client->ps.origin, parent->s.number, parent->clipmask);
	if (!trace.allsolid && !trace.startsolid && trace.fraction == 1.0f)
	{ //all clear!
		VectorCopy(nose, parent->maxs);
		VectorCopy(back, parent->mins);
	}
	else
	{ //oh well, DIE!
		//FIXME: does this give proper credit to the enemy who shot you down?
		G_Damage(parent, parent, parent, nullptr, parent->client->ps.origin, 9999, DAMAGE_NO_PROTECTION, MOD_SUICIDE);
	}
}

//get one of 4 possible impact locations based on the trace direction
static int G_FlyVehicleImpactDir(gentity_t * veh, trace_t * trace)
{
	float impactAngle;
	float relativeAngle;
	trace_t localTrace;
	vec3_t testMins, testMaxs;
	vec3_t rWing, lWing;
	vec3_t fwd, right;
	vec3_t fPos;
	Vehicle_t* p_veh = veh->m_pVehicle;
	qboolean noseClear = qfalse;

	if (!trace || !p_veh || !veh->client)
	{
		return -1;
	}

	AngleVectors(veh->client->ps.viewangles, fwd, right, 0);
	VectorSet(testMins, -24.0f, -24.0f, -24.0f);
	VectorSet(testMaxs, 24.0f, 24.0f, 24.0f);

	//do a trace to determine if the nose is clear
	VectorMA(veh->client->ps.origin, 256.0f, fwd, fPos);
	trap_Trace(&localTrace, veh->client->ps.origin, testMins, testMaxs, fPos, veh->s.number, veh->clipmask);
	if (!localTrace.startsolid && !localTrace.allsolid && localTrace.fraction == 1.0f)
	{ //otherwise I guess it's not clear..
		noseClear = qtrue;
	}

	if (noseClear)
	{ //if nose is clear check for tearing the wings off
		//sadly, the trace endpos given always matches the vehicle origin, so we
		//can't get a real impact direction. First we'll trace forward and see if the wings are colliding
		//with anything, and if not, we'll fall back to checking the trace plane normal.
		VectorMA(veh->client->ps.origin, 128.0f, right, rWing);
		VectorMA(veh->client->ps.origin, -128.0f, right, lWing);

		//test the right wing - unless it's already removed
		if (!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_E) ||
			!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_F))
		{
			VectorMA(rWing, 256.0f, fwd, fPos);
			trap_Trace(&localTrace, rWing, testMins, testMaxs, fPos, veh->s.number, veh->clipmask);
			if (localTrace.startsolid || localTrace.allsolid || localTrace.fraction != 1.0f)
			{ //impact
				return SHIPSURF_RIGHT;
			}
		}

		//test the left wing - unless it's already removed
		if (!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_C) ||
			!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_D))
		{
			VectorMA(lWing, 256.0f, fwd, fPos);
			trap_Trace(&localTrace, lWing, testMins, testMaxs, fPos, veh->s.number, veh->clipmask);
			if (localTrace.startsolid || localTrace.allsolid || localTrace.fraction != 1.0f)
			{ //impact
				return SHIPSURF_LEFT;
			}
		}
	}

	//try to use the trace plane normal
	impactAngle = vectoyaw(trace->plane.normal);
	relativeAngle = AngleSubtract(impactAngle, veh->client->ps.viewangles[YAW]);

	if (relativeAngle > 130 ||
		relativeAngle < -130)
	{ //consider this front
		return SHIPSURF_FRONT;
	}
	else if (relativeAngle > 0)
	{
		return SHIPSURF_RIGHT;
	}
	else if (relativeAngle < 0)
	{
		return SHIPSURF_LEFT;
	}

	return SHIPSURF_BACK;
}

//try to break surfaces off the ship on impact
#define TURN_ON				0x00000000
#define TURN_OFF			0x00000100
extern void NPC_SetSurfaceOnOff(gentity_t * ent, const char* surfaceName, int surfaceFlags); //NPC_utils.c
int G_ShipSurfaceForSurfName(const char* surfaceName)
{
	if (!surfaceName)
	{
		return -1;
	}
	if (!Q_strncmp("nose", surfaceName, 4)
		|| !Q_strncmp("f_gear", surfaceName, 6)
		|| !Q_strncmp("glass", surfaceName, 5))
	{
		return SHIPSURF_FRONT;
	}
	if (!Q_strncmp("body", surfaceName, 4))
	{
		return SHIPSURF_BACK;
	}
	if (!Q_strncmp("r_wing1", surfaceName, 7)
		|| !Q_strncmp("r_wing2", surfaceName, 7)
		|| !Q_strncmp("r_gear", surfaceName, 6))
	{
		return SHIPSURF_RIGHT;
	}
	if (!Q_strncmp("l_wing1", surfaceName, 7)
		|| !Q_strncmp("l_wing2", surfaceName, 7)
		|| !Q_strncmp("l_gear", surfaceName, 6))
	{
		return SHIPSURF_LEFT;
	}
	return -1;
}

void G_SetVehDamageFlags(gentity_t * veh, int shipSurf, int damageLevel)
{
	int dmgFlag;
	switch (damageLevel)
	{
	case 3://destroyed
		//add both flags so cgame side knows this surf is GONE
		//add heavy
		dmgFlag = SHIPSURF_DAMAGE_FRONT_HEAVY + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs |= (1 << dmgFlag);
		//add light
		dmgFlag = SHIPSURF_DAMAGE_FRONT_LIGHT + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs |= (1 << dmgFlag);
		//copy down
		veh->s.brokenLimbs = veh->client->ps.brokenLimbs;
		//check droid
		if (shipSurf == SHIPSURF_BACK)
		{//destroy the droid if we have one
			if (veh->m_pVehicle
				&& veh->m_pVehicle->m_pDroidUnit)
			{//we have one
				gentity_t* droidEnt = (gentity_t*)veh->m_pVehicle->m_pDroidUnit;
				if (droidEnt
					&& ((droidEnt->flags & FL_UNDYING) || droidEnt->health > 0))
				{//boom
					//make it vulnerable
					droidEnt->flags &= ~FL_UNDYING;
					//blow it up
					G_Damage(droidEnt, veh->enemy, veh->enemy, nullptr, nullptr, 99999, 0, MOD_UNKNOWN);
				}
			}
		}
		break;
	case 2://heavy only
		dmgFlag = SHIPSURF_DAMAGE_FRONT_HEAVY + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs |= (1 << dmgFlag);
		//remove light
		dmgFlag = SHIPSURF_DAMAGE_FRONT_LIGHT + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs &= ~(1 << dmgFlag);
		//copy down
		veh->s.brokenLimbs = veh->client->ps.brokenLimbs;
		//check droid
		if (shipSurf == SHIPSURF_BACK)
		{//make the droid vulnerable if we have one
			if (veh->m_pVehicle
				&& veh->m_pVehicle->m_pDroidUnit)
			{//we have one
				gentity_t* droidEnt = (gentity_t*)veh->m_pVehicle->m_pDroidUnit;
				if (droidEnt
					&& (droidEnt->flags & FL_UNDYING))
				{//make it vulnerab;e
					droidEnt->flags &= ~FL_UNDYING;
				}
			}
		}
		break;
	case 1://light only
		//add light
		dmgFlag = SHIPSURF_DAMAGE_FRONT_LIGHT + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs |= (1 << dmgFlag);
		//remove heavy (shouldn't have to do this, but...
		dmgFlag = SHIPSURF_DAMAGE_FRONT_HEAVY + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs &= ~(1 << dmgFlag);
		//copy down
		veh->s.brokenLimbs = veh->client->ps.brokenLimbs;
		break;
	case 0://no damage
	default:
		//remove heavy
		dmgFlag = SHIPSURF_DAMAGE_FRONT_HEAVY + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs &= ~(1 << dmgFlag);
		//remove light
		dmgFlag = SHIPSURF_DAMAGE_FRONT_LIGHT + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs &= ~(1 << dmgFlag);
		//copy down
		veh->s.brokenLimbs = veh->client->ps.brokenLimbs;
		break;
	}
}

void G_VehicleSetDamageLocFlags(gentity_t * veh, int impactDir, int deathPoint)
{
	if (!veh->client)
	{
		return;
	}
	else
	{
		int	deathPoint, heavyDamagePoint, lightDamagePoint;
		switch (impactDir)
		{
		case SHIPSURF_FRONT:
			deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_front;
			break;
		case SHIPSURF_BACK:
			deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_back;
			break;
		case SHIPSURF_RIGHT:
			deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_right;
			break;
		case SHIPSURF_LEFT:
			deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_left;
			break;
		default:
			return;
			break;
		}
		if (veh->m_pVehicle
			&& veh->m_pVehicle->m_pVehicleInfo
			&& veh->m_pVehicle->m_pVehicleInfo->malfunctionArmorLevel
			&& veh->m_pVehicle->m_pVehicleInfo->armor)
		{
			float perc = ((float)veh->m_pVehicle->m_pVehicleInfo->malfunctionArmorLevel / (float)veh->m_pVehicle->m_pVehicleInfo->armor);
			if (perc > 0.99f)
			{
				perc = 0.99f;
			}
			heavyDamagePoint = ceil(deathPoint * perc * 0.25f);
			lightDamagePoint = ceil(deathPoint * perc);
		}
		else
		{
			heavyDamagePoint = ceil(deathPoint * 0.66f);
			lightDamagePoint = ceil(deathPoint * 0.14f);
		}

		if (veh->locationDamage[impactDir] >= deathPoint)
		{//destroyed
			G_SetVehDamageFlags(veh, impactDir, 3);
		}
		else if (veh->locationDamage[impactDir] <= heavyDamagePoint)
		{//heavy only
			G_SetVehDamageFlags(veh, impactDir, 2);
		}
		else if (veh->locationDamage[impactDir] <= lightDamagePoint)
		{//light only
			G_SetVehDamageFlags(veh, impactDir, 1);
		}
	}
}

qboolean G_FlyVehicleDestroySurface(gentity_t * veh, int surface)
{
	char* surfName[4]; //up to 4 surfs at once
	int numSurfs = 0;
	int smashedBits = 0;

	if (surface == -1)
	{ //not valid?
		return qfalse;
	}

	switch (surface)
	{
	case SHIPSURF_FRONT: //break the nose off
		surfName[0] = "nose";

		smashedBits = (SHIPSURF_BROKEN_G);

		numSurfs = 1;
		break;
	case SHIPSURF_BACK: //break both the bottom wings off for a backward impact I guess
		surfName[0] = "r_wing2";
		surfName[1] = "l_wing2";

		//get rid of the landing gear
		surfName[2] = "r_gear";
		surfName[3] = "l_gear";

		smashedBits = (SHIPSURF_BROKEN_A | SHIPSURF_BROKEN_B | SHIPSURF_BROKEN_D | SHIPSURF_BROKEN_F);

		numSurfs = 4;
		break;
	case SHIPSURF_RIGHT: //break both right wings off
		surfName[0] = "r_wing1";
		surfName[1] = "r_wing2";

		//get rid of the landing gear
		surfName[2] = "r_gear";

		smashedBits = (SHIPSURF_BROKEN_B | SHIPSURF_BROKEN_E | SHIPSURF_BROKEN_F);

		numSurfs = 3;
		break;
	case SHIPSURF_LEFT: //break both left wings off
		surfName[0] = "l_wing1";
		surfName[1] = "l_wing2";

		//get rid of the landing gear
		surfName[2] = "l_gear";

		smashedBits = (SHIPSURF_BROKEN_A | SHIPSURF_BROKEN_C | SHIPSURF_BROKEN_D);

		numSurfs = 3;
		break;
	default:
		break;
	}

	if (numSurfs < 1)
	{ //didn't get any valid surfs..
		return qfalse;
	}

	while (numSurfs > 0)
	{ //use my silly system of automatically managing surf status on both client and server
		numSurfs--;
		NPC_SetSurfaceOnOff(veh, surfName[numSurfs], TURN_OFF);
	}

	if (!veh->m_pVehicle->m_iRemovedSurfaces)
	{//first time something got blown off
		//if (veh->m_pVehicle->m_pPilot)
		//{//make the pilot scream to his death
		//	G_EntitySound((gentity_t*)veh->m_pVehicle->m_pPilot, CHAN_VOICE, G_SoundIndex("*falling1.wav"));
		//}
	}
	//so we can check what's broken
	veh->m_pVehicle->m_iRemovedSurfaces |= smashedBits;

	//do some explosive damage, but don't damage this ship with it
	G_RadiusDamage(veh->client->ps.origin, veh, 100, 500, veh, nullptr, MOD_SUICIDE);

	//when spiraling to your death, do the electical shader
	veh->client->ps.electrifyTime = level.time + 10000;

	return qtrue;
}

void G_FlyVehicleSurfaceDestruction(gentity_t * veh, trace_t * trace, int magnitude, qboolean force)
{
	int impactDir;
	int secondImpact;
	int deathPoint = -1;
	qboolean alreadyRebroken = qfalse;

	if (!veh->ghoul2 || !veh->m_pVehicle)
	{ //no g2 instance.. or no vehicle instance
		return;
	}

	impactDir = G_FlyVehicleImpactDir(veh, trace);

anotherImpact:
	if (impactDir == -1)
	{ //not valid?
		return;
	}

	veh->locationDamage[impactDir] += magnitude * 7;

	switch (impactDir)
	{
	case SHIPSURF_FRONT:
		deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_front;
		break;
	case SHIPSURF_BACK:
		deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_back;
		break;
	case SHIPSURF_RIGHT:
		deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_right;
		break;
	case SHIPSURF_LEFT:
		deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_left;
		break;
	default:
		break;
	}

	if (deathPoint != -1)
	{//got a valid health value
		if (force && veh->locationDamage[impactDir] < deathPoint)
		{//force that surf to be destroyed
			veh->locationDamage[impactDir] = deathPoint;
		}
		if (veh->locationDamage[impactDir] >= deathPoint)
		{ //do it
			if (G_FlyVehicleDestroySurface(veh, impactDir))
			{//actually took off a surface
				G_VehicleSetDamageLocFlags(veh, impactDir, deathPoint);
			}
		}
		else
		{
			G_VehicleSetDamageLocFlags(veh, impactDir, deathPoint);
		}
	}

	if (!alreadyRebroken)
	{
		secondImpact = G_FlyVehicleImpactDir(veh, trace);
		if (impactDir != secondImpact)
		{ //can break off another piece in this same impact.. but only break off up to 2 at once
			alreadyRebroken = qtrue;
			impactDir = secondImpact;
			goto anotherImpact;
		}
	}
}

void G_VehUpdateShields(gentity_t * targ)
{
	if (!targ || !targ->client
		|| !targ->m_pVehicle || !targ->m_pVehicle->m_pVehicleInfo)
	{
		return;
	}
	if (targ->m_pVehicle->m_pVehicleInfo->shields <= 0)
	{//doesn't have shields, so don't have to send it
		return;
	}
	targ->client->ps.activeForcePass = floor(((float)targ->m_pVehicle->m_iShields / (float)targ->m_pVehicle->m_pVehicleInfo->shields) * 10.0f);
}
#endif

// Set the parent entity of this Vehicle NPC.
static void SetParent(Vehicle_t * p_veh, bgEntity_t * pParentEntity) { p_veh->m_pParentEntity = pParentEntity; }

// Add a pilot to the vehicle.
static void SetPilot(Vehicle_t * p_veh, bgEntity_t * pPilot) { p_veh->m_pPilot = pPilot; }

// Add a passenger to the vehicle (false if we're full).
static bool AddPassenger(Vehicle_t * p_veh) { return false; }

// Whether this vehicle is currently inhabited (by anyone) or not.
static bool Inhabited(Vehicle_t * p_veh) { return p_veh->m_pPilot ? true : false; }

// Setup the shared functions (one's that all vehicles would generally use).
void G_SetSharedVehicleFunctions(vehicleInfo_t * pVehInfo)
{
	//	pVehInfo->AnimateVehicle				=		AnimateVehicle;
	//	pVehInfo->AnimateRiders					=		AnimateRiders;
	pVehInfo->ValidateBoard = ValidateBoard;
	pVehInfo->SetParent = SetParent;
	pVehInfo->SetPilot = SetPilot;
	pVehInfo->AddPassenger = AddPassenger;
	pVehInfo->Animate = Animate;
	pVehInfo->Board = Board;
	pVehInfo->Eject = Eject;
	pVehInfo->EjectAll = EjectAll;
	pVehInfo->StartDeathDelay = StartDeathDelay;
	pVehInfo->DeathUpdate = DeathUpdate;
	pVehInfo->RegisterAssets = RegisterAssets;
	pVehInfo->Initialize = Initialize;
	pVehInfo->Update = update;
	pVehInfo->UpdateRider = UpdateRider;
	//	pVehInfo->ProcessMoveCommands			=		ProcessMoveCommands;
	//	pVehInfo->ProcessOrientCommands			=		ProcessOrientCommands;
	pVehInfo->AttachRiders = AttachRiders;
	pVehInfo->Ghost = Ghost;
	pVehInfo->UnGhost = UnGhost;
	pVehInfo->Inhabited = Inhabited;
}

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

#undef MOD_EXPLOSIVE
#endif

// (2026-10-13) fightertest: the most open spot near the player (room around a ship, well clear of the ground)
static void G_FighterTestOpenAir(const gentity_t * player, const float height, vec3_t out)
{
	vec3_t boxMins = { -400.0f, -400.0f, -150.0f };
	vec3_t boxMaxs = { 400.0f, 400.0f, 150.0f };
	static const vec3_t dirs[6] = { { 1, 0, 0 },{ -1, 0, 0 },{ 0, 1, 0 },{ 0, -1, 0 },{ 0, 0, 1 },{ 0, 0, -1 } };
	float bestScore = -1.0f;

	VectorCopy(player->client->ps.origin, out);
	for (int iz = 0; iz <= 4; iz++)
	{
		for (int ix = -4; ix <= 4; ix++)
		{
			for (int iy = -4; iy <= 4; iy++)
			{
				vec3_t p = {};
				trace_t tr;
				float score = 0.0f;
				qboolean ok = qtrue;

				VectorSet(p, player->client->ps.origin[0] + ix * 1024.0f, player->client->ps.origin[1] + iy * 1024.0f,
					player->client->ps.origin[2] + iz * height * 0.25f);
				gi.trace(&tr, p, boxMins, boxMaxs, p, ENTITYNUM_NONE, MASK_NPCSOLID, static_cast<EG2_Collision>(0), 0);
				if (tr.startsolid || tr.allsolid)
				{
					continue;
				}
				for (int d = 0; d < 6 && ok; d++)
				{
					vec3_t end = {};
					VectorMA(p, 4096.0f, dirs[d], end);
					gi.trace(&tr, p, boxMins, boxMaxs, end, ENTITYNUM_NONE, MASK_NPCSOLID, static_cast<EG2_Collision>(0), 0);
					score += tr.fraction;
					if (d == 5 && tr.fraction * 4096.0f < 500.0f)
					{
						//too near the ground (it would land)
						ok = qfalse;
					}
				}
				if (ok && score > bestScore)
				{
					bestScore = score;
					VectorCopy(p, out);
				}
			}
		}
	}
}

// (2026-10-13) fightertest: put the player into this vehicle, level and at idle speed
static void G_FighterTestBoard(gentity_t * player, gentity_t * veh)
{
	if (!veh->m_pVehicle->m_pVehicleInfo->Board(veh->m_pVehicle, player))
	{
		gi.Printf("fightertest: could not board\n");
		return;
	}
	{
		//aim level, along the ship (not into the ground)
		vec3_t levelAim = { 0.0f, 0.0f, 0.0f };
		levelAim[YAW] = veh->client->ps.viewangles[YAW];
		SetClientViewAngle(player, levelAim);
	}
	if (veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
	{
		//already flying, level (an empty ship noses down as it falls), no tumble, no fall
		veh->client->ps.speed = veh->m_pVehicle->m_pVehicleInfo->speedIdle;
		veh->m_pVehicle->m_vOrientation[PITCH] = veh->m_pVehicle->m_vOrientation[ROLL] = 0.0f;
		VectorClear(veh->m_pVehicle->m_vFullAngleVelocity);
		VectorClear(veh->client->ps.velocity);
	}
	gi.Printf("fightertest: player in %s (entity %d) at %.0f %.0f %.0f\n", veh->m_pVehicle->m_pVehicleInfo->name,
		veh->s.number, veh->currentOrigin[0], veh->currentOrigin[1], veh->currentOrigin[2]);
}

// (2026-10-13) developer test (cheats; the fighter control tests: a map's fighters sit on the ground or far away):
// "fightertest <vehicle> [height]" takes the map's nearest empty vehicle of that kind up into open air near the player
// and puts the player into it, level and at idle speed (with none in the map it spawns one there - "npc spawn
// vehicle" - and "fightertest board" then boards the nearest empty vehicle). Not for normal play.
void Svcmd_FighterTest_f()
{
	gentity_t* player = &g_entities[0];
	const char* arg = gi.argv(1);

	if (!player->client || player->health <= 0 || player->client->ps.m_iVehicleNum)
	{
		gi.Printf("fightertest: the player must be alive and on foot\n");
		return;
	}
	if (!arg[0])
	{
		gi.Printf("usage: fightertest <vehicle> [height, default 1024], or fightertest board\n");
		return;
	}

	//a test script may send the command more than once: once a second
	static int lastTime = -1000;
	if (level.time >= lastTime && level.time - lastTime < 1000)
	{
		return;
	}
	lastTime = level.time;

	const qboolean anyKind = static_cast<qboolean>(!Q_stricmp(arg, "board"));
	gentity_t* best = nullptr;
	float bestDist = 0.0f;
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* e = &g_entities[i];
		vec3_t d = {};

		if (!e->inuse || !e->client || !e->m_pVehicle || !e->m_pVehicle->m_pVehicleInfo || e->m_pVehicle->m_pPilot
			|| e->health <= 0 || (!anyKind && Q_stricmp(e->m_pVehicle->m_pVehicleInfo->name, arg)))
		{
			continue;
		}
		VectorSubtract(e->currentOrigin, player->currentOrigin, d);
		if (!best || VectorLengthSquared(d) < bestDist)
		{
			best = e;
			bestDist = VectorLengthSquared(d);
		}
	}

	//the most open spot near by, up to height higher
	float height = 1024.0f;
	if (gi.argc() > 2)
	{
		height = atof(gi.argv(2));
	}
	vec3_t top = {};
	G_FighterTestOpenAir(player, height, top);

	if (best)
	{
		if (!anyKind)
		{
			//take it there, the player a little behind it
			vec3_t fwd = {}, behind = {};
			vec3_t yawOnly = { 0.0f, 0.0f, 0.0f };
			yawOnly[YAW] = best->client->ps.viewangles[YAW];
			AngleVectors(yawOnly, fwd, nullptr, nullptr);
			G_SetOrigin(best, top);
			VectorCopy(top, best->client->ps.origin);
			gi.linkentity(best);
			VectorMA(top, -700.0f, fwd, behind);
			G_SetOrigin(player, behind);
			VectorCopy(behind, player->client->ps.origin);
			VectorClear(player->client->ps.velocity);
			gi.linkentity(player);
		}
		G_FighterTestBoard(player, best);
		return;
	}
	if (anyKind)
	{
		gi.Printf("fightertest: no vehicle to board\n");
		return;
	}

	//none in the map: spawn one there
	G_SetOrigin(player, top);
	VectorCopy(top, player->client->ps.origin);
	VectorClear(player->client->ps.velocity);
	gi.linkentity(player);
	gi.SendConsoleCommand(va("npc spawn vehicle %s\n", arg));
	gi.Printf("fightertest: spawning %s; then fightertest board\n", arg);
}
#else
				rider->client->ps.fd.forceJumpZStart = rider->client->ps.origin[2];

				if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)rider, TID_CHAN_VOICE))
				{
					G_AddEvent(rider, EV_JUMP, 0);
				}

				Vehicle_SetAnim(rider, SETANIM_BOTH, BOTH_JUMP1,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 300);
				return qfalse;
			}
		}

		// Roll off
		if (pUmcd->upmove < 0)
		{
			animNumber_t Anim = BOTH_ROLL_B;
			p_veh->m_EjectDir = VEH_EJECT_REAR;

			if (pUmcd->rightmove > 0)
			{
				Anim = BOTH_ROLL_R;
				p_veh->m_EjectDir = VEH_EJECT_RIGHT;
			}
			else if (pUmcd->rightmove < 0)
			{
				Anim = BOTH_ROLL_L;
				p_veh->m_EjectDir = VEH_EJECT_LEFT;
			}
			else if (pUmcd->forwardmove < 0)
			{
				Anim = BOTH_ROLL_B;
				p_veh->m_EjectDir = VEH_EJECT_REAR;
			}
			else if (pUmcd->forwardmove > 0)
			{
				Anim = BOTH_ROLL_F;
				p_veh->m_EjectDir = VEH_EJECT_FRONT;
			}

			if (p_veh->m_pVehicleInfo->Eject(p_veh, pRider, qfalse))
			{
				if (!(p_veh->m_ulFlags & VEH_FLYING))
				{
					VectorScale(parent->client->ps.velocity, 0.25f, rider->client->ps.velocity);
					Vehicle_SetAnim(rider, SETANIM_BOTH, Anim,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS, 300);
					rider->client->ps.weaponTime = rider->client->ps.torsoTimer - 200;
					G_AddEvent(rider, EV_ROLL, 0);
				}
				return qfalse;
			}
		}
	}

	return qtrue;
}

//generic vehicle function we care about over there
extern void AttachRidersGeneric(const Vehicle_t* p_veh);

// Attachs all the riders of this vehicle to their appropriate tag (*driver, *pass1, *pass2, whatever...).
static void AttachRiders(const Vehicle_t* p_veh)
{
	int i = 0;

	AttachRidersGeneric(p_veh);

	if (p_veh->m_pPilot)
	{
		const gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
		gentity_t* pilot = (gentity_t*)p_veh->m_pPilot;
		pilot->waypoint = parent->waypoint; // take the veh's waypoint as your own

		//assuming we updated him relative to the bolt in AttachRidersGeneric
		G_SetOrigin(pilot, pilot->client->ps.origin);
		trap->LinkEntity((sharedEntity_t*)pilot);
	}

	if (p_veh->m_pOldPilot)
	{
		const gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
		gentity_t* oldpilot = (gentity_t*)p_veh->m_pOldPilot;
		oldpilot->waypoint = parent->waypoint; // take the veh's waypoint as your own

		//assuming we updated him relative to the bolt in AttachRidersGeneric
		G_SetOrigin(oldpilot, oldpilot->client->ps.origin);
		trap->LinkEntity((sharedEntity_t*)oldpilot);
	}

	//attach passengers
	while (i < p_veh->m_pVehicleInfo->maxPassengers && i < VEH_MAX_PASSENGERS) // seats can be sparse after an Eject: scan them all
	{
		if (p_veh->m_ppPassengers[i])
		{
			mdxaBone_t boltMatrix = { 0 };
			vec3_t yawOnlyAngles = { 0 };
			gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
			gentity_t* pilot = (gentity_t*)p_veh->m_ppPassengers[i];

			assert(parent->ghoul2);
			const int crotchBolt = trap->G2API_AddBolt(parent->ghoul2, 0, "*driver");
			assert(parent->client);
			assert(pilot->client);

			VectorSet(yawOnlyAngles, 0, parent->client->ps.viewangles[YAW], 0);

			// Get the driver tag.
			trap->G2API_GetBoltMatrix(parent->ghoul2, 0, crotchBolt, &boltMatrix,
				yawOnlyAngles, parent->client->ps.origin,
				level.time, NULL, parent->modelScale);
			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, pilot->client->ps.origin);

			G_SetOrigin(pilot, pilot->client->ps.origin);
			trap->LinkEntity((sharedEntity_t*)pilot);
		}
		i++;
	}

	//attach droid
	if (p_veh->m_pDroidUnit
		&& p_veh->m_iDroidUnitTag != -1)
	{
		mdxaBone_t boltMatrix = { 0 };
		gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
		gentity_t* droid = (gentity_t*)p_veh->m_pDroidUnit;

		assert(parent->ghoul2);
		assert(parent->client);
		//assert(droid->client);

		if (droid->client)
		{
			vec3_t fwd = { 0 };
			vec3_t yaw_only_angles = { 0 };
			VectorSet(yaw_only_angles, 0, parent->client->ps.viewangles[YAW], 0);

			// Get the droid tag.
			trap->G2API_GetBoltMatrix(parent->ghoul2, 0, p_veh->m_iDroidUnitTag, &boltMatrix,
				yaw_only_angles, parent->r.currentOrigin,
				level.time, NULL, parent->modelScale);
			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, droid->client->ps.origin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, fwd);
			vectoangles(fwd, droid->client->ps.viewangles);

			G_SetOrigin(droid, droid->client->ps.origin);
			G_SetAngles(droid, droid->client->ps.viewangles);
			SetClientViewAngle(droid, droid->client->ps.viewangles);
			trap->LinkEntity((sharedEntity_t*)droid);

			if (droid->NPC)
			{
				NPC_SetAnim(droid, SETANIM_BOTH, BOTH_STAND2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				droid->client->ps.legsTimer = 500;
				droid->client->ps.torsoTimer = 500;
			}
		}
	}
}

// Make someone invisible and un-collidable.
static void Ghost(Vehicle_t* p_veh, bgEntity_t* pEnt)
{
	if (!pEnt)
		return;

	gentity_t* ent = (gentity_t*)pEnt;

	// This was introduced to prevent one extra entity from being sent to the clients
	ent->r.svFlags |= SVF_NOCLIENT;

	ent->s.eFlags |= EF_NODRAW;
	if (ent->client)
	{
		ent->client->ps.eFlags |= EF_NODRAW;
	}
	ent->r.contents = 0;
}

// Make someone visible and collidable.
static void UnGhost(Vehicle_t* p_veh, bgEntity_t* pEnt)
{
	if (!pEnt)
		return;

	gentity_t* ent = (gentity_t*)pEnt;

	// make sure the client is sent again
	ent->r.svFlags &= ~SVF_NOCLIENT;

	ent->s.eFlags &= ~EF_NODRAW;
	if (ent->client)
	{
		ent->client->ps.eFlags &= ~EF_NODRAW;
	}
	ent->r.contents = CONTENTS_BODY;
}

//try to resize the bounding box around a torn apart ship
void G_VehicleDamageBoxSizing(const Vehicle_t* p_veh)
{
	vec3_t fwd = { 0 }, right = { 0 }, up = { 0 };
	vec3_t nose = { 0 }; //maxs
	vec3_t back = { 0 }; //mins
	trace_t trace = { 0 };
	const float fDist = 256.0f; //estimated distance to nose from origin
	const float bDist = 256.0f; //estimated distance to back from origin
	const float wDist = 32.0f; //width on each side from origin
	const float hDist = 32.0f; //height on each side from origin
	gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;

	if (!parent->ghoul2 || !parent->m_pVehicle || !parent->client)
	{
		//shouldn't have gotten in here then
		return;
	}

	//for now, let's only do anything if all wings are stripped off.
	//this is because I want to be able to tear my wings off and fling
	//myself down narrow hallways to my death. Because it's fun! -rww
	if (!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_C) ||
		!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_D) ||
		!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_E) ||
		!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_F))
	{
		return;
	}

	//get directions based on orientation
	AngleVectors(p_veh->m_vOrientation, fwd, right, up);

	//get the nose and back positions (relative to 0, they're gonna be mins/maxs)
	VectorMA(vec3_origin, fDist, fwd, nose);
	VectorMA(vec3_origin, -bDist, fwd, back);

	//move the nose and back to opposite right/left, they will end up as our relative mins and maxs
	VectorMA(nose, wDist, right, nose);
	VectorMA(nose, -wDist, right, back);

	//use the same concept for up/down now
	VectorMA(nose, hDist, up, nose);
	VectorMA(nose, -hDist, up, back);

	//and now, let's trace and see if our new mins/maxs are safe..
	trap->Trace(&trace, parent->client->ps.origin, back, nose, parent->client->ps.origin, parent->s.number,
		parent->clipmask, qfalse, 0, 0);
	if (!trace.allsolid && !trace.startsolid && trace.fraction == 1.0f)
	{
		//all clear!
		VectorCopy(nose, parent->r.maxs);
		VectorCopy(back, parent->r.mins);
	}
	else
	{
		//oh well, DIE!
		//FIXME: does this give proper credit to the enemy who shot you down?
		G_Damage(parent, parent, parent, NULL, parent->client->ps.origin, 9999, DAMAGE_NO_PROTECTION, MOD_SUICIDE);
	}
}

//get one of 4 possible impact locations based on the trace direction
static int G_FlyVehicleImpactDir(const gentity_t* veh, const trace_t* trace)
{
	trace_t localTrace = { 0 };
	vec3_t testMins = { 0 }, testMaxs = { 0 };
	vec3_t fwd = { 0 }, right = { 0 };
	vec3_t fPos = { 0 };
	const Vehicle_t* p_veh = veh->m_pVehicle;
	qboolean noseClear = qfalse;

	if (!trace || !p_veh || !veh->client)
	{
		return -1;
	}

	AngleVectors(veh->client->ps.viewangles, fwd, right, 0);
	VectorSet(testMins, -24.0f, -24.0f, -24.0f);
	VectorSet(testMaxs, 24.0f, 24.0f, 24.0f);

	//do a trace to determine if the nose is clear
	VectorMA(veh->client->ps.origin, 256.0f, fwd, fPos);
	trap->Trace(&localTrace, veh->client->ps.origin, testMins, testMaxs, fPos, veh->s.number, veh->clipmask, qfalse, 0,
		0);
	if (!localTrace.startsolid && !localTrace.allsolid && localTrace.fraction == 1.0f)
	{
		//otherwise I guess it's not clear..
		noseClear = qtrue;
	}

	if (noseClear)
	{
		vec3_t lWing = { 0 };
		vec3_t rWing = { 0 };
		//if nose is clear check for tearing the wings off
		//sadly, the trace endpos given always matches the vehicle origin, so we
		//can't get a real impact direction. First we'll trace forward and see if the wings are colliding
		//with anything, and if not, we'll fall back to checking the trace plane normal.
		VectorMA(veh->client->ps.origin, 128.0f, right, rWing);
		VectorMA(veh->client->ps.origin, -128.0f, right, lWing);

		//test the right wing - unless it's already removed
		if (!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_E) ||
			!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_F))
		{
			VectorMA(rWing, 256.0f, fwd, fPos);
			trap->Trace(&localTrace, rWing, testMins, testMaxs, fPos, veh->s.number, veh->clipmask, qfalse, 0, 0);
			if (localTrace.startsolid || localTrace.allsolid || localTrace.fraction != 1.0f)
			{
				//impact
				return SHIPSURF_RIGHT;
			}
		}

		//test the left wing - unless it's already removed
		if (!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_C) ||
			!(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_D))
		{
			VectorMA(lWing, 256.0f, fwd, fPos);
			trap->Trace(&localTrace, lWing, testMins, testMaxs, fPos, veh->s.number, veh->clipmask, qfalse, 0, 0);
			if (localTrace.startsolid || localTrace.allsolid || localTrace.fraction != 1.0f)
			{
				//impact
				return SHIPSURF_LEFT;
			}
		}
	}

	//try to use the trace plane normal
	const float impactAngle = vectoyaw(trace->plane.normal);
	const float relativeAngle = AngleSubtract(impactAngle, veh->client->ps.viewangles[YAW]);

	if (relativeAngle > 130 ||
		relativeAngle < -130)
	{
		//consider this front
		return SHIPSURF_FRONT;
	}
	if (relativeAngle > 0)
	{
		return SHIPSURF_RIGHT;
	}
	if (relativeAngle < 0)
	{
		return SHIPSURF_LEFT;
	}

	return SHIPSURF_BACK;
}

//try to break surfaces off the ship on impact
#define TURN_ON				0x00000000
#define TURN_OFF			0x00000100
extern void NPC_SetSurfaceOnOff(gentity_t* ent, const char* surfaceName, int surfaceFlags); //NPC_utils.c
int G_ShipSurfaceForSurfName(const char* surfaceName)
{
	if (!surfaceName)
	{
		return -1;
	}
	if (!Q_strncmp("nose", surfaceName, 4)
		|| !Q_strncmp("f_gear", surfaceName, 6)
		|| !Q_strncmp("glass", surfaceName, 5))
	{
		return SHIPSURF_FRONT;
	}
	if (!Q_strncmp("body", surfaceName, 4))
	{
		return SHIPSURF_BACK;
	}
	if (!Q_strncmp("r_wing1", surfaceName, 7)
		|| !Q_strncmp("r_wing2", surfaceName, 7)
		|| !Q_strncmp("r_gear", surfaceName, 6))
	{
		return SHIPSURF_RIGHT;
	}
	if (!Q_strncmp("l_wing1", surfaceName, 7)
		|| !Q_strncmp("l_wing2", surfaceName, 7)
		|| !Q_strncmp("l_gear", surfaceName, 6))
	{
		return SHIPSURF_LEFT;
	}
	return -1;
}

void G_SetVehDamageFlags(gentity_t* veh, const int shipSurf, const int damageLevel)
{
	int dmgFlag = 0;
	switch (damageLevel)
	{
	case 3: //destroyed
		//add both flags so cgame side knows this surf is GONE
		//add heavy
		dmgFlag = SHIPSURF_DAMAGE_FRONT_HEAVY + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs |= 1 << dmgFlag;
		//add light
		dmgFlag = SHIPSURF_DAMAGE_FRONT_LIGHT + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs |= 1 << dmgFlag;
		//copy down
		veh->s.brokenLimbs = veh->client->ps.brokenLimbs;
		//check droid
		if (shipSurf == SHIPSURF_BACK)
		{
			//destroy the droid if we have one
			if (veh->m_pVehicle
				&& veh->m_pVehicle->m_pDroidUnit)
			{
				//we have one
				gentity_t* droidEnt = (gentity_t*)veh->m_pVehicle->m_pDroidUnit;
				if (droidEnt
					&& (droidEnt->flags & FL_UNDYING || droidEnt->health > 0))
				{
					//boom
					//make it vulnerable
					droidEnt->flags &= ~FL_UNDYING;
					//blow it up
					G_Damage(droidEnt, veh->enemy, veh->enemy, NULL, NULL, 99999, 0, MOD_UNKNOWN);
				}
			}
		}
		break;
	case 2: //heavy only
		dmgFlag = SHIPSURF_DAMAGE_FRONT_HEAVY + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs |= 1 << dmgFlag;
		//remove light
		dmgFlag = SHIPSURF_DAMAGE_FRONT_LIGHT + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs &= ~(1 << dmgFlag);
		//copy down
		veh->s.brokenLimbs = veh->client->ps.brokenLimbs;
		//check droid
		if (shipSurf == SHIPSURF_BACK)
		{
			//make the droid vulnerable if we have one
			if (veh->m_pVehicle
				&& veh->m_pVehicle->m_pDroidUnit)
			{
				//we have one
				gentity_t* droidEnt = (gentity_t*)veh->m_pVehicle->m_pDroidUnit;
				if (droidEnt
					&& droidEnt->flags & FL_UNDYING)
				{
					//make it vulnerab;e
					droidEnt->flags &= ~FL_UNDYING;
				}
			}
		}
		break;
	case 1: //light only
		//add light
		dmgFlag = SHIPSURF_DAMAGE_FRONT_LIGHT + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs |= 1 << dmgFlag;
		//remove heavy (shouldn't have to do this, but...
		dmgFlag = SHIPSURF_DAMAGE_FRONT_HEAVY + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs &= ~(1 << dmgFlag);
		//copy down
		veh->s.brokenLimbs = veh->client->ps.brokenLimbs;
		break;
	case 0: //no damage
	default:
		//remove heavy
		dmgFlag = SHIPSURF_DAMAGE_FRONT_HEAVY + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs &= ~(1 << dmgFlag);
		//remove light
		dmgFlag = SHIPSURF_DAMAGE_FRONT_LIGHT + (shipSurf - SHIPSURF_FRONT);
		veh->client->ps.brokenLimbs &= ~(1 << dmgFlag);
		//copy down
		veh->s.brokenLimbs = veh->client->ps.brokenLimbs;
		break;
	}
}

void G_VehicleSetDamageLocFlags(gentity_t* veh, const int impactDir, int deathPoint)
{
	if (!veh->client)
	{
		return;
	}
	int heavyDamagePoint = 0, lightDamagePoint = 0;
	switch (impactDir)
	{
	case SHIPSURF_FRONT:
		deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_front;
		break;
	case SHIPSURF_BACK:
		deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_back;
		break;
	case SHIPSURF_RIGHT:
		deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_right;
		break;
	case SHIPSURF_LEFT:
		deathPoint = veh->m_pVehicle->m_pVehicleInfo->health_left;
		break;
	default:
		return;
	}
	if (veh->m_pVehicle
		&& veh->m_pVehicle->m_pVehicleInfo
		&& veh->m_pVehicle->m_pVehicleInfo->malfunctionArmorLevel
		&& veh->m_pVehicle->m_pVehicleInfo->armor)
	{
		float perc = (float)veh->m_pVehicle->m_pVehicleInfo->malfunctionArmorLevel / (float)veh->m_pVehicle->
			m_pVehicleInfo->armor;
		if (perc > 0.99f)
		{
			perc = 0.99f;
		}
		lightDamagePoint = ceil(deathPoint * perc * 0.25f);
		heavyDamagePoint = ceil(deathPoint * perc);
	}
	else
	{
		heavyDamagePoint = ceil(deathPoint * 0.66f);
		lightDamagePoint = ceil(deathPoint * 0.14f);
	}

	if (veh->locationDamage[impactDir] >= deathPoint)
	{
		//destroyed
		G_SetVehDamageFlags(veh, impactDir, 3);
	}
	else if (veh->locationDamage[impactDir] <= lightDamagePoint)
	{
		//light only
		G_SetVehDamageFlags(veh, impactDir, 1);
	}
	else if (veh->locationDamage[impactDir] <= heavyDamagePoint)
	{
		//heavy only
		G_SetVehDamageFlags(veh, impactDir, 2);
	}
}

qboolean G_FlyVehicleDestroySurface(gentity_t* veh, const int surface)
{
	char* surfName[4] = { 0 }; //up to 4 surfs at once
	int numSurfs = 0;
	int smashedBits = 0;

	if (surface == -1)
	{
		//not valid?
		return qfalse;
	}

	switch (surface)
	{
	case SHIPSURF_FRONT: //break the nose off
		surfName[0] = "nose";

		smashedBits = SHIPSURF_BROKEN_G;

		numSurfs = 1;
		break;
	case SHIPSURF_BACK: //break both the bottom wings off for a backward impact I guess
		surfName[0] = "r_wing2";
		surfName[1] = "l_wing2";

		//get rid of the landing gear
		surfName[2] = "r_gear";
		surfName[3] = "l_gear";

		smashedBits = SHIPSURF_BROKEN_A | SHIPSURF_BROKEN_B | SHIPSURF_BROKEN_D | SHIPSURF_BROKEN_F;

		numSurfs = 4;
		break;
	case SHIPSURF_RIGHT: //break both right wings off
		surfName[0] = "r_wing1";
		surfName[1] = "r_wing2";

		//get rid of the landing gear
		surfName[2] = "r_gear";

		smashedBits = SHIPSURF_BROKEN_B | SHIPSURF_BROKEN_E | SHIPSURF_BROKEN_F;

		numSurfs = 3;
		break;
	case SHIPSURF_LEFT: //break both left wings off
		surfName[0] = "l_wing1";
		surfName[1] = "l_wing2";

		//get rid of the landing gear
		surfName[2] = "l_gear";

		smashedBits = SHIPSURF_BROKEN_A | SHIPSURF_BROKEN_C | SHIPSURF_BROKEN_D;

		numSurfs = 3;
		break;
	default:
		break;
	}

	if (numSurfs < 1)
	{
		//didn't get any valid surfs..
		return qfalse;
	}

	while (numSurfs > 0)
	{
		//use my silly system of automatically managing surf status on both client and server
		numSurfs--;
		NPC_SetSurfaceOnOff(veh, surfName[numSurfs], TURN_OFF);
	}

	if (!veh->m_pVehicle->m_iRemovedSurfaces)
	{
		//first time something got blown off
		if (veh->m_pVehicle->m_pPilot)
		{
			//make the pilot scream to his death
			G_EntitySound((gentity_t*)veh->m_pVehicle->m_pPilot, CHAN_VOICE, G_SoundIndex("*falling1.wav"));
		}
	}
	//so we can check what's broken
	veh->m_pVehicle->m_iRemovedSurfaces |= smashedBits;

	//do some explosive damage, but don't damage this ship with it
	g_radius_damage(veh->client->ps.origin, veh, 100, 500, veh, NULL, MOD_VEH_EXPLOSION);

	//when spiraling to your death, do the electical shader
	veh->client->ps.electrifyTime = level.time + 10000;

	return qtrue;
}

void G_FlyVehicleSurfaceDestruction(gentity_t* veh, const trace_t* trace, const int magnitude, const qboolean force)
{
	int death_point = -1;
	qboolean already_rebroken = qfalse;

	if (!veh->ghoul2 || !veh->m_pVehicle)
	{
		//no g2 instance.. or no vehicle instance
		return;
	}

	int impact_dir = G_FlyVehicleImpactDir(veh, trace);

anotherImpact:
	if (impact_dir == -1)
	{
		//not valid?
		return;
	}

	veh->locationDamage[impact_dir] += magnitude * 7;

	switch (impact_dir)
	{
	case SHIPSURF_FRONT:
		death_point = veh->m_pVehicle->m_pVehicleInfo->health_front;
		break;
	case SHIPSURF_BACK:
		death_point = veh->m_pVehicle->m_pVehicleInfo->health_back;
		break;
	case SHIPSURF_RIGHT:
		death_point = veh->m_pVehicle->m_pVehicleInfo->health_right;
		break;
	case SHIPSURF_LEFT:
		death_point = veh->m_pVehicle->m_pVehicleInfo->health_left;
		break;
	default:
		break;
	}

	if (death_point != -1)
	{
		//got a valid health value
		if (force && veh->locationDamage[impact_dir] < death_point)
		{
			//force that surf to be destroyed
			veh->locationDamage[impact_dir] = death_point;
		}
		if (veh->locationDamage[impact_dir] >= death_point)
		{
			//do it
			if (G_FlyVehicleDestroySurface(veh, impact_dir))
			{
				//actually took off a surface
				G_VehicleSetDamageLocFlags(veh, impact_dir, death_point);
			}
		}
		else
		{
			G_VehicleSetDamageLocFlags(veh, impact_dir, death_point);
		}
	}

	if (!already_rebroken)
	{
		const int second_impact = G_FlyVehicleImpactDir(veh, trace);
		if (impact_dir != second_impact)
		{
			//can break off another piece in this same impact.. but only break off up to 2 at once
			already_rebroken = qtrue;
			impact_dir = second_impact;
			goto anotherImpact;
		}
	}
}

void G_VehUpdateShields(const gentity_t* targ)
{
	if (!targ || !targ->client
		|| !targ->m_pVehicle || !targ->m_pVehicle->m_pVehicleInfo)
	{
		return;
	}
	if (targ->m_pVehicle->m_pVehicleInfo->shields <= 0)
	{
		//doesn't have shields, so don't have to send it
		return;
	}
	targ->client->ps.activeForcePass = floor(
		(float)targ->m_pVehicle->m_iShields / (float)targ->m_pVehicle->m_pVehicleInfo->shields * 10.0f);
}

// Set the parent entity of this Vehicle NPC.
static void _SetParent(Vehicle_t* p_veh, bgEntity_t* pParentEntity) { p_veh->m_pParentEntity = pParentEntity; }

// Add a pilot to the vehicle.
static void SetPilot(Vehicle_t* p_veh, bgEntity_t* pPilot) { p_veh->m_pPilot = pPilot; }

// Add a passenger to the vehicle (false if we're full).
static qboolean AddPassenger(Vehicle_t* p_veh) { return qfalse; }

// Whether this vehicle is currently inhabited (by anyone) or not.
static qboolean Inhabited(const Vehicle_t* p_veh) { return p_veh->m_pPilot || p_veh->m_iNumPassengers ? qtrue : qfalse; }

// Setup the shared functions (one's that all vehicles would generally use).
void G_SetSharedVehicleFunctions(vehicleInfo_t* pVehInfo)
{
	//	pVehInfo->AnimateVehicle				=		AnimateVehicle;
	//	pVehInfo->AnimateRiders					=		AnimateRiders;
	pVehInfo->ValidateBoard = ValidateBoard;
	pVehInfo->SetParent = _SetParent;
	pVehInfo->SetPilot = SetPilot;
	pVehInfo->AddPassenger = AddPassenger;
	pVehInfo->Animate = Animate;
	pVehInfo->Board = Board;
	pVehInfo->Eject = Eject;
	pVehInfo->EjectAll = EjectAll;
	pVehInfo->StartDeathDelay = StartDeathDelay;
	pVehInfo->DeathUpdate = DeathUpdate;
	pVehInfo->RegisterAssets = RegisterAssets;
	pVehInfo->Initialize = Initialize;
	pVehInfo->Update = Update;
	pVehInfo->UpdateRider = UpdateRider;
	//	pVehInfo->ProcessMoveCommands			=		ProcessMoveCommands;
	//	pVehInfo->ProcessOrientCommands			=		ProcessOrientCommands;
	pVehInfo->AttachRiders = AttachRiders;
	pVehInfo->Ghost = Ghost;
	pVehInfo->UnGhost = UnGhost;
	pVehInfo->Inhabited = Inhabited;
}

// (2026-10-13) developer test, sv_cheats 1 only (the fighter control tests: a map's fighters sit on the ground or far
// away): "fightertest <vehicle> [height]" moves client 0 up into open air and spawns the vehicle there, then (once the
// vehicle has begun, a frame later) "fightertest board" puts client 0 into the nearest empty vehicle. Not for normal play.
extern gentity_t* NPC_SpawnType(const gentity_t* ent, const char* npc_type, const char* targetname, qboolean isVehicle);
extern void NPC_Begin(gentity_t* ent);

// (2026-10-13) fightertest: the most open spot near the player (room around a ship, well clear of the ground)
static void G_FighterTestOpenAir(const gentity_t* player, const float height, vec3_t out)
{
	static vec3_t boxMins = { -400.0f, -400.0f, -150.0f };
	static vec3_t boxMaxs = { 400.0f, 400.0f, 150.0f };
	static const vec3_t dirs[6] = { { 1, 0, 0 },{ -1, 0, 0 },{ 0, 1, 0 },{ 0, -1, 0 },{ 0, 0, 1 },{ 0, 0, -1 } };
	float bestScore = -1.0f;

	VectorCopy(player->client->ps.origin, out);
	for (int iz = 0; iz <= 4; iz++)
	{
		for (int ix = -4; ix <= 4; ix++)
		{
			for (int iy = -4; iy <= 4; iy++)
			{
				vec3_t p = { 0 };
				trace_t tr = { 0 };
				float score = 0.0f;
				qboolean ok = qtrue;

				VectorSet(p, player->client->ps.origin[0] + ix * 1024.0f, player->client->ps.origin[1] + iy * 1024.0f,
					player->client->ps.origin[2] + iz * height * 0.25f);
				trap->Trace(&tr, p, boxMins, boxMaxs, p, ENTITYNUM_NONE, MASK_NPCSOLID, qfalse, 0, 0);
				if (tr.startsolid || tr.allsolid)
				{
					continue;
				}
				for (int d = 0; d < 6 && ok; d++)
				{
					vec3_t end = { 0 };
					VectorMA(p, 4096.0f, dirs[d], end);
					trap->Trace(&tr, p, boxMins, boxMaxs, end, ENTITYNUM_NONE, MASK_NPCSOLID, qfalse, 0, 0);
					score += tr.fraction;
					if (d == 5 && tr.fraction * 4096.0f < 500.0f)
					{
						//too near the ground (it would land)
						ok = qfalse;
					}
				}
				if (ok && score > bestScore)
				{
					bestScore = score;
					VectorCopy(p, out);
				}
			}
		}
	}
}

void G_FighterTest_f(void)
{
	char vehName[MAX_QPATH] = { 0 };
	char arg[32] = { 0 };
	gentity_t* player = &g_entities[0];
	vec3_t top = { 0 };
	float height = 1024.0f;

	if (!trap->Cvar_VariableIntegerValue("sv_cheats"))
	{
		trap->Print("fightertest: needs sv_cheats 1\n");
		return;
	}
	if (trap->Argc() < 2)
	{
		trap->Print("usage: fightertest <vehicle> [height, default 1024], then fightertest board\n");
		return;
	}
	if (!player->inuse || !player->client || player->health <= 0 || player->client->ps.m_iVehicleNum)
	{
		trap->Print("fightertest: client 0 must be alive and on foot\n");
		return;
	}
	trap->Argv(1, vehName, sizeof vehName);

	if (!Q_stricmp(vehName, "board"))
	{
		gentity_t* best = NULL;
		float bestDist = 0.0f;

		for (int i = MAX_CLIENTS; i < level.num_entities; i++)
		{
			gentity_t* e = &g_entities[i];
			vec3_t d = { 0 };

			if (!e->inuse || !e->client || !e->m_pVehicle || !e->m_pVehicle->m_pVehicleInfo || e->m_pVehicle->m_pPilot
				|| e->health <= 0 || e->think == NPC_Begin)
			{
				continue;
			}
			VectorSubtract(e->r.currentOrigin, player->r.currentOrigin, d);
			if (!best || VectorLengthSquared(d) < bestDist)
			{
				best = e;
				bestDist = VectorLengthSquared(d);
			}
		}
		if (!best || !best->m_pVehicle->m_pVehicleInfo->Board(best->m_pVehicle, (bgEntity_t*)player))
		{
			trap->Print("fightertest: no vehicle to board\n");
			return;
		}
		{
			//aim level, along the ship (not into the ground)
			vec3_t levelAim = { 0.0f, 0.0f, 0.0f };
			levelAim[YAW] = best->client->ps.viewangles[YAW];
			SetClientViewAngle(player, levelAim);
		}
		if (best->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//already flying
			best->client->ps.speed = best->m_pVehicle->m_pVehicleInfo->speedIdle;
			//level (an empty ship noses down as it falls), no tumble, no fall
			best->m_pVehicle->m_vOrientation[PITCH] = best->m_pVehicle->m_vOrientation[ROLL] = 0.0f;
			VectorClear(best->m_pVehicle->m_vFullAngleVelocity);
			VectorClear(best->client->ps.velocity);
			//a test ship: walls and the ground do not wreck it
			best->flags |= FL_GODMODE;
		}
		trap->Print("fightertest: client 0 in %s (entity %d) at %.0f %.0f %.0f\n", best->m_pVehicle->m_pVehicleInfo->name,
			best->s.number, best->r.currentOrigin[0], best->r.currentOrigin[1], best->r.currentOrigin[2]);
		return;
	}

	//a test script may send the command more than once: one ship a second
	static int lastSpawnTime = -1000;
	if (level.time >= lastSpawnTime && level.time - lastSpawnTime < 1000)
	{
		return;
	}
	lastSpawnTime = level.time;

	if (trap->Argc() > 2)
	{
		trap->Argv(2, arg, sizeof arg);
		height = atof(arg);
	}

	//to the most open spot near by, up to height higher
	G_FighterTestOpenAir(player, height, top);
	G_SetOrigin(player, top);
	VectorCopy(top, player->client->ps.origin);
	VectorClear(player->client->ps.velocity);
	trap->LinkEntity((sharedEntity_t*)player);

	const gentity_t* veh = NPC_SpawnType(player, vehName, NULL, qtrue);
	if (!veh)
	{
		trap->Print("fightertest: could not spawn vehicle %s\n", vehName);
		return;
	}
	{
		//step back out of the ship (a ship that runs into the pilot standing in it gets wrecked)
		vec3_t yawOnly = { 0.0f, 0.0f, 0.0f };
		vec3_t fwd = { 0 };
		yawOnly[YAW] = player->client->ps.viewangles[YAW];
		AngleVectors(yawOnly, fwd, NULL, NULL);
		VectorMA(top, -700.0f, fwd, top);
		G_SetOrigin(player, top);
		VectorCopy(top, player->client->ps.origin);
		trap->LinkEntity((sharedEntity_t*)player);
	}
	trap->Print("fightertest: spawned %s (entity %d) at %.0f %.0f %.0f; now fightertest board\n", vehName, veh->s.number,
		veh->r.currentOrigin[0], veh->r.currentOrigin[1], veh->r.currentOrigin[2]);
}
#endif
