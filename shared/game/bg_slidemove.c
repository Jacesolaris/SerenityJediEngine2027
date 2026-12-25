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

#ifdef SP_GAME
#include "game/common_headers.h"
#endif
// bg_slidemove.c -- part of bg_pmove functionality
// game and cgame, NOT ui

#include "qcommon/q_shared.h"
#include "game/bg_public.h"
#include "game/bg_local.h"

#ifdef SP_GAME
#include "game/g_vehicles.h"

extern qboolean PM_ClientImpact(const trace_t* trace, qboolean damageSelf);
extern qboolean PM_ControlledByPlayer();
extern qboolean PM_InReboundHold(int anim);
extern cvar_t* g_stepSlideFix;

/*
==================
PM_SlideMove

Returns qtrue if the velocity was clipped in some way
==================
*/
constexpr auto MAX_CLIP_PLANES = 5;
extern qboolean PM_GroundSlideOkay(float z_normal);
extern qboolean PM_InSpecialJump(int anim);

qboolean PM_SlideMove(const float gravity)
{
	int bumpcount = 0;
	int numplanes = 0;
	vec3_t normal = {}, planes[MAX_CLIP_PLANES]{};
	vec3_t primal_velocity = {};
	int i = 0;
	trace_t trace;
	vec3_t end_velocity = {};
	qboolean damageSelf = qfalse;
	int slideMoveContents = pm->tracemask;

	if (pm->ps->clientNum >= MAX_CLIENTS
		&& !PM_ControlledByPlayer())
	{
		//a non-player client, not an NPC under player control
		if (pml.walking //walking on the ground
			|| pm->ps->groundEntityNum != ENTITYNUM_NONE //in air
			&& PM_InSpecialJump(pm->ps->legsAnim) //in a special jump
			&& !(pm->ps->eFlags & EF_FORCE_GRIPPED) //not being gripped
			&& !(pm->ps->eFlags & EF_FORCE_GRASPED) //not being gripped
			&& !(pm->ps->pm_flags & PMF_TIME_KNOCKBACK)
			&& pm->gent
			&& pm->gent->forcePushTime < level.time) //not being pushed
		{
			//
			// If we're a vehicle, ignore this if we're being driven
			if (!pm->gent //not an game ent
				|| !pm->gent->client //not a client
				|| pm->gent->client->NPC_class != CLASS_VEHICLE //not a vehicle
				|| !pm->gent->m_pVehicle //no vehicle
				|| !pm->gent->m_pVehicle->m_pPilot //no pilot
				|| pm->gent->m_pVehicle->m_pPilot->s.number >= MAX_CLIENTS) //pilot is not the player
			{
				//then treat do not enter brushes as SOLID
				slideMoveContents |= CONTENTS_BOTCLIP;
			}
		}
	}

	constexpr int numbumps = 4;
#else
#ifdef _GAME
#include "game/g_local.h"
#define SFB_STARTINSOLID 128 // an NPC's spawnflag (as b_local.h)
#elif _CGAME
#include "cgame/cg_local.h"
#elif UI_BUILD
#include "ui/ui_local.h"
#endif

/*

input: origin, velocity, bounds, groundPlane, trace function

output: origin, velocity, impacts, stairup boolean

*/

//do vehicle impact stuff
// slight rearrangement by BTO (VV) so that we only have one namespace include
#ifdef _GAME
extern void G_FlyVehicleSurfaceDestruction(gentity_t* veh, const trace_t* trace, int magnitude, qboolean force); //g_vehicle.c
extern qboolean G_CanBeEnemy(const gentity_t* self, const gentity_t* enemy); //w_saber.c
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock); //g_combat.c
#endif

extern qboolean BG_UnrestrainedPitchRoll(const playerState_t* ps, const Vehicle_t* p_veh);

extern bgEntity_t* pm_entSelf;
extern bgEntity_t* pm_entVeh;

//vehicle impact stuff continued...
#ifdef _GAME
extern qboolean FighterIsLanded(const Vehicle_t* p_veh, const playerState_t* parent_ps);
extern void G_DamageFromKiller(gentity_t* pEnt, const gentity_t* pVehEnt, gentity_t* attacker, vec3_t org, int damage,
	int dflags, int mod);
#endif

#define MAX_IMPACT_TURN_ANGLE 45.0f

