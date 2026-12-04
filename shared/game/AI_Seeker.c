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

#include "game/g_npcshared.h"

#ifndef SP_GAME // file-level declarations of the MP versions below
extern qboolean in_camera;
#endif

extern void NPC_BSST_Patrol(void);
extern void Boba_FireDecide(void);
extern qboolean Boba_Flying(const gentity_t* self);
extern void Boba_FlyStop(gentity_t* self);
extern gentity_t* CreateMissile(vec3_t org, vec3_t dir, float vel, int life, gentity_t* owner,
	qboolean alt_fire);

void Seeker_Strafe(void);

#define VELOCITY_DECAY 0.7f

// A flying Boba / Mando with no enemy comes back down and lands (DH 2026-12-03). The stock code never needed this:
// OpenJK's Boba always had the player as his enemy, but without one he went on patrol with no gravity and kept whatever
// climb he had when he took off, flying straight up out of sight.
static void Seeker_JetLandNoEnemy(void)
{
	gclient_t* cl = NPCS.NPC->client;

	if (!Boba_Flying(NPCS.NPC))
	{
		return;
	}
	if (cl->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		Boba_FlyStop(NPCS.NPC);
		return;
	}
	cl->ps.velocity[2] = cl->ps.velocity[2] * VELOCITY_DECAY - 40.0f; // settles at about -130
	if (cl->ps.velocity[2] < -200.0f)
	{
		cl->ps.velocity[2] = -200.0f;
	}
}

#define MIN_MELEE_RANGE 320
#define	MIN_MELEE_RANGE_SQR	( MIN_MELEE_RANGE * MIN_MELEE_RANGE )

#define MIN_DISTANCE 80
#define MIN_DISTANCE_SQR	( MIN_DISTANCE * MIN_DISTANCE )

#define SEEKER_STRAFE_VEL 100
#define SEEKER_STRAFE_DIS 200
#define SEEKER_UPWARD_PUSH 32

#define SEEKER_FORWARD_BASE_SPEED 10
#define SEEKER_FORWARD_MULTIPLIER 2

#define SEEKER_SEEK_RADIUS 1024

//------------------------------------
void NPC_Seeker_Precache(void)
{
	G_SoundIndex("sound/chars/seeker/misc/fire.wav");
	G_SoundIndex("sound/chars/seeker/misc/hiss.wav");
	G_EffectIndex("env/small_explode");
}

//------------------------------------
void NPC_Seeker_Pain(SHR_PAIN_PARAMS)
{
	if (!(self->SHR_svFlags & SVF_CUSTOM_GRAVITY))
	{
		G_Damage(self, NULL, NULL, vec3_origin, vec3_origin, 999, 0, MOD_FALLING);
	}

	SaveNPCGlobals();
	SetNPCGlobals(self);
	Seeker_Strafe();
	RestoreNPCGlobals();
	NPC_Pain(SHR_PAIN_PASS);
}

