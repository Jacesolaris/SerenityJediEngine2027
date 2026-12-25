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
#ifdef SP_GAME
#include "game/b_local.h"
#include "game/wp_saber.h"
#include <qcommon\q_math.h>
#else
#include "game/bg_local.h"
#include "game/w_saber.h"
#include "game/ai_main.h"
#include <qcommon\q_color.h>
#include "game/g_public.h"
#endif
#include <qcommon\q_shared.h>
#ifdef SP_GAME
#include "game/bg_public.h"
#include <qcommon/q_color.h>
#include "game/g_shared.h"
#else
#include <qcommon\q_math.h>
#endif
#include <qcommon\q_platform.h>

#ifdef SP_GAME
//////////Defines////////////////
extern qboolean PM_KickingAnim(int anim);
extern qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps);
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold = 0.0f);
extern qboolean PM_SaberInKnockaway(int move);
#else
#include "game/bg_public.h"

//////////Defines////////////////
extern qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps, int AnimIndex);
#endif
extern qboolean PM_SaberInBounce(const int move);
extern qboolean BG_InSlowBounce(const playerState_t* ps);
#ifdef SP_GAME
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern qboolean PM_InKnockDown(const playerState_t* ps);
#else
extern bot_state_t* botstates[MAX_CLIENTS];
#endif
extern qboolean PM_SaberInTransitionAny(int move);
#ifndef SP_GAME
extern qboolean PM_SuperBreakWinAnim(int anim);
extern qboolean WalkCheck(const gentity_t* self);
extern qboolean WP_SabersCheckLock(gentity_t* ent1, gentity_t* ent2);
extern void PM_AddFatigue(playerState_t* ps, int fatigue);
#endif
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern qboolean npc_is_dark_jedi(const gentity_t* self);
#ifndef SP_GAME
extern saberMoveName_t PM_BrokenParryForParry(int move);
#endif
extern saberMoveName_t pm_broken_parry_for_attack(int move);
extern qboolean PM_InGetUp(const playerState_t* ps);
extern qboolean PM_InForceGetUp(const playerState_t* ps);
#ifdef SP_GAME
extern qboolean PM_SaberInParry(int move);
extern saberMoveName_t PM_KnockawayForParry(int move);
extern int G_KnockawayForParry(int move);
extern qboolean WP_SaberLose(gentity_t* self, vec3_t throw_dir);
extern cvar_t* g_saberAutoBlocking;
extern qboolean WP_SabersCheckLock(gentity_t* ent1, gentity_t* ent2);
extern qboolean WalkCheck(const gentity_t* self);
extern qboolean PM_SuperBreakWinAnim(int anim);
extern void PM_AddFatigue(playerState_t* ps, int fatigue);
extern qboolean WP_SaberBlockNonRandom(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern saberMoveName_t PM_BrokenParryForParry(int move);
#else
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern void WP_BlockPointsRegenerate(const gentity_t* self, const int override_amt);
#endif
extern void PM_AddBlockFatigue(playerState_t* ps, int fatigue);
extern int WP_ClassBlockPointCost(const gentity_t* blocker, int cost, qboolean vs_blaster);
#ifndef SP_GAME
extern saberMoveName_t pm_block_the_attack(int move);
extern int g_block_the_attack(int move);
extern saberMoveName_t PM_SaberBounceForAttack(int move);
#endif
extern void G_Stagger(gentity_t* hitEnt);
extern void g_fatigue_bp_knockaway(gentity_t* blocker);
#ifdef SP_GAME
extern void G_StaggerAttacker(gentity_t* atk);
extern void G_BounceAttacker(gentity_t* atk);
extern void WP_BlockPointsRegenerate(const gentity_t* self, const int override_amt);
extern saberMoveName_t PM_SaberBounceForAttack(int move);
#else
extern qboolean PM_SuperBreakLoseAnim(int anim);
extern qboolean WP_ButterFingers(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* other, const trace_t* tr);
#endif
extern qboolean PM_SaberInnonblockableAttack(int anim);
extern qboolean PM_SaberInSpecialAttack(int anim);
#ifdef SP_GAME
extern qboolean PM_SaberInKata(saberMoveName_t saberMove);
extern void WP_SaberClearDamageForEntNum(gentity_t* attacker, const int entityNum, const int saberNum, const int bladeNum);
extern cvar_t* d_slowmoaction;
extern void G_StartStasisEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f,
	int spin_time = 0);
extern void CGCam_BlockShakeSP(float intensity, int duration);
extern int G_GetParryForBlock(int block);
extern qboolean WP_SaberDisarmed(gentity_t* self, vec3_t throw_dir);
#else
extern int G_GetParryForBlock(int block);
extern qboolean WP_SaberMBlockDirection(gentity_t* self, vec3_t hitloc, const qboolean missileBlock);
extern qboolean WP_SaberBlockNonRandom(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberBouncedSaberDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberFatiguedParryDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
#endif
extern void WP_BlockPointsRegenerate_over_ride(const gentity_t* self, const int override_amt);
#ifdef SP_GAME
// Saber Blocks
extern qboolean WP_SaberMBlock(gentity_t* victim, gentity_t* attacker, int saberNum, int bladeNum);
extern qboolean WP_SaberParry(gentity_t* blocker, gentity_t* attacker, int saberNum, int bladeNum);
extern qboolean WP_SaberBlockedBounceBlock(gentity_t* blocker, gentity_t* attacker, int saberNum, int bladeNum);
extern qboolean WP_SaberFatiguedParry(gentity_t* blocker, gentity_t* attacker, int saberNum, int bladeNum);
#endif
void sab_beh_animate_heavy_slow_bounce_attacker(gentity_t* attacker);
#ifdef SP_GAME
extern cvar_t* g_DebugSaberCombat;
extern qboolean PM_InSaberLock(int anim);
#else
extern void G_StaggerAttacker(gentity_t* atk);
extern void G_BounceAttacker(gentity_t* atk);
extern void WP_SaberClearDamageForEntNum(gentity_t* attacker, const int entityNum, const int saberNum, const int bladeNum);
#endif
extern void g_do_m_block_response(const gentity_t* speaker_npc_self);
extern qboolean Rosh_BeingHealed(const gentity_t* self);
#ifdef SP_GAME
extern qboolean G_InCinematicSaberAnim(const gentity_t* self);
extern qboolean PM_SuperBreakLoseAnim(int anim);
///////////Defines////////////////

//////////Actions////////////////

static void sab_beh_saber_should_be_disarmed_attacker(gentity_t* attacker, const int saberNum)
{
	if (saberNum == 0)
	{
		//can only lose right-hand saber for now
		if (!(attacker->client->ps.saber[saberNum].saberFlags & SFL_NOT_DISARMABLE))
		{
			//knocked the saber right out of his hand!
			vec3_t throw_dir = { 0, 0, 350 };

			G_Stagger(attacker);

			WP_SaberDisarmed(attacker, throw_dir);
		}
	}
}

void SabBeh_SaberShouldBeDisarmedBlocker(gentity_t* blocker, const int saberNum)
{
	if (saberNum == 0)
	{
		//can only lose right-hand saber for now
		if (!(blocker->client->ps.saber[saberNum].saberFlags & SFL_NOT_DISARMABLE))
		{
			//knocked the saber right out of his hand!
			vec3_t throw_dir = { 0, 0, 350 };

			G_Stagger(blocker);

			WP_SaberDisarmed(blocker, throw_dir);
		}
	}
}
#else
//////////Defines////////////////

// (2026-12-23) An NPC his own AI moves, or a bot: where SP asks for an NPC. (MP asked for bots only, so an NPC got the
// reactions of a player.)
static qboolean sab_beh_ai_controlled(const gentity_t* ent)
{
	return (ent->NPC && !G_ControlledByPlayer(ent)) || (ent->r.svFlags & SVF_BOT) ? qtrue : qfalse;
}

extern qboolean G_IsMission(void); // g_ICARUScb.c
extern qboolean WP_SaberDisarmProtected(gentity_t* self); // w_saber.c

// (2026-12-23) Missions, as SP (g_spskill): on the easier skills whoever is worn out, player or NPC, keeps his saber the
// first time. From g_npcspskill 2 on, and outside Missions on every skill, it flies at once.
static qboolean sab_beh_disarm_protected(gentity_t* ent)
{
	return G_IsMission() && g_npcspskill.integer < 2 && WP_SaberDisarmProtected(ent) ? qtrue : qfalse;
}

// qfalse: he keeps it for now (sab_beh_disarm_protected)
static qboolean sab_beh_saber_should_be_disarmed_attacker(gentity_t* attacker, const gentity_t* blocker)
{
	static trace_t tr;

	if (!(attacker->client->saber[0].saberFlags & SFL_NOT_DISARMABLE))
	{
		if (sab_beh_disarm_protected(attacker))
		{
			return qfalse;
		}
		G_Stagger(attacker);

		WP_ButterFingers(&g_entities[attacker->client->ps.saberEntityNum], attacker, blocker, &tr);
	}
	return qtrue;
}

static void SabBeh_SaberShouldBeDisarmedBlocker(gentity_t* blocker, const gentity_t* attacker)
{
	static trace_t tr;

	if (!(blocker->client->saber[0].saberFlags & SFL_NOT_DISARMABLE))
	{
		if (sab_beh_disarm_protected(blocker))
		{
			return;
		}
		G_Stagger(blocker);

		WP_ButterFingers(&g_entities[blocker->client->ps.saberEntityNum], blocker, attacker, &tr);
	}
}
#endif

qboolean g_accurate_blocking(const gentity_t* blocker, const gentity_t* attacker, vec3_t hit_loc)
{
#ifdef SP_GAME
	vec3_t p_angles = {};
	vec3_t p_right = {};
	vec3_t parrier_move = { 0 };
	vec3_t hit_pos = {};
	vec3_t hit_flat = { 0 };

	// MP uses 0.0f tolerance
	const qboolean in_front_of_me =
		InFront(attacker->client->ps.origin,
			blocker->client->ps.origin,
			blocker->client->ps.viewangles,
			0.0f);

	// ------------------------------------------------------------
	// Manual block requirement (players only)
	// ------------------------------------------------------------
	if (blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker))
	{
		if (!((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0))
			return qfalse;
#else
	vec3_t p_angles = { 0 }, p_right = { 0 };
	vec3_t parrier_move = { 0 };
	vec3_t hit_pos = { 0 }, hit_flat = { 0 };

	// Slight tolerance so attacks slightly off-center can still be blocked
	const qboolean in_front_of_me =
		InFront(attacker->client->ps.origin,
			blocker->client->ps.origin,
			blocker->client->ps.viewangles,
			0.3f);

	// Player must be holding block (NPCs exempt)
	if (!(blocker->r.svFlags & SVF_BOT))
	{
		if (!(((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)))
			return qfalse;
#endif
	}

	// Cannot block from behind
	if (!in_front_of_me)
		return qfalse;

	// Already in knockaway → allow continued parry
	if (PM_SaberInKnockaway(blocker->client->ps.saberMove))
		return qtrue;

	// Cannot parry while kicking
	if (PM_KickingAnim(blocker->client->ps.legsAnim))
		return qfalse;

	// Cannot parry while transitioning or bouncing
#ifdef SP_GAME
	if (PM_SaberInNonIdleDamageMove(&blocker->client->ps)
		|| PM_SaberInBounce(blocker->client->ps.saberMove)
		|| BG_InSlowBounce(&blocker->client->ps))
		return qfalse;
#else
	if (PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex) ||
		PM_SaberInBounce(blocker->client->ps.saberMove) ||
		BG_InSlowBounce(&blocker->client->ps))
		return qfalse;
#endif

	// Cannot parry while ducked
	if (blocker->client->ps.pm_flags & PMF_DUCKED)
		return qfalse;

	// Cannot parry while knocked down
	if (PM_InKnockDown(&blocker->client->ps))
		return qfalse;

#ifdef SP_GAME
	// Held block too long → too slow to parry.
	// ManualblockStartTime is the time the block started (0 = not holding, e.g. NPCs), not a duration:
	// comparing it with 3000 made every accurate block fail once a map had run 3 seconds.
	if (blocker->client->ps.ManualblockStartTime > 0
		&& level.time - blocker->client->ps.ManualblockStartTime >= 3000)
		return qfalse;
#else
	// Held block too long → too slow to parry
	if (level.time - blocker->client->ps.ManualblockStartTime >= 3000)
		return qfalse;
#endif

	// ------------------------------------------------------------
	// Directional parry correctness
	// ------------------------------------------------------------

	// Vector from blocker to hit location
	VectorSubtract(hit_loc, blocker->client->ps.origin, hit_pos);

	// Blocker's right vector (yaw only)
	VectorSet(p_angles, 0, blocker->client->ps.viewangles[YAW], 0);
	AngleVectors(p_angles, NULL, p_right, NULL);

	// Flatten hit into blocker's local plane
	hit_flat[0] = 0;
	hit_flat[1] = DotProduct(p_right, hit_pos);

#ifdef SP_GAME
	// MP uses fixed -10 vertical offset
	hit_flat[2] = hit_pos[2] - 10;
#else
	hit_flat[2] = hit_pos[2] - (attacker->client->ps.viewheight * 0.25f);
#endif

	VectorNormalize(hit_flat);

	// Player's intended parry direction (usercmd: pers.cmd is never filled in SP, so the player never got a directional parry)
	parrier_move[0] = 0;
#ifdef SP_GAME
	parrier_move[1] = blocker->client->usercmd.rightmove;
	parrier_move[2] = -blocker->client->usercmd.forwardmove;
#else
	parrier_move[1] = blocker->client->pers.cmd.rightmove;
	parrier_move[2] = -blocker->client->pers.cmd.forwardmove;

	if (VectorLength(parrier_move) < 0.1f)
		return qfalse; // no directional input → no parry
#endif

	VectorNormalize(parrier_move);

	// ------------------------------------------------------------
	// Style-based threshold
	// ------------------------------------------------------------
	float threshold = 0.40f; // default

	switch (blocker->client->ps.SHR_saberAnimLevel)
	{
	case SS_FAST:
		threshold = 0.55f;
		break;

	case SS_STRONG:
		threshold = 0.35f;
		break;

	default:
		threshold = 0.40f;
		break;
	}

	const float block_dot = DotProduct(hit_flat, parrier_move);

	if (block_dot >= threshold)
		return qtrue;

#ifdef SP_GAME
	// ------------------------------------------------------------
	// NPC fallback (MP logic)
	// ------------------------------------------------------------
	if (blocker->NPC && !G_ControlledByPlayer(blocker))
	{
		if (NPC_PARRYRATE * g_spskill->integer > Q_irand(0, 999))
			return qtrue;
	}

	return qfalse;
}

static void sab_beh_add_mishap_attacker(gentity_t* attacker, const gentity_t* blocker, const int saberNum)
{
#else
	// ------------------------------------------------------------
	// NPC fallback
	// ------------------------------------------------------------
	if (blocker->r.svFlags & SVF_BOT)
	{
		if (BOT_PARRYRATE * botstates[blocker->s.number]->settings.skill > Q_irand(0, 999))
			return qtrue;
	}

	return qfalse;
}

static void sab_beh_add_mishap_attacker(gentity_t* attacker, const gentity_t* blocker)
{
#endif
	if (attacker->client->ps.SHR_blockPoints <= MISHAPLEVEL_NONE)
	{
		attacker->client->ps.SHR_blockPoints = MISHAPLEVEL_NONE;
	}
	else if (attacker->client->ps.saberFatigueChainCount <= MISHAPLEVEL_NONE)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_NONE;
	}
	else
	{
		//overflowing causes a full mishap.
		const int rand_num = Q_irand(0, 2);

		switch (rand_num)
		{
		case 0:
#ifdef SP_GAME
			if (blocker->NPC && !G_ControlledByPlayer(blocker)) //NPC only
			{
#else
			if (sab_beh_ai_controlled(blocker)) //NPC only
			{
#endif
				if (!Q_irand(0, 4))
				{
					//20% chance
					sab_beh_animate_heavy_slow_bounce_attacker(attacker);
#ifdef SP_GAME
					if (d_attackinfo->integer || g_DebugSaberCombat->integer && (attacker->NPC && !G_ControlledByPlayer(attacker)))
					{
						gi.Printf(S_COLOR_YELLOW"NPC Attacker staggering\n");
					}
				}
				else
				{
					sab_beh_saber_should_be_disarmed_attacker(attacker, saberNum);
					if (d_attackinfo->integer || g_DebugSaberCombat->integer && (attacker->NPC && !G_ControlledByPlayer(attacker)))
					{
						gi.Printf(S_COLOR_RED"NPC Attacker lost his saber\n");
					}
				}
			}
			else
			{
				sab_beh_saber_should_be_disarmed_attacker(attacker, saberNum);
				if (d_attackinfo->integer || g_DebugSaberCombat->integer && (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker)))
				{
					gi.Printf(S_COLOR_RED"Player Attacker lost his saber\n");
#else
					if (d_attackinfo.integer || g_DebugSaberCombat.integer && attacker->r.svFlags & SVF_BOT)
					{
						Com_Printf(S_COLOR_YELLOW"NPC Attacker staggering\n");
					}
				}
				else
				{
					sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
					if (d_attackinfo.integer || g_DebugSaberCombat.integer && attacker->r.svFlags & SVF_BOT)
					{
						Com_Printf(S_COLOR_RED"NPC Attacker lost his saber\n");
					}
				}
			}
			else
			{
				sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
				if (d_attackinfo.integer || g_DebugSaberCombat.integer && !(attacker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_RED"Player Attacker lost his saber\n");
#endif
				}
			}
			break;
		case 1:
		default: // 2026-11-10: case 2 did nothing, so a third of all full mishaps went unpunished
			sab_beh_animate_heavy_slow_bounce_attacker(attacker);
#ifdef SP_GAME
			if (d_attackinfo->integer || g_DebugSaberCombat->integer && (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker)))
			{
				gi.Printf(S_COLOR_RED"Player Attacker staggering\n");
			}
			break;
		}
	}
}

static void sab_beh_add_mishap_Fake_attacker(gentity_t* attacker, const gentity_t* blocker, const int saberNum)
{
#else
			if (d_attackinfo.integer || g_DebugSaberCombat.integer && !(attacker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_RED"Player Attacker staggering\n");
			}
			break;
		}
	}
}

