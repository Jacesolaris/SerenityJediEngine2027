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

#ifndef SP_GAME
extern void G_GetBoltPosition(gentity_t* self, int boltIndex, vec3_t pos, int modelIndix);
#endif

extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);

#define MIN_ATTACK_DIST_SQ 128
#define MIN_MISS_DIST 100
#define MIN_MISS_DIST_SQ	(MIN_MISS_DIST*MIN_MISS_DIST)
#define MAX_MISS_DIST 500
#define MAX_MISS_DIST_SQ	(MAX_MISS_DIST*MAX_MISS_DIST)
#define MIN_SCORE -37500 //speed of (50*50) - dist of (200*200);

void SandCreature_Precache(void)
{
	G_EffectIndex("env/sand_dive");
	G_EffectIndex("env/sand_spray");
	G_EffectIndex("env/sand_move");
	G_EffectIndex("env/sand_move_breach");
	//G_EffectIndex( "env/sand_attack_breach" );
	for (int i = 1; i < 4; i++)
	{
		G_SoundIndex(va("sound/chars/sand_creature/voice%d.mp3", i));
	}
	G_SoundIndex("sound/chars/sand_creature/slither.wav");
}

void SandCreature_ClearTimers(void)
{
	TIMER_Set(NPCS.NPC, "speaking", -level.time);
	TIMER_Set(NPCS.NPC, "breaching", -level.time);
	TIMER_Set(NPCS.NPC, "breachDebounce", -level.time);
	TIMER_Set(NPCS.NPC, "pain", -level.time);
	TIMER_Set(NPCS.NPC, "attacking", -level.time);
	TIMER_Set(NPCS.NPC, "missDebounce", -level.time);
}

static void NPC_SandCreature_Die(gentity_t* self, gentity_t* inflictor, gentity_t* other, const vec3_t point, int damage, int mod, int hit_loc)
{
	//FIXME: somehow make him solid when he dies?
}

