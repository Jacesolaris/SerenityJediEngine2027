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

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/b_local.h"
#include "cgame/cg_local.h"
#include "game/md_forcecrush.h"

extern cvar_t* g_spskill;
#else
#include "qcommon/q_shared.h"
#endif

void G_SetEnemy(gentity_t* self, gentity_t* enemy);
#ifdef SP_GAME
void finish_spawning_turret(gentity_t* base);
#else
qboolean turret_base_spawn_top(gentity_t* base);
#endif
void ObjectDie(gentity_t* self, gentity_t* attacker);

#ifdef SP_GAME
//special routine for tracking angles between client and server -rww
void turret_SetBoneAngles(gentity_t* ent, const char* bone, const vec3_t angles);

extern gentity_t* player;
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern qboolean G_ClearViewEntity(gentity_t* ent);
extern void G_SetViewEntity(gentity_t* self, gentity_t* viewEntity);
extern gentity_t* CreateMissile(vec3_t org, vec3_t dir, float vel, int life, gentity_t* owner,
	qboolean alt_fire = qfalse);
extern cvar_t* com_outcast;

constexpr auto ARM_ANGLE_RANGE = 60;
constexpr auto HEAD_ANGLE_RANGE = 90;

constexpr auto SPF_TURRETG2_TURBO = 4;
constexpr auto SPF_TURRETG2_LEAD_ENEMY = 8;
// misc_turretG2 only. That is the MP turret entity; its map spawnflags (START_OFF 1, UPSIDE_DOWN 2, CANRESPAWN 4,
// TURBO 8, LEAD 16, SHOWRADAR 32) are turned into the flags of this file by SP_misc_turretG2.
constexpr auto SPF_TURRETG2_CANRESPAWN = 16;
constexpr auto SPF_TURRETG2_MP_RULES = 32; // works as in MP: finds its own enemies (also as a turbolaser), can be destroyed

#define name "models/map_objects/imp_mine/turret_canon.glm"
#define name2 "models/map_objects/imp_mine/turret_damage.md3"
#define name3 "models/map_objects/wedge/laser_cannon_model.glm"

//------------------------------------------------------------------------------------------------------------
void TurretPain(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, const vec3_t point, int damage,
	const int mod,
	int hit_loc)
	//------------------------------------------------------------------------------------------------------------
{
	vec3_t dir = {};

	VectorSubtract(point, self->currentOrigin, dir);
	VectorNormalize(dir);

	if (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT)
	{
#else
//------------------------------------------------------------------------------------------------------------
void TurretPain(gentity_t* self, gentity_t* attacker, int damage)
//------------------------------------------------------------------------------------------------------------
{
	if (self->targetEnt)
	{
		self->targetEnt->health = self->health;
		if (self->targetEnt->maxHealth)
		{
			G_ScaleNetHealth(self->targetEnt);
		}
	}

	if (attacker->client && attacker->client->ps.weapon == WP_DEMP2)
	{
#endif
		// DEMP2 makes the turret stop shooting for a bit..and does extra feedback
		self->attackDebounceTime = level.time + 800 + Q_flrand(0.0f, 1.0f) * 500;
#ifdef SP_GAME
		G_PlayEffect("sparks/spark_exp_nosnd", point, dir);
#else
		self->painDebounceTime = self->attackDebounceTime;
#endif
	}

	if (!self->enemy)
	{
		//react to being hit
		G_SetEnemy(self, attacker);
	}

#ifdef SP_GAME
	G_PlayEffect("sparks/spark_exp_nosnd", point, dir);

	// the map's target to fire when it is hurt (an MP map's "paintarget", at most every "painwait" ms, kept in
	// fx_time: on mp/siege_destroyer2 the turbolasers have it said that they are under attack)
	if (self->paintarget && self->paintarget[0] && self->disconnectDebounceTime <= level.time)
	{
		if (g_developer && g_developer->integer)
		{
			gi.Printf("turret %d hurt by %d: fires its paintarget '%s'\n", self->s.number, attacker ? attacker->s.number : -1,
				self->paintarget);
		}
		G_UseTargets2(self, self, self->paintarget);
		self->disconnectDebounceTime = level.time + self->fx_time;
	}
}

//------------------------------------------------------------------------------------------------------------
void turret_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath, int dflags,
	int hit_loc)
	//------------------------------------------------------------------------------------------------------------
{
	vec3_t forward = { 0, 0, -1 };

	// Turn off the thinking of the base & use it's targets
	self->e_ThinkFunc = thinkF_NULL;
	self->e_UseFunc = useF_NULL;

	// clear my data
	self->e_DieFunc = dieF_NULL;
	self->takedamage = qfalse;
	self->health = 0;
	self->s.loopSound = 0;

	// hack the effect angle so that explode death can orient the effect properly
	if (self->spawnflags & 2)
	{
		VectorSet(forward, 0, 0, 1);
	}

	if (self->spawnflags & SPF_TURRETG2_TURBO)
	{
		//(a direction is wanted here; it was given the turret's angles, which are 0 0 0 for most: no direction at all)
		vec3_t up = { 0, 0, 1 };
		if (self->spawnflags & 2)
		{
			up[2] = -1;
		}
		G_PlayEffect(G_EffectIndex("explosions/fighter_explosion2"), self->currentOrigin, up);
	}
	else
	{
		if (self->fxID > 0)
		{
			vec3_t pos = {};
			VectorMA(self->currentOrigin, 12, forward, pos);
			G_PlayEffect(self->fxID, pos, forward);
		}
	}
#else
}

//------------------------------------------------------------------------------------------------------------
static void TurretBasePain(const gentity_t* self, gentity_t* attacker, const int damage)
//------------------------------------------------------------------------------------------------------------
{
	if (self->targetEnt)
	{
		self->targetEnt->health = self->health;
		if (self->targetEnt->maxHealth)
		{
			G_ScaleNetHealth(self->targetEnt);
		}

		TurretPain(self->targetEnt, attacker, damage);
	}
}

//------------------------------------------------------------------------------------------------------------
static void auto_turret_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath)
//------------------------------------------------------------------------------------------------------------
{
	vec3_t forward = { 0, 0, 1 }, pos = { 0 };

	// Turn off the thinking of the base & use it's targets
	g_entities[self->r.ownerNum].think = NULL;
	g_entities[self->r.ownerNum].use = NULL;

	// clear my data
	self->die = NULL;
	self->takedamage = qfalse;
	self->s.health = self->health = 0;
	self->s.loopSound = 0;
	self->s.shouldtarget = qfalse;
	//self->s.owner = MAX_CLIENTS; //not owned by any client

	VectorCopy(self->r.currentOrigin, pos);
	pos[2] += self->r.maxs[2] * 0.5f;
	G_PlayEffect(EFFECT_EXPLOSION_TURRET, pos, forward);
	G_PlayEffectID(G_EffectIndex("turret/explode"), pos, forward);
#endif

	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
#ifdef SP_GAME
		G_RadiusDamage(self->currentOrigin, attacker, self->splashDamage, self->splashRadius, attacker, MOD_UNKNOWN);
	}

	if (self->s.eFlags & EF_SHADER_ANIM)
	{
		self->s.frame = 1; // black
#else
		g_radius_damage(self->r.currentOrigin,
			attacker,
			self->splashDamage,
			self->splashRadius,
			attacker,
			NULL,
			MOD_UNKNOWN);
#endif
	}

	self->s.weapon = 0; // crosshair code uses this to mark crosshair red

#ifdef SP_GAME
	if (self->s.modelindex2)
	{
		// switch to damage model if we should
		self->s.modelindex = self->s.modelindex2;
#else
	if (self->s.model_index2)
	{
		// switch to damage model if we should
		self->s.modelIndex = self->s.model_index2;

		if (self->targetEnt && self->targetEnt->s.model_index2)
		{
			self->targetEnt->s.modelIndex = self->targetEnt->s.model_index2;
		}
#endif

		VectorCopy(self->SHR_currentAngles, self->s.apos.trBase);
		VectorClear(self->s.apos.trDelta);

		if (self->target)
		{
			G_UseTargets(self, attacker);
		}

#ifdef SP_GAME
		if (self->spawnflags & SPF_TURRETG2_CANRESPAWN)
		{
			//a misc_turretG2 that comes back after "count" ms (turret_base_think)
			self->e_ThinkFunc = thinkF_turret_base_think;
			self->nextthink = level.time + self->count;
		}
	}
	else
	{
		ObjectDie(self, attacker);
	}
}

// A destroyed misc_turretG2 with CANRESPAWN is back: working model, full health, on.
static void turretG2_respawn(gentity_t* self)
{
	self->e_UseFunc = useF_turret_base_use;
	self->e_PainFunc = painF_TurretPain;
	self->e_DieFunc = dieF_turret_die;
	self->takedamage = qtrue;
	self->health = self->max_health;
	self->enemy = nullptr;

	self->s.modelindex = G_ModelIndex(name); //the damage model was swapped in when it died
	if (self->s.eFlags & EF_SHADER_ANIM)
	{
		self->s.frame = 0; // glow
	}
	self->s.weapon = WP_TURRET; // crosshair code uses this to mark crosshair red

	self->nextthink = level.time + FRAMETIME;
}

// The team a turret sees a target as: a ship counts as its pilot's.
static team_t turret_target_team(const gentity_t* target)
{
	if (target->m_pVehicle && target->m_pVehicle->m_pPilot && target->m_pVehicle->m_pPilot->client)
	{
		return target->m_pVehicle->m_pPilot->client->playerTeam;
	}
	return target->client->playerTeam;
}

// Where a turret aims at / looks for a target: a ship has no eyes, use its middle.
static void turret_target_point(const gentity_t* target, vec3_t point)
{
	if (target->client && !target->m_pVehicle)
	{
		VectorCopy(target->client->renderInfo.eyePoint, point);
	}
	else
	{
		VectorCopy(target->currentOrigin, point);
	}
}

//start an animation on model_root both server side and client side
static void TurboLaser_SetBoneAnim(gentity_t* eweb, const int startFrame, const int endFrame)
{
	if (eweb->s.torsoAnim == startFrame && eweb->s.legsAnim == endFrame)
	{
		//already playing this anim, let's flag it to restart
		//eweb->s.torsoFlip = !eweb->s.torsoFlip;
	}
	else
	{
		eweb->s.torsoAnim = startFrame;
		eweb->s.legsAnim = endFrame;
	}

	//now set the animation on the server ghoul2 instance.
	assert(&eweb->ghoul2[0]);
	gi.G2API_SetBoneAnim(&eweb->ghoul2[0], "model_root", startFrame, endFrame,
		BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND, 1.0f, level.time, -1, 100);
}

constexpr auto START_DIS = 15;

extern void WP_FireTurboLaserMissile(gentity_t* ent, vec3_t start, vec3_t dir);
#else
	}
	else
	{
		ObjectDie(self, attacker);
	}
}

//------------------------------------------------------------------------------------------------------------
static void bottom_die(const gentity_t* self, gentity_t* inflictor, gentity_t* attacker, const int damage,
	const int meansOfDeath)
	//------------------------------------------------------------------------------------------------------------
{
	if (self->targetEnt && self->targetEnt->health > 0)
	{
		self->targetEnt->health = self->health;
		if (self->targetEnt->maxHealth)
		{
			G_ScaleNetHealth(self->targetEnt);
		}
		auto_turret_die(self->targetEnt, inflictor, attacker, damage, meansOfDeath);
	}
}

#define START_DIS 15
#endif

//----------------------------------------------------------------
static void turret_fire(gentity_t* ent, vec3_t start, vec3_t dir)
//----------------------------------------------------------------
{
#ifdef SP_GAME
	vec3_t org = {}, ang = {};
#else
	vec3_t org = { 0 };
#endif

	if (SHR_PointContents(start, ent->s.number) & MASK_SHOT)
	{
		return;
	}

	VectorMA(start, -START_DIS, dir, org); // dumb....

#ifdef SP_GAME
	if (ent->random)
	{
		vectoangles(dir, ang);
		ang[PITCH] += Q_flrand(-ent->random, ent->random);
		ang[YAW] += Q_flrand(-ent->random, ent->random);
		AngleVectors(ang, dir, nullptr, nullptr);
	}

	vectoangles(dir, ang);

	if (ent->spawnflags & SPF_TURRETG2_TURBO)
	{
		//muzzle flash
		G_PlayEffect(G_EffectIndex("turret/turb_muzzle_flash"), org, dir); //(was given the angles as a direction)
		G_SoundOnEnt(ent, CHAN_LESS_ATTEN, "sound/vehicles/weapons/turbolaser/fire1");

		WP_FireTurboLaserMissile(ent, start, dir);
		if (ent->alt_fire)
		{
			TurboLaser_SetBoneAnim(ent, 2, 3);
		}
		else
		{
			TurboLaser_SetBoneAnim(ent, 0, 1);
		}
	}
	else
	{
		G_PlayEffect("blaster/muzzle_flash", org, dir);

		gentity_t* bolt = G_Spawn();
#else
	G_PlayEffectID(ent->genericValue13, org, dir);

	gentity_t* bolt = G_Spawn();

	//use a custom shot effect
	bolt->s.otherentityNum2 = ent->genericValue14;
	//use a custom impact effect
	bolt->s.emplacedOwner = ent->genericValue15;
#endif

		bolt->classname = "turret_proj";
		bolt->nextthink = level.time + 10000;
#ifdef SP_GAME
		bolt->e_ThinkFunc = thinkF_G_FreeEntity;
		bolt->s.eType = ET_MISSILE;
		bolt->s.weapon = WP_BLASTER;
		bolt->owner = ent;
		bolt->damage = ent->damage;
		bolt->dflags = DAMAGE_NO_KNOCKBACK | DAMAGE_HEAVY_WEAP_CLASS;
		// Don't push them around, or else we are constantly re-aiming
		bolt->splashDamage = 0;
		bolt->splashRadius = 0;
		bolt->methodOfDeath = MOD_ENERGY;
#else
	bolt->think = G_FreeEntity;
	bolt->s.eType = ET_MISSILE;
	bolt->s.weapon = WP_EMPLACED_GUN;
	bolt->r.ownerNum = ent->s.number;
	bolt->damage = ent->damage;
	bolt->alliedTeam = ent->alliedTeam;
	bolt->teamnodmg = ent->teamnodmg;
	//bolt->dflags = DAMAGE_NO_KNOCKBACK;// | DAMAGE_HEAVY_WEAP_CLASS;		// Don't push them around, or else we are constantly re-aiming
	bolt->splashDamage = ent->damage;
	bolt->splashRadius = 100;
	bolt->methodOfDeath = MOD_TARGET_LASER;
	bolt->splashMethodOfDeath = MOD_TARGET_LASER;
#endif
		bolt->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
#ifdef SP_GAME
		bolt->trigger_formation = qfalse; // don't draw tail on first frame
#endif
	//bolt->trigger_formation = qfalse;		// don't draw tail on first frame

		VectorSet(bolt->SHR_maxs, 1.5, 1.5, 1.5);
		VectorScale(bolt->SHR_maxs, -1, bolt->SHR_mins);
		bolt->s.pos.trType = TR_LINEAR;
		bolt->s.pos.trTime = level.time;
		VectorCopy(start, bolt->s.pos.trBase);
#ifdef SP_GAME
		VectorScale(dir, 1100, bolt->s.pos.trDelta);
#else
	VectorScale(dir, ent->mass, bolt->s.pos.trDelta);
#endif
		SnapVector(bolt->s.pos.trDelta); // save net bandwidth
		VectorCopy(start, bolt->SHR_currentOrigin);

#ifdef SP_GAME
	}
}