static void sab_beh_add_mishap_Fake_attacker(gentity_t* attacker, const gentity_t* blocker)
{
#endif
	if (attacker->client->ps.SHR_blockPoints <= MISHAPLEVEL_NONE)
	{
		attacker->client->ps.SHR_blockPoints = MISHAPLEVEL_NONE;
	}
	else if (attacker->client->ps.saberFatigueChainCount <= MISHAPLEVEL_NONE)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_NONE;
	}
	else
	{
		//overflowing causes a full mishap.
		const int rand_num = Q_irand(0, 2);

		switch (rand_num)
		{
		case 0:
#ifdef SP_GAME
			if (blocker->NPC && !G_ControlledByPlayer(blocker)) //NPC only
			{
				if (!Q_irand(0, 4))
				{
					//20% chance
					sab_beh_saber_should_be_disarmed_attacker(attacker, saberNum);
					if (d_attackinfo->integer || g_DebugSaberCombat->integer && (attacker->NPC && !G_ControlledByPlayer(attacker)))
					{
						gi.Printf(S_COLOR_RED"NPC Attacker lost his saber\n");
#else
			if (sab_beh_ai_controlled(blocker)) //NPC only
			{
				if (!Q_irand(0, 4))
				{
					//20% chance
					sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
					if (d_attackinfo.integer || g_DebugSaberCombat.integer && attacker->r.svFlags & SVF_BOT)
					{
						Com_Printf(S_COLOR_RED"NPC Attacker lost his saber\n");
#endif
					}
				}
				else
				{
					sab_beh_animate_heavy_slow_bounce_attacker(attacker);
#ifdef SP_GAME
					if (d_attackinfo->integer || g_DebugSaberCombat->integer && (attacker->NPC && !G_ControlledByPlayer(attacker)))
					{
						gi.Printf(S_COLOR_YELLOW"NPC Attacker staggering\n");
					}
				}
			}
			else
			{
				sab_beh_saber_should_be_disarmed_attacker(attacker, saberNum);
				if (d_attackinfo->integer || g_DebugSaberCombat->integer && (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker)))
				{
					gi.Printf(S_COLOR_RED"Player Attacker lost his saber\n");
#else
					if (d_attackinfo.integer || g_DebugSaberCombat.integer && attacker->r.svFlags & SVF_BOT)
					{
						Com_Printf(S_COLOR_YELLOW"NPC Attacker staggering\n");
					}
				}
			}
			else
			{
				sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
				if (d_attackinfo.integer || g_DebugSaberCombat.integer && !(attacker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_RED"Player Attacker lost his saber\n");
#endif
				}
			}
			break;
		case 1:
		default: // 2026-11-10: case 2 did nothing, so a third of all parried feints went unpunished
			sab_beh_animate_heavy_slow_bounce_attacker(attacker);
#ifdef SP_GAME
			if (d_attackinfo->integer || g_DebugSaberCombat->integer && (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker)))
			{
				gi.Printf(S_COLOR_RED"Player Attacker staggering\n");
			}
			break;
		}
	}
}

static void sab_beh_add_mishap_blocker(gentity_t* blocker, const int saberNum)
{
#else
			if (d_attackinfo.integer || g_DebugSaberCombat.integer && !(attacker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_RED"Player Attacker staggering\n");
			}
			break;
		}
	}
}

static void sab_beh_add_mishap_blocker(gentity_t* blocker, const gentity_t* saberNum)
{
#endif
	if (blocker->client->ps.SHR_blockPoints <= MISHAPLEVEL_NONE)
	{
		blocker->client->ps.SHR_blockPoints = MISHAPLEVEL_NONE;
	}
	else if (blocker->client->ps.saberFatigueChainCount <= MISHAPLEVEL_NONE)
	{
		blocker->client->ps.saberFatigueChainCount = MISHAPLEVEL_NONE;
	}
	else
	{
		//overflowing causes a full mishap.
		const int rand_num = Q_irand(0, 2);

		switch (rand_num)
		{
		case 0:
			G_Stagger(blocker);
#ifdef SP_GAME
			if (d_blockinfo->integer || g_DebugSaberCombat->integer)
			{
				gi.Printf(S_COLOR_RED"blocker staggering\n");
			}
			break;
		case 1:
			if (blocker->NPC && !G_ControlledByPlayer(blocker)) //NPC only
			{
#else
			if (d_blockinfo.integer || g_DebugSaberCombat.integer)
				Com_Printf(S_COLOR_RED "blocker staggering\n");
			break;
		case 1:
			if (sab_beh_ai_controlled(blocker))
			{
#endif
				// 75% chance to disarm, 25% chance to stagger
				const int roll = Q_irand(0, 3);  // values: 0,1,2,3

				if (roll == 0)
				{
					// 25% chance
					G_Stagger(blocker);

					if (SHR_CVAR(d_blockinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
#ifdef SP_GAME
						gi.Printf(S_COLOR_YELLOW "NPC blocker staggering\n");
#else
						Com_Printf(S_COLOR_RED "NPC blocker staggering\n");
#endif
					}
				}
				else
				{
					// 75% chance
					SabBeh_SaberShouldBeDisarmedBlocker(blocker, saberNum);
					WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FATIGUE);

					if (SHR_CVAR(d_blockinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
#ifdef SP_GAME
						gi.Printf(S_COLOR_RED "NPC blocker lost his saber\n");
#else
						Com_Printf(S_COLOR_RED "NPC blocker lost his saber\n");
#endif
					}
				}
			}
			else
			{
				SabBeh_SaberShouldBeDisarmedBlocker(blocker, saberNum);
				if (SHR_CVAR(d_blockinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_RED"Player blocker lost his saber\n");
#else
					Com_Printf(S_COLOR_RED "Player blocker lost his saber\n");
#endif
				}
			}
			break;
		default:;
		}
	}
}

////////Attacker Bounces//////////

void sab_beh_animate_heavy_slow_bounce_attacker(gentity_t* attacker)
{
#ifndef SP_GAME
	G_StaggerAttacker(attacker);
#endif
	attacker->client->ps.userInt3 |= 1 << FLAG_SLOWBOUNCE;
	attacker->client->ps.userInt3 |= 1 << FLAG_OLDSLOWBOUNCE;
#ifdef SP_GAME
	G_StaggerAttacker(attacker);
#endif
}

static void sab_beh_animate_small_bounce(gentity_t* attacker)
{
#ifdef SP_GAME
	if (attacker->NPC && !G_ControlledByPlayer(attacker)) //NPC only
	{
#else
	if (sab_beh_ai_controlled(attacker)) // NPC / bot, as SP (an NPC took the player's branch: 2026-12-23)
	{
#endif
		attacker->client->ps.userInt3 |= 1 << FLAG_SLOWBOUNCE;
		attacker->client->ps.userInt3 |= 1 << FLAG_OLDSLOWBOUNCE;
		G_BounceAttacker(attacker);
	}
	else
	{
		attacker->client->ps.userInt3 |= 1 << FLAG_SLOWBOUNCE;
		attacker->client->ps.saberBounceMove = LS_D1_BR + (saberMoveData[attacker->client->ps.saberMove].startQuad - Q_BR);
		attacker->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	}
}

#ifndef SP_GAME
static void sab_beh_animate_heavy_slow_bounce_blocker(gentity_t* blocker, gentity_t* attacker)
{
	blocker->client->ps.userInt3 |= 1 << FLAG_SLOWBOUNCE;
	blocker->client->ps.userInt3 |= 1 << FLAG_OLDSLOWBOUNCE;

	G_AddEvent(blocker, Q_irand(EV_PUSHED1, EV_PUSHED3), 0);
	G_AddEvent(attacker, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 0);

	blocker->client->ps.saberBounceMove = pm_broken_parry_for_attack(blocker->client->ps.saberMove);
	blocker->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;
}
#endif

////////Blocker Bounces//////////

void sab_beh_animate_slow_bounce_blocker(gentity_t* blocker)
{
	blocker->client->ps.userInt3 |= 1 << FLAG_SLOWBOUNCE;
	blocker->client->ps.userInt3 |= 1 << FLAG_OLDSLOWBOUNCE;

	G_AddEvent(blocker, Q_irand(EV_PUSHED1, EV_PUSHED3), 0);

	blocker->client->ps.saberBounceMove = PM_BrokenParryForParry(G_GetParryForBlock(blocker->client->ps.saberBlocked));
	blocker->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;
}

////////Bounces//////////

#ifdef SP_GAME
static qboolean sab_beh_attack_blocked(gentity_t* attacker, gentity_t* blocker, const int saberNum, const qboolean force_mishap)
{
#else
static qboolean sab_beh_attack_blocked(gentity_t* attacker, gentity_t* blocker, const qboolean force_mishap)
{
#endif
	//if the attack is blocked -(Im the attacker)
	const qboolean m_blocking = blocker->client->ps.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING ? qtrue : qfalse;
	//perfect Blocking (Timed Block)

	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_MAX)
	{
		//hard mishap.

#ifdef SP_GAME
		if (attacker->NPC && !G_ControlledByPlayer(attacker)) //NPC only
		{
			if (!Q_irand(0, 4))
			{
				//20% chance
				sab_beh_add_mishap_attacker(attacker, blocker, saberNum);
#else
		if (sab_beh_ai_controlled(attacker)) //NPC only
		{
			if (!Q_irand(0, 4))
			{
				//20% chance
				sab_beh_add_mishap_attacker(attacker, blocker);
#endif
			}
			else
			{
				sab_beh_animate_heavy_slow_bounce_attacker(attacker);
			}
			if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_GREEN"Attacker npc is fatigued\n");
#else
				Com_Printf(S_COLOR_GREEN"Attacker npc is fatigued\n");
#endif
			}

			attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MIN;
		}
		else
		{
			if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_GREEN"Attacker player is fatigued\n");
			}
			sab_beh_add_mishap_attacker(attacker, blocker, saberNum);
#else
				Com_Printf(S_COLOR_GREEN"Attacker player is fatigued\n");
			}
			sab_beh_add_mishap_attacker(attacker, blocker);
#endif
		}
		return qtrue;
	}
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
	{
		//slow bounce
#ifdef SP_GAME
		if (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker))
		{
#else
		if (!sab_beh_ai_controlled(attacker))
		{
#endif
			sab_beh_animate_heavy_slow_bounce_attacker(attacker);
		}
		else
		{
			sab_beh_animate_small_bounce(attacker);
		}

#ifdef SP_GAME
		if (attacker->NPC && !G_ControlledByPlayer(attacker)) //NPC only
		{
#else
		if (sab_beh_ai_controlled(attacker)) //NPC only
		{
#endif
			attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
		}

		if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
#ifdef SP_GAME
			if (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker))
			{
				gi.Printf(S_COLOR_GREEN"player attack stagger\n");
			}
			else
			{
				gi.Printf(S_COLOR_GREEN"npc attack stagger\n");
#else
			if (!(attacker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_GREEN"player attack stagger\n");
			}
			else
			{
				Com_Printf(S_COLOR_GREEN"npc attack stagger\n");
#endif
			}
		}
		return qtrue;
	}
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_LIGHT)
	{
		//slow bounce
		sab_beh_animate_small_bounce(attacker);

		if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
#ifdef SP_GAME
			if (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker))
			{
				gi.Printf(S_COLOR_GREEN"player light blocked bounce\n");
			}
			else
			{
				gi.Printf(S_COLOR_GREEN"npc light blocked bounce\n");
#else
			if (!(attacker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_GREEN"player light blocked bounce\n");
			}
			else
			{
				Com_Printf(S_COLOR_GREEN"npc light blocked bounce\n");
#endif
			}
		}
		return qtrue;
	}
	if (force_mishap)
	{
		//two attacking sabers bouncing off each other
		sab_beh_animate_small_bounce(attacker);
		sab_beh_animate_small_bounce(blocker);

		if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
#ifdef SP_GAME
			if (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker))
			{
				gi.Printf(S_COLOR_GREEN"player two attacking sabers bouncing off each other\n");
			}
			else
			{
				gi.Printf(S_COLOR_GREEN"npc two attacking sabers bouncing off each other\n");
#else
			if (!(attacker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_GREEN"player two attacking sabers bouncing off each other\n");
			}
			else
			{
				Com_Printf(S_COLOR_GREEN"npc two attacking sabers bouncing off each other\n");
#endif
			}
		}
		return qtrue;
	}
	if (!m_blocking)
	{
		if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
#ifdef SP_GAME
			if (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker))
			{
				gi.Printf(S_COLOR_GREEN"player blocked bounce\n");
			}
			else
			{
				gi.Printf(S_COLOR_GREEN"npc blocked bounce\n");
#else
			if (!(attacker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_GREEN"player blocked bounce\n");
			}
			else
			{
				Com_Printf(S_COLOR_GREEN"npc blocked bounce\n");
#endif
			}
		}
		sab_beh_animate_small_bounce(attacker);
	}
	return qtrue;
}

