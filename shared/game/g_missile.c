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

#include "game/shr_names.h"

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

#include "game/g_local.h"
#include "game/g_things.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/wp_saber.h"
#include "game/bg_local.h"
#include "cgame/cg_local.h"
#include "game/b_local.h"

#ifdef _DEBUG
#include <float.h>
#endif //_DEBUG
#include <qcommon\q_shared.h>
#include "game/weapons.h"
#include <rd-common\mdx_format.h>
#include "game/ghoul2_shared.h"
#else
#include "game/w_saber.h"
#include "qcommon/q_shared.h"
#include "game/bg_vehicles.h"
#include "game/b_public.h"
#include <qcommon\q_math.h>
#include "game/bg_weapons.h"
#include "game/bg_public.h"
#endif
#include "game/g_public.h"
#ifdef SP_GAME
#include "game/statindex.h"
#endif
#include "game/anims.h"
#include "game/surfaceflags.h"
#include <string.h>
#ifdef SP_GAME
#include "game/ai.h"
#include "game/teams.h"
#include "game/hitlocs.h"
#include <qcommon\q_color.h>
#include "game/g_shared.h"
#include <cassert>
#include "game/b_public.h"
#endif
#include <qcommon\q_string.h>
#ifdef SP_GAME
#include <qcommon\q_math.h>
#include "game/bg_public.h"
#include "game/g_vehicles.h"
#else
#include "game/teams.h"
#endif
#include <qcommon\q_platform.h>

#ifdef SP_GAME
constexpr auto TASER_DAMAGE = 20;
extern cvar_t* g_DebugSaberCombat;
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold = 0.0f);
qboolean LogAccuracyHit(const gentity_t* target, const gentity_t* attacker);
#else
#include <qcommon\q_color.h>

#define	MISSILE_PRESTEP_TIME	50

#define TASER_DAMAGE			20

extern void laserTrapStick(gentity_t* ent, vec3_t endpos, vec3_t normal);
extern void Jedi_Decloak(gentity_t* self);
extern qboolean FighterIsLanded(const Vehicle_t* p_veh, const playerState_t* parent_ps);
extern void PM_AddBlockFatigue(playerState_t* ps, int fatigue);
extern float VectorDistance(vec3_t v1, vec3_t v2);
qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInReturn(int move);
extern qboolean wp_saber_block_non_random_missile(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern int WP_SaberMustBoltBlock(gentity_t* self, const gentity_t* atk, qboolean check_b_box_block, vec3_t point, int rSaberNum, int rBladeNum);
void wp_flechette_alt_blow(gentity_t* ent);
void wp_stasis_missile_blow(gentity_t* ent);
extern qboolean G_DoDodge(gentity_t* self, gentity_t* shooter, vec3_t dmg_origin, int hit_loc, int* dmg, int mod);
extern qboolean WP_DoingForcedAnimationForForcePowers(const gentity_t* self);
extern qboolean PM_RunningAnim(int anim);
vec3_t g_crosshairWorldCoord = { 0, 0, 0 };
#endif
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_SaberInReflect(int move);
extern qboolean PM_SaberInIdle(int move);
extern qboolean PM_SaberInAttack(int move);
extern qboolean PM_SaberInTransitionAny(int move);
extern qboolean PM_SaberInSpecialAttack(int anim);
#ifdef SP_GAME
extern qboolean WP_DoingForcedAnimationForForcePowers(const gentity_t* self);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern qboolean PM_SaberInStart(int move);
extern qboolean wp_saber_block_non_random_missile(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern int wp_saber_must_block(gentity_t* self, const gentity_t* atk, qboolean check_b_box_block, vec3_t point, int rSaberNum, int rBladeNum);
extern float VectorBlockDistance(vec3_t v1, vec3_t v2);
vec3_t g_crosshairWorldCoord = { 0, 0, 0 };
extern qboolean PM_RunningAnim(int anim);
#else
extern void CalcEntitySpot(const gentity_t* ent, spot_t spot, vec3_t point);
#endif
extern qboolean pm_walking_or_standing(const gentity_t* self);
#ifdef SP_GAME
extern void Jedi_Decloak(gentity_t* self);
extern void player_Decloak(gentity_t* self);
extern void PM_AddBlockFatigue(playerState_t* ps, int fatigue);
extern gentity_t* jedi_find_enemy_in_cone(const gentity_t* self, gentity_t* fallback, float minDot);
extern qboolean FighterIsLanded(const Vehicle_t* p_veh, const playerState_t* parent_ps);
extern qboolean WP_SaberBlockBolt(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
#else
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern float manual_npc_saberblocking(const gentity_t* defender);
#endif
extern qboolean WP_BrokenBoltBlockKnockBack(gentity_t* victim);
#ifndef SP_GAME
extern qboolean WP_BoltBlockVictimFatigued(gentity_t* victim);
extern qboolean WP_ComputerSaberistBlocking(const gentity_t* ent);
extern qboolean WP_SaberBouncedSaberDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberBlockBolt(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
void WP_HandleBoltBlock(gentity_t* bolt, gentity_t* blocker, trace_t* trace, vec3_t fwd);
#endif
extern int WP_SaberBlockCost(gentity_t* defender, const gentity_t* attacker, vec3_t hit_locs);
extern void WP_BlockPointsDrain(const gentity_t* self, int fatigue);
extern int WP_ClassBlockPointCost(const gentity_t* blocker, int cost, qboolean vs_blaster);
#ifdef SP_GAME
extern void CGCam_BlockShakeSP(float intensity, int duration);
extern void G_KnockOver(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
#else
extern void G_KnockOver(gentity_t* self, const gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
extern float manual_running_and_saberblocking(const gentity_t* defender);
#endif
extern qboolean WP_SaberFatiguedParryDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean PM_CrouchAnim(const int anim);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
extern qboolean PM_PainAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InKataAnim(const int anim);
#ifdef SP_GAME
extern qboolean PM_InCartwheel(int anim);
extern int G_PickPainAnim(const gentity_t* self, const vec3_t point, int hit_loc);
#else
extern int G_PickPainAnim(const gentity_t* self, vec3_t point, int hit_loc);
extern qboolean PM_InCartwheel(int anim);
#endif
extern qboolean PM_SaberInMassiveBounce(const int anim);

#ifdef SP_GAME
extern cvar_t* in_joystick;

//-------------------------------------------------------------------------
static void G_Missile_Bounce_Effect(const gentity_t* ent, vec3_t org, vec3_t dir, const qboolean hit_world)
{
#else
/*
 * Safety helper: validate entity index before indexing g_entities.
 * Prevents crashes if an entity's ownerNum is invalid/out of range.
 */
static gentity_t* G_GetEntitySafe(int idx)
{
	if (idx >= 0 && idx < MAX_GENTITIES)
	{
		return &g_entities[idx];
	}
	return NULL;
}

/*
================
G_ReflectMissile

  Reflect the missile roughly back at it's owner
================
*/

//////////////////// Boltblock new ////////////////////////////////

static void g_manual_block_missile(const gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	// Safety: validate pointers (bug fix)
	if (!ent || !missile)
	{
		return;
	}

	vec3_t bounce_dir = { 0 };

	// Save original speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	if (ent->client)
	{
		vec3_t missile_dir = { 0 };

		// Use blocker view direction
		AngleVectors(ent->client->ps.viewangles, missile_dir, NULL, NULL);

		// Project missile_dir onto forward
		VectorCopy(missile_dir, bounce_dir);
		VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
		VectorNormalize(bounce_dir);
	}
	else
	{
		// Fallback: use forward direction
		VectorCopy(forward, bounce_dir);
		VectorNormalize(bounce_dir);
	}

	// Add random slop
	for (int i = 0; i < 3; i++)
	{
		bounce_dir[i] += Q_flrand(-1.0f, 1.0f);
	}

	VectorNormalize(bounce_dir);

	// Reapply original speed
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

	// Update trajectory
	missile->s.pos.trTime = level.time;
	VectorCopy(missile->r.currentOrigin, missile->s.pos.trBase);

	// Transfer ownership (except sabers and G2 parts)
	if (missile->s.weapon != WP_SABER && missile->s.weapon != G2_MODEL_PART)
	{
		missile->r.ownerNum = ent->s.number;
	}

	// Stop homing on rockets
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		missile->think = NULL;
		missile->nextthink = 0;
	}
}

static void g_reflect_missile_to_attacker(const gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	vec3_t bounce_dir = { 0 };

	// Is the blocker the original owner?
	const qboolean is_owner = (missile->r.ownerNum == ent->s.number);

	// Preserve original speed
	float speed = VectorNormalize(missile->s.pos.trDelta);

	//
	// Determine base bounce direction
	//
	if (!is_owner &&
		missile->s.weapon != WP_SABER &&
		missile->s.weapon != G2_MODEL_PART)
	{
		// Bounce back toward the original shooter (safe lookup)
		gentity_t* origOwner = G_GetEntitySafe(missile->r.ownerNum);
		if (origOwner)
		{
			VectorSubtract(origOwner->r.currentOrigin,
				missile->r.currentOrigin,
				bounce_dir);
			VectorNormalize(bounce_dir);
		}
		else
		{
			// Fallback: push forward
			VectorCopy(forward, bounce_dir);
			VectorNormalize(bounce_dir);
		}
	}
	else if (is_owner)
	{
		// Push the missile away from the owner, with extra speed
		vec3_t missile_dir = { 0 };

		speed *= 1.5f;

		VectorSubtract(missile->r.currentOrigin,
			ent->r.currentOrigin,
			missile_dir);

		// Project current velocity onto missile_dir
		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
		VectorNormalize(bounce_dir);
	}
	else
	{
		// Default: push away from the defender
		vec3_t missile_dir = { 0 };

		VectorSubtract(ent->r.currentOrigin,
			missile->r.currentOrigin,
			missile_dir);

		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
		VectorNormalize(bounce_dir);
	}

	//
	// Add slop based on saber state
	//
	if (!PM_SaberInIdle(ent->client->ps.saberMove))
	{
		float min_slop = 0.0f, max_slop = 0.0f;

		if (PM_SaberInAttack(ent->client->ps.saberMove) ||
			PM_SaberInTransitionAny(ent->client->ps.saberMove) ||
			PM_SaberInSpecialAttack(ent->client->ps.torsoAnim) ||
			ent->client->ps.fd.blockPoints < BLOCKPOINTS_KNOCKAWAY)
		{
			// Moderately wild
			min_slop = -0.3f;
			max_slop = 0.3f;
		}
		else
		{
			// Mildly wild
			min_slop = -0.1f;
			max_slop = 0.1f;
		}

		for (int i = 0; i < 3; i++)
		{
			bounce_dir[i] += Q_flrand(min_slop, max_slop);
		}
	}

	//
	// Apply final velocity
	//
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

	missile->s.pos.trTime = level.time;
	VectorCopy(missile->r.currentOrigin, missile->s.pos.trBase);

	//
	// Transfer ownership unless it's a saber or model part
	//
	if (missile->s.weapon != WP_SABER &&
		missile->s.weapon != G2_MODEL_PART)
	{
		missile->r.ownerNum = ent->s.number;
	}

	//
	// Stop homing rockets
	//
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		missile->think = NULL;
		missile->nextthink = 0;
	}
}
static void (*stasis_missile_think[MAX_GENTITIES])(gentity_t* self);

static void G_Missile_Bounce_Effect(gentity_t* ent, vec3_t org, vec3_t dir, const qboolean hit_world)
{
#endif
	switch (ent->s.weapon)
	{
	case WP_BOWCASTER:
		if (hit_world)
		{
#ifdef SP_GAME
			G_PlayEffect("bowcaster/bounce_wall", org, dir);
		}
		else
		{
			G_PlayEffect("bowcaster/deflect", ent->currentOrigin, dir);
#else
			G_PlayEffectID(G_EffectIndex("bowcaster/bounce_wall"), org, dir);
		}
		else
		{
			G_PlayEffectID(G_EffectIndex("bowcaster/deflect"), ent->r.currentOrigin, dir);
#endif
		}
		break;
	case WP_BLASTER:
	case WP_BRYAR_PISTOL:
#ifdef SP_GAME
	case WP_SBD_PISTOL:
	case WP_BLASTER_PISTOL:
	case WP_JAWA:
	case WP_DROIDEKA:
		G_PlayEffect("blaster/deflect", ent->currentOrigin, dir);
#else
	case WP_BRYAR_OLD:
	case WP_DROIDEKA:
		G_PlayEffectID(G_EffectIndex("blaster/deflect"), ent->r.currentOrigin, dir);
#endif
		break;
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
#ifdef SP_GAME
		G_PlayEffect("repeater/deflectblock", ent->currentOrigin, dir);
#else
		G_PlayEffectID(G_EffectIndex("repeater/deflectblock"), ent->r.currentOrigin, dir);
#endif
		break;
	default:
	{
		gentity_t* tent = G_TempEntity(org, EV_GRENADE_BOUNCE);
#ifdef SP_GAME
		VectorCopy(dir, tent->pos1);
		tent->s.weapon = ent->s.weapon;
	}
	break;
	}
}

void G_MissileReflectEffect(const gentity_t* ent, vec3_t dir)
{
	switch (ent->s.weapon)
	{
	case WP_BOWCASTER:
		G_PlayEffect("bowcaster/deflect", ent->currentOrigin, dir);
		break;
	case WP_BLASTER:
	case WP_BRYAR_PISTOL:
	case WP_SBD_PISTOL:
	case WP_BLASTER_PISTOL:
	case WP_DROIDEKA:
		G_PlayEffect("blaster/deflect", ent->currentOrigin, dir);
		break;
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
		G_PlayEffect("repeater/deflectblock", ent->currentOrigin, dir);
		break;
	default:
		G_PlayEffect("blaster/deflect", ent->currentOrigin, dir);
		break;
	}

	if (ent->owner && !ent->owner->NPC)
	{
		CGCam_BlockShakeSP(0.45f, 100);
	}
}

static void G_MissileBounceBeskarEffect(const gentity_t* ent, vec3_t dir)
{
	G_PlayEffect("blaster/beskar_impact", ent->currentOrigin, dir);

	if (ent->owner && !ent->owner->NPC)
	{
		CGCam_BlockShakeSP(0.45f, 100);
	}
}

//-------------------------------------------------------------------------
static void g_missile_stick(gentity_t* missile, gentity_t* other, trace_t* tr)
{
	if (other->NPC || !Q_stricmp(other->classname, "misc_model_breakable"))
	{
		vec3_t velocity = {};

		const int hit_time = level.previousTime + (level.time - level.previousTime) * tr->fraction;

		EvaluateTrajectoryDelta(&missile->s.pos, hit_time, velocity);

		const float dot = DotProduct(velocity, tr->plane.normal);
		G_SetOrigin(missile, tr->endpos);
		VectorMA(velocity, -1.6f * dot, tr->plane.normal, missile->s.pos.trDelta);
		VectorMA(missile->s.pos.trDelta, 10, tr->plane.normal, missile->s.pos.trDelta);
		missile->s.pos.trTime = level.time - 10; // move a bit on the first frame

		// check for stop
		if (tr->entityNum >= 0 && tr->entityNum < ENTITYNUM_WORLD &&
			tr->plane.normal[2] > 0.7 && missile->s.pos.trDelta[2] < 40)
			//this can happen even on very slightly sloped walls, so changed it from > 0 to > 0.7
		{
			missile->nextthink = level.time + 100;
		}
		else
		{
			// fall till we hit the ground
			missile->s.pos.trType = TR_GRAVITY;
		}

		return; // don't stick yet
	}

	if (missile->e_TouchFunc != touchF_NULL)
	{
		GEntity_TouchFunc(missile, other, tr);
	}

	G_AddEvent(missile, EV_MISSILE_STICK, 0);

	if (other->s.eType == ET_MOVER || other->e_DieFunc == dieF_funcBBrushDie || other->e_DieFunc == dieF_funcGlassDie)
	{
		// movers and breakable brushes need extra info...so sticky missiles can ride lifts and blow up when the thing they are attached to goes away.
		missile->s.groundEntityNum = tr->entityNum;
	}
}

/*
================
G_ReflectMissile

  Reflect the missile roughly back at it's owner
================
*/

//------------------------------------------------------------------------------
// g_reflect_missile_auto
//
// Auto-reflects a missile when struck by a saber or deflection event.
// Behaviour preserved exactly, but structure modernised and all unsafe
// pointer dereferences removed.
//
// Rules implemented:
//  - If defender has high saber defense, reflect toward an enemy.
//  - Otherwise bounce back toward shooter or randomised direction.
//  - Add "wildness" based on saber state (attack, transition, special).
//  - Maintain original missile speed.
//  - Transfer missile ownership when reflected.
//------------------------------------------------------------------------------
void g_reflect_missile_auto(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	if (!ent || !missile) {
		return; // safety: invalid input
	}

	// Determine who is actually performing the reflection.
	// Many entities (saber blades, effects) have an owner.
	gentity_t* owner = (ent->owner ? ent->owner : ent);

	// If no valid client, reflection becomes generic.
	qboolean hasClient = (owner && owner->client) ? qtrue : qfalse;

	vec3_t bounce_dir = {};
	qboolean reflected = qfalse;

	// Preserve original missile speed.
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	//--------------------------------------------------------------------------
	// PERFECTED REFLECTION TOWARD ENEMY (High Saber Defense)
	//--------------------------------------------------------------------------
	if (hasClient &&
		!owner->client->ps.saberInFlight &&
		(owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_2 ||
			(owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_1 &&
				!Q_irand(0, 3))))
	{
		// Try to reflect toward current enemy or another enemy in cone.
		gentity_t* enemy = NULL;

		if (owner->enemy && Q_irand(0, 3)) {
			enemy = owner->enemy; // 75% chance
		}
		else {
			enemy = jedi_find_enemy_in_cone(owner, owner->enemy, 0.3f);
		}

		if (enemy) {
			vec3_t bullseye = {};
			CalcEntitySpot(enemy, SPOT_HEAD, bullseye);

			// Add slight aim randomness.
			bullseye[0] += Q_irand(-4, 4);
			bullseye[1] += Q_irand(-4, 4);
			bullseye[2] += Q_irand(-16, 4);

			VectorSubtract(bullseye, missile->currentOrigin, bounce_dir);
			VectorNormalize(bounce_dir);

			// Add "wildness" depending on saber state.
			if (!PM_SaberInParry(owner->client->ps.saberMove) &&
				!PM_SaberInReflect(owner->client->ps.saberMove) &&
				!PM_SaberInIdle(owner->client->ps.saberMove))
			{
				const float wild = (PM_SaberInAttack(owner->client->ps.saberMove) ||
					PM_SaberInTransitionAny(owner->client->ps.saberMove) ||
					PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
					? 0.2f : 0.1f;

				for (int i = 0; i < 3; i++) {
					bounce_dir[i] += Q_flrand(-wild, wild);
				}
			}

			VectorNormalize(bounce_dir);
			reflected = qtrue;
		}
	}

	//--------------------------------------------------------------------------
	// GENERIC REFLECTION (Bounce back or directional deflection)
	//--------------------------------------------------------------------------
	if (!reflected)
	{
		if (missile->owner && missile->s.weapon != WP_SABER)
		{
			// Bounce back toward shooter.
			VectorSubtract(missile->owner->currentOrigin, missile->currentOrigin, bounce_dir);
#else
		VectorCopy(org, tent->s.origin);
		VectorCopy(dir, tent->s.angles);
		tent->s.eventParm = 0;
		tent->s.weapon = 0; //saberNum
		tent->s.legsAnim = 0; //bladeNum
	}
	break;
	}
}
static void (*stasis_missile_think[MAX_GENTITIES])(gentity_t* self);

void G_MissileReflectEffect(const gentity_t* ent, vec3_t dir)
{
	vec3_t effectOrigin;
	VectorCopy(ent->r.currentOrigin, effectOrigin);

	if (ent->s.weapon == WP_BOWCASTER)
	{
		G_PlayEffectID(G_EffectIndex("bowcaster/deflect"), effectOrigin, dir);
	}
	else
	{
		G_PlayEffectID(G_EffectIndex("blaster/deflect"), effectOrigin, dir);
	}

	// Shake only a human player's view; NPCs and bots have no player camera.
	gentity_t* blocker = G_GetEntitySafe(ent->r.ownerNum);
	if (blocker && blocker->client && blocker->s.number < MAX_CLIENTS && !(blocker->r.svFlags & SVF_BOT))
	{
		CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
	}
}
static void (*stasis_missile_think[MAX_GENTITIES])(gentity_t* self);

static void G_MissileBounceBeskarEffect(gentity_t* ent, vec3_t org, vec3_t dir, const qboolean hit_world)
{
	G_PlayEffectID(G_EffectIndex("blaster/beskar_impact"), ent->r.currentOrigin, dir);
}

void g_reflect_missile_auto(const gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	vec3_t bounce_dir = { 0 };

	// Is the blocker the original owner?
	const qboolean reflected = (missile->r.ownerNum == ent->s.number);

	// Preserve original speed
	float speed = VectorNormalize(missile->s.pos.trDelta);

	//
	// Determine base bounce direction
	//
	if (!reflected &&
		missile->s.weapon != WP_SABER &&
		missile->s.weapon != G2_MODEL_PART)
	{
		// Bounce back toward the original shooter (safe lookup)
		gentity_t* enemy = G_GetEntitySafe(missile->r.ownerNum);
		if (enemy)
		{
			VectorSubtract(enemy->r.currentOrigin,
				missile->r.currentOrigin,
				bounce_dir);
			VectorNormalize(bounce_dir);
		}
		else
		{
			// Fallback: push forward
			VectorCopy(forward, bounce_dir);
			VectorNormalize(bounce_dir);
		}
	}
	else if (reflected)
	{
		// Push the missile away from the owner, with extra speed
		vec3_t missile_dir = { 0 };

		speed *= 1.5f;

		VectorSubtract(missile->r.currentOrigin,
			ent->r.currentOrigin,
			missile_dir);

		// Project current velocity onto missile_dir
		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
#endif
			VectorNormalize(bounce_dir);
		}
		else
		{
			// Directional reflection based on saber angle.
			vec3_t missile_dir = { 0 };
			VectorSubtract(ent->SHR_currentOrigin, missile->SHR_currentOrigin, missile_dir);

			VectorCopy(missile->s.pos.trDelta, bounce_dir);
			VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
			VectorNormalize(bounce_dir);
		}

#ifdef SP_GAME
		// Add wildness depending on saber state and defense level.
		if (hasClient && owner->s.weapon == WP_SABER)
		{
			float wild = 0.2f;

			if (owner->client->ps.saberInFlight) {
				wild = 0.8f; // thrown saber = very wild
			}
			else if (owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] <= FORCE_LEVEL_1) {
				wild = 0.4f;
			}

			for (int i = 0; i < 3; i++) {
				bounce_dir[i] += Q_flrand(-wild, wild);
			}

			// Additional wildness if not in parry/reflect/idle.
			if (!PM_SaberInParry(owner->client->ps.saberMove) &&
				!PM_SaberInReflect(owner->client->ps.saberMove) &&
				!PM_SaberInIdle(owner->client->ps.saberMove))
			{
				const float extra = (PM_SaberInAttack(owner->client->ps.saberMove) ||
					PM_SaberInTransitionAny(owner->client->ps.saberMove) ||
					PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
					? 0.3f : 0.1f;

				for (int i = 0; i < 3; i++) {
					bounce_dir[i] += Q_flrand(-extra, extra);
				}
			}
		}
		else
		{
#endif
			// Non-saber reflection: small randomness.
			for (int i = 0; i < 3; i++) {
				bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
			}
#ifdef SP_GAME
		}
	}
#endif

	//
	// Apply final velocity
	//
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

#ifdef SP_GAME
#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) && !Q_isnan(missile->s.pos.trDelta[1]) && !Q_isnan(missile->s.pos.trDelta[2]));
#endif// _DEBUG
	missile->s.pos.trTime = level.time - 10; // move a bit on the very first frame
#else
	missile->s.pos.trTime = level.time;
#endif
	VectorCopy(missile->SHR_currentOrigin, missile->s.pos.trBase);

#ifdef SP_GAME
	if (missile->s.weapon != WP_SABER)
	{
		//you are mine, now!
		if (!missile->lastEnemy)
		{
			//remember who originally shot this missile
			missile->lastEnemy = missile->owner;
		}
		missile->owner = owner;
#else
	//
	// Transfer ownership unless it's a saber or model part
	//
	if (missile->s.weapon != WP_SABER &&
		missile->s.weapon != G2_MODEL_PART)
	{
		missile->r.ownerNum = ent->s.number;
#endif
	}

	//
	// Stop homing rockets
	//
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
#ifdef SP_GAME
		//stop homing
		missile->e_ThinkFunc = thinkF_NULL;
	}
}

//------------------------------------------------------------------------------
// G_ReflectMissileNPC
//
// NPC version of missile reflection logic.
// Behaviour preserved exactly, but structure modernised and all unsafe
// pointer dereferences removed. No use of C++ bool.
//
// Rules implemented:
//  - High saber defense → reflect toward enemy.
//  - Otherwise bounce back toward shooter or directional deflection.
//  - Add "wildness" based on saber state (attack, transition, special).
//  - Maintain original missile speed.
//  - Transfer missile ownership when reflected.
//------------------------------------------------------------------------------
void G_ReflectMissileNPC(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	// it was a line-for-line copy of g_reflect_missile_auto: one body, so the two can't drift apart
	g_reflect_missile_auto(ent, missile, forward);
}
#else
		missile->think = NULL;
		missile->nextthink = 0;
	}
}
#endif

// Returns qtrue only if entity and its client are valid
static qboolean G_HasClient(const gentity_t* ent)
{
	return (ent && ent->client) ? qtrue : qfalse;
}

// Safe access to defense level (fallback = FORCE_LEVEL_1)
static int G_GetDefenseLevel(const gentity_t* ent)
{
	if (!G_HasClient(ent))
	{
		return FORCE_LEVEL_1;
	}
	return ent->client->ps.SHR_forcePowerLevel[FP_SABER_DEFENSE];
}

// Safe access to blockPoints (fallback = 0)
static int G_GetBlockPoints(const gentity_t* ent)
{
	if (!G_HasClient(ent))
	{
		return 0;
	}
	return ent->client->ps.SHR_blockPoints;
}
#ifndef SP_GAME
static void (*stasis_missile_think[MAX_GENTITIES])(gentity_t* self);
#endif

// Adds wildness to a direction vector
static void G_AddWildness(vec3_t dir, float amount)
{
	for (int i = 0; i < 3; i++)
	{
		dir[i] += Q_flrand(-amount, amount);
	}
}

#ifdef SP_GAME
//------------------------------------------------------------------------------
// g_missile_bouncedoff_saber
//
// Handles missile reflection when it bounces off a saber.
// Behaviour preserved exactly, but structure modernised and all unsafe
// pointer dereferences removed. No use of C++ bool.
//
//------------------------------------------------------------------------------
static void g_missile_bouncedoff_saber(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	if (!ent || !missile)
	{
		return; // safety
	}

	gentity_t* owner = (ent->owner ? ent->owner : ent);

	// qboolean correctness rule enforced
	const qboolean hasClient = (owner && owner->client) ? qtrue : qfalse;

	vec3_t bounce_dir = {};
	qboolean reflected = qfalse;

	// Preserve original missile speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	//--------------------------------------------------------------------------
	// PERFECTED REFLECTION TOWARD ENEMY (High Saber Defense)
	//--------------------------------------------------------------------------
	if (hasClient &&
		!owner->client->ps.saberInFlight &&
		(owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_2 ||
			(owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_1 &&
				!Q_irand(0, 3))))
	{
		gentity_t* enemy = NULL;

		// 75% chance to reflect toward current enemy
		if (owner->enemy && Q_irand(0, 3))
		{
			enemy = owner->enemy;
		}
		else
		{
			enemy = jedi_find_enemy_in_cone(owner, owner->enemy, 0.3f);
		}

		if (enemy)
		{
			vec3_t bullseye = {};
			CalcEntitySpot(enemy, SPOT_CHEST, bullseye);

			// Slight aim randomness
			bullseye[0] += Q_irand(-4, 4);
			bullseye[1] += Q_irand(-4, 4);
			bullseye[2] += Q_irand(-16, 4);

			VectorSubtract(bullseye, missile->currentOrigin, bounce_dir);
			VectorNormalize(bounce_dir);

			// Add wildness depending on saber state
			if (!PM_SaberInParry(owner->client->ps.saberMove) &&
				!PM_SaberInReflect(owner->client->ps.saberMove) &&
				!PM_SaberInIdle(owner->client->ps.saberMove))
			{
				float wild = 0.4f;

				if (PM_SaberInAttack(owner->client->ps.saberMove) ||
					PM_SaberInTransitionAny(owner->client->ps.saberMove) ||
					PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
				{
					wild = 0.6f;
				}

				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-wild, wild);
				}
			}

			VectorNormalize(bounce_dir);
			reflected = qtrue;
		}
	}

	//--------------------------------------------------------------------------
	// GENERIC REFLECTION (Bounce back or directional deflection)
	//--------------------------------------------------------------------------
	if (!reflected)
	{
		if (missile->owner && missile->s.weapon != WP_SABER)
		{
			// Bounce back toward shooter
			VectorSubtract(missile->owner->currentOrigin, missile->currentOrigin, bounce_dir);
			VectorNormalize(bounce_dir);
		}
		else
		{
			// Directional reflection based on saber angle
			vec3_t missile_dir = {};
			VectorSubtract(ent->currentOrigin, missile->currentOrigin, missile_dir);
			VectorNormalize(missile_dir);

			// Start from incoming direction
			VectorCopy(missile_dir, bounce_dir);

			// Project along saber forward; this can collapse if nearly perpendicular
			const float dot = DotProduct(forward, missile_dir);
			VectorMA(bounce_dir, dot, forward, bounce_dir);

			// If we collapsed to (near) zero, fall back to forward so we never freeze
			const float lenSq =
				bounce_dir[0] * bounce_dir[0] +
				bounce_dir[1] * bounce_dir[1] +
				bounce_dir[2] * bounce_dir[2];

			if (lenSq < 0.0001f)
			{
				VectorCopy(forward, bounce_dir);
			}

			VectorNormalize(bounce_dir);
		}

		// Add wildness depending on saber state and defense level
		if (hasClient && owner->s.weapon == WP_SABER)
		{
			float wild = 0.4f;

			if (owner->client->ps.saberInFlight)
			{
				wild = 0.8f;
			}
			else if (owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] <= FORCE_LEVEL_1)
			{
				wild = 0.6f;
			}

			for (int i = 0; i < 3; i++)
			{
				bounce_dir[i] += Q_flrand(-wild, wild);
			}

			// Additional wildness if not in parry/reflect/idle
			if (!PM_SaberInParry(owner->client->ps.saberMove) &&
				!PM_SaberInReflect(owner->client->ps.saberMove) &&
				!PM_SaberInIdle(owner->client->ps.saberMove))
			{
				// the same in an attack, a transition or a special (both branches set 0.4)
				constexpr float extra = 0.4f;

				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-extra, extra);
				}
			}
		}
		else
		{
			// Non-saber reflection: small randomness
			for (int i = 0; i < 3; i++)
			{
				bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
			}
		}
	}

	//--------------------------------------------------------------------------
	// APPLY FINAL REFLECTION VELOCITY
	//--------------------------------------------------------------------------
	{
		const float lenSq =
			bounce_dir[0] * bounce_dir[0] +
			bounce_dir[1] * bounce_dir[1] +
			bounce_dir[2] * bounce_dir[2];

		// Absolute safety: if somehow still zero, just use forward
		if (lenSq < 0.0001f)
		{
			VectorCopy(forward, bounce_dir);
		}
	}

	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);