static void PM_VehicleImpact(bgEntity_t* pEnt, trace_t* trace)
{
	// ------------------------------------------------------------
	// SAFETY GUARDS
	// ------------------------------------------------------------
	if (!pEnt || !pEnt->m_pVehicle)
	{
		// No vehicle instance to process
		return;
	}

	Vehicle_t* p_self_veh = pEnt->m_pVehicle;

	// If somehow called with no trace, we cannot resolve impact data
	if (!trace)
	{
		return;
	}

	// Impact magnitude based on current velocity and vehicle mass
	float magnitude = VectorLength(pm->ps->velocity) * p_self_veh->m_pVehicleInfo->mass / 50.0f;

	qboolean force_surf_destruction = qfalse;

#ifdef _GAME
	// Entity we hit (may be world, mover, player, NPC, missile, etc.)
	gentity_t* hitEnt = &g_entities[trace->entityNum];

	// ------------------------------------------------------------
	// EARLY OUT: IGNORE SELF‑MISSILES / INVALID HIT
	// ------------------------------------------------------------
	if (!hitEnt ||
		(p_self_veh && p_self_veh->m_pPilot &&
			hitEnt &&
			hitEnt->s.eType == ET_MISSILE &&
			hitEnt->inuse &&
			hitEnt->r.ownerNum == p_self_veh->m_pPilot->s.number))
	{
		// No valid impact, or we hit our own missile
		return;
	}

	// ------------------------------------------------------------
	// DEATH SPIRAL: VEHICLE ALREADY LOSING SURFACES
	// ------------------------------------------------------------
	if (p_self_veh->m_iRemovedSurfaces)
	{
		// Spiralling to our deaths, explode on any solid impact
		if (hitEnt->s.NPC_class == CLASS_VEHICLE)
		{
			// Hit another vehicle, explode; credit whoever put us in this state
			G_DamageFromKiller((gentity_t*)pEnt,
				(gentity_t*)p_self_veh->m_pParentEntity,
				hitEnt,
				pm->ps->origin,
				999999,
				DAMAGE_NO_ARMOR,
				MOD_COLLISION);
			return;
		}

		if (!VectorCompare(trace->plane.normal, vec3_origin) &&
			(trace->entityNum == ENTITYNUM_WORLD || hitEnt->r.bmodel))
		{
			// Valid hit plane and solid brush
			vec3_t moveDir = { 0 };
			VectorCopy(pm->ps->velocity, moveDir);
			VectorNormalize(moveDir);

			const float impactDot = DotProduct(moveDir, trace->plane.normal);

			if (impactDot <= -0.7f)
			{
				// Hit rather head‑on and hard: just die now
				G_DamageFromKiller((gentity_t*)pEnt,
					(gentity_t*)p_self_veh->m_pParentEntity,
					hitEnt,
					pm->ps->origin,
					999999,
					DAMAGE_NO_ARMOR,
					MOD_FALLING);
				return;
			}
		}
	}

	// ------------------------------------------------------------
	// SPECIAL CASE: func_rotating WITH IMPACT FLAG
	// ------------------------------------------------------------
	if (trace->entityNum < ENTITYNUM_WORLD &&
		hitEnt->s.eType == ET_MOVER &&
		hitEnt->s.apos.trType != TR_STATIONARY && // rotating
		(hitEnt->spawnflags & 16) &&              // IMPACT
		Q_stricmp("func_rotating", hitEnt->classname) == 0)
	{
		// Hit a func_rotating that destroys anything it touches
		force_surf_destruction = qtrue;
	}
	else if (fabs(pm->ps->velocity[0]) + fabs(pm->ps->velocity[1]) < 100.0f &&
		pm->ps->velocity[2] > -100.0f)
#elif defined(_CGAME)
	if (fabs(pm->ps->velocity[0]) + fabs(pm->ps->velocity[1]) < 100.0f &&
		pm->ps->velocity[2] > -100.0f)
#endif
	{
		// --------------------------------------------------------
		// SOFT LANDING CASE
		// --------------------------------------------------------
#ifdef _GAME
		if (hitEnt &&
			(hitEnt->s.eType == ET_PLAYER || hitEnt->s.eType == ET_NPC) &&
			p_self_veh->m_pVehicleInfo->type == VH_FIGHTER)
		{
			// Fighters always smack players/NPCs even on soft landings
		}
		else
#endif
		{
			// Normal soft landing, no impact handling
			return;
		}
	}

	// ------------------------------------------------------------
	// HIGH‑IMPACT OR FORCED SURFACE DESTRUCTION
	// ------------------------------------------------------------
	if (p_self_veh &&
		(p_self_veh->m_pVehicleInfo->type == VH_SPEEDER ||
			p_self_veh->m_pVehicleInfo->type == VH_FIGHTER) &&
		(magnitude >= 100.0f || force_surf_destruction == qtrue))
	{
		if (pEnt->m_pVehicle->m_iHitDebounce < pm->cmd.serverTime ||
			force_surf_destruction == qtrue)
		{
#ifdef _CGAME
			bgEntity_t* hitEnt;
#endif
			vec3_t vehUp = { 0 };

#ifdef _GAME
			qboolean noDamage = qfalse;
#endif

			// ----------------------------------------------------
			// BOUNCE / TURN LOGIC ON IMPACT
			// ----------------------------------------------------
			if (trace && !p_self_veh->m_iRemovedSurfaces && force_surf_destruction == qfalse)
			{
				qboolean turnFromImpact = qfalse;
				qboolean turnHitEnt = qfalse;
				float l = pm->ps->speed * 0.5f;
				vec3_t bounceDir = { 0 };

#ifdef _CGAME
				bgEntity_t* hitEnt = PM_BGEntForNum(trace->entityNum);
#endif

				// Bounce off brush surfaces
				if ((trace->entityNum == ENTITYNUM_WORLD ||
					hitEnt->s.solid == SOLID_BMODEL) &&
					!VectorCompare(trace->plane.normal, vec3_origin))
				{
					if (p_self_veh->m_pVehicleInfo->type == VH_SPEEDER)
					{
						// (2026-12-14) not when it comes down on a floor it can drive on (DH: "every time I land I brake"): the
						// cut to speed * frametime all but stopped a swoop after every jump or bump; walls and steep slopes still do
						const float floor_normal = p_self_veh->m_pVehicleInfo->maxSlope > 0.0f
							? p_self_veh->m_pVehicleInfo->maxSlope
							: MIN_WALK_NORMAL;
						if (trace->plane.normal[2] < floor_normal)
						{
							pm->ps->speed *= pml.frametime;
						}
						VectorCopy(trace->plane.normal, bounceDir);
					}
					else if (trace->plane.normal[2] >= MIN_LANDING_SLOPE &&
						p_self_veh->m_LandTrace.fraction < 1.0f &&
						pm->ps->speed <= MIN_LANDING_SPEED)
					{
						// Flat enough to land, ground present, low speed: just land
						return;
					}
					else
					{
						if (p_self_veh->m_pVehicleInfo->type == VH_FIGHTER)
						{
							turnFromImpact = qtrue;
						}
						VectorCopy(trace->plane.normal, bounceDir);
					}
				}
				// Fighter‑vs‑fighter impact
				else if (p_self_veh->m_pVehicleInfo->type == VH_FIGHTER)
				{
#ifdef _CGAME
					bgEntity_t* hitEnt = PM_BGEntForNum(trace->entityNum);
#endif
					if (hitEnt->s.NPC_class == CLASS_VEHICLE &&
						hitEnt->m_pVehicle &&
						hitEnt->m_pVehicle->m_pVehicleInfo &&
						hitEnt->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
					{
						turnFromImpact = qtrue;
						turnHitEnt = qtrue;
#ifdef _GAME
						VectorSubtract(pm->ps->origin, hitEnt->r.currentOrigin, bounceDir);
#else
						VectorSubtract(pm->ps->origin, hitEnt->s.origin, bounceDir);
#endif
						VectorNormalize(bounceDir);
					}
				}

				if (turnFromImpact == qtrue)
				{
					// --------------------------------------------
					// BOUNCE AND TURN AWAY FROM IMPACT
					// --------------------------------------------
					vec3_t push_dir = { 0.0f, 0.0f, 0.0f };
					vec3_t turnAwayAngles = { 0 };
					vec3_t turnDelta = { 0 };
					vec3_t moveDir = { 0 };

					// Bounce impulse
					if (turnHitEnt == qfalse)
					{
						// Hit wall
						VectorScale(bounceDir,
							pm->ps->speed * 0.25f / p_self_veh->m_pVehicleInfo->mass,
							push_dir);
					}
					else
					{
						// Hit another fighter
#ifdef _GAME
						if (hitEnt->client)
						{
							VectorScale(bounceDir,
								(pm->ps->speed + hitEnt->client->ps.speed) * 0.5f,
								push_dir);
						}
						else
						{
							VectorScale(bounceDir,
								(pm->ps->speed + hitEnt->s.speed) * 0.5f,
								push_dir);
						}
#else
						VectorScale(bounceDir,
							(pm->ps->speed + hitEnt->s.speed) * 0.5f,
							bounceDir);
#endif
						VectorScale(push_dir, l / p_self_veh->m_pVehicleInfo->mass, push_dir);
						VectorScale(push_dir, 0.1f, push_dir);
					}

					VectorNormalize2(pm->ps->velocity, moveDir);

					float bounce_dot = DotProduct(moveDir, bounceDir) * -1.0f;
					if (bounce_dot < 0.1f)
					{
						bounce_dot = 0.1f;
					}

					VectorScale(push_dir, bounce_dot, push_dir);
					VectorAdd(pm->ps->velocity, push_dir, pm->ps->velocity);

					// Turn away from impact
					float turn_divider = p_self_veh->m_pVehicleInfo->mass / 400.0f;
					if (turnHitEnt == qtrue)
					{
						turn_divider *= 4.0f;
					}
					if (turn_divider < 0.5f)
					{
						turn_divider = 0.5f;
					}

					float turn_strength = magnitude / 2000.0f;
					if (turn_strength < 0.1f)
					{
						turn_strength = 0.1f;
					}
					else if (turn_strength > 2.0f)
					{
						turn_strength = 2.0f;
					}

					vectoangles(bounceDir, turnAwayAngles);
					AnglesSubtract(turnAwayAngles, p_self_veh->m_vOrientation, turnDelta);

					// Pitch
					if (bounceDir[2] != 0.0f)
					{
						float pitch_turn_strength = turn_strength * turnDelta[PITCH];
						if (pitch_turn_strength > MAX_IMPACT_TURN_ANGLE)
						{
							pitch_turn_strength = MAX_IMPACT_TURN_ANGLE;
						}
						else if (pitch_turn_strength < -MAX_IMPACT_TURN_ANGLE)
						{
							pitch_turn_strength = -MAX_IMPACT_TURN_ANGLE;
						}

						p_self_veh->m_vFullAngleVelocity[PITCH] = AngleNormalize180(
							p_self_veh->m_vOrientation[PITCH] +
							(pitch_turn_strength / turn_divider) * p_self_veh->m_fTimeModifier);
					}

					// Yaw (stored in ROLL slot for this system)
					if (bounceDir[0] != 0.0f || bounceDir[1] != 0.0f)
					{
						float yaw_turn_strength = turn_strength * turnDelta[YAW];
						if (yaw_turn_strength > MAX_IMPACT_TURN_ANGLE)
						{
							yaw_turn_strength = MAX_IMPACT_TURN_ANGLE;
						}
						else if (yaw_turn_strength < -MAX_IMPACT_TURN_ANGLE)
						{
							yaw_turn_strength = -MAX_IMPACT_TURN_ANGLE;
						}

						p_self_veh->m_vFullAngleVelocity[ROLL] = AngleNormalize180(
							p_self_veh->m_vOrientation[ROLL] -
							(yaw_turn_strength / turn_divider) * p_self_veh->m_fTimeModifier);
					}

#ifdef _GAME
					// ----------------------------------------
					// SERVER: TURN/PUSH THE OTHER VEHICLE TOO
					// ----------------------------------------
					if (turnHitEnt == qtrue &&
						hitEnt->client &&
						hitEnt->m_pVehicle &&
						hitEnt->m_pVehicle->m_pVehicleInfo &&
						!FighterIsLanded(hitEnt->m_pVehicle, &hitEnt->client->ps) &&
						!(hitEnt->spawnflags & 2))
					{
						l = hitEnt->client->ps.speed;

						// Flip bounceDir to push the other ship away
						VectorScale(bounceDir, -1.0f, bounceDir);

						// Bounce other ship
						VectorScale(bounceDir,
							(pm->ps->speed + l) * 0.5f,
							push_dir);
						VectorScale(push_dir,
							l * 0.5f / hitEnt->m_pVehicle->m_pVehicleInfo->mass,
							push_dir);

						VectorNormalize2(hitEnt->client->ps.velocity, moveDir);
						bounce_dot = DotProduct(moveDir, bounceDir) * -1.0f;
						if (bounce_dot < 0.1f)
						{
							bounce_dot = 0.1f;
						}
						VectorScale(push_dir, bounce_dot, push_dir);
						VectorAdd(hitEnt->client->ps.velocity, push_dir, hitEnt->client->ps.velocity);

						// Turn other ship
						turn_divider = hitEnt->m_pVehicle->m_pVehicleInfo->mass / 400.0f;
						if (turnHitEnt == qtrue)
						{
							turn_divider *= 4.0f;
						}
						if (turn_divider < 0.5f)
						{
							turn_divider = 0.5f;
						}

						vectoangles(bounceDir, turnAwayAngles);
						AnglesSubtract(turnAwayAngles, hitEnt->m_pVehicle->m_vOrientation, turnDelta);

						// Pitch
						if (bounceDir[2] != 0.0f)
						{
							float pitch_turn_strength = turn_strength * turnDelta[PITCH];
							if (pitch_turn_strength > MAX_IMPACT_TURN_ANGLE)
							{
								pitch_turn_strength = MAX_IMPACT_TURN_ANGLE;
							}
							else if (pitch_turn_strength < -MAX_IMPACT_TURN_ANGLE)
							{
								pitch_turn_strength = -MAX_IMPACT_TURN_ANGLE;
							}

							hitEnt->m_pVehicle->m_vFullAngleVelocity[PITCH] = AngleNormalize180(
								hitEnt->m_pVehicle->m_vOrientation[PITCH] +
								(pitch_turn_strength / turn_divider) * p_self_veh->m_fTimeModifier);
						}

						// Yaw (stored in ROLL)
						if (bounceDir[0] != 0.0f || bounceDir[1] != 0.0f)
						{
							float yaw_turn_strength = turn_strength * turnDelta[YAW];
							if (yaw_turn_strength > MAX_IMPACT_TURN_ANGLE)
							{
								yaw_turn_strength = MAX_IMPACT_TURN_ANGLE;
							}
							else if (yaw_turn_strength < -MAX_IMPACT_TURN_ANGLE)
							{
								yaw_turn_strength = -MAX_IMPACT_TURN_ANGLE;
							}

							hitEnt->m_pVehicle->m_vFullAngleVelocity[ROLL] = AngleNormalize180(
								hitEnt->m_pVehicle->m_vOrientation[ROLL] -
								(yaw_turn_strength / turn_divider) * p_self_veh->m_fTimeModifier);
						}
					}
#endif
				}
			}

#ifdef _GAME
			// ----------------------------------------------------
			// SERVER‑SIDE DAMAGE / FX / CRASH STATE
			// ----------------------------------------------------
			if (!hitEnt)
			{
				return;
			}

			AngleVectors(p_self_veh->m_vOrientation, NULL, NULL, vehUp);

			if (p_self_veh->m_pVehicleInfo->iImpactFX)
			{
				G_AddEvent((gentity_t*)pEnt, EV_PLAY_EFFECT_ID, p_self_veh->m_pVehicleInfo->iImpactFX);
			}

			pEnt->m_pVehicle->m_iHitDebounce = pm->cmd.serverTime + 200;
			magnitude /= p_self_veh->m_pVehicleInfo->toughness * 50.0f;

			if (hitEnt &&
				(hitEnt->s.eType != ET_TERRAIN ||
					!(hitEnt->spawnflags & 1) ||
					p_self_veh->m_pVehicleInfo->type == VH_FIGHTER))
			{
				// Terrain that doesn't want to damage vehicles is ignored,
				// except for fighters which always take impact damage.
				gentity_t* killer = NULL;

				if (p_self_veh->m_pVehicleInfo->type == VH_FIGHTER)
				{
					float mult = p_self_veh->m_vOrientation[PITCH] * 0.1f;
					if (mult < 1.0f)
					{
						mult = 1.0f;
					}

					if (hitEnt->inuse && hitEnt->takedamage)
					{
						// If the other guy takes damage, reduce our damage,
						// unless it's a vehicle, then increase it.
						if (hitEnt->s.eType == ET_NPC &&
							hitEnt->s.NPC_class == CLASS_VEHICLE &&
							hitEnt->m_pVehicle)
						{
							mult = 1.5f;
						}
						else
						{
							mult = 0.5f;
						}
					}

					magnitude *= mult;
				}

				p_self_veh->m_iLastImpactDmg = magnitude;

				if (hitEnt->s.eType == ET_MISSILE)
				{
					// Never do or take impact damage from a missile
					noDamage = qtrue;

					if ((hitEnt->s.eFlags & EF_JETPACK_ACTIVE) &&
						hitEnt->r.ownerNum < MAX_CLIENTS)
					{
						// Credit missile owner if we die from impact
						killer = &g_entities[hitEnt->r.ownerNum];
					}
				}

				if (noDamage == qfalse)
				{
					G_Damage((gentity_t*)pEnt,
						hitEnt,
						(killer != NULL) ? killer : hitEnt,
						NULL,
						pm->ps->origin,
						magnitude * 5.0f,
						DAMAGE_NO_ARMOR,
						(hitEnt->s.NPC_class == CLASS_VEHICLE) ? MOD_COLLISION : MOD_FALLING);
				}

				if (p_self_veh->m_pVehicleInfo->surfDestruction)
				{
					G_FlyVehicleSurfaceDestruction((gentity_t*)pEnt, trace, magnitude, force_surf_destruction);
				}

				p_self_veh->m_ulFlags |= VEH_CRASHING;
			}

			// ----------------------------------------------------
			// DAMAGE TO HIT ENTITY (PLAYER / NPC / VEHICLE)
			// ----------------------------------------------------
			if (hitEnt &&
				hitEnt->inuse &&
				hitEnt->takedamage)
			{
				float pmult = 1.0f;
				gentity_t* attackEnt = NULL;

				if ((hitEnt->s.eType == ET_PLAYER && hitEnt->s.number < MAX_CLIENTS) ||
					(hitEnt->s.eType == ET_NPC && hitEnt->s.NPC_class != CLASS_VEHICLE))
				{
					// Probably a humanoid or similar
					if (p_self_veh->m_pVehicleInfo->type == VH_FIGHTER)
					{
						pmult = 2000.0f;
					}
					else
					{
						pmult = 40.0f;
					}

					if (hitEnt->client &&
						BG_KnockDownable(&hitEnt->client->ps) &&
						G_CanBeEnemy((gentity_t*)pEnt, hitEnt))
					{
						// Smash and knock down, the same as SP (DoImpact, g_active.cpp): throw them along the
						// impact direction and play the SP knockdown and getup.
						vec3_t push_dir = { 0 };
						float push = VectorNormalize2(pm->ps->velocity, push_dir) / 50.0f;

						if (hitEnt->s.number < MAX_CLIENTS)
						{
							// If a player was hit don't make it so bad...
							push *= 0.5f;
						}

						hitEnt->client->ps.otherKiller = pEnt->s.number;
						hitEnt->client->ps.otherKillerTime = pm->cmd.serverTime + 5000;
						hitEnt->client->ps.otherKillerDebounceTime = pm->cmd.serverTime + 100;
						hitEnt->client->otherKillerMOD = MOD_COLLISION;
						hitEnt->client->otherKillerVehWeapon = 0;
						hitEnt->client->otherKillerWeaponType = WP_NONE;

						if (!(hitEnt->flags & FL_NO_KNOCKBACK))
						{
							G_Throw(hitEnt, push_dir, push);
						}
						G_Knockdown(hitEnt, (gentity_t*)pEnt, push_dir, push, qtrue);
					}
				}

				if (p_self_veh->m_pPilot)
				{
					attackEnt = (gentity_t*)p_self_veh->m_pPilot;
				}
				else
				{
					attackEnt = (gentity_t*)pEnt;
				}

				int finalD = (int)(magnitude * pmult);
				if (finalD < 1)
				{
					finalD = 1;
				}

				if (noDamage == qfalse)
				{
					G_Damage(hitEnt,
						attackEnt,
						attackEnt,
						NULL,
						pm->ps->origin,
						finalD,
						0,
						(hitEnt->s.NPC_class == CLASS_VEHICLE) ? MOD_COLLISION : MOD_FALLING);
				}
			}
#else
			// ----------------------------------------------------
			// CLIENT‑SIDE FX ONLY (PREDICTION)
			// ----------------------------------------------------
			hitEnt = PM_BGEntForNum(trace->entityNum);

			if (!hitEnt || hitEnt->s.owner != pEnt->s.number)
			{
				// Don't hit your own missiles
				AngleVectors(p_self_veh->m_vOrientation, NULL, NULL, vehUp);
				pEnt->m_pVehicle->m_iHitDebounce = pm->cmd.serverTime + 200;

				trap->FX_PlayEffectID(p_self_veh->m_pVehicleInfo->iImpactFX,
					pm->ps->origin,
					vehUp,
					-1,
					-1,
					qfalse);

				p_self_veh->m_ulFlags |= VEH_CRASHING;
			}
#endif
		}
	}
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
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_ATTACK2
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND
				|| pm->ps->legsAnim == BOTH_FORCELONGLEAP_LAND2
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
===============
qboolean PM_ClientImpact( trace_t *trace, qboolean damageSelf )

===============
*/
#ifdef _GAME
extern void Client_CheckImpactBBrush(gentity_t* self, gentity_t* other);
extern qboolean PM_CheckGrabWall(const trace_t* trace);

qboolean PM_ClientImpact(const trace_t* trace, qboolean damageSelf)
{
	const int otherEntityNum = trace->entityNum;

	if (!pm_entSelf)
	{
		return qfalse;
	}

	if (otherEntityNum >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}

	const gentity_t* traceEnt = &g_entities[otherEntityNum];

	if (VectorLength(pm->ps->velocity) >= 100 && pm_entSelf->s.NPC_class != CLASS_VEHICLE && pm->ps->lastOnGround + 100
		< level.time)
	{
		Client_CheckImpactBBrush((gentity_t*)pm_entSelf, &g_entities[otherEntityNum]);
		//DoImpact((gentity_t*)(pm_entSelf), &g_entities[otherEntityNum], damageSelf, trace);
	}

	if (!traceEnt
		|| !(traceEnt->r.contents & pm->tracemask))
	{
		//it's dead or not in my way anymore, don't clip against it
		return qtrue;
	}

	return qfalse;
}
#endif

/*
==================
PM_SlideMove

Returns qtrue if the velocity was clipped in some way
==================
*/
#define	MAX_CLIP_PLANES	5

qboolean PM_SlideMove(const qboolean gravity)
{
	int bumpcount = 0;
	int numplanes = 0;
	vec3_t normal = { 0 }, planes[MAX_CLIP_PLANES] = { 0 };
	vec3_t primal_velocity = { 0 };
	int i = 0;
	trace_t trace = { 0 };
	vec3_t end_velocity = { 0 };
#ifdef _GAME
	const qboolean damageSelf = qtrue;
#endif
	const int numbumps = 4;
#endif

	VectorCopy(pm->ps->velocity, primal_velocity);
	VectorCopy(pm->ps->velocity, end_velocity);

	if (gravity)
	{
#ifdef SP_GAME
		if (!(pm->ps->eFlags & EF_FORCE_GRIPPED) && !(pm->ps->eFlags & EF_FORCE_DRAINED) && !(pm->ps->eFlags &
			EF_FORCE_GRASPED))
		{
			end_velocity[2] -= pm->ps->gravity * pml.frametime * gravity;
		}
#else
		end_velocity[2] -= pm->ps->gravity * pml.frametime;
#endif
		pm->ps->velocity[2] = (pm->ps->velocity[2] + end_velocity[2]) * 0.5;
		primal_velocity[2] = end_velocity[2];
		if (pml.groundPlane)
		{
			if (PM_GroundSlideOkay(pml.groundTrace.plane.normal[2]))
			{
				// slide along the ground plane
				PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.plane.normal,
					pm->ps->velocity, OVERCLIP);
			}
		}
	}

	float time_left = pml.frametime;

	// never turn against the ground plane
	if (pml.groundPlane)
	{
		numplanes = 1;
		VectorCopy(pml.groundTrace.plane.normal, planes[0]);
		if (!PM_GroundSlideOkay(planes[0][2]))
		{
			planes[0][2] = 0;
			VectorNormalize(planes[0]);
		}
	}
	else
	{
		numplanes = 0;
	}

	// never turn against original velocity
	VectorNormalize2(pm->ps->velocity, planes[numplanes]);
	numplanes++;

	for (bumpcount = 0; bumpcount < numbumps; bumpcount++)
	{
		vec3_t end = { 0 };
		// calculate position we are trying to move to
		VectorMA(pm->ps->origin, time_left, pm->ps->velocity, end);

		// see if we can make it there
#ifdef SP_GAME
		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum, slideMoveContents,
			static_cast<EG2_Collision>(0), 0);
		if (trace.contents & CONTENTS_BOTCLIP
			&& slideMoveContents & CONTENTS_BOTCLIP)
		{
			//hit a do not enter brush
			if (trace.allsolid || trace.startsolid) //inside the botclip
			{
				//crap, we're in a do not enter brush, take it out for the remainder of the traces and re-trace this one right now without it
				slideMoveContents &= ~CONTENTS_BOTCLIP;
				pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum, slideMoveContents,
					static_cast<EG2_Collision>(0), 0);
			}
			else if (trace.plane.normal[2] > 0.0f)
			{
				//on top of a do not enter brush, it, just redo this one trace without it
				pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum,
					slideMoveContents & ~CONTENTS_BOTCLIP, static_cast<EG2_Collision>(0), 0);
			}
		}
