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

#include "g_local.h"
#include "qcommon/q_shared.h"

void G_SetEnemy(gentity_t* self, gentity_t* enemy);
qboolean turret_base_spawn_top(gentity_t* base);
void ObjectDie(gentity_t* self, gentity_t* attacker);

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
		self->attackDebounceTime = level.time + 800 + Q_flrand(0.0f, 1.0f) * 500;
		self->painDebounceTime = self->attackDebounceTime;
	}
	if (!self->enemy)
	{
		//react to being hit
		G_SetEnemy(self, attacker);
	}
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

	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		g_radius_damage(self->r.currentOrigin,
			attacker,
			self->splashDamage,
			self->splashRadius,
			attacker,
			NULL,
			MOD_UNKNOWN);
	}

	self->s.weapon = 0; // crosshair code uses this to mark crosshair red

	if (self->s.model_index2)
	{
		// switch to damage model if we should
		self->s.modelIndex = self->s.model_index2;

		if (self->targetEnt && self->targetEnt->s.model_index2)
		{
			self->targetEnt->s.modelIndex = self->targetEnt->s.model_index2;
		}

		VectorCopy(self->r.currentAngles, self->s.apos.trBase);
		VectorClear(self->s.apos.trDelta);

		if (self->target)
		{
			G_UseTargets(self, attacker);
		}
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

//----------------------------------------------------------------
static void turret_fire(gentity_t* ent, vec3_t start, vec3_t dir)
//----------------------------------------------------------------
{
	vec3_t org = { 0 };

	if (trap->PointContents(start, ent->s.number) & MASK_SHOT)
	{
		return;
	}

	VectorMA(start, -START_DIS, dir, org); // dumb....
	G_PlayEffectID(ent->genericValue13, org, dir);

	gentity_t* bolt = G_Spawn();

	//use a custom shot effect
	bolt->s.otherentityNum2 = ent->genericValue14;
	//use a custom impact effect
	bolt->s.emplacedOwner = ent->genericValue15;

	bolt->classname = "turret_proj";
	bolt->nextthink = level.time + 10000;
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
	bolt->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
	//bolt->trigger_formation = qfalse;		// don't draw tail on first frame

	VectorSet(bolt->r.maxs, 1.5, 1.5, 1.5);
	VectorScale(bolt->r.maxs, -1, bolt->r.mins);
	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	VectorCopy(start, bolt->s.pos.trBase);
	VectorScale(dir, ent->mass, bolt->s.pos.trDelta);
	SnapVector(bolt->s.pos.trDelta); // save net bandwidth
	VectorCopy(start, bolt->r.currentOrigin);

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
	vec3_t desiredAngles = { 0 }, setAngle = { 0 };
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
	float turnSpeed = top->speed;

	if (self->painDebounceTime > level.time)
	{
		desiredAngles[YAW] = top->r.currentAngles[YAW] + flrand(-45, 45);
		desiredAngles[PITCH] = top->r.currentAngles[PITCH] + flrand(-10, 10);

		if (desiredAngles[PITCH] < -pitchCap)
		{
			desiredAngles[PITCH] = -pitchCap;
		}
		else if (desiredAngles[PITCH] > pitchCap)
		{
			desiredAngles[PITCH] = pitchCap;
		}

		diff_yaw = AngleSubtract(desiredAngles[YAW], top->r.currentAngles[YAW]);
		diff_pitch = AngleSubtract(desiredAngles[PITCH], top->r.currentAngles[PITCH]);
		turnSpeed = flrand(-5, 5);
	}
	else if (self->enemy)
	{
		vec3_t org2 = { 0 };
		vec3_t org = { 0 };
		vec3_t enemyDir = { 0 };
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

		VectorSubtract(org, org2, enemyDir);
		vectoangles(enemyDir, desiredAngles);
		desiredAngles[PITCH] = AngleNormalize180(desiredAngles[PITCH]);

		if (desiredAngles[PITCH] < -pitchCap)
		{
			desiredAngles[PITCH] = -pitchCap;
		}
		else if (desiredAngles[PITCH] > pitchCap)
		{
			desiredAngles[PITCH] = pitchCap;
		}

		diff_yaw = AngleSubtract(desiredAngles[YAW], top->r.currentAngles[YAW]);
		diff_pitch = AngleSubtract(desiredAngles[PITCH], top->r.currentAngles[PITCH]);
	}
	else
	{
		//FIXME: Pan back and forth in original facing
		// no enemy, so make us slowly sweep back and forth as if searching for a new one
		desiredAngles[YAW] = sin(level.time * 0.0001f + top->count);
		desiredAngles[YAW] *= 60.0f;
		desiredAngles[YAW] += self->s.angles[YAW];
		desiredAngles[YAW] = AngleNormalize180(desiredAngles[YAW]);
		diff_yaw = AngleSubtract(desiredAngles[YAW], top->r.currentAngles[YAW]);
		diff_pitch = AngleSubtract(0, top->r.currentAngles[PITCH]);
		turnSpeed = 1.0f;
	}

	if (diff_yaw)
	{
		// cap max speed....
		if (fabs(diff_yaw) > turnSpeed)
		{
			diff_yaw = diff_yaw >= 0 ? turnSpeed : -turnSpeed;
		}
	}
	if (diff_pitch)
	{
		if (fabs(diff_pitch) > turnSpeed)
		{
			// cap max speed
			diff_pitch = diff_pitch > 0.0f ? turnSpeed : -turnSpeed;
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

//-----------------------------------------------------
static qboolean turret_find_enemies(gentity_t* self)
{
	qboolean found = qfalse;
	float bestDist = self->radius * self->radius;
	vec3_t org = { 0 }, org2 = { 0 };

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static gentity_t* entity_list[MAX_GENTITIES];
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

	const int count = G_RadiusList(org2, self->radius, self, qtrue, entity_list);

	for (int i = 0; i < count; i++)
	{
		gentity_t* target = entity_list[i];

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

		if (!trap->InPVS(org2, target->r.currentOrigin))
		{
			continue;
		}

		VectorCopy(target->r.currentOrigin, org);
		org[2] += target->r.maxs[2] * 0.5f;

		trap->Trace(tr, org2, NULL, NULL, org, self->s.number, MASK_SHOT, qfalse, 0, 0);

		if (!tr->allsolid && !tr->startsolid &&
			(tr->fraction == 1.0f || tr->entityNum == target->s.number))
		{
			vec3_t enemyDir = { 0 };
			VectorSubtract(target->r.currentOrigin, top->r.currentOrigin, enemyDir);
			const float enemyDist = VectorLengthSquared(enemyDir);

			// Prefer closer targets OR AT-STs over non‑AT‑STs
			if (enemyDist < bestDist ||
				(!Q_stricmp("atst_vehicle", target->NPC_type) &&
					bestTarget &&
					Q_stricmp("atst_vehicle", bestTarget->NPC_type)))
			{
				if (self->attackDebounceTime < level.time)
				{
					self->attackDebounceTime = level.time + 1400;
				}

				bestTarget = target;
				bestDist = enemyDist;
				found = qtrue;
			}
		}
	}

	if (found)
	{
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
	qboolean turnOff = qtrue;

	if (self->spawnflags & 1)
	{
		// not turned on
		turret_turnoff(self);

		// No target
		self->flags |= FL_NOTARGET;
		self->nextthink = -1; //never think again
		return;
	}
	// I'm all hot and bothered
	self->flags &= ~FL_NOTARGET;
	//remember to keep thinking!
	self->nextthink = level.time + FRAMETIME;

	if (!self->enemy)
	{
		if (turret_find_enemies(self))
		{
			turnOff = qfalse;
		}
	}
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
	else
	{
		//FIXME: remain single-minded or look for a new enemy every now and then?
		if (self->enemy->health > 0)
		{
			vec3_t enemyDir = { 0 };
			// enemy is alive
			VectorSubtract(self->enemy->r.currentOrigin, self->r.currentOrigin, enemyDir);
			const float enemyDist = VectorLengthSquared(enemyDir);

			if (enemyDist < self->radius * self->radius)
			{
				// was in valid radius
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
					trap->Trace(&tr, org2, NULL, NULL, org, self->s.number, MASK_SHOT, qfalse, 0, 0);

					if (!tr.allsolid && !tr.startsolid && tr.entityNum == self->enemy->s.number)
					{
						turnOff = qfalse; // Can see our enemy
					}
				}
			}
		}

		turret_head_think(self);
	}

	if (turnOff)
	{
		if (self->bounceCount < level.time) // bounceCount is used to keep the thing from ping-ponging from on to off
		{
			turret_sleep(self);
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
//-----------------------------------------------------
void SP_misc_turret(gentity_t* base)
//-----------------------------------------------------
{
	char* s = NULL;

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

	G_SpawnString("icon", "", &s);
	if (s && s[0])
	{
		// We have an icon, so index it now.  We are reusing the genericenemyindex
		// variable rather than adding a new one to the entity state.
		base->s.genericenemyindex = G_IconIndex(s);
	}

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
}

static void panel_turret_shoot(gentity_t* self, vec3_t org, vec3_t dir)
{
	gentity_t* missile = CreateMissile(org, dir, self->speed, 10000, self, qfalse);

	missile->classname = "b_proj";
	missile->s.weapon = WP_EMPLACED_GUN; // (SP: WP_TIE_FIGHTER's bolt, which MP does not have; SP's Outcast one)
	VectorSet(missile->r.maxs, 9, 9, 9);
	VectorScale(missile->r.maxs, -1, missile->r.mins);

	missile->bounceCount = 0;

	missile->damage = self->damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_TARGET_LASER; // (SP: MOD_ENERGY, as this file's turret)
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;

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
	}

	if (ucmd->buttons & BUTTON_ATTACK || ucmd->buttons & BUTTON_ALT_ATTACK)
	{
		if (self->attackDebounceTime < level.time)
		{
			vec3_t dir = { 0 }, pt = { 0 };

			AngleVectors(self->s.apos.trBase, dir, NULL, NULL);

			VectorCopy(self->r.currentOrigin, pt);
			pt[2] -= 4;
			panel_turret_shoot(self, pt, dir);

			self->attackDebounceTime = level.time + self->delay;
		}
	}
}

static void panel_turret_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	// really only usable by a player (SP: the player. Here: each one, but one at a time)
	if (!activator || !activator->client || activator->s.number >= MAX_CLIENTS)
	{
		return;
	}

	if (self->useDebounceTime > level.time || G_ViewEntityController(self))
	{
		// can't use it again right away, nor while another player is in it
		return;
	}

	if (self->spawnflags & 1) // health...presumably the lady luck gun
	{
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/movers/objects/ladygun_on"));
	}

	self->useDebounceTime = level.time + 200;

	// Compensating for the difference between the players view at the time of use and the start angles that the gun object has
	self->pos3[PITCH] = -activator->client->pers.cmd.angles[PITCH];
	self->pos3[YAW] = -activator->client->pers.cmd.angles[YAW];
	self->pos3[ROLL] = 0;

	// set me as view entity
	G_UseTargets2(self, activator, self->target);
	G_SetViewEntity(activator, self);
	// (the use key that brought him here is still down: it takes him out when he presses it again)
	activator->client->viewEntityKeysHeld |= 4;

	panel_turret_sound(activator, self->soundPos1);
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
		self->r.contents = CONTENTS_SHOTCLIP;
		G_SpawnInt("health", "200", &self->health);

		self->health = 800;
		// (SP draws its health in a hud of its own: here the client shows it under the crosshair, cg_draw.c)
		self->maxHealth = self->health;
		G_ScaleNetHealth(self);
		G_SoundIndex("sound/movers/objects/ladygun_on");
	}

	self->s.modelIndex = G_model_index("models/map_objects/imp_mine/ladyluck_gun.md3");

	self->soundPos1 = G_SoundIndex("sound/movers/camera_on.mp3");
	self->soundPos2 = G_SoundIndex("sound/movers/camera_off.mp3");

	G_SoundIndex("sound/movers/objects/ladygun_fire");
	G_EffectIndex("ships/imp_blastermuzzleflash");

	G_SetOrigin(self, self->s.origin);
	G_SetAngles(self, self->s.angles);

	VectorSet(self->r.mins, -8, -8, -12);
	VectorSet(self->r.maxs, 8, 8, 0);
	self->r.contents = CONTENTS_SOLID;

	self->s.weapon = WP_TURRET;

	RegisterItem(BG_FindItemForWeapon(WP_EMPLACED_GUN));
	trap->LinkEntity((sharedEntity_t*)self);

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