#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) && !Q_isnan(missile->s.pos.trDelta[1]) && !Q_isnan(missile->s.pos.trDelta[2]));
#endif// _DEBUG
	missile->s.pos.trTime = level.time - 10; // move a bit on the very first frame
	VectorCopy(missile->currentOrigin, missile->s.pos.trBase);
	if (missile->s.weapon != WP_SABER)
	{
		//you are mine, now!
		if (!missile->lastEnemy)
		{
			//remember who originally shot this missile
			missile->lastEnemy = missile->owner;
		}
		missile->owner = owner;
	}
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		//stop homing
		missile->e_ThinkFunc = thinkF_NULL;
	}
}

// The player, or an NPC the player controls
static qboolean G_BoltBlockerIsPlayer(const gentity_t* ent)
{
	return (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) ? qtrue : qfalse;
}

// Who a "goes to enemy" bolt block sends the bolt back at: the enemy (75 %) or an enemy in front, else the one who
// shot it. (With no enemy in front, a bolt from someone you had not targeted fell through to the failed block.)
static gentity_t* G_BoltBlockTarget(gentity_t* blocker, const gentity_t* missile)
{
	gentity_t* target = (blocker->enemy && Q_irand(0, 3))
		? blocker->enemy
		: jedi_find_enemy_in_cone(blocker, blocker->enemy, 0.3f);

	if (!target && missile->owner && missile->owner != blocker && missile->owner->inuse && missile->owner->health > 0)
	{
		target = missile->owner;
	}
	return target;
}
#else
static gentity_t* G_BoltBlockEnemyInCone(const gentity_t* self, gentity_t* fallback, const float min_dot);
static gentity_t* G_BoltShooter(const gentity_t* bolt);

static gentity_t* G_BoltBlockTarget(gentity_t* blocker, const gentity_t* missile)
{
	gentity_t* enemy = blocker->enemy && blocker->enemy->inuse && blocker->enemy->health > 0
		? blocker->enemy : NULL;
	gentity_t* target = enemy && Q_irand(0, 3) ? enemy : G_BoltBlockEnemyInCone(blocker, enemy, 0.3f);
	gentity_t* shooter = G_BoltShooter(missile);
	if (!target && shooter && shooter != blocker && shooter->health > 0)
	{
		target = shooter;
	}
	return target;
}
static void (*stasis_missile_think[MAX_GENTITIES])(gentity_t* self);
#endif

// Aim a reflected bolt at the target's chest (every bolt block mode aims there; "goes to enemy" aimed at the head)
static void G_BoltBlockAimAt(const gentity_t* target, const gentity_t* missile, vec3_t bounce_dir)
{
	vec3_t bullseye = { 0 };

	if (target->client)
	{
		CalcEntitySpot(target, SPOT_CHEST, bullseye);
	}
	else
	{
		VectorCopy(target->SHR_currentOrigin, bullseye);
	}
	bullseye[0] += Q_irand(-4, 4);
	bullseye[1] += Q_irand(-4, 4);
	bullseye[2] += Q_irand(-16, 4);

	VectorSubtract(bullseye, missile->SHR_currentOrigin, bounce_dir);
	VectorNormalize(bounce_dir);
}

#ifdef SP_GAME
//------------------------------------------------------------------------------
// WP_HandleBoltBlock
//
// Handles all advanced bolt/missile block behaviours:
//  - Manual saber block → reflect toward crosshair.
//  - Manual bolt block  → reflect toward enemy.
//  - NPC auto block     → reflect toward enemy.
//  - Failure / no valid mode → fall back to generic saber bounce.
//
// Behaviour is preserved, but structure is cleaned up, NULL-safety added,
// and qboolean usage is explicit and consistent.
//------------------------------------------------------------------------------
static void WP_HandleBoltBlock(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	if (!ent || !missile)
	{
		return;
	}

	gentity_t* blocker = (ent->owner ? ent->owner : ent);

	if (!blocker || !blocker->client)
	{
		// No valid client to drive advanced logic, fall back to generic bounce.
		g_missile_bouncedoff_saber(blocker ? blocker : ent, missile, forward);
#else
static void (*stasis_missile_think[MAX_GENTITIES])(gentity_t* self);
static void WP_HandleBoltBlockLegacy(gentity_t* bolt, gentity_t* blocker, trace_t* trace, vec3_t fwd);
static void WP_BoltBlockPay(gentity_t* blocker, int cost);

void WP_HandleBoltBlock(gentity_t* missile, gentity_t* blocker, trace_t* trace, vec3_t forward)
{
	// (2026-12-17) SJE SP's bolt block (code/game/g_missile.cpp WP_HandleBoltBlock), the SJE SP rules in MP:
	//  - block held, no attack: the bolt goes to the crosshair - exact for 3 s after the block started, then with slop
	//    (more when walking forward); a good block plays the non-random missile block, a weak one the fatigued parry
	//  - block + attack: the bolt goes to the enemy (75 %) or an enemy in front, else the shooter; the bolt block pose
	//  - a computer saberist blocking (MBF_NPCBLOCKING): to its enemy, the non-random missile block pose
	//  - less than 15 block points: a broken block (stagger / stumble, at 10 or less the saber flies)
	//  - no block: the player's bolt goes roughly where he looks (closer with more saber defense), a computer's back
	//    off the blade; block fatigue and the low block point knockback
	if (!missile || !blocker || !blocker->client || !trace)
	{
		WP_HandleBoltBlockLegacy(missile, blocker, trace, forward);
#endif
		return;
	}

	vec3_t bounce_dir = { 0 };
	qboolean saber_block_reflection = qfalse;
	qboolean bolt_block_reflection = qfalse;
	qboolean npc_reflection = qfalse;
	qboolean reflected = qfalse;
#ifdef SP_GAME
	constexpr int punish = BLOCKPOINTS_TEN;

	// Manual blocking flags
	const qboolean manual_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean manual_proj_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean npc_is_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) != 0) ? qtrue : qfalse;
	const qboolean accurate_missile_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_ACCURATEMISSILEBLOCKING)) != 0) ? qtrue : qfalse;

	// a bolt that hits the blade during a swing is deflected, but the swing
	// carries on (no parry / bounce / fatigue pose). A player holding attack keeps swinging too - but not while
	// holding block: block + attack is the bolt block mode, which plays the block poses. (SP keeps the player's
	// buttons in client->usercmd: pers.cmd is never filled in SP, so this never saw the attack button.)
	const qboolean keep_swing = (PM_SaberInAttack(blocker->client->ps.saberMove)
		|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
		|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim)
		|| (!manual_blocking && G_BoltBlockerIsPlayer(blocker)
			&& blocker->client->usercmd.buttons & BUTTON_ATTACK)) ? qtrue : qfalse;

	// aim slop: 0 at saber defense 3, up to 1 degree below it (MP: MISHAP_MAXINACCURACY - 6 = 1). This was
	// FATIGUE_AUTOBOLTBLOCK - 6, which is -4 in SJE: low saber defense took slop away instead of adding it
	float slop_factor = ((float)FORCE_LEVEL_3 - G_GetDefenseLevel(blocker)) / FORCE_LEVEL_3;