#else
		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum, pm->tracemask);
#endif

		if (trace.allsolid)
		{
			// entity is completely trapped in another solid
			pm->ps->velocity[2] = 0; // don't build up falling damage, but allow sideways acceleration
			return qtrue;
		}

		if (trace.fraction > 0)
		{
			// actually covered some distance
			VectorCopy(trace.endpos, pm->ps->origin);
		}

		if (trace.fraction == 1)
		{
			break; // moved the entire distance
		}

		// save entity for contact
		PM_AddTouchEnt(trace.entityNum);

#ifdef SP_GAME
		//Hit it
		if (trace.surfaceFlags & SURF_NODAMAGE)
		{
			damageSelf = qfalse;
		}
		else if (trace.entityNum == ENTITYNUM_WORLD && trace.plane.normal[2] > 0.5f)
		{
			//if we land on the ground, let falling damage do it's thing itself, otherwise do impact damage
			damageSelf = qfalse;
		}
		else
		{
			damageSelf = qtrue;
		}

		if (PM_ClientImpact(&trace, damageSelf))
		{
			continue;
		}

		if (pm->gent->client &&
			pm->gent->client->NPC_class == CLASS_VEHICLE &&
			trace.plane.normal[2] < pm->gent->m_pVehicle->m_pVehicleInfo->maxSlope)
		{
			pm->ps->pm_flags |= PMF_BUMPED;
		}