//-----------------------------------------------------
void turret_head_think(gentity_t* self)
//-----------------------------------------------------
{
	// if it's time to fire and we have an enemy, then gun 'em down!  pushDebounce time controls next fire time
	if (self->enemy && self->pushDebounceTime < level.time && self->attackDebounceTime < level.time)
	{
		// set up our next fire time
		self->pushDebounceTime = level.time + self->wait;

		vec3_t fwd = {}, org = {};
		mdxaBone_t boltMatrix = {};

		// Getting the flash bolt here
		gi.G2API_GetBoltMatrix(self->ghoul2,
			0,
			self->spawnflags & SPF_TURRETG2_TURBO
			? (self->alt_fire
				? gi.G2API_AddBolt(&self->ghoul2[0], "*muzzle2")
				: gi.G2API_AddBolt(&self->ghoul2[0], "*muzzle1"))
			: gi.G2API_AddBolt(&self->ghoul2[0], "*flash03"),
			&boltMatrix,
			self->currentAngles,
			self->currentOrigin,
			level.time,
			nullptr,
			self->modelScale);
		if (self->spawnflags & SPF_TURRETG2_TURBO)
		{
			self->alt_fire = static_cast<qboolean>(!self->alt_fire);
		}

		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, org);

		if (self->spawnflags & SPF_TURRETG2_TURBO)
		{
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, fwd);
		}
		else
		{
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Y, fwd);
		}

		VectorMA(org, START_DIS, fwd, org);

		turret_fire(self, org, fwd);
		self->fly_sound_debounce_time = level.time; //used as lastShotTime
	}
}

//-----------------------------------------------------
static void turret_aim(gentity_t* self)
//-----------------------------------------------------
{
	vec3_t desired_angles = {};
	float diff_yaw = 0.0f, diff_pitch = 0.0f;
	const float max_yaw_speed = self->spawnflags & SPF_TURRETG2_TURBO ? 30.0f : 14.0f;
	const float max_pitch_speed = self->spawnflags & SPF_TURRETG2_TURBO ? 15.0f : 3.0f;

	// move our gun base yaw to where we should be at this time....
	EvaluateTrajectory(&self->s.apos, level.time, self->currentAngles);
	self->currentAngles[YAW] = AngleNormalize360(self->currentAngles[YAW]);
	self->speed = AngleNormalize360(self->speed);

	if (self->enemy)
	{
		vec3_t org2 = {};
		vec3_t org = {};
		vec3_t enemy_dir = {};
		// ...then we'll calculate what new aim adjustments we should attempt to make this frame
		// Aim at enemy
		turret_target_point(self->enemy, org);
		if (self->spawnflags & 2)
		{
			org[2] -= 15;
		}
		else
		{
			org[2] -= 5;
		}

		if (self->spawnflags & SPF_TURRETG2_LEAD_ENEMY && self->spawnflags & SPF_TURRETG2_MP_RULES && self->mass > 0)
		{
			//aim ahead of a moving target, by as much as it moves while the shot is on its way (as in MP)
			vec3_t diff = {}, velocity = {};
			VectorSubtract(org, self->s.origin, diff);
			const float dist = VectorNormalize(diff);
			if (self->enemy->client)
			{
				VectorCopy(self->enemy->client->ps.velocity, velocity);
			}
			else
			{
				VectorCopy(self->enemy->s.pos.trDelta, velocity);
			}
			VectorMA(org, dist / self->mass, velocity, org);
		}
		mdxaBone_t boltMatrix = {};

		// Getting the "eye" here
		gi.G2API_GetBoltMatrix(self->ghoul2,
			0,
			self->spawnflags & SPF_TURRETG2_TURBO
			? (self->alt_fire
				? gi.G2API_AddBolt(&self->ghoul2[0], "*muzzle2")
				: gi.G2API_AddBolt(&self->ghoul2[0], "*muzzle1"))
			: gi.G2API_AddBolt(&self->ghoul2[0], "*flash03"),
			&boltMatrix,
			self->currentAngles,
			self->s.origin,
			level.time,
			nullptr,
			self->modelScale);

		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, org2);

		VectorSubtract(org, org2, enemy_dir);
		vectoangles(enemy_dir, desired_angles);

		diff_yaw = AngleSubtract(self->currentAngles[YAW], desired_angles[YAW]);
		diff_pitch = AngleSubtract(self->speed, desired_angles[PITCH]);
	}
	else
	{
		// no enemy, so make us slowly sweep back and forth as if searching for a new one
		//		diffYaw = sin( level.time * 0.0001f + self->count ) * 5.0f;	// don't do this for now since it can make it go into walls.
	}

	if (diff_yaw)
	{
		vec3_t set_angle = {};
		// cap max speed....
		if (fabs(diff_yaw) > max_yaw_speed)
		{
			diff_yaw = diff_yaw >= 0 ? max_yaw_speed : -max_yaw_speed;
		}

		// ...then set up our desired yaw
		VectorSet(set_angle, 0.0f, diff_yaw, 0.0f);

		VectorCopy(self->currentAngles, self->s.apos.trBase);
		VectorScale(set_angle, -5, self->s.apos.trDelta);
		self->s.apos.trTime = level.time;
		self->s.apos.trType = TR_LINEAR;
	}

	if (diff_pitch)
	{
		if (fabs(diff_pitch) > max_pitch_speed)
		{
			// cap max speed
			self->speed += diff_pitch > 0.0f ? -max_pitch_speed : max_pitch_speed;
		}
		else
		{
			// small enough, so just add half the diff so we smooth out the stopping
			self->speed -= diff_pitch; //desiredAngles[PITCH];
		}

		// Note that this is NOT interpolated, so it will be less smooth...On the other hand, it does use Ghoul2 to blend, so it may smooth it out a bit?
		if (self->spawnflags & SPF_TURRETG2_TURBO)
		{
			if (self->spawnflags & 2)
			{
				VectorSet(desired_angles, 0.0f, 0.0f, -self->speed);
			}
			else
			{
				VectorSet(desired_angles, 0.0f, 0.0f, self->speed);
			}
			turret_SetBoneAngles(self, "pitch", desired_angles);
		}
		else
		{
			// Note that this is NOT interpolated, so it will be less smooth...On the other hand, it does use Ghoul2 to blend, so it may smooth it out a bit?
			if (self->spawnflags & 2)
			{
				VectorSet(desired_angles, self->speed, 0.0f, 0.0f);
			}
			else
			{
				VectorSet(desired_angles, -self->speed, 0.0f, 0.0f);
			}
			gi.G2API_SetBoneAngles(&self->ghoul2[0], "Bone_body", desired_angles,
				BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z, POSITIVE_X, nullptr, 100, cg.time);
		}
	}

	if (diff_yaw || diff_pitch)
	{
		self->s.loopSound = G_SoundIndex(self->spawnflags & SPF_TURRETG2_TURBO
			? "sound/vehicles/weapons/turbolaser/turn.wav"
			: "sound/chars/turret/move.wav");
	}
	else
	{
		self->s.loopSound = 0;
	}
}

//-----------------------------------------------------
static void turret_turnoff(gentity_t* self)
//-----------------------------------------------------
{
	if (self->enemy == nullptr)
	{
		// we don't need to turnoff
		return;
	}

	if (self->spawnflags & SPF_TURRETG2_TURBO)
	{
		TurboLaser_SetBoneAnim(self, 4, 5);
	}

	// shut-down sound
	if (!(self->spawnflags & SPF_TURRETG2_TURBO))
	{
		G_Sound(self, G_SoundIndex("sound/chars/turret/shutdown.wav"));
	}

	// make turret play ping sound for 5 seconds
	self->aimDebounceTime = level.time + 5000;

	// Clear enemy
	self->enemy = nullptr;
}
#else
	bolt->parent = ent;
}

//-----------------------------------------------------
void turret_head_think(gentity_t* self)
//-----------------------------------------------------
{
	gentity_t* top = &g_entities[self->r.ownerNum];
	if (!top)
	{
		return;
	}
	if (self->painDebounceTime > level.time)
	{
		vec3_t v_up = { 0 };
		VectorSet(v_up, 0, 0, 1);
		G_PlayEffect(EFFECT_SPARKS, self->r.currentOrigin, v_up);
		if (Q_irand(0, 3))
		{
			//25% chance of still firing
			return;
		}
	}
	// if it's time to fire and we have an enemy, then gun 'em down!  pushDebounce time controls next fire time
	if (self->enemy && self->setTime < level.time && self->attackDebounceTime < level.time)
	{
		vec3_t fwd = { 0 }, org = { 0 };
		// set up our next fire time
		self->setTime = level.time + self->wait;

		/*
		mdxaBone_t	boltMatrix;

		// Getting the flash bolt here
		trap->G2API_GetBoltMatrix( self->ghoul2, self->playerModel,
					self->torsoBolt,
					&boltMatrix, self->r.currentAngles, self->r.currentOrigin, (cg.time?cg.time:level.time),
					NULL, self->s.modelScale );

		trap->G2API_GiveMeVectorFromMatrix( boltMatrix, ORIGIN, org );
		trap->G2API_GiveMeVectorFromMatrix( boltMatrix, POSITIVE_Y, fwd );
		*/
		VectorCopy(top->r.currentOrigin, org);
		org[2] += top->r.maxs[2] - 8;
		AngleVectors(top->r.currentAngles, fwd, NULL, NULL);

		VectorMA(org, START_DIS, fwd, org);

		turret_fire(top, org, fwd);
		self->fly_sound_debounce_time = level.time; //used as lastShotTime
	}
}