#else
	const int punish = BLOCKPOINTS_TEN;
	const qboolean computer = (blocker->r.svFlags & SVF_BOT)
		|| (blocker->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(blocker));
	const qboolean manual_blocking = !computer
		&& (blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0;
	const qboolean manual_proj_blocking = !computer
		&& (blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0;
	const qboolean accurate = !computer
		&& (blocker->client->ps.ManualBlockingFlags & (1 << MBF_ACCURATEMISSILEBLOCKING)) != 0;
	const qboolean npc_is_blocking = WP_ComputerSaberistBlocking(blocker);
	// a bolt that meets the blade in a swing is deflected, the swing goes on; a player holding attack (not block) too
	const qboolean keep_swing = PM_SaberInAttack(blocker->client->ps.saberMove)
		|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
		|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim)
		|| (!manual_blocking && !computer && (blocker->client->pers.cmd.buttons & BUTTON_ATTACK));
	// aim slop: 0 at saber defense 3, up to 1 degree below it
	float slop_factor = (float)(FORCE_LEVEL_3 - G_GetDefenseLevel(blocker)) / (float)FORCE_LEVEL_3;
#endif

	// Save original speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	// Always re-derive forward from viewangles for consistency
	AngleVectors(blocker->client->ps.viewangles, forward, NULL, NULL);

	// Determine reflection mode
	if (manual_blocking && !manual_proj_blocking)
	{
		saber_block_reflection = qtrue;
#ifdef SP_GAME
		npc_reflection = qfalse;
#endif
	}

	if (manual_blocking && manual_proj_blocking)
	{
		bolt_block_reflection = qtrue;
#ifdef SP_GAME
		npc_reflection = qfalse;
	}

	if (in_joystick->integer && accurate_missile_blocking)
	{
#else
	}
	if (accurate)
	{
#endif
		if (level.time - blocker->client->ps.ManualblockStartTime < 1500)
		{
			saber_block_reflection = qfalse;
			bolt_block_reflection = qtrue;
		}
		else
		{
			saber_block_reflection = qtrue;
			bolt_block_reflection = qfalse;
		}
#ifdef SP_GAME
		npc_reflection = qfalse;
#endif
	}

	if (npc_is_blocking)
	{
		npc_reflection = qtrue;
	}

	// Saber must be in-hand and defense >= 1
	if (blocker->client->ps.saberInFlight ||
		G_GetDefenseLevel(blocker) < FORCE_LEVEL_1)
	{
#ifdef SP_GAME
		saber_block_reflection = qfalse;
		bolt_block_reflection = qfalse;
		npc_reflection = qfalse;
#else
		saber_block_reflection = bolt_block_reflection = npc_reflection = qfalse;
#endif
	}

	//--------------------------------------------------------------------------
	// MANUAL SABER BLOCK REFLECTION (GOES TO CROSSHAIR)
	//--------------------------------------------------------------------------
	if (saber_block_reflection && !npc_reflection)
	{
		// MANUAL SABER BLOCK: GOES TO THE CROSSHAIR
		vec3_t angs = { 0 };

#ifdef SP_GAME
		if (d_blockinfo->integer || g_DebugSaberCombat->integer)
		{
			gi.Printf(S_COLOR_YELLOW "GOES TO CROSSHAIR\n");
		}
#endif

		if (level.time - blocker->client->ps.ManualblockStartTime < 3000)
		{
#ifdef SP_GAME
			// Good: recent manual block, accurate to crosshair
			vectoangles(forward, angs);
			AngleVectors(angs, forward, nullptr, nullptr);
		}
		else if (blocker->client->usercmd.forwardmove > 0)
		{
			// Bad if moving forward: more slop (">= 0" counted standing still as moving forward)
			slop_factor += Q_irand(2, 5);
			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
			AngleVectors(angs, forward, nullptr, nullptr);
		}
		else
		{
			// Average after 3 seconds
			slop_factor += Q_flrand(0.5f, 1.5f); // (Q_irand took whole numbers only: 0 or 1)
#else
			VectorCopy(forward, bounce_dir);
		}
		else
		{
			slop_factor += blocker->client->pers.cmd.forwardmove > 0 ? (float)Q_irand(2, 5) : Q_flrand(0.5f, 1.5f);
#endif
			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
#ifdef SP_GAME
			AngleVectors(angs, forward, nullptr, nullptr);
		}

		VectorCopy(forward, bounce_dir);

		// Block animation logic
		if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
		{
#else
			AngleVectors(angs, bounce_dir, NULL, NULL);
		}
#endif
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_FIFTEEN)
			{
				// Very low points: broken block
				WP_BrokenBoltBlockKnockBack(blocker);
				blocker->client->ps.saberBlocked = BLOCKED_NONE;
				blocker->client->ps.saberBounceMove = LS_NONE;
			}
#ifdef SP_GAME
			else
			{
				if (!keep_swing)
				{
#else
		else if (!keep_swing)
		{
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
			{
#endif
					// Low points: fatigued parry
					WP_SaberFatiguedParryDirection(blocker, missile->SHR_currentOrigin, qtrue);
				}
#ifdef SP_GAME
			}
		}
		else
		{
			if (!keep_swing)
			{
#else
			else
			{
#endif
				// Good block
				wp_saber_block_non_random_missile(blocker, missile->SHR_currentOrigin, qtrue);
			}
		}

#ifdef SP_GAME
		// Block point cost
		int cost = in_joystick->integer && accurate_missile_blocking ? 2 : WP_SaberBlockCost(blocker, missile, missile->currentOrigin);

		// the check and the drain both use the class cost (the check used the raw cost)
		cost = WP_ClassBlockPointCost(blocker, cost, qtrue);
		if (G_GetBlockPoints(blocker) < cost)
		{
			blocker->client->ps.blockPoints = 0;
		}
		else
		{
			WP_BlockPointsDrain(blocker, cost);
		}
#else
		WP_BoltBlockPay(blocker, accurate ? 2 : WP_SaberBlockCost(blocker, missile, missile->r.currentOrigin));
#endif

		reflected = qtrue;
	}
	//--------------------------------------------------------------------------
	// MANUAL BOLT BLOCK REFLECTION (GOES TO ENEMY)
	//--------------------------------------------------------------------------
	else if (bolt_block_reflection && !npc_reflection)
	{
#ifdef SP_GAME
		if (d_blockinfo->integer || g_DebugSaberCombat->integer)
		{
			gi.Printf(S_COLOR_YELLOW "GOES TO ENEMY\n");
		}
#endif
		// MANUAL BOLT BLOCK: GOES TO THE ENEMY
		gentity_t* attacker = G_BoltBlockTarget(blocker, missile);

		if (attacker)
		{
			G_BoltBlockAimAt(attacker, missile, bounce_dir);

			// Wildness based on saber state
			if (!PM_SaberInIdle(blocker->client->ps.saberMove))
			{
#ifdef SP_GAME
				float amt =
					(PM_SaberInAttack(blocker->client->ps.saberMove) ||
						PM_SaberInTransitionAny(blocker->client->ps.saberMove) ||
						PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim) ||
						G_GetBlockPoints(blocker) < BLOCKPOINTS_KNOCKAWAY)
					? 0.3f
					: 0.1f;

				G_AddWildness(bounce_dir, amt);
			}

			VectorNormalize(bounce_dir);

			// Block animation
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
			{
#else
				G_AddWildness(bounce_dir, PM_SaberInAttack(blocker->client->ps.saberMove)
					|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim)
					|| G_GetBlockPoints(blocker) < BLOCKPOINTS_KNOCKAWAY ? 0.3f : 0.1f);
			}
			VectorNormalize(bounce_dir);
#endif
				if (G_GetBlockPoints(blocker) < BLOCKPOINTS_FIFTEEN)
				{
					WP_BrokenBoltBlockKnockBack(blocker);
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE;
				}
#ifdef SP_GAME
				else
				{
					if (!keep_swing)
					{
#else
			else if (!keep_swing)
			{
				if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
				{
#endif
						WP_SaberFatiguedParryDirection(blocker, missile->SHR_currentOrigin, qtrue);
					}
#ifdef SP_GAME
				}
			}
			else
			{
				if (!keep_swing)
				{
#else
				else
				{
#endif
					WP_SaberBlockBolt(blocker, missile->SHR_currentOrigin, qtrue);
				}
			}

#ifdef SP_GAME
			// Block point cost
			int cost = WP_SaberBlockCost(blocker, missile, missile->currentOrigin) * 2;

			// the check and the drain both use the class cost (the check used the raw cost)
			cost = WP_ClassBlockPointCost(blocker, cost, qtrue);
			if (G_GetBlockPoints(blocker) < cost)
			{
				blocker->client->ps.blockPoints = 0;
			}
			else
			{
				WP_BlockPointsDrain(blocker, cost);
			}
#else
			WP_BoltBlockPay(blocker, WP_SaberBlockCost(blocker, missile, missile->r.currentOrigin) * 2);
#endif

			reflected = qtrue;
		}
	}
	//--------------------------------------------------------------------------
	// NPC REFLECTION (GOES TO ENEMY)
	//--------------------------------------------------------------------------
	else if (npc_reflection && !saber_block_reflection && !bolt_block_reflection)
	{
#ifdef SP_GAME
		gentity_t* enemy = G_BoltBlockTarget(blocker, missile);

		if (enemy)
		{
			G_BoltBlockAimAt(enemy, missile, bounce_dir);
#else
		// A COMPUTER SABERIST BLOCKING: GOES TO ITS ENEMY
		gentity_t* attacker = G_BoltBlockTarget(blocker, missile);

		if (attacker)
		{
			G_BoltBlockAimAt(attacker, missile, bounce_dir);
#endif

			// Wildness
			if (!PM_SaberInParry(blocker->client->ps.saberMove) &&
				!PM_SaberInReflect(blocker->client->ps.saberMove) &&
				!PM_SaberInIdle(blocker->client->ps.saberMove))
			{
#ifdef SP_GAME
				float amt =
					(PM_SaberInAttack(blocker->client->ps.saberMove) ||
						PM_SaberInTransitionAny(blocker->client->ps.saberMove) ||
						PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim))
					? 0.2f
					: 0.1f;

				G_AddWildness(bounce_dir, amt);
			}

			VectorNormalize(bounce_dir);

			// Block animation
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
			{
#else
				G_AddWildness(bounce_dir, PM_SaberInAttack(blocker->client->ps.saberMove)
					|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim) ? 0.2f : 0.1f);
			}
			VectorNormalize(bounce_dir);
#endif
				if (G_GetBlockPoints(blocker) < BLOCKPOINTS_FIFTEEN)
				{
					WP_BrokenBoltBlockKnockBack(blocker);
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE;
				}
#ifdef SP_GAME
				else
				{
					if (!keep_swing)
					{
#else
			else if (!keep_swing)
			{
				if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
				{
#endif
						WP_SaberFatiguedParryDirection(blocker, missile->SHR_currentOrigin, qtrue);
					}
#ifdef SP_GAME
				}
			}
			else
			{
				if (!keep_swing)
				{
#else
				else
				{
#endif
					wp_saber_block_non_random_missile(blocker, missile->SHR_currentOrigin, qtrue);
				}
			}

#ifdef SP_GAME
			// Block point cost
			int cost = in_joystick->integer && accurate_missile_blocking ? 2 : WP_SaberBlockCost(blocker, missile, missile->currentOrigin);

			// the check and the drain both use the class cost (the check used the raw cost)
			cost = WP_ClassBlockPointCost(blocker, cost, qtrue);
			if (G_GetBlockPoints(blocker) < cost)
			{
				blocker->client->ps.blockPoints = 0;
			}
			else
			{
				WP_BlockPointsDrain(blocker, cost);
			}

			reflected = qtrue;
		}
	}

	//--------------------------------------------------------------------------
	// FALLBACK: RANDOM DEFLECTION + FATIGUE (NO PERFECT REFLECTION)
	//--------------------------------------------------------------------------
	if (reflected == qfalse)
	{
		// Use generic saber bounce logic (this sets missile->s.pos.trDelta itself). The velocity was made unit length
		// above: back to its speed first, or the bounce took a speed of 1 and the bolt hung in the air where it was
		// blocked
		if (G_BoltBlockerIsPlayer(blocker))
		{
			// the player: the bolt goes roughly where he looks, the closer the higher his saber defense (as MD; this
			// was a random bounce, and a stagger even at saber defense 3). The velocity is unit length here.
			vec3_t missile_dir = {};
#else
			WP_BoltBlockPay(blocker, accurate ? 2 : WP_SaberBlockCost(blocker, missile, missile->r.currentOrigin));
			reflected = qtrue;
		}
	}

	if (!reflected)
	{
		// NO BLOCK: THE BOLT ONLY GLANCES OFF THE BLADE
		if (!computer)
		{
			// the player: roughly where he looks, the closer the higher his saber defense (SP)
			vec3_t missile_dir = { 0 };
			const float aim_factor = G_GetDefenseLevel(blocker) >= FORCE_LEVEL_3 ? 10.0f
				: G_GetDefenseLevel(blocker) == FORCE_LEVEL_2 ? 3.0f : 2.0f;
#endif
			VectorCopy(missile->s.pos.trDelta, missile_dir);
#ifdef SP_GAME
			float aim_factor = 2.0f;
			if (G_GetDefenseLevel(blocker) >= FORCE_LEVEL_3)
			{
				aim_factor = 10.0f;
			}
			else if (G_GetDefenseLevel(blocker) == FORCE_LEVEL_2)
			{
				aim_factor = 3.0f;
			}
#endif
			VectorMA(missile_dir, aim_factor, forward, bounce_dir);
			VectorNormalize(bounce_dir);
			G_AddWildness(bounce_dir, blocker->client->ps.saberInFlight ? 0.8f : 0.4f);
#ifdef SP_GAME
			reflected = qtrue; // (the flight is set below)
		}
		else
		{
			VectorScale(missile->s.pos.trDelta, speed, missile->s.pos.trDelta);
			g_missile_bouncedoff_saber(blocker, missile, forward);
#else
		}
		else
		{
			// a computer: back off the blade (SP's saber bounce: towards the shooter, else back the way it came)
			gentity_t* shooter = G_BoltShooter(missile);

			if (shooter && shooter != blocker && missile->s.weapon != WP_SABER)
			{
				VectorSubtract(shooter->r.currentOrigin, missile->r.currentOrigin, bounce_dir);
			}
			else
			{
				VectorScale(missile->s.pos.trDelta, -1.0f, bounce_dir);
			}
			VectorNormalize(bounce_dir);
			G_AddWildness(bounce_dir, blocker->client->ps.saberInFlight ? 0.8f : 0.4f);
#endif
		}

		// Punish the failed/weak block: the block points first, then the knockback looks at what is left (it
		// reacts only to low block points now)
		PM_AddBlockFatigue(&blocker->client->ps, WP_ClassBlockPointCost(blocker, punish, qtrue));
		WP_BrokenBoltBlockKnockBack(blocker);

#ifdef SP_GAME
		if (d_blockinfo->integer != 0 || g_DebugSaberCombat->integer != 0)
		{
			gi.Printf(S_COLOR_YELLOW "only randomly deflect away the bolt\n");
		}
	}
	// Only in the explicit reflection paths do we use bounce_dir + speed (the bounce above has set the missile's
	// whole flight: bounce_dir is not set then, and scaling it stopped the bolt dead - "frozen as in stasis")
	if (reflected == qfalse)
	{
		return;
#else
		if ((d_blockinfo.integer || g_DebugSaberCombat.integer) && !(blocker->r.svFlags & SVF_BOT))
		{
			Com_Printf(S_COLOR_YELLOW "only randomly deflect away the bolt\n");
		}
	}
	else if ((d_blockinfo.integer || g_DebugSaberCombat.integer) && !(blocker->r.svFlags & SVF_BOT))
	{
		Com_Printf(S_COLOR_YELLOW "%s\n", saber_block_reflection ? "GOES TO CROSSHAIR" : "GOES TO ENEMY");
#endif
	}
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

#ifdef SP_GAME
#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) && !Q_isnan(missile->s.pos.trDelta[1]) && !Q_isnan(missile->s.pos.trDelta[2]));
#endif// _DEBUG
#endif
	missile->s.pos.trTime = level.time - 10; // move a bit on the very first frame
	VectorCopy(missile->SHR_currentOrigin, missile->s.pos.trBase);
#ifdef SP_GAME
	if (missile->s.weapon != WP_SABER)
	{
		//you are mine, now!
		if (!missile->lastEnemy)
		{
			//remember who originally shot this missile
			missile->lastEnemy = missile->owner;
		}
		missile->owner = blocker;
#else
	if (missile->s.weapon != WP_SABER && missile->s.weapon != G2_MODEL_PART)
	{
		missile->r.ownerNum = blocker->s.number;
#endif
	}
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
#ifdef SP_GAME
		//stop homing
		missile->e_ThinkFunc = thinkF_NULL;
	}
}

/*
================
G_BounceRollMissile

================
*/
static void g_bounce_roll_missile(gentity_t* ent, const trace_t* trace)
{
	vec3_t velocity = {}, normal = {};

	// reflect the velocity on the trace plane
	const int hit_time = level.previousTime + (level.time - level.previousTime) * trace->fraction;
	EvaluateTrajectoryDelta(&ent->s.pos, hit_time, velocity);
	const float velocity_z = velocity[2];
	velocity[2] = 0;
	const float speed_xy = VectorLength(velocity); //friction
	VectorCopy(trace->plane.normal, normal);
	const float normal_z = normal[2];
	normal[2] = 0;
	float dot = DotProduct(velocity, normal);
	VectorMA(velocity, -2 * dot, normal, ent->s.pos.trDelta);
	VectorSet(velocity, 0, 0, velocity_z);
	VectorSet(normal, 0, 0, normal_z);
	dot = DotProduct(velocity, normal) * -1;
	if (dot > 10)
	{
		ent->s.pos.trDelta[2] = dot * 0.3f; //not very bouncy
	}
	else
	{
		ent->s.pos.trDelta[2] = 0;
	}

	// check for stop
	if (speed_xy <= 0)
	{
		G_SetOrigin(ent, trace->endpos);
		VectorCopy(ent->currentAngles, ent->s.apos.trBase);
		VectorClear(ent->s.apos.trDelta);
		ent->s.apos.trType = TR_STATIONARY;
		return;
	}

	VectorCopy(ent->currentAngles, ent->s.apos.trBase);
	VectorCopy(ent->s.pos.trDelta, ent->s.apos.trDelta);

	VectorCopy(trace->endpos, ent->currentOrigin);
	ent->s.pos.trTime = hit_time - 10;
	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
}

/*
================
G_BounceMissile

================
*/
void G_BounceMissile(gentity_t* ent, trace_t* trace)
{
#else
		missile->think = NULL;
		missile->nextthink = 0;
	}
	G_MissileReflectEffect(missile, bounce_dir);
	blocker->client->ps.saberEventFlags |= SEF_DEFLECTED;
}
/*
-------------------------
Force Stasis on a missile (as the singleplayer g_missile.cpp)

The missile stops dead where it is, for STASIS_MISSILE_TIME. Its flight is kept (its velocity, its kind of
trajectory, its think - fuse, homing, life time - and how long that had left, its loop sound). When the time is up it
flies on along its old path at its old speed, its think going on where it stopped. Someone (a player, a bot or an NPC)
touching it while it hangs there sets it off: a small blast (STASIS_MISSILE_TOUCH_DAMAGE within
STASIS_MISSILE_TOUCH_RADIUS). Stasis on a missile already held only gives it the full time again.
While held its think is wp_stasis_missile_blow (-> G_StasisMissileThink, every frame) and it neither moves nor hits
anything (the missile run only runs that think).
-------------------------
*/
static qhandle_t stasisLoopSound = 0;
gentity_t* tgt_list[MAX_GENTITIES];

#define STASIS_MISSILE_TIME 10000
#define STASIS_MISSILE_TOUCH_DAMAGE 15
#define STASIS_MISSILE_TOUCH_RADIUS 96.0f

static int stasis_missile_until[MAX_GENTITIES]; // (0: not held)
static vec3_t stasis_missile_delta[MAX_GENTITIES];
static int stasis_missile_trtype[MAX_GENTITIES];
static void (*stasis_missile_think[MAX_GENTITIES])(gentity_t* self);
static int stasis_missile_think_left[MAX_GENTITIES]; // ms its think had left (-1: none)
static int stasis_missile_loopsound[MAX_GENTITIES];

void g_reflect_missile_bot(const gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	vec3_t bounce_dir = { 0 };
	int isowner = 0;

	if (missile->r.ownerNum == ent->s.number)
	{
		//the original owner is bouncing the missile, so don't try to bounce it back at him
		isowner = 1;
	}

	//save the original speed
	float speed = VectorNormalize(missile->s.pos.trDelta);
	/* Use safe owner lookup; the original code checked the address of g_entities which
	 * is always true and could read out-of-range owner indices. */
	gentity_t* origOwner = G_GetEntitySafe(missile->r.ownerNum);
	if (origOwner && missile->s.weapon != WP_SABER && missile->s.weapon != G2_MODEL_PART && !isowner)
	{
		//bounce back at them if you can
		VectorSubtract(origOwner->r.currentOrigin, missile->r.currentOrigin, bounce_dir);
		VectorNormalize(bounce_dir);
	}
	else if (isowner)
	{
		//in this case, actually push the missile away from me, and since we're giving boost to our own missile by pushing it, up the velocity
		vec3_t missile_dir = { 0 };

		speed *= 1.5;

		VectorSubtract(missile->r.currentOrigin, ent->r.currentOrigin, missile_dir);
		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
		VectorNormalize(bounce_dir);
	}
	else
	{
		vec3_t missile_dir = { 0 };

		VectorSubtract(ent->r.currentOrigin, missile->r.currentOrigin, missile_dir);
		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
		VectorNormalize(bounce_dir);
	}
	for (int i = 0; i < 3; i++)
	{
		bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
	}

	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);
	missile->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorCopy(missile->r.currentOrigin, missile->s.pos.trBase);
	if (missile->s.weapon != WP_SABER && missile->s.weapon != G2_MODEL_PART)
	{
		//you are mine, now!
		missile->r.ownerNum = ent->s.number;
	}
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		//stop homing
		missile->think = 0;
		missile->nextthink = 0;
	}
}

/*
================
G_BounceMissile

================
*/
static void G_BounceMissile(gentity_t* ent, trace_t* trace)
{
#endif
	vec3_t velocity = { 0 };

	// reflect the velocity on the trace plane
	const int hit_time = level.previousTime + (level.time - level.previousTime) * trace->fraction;
#ifdef SP_GAME
	EvaluateTrajectoryDelta(&ent->s.pos, hit_time, velocity);
#else
	BG_EvaluateTrajectoryDelta(&ent->s.pos, hit_time, velocity);
#endif
	const float dot = DotProduct(velocity, trace->plane.normal);
	VectorMA(velocity, -2 * dot, trace->plane.normal, ent->s.pos.trDelta);

#ifdef SP_GAME
	if (ent->s.eFlags & EF_BOUNCE_SHRAPNEL)
	{
#else
	if (ent->flags & FL_BOUNCE_SHRAPNEL)
	{
#endif
		VectorScale(ent->s.pos.trDelta, 0.25f, ent->s.pos.trDelta);
		ent->s.pos.trType = TR_GRAVITY;

		// check for stop
		if (trace->plane.normal[2] > 0.7 && ent->s.pos.trDelta[2] < 40)
			//this can happen even on very slightly sloped walls, so changed it from > 0 to > 0.7
		{
			G_SetOrigin(ent, trace->endpos);
			ent->nextthink = level.time + 100;
			return;
		}
	}
#ifdef SP_GAME
	else if (ent->s.eFlags & EF_BOUNCE_HALF)
	{
		VectorScale(ent->s.pos.trDelta, 0.5, ent->s.pos.trDelta);

		// check for stop
		if (trace->plane.normal[2] > 0.7 && ent->s.pos.trDelta[2] < 40)
			//this can happen even on very slightly sloped walls, so changed it from > 0 to > 0.7
		{
			if (ent->s.weapon == WP_THERMAL)
			{
				//roll when you "stop"
				ent->s.pos.trType = TR_INTERPOLATE;
			}
			else
			{
				G_SetOrigin(ent, trace->endpos);
				ent->nextthink = level.time + 500;
				return;
			}
		}

		if (ent->s.weapon == WP_THERMAL)
		{
			ent->has_bounced = qtrue;
		}
	}

#if 0
	// OLD--this looks so wrong.  It looked wrong in EF.  It just must be wrong.
	VectorAdd(ent->currentOrigin, trace->plane.normal, ent->currentOrigin);

	ent->s.pos.trTime = level.time - 10;
#else
	// NEW--It would seem that we want to set our trBase to the trace endpos
	//	and set the trTime to the actual time of impact....
	VectorAdd(trace->endpos, trace->plane.normal, ent->currentOrigin);
	if (hit_time >= level.time)
	{
		//trace fraction must have been 1
		ent->s.pos.trTime = level.time - 10;
	}
	else
	{
		ent->s.pos.trTime = hit_time - 10;
		// this is kinda dumb hacking, but it pushes the missile away from the impact plane a bit
	}
#endif
#else
	else if (ent->flags & FL_BOUNCE_HALF)
	{
		VectorScale(ent->s.pos.trDelta, 0.65f, ent->s.pos.trDelta);
		// check for stop
		if (trace->plane.normal[2] > 0.2 && VectorLength(ent->s.pos.trDelta) < 40)
		{
			G_SetOrigin(ent, trace->endpos);
			return;
		}
	}

	if (ent->s.weapon == WP_THERMAL)
	{
		//slight hack for hit sound
		G_Sound(ent, CHAN_BODY, G_SoundIndex(va("sound/weapons/thermal/bounce%i.wav", Q_irand(1, 2))));
	}
	else if (ent->s.weapon == WP_SABER)
	{
		G_Sound(ent, CHAN_BODY, G_SoundIndex(va("sound/weapons/saber/bounce%i.wav", Q_irand(1, 3))));
	}
	else if (ent->s.weapon == G2_MODEL_PART)
	{
		//Limb bounce sound?
	}

	VectorAdd(ent->r.currentOrigin, trace->plane.normal, ent->r.currentOrigin);
#endif

	VectorCopy(ent->SHR_currentOrigin, ent->s.pos.trBase);
#ifdef SP_GAME
	VectorCopy(trace->plane.normal, ent->pos1);

	if (ent->s.weapon != WP_SABER
		&& ent->s.weapon != WP_THERMAL
		&& ent->e_clThinkFunc != clThinkF_CG_Limb
		&& ent->e_ThinkFunc != thinkF_LimbThink)
	{
		//not a saber, bouncing thermal or limb
		//now you can damage the guy you came from
		ent->owner = nullptr;
	}
}

/*
================
G_MissileImpact

================
*/

void NoghriGasCloudThink(gentity_t* self)
{
	self->nextthink = level.time + FRAMETIME;

	AddSightEvent(self->owner, self->currentOrigin, 200, AEL_DANGER, 50);

	if (self->fx_time < level.time)
	{
		constexpr vec3_t up = { 0, 0, 1 };
		G_PlayEffect("noghri_stick/gas_cloud", self->currentOrigin, up);
		self->fx_time = level.time + 250;
	}

	if (level.time - self->s.time <= 2500)
	{
		if (!Q_irand(0, 3 - g_spskill->integer))
		{
			G_RadiusDamage(self->currentOrigin, self->owner, Q_irand(1, 4), self->splashRadius,
				self->owner, self->splashMethodOfDeath);
		}
	}

	if (level.time - self->s.time > 3000)
	{
		G_FreeEntity(self);
	}
}

static void G_SpawnNoghriGasCloud(gentity_t* ent)
{
	//FIXME: force-pushable/dispensable?
	ent->freeAfterEvent = qfalse;
	ent->e_TouchFunc = touchF_NULL;

	G_SetOrigin(ent, ent->currentOrigin);
	ent->e_ThinkFunc = thinkF_NoghriGasCloudThink;
	ent->nextthink = level.time + FRAMETIME;

	constexpr vec3_t up = { 0, 0, 1 };
	G_PlayEffect("noghri_stick/gas_cloud", ent->currentOrigin, up);

	ent->fx_time = level.time + 250;
	ent->s.time = level.time;
}

extern qboolean W_AccuracyLoggableWeapon(int weapon, qboolean alt_fire, int mod);
extern qboolean BG_InDeathAnim(int anim);
#else
	ent->s.pos.trTime = level.time;

	if (ent->bounceCount != -5)
	{
		ent->bounceCount--;
	}
}
static void NoghriGasCloudThink(gentity_t* self);

static void G_SpawnNoghriGasCloud(const gentity_t* missile, vec3_t origin)
{
	gentity_t* ent = G_Spawn();
	vec3_t up = { 0, 0, 1 };

	ent->classname = "noghri_gas";
	ent->r.svFlags |= SVF_NOCLIENT;
	ent->parent = missile->parent;
	ent->splashRadius = missile->splashRadius;
	ent->s.time = level.time;
	G_SetOrigin(ent, origin);
	ent->think = NoghriGasCloudThink;
	ent->nextthink = level.time + FRAMETIME;

	G_PlayEffectID(G_EffectIndex("noghri_stick/gas_cloud"), origin, up);
	ent->fx_time = level.time + 250;
}
#endif

/*
================
G_MissileImpact
================
*/

