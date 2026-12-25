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

#include "b_local.h"
#include "w_saber.h"
#include "ai_main.h"
#include "teams.h"
#include "g_public.h"
#include "anims.h"
#include <math.h>
#include "g_team.h"
#include "b_public.h"
#include "game/surfaceflags.h"
#include "bg_vehicles.h"
#include "bg_weapons.h"
#include <string.h>
#include "g_local.h"
#include "g_things.h"
#include <qcommon\q_platform.h>
#include <qcommon\q_shared.h>
#include <qcommon\q_math.h>
#include <assert.h>
#include <qcommon\q_color.h>
#include "bg_saga.h"
#include <qcommon\q_string.h>
#include "bg_public.h"

#define METROID_JUMP 1

//NEEDED FOR MIND-TRICK on NPCS=========================================================
extern void NPC_PlayConfusionSound(gentity_t* self);
extern void NPC_Jedi_PlayConfusionSound(const gentity_t* self);
extern void NPC_UseResponse(gentity_t* self, const gentity_t* user, qboolean useWhenDone);
//NEEDED FOR MIND-TRICK on NPCS=========================================================
extern void Jedi_Decloak(gentity_t* self);
extern qboolean WalkCheck(const gentity_t* self);
extern float manual_forceblocking(const gentity_t* defender);
extern qboolean PM_SaberInBrokenParry(int move);
extern qboolean BG_InSlowBounce(const playerState_t* ps);
extern qboolean PM_FaceProtectAnim(int anim);
extern void G_KnockOver(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_SaberInTransitionAny(int move);
extern qboolean PM_Saberinstab(int move);
extern qboolean PM_CrouchAnim(int anim);
extern qboolean PM_RestAnim(int anim);
extern void BG_ReduceSaberMishapLevel(playerState_t* ps);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
extern qboolean PM_SaberInParry(int move);
extern void PM_AddFatigue(playerState_t* ps, int fatigue);
extern void Boba_FlyStart(gentity_t* self);
extern qboolean in_camera;
extern qboolean PM_RunningAnim(int anim);
extern void g_reflect_missile_auto(const gentity_t* ent, gentity_t* missile, vec3_t forward);
extern void g_reflect_missile_bot(const gentity_t* ent, gentity_t* missile, vec3_t forward);
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern saberInfo_t* BG_MySaber(int clientNum, int saberNum);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern qboolean PM_SaberCanInterruptMove(int move, int anim);
extern void Boba_FireWristMissile(gentity_t* self, int whichMissile);
extern void Boba_EndWristMissile(const gentity_t* self, int which_missile);
extern qboolean PM_RollingAnim(int anim);
extern void Jedi_PlayBlockedPushSound(const gentity_t* self);
extern bot_state_t* botstates[MAX_CLIENTS];
extern void Touch_Button(gentity_t* ent, gentity_t* other, trace_t* trace);
extern void player_Freeze(const gentity_t* self);
extern void Player_CheckFreeze(const gentity_t* self);
extern qboolean manual_saberblocking(const gentity_t* defender);
extern qboolean PM_ForceUsingSaberAnim(int anim);
extern qboolean PM_SaberInSpecial(int move);
extern qboolean BG_SabersOff(const playerState_t* ps);
extern qboolean BG_FullBodyEmoteAnim(int anim);
extern qboolean BG_FullBodyCowerAnim(int anim);
extern qboolean BG_FullBodyCowerstartAnim(int anim);
extern qboolean BG_IsAlreadyinTauntAnim(int anim);
qboolean jedi_dodge_evasion(gentity_t* self, const gentity_t* shooter, trace_t* tr, int hit_loc);
extern qboolean PM_SaberInReturn(int move);
extern qboolean PM_SuperBreakLoseAnim(int anim);
extern qboolean PM_SuperBreakWinAnim(int anim);
extern qboolean PM_InWallHoldMove(int anim);
extern int PM_InGrappleMove(int anim);
extern void WP_BlockPointsDrain(const gentity_t* self, int fatigue);
extern void PM_AddBlockFatigue(playerState_t* ps, int fatigue);
extern void G_StasisMissile(gentity_t* ent, gentity_t* missile, vec3_t forward);
extern qboolean PM_InSlopeAnim(int anim);
extern qboolean PM_SaberInnonblockableAttack(int anim);
extern qboolean PM_InForceGetUp(const playerState_t* ps);
extern qboolean PM_KnockDownAnim(int anim);
extern qboolean PM_InGetUp(const playerState_t* ps);

void G_LetGoOfLedge(const gentity_t* ent)
{
	ent->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
	ent->client->ps.legsTimer = 0;
	ent->client->ps.torsoTimer = 0;
}

int speedLoopSound = 0;
int rageLoopSound = 0;
int protectLoopSound = 0;
int absorbLoopSound = 0;
int seeLoopSound = 0;
int ysalamiriLoopSound = 0;
int darkstasisLoopSound = 0;

#define FORCE_VELOCITY_DAMAGE 0

#define FORCE_SPEED_DURATION_FORCE_LEVEL_1 1500.0f
#define FORCE_SPEED_DURATION_FORCE_LEVEL_2 2000.0f
#define FORCE_SPEED_DURATION_FORCE_LEVEL_3 10000.0f

#define FORCE_RAGE_DURATION 10000.0f

int ForceShootDrain(gentity_t* self);

gentity_t* G_PreDefSound(vec3_t org, const int pdSound)
{
	gentity_t* te = G_TempEntity(org, EV_PREDEFSOUND);
	te->s.eventParm = pdSound;
	VectorCopy(org, te->s.origin);

	return te;
}

static qboolean CheckPushItem(const gentity_t* ent)
{
	if (!ent->item)
		return qfalse;

	if (ent->item->giType == IT_AMMO ||
		ent->item->giType == IT_HEALTH ||
		ent->item->giType == IT_ARMOR ||
		ent->item->giType == IT_HOLDABLE)
	{
		return qtrue; // these don't have placeholders
	}

	if (ent->item->giType == IT_WEAPON
		|| g_pushitems.integer == 2 && ent->item->giType == IT_TEAM || ent->item->giType == IT_POWERUP)
	{
		// check for if dropped item
		if (ent->r.svFlags & EF_DROPPEDWEAPON)
		{
			return qtrue; // these don't have placeholders
		}
		if (ent->flags & FL_DROPPED_ITEM)
		{
			return qtrue; // these don't have placeholders
		}
	}

	return qfalse;
}

const int forcePowerMinRank[NUM_FORCE_POWER_LEVELS][NUM_FORCE_POWERS] = //0 == neutral
{
	{
		999, //FP_HEAL,//instant
		999, //FP_LEVITATION,//hold/duration
		999, //FP_SPEED,//duration
		999, //FP_PUSH,//hold/duration
		999, //FP_PULL,//hold/duration
		999, //FP_TELEPATHY,//instant
		999, //FP_GRIP,//hold/duration
		999, //FP_LIGHTNING,//hold/duration
		999, //FP_RAGE,//duration
		999, //FP_PROTECT,//duration
		999, //FP_ABSORB,//duration
		999, //FP_TEAM_HEAL,//instant
		999, //FP_TEAM_FORCE,//instant
		999, //FP_DRAIN,//hold/duration
		999, //FP_SEE,//duration
		999, //FP_SABER_OFFENSE,
		999, //FP_SABER_DEFENSE,
		999, //FP_SABERTHROW,
		999, //FP_STASIS
		999, //FP_DESTRUCTION
		999, //FP_GRASP
		999, //FP_REPULSE
		999, //FP_LIGHTNING_STRIKE
		999, //FP_FEAR
		999, //FP_DEADLYSIGHT
		999, //FP_BLAST
		999, //FP_INSANITY
		999, //FP_BLINDING
		999, //FP_DARK_STASIS
		999 //FP_PROJECTION
		//NUM_FORCE_POWERS
	},
	{
		10, //FP_HEAL,//instant
		0, //FP_LEVITATION,//hold/duration
		0, //FP_SPEED,//duration
		0, //FP_PUSH,//hold/duration
		0, //FP_PULL,//hold/duration
		10, //FP_TELEPATHY,//instant
		15, //FP_GRIP,//hold/duration
		10, //FP_LIGHTNING,//hold/duration
		15, //FP_RAGE,//duration
		15, //FP_PROTECT,//duration
		15, //FP_ABSORB,//duration
		10, //FP_TEAM_HEAL,//instant
		10, //FP_TEAM_FORCE,//instant
		10, //FP_DRAIN,//hold/duration
		5, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		0, //FP_SABER_DEFENSE,
		0, //FP_SABERTHROW,
		10, //FP_STASIS
		15, //FP_DESTRUCTION
		15, //FP_GRASP
		10, //FP_REPULSE
		10, //FP_LIGHTNING_STRIKE
		15, //FP_FEAR
		15, //FP_DEADLYSIGHT
		10, //FP_BLAST
		15, //FP_INSANITY
		10, //FP_BLINDING
		10, //FP_DARK_STASIS
		5 //FP_PROJECTION
		//NUM_FORCE_POWERS
	},
	{
		10, //FP_HEAL,//instant
		0, //FP_LEVITATION,//hold/duration
		0, //FP_SPEED,//duration
		0, //FP_PUSH,//hold/duration
		0, //FP_PULL,//hold/duration
		10, //FP_TELEPATHY,//instant
		15, //FP_GRIP,//hold/duration
		10, //FP_LIGHTNING,//hold/duration
		15, //FP_RAGE,//duration
		15, //FP_PROTECT,//duration
		15, //FP_ABSORB,//duration
		10, //FP_TEAM_HEAL,//instant
		10, //FP_TEAM_FORCE,//instant
		10, //FP_DRAIN,//hold/duration
		5, //FP_SEE,//duration
		5, //FP_SABER_OFFENSE,
		5, //FP_SABER_DEFENSE,
		5, //FP_SABERTHROW,
		10, //FP_STASIS
		15, //FP_DESTRUCTION
		15, //FP_GRASP
		10, //FP_REPULSE
		10, //FP_LIGHTNING_STRIKE
		15, //FP_FEAR
		15, //FP_DEADLYSIGHT
		10, //FP_BLAST
		15, //FP_INSANITY
		10, //FP_BLINDING
		10, //FP_DARK_STASIS
		5 //FP_PROJECTION
		//NUM_FORCE_POWERS
	},
	{
		10, //FP_HEAL,//instant
		0, //FP_LEVITATION,//hold/duration
		0, //FP_SPEED,//duration
		0, //FP_PUSH,//hold/duration
		0, //FP_PULL,//hold/duration
		10, //FP_TELEPATHY,//instant
		15, //FP_GRIP,//hold/duration
		10, //FP_LIGHTNING,//hold/duration
		15, //FP_RAGE,//duration
		15, //FP_PROTECT,//duration
		15, //FP_ABSORB,//duration
		10, //FP_TEAM_HEAL,//instant
		10, //FP_TEAM_FORCE,//instant
		10, //FP_DRAIN,//hold/duration
		5, //FP_SEE,//duration
		10, //FP_SABER_OFFENSE,
		10, //FP_SABER_DEFENSE,
		10, //FP_SABERTHROW,
		10, //FP_STASIS
		15, //FP_DESTRUCTION
		15, //FP_GRASP
		10, //FP_REPULSE
		10, //FP_LIGHTNING_STRIKE
		15, //FP_FEAR
		15, //FP_DEADLYSIGHT
		10, //FP_BLAST
		15, //FP_INSANITY
		10, //FP_BLINDING
		10, //FP_DARK_STASIS
		5 //FP_PROJECTION
		//NUM_FORCE_POWERS
	}
};

const int mindTrickTime[NUM_FORCE_POWER_LEVELS] =
{
	0, //none
	5000,
	10000,
	15000
};

float forcePushCone[NUM_FORCE_POWER_LEVELS] =
{
	1.0f, //none
	1.0f,
	0.8f,
	0.6f
};

float forcePullCone[NUM_FORCE_POWER_LEVELS] =
{
	1.0f, //none
	1.0f,
	1.0f,
	0.8f
};

float forceSpeedValue[NUM_FORCE_POWER_LEVELS] =
{
	1.0f, //none
	0.75f,
	0.5f,
	0.25f
};

#define SK_DP_FORFORCE		.5f	//determines the number of DP points players get for each skill point dedicated to Force Powers.

#define SK_DP_FORMERC		1/6.0f	//determines the number of DP points get for each skill point dedicated to gunner/merc skills.

void DetermineDodgeMax(const gentity_t* ent)
{
	//sets the maximum number of dodge points this player should have.  This is based on their skill point allocation.
	int i = 0;
	int skillCount = 0;
	float dodgeMax = 0;

	assert(ent && ent->client);

	if (ent->client->ps.isJediMaster)
	{
		//jedi masters have much more DP and don't actually have skills.
		ent->client->ps.stats[STAT_MAX_DODGE] = 100;
		return;
	}
	if (ent->s.number < MAX_CLIENTS)
	{
		//players get a initial DP bonus.
		dodgeMax = 50;
	}

	//force powers
	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (ent->client->ps.fd.forcePowerLevel[i])
		{
			//has points in this skill
			for (skillCount = FORCE_LEVEL_1; skillCount <= ent->client->ps.fd.forcePowerLevel[i]; skillCount++)
			{
				dodgeMax += bgForcePowerCost[i][skillCount] * SK_DP_FORFORCE;
			}
		}
	}

	// Additional skills (SK_*) add nothing for now. The old code read their cost from
	// bgForcePowerCost[i + NUM_FORCE_POWERS], but that table only has NUM_FORCE_POWERS rows, so every
	// skill read garbage from past the end of the array (into bg_itemlist).
	// TODO: add a real skill cost table here if skills should raise max dodge
	// (styles SK_BLUESTYLE..SK_STAFFSTYLE used SK_DP_FORFORCE, the rest SK_DP_FORMERC).

	ent->client->ps.stats[STAT_MAX_DODGE] = (int)dodgeMax;
}

extern qboolean G_MissionJoinMenuLater(const gentity_t* ent); // g_ICARUScb.c
void WP_InitForcePowers(gentity_t* ent)
{
	int i = 0, last_fp_known = -1;
	qboolean warn_client = qfalse, did_event = qfalse;

	char userinfo[MAX_INFO_STRING] = { 0 }, forcePowers[FORCEPOWERS_MAX_LEN + 1] = { 0 }, readBuf[FORCEPOWERS_MAX_LEN + 1] = { 0 };

	// if server has no max rank, default to max (50)
	if (g_maxForceRank.integer <= 0 || g_maxForceRank.integer >= NUM_FORCE_MASTERY_LEVELS)
	{
		// prevent user from being dumb
		trap->Cvar_Set("g_maxForceRank", va("%i", FORCE_MASTERY_JEDI_MASTER));
		trap->Cvar_Update(&g_maxForceRank);
	}

	if (!ent || !ent->client)
		return;

	ent->client->ps.fd.saberAnimLevel = ent->client->sess.saberLevel;

	if (ent->client->ps.fd.saberAnimLevel < FORCE_LEVEL_1 || ent->client->ps.fd.saberAnimLevel > FORCE_LEVEL_3)
		ent->client->ps.fd.saberAnimLevel = FORCE_LEVEL_1;

	// so that the client configstring is already modified with this when we need it
	if (!speedLoopSound)
		speedLoopSound = G_SoundIndex("sound/weapons/force/speedloop.wav");
	if (!rageLoopSound)
		rageLoopSound = G_SoundIndex("sound/weapons/force/rageloop.wav");
	if (!darkstasisLoopSound)
		darkstasisLoopSound = G_SoundIndex("sound/weapons/force/Darkstasisloop.wav");
	if (!absorbLoopSound)
		absorbLoopSound = G_SoundIndex("sound/weapons/force/absorbloop.wav");
	if (!protectLoopSound)
		protectLoopSound = G_SoundIndex("sound/weapons/force/protectloop.wav");
	if (!seeLoopSound)
		seeLoopSound = G_SoundIndex("sound/weapons/force/seeloop.wav");
	if (!ysalamiriLoopSound)
		ysalamiriLoopSound = G_SoundIndex("sound/player/nullifyloop.wav");

	if (ent->s.eType == ET_NPC)
		return;

	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		ent->client->ps.fd.forcePowerLevel[i] = 0;
		ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
	}

	ent->client->ps.fd.forcePowerSelected = -1;
	ent->client->ps.fd.forceSide = 0;

	// if in siege, then use the powers for this class, and skip all this nonsense.
	if (level.gametype == GT_SIEGE && ent->client->siegeClass != -1)
	{
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			ent->client->ps.fd.forcePowerLevel[i] = bgSiegeClasses[ent->client->siegeClass].forcePowerLevels[i];
			if (!ent->client->ps.fd.forcePowerLevel[i])
				ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
			else
				ent->client->ps.fd.forcePowersKnown |= 1 << i;
		}

		// bring up the class selection menu
		if (!ent->client->sess.setForce)
			trap->SendServerCommand(ent - g_entities, "scl");
		ent->client->sess.setForce = qtrue;
		DetermineDodgeMax(ent);

		return;
	}

	//rwwFIXMEFIXME: Temp
	if (ent->s.eType == ET_NPC && ent->s.number >= MAX_CLIENTS)
		Q_strncpyz(userinfo, "forcepowers\\7-1-333003000313003120", sizeof userinfo);
	else
		trap->GetUserinfo(ent->s.number, userinfo, sizeof userinfo);

	Q_strncpyz(forcePowers, Info_ValueForKey(userinfo, "forcepowers"), sizeof forcePowers);

	if (strlen(forcePowers) < DEFAULT_FORCEPOWERS_LEN || strlen(forcePowers) > FORCEPOWERS_MAX_LEN)
	{
		Q_strncpyz(forcePowers, DEFAULT_FORCEPOWERS, sizeof forcePowers);
		trap->SendServerCommand(ent - g_entities,
			"print \"" S_COLOR_RED "Invalid forcepowers string, setting default\n\"");
	}

	//if it's a bot just copy the info directly from its personality
	if (ent->r.svFlags & SVF_BOT && botstates[ent->s.number])
		Q_strncpyz(forcePowers, botstates[ent->s.number]->forceinfo, sizeof forcePowers);

	if (g_forceBasedTeams.integer)
	{
		if (ent->client->sess.sessionTeam == TEAM_RED)
			warn_client = !BG_LegalizedForcePowers(forcePowers, sizeof forcePowers, g_maxForceRank.integer,
				HasSetSaberOnly(), FORCE_DARKSIDE, level.gametype,
				g_forcePowerDisable.integer);
		else if (ent->client->sess.sessionTeam == TEAM_BLUE)
			warn_client = !BG_LegalizedForcePowers(forcePowers, sizeof forcePowers, g_maxForceRank.integer,
				HasSetSaberOnly(), FORCE_LIGHTSIDE, level.gametype,
				g_forcePowerDisable.integer);
		else
			warn_client = !BG_LegalizedForcePowers(forcePowers, sizeof forcePowers, g_maxForceRank.integer,
				HasSetSaberOnly(), 0, level.gametype, g_forcePowerDisable.integer);
	}
	else
		warn_client = !BG_LegalizedForcePowers(forcePowers, sizeof forcePowers, g_maxForceRank.integer,
			HasSetSaberOnly(), 0, level.gametype, g_forcePowerDisable.integer);

	//rww - parse through the string manually and eat out all the appropriate data
	i = 0;
	int i_r = 0;
	while (forcePowers[i] && forcePowers[i] != '-')
	{
		readBuf[i_r] = forcePowers[i];
		i_r++;
		i++;
	}
	readBuf[i_r] = 0;
	//THE RANK
	ent->client->ps.fd.forceRank = atoi(readBuf);
	i++;

	i_r = 0;
	while (forcePowers[i] && forcePowers[i] != '-')
	{
		readBuf[i_r] = forcePowers[i];
		i_r++;
		i++;
	}
	readBuf[i_r] = 0;
	//THE SIDE
	ent->client->ps.fd.forceSide = atoi(readBuf);
	i++;

	if (level.gametype != GT_SIEGE && ent->r.svFlags & SVF_BOT && ent->client->ps.weapon == WP_SABER && botstates[ent
		->s.number])
	{
		// hmm..I'm going to cheat here.
		const int oldI = i;
		i_r = 0;

		while (forcePowers[i] && forcePowers[i] != '\n' && i_r < NUM_FORCE_POWERS)
		{
			if (ent->client->ps.fd.forceSide == FORCE_LIGHTSIDE)
			{
				if (i_r == FP_ABSORB)
				{
					forcePowers[i] = '3';
				}
				if (botstates[ent->s.number]->settings.skill >= 4)
				{
					// cheat and give them more stuff
					if (i_r == FP_HEAL)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_PROTECT)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_TELEPATHY)
					{
						forcePowers[i] = '3';
					}
				}
			}
			else if (ent->client->ps.fd.forceSide == FORCE_DARKSIDE)
			{
				if (botstates[ent->s.number]->settings.skill >= 4)
				{
					if (i_r == FP_GRIP)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_LIGHTNING)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_RAGE)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_DRAIN)
					{
						forcePowers[i] = '3';
					}
				}
			}

			if (i_r == FP_PUSH)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_PULL)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_SABER_DEFENSE)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_SPEED)
			{
				forcePowers[i] = '1';
			}

			i++;
			i_r++;
		}
		i = oldI;
	}
	else if (level.gametype != GT_SIEGE && level.gametype == GT_TEAM && ent->r.svFlags & SVF_BOT && ent->client->ps.
		weapon == WP_SABER && botstates[ent->s.number])
	{
		// hmm..I'm going to cheat here.
		const int oldI = i;
		i_r = 0;

		while (forcePowers[i] && forcePowers[i] != '\n' && i_r < NUM_FORCE_POWERS)
		{
			if (ent->client->ps.fd.forceSide == FORCE_LIGHTSIDE)
			{
				if (i_r == FP_ABSORB)
				{
					forcePowers[i] = '3';
				}
				if (botstates[ent->s.number]->settings.skill >= 4)
				{
					// cheat and give them more stuff
					if (i_r == FP_HEAL)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_PROTECT)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_TELEPATHY)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_TEAM_HEAL)
					{
						forcePowers[i] = '3';
					}
				}
			}
			else if (ent->client->ps.fd.forceSide == FORCE_DARKSIDE)
			{
				if (botstates[ent->s.number]->settings.skill >= 4)
				{
					if (i_r == FP_GRIP)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_LIGHTNING)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_RAGE)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_DRAIN)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_TEAM_FORCE)
					{
						forcePowers[i] = '3';
					}
				}
			}

			if (i_r == FP_PUSH)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_PULL)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_SABER_DEFENSE)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_SPEED)
			{
				forcePowers[i] = '1';
			}

			i++;
			i_r++;
		}
		i = oldI;
	}

	i_r = 0;
	while (forcePowers[i] && forcePowers[i] != '\n' &&
		i_r < NUM_FORCE_POWERS)
	{
		readBuf[0] = forcePowers[i];
		readBuf[1] = 0;

		ent->client->ps.fd.forcePowerLevel[i_r] = atoi(readBuf);
		if (ent->client->ps.fd.forcePowerLevel[i_r])
		{
			ent->client->ps.fd.forcePowersKnown |= 1 << i_r;
		}
		else
		{
			ent->client->ps.fd.forcePowersKnown &= ~(1 << i_r);
		}
		i++;
		i_r++;
	}
	//THE POWERS

	if (ent->s.eType != ET_NPC)
	{
		if (HasSetSaberOnly())
		{
			gentity_t* te = G_TempEntity(vec3_origin, EV_SET_FREE_SABER);
			te->r.svFlags |= SVF_BROADCAST;
			te->s.eventParm = 1;
		}
		else
		{
			gentity_t* te = G_TempEntity(vec3_origin, EV_SET_FREE_SABER);
			te->r.svFlags |= SVF_BROADCAST;
			te->s.eventParm = 0;
		}

		if (g_forcePowerDisable.integer)
		{
			gentity_t* te = G_TempEntity(vec3_origin, EV_SET_FORCE_DISABLE);
			te->r.svFlags |= SVF_BROADCAST;
			te->s.eventParm = 1;
		}
		else
		{
			gentity_t* te = G_TempEntity(vec3_origin, EV_SET_FORCE_DISABLE);
			te->r.svFlags |= SVF_BROADCAST;
			te->s.eventParm = 0;
		}
	}

	if (ent->s.eType == ET_NPC || ent->r.svFlags & SVF_BOT)
		ent->client->sess.setForce = qtrue;
	else if (level.gametype == GT_SIEGE)
	{
		if (!ent->client->sess.setForce)
		{
			ent->client->sess.setForce = qtrue;
			// bring up the class selection menu
			trap->SendServerCommand(ent - g_entities, "scl");
		}
	}
	else
	{
		// (Missions: a SOLO player is in the game at once, his join menu comes after the intro, 2026-12-24)
		if ((warn_client || !ent->client->sess.setForce)
			&& (ent->client->sess.sessionTeam == TEAM_SPECTATOR || !G_MissionJoinMenuLater(ent)))
		{
			// the client's rank is too high for the server and has been autocapped, so tell them
			if (level.gametype != GT_HOLOCRON && level.gametype != GT_JEDIMASTER)
			{
				did_event = qtrue;

				if (!(ent->r.svFlags & SVF_BOT) && ent->s.eType != ET_NPC)
				{
					if (!g_teamAutoJoin.integer)
					{
						// make them a spectator so they can set their powerups up without being bothered.
						ent->client->sess.sessionTeam = TEAM_SPECTATOR;
						ent->client->sess.spectatorState = SPECTATOR_FREE;
						ent->client->sess.spectatorClient = 0;

						// --- REQUIRED spectator reset to prevent out-of-bounds ---
						ent->client->ps.pm_type = PM_SPECTATOR;
						ent->client->ps.groundEntityNum = ENTITYNUM_NONE;

						VectorClear(ent->client->ps.velocity);
						ent->client->ps.pm_flags = 0;
						ent->client->ps.pm_time = 0;

						// Clear collision box
						VectorClear(ent->r.mins);
						VectorClear(ent->r.maxs);
						ent->r.contents = 0;

						// Safe spectator spawn
						VectorCopy(level.intermission_origin, ent->client->ps.origin);
						VectorCopy(level.intermission_angle, ent->client->ps.viewangles);

						// (2026-12-10: unlinked, as a spectator always is - SpectatorThink unlinks him every frame. Linked here,
						// with the box just cleared and r.currentOrigin not yet set, he stood in the world as a point at the
						// map's origin until his first frame: a mover there found him and, as his spawn spot was taken by
						// another player, crushed him - a player joining bespin_undercity died in the force powers menu)
						trap->UnlinkEntity((sharedEntity_t*)ent);
						// ----------------------------------------------------------

						ent->client->pers.teamState.state = TEAM_BEGIN;
						trap->SendServerCommand(ent - g_entities, "spc"); // Fire up the profile menu
					}
				}

				// event isn't very reliable, I made it a string. This way I can send it to just one client also,
				//	as opposed to making a broadcast event.
				trap->SendServerCommand(ent->s.number,
					va("nfr %i %i %i", g_maxForceRank.integer, 1, ent->client->sess.sessionTeam));
				// arg1 is new max rank, arg2 is non-0 if force menu should be shown, arg3 is the current team
			}
			ent->client->sess.setForce = qtrue;
		}

		if (!did_event)
			trap->SendServerCommand(ent->s.number,
				va("nfr %i %i %i", g_maxForceRank.integer, 0, ent->client->sess.sessionTeam));

		// the server has one or more force powers disabled and the client is using them in his config
	}

	// Missions (g_missionCharForce): a player has the force powers of the character he plays, as in SP - not his own
	// setup (g_client.c G_MissionCharacterForce)
	G_MissionCharacterForce(ent);

	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (ent->client->ps.fd.forcePowersKnown & 1 << i && !ent->client->ps.fd.forcePowerLevel[i])
			ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
		else if (i != FP_SABER_OFFENSE && i != FP_SABER_DEFENSE && i != FP_SABERTHROW)
			last_fp_known = i;
	}

	if (ent->client->ps.fd.forcePowersKnown & ent->client->sess.selectedFP)
		ent->client->ps.fd.forcePowerSelected = ent->client->sess.selectedFP;

	if (!(ent->client->ps.fd.forcePowersKnown & 1 << ent->client->ps.fd.forcePowerSelected))
	{
		if (last_fp_known != -1)
			ent->client->ps.fd.forcePowerSelected = last_fp_known;
		else
			ent->client->ps.fd.forcePowerSelected = 0;
	}

	for (/*i=0*/; i < NUM_FORCE_POWERS; i++)
		ent->client->ps.fd.forcePowerBaseLevel[i] = ent->client->ps.fd.forcePowerLevel[i];
	ent->client->ps.fd.forceUsingAdded = 0;
	DetermineDodgeMax(ent);
}

void WP_SpawnInitForcePowers(gentity_t* ent)
{
	ent->client->ps.saberAttackChainCount = MISHAPLEVEL_NONE;

	ent->client->ps.BlasterAttackChainCount = BLASTERMISHAPLEVEL_NONE;

	int i = 0;

	while (i < NUM_FORCE_POWERS)
	{
		if (ent->client->ps.fd.forcePowersActive & 1 << i)
		{
			WP_ForcePowerStop(ent, i);
		}

		i++;
	}

	ent->client->ps.fd.forceDeactivateAll = 0;

	ent->client->ps.fd.blockPoints = ent->client->ps.fd.blockPointsMax = BLOCK_POINTS_MAX;
	ent->client->ps.fd.forcePower = ent->client->ps.fd.forcePowerMax = FORCE_POWER_MAX;
	ent->client->ps.fd.forcePowerRegenDebounceTime = level.time;
	ent->client->ps.fd.BlockPointsRegenDebounceTime = level.time;
	ent->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;
	ent->client->ps.fd.forceMindtrickTargetIndex = 0;
	ent->client->ps.fd.forceMindtrickTargetIndex2 = 0;
	ent->client->ps.fd.forceMindtrickTargetIndex3 = 0;
	ent->client->ps.fd.forceMindtrickTargetIndex4 = 0;

	if (!ent->client->ps.fd.BlockPointRegenRate)
	{
		ent->client->ps.fd.BlockPointRegenRate = 100;
	}

	ent->client->ps.holocronBits = 0;

	i = 0;
	while (i < NUM_FORCE_POWERS)
	{
		ent->client->ps.holocronsCarried[i] = 0;
		i++;
	}

	if (level.gametype == GT_HOLOCRON)
	{
		i = 0;
		while (i < NUM_FORCE_POWERS)
		{
			ent->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_0;
			i++;
		}

		if (HasSetSaberOnly())
		{
			if (ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] < FORCE_LEVEL_1)
			{
				ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] = FORCE_LEVEL_1;
			}
			if (ent->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
			{
				ent->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = FORCE_LEVEL_1;
			}
		}
	}

	i = 0;

	while (i < NUM_FORCE_POWERS)
	{
		ent->client->ps.fd.forcePowerDebounce[i] = 0;
		ent->client->ps.fd.forcePowerDuration[i] = 0;

		i++;
	}

	ent->client->ps.fd.forceJumpZStart = 0;
	ent->client->ps.fd.forceJumpCharge = 0;
	ent->client->ps.fd.forceJumpSound = 0;
	ent->client->ps.fd.forceGripDamageDebounceTime = 0;
	ent->client->ps.fd.forceGripBeingGripped = 0;
	ent->client->ps.fd.forceGripCripple = 0;
	ent->client->ps.fd.forceGripUseTime = 0;
	ent->client->ps.fd.forceGripSoundTime = 0;
	ent->client->ps.fd.forceGripStarted = 0;
	ent->client->ps.fd.forceHealTime = 0;
	ent->client->ps.fd.forceHealAmount = 0;
	ent->client->ps.fd.forceRageRecoveryTime = 0;
	ent->client->ps.fd.forceSpeedRecoveryTime = 0;
	ent->client->ps.fd.forceDrainEntNum = ENTITYNUM_NONE;
	ent->client->ps.fd.forceDrainTime = 0;

	i = 0;
	while (i < NUM_FORCE_POWERS)
	{
		if (ent->client->ps.fd.forcePowersKnown & 1 << i &&
			!ent->client->ps.fd.forcePowerLevel[i])
		{
			//make sure all known powers are cleared if we have level 0 in them
			ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
		}

		i++;
	}

	if (level.gametype == GT_SIEGE &&
		ent->client->siegeClass != -1)
	{
		//Then use the powers for this class.
		i = 0;

		while (i < NUM_FORCE_POWERS)
		{
			ent->client->ps.fd.forcePowerLevel[i] = bgSiegeClasses[ent->client->siegeClass].forcePowerLevels[i];

			if (!ent->client->ps.fd.forcePowerLevel[i])
			{
				ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
			}
			else
			{
				ent->client->ps.fd.forcePowersKnown |= 1 << i;
			}
			i++;
		}
	}
}

static qboolean is_merc(const gentity_t* ent)
{
	if (!ent->client)
	{
		return qfalse;
	}

	if (ent->client->skillLevel[SK_JETPACK])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_PISTOL])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_BLASTER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_THERMAL])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_ROCKET])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_BACTA])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_FLAMETHROWER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_BOWCASTER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_FORCEFIELD])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_CLOAK])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_SEEKER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_SENTRY])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_DETPACK])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_REPEATER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_DISRUPTOR])
	{
		return qtrue;
	}

	return qfalse;
}

extern qboolean BG_InKnockDown(int anim); //bg_pmove.c

static qboolean WP_NPCNoForce(const gentity_t* ent, const forcePowers_t forcePower)
{
	if (!ent || !ent->NPC || ent->s.number < MAX_CLIENTS || !(ent->NPC->scriptFlags & SCF_NO_FORCE))
	{
		return qfalse;
	}
	switch (forcePower)
	{
	case FP_PUSH:
	case FP_PULL:
	case FP_STASIS:
		return in_camera ? qfalse : qtrue;
	case FP_LIGHTNING: // (2026-12-23) in a cutscene too, as SP's ForceLightningDamage: only his reaction is left out there
	case FP_GRIP:
	case FP_DRAIN:
	case FP_TELEPATHY:
	case FP_FEAR:
	case FP_DARK_STASIS:
	case FP_GRASP:
		return qtrue;
	default:
		return qfalse;
	}
}

extern qboolean WP_IsScriptInvisible(const gentity_t* ent); // w_saber.c
// as SP: may these droids' shield or closed shell keep the grip or the grasp out? Only when it reaches for them: one that is held
// already stays held (in SP it does not think meanwhile, so it raises no shield; here it does - 2026-12-25)
static qboolean WP_DroidShutOut(const gentity_t* attacker, const gentity_t* other, const forcePowers_t forcePower)
{
	if (!other->client || forcePower != FP_GRIP && forcePower != FP_GRASP)
	{
		return qfalse;
	}
	switch (other->client->NPC_class)
	{
	case CLASS_ASSASSIN_DROID:
		break;
	case CLASS_DROIDEKA:
	case CLASS_SENTRY:
	case CLASS_MARK2:
		if (other->health <= 0)
		{
			return qfalse; // (a wreck)
		}
		break;
	default:
		return qfalse;
	}
	if (!attacker || !attacker->client)
	{
		return qtrue;
	}
	if (forcePower == FP_GRASP)
	{
		return attacker->client->graspEntityNum != other->s.number + 1 && !G_ForceGraspable(attacker, other) ? qtrue : qfalse;
	}
	return !(attacker->client->ps.fd.forcePowersActive & 1 << FP_GRIP
		&& attacker->client->ps.fd.forceGripentity_num == other->s.number) && !G_ForceCrushable(attacker, other) ? qtrue : qfalse;
}

int ForcePowerUsableOn(const gentity_t* attacker, const gentity_t* other, const forcePowers_t forcePower)
{
	if (!other)                     // FIX 1: prevent NULL dereference
		return 0;

	if (WP_IsScriptInvisible(other))
		return 0; // (2026-12-22, as SP: hidden by a script, he is not there: no power works on him, no resisting either)

	if (WP_NPCNoForce(other, forcePower))
		return 0;

	if (other->client && other->client->NPC_class == CLASS_ASSASSIN_DROID && forcePower == FP_DRAIN)
		return 0; // (2026-12-23) as SP: he cannot be drained

	if (WP_DroidShutOut(attacker, other, forcePower))
		return 0; // (2026-12-25) as SP: a droid behind its shield or in its closed shell

	if (other->client && (other->client->repulseChargeStart || other->client->ps.fd.forcePowersActive & (1 << FP_DARK_STASIS | 1 << FP_PROJECTION)))
		return 0; // charging Force Repulse (2026-10-12), Dark Stasis (2026-10-27) or Force Projection (2026-11-09) active: no power works on him, DH

	if (other->client &&            // FIX 2: safe to dereference now
		(other->client->ps.inAirAnim ||
			other->client->ps.groundEntityNum == ENTITYNUM_NONE))
	{
		return 1;
	}

	if (other->client && BG_HasYsalamiri(level.gametype, &other->client->ps))
		return 0;

	if (attacker && attacker->client &&
		!BG_CanUseFPNow(level.gametype, &attacker->client->ps, level.time, forcePower))
		return 0;

	if (other->client &&
		is_merc(other) &&
		other->client->ps.fd.forcePowerLevel[FP_SEE] >= FORCE_LEVEL_1)
		return 1;

	if (attacker && attacker->client && attacker->client->ps.duelInProgress)
		return 0;

	if (other->client && other->client->ps.duelInProgress)
		return 0;

	if (other->client &&
		(other->client->ps.fd.saberAnimLevel == SS_DESANN || other->client->ps.fd.saberAnimLevel == SS_BLASTER) && // SS_BLASTER (2026-10-14)
		other->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
		return 0;

	if (forcePower == FP_TELEPATHY && other->client)
	{
		switch (other->client->ps.fd.forcePowerLevel[FP_ABSORB])
		{
		case FORCE_LEVEL_5:
		case FORCE_LEVEL_4:
		case FORCE_LEVEL_3:
			return 0;

		case FORCE_LEVEL_2:
			if (!WalkCheck(other) && PM_RunningAnim(other->client->ps.legsAnim))
				return 0;
			break;

		case FORCE_LEVEL_1:
			if (!WalkCheck(other))
				return 0;
			break;

		default:
			break;
		}
	}
	else if (forcePower == FP_GRIP && other->client)
	{
		switch (other->client->ps.fd.forcePowerLevel[FP_ABSORB])
		{
		case FORCE_LEVEL_1:
			if (!WalkCheck(other))
				return 1;
			break;

		case FORCE_LEVEL_2:
			if (other->client->ps.inAirAnim ||
				other->client->ps.groundEntityNum == ENTITYNUM_NONE)
				return 1;
			break;

		case FORCE_LEVEL_3:
		case FORCE_LEVEL_4:
		case FORCE_LEVEL_5:
			return 0;

		default:
			return 1;
		}
	}

	if (other->client && forcePower == FP_PUSH)
	{
		if (other->client->ps.stats[STAT_HEALTH] <= 0 ||
			other->client->ps.eFlags & EF_DEAD)
			return 0;
	}
	else if (other->client && forcePower == FP_PULL)
	{
		if (g_AllowKnockDownPull.integer == 0 &&
			BG_InKnockDown(other->client->ps.legsAnim))
			return 0;

		if (other->client->ps.stats[STAT_HEALTH] <= 0 ||
			other->client->ps.eFlags & EF_DEAD)
			return 0;
	}

	if (other->client &&
		other->s.eType == ET_NPC &&
		other->s.NPC_class == CLASS_VEHICLE)
	{
		if (forcePower == FP_LIGHTNING)
			return 1;
		return 0;
	}

	if (other->client &&
		other->s.eType == ET_NPC &&
		level.gametype == GT_SIEGE)
	{
		return 0;
	}

	return 1;
}

qboolean WP_ForcePowerAvailable(const gentity_t* self, const forcePowers_t forcePower, const int overrideAmt)
{
	const int drain = overrideAmt
		? overrideAmt
		: forcePowerNeeded[self->client->ps.fd.forcePowerLevel[forcePower]][forcePower];

	if (self->client->ps.fd.forcePowersActive & 1 << forcePower)
	{
		//we're probably going to deactivate it..
		return qtrue;
	}
	if (forcePower == FP_LEVITATION)
	{
		return qtrue;
	}
	if (!drain)
	{
		return qtrue;
	}
	if ((forcePower == FP_DRAIN || forcePower == FP_LIGHTNING) &&
		self->client->ps.fd.forcePower >= 25)
	{
		//it's ok then, drain/lightning are actually duration
		return qtrue;
	}
	if (self->client->ps.fd.forcePower < drain)
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean class_is_gunner(const gentity_t* self)
{
	switch (self->client->ps.weapon)
	{
	case WP_NOGHRI_STICK:
	case WP_TUSKEN_RIFLE:
	case WP_STUN_BATON:
	case WP_BRYAR_PISTOL:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_CONCUSSION:
	case WP_DROIDEKA:
	case WP_EMPLACED_GUN:
	case WP_TURRET:
		// Is Gunner...
		return qtrue;
	default:
		// NOT Gunner...
		break;
	}

	return qfalse;
}

extern qboolean G_MissionStoryGear(void);

qboolean WP_ForcePowerUsable(const gentity_t* self, const forcePowers_t forcePower)
{
	if (BG_HasYsalamiri(level.gametype, &self->client->ps))
	{
		return qfalse;
	}

	if (self->health <= 0 || self->client->ps.stats[STAT_HEALTH] <= 0 ||
		self->client->ps.eFlags & EF_DEAD)
	{
		return qfalse;
	}

	if (self->client->ps.pm_flags & PMF_FOLLOW)
	{
		//specs can't use powers through people
		return qfalse;
	}
	if (self->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return qfalse;
	}
	if (self->client->tempSpectate >= level.time)
	{
		return qfalse;
	}

	if (!BG_CanUseFPNow(level.gametype, &self->client->ps, level.time, forcePower))
	{
		return qfalse;
	}

	if (!(self->client->ps.fd.forcePowersKnown & 1 << forcePower))
	{
		//don't know this power
		return qfalse;
	}

	if (self->flags & FL_LOCK_PLAYER_WEAPONS && self->s.number < MAX_CLIENTS)
	{
		// Missions, g_missionStoryGear 1: his weapons locked by a script lock his force powers too, as SP
		// (WP_ForcePowerUsable there: "this locked weapons check also includes force powers")
		if (G_MissionStoryGear())
		{
			return qfalse;
		}
	}

	if (self->client->ps.fd.forcePowersActive & 1 << forcePower)
	{
		//already using this power
		if (forcePower != FP_LEVITATION)
		{
			return qfalse;
		}
	}

	if (forcePower == FP_LEVITATION && self->client->fjDidJump)
	{
		return qfalse;
	}

	if (!self->client->ps.fd.forcePowerLevel[forcePower])
	{
		return qfalse;
	}

	if (self->client->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		//no offensive force powers when stuck to wall
		switch (forcePower)
		{
		case FP_GRIP:
		case FP_LIGHTNING:
		case FP_DRAIN:
		case FP_SABER_OFFENSE:
		case FP_SABER_DEFENSE:
		case FP_SABERTHROW:
			return qfalse;
		default:
			break;
		}
	}

	if (!self->client->ps.saberHolstered)
	{
		if (self->client->saber[0].saberFlags & SFL_TWO_HANDED)
		{
			if (g_saberRestrictForce.integer)
			{
				switch (forcePower)
				{
				case FP_PUSH:
				case FP_PULL:
				case FP_TELEPATHY:
				case FP_GRIP:
				case FP_LIGHTNING:
				case FP_DRAIN:
					return qfalse;
				default:
					break;
				}
			}
		}

		if (self->client->saber[0].saberFlags & SFL_TWO_HANDED
			|| self->client->saber[0].model[0])
		{
			//this saber requires the use of two hands OR our other hand is using an active saber too
			if (self->client->saber[0].forceRestrictions & 1 << forcePower)
			{
				//this power is verboten when using this saber
				return qfalse;
			}
		}

		if (self->client->saber[0].model[0])
		{
			//both sabers on
			if (g_saberRestrictForce.integer)
			{
				switch (forcePower)
				{
				case FP_PUSH:
				case FP_PULL:
				case FP_TELEPATHY:
				case FP_GRIP:
				case FP_LIGHTNING:
				case FP_DRAIN:
					return qfalse;
				default:
					break;
				}
			}
			if (self->client->saber[1].forceRestrictions & 1 << forcePower)
			{
				//this power is verboten when using this saber
				return qfalse;
			}
		}
	}
	return WP_ForcePowerAvailable(self, forcePower, 0); // OVERRIDEFIXME
}

int wp_absorb_conversion(const gentity_t* attacked, const int atd_abs_level, const int at_power,
	const int at_power_level, const int at_force_spent)
{
	if (at_power != FP_LIGHTNING && // as SP's WP_AbsorbConversion and base JKA MP (DH 2026-12-12)
		at_power != FP_DRAIN &&
		at_power != FP_GRIP &&
		at_power != FP_PUSH &&
		at_power != FP_PULL)
	{
		//Only these powers can be absorbed
		return -1;
	}

	if (!atd_abs_level)
	{
		//looks like attacker doesn't have any absorb power
		return -1;
	}

	if (!(attacked->client->ps.fd.forcePowersActive & 1 << FP_ABSORB))
	{
		//absorb is not active
		return -1;
	}

	//Subtract absorb power level from the offensive force power
	int get_level = at_power_level;
	get_level -= atd_abs_level;

	if (get_level < 0)
	{
		get_level = 0;
	}

	//let the attacker absorb an amount of force used in this attack based on his level of absorb
	int add_tot = at_force_spent / 3 * attacked->client->ps.fd.forcePowerLevel[FP_ABSORB];

	if (add_tot < 1 && at_force_spent >= 1)
	{
		add_tot = 1;
	}
	attacked->client->ps.fd.forcePower += add_tot;
	if (attacked->client->ps.fd.forcePower > attacked->client->ps.fd.forcePowerMax)
	{
		attacked->client->ps.fd.forcePower = attacked->client->ps.fd.forcePowerMax;
	}

	//play sound indicating that attack was absorbed
	if (attacked->client->forcePowerSoundDebounce < level.time)
	{
		gentity_t* ab_sound = G_PreDefSound(attacked->client->ps.origin, PDSOUND_ABSORBHIT);
		ab_sound->s.trickedentindex = attacked->s.number;

		attacked->client->forcePowerSoundDebounce = level.time + 400;
	}

	return get_level;
}

void WP_ForcePowerRegenerate(const gentity_t* self, const int override_amt)
{
	//called on a regular interval to regenerate force power.
	if (!self->client)
	{
		return;
	}

	if (override_amt)
	{
		//custom regen amount
		self->client->ps.fd.forcePower += override_amt;
	}
	else
	{
		//otherwise, just 1
		self->client->ps.fd.forcePower++;
	}

	if (self->client->ps.fd.forcePower > self->client->ps.fd.forcePowerMax)
	{
		//cap it off at the max (default 100)
		self->client->ps.fd.forcePower = self->client->ps.fd.forcePowerMax;
	}
}

void WP_BlockPointsRegenerate(const gentity_t* self, const int override_amt)
{
	const qboolean is_holding_block_button = ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;
	//Normal Blocking

	if (self->flags & FL_BLOCKPOINTMODE)
	{// script SET_ENDLESS_BP (SP): whenever points would come back, all of them do
		self->client->ps.fd.blockPoints = BLOCK_POINTS_MAX;
	}
	else if (!is_holding_block_button)
	{
		if (self->client->ps.fd.blockPoints < BLOCK_POINTS_MAX)
		{
			if (override_amt)
			{
				self->client->ps.fd.blockPoints += override_amt;
			}
			else
			{
				self->client->ps.fd.blockPoints++;
			}
			if (self->client->ps.fd.blockPoints > BLOCK_POINTS_MAX)
			{
				self->client->ps.fd.blockPoints = BLOCK_POINTS_MAX;
			}
		}
	}
}

void WP_BlockPointsRegenerate_over_ride(const gentity_t* self, const int override_amt)
{
	if (self->flags & FL_BLOCKPOINTMODE)
	{// script SET_ENDLESS_BP (SP)
		self->client->ps.fd.blockPoints = BLOCK_POINTS_MAX;
	}
	else if (self->client->ps.fd.blockPoints < BLOCK_POINTS_MAX)
	{
		if (override_amt)
		{
			self->client->ps.fd.blockPoints += override_amt;
		}
		else
		{
			self->client->ps.fd.blockPoints++;
		}
		if (self->client->ps.fd.blockPoints > BLOCK_POINTS_MAX)
		{
			self->client->ps.fd.blockPoints = BLOCK_POINTS_MAX;
		}
	}
}

void WP_ForcePowerStart(const gentity_t* self, const forcePowers_t forcePower, int overrideAmt)
{
	//activate the given force power
	int duration = 0;
	qboolean hearable = qfalse;
	float hearDist = 0;

	if (!WP_ForcePowerAvailable(self, forcePower, overrideAmt))
	{
		return;
	}

	//hearable and hearDist are merely for the benefit of bots, and not related to if a sound is actually played.
	//If duration is set, the force power will assume to be timer-based.
	switch ((int)forcePower)
	{
	case FP_HEAL:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_LEVITATION:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_SPEED:
		hearable = qtrue;
		hearDist = 256;
		if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_1)
		{
			duration = FORCE_SPEED_DURATION_FORCE_LEVEL_1;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_2)
		{
			duration = FORCE_SPEED_DURATION_FORCE_LEVEL_2;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_3)
		{
			duration = FORCE_SPEED_DURATION_FORCE_LEVEL_3;
		}
		else //shouldn't get here
		{
			break;
		}

		if (overrideAmt)
		{
			duration = overrideAmt;
		}

		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_PUSH:
		hearable = qtrue;
		hearDist = 256;
		break;
	case FP_PULL:
		hearable = qtrue;
		hearDist = 256;
		break;
	case FP_TELEPATHY:
		hearable = qtrue;
		hearDist = 256;
		if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_1)
		{
			duration = 20000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_2)
		{
			duration = 25000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_3)
		{
			duration = 30000;
		}
		else //shouldn't get here
		{
			break;
		}

		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_GRIP:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		self->client->ps.powerups[PW_DISINT_4] = level.time + 60000;
		break;
	case FP_LIGHTNING:
		hearable = qtrue;
		hearDist = 512;
		duration = overrideAmt;
		overrideAmt = 0;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		self->client->ps.activeForcePass = self->client->ps.fd.forcePowerLevel[FP_LIGHTNING];
		break;
	case FP_RAGE:
		hearable = qtrue;
		hearDist = 256;
		if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_1)
		{
			duration = 8000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_2)
		{
			duration = 14000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_3)
		{
			duration = 20000;
		}
		else //shouldn't get here
		{
			break;
		}

		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_PROTECT:
		hearable = qtrue;
		hearDist = 256;
		duration = 20000;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_ABSORB:
		hearable = qtrue;
		hearDist = 256;
		duration = 20000;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_TEAM_HEAL:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_TEAM_FORCE:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_DRAIN:
		hearable = qtrue;
		hearDist = 256;
		duration = overrideAmt;
		overrideAmt = 0;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_SEE:
		hearable = qtrue;
		hearDist = 256;
		if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_1)
		{
			duration = 10000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_2)
		{
			duration = 20000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_3)
		{
			duration = 30000;
		}
		else //shouldn't get here
		{
			break;
		}

		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_SABER_OFFENSE:
		break;
	case FP_SABER_DEFENSE:
		break;
	case FP_SABERTHROW:
		break;
	case FP_GRASP:
	case FP_REPULSE:
		// held powers (the ported SP powers): run while the force key is held
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_DEADLYSIGHT:
		hearable = qtrue;
		hearDist = 256;
		duration = 1000 * self->client->ps.fd.forcePowerLevel[forcePower];
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_DARK_STASIS:
		// on as long as its victims are held (sjeDarkStasisTime): the caster's red screen (cgame)
		hearable = qtrue;
		hearDist = 512;
		duration = 1000 + 1000 * Com_Clampi(0, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[forcePower]);
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_PROJECTION:
		// the caster is untouchable while his copy fights (ForceProjection)
		hearable = qtrue;
		hearDist = 512;
		duration = 2500 + 2500 * Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[forcePower]); // 5 / 7.5 / 10 s (SP 10 / 15 / 20)
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_STASIS:
	case FP_DESTRUCTION:
	case FP_LIGHTNING_STRIKE:
	case FP_FEAR:
	case FP_BLAST:
	case FP_INSANITY:
	case FP_BLINDING:
		hearable = qtrue;
		hearDist = 512;
		break;
	default:
		break;
	}

	if (duration)
	{
		self->client->ps.fd.forcePowerDuration[forcePower] = level.time + duration;
	}
	else
	{
		self->client->ps.fd.forcePowerDuration[forcePower] = 0;
	}

	if (hearable)
	{
		self->client->ps.otherSoundLen = hearDist;
		self->client->ps.otherSoundTime = level.time + 100;
	}

	self->client->ps.fd.forcePowerDebounce[forcePower] = 0;

	if ((int)forcePower == FP_SPEED && self->client->ps.fd.forcePowerLevel[FP_SPEED] > FORCE_LEVEL_2)
	{
		// The same as SP: remember when force speed 3 started, a force long leap must start within 500ms of it
		// (bg_pmove.c). Sent to the client too (msg.cpp), so the leap is predicted.
		self->client->ps.fd.forcePowerDebounce[FP_SPEED] = level.time;
	}

	if ((int)forcePower == FP_SPEED && overrideAmt)
	{
		WP_ForcePowerDrain(&self->client->ps, forcePower, overrideAmt * 0.025);
	}
	else if ((int)forcePower != FP_GRIP && (int)forcePower != FP_DRAIN)
	{
		//grip and drain drain as damage is done
		WP_ForcePowerDrain(&self->client->ps, forcePower, overrideAmt);
	}
}

void ForceHeal(gentity_t* self)
{
	if (self->health <= 0 || self->client->ps.stats[STAT_MAX_HEALTH] <= self->health)
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_HEAL))
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (self->painDebounceTime > level.time ||
		(self->client->ps.weaponTime &&
			self->client->ps.weapon != WP_NONE &&
			self->client->ps.saberHolstered != 2))
	{
		return;
	}

	if (self->client->ps.saberLockTime > level.time)
	{
		return;
	}

	if (self->health >= self->client->ps.stats[STAT_MAX_HEALTH])
	{
		if (self->client->ps.stats[STAT_ARMOR] < 100)
		{
			self->client->ps.stats[STAT_ARMOR] += 25;

			if (self->client->ps.stats[STAT_ARMOR] > 100)
			{
				self->client->ps.stats[STAT_ARMOR] = 100;
			}

			WP_ForcePowerDrain(&self->client->ps, FP_HEAL, 0);
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/player/pickupshield.wav"));
		}
		return;
	}

	// ------------------------------------------------------------
	// HEAL AMOUNT
	// ------------------------------------------------------------
	if (self->client->ps.fd.forcePowerLevel[FP_HEAL] == FORCE_LEVEL_3)
	{
		self->health += 25;
		if (self->health > self->client->ps.stats[STAT_MAX_HEALTH])
			self->health = self->client->ps.stats[STAT_MAX_HEALTH];

		WP_ForcePowerDrain(&self->client->ps, FP_HEAL, 0);
	}
	else if (self->client->ps.fd.forcePowerLevel[FP_HEAL] == FORCE_LEVEL_2)
	{
		self->health += 10;
		if (self->health > self->client->ps.stats[STAT_MAX_HEALTH])
			self->health = self->client->ps.stats[STAT_MAX_HEALTH];

		WP_ForcePowerDrain(&self->client->ps, FP_HEAL, 0);
	}
	else
	{
		self->health += 5;
		if (self->health > self->client->ps.stats[STAT_MAX_HEALTH])
			self->health = self->client->ps.stats[STAT_MAX_HEALTH];

		WP_ForcePowerDrain(&self->client->ps, FP_HEAL, 0);
	}

	// ------------------------------------------------------------
	// BOT: Change saber style after healing
	// ------------------------------------------------------------
	if (self->r.svFlags & SVF_BOT)
	{
		playerState_t* ps = &self->client->ps;

		// Only switch if saber is active
		if (ps->weapon == WP_SABER && ps->saberHolstered == 0)
		{
			// Cooldown so bots don't spam-switch
			if (level.time > self->client->botLastStyleSwitch + 1500)
			{
				// 40% chance to switch stance after healing
				if (Q_irand(0, 100) < 40)
				{
					Cmd_SaberAttackCycle_f(self);
				}

				self->client->botLastStyleSwitch = level.time;
			}
		}
	}

	// ------------------------------------------------------------
	// ANIMATION & FX
	// ------------------------------------------------------------
	if (self->client->ps.fd.forcePowerLevel[FP_HEAL] < FORCE_LEVEL_2
		&& (self->client->NPC_class == CLASS_VADER || self->client->NPC_class == CLASS_DESANN
			|| self->s.eType != ET_NPC && (self->client->pers.botclass == BCLASS_VADER
				|| self->client->pers.botclass == BCLASS_DESANN)))
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_FORCEHEAL_QUICK,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
		self->client->ps.saberBlocked = BLOCKED_NONE;
	}
	else if (self->client->ps.fd.forcePowerLevel[FP_HEAL] < FORCE_LEVEL_2)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_FORCEHEAL_START,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
		self->client->ps.saberBlocked = BLOCKED_NONE;
	}
	else
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_FORCE_ABSORB,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
		self->client->ps.saberBlocked = BLOCKED_NONE;
	}

	G_Sound(self, CHAN_ITEM, G_SoundIndex("sound/weapons/force/heal.wav"));
	G_PlayBoltedEffect(G_EffectIndex("force/heal2.efx"), self, "thoracic");
}

static void wp_add_to_client_bitflags(gentity_t* ent, const int entNum)
{
	if (!ent)
	{
		return;
	}

	if (entNum > 47)
	{
		ent->s.trickedentindex4 |= (1 << (entNum - 48));
	}
	else if (entNum > 31)
	{
		ent->s.trickedentindex3 |= (1 << (entNum - 32));
	}
	else if (entNum > 15)
	{
		ent->s.trickedentindex2 |= (1 << (entNum - 16));
	}
	else
	{
		ent->s.trickedentindex |= (1 << entNum);
	}
}

void ForceTeamHeal(const gentity_t* self)
{
	float radius = 256;
	int i = 0;
	int numpl = 0;
	int pl[MAX_CLIENTS] = { 0 };
	int healthadd = 0;
	gentity_t* te = NULL;

	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_TEAM_HEAL))
	{
		return;
	}

	if (self->client->ps.fd.forcePowerDebounce[FP_TEAM_HEAL] >= level.time)
	{
		return;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_TEAM_HEAL] == FORCE_LEVEL_2)
	{
		radius *= 1.5;
	}
	if (self->client->ps.fd.forcePowerLevel[FP_TEAM_HEAL] == FORCE_LEVEL_3)
	{
		radius *= 2;
	}

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && self != ent && OnSameTeam(self, ent) && ent->client->ps.stats[STAT_HEALTH] < ent->
			client->ps.stats[STAT_MAX_HEALTH] && ent->client->ps.stats[STAT_HEALTH] > 0 && ForcePowerUsableOn(
				self, ent, FP_TEAM_HEAL) &&
			trap->InPVS(self->client->ps.origin, ent->client->ps.origin))
		{
			vec3_t a = { 0 };
			VectorSubtract(self->client->ps.origin, ent->client->ps.origin, a);

			if (VectorLength(a) <= radius)
			{
				pl[numpl] = i;
				numpl++;
			}
		}

		i++;
	}

	if (numpl < 1)
	{
		return;
	}

	if (numpl == 1)
	{
		healthadd = 50;
	}
	else if (numpl == 2)
	{
		healthadd = 33;
	}
	else
	{
		healthadd = 25;
	}

	self->client->ps.fd.forcePowerDebounce[FP_TEAM_HEAL] = level.time + 2000;
	i = 0;

	while (i < numpl)
	{
		if (g_entities[pl[i]].client->ps.stats[STAT_HEALTH] > 0 &&
			g_entities[pl[i]].health > 0)
		{
			g_entities[pl[i]].client->ps.stats[STAT_HEALTH] += healthadd;
			if (g_entities[pl[i]].client->ps.stats[STAT_HEALTH] > g_entities[pl[i]].client->ps.stats[STAT_MAX_HEALTH])
			{
				g_entities[pl[i]].client->ps.stats[STAT_HEALTH] = g_entities[pl[i]].client->ps.stats[STAT_MAX_HEALTH];
			}

			g_entities[pl[i]].health = g_entities[pl[i]].client->ps.stats[STAT_HEALTH];

			//At this point we know we got one, so add him into the collective event client bitflag
			if (!te)
			{
				te = G_TempEntity(self->client->ps.origin, EV_TEAM_POWER);
				te->s.eventParm = 1; //eventParm 1 is heal, eventParm 2 is force regen

				//since we had an extra check above, do the drain now because we got at least one guy
				WP_ForcePowerDrain(&self->client->ps, FP_TEAM_HEAL,
					forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_TEAM_HEAL]][FP_TEAM_HEAL]);
			}

			wp_add_to_client_bitflags(te, pl[i]);
			//Now cramming it all into one event.. doing this many g_sound events at once was a Bad Thing.
		}
		i++;
	}
}

void ForceTeamForceReplenish(const gentity_t* self)
{
	float radius = 256;
	int i = 0;
	int numpl = 0;
	int pl[MAX_CLIENTS] = { 0 };
	int poweradd = 0;
	gentity_t* te = NULL;

	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_TEAM_FORCE))
	{
		return;
	}

	if (self->client->ps.fd.forcePowerDebounce[FP_TEAM_FORCE] >= level.time)
	{
		return;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_TEAM_FORCE] == FORCE_LEVEL_2)
	{
		radius *= 1.5;
	}
	if (self->client->ps.fd.forcePowerLevel[FP_TEAM_FORCE] == FORCE_LEVEL_3)
	{
		radius *= 2;
	}

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && self != ent && OnSameTeam(self, ent) && ent->client->ps.fd.forcePower < 100 &&
			ForcePowerUsableOn(self, ent, FP_TEAM_FORCE) &&
			trap->InPVS(self->client->ps.origin, ent->client->ps.origin))
		{
			vec3_t a = { 0 };
			VectorSubtract(self->client->ps.origin, ent->client->ps.origin, a);

			if (VectorLength(a) <= radius)
			{
				pl[numpl] = i;
				numpl++;
			}
		}

		i++;
	}

	if (numpl < 1)
	{
		return;
	}

	if (numpl == 1)
	{
		poweradd = 50;
	}
	else if (numpl == 2)
	{
		poweradd = 33;
	}
	else
	{
		poweradd = 25;
	}
	self->client->ps.fd.forcePowerDebounce[FP_TEAM_FORCE] = level.time + 2000;

	WP_ForcePowerDrain(&self->client->ps, FP_TEAM_FORCE,
		forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_TEAM_FORCE]][FP_TEAM_FORCE]);

	i = 0;

	while (i < numpl)
	{
		g_entities[pl[i]].client->ps.fd.forcePower += poweradd;
		if (g_entities[pl[i]].client->ps.fd.forcePower > g_entities[pl[i]].client->ps.fd.forcePowerMax)
		{
			g_entities[pl[i]].client->ps.fd.forcePower = g_entities[pl[i]].client->ps.fd.forcePowerMax;
		}

		//At this point we know we got one, so add him into the collective event client bitflag
		if (!te)
		{
			te = G_TempEntity(self->client->ps.origin, EV_TEAM_POWER);
			te->s.eventParm = 2; //eventParm 1 is heal, eventParm 2 is force regen
		}

		wp_add_to_client_bitflags(te, pl[i]);
		//Now cramming it all into one event.. doing this many g_sound events at once was a Bad Thing.

		i++;
	}
}

static qboolean IsHybrid(const gentity_t* ent)
{
	qboolean jedi = qfalse, merc = qfalse;

	if (ent->client->ps.fd.forcePowersKnown & 1 << FP_SEE)
	{
		jedi = qtrue;
	}

	if (ent->client->skillLevel[SK_JETPACK])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_PISTOL])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_BLASTER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_THERMAL])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_ROCKET])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_BACTA])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_FLAMETHROWER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_BOWCASTER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_FORCEFIELD])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_CLOAK])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_SEEKER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_SENTRY])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_DETPACK])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_REPEATER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_DISRUPTOR])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_ACROBATICS])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_TUSKEN_RIFLE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_GRENADE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_SMOKEGRENADE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_FLASHGRENADE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_CRYOBAN])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_EMP])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_VEHICLE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_EOPIE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_TAUNTAUN])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_SWOOP])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_DROIDEKA])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_RANCOR])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_CONCUSSION])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_ELECTROPULSE])
	{
		merc = qtrue;
	}

	if (jedi && merc)
	{
		return qtrue;
	}

	return qfalse;
}

static qboolean WP_CounterForce(const gentity_t* attacker, const gentity_t* defender, const int attackPower)
{
	if (BG_IsUsingHeavyWeap(&defender->client->ps))
	{
		//can't block force powers while using heavy weapons
		return qfalse;
	}

	if (!(defender->client->ps.fd.forcePowersKnown & 1 << attackPower) && !(defender->client->ps.fd.forcePowersKnown &
		1 << FP_ABSORB))
	{
		//doesn't have absorb or same power as the attack power.
		return qfalse;
	}

	//determine ability difference
	int abilityDef = attacker->client->ps.fd.forcePowerLevel[attackPower] - defender->client->ps.fd.forcePowerLevel[
		attackPower];

	if (abilityDef > attacker->client->ps.fd.forcePowerLevel[attackPower] - defender->client->ps.fd.forcePowerLevel[
		FP_ABSORB])
	{
		//defender's absorb ability is stronger than their attackPower ability, use that instead.
		abilityDef = attacker->client->ps.fd.forcePowerLevel[attackPower] - defender->client->ps.fd.forcePowerLevel[
			FP_ABSORB];
	}

	if (abilityDef >= 2)
	{
		//defender is largely weaker than the attacker (2 levels)
		if (!WalkCheck(defender) || defender->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			//can't block much stronger Force power while running or in mid-air
			return qfalse;
		}
	}
	else if (abilityDef >= 1)
	{
		//defender is slightly weaker than their attacker
		if (defender->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			return qfalse;
		}
	}

	if (PM_SaberInBrokenParry(defender->client->ps.saberMove))
	{
		//can't block while stunned
		return qfalse;
	}

	if (BG_InSlowBounce(&defender->client->ps) && defender->client->ps.userInt3 & 1 << FLAG_OLDSLOWBOUNCE)
	{
		//can't block lightning while in the heavier slow bounces.
		return qfalse;
	}

	if (defender->client->ps.fd.blockPoints <= BLOCKPOINTS_HALF)
	{
		//can't block if we're too off balance.
		return qfalse;
	}

	if (defender->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
	{
		//can't block if we're too off balance.
		return qfalse;
	}
	if (defender->client->ps.saberFatigueChainCount >= MISHAPLEVEL_LIGHT
		&& (attacker->client->ps.fd.saberAnimLevel == SS_DESANN || attacker->client->ps.fd.saberAnimLevel == SS_BLASTER)) // SS_BLASTER (2026-10-14)
	{
		//can't block if we're too off balance and they are using Juyo's perk
		return qfalse;
	}
	if (defender->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//can block force while using forceHandExtend.
		return qtrue;
	}

	if (!(defender->client->buttons & BUTTON_BLOCK))
	{
		if (defender->r.svFlags & SVF_BOT || defender->s.eType == ET_NPC)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (IsHybrid(defender))
	{
		defender->client->ps.userInt3 |= 1 << FLAG_BLOCKING;
		defender->client->ps.ManualBlockingTime = level.time + 1000;
	}
	return qtrue;
}

// ----------------------------------------------------------------------------------------------------------------
// Force Grip / Force Grasp level 3 arc (Jace 2026-10-29, as SP): a player's level 3 grip / grasp also catches up to
// FORCE_ARC_EXTRA more enemies in a 90 degree arc in front of him. The one he aimed at is carried as before (the grip
// / grasp entity); the others are lifted and held where they stand, choking (grip: the same damage as the one
// carried). They are let go with him, or when they get out of reach or sight. Same Force drain as one. Players only:
// bots and NPCs grip / grasp one.
// ----------------------------------------------------------------------------------------------------------------
#define FORCE_ARC_EXTRA	3
#define FORCE_ARC_DOT	0.7071f	// cos 45: 45 degrees either side of the aim
#define FORCE_ARC_LIFT	48.0f	// lifted this far
static int forceArcVictim[MAX_GENTITIES][FORCE_ARC_EXTRA]; // entity number + 1, 0 = none
static vec3_t forceArcHold[MAX_GENTITIES][FORCE_ARC_EXTRA]; // where each one was lifted to
// carried as the main one (Jace 2026-10-29): each one's place around the aim when caught - yaw / pitch from the view
// and distance from the eye - kept as the player turns, advances or retreats
static float forceArcYaw[MAX_GENTITIES][FORCE_ARC_EXTRA], forceArcPitch[MAX_GENTITIES][FORCE_ARC_EXTRA];
static float forceArcDist[MAX_GENTITIES][FORCE_ARC_EXTRA];

static qboolean SJE_ValidEnemy(const gentity_t* self, const gentity_t* ent, const forcePowers_t fp);

static qboolean WP_ForceArcUser(const gentity_t* self, const forcePowers_t power)
{
	return self && self->client && self->s.number < MAX_CLIENTS && !(self->r.svFlags & SVF_BOT)
		&& self->client->ps.fd.forcePowerLevel[power] >= FORCE_LEVEL_3 ? qtrue : qfalse;
}

// (2026-12-23) NPCs whose blade a grip or a grasp has put out: lit again when he is free (WP_ForcePowersUpdate). Forgotten when
// a script puts the blade out itself (Q3_SetSaberActive).
static int gripPutOut[MAX_GENTITIES]; // the time, 0 = not by a grip

void WP_GripPutOut(const gentity_t* ent, const qboolean byGrip)
{
	gripPutOut[ent->s.number] = byGrip && ent->NPC ? level.time : 0;
}

static void WP_ForceArcLetGo(const gentity_t* self, const int slot)
{
	const int num = forceArcVictim[self->s.number][slot] - 1;
	forceArcVictim[self->s.number][slot] = 0;
	if (num < 0 || num >= ENTITYNUM_WORLD)
	{
		return;
	}
	gentity_t* ent = &g_entities[num];
	if (!ent->inuse || !ent->client)
	{
		return;
	}
	G_ForceCrushEnd(ent);
	ent->client->ps.forceGripChangeMovetype = PM_NORMAL;
	ent->client->ps.fd.forceGripBeingGripped = 0;
	if (VectorLength(ent->client->ps.velocity) > 500)
	{
		VectorNormalize(ent->client->ps.velocity);
		VectorScale(ent->client->ps.velocity, 500, ent->client->ps.velocity);
	}
	if (ent->client->ps.forceHandExtend == HANDEXTEND_CHOKE)
	{
		ent->client->ps.forceHandExtendTime = 0;
	}
}

// all of self's arc victims go (the grip / grasp stopped)
static void WP_ForceArcRelease(const gentity_t* self)
{
	if (!self || self->s.number < 0 || self->s.number >= MAX_GENTITIES)
	{
		return;
	}
	for (int k = 0; k < FORCE_ARC_EXTRA; k++)
	{
		WP_ForceArcLetGo(self, k);
	}
}

// the grip / grasp took main: catch the others in the arc
static void WP_ForceArcGrab(const gentity_t* self, const gentity_t* main, const forcePowers_t power)
{
	static int list[MAX_GENTITIES]; // static: 16KB is too much stack (C6262); the game runs on one thread
	vec3_t mins = { 0 }, maxs = { 0 }, eye = { 0 }, fwd = { 0 };
	int used = 0;

	WP_ForceArcRelease(self);
	if (!WP_ForceArcUser(self, power))
	{
		return;
	}
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = eye[i] - MAX_GRIP_DISTANCE;
		maxs[i] = eye[i] + MAX_GRIP_DISTANCE;
	}
	const int num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	// the ones nearest the aim first
	for (int pick = 0; pick < FORCE_ARC_EXTRA; pick++)
	{
		gentity_t* best = NULL;
		float bestDot = FORCE_ARC_DOT;
		for (int e = 0; e < num; e++)
		{
			gentity_t* ent = &g_entities[list[e]];
			qboolean taken = qfalse;
			vec3_t spot = { 0 }, dir = { 0 };
			trace_t tr = { 0 };

			if (ent == main || !ent->client || !SJE_ValidEnemy(self, ent, power)
				|| ent->client->ps.fd.forceGripCripple || ent->client->ps.fd.forceGripBeingGripped > level.time
				|| ent->client->ps.m_iVehicleNum)
			{
				continue;
			}
			for (int k = 0; k < used; k++)
			{
				if (forceArcVictim[self->s.number][k] - 1 == ent->s.number)
				{
					taken = qtrue;
				}
			}
			if (taken)
			{
				continue;
			}
			VectorCopy(ent->client->ps.origin, spot);
			spot[2] += ent->client->ps.viewheight * 0.5f;
			VectorSubtract(spot, eye, dir);
			if (VectorNormalize(dir) > MAX_GRIP_DISTANCE)
			{
				continue;
			}
			const float dot = DotProduct(dir, fwd);
			if (dot < bestDot)
			{
				continue;
			}
			trap->Trace(&tr, eye, NULL, NULL, spot, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
			if (tr.fraction < 1.0f && tr.entityNum != ent->s.number)
			{
				continue;
			}
			best = ent;
			bestDot = dot;
		}
		if (!best)
		{
			break;
		}
		forceArcVictim[self->s.number][used] = best->s.number + 1;
		VectorCopy(best->client->ps.origin, forceArcHold[self->s.number][used]);
		forceArcHold[self->s.number][used][2] += FORCE_ARC_LIFT;
		{
			// his place around the aim, from the eye
			vec3_t to = { 0 }, ang = { 0 };
			VectorSubtract(forceArcHold[self->s.number][used], eye, to);
			forceArcDist[self->s.number][used] = Com_Clamp(96.0f, MAX_GRIP_DISTANCE, VectorLength(to));
			vectoangles(to, ang);
			forceArcYaw[self->s.number][used] = AngleSubtract(ang[YAW], self->client->ps.viewangles[YAW]);
			forceArcPitch[self->s.number][used] = AngleSubtract(ang[PITCH], self->client->ps.viewangles[PITCH]);
		}
		used++;
		best->client->ps.fd.forceGripStarted = level.time;
		if (power == FP_GRIP && G_ForceCrushable(self, best))
		{
			G_ForceCrushStart(best); // a droid is crushed (2026-12-23)
		}
		if (best->client->ps.weapon == WP_SABER && !best->client->ps.saberHolstered)
		{
			best->client->ps.saberHolstered = 2;
			WP_GripPutOut(best, qtrue);
			G_Sound(best, CHAN_WEAPON, G_SoundIndex("sound/weapons/saber/saberoffquick.mp3"));
		}
		if (best->s.eType == ET_NPC)
		{
			G_AddVoiceEvent(best, Q_irand(EV_PUSHED1, EV_PUSHED3), 2000);
		}
	}
}

// (2026-12-23) as SP, a droid that the grasp did not take before: it is held and carried like people, but it has no throat to
// reach for, and no limb gives way (that is the grip's, G_ForceCrushThink)
static qboolean WP_GraspDroid(const gentity_t* self, const gentity_t* ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROTOCOL:
	case CLASS_SABER_DROID:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
		return G_ForceGraspable(self, ent);
	default:
		return qfalse;
	}
}

extern qboolean g_standard_humanoid(gentity_t* self);

// Force Grasp: the held one chokes, BOTH_CHOKE4 over and over as long as he is held (Jace 2026-10-29)
static void WP_GraspChokeAnim(const gentity_t* self, gentity_t* ent, const int parts)
{
	if (WP_GraspDroid(self, ent))
	{
		ent->client->ps.powerups[PW_GRASPED] = level.time + 300;
		if (g_standard_humanoid(ent) && parts == SETANIM_BOTH)
		{
			G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_SWIM_IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0); // limp
		}
		return;
	}
	const qboolean torso = parts == SETANIM_TORSO ? qtrue : qfalse;
	const int anim = torso ? ent->client->ps.torsoAnim : ent->client->ps.legsAnim;
	const int timer = torso ? ent->client->ps.torsoTimer : ent->client->ps.legsTimer;
	if (anim != BOTH_CHOKE4 || timer <= 0)
	{
		G_SetAnim(ent, NULL, parts, BOTH_CHOKE4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART, 0);
	}
	// (2026-12-20) the cgame took this anim for grip's and drew grip's choke effects on him; he is grasped until the anim
	// ends (it plays on a while after he is let go)
	const int left = torso ? ent->client->ps.torsoTimer : ent->client->ps.legsTimer;
	ent->client->ps.powerups[PW_GRASPED] = level.time + (left > 300 ? left : 300);
}

// every frame of the grip / grasp: hold the arc victims up (grasp: choking)
static void WP_ForceArcHold(gentity_t* self, const forcePowers_t power)
{
	if (!self || self->s.number < 0 || self->s.number >= MAX_GENTITIES)
	{
		return;
	}
	for (int k = 0; k < FORCE_ARC_EXTRA; k++)
	{
		const int num = forceArcVictim[self->s.number][k] - 1;
		vec3_t to = { 0 };
		trace_t tr = { 0 };

		if (num < 0)
		{
			continue;
		}
		gentity_t* ent = &g_entities[num];
		if (!ent->inuse || !ent->client || ent->health < 1 || ent->client->ps.eFlags & EF_DEAD)
		{
			WP_ForceArcLetGo(self, k);
			continue;
		}
		VectorSubtract(ent->client->ps.origin, self->client->ps.origin, to);
		trap->Trace(&tr, self->client->ps.origin, NULL, NULL, ent->client->ps.origin, self->s.number, MASK_PLAYERSOLID,
			qfalse, 0, 0);
		if (VectorLength(to) > MAX_GRIP_DISTANCE * 1.25f || tr.fraction != 1.0f && tr.entityNum != ent->s.number)
		{
			WP_ForceArcLetGo(self, k);
			continue;
		}
		Jetpack_Off(ent);
		ent->client->ps.fd.forceGripBeingGripped = level.time + 1000;
		ent->client->ps.forceGripChangeMovetype = PM_FLOAT;
		ent->client->ps.otherKiller = self->s.number;
		ent->client->ps.otherKillerTime = level.time + 5000;
		ent->client->ps.otherKillerDebounceTime = level.time + 100;
		if (ent->client->ps.weaponTime < 300)
		{
			ent->client->ps.weaponTime = 300;
		}
		if (ent->client->ps.weapon == WP_SABER && !ent->client->ps.saberHolstered)
		{
			ent->client->ps.saberHolstered = 2;
			WP_GripPutOut(ent, qtrue);
		}
		if (power == FP_GRASP)
		{
			WP_GraspChokeAnim(self, ent, SETANIM_BOTH);
		}
		else if (G_ForceCrushing(ent) && !G_ForceCrushThink(self, ent, FORCE_LEVEL_3))
		{
			WP_ForceArcLetGo(self, k); // a wreck
			continue;
		}
		if (ent->client->ps.forceGripMoveInterval < level.time)
		{
			// to his carried spot (only every 300 ms: bandwidth, as the grip's own move)
			vec3_t vel = { 0 };
			// carried as the main one: his place around the aim follows the player's turn and steps
			vec3_t ang = { 0 }, dir = { 0 }, eye = { 0 }, goal = { 0 };
			VectorCopy(self->client->ps.origin, eye);
			eye[2] += self->client->ps.viewheight;
			VectorCopy(self->client->ps.viewangles, ang);
			ang[PITCH] += forceArcPitch[self->s.number][k];
			ang[YAW] += forceArcYaw[self->s.number][k];
			ang[ROLL] = 0;
			AngleVectors(ang, dir, NULL, NULL);
			VectorMA(eye, forceArcDist[self->s.number][k], dir, goal);
			VectorSubtract(goal, ent->client->ps.origin, vel);
			const float len = VectorNormalize(vel);
			VectorScale(vel, len < 16 ? 8 : len < 64 ? 128 : len < 128 ? 256 : 512, ent->client->ps.velocity);
			ent->client->ps.forceGripMoveInterval = level.time + 300;
		}
	}
}

// the grip's damage: the arc victims take the same (crack: the level 3 squeeze, with the choke)
static void WP_ForceArcDamage(gentity_t* self, const int dmg, const qboolean crack)
{
	if (!self || self->s.number < 0 || self->s.number >= MAX_GENTITIES)
	{
		return;
	}
	for (int k = 0; k < FORCE_ARC_EXTRA; k++)
	{
		const int num = forceArcVictim[self->s.number][k] - 1;
		if (num < 0)
		{
			continue;
		}
		gentity_t* ent = &g_entities[num];
		if (!ent->inuse || !ent->client || ent->health < 1)
		{
			WP_ForceArcLetGo(self, k);
			continue;
		}
		if (G_ForceCrushing(ent))
		{
			continue; // (WP_ForceArcHold crushes it)
		}
		G_Damage(ent, self, self, NULL, NULL, dmg, DAMAGE_NO_ARMOR, MOD_FORCE_DARK);
		if (crack && ent->inuse && ent->client && ent->health > 0)
		{
			G_EntitySound(ent, CHAN_VOICE, G_SoundIndex(va("*choke%d.wav", Q_irand(1, 3))));
			ent->client->ps.forceHandExtend = HANDEXTEND_CHOKE;
			ent->client->ps.forceHandExtendTime = level.time + 2000;
			if (ent->client->ps.fd.forcePowersActive & 1 << FP_GRIP)
			{
				WP_ForcePowerStop(ent, FP_GRIP);
			}
		}
	}
}

// Corpse grip (Jace 2026-11-04): a player's force grip that finds nobody alive picks up a body instead (a dead NPC, bot or
// player not yet respawned). The body is carried in front of him while he holds grip; let go, it falls (ragdoll).
extern qboolean G_CorpsePushable(const gentity_t* ent);

static qboolean G_GripCorpseClassOk(const gentity_t* ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_VEHICLE: case CLASS_ATST: case CLASS_RANCOR: case CLASS_WAMPA: case CLASS_SAND_CREATURE:
	case CLASS_GALAKMECH:
		return qfalse;
	default:
		return qtrue;
	}
}

static qboolean WP_GripHeldByOtherMP(const gentity_t* self, int num);

static qboolean ForceGripCorpse(const gentity_t* self, vec3_t from, vec3_t to)
{
	trace_t tr = { 0 };
	gentity_t* body = NULL;

	if (self->s.number >= MAX_CLIENTS || self->r.svFlags & SVF_BOT || self->NPC)
	{
		return qfalse; // players only: bots and NPCs keep their grip for the living
	}
	trap->Trace(&tr, from, NULL, NULL, to, self->s.number, MASK_PLAYERSOLID | CONTENTS_CORPSE, qfalse, 0, 0);
	if (tr.fraction >= 1.0f || tr.entityNum >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	body = &g_entities[tr.entityNum];
	if (!body->client || body->health > 0 || !G_CorpsePushable(body) || !G_GripCorpseClassOk(body)
		|| body->client->ps.m_iVehicleNum)
	{
		return qfalse;
	}
	if (WP_GripHeldByOtherMP(self, body->s.number))
	{// somebody else is already holding it - by Grip or (DH 2026-12-04) by Grasp: two held it and tugged it between
	 // them, and a cut gave the upper half to both
		return qfalse;
	}
	self->client->ps.fd.forceGripentity_num = body->s.number;
	self->client->gripTargetSpawn = body->client->ps.persistant[PERS_SPAWN_COUNT] + 1; // (DoGripAction: not after a respawn)
	body->client->ps.fd.forceGripStarted = level.time;
	self->client->ps.fd.forceGripDamageDebounceTime = 0;
	self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
	self->client->ps.forceHandExtendTime = level.time + 5000;
	return qtrue;
}

// DH 2026-12-03 (as single player b811e6f + ff4e2e2): a dead body held by Force Grip or Force Grasp tells the clients
// so (FLAG_RAGHELD in its userInt3): their ragdoll lets it hang by the head and swing (cg_players.c CG_RagGripSwing).
// Marked every frame it is held, taken off a little after the last (WP_RagHeldExpire, every server frame).
static int s_ragHeldUntil[MAX_GENTITIES];

static void WP_RagHeldMark(gentity_t* body)
{
	if (g_ragGripHang.integer && body && body->client && body->s.number >= 0 && body->s.number < MAX_GENTITIES)
	{
		body->client->ps.userInt3 |= 1 << FLAG_RAGHELD;
		s_ragHeldUntil[body->s.number] = level.time + 150;
	}
}

void WP_RagHeldExpire(void)
{
	int i;
	for (i = 0; i < level.num_entities && i < MAX_GENTITIES; i++)
	{
		gentity_t* body = &g_entities[i];
		if (!body->inuse || !body->client || !(body->client->ps.userInt3 & 1 << FLAG_RAGHELD))
		{
			continue;
		}
		if (s_ragHeldUntil[i] <= level.time || s_ragHeldUntil[i] > level.time + 1000 || body->health > 0)
		{
			body->client->ps.userInt3 &= ~(1 << FLAG_RAGHELD);
			s_ragHeldUntil[i] = 0;
		}
	}
}

// held: the body goes to a spot in front of the gripper (further with the grip level) and floats there
static void DoGripCorpse(gentity_t* self, gentity_t* body, const forcePowers_t forcePower)
{
	vec3_t eye = { 0 }, fwd = { 0 }, goal = { 0 }, vel = { 0 };
	const int lvl = self->client->ps.fd.forcePowerLevel[forcePower]; // (Grip or Grasp: DH 2026-12-03)
	const float reach = lvl >= FORCE_LEVEL_3 ? 160.0f : lvl == FORCE_LEVEL_2 ? 128.0f : 96.0f;
	float len = 0;
	vec3_t box_mins = { 0 }, box_maxs = { 0 };

	if (!G_CorpsePushable(body) || Distance(body->client->ps.origin, self->client->ps.origin) > MAX_GRIP_DISTANCE)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}
	// DH 2026-12-15: a body of the physics that the grip leads (g_ragphys.c) is moved with the small box round its
	// origin, as single player's pmove moves it (G_JoltRagLeadBox) - its own box takes in its limbs as they lie and
	// reaches into the floor: from there no trace below moved it, a gripped body lay where it lay
	if (!G_JoltRagLeadBox(body, box_mins, box_maxs))
	{
		VectorCopy(body->r.mins, box_mins);
		VectorCopy(body->r.maxs, box_maxs);
	}
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	if (g_ragGripHang.integer)
	{
		// DH 2026-12-03 (as single player's grip: the held one's HEAD goes to the hold point, aimed 10 degrees over the
		// view from the raised hand): a held dead body hangs by its head there (the clients' ragdoll, cg_players.c
		// CG_RagGripSwing), its origin a little under it. Its origin used to go 16 under the view: it hung low, the
		// feet in the floor.
		vec3_t angles = { 0 };
		VectorCopy(self->client->ps.viewangles, angles);
		angles[PITCH] -= 10.0f;
		AngleVectors(angles, fwd, NULL, NULL);
		VectorCopy(eye, goal);
		goal[2] -= 12.0f; // (his raised hand)
		VectorMA(goal, reach, fwd, goal);
		goal[2] -= 8.0f;
	}
	else
	{
		AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
		VectorMA(eye, reach, fwd, goal);
		goal[2] -= 16.0f; // the body's origin is about its middle: it hangs at chest height
	}
	if (goal[2] < eye[2] - 40.0f)
	{
		goal[2] = eye[2] - 40.0f; // lifted first (DH 2026-12-03): looking at a body on the floor, the spot lay in the floor
	}
	{
		// a dead body can lie a little in the floor (its box is the standing figure's, round where the death pose put its
		// origin): pmove cannot move it from there, the grip held it and nothing moved - from where it is free (DH 2026-12-03)
		trace_t tr = { 0 };
		int lift = 0;
		trap->Trace(&tr, body->client->ps.origin, box_mins, box_maxs, body->client->ps.origin, body->s.number,
			MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
		for (lift = 4; lift <= 24 && (tr.startsolid || tr.allsolid); lift += 4)
		{
			vec3_t up = { 0 };
			VectorCopy(body->client->ps.origin, up);
			up[2] += (float)lift;
			trap->Trace(&tr, up, box_mins, box_maxs, up, body->s.number, MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(up, body->client->ps.origin);
				G_SetOrigin(body, up);
				trap->LinkEntity((sharedEntity_t*)body);
			}
		}
	}
	{
		// DH 2026-12-15 (as single player's grip, G_JoltRagLeadPoint): a body of the physics hangs by its head (or by what is
		// left of its trunk) - the way to the hold point is measured from where that is led, not from the origin: the
		// origin of a body that lay is a way off its head, and the head stayed where it lay
		vec3_t place = { 0 };
		if (G_JoltRagLeadPoint(body, place))
		{
			goal[2] += 8.0f; // (the hold point itself: the origin was to hang a little under it)
			VectorSubtract(goal, place, vel);
		}
		else
		{
			VectorSubtract(goal, body->client->ps.origin, vel);
		}
	}
	len = VectorLength(vel);
	VectorScale(vel, 8.0f, vel); // reach it in about 1/8 s
	if (len * 8.0f > 500.0f)
	{
		VectorScale(vel, 500.0f / (len * 8.0f), vel);
	}
	vel[2] += 40.0f; // offsets one frame of gravity, so it does not sag
	VectorCopy(vel, body->client->ps.velocity);
	body->client->ps.groundEntityNum = ENTITYNUM_NONE;
	body->client->ps.eFlags |= EF_RAG;
	if (body->s.eType == ET_NPC)
	{
		// a dead NPC's own move does not carry it - its speed is gone by then, the grip held it and nothing moved: it is
		// moved here, with its own trace, as a held part is (once per server frame; DH 2026-12-03)
		static int s_corpseGripTime[MAX_GENTITIES];
		int ms = level.time - s_corpseGripTime[body->s.number];
		if (ms != 0)
		{
			trace_t tr = { 0 };
			vec3_t next = { 0 };
			if (ms < 0 || ms > 100)
			{
				ms = 50;
			}
			s_corpseGripTime[body->s.number] = level.time;
			VectorMA(body->client->ps.origin, ms * 0.001f, vel, next);
			trap->Trace(&tr, body->client->ps.origin, box_mins, box_maxs, next, body->s.number,
				MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(tr.endpos, body->client->ps.origin);
				VectorCopy(tr.endpos, body->r.currentOrigin);
				G_JoltRagLedPlace(body, body->r.currentOrigin); // (a ragdoll of the physics: where it hangs)
				trap->LinkEntity((sharedEntity_t*)body);
			}
		}
	}
	WP_RagHeldMark(body);
}

// DH 2026-12-03 (as single player wp_saber.cpp WP_GripFindLimb / WP_GripHoldLimb / WP_GripDropLimb, 41fed04, 40ed9b2,
// 81b7b11, fca98d6, 6f2a5ae, 9ef728a): Force Grip and Force Grasp take a cut-off body part, or a dead body, that lies
// near his aim when no one living is straight ahead - the parts are small and lie on the floor, a body's box is low.
// A part is lifted first (never under his hand while held), held over where it lay at levels 1 / 2, carried with the
// view at level 3 at the distance it had when it was taken; let go, it flies on where it was going, tumbling.
// g_gripParts 0 = as before (parts are not gripped, a body only by the straight trace).
extern qboolean G_LimbIsPartMP(const gentity_t* ent); // g_combat.c
extern void G_LimbHoldMP(gentity_t* limb, const vec3_t to);
extern void G_LimbDropMP(gentity_t* limb);
extern int G_LimbBodyPointsMP(const gentity_t* ent, vec3_t* out, int most); // g_limbbody.c

// is this part or body held by someone else's Grip or Grasp?
static qboolean WP_GripHeldByOtherMP(const gentity_t* self, const int num)
{
	int i;
	for (i = 0; i < level.num_entities && i < ENTITYNUM_WORLD; i++)
	{
		const gentity_t* other = &g_entities[i];
		if (other == self || !other->inuse || !other->client)
		{
			continue;
		}
		if ((other->client->ps.fd.forcePowersActive & 1 << FP_GRIP && other->client->ps.fd.forceGripentity_num == num)
			|| (other->client->ps.fd.forcePowersActive & 1 << FP_GRASP && other->client->graspEntityNum == num + 1))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the part or dead body nearest to his crosshair, within about 20 degrees and the grip's reach, in sight; of two that lie
// as good as on it together, one well behind the other, the one in front. A part by its origin; a body by its middle and
// four points round it at the floor (where it lies is the client's ragdoll: the server does not know its limbs).
static gentity_t* WP_GripFindNearMP(const gentity_t* self, const vec3_t eye, const vec3_t fwd)
{
	static int near_list[MAX_GENTITIES];
	gentity_t* found[48] = { 0 };
	float found_dot[48] = { 0 }, found_dist[48] = { 0 };
	int found_count = 0, num = 0, e = 0, f = 0;
	vec3_t mins = { 0 }, maxs = { 0 };
	gentity_t* best = NULL;
	float best_dot = 0.0f, best_dist = 0.0f;

	if (!g_gripParts.integer || self->s.number >= MAX_CLIENTS || self->r.svFlags & SVF_BOT || self->NPC)
	{
		return NULL; // players only: bots and NPCs keep their grip for the living (as the body grip)
	}
	for (e = 0; e < 3; e++)
	{
		mins[e] = eye[e] - MAX_GRIP_DISTANCE;
		maxs[e] = eye[e] + MAX_GRIP_DISTANCE;
	}
	num = trap->EntitiesInBox(mins, maxs, near_list, MAX_GENTITIES);
	for (e = 0; e < num && found_count < 48; e++)
	{
		gentity_t* ent = &g_entities[near_list[e]];
		vec3_t points[20] = { { 0 } };
		int count = 0, p = 0;
		float own_dot = 0.94f, own_dist = 0.0f;
		qboolean own = qfalse;
		if (ent == self || !ent->inuse || ent->s.eFlags & EF_NODRAW || WP_GripHeldByOtherMP(self, ent->s.number))
		{
			continue;
		}
		if (!ent->client)
		{
			if (!G_LimbIsPartMP(ent))
			{
				continue;
			}
			VectorCopy(ent->r.currentOrigin, points[0]);
			count = 1;
			if (g_gripCutBodies.integer)
			{
				count += G_LimbBodyPointsMP(ent, points + 1, 16);
			}
		}
		else
		{
			if (ent->health > 0 || !G_CorpsePushable(ent) || !G_GripCorpseClassOk(ent) || ent->client->ps.m_iVehicleNum
				|| (ent->NPC && ent->NPC->scriptFlags & SCF_NO_FORCE))
			{
				continue;
			}
			count = g_gripCutBodies.integer ? G_JoltRagPoints(ent, points, 20) : 0;
		}
		if (!count)
		{
			const float floor_z = ent->r.currentOrigin[2] + ent->r.mins[2] + 6.0f;
			VectorCopy(ent->r.currentOrigin, points[0]);
			for (p = 1; p < 6; p++)
			{
				VectorCopy(ent->r.currentOrigin, points[p]);
				points[p][2] = floor_z;
			}
			points[2][0] += 24.0f;
			points[3][0] -= 24.0f;
			points[4][1] += 24.0f;
			points[5][1] -= 24.0f;
			count = 6;
		}
		for (p = 0; p < count; p++)
		{
			trace_t tr = { 0 };
			vec3_t dir = { 0 }, see = { 0 };
			float dist = 0.0f;
			if (VectorCompare(points[p], vec3_origin))
			{
				continue; // (a part of the physics' body that has not been placed yet)
			}
			VectorSubtract(points[p], eye, dir);
			dist = VectorNormalize(dir);
			if (dist > MAX_GRIP_DISTANCE || dist < 1.0f || DotProduct(dir, fwd) <= own_dot)
			{
				continue;
			}
			// seen? (looked for a little above it; a sight line that ends within a hand's width of it has not ended at a wall)
			VectorCopy(points[p], see);
			see[2] += 4.0f;
			trap->Trace(&tr, eye, NULL, NULL, see, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
			if (tr.fraction < 1.0f && tr.entityNum != ent->s.number && Distance(tr.endpos, see) > 8.0f)
			{
				continue; // behind a wall
			}
			own = qtrue;
			own_dot = DotProduct(dir, fwd);
			own_dist = dist;
		}
		if (own)
		{
			found[found_count] = ent;
			found_dot[found_count] = own_dot;
			found_dist[found_count] = own_dist;
			found_count++;
		}
	}
	for (f = 0; f < found_count; f++)
	{
		if (!best || found_dot[f] > best_dot)
		{
			best = found[f];
			best_dot = found_dot[f];
			best_dist = found_dist[f];
		}
	}
	if (best)
	{
		const float best_angle = acosf(best_dot > 1.0f ? 1.0f : best_dot);
		float front_dist = best_dist - 32.0f; // (bodies in a heap are not "behind one another")
		for (f = 0; f < found_count; f++)
		{
			const float angle = acosf(found_dot[f] > 1.0f ? 1.0f : found_dot[f]);
			if (angle <= best_angle + DEG2RAD(2.5f) && found_dist[f] < front_dist)
			{
				best = found[f];
				front_dist = found_dist[f];
			}
		}
	}
	return best;
}

// a part held by Force Grip or Force Grasp, every frame it is held (the level of the power that holds it)
// (genericValue3 = the last frame it was moved, genericValue4 = its distance from his hand when taken, pos2 = where it lay)
static void DoGripLimbMP(gentity_t* self, gentity_t* limb, const forcePowers_t forcePower)
{
	const int lvl = self->client->ps.fd.forcePowerLevel[forcePower];
	vec3_t eye = { 0 }, fwd = { 0 }, hand = { 0 }, to = { 0 };

	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
	if (!G_LimbIsPartMP(limb) || Distance(limb->r.currentOrigin, eye) > MAX_GRIP_DISTANCE * 1.5f)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}
	VectorCopy(eye, hand);
	hand[2] -= 12.0f; // (his raised hand)
	if (level.time - limb->genericValue3 > 100 || level.time < limb->genericValue3)
	{
		// the first frame of this hold: its distance (level 3 keeps it - the distance of the moment shrinks as it is
		// lifted and the part crept towards him), and where it lay
		float dist = Distance(hand, limb->r.currentOrigin);
		dist = dist > 256.0f ? 256.0f : dist < 128.0f ? 128.0f : dist;
		limb->genericValue4 = (int)dist;
		VectorCopy(limb->r.currentOrigin, limb->pos2);
	}
	if (lvl > FORCE_LEVEL_2)
	{
		VectorMA(hand, (float)limb->genericValue4, fwd, to);
	}
	else
	{
		VectorCopy(limb->pos2, to);
	}
	if (to[2] < hand[2])
	{
		to[2] = hand[2]; // lifted first: never under his hand while it is held
	}
	G_LimbHoldMP(limb, to);
	limb->s.heldByClient = self->s.number < MAX_CLIENTS ? self->s.number + 1 : 0; // (the clients' limp joints: a held part's
	// swing dies down, cg_limbbody.c; a client number only: the field has 6 bits, DH 2026-12-04)
}

// Force Grip takes the part or dead body near his aim (WP_GripFindNearMP)
static qboolean WP_GripTakeNearMP(const gentity_t* self, const vec3_t eye, const vec3_t fwd)
{
	gentity_t* near_ent = WP_GripFindNearMP(self, eye, fwd);
	if (!near_ent)
	{
		return qfalse;
	}
	self->client->ps.fd.forceGripentity_num = near_ent->s.number;
	self->client->gripTargetSpawn = near_ent->client ? near_ent->client->ps.persistant[PERS_SPAWN_COUNT] + 1 : 0;
	if (near_ent->client)
	{
		near_ent->client->ps.fd.forceGripStarted = level.time;
	}
	else
	{
		near_ent->genericValue3 = 0; // (DoGripLimbMP: the first frame of the hold)
	}
	self->client->ps.fd.forceGripDamageDebounceTime = 0;
	self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
	self->client->ps.forceHandExtendTime = level.time + 5000;
	return qtrue;
}

static void DoGripThingMP(gentity_t* self, gentity_t* thing, const forcePowers_t forcePower)
{
	vec3_t eye = { 0 }, fwd = { 0 }, hand = { 0 };

	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
	VectorCopy(eye, hand);
	hand[2] -= 12.0f;
	if (!G_ThingHoldGrip(thing, self, eye, hand, fwd,
		self->client->ps.fd.forcePowerLevel[forcePower] > FORCE_LEVEL_2 ? qtrue : qfalse))
	{
		WP_ForcePowerStop(self, forcePower);
	}
}

static gentity_t* WP_GripTakeThingMP(const gentity_t* self, const vec3_t eye, const vec3_t fwd)
{
	gentity_t* thing = G_ThingFindAim(self, eye, fwd, MAX_GRIP_DISTANCE);
	return thing && G_ThingTake(thing, self) ? thing : NULL;
}

void ForceGrip(const gentity_t* self)
{
	trace_t tr = { 0 };
	vec3_t tfrom = { 0 }, tto = { 0 }, fwd = { 0 };

	if (self->health <= 0)
	{
		return;
	}

	if (self->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (self->client->ps.userInt3 & 1 << FLAG_PREBLOCK)
	{
		return;
	}

	if (self->client->ps.weaponTime > 0 && (!PM_SaberInParry(self->client->ps.saberMove) || !(self->client->ps.userInt3
		& 1 << FLAG_PREBLOCK)))
	{
		return;
	}

	if (self->client->ps.fd.forceGripUseTime > level.time)
	{
		return;
	}

	if (self->r.svFlags & SVF_BOT && self->client->ps.weapon == WP_SABER) //npc force use limit
	{
		if (self->client->ps.fd.blockPoints < 75 || self->client->ps.fd.forcePower < 75)
		{
			return;
		}
	}

	if (!WP_ForcePowerUsable(self, FP_GRIP))
	{
		return;
	}

	VectorCopy(self->client->ps.origin, tfrom);
	tfrom[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
	tto[0] = tfrom[0] + fwd[0] * MAX_GRIP_DISTANCE;
	tto[1] = tfrom[1] + fwd[1] * MAX_GRIP_DISTANCE;
	tto[2] = tfrom[2] + fwd[2] * MAX_GRIP_DISTANCE;

	// (2026-12-22) a grip a script orders is choreography, as SP (scripted_grip): it takes his enemy when he is there and in
	// sight, and the one gripped does not resist it
	const qboolean scripted = self->client->forcePowersForced & 1 << FP_GRIP ? qtrue : qfalse;
	gentity_t* gun = scripted ? NULL : G_ForceCrushGunAim(self);
	if (gun)
	{
		// (2026-12-23) as SP, a gun he looks at is crushed where it hangs (G_ForceCrushGunThink)
		self->client->ps.fd.forceGripentity_num = gun->s.number;
		self->client->gripTargetSpawn = 0;
		self->client->ps.fd.forceGripDamageDebounceTime = 0;
		self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
		self->client->ps.forceHandExtendTime = level.time + 5000;
		G_ForceCrushGunStart(gun);
		return;
	}
	if (scripted && self->enemy && self->enemy->inuse && self->enemy->client
		&& Distance(tfrom, self->enemy->r.currentOrigin) < MAX_GRIP_DISTANCE
		&& InFront(self->enemy->r.currentOrigin, self->client->ps.origin, self->client->ps.viewangles, 0.5f))
	{
		VectorCopy(self->enemy->r.currentOrigin, tto);
	}

	trap->Trace(&tr, tfrom, NULL, NULL, tto, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.fraction != 1.0 &&
		tr.entityNum != ENTITYNUM_NONE &&
		g_entities[tr.entityNum].client &&
		!g_entities[tr.entityNum].client->ps.fd.forceGripCripple &&
		g_entities[tr.entityNum].client->ps.fd.forceGripBeingGripped < level.time &&
		(scripted || ForcePowerUsableOn(self, &g_entities[tr.entityNum], FP_GRIP) &&
			!WP_CounterForce(self, &g_entities[tr.entityNum], FP_GRIP) &&
			(g_friendlyFire.integer || !OnSameTeam(self, &g_entities[tr.entityNum]))))
		//don't grip someone who's still crippled
	{
		if (g_entities[tr.entityNum].s.number < MAX_CLIENTS && g_entities[tr.entityNum].client->ps.m_iVehicleNum)
		{
			//a player on a vehicle
			const gentity_t* vehEnt = &g_entities[g_entities[tr.entityNum].client->ps.m_iVehicleNum];
			if (vehEnt->inuse && vehEnt->client && vehEnt->m_pVehicle)
			{
				if (vehEnt->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
					vehEnt->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
				{
					//push the guy off
					vehEnt->m_pVehicle->m_pVehicleInfo->Eject(vehEnt->m_pVehicle,
						(bgEntity_t*)&g_entities[tr.entityNum], qfalse);
				}
			}
		}
		self->client->ps.fd.forceGripentity_num = tr.entityNum;
		self->client->gripTargetSpawn = g_entities[tr.entityNum].client->ps.persistant[PERS_SPAWN_COUNT] + 1;
		WP_ForceArcGrab(self, &g_entities[tr.entityNum], FP_GRIP); // level 3: the others in the arc too
		g_entities[tr.entityNum].client->ps.fd.forceGripStarted = level.time;
		if (!scripted && G_ForceCrushable(self, &g_entities[tr.entityNum]))
		{
			G_ForceCrushStart(&g_entities[tr.entityNum]); // a droid is crushed (2026-12-23)
		}
		self->client->ps.fd.forceGripDamageDebounceTime = 0;

		self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
		self->client->ps.forceHandExtendTime = level.time + 5000;
	}
	else if (WP_GripTakeNearMP(self, tfrom, fwd))
	{// nobody alive straight ahead: a cut-off part or a dead body near his aim (DH 2026-12-03)
	}
	else if (ForceGripCorpse(self, tfrom, tto))
	{// nobody alive in reach: a body (Jace 2026-11-04)
	}
	else
	{
		const gentity_t* thing = WP_GripTakeThingMP(self, tfrom, fwd);
		if (thing)
		{
			self->client->ps.fd.forceGripentity_num = thing->s.number;
			self->client->gripTargetSpawn = 0;
			self->client->ps.fd.forceGripDamageDebounceTime = 0;
			self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
			self->client->ps.forceHandExtendTime = level.time + 5000;
		}
		else
		{
			self->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;
		}
	}
}

int IsPressingDashButton(const gentity_t* self)
{
	if (PM_RunningAnim(self->client->ps.legsAnim)
		&& !PM_SaberInAttack(self->client->ps.saberMove)
		&& !PM_KickMove(self->client->ps.saberMove)
		&& self->client->pers.cmd.upmove == 0
		&& !self->client->hookhasbeenfired
		&& self->client->ps.Dash_Count < 3
		&& (!(self->client->buttons & BUTTON_KICK))
		&& (!(self->client->buttons & BUTTON_USE))
		&& (self->client->buttons & BUTTON_DASH)
		// item 371: a bot / NPC Kyle's walk + dash is his SS_BLASTER pistol, never a dash
		&& !(((self->r.svFlags & SVF_BOT) || self->s.eType == ET_NPC) && self->client->ps.fd.saberAnimLevel == SS_BLASTER
			&& (self->client->buttons & BUTTON_WALKING))
		/*&& (self->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_0)*/) // ground dash: any saber user (Saber Offense 1+); gunners with no saber skill cannot
	{
		return qtrue;
	}
	return qfalse;
}

int IsPressingKickButton(const gentity_t* self)
{
	if ((!(self->client->buttons & BUTTON_DASH))
		&& (self->client->buttons & BUTTON_KICK))
	{
		return qtrue;
	}
	return qfalse;
}

static void WP_DebounceForceDeactivateTime(const gentity_t* self)
{
	if (self && self->client)
	{
		if (self->client->ps.fd.forcePowersActive & 1 << FP_SPEED
			|| self->client->ps.fd.forcePowersActive & 1 << FP_PROTECT
			|| self->client->ps.fd.forcePowersActive & 1 << FP_ABSORB
			|| self->client->ps.fd.forcePowersActive & 1 << FP_RAGE
			|| self->client->ps.fd.forcePowersActive & 1 << FP_SEE)
		{
			//already running another power that can be manually, stopped don't debounce so long
			self->client->ps.forceAllowDeactivateTime = level.time + 500;
		}
		else
		{
			//not running one of the interrupt able powers
			self->client->ps.forceAllowDeactivateTime = level.time + 1500;
		}
	}
}

void ForceSpeed(gentity_t* self, const int forceDuration)
{
	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (BG_InKnockDown(self->client->ps.legsAnim) || PM_InKnockDown(&self->client->ps))
	{
		return;
	}

	if (self->client->ps.forceAllowDeactivateTime < level.time &&
		self->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
	{
		WP_ForcePowerStop(self, FP_SPEED);
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_SPEED))
	{
		return;
	}

	if (self->client->ps.saberLockTime > level.time)
	{
		return;
	}

	if (self->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
	{
		//it's already turned on.  turn it off.
		WP_ForcePowerStop(self, FP_SPEED);
		return;
	}

	if (self->client->holdingObjectiveItem >= MAX_CLIENTS
		&& self->client->holdingObjectiveItem < ENTITYNUM_WORLD)
	{
		//holding Siege item
		if (g_entities[self->client->holdingObjectiveItem].genericValue15)
		{
			//disables force powers
			return;
		}
	}

	WP_DebounceForceDeactivateTime(self);
	WP_ForcePowerStart(self, FP_SPEED, forceDuration);

	if (self->client->ps.fd.forcePowerLevel[FP_SPEED] < FORCE_LEVEL_3)
	{
		//short burst
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/speed.mp3"));
	}
	else
	{
		//holding it
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/speedloop.wav"));
	}
	G_PlayBoltedEffect(G_EffectIndex("misc/breath.efx"), self, "*head_front");
}

static void ForceHopAnim(gentity_t* self)
{
	const int setAnimOverride = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

	if (self->client->pers.cmd.rightmove > 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_HOP_R, setAnimOverride, 0);
	}
	else if (self->client->pers.cmd.rightmove < 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_HOP_L, setAnimOverride, 0);
	}
	else if (self->client->pers.cmd.forwardmove < 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_HOP_B, setAnimOverride, 0);
	}
	else
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_HOP_F, setAnimOverride, 0);
	}
}

void ForceDashAnimDash(gentity_t* self)
{
	const int setAnimOverride = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

	if (self->client->pers.cmd.rightmove > 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_DASH_R, setAnimOverride, 0);
	}
	else if (self->client->pers.cmd.rightmove < 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_DASH_L, setAnimOverride, 0);
	}
	else if (self->client->pers.cmd.forwardmove < 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_DASH_B, setAnimOverride, 0);
	}
	else
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_DASH_F, setAnimOverride, 0);
	}
}

// Dashing off a ledge flings the player very far (exploited to cross big distances): check the path the dash would
// cover and refuse the dash if the floor drops away before it ends, or if a wall is close ahead.
#define DASH_LEDGE_DROP		64.0f	// a floor further down than this (below a normal step) counts as a ledge
#define DASH_CHECK_STEP		16.0f
extern float pm_friction;

static qboolean Dash_PathRefused(const gentity_t* self)
{
	vec3_t dir = { 0 }, mins = { 0 }, maxs = { 0 }, wallMins = { 0 }, point = { 0 }, down = { 0 };
	trace_t tr = { 0 };

	VectorSet(dir, self->client->ps.velocity[0], self->client->ps.velocity[1], 0);
	const float speed = VectorNormalize(dir);
	if (speed < 1.0f)
	{
		return qfalse;
	}

	// the boost is x4; ground friction (pm_friction per second) takes the extra 3x speed off over this distance,
	// plus the running speed meanwhile and the player's width
	const float dashDist = 3.0f * speed / pm_friction + speed / pm_friction + self->r.maxs[0];

	VectorCopy(self->r.mins, mins);
	VectorCopy(self->r.maxs, maxs);
	VectorCopy(mins, wallMins);
	wallMins[2] += STEPSIZE; // steps and small bumps don't stop the dash

	// the floor under the player (he can be just above it, running down steps)
	float floorZ = self->client->ps.origin[2];
	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		VectorCopy(self->client->ps.origin, down);
		down[2] -= AIR_DASH_MIN_HEIGHT;
		trap->Trace(&tr, self->client->ps.origin, mins, maxs, down, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (!tr.startsolid && tr.fraction < 1.0f)
		{
			floorZ = tr.endpos[2];
		}
	}

	for (float d = DASH_CHECK_STEP; d < dashDist + DASH_CHECK_STEP; d += DASH_CHECK_STEP)
	{
		const float dist = d < dashDist ? d : dashDist;

		VectorMA(self->client->ps.origin, dist, dir, point);

		// a wall: close ahead (first half of the dash) = no dash (no dashing into walls or sliding along them);
		// further away the dash just ends there, nothing further to check
		trap->Trace(&tr, self->client->ps.origin, wallMins, maxs, point, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
		{
			return (qboolean)(dist * tr.fraction < dashDist * 0.5f);
		}

		// the floor along the way may go down a step at a time (down stairs): no floor (a ledge), or more than a step
		// below the floor at the last check, = no dash - else a dash off a ledge carried the player straight out over it
		VectorCopy(point, down);
		down[2] = floorZ - (STEPSIZE + DASH_LEDGE_DROP);
		trap->Trace(&tr, point, mins, maxs, down, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (!tr.startsolid && (tr.fraction >= 1.0f || floorZ - tr.endpos[2] > STEPSIZE))
		{
			return qtrue;
		}
		if (!tr.startsolid)
		{
			floorZ = tr.endpos[2];
		}
	}
	return qfalse;
}

void ForceSpeedDash(gentity_t* self)
{
	// Must be alive
	if (self->health <= 0)
	{
		return;
	}

	if (self->watertype == CONTENTS_WATER)
	{
		return;
	}

	// Must be on the ground - or just above it (running down steps): higher up is the air dash (PM_CheckAirDash)
	qboolean on_ground = self->client->ps.groundEntityNum != ENTITYNUM_NONE ? qtrue : qfalse;
	if (!on_ground)
	{
		trace_t tr = { 0 };
		vec3_t down = { 0 };

		VectorCopy(self->client->ps.origin, down);
		down[2] -= AIR_DASH_MIN_HEIGHT;
		trap->Trace(&tr, self->client->ps.origin, self->r.mins, self->r.maxs, down, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.fraction == 1.0f || tr.startsolid || tr.allsolid)
		{
			return;
		}
		on_ground = qtrue;
	}

	// Cannot dash during ledge moves
	if (PM_InLedgeMove(self->client->ps.legsAnim) == qtrue)
	{
		return;
	}

	// Cannot dash during saber attacks
	if (PM_SaberInAttack(self->client->ps.saberMove) == qtrue)
	{
		return;
	}

	// Cannot dash during kicks
	if (PM_KickMove(self->client->ps.saberMove) == qtrue)
	{
		return;
	}

	// Cannot dash during slope animations
	if (PM_InSlopeAnim(self->client->ps.legsAnim) == qtrue)
	{
		return;
	}

	// Speed debounce (saved absolute time can block dash after load)
	if (self->client->ps.fd.forcePowerDebounce[FP_SPEED] > level.time)
	{
		return;
	}

	// Speed recovery (same issue)
	if (self->client->ps.fd.forceSpeedRecoveryTime >= level.time)
	{
		return;
	}

	// Cannot dash while knocked down
	if (BG_InKnockDown(self->client->ps.legsAnim) == qtrue ||
		PM_InKnockDown(&self->client->ps) == qtrue)
	{
		return;
	}

	// Class restrictions
	if (self->client->NPC_class == CLASS_DROIDEKA ||
		self->client->NPC_class == CLASS_VEHICLE ||
		self->client->NPC_class == CLASS_SBD ||
		self->client->NPC_class == CLASS_OBJECT ||
		self->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		return;
	}

	if ((self->client->ps.forceAllowDeactivateTime < level.time) &&
		(self->client->ps.fd.forcePowersActive & (1 << FP_SPEED)))
	{// stop using it
		WP_ForcePowerStop(self, FP_SPEED);
		return;
	}

	if (self->client->ps.fd.forcePowersActive & (1 << FP_SPEED))
	{
		if (PM_RunningAnim(self->client->ps.legsAnim) == qtrue)
		{
			ForceDashAnimDash(self);
			WP_ForcePowerStop(self, FP_SPEED);
		}
		else
		{
			return;
		}
	}

	// Cannot dash during saberlock
	if (self->client->ps.saberLockTime > level.time)
	{
		return;
	}
	// Note that the above check , so you can still hold the button during a saber lock
	// and have the dash start immediately after the lock ends, which is nice.
	if (!(self->client->ps.communicatingflags & 1 << CF_DASHING))
	{// not actually dashing, so don't start the anim or sound
		return;
	}

	// this is causing problems with the dash anim and sound not playing after loading a save, so I moved it down
	if (!IsPressingDashButton(self))
	{// not actually pressing the button, so don't start the anim or sound
		return;
	}

	if (on_ground)
	{// animate and give the speed boost
		vec3_t dir = { 0 };

		// One boost per dash, as SP. MP thinks once per user command (the client's frame rate), but level.time only
		// moves every server frame, so CF_DASHING stays set for all the commands of that frame: x4, x16, x64...
		// at a high frame rate = blasted across the map.
		if (self->client->dashBoostTime == self->client->ps.dashstartTime)
		{
			return;
		}

		if (Dash_PathRefused(self))
		{// no dashing off ledges or into walls
			return;
		}
		self->client->dashBoostTime = self->client->ps.dashstartTime;

		AngleVectors(self->client->ps.viewangles, dir, NULL, NULL);
		self->client->ps.velocity[0] = self->client->ps.velocity[0] * 4;
		self->client->ps.velocity[1] = self->client->ps.velocity[1] * 4;

		ForceDashAnimDash(self);

		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/dash.mp3"));
	}
	else
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_AFLAG_PACE, 0);
	}
}

void ForceSpeedHop(gentity_t* self)
{
	// Must be alive
	if (self->health <= 0)
	{
		return;
	}

	if (self->watertype == CONTENTS_WATER)
	{
		return;
	}

	// Must be on the ground - or just above it (running down steps): higher up is the air dash (PM_CheckAirDash)
	qboolean on_ground = self->client->ps.groundEntityNum != ENTITYNUM_NONE ? qtrue : qfalse;
	if (!on_ground)
	{
		trace_t tr = { 0 };
		vec3_t down = { 0 };

		VectorCopy(self->client->ps.origin, down);
		down[2] -= AIR_DASH_MIN_HEIGHT;
		trap->Trace(&tr, self->client->ps.origin, self->r.mins, self->r.maxs, down, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.fraction == 1.0f || tr.startsolid || tr.allsolid)
		{
			return;
		}
		on_ground = qtrue;
	}

	// Cannot dash during ledge moves
	if (PM_InLedgeMove(self->client->ps.legsAnim) == qtrue)
	{
		return;
	}

	// Cannot dash during saber attacks
	if (PM_SaberInAttack(self->client->ps.saberMove) == qtrue)
	{
		return;
	}

	// Cannot dash during kicks
	if (PM_KickMove(self->client->ps.saberMove) == qtrue)
	{
		return;
	}

	// Cannot dash during slope animations
	if (PM_InSlopeAnim(self->client->ps.legsAnim) == qtrue)
	{
		return;
	}

	// Speed debounce (saved absolute time can block dash after load)
	if (self->client->ps.fd.forcePowerDebounce[FP_SPEED] > level.time)
	{
		return;
	}

	// Speed recovery (same issue)
	if (self->client->ps.fd.forceSpeedRecoveryTime >= level.time)
	{
		return;
	}

	// Cannot dash while knocked down
	if (BG_InKnockDown(self->client->ps.legsAnim) == qtrue ||
		PM_InKnockDown(&self->client->ps) == qtrue)
	{
		return;
	}

	// Class restrictions
	if (self->client->NPC_class == CLASS_DROIDEKA ||
		self->client->NPC_class == CLASS_VEHICLE ||
		self->client->NPC_class == CLASS_SBD ||
		self->client->NPC_class == CLASS_OBJECT ||
		self->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		return;
	}

	if ((self->client->ps.forceAllowDeactivateTime < level.time) &&
		(self->client->ps.fd.forcePowersActive & (1 << FP_SPEED)))
	{// stop using it
		WP_ForcePowerStop(self, FP_SPEED);
		return;
	}

	if (self->client->ps.fd.forcePowersActive & (1 << FP_SPEED))
	{
		if (PM_RunningAnim(self->client->ps.legsAnim) == qtrue)
		{
			ForceHopAnim(self);
			WP_ForcePowerStop(self, FP_SPEED);
		}
		else
		{
			return;
		}
	}

	// Cannot dash during saberlock
	if (self->client->ps.saberLockTime > level.time)
	{
		return;
	}
	// Note that the above check , so you can still hold the button during a saber lock
	// and have the dash start immediately after the lock ends, which is nice.
	if (!(self->client->ps.communicatingflags & 1 << CF_DASHING))
	{// not actually dashing, so don't start the anim or sound
		return;
	}

	// this is causing problems with the dash anim and sound not playing after loading a save, so I moved it down
	if (!IsPressingDashButton(self))
	{// not actually pressing the button, so don't start the anim or sound
		return;
	}

	if (on_ground)
	{// animate and give the speed boost
		vec3_t dir = { 0 };

		// One boost per dash, as SP. MP thinks once per user command (the client's frame rate), but level.time only
		// moves every server frame, so CF_DASHING stays set for all the commands of that frame: x4, x16, x64...
		// at a high frame rate = blasted across the map.
		if (self->client->dashBoostTime == self->client->ps.dashstartTime)
		{
			return;
		}

		if (Dash_PathRefused(self))
		{// no dashing off ledges or into walls
			return;
		}
		self->client->dashBoostTime = self->client->ps.dashstartTime;

		AngleVectors(self->client->ps.viewangles, dir, NULL, NULL);
		self->client->ps.velocity[0] = self->client->ps.velocity[0] * 4;
		self->client->ps.velocity[1] = self->client->ps.velocity[1] * 4;

		ForceHopAnim(self);

		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/player/gravel_land.mp3"));
	}
	else
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_FORCEINAIR1, SETANIM_AFLAG_PACE, 0);
	}
}

void ForceSeeing(gentity_t* self)
{
	if (self->health <= 0)
	{
		return;
	}

	if (self->client->ps.forceAllowDeactivateTime < level.time &&
		self->client->ps.fd.forcePowersActive & 1 << FP_SEE)
	{
		WP_ForcePowerStop(self, FP_SEE);
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_SEE))
	{
		return;
	}

	self->client->ps.forceAllowDeactivateTime = level.time + 1500;

	WP_ForcePowerStart(self, FP_SEE, 0);

	if (self->client->ps.saberLockTime < level.time && !PM_InKnockDown(&self->client->ps))
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_FORCE_DRAIN_HOLD,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		self->client->ps.weaponTime = self->client->ps.torsoTimer;
		self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
		self->client->ps.saberBlocked = BLOCKED_NONE;
	}

	G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/see.wav"));
	G_Sound(self, TRACK_CHANNEL_5, seeLoopSound);
}

void ForceProtect(gentity_t* self)
{
	if (self->health <= 0)
	{
		return;
	}

	if (self->client->ps.forceAllowDeactivateTime < level.time &&
		self->client->ps.fd.forcePowersActive & 1 << FP_PROTECT)
	{
		WP_ForcePowerStop(self, FP_PROTECT);
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_PROTECT))
	{
		return;
	}

	// Make sure to turn off Force Rage.
	if (self->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
	{
		WP_ForcePowerStop(self, FP_RAGE);
	}

	self->client->ps.forceAllowDeactivateTime = level.time + 1500;

	WP_ForcePowerStart(self, FP_PROTECT, 0);

	if (self->client->ps.saberLockTime < level.time && !PM_InKnockDown(&self->client->ps))
	{
		if (self->client->ps.fd.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_1)
		{
			//level 2 only does it on torso (can keep running)
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_FORCE_PROTECT_FAST,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
		else
		{
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_FORCE_PROTECT,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
		self->client->ps.weaponTime = self->client->ps.torsoTimer;
		self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
		self->client->ps.saberBlocked = BLOCKED_NONE;
	}

	G_PreDefSound(self->client->ps.origin, PDSOUND_PROTECT);
	G_Sound(self, TRACK_CHANNEL_3, protectLoopSound);
}

void ForceAbsorb(gentity_t* self)
{
	if (self->health <= 0)
	{
		return;
	}

	if (self->client->ps.forceAllowDeactivateTime < level.time &&
		self->client->ps.fd.forcePowersActive & 1 << FP_ABSORB)
	{
		WP_ForcePowerStop(self, FP_ABSORB);
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_ABSORB))
	{
		return;
	}

	// Make sure to turn off Force Rage and Force Protection.
	if (self->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
	{
		WP_ForcePowerStop(self, FP_RAGE);
	}

	self->client->ps.forceAllowDeactivateTime = level.time + 1500;

	WP_ForcePowerStart(self, FP_ABSORB, 0);

	if (self->client->ps.saberLockTime < level.time && !PM_InKnockDown(&self->client->ps))
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_FORCE_ABSORB,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		self->client->ps.weaponTime = self->client->ps.torsoTimer;
		self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
		self->client->ps.saberBlocked = BLOCKED_NONE;
	}

	G_PreDefSound(self->client->ps.origin, PDSOUND_ABSORB);
	G_Sound(self, TRACK_CHANNEL_3, absorbLoopSound);
}

void ForceRage(gentity_t* self)
{
	if (self->health <= 0)
	{
		return;
	}

	if (self->client->ps.forceAllowDeactivateTime < level.time &&
		self->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
	{
		WP_ForcePowerStop(self, FP_RAGE);
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_RAGE))
	{
		return;
	}

	if (self->client->ps.fd.forceRageRecoveryTime >= level.time)
	{
		return;
	}

	if (self->r.svFlags & SVF_BOT && self->client->ps.weapon == WP_SABER) //npc force use limit
	{
		if (self->client->ps.fd.blockPoints < 75 || self->client->ps.fd.forcePower < 75)
		{
			return;
		}
	}

	if (self->s.number < MAX_CLIENTS
		&& self->health < 25)
	{
		//have to have at least 25 health to start it
		return;
	}

	if (self->health < 10)
	{
		return;
	}

	// Make sure to turn off Force Protection and Force Absorb.
	if (self->client->ps.fd.forcePowersActive & 1 << FP_PROTECT)
	{
		WP_ForcePowerStop(self, FP_PROTECT);
	}
	if (self->client->ps.fd.forcePowersActive & 1 << FP_ABSORB)
	{
		WP_ForcePowerStop(self, FP_ABSORB);
	}

	self->client->ps.forceAllowDeactivateTime = level.time + 1500;

	WP_ForcePowerStart(self, FP_RAGE, 0);

	if (self->client->ps.saberLockTime < level.time && !PM_InKnockDown(&self->client->ps))
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_FORCE_RAGE,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		self->client->ps.weaponTime = self->client->ps.torsoTimer;
		self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
		self->client->ps.saberBlocked = BLOCKED_NONE;
	}

	if (self->client->pers.botclass == BCLASS_CHEWIE
		|| self->client->pers.botclass == BCLASS_WOOKIE
		|| self->client->pers.botclass == BCLASS_WOOKIEMELEE || self->client->NPC_class == CLASS_WOOKIE)
	{
		G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/chewbacca/misc/death2.mp3");
	}
	else
	{
		G_SoundOnEnt(self, CHAN_VOICE, "sound/weapons/force/rage.mp3");
	}

	G_Sound(self, TRACK_CHANNEL_4, G_SoundIndex("sound/weapons/force/rage.mp3"));
	G_Sound(self, TRACK_CHANNEL_3, rageLoopSound);

	G_PlayBoltedEffect(G_EffectIndex("misc/breath.efx"), self, "*head_front"); // as SP ("misc/breathSith" is in no pak)
}

static qboolean ForceLightningCheckattack(const gentity_t* self)
{
	if (self->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING
		|| self->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_OLD
		|| self->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_NEW
		|| self->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_START
		|| self->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_HOLD
		|| self->client->ps.torsoAnim == BOTH_FORCELIGHTNING_START
		|| self->client->ps.torsoAnim == BOTH_FORCELIGHTNING_HOLD
		|| self->client->ps.torsoAnim == BOTH_FORCELIGHTNING)
	{
		return qtrue;
	}
	return qfalse;
}

void ForceLightning(gentity_t* self)
{
	if (self->health <= 0)
	{
		return;
	}
	if (BG_InKnockDown(self->client->ps.legsAnim) || self->client->ps.leanofs || PM_InKnockDown(&self->client->ps))
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}
	if (self->s.number < MAX_CLIENTS && in_camera)
	{
		//can't force lightning when zoomed in or in cinematic (any player; it was client 0 only)
		return;
	}

	if (self->r.svFlags & SVF_BOT && self->client->ps.weapon == WP_SABER) //npc force use limit
	{
		if (self->client->ps.weapon == WP_SABER && self->client->ps.fd.blockPoints < 75 || self->client->ps.fd.
			forcePower < 75 || !WP_ForcePowerUsable(self, FP_LIGHTNING))
		{
			return;
		}
	}
	else
	{
		if (self->client->ps.fd.forcePower < 25 || !WP_ForcePowerUsable(self, FP_LIGHTNING))
		{
			return;
		}
	}

	if (self->client->ps.fd.forcePowerDebounce[FP_LIGHTNING] > level.time)
	{
		//stops it while using it and also after using it, up to 3 second delay
		return;
	}
	if (self->client->ps.saberLockTime > level.time)
	{
		//FIXME: can this be a way to break out?
		return;
	}
	if (self->client->ps.userInt3 & 1 << FLAG_PREBLOCK)
	{
		return;
	}
	if (self->client->ps.weaponTime > 0 && (!PM_SaberInParry(self->client->ps.saberMove) || !(self->client->ps.userInt3
		& 1 << FLAG_PREBLOCK)))
	{
		return;
	}
	// Make sure to turn off Force Protection and Force Absorb.
	if (self->client->ps.fd.forcePowersActive & 1 << FP_PROTECT)
	{
		WP_ForcePowerStop(self, FP_PROTECT);
	}
	if (self->client->ps.fd.forcePowersActive & 1 << FP_ABSORB)
	{
		WP_ForcePowerStop(self, FP_ABSORB);
	}
	if (self->client->ps.fd.forcePowersActive & 1 << FP_SEE)
	{
		WP_ForcePowerStop(self, FP_SEE);
	}

	BG_ClearRocketLock(&self->client->ps);

	//Shoot lightning from hand
	//using grip anim now, to extend the burst time
	self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
	self->client->ps.forceHandExtendTime = level.time + 20000;

	// (the start sound played twice here - G_SoundOnEnt plus G_Sound below; DH 2026-11-03)
	if (self->client->ps.fd.forcePowerLevel[FP_LIGHTNING] < FORCE_LEVEL_2)
	{
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/lightning3.wav"));
	}
	else
	{
		//holding it
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/lightning2.wav"));
	}

	WP_ForcePowerStart(self, FP_LIGHTNING, 500);
}

static qboolean melee_block_lightning_counter_force(gentity_t* attacker, const gentity_t* defender, int attackPower)
{
	//generically checks to see if the defender is able to block an attack from this attacker
	if (!manual_forceblocking(defender))
	{
		return qfalse;
	}

	if (!WalkCheck(defender) || defender->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't block  Force power while running or in mid-air
		return qfalse;
	}
	if (!(defender->client->ps.fd.forcePowersKnown & 1 << FP_ABSORB))
	{
		//doesn't have absorb
		return qfalse;
	}

	return qtrue;
}

static qboolean melee_block_lightning(gentity_t* attacker, gentity_t* defender)
{
	const qboolean melee_light_block = qtrue;

	if (defender->client->ps.weapon == WP_SABER
		|| defender->client->ps.saberHolstered == 2
		|| defender->client->ps.saberInFlight)
	{
		return qfalse;
	}

	if (!melee_block_lightning_counter_force(attacker, defender, FP_LIGHTNING))
	{
		return qfalse;
	}

	if (!defender || !defender->client || !attacker || !attacker->client)
	{
		return qfalse;
	}

	if (!InFront(attacker->client->ps.origin, defender->client->ps.origin, defender->client->ps.viewangles, -0.7f))
		//can't block behind us while hand blocking.
	{
		//not facing the lightning attacker
		return qfalse;
	}
	//determine the cost to block the lightning
	const int fp_hand_block_cost = Q_irand(1, 3);

	if (defender->client->ps.fd.forcePower < 20)
	{
		return qfalse;
	}

	if (melee_light_block)
	{
		G_SetAnim(defender, &defender->client->pers.cmd, SETANIM_TORSO, BOTH_FORCE_2HANDEDLIGHTNING,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		defender->client->ps.weaponTime = Q_irand(300, 600);
		G_PlayBoltedEffect(G_EffectIndex("force/HBlockLightning.efx"), defender, "*r_hand");
		WP_ForcePowerDrain(&defender->client->ps, FP_ABSORB, fp_hand_block_cost);
		G_PlayBoltedEffect(G_EffectIndex("force/HBlockLightning.efx"), defender, "*l_hand");
	}
	return qtrue;
}

static qboolean saber_block_lightning(const gentity_t* attacker, const gentity_t* defender)
{
	//defender is attempting to block lightning.  Try to do it.
	const qboolean is_holding_block_button_and_attack = defender->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK
		? qtrue
		: qfalse; //Active Blocking
	int fp_block_cost = 0;
	const qboolean saber_light_block = qtrue;

	if (!manual_saberblocking(defender))
	{
		return qfalse;
	}

	if (!defender || !defender->client || !attacker || !attacker->client)
	{
		return qfalse;
	}

	if (!InFront(attacker->client->ps.origin, defender->client->ps.origin, defender->client->ps.viewangles, -0.7f))
		//can't block behind us while hand blocking.
	{
		//not facing the lightning attacker
		return qfalse;
	}

	//determine the cost to block the lightning
	if (defender->client && defender->r.svFlags & SVF_BOT)
	{
		fp_block_cost = Q_irand(1, 3);
	}
	else
	{
		fp_block_cost = 1;
	}

	if (defender->client->ps.fd.forcePower < 10)
	{
		return qfalse;
	}

	if (saber_light_block)
	{
		if (is_holding_block_button_and_attack)
		{
			PM_AddBlockFatigue(&defender->client->ps, fp_block_cost);
		}
		else
		{
			WP_ForcePowerDrain(&defender->client->ps, FP_ABSORB, fp_block_cost);
		}
	}
	return qtrue;
}

static qboolean WP_NoForceMaster(const gentity_t* ent)
{
	static const char* const masters[] = { "Yoda", "Ep1_Yoda", "Ep2_Yoda", "Ep3_Yoda", "md_yoda", "md_yoda_ep2",
		"md_yoda_ot", "md_yoda_hr" };

	if (ent->NPC && ent->NPC->aiFlags2 & NPCAI2_FORCE_USER)
	{
		return qtrue;
	}
	for (int i = 0; i < (int)ARRAY_LEN(masters); i++)
	{
		if (!Q_stricmp(masters[i], ent->NPC_type))
		{
			return qtrue;
		}
	}
	return qfalse;
}

static void WP_NoForceLightningReact(const gentity_t* self, gentity_t* traceEnt, const vec3_t dir)
{
	playerState_t* ps = &traceEnt->client->ps;

	// (2026-12-23) as SP: a cutscene's script has his body - it holds his torso a frame before the camera is on
	if (in_camera || ps->torsoTimer == -1 || traceEnt->health <= 0 || (ps->eFlags & EF_DEAD) || ps->pm_type == PM_DEAD)
	{
		return;
	}
	const qboolean master = WP_NoForceMaster(traceEnt);
	vec3_t from, at;
	VectorCopy(self->r.currentOrigin, from);
	VectorCopy(traceEnt->r.currentOrigin, at);
	const qboolean facing = InFOV3(from, at, ps->viewangles, 20, 35);

	if (master && ps->weapon == WP_SABER && !BG_SabersOff(ps) && !ps->saberInFlight
		&& (ps->saberMove == LS_READY || PM_SaberInParry(ps->saberMove) || PM_SaberInReturn(ps->saberMove))
		&& facing && !PM_InKnockDown(ps) && !PM_SuperBreakLoseAnim(ps->torsoAnim)
		&& !PM_SuperBreakWinAnim(ps->torsoAnim) && !PM_SaberInSpecialAttack(ps->torsoAnim)
		&& !PM_InSpecialJump(ps->torsoAnim))
	{
		vec3_t fwd, right, up, end;
		const bladeInfo_t* blade = &traceEnt->client->saber[0].blade[0];
		int anim;

		VectorScale(dir, -1.0f, fwd);
		MakeNormalVectors(fwd, right, up);
		VectorMA(fwd, Q_irand(0, 360), right, fwd);
		VectorMA(fwd, Q_irand(0, 360), up, fwd);
		VectorNormalize(fwd);
		VectorMA(blade->muzzlePoint, blade->length * Q_flrand(0.0f, 1.0f), blade->muzzleDir, end);
		G_PlayEffectID(G_EffectIndex("saber/fizz.efx"), end, fwd);
		switch (ps->fd.saberAnimLevel)
		{
		case SS_DUAL:
			anim = BOTH_P6_S6_T_;
			break;
		case SS_STAFF:
			anim = BOTH_P7_S7_T_;
			break;
		default:
			anim = BOTH_P1_S1_T_;
			break;
		}
		NPC_SetAnim(traceEnt, SETANIM_TORSO, anim, SETANIM_AFLAG_PACE);
		ps->weaponTime = Q_irand(300, 600);
	}
	else if (master && (ps->weapon == WP_MELEE || ps->weapon == WP_NONE || (ps->weapon == WP_SABER && BG_SabersOff(ps)))
		&& !PM_InKnockDown(ps) && !PM_InRoll(ps) && ps->groundEntityNum != ENTITYNUM_NONE
		&& !PM_RunningAnim(ps->legsAnim) && facing)
	{
		NPC_SetAnim(traceEnt, SETANIM_TORSO, BOTH_FORCE_2HANDEDLIGHTNING_HOLD, SETANIM_AFLAG_PACE);
		ps->weaponTime = Q_irand(300, 600);
		if (traceEnt->enemy && traceEnt->ghoul2)
		{
			G_PlayBoltedEffect(G_EffectIndex("force/HBlockLightning.efx"), traceEnt, "*r_hand");
			G_PlayBoltedEffect(G_EffectIndex("force/HBlockLightning.efx"), traceEnt, "*l_hand");
			ps->powerups[PW_MEDITATE] = level.time + ps->torsoTimer + 5000;
		}
	}
	else
	{
		NPC_SetAnim(traceEnt, SETANIM_TORSO, BOTH_WIND, SETANIM_AFLAG_PACE);
		ps->weaponTime = Q_irand(300, 600);
		ps->powerups[PW_MEDITATE] = level.time + ps->torsoTimer + 5000;
	}
}

static void force_lightning_damage(gentity_t* self, gentity_t* traceEnt, vec3_t dir, const float dist, const float dot, vec3_t impact_point)
{
	// (2026-12-22) as SP ("an enemy or object"): an NPC's lightning passes by his own people - it hurt and threw about whoever
	// stood in front of him, also the other actors of a cutscene
	if (self->NPC && traceEnt && traceEnt->client && traceEnt->client->playerTeam == self->client->playerTeam
		&& self->client->playerTeam != NPCTEAM_FREE && self->client->playerTeam != NPCTEAM_SOLO
		&& self->enemy != traceEnt && traceEnt->enemy != self && traceEnt->client->NPC_class != CLASS_GUARD)
	{
		return;
	}

	self->client->dangerTime = level.time;
	self->client->ps.eFlags &= ~EF_INVULNERABLE;
	self->client->invulnerableTimer = 0;

	if (traceEnt && traceEnt->takedamage)
	{
		if (!traceEnt->client && traceEnt->s.eType == ET_NPC)
		{
			if (traceEnt->s.genericenemyindex < level.time)
			{
				traceEnt->s.genericenemyindex = level.time + 2000;
			}
		}
		// the damage as SP's ForceLightningDamage(_MD): at level 3 more if closer and more in front, twice that with both
		// hands; at levels 1 and 2 a flat 1..3. Here the level test was missing and every one-handed hit was rolled 1..3
		// again, also at level 3 (DH 2026-12-12: like SP in all MP modes)
		int dmg;
		if (self->client->ps.fd.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_2)
		{
			//more damage if closer and more in front
			dmg = 1;

			if (self->client->NPC_class == CLASS_REBORN && self->client->ps.weapon == WP_NONE)
			{
				//Cultist: looks fancy, but does less damage
			}
			else
			{
				if (dist < 100)
				{
					dmg += 2;
				}
				else if (dist < 200)
				{
					dmg += 1;
				}
				if (dot > 0.9f)
				{
					dmg += 2;
				}
				else if (dot > 0.7f)
				{
					dmg += 1;
				}
			}

			if (BG_UnstyleAnim(self->client->ps.torsoAnim) == BOTH_FORCE_2HANDEDLIGHTNING
				|| self->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_OLD
				|| self->client->ps.torsoAnim == BOTH_FORCE_2HANDEDLIGHTNING_NEW
				|| BG_UnstyleAnim(self->client->ps.torsoAnim) == BOTH_FORCE_2HANDEDLIGHTNING_START
				|| BG_UnstyleAnim(self->client->ps.torsoAnim) == BOTH_FORCE_2HANDEDLIGHTNING_HOLD
				|| BG_UnstyleAnim(self->client->ps.torsoAnim) == BOTH_FORCE_2HANDEDLIGHTNING_RELEASE)
			{
				//jackin' 'em up, Palpatine-style
				dmg *= 2;
			}
		}
		else
		{
			dmg = Q_irand(1, 3);
		}
		if (self->client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER)
		{
			// MP only (no SP counterpart): this bot class's lightning stays at 1..2
			dmg = Q_irand(1, 2);
		}

		if (!traceEnt->client)
		{
			// as SP's ForceLightningDamage, the lightning hurts "an enemy or object" - a breakable, a force field's post, a
			// map's trip mine. Only clients were hurt here: t2_dpred's field posts and mines took no damage (DH 2026-12-12)
			G_Damage(traceEnt, self, self, dir, impact_point, dmg, DAMAGE_NO_KNOCKBACK, MOD_FORCE_LIGHTNING);
			return;
		}
		if (traceEnt->client)
		{
			if (traceEnt->client->noLightningTime >= level.time)
			{
				//give them power and don't hurt them.
				traceEnt->client->ps.fd.forcePower++;
				if (traceEnt->client->ps.fd.forcePower > traceEnt->client->ps.fd.forcePowerMax)
				{
					traceEnt->client->ps.fd.forcePower = traceEnt->client->ps.fd.forcePowerMax;
				}
				return;
			}
			if (WP_NPCNoForce(traceEnt, FP_LIGHTNING))
			{
				WP_NoForceLightningReact(self, traceEnt, dir);
				return;
			}
			if (traceEnt->NPC && traceEnt->flags & FL_NOTARGET)
			{
				return; // (2026-12-23, as SP) a script's SET_NOTARGET: the lightning leaves him alone
			}
			if (ForcePowerUsableOn(self, traceEnt, FP_LIGHTNING))
			{
				// absorb dampens the lightning as in SP's ForceLightningDamage: a quarter or half of it, none at a level
				// as high as the lightning's. Lightning was missing from what absorb takes here (DH 2026-12-12)
				const int mod_power_level = wp_absorb_conversion(traceEnt,
					traceEnt->client->ps.fd.forcePowerLevel[FP_ABSORB], FP_LIGHTNING,
					self->client->ps.fd.forcePowerLevel[FP_LIGHTNING], 1);

				if (mod_power_level != -1)
				{
					if (!mod_power_level)
					{
						dmg = 0;
					}
					else if (mod_power_level == 1)
					{
						dmg = (int)floor((float)dmg / 4.0f);
					}
					else if (mod_power_level == 2)
					{
						dmg = (int)floor((float)dmg / 2.0f);
					}
				}
				if (traceEnt->client->NPC_class == CLASS_ASSASSIN_DROID && traceEnt->flags & FL_SHIELDED)
				{
					dmg = 0; // (2026-12-23) as SP: his shield stops it
				}
				const qboolean saber_lightning_blocked = saber_block_lightning(self, traceEnt);
				const qboolean hand_lightning_blocked = melee_block_lightning(self, traceEnt);

				if (dmg && !saber_lightning_blocked && !hand_lightning_blocked)
				{
					if (traceEnt->s.weapon != WP_EMPLACED_GUN && class_is_gunner(traceEnt))
					{
						G_Damage(traceEnt, self, self, dir, impact_point, dmg, DAMAGE_LIGHNING_KNOCKBACK,
							MOD_FORCE_LIGHTNING);
					}
					if (traceEnt->s.weapon == WP_SABER)
					{
						G_Damage(traceEnt, self, self, dir, impact_point, dmg, DAMAGE_LIGHNING_KNOCKBACK,
							MOD_FORCE_LIGHTNING);
					}
					else
					{
						G_Damage(traceEnt, self, self, dir, impact_point, dmg, DAMAGE_NO_KNOCKBACK,
							MOD_FORCE_LIGHTNING);
					}
					g_disintegratingHit = ENTITYNUM_NONE;

					if (traceEnt->s.weapon != WP_EMPLACED_GUN)
					{
						if (traceEnt && traceEnt->health <= 35 && !class_is_gunner(traceEnt))
						{
							traceEnt->client->stunDamage = 9;
							traceEnt->client->stunTime = level.time + 1000;

							// the event only starts the stunned player's 5 s wonky view (cg_event.c): one a second per
							// living target is plenty - it was one per hit (every 50 ms, from every lightning user,
							// corpses included)
							if (traceEnt->health > 0 && traceEnt->client->stunEventTime <= level.time)
							{
								traceEnt->client->stunEventTime = level.time + 1000;
								gentity_t* tent = G_TempEntity(traceEnt->r.currentOrigin, EV_STUNNED);
								tent->s.owner = traceEnt->s.number;
							}
						}

						if (traceEnt->client->ps.stats[STAT_HEALTH] <= 0 && class_is_gunner(traceEnt))
						{
							VectorClear(traceEnt->client->ps.lastHitLoc);
							VectorClear(traceEnt->client->ps.velocity);

							traceEnt->client->ps.eFlags |= EF_DISINTEGRATION;
							traceEnt->r.contents = 0;

							traceEnt->think = G_FreeEntity;
							traceEnt->nextthink = level.time;
						}

						if ((PM_RunningAnim(traceEnt->client->ps.legsAnim) ||
							PM_SaberInKata(traceEnt->client->ps.saberMove) ||
							PM_InKataAnim(traceEnt->client->ps.torsoAnim)) &&
							traceEnt->client->ps.stats[STAT_HEALTH] > 1)
						{
							G_KnockOver(traceEnt, self, dir, 25, qtrue);
						}
						else if (traceEnt->client->ps.groundEntityNum == ENTITYNUM_NONE &&
							traceEnt->client->ps.stats[STAT_HEALTH] > 1)
						{
							G_Throw(traceEnt, dir, 2);
							G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_BOTH,
								Q_irand(BOTH_SLAPDOWNRIGHT, BOTH_SLAPDOWNLEFT),
								SETANIM_AFLAG_PACE, 0);
						}
						else
						{
							if (!PM_RunningAnim(traceEnt->client->ps.legsAnim) &&
								!PM_InKnockDown(&traceEnt->client->ps) &&
								traceEnt->client->ps.groundEntityNum != ENTITYNUM_NONE &&
								traceEnt->client->ps.stats[STAT_HEALTH] > 1)
							{
								if (traceEnt->client->ps.stats[STAT_HEALTH] < 75)
								{
									G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO,
										BOTH_COWER1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
								}
								else if (traceEnt->client->ps.stats[STAT_HEALTH] < 50)
								{
									G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO,
										BOTH_SONICPAIN_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
								}
								else
								{
									G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO,
										BOTH_FACEPROTECT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
								}
							}
							else
							{
								if (traceEnt->client->ps.stats[STAT_HEALTH] < 2 &&
									class_is_gunner(traceEnt))
								{
									vec3_t defaultDir = { 0 };
									VectorSet(defaultDir, 0, 0, 1);
									G_PlayEffectID(G_EffectIndex("force/Lightningkill.efx"),
										traceEnt->r.currentOrigin, defaultDir);
								}
							}
						}
					}
				}

				if (traceEnt->client)
				{
					if (!Q_irand(0, 2))
					{
						G_Sound(traceEnt, CHAN_BODY,
							G_SoundIndex(va("sound/weapons/force/lightninghit%d.mp3", Q_irand(1, 3))));
					}

					if (traceEnt->client && traceEnt->client->ps.powerups[PW_CLOAKED])
					{
						//disable cloak temporarily
						Jedi_Decloak(traceEnt);
						traceEnt->client->cloakToggleTime = level.time + Q_irand(3000, 10000);
					}

					const class_t npc_class = traceEnt->client->NPC_class;
					const bclass_t botclass = traceEnt->client->pers.botclass;

					if (traceEnt->health <= 0 || (botclass == BCLASS_SEEKER || botclass == BCLASS_SBD ||
						botclass == BCLASS_MANDOLORIAN || botclass == BCLASS_MANDOLORIAN1 || botclass ==
						BCLASS_MANDOLORIAN2 ||
						botclass == BCLASS_BOBAFETT || botclass == BCLASS_BATTLEDROID || botclass == BCLASS_DROIDEKA))
					{
						traceEnt->client->ps.electrifyTime = level.time + 4000;
					}
					else if (traceEnt->health <= 0 || (npc_class == CLASS_SEEKER || npc_class == CLASS_PROBE ||
						npc_class == CLASS_MOUSE || npc_class == CLASS_GONK || npc_class == CLASS_R2D2 || npc_class ==
						CLASS_REMOTE ||
						npc_class == CLASS_R5D2 || npc_class == CLASS_PROTOCOL || npc_class == CLASS_MARK1 ||
						npc_class == CLASS_SBD || npc_class == CLASS_BATTLEDROID || npc_class == CLASS_DROIDEKA ||
						npc_class == CLASS_MARK2 || npc_class == CLASS_INTERROGATOR || npc_class == CLASS_ATST ||
						npc_class == CLASS_SENTRY || npc_class == CLASS_ASSASSIN_DROID))
					{
						// special droid only behaviors
						traceEnt->client->ps.electrifyTime = level.time + 4000;
					}
					else if (traceEnt->client->ps.electrifyTime < level.time + 400 && !saber_lightning_blocked && !
						hand_lightning_blocked)
					{
						//only update every 400ms to reduce bandwidth usage (as it is passing a 32-bit time value)
						traceEnt->client->ps.electrifyTime = level.time + 3000;
					}

					if (traceEnt->client
						&& traceEnt->health > 0
						&& traceEnt->NPC
						&& traceEnt->client->ps.weapon == WP_SABER)
					{
						if (manual_saberblocking(traceEnt)
							&& traceEnt->client->ps.fd.forcePower > 20
							&& !traceEnt->client->ps.saberHolstered
							&& !traceEnt->client->ps.saberInFlight //saber in hand
							&& InFOV3(self->r.currentOrigin, traceEnt->r.currentOrigin,
								traceEnt->client->ps.viewangles,
								20, 35) //I'm in front of them
							&& !PM_InKnockDown(&traceEnt->client->ps))
						{
							//saber can block lightning
							const int rsaber_num = 0;
							const int rblade_num = 0;
							traceEnt->client->saber[rsaber_num].blade[rblade_num].storageTime = level.time;
							if (saber_lightning_blocked && !hand_lightning_blocked)
							{
								const float chanceOfFizz = flrand(0.0f, 1.0f);
								vec3_t ang = { 0, 0, 0 };
								ang[0] = flrand(0, 360);
								ang[1] = flrand(0, 360);
								ang[2] = flrand(0, 360);
								if (chanceOfFizz > 0)
								{
									vec3_t end2 = { 0 };
									VectorMA(traceEnt->client->saber[rsaber_num].blade[rblade_num].muzzlePoint,
										traceEnt->client->saber[rsaber_num].blade[rblade_num].lengthMax *
										flrand(0, 1),
										traceEnt->client->saber[rsaber_num].blade[rblade_num].muzzleDir, end2);
									if (traceEnt->client->ps.fd.blockPoints > 50)
									{
										G_PlayEffectID(G_EffectIndex("saber/saber_Lightninghit.efx"), end2, ang);
									}
									else
									{
										G_PlayEffectID(G_EffectIndex("saber/fizz.efx"), end2, ang);
									}
								}
								switch (traceEnt->client->ps.fd.saberAnimLevel)
								{
								case SS_DUAL:
									G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_T_,
										SETANIM_AFLAG_PACE, 0);
									break;
								case SS_STAFF:
									G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_T_,
										SETANIM_AFLAG_PACE, 0);
									break;
								case SS_FAST:
								case SS_TAVION:
								case SS_STRONG:
								case SS_DESANN:
								case SS_BLASTER: // SS_BLASTER (2026-10-14)
								case SS_MEDIUM:
									G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_,
										SETANIM_AFLAG_PACE, 0);
									break;
								case SS_NONE:
								default:
									G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_,
										SETANIM_AFLAG_PACE, 0);
									break;
								}
								traceEnt->client->ps.weaponTime = Q_irand(300, 600);
							}
							else
							{
								dmg = 1;
							}
						}
					}
					else if (traceEnt->client->ps.weapon == WP_SABER)
					{
						//Serenitysabersystems saber can block lightning
						const int rsaber_num = 0;
						const int rblade_num = 0;
						traceEnt->client->saber[rsaber_num].blade[rblade_num].storageTime = level.time;
						if (saber_lightning_blocked && !hand_lightning_blocked)
						{
							const float chanceOfFizz = flrand(0.0f, 1.0f);
							vec3_t ang = { 0, 0, 0 };
							ang[0] = flrand(0, 360);
							ang[1] = flrand(0, 360);
							ang[2] = flrand(0, 360);
							if (chanceOfFizz > 0)
							{
								vec3_t end2 = { 0 };
								VectorMA(traceEnt->client->saber[rsaber_num].blade[rblade_num].muzzlePoint,
									traceEnt->client->saber[rsaber_num].blade[rblade_num].lengthMax * flrand(0, 1),
									traceEnt->client->saber[rsaber_num].blade[rblade_num].muzzleDir, end2);
								if (traceEnt->client->ps.fd.blockPoints > 50)
								{
									G_PlayEffectID(G_EffectIndex("saber/saber_Lightninghit.efx"), end2, ang);
								}
								else
								{
									G_PlayEffectID(G_EffectIndex("saber/fizz.efx"), end2, ang);
								}
							}
							switch (traceEnt->client->ps.fd.saberAnimLevel)
							{
							case SS_DUAL:
								G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_T_,
									SETANIM_AFLAG_PACE, 0);
								break;
							case SS_STAFF:
								G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_T_,
									SETANIM_AFLAG_PACE, 0);
								break;
							case SS_FAST:
							case SS_TAVION:
							case SS_STRONG:
							case SS_DESANN:
							case SS_BLASTER: // SS_BLASTER (2026-10-14)
							case SS_MEDIUM:
								G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_,
									SETANIM_AFLAG_PACE, 0);
								break;
							case SS_NONE:
							default:
								G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_,
									SETANIM_AFLAG_PACE, 0);
								break;
							}
							traceEnt->client->ps.weaponTime = Q_irand(300, 600);
						}
						else
						{
							dmg = 1;
						}
					}
					else if (traceEnt->client->ps.weapon == WP_NONE
						|| traceEnt->client->ps.weapon == WP_MELEE
						&& traceEnt->client->ps.fd.forcePower > 20
						&& InFront(self->client->ps.origin, traceEnt->client->ps.origin,
							traceEnt->client->ps.viewangles, -0.7f))
					{
						if (hand_lightning_blocked && !saber_lightning_blocked)
						{
							dmg = 0;
						}
						else
						{
							dmg = 1;
						}
					}
					else if (traceEnt && traceEnt->client && traceEnt->client->NPC_class == CLASS_GALAK)
					{
						if (traceEnt->client->ps.powerups[PW_GALAK_SHIELD])
						{
							//has shield up
							dmg = 0;
						}
					}
				}
			}
		}
	}
}

static void force_shoot_lightning(gentity_t* self)
{
	trace_t tr = { 0 };
	vec3_t forward = { 0 };
	gentity_t* traceEnt = NULL;

	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}
	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
	VectorNormalize(forward);

	if (self->client->ps.fd.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_2)
	{
		vec3_t center = { 0 };
		vec3_t mins = { 0 };
		vec3_t maxs = { 0 };
		vec3_t v = { 0 };
		const float radius = FORCE_LIGHTNING_RADIUS;
		float dot = 0.0f;
		static gentity_t* entity_list[MAX_GENTITIES];
		static int iEntityList[MAX_GENTITIES];
		int i = 0;

		VectorCopy(self->client->ps.origin, center);
		for (i = 0; i < 3; i++)
		{
			mins[i] = center[i] - radius;
			maxs[i] = center[i] + radius;
		}
		const int num_listed_entities = trap->EntitiesInBox(mins, maxs, iEntityList, MAX_GENTITIES);

		i = 0;
		while (i < num_listed_entities)
		{
			entity_list[i] = &g_entities[iEntityList[i]];

			i++;
		}

		for (int e = 0; e < num_listed_entities; e++)
		{
			vec3_t size = { 0 };
			vec3_t ent_org = { 0 };
			vec3_t dir = { 0 };
			traceEnt = entity_list[e];

			if (!traceEnt)
				continue;
			if (traceEnt == self)
				continue;
			if (traceEnt->r.ownerNum == self->s.number && traceEnt->s.weapon != WP_THERMAL) //can push your own thermals
				continue;
			if (!traceEnt->inuse)
				continue;
			if (!traceEnt->takedamage)
				continue;
			//if (traceEnt->health <= 0)//no torturing corpses
			//	continue;
			if (!g_friendlyFire.integer && OnSameTeam(self, traceEnt))
				continue;
			//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
			// find the distance from the edge of the bounding box
			for (i = 0; i < 3; i++)
			{
				if (center[i] < traceEnt->r.absmin[i])
				{
					v[i] = traceEnt->r.absmin[i] - center[i];
				}
				else if (center[i] > traceEnt->r.absmax[i])
				{
					v[i] = center[i] - traceEnt->r.absmax[i];
				}
				else
				{
					v[i] = 0;
				}
			}

			VectorSubtract(traceEnt->r.absmax, traceEnt->r.absmin, size);
			VectorMA(traceEnt->r.absmin, 0.5, size, ent_org);

			//see if they're in front of me
			//must be within the forward cone
			VectorSubtract(ent_org, center, dir);
			VectorNormalize(dir);
			if ((dot = DotProduct(dir, forward)) < 0.5)
				continue;

			//must be close enough
			const float dist = VectorLength(v);
			if (dist >= radius)
			{
				continue;
			}

			//in PVS?
			if (!traceEnt->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
			{
				//must be in PVS
				continue;
			}

			//Now check and see if we can actually hit it
			trap->Trace(&tr, self->client->ps.origin, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT,
				qfalse, 0, 0);
			if (tr.fraction < 1.0f && tr.entityNum != traceEnt->s.number)
			{
				//must have clear LOS
				continue;
			}

			// ok, we are within the radius, add us to the incoming list
			force_lightning_damage(self, traceEnt, dir, dist, dot, ent_org);
		}
	}
	else
	{
		vec3_t end = { 0 };
		VectorMA(self->client->ps.origin, 2048, forward, end);

		trap->Trace(&tr, self->client->ps.origin, vec3_origin, vec3_origin, end, self->s.number, MASK_SHOT, qfalse, 0,
			0);
		if (tr.entityNum == ENTITYNUM_NONE || tr.fraction == 1.0 || tr.allsolid || tr.startsolid)
		{
			return;
		}

		traceEnt = &g_entities[tr.entityNum];
		force_lightning_damage(self, traceEnt, forward, 0, 0, tr.endpos);
	}
}

void ForceDrain(gentity_t* self)
{
	if (self->health <= 0)
	{
		return;
	}

	if (self->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (self->client->ps.weaponTime > 0)
	{
		return;
	}

	if (self->client->ps.fd.forcePower < 25 || !WP_ForcePowerUsable(self, FP_DRAIN))
	{
		return;
	}
	if (self->client->ps.fd.forcePowerDebounce[FP_DRAIN] > level.time)
	{
		//stops it while using it and also after using it, up to 3 second delay
		return;
	}
	self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
	self->client->ps.forceHandExtendTime = level.time + 20000;

	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/drain.wav"));

	WP_ForcePowerStart(self, FP_DRAIN, 500);
}

qboolean Jedi_DrainReaction(gentity_t* self);

static void ForceDrainDamage(gentity_t* self, gentity_t* traceEnt, vec3_t dir, vec3_t impact_point)
{
	self->client->dangerTime = level.time;
	self->client->ps.eFlags &= ~EF_INVULNERABLE;
	self->client->invulnerableTimer = 0;

	if (traceEnt && traceEnt->takedamage)
	{
		if (traceEnt->client && (!OnSameTeam(self, traceEnt) || g_friendlyFire.integer) && self->client->ps.fd.
			forceDrainTime < level.time && traceEnt->client->ps.fd.forcePower)
		{
			//an enemy or object
			if (!traceEnt->client && traceEnt->s.eType == ET_NPC)
			{
				//g2animent
				if (traceEnt->s.genericenemyindex < level.time)
				{
					traceEnt->s.genericenemyindex = level.time + 2000;
				}
			}
			if (ForcePowerUsableOn(self, traceEnt, FP_DRAIN))
			{
				int modPowerLevel = -1;
				int dmg = 0;
				if (self->client->ps.fd.forcePowerLevel[FP_DRAIN] == FORCE_LEVEL_1)
				{
					dmg = 2; //because it's one-shot
				}
				else if (self->client->ps.fd.forcePowerLevel[FP_DRAIN] == FORCE_LEVEL_2)
				{
					dmg = 3;
				}
				else if (self->client->ps.fd.forcePowerLevel[FP_DRAIN] == FORCE_LEVEL_3)
				{
					dmg = 4;
				}

				if (traceEnt->client)
				{
					modPowerLevel = wp_absorb_conversion(traceEnt, traceEnt->client->ps.fd.forcePowerLevel[FP_ABSORB],
						FP_DRAIN, self->client->ps.fd.forcePowerLevel[FP_DRAIN], 1);
				}

				if (modPowerLevel != -1)
				{
					if (!modPowerLevel)
					{
						dmg = 0;
					}
					else if (modPowerLevel == 1)
					{
						dmg = 1;
					}
					else if (modPowerLevel == 2)
					{
						dmg = 2;
					}
				}

				if (dmg)
				{
					traceEnt->client->ps.fd.forcePower -= dmg;
					Jedi_DrainReaction(traceEnt);
				}
				if (traceEnt->client->ps.fd.forcePower < 0)
				{
					traceEnt->client->ps.fd.forcePower = 0;
				}

				if (self->client->ps.stats[STAT_HEALTH] < self->client->ps.stats[STAT_MAX_HEALTH] &&
					self->health > 0 && self->client->ps.stats[STAT_HEALTH] > 0)
				{
					self->health += dmg;
					if (self->health > self->client->ps.stats[STAT_MAX_HEALTH])
					{
						self->health = self->client->ps.stats[STAT_MAX_HEALTH];
					}
					self->client->ps.stats[STAT_HEALTH] = self->health;
				}

				traceEnt->client->ps.fd.forcePowerRegenDebounceTime = level.time + 800;
				//don't let the client being drained get force power back right away

				if (traceEnt->client->forcePowerSoundDebounce < level.time)
				{
					gentity_t* tent = G_TempEntity(impact_point, EV_FORCE_DRAINED);
					tent->s.eventParm = DirToByte(dir);
					tent->s.owner = traceEnt->s.number;

					traceEnt->client->forcePowerSoundDebounce = level.time + 400;
				}
			}
		}
	}
}

extern qboolean G_BoxInBounds(vec3_t point, vec3_t mins, vec3_t maxs, vec3_t boundsMins, vec3_t boundsMaxs);

//-----------------------------------------------------------------------------
static void FP_TraceSetStart(const gentity_t* ent, vec3_t start, vec3_t mins, vec3_t maxs)
//-----------------------------------------------------------------------------
{
	//make sure our start point isn't on the other side of a wall
	trace_t tr = { 0 };
	vec3_t entMins = { 0 };
	vec3_t entMaxs = { 0 };

	VectorAdd(ent->r.currentOrigin, ent->r.mins, entMins);
	VectorAdd(ent->r.currentOrigin, ent->r.maxs, entMaxs);

	if (G_BoxInBounds(start, mins, maxs, entMins, entMaxs))
	{
		return;
	}

	if (!ent->client)
	{
		return;
	}

	trap->Trace(&tr, ent->client->ps.origin, mins, maxs, start, ent->s.number, MASK_SOLID | CONTENTS_SHOTCLIP, qfalse,
		0, 0);

	if (tr.startsolid || tr.allsolid)
	{
		return;
	}

	if (tr.fraction < 1.0f)
	{
		VectorCopy(tr.endpos, start);
	}
}

#define FORCE_DESTRUCTION_SIZE			3
#define	DESTRUCTION_SPLASH_DAMAGE		10
#define	DESTRUCTION_SPLASH_RADIUS		160
#define	DESTRUCTION_DAMAGE				20
#define	DESTRUCTION_VELOCITY			1200
#define	DESTRUCTION_RANGE				150

//---------------------------------------------------------
static void WP_FireDestruction(gentity_t* ent, const int force_level)
//---------------------------------------------------------
{
	vec3_t start = { 0 }, forward = { 0 };
	const int damage = DESTRUCTION_DAMAGE;
	float vel = DESTRUCTION_VELOCITY;

	if (force_level == FORCE_LEVEL_2)
	{
		vel *= 1.5f;
	}
	else if (force_level == FORCE_LEVEL_3)
	{
		vel *= 2.0f;
	}

	AngleVectors(ent->client->ps.viewangles, forward, NULL, NULL);
	VectorNormalize(forward);

	VectorCopy(ent->client->renderInfo.eyePoint, start);
	FP_TraceSetStart(ent, start, vec3_origin, vec3_origin);
	//make sure our start point isn't on the other side of a wall

	gentity_t* missile = CreateMissile(start, forward, vel, 10000, ent, qfalse);

	missile->classname = "rocket_proj";
	missile->s.weapon = WP_CONCUSSION;
	missile->s.powerups |= 1 << PW_FORCE_PROJECTILE;
	missile->mass = 10;

	// Make it easier to hit things
	VectorSet(missile->r.maxs, FORCE_DESTRUCTION_SIZE, FORCE_DESTRUCTION_SIZE, FORCE_DESTRUCTION_SIZE);
	VectorScale(missile->r.maxs, -1, missile->r.mins);

	missile->damage = damage * (1.0f + force_level) / 2.0f;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;

	missile->methodOfDeath = MOD_CONC;
	missile->splashMethodOfDeath = MOD_CONC;

	missile->clipmask = MASK_SHOT;
	missile->splashDamage = DESTRUCTION_SPLASH_DAMAGE * (1.0f + force_level) / 2.0f;
	missile->splashRadius = DESTRUCTION_SPLASH_RADIUS * (1.0f + force_level) / 2.0f;

	// we don't want it to ever bounce
	missile->bounceCount = 0;
}

int ForceShootDrain(gentity_t* self)
{
	trace_t tr = { 0 };
	vec3_t forward = { 0 };
	int numDrained = 0;

	if (self->health <= 0)
	{
		return 0;
	}

	if (self->r.svFlags & SVF_BOT && self->client->ps.weapon == WP_SABER) //npc force use limit
	{
		if (self->client->ps.fd.blockPoints < 50 || self->client->ps.fd.forcePower < 50)
		{
			return 0;
		}
	}

	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
	VectorNormalize(forward);

	if (self->client->ps.fd.forcePowerDebounce[FP_DRAIN] <= level.time)
	{
		gentity_t* traceEnt = NULL;
		if (self->client->ps.fd.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_2) // level 3 only
		{
			vec3_t center = { 0 };
			vec3_t mins = { 0 };
			vec3_t maxs = { 0 };
			vec3_t v = { 0 };
			const float radius = MAX_DRAIN_DISTANCE;
			static gentity_t* entity_list[MAX_GENTITIES];
			static int iEntityList[MAX_GENTITIES];
			int i = 0;

			VectorCopy(self->client->ps.origin, center);
			for (i = 0; i < 3; i++)
			{
				mins[i] = center[i] - radius;
				maxs[i] = center[i] + radius;
			}
			const int num_listed_entities = trap->EntitiesInBox(mins, maxs, iEntityList, MAX_GENTITIES);

			i = 0;
			while (i < num_listed_entities)
			{
				entity_list[i] = &g_entities[iEntityList[i]];

				i++;
			}

			for (int e = 0; e < num_listed_entities; e++)
			{
				vec3_t size = { 0 };
				vec3_t ent_org = { 0 };
				vec3_t dir = { 0 };
				float dot = 0.0f;
				traceEnt = entity_list[e];

				if (!traceEnt)
					continue;
				if (traceEnt == self)
					continue;
				if (!traceEnt->inuse)
					continue;
				if (!traceEnt->takedamage)
					continue;
				if (traceEnt->health <= 0) //no torturing corpses
					continue;
				if (!traceEnt->client)
					continue;
				if (!traceEnt->client->ps.fd.forcePower)
					continue;
				if (OnSameTeam(self, traceEnt) && !g_friendlyFire.integer)
					continue;
				//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
				// find the distance from the edge of the bounding box
				for (i = 0; i < 3; i++)
				{
					if (center[i] < traceEnt->r.absmin[i])
					{
						v[i] = traceEnt->r.absmin[i] - center[i];
					}
					else if (center[i] > traceEnt->r.absmax[i])
					{
						v[i] = center[i] - traceEnt->r.absmax[i];
					}
					else
					{
						v[i] = 0;
					}
				}

				VectorSubtract(traceEnt->r.absmax, traceEnt->r.absmin, size);
				VectorMA(traceEnt->r.absmin, 0.5, size, ent_org);

				//see if they're in front of me
				//must be within the forward cone
				VectorSubtract(ent_org, center, dir);
				VectorNormalize(dir);
				const float dist = VectorLength(v);

				if ((dot = DotProduct(dir, forward)) < 0.5)
				{
					continue;
				}

				//must be close enough
				if (dist >= radius)
				{
					continue;
				}

				//in PVS?
				if (!traceEnt->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
				{
					//must be in PVS
					continue;
				}

				//Now check and see if we can actually hit it
				trap->Trace(&tr, self->client->ps.origin, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT,
					qfalse, 0, 0);

				if (tr.fraction < 1.0f && tr.entityNum != traceEnt->s.number)
				{
					//must have clear LOS
					continue;
				}

				// ok, we are within the radius, add us to the incoming list
				ForceDrainDamage(self, traceEnt, dir, ent_org);
				numDrained = 1;
			}
		}
		else
		{
			vec3_t end = { 0 };
			//trace-line
			VectorMA(self->client->ps.origin, 2048, forward, end);

			trap->Trace(&tr, self->client->ps.origin, vec3_origin, vec3_origin, end, self->s.number, MASK_SHOT, qfalse,
				0, 0);
			if (tr.entityNum == ENTITYNUM_NONE || tr.fraction == 1.0 || tr.allsolid || tr.startsolid || !g_entities[tr.
				entityNum].client || !g_entities[tr.entityNum].inuse)
			{
				return 0;
			}

			traceEnt = &g_entities[tr.entityNum];

			ForceDrainDamage(self, traceEnt, forward, tr.endpos);
			numDrained = 1;
		}
	}

	self->client->ps.activeForcePass = self->client->ps.fd.forcePowerLevel[FP_DRAIN] + FORCE_LEVEL_3;

	WP_ForcePowerDrain(&self->client->ps, FP_DRAIN, 5); //used to be 1, but this did, too, anger the God of Balance.

	self->client->ps.fd.forcePowerRegenDebounceTime = level.time + 500;

	return numDrained;
}

static int ForceShootDestruction(gentity_t* self)
{
	trace_t tr = { 0 };
	vec3_t forward = { 0 };
	int numDrained = 0;

	if (self->health <= 0)
	{
		return 0;
	}

	if (self->client->ps.fd.forcePower < 85)
	{
		return 0;
	}

	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
	VectorNormalize(forward);

	if (self->client->ps.fd.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_2)
	{
		vec3_t center = { 0 };
		vec3_t mins = { 0 };
		vec3_t maxs = { 0 };
		vec3_t v = { 0 };
		const float radius = MAX_DRAIN_DISTANCE;
		static gentity_t* entity_list[MAX_GENTITIES];
		static int iEntityList[MAX_GENTITIES];
		int i = 0;

		VectorCopy(self->client->ps.origin, center);
		for (i = 0; i < 3; i++)
		{
			mins[i] = center[i] - radius;
			maxs[i] = center[i] + radius;
		}
		const int num_listed_entities = trap->EntitiesInBox(mins, maxs, iEntityList, MAX_GENTITIES);

		i = 0;
		while (i < num_listed_entities)
		{
			entity_list[i] = &g_entities[iEntityList[i]];

			i++;
		}

		for (int e = 0; e < num_listed_entities; e++)
		{
			vec3_t size = { 0 };
			vec3_t ent_org = { 0 };
			vec3_t dir = { 0 };
			float dot = 0.0f;
			const gentity_t* traceEnt = entity_list[e];

			if (!traceEnt)
				continue;
			if (traceEnt == self)
				continue;
			if (!traceEnt->inuse)
				continue;
			if (!traceEnt->takedamage)
				continue;
			if (traceEnt->health <= 0) //no torturing corpses
				continue;
			if (!traceEnt->client)
				continue;
			if (!traceEnt->client->ps.fd.forcePower)
				continue;
			if (OnSameTeam(self, traceEnt) && !g_friendlyFire.integer)
				continue;
			//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
			// find the distance from the edge of the bounding box
			for (i = 0; i < 3; i++)
			{
				if (center[i] < traceEnt->r.absmin[i])
				{
					v[i] = traceEnt->r.absmin[i] - center[i];
				}
				else if (center[i] > traceEnt->r.absmax[i])
				{
					v[i] = center[i] - traceEnt->r.absmax[i];
				}
				else
				{
					v[i] = 0;
				}
			}

			VectorSubtract(traceEnt->r.absmax, traceEnt->r.absmin, size);
			VectorMA(traceEnt->r.absmin, 0.5, size, ent_org);

			//see if they're in front of me
			//must be within the forward cone
			VectorSubtract(ent_org, center, dir);
			VectorNormalize(dir);
			if ((dot = DotProduct(dir, forward)) < 0.5)
				continue;

			//must be close enough
			const float dist = VectorLength(v);
			if (dist >= radius)
			{
				continue;
			}

			//in PVS?
			if (!traceEnt->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
			{
				//must be in PVS
				continue;
			}

			//Now check and see if we can actually hit it
			trap->Trace(&tr, self->client->ps.origin, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT,
				qfalse, 0, 0);
			if (tr.fraction < 1.0f && tr.entityNum != traceEnt->s.number)
			{
				//must have clear LOS
				continue;
			}

			// ok, we are within the radius, add us to the incoming list
			if (dist >= DESTRUCTION_RANGE)
			{
				WP_FireDestruction(self, self->client->ps.fd.forcePowerLevel[FP_DRAIN]);
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/destruction.mp3"));
				WP_ForcePowerDrain(&self->client->ps, FP_DRAIN, 50);
			}
			numDrained = 1;
		}
	}

	self->client->ps.activeForcePass = self->client->ps.fd.forcePowerLevel[FP_DRAIN] + FORCE_LEVEL_3;

	self->client->ps.fd.forcePowerRegenDebounceTime = level.time + 500;

	return numDrained;
}

static void ForceJumpCharge(gentity_t* self, usercmd_t* ucmd)
{
	//I guess this is unused now. Was used for the "charge" jump type.
	const float forceJumpChargeInterval = forceJumpStrength[0] / ((float)FORCE_JUMP_CHARGE_TIME / FRAMETIME);

	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!self->client->ps.fd.forceJumpCharge && self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return;
	}

	if (self->client->ps.fd.forcePower < forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]][
		FP_LEVITATION])
	{
		G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
		return;
	}

	if (!self->client->ps.fd.forceJumpCharge)
	{
		self->client->ps.fd.forceJumpAddTime = 0;
	}

	if (self->client->ps.fd.forceJumpAddTime >= level.time)
	{
		return;
	}

	//need to play sound
	if (!self->client->ps.fd.forceJumpCharge)
	{
		G_Sound(self, TRACK_CHANNEL_1, G_SoundIndex("sound/weapons/force/jumpbuild.wav"));
	}

	//Increment
	if (self->client->ps.fd.forceJumpAddTime < level.time)
	{
		self->client->ps.fd.forceJumpCharge += forceJumpChargeInterval * 50;
		self->client->ps.fd.forceJumpAddTime = level.time + 500;
	}

	//clamp to max strength for current level
	if (self->client->ps.fd.forceJumpCharge > forceJumpStrength[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]])
	{
		self->client->ps.fd.forceJumpCharge = forceJumpStrength[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]];
		G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
	}

	//clamp to max available force power
	if (self->client->ps.fd.forceJumpCharge / forceJumpChargeInterval / ((float)FORCE_JUMP_CHARGE_TIME / FRAMETIME) *
		forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]][FP_LEVITATION] > self->client->ps.fd.
		forcePower)
	{
		//can't use more than you have
		G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
		self->client->ps.fd.forceJumpCharge = self->client->ps.fd.forcePower * forceJumpChargeInterval / (
			(float)FORCE_JUMP_CHARGE_TIME / FRAMETIME);
	}
}

int WP_GetVelocityForForceJump(gentity_t* self, vec3_t jumpVel, const usercmd_t* ucmd)
{
	float pushFwd = 0, pushRt = 0;
	vec3_t view = { 0 }, forward = { 0 }, right = { 0 };
	VectorCopy(self->client->ps.viewangles, view);
	view[0] = 0;
	AngleVectors(view, forward, right, NULL);
	if (ucmd->forwardmove && ucmd->rightmove)
	{
		if (ucmd->forwardmove > 0)
		{
			pushFwd = 50;
		}
		else
		{
			pushFwd = -50;
		}
		if (ucmd->rightmove > 0)
		{
			pushRt = 50;
		}
		else
		{
			pushRt = -50;
		}
	}
	else if (ucmd->forwardmove || ucmd->rightmove)
	{
		if (ucmd->forwardmove > 0)
		{
			pushFwd = 100;
		}
		else if (ucmd->forwardmove < 0)
		{
			pushFwd = -100;
		}
		else if (ucmd->rightmove > 0)
		{
			pushRt = 100;
		}
		else if (ucmd->rightmove < 0)
		{
			pushRt = -100;
		}
	}

	G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);

	if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
	{
		//short burst
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
	}
	else
	{
		//holding it
		if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			//short burst
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
		}
		else
		{
			//holding it
			G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEJUMP);
		}
	}

	if (self->client->ps.fd.forceJumpCharge < JUMP_VELOCITY + 40)
	{
		//give him at least a tiny boost from just a tap
		self->client->ps.fd.forceJumpCharge = JUMP_VELOCITY + 400;
	}

	if (self->client->ps.velocity[2] < -30)
	{
		//so that we can get a good boost when force jumping in a fall
		self->client->ps.velocity[2] = -30;
	}

	VectorMA(self->client->ps.velocity, pushFwd, forward, jumpVel);
	VectorMA(self->client->ps.velocity, pushRt, right, jumpVel);
	jumpVel[2] += self->client->ps.fd.forceJumpCharge;
	if (pushFwd > 0 && self->client->ps.fd.forceJumpCharge > 200)
	{
		return FJ_FORWARD;
	}
	if (pushFwd < 0 && self->client->ps.fd.forceJumpCharge > 200)
	{
		return FJ_BACKWARD;
	}
	if (pushRt > 0 && self->client->ps.fd.forceJumpCharge > 200)
	{
		return FJ_RIGHT;
	}
	if (pushRt < 0 && self->client->ps.fd.forceJumpCharge > 200)
	{
		return FJ_LEFT;
	}
	return FJ_UP;
}

void ForceJump(gentity_t* self, const usercmd_t* ucmd)
{
	vec3_t jumpVel = { 0 };

	if (self->client->ps.fd.forcePowerDuration[FP_LEVITATION] > level.time)
	{
		return;
	}
	if (!WP_ForcePowerUsable(self, FP_LEVITATION))
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (self->s.groundEntityNum == ENTITYNUM_NONE)
	{
		return;
	}
	if (self->health <= 0)
	{
		return;
	}

	if (self->client->pers.botclass == BCLASS_MANDOLORIAN
		|| self->client->pers.botclass == BCLASS_BOBAFETT
		|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
		|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
	{
		Boba_FlyStart(self);
	}

	self->client->fjDidJump = qtrue;

	const float forceJumpChargeInterval = forceJumpStrength[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]] / (
		(float)FORCE_JUMP_CHARGE_TIME / FRAMETIME);

	WP_GetVelocityForForceJump(self, jumpVel, ucmd);

	//FIXME: sound effect
	self->client->ps.fd.forceJumpZStart = self->client->ps.origin[2]; //remember this for when we land
	VectorCopy(jumpVel, self->client->ps.velocity);

	WP_ForcePowerStart(self, FP_LEVITATION,
		self->client->ps.fd.forceJumpCharge / forceJumpChargeInterval / ((float)FORCE_JUMP_CHARGE_TIME /
			FRAMETIME) * forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]][
				FP_LEVITATION]);
	self->client->ps.fd.forceJumpCharge = 0;
	self->client->ps.forceJumpFlip = qtrue;

	// We've just jumped, we're not gonna be on the ground in the following frames.
	// This makes sure npc's wont trigger the ForceJump function multiple times before detecting that they have left the ground.
	self->client->ps.groundEntityNum = ENTITYNUM_NONE;
}

static void WP_AddAsMindtricked(forcedata_t* fd, const int entNum)
{
	if (!fd)
	{
		return;
	}

	if (entNum > 47)
	{
		fd->forceMindtrickTargetIndex4 |= (1 << (entNum - 48));
	}
	else if (entNum > 31)
	{
		fd->forceMindtrickTargetIndex3 |= (1 << (entNum - 32));
	}
	else if (entNum > 15)
	{
		fd->forceMindtrickTargetIndex2 |= (1 << (entNum - 16));
	}
	else
	{
		fd->forceMindtrickTargetIndex |= (1 << entNum);
	}
}

extern qboolean G_IsMission(void);

// the NPC team a mind trick reads its user as (2026-11-19): an NPC's own; in a mission a player is SP's player
// (NPCTEAM_PLAYER, or the side the map's scripts put him on: G_MissionSideTeam): his session team is free (0), so every NPC, his allies too, counted as an enemy and a charmed one
// turned neutral; in the team modes red stands for the Imperials (NPCTEAM_ENEMY) and blue for the Rebels
// (NPCTEAM_PLAYER), as the level 3 turn below has them; in the other modes free, as before
static int WP_MindTrickUserTeam(const gentity_t* self)
{
	if (self->NPC)
	{
		return self->client->playerTeam;
	}
	if (G_IsMission())
	{
		return G_MissionSideTeam();
	}
	return self->client->sess.sessionTeam;
}

static qboolean ForceTelepathyCheckDirectNPCTarget(gentity_t* self, trace_t* tr, qboolean* tookPower)
{
	qboolean targetLive = qfalse;
	vec3_t tfrom = { 0 }, tto = { 0 }, fwd = { 0 };
	// A Mission: SP's reach (WP_ForceTelepathy) - 2048 from the eye, and through what can be seen through. The three
	// that a Mission needs tricked stand behind a pane or far off (the jailer of doom_detention, the officer of
	// cairn_assembly, the ugnaught of bespin_undercity): half the trick distance, stopped by glass, never got to them.
	const qboolean mission = G_IsMission();
	const float reach = mission ? 2048.0f : MAX_TRICK_DISTANCE / 2;

	//Check for a direct usage on NPCs first
	VectorCopy(self->client->ps.origin, tfrom);
	tfrom[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
	tto[0] = tfrom[0] + fwd[0] * reach;
	tto[1] = tfrom[1] + fwd[1] * reach;
	tto[2] = tfrom[2] + fwd[2] * reach;

	trap->Trace(tr, tfrom, NULL, NULL, tto, self->s.number, mission ? MASK_OPAQUE | CONTENTS_BODY : MASK_PLAYERSOLID,
		qfalse, 0, 0);

	if (tr->entityNum == ENTITYNUM_NONE
		|| tr->fraction == 1.0f
		|| tr->allsolid
		|| tr->startsolid)
	{
		return qfalse;
	}

	gentity_t* traceEnt = &g_entities[tr->entityNum];

	if (traceEnt->NPC && traceEnt->NPC->scriptFlags & SCF_NO_FORCE)
	{
		return qfalse;
	}

	if (traceEnt && traceEnt->client)
	{
		switch (traceEnt->client->NPC_class)
		{
		case CLASS_GALAKMECH: //cant grip him, he's in armor
		case CLASS_ATST: //much too big to grip!
			//no droids either
		case CLASS_PROBE:
		case CLASS_GONK:
		case CLASS_R2D2:
		case CLASS_R5D2:
		case CLASS_MARK1:
		case CLASS_MARK2:
		case CLASS_MOUSE:
		case CLASS_SEEKER:
		case CLASS_REMOTE:
		case CLASS_PROTOCOL:
		case CLASS_BOBAFETT:
		case CLASS_RANCOR:
			break;
		default:
			targetLive = qtrue;
			break;
		}
	}

	if (traceEnt->s.number < MAX_CLIENTS)
	{
		//a regular client
		return qfalse;
	}

	if (targetLive && traceEnt->NPC && (!mission || traceEnt->health > 0))
	{
		//hit an organic non-player
		vec3_t eyeDir = { 0 };
		if (G_ActivateBehavior(traceEnt, BSET_MINDTRICK))
		{
			//activated a script on him
			//FIXME: do the visual sparkles effect on their heads, still?
			WP_ForcePowerStart(self, FP_TELEPATHY, 0);
		}
		else if (traceEnt->client->playerTeam != WP_MindTrickUserTeam(self))
		{
			//an enemy
			const int override = 0;
			if (traceEnt->NPC->scriptFlags & SCF_NO_MIND_TRICK)
			{
			}
			else if (traceEnt->s.weapon != WP_SABER && traceEnt->client->NPC_class != CLASS_REBORN)
			{
				//haha!  Jedi aren't easily confused!
				if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2)
				{
					//turn them to our side
					//if mind trick 3 and aiming at an enemy need more force power
					if (traceEnt->s.weapon != WP_NONE)
					{
						//don't charm people who aren't capable of fighting... like ugnaughts and droids
						int newPlayerTeam = 0, newEnemyTeam = 0;

						if (traceEnt->enemy)
						{
							G_ClearEnemy(traceEnt);
						}
						if (traceEnt->NPC)
						{
							//traceEnt->NPC->tempBehavior = BS_FOLLOW_LEADER;
							traceEnt->client->leader = self;
						}
						//FIXME: maybe pick an enemy right here?
						if (self->NPC)
						{
							//NPC
							newPlayerTeam = self->client->playerTeam;
							newEnemyTeam = self->client->enemyTeam;
						}
						else
						{
							//client/bot
							if (G_IsMission())
							{
								//a mission's player: on his side, as SP (2026-11-19)
								newPlayerTeam = G_MissionSideTeam();
								newEnemyTeam = G_MissionSideEnemy();
							}
							else if (self->client->sess.sessionTeam == TEAM_BLUE)
							{
								//rebel
								newPlayerTeam = NPCTEAM_PLAYER;
								newEnemyTeam = NPCTEAM_ENEMY;
							}
							else if (self->client->sess.sessionTeam == TEAM_RED)
							{
								//imperial
								newPlayerTeam = NPCTEAM_ENEMY;
								newEnemyTeam = NPCTEAM_PLAYER;
							}
							else
							{
								//neutral - wasn't attack anyone
								newPlayerTeam = NPCTEAM_NEUTRAL;
								newEnemyTeam = NPCTEAM_NEUTRAL;
							}
						}
						//store these for retrieval later
						traceEnt->genericValue1 = traceEnt->client->playerTeam;
						traceEnt->genericValue2 = traceEnt->client->enemyTeam;
						traceEnt->genericValue3 = traceEnt->s.teamowner;
						//set the new values
						traceEnt->client->playerTeam = newPlayerTeam;
						traceEnt->client->enemyTeam = newEnemyTeam;
						traceEnt->s.teamowner = newPlayerTeam;
						traceEnt->NPC->charmedTime = level.time + mindTrickTime[self->client->ps.fd.forcePowerLevel[
							FP_TELEPATHY]];

						G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_SONICPAIN_HOLD,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD, 0);
					}
				}
				else
				{
					//just confuse them
					//somehow confuse them?  Set don't fire to true for a while?  Drop their aggression?  Maybe just take their enemy away and don't let them pick one up for a while unless shot?
					traceEnt->NPC->confusionTime = level.time + mindTrickTime[self->client->ps.fd.forcePowerLevel[
						FP_TELEPATHY]]; //confused for about 10 seconds

					G_SetAnim(traceEnt, &traceEnt->client->pers.cmd, SETANIM_TORSO, BOTH_SONICPAIN_HOLD,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD, 0);

					NPC_PlayConfusionSound(traceEnt);
					if (traceEnt->enemy)
					{
						G_ClearEnemy(traceEnt);
					}
				}
			}
			else
			{
				NPC_Jedi_PlayConfusionSound(traceEnt);
			}
			WP_ForcePowerStart(self, FP_TELEPATHY, override);
		}
		else if (traceEnt->client->playerTeam == WP_MindTrickUserTeam(self))
		{
			//an ally
			//maybe just have him look at you?  Respond?  Take your enemy?
			if (traceEnt->client->ps.pm_type < PM_DEAD && traceEnt->NPC != NULL && !(traceEnt->NPC->scriptFlags &
				SCF_NO_RESPONSE))
			{
				NPC_UseResponse(traceEnt, self, qfalse);
				WP_ForcePowerStart(self, FP_TELEPATHY, 1);
			}
		} //NOTE: no effect on TEAM_NEUTRAL?
		AngleVectors(traceEnt->client->renderInfo.eyeAngles, eyeDir, NULL, NULL);
		VectorNormalize(eyeDir);
		G_PlayEffectID(G_EffectIndex("force/force_touch"), traceEnt->client->renderInfo.eyePoint, eyeDir);
	}
	else
	{
		if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_1 && tr->fraction * 2048 > 64)
		{
			//don't create a diversion less than 64 from you of if at power level 1
			//use distraction anim instead
			G_PlayEffectID(G_EffectIndex("force/force_touch"), tr->endpos, tr->plane.normal);
			AddSoundEvent(self, tr->endpos, 512, AEL_SUSPICIOUS, qtrue, qtrue);
			AddSightEvent(self, tr->endpos, 512, AEL_SUSPICIOUS, 50);
			WP_ForcePowerStart(self, FP_TELEPATHY, 0);
			*tookPower = qtrue;
		}
	}
	self->client->ps.saberBlocked = BLOCKED_NONE;
	self->client->ps.weaponTime = 1000;
	return qtrue;
}

const int STASIS_TIME = 5000;
const int STASISJEDI_TIME = 2500;

void ForceTelepathy(gentity_t* self)
{
	trace_t tr = { 0 };
	vec3_t tto = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 }, fwdangles = { 0 }, forward = { 0 }, right = { 0 }, center = { 0 };
	float vision_arc = 0;
	float radius = MAX_TRICK_DISTANCE;
	qboolean took_power = qfalse;

	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (self->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		return;
	}

	if (self->client->ps.weapon == WP_TURRET)
	{
		return;
	}

	if (self->client->ps.weaponTime > 0)
	{
		return;
	}

	if (self->client->ps.powerups[PW_REDFLAG] ||
		self->client->ps.powerups[PW_BLUEFLAG])
	{
		//can't mind trick while carrying the flag
		return;
	}

	if (self->client->ps.forceAllowDeactivateTime < level.time &&
		self->client->ps.fd.forcePowersActive & 1 << FP_TELEPATHY)
	{
		WP_ForcePowerStop(self, FP_TELEPATHY);
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_TELEPATHY))
	{
		return;
	}

	BG_ClearRocketLock(&self->client->ps);

	if (ForceTelepathyCheckDirectNPCTarget(self, &tr, &took_power))
	{
		//hit an NPC directly
		self->client->ps.forceAllowDeactivateTime = level.time + 1500;

		if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2)
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/ForceStasis.mp3"));
		}
		else
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/distract.wav"));
		}
		self->client->ps.forceHandExtend = HANDEXTEND_FORCEPUSH;
		self->client->ps.forceHandExtendTime = level.time + 1000;
		return;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] == FORCE_LEVEL_2)
	{
		vision_arc = 180;
	}
	else if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] == FORCE_LEVEL_3)
	{
		vision_arc = 360;
		radius = MAX_TRICK_DISTANCE * 2.0f;
	}

	VectorCopy(self->client->ps.viewangles, fwdangles);
	AngleVectors(fwdangles, forward, right, NULL);
	VectorCopy(self->client->ps.origin, center);

	for (int i = 0; i < 3; i++)
	{
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] == FORCE_LEVEL_1)
	{
		if (tr.fraction != 1.0 &&
			tr.entityNum != ENTITYNUM_NONE &&
			g_entities[tr.entityNum].inuse &&
			g_entities[tr.entityNum].client &&
			g_entities[tr.entityNum].client->pers.connected &&
			g_entities[tr.entityNum].client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			WP_AddAsMindtricked(&self->client->ps.fd, tr.entityNum);
			if (!took_power)
			{
				WP_ForcePowerStart(self, FP_TELEPATHY, 0);
			}

			/*if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2)
			{
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/ForceStasis.mp3"));
			}
			else
			{
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/distract.wav"));
			}*/
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/distract.wav"));

			self->client->ps.forceHandExtend = HANDEXTEND_FORCEPUSH;
			self->client->ps.forceHandExtendTime = level.time + 1000;

			return;
		}
		return;
	}
	static int entity_list[MAX_GENTITIES];
	int e = 0;
	qboolean gotatleastone = qfalse;
	vec3_t dir = { 0, 0, 1 };

	const int num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	while (e < num_listed_entities)
	{
		gentity_t* ent = &g_entities[entity_list[e]];

		if (ent)
		{
			vec3_t a = { 0 };
			vec3_t thispush_org = { 0 };
			//not in the arc, don't consider it
			if (ent->client)
			{
				VectorCopy(ent->client->ps.origin, thispush_org);
			}
			else
			{
				VectorCopy(ent->s.pos.trBase, thispush_org);
			}
			VectorCopy(self->client->ps.origin, tto);
			tto[2] += self->client->ps.viewheight;
			VectorSubtract(thispush_org, tto, a);
			vectoangles(a, a);

			/*if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2 && ent->s.eType == ET_MISSILE && ent->s.eType != TR_STATIONARY)
			{
				vec3_t dir2_me;
				VectorSubtract(self->r.currentOrigin, ent->r.currentOrigin, dir2_me);
				const float missilemovement = DotProduct(ent->s.pos.trDelta, dir2_me);

				if (missilemovement >= 0)
				{
					G_StasisMissile(self, ent, forward);
				}
			}*/
			if (!ent->client)
			{
				entity_list[e] = ENTITYNUM_NONE;
			}
			else if (!in_field_of_vision(self->client->ps.viewangles, vision_arc, a))
			{
				//only bother with arc rules if the victim is a client
				entity_list[e] = ENTITYNUM_NONE;
			}
			else if (!ForcePowerUsableOn(self, ent, FP_TELEPATHY))
			{
				entity_list[e] = ENTITYNUM_NONE;
			}
			else if (OnSameTeam(self, ent))
			{
				entity_list[e] = ENTITYNUM_NONE;
			}
		}
		ent = &g_entities[entity_list[e]];

		if (ent && ent != self && ent->client)
		{
			gotatleastone = qtrue;
			WP_AddAsMindtricked(&self->client->ps.fd, ent->s.number);

			//if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2 && ent->s.weapon != WP_SABER)
			//{
			//	ent->client->frozenTime = level.time + STASIS_TIME;
			//	ent->client->ps.userInt3 |= 1 << FLAG_FROZEN;
			//	ent->client->ps.userInt1 |= LOCK_UP;
			//	ent->client->ps.userInt1 |= LOCK_DOWN;
			//	ent->client->ps.userInt1 |= LOCK_RIGHT;
			//	ent->client->ps.userInt1 |= LOCK_LEFT;
			//	ent->client->viewLockTime = level.time + STASIS_TIME;
			//	ent->client->ps.legsTimer = ent->client->ps.torsoTimer = level.time + STASIS_TIME;
			//	G_SetAnim(ent, NULL, SETANIM_BOTH, WeaponReadyAnim[ent->client->ps.weapon], SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 500);
			//	//G_AddEvent(ent, EV_STASIS, DirToByte(dir));
			//	ent->client->ps.saberMove = ent->client->ps.saberBounceMove = LS_READY;
			//	//don't finish whatever saber anim you may have been in
			//	ent->client->ps.saberBlocked = BLOCKED_NONE;
			//	player_Freeze(ent);
			//}
			//else if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2 && ent->s.weapon == WP_SABER &&
			//	ent->client->ps.fd.forcePower <= 75)
			//{
			//	ent->client->frozenTime = level.time + STASISJEDI_TIME;
			//	ent->client->ps.userInt3 |= 1 << FLAG_FROZEN;
			//	ent->client->ps.userInt1 |= LOCK_UP;
			//	ent->client->ps.userInt1 |= LOCK_DOWN;
			//	ent->client->ps.userInt1 |= LOCK_RIGHT;
			//	ent->client->ps.userInt1 |= LOCK_LEFT;
			//	ent->client->viewLockTime = level.time + STASISJEDI_TIME;
			//	ent->client->ps.legsTimer = ent->client->ps.torsoTimer = level.time + STASISJEDI_TIME;
			//	G_SetAnim(ent, NULL, SETANIM_BOTH, WeaponReadyAnim[ent->client->ps.weapon], SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 300);
			//	G_AddEvent(ent, EV_STASIS, DirToByte(dir));
			//	ent->client->ps.saberMove = ent->client->ps.saberBounceMove = LS_READY;
			//	//don't finish whatever saber anim you may have been in
			//	ent->client->ps.saberBlocked = BLOCKED_NONE;
			//	player_Freeze(ent);
			//}
			//else
			//{
			//	if (ent->client->ps.userInt3 |= 1 << FLAG_FROZEN)
			//	{
			//		ent->client->ps.userInt3 &= ~(1 << FLAG_FROZEN);
			//	}
			//	Player_CheckFreeze(ent);
			//	G_SetAnim(ent, &ent->client->pers.cmd, SETANIM_TORSO, BOTH_SONICPAIN_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD, 0);
			//}
		}
		e++;
	}

	if (gotatleastone)
	{
		self->client->ps.forceAllowDeactivateTime = level.time + 1500;

		if (!took_power)
		{
			WP_ForcePowerStart(self, FP_TELEPATHY, 0);
		}
	}
	if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2)
	{
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/ForceStasis.mp3"));
	}
	else
	{
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/distract.wav"));
	}

	self->client->ps.forceHandExtend = HANDEXTEND_FORCEPUSH;
	self->client->ps.forceHandExtendTime = level.time + 1000;
}

void GEntity_UseFunc(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	GlobalUse(self, other, activator);
}

qboolean PM_KnockDownAnimExtended(int anim);
extern qboolean PM_StaggerAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);

static qboolean playeris_resisting_force_throw(const gentity_t* player, gentity_t* attacker)
{
	if (player->health <= 0)
	{
		return qfalse;
	}

	if (player->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
	{
		return qfalse;
	}

	if (!player->client)
	{
		return qfalse;
	}

	if (player->client->ps.fd.forceRageRecoveryTime >= level.time)
	{
		return qfalse;
	}

	//wasn't trying to grip/drain anyone
	if (player->client->ps.torsoAnim == BOTH_FORCEGRIP_HOLD ||
		player->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_START ||
		player->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_HOLD)
	{
		return qfalse;
	}

	//on the ground
	if (player->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	//not knocked down already
	if (PM_InKnockDown(&player->client->ps))
	{
		return qfalse;
	}

	if (PM_KnockDownAnimExtended(player->client->ps.legsAnim) || PM_KnockDownAnimExtended(player->client->ps.torsoAnim)
		|| PM_StaggerAnim(player->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (PM_SaberInKata(player->client->ps.saberMove) || PM_InKataAnim(player->client->ps.torsoAnim))
	{
		//don't throw saber when in special attack (alt+attack)
		return qfalse;
	}

	//not involved in a saberLock
	if (player->client->ps.saberLockTime >= level.time)
	{
		return qfalse;
	}

	//not attacking or otherwise busy
	if (player->client->ps.weaponTime >= level.time)
	{
		return qfalse;
	}

	if (!WP_ForcePowerUsable(player, FP_ABSORB))
	{
		return qfalse;
	}

	if (manual_forceblocking(player))
	{
		// player was pushing, or player's force push/pull is high enough to try to stop me
		if (InFront(attacker->r.currentOrigin, player->client->renderInfo.eyePoint, player->client->ps.viewangles,
			0.3f))
		{
			//I'm in front of player
			return qtrue;
		}
	}

	return qfalse;
}

// (2026-12-14) SP's push rules name the pusher by his NPC class or NPC file. An MP player has neither: he is named
// by his class (pers.botclass, from his model - Palpatine is a Sith lord there), Grogu by his model name, as he
// has no player class. wideList: the list SP uses against a player target (ShouldPlayerResistForceThrow), else
// the shorter one it uses against an NPC target (Desann, a Sith lord, Vader, Yoda)
static qboolean WP_StrongPusher(const gentity_t* pusher, const qboolean wideList)
{
	if (!pusher || !pusher->client)
	{
		return qfalse;
	}
	if (pusher->s.eType == ET_NPC || pusher->NPC)
	{
		const int npcClass = pusher->client->NPC_class;
		const char* npcType = pusher->NPC_type;

		if (npcClass == CLASS_DESANN || npcClass == CLASS_SITHLORD || npcClass == CLASS_VADER
			|| npcType && !Q_stricmp("Yoda", npcType))
		{
			return qtrue;
		}
		return wideList && (npcClass == CLASS_GROGU
			|| npcType && (!Q_stricmp("T_Yoda", npcType) || !Q_stricmp("jedi_kdm1", npcType)
				|| !Q_stricmp("RebornBoss", npcType) || !Q_stricmp("T_Palpatine_sith", npcType))) ? qtrue : qfalse;
	}
	switch (pusher->client->pers.botclass)
	{
	case BCLASS_DESANN:
	case BCLASS_SITHLORD:
	case BCLASS_VADER:
	case BCLASS_YODA:
		return qtrue;
	default:
		break;
	}
	return wideList && !Q_stricmpn(pusher->client->modelname, "grogu", 5) ? qtrue : qfalse;
}

// (2026-12-14) SP WP_ForceKnockdown: "desann always knocks down, unless you're Luke" - as SP's code has it, Desann
// and a Sith lord always, Vader unless the target is Luke
static qboolean WP_PushAlwaysKnocksDown(const gentity_t* pusher, const gentity_t* target)
{
	if (!pusher || !pusher->client || !target || !target->client)
	{
		return qfalse;
	}
	const qboolean npcPusher = pusher->s.eType == ET_NPC || pusher->NPC ? qtrue : qfalse;
	const qboolean npcTarget = target->s.eType == ET_NPC || target->NPC ? qtrue : qfalse;

	if (npcPusher ? pusher->client->NPC_class == CLASS_DESANN || pusher->client->NPC_class == CLASS_SITHLORD
		: pusher->client->pers.botclass == BCLASS_DESANN || pusher->client->pers.botclass == BCLASS_SITHLORD)
	{
		return qtrue;
	}
	if (npcPusher ? pusher->client->NPC_class == CLASS_VADER : pusher->client->pers.botclass == BCLASS_VADER)
	{
		return (npcTarget ? target->client->NPC_class == CLASS_LUKE : target->client->pers.botclass == BCLASS_LUKE)
			? qfalse : qtrue;
	}
	return qfalse;
}

static qboolean ShouldPlayerResistForceThrow(const gentity_t* self, const gentity_t* thrower, const qboolean pull)
{
	int power_use = 0;

	if (self->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		return 0;
	}

	if (self->client->ps.weaponTime > 0)
	{
		return 0;
	}

	if (self->health <= 0)
	{
		return 0;
	}

	if (self->client->ps.powerups[PW_DISINT_4] > level.time)
	{
		return 0;
	}

	if (PM_KnockDownAnimExtended(self->client->ps.legsAnim) || PM_KnockDownAnimExtended(self->client->ps.torsoAnim))
	{
		return 0;
	}

	if (PM_SaberInKata(self->client->ps.saberMove))
	{
		//don't throw saber when in special attack (alt+attack)
		return 0;
	}

	if (!WP_CounterForce(thrower, self, pull ? FP_PULL : FP_PUSH))
	{
		//wasn't able to counter due to generic counter issue
		return 0;
	}

	if (!WP_ForcePowerUsable(self, FP_ABSORB))
	{
		return 0;
	}

	if (!InFront(thrower->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.3f))
	{
		//not facing the attacker
		return 0;
	}

	if (self->client->ps.weaponstate == WEAPON_CHARGING ||
		self->client->ps.weaponstate == WEAPON_CHARGING_ALT)
	{
		//don't auto defend when charging a weapon
		return 0;
	}

	if (level.gametype == GT_SIEGE &&
		pull &&
		thrower && thrower->client)
	{
		//in siege, pull will affect people if they are not facing you, so they can't run away so much
		vec3_t d = { 0 };

		VectorSubtract(thrower->client->ps.origin, self->client->ps.origin, d);
		vectoangles(d, d);

		const float a = AngleSubtract(d[YAW], self->client->ps.viewangles[YAW]);

		if (a > 60.0f || a < -60.0f)
		{
			//if facing more than 60 degrees away they cannot defend
			return 0;
		}
	}

	if (pull)
	{
		power_use = FP_PULL;
	}
	else
	{
		power_use = FP_PUSH;
	}

	if (!WP_ForcePowerUsable(self, power_use))
	{
		return 0;
	}

	// (2026-12-14) SP: only a 30 % chance of resisting a push / pull from Desann, a Sith lord, Vader, Grogu, Yoda,
	// jedi_kdm1, the Reborn boss or Palpatine
	if (WP_StrongPusher(thrower, qtrue) && Q_irand(0, 2) > 0)
	{
		return 0;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//you cannot counter a push/pull if you're in the air
		return 0;
	}

	self->client->ps.powerups[PW_MEDITATE] = level.time + self->client->ps.torsoTimer + 3000;
	return 1;
}

qboolean G_InGetUpAnim(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		return qtrue;
	default:;
	}

	switch (ps->torsoAnim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		return qtrue;
	default:;
	}

	return qfalse;
}

void G_LetGoOfWall(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}
	ent->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
	if (PM_InReboundJump(ent->client->ps.legsAnim)
		|| PM_InReboundHold(ent->client->ps.legsAnim))
	{
		ent->client->ps.legsTimer = 0;
	}
	if (PM_InReboundJump(ent->client->ps.torsoAnim)
		|| PM_InReboundHold(ent->client->ps.torsoAnim))
	{
		ent->client->ps.torsoTimer = 0;
	}
}

float forcePushPullRadius[NUM_FORCE_POWER_LEVELS] =
{
	0, //none
	384, //256,
	448, //384,
	512
};

void WP_ResistForcePush(gentity_t* self, const gentity_t* pusher, const qboolean no_penalty)
{
	int parts = 0;
	qboolean runningResist = qfalse;

	if (!self || self->health <= 0 || !self->client || !pusher || !pusher->client)
	{
		return;
	}

	if (PM_InKnockDown(&self->client->ps))
	{
		return;
	}

	if (PM_KnockDownAnimExtended(self->client->ps.legsAnim) || PM_KnockDownAnimExtended(self->client->ps.torsoAnim) ||
		PM_StaggerAnim(self->client->ps.torsoAnim))
	{
		return;
	}

	if (PM_SaberInKata(self->client->ps.saberMove) || PM_InKataAnim(self->client->ps.torsoAnim))
	{
		//don't throw saber when in special attack (alt+attack)
		return;
	}

	if (!PM_SaberCanInterruptMove(self->client->ps.saberMove, self->client->ps.torsoAnim))
	{
		//can't interrupt my current torso anim/sabermove with this, so ignore it entirely!
		return;
	}

	if ((!self->s.number
		|| self->NPC && self->NPC->aiFlags & NPCAI_BOSS_CHARACTER
		|| self->client && self->client->NPC_class == CLASS_SHADOWTROOPER)
		&& (VectorLengthSquared(self->client->ps.velocity) > 10000 || self->client->ps.fd.forcePowerLevel[FP_PUSH] >=
			FORCE_LEVEL_3 || self->client->ps.fd.forcePowerLevel[FP_PULL] >= FORCE_LEVEL_3))
	{
		runningResist = qtrue;
	}

	if (!runningResist
		&& self->client->ps.groundEntityNum != ENTITYNUM_NONE
		&& !PM_SpinningSaberAnim(self->client->ps.legsAnim)
		&& !PM_FlippingAnim(self->client->ps.legsAnim)
		&& !PM_RollingAnim(self->client->ps.legsAnim)
		&& !PM_InKnockDown(&self->client->ps)
		&& !PM_CrouchAnim(self->client->ps.legsAnim))
	{
		//if on a surface and not in a spin or flip, play full body resist
		parts = SETANIM_BOTH;
	}
	else
	{
		//play resist just in torso
		parts = SETANIM_TORSO;
	}

	if ((self->client->pers.botclass == BCLASS_YODA) || (self->client->saber[0].type == SABER_SINGLE_YODA))
	{
		G_SetAnim(self, &self->client->pers.cmd, parts, BOTH_YODA_RESISTFORCE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
	else
	{
		G_SetAnim(self, &self->client->pers.cmd, parts, BOTH_RESISTPUSH, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}

	self->client->ps.powerups[PW_MEDITATE] = level.time + self->client->ps.torsoTimer + 1000;

	if (!no_penalty)
	{
		char buf[128] = { 0 };

		trap->Cvar_VariableStringBuffer("timescale", buf, sizeof buf);

		const float t_f_val = atof(buf);

		if (!runningResist)
		{
			VectorClear(self->client->ps.velocity);
			self->client->ps.weaponTime = 1000;
			if (self->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
			{
				self->client->ps.weaponTime = floor(self->client->ps.weaponTime * t_f_val);
			}
			self->client->ps.pm_time = self->client->ps.weaponTime;
			self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
			//play the full body push effect on me
			self->forcePushTime = level.time + 600; // let the push effect last for 600 ms
		}
		else
		{
			self->client->ps.weaponTime = 600;
			if (self->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
			{
				self->client->ps.weaponTime = floor(self->client->ps.weaponTime * t_f_val);
			}
		}
	}
	//play my force push effect on my hand
	self->client->ps.powerups[PW_DISINT_4] = level.time + self->client->ps.torsoTimer + 500;
	self->client->ps.powerups[PW_PULL] = 0;
	Jedi_PlayBlockedPushSound(self);
}

static void RepulseDamage(gentity_t* self, gentity_t* enemy, vec3_t location, const int damageLevel)
{
	g_disintegratingHit = enemy->s.number; // (a mission doesn't put him down: below he is gone)
	switch (damageLevel)
	{
	case FORCE_LEVEL_1:
		G_Damage(enemy, self, self, NULL, location, 20, DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK,
			MOD_DISRUPTOR_SNIPER);
		break;
	case FORCE_LEVEL_2:
		G_Damage(enemy, self, self, NULL, location, 40, DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK,
			MOD_DISRUPTOR_SNIPER);
		break;
	case FORCE_LEVEL_3:
		G_Damage(enemy, self, self, NULL, location, 60, DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK,
			MOD_DISRUPTOR_SNIPER);
		break;
	default:
		break;
	}
	g_disintegratingHit = ENTITYNUM_NONE;

	if (enemy->client->ps.stats[STAT_HEALTH] <= 0)
	{
		VectorClear(enemy->client->ps.lastHitLoc);
		VectorClear(enemy->client->ps.velocity);

		enemy->client->ps.eFlags |= EF_DISINTEGRATION;
		enemy->r.contents = 0;

		enemy->think = G_FreeEntity;
		enemy->nextthink = level.time;
	}
}

static void PushDamage(gentity_t* self, gentity_t* enemy, vec3_t location, const int damageLevel)
{
	switch (damageLevel)
	{
	case FORCE_LEVEL_1:
		G_Damage(enemy, self, self, NULL, location, 10, DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK, MOD_UNKNOWN);
		break;
	case FORCE_LEVEL_2:
		G_Damage(enemy, self, self, NULL, location, 15, DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK, MOD_UNKNOWN);
		break;
	case FORCE_LEVEL_3:
		G_Damage(enemy, self, self, NULL, location, 20, DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK, MOD_UNKNOWN);
		break;
	default:
		break;
	}
}

extern qboolean Jedi_WaitingAmbush(const gentity_t* self);

//how an NPC (not a player, not a bot) reacts to a force push / pull, the SP way (wp_saber.cpp ForceThrow)
typedef enum
{
	NPC_THROW_DEFAULT, //not an NPC: the normal MP rules
	NPC_THROW_IGNORE, //leave this one alone
	NPC_THROW_RESIST, //counter it
	NPC_THROW_KNOCKDOWN //knock it down
} npcThrowReaction_t;

static void WP_ForceThrowHazardTrooper(gentity_t* self, gentity_t* trooper, const qboolean pull)
{
	if (!self || !self->client || !trooper || !trooper->client)
	{
		return;
	}
	const int level_used = self->client->ps.fd.forcePowerLevel[pull ? FP_PULL : FP_PUSH];
	trooper->client->pushEffectTime = level.time + 600;

	if (level_used > FORCE_LEVEL_1)
	{
		trooper->painDebounceTime = level.time + Q_irand(1500, 2500);
		G_AddVoiceEvent(trooper, Q_irand(EV_PUSHED1, EV_PUSHED3), Q_irand(1000, 3000));
		if (trooper->NPC)
		{
			NPC_Pain(trooper, self, 0);
		}

		if (level_used > FORCE_LEVEL_2)
		{
			vec3_t haz_angles = { 0, trooper->r.currentAngles[YAW], 0 };
			int anim;
			if (InFront(self->r.currentOrigin, trooper->r.currentOrigin, haz_angles, 0.0f))
			{
				anim = pull ? BOTH_PAIN4 : BOTH_PAIN1;
			}
			else
			{
				anim = pull ? BOTH_PAIN1 : BOTH_PAIN4;
			}
			AngleVectors(haz_angles, trooper->client->ps.velocity, NULL, NULL);
			VectorScale(trooper->client->ps.velocity, anim == BOTH_PAIN1 ? -40.0f : 80.0f,
				trooper->client->ps.velocity);
			trooper->client->ps.pm_flags |= PMF_TIME_NOFRICTION;
			NPC_SetAnim(trooper, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			trooper->painDebounceTime += trooper->client->ps.torsoTimer;
			trooper->client->ps.pm_time = trooper->client->ps.torsoTimer;
		}
		if (trooper->NPC && trooper->NPC->shotTime < trooper->painDebounceTime)
		{
			trooper->NPC->shotTime = trooper->painDebounceTime;
		}
		trooper->client->ps.weaponTime = trooper->painDebounceTime - level.time;
	}
	else if (trooper->NPC && !trooper->enemy
		&& trooper->client->playerTeam != self->client->playerTeam
		&& !(trooper->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY)
		&& !(trooper->NPC->scriptFlags & SCF_IGNORE_ENEMIES)
		&& !(self->flags & FL_NOTARGET))
	{
		G_SetEnemy(trooper, self);
	}
}

static npcThrowReaction_t WP_NPCForceThrowReaction(gentity_t* target, gentity_t* self, const qboolean pull)
{
	if (target->s.number < MAX_CLIENTS || !target->NPC || !target->client)
	{
		return NPC_THROW_DEFAULT;
	}

	if (target->NPC->jumpState == JS_JUMPING)
	{
		//don't interrupt a scripted jump
		return NPC_THROW_IGNORE;
	}

	if (Jedi_WaitingAmbush(target) || PM_SaberInBrokenParry(target->client->ps.saberMove))
	{
		return NPC_THROW_KNOCKDOWN;
	}

	//Jedi don't get pushed, they resist as long as they aren't already attacking and are on the ground
	if (Q_irand(0, 2)
		&& target->health > 0
		&& target->client->ps.weapon == WP_SABER
		&& target->client->ps.fd.forceRageRecoveryTime < level.time
		&& (!WP_StrongPusher(self, qfalse)
			|| !Q_irand(0, 2)) //only 30% chance of resisting a Desann push (2026-12-14: a player Desann / Vader too)
		&& target->client->ps.groundEntityNum != ENTITYNUM_NONE
		&& InFront(self->r.currentOrigin, target->r.currentOrigin, target->client->ps.viewangles, 0.3f)
		&& (target->client->ps.powerups[PW_FORCE_PUSH] > level.time || target->client->ps.weaponTime <= 0))
	{
		if (target->client->ps.saberLockTime > level.time)
		{
			//they're in a lock
			if (target->client->ps.saberLockEnemy != self->s.number
				|| pull || self->client->ps.fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_3
				|| target->client->ps.fd.forcePowerLevel[FP_PUSH] > FORCE_LEVEL_2)
			{
				//not in a lock with me, or my push is too weak
				return NPC_THROW_IGNORE;
			}
		}

		int resist_chance = Q_irand(0, 2);
		if (g_npcspskill.integer == 1)
		{
			resist_chance = Q_irand(0, 3);
		}

		if (!pull
			&& self->client->ps.fd.forcePowerLevel[FP_PUSH] > FORCE_LEVEL_2
			&& !resist_chance
			&& target->client->ps.fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_3)
		{
			//a level 3 push can even knock down a jedi
			return PM_InKnockDown(&target->client->ps) ? NPC_THROW_IGNORE : NPC_THROW_KNOCKDOWN;
		}
		return NPC_THROW_RESIST;
	}

	//okay, everyone else
	return NPC_THROW_KNOCKDOWN;
}

extern void ChangeWeapon(const gentity_t* ent, int new_weapon);
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);

static void G_KnockOffVehicle(gentity_t* rider, const gentity_t* self, const qboolean pull)
{
	vec3_t rider_angles = { 0 }, f_dir = { 0 }, r_dir = { 0 }, dir_to_me = { 0 };

	if (!rider || !rider->client)
	{
		return;
	}
	Vehicle_t* p_veh = G_IsRidingVehicle(rider);
	if (!p_veh || !p_veh->m_pVehicleInfo)
	{
		return;
	}

	VectorCopy(rider->r.currentAngles, rider_angles);
	rider_angles[PITCH] = 0;
	AngleVectors(rider_angles, f_dir, r_dir, NULL);
	VectorSubtract(self->r.currentOrigin, rider->r.currentOrigin, dir_to_me);
	dir_to_me[2] = 0;
	VectorNormalize(dir_to_me);
	const float f_dot = DotProduct(f_dir, dir_to_me);
	if (f_dot >= 0.5f)
	{
		p_veh->m_EjectDir = pull ? VEH_EJECT_FRONT : VEH_EJECT_REAR;
	}
	else if (f_dot <= -0.5f)
	{
		p_veh->m_EjectDir = pull ? VEH_EJECT_REAR : VEH_EJECT_FRONT;
	}
	else if (DotProduct(r_dir, dir_to_me) >= 0.0f)
	{
		p_veh->m_EjectDir = pull ? VEH_EJECT_RIGHT : VEH_EJECT_LEFT;
	}
	else
	{
		p_veh->m_EjectDir = pull ? VEH_EJECT_LEFT : VEH_EJECT_RIGHT;
	}
	p_veh->m_pVehicleInfo->Eject(p_veh, (bgEntity_t*)rider, qtrue);
}

// SP's WP_DropWeapon for an NPC whose gun a force pull yanks away (wp_saber.cpp, 2026-11-19): it flies towards the
// puller, he's left with nothing (a thermal thrower with his fists); MP's TossClientWeapon is a player's (his ammo pool)
static void WP_NPCDropWeapon(gentity_t* dropper, const vec3_t pull_vec)
{
	const int old_weap = dropper->client->ps.weapon;
	const int replace_weap = old_weap == WP_THERMAL ? WP_MELEE : WP_NONE;
	vec3_t org = { 0 }, vel = { 0 };

	if (level.gametype == GT_SIEGE || old_weap <= WP_NONE || old_weap >= WP_NUM_WEAPONS)
	{
		return;
	}
	gitem_t* item = BG_FindItemForWeapon(old_weap);
	if (!item)
	{
		return;
	}

	VectorCopy(dropper->client->ps.origin, org);
	org[2] += 24.0f;
	VectorScale(pull_vec, 3.0f, vel); // (SP: the pull vector, not normalized, times 3)
	if (VectorLength(vel) > 1200.0f)
	{
		VectorNormalize(vel);
		VectorScale(vel, 1200.0f, vel);
	}
	if (vel[2] < 150.0f)
	{
		vel[2] = 150.0f; // not dropped down on you
	}

	gentity_t* weapon = LaunchItem(item, org, vel);
	if (weapon)
	{
		weapon->s.generic1 = dropper->s.number; // he can't grab it straight back
		weapon->s.powerups = level.time + 1500;
		weapon->forcePushTime = level.time + 600;
	}

	BG_TakeWeapon(dropper->client->ps.stats, old_weap);
	if (replace_weap != WP_NONE)
	{
		BG_GiveWeapon(dropper->client->ps.stats, replace_weap);
	}
	ChangeWeapon(dropper, replace_weap);
	dropper->client->ps.weapon = replace_weap;
	dropper->s.weapon = replace_weap;
	if (dropper->NPC)
	{
		dropper->NPC->last_ucmd.weapon = replace_weap;
	}
}

// a force push / pull on an NPC that doesn't resist it, the SP way (wp_saber.cpp ForceThrow, 2026-11-19). MP shoved
// NPCs as players: a set speed (mostly 200-250, SP throws them at about four times its knockback, ~700 for a level 3
// saber push), no moment of lost control, so they dropped where they stood; always the hard knockdown; a pull never
// took a trooper's gun. Now SP's: G_Throw with SP's knockback (lifted off the ground, its movement locked a moment,
// forcePushTime), the hard knockdown only for a hard push, a level 2+ pull yanks the gun of a trooper facing you; a
// key holder goes down where he stands. Flying into something then hurts (g_active.c G_NPCPmoveImpacts).
static void WP_NPCForceThrowShove(gentity_t* self, gentity_t* target, const qboolean pull, vec3_t impact_org,
	const int damage_level)
{
	const int power_use = pull ? FP_PULL : FP_PUSH;
	const int power_level = self->client->ps.fd.forcePowerLevel[power_use];
	const qboolean saber_off = self->client->ps.weapon == WP_SABER && BG_SabersOff(&self->client->ps);
	const qboolean unarmed = self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE
		|| saber_off && !PM_InKnockDown(&self->client->ps);
	const qboolean repulse = self->client->ps.weapon == WP_MELEE
		|| (self->client->ps.weapon == WP_NONE || saber_off) && self->client->ps.groundEntityNum == ENTITYNUM_NONE;
	float knockback = pull ? 0.0f : 200.0f;
	vec3_t push_dir = { 0 }, pull_vec = { 0 };
	qboolean strong = qfalse;

	// what every push does (as MP's): it breaks his grip on me, he's credited with a fall, the body push effect
	if (self->client->ps.fd.forceGripBeingGripped > level.time
		&& target->client->ps.fd.forceGripentity_num == self->s.number)
	{
		WP_ForcePowerStop(target, FP_GRIP);
		self->client->ps.fd.forceGripBeingGripped = 0;
		target->client->ps.fd.forceGripUseTime = level.time + 1000;
	}
	target->client->ps.otherKiller = self->s.number;
	target->client->ps.otherKillerTime = level.time + 5000;
	target->client->ps.otherKillerDebounceTime = level.time + 100;
	target->client->otherKillerMOD = MOD_UNKNOWN;
	target->client->otherKillerVehWeapon = 0;
	target->client->otherKillerWeaponType = WP_NONE;
	target->client->pushEffectTime = level.time + 600;

	if (pull)
	{
		VectorSubtract(self->client->ps.origin, target->client->ps.origin, push_dir);
	}
	else
	{
		VectorSubtract(target->client->ps.origin, self->client->ps.origin, push_dir);
	}
	VectorCopy(push_dir, pull_vec);

	if (target->message || target->flags & FL_NO_KNOCKBACK)
	{
		// an NPC who has a key: goes down where he stands
		VectorNormalize(push_dir);
		G_Knockdown(target, self, push_dir, 30, qtrue);
		G_Sound(target, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
		if (repulse)
		{
			RepulseDamage(self, target, impact_org, damage_level);
		}
		else if (!pull)
		{
			PushDamage(self, target, impact_org, damage_level);
		}
		return;
	}

	if (pull)
	{
		if (power_level > FORCE_LEVEL_1
			&& !(target->NPC && target->NPC->scriptFlags & SCF_DONT_FLEE) // can't run after it, so doesn't drop it
			&& target->client->NPC_class != CLASS_ROCKETTROOPER
			&& target->client->NPC_class != CLASS_VEHICLE
			&& target->client->NPC_class != CLASS_BOBAFETT
			&& target->client->NPC_class != CLASS_TUSKEN
			&& target->client->NPC_class != CLASS_HAZARD_TROOPER
			&& target->client->NPC_class != CLASS_ASSASSIN_DROID
			&& target->client->NPC_class != CLASS_DROIDEKA
			&& target->client->NPC_class != CLASS_SBD
			&& target->client->ps.weapon != WP_NONE
			&& target->client->ps.weapon != WP_SABER
			&& target->client->ps.weapon != WP_MELEE
			&& target->client->ps.weapon != WP_THERMAL
			&& target->client->ps.weapon != WP_CONCUSSION
			&& InFront(self->client->ps.origin, target->client->ps.origin, target->client->ps.viewangles, 0.0f))
		{
			// yank the weapon (he has to be facing me; level 1 just knocks him down)
			WP_NPCDropWeapon(target, pull_vec);
		}
		knockback += VectorNormalize(push_dir);
		if (knockback > 300.0f)
		{
			knockback = 300.0f;
		}
		if (power_level < FORCE_LEVEL_3)
		{
			knockback /= 3.0f;
		}
	}
	else
	{
		knockback -= VectorNormalize(push_dir);
		G_Sound(target, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
		if (knockback < 100.0f)
		{
			knockback = 100.0f;
		}
		if (power_level < FORCE_LEVEL_2)
		{
			knockback /= unarmed ? 2.0f : 3.0f;
		}
		else if (power_level == FORCE_LEVEL_2)
		{
			knockback = unarmed ? 125.0f : 100.0f;
		}
		else
		{
			knockback = unarmed ? 225.0f : 175.0f; // superpush
		}
	}

	// his absorb takes some of it
	int mod_power_level = wp_absorb_conversion(target, target->client->ps.fd.forcePowerLevel[FP_ABSORB],
		power_use, power_level, forcePowerNeeded[power_level][power_use]);
	if (target->client->NPC_class == CLASS_ASSASSIN_DROID || target->client->NPC_class == CLASS_HAZARD_TROOPER
		|| target->client->NPC_class == CLASS_DROIDEKA)
	{
		mod_power_level = 0;
	}
	if (mod_power_level != -1)
	{
		if (!mod_power_level)
		{
			knockback /= 10.0f;
		}
		else if (mod_power_level == 1)
		{
			knockback /= 6.0f;
		}
		else
		{
			knockback /= 2.0f;
		}
	}

	// actually push / pull him
	G_Throw(target, push_dir, knockback);
	target->forcePuller = self->s.number; // (he doesn't hurt me when pulled into me)
	if (target->client->ps.groundEntityNum != ENTITYNUM_NONE && target->client->ps.velocity[2] < knockback)
	{
		// on the ground: shoved up some
		target->client->ps.velocity[2] = knockback;
	}

	if (target->health > 0)
	{
		// a hard knockdown only for a hard push (SP: over 150 for a level 1 push, over 100 otherwise; Desann, the Sith
		// lords and Vader always knock you down hard, unless you're Luke)
		const float hard_at = !pull && power_level < FORCE_LEVEL_2 ? 150.0f : 100.0f;
		strong = !pull && knockback > hard_at ? qtrue : qfalse;
		if ((self->client->NPC_class == CLASS_DESANN || self->client->NPC_class == CLASS_SITHLORD
			|| self->client->NPC_class == CLASS_VADER) && target->client->NPC_class != CLASS_LUKE)
		{
			strong = qtrue;
		}
		G_Knockdown(target, self, push_dir, strong ? 100.0f : 30.0f, qtrue); // (G_Knockdown: over 100 x3 is the hard one)
		G_Sound(target, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
		if (repulse)
		{
			RepulseDamage(self, target, impact_org, damage_level);
		}
		else if (!pull)
		{
			PushDamage(self, target, impact_org, damage_level);
		}
	}
	target->forcePushTime = level.time + 600; // the push effect lasts 600 ms
}

extern void G_LimbForceMP(const gentity_t* self, gentity_t* limb, qboolean pull); // g_combat.c (g_limbPhysics)
// As SP: a func_static that is used by a force push / pull and has an NPC_targetname is for that one alone - the
// steps of kor1 and the pillar of kor2 are named for "player", so that a cultist's push does not work them. SP's
// player is the one "player"; in a Mission that name is the lead's, and every player may.
static qboolean ForceThrow_StaticIsForMe(const gentity_t* stat, const gentity_t* self)
{
	if (!stat->NPC_targetname || !stat->NPC_targetname[0])
	{
		return qtrue;
	}
	if (self->s.number < MAX_CLIENTS && !Q_stricmp(stat->NPC_targetname, "player"))
	{
		return qtrue;
	}
	return self->targetname && !Q_stricmp(stat->NPC_targetname, self->targetname) ? qtrue : qfalse;
}

// Force Throw also reaches falling objects, map physics props, and glass.
static qboolean ForceThrow_SPObject(const gentity_t* ent, const gentity_t* pusher)
{
	return ent->think == G_RunObject || ent->r.svFlags & SVF_GLASS_BRUSH || G_ThingPushable(ent, pusher) ? qtrue : qfalse;
}

extern qboolean PM_DeathCinAnim(int anim);
static void WP_NoForcePushResist(gentity_t* self, gentity_t* ent)
{
	if (!WP_NPCNoForce(ent, FP_PUSH) || !ent->client || ent->health <= 0 || (ent->client->ps.eFlags & EF_DEAD)
		|| ent->client->ps.pm_type == PM_DEAD || PM_DeathCinAnim(ent->client->ps.legsAnim))
	{
		return;
	}
	if (ent->client->NPC_class == CLASS_GUARD
		|| (ent->client->NPC_class == CLASS_JEDIMASTER && ent->client->ps.fd.forcePower < 30))
	{
		return;
	}
	if (ent->s.weapon == WP_SABER)
	{
		WP_ResistForcePush(ent, self, qtrue);
	}
	else
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_WIND, SETANIM_AFLAG_PACE);
	}
	ent->client->ps.powerups[PW_MEDITATE] = level.time + ent->client->ps.torsoTimer + 5000;
}

void ForceThrow(gentity_t* self, qboolean pull)
{
	//shove things in front of you away
	float dist = 0.0f;
	gentity_t* ent = NULL;
	static int entity_list[MAX_GENTITIES];
	static gentity_t* push_target[MAX_GENTITIES];
	int num_listed_entities = 0;
	static vec3_t mins, maxs;
	static vec3_t v;
	int i = 0, e = 0;
	int ent_count = 0;
	int radius = 1024; //since it's view-based now. //350;
	int power_level = 0;
	int vision_arc = 0;
	int push_power = 0;
	static vec3_t center, ent_org, size, forward, right, dir, fwdangles = { 0 };
	float dot1 = 0.0f;
	float cone = 0.0f;
	static trace_t tr;
	static vec3_t thispush_org;
	static vec3_t tfrom, tto = { 0 }, fwd;
	int power_use = 0;
	qboolean i_grip = qfalse;
	int damage_level = FORCE_LEVEL_0;

	saberInfo_t* saber1 = BG_MySaber(self->clientNum, 0);

	vision_arc = 0;

	if (self->client->ps.forceHandExtend != HANDEXTEND_NONE && (self->client->ps.forceHandExtend != HANDEXTEND_KNOCKDOWN
		|| !G_InGetUpAnim(&self->client->ps)) && !(self->client->ps.fd.forcePowersActive & 1 << FP_GRIP))
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (self->health <= 0)
	{
		return;
	}

	if (PM_SaberInKata(self->client->ps.saberMove))
	{
		return;
	}

	if (PM_SaberInnonblockableAttack(self->client->ps.torsoAnim))
	{
		return;
	}

	if (PM_InGetUp(&self->client->ps)
		|| PM_InForceGetUp(&self->client->ps)
		|| PM_InKnockDown(&self->client->ps)
		|| PM_KnockDownAnim(self->client->ps.legsAnim)
		|| PM_KnockDownAnim(self->client->ps.torsoAnim)
		|| PM_StaggerAnim(self->client->ps.torsoAnim))
	{
		return;
	}

	if (self->client->ps.saberLockTime > level.time)
	{
		if (pull || self->client->ps.fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_3)
		{
			//this can be a way to break out
			return;
		}
		//else, I'm breaking my half of the saberlock
		self->client->ps.saberLockTime = 0;
		self->client->ps.saberLockEnemy = ENTITYNUM_NONE;
	}

	if (pull)
	{
		power_use = FP_PULL;
		cone = forcePullCone[self->client->ps.fd.forcePowerLevel[FP_PULL]];
	}
	else
	{
		power_use = FP_PUSH;
		cone = forcePushCone[self->client->ps.fd.forcePowerLevel[FP_PUSH]];
	}

	if (!WP_ForcePowerUsable(self, power_use))
	{
		return;
	}

	if (self->r.svFlags & SVF_BOT && self->client->ps.weapon == WP_SABER) //npc force use limit
	{
		if (self->client->ps.fd.blockPoints < 75 || self->client->ps.fd.forcePower < 75)
		{
			return;
		}
	}

	if (self->client->ps.fd.forcePowersActive & 1 << FP_GRIP)
	{
		WP_ForcePowerStop(self, FP_GRIP);
		i_grip = qtrue;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE && self->client->ps.fd.forcePowerLevel[FP_PUSH] >
		FORCE_LEVEL_2
		&& (self->s.weapon == WP_MELEE ||
			self->s.weapon == WP_NONE ||
			self->s.weapon == WP_SABER && self->client->ps.saberHolstered))
	{
		damage_level = FORCE_LEVEL_3;
	}
	else if (self->client->ps.groundEntityNum == ENTITYNUM_NONE && self->client->ps.fd.forcePowerLevel[FP_PUSH] <
		FORCE_LEVEL_3
		&& (self->s.weapon == WP_MELEE ||
			self->s.weapon == WP_NONE ||
			self->s.weapon == WP_SABER && self->client->ps.saberHolstered))
	{
		damage_level = FORCE_LEVEL_2;
	}
	else
	{
		damage_level = FORCE_LEVEL_1;
	}

	if (!pull && self->client->ps.saberLockTime > level.time && self->client->ps.saberLockFrame)
	{
		if (saber1 && saber1->type == SABER_UNSTABLE //saber kylo
			|| saber1 && saber1->type == SABER_STAFF_UNSTABLE
			|| saber1 && saber1->type == SABER_SINGLE_KYLO_REN
			|| saber1 && saber1->type == SABER_STAFF_MAUL
			|| saber1 && saber1->type == SABER_SINGLE_BACKHAND
			|| saber1 && saber1->type == SABER_SINGLE_ASBACKHAND
			|| saber1 && saber1->type == SABER_SINGLE_ANAKIN
			|| saber1 && saber1->type == SABER_SINGLE_PALP
			|| saber1 && saber1->type == SABER_SINGLE_DOOKU
			|| saber1 && saber1->type == SABER_SINGLE_YODA) //saber yoda
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/push.mp3"));
		}
		else
		{
			if (self->client->ps.fd.forcePower < 50)
			{
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushyoda.mp3"));
			}
			else
			{
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushlow.mp3"));
			}
		}
		self->client->ps.powerups[PW_DISINT_4] = level.time + 1500;

		self->client->ps.saberLockHits += self->client->ps.fd.forcePowerLevel[FP_PUSH] * 2;

		WP_ForcePowerStart(self, FP_PUSH, 0);
		return;
	}

	if (self->client->ps.legsAnim == BOTH_KNOCKDOWN3
		|| self->client->ps.torsoAnim == BOTH_FORCE_GETUP_F1 && self->client->ps.torsoTimer > 400
		|| self->client->ps.torsoAnim == BOTH_FORCE_GETUP_F2 && self->client->ps.torsoTimer > 900
		|| self->client->ps.torsoAnim == BOTH_GETUP3 && self->client->ps.torsoTimer > 500
		|| self->client->ps.torsoAnim == BOTH_GETUP4 && self->client->ps.torsoTimer > 300
		|| self->client->ps.torsoAnim == BOTH_GETUP5 && self->client->ps.torsoTimer > 500)
	{
		//we're face-down, so we'd only be force-push/pulling the floor
		return;
	}

	WP_ForcePowerStart(self, power_use, 0);

	//make sure this plays and that you cannot press fire for about 1 second after this
	if (pull)
	{
		//RACC - force pull
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/pull.wav"));
		if (self->client->ps.forceHandExtend == HANDEXTEND_NONE)
		{
			self->client->ps.forceHandExtend = HANDEXTEND_FORCEPULL;
			self->client->ps.forceHandExtendTime = level.time + 600;
		}
		self->client->ps.powerups[PW_DISINT_4] = self->client->ps.forceHandExtendTime + 200;
		self->client->ps.powerups[PW_PULL] = self->client->ps.powerups[PW_DISINT_4];
	}
	else
	{
		//RACC - Force Push
		if (self->client->ps.weapon == WP_MELEE ||
			self->client->ps.weapon == WP_NONE ||
			self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered)
		{
			//2-handed PUSH
			if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/repulsepush.wav"));
			}
			else
			{
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushhard.mp3"));
			}
		}
		else if (saber1 && saber1
			->
			type == SABER_SINGLE_YODA
			) //saber yoda
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushyoda.mp3"));
		}
		else if (saber1 && saber1->type == SABER_UNSTABLE //saber kylo
			|| saber1 && saber1->type == SABER_STAFF_UNSTABLE
			|| saber1 && saber1->type == SABER_SINGLE_KYLO_REN
			|| saber1 && saber1->type == SABER_STAFF_MAUL
			|| saber1 && saber1->type == SABER_SINGLE_BACKHAND
			|| saber1 && saber1->type == SABER_SINGLE_ASBACKHAND
			|| saber1 && saber1->type == SABER_SINGLE_ANAKIN
			|| saber1 && saber1->type == SABER_SINGLE_PALP
			|| saber1 && saber1->type == SABER_SINGLE_DOOKU
			|| saber1 && saber1->type == SABER_SINGLE_YODA) //saber yoda
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/push.mp3"));
		}
		else
			if (self->client->ps.fd.forcePower < 30 || PM_InKnockDown(&self->client->ps))
			{
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushyoda.mp3"));
			}
			else
			{
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushlow.mp3"));
			}
		if (self->client->ps.forceHandExtend == HANDEXTEND_NONE)
		{
			self->client->ps.forceHandExtend = HANDEXTEND_FORCEPUSH;
			self->client->ps.forceHandExtendTime = level.time + 650;
		}
		else if (self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN && G_InGetUpAnim(&self->client->ps))
		{
			//RACC - Force Pushed while in get up animation.
			if (self->client->ps.forceDodgeAnim > 4)
			{
				self->client->ps.forceDodgeAnim -= 8;
			}
			self->client->ps.forceDodgeAnim += 8;
			//special case, play push on upper torso, but keep playing current knockdown anim on legs
		}
		self->client->ps.powerups[PW_DISINT_4] = level.time + 1100;
		self->client->ps.powerups[PW_PULL] = 0;
	}

	VectorCopy(self->client->ps.viewangles, fwdangles);
	AngleVectors(fwdangles, forward, right, NULL);
	VectorCopy(self->client->ps.origin, center);

	for (i = 0; i < 3; i++)
	{
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}

	if (pull)
	{
		power_level = self->client->ps.fd.forcePowerLevel[FP_PULL];
		push_power = 256 * self->client->ps.fd.forcePowerLevel[FP_PULL];
	}
	else
	{
		power_level = self->client->ps.fd.forcePowerLevel[FP_PUSH];
		push_power = 256 * self->client->ps.fd.forcePowerLevel[FP_PUSH];
	}

	if (!power_level)
	{
		//Shouldn't have made it here..
		return;
	}

	if (power_level == FORCE_LEVEL_2)
	{
		vision_arc = 60;
	}
	else if (power_level == FORCE_LEVEL_3)
	{
		vision_arc = 180;
	}

	if (power_level == FORCE_LEVEL_1)
	{
		//can only push/pull targeted things at level 1
		VectorCopy(self->client->ps.origin, tfrom);
		tfrom[2] += self->client->ps.viewheight;
		AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
		tto[0] = tfrom[0] + fwd[0] * radius / 2;
		tto[1] = tfrom[1] + fwd[1] * radius / 2;
		tto[2] = tfrom[2] + fwd[2] * radius / 2;

		// the map's crate he aims at is an entity first (g_things.c), as far as single player's push reaches at level 1
		G_ThingStaticsCone(self, tfrom, tfrom, fwd, 384.0f, 1.0f);

		trap->Trace(&tr, tfrom, NULL, NULL, tto, self->s.number, MASK_PLAYERSOLID | CONTENTS_TRIGGER, qfalse, 0, 0);

		if (tr.fraction != 1.0 &&
			tr.entityNum != ENTITYNUM_NONE)
		{
			if (!g_entities[tr.entityNum].client && g_entities[tr.entityNum].s.eType == ET_NPC)
			{
				//g2animent
				if (g_entities[tr.entityNum].s.genericenemyindex < level.time)
				{
					g_entities[tr.entityNum].s.genericenemyindex = level.time + 2000;
				}
			}
			num_listed_entities = 0;
			entity_list[num_listed_entities] = tr.entityNum;

			if (pull)
			{
				if (!ForcePowerUsableOn(self, &g_entities[tr.entityNum], FP_PULL))
				{
					WP_NoForcePushResist(self, &g_entities[tr.entityNum]);
					return;
				}
			}
			else
			{
				if (!ForcePowerUsableOn(self, &g_entities[tr.entityNum], FP_PUSH))
				{
					WP_NoForcePushResist(self, &g_entities[tr.entityNum]);
					return;
				}
			}

			// if a CONTENTS_TRIGGER was traced, must be an item
			if (g_entities[tr.entityNum].r.contents == CONTENTS_TRIGGER && g_entities[tr.entityNum].s.eType != ET_ITEM)
				return;

			num_listed_entities++;
		}
		else
		{
			//didn't get anything, so just
			return;
		}

		//now check for brush based force moveable objects.
		{
			int i1 = 0;
			int func_num = 0;
			// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
			static int func_list[MAX_GENTITIES];
			gentity_t* funcEnt = NULL;

			func_num = trap->EntitiesInBox(mins, maxs, func_list, MAX_GENTITIES);

			if (num_listed_entities <= 0)
				return;

			for (i1 = 0; i1 < func_num; i1++)
			{
				funcEnt = &g_entities[func_list[i1]];
				if (!funcEnt->client && funcEnt->s.number != tr.entityNum)
				{
					//we have one, add it to the actual push list.
					entity_list[num_listed_entities] = funcEnt->s.number;
					num_listed_entities++;
				}
			}
		}
	}
	else
	{
		gentity_t* aiming_at = NULL;
		{
			// the map's crates it reaches are entities first (g_things.c) - with single player's reach and cone
			// (wp_saber.cpp forcePushPullRadius, forcePushCone, forcePullCone)
			static const float static_reach[4] = { 0.0f, 384.0f, 448.0f, 512.0f };
			static const float static_push_cone[4] = { 1.0f, 1.0f, 0.8f, 0.6f };
			static const float static_pull_cone[4] = { 1.0f, 1.0f, 1.0f, 0.8f };
			const int static_level = power_level < 0 ? 0 : power_level > 3 ? 3 : power_level;
			vec3_t static_eye = { 0 };
			VectorCopy(self->client->ps.origin, static_eye);
			static_eye[2] += self->client->ps.viewheight;
			G_ThingStaticsCone(self, static_eye, center, forward, static_reach[static_level],
				pull ? static_pull_cone[static_level] : static_push_cone[static_level]);
		}
		num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

		e = 0;

		while (e < num_listed_entities)
		{
			ent = &g_entities[entity_list[e]];

			if (!ent->client && ent->s.eType == ET_NPC)
			{
				//g2animent
				if (ent->s.genericenemyindex < level.time)
				{
					ent->s.genericenemyindex = level.time + 2000;
				}
			}
			if (Q_stricmp(ent->classname, "sentryGun") == 0)
			{
				VectorCopy(self->client->ps.origin, tfrom);
				tfrom[2] += self->client->ps.viewheight;
				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				tto[0] = tfrom[0] + fwd[0] * radius / 2;
				tto[1] = tfrom[1] + fwd[1] * radius / 2;
				tto[2] = tfrom[2] + fwd[2] * radius / 2;

				trap->Trace(&tr, tfrom, NULL, NULL, tto, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);

				if (tr.fraction != 1.0 &&
					tr.entityNum != ENTITYNUM_NONE)
				{
					if (!g_entities[tr.entityNum].client && g_entities[tr.entityNum].s.eType == ET_NPC)
					{
						//g2animent
						if (g_entities[tr.entityNum].s.genericenemyindex < level.time)
						{
							g_entities[tr.entityNum].s.genericenemyindex = level.time + 2000;
						}
					}
					aiming_at = &g_entities[tr.entityNum];
					if (ent == aiming_at) //Looking at the sentry...so deactivate for 10 seconds
						ent->nextthink = level.time + 5000;
				}
			}

			if (ent)
			{
				if (ent->client)
				{
					VectorCopy(ent->client->ps.origin, thispush_org);
				}
				else
				{
					VectorCopy(ent->s.pos.trBase, thispush_org);
				}
			}

			if (ent)
			{
				vec3_t a = { 0 };
				if (G_CorpsePushable(ent))
				{// a body in its ragdoll window: G_ForceThrowCorpses
					entity_list[e] = ENTITYNUM_NONE;
					e++;
					continue;
				}
				//not in the arc, don't consider it
				VectorCopy(self->client->ps.origin, tto);
				tto[2] += self->client->ps.viewheight;
				VectorSubtract(thispush_org, tto, a);
				vectoangles(a, a);

				if (ent->client && !in_field_of_vision(self->client->ps.viewangles, vision_arc, a) &&
					ForcePowerUsableOn(self, ent, power_use))
				{
					//only bother with arc rules if the victim is a client
					entity_list[e] = ENTITYNUM_NONE;
				}
				else if (ent->client)
				{
					if (pull)
					{
						if (!ForcePowerUsableOn(self, ent, FP_PULL))
						{
							if (in_field_of_vision(self->client->ps.viewangles, vision_arc, a))
							{
								WP_NoForcePushResist(self, ent);
							}
							entity_list[e] = ENTITYNUM_NONE;
						}
					}
					else
					{
						if (!ForcePowerUsableOn(self, ent, FP_PUSH))
						{
							if (in_field_of_vision(self->client->ps.viewangles, vision_arc, a))
							{
								WP_NoForcePushResist(self, ent);
							}
							entity_list[e] = ENTITYNUM_NONE;
						}
					}
				}
			}
			e++;
		}
	}

	// the bodies in their ragdoll window
	G_ForceThrowCorpses(self, pull, radius, vision_arc);

	// SP's forward_ent (wp_saber.cpp ForceThrow): what the crosshair is right on. It needs no line of sight to the centre of
	// its box below - a force door set in its frame (kor1, yavin2, t1_surprise) has that centre behind the frame, so MP
	// never moved it - and a SOLITARY func_static is only pushed / pulled when it is this one
	gentity_t* forwardEnt = NULL;
	{
		trace_t forwardTrace;
		vec3_t forwardFrom, forwardDir, forwardEnd;

		VectorCopy(self->client->ps.origin, forwardFrom);
		forwardFrom[2] += self->client->ps.viewheight;
		AngleVectors(self->client->ps.viewangles, forwardDir, NULL, NULL);
		VectorMA(forwardFrom, radius, forwardDir, forwardEnd);
		trap->Trace(&forwardTrace, forwardFrom, vec3_origin, vec3_origin, forwardEnd, self->s.number,
			MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE, qfalse, 0, 0);
		if (forwardTrace.entityNum < ENTITYNUM_WORLD)
		{
			forwardEnt = &g_entities[forwardTrace.entityNum];
		}
	}

	//REPULSE ########################################################################## IN THE AIR PUSH
	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE
		&& (self->s.weapon == WP_MELEE || self->s.weapon == WP_NONE || self->s.weapon == WP_SABER && BG_SabersOff(
			&self->client->ps)))
	{
		if (pull)
		{
			for (e = 0; e < num_listed_entities; e++)
			{
				if (entity_list[e] != ENTITYNUM_NONE &&
					entity_list[e] >= 0 &&
					entity_list[e] < MAX_GENTITIES)
				{
					ent = &g_entities[entity_list[e]];
				}
				else
				{
					ent = NULL;
				}

				if (!ent)
					continue;
				if (ent == self)
					continue;
				if (ent->client && OnSameTeam(ent, self))
				{
					continue;
				}
				if (!ent->inuse)
					continue;
				if (ent->s.eType != ET_MISSILE)
				{
					if (ent->s.eType != ET_ITEM)
					{
						if (Q_stricmp("func_button", ent->classname) == 0)
						{
							//we might push it
							if (pull || !(ent->spawnflags & SPF_BUTTON_FPUSHABLE))
							{
								//not force-pushable, never pullable
								continue;
							}
						}
						else
						{
							if (ent->s.eFlags & EF_NODRAW)
							{
								continue;
							}
							if (!ent->client)
							{
								if (Q_stricmp("lightsaber", ent->classname) != 0)
								{
									//not a lightsaber
									if (Q_stricmp("func_door", ent->classname) != 0 || !(ent->spawnflags & 2))
									{
										//not a force-usable door
										if (Q_stricmp("func_static", ent->classname) != 0 || !(ent->spawnflags & 1
											/*F_PUSH*/) && !(ent->spawnflags & 2) || ent->spawnflags & 32/*SOLITARY*/)
										{
											//not a force-usable func_static
											if (Q_stricmp("limb", ent->classname) && (!g_limbPhysics.integer || Q_stricmp("playerlimb", ent->classname)) && !ForceThrow_SPObject(ent, self))
											{
												//not a limb
												continue;
											}
										}
									}
									else if (ent->moverState != MOVER_POS1 && ent->moverState != MOVER_POS2)
									{
										//not at rest
										continue;
									}
								}
							}
							else if (ent->client->NPC_class == CLASS_GALAKMECH
								|| ent->client->NPC_class == CLASS_ATST
								|| ent->client->NPC_class == CLASS_RANCOR)
							{
								//can't push ATST or Galak or Rancor
								continue;
							}
						}
					}
				}
				else
				{
					if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
					{
						//can't force-push/pull stuck missiles (detpacks, tripmines)
						continue;
					}
					if (ent->s.pos.trType == TR_STATIONARY && ent->s.weapon != WP_THERMAL)
					{
						//only thermal detonators can be pushed once stopped
						continue;
					}
				}

				//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
				// find the distance from the edge of the bounding box
				for (i = 0; i < 3; i++)
				{
					if (center[i] < ent->r.absmin[i])
					{
						v[i] = ent->r.absmin[i] - center[i];
					}
					else if (center[i] > ent->r.absmax[i])
					{
						v[i] = center[i] - ent->r.absmax[i];
					}
					else
					{
						v[i] = 0;
					}
				}

				VectorSubtract(ent->r.absmax, ent->r.absmin, size);
				VectorMA(ent->r.absmin, 0.5, size, ent_org);

				VectorSubtract(ent_org, center, dir);
				VectorNormalize(dir);
				if ((dot1 = DotProduct(dir, forward)) < 0.6)
					continue;

				dist = VectorLength(v);

				//Now check and see if we can actually deflect it
				//method1
				//if within a certain range, deflect it
				if (dist >= radius)
				{
					continue;
				}

				//in PVS?
				if (!ent->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
				{
					//must be in PVS
					continue;
				}

				//really should have a clear LOS to this thing...
				trap->Trace(&tr, self->client->ps.origin, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT,
					qfalse, 0, 0);
				if (ent != forwardEnt && tr.fraction < 1.0f && tr.entityNum != ent->s.number)
				{
					//must have clear LOS
					//try from eyes too before you give up
					vec3_t eye_point = { 0 };
					VectorCopy(self->client->ps.origin, eye_point);
					eye_point[2] += self->client->ps.viewheight;
					trap->Trace(&tr, eye_point, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT, qfalse, 0,
						0);

					if (tr.fraction < 1.0f && tr.entityNum != ent->s.number)
					{
						continue;
					}
				}

				// ok, we are within the radius, add us to the incoming list
				push_target[ent_count] = ent;
				ent_count++;
			}
		}
		else
		{
			for (e = 0; e < num_listed_entities; e++)
			{
				if (entity_list[e] != ENTITYNUM_NONE &&
					entity_list[e] >= 0 &&
					entity_list[e] < MAX_GENTITIES)
				{
					ent = &g_entities[entity_list[e]];
				}
				else
				{
					ent = NULL;
				}

				if (!ent)
					continue;
				if (ent == self)
					continue;
				if (ent->client && OnSameTeam(ent, self))
				{
					continue;
				}
				if (!ent->inuse)
					continue;
				if (ent->s.eType != ET_MISSILE)
				{
					if (g_pushitems.integer || ent->s.eType != ET_ITEM)
					{
						if (Q_stricmp("func_button", ent->classname) == 0)
						{
							//we might push it
							if (pull || !(ent->spawnflags & SPF_BUTTON_FPUSHABLE))
							{
								//not force-pushable, never pullable
								continue;
							}
						}
						else
						{
							if (ent->s.eFlags & EF_NODRAW)
							{
								continue;
							}
							if (!ent->client)
							{
								if (!g_pushitems.integer)
								{
									if (Q_stricmp("lightsaber", ent->classname) != 0)
									{
										//not a lightsaber
										if (Q_stricmp("func_door", ent->classname) != 0 || !(ent->spawnflags & 2))
										{
											//not a force-usable door
											if (Q_stricmp("func_static", ent->classname) != 0 || !(ent->spawnflags & 1)
												&& !(ent->spawnflags & 2) || ent->spawnflags & 32/*SOLITARY*/)
											{
												//not a force-usable func_static
												if (Q_stricmp("limb", ent->classname) && (!g_limbPhysics.integer || Q_stricmp("playerlimb", ent->classname)) && !ForceThrow_SPObject(ent, self))
												{
													//not a limb
													continue;
												}
											}
										}
										else if (ent->moverState != MOVER_POS1 && ent->moverState != MOVER_POS2)
										{
											//not at rest
											continue;
										}
									}
								}
							}
							else if (ent->client->NPC_class == CLASS_GALAKMECH
								|| ent->client->NPC_class == CLASS_ATST
								|| ent->client->NPC_class == CLASS_SBD
								|| ent->client->NPC_class == CLASS_RANCOR
								|| ent->client->NPC_class == CLASS_WAMPA
								|| ent->client->NPC_class == CLASS_SAND_CREATURE)
							{
								//can't push ATST or Galak or Rancor
								continue;
							}
						}
					}
				}
				else
				{
					//RACC - Missiles
					if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
					{
						//can't force-push/pull stuck missiles (detpacks, tripmines)
						continue;
					}
					if (ent->s.pos.trType == TR_STATIONARY && ent->s.weapon != WP_THERMAL)
					{
						//only thermal detonators can be pushed once stopped
						continue;
					}
				}

				//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
				// find the distance from the edge of the bounding box
				for (i = 0; i < 3; i++)
				{
					if (center[i] < ent->r.absmin[i])
					{
						v[i] = ent->r.absmin[i] - center[i];
					}
					else if (center[i] > ent->r.absmax[i])
					{
						v[i] = center[i] - ent->r.absmax[i];
					}
					else
					{
						v[i] = 0;
					}
				}

				VectorSubtract(ent->r.absmax, ent->r.absmin, size);
				VectorMA(ent->r.absmin, 0.5, size, ent_org);

				VectorSubtract(ent_org, center, dir);
				VectorNormalize(dir);

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					if (cone < 1.0f)
					{
						//must be within the forward cone
						if (ent->client && !pull
							&& ent->client->ps.fd.forceGripentity_num == self->s.number)
						{
							//this is the guy that's force-gripping me, use a wider cone regardless of force power level
							if ((dot1 = DotProduct(dir, forward)) < cone - 0.3f)
								continue;
						}
						else if (ent->s.eType == ET_MISSILE)
						{
							//missiles are easier to force-push, never require direct trace (FIXME: maybe also items and general physics objects)
							if ((dot1 = DotProduct(dir, forward)) < cone - 0.3f)
								continue;
						}
						else if ((dot1 = DotProduct(dir, forward)) < cone)
						{
							continue;
						}
					}
					else if (ent->s.eType == ET_MISSILE)
					{
						//a missile and we're at force level 1... just use a small cone, but not ridiculously small
						if ((dot1 = DotProduct(dir, forward)) < 0.75f)
						{
							continue;
						}
					}
				}

				dist = VectorLength(v);

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//if within a certain range, deflect it
					if (ent->s.eType == ET_MISSILE && cone >= 1.0f)
					{
						//smaller radius on missile checks at force push 1
						if (dist >= 192)
						{
							continue;
						}
					}
					else if (dist >= radius)
					{
						continue;
					}
				}
				else if (dist >= radius)
				{
					continue;
				}

				if (!ent->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
				{
					//must be in PVS
					continue;
				}

				//really should have a clear LOS to this thing...
				trap->Trace(&tr, self->client->ps.origin, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT,
					qfalse, 0, 0);
				if (ent != forwardEnt && tr.fraction < 1.0f && tr.entityNum != ent->s.number)
				{
					//must have clear LOS
					//try from eyes too before you give up
					vec3_t eye_point = { 0 };
					VectorCopy(self->client->ps.origin, eye_point);
					eye_point[2] += self->client->ps.viewheight;
					trap->Trace(&tr, eye_point, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT, qfalse, 0,
						0);

					if (tr.fraction < 1.0f && tr.entityNum != ent->s.number)
					{
						continue;
					}
				}

				// ok, we are within the radius, add us to the incoming list
				push_target[ent_count] = ent;
				ent_count++;
			}
		}
	}
	else // ON THE GROUND ################################## NORMAL PUSH
	{
		for (e = 0; e < num_listed_entities; e++)
		{
			if (entity_list[e] != ENTITYNUM_NONE &&
				entity_list[e] >= 0 &&
				entity_list[e] < MAX_GENTITIES)
			{
				ent = &g_entities[entity_list[e]];
			}
			else
			{
				ent = NULL;
			}

			if (!ent)
				continue;
			if (ent == self)
				continue;
			if (ent->client && OnSameTeam(ent, self))
			{
				continue;
			}
			if (!ent->inuse)
				continue;
			if (ent->s.eType != ET_MISSILE)
			{
				if (ent->s.eType != ET_ITEM)
				{
					if (Q_stricmp("func_button", ent->classname) == 0)
					{
						//we might push it
						if (pull || !(ent->spawnflags & SPF_BUTTON_FPUSHABLE))
						{
							//not force-pushable, never pullable
							continue;
						}
					}
					else
					{
						if (ent->s.eFlags & EF_NODRAW)
						{
							continue;
						}
						if (!ent->client)
						{
							if (Q_stricmp("lightsaber", ent->classname) != 0)
							{
								//not a lightsaber
								if (Q_stricmp("func_door", ent->classname) != 0 || !(ent->spawnflags & 2))
								{
									//not a force-usable door
									if (Q_stricmp("func_static", ent->classname) != 0 || !(ent->spawnflags & 1) && !(
										ent->spawnflags & 2) || ent->spawnflags & 32/*SOLITARY*/)
									{
										//not a force-usable func_static
										if (Q_stricmp("limb", ent->classname) && (!g_limbPhysics.integer || Q_stricmp("playerlimb", ent->classname)) && !ForceThrow_SPObject(ent, self))
										{
											//not a limb
											continue;
										}
									}
								}
								else if (ent->moverState != MOVER_POS1 && ent->moverState != MOVER_POS2)
								{
									//not at rest
									continue;
								}
							}
						}
						else if (ent->client->NPC_class == CLASS_GALAKMECH
							|| ent->client->NPC_class == CLASS_ATST
							|| ent->client->NPC_class == CLASS_RANCOR)
						{
							//can't push ATST or Galak or Rancor
							continue;
						}
					}
				}
			}
			else
			{
				if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
				{
					//can't force-push/pull stuck missiles (detpacks, tripmines)
					continue;
				}
				if (ent->s.pos.trType == TR_STATIONARY && ent->s.weapon != WP_THERMAL)
				{
					//only thermal detonators can be pushed once stopped
					continue;
				}
			}

			//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
			// find the distance from the edge of the bounding box
			for (i = 0; i < 3; i++)
			{
				if (center[i] < ent->r.absmin[i])
				{
					v[i] = ent->r.absmin[i] - center[i];
				}
				else if (center[i] > ent->r.absmax[i])
				{
					v[i] = center[i] - ent->r.absmax[i];
				}
				else
				{
					v[i] = 0;
				}
			}

			VectorSubtract(ent->r.absmax, ent->r.absmin, size);
			VectorMA(ent->r.absmin, 0.5, size, ent_org);

			VectorSubtract(ent_org, center, dir);
			VectorNormalize(dir);
			if ((dot1 = DotProduct(dir, forward)) < 0.6)
				continue;

			dist = VectorLength(v);

			//Now check and see if we can actually deflect it
			//method1
			//if within a certain range, deflect it
			if (dist >= radius)
			{
				continue;
			}

			//in PVS?
			if (!ent->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
			{
				//must be in PVS
				continue;
			}

			//really should have a clear LOS to this thing...
			trap->Trace(&tr, self->client->ps.origin, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT,
				qfalse, 0, 0);
			if (ent != forwardEnt && tr.fraction < 1.0f && tr.entityNum != ent->s.number)
			{
				//must have clear LOS
				//try from eyes too before you give up
				vec3_t eye_point = { 0 };
				VectorCopy(self->client->ps.origin, eye_point);
				eye_point[2] += self->client->ps.viewheight;
				trap->Trace(&tr, eye_point, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT, qfalse, 0, 0);

				if (tr.fraction < 1.0f && tr.entityNum != ent->s.number)
				{
					continue;
				}
			}

			// ok, we are within the radius, add us to the incoming list
			push_target[ent_count] = ent;
			ent_count++;
		}
	}

	// SP: a SOLITARY force-usable func_static (sf 32: kor1's button puzzle) is only pushed / pulled when looked right at,
	// and then nothing else is (it's left out of the lists above). NPC_targetname: only that one may
	if (forwardEnt && !forwardEnt->client && forwardEnt->classname && !Q_stricmp("func_static", forwardEnt->classname)
		&& forwardEnt->spawnflags & (1 | 2) && forwardEnt->spawnflags & 32
		&& ForceThrow_StaticIsForMe(forwardEnt, self))
	{
		push_target[0] = forwardEnt;
		ent_count = 1;
	}

	if (ent_count)
	{
		int x = 0;
		int push_power_mod = 0;
		//method1:
		for (x = 0; x < ent_count; x++)
		{
			int mod_power_level = power_level;

			push_power = 256 * mod_power_level;

			if (push_target[x]->client)
			{
				VectorCopy(push_target[x]->client->ps.origin, thispush_org);
			}
			else
			{
				VectorCopy(push_target[x]->s.origin, thispush_org);
			}

			if (push_target[x]->client)
			{
				vec3_t push_dir = { 0 };
				qboolean was_wall_grabbing = qfalse;
				qboolean can_pull_weapon = qtrue;
				float dir_len = 0;

				if (push_target[x]->client->NPC_class == CLASS_HAZARD_TROOPER && push_target[x]->health > 0)
				{
					WP_ForceThrowHazardTrooper(self, push_target[x], pull);
					continue;
				}

				if (push_target[x]->client->ps.pm_flags & PMF_STUCK_TO_WALL)
				{
					//no resistance if stuck to wall
					was_wall_grabbing = qtrue;

					if (PM_InLedgeMove(push_target[x]->client->ps.legsAnim))
					{
						G_LetGoOfLedge(push_target[x]);
					}
					else
					{
						G_LetGoOfWall(push_target[x]);
					}
				}

				push_power_mod = push_power;

				//NPCs react the SP way; players and bots keep the MP rules
				npcThrowReaction_t npc_reaction = WP_NPCForceThrowReaction(push_target[x], self, pull);
				if (npc_reaction == NPC_THROW_RESIST && was_wall_grabbing)
				{
					//no resistance if stuck to wall
					npc_reaction = NPC_THROW_KNOCKDOWN;
				}
				if (npc_reaction == NPC_THROW_IGNORE)
				{
					continue;
				}

				//switched to more logical wasWallGrabbing toggle.
				if (npc_reaction == NPC_THROW_RESIST
					|| npc_reaction == NPC_THROW_DEFAULT
					&& (!was_wall_grabbing && ShouldPlayerResistForceThrow(push_target[x], self, pull) ||
						playeris_resisting_force_throw(push_target[x], self)
						&& push_target[x]->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY))
				{
					//racc - player blocked the throw.
					if (pull)
					{
						G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pull.wav"));
						push_target[x]->client->ps.forceHandExtendTime = level.time + 600;
					}
					else
					{
						if (self->client->ps.weapon == WP_MELEE ||
							self->client->ps.weapon == WP_NONE ||
							self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered)
						{
							//2-handed PUSH
							if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/repulsepush.wav"));
							}
							else
							{
								G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushhard.mp3"));
							}
						}
						else if (saber1 && saber1->type == SABER_SINGLE_YODA) //saber yoda
						{
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushyoda.mp3"));
						}
						else if (saber1 && saber1->type == SABER_UNSTABLE //saber kylo
							|| saber1 && saber1->type == SABER_STAFF_UNSTABLE
							|| saber1 && saber1->type == SABER_SINGLE_KYLO_REN
							|| saber1 && saber1->type == SABER_STAFF_MAUL
							|| saber1 && saber1->type == SABER_SINGLE_BACKHAND
							|| saber1 && saber1->type == SABER_SINGLE_ASBACKHAND
							|| saber1 && saber1->type == SABER_SINGLE_ANAKIN
							|| saber1 && saber1->type == SABER_SINGLE_PALP
							|| saber1 && saber1->type == SABER_SINGLE_DOOKU
							|| saber1 && saber1->type == SABER_SINGLE_YODA) //saber yoda
						{
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/push.mp3"));
						}
						else
						{
							if (self->client->ps.fd.forcePower < 30 || PM_InKnockDown(&self->client->ps))
							{
								G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushyoda.mp3"));
							}
							else
							{
								G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushlow.mp3"));
							}
						}
						push_target[x]->client->ps.forceHandExtendTime = level.time + 650;
					}
					push_target[x]->client->ps.powerups[PW_DISINT_4] = push_target[x]->client->ps.forceHandExtendTime + 200;

					if (pull)
					{
						push_target[x]->client->ps.powerups[PW_PULL] = push_target[x]->client->ps.powerups[PW_DISINT_4];
					}
					else
					{
						push_target[x]->client->ps.powerups[PW_PULL] = 0;
					}

					//Make a counter-throw effect
					WP_ResistForcePush(push_target[x], self, qfalse);
					continue;
				}

				G_KnockOffVehicle(push_target[x], self, pull);

				if (npc_reaction == NPC_THROW_KNOCKDOWN)
				{
					//an NPC who doesn't resist: shoved the SP way (2026-11-19)
					WP_NPCForceThrowShove(self, push_target[x], pull, tr.endpos, damage_level);
					continue;
				}

				//shove them
				if (pull)
				{
					VectorSubtract(self->client->ps.origin, thispush_org, push_dir);

					if (push_target[x]->client && VectorLength(push_dir) <= 256)
					{
						if (!OnSameTeam(self, push_target[x]) && push_target[x]->client->ps.saberFatigueChainCount <
							MISHAPLEVEL_HEAVY)
						{
							can_pull_weapon = qfalse;
						}
						if (!OnSameTeam(self, push_target[x]) && can_pull_weapon)
						{
							// pull the weapon out of the player's hand.
							VectorCopy(self->client->ps.origin, tfrom);
							tfrom[2] += self->client->ps.viewheight;
							AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
							tto[0] = tfrom[0] + fwd[0] * radius / 2;
							tto[1] = tfrom[1] + fwd[1] * radius / 2;
							tto[2] = tfrom[2] + fwd[2] * radius / 2;

							trap->Trace(&tr, tfrom, NULL, NULL, tto, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);

							if (tr.fraction != 1.0
								&& tr.entityNum == push_target[x]->s.number)
							{
								vec3_t vecnorm = { 0 };
								vec3_t uorg = { 0 };
								VectorCopy(self->client->ps.origin, uorg);
								uorg[2] += 64;

								VectorSubtract(uorg, thispush_org, vecnorm);
								VectorNormalize(vecnorm);

								TossClientWeapon(push_target[x], vecnorm, 500);
							}
						}
					}
				}
				else
				{
					VectorSubtract(thispush_org, self->client->ps.origin, push_dir);
				}

				if (!dir_len)
				{
					dir_len = VectorLength(push_dir);
				}

				VectorNormalize(push_dir);

				if (push_target[x]->client)
				{
					//escape a force grip if we're in one
					if (self->client->ps.fd.forceGripBeingGripped > level.time)
					{
						//force the enemy to stop gripping me if I managed to push him
						if (push_target[x]->client->ps.fd.forceGripentity_num == self->s.number)
						{
							WP_ForcePowerStop(push_target[x], FP_GRIP);
							self->client->ps.fd.forceGripBeingGripped = 0;
							push_target[x]->client->ps.fd.forceGripUseTime = level.time + 1000;
							//since we just broke out of it..
						}
					}

					push_target[x]->client->ps.otherKiller = self->s.number;
					push_target[x]->client->ps.otherKillerTime = level.time + 5000;
					push_target[x]->client->ps.otherKillerDebounceTime = level.time + 100;
					push_target[x]->client->otherKillerMOD = MOD_UNKNOWN;
					push_target[x]->client->otherKillerVehWeapon = 0;
					push_target[x]->client->otherKillerWeaponType = WP_NONE;

					push_power_mod -= dir_len * 0.7;

					if (push_power_mod < 100)
					{
						push_power_mod = 100;
					}

					if (push_power_mod > 250)
					{
						//got pushed hard, get knockdown or knocked off a animals or speeders if riding one.
						if (BG_KnockDownable(&push_target[x]->client->ps) && dir_len <= 128.0f)
						{
							//can only do a knockdown if running
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							if (self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE
								|| self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								RepulseDamage(self, push_target[x], tr.endpos, damage_level);
							}
							else
							{
								if (pull)
								{
									//
								}
								else
								{
									PushDamage(self, push_target[x], tr.endpos, damage_level);
								}
							}
						}
						else if (push_target[x]->client->ps.m_iVehicleNum && dir_len <= 128.0f)
						{
							//a player on a vehicle
							gentity_t* vehEnt = &g_entities[push_target[x]->client->ps.m_iVehicleNum];

							if (vehEnt->inuse && vehEnt->client && vehEnt->m_pVehicle)
							{
								if (vehEnt->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
									vehEnt->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
								{
									//push the guy off
									vehEnt->m_pVehicle->m_pVehicleInfo->Eject(
										vehEnt->m_pVehicle, (bgEntity_t*)push_target[x], qfalse);
								}
							}
						}
					}
					//full body push effect
					push_target[x]->client->pushEffectTime = level.time + 600;

					// (2026-12-14) SP WP_ForceKnockdown: a push / pull from Desann or a Sith lord, or from Vader on
					// anyone but Luke, always knocks down - walking, blocking or a gunner's stance don't save from it
					const qboolean always_knockdown = WP_PushAlwaysKnocksDown(self, push_target[x]);

					if (!pull)
					{
						if (npc_reaction == NPC_THROW_DEFAULT && !always_knockdown
							&& (WalkCheck(push_target[x])
								|| push_target[x]->client->ps.fd.blockPoints >= BLOCKPOINTS_HALF && push_target[x]->client->
								pers.cmd.buttons & BUTTON_BLOCK
								|| push_target[x]->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_HEAVYER && !
								BG_IsUsingHeavyWeap(&push_target[x]->client->ps)
								&& InFront(push_target[x]->client->ps.origin, self->client->ps.origin,
									self->client->ps.viewangles, -0.7f)))
						{
							WP_ResistForcePush(push_target[x], self, qfalse);
							push_target[x]->client->ps.saberMove = push_target[x]->client->ps.saberBounceMove = LS_READY;
							//don't finish whatever saber anim you may have been in
							push_target[x]->client->ps.saberBlocked = BLOCKED_NONE;
						}
						else if (PM_SaberInBrokenParry(push_target[x]->client->ps.saberMove) && dir_len <= 64.0f)
						{
							//do a knockdown if fairly close
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
							push_power_mod = 200;

							if (self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE
								|| self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								RepulseDamage(self, push_target[x], tr.endpos, damage_level);
							}
							else
							{
								if (pull)
								{
									//
								}
								else
								{
									PushDamage(self, push_target[x], tr.endpos, damage_level);
								}
							}
						}
						else if (BG_KnockDownable(&push_target[x]->client->ps) && dir_len <= 128.0f && !WalkCheck(
							push_target[x]))
						{
							//can only do a knockdown if fairly close
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
							push_power_mod = 250;

							if (self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE
								|| self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								RepulseDamage(self, push_target[x], tr.endpos, damage_level);
							}
							else
							{
								if (pull)
								{
									//
								}
								else
								{
									PushDamage(self, push_target[x], tr.endpos, damage_level);
								}
							}
						}
						else if (!InFront(push_target[x]->r.currentOrigin, self->r.currentOrigin,
							self->client->ps.viewangles, 0.3f) && !WalkCheck(push_target[x]))
						{
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
							push_power_mod = 200;

							if (self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE
								|| self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								RepulseDamage(self, push_target[x], tr.endpos, damage_level);
							}
							else
							{
								if (pull)
								{
									//
								}
								else
								{
									PushDamage(self, push_target[x], tr.endpos, damage_level);
								}
							}
						}
						else
						{
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 200;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							if (self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE
								|| self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								RepulseDamage(self, push_target[x], tr.endpos, damage_level);
							}
							else
							{
								if (pull)
								{
									//
								}
								else
								{
									PushDamage(self, push_target[x], tr.endpos, damage_level);
								}
							}
						}
					}
					else if (pull)
					{
						if (npc_reaction == NPC_THROW_DEFAULT && !always_knockdown
							&& (WalkCheck(push_target[x])
								|| push_target[x]->client->ps.fd.blockPoints >= BLOCKPOINTS_HALF && push_target[x]->client->
								pers.cmd.buttons & BUTTON_BLOCK
								|| push_target[x]->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_HEAVYER && !
								BG_IsUsingHeavyWeap(&push_target[x]->client->ps)
								&& InFront(push_target[x]->client->ps.origin, self->client->ps.origin,
									self->client->ps.viewangles, -0.7f)))
						{
							WP_ResistForcePush(push_target[x], self, qfalse);
							push_target[x]->client->ps.saberMove = push_target[x]->client->ps.saberBounceMove = LS_READY;
							//don't finish whatever saber anim you may have been in
							push_target[x]->client->ps.saberBlocked = BLOCKED_NONE;
						}
						else if (PM_SaberInBrokenParry(push_target[x]->client->ps.saberMove) && dir_len <= 64.0f)
						{
							//do a knockdown if fairly close
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 200;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							if (self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE
								|| self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								RepulseDamage(self, push_target[x], tr.endpos, damage_level);
							}
							else
							{
								if (pull)
								{
									//
								}
								else
								{
									PushDamage(self, push_target[x], tr.endpos, damage_level);
								}
							}
						}
						else if (BG_KnockDownable(&push_target[x]->client->ps) && dir_len <= 128.0f && !WalkCheck(
							push_target[x]))
						{
							//can only do a knockdown if fairly close
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 250;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							if (self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE
								|| self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								RepulseDamage(self, push_target[x], tr.endpos, damage_level);
							}
							else
							{
								if (pull)
								{
									//
								}
								else
								{
									PushDamage(self, push_target[x], tr.endpos, damage_level);
								}
							}
						}
						else if (!InFront(push_target[x]->r.currentOrigin, self->r.currentOrigin,
							self->client->ps.viewangles, 0.3f) && !WalkCheck(push_target[x]))
						{
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 200;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							if (self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE
								|| self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								RepulseDamage(self, push_target[x], tr.endpos, damage_level);
							}
							else
							{
								if (pull)
								{
									//
								}
								else
								{
									PushDamage(self, push_target[x], tr.endpos, damage_level);
								}
							}
						}
						else
						{
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 200;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							if (self->client->ps.weapon == WP_MELEE || self->client->ps.weapon == WP_NONE && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE
								|| self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered && self->
								client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								RepulseDamage(self, push_target[x], tr.endpos, damage_level);
							}
							else
							{
								if (pull)
								{
									//
								}
								else
								{
									PushDamage(self, push_target[x], tr.endpos, damage_level);
								}
							}
						}
					}

					if (i_grip)
					{
						push_power_mod *= 4;
					}

					if (npc_reaction != NPC_THROW_DEFAULT
						&& (push_target[x]->message || push_target[x]->flags & FL_NO_KNOCKBACK))
					{
						//an NPC who has a key goes down where he stands (SP)
						continue;
					}

					push_target[x]->client->ps.velocity[0] = push_dir[0] * push_power_mod;
					push_target[x]->client->ps.velocity[1] = push_dir[1] * push_power_mod;

					if ((int)push_target[x]->client->ps.velocity[2] == 0)
					{
						//if not going anywhere vertically, boost them up a bit
						push_target[x]->client->ps.velocity[2] = push_dir[2] * push_power_mod + 200;

						if (push_target[x]->client->ps.velocity[2] < 128)
						{
							push_target[x]->client->ps.velocity[2] = 128;
						}
					}
					else
					{
						push_target[x]->client->ps.velocity[2] = push_dir[2] * push_power_mod;
					}
				}
			}
			else if (push_target[x]->classname && !Q_stricmp("playerlimb", push_target[x]->classname))
			{
				// DH 2026-11-30 (g_limbPhysics, MD9 PR #27): a cut-off body part is thrown away or drawn in. (The filter
				// above let only the classname "limb" through - single player's; a part here is a "playerlimb".)
				G_LimbForceMP(self, push_target[x], pull);
			}
			else if (push_target[x]->r.svFlags & SVF_GLASS_BRUSH)
			{
				// SP: break the glass - the pane looked right at, the harder the closer
				trace_t glassTrace;
				vec3_t glassFrom, glassFwd, glassEnd, glassDir;
				float glassDamage = 800;

				VectorCopy(self->client->ps.origin, glassFrom);
				glassFrom[2] += self->client->ps.viewheight;
				AngleVectors(self->client->ps.viewangles, glassFwd, NULL, NULL);
				VectorMA(glassFrom, radius, glassFwd, glassEnd);
				trap->Trace(&glassTrace, glassFrom, vec3_origin, vec3_origin, glassEnd, self->s.number, MASK_SHOT, qfalse, 0,
					0);
				if (glassTrace.entityNum != push_target[x]->s.number || glassTrace.fraction == 1.0f || glassTrace.allsolid
					|| glassTrace.startsolid)
				{
					//must be pointing right at it
					continue;
				}
				if (pull)
				{
					VectorSubtract(glassFrom, glassTrace.endpos, glassDir);
				}
				else
				{
					VectorSubtract(glassTrace.endpos, glassFrom, glassDir);
				}
				glassDamage -= VectorNormalize(glassDir);
				if (glassDamage < 200)
				{
					glassDamage = 200;
				}
				VectorScale(glassDir, glassDamage, glassDir);
				G_Damage(push_target[x], self, self, glassDir, glassTrace.endpos, (int)glassDamage, 0, MOD_UNKNOWN);
			}
			else if (push_target[x]->think == G_RunObject || G_ThingPushed(push_target[x], self))
			{
				// a physics object is tossed away / drawn in by its mass; with push 3, at the enemy in front
				gentity_t* object = push_target[x];
				const gentity_t* enemy = self->enemy && self->enemy->inuse && self->enemy->health > 0 ? self->enemy : NULL;
				vec3_t objectDir, objectKvel;
				vec3_t selfAngles = { 0 }, enemyAngles = { 0 };
				float objectKnockback = pull ? 0 : 200;
				float objectMass = object->physicsBounce ? object->physicsBounce : 200;
				qboolean atEnemy = qfalse;

				selfAngles[YAW] = self->client->ps.viewangles[YAW];
				if (enemy)
				{
					if (enemy->client)
					{
						enemyAngles[YAW] = enemy->client->ps.viewangles[YAW];
					}
					else
					{
						VectorCopy(enemy->r.currentAngles, enemyAngles);
					}
					atEnemy = self->client->ps.fd.forcePowerLevel[FP_PUSH] > FORCE_LEVEL_2
						&& InFront(object->r.currentOrigin, self->r.currentOrigin, selfAngles, 0.25f)
						&& InFront((float*)enemy->r.currentOrigin, self->r.currentOrigin, selfAngles, 0.75f)
						&& (self->NPC && Q_irand(0, RANK_CAPTAIN) < self->NPC->rank || self->s.number < MAX_CLIENTS)
						? qtrue : qfalse;
				}
				if (pull)
				{
					if (atEnemy && !InFront(object->r.currentOrigin, (float*)enemy->r.currentOrigin, enemyAngles, -0.25f))
					{
						//the object is behind him: pull it into him
						VectorSubtract(enemy->r.currentOrigin, object->r.currentOrigin, objectDir);
					}
					else
					{
						VectorSubtract(self->r.currentOrigin, object->r.currentOrigin, objectDir);
					}
					objectKnockback += VectorNormalize(objectDir);
					if (objectKnockback > 200)
					{
						objectKnockback = 200;
					}
				}
				else
				{
					if (atEnemy && InFront(object->r.currentOrigin, (float*)enemy->r.currentOrigin, enemyAngles, 0.25f))
					{
						//the object is in front of him: push it at him
						VectorSubtract(enemy->r.currentOrigin, object->r.currentOrigin, objectDir);
					}
					else
					{
						VectorSubtract(object->r.currentOrigin, self->r.currentOrigin, objectDir);
					}
					objectKnockback -= VectorNormalize(objectDir);
					if (objectKnockback < 100)
					{
						objectKnockback = 100;
					}
				}
				VectorCopy(object->r.currentOrigin, object->s.pos.trBase);
				object->s.pos.trTime = level.time; // move a bit on the very first frame
				if (object->s.pos.trType != TR_INTERPOLATE)
				{
					object->s.pos.trType = TR_GRAVITY;
				}
				if (objectMass < 50)
				{
					objectMass = 50;
				}
				if (g_gravity.value > 0)
				{
					VectorScale(objectDir, g_knockback.value * objectKnockback / objectMass * 0.8f, objectKvel);
					objectKvel[2] = objectDir[2] * g_knockback.value * objectKnockback / objectMass * 1.5f;
				}
				else
				{
					VectorScale(objectDir, g_knockback.value * objectKnockback / objectMass, objectKvel);
				}
				VectorAdd(object->s.pos.trDelta, objectKvel, object->s.pos.trDelta);
				if (g_gravity.value > 0 && object->s.pos.trDelta[2] < objectKnockback)
				{
					object->s.pos.trDelta[2] = objectKnockback;
				}
				object->forcePushTime = level.time + 600; // let the push effect last for 600 ms
				object->forcePuller = self->s.number;
				AddSightEvent(self, object->r.currentOrigin, 128, AEL_SUSPICIOUS, 0);
			}
			else if (push_target[x]->s.eType == ET_MISSILE &&
				push_target[x]->s.pos.trType != TR_STATIONARY && (push_target[x]->s.pos.trType != TR_INTERPOLATE ||
					push_target[x]->s.weapon != WP_THERMAL))
				//rolling and stationary thermal detonators are dealt with below
			{
				if (pull)
				{
					//deflect rather than reflect?
				}
				else
				{
					if (self->r.svFlags & SVF_BOT)
					{
						g_reflect_missile_bot(self, push_target[x], forward);
					}
					else
					{
						g_reflect_missile_auto(self, push_target[x], forward);
					}
				}
			}
			else if (g_pushitems.integer && CheckPushItem(push_target[x]))
			{
				if (push_target[x]->item->giType == IT_TEAM)
				{
					push_target[x]->nextthink = level.time + CTF_FLAG_RETURN_TIME;
					push_target[x]->think = ResetItem; //incase it falls off a cliff
				}
				else
				{
					push_target[x]->nextthink = level.time + 30000;
					push_target[x]->think = ResetItem; //incase it falls off a cliff
				}

				if (pull)
				{
					//pull the item
					push_target[x]->s.pos.trType = TR_GRAVITY;
					push_target[x]->s.apos.trType = TR_GRAVITY;
					VectorScale(forward, -650.0f, push_target[x]->s.pos.trDelta);
					VectorScale(forward, -650.0f, push_target[x]->s.apos.trDelta);
					push_target[x]->s.pos.trTime = level.time; // move a bit on the very first frame
					push_target[x]->s.apos.trTime = level.time; // move a bit on the very first frame
					VectorCopy(push_target[x]->r.currentOrigin, push_target[x]->s.pos.trBase);
					VectorCopy(push_target[x]->r.currentOrigin, push_target[x]->s.apos.trBase);
					push_target[x]->s.eFlags = FL_BOUNCE_HALF;
				}
				else
				{
					push_target[x]->s.pos.trType = TR_GRAVITY;
					push_target[x]->s.apos.trType = TR_GRAVITY;
					VectorScale(forward, 650.0f, push_target[x]->s.pos.trDelta);
					VectorScale(forward, 650.0f, push_target[x]->s.apos.trDelta);
					push_target[x]->s.pos.trTime = level.time; // move a bit on the very first frame
					push_target[x]->s.apos.trTime = level.time; // move a bit on the very first frame
					VectorCopy(push_target[x]->r.currentOrigin, push_target[x]->s.pos.trBase);
					VectorCopy(push_target[x]->r.currentOrigin, push_target[x]->s.apos.trBase);
					push_target[x]->s.eFlags = FL_BOUNCE_HALF;
				}
			}
			else if (!Q_stricmp("func_static", push_target[x]->classname))
			{
				//force-usable func_static
				if (!ForceThrow_StaticIsForMe(push_target[x], self))
				{
					// not for me
				}
				else if (!pull && push_target[x]->spawnflags & 1/*F_PUSH*/)
				{
					GEntity_UseFunc(push_target[x], self, self);
				}
				else if (pull && push_target[x]->spawnflags & 2/*F_PULL*/)
				{
					GEntity_UseFunc(push_target[x], self, self);
				}
			}
			else if (!Q_stricmp("func_door", push_target[x]->classname) && push_target[x]->spawnflags & 2)
			{
				vec3_t end = { 0 };
				//push/pull the door
				vec3_t pos1 = { 0 }, pos2 = { 0 };
				vec3_t trFrom = { 0 };

				VectorCopy(self->client->ps.origin, trFrom);
				trFrom[2] += self->client->ps.viewheight;

				AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
				VectorNormalize(forward);
				VectorMA(trFrom, radius, forward, end);
				trap->Trace(&tr, trFrom, vec3_origin, vec3_origin, end, self->s.number, MASK_SHOT, qfalse, 0, 0);
				if (tr.entityNum != push_target[x]->s.number || tr.fraction == 1.0 || tr.allsolid || tr.startsolid)
				{
					//must be pointing right at it
					continue;
				}

				if (VectorCompare(vec3_origin, push_target[x]->s.origin))
				{
					//does not have an origin brush, so pos1 & pos2 are relative to world origin, need to calc center
					VectorSubtract(push_target[x]->r.absmax, push_target[x]->r.absmin, size);
					VectorMA(push_target[x]->r.absmin, 0.5, size, center);
					if (push_target[x]->spawnflags & 1 && push_target[x]->moverState == MOVER_POS1)
					{
						//if at pos1 and started open, make sure we get the center where it *started* because we're going to add back in the relative values pos1 and pos2
						VectorSubtract(center, push_target[x]->pos1, center);
					}
					else if (!(push_target[x]->spawnflags & 1) && push_target[x]->moverState == MOVER_POS2)
					{
						//if at pos2, make sure we get the center where it *started* because we're going to add back in the relative values pos1 and pos2
						VectorSubtract(center, push_target[x]->pos2, center);
					}
					VectorAdd(center, push_target[x]->pos1, pos1);
					VectorAdd(center, push_target[x]->pos2, pos2);
				}
				else
				{
					//actually has an origin, pos1 and pos2 are absolute
					VectorCopy(push_target[x]->r.currentOrigin, center);
					VectorCopy(push_target[x]->pos1, pos1);
					VectorCopy(push_target[x]->pos2, pos2);
				}

				if (Distance(pos1, trFrom) < Distance(pos2, trFrom))
				{
					//pos1 is closer
					if (push_target[x]->moverState == MOVER_POS1)
					{
						//at the closest pos
						if (pull)
						{
							//trying to pull, but already at closest point, so screw it
							continue;
						}
					}
					else if (push_target[x]->moverState == MOVER_POS2)
					{
						//at farthest pos
						if (!pull)
						{
							//trying to push, but already at farthest point, so screw it
							continue;
						}
					}
				}
				else
				{
					//pos2 is closer
					if (push_target[x]->moverState == MOVER_POS1)
					{
						//at the farthest pos
						if (!pull)
						{
							//trying to push, but already at farthest point, so screw it
							continue;
						}
					}
					else if (push_target[x]->moverState == MOVER_POS2)
					{
						//at closest pos
						if (pull)
						{
							//trying to pull, but already at closest point, so screw it
							continue;
						}
					}
				}
				GEntity_UseFunc(push_target[x], self, self);
			}
			else if (Q_stricmp("func_button", push_target[x]->classname) == 0)
			{
				//pretend you pushed it
				Touch_Button(push_target[x], self, NULL);
			}
		}
	}

	//attempt to break any leftover grips
	//if we're still in a current grip that wasn't broken by the push, it will still remain
	self->client->dangerTime = level.time;
	self->client->ps.eFlags &= ~EF_INVULNERABLE;
	self->client->invulnerableTimer = 0;

	if (self->client->ps.fd.forceGripBeingGripped > level.time)
	{
		self->client->ps.fd.forceGripBeingGripped = 0;
	}
}

// ==================================================================================================================
// The SJE SP force powers ported to MP (2026-10-12): FP_STASIS, FP_DESTRUCTION, FP_GRASP, FP_REPULSE,
// FP_LIGHTNING_STRIKE, FP_FEAR, FP_DEADLYSIGHT, FP_BLAST, FP_INSANITY, FP_BLINDING.
// Same costs, sides, ranges, projectiles, sounds and effects as SP (code/game/wp_saber.cpp); stun and freeze times on
// players are shorter than SP's NPC times so they stay fair in MP. Used through the force select + use force key:
// the instant powers once per press, Grasp and Repulse while the key is held (Repulse charges and pushes on release),
// Deadly Sight runs for a time.
// ==================================================================================================================

extern void G_ClearEnemy(gentity_t* self);
extern void G_GetBoltPosition(gentity_t* self, int boltIndex, vec3_t pos, int modelIndex);
extern void G_StasisMissile(gentity_t* ent, gentity_t* missile, vec3_t forward);

#define SJE_FP_STUN_BOTH_FLAGS	(SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART)

static const int sjeStasisTime[NUM_FORCE_POWER_LEVELS] = { 0, 2000, 3000, 4000 };		// SP 5/10/15 s (NPCs)
static const int sjeStasisJediTime[NUM_FORCE_POWER_LEVELS] = { 0, 1000, 1500, 2000 };	// SP 2/3/5 s
static const int sjeStasisRadius[NUM_FORCE_POWER_LEVELS] = { 0, 512, 1024, 2048 };
static const int sjeStrikeRadius[NUM_FORCE_POWER_LEVELS] = { 0, 128, 256, 512 };
static const int sjeStrikeDamage[NUM_FORCE_POWER_LEVELS] = { 0, 10, 20, 30 };
static const int sjeRepulseRadius[NUM_FORCE_POWER_LEVELS] = { 0, 384, 448, 512 };
static const int sjeMindTime[NUM_FORCE_POWER_LEVELS] = { 0, 5000, 10000, 15000 };		// SP insanityTime (NPCs)
static const int sjePlayerStunTime[NUM_FORCE_POWER_LEVELS] = { 0, 1000, 1500, 2000 };	// fear / insanity / blinding on players
static vec3_t sjeFxUp = { 0, 0, 1 };

// the caster's level of a power, 0 .. FORCE_LEVEL_3 (the tables here are indexed by it)
static int SJE_Level(const gentity_t* self, const forcePowers_t fp)
{
	return Com_Clampi(0, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[fp]);
}

static qboolean SJE_PowerReady(gentity_t* self, const forcePowers_t fp)
{
	if (!self->client || self->health <= 0)
	{
		return qfalse;
	}
	if (self->client->ps.fd.forcePowerDebounce[fp] > level.time
		|| self->client->ps.saberLockTime > level.time
		|| self->client->ps.userInt3 & 1 << FLAG_FROZEN
		|| self->client->ps.m_iVehicleNum)
	{
		return qfalse;
	}
	return WP_ForcePowerUsable(self, fp);
}

static void SJE_EyePoint(const gentity_t* self, vec3_t eye, vec3_t fwd)
{
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
}

// play an effect at org pointing along dir (G_PlayEffectID takes angles: the cgame AngleVectors them)
static void SJE_EffectDir(const char* fx, vec3_t org, const vec3_t dir)
{
	vec3_t ang = { 0 };

	vectoangles(dir, ang);
	G_PlayEffectID(G_EffectIndex(fx), org, ang);
}

// the caster's left hand (the force hand) on the server's skeleton, else his eye
static void SJE_HandPoint(gentity_t* self, vec3_t out)
{
	vec3_t fwd = { 0 };

	SJE_EyePoint(self, out, fwd);
	if (self->ghoul2)
	{
		const int bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_hand");
		if (bolt >= 0)
		{
			G_GetBoltPosition(self, bolt, out, 0);
		}
	}
}

// the caster's cast anim (whole body when standing still, else the torso), sound and hand effect
static void SJE_CastAnim(gentity_t* self, const int anim, const char* sound, const char* handFx)
{
	const qboolean still = self->client->ps.groundEntityNum != ENTITYNUM_NONE
		&& !(self->client->ps.pm_flags & PMF_DUCKED)
		&& VectorLengthSquared(self->client->ps.velocity) < 100.0f;

	G_SetAnim(self, NULL, still ? SETANIM_BOTH : SETANIM_TORSO, anim, SJE_FP_STUN_BOTH_FLAGS, 0);
	if (self->client->ps.weaponTime < 600)
	{
		self->client->ps.weaponTime = 600;
	}
	if (sound)
	{
		G_Sound(self, CHAN_BODY, G_SoundIndex(sound));
	}
	if (handFx)
	{
		G_PlayBoltedEffect(G_EffectIndex(handFx), self, "*l_hand");
	}
}

// classes the mind powers (fear / insanity / blinding) and grasp don't work on: droids, walkers, big beasts
static qboolean SJE_MindImmune(const gentity_t* ent)
{
	if (!ent->client)
	{
		return qtrue;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_GALAKMECH:
	case CLASS_ATST:
	case CLASS_PROBE:
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
	case CLASS_PROTOCOL:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
	case CLASS_DROIDEKA:
	case CLASS_SBD:
	case CLASS_HAZARD_TROOPER:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_SAND_CREATURE:
	case CLASS_VEHICLE:
		return qtrue;
	default:
		return qfalse;
	}
}

// a living client the caster may use an offensive power on
static qboolean SJE_ValidEnemy(const gentity_t* self, const gentity_t* ent, const forcePowers_t fp)
{
	if (!ent || ent == self || !ent->inuse || !ent->client || ent->health <= 0
		|| ent->client->ps.eFlags & EF_DEAD || ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return qfalse;
	}
	if (ent->s.eType != ET_NPC && OnSameTeam(self, ent) && !g_friendlyFire.integer)
	{
		return qfalse;
	}
	if (ent->s.eType == ET_NPC && ent->client->NPC_class == CLASS_VEHICLE)
	{
		return qfalse;
	}
	return ForcePowerUsableOn(self, ent, fp) ? qtrue : qfalse;
}

// Force Absorb soaks up a power: no effect, the target gets force back (as MP absorb does for grip / lightning)
static qboolean SJE_Absorbed(gentity_t* target, const forcePowers_t fp, const int casterLevel)
{
	if (!target->client || !(target->client->ps.fd.forcePowersActive & 1 << FP_ABSORB)
		|| target->client->ps.fd.forcePowerLevel[FP_ABSORB] < casterLevel)
	{
		return qfalse;
	}
	target->client->ps.fd.forcePower += forcePowerNeeded[casterLevel][fp] / 2;
	if (target->client->ps.fd.forcePower > target->client->ps.fd.forcePowerMax)
	{
		target->client->ps.fd.forcePower = target->client->ps.fd.forcePowerMax;
	}
	G_Sound(target, CHAN_AUTO, G_SoundIndex("sound/weapons/force/absorbhit.mp3"));
	return qtrue;
}

static qboolean SJE_ClearShot(const gentity_t* self, const gentity_t* ent);

// the first living entity on the line of sight (players, NPCs) within range: dead bodies are looked through. Nobody
// on the line: the living client nearest to it (within about 20 degrees, in clear view), so a slightly missed aim
// still finds the target
static gentity_t* SJE_SightTarget(gentity_t* self, const float range)
{
	trace_t tr = { 0 };
	vec3_t eye = { 0 }, start = { 0 }, fwd = { 0 }, end = { 0 };
	int skip = self->s.number;

	SJE_EyePoint(self, eye, fwd);
	VectorCopy(eye, start);
	VectorMA(eye, range, fwd, end);
	for (int tries = 0; tries < 4; tries++)
	{
		trap->Trace(&tr, start, NULL, NULL, end, skip, MASK_SHOT, qfalse, 0, 0);
		if (tr.entityNum >= ENTITYNUM_WORLD) // (startsolid: the eye is inside the target at point-blank range - still him)
		{
			break;
		}
		gentity_t* hit = &g_entities[tr.entityNum];
		if (!hit->client || hit->health > 0)
		{
			return hit;
		}
		// a corpse: go on behind it
		VectorCopy(tr.endpos, start);
		skip = hit->s.number;
	}

	gentity_t* best = NULL;
	float bestDot = 0.94f;
	for (int i = 0; i < level.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		vec3_t dir = { 0 };

		if (ent == self || !ent->inuse || !ent->client || ent->health <= 0
			|| ent->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}
		VectorSubtract(ent->client->ps.origin, eye, dir);
		if (VectorNormalize(dir) > range)
		{
			continue;
		}
		const float dot = DotProduct(dir, fwd);
		if (dot > bestDot && SJE_ClearShot(self, ent))
		{
			bestDot = dot;
			best = ent;
		}
	}
	return best;
}

// clear line from the caster's eye to the entity's centre (dead bodies don't block it)
static qboolean SJE_ClearShot(const gentity_t* self, const gentity_t* ent)
{
	trace_t tr = { 0 };
	vec3_t eye = { 0 }, fwd = { 0 }, center = { 0 };

	SJE_EyePoint(self, eye, fwd);
	if (eye[0] >= ent->r.absmin[0] && eye[0] <= ent->r.absmax[0] && eye[1] >= ent->r.absmin[1] && eye[1] <= ent->r.absmax[1]
		&& eye[2] >= ent->r.absmin[2] && eye[2] <= ent->r.absmax[2])
	{
		return qtrue; // point-blank: the eye is inside him
	}
	VectorAdd(ent->r.absmin, ent->r.absmax, center);
	VectorScale(center, 0.5f, center);
	trap->Trace(&tr, eye, NULL, NULL, center, self->s.number, MASK_SHOT & ~CONTENTS_CORPSE, qfalse, 0, 0);
	return tr.fraction == 1.0f || tr.entityNum == ent->s.number ? qtrue : qfalse;
}

// freeze a client (the MP freeze of mind trick 3 / the cryoban grenade: no move, look or weapon; g_active.c lifts it)
static void SJE_Freeze(gentity_t* ent, const int duration)
{
	gclient_t* cl = ent->client;

	if (cl->ps.userInt3 & 1 << FLAG_FROZEN && cl->frozenTime > level.time + duration)
	{
		return; // already frozen longer
	}
	cl->frozenTime = level.time + duration;
	cl->ps.userInt3 |= 1 << FLAG_FROZEN;
	cl->ps.userInt1 |= LOCK_UP | LOCK_DOWN | LOCK_RIGHT | LOCK_LEFT;
	cl->viewLockTime = level.time + duration;
	VectorClear(cl->ps.velocity);
	cl->ps.legsTimer = cl->ps.torsoTimer = duration;
	cl->ps.weaponTime = duration;
	Jetpack_Off(ent);
}

// a short "can't act" stun on a player (fear / insanity / blinding): weapon and force locked, a stagger anim
static void SJE_PlayerStun(gentity_t* ent, const int duration, const int anim)
{
	gclient_t* cl = ent->client;

	G_SetAnim(ent, NULL, SETANIM_TORSO, anim, SJE_FP_STUN_BOTH_FLAGS, 0);
	cl->ps.torsoTimer = duration;
	if (cl->ps.weaponTime < duration)
	{
		cl->ps.weaponTime = duration;
	}
	cl->ps.fd.forcePowerDebounce[FP_PUSH] = level.time + duration; // no instant counter-push
	cl->ps.fd.forcePowerDebounce[FP_PULL] = level.time + duration;
}

// ------------------------------------------------------------------------------------------------------------------
// FP_STASIS: freeze people in front (L3: everyone in a wide cone, L1/L2: the one under the crosshair)
// ------------------------------------------------------------------------------------------------------------------
static void SJE_StasisOne(gentity_t* self, gentity_t* ent, const int lvl)
{
	if (!SJE_ValidEnemy(self, ent, FP_STASIS) || SJE_Absorbed(ent, FP_STASIS, lvl))
	{
		return;
	}
	const qboolean saberUser = ent->client->ps.weapon == WP_SABER && !ent->client->ps.saberHolstered;
	if (saberUser && ent->client->ps.fd.forcePower > 75)
	{
		// a strong Jedi shrugs it off (SP: saber users with more than 75 force)
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/weapons/force/absorbhit.mp3"));
		return;
	}
	SJE_Freeze(ent, saberUser ? sjeStasisJediTime[lvl] : sjeStasisTime[lvl]);
	SJE_EffectDir("force/pushblur", ent->client->ps.origin, sjeFxUp);
	if (ent->s.eType == ET_NPC)
	{
		G_AddVoiceEvent(ent, Q_irand(EV_PUSHED1, EV_PUSHED3), 2000);
	}
}

void ForceStasis(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_STASIS))
	{
		return;
	}
	const int lvl = SJE_Level(self, FP_STASIS);
	const float radius = sjeStasisRadius[lvl];

	WP_ForcePowerStart(self, FP_STASIS, 0);
	self->client->ps.fd.forcePowerDebounce[FP_STASIS] = level.time + 1500;
	SJE_CastAnim(self, self->client->ps.weapon == WP_SABER || self->client->ps.weapon == WP_MELEE ? BOTH_2HANDPUSH
		: BOTH_FORCEPUSH, "sound/weapons/force/ForceStasis.mp3", "force/pushblur");

	if (lvl >= FORCE_LEVEL_3)
	{
		static int list[MAX_GENTITIES]; // static: 16 KB (C6262)
		vec3_t mins = { 0 }, maxs = { 0 }, eye = { 0 }, fwd = { 0 };

		SJE_EyePoint(self, eye, fwd);
		for (int i = 0; i < 3; i++)
		{
			mins[i] = self->client->ps.origin[i] - radius;
			maxs[i] = self->client->ps.origin[i] + radius;
		}
		const int num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
		for (int e = 0; e < num; e++)
		{
			gentity_t* ent = &g_entities[list[e]];
			vec3_t dir = { 0 };

			if (ent->inuse && ent->s.eType == ET_MISSILE && ent->s.pos.trType != TR_STATIONARY && ent->r.ownerNum != self->s.number)
			{
				// a missile in the cone flying at him: held in the air (as SP; g_missile.c keeps its flight for later)
				vec3_t toMe = { 0 };
				VectorSubtract(ent->r.currentOrigin, eye, dir);
				VectorSubtract(self->client->ps.origin, ent->r.currentOrigin, toMe);
				if (VectorNormalize(dir) <= radius && DotProduct(dir, fwd) >= 0.5f
					&& DotProduct(ent->s.pos.trDelta, toMe) >= 0.0f && SJE_ClearShot(self, ent))
				{
					G_StasisMissile(self, ent, fwd);
				}
				continue;
			}
			if (!ent->client || ent == self)
			{
				continue;
			}
			VectorSubtract(ent->client->ps.origin, eye, dir);
			if (VectorNormalize(dir) > radius || DotProduct(dir, fwd) < 0.5f || !SJE_ClearShot(self, ent))
			{
				continue;
			}
			SJE_StasisOne(self, ent, lvl);
		}
		return;
	}
	gentity_t* target = SJE_SightTarget(self, radius);
	if (target)
	{
		SJE_StasisOne(self, target, lvl);
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_PROJECTION (light side, 2026-11-09): MD 9 SP's Force Projection in MP. The caster takes the absorb pose and a copy
// of him (NPC projection_close / _near / _far, ext_data/mpnpcs/projection.npc, levels 1 / 2 / 3: 50 / 75 / 100 health)
// appears 96 / 192 / 256 units in front of him (else 48 to a side or behind), with his model, skin, tint and sabers
// (NPC_stats.c takes them from g_projectionCaster). It fights anyone but its caster (and his team mates in team games:
// G_ValidEnemy) and fades: 1 health every 250 ms, disintegrated at 1 (about 12 / 19 / 25 s), or at once when the
// caster leaves or casts a new one. While the power lasts the caster can't be hurt, knocked down, targeted or hit by
// force powers: 5 / 7.5 / 10 s (half of SP's 10 / 15 / 20 s, as Dark Stasis' MP times). Players and bots only.
// ------------------------------------------------------------------------------------------------------------------
extern gentity_t* NPC_Spawn_Do(gentity_t* ent);
extern qboolean WP_SaberParseParms(const char* saber_name, saberInfo_t* saber);

gentity_t* g_projectionCaster = NULL; // NPC_stats.c: the copy being spawned takes this player's look

static const char* const sjeProjectionNpc[NUM_FORCE_POWER_LEVELS] =
{
	"projection_close", "projection_close", "projection_near", "projection_far"
};
static const float sjeProjectionDist[NUM_FORCE_POWER_LEVELS] = { 96, 96, 192, 256 };

qboolean G_IsForceProjection(const gentity_t* ent)
{
	return ent && ent->client && ent->NPC && ent->NPC_type && !Q_stricmpn(ent->NPC_type, "projection_", 11)
		? qtrue : qfalse;
}

// (2026-12-20) Whose side a copy is on. In a mission (GT_SINGLE_PLAYER) it is on the players' side, as SP's copy is on
// the player's team (code/game NPC_utils.c G_ValidEnemy): it fights the map's enemies and rampaging creatures and
// leaves the other players, their allies (Jan, Chewbacca ...) and the neutrals alone. As a team of its own it went
// for the allies too, and it stood over every kill with its saber off (the Jedi AI's gloat, not for the players'
// team). Everywhere else it is a team of its own that fights anyone but its caster and (team games) his team mates.
static void SJE_ProjectionSide(gentity_t* copy)
{
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		copy->client->playerTeam = copy->s.teamowner = G_MissionSideTeam();
		copy->client->enemyTeam = G_MissionSideEnemy();
	}
	else
	{
		copy->client->playerTeam = copy->s.teamowner = NPCTEAM_SOLO;
		copy->client->enemyTeam = NPCTEAM_FREE;
	}
}

// the copy is gone: killed and disintegrated (as the charged disruptor shot), no corpse left standing
static void SJE_ProjectionVanish(gentity_t* copy)
{
	if (copy->health > 0)
	{
		G_Damage(copy, NULL, NULL, NULL, copy->r.currentOrigin, 100000, DAMAGE_NO_PROTECTION | DAMAGE_NO_KNOCKBACK,
			MOD_UNKNOWN);
	}
	if (copy->inuse && copy->client && copy->health <= 0)
	{
		copy->client->ps.eFlags |= EF_DISINTEGRATION;
		VectorCopy(copy->r.currentOrigin, copy->client->ps.lastHitLoc);
		VectorClear(copy->client->ps.velocity);
		copy->r.contents = 0;
	}
}

// every frame for a copy (WP_ForcePowersUpdate); qtrue when it went
static qboolean SJE_ProjectionThink(gentity_t* copy)
{
	gentity_t* caster = copy->parent;

	if (copy->health <= 0)
	{
		return qfalse;
	}
	if (!caster || !caster->inuse || !caster->client || caster->client->pers.connected != CON_CONNECTED
		|| caster->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		SJE_ProjectionVanish(copy); // its caster left
		return qtrue;
	}

	if (!(caster->client->ps.fd.forcePowersActive & 1 << FP_PROJECTION))
	{
		SJE_ProjectionVanish(copy); // the power's time is up: it disintegrates (DH)
		return qtrue;
	}

	// stays his (NPC_Begin and the NPC file don't know about him)
	copy->s.NPC_class = CLASS_PROJECTION; // the cgame draws its caster's blade colours (SJE_SpawnProjection)
	copy->s.otherentityNum2 = caster->s.number;
	copy->client->leader = caster;
	SJE_ProjectionSide(copy);

	// (2026-12-22, Jace: "the projected copy of the player is not attacking") it fights on its own. On the players' side in
	// a mission NPC_Begin made it an ally who follows his leader: he leaves the enemies to the player and only joins in
	// after up to 5 s (NPC_senses.c, G_CheckSaberAllyAttackDelay) - half its life or all of it
	if (copy->NPC->behaviorState == BS_FOLLOW_LEADER || copy->NPC->defaultBehavior == BS_FOLLOW_LEADER
		|| copy->NPC->behaviorState == BS_STAND_GUARD) // (g_noAutoFollow 1)
	{
		copy->NPC->defaultBehavior = copy->NPC->behaviorState = BS_DEFAULT;
		copy->NPC->tempBehavior = BS_DEFAULT;
		if (copy->NPC->goalEntity == caster)
		{
			copy->NPC->goalEntity = NULL; // it was on its way back to him
		}
	}
	copy->NPC->scriptFlags |= SCF_CHASE_ENEMIES | SCF_LOOK_FOR_ENEMIES;
	if (copy->enemy && copy->enemy->client && copy->enemy->s.eFlags & EF_NODRAW)
	{
		G_ClearEnemy(copy); // (a script keeps him hidden until his scene)
	}

	// never goes for its caster or (team games) his team mates, whatever made it angry (a hit, a sound)
	// (2026-12-20) nor, in a mission, for anyone on the players' side (a stray shot of an ally made him its enemy)
	if (copy->enemy && copy->enemy->client && (copy->enemy == caster
		|| level.gametype >= GT_TEAM && copy->enemy->s.number < MAX_CLIENTS && OnSameTeam(caster, copy->enemy)
		|| level.gametype == GT_SINGLE_PLAYER && (copy->enemy->s.number < MAX_CLIENTS
			|| (int)copy->enemy->client->playerTeam == G_MissionSideTeam())))
	{
		G_ClearEnemy(copy);
	}

	if (!TIMER_Done(copy, "projectionFade"))
	{
		return qfalse;
	}
	TIMER_Set(copy, "projectionFade", 250);

	if (copy->health > 1)
	{
		copy->health--;
		copy->client->ps.stats[STAT_HEALTH] = copy->health;
		return qfalse;
	}
	SJE_ProjectionVanish(copy);
	return qtrue;
}

static qboolean SJE_ProjectionSpot(const gentity_t* self, const vec3_t fwd, const vec3_t right, const float dist,
	vec3_t spot)
{
	const vec3_t mins = { -15, -15, DEFAULT_MINS_2 };
	const vec3_t maxs = { 15, 15, DEFAULT_MAXS_2 };
	vec3_t start = { 0 }, eye = { 0 }, ends[5] = { 0 };
	trace_t tr = { 0 };

	VectorCopy(self->client->ps.origin, start);
	start[2] += 8; // off the floor a bit
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;

	VectorMA(start, dist, fwd, ends[0]); // in front, a little to the left
	VectorMA(ends[0], -8, right, ends[0]);
	VectorMA(start, dist * 0.5f, fwd, ends[1]); // half as far in front
	VectorMA(start, 48, right, ends[2]); // right
	VectorMA(start, -48, right, ends[3]); // left
	VectorMA(start, -48, fwd, ends[4]); // behind

	for (int i = 0; i < 5; i++)
	{
		vec3_t down = { 0 }, mid = { 0 };

		// a clear way there for a body
		trap->Trace(&tr, start, mins, maxs, ends[i], self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
		{
			continue;
		}

		// down onto the floor with the same box (no copy over a drop)
		VectorCopy(tr.endpos, spot);
		VectorCopy(spot, down);
		down[2] -= 128;
		trap->Trace(&tr, spot, mins, maxs, down, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
		{
			continue;
		}
		VectorCopy(tr.endpos, spot);

		// the body fits there (NPC clip too), and the caster can see the spot
		trap->Trace(&tr, spot, mins, maxs, spot, self->s.number, MASK_NPCSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid)
		{
			continue;
		}
		VectorCopy(spot, mid);
		mid[2] += 24;
		trap->Trace(&tr, eye, NULL, NULL, mid, self->s.number, MASK_SOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.fraction < 1.0f)
		{
			continue;
		}
		return qtrue;
	}
	return qfalse;
}

static void SJE_SpawnProjection(gentity_t* self)
{
	const int lvl = Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[FP_PROJECTION]);
	vec3_t angles = { 0, 0, 0 }, fwd = { 0 }, right = { 0 }, spot = { 0 };

	angles[YAW] = self->client->ps.viewangles[YAW];
	AngleVectors(angles, fwd, right, NULL);

	if (!SJE_ProjectionSpot(self, fwd, right, sjeProjectionDist[lvl], spot))
	{
		return; // no room
	}

	// one copy at a time
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* old = &g_entities[i];

		if (old->inuse && old->parent == self && old->health > 0 && G_IsForceProjection(old))
		{
			SJE_ProjectionVanish(old);
		}
	}

	gentity_t* spawner = G_Spawn();
	if (!spawner)
	{
		return;
	}
	G_SetOrigin(spawner, spot);
	VectorCopy(spot, spawner->s.origin);
	spawner->s.angles[YAW] = angles[YAW];
	spawner->NPC_type = G_NewString(sjeProjectionNpc[lvl]);
	spawner->count = 1; // NPC_Spawn_Do frees the spawner
	spawner->delay = 0;
	trap->LinkEntity((sharedEntity_t*)spawner);

	g_projectionCaster = self;
	gentity_t* copy = NPC_Spawn_Do(spawner);
	g_projectionCaster = NULL;

	if (!copy || !copy->client)
	{
		return;
	}

	copy->parent = self;
	copy->client->leader = self;
	SJE_ProjectionSide(copy);

	// his sabers and saber skill
	for (int s = 0; s < MAX_SABERS; s++)
	{
		if (self->client->saber[s].name[0])
		{
			WP_SaberParseParms(self->client->saber[s].name, &copy->client->saber[s]);
			if (s == 0)
			{
				copy->s.npcSaber1 = G_model_index(va("@%s", self->client->saber[s].name));
			}
			else
			{
				copy->s.npcSaber2 = G_model_index(va("@%s", self->client->saber[s].name));
			}
		}
	}
	copy->client->ps.fd.forcePowersKnown |= self->client->ps.fd.forcePowersKnown & (1 << FP_SABER_OFFENSE | 1 << FP_SABER_DEFENSE);
	copy->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] = self->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE];
	copy->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE];
	copy->client->saberStylesKnown |= self->client->saberStylesKnown;

	// for the cgame: a copy (s.NPC_class CLASS_PROJECTION; the server's client->NPC_class stays CLASS_JEDI for the AI)
	// of client s.otherentityNum2, whose blade colours it draws (SJE_ProjectionThink keeps them set)
	copy->s.NPC_class = CLASS_PROJECTION;
	copy->s.otherentityNum2 = self->s.number;

	TIMER_Set(copy, "projectionFade", 250);
}

void ForceProjection(gentity_t* self)
{
	if (!self->client || self->NPC)
	{
		return;
	}
	if (self->client->ps.fd.forcePowersActive & 1 << FP_PROJECTION)
	{
		// pressed again: ends it once it has run 1 s (its copy then disintegrates, SJE_ProjectionThink)
		const int total = 2500 + 2500 * Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[FP_PROJECTION]);
		if (self->client->ps.fd.forcePowerDuration[FP_PROJECTION] - level.time < total - 1000)
		{
			WP_ForcePowerStop(self, FP_PROJECTION);
		}
		return;
	}
	if (!SJE_PowerReady(self, FP_PROJECTION) || self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return;
	}

	if (self->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
	{
		WP_ForcePowerStop(self, FP_RAGE);
	}

	WP_ForcePowerStart(self, FP_PROJECTION, 0);
	// nobody sees him while it lasts (DH): his entity only goes to his own client, bots skip him
	// (pass_standard_enemy_checks), NPCs can't target him (FL_NOTARGET); WP_ForcePowerStop undoes it
	self->r.svFlags |= SVF_SINGLECLIENT;
	self->r.singleClient = self->s.number;
	SJE_CastAnim(self, BOTH_FORCE_ABSORB, "sound/weapons/force/absorbhit.mp3", NULL);
	self->flags |= FL_NOTARGET; // WP_ForcePowerStop takes it off

	SJE_SpawnProjection(self);

	// the NPCs that were after him lose him (G_ValidEnemy drops a FL_NOTARGET enemy too, this is at once)
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* npc = &g_entities[i];

		if (npc->inuse && npc->NPC && npc->client && npc->enemy == self)
		{
			G_ClearEnemy(npc);
		}
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_DARK_STASIS (dark side, 2026-10-27): the repulse throw without the lift, and the rage sounds. Every enemy (players,
// bots, NPCs - saber users too) and every flying missile in an arc around the caster is held in stasis, drawn red
// (FLAG_DARKSTASIS); the caster's screen is tinted red while it lasts (cgame). Level 1 = 120 degrees in front, level 2
// = 180 degrees, level 3 = all round. Force Absorb soaks it up. As SJE SP / MD SP (ForceDarkStasis in wp_saber.cpp),
// with the MP stasis times.
// ------------------------------------------------------------------------------------------------------------------
static const int sjeDarkStasisTime[NUM_FORCE_POWER_LEVELS] = { 0, 2000, 3000, 4000 };	// SP 4/6/8 s
static const int sjeDarkStasisRadius[NUM_FORCE_POWER_LEVELS] = { 0, 512, 768, 1024 };
static const float sjeDarkStasisArc[NUM_FORCE_POWER_LEVELS] = { 1.0f, 0.5f, 0.0f, -1.1f };	// smallest dot with the flat view

extern vmCvar_t d_slowmoaction;

static void SJE_DarkStasisOne(gentity_t* self, gentity_t* ent, const int lvl)
{
	if (!SJE_ValidEnemy(self, ent, FP_DARK_STASIS) || SJE_Absorbed(ent, FP_DARK_STASIS, lvl))
	{
		return;
	}
	SJE_Freeze(ent, sjeDarkStasisTime[lvl]);
	ent->client->ps.userInt3 |= 1 << FLAG_DARKSTASIS; // g_active.c clears it with the freeze
	if (d_slowmoaction.integer && G_SlowMoPlayer(self))
	{
		G_StartStasisEffect_FORCE_LEVEL_2(self, 0, 1000, 0.0f, 0);
	}
	G_PlayBoltedEffect(G_EffectIndex("force/rage2"), ent, "thoracic");
	if (ent->s.eType == ET_NPC)
	{
		G_AddVoiceEvent(ent, Q_irand(EV_PUSHED1, EV_PUSHED3), 2000);
	}
}

void ForceDarkStasis(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_DARK_STASIS) || self->client->ps.fd.forcePowersActive & 1 << FP_DARK_STASIS)
	{
		return;
	}
	const int lvl = SJE_Level(self, FP_DARK_STASIS);
	const float radius = sjeDarkStasisRadius[lvl];
	const float minDot = sjeDarkStasisArc[lvl];
	const vec3_t flatAngles = { 0.0f, self->client->ps.viewangles[YAW], 0.0f };
	static int list[MAX_GENTITIES]; // static: 16 KB (C6262)
	vec3_t mins = { 0 }, maxs = { 0 }, eye = { 0 }, viewFwd = { 0 }, fwd = { 0 };

	WP_ForcePowerStart(self, FP_DARK_STASIS, 0);

	if (self->client->ps.fd.forcePowerLevel[FP_DARK_STASIS] == FORCE_LEVEL_1) // level 1 devide by 3
	{
		SJE_CastAnim(self, BOTH_SUPERPUSH, "sound/weapons/force/DarkStasis1.mp3", "force/drain_hand");
	}
	else if (self->client->ps.fd.forcePowerLevel[FP_DARK_STASIS] == FORCE_LEVEL_2) // level 2 devide by 3
	{
		SJE_CastAnim(self, BOTH_SUPERPUSH, "sound/weapons/force/DarkStasis2.mp3", "force/drain_hand");
	}
	else
	{
		SJE_CastAnim(self, BOTH_SUPERPUSH, "sound/weapons/force/DarkStasis3.mp3", "force/drain_hand");
	}

	G_PlayBoltedEffect(G_EffectIndex("force/drain_hand"), self, "*r_hand");
	if (!(self->client->ps.fd.forcePowersActive & (1 << FP_RAGE | 1 << FP_ABSORB)))
	{
		G_Sound(self, TRACK_CHANNEL_3, darkstasisLoopSound); // WP_ForcePowerStop mutes it
	}
	self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
	self->client->ps.saberBlocked = BLOCKED_NONE;
	// no attacking until the throw is over (BG_SetAnimFinal keeps every other torso anim off it till then)
	if (self->client->ps.weaponTime < 1000)
	{
		self->client->ps.weaponTime = 1000;
	}
	if (self->client->ps.weaponTime < self->client->ps.torsoTimer)
	{
		self->client->ps.weaponTime = self->client->ps.torsoTimer;
	}

	// the arc is around the caster, whatever way the view is pitched
	SJE_EyePoint(self, eye, viewFwd);
	AngleVectors(flatAngles, fwd, NULL, NULL);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->client->ps.origin[i] - radius;
		maxs[i] = self->client->ps.origin[i] + radius;
	}
	const int num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = &g_entities[list[e]];
		vec3_t v = { 0 }, center = { 0 }, dir = { 0 };

		if (!ent->inuse || ent == self)
		{
			continue;
		}
		// the distance from the edge of its box
		for (int i = 0; i < 3; i++)
		{
			if (self->client->ps.origin[i] < ent->r.absmin[i])
			{
				v[i] = ent->r.absmin[i] - self->client->ps.origin[i];
			}
			else if (self->client->ps.origin[i] > ent->r.absmax[i])
			{
				v[i] = self->client->ps.origin[i] - ent->r.absmax[i];
			}
		}
		if (VectorLength(v) >= radius)
		{
			continue;
		}
		VectorAdd(ent->r.absmin, ent->r.absmax, center);
		VectorScale(center, 0.5f, center);
		VectorSubtract(center, self->client->ps.origin, dir);
		dir[2] = 0.0f;
		if (VectorNormalize(dir) > 0.0f && DotProduct(dir, fwd) < minDot)
		{
			continue; // outside the arc
		}
		if (ent->s.eType == ET_MISSILE)
		{
			// every flying missile but his own: held in the air (g_missile.c keeps its flight for later)
			if (ent->s.pos.trType != TR_STATIONARY && ent->r.ownerNum != self->s.number && SJE_ClearShot(self, ent))
			{
				G_StasisMissile(self, ent, viewFwd);
			}
			continue;
		}
		if (!ent->client || !SJE_ClearShot(self, ent))
		{
			continue;
		}
		SJE_DarkStasisOne(self, ent, lvl);
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_DESTRUCTION / FP_BLAST: a force projectile (SP: rocket_proj with the concussion / repeater alt look)
// ------------------------------------------------------------------------------------------------------------------
static void SJE_FireForceProjectile(gentity_t* self, const qboolean blast)
{
	const int lvl = SJE_Level(self, blast ? FP_BLAST : FP_DESTRUCTION);
	vec3_t eye = { 0 }, fwd = { 0 };

	SJE_EyePoint(self, eye, fwd);
	VectorMA(eye, 16, fwd, eye);
	gentity_t* missile = CreateMissile(eye, fwd, blast ? 1200 * lvl : 600 + 600 * lvl, 10000, self, blast);

	missile->classname = "rocket_proj";
	missile->s.weapon = blast ? WP_REPEATER : WP_CONCUSSION;
	if (!blast)
	{
		missile->s.powerups |= 1 << PW_FORCE_PROJECTILE;
	}
	missile->mass = blast ? 20 : 10;
	if (blast)
	{
		VectorSet(missile->r.maxs, 1, 1, 1);
		missile->damage = 20 * lvl;
		missile->splashDamage = 20 * lvl;
		missile->splashRadius = 80 * (1 + lvl) / 2;
		missile->dflags = DAMAGE_EXTRA_KNOCKBACK;
		missile->methodOfDeath = MOD_REPEATER_ALT;
		missile->splashMethodOfDeath = MOD_REPEATER_ALT_SPLASH;
		missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
	}
	else
	{
		VectorSet(missile->r.maxs, 3, 3, 3);
		missile->damage = 40 * (1 + lvl) / 2;
		missile->splashDamage = 30 * (1 + lvl) / 2;
		missile->splashRadius = 160 * (1 + lvl) / 2;
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
		missile->methodOfDeath = MOD_CONC;
		missile->splashMethodOfDeath = MOD_CONC;
		missile->clipmask = MASK_SHOT;
	}
	VectorScale(missile->r.maxs, -1, missile->r.mins);
	missile->bounceCount = 0;
}

void ForceDestruction(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_DESTRUCTION))
	{
		return;
	}
	WP_ForcePowerStart(self, FP_DESTRUCTION, 0);
	self->client->ps.fd.forcePowerDebounce[FP_DESTRUCTION] = level.time + 3500;
	SJE_CastAnim(self, BOTH_FORCEPUSH, "sound/weapons/force/destruction.mp3", "force/drain_hand");
	SJE_FireForceProjectile(self, qfalse);
}

static void ForceBlast(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_BLAST))
	{
		return;
	}
	WP_ForcePowerStart(self, FP_BLAST, 0);
	self->client->ps.fd.forcePowerDebounce[FP_BLAST] = level.time + 1500;
	SJE_CastAnim(self, BOTH_FORCEPUSH, "sound/weapons/force/blast.wav", "force/invin");
	SJE_FireForceProjectile(self, qtrue);
}

// ------------------------------------------------------------------------------------------------------------------
// FP_LIGHTNING_STRIKE: a lightning bolt into everything in a cone in front (128 / 256 / 512)
// ------------------------------------------------------------------------------------------------------------------
void ForceLightningStrike(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_LIGHTNING_STRIKE))
	{
		return;
	}
	const int lvl = SJE_Level(self, FP_LIGHTNING_STRIKE);
	const float radius = sjeStrikeRadius[lvl];
	static int list[MAX_GENTITIES]; // static: 16 KB (C6262)
	vec3_t mins = { 0 }, maxs = { 0 }, eye = { 0 }, fwd = { 0 }, end = { 0 }, hand = { 0 }, bolt = { 0 };
	trace_t tr = { 0 };

	WP_ForcePowerStart(self, FP_LIGHTNING_STRIKE, 0);
	self->client->ps.fd.forcePowerDebounce[FP_LIGHTNING_STRIKE] = level.time + 1000;
	SJE_CastAnim(self, BOTH_FORCELIGHTNING, "sound/weapons/force/strike.wav", "force/strike_flare");

	SJE_EyePoint(self, eye, fwd);
	// the bolt goes from his hand to the point under the crosshair (the eye's line, as the hits are found)
	VectorMA(eye, radius, fwd, end);
	trap->Trace(&tr, eye, NULL, NULL, end, self->s.number, MASK_SHOT, qfalse, 0, 0);
	SJE_HandPoint(self, hand);
	VectorSubtract(tr.endpos, hand, bolt);
	if (VectorNormalize(bolt) < 1.0f)
	{
		VectorCopy(fwd, bolt);
	}
	SJE_EffectDir("env/yellow_lightning", hand, bolt);

	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->client->ps.origin[i] - radius;
		maxs[i] = self->client->ps.origin[i] + radius;
	}
	const int num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = &g_entities[list[e]];
		vec3_t dir = { 0 };

		if (ent == self || !ent->inuse || !ent->takedamage)
		{
			continue;
		}
		VectorSubtract(ent->r.currentOrigin, eye, dir);
		if (VectorNormalize(dir) > radius || DotProduct(dir, fwd) < 0.5f || !SJE_ClearShot(self, ent))
		{
			continue;
		}
		if (ent->client && !SJE_ValidEnemy(self, ent, FP_LIGHTNING_STRIKE))
		{
			continue;
		}
		{
			vec3_t back = { 0 };
			VectorScale(dir, -1.0f, back);
			SJE_EffectDir("tusken/hit", ent->r.currentOrigin, back);
		}
		if (ent->client)
		{
			if (SJE_Absorbed(ent, FP_LIGHTNING_STRIKE, lvl))
			{
				continue;
			}
			// a Jedi blocking with the saber facing the bolt parries it (SP)
			if (ent->client->ps.weapon == WP_SABER && !ent->client->ps.saberHolstered
				&& ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK
				&& InFront(self->client->ps.origin, ent->client->ps.origin, ent->client->ps.viewangles, 0.0f))
			{
				SJE_EffectDir("saber/fizz", ent->client->ps.origin, dir);
				continue;
			}
			ent->client->ps.electrifyTime = level.time + 600;
			if (ent->health <= 50 && ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				G_Knockdown(ent, self, dir, 80, qtrue);
			}
			else
			{
				G_SetAnim(ent, NULL, SETANIM_TORSO, Q_irand(0, 1) ? BOTH_PAIN2 : BOTH_PAIN3,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
			Jetpack_Off(ent);
		}
		G_Damage(ent, self, self, dir, ent->r.currentOrigin, sjeStrikeDamage[lvl], DAMAGE_DEATH_KNOCKBACK,
			MOD_FORCE_LIGHTNING);
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_FEAR / FP_INSANITY / FP_BLINDING: one target under the crosshair (2048). NPCs lose their enemy for a while
// (fear and blinding: confused; insanity 3: fights for the caster's side), players are stunned shortly.
// ------------------------------------------------------------------------------------------------------------------
static void SJE_MindPower(gentity_t* self, const forcePowers_t fp)
{
	if (!SJE_PowerReady(self, fp))
	{
		return;
	}
	const int lvl = SJE_Level(self, fp);
	const char* fx = fp == FP_BLINDING ? "force/invin" : "force/drain_hand";
	const char* castSound = fp == FP_INSANITY ? "sound/weapons/force/pushyoda.mp3" : "sound/weapons/force/fear.mp3";
	gentity_t* target = SJE_SightTarget(self, 2048);

	self->client->ps.fd.forcePowerDebounce[fp] = level.time + 1000;
	if (!target || !target->client || SJE_MindImmune(target) || !SJE_ValidEnemy(self, target, fp))
	{
		// nothing to work on: the attempt still costs force (SP)
		WP_ForcePowerStart(self, fp, 0);
		if (target && fp == FP_FEAR)
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/fearfail.mp3"));
		}
		return;
	}
	WP_ForcePowerStart(self, fp, 0);
	SJE_CastAnim(self, BOTH_MINDTRICK1, castSound, NULL);
	G_PlayBoltedEffect(G_EffectIndex(fx), target, "cranium");

	if (SJE_Absorbed(target, fp, lvl))
	{
		return;
	}
	if (target->s.eType == ET_NPC && target->NPC)
	{
		// Jedi resist (SP CanBeFeared: almost always at level 1, rarely at 3)
		if (target->client->ps.weapon == WP_SABER && Q_irand(0, lvl == FORCE_LEVEL_3 ? 1 : lvl == FORCE_LEVEL_2 ? 20 : 1000))
		{
			NPC_Jedi_PlayConfusionSound(target);
			return;
		}
		if (fp == FP_INSANITY && lvl == FORCE_LEVEL_3 && !target->NPC->charmedTime
			&& (int)target->client->playerTeam != G_MissionSideTeam())
		{
			// dark charm: fights on the caster's side for a while (as mind trick's charm; G_CheckCharmed reverts it)
			target->genericValue1 = target->client->playerTeam;
			target->genericValue2 = target->client->enemyTeam;
			target->genericValue3 = target->s.teamowner;
			target->client->playerTeam = G_MissionSideTeam(); // (NPCTEAM_PLAYER outside the missions)
			target->client->enemyTeam = G_MissionSideEnemy();
			target->s.teamowner = G_MissionSideTeam();
			target->NPC->charmedTime = level.time + sjeMindTime[lvl];
			G_ClearEnemy(target);
			return;
		}
		target->NPC->confusionTime = level.time + sjeMindTime[lvl];
		if (target->enemy)
		{
			G_ClearEnemy(target);
		}
		G_SetAnim(target, NULL, SETANIM_TORSO, BOTH_SONICPAIN_HOLD, SJE_FP_STUN_BOTH_FLAGS, 0);
		target->client->ps.torsoTimer = 2000;
		if (fp == FP_FEAR)
		{
			G_AddVoiceEvent(target, Q_irand(EV_GIVEUP1, EV_GIVEUP4), 2000);
		}
		else
		{
			NPC_PlayConfusionSound(target);
		}
		return;
	}
	// players (and bots): a short stun
	SJE_PlayerStun(target, sjePlayerStunTime[lvl], fp == FP_FEAR ? BOTH_COWER1 : BOTH_SONICPAIN_HOLD);
}

void ForceFear(gentity_t* self)
{
	SJE_MindPower(self, FP_FEAR);
}

static void ForceInsanity(gentity_t* self)
{
	SJE_MindPower(self, FP_INSANITY);
}

static void ForceBlinding(gentity_t* self)
{
	SJE_MindPower(self, FP_BLINDING);
}

// ------------------------------------------------------------------------------------------------------------------
// FP_DEADLYSIGHT: for a short time everyone the caster looks at (cone, in sight) takes damage
// ------------------------------------------------------------------------------------------------------------------
static void ForceDeadlySight(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_DEADLYSIGHT))
	{
		return;
	}
	WP_ForcePowerStart(self, FP_DEADLYSIGHT, 0);
	self->client->ps.fd.forcePowerDebounce[FP_DEADLYSIGHT] = level.time + 5000;
	self->client->deadlySightNextTick = level.time;
	SJE_CastAnim(self, BOTH_FORCE_RAGE, "sound/weapons/force/rageloop.wav", NULL);
	G_PlayBoltedEffect(G_EffectIndex("force/rage2"), self, "cranium");
	// (its loop sound: g_active.c G_SetClientSound)
}

static void SJE_DeadlySightRun(gentity_t* self)
{
	static const int tick[NUM_FORCE_POWER_LEVELS] = { 0, 250, 200, 150 };
	static const int radius[NUM_FORCE_POWER_LEVELS] = { 0, 1024, 1536, 2048 };
	static const int damage[NUM_FORCE_POWER_LEVELS] = { 0, 2, 4, 6 };
	const int lvl = SJE_Level(self, FP_DEADLYSIGHT);

	if (self->client->deadlySightNextTick > level.time)
	{
		return;
	}
	self->client->deadlySightNextTick = level.time + tick[lvl];

	vec3_t eye = { 0 }, fwd = { 0 };
	SJE_EyePoint(self, eye, fwd);
	for (int i = 0; i < level.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		vec3_t dir = { 0 };

		if (!SJE_ValidEnemy(self, ent, FP_DEADLYSIGHT))
		{
			continue;
		}
		VectorSubtract(ent->client->ps.origin, eye, dir);
		if (VectorNormalize(dir) > radius[lvl] || DotProduct(dir, fwd) < 0.5f || !SJE_ClearShot(self, ent))
		{
			continue;
		}
		G_Damage(ent, self, self, NULL, ent->client->ps.origin, damage[lvl], DAMAGE_NO_KNOCKBACK, MOD_FORCE_DARK);
		G_PlayBoltedEffect(G_EffectIndex("volumetric/black_smoke"), ent, "cranium");
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_GRASP: hold someone (L1 in place, L2 lifted, L3 carried in front) without hurting him, while the key is held.
// L3 or a saber user: the weapon goes off. Uses MP grip's float movement, not its choke.
// ------------------------------------------------------------------------------------------------------------------
static void ForceGrasp(gentity_t* self)
{
	if (self->client->graspEntityNum || !SJE_PowerReady(self, FP_GRASP))
	{
		return;
	}
	const int lvl = SJE_Level(self, FP_GRASP);
	gentity_t* target = SJE_SightTarget(self, MAX_GRIP_DISTANCE);

	if (!target || !target->client || target->health <= 0)
	{
		// no one living in sight: a cut-off body part or a dead body near his aim (DH 2026-12-03, as single player 81b7b11)
		vec3_t eye = { 0 }, fwd = { 0 };
		gentity_t* near_ent = NULL;
		SJE_EyePoint(self, eye, fwd);
		near_ent = WP_GripFindNearMP(self, eye, fwd);
		if (near_ent)
		{
			WP_ForcePowerStart(self, FP_GRASP, 0);
			self->client->graspEntityNum = near_ent->s.number + 1;
			self->client->graspTargetSpawn = near_ent->client ? near_ent->client->ps.persistant[PERS_SPAWN_COUNT] + 1 : 0;
			self->client->graspStartTime = level.time;
			self->client->ps.fd.forcePowerDebounce[FP_GRASP] = level.time + 1000;
			if (!near_ent->client)
			{
				near_ent->genericValue3 = 0; // (DoGripLimbMP: the first frame of the hold)
			}
			G_SetAnim(self, NULL, SETANIM_TORSO, BOTH_FORCEGRIP_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			G_EntitySound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/force_grasp.mp3"));
			return;
		}
		near_ent = WP_GripTakeThingMP(self, eye, fwd);
		if (near_ent)
		{
			WP_ForcePowerStart(self, FP_GRASP, 0);
			self->client->graspEntityNum = near_ent->s.number + 1;
			self->client->graspTargetSpawn = 0;
			self->client->graspStartTime = level.time;
			self->client->ps.fd.forcePowerDebounce[FP_GRASP] = level.time + 1000;
			G_SetAnim(self, NULL, SETANIM_TORSO, BOTH_FORCEGRIP_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			G_EntitySound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/force_grasp.mp3"));
			return;
		}
	}
	if (!target || !target->client || SJE_MindImmune(target) && !G_ForceGraspable(self, target) // (2026-12-23) droids too
		|| !SJE_ValidEnemy(self, target, FP_GRASP) || SJE_Absorbed(target, FP_GRASP, lvl))
	{
		return;
	}
	if (target->client->ps.weapon == WP_SABER && !target->client->ps.saberHolstered
		&& target->client->ps.fd.forcePowerLevel[FP_PUSH] > lvl)
	{
		// a stronger Jedi pushes it away (SP: Jedi with more push than our grasp)
		G_Sound(target, CHAN_AUTO, G_SoundIndex("sound/weapons/force/absorbhit.mp3"));
		return;
	}
	WP_ForcePowerStart(self, FP_GRASP, 0);
	self->client->graspEntityNum = target->s.number + 1;
	self->client->graspTargetSpawn = target->client ? target->client->ps.persistant[PERS_SPAWN_COUNT] + 1 : 0;
	WP_ForceArcGrab(self, target, FP_GRASP); // level 3: the others in the arc too
	self->client->graspStartTime = level.time;
	self->client->graspLiftZ = target->client->ps.origin[2] + 48;
	self->client->ps.fd.forcePowerDebounce[FP_GRASP] = level.time + 1000;
	G_SetAnim(self, NULL, SETANIM_TORSO, BOTH_FORCEGRIP_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	G_EntitySound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/force_grasp.mp3"));

	if (lvl >= FORCE_LEVEL_3 || target->client->ps.weapon == WP_SABER)
	{
		if (target->client->ps.weapon == WP_SABER && !target->client->ps.saberHolstered)
		{
			target->client->ps.saberHolstered = 2;
			WP_GripPutOut(target, qtrue);
			G_Sound(target, CHAN_WEAPON, G_SoundIndex("sound/weapons/saber/saberoffquick.mp3"));
		}
	}
	if (target->s.eType == ET_NPC)
	{
		G_AddVoiceEvent(target, Q_irand(EV_PUSHED1, EV_PUSHED3), 2000);
	}
}

static void SJE_GraspRelease(gentity_t* self)
{
	WP_ForceArcRelease(self); // the level 3 arc's others go too
	if (self->client->graspEntityNum)
	{
		gentity_t* target = &g_entities[self->client->graspEntityNum - 1];
		if (target->inuse && target->client)
		{
			target->client->ps.forceGripChangeMovetype = PM_NORMAL;
			target->client->ps.fd.forceGripBeingGripped = 0;
			if (VectorLength(target->client->ps.velocity) > 500)
			{
				VectorNormalize(target->client->ps.velocity);
				VectorScale(target->client->ps.velocity, 500, target->client->ps.velocity);
			}
		}
		else if (!G_ThingGripEnd(target, self))
		{
			G_LimbDropMP(target); // a held part flies on (DH 2026-12-03)
		}
	}
	self->client->graspEntityNum = 0;
	if (self->client->ps.torsoAnim == BOTH_FORCEGRIP_HOLD)
	{
		G_SetAnim(self, NULL, SETANIM_TORSO, BOTH_FORCEGRIP_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
}

// his arm stays out while he holds someone. 2026-12-22: while his saber is thrown too, as in single player - its pull pose
// (bg_saber.c PM_WeaponLightsaber) leaves a force pose alone as long as that has 300 ms or more to go
static void SJE_GraspPose(gentity_t* self)
{
	const qboolean thrown = self->client->ps.weapon == WP_SABER && self->client->ps.saberInFlight ? qtrue : qfalse;
	if (self->client->ps.torsoAnim != BOTH_FORCEGRIP_HOLD || self->client->ps.torsoTimer < (thrown ? 350 : 100))
	{
		G_SetAnim(self, NULL, SETANIM_TORSO, BOTH_FORCEGRIP_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		self->client->ps.torsoTimer = thrown ? 450 : 300;
	}
}

static void SJE_GraspRun(gentity_t* self, const usercmd_t* cmd)
{
	const int lvl = SJE_Level(self, FP_GRASP);
	gentity_t* target = self->client->graspEntityNum ? &g_entities[self->client->graspEntityNum - 1] : NULL;
	vec3_t eye = { 0 }, fwd = { 0 }, to = { 0 };

	if (target && self->client->graspTargetSpawn && target->client
		&& target->client->ps.persistant[PERS_SPAWN_COUNT] + 1 != self->client->graspTargetSpawn)
	{
		// DH 2026-12-04: the one he holds has respawned (taken dead, or died in the hold): the hold ends. It went over
		// to the living player - the body he held stays behind as a copy -, who was held without being aimed at.
		WP_ForcePowerStop(self, FP_GRASP);
		return;
	}
	if (target && (G_LimbIsPartMP(target) || (target->client && target->health <= 0)
		|| (!target->client && G_ThingInHand(self, target))))
	{
		// a cut-off body part, dead body, or physics prop: held as Force Grip holds it while the key is held
		if (self->s.number >= MAX_CLIENTS || self->r.svFlags & SVF_BOT)
		{
			// DH 2026-12-04: players only (as Force Grip's corpse branch, DoGripAction): an NPC or bot whose living
			// target died in his Grasp lets it go
			WP_ForcePowerStop(self, FP_GRASP);
			return;
		}
		WP_ForceArcRelease(self); // (DH 2026-12-04: the level 3 arc's others go - the one they were caught with has died or
		// been cut; they floated stiff until he let go, and level 3 has no time limit)
		if (!(cmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_GRASP || self->client->ps.fd.forcePower < 1
			|| lvl == FORCE_LEVEL_1 && level.time - self->client->graspStartTime > 5000)
		{
			WP_ForcePowerStop(self, FP_GRASP);
			return;
		}
		if (self->client->ps.fd.forcePowerDebounce[FP_GRASP] < level.time)
		{
			self->client->ps.fd.forcePowerDebounce[FP_GRASP] = level.time + 1000;
			WP_ForcePowerDrain(&self->client->ps, FP_GRASP, 3);
		}
		SJE_GraspPose(self);
		if (G_LimbIsPartMP(target))
		{
			DoGripLimbMP(self, target, FP_GRASP);
		}
		else if (!target->client)
		{
			DoGripThingMP(self, target, FP_GRASP);
		}
		else if (G_CorpsePushable(target))
		{
			DoGripCorpse(self, target, FP_GRASP);
		}
		else
		{
			WP_ForcePowerStop(self, FP_GRASP);
		}
		return;
	}
	if (!target || !target->client || !(cmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_GRASP
		|| !SJE_ValidEnemy(self, target, FP_GRASP) || self->client->ps.fd.forcePower < 1
		|| lvl == FORCE_LEVEL_1 && level.time - self->client->graspStartTime > 5000)
	{
		WP_ForcePowerStop(self, FP_GRASP);
		return;
	}
	SJE_EyePoint(self, eye, fwd);
	VectorSubtract(target->client->ps.origin, self->client->ps.origin, to);
	if (VectorLength(to) > MAX_GRIP_DISTANCE || !SJE_ClearShot(self, target)
		|| lvl < FORCE_LEVEL_3 && !InFront(target->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.3f))
	{
		WP_ForcePowerStop(self, FP_GRASP);
		return;
	}
	// 3 force per second while holding (SP: 3 per damage tick)
	if (self->client->ps.fd.forcePowerDebounce[FP_GRASP] < level.time)
	{
		self->client->ps.fd.forcePowerDebounce[FP_GRASP] = level.time + 1000;
		WP_ForcePowerDrain(&self->client->ps, FP_GRASP, 3);
	}
	SJE_GraspPose(self);
	if (cmd->buttons & BUTTON_ALT_ATTACK && !(cmd->buttons & BUTTON_ATTACK) && self->client->ps.weapon == WP_SABER
		&& !self->client->ps.saberInFlight && self->client->ps.weaponTime <= 300)
	{
		// 2026-12-22: his saber can be thrown all the same - it flies into the one he holds (w_saber.c WP_SaberThrowGripAim),
		// as in single player and with Force Grip. This block, set anew in every frame, kept it in his hand
		self->client->ps.weaponTime = 0;
	}
	else if (self->client->ps.weaponTime < 300)
	{
		self->client->ps.weaponTime = 300;
	}

	Jetpack_Off(target);
	WP_ForceArcHold(self, FP_GRASP); // the level 3 arc's others
	target->client->ps.fd.forceGripBeingGripped = level.time + 1000;
	target->client->ps.otherKiller = self->s.number;
	target->client->ps.otherKillerTime = level.time + 5000;
	target->client->ps.otherKillerDebounceTime = level.time + 100;
	if (target->client->ps.weaponTime < 300)
	{
		target->client->ps.weaponTime = 300;
	}
	// BOTH_CHOKE4 over and over while held (Jace 2026-10-29; was BOTH_PULLED_INAIR_F at levels 2 / 3)
	WP_GraspChokeAnim(self, target, lvl > FORCE_LEVEL_1 ? SETANIM_BOTH : SETANIM_TORSO);
	if (lvl == FORCE_LEVEL_1)
	{
		return; // held where he is (grip 1's movement)
	}
	target->client->ps.forceGripChangeMovetype = PM_FLOAT;
	if (target->client->ps.forceGripMoveInterval < level.time)
	{
		vec3_t goal = { 0 }, vel = { 0 };

		if (lvl == FORCE_LEVEL_2)
		{
			VectorCopy(target->client->ps.origin, goal);
			goal[2] = self->client->graspLiftZ; // lifted up, as high as in SP (2026-12-23: 48 above where he just was, so it was 160)
		}
		else
		{
			// carried in front of the caster (SP: 128..256 units along the view, aimed a bit low)
			const float dist = Com_Clamp(128.0f, 256.0f, VectorLength(to));
			VectorMA(eye, dist, fwd, goal);
		}
		VectorSubtract(goal, target->client->ps.origin, vel);
		const float len = VectorNormalize(vel);
		VectorScale(vel, len < 16 ? 8 : len < 64 ? 128 : len < 128 ? 256 : 512, target->client->ps.velocity);
		target->client->ps.forceGripMoveInterval = level.time + 300;
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_REPULSE: charge while the key is held (no moving), push everyone around away on release. The longer the charge,
// the harder (SP: > 0.5 s level 1, > 1.25 s level 2, > 2.5 s level 3 damage).
// ------------------------------------------------------------------------------------------------------------------
// The release (DH 2026-10-12, as The Force Unleashed): the throw anim starts at once, the blast (sound, effect, shake, the
// push) comes at its throw frame - the hands fly apart at frame 12 of BOTH_SUPERPUSH (_humanoid.gla) - and its strength
// follows the charge time (a tap is the weakest, a full g_repulseMaxCharge charge the strongest). The saber goes out
// while charging and comes back on after the throw if it was on (players, bots, NPCs).
#define REPULSE_THROW_ANIM	BOTH_SUPERPUSH
#define REPULSE_HOVER_AFTER_BLAST	175 // ms he still floats after the blast (SJE_RepulseRelease)
#define REPULSE_THROW_FRAME	12
extern bgLoadedAnim_t bgAllAnims[MAX_ANIM_FILES];

static void ForceRepulse(gentity_t* self)
{
	if (self->client->repulseChargeStart || !SJE_PowerReady(self, FP_REPULSE))
	{
		return;
	}
	WP_ForcePowerStart(self, FP_REPULSE, 0);
	self->client->repulseChargeStart = level.time;
	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/repulsecharge.mp3")); // as SP; the charge loop: g_active.c G_SetClientSound

	// the saber goes out (its normal off sound) while charging
	self->client->repulseRelightTime = 0;
	self->client->repulseSaberHolster = -1;
	if (self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered != 2 && !self->client->ps.saberInFlight)
	{
		self->client->repulseSaberHolster = self->client->ps.saberHolstered;
		self->client->ps.saberHolstered = 2;
		if (self->client->saber[0].soundOff)
		{
			G_Sound(self, CHAN_AUTO, self->client->saber[0].soundOff);
		}
		if (self->client->saber[1].soundOff && self->client->saber[1].model[0])
		{
			G_Sound(self, CHAN_AUTO, self->client->saber[1].soundOff);
		}
	}
}

// 0 (a tap) .. 1 (a full g_repulseMaxCharge charge)
static float SJE_RepulseChargeFrac(const int chargeTime)
{
	return Com_Clamp(0.0f, 1.0f, chargeTime / (Com_Clamp(1.5f, 4.0f, g_repulseMaxCharge.value) * 1000.0f));
}

// the release: the throw anim now, the blast at its throw frame, the saber back on when the anim is over
static void SJE_RepulseRelease(gentity_t* self, const int chargeTime)
{
	int throwDelay = 0, animLength = 0;

	// floating (the charge lifted him): the whole body throws
	G_SetAnim(self, NULL, self->client->ps.groundEntityNum == ENTITYNUM_NONE ? SETANIM_BOTH : SETANIM_TORSO, REPULSE_THROW_ANIM,
		SJE_FP_STUN_BOTH_FLAGS, 0);
	if (self->localAnimIndex >= 0 && self->localAnimIndex < MAX_ANIM_FILES && bgAllAnims[self->localAnimIndex].anims
		&& bgAllAnims[self->localAnimIndex].anims[REPULSE_THROW_ANIM].numFrames > REPULSE_THROW_FRAME)
	{
		const animation_t* anim = &bgAllAnims[self->localAnimIndex].anims[REPULSE_THROW_ANIM];
		throwDelay = abs(anim->frameLerp) * REPULSE_THROW_FRAME;
		animLength = abs(anim->frameLerp) * anim->numFrames;
	}
	self->client->ps.weaponTime = throwDelay + 100 > 650 ? throwDelay + 100 : 650;
	self->client->repulseBlastTime = level.time + (throwDelay > 0 ? throwDelay : 1);
	self->client->repulseBlastCharge = chargeTime;
	self->client->repulseRelightTime = level.time + (animLength > throwDelay ? animLength : throwDelay + 1);
	// he floats on through the throw and comes down a moment after the blast (DH 2026-10-13, as The Force Unleashed 2;
	// never longer than 1.5 s): SJE_SPPowerStop keeps the networked FP_REPULSE bit on, so pmove (PM_RepulseHover) and
	// the client's prediction keep him up, SJE_RepulsePending ends it
	self->client->repulseHoverEnd = (throwDelay < 1325 ? self->client->repulseBlastTime : level.time + 1325) + REPULSE_HOVER_AFTER_BLAST;
}

static void SJE_RepulseThrow(gentity_t* self, const int chargeTime);

// per frame (WP_ForcePowersUpdate): the blast at the throw frame, then the saber back on
static void SJE_RepulsePending(gentity_t* self)
{
	gclient_t* client = self->client;

	// released: the float through the throw ends a moment after the blast, at once when dead or knocked down
	if (client->repulseHoverEnd && (level.time >= client->repulseHoverEnd || self->health <= 0
		|| client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN))
	{
		client->repulseHoverEnd = 0;
		if (!client->repulseChargeStart)
		{
			client->ps.fd.forcePowersActive &= ~(1 << FP_REPULSE);
		}
	}
	if (self->health <= 0)
	{
		client->repulseBlastTime = client->repulseRelightTime = 0;
		return;
	}
	if (client->repulseBlastTime && level.time >= client->repulseBlastTime)
	{
		client->repulseBlastTime = 0;
		SJE_RepulseThrow(self, client->repulseBlastCharge);
	}
	if (client->repulseRelightTime && level.time >= client->repulseRelightTime)
	{
		client->repulseRelightTime = 0;
		if (client->repulseSaberHolster >= 0 && client->ps.weapon == WP_SABER && client->ps.saberHolstered == 2
			&& !client->ps.saberInFlight && !client->repulseChargeStart)
		{
			client->ps.saberHolstered = client->repulseSaberHolster;
			if (client->saber[0].soundOn)
			{
				G_Sound(self, CHAN_AUTO, client->saber[0].soundOn);
			}
			if (client->saber[1].soundOn && client->saber[1].model[0])
			{
				G_Sound(self, CHAN_AUTO, client->saber[1].soundOn);
			}
		}
		client->repulseSaberHolster = -1;
	}
}

// the blast (at the throw frame): sound, effect (cgame: the repulse refraction while EF_BODYPUSH is on during the throw
// anim), shake and the push, all scaled by the charge time
static void SJE_RepulseThrow(gentity_t* self, const int chargeTime)
{
	const int lvl = SJE_Level(self, FP_REPULSE);
	const float chargeFrac = SJE_RepulseChargeFrac(chargeTime);
	const float strength = 0.4f + 0.6f * chargeFrac;
	// damage steps as before (> 2.5 / 1.25 / 0.5 s of the old 3.5 s), as fractions of g_repulseMaxCharge
	const int damage = chargeFrac > 2500.0f / 3500.0f ? 50 : chargeFrac > 1250.0f / 3500.0f ? 25 : chargeFrac > 500.0f / 3500.0f ? 10 : 0;
	const float radius = sjeRepulseRadius[lvl] * (0.6f + 0.4f * chargeFrac);
	static int list[MAX_GENTITIES]; // static: 16 KB (C6262)
	vec3_t mins = { 0 }, maxs = { 0 };

	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/repulsepush.wav"));
	SJE_EffectDir("force/pushblur", self->client->ps.origin, sjeFxUp);
	G_ScreenShake(self->client->ps.origin, NULL, 1.0f + 3.0f * chargeFrac, 500 + (int)(400 * chargeFrac), qfalse);
	self->client->pushEffectTime = level.time + 600; // EF_BODYPUSH: cgame draws the repulse refraction (throw anim)
	self->client->ps.fd.forcePowerDebounce[FP_REPULSE] = level.time + 1500;

	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->client->ps.origin[i] - radius;
		maxs[i] = self->client->ps.origin[i] + radius;
	}
	const int num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = &g_entities[list[e]];
		vec3_t dir = { 0 };

		if (ent == self || !ent->inuse)
		{
			continue;
		}
		if (ent->s.eType == ET_MISSILE && ent->r.ownerNum != self->s.number && ent->s.pos.trType != TR_STATIONARY)
		{
			// missiles flying around are thrown away from the caster
			VectorSubtract(ent->r.currentOrigin, self->client->ps.origin, dir);
			if (VectorNormalize(dir) <= radius)
			{
				const float speed = VectorLength(ent->s.pos.trDelta);
				BG_EvaluateTrajectory(&ent->s.pos, level.time, ent->r.currentOrigin);
				VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
				VectorScale(dir, speed, ent->s.pos.trDelta);
				ent->s.pos.trTime = level.time;
				ent->r.ownerNum = self->s.number;
			}
			continue;
		}
		if (!ent->client && (ent->think == G_RunObject || G_ThingPushed(ent, self)))
		{
			// (2026-12-17, as SP ForceRepulseThrow) a physics object or a thing (a crate, g_things.c) is tossed away from
			// him, harder the nearer and the longer the charge; with Repulse 3, at the enemy in front of him
			const gentity_t* enemy = self->enemy && self->enemy->inuse && self->enemy->health > 0 ? self->enemy : NULL;
			vec3_t kvel = { 0 }, self_angles = { 0 };
			float knockback = 200.0f;
			float mass = ent->physicsBounce ? ent->physicsBounce : 200.0f;
			trace_t tr = { 0 };

			self_angles[YAW] = self->client->ps.viewangles[YAW];
			if (enemy && lvl > FORCE_LEVEL_2 && InFront(ent->r.currentOrigin, self->r.currentOrigin, self_angles, 0.25f)
				&& InFront((float*)enemy->r.currentOrigin, self->r.currentOrigin, self_angles, 0.75f)
				&& (self->NPC && Q_irand(0, RANK_CAPTAIN) < self->NPC->rank || self->s.number < MAX_CLIENTS))
			{
				VectorSubtract(enemy->r.currentOrigin, ent->r.currentOrigin, dir);
			}
			else
			{
				VectorSubtract(ent->r.currentOrigin, self->client->ps.origin, dir);
			}
			const float dist = VectorNormalize(dir);
			if (dist > radius)
			{
				continue;
			}
			trap->Trace(&tr, self->client->ps.origin, NULL, NULL, ent->r.currentOrigin, self->s.number, MASK_SOLID,
				qfalse, 0, 0);
			if (tr.fraction < 1.0f && tr.entityNum != ent->s.number)
			{
				continue; // (behind a wall)
			}
			knockback -= dist;
			if (knockback < 100.0f)
			{
				knockback = 100.0f;
			}
			knockback *= strength; // the charge time
			if (mass < 50.0f)
			{
				mass = 50.0f;
			}
			VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
			ent->s.pos.trTime = level.time; // move a bit on the very first frame
			if (ent->s.pos.trType != TR_INTERPOLATE)
			{
				ent->s.pos.trType = TR_GRAVITY;
			}
			if (g_gravity.value > 0)
			{
				VectorScale(dir, g_knockback.value * knockback / mass * 0.8f, kvel);
				kvel[2] = dir[2] * g_knockback.value * knockback / mass * 1.5f;
			}
			else
			{
				VectorScale(dir, g_knockback.value * knockback / mass, kvel);
			}
			VectorAdd(ent->s.pos.trDelta, kvel, ent->s.pos.trDelta);
			if (g_gravity.value > 0 && ent->s.pos.trDelta[2] < knockback)
			{
				ent->s.pos.trDelta[2] = knockback;
			}
			ent->forcePushTime = level.time + 600; // let the push effect last for 600 ms
			ent->forcePuller = self->s.number;
			continue;
		}
		if (!SJE_ValidEnemy(self, ent, FP_REPULSE))
		{
			continue;
		}
		VectorSubtract(ent->client->ps.origin, self->client->ps.origin, dir);
		const float dist = VectorNormalize(dir);
		if (dist > radius || !SJE_ClearShot(self, ent) || SJE_Absorbed(ent, FP_REPULSE, lvl))
		{
			continue;
		}
		const qboolean armed = ent->client->ps.weapon != WP_NONE && ent->client->ps.weapon != WP_MELEE;
		float kb = lvl == FORCE_LEVEL_3 ? armed ? 175 : 225 : lvl == FORCE_LEVEL_2 ? armed ? 100 : 125
			: (200 - dist > 100 ? 200 - dist : 100) / (armed ? 3 : 2);
		if (ent->client->NPC_class == CLASS_ASSASSIN_DROID || ent->client->NPC_class == CLASS_HAZARD_TROOPER
			|| ent->client->NPC_class == CLASS_DROIDEKA)
		{
			kb /= 10;
		}
		kb *= strength; // the charge time
		VectorMA(ent->client->ps.velocity, kb * 3, dir, ent->client->ps.velocity);
		if (ent->client->ps.velocity[2] < kb)
		{
			ent->client->ps.velocity[2] = kb;
		}
		ent->client->ps.otherKiller = self->s.number;
		ent->client->ps.otherKillerTime = level.time + 5000;
		ent->client->ps.otherKillerDebounceTime = level.time + 100;
		G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
		if (kb > 150 || ent->s.eType == ET_NPC && lvl >= FORCE_LEVEL_2 && kb > 100)
		{
			G_Knockdown(ent, self, dir, kb, qtrue);
		}
		if (damage)
		{
			G_Damage(ent, self, self, dir, ent->client->ps.origin, damage, DAMAGE_NO_KNOCKBACK, MOD_UNKNOWN);
		}
	}
}

static void SJE_RepulseRun(gentity_t* self, const usercmd_t* cmd)
{
	if (!self->client->repulseChargeStart)
	{// released, floating through the throw (the bit is kept on for pmove): SJE_RepulsePending ends it
		return;
	}
	if (!(cmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_REPULSE
		|| self->client->ps.fd.forcePower < 1)
	{
		WP_ForcePowerStop(self, FP_REPULSE); // releases the push
		return;
	}
	// the charge lasts at most g_repulseMaxCharge seconds (1.5 - 4, default 2.5): then it goes off even with the key held (DH 2026-10-12,
	// The Force Unleashed). While charging he floats (bg_pmove PM_RepulseHover) and is untouchable (G_Damage,
	// G_Knockdown, ForcePowerUsableOn).
	if (level.time - self->client->repulseChargeStart >= (int)(Com_Clamp(1.5f, 4.0f, g_repulseMaxCharge.value) * 1000.0f))
	{
		WP_ForcePowerStop(self, FP_REPULSE);
		return;
	}
	// charging: no walking, the protect-fast anim on the whole body (also in the air), a little force now and then (SP)
	G_SetAnim(self, NULL, SETANIM_BOTH,
		BOTH_FORCE_PROTECT_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	if (self->client->ps.torsoTimer < 100)
	{
		self->client->ps.torsoTimer = 100;
	}
	if (self->client->ps.legsTimer < 100)
	{
		self->client->ps.legsTimer = 100;
	}
	self->client->ps.velocity[0] = self->client->ps.velocity[1] = 0;
	if (self->client->ps.weaponTime < 100)
	{
		self->client->ps.weaponTime = 100;
	}
	if (!Q_irand(0, 4))
	{
		WP_ForcePowerDrain(&self->client->ps, FP_REPULSE, 1);
	}
}

// per frame for the active ported powers (from wp_force_power_run)
static void SJE_SPPowerRun(gentity_t* self, const forcePowers_t fp, const usercmd_t* cmd)
{
	switch ((int)fp)
	{
	case FP_GRASP:
		SJE_GraspRun(self, cmd);
		break;
	case FP_REPULSE:
		SJE_RepulseRun(self, cmd);
		break;
	case FP_DEADLYSIGHT:
		SJE_DeadlySightRun(self);
		break;
	default:
		break;
	}
}

// WP_ForcePowerStop for the ported powers
static void SJE_SPPowerStop(gentity_t* self, const forcePowers_t fp)
{
	switch ((int)fp)
	{
	case FP_GRASP:
		SJE_GraspRelease(self);
		break;
	case FP_REPULSE:
		if (self->client->repulseChargeStart)
		{
			const int charge = level.time - self->client->repulseChargeStart;
			self->client->repulseChargeStart = 0;
			if (self->health > 0)
			{
				SJE_RepulseRelease(self, charge); // the blast follows at the throw frame (SJE_RepulsePending)
				// still floating until a moment after the blast: the networked bit stays on for pmove's PM_RepulseHover
				self->client->ps.fd.forcePowersActive |= 1 << FP_REPULSE;
			}
		}
		break;
	case FP_DEADLYSIGHT:
		break;
	default:
		break;
	}
}
// ==================================================================================================================

void WP_ForcePowerStop(gentity_t* self, const forcePowers_t forcePower)
{
	const int was_active = self->client->ps.fd.forcePowersActive;

	self->client->ps.fd.forcePowersActive &= ~(1 << forcePower);

	switch ((int)forcePower)
	{
	case FP_HEAL:
		self->client->ps.fd.forceHealAmount = 0;
		self->client->ps.fd.forceHealTime = 0;
		break;
	case FP_LEVITATION:
		break;
	case FP_SPEED:
		if (was_active & 1 << forcePower)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_2 - 50], CHAN_VOICE);
		}
		if (self->client->ps.fd.forcePowerLevel[forcePower] < FORCE_LEVEL_2)
		{
			self->client->ps.fd.forceSpeedRecoveryTime = level.time + 1500; //recover for 1.5 seconds
		}
		else
		{
			self->client->ps.fd.forceSpeedRecoveryTime = level.time + 1000; //recover for 1 seconds
		}
		break;
	case FP_PUSH:
		break;
	case FP_PULL:
		break;
	case FP_TELEPATHY:
		if (was_active & 1 << forcePower)
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/distractstop.wav"));
		}
		self->client->ps.fd.forceMindtrickTargetIndex = 0;
		self->client->ps.fd.forceMindtrickTargetIndex2 = 0;
		self->client->ps.fd.forceMindtrickTargetIndex3 = 0;
		self->client->ps.fd.forceMindtrickTargetIndex4 = 0;
		break;
	case FP_SEE:
		if (was_active & 1 << FP_SEE)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_5 - 50], CHAN_VOICE);
		}
		break;
	case FP_GRIP:
		self->client->ps.fd.forceGripUseTime = level.time + 3000;
		WP_ForceArcRelease(self); // the level 3 arc's others go too
		if (self->client->ps.fd.forcePowerLevel[forcePower] > FORCE_LEVEL_1 &&
			g_entities[self->client->ps.fd.forceGripentity_num].client &&
			g_entities[self->client->ps.fd.forceGripentity_num].health > 0 &&
			g_entities[self->client->ps.fd.forceGripentity_num].inuse &&
			level.time - g_entities[self->client->ps.fd.forceGripentity_num].client->ps.fd.forceGripStarted > 500)
		{
			//if we had our throat crushed in for more than half a second, gasp for air when we're let go
			if (was_active & 1 << forcePower)
			{
				G_EntitySound(&g_entities[self->client->ps.fd.forceGripentity_num], CHAN_VOICE,
					G_SoundIndex("*gasp.wav"));
			}
		}

		if (g_entities[self->client->ps.fd.forceGripentity_num].client &&
			g_entities[self->client->ps.fd.forceGripentity_num].inuse)
		{
			G_ForceCrushEnd(&g_entities[self->client->ps.fd.forceGripentity_num]);
			g_entities[self->client->ps.fd.forceGripentity_num].client->ps.forceGripChangeMovetype = PM_NORMAL;
		}

		if (self->client->ps.forceHandExtend == HANDEXTEND_FORCE_HOLD)
		{
			self->client->ps.forceHandExtendTime = 0;
		}

		if (self->client->ps.fd.forceGripentity_num < ENTITYNUM_WORLD)
		{
			G_ForceCrushGunEnd(&g_entities[self->client->ps.fd.forceGripentity_num]); // (2026-12-23)
		}
		if (self->client->ps.fd.forceGripentity_num < ENTITYNUM_WORLD
			&& !G_ThingGripEnd(&g_entities[self->client->ps.fd.forceGripentity_num], self))
		{
			G_LimbDropMP(&g_entities[self->client->ps.fd.forceGripentity_num]); // a held part flies on (DH 2026-12-03)
		}
		self->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;

		self->client->ps.powerups[PW_DISINT_4] = 0;
		break;
	case FP_LIGHTNING:
		if (self->client->ps.fd.forcePowerLevel[forcePower] < FORCE_LEVEL_2)
		{
			//don't do it again for 3 seconds, minimum... FIXME: this should be automatic once regeneration is slower (normal)
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 3000;
		}
		else
		{
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 1500;
		}
		if (self->client->ps.forceHandExtend == HANDEXTEND_FORCE_HOLD)
		{
			self->client->ps.forceHandExtendTime = 0; //reset hand position
		}

		self->client->ps.activeForcePass = 0;
		break;
	case FP_PROJECTION:
		self->flags &= ~FL_NOTARGET;
		self->r.svFlags &= ~SVF_SINGLECLIENT; // seen again
		if (was_active & 1 << forcePower)
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/items/respawn1.wav"));
			// 5 - 10 s before the next copy (MD 9 SP's projectToggleTime)
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + Q_irand(5000, 10000);
		}
		break;
	case FP_DARK_STASIS:
		// its rage loop (rage and absorb have their own on this track)
		if (was_active & 1 << forcePower
			&& !(self->client->ps.fd.forcePowersActive & (1 << FP_RAGE | 1 << FP_ABSORB)))
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_3 - 50], CHAN_VOICE);
		}
		self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 1000;
		break;
	case FP_RAGE:
		if (self->client->ps.fd.forcePowerLevel[forcePower] < FORCE_LEVEL_2)
		{
			self->client->ps.fd.forceRageRecoveryTime = level.time + 10000; //recover for 10 seconds
		}
		else
		{
			self->client->ps.fd.forceRageRecoveryTime = level.time + 5000; //recover for 5 seconds
		}

		if (was_active & 1 << forcePower)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_3 - 50], CHAN_VOICE);
		}
		break;
	case FP_ABSORB:
		if (was_active & 1 << forcePower)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_3 - 50], CHAN_VOICE);
		}
		break;
	case FP_PROTECT:
		if (was_active & 1 << forcePower)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_3 - 50], CHAN_VOICE);
		}
		break;
	case FP_DRAIN:
		if (self->client->ps.fd.forcePowerLevel[forcePower] < FORCE_LEVEL_2)
		{
			//don't do it again for 3 seconds, minimum...
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 3000;
		}
		else
		{
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 1500;
		}

		if (self->client->ps.forceHandExtend == HANDEXTEND_FORCE_HOLD)
		{
			self->client->ps.forceHandExtendTime = 0; //reset hand position
		}

		self->client->ps.activeForcePass = 0;
		break;
	case FP_GRASP:
	case FP_REPULSE:
	case FP_DEADLYSIGHT:
		SJE_SPPowerStop(self, forcePower);
		break;
	default:
		break;
	}
}

extern qboolean Boba_Flying(const gentity_t* self);
extern void Boba_FlyStop(gentity_t* self);

static void DoGripAction(gentity_t* self, const forcePowers_t forcePower)
{
	trace_t tr = { 0 };
	vec3_t a = { 0 };

	self->client->dangerTime = level.time;
	self->client->ps.eFlags &= ~EF_INVULNERABLE;
	self->client->invulnerableTimer = 0;

	gentity_t* gripEnt = &g_entities[self->client->ps.fd.forceGripentity_num];

	if (G_ForceCrushingGun(gripEnt))
	{// (2026-12-23) a gun: until it is gone, out of his sight or behind him
		if (!InFront(gripEnt->r.currentOrigin, self->client->ps.origin, self->client->ps.viewangles, 0.3f)
			|| !G_ForceCrushGunSeen(self, gripEnt)
			|| !G_ForceCrushGunThink(self, gripEnt, self->client->ps.fd.forcePowerLevel[FP_GRIP]))
		{
			WP_ForcePowerStop(self, forcePower);
		}
		return;
	}

	if (G_LimbIsPartMP(gripEnt))
	{// a cut-off body part (DH 2026-12-03)
		WP_ForceArcRelease(self); // (DH 2026-12-04: the arc's others go - the one they were caught with was cut, see below)
		DoGripLimbMP(self, gripEnt, forcePower);
		return;
	}
	if (gripEnt && gripEnt->inuse && !gripEnt->client && G_ThingInHand(self, gripEnt))
	{
		WP_ForceArcRelease(self);
		DoGripThingMP(self, gripEnt, forcePower);
		return;
	}

	if (self->client->gripTargetSpawn && gripEnt->inuse && gripEnt->client
		&& gripEnt->client->ps.persistant[PERS_SPAWN_COUNT] + 1 != self->client->gripTargetSpawn)
	{// DH 2026-12-04: the one he holds has respawned (taken dead, or died in the grip): the hold ends - it went over to the
	 // living player, who was then gripped without being aimed at (the body he held stays behind as a copy)
		WP_ForcePowerStop(self, forcePower);
		self->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;
		return;
	}

	if (gripEnt && gripEnt->inuse && gripEnt->client && gripEnt->health <= 0 && self->s.number < MAX_CLIENTS
		&& !(self->r.svFlags & SVF_BOT) && G_CorpsePushable(gripEnt))
	{// a gripped body (Jace 2026-11-04)
		WP_ForceArcRelease(self); // (DH 2026-12-04: the level 3 arc's others go when the one they were caught with dies -
		// they floated stiff until he let go: the arc is held only on the living path below)
		DoGripCorpse(self, gripEnt, forcePower);
		return;
	}

	const qboolean scripted = self->client->forcePowersForced & 1 << FP_GRIP ? qtrue : qfalse; // (2026-12-22) see ForceGrip;
	// the script lets go: no squeeze and no end after 4 s for these (as SP: the student held up in kor1 until somebody comes)

	if (!gripEnt || !gripEnt->client || !gripEnt->inuse || gripEnt->health < 1 || !scripted && !ForcePowerUsableOn(
		self, gripEnt, FP_GRIP))
	{
		WP_ForcePowerStop(self, forcePower);
		self->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;

		if (gripEnt && gripEnt->client && gripEnt->inuse)
		{
			gripEnt->client->ps.forceGripChangeMovetype = PM_NORMAL;
		}
		return;
	}

	VectorSubtract(gripEnt->client->ps.origin, self->client->ps.origin, a);

	trap->Trace(&tr, self->client->ps.origin, NULL, NULL, gripEnt->client->ps.origin, self->s.number, MASK_PLAYERSOLID,
		qfalse, 0, 0);

	int grip_level = scripted ? -1 : wp_absorb_conversion(gripEnt, gripEnt->client->ps.fd.forcePowerLevel[FP_ABSORB], FP_GRIP,
		self->client->ps.fd.forcePowerLevel[FP_GRIP],
		forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_GRIP]][FP_GRIP]);

	if (grip_level == -1)
	{
		grip_level = self->client->ps.fd.forcePowerLevel[FP_GRIP];
	}

	if (!grip_level)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}

	if (VectorLength(a) > MAX_GRIP_DISTANCE)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}

	if (!InFront(gripEnt->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.9f) &&
		grip_level < FORCE_LEVEL_3)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}

	if (tr.fraction != 1.0f &&
		tr.entityNum != gripEnt->s.number /*&&
		gripLevel < FORCE_LEVEL_3*/)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}

	const qboolean crush = G_ForceCrushing(gripEnt); // (2026-12-23) a droid is not choked, its limbs give way

	if (self->client->ps.fd.forcePowerDebounce[FP_GRIP] < level.time)
	{
		//2 damage per second while choking, resulting in 10 damage total (not including The Squeeze<tm>)
		self->client->ps.fd.forcePowerDebounce[FP_GRIP] = level.time + 1000;
		gripEnt->client->ps.fd.forceGripBeingGripped = level.time + 1000; // (2026-12-22: before the first damage. NPC_Pain
		// asks for it, so an NPC flinched for a second before he reached for his throat; in SP he does that at once)
		if (!crush)
		{
			G_Damage(gripEnt, self, self, NULL, NULL, 2, DAMAGE_NO_ARMOR, MOD_FORCE_DARK);
		}
		WP_ForceArcDamage(self, 2, qfalse); // the level 3 arc's others: the same
	}

	Jetpack_Off(gripEnt); //make sure the guy being gripped has his jetpack off.

	if (Boba_Flying(gripEnt))
	{
		Boba_FlyStop(gripEnt);
	}

	if (crush && !G_ForceCrushThink(self, gripEnt, grip_level))
	{
		gripEnt->client->ps.fd.forceGripBeingGripped = 0;
		WP_ForcePowerStop(self, forcePower); // a wreck: it drops
		return;
	}

	if (grip_level == FORCE_LEVEL_1)
	{
		gripEnt->client->ps.fd.forceGripBeingGripped = level.time + 1000;

		if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 5000)
		{
			WP_ForcePowerStop(self, forcePower);
		}
		else if (!crush && gripEnt->NPC && gripEnt->health > 0 && gripEnt->client->NPC_class != CLASS_VEHICLE
			&& (gripEnt->client->ps.weapon != WP_SABER || gripEnt->client->ps.saberHolstered)) // (his blade goes out first)
		{
			// (2026-12-23) as SP, an NPC held with both feet on the ground reaches for his throat, on the torso only. Not a
			// player: the pose would take his weapon out of his hands as long as he is held.
			gripEnt->client->ps.forceHandExtend = HANDEXTEND_CHOKE;
			gripEnt->client->ps.forceHandExtendTime = level.time + 200;
		}
		return;
	}

	if (grip_level == FORCE_LEVEL_2)
	{
		gripEnt->client->ps.fd.forceGripBeingGripped = level.time + 1000;

		if (gripEnt->client->ps.forceGripMoveInterval < level.time)
		{
			gripEnt->client->ps.velocity[2] = 30;

			gripEnt->client->ps.forceGripMoveInterval = level.time + 300;
			//only update velocity every 300ms, so as to avoid heavy bandwidth usage
		}

		gripEnt->client->ps.otherKiller = self->s.number;
		gripEnt->client->ps.otherKillerTime = level.time + 5000;
		gripEnt->client->ps.otherKillerDebounceTime = level.time + 100;
		gripEnt->client->otherKillerMOD = MOD_UNKNOWN;
		gripEnt->client->otherKillerVehWeapon = 0;
		gripEnt->client->otherKillerWeaponType = WP_NONE;

		gripEnt->client->ps.forceGripChangeMovetype = PM_FLOAT;

		if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 3000 && !self->client->ps.fd.
			forceGripDamageDebounceTime)
		{
			//if we managed to lift him into the air for 2 seconds, give him a crack
			self->client->ps.fd.forceGripDamageDebounceTime = 1;
			if (crush)
			{
				return;
			}
			G_Damage(gripEnt, self, self, NULL, NULL, 20, DAMAGE_NO_ARMOR, MOD_FORCE_DARK);

			//Must play custom sounds on the actual entity. Don't use G_Sound (it creates a temp entity for the sound)
			G_EntitySound(gripEnt, CHAN_VOICE, G_SoundIndex(va("*choke%d.wav", Q_irand(1, 3))));

			gripEnt->client->ps.forceHandExtend = HANDEXTEND_CHOKE;
			gripEnt->client->ps.forceHandExtendTime = level.time + 2000;

			if (gripEnt->client->ps.fd.forcePowersActive & 1 << FP_GRIP)
			{
				//choking, so don't let him keep gripping himself
				WP_ForcePowerStop(gripEnt, FP_GRIP);
			}
		}
		else if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 4000)
		{
			WP_ForcePowerStop(self, forcePower);
		}
		return;
	}

	if (grip_level == FORCE_LEVEL_3)
	{
		gripEnt->client->ps.fd.forceGripBeingGripped = level.time + 1000;
		WP_ForceArcHold(self, FP_GRIP); // the level 3 arc's others

		gripEnt->client->ps.otherKiller = self->s.number;
		gripEnt->client->ps.otherKillerTime = level.time + 5000;
		gripEnt->client->ps.otherKillerDebounceTime = level.time + 100;
		gripEnt->client->otherKillerMOD = MOD_UNKNOWN;
		gripEnt->client->otherKillerVehWeapon = 0;
		gripEnt->client->otherKillerWeaponType = WP_NONE;

		gripEnt->client->ps.forceGripChangeMovetype = PM_FLOAT;

		if (gripEnt->client->ps.forceGripMoveInterval < level.time)
		{
			vec3_t nvel = { 0 };
			vec3_t start_o = { 0 };
			vec3_t fwd_o = { 0 };
			vec3_t fwd = { 0 };

			VectorCopy(gripEnt->client->ps.origin, start_o);
			AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
			fwd_o[0] = self->client->ps.origin[0] + fwd[0] * 128;
			fwd_o[1] = self->client->ps.origin[1] + fwd[1] * 128;
			fwd_o[2] = self->client->ps.origin[2] + fwd[2] * 128;
			fwd_o[2] += 16;
			VectorSubtract(fwd_o, start_o, nvel);

			const float nv_len = VectorLength(nvel);

			if (nv_len < 16)
			{
				//within x units of desired spot
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 8;
				gripEnt->client->ps.velocity[1] = nvel[1] * 8;
				gripEnt->client->ps.velocity[2] = nvel[2] * 8;
			}
			else if (nv_len < 64)
			{
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 128;
				gripEnt->client->ps.velocity[1] = nvel[1] * 128;
				gripEnt->client->ps.velocity[2] = nvel[2] * 128;
			}
			else if (nv_len < 128)
			{
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 256;
				gripEnt->client->ps.velocity[1] = nvel[1] * 256;
				gripEnt->client->ps.velocity[2] = nvel[2] * 256;
			}
			else if (nv_len < 200)
			{
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 512;
				gripEnt->client->ps.velocity[1] = nvel[1] * 512;
				gripEnt->client->ps.velocity[2] = nvel[2] * 512;
			}
			else
			{
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 700;
				gripEnt->client->ps.velocity[1] = nvel[1] * 700;
				gripEnt->client->ps.velocity[2] = nvel[2] * 700;
			}

			gripEnt->client->ps.forceGripMoveInterval = level.time + 300;
			//only update velocity every 300ms, so as to avoid heavy bandwidth usage
		}

		if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 3000 && !self->client->ps.fd.
			forceGripDamageDebounceTime)
		{
			//if we managed to lift him into the air for 2 seconds, give him a crack
			self->client->ps.fd.forceGripDamageDebounceTime = 1;
			WP_ForceArcDamage(self, 40, qtrue); // the level 3 arc's others: the same squeeze
			if (crush)
			{
				return;
			}
			G_Damage(gripEnt, self, self, NULL, NULL, 40, DAMAGE_NO_ARMOR, MOD_FORCE_DARK);

			//Must play custom sounds on the actual entity. Don't use G_Sound (it creates a temp entity for the sound)
			G_EntitySound(gripEnt, CHAN_VOICE, G_SoundIndex(va("*choke%d.wav", Q_irand(1, 3))));

			gripEnt->client->ps.forceHandExtend = HANDEXTEND_CHOKE;
			gripEnt->client->ps.forceHandExtendTime = level.time + 2000;

			if (gripEnt->client->ps.fd.forcePowersActive & 1 << FP_GRIP)
			{
				//choking, so don't let him keep gripping himself
				WP_ForcePowerStop(gripEnt, FP_GRIP);
			}
		}
		else if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 4000)
		{
			WP_ForcePowerStop(self, forcePower);
		}
	}
}

static qboolean G_IsMindTricked(const forcedata_t* fd, const int client)
{
	int checkIn = 0;
	int sub = 0;

	if (!fd)
	{
		return qfalse;
	}

	const int trickIndex1 = fd->forceMindtrickTargetIndex;
	const int trickIndex2 = fd->forceMindtrickTargetIndex2;
	const int trickIndex3 = fd->forceMindtrickTargetIndex3;
	const int trickIndex4 = fd->forceMindtrickTargetIndex4;

	if (client > 47)
	{
		checkIn = trickIndex4;
		sub = 48;
	}
	else if (client > 31)
	{
		checkIn = trickIndex3;
		sub = 32;
	}
	else if (client > 15)
	{
		checkIn = trickIndex2;
		sub = 16;
	}
	else
	{
		checkIn = trickIndex1;
	}

	if (checkIn & (1 << (client - sub)))
	{
		return qtrue;
	}

	return qfalse;
}

static void RemoveTrickedEnt(forcedata_t* fd, const int client)
{
	if (!fd)
	{
		return;
	}

	if (client > 47)
	{
		fd->forceMindtrickTargetIndex4 &= ~(1 << (client - 48));
	}
	else if (client > 31)
	{
		fd->forceMindtrickTargetIndex3 &= ~(1 << (client - 32));
	}
	else if (client > 15)
	{
		fd->forceMindtrickTargetIndex2 &= ~(1 << (client - 16));
	}
	else
	{
		fd->forceMindtrickTargetIndex &= ~(1 << client);
	}
}

extern int g_LastFrameTime;
extern int g_TimeSinceLastFrame;

static void WP_UpdateMindtrickEnts(gentity_t* self)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		if (G_IsMindTricked(&self->client->ps.fd, i))
		{
			const gentity_t* ent = &g_entities[i];

			if (!ent || !ent->client || !ent->inuse || ent->health < 1 ||
				ent->client->ps.fd.forcePowersActive & 1 << FP_SEE)
			{
				RemoveTrickedEnt(&self->client->ps.fd, i);
			}
			else if (level.time - self->client->dangerTime < g_TimeSinceLastFrame * 4)
			{
				//Untrick this entity if the tricker (self) fires while in his fov
				if (trap->InPVS(ent->client->ps.origin, self->client->ps.origin) &&
					org_visible(ent->client->ps.origin, self->client->ps.origin, ent->s.number))
				{
					RemoveTrickedEnt(&self->client->ps.fd, i);
				}
			}
			else if (BG_HasYsalamiri(level.gametype, &ent->client->ps))
			{
				RemoveTrickedEnt(&self->client->ps.fd, i);
			}
		}

		i++;
	}

	if (!self->client->ps.fd.forceMindtrickTargetIndex &&
		!self->client->ps.fd.forceMindtrickTargetIndex2 &&
		!self->client->ps.fd.forceMindtrickTargetIndex3 &&
		!self->client->ps.fd.forceMindtrickTargetIndex4)
	{
		//everyone who we had tricked is no longer tricked, so stop the power
		WP_ForcePowerStop(self, FP_TELEPATHY);
	}
	else if (self->client->ps.powerups[PW_REDFLAG] ||
		self->client->ps.powerups[PW_BLUEFLAG])
	{
		WP_ForcePowerStop(self, FP_TELEPATHY);
	}
}

#define FORCE_DEBOUNCE_TIME 50 // sv_fps 20 = 50msec frametime, basejka balance/timing

// Force lightning drain (DH 2026-11-02): held lightning used to cost forcePowerNeeded (2 / 5 / 8 points at level 1 / 2
// / 3) every 50 ms, up to 160 points a second. g_lightningDrainRate = force points a second while lightning is held
// (default 8, every level); 0 = the old cost.
static void WP_LightningDrainMP(gentity_t* self, const forcePowers_t forcePower)
{
	static float drain_acc[MAX_GENTITIES];
	const int num = self->s.number;
	int drain = 0;

	if (g_lightningDrainRate.value <= 0.0f || num < 0 || num >= MAX_GENTITIES)
	{
		WP_ForcePowerDrain(&self->client->ps, forcePower, 0);
		return;
	}
	drain_acc[num] += g_lightningDrainRate.value * (float)FORCE_DEBOUNCE_TIME / 1000.0f;
	drain = (int)drain_acc[num];
	if (drain > 0)
	{
		drain_acc[num] -= (float)drain;
		WP_ForcePowerDrain(&self->client->ps, forcePower, drain);
	}
}

static int FlamethrowerDebounceTime = 0;
#define FLAMETHROWERDEBOUNCE		50

static void wp_force_power_run(gentity_t* self, const forcePowers_t forcePower, const usercmd_t* cmd)
{

	switch ((int)forcePower)
	{
	case FP_HEAL:
		if (self->client->ps.fd.forcePowerLevel[FP_HEAL] == FORCE_LEVEL_1)
		{
			if (self->client->ps.velocity[0] || self->client->ps.velocity[1] || self->client->ps.velocity[2])
			{
				WP_ForcePowerStop(self, forcePower);
				break;
			}
		}

		if (self->health < 1 || self->client->ps.stats[STAT_HEALTH] < 1)
		{
			WP_ForcePowerStop(self, forcePower);
			break;
		}

		if (self->client->ps.fd.forceHealTime > level.time)
		{
			break;
		}
		if (self->health > self->client->ps.stats[STAT_MAX_HEALTH])
		{
			//rww - we might start out over max_health and we don't want force heal taking us down to 100 or whatever max_health is
			WP_ForcePowerStop(self, forcePower);
			break;
		}
		self->client->ps.fd.forceHealTime = level.time + 1000;
		self->health++;
		self->client->ps.fd.forceHealAmount++;

		if (self->health > self->client->ps.stats[STAT_MAX_HEALTH]) // Past max health
		{
			self->health = self->client->ps.stats[STAT_MAX_HEALTH];
			WP_ForcePowerStop(self, forcePower);
		}

		if (self->client->ps.fd.forcePowerLevel[FP_HEAL] == FORCE_LEVEL_1 && self->client->ps.fd.forceHealAmount >= 25
			||
			self->client->ps.fd.forcePowerLevel[FP_HEAL] == FORCE_LEVEL_2 && self->client->ps.fd.forceHealAmount >=
			33)
		{
			WP_ForcePowerStop(self, forcePower);
		}
		break;
	case FP_SPEED:
		//This is handled in PM_WalkMove and PM_StepSlideMove
		if (self->client->holdingObjectiveItem >= MAX_CLIENTS
			&& self->client->holdingObjectiveItem < ENTITYNUM_WORLD)
		{
			if (g_entities[self->client->holdingObjectiveItem].genericValue15)
			{
				//disables force powers
				WP_ForcePowerStop(self, forcePower);
			}
		}
		break;
	case FP_GRIP:
		if (self->client->ps.forceHandExtend != HANDEXTEND_FORCE_HOLD)
		{
			WP_ForcePowerStop(self, FP_GRIP);
			break;
		}

		if (self->client->ps.fd.forcePowerDebounce[FP_PULL] < level.time)
		{
			//This is sort of not ideal. Using the debounce value reserved for pull for this because pull doesn't need it.
			WP_ForcePowerDrain(&self->client->ps, forcePower, 1);
			self->client->ps.fd.forcePowerDebounce[FP_PULL] = level.time + 100;
		}

		if (self->client->ps.fd.forcePower < 1)
		{
			WP_ForcePowerStop(self, FP_GRIP);
			break;
		}

		DoGripAction(self, forcePower);
		break;
	case FP_LEVITATION:
		if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !self->client->ps.fd.forceJumpZStart ||
			PM_InLedgeMove(self->client->ps.legsAnim) || PM_InWallHoldMove(self->client->ps.legsAnim))
		{
			//done with jump
			WP_ForcePowerStop(self, forcePower);
		}
		break;
	case FP_RAGE:
		if (self->health < 1)
		{
			WP_ForcePowerStop(self, forcePower);
			break;
		}
		if (self->client->ps.forceRageDrainTime < level.time)
		{
			int addTime = 400;

			self->health -= 2;

			if (self->client->ps.fd.forcePowerLevel[FP_RAGE] == FORCE_LEVEL_1)
			{
				addTime = 150;
			}
			else if (self->client->ps.fd.forcePowerLevel[FP_RAGE] == FORCE_LEVEL_2)
			{
				addTime = 300;
			}
			else if (self->client->ps.fd.forcePowerLevel[FP_RAGE] == FORCE_LEVEL_3)
			{
				addTime = 450;
			}
			self->client->ps.forceRageDrainTime = level.time + addTime;
		}

		if (self->health < 1)
		{
			self->health = 1;
			WP_ForcePowerStop(self, forcePower);
		}

		self->client->ps.stats[STAT_HEALTH] = self->health;

		break;
	case FP_DRAIN:
		if (self->client->ps.forceHandExtend != HANDEXTEND_FORCE_HOLD)
		{
			WP_ForcePowerStop(self, forcePower);
			break;
		}

		if (self->client->ps.fd.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_1)
		{
			//higher than level 1
			if (cmd->buttons & BUTTON_FORCE_DRAIN || cmd->buttons & BUTTON_FORCEPOWER && self->client->ps.fd.
				forcePowerSelected == FP_DRAIN)
			{
				//holding it keeps it going
				self->client->ps.fd.forcePowerDuration[FP_DRAIN] = level.time + 500;
			}
		}
		// OVERRIDEFIXME
		if (!WP_ForcePowerAvailable(self, forcePower, 0) || self->client->ps.fd.forcePowerDuration[FP_DRAIN] < level.
			time ||
			self->client->ps.fd.forcePower < 25)
		{
			WP_ForcePowerStop(self, forcePower);
		}
		else
		{
			// Never catch up more than one shot. The debounce is only kept current while WP_ForcePowersUpdate runs to
			// the end with the power off; after it returned early for a while (bot not allowed force, grip, Boba
			// wrist laser...) with the power on, this loop fired every missed 50 ms shot in one frame - a 31-bot MP
			// match spawned ~3,900 temp entities (stun / effect / sound events) at once: "G_Spawn: no free entities".
			if (self->client->force.drainDebounce < level.time - FORCE_DEBOUNCE_TIME * 2)
			{
				self->client->force.drainDebounce = level.time - FORCE_DEBOUNCE_TIME;
			}
			while (self->client->force.drainDebounce < level.time)
			{
				ForceShootDrain(self);
				self->client->force.drainDebounce += FORCE_DEBOUNCE_TIME;
			}

			if (self->client->ps.fd.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_2)
			{
				ForceShootDestruction(self);
			}
		}
		break;
	case FP_LIGHTNING:
		if (!in_camera && self->client->ps.forceHandExtend != HANDEXTEND_FORCE_HOLD)
		{
			//Animation for hand extend doesn't end with hand out, so we have to limit lightning intervals by animation intervals (once hand starts to go in in animation, lightning should stop)
			WP_ForcePowerStop(self, forcePower);
			break;
		}

		if (self->client->ps.fd.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
		{
			//higher than level 1
			if (cmd->buttons & BUTTON_FORCE_LIGHTNING || cmd->buttons & BUTTON_FORCEPOWER && self->client->ps.fd.
				forcePowerSelected == FP_LIGHTNING)
			{
				//holding it keeps it going
				self->client->ps.fd.forcePowerDuration[FP_LIGHTNING] = level.time + 500;
			}
		}

		// as SP it runs until the force is used up (SP's WP_ForcePowerAvailable: below the power's cost, 1); it stopped
		// below 25 here (Raven's MP rule). WP_ForcePowerAvailable can't end it in MP: a running power always counts as
		// available (DH 2026-12-12: like SP in all MP modes)
		if (!WP_ForcePowerAvailable(self, forcePower, 0)
			|| self->client->ps.fd.forcePower < forcePowerNeeded[self->client->ps.fd.forcePowerLevel[forcePower]][forcePower])
		{
			WP_ForcePowerStop(self, forcePower);
		}
		else
		{
			// never catch up more than one shot (see FP_DRAIN above)
			if (self->client->force.lightningDebounce < level.time - FORCE_DEBOUNCE_TIME * 2)
			{
				self->client->force.lightningDebounce = level.time - FORCE_DEBOUNCE_TIME;
			}
			while (self->client->force.lightningDebounce < level.time)
			{
				force_shoot_lightning(self);
				WP_LightningDrainMP(self, forcePower);

				self->client->force.lightningDebounce += FORCE_DEBOUNCE_TIME;
			}
		}
		break;
	case FP_TELEPATHY:
		if (self->client->holdingObjectiveItem >= MAX_CLIENTS
			&& self->client->holdingObjectiveItem < ENTITYNUM_WORLD
			&& g_entities[self->client->holdingObjectiveItem].genericValue15)
		{
			//if force hindered can't mindtrick whilst carrying a siege item
			WP_ForcePowerStop(self, FP_TELEPATHY);
		}
		else
		{
			WP_UpdateMindtrickEnts(self);
		}
		break;
	case FP_SABER_OFFENSE:
		break;
	case FP_SABER_DEFENSE:
		break;
	case FP_SABERTHROW:
		break;
	case FP_PROTECT:
		if (self->client->ps.fd.forcePowerDebounce[forcePower] < level.time)
		{
			WP_ForcePowerDrain(&self->client->ps, forcePower, 1);
			if (self->client->ps.fd.forcePower < 1)
			{
				WP_ForcePowerStop(self, forcePower);
			}

			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 300;
		}
		break;
	case FP_ABSORB:
		if (self->client->ps.fd.forcePowerDebounce[forcePower] < level.time)
		{
			WP_ForcePowerDrain(&self->client->ps, forcePower, 1);
			if (self->client->ps.fd.forcePower < 1)
			{
				WP_ForcePowerStop(self, forcePower);
			}

			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 600;
		}
		break;
	case FP_GRASP:
	case FP_REPULSE:
	case FP_DEADLYSIGHT:
		SJE_SPPowerRun(self, forcePower, cmd);
		break;
	default:
		break;
	}
}

static int WP_DoSpecificPower(gentity_t* self, const usercmd_t* ucmd, const forcePowers_t forcepower)
{
	int powerSucceeded = 1;

	// OVERRIDEFIXME
	if (!WP_ForcePowerAvailable(self, forcepower, 0))
	{
		return 0;
	}

	switch (forcepower)
	{
	case FP_HEAL:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceHeal(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_LEVITATION:
		//if leave the ground by some other means, cancel the force jump so we don't suddenly jump when we land.

		if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			self->client->ps.fd.forceJumpCharge = 0;
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
			//This only happens if the groundEntityNum == ENTITYNUM_NONE when the button is actually released
		}
		else
		{
			//still on ground, so jump
			ForceJump(self, ucmd);
		}
		break;
	case FP_SPEED:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceSpeed(self, 0);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_GRIP:
		if (self->client->ps.fd.forceGripentity_num == ENTITYNUM_NONE)
		{
			ForceGrip(self);
		}

		if (self->client->ps.fd.forceGripentity_num != ENTITYNUM_NONE)
		{
			if (!(self->client->ps.fd.forcePowersActive & 1 << FP_GRIP))
			{
				WP_ForcePowerStart(self, FP_GRIP, 0);
				WP_ForcePowerDrain(&self->client->ps, FP_GRIP, GRIP_DRAIN_AMOUNT);
			}
		}
		else
		{
			powerSucceeded = 0;
		}
		break;
	case FP_LIGHTNING:
		ForceLightning(self);
		break;
	case FP_PUSH:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease && !(self->r.svFlags & SVF_BOT))
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceThrow(self, qfalse);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_PULL:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceThrow(self, qtrue);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_TELEPATHY:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceTelepathy(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_RAGE:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceRage(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_PROTECT:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceProtect(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_ABSORB:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceAbsorb(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_TEAM_HEAL:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceTeamHeal(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_TEAM_FORCE:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceTeamForceReplenish(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_DRAIN:
		ForceDrain(self);
		break;
	case FP_SEE:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceSeeing(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_GRASP:
		// held: catch someone, then hold him while the key is held (SJE_GraspRun)
		if (!(self->client->ps.fd.forcePowersActive & 1 << FP_GRASP))
		{
			ForceGrasp(self);
		}
		if (!self->client->graspEntityNum)
		{
			powerSucceeded = 0;
		}
		break;
	case FP_REPULSE:
		// held: charge while the key is held, push on release (SJE_RepulseRun / SJE_SPPowerStop)
		if (!(self->client->ps.fd.forcePowersActive & 1 << FP_REPULSE))
		{
			if (self->client->ps.fd.forceButtonNeedRelease)
			{
				powerSucceeded = 0;
				break;
			}
			ForceRepulse(self);
			self->client->ps.fd.forceButtonNeedRelease = 1;
		}
		break;
	case FP_STASIS:
	case FP_DESTRUCTION:
	case FP_LIGHTNING_STRIKE:
	case FP_FEAR:
	case FP_DEADLYSIGHT:
	case FP_BLAST:
	case FP_INSANITY:
	case FP_BLINDING:
	case FP_DARK_STASIS:
	case FP_PROJECTION:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		switch ((int)forcepower)
		{
		case FP_STASIS:
			ForceStasis(self);
			break;
		case FP_DESTRUCTION:
			ForceDestruction(self);
			break;
		case FP_LIGHTNING_STRIKE:
			ForceLightningStrike(self);
			break;
		case FP_FEAR:
			ForceFear(self);
			break;
		case FP_DEADLYSIGHT:
			if (!(self->client->ps.fd.forcePowersActive & 1 << FP_DEADLYSIGHT))
			{
				ForceDeadlySight(self);
			}
			break;
		case FP_BLAST:
			ForceBlast(self);
			break;
		case FP_INSANITY:
			ForceInsanity(self);
			break;
		case FP_DARK_STASIS:
			ForceDarkStasis(self);
			break;
		case FP_PROJECTION:
			ForceProjection(self);
			break;
		default:
			ForceBlinding(self);
			break;
		}
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_SABER_OFFENSE:
		break;
	case FP_SABER_DEFENSE:
		break;
	case FP_SABERTHROW:
		break;
	default:
		break;
	}

	return powerSucceeded;
}

static void FindGenericEnemyIndex(const gentity_t* self)
{
	//Find another client that would be considered a threat.
	int i = 0;
	const gentity_t* besten = NULL;
	float blen = 99999999.9f;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && ent->s.number != self->s.number && ent->health > 0 && !OnSameTeam(self, ent) && ent->
			client->ps.pm_type != PM_INTERMISSION && ent->client->ps.pm_type != PM_SPECTATOR)
		{
			vec3_t a = { 0 };
			VectorSubtract(ent->client->ps.origin, self->client->ps.origin, a);
			const float tlen = VectorLength(a);

			if (tlen < blen &&
				InFront(ent->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.8f) &&
				org_visible(self->client->ps.origin, ent->client->ps.origin, self->s.number))
			{
				blen = tlen;
				besten = ent;
			}
		}

		i++;
	}

	if (!besten)
	{
		return;
	}

	self->client->ps.genericEnemyIndex = besten->s.number;
}

static void SeekerDroneUpdate(gentity_t* self)
{
	vec3_t org = { 0 }, elevated = { 0 }, dir = { 0 }, a = { 0 };
	float angle = 0.0f;
	trace_t tr = { 0 };

	if (!(self->client->ps.eFlags & EF_SEEKERDRONE))
	{
		self->client->ps.genericEnemyIndex = -1;
		return;
	}

	if (self->health < 1)
	{
		VectorCopy(self->client->ps.origin, elevated);
		elevated[2] += 40;

		/* Use floating point mod to avoid integer truncation from level.time/12 & 255 */
		angle = fmodf((float)level.time / 12.0f, 256.0f) * (M_PI * 2.0f) / 255.0f; //magical numbers make magic happen
		dir[0] = cos(angle) * 20;
		dir[1] = sin(angle) * 20;
		dir[2] = cos(angle) * 5;
		VectorAdd(elevated, dir, org);

		a[ROLL] = 0;
		a[YAW] = 0;
		a[PITCH] = 1;

		G_PlayEffect(EFFECT_SPARK_EXPLOSION, org, a);

		self->client->ps.eFlags &= ~EF_SEEKERDRONE;
		self->client->ps.genericEnemyIndex = -1;

		return;
	}

	if (self->client->ps.droneExistTime >= level.time &&
		self->client->ps.droneExistTime < level.time + 5000)
	{
		self->client->ps.genericEnemyIndex = 1024 + self->client->ps.droneExistTime;
		if (self->client->ps.droneFireTime < level.time)
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/laser_trap/warning.wav"));
			self->client->ps.droneFireTime = level.time + 100;
		}
		return;
	}
	if (self->client->ps.droneExistTime < level.time)
	{
		VectorCopy(self->client->ps.origin, elevated);
		elevated[2] += 40;

		float prefig = (self->client->ps.droneExistTime - level.time) / 80;

		if (prefig > 55)
		{
			prefig = 55;
		}
		else if (prefig < 1)
		{
			prefig = 1;
		}

		elevated[2] -= 55 - prefig;

		/* Use floating point mod to avoid integer truncation from level.time/12 & 255 */
		angle = fmodf((float)level.time / 12.0f, 256.0f) * (M_PI * 2.0f) / 255.0f; //magical numbers make magic happen
		dir[0] = cos(angle) * 20;
		dir[1] = sin(angle) * 20;
		dir[2] = cos(angle) * 5;
		VectorAdd(elevated, dir, org);

		a[ROLL] = 0;
		a[YAW] = 0;
		a[PITCH] = 1;

		G_PlayEffect(EFFECT_SPARK_EXPLOSION, org, a);

		self->client->ps.eFlags &= ~EF_SEEKERDRONE;
		self->client->ps.genericEnemyIndex = -1;

		return;
	}

	if (self->client->ps.genericEnemyIndex == -1)
	{
		self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
	}

	if (self->client->ps.genericEnemyIndex == ENTITYNUM_NONE || self->client->ps.genericEnemyIndex == -1)
	{
		FindGenericEnemyIndex(self);
	}

	if (self->client->ps.genericEnemyIndex != ENTITYNUM_NONE && self->client->ps.genericEnemyIndex != -1)
	{
		gentity_t* en = &g_entities[self->client->ps.genericEnemyIndex];

		VectorCopy(self->client->ps.origin, elevated);
		elevated[2] += 40;

		/* Use floating point mod to avoid integer truncation from level.time/12 & 255 */
		angle = fmodf((float)level.time / 12.0f, 256.0f) * (M_PI * 2.0f) / 255.0f; //magical numbers make magic happen
		dir[0] = cos(angle) * 20;
		dir[1] = sin(angle) * 20;
		dir[2] = cos(angle) * 5;
		VectorAdd(elevated, dir, org);

		//org is now where the thing should be client-side because it uses the same time-based offset
		if (self->client->ps.droneFireTime < level.time)
		{
			trap->Trace(&tr, org, NULL, NULL, en->client->ps.origin, -1, MASK_SOLID, qfalse, 0, 0);

			if (tr.fraction == 1 && !tr.startsolid && !tr.allsolid)
			{
				vec3_t endir = { 0 };
				VectorSubtract(en->client->ps.origin, org, endir);
				VectorNormalize(endir);

				WP_FireGenericBlasterMissile(self, org, endir, 0, 15, 2000, MOD_BLASTER);
				G_SoundAtLoc(org, CHAN_WEAPON, G_SoundIndex("sound/weapons/bryar/fire.wav"));

				self->client->ps.droneFireTime = level.time + Q_irand(400, 700);
			}
		}

		if (!en || !en->client)
		{
			self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
		}
		else if (en->s.number == self->s.number)
		{
			self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
		}
		else if (en->health < 1)
		{
			self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
		}
		else if (OnSameTeam(self, en))
		{
			self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
		}
		else
		{
			if (!InFront(en->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.8f))
			{
				self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
			}
			else if (!org_visible(self->client->ps.origin, en->client->ps.origin, self->s.number))
			{
				self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
			}
		}
	}
}

static void HolocronUpdate(gentity_t* self)
{
	//keep holocron status updated in holocron mode
	int i = 0;
	int noHRank = 0;

	if (noHRank < FORCE_LEVEL_0)
	{
		noHRank = FORCE_LEVEL_0;
	}
	if (noHRank > FORCE_LEVEL_3)
	{
		noHRank = FORCE_LEVEL_3;
	}

	trap->Cvar_Update(&g_maxHolocronCarry);

	while (i < NUM_FORCE_POWERS)
	{
		if (self->client->ps.holocronsCarried[i])
		{
			//carrying it, make sure we have the power
			self->client->ps.holocronBits |= 1 << i;
			self->client->ps.fd.forcePowersKnown |= 1 << i;
			self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_3;
		}
		else
		{
			//otherwise, make sure the power is cleared from us
			self->client->ps.fd.forcePowerLevel[i] = 0;
			if (self->client->ps.holocronBits & 1 << i)
			{
				self->client->ps.holocronBits -= 1 << i;
			}

			if (self->client->ps.fd.forcePowersKnown & 1 << i && i != FP_LEVITATION && i != FP_SABER_OFFENSE)
			{
				self->client->ps.fd.forcePowersKnown -= 1 << i;
			}

			if (self->client->ps.fd.forcePowersActive & 1 << i && i != FP_LEVITATION && i != FP_SABER_OFFENSE)
			{
				WP_ForcePowerStop(self, i);
			}

			if (i == FP_LEVITATION)
			{
				if (noHRank >= FORCE_LEVEL_1)
				{
					self->client->ps.fd.forcePowerLevel[i] = noHRank;
				}
				else
				{
					self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_1;
				}
			}
			else if (i == FP_SABER_OFFENSE)
			{
				self->client->ps.fd.forcePowersKnown |= 1 << i;

				if (noHRank >= FORCE_LEVEL_1)
				{
					self->client->ps.fd.forcePowerLevel[i] = noHRank;
				}
				else
				{
					self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_1;
				}

				//make sure that the player's saber stance is reset so they can't continue to use that stance when they don't have the skill for it anymore.
				if (self->client->saber[0].model[0] && self->client->saber[1].model[0])
				{
					//dual
					self->client->ps.fd.saber_anim_levelBase = self->client->ps.fd.saberAnimLevel = self->client->ps.fd.
						saberDrawAnimLevel = SS_DUAL;
				}
				else if (self->client->saber[0].saberFlags & SFL_TWO_HANDED)
				{
					//staff
					self->client->ps.fd.saberAnimLevel = self->client->ps.fd.saberDrawAnimLevel = SS_STAFF;
				}
				else
				{
					self->client->ps.fd.saber_anim_levelBase = self->client->ps.fd.saberAnimLevel = self->client->ps.fd.
						saberDrawAnimLevel = SS_MEDIUM;
				}
			}
			else
			{
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_0;
			}
		}

		i++;
	}

	if (HasSetSaberOnly())
	{
		//if saberonly, we get these powers no matter what (still need the holocrons for level 3)
		if (self->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] < FORCE_LEVEL_1)
		{
			self->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] = FORCE_LEVEL_1;
		}
		if (self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
		{
			self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = FORCE_LEVEL_1;
		}
	}
}

static void HolocronUpdate_GiftMode(gentity_t* self)
{
	int i = 0;

	if (!self || !self->client)
	{
		return;
	}

	// Enforce g_maxHolocronGift
	trap->Cvar_Update(&g_maxHolocronGift);

	int carrying = 0;
	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (self->client->ps.holocronsCarried[i])
		{
			carrying++;
		}
	}

	// If carrying too many, drop lowest index
	if (g_maxHolocronGift.integer && carrying > g_maxHolocronGift.integer)
	{
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (self->client->ps.holocronsCarried[i])
			{
				// Drop this holocron
				self->client->ps.holocronsCarried[i] = 0;
				// Power cleanup will be handled below via holocronBits
				break;
			}
		}
	}

	// Update powers based on carried holocrons, without touching base powers
	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		const qboolean carryingHolocron = (self->client->ps.holocronsCarried[i] != 0);
		const qboolean alreadyKnown = ((self->client->ps.fd.forcePowersKnown & (1 << i)) != 0);
		const qboolean holoFlag = ((self->client->ps.holocronBits & (1 << i)) != 0);

		if (carryingHolocron)
		{
			// If we didn't know this power before, mark it as holocron‑only
			if (!alreadyKnown)
			{
				self->client->ps.holocronBits |= (1 << i);
				self->client->ps.fd.forcePowersKnown |= (1 << i);
			}

			// Boost to at least level 3 (or leave higher if something else set it)
			if (self->client->ps.fd.forcePowerLevel[i] < FORCE_LEVEL_3)
			{
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_3;
			}
		}
		else
		{
			// Not carrying a holocron of this type
			if (holoFlag)
			{
				// This power existed *only* because of a holocron → remove it
				self->client->ps.holocronBits &= ~(1 << i);
				self->client->ps.fd.forcePowersKnown &= ~(1 << i);
				self->client->ps.fd.forcePowersActive &= ~(1 << i);
				self->client->ps.fd.forcePowerLevel[i] = 0;
			}
			// If holoFlag is not set, this power came from the base config → leave it alone
		}
	}
}

static void JediMasterUpdate(gentity_t* self)
{
	//keep jedi master status updated for JM gametype
	int i = 0;

	trap->Cvar_Update(&g_maxHolocronCarry);

	trap->Cvar_Update(&g_maxHolocronGift);

	while (i < NUM_FORCE_POWERS)
	{
		if (self->client->ps.isJediMaster)
		{
			self->client->ps.fd.forcePowersKnown |= 1 << i;
			self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_3;

			if (i == FP_TEAM_HEAL || i == FP_TEAM_FORCE ||
				i == FP_DRAIN || i == FP_ABSORB)
			{
				//team powers are useless in JM, absorb is too because no one else has powers to absorb. Drain is just
				//relatively useless in comparison, because its main intent is not to heal, but rather to cripple others
				//by draining their force at the same time. And no one needs force in JM except the JM himself.
				self->client->ps.fd.forcePowersKnown &= ~(1 << i);
				self->client->ps.fd.forcePowerLevel[i] = 0;
			}

			if (i == FP_TELEPATHY)
			{
				//this decision was made because level 3 mindtrick allows the JM to just hide too much, and no one else has force
				//sight to counteract it. Since the JM himself is the focus of gameplay in this mode, having him hidden for large
				//durations is indeed a bad thing.
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_2;
			}
		}
		else
		{
			if (self->client->ps.fd.forcePowersKnown & 1 << i && i != FP_LEVITATION)
			{
				self->client->ps.fd.forcePowersKnown -= 1 << i;
			}

			if (self->client->ps.fd.forcePowersActive & 1 << i && i != FP_LEVITATION)
			{
				WP_ForcePowerStop(self, i);
			}

			if (i == FP_LEVITATION)
			{
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_1;
			}
			else
			{
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_0;
			}
		}

		i++;
	}
}

qboolean WP_HasForcePowers(const playerState_t* ps)
{
	if (ps != NULL)
	{
		for (int i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (ps->fd.forcePowerLevel[i] > FORCE_LEVEL_0)
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}

//try a special roll getup move
static qboolean G_SpecialRollGetup(gentity_t* self)
{
	//fixme: currently no knockdown will actually land you on your front... so froll's are pretty useless at the moment.
	qboolean rolled = qfalse;

	if ( /*!self->client->pers.cmd.upmove &&*/
		self->client->pers.cmd.rightmove > 0 &&
		!self->client->pers.cmd.forwardmove)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP_BROLL_R,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		rolled = qtrue;
	}
	else if ( /*!self->client->pers.cmd.upmove &&*/
		self->client->pers.cmd.rightmove < 0 &&
		!self->client->pers.cmd.forwardmove)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP_BROLL_L,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		rolled = qtrue;
	}
	else if ( /*self->client->pers.cmd.upmove > 0 &&*/
		!self->client->pers.cmd.rightmove &&
		self->client->pers.cmd.forwardmove > 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP_BROLL_F,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		rolled = qtrue;
	}
	else if ( /*self->client->pers.cmd.upmove > 0 &&*/
		!self->client->pers.cmd.rightmove &&
		self->client->pers.cmd.forwardmove < 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP_BROLL_B,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		rolled = qtrue;
	}
	else if (self->client->pers.cmd.upmove)
	{
		if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			//short burst
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
		}
		else
		{
			//holding it
			G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEJUMP);
		}
		self->client->ps.forceDodgeAnim = 2;
		self->client->ps.forceHandExtendTime = level.time + 500;
	}

	if (rolled)
	{
		G_EntitySound(self, CHAN_VOICE, G_SoundIndex("*jump1.wav"));
	}

	return rolled;
}

extern qboolean PM_SaberInBrokenParry(int move);
extern qboolean PM_InKnockDown(const playerState_t* ps);
void Flamethrower_Fire(gentity_t* self);
extern qboolean Bot_Is_Allowed_to_use_force(gentity_t* ent);

// (2026-12-22) the force powers a script makes him use (SET_FORCE_LIGHTNING, SET_FORCE_GRIP ...), as SP's
// WP_CheckForcedPowers: the held ones through their button until the script ends them, the others once
static void WP_CheckForcedPowers(gentity_t* self, usercmd_t* ucmd)
{
	const int held = BUTTON_FORCEGRIP | BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN;

	if (!self->client->forcePowersForced)
	{
		return;
	}
	for (int power = FP_FIRST; power < NUM_FORCE_POWERS; power++)
	{
		if (!(self->client->forcePowersForced & 1 << power))
		{
			continue;
		}
		switch (power)
		{
		case FP_GRIP:
			ucmd->buttons = ucmd->buttons & ~(held | BUTTON_ATTACK | BUTTON_ALT_ATTACK) | BUTTON_FORCEGRIP;
			continue;
		case FP_LIGHTNING:
			ucmd->buttons = ucmd->buttons & ~(held | BUTTON_ATTACK | BUTTON_ALT_ATTACK) | BUTTON_FORCE_LIGHTNING;
			continue;
		case FP_DRAIN:
			ucmd->buttons = ucmd->buttons & ~(held | BUTTON_ATTACK | BUTTON_ALT_ATTACK) | BUTTON_FORCE_DRAIN;
			continue;
		case FP_HEAL:
			ForceHeal(self);
			break;
		case FP_SPEED:
			ForceSpeed(self, 0);
			break;
		case FP_PUSH:
		case FP_PULL:
			ForceThrow(self, power == FP_PULL ? qtrue : qfalse);
			break;
		case FP_TELEPATHY:
			ForceTelepathy(self);
			break;
		case FP_RAGE:
			ForceRage(self);
			break;
		case FP_PROTECT:
			ForceProtect(self);
			break;
		case FP_ABSORB:
			ForceAbsorb(self);
			break;
		default:
			break;
		}
		self->client->forcePowersForced &= ~(1 << power);
	}
}

void WP_ForcePowersUpdate(gentity_t* self, usercmd_t* ucmd)
{
	qboolean using_force = qfalse;
	int i = 0;
	int prepower = 0;

	//see if any force powers are running
	if (!self)
	{
		return;
	}

	if (!self->client)
	{
		return;
	}

	// a Repulse blast due at its throw frame, the saber back on after the throw
	SJE_RepulsePending(self);

	// a Force Projection copy fades away
	if (G_IsForceProjection(self) && SJE_ProjectionThink(self))
	{
		return; // gone
	}

	if (self->r.svFlags & SVF_BOT && !Bot_Is_Allowed_to_use_force(self))
	{
		return;
	}

	if (self->client->ps.pm_flags & PMF_FOLLOW)
	{
		//not a "real" game client, it's a spectator following someone
		return;
	}
	if (self->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return;
	}

	//The stance in relation to power level is no longer applicable with the crazy new akimbo/staff stances.
	if (!self->client->ps.fd.saberAnimLevel)
	{
		self->client->ps.fd.saberAnimLevel = FORCE_LEVEL_1;
	}

	if (self->client->ps.fd.forcePowerSelected < 0 || self->client->ps.fd.forcePowerSelected >= NUM_FORCE_POWERS)
	{
		//bad
		self->client->ps.fd.forcePowerSelected = 0;
	}
	if (self->client->ps.fd.forcePower <= self->client->ps.fd.forcePowerMax * FATIGUEDTHRESHHOLD)
	{
		//Pop the Fatigued flag
		self->client->ps.userInt3 |= 1 << FLAG_FATIGUED;
	}

	if ((self->client->sess.selectedFP != self->client->ps.fd.forcePowerSelected ||
		self->client->sess.saberLevel != self->client->ps.fd.saberAnimLevel) &&
		!(self->r.svFlags & SVF_BOT))
	{
		if (self->client->sess.updateUITime < level.time)
		{
			//a bit hackish, but we don't want the client to flood with userinfo updates if they rapidly cycle
			//through their force powers or saber attack levels

			self->client->sess.selectedFP = self->client->ps.fd.forcePowerSelected;
			self->client->sess.saberLevel = self->client->ps.fd.saberAnimLevel;
		}
	}

	if (!g_LastFrameTime)
	{
		g_LastFrameTime = level.time;
	}

	if (self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN)
	{
		self->client->ps.zoomFov = 0;
		self->client->ps.zoomMode = 0;
		self->client->ps.zoomLocked = qfalse;
		self->client->ps.zoomTime = 0;
	}

	if (self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN &&
		self->client->ps.forceHandExtendTime >= level.time)
	{
		self->client->ps.saberMove = 0;
		self->client->ps.saberBlocking = 0;
		self->client->ps.saberBlocked = 0;
		self->client->ps.weaponTime = 0;
		self->client->ps.weaponstate = WEAPON_READY;
	}
	else if (self->client->ps.forceHandExtend != HANDEXTEND_NONE &&
		self->client->ps.forceHandExtendTime < level.time)
	{
		if (self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN &&
			!self->client->ps.forceDodgeAnim)
		{
			if (self->health < 1 || self->client->ps.eFlags & EF_DEAD)
			{
				self->client->ps.forceHandExtend = HANDEXTEND_NONE;
			}
			else if (G_SpecialRollGetup(self))
			{
				self->client->ps.forceHandExtend = HANDEXTEND_NONE;
			}
			else
			{
				//hmm.. ok.. no more getting up on your own, you've gotta push something, unless..
				if (level.time - self->client->ps.forceHandExtendTime > 4000)
				{
					//4 seconds elapsed, I guess they're too dumb to push something to get up!
					if (self->client->pers.cmd.upmove &&
						self->client->ps.fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
					{
						//force getup
						if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
						{
							//short burst
							G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
						}
						else
						{
							//holding it
							G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEJUMP);
						}
						self->client->ps.forceDodgeAnim = 2;
						self->client->ps.forceHandExtendTime = level.time + 500;
					}
					else if (self->client->ps.quickerGetup)
					{
						G_EntitySound(self, CHAN_VOICE, G_SoundIndex("*jump1.wav"));
						self->client->ps.forceDodgeAnim = 3;
						self->client->ps.forceHandExtendTime = level.time + 500;
						self->client->ps.velocity[2] = 300;
					}
					else
					{
						self->client->ps.forceDodgeAnim = 1;
						self->client->ps.forceHandExtendTime = level.time + 1000;
					}
				}
			}
			self->client->ps.quickerGetup = qfalse;
		}
		else if (self->client->ps.forceHandExtend == HANDEXTEND_POSTTHROWN)
		{
			if (self->health < 1 || self->client->ps.eFlags & EF_DEAD)
			{
				self->client->ps.forceHandExtend = HANDEXTEND_NONE;
			}
			else if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !self->client->ps.forceDodgeAnim)
			{
				self->client->ps.forceDodgeAnim = 1;
				self->client->ps.forceHandExtendTime = level.time + 1000;
				G_EntitySound(self, CHAN_VOICE, G_SoundIndex("*jump1.wav"));
				self->client->ps.velocity[2] = 100;
			}
			else if (!self->client->ps.forceDodgeAnim)
			{
				self->client->ps.forceHandExtendTime = level.time + 100;
			}
			else
			{
				self->client->ps.forceHandExtend = HANDEXTEND_WEAPONREADY;
			}
		}
		else if (self->client->ps.forceHandExtend == HANDEXTEND_DODGE)
		{
			//don't do the HANDEXTEND_WEAPONREADY since it screws up our saber block code.
			self->client->ps.forceHandExtend = HANDEXTEND_NONE;
		}
		else
		{
			self->client->ps.forceHandExtend = HANDEXTEND_WEAPONREADY;
		}
	}

	if (level.gametype == GT_HOLOCRON)
	{
		HolocronUpdate(self);
	}
	else
	{
		HolocronUpdate_GiftMode(self);
	}

	if (level.gametype == GT_JEDIMASTER)
	{
		JediMasterUpdate(self);
	}

	SeekerDroneUpdate(self);

	if (self->client->ps.powerups[PW_FORCE_BOON])
	{
		prepower = self->client->ps.fd.forcePower;
	}

	if (self && self->client && (BG_HasYsalamiri(level.gametype, &self->client->ps) ||
		self->client->ps.fd.forceDeactivateAll || self->client->tempSpectate >= level.time))
	{
		//has ysalamiri->. or we want to forcefully stop all his active powers
		i = 0;

		while (i < NUM_FORCE_POWERS)
		{
			if (self->client->ps.fd.forcePowersActive & 1 << i && i != FP_LEVITATION)
			{
				WP_ForcePowerStop(self, i);
			}

			i++;
		}

		if (self->client->tempSpectate >= level.time)
		{
			self->client->ps.fd.forcePower = 100;
			self->client->ps.fd.forceRageRecoveryTime = 0;
			self->client->ps.fd.forceSpeedRecoveryTime = 0;
		}

		self->client->ps.fd.forceDeactivateAll = 0;

		if (self->client->ps.fd.forceJumpCharge)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
			self->client->ps.fd.forceJumpCharge = 0;
		}
	}
	else
	{
		//otherwise just do a check through them all to see if they need to be stopped for any reason.
		i = 0;

		while (i < NUM_FORCE_POWERS)
		{
			if (self->client->ps.fd.forcePowersActive & 1 << i && i != FP_LEVITATION &&
				!BG_CanUseFPNow(level.gametype, &self->client->ps, level.time, i))
			{
				WP_ForcePowerStop(self, i);
			}

			i++;
		}
	}

	//i = 0;

	if (self->client->ps.powerups[PW_FORCE_ENLIGHTENED_LIGHT] || self->client->ps.powerups[PW_FORCE_ENLIGHTENED_DARK])
	{
		//enlightenment
		if (!self->client->ps.fd.forceUsingAdded)
		{
			i = 0;

			while (i < NUM_FORCE_POWERS)
			{
				self->client->ps.fd.forcePowerBaseLevel[i] = self->client->ps.fd.forcePowerLevel[i];

				if (!force_power_dark_light[i] ||
					self->client->ps.fd.forceSide == force_power_dark_light[i])
				{
					self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_3;
					self->client->ps.fd.forcePowersKnown |= 1 << i;
				}

				i++;
			}

			self->client->ps.fd.forceUsingAdded = 1;
		}
	}
	else if (self->client->ps.fd.forceUsingAdded)
	{
		//we don't have enlightenment but we're still using enlightened powers, so clear them back to how they should be.
		i = 0;

		while (i < NUM_FORCE_POWERS)
		{
			self->client->ps.fd.forcePowerLevel[i] = self->client->ps.fd.forcePowerBaseLevel[i];
			if (!self->client->ps.fd.forcePowerLevel[i])
			{
				if (self->client->ps.fd.forcePowersActive & 1 << i)
				{
					WP_ForcePowerStop(self, i);
				}
				self->client->ps.fd.forcePowersKnown &= ~(1 << i);
			}

			i++;
		}

		self->client->ps.fd.forceUsingAdded = 0;
	}

	//i = 0;

	if (!(self->client->ps.fd.forcePowersActive & 1 << FP_TELEPATHY))
	{
		//clear the mindtrick index values
		self->client->ps.fd.forceMindtrickTargetIndex = 0;
		self->client->ps.fd.forceMindtrickTargetIndex2 = 0;
		self->client->ps.fd.forceMindtrickTargetIndex3 = 0;
		self->client->ps.fd.forceMindtrickTargetIndex4 = 0;
	}

	if (self->health < 1)
	{
		self->client->ps.fd.forceGripBeingGripped = 0;
	}

	if (self->client->ps.fd.forceGripBeingGripped > level.time)
	{
		self->client->ps.fd.forceGripCripple = 1;

		//keep the saber off during this period
		if (self->client->ps.weapon == WP_SABER && !self->client->ps.saberHolstered)
		{
			Cmd_ToggleSaber_f(self);
			if (self->client->ps.saberHolstered)
			{
				WP_GripPutOut(self, qtrue);
			}
		}
	}
	else
	{
		const qboolean freed = self->client->ps.fd.forceGripCripple && gripPutOut[self->s.number] ? qtrue : qfalse;
		if (self->client->ps.fd.forceGripCripple || gripPutOut[self->s.number] < level.time - 500)
		{
			// (the level 3 arc and the grasp put the blade out a frame before he counts as gripped)
			WP_GripPutOut(self, qfalse);
		}
		self->client->ps.fd.forceGripCripple = 0;

		// (2026-12-23) free again, and his enemy is still there: he lights the blade the grip had put out. The AI only lights it
		// on its way to the enemy or to strike; within 128 units it did neither and kept its distance unarmed, up to 18 s
		if (freed && self->NPC && self->health > 0 && self->enemy && self->enemy->inuse && self->enemy->health > 0
			&& !in_camera && self->NPC->behaviorState != BS_CINEMATIC)
		{
			extern void WP_ActivateSaber(gentity_t* self); // w_saber.c
			WP_ActivateSaber(self);
		}
	}

	if (self->client->ps.fd.forceJumpSound)
	{
		if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			//short burst
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
		}
		else
		{
			//holding it
			G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEJUMP);
		}
		self->client->ps.fd.forceJumpSound = 0;
	}

	if (self->client->ps.fd.forceGripCripple)
	{
		if (self->client->ps.fd.forceGripSoundTime < level.time)
		{
			G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEGRIP);
			self->client->ps.fd.forceGripSoundTime = level.time + 1000;
		}
	}

	if (self->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
	{
		self->client->ps.powerups[PW_SPEED] = level.time + 100;
	}

	if (self->health <= 0)
	{
		//if dead, deactivate any active force powers
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (self->client->ps.fd.forcePowerDuration[i] || self->client->ps.fd.forcePowersActive & 1 << i)
			{
				WP_ForcePowerStop(self, i);
				self->client->ps.fd.forcePowerDuration[i] = 0;
			}
		}
		goto powersetcheck;
	}

	WP_CheckForcedPowers(self, ucmd);

	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		self->client->fjDidJump = qfalse;
	}

	if (self->client->ps.fd.forceJumpCharge && self->client->ps.groundEntityNum == ENTITYNUM_NONE && self->client->
		fjDidJump)
	{
		//this was for the "charge" jump method... I guess
		if (ucmd->upmove < 10 && (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected !=
			FP_LEVITATION))
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
			self->client->ps.fd.forceJumpCharge = 0;
		}
	}

#ifndef METROID_JUMP
	else if ((ucmd->upmove > 10) && (self->client->ps.pm_flags & PMF_JUMP_HELD) && self->client->ps.groundTime && (level.time - self->client->ps.groundTime) > 150 && !BG_HasYsalamiri(level.gametype, &self->client->ps) && BG_CanUseFPNow(level.gametype, &self->client->ps, level.time, FP_LEVITATION))
	{//just charging up
		ForceJumpCharge(self, ucmd);
	}
	else if (ucmd->upmove < 10 && self->client->ps.groundEntityNum == ENTITYNUM_NONE && self->client->ps.fd.forceJumpCharge)
	{
		self->client->ps.pm_flags &= ~(PMF_JUMP_HELD);
	}
#endif

	if (!(self->client->ps.pm_flags & PMF_JUMP_HELD) && self->client->ps.fd.forceJumpCharge)
	{
		if (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_LEVITATION)
		{
			WP_DoSpecificPower(self, ucmd, FP_LEVITATION);
		}
	}

	if (self->client->flameTime > level.time)
	{
		//flamethrower is active, flip active flamethrower flag
		if (self->client->ps.jetpackFuel < 15)
		{
			//not enough gas, turn it off.
			self->client->flameTime = 0;
			self->client->ps.PlayerEffectFlags &= ~(1 << PEF_FLAMING);
		}
		else
		{
			//fire flamethrower
			self->client->ps.PlayerEffectFlags |= 1 << PEF_FLAMING;
			self->client->ps.forceHandExtend = HANDEXTEND_FLAMETHROWER_HOLD;
			self->client->ps.forceHandExtendTime = level.time + 100;

			if (FlamethrowerDebounceTime == level.time //someone already advanced the timer this frame
				|| level.time - FlamethrowerDebounceTime >= FLAMETHROWERDEBOUNCE)
			{
				G_Sound(self, CHAN_WEAPON, G_SoundIndex("sound/effects/fireburst"));
				Flamethrower_Fire(self);
				FlamethrowerDebounceTime = level.time;

				if (!(self->r.svFlags & SVF_BOT))
				{
					self->client->ps.jetpackFuel -= FLAMETHROWER_FUELCOST;
				}
			}
		}
	}
	else
	{
		self->client->ps.PlayerEffectFlags &= ~(1 << PEF_FLAMING);
	}

	if (self->client->pers.botclass == BCLASS_MANDOLORIAN
		|| self->client->pers.botclass == BCLASS_BOBAFETT
		|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
		|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
	{
		//Boba Fett
		if (ucmd->buttons & BUTTON_FORCEGRIP)
		{
			//start wrist laser
			Boba_FireWristMissile(self, BOBA_MISSILE_LASER);
			return;
		}
		if (self->client->ps.fd.forcePowerDuration[FP_GRIP])
		{
			Boba_EndWristMissile(self, BOBA_MISSILE_LASER);
			return;
		}
	}
	else if (ucmd->buttons & BUTTON_FORCEGRIP)
	{
		//grip is one of the powers with its own button.. if it's held, call the specific grip power function.
		WP_DoSpecificPower(self, ucmd, FP_GRIP);
	}
	else
	{
		//see if we're using it generically.. if not, stop.
		if (self->client->ps.fd.forcePowersActive & 1 << FP_GRIP)
		{
			if (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_GRIP)
			{
				WP_ForcePowerStop(self, FP_GRIP);
			}
		}
	}

	if ((IsPressingDashButton(self) == qtrue))
	{// Dash is also a power with its own button,so just check if the button is being held and call the function if it is.
		if (self->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_0)
		{
			ForceSpeedDash(self);
		}
		else
		{
			ForceSpeedHop(self);
		}
	}

	if (ucmd->buttons & BUTTON_FORCE_LIGHTNING)
	{
		//lightning
		WP_DoSpecificPower(self, ucmd, FP_LIGHTNING);
	}
	else
	{
		//see if we're using it generically.. if not, stop.
		if (self->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
		{
			if (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_LIGHTNING)
			{
				WP_ForcePowerStop(self, FP_LIGHTNING);
			}
		}
	}

	if (ucmd->buttons & BUTTON_FORCE_DRAIN)
	{
		//drain
		WP_DoSpecificPower(self, ucmd, FP_DRAIN);
	}
	else
	{
		//see if we're using it generically.. if not, stop.
		if (self->client->ps.fd.forcePowersActive & 1 << FP_DRAIN)
		{
			if (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_DRAIN)
			{
				WP_ForcePowerStop(self, FP_DRAIN);
			}
		}
	}

	if (ucmd->buttons & BUTTON_FORCEPOWER &&
		BG_CanUseFPNow(level.gametype, &self->client->ps, level.time, self->client->ps.fd.forcePowerSelected))
	{
		if (self->client->ps.fd.forcePowerSelected == FP_LEVITATION)
			ForceJumpCharge(self, ucmd);
		else
		{
			WP_DoSpecificPower(self, ucmd, self->client->ps.fd.forcePowerSelected);
		}
	}
	else
	{
		self->client->ps.fd.forceButtonNeedRelease = 0;
	}

	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (self->client->ps.fd.forcePowerDuration[i])
		{
			if (self->client->ps.fd.forcePowerDuration[i] < level.time)
			{
				if (self->client->ps.fd.forcePowersActive & 1 << i)
				{
					//turn it off
					WP_ForcePowerStop(self, i);
				}
				self->client->ps.fd.forcePowerDuration[i] = 0;
			}
		}
		if (self->client->ps.fd.forcePowersActive & 1 << i)
		{
			using_force = qtrue;
			wp_force_power_run(self, i, ucmd);
		}
	}

	if (!(self->client->ps.fd.forcePowersActive & 1 << FP_DRAIN))
	{
		self->client->force.drainDebounce = level.time;
	}
	if (!(self->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING))
	{
		self->client->force.lightningDebounce = level.time;
	}
	if (self->client->ps.saberInFlight)
	{
		const int saberEntNum = self->client->ps.saberEntityNum;

		// Valid entity index? (0 = player, ignore)
		if (saberEntNum > 0 && saberEntNum < ENTITYNUM_NONE)
		{
			gentity_t* saberEnt = &g_entities[saberEntNum];

			// Saber is still flying (linear trajectory)
			if (saberEnt->s.pos.trType == TR_LINEAR)
			{
				using_force = qtrue;
			}
		}
	}
	if (PM_ForceUsingSaberAnim(self->client->ps.torsoAnim))
	{
		using_force = qtrue;
	}

	const qboolean is_holding_block_button_and_attack = ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button = ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;
	//Normal Blocking

	if (!using_force
		&& !PM_InKnockDown(&self->client->ps)
		&& WalkCheck(self)
		&& self->client->ps.weaponTime <= 0
		&& self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		// regen loop: 1 point per half-second baseline
		while (self->client->ps.fd.forcePowerRegenDebounceTime < level.time)
		{
			int regenAmount = 0;
			int regenDelay = 0;

			// --- Special gametype: Holocron ---
			if (level.gametype == GT_HOLOCRON && !g_maxHolocronCarry.value)
			{
				int holoregen = 0;
				for (int i = 0; i < NUM_FORCE_POWERS; i++)
				{
					if (self->client->ps.holocronsCarried[i])
						holoregen++;
				}
				regenAmount = holoregen;
			}
			else
			{
				// --- Normal regen rules ---
				if (self->client->ps.powerups[PW_FORCE_BOON])
				{
					regenAmount = 6;
				}
				else if (self->client->ps.isJediMaster && level.gametype == GT_JEDIMASTER)
				{
					regenAmount = 4;
				}
				else if (PM_RestAnim(self->client->ps.legsAnim))
				{
					regenAmount = 10;
					BG_ReduceSaberMishapLevel(&self->client->ps);
					self->client->ps.powerups[PW_MEDITATE] =
						level.time + self->client->ps.torsoTimer + 3000;
				}
				else if (PM_CrouchAnim(self->client->ps.legsAnim))
				{
					regenAmount = 8;
					BG_ReduceSaberMishapLevel(&self->client->ps);
				}
				else if (is_holding_block_button || is_holding_block_button_and_attack)
				{
					regenAmount = 1;
					regenDelay = 2000;
				}
				else if (self->client->ps.saberInFlight)
				{
					regenAmount = 1;
					regenDelay = 2000;
				}
				else if (PM_SaberInAttack(self->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
					|| PM_SpinningSaberAnim(self->client->ps.torsoAnim)
					|| PM_SaberInParry(self->client->ps.saberMove)
					|| PM_SaberInReturn(self->client->ps.saberMove))
				{
					regenAmount = 1;
					regenDelay = 4000;
				}
				else if (self->client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER
					|| self->client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER)
				{
					regenAmount = 5;
				}
				else
				{
					regenAmount = 0;
				}
			}

			// Apply the regen
			WP_ForcePowerRegenerate(self, regenAmount);

			// --- Apply regen delay (gametype‑dependent) ---
			if (regenDelay == 0)
			{
				// default regen delay rules
				if (level.gametype == GT_SIEGE)
				{
					if (self->client->holdingObjectiveItem &&
						g_entities[self->client->holdingObjectiveItem].inuse &&
						g_entities[self->client->holdingObjectiveItem].genericValue15)
					{
						regenDelay = 7000;
					}
					else if (self->client->siegeClass != -1 &&
						(bgSiegeClasses[self->client->siegeClass].classflags & (1 << CFL_FASTFORCEREGEN)))
					{
						regenDelay = Q_max(g_forceRegenTime.integer * 0.2f, 1);
					}
					else
					{
						regenDelay = Q_max(g_forceRegenTime.integer, 1);
					}
				}
				else if (level.gametype == GT_POWERDUEL &&
					self->client->sess.duelTeam == DUELTEAM_LONE)
				{
					if (duel_fraglimit.integer)
					{
						float scale = 0.6f + (0.3f * (float)self->client->sess.wins /
							(float)duel_fraglimit.integer);
						regenDelay = Q_max(g_forceRegenTime.integer * scale, 1);
					}
					else
					{
						regenDelay = Q_max(g_forceRegenTime.integer * 0.7f, 1);
					}
				}
				else
				{
					regenDelay = Q_max(g_forceRegenTime.integer, 1);
				}
			}

			self->client->ps.fd.forcePowerRegenDebounceTime += regenDelay;
		}

		// Cancel fatigue if FP is high enough
		if (self->client->ps.fd.forcePower >
			self->client->ps.fd.forcePowerMax * FATIGUEDTHRESHHOLD)
		{
			self->client->ps.userInt3 &= ~(1 << FLAG_FATIGUED);
		}
	}
	else
	{
		// Reset regen timer when using force or unable to regen
		self->client->ps.fd.forcePowerRegenDebounceTime = level.time;
	}

	if (self->client->DodgeDebounce < level.time
		&& !BG_InSlowBounce(&self->client->ps) && !PM_SaberInBrokenParry(self->client->ps.saberMove)
		&& !PM_InKnockDown(&self->client->ps) && self->client->ps.forceHandExtend != HANDEXTEND_DODGE
		&& self->client->ps.saberLockTime < level.time //not in a saber lock.
		&& self->client->ps.groundEntityNum != ENTITYNUM_NONE //can't regen while in the air.
		&& WalkCheck(self))
	{
		if (self->client->ps.fd.forcePower > self->client->ps.fd.forcePowerMax * FATIGUEDTHRESHHOLD + 1
			&& self->client->ps.stats[STAT_DODGE] < self->client->ps.stats[STAT_MAX_DODGE])
		{
			//you have enough fatigue to transfer to Dodge
			if (self->client->ps.stats[STAT_MAX_DODGE] - self->client->ps.stats[STAT_DODGE] < DODGE_FATIGUE)
			{
				self->client->ps.stats[STAT_DODGE] = self->client->ps.stats[STAT_MAX_DODGE];
			}
			else
			{
				self->client->ps.stats[STAT_DODGE] += DODGE_FATIGUE;
			}
			self->client->ps.fd.forcePower--;
		}

		self->client->DodgeDebounce = level.time + g_dodgeRegenTime.integer;
	}

	if (self->client->MishapDebounce < level.time
		&& !BG_InSlowBounce(&self->client->ps) && !PM_SaberInBrokenParry(self->client->ps.saberMove)
		&& !PM_InKnockDown(&self->client->ps) && self->client->ps.forceHandExtend != HANDEXTEND_DODGE
		&& self->client->ps.saberLockTime < level.time //not in a saber lock.
		&& self->client->ps.groundEntityNum != ENTITYNUM_NONE) //can't regen while in the air.
	{
		if (self->client->ps.saberFatigueChainCount > MISHAPLEVEL_NONE)
		{
			self->client->ps.saberFatigueChainCount--;
		}

		if (self->client->ps.weapon == WP_SABER)
		{
			//saberer regens slower since they use MP differently
			if (self->client->ps.fd.saberAnimLevel == SS_MEDIUM)
			{
				//yellow style is more "centered" and recovers MP faster.
				self->client->MishapDebounce = level.time + g_mishapRegenTime.integer * .75;
			}
			else
			{
				self->client->MishapDebounce = level.time + g_mishapRegenTime.integer;
			}
		}
		else
		{
			//gunner regen faster
			self->client->MishapDebounce = level.time + g_mishapRegenTime.integer / 5;
		}
	}

powersetcheck:

	if (prepower && self->client->ps.fd.forcePower < prepower)
	{
		int dif = (prepower - self->client->ps.fd.forcePower) / 2;
		if (dif < 1)
		{
			dif = 1;
		}

		self->client->ps.fd.forcePower = prepower - dif;
	}
}

extern qboolean WP_BlockMasterClass(const gentity_t* self);

static void WP_BlockPointsUpdate_Base(const gentity_t* self)
{
	const qboolean is_holding_block_button = ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;
	//Normal Blocking

	if (!(self->r.svFlags & SVF_BOT))
	{
		if (!PM_InKnockDown(&self->client->ps)
			&& self->client->ps.groundEntityNum != ENTITYNUM_NONE
			&& WalkCheck(self)
			&& !PM_SaberInAttack(self->client->ps.saberMove)
			&& !PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
			&& !PM_SpinningSaberAnim(self->client->ps.torsoAnim)
			&& !PM_SaberInParry(self->client->ps.saberMove)
			&& !PM_SaberInReturn(self->client->ps.saberMove)
			&& !PM_Saberinstab(self->client->ps.saberMove)
			&& !is_holding_block_button
			&& !(self->client->buttons & BUTTON_BLOCK))
		{
			//when not using the block, regenerate at 10 points per second
			if (self->client->ps.fd.BlockPointsRegenDebounceTime < level.time)
			{
				WP_BlockPointsRegenerate(self, self->client->ps.fd.BlockPointRegenAmount);

				self->client->ps.fd.BlockPointsRegenDebounceTime = level.time + self->client->ps.fd.BlockPointRegenRate;

				if (PM_RestAnim(self->client->ps.legsAnim))
				{
					WP_BlockPointsRegenerate(self, 4);
					self->client->ps.powerups[PW_MEDITATE] = level.time + self->client->ps.torsoTimer + 3000;
				}
				else if (PM_CrouchAnim(self->client->ps.legsAnim))
				{
					WP_BlockPointsRegenerate(self, 2);
				}
				else
				{
					if (self->client->ps.fd.forceRageRecoveryTime >= level.time)
					{
						//regen half as fast
						self->client->ps.fd.BlockPointsRegenDebounceTime += self->client->ps.fd.BlockPointRegenRate;
					}
					else if (self->client->ps.fd.blockPoints > BLOCKPOINTS_MISSILE) //slows down for the last 25 points
					{
						//regen half as fast
						self->client->ps.fd.BlockPointsRegenDebounceTime += 2000;
					}
					else if (self->client->ps.saberInFlight) //slows down
					{
						//regen half as fast
						self->client->ps.fd.BlockPointsRegenDebounceTime += 2000;
					}
					else if (self->client->ps.weaponTime <= 0) //slows down
					{
						//regen half as fast
						self->client->ps.fd.BlockPointsRegenDebounceTime += 2000;
					}
				}
			}
		}
	}
	else
	{
		//when not using the block, regenerate at 10 points per second
		if (!PM_InKnockDown(&self->client->ps)
			&& self->client->ps.groundEntityNum != ENTITYNUM_NONE
			//&& WalkCheck(self)
			&& !(PM_SaberInAttack(self->client->ps.saberMove)
				//|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
				//|| PM_SpinningSaberAnim(self->client->ps.torsoAnim)
				//|| PM_SaberInParry(self->client->ps.saberMove)
				//|| PM_SaberInReturn(self->client->ps.saberMove)
				|| PM_Saberinstab(self->client->ps.saberMove)))
		{
			if (self->client->ps.fd.BlockPointsRegenDebounceTime < level.time)
			{
				WP_BlockPointsRegenerate_over_ride(self, self->client->ps.fd.BlockPointRegenAmount);

				self->client->ps.fd.BlockPointsRegenDebounceTime = level.time + self->client->ps.fd.BlockPointRegenRate;

				if (self->client->ps.fd.forceRageRecoveryTime >= level.time)
				{
					//regen half as fast
					self->client->ps.fd.BlockPointsRegenDebounceTime += self->client->ps.fd.BlockPointRegenRate;
				}
				else if (self->client->ps.fd.blockPoints > BLOCKPOINTS_MISSILE) //slows down for the last 25 points
				{
					//regen half as fast
					self->client->ps.fd.BlockPointsRegenDebounceTime += 2000;
				}
				else if (self->client->ps.saberInFlight) //slows down
				{
					//regen half as fast
					self->client->ps.fd.BlockPointsRegenDebounceTime += 2000;
				}
				else if (self->client->ps.weaponTime <= 0) //slows down
				{
					//regen half as fast
					self->client->ps.fd.BlockPointsRegenDebounceTime += 2000;
				}
			}
		}
	}
}

// SJE: the block master classes (WP_BlockMasterClass) regenerate block points 25% faster - every regen wait the
// update above sets is cut to 80% of its length (1 / 1.25)
void WP_BlockPointsUpdate(const gentity_t* self)
{
	const int prev_debounce = self->client->ps.fd.BlockPointsRegenDebounceTime;

	WP_BlockPointsUpdate_Base(self);

	if (self->client->ps.fd.BlockPointsRegenDebounceTime != prev_debounce
		&& self->client->ps.fd.BlockPointsRegenDebounceTime > level.time
		&& WP_BlockMasterClass(self))
	{
		const int wait = self->client->ps.fd.BlockPointsRegenDebounceTime - level.time;
		self->client->ps.fd.BlockPointsRegenDebounceTime = level.time + wait * 4 / 5;
	}
}

// NPC block points regenerate at the SP rate: one point every two seconds, outside stagger, knockdown,
// broken parry, and the short post-block delay.
extern qboolean BG_InSlowBounce(const playerState_t* ps);
extern qboolean PM_SaberInMassiveBounce(int anim);
void WP_NPCBlockPointsRegen(const gentity_t* ent)
{
	static int next_point[MAX_GENTITIES];
	gclient_t* client = ent->client;
	const int n = ent->s.number;

	if (!client || n < 0 || n >= MAX_GENTITIES || client->ps.fd.blockPoints >= BLOCK_POINTS_MAX)
	{
		return;
	}
	if (ent->flags & FL_BLOCKPOINTMODE)
	{
		client->ps.fd.blockPoints = BLOCK_POINTS_MAX;
		return;
	}
	if (next_point[n] - level.time > 2000)
	{
		// A time left over from an earlier map (level.time restarted).
		next_point[n] = 0;
	}
	if (level.time < next_point[n])
	{
		return;
	}
	next_point[n] = level.time + 2000;

	if (!PM_SaberInMassiveBounce(client->ps.torsoAnim)
		&& !BG_InSlowBounce(&client->ps)
		&& !PM_InKnockDown(&client->ps)
		&& !PM_SaberInBrokenParry(client->ps.saberMove)
		&& client->ps.saberBlockingTime < level.time)
	{
		client->ps.fd.blockPoints++;
	}
}

qboolean Jedi_DrainReaction(gentity_t* self)
{
	if (self->health > 0 && !PM_InKnockDown(&self->client->ps)
		&& self->client->ps.torsoAnim != BOTH_FORCE_DRAIN_GRABBED)
	{
		//still alive
		if (self->client->ps.stats[STAT_HEALTH] < 50)
		{
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_SONICPAIN_HOLD, SETANIM_AFLAG_PACE, 0);
		}
		else
		{
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_WIND, SETANIM_AFLAG_PACE, 0);
		}

		self->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCK);
		self->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
		self->client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
		self->client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKING);
	}
	return qfalse;
}

qboolean jedi_dodge_evasion(gentity_t* self, const gentity_t* shooter, trace_t* tr, const int hit_loc)
{
	int dodge_anim = -1;

	if (in_camera)
	{
		return qfalse;
	}

	if (!self || !self->client || self->health <= 0)
	{
		return qfalse;
	}

	if (self->NPC
		&& (self->client->NPC_class == CLASS_STORMTROOPER ||
			self->client->NPC_class == CLASS_STORMCOMMANDO ||
			self->client->NPC_class == CLASS_SWAMPTROOPER ||
			self->client->NPC_class == CLASS_CLONETROOPER ||
			self->client->NPC_class == CLASS_IMPWORKER ||
			self->client->NPC_class == CLASS_IMPERIAL ||
			self->client->NPC_class == CLASS_SABER_DROID ||
			self->client->NPC_class == CLASS_ASSASSIN_DROID ||
			self->client->NPC_class == CLASS_GONK ||
			self->client->NPC_class == CLASS_MOUSE ||
			self->client->NPC_class == CLASS_PROBE ||
			self->client->NPC_class == CLASS_PROTOCOL ||
			self->client->NPC_class == CLASS_R2D2 ||
			self->client->NPC_class == CLASS_R5D2 ||
			self->client->NPC_class == CLASS_SEEKER ||
			self->client->NPC_class == CLASS_INTERROGATOR))
	{
		// don't get Dodge.
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT
		&& (self->client->pers.botclass == BCLASS_SBD ||
			self->client->pers.botclass == BCLASS_BATTLEDROID ||
			self->client->pers.botclass == BCLASS_DROIDEKA ||
			self->client->pers.botclass == BCLASS_PROTOCOL ||
			self->client->pers.botclass == BCLASS_JAWA))
	{
		// don't get Dodge.
		return qfalse;
	}

	if (self->client->ps.weapon == WP_BRYAR_OLD)
	{
		return qfalse; //dont do
	}

	if (!g_forceDodge.integer)
	{
		return qfalse;
	}

	if (g_forceDodge.integer != 2)
	{
		if (!(self->client->ps.fd.forcePowersActive & 1 << FP_SEE))
		{
			return qfalse;
		}
	}

	//check for private duel conditions
	if (shooter && shooter->client)
	{
		if (shooter->client->ps.duelInProgress && shooter->client->ps.duelIndex != self->s.number)
		{
			//enemy client is in duel with someone else.
			return qfalse;
		}

		if (self->client->ps.duelInProgress && self->client->ps.duelIndex != shooter->s.number)
		{
			//we're in a duel with someone else.
			return qfalse;
		}
	}

	if (PM_InKnockDown(&self->client->ps) ||
		(BG_InRoll(&self->client->ps, self->client->ps.legsAnim) ||
			BG_InKnockDown(self->client->ps.legsAnim)))
	{
		//can't Dodge while knocked down or getting up from knockdown.
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (self->client->ps.forceHandExtend == HANDEXTEND_CHOKE
		|| PM_InGrappleMove(self->client->ps.torsoAnim) > 1)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (BG_IsAlreadyinTauntAnim(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (self->client->ps.weapon == WP_SABER)
	{
		return qfalse; //dont do THIS IS FOR GUNNERS ONLY NOW LIKE SP
	}

	if (PM_InKnockDown(&self->client->ps) ||
		(BG_InRoll(&self->client->ps, self->client->ps.legsAnim) ||
			BG_InKnockDown(self->client->ps.legsAnim)))
	{
		//can't Dodge while knocked down or getting up from knockdown.
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT
		&& (self->client->pers.botclass != BCLASS_MANDOLORIAN &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN1 &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN2 &&
			self->client->pers.botclass != BCLASS_BOBAFETT) &&
		self->client->ps.fd.forcePower < FATIGUE_DODGEINGBOT)
	{
		//must have enough force power
		return qfalse;
	}
	if (self->client->ps.fd.forcePower < FATIGUE_DODGE)
	{
		//Not enough dodge
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT
		&& (self->client->pers.botclass != BCLASS_MANDOLORIAN &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN1 &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN2 &&
			self->client->pers.botclass != BCLASS_BOBAFETT))
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEINGBOT);
	}
	else
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEING);
	}

	if (self->client->ps.weaponTime > 0 || self->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (g_forceDodge.integer == 2)
	{
		if (Q_irand(1, 7) > self->client->ps.fd.forcePowerLevel[FP_SPEED])
		{
			//more likely to fail on lower force speed level
			return qfalse;
		}
		if (!WP_ForcePowerUsable(self, FP_SPEED))
		{
			//make sure we have it and have enough force power
			return qfalse;
		}
		if (self->client->ps.fd.forcePowersActive)
		{
			//for now just don't let us dodge if we're using a force power at all
			return qfalse;
		}
	}
	else
	{
		//We now dodge all the time, but only on level 3
		if (self->client->ps.fd.forcePowerLevel[FP_SEE] < FORCE_LEVEL_3)
		{
			//more likely to fail on lower force sight level
			return qfalse;
		}
	}

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
		dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		break;
	case HL_LEG_RT:
	case HL_LEG_LT:
		if (self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			self->client->ps.eFlags |= EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime = level.time + 30000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		}
		break;

	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_BACK:
		if (self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			self->client->ps.eFlags |= EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime = (self->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_CHEST:
		if (self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			self->client->ps.eFlags |= EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime = (self->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = BOTH_DODGE_B;
		}
		break;
	case HL_WAIST:
		if (self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			self->client->ps.eFlags |= EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime = (self->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_L, BOTH_DODGE_R);
		}
		break;
	case HL_ARM_RT:
	case HL_HAND_RT:
		dodge_anim = BOTH_DODGE_L;
		break;
	case HL_ARM_LT:
	case HL_HAND_LT:
		dodge_anim = BOTH_DODGE_R;
		break;
	case HL_HEAD:
		dodge_anim = BOTH_CROUCHDODGE;
		break;
	default:
		return qfalse;
	}

	if (dodge_anim != -1)
	{
		//Our own happy way of forcing an anim:
		self->client->ps.forceHandExtend = HANDEXTEND_DODGE;
		self->client->ps.forceDodgeAnim = dodge_anim;
		self->client->ps.forceHandExtendTime = level.time + 300;
		self->client->ps.weaponTime = 300;
		self->client->ps.saberMove = LS_NONE;
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));
		return qtrue;
	}
	return qfalse;
}

extern qboolean G_GetHitLocFromSurfName(gentity_t* ent, const char* surfName, int* hit_loc, vec3_t point, vec3_t dir,
	vec3_t blade_dir, int mod);
extern int G_GetHitLocation(const gentity_t* target, vec3_t ppoint);

/*
===============================
jedi_disruptor_dodge_evasion

Determines whether the NPC should perform a dodge animation
based on the hit location and attacker.

Behaviour preserved:
- Uses ghoul2 surface hit if available.
- Falls back to mathematical hit-location detection.
- Mandalorians use jetpack evasions.
- Others use dodge animations based on hit_loc.
===============================
*/
qboolean jedi_disruptor_dodge_evasion(gentity_t* self, gentity_t* shooter, vec3_t dmg_origin, int hit_loc)
{
	int dodge_anim = -1;
	qboolean isMando = qfalse;

	/* -------------------------
	   Validate entity
	   ------------------------- */
	if (self == NULL || self->client == NULL)
	{
		return qfalse;
	}

	/* -------------------------
	   Determine hit location
	   ------------------------- */
	if (hit_loc == -1)
	{
		if (d_saberGhoul2Collision.integer != 0 &&
			self->client->g2LastSurfaceModel == G2MODEL_PLAYER &&
			self->client->g2LastSurfaceTime == level.time)
		{
			char hit_surface[MAX_QPATH] = { 0 };
			hit_surface[0] = '\0';

			trap->G2API_GetSurfaceName(self->ghoul2,
				self->client->g2LastSurfaceHit,
				0,
				hit_surface);

			if (hit_surface[0] != '\0')
			{
				G_GetHitLocFromSurfName(self,
					hit_surface,
					&hit_loc,
					dmg_origin,
					vec3_origin,
					vec3_origin,
					MOD_SABER);
			}
		}

		/* Fallback */
		if (hit_loc == -1)
		{
			hit_loc = G_GetHitLocation(self, dmg_origin);
		}
	}

	/* -------------------------
	   Mandalorian class check
	   ------------------------- */
	if (self->client->pers.botclass == BCLASS_MANDOLORIAN ||
		self->client->pers.botclass == BCLASS_BOBAFETT ||
		self->client->pers.botclass == BCLASS_MANDOLORIAN1 ||
		self->client->pers.botclass == BCLASS_MANDOLORIAN2)
	{
		isMando = qtrue;
	}

	/* -------------------------
	   Dodge logic by hit_loc
	   ------------------------- */
	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
		dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		break;

	case HL_LEG_RT:
	case HL_LEG_LT:
		if (isMando == qtrue)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE | EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime = level.time + 30000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		}
		break;

	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;

	case HL_CHEST_RT:
	case HL_BACK_LT:
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;

	case HL_BACK:
	case HL_CHEST:
	case HL_WAIST:
		if (isMando == qtrue)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE | EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime =
				((self->client->jetPackTime + level.time) / 2) + 10000;
		}
		else
		{
			if (hit_loc == HL_WAIST)
			{
				dodge_anim = Q_irand(BOTH_DODGE_L, BOTH_DODGE_R);
			}
			else if (hit_loc == HL_CHEST)
			{
				dodge_anim = BOTH_DODGE_B;
			}
			else
			{
				dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
			}
		}
		break;

	case HL_ARM_RT:
	case HL_HAND_RT:
		dodge_anim = BOTH_DODGE_L;
		break;

	case HL_ARM_LT:
	case HL_HAND_LT:
		dodge_anim = BOTH_DODGE_R;
		break;

	case HL_HEAD:
		dodge_anim = BOTH_CROUCHDODGE;
		break;

	default:
		return qfalse;
	}

	/* -------------------------
	   Apply dodge animation
	   ------------------------- */
	if (dodge_anim != -1)
	{
		self->client->ps.forceHandExtend = HANDEXTEND_DODGE;
		self->client->ps.forceDodgeAnim = dodge_anim;
		self->client->ps.forceHandExtendTime = level.time + 300;
		self->client->ps.weaponTime = 300;
		self->client->ps.saberMove = LS_NONE;

		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));

		return qtrue;
	}

	return qfalse;
}