static void sab_beh_add_balance(const gentity_t* self, int amount)
{
	if (!WalkCheck(self))
	{
		//running or moving very fast, can't balance as well
		if (amount > 0)
		{
			amount *= 2;
		}
		else
		{
			amount = amount * .5f;
		}
	}

	self->client->ps.saberFatigueChainCount += amount;

	if (self->client->ps.saberFatigueChainCount < MISHAPLEVEL_NONE)
	{
		self->client->ps.saberFatigueChainCount = MISHAPLEVEL_NONE;
	}
#ifdef SP_GAME
	else if (self->client->ps.saberFatigueChainCount >= MISHAPLEVEL_OVERLOAD)
	{
#else
	else if (self->client->ps.saberFatigueChainCount > MISHAPLEVEL_OVERLOAD)
	{
#endif
		self->client->ps.saberFatigueChainCount = MISHAPLEVEL_MAX;
	}
}

#ifndef SP_GAME
//////////Actions////////////////

// 2026-11-10 (DH: MP had saber locks a little too often): g_saberLockRandomNess as in SJE SP, 0 = rarely (default),
// 1 = sometimes, 2 = often. A feint caught by the other blade: 1 in 4 / 1 in 2 / always (it was always). A plain clash:
// never / g_saberLockFactor in 20 (as before) / twice that.
qboolean WP_SaberLockChance(const qboolean fake_lock)
{
	const int how_often = g_saberLockRandomNess.integer;

	if (g_debugSaberLocks.integer)
	{
		return qtrue;
	}
	if (fake_lock)
	{
		if (how_often >= 2)
		{
			return qtrue;
		}
		return Q_irand(0, how_often >= 1 ? 1 : 3) == 0 ? qtrue : qfalse;
	}
	if (how_often <= 0)
	{
		return qfalse;
	}
	return Q_irand(1, 20) < (g_saberLockFactor.integer - 1) * (how_often >= 2 ? 2 : 1) + 1 ? qtrue : qfalse;
}
#endif

//////////Actions////////////////

/////////Functions//////////////

// 2026-11-10 (audit fix): this took one saberNum, the saber of the fighter that made the hit, and used it for both
// fighters (disarm + mishap). Now each side gets its own: the hitter's saberNum and 0 (main saber) for the other one.
// 2026-11-11 (DH): players pay less block points for blocking saber attacks (NPCs pay the full cost). Used for every
// block point cost of the blocker in sab_beh_attack_vs_attack and sab_beh_block_vs_attack. 1.0f = as before.
/////////Functions//////////////

// 2026-11-11 (DH): players pay less block points for blocking saber attacks (NPCs and bots pay the full cost). Used for
// every block point cost of the blocker in sab_beh_attack_vs_attack and sab_beh_block_vs_attack. 1.0f = as before.
#define SABER_PLAYER_BLOCK_COST_SCALE	0.5f

static void WP_SaberBlockerBlockPoints(gentity_t* blocker, const int cost)
{
	int final_cost = cost;

#ifdef SP_GAME
	if (blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker))
	{
#else
	if (blocker->s.number >= 0 && blocker->s.number < MAX_CLIENTS && !(blocker->r.svFlags & SVF_BOT))
	{
#endif
		final_cost = (int)(cost * SABER_PLAYER_BLOCK_COST_SCALE + 0.5f);
		if (cost > 0 && final_cost < 1)
		{
			final_cost = 1;
		}
	}
	PM_AddBlockFatigue(&blocker->client->ps, final_cost);
}

#ifdef SP_GAME
// ---------------------------------------------------------------------------------------------------------------
// g_saberClashParry (2026-12-12, after the KotOR:CE clash-run parry ramp): every saber clash (both blades attacking,
// sab_beh_attack_vs_attack) adds to an unbroken clash run between the same two fighters. On its next swing decision
// an AI fighter (saber NPC) rolls once per clash to hold the swing and guard instead, so the enemy's next swing
// meets a parry (and the riposte it opens): chance = clashes x g_saberClashParryStep (5), scaled by skill
// (x0.5 / 0.75 / 1 / 1.25) and capped at g_saberClashParryMax (75). The run ends on a block or parry (not a clash),
// another opponent, 2 s without a clash, damage, a Force power, a kick, a knockdown, a saber lock or death.
// Player controls, block points and fatigue are not changed. g_DebugSaberCombat prints each roll.
// ---------------------------------------------------------------------------------------------------------------
extern cvar_t* g_saberClashParry;
extern cvar_t* g_saberClashParryStep;
extern cvar_t* g_saberClashParryMax;
extern cvar_t* g_spskill;
extern cvar_t* g_DebugSaberCombat;
#endif

// ---------------------------------------------------------------------------------------------------------------
// g_saberClashParry (2026-12-12, after the KotOR:CE clash-run parry ramp): every saber clash (both blades attacking,
// sab_beh_attack_vs_attack) adds to an unbroken clash run between the same two fighters. On its next swing decision
// an AI fighter (saber NPC, MP bot) rolls once per clash to hold the swing and guard instead, so the enemy's next swing
// meets a parry (and the riposte it opens): chance = clashes x g_saberClashParryStep (5), scaled by skill
// (x0.5 / 0.75 / 1 / 1.25) and capped at g_saberClashParryMax (75). The run ends on a block or parry (not a clash),
// another opponent, 2 s without a clash, damage, a Force power, a kick, a knockdown, a saber lock or death.
// Player controls, block points and fatigue are not changed. g_DebugSaberCombat prints each roll.
// ---------------------------------------------------------------------------------------------------------------
extern qboolean PM_KickingAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
#ifdef SP_GAME
int G_DynSkill(int base);
#else
static int WP_SaberAISkill(const gentity_t* ent);
#endif
#define CLASHRUN_GAP	2000	// ms without a clash ends the run
#define CLASHRUN_SAME	200		// ms: the blades still touching from the same clash
#define CLASHRUN_AFTER	350		// ms: block contacts this soon after a clash are its own bounce, not a parry
static int clashrun_opp[MAX_GENTITIES];		// opponent's entity number + 1 (0 = no run)
static int clashrun_count[MAX_GENTITIES];
static int clashrun_time[MAX_GENTITIES];
static int clashrun_health[MAX_GENTITIES];
static int clashrun_force[MAX_GENTITIES];
static int clashrun_rolled[MAX_GENTITIES];
static int clashrun_hold[MAX_GENTITIES];
static int clashrun_serial;

static qboolean WP_SaberClashRunEnt(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_GENTITIES ? qtrue : qfalse;
}

static void WP_SaberClashRunClear(const int n)
{
	clashrun_opp[n] = clashrun_count[n] = clashrun_rolled[n] = clashrun_hold[n] = 0;
}

static void WP_SaberClashRunNoteOne(const gentity_t* self, const gentity_t* other)
{
	const int n = self->s.number;

	if (clashrun_opp[n] != other->s.number + 1 || clashrun_time[n] > level.time
		|| level.time - clashrun_time[n] > CLASHRUN_GAP)
	{//a new run
		WP_SaberClashRunClear(n);
		clashrun_opp[n] = other->s.number + 1;
	}
	else if (level.time - clashrun_time[n] < CLASHRUN_SAME)
	{//still the same clash
		return;
	}
	clashrun_count[n]++;
	clashrun_time[n] = level.time;
	clashrun_health[n] = self->health;
	clashrun_force[n] = self->client->ps.SHR_forcePowersActive;
}

static void WP_SaberClashRunNote(const gentity_t* a, const gentity_t* b)
{
	if (!WP_SaberClashRunEnt(a) || !WP_SaberClashRunEnt(b) || a == b)
	{
		return;
	}
	clashrun_serial++;
	WP_SaberClashRunNoteOne(a, b);
	WP_SaberClashRunNoteOne(b, a);
}

static void WP_SaberClashRunBreak(const gentity_t* ent)
{
	if (WP_SaberClashRunEnt(ent) && clashrun_count[ent->s.number]
		&& level.time - clashrun_time[ent->s.number] >= CLASHRUN_AFTER)
	{
		WP_SaberClashRunClear(ent->s.number);
	}
}

// the clashes in self's unbroken run against enemy (0 = none, or it just broke)
static int WP_SaberClashRunCount(const gentity_t* self, const gentity_t* enemy)
{
	const int keep_force = ~(1 << FP_LEVITATION); //a Force jump doesn't break it
	int n, e;
	qboolean broken;

	if (!WP_SaberClashRunEnt(self) || !WP_SaberClashRunEnt(enemy))
	{
		return 0;
	}
	n = self->s.number;
	e = enemy->s.number;
	if (!clashrun_count[n])
	{
		return 0;
	}
	broken = clashrun_opp[n] != e + 1 || clashrun_time[n] > level.time || level.time - clashrun_time[n] > CLASHRUN_GAP
		|| self->health <= 0 || enemy->health <= 0 || self->health < clashrun_health[n]
		|| self->client->ps.SHR_forcePowersActive & ~clashrun_force[n] & keep_force
		|| self->client->ps.saberLockTime > level.time || enemy->client->ps.saberLockTime > level.time
		|| PM_InKnockDown(&self->client->ps) || PM_InKnockDown(&enemy->client->ps)
		|| PM_KickingAnim(self->client->ps.legsAnim) || PM_KickingAnim(enemy->client->ps.legsAnim) ? qtrue : qfalse;
	if (!broken && clashrun_opp[e] == n + 1)
	{//his side of the same run: his damage or Force power breaks it too
		broken = enemy->health < clashrun_health[e] || enemy->client->ps.SHR_forcePowersActive & ~clashrun_force[e] & keep_force
			? qtrue : qfalse;
	}
	if (broken)
	{
		if (clashrun_opp[e] == n + 1)
		{
			WP_SaberClashRunClear(e);
		}
		WP_SaberClashRunClear(n);
		return 0;
	}
	return clashrun_count[n];
}

// AI swing decision (AI_Jedi.c Jedi_AttackDecide): qtrue = hold the swing and guard for the enemy's next one
qboolean WP_SaberClashParryHold(gentity_t* self, const gentity_t* enemy)
{
	static const float skill_scale[4] = { 0.5f, 0.75f, 1.0f, 1.25f };
	int n, count, chance, cap;
	qboolean hold;

#ifdef SP_GAME
	if (!g_saberClashParry || !g_saberClashParry->integer || !WP_SaberClashRunEnt(self) || !WP_SaberClashRunEnt(enemy))
	{
#else
	if (!g_saberClashParry.integer || !WP_SaberClashRunEnt(self) || !WP_SaberClashRunEnt(enemy))
	{
#endif
		return qfalse;
	}
	n = self->s.number;
	count = WP_SaberClashRunCount(self, enemy);
#ifdef SP_GAME
	if (count <= 0 || self->client->ps.saberRiposteTime > level.time)
	{//no run, or a riposte window is open: take it
#else
	if (count <= 0 || self->client->ps.userInt3 & 1 << FLAG_RIPOSTEREADY)
	{//no run, or a riposte window is open: take it
#endif
		clashrun_hold[n] = 0;
		return qfalse;
	}
	if (clashrun_hold[n] > level.time)
	{
		return qtrue;
	}
	if (clashrun_rolled[n] >= count)
	{//one roll per clash
		return qfalse;
	}
	clashrun_rolled[n] = count;
#ifdef SP_GAME
	cap = g_saberClashParryMax ? g_saberClashParryMax->integer : 75;
	cap = cap < 0 ? 0 : cap > 100 ? 100 : cap;
	chance = (int)(count * (g_saberClashParryStep ? g_saberClashParryStep->integer : 5) * skill_scale[G_DynSkill(g_spskill->integer < 0 ? 0 : g_spskill->integer > 3 ? 3 : g_spskill->integer) & 3] + 0.5f);
#else
	cap = g_saberClashParryMax.integer;
	cap = cap < 0 ? 0 : cap > 100 ? 100 : cap;
	chance = (int)(count * g_saberClashParryStep.integer * skill_scale[WP_SaberAISkill(self) & 3] + 0.5f);
#endif
	chance = chance < 0 ? 0 : chance > cap ? cap : chance;
	hold = Q_irand(1, 100) <= chance ? qtrue : qfalse;
	if (hold)
	{
		clashrun_hold[n] = level.time + Q_irand(600, 900);
	}
#ifdef SP_GAME
	if (g_DebugSaberCombat && g_DebugSaberCombat->integer)
	{
		gi.Printf("(%d) CLASH x%d: %s parry %d%% -> %s\n", level.time, count, self->NPC_type ? self->NPC_type : "npc", chance, hold ? "PARRY" : "swing");
#else
	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("(%d) CLASH x%d: %s parry %d%% -> %s\n", level.time, count, (self->r.svFlags & SVF_BOT) ? self->client->pers.netname : self->NPC_type ? self->NPC_type : "npc", chance, hold ? "PARRY" : "swing");
#endif
	}
	return hold;
}

static qboolean sab_beh_attack_vs_block_body(gentity_t* attacker, gentity_t* blocker, const int saberNum, const int bladeNum, vec3_t hit_loc);

qboolean sab_beh_attack_vs_block(gentity_t* attacker, gentity_t* blocker, const int saberNum, const int bladeNum, vec3_t hit_loc)
{
	const int serial = clashrun_serial;
	const qboolean result = sab_beh_attack_vs_block_body(attacker, blocker, saberNum, bladeNum, hit_loc);

	if (serial == clashrun_serial)
	{//g_saberClashParry: a block or parry, not a clash: both fighters' clash runs end
		WP_SaberClashRunBreak(attacker);
		WP_SaberClashRunBreak(blocker);
	}
	return result;
}

#ifdef SP_GAME
static qboolean sab_beh_attack_vs_attack(gentity_t* attacker, gentity_t* blocker, const int attacker_saber, const int blocker_saber)
{
#else
static qboolean sab_beh_attack_vs_attack(gentity_t* attacker, gentity_t* blocker)
{
#endif
	WP_SaberClashRunNote(attacker, blocker); // g_saberClashParry: one more clash in their run

	//set the saber behavior for two attacking blades hitting each other
	const qboolean atkfake = attacker->client->ps.userInt3 & 1 << FLAG_ATTACKFAKE ? qtrue : qfalse;
	const qboolean otherfake = blocker->client->ps.userInt3 & 1 << FLAG_ATTACKFAKE ? qtrue : qfalse;

	if (atkfake && !otherfake)
	{
		//self is solo faking
		//set self
		sab_beh_add_balance(attacker, MPCOST_PARRIED);
		//set otherOwner

#ifdef SP_GAME
		if (WP_SabersCheckLock(attacker, blocker))
		{
#else
		if (WP_SaberLockChance(qtrue) && WP_SabersCheckLock(attacker, blocker))
		{
#endif
			attacker->client->ps.userInt3 |= 1 << FLAG_SABERLOCK_ATTACKER;
			attacker->client->ps.saberBlocked = BLOCKED_NONE;
			blocker->client->ps.saberBlocked = BLOCKED_NONE;
		}
		sab_beh_add_balance(blocker, -MPCOST_PARRIED);
	}
	else if (!atkfake && otherfake)
	{
		//only otherOwner is faking
		//set self
#ifdef SP_GAME
		if (WP_SabersCheckLock(blocker, attacker))
		{
#else
		if (WP_SaberLockChance(qtrue) && WP_SabersCheckLock(blocker, attacker))
		{
#endif
			attacker->client->ps.saberBlocked = BLOCKED_NONE;
			blocker->client->ps.userInt3 |= 1 << FLAG_SABERLOCK_ATTACKER;
			blocker->client->ps.saberBlocked = BLOCKED_NONE;
		}
		sab_beh_add_balance(attacker, -MPCOST_PARRIED);
		//set otherOwner
		sab_beh_add_balance(blocker, MPCOST_PARRIED);
	}
	else if (atkfake && otherfake)
	{
		//both faking
		//set self
#ifdef SP_GAME
		if (WP_SabersCheckLock(attacker, blocker))
		{
#else
		if (WP_SaberLockChance(qtrue) && WP_SabersCheckLock(attacker, blocker))
		{
#endif
			attacker->client->ps.userInt3 |= 1 << FLAG_SABERLOCK_ATTACKER;
			attacker->client->ps.saberBlocked = BLOCKED_NONE;

			blocker->client->ps.userInt3 |= 1 << FLAG_SABERLOCK_ATTACKER;
			blocker->client->ps.saberBlocked = BLOCKED_NONE;
		}
		sab_beh_add_balance(attacker, MPCOST_PARRIED);
		//set otherOwner
		sab_beh_add_balance(blocker, MPCOST_PARRIED);
	}
#ifdef SP_GAME
	else if (PM_SaberInKata(static_cast<saberMoveName_t>(attacker->client->ps.saberMove)))
	{
#else
	else if (PM_SaberInKata(attacker->client->ps.saberMove))
	{
#endif
		sab_beh_add_balance(attacker, MPCOST_PARRIED);
		//set otherOwner
		sab_beh_add_balance(blocker, -MPCOST_PARRIED);

		if (blocker->client->ps.SHR_blockPoints < BLOCKPOINTS_TEN)
		{
			//Low points = bad blocks
#ifdef SP_GAME
			SabBeh_SaberShouldBeDisarmedBlocker(blocker, blocker_saber);
#else
			SabBeh_SaberShouldBeDisarmedBlocker(blocker, attacker);
#endif
			WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FATIGUE);
		}
		else
		{
			//Low points = bad blocks
			G_Stagger(blocker);
			WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_TEN, qfalse));
		}
	}
#ifdef SP_GAME
	else if (PM_SaberInKata(static_cast<saberMoveName_t>(blocker->client->ps.saberMove)))
	{
#else
	else if (PM_SaberInKata(blocker->client->ps.saberMove))
	{
#endif
		sab_beh_add_balance(attacker, -MPCOST_PARRIED);
		//set otherOwner
		sab_beh_add_balance(blocker, MPCOST_PARRIED);

		if (attacker->client->ps.SHR_blockPoints < BLOCKPOINTS_TEN)
		{
			//Low points = bad blocks
#ifdef SP_GAME
			sab_beh_saber_should_be_disarmed_attacker(attacker, attacker_saber);
#else
			sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
#endif
			WP_BlockPointsRegenerate_over_ride(attacker, BLOCKPOINTS_FATIGUE);
		}
		else
		{
			//Low points = bad blocks
			G_Stagger(attacker);
			PM_AddBlockFatigue(&attacker->client->ps, WP_ClassBlockPointCost(attacker, BLOCKPOINTS_TEN, qfalse)); // 2026-11-10: class cost, as the other kata branch (was a flat 10)
		}
	}
	else
	{
		//either both are faking or neither is faking.  Either way, it's canceled out
		//set self
		sab_beh_add_balance(attacker, MPCOST_PARRIED);
		//set otherOwner
		sab_beh_add_balance(blocker, MPCOST_PARRIED);

#ifdef SP_GAME
		sab_beh_attack_blocked(attacker, blocker, attacker_saber, qtrue);

		sab_beh_attack_blocked(blocker, attacker, blocker_saber, qtrue);
	}
	return qtrue;
}

// Saber AI tactics (g_saberAITactics 1, SJE SP, 2026-11-09): feints and taunts for saber NPCs, used against the player
// now and then, never spammed. AI_Jedi.cpp (kicks / slaps / taunts) and bg_pmove.cpp (feints) call these.
extern cvar_t* g_saberAITactics;
extern bool in_camera;
#else
		sab_beh_attack_blocked(attacker, blocker, qtrue);

		sab_beh_attack_blocked(blocker, attacker, qtrue);
	}
	return qtrue;
}
#endif

// Saber combat refinement (SJE SP item 287, 2026-11-09), MP port: the same perfect parry / riposte / adaptive AI /
// feints / taunts as SJE SP. MP "AI" is a saber NPC or a bot, a "player" is a human client.
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInAttack(int move);
#ifndef SP_GAME
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_InKnockDown(const playerState_t* ps);
#endif
static int saber_feint_next[MAX_GENTITIES];
static int saber_taunt_want[MAX_GENTITIES];

#ifdef SP_GAME
static qboolean WP_SaberAIIsPlayer(const gentity_t* ent)
{
	return ent && ent->client && (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) ? qtrue : qfalse;
#else
static qboolean WP_SaberAIIsHuman(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT)
		&& !ent->NPC ? qtrue : qfalse;
}

static qboolean WP_SaberAIIsAI(const gentity_t* ent)
{
	return ent && ent->client && ((ent->NPC && !G_ControlledByPlayer(ent)) || (ent->r.svFlags & SVF_BOT)) ? qtrue : qfalse;
}

// 0 (easy) .. 3 (hardest): NPCs g_npcspskill, bots their skill (1-5)
static int WP_SaberAISkill(const gentity_t* ent)
{
	int skill = G_DynSkill(g_npcspskill.integer); // g_dynamicDifficulty (bots below use their own skill)
	if (ent && (ent->r.svFlags & SVF_BOT) && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS && botstates[ent->s.number])
	{
		skill = (int)botstates[ent->s.number]->settings.skill - 2;
	}
	return skill < 0 ? 0 : skill > 3 ? 3 : skill;
#endif
}

// Is he turtling: guard up (holding block, or in a parry) and not swinging?
qboolean WP_SaberAIEnemyTurtling(const gentity_t* enemy)
{
#ifndef SP_GAME
	const playerState_t* ps = NULL;
#endif
	if (!enemy || !enemy->client || enemy->health <= 0)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const playerState_t* ps = &enemy->client->ps;
#else
	ps = &enemy->client->ps;
#endif
	if (PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove))
	{
		return qfalse;
	}
	return (ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK | 1 << MBF_HOLDINGBLOCKANDATTACK | 1 << MBF_NPCBLOCKING))
		|| PM_SaberInParry(ps->saberMove) ? qtrue : qfalse;
}

#ifdef SP_GAME
// Feint: a saber NPC whose swing wind-up (LS_S_*) is ending, against a player who turtles within 128 units, sometimes
// cuts the swing and comes in from another side (PM_DoFake, as the player's attack + use fake; it costs the NPC one
// mishap level like any fake). Chance 25% (Padawan) .. 55% (Jedi Master); a feint can only follow 15 s (Padawan) ..
// 9 s (Jedi Master) after the last one, and a failed roll waits 1.5 s before it is rolled again.
// Saber read pack (2026-11-22, AI audit items 5-7; g_saberAITurtleBreak, g_saberAISpamPunish, g_saberAIFinisher, each
// archived, 1 = on, 0 = off). Saber NPCs (and MP bots) read the player over time, not only the current frame:
// - Turtle break: the longer the player holds block (ps.ManualBlockingTime), the harder they work to open him up:
//   from 1.5 s feints come more often (+20%, half the cooldown), from 3 s kicks / front slaps skip the rank and
//   aggression rolls, from 4.5 s a force push (8-12 s apart; AI_Jedi Jedi_AttackDecide).
// - Spam punish: a player who started 4 or more swings in the last 3 s is treated as a tired swing spammer: the NPC
//   keeps its guard against him (Jedi_DefendFirst / Bot_SaberDefendFirst) and lets his fatigue and bounces break him.
// - Finisher: an NPC parrying an enemy who is worn down (30 or fewer block points, or fatigue at the HUD flash level)
//   attacks straight out of the parry / knockaway: break the guard first, then go for the kill.
static cvar_t* g_saberAITurtleBreak = nullptr;
static cvar_t* g_saberAISpamPunish = nullptr;
static cvar_t* g_saberAIFinisher = nullptr;
#endif

// Feint (g_saberAITactics): a saber NPC or bot whose swing wind-up (LS_S_*) is ending, against a player who turtles
// within 128 units, sometimes cuts the swing and comes in from another side (PM_DoFake, as the player's attack + use fake;
// it costs the NPC one mishap level like any fake). Chance 25% (easy) .. 55% (hardest); a feint can only follow 15 s ..
// 9 s after the last one, and a failed roll waits 1.5 s before it is rolled again. Bots too since 2026-11-09 (their
// enemy is the bot AI's current enemy).
// Saber read pack (2026-11-22, AI audit items 5-7; g_saberAITurtleBreak, g_saberAISpamPunish, g_saberAIFinisher, each
// archived, 1 = on, 0 = off). Saber NPCs (and MP bots) read the player over time, not only the current frame:
// - Turtle break: the longer the player holds block (ps.ManualBlockingTime), the harder they work to open him up:
//   from 1.5 s feints come more often (+20%, half the cooldown), from 3 s kicks / front slaps skip the rank and
//   aggression rolls, from 4.5 s a force push (8-12 s apart; AI_Jedi Jedi_AttackDecide).
// - Spam punish: a player who started 4 or more swings in the last 3 s is treated as a tired swing spammer: the NPC
//   keeps its guard against him (Jedi_DefendFirst / Bot_SaberDefendFirst) and lets his fatigue and bounces break him.
// - Finisher: an NPC parrying an enemy who is worn down (30 or fewer block points, or fatigue at the HUD flash level)
//   attacks straight out of the parry / knockaway: break the guard first, then go for the kill.
static int saber_swing_times[MAX_CLIENTS][4];

#ifdef SP_GAME
static int WP_SaberAIReadCvar(cvar_t*& cv, const char* name)
{
	if (!cv)
	{
		cv = gi.cvar(name, "1", CVAR_ARCHIVE);
	}
	return cv ? cv->integer : 0;
}
#endif

// PM_SetSaberMove (through WP_SaberAIAdaptRecord): a player-slot client started an attack
static void WP_SaberAISwingNote(const int client)
{
#ifndef SP_GAME
	int i = 0;
#endif
	if (client < 0 || client >= MAX_CLIENTS)
	{
		return;
	}
#ifdef SP_GAME
	for (int i = 3; i > 0; i--)
	{
#else
	for (i = 3; i > 0; i--)
	{
#endif
		saber_swing_times[client][i] = saber_swing_times[client][i - 1];
	}
	saber_swing_times[client][0] = level.time;
}

// ms the enemy has been holding block (turtling), 0 = not turtling or turtle break off
int WP_SaberAITurtleTime(const gentity_t* enemy)
{
#ifdef SP_GAME
	if (WP_SaberAIReadCvar(g_saberAITurtleBreak, "g_saberAITurtleBreak") == 0 || !WP_SaberAIEnemyTurtling(enemy))
	{
		return 0;
	}
	const int start = enemy->client->ps.ManualBlockingTime;
#else
	int start = 0;
	if (!g_saberAITurtleBreak.integer || !WP_SaberAIEnemyTurtling(enemy))
	{
		return 0;
	}
	start = enemy->client->ps.ManualBlockingTime;
#endif
	return start > 0 && start <= level.time ? level.time - start : 0;
}

// 4 or more swings started in the last 3 s (player-slot clients)
qboolean WP_SaberAISpamming(const gentity_t* enemy)
{
#ifdef SP_GAME
	if (WP_SaberAIReadCvar(g_saberAISpamPunish, "g_saberAISpamPunish") == 0 || !enemy || enemy->s.number < 0
		|| enemy->s.number >= MAX_CLIENTS)
	{
		return qfalse;
	}
	const int oldest = saber_swing_times[enemy->s.number][3];
#else
	int oldest = 0;
	if (!g_saberAISpamPunish.integer || !enemy || enemy->s.number < 0 || enemy->s.number >= MAX_CLIENTS)
	{
		return qfalse;
	}
	oldest = saber_swing_times[enemy->s.number][3];
#endif
	return oldest > 0 && oldest <= level.time && level.time - oldest <= 3000 ? qtrue : qfalse;
}

#ifdef SP_GAME
qboolean WP_SaberAIFinisherOn()
{
	return WP_SaberAIReadCvar(g_saberAIFinisher, "g_saberAIFinisher") ? qtrue : qfalse;
}
#else
qboolean WP_SaberAIFinisherOn(void)
{
	return g_saberAIFinisher.integer ? qtrue : qfalse;
}
#endif

// ---------------------------------------------------------------------------------------------------------------
// g_dynamicDifficulty (2026-11-22, AI audit item 22; archived, default 0 = off; DH: adaptive difficulty without
// obvious cheating). Reads how the player is doing on this map and moves the NPCs' EFFECTIVE skill at most one step
// either way around the chosen difficulty (SP g_spskill; MP g_npcspskill, Missions only, human players, bots
// excluded). Only things a player can't easily spot use it: NPC reaction delay and aim error (NPC_combat.c) and the
// saber AI's skill reads (defend-first hold chance, stab-down / DFA reaction, feint chance, ...). Never NPC health or
// damage. It moves only after a player death (about one step easier per three deaths) or at the end of each 60 s of
// play (a little harder after 2+ kills with 75%+ health left, a little easier below 25% health with no kill), and it
// resets on a new map. Not in the save game: a reload keeps it (the game DLL stays loaded), a new map or quitting resets
// it. g_dynamicDifficultyDebug 1 prints every change.
static float dd_level; // -1 .. +1; the skill step is -1 / 0 / +1 at -0.5 / +0.5
static char dd_map[MAX_QPATH];
static int dd_windowStart;
static int dd_windowKills;
static int dd_lastDeath[MAX_GENTITIES];

#ifdef SP_GAME
static int G_DynCvar(cvar_t*& cv, const char* name)
{
	if (!cv)
	{
		cv = gi.cvar(name, "0", CVAR_ARCHIVE);
	}
	return cv ? cv->integer : 0;
}
static cvar_t* g_dynamicDifficulty = nullptr;
static cvar_t* g_dynamicDifficultyDebug = nullptr;

static void G_DynDiffMapCheck()
{
#else
static qboolean G_DynHuman(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT)
		&& ent->client->pers.connected == CON_CONNECTED && ent->client->sess.sessionTeam != TEAM_SPECTATOR ? qtrue : qfalse;
}

static qboolean G_DynOn(void)
{
	return g_dynamicDifficulty.integer && level.gametype == GT_SINGLE_PLAYER ? qtrue : qfalse;
}

static void G_DynDiffMapCheck(void)
{
#endif
	if (Q_stricmp(dd_map, level.mapname))
	{
		Q_strncpyz(dd_map, level.mapname, sizeof dd_map);
		dd_level = 0.0f;
		dd_windowStart = level.time;
		dd_windowKills = 0;
		memset(dd_lastDeath, 0, sizeof dd_lastDeath);
	}
	if (dd_windowStart > level.time)
	{
		dd_windowStart = level.time; // a reload / restart started the clock again
	}
}

#ifdef SP_GAME
static int G_DynStep()
{
#else
static int G_DynStep(void)
{
#endif
	return dd_level >= 0.5f ? 1 : dd_level <= -0.5f ? -1 : 0;
}

static void G_DynDiffNudge(const float amount, const char* why)
{
	dd_level += amount;
	if (dd_level > 1.0f)
	{
		dd_level = 1.0f;
	}
	if (dd_level < -1.0f)
	{
		dd_level = -1.0f;
	}
#ifdef SP_GAME
	if (G_DynCvar(g_dynamicDifficultyDebug, "g_dynamicDifficultyDebug"))
	{
		gi.Printf(S_COLOR_YELLOW"Dynamic difficulty: %s -> level %.2f, skill step %+d\n", why, dd_level, G_DynStep());
	}
}

static void G_DynDiffWindow()
{
#else
	if (g_dynamicDifficultyDebug.integer)
	{
		Com_Printf(S_COLOR_YELLOW"Dynamic difficulty: %s -> level %.2f, skill step %+d\n", why, dd_level, G_DynStep());
	}
}

// every 60 s: the human players' average (health left, kills)
static void G_DynDiffWindow(void)
{
	int i = 0, humans = 0, hp_pct = 0;
#endif
	if (level.time - dd_windowStart < 60000)
	{
		return;
	}
#ifdef SP_GAME
	const gentity_t* player = &g_entities[0];
	if (player->client && player->health > 0)
	{
		const int max = player->client->ps.stats[STAT_MAX_HEALTH] > 0 ? player->client->ps.stats[STAT_MAX_HEALTH] : 100;
		if (dd_windowKills >= 2 && player->health * 4 >= max * 3)
		{
			G_DynDiffNudge(0.17f, "strong minute");
		}
		else if (dd_windowKills == 0 && player->health * 4 < max)
		{
#else
	for (i = 0; i < level.maxclients; i++)
	{
		const gentity_t* player = &g_entities[i];
		int max = 0;
		if (!G_DynHuman(player) || player->health <= 0)
		{
			continue;
		}
		max = player->client->ps.stats[STAT_MAX_HEALTH] > 0 ? player->client->ps.stats[STAT_MAX_HEALTH] : 100;
		hp_pct += player->health * 100 / max;
		humans++;
	}
	if (humans)
	{
		hp_pct /= humans;
		if (dd_windowKills >= 2 * humans && hp_pct >= 75)
		{
			G_DynDiffNudge(0.17f, "strong minute");
		}
		else if (dd_windowKills == 0 && hp_pct < 25)
		{
#endif
			G_DynDiffNudge(-0.17f, "hard minute");
		}
	}
	dd_windowStart = level.time;
	dd_windowKills = 0;
}

// the effective skill (0-3) for an NPC skill read: base, +-1 with g_dynamicDifficulty
int G_DynSkill(const int base)
{
	int skill = base < 0 ? 0 : base > 3 ? 3 : base;
#ifdef SP_GAME
	if (!G_DynCvar(g_dynamicDifficulty, "g_dynamicDifficulty"))
	{
#else
	if (!G_DynOn())
	{
#endif
		return skill;
	}
	G_DynDiffMapCheck();
	G_DynDiffWindow();
	skill += G_DynStep();
	return skill < 0 ? 0 : skill > 3 ? 3 : skill;
}

#ifdef SP_GAME
// player_die: the player died, or the player killed an NPC
void G_DynDiffDeath(const gentity_t* self, const gentity_t* attacker)
{
	if (!self || !G_DynCvar(g_dynamicDifficulty, "g_dynamicDifficulty") || self->s.number < 0 || self->s.number >= MAX_GENTITIES)
	{
		return;
	}
	G_DynDiffMapCheck();
	int& last = dd_lastDeath[self->s.number];
	if (last && last <= level.time && level.time - last < 2000)
	{
		return; // the same death again (gib / corpse damage)
	}
	last = level.time;
	if (self->s.number == 0)
	{
		G_DynDiffNudge(-0.34f, "player died");
	}
	else if (self->NPC && attacker && attacker->s.number == 0)
	{
		dd_windowKills++;
	}
}
qboolean WP_SaberAIFeintWanted(gentity_t* npc)
{
	if (!g_saberAITactics || !g_saberAITactics->integer || in_camera || !npc || !npc->client || !npc->NPC
		|| WP_SaberAIIsPlayer(npc) || npc->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	const gentity_t* enemy = npc->enemy;
	if (!WP_SaberAIIsPlayer(enemy) || !WP_SaberAIEnemyTurtling(enemy)
		|| DistanceSquared(npc->currentOrigin, enemy->currentOrigin) > 128.0f * 128.0f)
	{
		return qfalse;
	}
	int& next = saber_feint_next[npc->s.number];
	if (next > level.time + 15000)
	{
		next = 0; // stale (level restart / savegame)
	}
	if (next > level.time)
	{
		return qfalse;
	}
	const int skill = G_DynSkill(g_spskill->integer < 0 ? 0 : g_spskill->integer > 3 ? 3 : g_spskill->integer);
	if (Q_irand(0, 99) >= 25 + 10 * skill + (WP_SaberAITurtleTime(enemy) >= 1500 ? 20 : 0)) // turtle break: more feints
	{
		next = level.time + 1500;
		return qfalse;
	}
	next = level.time + (15000 - 2000 * skill) / (WP_SaberAITurtleTime(enemy) >= 1500 ? 2 : 1);
	if (d_blockinfo->integer || g_DebugSaberCombat->integer)
	{
		gi.Printf(S_COLOR_YELLOW"Saber AI: %s feints\n", npc->NPC_type);
	}
	return qtrue;
}
#else
// player_die: a human player died (scaled by how many humans play), or a human killed an NPC
void G_DynDiffDeath(const gentity_t* self, const gentity_t* attacker)
{
	int i = 0, humans = 0;
	if (!self || !G_DynOn() || self->s.number < 0 || self->s.number >= MAX_GENTITIES)
	{
		return;
	}
	G_DynDiffMapCheck();
	if (dd_lastDeath[self->s.number] && dd_lastDeath[self->s.number] <= level.time
		&& level.time - dd_lastDeath[self->s.number] < 2000)
	{
		return; // the same death again
	}
	dd_lastDeath[self->s.number] = level.time;
	if (G_DynHuman(self))
	{
		for (i = 0; i < level.maxclients; i++)
		{
			if (G_DynHuman(&g_entities[i]))
			{
				humans++;
			}
		}
		G_DynDiffNudge(-0.34f / (humans > 0 ? humans : 1), "player died");
	}
	else if (self->NPC && G_DynHuman(attacker))
	{
		dd_windowKills++;
	}
}
qboolean WP_SaberAIFeintWanted(gentity_t* npc)
{
	const gentity_t* enemy = NULL;
	int skill = 0;
	if (!g_saberAITactics.integer || !npc || !npc->client || npc->s.number < 0 || npc->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	if (npc->r.svFlags & SVF_BOT)
	{
		enemy = npc->s.number < MAX_CLIENTS && botstates[npc->s.number] ? botstates[npc->s.number]->currentEnemy : NULL;
	}
	else if (npc->NPC && !G_ControlledByPlayer(npc))
	{
		enemy = npc->enemy;
	}
	else
	{
		return qfalse;
	}
	if (!enemy || !WP_SaberAIIsHuman(enemy) || !WP_SaberAIEnemyTurtling(enemy)
		|| DistanceSquared(npc->r.currentOrigin, enemy->r.currentOrigin) > 128.0f * 128.0f)
	{
		return qfalse;
	}
	if (saber_feint_next[npc->s.number] > level.time + 15000)
	{
		saber_feint_next[npc->s.number] = 0; // stale (map restart)
	}
	if (saber_feint_next[npc->s.number] > level.time)
	{
		return qfalse;
	}
	skill = WP_SaberAISkill(npc);
	if (Q_irand(0, 99) >= 25 + 10 * skill + (WP_SaberAITurtleTime(enemy) >= 1500 ? 20 : 0)) // turtle break: more feints
	{
		saber_feint_next[npc->s.number] = level.time + 1500;
		return qfalse;
	}
	saber_feint_next[npc->s.number] = level.time + (15000 - 2000 * skill) / (WP_SaberAITurtleTime(enemy) >= 1500 ? 2 : 1);
	if (d_blockinfo.integer || g_DebugSaberCombat.integer)
	{
		Com_Printf(S_COLOR_YELLOW"Saber AI: %s feints\n", npc->NPC ? npc->NPC_type : npc->client->pers.netname);
	}
	return qtrue;
}
#endif

// Taunt wish: set when an NPC perfect-parries the player or breaks his guard; AI_Jedi (Jedi_TacticalTaunt) taunts
// within 3 s if it has room for it.
qboolean WP_SaberAITauntWanted(const gentity_t* npc)
{
#ifndef SP_GAME
	int t = 0;
#endif
	if (!npc || npc->s.number < 0 || npc->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const int t = saber_taunt_want[npc->s.number];
#else
	t = saber_taunt_want[npc->s.number];
#endif
	return t > level.time && t <= level.time + 3000 ? qtrue : qfalse;
}

void WP_SaberAITauntClear(const gentity_t* npc)
{
	if (npc && npc->s.number >= 0 && npc->s.number < MAX_GENTITIES)
	{
		saber_taunt_want[npc->s.number] = 0;
	}
}

static void WP_SaberAITauntSet(const gentity_t* npc, const gentity_t* victim)
{
#ifdef SP_GAME
	if (g_saberAITactics && g_saberAITactics->integer && npc && npc->NPC && !WP_SaberAIIsPlayer(npc)
		&& WP_SaberAIIsPlayer(victim) && npc->s.number < MAX_GENTITIES)
	{
#else
	if (g_saberAITactics.integer && npc && npc->NPC && !G_ControlledByPlayer(npc) && WP_SaberAIIsHuman(victim)
		&& npc->s.number >= 0 && npc->s.number < MAX_GENTITIES)
	{
#endif
		saber_taunt_want[npc->s.number] = level.time + 3000;
	}
}

#ifdef SP_GAME
// Perfect parry round 1 (g_saberPerfectParry 1, SJE SP, 2026-11-09; DH: a perfect parry costs the attacker block
// points, never shield).
extern cvar_t* g_saberPerfectParry;
extern qboolean PM_InKnockDown(const playerState_t* ps);

// Is ent's riposte swing running (saberRiposteTime < 0, set in PM_SetSaberMove)? A riposte can't be perfect-parried.
static qboolean WP_SaberRiposteSwingActive(const gentity_t* ent)
{
	return g_saberPerfectParry && g_saberPerfectParry->integer && ent && ent->client
		&& ent->client->ps.saberRiposteTime < 0 && -ent->client->ps.saberRiposteTime > level.time ? qtrue : qfalse;
}
#else
// Is ent's riposte swing running (FLAG_RIPOSTE, set in PM_SetSaberMove)? A riposte can't be perfect-parried.
static qboolean WP_SaberRiposteSwingActive(const gentity_t* ent)
{
	return g_saberPerfectParry.integer && ent && ent->client && (ent->client->ps.userInt3 & 1 << FLAG_RIPOSTE) ? qtrue : qfalse;
}
#endif

// Heavy swings (Strong, Desann, staff, two-handed sabers) cost the attacker more when perfect-parried.
static qboolean WP_SaberHeavySwing(const gentity_t* ent)
{
	switch (ent->client->ps.SHR_saberAnimLevel)
	{
	case SS_STRONG:
	case SS_DESANN:
	case SS_STAFF:
		return qtrue;
	default:
#ifdef SP_GAME
		return ent->client->ps.saber[0].saberFlags & SFL_TWO_HANDED ? qtrue : qfalse;
	}
}

// ---------------------------------------------------------------------------------------------------------------
// Saber combat aim round 1 (2026-11-10, DH: cinematic duels that need timing; no swing spam, no block turtling;
// NPCs / bots must not swing spam, a perfect-blocked NPC / bot is staggered and loses more block points).
// ---------------------------------------------------------------------------------------------------------------
extern void CGCam_Shake(float intensity, int duration);
#else
		return ent->client->saber[0].saberFlags & SFL_TWO_HANDED ? qtrue : qfalse;
	}
}
#endif

// Called after a perfect block has taken its block points from the attacker (every perfect block branch here):
// a heavy swing costs 5 BP more, an attacker left with 0 BP has his guard broken (stagger; with 0 BP his next blocks
// fail), and the blocker gets a 500 ms riposte window (FLAG_RIPOSTEREADY: PM_SetSaberMove turns the next attack into
// the riposte; G_SaberRiposteUpdate ends the window / swing on time).
// ---------------------------------------------------------------------------------------------------------------
// Saber combat aim round 1 (2026-11-10, as SP; DH: cinematic duels that need timing; no swing spam, no block
// turtling; NPCs / bots must not swing spam, a perfect-blocked NPC / bot is staggered and loses more block points).
// ---------------------------------------------------------------------------------------------------------------
#define SABER_AI_PERFECTBLOCKED_BP	30	// block points a perfect-blocked NPC loses (was 20, players lose 10)
#define SABER_UNBLOCKABLE_BLOCK_BP	25	// block points a fighter loses blocking an unblockable attack (kata) without a perfect block
#define SABER_UNBLOCKABLE_PB_FATIGUE	8	// fatigue an attacker gets when his unblockable attack (kata) is perfect blocked (item 318: was 5)
#define SABER_UNBLOCKABLE_PB_FP		25	// stamina (force power) an attacker loses when his kata is perfect blocked (item 318)
#define SABER_RIPOSTE_BLOCK_BP		5	// extra block points a blocked riposte costs the blocker

static int saber_stagger_frame[MAX_GENTITIES];

#ifdef SP_GAME
static qboolean WP_SaberIsAI(const gentity_t* ent)
{
	return ent && ent->client && ent->NPC && !G_ControlledByPlayer(ent) ? qtrue : qfalse;
}

static qboolean WP_SaberIsPlayer(const gentity_t* ent)
{
	return ent && ent->client && (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) ? qtrue : qfalse;
}
#else
static qboolean WP_SaberIsPlayer(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT) ? qtrue : qfalse;
}
#endif

// The massive stagger (G_Stagger), at most once a frame: block_vs_attack and attack_vs_block both run for one clash.
static qboolean WP_SaberStaggerOnce(gentity_t* ent)
{
	if (!ent || !ent->client || ent->health <= 0 || ent->client->ps.saberInFlight || PM_InKnockDown(&ent->client->ps))
	{
		return qfalse;
	}
	if (saber_stagger_frame[ent->s.number] == level.time)
	{
		return qtrue;
	}
	saber_stagger_frame[ent->s.number] = level.time;
	G_Stagger(ent);
	return qtrue;
}

#ifdef SP_GAME
// Guard break moment: the player broke a guard (0 BP stagger or disarm): short slow motion (d_slowmoaction) and a
// camera shake. The player's own guard broken: the shake only.
static void WP_SaberGuardBreakMoment(const gentity_t* breaker, const gentity_t* victim)
{
	if (WP_SaberIsPlayer(breaker))
	{
		G_StartStasisEffect(breaker, MEF_NO_SPIN, 200, 0.3f, 0); // the climax of the duel: with or without d_slowmoaction
		CGCam_Shake(0.6f, 250);
	}
	else if (WP_SaberIsPlayer(victim))
	{
		CGCam_Shake(0.6f, 250);
#else
extern vmCvar_t d_slowmoaction;

// Guard break moment: a camera shake for the player who broke a guard (0 BP stagger or disarm) or whose guard was
// broken.
static void WP_SaberGuardBreakMoment(gentity_t* breaker, gentity_t* victim)
{
	if (d_slowmoaction.integer && WP_SaberIsPlayer(breaker))
	{
		G_StartStasisEffect_FORCE_LEVEL_1(breaker, MEF_NO_SPIN, 200, 0.3f, 0);
	}
	if (WP_SaberIsPlayer(breaker))
	{
		CGCam_BlockShakeMP(breaker->s.origin, breaker, 0.6f, 250);
	}
	else if (WP_SaberIsPlayer(victim))
	{
		CGCam_BlockShakeMP(victim->s.origin, victim, 0.6f, 250);
#endif
	}
}

// Perfect block mash lockout (2026-11-10): a timed press (block held + attack pressed) opens the perfect block
// window (g_active.cpp). A press that parried nothing locks the window out for 500 ms after its window ended; a press
// in that time restarts the lockout. So mashing never gets a window, one well timed press does.
// Perfect block mash lockout (2026-11-10): a timed press (block held + attack pressed) opens the perfect block window
// (g_active.c). A press that parried nothing locks the window out for 500 ms after its window ended; a press in that
// time restarts the lockout. So mashing never gets a window, one well timed press does.
#define SABER_PERFECTBLOCK_LOCKOUT	500
static int saber_pb_press_time[MAX_GENTITIES];
static int saber_pb_window[MAX_GENTITIES];
static qboolean saber_pb_landed[MAX_GENTITIES];

// g_active.cpp: a new timed press. qtrue: open the perfect block window (window ms).
qboolean WP_SaberPerfectBlockPress(const gentity_t* ent, const int window)
{
#ifdef SP_GAME
	if (!ent)
	{
		return qfalse;
	}
	const int n = ent->s.number;
	const qboolean locked = !saber_pb_landed[n] && saber_pb_press_time[n] > 0
		&& level.time < saber_pb_press_time[n] + saber_pb_window[n] + SABER_PERFECTBLOCK_LOCKOUT
		&& saber_pb_press_time[n] <= level.time ? qtrue : qfalse;
#else
	int n = 0;
	qboolean locked = qfalse;
	if (!ent)
	{
		return qfalse;
	}
	n = ent->s.number;
	locked = !saber_pb_landed[n] && saber_pb_press_time[n] > 0
		&& level.time < saber_pb_press_time[n] + saber_pb_window[n] + SABER_PERFECTBLOCK_LOCKOUT
		&& saber_pb_press_time[n] <= level.time ? qtrue : qfalse;
#endif

	saber_pb_press_time[n] = level.time;
	saber_pb_window[n] = window;
	saber_pb_landed[n] = qfalse;

	if (locked && (SHR_CVAR(d_blockinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer))
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_ORANGE"Perfect block press too soon after a missed one: no window\n");
#else
		Com_Printf(S_COLOR_ORANGE"Perfect block press too soon after a missed one: no window\n");
#endif
	}
	return locked ? qfalse : qtrue;
}

static void WP_SaberPerfectBlockLanded(const gentity_t* blocker)
{
	if (blocker)
	{
		saber_pb_landed[blocker->s.number] = qtrue;
	}
}

#ifdef SP_GAME
// A perfect-blocked NPC (DH): always the massive stagger; worn out (fatigue 13+) a 1 in 3 chance to lose the saber
// instead. Players keep the heavy slow bounce (fatigue 13+: a mishap).
static void WP_SaberAIPerfectBlocked(gentity_t* attacker, const gentity_t* blocker, const int saberNum)
{
#else
// Bots (2026-11-10, as the saber NPCs; DH: a blocked bot may not swing again before the player has finished his block
// animation cycle): sab_beh_attack_vs_block notes when a swing was blocked; for 1.5 s after that, while the blocker is
// still in his parry, knockaway, reflect or block bounce (or a block is about to start), bot_update_input (ai_main.c)
// takes the bot's attack away.
extern qboolean PM_SaberInKnockaway(int move);
extern qboolean PM_SaberInReflect(int move);
static int saber_blocked_time[MAX_GENTITIES];
static int saber_blocked_by[MAX_GENTITIES];

static void WP_SaberAIBlockedNote(const gentity_t* attacker, const gentity_t* blocker)
{
	if (attacker && blocker)
	{
		saber_blocked_time[attacker->s.number] = level.time;
		saber_blocked_by[attacker->s.number] = blocker->s.number;
	}
}

qboolean WP_SaberBotBlockedWait(const gentity_t* bot)
{
	const gentity_t* blocker = NULL;
	const playerState_t* eps = NULL;
	int n = 0;
	if (!bot || !bot->client)
	{
		return qfalse;
	}
	n = bot->s.number;
	if (saber_blocked_time[n] <= 0 || saber_blocked_time[n] > level.time || level.time - saber_blocked_time[n] > 1500)
	{
		return qfalse;
	}
	blocker = &g_entities[saber_blocked_by[n]];
	if (!blocker->inuse || !blocker->client || blocker->health <= 0)
	{
		return qfalse;
	}
	eps = &blocker->client->ps;
	if (eps->saberBlocked != BLOCKED_NONE && eps->saberBlocked != BLOCKED_PARRY_BROKEN)
	{//his block is about to start
		return qtrue;
	}
	return PM_SaberInParry(eps->saberMove) || PM_SaberInKnockaway(eps->saberMove)
		|| PM_SaberInReflect(eps->saberMove) || PM_SaberInBounce(eps->saberMove) ? qtrue : qfalse;
}

// A perfect-blocked NPC / bot (DH): always the massive stagger; worn out (fatigue 13+) a 1 in 3 chance to lose the
// saber instead. Players keep the heavy slow bounce (fatigue 13+: a mishap).
static void WP_SaberAIPerfectBlocked(gentity_t* attacker, gentity_t* blocker)
{
#endif
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_THIRTEEN && !Q_irand(0, 2))
	{
#ifdef SP_GAME
		sab_beh_saber_should_be_disarmed_attacker(attacker, saberNum);
#else
		sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
#endif
		WP_SaberGuardBreakMoment(blocker, attacker);
		if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
#ifdef SP_GAME
			gi.Printf(S_COLOR_RED"Perfect blocked worn out NPC lost his saber\n");
#else
			Com_Printf(S_COLOR_RED"Perfect blocked worn out NPC / bot lost his saber\n");
#endif
		}
	}
	else
	{
		WP_SaberStaggerOnce(attacker);
		attacker->client->ps.userInt3 |= 1 << FLAG_MBLOCKBOUNCE;
		if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
#ifdef SP_GAME
			gi.Printf(S_COLOR_YELLOW"Perfect blocked NPC staggered\n");
#else
			Com_Printf(S_COLOR_YELLOW"Perfect blocked NPC / bot staggered\n");
#endif
		}
	}
}

// Called after a perfect block has taken its block points from the attacker (every perfect block branch here):
// a heavy swing costs 5 BP more (15 instead of 10 for players), an attacker left with 0 BP has his guard broken
// (stagger; with 0 BP his next blocks fail), and the blocker gets a 500 ms riposte window (PM_SetSaberMove).
static void WP_SaberPerfectParryBonus(gentity_t* blocker, gentity_t* attacker)
{
	WP_SaberPerfectBlockLanded(blocker); // the press parried something: no mash lockout
#ifdef SP_GAME
	if (!g_saberPerfectParry || !g_saberPerfectParry->integer || !blocker->client || !attacker->client)
	{
#else
	if (!g_saberPerfectParry.integer || !blocker->client || !attacker->client)
	{
#endif
		return;
	}
	if (WP_SaberHeavySwing(attacker))
	{
		PM_AddBlockFatigue(&attacker->client->ps, BLOCKPOINTS_FIVE);
	}
	if (attacker->client->ps.SHR_blockPoints <= 0 && WP_SaberStaggerOnce(attacker))
	{
		WP_SaberGuardBreakMoment(blocker, attacker);
		if (SHR_CVAR(d_blockinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
#ifdef SP_GAME
			gi.Printf(S_COLOR_CYAN"Perfect parry: guard break, attacker out of block points\n");
#else
			Com_Printf(S_COLOR_CYAN"Perfect parry: guard break, attacker out of block points\n");
#endif
		}
	}
	blocker->client->ps.saberRiposteTime = level.time + 500;
#ifndef SP_GAME
	blocker->client->ps.userInt3 |= 1 << FLAG_RIPOSTEREADY;
	blocker->client->ps.userInt3 &= ~(1 << FLAG_RIPOSTE);
#endif
	WP_SaberAITauntSet(blocker, attacker); // an NPC that perfect-parried the player may taunt him (g_saberAITactics)
}

#ifndef SP_GAME
// Every frame after Pmove (g_active.c ClientThink_real): the riposte window lasts 500 ms, the riposte swing 1.5 s at most.
void G_SaberRiposteUpdate(gentity_t* ent)
{
	playerState_t* ps = NULL;
	if (!ent || !ent->client)
	{
		return;
	}
	ps = &ent->client->ps;
	if (!g_saberPerfectParry.integer)
	{
		ps->userInt3 &= ~(1 << FLAG_RIPOSTEREADY | 1 << FLAG_RIPOSTE);
		ps->saberRiposteTime = 0;
		return;
	}
	if (ps->userInt3 & 1 << FLAG_RIPOSTEREADY)
	{
		if (ps->saberRiposteTime <= level.time)
		{
			ps->userInt3 &= ~(1 << FLAG_RIPOSTEREADY);
			ps->saberRiposteTime = 0;
		}
	}
	else if (ps->userInt3 & 1 << FLAG_RIPOSTE)
	{
		if (ps->saberRiposteTime >= 0)
		{
			ps->saberRiposteTime = -(level.time + 1500); // the riposte swing started this frame
		}
		else if (-ps->saberRiposteTime <= level.time)
		{
			ps->userInt3 &= ~(1 << FLAG_RIPOSTE);
			ps->saberRiposteTime = 0;
		}
	}
	else
	{
		ps->saberRiposteTime = 0;
	}
}
#endif

static qboolean sab_beh_attack_vs_block_body(gentity_t* attacker, gentity_t* blocker, const int saberNum, const int bladeNum, vec3_t hit_loc)
{
	//if the attack is blocked -(Im the attacker)
	const qboolean accurate_parry = g_accurate_blocking(blocker, attacker, hit_loc); // Perfect Normal Blocking
	const qboolean blocking = ((blocker->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;	//Normal Blocking (just holding block button)
	// a riposte swing can't be perfect-parried (g_saberPerfectParry, 2026-11-09)
	const qboolean m_blocking = ((blocker->client->ps.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING) != 0) && !WP_SaberRiposteSwingActive(attacker) ? qtrue : qfalse; //perfect Blocking (Timed Block)
	const qboolean is_holding_block_button_and_attack = ((blocker->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK) != 0) ? qtrue : qfalse; //Active Blocking (Holding Block button + Attack button)
	const qboolean npc_blocking = ((blocker->client->ps.ManualBlockingFlags & 1 << MBF_NPCBLOCKING) != 0) ? qtrue : qfalse; //(Npc Blocking function)

	const qboolean atkfake = ((attacker->client->ps.userInt3 & 1 << FLAG_ATTACKFAKE) != 0) ? qtrue : qfalse;

	if (PM_SaberInnonblockableAttack(attacker->client->ps.torsoAnim))
	{
		//perfect Blocking
		if (m_blocking) // A perfectly timed block
		{
			// 2026-11-10 (DH): a perfect-blocked unblockable attack (kata) gives the attacker the massive stagger and a
			// big stamina (fatigue) loss; item 318: he is disarmed too. sab_beh_block_vs_attack ran the perfect parry bonus.
			// item 318 (DH): the attacker is disarmed (a saber that can't be disarmed: the stagger only)
#ifdef SP_GAME
			if (!(attacker->client->ps.saber[0].saberFlags & SFL_NOT_DISARMABLE) && !attacker->client->ps.saberInFlight)
			{
				sab_beh_saber_should_be_disarmed_attacker(attacker, 0); // stagger + saber knocked out of his hand
			}
			else
#else
			if ((attacker->client->saber[0].saberFlags & SFL_NOT_DISARMABLE) || attacker->client->ps.saberInFlight
				|| !sab_beh_saber_should_be_disarmed_attacker(attacker, blocker)) // stagger + saber knocked out of his hand
#endif
			{
				WP_SaberStaggerOnce(attacker);
			}
			PM_AddFatigue(&attacker->client->ps, SABER_UNBLOCKABLE_PB_FP); // high stamina loss
			attacker->client->ps.saberFatigueChainCount += SABER_UNBLOCKABLE_PB_FATIGUE;
			if (attacker->client->ps.saberFatigueChainCount > MISHAPLEVEL_MAX)
			{
				attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MAX;
			}
			//just so attacker knows that he was blocked
			attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
			//since it was parried, take away any damage done
			WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			PM_AddBlockFatigue(&attacker->client->ps, BLOCKPOINTS_TEN); //BP Punish Attacker
#ifndef SP_GAME
			WP_SaberAIBlockedNote(attacker, blocker);
#endif
			if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_CYAN"Unblockable attack perfect blocked: attacker disarmed + staggered, +8 fatigue, -25 stamina\n");
#else
				Com_Printf(S_COLOR_CYAN"Unblockable attack perfect blocked: attacker disarmed + staggered, +8 fatigue, -25 stamina\n");
#endif
			}
		}
		else
		{
			//This must be Unblockable
			if (SHR_CVAR(d_attackinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_MAGENTA"Attacker must be Unblockable\n");
#else
				Com_Printf(S_COLOR_MAGENTA"Attacker must be Unblockable\n");
#endif
			}
			attacker->client->ps.saberEventFlags &= ~SEF_BLOCKED;
		}
	}
#ifdef SP_GAME
	else if (PM_SaberInNonIdleDamageMove(&blocker->client->ps))
	{
		//and blocker is attacking
		if (d_attackinfo->integer || g_DebugSaberCombat->integer)
		{
			gi.Printf(S_COLOR_YELLOW"Both Attacker and Blocker are now attacking\n");
		}

		sab_beh_attack_vs_attack(blocker, attacker, 0, saberNum); // blocker first, as before; saberNum is the attacker's saber
#else
	else if (PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex))
	{
		//and blocker is attacking
		if ((d_attackinfo.integer || g_DebugSaberCombat.integer) && !(blocker->r.svFlags & SVF_BOT))
		{
			Com_Printf(S_COLOR_YELLOW"Both Attacker and Blocker are now attacking\n");
		}

		sab_beh_attack_vs_attack(blocker, attacker);
#endif
	}
	else if (PM_SuperBreakWinAnim(attacker->client->ps.torsoAnim))
	{
		//attacker was attempting a superbreak and he hit someone who could block the move, rail him for screwing up.
		sab_beh_add_balance(attacker, MPCOST_PARRIED);

		sab_beh_animate_heavy_slow_bounce_attacker(attacker);

		sab_beh_add_balance(blocker, -MPCOST_PARRIED);
#ifdef SP_GAME
		if (d_attackinfo->integer || g_DebugSaberCombat->integer)
		{
			gi.Printf(S_COLOR_YELLOW"Attacker Super break win / fail\n");
#else
		if ((d_attackinfo.integer || g_DebugSaberCombat.integer) && !(blocker->r.svFlags & SVF_BOT))
		{
			Com_Printf(S_COLOR_YELLOW"Attacker Super break win / fail\n");
#endif
		}
	}
	else if (atkfake)
	{
		//attacker faked but it was blocked here
		if (m_blocking || npc_blocking)
		{
			//defender parried the attack fake.
			WP_SaberPerfectBlockLanded(blocker); // no mash lockout (2026-11-10)
#ifndef SP_GAME
			WP_SaberAIBlockedNote(attacker, blocker);
#endif
			sab_beh_add_balance(attacker, MPCOST_PARRIED_ATTACKFAKE);

			if (npc_blocking)
			{
				attacker->client->ps.userInt3 |= 1 << FLAG_BLOCKED;
			}
			else
			{
				attacker->client->ps.userInt3 |= 1 << FLAG_PARRIED;
			}

			sab_beh_add_balance(blocker, MPCOST_PARRYING_ATTACKFAKE);
#ifdef SP_GAME
			sab_beh_add_mishap_Fake_attacker(attacker, blocker, saberNum);

			if ((d_attackinfo->integer || g_DebugSaberCombat->integer) && !PM_InSaberLock(attacker->client->ps.torsoAnim))
			{
				gi.Printf(S_COLOR_YELLOW"Attackers Attack Fake was P-Blocked\n");
#else
			sab_beh_add_mishap_Fake_attacker(attacker, blocker);

			if ((d_attackinfo.integer || g_DebugSaberCombat.integer) && !(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_YELLOW"Attackers Attack Fake was P-Blocked\n");
#endif
			}
		}
		else
		{
			//otherwise, the defender stands a good chance of having his defensive broken.
			sab_beh_add_balance(attacker, -MPCOST_PARRIED);

#ifdef SP_GAME
			if (WP_SabersCheckLock(attacker, blocker))
			{
#else
			if (WP_SaberLockChance(qtrue) && WP_SabersCheckLock(attacker, blocker))
			{
#endif
				attacker->client->ps.userInt3 |= 1 << FLAG_SABERLOCK_ATTACKER;
				attacker->client->ps.saberBlocked = BLOCKED_NONE;
				blocker->client->ps.saberBlocked = BLOCKED_NONE;
			}

#ifdef SP_GAME
			if (d_attackinfo->integer || g_DebugSaberCombat->integer)
			{
				gi.Printf(S_COLOR_YELLOW"Attacker forced a saberlock\n");
#else
			if ((d_attackinfo.integer || g_DebugSaberCombat.integer) && !(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_YELLOW"Attacker forced a saberlock\n");
#endif
			}
		}
	}
	else
	{
		//standard attack.
		if (accurate_parry || blocking || m_blocking || is_holding_block_button_and_attack || npc_blocking) // All types of active blocking
		{
			if (m_blocking || is_holding_block_button_and_attack || npc_blocking)
			{
				if (npc_blocking && blocker->client->ps.SHR_blockPoints >= BLOCKPOINTS_MISSILE
					&& attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH
					&& saber_stagger_frame[attacker->s.number] != level.time // already staggered by this clash (2026-11-10)
					&& !Q_irand(0, 4))
				{
					//20% chance
					sab_beh_animate_heavy_slow_bounce_attacker(attacker);
					attacker->client->ps.userInt3 |= 1 << FLAG_MBLOCKBOUNCE;
				}
				else
				{
					attacker->client->ps.userInt3 |= 1 << FLAG_BLOCKED;
				}

#ifdef SP_GAME
				if (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker))
				{
					CGCam_BlockShakeSP(0.45f, 100);
#else
				if (!(attacker->r.svFlags & SVF_BOT))
				{
					CGCam_BlockShakeMP(attacker->s.origin, attacker, 0.45f, 100);
#endif
				}
			}
			else
			{
				attacker->client->ps.userInt3 |= 1 << FLAG_PARRIED;
			}

			if (!m_blocking && saber_stagger_frame[attacker->s.number] != level.time) // not when this clash staggered him (2026-11-10)
			{
#ifdef SP_GAME
				sab_beh_attack_blocked(attacker, blocker, saberNum, qfalse);
#else
				sab_beh_attack_blocked(attacker, blocker, qfalse);
#endif
			}

			sab_beh_add_balance(blocker, -MPCOST_PARRIED);

#ifdef SP_GAME
			if (d_attackinfo->integer || g_DebugSaberCombat->integer)
			{
				gi.Printf(S_COLOR_YELLOW"Attackers Attack was Blocked\n");
#else
			WP_SaberAIBlockedNote(attacker, blocker); // 2026-11-10: bots wait for his block to finish

			if ((d_attackinfo.integer || g_DebugSaberCombat.integer) && !(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_YELLOW"Attackers Attack was Blocked\n");
#endif
			}
		}
		else
		{
			//Backup in case i missed some

			if (!m_blocking)
			{
				if (PM_SaberInnonblockableAttack(blocker->client->ps.torsoAnim))
				{
					sab_beh_animate_heavy_slow_bounce_attacker(attacker);

					sab_beh_add_balance(blocker, -MPCOST_PARRIED);
#ifdef SP_GAME
					if (d_attackinfo->integer || g_DebugSaberCombat->integer)
					{
						gi.Printf(S_COLOR_YELLOW"Attack an Unblockable attack\n");
					}
				}
				else
				{
					sab_beh_attack_blocked(attacker, blocker, saberNum, qtrue);

					G_Stagger(blocker);

					if (d_attackinfo->integer || g_DebugSaberCombat->integer)
					{
						gi.Printf(S_COLOR_ORANGE"Attacker All the rest of the types of contact\n");
					}
				}
			}
		}
	}
	return qtrue;
}

// Small helpers to remove repeated code
static inline void SB_ParrySuccess(gentity_t* blocker, gentity_t* attacker,
	int saberNum, int bladeNum)
{
	blocker->client->ps.saberEventFlags |= SEF_PARRIED;
	attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
	WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
}

static inline void SB_DebugPrint(const char* msg, gentity_t* blocker)
{
	if ((d_blockinfo->integer || g_DebugSaberCombat->integer) &&
		(blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker)))
	{
		gi.Printf("%s%s\n", S_COLOR_CYAN, msg);
	}
}
#else
					if ((d_attackinfo.integer || g_DebugSaberCombat.integer))
					{
						Com_Printf(S_COLOR_ORANGE"Attack an Unblockable attack\n");
					}
				}
				else
				{
					sab_beh_attack_blocked(attacker, blocker, qtrue);

					G_Stagger(blocker);

					if ((d_attackinfo.integer || g_DebugSaberCombat.integer))
					{
						Com_Printf(S_COLOR_ORANGE"Attacker All the rest of the types of contact\n");
					}
				}
			}
		}
	}
	return qtrue;
}
#endif

void WP_SaberWearOnBlock(gentity_t* blocker, const gentity_t* attacker);

#ifdef SP_GAME
// Adaptive duel AI (g_saberAIAdapt 1, SJE SP, 2026-11-09): saber NPCs remember the player's last 6 basic swing
// directions. When the player starts a swing he has already used at least twice in those 6, a blocking NPC may read
// it and perfect-block it (the same perfect block as the player's, with the bounce and the block point cost). The
// chance grows with every repeat and with the difficulty (g_spskill), up to 60%; mixing up the swings avoids it.
// Each NPC can do this once every 6 s (Padawan) to 3 s (Jedi Master), so it is never spammed.
// Riposte swings are never read.
extern cvar_t* g_saberAIAdapt;
extern cvar_t* g_spskill;
static constexpr int SABER_ADAPT_HISTORY = 6;
#else
// Adaptive duel AI (g_saberAIAdapt 1, 2026-11-09, as SJE SP): saber NPCs and bots remember each player's last 6 basic
// swing directions. When a player starts a swing he has already used at least twice in those 6, a blocking NPC / bot
// may read it and perfect-block it (the same perfect block as a player's, with the bounce and the block point cost).
// The chance grows with every repeat and with the difficulty, up to 60%; mixing up the swings avoids it. Each NPC / bot
// can do this once every 6 s (easy) to 3 s (hardest), so it is never spammed. Riposte swings are never read.
#define SABER_ADAPT_HISTORY 6
#endif
static int saber_adapt_hist[MAX_CLIENTS][SABER_ADAPT_HISTORY];
static int saber_adapt_read_time[MAX_CLIENTS];
// per NPC: no read perfect block before this time (not spammed: 6 s on Padawan down to 3 s on Jedi Master)
static int saber_adapt_npc_next[MAX_GENTITIES];

// g_saberAIAdaptTypes (2026-11-22, AI audit item 21; archived, 1 = on): the adaptive read (g_saberAIAdapt) also counts
// the player's lunge, jump / flip attacks (DFAs) and back attacks, not only the 7 basic swing directions, so a player
// who keeps opening with the same lunge or DFA gets read and perfect-blocked now and then. Katas stay unreadable.
// PM_SetSaberMove (bg_saber.c, game side): a player starts a new attack
// g_saberAIAdaptTypes (2026-11-22, AI audit item 21; archived, 1 = on): the adaptive read (g_saberAIAdapt) also counts
// the player's lunge, jump / flip attacks (DFAs) and back attacks, not only the 7 basic swing directions, so a player
// who keeps opening with the same lunge or DFA gets read and perfect-blocked now and then. Katas stay unreadable.
static qboolean WP_SaberAIAdaptSpecial(const int move)
{
#ifdef SP_GAME
	static cvar_t* g_saberAIAdaptTypes = nullptr;
	if (!g_saberAIAdaptTypes)
	{
		g_saberAIAdaptTypes = gi.cvar("g_saberAIAdaptTypes", "1", CVAR_ARCHIVE);
	}
	if (!g_saberAIAdaptTypes || !g_saberAIAdaptTypes->integer)
	{
#else
	if (!g_saberAIAdaptTypes.integer)
	{
#endif
		return qfalse;
	}
	switch (move)
	{
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_A_BACKSTAB:
	case LS_A_BACK:
	case LS_A_BACK_CR:
		return qtrue;
	default:
		return qfalse;
	}
}

#ifdef SP_GAME
// PM_SetSaberMove: the player (or a player-slot client) starts a new attack
void WP_SaberAIAdaptRecord(const gentity_t* ent, const int move)
{
	if (ent && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS)
	{
		WP_SaberAISwingNote(ent->s.number); // spam punish (2026-11-22)
	}
	if (!g_saberAIAdapt || !g_saberAIAdapt->integer || !ent || ent->s.number < 0 || ent->s.number >= MAX_CLIENTS)
	{
		return;
	}
	const int n = ent->s.number;
#else
void WP_SaberAIAdaptRecord(const int n, const int move)
{
	int repeats = 0, chance = 0, i = 0;
	if (n >= 0 && n < MAX_CLIENTS && WP_SaberAIIsHuman(&g_entities[n]))
	{
		WP_SaberAISwingNote(n); // spam punish (2026-11-22)
	}
	if (!g_saberAIAdapt.integer || n < 0 || n >= MAX_CLIENTS || !WP_SaberAIIsHuman(&g_entities[n]))
	{
		return;
	}
#endif
	saber_adapt_read_time[n] = 0;
	if ((move < LS_A_TL2BR || move > LS_A_T2B) && !WP_SaberAIAdaptSpecial(move))
	{
		return; // the 7 basic swing directions, and (g_saberAIAdaptTypes) lunges, DFAs and back attacks
	}
#ifdef SP_GAME
	int repeats = 0;
	for (int i = 0; i < SABER_ADAPT_HISTORY; i++)
	{
#else
	for (i = 0; i < SABER_ADAPT_HISTORY; i++)
	{
#endif
		if (saber_adapt_hist[n][i] == move)
		{
			repeats++;
		}
	}
#ifdef SP_GAME
	for (int i = SABER_ADAPT_HISTORY - 1; i > 0; i--)
	{
#else
	for (i = SABER_ADAPT_HISTORY - 1; i > 0; i--)
	{
#endif
		saber_adapt_hist[n][i] = saber_adapt_hist[n][i - 1];
	}
	saber_adapt_hist[n][0] = move;
	if (repeats < 2)
	{
		return;
	}
#ifdef SP_GAME
	int chance = (repeats - 1) * (10 + 5 * g_spskill->integer);
#else
	chance = (repeats - 1) * (10 + 5 * 2); // the reader's own skill is applied in WP_SaberAIAdaptRead
#endif
	if (chance > 60)
	{
		chance = 60;
	}
	if (Q_irand(0, 99) < chance)
	{
		saber_adapt_read_time[n] = level.time + 1500;
	}
	if (SHR_CVAR(g_DebugSaberCombat).integer)
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_YELLOW"Adaptive AI: swing %d used %d times in the last %d, %d%% read chance -> %s\n", move, repeats,
			SABER_ADAPT_HISTORY, chance, saber_adapt_read_time[n] ? "READ" : "not read");
#else
		Com_Printf(S_COLOR_YELLOW"Adaptive AI: swing %d used %d times in the last %d, %d%% read chance -> %s\n", move, repeats,
			SABER_ADAPT_HISTORY, chance, saber_adapt_read_time[n] ? "READ" : "not read");
#endif
	}
}

// Has a blocking saber NPC read this swing of attacker? Used once: the read is spent by the perfect block.
static qboolean WP_SaberAIAdaptRead(const gentity_t* blocker, const gentity_t* attacker)
{
#ifdef SP_GAME
	if (!g_saberAIAdapt || !g_saberAIAdapt->integer || !blocker->NPC || G_ControlledByPlayer(blocker)
		|| attacker->s.number < 0 || attacker->s.number >= MAX_CLIENTS || WP_SaberRiposteSwingActive(attacker))
	{
#else
	int b = 0, skill = 0;
	if (!g_saberAIAdapt.integer || !WP_SaberAIIsAI(blocker) || !WP_SaberAIIsHuman(attacker)
		|| WP_SaberRiposteSwingActive(attacker))
	{
#endif
		return qfalse;
	}
	if (saber_adapt_read_time[attacker->s.number] <= level.time)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const int b = blocker->s.number;
#else
	b = blocker->s.number;
#endif
	if (b < 0 || b >= MAX_GENTITIES)
	{
		return qfalse;
	}
	if (saber_adapt_npc_next[b] > level.time && saber_adapt_npc_next[b] - level.time <= 6000)
	{
		return qfalse; // this NPC read a swing a moment ago (the 6000 check drops stale times after a map / load)
	}
#ifndef SP_GAME
	skill = WP_SaberAISkill(blocker);
	if (skill < 2 && Q_irand(0, 3) >= 2 + skill)
	{
		return qfalse; // easier readers miss some reads (SP scales the read chance by skill: 10 + 5 x skill per repeat)
	}
#endif
	saber_adapt_read_time[attacker->s.number] = 0;
#ifdef SP_GAME
	saber_adapt_npc_next[b] = level.time + 6000 - 1000 * g_spskill->integer;
#else
	saber_adapt_npc_next[b] = level.time + 6000 - 1000 * skill;
#endif
	return qtrue;
}

qboolean sab_beh_block_vs_attack(gentity_t* blocker, gentity_t* attacker, const int saberNum, const int bladeNum, vec3_t hit_loc)
{
	// Early exits
	if (!blocker || !blocker->client || !attacker) {
		return qfalse;
	}

	if (Rosh_BeingHealed(blocker)) {
		return qfalse;
	}

#ifdef SP_GAME
	if (G_InCinematicSaberAnim(blocker)) {
		return qfalse;
	}
#endif

	if (PM_SuperBreakLoseAnim(blocker->client->ps.torsoAnim) ||
		PM_SuperBreakWinAnim(blocker->client->ps.torsoAnim)) {
		return qfalse;
	}
	WP_SaberWearOnBlock(blocker, attacker); // a breakable staff wears down
	//-(Im the blocker)
	const qboolean accurate_parry = g_accurate_blocking(blocker, attacker, hit_loc); // Perfect Normal Blocking

#ifdef SP_GAME
	const qboolean blocking = ((blocker->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;	//Normal Blocking
	// a riposte swing can't be perfect-parried (g_saberPerfectParry, 2026-11-09)
	const qboolean m_blocking = ((blocker->client->ps.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING) != 0) && !WP_SaberRiposteSwingActive(attacker) ? qtrue : qfalse;	//perfect Blocking
	const qboolean is_holding_block_button_and_attack = ((blocker->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK) != 0) ? qtrue : qfalse;	//Active Blocking
	const qboolean npc_blocking = ((blocker->client->ps.ManualBlockingFlags & 1 << MBF_NPCBLOCKING) != 0) ? qtrue : qfalse;	//Active NPC Blocking
#else
	const qboolean blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	// a riposte swing can't be perfect-parried (g_saberPerfectParry, 2026-11-09)
	const qboolean m_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_PERFECTBLOCKING)) != 0) && !WP_SaberRiposteSwingActive(attacker) ? qtrue : qfalse;

	const qboolean is_holding_block_button_and_attack = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;

	const qboolean npc_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) != 0) ? qtrue : qfalse;
#endif

	// ============================================================
	// UNBLOCKABLE ATTACK BRANCH
	// ============================================================
	if (!PM_SaberInnonblockableAttack(attacker->client->ps.torsoAnim))
	{ //if the attack is blockable, then check for accurate parry
		// --------------------------------------------------------
		// LOW BP (<= 20)
		// --------------------------------------------------------
		if (blocker->client->ps.SHR_blockPoints <= BLOCKPOINTS_FATIGUE) // blocker has less than 20BP
		{//Low points = bad blocks
			// Very low BP (<= 10)
			if (blocker->client->ps.SHR_blockPoints <= BLOCKPOINTS_TEN) // blocker has less than 10BP
			{//Low points = bad blocks
#ifdef SP_GAME
				//Low points = bad blocks
				if (blocker->NPC && !G_ControlledByPlayer(blocker)) //NPC only
				{
					sab_beh_add_mishap_blocker(blocker, saberNum);
				}
				else
				{
					SabBeh_SaberShouldBeDisarmedBlocker(blocker, saberNum);
#else
				if (sab_beh_ai_controlled(blocker)) // NPC / bot, as SP (an NPC lost his saber every time: 2026-12-23)
				{
					sab_beh_add_mishap_blocker(blocker, attacker);
				}
				else
				{
					SabBeh_SaberShouldBeDisarmedBlocker(blocker, attacker);
#endif
				}
				WP_SaberGuardBreakMoment(attacker, blocker); // 2026-11-10

				// The blocker recovers a little if he still holds his saber (a disarm already gives the disarmed
				// fighter these points). This gave them to the attacker whenever the attacker was an NPC.
				// The blocker recovers a little if he still holds his saber (a disarm already gives the disarmed
				// fighter these points). 2026-11-10 bug fix (as SP): this gave them to the attacker whenever he was a bot.
				if (!blocker->client->ps.saberInFlight)
				{
					WP_BlockPointsRegenerate(blocker, BLOCKPOINTS_FATIGUE);
				}

#ifdef SP_GAME
				if ((d_blockinfo->integer || g_DebugSaberCombat->integer) && blocker->s.number < MAX_CLIENTS ||
					G_ControlledByPlayer(blocker))
				{
					gi.Printf(S_COLOR_CYAN"Blocker was disarmed with very low bp, recharge bp 20bp\n");
#else
				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(
						S_COLOR_CYAN
						"Blocker was disarmed with very low bp, recharge bp 20bp\n"
					);
#endif
				}

				//just so blocker knows that he has parried the attacker
				blocker->client->ps.saberEventFlags |= SEF_PARRIED;
				//just so attacker knows that he was blocked
				attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
				WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			}
			else
			{
				//Low points = bad blocks
				g_fatigue_bp_knockaway(blocker);

				WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_DANGER, qfalse));

#ifdef SP_GAME
				if ((d_blockinfo->integer || g_DebugSaberCombat->integer) && (blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker)))
				{
					gi.Printf(S_COLOR_CYAN"Blocker stagger drain 4 bp\n");
#else
				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_CYAN "Blocker stagger drain 4 bp\n");
#endif
				}

				//just so blocker knows that he has parried the attacker
				blocker->client->ps.saberEventFlags |= SEF_PARRIED;
				//just so attacker knows that he was blocked
				attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
				//since it was parried, take away any damage done
				WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			}
		}

		// --------------------------------------------------------
		// NORMAL BP (> 20)
		// --------------------------------------------------------
		else
		{
#ifdef SP_GAME
			//just block it //jacesolaris
			// Adaptive duel AI (g_saberAIAdapt, 2026-11-09): a blocking saber NPC that read this swing perfect-blocks it
			const qboolean npc_read = (npc_blocking || accurate_parry) && WP_SaberAIAdaptRead(blocker, attacker) ? qtrue : qfalse;
#else
			// ----------------------------------------------------
			// ACTIVE BLOCK (block + attack)
			// ----------------------------------------------------
			// Adaptive duel AI (g_saberAIAdapt, 2026-11-09): a blocking saber NPC / bot that read this swing perfect-blocks it
			const qboolean npc_read = WP_SaberAIAdaptRead(blocker, attacker);
#endif

			if (is_holding_block_button_and_attack || npc_read) //Holding Block Button + attack button
			{//Active Blocking
				//perfect Blocking
				if (m_blocking || npc_read) // A perfectly timed block
				{//Parry the attack
#ifdef SP_GAME
					WP_SaberMBlock(blocker, attacker, saberNum, bladeNum);

					if (WP_SaberIsAI(attacker))
					{// 2026-11-10 (DH): a perfect-blocked NPC is staggered
						WP_SaberAIPerfectBlocked(attacker, blocker, saberNum);
#else
					WP_SaberMBlockDirection(blocker, hit_loc, qfalse);

					if (WP_SaberAIIsAI(attacker))
					{// 2026-11-10 (DH): a perfect-blocked NPC / bot is staggered
						WP_SaberAIPerfectBlocked(attacker, blocker);
#endif
					}
					else if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_THIRTEEN)
					{
#ifdef SP_GAME
						sab_beh_add_mishap_attacker(attacker, blocker, saberNum);
#else
						sab_beh_add_mishap_attacker(attacker, blocker);
#endif
					}
					else
					{
						sab_beh_animate_heavy_slow_bounce_attacker(attacker);
#ifdef SP_GAME
						attacker->client->ps.userInt3 |= 1 << FLAG_MBLOCKBOUNCE;
					}

					blocker->client->ps.userInt3 |= 1 << FLAG_PERFECTBLOCK;

					if (blocker->NPC && !G_ControlledByPlayer(blocker)) //NPC only
					{
						g_do_m_block_response(blocker);
					}

					if (blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker))
					{
						if (d_slowmoaction->integer)
						{
							G_StartStasisEffect(blocker, MEF_NO_SPIN, 200, 0.3f, 0);
						}
						CGCam_BlockShakeSP(0.45f, 100);
					}

					G_Sound(blocker, G_SoundIndex(va("sound/weapons/saber/saber_perfectblock%d.mp3", Q_irand(1, 3))));
					//G_PlayEffect("saber_goodparry", hit_loc);

					if ((d_blockinfo->integer || g_DebugSaberCombat->integer) && blocker->s.number < MAX_CLIENTS
						|| G_ControlledByPlayer(blocker))
					{
						gi.Printf(S_COLOR_CYAN"Blocker Perfect blocked reward 15\n");
#else
						attacker->client->ps.userInt3 |= (1 << FLAG_MBLOCKBOUNCE);
					}

					blocker->client->ps.userInt3 |= (1 << FLAG_PERFECTBLOCK);

					if (sab_beh_ai_controlled(blocker))
					{
						g_do_m_block_response(blocker);
					}

					if (!(blocker->r.svFlags & SVF_BOT))
					{
						if (d_slowmoaction.integer && WP_SaberIsPlayer(blocker))
						{
							G_StartStasisEffect_FORCE_LEVEL_1(blocker, MEF_NO_SPIN, 200, 0.3f, 0);
						}
						CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
					}

					G_Sound(
						blocker,
						CHAN_AUTO,
						G_SoundIndex(va("sound/weapons/saber/saber_perfectblock%d.mp3",
							Q_irand(1, 3)))
					);

					if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
						!(blocker->r.svFlags & SVF_BOT))
					{
						Com_Printf(S_COLOR_CYAN "Blocker Perfect blocked reward 15\n");
#endif
					}

					//just so blocker knows that he has parried the attacker
					blocker->client->ps.saberEventFlags |= SEF_PARRIED;
					//just so attacker knows that he was blocked
					attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
					//since it was parried, take away any damage done
					WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);

					WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FIFTEEN);//SAC Reward blocker
					sab_beh_add_balance(blocker, -MPCOST_MBLOCKED); //SAC Reward blocker

#ifdef SP_GAME
					if (attacker->NPC && !G_ControlledByPlayer(attacker)) //NPC only
					{
#else
					if (WP_SaberAIIsAI(attacker))
					{
#endif
						PM_AddBlockFatigue(&attacker->client->ps, SABER_AI_PERFECTBLOCKED_BP); //BP Punish Attacker (2026-11-10, DH: 30, was 20)
						sab_beh_add_balance(attacker, MPCOST_MBLOCKED); //SAC Punish attacker (bug fix 2026-11-10: was BLOCKPOINTS_TEN, a block point value: +10 of the 15 fatigue levels)
					}
					else
					{
						PM_AddBlockFatigue(&attacker->client->ps, BLOCKPOINTS_TEN); //BP Punish Attacker
						sab_beh_add_balance(attacker, MPCOST_MBLOCKED); //SAC Punish attacker
					}
					WP_SaberPerfectParryBonus(blocker, attacker); // g_saberPerfectParry (2026-11-09)
				}

				// ------------------------------------------------
				// SPAM BLOCK + ATTACK
				// ------------------------------------------------
				else
				{
					//Spamming block + attack buttons
					if (blocker->client->ps.SHR_blockPoints <= BLOCKPOINTS_HALF)
					{
#ifdef SP_GAME
						WP_SaberFatiguedParry(blocker, attacker, saberNum, bladeNum);
					}
					else if (attacker->client->ps.saberAnimLevel == SS_DESANN ||
						attacker->client->ps.saberAnimLevel == SS_BLASTER ||
						attacker->client->ps.saberAnimLevel == SS_STRONG) // SS_BLASTER (2026-10-14)
					{
						WP_SaberFatiguedParry(blocker, attacker, saberNum, bladeNum);
					}
					else
					{
						WP_SaberParry(blocker, attacker, saberNum, bladeNum);
					}

					if (attacker->NPC && !G_ControlledByPlayer(attacker)) //NPC only
					{
#else
						WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);
					}
					else if ((attacker->client->ps.fd.saberAnimLevel == SS_DESANN || attacker->client->ps.fd.saberAnimLevel == SS_BLASTER) ||
						attacker->client->ps.fd.saberAnimLevel == SS_STRONG)
					{
						WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);
					}
					else
					{
						WP_SaberBlockNonRandom(blocker, hit_loc, qfalse);
					}

					if (sab_beh_ai_controlled(attacker))
					{ // SS_BLASTER (2026-10-14)
#endif
						sab_beh_add_balance(attacker, MPCOST_MBLOCKED); //SAC Punish attacker
					}

					WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_FIVE, qfalse));

#ifdef SP_GAME
					if (blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker))
					{
						CGCam_BlockShakeSP(0.45f, 100);
					}

					if ((d_blockinfo->integer || g_DebugSaberCombat->integer) && blocker->s.number < MAX_CLIENTS
						|| G_ControlledByPlayer(blocker))
					{
						gi.Printf(S_COLOR_CYAN"Blocker Spamming block + attack cost 5\n");
#else
					if (!(blocker->r.svFlags & SVF_BOT))
					{
						CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
					}

					if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
						!(blocker->r.svFlags & SVF_BOT))
					{
						Com_Printf(S_COLOR_CYAN "Blocker Spamming block + attack cost 5\n");
#endif
					}

					//just so blocker knows that he has parried the attacker
					blocker->client->ps.saberEventFlags |= SEF_PARRIED;
					//just so attacker knows that he was blocked
					attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
					//since it was parried, take away any damage done
					WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
				}
			}

			// ----------------------------------------------------
			// HOLDING BLOCK ONLY (spamming block)
			// ----------------------------------------------------
			else if (blocking && !is_holding_block_button_and_attack) //Holding block button only (spamming block)
			{
				if (blocker->client->ps.SHR_blockPoints <= BLOCKPOINTS_HALF)
				{
#ifdef SP_GAME
					WP_SaberFatiguedParry(blocker, attacker, saberNum, bladeNum);
				}
				else if (attacker->client->ps.saberAnimLevel == SS_DESANN ||
					attacker->client->ps.saberAnimLevel == SS_BLASTER || // SS_BLASTER (2026-10-14)
					attacker->client->ps.saberAnimLevel == SS_STRONG)
				{
					WP_SaberFatiguedParry(blocker, attacker, saberNum, bladeNum);
				}
				else
				{
					WP_SaberBlockedBounceBlock(blocker, attacker, saberNum, bladeNum);
				}

				if (blocker->NPC && !G_ControlledByPlayer(blocker)) //NPC only
				{
					//
				}
				else
				{
#else
					WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);
				}
				else if ((attacker->client->ps.fd.saberAnimLevel == SS_DESANN || attacker->client->ps.fd.saberAnimLevel == SS_BLASTER) ||
					attacker->client->ps.fd.saberAnimLevel == SS_STRONG)
				{
					WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);
				}
				else
				{
					WP_SaberBouncedSaberDirection(blocker, hit_loc, qfalse);
				}

				if (!(blocker->r.svFlags & SVF_BOT))
				{
					CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
				}

				if (!sab_beh_ai_controlled(blocker))
				{
#endif
					WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_FIVE, qfalse));
				} // SS_BLASTER (2026-10-14)

				if (attacker->NPC && !G_ControlledByPlayer(attacker)) //NPC only
				{
					if (attacker->client->ps.SHR_blockPoints <= BLOCKPOINTS_FATIGUE)
					{
						WP_BlockPointsRegenerate(attacker, BLOCKPOINTS_FATIGUE);
					}
					else
					{
						WP_BlockPointsRegenerate(attacker, BLOCKPOINTS_TEN);
					}
				}