#else
		if (pm->ps->clientNum >= MAX_CLIENTS)
		{
			bgEntity_t* pEnt = pm_entSelf;

			if (pEnt && pEnt->s.eType == ET_NPC && pEnt->s.NPC_class == CLASS_VEHICLE &&
				pEnt->m_pVehicle)
			{
				//do vehicle impact stuff then
				PM_VehicleImpact(pEnt, &trace);
			}
		}
#ifdef _GAME
		else
		{
			if (PM_ClientImpact(&trace, damageSelf))
			{
				continue;
			}
		}
#endif
#endif

		time_left -= time_left * trace.fraction;

		if (numplanes >= MAX_CLIP_PLANES)
		{
			// this shouldn't really happen
			VectorClear(pm->ps->velocity);
			return qtrue;
		}

		VectorCopy(trace.plane.normal, normal);

		if (!PM_GroundSlideOkay(normal[2]))
		{
			//wall-running
			//never push up off a sloped wall
			normal[2] = 0;
			VectorNormalize(normal);
		}

		//
		// if this is the same plane we hit before, nudge velocity
		// out along it, which fixes some epsilon issues with
		// non-axial planes
		//
		if (!(pm->ps->pm_flags & PMF_STUCK_TO_WALL))
		{
			//no sliding if stuck to wall!
			for (i = 0; i < numplanes; i++)
			{
#ifdef SP_GAME
				if (DotProduct(normal, planes[i]) > 0.99)
				{
#else
				if (VectorCompare(normal, planes[i]))
				{
#endif
					//DotProduct( normal, planes[i] ) > 0.99 ) {
					VectorAdd(normal, pm->ps->velocity, pm->ps->velocity);
					break;
				}
			}
			if (i < numplanes)
			{
				continue;
			}
		}
		VectorCopy(normal, planes[numplanes]);
		numplanes++;

		//
		// modify velocity so it parallels all of the clip planes
		//

		// find a plane that it enters
		for (i = 0; i < numplanes; i++)
		{
			vec3_t end_clip_velocity = { 0 };
			vec3_t clip_velocity = { 0 };
			const float into = DotProduct(pm->ps->velocity, planes[i]);
			if (into >= 0.1)
			{
				continue; // move doesn't interact with the plane
			}

			// see how hard we are hitting things
			if (-into > pml.impactSpeed)
			{
				pml.impactSpeed = -into;
			}

			// slide along the plane
			PM_ClipVelocity(pm->ps->velocity, planes[i], clip_velocity, OVERCLIP);

			// slide along the plane
			PM_ClipVelocity(end_velocity, planes[i], end_clip_velocity, OVERCLIP);

			// see if there is a second plane that the new move enters
			for (int j = 0; j < numplanes; j++)
			{
				vec3_t dir = { 0 };
				if (j == i)
				{
					continue;
				}
				if (DotProduct(clip_velocity, planes[j]) >= 0.1)
				{
					continue; // move doesn't interact with the plane
				}

				// try clipping the move to the plane
				PM_ClipVelocity(clip_velocity, planes[j], clip_velocity, OVERCLIP);
				PM_ClipVelocity(end_clip_velocity, planes[j], end_clip_velocity, OVERCLIP);

				// see if it goes back into the first clip plane
				if (DotProduct(clip_velocity, planes[i]) >= 0)
				{
					continue;
				}

				// slide the original velocity along the crease
				CrossProduct(planes[i], planes[j], dir);
				VectorNormalize(dir);
				float d = DotProduct(dir, pm->ps->velocity);
				VectorScale(dir, d, clip_velocity);

				CrossProduct(planes[i], planes[j], dir);
				VectorNormalize(dir);
				d = DotProduct(dir, end_velocity);
				VectorScale(dir, d, end_clip_velocity);

				// see if there is a third plane the the new move enters
				for (int k = 0; k < numplanes; k++)
				{
					if (k == i || k == j)
					{
						continue;
					}
					if (DotProduct(clip_velocity, planes[k]) >= 0.1)
					{
						continue; // move doesn't interact with the plane
					}

					// stop dead at a triple plane interaction
					VectorClear(pm->ps->velocity);
					return qtrue;
				}
			}

			// if we have fixed all interactions, try another move
			VectorCopy(clip_velocity, pm->ps->velocity);
			VectorCopy(end_clip_velocity, end_velocity);
			break;
		}
	}

	if (gravity)
	{
		VectorCopy(end_velocity, pm->ps->velocity);
	}

	// don't change velocity if in a timer (FIXME: is this correct?)
	if (pm->ps->pm_time)
	{
		VectorCopy(primal_velocity, pm->ps->velocity);
	}