//------------------------------------
// Maintain vertical position and horizontal damping for seeker-type NPCs
static void Seeker_MaintainHeight(void)
{
	float dif = 0.0f;

	// Update our angles regardless
	NPC_UpdateAngles(qtrue, qtrue);

	// If we have no client data, we cannot safely adjust ps.velocity
	if (NPCS.NPC->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "Seeker_MaintainHeight: NPC->client is NULL, skipping height/velocity maintenance\n");
		return;
	}

	// If we have an enemy, we should try to hover at or a little below enemy eye level
	if (NPCS.NPC->enemy)
	{
		if (TIMER_Done(NPCS.NPC, "heightChange"))
		{
			TIMER_Set(NPCS.NPC, "heightChange", Q_irand(1000, 3000));

			// Find the height difference
			dif = NPCS.NPC->enemy->SHR_currentOrigin[2] +
				Q_flrand(NPCS.NPC->enemy->SHR_maxs[2] / 2.0f, NPCS.NPC->enemy->SHR_maxs[2] + 8.0f) -
				NPCS.NPC->SHR_currentOrigin[2];

			float dif_factor = 1.0f;

			// Boost vertical response when flamethrower is ready for Boba/Mando
			if (NPCS.NPC->client &&
				(NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
					NPCS.NPC->client->NPC_class == CLASS_MANDO))
			{
				if (TIMER_Done(NPCS.NPC, "flameTime"))
				{
					dif_factor = 10.0f;
				}
			}

			// Cap to prevent dramatic height shifts
			if (fabs(dif) > (2.0f * dif_factor))
			{
				if (fabs(dif) > (24.0f * dif_factor))
				{
					dif = (dif < 0.0f) ? (-24.0f * dif_factor) : (24.0f * dif_factor);
				}

				NPCS.NPC->client->ps.velocity[2] =
					(NPCS.NPC->client->ps.velocity[2] + dif) * 0.5f;
			}

			// Extra vertical jitter for Boba/Mando jet movement
			if (NPCS.NPC->client &&
				(NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
					NPCS.NPC->client->NPC_class == CLASS_MANDO))
			{
				NPCS.NPC->client->ps.velocity[2] *= Q_flrand(0.85f, 3.0f);
			}
		}
	}
	else
	{
		const gentity_t* goal = NULL;

		// Choose current goal or last goal
		if (NPCS.NPCInfo->goalEntity)
		{
			goal = NPCS.NPCInfo->goalEntity;
		}
		else
		{
			goal = NPCS.NPCInfo->lastGoalEntity;
		}

		if (goal)
		{
			dif = goal->SHR_currentOrigin[2] - NPCS.NPC->SHR_currentOrigin[2];

			if (fabs(dif) > 24.0f)
			{
				NPCS.ucmd.upmove = (NPCS.ucmd.upmove < 0) ? -4 : 4;
			}
			else
			{
				if (NPCS.NPC->client->ps.velocity[2] != 0.0f)
				{
					NPCS.NPC->client->ps.velocity[2] *= VELOCITY_DECAY;

					if (fabs(NPCS.NPC->client->ps.velocity[2]) < 2.0f)
					{
						NPCS.NPC->client->ps.velocity[2] = 0.0f;
					}
				}
			}
		}
	}

	// Apply horizontal friction on X
	if (NPCS.NPC->client->ps.velocity[0] != 0.0f)
	{
		NPCS.NPC->client->ps.velocity[0] *= VELOCITY_DECAY;

		if (fabs(NPCS.NPC->client->ps.velocity[0]) < 1.0f)
		{
			NPCS.NPC->client->ps.velocity[0] = 0.0f;
		}
	}

	// Apply horizontal friction on Y
	if (NPCS.NPC->client->ps.velocity[1] != 0.0f)
	{
		NPCS.NPC->client->ps.velocity[1] *= VELOCITY_DECAY;

		if (fabs(NPCS.NPC->client->ps.velocity[1]) < 1.0f)
		{
			NPCS.NPC->client->ps.velocity[1] = 0.0f;
		}
	}
}