//-----------------------------------------------------
static void turret_aim(const gentity_t* self)
//-----------------------------------------------------
{
	vec3_t desired_angles = { 0 }, setAngle = { 0 };
	float diff_yaw = 0.0f, diff_pitch = 0.0f;
	const float pitchCap = 40.0f;
	gentity_t* top = &g_entities[self->r.ownerNum];
	if (!top)
	{
		return;
	}

	// move our gun base yaw to where we should be at this time....
	BG_EvaluateTrajectory(&top->s.apos, level.time, top->r.currentAngles);
	top->r.currentAngles[YAW] = AngleNormalize180(top->r.currentAngles[YAW]);
	top->r.currentAngles[PITCH] = AngleNormalize180(top->r.currentAngles[PITCH]);
	float max_yaw_speed = top->speed;

	if (self->painDebounceTime > level.time)
	{
		desired_angles[YAW] = top->r.currentAngles[YAW] + flrand(-45, 45);
		desired_angles[PITCH] = top->r.currentAngles[PITCH] + flrand(-10, 10);

		if (desired_angles[PITCH] < -pitchCap)
		{
			desired_angles[PITCH] = -pitchCap;
		}
		else if (desired_angles[PITCH] > pitchCap)
		{
			desired_angles[PITCH] = pitchCap;
		}

		diff_yaw = AngleSubtract(desired_angles[YAW], top->r.currentAngles[YAW]);
		diff_pitch = AngleSubtract(desired_angles[PITCH], top->r.currentAngles[PITCH]);
		max_yaw_speed = flrand(-5, 5);
	}
	else if (self->enemy)
	{
		vec3_t org2 = { 0 };
		vec3_t org = { 0 };
		vec3_t enemy_dir = { 0 };
		// ...then we'll calculate what new aim adjustments we should attempt to make this frame
		// Aim at enemy
		VectorCopy(self->enemy->r.currentOrigin, org);
		org[2] += self->enemy->r.maxs[2] * 0.5f;
		if (self->enemy->s.eType == ET_NPC &&
			self->enemy->s.NPC_class == CLASS_VEHICLE &&
			self->enemy->m_pVehicle &&
			self->enemy->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
		{
			//hack!
			org[2] += 32.0f;
		}
		/*
		mdxaBone_t	boltMatrix;

		// Getting the "eye" here
		trap->G2API_GetBoltMatrix( self->ghoul2, self->playerModel,
					self->torsoBolt,
					&boltMatrix, self->r.currentAngles, self->s.origin, (cg.time?cg.time:level.time),
					NULL, self->s.modelScale );

		trap->G2API_GiveMeVectorFromMatrix( boltMatrix, ORIGIN, org2 );
		*/
		VectorCopy(top->r.currentOrigin, org2);

		VectorSubtract(org, org2, enemy_dir);
		vectoangles(enemy_dir, desired_angles);
		desired_angles[PITCH] = AngleNormalize180(desired_angles[PITCH]);

		if (desired_angles[PITCH] < -pitchCap)
		{
			desired_angles[PITCH] = -pitchCap;
		}
		else if (desired_angles[PITCH] > pitchCap)
		{
			desired_angles[PITCH] = pitchCap;
		}

		diff_yaw = AngleSubtract(desired_angles[YAW], top->r.currentAngles[YAW]);
		diff_pitch = AngleSubtract(desired_angles[PITCH], top->r.currentAngles[PITCH]);
	}
	else
	{
		//FIXME: Pan back and forth in original facing
		// no enemy, so make us slowly sweep back and forth as if searching for a new one
		desired_angles[YAW] = sin(level.time * 0.0001f + top->count);
		desired_angles[YAW] *= 60.0f;
		desired_angles[YAW] += self->s.angles[YAW];
		desired_angles[YAW] = AngleNormalize180(desired_angles[YAW]);
		diff_yaw = AngleSubtract(desired_angles[YAW], top->r.currentAngles[YAW]);
		diff_pitch = AngleSubtract(0, top->r.currentAngles[PITCH]);
		max_yaw_speed = 1.0f;
	}

	if (diff_yaw)
	{
		// cap max speed....
		if (fabs(diff_yaw) > max_yaw_speed)
		{
			diff_yaw = diff_yaw >= 0 ? max_yaw_speed : -max_yaw_speed;
		}
	}
	if (diff_pitch)
	{
		if (fabs(diff_pitch) > max_yaw_speed)
		{
			// cap max speed
			diff_pitch = diff_pitch > 0.0f ? max_yaw_speed : -max_yaw_speed;
		}
	}
	// ...then set up our desired yaw
	VectorSet(setAngle, diff_pitch, diff_yaw, 0);

	VectorCopy(top->r.currentAngles, top->s.apos.trBase);
	VectorScale(setAngle, 1000 / FRAMETIME, top->s.apos.trDelta);
	top->s.apos.trTime = level.time;
	top->s.apos.trType = TR_LINEAR_STOP;
	top->s.apos.trDuration = FRAMETIME;

	if (diff_yaw || diff_pitch)
	{
		top->s.loopSound = G_SoundIndex("sound/vehicles/weapons/hoth_turret/turn.wav");
	}
	else
	{
		top->s.loopSound = 0;
	}
}

//-----------------------------------------------------
static void turret_turnoff(gentity_t* self)
//-----------------------------------------------------
{
	gentity_t* top = &g_entities[self->r.ownerNum];
	if (top != NULL)
	{
		//still have a top
		//stop it from rotating
		VectorCopy(top->r.currentAngles, top->s.apos.trBase);
		VectorClear(top->s.apos.trDelta);
		top->s.apos.trTime = level.time;
		top->s.apos.trType = TR_STATIONARY;
	}

	self->s.loopSound = 0;
	// shut-down sound
	//G_Sound( self, CHAN_BODY, G_SoundIndex( "sound/chars/turret/shutdown.wav" ));

	// Clear enemy
	self->enemy = NULL;
}

//-----------------------------------------------------
static void turret_sleep(gentity_t* self)
//-----------------------------------------------------
{
	if (self->enemy == NULL)
	{
		// we don't need to play sound
		return;
	}

	// make turret play ping sound for 5 seconds
	self->aimDebounceTime = level.time + 5000;

	// Clear enemy
	self->enemy = NULL;
}
#endif

//-----------------------------------------------------
static qboolean turret_find_enemies(gentity_t* self)
{
#ifdef SP_GAME
	// HACK for t2_wedge!!! (misc_turret turbolasers get their enemies from scripts; a misc_turretG2 finds its own)
	const auto mp_rules = static_cast<qboolean>((self->spawnflags & SPF_TURRETG2_MP_RULES) != 0);
	if (self->spawnflags & SPF_TURRETG2_TURBO && !mp_rules)
	{
		return qfalse;
	}
#endif

	qboolean found = qfalse;
	float best_dist = self->radius * self->radius;
	vec3_t org = { 0 }, org2 = { 0 };

	// FIX: move large array off stack → static buffer
	static gentity_t* entity_list[MAX_GENTITIES];

#ifdef SP_GAME
	gentity_t* bestTarget = NULL;

	if (self->aimDebounceTime > level.time)
	{
		if (self->painDebounceTime < level.time)
		{
			if (!(self->spawnflags & SPF_TURRETG2_TURBO))
			{
				G_Sound(self, G_SoundIndex("sound/chars/turret/ping.wav"));
			}
			self->painDebounceTime = level.time + 1000;
		}
	}

	VectorCopy(self->currentOrigin, org2);

	if (self->spawnflags & 2)
	{
		org2[2] += 20.0f;
	}
	else
	{
		org2[2] -= 20.0f;
	}
#else
	trace_t tr_buf = { 0 };
	trace_t* tr = &tr_buf;

	gentity_t* bestTarget = NULL;

	const gentity_t* top = &g_entities[self->r.ownerNum];
	if (!top)
	{
		return qfalse;
	}

	// Turret alert ping logic
	if (self->aimDebounceTime > level.time)
	{
		if (self->timestamp < level.time)
		{
			self->timestamp = level.time + 1000;
		}
	}

	VectorCopy(top->r.currentOrigin, org2);
#endif

	const int count = G_RadiusList(org2, self->radius, self, qtrue, entity_list);

	for (int i = 0; i < count; i++)
	{
		gentity_t* target = entity_list[i];

#ifdef SP_GAME
		if (target->client == NULL)
		{
			continue;
		}
		if (target == self ||
			target->takedamage == qfalse ||
			target->health <= 0 ||
			(target->flags & FL_NOTARGET))
		{
			continue;
		}
		if (mp_rules)
		{
			if (target->m_pVehicle)
			{
				//a ship: only with someone in it, and he counts (his team, notarget)
				const gentity_t* pilot = target->m_pVehicle->m_pPilot;
				if (!pilot || pilot->flags & FL_NOTARGET)
				{
					continue;
				}
			}
			else if (target->s.m_iVehicleNum)
			{
				//someone inside a closed ship: the ship is the target
				const gentity_t* veh = &g_entities[target->s.m_iVehicleNum];
				if (veh->m_pVehicle && veh->m_pVehicle->m_pVehicleInfo->hideRider)
				{
					continue;
				}
			}
			if (turret_target_team(target) == self->noDamageTeam)
			{
				continue;
			}
		}
		else if (target->client->playerTeam == self->noDamageTeam)
		{
			continue;
		}
#else
		if (!target || !target->client)
		{
			continue;
		}
		if (target == self || !target->takedamage || target->health <= 0 || (target->flags & FL_NOTARGET))
		{
			continue;
		}
		if (target->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}
		if (target->client->tempSpectate >= level.time)
		{
			continue;
		}

		// Allied team check
		if (self->alliedTeam)
		{
			if (target->client)
			{
				if (target->client->sess.sessionTeam == self->alliedTeam)
				{
					continue;
				}
			}
			else if (target->teamnodmg == self->alliedTeam)
			{
				continue;
			}
		}
#endif
		if (!SHR_InPVS(org2, target->SHR_currentOrigin))
		{
			continue;
		}

#ifdef SP_GAME
		turret_target_point(target, org);

		if (self->spawnflags & 2)
		{
			org[2] -= 15.0f;
		}
		else
		{
			org[2] += 5.0f;
		}

		trace_t tr;
		gi.trace(&tr, org2, NULL, NULL, org, self->s.number,
			MASK_SHOT, (EG2_Collision)0, 0);

		if (!tr.allsolid &&
			!tr.startsolid &&
			(tr.fraction == 1.0f || tr.entityNum == target->s.number))
		{
			vec3_t enemy_dir = {};
			VectorSubtract(target->currentOrigin, self->currentOrigin, enemy_dir);
#else
		VectorCopy(target->r.currentOrigin, org);
		org[2] += target->r.maxs[2] * 0.5f;

		trap->Trace(tr, org2, NULL, NULL, org, self->s.number, MASK_SHOT, qfalse, 0, 0);

		if (!tr->allsolid && !tr->startsolid &&
			(tr->fraction == 1.0f || tr->entityNum == target->s.number))
		{
			vec3_t enemy_dir = { 0 };
			VectorSubtract(target->r.currentOrigin, top->r.currentOrigin, enemy_dir);
#endif
			const float enemy_dist = VectorLengthSquared(enemy_dir);

#ifdef SP_GAME
			if (enemy_dist < best_dist)
			{
#else
			// Prefer closer targets OR AT-STs over non‑AT‑STs
			if (enemy_dist < best_dist ||
				(!Q_stricmp("atst_vehicle", target->NPC_type) &&
					bestTarget &&
					Q_stricmp("atst_vehicle", bestTarget->NPC_type)))
			{
#endif
				if (self->attackDebounceTime < level.time)
				{
#ifdef SP_GAME
					if (!(self->spawnflags & SPF_TURRETG2_TURBO))
					{
						G_Sound(self, G_SoundIndex("sound/chars/turret/startup.wav"));
					}
#endif
					self->attackDebounceTime = level.time + 1400;
				}

				bestTarget = target;
				best_dist = enemy_dist;
				found = qtrue;
			}
		}
	}

#ifdef SP_GAME
	if (found == qtrue)
	{
		if (self->enemy == NULL)
		{
			AddSoundEvent(bestTarget, self->currentOrigin, 256, AEL_DISCOVERED);
			AddSightEvent(bestTarget, self->currentOrigin, 512, AEL_DISCOVERED, 20);
		}
#else
	if (found)
	{
#endif

		G_SetEnemy(self, bestTarget);

		if (VALIDSTRING(self->target2))
		{
			G_UseTargets2(self, self, self->target2);
		}
	}

	return found;
}

//-----------------------------------------------------
void turret_base_think(gentity_t* self)
//-----------------------------------------------------
{
	qboolean turn_off = qtrue;

#ifdef SP_GAME
	self->nextthink = level.time + FRAMETIME;

	if (self->health <= 0)
	{
		//destroyed: only a misc_turretG2 that can respawn still thinks, when its time is up (turret_die)
		if (self->spawnflags & SPF_TURRETG2_CANRESPAWN)
		{
			turretG2_respawn(self);
		}
		return;
	}
#endif

	if (self->spawnflags & 1)
	{
		// not turned on
		turret_turnoff(self);

#ifdef SP_GAME
		turret_aim(self);

		// No target
		self->flags |= FL_NOTARGET;
		return;
	}
	// I'm all hot and bothered
	self->flags &= ~FL_NOTARGET;
#else
		// No target
		self->flags |= FL_NOTARGET;
		self->nextthink = -1; //never think again
		return;
	}
	// I'm all hot and bothered
	self->flags &= ~FL_NOTARGET;
	//remember to keep thinking!
	self->nextthink = level.time + FRAMETIME;
#endif

	if (!self->enemy)
	{
		if (turret_find_enemies(self))
		{
			turn_off = qfalse;
		}
	}
#ifndef SP_GAME
	else if (self->enemy->client && self->enemy->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		//don't keep going after spectators
		self->enemy = NULL;
	}
	else if (self->enemy->client && self->enemy->client->tempSpectate >= level.time)
	{
		//don't keep going after spectators
		self->enemy = NULL;
	}
#endif
	else
	{
		//FIXME: remain single-minded or look for a new enemy every now and then?
		if (self->enemy->health > 0)
		{
			vec3_t enemy_dir = { 0 };
			// enemy is alive
			VectorSubtract(self->enemy->SHR_currentOrigin, self->SHR_currentOrigin, enemy_dir);
			const float enemy_dist = VectorLengthSquared(enemy_dir);

			if (enemy_dist < self->radius * self->radius)
			{
				// was in valid radius
#ifdef SP_GAME
				vec3_t org2 = {};

				// Look from where turret_find_enemies looks from, a little way out of the base, and not from the origin.
				// That is where the turret is mounted, on (or in) the ceiling, or the floor for an upside-down one, so
				// it can be on the solid side. Nothing is in the PVS of a point in solid: such a turret gave up the
				// enemy it had just found every two seconds, found it again at once and took its 1.4 seconds to start
				// up again.
				VectorCopy(self->currentOrigin, org2);
				if (!(self->spawnflags & SPF_TURRETG2_TURBO) || self->spawnflags & SPF_TURRETG2_MP_RULES)
				{
					//(not the turbolaser a script aims: that one never looks for an enemy, and is left as it was)
					org2[2] += self->spawnflags & 2 ? 20.0f : -20.0f;
				}

				if (gi.inPVS(org2, self->enemy->currentOrigin))
				{
					vec3_t org = {};
					// Every now and again, check to see if we can even trace to the enemy
					trace_t tr;

					turret_target_point(self->enemy, org);
#else
				if (trap->InPVS(self->r.currentOrigin, self->enemy->r.currentOrigin))
				{
					vec3_t org2 = { 0 };
					vec3_t org = { 0 };
					// Every now and again, check to see if we can even trace to the enemy
					trace_t tr = { 0 };

					if (self->enemy->client)
					{
						VectorCopy(self->enemy->client->renderInfo.eyePoint, org);
					}
					else
					{
						VectorCopy(self->enemy->r.currentOrigin, org);
					}
					VectorCopy(self->r.currentOrigin, org2);
					if (self->spawnflags & 2)
					{
						org2[2] += 10;
					}
					else
					{
						org2[2] -= 10;
					}
#endif
					SHR_Trace(&tr, org2, NULL, NULL, org, self->s.number, MASK_SHOT);

#ifdef SP_GAME
					if (self->spawnflags & SPF_TURRETG2_TURBO && !(self->spawnflags & SPF_TURRETG2_MP_RULES)
						|| !tr.allsolid && !tr.startsolid && tr.entityNum == self->enemy->s.number)
					{
#else
					if (!tr.allsolid && !tr.startsolid && tr.entityNum == self->enemy->s.number)
					{
#endif
						turn_off = qfalse; // Can see our enemy
					}
				}
			}
		}

		turret_head_think(self);
	}

	if (turn_off)
	{
		if (self->bounceCount < level.time) // bounceCount is used to keep the thing from ping-ponging from on to off
		{
#ifdef SP_GAME
			turret_turnoff(self);
#else
			turret_sleep(self);
#endif
		}
	}
	else
	{
		// keep our enemy for a minimum of 2 seconds from now
		self->bounceCount = level.time + 2000 + Q_flrand(0.0f, 1.0f) * 150;
	}

	turret_aim(self);
}

//-----------------------------------------------------------------------------
void turret_base_use(gentity_t* self, gentity_t* other, gentity_t* activator)
//-----------------------------------------------------------------------------
{
	// Toggle on and off
	self->spawnflags = self->spawnflags ^ 1;

#ifdef SP_GAME
	if (self->s.eFlags & EF_SHADER_ANIM && self->spawnflags & 1) // Start_Off
	{
		self->s.frame = 1; // black
	}
	else
	{
		self->s.frame = 0; // glow
	}
}

// Force Crush (2026-12-23, g_combat.cpp): the guns the force grip takes, a turret on its ceiling, wall or floor or a portable
// sentry. Not a turbolaser, and not one of his own side. Players only.
qboolean G_ForceCrushGun(const gentity_t* self, const gentity_t* gun)
{
	return gun->inuse && !gun->client && gun->health > 0 && gun->takedamage && gun->e_DieFunc == dieF_turret_die
		&& gun->ghoul2.size() && !(gun->flags & FL_DMG_BY_HEAVY_WEAP_ONLY)
		&& (!Q_stricmp("PAS", gun->classname) || !(gun->spawnflags & SPF_TURRETG2_TURBO))
		&& gun->noDamageTeam != self->client->playerTeam
		&& (!self->s.number || G_ControlledByPlayer(self)) ? qtrue : qfalse;
}

// how it hangs or stands there once the grip wrenched it 'snaps' times (0: as it aims)
void G_ForceCrushGunPose(gentity_t* gun, const int snaps)
{
	const qboolean sentry = !Q_stricmp("PAS", gun->classname) ? qtrue : qfalse;
	for (int i = 0; i < FORCECRUSH_GUN_BONES; i++)
	{
		vec3_t angles = {};
		if (forceCrushGuns[i].sentry != sentry)
		{
			continue;
		}
		ForceCrush_GunBend(i, snaps, angles);
		if (!Q_stricmp("Bone_body", forceCrushGuns[i].bone))
		{
			angles[PITCH] += gun->spawnflags & 2 ? gun->speed : -gun->speed; // (turret_aim)
		}
		else if (sentry && !Q_stricmp("Bone_barrel", forceCrushGuns[i].bone))
		{
			angles[PITCH] -= gun->random; // (pas_think)
		}
		else if (sentry && !Q_stricmp("bone_hinge", forceCrushGuns[i].bone))
		{
			angles[ROLL] += gun->speed - gun->s.angles[YAW];
		}
		gi.G2API_SetBoneAngles(&gun->ghoul2[0], forceCrushGuns[i].bone, angles, BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z,
			sentry && !Q_stricmp("Bone_barrel", forceCrushGuns[i].bone) ? NEGATIVE_X : POSITIVE_X, nullptr, FORCECRUSH_BLEND,
			level.time);
	}
}

//special routine for tracking angles between client and server -rww
void turret_SetBoneAngles(gentity_t* ent, const char* bone, const vec3_t angles)
{
	//Now set the angles on our server instance if we have one.

	if (!ent->ghoul2.size())
	{
		return;
	}

	constexpr int flags = BONE_ANGLES_POSTMULT;
	constexpr Eorientations up = POSITIVE_Y;
	constexpr Eorientations right = NEGATIVE_Z;
	constexpr Eorientations forward = NEGATIVE_X;

	gi.G2API_SetBoneAngles(&ent->ghoul2[0], bone, angles, flags, up,
		right, forward, nullptr, 100, level.time);
}

static void turret_set_models(gentity_t* self, const qboolean dying)
{
	if (dying)
	{
		if (!(self->spawnflags & SPF_TURRETG2_TURBO))
		{
			self->s.modelindex = G_ModelIndex(name2);
			self->s.modelindex2 = G_ModelIndex(name);
		}

		gi.G2API_RemoveGhoul2Model(self->ghoul2, 0);
	}
	else
	{
		if (!(self->spawnflags & SPF_TURRETG2_TURBO))
		{
			self->s.modelindex = G_ModelIndex(name);
			self->s.modelindex2 = G_ModelIndex(name2);
			//set the new onw
			gi.G2API_InitGhoul2Model(self->ghoul2,
				name,
				0, //base->s.modelindex,
				//note, this is not the same kind of index - this one's referring to the actual
				//index of the model in the g2 instance, whereas modelindex is the index of a
				//configstring -rww
				0,
				0,
				0,
				0);
		}
		else
		{
			self->s.modelindex = G_ModelIndex(name3);
			//set the new onw
			gi.G2API_InitGhoul2Model(self->ghoul2,
				name3,
				0, //base->s.modelindex,
				//note, this is not the same kind of index - this one's referring to the actual
				//index of the model in the g2 instance, whereas modelindex is the index of a
				//configstring -rww
				0,
				0,
				0,
				0);
		}

		if (self->spawnflags & SPF_TURRETG2_TURBO)
		{
			//different pitch bone and muzzle flash points
			turret_SetBoneAngles(self, "pitch", vec3_origin);
		}
		else
		{
			turret_SetBoneAngles(self, "Bone_body", vec3_origin);
		}
	}
}
#else
	/*
	if (( self->s.eFlags & EF_SHADER_ANIM ) && ( self->spawnflags & 1 )) // Start_Off
	{
		self->s.frame = 1; // black
	}
	else
	{
		self->s.frame = 0; // glow
	}
	*/
}

/*QUAKED misc_turret (1 0 0) (-48 -48 0) (48 48 144) START_OFF
Large 2-piece turbolaser turret

  START_OFF - Starts off

  radius - How far away an enemy can be for it to pick it up (default 1024)
  wait	- Time between shots (default 300 ms)
  dmg	- How much damage each shot does (default 100)
  health - How much damage it can take before exploding (default 3000)
  speed - how fast it turns (default 10)

  splashDamage - How much damage the explosion does (300)
  splashRadius - The radius of the explosion (128)

  shotspeed - speed at which projectiles will move

  targetname - Toggles it on/off
  target - What to use when destroyed
  target2 - What to use when it decides to start shooting at an enemy

  showhealth - set to 1 to show health bar on this entity when crosshair is over it

  teamowner - crosshair shows green for this team, red for opposite team
	0 - none
	1 - red
	2 - blue

  alliedTeam - team that this turret won't target
	0 - none
	1 - red
	2 - blue

  teamnodmg - team that turret does not take damage from
	0 - none
	1 - red
	2 - blue

"icon" - icon that represents the objective on the radar
*/
extern void SP_misc_turretG2(gentity_t* base);
#endif

/*QUAKED misc_turret (1 0 0) (-8 -8 -22) (8 8 0) START_OFF UPSIDE_DOWN TURBO
Turret that hangs from the ceiling, will aim and shoot at enemies

  START_OFF - Starts off
  UPSIDE_DOWN - make it rest on a surface/floor instead of hanging from the ceiling
  TURBO - Big-ass, Boxy Death Star Turbo Laser version

  radius - How far away an enemy can be for it to pick it up (default 512)
  wait	- Time between shots (default 150 ms)
  dmg	- How much damage each shot does (default 5)
  health - How much damage it can take before exploding (default 100)

  splashDamage - How much damage the explosion does
  splashRadius - The radius of the explosion
  NOTE: If either of the above two are 0, it will not make an explosion

  targetname - Toggles it on/off
  target - What to use when destroyed
  target2 - What to use when it decides to start shooting at an enemy

  team - team that is not targeted by and does not take damage from this turret
	"player",
	"enemy",	(default)
	"neutral"
*/
//-----------------------------------------------------
void SP_misc_turret(gentity_t* base)
//-----------------------------------------------------
{
	char* s = NULL;

#ifdef SP_GAME
	turret_set_models(base, qfalse);

	gi.G2API_SetBoneAngles(&base->ghoul2[base->playerModel], "Bone_body", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Y,
		POSITIVE_Z, POSITIVE_X, nullptr, 0, 0);
	base->torsoBolt = gi.G2API_AddBolt(&base->ghoul2[base->playerModel], "*flash03");

	finish_spawning_turret(base);

	if (base->spawnflags & 1) // Start_Off
	{
		base->s.frame = 1; // black
	}
	else
	{
		base->s.frame = 0; // glow
	}
#else
	//wahoo turret - actually a spawn flag of 5 spawns a huge space turbo turret
	//and others spawn the normal g2 turret so fixed this if statement.  In sp, spawnflags
	//are checked for the value of 5 to spawn the turbo turrets, but in mp it checks for
	//a spawn flag of 8 in sp_misc_turretg2, so setting to 8 before spawning.  No hoth style
	//turrets can be found in sp so far.
	// SP maps use misc_turret for their wall / ceiling turrets (SP's SP_misc_turret: the G2 turret_canon, with TURBO a
	// turbolaser): Missions always spawn those, as SP (2026-11-16, DH: doom_comm's turrets were missing; they needed
	// g_allowturret, default 0, and "spawnflags & 5" made every START_OFF turret a space turbo turret);
	// g_allowturret 1 also gives them in the other game types
	if (level.gametype == GT_SINGLE_PLAYER || g_allowturret.integer)
	{
		// SP's spawnflags in misc_turretG2's (2026-12-12, DH: t2_wedge's turbolasers stood upside down on the floor):
		// SP has TURBO 4, LEAD 8, CANRESPAWN 16 (g_turret.cpp), misc_turretG2 CANRESPAWN 4, TURBO 8, LEAD 16. So
		// t2_wedge's four turbolasers (START_OFF | TURBO) came up as small ceiling turrets that respawn.
		const int spFlags = base->spawnflags;

		base->spawnflags &= ~(4 | 8 | 16 | 32);
		base->spawnflags |= (spFlags & 4 ? 8 : 0) | (spFlags & 8 ? 16 : 0) | (spFlags & 16 ? 4 : 0);
		SP_misc_turretG2(base);
		return;
	}

	base->s.model_index2 = G_model_index("models/map_objects/hoth/turret_bottom.md3");
	base->s.modelIndex = G_model_index("models/map_objects/hoth/turret_base.md3");
#endif
	G_SpawnString("icon", "", &s);
	if (s && s[0])
	{
		// We have an icon, so index it now.  We are reusing the genericenemyindex
		// variable rather than adding a new one to the entity state.
		base->s.genericenemyindex = G_IconIndex(s);
	}

#ifdef SP_GAME
	base->s.eFlags |= EF_SHADER_ANIM;
}

static void turretG2_set_models(gentity_t* self, qboolean dying)
{
	if (dying)
	{
		if (!(self->spawnflags & SPF_TURRETG2_TURBO))
		{
			self->s.modelindex = G_ModelIndex(name2);
			self->s.modelindex2 = G_ModelIndex(name);
		}

		gi.G2API_RemoveGhoul2Model(self->ghoul2, 0);
	}
	else
	{
		if (!(self->spawnflags & SPF_TURRETG2_TURBO))
		{
			self->s.modelindex = G_ModelIndex(name);
			self->s.modelindex2 = G_ModelIndex(name2);
			//set the new onw
			gi.G2API_InitGhoul2Model(self->ghoul2,
				name,
				0, //base->s.modelindex,
				//note, this is not the same kind of index - this one's referring to the actual
				//index of the model in the g2 instance, whereas modelindex is the index of a
				//configstring -rww
				0,
				0,
				0,
				0);
		}
		else
		{
			self->s.modelindex = G_ModelIndex(name3);
			//set the new onw
			gi.G2API_InitGhoul2Model(self->ghoul2,
				name3,
				0, //base->s.modelindex,
				//note, this is not the same kind of index - this one's referring to the actual
				//index of the model in the g2 instance, whereas modelindex is the index of a
				//configstring -rww
				0,
				0,
				0,
				0);
		}

		/*self->s.modelGhoul2 = 1;
		if ( (self->spawnflags&SPF_TURRETG2_TURBO) )
		{//larger
			self->s.g2radius = 128;
		}
		else
		{
			self->s.g2radius = 80;
		}*/

		if ((self->spawnflags & SPF_TURRETG2_TURBO))
		{//different pitch bone and muzzle flash points
			turret_SetBoneAngles(self, "pitch", vec3_origin);
			//self->genericValue11 = gi.G2API_AddBolt( self->ghoul2, 0, "*muzzle1" );
			//self->genericValue12 = gi.G2API_AddBolt( self->ghoul2, 0, "*muzzle2" );
		}
		else
		{
			turret_SetBoneAngles(self, "Bone_body", vec3_origin);
			//self->genericValue11 = gi.G2API_AddBolt( self->ghoul2, 0, "*flash03" );
		}
	}
}

/*QUAKED misc_turretG2 (1 0 0) (-8 -8 -22) (8 8 0) START_OFF UPSIDE_DOWN CANRESPAWN TURBO LEAD SHOWRADAR
The turret of the MP maps, working here as it does there: it finds its own enemies (also as a turbolaser), it can be
destroyed, and it takes the MP keys.

  START_OFF - Starts off
  UPSIDE_DOWN - make it rest on a surface/floor instead of hanging from the ceiling
  CANRESPAWN - will respawn after being killed (use count). Not the turbolaser: that one is gone for good.
  TURBO - Big-ass, Boxy Death Star Turbo Laser version
  LEAD - Turret will aim ahead of moving targets ("lead" them)
  SHOWRADAR - show on radar

  radius - How far away an enemy can be for it to pick it up (default 512, turbolaser 32768)
  wait	- Time between shots (default 150 ms, turbolaser 1000)
  dmg	- How much damage each shot does (default 5, turbolaser 500)
  health - How much damage it can take before exploding (default 100, turbolaser 2000)
  count - if CANRESPAWN spawnflag, decides how long it is before gun respawns (in ms) - defaults to 20000 (20 seconds)
  random - random error (in degrees) of projectile direction when it comes out of the muzzle (turbolaser only, default 2)
  shotspeed - the speed of the missile a turbolaser fires (default 20000)

  splashDamage - How much damage the explosion does
  splashRadius - The radius of the explosion

  targetname - Toggles it on/off
  target - What to use when destroyed
  target2 - What to use when it decides to start shooting at an enemy

  alliedTeam - team that this turret won't target and takes no damage from (teamnodmg is read the same way)
	0 - none given: "team", else the enemy's
	1 - red / siege team 1: the player's (the player starts at that team's spawn points, g_client.cpp
		SelectMultiplayerSpawnPoint)
	2 - blue / siege team 2: the enemy's

  customscale - custom scaling size. 100 is normal size, 1024 is the max scaling. this will change the bounding box size, so be careful of starting in solid!

"icon" - icon that represents the objective on the radar
*/
//-----------------------------------------------------
void SP_misc_turretG2(gentity_t* base)
//-----------------------------------------------------
{
	char* s = nullptr;
	int custom_scale = 0, allied_team = 0;

	//the map has the MP spawnflags; from here on the turret code wants its own
	const int map_flags = base->spawnflags;
	const auto turbo = static_cast<qboolean>((map_flags & 8) != 0);
	const auto show_radar = static_cast<qboolean>((map_flags & 32) != 0);

	base->spawnflags = map_flags & 3 | SPF_TURRETG2_MP_RULES;
	if (turbo)
	{
		base->spawnflags |= SPF_TURRETG2_TURBO;
	}
	if (map_flags & 16)
	{
		base->spawnflags |= SPF_TURRETG2_LEAD_ENEMY;
	}
	if (map_flags & 4)
	{
		base->spawnflags |= SPF_TURRETG2_CANRESPAWN;
	}

	//finish_spawning_turret has the SP turbolaser's values as defaults, and uses count for something else
	const int respawn_time = base->count ? base->count : 20000;
	const auto map_wait = static_cast<qboolean>(base->wait != 0);
	const auto map_damage = static_cast<qboolean>(base->damage != 0);

	turretG2_set_models(base, qfalse);

	if (!turbo)
	{
		base->torsoBolt = gi.G2API_AddBolt(&base->ghoul2[0], "*flash03");
	}

	G_SpawnString("icon", "", &s);

	if (s && s[0])
	{
		// We have an icon, so index it now.  We are reusing the genericenemyindex
		// variable rather than adding a new one to the entity state.
		base->s.genericenemyindex = G_IconIndex(s);
	}
	finish_spawning_turret(base);

	base->count = respawn_time;
	G_SpawnInt("painwait", "0", &base->fx_time); // ms between firing its paintarget (TurretPain)
	base->disconnectDebounceTime = 0;
	if (g_developer && g_developer->integer && base->paintarget && base->paintarget[0])
	{
		gi.Printf("turret %d: paintarget '%s' every %d ms, health %d\n", base->s.number, base->paintarget, base->fx_time,
			base->health);
	}

	G_SpawnInt("alliedTeam", "0", &allied_team);
	if (!allied_team)
	{
		G_SpawnInt("teamnodmg", "0", &allied_team);
	}
	// the player plays for the map's team 1 (he starts at its spawn points), the other team is the enemy:
	// e.g. mp/siege_destroyer2, team 1 the Rebels, team 2 the Imperials whose Star Destroyer's turrets fire at him
	if (allied_team == 1)
	{
		base->noDamageTeam = TEAM_PLAYER;
	}
	else if (allied_team == 2)
	{
		base->noDamageTeam = TEAM_ENEMY;
	}

	G_SpawnInt("customscale", "0", &custom_scale);
	if (custom_scale > 1023)
	{
		custom_scale = 1023;
	}
	const float scale = custom_scale > 0 ? custom_scale / 100.0f : 1.0f;

	if (turbo)
	{
		//the SP turbolaser is scenery that a script aims: twice the size, no team, can't be hurt
		G_SpawnFloat("shotspeed", "20000", &base->mass);
		if (!map_wait)
		{
			base->wait = 1000;
		}
		if (!map_damage)
		{
			base->damage = 500;
		}

		if (allied_team != 1 && allied_team != 2)
		{
			base->noDamageTeam = TEAM_ENEMY;
		}
		base->flags &= ~FL_DMG_BY_HEAVY_WEAP_ONLY;
		base->takedamage = qtrue;

		VectorSet(base->maxs, 64.0f, 64.0f, 30.0f);
		VectorSet(base->mins, -64.0f, -64.0f, -30.0f);
		base->s.radius = 128 * scale;
	}
	else
	{
		base->mass = 1100; //what its bolt flies at (turret_fire), for leading a target
	}

	if (custom_scale > 0 || turbo)
	{
		//the scale is for what is drawn (s.) and for where the muzzle is
		VectorSet(base->s.modelScale, scale, scale, scale);
		VectorSet(base->modelScale, scale, scale, scale);
		VectorScale(base->mins, scale, base->mins);
		VectorScale(base->maxs, scale, base->maxs);
		gi.linkentity(base);
	}

	if (base->spawnflags & 1) // Start_Off
	{
		base->s.frame = 1; // black
	}
	else
	{
		base->s.frame = 0; // glow
	}
	base->s.eFlags |= EF_SHADER_ANIM;
	if (show_radar)
	{
		base->s.eFlags2 |= EF2_RADAROBJECT;
	}
}

//-----------------------------------------------------
void finish_spawning_turret(gentity_t* base)
{
	vec3_t fwd = {};

	if (base->spawnflags & 2)
	{
		base->s.angles[ROLL] += 180;
		base->s.origin[2] -= 22.0f;
	}

	G_SetAngles(base, base->s.angles);
	AngleVectors(base->currentAngles, fwd, nullptr, nullptr);

	G_SetOrigin(base, base->s.origin);

	base->noDamageTeam = TEAM_ENEMY;

	base->s.eType = ET_GENERAL;

	if (base->team && base->team[0])
	{
		base->noDamageTeam = static_cast<team_t>(GetIDForString(TeamTable, base->team));
		base->team = nullptr;
	}

	// Set up our explosion effect for the ExplodeDeath code....
	base->fxID = G_EffectIndex("turret/explode");
	G_EffectIndex("sparks/spark_exp_nosnd");

	base->e_UseFunc = useF_turret_base_use;
	base->e_PainFunc = painF_TurretPain;

	// don't start working right away
	base->e_ThinkFunc = thinkF_turret_base_think;
	base->nextthink = level.time + FRAMETIME * 5;

	// this is really the pitch angle.....
	base->speed = 0;

	G_SpawnFloat("shotspeed", "0", &base->mass);
	if (base->spawnflags & SPF_TURRETG2_TURBO)
	{
		if (!base->random)
		{
			//error worked into projectile direction
			base->random = 2.0f;
		}

		if (!base->mass)
		{
			//misnomer: speed of projectile
			base->mass = 4000;
		}

		if (!base->health)
		{
			base->health = 2000;
		}

		// search radius
		if (!base->radius)
		{
			base->radius = 32768;
		}

		// How quickly to fire
		if (!base->wait)
		{
			base->wait = 500; // + Q_flrand(0.0f, 1.0f) * 500;
		}

		if (!base->splashDamage)
		{
			base->splashDamage = 200;
		}

		if (!base->splashRadius)
		{
			base->splashRadius = 500;
		}

		// how much damage each shot does
		if (!base->damage)
		{
			base->damage = 10;
		}

		VectorSet(base->s.modelScale, 2.0f, 2.0f, 2.0f);
		VectorSet(base->maxs, 128.0f, 128.0f, 120.0f);
		VectorSet(base->mins, -128.0f, -128.0f, -120.0f);

		// Cull Radius.
		base->s.radius = 256;

		//start in "off" anim
		TurboLaser_SetBoneAnim(base, 4, 5);

		// Make sure it doesn't do sparks and such when saber contacts with it.
		base->flags = FL_DMG_BY_HEAVY_WEAP_ONLY;
		base->takedamage = qfalse;
		base->contents = CONTENTS_BODY | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP | CONTENTS_SHOTCLIP;

		base->noDamageTeam = TEAM_NEUTRAL;
		base->team = nullptr;
	}
	else
	{
		// this is a random time offset for the no-enemy-search-around-mode
		base->count = Q_flrand(0.0f, 1.0f) * 9000;

		if (!base->health)
		{
			base->health = 100;
		}

		// search radius
		if (!base->radius)
		{
			base->radius = 512;
		}

		// How quickly to fire
		if (!base->wait)
		{
			base->wait = 150 + Q_flrand(0.0f, 1.0f) * 55;
		}

		if (!base->splashDamage)
		{
			base->splashDamage = 10;
		}

		if (!base->splashRadius)
		{
			base->splashRadius = 25;
		}

		// how much damage each shot does
		if (!base->damage)
		{
			base->damage = 5;
		}

		if (base->spawnflags & 2)
		{
			//upside-down, invert mins and maxe
			VectorSet(base->maxs, 10.0f, 10.0f, 30.0f);
			VectorSet(base->mins, -10.0f, -10.0f, 0.0f);
		}
		else
		{
			VectorSet(base->maxs, 10.0f, 10.0f, 0.0f);
			VectorSet(base->mins, -10.0f, -10.0f, -30.0f);
		}

		base->takedamage = qtrue;
		base->contents = CONTENTS_BODY | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP | CONTENTS_SHOTCLIP;
	}

	// Precache special FX and moving sounds
	if (base->spawnflags & SPF_TURRETG2_TURBO)
	{
		G_EffectIndex("turret/turb_muzzle_flash");
		G_EffectIndex("turret/turb_shot");
		G_EffectIndex("turret/turb_impact");
		//FIXME: Turbo Laser Cannon sounds!
		G_SoundIndex("sound/vehicles/weapons/turbolaser/turn.wav");
		G_EffectIndex("explosions/fighter_explosion2");
		RegisterItem(FindItemForWeapon(WP_TIE_FIGHTER));
	}
	else
	{
		// Precache moving sounds
		G_SoundIndex("sound/chars/turret/startup.wav");
		G_SoundIndex("sound/chars/turret/shutdown.wav");
		G_SoundIndex("sound/chars/turret/ping.wav");
		G_SoundIndex("sound/chars/turret/move.wav");
	}

	base->max_health = base->health;
	base->e_DieFunc = dieF_turret_die;

	base->material = MAT_METAL;

	if (base->spawnflags & SPF_TURRETG2_TURBO)
	{
		RegisterItem(FindItemForWeapon(WP_TURRET));

		base->svFlags |= SVF_NO_TELEPORT | SVF_SELF_ANIMATING;
	}
	else
	{
		// Register this so that we can use it for the missile effect
		RegisterItem(FindItemForWeapon(WP_BLASTER));

		base->svFlags |= SVF_NO_TELEPORT | SVF_NONNPC_ENEMY | SVF_SELF_ANIMATING;
	}

	// But set us as a turret so that we can be identified as a turret
	base->s.weapon = WP_TURRET;

	gi.linkentity(base);
}

/*QUAKED misc_ns_turret (1 0 0) (-8 -8 -32) (8 8 29) START_OFF
NS turret that only hangs from the ceiling, will aim and shoot at enemies

  START_OFF - Starts off

  radius - How far away an enemy can be for it to pick it up (default 512)
  wait	- Time between shots (default 150 ms)
  dmg	- How much damage each shot does (default 5)
  health - How much damage it can take before exploding (default 100)

  splashDamage - How much damage the explosion does
  splashRadius - The radius of the explosion
  NOTE: If either of the above two are 0, it will not make an explosion

  targetname - Toggles it on/off
  target - What to use when destroyed

  team - team that is not targeted by and does not take damage from this turret
	"player",
	"enemy",	(default)
	"neutral"
*/
//-----------------------------------------------------
void SP_misc_ns_turret(gentity_t* base)
//-----------------------------------------------------
{
	base->s.modelindex = G_ModelIndex("models/map_objects/nar_shaddar/turret/turret.glm");
	base->s.modelindex2 = G_ModelIndex("models/map_objects/imp_mine/turret_damage.md3"); // FIXME!
	base->playerModel = gi.G2API_InitGhoul2Model(base->ghoul2, "models/map_objects/nar_shaddar/turret/turret.glm",
		base->s.modelindex, NULL_HANDLE, NULL_HANDLE, 0, 0);
	base->s.radius = 80.0f;

	gi.G2API_SetBoneAngles(&base->ghoul2[base->playerModel], "Bone_body", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Y,
		POSITIVE_Z, POSITIVE_X, nullptr, 0, 0);
	base->torsoBolt = gi.G2API_AddBolt(&base->ghoul2[base->playerModel], "*flash02");

	finish_spawning_turret(base);
}

//--------------------------
// PERSONAL ASSAULT SENTRY
//--------------------------

constexpr auto PAS_DAMAGE = 2;

//-----------------------------------------------------------------------------
void pas_use(gentity_t* self, gentity_t* other, gentity_t* activator)
//-----------------------------------------------------------------------------
{
	// Toggle on and off
	self->spawnflags = self->spawnflags ^ 1;

	if (self->spawnflags & 1)
	{
		self->nextthink = 0; // turn off and do nothing
		self->e_ThinkFunc = thinkF_NULL;
	}
	else
	{
		self->nextthink = level.time + 50;
		self->e_ThinkFunc = thinkF_pas_think;
	}
}

//----------------------------------------------------------------
static void pas_fire(gentity_t* ent)
//----------------------------------------------------------------
{
	vec3_t fwd = {}, org = {};
	mdxaBone_t boltMatrix = {};

	// Getting the flash bolt here
	gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel,
		ent->torsoBolt,
		&boltMatrix, ent->currentAngles, ent->s.origin, cg.time ? cg.time : level.time,
		nullptr, ent->s.modelScale);

	gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, org);
	gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Y, fwd);
	// the shot goes where the barrel points: its pitch (ent->random) and world yaw (ent->speed), which pas_think turns
	// onto the target. The muzzle tag's own axis lies ~23 degrees below the barrel on the JKO / JK2 sentry model
	// (measured: barrel pitch -5.8, shot pitch +17.5), so every shot went into the floor in front of it.
	{
		const vec3_t barrel_angles = { ent->random, ent->speed, 0.0f };
		AngleVectors(barrel_angles, fwd, nullptr, nullptr);
	}

	G_PlayEffect("turret/muzzle_flash", org, fwd);

	gentity_t* bolt = G_Spawn();

	bolt->classname = "turret_proj";
	bolt->nextthink = level.time + 10000;
	bolt->e_ThinkFunc = thinkF_G_FreeEntity;
	bolt->s.eType = ET_MISSILE;
	bolt->s.weapon = WP_TURRET;
	bolt->owner = ent;
	bolt->damage = PAS_DAMAGE;
	bolt->dflags = DAMAGE_NO_KNOCKBACK; // Don't push them around, or else we are constantly re-aiming
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_ENERGY;
	bolt->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;

	VectorSet(bolt->maxs, 1, 1, 1);
	VectorScale(bolt->maxs, -1, bolt->mins);

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorCopy(org, bolt->s.pos.trBase);
	VectorScale(fwd, 900, bolt->s.pos.trDelta);
	SnapVector(bolt->s.pos.trDelta); // save net bandwidth
	VectorCopy(org, bolt->currentOrigin);
}

//-----------------------------------------------------
static qboolean pas_find_enemies(gentity_t* self)
{
	qboolean found = qfalse;
	float best_dist = self->radius * self->radius;
	vec3_t org = {}, org2 = {};

	// FIX: move large array off stack → static buffer
	static gentity_t* entity_list[MAX_GENTITIES];

	if (self->aimDebounceTime > level.time)
	{
		if (self->painDebounceTime < level.time)
		{
			G_Sound(self, G_SoundIndex("sound/chars/turret/ping.wav"));
			self->painDebounceTime = level.time + 1000;
		}
	}

	mdxaBone_t boltMatrix = {};

	// Get the "eye" position
	gi.G2API_GetBoltMatrix(
		self->ghoul2,
		self->playerModel,
		self->torsoBolt,
		&boltMatrix,
		self->currentAngles,
		self->s.origin,
		cg.time ? cg.time : level.time,
		NULL,
		self->s.modelScale);

	gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, org2);

	const int count = G_RadiusList(org2, self->radius, self, qtrue, entity_list);

	for (int i = 0; i < count; i++)
	{
		gentity_t* target = entity_list[i];

		if (target->client == NULL)
		{
			continue;
		}
		if (target == self ||
			target->takedamage == qfalse ||
			target->health <= 0 ||
			(target->flags & FL_NOTARGET))
		{
			continue;
		}
		if (target->client->playerTeam == self->noDamageTeam)
		{
			continue;
		}
		if (!gi.inPVS(org2, target->currentOrigin))
		{
			continue;
		}

		if (target->client)
		{
			VectorCopy(target->client->renderInfo.eyePoint, org);
			org[2] -= 15.0f;
		}
		else
		{
			VectorCopy(target->currentOrigin, org);
		}

		trace_t tr;
		gi.trace(
			&tr,
			org2,
			NULL,
			NULL,
			org,
			self->s.number,
			MASK_SHOT,
			(EG2_Collision)0,
			0);

		if (!tr.allsolid &&
			!tr.startsolid &&
			(tr.fraction == 1.0f || tr.entityNum == target->s.number))
		{
			vec3_t enemy_dir = {};
			VectorSubtract(target->currentOrigin, self->currentOrigin, enemy_dir);
			const float enemy_dist = VectorLengthSquared(enemy_dir);

			if (target->s.number)
			{
				G_StartFlee(target, self, self->currentOrigin, AEL_DANGER, 3000, 5000);
			}

			if (enemy_dist < best_dist)
			{
				if (self->attackDebounceTime + 2000 < level.time)
				{
					G_Sound(self, G_SoundIndex("sound/chars/turret/startup.wav"));
					self->attackDebounceTime =
						level.time + 900 + Q_flrand(0.0f, 1.0f) * 200.0f;
				}

				G_SetEnemy(self, target);
				best_dist = enemy_dist;
				found = qtrue;
			}
		}
	}

	if (found == qtrue && VALIDSTRING(self->target2))
	{
		G_UseTargets2(self, self, self->target2);
	}

	return found;
}