#ifdef SP_GAME
	return static_cast<qboolean>(bumpcount != 0);
}

/*
==================
PM_StepSlideMove

==================
*/
void PM_StepSlideMove(float gravity)
{
#else
	return bumpcount != 0;
}

/*
==================
PM_StepSlideMove

==================
*/
void PM_StepSlideMove(qboolean gravity)
{
#endif
	vec3_t start_o = { 0 }, start_v = { 0 };
	vec3_t down_o = { 0 }, down_v = { 0 };
#ifdef SP_GAME
	vec3_t slideMove = {}, stepUpMove = {};
	trace_t trace;
#else
	trace_t trace = { 0 };
#endif
	vec3_t up = { 0 }, down = { 0 };
	qboolean /*cantStepUpFwd, */isGiant = qfalse;
#ifdef SP_GAME
	int stepSize = STEPSIZE;
#else
	qboolean stepSize = qfalse;
#endif

	VectorCopy(pm->ps->origin, start_o);
	VectorCopy(pm->ps->velocity, start_v);

	if (PM_InReboundHold(pm->ps->legsAnim))
	{
#ifdef SP_GAME
		gravity = 0.0f;
#else
		gravity = qfalse;
#endif
	}

	if (PM_SlideMove(gravity) == 0)
	{
		return; // we got exactly where we wanted to go first try
	} //else Bumped into something, see if we can step over it

#ifdef SP_GAME
	if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE && pm->gent->m_pVehicle->
		m_pVehicleInfo->hoverHeight > 0)
	{
		//Hovering vehicles don't do steps
		//FIXME: maybe make hovering vehicles go up steps, but not down them?
		return;
	}

	if (pm->gent
		&& pm->gent->client
		&& (pm->gent->client->NPC_class == CLASS_ATST || pm->gent->client->NPC_class == CLASS_RANCOR))
	{
		isGiant = qtrue;
		if (pm->gent->client->NPC_class == CLASS_RANCOR)
		{
			if (pm->gent->spawnflags & 1)
			{
				stepSize = 64; //hack for Mutant Rancor stepping
			}
			else
			{
				stepSize = 48; //hack for Rancor stepping
			}
		}
		else
		{
			stepSize = 70; //hack for AT-ST stepping, slightly taller than a standing stormtrooper
		}
	}
	else if (pm->maxs[2] <= 0)
	{
		//short little guys can't go up steps... FIXME: just make this a flag for certain NPCs- especially ones that roll?
		stepSize = 4;
	}

	//Q3Final addition...
	VectorCopy(start_o, down);
	down[2] -= stepSize;
	pm->trace(&trace, start_o, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask,
		static_cast<EG2_Collision>(0), 0);