static qboolean G_IsBeskarDeflect(const gentity_t* ent, const gentity_t* other)
{
	if (ent == NULL || other == NULL)
	{
		return qfalse;
	}

	if (!(other->flags & FL_DINDJARIN))
	{
		return qfalse;
	}

#ifdef SP_GAME
	if (ent->splashDamage ||
		ent->splashRadius ||
		ent->methodOfDeath == MOD_SABER ||
		ent->methodOfDeath == MOD_REPEATER_ALT ||
		ent->methodOfDeath == MOD_FLECHETTE_ALT ||
		ent->methodOfDeath == MOD_ROCKET ||
		ent->methodOfDeath == MOD_ROCKET_ALT ||
		ent->methodOfDeath == MOD_CONC_ALT ||
		ent->methodOfDeath == MOD_THERMAL ||
		ent->methodOfDeath == MOD_THERMAL_ALT ||
		ent->methodOfDeath == MOD_DEMP2 ||
		ent->methodOfDeath == MOD_DEMP2_ALT ||
		ent->methodOfDeath == MOD_EXPLOSIVE ||
		ent->methodOfDeath == MOD_DETPACK ||
		ent->methodOfDeath == MOD_LASERTRIP ||
		ent->methodOfDeath == MOD_LASERTRIP_ALT ||
		ent->methodOfDeath == MOD_SEEKER ||
		ent->methodOfDeath == MOD_CONC ||
		ent->methodOfDeath == WP_NOGHRI_STICK)
	{
#else
	if (ent->splashDamage ||
		ent->splashRadius ||
		ent->methodOfDeath == MOD_SABER &&
		ent->methodOfDeath != MOD_REPEATER_ALT &&
		ent->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH &&
		ent->methodOfDeath != MOD_ROCKET &&
		ent->methodOfDeath != MOD_ROCKET_SPLASH &&
		ent->methodOfDeath != MOD_CONC_ALT &&
		ent->methodOfDeath != MOD_THERMAL &&
		ent->methodOfDeath != MOD_THERMAL_SPLASH &&
		ent->methodOfDeath != MOD_DEMP2 &&
		ent->methodOfDeath != MOD_DEMP2_ALT &&
		ent->methodOfDeath != MOD_SEEKER &&
		ent->methodOfDeath != MOD_CONC)
	{
#endif
		return qfalse;
	}

	return qtrue;
}

static qboolean G_IsBobaDeflect(const gentity_t* ent, const gentity_t* other)
{
	if (ent == NULL || other == NULL)
	{
		return qfalse;
	}

	if (!(other->flags & FL_BOBAFETT))
	{
		return qfalse;
	}

#ifdef SP_GAME
	if (ent->splashDamage ||
		ent->splashRadius ||
		ent->methodOfDeath == MOD_SABER ||
		ent->methodOfDeath == MOD_REPEATER_ALT ||
		ent->methodOfDeath == MOD_FLECHETTE_ALT ||
		ent->methodOfDeath == MOD_ROCKET ||
		ent->methodOfDeath == MOD_ROCKET_ALT ||
		ent->methodOfDeath == MOD_CONC_ALT ||
		ent->methodOfDeath == MOD_THERMAL ||
		ent->methodOfDeath == MOD_THERMAL_ALT ||
		ent->methodOfDeath == MOD_DEMP2 ||
		ent->methodOfDeath == MOD_DEMP2_ALT ||
		ent->methodOfDeath == MOD_EXPLOSIVE ||
		ent->methodOfDeath == MOD_DETPACK ||
		ent->methodOfDeath == MOD_LASERTRIP ||
		ent->methodOfDeath == MOD_LASERTRIP_ALT ||
		ent->methodOfDeath == MOD_SEEKER ||
		ent->methodOfDeath == MOD_CONC ||
		ent->methodOfDeath == WP_NOGHRI_STICK)
	{
		return qfalse;
	}

	return qtrue;
}

//------------------------------------------------------------------------------
// G_MissileImpacted
//
// Handles a missile impacting something:
//  - Direct impact damage (including special DEMP2 / droid / vehicle / cloak logic)
//  - Impact events (hit vs miss)
//  - Sound/sight events for AI
//  - Splash damage
//  - Special Noghri gas behaviour
//
// Behaviour preserved except for added NULL-safety and a safe fallback for
// EV_MISSILE_MISS when 'other' is NULL.
//------------------------------------------------------------------------------
extern void G_LimbBlast(const vec3_t origin, float radius, float strength); // g_combat.cpp (g_limbPhysics)
void G_MissileImpacted(gentity_t* ent, gentity_t* other, vec3_t impact_pos, vec3_t normal, const int hit_loc)
{
	// DH 2026-11-30 (MD9 PR #27): a shot that lands next to cut-off body parts makes them jump (an explosive one does it
	// with its splash, G_RadiusDamage)
	if (ent->damage > 0 && !ent->splashDamage)
	{
		G_LimbBlast(impact_pos, 40.0f, ent->damage * 10.0f > 350.0f ? 350.0f : ent->damage * 10.0f);
	}
	// A direct shot also nudges a physics thing; explosive projectiles use their splash instead.
	if (ent->damage > 0 && !ent->splashDamage && ent->s.weapon != WP_SABER)
	{
		vec3_t shot_dir = {};
		EvaluateTrajectoryDelta(&ent->s.pos, level.time, shot_dir);
		G_ThingShot(other, impact_pos, normal, shot_dir, static_cast<float>(ent->damage));
	}
	const qboolean otherValid = (other != NULL) ? qtrue : qfalse;

	const qboolean beskar = G_IsBeskarDeflect(ent, other);
	const qboolean boba_fett = G_IsBobaDeflect(ent, other);

	// impact damage
	if (otherValid && other->takedamage)
	{
		if (ent->damage)
		{
			vec3_t velocity = {};
			EvaluateTrajectoryDelta(&ent->s.pos, level.time, velocity);

			if (VectorLength(velocity) == 0.0f)
			{
				velocity[2] = 1.0f; // stepped on a grenade
			}

			const int damage = ent->damage;

			if (other->client)
			{
				const class_t npc_class = other->client->NPC_class;

				// droid shock effect
				if (npc_class == CLASS_ATST || npc_class == CLASS_GONK ||
					npc_class == CLASS_INTERROGATOR || npc_class == CLASS_MARK1 ||
					npc_class == CLASS_MARK2 || npc_class == CLASS_MOUSE ||
					npc_class == CLASS_PROBE || npc_class == CLASS_PROTOCOL ||
					npc_class == CLASS_R2D2 || npc_class == CLASS_R5D2 ||
					npc_class == CLASS_SEEKER || npc_class == CLASS_SENTRY ||
					npc_class == CLASS_SBD || npc_class == CLASS_BATTLEDROID ||
					npc_class == CLASS_DROIDEKA || npc_class == CLASS_OBJECT ||
					npc_class == CLASS_ASSASSIN_DROID || npc_class == CLASS_SABER_DROID)
				{
					if (other->client->ps.powerups[PW_SHOCKED] < level.time + 100)
					{
						other->s.powerups |= 1 << PW_SHOCKED;
						other->client->ps.powerups[PW_SHOCKED] = level.time + Q_irand(1500, 2000);
					}
				}
			}

			G_Damage(other, ent, ent->owner, velocity, impact_pos, damage, ent->dflags, ent->methodOfDeath, hit_loc);

			//
			// Universal directional pain animation
			//
			if (other->client &&
				beskar == qfalse &&
				boba_fett == qfalse &&
				other->health > 0 &&
				!PM_PainAnim(other->client->ps.torsoAnim) &&
				!BG_InDeathAnim(other->client->ps.torsoAnim) &&
				!PM_InKataAnim(other->client->ps.legsAnim) &&
				!PM_InKataAnim(other->client->ps.torsoAnim) &&
				!PM_InKnockDown(&other->client->ps) &&
				!PM_SaberInMassiveBounce(other->client->ps.torsoAnim) &&
				!WP_DoingForcedAnimationForForcePowers(other))
			{
				//COOLDOWN CHECK
				if (other->client->painCooldownTime > level.time)
				{
					// Still cooling down → skip pain anim
				}
				else
				{
					int pain_anim = -1;

					if (Q_irand(0, 3))
					{// 75% chance to play pain anim
						if (PM_CrouchAnim(other->client->ps.legsAnim))
						{
							vec3_t dir = {};
							VectorSubtract(ent->currentOrigin, other->currentOrigin, dir);
							VectorNormalize(dir);

							G_Knockdown(other, ent, dir, 50, qtrue);
						}
						else
						{
							pain_anim = G_PickPainAnim(other, impact_pos, hit_loc);

							int parts = SETANIM_BOTH;
							if (PM_CrouchAnim(other->client->ps.legsAnim) ||
								PM_InCartwheel(other->client->ps.legsAnim))
							{
								parts = SETANIM_LEGS;
							}
							NPC_SetAnim(other, parts, pain_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							other->client->ps.torsoAnimTimer = 400;
						}
					}
					other->client->painCooldownTime = level.time + 2000;// 2 second cooldown on pain anims
				}
			}

			// DEMP2 special behaviour
			if (ent->s.weapon == WP_DEMP2 && otherValid && other->client)
			{
				if (other->client->NPC_class == CLASS_SABOTEUR)
				{
					Saboteur_Decloak(other, Q_irand(3000, 10000));

					if (ent->methodOfDeath == MOD_DEMP2_ALT && other->NPC)
					{
						other->NPC->aiFlags &= ~NPCAI_SHIELDS;
					}
				}

				if (other->client->NPC_class == CLASS_VEHICLE)
				{
					if (other->m_pVehicle &&
						other->m_pVehicle->m_pVehicleInfo &&
						(other->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
							(other->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER &&
								ent->classname &&
								Q_stricmp("vehicle_proj", ent->classname) == 0)) &&
						!FighterIsLanded(other->m_pVehicle, &other->client->ps) &&
						!(other->spawnflags & 2))
					{
						if (other->client->ps.electrifyTime > level.time)
						{
							other->client->ps.electrifyTime += Q_irand(1500, 2000);
							if (other->client->ps.electrifyTime > level.time + 4000)
							{
								other->client->ps.electrifyTime = level.time + 4000;
							}
						}
						else
						{
							other->client->ps.electrifyTime = level.time + Q_irand(1500, 2000);
						}
					}
				}
				else if (other->client->ps.powerups[PW_CLOAKED])
				{
					// Cloaked player/NPC hit by DEMP2
					player_Decloak(other);
					Jedi_Decloak(other);

					if (ent->methodOfDeath == MOD_DEMP2_ALT)
					{
						other->client->cloakToggleTime = Q3_INFINITE;
					}
					else
					{
						other->client->cloakToggleTime = level.time + Q_irand(3000, 10000);
					}
				}
			}
		}
	}

	// Impact event (safe even if 'other' is NULL)
	if (otherValid && other->client && other->takedamage)
	{
		G_AddEvent(ent, EV_MISSILE_HIT, DirToByte(normal));
		ent->s.otherEntityNum = other->s.number;
	}
	else
	{
		G_AddEvent(ent, EV_MISSILE_MISS, DirToByte(normal));
		ent->s.otherEntityNum = otherValid ? other->s.number : ENTITYNUM_NONE;
	}

	VectorCopy(normal, ent->pos1);

	if (ent->owner)
	{
		AddSoundEvent(ent->owner, ent->currentOrigin, 256, AEL_SUSPICIOUS, qfalse, qtrue);
		AddSightEvent(ent->owner, ent->currentOrigin, 512, AEL_DISCOVERED, 75);
	}

	ent->freeAfterEvent = qtrue;
	ent->s.eType = ET_GENERAL;

	VectorCopy(impact_pos, ent->s.pos.trBase);
	G_SetOrigin(ent, impact_pos);

	if (ent->splashDamage)
	{
		// SJE cg_clothMapExplosion: the cgame blows the cloth for this blast from the impact event above (CG_ClothBlast),
		// if the missile's weapon has one there and no vehicle weapon's own impact replaces it (CG_VehicleWeaponImpact):
		// then its radius damage is not a map explosion as well
		extern qboolean g_clothBlastByCgame;
		float clothRadius = 0, clothStrength = 0;
		g_clothBlastByCgame = !(ent->s.otherentityNum2 && g_vehWeaponInfo[ent->s.otherentityNum2].iImpactFX)
			&& CG_ClothBlastSize(ent->s.weapon, ent->alt_fire, &clothRadius, &clothStrength) ? qtrue : qfalse;
		G_RadiusDamage(impact_pos, ent->owner, ent->splashDamage,
			ent->splashRadius, other, ent->splashMethodOfDeath);
		g_clothBlastByCgame = qfalse;
	}

	if (ent->s.weapon == WP_NOGHRI_STICK)
	{
		G_SpawnNoghriGasCloud(ent);
	}

	gi.linkentity(ent);
}

//------------------------------------------------
static void g_missile_add_alerts(gentity_t* ent)
{
#else
	if (ent->splashDamage ||
		ent->splashRadius ||
		ent->methodOfDeath == MOD_SABER &&
		ent->methodOfDeath != MOD_REPEATER_ALT &&
		ent->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH &&
		ent->methodOfDeath != MOD_ROCKET &&
		ent->methodOfDeath != MOD_ROCKET_SPLASH &&
		ent->methodOfDeath != MOD_CONC_ALT &&
		ent->methodOfDeath != MOD_THERMAL &&
		ent->methodOfDeath != MOD_THERMAL_SPLASH &&
		ent->methodOfDeath != MOD_DEMP2 &&
		ent->methodOfDeath != MOD_DEMP2_ALT &&
		ent->methodOfDeath != MOD_SEEKER &&
		ent->methodOfDeath != MOD_CONC)
	{
		return qfalse;
	}

	return qtrue;
}

static void G_MissileAddAlerts(gentity_t* ent)
{
#endif
	//Add the event
	if (ent->s.weapon == WP_THERMAL && (ent->delay - level.time < 2000 || ent->s.pos.trType == TR_INTERPOLATE))
	{
		//a thermal about to explode or rolling
		if (ent->delay - level.time < 500)
		{
			//half a second before it explodes!
			AddSoundEvent(ent->owner, ent->SHR_currentOrigin, ent->splashRadius * 2, AEL_DANGER_GREAT, qfalse, qtrue);
			AddSightEvent(ent->owner, ent->SHR_currentOrigin, ent->splashRadius * 2, AEL_DANGER_GREAT, 20);
		}
		else
		{
			//2 seconds until it explodes or it's rolling
			AddSoundEvent(ent->owner, ent->SHR_currentOrigin, ent->splashRadius * 2, AEL_DANGER, qfalse, qtrue);
			AddSightEvent(ent->owner, ent->SHR_currentOrigin, ent->splashRadius * 2, AEL_DANGER, 20);
		}
	}
	else
	{
#ifdef SP_GAME
		AddSoundEvent(ent->owner, ent->currentOrigin, 128, AEL_DISCOVERED);
#else
		AddSoundEvent(ent->owner, ent->r.currentOrigin, 128, AEL_DISCOVERED, qfalse, qtrue);
#endif
		AddSightEvent(ent->owner, ent->SHR_currentOrigin, 256, AEL_DISCOVERED, 40);
	}
}

#ifdef SP_GAME
extern int WP_SaberBlockCost(gentity_t* defender, const gentity_t* attacker, vec3_t hit_locs);

//------------------------------------------------------
static void G_MissileImpact(gentity_t* ent, trace_t* trace, const int hit_loc = HL_NONE)
{
	vec3_t diff = {};

	gentity_t* other = &g_entities[trace->entityNum];

	if (other == ent)
	{
		assert(0 && "missile hit itself!!!");
		return;
	}
	if (trace->plane.normal[0] == 0.0f &&
		trace->plane.normal[1] == 0.0f &&
		trace->plane.normal[2] == 0.0f)
	{
		//model moved into missile in flight probably...
		trace->plane.normal[0] = -ent->s.pos.trDelta[0];
		trace->plane.normal[1] = -ent->s.pos.trDelta[1];
		trace->plane.normal[2] = -ent->s.pos.trDelta[2];
		VectorNormalize(trace->plane.normal);
	}

	if (ent->owner && (other->takedamage || other->client))
	{
		if (!ent->lastEnemy || ent->lastEnemy == ent->owner)
		{
			//a missile that was not reflected or, if so, still is owned by original owner
			if (LogAccuracyHit(other, ent->owner))
			{
				ent->owner->client->ps.persistant[PERS_ACCURACY_HITS]++;
			}
			if (ent->owner->client && !ent->owner->s.number)
			{
				if (W_AccuracyLoggableWeapon(ent->s.weapon, qfalse, ent->methodOfDeath))
				{
					ent->owner->client->sess.missionStats.hits++;
				}
			}
		}
	}
	// check for bounce
	//OR: if the surfaceParm is has a reflect property (magnetic shielding) and the missile isn't an exploding missile
	auto bounce = static_cast<qboolean>(!other->takedamage && ent->s.eFlags & (EF_BOUNCE | EF_BOUNCE_HALF)
		|| (trace->surfaceFlags & SURF_FORCEFIELD || other->flags & FL_SHIELDED)
		&& !ent->splashDamage && !ent->splashRadius && ent->s.weapon != WP_NOGHRI_STICK);

	//
	// Beskar / Boba special bounce flags
	//
	qboolean beskar = G_IsBeskarDeflect(ent, other);
	qboolean boba_fett = G_IsBobaDeflect(ent, other);

	if (ent->dflags & DAMAGE_HEAVY_WEAP_CLASS)
	{
		// heavy class missiles generally never bounce.
		bounce = qfalse;
		beskar = qfalse;
		boba_fett = qfalse;
	}

	if (other->flags & (FL_DMG_BY_HEAVY_WEAP_ONLY | FL_SHIELDED))
	{
		// Dumb assumption, but I guess we must be a shielded ion_cannon??  We should probably verify
		// if it's an ion_cannon that's Heavy Weapon only, we don't want to make it shielded do we...?
		if (strcmp("misc_ion_cannon", other->classname) == 0 && other->flags & FL_SHIELDED)
		{
			// Anything will bounce off of us.
			bounce = qtrue;

			// Not exactly the debounce time, but rather the impact time for the shield effect...play effect for 1 second
			other->painDebounceTime = level.time + 1000;
		}
	}

	if (ent->s.weapon == WP_DEMP2)
	{
		// demp2 shots can never bounce
		bounce = qfalse;
		beskar = qfalse;
		boba_fett = qfalse;

		// in fact, alt-charge shots will not call the regular impact functions
		if (ent->alt_fire)
		{
			// detonate at the trace end
			VectorCopy(trace->endpos, ent->currentOrigin);
			VectorCopy(trace->plane.normal, ent->pos1);
			DEMP2_AltDetonate(ent);
			return;
		}
	}

	if ((beskar || boba_fett) &&
		other->health > 0 &&
		!PM_PainAnim(other->client->ps.torsoAnim) &&
		!BG_InDeathAnim(other->client->ps.torsoAnim) &&
		!PM_InKataAnim(other->client->ps.legsAnim) &&
		!PM_InKataAnim(other->client->ps.torsoAnim) &&
		!PM_InKnockDown(&other->client->ps) &&
		!WP_DoingForcedAnimationForForcePowers(other))
	{
		bounce = qfalse;
		// Check to see if there is a bounce count
		if (ent->bounceCount)
		{
			// decrement number of bounces and then see if it should be done bouncing
			if (!--ent->bounceCount)
			{
				// He (or she) will bounce no more (after this current bounce, that is).
				ent->s.eFlags &= ~(EF_BOUNCE | EF_BOUNCE_HALF);
			}
		}

		G_BounceMissile(ent, trace);

		if (Q_irand(0, 3))
		{// 75% chance to play pain anim
			if (PM_CrouchAnim(other->client->ps.legsAnim))
			{
				vec3_t dir = {};
				VectorSubtract(ent->currentOrigin, other->currentOrigin, dir);
				VectorNormalize(dir);

				G_Knockdown(other, ent, dir, 50, qtrue);
			}
			else
			{
				NPC_SetAnim(other, SETANIM_TORSO, Q_irand(BOTH_PAIN2, BOTH_PAIN3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				other->client->ps.torsoAnimTimer = 400;
			}
		}

		if (ent->owner)
		{
			g_missile_add_alerts(ent);
		}
		G_MissileBounceBeskarEffect(ent, trace->plane.normal);
		return;
	}

	if (bounce)
	{
		// Check to see if there is a bounce count
		if (ent->bounceCount)
		{
			// decrement number of bounces and then see if it should be done bouncing
			if (!--ent->bounceCount)
			{
				// He (or she) will bounce no more (after this current bounce, that is).
				ent->s.eFlags &= ~(EF_BOUNCE | EF_BOUNCE_HALF);
			}
		}

		if (other->NPC)
		{
			G_Damage(other, ent, ent->owner, ent->currentOrigin, ent->s.pos.trDelta, 0, DAMAGE_NO_DAMAGE, MOD_UNKNOWN);
		}

		G_BounceMissile(ent, trace);

		if (ent->owner)
		{
			g_missile_add_alerts(ent);
		}
		G_Missile_Bounce_Effect(ent, trace->endpos, trace->plane.normal,
			static_cast<qboolean>(trace->entityNum == ENTITYNUM_WORLD));

		return;
	}

	if (other->s.number < MAX_CLIENTS || G_ControlledByPlayer(other))
	{
		// I would glom onto the EF_BOUNCE code section above, but don't feel like risking breaking something else
		if (!other->takedamage && ent->s.eFlags & EF_BOUNCE_SHRAPNEL
			|| trace->surfaceFlags & SURF_FORCEFIELD && !ent->splashDamage && !ent->splashRadius)
		{
			if (!(other->contents & CONTENTS_LIGHTSABER))
			{
				G_BounceMissile(ent, trace);

				if (--ent->bounceCount < 0)
				{
					ent->s.eFlags &= ~EF_BOUNCE_SHRAPNEL;
				}
				G_Missile_Bounce_Effect(ent, trace->endpos, trace->plane.normal,
					static_cast<qboolean>(trace->entityNum == ENTITYNUM_WORLD));
				return;
			}
		}
	}
	else
	{
		// I would glom onto the EF_BOUNCE code section above, but don't feel like risking breaking something else
		if (!other->takedamage && ent->s.eFlags & EF_BOUNCE_SHRAPNEL
			|| trace->surfaceFlags & SURF_FORCEFIELD && !ent->splashDamage && !ent->splashRadius)
		{
			if (!(other->contents & CONTENTS_LIGHTSABER)
				|| g_spskill->integer <= 0 //on easy, it reflects all shots
				|| g_spskill->integer == 1 && ent->s.weapon != WP_FLECHETTE && ent->s.weapon != WP_DEMP2
				|| g_spskill->integer >= 2 && ent->s.weapon != WP_FLECHETTE && ent->s.weapon != WP_DEMP2
				&& ent->s.weapon != WP_BOWCASTER && ent->s.weapon != WP_REPEATER && ent->s.weapon != WP_Z6_ROTARY_CANNON)
			{
				G_BounceMissile(ent, trace);

				if (--ent->bounceCount < 0)
				{
					ent->s.eFlags &= ~EF_BOUNCE_SHRAPNEL;
				}
				G_Missile_Bounce_Effect(ent, trace->endpos, trace->plane.normal,
					static_cast<qboolean>(trace->entityNum == ENTITYNUM_WORLD));
				return;
			}
		}
	}

	if ((!other->takedamage || other->client && other->health <= 0)
		&& ent->s.weapon == WP_THERMAL
		&& !ent->alt_fire)
	{
		//rolling thermal det - FIXME: make this an eFlag like bounce & stick!!!
		if (ent->owner)
		{
			g_missile_add_alerts(ent);
		}
		return;
	}

	// check for sticking
	if (ent->s.eFlags & EF_MISSILE_STICK)
	{
		if (ent->owner)
		{
			//Add the event
			if (ent->s.weapon == WP_TRIP_MINE)
			{
				AddSoundEvent(ent->owner, ent->currentOrigin, ent->splashRadius / static_cast<float>(2), AEL_DISCOVERED, qfalse, qtrue);
				AddSightEvent(ent->owner, ent->currentOrigin, ent->splashRadius * 2, AEL_DISCOVERED, 60);
			}
			else
			{
				AddSoundEvent(ent->owner, ent->currentOrigin, 128, AEL_DISCOVERED, qfalse, qtrue);
				AddSightEvent(ent->owner, ent->currentOrigin, 256, AEL_DISCOVERED, 10);
			}
		}

		g_missile_stick(ent, other, trace);
		return;
	}

	if (strcmp(ent->classname, "hook") == 0)
	{
		vec3_t v{};
		gentity_t* nent = G_Spawn();

		if (other->client || other->s.eType == ET_MOVER)
		{
			G_PlayEffect("blaster/flesh_impact", ent->currentOrigin);

			if (other->takedamage && other->client)
			{
				G_Damage(other, ent, ent, v, ent->currentOrigin, TASER_DAMAGE, DAMAGE_NO_KNOCKBACK, MOD_IMPACT);

				GEntity_PainFunc(other, ent, ent, other->currentOrigin, 0, MOD_IMPACT);

				// the hook yanks him off his feet towards the grappler, as force pull does (as MD)
				if (other->health > 0 && ent->parent && ent->parent->client && other != ent->parent)
				{
					vec3_t pull_dir = {};
					VectorSubtract(ent->parent->currentOrigin, other->currentOrigin, pull_dir);
					pull_dir[2] = 0;
					VectorNormalize(pull_dir);

					G_Knockdown(other, ent->parent, pull_dir, 300, qtrue);

					if (PM_InKnockDown(&other->client->ps))
					{
						// dragged about 5 feet (~60 units) towards the grappler: no ground friction while pm_time runs
						VectorScale(pull_dir, 240.0f, other->client->ps.velocity);
						other->client->ps.velocity[2] = 100.0f;
						other->client->ps.pm_time = 250;
						other->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
					}
				}
			}
			nent->s.otherentityNum2 = other->s.number;
			ent->enemy = other;
			v[0] = other->currentOrigin[0] + (other->mins[0] + other->maxs[0]) * 0.5f;
			v[1] = other->currentOrigin[1] + (other->mins[1] + other->maxs[1]) * 0.5f;
			v[2] = other->currentOrigin[2] + (other->mins[2] + other->maxs[2]) * 0.5f;
			SnapVectorTowards(v, ent->s.pos.trBase); // save net bandwidth
		}
		else
		{
			VectorCopy(trace->endpos, v);
			G_PlayEffect("impacts/droid_impact1", ent->currentOrigin);
			ent->enemy = nullptr;
		}

		SnapVectorTowards(v, ent->s.pos.trBase);

		nent->freeAfterEvent = qtrue;
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GRAPPLE;

		G_SetOrigin(ent, v);
		G_SetOrigin(nent, v);

		ent->e_ThinkFunc = thinkF_Weapon_HookThink;
		ent->nextthink = level.time + FRAMETIME;

		if (!other->takedamage)
		{
			ent->parent->client->ps.pm_flags |= PMF_GRAPPLE_PULL;
			VectorCopy(ent->currentOrigin, ent->parent->client->ps.lastHitLoc);
		}

		gi.linkentity(ent);
		gi.linkentity(nent);

		return;
	}

	if (strcmp(ent->classname, "stun") == 0)
	{
		vec3_t v{};
		gentity_t* nent = G_Spawn();

		if (other->client || other->s.eType == ET_MOVER)
		{
			G_PlayEffect("stunBaton/flesh_impact", ent->currentOrigin);
			nent->s.otherentityNum2 = other->s.number;
			ent->enemy = other;

			if (other->takedamage && other->client)
			{
				other->client->stunDamage = 40;
				other->client->stunTime = level.time + 1000;
				if (other->client->ps.powerups[PW_SHOCKED] < level.time + 100)
				{
					// ... do the effect for a split second for some more feedback
					other->s.powerups |= 1 << PW_SHOCKED;
					other->client->ps.powerups[PW_SHOCKED] = level.time + 4000;
				}

				G_Damage(other, ent, ent, v, ent->currentOrigin, TASER_DAMAGE, DAMAGE_NO_KNOCKBACK, MOD_ELECTROCUTE);

				if (other->client->ps.stats[STAT_HEALTH] <= 0) // if we are dead
				{
					vec3_t spot = {};

					VectorCopy(other->currentOrigin, spot);

					other->flags |= FL_DISINTEGRATED;
					other->svFlags |= SVF_BROADCAST;
					gentity_t* tent = G_TempEntity(spot, EV_DISINTEGRATION);
					tent->s.eventParm = PW_DISRUPTION;
					tent->svFlags |= SVF_BROADCAST;
					tent->owner = other;

					if (other->playerModel >= 0)
					{
						// don't let 'em animate
						gi.G2API_PauseBoneAnimIndex(&other->ghoul2[other->playerModel], other->rootBone, level.time);
						gi.G2API_PauseBoneAnimIndex(&other->ghoul2[other->playerModel], other->motionBone, level.time);
						gi.G2API_PauseBoneAnimIndex(&other->ghoul2[other->playerModel], other->lowerLumbarBone,
							level.time);
					}

					//not solid anymore
					other->contents = 0;
					other->maxs[2] = -8;

					//need to pad deathtime some to stick around long enough for death effect to play
					if (other->NPC) // the player has no NPC data: killing the player crashed here
					{
						other->NPC->timeOfDeath = level.time + 2000;
					}
				}
				else
				{
					G_KnockOver(other, nent, v, 25, qtrue);
				}
			}
		}
		else
		{
			VectorCopy(trace->endpos, v);
			G_PlayEffect("impacts/droid_impact1", ent->currentOrigin);
			ent->enemy = nullptr;
		}

		nent->freeAfterEvent = qtrue;
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GENERAL;

		G_SetOrigin(ent, v);
		G_SetOrigin(nent, v);

		gi.linkentity(ent);
		gi.linkentity(nent);

		return;
	}

	// (2026-12-04) d_blockinfo 2: every bolt that reaches the player - blocked or not, and the state that decides it (Jace:
	// the player's bolt blocking holding block nearly gone since the BOTH_BOLT_BLOCK_ anims, SJE SP)
	if (d_blockinfo->integer >= 2 && other && other->client && other->s.number == 0 && ent->s.eType == ET_MISSILE)
	{
		const playerState_t& bps = other->client->ps;
		const int would_block = wp_saber_must_block(other, ent, qfalse, trace->endpos, -1, -1);
		vec3_t bolt_from = {}, bolt_dir = {}; // (as wp_saber_must_block: where the bolt comes from)
		VectorCopy(ent->s.pos.trDelta, bolt_dir);
		VectorNormalize(bolt_dir);
		VectorMA(other->currentOrigin, -64.0f, bolt_dir, bolt_from);
		gi.Printf("bolt at player: %s | holdblock %d weaponstate %d inflight %d saberMove %d torso %s (%d ms) weaponTime %d | bp %d cost %d | infront %d forced %d\n",
			would_block ? S_COLOR_GREEN "BLOCK" S_COLOR_WHITE : S_COLOR_RED "NO BLOCK" S_COLOR_WHITE,
			(bps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0, bps.weaponstate, bps.saberInFlight, bps.saberMove,
			bps.torsoAnim >= 0 && bps.torsoAnim < MAX_ANIMATIONS ? animTable[bps.torsoAnim].name : "?", bps.torsoAnimTimer,
			bps.weaponTime, bps.blockPoints, WP_SaberBlockCost(other, ent, trace->endpos),
			InFront(bolt_from, other->currentOrigin, other->client->ps.viewangles, SABER_REFLECT_MISSILE_CONE),
			WP_DoingForcedAnimationForForcePowers(other));
	}
	// check for hitting a lightsaber
	if (other->client && wp_saber_must_block(other, ent, qfalse, trace->endpos, -1, -1)
		&& !WP_DoingForcedAnimationForForcePowers(other))
	{
		//play projectile block animation
		// (the blocker's own buttons: pm->cmd is whoever ran his move last, and points at old stack memory here)
		if (other->client && !PM_SaberInAttack(other->client->ps.saberMove)
			|| other->client && (other->client->usercmd.buttons & BUTTON_USE_FORCE
				|| other->client->usercmd.buttons & BUTTON_FORCEGRIP
				|| other->client->usercmd.buttons & BUTTON_DASH
				|| other->client->usercmd.buttons & BUTTON_FORCE_LIGHTNING))
		{
			other->client->ps.weaponTime = 0;
		}

		VectorSubtract(ent->currentOrigin, other->currentOrigin, diff);
		VectorNormalize(diff);

		WP_HandleBoltBlock(other, ent, diff);

		// other is the blocker himself here (a body hit), not a saber: other->owner was always NULL, so the block
		// stats and SEF_DEFLECTED (for the Jedi AI) never counted these blocks
		if (!other->s.number)
		{
			other->client->sess.missionStats.saberBlocksCnt++;
		}
		other->client->ps.saberEventFlags |= SEF_DEFLECTED;

		//do the effect, along the bolt's new flight (it was given the hit surface's normal)
		VectorCopy(ent->s.pos.trDelta, diff);
		VectorNormalize(diff);
		G_MissileReflectEffect(ent, diff);

		return;
	}
	if (other->contents & CONTENTS_LIGHTSABER)
	{
		//hit this person's saber, so.. (the block counts below, once it is a block: it counted every bolt that
		// touched the blade, from behind too)
		if (other && other->owner && other->owner->takedamage && other->owner->client &&
			(!ent->splashDamage || !ent->splashRadius) &&
			ent->s.weapon != WP_ROCKET_LAUNCHER &&
			ent->s.weapon != WP_THERMAL &&
			ent->s.weapon != WP_TRIP_MINE &&
			ent->s.weapon != WP_DET_PACK &&
			ent->s.weapon != WP_NOGHRI_STICK &&
			ent->methodOfDeath != MOD_REPEATER_ALT &&
			ent->methodOfDeath != MOD_FLECHETTE_ALT &&
			ent->methodOfDeath != MOD_CONC &&
			ent->methodOfDeath != MOD_CONC_ALT)
		{
			if (!other->owner || !other->owner->client || other->owner->client->ps.saberInFlight
				|| InFront(ent->currentOrigin, other->owner->currentOrigin, other->owner->client->ps.viewangles, SABER_REFLECT_MISSILE_CONE)
				&& !WP_DoingForcedAnimationForForcePowers(other))
			{
				//Jedi cannot block shots from behind!
				VectorSubtract(ent->currentOrigin, other->currentOrigin, diff);
				VectorNormalize(diff);

				if (other->owner->client && !PM_SaberInAttack(other->owner->client->ps.saberMove)
					|| other->owner->client && (other->owner->client->usercmd.buttons & BUTTON_USE_FORCE
						|| other->owner->client->usercmd.buttons & BUTTON_FORCEGRIP
						|| other->owner->client->usercmd.buttons & BUTTON_DASH
						|| other->owner->client->usercmd.buttons & BUTTON_FORCE_LIGHTNING))
				{
					other->owner->client->ps.weaponTime = 0;
				}

				WP_HandleBoltBlock(other, ent, diff);

				if (!other->owner->s.number)
				{
					other->owner->client->sess.missionStats.saberBlocksCnt++;
				}
				other->owner->client->ps.saberEventFlags |= SEF_DEFLECTED;
				//do the effect, along the bolt's new flight
				VectorCopy(ent->s.pos.trDelta, diff);
				VectorNormalize(diff);
				G_MissileReflectEffect(ent, diff);

				return;
			}
		}
		else
		{
			//still do the bounce effect
			G_MissileReflectEffect(ent, trace->plane.normal);
		}
	}
	G_MissileImpacted(ent, other, trace->endpos, trace->plane.normal, hit_loc);
}

/*
================
g_explode_missile

Explode a missile without an impact
================
*/
void g_explode_missile(gentity_t* ent)
{
	vec3_t dir{};
	vec3_t origin = {};

	EvaluateTrajectory(&ent->s.pos, level.time, origin);
#else
/*
=================
G_ClothMapBlast

SJE cg_clothMapExplosion (as SP): radius damage that is not a missile's own blast - an exploding crate, barrel or
breakable, a det pack, a turret, a vehicle, a damaging map effect - blows the capes and robes near it (EV_CLOTH_BLAST,
cg_event.c CG_ClothMapBlast). Lasting damage (gas, fire, lava) and tiny pops are not blasts.
g_clothBlastByCgame: set around the radius damage of a missile whose blast the cgame already sends from its impact
event (G_ClothBlastByCgame); g_radius_damage takes it back at once, so an explosion that one sets off (a chain of
crates) is the map's again.
=================
*/
qboolean g_clothBlastByCgame = qfalse;

qboolean G_ClothBlastByCgame(const gentity_t* ent)
{
	float radius, strength;
	return !ent->s.emplacedOwner
		&& BG_ClothBlastSize(ent->s.weapon, ent->s.eFlags & EF_ALT_FIRING ? qtrue : qfalse, &radius, &strength) ? qtrue : qfalse;
}

void G_ClothMapBlast(vec3_t origin, const float damage, const float radius, const int mod)
{
	if (mod == MOD_GAS || mod == MOD_BURNING || mod == MOD_LAVA || damage < 5.0f || radius < 24.0f)
	{
		return;
	}
	gentity_t* te = G_TempEntity(origin, EV_CLOTH_BLAST);
	te->s.origin2[0] = damage;
	te->s.origin2[1] = radius;
}

/*
================
g_explode_missile

Explode a missile without an impact
================
*/
void g_explode_missile(gentity_t* ent)
{
	vec3_t dir = { 0 };
	vec3_t origin = { 0 };

	BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);
#endif
	SnapVector(origin);
	G_SetOrigin(ent, origin);

	// we don't have a valid direction, so just point straight up
	dir[0] = dir[1] = 0;
	dir[2] = 1;

#ifdef SP_GAME
	if (ent->owner) //&& ent->owner->s.number == 0 )
	{
		//Add the event
		AddSoundEvent(ent->owner, ent->currentOrigin, 256, AEL_DISCOVERED, qfalse, qtrue);
		AddSightEvent(ent->owner, ent->currentOrigin, 512, AEL_DISCOVERED, 100);
	}

	// splash damage
	if (ent->splashDamage)
	{
		G_RadiusDamage(ent->currentOrigin, ent->owner, ent->splashDamage, ent->splashRadius, nullptr,
			ent->splashMethodOfDeath);
	}

	G_FreeEntity(ent);
#else
	ent->s.eType = ET_GENERAL;
	G_AddEvent(ent, EV_MISSILE_MISS, DirToByte(dir));

	ent->freeAfterEvent = qtrue;

	ent->takedamage = qfalse;
	// splash damage
	if (ent->splashDamage)
	{
		if (ent->s.eType == ET_MISSILE //missile
			&& ent->s.eFlags & EF_JETPACK_ACTIVE //vehicle missile
			&& ent->r.ownerNum < MAX_CLIENTS) //valid client owner
		{
			//set my parent to my owner for purposes of damage credit...
			ent->parent = &g_entities[ent->r.ownerNum];
		}
		g_clothBlastByCgame = G_ClothBlastByCgame(ent);	// not a map explosion: its EV_MISSILE_MISS above blows the cloth
		const qboolean splashHit = g_radius_damage(ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius, ent,
			ent, ent->splashMethodOfDeath);
		g_clothBlastByCgame = qfalse;
		if (splashHit)
		{
			if (ent->parent)
			{
				g_entities[ent->parent->s.number].client->accuracy_hits++;
			}
			else if (ent->activator)
			{
				g_entities[ent->activator->s.number].client->accuracy_hits++;
			}
		}
	}

	trap->LinkEntity((sharedEntity_t*)ent);
#endif
}

static void g_run_stuck_missile(gentity_t* ent)
{
	if (ent->takedamage)
	{
		if (ent->s.groundEntityNum >= 0 && ent->s.groundEntityNum < ENTITYNUM_WORLD)
		{
			gentity_t* other = &g_entities[ent->s.groundEntityNum];

			if (!VectorCompare(vec3_origin, other->s.pos.trDelta) && other->s.pos.trType != TR_STATIONARY ||
				!VectorCompare(vec3_origin, other->s.apos.trDelta) && other->s.apos.trType != TR_STATIONARY)
			{
				//thing I stuck to is moving or rotating now, kill me
				G_Damage(ent, other, other, NULL, NULL, 99999, 0, MOD_CRUSH);
				return;
			}
		}
	}
	// check think function
	G_RunThink(ent);
}

#ifdef SP_GAME
/*
==================

G_GroundTrace

==================
*/
static int g_ground_trace(const gentity_t* ent, pml_t* p_pml)
{
	vec3_t point{};
	trace_t trace;

	point[0] = ent->currentOrigin[0];
	point[1] = ent->currentOrigin[1];
	point[2] = ent->currentOrigin[2] - 0.25;

	gi.trace(&trace, ent->currentOrigin, ent->mins, ent->maxs, point, ent->s.number, ent->clipmask,
		static_cast<EG2_Collision>(0), 0);
	p_pml->groundTrace = trace;

	// do something corrective if the trace starts in a solid...
	if (trace.allsolid)
	{
		p_pml->groundPlane = qfalse;
		p_pml->walking = qfalse;
		return ENTITYNUM_NONE;
	}

	// if the trace didn't hit anything, we are in free fall
	if (trace.fraction == 1.0)
	{
		p_pml->groundPlane = qfalse;
		p_pml->walking = qfalse;
		return ENTITYNUM_NONE;
	}

	// check if getting thrown off the ground
	if (ent->s.pos.trDelta[2] > 0 && DotProduct(ent->s.pos.trDelta, trace.plane.normal) > 10)
	{
		p_pml->groundPlane = qfalse;
		p_pml->walking = qfalse;
		return ENTITYNUM_NONE;
	}

	// slopes that are too steep will not be considered on ground
	if (trace.plane.normal[2] < MIN_WALK_NORMAL)
	{
		p_pml->groundPlane = qtrue;
		p_pml->walking = qfalse;
		return ENTITYNUM_NONE;
	}

	p_pml->groundPlane = qtrue;
	p_pml->walking = qtrue;

	return trace.entityNum;
}

static void g_clip_velocity(vec3_t in, vec3_t normal, vec3_t out, const float overbounce)
{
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
}

/*
==================

g_roll_missile

reworking the rolling object code,
still needs to stop bobbling up & down,
need to get roll angles right,
and need to maybe make the transfer of velocity happen on impacts?
Also need bounce sound for bounces off a floor.
Also need to not bounce as much off of enemies
Also gets stuck inside thrower if looking down when thrown

==================
*/
constexpr auto MAX_CLIP_PLANES = 5;
constexpr auto BUMPCLIP = 1.5f;

//------------------------------------------------------------------------------
// g_roll_missile
//
// Simulates a missile rolling / bouncing along the world:
//  - Applies gravity over the frame
//  - Slides along ground if grounded
//  - Handles up to 4 bump iterations with clip planes
//  - Calls G_MissileImpact when hitting damageable entities or sabers
//
// Behaviour preserved; structure cleaned; NULL/array safety improved.
//------------------------------------------------------------------------------
static void g_roll_missile(gentity_t* ent)
{
	if (!ent)
	{
		return;
	}

	int     numplanes = 0;
	vec3_t  planes[MAX_CLIP_PLANES] = {};
	vec3_t  primal_velocity = {};
	vec3_t  end_velocity = {};
	trace_t trace;
	pml_t   obj_pml;
	float   bounce_amt = 0.0f;

	memset(&obj_pml, 0, sizeof(obj_pml));
	memset(planes, 0, sizeof(planes));

	// Ground info for this entity
	g_ground_trace(ent, &obj_pml);

	obj_pml.frametime = (level.time - level.previousTime) * 0.001f;

	constexpr int numbumps = 4;

	// Initial velocity
	VectorCopy(ent->s.pos.trDelta, primal_velocity);
	VectorCopy(ent->s.pos.trDelta, end_velocity);

	// Apply gravity over the frame
	end_velocity[2] -= g_gravity->value * obj_pml.frametime;
	ent->s.pos.trDelta[2] = (ent->s.pos.trDelta[2] + end_velocity[2]) * 0.5f;
	primal_velocity[2] = end_velocity[2];

	// If on ground, slide along ground plane and dampen
	if (obj_pml.groundPlane)
	{
		g_clip_velocity(ent->s.pos.trDelta, obj_pml.groundTrace.plane.normal, ent->s.pos.trDelta, BUMPCLIP);
		VectorScale(ent->s.pos.trDelta, 0.9f, ent->s.pos.trDelta);
	}

	float time_left = obj_pml.frametime;

	// Never turn against the ground plane
	if (obj_pml.groundPlane)
	{
		numplanes = 1;
		VectorCopy(obj_pml.groundTrace.plane.normal, planes[0]);
	}
	else
	{
		numplanes = 0;
	}

	for (int bumpcount = 0; bumpcount < numbumps; bumpcount++)
	{
		vec3_t end = {};

		// Target position for this step
		VectorMA(ent->currentOrigin, time_left, ent->s.pos.trDelta, end);

		// Trace to target
		gi.trace(&trace, ent->currentOrigin, ent->mins, ent->maxs, end,
			ent->s.number, ent->clipmask, G2_RETURNONHIT, 10);

		// NOTE: Ghoul2 impacts can report allsolid; we must still process entity hits.
		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			gentity_t* hitEnt = &g_entities[trace.entityNum];

			if (hitEnt && (hitEnt->takedamage || (hitEnt->contents & CONTENTS_LIGHTSABER)))
			{
				G_MissileImpact(ent, &trace);

				if (ent->s.eType == ET_GENERAL)
				{
					// Missile exploded / converted
					return;
				}
			}
		}

		if (trace.allsolid)
		{
			// Don't build up falling damage, but allow sideways acceleration
			ent->s.pos.trDelta[2] = 0.0f;
			return;
		}

		if (trace.fraction > 0.0f)
		{
			// Actually moved some distance
			VectorCopy(trace.endpos, ent->currentOrigin);
		}

		if (trace.fraction == 1.0f)
		{
			// Moved the entire distance
			break;
		}

		time_left -= time_left * trace.fraction;

		if (numplanes >= MAX_CLIP_PLANES)
		{
			// Too many planes; stop
			VectorClear(ent->s.pos.trDelta);
			return;
		}

		// If this is the same plane we hit before, nudge velocity out along it
		int i = 0;
		for (i = 0; i < numplanes; i++)
		{
			if (DotProduct(trace.plane.normal, planes[i]) > 0.99f)
			{
				VectorAdd(trace.plane.normal, ent->s.pos.trDelta, ent->s.pos.trDelta);
				break;
			}
		}
		if (i < numplanes)
		{
			continue;
		}

		VectorCopy(trace.plane.normal, planes[numplanes]);
		numplanes++;

		// Modify velocity so it parallels all of the clip planes
		if (trace.entityNum < MAX_GENTITIES && g_entities[trace.entityNum].client)
		{
			// Hit a person: bounce less
			bounce_amt = OVERCLIP;
		}
		else
		{
			bounce_amt = BUMPCLIP;
		}

		for (i = 0; i < numplanes; i++)
		{
			vec3_t clip_velocity = {};
			vec3_t end_clip_velocity = {};
			const float into = DotProduct(ent->s.pos.trDelta, planes[i]);

			if (into >= 0.1f)
			{
				continue; // Move doesn't interact with this plane
			}

			// Track impact speed
			if (-into > pml.impactSpeed)
			{
				pml.impactSpeed = -into;
			}

			// Slide along the plane
			g_clip_velocity(ent->s.pos.trDelta, planes[i], clip_velocity, bounce_amt);
			g_clip_velocity(end_velocity, planes[i], end_clip_velocity, bounce_amt);

			// Check for second plane interaction
			for (int j = 0; j < numplanes; j++)
			{
				if (j == i)
				{
					continue;
				}

				if (DotProduct(clip_velocity, planes[j]) >= 0.1f)
				{
					continue;
				}

				// Clip to second plane
				g_clip_velocity(clip_velocity, planes[j], clip_velocity, bounce_amt);
				g_clip_velocity(end_clip_velocity, planes[j], end_clip_velocity, bounce_amt);

				// If it goes back into first plane, continue
				if (DotProduct(clip_velocity, planes[i]) >= 0.0f)
				{
					continue;
				}

				// Slide along the crease between the two planes
				vec3_t dir = {};
				CrossProduct(planes[i], planes[j], dir);
				VectorNormalize(dir);

				float d = DotProduct(dir, ent->s.pos.trDelta);
				VectorScale(dir, d, clip_velocity);

				CrossProduct(planes[i], planes[j], dir);
				VectorNormalize(dir);

				d = DotProduct(dir, end_velocity);
				VectorScale(dir, d, end_clip_velocity);

				// Check for third plane interaction
				for (int k = 0; k < numplanes; k++)
				{
					if (k == i || k == j)
					{
						continue;
					}

					if (DotProduct(clip_velocity, planes[k]) >= 0.1f)
					{
						continue;
					}

					// Triple-plane interaction: stop dead
					VectorClear(ent->s.pos.trDelta);
					return;
				}
			}

			// All interactions resolved; use clipped velocities
			VectorCopy(clip_velocity, ent->s.pos.trDelta);
			VectorCopy(end_clip_velocity, end_velocity);
			break;
		}

		// Slight damping each bump
		VectorScale(end_velocity, 0.975f, end_velocity);
	}

	// Final velocity for this frame
	VectorCopy(end_velocity, ent->s.pos.trDelta);
}

/*
================
g_run_missile

================
*/
extern void g_mover_touch_push_triggers(gentity_t* ent, vec3_t old_org);

void g_run_missile(gentity_t* ent)
{
	vec3_t old_org = {};
	trace_t tr;
	int tr_hit_loc = HL_NONE;

	if (ent->s.eFlags & EF_HELD_BY_SAND_CREATURE)
	{
		//in a sand creature's mouth
		if (ent->activator)
		{
			mdxaBone_t boltMatrix = {};
			// Getting the bolt here
			//in hand
			vec3_t scAngles = { 0 };
			scAngles[YAW] = ent->activator->currentAngles[YAW];
			gi.G2API_GetBoltMatrix(ent->activator->ghoul2, ent->activator->playerModel, ent->activator->gutBolt,
				&boltMatrix, scAngles, ent->activator->currentOrigin,
				cg.time ? cg.time : level.time,
				nullptr, ent->activator->s.modelScale);
			// Storing ent position, bolt position, and bolt axis
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent->currentOrigin);
			G_SetOrigin(ent, ent->currentOrigin);
		}
		// check think function
		G_RunThink(ent);
		return;
	}

	if (ent->e_ThinkFunc == thinkF_wp_stasis_missile_blow)
	{
		// held by Force Stasis (G_StasisMissile): it neither moves nor hits anything, its think does it all
		G_RunThink(ent);
		return;
	}

	VectorCopy(ent->currentOrigin, old_org);

	// get current position
	if (ent->s.pos.trType == TR_INTERPOLATE)
	{
		//rolling missile?
		g_roll_missile(ent);
		if (ent->s.eType != ET_GENERAL)
		{
			//didn't explode
			VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
			gi.trace(&tr, old_org, ent->mins, ent->maxs, ent->currentOrigin, ent->s.number, ent->clipmask,
				G2_RETURNONHIT, 10);
			if (VectorCompare(ent->s.pos.trDelta, vec3_origin))
			{
				VectorClear(ent->s.apos.trDelta);
			}
			else
			{
				vec3_t ang = {}, fwd_dir = {}, rt_dir = {};

				ent->s.apos.trType = TR_INTERPOLATE;
				VectorSet(ang, 0, ent->s.apos.trBase[1], 0);
				AngleVectors(ang, fwd_dir, rt_dir, nullptr);
				const float speed = VectorLength(ent->s.pos.trDelta) * 4;

				//HMM, this works along an axis-aligned dir, but not along diagonals
				//This is because when roll gets to 90, pitch becomes yaw, and vice-versa
				//Maybe need to just set the angles directly?
				ent->s.apos.trDelta[0] = DotProduct(fwd_dir, ent->s.pos.trDelta);
				ent->s.apos.trDelta[1] = 0; //never spin!
				ent->s.apos.trDelta[2] = DotProduct(rt_dir, ent->s.pos.trDelta);

				VectorNormalize(ent->s.apos.trDelta);
				VectorScale(ent->s.apos.trDelta, speed, ent->s.apos.trDelta);

				ent->s.apos.trTime = level.previousTime;
			}
		}
	}
	else
	{
		vec3_t origin = {};
		EvaluateTrajectory(&ent->s.pos, level.time, origin);
		// trace a line from the previous position to the current position,
		// ignoring interactions with the missile owner
		gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, origin,
			ent->owner ? ent->owner->s.number : ent->s.number, ent->clipmask, G2_COLLIDE, 10);

		if (tr.entityNum != ENTITYNUM_NONE)
		{
			const gentity_t* other = &g_entities[tr.entityNum];
			// check for hitting a lightsaber
			if (other->contents & CONTENTS_LIGHTSABER)
			{
				//hit a lightsaber bbox
				if (other->owner
					&& other->owner->client
					&& !other->owner->client->ps.saberInFlight
					&& (Q_irand(
						0, other->owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] * other->owner->client->ps.
						forcePowerLevel[FP_SABER_DEFENSE]) == 0
						|| !InFront(ent->currentOrigin, other->owner->currentOrigin,
							other->owner->client->ps.viewangles, SABER_REFLECT_MISSILE_CONE)))
				{
					//Jedi cannot block shots from behind!	//re-trace from here, ignoring the lightsaber
					gi.trace(&tr, tr.endpos, ent->mins, ent->maxs, origin, tr.entityNum, ent->clipmask, G2_RETURNONHIT,
						10);
				}
			}
		}

		VectorCopy(tr.endpos, ent->currentOrigin);
	}

	// get current angles
	VectorMA(ent->s.apos.trBase, (static_cast<double>(level.time) - ent->s.apos.trTime) * 0.001, ent->s.apos.trDelta, ent->s.apos.trBase);

	//FIXME: Rolling things hitting G2 polys is weird
	///////////////////////////////////////////////////////
	//?	if ( tr.fraction != 1 )
	{
		// did we hit or go near a Ghoul2 model?
		for (auto& i : tr.G2CollisionMap)
		{
			if (i.mEntityNum == -1)
			{
				break;
			}

			CCollisionRecord& coll = i;
			const gentity_t* hitEnt = &g_entities[coll.mEntityNum];

			// process collision records here...
			// make sure we only do this once, not for all the entrance wounds we might generate
			if (coll.mFlags & G2_FRONTFACE/* && !(hitModel)*/ && hitEnt->health)
			{
				if (tr_hit_loc == HL_NONE)
				{
					G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
						gi.G2API_GetSurfaceName(
							&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
							coll.mSurfaceIndex), &tr_hit_loc, coll.mCollisionPosition, nullptr,
						nullptr, ent->methodOfDeath);
				}

				break;
				// NOTE: the way this whole section was working, it would only get inside of this IF once anyway, might as well break out now
			}
		}
	}
	/////////////////////////////////////////////////////////

	if (tr.startsolid)
	{
		tr.fraction = 0;
	}

	gi.linkentity(ent);

	if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
	{
		//stuck missiles should check some special stuff
		g_run_stuck_missile(ent);
		return;
	}

	// check think function
	G_RunThink(ent);

	if (ent->s.eType != ET_MISSILE)
	{
		return; // exploded
	}

	if (ent->mass)
	{
		g_mover_touch_push_triggers(ent, old_org);
	}

	AddSightEvent(ent->owner, ent->currentOrigin, 512, AEL_DISCOVERED, 75);
	//wakes them up when see a shot passes in front of them
	if (!Q_irand(0, 10))
	{
		//not so often...
		if (ent->splashDamage && ent->splashRadius)
		{
			//I'm an exploder, let people around me know danger is coming
			if (ent->s.weapon == WP_TRIP_MINE)
			{
				//???
			}
			else
			{
				if (ent->s.weapon == WP_ROCKET_LAUNCHER && ent->e_ThinkFunc == thinkF_rocketThink)
				{
					//homing rocket- run like hell!
					AddSightEvent(ent->owner, ent->currentOrigin, ent->splashRadius, AEL_DANGER_GREAT, 50);
				}
				else
				{
					AddSightEvent(ent->owner, ent->currentOrigin, ent->splashRadius, AEL_DANGER, 50);
				}
				AddSoundEvent(ent->owner, ent->currentOrigin, ent->splashRadius, AEL_DANGER);
			}
		}
		else
		{
			//makes them run from near misses
			AddSightEvent(ent->owner, ent->currentOrigin, 48, AEL_DANGER, 50);
		}
	}

	if (tr.fraction == 1)
	{
		if (ent->s.weapon == WP_THERMAL && ent->s.pos.trType == TR_INTERPOLATE)
		{
			//a rolling thermal that didn't hit anything
			g_missile_add_alerts(ent);
		}
		return;
	}

	if (tr.fraction != 1)
	{
		// never explode or bounce on sky
		if (tr.surfaceFlags & SURF_NOIMPACT)
		{
			if (ent->parent && ent->parent->client && ent->parent->client->hook == ent)
			{
				ent->parent->client->hook = nullptr;
				ent->parent->client->hookhasbeenfired = qfalse;
				ent->parent->client->fireHeld = qfalse;
			}
			else if (ent->parent && ent->parent->client && ent->parent->client->stun == ent)
			{
				ent->parent->client->stun = nullptr;
				ent->parent->client->stunhasbeenfired = qfalse;
				ent->parent->client->stunHeld = qfalse;
			}
			else
			{
				G_FreeEntity(ent);
				return;
			}
		}
	}

	G_MissileImpact(ent, &tr, tr_hit_loc);
}