//---------------------------------
static void pas_adjust_enemy(gentity_t* ent)
//---------------------------------
{
	qboolean keep = qtrue;

	if (ent->enemy->health <= 0)
	{
		keep = qfalse;
	}
	else // if ( Q_flrand(0.0f, 1.0f) > 0.5f )
	{
		// do a trace every now and then.
		mdxaBone_t boltMatrix = {};
		vec3_t org = {}, org2 = {};

		// Getting the "eye" here
		gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel,
			ent->torsoBolt,
			&boltMatrix, ent->currentAngles, ent->s.origin, cg.time ? cg.time : level.time,
			nullptr, ent->s.modelScale);

		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, org2);

		if (ent->enemy->client)
		{
			VectorCopy(ent->enemy->client->renderInfo.eyePoint, org);
			org[2] -= 15;
		}
		else
		{
			VectorCopy(ent->enemy->currentOrigin, org);
		}

		trace_t tr;
		gi.trace(&tr, org2, nullptr, nullptr, org, ent->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);

		if (tr.allsolid || tr.startsolid || tr.entityNum != ent->enemy->s.number)
		{
			// trace failed
			keep = qfalse;
		}
	}

	if (keep)
	{
		ent->bounceCount = level.time + 500 + Q_flrand(0.0f, 1.0f) * 150;
	}
	else if (ent->bounceCount < level.time) // don't ping pong on and off
	{
		ent->enemy = nullptr;
		// shut-down sound
		G_Sound(ent, G_SoundIndex("sound/chars/turret/shutdown.wav"));

		// make turret play ping sound for 5 seconds
		ent->aimDebounceTime = level.time + 5000;
	}
}