//------------------------------------
void Seeker_Strafe(void)
{
	int side = 0;
	vec3_t end = { 0 }, right = { 0 };
	trace_t tr = { qfalse };

	if (Q_flrand(0.0f, 1.0f) > 0.7f || !NPCS.NPC->enemy || !NPCS.NPC->enemy->client)
	{
		// Do a regular style strafe
		AngleVectors(NPCS.NPC->client->renderInfo.eyeAngles, NULL, right, NULL);

		// Pick a random strafe direction, then check to see if doing a strafe would be
		//	reasonably valid
		side = rand() & 1 ? -1 : 1;
		VectorMA(NPCS.NPC->SHR_currentOrigin, SEEKER_STRAFE_DIS * side, right, end);

		SHR_Trace(&tr, NPCS.NPC->SHR_currentOrigin, NULL, NULL, end, NPCS.NPC->s.number, MASK_SOLID);

		// Close enough
		if (tr.fraction > 0.9f)
		{
			float vel = SEEKER_STRAFE_VEL;
			float upPush = SEEKER_UPWARD_PUSH;
			if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO)
			{
				SHR_Sound(NPCS.NPC, G_SoundIndex("sound/chars/seeker/misc/hiss"));
			}
			else
			{
				vel *= 3.0f;
				upPush *= 4.0f;
			}
			VectorMA(NPCS.NPC->client->ps.velocity, vel * side, right, NPCS.NPC->client->ps.velocity);
			// Add a slight upward push
			NPCS.NPC->client->ps.velocity[2] += upPush;

			NPCS.NPCInfo->standTime = level.time + 1000 + Q_flrand(0.0f, 1.0f) * 500;
		}
	}
	else
	{
		vec3_t dir = { 0 };
		// Do a strafe to try and keep on the side of their enemy
		AngleVectors(NPCS.NPC->enemy->client->renderInfo.eyeAngles, dir, right, NULL);

		// Pick a random side
		side = rand() & 1 ? -1 : 1;
		float stDis = SEEKER_STRAFE_DIS;
		if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDO)
		{
			stDis *= 2.0f;
		}
		VectorMA(NPCS.NPC->enemy->SHR_currentOrigin, stDis * side, right, end);

		// then add a very small bit of random in front of/behind the player action
		VectorMA(end, Q_flrand(-1.0f, 1.0f) * 25, dir, end);

		SHR_Trace(&tr, NPCS.NPC->SHR_currentOrigin, NULL, NULL, end, NPCS.NPC->s.number, MASK_SOLID);

		// Close enough
		if (tr.fraction > 0.9f)
		{
			VectorSubtract(tr.endpos, NPCS.NPC->SHR_currentOrigin, dir);
			dir[2] *= 0.25; // do less upward change
			const float dis = VectorNormalize(dir);

			// Try to move the desired enemy side
			VectorMA(NPCS.NPC->client->ps.velocity, dis, dir, NPCS.NPC->client->ps.velocity);

			float upPush = SEEKER_UPWARD_PUSH;
			if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO)
			{
				SHR_Sound(NPCS.NPC, G_SoundIndex("sound/chars/seeker/misc/hiss"));
			}
			else
			{
				upPush *= 4.0f;
			}

			// Add a slight upward push
			NPCS.NPC->client->ps.velocity[2] += upPush;

			NPCS.NPCInfo->standTime = level.time + 2500 + Q_flrand(0.0f, 1.0f) * 500;
		}
	}
}

//------------------------------------
static void Seeker_Hunt(const qboolean visible, const qboolean advance)
{
	vec3_t forward = { 0 };

	NPC_FaceEnemy(qtrue);

	// If we're not supposed to stand still, pursue the player
	if (NPCS.NPCInfo->standTime < level.time)
	{
		// Only strafe when we can see the player
		if (visible)
		{
			Seeker_Strafe();
			return;
		}
	}

	// If we don't want to advance, stop here
	if (advance == qfalse)
	{
		return;
	}

	// Only try and navigate if the player is visible
	if (visible == qfalse)
	{
		// Move towards our goal
		NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
		NPCS.NPCInfo->goalRadius = 24;

		NPC_MoveToGoal(qtrue);
		return;
	}
	VectorSubtract(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, forward);
	/*distance = */
	VectorNormalize(forward);

	const float speed = SEEKER_FORWARD_BASE_SPEED + SEEKER_FORWARD_MULTIPLIER * SHR_SPSKILL;
	VectorMA(NPCS.NPC->client->ps.velocity, speed, forward, NPCS.NPC->client->ps.velocity);
}

//------------------------------------
static void Seeker_Fire(void)
{
	vec3_t dir = { 0 }, enemy_org = { 0 }, muzzle = { 0 };

	CalcEntitySpot(NPCS.NPC->enemy, SPOT_HEAD, enemy_org);
	VectorSubtract(enemy_org, NPCS.NPC->SHR_currentOrigin, dir);
	VectorNormalize(dir);

	// move a bit forward in the direction we shall shoot in so that the bolt doesn't poke out the other side of the seeker
	VectorMA(NPCS.NPC->SHR_currentOrigin, 15, dir, muzzle);

	gentity_t* missile = CreateMissile(muzzle, dir, 1000, 10000, NPCS.NPC, qfalse);

	SHR_PlayEffect("blaster/muzzle_flash", NPCS.NPC->SHR_currentOrigin, dir);

	missile->classname = "blaster";
	missile->s.weapon = WP_BLASTER;

	missile->damage = 5;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_SEEKER; //SHR_MOD_ENERGY
	missile->clipmask = MASK_SHOT;
}