//===========================grapplemod===============================
constexpr auto MISSILE_PRESTEP_TIME = 50;
#else
/*
================
g_bounce_projectile
================
*/
void g_bounce_projectile(vec3_t start, vec3_t impact, vec3_t dir, vec3_t endout)
{
	vec3_t v = { 0 }, newv = { 0 };

	VectorSubtract(impact, start, v);
	const float dot = DotProduct(v, dir);
	VectorMA(v, -2 * dot, dir, newv);

	VectorNormalize(newv);
	VectorMA(impact, 8192, newv, endout);
}

//-----------------------------------------------------------------------------
gentity_t* CreateMissile(vec3_t org, vec3_t dir, const float vel, const int life, gentity_t* owner, const qboolean alt_fire)
{
	gentity_t* missile = G_Spawn();

	missile->nextthink = level.time + life;
	missile->think = G_FreeEntity;
	missile->s.eType = ET_MISSILE;
	missile->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	missile->parent = owner;
	missile->r.ownerNum = owner->s.number;
	//lmo tag owner info into state for duel Nox
	missile->s.otherEntityNum = owner->s.number;

	if (alt_fire)
	{
		missile->s.eFlags |= EF_ALT_FIRING;
	}

	missile->s.pos.trType = TR_LINEAR;
	missile->s.pos.trTime = level.time; // - MISSILE_PRESTEP_TIME;	// NOTE This is a Quake 3 addition over JK2
	missile->targetEnt = NULL;

	SnapVector(org);
	VectorCopy(org, missile->s.pos.trBase);
	{
		// weapon variants (2026-10-31): the shot carries the shooter's gun variant (its shot, impact effects and damage
		// scale, see G_WeaponVariantDamage) and flies at the variant's speed
		float speed = vel;
		const weaponVariant_t* wv = owner && owner->client
			? BG_GetWeaponVariant(owner->client->ps.weaponVariant, owner->client->ps.weapon) : NULL;

		if (wv)
		{
			missile->s.weaponVariant = owner->client->ps.weaponVariant;
			speed *= wv->fire[alt_fire ? 1 : 0].speedScale;
		}
		VectorScale(dir, speed, missile->s.pos.trDelta);
	}
	VectorCopy(org, missile->r.currentOrigin);
	SnapVector(missile->s.pos.trDelta);

	return missile;
}
//
// Computes full SP‑style hit‑location for MP.
//
static int G_ComputeHitLocation(const gentity_t* target, const vec3_t impact_point)
{
	if (!target || !target->client)
	{
		return HL_NONE;
	}

	// Store last hit location for effects
	VectorCopy(impact_point, target->client->ps.lastHitLoc);

	//
	// Vertical fraction of impact inside bounding box
	//
	float top = target->r.currentOrigin[2] + target->r.maxs[2];
	float bottom = target->r.currentOrigin[2] + target->r.mins[2];
	float height = top - bottom;

	float frac = 0.5f;
	if (height > 0.01f)
	{
		frac = (impact_point[2] - bottom) / height;
		if (frac < 0.0f) frac = 0.0f;
		if (frac > 1.0f) frac = 1.0f;
	}

	//
	// Left / right (Y axis)
	//
	qboolean right_side = (impact_point[1] >= target->r.currentOrigin[1]) ? qtrue : qfalse;

	//
	// Front / back (X axis)
	//
	qboolean front_side = (impact_point[0] >= target->r.currentOrigin[0]) ? qtrue : qfalse;

	//
	// FULL HIT‑LOCATION MAPPING
	//
	if (frac >= 0.85f)
	{
		return HL_HEAD;
	}
	else if (frac >= 0.60f)
	{
		// Shoulders / upper chest / upper back
		if (front_side == qtrue)
		{
			return right_side ? HL_CHEST_RT : HL_CHEST_LT;
		}
		else
		{
			return right_side ? HL_BACK_RT : HL_BACK_LT;
		}
	}
	else if (frac >= 0.40f)
	{
		// Chest / back center
		return front_side ? HL_CHEST : HL_BACK;
	}
	else if (frac >= 0.25f)
	{
		return HL_WAIST;
	}
	else if (frac >= 0.15f)
	{
		return right_side ? HL_LEG_RT : HL_LEG_LT;
	}
	else
	{
		return right_side ? HL_FOOT_RT : HL_FOOT_LT;
	}
}