//---------------------------------
void sentry_explode(gentity_t* ent)
//---------------------------------
{
	ent->takedamage = qfalse;
	ent->health = 0;

	VectorSet(ent->s.angles, 0, 0, 1);

	G_PlayEffect("turret/explode", ent->s.pos.trBase, ent->s.angles);
	G_RadiusDamage(ent->s.pos.trBase, ent->activator, 30, 256, ent, MOD_UNKNOWN);

	G_FreeEntity(ent);
}

//---------------------------------
void pas_think(gentity_t* ent)
//---------------------------------
{
	if (!ent->damage)
	{
		// let us do our animation, then we are good to go in terms of pounding the crap out of enemies.
		ent->damage = 1;
		gi.G2API_SetBoneAnimIndex(&ent->ghoul2[ent->playerModel], ent->rootBone, 0, 11, BONE_ANIM_OVERRIDE_FREEZE, 0.8f,
			cg.time, -1, -1);
		ent->nextthink = level.time + 1200;
		return;
	}

	if (!ent->count)
	{
		// turrets that have no ammo may as well do nothing
		return;
	}

	ent->nextthink = level.time + FRAMETIME;

	if (ent->enemy)
	{
		// make sure that the enemy is still valid
		pas_adjust_enemy(ent);
	}

	if (!ent->enemy)
	{
		pas_find_enemies(ent);
	}

	qboolean moved = qfalse;
	float diff_yaw = 0.0f, diff_pitch = 0.0f;
	vec3_t front_angles = {}, back_angles = {};

	ent->speed = AngleNormalize360(ent->speed);
	ent->random = AngleNormalize360(ent->random);

	if (ent->enemy)
	{
		vec3_t desired_angles = {};
		vec3_t org = {};
		vec3_t enemy_dir = {};
		// ...then we'll calculate what new aim adjustments we should attempt to make this frame
		// Aim at enemy
		if (ent->enemy->client)
		{
			VectorCopy(ent->enemy->client->renderInfo.eyePoint, org);
			org[2] -= 40;
		}
		else
		{
			VectorCopy(ent->enemy->currentOrigin, org);
		}

		VectorSubtract(org, ent->currentOrigin, enemy_dir);
		vectoangles(enemy_dir, desired_angles);

		diff_yaw = AngleSubtract(ent->speed, desired_angles[YAW]);
		diff_pitch = AngleSubtract(ent->random, desired_angles[PITCH]);
	}
	else
	{
		// no enemy, so make us slowly sweep back and forth as if searching for a new one
		diff_yaw = sin(level.time * 0.0001f + ent->count) * 2.0f;
	}

	if (fabs(diff_yaw) > 0.25f)
	{
		moved = qtrue;

		if (fabs(diff_yaw) > 10.0f)
		{
			// cap max speed
			ent->speed += diff_yaw > 0.0f ? -10.0f : 10.0f;
		}
		else
		{
			// small enough
			ent->speed -= diff_yaw;
		}
	}

	if (fabs(diff_pitch) > 0.25f)
	{
		moved = qtrue;

		if (fabs(diff_pitch) > 4.0f)
		{
			// cap max speed
			ent->random += diff_pitch > 0.0f ? -4.0f : 4.0f;
		}
		else
		{
			// small enough
			ent->random -= diff_pitch;
		}
	}

	// the bone axes are messed up, so hence some dumbness here
	VectorSet(front_angles, -ent->random, 0.0f, 0.0f);
	VectorSet(back_angles, 0.0f, 0.0f, ent->speed - ent->s.angles[YAW]);

	gi.G2API_SetBoneAngles(&ent->ghoul2[ent->playerModel], "bone_barrel", front_angles,
		BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z, NEGATIVE_X, nullptr, 100, cg.time);
	gi.G2API_SetBoneAngles(&ent->ghoul2[ent->playerModel], "bone_gback", front_angles,
		BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z, NEGATIVE_X, nullptr, 100, cg.time);
	gi.G2API_SetBoneAngles(&ent->ghoul2[ent->playerModel], "bone_hinge", back_angles,
		BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z, POSITIVE_X, nullptr, 100, cg.time);

	if (moved)
	{
		//ent->s.loopSound = G_SoundIndex( "sound/chars/turret/move.wav" );
	}
	else
	{
		ent->s.loopSound = 0;
	}

	if (ent->enemy && ent->attackDebounceTime < level.time && Q_flrand(0.0f, 1.0f) > 0.4f)
	{
		ent->count--;

		if (ent->count)
		{
			pas_fire(ent);
			ent->attackDebounceTime = level.time + ent->delay;
			ent->fly_sound_debounce_time = level.time; //used as lastShotTime
		}
		else
		{
			ent->nextthink = 0;
			G_Sound(ent, G_SoundIndex("sound/chars/turret/shutdown.wav"));

			if (g_sentryexplode->integer == 1 ||
				g_sentryexplode->integer == 0 && ent->activator->s.number == 0 ||
				g_sentryexplode->integer == 2 && ent->activator->s.number != 0)
			{
				ent->e_ThinkFunc = thinkF_sentry_explode;
				ent->nextthink = 2000;
			}
		}
	}
}