#else
	const bgEntity_t* pEnt = pm_entSelf;

	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		if (pEnt && pEnt->s.NPC_class == CLASS_VEHICLE &&
			pEnt->m_pVehicle && pEnt->m_pVehicle->m_pVehicleInfo->hoverHeight > 0)
		{
			return;
		}
	}

	VectorCopy(start_o, down);
	down[2] -= STEPSIZE;
	pm->trace(&trace, start_o, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask);
#endif
	VectorSet(up, 0, 0, 1);
	// never step up when you still have up velocity
	if (pm->ps->velocity[2] > 0 && (trace.fraction == 1.0 ||
		DotProduct(trace.plane.normal, up) < 0.7))
	{
		return;
	}

#ifndef SP_GAME
#ifdef _GAME
	if (pm->ps->clientNum >= MAX_CLIENTS && pEnt && pEnt->s.eType == ET_NPC && pEnt->s.NPC_class != CLASS_VEHICLE
		&& pm->ps->pm_type != PM_DEAD && !pm->ps->velocity[0] && !pm->ps->velocity[1])
	{
		// (2026-12-23) as SP: a move that was stopped dead is over. The step up went on with it and lifted who only stood:
		// a rancor went up 56 units on the spot and fell down again. Not for bodies (their ragdoll leads them) and not for
		// vehicles, a client moves those itself as well
		return;
	}
