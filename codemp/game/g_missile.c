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
///								    https://www.moddb.com/mods/movie-duels											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

#include "g_local.h"
#include "g_things.h"
#include "w_saber.h"
#include "qcommon/q_shared.h"
#include "bg_vehicles.h"
#include "b_public.h"
#include <qcommon\q_math.h>
#include "bg_weapons.h"
#include "bg_public.h"
#include "g_public.h"
#include "anims.h"
#include "game/surfaceflags.h"
#include <string.h>
#include <qcommon\q_string.h>
#include "teams.h"
#include <qcommon\q_platform.h>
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
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_SaberInReflect(int move);
extern qboolean PM_SaberInIdle(int move);
extern qboolean PM_SaberInAttack(int move);
extern qboolean PM_SaberInTransitionAny(int move);
extern qboolean PM_SaberInSpecialAttack(int anim);
extern void CalcEntitySpot(const gentity_t* ent, spot_t spot, vec3_t point);
extern qboolean pm_walking_or_standing(const gentity_t* self);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern float manual_npc_saberblocking(const gentity_t* defender);
extern qboolean WP_BrokenBoltBlockKnockBack(gentity_t* victim);
extern qboolean WP_BoltBlockVictimFatigued(gentity_t* victim);
extern qboolean WP_ComputerSaberistBlocking(const gentity_t* ent);
extern qboolean WP_SaberBouncedSaberDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberBlockBolt(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
void WP_HandleBoltBlock(gentity_t* bolt, gentity_t* blocker, trace_t* trace, vec3_t fwd);
extern int WP_SaberBlockCost(gentity_t* defender, const gentity_t* attacker, vec3_t hit_locs);
extern void WP_BlockPointsDrain(const gentity_t* self, int fatigue);
extern int WP_ClassBlockPointCost(const gentity_t* blocker, int cost, qboolean vs_blaster);
extern void G_KnockOver(gentity_t* self, const gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
extern float manual_running_and_saberblocking(const gentity_t* defender);
extern qboolean WP_SaberFatiguedParryDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean PM_CrouchAnim(const int anim);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
extern qboolean PM_PainAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InKataAnim(const int anim);
extern int G_PickPainAnim(const gentity_t* self, vec3_t point, int hit_loc);
extern qboolean PM_InCartwheel(int anim);
extern qboolean PM_SaberInMassiveBounce(const int anim);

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

void g_reflect_missile_auto(const gentity_t* ent, gentity_t* missile, vec3_t forward)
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
	// Add small random slop (±0.2)
	//
	for (int i = 0; i < 3; i++)
	{
		bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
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

void G_StasisMissile(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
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
	if (missile->think == wp_stasis_missile_blow && stasis_missile_until[n])
	{
		stasis_missile_until[n] = level.time + STASIS_MISSILE_TIME; // held again: the full time
		return;
	}

	// its flight, to go on with later
	VectorCopy(missile->s.pos.trDelta, stasis_missile_delta[n]);
	stasis_missile_trtype[n] = missile->s.pos.trType;
	stasis_missile_think[n] = missile->think;
	stasis_missile_think_left[n] = missile->think && missile->nextthink > level.time
		? missile->nextthink - level.time
		: -1;
	stasis_missile_loopsound[n] = missile->s.loopSound;

	// held where it is
	BG_EvaluateTrajectory(&missile->s.pos, level.time, missile->r.currentOrigin);
	VectorCopy(missile->r.currentOrigin, missile->s.pos.trBase);
	// trDelta kept as the unit direction (the saved velocity is in stasis_missile_delta): the client draws
	// the bolt along trDelta, a zero one stood it upright. TR_STATIONARY does not move it.
	VectorNormalize(missile->s.pos.trDelta);
	missile->s.pos.trType = TR_STATIONARY;
	missile->s.pos.trTime = level.time;
	trap->LinkEntity((sharedEntity_t*)missile);
	missile->s.loopSound = stasisLoopSound;

	stasis_missile_until[n] = level.time + STASIS_MISSILE_TIME;
	missile->think = wp_stasis_missile_blow;
	missile->nextthink = level.time + FRAMETIME;
}

// someone touched it while held: a small blast
static void G_StasisMissileTouchBlow(gentity_t* missile)
{
	vec3_t up = { 0.0f, 0.0f, 1.0f };
	gentity_t* attacker = missile->parent ? missile->parent
		: missile->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[missile->r.ownerNum] : missile;

	stasis_missile_until[missile->s.number] = 0;
	missile->takedamage = qfalse;
	g_radius_damage(missile->r.currentOrigin, attacker, STASIS_MISSILE_TOUCH_DAMAGE, STASIS_MISSILE_TOUCH_RADIUS, missile,
		missile, MOD_BRYAR_PISTOL);
	G_PlayEffect(EFFECT_SPARK_EXPLOSION, missile->r.currentOrigin, up);
	G_FreeEntity(missile);
}

// a held missile, every frame: touched (it goes off), or its time up (it flies on)
void G_StasisMissileThink(gentity_t* missile)
{
	const int n = missile->s.number;
	if (!stasis_missile_until[n])
	{
		G_FreeEntity(missile); // (nothing kept of its flight)
		return;
	}

	vec3_t mins = { 0.0f, 0.0f, 0.0f }, maxs = { 0.0f, 0.0f, 0.0f };
	// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
	static int touch[MAX_GENTITIES];
	for (int i = 0; i < 3; i++)
	{
		mins[i] = missile->r.absmin[i] - 8.0f;
		maxs[i] = missile->r.absmax[i] + 8.0f;
	}
	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);
	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = &g_entities[touch[i]];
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
	VectorCopy(missile->r.currentOrigin, missile->s.pos.trBase);
	VectorCopy(stasis_missile_delta[n], missile->s.pos.trDelta);
	missile->s.pos.trType = (trType_t)stasis_missile_trtype[n];
	missile->s.pos.trTime = level.time;
	missile->s.loopSound = stasis_missile_loopsound[n];
	missile->think = stasis_missile_think[n];
	missile->nextthink = missile->think && stasis_missile_think_left[n] >= 0
		? level.time + stasis_missile_think_left[n]
		: 0;
}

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
	vec3_t velocity = { 0 };

	// reflect the velocity on the trace plane
	const int hit_time = level.previousTime + (level.time - level.previousTime) * trace->fraction;
	BG_EvaluateTrajectoryDelta(&ent->s.pos, hit_time, velocity);
	const float dot = DotProduct(velocity, trace->plane.normal);
	VectorMA(velocity, -2 * dot, trace->plane.normal, ent->s.pos.trDelta);

	if (ent->flags & FL_BOUNCE_SHRAPNEL)
	{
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
	VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
	ent->s.pos.trTime = level.time;

	if (ent->bounceCount != -5)
	{
		ent->bounceCount--;
	}
}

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
	SnapVector(origin);
	G_SetOrigin(ent, origin);

	// we don't have a valid direction, so just point straight up
	dir[0] = dir[1] = 0;
	dir[2] = 1;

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

static void G_Missile_Bounce_Effect(gentity_t* ent, vec3_t org, vec3_t dir, const qboolean hit_world)
{
	switch (ent->s.weapon)
	{
	case WP_BOWCASTER:
		if (hit_world)
		{
			G_PlayEffectID(G_EffectIndex("bowcaster/bounce_wall"), org, dir);
		}
		else
		{
			G_PlayEffectID(G_EffectIndex("bowcaster/deflect"), ent->r.currentOrigin, dir);
		}
		break;
	case WP_BLASTER:
	case WP_BRYAR_PISTOL:
	case WP_BRYAR_OLD:
	case WP_DROIDEKA:
		G_PlayEffectID(G_EffectIndex("blaster/deflect"), ent->r.currentOrigin, dir);
		break;
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
		G_PlayEffectID(G_EffectIndex("repeater/deflectblock"), ent->r.currentOrigin, dir);
		break;
	default:
	{
		gentity_t* te = G_TempEntity(org, EV_GRENADE_BOUNCE);
		VectorCopy(org, te->s.origin);
		VectorCopy(dir, te->s.angles);
		te->s.eventParm = 0;
		te->s.weapon = 0; //saberNum
		te->s.legsAnim = 0; //bladeNum
	}
	break;
	}
}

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

static void G_MissileBounceBeskarEffect(gentity_t* ent, vec3_t org, vec3_t dir, const qboolean hit_world)
{
	G_PlayEffectID(G_EffectIndex("blaster/beskar_impact"), ent->r.currentOrigin, dir);
}

static void G_MissileAddAlerts(gentity_t* ent)
{
	//Add the event
	if (ent->s.weapon == WP_THERMAL && (ent->delay - level.time < 2000 || ent->s.pos.trType == TR_INTERPOLATE))
	{
		//a thermal about to explode or rolling
		if (ent->delay - level.time < 500)
		{
			//half a second before it explodes!
			AddSoundEvent(ent->owner, ent->r.currentOrigin, ent->splashRadius * 2, AEL_DANGER_GREAT, qfalse, qtrue);
			AddSightEvent(ent->owner, ent->r.currentOrigin, ent->splashRadius * 2, AEL_DANGER_GREAT, 20);
		}
		else
		{
			//2 seconds until it explodes or it's rolling
			AddSoundEvent(ent->owner, ent->r.currentOrigin, ent->splashRadius * 2, AEL_DANGER, qfalse, qtrue);
			AddSightEvent(ent->owner, ent->r.currentOrigin, ent->splashRadius * 2, AEL_DANGER, 20);
		}
	}
	else
	{
		AddSoundEvent(ent->owner, ent->r.currentOrigin, 128, AEL_DISCOVERED, qfalse, qtrue);
		AddSightEvent(ent->owner, ent->r.currentOrigin, 256, AEL_DISCOVERED, 40);
	}
}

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

	if (level.time - self->s.time <= NOGHRI_GAS_DAMAGE_TIME && !Q_irand(0, 1))
	{
		g_radius_damage(self->r.currentOrigin, attacker, Q_irand(1, 4), self->splashRadius, NULL, self, MOD_GAS);
	}

	if (level.time - self->s.time > NOGHRI_GAS_LIFE)
	{
		G_FreeEntity(self);
	}
}

static void G_SpawnNoghriGasCloud(const gentity_t* missile, vec3_t origin)
{
	gentity_t* cloud = G_Spawn();
	vec3_t up = { 0, 0, 1 };

	cloud->classname = "noghri_gas";
	cloud->r.svFlags |= SVF_NOCLIENT;
	cloud->parent = missile->parent;
	cloud->splashRadius = missile->splashRadius;
	cloud->s.time = level.time;
	G_SetOrigin(cloud, origin);
	cloud->think = NoghriGasCloudThink;
	cloud->nextthink = level.time + FRAMETIME;

	G_PlayEffectID(G_EffectIndex("noghri_stick/gas_cloud"), origin, up);
	cloud->fx_time = level.time + 250;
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

//===========================grapplemod===============================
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
	hook->think = Weapon_HookFree;
	hook->s.eType = ET_MISSILE;
	hook->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	hook->s.weapon = WP_MELEE;
	hook->r.ownerNum = self->s.number;
	hook->methodOfDeath = MOD_ELECTROCUTE;
	hook->clipmask = MASK_SHOT;
	hook->parent = self;
	hook->targetEnt = NULL;
	hook->s.pos.trType = TR_LINEAR;
	hook->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME; // move a bit on the very first frame
	hook->s.otherEntityNum = self->s.number; // use to match beam in client
	VectorCopy(start, hook->s.pos.trBase);
	VectorScale(dir, g_grapple_shoot_speed.integer, hook->s.pos.trDelta); // lmo scale speed!
	SnapVector(hook->s.pos.trDelta); // save net bandwidth
	VectorCopy(start, hook->r.currentOrigin);
	self->client->hook = hook;

	return hook;
}

gentity_t* fire_stun(gentity_t* self, vec3_t start, vec3_t dir)
{
	VectorNormalize(dir);

	gentity_t* stun = G_Spawn();
	stun->classname = "stun";
	stun->nextthink = level.time + 10000;
	stun->think = Weapon_StunFree;
	stun->s.eType = ET_MISSILE;
	stun->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	stun->s.weapon = WP_STUN_BATON;
	stun->r.ownerNum = self->s.number;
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
	VectorCopy(start, stun->r.currentOrigin);
	self->client->stun = stun;

	return stun;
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
	return ent->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE];
}

