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
static qboolean hitAlly4;
static qboolean move4;
static qboolean faceEnemy4;
static qboolean shoot4;
static float enemyDist4;
static qboolean enemyCS4;
static qboolean enemyLOS4;
static vec3_t impactPos4;
#endif

extern qboolean g_standard_humanoid(gentity_t* ent);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern void NPC_AimAdjust(int change);
extern qboolean WP_LobFire(const gentity_t* self, vec3_t start, vec3_t target, vec3_t mins, vec3_t maxs, int clipmask,
	vec3_t velocity, qboolean trace_path, int ignore_ent_num, int enemy_num,
	float min_speed, float max_speed, float ideal_speed, qboolean must_hit);
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold);
extern void G_SoundAtSpot(vec3_t org, int sound_index, qboolean broadcast);
extern qboolean PM_CrouchAnim(int anim);
extern qboolean NAV_HitNavGoal(vec3_t point, vec3_t mins, vec3_t maxs, vec3_t dest, int radius, qboolean flying);
extern qboolean NPC_IsGunner(const gentity_t* self);
extern void npc_check_speak(gentity_t* speaker_npc);

#define MELEE_DIST_SQUARED 6400 //80*80;
#define MIN_LOB_DIST_SQUARED 65536 //256*256;
#define MAX_LOB_DIST_SQUARED 200704 //448*448;
#define REPEATER_ALT_SIZE				3
#define GENERATOR_HEALTH 25
#define TURN_ON 0x00000000
#define TURN_OFF 0x00000100
#define GALAK_SHIELD_HEALTH 250

static vec3_t shieldMins = { -60, -60, -24 };
static vec3_t shieldMaxs = { 60, 60, 80 };

static qboolean enemyLOS;
static qboolean enemyCS;
static qboolean hitAlly;
static qboolean faceEnemy;
static qboolean AImove;
static qboolean shoot;
static float enemyDist;
static vec3_t impactPos;

void NPC_GalakMech_Precache(void)
{
	G_SoundIndex("sound/weapons/galak/skewerhit.wav");
	G_SoundIndex("sound/weapons/galak/lasercharge.wav");
	G_SoundIndex("sound/weapons/galak/lasercutting.wav");
	G_SoundIndex("sound/weapons/galak/laserdamage.wav");

	G_EffectIndex("galak/trace_beam");
	G_EffectIndex("galak/beam_warmup");
	G_EffectIndex("env/med_explode2");
	G_EffectIndex("env/small_explode2");
	G_EffectIndex("galak/explode");
	G_EffectIndex("blaster/smoke_bolton");
}

// (2026-12-20) Galak's own body inside the mech (face, head, eyes, collar, torso). SP asks for these five surfaces by
// their Jedi Outcast names ("..._off"); MD's galak_mech model has them without "_off" and switched on, so SP's calls find
// nothing and he is always shown. MP's NPC_SetSurfaceOnOff takes only the names of its toggle list (bgToggleableSurfaces)
// and warned on the server for each of the five every time he spawned ("Tried to toggle NPC surface that isn't in
// toggleable surface list"): MP leaves them alone, as SP does in effect. The shield bubble ("torso_shield_off") and the
// generator ("torso_antenna") are in MP's list under these names and switch as in SP.

#ifdef SP_GAME
#define GM_SetBodySurface(ent, name, flags)	SHR_SetSurfaceOnOff((ent), (name), (flags))
#else
#define GM_SetBodySurface(ent, name, flags)	((void)0)
#endif

void NPC_GalakMech_Init(gentity_t* ent)
{
	if (ent->NPC->behaviorState != BS_CINEMATIC)
	{
		ent->client->ps.stats[STAT_ARMOR] = GALAK_SHIELD_HEALTH;
		ent->NPC->investigateCount = ent->NPC->investigateDebounceTime = 0;
		ent->flags |= FL_SHIELDED; //reflect normal shots
		ent->client->ps.powerups[PW_GALAK_SHIELD] = Q3_INFINITE; //temp, for effect
		ent->fx_time = level.time;
		VectorSet(ent->SHR_mins, -60, -60, -24);
		VectorSet(ent->SHR_maxs, 60, 60, 80);
		ent->flags |= FL_NO_KNOCKBACK; //don't get pushed
		TIMER_Set(ent, "attackDelay", 0); //FIXME: Slant for difficulty levels
		TIMER_Set(ent, "flee", 0);
		TIMER_Set(ent, "smackTime", 0);
		TIMER_Set(ent, "beamDelay", 0);
		TIMER_Set(ent, "noLob", 0);
		TIMER_Set(ent, "noRapid", 0);
		TIMER_Set(ent, "talkDebounce", 0);
		SHR_SetSurfaceOnOff(ent, "torso_shield_off", TURN_ON);
		GM_SetBodySurface(ent, "torso_galakface_off", TURN_OFF);
		GM_SetBodySurface(ent, "torso_galakhead_off", TURN_OFF);
		GM_SetBodySurface(ent, "torso_eyes_mouth_off", TURN_OFF);
		GM_SetBodySurface(ent, "torso_collar_off", TURN_OFF);
		GM_SetBodySurface(ent, "torso_galaktorso_off", TURN_OFF);
	}
	else
	{
		SHR_SetSurfaceOnOff(ent, "torso_shield_off", TURN_OFF);
		GM_SetBodySurface(ent, "torso_galakface_off", TURN_ON);
		GM_SetBodySurface(ent, "torso_galakhead_off", TURN_ON);
		GM_SetBodySurface(ent, "torso_eyes_mouth_off", TURN_ON);
		GM_SetBodySurface(ent, "torso_collar_off", TURN_ON);
		GM_SetBodySurface(ent, "torso_galaktorso_off", TURN_ON);
	}
}

//-----------------------------------------------------------------

static void GM_CreateExplosion(gentity_t* self, const int bolt_id, const qboolean doSmall) //doSmall = qfalse
{
	if (bolt_id >= 0)
	{
		mdxaBone_t boltMatrix = { 0 };
		vec3_t org = { 0 }, dir = { 0 };

#ifdef SP_GAME
		gi.G2API_GetBoltMatrix(self->ghoul2, self->playerModel,
			bolt_id,
			&boltMatrix, self->SHR_currentAngles, self->SHR_currentOrigin, level.time,
			NULL, self->s.modelScale);

		SHR_GiveMeVector(boltMatrix, ORIGIN, org);
		SHR_GiveMeVector(boltMatrix, NEGATIVE_Y, dir);

		if (doSmall)
		{
			SHR_PlayEffect("env/small_explode2", org, dir);
		}
		else
		{
			SHR_PlayEffect("env/med_explode2", org, dir);
#else
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, bolt_id, &boltMatrix, self->r.currentAngles, self->r.currentOrigin,
			level.time, NULL, self->modelScale);

		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, org);
		BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, dir);

		if (doSmall)
		{
			G_PlayEffectID(G_EffectIndex("env/small_explode2"), org, dir);
		}
		else
		{
			G_PlayEffectID(G_EffectIndex("env/med_explode2"), org, dir);
#endif
		}
	}
}

/*
-------------------------
GM_Dying
-------------------------
*/