//------------------------------------
static void Seeker_Ranged(const qboolean visible, const qboolean advance)
{
	if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO)
	{
		if (NPCS.NPC->count > 0)
		{
			if (TIMER_Done(NPCS.NPC, "attackDelay")) // Attack?
			{
				TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(250, 2500));
				Seeker_Fire();
				NPCS.NPC->count--;
			}
		}
		else
		{
			G_Damage(NPCS.NPC, NPCS.NPC, NPCS.NPC, NULL, NULL, 999, 0, MOD_UNKNOWN);
		}
	}

	if (NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)
	{
		Seeker_Hunt(visible, advance);
	}
}

//------------------------------------
static void Seeker_Attack(void)
{
	// Always keep a good height off the ground
	Seeker_MaintainHeight();

	// Rate our distance to the target, and our visibilty
	const float distance = DistanceHorizontalSquared(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->enemy->SHR_currentOrigin);
	const qboolean visible = SHR_ClearLOSEnt(NPCS.NPC->enemy);
	qboolean advance = (qboolean)(distance > MIN_DISTANCE_SQR);

	if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDO)
	{
		advance = (qboolean)(distance > 200.0f * 200.0f);
	}

	// If we cannot see our target, move to see it
	if (visible == qfalse)
	{
		if (NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)
		{
			Seeker_Hunt(visible, advance);
			return;
		}
	}

	Seeker_Ranged(visible, advance);
}