#ifdef SP_GAME
void NPC_SandCreature_Pain(gentity_t* self, gentity_t* inflictor, gentity_t* other, const vec3_t point, int damage,
	int mod, int hit_loc)
{
	if (TIMER_Done(self, "pain"))
	{
#else
void NPC_SandCreature_Pain(gentity_t* self, gentity_t* attacker, int damage)
{
	if (TIMER_Done(self, "pain"))
	{
		vec3_t shakePos = { 0 };
#endif
		//FIXME: effect and sound
		//FIXME: shootable during this anim?
		NPC_SetAnim(self, SETANIM_LEGS, Q_irand(BOTH_ATTACK1, BOTH_ATTACK2),
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
		G_AddEvent(self, EV_PAIN, Q_irand(0, 100));
#ifdef SP_GAME
		TIMER_Set(self, "pain", self->client->ps.SHR_legsAnimTimer + Q_irand(500, 2000));
		const float player_dist = Distance(player->SHR_currentOrigin, self->SHR_currentOrigin);
		if (player_dist < 256)
		{
			CGCam_Shake(1.0f * player_dist / 128.0f, self->client->ps.SHR_legsAnimTimer);
#else
		TIMER_Set(self, "pain", self->client->ps.legsTimer + Q_irand(500, 2000));
		//wahoo fix for el camera shake effect
		G_GetBoltPosition(self, self->client->renderInfo.headBolt, shakePos, 0);
		for (int counter = 0; counter < MAX_CLIENTS; counter++)
		{
			const gentity_t* radius_ent = &g_entities[counter];
			if (radius_ent && radius_ent->client)
			{
				const float playerDist = Distance(radius_ent->r.currentOrigin, self->r.currentOrigin);
				if (playerDist < 256)
					G_ScreenShake(shakePos, radius_ent, 2.0f, 1000, qfalse);
			}
#endif
		}
	}
	self->enemy = self->NPC->goalEntity = NULL;
}

static void SandCreature_MoveEffect(void)
{
#ifdef SP_GAME
	const vec3_t up = { 0, 0, 1 };
	const vec3_t org = { NPCS.NPC->SHR_currentOrigin[0], NPCS.NPC->SHR_currentOrigin[1], NPCS.NPC->SHR_absmin[2] + 2 };

	const float player_dist = Distance(player->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin);
	if (player_dist < 256)
	{
		CGCam_Shake(0.75f * player_dist / 256.0f, 250);
	}

	if (level.time - NPCS.NPC->client->ps.lastStationary > 2000)
	{
#else
	vec3_t up = { 0, 0, 1 };
	vec3_t shakePos = { 0 };
	vec3_t org = { 0 };
	org[0] = NPCS.NPC->r.currentOrigin[0];
	org[1] = NPCS.NPC->r.currentOrigin[1];
	org[2] = NPCS.NPC->r.absmin[2] + 2;

	G_GetBoltPosition(NPCS.NPC, NPCS.NPC->client->renderInfo.headBolt, shakePos, 0);
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* radius_ent = &g_entities[i];
		if (radius_ent && radius_ent->client)
		{
			const float player_dist = Distance(radius_ent->r.currentOrigin, NPCS.NPC->r.currentOrigin);
			if (player_dist < 256)
				G_ScreenShake(shakePos, radius_ent, 2.0f, 250, qfalse);
		}
	}

	if (level.time - NPCS.NPC->client->ps.legsTimer > 2000)
	{
#endif
		//first time moving for at least 2 seconds
		//clear speakingtime
		TIMER_Set(NPCS.NPC, "speaking", -level.time);
	}

	if (TIMER_Done(NPCS.NPC, "breaching")
		&& TIMER_Done(NPCS.NPC, "breachDebounce")
		&& TIMER_Done(NPCS.NPC, "pain")
		&& TIMER_Done(NPCS.NPC, "attacking")
		&& !Q_irand(0, 10))
	{
		//Breach!
		//FIXME: only do this while moving forward?
#ifdef SP_GAME
		trace_t trace = { qfalse };
		//make him solid here so he can be hit/gets blocked on stuff. Check clear first.
		SHR_Trace(&trace, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->SHR_mins, NPCS.NPC->SHR_maxs, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->s.number, MASK_NPCSOLID);
#else
		trace_t trace = { 0 };
		//make him solid here so he can be hit/gets blocked on stuff. Check clear first.
		trap->Trace(&trace, NPCS.NPC->r.currentOrigin, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, NPCS.NPC->r.currentOrigin,
			NPCS.NPC->s.number, MASK_NPCSOLID, qfalse, 0, 0);
#endif
		if (!trace.allsolid && !trace.startsolid)
		{
			NPCS.NPC->clipmask = MASK_NPCSOLID; //turn solid for a little bit
#ifdef SP_GAME
			NPCS.NPC->SHR_contents = CONTENTS_BODY;
#else
			NPCS.NPC->r.contents = CONTENTS_BODY;
#endif
			//NPC->takedamage = qtrue;//can be shot?

			//FIXME: Breach sound?
			//FIXME: Breach effect?
			NPC_SetAnim(NPCS.NPC, SETANIM_LEGS, BOTH_WALK2,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
#ifdef SP_GAME
			TIMER_Set(NPCS.NPC, "breaching", NPCS.NPC->client->ps.SHR_legsAnimTimer);
			TIMER_Set(NPCS.NPC, "breachDebounce", NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_irand(0, 10000));
#else
			TIMER_Set(NPCS.NPC, "breaching", NPCS.NPC->client->ps.legsTimer);
			TIMER_Set(NPCS.NPC, "breachDebounce", NPCS.NPC->client->ps.legsTimer + Q_irand(0, 10000));
#endif
		}
	}
	if (!TIMER_Done(NPCS.NPC, "breaching"))
	{
#ifdef SP_GAME
		//different effect when breaching
		//FIXME: make effect
		SHR_PlayEffect("env/sand_move_breach", org, up);
	}
	else
	{
		SHR_PlayEffect("env/sand_move", org, up);
#else
		//different effect when breaching
		G_PlayEffectID(G_EffectIndex("env/sand_move_breach"), org, up);
	}
	else
	{
		G_PlayEffectID(G_EffectIndex("env/sand_move"), org, up);
#endif
	}
	NPCS.NPC->s.loopSound = G_SoundIndex("sound/chars/sand_creature/slither.wav");
}

#ifdef SP_GAME
static qboolean SandCreature_CheckAhead(vec3_t end)
{
	trace_t trace = { qfalse };
	int clipmask = NPCS.NPC->clipmask | CONTENTS_BOTCLIP;

	//make sure our goal isn't underground (else the trace will fail)
	const vec3_t bottom = { end[0], end[1], end[2] + NPCS.NPC->SHR_mins[2] };
	SHR_Trace(&trace, end, vec3_origin, vec3_origin, bottom, NPCS.NPC->s.number, NPCS.NPC->clipmask);
	if (trace.fraction < 1.0f)
	{
		//in the ground, raise it up
		end[2] -= NPCS.NPC->SHR_mins[2] * (1.0f - trace.fraction) - 0.125f;
	}

	SHR_Trace(&trace, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->SHR_mins, NPCS.NPC->SHR_maxs, end, NPCS.NPC->s.number, clipmask);

	if (trace.startsolid && trace.SHR_contents & CONTENTS_BOTCLIP)
	{
		//started inside do not enter, so ignore them
		clipmask &= ~CONTENTS_BOTCLIP;
		SHR_Trace(&trace, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->SHR_mins, NPCS.NPC->SHR_maxs, end, NPCS.NPC->s.number, clipmask);
	}
	//Do a simple check
	if (trace.allsolid == qfalse && trace.startsolid == qfalse && trace.fraction == 1.0f)
		return qtrue;

	if (trace.plane.normal[2] >= MIN_WALK_NORMAL)
	{
		return qtrue;
	}

	//This is a work around
	const float radius = NPCS.NPC->SHR_maxs[0] > NPCS.NPC->SHR_maxs[1] ? NPCS.NPC->SHR_maxs[0] : NPCS.NPC->SHR_maxs[1];
	const float dist = Distance(NPCS.NPC->SHR_currentOrigin, end);
	const float t_frac = 1.0f - radius / dist;

	if (trace.fraction >= t_frac)
		return qtrue;

	return qfalse;
}
#else
static qboolean SandCreature_CheckAhead(vec3_t end)
{
	trace_t trace = { 0 };
	int clipmask = NPCS.NPC->clipmask | CONTENTS_BOTCLIP;

	//make sure our goal isn't underground (else the trace will fail)
	vec3_t bottom = { 0 };
	bottom[0] = end[0];
	bottom[1] = end[1];
	bottom[2] = end[2] + NPCS.NPC->r.mins[2];
	trap->Trace(&trace, end, vec3_origin, vec3_origin, bottom, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
	if (trace.fraction < 1.0f)
	{
		//in the ground, raise it up
		end[2] -= NPCS.NPC->r.mins[2] * (1.0f - trace.fraction) - 0.125f;
	}

	trap->Trace(&trace, NPCS.NPC->r.currentOrigin, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, end, NPCS.NPC->s.number,
		clipmask, qfalse, 0, 0);

	if (trace.startsolid && trace.contents & CONTENTS_BOTCLIP)
	{
		//started inside do not enter, so ignore them
		clipmask &= ~CONTENTS_BOTCLIP;
		trap->Trace(&trace, NPCS.NPC->r.currentOrigin, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, end, NPCS.NPC->s.number,
			clipmask, qfalse, 0, 0);
	}
	//Do a simple check
	if (trace.allsolid == qfalse && trace.startsolid == qfalse && trace.fraction == 1.0f)
		return qtrue;

	if (trace.plane.normal[2] >= .7f)
	{
		return qtrue;
	}

	//This is a work around
	const float radius = NPCS.NPC->r.maxs[0] > NPCS.NPC->r.maxs[1] ? NPCS.NPC->r.maxs[0] : NPCS.NPC->r.maxs[1];
	const float dist = Distance(NPCS.NPC->r.currentOrigin, end);
	const float t_frac = 1.0f - radius / dist;

	if (trace.fraction >= t_frac)
		return qtrue;

	return qfalse;
}
#endif

static qboolean SandCreature_Move(void)
{
	qboolean moved = qfalse;
	//FIXME should ignore doors..?
	vec3_t dest = { 0 };

#ifndef SP_GAME
	const int aiButtons = NPCS.ucmd.buttons;
#endif

	VectorCopy(NPCS.NPCInfo->goalEntity->SHR_currentOrigin, dest);
	//Sand Creatures look silly using waypoints when they can go straight to the goal
	if (SandCreature_CheckAhead(dest))
	{
		//use our temp move straight to goal check
		VectorSubtract(dest, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->client->ps.moveDir);
		NPCS.NPC->client->ps.speed = VectorNormalize(NPCS.NPC->client->ps.moveDir);
		if (NPCS.ucmd.buttons & BUTTON_WALKING && NPCS.NPC->client->ps.speed > NPCS.NPCInfo->stats.walkSpeed)
		{
			NPCS.NPC->client->ps.speed = NPCS.NPCInfo->stats.walkSpeed;
		}
		else
		{
			if (NPCS.NPC->client->ps.speed < NPCS.NPCInfo->stats.walkSpeed)
			{
				NPCS.NPC->client->ps.speed = NPCS.NPCInfo->stats.walkSpeed;
			}
			if (!(NPCS.ucmd.buttons & BUTTON_WALKING) && NPCS.NPC->client->ps.speed < NPCS.NPCInfo->stats.runSpeed)
			{
				NPCS.NPC->client->ps.speed = NPCS.NPCInfo->stats.runSpeed;
			}
			else if (NPCS.NPC->client->ps.speed > NPCS.NPCInfo->stats.runSpeed)
			{
				NPCS.NPC->client->ps.speed = NPCS.NPCInfo->stats.runSpeed;
			}
		}
		moved = qtrue;
	}
	else
	{
		moved = NPC_MoveToGoal(qtrue);

#ifndef SP_GAME
		if (moved)
		{
			// the direction of the route, as SP's route code leaves it (the turf check below reads it)
			AngleVectors(NPCS.NPCInfo->lastPathAngles, NPCS.NPC->client->ps.moveDir, NULL, NULL);
		}

	}

	if (moved && !VectorCompare(NPCS.NPC->client->ps.moveDir, vec3_origin))
	{
		// SP moves every NPC along its move direction at the speed its AI set (PM_WalkMove). MP moves an NPC by its move
		// keys - the direction alone counted for vehicles only - and ClientThink sets the speed: a run-up, a stop while
		// the figure is turned more than 45 degrees away from where it wants to look, a slow-down near the goal of the
		// last route, less when the keys point backwards. The straight way above sets the direction only, so the
		// creature stood still under the sand and travelled only while breaching, when the straight check fails on the
		// victim's body and the route code sets the keys; and then by fits and starts (the team, 2026-12-08). Now as
		// SP: PM_WalkMove moves it along the direction (bg_pmove.c), the forward key and a combat move give it its
		// walk or run speed at once, whichever way it faces.
		NPCS.ucmd.forwardmove = 127;
		NPCS.ucmd.rightmove = 0;
		NPCS.ucmd.buttons = aiButtons; // (the route code's key helper makes an NPC walk next to an enemy with a saber)
		NPCS.NPCInfo->combatMove = qtrue;
#endif

	}

	if (moved && NPCS.NPC->radius)
	{
		vec3_t new_pos = { 0 };
		const float cur_turf_range = DistanceHorizontal(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->s.origin);
		VectorMA(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->client->ps.speed / 100.0f, NPCS.NPC->client->ps.moveDir, new_pos);
		const float new_turf_range = DistanceHorizontal(new_pos, NPCS.NPC->s.origin);
		if (new_turf_range > NPCS.NPC->radius && new_turf_range > cur_turf_range)
		{
			//would leave our range
			//stop
			NPCS.NPC->client->ps.speed = 0.0f;
			VectorClear(NPCS.NPC->client->ps.moveDir);
			NPCS.ucmd.forwardmove = NPCS.ucmd.rightmove = 0;
			moved = qfalse;
		}
	}
	return moved;
	//often erroneously returns false ???  something wrong with NAV...?
}

static void SandCreature_Attack(const qboolean miss)
{
#ifndef SP_GAME
	vec3_t shakePos = { 0 };
#endif
	if (!NPCS.NPC->enemy->client)
	{
		NPC_SetAnim(NPCS.NPC, SETANIM_LEGS, BOTH_ATTACK1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
	}
	else
	{
		NPC_SetAnim(NPCS.NPC, SETANIM_LEGS, Q_irand(BOTH_ATTACK1, BOTH_ATTACK2),
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
	}
	//don't do anything else while in this anim
#ifdef SP_GAME
	TIMER_Set(NPCS.NPC, "attacking", NPCS.NPC->client->ps.SHR_legsAnimTimer);
	const float player_dist = Distance(player->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin);
	if (player_dist < 256)
	{
		//FIXME: tone this down
		CGCam_Shake(0.75f * player_dist / 128.0f, NPCS.NPC->client->ps.SHR_legsAnimTimer);
#else
	TIMER_Set(NPCS.NPC, "attacking", NPCS.NPC->client->ps.legsTimer);

	G_GetBoltPosition(NPCS.NPC, NPCS.NPC->client->renderInfo.headBolt, shakePos, 0);

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* radius_ent = &g_entities[i];
		if (radius_ent && radius_ent->client)
		{
			const float player_dist = Distance(radius_ent->r.currentOrigin, NPCS.NPC->r.currentOrigin);
			if (player_dist < 256)
				G_ScreenShake(shakePos, radius_ent, 1.0f, NPCS.NPC->client->ps.legsTimer, qfalse);
		}
#endif
	}

	if (miss)
	{
		//purposely missed him, chance of knocking him down
		//FIXME: if, during the attack anim, I do end up catching him close to my mouth, then snatch him anyway...
		if (NPCS.NPC->enemy && NPCS.NPC->enemy->client)
		{
			vec3_t dir2_enemy = { 0 };
#ifdef SP_GAME
			VectorSubtract(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, dir2_enemy);
			if (dir2_enemy[2] < 30)
			{
				dir2_enemy[2] = 30;
			}
			if (SHR_SPSKILL > 0)
			{
#else
			VectorSubtract(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, dir2_enemy);
			if (dir2_enemy[2] < 30)
			{
				dir2_enemy[2] = 30;
			}
			if (g_npcspskill.integer > 0)
			{
#endif
				const float enemy_dist = VectorNormalize(dir2_enemy);
				//FIXME: tone this down, smaller radius
				if (enemy_dist < 200 && NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					float throw_str = (200 - enemy_dist) * 0.4f + 20;
					if (throw_str > 45)
					{
						throw_str = 45;
					}
					G_Throw(NPCS.NPC->enemy, dir2_enemy, throw_str);
#ifdef SP_GAME
					if (SHR_SPSKILL > 1)
					{
#else
					if (g_npcspskill.integer > 1)
					{
#endif
						//knock them down, too
						if (NPCS.NPC->enemy->health > 0
							&& Q_flrand(50, 150) > enemy_dist)
						{
							//knock them down
							G_Knockdown(NPCS.NPC->enemy, NPCS.NPC, dir2_enemy, 300, qtrue);
							if (NPCS.NPC->enemy->s.number < MAX_CLIENTS)
							{
								//make the player look up at me
								vec3_t vAng = { 0 };
								vectoangles(dir2_enemy, vAng);
								VectorSet(vAng, AngleNormalize180(vAng[PITCH]) * -1,
									NPCS.NPC->enemy->client->ps.viewangles[YAW], 0);
								SetClientViewAngle(NPCS.NPC->enemy, vAng);
							}
						}
					}
				}
			}
		}
	}
	else
	{
		NPCS.NPC->enemy->activator = NPCS.NPC; // kind of dumb, but when we are locked to the Rancor, we are owned by it.
		// kind of dumb, but when we are locked to the Rancor, we are owned by it.
		NPCS.NPC->activator = NPCS.NPC->enemy; //remember him
		//this guy isn't going anywhere anymore
#ifdef SP_GAME
		NPCS.NPC->enemy->SHR_contents = 0;
#else
		NPCS.NPC->enemy->r.contents = 0;
#endif
		NPCS.NPC->enemy->clipmask = 0;

		if (NPCS.NPC->activator->client)
		{
#ifdef SP_GAME
			NPCS.NPC->activator->client->ps.SaberDeactivate();
			NPCS.NPC->activator->client->ps.eFlags |= EF_HELD_BY_SAND_CREATURE;
#else
			NPCS.NPC->client->ps.eFlags2 |= EF2_GENERIC_NPC_FLAG; //wahoo fix - to get it to stick in the mouth
			NPCS.NPC->activator->client->ps.eFlags2 |= EF2_HELD_BY_MONSTER; //EF_HELD_BY_SAND_CREATURE;//wahoo fix
			// whom the victim hangs on, as a rancor's or wampa's victim: without it nobody put him into the mouth
			// (G_HeldByMonster, CG_Player) - he stayed on the sand while the creature rose (the team, 2026-12-08)
			NPCS.NPC->activator->client->ps.hasLookTarget = qtrue;
			NPCS.NPC->activator->client->ps.lookTarget = NPCS.NPC->s.number;
			// as SP: his saber goes off (also while he holds block) and his zoom ends (SP's camera does that; here the
			// server owns the zoom)
			SHR_DeactivateSaber(NPCS.NPC->activator);
			NPCS.NPC->activator->client->ps.saberHolstered = 2;
			NPCS.NPC->activator->client->ps.zoomMode = 0;
#endif
			if (NPCS.NPC->activator->health > 0 && NPCS.NPC->activator->client)
			{
				G_AddEvent(NPCS.NPC->activator, Q_irand(EV_DEATH1, EV_DEATH3), 0);
				NPC_SetAnim(NPCS.NPC->activator, SETANIM_LEGS, BOTH_SWIM_IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPC_SetAnim(NPCS.NPC->activator, SETANIM_TORSO, BOTH_FALLDEATH1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				TossClientItems(NPCS.NPC);
				if (NPCS.NPC->activator->NPC)
				{
					//no more thinking for you
					NPCS.NPC->activator->NPC->nextBStateThink = Q3_INFINITE;
				}
			}
		}
		else
		{
#ifdef SP_GAME
			NPCS.NPC->activator->s.eFlags |= EF_HELD_BY_SAND_CREATURE;
#else
			NPCS.NPC->client->ps.eFlags2 |= EF2_GENERIC_NPC_FLAG; //wahoo fix - to get it to stick in the mouth
			NPCS.NPC->activator->s.eFlags2 |= EF2_HELD_BY_MONSTER; //EF_HELD_BY_SAND_CREATURE;//wahoo fix
#endif
		}
	}
}

static float SandCreature_EntScore(const gentity_t* ent)
{
	float move_speed = 0.0f;

	if (ent->client)
	{
		move_speed = VectorLengthSquared(ent->client->ps.velocity);
	}
	else
	{
		move_speed = VectorLengthSquared(ent->s.pos.trDelta);
	}
	const float dist = DistanceSquared(NPCS.NPC->SHR_currentOrigin, ent->SHR_currentOrigin);
	return move_speed - dist;
}

static void SandCreature_SeekEnt(gentity_t* best_ent, const float score)
{
	NPCS.NPCInfo->enemyLastSeenTime = level.time;
	VectorCopy(best_ent->SHR_currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
	NPC_SetMoveGoal(NPCS.NPC, NPCS.NPCInfo->enemyLastSeenLocation, 0, qfalse, -1, NULL);
	if (score > MIN_SCORE)
	{
		NPCS.NPC->enemy = best_ent;
	}
}

static void SandCreature_CheckMovingEnts(void)
{
#ifdef SP_GAME
	gentity_t* radius_ents[128] = { NULL };
#else
	gentity_t* radius_ents[128] = { 0 };
#endif
	const float radius = NPCS.NPCInfo->stats.earshot;
	int i = 0;
#ifdef SP_GAME
	vec3_t mins{}, maxs{};

	for (i = 0; i < 3; i++)
	{
		mins[i] = NPCS.NPC->SHR_currentOrigin[i] - radius;
		maxs[i] = NPCS.NPC->SHR_currentOrigin[i] + radius;
	}

	const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, 128);
	int best_ent = -1;
	float best_score = 0;

	for (i = 0; i < num_ents; i++)
	{
		if (!radius_ents[i])
			continue;
#else
	vec3_t mins = { 0 }, maxs = { 0 };
	int best_ent = -1;
	float best_score = 0;
	int iradius_ents[128] = { 0 };

	for (i = 0; i < 3; i++)
	{
		mins[i] = NPCS.NPC->r.currentOrigin[i] - radius;
		maxs[i] = NPCS.NPC->r.currentOrigin[i] + radius;
	}

	const int num_ents = trap->EntitiesInBox(mins, maxs, iradius_ents, 128);

	for (i = 0; i < num_ents; i++)
	{
		radius_ents[i] = &g_entities[iradius_ents[i]];
#endif
		if (!radius_ents[i]->inuse)
		{
			continue;
		}

		if (radius_ents[i] == NPCS.NPC)
		{
			//Skip the rancor ent
			continue;
		}

		if (radius_ents[i]->client == NULL)
		{
			//must be a client
			if (radius_ents[i]->s.eType != ET_MISSILE
				|| radius_ents[i]->s.weapon != WP_THERMAL)
			{
				//not a thermal detonator
				continue;
			}
		}
		else
		{
#ifdef SP_GAME
			if (radius_ents[i]->client->ps.eFlags & EF_HELD_BY_RANCOR)
			{
				//can't be one being held
				continue;
			}

			if (radius_ents[i]->client->ps.eFlags & EF_HELD_BY_WAMPA)
			{
				//can't be one being held
				continue;
			}

			if (radius_ents[i]->client->ps.eFlags & EF_HELD_BY_SAND_CREATURE)
			{
#else
			if (radius_ents[i]->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
			{
#endif
				//can't be one being held
				continue;
			}

			if (radius_ents[i]->s.eFlags & EF_NODRAW)
			{
				//not if invisible
				continue;
			}

			if (radius_ents[i]->client->ps.groundEntityNum != ENTITYNUM_WORLD)
			{
				//not on the ground
				continue;
			}

			if (radius_ents[i]->client->NPC_class == CLASS_SAND_CREATURE)
			{
				continue;
			}
		}

		if (radius_ents[i]->flags & FL_NOTARGET)
		{
			continue;
		}
		const float check_score = SandCreature_EntScore(radius_ents[i]);
		//FIXME: take mass into account too?  What else?
		if (check_score > best_score)
		{
			best_score = check_score;
			best_ent = i;
		}
	}
	if (best_ent != -1)
	{
		SandCreature_SeekEnt(radius_ents[best_ent], best_score);
	}
}

static void SandCreature_SeekAlert(const int alert_event)
{
	const alertEvent_t* alert = &level.alertEvents[alert_event];

	//FIXME: check for higher alert status or closer than last location?
	NPCS.NPCInfo->enemyLastSeenTime = level.time;
	VectorCopy(alert->position, NPCS.NPCInfo->enemyLastSeenLocation);
	NPC_SetMoveGoal(NPCS.NPC, NPCS.NPCInfo->enemyLastSeenLocation, 0, qfalse, -1, NULL);
}

static void SandCreature_CheckAlerts(void)
{
	if (!(NPCS.NPCInfo->scriptFlags & SCF_IGNORE_ALERTS))
	{
#ifdef SP_GAME
		const int alert_event = NPC_CheckAlertEvents(qfalse, qtrue, NPCS.NPCInfo->lastAlertID, qfalse, AEL_MINOR, qtrue);

		//There is an event to look at
		if (alert_event >= 0)
		{
			//if ( level.alertEvents[alert_event].ID != NPCInfo->lastAlertID )
			{
				SandCreature_SeekAlert(alert_event);
			}
		}
	}
}
#else
		const int alert_event = NPC_CheckAlertEvents(qfalse, qtrue, NPCS.NPCInfo->lastAlertID, qfalse, AEL_MINOR);

		//There is an event to look at
		if (alert_event >= 0)
		{
			SandCreature_SeekAlert(alert_event);
		}
	}
}
#endif

static float SandCreature_DistSqToGoal(const qboolean goal_is_enemy)
{
	float goalDistSq = 0.0f;
	if (!NPCS.NPCInfo->goalEntity || goal_is_enemy)
	{
		if (!NPCS.NPC->enemy)
		{
			return Q3_INFINITE;
		}
		NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
	}

	if (NPCS.NPCInfo->goalEntity->client)
	{
		goalDistSq = DistanceSquared(NPCS.NPC->SHR_currentOrigin, NPCS.NPCInfo->goalEntity->SHR_currentOrigin);
	}
	else
	{
		vec3_t g_org = { 0 };
		VectorCopy(NPCS.NPCInfo->goalEntity->SHR_currentOrigin, g_org);
		g_org[2] -= NPCS.NPC->SHR_mins[2] - NPCS.NPCInfo->goalEntity->SHR_mins[2];
		//moves the gOrg up/down to make it's origin seem at the proper height as if it had my mins
		goalDistSq = DistanceSquared(NPCS.NPC->SHR_currentOrigin, g_org);
	}
	return goalDistSq;
}

static void SandCreature_Chase(void)
{
#ifndef SP_GAME
	const float enemy_dist_sq = SandCreature_DistSqToGoal(qtrue);
#endif
	if (!NPCS.NPC->enemy->inuse)
	{
		//freed
		NPCS.NPC->enemy = NULL;
		return;
	}

#ifdef SP_GAME
	if (NPCS.NPC->SHR_svFlags & SVF_LOCKEDENEMY)
	{
#else
	if (NPCS.NPC->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY)
	{
#endif
		//always know where he is
		NPCS.NPCInfo->enemyLastSeenTime = level.time;
	}

#ifdef SP_GAME
	if (!(NPCS.NPC->SHR_svFlags & SVF_LOCKEDENEMY))
	{
#else
	if (!(NPCS.NPC->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY))
	{
#endif
		if (level.time - NPCS.NPCInfo->enemyLastSeenTime > 10000)
		{
			NPCS.NPC->enemy = NULL;
			return;
		}
	}

	if (NPCS.NPC->enemy->client)
	{
#ifdef SP_GAME
		if (NPCS.NPC->enemy->client->ps.eFlags & EF_HELD_BY_SAND_CREATURE
			|| NPCS.NPC->enemy->client->ps.eFlags & EF_HELD_BY_RANCOR
			|| NPCS.NPC->enemy->client->ps.eFlags & EF_HELD_BY_WAMPA)
		{
			//was picked up by another monster, forget about him
			NPCS.NPC->enemy = NULL;
			NPCS.NPC->SHR_svFlags &= ~SVF_LOCKEDENEMY;
			return;
		}
	}
	//chase the enemy
	if (NPCS.NPC->enemy->client
		&& NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_WORLD
		&& !(NPCS.NPC->SHR_svFlags & SVF_LOCKEDENEMY))
	{
#else
		if (NPCS.NPC->enemy->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
		{
			//was picked up by another monster, forget about him (SJE: eFlags2, as above)
			NPCS.NPC->enemy = NULL;
			NPCS.NPC->NPC->aiFlags2 &= ~NPCAI2_LOCKEDENEMY;
			return;
		}
	}
	//chase the enemy
	if (NPCS.NPC->enemy->client
		&& NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_WORLD
		&& !(NPCS.NPC->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY))
	{
#endif
		//off the ground!
		//FIXME: keep moving in the dir we were moving for a little bit...
	}
	else
	{
		const float enemy_score = SandCreature_EntScore(NPCS.NPC->enemy);
#ifdef SP_GAME
		if (enemy_score < MIN_SCORE
			&& !(NPCS.NPC->SHR_svFlags & SVF_LOCKEDENEMY))
		{
#else
		if (enemy_score < MIN_SCORE
			&& !(NPCS.NPC->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY))
		{
#endif
			//too slow or too far away
		}
		else
		{
			float move_speed = 0.0f;
			if (NPCS.NPC->enemy->client)
			{
				move_speed = VectorLengthSquared(NPCS.NPC->enemy->client->ps.velocity);
			}
			else
			{
				move_speed = VectorLengthSquared(NPCS.NPC->enemy->s.pos.trDelta);
			}
			if (move_speed)
			{
				//he's still moving, update my goalEntity's origin
				SandCreature_SeekEnt(NPCS.NPC->enemy, 0);
				NPCS.NPCInfo->enemyLastSeenTime = level.time;
			}
		}
	}

#ifdef SP_GAME
	if (level.time - NPCS.NPCInfo->enemyLastSeenTime > 5000
		&& !(NPCS.NPC->SHR_svFlags & SVF_LOCKEDENEMY))
	{
#else
	if (level.time - NPCS.NPCInfo->enemyLastSeenTime > 5000
		&& !(NPCS.NPC->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY))
	{
#endif
		//enemy hasn't moved in about 5 seconds, see if there's anything else of interest
		SandCreature_CheckAlerts();
		SandCreature_CheckMovingEnts();
	}

#ifdef SP_GAME
	const float enemy_dist_sq = SandCreature_DistSqToGoal(qtrue);
#endif

	//FIXME: keeps chasing goalEntity even when it's already reached it...?
	if (enemy_dist_sq >= MIN_ATTACK_DIST_SQ //NPCInfo->goalEntity &&
		&& level.time - NPCS.NPCInfo->enemyLastSeenTime <= 3000)
	{
		//sensed enemy (or something) less than 3 seconds ago
		NPCS.ucmd.buttons &= ~BUTTON_WALKING;
		if (SandCreature_Move())
		{
			SandCreature_MoveEffect();
		}
	}
#ifdef SP_GAME
	else if (level.time - NPCS.NPCInfo->enemyLastSeenTime <= 5000
		&& !(NPCS.NPC->SHR_svFlags & SVF_LOCKEDENEMY))
	{
		//NOTE: this leaves a 2-second dead zone in which they'll just sit there unless their enemy moves
		//If there is an event we might be interested in if we weren't still interested in our enemy
		if (NPC_CheckAlertEvents(qfalse, qtrue, NPCS.NPCInfo->lastAlertID, qfalse, AEL_MINOR, qtrue) >= 0)
		{
#else
	else if (level.time - NPCS.NPCInfo->enemyLastSeenTime <= 5000
		&& !(NPCS.NPC->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY))
	{
		//NOTE: this leaves a 2-second dead zone in which they'll just sit there unless their enemy moves
		if (NPC_CheckAlertEvents(qfalse, qtrue, NPCS.NPCInfo->lastAlertID, qfalse, AEL_MINOR) >= 0)
		{
#endif
			//just stir
			SandCreature_MoveEffect();
		}
	}

	if (enemy_dist_sq < MIN_ATTACK_DIST_SQ)
	{
		if (NPCS.NPC->enemy->client)
		{
			NPCS.NPC->client->ps.viewangles[YAW] = NPCS.NPC->enemy->client->ps.viewangles[YAW];
		}
		if (TIMER_Done(NPCS.NPC, "breaching"))
		{
			//okay to attack
			SandCreature_Attack(qfalse);
		}
	}
#ifdef SP_GAME
	else if (enemy_dist_sq < MAX_MISS_DIST_SQ
		&& enemy_dist_sq > MIN_MISS_DIST_SQ
		&& NPCS.NPC->enemy->client
		&& TIMER_Done(NPCS.NPC, "breaching")
		&& TIMER_Done(NPCS.NPC, "missDebounce")
		&& !VectorCompare(NPCS.NPC->pos1, NPCS.NPC->SHR_currentOrigin) //so we don't come up again in the same spot
		&& !Q_irand(0, 10))
	{
		if (!(NPCS.NPC->SHR_svFlags & SVF_LOCKEDENEMY))
		{
			//miss them
			SandCreature_Attack(qtrue);
			VectorCopy(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->pos1);
#else
	else if (enemy_dist_sq < MAX_MISS_DIST_SQ
		&& enemy_dist_sq > MIN_MISS_DIST_SQ
		&& NPCS.NPC->enemy->client
		&& TIMER_Done(NPCS.NPC, "breaching")
		&& TIMER_Done(NPCS.NPC, "missDebounce")
		&& !VectorCompare(NPCS.NPC->pos1, NPCS.NPC->r.currentOrigin) //so we don't come up again in the same spot
		&& !Q_irand(0, 10))
	{
		if (!(NPCS.NPC->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY))
		{
			//miss them
			SandCreature_Attack(qtrue);
			VectorCopy(NPCS.NPC->r.currentOrigin, NPCS.NPC->pos1);
#endif
			TIMER_Set(NPCS.NPC, "missDebounce", Q_irand(3000, 10000));
		}
	}
}

static void SandCreature_Hunt(void)
{
	SandCreature_CheckAlerts();
	SandCreature_CheckMovingEnts();
	//If we have somewhere to go, then do that
	//FIXME: keeps chasing goalEntity even when it's already reached it...?
	if (NPCS.NPCInfo->goalEntity
		&& SandCreature_DistSqToGoal(qfalse) >= MIN_ATTACK_DIST_SQ)
	{
		NPCS.ucmd.buttons |= BUTTON_WALKING;
		if (SandCreature_Move())
		{
			SandCreature_MoveEffect();
		}
	}
	else
	{
		NPC_ReachedGoal();
	}
}

static void SandCreature_Sleep(void)
{
	SandCreature_CheckAlerts();
	SandCreature_CheckMovingEnts();
	//FIXME: keeps chasing goalEntity even when it's already reached it!
	if (NPCS.NPCInfo->goalEntity
		&& SandCreature_DistSqToGoal(qfalse) >= MIN_ATTACK_DIST_SQ)
	{
		NPCS.ucmd.buttons |= BUTTON_WALKING;
		if (SandCreature_Move())
		{
			SandCreature_MoveEffect();
		}
	}
	else
	{
		NPC_ReachedGoal();
	}
}

#ifdef SP_GAME
static void SandCreature_PushEnts(void)
{
	gentity_t* radius_ents[128] = { NULL };
	const float radius = 70;
	vec3_t mins{}, maxs{};

	for (int i = 0; i < 3; i++)
	{
		mins[i] = NPCS.NPC->SHR_currentOrigin[i] - radius;
		maxs[i] = NPCS.NPC->SHR_currentOrigin[i] + radius;
	}

	const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, 128);
#else
static void SandCreature_PushEnts()
{
	gentity_t* radius_ents[128] = { 0 };
	const float radius = 70;
	vec3_t mins = { 0 }, maxs = { 0 };
	int iradius_ents[128] = { 0 };

	for (int i = 0; i < 3; i++)
	{
		mins[i] = NPCS.NPC->r.currentOrigin[i] - radius;
		maxs[i] = NPCS.NPC->r.currentOrigin[i] + radius;
	}

	const int num_ents = trap->EntitiesInBox(mins, maxs, iradius_ents, 128);
#endif
	for (int ent_index = 0; ent_index < num_ents; ent_index++)
	{
#ifdef SP_GAME
		if (!radius_ents[ent_index])
			continue;
		vec3_t smack_dir = { 0 };
#else
		vec3_t smack_dir = { 0 };
		radius_ents[ent_index] = &g_entities[iradius_ents[ent_index]];
#endif
		// Only Clients
		//--------------
		if (!radius_ents[ent_index] || !radius_ents[ent_index]->client || radius_ents[ent_index] == NPCS.NPC)
		{
			continue;
		}

		// Do The Vector Distance Test
		//-----------------------------
#ifdef SP_GAME
		VectorSubtract(radius_ents[ent_index]->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, smack_dir);
#else
		VectorSubtract(radius_ents[ent_index]->r.currentOrigin, NPCS.NPC->r.currentOrigin, smack_dir);
#endif
		const float smack_dist = VectorNormalize(smack_dir);
		if (smack_dist < radius)
		{
			G_Throw(radius_ents[ent_index], smack_dir, 90);
		}
	}
}

void NPC_BSSandCreature_Default(void)
{
	qboolean visible = qfalse;

	//clear it every frame, will be set if we actually move this frame...
	NPCS.NPC->s.loopSound = 0;

	if (NPCS.NPC->health > 0 && TIMER_Done(NPCS.NPC, "breaching"))
	{
		//go back to non-solid mode
		if (NPCS.NPC->SHR_contents)
		{
			NPCS.NPC->SHR_contents = 0;
		}
		if (NPCS.NPC->clipmask == MASK_NPCSOLID)
		{
			NPCS.NPC->clipmask = CONTENTS_SOLID | CONTENTS_MONSTERCLIP;
		}
		if (TIMER_Done(NPCS.NPC, "speaking"))
		{
			SHR_SoundOnEnt(NPCS.NPC, CHAN_VOICE, va("sound/chars/sand_creature/voice%d.mp3", Q_irand(1, 3)));
			TIMER_Set(NPCS.NPC, "speaking", Q_irand(3000, 10000));
		}
	}
	else
	{
		//still in breaching anim
		visible = qtrue;
		//FIXME: maybe push things up/away and maybe knock people down when doing this?
		//FIXME: don't turn while breaching?
		//FIXME: move faster while breaching?
		//NOTE: shaking now done whenever he moves
	}

	//FIXME: when in start and end of attack/pain anims, need ground disturbance effect around him
	// NOTENOTE: someone stubbed this code in, so I figured I'd use it.  The timers are all weird, ie, magic numbers that sort of work,
	//	but maybe I'll try and figure out real values later if I have time.
	if (NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK1
		|| NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK2)
	{
		//FIXME: get start and end frame numbers for this effect for each of these anims
		const vec3_t up = { 0, 0, 1 };
		vec3_t org = { 0 };
		VectorCopy(NPCS.NPC->SHR_currentOrigin, org);
		org[2] -= 40;
		if (NPCS.NPC->client->ps.SHR_legsAnimTimer > 3700)
		{
			//			G_PlayEffect( G_EffectIndex( "env/sand_dive"  ), NPC->currentOrigin, up );
			SHR_PlayEffect("env/sand_spray", org, up);
		}
		else if (NPCS.NPC->client->ps.SHR_legsAnimTimer > 1600 && NPCS.NPC->client->ps.SHR_legsAnimTimer < 1900)
		{
			SHR_PlayEffect("env/sand_spray", org, up);
		}
		//G_PlayEffect( G_EffectIndex( "env/sand_attack_breach" ), org, up );
	}

	if (!TIMER_Done(NPCS.NPC, "pain"))
	{
		visible = qtrue;
	}
	else if (!TIMER_Done(NPCS.NPC, "attacking"))
	{
		visible = qtrue;
	}
	else
	{
		if (NPCS.NPC->activator)
		{
			//kill and remove the guy we ate
			//FIXME: want to play ...?  What was I going to say?
			NPCS.NPC->activator->health = 0;
			SHR_DieEx(NPCS.NPC->activator, NPCS.NPC, NPCS.NPC, 1000, MOD_MELEE, 0, HL_NONE);

#ifdef SP_GAME
			if (NPCS.NPC->activator->s.number)
			{
				G_FreeEntity(NPCS.NPC->activator);
			}
			else
			{
				//can't remove the player, just make him invisible
				NPCS.NPC->client->ps.eFlags |= EF_NODRAW;
#else
			{
				// MP: every number below MAX_CLIENTS is a player. "Not entity 0" freed the entity of players 1 and up, and
				// player 0 kept the held flag for good: no respawn while being eaten - he never came back (the team,
				// 2026-12-08). Now: the victim is let go as a rancor's (Rancor_DropVictim), an NPC is removed as in SP, a
				// player is gone from sight until he respawns.
				gentity_t* eaten = NPCS.NPC->activator;
				eaten->activator = NULL;
				if (eaten->client)
				{
					eaten->client->ps.eFlags2 &= ~EF2_HELD_BY_MONSTER;
					eaten->client->ps.hasLookTarget = qfalse;
					eaten->client->ps.lookTarget = ENTITYNUM_NONE;
					// his view had turned with the mouth: upright again (it stayed tilted in the wait for the respawn)
					eaten->client->ps.viewangles[PITCH] = eaten->client->ps.viewangles[ROLL] = 0;
					SetClientViewAngle(eaten, eaten->client->ps.viewangles);
					eaten->r.currentAngles[PITCH] = eaten->r.currentAngles[ROLL] = 0;
					G_SetAngles(eaten, eaten->r.currentAngles);
				}
				if (!eaten->client || eaten->s.eType == ET_NPC)
				{
					G_FreeEntity(eaten); // an NPC, a thermal detonator
				}
				else
				{
					eaten->client->ps.eFlags |= EF_NODRAW;
					// The mouth had pulled him under the ground: from there his body fell out of the world, and the view
					// of the dead player went with it into the black. Back onto the sand, where the creature is.
					VectorCopy(NPCS.NPC->r.currentOrigin, eaten->client->ps.origin);
					VectorClear(eaten->client->ps.velocity);
					G_SetOrigin(eaten, eaten->client->ps.origin);
					trap->LinkEntity((sharedEntity_t*)eaten);
				}
				NPCS.NPC->client->ps.eFlags2 &= ~EF2_GENERIC_NPC_FLAG;
#endif
			}

			NPCS.NPC->activator = NPCS.NPC->enemy = NPCS.NPCInfo->goalEntity = NULL;
		}

		if (NPCS.NPC->enemy)
		{
			SandCreature_Chase();
		}
		else if (level.time - NPCS.NPCInfo->enemyLastSeenTime < 5000) //FIXME: should make this able to be variable
		{
			//we were alerted recently, move towards there and look for footsteps, etc.
			SandCreature_Hunt();
		}
		else
		{
			//no alerts, sleep and wake up only by alerts
			//FIXME: keeps chasing goalEntity even when it's already reached it!
			SandCreature_Sleep();
		}
	}
	NPC_UpdateAngles(qtrue, qtrue);
	if (!visible)
	{
		NPCS.NPC->client->ps.eFlags |= EF_NODRAW;
		NPCS.NPC->s.eFlags |= EF_NODRAW;
	}
	else
	{
		NPCS.NPC->client->ps.eFlags &= ~EF_NODRAW;
		NPCS.NPC->s.eFlags &= ~EF_NODRAW;

		SandCreature_PushEnts();
	}
}

//FIXME: need pain behavior of sticking up through ground, writhing and screaming
//FIXME: need death anim like pain, but flopping aside and staying above ground...