/*QUAKED misc_sentry_turret (1 0 0) (-16 -16 0) (16 16 24) START_OFF RESERVED
personal assault sentry, like the ones you can carry in your inventory

  RESERVED - do no use this flag for anything, does nothing..etc.

  radius - How far away an enemy can be for it to pick it up (default 512)
  count - number of shots before thing deactivates. -1 = infinite, default 150
  health - How much damage it can take before exploding (default 50)

  splashDamage - How much damage the explosion does
  splashRadius - The radius of the explosion
  NOTE: If either of the above two are 0, it will not make an explosion

  target - What to use when destroyed
  target2 - What to use when it decides to fire at an enemy

  team - team that does not take damage from this item
	"player",
	"enemy",
	"neutral"

*/

//---------------------------------
void SP_PAS(gentity_t* base)
//---------------------------------
{
	base->classname = "PAS";
	G_SetOrigin(base, base->s.origin);
	G_SetAngles(base, base->s.angles);

	base->speed = base->s.angles[YAW];

	base->s.modelindex = G_ModelIndex("models/items/psgun.glm");
	base->playerModel = gi.G2API_InitGhoul2Model(base->ghoul2, "models/items/psgun.glm", base->s.modelindex,
		NULL_HANDLE, NULL_HANDLE, 0, 0);
	base->s.radius = 30.0f;
	VectorSet(base->s.modelScale, 1.0f, 1.0f, 1.0f);

	base->rootBone = gi.G2API_GetBoneIndex(&base->ghoul2[base->playerModel], "model_root", qtrue);
	gi.G2API_SetBoneAngles(&base->ghoul2[base->playerModel], "bone_hinge", vec3_origin, BONE_ANGLES_POSTMULT,
		POSITIVE_Y, POSITIVE_Z, POSITIVE_X, nullptr, 0, 0);
	gi.G2API_SetBoneAngles(&base->ghoul2[base->playerModel], "bone_gback", vec3_origin, BONE_ANGLES_POSTMULT,
		POSITIVE_Y, POSITIVE_Z, POSITIVE_X, nullptr, 0, 0);
	gi.G2API_SetBoneAngles(&base->ghoul2[base->playerModel], "bone_barrel", vec3_origin, BONE_ANGLES_POSTMULT,
		POSITIVE_Y, POSITIVE_Z, POSITIVE_X, nullptr, 0, 0);

	base->torsoBolt = gi.G2API_AddBolt(&base->ghoul2[base->playerModel], "*flash02");

	base->s.eType = ET_GENERAL;

	if (!base->radius)
	{
		base->radius = 512;
	}

	if (base->count == 0)
	{
		// give ammo
		base->count = 150;
	}

	base->e_UseFunc = useF_pas_use;

	base->damage = 0; // start animation flag

	base->delay = 400.f;

	base->contents = CONTENTS_SHOTCLIP | CONTENTS_CORPSE; //for certain traces
	VectorSet(base->mins, -8, -8, 0);
	VectorSet(base->maxs, 8, 8, 18);

	if (!(base->spawnflags & 1)) // START_OFF
	{
		base->nextthink = level.time + 1000; // we aren't starting off, so start working right away
		base->e_ThinkFunc = thinkF_pas_think;
	}

	// Set up our explosion effect for the ExplodeDeath code....
	base->fxID = G_EffectIndex("turret/explode");
	G_EffectIndex("sparks/spark_exp_nosnd");

	if (!base->health)
	{
		base->health = 50;
	}
	base->max_health = base->health;

	base->takedamage = qtrue;
	base->e_PainFunc = painF_TurretPain;
	base->e_DieFunc = dieF_turret_die;

	// hack this flag on so that when it calls the turret die code, it will orient the effect up
	// HACK
	//--------------------------------------
	base->spawnflags |= 2;

	// Use this for our missile effect
	RegisterItem(FindItemForWeapon(WP_TURRET));
	base->s.weapon = WP_TURRET;

	base->svFlags |= SVF_NONNPC_ENEMY;

	base->noDamageTeam = TEAM_NEUTRAL;
	if (base->team && base->team[0])
	{
		base->noDamageTeam = static_cast<team_t>(GetIDForString(TeamTable, base->team));
		base->team = nullptr;
	}

	gi.linkentity(base);
}

//------------------------------------------------------------------------
qboolean place_portable_assault_sentry(gentity_t* self, vec3_t origin, vec3_t angs)
//------------------------------------------------------------------------
{
	vec3_t fwd = {}, pos = {};
	vec3_t mins = {}, maxs = {};
	trace_t tr;

	VectorSet(maxs, 9, 9, 0);
	VectorScale(maxs, -1, mins);

	angs[PITCH] = 0;
	angs[ROLL] = 0;
	AngleVectors(angs, fwd, nullptr, nullptr);

	// and move a consistent distance away from us so we don't have the dumb thing spawning inside of us.
	VectorMA(origin, 80, fwd, pos);
	gi.trace(&tr, origin, nullptr, nullptr, pos, self->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);

	// find the ground
	tr.endpos[2] += 20;
	VectorCopy(tr.endpos, pos);
	pos[2] -= 64;

	gi.trace(&tr, tr.endpos, mins, maxs, pos, self->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);

	// check for a decent surface, meaning mostly flat...should probably also check surface parms so we don't set us down on lava or something.
	if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f && tr.plane.normal[2] > 0.9f && tr.entityNum >=
		ENTITYNUM_WORLD)
	{
		// Then spawn us if it seems cool.
		gentity_t* pas = G_Spawn();

		if (pas)
		{
			VectorCopy(tr.endpos, pas->s.origin);
			SP_PAS(pas);

			pas->contents |= CONTENTS_PLAYERCLIP; // player placed ones can block players but not npcs

			pas->e_UseFunc = useF_NULL; // placeable ones never need to be used

			// we don't hurt us or anyone who belongs to the same team as us.
			if (self->client)
			{
				pas->noDamageTeam = self->client->playerTeam;
			}

			G_Sound(self, G_SoundIndex("sound/player/use_sentry"));
			pas->activator = self;
			return qtrue;
		}
	}
	return qfalse;
}

//-------------
// ION CANNON
//-------------

//----------------------------------------
void ion_cannon_think(gentity_t* self)
//----------------------------------------
{
	if (self->spawnflags & 2)
	{
		if (self->count)
		{
			// still have bursts left, so keep going
			self->count--;
		}
		else
		{
			// done with burst, so wait delay amount, plus a random bit
			self->nextthink = level.time + (self->delay + Q_flrand(-1.0f, 1.0f) * self->random);
			self->count = Q_irand(0, 5); // 0-5 bursts

			// Not firing this time
			return;
		}
	}

	if (self->fxID)
	{
		vec3_t fwd = {}, org = {};
		mdxaBone_t boltMatrix = {};

		// Getting the flash bolt here
		gi.G2API_GetBoltMatrix(self->ghoul2, self->playerModel,
			self->torsoBolt,
			&boltMatrix, self->s.angles, self->s.origin, cg.time ? cg.time : level.time,
			nullptr, self->s.modelScale);

		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, org);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Y, fwd);

		G_PlayEffect(self->fxID, org, fwd);
	}

	if (self->target2)
	{
		// If we have a target2 fire it off in sync with our gun firing
		G_UseTargets2(self, self, self->target2);
	}

	gi.G2API_SetBoneAnimIndex(&self->ghoul2[self->playerModel], self->rootBone, 0, 8, BONE_ANIM_OVERRIDE_FREEZE, 0.6f,
		cg.time, -1, -1);
	self->nextthink = level.time + self->wait + Q_flrand(-1.0f, 1.0f) * self->random;
}

//----------------------------------------------------------------------------------------------
void ion_cannon_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod, int dflags,
	int hit_loc)
	//----------------------------------------------------------------------------------------------
{
	vec3_t org = {};

	// dead, so nuke the ghoul model and put in the damage md3 version
	if (self->playerModel >= 0)
	{
		gi.G2API_RemoveGhoul2Model(self->ghoul2, self->playerModel);
	}
	self->s.modelindex = self->s.modelindex2;
	self->s.modelindex2 = 0;

	// Turn off the thinking of the base & use it's targets
	self->e_ThinkFunc = thinkF_NULL;
	self->e_UseFunc = useF_NULL;

	if (self->target)
	{
		G_UseTargets(self, attacker);
	}

	// clear my data
	self->e_DieFunc = dieF_NULL;
	self->takedamage = qfalse;
	self->health = 0;

	self->takedamage = qfalse; //stop chain reaction runaway loops
	self->s.loopSound = 0;

	// not solid anymore
	self->contents = 0;

	VectorCopy(self->currentOrigin, self->s.pos.trBase);

	VectorCopy(self->currentOrigin, org);
	org[2] += 20;
	G_PlayEffect("env/ion_cannon_explosion", org);

	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		G_RadiusDamage(self->currentOrigin, attacker, self->splashDamage, self->splashRadius, attacker, MOD_UNKNOWN);
	}

	gi.linkentity(self);
}

//----------------------------------------------------------------------------
void ion_cannon_use(gentity_t* self, gentity_t* other, gentity_t* activator)
//----------------------------------------------------------------------------
{
	// toggle
	if (self->e_ThinkFunc == thinkF_NULL)
	{
		// start thinking now
		self->e_ThinkFunc = thinkF_ion_cannon_think;
		self->nextthink = level.time + FRAMETIME; // fires right on being used
	}
	else
	{
		self->e_ThinkFunc = thinkF_NULL;
	}
}

/*QUAKED misc_ion_cannon (1 0 0) (-280 -280 0) (280 280 640) START_OFF BURSTS SHIELDED
Huge ion cannon, like the ones at the rebel base on Hoth.

  START_OFF - Starts off
  BURSTS - adds more variation, shots come out in bursts
  SHIELDED - cannon is shielded, any kind of shot bounces off.

  wait	- How fast it shoots (default 1500 ms between shots, can't be less than 500 ms)
  random - milliseconds wait variation (default 400 ms...up to plus or minus .4 seconds)
  delay	- Number of milliseconds between bursts (default 6000 ms, can't be less than 1000 ms, only works when BURSTS checked)

  health - default 2000
  splashDamage - how much damage to do when it dies, must be greater than 0 to actually work
  splashRadius - damage radius, must be greater than 0 to actually work

  targetname - Toggles it on/off
  target - What to use when destroyed
  target2 - What to use when it fires a shot.
*/
//-----------------------------------------------------
void SP_misc_ion_cannon(gentity_t* base)
//-----------------------------------------------------
{
	G_SetAngles(base, base->s.angles);

	G_SetOrigin(base, base->s.origin);

	base->s.modelindex = G_ModelIndex("models/map_objects/imp_mine/ion_cannon.glm");
	base->playerModel = gi.G2API_InitGhoul2Model(base->ghoul2, "models/map_objects/imp_mine/ion_cannon.glm",
		base->s.modelindex, NULL_HANDLE, NULL_HANDLE, 0, 0);
	base->s.radius = 320.0f;
	VectorSet(base->s.modelScale, 2.0f, 2.0f, 2.0f);

	base->rootBone = gi.G2API_GetBoneIndex(&base->ghoul2[base->playerModel], "model_root", qtrue);
	base->torsoBolt = gi.G2API_AddBolt(&base->ghoul2[base->playerModel], "*flash02");

	// register damage model
	base->s.modelindex2 = G_ModelIndex("models/map_objects/imp_mine/ion_cannon_damage.md3");

	base->e_UseFunc = useF_ion_cannon_use;

	// How quickly to fire
	if (base->wait == 0.0f)
	{
		base->wait = 1500.0f;
	}
	else if (base->wait < 500.0f)
	{
		base->wait = 500.0f;
	}

	if (base->random == 0.0f)
	{
		base->random = 400.0f;
	}

	if (base->delay == 0)
	{
		base->delay = 6000;
	}
	else if (base->delay < 1000)
	{
		base->delay = 1000;
	}

	// we only take damage from a heavy weapon class missile
	base->flags |= FL_DMG_BY_HEAVY_WEAP_ONLY;

	if (base->spawnflags & 4) //shielded
	{
		base->flags |= FL_SHIELDED;
		//technically, this would only take damage from a lightsaber, but the other flag just above would cancel that out too.
	}

	G_SpawnInt("health", "2000", &base->health);
	base->e_DieFunc = dieF_ion_cannon_die;
	base->takedamage = qtrue;

	// Start Off?
	if (base->spawnflags & 1)
	{
		base->e_ThinkFunc = thinkF_NULL;
	}
	else
	{
		// start thinking now, otherwise, we'll wait until we are used
		base->e_ThinkFunc = thinkF_ion_cannon_think;
		base->nextthink = level.time + base->wait + Q_flrand(-1.0f, 1.0f) * base->random;
	}

	// Bursts?
	if (base->spawnflags & 2)
	{
		base->count = Q_irand(0, 5); // 0-5 bursts
	}

	// precache
	base->fxID = G_EffectIndex("env/ion_cannon");

	// Set up our explosion effect for the ExplodeDeath code....
	G_EffectIndex("env/ion_cannon_explosion");

	base->contents = CONTENTS_BODY;

	VectorSet(base->mins, -141.0f, -148.0f, 0.0f);
	VectorSet(base->maxs, 142.0f, 135.0f, 245.0f);

	gi.linkentity(base);
}

//-----------------------------------------------------
void spotlight_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->e_ThinkFunc == thinkF_NULL)
	{
		// start thinking now, otherwise, we'll wait until we are used
		self->e_ThinkFunc = thinkF_spotlight_think;
		self->nextthink = level.time + FRAMETIME;
	}
	else
	{
		self->e_ThinkFunc = thinkF_NULL;
		self->s.eFlags &= ~EF_ALT_FIRING;
	}
}