void GM_Dying(gentity_t* self)
{
	if (level.time - self->s.time < 4000)
	{
#ifdef SP_GAME
		//FIXME: need a real effect
		SHR_SetShocked(self, level.time + 1000);
#else
		//FIXME: need a real effect
		//self->s.powerups |= ( 1 << PW_SHOCKED );
		//self->client->ps.powerups[PW_SHOCKED] = level.time + 1000;
		self->client->ps.electrifyTime = level.time + 1000;
#endif
		if (TIMER_Done(self, "dyingExplosion"))
		{
			int new_bolt = 0;
			switch (Q_irand(1, 14))
			{
				// Find place to generate explosion
			case 1:
#ifdef SP_GAME
				if (!SHR_GetSurfaceRenderStatus(self, "r_hand"))
				{
					//r_hand still there
					GM_CreateExplosion(self, self->handRBolt, qtrue);
					SHR_SetSurfaceOnOff(self, "r_hand", TURN_OFF);
				}
				else if (!SHR_GetSurfaceRenderStatus(self, "r_arm_middle"))
				{
					//r_arm_middle still there
					new_bolt = SHR_AddBolt(self, "*r_arm_elbow");
					SHR_SetSurfaceOnOff(self, "r_arm_middle", TURN_OFF);
				}
				break;
			case 2:
				//FIXME: do only once?
				if (!SHR_GetSurfaceRenderStatus(self, "l_hand"))
				{
					//l_hand still there
					GM_CreateExplosion(self, self->handLBolt, qfalse);
					SHR_SetSurfaceOnOff(self, "l_hand", TURN_OFF);
				}
				else if (!SHR_GetSurfaceRenderStatus(self, "l_arm_wrist"))
				{
					//l_arm_wrist still there
					new_bolt = SHR_AddBolt(self, "*l_arm_cap_l_hand");
					SHR_SetSurfaceOnOff(self, "l_arm_wrist", TURN_OFF);
				}
				else if (!SHR_GetSurfaceRenderStatus(self, "l_arm_middle"))
				{
					//l_arm_middle still there
					new_bolt = SHR_AddBolt(self, "*l_arm_cap_l_hand");
					SHR_SetSurfaceOnOff(self, "l_arm_middle", TURN_OFF);
				}
				else if (!SHR_GetSurfaceRenderStatus(self, "l_arm_augment"))
				{
					//l_arm_augment still there
					new_bolt = SHR_AddBolt(self, "*l_arm_elbow");
					SHR_SetSurfaceOnOff(self, "l_arm_augment", TURN_OFF);
				}
				break;
			case 3:
			case 4:
				new_bolt = SHR_AddBolt(self, "*hip_fr");
#else
				if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "r_hand"))
				{
					//r_hand still there
					GM_CreateExplosion(self, trap->G2API_AddBolt(self->ghoul2, 0, "*flasha"), qtrue);
					NPC_SetSurfaceOnOff(self, "r_hand", TURN_OFF);
				}
				else if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "r_arm_middle"))
				{
					//r_arm_middle still there
					new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_arm_elbow");
					NPC_SetSurfaceOnOff(self, "r_arm_middle", TURN_OFF);
				}
				break;
			case 2:
				//FIXME: do only once?
				if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "l_hand"))
				{
					//l_hand still there
					GM_CreateExplosion(self, trap->G2API_AddBolt(self->ghoul2, 0, "*flashc"), qfalse);
					NPC_SetSurfaceOnOff(self, "l_hand", TURN_OFF);
				}
				else if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "l_arm_wrist"))
				{
					//l_arm_wrist still there
					new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_arm_cap_l_hand");
					NPC_SetSurfaceOnOff(self, "l_arm_wrist", TURN_OFF);
				}
				else if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "l_arm_middle"))
				{
					//l_arm_middle still there
					new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_arm_cap_l_hand");
					NPC_SetSurfaceOnOff(self, "l_arm_middle", TURN_OFF);
				}
				else if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "l_arm_augment"))
				{
					//l_arm_augment still there
					new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_arm_elbow");
					NPC_SetSurfaceOnOff(self, "l_arm_augment", TURN_OFF);
				}
				break;
			case 3:
			case 4:
				new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*hip_fr");
#endif
				GM_CreateExplosion(self, new_bolt, qfalse);
				break;
			case 5:
			case 6:
#ifdef SP_GAME
				new_bolt = SHR_AddBolt(self, "*shldr_l");
#else
				new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*shldr_l");
#endif
				GM_CreateExplosion(self, new_bolt, qfalse);
				break;
			case 7:
			case 8:
#ifdef SP_GAME
				new_bolt = SHR_AddBolt(self, "*uchest_r");
#else
				new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*uchest_r");
#endif
				GM_CreateExplosion(self, new_bolt, qfalse);
				break;
			case 9:
			case 10:
#ifdef SP_GAME
				GM_CreateExplosion(self, self->headBolt, qfalse);
				break;
			case 11:
				new_bolt = SHR_AddBolt(self, "*l_leg_knee");
#else
				GM_CreateExplosion(self, self->client->renderInfo.headBolt, qfalse);
				break;
			case 11:
				new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_leg_knee");
#endif
				GM_CreateExplosion(self, new_bolt, qtrue);
				break;
			case 12:
#ifdef SP_GAME
				new_bolt = SHR_AddBolt(self, "*r_leg_knee");
#else
				new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_leg_knee");
#endif
				GM_CreateExplosion(self, new_bolt, qtrue);
				break;
			case 13:
#ifdef SP_GAME
				new_bolt = SHR_AddBolt(self, "*l_leg_foot");
#else
				new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_leg_foot");
#endif
				GM_CreateExplosion(self, new_bolt, qtrue);
				break;
			case 14:
#ifdef SP_GAME
				new_bolt = SHR_AddBolt(self, "*r_leg_foot");
#else
				new_bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_leg_foot");
#endif
				GM_CreateExplosion(self, new_bolt, qtrue);
				break;
			default:;
			}

			TIMER_Set(self, "dyingExplosion", Q_irand(300, 1100));
		}
	}
	else
	{
		//one final, huge explosion
#ifdef SP_GAME
		SHR_PlayEffectUp("galak/explode", self->SHR_currentOrigin);
		self->nextthink = level.time + FRAMETIME;
		self->e_ThinkFunc = thinkF_G_FreeEntity;
#else
		G_PlayEffectID(G_EffectIndex("galak/explode"), self->r.currentOrigin, vec3_origin);
		self->nextthink = level.time + FRAMETIME;
		self->think = G_FreeEntity;
#endif
	}
}

/*
-------------------------
NPC_GM_Pain
-------------------------
*/

extern void NPC_SetPainEvent(gentity_t* self);