// the noghri stick's dart (from SJE SP's G_SpawnNoghriGasCloud): a cloud of poison gas where it lands
#define NOGHRI_GAS_DAMAGE_TIME	2500
#define NOGHRI_GAS_LIFE			3000

extern qboolean G_IsMission(void);

// how often the gas bites: every second time, in missions by the difficulty as SP (one time in 4 / 3 / 2 / always; 2026-12-23)
static qboolean NoghriGasBites(void)
{
	const int skill = g_npcspskill.integer < 0 ? 0 : g_npcspskill.integer > 3 ? 3 : g_npcspskill.integer;

	return Q_irand(0, G_IsMission() ? 3 - skill : 1) ? qfalse : qtrue;
}

static void NoghriGasCloudThink(gentity_t* self)
{
	gentity_t* attacker = self->parent && self->parent->inuse ? self->parent : &g_entities[ENTITYNUM_WORLD];

	self->nextthink = level.time + FRAMETIME;

	if (self->parent && self->parent->inuse)
	{
		AddSightEvent(self->parent, self->r.currentOrigin, 200, AEL_DANGER, 50);
	}

	if (self->fx_time < level.time)
	{
		vec3_t up = { 0, 0, 1 };

		G_PlayEffectID(G_EffectIndex("noghri_stick/gas_cloud"), self->r.currentOrigin, up);
		self->fx_time = level.time + 250;
	}

	if (level.time - self->s.time <= NOGHRI_GAS_DAMAGE_TIME && NoghriGasBites())
	{
		g_radius_damage(self->r.currentOrigin, attacker, Q_irand(1, 4), self->splashRadius, NULL, self, MOD_GAS);
	}

	if (level.time - self->s.time > NOGHRI_GAS_LIFE)
	{
		G_FreeEntity(self);
	}
}

extern void G_LimbBlast(const vec3_t origin, float radius, float strength); // g_combat.c (g_limbPhysics)