//------------------------------------
// Find the closest valid enemy for seeker-type NPCs
// Find the closest valid enemy for seeker-type NPCs
#ifdef SP_GAME
static void Seeker_FindEnemy(void)
{
	float best_dis = (SEEKER_SEEK_RADIUS * SEEKER_SEEK_RADIUS) + 1.0f;
	vec3_t mins = { 0 }, maxs = { 0 };

	// FIX: move large array off stack → static buffer
	static gentity_t* entity_list[MAX_GENTITIES];

	gentity_t* best = NULL;

	// Build search box
	VectorSet(maxs, SEEKER_SEEK_RADIUS, SEEKER_SEEK_RADIUS, SEEKER_SEEK_RADIUS);
	VectorScale(maxs, -1.0f, mins);

	// Query entities in box
	const int num_found = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	// If NPC->client is NULL, we cannot compare team or velocity safely
	if (NPCS.NPC->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "Seeker_FindEnemy: NPC->client is NULL, skipping enemy search\n");
		return;
	}

	for (int i = 0; i < num_found; i++)
	{
		gentity_t* ent = entity_list[i];

		// Skip invalid or self entities
		if (ent->s.number == NPCS.NPC->s.number ||
			ent->client == NULL ||
			ent->NPC == NULL ||
			ent->health <= 0 ||
			ent->inuse == qfalse)
		{
			continue;
		}

		// Skip same team or neutral
		if (ent->client->playerTeam == NPCS.NPC->client->playerTeam ||
			ent->client->playerTeam == TEAM_NEUTRAL)
		{
			continue;
		}

		// Must have line of sight
		if (!SHR_ClearLOSEnt(ent))
		{
			continue;
		}

		// Compute horizontal distance
		const float dis = DistanceHorizontalSquared(NPCS.NPC->SHR_currentOrigin, ent->SHR_currentOrigin);

		// Track closest
		if (dis <= best_dis)
		{
			best_dis = dis;
			best = ent;
		}
	}

	// Assign enemy if found
	if (best != NULL)
	{
		// Offset seekers around a circle so they don't occupy the same spot
		NPCS.NPC->random = Q_flrand(0.0f, 1.0f) * 6.3f; // roughly 2π

		NPCS.NPC->enemy = best;
	}
}
#else // MP keeps its own version of this function
static void Seeker_FindEnemy(void)
{
	// ----------------------------------------------------------------------
	// Safety: validate NPC
	// ----------------------------------------------------------------------
	if (NPCS.NPC == NULL)
	{
		Com_Printf("Seeker_FindEnemy ERROR: NPCS.NPC == NULL\n");
		return;
	}

	if (NPCS.NPC->client == NULL)
	{
		Com_Printf("Seeker_FindEnemy ERROR: NPCS.NPC->client == NULL\n");
		return;
	}

	float bestDis = SEEKER_SEEK_RADIUS * SEEKER_SEEK_RADIUS + 1.0f;
	float closestDist = SEEKER_SEEK_RADIUS * SEEKER_SEEK_RADIUS + 1.0f;

	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };

	// ----------------------------------------------------------------------
	// Move large array off the stack (fixes MSVC C6262)
	// ----------------------------------------------------------------------
	static int entity_list[MAX_GENTITIES];

	gentity_t* best = NULL;

	// ----------------------------------------------------------------------
	// If owner is using an unsheathed saber → seeker shuts down
	// ----------------------------------------------------------------------
	if (NPCS.NPC->activator != NULL &&
		NPCS.NPC->activator->client != NULL &&
		NPCS.NPC->activator->client->ps.weapon == WP_SABER &&
		NPCS.NPC->activator->client->ps.saberHolstered == qfalse)
	{
		NPCS.NPC->enemy = NULL;
		return;
	}

	// ----------------------------------------------------------------------
	// Build search box around seeker
	// ----------------------------------------------------------------------
	VectorSet(maxs, SEEKER_SEEK_RADIUS, SEEKER_SEEK_RADIUS, SEEKER_SEEK_RADIUS);
	VectorScale(maxs, -1.0f, mins);

	VectorAdd(maxs, NPCS.NPC->r.currentOrigin, maxs);
	VectorAdd(mins, NPCS.NPC->r.currentOrigin, mins);

	// ----------------------------------------------------------------------
	// Query entities in box
	// ----------------------------------------------------------------------
	const int num_found =
		trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	// ----------------------------------------------------------------------
	// Evaluate each entity
	// ----------------------------------------------------------------------
	for (int i = 0; i < num_found; i++)
	{
		const int entNum = entity_list[i];

		if (entNum < 0 || entNum >= MAX_GENTITIES)
		{
			continue;
		}

		gentity_t* ent = &g_entities[entNum];

		// Skip invalid targets
		if (ent->s.number == NPCS.NPC->s.number ||
			ent->client == NULL ||
			ent->health <= 0 ||
			ent->inuse == qfalse)
		{
			continue;
		}

		// Skip teammates
		if (NPCS.NPC->activator && OnSameTeam(NPCS.NPC->activator, ent) == qtrue)
		{
			continue;
		}

		// Skip owner
		if (NPCS.NPC->activator == ent)
		{
			continue;
		}

		// Skip vehicles
		if (ent->s.NPC_class == CLASS_VEHICLE)
		{
			continue;
		}

		// Skip same team or neutral
		if (ent->client->playerTeam == NPCS.NPC->client->playerTeam ||
			ent->client->playerTeam == NPCTEAM_NEUTRAL)
		{
			continue;
		}

		// Compute horizontal distance
		const float dis =
			DistanceHorizontalSquared(NPCS.NPC->r.currentOrigin,
				ent->r.currentOrigin);

		if (dis <= closestDist)
		{
			closestDist = dis;
		}

		// Must have LOS
		if (NPC_ClearLOS4(ent) == qfalse)
		{
			continue;
		}

		// Track closest visible enemy
		if (dis <= bestDis)
		{
			bestDis = dis;
			best = ent;
		}
	}

	// ----------------------------------------------------------------------
	// Assign enemy if found
	// ----------------------------------------------------------------------
	if (best != NULL)
	{
		if (NPCS.NPC->enemy == NULL)
		{
			NPCS.NPC->random = Q_flrand(0.0f, 1.0f) * 6.3f; // ~2π
			NPCS.NPC->enemy = best;
		}
	}

	// ----------------------------------------------------------------------
	// Fly sound debounce logic
	// ----------------------------------------------------------------------
	if (NPCS.NPC->radius > 0)
	{
		if (best != NULL && bestDis <= NPCS.NPC->radius)
		{
			NPCS.NPC->fly_sound_debounce_time =
				level.time +
				(int)floorf(2500.0f * (bestDis / NPCS.NPC->radius)) +
				500;
		}
		else
		{
			NPCS.NPC->fly_sound_debounce_time = -1;
		}
	}
	else if (NPCS.NPC->radius < 0)
	{
		if (closestDist <= -NPCS.NPC->radius)
		{
			NPCS.NPC->fly_sound_debounce_time =
				level.time +
				(int)floorf(2500.0f * (closestDist / -NPCS.NPC->radius)) +
				500;
		}
		else
		{
			NPCS.NPC->fly_sound_debounce_time = -1;
		}
	}
}
#endif