#ifdef SP_GAME
				if (blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker))
				{
					CGCam_BlockShakeSP(0.45f, 100);
				}
				if ((d_blockinfo->integer || g_DebugSaberCombat->integer) && blocker->s.number < MAX_CLIENTS ||
					G_ControlledByPlayer(blocker))
				{
					gi.Printf(S_COLOR_CYAN"Blocker Holding block button only (spamming block) cost 5\n");
#else
				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(
						S_COLOR_CYAN
						"Blocker Holding block button only (spamming block) cost 5\n"
					);
#endif
				}

				//just so blocker knows that he has parried the attacker
				blocker->client->ps.saberEventFlags |= SEF_PARRIED;
				//just so attacker knows that he was blocked
				attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
				//since it was parried, take away any damage done
				WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			}

#ifdef SP_GAME
			else if ((accurate_parry || npc_blocking)) //Other types and npc,s
			{
				if (attacker->client->ps.saberAnimLevel == SS_DESANN ||
					attacker->client->ps.saberAnimLevel == SS_BLASTER ||
					attacker->client->ps.saberAnimLevel == SS_STRONG) // SS_BLASTER (2026-10-14)
				{
					WP_SaberFatiguedParry(blocker, attacker, saberNum, bladeNum);

					// 2026-11-10 bug fix: blocking a heavy style cost nothing here. Now it costs the normal block
					// cost for the blocker's block points plus 2.
					int heavy_cost = 0;
					if (WP_SaberIsAI(blocker))
					{
#else
			// ----------------------------------------------------
			// ACCURATE PARRY / NPC PARRY
			// ----------------------------------------------------
			else if (accurate_parry || npc_blocking)
			{
				if ((attacker->client->ps.fd.saberAnimLevel == SS_DESANN || attacker->client->ps.fd.saberAnimLevel == SS_BLASTER) ||
					attacker->client->ps.fd.saberAnimLevel == SS_STRONG)
				{
					int heavy_cost = 0;
					WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);

					// 2026-11-10 bug fix: blocking a heavy style cost nothing here. Now it costs the normal block
					// cost for the blocker's block points plus 2.
					if (WP_SaberAIIsAI(blocker))
					{
#endif
						heavy_cost = blocker->client->ps.SHR_blockPoints <= BLOCKPOINTS_FOURTY ? BLOCKPOINTS_FIVE
							: blocker->client->ps.SHR_blockPoints <= BLOCKPOINTS_MISSILE ? BLOCKPOINTS_DANGER : BLOCKPOINTS_THREE;
					}
					else
					{
						heavy_cost = blocker->client->ps.SHR_blockPoints <= BLOCKPOINTS_FOURTY ? BLOCKPOINTS_FAIL : BLOCKPOINTS_THREE;
					}
					WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, heavy_cost + 2, qfalse));

					if (SHR_CVAR(d_blockinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
#ifdef SP_GAME
						gi.Printf(S_COLOR_CYAN"Blocked a heavy style, cost %d\n", heavy_cost + 2);
#else
						Com_Printf(S_COLOR_CYAN"Blocked a heavy style, cost %d\n", heavy_cost + 2);
#endif
					}
				}
				else if (blocker->client->ps.SHR_blockPoints <= BLOCKPOINTS_MISSILE)
				{
					if (blocker->client->ps.SHR_blockPoints <= BLOCKPOINTS_FOURTY)
					{
#ifdef SP_GAME
						WP_SaberFatiguedParry(blocker, attacker, saberNum, bladeNum);

						if ((d_blockinfo->integer || g_DebugSaberCombat->integer) && (blocker->NPC && !
							G_ControlledByPlayer(blocker)))
						{
							gi.Printf(S_COLOR_CYAN"NPC Fatigued Parry\n");
						}

						WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, WP_SaberIsAI(blocker) ? BLOCKPOINTS_FIVE : BLOCKPOINTS_FAIL, qfalse));
					}
					else
					{
						WP_SaberParry(blocker, attacker, saberNum, bladeNum);

						if ((d_blockinfo->integer || g_DebugSaberCombat->integer) && (blocker->NPC && !
							G_ControlledByPlayer(blocker)))
						{
							gi.Printf(S_COLOR_CYAN"NPC normal Parry\n");
						}

						WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, WP_SaberIsAI(blocker) ? BLOCKPOINTS_DANGER : BLOCKPOINTS_THREE, qfalse));
					}
				}
				else
				{ //good parry
					WP_SaberMBlock(blocker, attacker, saberNum, bladeNum);

					if (blocker->NPC && !G_ControlledByPlayer(blocker)) //NPC only
					{
						g_do_m_block_response(blocker);
						WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_THREE, qfalse)); // 2026-11-10: NPC block cost 3 / 4 / 5 as his block points fall (was 10 / 3 / 2)