//-----------------------------------------------------
void spotlight_think(gentity_t* ent)
{
	vec3_t dir = {}, end = {};
	trace_t tr;

	// dumb hack flag so that we can draw an interpolated light cone cgame side.
	ent->s.eFlags |= EF_ALT_FIRING;

	VectorSubtract(ent->enemy->currentOrigin, ent->currentOrigin, dir);
	VectorNormalize(dir);
	vectoangles(dir, ent->s.apos.trBase);
	ent->s.apos.trType = TR_INTERPOLATE;

	VectorMA(ent->currentOrigin, 2048, dir, end); // just pick some max trace distance
	gi.trace(&tr, ent->currentOrigin, vec3_origin, vec3_origin, end, ent->s.number, CONTENTS_SOLID,
		static_cast<EG2_Collision>(0), 0);

	ent->radius = tr.fraction * 2048.0f;

	if (tr.fraction < 1)
	{
		if (DistanceSquared(tr.endpos, g_entities[0].currentOrigin) < 140 * 140)
		{
			// hit player--use target2
			G_UseTargets2(ent, &g_entities[0], ent->target2);

#ifndef FINAL_BUILD
			if (g_developer->integer == PRINT_DEVELOPER)
			{
				Com_Printf(S_COLOR_MAGENTA "Spotlight hit player at time: %d!!!\n", level.time);
			}
#endif
		}
	}

	ent->nextthink = level.time + 50;
}

//-----------------------------------------------------
void spotlight_link(gentity_t* ent)
{
	gentity_t* target = nullptr;

	target = G_Find(target, FOFS(targetname), ent->target);

	if (!target)
	{
		Com_Printf(S_COLOR_RED "ERROR: spotlight_link: bogus target %s\n", ent->target);
		G_FreeEntity(ent);
		return;
	}

	ent->enemy = target;

	// Start Off?
	if (ent->spawnflags & 1)
	{
		ent->e_ThinkFunc = thinkF_NULL;
		ent->s.eFlags &= ~EF_ALT_FIRING;
	}
	else
	{
		// start thinking now, otherwise, we'll wait until we are used
		ent->e_ThinkFunc = thinkF_spotlight_think;
		ent->nextthink = level.time + FRAMETIME;
	}
}

/*QUAKED misc_spotlight (1 0 0) (-10 -10 0) (10 10 10) START_OFF
model="models/map_objects/imp_mine/spotlight.md3"
Search spotlight that must be targeted at a func_train or other entity
Uses its target2 when it detects the player

  START_OFF - Starts off

  targetname - Toggles it on/off
  target - What to point at
  target2 - What to use when detects player
*/

//-----------------------------------------------------
void SP_misc_spotlight(gentity_t* base)
//-----------------------------------------------------
{
	if (!base->target)
	{
		Com_Printf(S_COLOR_RED "ERROR: misc_spotlight must have a target\n");
		G_FreeEntity(base);
		return;
	}

	G_SetAngles(base, base->s.angles);
	G_SetOrigin(base, base->s.origin);

	base->s.modelindex = G_ModelIndex("models/map_objects/imp_mine/spotlight.md3");

	G_SpawnInt("health", "300", &base->health);

	// Set up our lightcone effect, though we will have it draw cgame side so it looks better
	G_EffectIndex("env/light_cone");

	base->contents = CONTENTS_BODY;
	base->e_UseFunc = useF_spotlight_use;

	// the thing we need to target may not have spawned yet, so try back in a bit
	base->e_ThinkFunc = thinkF_spotlight_link;
	base->nextthink = level.time + 100;

	gi.linkentity(base);
#else
	G_SetAngles(base, base->s.angles);
	G_SetOrigin(base, base->s.origin);

	base->r.contents = CONTENTS_BODY;

	VectorSet(base->r.maxs, 32.0f, 32.0f, 128.0f);
	VectorSet(base->r.mins, -32.0f, -32.0f, 0.0f);

	base->use = turret_base_use;
	base->think = turret_base_think;
	// don't start working right away
	base->nextthink = level.time + FRAMETIME * 5;

	trap->LinkEntity((sharedEntity_t*)base);

	if (!turret_base_spawn_top(base))
	{
		G_FreeEntity(base);
	}
}

/*
-------------------------
misc_panel_turret: a gun a player aims and fires from a panel (ported from SP, g_turret.cpp, 2026-12-12)

t3_byss (the five guns against the TIE fighters), doom_detention, ns_starpad. Until now it was only a model here: no
use function, so its panel let nobody in. As SP the gun becomes the view entity of the player who uses the panel
(G_SetViewEntity, g_active.c): his mouse turns it within its limits, attack fires it, a move key, block or use gives
him his own view back. One player at a time: while one is in it, nobody else gets in.
His commands steer it as they come (G_PanelTurretPlayerCmd from g_active.c G_ViewEntityThink; SP's panel_turret_think
read the one player's command every 50 ms).
-------------------------
*/

// The click for the one player who goes into or out of the gun's view (as g_misc.c camera_sound: SP plays it on the
// player, whose ears are at the gun here meanwhile, so it is played to him alone and from nowhere)
static void panel_turret_sound(const gentity_t* player, const int soundIndex)
{
	vec3_t org;
	VectorCopy(player->r.currentOrigin, org);
	gentity_t* te = G_TempEntity(org, EV_GLOBAL_SOUND);

	te->s.eventParm = soundIndex;
	te->r.svFlags |= SVF_BROADCAST | SVF_SINGLECLIENT;
	te->r.singleClient = player->s.number;
#endif
}

/*QUAKED misc_panel_turret (0 0 1) (-8 -8 -12) (8 8 16) HEALTH
Creates a turret that, when the player uses a panel, takes control of this turret and adopts the turret view

  HEALTH - gun turret has health and displays a hud with its current health

"target" - thing to use when player enters the turret view
"target2" - thing to use when player leaves the turret view
"target3" - thing to use when it dies.

  radius - the max yaw range in degrees, (default 90) which means you can move 90 degrees on either side of the start angles.
  random - the max pitch range in degrees, (default 60) which means you can move 60 degrees above or below the start angles.
  delay - time between shots, in milliseconds (default 200).
  damage - amount of damage shots do, (default 50).
  speed - missile speed, (default 3000)

  heatlh - how much heatlh the thing has, (default 200) only works if HEALTH is checked, otherwise it can't be destroyed.
*/

static void panel_turret_shoot(gentity_t* self, vec3_t org, vec3_t dir)
{
#ifdef SP_GAME
	gentity_t* missile = CreateMissile(org, dir, self->speed, 10000, self);

	if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
		missile->classname = "turret_proj";
		missile->s.weapon = WP_BOWCASTER;
		VectorSet(missile->maxs, 7, 7, 7);
	}
	else
	{
		missile->classname = "b_proj";
		missile->s.weapon = WP_TIE_FIGHTER;
		VectorSet(missile->maxs, 9, 9, 9);
	}
#else
	gentity_t* missile = CreateMissile(org, dir, self->speed, 10000, self, qfalse);

	missile->classname = "b_proj";
	missile->s.weapon = WP_EMPLACED_GUN; // (SP: WP_TIE_FIGHTER's bolt, which MP does not have; SP's Outcast one)
	VectorSet(missile->r.maxs, 9, 9, 9);
#endif

	VectorScale(missile->SHR_maxs, -1, missile->SHR_mins);

	missile->bounceCount = 0;

	missile->damage = self->damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
#ifdef SP_GAME
	missile->methodOfDeath = MOD_ENERGY;
#else
	missile->methodOfDeath = MOD_TARGET_LASER; // (SP: MOD_ENERGY, as this file's turret)
#endif
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;

#ifdef SP_GAME
	G_SoundOnEnt(self, CHAN_AUTO, "sound/movers/objects/ladygun_fire");

	VectorMA(org, 32, dir, org);

	if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
		org[2] -= 5;
		G_PlayEffect("ships/imp_blastermuzzleflash", org, dir);
	}
	else
	{
		org[2] -= 4;
		G_PlayEffect("ships/imp_blastermuzzleflash", org, dir);
	}
}

//-----------------------------------------
void misc_panel_turret_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod, int dflags,
	int hit_loc)
{
	if (self->target3)
	{
		G_UseTargets2(self, player, self->target3);
	}

	// FIXME: might need some other kind of logic or functionality in here??
	G_UseTargets2(self, player, self->target2);
	G_ClearViewEntity(player);
	cg.overrides.active &= ~CG_OVERRIDE_FOV;
	cg.overrides.fov = 0;
}

//-----------------------------------------
void panel_turret_think(gentity_t* self)
{
	// Ensure that I am the viewEntity
	if (player && player->client && player->client->ps.viewEntity == self->s.number)
	{
		const usercmd_t* ucmd = &player->client->usercmd;
#else
	G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/movers/objects/ladygun_fire"));

	VectorMA(org, 32, dir, org);
	org[2] -= 4;
	G_PlayEffectID(G_EffectIndex("ships/imp_blastermuzzleflash"), org, dir);
}

// he gets his own view back
static void panel_turret_leave(gentity_t* self, gentity_t* player)
{
	G_UseTargets2(self, player, self->target2);
	G_ClearViewEntity(player);
	panel_turret_sound(player, self->soundPos2);
}

static void misc_panel_turret_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	// (SP: the player uses them. Here: the one in it, else the player who destroyed it, else the first)
	gentity_t* user = G_ViewEntityController(self);

	if (!user)
	{
		user = attacker && attacker->client && attacker->s.number < MAX_CLIENTS ? attacker : &g_entities[0];
	}
	if (self->target3)
	{
		G_UseTargets2(self, user, self->target3);
	}

	// FIXME: might need some other kind of logic or functionality in here??
	G_UseTargets2(self, user, self->target2);
	if (user->client && user->client->ps.viewEntity == self->s.number)
	{
		G_ClearViewEntity(user);
	}
}

// A player's command while he looks through this gun (g_active.c G_ViewEntityThink), as SP's panel_turret_think
void G_PanelTurretPlayerCmd(gentity_t* self, gentity_t* player, const usercmd_t* ucmd)
{
	gclient_t* client = player->client;
#endif

		// We are the viewEnt so update our new viewangles based on the sum of our start angles and the ucmd angles
		for (int i = 0; i < 3; i++)
		{
			// convert our base angle to a short, add with the usercmd.angle ( a short ), then switch use back to a real angle
			self->s.apos.trBase[i] = AngleNormalize180(
				SHORT2ANGLE(ucmd->angles[i] + ANGLE2SHORT(self->s.angles[i]) + self->pos3[i]));
		}

		// Only clamp if we have a PITCH clamp
		if (self->random != 0.0f)
			// Angle clamping -- PITCH
		{
			if (self->s.apos.trBase[PITCH] > self->random) // random is PITCH
			{
				self->pos3[PITCH] += ANGLE2SHORT(AngleNormalize180(self->random - self->s.apos.trBase[PITCH]));
				self->s.apos.trBase[PITCH] = self->random;
			}
			else if (self->s.apos.trBase[PITCH] < -self->random)
			{
				self->pos3[PITCH] -= ANGLE2SHORT(AngleNormalize180(self->random + self->s.apos.trBase[PITCH]));
				self->s.apos.trBase[PITCH] = -self->random;
			}
		}

		// Only clamp if we have a YAW clamp
		if (self->radius != 0.0f)
		{
			const float yaw_dif = AngleSubtract(self->s.apos.trBase[YAW], self->s.angles[YAW]);

			// Angle clamping -- YAW
			if (yaw_dif > self->radius) // radius is YAW
			{
				self->pos3[YAW] += ANGLE2SHORT(self->radius - yaw_dif);
				self->s.apos.trBase[YAW] = AngleNormalize180(self->s.angles[YAW] + self->radius);
			}
			else if (yaw_dif < -self->radius) // radius is YAW
			{
				self->pos3[YAW] -= ANGLE2SHORT(self->radius + yaw_dif);
				self->s.apos.trBase[YAW] = AngleNormalize180(self->s.angles[YAW] - self->radius);
			}
		}

		// Let cgame interpolation smooth out the angle changes
		self->s.apos.trType = TR_INTERPOLATE;
		self->s.pos.trType = TR_INTERPOLATE; // not really moving, but this fixes an interpolation error in cg_ents.

#ifdef SP_GAME
		// Check for backing out of turret
		if (self->useDebounceTime < level.time && (ucmd->buttons & BUTTON_BLOCK || ucmd->buttons & BUTTON_USE || ucmd->
			forwardmove || ucmd->rightmove || ucmd->upmove))
		{
			self->useDebounceTime = level.time + 200;

			G_UseTargets2(self, player, self->target2);
			G_ClearViewEntity(player);
			G_Sound(player, self->soundPos2);

			cg.overrides.active &= ~CG_OVERRIDE_FOV;
			cg.overrides.fov = 0;
			if (ucmd->upmove > 0)
			{
				//stop player from doing anything for a half second after
				player->aimDebounceTime = level.time + 500;
			}
		}
		else
		{
			// we only need to think when we are being used
			self->nextthink = level.time + 50;

			cg.overrides.active |= CG_OVERRIDE_FOV;
			cg.overrides.fov = 90;
#else
	VectorCopy(self->s.apos.trBase, self->r.currentAngles);

	// Check for backing out of turret (the use key only once he has let go of the one that brought him in)
	if (!(ucmd->buttons & BUTTON_USE))
	{
		client->viewEntityKeysHeld &= ~4;
	}
	if (self->useDebounceTime < level.time && (ucmd->buttons & BUTTON_BLOCK
		|| ucmd->buttons & BUTTON_USE && !(client->viewEntityKeysHeld & 4) || ucmd->forwardmove || ucmd->rightmove
		|| ucmd->upmove))
	{
		self->useDebounceTime = level.time + 200;
		panel_turret_leave(self, player);
		return;
#endif
		}

		if (ucmd->buttons & BUTTON_ATTACK || ucmd->buttons & BUTTON_ALT_ATTACK)
		{
			if (self->attackDebounceTime < level.time)
			{
				vec3_t dir = { 0 }, pt = { 0 };

				AngleVectors(self->s.apos.trBase, dir, NULL, NULL);

				VectorCopy(self->SHR_currentOrigin, pt);
				pt[2] -= 4;
				panel_turret_shoot(self, pt, dir);

				self->attackDebounceTime = level.time + self->delay;
			}
		}
	}

#ifdef SP_GAME
}

//-----------------------------------------
void panel_turret_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	// really only usable by the player
	if (!activator || !activator->client || activator->s.number)
	{
		return;
	}

	if (self->useDebounceTime > level.time)
	{
#else
static void panel_turret_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	// really only usable by a player (SP: the player. Here: each one, but one at a time)
	if (!activator || !activator->client || activator->s.number >= MAX_CLIENTS)
	{
		return;
	}

	if (self->useDebounceTime > level.time || G_ViewEntityController(self))
	{
#endif
		// can't use it again right away.
		return;
	}

	if (self->spawnflags & 1) // health...presumably the lady luck gun
	{
#ifdef SP_GAME
		G_Sound(self, G_SoundIndex("sound/movers/objects/ladygun_on"));
	}

	self->useDebounceTime = level.time + 200;

	// Compensating for the difference between the players view at the time of use and the start angles that the gun object has
	self->pos3[PITCH] = -activator->client->usercmd.angles[PITCH];
	self->pos3[YAW] = -activator->client->usercmd.angles[YAW];
#else
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/movers/objects/ladygun_on"));
	}

	self->useDebounceTime = level.time + 200;

	// Compensating for the difference between the players view at the time of use and the start angles that the gun object has
	self->pos3[PITCH] = -activator->client->pers.cmd.angles[PITCH];
	self->pos3[YAW] = -activator->client->pers.cmd.angles[YAW];
#endif
	self->pos3[ROLL] = 0;

	// set me as view entity
	G_UseTargets2(self, activator, self->target);
	G_SetViewEntity(activator, self);

#ifdef SP_GAME
	G_Sound(activator, self->soundPos1);

	self->e_ThinkFunc = thinkF_panel_turret_think;
	self->nextthink = level.time + 150;
#else
	// (the use key that brought him here is still down: it takes him out when he presses it again)
	activator->client->viewEntityKeysHeld |= 4;

	panel_turret_sound(activator, self->soundPos1);
#endif
}