//------------------------------------
#ifdef SP_GAME
static void Seeker_FollowPlayer(void)
{
	Seeker_MaintainHeight();

	const float dis = DistanceHorizontalSquared(NPCS.NPC->SHR_currentOrigin, g_entities[0].SHR_currentOrigin);

	float min_dist_sqr = MIN_DISTANCE_SQR;

	if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDO)
	{
		if (TIMER_Done(NPCS.NPC, "flameTime"))
		{
			min_dist_sqr = 200 * 200;
		}
	}

	if (dis < min_dist_sqr)
	{
		vec3_t dir = { 0 };
		vec3_t pt{};
		// generally circle the player closely till we take an enemy..this is our target point
		if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDO)
		{
			pt[0] = g_entities[0].SHR_currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 250;
			pt[1] = g_entities[0].SHR_currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 250;
			if (NPCS.NPC->client->jetPackTime < level.time)
			{
				pt[2] = NPCS.NPC->SHR_currentOrigin[2] - 64;
			}
			else
			{
				pt[2] = g_entities[0].SHR_currentOrigin[2] + 200;
			}
		}
		else
		{
			pt[0] = g_entities[0].SHR_currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[1] = g_entities[0].SHR_currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[2] = g_entities[0].SHR_currentOrigin[2] + 40;
		}

		VectorSubtract(pt, NPCS.NPC->SHR_currentOrigin, dir);
		VectorMA(NPCS.NPC->client->ps.velocity, 0.8f, dir, NPCS.NPC->client->ps.velocity);
	}
	else
	{
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO)
		{
			if (TIMER_Done(NPCS.NPC, "seekerhiss"))
			{
				TIMER_Set(NPCS.NPC, "seekerhiss", 1000 + Q_flrand(0.0f, 1.0f) * 1000);
				SHR_Sound(NPCS.NPC, G_SoundIndex("sound/chars/seeker/misc/hiss"));
			}
		}

		// Hey come back!
		NPCS.NPCInfo->goalEntity = &g_entities[0];
		NPCS.NPCInfo->goalRadius = 32;
		NPC_MoveToGoal(qtrue);
		NPCS.NPC->owner = &g_entities[0];
	}

	if (NPCS.NPCInfo->enemyCheckDebounceTime < level.time)
	{
		// check twice a second to find a new enemy
		Seeker_FindEnemy();
		NPCS.NPCInfo->enemyCheckDebounceTime = level.time + 500;
	}

	NPC_UpdateAngles(qtrue, qtrue);
}
#else // MP keeps its own version of this function
static void Seeker_FollowPlayer(void)
{
	//hover around the closest player
#if 1
	float min_dist_sqr = MIN_DISTANCE_SQR;
	gentity_t* target = NULL;

	Seeker_MaintainHeight();

	if (NPCS.NPC->activator && NPCS.NPC->activator->client)
	{
		if (NPCS.NPC->activator->client->remote != NPCS.NPC || NPCS.NPC->activator->health <= 0)
		{
			//have us fall down and explode.
			NPCS.NPC->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
			return;
		}
		target = NPCS.NPCInfo->goalEntity;
		if (!target)
			target = NPCS.NPC->client->leader;
	}
	else
	{
		target = FindClosestPlayer(NPCS.NPC->r.currentOrigin, NPCS.NPC->client->playerTeam);
	}

	if (!target)
	{
		//in MP it's actually possible that there's no players on our team at the moment.
		return;
	}

	float dis = DistanceHorizontalSquared(NPCS.NPC->r.currentOrigin, target->r.currentOrigin);

	if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT)
	{
		if (TIMER_Done(NPCS.NPC, "flameTime"))
		{
			min_dist_sqr = 200 * 200;
		}
	}

	if (dis < min_dist_sqr)
	{
		vec3_t dir = { 0 };
		vec3_t pt = { 0 };
		// generally circle the player closely till we take an enemy..this is our target point
		if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT)
		{
			pt[0] = target->r.currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 250;
			pt[1] = target->r.currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 250;
			if (NPCS.NPC->client->jetPackTime < level.time)
			{
				pt[2] = target->r.currentOrigin[2] - 64;
			}
			else
			{
				pt[2] = target->r.currentOrigin[2] + 200;
			}
		}
		else
		{
			pt[0] = target->r.currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[1] = target->r.currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[2] = target->r.currentOrigin[2] + 40;
		}

		VectorSubtract(pt, NPCS.NPC->r.currentOrigin, dir);
		VectorMA(NPCS.NPC->client->ps.velocity, 0.8f, dir, NPCS.NPC->client->ps.velocity);
	}
	else
	{
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT)
		{
			if (TIMER_Done(NPCS.NPC, "seekerhiss"))
			{
				TIMER_Set(NPCS.NPC, "seekerhiss", 1000 + Q_flrand(0.0f, 1.0f) * 1000);
				G_Sound(NPCS.NPC, CHAN_AUTO, G_SoundIndex("sound/chars/seeker/misc/hiss"));
			}
		}

		// Hey come back!
		NPCS.NPCInfo->goalEntity = target;
		if (target == NPCS.NPC->enemy)
			NPCS.NPCInfo->goalRadius = 60;
		else
			NPCS.NPCInfo->goalRadius = 32;
		if (!NPC_MoveToGoal(qtrue))
		{
			//cant go there on our first try, abort.
			//this really isnt the best way... but if it cant reach the point, it will just sit there doing nothing.
			NPCS.NPCInfo->goalEntity = NPCS.NPC->client->leader;
			//stop chasing the enemy if we were told to, and return to the player
			NPCS.NPCInfo->scriptFlags &= ~SCF_CHASE_ENEMIES;
		}
	}

	//call this even if we do have an enemy, for enemy proximity detection
	if (NPCS.NPCInfo->enemyCheckDebounceTime < level.time)
	{
		// check twice a second to find a new enemy
		Seeker_FindEnemy();
		NPCS.NPCInfo->enemyCheckDebounceTime = level.time + 500;
	}

	//play our proximity beep
	if (NPCS.NPC->genericValue3 && NPCS.NPC->fly_sound_debounce_time > 0 && NPCS.NPC->fly_sound_debounce_time < level.
		time)
	{
		G_Sound(NPCS.NPC, CHAN_AUTO, NPCS.NPC->genericValue3);
		NPCS.NPC->fly_sound_debounce_time = -1;
	}

	NPC_UpdateAngles(qtrue, qtrue);