#endif //_GAME

#endif
#ifdef SP_GAME
	if (!pm->ps->velocity[0] && !pm->ps->velocity[1])
	{
		//All our velocity was cancelled sliding
		return;
	}
#endif

	VectorCopy(pm->ps->origin, down_o);
	VectorCopy(pm->ps->velocity, down_v);

	VectorCopy(start_o, up);

#ifdef SP_GAME
	up[2] += stepSize;

	// test the player position if they were a stepheight higher

	pm->trace(&trace, start_o, pm->mins, pm->maxs, up, pm->ps->clientNum, pm->tracemask, static_cast<EG2_Collision>(0),
		0);
	if (trace.allsolid || trace.startsolid || trace.fraction == 0)
	{
#else
	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		// apply ground friction, even if on ladder
		if (pEnt &&
			(pEnt->s.NPC_class == CLASS_ATST ||
				pEnt->s.NPC_class == CLASS_VEHICLE && pEnt->m_pVehicle && pEnt->m_pVehicle->m_pVehicleInfo->type ==
				VH_WALKER))
		{
			//AT-STs can step high
			up[2] += 66.0f;
			isGiant = qtrue;
		}
		else if (pEnt && pEnt->s.NPC_class == CLASS_RANCOR)
		{
			//also can step up high
			up[2] += 64.0f;
			isGiant = qtrue;
		}
		else
		{
			up[2] += STEPSIZE;
		}
	}
	else
	{
#ifdef _GAME
		if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT || pEnt && pEnt->s.eType == ET_NPC)
		{
			// BOTs get off easy - for the sake of lower CPU usage (routing) and looking better in general...
			up[2] += STEPSIZE * 2;
		}
		else
		{
			up[2] += STEPSIZE;
		}
#else //!_GAME
		up[2] += STEPSIZE;
#endif //_GAME
	}

	// test the player position if they were a step height higher
	pm->trace(&trace, start_o, pm->mins, pm->maxs, up, pm->ps->clientNum, pm->tracemask);
	if (trace.allsolid)
	{
#endif
		if (pm->debugLevel)
		{
			Com_Printf("%i:bend can't step\n", c_pmove);
		}
		return; // can't step up
	}

#ifdef SP_GAME
	if (pm->debugLevel)
	{
		G_DebugLine(start_o, trace.endpos, 2000, 0xffffff);
	}
#else
#ifdef _GAME
	if (trace.startsolid && pm->ps->clientNum >= MAX_CLIENTS && pEnt && pEnt->s.eType == ET_NPC
		&& g_entities[pm->ps->clientNum].spawnflags & SFB_STARTINSOLID)
	{
		// (2026-12-22) as SP: one the map puts into a solid on purpose stays in it. The step up lifted him out of it:
		// md_toaj_jedi's Luke sat 16 units too high on his crate in the opening, his head out of the picture
		return;
	}
#endif //_GAME

	const float step_size = trace.endpos[2] - start_o[2];
#endif

	//===Another slidemove forward================================================================================
	// try slidemove from this position
	VectorCopy(trace.endpos, pm->ps->origin);
	VectorCopy(start_v, pm->ps->velocity);
	/*cantStepUpFwd = */
	PM_SlideMove(gravity);