qboolean G_MissileImpact(gentity_t* ent, trace_t* trace)
{
	vec3_t   fwd = { 0 };
	qboolean hit_client = qfalse;
	qboolean is_knocked_saber = qfalse;
	int      missile_dmg = 0;

	gentity_t* other = &g_entities[trace->entityNum];

	// Initial bounce flag (note: mostly overridden by specific logic below)
	qboolean bounce =
		((!other->takedamage && (ent->flags & (FL_BOUNCE | FL_BOUNCE_HALF))) ||
			((trace->surfaceFlags & SURF_FORCEFIELD) || (other->flags & FL_SHIELDED)));

	//
	// Generic bounce for grenades / bouncing missiles
	//
	if ((!other->takedamage || ent->s.weapon == WP_THERMAL) &&
		(ent->bounceCount > 0 || ent->bounceCount == -5) &&
		(ent->flags & (FL_BOUNCE | FL_BOUNCE_HALF)))
	{
		G_BounceMissile(ent, trace);

		if (ent->s.weapon == WP_SABER)
		{
			// Intentionally no event here (commented out in original)
			// G_AddEvent(ent, EV_GRENADE_BOUNCE, 0);
		}
		else
		{
			G_AddEvent(ent, EV_GRENADE_BOUNCE, 0);
		}

		return qtrue;
	}

	//
	// Knocked‑away saber handling
	//
	if (ent->neverFree && ent->s.weapon == WP_SABER && (ent->flags & FL_BOUNCE_HALF))
	{
		// This is a knocked‑away saber
		if ((ent->bounceCount > 0 || ent->bounceCount == -5))
		{
			G_BounceMissile(ent, trace);

			if (ent->bounceCount > 0 && ent->bounceCount < 3)
			{
				G_AddEvent(ent, EV_GRENADE_BOUNCE, 0);
			}

			return qtrue;
		}

		is_knocked_saber = qtrue;
	}

	// Missions (2026-12-10): as SP's G_MissileImpact, every shot without splash bounces off a forcefield surface, with
	// SP's deflect effect and the alert - however often it has bounced already. The MP block below lets a shot bounce
	// only while its bounce count lasts (a bolt 8 times) and shows nothing, so the bolts went back unseen from the
	// shields of kejim_post's computer columns (textures/kejim/redfield1, surfaceparm forcefield) and burst at the
	// ninth one. Not the heavy weapons, not the DEMP2 or the noghri stick, as in SP.
	if (level.gametype == GT_SINGLE_PLAYER &&
		(trace->surfaceFlags & SURF_FORCEFIELD) &&
		!ent->splashDamage &&
		!ent->splashRadius &&
		!(ent->dflags & DAMAGE_HEAVY_WEAP_CLASS) &&
		ent->s.weapon != WP_DEMP2 &&
		ent->s.weapon != WP_NOGHRI_STICK)
	{
		int bounces = ent->bounceCount;
		if (bounces > 0 && !--bounces)
		{
			ent->flags &= ~(FL_BOUNCE | FL_BOUNCE_HALF);
		}
		G_BounceMissile(ent, trace);
		ent->bounceCount = bounces; // (SP counts a bounce once; G_BounceMissile would count this one again)

		if (ent->owner)
		{
			G_MissileAddAlerts(ent);
		}
		G_Missile_Bounce_Effect(ent, trace->endpos, trace->plane.normal, trace->entityNum == ENTITYNUM_WORLD);
		return qtrue;
	}

	//
	// Forcefield bounce (non‑splash, non‑radius, limited bounces)
	//
	if ((trace->surfaceFlags & SURF_FORCEFIELD) &&
		!ent->splashDamage &&
		!ent->splashRadius &&
		(ent->bounceCount > 0 || ent->bounceCount == -5))
	{
		G_BounceMissile(ent, trace);

		if (ent->bounceCount < 1)
		{
			ent->flags &= ~FL_BOUNCE_SHRAPNEL;
		}

		return qtrue;
	}

	//
	// Duel protection: projectiles cannot affect non‑duel opponents
	//
	if ((other->r.contents & CONTENTS_LIGHTSABER) && !is_knocked_saber)
	{
		const gentity_t* other_owner = G_GetEntitySafe(other->r.ownerNum);

		if (other_owner &&
			other_owner->takedamage &&
			other_owner->client &&
			other_owner->client->ps.duelInProgress &&
			other_owner->client->ps.duelIndex != ent->r.ownerNum)
		{
			goto killProj;
		}
	}
	else if (!is_knocked_saber)
	{
		if (other->takedamage &&
			other->client &&
			other->client->ps.duelInProgress &&
			other->client->ps.duelIndex != ent->r.ownerNum)
		{
			goto killProj;
		}
	}

	//
	// Beskar / Boba special bounce flags
	//
	qboolean beskar = G_IsBeskarDeflect(ent, other);
	qboolean boba_fett = G_IsBobaDeflect(ent, other);

	//
	// Heavy‑weapon missiles: never bounce, no beskar/boba tricks
	//
	if (ent->dflags & DAMAGE_HEAVY_WEAP_CLASS)
	{
		bounce = qfalse;
		beskar = qfalse;
		boba_fett = qfalse;
	}

	//
	// Targets that only take damage from heavy weapons
	//
	if (other->flags & FL_DMG_BY_HEAVY_WEAP_ONLY)
	{
		if (ent->methodOfDeath != MOD_REPEATER_ALT &&
			ent->methodOfDeath != MOD_ROCKET &&
			ent->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH &&
			ent->methodOfDeath != MOD_ROCKET_HOMING &&
			ent->methodOfDeath != MOD_THERMAL &&
			ent->methodOfDeath != MOD_THERMAL_SPLASH &&
			ent->methodOfDeath != MOD_TRIP_MINE_SPLASH &&
			ent->methodOfDeath != MOD_TIMED_MINE_SPLASH &&
			ent->methodOfDeath != MOD_DET_PACK_SPLASH &&
			ent->methodOfDeath != MOD_VEHICLE &&
			ent->methodOfDeath != MOD_CONC &&
			ent->methodOfDeath != MOD_CONC_ALT &&
			ent->methodOfDeath != MOD_SABER &&
			ent->methodOfDeath != MOD_TURBLAST &&
			ent->methodOfDeath != MOD_TARGET_LASER)
		{
			if (trace)
			{
				VectorCopy(trace->plane.normal, fwd);
			}
			else
			{
				AngleVectors(other->r.currentAngles, fwd, NULL, NULL);
			}

			g_manual_block_missile(other, ent, fwd);
			G_Missile_Bounce_Effect(ent, ent->r.currentOrigin, fwd, (trace->entityNum == ENTITYNUM_WORLD));
			return qtrue;
		}
	}

	//
	// Shielded targets (non‑heavy, non‑explosive types)
	//
	if ((other->flags & FL_SHIELDED) &&
		// (2026-12-23) as SP: a DEMP2 shot never bounces, it takes the assassin droid's shield down
		!(ent->s.weapon == WP_DEMP2 && other->client && other->client->NPC_class == CLASS_ASSASSIN_DROID) &&
		ent->s.weapon != WP_ROCKET_LAUNCHER &&
		ent->s.weapon != WP_THERMAL &&
		ent->s.weapon != WP_TRIP_MINE &&
		ent->s.weapon != WP_DET_PACK &&
		ent->s.weapon != WP_EMPLACED_GUN &&
		ent->methodOfDeath != MOD_REPEATER_ALT &&
		ent->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH &&
		ent->methodOfDeath != MOD_TURBLAST &&
		ent->methodOfDeath != MOD_VEHICLE &&
		ent->methodOfDeath != MOD_CONC &&
		ent->methodOfDeath != MOD_CONC_ALT &&
		!(ent->dflags & DAMAGE_HEAVY_WEAP_CLASS))
	{
		if (other->client)
		{
			AngleVectors(other->client->ps.viewangles, fwd, NULL, NULL);
		}
		else
		{
			AngleVectors(other->r.currentAngles, fwd, NULL, NULL);
		}

		g_manual_block_missile(other, ent, fwd);
		G_Missile_Bounce_Effect(ent, ent->r.currentOrigin, fwd, (trace->entityNum == ENTITYNUM_WORLD));
		return qtrue;
	}

	//
	// Beskar / Boba Fett bounce handling
	//
	if ((beskar || boba_fett) &&
		other->health > 0 &&
		!PM_PainAnim(other->client->ps.torsoAnim) &&
		!BG_InDeathAnim(other->client->ps.torsoAnim) &&
		!PM_InKataAnim(other->client->ps.legsAnim) &&
		!PM_InKataAnim(other->client->ps.torsoAnim) &&
		!PM_InKnockDown(&other->client->ps) &&
		!WP_DoingForcedAnimationForForcePowers(other))
	{
		bounce = qfalse;

		// Handle bounce count
		if (ent->bounceCount)
		{
			if (!--ent->bounceCount)
			{
				ent->flags &= ~(FL_BOUNCE | FL_BOUNCE_HALF);
			}
		}

		G_BounceMissile(ent, trace);

		if (other->client)
		{
			if (Q_irand(0, 3))
			{// 75% chance to play pain anim
				if (PM_CrouchAnim(other->client->ps.legsAnim))
				{
					vec3_t dir = { 0 };
					VectorSubtract(ent->r.currentOrigin, other->r.currentOrigin, dir);
					VectorNormalize(dir);

					G_Knockdown(other, ent, dir, 50, qtrue);
				}
				else
				{
					G_SetAnim(other, NULL, SETANIM_TORSO, Q_irand(BOTH_PAIN2, BOTH_PAIN3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
					other->client->ps.torsoTimer = 400;
				}
			}
		}

		if (ent->owner)
		{
			G_MissileAddAlerts(ent);
		}

		G_MissileBounceBeskarEffect(ent,
			ent->r.currentOrigin,
			fwd,
			(trace->entityNum == ENTITYNUM_WORLD));

		return qfalse;
	}

	//
	// Sphere shield bounce (PW_SPHERESHIELDED)
	//
	if (other && other->client && other->client->ps.powerups[PW_SPHERESHIELDED])
	{
		bounce = qfalse;

		if (ent->bounceCount)
		{
			if (!--ent->bounceCount)
			{
				ent->flags &= ~(FL_BOUNCE | FL_BOUNCE_HALF);
			}
		}

		G_BounceMissile(ent, trace);

		G_MissileBounceBeskarEffect(ent,
			ent->r.currentOrigin,
			fwd,
			(trace->entityNum == ENTITYNUM_WORLD));

		return qfalse;
	}

	//
	// Saber bolt block (primary entry point)
	//
	if (WP_SaberMustBoltBlock(other,
		ent,
		qfalse,
		trace->endpos,
		-1,
		-1) &&
		!WP_DoingForcedAnimationForForcePowers(other))
	{
		// Reset weaponTime if not attacking OR if using force powers
		if (other->client &&
			(!PM_SaberInAttack(other->client->ps.saberMove) ||
				(other->client->pers.cmd.buttons & (BUTTON_FORCEPOWER | // (not the global pmove cmd: whoever moved last)
					BUTTON_FORCEGRIP |
					BUTTON_DASH |
					BUTTON_FORCE_LIGHTNING))))
		{
			other->client->ps.weaponTime = 0;
		}

		WP_HandleBoltBlock(ent, other, trace, fwd); // (it sets SEF_DEFLECTED on the blocker: other->owner is no one here)

		return qtrue;
	}

	//
	// Fallback: hit the saber geometry (CONTENTS_LIGHTSABER)
	//
	if ((other->r.contents & CONTENTS_LIGHTSABER) && !is_knocked_saber)
	{
		gentity_t* saber_owner = &g_entities[other->r.ownerNum];

		if (saber_owner->takedamage && saber_owner->client)
		{
			const qboolean cannot_block = ent->s.weapon == WP_ROCKET_LAUNCHER || ent->s.weapon == WP_THERMAL
				|| ent->s.weapon == WP_TRIP_MINE || ent->s.weapon == WP_DET_PACK || ent->s.weapon == WP_NOGHRI_STICK
				|| ent->methodOfDeath == MOD_REPEATER_ALT || ent->methodOfDeath == MOD_FLECHETTE_ALT_SPLASH
				|| ent->methodOfDeath == MOD_CONC || ent->methodOfDeath == MOD_CONC_ALT;

			if (!cannot_block && (saber_owner->client->ps.saberInFlight
				|| InFront(ent->r.currentOrigin, saber_owner->r.currentOrigin, saber_owner->client->ps.viewangles,
					SABER_REFLECT_MISSILE_CONE)))
			{
				if ((!PM_SaberInAttack(saber_owner->client->ps.saberMove)
					|| (saber_owner->client->pers.cmd.buttons & (BUTTON_FORCEPOWER | BUTTON_FORCEGRIP | BUTTON_DASH
						| BUTTON_FORCE_LIGHTNING))) && !WP_DoingForcedAnimationForForcePowers(other))
				{
					saber_owner->client->ps.weaponTime = 0;
				}
				WP_HandleBoltBlock(ent, saber_owner, trace, fwd);
				saber_owner->client->ps.saberEventFlags |= SEF_DEFLECTED;
				return qtrue;
			}
			if (cannot_block)
			{
				G_MissileReflectEffect(ent, trace->plane.normal);
			}
		}
	}

	//
	// Missile sticking (trip mines, etc.)
	//
	if (!other->takedamage &&
		(ent->s.eFlags & EF_MISSILE_STICK) &&
		ent->s.weapon != WP_SABER)
	{
		laserTrapStick(ent, trace->endpos, trace->plane.normal);
		G_AddEvent(ent, EV_MISSILE_STICK, 0);
		return qtrue;
	}

	// DH 2026-12-03 (as single player): a shot that lands next to cut-off body parts makes them jump (an explosive one does
	// it with its splash, g_radius_damage). Not a saber (DH 2026-12-04): a knocked-away saber that lies on the floor comes
	// here every frame - it blew the parts within 40 units every frame (300) for as long as it lay there.
	if (ent->damage > 0 && !ent->splashDamage && ent->s.weapon != WP_SABER)
	{
		G_LimbBlast(trace->endpos, 40.0f, ent->damage * 10.0f > 350.0f ? 350.0f : ent->damage * 10.0f);
	}
	// A direct shot also nudges a physics thing; explosive projectiles use their splash instead.
	if (ent->damage > 0 && !ent->splashDamage && ent->s.weapon != WP_SABER)
	{
		vec3_t shot_dir = { 0 };
		BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, shot_dir);
		G_ThingShot(other, trace->endpos, trace->plane.normal, shot_dir, (float)ent->damage);
	}
	//
	// Impact damage (direct hit)
	//
	if (other->takedamage && !is_knocked_saber)
	{
		missile_dmg = ent->damage;

		// Dodge check (player dodge roll)
		if (G_DoDodge(other,
			&g_entities[other->r.ownerNum],
			trace->endpos,
			-1,
			&missile_dmg,
			ent->methodOfDeath))
		{
			return qfalse; // missile continues
		}

		if (missile_dmg)
		{
			vec3_t velocity = { 0 };
			qboolean did_dmg = qfalse;

			gentity_t* ownerEnt = G_GetEntitySafe(ent->r.ownerNum);
			if (ownerEnt && ownerEnt->client && LogAccuracyHit(other, ownerEnt))
			{
				ownerEnt->client->accuracy_hits++;
				hit_client = qtrue;
			}

			BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, velocity);

			if (VectorLength(velocity) == 0)
			{
				velocity[2] = 1; // stepped on a grenade
			}

			//
			// Weapon‑specific damage rules
			//
			if (ent->s.weapon == WP_BOWCASTER ||
				ent->s.weapon == WP_FLECHETTE ||
				ent->s.weapon == WP_ROCKET_LAUNCHER)
			{
				if (ent->s.weapon == WP_FLECHETTE &&
					(ent->s.eFlags & EF_ALT_FIRING))
				{
					if (ent->think == wp_flechette_alt_blow)
					{
						ent->think(ent);
					}
				}
				else
				{
					G_Damage(other,
						ent,
						&g_entities[ent->r.ownerNum],
						velocity,
						ent->r.currentOrigin,
						missile_dmg,
						DAMAGE_HALF_ABSORB,
						ent->methodOfDeath);
					did_dmg = qtrue;
				}
			}
			else
			{
				gentity_t* owner = G_GetEntitySafe(ent->r.ownerNum);
				float distance = owner ? VectorDistance(owner->r.currentOrigin,
					other->r.currentOrigin) : 999999.0f;
				if (level.gametype == GT_SINGLE_PLAYER && g_missionSPWeapons.integer)
				{
					// Missions with SP's weapon numbers (g_weapon.c WP_MissionPlayerShot): SP has no close range
					// bonus - a shot deals its damage at any distance, a player's and an NPC's alike
					distance = 999999.0f;
				}

				if (distance <= 100.0f)
				{
					G_Damage(other, ent, owner,
						velocity, ent->r.currentOrigin,
						missile_dmg * 2, 0,
						ent->methodOfDeath);
				}
				else if (distance <= 300.0f)
				{
					G_Damage(other, ent, owner,
						velocity, ent->r.currentOrigin,
						missile_dmg * 1.5f, 0,
						ent->methodOfDeath);
				}
				else
				{
					G_Damage(other, ent,
						(owner ? owner : ent),
						velocity, ent->r.currentOrigin,
						missile_dmg, 0,
						ent->methodOfDeath);
				}

				did_dmg = qtrue;
			}

			//
			// Droid electrify feedback
			//
			if (did_dmg && other->client)
			{
				class_t npc_class = other->client->NPC_class;
				bclass_t bot_class = other->client->pers.botclass;

				qboolean is_droid =
					(npc_class == CLASS_SEEKER ||
						npc_class == CLASS_PROBE ||
						npc_class == CLASS_MOUSE ||
						npc_class == CLASS_SBD ||
						npc_class == CLASS_BATTLEDROID ||
						npc_class == CLASS_DROIDEKA ||
						npc_class == CLASS_GONK ||
						npc_class == CLASS_R2D2 ||
						npc_class == CLASS_R5D2 ||
						npc_class == CLASS_REMOTE ||
						npc_class == CLASS_MARK1 ||
						npc_class == CLASS_MARK2 ||
						npc_class == CLASS_PROTOCOL ||
						npc_class == CLASS_INTERROGATOR ||
						npc_class == CLASS_ATST ||
						npc_class == CLASS_SENTRY);

				qboolean is_bot_droid =
					(bot_class == BCLASS_BATTLEDROID ||
						bot_class == BCLASS_DROIDEKA ||
						bot_class == BCLASS_SBD ||
						bot_class == BCLASS_REMOTE ||
						bot_class == BCLASS_R2D2 ||
						bot_class == BCLASS_R5D2 ||
						bot_class == BCLASS_PROTOCOL);

				if (is_droid || is_bot_droid)
				{
					if (other->client->ps.electrifyTime < level.time + 100)
					{
						other->client->ps.electrifyTime =
							level.time + Q_irand(1500, 2000);
					}
				}
			}
			//
			// Universal directional pain animation
			//
			if (did_dmg == qtrue &&
				other->client != NULL &&
				beskar == qfalse &&
				boba_fett == qfalse &&
				other->health > 0 &&
				is_knocked_saber == qfalse &&
				other->s.eType != ET_NPC && // prevents vehicle anim corruption
				!BG_InDeathAnim(other->client->ps.torsoAnim) &&
				!PM_PainAnim(other->client->ps.torsoAnim) &&
				!PM_InKataAnim(other->client->ps.legsAnim) &&
				!PM_InKataAnim(other->client->ps.torsoAnim) &&
				!PM_InKnockDown(&other->client->ps) &&
				!PM_SaberInMassiveBounce(other->client->ps.torsoAnim) &&
				!WP_DoingForcedAnimationForForcePowers(other))
			{
				//COOLDOWN CHECK
				if (other->client->painCooldownTime > level.time)
				{
					// Still cooling down → skip pain anim
				}
				else
				{
					int pain_anim = -1;

					// 75% chance to play pain animation
					if (Q_irand(0, 3))
					{
						// Crouch = knockdown instead of pain anim
						if (PM_CrouchAnim(other->client->ps.legsAnim))
						{
							vec3_t dir = { 0 };
							VectorSubtract(ent->r.currentOrigin, other->r.currentOrigin, dir);
							VectorNormalize(dir);

							G_Knockdown(other, ent, dir, 50, qtrue);
						}
						else
						{
							vec3_t impact_point = { 0 };

							if (trace != NULL)
							{
								VectorCopy(trace->endpos, impact_point);
							}
							else
							{
								VectorCopy(ent->r.currentOrigin, impact_point);
							}

							int hit_loc = G_ComputeHitLocation(other, impact_point);

							pain_anim = G_PickPainAnim(other, impact_point, hit_loc);

							int parts = SETANIM_BOTH;
							if (PM_CrouchAnim(other->client->ps.legsAnim) ||
								PM_InCartwheel(other->client->ps.legsAnim))
							{
								parts = SETANIM_LEGS;
							}
							if (pain_anim >= 0) // (-1: none for this hit)
							{
								G_SetAnim(other, NULL, parts, pain_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
								other->client->ps.torsoTimer = 400;
							}
						}
						other->client->painCooldownTime = level.time + 2000;// 2 second cooldown on pain anims
					}
				}
			}
		}

		//
		// DEMP2 special effects (vehicles, cloak)
		//
		if (ent->s.weapon == WP_DEMP2)
		{
			if (other->client &&
				other->client->NPC_class == CLASS_VEHICLE)
			{
				if (other->m_pVehicle &&
					other->m_pVehicle->m_pVehicleInfo &&
					(other->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
						(other->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER &&
							ent->classname &&
							Q_stricmp("vehicle_proj", ent->classname) == 0)) &&
					!FighterIsLanded(other->m_pVehicle, &other->client->ps) &&
					!(other->spawnflags & 2))
				{
					if (other->client->ps.electrifyTime > level.time)
					{
						other->client->ps.electrifyTime += Q_irand(200, 500);

						if (other->client->ps.electrifyTime >
							level.time + 4000)
						{
							other->client->ps.electrifyTime =
								level.time + 4000;
						}
					}
					else
					{
						other->client->ps.electrifyTime =
							level.time + Q_irand(200, 500);
					}
				}
			}
			else if (other->client &&
				other->client->ps.powerups[PW_CLOAKED])
			{
				Jedi_Decloak(other);

				if (ent->methodOfDeath == MOD_DEMP2_ALT)
				{
					other->client->cloakToggleTime = Q3_INFINITE;
				}
				else
				{
					other->client->cloakToggleTime =
						level.time + Q_irand(3000, 10000);
				}
			}
		}
	}
killProj:

	//
	// Grapple / Hook projectile
	//
	if (ent->classname && strcmp(ent->classname, "hook") == 0) // SJE: classname is NULL-checked above
	{
		vec3_t v = { 0 };
		gentity_t* nent = G_Spawn();

		if (other->takedamage || other->client || other->s.eType == ET_MOVER)
		{
			G_PlayEffectID(G_EffectIndex("blaster/flesh_impact"),
				trace->endpos, trace->plane.normal);

			if (other->takedamage && other->client)
			{
				vec3_t dummy = { 0 };
				G_Damage(other, ent, ent,
					dummy, ent->r.currentOrigin,
					TASER_DAMAGE,
					DAMAGE_NO_KNOCKBACK,
					MOD_CRUSH);

				// the hook yanks him off his feet towards the grappler, as force pull does (as MD and SP)
				if (other->health > 0 && ent->parent && ent->parent->client && other != ent->parent
					&& BG_KnockDownable(&other->client->ps))
				{
					vec3_t pull_dir = { 0 };
					VectorSubtract(ent->parent->r.currentOrigin, other->r.currentOrigin, pull_dir);
					pull_dir[2] = 0;
					VectorNormalize(pull_dir);

					G_Knockdown(other, ent->parent, pull_dir, 300, qtrue);

					if (PM_InKnockDown(&other->client->ps))
					{
						// dragged about 5 feet (~60 units) towards the grappler: no ground friction while pm_time runs
						VectorScale(pull_dir, 240.0f, other->client->ps.velocity);
						other->client->ps.velocity[2] = 100.0f;
						other->client->ps.pm_time = 250;
						other->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
					}
				}
			}

			nent->s.otherentityNum2 = other->s.number;
			ent->enemy = other;

			// Center of the target
			v[0] = other->r.currentOrigin[0] + (other->r.mins[0] + other->r.maxs[0]) * 0.5f;
			v[1] = other->r.currentOrigin[1] + (other->r.mins[1] + other->r.maxs[1]) * 0.5f;
			v[2] = other->r.currentOrigin[2] + (other->r.mins[2] + other->r.maxs[2]) * 0.5f;

			SnapVectorTowards(v, ent->s.pos.trBase);
		}
		else
		{
			VectorCopy(trace->endpos, v);
			G_PlayEffectID(G_EffectIndex("impacts/droid_impact1"),
				trace->endpos, trace->plane.normal);
			ent->enemy = NULL;
		}

		SnapVectorTowards(v, ent->s.pos.trBase);

		nent->freeAfterEvent = qtrue;
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GRAPPLE;

		G_SetOrigin(ent, v);
		G_SetOrigin(nent, v);

		ent->think = Weapon_HookThink;
		ent->nextthink = level.time + FRAMETIME;

		if (!other->takedamage)
		{
			ent->parent->client->ps.pm_flags |= PMF_GRAPPLE_PULL;
			VectorCopy(ent->r.currentOrigin,
				ent->parent->client->ps.lastHitLoc);
		}

		trap->LinkEntity((sharedEntity_t*)ent);
		trap->LinkEntity((sharedEntity_t*)nent);

		return qfalse;
	}

	//
	// Stun projectile
	//
	if (ent->classname && strcmp(ent->classname, "stun") == 0)
	{
		vec3_t v = { 0 };
		gentity_t* nent = G_Spawn();

		if (other->takedamage || other->client || other->s.eType == ET_MOVER)
		{
			G_PlayEffectID(G_EffectIndex("stunBaton/flesh_impact"),
				trace->endpos, trace->plane.normal);

			nent->s.otherentityNum2 = other->s.number;
			ent->enemy = other;

			if (other->takedamage && other->client)
			{
				other->client->stunDamage = 40;
				other->client->stunTime = level.time + 1000;

				if (other->client->ps.electrifyTime < level.time + 100)
				{
					other->client->ps.electrifyTime = level.time + 4000;
				}

				vec3_t dummy = { 0 };
				g_disintegratingHit = other->s.number; // (a mission doesn't put him down: below he is gone)
				G_Damage(other, ent, ent,
					dummy, ent->r.currentOrigin,
					TASER_DAMAGE,
					DAMAGE_NO_KNOCKBACK,
					MOD_STUN_BATON);
				g_disintegratingHit = ENTITYNUM_NONE;

				if (other->client->ps.stats[STAT_HEALTH] <= 0)
				{
					VectorClear(other->client->ps.lastHitLoc);
					VectorClear(other->client->ps.velocity);

					other->client->ps.eFlags |= EF_DISINTEGRATION;
					other->r.contents = 0;

					other->think = G_FreeEntity;
					other->nextthink = level.time;
				}
				else
				{
					G_KnockOver(other, nent, v, 25, qtrue);
				}
			}
		}
		else
		{
			VectorCopy(trace->endpos, v);
			G_PlayEffectID(G_EffectIndex("impacts/droid_impact1"),
				trace->endpos, trace->plane.normal);
			ent->enemy = NULL;
		}

		nent->freeAfterEvent = qtrue;
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GENERAL;

		G_SetOrigin(ent, v);
		G_SetOrigin(nent, v);

		trap->LinkEntity((sharedEntity_t*)ent);
		trap->LinkEntity((sharedEntity_t*)nent);

		return qfalse;
	}

	//
	// Impact events (hit, metal, miss)
	//
	if (other->takedamage && other->client && !is_knocked_saber)
	{
		G_AddEvent(ent, EV_MISSILE_HIT, DirToByte(trace->plane.normal));
		ent->s.otherEntityNum = other->s.number;
	}
	else if (trace->surfaceFlags & SURF_METALSTEPS)
	{
		G_AddEvent(ent, EV_MISSILE_MISS_METAL, DirToByte(trace->plane.normal));
	}
	else if (ent->s.weapon != G2_MODEL_PART && !is_knocked_saber)
	{
		G_AddEvent(ent, EV_MISSILE_MISS, DirToByte(trace->plane.normal));
	}

	//
	// Convert missile to impact entity
	//
	if (!is_knocked_saber)
	{
		ent->freeAfterEvent = qtrue;
		ent->s.eType = ET_GENERAL;
	}

	SnapVectorTowards(trace->endpos, ent->s.pos.trBase);
	G_SetOrigin(ent, trace->endpos);

	ent->takedamage = qfalse;

	//
	// Splash damage
	//
	if (ent->splashDamage)
	{
		// not a map explosion: its impact event above blows the cloth
		g_clothBlastByCgame = ent->s.weapon != G2_MODEL_PART && !is_knocked_saber ? G_ClothBlastByCgame(ent) : qfalse;
		const qboolean splashHit = g_radius_damage(trace->endpos,
			ent->parent,
			ent->splashDamage,
			ent->splashRadius,
			other,
			ent,
			ent->splashMethodOfDeath);
		g_clothBlastByCgame = qfalse;
		if (splashHit)
		{
			gentity_t* splashOwner = G_GetEntitySafe(ent->r.ownerNum);
			if (!hit_client && splashOwner && splashOwner->client)
			{
				splashOwner->client->accuracy_hits++;
			}
		}
	}

	if (ent->s.weapon == WP_NOGHRI_STICK && !is_knocked_saber)
	{
		// as SP: the noghri stick's dart leaves a cloud of poison gas
		G_SpawnNoghriGasCloud(ent, trace->endpos);
	}

	//
	// G2 model parts free themselves
	//
	if (ent->s.weapon == G2_MODEL_PART)
	{
		ent->freeAfterEvent = qfalse;
	}

	trap->LinkEntity((sharedEntity_t*)ent);

	return qtrue;
}

/*
================
g_run_missile
================
*/
extern int g_real_trace(
	gentity_t* attacker,
	trace_t* tr,
	vec3_t start,
	vec3_t mins,
	vec3_t maxs,
	vec3_t end,
	const int passEntityNum,
	const int contentmask,
	const int rSaberNum,
	const int rBladeNum
);

void g_run_missile(gentity_t* ent)
{
	if (ent->think == wp_stasis_missile_blow)
	{
		// held by Force Stasis (G_StasisMissile): it neither moves nor hits anything, its think does it all
		G_RunThink(ent);
		return;
	}

	vec3_t origin = { 0 }, ground_spot = { 0 };
	trace_t tr = { 0 };
	int passent = 0;
	qboolean is_knocked_saber = qfalse;

	if (ent->neverFree && ent->s.weapon == WP_SABER && ent->flags & FL_BOUNCE_HALF)
	{
		is_knocked_saber = qtrue;
		if (!(ent->s.eFlags & EF_MISSILE_STICK))
		{
			//only go into gravity mode if we're not stuck to something
			ent->s.pos.trType = TR_GRAVITY;
		}
	}

	// get current position
	BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);

	// if this missile bounced off an invulnerability sphere
	if (ent->targetEnt)
	{
		passent = ent->targetEnt->s.number;
	}
	else
	{
		// ignore interactions with the missile owner
		if (ent->r.svFlags & SVF_OWNERNOTSHARED
			&& ent->s.eFlags & EF_JETPACK_ACTIVE)
		{
			//A vehicle missile that should be solid to its owner
			//I don't care about hitting my owner
			passent = ent->s.number;
		}
		else
		{
			passent = ent->r.ownerNum;
		}
	}

	// trace a line from the previous position to the current position
	g_real_trace(ent, &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, passent, ent->clipmask, -1, -1);

	if (tr.entityNum == ENTITYNUM_NONE && tr.fraction == 1.0f)
	{
		// (2026-12-23) nothing hit, but the trace ends at the box of a body whose model it missed: the bolt is past it. It
		// stayed there for the rest of its flight, so a push or a block looked for it in the wrong place.
		VectorCopy(origin, tr.endpos);
	}

	if (tr.startsolid || tr.allsolid)
	{
		// make sure the tr.entityNum is set to the entity we're stuck in
	}
	else
	{
		VectorCopy(tr.endpos, ent->r.currentOrigin);
	}

	if (ent->passThroughNum && tr.entityNum == ent->passThroughNum - 1)
	{
		VectorCopy(origin, ent->r.currentOrigin);
		trap->LinkEntity((sharedEntity_t*)ent);
		goto passthrough;
	}

	trap->LinkEntity((sharedEntity_t*)ent);

	if (ent->s.weapon == G2_MODEL_PART && !ent->bounceCount)
	{
		vec3_t lower_org = { 0 };
		trace_t tr_g = { 0 };

		VectorCopy(ent->r.currentOrigin, lower_org);
		lower_org[2] -= 1;
		trap->Trace(&tr_g, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, lower_org, passent, ent->clipmask, qfalse, 0,
			0);

		VectorCopy(tr_g.endpos, ground_spot);

		if (!tr_g.startsolid && !tr_g.allsolid && tr_g.entityNum == ENTITYNUM_WORLD)
		{
			ent->s.groundEntityNum = tr_g.entityNum;
		}
		else
		{
			ent->s.groundEntityNum = ENTITYNUM_NONE;
		}
	}

	if (tr.fraction != 1)
	{
		// never explode or bounce on sky
		if (tr.surfaceFlags & SURF_NOIMPACT)
		{
			// If grapple, reset owner
			if (ent->parent && ent->parent->client && ent->parent->client->hook == ent)
			{
				ent->parent->client->hook = NULL;
				ent->parent->client->hookhasbeenfired = qfalse;
				ent->parent->client->fireHeld = qfalse;
			}
			else if (ent->parent && ent->parent->client && ent->parent->client->stun == ent)
			{
				ent->parent->client->stun = NULL;
				ent->parent->client->stunhasbeenfired = qfalse;
				ent->parent->client->stunHeld = qfalse;
			}
			else if (ent->s.weapon == WP_SABER && ent->isSaberEntity || is_knocked_saber)
			{
				G_RunThink(ent);
				return;
			}
			else if (ent->s.weapon != G2_MODEL_PART)
			{
				G_FreeEntity(ent);
				return;
			}
		}

#if 0 //will get stomped with missile impact event...
		if (ent->s.weapon > WP_NONE && ent->s.weapon < WP_NUM_WEAPONS &&
			(tr.entityNum < MAX_CLIENTS || g_entities[tr.entityNum].s.eType == ET_NPC))
		{ //player or NPC, try making a mark on him
		  //ok, let's try adding it to the missile ent instead
			G_AddEvent(ent, EV_GHOUL2_MARK, 0);

			//copy current pos to s.origin, and current projected to origin2
			VectorCopy(ent->r.currentOrigin, ent->s.origin);
			BG_EvaluateTrajectory(&ent->s.pos, level.time, ent->s.origin2);

			//the index for whoever we are hitting
			ent->s.otherEntityNum = tr.entityNum;

			if (VectorCompare(ent->s.origin, ent->s.origin2))
			{
				ent->s.origin2[2] += 2.0f; //whatever, at least it won't mess up.
			}
		}
#else
		if (ent->s.weapon > WP_NONE && ent->s.weapon < WP_NUM_WEAPONS &&
			(tr.entityNum < MAX_CLIENTS || g_entities[tr.entityNum].s.eType == ET_NPC))
		{
			//player or NPC, try making a mark on him
			//copy current pos to s.origin, and current projected to origin2
			VectorCopy(ent->r.currentOrigin, ent->s.origin);
			BG_EvaluateTrajectory(&ent->s.pos, level.time, ent->s.origin2);

			if (VectorCompare(ent->s.origin, ent->s.origin2))
			{
				ent->s.origin2[2] += 2.0f; //whatever, at least it won't mess up.
			}
		}
#endif

		if (!G_MissileImpact(ent, &tr))
		{
			//target dodged the damage.
			VectorCopy(origin, ent->r.currentOrigin);
			trap->LinkEntity((sharedEntity_t*)ent);
			return;
		}

		if (tr.entityNum == ent->s.otherEntityNum)
		{
			//if the impact event other and the trace ent match then it's ok to do the g2 mark
			ent->s.trickedentindex = 1;
		}

		if (ent->s.eType != ET_MISSILE && ent->s.weapon != G2_MODEL_PART)
		{
			return; // exploded
		}
	}

passthrough:
	if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
	{
		//stuck missiles should check some special stuff
		g_run_stuck_missile(ent);
		return;
	}

	if (ent->s.weapon == G2_MODEL_PART)
	{
		if (ent->s.groundEntityNum == ENTITYNUM_WORLD)
		{
			ent->s.pos.trType = TR_LINEAR;
			VectorClear(ent->s.pos.trDelta);
			ent->s.pos.trTime = level.time;

			VectorCopy(ground_spot, ent->s.pos.trBase);
			VectorCopy(ground_spot, ent->r.currentOrigin);

			if (ent->s.apos.trType != TR_STATIONARY)
			{
				ent->s.apos.trType = TR_STATIONARY;
				ent->s.apos.trTime = level.time;

				ent->s.apos.trBase[ROLL] = 0;
				ent->s.apos.trBase[PITCH] = 0;
			}
		}
	}

	// check think function after bouncing
	G_RunThink(ent);
}
#endif
/*
=================
fire_grapple
=================
*/
gentity_t* fire_grapple(gentity_t* self, vec3_t start, vec3_t dir)
{
	VectorNormalize(dir);

	gentity_t* hook = G_Spawn();
	hook->classname = "hook";
	hook->nextthink = level.time + 10000;
#ifdef SP_GAME
	hook->e_ThinkFunc = thinkF_Weapon_HookFree;
#else
	hook->think = Weapon_HookFree;
#endif
	hook->s.eType = ET_MISSILE;
	hook->SHR_svFlags = SVF_USE_CURRENT_ORIGIN;
	hook->s.weapon = WP_MELEE;
#ifdef SP_GAME
	hook->ownerNum = self->s.number;
#else
	hook->r.ownerNum = self->s.number;
#endif
	hook->methodOfDeath = MOD_ELECTROCUTE;
	hook->clipmask = MASK_SHOT;
	hook->parent = self;
	hook->targetEnt = NULL;
	hook->s.pos.trType = TR_LINEAR;
	hook->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME; // move a bit on the very first frame
	hook->s.otherEntityNum = self->s.number; // use to match beam in client
	VectorCopy(start, hook->s.pos.trBase);
#ifdef SP_GAME
	VectorScale(dir, 900, hook->s.pos.trDelta);
#else
	VectorScale(dir, g_grapple_shoot_speed.integer, hook->s.pos.trDelta); // lmo scale speed!
#endif
	SnapVector(hook->s.pos.trDelta); // save net bandwidth
	VectorCopy(start, hook->SHR_currentOrigin);
	self->client->hook = hook;

	return hook;
}

gentity_t* fire_stun(gentity_t* self, vec3_t start, vec3_t dir)
{
	VectorNormalize(dir);

	gentity_t* stun = G_Spawn();
	stun->classname = "stun";
	stun->nextthink = level.time + 10000;
#ifdef SP_GAME
	stun->e_ThinkFunc = thinkF_Weapon_StunFree;
#else
	stun->think = Weapon_StunFree;
#endif
	stun->s.eType = ET_MISSILE;
	stun->SHR_svFlags = SVF_USE_CURRENT_ORIGIN;
	stun->s.weapon = WP_STUN_BATON;
#ifdef SP_GAME
	stun->ownerNum = self->s.number;
#else
	stun->r.ownerNum = self->s.number;
#endif
	stun->methodOfDeath = MOD_ELECTROCUTE;
	stun->clipmask = MASK_SHOT;
	stun->parent = self;
	stun->targetEnt = NULL;
	stun->s.pos.trType = TR_LINEAR;
	stun->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;
	stun->s.otherEntityNum = self->s.number;
	VectorCopy(start, stun->s.pos.trBase);
	VectorScale(dir, 2000, stun->s.pos.trDelta);
	SnapVector(stun->s.pos.trDelta);
	VectorCopy(start, stun->SHR_currentOrigin);
	self->client->stun = stun;

	return stun;
}