#else
	vec3_t	pt, dir;
	float	dis;
	float	minDistSqr = MIN_DISTANCE_SQR;
	gentity_t* closestPlayer = NULL;

	Seeker_MaintainHeight();

	closestPlayer = FindClosestPlayer(NPCS.NPC->r.currentOrigin, NPCS.NPC->client->playerTeam);

	if (!closestPlayer)
	{//in MP it's actually possible that there's no players on our team at the moment.
		return;
	}

	dis = DistanceHorizontalSquared(NPCS.NPC->r.currentOrigin, closestPlayer->r.currentOrigin);

	if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT)
	{
		if (TIMER_Done(NPCS.NPC, "flameTime"))
		{
			minDistSqr = 200 * 200;
		}
	}

	if (dis < minDistSqr)
	{
		// generally circle the player closely till we take an enemy..this is our target point
		if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT)
		{
			pt[0] = closestPlayer->r.currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 250;
			pt[1] = closestPlayer->r.currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 250;
			if (NPCS.NPC->client->jetPackTime < level.time)
			{
				pt[2] = closestPlayer->r.currentOrigin[2] - 64;
			}
			else
			{
				pt[2] = closestPlayer->r.currentOrigin[2] + 200;
			}
		}
		else
		{
			pt[0] = closestPlayer->r.currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[1] = closestPlayer->r.currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[2] = closestPlayer->r.currentOrigin[2] + 40;
		}

		VectorSubtract(pt, NPCS.NPC->r.currentOrigin, dir);
		VectorMA(NPCS.NPC->client->ps.velocity, 0.8f, dir, NPCS.NPC->client->ps.velocity);
	}
	else
	{
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT)
		{
			if (TIMER_Done(NPCS.NPC, "seekerhiss"))
			{
				TIMER_Set(NPCS.NPC, "seekerhiss", 1000 + random() * 1000);
				G_Sound(NPCS.NPC, CHAN_AUTO, G_SoundIndex("sound/chars/seeker/misc/hiss"));
			}
		}

		// Hey come back!
		NPCS.NPCInfo->goalEntity = closestPlayer;
		NPCS.NPCInfo->goalRadius = 32;
		NPCS.NPC_MoveToGoal(qtrue);
		NPCS.NPC->s.owner = closestPlayer->s.number;
	}

	if (NPCS.NPCInfo->enemyCheckDebounceTime < level.time)
	{
		// check twice a second to find a new enemy
		Seeker_FindEnemy();
		NPCS.NPCInfo->enemyCheckDebounceTime = level.time + 500;
	}

	NPC_UpdateAngles(qtrue, qtrue);