#else
						WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);

						if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
							!(blocker->r.svFlags & SVF_BOT))
						{
							Com_Printf(S_COLOR_CYAN "NPC Fatigued Parry\n");
						}

						WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, WP_SaberAIIsAI(blocker) ? BLOCKPOINTS_FIVE : BLOCKPOINTS_FAIL, qfalse)); // 2026-11-10: NPC / bot 5
					}
					else
					{
						WP_SaberBlockNonRandom(blocker, hit_loc, qfalse);

						if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
							!(blocker->r.svFlags & SVF_BOT))
						{
							Com_Printf(S_COLOR_CYAN "NPC normal Parry\n");
						}

						WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, WP_SaberAIIsAI(blocker) ? BLOCKPOINTS_DANGER : BLOCKPOINTS_THREE, qfalse)); // 2026-11-10: NPC / bot 4
					}
				}
				else
				{
					WP_SaberMBlockDirection(blocker, hit_loc, qfalse);

					if (sab_beh_ai_controlled(blocker))
					{
						g_do_m_block_response(blocker);
					}

					if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
						!(blocker->r.svFlags & SVF_BOT))
					{
						Com_Printf(S_COLOR_CYAN "NPC good Parry\n");
					} // SS_BLASTER (2026-10-14)

					if (sab_beh_ai_controlled(blocker))
					{
						if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_FULL)
						{
							WP_BlockPointsRegenerate(blocker, BLOCKPOINTS_TEN);
						}