#ifdef SP_GAME
/*
-------------------------
Force Stasis on a missile

The missile stops dead where it is, for STASIS_MISSILE_TIME. Its flight is kept (its velocity, its kind of
trajectory, its think - fuse, homing, life time - and how long that had left, its loop sound). When the time is up it
flies on along its old path at its old speed, its think going on where it stopped. Someone (a player or an NPC)
touching it while it hangs there sets it off: a small blast (STASIS_MISSILE_TOUCH_DAMAGE within
STASIS_MISSILE_TOUCH_RADIUS). Stasis on a missile already held only gives it the full time again.
While held its think is wp_stasis_missile_blow (-> G_StasisMissileThink, every frame). Not saved in savegames: a
missile held at a save is gone after the load.
-------------------------
*/
static qhandle_t stasisLoopSound = 0;
gentity_t* tgt_list[MAX_GENTITIES];

static constexpr int STASIS_MISSILE_TIME = 10000;
static constexpr int STASIS_MISSILE_TOUCH_DAMAGE = 15;
static constexpr float STASIS_MISSILE_TOUCH_RADIUS = 96.0f;

static int stasis_missile_until[MAX_GENTITIES]; // (0: not held)
static vec3_t stasis_missile_delta[MAX_GENTITIES];
static int stasis_missile_trtype[MAX_GENTITIES];
static int stasis_missile_think[MAX_GENTITIES]; // (thinkFunc_t)
static int stasis_missile_think_left[MAX_GENTITIES]; // ms its think had left (-1: none)
static int stasis_missile_loopsound[MAX_GENTITIES];

static qboolean G_MissileInStasis(const gentity_t* missile)
{
	return missile->e_ThinkFunc == thinkF_wp_stasis_missile_blow && stasis_missile_until[missile->s.number]
		? qtrue
		: qfalse;
}

void G_StasisMissile(gentity_t* ent, gentity_t* missile)
{
#else
void G_StasisMissile(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
#endif
	static qboolean registered = qfalse;
	if (!registered)
	{
		stasisLoopSound = G_SoundIndex("sound/effects/blaster_stasis_loop.wav");
		registered = qtrue;
	}
	if (!missile || !missile->inuse)
	{
		return;
	}
	const int n = missile->s.number;
#ifdef SP_GAME
	if (G_MissileInStasis(missile))
	{
#else
	if (missile->think == wp_stasis_missile_blow && stasis_missile_until[n])
	{
#endif
		stasis_missile_until[n] = level.time + STASIS_MISSILE_TIME; // held again: the full time
		return;
	}

	// its flight, to go on with later
	VectorCopy(missile->s.pos.trDelta, stasis_missile_delta[n]);
	stasis_missile_trtype[n] = missile->s.pos.trType;
#ifdef SP_GAME
	stasis_missile_think[n] = missile->e_ThinkFunc;
	stasis_missile_think_left[n] = missile->e_ThinkFunc != thinkF_NULL && missile->nextthink > level.time
		? missile->nextthink - level.time
		: -1;
#else
	stasis_missile_think[n] = missile->think;
	stasis_missile_think_left[n] = missile->think && missile->nextthink > level.time
		? missile->nextthink - level.time
		: -1;
#endif
	stasis_missile_loopsound[n] = missile->s.loopSound;

	// held where it is
#ifdef SP_GAME
	EvaluateTrajectory(&missile->s.pos, level.time, missile->currentOrigin);
#else
	BG_EvaluateTrajectory(&missile->s.pos, level.time, missile->r.currentOrigin);
#endif
	VectorCopy(missile->SHR_currentOrigin, missile->s.pos.trBase);
	// trDelta kept as the unit direction (the saved velocity is in stasis_missile_delta): the client draws
	// the bolt along trDelta, a zero one stood it upright. TR_STATIONARY does not move it.
	VectorNormalize(missile->s.pos.trDelta);
	missile->s.pos.trType = TR_STATIONARY;
	missile->s.pos.trTime = level.time;
	SHR_LinkEntity(missile);
	missile->s.loopSound = stasisLoopSound;

	stasis_missile_until[n] = level.time + STASIS_MISSILE_TIME;
#ifdef SP_GAME
	missile->e_ThinkFunc = thinkF_wp_stasis_missile_blow;
#else
	missile->think = wp_stasis_missile_blow;
#endif
	missile->nextthink = level.time + FRAMETIME;
}

// someone touched it while held: a small blast
static void G_StasisMissileTouchBlow(gentity_t* missile)
{
#ifndef SP_GAME
	vec3_t up = { 0.0f, 0.0f, 1.0f };
	gentity_t* attacker = missile->parent ? missile->parent
		: missile->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[missile->r.ownerNum] : missile;
#endif
	stasis_missile_until[missile->s.number] = 0;
#ifdef SP_GAME
	gentity_t* attacker = missile->owner ? missile->owner : missile;
	G_RadiusDamage(missile->currentOrigin, attacker, STASIS_MISSILE_TOUCH_DAMAGE, STASIS_MISSILE_TOUCH_RADIUS, nullptr,
		MOD_BRYAR);
	G_PlayEffect("sparks/spark_explosion", missile->currentOrigin);
#else
	missile->takedamage = qfalse;
	g_radius_damage(missile->r.currentOrigin, attacker, STASIS_MISSILE_TOUCH_DAMAGE, STASIS_MISSILE_TOUCH_RADIUS, missile,
		missile, MOD_BRYAR_PISTOL);
	G_PlayEffect(EFFECT_SPARK_EXPLOSION, missile->r.currentOrigin, up);
#endif
	G_FreeEntity(missile);
}

// a held missile, every frame: touched (it goes off), or its time up (it flies on)
void G_StasisMissileThink(gentity_t* missile)
{
	const int n = missile->s.number;
	if (!stasis_missile_until[n])
	{
		// (held at a save, loaded: nothing kept of its flight) it goes
		G_FreeEntity(missile); // (nothing kept of its flight)
		return;
	}

#ifdef SP_GAME
	vec3_t mins{}, maxs{};
	// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
	static gentity_t* touch[MAX_GENTITIES];
#else
	vec3_t mins = { 0.0f, 0.0f, 0.0f }, maxs = { 0.0f, 0.0f, 0.0f };
	// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
	static int touch[MAX_GENTITIES];
#endif
	for (int i = 0; i < 3; i++)
	{
		mins[i] = missile->SHR_absmin[i] - 8.0f;
		maxs[i] = missile->SHR_absmax[i] + 8.0f;
	}
#ifdef SP_GAME
	const int num = gi.EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);
	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = touch[i];
#else
	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);
	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = &g_entities[touch[i]];
#endif
		if (hit != missile && hit->inuse && hit->client && hit->health > 0)
		{
			G_StasisMissileTouchBlow(missile);
			return;
		}
	}

	if (level.time < stasis_missile_until[n])
	{
		missile->nextthink = level.time + FRAMETIME;
		return;
	}

	// the time is up: on along its old path, at its old speed
	stasis_missile_until[n] = 0;
	VectorCopy(missile->SHR_currentOrigin, missile->s.pos.trBase);
	VectorCopy(stasis_missile_delta[n], missile->s.pos.trDelta);
#ifdef SP_GAME
	missile->s.pos.trType = static_cast<trType_t>(stasis_missile_trtype[n]);
#else
	missile->s.pos.trType = (trType_t)stasis_missile_trtype[n];
#endif
	missile->s.pos.trTime = level.time;
	missile->s.loopSound = stasis_missile_loopsound[n];
#ifdef SP_GAME
	missile->e_ThinkFunc = static_cast<thinkFunc_t>(stasis_missile_think[n]);
	missile->nextthink = stasis_missile_think_left[n] >= 0 ? level.time + stasis_missile_think_left[n] : 0;
	if (missile->e_ThinkFunc == thinkF_NULL)
	{
		missile->nextthink = 0;
	}
}
#else
	missile->think = stasis_missile_think[n];
	missile->nextthink = missile->think && stasis_missile_think_left[n] >= 0
		? level.time + stasis_missile_think_left[n]
		: 0;
}

//=============================================================================

static int ReflectionLevel(const gentity_t* player)
{
	// Determine reflection level.

	// Manual blocking flag (safe bit test)
	const qboolean manual_blocking = ((player->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	// NPCs may block manually depending on AI logic
	const int npc_is_blocking = manual_npc_saberblocking(player);

	if (manual_blocking || npc_is_blocking)
	{
		// Manual reflection: bounce toward crosshair / attacker
		return FORCE_LEVEL_3;
	}

	// Default: weak deflection
	return FORCE_LEVEL_1;
}

// A bolt that only glanced off the blade (not holding block, as SP): a human player's goes roughly where he looks,
// the closer the higher his saber defense; a bot's or an NPC's goes back at the one who shot it. (It flew off at random -
// a +-6 slop on a unit vector - and always staggered, even at saber defense 3.)
static void g_glance_missile_off_saber(gentity_t* blocker, gentity_t* missile, vec3_t fwd)
{
	vec3_t bounce_dir = { 0 };
	const float speed = VectorNormalize(missile->s.pos.trDelta);
	const gentity_t* shooter = G_GetEntitySafe(missile->r.ownerNum);

	if (blocker->s.number < MAX_CLIENTS && !(blocker->r.svFlags & SVF_BOT))
	{
		const int def = blocker->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE];
		float aim_factor = 2.0f;

		if (def >= FORCE_LEVEL_3)
		{
			aim_factor = 10.0f;
		}
		else if (def == FORCE_LEVEL_2)
		{
			aim_factor = 3.0f;
		}
		VectorMA(missile->s.pos.trDelta, aim_factor, fwd, bounce_dir);
	}
	else if (shooter && shooter != blocker && shooter->inuse)
	{
		VectorSubtract(shooter->r.currentOrigin, missile->r.currentOrigin, bounce_dir);
	}
	else
	{
		VectorScale(missile->s.pos.trDelta, -1.0f, bounce_dir);
	}
	VectorNormalize(bounce_dir);

	for (int i = 0; i < 3; i++)
	{
		bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
	}
	VectorNormalize(bounce_dir);

	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);
	missile->s.pos.trTime = level.time;
	VectorCopy(missile->r.currentOrigin, missile->s.pos.trBase);

	if (missile->s.weapon != WP_SABER && missile->s.weapon != G2_MODEL_PART)
	{
		missile->r.ownerNum = blocker->s.number;
	}
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		missile->think = NULL;
		missile->nextthink = 0;
	}
}

static void WP_HandleBoltBlockLegacy(gentity_t* bolt, gentity_t* blocker, trace_t* trace, vec3_t fwd)
{
	// Safety: validate pointers (bug fix – previously could crash on NULL)
	if (!bolt || !blocker || !blocker->client || !trace)
	{
		return;
	}

	qboolean saber_block_reflection = qfalse;
	qboolean bolt_block_reflection = qfalse;
	qboolean npc_reflection = qfalse;
	qboolean reflected = qfalse;

	// Handles all the behavior needed to saber block a blaster bolt.
	const int   other_def_level = ReflectionLevel(blocker);
	float slop_factor = (float)(MISHAP_MAXINACCURACY - 6) * (float)(FORCE_LEVEL_3 - blocker->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE]) / (float)FORCE_LEVEL_3;

	gentity_t* prev_owner = G_GetEntitySafe(bolt->r.ownerNum);

	const qboolean manual_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	const qboolean manual_proj_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean accurate_missile_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_ACCURATEMISSILEBLOCKING)) != 0) ? qtrue : qfalse;

	const int manual_run_blocking = manual_running_and_saberblocking(blocker);
	const int npc_is_blocking = manual_npc_saberblocking(blocker);

	// JKA mode works like base JKA: a bolt that hits the blade during a swing is deflected, but the swing
	// carries on (no parry / bounce / fatigue pose). A player holding attack keeps swinging too.
	const qboolean keep_swing = (PM_SaberInAttack(blocker->client->ps.saberMove)
		|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
		|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim)
		|| (!manual_blocking // not while holding block: block + attack is the bolt block mode, it plays the block poses
			&& (blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker))
			&& blocker->client->pers.cmd.buttons & BUTTON_ATTACK)) ? qtrue : qfalse;

	// Base forward direction from blocker view
	AngleVectors(blocker->client->ps.viewangles, fwd, NULL, NULL);

	// ------------------------------------------------------------
	//  DETERMINE REFLECTION MODE
	// ------------------------------------------------------------
	if (manual_blocking && !manual_proj_blocking)
	{
		saber_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	if (manual_blocking && manual_proj_blocking)
	{
		bolt_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	// (walk + block + attack held. This also asked for in_joystick: on the server that is the host's own
	// controller setting - every client and bot got it from the host, and on a dedicated server never.)
	if (accurate_missile_blocking)
	{
		if (level.time - blocker->client->ps.ManualblockStartTime < 1500)
		{
			saber_block_reflection = qfalse;
			bolt_block_reflection = qtrue;
		}
		else
		{
			saber_block_reflection = qtrue;
			bolt_block_reflection = qfalse;
		}
		npc_reflection = qfalse;
	}

	if (npc_is_blocking)
	{
		npc_reflection = qtrue;
	}

	//
	// Not blocking (no block button, not an NPC block): the bolt only glances off the blade, at a block point cost
	//
	if (other_def_level <= FORCE_LEVEL_1)
	{
		const int punish = BLOCKPOINTS_TEN;

		// not a real block: the bolt glances off the blade (it was a random deflect away for everyone)
		g_glance_missile_off_saber(blocker, bolt, fwd);

		if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
			!(blocker->r.svFlags & SVF_BOT))
		{
			Com_Printf(S_COLOR_YELLOW "the bolt only glances off the blade\n");
		}
		// the block points first, then the knockback looks at what is left (it reacts only to low block points now)
		PM_AddBlockFatigue(&blocker->client->ps, WP_ClassBlockPointCost(blocker, punish, qtrue));
		WP_BrokenBoltBlockKnockBack(blocker);
	}
	else
	{
		float block_points_used = 0.0f;

		//
		// Manual / running / NPC blocking: send to enemy. (Within 80 units every blocked bolt went to the enemy
		// here, whatever the block; SP has no such rule.)
		//
		if (bolt_block_reflection || npc_reflection)
		{
			g_reflect_missile_to_attacker(blocker, bolt, fwd);

			if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_YELLOW "GOES TO ENEMY\n");
			}

			if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_THIRTY)
			{
				if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_FATIGUE)
				{
					WP_BrokenBoltBlockKnockBack(blocker);
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE; // (SP; saberMove threw the move away mid anim)
				}
				else
				{
					if (!keep_swing)
					{
						WP_SaberFatiguedParryDirection(blocker, bolt->r.currentOrigin, qtrue);
					}
				}
			}
			else
			{
				if (!keep_swing)
				{
					WP_SaberBlockBolt(blocker, bolt->r.currentOrigin, qtrue);
				}
			}

			if (accurate_missile_blocking)
			{
				block_points_used = 2.0f;
			}
			else
			{
				block_points_used = WP_SaberBlockCost(blocker, bolt, bolt->r.currentOrigin);
			}

			block_points_used = WP_ClassBlockPointCost(blocker, (int)block_points_used, qtrue); // (the check used the raw cost)
			if (blocker->client->ps.fd.blockPoints < block_points_used)
			{
				blocker->client->ps.fd.blockPoints = 0;
			}
			else
			{
				WP_BlockPointsDrain(blocker, (int)block_points_used);
			}
		}
		else if (saber_block_reflection)
		{
			vec3_t angs = { 0 };
			vec3_t bounce_dir = { 0 };

			if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_YELLOW "GOES TO CROSSHAIR\n");
			}

			if (level.time - blocker->client->ps.ManualblockStartTime < 3000)
			{
				// Good: early manual block, minimal slop
				vectoangles(fwd, angs);
				AngleVectors(angs, fwd, NULL, NULL);
			}
			else if (blocker->client->pers.cmd.forwardmove > 0 /* (">= 0" counted standing still) */)
			{
				// Bad if moving forward: more slop
				slop_factor += Q_irand(2, 5);
				vectoangles(fwd, angs);
				angs[PITCH] += flrand(-slop_factor, slop_factor);
				angs[YAW] += flrand(-slop_factor, slop_factor);
				AngleVectors(angs, fwd, NULL, NULL);
			}
			else
			{
				// Average after 3 seconds: moderate slop
				slop_factor += Q_flrand(0.5f, 1.5f);
				vectoangles(fwd, angs);
				angs[PITCH] += flrand(-slop_factor, slop_factor);
				angs[YAW] += flrand(-slop_factor, slop_factor);
				AngleVectors(angs, fwd, NULL, NULL);
			}

			if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_TWENTYFIVE)
			{
				if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_FIFTEEN)
				{
					WP_BrokenBoltBlockKnockBack(blocker);
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE; // (SP; saberMove threw the move away mid anim)
				}
				else
				{
					if (!keep_swing)
					{
						WP_SaberFatiguedParryDirection(blocker, bolt->r.currentOrigin, qtrue);
					}
				}
			}
			else
			{
				if (!keep_swing)
				{
					wp_saber_block_non_random_missile(blocker, bolt->r.currentOrigin, qtrue);
				}
			}

			// Block point cost
			int cost = accurate_missile_blocking ? 2 : WP_SaberBlockCost(blocker, bolt, bolt->r.currentOrigin);

			cost = WP_ClassBlockPointCost(blocker, cost, qtrue); // (the check used the raw cost, the drain this)
			if (G_GetBlockPoints(blocker) < cost)
			{
				blocker->client->ps.fd.blockPoints = 0;
			}
			else
			{
				WP_BlockPointsDrain(blocker, cost);
			}

			// Save the original speed
			const float speed = VectorNormalize(bolt->s.pos.trDelta);

			VectorCopy(fwd, bounce_dir);
			VectorScale(bounce_dir, speed, bolt->s.pos.trDelta);

			bolt->s.pos.trTime = level.time;
			VectorCopy(bolt->r.currentOrigin, bolt->s.pos.trBase);

			if (bolt->s.weapon != WP_SABER && bolt->s.weapon != G2_MODEL_PART)
			{
				// You are mine now!
				bolt->r.ownerNum = blocker->s.number;
			}

			if (bolt->s.weapon == WP_ROCKET_LAUNCHER)
			{
				// Stop homing
				bolt->think = NULL;
				bolt->nextthink = 0;
			}
		}
		//
		// Default: send toward crosshair (with slop)
		//
		else
		{
			vec3_t angs = { 0 };
			vec3_t bounce_dir = { 0 };

			if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_YELLOW "GOES TO CROSSHAIR\n");
			}

			if (level.time - blocker->client->ps.ManualblockStartTime < 3000)
			{
				// Good: early manual block, minimal slop
				vectoangles(fwd, angs);
				AngleVectors(angs, fwd, NULL, NULL);
			}
			else if (blocker->client->pers.cmd.forwardmove > 0 /* (">= 0" counted standing still) */)
			{
				// Bad if moving forward: more slop
				slop_factor += Q_irand(1, 5);
				vectoangles(fwd, angs);
				angs[PITCH] += flrand(-slop_factor, slop_factor);
				angs[YAW] += flrand(-slop_factor, slop_factor);
				AngleVectors(angs, fwd, NULL, NULL);
			}
			else
			{
				// Average after 3 seconds: moderate slop
				slop_factor += Q_irand(1, 3);
				vectoangles(fwd, angs);
				angs[PITCH] += flrand(-slop_factor, slop_factor);
				angs[YAW] += flrand(-slop_factor, slop_factor);
				AngleVectors(angs, fwd, NULL, NULL);
			}

			if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_THIRTY)
			{
				if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_FATIGUE)
				{
					WP_BrokenBoltBlockKnockBack(blocker);
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE; // (SP; saberMove threw the move away mid anim)
				}
				else
				{
					if (!keep_swing)
					{
						WP_SaberFatiguedParryDirection(blocker, bolt->r.currentOrigin, qtrue);
					}
				}
			}
			else
			{
				if (!keep_swing)
				{
					wp_saber_block_non_random_missile(blocker, bolt->r.currentOrigin, qtrue);
				}
			}

			if (accurate_missile_blocking)
			{
				block_points_used = 2.0f;
			}
			else
			{
				block_points_used = WP_SaberBlockCost(blocker, bolt, bolt->r.currentOrigin);
			}

			block_points_used = WP_ClassBlockPointCost(blocker, (int)block_points_used, qtrue); // (the check used the raw cost)
			if (blocker->client->ps.fd.blockPoints < block_points_used)
			{
				blocker->client->ps.fd.blockPoints = 0;
			}
			else
			{
				WP_BlockPointsDrain(blocker, (int)block_points_used);
			}

			// Save the original speed
			const float speed = VectorNormalize(bolt->s.pos.trDelta);

			VectorCopy(fwd, bounce_dir);
			VectorScale(bounce_dir, speed, bolt->s.pos.trDelta);

			bolt->s.pos.trTime = level.time;
			VectorCopy(bolt->r.currentOrigin, bolt->s.pos.trBase);

			if (bolt->s.weapon != WP_SABER && bolt->s.weapon != G2_MODEL_PART)
			{
				// You are mine now!
				bolt->r.ownerNum = blocker->s.number;
			}

			if (bolt->s.weapon == WP_ROCKET_LAUNCHER)
			{
				// Stop homing
				bolt->think = NULL;
				bolt->nextthink = 0;
			}
		}
	}

	// Visual effect for the bolt being blocked: on the bolt, along its new flight. (It played at the blocker's feet,
	// with the blocker's weapon's effect - always the blaster one - facing the hit surface's normal.)
	{
		vec3_t new_dir = { 0 };
		VectorCopy(bolt->s.pos.trDelta, new_dir);
		VectorNormalize(new_dir);
		G_MissileReflectEffect(bolt, new_dir);
	}

	// For Jedi AI
	blocker->client->ps.saberEventFlags |= SEF_DEFLECTED;

	// Remember original owner for damage credit (may be NULL)
	bolt->activator = prev_owner;

	// Manual missile-blocking cooldown
	blocker->client->ps.ManualMBlockingTime = level.time + (600 - blocker->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] * 200);
}

static gentity_t* G_BoltShooter(const gentity_t* bolt)
{
	const int owner_num = bolt->r.ownerNum;
	return owner_num >= 0 && owner_num < ENTITYNUM_WORLD && g_entities[owner_num].inuse
		? &g_entities[owner_num] : NULL;
}

static gentity_t* G_BoltBlockEnemyInCone(const gentity_t* self, gentity_t* fallback, const float min_dot)
{
	static int entity_list[MAX_GENTITIES];
	vec3_t forward = { 0 }, mins = { 0 }, maxs = { 0 };
	gentity_t* best_enemy = fallback;
	float best_dist = 999999.0f;

	if (!self || !self->client)
	{
		return fallback;
	}
	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - 1024.0f;
		maxs[i] = self->r.currentOrigin[i] + 1024.0f;
	}
	const int count = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* check = &g_entities[entity_list[i]];
		vec3_t dir = { 0 };
		trace_t tr = { 0 };
		if (check == self || !check->inuse || !check->client || check->health <= 0
			|| check->client->playerTeam != self->client->enemyTeam)
		{
			continue;
		}
		if (check->s.number < MAX_CLIENTS && (check->client->pers.connected != CON_CONNECTED
			|| check->client->sess.sessionTeam == TEAM_SPECTATOR))
		{
			continue;
		}
		if (!trap->InPVS(check->r.currentOrigin, self->r.currentOrigin))
		{
			continue;
		}
		VectorSubtract(check->r.currentOrigin, self->r.currentOrigin, dir);
		const float dist = VectorNormalize(dir);
		if (DotProduct(dir, forward) < min_dot)
		{
			continue;
		}
		trap->Trace(&tr, self->r.currentOrigin, vec3_origin, vec3_origin, check->r.currentOrigin,
			self->s.number, MASK_SHOT, qfalse, 0, 0);
		if (tr.fraction < 1.0f && tr.entityNum != check->s.number)
		{
			continue;
		}
		if (dist < best_dist)
		{
			best_dist = dist;
			best_enemy = check;
		}
	}
	return best_enemy;
}

static void WP_BoltBlockPay(gentity_t* blocker, int cost)
{
	cost = WP_ClassBlockPointCost(blocker, cost, qtrue);
	if (G_GetBlockPoints(blocker) < cost)
	{
		blocker->client->ps.fd.blockPoints = 0;
	}
	else
	{
		WP_BlockPointsDrain(blocker, cost);
	}
}
#endif