#endif
}
#endif

//------------------------------------
#ifdef SP_GAME
void NPC_BSSeeker_Default(void)
{
	if (in_camera)
	{
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO)
		{
			// cameras make me commit suicide....
			G_Damage(NPCS.NPC, NPCS.NPC, NPCS.NPC, NULL, NULL, 999, 0, MOD_UNKNOWN);
		}
	}

	if (NPCS.NPC->random == 0.0f)
	{
		// used to offset seekers around a circle so they don't occupy the same spot.  This is not a fool-proof method.
		NPCS.NPC->random = Q_flrand(0.0f, 1.0f) * 6.3f; // roughly 2pi
	}

	if (NPCS.NPC->enemy && NPCS.NPC->enemy->health && NPCS.NPC->enemy->inuse)
	{
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO
			&& (NPCS.NPC->enemy->s.number == 0 || NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->NPC_class == CLASS_SEEKER))
		{
			//hacked to never take the player as an enemy, even if the player shoots at it
			NPCS.NPC->enemy = NULL;
		}
		else
		{
			Seeker_Attack();
			if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDO)
			{
				Boba_FireDecide();
			}
			return;
		}
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDO)
	{
		Seeker_JetLandNoEnemy();
		NPC_BSST_Patrol();
		return;
	}

	// In all other cases, follow the player and look for enemies to take on
	Seeker_FollowPlayer();
}
#else // MP keeps its own version of this function
void NPC_BSSeeker_Default(void)
{
	if (in_camera)
	{
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO)
		{
			// cameras make me commit suicide....
			G_Damage(NPCS.NPC, NPCS.NPC, NPCS.NPC, NULL, NULL, 999, 0, MOD_UNKNOWN);
			return;
		}
	}

	if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO && NPCS.NPC->activator
		&& NPCS.NPC->activator->health <= 0) // a remote / seeker spawned by a map or the npc command has no owner
	{
		G_Damage(NPCS.NPC, NPCS.NPC, NPCS.NPC, NULL, NULL, NPCS.NPC->health, 0, MOD_UNKNOWN);
		return;
	}

	if (NPCS.NPC->random == 0.0f)
	{
		// used to offset seekers around a circle so they don't occupy the same spot.  This is not a fool-proof method.
		NPCS.NPC->random = Q_flrand(0.0f, 1.0f) * 6.3f; // roughly 2pi
	}

	if (NPCS.NPC->enemy && NPCS.NPC->enemy->health && NPCS.NPC->enemy->inuse)
	{
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO
			&& (NPCS.NPC->enemy == NPCS.NPC->activator || NPCS.NPC->enemy == NPCS.NPC->client->leader || !NPCS.NPC->
				enemy->inuse || NPCS.NPC->health <= 0 ||
				NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->NPC_class == CLASS_SEEKER))
		{
			//hacked to never take the player as an enemy, even if the player shoots at it
			NPCS.NPC->enemy = NULL;
		}
		else
		{
			Seeker_Attack();
			if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT)
			{
				Boba_FireDecide();
			}
			//still follow our target, be it a targeted enemy or our owner, but only if we aren't allowed to hunt down enemies.
			if (NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)
				return;
		}
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT)
	{
		//boba does a ST patrol if it doesn't have an enemy.
		Seeker_JetLandNoEnemy();
		NPC_BSST_Patrol();
		return;
	}

	// In all other cases, follow the player and look for enemies to take on
	Seeker_FollowPlayer();
}
#endif