#ifdef SP_GAME
void NPC_GM_Pain(SHR_PAIN_PARAMS)
{
	gentity_t* attacker = SHR_PAIN_ATTACKER;
#else
void NPC_GM_Pain(gentity_t* self, gentity_t* attacker, const int damage)
{
	vec3_t point = { 0 };
	const gentity_t* inflictor = attacker;

	const int mod = gPainMOD;
	const int hit_loc = gPainHitLoc;

	VectorCopy(gPainPoint, point);
#endif
	if (self->client->ps.powerups[PW_GALAK_SHIELD] == 0)
	{
#ifdef SP_GAME
		if (SHR_PAIN_HITLOC == HL_GENERIC1 && self->locationDamage[HL_GENERIC1] > GENERATOR_HEALTH)
		{
#else
		//shield is currently down
		if (hit_loc == HL_GENERIC1 && self->locationDamage[HL_GENERIC1] > GENERATOR_HEALTH)
		{
#endif
			const int newBolt = SHR_AddBolt(self, "*antenna_base");
			if (newBolt != -1)
			{
				GM_CreateExplosion(self, newBolt, qfalse);
			}

			SHR_SetSurfaceOnOff(self, "torso_shield_off", TURN_OFF);
			SHR_SetSurfaceOnOff(self, "torso_antenna", TURN_OFF);
#ifndef SP_GAME
			SHR_SetSurfaceOnOff(self, "torso_antenna_base_cap_off", TURN_ON);
#endif
			// (2026-12-20: SP's third call, "torso_antenna_base_cap_off", names a surface the model does not have - its
			// cap is "torso_antenna_cap_off" - and does nothing there; MP's toggle list would only warn about it)
			self->client->ps.powerups[PW_GALAK_SHIELD] = 0; //temp, for effect
			self->client->ps.stats[STAT_ARMOR] = 0; //no more armor
			self->NPC->investigateDebounceTime = 0; //stop recharging

			NPC_SetAnim(self, SETANIM_BOTH, BOTH_ALERT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
			TIMER_Set(self, "attackDelay", self->client->ps.SHR_torsoAnimTimer);
#else
			TIMER_Set(self, "attackDelay", self->client->ps.torsoTimer);
#endif
			G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), self->health);
		}
	}
	else
	{
		//store the point for shield impact
#ifdef SP_GAME
		if (SHR_PAIN_POINT)
		{
			VectorCopy(SHR_PAIN_POINT, self->pos4);
			self->client->poisonTime = level.time;
			self->client->stunTime = level.time;
		}
	}

	if (!self->lockCount && !self->client->ps.SHR_torsoAnimTimer)
	{
		//don't interrupt laser sweep attack or other special attacks/moves
		if (self->count < 4 && self->health > 100 && SHR_PAIN_HITLOC != HL_GENERIC1)
		{
#else
		if (point)
		{
			VectorCopy(point, self->pos4);
			self->client->poisonTime = level.time;
		}
	}

	if (!self->lockCount && self->client->ps.torsoTimer <= 0)
	{
		//don't interrupt laser sweep attack or other special attacks/moves
		if (self->count < 4 && self->health > 100 && hit_loc != HL_GENERIC1)
		{
#endif
			if (self->delay < level.time)
			{
				int speech = 0;
				switch (self->count)
				{
				default:
				case 0:
					speech = EV_PUSHED1;
					break;
				case 1:
					speech = EV_PUSHED2;
					break;
				case 2:
					speech = EV_PUSHED3;
					break;
				case 3:
					speech = EV_DETECTED1;
					break;
				}
				self->count++;
				self->NPC->blockedSpeechDebounceTime = 0;
				G_AddVoiceEvent(self, speech, Q_irand(3000, 5000));
				self->delay = level.time + Q_irand(5000, 7000);
			}
		}
		else
		{
#ifdef SP_GAME
			NPC_Pain(self, inflictor, attacker, SHR_PAIN_POINT, damage, SHR_PAIN_MOD, SHR_PAIN_HITLOC);
		}
	}
	else if (SHR_PAIN_HITLOC == HL_GENERIC1)
	{
#else
			NPC_Pain(self, attacker, damage);
		}
	}
	else if (hit_loc == HL_GENERIC1)
	{
#endif
		NPC_SetPainEvent(self);
		SHR_SetShocked(self, level.time + Q_irand(500, 2500));
	}

	if (inflictor && inflictor->lastEnemy == self)
	{
		//He force-pushed my own lobfires back at me
#ifdef SP_GAME
		if (SHR_PAIN_MOD == MOD_REPEATER_ALT && !Q_irand(0, 2))
		{
#else
		if (mod == MOD_REPEATER_ALT && !Q_irand(0, 2))
		{
#endif
			if (TIMER_Done(self, "noRapid"))
			{
				self->NPC->scriptFlags &= ~SCF_ALT_FIRE;
				self->alt_fire = qfalse;
				TIMER_Set(self, "noLob", Q_irand(2000, 6000));
			}
			else
			{
				//hopefully this will make us fire the laser
				TIMER_Set(self, "noLob", Q_irand(1000, 2000));
			}
		}
#ifdef SP_GAME
		else if (SHR_PAIN_MOD == MOD_REPEATER && !Q_irand(0, 5))
		{
#else
		else if (mod == MOD_REPEATER && !Q_irand(0, 5))
		{
#endif
			if (TIMER_Done(self, "noLob"))
			{
				self->NPC->scriptFlags |= SCF_ALT_FIRE;
				self->alt_fire = qtrue;
				TIMER_Set(self, "noRapid", Q_irand(2000, 6000));
			}
			else
			{
				//hopefully this will make us fire the laser
				TIMER_Set(self, "noRapid", Q_irand(1000, 2000));
			}
		}
	}
}

/*
-------------------------
GM_HoldPosition
-------------------------
*/

static void GM_HoldPosition(void)
{
	NPC_FreeCombatPoint(NPCS.NPCInfo->combatPoint, qtrue);
	if (!SHR_TaskIDPending(NPCS.NPC, TID_MOVE_NAV))
	{
		//don't have a script waiting for me to get to my point, okay to stop trying and stand
		NPCS.NPCInfo->goalEntity = NULL;
	}
}

/*
-------------------------
GM_Move
-------------------------
*/
static qboolean GM_Move(void)
{
	NPCS.NPCInfo->combatMove = qtrue; //always move straight toward our goal

	const qboolean moved = NPC_MoveToGoal(qtrue);
	navInfo_t info SHR_NAVINFO_INIT;

	//Get the move info
	SHR_NAV_GetLastMove(info);

	//FIXME: if we bump into another one of our guys and can't get around him, just stop!
	//If we hit our target, then stop and fire!
	if (info.flags & NIF_COLLISION)
	{
		if (info.blocker == NPCS.NPC->enemy)
		{
			GM_HoldPosition();
		}
	}

	//If our move failed, then reset
	if (moved == qfalse)
	{
		//FIXME: if we're going to a combat point, need to pick a different one
		if (!SHR_TaskIDPending(NPCS.NPC, TID_MOVE_NAV))
		{
			//can't transfer movegoal or stop when a script we're running is waiting to complete
			GM_HoldPosition();
		}
	}

	return moved;
}

/*
-------------------------
NPC_BSGM_Patrol
-------------------------
*/

static void NPC_BSGM_Patrol(void)
{
	if (NPC_CheckPlayerTeamStealth())
	{
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	//If we have somewhere to go, then do that
	if (UpdateGoal())
	{
		NPCS.ucmd.buttons |= BUTTON_WALKING;
		NPC_MoveToGoal(qtrue);
	}

	NPC_UpdateAngles(qtrue, qtrue);
}

/*
-------------------------
GM_CheckMoveState
-------------------------
*/

static void GM_CheckMoveState(void)
{
	if (SHR_TaskIDPending(NPCS.NPC, TID_MOVE_NAV))
	{
		//moving toward a goal that a script is waiting on, so don't stop for anything!
		AImove = qtrue;
	}

	//See if we're moving towards a goal, not the enemy
	if (NPCS.NPCInfo->goalEntity != NPCS.NPC->enemy && NPCS.NPCInfo->goalEntity != NULL)
	{
		//Did we make it?
		if (NAV_HitNavGoal(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->SHR_mins, NPCS.NPC->SHR_maxs, NPCS.NPCInfo->goalEntity->SHR_currentOrigin, 16, qfalse) ||
			!SHR_TaskIDPending(NPCS.NPC, TID_MOVE_NAV) && enemyLOS && enemyDist <= 10000)
		{
			//either hit our navgoal or our navgoal was not a crucial (scripted) one (maybe a combat point) and we're scouting and found our enemy
			NPC_ReachedGoal();
			//don't attack right away
			TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(250, 500)); //FIXME: Slant for difficulty levels
		}
	}
}

/*
-------------------------
GM_CheckFireState
-------------------------
*/

static void GM_CheckFireState(void)
{
#ifdef SP_GAME
	if (enemyCS)
	{
#else
	if (enemyCS4)
	{
#endif
		//if have a clear shot, always try
		return;
	}

	if (!VectorCompare(NPCS.NPC->client->ps.velocity, vec3_origin))
	{
		//if moving at all, don't do this
		return;
	}

	//See if we should continue to fire on their last position
#ifdef SP_GAME
	if (!hitAlly && NPCS.NPCInfo->enemyLastSeenTime > 0)
	{
#else
	if (!hitAlly4 && NPCS.NPCInfo->enemyLastSeenTime > 0)
	{
#endif
		if (level.time - NPCS.NPCInfo->enemyLastSeenTime < 10000)
		{
			if (!Q_irand(0, 10))
			{
				//Fire on the last known position
				vec3_t muzzle = { 0 };
				qboolean too_close = qfalse;
				qboolean too_far = qfalse;

				CalcEntitySpot(NPCS.NPC, SPOT_HEAD, muzzle);
#ifdef SP_GAME
				if (VectorCompare(impactPos, vec3_origin))
				{
					//never checked ShotEntity this frame, so must do a trace...
					trace_t tr = { qfalse };
#else
				if (VectorCompare(impactPos4, vec3_origin))
				{
					//never checked ShotEntity this frame, so must do a trace...
					trace_t tr = { 0 };
#endif
					//vec3_t	mins = {-2,-2,-2}, maxs = {2,2,2};
					vec3_t forward = { 0 }, end = { 0 };
					AngleVectors(NPCS.NPC->client->ps.viewangles, forward, NULL, NULL);
					VectorMA(muzzle, 8192, forward, end);
					SHR_Trace(&tr, muzzle, vec3_origin, vec3_origin, end, NPCS.NPC->s.number, MASK_SHOT);
#ifdef SP_GAME
					VectorCopy(tr.endpos, impactPos);
#else
					VectorCopy(tr.endpos, impactPos4);
#endif
				}

				//see if impact would be too close to me
				float dist_threshold = 16384/*128*128*/; //default
				if (NPCS.NPC->s.weapon == WP_REPEATER)
				{
					if (NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
					{
						dist_threshold = 65536/*256*256*/;
					}
				}

#ifdef SP_GAME
				float dist = DistanceSquared(impactPos, muzzle);
#else
				float dist = DistanceSquared(impactPos4, muzzle);
#endif

				if (dist < dist_threshold)
				{
					//impact would be too close to me
					too_close = qtrue;
				}
				else if (level.time - NPCS.NPCInfo->enemyLastSeenTime > 5000)
				{
					//we've haven't seen them in the last 5 seconds
					//see if it's too far from where he is
					dist_threshold = 65536/*256*256*/; //default
					if (NPCS.NPC->s.weapon == WP_REPEATER)
					{
						if (NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
						{
							dist_threshold = 262144/*512*512*/;
						}
					}
#ifdef SP_GAME
					dist = DistanceSquared(impactPos, NPCS.NPCInfo->enemyLastSeenLocation);
#else
					dist = DistanceSquared(impactPos4, NPCS.NPCInfo->enemyLastSeenLocation);
#endif
					if (dist > dist_threshold)
					{
						//impact would be too far from enemy
						too_far = qtrue;
					}
				}

				if (!too_close && !too_far)
				{
#ifdef SP_GAME
					vec3_t dir = { 0 };
					vec3_t angles = { 0 };
#else
					vec3_t angles = { 0 };
					vec3_t dir = { 0 };
#endif
					//okay too shoot at last pos
					VectorSubtract(NPCS.NPCInfo->enemyLastSeenLocation, muzzle, dir);
					VectorNormalize(dir);
					vectoangles(dir, angles);

					NPCS.NPCInfo->desiredYaw = angles[YAW];
					NPCS.NPCInfo->desiredPitch = angles[PITCH];

#ifdef SP_GAME
					shoot = qtrue;
					faceEnemy = qfalse;
#else
					shoot4 = qtrue;
					faceEnemy4 = qfalse;
#endif
				}
			}
		}
	}
}

static void NPC_GM_StartLaser(void)
{
	if (!NPCS.NPC->lockCount)
	{
		//haven't already started a laser attack
		//warm up for the beam attack
		NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, TORSO_RAISEWEAP2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		TIMER_Set(NPCS.NPC, "beamDelay", NPCS.NPC->client->ps.SHR_torsoAnimTimer);
		TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.SHR_torsoAnimTimer + 3000);
		NPCS.NPC->lockCount = 1;
		//turn on warmup effect
		SHR_PlayEffectOnEnt("galak/beam_warmup", NPCS.NPC->s.number);
		SHR_SoundOnEnt(NPCS.NPC, CHAN_AUTO, "sound/weapons/galak/lasercharge.wav");
	}
}

static void GM_StartGloat(void)
{
	NPCS.NPC->wait = 0;
	GM_SetBodySurface(NPCS.NPC, "torso_galakface_off", TURN_ON);
	GM_SetBodySurface(NPCS.NPC, "torso_galakhead_off", TURN_ON);
	GM_SetBodySurface(NPCS.NPC, "torso_eyes_mouth_off", TURN_ON);
	GM_SetBodySurface(NPCS.NPC, "torso_collar_off", TURN_ON);
	GM_SetBodySurface(NPCS.NPC, "torso_galaktorso_off", TURN_ON);
	NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	NPCS.NPC->client->ps.SHR_legsAnimTimer += 500;
	NPCS.NPC->client->ps.SHR_torsoAnimTimer += 500;
}

/*
-------------------------
NPC_BSGM_Attack
-------------------------
*/

static void NPC_BSGM_Attack(void)
{
	//Don't do anything if we're hurt
	if (NPCS.NPC->painDebounceTime > level.time)
	{
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	//FIXME: if killed enemy, use victory anim
	if (NPCS.NPC->enemy && NPCS.NPC->enemy->health <= 0
		&& !NPCS.NPC->enemy->s.number)
	{
		//my enemy is dead
		if (NPCS.NPC->client->ps.torsoAnim == BOTH_STAND2TO1)
		{
#ifdef SP_GAME
			if (NPCS.NPC->client->ps.SHR_torsoAnimTimer <= 500)
			{
#else
			if (NPCS.NPC->client->ps.torsoTimer <= 500)
			{
#endif
				G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 3000);
#ifdef SP_GAME
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_TRIUMPHANT1START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPCS.NPC->client->ps.SHR_legsAnimTimer += 500;
				NPCS.NPC->client->ps.SHR_torsoAnimTimer += 500;
#else
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_TRIUMPHANT1START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPCS.NPC->client->ps.legsTimer += 500;
				NPCS.NPC->client->ps.torsoTimer += 500;
#endif
			}
		}
		else if (NPCS.NPC->client->ps.torsoAnim == BOTH_TRIUMPHANT1START)
		{
#ifdef SP_GAME
			if (NPCS.NPC->client->ps.SHR_torsoAnimTimer <= 500)
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_TRIUMPHANT1STARTGESTURE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPCS.NPC->client->ps.SHR_legsAnimTimer += 500;
				NPCS.NPC->client->ps.SHR_torsoAnimTimer += 500;
#else
			if (NPCS.NPC->client->ps.torsoTimer <= 500)
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_TRIUMPHANT1STARTGESTURE,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPCS.NPC->client->ps.legsTimer += 500;
				NPCS.NPC->client->ps.torsoTimer += 500;
#endif
			}
		}
		else if (NPCS.NPC->client->ps.torsoAnim == BOTH_TRIUMPHANT1STARTGESTURE)
		{
#ifdef SP_GAME
			if (NPCS.NPC->client->ps.SHR_torsoAnimTimer <= 500)
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_TRIUMPHANT1STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPCS.NPC->client->ps.SHR_legsAnimTimer += 500;
				NPCS.NPC->client->ps.SHR_torsoAnimTimer += 500;
#else
			if (NPCS.NPC->client->ps.torsoTimer <= 500)
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_TRIUMPHANT1STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPCS.NPC->client->ps.legsTimer += 500;
				NPCS.NPC->client->ps.torsoTimer += 500;
#endif
			}
		}
		else if (NPCS.NPC->client->ps.torsoAnim == BOTH_TRIUMPHANT1STOP)
		{
#ifdef SP_GAME
			if (NPCS.NPC->client->ps.SHR_torsoAnimTimer <= 500)
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_STAND1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPCS.NPC->client->ps.SHR_legsAnimTimer = -1;
				NPCS.NPC->client->ps.SHR_torsoAnimTimer = -1;
#else
			if (NPCS.NPC->client->ps.torsoTimer <= 500)
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPCS.NPC->client->ps.legsTimer = -1;
				NPCS.NPC->client->ps.torsoTimer = -1;
#endif
			}
		}
		else if (NPCS.NPC->wait)
		{
			if (TIMER_Done(NPCS.NPC, "gloatTime"))
			{
				GM_StartGloat();
			}
#ifdef SP_GAME
			else if (DistanceHorizontalSquared(NPCS.NPC->client->renderInfo.eyePoint, NPCS.NPC->enemy->SHR_currentOrigin) > 4096 &&
				NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES) //64 squared
			{
#else
			else if (DistanceHorizontalSquared(NPCS.NPC->client->renderInfo.eyePoint, NPCS.NPC->enemy->r.currentOrigin)
				> 4096 && NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES) //64 squared
			{
#endif
				NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
				GM_Move();
			}
			else
			{
				//got there
				GM_StartGloat();
			}
		}
		NPC_FaceEnemy(qtrue);
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}
	//If we don't have an enemy, just idle
	if (NPC_CheckEnemyExt(qfalse) == qfalse || !NPCS.NPC->enemy)
	{
		NPCS.NPC->enemy = NULL;
		NPC_BSGM_Patrol();
		return;
	}

#ifdef SP_GAME
	enemyLOS = enemyCS = qfalse;
	AImove = qtrue;
	faceEnemy = qfalse;
	shoot = qfalse;
	hitAlly = qfalse;
	VectorClear(impactPos);
	enemyDist = DistanceSquared(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->enemy->SHR_currentOrigin);
#else
	enemyLOS4 = enemyCS4 = qfalse;
	move4 = qtrue;
	faceEnemy4 = qfalse;
	shoot4 = qfalse;
	hitAlly4 = qfalse;
	VectorClear(impactPos4);
	enemyDist4 = DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);
#endif

	if (NPCS.NPC->client->ps.torsoAnim == BOTH_ATTACK4 ||
		NPCS.NPC->client->ps.torsoAnim == BOTH_ATTACK5)
	{
#ifdef SP_GAME
		shoot = qfalse;
#else
		shoot4 = qfalse;
#endif
		if (TIMER_Done(NPCS.NPC, "smackTime") && !NPCS.NPCInfo->blockedDebounceTime)
		{
#ifdef SP_GAME
			//time to smack
			//recheck enemyDist and InFront
			if (enemyDist < MELEE_DIST_SQUARED && InFront(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin,
				NPCS.NPC->client->ps.viewangles, 0.3f))
			{
				vec3_t smack_dir = { 0 };
				VectorSubtract(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, smack_dir);
#else
			//time to smack
			//recheck enemyDist4 and InFront
			if (enemyDist4 < MELEE_DIST_SQUARED && InFront(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin,
				NPCS.NPC->client->ps.viewangles, 0.3f))
			{
				vec3_t smack_dir = { 0 };
				VectorSubtract(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, smack_dir);
#endif
				smack_dir[2] += 30;
				VectorNormalize(smack_dir);
				//hurt them
#ifdef SP_GAME
				SHR_Sound(NPCS.NPC->enemy, G_SoundIndex("sound/weapons/galak/skewerhit.wav"));
				G_Damage(NPCS.NPC->enemy, NPCS.NPC, NPCS.NPC, smack_dir, NPCS.NPC->SHR_currentOrigin, (SHR_SPSKILL + 1) * Q_irand(5, 10),
					DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
#else
				G_Sound(NPCS.NPC->enemy, CHAN_AUTO, G_SoundIndex("sound/weapons/galak/skewerhit.wav"));
				G_Damage(NPCS.NPC->enemy, NPCS.NPC, NPCS.NPC, smack_dir, NPCS.NPC->r.currentOrigin,
					(g_npcspskill.integer + 1) * Q_irand(5, 10), DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
#endif
				if (NPCS.NPC->client->ps.torsoAnim == BOTH_ATTACK4)
				{
					//smackdown
					int knockAnim = BOTH_KNOCKDOWN1;
					if (PM_CrouchAnim(NPCS.NPC->enemy->client->ps.legsAnim))
					{
						//knockdown from crouch
						knockAnim = BOTH_KNOCKDOWN4;
					}
					//throw them
					smack_dir[2] = 1;
					VectorNormalize(smack_dir);
					G_Throw(NPCS.NPC->enemy, smack_dir, 50);
					NPC_SetAnim(NPCS.NPC->enemy, SETANIM_BOTH, knockAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					//uppercut
					//throw them
					G_Throw(NPCS.NPC->enemy, smack_dir, 100);
					//make them backflip
					NPC_SetAnim(NPCS.NPC->enemy, SETANIM_BOTH, BOTH_KNOCKDOWN5, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				//done with the damage
				NPCS.NPCInfo->blockedDebounceTime = 1;
			}
		}
	}
	else if (NPCS.NPC->lockCount) //already shooting laser
	{
		//sometimes use the laser beam attack, but only after he's taken down our generator
#ifdef SP_GAME
		shoot = qfalse;
#else
		shoot4 = qfalse;
#endif
		if (NPCS.NPC->lockCount == 1)
		{
			//charging up
			if (TIMER_Done(NPCS.NPC, "beamDelay"))
			{
				//time to start the beam
				int laser_anim = 0;
				if (Q_irand(0, 1))
				{
					laser_anim = BOTH_ATTACK2;
				}
				else
				{
					laser_anim = BOTH_ATTACK7;
				}
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, laser_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
				TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.SHR_torsoAnimTimer + Q_irand(1000, 3000));
				//turn on beam effect
				NPCS.NPC->lockCount = 2;
				SHR_PlayEffectOnEnt("galak/trace_beam", NPCS.NPC->s.number);
#else
				TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.torsoTimer + Q_irand(1000, 3000));
				//turn on beam effect
				NPCS.NPC->lockCount = 2;
				G_PlayEffectID(G_EffectIndex("galak/trace_beam"), NPCS.NPC->r.currentOrigin, vec3_origin);
#endif
				NPCS.NPC->s.loopSound = G_SoundIndex("sound/weapons/galak/lasercutting.wav");
				if (!NPCS.NPCInfo->coverTarg)
				{
					//for moving looping sound at end of trace
					NPCS.NPCInfo->coverTarg = G_Spawn();
					if (NPCS.NPCInfo->coverTarg)
					{
						G_SetOrigin(NPCS.NPCInfo->coverTarg, NPCS.NPC->client->renderInfo.muzzlePoint);
#ifdef SP_GAME
						NPCS.NPCInfo->coverTarg->SHR_svFlags |= SVF_BROADCAST;
#else
						NPCS.NPCInfo->coverTarg->r.svFlags |= SVF_BROADCAST;
#endif
						NPCS.NPCInfo->coverTarg->s.loopSound = G_SoundIndex("sound/weapons/galak/lasercutting.wav");
					}
				}
			}
		}
		else
		{
			//in the actual attack now
#ifdef SP_GAME
			if (!NPCS.NPC->client->ps.SHR_torsoAnimTimer)
			{
#else
			if (NPCS.NPC->client->ps.torsoTimer <= 0)
			{
#endif
				//attack done!
				NPCS.NPC->lockCount = 0;
				G_FreeEntity(NPCS.NPCInfo->coverTarg);
				NPCS.NPC->s.loopSound = 0;
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, TORSO_DROPWEAP2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
				TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.SHR_torsoAnimTimer);
			}
			else
			{
				//attack still going
				//do the trace and damage
				trace_t trace = { qfalse };
#else
				TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.torsoTimer);
			}
			else
			{
				//attack still going
				//do the trace and damage
				trace_t trace = { 0 };
#endif
				vec3_t end = { 0 };
				const vec3_t maxs = { 3, 3, 3 };
				const vec3_t mins = { -3, -3, -3 };
				VectorMA(NPCS.NPC->client->renderInfo.muzzlePoint, 1024, NPCS.NPC->client->renderInfo.muzzleDir, end);
				SHR_Trace(&trace, NPCS.NPC->client->renderInfo.muzzlePoint, mins, maxs, end, NPCS.NPC->s.number, MASK_SHOT);
				if (trace.allsolid || trace.startsolid)
				{
					//oops, in a wall
					if (NPCS.NPCInfo->coverTarg)
					{
						G_SetOrigin(NPCS.NPCInfo->coverTarg, NPCS.NPC->client->renderInfo.muzzlePoint);
					}
				}
				else
				{
					//clear
					if (trace.fraction < 1.0f)
					{
						//hit something
						gentity_t* traceEnt = &g_entities[trace.entityNum];
						if (traceEnt && traceEnt->takedamage)
						{
							//damage it
#ifdef SP_GAME
							G_SoundAtSpot(trace.endpos, G_SoundIndex("sound/weapons/galak/laserdamage.wav"), qfalse);
							G_Damage(traceEnt, NPCS.NPC, NPCS.NPC, NPCS.NPC->client->renderInfo.muzzleDir, trace.endpos, 10, 0,
								SHR_MOD_ENERGY);
#else
							G_SoundAtLoc(trace.endpos, CHAN_AUTO, G_SoundIndex("sound/weapons/galak/laserdamage.wav"));
							G_Damage(traceEnt, NPCS.NPC, NPCS.NPC, NPCS.NPC->client->renderInfo.muzzleDir, trace.endpos,
								10, 0, MOD_UNKNOWN);
#endif
						}
					}
					if (NPCS.NPCInfo->coverTarg)
					{
						G_SetOrigin(NPCS.NPCInfo->coverTarg, trace.endpos);
					}
					if (!Q_irand(0, 5))
					{
#ifdef SP_GAME
						G_SoundAtSpot(trace.endpos, G_SoundIndex("sound/weapons/galak/laserdamage.wav"), qfalse);
					}
				}
			}
		}
	}
	else
	{
		//Okay, we're not in a special attack, see if we should switch weapons or start a special attack
		if (!NPCS.NPC->client->ps.powerups[PW_GALAK_SHIELD]
			&& enemyDist < MELEE_DIST_SQUARED
			&& InFront(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->client->ps.viewangles, 0.3f)
			&& g_standard_humanoid(NPCS.NPC->enemy)) //within 80 and in front
		{
#else
						G_SoundAtLoc(trace.endpos, CHAN_AUTO, G_SoundIndex("sound/weapons/galak/laserdamage.wav"));
					}
				}
			}
		}
	}
	else
	{
		//Okay, we're not in a special attack, see if we should switch weapons or start a special attack
		if (!NPCS.NPC->client->ps.powerups[PW_GALAK_SHIELD]
			&& enemyDist4 < MELEE_DIST_SQUARED
			&& InFront(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles,
				0.3f)
			&& BG_AnimSetIsHumanoidLike(NPCS.NPC->enemy->localAnimIndex)) //within 80 and in front
		{
#endif
			//our shield is down, and enemy within 80, if very close, use melee attack to slap away
			if (TIMER_Done(NPCS.NPC, "attackDelay"))
			{
				//animate me
				int swing_anim = 0;
				if (NPCS.NPC->locationDamage[HL_GENERIC1] > GENERATOR_HEALTH)
				{
					//generator down, use random melee
					swing_anim = Q_irand(BOTH_ATTACK4, BOTH_ATTACK5); //smackdown or uppercut
				}
				else
				{
					//always knock-away
					swing_anim = BOTH_ATTACK5; //uppercut
				}
#ifdef SP_GAME
				SHR_Sound(NPCS.NPC->enemy, G_SoundIndex("sound/weapons/melee/punch1.mp3"));
#else
				G_Sound(NPCS.NPC->enemy, CHAN_AUTO, G_SoundIndex("sound/weapons/melee/punch1.mp3"));
#endif
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, swing_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
				TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.SHR_torsoAnimTimer + Q_irand(1000, 3000));
#else
				TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.torsoTimer + Q_irand(1000, 3000));
#endif
				//delay the hurt until the proper point in the anim
				TIMER_Set(NPCS.NPC, "smackTime", 600);
				NPCS.NPCInfo->blockedDebounceTime = 0;
				//FIXME: say something?
			}
		}
#ifdef SP_GAME
		else if (!NPCS.NPC->lockCount && NPCS.NPC->locationDamage[HL_GENERIC1] > GENERATOR_HEALTH
			&& TIMER_Done(NPCS.NPC, "attackDelay")
			&& InFront(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->client->ps.viewangles, 0.3f)
			&& (!Q_irand(0, 10 * (2 - SHR_SPSKILL)) && enemyDist > MIN_LOB_DIST_SQUARED && enemyDist <
				MAX_LOB_DIST_SQUARED
				|| !TIMER_Done(NPCS.NPC, "noLob") && !TIMER_Done(NPCS.NPC, "noRapid"))
			&& NPCS.NPC->enemy->s.weapon != WP_TURRET)
		{
			//sometimes use the laser beam attack, but only after he's taken down our generator
			shoot = qfalse;
			NPC_GM_StartLaser();
		}
		else if (enemyDist < MIN_LOB_DIST_SQUARED
			&& (NPCS.NPC->enemy->s.weapon != WP_TURRET || Q_stricmp("PAS", NPCS.NPC->enemy->classname))
			&& TIMER_Done(NPCS.NPC, "noRapid")) //256
		{
#else
		else if (!NPCS.NPC->lockCount && NPCS.NPC->locationDamage[HL_GENERIC1] > GENERATOR_HEALTH
			&& TIMER_Done(NPCS.NPC, "attackDelay")
			&& InFront(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles,
				0.3f)
			&& (!Q_irand(0, 10 * (2 - g_npcspskill.integer)) && enemyDist4 > MIN_LOB_DIST_SQUARED && enemyDist4 <
				MAX_LOB_DIST_SQUARED
				|| !TIMER_Done(NPCS.NPC, "noLob") && !TIMER_Done(NPCS.NPC, "noRapid"))
			&& NPCS.NPC->enemy->s.weapon != WP_TURRET)
		{
			//sometimes use the laser beam attack, but only after he's taken down our generator
			shoot4 = qfalse;
			NPC_GM_StartLaser();
		}
		else if (enemyDist4 < MIN_LOB_DIST_SQUARED
			&& (NPCS.NPC->enemy->s.weapon != WP_TURRET || Q_stricmp("PAS", NPCS.NPC->enemy->classname))
			&& TIMER_Done(NPCS.NPC, "noRapid")) //256
		{
#endif
			//enemy within 256
			if (NPCS.NPC->client->ps.weapon == WP_REPEATER && NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
			{
				//shooting an explosive, but enemy too close, switch to primary fire
				NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
				NPCS.NPC->alt_fire = qfalse;
				//FIXME: use weap raise & lower anims
				NPC_ChangeWeapon(WP_REPEATER);
			}
		}
#ifdef SP_GAME
		else if ((enemyDist > MAX_LOB_DIST_SQUARED || NPCS.NPC->enemy->s.weapon == WP_TURRET && !Q_stricmp(
			"PAS", NPCS.NPC->enemy->classname))
			&& TIMER_Done(NPCS.NPC, "noLob")) //448
		{
#else
		else if ((enemyDist4 > MAX_LOB_DIST_SQUARED || NPCS.NPC->enemy->s.weapon == WP_TURRET && !Q_stricmp(
			"PAS", NPCS.NPC->enemy->classname))
			&& TIMER_Done(NPCS.NPC, "noLob")) //448
		{
#endif
			//enemy more than 448 away and we are ready to try lob fire again
			if (NPCS.NPC->client->ps.weapon == WP_REPEATER && !(NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE))
			{
				//enemy far enough away to use lobby explosives
				NPCS.NPCInfo->scriptFlags |= SCF_ALT_FIRE;
				NPCS.NPC->alt_fire = qtrue;
				//FIXME: use weap raise & lower anims
				NPC_ChangeWeapon(WP_REPEATER);
			}
		}
	}

	//can we see our target?
#ifdef SP_GAME
	if (SHR_ClearLOSEnt(NPCS.NPC->enemy))
	{
#else
	if (NPC_ClearLOS4(NPCS.NPC->enemy))
	{
#endif
		NPCS.NPCInfo->enemyLastSeenTime = level.time; //used here for aim debouncing, not always a clear LOS
#ifdef SP_GAME
		enemyLOS = qtrue;
#else
		enemyLOS4 = qtrue;
#endif

		if (NPCS.NPC->client->ps.weapon == WP_NONE)
		{
#ifdef SP_GAME
			enemyCS = qfalse; //not true, but should stop us from firing
#else
			enemyCS4 = qfalse; //not true, but should stop us from firing
#endif
			NPC_AimAdjust(-1); //adjust aim worse longer we have no weapon
		}
		else
		{
			//can we shoot our target?
#ifdef SP_GAME
			if (NPCS.NPC->client->ps.weapon == WP_REPEATER && NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE && enemyDist <
				MIN_LOB_DIST_SQUARED) //256
			{
				enemyCS = qfalse; //not true, but should stop us from firing
				hitAlly = qtrue; //us!
			}
			else
			{
				const int hit = NPC_ShotEntity(NPCS.NPC->enemy, impactPos);
#else
			if (NPCS.NPC->client->ps.weapon == WP_REPEATER && NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE && enemyDist4 <
				MIN_LOB_DIST_SQUARED) //256
			{
				enemyCS4 = qfalse; //not true, but should stop us from firing
				hitAlly4 = qtrue; //us!
				//FIXME: if too close, run away!
			}
			else
			{
				const int hit = NPC_ShotEntity(NPCS.NPC->enemy, impactPos4);
#endif
				const gentity_t* hitEnt = &g_entities[hit];
				if (hit == NPCS.NPC->enemy->s.number
					|| hitEnt && hitEnt->client && hitEnt->client->playerTeam == NPCS.NPC->client->enemyTeam
					|| hitEnt && hitEnt->takedamage)
				{
					//can hit enemy or will hit glass or other breakable, so shoot anyway
#ifdef SP_GAME
					enemyCS = qtrue;
#else
					enemyCS4 = qtrue;
#endif
					NPC_AimAdjust(2); //adjust aim better longer we have clear shot at enemy
#ifdef SP_GAME
					VectorCopy(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
#else
					VectorCopy(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
#endif
				}
				else
				{
					//Hmm, have to get around this bastard
					NPC_AimAdjust(1); //adjust aim better longer we can see enemy
					if (hitEnt && hitEnt->client && hitEnt->client->playerTeam == NPCS.NPC->client->playerTeam)
					{
						//would hit an ally, don't fire!!!
#ifdef SP_GAME
						hitAlly = qtrue;
					}
					else
					{
						//Check and see where our shot *would* hit... if it's not close to the enemy (within 256?), then don't fire
					}
				}
			}
		}
	}
	else if (gi.inPVS(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin))
	{
#else
						hitAlly4 = qtrue;
					}
					else
					{
						//Check and see where our shot *would* hit... if it's not close to the enemy (within 256?), then don't fire
					}
				}
			}
		}
	}
	else if (trap->InPVS(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin))
	{
#endif
		if (TIMER_Done(NPCS.NPC, "talkDebounce") && !Q_irand(0, 10))
		{
			if (NPCS.NPCInfo->enemyCheckDebounceTime < 8)
			{
				int speech = -1;
				switch (NPCS.NPCInfo->enemyCheckDebounceTime)
				{
				case 0:
				case 1:
				case 2:
					speech = EV_CHASE1 + NPCS.NPCInfo->enemyCheckDebounceTime;
					break;
				case 3:
				case 4:
				case 5:
					speech = EV_COVER1 + NPCS.NPCInfo->enemyCheckDebounceTime - 3;
					break;
				case 6:
				case 7:
					speech = EV_ESCAPING1 + NPCS.NPCInfo->enemyCheckDebounceTime - 6;
					break;
				default:;
				}
				NPCS.NPCInfo->enemyCheckDebounceTime++;
				if (speech != -1)
				{
					G_AddVoiceEvent(NPCS.NPC, speech, Q_irand(3000, 5000));
					TIMER_Set(NPCS.NPC, "talkDebounce", Q_irand(5000, 7000));
				}
			}
		}

		NPCS.NPCInfo->enemyLastSeenTime = level.time;

#ifdef SP_GAME
		const int hit = NPC_ShotEntity(NPCS.NPC->enemy, impactPos);
#else
		const int hit = NPC_ShotEntity(NPCS.NPC->enemy, impactPos4);
#endif
		const gentity_t* hitEnt = &g_entities[hit];
		if (hit == NPCS.NPC->enemy->s.number
			|| hitEnt && hitEnt->client && hitEnt->client->playerTeam == NPCS.NPC->client->enemyTeam
			|| hitEnt && hitEnt->takedamage)
		{
			//can hit enemy or will hit glass or other breakable, so shoot anyway
#ifdef SP_GAME
			enemyCS = qtrue;
		}
		else
		{
			faceEnemy = qtrue;
#else
			enemyCS4 = qtrue;
		}
		else
		{
			faceEnemy4 = qtrue;
#endif
			NPC_AimAdjust(-1); //adjust aim worse longer we cannot see enemy
		}
	}

#ifdef SP_GAME
	if (enemyLOS)
	{
		faceEnemy = qtrue;
#else
	if (enemyLOS4)
	{
		faceEnemy4 = qtrue;
#endif
	}
	else
	{
		if (!NPCS.NPCInfo->goalEntity)
		{
			NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
		}
		if (NPCS.NPCInfo->goalEntity == NPCS.NPC->enemy)
		{
			//for now, always chase the enemy
#ifdef SP_GAME
			AImove = qtrue;
		}
	}
	if (enemyCS)
	{
		shoot = qtrue;
#else
			move4 = qtrue;
		}
	}
	if (enemyCS4)
	{
		shoot4 = qtrue;
#endif
	}
	else
	{
		if (!NPCS.NPCInfo->goalEntity)
		{
			NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
		}
		if (NPCS.NPCInfo->goalEntity == NPCS.NPC->enemy)
		{
			//for now, always chase the enemy
#ifdef SP_GAME
			AImove = qtrue;
#else
			move4 = qtrue;
#endif
		}
	}

	//Check for movement to take care of
	GM_CheckMoveState();

	//See if we should override shooting decision with any special considerations
	GM_CheckFireState();

#ifdef SP_GAME
	if (NPCS.NPC->client->ps.weapon == WP_REPEATER && NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE && shoot && TIMER_Done(
		NPCS.NPC, "attackDelay"))
	{
#else
	if (NPCS.NPC->client->ps.weapon == WP_REPEATER && NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE && shoot4 && TIMER_Done(
		NPCS.NPC, "attackDelay"))
	{
#endif
		vec3_t muzzle = { 0 };
		vec3_t target = { 0 };
		vec3_t velocity = { 0, 0, 0 };
		vec3_t mins = { -REPEATER_ALT_SIZE, -REPEATER_ALT_SIZE, -REPEATER_ALT_SIZE }, maxs = {
				   REPEATER_ALT_SIZE,REPEATER_ALT_SIZE,REPEATER_ALT_SIZE
		};

		CalcEntitySpot(NPCS.NPC, SPOT_WEAPON, muzzle);

#ifdef SP_GAME
		VectorCopy(NPCS.NPC->enemy->SHR_currentOrigin, target);

		target[0] += Q_flrand(-5, 5) + crandoms() * (6 - NPCS.NPCInfo->currentAim) * 2;
		target[1] += Q_flrand(-5, 5) + crandoms() * (6 - NPCS.NPCInfo->currentAim) * 2;
		target[2] += Q_flrand(-5, 5) + crandoms() * (6 - NPCS.NPCInfo->currentAim) * 2;
#else
		VectorCopy(NPCS.NPC->enemy->r.currentOrigin, target);

		target[0] += flrand(-5, 5) + Q_flrand(-1.0f, 1.0f) * (6 - NPCS.NPCInfo->currentAim) * 2;
		target[1] += flrand(-5, 5) + Q_flrand(-1.0f, 1.0f) * (6 - NPCS.NPCInfo->currentAim) * 2;
		target[2] += flrand(-5, 5) + Q_flrand(-1.0f, 1.0f) * (6 - NPCS.NPCInfo->currentAim) * 2;
#endif

		//Find the desired angles
		const qboolean clearshot = WP_LobFire(NPCS.NPC, muzzle, target, mins, maxs, MASK_SHOT | CONTENTS_LIGHTSABER,
			velocity, qtrue, NPCS.NPC->s.number, NPCS.NPC->enemy->s.number,
			300, 1100, 1500, qtrue);
#ifdef SP_GAME
		if (VectorCompare(vec3_origin, velocity) || !clearshot && enemyLOS && enemyCS)
		{
			//no clear lob shot and no lob shot that will hit something breakable
			if (enemyLOS && enemyCS && TIMER_Done(NPCS.NPC, "noRapid"))
			{
#else
		if (VectorCompare(vec3_origin, velocity) || !clearshot && enemyLOS4 && enemyCS4)
		{
			//no clear lob shot and no lob shot that will hit something breakable
			if (enemyLOS4 && enemyCS4 && TIMER_Done(NPCS.NPC, "noRapid"))
			{
#endif
				//have a clear straight shot, so switch to primary
				NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
				NPCS.NPC->alt_fire = qfalse;
				NPC_ChangeWeapon(WP_REPEATER);
				//keep this weap for a bit
				TIMER_Set(NPCS.NPC, "noLob", Q_irand(500, 1000));
			}
			else
			{
#ifdef SP_GAME
				shoot = qfalse;
#else
				shoot4 = qfalse;
#endif
			}
		}
		else
		{
			vec3_t angles = { 0 };
			vectoangles(velocity, angles);

			NPCS.NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);
			NPCS.NPCInfo->desiredPitch = AngleNormalize360(angles[PITCH]);

			VectorCopy(velocity, NPCS.NPC->client->hiddenDir);
			NPCS.NPC->client->hiddenDist = VectorNormalize(NPCS.NPC->client->hiddenDir);
		}
	}
#ifdef SP_GAME
	else if (faceEnemy)
	{
#else
	else if (faceEnemy4)
	{
#endif
		//face the enemy
		NPC_FaceEnemy(qtrue);
	}

	if (!TIMER_Done(NPCS.NPC, "standTime"))
	{
#ifdef SP_GAME
		AImove = qfalse;
#else
		move4 = qfalse;
#endif
	}
	if (!(NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES))
	{
		//not supposed to chase my enemies
		if (NPCS.NPCInfo->goalEntity == NPCS.NPC->enemy)
		{
			//goal is my entity, so don't move
#ifdef SP_GAME
			AImove = qfalse;
		}
	}

	if (AImove && !NPCS.NPC->lockCount)
	{
#else
			move4 = qfalse;
		}
	}

	if (move4 && !NPCS.NPC->lockCount)
	{
#endif
		//move toward goal
		if (NPCS.NPCInfo->goalEntity
			&& NPCS.NPC->client->ps.legsAnim != BOTH_ALERT1
			&& NPCS.NPC->client->ps.legsAnim != BOTH_ATTACK2
			&& NPCS.NPC->client->ps.legsAnim != BOTH_ATTACK4
			&& NPCS.NPC->client->ps.legsAnim != BOTH_ATTACK5
			&& NPCS.NPC->client->ps.legsAnim != BOTH_ATTACK7)
		{
#ifdef SP_GAME
			AImove = GM_Move();
		}
		else
		{
			AImove = qfalse;
		}
	}

	if (!TIMER_Done(NPCS.NPC, "flee"))
	{
		//running away
		faceEnemy = qfalse;
	}

	//FIXME: check scf_face_move_dir here?

	if (!faceEnemy)
	{
		//we want to face in the dir we're running
		if (!AImove)
		{
#else
			move4 = GM_Move();
		}
		else
		{
			move4 = qfalse;
		}
	}

	if (!TIMER_Done(NPCS.NPC, "flee"))
	{
		//running away
		faceEnemy4 = qfalse;
	}

	//FIXME: check scf_face_move_dir here?

	if (!faceEnemy4)
	{
		//we want to face in the dir we're running
		if (!move4)
		{
#endif
			//if we haven't moved, we should look in the direction we last looked?
			VectorCopy(NPCS.NPC->client->ps.viewangles, NPCS.NPCInfo->lastPathAngles);
		}
#ifdef SP_GAME
		if (AImove)
		{
#else
		if (move4)
		{
#endif
			//don't run away and shoot
			NPCS.NPCInfo->desiredYaw = NPCS.NPCInfo->lastPathAngles[YAW];
			NPCS.NPCInfo->desiredPitch = 0;
#ifdef SP_GAME
			shoot = qfalse;
#else
			shoot4 = qfalse;
#endif
		}
	}
	NPC_UpdateAngles(qtrue, qtrue);

	if (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE)
	{
#ifdef SP_GAME
		shoot = qfalse;
#else
		shoot4 = qfalse;
#endif
	}

	if (NPCS.NPC->enemy && NPCS.NPC->enemy->enemy)
	{
#ifdef SP_GAME
		if (NPCS.NPC->enemy->s.weapon == WP_SABER && NPCS.NPC->enemy->enemy->s.weapon == WP_SABER)
		{
			//don't shoot at an enemy jedi who is fighting another jedi, for fear of injuring one or causing rogue blaster deflections (a la Obi Wan/Vader duel at end of ANH)
			shoot = qfalse;
		}
	}
	//FIXME: don't shoot right away!
	if (shoot)
	{
#else
		// (2026-12-20) as NPC_BSEmplaced: the enemy's enemy need not be a figure (server crash of 2026-12-20)
		if (NPCS.NPC->enemy->s.weapon == WP_SABER && NPCS.NPC->enemy->enemy->s.weapon == WP_SABER &&
			NPCS.NPC->enemy->enemy->client &&
			NPCS.NPC->enemy->enemy->client->playerTeam == NPCS.NPC->client->playerTeam)
		{
			//don't shoot at an enemy jedi who is fighting another jedi, for fear of injuring one or causing rogue blaster deflections (a la Obi Wan/Vader duel at end of ANH)
			shoot4 = qfalse;
		}
	}
	//FIXME: don't shoot right away!
	if (shoot4)
	{
#endif
		//try to shoot if it's time
		if (TIMER_Done(NPCS.NPC, "attackDelay"))
		{
			if (!(NPCS.NPCInfo->scriptFlags & SCF_FIRE_WEAPON)) // we've already fired, no need to do it again here
			{
				WeaponThink();
			}
		}
	}

	//also:
	if (NPCS.NPC->enemy && NPCS.NPC->enemy->s.weapon == WP_TURRET && !Q_stricmp("PAS", NPCS.NPC->enemy->classname)) // SJE: enemy can be NULL
	{
		//crush turrets
#ifdef SP_GAME
		if (G_BoundsOverlap(NPCS.NPC->SHR_absmin, NPCS.NPC->SHR_absmax, NPCS.NPC->enemy->SHR_absmin, NPCS.NPC->enemy->SHR_absmax))
		{
#else
		if (G_BoundsOverlap(NPCS.NPC->r.absmin, NPCS.NPC->r.absmax, NPCS.NPC->enemy->r.absmin,
			NPCS.NPC->enemy->r.absmax))
		{
#endif
			//have to do this test because placed turrets are not solid to NPCs (so they don't obstruct navigation)
			if (NPCS.NPC->client->ps.powerups[PW_GALAK_SHIELD] > 0)
			{
				NPCS.NPC->client->ps.powerups[PW_BATTLESUIT] = level.time + ARMOR_EFFECT_TIME;
#ifdef SP_GAME
				G_Damage(NPCS.NPC->enemy, NPCS.NPC, NPCS.NPC, NULL, NPCS.NPC->SHR_currentOrigin, 100, DAMAGE_NO_KNOCKBACK, MOD_ELECTROCUTE);
			}
			else
			{
				G_Damage(NPCS.NPC->enemy, NPCS.NPC, NPCS.NPC, NULL, NPCS.NPC->SHR_currentOrigin, 100, DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
#else
				G_Damage(NPCS.NPC->enemy, NPCS.NPC, NPCS.NPC, NULL, NPCS.NPC->r.currentOrigin, 100, DAMAGE_NO_KNOCKBACK,
					MOD_UNKNOWN);
			}
			else
			{
				G_Damage(NPCS.NPC->enemy, NPCS.NPC, NPCS.NPC, NULL, NPCS.NPC->r.currentOrigin, 100, DAMAGE_NO_KNOCKBACK,
					MOD_CRUSH);
#endif
			}
		}
	}
	else if (NPCS.NPCInfo->touchedByPlayer != NULL && NPCS.NPCInfo->touchedByPlayer == NPCS.NPC->enemy)
	{
		//touched enemy
		if (NPCS.NPC->client->ps.powerups[PW_GALAK_SHIELD] > 0)
		{
#ifndef SP_GAME
			//zap him!
			vec3_t smack_dir = { 0 };
#endif
			//zap him!
			//animate me
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_ATTACK6, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
			TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.SHR_torsoAnimTimer);
			TIMER_Set(NPCS.NPC, "standTime", NPCS.NPC->client->ps.SHR_legsAnimTimer);
#else
			TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.torsoTimer);
			TIMER_Set(NPCS.NPC, "standTime", NPCS.NPC->client->ps.legsTimer);
#endif
			//FIXME: debounce this?
			NPCS.NPCInfo->touchedByPlayer = NULL;
			//FIXME: some shield effect?
			NPCS.NPC->client->ps.powerups[PW_BATTLESUIT] = level.time + ARMOR_EFFECT_TIME;
#ifdef SP_GAME
			vec3_t smack_dir = { 0 };
			VectorSubtract(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, smack_dir);
#else
			VectorSubtract(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, smack_dir);
#endif
			smack_dir[2] += 30;
			VectorNormalize(smack_dir);
#ifdef SP_GAME
			G_Damage(NPCS.NPC->enemy, NPCS.NPC, NPCS.NPC, smack_dir, NPCS.NPC->SHR_currentOrigin, (SHR_SPSKILL + 1) * Q_irand(5, 10),
				DAMAGE_NO_KNOCKBACK, MOD_ELECTROCUTE);
			//throw them
			G_Throw(NPCS.NPC->enemy, smack_dir, 100);
			NPCS.NPC->enemy->s.powerups |= 1 << PW_SHOCKED;
			if (NPCS.NPC->enemy->client)
			{
				NPCS.NPC->enemy->client->ps.powerups[PW_SHOCKED] = level.time + 1000;
#else
			G_Damage(NPCS.NPC->enemy, NPCS.NPC, NPCS.NPC, smack_dir, NPCS.NPC->r.currentOrigin,
				(g_npcspskill.integer + 1) * Q_irand(5, 10), DAMAGE_NO_KNOCKBACK, MOD_ELECTROCUTE);
			//throw them
			G_Throw(NPCS.NPC->enemy, smack_dir, 100);
			if (NPCS.NPC->enemy->client)
			{
				NPCS.NPC->enemy->client->ps.electrifyTime = level.time + 1000;
#endif
			}
			//stop any attacks
			NPCS.ucmd.buttons = 0;
		}
	}

	if (NPCS.NPCInfo->movementSpeech < 3 && NPCS.NPCInfo->blockedSpeechDebounceTime <= level.time)
	{
		if (NPCS.NPC->enemy && NPCS.NPC->enemy->health > 0 && NPCS.NPC->enemy->painDebounceTime > level.time)
		{
			if (NPCS.NPC->enemy->health < 50 && NPCS.NPCInfo->movementSpeech == 2)
			{
				G_AddVoiceEvent(NPCS.NPC, EV_ANGER2, Q_irand(2000, 4000));
				NPCS.NPCInfo->movementSpeech = 3;
			}
			else if (NPCS.NPC->enemy->health < 75 && NPCS.NPCInfo->movementSpeech == 1)
			{
				G_AddVoiceEvent(NPCS.NPC, EV_ANGER1, Q_irand(2000, 4000));
				NPCS.NPCInfo->movementSpeech = 2;
			}
			else if (NPCS.NPC->enemy->health < 100 && NPCS.NPCInfo->movementSpeech == 0)
			{
				G_AddVoiceEvent(NPCS.NPC, EV_ANGER3, Q_irand(2000, 4000));
				NPCS.NPCInfo->movementSpeech = 1;
			}
		}
	}
}

void NPC_BSGM_Default(void)
{
	if (NPCS.NPCInfo->scriptFlags & SCF_FIRE_WEAPON)
	{
		WeaponThink();
	}

	if (NPCS.NPC->client->ps.stats[STAT_ARMOR] <= 0)
	{
		//armor gone
		if (!NPCS.NPCInfo->investigateDebounceTime)
		{
			//start regenerating the armor
#ifdef SP_GAME
			SHR_SetSurfaceOnOff(NPCS.NPC, "torso_shield_off", TURN_OFF);
#else
			NPC_SetSurfaceOnOff(NPCS.NPC, "torso_shield_off", TURN_OFF);
#endif
			NPCS.NPC->flags &= ~FL_SHIELDED; //no more reflections
#ifdef SP_GAME
			VectorSet(NPCS.NPC->SHR_mins, -20, -20, -24);
			VectorSet(NPCS.NPC->SHR_maxs, 20, 20, 64);
			NPCS.NPC->client->crouchheight = NPCS.NPC->client->standheight = 64;
#else
			VectorSet(NPCS.NPC->r.mins, -20, -20, -24);
			VectorSet(NPCS.NPC->r.maxs, 20, 20, 64);
			NPCS.NPC->client->ps.crouchheight = NPCS.NPC->client->ps.standheight = 64;
#endif
			if (NPCS.NPC->locationDamage[HL_GENERIC1] < GENERATOR_HEALTH)
			{
				//still have the generator bolt-on
				if (NPCS.NPCInfo->investigateCount < 12)
				{
					NPCS.NPCInfo->investigateCount++;
				}
				NPCS.NPCInfo->investigateDebounceTime = level.time + NPCS.NPCInfo->investigateCount * 5000;
			}
		}
		else if (NPCS.NPCInfo->investigateDebounceTime < level.time)
		{
			//armor regenerated, turn shield back on
			//do a trace and make sure we can turn this back on?
#ifdef SP_GAME
			trace_t tr = { qfalse };
			gi.trace(&tr, NPCS.NPC->SHR_currentOrigin, shieldMins, shieldMaxs, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->s.number, NPCS.NPC->clipmask,
				G2_NOCOLLIDE, 0);
			if (!tr.startsolid)
			{
				VectorCopy(shieldMins, NPCS.NPC->SHR_mins);
				VectorCopy(shieldMaxs, NPCS.NPC->SHR_maxs);
				NPCS.NPC->client->crouchheight = NPCS.NPC->client->standheight = shieldMaxs[2];
#else
			trace_t tr = { 0 };
			trap->Trace(&tr, NPCS.NPC->r.currentOrigin, shieldMins, shieldMaxs, NPCS.NPC->r.currentOrigin,
				NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
			if (!tr.startsolid)
			{
				VectorCopy(shieldMins, NPCS.NPC->r.mins);
				VectorCopy(shieldMaxs, NPCS.NPC->r.maxs);
				NPCS.NPC->client->ps.crouchheight = NPCS.NPC->client->ps.standheight = shieldMaxs[2];
#endif
				NPCS.NPC->client->ps.stats[STAT_ARMOR] = GALAK_SHIELD_HEALTH;
				NPCS.NPCInfo->investigateDebounceTime = 0;
				NPCS.NPC->flags |= FL_SHIELDED; //reflect normal shots
				NPCS.NPC->fx_time = level.time;
#ifdef SP_GAME
				SHR_SetSurfaceOnOff(NPCS.NPC, "torso_shield_off", TURN_ON);
#else
				NPC_SetSurfaceOnOff(NPCS.NPC, "torso_shield_off", TURN_ON);
#endif
			}
		}
	}
	if (NPCS.NPC->client->ps.stats[STAT_ARMOR] > 0)
	{
		//armor present
		NPCS.NPC->client->ps.powerups[PW_GALAK_SHIELD] = Q3_INFINITE; //temp, for effect
#ifdef SP_GAME
		SHR_SetSurfaceOnOff(NPCS.NPC, "torso_shield_off", TURN_ON);
	}
	else
	{
		SHR_SetSurfaceOnOff(NPCS.NPC, "torso_shield_off", TURN_OFF);
#else
		NPC_SetSurfaceOnOff(NPCS.NPC, "torso_shield_off", TURN_ON);
	}
	else
	{
		NPC_SetSurfaceOnOff(NPCS.NPC, "torso_shield_off", TURN_OFF);
#endif
	}

	if (!NPCS.NPC->enemy)
	{
		//don't have an enemy, look for one
		NPC_BSGM_Patrol();
	}
	else //if ( NPC->enemy )
	{
		//have an enemy
		NPC_BSGM_Attack();

		npc_check_speak(NPCS.NPC); // (SP)
	}
}