//-----------------------------------------
void SP_misc_panel_turret(gentity_t* self)
{
	G_SpawnFloat("radius", "90", &self->radius); // yaw
	G_SpawnFloat("random", "60", &self->random); // pitch
	G_SpawnFloat("speed", "3000", &self->speed);
	G_SpawnInt("delay", "200", &self->delay);
	G_SpawnInt("damage", "50", &self->damage);

	VectorSet(self->pos3, 0.0f, 0.0f, 0.0f);

	if (self->spawnflags & 1) // heatlh
	{
		self->takedamage = qtrue;
		self->SHR_contents = CONTENTS_SHOTCLIP;
		G_SpawnInt("health", "200", &self->health);

#ifdef SP_GAME
		self->max_health = self->health;
		self->dflags |= DAMAGE_CUSTOM_HUD; // dumb, but we draw a custom hud
#else
		self->health = 800;
		// (SP draws its health in a hud of its own: here the client shows it under the crosshair, cg_draw.c)
		self->maxHealth = self->health;
		G_ScaleNetHealth(self);
#endif
		G_SoundIndex("sound/movers/objects/ladygun_on");
	}

#ifdef SP_GAME
	self->s.modelindex = G_ModelIndex("models/map_objects/imp_mine/ladyluck_gun.md3");
#else
	self->s.modelIndex = G_model_index("models/map_objects/imp_mine/ladyluck_gun.md3");
#endif

	self->soundPos1 = G_SoundIndex("sound/movers/camera_on.mp3");
	self->soundPos2 = G_SoundIndex("sound/movers/camera_off.mp3");

	G_SoundIndex("sound/movers/objects/ladygun_fire");

#ifdef SP_GAME
	if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
#endif
		G_EffectIndex("ships/imp_blastermuzzleflash");
#ifdef SP_GAME
	}
	else
	{
		G_EffectIndex("ships/imp_blastermuzzleflash");
	}
#endif

	G_SetOrigin(self, self->s.origin);
	G_SetAngles(self, self->s.angles);

	VectorSet(self->SHR_mins, -8, -8, -12);
	VectorSet(self->SHR_maxs, 8, 8, 0);
	self->SHR_contents = CONTENTS_SOLID;

	self->s.weapon = WP_TURRET;

#ifdef SP_GAME
	RegisterItem(FindItemForWeapon(WP_EMPLACED_GUN));
#else
	RegisterItem(BG_FindItemForWeapon(WP_EMPLACED_GUN));
#endif
	SHR_LinkEntity(self);

#ifdef SP_GAME
	self->e_UseFunc = useF_panel_turret_use;
	self->e_DieFunc = dieF_misc_panel_turret_die;
}

#undef name
#undef name2
#undef name3
#else
	self->use = panel_turret_use;
	self->die = misc_panel_turret_die;
}

//-----------------------------------------------------
qboolean turret_base_spawn_top(gentity_t* base)
{
	vec3_t org = { 0 };
	int t = 0;

	gentity_t* top = G_Spawn();
	if (!top)
	{
		return qfalse;
	}

	top->s.modelIndex = G_model_index("models/map_objects/hoth/turret_top_new.md3");
	top->s.model_index2 = G_model_index("models/map_objects/hoth/turret_top.md3");
	G_SetAngles(top, base->s.angles);
	VectorCopy(base->s.origin, org);
	org[2] += 128;
	G_SetOrigin(top, org);

	base->r.ownerNum = top->s.number;
	top->r.ownerNum = base->s.number;

	if (base->team && base->team[0] && //level.gametype == GT_SIEGE &&
		!base->teamnodmg)
	{
		base->teamnodmg = atoi(base->team);
	}
	base->team = NULL;
	top->teamnodmg = base->teamnodmg;
	top->alliedTeam = base->alliedTeam;

	base->s.eType = ET_GENERAL;

	// Set up our explosion effect for the ExplodeDeath code....
	G_EffectIndex("turret/explode");
	G_EffectIndex("sparks/spark_exp_nosnd");
	G_EffectIndex("turret/hoth_muzzle_flash");

	// this is really the pitch angle.....
	top->speed = 0;

	// this is a random time offset for the no-enemy-search-around-mode
	top->count = Q_flrand(0.0f, 1.0f) * 9000;

	if (!base->health)
	{
		base->health = 3000;
	}
	top->health = base->health;

	G_SpawnInt("showhealth", "0", &t);

	if (t)
	{
		//a non-0 maxhealth value will mean we want to show the health on the hud
		top->maxHealth = base->health; //acts as "maxhealth"
		G_ScaleNetHealth(top);

		base->maxHealth = base->health;
		G_ScaleNetHealth(base);
	}

	base->takedamage = qtrue;
	base->pain = TurretBasePain;
	base->die = bottom_die;

	//design specified shot speed
	G_SpawnFloat("shotspeed", "1100", &base->mass);
	top->mass = base->mass;

	//even if we don't want to show health, let's at least light the crosshair up properly over ourself
	if (!top->s.teamowner)
	{
		top->s.teamowner = top->alliedTeam;
	}

	base->alliedTeam = top->alliedTeam;
	base->s.teamowner = top->s.teamowner;

	base->s.shouldtarget = qtrue;
	top->s.shouldtarget = qtrue;

	//link them to each other
	base->targetEnt = top;
	top->targetEnt = base;

	//top->s.owner = MAX_CLIENTS; //not owned by any client

	// search radius
	if (!base->radius)
	{
		base->radius = 1024;
	}
	top->radius = base->radius;

	// How quickly to fire
	if (!base->wait)
	{
		base->wait = 300 + Q_flrand(0.0f, 1.0f) * 55;
	}
	top->wait = base->wait;

	if (!base->splashDamage)
	{
		base->splashDamage = 300;
	}
	top->splashDamage = base->splashDamage;

	if (!base->splashRadius)
	{
		base->splashRadius = 128;
	}
	top->splashRadius = base->splashRadius;

	// how much damage each shot does
	if (!base->damage)
	{
		base->damage = 100;
	}
	top->damage = base->damage;

	// how fast it turns
	if (!base->speed)
	{
		base->speed = 20;
	}
	top->speed = base->speed;

	VectorSet(top->r.maxs, 48.0f, 48.0f, 16.0f);
	VectorSet(top->r.mins, -48.0f, -48.0f, 0.0f);
	// Precache moving sounds
	G_SoundIndex("sound/vehicles/weapons/hoth_turret/turn.wav");
	top->genericValue13 = G_EffectIndex("turret/hoth_muzzle_flash");
	top->genericValue14 = G_EffectIndex("turret/hoth_shot");
	top->genericValue15 = G_EffectIndex("turret/hoth_impact");

	top->r.contents = CONTENTS_BODY;

	//base->max_health = base->health;
	top->takedamage = qtrue;
	top->pain = TurretPain;
	top->die = auto_turret_die;

	top->material = MAT_METAL;
	//base->r.svFlags |= SVF_NO_TELEPORT|SVF_NONNPC_ENEMY|SVF_SELF_ANIMATING;

	// Register this so that we can use it for the missile effect
	RegisterItem(BG_FindItemForWeapon(WP_EMPLACED_GUN));

	// But set us as a turret so that we can be identified as a turret
	top->s.weapon = WP_EMPLACED_GUN;

	trap->LinkEntity((sharedEntity_t*)top);
	return qtrue;
}
#endif

//--------------------------------------

void laser_arm_fire(gentity_t* ent)
{
	vec3_t start = { 0 }, end = { 0 }, fwd = { 0 };
	trace_t trace = SHR_ZERO;

	if (ent->attackDebounceTime < level.time && ent->alt_fire)
	{
		// If I'm firing the laser and it's time to quit....then quit!
		ent->alt_fire = qfalse;
	}

	ent->nextthink = level.time + FRAMETIME;

	// If a fool gets in the laser path, fry 'em
	AngleVectors(ent->SHR_currentAngles, fwd, NULL, NULL);

	VectorMA(ent->SHR_currentOrigin, 20, fwd, start);
	VectorMA(start, 4096, fwd, end);

	SHR_Trace(&trace, start, NULL, NULL, end, ENTITYNUM_NONE, MASK_SHOT); //ignore
	ent->fly_sound_debounce_time = level.time; //used as lastShotTime

	// Only deal damage when in alt-fire mode
	if (trace.fraction < 1.0 && ent->alt_fire)
	{
		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			gentity_t* hapless_victim = &g_entities[trace.entityNum];
			if (hapless_victim && hapless_victim->takedamage && ent->damage)
			{
				G_Damage(hapless_victim, ent, ent->nextTrain->activator, fwd, trace.endpos, ent->damage,
					DAMAGE_IGNORE_TEAM, MOD_UNKNOWN);
			}
		}
	}

	if (ent->alt_fire)
	{
		//		CG_FireLaser( start, trace.endpos, trace.plane.normal, ent->nextTrain->startRGBA, qfalse );
	}
	else
	{
		//		CG_AimLaser( start, trace.endpos, trace.plane.normal );
	}
}

void laser_arm_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	vec3_t new_angles = { 0 };

	self->activator = activator;
	switch (self->count)
	{
	case 0:
	default:
		//For 3 seconds
		self->lastEnemy->lastEnemy->alt_fire = qtrue; // Let 'er rip!
		self->lastEnemy->lastEnemy->attackDebounceTime = level.time + self->lastEnemy->lastEnemy->wait;
		SHR_Sound(self->lastEnemy->lastEnemy, G_SoundIndex("sound/chars/l_arm/fire.wav"));
		break;
	case 1:
		//Yaw left
		VectorCopy(self->lastEnemy->SHR_currentAngles, new_angles);
		new_angles[1] += self->speed;
		G_SetAngles(self->lastEnemy, new_angles);
		SHR_Sound(self->lastEnemy, G_SoundIndex("sound/chars/l_arm/move.wav"));
		break;
	case 2:
		//Yaw right
		//gi.Printf("RIGHT...\n");
		VectorCopy(self->lastEnemy->SHR_currentAngles, new_angles);
		new_angles[1] -= self->speed;
		G_SetAngles(self->lastEnemy, new_angles);
		SHR_Sound(self->lastEnemy, G_SoundIndex("sound/chars/l_arm/move.wav"));
		break;
	case 3:
		//pitch up
		VectorCopy(self->lastEnemy->lastEnemy->SHR_currentAngles, new_angles);
		new_angles[0] -= self->speed;
		if (new_angles[0] < -45)
		{
			new_angles[0] = -45;
		}
		G_SetAngles(self->lastEnemy->lastEnemy, new_angles);
		SHR_Sound(self->lastEnemy->lastEnemy, G_SoundIndex("sound/chars/l_arm/move.wav"));
		break;
	case 4:
		//pitch down
		VectorCopy(self->lastEnemy->lastEnemy->SHR_currentAngles, new_angles);
		new_angles[0] += self->speed;
		if (new_angles[0] > 90)
		{
			new_angles[0] = 90;
		}
		G_SetAngles(self->lastEnemy->lastEnemy, new_angles);
		SHR_Sound(self->lastEnemy->lastEnemy, G_SoundIndex("sound/chars/l_arm/move.wav"));
		break;
	}
}

/*QUAKED misc_laser_arm (1 0 0) (-8 -8 -8) (8 8 8)

What it does when used depends on it's "count" (can be set by a script)
	count:
		0 (default) - Fire in direction facing
		1 turn left
		2 turn right
		3 aim up
		4 aim down

  speed - How fast it turns (degrees per second, default 30)
  dmg	- How much damage the laser does 10 times a second (default 5 = 50 points per second)
  wait  - How long the beam lasts, in seconds (default is 3)

  targetname - to use it
  target - What thing for it to be pointing at to start with

*/
void laser_arm_start(gentity_t* base)
{
	vec3_t arm_angles = { 0 };
	vec3_t head_angles = { 0 };

	SHR_SET_THINK(base, NULL);
	//We're the base, spawn the arm and head
	gentity_t* arm = G_Spawn();
	gentity_t* head = G_Spawn();

	VectorCopy(base->s.angles, arm_angles);
	VectorCopy(base->s.angles, head_angles);
	if (base->target && base->target[0])
	{
		//Start out pointing at something
		const gentity_t* targ = G_Find(NULL, FOFS(targetname), base->target);
		if (!targ)
		{
			//couldn't find it!
			Com_Printf(S_COLOR_RED "ERROR : laser_arm can't find target %s!\n", base->target);
		}
		else
		{
			//point at it
			vec3_t dir = { 0 }, angles = { 0 };

			VectorSubtract(targ->SHR_currentOrigin, base->s.origin, dir);
			vectoangles(dir, angles);
			arm_angles[1] = angles[1];
			head_angles[0] = angles[0];
			head_angles[1] = angles[1];
		}
	}

	//Base
	//Base does the looking for enemies and pointing the arm and head
	G_SetAngles(base, base->s.angles);
	//base->s.origin[2] += 4;
	G_SetOrigin(base, base->s.origin);
	SHR_LinkEntity(base);
	//FIXME: need an actual model
	base->s.SHR_modelindex = SHR_ModelIndex("models/mapobjects/dn/laser_base.md3");
	base->s.eType = ET_GENERAL;
	//anglespeed - how fast it can track the player, entered in degrees per second, so we divide by FRAMETIME/1000
	if (!base->speed)
	{
		base->speed = 3.0f;
	}
	else
	{
		base->speed *= FRAMETIME / 1000.0f;
	}
	SHR_SET_USE(base, laser_arm_use);
	base->nextthink = level.time + FRAMETIME;

	//Arm
	//Does nothing, not solid, gets removed when head explodes
	G_SetOrigin(arm, base->s.origin);
	SHR_LinkEntity(arm);
	G_SetAngles(arm, arm_angles);
	//	bolt_head_to_arm( arm, head, LARM_FOFS, LARM_ROFS, LARM_UOFS );
	arm->s.SHR_modelindex = SHR_ModelIndex("models/mapobjects/dn/laser_arm.md3");

	//Head
	//Fires when enemy detected, animates, can be blown up
	//Need to normalize the headAngles pitch for the clamping later
	if (head_angles[0] < -180)
	{
		head_angles[0] += 360;
	}
	else if (head_angles[0] > 180)
	{
		head_angles[0] -= 360;
	}
	G_SetAngles(head, head_angles);
	head->s.SHR_modelindex = SHR_ModelIndex("models/mapobjects/dn/laser_head.md3");
	head->s.eType = ET_GENERAL;
	//	head->svFlags |= SVF_BROADCAST;// Broadcast to all clients
	VectorSet(head->SHR_mins, -8, -8, -8);
	VectorSet(head->SHR_maxs, 8, 8, 8);
	head->SHR_contents = CONTENTS_BODY;
	head->fullName = "Surgical Laser";
	SHR_LinkEntity(head);

	//dmg
	if (!base->damage)
	{
		head->damage = 5;
	}
	else
	{
		head->damage = base->damage;
	}
	base->damage = 0;
	//lifespan of beam
	if (!base->wait)
	{
		head->wait = 3000;
	}
	else
	{
		head->wait = base->wait * 1000;
	}
	base->wait = 0;

	//Precache firing and explode sounds
	G_SoundIndex("sound/weapons/explosions/cargoexplode.wav");
	G_SoundIndex("sound/chars/l_arm/fire.wav");
	G_SoundIndex("sound/chars/l_arm/move.wav");

	//Link them up
	base->lastEnemy = arm;
	arm->lastEnemy = head;
#ifdef SP_GAME
	head->owner = arm;
#endif
	arm->nextTrain = head->nextTrain = base;

	// The head should always think, since it will be either firing a damage laser or just a target laser
	SHR_SET_THINK(head, laser_arm_fire);
	head->nextthink = level.time + FRAMETIME;
	head->alt_fire = qfalse; // Don't do damage until told to
}

void SP_laser_arm(gentity_t* base)
{
	SHR_SET_THINK(base, laser_arm_start);
	base->nextthink = level.time + START_TIME_LINK_ENTS;
}