#endif
					}
					else
					{
						WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_THREE, qfalse));
					}

#ifdef SP_GAME
					if ((d_blockinfo->integer || g_DebugSaberCombat->integer) && (blocker->NPC && !
						G_ControlledByPlayer(blocker)))
					{
						gi.Printf(S_COLOR_CYAN"NPC good Parry\n");
					}
				}

				G_Sound(blocker, G_SoundIndex(va("sound/weapons/saber/saber_goodparry%d.mp3", Q_irand(1, 3))));
#else
				}

				G_Sound(
					blocker,
					CHAN_AUTO,
					G_SoundIndex(va("sound/weapons/saber/saber_goodparry%d.mp3",
						Q_irand(1, 3))));

				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_CYAN "Blocker Other types of block and npc,s\n");
				}
#endif

				//just so blocker knows that he has parried the attacker
				blocker->client->ps.saberEventFlags |= SEF_PARRIED;
				//just so attacker knows that he was blocked
				attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
				//since it was parried, take away any damage done
				WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			}

			// ----------------------------------------------------
			// FAILED BLOCK (not holding block)
			// ----------------------------------------------------
			else
			{
#ifdef SP_GAME
				sab_beh_add_mishap_blocker(blocker, saberNum);

				if (blocker->NPC && !G_ControlledByPlayer(blocker)) //NPC only
				{
					//
				}
				else
				{
#else
				sab_beh_add_mishap_blocker(blocker, attacker);

				if (!sab_beh_ai_controlled(blocker))
				{
#endif
					WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_TEN, qfalse));
				}