// Safe access to blockPoints (fallback = 0)
static int G_GetBlockPoints(const gentity_t* ent)
{
	if (!G_HasClient(ent))
	{
		return 0;
	}
	return ent->client->ps.fd.blockPoints;
}

// Adds wildness to a direction vector
static void G_AddWildness(vec3_t dir, float amount)
{
	for (int i = 0; i < 3; i++)
	{
		dir[i] += Q_flrand(-amount, amount);
	}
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

static gentity_t* G_BoltBlockTarget(gentity_t* blocker, const gentity_t* bolt)
{
	gentity_t* enemy = blocker->enemy && blocker->enemy->inuse && blocker->enemy->health > 0
		? blocker->enemy : NULL;
	gentity_t* target = enemy && Q_irand(0, 3) ? enemy : G_BoltBlockEnemyInCone(blocker, enemy, 0.3f);
	gentity_t* shooter = G_BoltShooter(bolt);
	if (!target && shooter && shooter != blocker && shooter->health > 0)
	{
		target = shooter;
	}
	return target;
}

static void G_BoltBlockAimAt(const gentity_t* target, const gentity_t* bolt, vec3_t direction)
{
	vec3_t bullseye = { 0 };
	if (target->client)
	{
		CalcEntitySpot(target, SPOT_CHEST, bullseye);
	}
	else
	{
		VectorCopy(target->r.currentOrigin, bullseye);
	}
	bullseye[0] += Q_irand(-4, 4);
	bullseye[1] += Q_irand(-4, 4);
	bullseye[2] += Q_irand(-16, 4);
	VectorSubtract(bullseye, bolt->r.currentOrigin, direction);
	VectorNormalize(direction);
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

void WP_HandleBoltBlock(gentity_t* bolt, gentity_t* blocker, trace_t* trace, vec3_t fwd)
{
	// (2026-12-17) SJE SP's bolt block (code/game/g_missile.cpp WP_HandleBoltBlock), the SJE SP rules in MP:
	//  - block held, no attack: the bolt goes to the crosshair - exact for 3 s after the block started, then with slop
	//    (more when walking forward); a good block plays the non-random missile block, a weak one the fatigued parry
	//  - block + attack: the bolt goes to the enemy (75 %) or an enemy in front, else the shooter; the bolt block pose
	//  - a computer saberist blocking (MBF_NPCBLOCKING): to its enemy, the non-random missile block pose
	//  - less than 15 block points: a broken block (stagger / stumble, at 10 or less the saber flies)
	//  - no block: the player's bolt goes roughly where he looks (closer with more saber defense), a computer's back
	//    off the blade; block fatigue and the low block point knockback
	if (!bolt || !blocker || !blocker->client || !trace)
	{
		WP_HandleBoltBlockLegacy(bolt, blocker, trace, fwd);
		return;
	}

	vec3_t bounce_dir = { 0 };
	qboolean saber_reflection = qfalse;
	qboolean bolt_reflection = qfalse;
	qboolean npc_reflection = qfalse;
	qboolean reflected = qfalse;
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
	float slop = (float)(FORCE_LEVEL_3 - G_GetDefenseLevel(blocker)) / (float)FORCE_LEVEL_3;
	const float speed = VectorNormalize(bolt->s.pos.trDelta);

	AngleVectors(blocker->client->ps.viewangles, fwd, NULL, NULL);

	if (manual_blocking && !manual_proj_blocking)
	{
		saber_reflection = qtrue;
	}
	if (manual_blocking && manual_proj_blocking)
	{
		bolt_reflection = qtrue;
	}
	if (accurate)
	{
		if (level.time - blocker->client->ps.ManualblockStartTime < 1500)
		{
			saber_reflection = qfalse;
			bolt_reflection = qtrue;
		}
		else
		{
			saber_reflection = qtrue;
			bolt_reflection = qfalse;
		}
	}
	if (npc_is_blocking)
	{
		npc_reflection = qtrue;
	}
	// the saber in the hand and saber defense 1 or more
	if (blocker->client->ps.saberInFlight || G_GetDefenseLevel(blocker) < FORCE_LEVEL_1)
	{
		saber_reflection = bolt_reflection = npc_reflection = qfalse;
	}

	if (saber_reflection && !npc_reflection)
	{
		// MANUAL SABER BLOCK: GOES TO THE CROSSHAIR
		vec3_t angs = { 0 };

		if (level.time - blocker->client->ps.ManualblockStartTime < 3000)
		{
			VectorCopy(fwd, bounce_dir);
		}
		else
		{
			slop += blocker->client->pers.cmd.forwardmove > 0 ? (float)Q_irand(2, 5) : Q_flrand(0.5f, 1.5f);
			vectoangles(fwd, angs);
			angs[PITCH] += Q_flrand(-slop, slop);
			angs[YAW] += Q_flrand(-slop, slop);
			AngleVectors(angs, bounce_dir, NULL, NULL);
		}
		if (G_GetBlockPoints(blocker) < BLOCKPOINTS_FIFTEEN)
		{
			WP_BrokenBoltBlockKnockBack(blocker);
			blocker->client->ps.saberBlocked = BLOCKED_NONE;
			blocker->client->ps.saberBounceMove = LS_NONE;
		}
		else if (!keep_swing)
		{
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
			{
				WP_SaberFatiguedParryDirection(blocker, bolt->r.currentOrigin, qtrue);
			}
			else
			{
				wp_saber_block_non_random_missile(blocker, bolt->r.currentOrigin, qtrue);
			}
		}
		WP_BoltBlockPay(blocker, accurate ? 2 : WP_SaberBlockCost(blocker, bolt, bolt->r.currentOrigin));
		reflected = qtrue;
	}
	else if (bolt_reflection && !npc_reflection)
	{
		// MANUAL BOLT BLOCK: GOES TO THE ENEMY
		gentity_t* target = G_BoltBlockTarget(blocker, bolt);

		if (target)
		{
			G_BoltBlockAimAt(target, bolt, bounce_dir);
			if (!PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				G_AddWildness(bounce_dir, PM_SaberInAttack(blocker->client->ps.saberMove)
					|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim)
					|| G_GetBlockPoints(blocker) < BLOCKPOINTS_KNOCKAWAY ? 0.3f : 0.1f);
			}
			VectorNormalize(bounce_dir);
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_FIFTEEN)
			{
				WP_BrokenBoltBlockKnockBack(blocker);
				blocker->client->ps.saberBlocked = BLOCKED_NONE;
				blocker->client->ps.saberBounceMove = LS_NONE;
			}
			else if (!keep_swing)
			{
				if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
				{
					WP_SaberFatiguedParryDirection(blocker, bolt->r.currentOrigin, qtrue);
				}
				else
				{
					WP_SaberBlockBolt(blocker, bolt->r.currentOrigin, qtrue);
				}
			}
			WP_BoltBlockPay(blocker, WP_SaberBlockCost(blocker, bolt, bolt->r.currentOrigin) * 2);
			reflected = qtrue;
		}
	}
	else if (npc_reflection && !saber_reflection && !bolt_reflection)
	{
		// A COMPUTER SABERIST BLOCKING: GOES TO ITS ENEMY
		gentity_t* target = G_BoltBlockTarget(blocker, bolt);

		if (target)
		{
			G_BoltBlockAimAt(target, bolt, bounce_dir);
			if (!PM_SaberInParry(blocker->client->ps.saberMove) && !PM_SaberInReflect(blocker->client->ps.saberMove)
				&& !PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				G_AddWildness(bounce_dir, PM_SaberInAttack(blocker->client->ps.saberMove)
					|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim) ? 0.2f : 0.1f);
			}
			VectorNormalize(bounce_dir);
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_FIFTEEN)
			{
				WP_BrokenBoltBlockKnockBack(blocker);
				blocker->client->ps.saberBlocked = BLOCKED_NONE;
				blocker->client->ps.saberBounceMove = LS_NONE;
			}
			else if (!keep_swing)
			{
				if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
				{
					WP_SaberFatiguedParryDirection(blocker, bolt->r.currentOrigin, qtrue);
				}
				else
				{
					wp_saber_block_non_random_missile(blocker, bolt->r.currentOrigin, qtrue);
				}
			}
			WP_BoltBlockPay(blocker, accurate ? 2 : WP_SaberBlockCost(blocker, bolt, bolt->r.currentOrigin));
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

			VectorCopy(bolt->s.pos.trDelta, missile_dir);
			VectorMA(missile_dir, aim_factor, fwd, bounce_dir);
			VectorNormalize(bounce_dir);
			G_AddWildness(bounce_dir, blocker->client->ps.saberInFlight ? 0.8f : 0.4f);
		}
		else
		{
			// a computer: back off the blade (SP's saber bounce: towards the shooter, else back the way it came)
			gentity_t* shooter = G_BoltShooter(bolt);

			if (shooter && shooter != blocker && bolt->s.weapon != WP_SABER)
			{
				VectorSubtract(shooter->r.currentOrigin, bolt->r.currentOrigin, bounce_dir);
			}
			else
			{
				VectorScale(bolt->s.pos.trDelta, -1.0f, bounce_dir);
			}
			VectorNormalize(bounce_dir);
			G_AddWildness(bounce_dir, blocker->client->ps.saberInFlight ? 0.8f : 0.4f);
		}
		// the block points first, then the knockback looks at what is left (it reacts to low block points only)
		PM_AddBlockFatigue(&blocker->client->ps, WP_ClassBlockPointCost(blocker, punish, qtrue));
		WP_BrokenBoltBlockKnockBack(blocker);
		if ((d_blockinfo.integer || g_DebugSaberCombat.integer) && !(blocker->r.svFlags & SVF_BOT))
		{
			Com_Printf(S_COLOR_YELLOW "only randomly deflect away the bolt\n");
		}
	}
	else if ((d_blockinfo.integer || g_DebugSaberCombat.integer) && !(blocker->r.svFlags & SVF_BOT))
	{
		Com_Printf(S_COLOR_YELLOW "%s\n", saber_reflection ? "GOES TO CROSSHAIR" : "GOES TO ENEMY");
	}

	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, bolt->s.pos.trDelta);
	bolt->s.pos.trTime = level.time - 10;
	VectorCopy(bolt->r.currentOrigin, bolt->s.pos.trBase);
	if (bolt->s.weapon != WP_SABER && bolt->s.weapon != G2_MODEL_PART)
	{
		bolt->r.ownerNum = blocker->s.number;
	}
	if (bolt->s.weapon == WP_ROCKET_LAUNCHER)
	{
		bolt->think = NULL;
		bolt->nextthink = 0;
	}
	G_MissileReflectEffect(bolt, bounce_dir);
	blocker->client->ps.saberEventFlags |= SEF_DEFLECTED;
}