#ifdef SP_GAME
	//===Another slidemove forward================================================================================

	if (pm->debugLevel)
	{
		G_DebugLine(trace.endpos, pm->ps->origin, 2000, 0xffffff);
	}
	//compare the initial slidemove and this slidemove from a step up position
	VectorSubtract(down_o, start_o, slideMove);
	VectorSubtract(trace.endpos, pm->ps->origin, stepUpMove);

	if (fabs(stepUpMove[0]) < 0.1 && fabs(stepUpMove[1]) < 0.1 && VectorLengthSquared(slideMove) >
		VectorLengthSquared(stepUpMove))
	{
		//slideMove was better, use it
		VectorCopy(down_o, pm->ps->origin);
		VectorCopy(down_v, pm->ps->velocity);
	}
	else
	{
		qboolean skipStep = qfalse;
		// push down the final amount
		VectorCopy(pm->ps->origin, down);
		down[2] -= stepSize;
		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask,
			static_cast<EG2_Collision>(0), 0);
		if (pm->debugLevel)
		{
			G_DebugLine(pm->ps->origin, trace.endpos, 2000, 0xffffff);
		}
		if (g_stepSlideFix->integer)
		{
#else
	// push down the final amount
	VectorCopy(pm->ps->origin, down);
	down[2] -= step_size;
	pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask);

	if (pm->stepSlideFix)
	{
#endif
			if (pm->ps->clientNum < MAX_CLIENTS
				&& trace.plane.normal[2] < MIN_WALK_NORMAL)
			{
				//normal players cannot step up slopes that are too steep to walk on!
				vec3_t stepVec = { 0 };
				//okay, the step up ends on a slope that it too steep to step up onto,
				//BUT:
				//If the step looks like this:
				//  (B)\__
				//        \_____(A)
				//Then it might still be okay, so we figure out the slope of the entire move
				//from (A) to (B) and if that slope is walk-upabble, then it's okay
				VectorSubtract(trace.endpos, down_o, stepVec);
				VectorNormalize(stepVec);
				if (stepVec[2] > 1.0f - MIN_WALK_NORMAL)
				{
#ifdef SP_GAME
					if (pm->debugLevel)
					{
						G_DebugLine(down_o, trace.endpos, 2000, 0x0000ff);
					}
					skipStep = qtrue;
				}
			}
		}

		if (!trace.allsolid
			&& !skipStep) //normal players cannot step up slopes that are too steep to walk on!
		{
			if (pm->ps->clientNum
				&& isGiant
				&& g_entities[trace.entityNum].client
				&& pm->gent
				&& pm->gent->client
				&& pm->gent->client->NPC_class == CLASS_RANCOR)
			{
				//Rancor don't step on clients
				if (g_stepSlideFix->integer)
				{
					VectorCopy(down_o, pm->ps->origin);
					VectorCopy(down_v, pm->ps->velocity);
				}
				else
				{
					VectorCopy(start_o, pm->ps->origin);
					VectorCopy(start_v, pm->ps->velocity);
				}
			}
			else if (pm->ps->clientNum
				&& isGiant
				&& g_entities[trace.entityNum].client
				&& g_entities[trace.entityNum].client->playerTeam == pm->gent->client->playerTeam)
			{
				//AT-ST's don't step up on allies
				if (g_stepSlideFix->integer)
				{
#else
				stepSize = qtrue;
			}
		}
	}

	if (!trace.allsolid
		&& !stepSize) //normal players cannot step up slopes that are too steep to walk on!
	{
		if (pm->ps->clientNum >= MAX_CLIENTS //NPC
			&& isGiant
			&& trace.entityNum < MAX_CLIENTS
			&& pEnt
			&& pEnt->s.NPC_class == CLASS_RANCOR)
		{
			//Rancor don't step on clients
			if (pm->stepSlideFix)
			{
#endif
					VectorCopy(down_o, pm->ps->origin);
					VectorCopy(down_v, pm->ps->velocity);
				}
				else
				{
					VectorCopy(start_o, pm->ps->origin);
					VectorCopy(start_v, pm->ps->velocity);
				}
			}
			else
			{
				VectorCopy(trace.endpos, pm->ps->origin);
#ifdef SP_GAME
				if (g_stepSlideFix->integer)
				{
#else
			if (pm->stepSlideFix)
			{
#endif
					if (trace.fraction < 1.0)
					{
						PM_ClipVelocity(pm->ps->velocity, trace.plane.normal, pm->ps->velocity, OVERCLIP);
					}
				}
			}
		}
		else
		{
#ifdef SP_GAME
			if (g_stepSlideFix->integer)
			{
#else
		if (pm->stepSlideFix)
		{
#endif
				VectorCopy(down_o, pm->ps->origin);
				VectorCopy(down_v, pm->ps->velocity);
			}
		}
#ifdef SP_GAME
		if (!g_stepSlideFix->integer)
		{
#else
	if (!pm->stepSlideFix)
	{
#endif
			if (trace.fraction < 1.0)
			{
				PM_ClipVelocity(pm->ps->velocity, trace.plane.normal, pm->ps->velocity, OVERCLIP);
			}
		}
#ifdef SP_GAME
	}
#endif

	/*
	if(cantStepUpFwd && pm->ps->origin[2] < start_o[2] + stepSize && pm->ps->origin[2] >= start_o[2])
	{//We bumped into something we could not step up
		pm->ps->pm_flags |= PMF_BLOCKED;
	}
	else
	{//We did step up, clear the bumped flag
	}
	*/
#if 0
	// if the down trace can trace back to the original position directly, don't step
	pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, start_o, pm->ps->clientNum, pm->tracemask);
	if (trace.fraction == 1.0) {
		// use the original move
		VectorCopy(down_o, pm->ps->origin);
		VectorCopy(down_v, pm->ps->velocity);
		if (pm->debugLevel) {
			Com_Printf("%i:bend\n", c_pmove);
		}
	}
	else
#endif
	{
		const float delta = pm->ps->origin[2] - start_o[2];
		if (delta > 2)
		{
			if (delta < 7)
			{
				PM_AddEvent(EV_STEP_4);
			}
			else if (delta < 11)
			{
				PM_AddEvent(EV_STEP_8);
			}
			else if (delta < 15)
			{
				PM_AddEvent(EV_STEP_12);
			}
			else
			{
				PM_AddEvent(EV_STEP_16);
			}
		}
		if (pm->debugLevel)
		{
			Com_Printf("%i:stepped\n", c_pmove);
		}
	}
}