#ifdef SP_GAME
				if ((d_blockinfo->integer || g_DebugSaberCombat->integer) && blocker->s.number < MAX_CLIENTS ||
					G_ControlledByPlayer(blocker))
				{
					gi.Printf(S_COLOR_CYAN"Blocker Not holding block drain 10\n");
#else
				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_CYAN "Blocker Not holding block drain 10\n");
#endif
				}
			}
		}

		// 2026-11-10: a blocked riposte (the 500 ms counter after a perfect parry) costs the blocker 5 block points more
		// 2026-11-10: a blocked riposte (the counter after a perfect parry) costs the blocker 5 block points more
		if (WP_SaberRiposteSwingActive(attacker) && (blocker->client->ps.saberEventFlags & SEF_PARRIED))
		{
			WP_SaberBlockerBlockPoints(blocker, SABER_RIPOSTE_BLOCK_BP);
			if (SHR_CVAR(d_blockinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_CYAN"Blocked a riposte, extra cost 5\n");
#else
				Com_Printf(S_COLOR_CYAN"Blocked a riposte, extra cost 5\n");
#endif
			}
		}
	}

	// ------------------------------------------------------------
	// UNBLOCKABLE ATTACKS
	// ------------------------------------------------------------
	else
	{//if the attack is unblockable, then only perfect block can save the day
		//perfect Blocking
		if (m_blocking) // A perfectly timed block
		{
#ifdef SP_GAME
			if (blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker))
			{
				if (d_slowmoaction->integer)
				{
					G_StartStasisEffect(blocker, MEF_NO_SPIN, 200, 0.3f, 0);
				}
				CGCam_BlockShakeSP(0.45f, 100);
			}

			G_Sound(blocker, G_SoundIndex(va("sound/weapons/saber/saber_perfectblock%d.mp3", Q_irand(1, 3))));

			if (d_blockinfo->integer && blocker->s.number < MAX_CLIENTS || G_ControlledByPlayer(blocker))
			{
				gi.Printf(S_COLOR_CYAN"Blocker Perfect blocked an Unblockable attack reward 15\n");
#else
			if (!(blocker->r.svFlags & SVF_BOT))
			{
				CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
			}

			blocker->client->ps.userInt3 |= (1 << FLAG_PERFECTBLOCK);

			G_Sound(
				blocker,
				CHAN_AUTO,
				G_SoundIndex(va("sound/weapons/saber/saber_perfectblock%d.mp3",
					Q_irand(1, 3)))
			);

			if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(
					S_COLOR_MAGENTA
					"Blocker Perfect blocked an Unblockable attack reward 15\n"
				);
#endif
			}

			blocker->client->ps.saberEventFlags |= SEF_PARRIED;
			attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
			WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);

			WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FIFTEEN);
#ifdef SP_GAME
			PM_AddBlockFatigue(&attacker->client->ps, WP_SaberIsAI(attacker) ? SABER_AI_PERFECTBLOCKED_BP : BLOCKPOINTS_TEN); //BP Punish Attacker (NPC 30, 2026-11-10)
#else
			PM_AddBlockFatigue(&attacker->client->ps, WP_SaberAIIsAI(attacker) ? SABER_AI_PERFECTBLOCKED_BP : BLOCKPOINTS_TEN); //BP Punish Attacker (NPC / bot 30, 2026-11-10)
#endif
			sab_beh_add_balance(blocker, -MPCOST_MBLOCKED); //SAC Reward blocker
			sab_beh_add_balance(attacker, MPCOST_MBLOCKED); //SAC Punish attacker
			WP_SaberPerfectParryBonus(blocker, attacker); // g_saberPerfectParry (2026-11-09)
			// the attacker's massive stagger and stamina loss: sab_beh_attack_vs_block
		}
		else
		{
			//This must be Unblockable
			if (blocker->client->ps.SHR_blockPoints < BLOCKPOINTS_TEN)
			{
#ifdef SP_GAME
				//Low points = bad blocks
				SabBeh_SaberShouldBeDisarmedBlocker(blocker, saberNum);
#else
				SabBeh_SaberShouldBeDisarmedBlocker(blocker, attacker);
#endif
				WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FATIGUE);
				WP_SaberGuardBreakMoment(attacker, blocker);
			}
			else
			{
				// 2026-11-10 (DH): blocking an unblockable attack (kata) without a perfect block gives the blocker
				// the massive stagger and a big block point loss (was a knockaway and 10)
				if (!WP_SaberStaggerOnce(blocker))
				{
					g_fatigue_bp_knockaway(blocker);
				}
				WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, SABER_UNBLOCKABLE_BLOCK_BP, qfalse));
				if (WP_SaberIsPlayer(blocker))
				{
#ifdef SP_GAME
					CGCam_Shake(0.6f, 250);
#else
					CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.6f, 250);
#endif
				}
			}
			if (SHR_CVAR(d_blockinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_MAGENTA"Blocker can not block Unblockable\n");
#else
				Com_Printf(S_COLOR_MAGENTA "Blocker can not block Unblockable\n");
#endif
			}
			blocker->client->ps.saberEventFlags &= ~SEF_PARRIED;
		}
	}
	return qtrue;
}

/////////Functions//////////////

/////////////////////// 20233 new build ////////////////////////////////

/*
-------------------------
Breakable saber staffs (saber wear)

A saber with brokenSaber1 in its .sab (Academy_staff_1, dual_1) wears down in a fight and breaks into its
brokenSaber1 (right hand) / brokenSaber2 (left hand; "none": one half). Wear 0-100 in ps.stats[STAT_SABER_WEAR]
(the HUD tints the saber style icon by it). g_saberBreaking: 0 off, 1 NPCs only, 2 everyone. Boss NPCs never break.
Wear: a hit on the hilt 20; blocking a heavy attack (strong / desann / tavion style, a special, unblockable) 4, medium
2, fast 1; a perfect block 0. x2 with no block points, x2 the attacker's Sith sword, x1.5 the attacker's saber
damageScale > 1, x1.5 the attacker's Force Rage. Recovers 1 a second after 8 s without wear, but once under 25 left
(cracked, wear > 75) never back above 25. At 100 it breaks at the end of the swing: sparks, the pieces, a stagger -
or from a heavy hit a knockdown and the right-hand half knocked away (Force pull / pick it up for dual again). Saber
damage is halved for 1.5 s after a break.
-------------------------
*/
#define SABERWEAR_BREAK			100
#define SABERWEAR_BREAK_HEAVY	101
#define SABERWEAR_CRACKED		75
#define SABERWEAR_RECOVER_DELAY	8000

#ifdef SP_GAME
extern cvar_t* g_saberBreaking;
extern qboolean WP_SaberDoBreak(gentity_t* ent);
extern qboolean WP_SaberLose(gentity_t* self, vec3_t throw_dir);
#endif
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
#ifdef SP_GAME
extern void G_Stagger(gentity_t* hitEnt);
#else
extern qboolean WP_saberKnockOutOfHand(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity);
#endif
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInTransition(int move);
extern qboolean PM_SaberInAttack(int move);
#ifndef SP_GAME
extern qboolean BG_SabersOff(const playerState_t* ps);
extern qboolean G_SetSaber(const gentity_t* ent, int saberNum, const char* saber_name, qboolean siege_override);
extern void WP_SetSaber(int entNum, saberInfo_t* sabers, int saberNum, const char* saber_name);
extern void G_SaberModelSetupAll(const gentity_t* ent);
#endif

static qboolean WP_SaberWearBoss(const gentity_t* ent)
{
	if (ent->s.number < MAX_CLIENTS)
	{
		return qfalse;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_LUKE:
	case CLASS_KYLE:
	case CLASS_ALORA:
	case CLASS_VADER:
	case CLASS_YODA:
		return qtrue;
	default:
		return qfalse;
	}
}

// this one's saber can wear down and break
static qboolean WP_SaberBreakable(const gentity_t* ent)
{
#ifdef SP_GAME
	if (!ent || !ent->client || ent->health <= 0 || !g_saberBreaking || g_saberBreaking->integer <= 0)
	{
#else
	if (!ent || !ent->client || ent->health <= 0 || g_saberBreaking.integer <= 0)
	{
#endif
		return qfalse;
	}
	if (SHR_CVAR(g_saberBreaking).integer == 1 && ent->s.number < MAX_CLIENTS)
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (ent->client->ps.weapon != WP_SABER || ent->client->ps.dualSabers)
	{
		return qfalse;
	}
	if (!ent->client->ps.saber[0].brokenSaber1 || !ent->client->ps.saber[0].brokenSaber1[0]
		|| !Q_stricmp("none", ent->client->ps.saber[0].brokenSaber1))
	{
#else
	if (ent->client->ps.weapon != WP_SABER || ent->client->saber[1].model[0])
	{
		return qfalse;
	}
	if (!ent->client->saber[0].brokenSaber1[0])
	{
#endif
		return qfalse;
	}
	return WP_SaberWearBoss(ent) ? qfalse : qtrue;
}

static void WP_SaberWearAdd(gentity_t* victim, const gentity_t* attacker, float amount, const qboolean heavy)
{
	if (!WP_SaberBreakable(victim))
	{
		return;
	}
	playerState_t* ps = &victim->client->ps;
	if (ps->saberInFlight || ps->saberLockTime > level.time)
	{
		return;
	}
	if (attacker && attacker->client)
	{
#ifdef SP_GAME
		if (attacker->client->ps.saber[0].type == SABER_SITH_SWORD)
		{
			amount *= 2.0f;
		}
		if (attacker->client->ps.saber[0].damageScale > 1.0f)
		{
#else
		if (attacker->client->saber[0].type == SABER_SITH_SWORD)
		{
			amount *= 2.0f;
		}
		if (attacker->client->saber[0].damageScale > 1.0f)
		{
#endif
			amount *= 1.5f;
		}
		if (attacker->client->ps.SHR_forcePowersActive & 1 << FP_RAGE)
		{
			amount *= 1.5f;
		}
	}
	if (ps->SHR_blockPoints <= BLOCKPOINTS_FATIGUE)
	{
		amount *= 2.0f;
	}
	int wear = ps->stats[STAT_SABER_WEAR];
	if (wear < SABERWEAR_BREAK)
	{
#ifdef SP_GAME
		wear += static_cast<int>(ceilf(amount));
#else
		wear += (int)(amount + 0.999f);
#endif
	}
	if (wear >= SABERWEAR_BREAK)
	{
		wear = heavy || wear == SABERWEAR_BREAK_HEAVY ? SABERWEAR_BREAK_HEAVY : SABERWEAR_BREAK;
	}
	ps->stats[STAT_SABER_WEAR] = wear;
#ifdef SP_GAME
	ps->stats[STAT_SABER_WEAR_TIMER] = SABERWEAR_RECOVER_DELAY;
#else
	victim->client->saberWearTimer = SABERWEAR_RECOVER_DELAY;
#endif
}

// the blocker's saber takes the attack (sab_beh_block_vs_attack)
void WP_SaberWearOnBlock(gentity_t* blocker, const gentity_t* attacker)
{
	if (!attacker || !attacker->client || !WP_SaberBreakable(blocker))
	{
		return;
	}
	const playerState_t* bps = &blocker->client->ps;
	const playerState_t* aps = &attacker->client->ps;
	const qboolean unblockable = PM_SaberInnonblockableAttack(aps->torsoAnim);

	if (!unblockable
		&& bps->ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING
		&& bps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK
		&& bps->SHR_blockPoints > BLOCKPOINTS_FATIGUE)
	{
		return; // a perfect block: no wear
	}
	float amount = 0.0f;
	qboolean heavy = qfalse;
	if (unblockable || PM_SaberInSpecialAttack(aps->torsoAnim))
	{
		amount = 4.0f;
		heavy = qtrue;
	}
	else
	{
		switch (aps->SHR_saberAnimLevel)
		{
		case SS_STRONG:
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
		case SS_TAVION:
			amount = 4.0f;
			heavy = qtrue;
			break;
		case SS_MEDIUM:
			amount = 2.0f;
			break;
		default:
			amount = 1.0f;
			break;
		}
	}
	WP_SaberWearAdd(blocker, attacker, amount, heavy);
}

#ifdef SP_GAME
// a saber hit on the hilt (G_GetHitLocFromSurfName): qtrue when it was a breakable saber's hilt
qboolean WP_SaberWearHiltHit(gentity_t* ent, const char* surfName, const saberType_t saberType)
{
	if (!surfName || (Q_stricmpn("w_", surfName, 2) && Q_stricmpn("saber", surfName, 5) && Q_stricmp("cylinder01", surfName)))
	{
		return qfalse;
	}
	if (!WP_SaberBreakable(ent))
	{
		return qfalse;
	}
	WP_SaberWearAdd(ent, nullptr, saberType == SABER_SITH_SWORD ? 40.0f : 20.0f, qtrue);
#else
// a saber trace just hit victim's ghoul2 (G_G2TraceCollide): wear if it hit the hilt of a breakable saber
void WP_SaberWearHiltTrace(gentity_t* victim, const gentity_t* attacker)
{
	char surf_name[MAX_QPATH] = { 0 };

	if (!victim || !victim->client || !victim->ghoul2 || !attacker || !attacker->client || attacker == victim)
	{
		return;
	}
	gclient_t* client = victim->client;
	if (client->g2LastSurfaceTime != level.time || client->g2LastSurfaceModel <= G2MODEL_PLAYER
		|| client->saberWearHiltDebounce > level.time || !WP_SaberBreakable(victim))
	{
		return;
	}
	surf_name[0] = 0;
	trap->G2API_GetSurfaceName(victim->ghoul2, client->g2LastSurfaceHit, client->g2LastSurfaceModel, surf_name);
	if (!surf_name[0] || (Q_stricmpn("w_", surf_name, 2) && Q_stricmpn("saber", surf_name, 5) && Q_stricmp("cylinder01", surf_name)))
	{
		return;
	}
	client->saberWearHiltDebounce = level.time + 500;
	WP_SaberWearAdd(victim, attacker, attacker->client->saber[0].type == SABER_SITH_SWORD ? 40.0f : 20.0f, qtrue);
}

extern int NPC_SaberConfigIndex(const gentity_t* npc, int saberNum);

// swap the staff for its broken pieces: brokenSaber1 in the right hand, brokenSaber2 in the left, dual style
static qboolean WP_SaberWearSwap(gentity_t* ent)
{
	gclient_t* client = ent->client;
	char piece1[SABER_NAME_LENGTH] = { 0 };
	char piece2[SABER_NAME_LENGTH] = { 0 };
	const saber_colors_t color1 = client->saber[0].blade[0].color;
	const saber_colors_t color2 = client->saber[0].numBlades > 1 ? client->saber[0].blade[1].color : color1;

	Q_strncpyz(piece1, client->saber[0].brokenSaber1, sizeof piece1);
	Q_strncpyz(piece2, client->saber[0].brokenSaber2[0] ? client->saber[0].brokenSaber2 : "none", sizeof piece2);
	if (!piece1[0])
	{
		return qfalse;
	}

	if (ent->s.number < MAX_CLIENTS)
	{
		// pers.saber1/2 + the configstring: every client sees the pieces (the colours are the player's color1/color2)
		G_SetSaber(ent, 0, piece1, qtrue);
		G_SetSaber(ent, 1, piece2, qtrue);
		client_userinfo_changed(ent->s.number);
	}
	else
	{
		WP_SetSaber(ent->s.number, client->saber, 0, piece1);
		WP_SetSaber(ent->s.number, client->saber, 1, piece2);
	}
	for (int i = 0; i < MAX_BLADES; i++)
	{
		client->saber[0].blade[i].color = color1;
		client->saber[1].blade[i].color = color2;
	}
	if (ent->s.number >= MAX_CLIENTS)
	{
		ent->s.npcSaber1 = NPC_SaberConfigIndex(ent, 0);
		ent->s.npcSaber2 = client->saber[1].model[0] ? NPC_SaberConfigIndex(ent, 1) : 0;
	}
	G_SaberModelSetupAll(ent);

	if (client->saber[1].model[0])
	{
		client->ps.fd.saber_anim_levelBase = client->ps.fd.saberAnimLevel = client->ps.fd.saberDrawAnimLevel = SS_DUAL;
		client->saberCycleQueue = SS_DUAL;
	}
#endif
	return qtrue;
}

static void WP_SaberWearBreak(gentity_t* ent, const qboolean heavy)
{
	gclient_t* client = ent->client;
#ifdef SP_GAME
	vec3_t fwd = {}, push = {};

	client->ps.stats[STAT_SABER_WEAR] = 0;
	client->ps.stats[STAT_SABER_WEAR_TIMER] = 0;

	G_PlayEffect("sparks/spark_explosion", client->renderInfo.handRPoint);
	G_Sound(ent, G_SoundIndex("sound/weapons/saber/saberoffquick.mp3"));

	if (!WP_SaberDoBreak(ent))
	{
		return;
	}
	client->ps.stats[STAT_SABER_BREAK_SAFE] = level.time + 1500;
#else
	vec3_t fwd = { 0 }, push = { 0 }, org = { 0 }, up = { 0, 0, 1 };

	client->ps.stats[STAT_SABER_WEAR] = 0;
	client->saberWearTimer = 0;

	VectorCopy(client->lastSaberBase_Always, org);
	G_PlayEffectID(G_EffectIndex("sparks/spark_explosion"), org, up);
	G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saberoffquick.mp3"));

	if (!WP_SaberWearSwap(ent))
	{
		return;
	}
	client->saberBreakSafeTime = level.time + 1500;
#endif

	AngleVectors(client->ps.viewangles, fwd, NULL, NULL);
	fwd[2] = 0;
	VectorNormalize(fwd);
	VectorScale(fwd, -1.0f, push);
	if (client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		if (heavy)
		{
			// knocked down, the right-hand half knocked away
			G_Knockdown(ent, ent, push, 300, qtrue);
#ifdef SP_GAME
			if (client->ps.dualSabers)
			{
				WP_SaberLose(ent, nullptr);
#else
			if (client->saber[1].model[0] && client->ps.saberEntityNum)
			{
				vec3_t throw_vel = { 0 };
				VectorScale(push, 150.0f, throw_vel);
				throw_vel[2] = 350.0f;
				WP_saberKnockOutOfHand(&g_entities[client->ps.saberEntityNum], ent, throw_vel);
#endif
			}
		}
		else
		{
			VectorMA(client->ps.velocity, 150.0f, push, client->ps.velocity);
			G_Stagger(ent);
		}
	}
	else
	{
		VectorMA(client->ps.velocity, heavy ? 300.0f : 150.0f, push, client->ps.velocity);
	}
	if (ent->s.number < MAX_CLIENTS)
	{
#ifdef SP_GAME
		gi.SendServerCommand(ent->s.number, "cp \"Your saber staff broke!\"");
#else
		trap->SendServerCommand(ent->s.number, "cp \"Your saber staff broke!\"");
#endif
	}
}

// every client think: recovery, the cracked sparks, the break when it is due
void WP_SaberWearThink(gentity_t* ent, const int msec)
{
	if (!ent || !ent->client)
	{
		return;
	}
#ifdef SP_GAME
	playerState_t* ps = &ent->client->ps;
#else
	gclient_t* client = ent->client;
	playerState_t* ps = &client->ps;
#endif
	if (!WP_SaberBreakable(ent))
	{
		ps->stats[STAT_SABER_WEAR] = 0;
#ifdef SP_GAME
		ps->stats[STAT_SABER_WEAR_TIMER] = 0;
		return;
	}
	int wear = ps->stats[STAT_SABER_WEAR];
	if (wear >= SABERWEAR_BREAK)
	{
		// at the end of the swing (not while it is thrown, holstered or locked)
		if (ps->saberInFlight || !ps->SaberActive() || ps->saberLockTime > level.time
			|| PM_SaberInStart(ps->saberMove) || PM_SaberInTransition(ps->saberMove) || PM_SaberInAttack(ps->saberMove))
		{
#else
		client->saberWearTimer = 0;
		return;
	}
	const int wear = ps->stats[STAT_SABER_WEAR];
	if (wear >= SABERWEAR_BREAK)
	{
		// at the end of the swing (not while it is thrown, holstered or locked)
		if (ps->saberInFlight || BG_SabersOff(ps) || ps->saberLockTime > level.time
			|| PM_SaberInStart(ps->saberMove) || PM_SaberInTransition(ps->saberMove) || PM_SaberInAttack(ps->saberMove))
		{
#endif
			return;
		}
		WP_SaberWearBreak(ent, wear == SABERWEAR_BREAK_HEAVY ? qtrue : qfalse);
		return;
	}
#ifdef SP_GAME
	if (wear > SABERWEAR_CRACKED && ps->SaberActive() && Q_irand(0, 1500) < msec)
	{
		G_PlayEffect("sparks/spark_nosnd", ent->client->renderInfo.handRPoint);
	}
	if (wear > 0)
	{
		ps->stats[STAT_SABER_WEAR_TIMER] -= msec;
		if (ps->stats[STAT_SABER_WEAR_TIMER] <= 0)
		{
#else
	if (wear > SABERWEAR_CRACKED && !BG_SabersOff(ps) && Q_irand(0, 1500) < msec)
	{
		vec3_t org = { 0 }, up = { 0, 0, 1 };
		VectorCopy(client->lastSaberBase_Always, org);
		G_PlayEffectID(G_EffectIndex("sparks/spark_nosnd"), org, up);
	}
	if (wear > 0)
	{
		client->saberWearTimer -= msec;
		if (client->saberWearTimer <= 0)
		{
#endif
			const int wear_floor = wear > SABERWEAR_CRACKED ? SABERWEAR_CRACKED + 1 : 0;
			if (wear > wear_floor)
			{
				ps->stats[STAT_SABER_WEAR] = wear - 1;
			}
#ifdef SP_GAME
			ps->stats[STAT_SABER_WEAR_TIMER] = 1000;
		}
	}
}
#else
			client->saberWearTimer = 1000;
		}
	}
}
#endif
