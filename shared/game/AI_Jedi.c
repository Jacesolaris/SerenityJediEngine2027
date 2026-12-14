/*
#============================================================================
# Copyright (C) 2013 - 2018, SerenityJediEngine2027 contributors
#
# This file is part of the SerenityJediEngine2027 source code.
#
# SerenityJediEngine2027 is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, see <http://www.gnu.org/licenses/>.
#============================================================================
*/

// AI_Jedi for both games. SP's version is built on C++ classes that the MP game rewrote in C, so this file
// still holds both complete versions; was code/game/AI_Jedi.cpp and codemp/game/NPC_AI_Jedi.c.

#include "game/g_npcshared.h"
extern int G_DynSkill(int base); // wp_saberblocking.cpp / w_saberblocking.c (g_dynamicDifficulty)

#ifdef SP_GAME

#include "game/b_local.h"
#include "game/anims.h"
#include "game/wp_saber.h"
#include "qcommon/tri_coll_test.h"
#include "game/g_navigator.h"
#include "cgame/cg_local.h"
#include "game/g_functions.h"
#include <qcommon/q_math.h>
#include "game/bg_public.h"
#include <qcommon/q_shared.h>
#include <cmath>
#include <cgame/cg_camera.h>
#include "game/ai.h"
#include "game/bstate.h"
#include "game/b_public.h"
#include "game/ghoul2_shared.h"
#include "game/g_local.h"
#include "game/g_public.h"
#include "game/g_shared.h"
#include "game/hitlocs.h"
#include "game/statindex.h"
#include "game/surfaceflags.h"
#include "game/teams.h"
#include "game/weapons.h"
#include <rd-common/mdx_format.h>
#include <qcommon/q_color.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_string.h>

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2019 SJE   		                    ///
///								    https://www.moddb.com/mods/movie-duels											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

//Externs
extern qboolean G_ValidEnemy(const gentity_t* self, const gentity_t* enemy);
extern void CG_DrawAlert(vec3_t origin, float rating);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold = 0.0f);
extern void G_StartMatrixEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
extern void G_StartStasisEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
extern void ForceJump(gentity_t* self, const usercmd_t* ucmd);
extern void NPC_ClearLookTarget(const gentity_t* self);
extern void NPC_SetLookTarget(const gentity_t* self, int entNum, int clearTime);
extern void NPC_TempLookTarget(const gentity_t* self, int lookEntNum, int minLookTime, int maxLookTime);
extern qboolean G_ExpandPointToBBox(vec3_t point, const vec3_t mins, const vec3_t maxs, int ignore, int clipmask);
extern gitem_t* FindItemForAmmo(ammo_t ammo);
extern void ForceLightning(gentity_t* self);
extern void ForceHeal(gentity_t* self);
extern void ForceRage(gentity_t* self);
extern void ForceProtect(gentity_t* self);
extern void ForceAbsorb(gentity_t* self);
extern void ForceStasis(gentity_t* self);
extern void ForceDarkStasis(gentity_t* self);
extern void ForceDestruction(gentity_t* self);
extern void ForceFear(gentity_t* self);
extern void ForceLightningStrike(gentity_t* self);
extern qboolean ForceDrain2(gentity_t* self);
extern int WP_MissileBlockForBlock(int saber_block);
extern qboolean WP_ForcePowerUsable(const gentity_t* self, forcePowers_t force_power, int override_amt);
extern qboolean WP_ForcePowerAvailable(const gentity_t* self, forcePowers_t force_power, int override_amt);
extern void WP_ForcePowerStop(gentity_t* self, forcePowers_t force_power);
extern void WP_KnockdownTurret(gentity_t* pas);
extern void WP_DeactivateSaber(const gentity_t* self, qboolean clear_length = qfalse);
extern int PM_AnimLength(const int index, const animNumber_t anim);
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInSpecialAttack(int anim);
extern qboolean PM_SaberInAttack(int move);
extern qboolean PM_SaberInBounce(const int move);
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_SaberInKnockaway(int move);
extern qboolean PM_SaberInReflect(int move);
extern qboolean PM_SaberInBrokenParry(int move);
extern qboolean PM_SaberInDeflect(int move);
extern qboolean PM_SpinningSaberAnim(int anim);
extern qboolean PM_FlippingAnim(int anim);
extern qboolean PM_RollingAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InRoll(const playerState_t* ps);
extern qboolean PM_InGetUp(const playerState_t* ps);
extern qboolean PM_InSpecialJump(int anim);
extern qboolean PM_SuperBreakWinAnim(int anim);
extern qboolean PM_InOnGroundAnim(playerState_t* ps);
extern qboolean PM_DodgeAnim(int anim);
extern qboolean PM_DodgeHoldAnim(int anim);
extern qboolean PM_InAirKickingAnim(int anim);
extern qboolean PM_KickingAnim(int anim);
extern qboolean PM_StabDownAnim(int anim);
extern qboolean PM_SuperBreakLoseAnim(int anim);
extern qboolean PM_SaberInKata(saberMoveName_t saberMove);
extern qboolean PM_InRollIgnoreTimer(const playerState_t* ps);
extern qboolean PM_PainAnim(int anim);
extern qboolean G_CanKickEntity(const gentity_t* self, const gentity_t* target);
extern saberMoveName_t G_PickAutoKick(const gentity_t* self, const gentity_t* enemy, qboolean store_move);
extern saberMoveName_t g_pick_auto_multi_kick(gentity_t* self, qboolean allow_singles, qboolean store_move);
extern qboolean NAV_DirSafe(const gentity_t* self, vec3_t dir, float dist);
extern qboolean NAV_MoveDirSafe(const gentity_t* self, const usercmd_t* cmd, float distScale = 1.0f);
extern float NPC_EnemyRangeFromBolt(int boltIndex);
extern qboolean WP_SabersCheckLock2(gentity_t* attacker, gentity_t* defender, sabersLockMode_t lock_mode);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
extern qboolean G_EntIsBreakable(int entityNum, const gentity_t* breaker);
extern qboolean PM_LockedAnim(int anim);
extern qboolean G_ClearLineOfSight(const vec3_t point1, const vec3_t point2, int ignore, int clipmask);
extern qboolean PM_WalkingOrRunningAnim(int anim);
extern void ForceGrip(gentity_t* self);
extern qboolean PM_SaberInTransition(int move);
extern void PM_AddBlockFatigue(playerState_t* ps, int fatigue);
extern void PM_AddFatigue(playerState_t* ps, int fatigue);
extern qboolean NPC_IsAlive(const gentity_t* self, const gentity_t* npc);
extern qboolean IsSurrendering(const gentity_t* self);
extern qboolean IsRespecting(const gentity_t* self);
extern qboolean IsCowering(const gentity_t* self);
extern qboolean IsAnimRequiresResponce(const gentity_t* self);
extern qboolean WP_AbsorbKick(gentity_t* hitEnt, gentity_t* pusher, vec3_t push_dir);
extern qboolean BG_InKnockDown(int anim);
extern void ForceGrasp(gentity_t* ent);
extern qboolean WP_SaberAttacking(const gentity_t* self);
extern void ForceTelepathy(gentity_t* self);
extern qboolean wp_saber_block_check_random(gentity_t* self, vec3_t hitloc);
qboolean Jedi_EvasionRoll(gentity_t* ai_ent);
extern qboolean NPC_IsOversized(const gentity_t* self);
extern qboolean wp_saber_Off_Dash_Evasion(gentity_t* self, vec3_t hitloc);
extern cvar_t* d_slowmodeath;
extern cvar_t* g_saberNewControlScheme;
extern int parryDebounce[];
extern cvar_t* g_DebugSaberCombat;
extern cvar_t* g_saberAIDefend; // saber NPCs defend first: quick parry re-think, no attack into a swing (2026-11-09)
void NPC_CheckEvasion(void);
extern void Boba_ChangeWeapon(int wp);
extern void Boba_FireDecide();
extern void RT_FireDecide();
extern void Boba_FlyStart(gentity_t* self);
extern void WP_DeactivateLightSaber(const gentity_t* self);
extern qboolean PM_SaberInReturn(int move);
extern qboolean PM_SaberInMassiveBounce(int move);
extern qboolean PM_SaberInBashedAnim(const int anim);
extern qboolean PM_CrouchAnim(const int anim);
constexpr auto MELEE_DIST_SQUARED = 6400;
qboolean Jedi_SaberBusy(const gentity_t* self);
extern void AddNPCBlockPointBonus(const gentity_t* self);
extern void WP_BlockPointsDrain(const gentity_t* self, int fatigue);
extern void NPC_BSST_Patrol();
extern void NPC_BSSniper_Default();
extern void G_UcmdMoveForDir(const gentity_t* self, usercmd_t* cmd, vec3_t dir);
extern void npc_check_speak(gentity_t* speaker_npc);
extern void WP_Melee(gentity_t* ent);
extern cvar_t* g_npcSpecialAttackFreq;
constexpr auto TWINS_DANGER_DIST_EASY = 128.0f * 128.0f;
constexpr auto TWINS_DANGER_DIST_MEDIUM = 192.0f * 192.0f;
constexpr auto TWINS_DANGER_DIST_HARD = 256.0f * 256.0f;
static void Jedi_Patrol();
constexpr auto APEX_HEIGHT = 200.0f;
#define	PARA_WIDTH		(sqrt(APEX_HEIGHT)+sqrt(APEX_HEIGHT))
constexpr auto JUMP_SPEED = 200.0f;

//Locals
qboolean Jedi_WaitingAmbush(const gentity_t* self);
qboolean Rosh_BeingHealed(const gentity_t* self);
qboolean jedi_forbidden_kicker(const gentity_t* self);

// Difficulty-based special attack helpers
static int jedi_get_kata_cooldown_duration()
{
	// Kata cooldown duration based on difficulty
	// Padawan (g_spskill 0): 10-16 seconds (more recovery time)
	// Jedi (g_spskill 1): 7-12 seconds (standard)
	// Jedi Knight / Jedi Master (g_spskill 2): 5-9 seconds (faster attacks)
	switch (g_spskill->integer)
	{
	case 0: // Padawan
		return Q_irand(10000, 16000);
	case 1: // Jedi
		return Q_irand(7000, 12000);
	case 2: // Jedi Knight / Jedi Master
	default:
		return Q_irand(5000, 9000);
	}
}

static qboolean enemy_in_striking_range = qfalse;
static int jediSpeechDebounceTime[TEAM_NUM_TEAMS]; //used to stop several jedi from speaking all at once

static qboolean In_field_of_vision(vec3_t viewangles, const float fov, vec3_t angles)
{
	for (int i = 0; i < 2; i++)
	{
		const float angle = AngleMod(viewangles[i]);
		angles[i] = AngleMod(angles[i]);
		float diff = angles[i] - angle;

		if (angles[i] > angle)
		{
			if (diff > 180.0f)
				diff -= 360.0f;
		}
		else
		{
			if (diff < -180.0f)
				diff += 360.0f;
		}

		if (diff > 0.0f)
		{
			if (diff > fov * 0.5f)
				return qfalse;
		}
		else
		{
			if (diff < -fov * 0.5f)
				return qfalse;
		}
	}

	return qtrue;
}

static qboolean Jedi_Trainer(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
	if (self->client->NPC_class == CLASS_KYLE
		&& self->s.weapon == WP_SABER
		&& Q_stricmp("JediSaberTrainer", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean npc_is_jedi(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_SITHLORD:
	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LUKE:
	case CLASS_MORGANKATARN:
	case CLASS_REBORN:
	case CLASS_SHADOWTROOPER:
	case CLASS_TAVION:
	case CLASS_ALORA:
	case CLASS_YODA:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

static qboolean npc_force_master(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_SITHLORD:
	case CLASS_REBORN:
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

qboolean npc_is_sith_lord(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
		return qtrue;
	default:
		break;
	}

	return qfalse;
}

static qboolean npc_should_not_throw_saber(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
	case CLASS_KYLE:
	case CLASS_LUKE:
		return qtrue;
	default:
		break;
	}

	return qfalse;
}

qboolean npc_is_light_jedi(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LUKE:
	case CLASS_MONMOTHA:
	case CLASS_MORGANKATARN:
	case CLASS_YODA:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

qboolean npc_is_dark_jedi(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_ALORA:
	case CLASS_DESANN:
	case CLASS_REBORN:
	case CLASS_SHADOWTROOPER:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

static qboolean npc_is_staff_style(const gentity_t* self)
{
	if (!Q_stricmp("md_magnaguard", self->NPC_type)
		|| !Q_stricmp("md_inquisitor", self->NPC_type)
		|| !Q_stricmp("md_inquisitor_rebels", self->NPC_type)
		|| !Q_stricmp("md_templeguard_inquisitor", self->NPC_type)
		|| !Q_stricmp("md_5thbrother", self->NPC_type)
		|| !Q_stricmp("md_7thsister", self->NPC_type)
		|| !Q_stricmp("md_8thbrother", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels2", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels3", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels4", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels5", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels6", self->NPC_type)
		|| !Q_stricmp("md_jbrute", self->NPC_type)
		|| !Q_stricmp("md_templeguard", self->NPC_type)
		|| !Q_stricmp("md_sidious_tcw", self->NPC_type)
		//
		|| !Q_stricmp("md_maul_tcw_staff", self->NPC_type)
		|| !Q_stricmp("md_maul_solo", self->NPC_type)
		|| !Q_stricmp("md_maul_solo_hood", self->NPC_type)
		|| !Q_stricmp("md_mau_luke", self->NPC_type)
		|| !Q_stricmp("md_mau_luke_robed", self->NPC_type)
		|| !Q_stricmp("md_mau_luke_hooded", self->NPC_type)
		//
		|| !Q_stricmp("md_savage", self->NPC_type)
		|| !Q_stricmp("md_galen", self->NPC_type)
		|| !Q_stricmp("md_galen_jt", self->NPC_type)
		|| !Q_stricmp("md_galencjr", self->NPC_type)
		|| !Q_stricmp("md_starkiller", self->NPC_type)
		|| !Q_stricmp("md_sithstalker", self->NPC_type)
		|| !Q_stricmp("md_stk_lord", self->NPC_type)
		|| !Q_stricmp("md_stk_tat", self->NPC_type)
		|| !Q_stricmp("darthdesolous", self->NPC_type)
		|| !Q_stricmp("purge_trooper", self->NPC_type)
		|| !Q_stricmp("cal_kestis_staff", self->NPC_type)
		|| !Q_stricmp("md_2ndsister", self->NPC_type)
		|| !Q_stricmp("md_shadowguard", self->NPC_type)
		|| !Q_stricmp("md_ven_dual", self->NPC_type)
		|| !Q_stricmp("md_pguard5", self->NPC_type)
		|| !Q_stricmp("md_mau_dof", self->NPC_type)
		|| !Q_stricmp("md_mau2_dof", self->NPC_type)
		|| !Q_stricmp("md_mau3_dof", self->NPC_type)
		|| !Q_stricmp("md_mag_egg", self->NPC_type)
		|| !Q_stricmp("md_mag_ga", self->NPC_type)
		|| !Q_stricmp("md_ven_ga", self->NPC_type)
		|| !Q_stricmp("md_mau_luke", self->NPC_type)
		|| !Q_stricmp("darthphobos", self->NPC_type)
		|| !Q_stricmp("md_tus5_tc", self->NPC_type)
		|| !Q_stricmp("md_sta_tfu", self->NPC_type)
		|| !Q_stricmp("md_gua1_tfu", self->NPC_type)
		|| !Q_stricmp("md_sta_cs", self->NPC_type)
		|| !Q_stricmp("md_gua_am", self->NPC_type)
		|| !Q_stricmp("md_gua2_am", self->NPC_type)
		|| !Q_stricmp("md_mag_am", self->NPC_type)
		|| !Q_stricmp("md_mag2_am", self->NPC_type)
		|| !Q_stricmp("JediF", self->NPC_type)
		|| !Q_stricmp("JediMaster", self->NPC_type)
		|| !Q_stricmp("jedi_kdm1", self->NPC_type)
		|| !Q_stricmp("jedi_tf1", self->NPC_type)
		|| !Q_stricmp("reborn_staff", self->NPC_type)
		|| !Q_stricmp("reborn_staff2", self->NPC_type)
		|| !Q_stricmp("RebornMasterStaff", self->NPC_type)
		|| !Q_stricmp("md_jed7_jt", self->NPC_type)
		|| !Q_stricmp("md_jed12_jt", self->NPC_type)
		|| !Q_stricmp("md_jed14_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster3_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster5_jt", self->NPC_type)
		|| !Q_stricmp("md_guard_jt", self->NPC_type)
		|| !Q_stricmp("md_guardboss_jt", self->NPC_type)
		|| !Q_stricmp("md_jedibrute_jt", self->NPC_type)
		|| !Q_stricmp("md_maul", self->NPC_type)
		|| !Q_stricmp("md_maul_robed", self->NPC_type)
		|| !Q_stricmp("md_maul_hooded", self->NPC_type)
		|| !Q_stricmp("md_maul_wots", self->NPC_type)
		|| !Q_stricmp("md_vindican", self->NPC_type)
		|| !Q_stricmp("md_vindican_hooded", self->NPC_type)
		|| !Q_stricmp("md_bandon", self->NPC_type)
		|| !Q_stricmp("md_bastila", self->NPC_type)
		|| !Q_stricmp("md_bastila_robed", self->NPC_type)
		|| !Q_stricmp("md_bastila_dark", self->NPC_type))
	{
		//staff only
		return qtrue;
	}

	return qfalse;
}

static qboolean npc_is_dual_style(const gentity_t* self)
{
	// holding two sabers (an NPC file's saber2, or a script's SET_SABER2 - e.g. Barriss in the Clone Wars
	// mission): dual, whatever the NPC type. The names below are only the NPCs that start with two.
	if (self->client && self->client->ps.dualSabers)
	{
		return qtrue;
	}
	if (!Q_stricmp("md_grievous", self->NPC_type)
		|| !Q_stricmp("md_grievous4", self->NPC_type)
		|| !Q_stricmp("md_grievous_robed", self->NPC_type)
		|| !Q_stricmp("md_clone_assassin", self->NPC_type)
		|| !Q_stricmp("md_jango", self->NPC_type)
		|| !Q_stricmp("md_jango_geo", self->NPC_type)
		|| !Q_stricmp("md_ani_ep2_dual", self->NPC_type)
		|| !Q_stricmp("md_serra", self->NPC_type)
		|| !Q_stricmp("md_ahsoka", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_padawan", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_tcw", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_eva", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_totj", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_mortis", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7_r", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7_y", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7_y_r", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_rebels", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_rebels_poncho", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_tm", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_h_tm", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_p_tm", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_ahs", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_h_ahs", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_p_ahs", self->NPC_type)
		|| !Q_stricmp("md_ventress", self->NPC_type)
		|| !Q_stricmp("md_ven_ns", self->NPC_type)
		|| !Q_stricmp("md_ven_bh", self->NPC_type)
		|| !Q_stricmp("md_ven_dg", self->NPC_type)
		|| !Q_stricmp("md_asharad", self->NPC_type)
		|| !Q_stricmp("md_asharad_tus", self->NPC_type)
		|| !Q_stricmp("boba_fett", self->NPC_type)
		|| !Q_stricmp("boba_fett_esb", self->NPC_type)
		|| !Q_stricmp("md_pguard4", self->NPC_type)
		|| !Q_stricmp("md_grie_egg", self->NPC_type)
		|| !Q_stricmp("md_grie3_egg", self->NPC_type)
		|| !Q_stricmp("md_grie4_egg", self->NPC_type)
		|| !Q_stricmp("md_fet_ga", self->NPC_type)
		|| !Q_stricmp("md_fet2_ga", self->NPC_type)
		|| !Q_stricmp("md_fet3_ga", self->NPC_type)
		|| !Q_stricmp("md_ven2_ga", self->NPC_type)
		|| !Q_stricmp("md_ket_jt", self->NPC_type)
		|| !Q_stricmp("md_fet_ka", self->NPC_type)
		|| !Q_stricmp("md_fet2_ka", self->NPC_type)
		|| !Q_stricmp("md_clo2_rt", self->NPC_type)
		|| !Q_stricmp("md_clo5_rt", self->NPC_type)
		|| !Q_stricmp("reborn_dual", self->NPC_type)
		|| !Q_stricmp("reborn_dual2", self->NPC_type)
		|| !Q_stricmp("alora_dual", self->NPC_type)
		|| !Q_stricmp("JediTrainer", self->NPC_type)
		|| !Q_stricmp("jedi_zf2", self->NPC_type)
		|| !Q_stricmp("RebornMasterDual", self->NPC_type)
		|| !Q_stricmp("Tavion_scepter", self->NPC_type)
		|| !Q_stricmp("md_jed6_jt", self->NPC_type)
		|| !Q_stricmp("md_jed11_jt", self->NPC_type)
		|| !Q_stricmp("md_jed13_jt", self->NPC_type)
		|| !Q_stricmp("md_jediknight2_jt", self->NPC_type)
		|| !Q_stricmp("md_jediveteran2_jt", self->NPC_type)
		|| !Q_stricmp("md_jediveteran3_jt", self->NPC_type)
		|| !Q_stricmp("md_serra_jt", self->NPC_type)
		|| !Q_stricmp("md_jango_dual", self->NPC_type)
		|| !Q_stricmp("stormie_tfa_riot", self->NPC_type)
		|| !Q_stricmp("armorer", self->NPC_type)
		|| !Q_stricmp("md_malicos", self->NPC_type)
		|| !Q_stricmp("purge_trooper_dual", self->NPC_type)
		|| !Q_stricmp("md_krayt", self->NPC_type)
		|| !Q_stricmp("md_krayt_reborn", self->NPC_type)
		|| !Q_stricmp("md_boc", self->NPC_type)
		|| !Q_stricmp("md_maul_tcw_dual", self->NPC_type)
		|| !Q_stricmp("md_revanr", self->NPC_type)
		|| !Q_stricmp("md_revanr_nomask", self->NPC_type)
		|| !Q_stricmp("md_revanr_nomask_nh", self->NPC_type))
	{
		//dual only
		return qtrue;
	}

	return qfalse;
}

static qboolean npc_can_do_slap()
{
	if (NPC->health <= 1
		|| PM_SaberInStart(NPC->client->ps.saberMove)
		|| PM_SaberInTransition(NPC->client->ps.saberMove)
		|| BG_InKnockDown(NPC->client->ps.legsAnim)
		|| BG_InKnockDown(NPC->client->ps.torsoAnim)
		|| PM_InRoll(&NPC->client->ps)
		|| PM_SuperBreakLoseAnim(NPC->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(NPC->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(NPC->client->ps.torsoAnim)
		|| PM_InSpecialJump(NPC->client->ps.torsoAnim)
		|| PM_SaberInBounce(NPC->client->ps.saberMove)
		|| PM_SaberInKnockaway(NPC->client->ps.saberMove)
		|| PM_SaberInBrokenParry(NPC->client->ps.saberMove)
		|| jedi_forbidden_kicker(NPC)
		|| NPC->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| NPC->client->NPC_class == CLASS_YODA
		|| (NPC->client->ps.blockPoints < BLOCKPOINTS_FIVE)
		|| NPC->client->ps.forcePower < BLOCKPOINTS_FIVE)
	{
		return qfalse;
	}

	if (NPC->client->NPC_class == CLASS_SITHLORD
		|| NPC->client->NPC_class == CLASS_DESANN
		|| NPC->client->NPC_class == CLASS_VADER
		|| NPC->client->NPC_class == CLASS_JEDI
		|| NPC->client->NPC_class == CLASS_KYLE
		|| NPC->client->NPC_class == CLASS_LUKE
		|| NPC->client->NPC_class == CLASS_MORGANKATARN
		|| NPC->client->NPC_class == CLASS_REBORN
		|| NPC->client->NPC_class == CLASS_SHADOWTROOPER
		|| NPC->client->NPC_class == CLASS_TAVION
		|| NPC->client->NPC_class == CLASS_ALORA)
	{
		return qtrue;
	}

	return qfalse;
}

void npc_cultist_destroyer_precache()
{
	G_SoundIndex("sound/movers/objects/green_beam_lp2.wav");
	G_EffectIndex("force/destruction_exp");
}

void npc_shadow_trooper_precache()
{
	RegisterItem(FindItemForAmmo(AMMO_FORCE));
	G_SoundIndex("sound/chars/shadowtrooper/cloak.wav");
	G_SoundIndex("sound/chars/shadowtrooper/decloak.wav");
}

void npc_rosh_dark_precache()
{
	G_EffectIndex("force/kothos_recharge.efx");
	G_EffectIndex("force/kothos_beam.efx");
}

void npc_sbd_precache()
{
	G_SoundIndex("sound/chars/SBD/SBDWalk2.mp3");
	G_SoundIndex("sound/chars/SBD/SBDRun.mp3");
	G_SoundIndex("sound/chars/SBD/SBDStep.mp3");
	G_SoundIndex("sound/chars/SBD/SBDStep1.mp3");
	G_SoundIndex("sound/chars/SBD/SBDStep2.mp3");
	G_SoundIndex("sound/chars/SBD/SBDStep3.wav");
}

void jedi_clear_timers(const gentity_t* ent)
{
	TIMER_Set(ent, "roamTime", 0);
	TIMER_Set(ent, "chatter", 0);
	TIMER_Set(ent, "strafeLeft", 0);
	TIMER_Set(ent, "strafeRight", 0);
	TIMER_Set(ent, "noStrafe", 0);
	TIMER_Set(ent, "walking", 0);
	TIMER_Set(ent, "taunting", 0);
	TIMER_Set(ent, "parryTime", 0);
	TIMER_Set(ent, "parryReCalcTime", 0);
	TIMER_Set(ent, "forceJumpChasing", 0);
	TIMER_Set(ent, "jumpChaseDebounce", 0);
	TIMER_Set(ent, "moveforward", 0);
	TIMER_Set(ent, "moveback", 0);
	TIMER_Set(ent, "movenone", 0);
	TIMER_Set(ent, "moveright", 0);
	TIMER_Set(ent, "moveleft", 0);
	TIMER_Set(ent, "movecenter", 0);
	TIMER_Set(ent, "saberLevelDebounce", 0);
	TIMER_Set(ent, "noRetreat", 0);
	TIMER_Set(ent, "holdLightning", 0);
	TIMER_Set(ent, "gripping", 0);
	TIMER_Set(ent, "draining", 0);
	TIMER_Set(ent, "noturn", 0);
	TIMER_Set(ent, "specialEvasion", 0);
	TIMER_Set(ent, "smackTime", 0);
	TIMER_Set(ent, "TalkTime", 0);
	TIMER_Set(ent, "blocking", 0);
	TIMER_Set(ent, "regenerate", 0);
	TIMER_Set(ent, "TalkTiming", 0);
	TIMER_Set(ent, "noKata", 0);
	TIMER_Set(ent, "kyleTakesSaber", 0);
	TIMER_Set(ent, "grasping", 0);
	TIMER_Set(ent, "DeactivateTime", 0);
}

qboolean Jedi_CultistDestroyer(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
	if (self->client->NPC_class == CLASS_REBORN
		&& self->s.weapon == WP_MELEE
		&& Q_stricmp("cultist_destroyer", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean Jedi_CultistForceUser(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
	if (self->client->NPC_class == CLASS_REBORN
		&& Q_stricmp("cultist_destroyer", self->NPC_type) == 0
		|| Q_stricmp("cultist_grip", self->NPC_type) == 0
		|| Q_stricmp("cultist_lightning", self->NPC_type) == 0
		|| Q_stricmp("cultist_drain", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean jedi_forbidden_kicker(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}

	if (Q_stricmp("md_gorc", self->NPC_type) == 0
		|| Q_stricmp("md_maw", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

void Jedi_PlayBlockedPushSound(const gentity_t* self)
{
	if (!self->s.number)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_OUTFLANK1, EV_OUTFLANK2), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, EV_PUSHFAIL, 3000);
		}
	}
	else if (self->health > 0 && self->NPC && self->NPC->blockedSpeechDebounceTime < level.time)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_OUTFLANK1, EV_OUTFLANK2), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, EV_PUSHFAIL, 3000);
		}
		self->NPC->blockedSpeechDebounceTime = level.time + 3000;
	}
}

void Jedi_PlayDeflectSound(const gentity_t* self)
{
	// a thrown or dropped saber that is knocked away by a blade may have no owner to hit (saberHitEntity
	// ENTITYNUM_NONE / the world: hit_owner NULL): that crashed here (MD team 2026-10-29)
	if (!self || !self->client)
	{
		return;
	}
	if (!self->s.number)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_CHASE1, EV_CHASE3), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 3000);
		}
	}
	else if (self->health > 0 && self->NPC && self->NPC->blockedSpeechDebounceTime < level.time)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_CHASE1, EV_CHASE3), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 3000);
		}
		self->NPC->blockedSpeechDebounceTime = level.time + 3000;
	}
}

void NPC_Jedi_PlayConfusionSound(const gentity_t* self)
{
	if (self->health > 0)
	{
		if (self->client
			&& (self->client->NPC_class == CLASS_ALORA
				|| self->client->NPC_class == CLASS_TAVION
				|| self->client->NPC_class == CLASS_DESANN
				|| self->client->NPC_class == CLASS_SITHLORD
				|| self->client->NPC_class == CLASS_VADER))
		{
			G_AddVoiceEvent(self, Q_irand(EV_CONFUSE1, EV_CONFUSE3), 2000);
		}
		else if (Q_irand(0, 1))
		{
			if (!npc_is_dark_jedi(self))
			{
				G_AddVoiceEvent(self, Q_irand(EV_ESCAPING1, EV_ESCAPING3), 2000);
			}
			else
			{
				G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT3), 2000);
			}
		}
		else
		{
			if (!npc_is_dark_jedi(self))
			{
				G_AddVoiceEvent(self, Q_irand(EV_CONFUSE1, EV_CONFUSE3), 2000);
			}
			else
			{
				G_AddVoiceEvent(self, Q_irand(EV_GLOAT1, EV_GLOAT3), 2000);
			}
		}
	}
}

qboolean Jedi_StopKnockdown(gentity_t* self, const vec3_t push_dir)
{
	if (self->s.number < MAX_CLIENTS || !self->NPC)
	{
		//only NPCs
		return qfalse;
	}

	if (self->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1)
	{
		//only force-users
		return qfalse;
	}

	if (self->client->moveType == MT_FLYSWIM)
	{
		//can't knock me down when I'm flying
		return qtrue;
	}

	if (self->NPC && self->NPC->aiFlags & NPCAI_BOSS_CHARACTER)
	{
		//bosses always get out of a knockdown
	}
	else if (Q_irand(0, RANK_CAPTAIN + 5) > self->NPC->rank)
	{
		//lower their rank, the more likely they are fall down
		return qfalse;
	}

	vec3_t p_dir = { 0 }, fwd = { 0 }, right = { 0 };
	const vec3_t ang = { 0, self->currentAngles[YAW], 0 };
	const int strafe_time = Q_irand(1000, 2000);

	AngleVectors(ang, fwd, right, nullptr);
	VectorNormalize2(push_dir, p_dir);
	const float f_dot = DotProduct(p_dir, fwd);
	const float r_dot = DotProduct(p_dir, right);

	//flip or roll with it
	usercmd_t temp_cmd{};
	if (f_dot >= 0.4f)
	{
		temp_cmd.forwardmove = 127;
		TIMER_Set(self, "moveforward", strafe_time);
	}
	else if (f_dot <= -0.4f)
	{
		temp_cmd.forwardmove = -127;
		TIMER_Set(self, "moveback", strafe_time);
	}
	else if (r_dot > 0)
	{
		temp_cmd.rightmove = 127;
		TIMER_Set(self, "strafeRight", strafe_time);
		TIMER_Set(self, "strafeLeft", -1);
	}
	else
	{
		temp_cmd.rightmove = -127;
		TIMER_Set(self, "strafeLeft", strafe_time);
		TIMER_Set(self, "strafeRight", -1);
	}
	G_AddEvent(self, EV_JUMP, 0);

	if (!Q_irand(0, 1))
	{
		//flip
		self->client->ps.forceJumpCharge = 280;
		ForceJump(self, &temp_cmd);
	}
	else
	{
		//roll
		TIMER_Set(self, "duck", strafe_time);
	}
	self->painDebounceTime = 0; //so we do something

	return qtrue;
}

//===============================================================================================
//TAVION BOSS
//===============================================================================================
void NPC_TavionScepter_Precache()
{
	G_EffectIndex("scepter/beam_warmup.efx");
	G_EffectIndex("scepter/beam.efx");
	G_EffectIndex("scepter/slam_warmup.efx");
	G_EffectIndex("scepter/slam.efx");
	G_EffectIndex("scepter/impact.efx");
	G_SoundIndex("sound/weapons/scepter/loop.wav");
	G_SoundIndex("sound/weapons/scepter/slam_warmup.wav");
	G_SoundIndex("sound/weapons/scepter/beam_warmup.wav");
}

void NPC_TavionSithSword_Precache()
{
	G_EffectIndex("scepter/recharge.efx");
	G_EffectIndex("scepter/invincibility.efx");
	G_EffectIndex("scepter/sword.efx");
	G_SoundIndex("sound/weapons/scepter/recharge.wav");
}

static void Tavion_ScepterDamage()
{
	if (!NPC->ghoul2.size()
		|| NPC->weaponModel[1] <= 0)
	{
		return;
	}

	if (NPC->genericBolt1 != -1)
	{
		const int curTime = cg.time ? cg.time : level.time;
		qboolean hit = qfalse;
		int last_hit = ENTITYNUM_NONE;
		for (int time = curTime - 25; time <= curTime + 25 && !hit; time += 25)
		{
			mdxaBone_t bolt_matrix = { 0 };
			vec3_t tip = { 0 }, dir = { 0 }, base = { 0 };
			const vec3_t angles = { 0, NPC->currentAngles[YAW], 0 };
			trace_t trace = { qfalse };

			gi.G2API_GetBoltMatrix(NPC->ghoul2, NPC->weaponModel[1],
				NPC->genericBolt1,
				&bolt_matrix, angles, NPC->currentOrigin, time,
				nullptr, NPC->s.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(bolt_matrix, ORIGIN, base);
			gi.G2API_GiveMeVectorFromMatrix(bolt_matrix, NEGATIVE_X, dir);
			VectorMA(base, 512, dir, tip);
			if (d_saberCombat->integer > 1 || g_DebugSaberCombat->integer)
			{
				G_DebugLine(base, tip, 1000, 0x000000ff);
			}
			gi.trace(&trace, base, vec3_origin, vec3_origin, tip, NPC->s.number, MASK_SHOT, G2_RETURNONHIT, 10);
			if (trace.fraction < 1.0f)
			{
				//hit something
				gentity_t* traceEnt = &g_entities[trace.entityNum];

				//UGH
				G_PlayEffect(G_EffectIndex("scepter/impact.efx"), trace.endpos, trace.plane.normal);

				if (traceEnt->takedamage
					&& trace.entityNum != last_hit
					&& (!traceEnt->client || traceEnt == NPC->enemy || traceEnt->client->NPC_class != NPC->client->
						NPC_class))
				{
					//smack
					const int dmg = Q_irand(10, 20) * (g_spskill->integer + 1); //NOTE: was 6-12
					G_Damage(traceEnt, NPC, NPC, vec3_origin, trace.endpos, dmg, DAMAGE_NO_KNOCKBACK,
						MOD_SABER); //MOD_MELEE );
					if (traceEnt->client)
					{
						if (!Q_irand(0, 2))
						{
							G_AddVoiceEvent(NPC, Q_irand(EV_CONFUSE1, EV_CONFUSE2), 10000);
						}
						else
						{
							G_AddVoiceEvent(NPC, EV_JDETECTED3, 10000);
						}
						G_Throw(traceEnt, dir, Q_flrand(50, 80));
						if (traceEnt->health > 0 && !Q_irand(0, 2)) //FIXME: base on skill!
						{
							//do pain on enemy
							G_Knockdown(traceEnt, NPC, dir, 300, qtrue);
						}
					}
					hit = qtrue;
					last_hit = trace.entityNum;
				}
			}
		}
	}
}

static void Tavion_ScepterSlam()
{
	if (!NPC->ghoul2.size()
		|| NPC->weaponModel[1] <= 0)
	{
		return;
	}

	const int boltIndex = gi.G2API_AddBolt(&NPC->ghoul2[NPC->weaponModel[1]], "*weapon");
	if (boltIndex != -1)
	{
		mdxaBone_t bolt_matrix = { 0 };
		vec3_t handle = { 0 }, bottom = { 0 };
		const vec3_t angles = { 0, NPC->currentAngles[YAW], 0 };
		trace_t trace = { qfalse };
		gentity_t* radius_ents[128] = { NULL };
		constexpr float radius = 300.0f;
		constexpr float half_rad = radius / 2;
		int i = 0;
		vec3_t mins{};
		vec3_t maxs{};
		vec3_t ent_dir = { 0 };

		gi.G2API_GetBoltMatrix(NPC->ghoul2, NPC->weaponModel[1],
			boltIndex,
			&bolt_matrix, angles, NPC->currentOrigin, cg.time ? cg.time : level.time,
			nullptr, NPC->s.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(bolt_matrix, ORIGIN, handle);
		VectorCopy(handle, bottom);
		bottom[2] -= 128.0f;

		gi.trace(&trace, handle, vec3_origin, vec3_origin, bottom, NPC->s.number, MASK_SHOT, G2_RETURNONHIT, 10);
		G_PlayEffect(G_EffectIndex("scepter/slam.efx"), trace.endpos, trace.plane.normal);

		//Setup the bbox to search in
		for (i = 0; i < 3; i++)
		{
			mins[i] = trace.endpos[i] - radius;
			maxs[i] = trace.endpos[i] + radius;
		}

		//Get the number of entities in a given space
		const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, 128);

		for (i = 0; i < num_ents; i++)
		{
			if (!radius_ents[i])
				continue;
			if (!radius_ents[i]->inuse)
			{
				continue;
			}

			if (radius_ents[i]->flags & FL_NO_KNOCKBACK)
			{
				//don't throw them back
				continue;
			}

			if (radius_ents[i] == NPC)
			{
				//Skip myself
				continue;
			}

			if (radius_ents[i]->client == nullptr)
			{
				//must be a client
				if (G_EntIsBreakable(radius_ents[i]->s.number, NPC))
				{
					//damage breakables within range, but not as much
					G_Damage(radius_ents[i], NPC, NPC, vec3_origin, radius_ents[i]->currentOrigin, 100, 0,
						MOD_EXPLOSIVE_SPLASH);
				}
				continue;
			}

			if (radius_ents[i]->client->ps.eFlags & EF_HELD_BY_RANCOR
				|| radius_ents[i]->client->ps.eFlags & EF_HELD_BY_WAMPA)
			{
				//can't be one being held
				continue;
			}

			VectorSubtract(radius_ents[i]->currentOrigin, trace.endpos, ent_dir);
			const float dist = VectorNormalize(ent_dir);
			if (dist <= radius)
			{
				if (dist < half_rad)
				{
					//close enough to do damage, too
					G_Damage(radius_ents[i], NPC, NPC, vec3_origin, radius_ents[i]->currentOrigin, Q_irand(20, 30),
						DAMAGE_NO_KNOCKBACK, MOD_EXPLOSIVE_SPLASH);
				}
				if (radius_ents[i]->client
					&& radius_ents[i]->client->NPC_class != CLASS_RANCOR
					&& radius_ents[i]->client->NPC_class != CLASS_ATST)
				{
					float throw_str = 0.0f;
					if (g_spskill->integer > 1)
					{
						throw_str = 10.0f + (radius - dist) / 2.0f;
						if (throw_str > 150.0f)
						{
							throw_str = 150.0f;
						}
					}
					else
					{
						throw_str = 10.0f + (radius - dist) / 4.0f;
						if (throw_str > 85.0f)
						{
							throw_str = 85.0f;
						}
					}
					ent_dir[2] += 0.1f;
					VectorNormalize(ent_dir);
					G_Throw(radius_ents[i], ent_dir, throw_str);
					if (radius_ents[i]->health > 0)
					{
						if (dist < half_rad
							|| radius_ents[i]->client->ps.groundEntityNum != ENTITYNUM_NONE)
						{
							//within range of my fist or within ground-shaking range and not in the air
							G_Knockdown(radius_ents[i], NPC, vec3_origin, 500, qtrue);
						}
					}
				}
			}
		}
	}
}

static void Tavion_StartScepterBeam()
{
	G_PlayEffect(G_EffectIndex("scepter/beam_warmup.efx"), NPC->weaponModel[1], NPC->genericBolt1, NPC->s.number, NPC->currentOrigin, 0, qtrue);
	G_SoundOnEnt(NPC, CHAN_ITEM, "sound/weapons/scepter/beam_warmup.wav");
	NPC->client->ps.legsAnimTimer = NPC->client->ps.torsoAnimTimer = 0;
	NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_SCEPTER_START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	NPC->client->ps.torsoAnimTimer += 200;
	NPC->painDebounceTime = level.time + NPC->client->ps.torsoAnimTimer;
	NPC->client->ps.pm_time = NPC->client->ps.torsoAnimTimer;
	NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	VectorClear(NPC->client->ps.velocity);
	VectorClear(NPC->client->ps.moveDir);
}

static void Tavion_StartScepterSlam()
{
	G_PlayEffect(G_EffectIndex("scepter/slam_warmup.efx"), NPC->weaponModel[1], NPC->genericBolt1, NPC->s.number, NPC->currentOrigin, 0, qtrue);
	G_SoundOnEnt(NPC, CHAN_ITEM, "sound/weapons/scepter/slam_warmup.wav");
	NPC->client->ps.legsAnimTimer = NPC->client->ps.torsoAnimTimer = 0;
	NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_TAVION_SCEPTERGROUND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	NPC->painDebounceTime = level.time + NPC->client->ps.torsoAnimTimer;
	NPC->client->ps.pm_time = NPC->client->ps.torsoAnimTimer;
	NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	VectorClear(NPC->client->ps.velocity);
	VectorClear(NPC->client->ps.moveDir);
	NPC->count = 0;
}

static void Tavion_SithSwordRecharge()
{
	if (NPC->client->ps.torsoAnim != BOTH_TAVION_SWORDPOWER
		&& NPC->count
		&& TIMER_Done(NPC, "rechargeDebounce")
		&& NPC->weaponModel[0] != -1)
	{
		NPC->s.loopSound = G_SoundIndex("sound/weapons/scepter/recharge.wav");
		const int boltIndex = gi.G2API_AddBolt(&NPC->ghoul2[NPC->weaponModel[0]], "*weapon");
		NPC->client->ps.legsAnimTimer = NPC->client->ps.torsoAnimTimer = 0;
		NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_TAVION_SWORDPOWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_PlayEffect(G_EffectIndex("scepter/recharge.efx"), NPC->weaponModel[0], boltIndex, NPC->s.number,
			NPC->currentOrigin, NPC->client->ps.torsoAnimTimer, qtrue);
		NPC->painDebounceTime = level.time + NPC->client->ps.torsoAnimTimer;
		NPC->client->ps.pm_time = NPC->client->ps.torsoAnimTimer;
		NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
		VectorClear(NPC->client->ps.velocity);
		VectorClear(NPC->client->ps.moveDir);
		NPC->client->ps.powerups[PW_INVINCIBLE] = level.time + NPC->client->ps.torsoAnimTimer + 10000;
		G_PlayEffect(G_EffectIndex("scepter/invincibility.efx"), NPC->playerModel, 0, NPC->s.number, NPC->currentOrigin,
			NPC->client->ps.torsoAnimTimer + 10000, qfalse);
		TIMER_Set(NPC, "rechargeDebounce", NPC->client->ps.torsoAnimTimer + 10000 + Q_irand(10000, 20000));
		NPC->count--;
		//now you have a chance of killing her
		NPC->flags &= ~FL_UNDYING;
	}
}

//======================================================================================
//END TAVION BOSS
//======================================================================================

void player_Decloak(gentity_t* self)
{
	if (self && self->client)
	{
		self->flags &= ~FL_NOTARGET;
		if (self->client->ps.powerups[PW_CLOAKED])
		{
			//Uncloak
			self->client->ps.powerups[PW_CLOAKED] = 0;
			self->client->ps.powerups[PW_UNCLOAKING] = level.time + 2000;
			G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/shadowtrooper/decloak.wav");
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_DRAIN_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
}

static qboolean self_is_gunner(const gentity_t* self)
{
	switch (self->client->ps.weapon)
	{
	case WP_BLASTER_PISTOL:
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
	case WP_STUN_BATON:
	case WP_BRYAR_PISTOL:
	case WP_TUSKEN_RIFLE:
	case WP_SBD_PISTOL:
	case WP_WRIST_BLASTER:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void player_Cloak(gentity_t* self)
{
	if (self && self->client)
	{
		if (self->client->ps.weapon == WP_SABER && !self->client->ps.SaberActive() && !self->client->ps.saberInFlight
			|| self->client->ps.weapon == WP_NONE
			|| self->client->ps.weapon == WP_MELEE
			|| self_is_gunner(self))
		{
			self->flags |= FL_NOTARGET;
		}
		else if (self->client->ps.weapon == WP_SABER && (self->client->ps.SaberActive() || self->client->ps.
			saberInFlight))
		{
			self->flags &= ~FL_NOTARGET;
		}

		if (!self->client->ps.powerups[PW_CLOAKED])
		{
			//cloak
			self->client->ps.powerups[PW_CLOAKED] = Q3_INFINITE;
			self->client->ps.powerups[PW_UNCLOAKING] = level.time + 2000;
			self->client->ps.cloakFuel -= 15;
			G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/shadowtrooper/cloak.wav");
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_PROTECT_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
}

void Jedi_Cloak(gentity_t* self)
{
	if (self && self->client)
	{
		if (!self->client->ps.powerups[PW_CLOAKED])
		{
			//cloak
			self->client->ps.powerups[PW_CLOAKED] = Q3_INFINITE;
			self->client->ps.powerups[PW_UNCLOAKING] = level.time + 2000;
			G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/shadowtrooper/cloak.wav");

			if (self->s.clientNum >= MAX_CLIENTS && !self->client->ps.SaberActive())
			{
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_PROTECT_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
}

void Jedi_Decloak(gentity_t* self)
{
	if (self && self->client)
	{
		if (self->client->ps.powerups[PW_CLOAKED])
		{
			//Uncloak
			self->client->ps.powerups[PW_CLOAKED] = 0;
			self->client->ps.powerups[PW_UNCLOAKING] = level.time + 2000;
			G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/shadowtrooper/decloak.wav");

			if (self->s.number < MAX_CLIENTS)
			{
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_DRAIN_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
}

static void Jedi_CheckCloak()
{
	if (NPC
		&& NPC->client
		&& NPC->client->NPC_class == CLASS_SHADOWTROOPER
		&& Q_stricmpn("shadowtrooper", NPC->NPC_type, 13) == 0)
	{
		if (NPC->client->ps.SaberActive() ||
			NPC->health <= 0 ||
			NPC->client->ps.saberInFlight ||
			NPC->client->ps.eFlags & EF_FORCE_GRIPPED ||
			NPC->client->ps.eFlags & EF_FORCE_GRABBED ||
			NPC->client->ps.eFlags & EF_FORCE_DRAINED ||
			NPC->painDebounceTime > level.time)
		{
			//can't be cloaked if saber is on, or dead or saber in flight or taking pain or being gripped
			Jedi_Decloak(NPC);
		}
		else if (NPC->health > 0
			&& !NPC->client->ps.saberInFlight
			&& !(NPC->client->ps.eFlags & EF_FORCE_GRIPPED)
			&& !(NPC->client->ps.eFlags & EF_FORCE_DRAINED)
			&& !(NPC->client->ps.eFlags & EF_FORCE_GRABBED)
			&& NPC->painDebounceTime < level.time)
		{
			//still alive, have saber in hand, not taking pain and not being gripped
			if (!PM_SaberInAttack(NPC->client->ps.saberMove))
			{
				Jedi_Cloak(NPC);
			}
		}
	}
}

void Self_CheckCloak(gentity_t* self)
{
	if (self && self->client)
	{
		if (self->health <= 0 ||
			self->client->ps.saberInFlight ||
			self->client->ps.eFlags & EF_FORCE_GRIPPED ||
			self->client->ps.eFlags & EF_FORCE_DRAINED ||
			self->client->ps.eFlags & EF_FORCE_GRABBED ||
			self->painDebounceTime > level.time)
		{
			//can't be cloaked if saber is on, or dead or saber in flight or taking pain or being gripped
			player_Decloak(self);
		}
		else if (self->health > 0
			&& !self->client->ps.saberInFlight
			&& !(self->client->ps.eFlags & EF_FORCE_GRIPPED)
			&& !(self->client->ps.eFlags & EF_FORCE_DRAINED)
			&& !(self->client->ps.eFlags & EF_FORCE_GRABBED)
			&& self->painDebounceTime < level.time)
		{
			//still alive, have saber in hand, not taking pain and not being gripped
			player_Cloak(self);
		}
	}
}

/*
==========================================================================================
AGGRESSION
==========================================================================================
*/
static void Jedi_Aggression(const gentity_t* self, const int change)
{
	int upper_threshold = 0, lower_threshold = 0;

	self->NPC->stats.aggression += change;

	if (self->client->playerTeam == TEAM_PLAYER)
	{
		//good guys are less aggressive
		upper_threshold = 10;
		lower_threshold = 5;
	}
	else
	{
		//bad guys are more aggressive
		if (npc_is_sith_lord(self))
		{
			upper_threshold = 20;
			lower_threshold = 10;
		}
		else
		{
			upper_threshold = 15;
			lower_threshold = 5;
		}
	}

	if (self->NPC->stats.aggression > upper_threshold)
	{
		self->NPC->stats.aggression = upper_threshold;
	}
	else if (self->NPC->stats.aggression < lower_threshold)
	{
		self->NPC->stats.aggression = lower_threshold;
	}
}

static void Jedi_AggressionErosion(const int amt)
{
	if (TIMER_Done(NPC, "roamTime"))
	{
		//the longer we're not alerted and have no enemy, the more our aggression goes down
		TIMER_Set(NPC, "roamTime", Q_irand(2000, 5000));
		Jedi_Aggression(NPC, amt);
	}

	if (TIMER_Done(NPC, "DeactivateTime") && NPCInfo->stats.aggression < 10 && NPC->client->ps.SaberActive())
	{
		if (!NPC_IsAlive(NPC, NPC->enemy))
		{//only if our enemy is dead, otherwise we might need it again soon,turn off the saber
			WP_DeactivateLightSaber(NPC);
			NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			G_AddVoiceEvent(NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 3000);
		}
	}

	if (NPCInfo->stats.aggression < 4
		|| NPCInfo->stats.aggression < 6 && NPC->client->NPC_class == CLASS_DESANN
		|| NPCInfo->stats.aggression < 6 && NPC->client->NPC_class == CLASS_VADER)
	{
		//turn off the saber
		WP_DeactivateSaber(NPC);
		NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_AddVoiceEvent(NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 3000);
	}
}

void NPC_Jedi_RateNewEnemy(const gentity_t* self, const gentity_t* enemy)
{
	float health_aggression = 0.0f;
	float weapon_aggression = 0.0f;

	switch (enemy->s.weapon)
	{
	case WP_SABER:
		health_aggression = static_cast<float>(self->health) / 200.0f * 6.0f;
		weapon_aggression = 7; //go after him
		break;
	case WP_BLASTER:
		if (DistanceSquared(self->currentOrigin, enemy->currentOrigin) < 65536) //256 squared
		{
			health_aggression = static_cast<float>(self->health) / 200.0f * 8.0f;
			weapon_aggression = 8; //go after him
		}
		else
		{
			health_aggression = 8.0f - static_cast<float>(self->health) / 200.0f * 8.0f;
			weapon_aggression = 2; //hang back for a second
		}
		break;
	default:
		health_aggression = static_cast<float>(self->health) / 200.0f * 8.0f;
		weapon_aggression = 6; //approach
		break;
	}
	//Average these with current aggression
	const int new_aggression = ceil(
		(health_aggression + weapon_aggression + static_cast<float>(self->NPC->stats.aggression)) / 3.0f);
	Jedi_Aggression(self, new_aggression - self->NPC->stats.aggression);

	//don't taunt right away
	TIMER_Set(self, "chatter", Q_irand(4000, 7000));
}

static void Jedi_Rage()
{
	Jedi_Aggression(NPC, 10 - NPCInfo->stats.aggression + Q_irand(-2, 2));
	TIMER_Set(NPC, "roamTime", 0);
	TIMER_Set(NPC, "chatter", 0);
	TIMER_Set(NPC, "walking", 0);
	TIMER_Set(NPC, "taunting", 0);
	TIMER_Set(NPC, "jumpChaseDebounce", 0);
	TIMER_Set(NPC, "movenone", 0);
	TIMER_Set(NPC, "movecenter", 0);
	TIMER_Set(NPC, "noturn", 0);
	TIMER_Set(NPC, "TalkTime", 0);
	TIMER_Set(NPC, "TalkTiming", 0);
	ForceRage(NPC);
}

void Jedi_RageStop(const gentity_t* self)
{
	if (self->NPC)
	{
		//calm down and back off
		TIMER_Set(self, "roamTime", 0);
		Jedi_Aggression(self, Q_irand(-5, 0));
	}
}

/*
==========================================================================================
SPEAKING
==========================================================================================
*/

static qboolean Jedi_BattleTaunt()
{
	if (TIMER_Done(NPC, "chatter")
		&& !Q_irand(0, 3)
		&& NPCInfo->blockedSpeechDebounceTime < level.time
		&& jediSpeechDebounceTime[NPC->client->playerTeam] < level.time)
	{
		int event = -1;
		if (NPC->enemy
			&& NPC->enemy->client
			&& (NPC->enemy->client->NPC_class == CLASS_RANCOR
				|| NPC->enemy->client->NPC_class == CLASS_WAMPA
				|| NPC->enemy->client->NPC_class == CLASS_SAND_CREATURE))
		{
			//never taunt these mindless creatures
			//NOTE: howlers?  tusken?  etc?  Only reborn?
		}
		else
		{
			if (NPC->client->playerTeam == TEAM_PLAYER
				&& NPC->enemy && NPC->enemy->client && NPC->enemy->client->NPC_class == CLASS_JEDI)
			{
				//a jedi fighting a jedi - training
				if (NPC->client->NPC_class == CLASS_JEDI && NPCInfo->rank == RANK_COMMANDER)
				{
					//only trainer taunts
					event = EV_TAUNT1;
				}
			}
			else
			{
				//reborn or a jedi fighting an enemy
				event = Q_irand(EV_TAUNT1, EV_TAUNT3);
			}
			if (event != -1)
			{
				G_AddVoiceEvent(NPC, event, 3000);
				jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime = level.time + 6000;
				if (NPCInfo->aiFlags & NPCAI_ROSH)
				{
					TIMER_Set(NPC, "chatter", Q_irand(15000, 20000));
				}
				else
				{
					TIMER_Set(NPC, "chatter", Q_irand(12000, 15000));
				}

				if (NPC->enemy &&
					NPC->enemy->NPC &&
					NPC->enemy->s.weapon == WP_SABER &&
					NPC->enemy->client && (NPC->enemy->client->NPC_class == CLASS_JEDI))
				{
					G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 2000);
				}
				return qtrue;
			}
		}
	}
	return qfalse;
}

/*
==========================================================================================
MOVEMENT
==========================================================================================
*/
static qboolean Jedi_ClearPathToSpot(vec3_t dest, const int impact_ent_num)
{
	trace_t trace = { qfalse };
	vec3_t mins = { 0 }, end = { 0 }, dir = { 0 };
	float drop = 0.0f;

	//Offset the step height
	VectorSet(mins, NPC->mins[0], NPC->mins[1], NPC->mins[2] + STEPSIZE);

	gi.trace(&trace, NPC->currentOrigin, mins, NPC->maxs, dest, NPC->s.number, NPC->clipmask,
		static_cast<EG2_Collision>(0), 0);

	//Do a simple check
	if (trace.allsolid || trace.startsolid)
	{
		//inside solid
		return qfalse;
	}

	if (trace.fraction < 1.0f)
	{
		//hit something
		if (impact_ent_num != ENTITYNUM_NONE && trace.entityNum == impact_ent_num)
		{
			//hit what we're going after
			return qtrue;
		}
		return qfalse;
	}

	//otherwise, clear path in a straight line.
	//Now at intervals of my size, go along the trace and trace down STEPSIZE to make sure there is a solid floor.
	VectorSubtract(dest, NPC->currentOrigin, dir);
	const float dist = VectorNormalize(dir);
	if (dest[2] > NPC->currentOrigin[2])
	{
		//going up, check for steps
		drop = STEPSIZE;
	}
	else
	{
		//going down or level, check for moderate drops
		drop = 64;
	}
	for (float i = NPC->maxs[0] * 2; i < dist; i += NPC->maxs[0] * 2)
	{
		vec3_t start = { 0 };
		VectorMA(NPC->currentOrigin, i, dir, start);
		VectorCopy(start, end);
		end[2] -= drop;
		gi.trace(&trace, start, mins, NPC->maxs, end, NPC->s.number, NPC->clipmask, static_cast<EG2_Collision>(0),
			0); //NPC->mins?
		if (trace.fraction < 1.0f || trace.allsolid || trace.startsolid)
		{
			//good to go
			continue;
		}
		//no floor here! (or a long drop?)
		return qfalse;
	}
	//we made it!
	return qtrue;
}

qboolean NPC_MoveDirClear(const int forwardmove, const int rightmove, const qboolean reset)
{
	vec3_t forward = { 0 }, right = { 0 }, test_pos = { 0 }, angles{}, mins = { 0 };
	trace_t trace = { qfalse };
	float bottom_max = -STEPSIZE * 4 - 1;

	if (!forwardmove && !rightmove)
	{
		//not even moving
		return qtrue;
	}

	if (ucmd.upmove > 0 || NPC->client->ps.forceJumpCharge)
	{
		//Going to jump
		return qtrue;
	}

	if (NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//in the air
		return qtrue;
	}

	VectorCopy(NPC->mins, mins);
	mins[2] += STEPSIZE;
	angles[PITCH] = angles[ROLL] = 0;
	angles[YAW] = NPC->client->ps.viewangles[YAW]; //Add ucmd.angles[YAW]?
	AngleVectors(angles, forward, right, nullptr);
	const float fwd_dist = static_cast<float>(forwardmove) / 2.0f;
	const float rt_dist = static_cast<float>(rightmove) / 2.0f;
	VectorMA(NPC->currentOrigin, fwd_dist, forward, test_pos);
	VectorMA(test_pos, rt_dist, right, test_pos);
	gi.trace(&trace, NPC->currentOrigin, mins, NPC->maxs, test_pos, NPC->s.number, NPC->clipmask | CONTENTS_BOTCLIP,
		static_cast<EG2_Collision>(0), 0);
	if (trace.allsolid || trace.startsolid)
	{
		if (reset)
		{
			trace.fraction = 1.0f;
		}
		VectorCopy(test_pos, trace.endpos);
	}
	if (trace.fraction < 0.6)
	{
		//Going to bump into something very close, don't move, just turn
		if (NPC->enemy && trace.entityNum == NPC->enemy->s.number || NPCInfo->goalEntity && trace.entityNum ==
			NPCInfo->goalEntity->s.number)
		{
			//okay to bump into enemy or goal
			return qtrue;
		}
		if (reset)
		{
			//actually want to screw with the ucmd
			ucmd.forwardmove = 0;
			ucmd.rightmove = 0;
			VectorClear(NPC->client->ps.moveDir);
		}
		return qfalse;
	}

	if (NPCInfo->goalEntity)
	{
		qboolean enemy_in_air = qfalse;

		if (NPC->NPC->goalEntity->client)
		{
			if (NPC->NPC->goalEntity->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				enemy_in_air = qtrue;
			}
		}

		if (NPCInfo->goalEntity->currentOrigin[2] < NPC->currentOrigin[2])
		{
			//goal is below me, okay to step off at least that far plus stepheight
			if (!enemy_in_air)
			{
				bottom_max += NPCInfo->goalEntity->currentOrigin[2] - NPC->currentOrigin[2];
			}
		}
	}
	VectorCopy(trace.endpos, test_pos);
	test_pos[2] += bottom_max;

	gi.trace(&trace, trace.endpos, mins, NPC->maxs, test_pos, NPC->s.number, NPC->clipmask, static_cast<EG2_Collision>(0), 0);

	if (trace.allsolid || trace.startsolid)
	{
		//Not going off a cliff
		//gi.Printf( "%d walk off cliff okay (droptrace in solid)\n", level.time );
		return qtrue;
	}

	if (trace.fraction < 1.0)
	{
		//Not going off a cliff
		return qtrue;
	}

	//going to fall at least bottom_max, don't move, just turn... is this bad, though?  What if we want them to drop off?
	if (reset)
	{
		//actually want to screw with the ucmd
		ucmd.forwardmove *= -1.0; //= 0;
		ucmd.rightmove *= -1.0; //= 0;
		VectorScale(NPC->client->ps.moveDir, -1, NPC->client->ps.moveDir);
	}
	return qfalse;
}

/*
-------------------------
Jedi_HoldPosition
-------------------------
*/

static void Jedi_HoldPosition()
{
	NPCInfo->goalEntity = nullptr;
}

/*
-------------------------
Jedi_Move
-------------------------
*/

static qboolean Jedi_Move(gentity_t* goal, const qboolean retreat)
{
	navInfo_t info;

	// bug fix 2026-11-10: the goal was set AFTER NPC_MoveToGoal (base JKA sets it first). One failed step (or bumping
	// the enemy) runs jedi_hold_position, which clears the goal, and from then on every advance steered to no goal,
	// failed and cleared it again: two NPCs further apart than the close-range walk-in just stood there taunting.
	NPCInfo->combatMove = qtrue;
	NPCInfo->goalEntity = goal;

	const qboolean moved = NPC_MoveToGoal(qtrue);

	if (retreat)
	{
		ucmd.forwardmove *= -1;
		ucmd.rightmove *= -1;
		VectorScale(NPC->client->ps.moveDir, -1, NPC->client->ps.moveDir);
	}

	//Get the move info
	NAV_GetLastMove(info);

	//If we hit our target, then stop and fire!
	if (info.flags & NIF_COLLISION && info.blocker == NPC->enemy)
	{
		Jedi_HoldPosition();
	}

	//If our move failed, then reset
	if (moved == qfalse)
	{
		Jedi_HoldPosition();
	}
	return moved;
}

static qboolean Jedi_Hunt()
{
	if (NPCInfo->stats.aggression > 1)
	{
		//approach enemy
		NPCInfo->combatMove = qtrue;
		if (!(NPCInfo->scriptFlags & SCF_CHASE_ENEMIES))
		{
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
		if (NPCInfo->goalEntity == nullptr)
		{
			//hunt
			NPCInfo->goalEntity = NPC->enemy;
		}
		else
		{
			//hunt
			NPCInfo->goalEntity = NPC->enemy;
			NPCInfo->goalRadius = 40.0f;
		}

		if (NPC_MoveToGoal(qfalse))
		{
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
	}
	return qfalse;
}

// ---------------------------------------------------------
// RETREAT MODE STARTS HERE
// ---------------------------------------------------------
static void Jedi_StartBackOff()
{
	TIMER_Set(NPC, "roamTime", -level.time);
	TIMER_Set(NPC, "strafeLeft", -level.time);
	TIMER_Set(NPC, "strafeRight", -level.time);
	TIMER_Set(NPC, "walking", -level.time);
	TIMER_Set(NPC, "moveforward", -level.time);
	TIMER_Set(NPC, "movenone", -level.time);
	TIMER_Set(NPC, "moveright", -level.time);
	TIMER_Set(NPC, "moveleft", -level.time);
	TIMER_Set(NPC, "movecenter", -level.time);
	TIMER_Set(NPC, "moveback", 1000);
	ucmd.forwardmove = -127;
	ucmd.rightmove = 0;
	ucmd.upmove = 0;
	if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
	{
		Com_Printf("%s backing off from spin attack!\n", NPC->NPC_type);
	}
	TIMER_Set(NPC, "specialEvasion", 1000);
	TIMER_Set(NPC, "noRetreat", -level.time);

	if (PM_PainAnim(NPC->client->ps.legsAnim))
	{
		NPC->client->ps.legsAnimTimer = 0;
	}
	VectorClear(NPC->client->ps.moveDir);
}

// Dash budget (2026-11-10). Bug fix: the dash-out cooldown (DashOutTime) only started at the 2nd dash, so until then the
// timer was always done and the count went back to 0 before every dash: an NPC dashed out as often as its force power
// let it, often on two frames in a row. Now 2 dashes, then the 5 - 10 s cooldown. With g_saberAITactics on, a dash-in
// uses the same budget and two dashes are at least 1.5 - 2.5 s apart, so an NPC can't dash in and straight back out.
extern cvar_t* g_saberAITactics;
static qboolean Jedi_DashTactics()
{
	return g_saberAITactics && g_saberAITactics->integer ? qtrue : qfalse;
}

static qboolean Jedi_DashOutAllowed(gentity_t* self)
{
	if (self->Dash_NPC_Count >= 2 && TIMER_Done(self, "DashOutTime"))
	{
		self->Dash_NPC_Count = 0; // the cooldown is over: 2 more dashes
	}
	if (self->Dash_NPC_Count >= 2)
	{
		return qfalse;
	}
	return !Jedi_DashTactics() || TIMER_Done(self, "dashGap") ? qtrue : qfalse;
}

static void Jedi_DashOutUsed(gentity_t* self)
{
	self->Dash_NPC_Count++;
	if (self->Dash_NPC_Count >= 2)
	{
		TIMER_Set(self, "DashOutTime", Q_irand(5000, 10000)); // the 2nd dash: the cooldown starts
	}
	if (Jedi_DashTactics())
	{
		TIMER_Set(self, "dashGap", Q_irand(1500, 2500));
	}
}

static qboolean Jedi_DashInAllowed(gentity_t* self)
{
	return !Jedi_DashTactics() || Jedi_DashOutAllowed(self) ? qtrue : qfalse;
}

static void Jedi_DashInUsed(gentity_t* self)
{
	if (Jedi_DashTactics())
	{
		Jedi_DashOutUsed(self);
	}
}

extern void ForceDashAnimDash(gentity_t* self);
static void JediDirectionalDashDodge(gentity_t* NPC, gentity_t* enemy)
{
	// -------------------------------------------------
	// DETERMINE DODGE DIRECTION BASED ON ATTACK ANGLE
	// -------------------------------------------------
	vec3_t toEnemy = { 0 };
	VectorSubtract(enemy->currentOrigin, NPC->currentOrigin, toEnemy);
	VectorNormalize(toEnemy);

	vec3_t fwd = { 0 }, right = { 0 };
	AngleVectors(NPC->client->ps.viewangles, fwd, right, NULL);

	float rightdot = DotProduct(toEnemy, right);

	if (rightdot > 0.3f)      // left dodge
		ucmd.rightmove = -64;
	else if (rightdot < -0.3f) // right dodge
		ucmd.rightmove = 64;
	else                // backward dodge
		ucmd.forwardmove = -64;   // enemy in front ? backward dodge ONLY

	// -------------------------------------------------
	// VELOCITY BURST
	// -------------------------------------------------

	if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		NPC->client->ps.velocity[0] = NPC->client->ps.velocity[0] * 2.0f;
		NPC->client->ps.velocity[1] = NPC->client->ps.velocity[1] * 2.0f;

		// Kill any forward velocity (never dash into enemy)
		float forwardVel = DotProduct(NPC->client->ps.velocity, fwd);
		if (forwardVel > 0.0f)
		{
			vec3_t forwardPush = { 0 };
			VectorScale(fwd, forwardVel, forwardPush);
			VectorSubtract(NPC->client->ps.velocity, forwardPush, NPC->client->ps.velocity);
		}
		// -------------------------------------------------
		// DASH ANIMATION + SOUND
		// -------------------------------------------------

		NPC->client->usercmd.rightmove = ucmd.rightmove;
		NPC->client->usercmd.forwardmove = ucmd.forwardmove;

		// play dash anim (reads usercmd, like the player's dash)
		ForceDashAnimDash(NPC);
		G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/dash.mp3");

		// ensure saber state is restored to "ready"
		// set both current and next to avoid races with other logic
		NPC->client->ps.saberMove = NPC->client->ps.saberMoveNext = LS_READY;
	}
}
// ---------------------------------------------------------
// RETREAT MODE ENDS HERE
// ---------------------------------------------------------

static void JediDirectionalDashAttack(gentity_t* NPC, gentity_t* enemy)
{
	// Safety
	if (NPC == nullptr || enemy == nullptr || NPC->client == nullptr)
	{
		return;
	}
	if (PM_InKnockDown(&NPC->client->ps))
	{
		return;
	}
	if (PM_InRoll(&NPC->client->ps))
	{
		return;
	}
	if (PM_InGetUp(&NPC->client->ps))
	{
		return;
	}

	// -------------------------------------------------
	// DETERMINE ATTACK DIRECTION (TOWARD ENEMY)
	// -------------------------------------------------
	vec3_t toEnemy = { 0 };
	VectorSubtract(enemy->currentOrigin, NPC->currentOrigin, toEnemy);
	VectorNormalize(toEnemy);

	vec3_t fwd = { 0 }, right = { 0 };
	AngleVectors(NPC->client->ps.viewangles, fwd, right, nullptr);

	// Forward dash only (attack intent)
	ucmd.forwardmove = 127;   // max forward input
	ucmd.rightmove = 0;

	// -------------------------------------------------
	// VELOCITY BURST TOWARD ENEMY
	// -------------------------------------------------
	if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		// Strong forward push
		vec3_t dashVel = { 0 };
		VectorScale(toEnemy, 600.0f, dashVel);   // adjust strength as needed

		NPC->client->ps.velocity[0] = dashVel[0];
		NPC->client->ps.velocity[1] = dashVel[1];
		// keep Z velocity unchanged

		// -------------------------------------------------
		// DASH ANIMATION + SOUND
		// -------------------------------------------------
		NPC->client->usercmd.forwardmove = ucmd.forwardmove;
		NPC->client->usercmd.rightmove = ucmd.rightmove;

		ForceDashAnimDash(NPC);
		G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/dash.mp3");

		// Saber ready for attack
		NPC->client->ps.saberMove = LS_READY;
		NPC->client->ps.saberMoveNext = LS_READY;
	}
}

static qboolean Jedi_Track(void)
{
	//if we're at all interested in fighting, go after him
	if (NPCInfo->stats.aggression > 1)
	{//approach enemy
		NPCInfo->combatMove = qtrue;
		NPC_SetMoveGoal(NPC, NPCInfo->enemyLastSeenLocation, 16, qtrue);
		if (NPC_MoveToGoal(qfalse))
		{
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean Jedi_Retreat()
{
	if (!TIMER_Done(NPC, "noRetreat"))
	{
		//don't actually move
		return qfalse;
	}
	return Jedi_Move(NPC->enemy, qtrue);
}

static qboolean Jedi_Advance()
{
	if (NPCInfo->aiFlags & NPCAI_HEAL_ROSH)
	{
		return qfalse;
	}
	if (!NPC->client->ps.saberInFlight)
	{
		NPC->client->ps.SaberActivate();
	}
	return Jedi_Move(NPC->enemy, qfalse);
}

extern qboolean WP_SaberBlasterAIKeep(const gentity_t* ent); // wp_saber.cpp, item 371

static void Jedi_AdjustSaberAnimLevel(const gentity_t* self, const int new_level)
{
	if (!self || !self->client)
	{
		return;
	}

	if (WP_SaberBlasterAIKeep(self))
	{//a Kyle NPC stays in SS_BLASTER (g_saberAIBlaster, item 371): pistol out of saber reach, saber close up
		return;
	}

	if (self->NPC && (self->client->ps.saberAnimLevel == SS_DUAL || self->client->ps.saberAnimLevel == SS_STAFF))
	{
		return;
	}

	if (PM_SaberInAttack(self->client->ps.saberMove)
		|| PM_SaberInStart(self->client->ps.saberMove)
		|| PM_SaberInTransition(self->client->ps.saberMove)
		|| BG_InKnockDown(self->client->ps.legsAnim)
		|| BG_InKnockDown(self->client->ps.torsoAnim)
		|| PM_InRoll(&self->client->ps)
		|| PM_SuperBreakLoseAnim(self->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(self->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
		|| PM_InSpecialJump(self->client->ps.torsoAnim)
		|| PM_SaberInBounce(self->client->ps.saberMove)
		|| PM_SaberInKnockaway(self->client->ps.saberMove)
		|| PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		return;
	}

	// 2026-11-10 (audit): "if (self->client->playerTeam == TEAM_ENEMY)" had the same code in both branches; kept one
	if (!Q_stricmp("cultist_saber_all", self->NPC_type)
		|| !Q_stricmp("cultist_saber_all_throw", self->NPC_type)
		|| !Q_stricmp("md_maul_tcw", self->NPC_type)
		|| !Q_stricmp("md_maul_cyber_tcw", self->NPC_type))
	{
		//use any, regardless of rank, etc.
	}
	else if (!Q_stricmp("cultist_saber", self->NPC_type)
		|| !Q_stricmp("cultist_saber_throw", self->NPC_type))
	{
		//fast only
		self->client->ps.saberAnimLevel = SS_FAST;
	}
	else if (!Q_stricmp("cultist_saber_med", self->NPC_type)
		|| !Q_stricmp("cultist_saber_med_throw", self->NPC_type))
	{
		//med only
		self->client->ps.saberAnimLevel = SS_MEDIUM;
	}
	else if (!Q_stricmp("cultist_saber_strong", self->NPC_type)
		|| !Q_stricmp("cultist_saber_strong_throw", self->NPC_type))
	{
		//strong only
		self->client->ps.saberAnimLevel = SS_STRONG;
	}
	else if (npc_is_dual_style(self))
	{
		//dual only (and stay: the random style picked below used to replace it)
		self->client->ps.saberAnimLevel = SS_DUAL;
		return;
	}
	else if (npc_is_staff_style(self))
	{
		//staff only (and stay: the random style picked below used to replace it)
		self->client->ps.saberAnimLevel = SS_STAFF;
		return;
	}
	else
	{
		//use any, regardless of rank, etc.
	}
	if (new_level < SS_FAST)
	{
		Jedi_AdjustSaberAnimLevel(NPC, Q_irand(SS_FAST, SS_STAFF));
	}
	else if (new_level > SS_BLASTER) // SS_BLASTER (2026-10-14)
	{
		Jedi_AdjustSaberAnimLevel(NPC, Q_irand(SS_FAST, SS_STAFF));
	}
	//use the different attacks, how often they switch and under what circumstances
	if (!(self->client->ps.saberStylesKnown & 1 << new_level))
	{
		//don't know that style, sorry
		return;
	}
	//go ahead and set it
	self->client->ps.saberAnimLevel = new_level;

	if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
	{
		switch (self->client->ps.saberAnimLevel)
		{
		case SS_FAST:
			gi.Printf(S_COLOR_GREEN"%s Saber Attack Set: fast\n", self->NPC_type);
			break;
		case SS_MEDIUM:
			gi.Printf(S_COLOR_YELLOW"%s Saber Attack Set: medium\n", self->NPC_type);
			break;
		case SS_STRONG:
			gi.Printf(S_COLOR_RED"%s Saber Attack Set: strong\n", self->NPC_type);
			break;
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
			gi.Printf(S_COLOR_RED"%s Saber Attack Set: desann\n", self->NPC_type);
			break;
		case SS_TAVION:
			gi.Printf(S_COLOR_MAGENTA"%s Saber Attack Set: tavion\n", self->NPC_type);
			break;
		case SS_DUAL:
			gi.Printf(S_COLOR_CYAN"%s Saber Attack Set: dual\n", self->NPC_type);
			break;
		case SS_STAFF:
			gi.Printf(S_COLOR_ORANGE"%s Saber Attack Set: staff\n", self->NPC_type);
			break;
		default:;
		}
	}
}

static void Jedi_CheckDecreasesaber_anim_level()
{
	if (NPC->client->ps.saberAnimLevel == SS_DUAL || NPC->client->ps.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (!NPC->client->ps.weaponTime && !(ucmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS)))
	{
		//not attacking
		if (TIMER_Done(NPC, "saberLevelDebounce") && !Q_irand(0, 10))
		{
			if ((NPC->client->ps.saberAnimLevel == SS_STRONG
				|| NPC->client->ps.saberAnimLevel == SS_MEDIUM
				|| (NPC->client->ps.saberAnimLevel == SS_DESANN || NPC->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
				|| NPC->client->ps.saberAnimLevel == SS_FAST
				|| NPC->client->ps.saberAnimLevel == SS_TAVION)
				&& NPC->client->ps.saberAnimLevel != SS_STAFF
				&& NPC->client->ps.saberAnimLevel != SS_DUAL
				&& !npc_is_staff_style(NPC)
				&& !npc_is_dual_style(NPC))
			{
				//my saber is not in a parrying position
				Jedi_AdjustSaberAnimLevel(NPC, Q_irand(SS_FAST, SS_TAVION));
			}
			TIMER_Set(NPC, "saberLevelDebounce", Q_irand(3000, 10000));
		}
	}
	else
	{
		TIMER_Set(NPC, "saberLevelDebounce", Q_irand(1000, 5000));
	}
}

// Saber AI tactics (g_saberAITactics 1, SJE SP, 2026-11-09, DH: "kicks and slaps at appropriate times", "occasional
// taunts and feints, like what I would do", NPCs "kick or slap when far too far away"). With it on, saber NPCs kick or
// slap the player only when it makes sense - he turtles behind his guard (holding block or parrying, not swinging) or
// his block points are low - and only when he is really in reach. NPC vs NPC fights are unchanged.
extern cvar_t* g_saberAITactics;
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern qboolean WP_SaberAIEnemyTurtling(const gentity_t* enemy);
extern qboolean WP_SaberAITauntWanted(const gentity_t* npc);
extern void WP_SaberAITauntClear(const gentity_t* npc);

// real reach (origin to origin, about the same height); the AI's enemy_dist is a straight distance minus the saber
// length, so it can't be used for fists and feet
static qboolean Jedi_MeleeTargetInReach(const gentity_t* self, const gentity_t* enemy, const float reach)
{
	if (!self || !enemy)
	{
		return qfalse;
	}
	if (fabs(enemy->currentOrigin[2] - self->currentOrigin[2]) > 48.0f)
	{
		return qfalse;
	}
	return DistanceSquared(self->currentOrigin, enemy->currentOrigin) <= reach * reach ? qtrue : qfalse;
}

extern int WP_SaberAITurtleTime(const gentity_t* enemy); // wp_saberblocking.cpp, saber read pack (2026-11-22)
extern qboolean WP_SaberAISpamming(const gentity_t* enemy);
extern qboolean WP_SaberAIFinisherOn();
static qboolean Jedi_MeleeGoodMoment(const gentity_t* enemy)
{
	if (!g_saberAITactics->integer || !enemy || !enemy->client)
	{
		return qtrue; // old behaviour
	}
	if (enemy->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(enemy))
	{
		return qtrue; // NPC vs NPC unchanged
	}
	if (enemy->client->ps.blockPoints < BLOCKPOINTS_THIRTY)
	{
		return qtrue; // worn down: punish him
	}
	return WP_SaberAIEnemyTurtling(enemy);
}

static qboolean Jedi_DecideKick()
{
	if (PM_InKnockDown(&NPC->client->ps))
	{
		return qfalse;
	}
	if (PM_InRoll(&NPC->client->ps))
	{
		return qfalse;
	}
	if (PM_InGetUp(&NPC->client->ps))
	{
		return qfalse;
	}
	if (NPC->enemy->s.number < MAX_CLIENTS)
	{
		// the player: never (g_saberAITactics 0). With tactics on, only when he turtles or is low on block points, and
		// only when he is really in reach (the callers check G_CanKickEntity as well)
		if (!g_saberAITactics->integer
			|| !Jedi_MeleeGoodMoment(NPC->enemy)
			|| !Jedi_MeleeTargetInReach(NPC, NPC->enemy, 72.0f))
		{
			return qfalse;
		}
	}
	if (jedi_forbidden_kicker(NPC))
	{
		//never kick
		return qfalse;
	}
	if (Q_irand(0, RANK_CAPTAIN + 5) > NPCInfo->rank && WP_SaberAITurtleTime(NPC->enemy) < 3000) // turtle break: 3 s+ always
	{
		//low chance, based on rank
		return qfalse;
	}
	if (Q_irand(0, 10) > NPCInfo->stats.aggression && WP_SaberAITurtleTime(NPC->enemy) < 3000)
	{
		//the madder the better
		return qfalse;
	}
	if (!TIMER_Done(NPC, "kickDebounce"))
	{
		//just did one
		return qfalse;
	}
	if (NPC->client->ps.weapon == WP_SABER)
	{
		if (NPC->client->ps.saber[0].saberFlags & SFL_NO_KICKS)
		{
			return qfalse;
		}
		if (jedi_forbidden_kicker(NPC))
		{
			return qfalse;
		}
		if (NPC->client->ps.dualSabers && NPC->client->ps.saber[1].saberFlags & SFL_NO_KICKS)
		{
			return qfalse;
		}
		if (NPC->client->ps.saber[0].saberFlags & SFL_NOT_THROWABLE)
		{
			return qfalse;
		}
		if (PM_SaberInMassiveBounce(NPC->client->ps.torsoAnim) ||
			PM_SaberInBounce(NPC->client->ps.saberMove) ||
			PM_SaberInBashedAnim(NPC->client->ps.torsoAnim) ||
			PM_SaberInAttack(NPC->client->ps.saberMove) ||
			PM_SaberInStart(NPC->client->ps.saberMove) ||
			PM_SaberInReturn(NPC->client->ps.saberMove))
		{
			return qfalse;
		}
	}
	//go for it!
	return qtrue;
}

static void Kyle_GrabEnemy()
{
	WP_SabersCheckLock2(NPC, NPC->enemy, static_cast<sabersLockMode_t>(Q_irand(LOCK_KYLE_GRAB1, LOCK_KYLE_GRAB2)));
	TIMER_Set(NPC, "grabEnemyDebounce", NPC->client->ps.torsoAnimTimer + Q_irand(6000, 20000));
}

static void NPC_GrabPlayer()
{
	WP_SabersCheckLock2(NPC, NPC->enemy, static_cast<sabersLockMode_t>(Q_irand(LOCK_KYLE_GRAB1, LOCK_KYLE_GRAB2)));
	TIMER_Set(NPC, "NPC_GrabPlayerDebounce", NPC->client->ps.torsoAnimTimer + Q_irand(20000, 30000));
}

static void Kyle_TryGrab()
{
	NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_KYLE_GRAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	NPC->client->ps.torsoAnimTimer += 200;
	NPC->client->ps.weaponTime = NPC->client->ps.torsoAnimTimer;
	NPC->client->ps.saberMove = NPC->client->ps.saberMoveNext = LS_READY;
	VectorClear(NPC->client->ps.velocity);
	VectorClear(NPC->client->ps.moveDir);
	ucmd.rightmove = ucmd.forwardmove = ucmd.upmove = 0;
	NPC->painDebounceTime = level.time + NPC->client->ps.torsoAnimTimer;
	//WTF?
	NPC->client->ps.SaberDeactivate();
}

static qboolean Kyle_CanDoGrab()
{
	if (NPC->client->NPC_class == CLASS_KYLE)
	{
		if (NPC->client->ps.forcePower > BLOCKPOINTS_FULL
			&& NPC->client->ps.blockPoints > BLOCKPOINTS_FULL
			&& NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_LIGHT)
		{
			//Boss Kyle
			if (NPC->enemy && NPC->enemy->client)
			{
				//have a valid enemy
				if (TIMER_Done(NPC, "NPC_GrabPlayerDebounce"))
				{
					//okay to grab again
					if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
						&& NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
					{
						//me and enemy are on ground
						if (!PM_InOnGroundAnim(&NPC->enemy->client->ps))
						{
							if ((NPC->client->ps.weaponTime <= 200 || NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
								&& !NPC->client->ps.saberInFlight)
							{
								if (fabs(NPC->enemy->currentOrigin[2] - NPC->currentOrigin[2]) <= 8.0f)
								{
									//close to same level of ground
									if (DistanceSquared(NPC->enemy->currentOrigin, NPC->currentOrigin) <= 10000.0f)
									{
										return qtrue;
									}
								}
							}
						}
					}
				}
			}
		}
	}
	else
	{
		if (NPC->client->NPC_class == CLASS_KYLE && NPC->spawnflags & 1)
		{
			//Boss Kyle
			if (NPC->enemy && NPC->enemy->client)
			{
				//have a valid enemy
				if (TIMER_Done(NPC, "grabEnemyDebounce"))
				{
					//okay to grab again
					if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
						&& NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
					{
						//me and enemy are on ground
						if (!PM_InOnGroundAnim(&NPC->enemy->client->ps))
						{
							if ((NPC->client->ps.weaponTime <= 200 || NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
								&& !NPC->client->ps.saberInFlight)
							{
								if (fabs(NPC->enemy->currentOrigin[2] - NPC->currentOrigin[2]) <= 8.0f)
								{
									//close to same level of ground
									if (DistanceSquared(NPC->enemy->currentOrigin, NPC->currentOrigin) <= 10000.0f)
									{
										return qtrue;
									}
								}
							}
						}
					}
				}
			}
		}
	}
	return qfalse;
}
/*
===========================
NPC_HandleSlapMelee

Handles all slap/kick melee logic.
Returns:
	qtrue  = slap logic consumed the frame
	qfalse = continue normal combat logic
===========================
*/
static qboolean NPC_HandleSlapMelee(gentity_t* NPC, gentity_t* enemy, int enemyDist)
{
	playerState_t* ps = &NPC->client->ps;

	if (enemy == NULL)
	{
		return qfalse;
	}

	// 2026-11-09: enemyDist is a straight distance minus the saber length, but it was compared with MELEE_DIST_SQUARED
	// (6400, a squared value), so NPCs started slaps - and landed them, knockdown included - from up to 6400 units
	// away. Use the real distance instead: within 80 units (MELEE_DIST_SQUARED) and about the same height.
	(void)enemyDist;
	const qboolean in_reach = Jedi_MeleeTargetInReach(NPC, enemy, 80.0f);

	qboolean in_melee_range = (qboolean)
		(in_reach &&
			(ps->weaponTime == 0) &&
			(PM_InKnockDown(ps) == qfalse));

	qboolean enemy_in_front = (qboolean)
		InFront(enemy->currentOrigin, NPC->currentOrigin, ps->viewangles, 0.3f);

	qboolean enemy_behind = (qboolean)
		(!enemy_in_front &&
			!InFront(enemy->currentOrigin, NPC->currentOrigin, ps->viewangles, 0.25f));

	int anim = ps->torsoAnim;

	qboolean in_slap_anim = (qboolean)
		(anim == BOTH_A7_SLAP_R ||
			anim == BOTH_A7_SLAP_L ||
			anim == BOTH_A7_KICK_B ||
			anim == BOTH_SWEEP_KICK ||
			anim == BOTH_A7_HILT);

	// ------------------------------------------------------------
	// 1. In a slap/kick this function started: handle the hit every frame (it used to sit behind the 1-in-4 roll of
	//    can_slap, so the hit landed late or not at all). Only when he is really in reach and in front, not already
	//    knocked down, and once per swing (the kick trace in g_active can hit with the same anim)
	// ------------------------------------------------------------
	if (in_slap_anim == qtrue && TIMER_Done(NPC, "slapHitWindow") == qfalse)
	{
		if (TIMER_Done(NPC, "smackTime") == qtrue &&
			NPCInfo->blockedDebounceTime == 0)
		{
			if (in_reach == qtrue && enemy_in_front == qtrue
				&& enemy->client
				&& !PM_InKnockDown(&enemy->client->ps)
				&& TIMER_Done(enemy, "kickedDebounce"))
			{
				vec3_t smack_dir = { 0 };
				VectorSubtract(enemy->currentOrigin, NPC->currentOrigin, smack_dir);
				smack_dir[2] += 20;
				VectorNormalize(smack_dir);

				// Punch sound
				G_Sound(enemy,
					G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));

				// Pain sound
				G_Sound(enemy,
					G_SoundIndex(va("sound/chars/%s/misc/pain0%d",
						enemy->NPC_type, Q_irand(1, 3))));

				G_Damage(enemy, NPC, NPC, smack_dir, NPC->currentOrigin,
					(g_spskill->integer + 1) * Q_irand(2, 5),
					DAMAGE_NO_KNOCKBACK, MOD_MELEE);

				WP_AbsorbKick(enemy, NPC, smack_dir);
				TIMER_Set(enemy, "kickedDebounce", 500);

				NPCInfo->blockedDebounceTime = 1;
			}
		}

		return qtrue;
	}

	// ------------------------------------------------------------
	// 2. can_slap
	// ------------------------------------------------------------
	qboolean can_slap = (qboolean)
		(g_spskill->integer > 1 &&
			!in_camera &&
			npc_can_do_slap() &&
			in_melee_range &&
			!(ucmd.buttons & (BUTTON_ATTACK |
				BUTTON_ALT_ATTACK |
				BUTTON_FORCE_FOCUS |
				BUTTON_USE |
				BUTTON_BLOCK |
				BUTTON_FORCE_LIGHTNING |
				BUTTON_FORCEGRIP |
				BUTTON_FORCEGRASP)) &&
			(PM_InKnockDown(ps) == qfalse) &&
			(Q_irand(0, 3) == 0));

	if (can_slap == qfalse)
	{
		return qfalse;
	}

	if (in_slap_anim == qtrue)
	{
		// a slap/kick anim started elsewhere: let it play
		return qtrue;
	}

	// ------------------------------------------------------------
	// 3. Not in slap anim - decide which melee attack to start
	// ------------------------------------------------------------
	if (in_melee_range == qfalse)
	{
		return qfalse;
	}

	// FRONT SLAP (g_saberAITactics: only when he turtles or is worn down)
	if (enemy_in_front == qtrue)
	{
		if (TIMER_Done(NPC, "attackDelay") == qtrue && Jedi_MeleeGoodMoment(enemy))
		{
			int swing_anim =
				(NPC->health > BLOCKPOINTS_HALF)
				? Q_irand(BOTH_A7_SLAP_L, BOTH_A7_SLAP_R)
				: BOTH_A7_HILT;

			G_Sound(enemy, G_SoundIndex(va("sound/weapons/melee/swing%d", Q_irand(1, 4))));
			G_AddVoiceEvent(NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 12000);

			NPC_SetAnim(NPC, SETANIM_BOTH, swing_anim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (ps->blockPoints > BLOCKPOINTS_THIRTY)
			{
				TIMER_Set(NPC, "attackDelay",
					ps->torsoAnimTimer + Q_irand(20000, 30000));
			}
			else
			{
				TIMER_Set(NPC, "attackDelay",
					ps->torsoAnimTimer + Q_irand(5000, 10000));
			}

			TIMER_Set(NPC, "smackTime", 300);
			TIMER_Set(NPC, "slapHitWindow", ps->torsoAnimTimer);
			NPCInfo->blockedDebounceTime = 0;

			return qtrue;
		}
	}
	// BACK KICK
	else if (enemy_behind == qtrue)
	{
		if (TIMER_Done(NPC, "attackDelay") == qtrue)
		{
			int swing_anim = Q_irand(BOTH_A7_KICK_B, BOTH_SWEEP_KICK);

			G_Sound(enemy, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
			G_AddVoiceEvent(NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 12000);

			NPC_SetAnim(NPC, SETANIM_BOTH, swing_anim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (NPC->health > BLOCKPOINTS_HALF)
			{
				TIMER_Set(NPC, "attackDelay",
					ps->torsoAnimTimer + Q_irand(15000, 20000));
			}
			else
			{
				TIMER_Set(NPC, "attackDelay",
					ps->torsoAnimTimer + Q_irand(5000, 10000));
			}

			TIMER_Set(NPC, "smackTime", 300);
			TIMER_Set(NPC, "slapHitWindow", ps->torsoAnimTimer);
			NPCInfo->blockedDebounceTime = 0;

			return qtrue;
		}
	}

	return qfalse;     // no slap action taken
}

// Recover (g_saberAIRecover 1, SJE SP, 2026-11-09, DH: NPCs do what a player would do: back off to get health back,
// meditate for block points when it is safe). A saber NPC low on block points (< 30) or on health (<= 1/3, with Force
// Heal ready) backs off for up to 3-4 s, guard up, until it is 320+ units from its enemy; the meditation / heal of
// Jedi_CombatDistance (sections 4 and 5) then happens there. An enemy that runs it down is fought (the player can
// punish it), meditation stops when the enemy comes within 192 units, and it can only start once every 30 s
// (Padawan) down to 15 s (Jedi Master), so it never turns into running away all fight.
extern cvar_t* g_saberAIRecover;
extern qboolean G_ControlledByPlayer(const gentity_t* self);

static qboolean Jedi_RecoverBackOff(const int enemy_dist)
{
	playerState_t* ps = &NPC->client->ps;
	gentity_t* enemy = NPC->enemy; // not const: InFront takes a plain vec3_t (MSVC refuses the const one)

	if (!g_saberAIRecover || !g_saberAIRecover->integer || in_camera || !enemy || !enemy->client || enemy->health <= 0
		|| ps->weapon != WP_SABER || G_ControlledByPlayer(NPC))
	{
		return qfalse;
	}

	// meditating and the enemy is coming: get up
	if ((ps->legsAnim == BOTH_MEDITATE_SABER || ps->torsoAnim == BOTH_MEDITATE_SABER) && enemy_dist < 192)
	{
		ps->legsAnimTimer = 0;
		ps->torsoAnimTimer = 0;
		ps->eFlags &= ~EF_MEDITATING;
		ps->powerups[PW_MEDITATE] = 0;
		TIMER_Set(NPC, "recoverBackOff", -level.time);
		return qfalse;
	}

	if (PM_InKnockDown(ps) || ps->saberLockTime > level.time || ps->saberInFlight || Jedi_SaberBusy(NPC))
	{
		return qfalse;
	}

	if (TIMER_Done(NPC, "recoverBackOff"))
	{
		// not backing off: should it start?
		const qboolean low_bp = ps->blockPoints < BLOCKPOINTS_THIRTY ? qtrue : qfalse;
		const qboolean low_health = NPC->health <= ps->stats[STAT_MAX_HEALTH] / 3 && ps->forcePowerLevel[FP_HEAL] > 0
			&& ps->forcePower >= 25 && TIMER_Done(NPC, "heal") ? qtrue : qfalse;

		if (!low_bp && !low_health)
		{
			return qfalse;
		}
		if (enemy_dist >= 320 || !TIMER_Done(NPC, "recoverCooldown"))
		{
			return qfalse;
		}
		TIMER_Set(NPC, "recoverBackOff", Q_irand(3000, 4000));
		TIMER_Set(NPC, "recoverCooldown", 30000 - 5000 * g_spskill->integer);
		if (d_JediAI->integer || g_DebugSaberCombat->integer)
		{
			Com_Printf("%s backs off to recover (%s)\n", NPC->NPC_type, low_bp ? "block points" : "health");
		}
	}

	// backing off
	if (enemy_dist >= 320)
	{
		TIMER_Set(NPC, "recoverBackOff", -level.time); // far enough: sections 4 / 5 meditate or heal
		return qfalse;
	}
	if (enemy_dist < 96 && InFront(enemy->currentOrigin, NPC->currentOrigin, ps->viewangles, 0.3f))
	{
		TIMER_Set(NPC, "recoverBackOff", -level.time); // run down: stand and fight
		return qfalse;
	}
	if (!ps->SaberActive())
	{
		ps->SaberActivate();
	}
	ps->speed = NPCInfo->stats.runSpeed;
	ucmd.buttons &= ~BUTTON_WALKING;
	TIMER_Set(NPC, "noRetreat", -level.time);
	Jedi_Retreat();
	return qtrue;
}

// Taunt (g_saberAITactics 1, 2026-11-09): now and then, like a player would - right after it perfect-parried the
// player or broke his guard, or when the player backs off while it is still healthy. Only at a safe distance
// (128-400), never while either of them swings, and at most once every 20 s, so it reads as character, not as a
// free opening that comes all the time.
static qboolean Jedi_TacticalTaunt(const int enemy_dist)
{
	playerState_t* ps = &NPC->client->ps;
	const gentity_t* enemy = NPC->enemy;

	if (!g_saberAITactics->integer
		|| in_camera
		|| !enemy || !enemy->client || enemy->health <= 0
		|| ps->weapon != WP_SABER || !ps->SaberActive() || ps->saberInFlight
		|| enemy_dist < 128 || enemy_dist > 400
		|| ps->weaponTime > 0
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps)
		|| PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove)
		|| PM_SaberInAttack(enemy->client->ps.saberMove) || PM_SaberInStart(enemy->client->ps.saberMove)
		|| ps->torsoAnim == BOTH_ENGAGETAUNT || ps->torsoAnim == BOTH_DUAL_TAUNT || ps->torsoAnim == BOTH_STAFF_TAUNT
		|| !TIMER_Done(NPC, "tacticalTaunt")
		|| !TIMER_Done(NPC, "recoverBackOff"))
	{
		return qfalse;
	}

	qboolean want = WP_SaberAITauntWanted(NPC);

	if (!want && NPC->health > NPC->max_health / 2 && !Q_irand(0, 40))
	{
		// he is backing off from me
		vec3_t away = { 0 };
		VectorSubtract(enemy->currentOrigin, NPC->currentOrigin, away);
		away[2] = 0;
		VectorNormalize(away);
		if (DotProduct(enemy->client->ps.velocity, away) > 100.0f)
		{
			want = qtrue;
		}
	}

	if (!want)
	{
		return qfalse;
	}

	switch (ps->saberAnimLevel)
	{
	case SS_DUAL:
		NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	case SS_STAFF:
		NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	default:
		NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	}
	G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 3000);
	WP_SaberAITauntClear(NPC);
	TIMER_Set(NPC, "tacticalTaunt", Q_irand(20000, 30000));
	if (d_JediAI->integer || g_DebugSaberCombat->integer)
	{
		Com_Printf(S_COLOR_YELLOW"Debug: %s taunts\n", NPC->NPC_type);
	}
	return qfalse; // the taunt is torso only: keep moving / keeping distance as usual
}

static void Jedi_CombatDistance(const int enemy_dist)
{
	playerState_t* ps = &NPC->client->ps;
	gentity_t* enemy = NPC->enemy;

	// ------------------------------------------------------------
	// 1. Destroyer logic
	// ------------------------------------------------------------
	if (Jedi_CultistDestroyer(NPC))
	{
		Jedi_Advance();
		ps->speed = NPCInfo->stats.runSpeed;
		ucmd.buttons &= ~BUTTON_WALKING;
		return;
	}

	// ------------------------------------------------------------
	// 2. Back off from spin attacks
	// ------------------------------------------------------------
	if (enemy_dist < 128 &&
		enemy &&
		enemy->client &&
		((enemy->client->ps.torsoAnim == BOTH_SPINATTACK6 || enemy->client->ps.torsoAnim == BOTH_SPINATTACK6_GRIEV) ||
			enemy->client->ps.torsoAnim == BOTH_SPINATTACK7 ||
			enemy->client->ps.torsoAnim == BOTH_SPINATTACKGRIEVOUS))
	{
		if (Q_irand(-3, NPCInfo->rank) > RANK_CREWMAN)
		{
			Jedi_StartBackOff();
			return;
		}
	}

	// ------------------------------------------------------------
	// 3. retreat from kata or saber throw return
	// ------------------------------------------------------------
	if (enemy_dist < 128 &&
		!in_camera &&
		enemy &&
		enemy->client &&
		ps->weapon == WP_SABER &&
		enemy->s.weapon == WP_SABER &&
		!PM_SaberInMassiveBounce(ps->torsoAnim) &&
		!PM_SaberInBounce(ps->saberMove) && // bug fix 2026-11-10: was ps->torsoAnim (an anim in a saber-move check, never true)
		!PM_SaberInBashedAnim(ps->torsoAnim) &&
		!PM_InKnockDown(&NPC->client->ps) &&
		InFront(enemy->currentOrigin, NPC->currentOrigin, ps->viewangles, 0.7f) &&
		(PM_SaberInKata((saberMoveName_t)enemy->client->ps.saberMove) ||
			(ps->weapon == WP_SABER && (ps->saberInFlight || ps->saberEntityState == SES_RETURNING))))
	{
		// Up to 2 dashes, then the cooldown (Jedi_DashOutAllowed, bug fix 2026-11-10)
		if (Jedi_DashOutAllowed(NPC) && NPC->client->ps.forcePower >= 50)
		{
			NPC->client->ps.forcePower -= 35;
			JediDirectionalDashDodge(NPC, enemy);
			Jedi_DashOutUsed(NPC);
			return;
		}
		else
		{
			// No more dashes → retreat
			Jedi_StartBackOff();
			return;
		}
	}

	// ------------------------------------------------------------
	// 3b. Recover (g_saberAIRecover): low on block points or health -> back off to a safe distance first
	// ------------------------------------------------------------
	if (Jedi_RecoverBackOff(enemy_dist))
	{
		return;
	}

	// 3c. Taunt now and then (g_saberAITactics)
	Jedi_TacticalTaunt(enemy_dist);

	// ------------------------------------------------------------
	// 4. Regenerate block points (Serenity mode 2)
	// ------------------------------------------------------------
	if (enemy_dist > 256 &&
		!in_camera &&
		TIMER_Done(NPC, "regenerate") &&
		NPC_IsAlive(NPC, enemy) &&
		enemy &&
		enemy->client &&
		ps->weapon == WP_SABER &&
		enemy->s.weapon == WP_SABER &&
		ps->weaponTime <= 0 &&
		!Jedi_SaberBusy(NPC))
	{
		if (ps->blockPoints < BLOCKPOINTS_THIRTY)
		{
			AddNPCBlockPointBonus(NPC);

			if (NPC->client->NPC_class == CLASS_SITHLORD ||
				NPC->client->NPC_class == CLASS_DESANN ||
				NPC->client->NPC_class == CLASS_VADER ||
				NPC->client->NPC_class == CLASS_LUKE)
			{
				NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_FORCEHEAL_QUICK,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_MEDITATE_SABER,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}

			TIMER_Set(NPC, "regenerate", Q_irand(15000, 25000));
			ps->powerups[PW_MEDITATE] = level.time + ps->torsoAnimTimer + 3000;
			ps->eFlags |= EF_MEDITATING;
		}
	}

	// ------------------------------------------------------------
	// 5. Heal logic
	// ------------------------------------------------------------
	if (TIMER_Done(NPC, "heal") &&
		enemy_dist > 256 &&
		!in_camera &&
		!Jedi_SaberBusy(NPC) &&
		NPC_IsAlive(NPC, enemy) &&
		ps->forcePowerLevel[FP_HEAL] > 0 &&
		NPC->health > 0 &&
		ps->weaponTime <= 0 &&
		ps->forcePower >= 25 &&
		ps->forcePowerDebounce[FP_HEAL] <= level.time &&
		WP_ForcePowerUsable(NPC, FP_HEAL, 0) &&
		NPC->health <= ps->stats[STAT_MAX_HEALTH] / 3 &&
		NPC->client->NPC_class != CLASS_OBJECT &&
		Q_irand(0, 2) == 2)
	{
		ForceHeal(NPC);
		TIMER_Set(NPC, "heal", Q_irand(10000, 15000));

		if (!enemy)
		{
			Jedi_AggressionErosion(-1);
		}
	}

	// ------------------------------------------------------------
	// 6. Saber users walk at close range
	// ------------------------------------------------------------
	if (!in_camera &&
		enemy &&
		enemy_dist < 100 &&
		NPC_IsAlive(NPC, enemy) &&
		enemy->s.weapon == WP_SABER &&
		ps->weapon == WP_SABER &&
		InFront(enemy->currentOrigin, NPC->currentOrigin, ps->viewangles, 0.9f))
	{
		if (enemy_dist < 60 ||
			(enemy_dist < 70 && ps->speed == NPCInfo->stats.walkSpeed))
		{
			ps->speed = NPCInfo->stats.walkSpeed;
			ucmd.buttons |= BUTTON_WALKING;
		}
	}
	// ------------------------------------------------------------
	// 7. Saber style switching
	// ------------------------------------------------------------
	if (!in_camera &&
		enemy &&
		enemy_dist < 200 &&
		NPC_IsAlive(NPC, enemy) &&
		enemy->s.weapon == WP_SABER &&
		ps->weapon == WP_SABER)
	{
		if (NPC->saberPowerTime < level.time)
		{
			NPC->saberPower = (qboolean)(Q_irand(1, 10) <= 5);
			NPC->saberPowerTime = level.time + Q_irand(3000, 15000);
		}

		if (ps->saberAnimLevel != SS_STAFF &&
			ps->saberAnimLevel != SS_DUAL)
		{
			if (enemy->client->ps.blockPoints > BLOCKPOINTS_MISSILE &&
				ps->forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_2)
			{
				if (ps->saberAnimLevel != SS_STRONG &&
					(ps->saberAnimLevel != SS_DESANN && ps->saberAnimLevel != SS_BLASTER) && // SS_BLASTER (2026-10-14)
					NPC->saberPower)
				{
					Jedi_AdjustSaberAnimLevel(NPC, Q_irand(SS_DESANN, SS_STRONG));
				}
			}
			else if (enemy->client->ps.blockPoints > BLOCKPOINTS_FOURTY &&
				ps->forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_1)
			{
				if (ps->saberAnimLevel != SS_MEDIUM)
				{
					Jedi_AdjustSaberAnimLevel(NPC, SS_MEDIUM);
				}
			}
			else
			{
				if (ps->saberAnimLevel != SS_FAST &&
					ps->saberAnimLevel != SS_TAVION)
				{
					Jedi_AdjustSaberAnimLevel(NPC, Q_irand(SS_DESANN, SS_FAST));
				}
			}
		}
	}

	// -----------------------------------------
	// Slap/kick
	// -----------------------------------------
	if (NPC_HandleSlapMelee(NPC, enemy, enemy_dist) == qtrue)
	{
		// Doing a slap/kick
		return;
	}

	// -----------------------------------------
	// Force power movement locks
	// -----------------------------------------

	if ((NPC->client->ps.forcePowersActive & (1 << FP_GRIP)) &&
		NPC->client->ps.forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
		// When gripping, don't move — but DO NOT exit the function
		return;
	}

	if (!TIMER_Done(NPC, "gripping"))
	{
		TIMER_Set(NPC, "gripping", -level.time);
		TIMER_Set(NPC, "attackDelay", Q_irand(0, 1000));
	}

	if ((NPC->client->ps.forcePowersActive & (1 << FP_GRASP)) &&
		NPC->client->ps.forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
	{
		return;
	}

	if (!TIMER_Done(NPC, "grasping"))
	{
		TIMER_Set(NPC, "grasping", -level.time);
		TIMER_Set(NPC, "attackDelay", Q_irand(0, 1000));
	}

	if ((NPC->client->ps.forcePowersActive & (1 << FP_DRAIN)) &&
		NPC->client->ps.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_1)
	{
		return;
	}

	if (!TIMER_Done(NPC, "draining"))
	{
		TIMER_Set(NPC, "draining", -level.time);
		TIMER_Set(NPC, "attackDelay", Q_irand(0, 1000));
	}

	if (NPC->client->NPC_class == CLASS_BOBAFETT ||
		NPC->client->NPC_class == CLASS_MANDO)
	{
		if (!TIMER_Done(NPC, "flameTime"))
		{
			if (enemy_dist > 50)
			{
				Jedi_Advance();
			}
			else if (enemy_dist <= 0)
			{
				Jedi_Retreat();
			}
		}
		else if (enemy_dist < 200)
		{
			Jedi_Retreat();
		}
		else if (enemy_dist > 1024)
		{
			Jedi_Advance();
		}
		else
		{
			Jedi_Patrol();
		}
	}
	else if (NPC->client->ps.legsAnim == BOTH_ALORA_SPIN_THROW_MD2)
	{
		//don't move at all when alora is doing her spin throw attack.
	}
	else if (NPC->client->ps.legsAnim == BOTH_ALORA_SPIN_THROW)
	{
		// Don't move at all — but DO NOT exit the function
	}
	else if (NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
	{
		if (NPC->client->ps.torsoAnimTimer <= 200)
		{
			if (Kyle_CanDoGrab() &&
				NPC_EnemyRangeFromBolt(NPC->handRBolt) <= 72.0f)
			{
				if (NPC_IsSJEBoss(NPC))
				{
					NPC_GrabPlayer();
				}
				else
				{
					Kyle_GrabEnemy();
				}
				return;
			}

			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_KYLE_MISS,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPC->client->ps.weaponTime = NPC->client->ps.torsoAnimTimer;
			return;
		}

		// Just sit here
		return;
	}
	else if (NPC->client->ps.saberInFlight &&
		!PM_SaberInBrokenParry(NPC->client->ps.saberMove) &&
		NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
	{
		if (enemy_dist < NPC->client->ps.saberEntityDist)
		{
			Jedi_Retreat();
		}
		else if (enemy_dist > NPC->client->ps.saberEntityDist &&
			enemy_dist > 100)
		{
			Jedi_Advance();
		}

		if (NPC->client->ps.weapon == WP_SABER &&
			NPC->client->ps.saberEntityState == SES_LEAVING &&
			NPC->client->ps.forcePowerLevel[FP_SABERTHROW] > FORCE_LEVEL_1 &&
			!(NPC->client->ps.forcePowersActive & (1 << FP_SPEED)) &&
			!(NPC->client->ps.forcePowersActive & (1 << FP_LIGHTNING)) &&
			!(NPC->client->ps.saberEventFlags & SEF_INWATER))
		{
			ucmd.buttons |= BUTTON_ALT_ATTACK;
		}

		return;
	}
	else if (!TIMER_Done(NPC, "taunting"))
	{
		if (enemy_dist <= 64)
		{
			ucmd.buttons |= BUTTON_ATTACK;

			if (!NPC->client->ps.saberInFlight)
			{
				NPC->client->ps.SaberActivate();
			}

			TIMER_Set(NPC, "taunting", -level.time);
		}
		else if (NPC->client->ps.torsoAnim == BOTH_GESTURE1 &&
			NPC->client->ps.torsoAnimTimer < 2000)
		{
			if (!NPC->client->ps.saberInFlight)
			{
				NPC->client->ps.SaberActivate();
			}
		}

		return;
	}
	else if (NPC->client->ps.saberEventFlags & SEF_LOCK_WON)
	{
		if (enemy_dist > 0)
		{
			Jedi_Advance();
		}

		if (enemy_dist > 128)
		{
			NPC->client->ps.saberEventFlags &= ~SEF_LOCK_WON;
		}

		if (NPC->enemy->painDebounceTime + 2000 < level.time)
		{
			NPC->client->ps.saberEventFlags &= ~SEF_LOCK_WON;
		}

		TIMER_Set(NPC, "strafeLeft", -1);
		TIMER_Set(NPC, "strafeRight", -1);

		return;
	}
	else if (NPC->enemy->client &&
		NPC->enemy->s.weapon == WP_SABER &&
		NPC->enemy->client->ps.saberLockTime > level.time &&
		NPC->client->ps.saberLockTime < level.time)
	{
		if (enemy_dist < 64)
		{
			Jedi_Retreat();
		}

		return;
	}
	else if (NPC->enemy->s.weapon == WP_TURRET &&
		!Q_stricmp("PAS", NPC->enemy->classname) &&
		NPC->enemy->s.apos.trType == TR_STATIONARY)
	{
		if (enemy_dist > forcePushPullRadius[FORCE_LEVEL_1] - 16)
		{
			Jedi_Advance();
		}

		int testlevel = (NPC->client->ps.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_1) ? FORCE_LEVEL_1 : NPC->client->ps.forcePowerLevel[FP_PUSH];

		if (enemy_dist < forcePushPullRadius[testlevel] - 16)
		{
			if (InFront(NPC->enemy->currentOrigin,
				NPC->client->renderInfo.eyePoint,
				NPC->client->renderInfo.eyeAngles,
				0.6f))
			{
				WP_KnockdownTurret(NPC);
				ForceThrow(NPC, qfalse);
			}
		}

		return;
	}
	else if (enemy_dist <= 64
		&& (NPCInfo->scriptFlags & SCF_DONT_FIRE
			|| !Q_stricmp("Yoda", NPC->NPC_type)
			&& !Q_irand(0, 10)))
	{
		// can't use saber and they're in striking range
		if (!Q_irand(0, 5) &&
			InFront(NPC->enemy->currentOrigin, NPC->currentOrigin,
				NPC->client->ps.viewangles, 0.2f))
		{
			if ((NPCInfo->scriptFlags & SCF_DONT_FIRE ||
				NPC->max_health - NPC->health > NPC->max_health * 0.25f)
				&& WP_ForcePowerUsable(NPC, FP_DRAIN, 20)
				&& !Q_irand(0, 2))
			{
				TIMER_Set(NPC, "draining", 3000);
				TIMER_Set(NPC, "attackDelay", 3000);
				Jedi_Advance();
				return;
			}

			if (Jedi_DecideKick())
			{
				if (g_pick_auto_multi_kick(NPC, qfalse, qtrue) != LS_NONE
					|| (G_CanKickEntity(NPC, NPC->enemy) &&
						G_PickAutoKick(NPC, NPC->enemy, qtrue) != LS_NONE))
				{
					TIMER_Set(NPC, "kickDebounce", Q_irand(8000, 15000));
					return;
				}
			}
			ForceThrow(NPC, qfalse);
		}

		Jedi_Retreat();
	}
	else if (enemy_dist <= 64
		&& NPC->max_health - NPC->health > NPC->max_health * 0.25f
		&& (NPC->client->ps.forcePowersKnown & (1 << FP_DRAIN))
		&& WP_ForcePowerAvailable(NPC, FP_DRAIN, 20)
		&& !Q_irand(0, 10)
		&& InFront(NPC->enemy->currentOrigin, NPC->currentOrigin,
			NPC->client->ps.viewangles, 0.2f))
	{
		TIMER_Set(NPC, "draining", 3000);
		TIMER_Set(NPC, "attackDelay", 3000);
		Jedi_Advance();
		return;
	}

	else if (enemy_dist <= -16)
	{
		if (!Q_irand(0, 30) && Kyle_CanDoGrab())
		{
			Kyle_TryGrab();
		}

		if (NPC->client->ps.stats[STAT_WEAPONS] & 1 << WP_SCEPTER && !Q_irand(0, 20))
		{
			Tavion_StartScepterSlam();
		}

		if (Jedi_DecideKick())
		{
			if (g_pick_auto_multi_kick(NPC, qfalse, qtrue) != LS_NONE
				|| (G_CanKickEntity(NPC, NPC->enemy) &&
					G_PickAutoKick(NPC, NPC->enemy, qtrue) != LS_NONE))
			{
				TIMER_Set(NPC, "kickDebounce", Q_irand(8000, 15000));
			}
		}

		Jedi_Retreat();
	}
	else if (enemy_dist <= 0)
	{
		if (NPCInfo->stats.aggression < 4)
		{
			if (!Q_irand(0, 30) && Kyle_CanDoGrab())
			{
				Kyle_TryGrab();
			}

			if (NPC->client->ps.stats[STAT_WEAPONS] & 1 << WP_SCEPTER && !Q_irand(0, 20))
			{
				Tavion_StartScepterSlam();
			}

			if (Jedi_DecideKick())
			{
				if (g_pick_auto_multi_kick(NPC, qfalse, qtrue) != LS_NONE
					|| (G_CanKickEntity(NPC, NPC->enemy) &&
						G_PickAutoKick(NPC, NPC->enemy, qtrue) != LS_NONE))
				{
					TIMER_Set(NPC, "kickDebounce", Q_irand(8000, 15000));
				}
			}

			Jedi_Retreat();
		}
	}
	else if (enemy_dist > 256)
	{
		qboolean used_force = qfalse;

		if (NPCInfo->stats.aggression < Q_irand(0, 20)
			&& NPC->health < NPC->max_health * 0.75f
			&& !Q_irand(0, 2))
		{
			if (NPC->enemy &&
				NPC->enemy->s.number < MAX_CLIENTS &&
				NPC->client->NPC_class != CLASS_KYLE &&
				(NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER ||
					NPC->client->NPC_class == CLASS_SHADOWTROOPER) &&
				Q_irand(0, 3 - g_spskill->integer))
			{
				// bosses do this less
			}
			else if (NPC->client->ps.saber[0].type == SABER_SITH_SWORD &&
				NPC->weaponModel[0] != -1)
			{
				Tavion_SithSwordRecharge();
				used_force = qtrue;
			}
			else if ((NPC->client->ps.forcePowersKnown & (1 << FP_HEAL)) &&
				!(NPC->client->ps.forcePowersActive & (1 << FP_HEAL)) &&
				Q_irand(0, 1))
			{
				ForceHeal(NPC);
				used_force = qtrue;

				if (npc_is_jedi(NPC))
				{
					G_AddVoiceEvent(NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 5000 + Q_irand(0, 15000));
				}
			}
			else if ((ps->forcePowersKnown & 1 << FP_TELEPATHY) != 0
				&& (ps->forcePowersActive & 1 << FP_TELEPATHY) == 0
				&& !Q_irand(0, 2))
			{
				ForceTelepathy(NPC);
				used_force = qtrue;
			}
			else if ((NPC->client->ps.forcePowersKnown & (1 << FP_PROTECT)) &&
				!(NPC->client->ps.forcePowersActive & (1 << FP_PROTECT)) &&
				Q_irand(0, 1))
			{
				ForceProtect(NPC);
				used_force = qtrue;
			}
			else if ((NPC->client->ps.forcePowersKnown & (1 << FP_ABSORB)) &&
				!(NPC->client->ps.forcePowersActive & (1 << FP_ABSORB)) &&
				Q_irand(0, 1))
			{
				ForceAbsorb(NPC);
				used_force = qtrue;
			}
			else if ((NPC->client->ps.forcePowersKnown & (1 << FP_RAGE)) &&
				!(NPC->client->ps.forcePowersActive & (1 << FP_RAGE)) &&
				Q_irand(0, 1))
			{
				Jedi_Rage();
				used_force = qtrue;
			}
		}
		if (enemy_dist > 384)
		{
			if (!Q_irand(0, 10) &&
				NPCInfo->blockedSpeechDebounceTime < level.time &&
				jediSpeechDebounceTime[NPC->client->playerTeam] < level.time)
			{
				if (NPC_ClearLOS(NPC->enemy))
				{
					G_AddVoiceEvent(NPC, Q_irand(EV_JCHASE1, EV_JCHASE3), 3000);
				}

				jediSpeechDebounceTime[NPC->client->playerTeam] =
					NPCInfo->blockedSpeechDebounceTime = level.time + 3000;
			}
		}

		if (NPCInfo->stats.aggression > 0)
		{
			if (!used_force)
			{
				if (NPC->enemy && NPC->enemy->client &&
					((NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6 || NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6_GRIEV) ||
						NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK7))
				{
					// stay put
				}
				else
				{
					Jedi_Advance();
				}
			}
		}
	}
	else if (enemy_dist > 50)
	{
		if (enemy != NULL &&
			enemy->client != NULL &&
			((enemy->client->ps.eFlags & EF_FORCE_GRIPPED) != 0 ||
				(enemy->client->ps.eFlags & EF_FORCE_GRABBED) != 0 ||
				(enemy->client->ps.eFlags & EF_FORCE_DRAINED) != 0))
		{
			//They're being gripped, rush them!
			if (NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//they're on the ground, so advance
				if (TIMER_Done(NPC, "parryTime") || NPCInfo->rank > RANK_LT)
				{
					//not parrying
					if (enemy_dist > 200 || !(NPCInfo->scriptFlags & SCF_DONT_FIRE))
					{
						//far away or allowed to use saber
						Jedi_Advance();
					}
				}
			}
			if (enemy_dist > 128 && (NPCInfo->rank >= RANK_LT_JG || WP_ForcePowerUsable(NPC, FP_SABERTHROW, 0))
				&& !Q_irand(0, 5)
				&& !(NPC->client->ps.forcePowersActive & 1 << FP_SPEED)
				&& !(NPC->client->ps.forcePowersActive & 1 << FP_LIGHTNING)
				&& !(NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
			{
				//throw saber
				ucmd.buttons |= BUTTON_ALT_ATTACK;
			}
		}
		else if (NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.eFlags & EF_FORCE_GRABBED)
		{
			//They're being gripped, rush them!
			if (NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//they're on the ground, so advance
				if (TIMER_Done(NPC, "parryTime") || NPCInfo->rank > RANK_LT)
				{
					//not parrying
					if (enemy_dist > 200 || !(NPCInfo->scriptFlags & SCF_DONT_FIRE))
					{
						//far away or allowed to use saber
						Jedi_Advance();
					}
				}
			}
			if (enemy_dist > 128 &&
				(NPCInfo->rank >= RANK_LT_JG || WP_ForcePowerUsable(NPC, FP_SABERTHROW, 0))
				&& !Q_irand(0, 5)
				&& !(NPC->client->ps.forcePowersActive & 1 << FP_SPEED)
				&& !(NPC->client->ps.forcePowersActive & 1 << FP_LIGHTNING)
				&& !(NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
			{
				//throw saber
				ucmd.buttons |= BUTTON_ALT_ATTACK;
			}
		}
		else if (NPC->enemy && NPC->enemy->client && //valid enemy
			NPC->enemy->client->ps.saberInFlight && NPC->enemy->client->ps.saber[0].Active() && //enemy throwing saber
			!NPC->client->ps.weaponTime && //I'm not busy
			WP_ForcePowerAvailable(NPC, FP_GRIP, 0) && //I can use the power
			!Q_irand(0, 10) && //don't do it all the time, averages to 1 check a second
			Q_irand(0, 6) < g_spskill->integer && //more likely on harder diff
			Q_irand(RANK_CIVILIAN, RANK_CAPTAIN) < NPCInfo->rank //more likely against harder enemies
			&& InFOV(NPC->enemy->currentOrigin, NPC->currentOrigin, NPC->client->ps.viewangles, 20, 30))
		{
			//They're throwing their saber, grip them!
			//taunt
			if (TIMER_Done(NPC, "chatter") && jediSpeechDebounceTime[NPC->client->playerTeam] < level.time && NPCInfo->
				blockedSpeechDebounceTime < level.time)
			{
				G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
				jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime = level.time +
					3000;
				if (NPCInfo->aiFlags & NPCAI_ROSH)
				{
					TIMER_Set(NPC, "chatter", 16000);
				}
				else
				{
					TIMER_Set(NPC, "chatter", 13000);
				}
			}

			//grip
			TIMER_Set(NPC, "gripping", 3000);
			TIMER_Set(NPC, "attackDelay", 3000);
		}
		else if (NPC->enemy && NPC->enemy->client && //valid enemy
			NPC->enemy->client->ps.saberInFlight && NPC->enemy->client->ps.saber[0].Active() && //enemy throwing saber
			!NPC->client->ps.weaponTime && //I'm not busy
			WP_ForcePowerAvailable(NPC, FP_GRASP, 0) && //I can use the power
			!Q_irand(0, 10) && //don't do it all the time, averages to 1 check a second
			Q_irand(0, 6) < g_spskill->integer && //more likely on harder diff
			Q_irand(RANK_CIVILIAN, RANK_CAPTAIN) < NPCInfo->rank //more likely against harder enemies
			&& InFOV(NPC->enemy->currentOrigin, NPC->currentOrigin, NPC->client->ps.viewangles, 20, 30))
		{
			//They're throwing their saber, grip them!
			//taunt
			if (TIMER_Done(NPC, "chatter") && jediSpeechDebounceTime[NPC->client->playerTeam] < level.time && NPCInfo->
				blockedSpeechDebounceTime < level.time)
			{
				G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
				jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime = level.time +
					3000;
				if (NPCInfo->aiFlags & NPCAI_ROSH)
				{
					TIMER_Set(NPC, "chatter", 16000);
				}
				else
				{
					TIMER_Set(NPC, "chatter", 13000);
				}
			}

			//grip
			TIMER_Set(NPC, "grasping", 3000);
			TIMER_Set(NPC, "attackDelay", 3000);
		}
		else
		{
			if (enemy && enemy->client &&
				(enemy->client->ps.forcePowersActive & 1 << FP_GRIP ||
					enemy->client->ps.forcePowersActive & 1 << FP_GRASP))
			{
				//They're choking someone, probably an ally, run at them and do some sort of attack
				if (NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//they're on the ground, so advance
					if (TIMER_Done(NPC, "parryTime") || NPCInfo->rank > RANK_LT)
					{
						//not parrying
						if (enemy_dist > 200 || !(NPCInfo->scriptFlags & SCF_DONT_FIRE))
						{
							//far away or allowed to use saber
							Jedi_Advance();
						}
					}
				}
			}
			else if (NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.forcePowersActive & 1 << FP_GRASP)
			{
				//They're choking someone, probably an ally, run at them and do some sort of attack
				if (NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//they're on the ground, so advance
					if (TIMER_Done(NPC, "parryTime") || NPCInfo->rank > RANK_LT)
					{
						//not parrying
						if (enemy_dist > 200 || !(NPCInfo->scriptFlags & SCF_DONT_FIRE))
						{
							//far away or allowed to use saber
							Jedi_Advance();
						}
					}
				}
			}

			if ((NPC->client->NPC_class == CLASS_KYLE || NPC->client->NPC_class == CLASS_YODA)
				&& NPC->spawnflags & 1
				&& (enemy && enemy->client && !enemy->client->ps.saberInFlight)
				&& TIMER_Done(NPC, "kyleTakesSaber")
				&& !Q_irand(0, 20))
			{
				ForceThrow(NPC, qtrue);
			}
			else if (ps->stats[STAT_WEAPONS] & 1 << WP_SCEPTER && !Q_irand(0, 20))
			{
				Tavion_StartScepterBeam();
				return;
			}
			else
			{
				int chance_scale = 0;
				if ((NPC->client->NPC_class == CLASS_KYLE
					|| NPC->client->NPC_class == CLASS_YODA) && NPC->spawnflags & 1)
				{
					chance_scale = 4;
				}
				else if (enemy
					&& enemy->s.number < MAX_CLIENTS
					&& (NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER
						|| NPC->client->NPC_class == CLASS_SHADOWTROOPER))
				{
					chance_scale = 8 - g_spskill->integer * 2;
				}
				else if (NPC->client->NPC_class == CLASS_DESANN)
				{
					chance_scale = 1;
				}
				else if (NPC->client->NPC_class == CLASS_VADER)
				{
					chance_scale = 1;
				}
				else if (NPCInfo->rank == RANK_ENSIGN)
				{
					chance_scale = 2;
				}
				else if (NPCInfo->rank >= RANK_LT_JG)
				{
					chance_scale = 5;
				}
				if (chance_scale
					&& (enemy_dist > Q_irand(100, 200)
						|| (NPCInfo->scriptFlags & SCF_DONT_FIRE)
						|| (!Q_stricmp("Yoda", NPC->NPC_type) && !Q_irand(0, 3)))
					&& enemy_dist < 500
					&& ((Q_irand(0, chance_scale * 10) < 5)
						|| (NPC->enemy
							&& NPC->enemy->client
							&& NPC->enemy->client->ps.weapon != WP_SABER
							&& !Q_irand(0, chance_scale))))
				{
					//else, randomly try some kind of attack every now and then
					if ((NPCInfo->rank == RANK_ENSIGN //old reborn crap
						|| NPCInfo->rank > RANK_LT_JG) //old reborn crap
						&& (!Q_irand(0, 1) || NPC->s.weapon != WP_SABER))
					{
						if (WP_ForcePowerUsable(NPC, FP_PULL, 0) && !Q_irand(0, 2))
						{
							ForceThrow(NPC, qtrue);
							//maybe strafe too?
							TIMER_Set(NPC, "duck", enemy_dist * 3);
							if (Q_irand(0, 1))
							{
								ucmd.buttons |= BUTTON_ATTACK;
							}
						} /////////  lightning ////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_LIGHTNING, 0)
							&& (NPCInfo->scriptFlags & SCF_DONT_FIRE &&
								npc_is_sith_lord(NPC) ||
								// these always use lightning, others half the time ("== 0" was missing: the chain was always true)
								(Q_stricmp("md_snoke_cin", NPC->NPC_type) == 0
									|| Q_stricmp("md_snoke", NPC->NPC_type) == 0
									|| Q_stricmp("md_palpatine", NPC->NPC_type) == 0
									|| Q_stricmp("md_mother_talzin", NPC->NPC_type) == 0
									|| Q_stricmp("md_sidious_ep2", NPC->NPC_type) == 0
									|| Q_stricmp("md_sidious", NPC->NPC_type) == 0
									|| Q_stricmp("md_sidious_ep3_red", NPC->NPC_type) == 0
									|| Q_stricmp("md_pal_mof", NPC->NPC_type) == 0
									|| Q_stricmp("md_emperor", NPC->NPC_type) == 0
									|| Q_stricmp("md_emperor_fas", NPC->NPC_type) == 0
									|| Q_stricmp("md_emperor_ros", NPC->NPC_type) == 0
									|| Q_stricmp("md_emperor_ros_blind", NPC->NPC_type) == 0
									|| Q_stricmp("cultist_lightning", NPC->NPC_type) == 0) ||
								Q_irand(0, 1)))
						{
							ForceLightning(NPC);
							if (NPC->client->ps.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
							{
								NPC->client->ps.weaponTime = Q_irand(1000, 3000 + g_spskill->integer * 500);
								TIMER_Set(NPC, "holdLightning", NPC->client->ps.weaponTime);
							}
							TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
						} ///////////// drain /////////////////////////
						else if (NPC->health < NPC->max_health * 0.75f
							&& Q_irand(FORCE_LEVEL_0, NPC->client->ps.forcePowerLevel[FP_DRAIN]) > FORCE_LEVEL_1
							&& WP_ForcePowerUsable(NPC, FP_DRAIN, 0)
							&& (NPCInfo->scriptFlags & SCF_DONT_FIRE && Q_stricmp("cultist_drain", NPC->NPC_type) ||
								Q_irand(0, 1)))
						{
							ForceDrain2(NPC);
							NPC->client->ps.weaponTime = Q_irand(1000, 3000 + g_spskill->integer * 500);
							TIMER_Set(NPC, "draining", NPC->client->ps.weaponTime);
							TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
						}
						////////////////////  New ForcePowers  ///////////////////////////

						////////////////////  FP_FEAR  //////////////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_FEAR, 0) && Q_irand(0, 2)
							&& NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.stasisTime < level.time)
						{
							ForceFear(NPC);
							TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
						}

						/////////////////////  FP_LIGHTNING_STRIKE ////////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_LIGHTNING_STRIKE, 0)
							&& Q_irand(0, 1) && NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.stasisTime <
							level.time)
						{
							ForceLightningStrike(NPC);
							TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_DESTRUCTION  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_DESTRUCTION, 0)
							&& Q_irand(0, 1) && NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.stasisTime <
							level.time)
						{
							ForceDestruction(NPC);
							TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_DARK_STASIS  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_DARK_STASIS, 0) && !Q_irand(0, 2) && NPC->enemy
							&& NPC->enemy->client && NPC->enemy->client->ps.stasisTime < level.time
							&& DistanceSquared(NPC->enemy->currentOrigin, NPC->currentOrigin) < 512.0f * 512.0f)
						{
							ForceDarkStasis(NPC);
							TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_STASIS  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_STASIS, 0) && Q_irand(0, 1) && NPC->enemy && NPC->enemy->
							client && NPC->enemy->client->ps.stasisTime < level.time)
						{
							ForceStasis(NPC);
							TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_STASIS  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_STASIS, 0) && Q_irand(0, 1) && NPC->enemy && NPC->enemy->
							client && NPC->enemy->client->ps.stasisJediTime < level.time)
						{
							ForceStasis(NPC);
							TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_GRASP  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_GRASP, 0)
							&& NPC->enemy && InFOV(NPC->enemy->currentOrigin, NPC->currentOrigin,
								NPC->client->ps.viewangles, 20, 30)
							&& NPCInfo->stats.aggression > Q_irand(5, 15)
							&& NPC->health < NPC->max_health * 0.75f
							&& !Q_irand(0, 2))
						{
							//taunt
							if (TIMER_Done(NPC, "chatter") && jediSpeechDebounceTime[NPC->client->playerTeam] < level.
								time && NPCInfo->blockedSpeechDebounceTime < level.time)
							{
								G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
								jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime =
									level.time + 3000;
								if (NPCInfo->aiFlags & NPCAI_ROSH)
								{
									TIMER_Set(NPC, "chatter", 16000);
								}
								else
								{
									TIMER_Set(NPC, "chatter", 13000);
								}
							}

							//grip
							TIMER_Set(NPC, "grasping", 3000);
							TIMER_Set(NPC, "attackDelay", 3000);
						}
						////////////////////  New ForcePowers end ///////////////////////////

						//////////////// FP_GRIP /////////////////////////

						else if (WP_ForcePowerUsable(NPC, FP_GRIP, 0)
							&& NPC->enemy && InFOV(NPC->enemy->currentOrigin, NPC->currentOrigin,
								NPC->client->ps.viewangles, 20, 30))
						{
							//taunt
							if (TIMER_Done(NPC, "chatter") && jediSpeechDebounceTime[NPC->client->playerTeam] < level.
								time && NPCInfo->blockedSpeechDebounceTime < level.time)
							{
								G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
								jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime =
									level.time + 3000;
								if (NPCInfo->aiFlags & NPCAI_ROSH)
								{
									TIMER_Set(NPC, "chatter", 16000);
								}
								else
								{
									TIMER_Set(NPC, "chatter", 13000);
								}
							}

							//grip
							TIMER_Set(NPC, "gripping", 3000);
							TIMER_Set(NPC, "attackDelay", 3000);
						}
						else
						{
							if (!npc_should_not_throw_saber(NPC) &&
								NPC->client->ps.forcePower > BLOCKPOINTS_KNOCKAWAY &&
								enemy_dist > 128 && WP_ForcePowerUsable(NPC, FP_SABERTHROW, 0)
								&& !(NPC->client->ps.forcePowersActive & 1 << FP_SPEED)
								&& !(NPC->client->ps.forcePowersActive & 1 << FP_LIGHTNING)
								&& !(NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
							{
								//throw saber
								ucmd.buttons |= BUTTON_ALT_ATTACK;
							}
						}
					}
					else
					{
						if (!npc_should_not_throw_saber(NPC) &&
							NPC->client->ps.forcePower > BLOCKPOINTS_KNOCKAWAY &&
							enemy_dist > 128 && (NPCInfo->rank >= RANK_LT_JG
								|| WP_ForcePowerUsable(NPC, FP_SABERTHROW, 0))
							&& !(NPC->client->ps.forcePowersActive & 1 << FP_SPEED)
							&& !(NPC->client->ps.forcePowersActive & 1 << FP_LIGHTNING)
							&& !(NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
						{
							//throw saber
							ucmd.buttons |= BUTTON_ALT_ATTACK;
						}
					}
				}
				//see if we should advance now
				else if (NPCInfo->stats.aggression > 5)
				{
					//approach enemy
					if (TIMER_Done(NPC, "parryTime") || NPCInfo->rank > RANK_LT)
					{
						//not parrying
						if (!NPC->enemy || !NPC->enemy->client || NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
						{
							//they're on the ground, so advance
							if (enemy_dist > 200 || !(NPCInfo->scriptFlags & SCF_DONT_FIRE))
							{
								//far away or allowed to use saber
								Jedi_Advance();
							}
						}
					}
				}
				else
				{
					//maintain this distance?
					//walk?
				}
			}
		}
	}
	else
	{
		if (!Q_irand(0, 30) && Kyle_CanDoGrab())
		{
			Kyle_TryGrab();
			return;
		}

		if (NPCInfo->stats.aggression < 4)
		{
			if (Jedi_DecideKick())
			{
				if (g_pick_auto_multi_kick(NPC, qfalse, qtrue) != LS_NONE
					|| (G_CanKickEntity(NPC, NPC->enemy) &&
						G_PickAutoKick(NPC, NPC->enemy, qtrue) != LS_NONE))
				{
					TIMER_Set(NPC, "kickDebounce", Q_irand(8000, 15000));
					return;
				}
			}

			Jedi_Retreat();
		}
		else if (NPCInfo->stats.aggression > 5)
		{
			if (enemy_dist > 0 && !(NPCInfo->scriptFlags & SCF_DONT_FIRE))
			{
				if (TIMER_Done(NPC, "parryTime") || NPCInfo->rank > RANK_LT)
				{
					if (!NPC->enemy->client ||
						NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
					{
						Jedi_Advance();
					}
				}
			}
		}
	}

	// really mad → rage
	if (enemy_dist > 1024 &&
		NPCInfo->stats.aggression > Q_irand(5, 15) &&
		NPC->health < NPC->max_health * 0.75f &&
		!Q_irand(0, 2))
	{
		if ((NPC->client->ps.forcePowersKnown & (1 << FP_RAGE)) &&
			!(NPC->client->ps.forcePowersActive & (1 << FP_RAGE)))
		{
			Jedi_Rage();
		}
	}
}

static qboolean Jedi_Strafe(const int strafe_time_min, const int strafe_time_max, const int next_strafe_time_min,
	const int next_strafe_time_max, const qboolean walking)
{
	if (Jedi_CultistDestroyer(NPC))
	{
		//never strafe
		return qfalse;
	}
	if (NPC->client->ps.saberEventFlags & SEF_LOCK_WON && NPC->enemy && NPC->enemy->painDebounceTime > level.time)
	{
		//don't strafe if pressing the advantage of winning a saberLock
		return qfalse;
	}
	if (TIMER_Done(NPC, "strafeLeft") && TIMER_Done(NPC, "strafeRight"))
	{
		qboolean strafed = qfalse;

		const int strafe_time = Q_irand(strafe_time_min, strafe_time_max);

		if (Q_irand(0, 1))
		{
			if (NPC_MoveDirClear(ucmd.forwardmove, -127, qfalse))
			{
				TIMER_Set(NPC, "strafeLeft", strafe_time);
				strafed = qtrue;
			}
			else if (NPC_MoveDirClear(ucmd.forwardmove, 127, qfalse))
			{
				TIMER_Set(NPC, "strafeRight", strafe_time);
				strafed = qtrue;
			}
		}
		else
		{
			if (NPC_MoveDirClear(ucmd.forwardmove, 127, qfalse))
			{
				TIMER_Set(NPC, "strafeRight", strafe_time);
				strafed = qtrue;
			}
			else if (NPC_MoveDirClear(ucmd.forwardmove, -127, qfalse))
			{
				TIMER_Set(NPC, "strafeLeft", strafe_time);
				strafed = qtrue;
			}
		}

		if (strafed)
		{
			TIMER_Set(NPC, "noStrafe", strafe_time + Q_irand(next_strafe_time_min, next_strafe_time_max));
			if (walking)
			{
				//should be a slow strafe
				TIMER_Set(NPC, "walking", strafe_time);
			}
			return qtrue;
		}
	}
	return qfalse;
}

extern qboolean PM_EvasionAnim(int anim);
extern qboolean PM_EvasionHoldAnim(int anim);
extern int PM_InGrappleMove(int move);
extern qboolean PM_KickMove(int move);
extern qboolean WalkCheck(const gentity_t* self);

qboolean jedi_disruptor_dodge_evasion(gentity_t* self, gentity_t* shooter, trace_t* tr, int hit_loc)
{
	int dodge_anim = -1;

	if (!self || !self->client || self->health <= 0)
	{
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (self->client->ps.pm_time && self->client->ps.pm_flags & PMF_TIME_KNOCKBACK)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (self->client->ps.forcePower < FATIGUE_DODGE)
	{
		//must have enough force power
		return qfalse;
	}

	if (self->client->NPC_class != CLASS_BOBAFETT && self->client->NPC_class != CLASS_MANDO)
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEING);
	}

	if (self->client->ps.weapon == WP_TURRET
		|| self->client->ps.weapon == WP_EMPLACED_GUN
		|| self->client->ps.weapon == WP_ATST_MAIN
		|| self->client->ps.weapon == WP_ATST_SIDE)
	{
		return qfalse;
	}

	if (PM_InGrappleMove(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (PM_KickMove(self->client->ps.saberMove))
	{
		return qfalse;
	}

	if (PM_InKnockDown(&self->client->ps))
	{
		return qfalse;
	}

	if (!WalkCheck(self))
	{
		return qfalse;
	}

	if (self->client->NPC_class != CLASS_BOBAFETT &&
		self->client->NPC_class != CLASS_MANDO)
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEING);
	}

	if (hit_loc == HL_NONE)
	{
		if (tr)
		{
			for (auto& z : tr->G2CollisionMap)
			{
				if (z.mEntityNum == -1)
				{
					//actually, completely break out of this for loop since nothing after this in the aray should ever be valid either
					continue;
				}

				CCollisionRecord& coll = z;
				G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
					gi.G2API_GetSurfaceName(&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
						coll.mSurfaceIndex), &hit_loc, coll.mCollisionPosition,
					nullptr, nullptr, MOD_UNKNOWN);
				//only want the first
				break;
			}
		}
	}

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
	case HL_LEG_RT:
	case HL_LEG_LT:
		dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		break;
	case HL_WAIST:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
		dodge_anim = BOTH_DODGE_BL;
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_BR;
		break;
	case HL_BACK:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_CHEST:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_BL, BOTH_DODGE_BR);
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
		dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		break;
	default:;
	}

	if (dodge_anim != -1)
	{
		int extra_hold_time = 0;

		if (PM_EvasionAnim(self->client->ps.torsoAnim) && !PM_EvasionHoldAnim(self->client->ps.torsoAnim))
		{
			//already in a dodge
			//use the hold pose, don't start it all over again
			dodge_anim = BOTH_DODGE_HOLD_FL + (dodge_anim - BOTH_DODGE_FL);
			extra_hold_time = 200;
		}

		//set the dodge anim we chose
		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //type
		G_Sound(self, G_SoundIndex("sound/weapons/melee/swing4.wav"));

		if (extra_hold_time && self->client->ps.torsoAnimTimer < extra_hold_time)
		{
			self->client->ps.torsoAnimTimer += extra_hold_time;
		}
		self->client->ps.legsAnimTimer = self->client->ps.torsoAnimTimer;

		WP_ForcePowerStop(self, FP_GRIP);
		WP_ForcePowerStop(self, FP_GRASP);

		if (!self->enemy && G_ValidEnemy(self, shooter))
		{
			G_SetEnemy(self, shooter);
			if (self->s.number)
			{
				Jedi_Aggression(self, 10);
			}
		}

		return qtrue;
	}
	return qfalse;
}

qboolean jedi_npc_disruptor_dodge_evasion(gentity_t* self, gentity_t* shooter, trace_t* tr, int hit_loc)
{
	int dodge_anim = -1;

	if (!self || !self->client || self->health <= 0)
	{
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (self->client->ps.pm_time && self->client->ps.pm_flags & PMF_TIME_KNOCKBACK)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (self->client->ps.forcePower < FATIGUE_DODGE)
	{
		//must have enough force power
		return qfalse;
	}

	if (self->client->ps.weapon == WP_TURRET
		|| self->client->ps.weapon == WP_EMPLACED_GUN
		|| self->client->ps.weapon == WP_ATST_MAIN
		|| self->client->ps.weapon == WP_ATST_SIDE)
	{
		return qfalse;
	}

	if (self->client->NPC_class != CLASS_BOBAFETT &&
		self->client->NPC_class != CLASS_MANDO)
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEING);
	}

	if (hit_loc == HL_NONE)
	{
		if (tr)
		{
			for (auto& z : tr->G2CollisionMap)
			{
				if (z.mEntityNum == -1)
				{
					//actually, completely break out of this for loop since nothing after this in the aray should ever be valid either
					continue;
				}

				CCollisionRecord& coll = z;
				G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
					gi.G2API_GetSurfaceName(&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
						coll.mSurfaceIndex), &hit_loc, coll.mCollisionPosition,
					nullptr, nullptr, MOD_UNKNOWN);
				//only want the first
				break;
			}
		}
	}

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
	case HL_LEG_RT:
	case HL_LEG_LT:
		dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		break;
	case HL_WAIST:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
		dodge_anim = BOTH_DODGE_BL;
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_BR;
		break;
	case HL_BACK:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_CHEST:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_BL, BOTH_DODGE_BR);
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
		dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		break;
	default:;
	}

	if (dodge_anim != -1)
	{
		int extra_hold_time = 0;

		if (PM_EvasionAnim(self->client->ps.torsoAnim) && !PM_EvasionHoldAnim(self->client->ps.torsoAnim))
		{
			//already in a dodge
			//use the hold pose, don't start it all over again
			dodge_anim = BOTH_DODGE_HOLD_FL + (dodge_anim - BOTH_DODGE_FL);
			extra_hold_time = 200;
		}

		//set the dodge anim we chose
		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //type
		G_Sound(self, G_SoundIndex("sound/weapons/melee/swing4.wav"));

		if (extra_hold_time && self->client->ps.torsoAnimTimer < extra_hold_time)
		{
			self->client->ps.torsoAnimTimer += extra_hold_time;
		}
		self->client->ps.legsAnimTimer = self->client->ps.torsoAnimTimer;

		WP_ForcePowerStop(self, FP_GRIP);
		WP_ForcePowerStop(self, FP_GRASP);

		if (!self->enemy && G_ValidEnemy(self, shooter))
		{
			G_SetEnemy(self, shooter);
			if (self->s.number)
			{
				Jedi_Aggression(self, 10);
			}
		}

		return qtrue;
	}
	return qfalse;
}

qboolean jedi_dodge_evasion(gentity_t* self, gentity_t* shooter, trace_t* tr, int hit_loc)
{
	int dodge_anim = -1;

	if (!self || !self->client || self->health <= 0)
	{
		return qfalse;
	}

	if (self->client->NPC_class == CLASS_OBJECT)
	{
		return qfalse; //dont do
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (self->client->ps.pm_time && self->client->ps.pm_flags & PMF_TIME_KNOCKBACK)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (self->enemy == shooter)
	{
		//FIXME: make it so that we are better able to dodge shots from my current enemy
	}
	if (self->s.number)
	{
		//if an NPC, check game skill setting
	}
	else
	{
		//the player
		if (!(self->client->ps.forcePowersActive & 1 << FP_SPEED))
		{
			//not already in speed
			if (!WP_ForcePowerUsable(self, FP_SPEED, 0))
			{
				//make sure we have it and have enough force power
				return qfalse;
			}
		}
		//check force speed power level to determine if I should be able to dodge it
		if (Q_irand(1, 10) > self->client->ps.forcePowerLevel[FP_SPEED])
		{
			//more likely to fail on lower force speed level
			return qfalse;
		}
	}

	if (hit_loc == HL_NONE)
	{
		if (tr)
		{
			for (auto& z : tr->G2CollisionMap)
			{
				if (z.mEntityNum == -1)
				{
					//actually, completely break out of this for loop since nothing after this in the aray should ever be valid either
					continue; //break;//
				}

				CCollisionRecord& coll = z;
				G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
					gi.G2API_GetSurfaceName(&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
						coll.mSurfaceIndex), &hit_loc, coll.mCollisionPosition,
					nullptr, nullptr, MOD_UNKNOWN);
				//only want the first
				break;
			}
		}
	}

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
	case HL_LEG_RT:
	case HL_LEG_LT:
	case HL_WAIST:
	{
		if (!self->s.number)
		{
			//don't force the player to jump
			return qfalse;
		}
		if (!self->enemy && G_ValidEnemy(self, shooter))
		{
			G_SetEnemy(self, shooter);
		}
		if (self->NPC
			&& (self->NPC->scriptFlags & SCF_NO_ACROBATICS || PM_InKnockDown(&self->client->ps)))
		{
			return qfalse;
		}
		if (self->client
			&& (self->client->ps.forceRageRecoveryTime > level.time || self->client->ps.forcePowersActive & 1 <<
				FP_RAGE))
		{
			//no fancy dodges when raging or recovering
			return qfalse;
		}
		if ((self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO) && !Q_irand(0, 1))
		{
			return qfalse; // half the time he dodges
		}

		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280; //FIXME: calc this intelligently?
		}
		else
		{
			WP_ForcePowerStop(self, FP_GRIP);
			WP_ForcePowerStop(self, FP_GRASP);
		}
		return qtrue;
	}

	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
		dodge_anim = BOTH_DODGE_BL;
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_BR;
		break;
	case HL_BACK:
	case HL_CHEST:
		dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_R);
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
		dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_BR);
		break;
	default:;
	}

	if (dodge_anim != -1)
	{
		int extra_hold_time = 0;

		if (self->s.number < MAX_CLIENTS)
		{
			//player
			if (self->client->ps.forcePowersActive & 1 << FP_SPEED)
			{
				//in speed
				if (PM_DodgeAnim(self->client->ps.torsoAnim)
					&& !PM_DodgeHoldAnim(self->client->ps.torsoAnim))
				{
					//already in a dodge
					//use the hold pose, don't start it all over again
					dodge_anim = BOTH_DODGE_HOLD_FL + (dodge_anim - BOTH_DODGE_FL);
					extra_hold_time = 200;
				}
			}
		}

		//set the dodge anim we chose
		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //type
		if (extra_hold_time && self->client->ps.torsoAnimTimer < extra_hold_time)
		{
			self->client->ps.torsoAnimTimer += extra_hold_time;
		}
		//if ( type == SETANIM_BOTH )
		{
			self->client->ps.legsAnimTimer = self->client->ps.torsoAnimTimer;
		}

		if (self->s.number)
		{
			//NPC
			//maybe force them to stop moving in this case?
			self->client->ps.pm_time = self->client->ps.torsoAnimTimer + Q_irand(100, 1000);
			self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
			//do force speed effect
			self->client->ps.forcePowersActive |= 1 << FP_SPEED;
			self->client->ps.forcePowerDuration[FP_SPEED] = level.time + self->client->ps.torsoAnimTimer;
			//sound
			G_Sound(self, G_SoundIndex("sound/weapons/force/speed.wav"));
		}
		else
		{
			//player
			ForceSpeed(self, 500);
		}

		WP_ForcePowerStop(self, FP_GRIP);
		WP_ForcePowerStop(self, FP_GRASP);

		if (!self->enemy && G_ValidEnemy(self, shooter))
		{
			G_SetEnemy(self, shooter);
			if (self->s.number)
			{
				Jedi_Aggression(self, 10);
			}
		}
		return qtrue;
	}
	return qfalse;
}

static evasionType_t jedi_check_flip_evasions(gentity_t* self, const float rightdot)
{
	if (!self)
	{
		return EVASION_NONE;
	}

	// No acrobatics flag
	if (self->NPC && (self->NPC->scriptFlags & SCF_NO_ACROBATICS))
	{
		return EVASION_NONE;
	}

	if (self->client)
	{
		// Bounty hunters / mandos can't flip
		if (self->client->NPC_class == CLASS_BOBAFETT ||
			self->client->NPC_class == CLASS_MANDO)
		{
			return EVASION_NONE;
		}

		// No fancy dodges when raging
		if (self->client->ps.forceRageRecoveryTime > level.time ||
			(self->client->ps.forcePowersActive & (1 << FP_RAGE)))
		{
			return EVASION_NONE;
		}
	}

	// Wall-run flip off the wall if already wall-running
	if (self->client &&
		(self->client->ps.legsAnim == BOTH_WALL_RUN_LEFT ||
			self->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT))
	{
		vec3_t right = { 0 };
		const vec3_t fwdAngles = { 0, self->client->ps.viewangles[YAW], 0 };
		int anim = -1;

		AngleVectors(fwdAngles, nullptr, right, nullptr);

		const float animLength = PM_AnimLength(
			self->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(self->client->ps.legsAnim));

		if (self->client->ps.legsAnim == BOTH_WALL_RUN_LEFT && rightdot < 0.0f)
		{
			// running on a wall to the left, attack from the left
			if (animLength - self->client->ps.legsAnimTimer > 400 &&
				self->client->ps.legsAnimTimer > 400)
			{
				anim = BOTH_WALL_RUN_LEFT_FLIP;
			}
		}
		else if (self->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT && rightdot > 0.0f)
		{
			// running on a wall to the right, attack from the right
			if (animLength - self->client->ps.legsAnimTimer > 400 &&
				self->client->ps.legsAnimTimer > 400)
			{
				anim = BOTH_WALL_RUN_RIGHT_FLIP;
			}
		}

		if (anim != -1)
		{
			// flip off the wall
			if (anim == BOTH_WALL_RUN_LEFT_FLIP)
			{
				self->client->ps.velocity[0] *= 0.5f;
				self->client->ps.velocity[1] *= 0.5f;
				VectorMA(self->client->ps.velocity, 150.0f, right, self->client->ps.velocity);
			}
			else if (anim == BOTH_WALL_RUN_RIGHT_FLIP)
			{
				self->client->ps.velocity[0] *= 0.5f;
				self->client->ps.velocity[1] *= 0.5f;
				VectorMA(self->client->ps.velocity, -150.0f, right, self->client->ps.velocity);
			}

			int parts = SETANIM_LEGS;
			if (!self->client->ps.weaponTime)
			{
				parts = SETANIM_BOTH;
			}

			NPC_SetAnim(self, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			self->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
			G_AddEvent(self, EV_JUMP, 0);

			return EVASION_OTHER;
		}
	}
	// Cartwheels / wall-runs / wall-flips
	else if (self->client &&
		self->NPC && // needed for self->NPC->rank below
		self->client->NPC_class != CLASS_DESANN &&
		self->client->NPC_class != CLASS_VADER &&
		Q_irand(0, 1) &&
		!PM_InRoll(&self->client->ps) &&
		!PM_InKnockDown(&self->client->ps) &&
		!PM_SaberInSpecialAttack(self->client->ps.torsoAnim) &&
		(self->NPC->rank == RANK_CREWMAN || self->NPC->rank >= RANK_LT))
	{
		vec3_t fwd = { 0 }, right = { 0 }, traceto = { 0 };
		const vec3_t fwdAngles = { 0, self->client->ps.viewangles[YAW], 0 };
		const vec3_t maxs = { self->maxs[0], self->maxs[1], 24.0f };
		const vec3_t mins = { self->mins[0], self->mins[1], self->mins[2] + STEPSIZE };
		trace_t trace = { qfalse };

		AngleVectors(fwdAngles, fwd, right, nullptr);

		int parts = SETANIM_BOTH;
		int anim = 0;
		float speed = 0.0f;
		float check_dist = 0.0f;
		qboolean allow_cart_wheels = qtrue;

		if (self->client->ps.weapon == WP_SABER)
		{
			if (self->client->ps.saber[0].saberFlags & SFL_NO_CARTWHEELS)
			{
				allow_cart_wheels = qfalse;
			}
			else if (self->client->ps.dualSabers &&
				(self->client->ps.saber[1].saberFlags & SFL_NO_CARTWHEELS))
			{
				allow_cart_wheels = qfalse;
			}
		}
		if (self->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1 || self->NPC->stats.move < 4)
		{
			//can't do no-handed cartwheels without a bit of force jumping ability or teh moves
			allow_cart_wheels = qfalse;
		}

		if (PM_SaberInAttack(self->client->ps.saberMove) ||
			PM_SaberInStart(self->client->ps.saberMove))
		{
			parts = SETANIM_LEGS;
		}

		if (rightdot >= 0.0f)
		{
			if (Q_irand(0, 1))
			{
				anim = BOTH_ARIAL_LEFT;
			}
			else
			{
				anim = BOTH_CARTWHEEL_LEFT;
			}
			check_dist = -128.0f;
			speed = -200.0f;
		}
		else
		{
			if (Q_irand(0, 1))
			{
				anim = BOTH_ARIAL_RIGHT;
			}
			else
			{
				anim = BOTH_CARTWHEEL_RIGHT;
			}
			check_dist = 128.0f;
			speed = 200.0f;
		}

		// trace in the direction we want to go
		VectorMA(self->currentOrigin, check_dist, right, traceto);
		gi.trace(&trace, self->currentOrigin, mins, maxs, traceto, self->s.number,
			CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP,
			static_cast<EG2_Collision>(0), 0);

		if (trace.fraction >= 1.0f &&
			self->client->NPC_class == CLASS_ALORA &&
			allow_cart_wheels)
		{
			// clear ? do cartwheel/arial
			NPC_SetAnim(self, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			self->client->ps.weaponTime = self->client->ps.legsAnimTimer;

			vec3_t vec_out = { 0 }, jumpRt = { 0 };
			VectorCopy(self->client->ps.viewangles, vec_out);
			vec_out[PITCH] = vec_out[ROLL] = 0.0f;

			AngleVectors(vec_out, nullptr, jumpRt, nullptr);
			VectorScale(jumpRt, speed, self->client->ps.velocity);

			self->client->ps.forceJumpCharge = 0;
			self->client->ps.velocity[2] = 200.0f;
			self->client->ps.forceJumpZStart = self->currentOrigin[2];
			self->client->ps.pm_flags |= PMF_JUMPING;

			if (self->client->NPC_class == CLASS_BOBAFETT ||
				self->client->NPC_class == CLASS_MANDO ||
				(self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER))
			{
				G_AddEvent(self, EV_JUMP, 0);
			}
			else
			{
				if (self->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
				{
					G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
				}
				else
				{
					G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jump.mp3");
				}
			}

			return EVASION_CARTWHEEL;
		}

		if (!(trace.contents & CONTENTS_BOTCLIP))
		{
			// hit a wall, not a do-not-enter brush
			vec3_t ideal_normal = { 0 };
			VectorSubtract(self->currentOrigin, traceto, ideal_normal);
			VectorNormalize(ideal_normal);

			const gentity_t* traceEnt = &g_entities[trace.entityNum];
			if ((trace.entityNum < ENTITYNUM_WORLD && traceEnt && traceEnt->s.solid != SOLID_BMODEL) ||
				DotProduct(trace.plane.normal, ideal_normal) > 0.7f)
			{
				float best_check_dist = 0.0f;

				if (DotProduct(self->client->ps.velocity, fwd) < 200.0f)
				{
					// not running forward very fast
					if (trace.fraction * check_dist <= 32.0f)
					{
						best_check_dist = check_dist;
					}
					else
					{
						// too far from that wall, check the other side
						check_dist *= -1.0f;
						VectorMA(self->currentOrigin, check_dist, right, traceto);

						gi.trace(&trace, self->currentOrigin, mins, maxs, traceto, self->s.number,
							CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP,
							static_cast<EG2_Collision>(0), 0);

						if (trace.fraction * check_dist <= 32.0f)
						{
							best_check_dist = check_dist;
						}
						else
						{
							// neither side has a wall within 32
							return EVASION_NONE;
						}
					}
				}

				// Try wall run
				if (best_check_dist != 0.0f)
				{
					qboolean allow_wall_runs = qtrue;

					if (self->client->ps.weapon == WP_SABER)
					{
						if (self->client->ps.saber[0].saberFlags & SFL_NO_WALL_RUNS)
						{
							allow_wall_runs = qfalse;
						}
						else if (self->client->ps.dualSabers &&
							(self->client->ps.saber[1].saberFlags & SFL_NO_WALL_RUNS))
						{
							allow_wall_runs = qfalse;
						}
					}

					if (allow_wall_runs)
					{
						if (best_check_dist > 0.0f)
						{
							anim = BOTH_WALL_RUN_RIGHT;
						}
						else
						{
							anim = BOTH_WALL_RUN_LEFT;
						}

						self->client->ps.velocity[2] = forceJumpStrength[FORCE_LEVEL_2] / 2.25f;

						int set_anim_parts = SETANIM_LEGS;
						if (!self->client->ps.weaponTime)
						{
							set_anim_parts = SETANIM_BOTH;
						}

						NPC_SetAnim(self, set_anim_parts, anim,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

						self->client->ps.forceJumpZStart = self->currentOrigin[2];
						self->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

						if (self->client->NPC_class == CLASS_BOBAFETT ||
							self->client->NPC_class == CLASS_MANDO ||
							(self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER))
						{
							G_AddEvent(self, EV_JUMP, 0);
						}
						else
						{
							if (self->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
							{
								G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
							}
							else
							{
								G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jump.mp3");
							}
						}

						return EVASION_OTHER;
					}
				}
			}
		}
	}

	return EVASION_NONE;
}

int Jedi_ReCalcParryTime(const gentity_t* self, const evasionType_t evasion_type)
{
	if (!self->client)
	{
		return 0;
	}
	if (!self->s.number)
	{
		//player blocks how he wants
	}
	else if (self->NPC)
	{
		int base_time = 0;

		if (evasion_type == EVASION_DODGE)
		{
			base_time = self->client->ps.torsoAnimTimer;
		}
		else if (evasion_type == EVASION_CARTWHEEL)
		{
			base_time = self->client->ps.torsoAnimTimer;
		}
		else if (self->client->ps.saberInFlight)
		{
			base_time = Q_irand(1, 3) * 50;
		}
		else
		{
			if (true)
			{
				switch (g_spskill->integer)
				{
				case 0:
					base_time = 400;
					break;
				case 1:
					base_time = 200;
					break;
				case 2:
				default:
					base_time = 100;
					break;
				}
			}

			if (g_saberAIDefend && g_saberAIDefend->integer)
			{// g_saberAIDefend: re-think the parry in 1 - 2 times the skill base (100 - 200 ms at skill 2) instead of
			 // +400 - 800 ms, so the NPC can meet a fast chain of swings and the attacker's fatigue does the work (2026-11-09)
				base_time += Q_irand(0, base_time);
			}
			else
			{
				base_time += 400 * Q_irand(1, 2);
			}

			if (evasion_type == EVASION_DUCK || evasion_type == EVASION_DUCK_PARRY)
			{
				base_time += 250; //300;//100;
			}
			else if (evasion_type == EVASION_JUMP || evasion_type == EVASION_JUMP_PARRY)
			{
				base_time += 400; //500;//50;
			}
			else if (evasion_type == EVASION_OTHER)
			{
				base_time += 50; //100;
			}
			else if (evasion_type == EVASION_FJUMP)
			{
				base_time += 300; //400;//100;
			}
		}

		return base_time;
	}
	return 0;
}

qboolean Jedi_SaberBusy(const gentity_t* self)
{
	if (self->client->ps.torsoAnimTimer > 300
		&& (PM_SaberInAttack(self->client->ps.saberMove) && self->client->ps.saberAnimLevel == SS_STRONG
			|| PM_SpinningSaberAnim(self->client->ps.torsoAnim)
			|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
			|| PM_SaberInBrokenParry(self->client->ps.saberMove)
			|| PM_FlippingAnim(self->client->ps.torsoAnim)
			|| PM_RollingAnim(self->client->ps.torsoAnim)))
	{
		//my saber is not in a parrying position
		return qtrue;
	}
	return qfalse;
}

static qboolean Jedi_InNoAIAnim(const gentity_t* self)
{
	if (!self || !self->client)
	{
		//wtf???
		return qtrue;
	}

	if (NPCInfo->rank >= RANK_COMMANDER)
	{
		//boss-level guys can multitask, the rest need to chill out during special moves
		return qfalse;
	}

	if (PM_KickingAnim(NPC->client->ps.legsAnim)
		|| PM_StabDownAnim(NPC->client->ps.legsAnim)
		|| PM_InAirKickingAnim(NPC->client->ps.legsAnim)
		|| PM_InRollIgnoreTimer(&NPC->client->ps)
		|| PM_SaberInKata(static_cast<saberMoveName_t>(NPC->client->ps.saberMove))
		|| PM_SuperBreakWinAnim(NPC->client->ps.torsoAnim)
		|| PM_SuperBreakLoseAnim(NPC->client->ps.torsoAnim))
	{
		return qtrue;
	}

	switch (self->client->ps.legsAnim)
	{
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FLIP_F:
	case BOTH_FLIP_B:
	case BOTH_FLIP_L:
	case BOTH_FLIP_R:
	case BOTH_DODGE_FL:
	case BOTH_DODGE_FR:
	case BOTH_DODGE_BL:
	case BOTH_DODGE_BR:
	case BOTH_DODGE_L:
	case BOTH_DODGE_R:
	case BOTH_DODGE_HOLD_FL:
	case BOTH_DODGE_HOLD_FR:
	case BOTH_DODGE_HOLD_BL:
	case BOTH_DODGE_HOLD_BR:
	case BOTH_DODGE_HOLD_L:
	case BOTH_DODGE_HOLD_R:
	case BOTH_FORCEWALLRUNFLIP_START:
	case BOTH_JUMPATTACK6:
	case BOTH_JUMPATTACK7:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_ROLL_STAB:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK6_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SLAP_R:
	case BOTH_SLAP_L:
	case BOTH_DASH_L:
	case BOTH_DASH_R:
	case BOTH_SMACK_R:
	case BOTH_SMACK_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void Jedi_CheckJumpEvasionSafety(usercmd_t* cmd, const evasionType_t evasion_type)
{
	if (evasion_type != EVASION_OTHER //not a FlipEvasion, which does it's own safety checks
		&& NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		//on terra firma right now
		if (NPC->client->ps.velocity[2] > 0
			|| NPC->client->ps.forceJumpCharge
			|| cmd->upmove > 0)
		{
			//going to jump
			if (!NAV_MoveDirSafe(NPC, cmd, NPC->client->ps.speed * 10.0f))
			{
				//we can't jump in the dir we're pushing in
				//cancel the evasion
				NPC->client->ps.velocity[2] = NPC->client->ps.forceJumpCharge = 0;
				cmd->upmove = 0;
				if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
				{
					Com_Printf(S_COLOR_RED"jump not safe, cancelling!");
				}
			}
			else if (NPC->client->ps.velocity[0] || NPC->client->ps.velocity[1])
			{
				//sliding
				vec3_t jump_dir = { 0 };
				const float jump_dist = VectorNormalize2(NPC->client->ps.velocity, jump_dir);
				if (!NAV_DirSafe(NPC, jump_dir, jump_dist))
				{
					//this jump combined with our momentum would send us into a do not enter brush, so cancel it
					//cancel the evasion
					NPC->client->ps.velocity[2] = NPC->client->ps.forceJumpCharge = 0;
					cmd->upmove = 0;
					if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
					{
						Com_Printf(S_COLOR_RED"jump not safe, cancelling!\n");
					}
				}
			}
			if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
			{
				Com_Printf(S_COLOR_GREEN"jump checked, is safe\n");
			}
		}
	}
}

/*
-------------------------
Jedi_SaberBlock

Pick proper block anim

FIXME: Based on difficulty level/enemy saber combat skill, make this decision-making more/less effective

NOTE: always blocking projectiles in this func!

-------------------------
*/

extern qboolean G_FindClosestPointOnLineSegment(const vec3_t start, const vec3_t end, const vec3_t from, vec3_t result);

// ============================
// SECTION 1 — Setup & Early Outs
// ============================
evasionType_t jedi_saber_block_go(gentity_t* self, usercmd_t* cmd, vec3_t p_hitloc, vec3_t phit_dir,
	const gentity_t* incoming, float dist = 0.0f)
{
	vec3_t hitloc = { 0 }, hitdir = { 0 }, diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	int duck_chance = 0;
	int dodge_anim = -1;
	qboolean saber_busy = qfalse;
	evasionType_t evasion_type = EVASION_NONE;

	if (!self || !self->client)
	{
		return EVASION_NONE;
	}

	if (PM_LockedAnim(self->client->ps.torsoAnim)
		&& self->client->ps.torsoAnimTimer)
	{
		//Never interrupt these...
		return EVASION_NONE;
	}
	if (PM_InSpecialJump(self->client->ps.legsAnim)
		&& PM_SaberInSpecialAttack(self->client->ps.torsoAnim))
	{
		return EVASION_NONE;
	}

	if (Jedi_InNoAIAnim(self))
	{
		return EVASION_NONE;
	}

	if (!incoming)
	{
		VectorCopy(p_hitloc, hitloc);
		VectorCopy(phit_dir, hitdir);

		if (self->client->ps.saberInFlight)
		{
			//DOH!  do non-saber evasion!
			saber_busy = qtrue;
		}
		else
		{
			saber_busy = Jedi_SaberBusy(self);
		}
	}
	else
	{
		if (incoming->s.weapon == WP_SABER)
		{
			//flying lightsaber, face it!
		}
		VectorCopy(incoming->currentOrigin, hitloc);
		VectorNormalize2(incoming->s.pos.trDelta, hitdir);
	}

	VectorSubtract(hitloc, self->client->renderInfo.eyePoint, diff);
	diff[2] = 0;
	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, nullptr, right, nullptr);

	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - self->client->renderInfo.eyePoint[2];

	qboolean do_dodge = qfalse;
	qboolean always_dodge_or_roll = qfalse;
	qboolean npc_can_dodge = qfalse;

	if (self->client->NPC_class == CLASS_BOBAFETT
		|| self->client->NPC_class == CLASS_MANDO)
	{
		return EVASION_NONE;
	}
	else
	{
		if ((self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER))
		{
			saber_busy = qtrue;
			always_dodge_or_roll = qtrue;
		}

		//see if we can dodge if need-be
		if (((dist > 16 && (Q_irand(0, 2) || saber_busy))
			|| self->client->ps.saberInFlight
			|| !self->client->ps.SaberActive()
			|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)))
		{
			//either it will miss by a bit (and 25% chance) OR our saber is not in-hand OR saber is off

			if (self->NPC && (self->NPC->rank == RANK_CREWMAN || self->NPC->rank >= RANK_LT_JG))
			{
				//acrobat or fencer or above
				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && //on the ground
					!(self->client->ps.pm_flags & PMF_DUCKED) && cmd->upmove >= 0 && TIMER_Done(self, "duck")
					//not ducking
					&& !PM_InRoll(&self->client->ps) //not rolling
					&& !PM_InKnockDown(&self->client->ps) //not knocked down
					&& (self->client->ps.saberInFlight
						|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
						|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
						|| (!PM_SaberInAttack(self->client->ps.saberMove) //not attacking
							&& !PM_SaberInStart(self->client->ps.saberMove) //not starting an attack
							&& !PM_SpinningSaberAnim(self->client->ps.torsoAnim) //not in a saber spin
							&& !PM_SaberInSpecialAttack(self->client->ps.torsoAnim)))) //not in a special attack
				{
					//need to check all these because it overrides both torso and legs with the dodge
					do_dodge = qtrue;
				}
			}
		}
	}

	if ((self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
		|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
		|| self->client->NPC_class == CLASS_BOBAFETT
		|| self->client->NPC_class == CLASS_MANDO
		|| (self->s.weapon == WP_SABER && !self->client->ps.SaberActive())
		|| (self->s.weapon == WP_SABER && self->client->ps.saberInFlight))
	{
		npc_can_dodge = qtrue;
	}

	// ============================
	// SECTION 2 — Upper-Tier Evasion Logic (Enhanced Blocking Version)
	// ============================

	qboolean do_roll = qfalse;

	// Reduce roll frequency dramatically
	if ((self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO //boba fett
		|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER) //non-saber reborn (cultist)
		|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER))
		&& !Q_irand(0, 5))
	{
		do_roll = qtrue;
	}

	// Cinematic + aggressive: bias away from dodge unless truly needed
	/*if (Jedi_ShouldDodge(self, saber_busy))
	{
		do_dodge = qtrue;
	}*/

	// Figure out what quadrant the block was in.
	if (d_JediAI->integer || g_DebugSaberCombat->integer)
	{
		gi.Printf("(%d) evading attack from height %4.2f, zdiff: %4.2f, rightdot: %4.2f\n", level.time,
			hitloc[2] - self->absmin[2], zdiff, rightdot);
	}

	if (zdiff >= -5)
	{
		if (incoming || !saber_busy || always_dodge_or_roll)
		{
			// ============================
			// RIGHT-SIDE ATTACK
			// ============================
			if (rightdot > 12 || (rightdot > 3 && zdiff < 5)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// Prefer blocking over dodging
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;
				}
				else
				{
					// Saber is in flight ? try dash evasion
					if (self->client->ps.saberInFlight)
					{
						if (wp_saber_Off_Dash_Evasion(self, hitloc))
						{
							evasion_type = EVASION_DASH;
							return EVASION_DASH;
						}
					}

					// fallback dodge only if absolutely needed
					if (do_dodge && Q_irand(0, 3) && npc_can_dodge)
					{
						dodge_anim = BOTH_DODGE_L;
						evasion_type = EVASION_DODGE;
					}
				}

				// small duck chance preserved
				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !NPC_IsOversized(self))
				{
					if (zdiff > 5)
					{
						TIMER_Start(self, "duck", Q_irand(500, 1500));
						evasion_type = EVASION_DUCK_PARRY;
					}
					else
					{
						duck_chance = 4; // slightly reduced
					}
				}

				if (d_JediAI->integer || g_DebugSaberCombat->integer)
				{
					gi.Printf("UR block\n");
				}
			}

			// ============================
			// LEFT-SIDE ATTACK
			// ============================
			else if (rightdot < -12 || (rightdot < -3 && zdiff < 5)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// Prefer blocking
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;
				}
				else
				{
					// Saber is in flight ? try dash evasion
					if (self->client->ps.saberInFlight)
					{
						if (wp_saber_Off_Dash_Evasion(self, hitloc))
						{
							evasion_type = EVASION_DASH;
							return EVASION_DASH;
						}
					}

					if (do_dodge && Q_irand(0, 3) && npc_can_dodge)
					{
						dodge_anim = BOTH_DODGE_R;
						evasion_type = EVASION_DODGE;
					}
				}

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !NPC_IsOversized(self))
				{
					if (zdiff > 5)
					{
						TIMER_Start(self, "duck", Q_irand(500, 1500));
						evasion_type = EVASION_DUCK_PARRY;
					}
					else
					{
						duck_chance = 4;
					}
				}

				if (d_JediAI->integer || g_DebugSaberCombat->integer)
				{
					gi.Printf("UL block\n");
				}
			}

			// ============================
			// FRONT / OVERHEAD ATTACK
			// ============================
			else
			{
				// Strong preference for parry
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;
				}
				else
				{
					// Saber is in flight ? try dash evasion
					if (self->client->ps.saberInFlight)
					{
						if (wp_saber_Off_Dash_Evasion(self, hitloc))
						{
							evasion_type = EVASION_DASH;
							return EVASION_DASH;
						}
					}

					// fallback roll (20% chance)
					if (NPCInfo->stats.evasion >= 3 && Q_irand(0, 4) == 0)
					{
						dodge_anim = BOTH_ROLL_B;
						self->client->pers.cmd.forwardmove = -127;
						G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
						evasion_type = EVASION_DODGE;
					}
				}

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					duck_chance = 3; // reduced
				}

				if (d_JediAI->integer || g_DebugSaberCombat->integer)
				{
					gi.Printf("TOP block\n");
				}
			}
		}
	}
	// ============================
	// SECTION 3 — Mid-Tier Evasion Logic (Cinematic Jedi Master)
	// ============================

	else if (zdiff > -22)
	{
		// --------------------------------
		// Slightly low attack ? possible duck
		// --------------------------------
		if (zdiff < -10)
		{
			if (!NPC_IsOversized(self))
			{
				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					TIMER_Start(self, "duck", Q_irand(500, 1500));
					evasion_type = EVASION_DUCK;

					if (d_JediAI->integer || g_DebugSaberCombat->integer)
					{
						gi.Printf("[BLOCK] Mid Low Duck\n");
					}
				}
			}
		}

		// --------------------------------
		// Determine dodge allowance based on skill level
		// --------------------------------
		int mode = g_spskill->integer;
		qboolean allowDodge = qtrue;

		switch (mode)
		{
		case 0: // vanilla
			allowDodge = (Q_irand(0, 10) == 0) ? qtrue : qfalse;  // ~9% chance to dodge
			break;

		case 1: // strong blocker
			allowDodge = (Q_irand(0, 4) == 0) ? qtrue : qfalse;   // 20% chance to dodge
			break;

		case 2: // Jedi Master
			allowDodge = qtrue;
			break;
		}

		// --------------------------------
		// Can we dodge or parry?
		// --------------------------------
		if (incoming || !saber_busy || always_dodge_or_roll)
		{
			// ============================
		 // MID — RIGHT-SIDE ATTACK
		 // ============================
			if (rightdot > 8 || (rightdot > 3 && zdiff < -11)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// 1. Prefer parry
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI->integer || g_DebugSaberCombat->integer)
					{
						gi.Printf("[BLOCK] Mid Right Parry\n");
					}
				}
				// 2. Saber in flight ? dash immediately
				else if (self->client->ps.saberInFlight)
				{
					if (wp_saber_Off_Dash_Evasion(self, hitloc))
					{
						evasion_type = EVASION_DASH;
						return EVASION_DASH;
					}
				}
				// 3. Dodge
				else if (do_dodge && allowDodge && npc_can_dodge)
				{
					dodge_anim = BOTH_DODGE_L;
					evasion_type = EVASION_DODGE;

					if (d_JediAI->integer)
					{
						gi.Printf("[DODGE] Mid Right Emergency Dodge Left\n");
					}
				}
				// 4. Roll
				else if (NPCInfo->stats.evasion >= 3 && allowDodge)
				{
					dodge_anim = BOTH_ROLL_L;
					self->client->pers.cmd.rightmove = -127;
					G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
					evasion_type = EVASION_DODGE;

					if (d_JediAI->integer)
					{
						gi.Printf("[ROLL] Mid Right Emergency Roll Left\n");
					}
				}
			}

			// ============================
			// MID — LEFT-SIDE ATTACK
			// ============================
			else if (rightdot < -8 || (rightdot < -3 && zdiff < -11)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI->integer || g_DebugSaberCombat->integer)
					{
						gi.Printf("[BLOCK] Mid Left Parry\n");
					}
				}
				// 2. Saber in flight ? dash immediately
				else if (self->client->ps.saberInFlight)
				{
					if (wp_saber_Off_Dash_Evasion(self, hitloc))
					{
						evasion_type = EVASION_DASH;
						return EVASION_DASH;
					}
				}
				else if (do_dodge && allowDodge && npc_can_dodge)
				{
					dodge_anim = BOTH_DODGE_R;
					evasion_type = EVASION_DODGE;

					if (d_JediAI->integer)
					{
						gi.Printf("[DODGE] Mid Left Emergency Dodge Right\n");
					}
				}
				else if (NPCInfo->stats.evasion >= 3 && allowDodge)
				{
					dodge_anim = BOTH_ROLL_R;
					self->client->pers.cmd.rightmove = 127;
					G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
					evasion_type = EVASION_DODGE;

					if (d_JediAI->integer)
					{
						gi.Printf("[ROLL] Mid Left Emergency Roll Right\n");
					}
				}
			}

			// ============================
			// MID — FRONT / OVERHEAD ATTACK
			// ============================
			else
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI->integer || g_DebugSaberCombat->integer)
					{
						gi.Printf("[BLOCK] Mid Front Parry\n");
					}
				}
				// 2. Saber in flight ? dash immediately
				else if (self->client->ps.saberInFlight)
				{
					if (wp_saber_Off_Dash_Evasion(self, hitloc))
					{
						evasion_type = EVASION_DASH;
						return EVASION_DASH;
					}
				}
				else if (NPCInfo->stats.evasion >= 3 && allowDodge)
				{
					dodge_anim = BOTH_ROLL_B;
					self->client->pers.cmd.forwardmove = -127;
					G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
					evasion_type = EVASION_DODGE;

					if (d_JediAI->integer)
					{
						gi.Printf("[ROLL] Mid Front Emergency Roll Back\n");
					}
				}
			}
		}
	}// ============================
	 // SECTION 4 — Low / Very-Low Evasion Logic (Cinematic Jedi Master)
	 // ============================

	else
	{
		// --------------------------------
		// Determine dodge allowance based on skill level
		// --------------------------------
		int mode = g_spskill->integer;
		qboolean allowDodge = qtrue;

		switch (mode)
		{
		case 0: // vanilla
			allowDodge = (Q_irand(0, 10) == 0) ? qtrue : qfalse; // ~9% chance to dodge
			break;

		case 1: // strong blocker
			allowDodge = (Q_irand(0, 4) == 0) ? qtrue : qfalse;   // 20% chance to dodge
			break;

		case 2: // Jedi Master
			allowDodge = qtrue;
			break;
		}

		// --------------------------------
		// Very low attacks or saber busy ? jump or parry
		// --------------------------------
		if (saber_busy || (zdiff < -36 && (zdiff < -44 || !Q_irand(0, 2))))
		{
			// If airborne ? duck to lift legs
			if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				TIMER_Start(self, "duck", Q_irand(500, 1500));
				evasion_type = EVASION_DUCK;

				if ((incoming && self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
					|| !saber_busy)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_DUCK_PARRY;

					if (d_JediAI->integer || g_DebugSaberCombat->integer)
					{
						gi.Printf("[BLOCK] Low Air Duck-Parry\n");
					}
				}
			}
			else
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI->integer || g_DebugSaberCombat->integer)
					{
						gi.Printf("[BLOCK] Low Parry\n");
					}
				}
				else if (NPCInfo->stats.evasion >= 3 && allowDodge)
				{
					// Emergency roll if saber cannot block
					if (rightdot > 0)
					{
						dodge_anim = BOTH_ROLL_L;
						self->client->pers.cmd.rightmove = -127;
						G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
						evasion_type = EVASION_DODGE;

						if (d_JediAI->integer)
						{
							gi.Printf("[ROLL] Low Emergency Roll Left\n");
						}
					}
					else
					{
						dodge_anim = BOTH_ROLL_R;
						self->client->pers.cmd.rightmove = 127;
						G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
						evasion_type = EVASION_DODGE;

						if (d_JediAI->integer)
						{
							gi.Printf("[ROLL] Low Emergency Roll Right\n");
						}
					}
				}

				// Flip evasions (rare cinematic flips)
				if ((evasion_type = jedi_check_flip_evasions(self, rightdot)) != EVASION_NONE)
				{
					if (d_slowmodeath->integer > 5 && self->enemy && !self->enemy->s.number)
					{
						G_StartMatrixEffect(self);
					}

					if (d_JediAI->integer)
					{
						gi.Printf("[DODGE] Low Flip Evasion\n");
					}
				}
				else if ((incoming && self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
					|| !saber_busy)
				{
					// fallback parry
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI->integer || g_DebugSaberCombat->integer)
					{
						if (rightdot >= 0)
						{
							gi.Printf("[BLOCK] Low Right Parry\n");
						}
						else
						{
							gi.Printf("[BLOCK] Low Left Parry\n");
						}
					}
				}
				else
				{
					// fallback roll if saber cannot block
					if (NPCInfo->stats.evasion >= 3 && allowDodge)
					{
						if (rightdot > 0)
						{
							dodge_anim = BOTH_ROLL_L;
							self->client->pers.cmd.rightmove = -127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (d_JediAI->integer)
							{
								gi.Printf("[ROLL] Low Fallback Roll Left\n");
							}
						}
						else
						{
							dodge_anim = BOTH_ROLL_R;
							self->client->pers.cmd.rightmove = 127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (d_JediAI->integer)
							{
								gi.Printf("[ROLL] Low Fallback Roll Right\n");
							}
						}
					}
				}
			}
		}
		else
		{
			// --------------------------------
			// Normal low parry (preferred)
			// --------------------------------
			if ((incoming && self->s.weapon == WP_SABER && self->client->ps.SaberActive()
				&& !self->client->ps.saberInFlight)
				|| !saber_busy)
			{
				wp_saber_block_check_random(self, hitloc);
				evasion_type = EVASION_PARRY;

				if (d_JediAI->integer || g_DebugSaberCombat->integer)
				{
					if (rightdot >= 0)
					{
						gi.Printf("[BLOCK] Low Right Parry\n");
					}
					else
					{
						gi.Printf("[BLOCK] Low Left Parry\n");
					}
				}

				// Thrown saber case
				if (incoming && incoming->s.weapon == WP_SABER)
				{
					if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
						&& !self->client->ps.saberInFlight)
					{
						wp_saber_block_check_random(self, hitloc);
						evasion_type = EVASION_PARRY;

						if (d_JediAI->integer)
						{
							gi.Printf("[BLOCK] Low Thrown Saber Parry\n");
						}
					}
					else if (NPCInfo->stats.evasion >= 3 && allowDodge)
					{
						if (rightdot > 0)
						{
							dodge_anim = BOTH_ROLL_L;
							self->client->pers.cmd.rightmove = -127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (d_JediAI->integer)
							{
								gi.Printf("[ROLL] Low Thrown Saber Roll Left\n");
							}
						}
						else
						{
							dodge_anim = BOTH_ROLL_R;
							self->client->pers.cmd.rightmove = 127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (d_JediAI->integer)
							{
								gi.Printf("[ROLL] Low Thrown Saber Roll Right\n");
							}
						}
					}
				}
			}
		}
	}

	// ============================
	// SECTION 5 — Finalization & Post-Evasion Handling
	// ============================

	if (evasion_type == EVASION_NONE)
	{
		return EVASION_NONE;
	}

	// ======================================================================
	// see if it's okay to jump
	// ======================================================================
	Jedi_CheckJumpEvasionSafety(cmd, evasion_type);

	// ======================================================================
	// stop taunting / gripping / draining
	// ======================================================================
	TIMER_Set(self, "taunting", 0);

	// stop gripping
	TIMER_Set(self, "grasping", -level.time);
	WP_ForcePowerStop(self, FP_GRASP);

	TIMER_Set(self, "gripping", -level.time);
	WP_ForcePowerStop(self, FP_GRIP);

	// stop draining
	TIMER_Set(self, "draining", -level.time);
	WP_ForcePowerStop(self, FP_DRAIN);

	// ======================================================================
	// dodge animation handling
	// ======================================================================
	if (dodge_anim != -1)
	{
		// dodged
		evasion_type = EVASION_DODGE;

		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		self->client->ps.weaponTime = self->client->ps.torsoAnimTimer;

		// force them to stop moving in this case
		self->client->ps.pm_time = self->client->ps.torsoAnimTimer;

		// dodged, not block
		self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;

		if (d_slowmodeath->integer > 5 && self->enemy && !self->enemy->s.number)
		{
			G_StartMatrixEffect(self);
		}
	}
	else
	{
		// ==================================================================
		// duck chance
		// ==================================================================
		if (duck_chance)
		{
			if (!Q_irand(0, duck_chance))
			{
				TIMER_Start(self, "duck", Q_irand(500, 1500));

				if (evasion_type == EVASION_PARRY)
				{
					evasion_type = EVASION_DUCK_PARRY;
				}
				else
				{
					evasion_type = EVASION_DUCK;
				}
			}
		}

		// ==================================================================
		// incoming projectile / saber block timing
		// ==================================================================
		if (incoming)
		{
			self->client->ps.saberBlocked =
				WP_MissileBlockForBlock(self->client->ps.saberBlocked);

			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}

	// ======================================================================
	// recalc parry timing
	// ======================================================================
	const int parry_re_calc_time = Jedi_ReCalcParryTime(self, evasion_type);

	if (self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE]
		< level.time + parry_re_calc_time)
	{
		self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] =
			level.time + parry_re_calc_time;
	}

	return evasion_type;
}

static evasionType_t Jedi_CheckEvadeSpecialAttacks()
{
	if (!NPC
		|| !NPC->client)
	{
		return EVASION_NONE;
	}

	if (!NPC->enemy
		|| NPC->enemy->health <= 0
		|| !NPC->enemy->client)
	{
		//don't keep blocking him once he's dead (or if not a client)
		return EVASION_NONE;
	}

	if (NPC->enemy->s.number >= MAX_CLIENTS)
	{
		//only do these against player
		return EVASION_NONE;
	}

	if (NPC->health <= 10)
	{
		//only do these against player
		return EVASION_NONE;
	}

	if (!TIMER_Done(NPC, "specialEvasion"))
	{
		//still evading from last time
		return EVASION_NONE;
	}

	if ((NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6 || NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6_GRIEV)
		|| NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK7
		|| NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACKGRIEVOUS)
	{
		//back away from these
		if (NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(NPC)
			|| NPC->client->NPC_class == CLASS_SHADOWTROOPER
			|| NPC->client->NPC_class == CLASS_ALORA
			|| Q_irand(0, NPCInfo->rank) > RANK_LT_JG)
		{
			//see if we should back off
			if (InFront(NPC->currentOrigin, NPC->enemy->currentOrigin, NPC->enemy->currentAngles))
			{
				//facing me
				float min_safe_dist_sq = NPC->maxs[0] * 1.5f + NPC->enemy->maxs[0] * 1.5f + NPC->enemy->client->ps.
					SaberLength() + 24.0f;
				min_safe_dist_sq *= min_safe_dist_sq;
				if (DistanceSquared(NPC->currentOrigin, NPC->enemy->currentOrigin) < min_safe_dist_sq)
				{
					//back off!
					Jedi_StartBackOff();
					return EVASION_OTHER;
				}
			}
		}
	}
	else
	{
		//check some other attacks?
		//check roll-stab
		if (NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_STAB
			|| (NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F
				|| NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F1 ||
				NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F2) && (NPC->enemy->client->pers.lastCommand.buttons &
					BUTTON_ATTACK || NPC->enemy->client->ps.pm_flags & PMF_ATTACK_HELD))
		{
			//either already in a roll-stab or may go into one
			if (NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(NPC)
				|| NPC->client->NPC_class == CLASS_SHADOWTROOPER
				|| NPC->client->NPC_class == CLASS_ALORA
				|| Q_irand(-3, NPCInfo->rank) > RANK_LT_JG)
			{
				//see if we should evade
				vec3_t yawOnlyAngles = { 0, NPC->enemy->currentAngles[YAW], 0 };
				if (InFront(NPC->currentOrigin, NPC->enemy->currentOrigin, yawOnlyAngles, 0.25f))
				{
					//facing me
					float min_safe_dist_sq = NPC->maxs[0] * 1.5f + NPC->enemy->maxs[0] * 1.5f + NPC->enemy->client->ps.
						SaberLength() + 24.0f;
					min_safe_dist_sq *= min_safe_dist_sq;
					const float dist_sq = DistanceSquared(NPC->currentOrigin, NPC->enemy->currentOrigin);
					if (dist_sq < min_safe_dist_sq)
					{
						//evade!
						auto do_jump = static_cast<qboolean>(NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_STAB ||
							dist_sq
							< 3000.0f); //not much time left, just jump!
						if (NPCInfo->scriptFlags & SCF_NO_ACROBATICS
							|| !do_jump)
						{
							//roll?
							vec3_t enemy_right = { 0 }, dir2_me = { 0 };

							AngleVectors(yawOnlyAngles, nullptr, enemy_right, nullptr);
							VectorSubtract(NPC->currentOrigin, NPC->enemy->currentOrigin, dir2_me);
							VectorNormalize(dir2_me);
							const float dot = DotProduct(enemy_right, dir2_me);

							ucmd.forwardmove = 0;
							TIMER_Start(NPC, "duck", Q_irand(500, 1500));
							ucmd.upmove = -127;
							//NOTE: this *assumes* I'm facing him!
							if (dot > 0)
							{
								//I'm to his right
								if (!NPC_MoveDirClear(0, -127, qfalse))
								{
									//fuck, jump instead
									do_jump = qtrue;
								}
								else
								{
									TIMER_Start(NPC, "strafeLeft", Q_irand(500, 1500));
									TIMER_Set(NPC, "strafeRight", 0);
									ucmd.rightmove = -127;
									if (d_JediAI->integer || d_combatinfo->integer)
									{
										Com_Printf("%s rolling left from roll-stab!\n", NPC->NPC_type);
									}
									if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
									{
										//fuck it, just force it
										NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_ROLL_L,
											SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										G_AddEvent(NPC, EV_ROLL, 0);
										NPC->client->ps.saberMove = LS_NONE;
									}
								}
							}
							else
							{
								//I'm to his left
								if (!NPC_MoveDirClear(0, 127, qfalse))
								{
									//fuck, jump instead
									do_jump = qtrue;
								}
								else
								{
									TIMER_Start(NPC, "strafeRight", Q_irand(500, 1500));
									TIMER_Set(NPC, "strafeLeft", 0);
									ucmd.rightmove = 127;
									if (d_JediAI->integer || d_combatinfo->integer)
									{
										Com_Printf("%s rolling right from roll-stab!\n", NPC->NPC_type);
									}
									if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
									{
										//fuck it, just force it
										NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_ROLL_R,
											SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										G_AddEvent(NPC, EV_ROLL, 0);
										NPC->client->ps.saberMove = LS_NONE;
									}
								}
							}
							if (!do_jump)
							{
								TIMER_Set(NPC, "specialEvasion", 3000);
								return EVASION_DUCK;
							}
						}
						//didn't roll, do jump
						if (NPC->s.weapon != WP_SABER
							|| NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER
							|| NPC->client->NPC_class == CLASS_SHADOWTROOPER
							|| NPC->client->NPC_class == CLASS_ALORA
							|| Q_irand(-3, NPCInfo->rank) > RANK_CREWMAN)
						{
							//superjump
							NPC->client->ps.forceJumpCharge = 320; //FIXME: calc this intelligently
							if (Q_irand(0, 2))
							{
								//make it a backflip
								ucmd.forwardmove = -127;
								TIMER_Set(NPC, "roamTime", -level.time);
								TIMER_Set(NPC, "strafeLeft", -level.time);
								TIMER_Set(NPC, "strafeRight", -level.time);
								TIMER_Set(NPC, "walking", -level.time);
								TIMER_Set(NPC, "moveforward", -level.time);
								TIMER_Set(NPC, "movenone", -level.time);
								TIMER_Set(NPC, "moveright", -level.time);
								TIMER_Set(NPC, "moveleft", -level.time);
								TIMER_Set(NPC, "movecenter", -level.time);
								TIMER_Set(NPC, "moveback", Q_irand(500, 1000));
								if (d_JediAI->integer || d_combatinfo->integer)
								{
									Com_Printf("%s backflipping from roll-stab!\n", NPC->NPC_type);
								}
							}
							else
							{
								if (d_JediAI->integer || d_combatinfo->integer)
								{
									Com_Printf("%s force-jumping over roll-stab!\n", NPC->NPC_type);
								}
							}
							TIMER_Set(NPC, "specialEvasion", 3000);
							return EVASION_FJUMP;
						}
						//normal jump
						ucmd.upmove = 127;
						if (d_JediAI->integer || d_combatinfo->integer)
						{
							Com_Printf("%s jumping over roll-stab!\n", NPC->NPC_type);
						}
						TIMER_Set(NPC, "specialEvasion", 2000);
						return EVASION_JUMP;
					}
				}
			}
		}
	}
	return EVASION_NONE;
}

extern int WPDEBUG_SaberColor(saber_colors_t saber_color);

static qboolean Jedi_SaberBlock()
{
	vec3_t hitloc = { 0 }, saber_tip_old = { 0 }, saber_tip = { 0 }, top = { 0 }, bottom = { 0 }, axis_point = { 0 }, saber_point = { 0 }, dir = { 0 };
	vec3_t point_dir = { 0 }, base_dir = { 0 }, tip_dir = { 0 };
	constexpr vec3_t saber_maxs = { 4, 4, 4 };
	constexpr vec3_t saber_mins = { -4, -4, -4 };
	float base_dir_perc = 0.0f;
	float dist = 0.0f, best_dist = Q3_INFINITE;
	int closest_saber_num = 0, closest_blade_num = 0;

	if (!TIMER_Done(NPC, "parryReCalcTime"))
	{
		//can't do our own re-think of which parry to use yet
		return qfalse;
	}

	if (NPC->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] > level.time)
	{
		//can't move the saber to another position yet
		return qfalse;
	}

	if (NPC->enemy->health <= 0 || !NPC->enemy->client)
	{
		//don't keep blocking him once he's dead (or if not a client)
		return qfalse;
	}

	for (int saber_num = 0; saber_num < MAX_SABERS; saber_num++)
	{
		for (int bladeNum = 0; bladeNum < NPC->enemy->client->ps.saber[saber_num].numBlades; bladeNum++)
		{
			if (NPC->enemy->client->ps.saber[saber_num].type != SABER_NONE
				&& NPC->enemy->client->ps.saber[saber_num].blade[bladeNum].length > 0)
			{
				//valid saber and this blade is on
				VectorMA(NPC->enemy->client->ps.saber[saber_num].blade[bladeNum].muzzlePointOld,
					NPC->enemy->client->ps.saber[saber_num].blade[bladeNum].length,
					NPC->enemy->client->ps.saber[saber_num].blade[bladeNum].muzzleDirOld, saber_tip_old);
				VectorMA(NPC->enemy->client->ps.saber[saber_num].blade[bladeNum].muzzlePoint,
					NPC->enemy->client->ps.saber[saber_num].blade[bladeNum].length,
					NPC->enemy->client->ps.saber[saber_num].blade[bladeNum].muzzleDir, saber_tip);

				VectorCopy(NPC->currentOrigin, top);
				top[2] = NPC->absmax[2];
				VectorCopy(NPC->currentOrigin, bottom);
				bottom[2] = NPC->absmin[2];

				dist = ShortestLineSegBewteen2LineSegs(
					NPC->enemy->client->ps.saber[saber_num].blade[bladeNum].muzzlePoint, saber_tip, bottom, top,
					saber_point, axis_point);
				if (dist < best_dist)
				{
					best_dist = dist;
					closest_saber_num = saber_num;
					closest_blade_num = bladeNum;
				}
			}
		}
	}

	if (best_dist > NPC->maxs[0] * 5)
	{
		if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
		{
			Com_Printf(S_COLOR_RED"enemy saber dist: %4.2f\n", best_dist);
		}
		TIMER_Set(NPC, "parryTime", -1);
		return qfalse;
	}

	dist = best_dist;

	if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
	{
		Com_Printf(S_COLOR_GREEN"enemy saber dist: %4.2f\n", dist);
	}

	//now use the closest blade for my evasion check
	VectorMA(NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzlePointOld,
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].length,
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzleDirOld, saber_tip_old);
	VectorMA(NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].length,
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzleDir, saber_tip);

	VectorCopy(NPC->currentOrigin, top);
	top[2] = NPC->absmax[2];
	VectorCopy(NPC->currentOrigin, bottom);
	bottom[2] = NPC->absmin[2];

	dist = ShortestLineSegBewteen2LineSegs(
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzlePoint, saber_tip, bottom, top,
		saber_point, axis_point);
	VectorSubtract(saber_point, NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		point_dir);
	const float point_dist = VectorLength(point_dir);

	if (NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].length <= 0)
	{
		base_dir_perc = 0.5f;
	}
	else
	{
		base_dir_perc = point_dist / NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].length;
	}
	VectorSubtract(NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzlePointOld, base_dir);
	VectorSubtract(saber_tip, saber_tip_old, tip_dir);
	VectorScale(base_dir, base_dir_perc, base_dir);
	VectorMA(base_dir, 1.0f - base_dir_perc, tip_dir, dir);
	VectorMA(saber_point, 200, dir, hitloc);

	//get the actual point of impact
	trace_t tr = { qfalse };

	gi.trace(&tr, saber_point, saber_mins, saber_maxs, hitloc, NPC->enemy->s.number, CONTENTS_BODY,
		static_cast<EG2_Collision>(0), 0);

	if (tr.allsolid || tr.startsolid || tr.fraction >= 1.0f)
	{
		vec3_t saber_hit_point = { 0 };
		//estimate
		vec3_t dir2_me = { 0 };
		VectorSubtract(axis_point, saber_point, dir2_me);
		dist = VectorNormalize(dir2_me);

		if (DotProduct(dir, dir2_me) < 0.2f)
		{
			//saber is not swinging in my direction
			TIMER_Set(NPC, "parryTime", -1);
			return qfalse;
		}
		ShortestLineSegBewteen2LineSegs(saber_point, hitloc, bottom, top, saber_hit_point, hitloc);
	}
	else
	{
		VectorCopy(tr.endpos, hitloc);
	}

	if (d_JediAI->integer || g_DebugSaberCombat->integer)
	{
		G_DebugLine(saber_point, hitloc, FRAMETIME,
			WPDEBUG_SaberColor(NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].color));
	}

	evasionType_t evasion_type = EVASION_NONE;

	if ((evasion_type = jedi_saber_block_go(NPC, &ucmd, hitloc, dir, nullptr, dist)) != EVASION_NONE)
	{
		if (NPC->client->NPC_class == CLASS_BOBAFETT
			|| NPC->client->NPC_class == CLASS_MANDO)
		{
			jedi_dodge_evasion(NPC, nullptr, &tr, HL_NONE);
		}
		else
		{
			//did some sort of evasion
			if (evasion_type != EVASION_DODGE)
			{
				//(not dodge)
				if (!NPC->client->ps.saberInFlight)
				{
					//make sure saber is on
					NPC->client->ps.SaberActivate();
				}

				//debounce our parry recalc time
				const int parry_re_calc_time = Jedi_ReCalcParryTime(NPC, evasion_type);

				TIMER_Set(NPC, "parryReCalcTime", Q_irand(0, parry_re_calc_time));

				if (d_JediAI->integer)
				{
					gi.Printf("Keep parry choice until: %d\n", level.time + parry_re_calc_time);
				}

				//determine how long to hold this anim
				if (TIMER_Done(NPC, "parryTime"))
				{
					if (g_spskill->integer >= 1)
					{
						TIMER_Set(NPC, "parryTime", Q_irand(1, 2) * parry_re_calc_time);
					}
					else
					{
						if (NPC->client->NPC_class == CLASS_TAVION
							|| NPC->client->NPC_class == CLASS_SHADOWTROOPER
							|| NPC->client->NPC_class == CLASS_ALORA)
						{
							TIMER_Set(NPC, "parryTime", Q_irand(parry_re_calc_time / 2, parry_re_calc_time * 1.5));
						}
						else
						{
							//others hold it longer
							TIMER_Set(NPC, "parryTime", Q_irand(1, 2) * parry_re_calc_time);
						}
					}
				}
			}
			else
			{
				//dodged
				int dodge_time = NPC->client->ps.torsoAnimTimer;
				if (NPCInfo->rank > RANK_LT_JG &&
					(NPC->client->NPC_class != CLASS_DESANN &&
						NPC->client->NPC_class != CLASS_VADER))
				{
					//higher-level guys can dodge faster
					dodge_time -= 200;
				}
				TIMER_Set(NPC, "parryReCalcTime", dodge_time);
				TIMER_Set(NPC, "parryTime", dodge_time);
			}
		}
	}
	if (evasion_type != EVASION_DUCK_PARRY
		&& evasion_type != EVASION_JUMP_PARRY
		&& evasion_type != EVASION_JUMP
		&& evasion_type != EVASION_DUCK
		&& evasion_type != EVASION_FJUMP
		&& WP_ForcePowerUsable(NPC, FP_LEVITATION, 0))
	{
		if (Jedi_CheckEvadeSpecialAttacks() != EVASION_NONE)
		{
			//got a new evasion!
			//see if it's okay to jump
			Jedi_CheckJumpEvasionSafety(&ucmd, evasion_type);
		}
	}
	return qtrue;
}

extern qboolean NPC_CheckFallPositionOK(const gentity_t* npc, vec3_t position);

qboolean Jedi_EvasionRoll(gentity_t* ai_ent)
{
	if (!ai_ent->enemy->client)
	{
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}
	if (ai_ent->client->NPC_class == CLASS_STORMTROOPER)
	{
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}
	if (ai_ent->enemy->client
		&& ai_ent->enemy->s.weapon == WP_SABER
		&& ai_ent->enemy->client->ps.saberLockTime > level.time)
	{
		//don't try to block/evade an enemy who is in a saberLock
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}
	if (ai_ent->client->ps.saberEventFlags & SEF_LOCK_WON && ai_ent->enemy->painDebounceTime > level.time)
	{
		//pressing the advantage of winning a saber lock
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}

	if (ai_ent->npc_roll_time >= level.time)
	{
		// Already in a roll...
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}

	// Init...
	ai_ent->npc_roll_direction = EVASION_ROLL_DIR_NONE;
	ai_ent->npc_roll_start = qfalse;

	qboolean can_roll_back = qfalse;
	qboolean can_roll_left = qfalse;
	qboolean can_roll_right = qfalse;

	trace_t tr = { qfalse };
	vec3_t fwd = { 0 }, right = { 0 }, up = { 0 }, start = { 0 }, end = { 0 };
	AngleVectors(ai_ent->currentAngles, fwd, right, up);

	VectorSet(start, ai_ent->currentOrigin[0], ai_ent->currentOrigin[1], ai_ent->currentOrigin[2] + 24.0);
	VectorMA(start, -128, fwd, end);
	gi.trace(&tr, start, nullptr, nullptr, end, ai_ent->s.number, MASK_NPCSOLID, static_cast<EG2_Collision>(0), 0);

	if (tr.fraction == 1.0 && !NPC_CheckFallPositionOK(ai_ent, end))
	{
		// We can roll back...
		can_roll_back = qtrue;
	}

	VectorMA(start, -128, right, end);
	gi.trace(&tr, start, nullptr, nullptr, end, ai_ent->s.number, MASK_NPCSOLID, static_cast<EG2_Collision>(0), 0);

	if (tr.fraction == 1.0 && !NPC_CheckFallPositionOK(ai_ent, end))
	{
		// We can roll back...
		can_roll_left = qtrue;
	}

	VectorMA(start, 128, right, end);
	gi.trace(&tr, start, nullptr, nullptr, end, ai_ent->s.number, MASK_NPCSOLID, static_cast<EG2_Collision>(0), 0);

	if (tr.fraction == 1.0 && !NPC_CheckFallPositionOK(ai_ent, end))
	{
		// We can roll back...
		can_roll_right = qtrue;
	}

	if (can_roll_back && can_roll_left && can_roll_right)
	{
		const int choice = Q_irand(0, 2);

		switch (choice)
		{
		case 2:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
			break;
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
			break;
		}

		return qtrue;
	}
	if (can_roll_back && can_roll_left)
	{
		const int choice = Q_irand(0, 1);

		switch (choice)
		{
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
			break;
		}

		return qtrue;
	}
	if (can_roll_back && can_roll_right)
	{
		const int choice = Q_irand(0, 1);

		switch (choice)
		{
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
			break;
		}

		return qtrue;
	}
	if (can_roll_left && can_roll_right)
	{
		const int choice = Q_irand(0, 1);

		switch (choice)
		{
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
			break;
		}

		return qtrue;
	}

	if (can_roll_left)
	{
		ai_ent->npc_roll_time = level.time + 5000;
		ai_ent->npc_roll_start = qtrue;
		ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
		return qtrue;
	}
	if (can_roll_right)
	{
		ai_ent->npc_roll_time = level.time + 5000;
		ai_ent->npc_roll_start = qtrue;
		ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
		return qtrue;
	}
	if (can_roll_back)
	{
		ai_ent->npc_roll_time = level.time + 5000;
		ai_ent->npc_roll_start = qtrue;
		ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
		return qtrue;
	}
	return qfalse;
}

/*
-------------------------
Jedi_EvasionSaber

defend if other is using saber and attacking me!
-------------------------
*/
static void Jedi_EvasionSaber(vec3_t enemy_movedir, const float enemy_dist, vec3_t enemy_dir)
{
	vec3_t dir_enemy2_me = { 0 };
	int evasion_chance = 30; //only step aside 30% if he's moving at me but not attacking
	qboolean enemy_attacking = qfalse;
	qboolean throwing_saber = qfalse;
	qboolean shooting_lightning = qfalse;

	if (!NPC->enemy->client)
	{
		return;
	}
	if (NPC->enemy->client
		&& NPC->enemy->s.weapon == WP_SABER
		&& NPC->enemy->client->ps.saberLockTime > level.time)
	{
		//don't try to block/evade an enemy who is in a saberLock
		return;
	}
	if (NPC->client->ps.saberEventFlags & SEF_LOCK_WON
		&& NPC->enemy->painDebounceTime > level.time)
	{
		//pressing the advantage of winning a saber lock
		return;
	}

	if (NPC->enemy->client->ps.saberInFlight && !TIMER_Done(NPC, "taunting"))
	{
		//if he's throwing his saber, stop taunting
		TIMER_Set(NPC, "taunting", -level.time);
		if (!NPC->client->ps.saberInFlight)
		{
			NPC->client->ps.SaberActivate();
		}
	}

	if (TIMER_Done(NPC, "parryTime"))
	{
		if (NPC->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE &&
			NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			//wasn't blocked myself
			NPC->client->ps.saberBlocked = BLOCKED_NONE;
		}
	}

	if (NPC->enemy->client->ps.weaponTime &&
		NPC->enemy->client->ps.weaponstate == WEAPON_FIRING)
	{
		if ((!NPC->client->ps.saberInFlight ||
			NPC->client->ps.dualSabers &&
			NPC->client->ps.saber[1].Active()) &&
			Jedi_SaberBlock())
		{
			return;
		}
	}
	else if (Jedi_CheckEvadeSpecialAttacks() != EVASION_NONE)
	{
		return;
	}

	VectorSubtract(NPC->currentOrigin, NPC->enemy->currentOrigin, dir_enemy2_me);
	VectorNormalize(dir_enemy2_me);

	if (NPC->enemy->client->ps.weaponTime && NPC->enemy->client->ps.weaponstate == WEAPON_FIRING)
	{
		//enemy is attacking
		enemy_attacking = qtrue;
		evasion_chance = 90;
	}

	if (NPC->enemy->client->ps.forcePowersActive & 1 << FP_LIGHTNING
		|| NPC->enemy->client->ps.forcePowersActive & 1 << FP_LIGHTNING_STRIKE)
	{
		//enemy is shooting lightning
		enemy_attacking = qtrue;
		shooting_lightning = qtrue;
		evasion_chance = 50;
	}

	if (NPC->enemy->client->ps.saberInFlight
		&& NPC->enemy->client->ps.saberEntityNum != ENTITYNUM_NONE
		&& NPC->enemy->client->ps.saberEntityState != SES_RETURNING)
	{
		//enemy is shooting lightning
		enemy_attacking = qtrue;
		throwing_saber = qtrue;
	}

	//FIXME: this needs to take skill and rank(reborn type) into account much more
	if (Q_irand(0, 100) < evasion_chance)
	{
		//check to see if he's coming at me
		float facing_amt = 0.0f;
		if (VectorCompare(enemy_movedir, vec3_origin) || shooting_lightning || throwing_saber)
		{
			//he's not moving (or he's using a ranged attack), see if he's facing me
			vec3_t enemy_fwd = { 0 };
			AngleVectors(NPC->enemy->client->ps.viewangles, enemy_fwd, nullptr, nullptr);
			facing_amt = DotProduct(enemy_fwd, dir_enemy2_me);
		}
		else
		{
			//he's moving
			facing_amt = DotProduct(enemy_movedir, dir_enemy2_me);
		}

		if (Q_flrand(0.25, 1) < facing_amt)
		{
			//coming at/facing me!
			int which_defense = 0;

			if (NPC->client->ps.weaponTime ||
				NPC->client->ps.saberInFlight ||
				(NPC->client->NPC_class == CLASS_BOBAFETT ||
					NPC->client->NPC_class == CLASS_MANDO) ||
				NPC->client->NPC_class == CLASS_REBORN &&
				NPC->s.weapon != WP_SABER ||
				NPC->client->NPC_class == CLASS_ROCKETTROOPER)
			{
				//I'm attacking or recovering from a parry, can only try to strafe/jump right now
				if (Q_irand(0, 10) < NPCInfo->stats.aggression)
				{
					return;
				}
				which_defense = 100;
			}
			else
			{
				if (shooting_lightning)
				{
					//check for lightning attack
					//only valid defense is strafe and/or jump
					which_defense = 100;
					if (NPC->s.weapon == WP_SABER)
					{
						Jedi_SaberBlock();
					}
					else
					{
						//already chose one
					}
				}
				else if (throwing_saber)
				{
					//he's thrown his saber!  See if it's coming at me
					vec3_t saber_dir2_me = { 0 };
					vec3_t saber_move_dir = { 0 };
					const gentity_t* saber = &g_entities[NPC->enemy->client->ps.saberEntityNum];
					VectorSubtract(NPC->currentOrigin, saber->currentOrigin, saber_dir2_me);
					const float sabers_dist = VectorNormalize(saber_dir2_me);
					VectorCopy(saber->s.pos.trDelta, saber_move_dir);
					VectorNormalize(saber_move_dir);
					if (!Q_irand(0, 3))
					{
						Jedi_Aggression(NPC, 1);
					}
					if (DotProduct(saber_move_dir, saber_dir2_me) > 0.5)
					{
						//it's heading towards me
						if (sabers_dist < 100)
						{
							//it's close
							which_defense = Q_irand(3, 6);
						}
						else if (sabers_dist < 200)
						{
							//got some time, yet, try pushing
							which_defense = Q_irand(0, 8);
						}
					}
				}
				if (which_defense)
				{
					if (NPC->s.weapon == WP_SABER)
					{
						Jedi_SaberBlock();
					}
					else
					{
						Jedi_EvasionRoll(NPC);
					}
				}
				else if (enemy_dist > 80 || !enemy_attacking)
				{
					//he's pretty far, or not swinging, just strafe
					if (VectorCompare(enemy_movedir, vec3_origin))
					{
						//if he's not moving, not swinging and far enough away, no evasion necc.
						return;
					}
					if (Q_irand(0, 10) < NPCInfo->stats.aggression)
					{
						return;
					}
					which_defense = 100;
				}
				else
				{
					//he's getting close and swinging at me
					vec3_t fwd = { 0 };
					//see if I'm facing him
					AngleVectors(NPC->client->ps.viewangles, fwd, nullptr, nullptr);
					if (DotProduct(enemy_dir, fwd) < 0.5)
					{
						//I'm not really facing him, best option is to strafe
						which_defense = Q_irand(5, 16);
					}
					else if (enemy_dist < 56)
					{
						//he's very close, maybe we should be more inclined to block or throw
						which_defense = Q_irand(Q_min(NPCInfo->stats.aggression, 24), 24);
					}
					else
					{
						which_defense = Q_irand(2, 16);
					}
				}
			}

			if (which_defense >= 4 && which_defense <= 12)
			{
				//would try to block
				if (NPC->client->ps.saberInFlight)
				{
					//can't, saber in not in hand, so fall back to strafe/jump
					which_defense = 100;
				}
			}

			switch (which_defense)
			{
			case 0:
			case 1:
			case 2:
			case 3:
				if (Jedi_DecideKick())
				{
					if (g_pick_auto_multi_kick(NPC, qfalse, qtrue) != LS_NONE
						|| (G_CanKickEntity(NPC, NPC->enemy) &&
							G_PickAutoKick(NPC, NPC->enemy, qtrue) != LS_NONE))
					{
						TIMER_Set(NPC, "kickDebounce", Q_irand(8000, 15000));
					}
				}
				else if ((NPCInfo->rank == RANK_ENSIGN || NPCInfo->rank > RANK_LT_JG) && TIMER_Done(NPC, "parryTime"))
				{
					ForceThrow(NPC, qfalse);
				}
				else if (!Jedi_SaberBlock())
				{
					Jedi_EvasionRoll(NPC);
				}
				break;
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
				if (NPC->s.weapon == WP_SABER)
				{
					Jedi_SaberBlock();
				}
				else
				{
					Jedi_EvasionRoll(NPC);
				}
				break;
			default:
				if (!Q_irand(0, 5) || !Jedi_Strafe(300, 1000, 0, 1000, qfalse))
				{
					if (shooting_lightning || throwing_saber || enemy_dist < 80)
					{
						if (shooting_lightning || !Q_irand(0, 2) && NPCInfo->stats.aggression < 4 && TIMER_Done(
							NPC, "parryTime"))
						{
							if ((NPCInfo->rank == RANK_ENSIGN || NPCInfo->rank > RANK_LT_JG) && !shooting_lightning &&
								Q_irand(0, 2))
							{
								ForceThrow(NPC, qfalse);
							}
							else if ((NPCInfo->rank == RANK_CREWMAN || NPCInfo->rank > RANK_LT_JG)
								&& !(NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
								&& NPC->client->ps.forceRageRecoveryTime < level.time
								&& !(NPC->client->ps.forcePowersActive & 1 << FP_RAGE)
								&& !PM_InKnockDown(&NPC->client->ps))
							{
								if (NPC->s.weapon != WP_SABER)
								{
									//i dont have a saber can only try to jump right now
									NPC->client->ps.forceJumpCharge = 480;
									TIMER_Set(NPC, "jumpChaseDebounce", Q_irand(10000, 15000));

									if (Q_irand(0, 2))
									{
										ucmd.forwardmove = 127;
										VectorClear(NPC->client->ps.moveDir);
									}
									else
									{
										ucmd.forwardmove = -127;
										VectorClear(NPC->client->ps.moveDir);
									}
								}
								else
								{
									if (NPC->s.weapon == WP_SABER)
									{
										Jedi_SaberBlock();
									}
									else
									{
										Jedi_EvasionRoll(NPC);
									}
								}
							}
							else
							{
								if (!Jedi_SaberBlock())
								{
									Jedi_EvasionRoll(NPC);
								}
							}
						}
						else if (enemy_attacking && NPC->s.weapon == WP_SABER)
						{
							Jedi_SaberBlock();
						}
						else
						{
							Jedi_EvasionRoll(NPC);
						}
					}
					else if (!Jedi_SaberBlock())
					{
						Jedi_EvasionRoll(NPC);
					}
				}
				else if (!Jedi_SaberBlock())
				{
					Jedi_EvasionRoll(NPC);
				}
				else
				{
					//strafed
					if (d_JediAI->integer || d_combatinfo->integer)
					{
						gi.Printf("def strafe\n");
					}
					if (!(NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
						&& NPC->client->ps.forceRageRecoveryTime < level.time
						&& !(NPC->client->ps.forcePowersActive & 1 << FP_RAGE)
						&& (NPCInfo->rank == RANK_CREWMAN || NPCInfo->rank > RANK_LT_JG)
						&& !PM_InKnockDown(&NPC->client->ps) && !Q_irand(0, 5))
					{
						if (NPC->client->NPC_class == CLASS_BOBAFETT || NPC->client->NPC_class == CLASS_MANDO ||
							NPC->client->NPC_class == CLASS_REBORN && NPC->s.weapon != WP_SABER
							|| NPC->client->NPC_class == CLASS_ROCKETTROOPER)
						{
							NPC->client->ps.forceJumpCharge = 280;
						}
						else
						{
							if (NPC->s.weapon == WP_SABER)
							{
								Jedi_SaberBlock();
							}
							else
							{
								NPC->client->ps.forceJumpCharge = 320;
							}
						}
						TIMER_Set(NPC, "jumpChaseDebounce", Q_irand(2000, 5000));
					}
					else if (!Jedi_SaberBlock())
					{
						Jedi_EvasionRoll(NPC);
					}
				}
				break;
			}
			TIMER_Set(NPC, "walking", -level.time);
			TIMER_Set(NPC, "taunting", -level.time);
		}
	}
}

/*
==========================================================================================
INTERNAL AI ROUTINES
==========================================================================================
*/
gentity_t* jedi_find_enemy_in_cone(const gentity_t* self, gentity_t* fallback, const float minDot)
{
	// --- Early out: no client, no viewangles, no cone ---
	if (!self || !self->client)
	{
		return fallback;
	}

	// --- Forward direction ---
	vec3_t forward = { 0 };
	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);

	// --- Search bounds (1024 radius cube) ---
	vec3_t mins{};
	vec3_t maxs{};

	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->currentOrigin[i] - 1024.0f;
		maxs[i] = self->currentOrigin[i] + 1024.0f;
	}

	// --- Large array moved static to avoid stack bloat ---
	static gentity_t* entity_list[MAX_GENTITIES];

	const int numListed = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	// Track best enemy found
	gentity_t* bestEnemy = fallback;
	float bestDist = Q3_INFINITE;

	// --- Iterate through all entities in the box ---
	for (int e = 0; e < numListed; e++)
	{
		gentity_t* check = entity_list[e];

		if (!check)
		{
			continue;
		}
		if (check == self)
		{
			continue;
		}
		if (check->inuse == qfalse)
		{
			continue;
		}
		if (!check->client)
		{
			continue;
		}
		if (check->client->playerTeam != self->client->enemyTeam)
		{
			continue;
		}
		if (check->health <= 0)
		{
			continue;
		}

		// --- PVS check ---
		if (gi.inPVS(check->currentOrigin, self->currentOrigin) == qfalse)
		{
			if (g_spskill->integer > 1)
			{
				const float range = (g_npc_is_smart_range != NULL) ? static_cast<float>(g_npc_is_smart_range->integer) : 3500.0f;

				const float dist_sq = static_cast<float>(DistanceSquared(self->currentOrigin, check->currentOrigin));

				if (dist_sq <= range * range)
				{
					// Generate a suspicious sight event so NPCs can react even without PVS/LOS
					vec3_t sightPos = { 0 };
					VectorCopy(self->currentOrigin, sightPos);

					AddSightEvent(check, sightPos, range, AEL_SUSPICIOUS, 0.0f);

					// Fall through and allow further processing
				}
				else
				{
					continue;
				}
			}
			else
			{
				continue;
			}
		}

		// --- Direction + distance ---
		vec3_t dir = { 0 };
		VectorSubtract(check->currentOrigin, self->currentOrigin, dir);
		const float dist = VectorNormalize(dir);

		// --- Cone check ---
		if (DotProduct(dir, forward) < minDot)
		{
			continue;
		}

		// --- Line of sight check ---
		trace_t tr = { qfalse };
		gi.trace(&tr,
			self->currentOrigin,
			vec3_origin,
			vec3_origin,
			check->currentOrigin,
			self->s.number,
			MASK_SHOT,
			static_cast<EG2_Collision>(0),
			0);

		if (tr.fraction < 1.0f && tr.entityNum != check->s.number)
		{
			continue;
		}

		// --- Closest enemy wins ---
		if (dist < bestDist)
		{
			bestDist = dist;
			bestEnemy = check;
		}
	}

	return bestEnemy;
}

void jedi_set_enemy_info(vec3_t enemy_dest, vec3_t enemy_dir, float* enemy_dist, vec3_t enemy_movedir,
	float* enemy_movespeed, const int prediction)
{
	if (!NPC || !NPC->enemy)
	{
		//no valid enemy
		return;
	}
	if (!NPC->enemy->client)
	{
		VectorClear(enemy_movedir);
		*enemy_movespeed = 0;
		VectorCopy(NPC->enemy->currentOrigin, enemy_dest);
		enemy_dest[2] += NPC->enemy->mins[2] + 24; //get it's origin to a height I can work with
		VectorSubtract(enemy_dest, NPC->currentOrigin, enemy_dir);
		//FIXME: enemy_dist calc needs to include all blade lengths, and include distance from hand to start of blade....
		*enemy_dist = VectorNormalize(enemy_dir); // - (NPC->client->ps.saberLengthMax + NPC->maxs[0]*1.5 + 16);
	}
	else
	{
		//see where enemy is headed
		VectorCopy(NPC->enemy->client->ps.velocity, enemy_movedir);
		*enemy_movespeed = VectorNormalize(enemy_movedir);
		//figure out where he'll be, say, 3 frames from now
		VectorMA(NPC->enemy->currentOrigin, *enemy_movespeed * 0.001 * prediction, enemy_movedir, enemy_dest);
		//figure out what dir the enemy's estimated position is from me and how far from the tip of my saber he is
		VectorSubtract(enemy_dest, NPC->currentOrigin, enemy_dir); //NPC->client->renderInfo.muzzlePoint
		//FIXME: enemy_dist calc needs to include all blade lengths, and include distance from hand to start of blade....
		// 2026-11-11 (DH, as MD 9 item 336: NPC vs NPC saber swings stopped just short of each other): the extra 16 units
		// are left out, so saber NPCs keep a little closer (they back off below this distance) and only swing once in reach
		*enemy_dist = VectorNormalize(enemy_dir) - (NPC->client->ps.SaberLengthMax() + NPC->maxs[0] * 1.5);
	}
	//init this to false
	enemy_in_striking_range = qfalse;
	if (*enemy_dist <= 0.0f)
	{
		enemy_in_striking_range = qtrue;
	}
	else
	{
		//if he's too far away, see if he's at least facing us or coming towards us
		if (*enemy_dist <= 32.0f)
		{
			//has to be facing us
			vec3_t e_angles = { 0, NPC->currentAngles[YAW], 0 };
			if (InFOV(NPC->currentOrigin, NPC->enemy->currentOrigin, e_angles, 30, 90))
			{
				//in striking range
				enemy_in_striking_range = qtrue;
			}
		}
		if (*enemy_dist >= 64.0f)
		{
			//we have to be approaching each other
			float v_dot = 0.0f;

			if (!VectorCompare(NPC->client->ps.velocity, vec3_origin))
			{
				//I am moving, see if I'm moving toward the enemy
				vec3_t e_dir = { 0 };
				VectorSubtract(NPC->enemy->currentOrigin, NPC->currentOrigin, e_dir);
				VectorNormalize(e_dir);
				v_dot = DotProduct(e_dir, NPC->client->ps.velocity);
			}
			else if (NPC->enemy->client && !VectorCompare(NPC->enemy->client->ps.velocity, vec3_origin))
			{
				//I'm not moving, but the enemy is, see if he's moving towards me
				vec3_t me_dir = { 0 };
				VectorSubtract(NPC->currentOrigin, NPC->enemy->currentOrigin, me_dir);
				VectorNormalize(me_dir);
				v_dot = DotProduct(me_dir, NPC->enemy->client->ps.velocity);
			}
			else
			{
				//neither of us is moving, below check will fail, so just return
				return;
			}
			if (v_dot >= *enemy_dist)
			{
				//moving towards each other
				enemy_in_striking_range = qtrue;
			}
		}
	}
}

void NPC_EvasionSaber()
{
	if (ucmd.upmove <= 0 //not jumping
		&& (!ucmd.upmove || !ucmd.rightmove)) //either just ducking or just strafing (i.e.: not rolling
	{
		//see if we need to avoid their saber
		vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
		float enemy_dist = 0.0f, enemy_movespeed = 0.0f;
		//set enemy
		jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);
		Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
	}
}

extern float WP_SpeedOfMissileForWeapon(int wp, qboolean alt_fire);

static void Jedi_FaceEnemy(const qboolean do_pitch)
{
	vec3_t enemy_eyes = { 0 }, eyes = { 0 }, angles = { 0 };

	// Basic guards
	if (!NPC || !NPC->client || !NPC->enemy || !NPC->enemy->client || !NPCInfo)
	{
		return;
	}

	// If gripping / grasping strongly, keep current view
	if ((NPC->client->ps.forcePowersActive & (1 << FP_GRIP)) &&
		NPC->client->ps.forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
		NPCInfo->desiredPitch = NPC->client->ps.viewangles[PITCH];
		NPCInfo->desiredYaw = NPC->client->ps.viewangles[YAW];
		return;
	}

	if ((NPC->client->ps.forcePowersActive & (1 << FP_GRASP)) &&
		NPC->client->ps.forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
	{
		NPCInfo->desiredPitch = NPC->client->ps.viewangles[PITCH];
		NPCInfo->desiredYaw = NPC->client->ps.viewangles[YAW];
		return;
	}

	// Get eye positions
	CalcEntitySpot(NPC, SPOT_HEAD, eyes);
	CalcEntitySpot(NPC->enemy, SPOT_HEAD, enemy_eyes);

	// Default: face towards enemy
	GetAnglesForDirection(eyes, enemy_eyes, angles);

	// Boba / Mando style leading
	if ((NPC->client->NPC_class == CLASS_BOBAFETT ||
		NPC->client->NPC_class == CLASS_MANDO) &&
		TIMER_Done(NPC, "flameTime") &&
		NPC->s.weapon != WP_NONE &&
		NPC->s.weapon != WP_DISRUPTOR &&
		NPC->s.weapon != WP_SABER && // ? added
		(NPC->s.weapon != WP_ROCKET_LAUNCHER || !(NPCInfo->scriptFlags & SCF_ALT_FIRE)) &&
		NPC->s.weapon != WP_THERMAL &&
		NPC->s.weapon != WP_TRIP_MINE &&
		NPC->s.weapon != WP_DET_PACK &&
		NPC->s.weapon != WP_STUN_BATON &&
		NPC->s.weapon != WP_MELEE)
	{
		if (NPC->health < NPC->max_health * 0.5f)
		{
			const float missile_speed = WP_SpeedOfMissileForWeapon(
				NPC->s.weapon,
				(qboolean)(NPCInfo->scriptFlags & SCF_ALT_FIRE));

			if (missile_speed > 0.0f)
			{
				float e_dist = Distance(eyes, enemy_eyes);
				e_dist /= missile_speed; // time to reach target

				VectorMA(enemy_eyes,
					e_dist * Q_flrand(0.95f, 1.25f),
					NPC->enemy->client->ps.velocity,
					enemy_eyes);

				// Recompute angles with lead
				GetAnglesForDirection(eyes, enemy_eyes, angles);
			}
		}
	}

	// Special facing rules for certain saber moves
	if (!NPC->client->ps.saberInFlight &&
		(NPC->client->ps.legsAnim == BOTH_A2_STABBACK1 ||
			NPC->client->ps.legsAnim == BOTH_CROUCHATTACKBACK1 ||
			NPC->client->ps.legsAnim == BOTH_ATTACK_BACK ||
			NPC->client->ps.legsAnim == BOTH_A7_KICK_B ||
			NPC->client->ps.legsAnim == BOTH_A7_KICK_B2 ||
			NPC->client->ps.legsAnim == BOTH_A7_KICK_B3 ||
			NPC->client->ps.legsAnim == BOTH_SWEEP_KICK))
	{
		// Point away from enemy
		GetAnglesForDirection(enemy_eyes, eyes, angles);
	}
	else if (NPC->client->ps.legsAnim == BOTH_A7_KICK_R)
	{
		//keep enemy to right
	}
	else if (NPC->client->ps.legsAnim == BOTH_A7_KICK_L)
	{
		//keep enemy to left
	}
	else if (NPC->client->ps.legsAnim == BOTH_A7_KICK_RL
		|| NPC->client->ps.legsAnim == BOTH_A7_KICK_BF
		|| NPC->client->ps.legsAnim == BOTH_A7_KICK_S)
	{
		// keep enemy in front
	}
	else
	{
		//point towards him
		GetAnglesForDirection(eyes, enemy_eyes, angles);
	}

	// Apply yaw
	NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);

	// Apply pitch if requested
	if (do_pitch)
	{
		NPCInfo->desiredPitch = AngleNormalize360(angles[PITCH]);

		if (NPC->client->ps.saberInFlight)
		{
			NPCInfo->desiredPitch = AngleNormalize360(NPCInfo->desiredPitch + 10.0f);
		}
	}
}

static void Jedi_DebounceDirectionChanges()
{
	if (ucmd.forwardmove > 0)
	{
		if (!TIMER_Done(NPC, "moveback") || !TIMER_Done(NPC, "movenone"))
		{
			ucmd.forwardmove = 0;
			//now we have to normalize the total movement again
			if (ucmd.rightmove > 0)
			{
				ucmd.rightmove = 127;
			}
			else if (ucmd.rightmove < 0)
			{
				ucmd.rightmove = -127;
			}
			VectorClear(NPC->client->ps.moveDir);
			TIMER_Set(NPC, "moveback", -level.time);
			if (TIMER_Done(NPC, "movenone"))
			{
				TIMER_Set(NPC, "movenone", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(NPC, "moveforward"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(NPC, "lastmoveforward"))
			{
				const int hold_dir_time = Q_irand(500, 2000);
				TIMER_Set(NPC, "moveforward", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(NPC, "lastmoveforward", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad... but what if it sends us colliding into the enemy?
			//if being forced to move forward, do a full-speed moveforward
			ucmd.forwardmove = 127;
			VectorClear(NPC->client->ps.moveDir);
		}
	}
	else if (ucmd.forwardmove < 0)
	{
		if (!TIMER_Done(NPC, "moveforward") || !TIMER_Done(NPC, "movenone"))
		{
			ucmd.forwardmove = 0;
			//now we have to normalize the total movement again
			if (ucmd.rightmove > 0)
			{
				ucmd.rightmove = 127;
			}
			else if (ucmd.rightmove < 0)
			{
				ucmd.rightmove = -127;
			}
			VectorClear(NPC->client->ps.moveDir);
			TIMER_Set(NPC, "moveforward", -level.time);
			if (TIMER_Done(NPC, "movenone"))
			{
				TIMER_Set(NPC, "movenone", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(NPC, "moveback"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(NPC, "lastmoveback"))
			{
				const int hold_dir_time = Q_irand(500, 2000);
				TIMER_Set(NPC, "moveback", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(NPC, "lastmoveback", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad...
			//if being forced to move back, do a full-speed moveback
			ucmd.forwardmove = -127;
			VectorClear(NPC->client->ps.moveDir);
		}
	}
	else if (!TIMER_Done(NPC, "moveforward"))
	{
		//NOTE: edge checking should stop me if this is bad... but what if it sends us colliding into the enemy?
		ucmd.forwardmove = 127;
		VectorClear(NPC->client->ps.moveDir);
	}
	else if (!TIMER_Done(NPC, "moveback"))
	{
		//NOTE: edge checking should stop me if this is bad...
		ucmd.forwardmove = -127;
		VectorClear(NPC->client->ps.moveDir);
	}
	//Time-debounce changes in right/left dir
	if (ucmd.rightmove > 0)
	{
		if (!TIMER_Done(NPC, "moveleft") || !TIMER_Done(NPC, "movecenter"))
		{
			ucmd.rightmove = 0;
			//now we have to normalize the total movement again
			if (ucmd.forwardmove > 0)
			{
				ucmd.forwardmove = 127;
			}
			else if (ucmd.forwardmove < 0)
			{
				ucmd.forwardmove = -127;
			}
			VectorClear(NPC->client->ps.moveDir);
			TIMER_Set(NPC, "moveleft", -level.time);
			if (TIMER_Done(NPC, "movecenter"))
			{
				TIMER_Set(NPC, "movecenter", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(NPC, "moveright"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(NPC, "lastmoveright"))
			{
				const int hold_dir_time = Q_irand(250, 1500);
				TIMER_Set(NPC, "moveright", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(NPC, "lastmoveright", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad...
			//if being forced to move back, do a full-speed moveright
			ucmd.rightmove = 127;
			VectorClear(NPC->client->ps.moveDir);
		}
	}
	else if (ucmd.rightmove < 0)
	{
		if (!TIMER_Done(NPC, "moveright") || !TIMER_Done(NPC, "movecenter"))
		{
			ucmd.rightmove = 0;
			//now we have to normalize the total movement again
			if (ucmd.forwardmove > 0)
			{
				ucmd.forwardmove = 127;
			}
			else if (ucmd.forwardmove < 0)
			{
				ucmd.forwardmove = -127;
			}
			VectorClear(NPC->client->ps.moveDir);
			TIMER_Set(NPC, "moveright", -level.time);
			if (TIMER_Done(NPC, "movecenter"))
			{
				TIMER_Set(NPC, "movecenter", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(NPC, "moveleft"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(NPC, "lastmoveleft"))
			{
				const int hold_dir_time = Q_irand(250, 1500);
				TIMER_Set(NPC, "moveleft", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(NPC, "lastmoveleft", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad...
			//if being forced to move back, do a full-speed moveleft
			ucmd.rightmove = -127;
			VectorClear(NPC->client->ps.moveDir);
		}
	}
	else if (!TIMER_Done(NPC, "moveright"))
	{
		//NOTE: edge checking should stop me if this is bad...
		ucmd.rightmove = 127;
		VectorClear(NPC->client->ps.moveDir);
	}
	else if (!TIMER_Done(NPC, "moveleft"))
	{
		//NOTE: edge checking should stop me if this is bad...
		ucmd.rightmove = -127;
		VectorClear(NPC->client->ps.moveDir);
	}
}

// 2026-11-11 (DH): the distance a saber NPC stops pressing in at: body contact (both body radii + 4). Holding at the
// full saber reach (item 314) and then at half of it (item 322) still left the NPCs too far away to land their swings.
static float Jedi_SaberHoldDistance(const gentity_t* self, const gentity_t* enemy)
{
	const float body_contact = self->maxs[0] + enemy->maxs[0] + 4.0f;
	return body_contact;
}

// qtrue while the enemy is still farther away than that (flat distance)
static qboolean Jedi_OutsideSaberHoldDistance(const gentity_t* self, const gentity_t* enemy)
{
	vec3_t diff = { 0 };
	VectorSubtract(enemy->currentOrigin, self->currentOrigin, diff);
	diff[2] = 0;
	return VectorLength(diff) > Jedi_SaberHoldDistance(self, enemy) ? qtrue : qfalse;
}

// 2026-11-10 (DH: "the npc should stop pressing forward at saberlength distance", videos: the NPC walked into the
// player's body and the fight turned into a shoving match): once the enemy is inside the NPC's saber reach (the same
// reach jedi_set_enemy_info uses for "in striking range": longest blade + 1.5 x body radius + 16), any movement
// toward him is taken out. Strafing, circling and backing off stay. Item 300 made the advance code steer to the
// enemy again, and the close-range "pressure" walk-in (Jedi_CombatTimersUpdate, forwardmove 48 every 1-2 s, held
// at full speed for 0.5-2 s by Jedi_DebounceDirectionChanges) never looked at the distance, so it pushed into him.
// Left alone: cultist destroyers (they run in and blow up), stepping into an enemy kick / hilt bash / slap / A6
// attack (base JKA "run into the kick"), the NPC's own kick or grab, and while in the air.
static void Jedi_HoldAtSaberReach()
{
	if (!NPC || !NPC->client || !NPC->enemy || !NPC->enemy->client || NPC->enemy->health <= 0)
	{
		return;
	}

	if (!TIMER_Done(NPC, "stabDownGo"))
	{//going in for a ground stab on a downed enemy (item 367)
		return;
	}

	playerState_t* ps = &NPC->client->ps;
	const playerState_t* eps = &NPC->enemy->client->ps;

	if (ps->weapon != WP_SABER || !ps->SaberActive() || ps->saberInFlight
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| Jedi_CultistDestroyer(NPC)
		|| PM_KickingAnim(ps->legsAnim) || ps->torsoAnim == BOTH_KYLE_GRAB
		|| PM_KickingAnim(eps->legsAnim)
		|| eps->torsoAnim == BOTH_A7_HILT || eps->torsoAnim == BOTH_SLAP_R || eps->torsoAnim == BOTH_SLAP_L
		|| eps->torsoAnim == BOTH_A6_FB || eps->torsoAnim == BOTH_A6_LR)
	{
		return;
	}

	vec3_t to_enemy = { 0 };
	VectorSubtract(NPC->enemy->currentOrigin, NPC->currentOrigin, to_enemy);
	to_enemy[2] = 0;
	const float dist = VectorNormalize(to_enemy);
	const float reach = Jedi_SaberHoldDistance(NPC, NPC->enemy); // 2026-11-11 (DH): body contact

	if (dist > reach)
	{
		return;
	}

	qboolean held = qfalse;

	// nav movement (NPC_MoveToGoal): pmove uses moveDir whenever it is set, whatever the ucmd says
	if (!VectorCompare(ps->moveDir, vec3_origin))
	{
		const float toward = DotProduct(ps->moveDir, to_enemy);
		if (toward > 0.0f)
		{
			VectorMA(ps->moveDir, -toward, to_enemy, ps->moveDir); // keep only the sideways part (slower, not renormalised)
			if (VectorLengthSquared(ps->moveDir) < 0.01f)
			{
				VectorClear(ps->moveDir);
			}
			held = qtrue;
		}
	}

	// ucmd movement
	if (ucmd.forwardmove || ucmd.rightmove)
	{
		vec3_t yaw_angles = { 0 }, fwd = { 0 }, right = { 0 }, wish = { 0 };
		VectorSet(yaw_angles, 0, ps->viewangles[YAW], 0);
		AngleVectors(yaw_angles, fwd, right, nullptr);
		VectorScale(fwd, ucmd.forwardmove, wish);
		VectorMA(wish, ucmd.rightmove, right, wish);
		wish[2] = 0;

		const float toward = DotProduct(wish, to_enemy);
		if (toward > 0.0f)
		{
			VectorMA(wish, -toward, to_enemy, wish);
			float fm = DotProduct(wish, fwd);
			float rm = DotProduct(wish, right);
			fm = fm > 127.0f ? 127.0f : (fm < -127.0f ? -127.0f : fm);
			rm = rm > 127.0f ? 127.0f : (rm < -127.0f ? -127.0f : rm);
			ucmd.forwardmove = static_cast<signed char>(fm);
			ucmd.rightmove = static_cast<signed char>(rm);
			held = qtrue;
		}
	}

	if (held)
	{
		// end the "keep moving forward" hold of Jedi_DebounceDirectionChanges too, or it pushes in again next frame
		TIMER_Set(NPC, "moveforward", -level.time);
		if ((d_JediAI->integer || g_DebugSaberCombat->integer) && TIMER_Done(NPC, "holdReachDebug"))
		{
			TIMER_Set(NPC, "holdReachDebug", 1000);
			Com_Printf("Debug: %s holds at saber reach (%.0f of %.0f)\n", NPC->NPC_type, dist, reach);
		}
	}
}

void Jedi_TimersApply()
{
	//use careful anim/slower movement if not already moving
	if (!ucmd.forwardmove && !TIMER_Done(NPC, "walking"))
	{
		ucmd.buttons |= BUTTON_WALKING;
	}

	if (!TIMER_Done(NPC, "taunting"))
	{
		ucmd.buttons |= BUTTON_WALKING;
	}

	if (!ucmd.rightmove)
	{
		//only if not already strafing
		if (!TIMER_Done(NPC, "strafeLeft"))
		{
			if (NPCInfo->desiredYaw > NPC->client->ps.viewangles[YAW] + 60)
			{
				//we want to turn left, don't apply the strafing
			}
			else
			{
				//go ahead and strafe left
				ucmd.rightmove = -127;
				VectorClear(NPC->client->ps.moveDir);
			}
		}
		else if (!TIMER_Done(NPC, "strafeRight"))
		{
			if (NPCInfo->desiredYaw < NPC->client->ps.viewangles[YAW] - 60)
			{
				//we want to turn right, don't apply the strafing
			}
			else
			{
				//go ahead and strafe left
				ucmd.rightmove = 127;
				VectorClear(NPC->client->ps.moveDir);
			}
		}
	}

	Jedi_DebounceDirectionChanges();
	Jedi_HoldAtSaberReach(); // 2026-11-10: no pushing into the enemy once he is in saber reach

	if (!TIMER_Done(NPC, "gripping"))
	{
		ucmd.buttons |= BUTTON_FORCEGRIP;
	}

	if (!TIMER_Done(NPC, "grasping"))
	{
		ucmd.buttons |= BUTTON_FORCEGRASP;
	}

	if (!TIMER_Done(NPC, "draining"))
	{
		ucmd.buttons |= BUTTON_FORCE_DRAIN;
	}

	if (!TIMER_Done(NPC, "holdLightning"))
	{
		ucmd.buttons |= BUTTON_FORCE_LIGHTNING;
	}
}

static void Jedi_CombatTimersUpdate(const int enemy_dist)
{
	if (Jedi_CultistDestroyer(NPC) == qtrue)
	{
		// Cultist destroyers just get pushed into max aggression and bail
		Jedi_Aggression(NPC, 5);
		return;
	}

	// BLOCK STANCE OVERRIDE
	// If the NPC is in manual block stance, they must face their enemy.
	if ((client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) != 0)
	{
		// Always face the enemy while blocking
		if (NPC->enemy != NULL)
		{
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}

	//===START MISSING CODE (restored / cleaned movement logic)===========================
	// Periodic roam/aggression adjustment based on enemy weapon and distance
	// Counter-stance (2026-11-25, bot / NPC plan phase 2): every 4-8 s a lieutenant or better may (1 in 3) take the
	// stance that does best against his enemy's (SHR_CounterSaberStyle, AI_Utils.c); single saber against single saber.
	if (TIMER_Done(NPC, "counterStance"))
	{
		TIMER_Set(NPC, "counterStance", Q_irand(4000, 8000));
		if (NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.weapon == WP_SABER
			&& NPCInfo->rank >= RANK_LT && !Q_irand(0, 2)
			&& npc_is_staff_style(NPC) == qfalse && npc_is_dual_style(NPC) == qfalse
			&& !PM_SaberInAttack(NPC->client->ps.saberMove))
		{
			const int want = SHR_CounterSaberStyle(SHR_SABERSTYLE(&NPC->enemy->client->ps));

			if (want && want != SHR_SABERSTYLE(&NPC->client->ps))
			{
				Jedi_AdjustSaberAnimLevel(NPC, want);
			}
		}
	}

	if (TIMER_Done(NPC, "roamTime") == qtrue)
	{
		TIMER_Set(NPC, "roamTime", Q_irand(2000, 5000));

		// Adjust aggression depending on what the enemy is doing
		if (NPC->enemy != NULL && NPC->enemy->client != NULL)
		{
			switch (NPC->enemy->client->ps.weapon)
			{
			case WP_SABER:
				if (NPC->enemy->client->ps.SaberActive() == qfalse)
				{
					// Enemy is standing around with saber off: charge harder
					Jedi_Aggression(NPC, 3);
				}
				// 2026-11-09 (DH test: NPCs never block, just swing): this added +2 aggression every 2-5 s against an
				// enemy with his saber on, so in any saber duel aggression climbed to the cap (15, Sith lords 20) within
				// seconds and stayed there. At that level Jedi_EvasionSaber never defends: while the NPC attacks it
				// bails out when Q_irand(0, 10) < aggression (always), and close in it picks Q_irand(aggression, 24),
				// which never lands in the block range 4-12. Raven's code changed nothing here: aggression against a
				// saber user now only moves with what happens in the fight (hits, parries, pain).
				break;

			case WP_BLASTER:
			case WP_BRYAR_PISTOL:
			case WP_SBD_PISTOL:
			case WP_BLASTER_PISTOL:
			case WP_DISRUPTOR:
			case WP_BOWCASTER:
			case WP_REPEATER:
			case WP_Z6_ROTARY_CANNON:
			case WP_DEMP2:
			case WP_FLECHETTE:
			case WP_ROCKET_LAUNCHER:
			case WP_CONCUSSION:
			case WP_WRIST_BLASTER:
			case WP_JAWA:
			case WP_DROIDEKA:
				// Blaster logic:
				// 1) If they're not currently shooting at us, we can push in.
				if (NPC->enemy->attackDebounceTime < level.time)
				{
					Jedi_Aggression(NPC, 2);
				}
				// 2) If they're already close, we also push in.
				if (enemy_dist < 256)
				{
					Jedi_Aggression(NPC, 2);
				}
				break;

			default:
				break;
			}
		}
	}

	// Always apply forward pressure when not attacking
	if (enemy_dist > 160)
	{
		if (d_JediAI->integer != 0)
		{
			gi.Printf("NPC %s advancing (enemy_dist=%d)\n", NPC->targetname, enemy_dist);
		}
		Jedi_Advance();

		if (NPC->enemy != NULL)
		{
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}
	else
	{
		// Mid/close?range behaviour is still gated by the noStrafe timer
		if (TIMER_Done(NPC, "noStrafe") == qtrue)
		{
			TIMER_Set(NPC, "noStrafe", Q_irand(1000, 2000));

			// Mid-range: controlled advance
			if (enemy_dist > 80)
			{
				ucmd.forwardmove = 48;
			}
			// Close range: light pressure + strafing
			else
			{
				if (!Q_irand(0, 4))
				{//start a strafe
					if (Jedi_Strafe(1000, 3000, 0, 4000, qtrue))
					{
						if (d_JediAI->integer)
						{
							gi.Printf("off strafe\n");
						}
					}
				}
				else if (NPC->enemy && Jedi_OutsideSaberHoldDistance(NPC, NPC->enemy))
				{//postpone any strafing for a while
					// 2026-11-10 (DH): only walk in while he is still farther than the hold distance (2026-11-11: body contact);
					// this walk-in used to run at any distance, even with the NPC already in the enemy's body
					ucmd.forwardmove = 48;
				}
			}

			// Always face the enemy while advancing/adjusting, if we have one
			if (NPC->enemy != NULL)
			{
				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);
			}
		}
	}
	//===END MISSING CODE=================================================================

	// Saber event handling: adjust aggression and saber style based on combat outcomes
	if (NPC->client->ps.saberEventFlags != 0)
	{
		int newFlags = NPC->client->ps.saberEventFlags;

		// Parried
		if ((NPC->client->ps.saberEventFlags & SEF_PARRIED) != 0)
		{
			TIMER_Set(NPC, "parryTime", -1);

			if (NPC->enemy != NULL &&
				(NPC->enemy->client == NULL ||
					PM_SaberInKnockaway(NPC->enemy->client->ps.saberMove) == qtrue))
			{
				// Enemy is in a bad state: advance
				Jedi_Aggression(NPC, 2);

				if ((NPC->client->ps.saberAnimLevel == SS_STRONG
					|| NPC->client->ps.saberAnimLevel == SS_MEDIUM
					|| (NPC->client->ps.saberAnimLevel == SS_DESANN || NPC->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPC->client->ps.saberAnimLevel == SS_FAST
					|| NPC->client->ps.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPC) == qfalse
					&& npc_is_dual_style(NPC) == qfalse)
				{
					// Use a faster attack style after a good parry
					Jedi_AdjustSaberAnimLevel(NPC, NPC->client->ps.saberAnimLevel - 1);
				}
			}
			else
			{
				if (Q_irand(0, 1) == 0)
				{
					Jedi_Aggression(NPC, -1);
				}

				if (Q_irand(0, 1) == 0)
				{
					if ((NPC->client->ps.saberAnimLevel == SS_STRONG
						|| NPC->client->ps.saberAnimLevel == SS_MEDIUM
						|| (NPC->client->ps.saberAnimLevel == SS_DESANN || NPC->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
						|| NPC->client->ps.saberAnimLevel == SS_FAST
						|| NPC->client->ps.saberAnimLevel == SS_TAVION)
						&& npc_is_staff_style(NPC) == qfalse
						&& npc_is_dual_style(NPC) == qfalse)
					{
						Jedi_AdjustSaberAnimLevel(NPC, NPC->client->ps.saberAnimLevel - 1);
					}
				}
			}

			if (d_JediAI->integer != 0 || d_combatinfo->integer != 0 || g_DebugSaberCombat->integer != 0)
			{
				gi.Printf("(%d) PARRY: aggression %d, no parry until %d\n",
					level.time, NPCInfo->stats.aggression, NPC->client->ps.forcePowerDebounce[FP_SABER_DEFENSE]); // the real re-parry time (2026-11-09)
			}

			newFlags &= ~SEF_PARRIED;
		}

		// Hit enemy
		if (NPC->client->ps.weaponTime == 0 &&
			(NPC->client->ps.saberEventFlags & SEF_HITENEMY) != 0)
		{
			if (Q_irand(0, 1) == 0)
			{
				Jedi_Aggression(NPC, -1);

				if (d_JediAI->integer != 0)
				{
					gi.Printf("(%d) HIT: agg %d\n", level.time, NPCInfo->stats.aggression);
				}

				if (Q_irand(0, 3) == 0 &&
					NPCInfo->blockedSpeechDebounceTime < level.time &&
					jediSpeechDebounceTime[NPC->client->playerTeam] < level.time &&
					NPC->painDebounceTime < level.time - 1000)
				{
					if (!npc_is_dark_jedi(NPC))
					{
						G_AddVoiceEvent(NPC, Q_irand(EV_ANGER1, EV_ANGER3), 2000);
					}
					else
					{
						G_AddVoiceEvent(NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 10000);
					}
					jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime = level.time + 13000;
				}
			}

			if (Q_irand(0, 2) == 0)
			{
				if ((NPC->client->ps.saberAnimLevel == SS_STRONG
					|| NPC->client->ps.saberAnimLevel == SS_MEDIUM
					|| (NPC->client->ps.saberAnimLevel == SS_DESANN || NPC->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPC->client->ps.saberAnimLevel == SS_FAST
					|| NPC->client->ps.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPC) == qfalse
					&& npc_is_dual_style(NPC) == qfalse)
				{
					// After a successful hit, sometimes go to a heavier style
					Jedi_AdjustSaberAnimLevel(NPC, NPC->client->ps.saberAnimLevel + 1);
				}
			}

			newFlags &= ~SEF_HITENEMY;
		}

		// Blocked while attacking
		if ((NPC->client->ps.saberEventFlags & SEF_BLOCKED) != 0)
		{
			// 2026-11-10 (DH): no new swing before the enemy has finished his block (Jedi_WaitForBlockCycle)
			TIMER_Set(NPC, "blockedWait", 1500);

			if (PM_SaberInBrokenParry(NPC->client->ps.saberMove) == qtrue ||
				NPC->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN)
			{
				if (NPC->client->ps.saberInFlight == qtrue)
				{
					// Lost saber as well
					Jedi_Aggression(NPC, -5);
				}
				else
				{
					Jedi_Aggression(NPC, -2);
				}

				if ((NPC->client->ps.saberAnimLevel == SS_STRONG
					|| NPC->client->ps.saberAnimLevel == SS_MEDIUM
					|| (NPC->client->ps.saberAnimLevel == SS_DESANN || NPC->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPC->client->ps.saberAnimLevel == SS_FAST
					|| NPC->client->ps.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPC) == qfalse
					&& npc_is_dual_style(NPC) == qfalse)
				{
					Jedi_AdjustSaberAnimLevel(NPC, NPC->client->ps.saberAnimLevel + 1);
				}

				if (d_JediAI->integer != 0 || d_combatinfo->integer != 0 || g_DebugSaberCombat->integer != 0)
				{
					gi.Printf("(%d) KNOCK-BLOCKED: aggression %d\n",
						level.time, NPCInfo->stats.aggression);
				}
			}
			else
			{
				if (Q_irand(0, 2) == 0)
				{
					Jedi_Aggression(NPC, -1);

					if (d_JediAI->integer != 0 || d_combatinfo->integer != 0 || g_DebugSaberCombat->integer != 0)
					{
						gi.Printf("(%d) BLOCKED: aggression %d\n",
							level.time, NPCInfo->stats.aggression);
					}
				}

				if (Q_irand(0, 1) == 0)
				{
					if ((NPC->client->ps.saberAnimLevel == SS_STRONG
						|| NPC->client->ps.saberAnimLevel == SS_MEDIUM
						|| (NPC->client->ps.saberAnimLevel == SS_DESANN || NPC->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
						|| NPC->client->ps.saberAnimLevel == SS_FAST
						|| NPC->client->ps.saberAnimLevel == SS_TAVION)
						&& npc_is_staff_style(NPC) == qfalse
						&& npc_is_dual_style(NPC) == qfalse)
					{
						Jedi_AdjustSaberAnimLevel(NPC, NPC->client->ps.saberAnimLevel + 1);
					}
				}
			}

			newFlags &= ~SEF_BLOCKED;
		}

		// Deflected a shot
		if ((NPC->client->ps.saberEventFlags & SEF_DEFLECTED) != 0)
		{
			newFlags &= ~SEF_DEFLECTED;

			if (Q_irand(0, 3) == 0)
			{
				if ((NPC->client->ps.saberAnimLevel == SS_STRONG
					|| NPC->client->ps.saberAnimLevel == SS_MEDIUM
					|| (NPC->client->ps.saberAnimLevel == SS_DESANN || NPC->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPC->client->ps.saberAnimLevel == SS_FAST
					|| NPC->client->ps.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPC) == qfalse
					&& npc_is_dual_style(NPC) == qfalse)
				{
					Jedi_AdjustSaberAnimLevel(NPC, NPC->client->ps.saberAnimLevel - 1);
				}
			}
		}

		// Hit a wall
		if ((NPC->client->ps.saberEventFlags & SEF_HITWALL) != 0)
		{
			newFlags &= ~SEF_HITWALL;
		}

		// Hit some other damageable object
		if ((NPC->client->ps.saberEventFlags & SEF_HITOBJECT) != 0)
		{
			if (Q_irand(0, 3) == 0)
			{
				if ((NPC->client->ps.saberAnimLevel == SS_STRONG
					|| NPC->client->ps.saberAnimLevel == SS_MEDIUM
					|| (NPC->client->ps.saberAnimLevel == SS_DESANN || NPC->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPC->client->ps.saberAnimLevel == SS_FAST
					|| NPC->client->ps.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPC) == qfalse
					&& npc_is_dual_style(NPC) == qfalse)
				{
					Jedi_AdjustSaberAnimLevel(NPC, NPC->client->ps.saberAnimLevel - 1);
				}
			}

			newFlags &= ~SEF_HITOBJECT;
		}

		// Commit updated saber event flags
		NPC->client->ps.saberEventFlags = newFlags;
	}
}

static void Jedi_CombatIdle(const int enemy_dist)
{
	if (!TIMER_Done(NPC, "parryTime"))
	{
		return;
	}
	if (NPC->client->ps.saberInFlight)
	{
		//don't do this idle stuff if throwing saber
		return;
	}
	if (NPC->client->ps.forcePowersActive & 1 << FP_RAGE
		|| NPC->client->ps.forceRageRecoveryTime > level.time)
	{
		//never taunt while raging or recovering from rage
		return;
	}
	if (NPC->client->ps.stats[STAT_WEAPONS] & 1 << WP_SCEPTER)
	{
		//never taunt when holding scepter
		return;
	}
	if (NPC->client->ps.saber[0].type == SABER_SITH_SWORD)
	{
		//never taunt when holding sith sword
		return;
	}
	if (enemy_dist >= 64)
	{
		constexpr int chance = 20;

		if (Q_irand(2, chance) < NPCInfo->stats.aggression)
		{
			if (TIMER_Done(NPC, "chatter"))
			{
				if (enemy_dist > 200
					&& (NPC->client->NPC_class != CLASS_BOBAFETT && NPC->client->NPC_class != CLASS_MANDO)
					&& (NPC->client->NPC_class != CLASS_REBORN || NPC->s.weapon == WP_SABER)
					&& (NPC->client->NPC_class != CLASS_SITHLORD || NPC->s.weapon == WP_SABER)
					&& NPC->client->NPC_class != CLASS_ROCKETTROOPER
					&& NPC->client->ps.SaberActive()
					&& !Q_irand(0, 5))
				{
					//taunt even more, turn off the saber
					if (NPC->client->ps.saberAnimLevel != SS_STAFF &&
						NPC->client->ps.saberAnimLevel != SS_DUAL)
					{
						//those taunts leave saber on
						WP_DeactivateSaber(NPC);
					}
					NPCInfo->stats.aggression = 3;
					if (NPC->client->playerTeam != TEAM_PLAYER && !Q_irand(0, 1))
					{
						NPC->client->ps.taunting = level.time + 100;
						TIMER_Set(NPC, "chatter", Q_irand(12000, 15000));
						TIMER_Set(NPC, "taunting", 12500);
					}
					else
					{
						Jedi_BattleTaunt();
						TIMER_Set(NPC, "taunting", Q_irand(12000, 15000));
					}
				}
				else if (Jedi_BattleTaunt())
				{
					//taunt
				}
			}
		}
	}
}

// g_saberAIDefend (2026-11-09): while the enemy swings his saber at me from close in, defend first instead of
// swinging back into his attack (an NPC that is attacking can't parry). Always defend against a swing spammer
// (fatigue at the HUD flash level); otherwise hold the guard by skill, 50/65/80/90%, re-rolled every 400 ms.
// A riposte window (perfect parry) still attacks.
extern qboolean WP_SaberClashParryHold(gentity_t* self, const gentity_t* enemy); // wp_saberblocking.cpp / w_saberblocking.c (g_saberClashParry)

static qboolean Jedi_DefendFirst(const int enemy_dist)
{
	if (!g_saberAIDefend || !g_saberAIDefend->integer)
	{
		return qfalse;
	}
	if (!NPC || !NPC->client || NPC->s.weapon != WP_SABER || NPC->client->ps.saberInFlight || !NPC->client->ps.SaberActive())
	{
		return qfalse;
	}
	const gentity_t* enemy = NPC->enemy;
	if (!enemy || !enemy->client || enemy->health <= 0 || enemy->s.weapon != WP_SABER
		|| enemy->client->ps.saberInFlight || !enemy->client->ps.SaberActive())
	{
		return qfalse;
	}
	if (enemy_dist > 48)
	{
		return qfalse;
	}
	if (NPC->client->ps.saberRiposteTime > level.time)
	{// riposte window open: take it
		return qfalse;
	}
	const playerState_t* eps = &enemy->client->ps;
	if (!PM_SaberInAttack(eps->saberMove) && !PM_SaberInStart(eps->saberMove) && !PM_SaberInSpecialAttack(eps->torsoAnim))
	{// he isn't swinging
		return qfalse;
	}
	vec3_t enemy_origin = { 0 }, enemy_angles = { 0 };
	VectorCopy(enemy->currentOrigin, enemy_origin);
	VectorCopy(eps->viewangles, enemy_angles);
	if (!InFront(NPC->currentOrigin, enemy_origin, enemy_angles, 0.3f))
	{// not swinging at me
		return qfalse;
	}
	if (eps->saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH || WP_SaberAISpamming(enemy))
	{// a swing spammer (tired, or 4+ swings in 3 s: spam punish): always guard, let his fatigue break him
		return qtrue;
	}
	if (TIMER_Done(NPC, "defendRoll"))
	{
		static constexpr int hold_chance[4] = { 50, 65, 80, 90 };
		const int skill = G_DynSkill(g_spskill->integer < 0 ? 0 : g_spskill->integer > 3 ? 3 : g_spskill->integer);
		TIMER_Set(NPC, "defendRoll", 400);
		if (Q_irand(1, 100) <= hold_chance[skill])
		{
			TIMER_Set(NPC, "defendHold", 400);
			if (d_JediAI->integer || g_DebugSaberCombat->integer)
			{
				gi.Printf("(%d) DEFEND: %s holds guard vs swing (enemy fatigue %d)\n", level.time,
					NPC->NPC_type ? NPC->NPC_type : "npc", eps->saberFatigueChainCount);
			}
		}
	}
	return TIMER_Done(NPC, "defendHold") ? qfalse : qtrue;
}

// 2026-11-10 (DH: NPCs must not swing spam; a blocked NPC may not swing again before the player has finished his
// block animation cycle). Jedi_CombatTimersUpdate starts "blockedWait" (at most 1.5 s) when the NPC's swing was
// blocked (SEF_BLOCKED). While it runs and the enemy is still in his parry, knockaway, reflect or block bounce (or a
// block is about to start), Jedi_AttackDecide does not attack and NPC_BSJedi_Default takes the attack button away.
static qboolean Jedi_EnemyInBlockCycle(const gentity_t* enemy)
{
	if (!enemy || !enemy->client || enemy->health <= 0)
	{
		return qfalse;
	}
	const playerState_t* eps = &enemy->client->ps;

	if (eps->saberBlocked != BLOCKED_NONE && eps->saberBlocked != BLOCKED_PARRY_BROKEN)
	{//his block is about to start
		return qtrue;
	}
	return PM_SaberInParry(eps->saberMove) || PM_SaberInKnockaway(eps->saberMove)
		|| PM_SaberInReflect(eps->saberMove) || PM_SaberInBounce(eps->saberMove) ? qtrue : qfalse;
}

static qboolean Jedi_WaitForBlockCycle()
{
	if (!NPC || !NPC->client || TIMER_Done(NPC, "blockedWait"))
	{
		return qfalse;
	}
	return Jedi_EnemyInBlockCycle(NPC->enemy);
}

static void Jedi_HoldSwingForBlockCycle()
{
	if ((ucmd.buttons & BUTTON_ATTACK) && Jedi_WaitForBlockCycle())
	{
		ucmd.buttons &= ~BUTTON_ATTACK;

		if ((d_JediAI->integer || g_DebugSaberCombat->integer) && TIMER_Done(NPC, "blockedWaitDebug"))
		{
			TIMER_Set(NPC, "blockedWaitDebug", 500);
			gi.Printf(S_COLOR_GREEN"%s: blocked, waits for the enemy's block to finish\n", NPC->NPC_type);
		}
	}
}

// g_saberAIRhythm (2026-11-22, AI audit item 8; archived, 1 = on): saber NPCs fight in strings of 2-3 swings, then
// pause 0.7-1.3 s (guard up, footwork) instead of chaining swing after swing, which gives the player the timing
// windows of a movie duel. The canned "cinematic combo" (JediExecuteCombo) wrote all its moves into saberMove in one
// frame, so only the last one counted; with the rhythm on it starts such a string instead. 0 = the old behaviour.
static int jedi_rhythm_move[MAX_GENTITIES];
static int jedi_rhythm_count[MAX_GENTITIES];
static int jedi_rhythm_want[MAX_GENTITIES];

static qboolean Jedi_RhythmOn(void)
{
#ifdef SP_GAME
	static cvar_t* cv = NULL;
	if (!cv)
	{
		cv = gi.cvar("g_saberAIRhythm", "1", CVAR_ARCHIVE);
	}
	return cv && cv->integer ? qtrue : qfalse;
#else
	static vmCvar_t cv;
	static qboolean registered = qfalse;
	if (!registered)
	{
		trap->Cvar_Register(&cv, "g_saberAIRhythm", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	else
	{
		trap->Cvar_Update(&cv);
	}
	return cv.integer ? qtrue : qfalse;
#endif
}

// qtrue: hold the next swing (the pause after a string of swings)
static qboolean Jedi_RhythmHold(gentity_t* self)
{
	int n = 0, move = 0;

	if (!Jedi_RhythmOn() || !self || !self->client || self->s.number < 0 || self->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	n = self->s.number;
	move = self->client->ps.saberMove;
	if (move != jedi_rhythm_move[n])
	{
		if (PM_SaberInAttack(move))
		{
			jedi_rhythm_count[n]++;
		}
		jedi_rhythm_move[n] = move;
	}
	if (!jedi_rhythm_want[n])
	{
		jedi_rhythm_want[n] = Q_irand(2, 3);
	}
	if (jedi_rhythm_count[n] >= jedi_rhythm_want[n])
	{
		jedi_rhythm_count[n] = 0;
		jedi_rhythm_want[n] = 0;
		TIMER_Set(self, "rhythmPause", Q_irand(700, 1300));
	}
	return TIMER_Done(self, "rhythmPause") ? qfalse : qtrue;
}

static qboolean Jedi_AttackDecide(const int enemy_dist)
{
	if (Jedi_WaitForBlockCycle())
	{//blocked: wait for the enemy's block to finish (2026-11-10)
		return qfalse;
	}

	if (!TIMER_Done(NPC, "allyJediDelay"))
	{
		return qfalse;
	}

	// New: never touch NPC->enemy if it's NULL
	if (!NPC->enemy)
	{
		return qfalse;
	}

	if (Jedi_CultistDestroyer(NPC))
	{
		//destroyer
		if (enemy_dist <= 32)
		{
			//go boom!
			NPC->flags |= FL_GODMODE;
			NPC->takedamage = qfalse;

			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_FORCE_RAGE, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			NPC->client->ps.forcePowersActive |= 1 << FP_RAGE;
			NPC->painDebounceTime = NPC->useDebounceTime = level.time + NPC->client->ps.torsoAnimTimer;
			return qtrue;
		}
		return qfalse;
	}

	// Guard all client access
	if (NPC->enemy->client &&
		NPC->enemy->s.weapon == WP_SABER &&
		NPC->enemy->client->ps.saberLockTime > level.time &&
		NPC->client->ps.saberLockTime < level.time)
	{
		//enemy is in a saberLock and we are not
		return qfalse;
	}

	if (NPC->client->ps.saberEventFlags & SEF_LOCK_WON)
	{
		//we won a saber lock, press the advantage with an attack!
		int chance = 0;
		if (NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
		{
			//desann and luke
			chance = 20;
		}
		else if (NPC->client->NPC_class == CLASS_TAVION
			|| NPC->client->NPC_class == CLASS_ALORA)
		{
			//tavion
			chance = 10;
		}
		else if (NPC->client->NPC_class == CLASS_SHADOWTROOPER)
		{
			//shadowtrooper
			chance = 10;
		}
		else if (NPC->client->NPC_class == CLASS_REBORN)
		{
			//fencer
			chance = 5;
		}
		else
		{
			chance = NPCInfo->rank;
		}

		if (Q_irand(0, 30) < chance)
		{
			//based on skill with some randomness
			NPC->client->ps.saberEventFlags &= ~SEF_LOCK_WON; //clear this now that we are using the opportunity
			TIMER_Set(NPC, "noRetreat", Q_irand(500, 2000));
			NPC->client->ps.weaponTime = NPCInfo->shotTime = NPC->attackDebounceTime = 0;
			NPC->client->ps.saberBlocked = BLOCKED_NONE;
			WeaponThink();
			return qtrue;
		}
	}

	if (Jedi_DefendFirst(enemy_dist))
	{// g_saberAIDefend: guard against his swing, don't attack into it
		return qfalse;
	}
	if (NPC->enemy && WP_SaberClashParryHold(NPC, NPC->enemy))
	{// g_saberClashParry (2026-12-12): a run of clashes: guard for his next swing instead of swinging into it
		return qfalse;
	}
	// g_saberAIFinisher (2026-11-22): the enemy is worn down (30 or fewer block points, or fatigue at the HUD flash level):
	// go for the kill straight out of a parry / knockaway
	if (WP_SaberAIFinisherOn() && NPC->enemy && NPC->enemy->client
		&& (NPC->enemy->client->ps.blockPoints <= BLOCKPOINTS_THIRTY
			|| NPC->enemy->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
		&& (PM_SaberInParry(NPC->client->ps.saberMove) || PM_SaberInKnockaway(NPC->client->ps.saberMove))
		&& NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN
		&& NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY
		&& !(NPCInfo->scriptFlags & SCF_DONT_FIRE))
	{
		NPC->client->ps.weaponTime = 0;
		NPCInfo->shotTime = 0;
		NPC->attackDebounceTime = 0;
		NPC->client->ps.saberBlocked = BLOCKED_NONE;
		WeaponThink();
		return qtrue;
	}

	// g_saberAITurtleBreak: a player who has held block for 4.5 s gets a force push (8-12 s apart)
	if (WP_SaberAITurtleTime(NPC->enemy) >= 4500 && TIMER_Done(NPC, "turtleBreakPush")
		&& NPC->client->ps.forcePowersKnown & 1 << FP_PUSH && enemy_dist < 128
		&& !(NPCInfo->scriptFlags & SCF_DONT_FIRE))
	{
		TIMER_Set(NPC, "turtleBreakPush", Q_irand(8000, 12000));
		ForceThrow(NPC, qfalse);
		return qtrue;
	}
	// g_saberAIRhythm: the pause after a string of 2-3 swings (a riposte window still attacks)
	if (Jedi_RhythmHold(NPC) && NPC->client->ps.saberRiposteTime <= level.time)
	{
		return qfalse;
	}

	if (g_spskill->integer > 1 &&
		NPC->client->ps.forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_1 &&
		NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY &&
		NPC->enemy &&
		NPC->enemy->client &&
		NPC->enemy->client->ps.blockPoints > BLOCKPOINTS_HALF)
	{// smart NPCs can try to attack right out of a parry or knockaway if their enemy has high blockpoints
		if ((PM_SaberInParry(NPC->client->ps.saberMove) ||
			PM_SaberInKnockaway(NPC->client->ps.saberMove)) &&
			!npc_is_staff_style(NPC) &&
			!npc_is_dual_style(NPC) &&
			NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			// try to attack straight from a parry
			NPC->client->ps.weaponTime = 0;
			NPCInfo->shotTime = 0;
			NPC->attackDebounceTime = 0;
			NPC->client->ps.saberBlocked = BLOCKED_NONE;
			Jedi_AdjustSaberAnimLevel(NPC, Q_irand(SS_FAST, SS_MEDIUM)); // cinematic, harder hit to chew through block points
			WeaponThink();
			return qtrue;
		}
	}

	//try to hit them if we can
	if (!enemy_in_striking_range)
	{
		return qfalse;
	}

	if (!TIMER_Done(NPC, "parryTime"))
	{
		return qfalse;
	}

	if (NPCInfo->scriptFlags & SCF_DONT_FIRE)
	{
		//not allowed to attack
		return qfalse;
	}

	if (!(ucmd.buttons & BUTTON_ATTACK)
		&& !(ucmd.buttons & BUTTON_ALT_ATTACK)
		&& !(ucmd.buttons & BUTTON_FORCE_FOCUS))
	{
		//not already attacking
		if (CanShoot(NPC->enemy, NPC))
		{
			if (NPC->s.weapon == WP_SABER)
			{
				//Try to attack
				Jedi_FaceEnemy(qtrue);

				if (!PM_SaberInAttack(NPC->client->ps.saberMove) && !Jedi_SaberBusy(NPC))
				{
					if (NPC->health <= 30
						|| NPC->client->ps.forcePower < BLOCKPOINTS_THIRTY
						|| NPC->client->ps.blockPoints < BLOCKPOINTS_THIRTY)
					{
						// Back away while attacking...
						const int rand = irand(0, 100);

						if (rand < 20)
						{
							NPC->client->pers.cmd.rightmove = 64;
						}
						else if (rand < 40)
						{
							NPC->client->pers.cmd.rightmove = -64;
						}

						WeaponThink();

						if (rand > 90)
						{
							// Do a lunge, etc occasionally...
							NPC->client->pers.cmd.upmove = -127;
							NPC->client->pers.cmd.buttons |= BUTTON_ATTACK;
						}
					}
					else
					{
						const int rand = irand(0, 100);

						Jedi_Advance();

						if (rand < 20)
						{
							NPC->client->pers.cmd.rightmove = 64;
						}
						else if (rand < 40)
						{
							NPC->client->pers.cmd.rightmove = -64;
						}

						WeaponThink();

						if (rand > 90
							&& NPC->client->ps.blockPoints < BLOCKPOINTS_HALF)
						{
							// Do a lunge, etc occasionally...
							NPC->client->pers.cmd.upmove = -127;
							NPC->client->pers.cmd.buttons |= BUTTON_ATTACK;
						}
					}
				}
				else
				{
					//Try to attack
					WeaponThink();
				}
			}
			else
			{
				//Try to attack
				if (NPC->health <= 30
					|| NPC->client->ps.forcePower < BLOCKPOINTS_THIRTY
					|| NPC->client->ps.blockPoints < BLOCKPOINTS_THIRTY
					|| NPC->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HEAVYER)
				{
					// Back away while attacking...
					const int rand = irand(0, 100);

					if (!npc_is_jedi(NPC) && NPC->client->ps.weapon != WP_SABER)
					{
						// non Jedi handle their own attack/retreats...
						Jedi_Retreat();
					}

					if (npc_force_master(NPC) && NPC->client->ps.weapon != WP_SABER)
					{
						// non Jedi handle their own attack/retreats...
						Jedi_Retreat();
					}

					if (rand < 20)
					{
						NPC->client->pers.cmd.rightmove = 64;
					}
					else if (rand < 40)
					{
						NPC->client->pers.cmd.rightmove = -64;
					}

					WeaponThink();
				}
			}
		}
		else
		{
			//Try to attack
			WeaponThink();
		}
	}

	if (ucmd.buttons & BUTTON_ATTACK && !NPC_Jumping())
	{
		//attacking
		if (!ucmd.rightmove)
		{
			//not already strafing
			if (!Q_irand(0, 3))
			{
				//25% chance of doing this
				vec3_t right = { 0 }, dir2enemy = { 0 };

				AngleVectors(NPC->currentAngles, nullptr, right, nullptr);
				VectorSubtract(NPC->enemy->currentOrigin, NPC->currentAngles, dir2enemy);
				if (DotProduct(right, dir2enemy) > 0)
				{
					//he's to my right, strafe left
					if (NPC_MoveDirClear(ucmd.forwardmove, -127, qfalse))
					{
						ucmd.rightmove = -127;
						VectorClear(NPC->client->ps.moveDir);
					}
				}
				else
				{
					//he's to my left, strafe right
					if (NPC_MoveDirClear(ucmd.forwardmove, 127, qfalse))
					{
						ucmd.rightmove = 127;
						VectorClear(NPC->client->ps.moveDir);
					}
				}
			}
		}
		return qtrue;
	}

	return qfalse;
}

static qboolean Jedi_Jump(vec3_t dest, const int goal_ent_num)
{
	if (true)
	{
		float shot_speed = 300, best_impact_dist = Q3_INFINITE; //fireSpeed,
		vec3_t shot_vel = { 0 }, fail_case = { 0 };
		trace_t trace = { qfalse };
		trajectory_t tr{};
		int hit_count = 0;
		constexpr int max_hits = 7;
		vec3_t bottom = { 0 };

		while (hit_count < max_hits)
		{
			vec3_t target_dir = { 0 };
			VectorSubtract(dest, NPC->currentOrigin, target_dir);
			const float target_dist = VectorNormalize(target_dir);

			VectorScale(target_dir, shot_speed, shot_vel);
			float travel_time = target_dist / shot_speed;
			shot_vel[2] += travel_time * 0.5 * NPC->client->ps.gravity;

			if (!hit_count)
			{
				//save the first one as the worst case scenario
				VectorCopy(shot_vel, fail_case);
			}

			if (true)
			{
				vec3_t last_pos = { 0 };
				constexpr int time_step = 500;
				//do a rough trace of the path
				qboolean blocked = qfalse;

				VectorCopy(NPC->currentOrigin, tr.trBase);
				VectorCopy(shot_vel, tr.trDelta);
				tr.trType = TR_GRAVITY;
				tr.trTime = level.time;
				travel_time *= 1000.0f;
				VectorCopy(NPC->currentOrigin, last_pos);

				for (int elapsed_time = time_step; elapsed_time < floor(travel_time) + time_step; elapsed_time +=
					time_step)
				{
					vec3_t test_pos = { 0 };
					if (static_cast<float>(elapsed_time) > travel_time)
					{
						//cap it
						elapsed_time = floor(travel_time);
					}
					EvaluateTrajectory(&tr, level.time + elapsed_time, test_pos);
					if (test_pos[2] < last_pos[2])
					{
						//going down, ignore botclip
						gi.trace(&trace, last_pos, NPC->mins, NPC->maxs, test_pos, NPC->s.number, NPC->clipmask,
							G2_NOCOLLIDE, 0);
					}
					else
					{
						//going up, check for botclip
						gi.trace(&trace, last_pos, NPC->mins, NPC->maxs, test_pos, NPC->s.number,
							NPC->clipmask | CONTENTS_BOTCLIP, G2_NOCOLLIDE, 0);
					}

					if (trace.allsolid || trace.startsolid)
					{
						blocked = qtrue;
						break;
					}
					if (trace.fraction < 1.0f)
					{
						//hit something
						if (trace.entityNum == goal_ent_num)
						{
							break;
						}
						if (trace.contents & CONTENTS_BOTCLIP)
						{
							//hit a do-not-enter brush
							blocked = qtrue;
							break;
						}
						if (trace.plane.normal[2] > 0.7 && DistanceSquared(trace.endpos, dest) < 4096)
							//hit within 64 of desired location, should be okay
						{
							//close enough!
							break;
						}
						const float impact_dist = DistanceSquared(trace.endpos, dest);
						if (impact_dist < best_impact_dist)
						{
							best_impact_dist = impact_dist;
							VectorCopy(shot_vel, fail_case);
						}
						blocked = qtrue;
						break;
					}
					if (elapsed_time == floor(travel_time))
					{
						//reached end, all clear
						if (trace.fraction >= 1.0f)
						{
							VectorCopy(trace.endpos, bottom);
							bottom[2] -= 128;
							gi.trace(&trace, trace.endpos, NPC->mins, NPC->maxs, bottom, NPC->s.number, NPC->clipmask,
								G2_NOCOLLIDE, 0);
							if (trace.fraction >= 1.0f)
							{
								//would fall too far
								blocked = qtrue;
							}
						}
						break;
					}
					//all clear, try next slice
					VectorCopy(test_pos, last_pos);
				}
				if (blocked)
				{
					hit_count++;
					shot_speed = 300 + (hit_count - 2) * 100;
					if (hit_count >= 2)
					{
						//skip 300 since that was the first value we tested
						shot_speed += 100;
					}
				}
				else
				{
					//made it!
					break;
				}
			}
		}

		if (hit_count >= max_hits)
		{
			VectorCopy(fail_case, NPC->client->ps.velocity);
		}
		VectorCopy(shot_vel, NPC->client->ps.velocity);
	}
	return qtrue;
}

static qboolean Jedi_TryJump(const gentity_t* goal)
{
	if (NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
	{
		return qfalse;
	}
	if (TIMER_Done(NPC, "jumpChaseDebounce"))
	{
		if (!goal->client || goal->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			if (!PM_InKnockDown(&NPC->client->ps) && !PM_InRoll(&NPC->client->ps))
			{
				//enemy is on terra firma
				vec3_t goal_diff = { 0 };
				VectorSubtract(goal->currentOrigin, NPC->currentOrigin, goal_diff);
				const float goal_z_diff = goal_diff[2];
				goal_diff[2] = 0;
				const float goal_xy_dist = VectorNormalize(goal_diff);
				if (goal_xy_dist < 550 && goal_z_diff > -400)
				{
					qboolean debounce = qfalse;
					if (NPC->health < 150 && (NPC->health < 30 && goal_z_diff < 0 || goal_z_diff < -128))
					{
						//don't jump, just walk off... doesn't help with ledges, though
						debounce = qtrue;
					}
					else if (goal_z_diff < 32 && goal_xy_dist < 200)
					{
						//what is their ideal jump height?
						ucmd.upmove = 127;
						debounce = qtrue;
					}
					else
					{
						if (goal_z_diff > 0 || goal_xy_dist > 128)
						{
							//Fake a force-jump
							//Screw it, just do my own calc & throw
							vec3_t dest = { 0 };
							VectorCopy(goal->currentOrigin, dest);
							if (goal == NPC->enemy)
							{
								int side_try = 0;
								while (side_try < 10)
								{
									//FIXME: make it so it doesn't try the same spot again?
									if (Q_irand(0, 1))
									{
										dest[0] += NPC->enemy->maxs[0] * 1.25;
									}
									else
									{
										dest[0] += NPC->enemy->mins[0] * 1.25;
									}
									if (Q_irand(0, 1))
									{
										dest[1] += NPC->enemy->maxs[1] * 1.25;
									}
									else
									{
										dest[1] += NPC->enemy->mins[1] * 1.25;
									}
									trace_t trace = { qfalse };
									vec3_t bottom = { 0 };
									VectorCopy(dest, bottom);
									bottom[2] -= 128;
									gi.trace(&trace, dest, NPC->mins, NPC->maxs, bottom, goal->s.number, NPC->clipmask,
										G2_NOCOLLIDE, 0);
									if (trace.fraction < 1.0f)
									{
										//hit floor, okay to land here
										break;
									}
									side_try++;
								}
								if (side_try >= 10)
								{
									//screw it, just jump right at him?
									VectorCopy(goal->currentOrigin, dest);
								}
							}
							if (Jedi_Jump(dest, goal->s.number))
							{
								{
									int jump_anim = 0;
									if ((NPC->client->NPC_class == CLASS_BOBAFETT ||
										NPC->client->NPC_class == CLASS_MANDO)
										|| (NPCInfo->rank != RANK_CREWMAN && NPCInfo->rank <= RANK_LT_JG))
									{
										//can't do acrobatics
										jump_anim = BOTH_FORCEJUMP1;
									}
									else
									{
										jump_anim = BOTH_FLIP_F;
									}
									NPC_SetAnim(NPC, SETANIM_BOTH, jump_anim,
										SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}

								NPC->client->ps.forceJumpZStart = NPC->currentOrigin[2];
								NPC->client->ps.pm_flags |= PMF_JUMPING;

								NPC->client->ps.weaponTime = NPC->client->ps.torsoAnimTimer;
								NPC->client->ps.forcePowersActive |= 1 << FP_LEVITATION;

								if (NPC->client->NPC_class == CLASS_BOBAFETT ||
									NPC->client->NPC_class == CLASS_MANDO)
								{
									G_SoundOnEnt(NPC, CHAN_ITEM, "sound/boba/jeton.wav");
									NPC->client->jetPackTime = level.time + Q_irand(1000, 3000);
								}
								else
								{
									if (NPC->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
									{
										//short burst
										G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
									}
									else
									{
										//holding it
										G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/jump.mp3");
									}
								}

								TIMER_Set(NPC, "forceJumpChasing", Q_irand(2000, 3000));
								debounce = qtrue;
							}
						}
					}
					if (debounce)
					{
						//Don't jump again for another 2 to 5 seconds
						TIMER_Set(NPC, "jumpChaseDebounce", Q_irand(2000, 5000));
						ucmd.forwardmove = 127;
						VectorClear(NPC->client->ps.moveDir);
						TIMER_Set(NPC, "duck", -level.time);
						return qtrue;
					}
				}
			}
		}
	}
	return qfalse;
}

static qboolean Jedi_Jumping(const gentity_t* goal)
{
	if (!TIMER_Done(NPC, "forceJumpChasing") && goal)
	{
		//force-jumping at the enemy
		if (!(NPC->client->ps.pm_flags & PMF_JUMPING)
			&& !(NPC->client->ps.pm_flags & PMF_TRIGGER_PUSHED))
		{
			//landed
			TIMER_Set(NPC, "forceJumpChasing", 0);
		}
		else
		{
			NPC_FaceEntity(goal, qtrue);
			return qtrue;
		}
	}
	return qfalse;
}

extern void G_UcmdMoveForDir(const gentity_t* self, usercmd_t* cmd, vec3_t dir);
extern qboolean PM_KickingAnim(int anim);

static void Jedi_CheckEnemyMovement(const float enemy_dist)
{
	if (!NPC->enemy || !NPC->enemy->client)
	{
		return;
	}

	if (!(NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(NPC)))
	{
		if (PM_KickingAnim(NPC->enemy->client->ps.legsAnim)
			&& NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
			//FIXME: I'm relatively close to him
			&& (NPC->enemy->client->ps.legsAnim == BOTH_A7_KICK_RL
				|| NPC->enemy->client->ps.legsAnim == BOTH_A7_KICK_BF
				|| NPC->enemy->client->ps.legsAnim == BOTH_A7_KICK_S
				|| NPC->enemy->enemy && NPC->enemy->enemy == NPC)
			)
		{
			//run into the kick!
			ucmd.forwardmove = ucmd.rightmove = ucmd.upmove = 0;
			VectorClear(NPC->client->ps.moveDir);
			Jedi_Advance();
		}
		else if (NPC->enemy->client->ps.torsoAnim == BOTH_A7_HILT
			|| NPC->enemy->client->ps.torsoAnim == BOTH_SLAP_R
			|| NPC->enemy->client->ps.torsoAnim == BOTH_SLAP_L
			&& NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//run into the hilt bash
			//FIXME : only if in front!
			ucmd.forwardmove = ucmd.rightmove = ucmd.upmove = 0;
			VectorClear(NPC->client->ps.moveDir);
			Jedi_Advance();
		}
		else if ((NPC->enemy->client->ps.torsoAnim == BOTH_A6_FB
			|| NPC->enemy->client->ps.torsoAnim == BOTH_A6_LR)
			&& NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//run into the attack
			//FIXME : only if on R/L or F/B?
			ucmd.forwardmove = ucmd.rightmove = ucmd.upmove = 0;
			VectorClear(NPC->client->ps.moveDir);
			Jedi_Advance();
		}
		else if (NPC->enemy->enemy && NPC->enemy->enemy == NPC)
		{
			//enemy is mad at *me*
			if (NPC->enemy->client->ps.legsAnim == BOTH_JUMPFLIPSLASHDOWN1
				|| NPC->enemy->client->ps.legsAnim == BOTH_JUMPFLIPSTABDOWN
				|| NPC->enemy->client->ps.legsAnim == BOTH_FLIP_ATTACK7)
			{
				//enemy is flipping over me
				if (Q_irand(0, NPCInfo->rank) < RANK_LT)
				{
					//be nice and stand still for him...
					ucmd.forwardmove = ucmd.rightmove = ucmd.upmove = 0;
					VectorClear(NPC->client->ps.moveDir);
					NPC->client->ps.forceJumpCharge = 0;
					TIMER_Set(NPC, "strafeLeft", -1);
					TIMER_Set(NPC, "strafeRight", -1);
					TIMER_Set(NPC, "noStrafe", Q_irand(500, 1000));
					TIMER_Set(NPC, "movenone", Q_irand(500, 1000));
					TIMER_Set(NPC, "movecenter", Q_irand(500, 1000));
				}
			}
			else if (NPC->enemy->client->ps.legsAnim == BOTH_WALL_FLIP_BACK1
				|| NPC->enemy->client->ps.legsAnim == BOTH_WALL_FLIP_RIGHT
				|| NPC->enemy->client->ps.legsAnim == BOTH_WALL_FLIP_LEFT
				|| NPC->enemy->client->ps.legsAnim == BOTH_WALL_RUN_LEFT_FLIP
				|| NPC->enemy->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT_FLIP)
			{
				//he's flipping off a wall
				if (NPC->enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
				{
					//still in air
					if (enemy_dist < 256)
					{
						//close
						if (Q_irand(0, NPCInfo->rank) < RANK_LT)
						{
							//be nice and stand still for him...
							//stop current movement
							ucmd.forwardmove = ucmd.rightmove = ucmd.upmove = 0;
							VectorClear(NPC->client->ps.moveDir);
							NPC->client->ps.forceJumpCharge = 0;
							TIMER_Set(NPC, "strafeLeft", -1);
							TIMER_Set(NPC, "strafeRight", -1);
							TIMER_Set(NPC, "noStrafe", Q_irand(500, 1000));
							TIMER_Set(NPC, "noturn", Q_irand(250, 500) * (3 - g_spskill->integer));

							vec3_t enemyFwd = { 0 }, dest = { 0 }, dir = { 0 };

							VectorCopy(NPC->enemy->client->ps.velocity, enemyFwd);
							VectorNormalize(enemyFwd);
							VectorMA(NPC->enemy->currentOrigin, -64, enemyFwd, dest);
							VectorSubtract(dest, NPC->currentOrigin, dir);
							if (VectorNormalize(dir) > 32)
							{
								G_UcmdMoveForDir(NPC, &ucmd, dir);
							}
							else
							{
								TIMER_Set(NPC, "movenone", Q_irand(500, 1000));
								TIMER_Set(NPC, "movecenter", Q_irand(500, 1000));
							}
						}
					}
				}
			}
			else if (NPC->enemy->client->ps.legsAnim == BOTH_A2_STABBACK1 ||
				NPC->enemy->client->ps.legsAnim == BOTH_A2_STABBACK1B)
			{
				//he's stabbing backwards
				if (enemy_dist < 256 && enemy_dist > 64)
				{
					//close
					if (!InFront(NPC->currentOrigin, NPC->enemy->currentOrigin, NPC->enemy->currentAngles, 0.0f))
					{
						//behind him
						if (!Q_irand(0, NPCInfo->rank))
						{
							//be nice and stand still for him...
							//stop current movement
							ucmd.forwardmove = ucmd.rightmove = ucmd.upmove = 0;
							VectorClear(NPC->client->ps.moveDir);
							NPC->client->ps.forceJumpCharge = 0;
							TIMER_Set(NPC, "strafeLeft", -1);
							TIMER_Set(NPC, "strafeRight", -1);
							TIMER_Set(NPC, "noStrafe", Q_irand(500, 1000));

							vec3_t enemyFwd = { 0 }, dest = { 0 }, dir = { 0 };

							AngleVectors(NPC->enemy->currentAngles, enemyFwd, nullptr, nullptr);
							VectorMA(NPC->enemy->currentOrigin, -32, enemyFwd, dest);
							VectorSubtract(dest, NPC->currentOrigin, dir);
							if (VectorNormalize(dir) > 64)
							{
								G_UcmdMoveForDir(NPC, &ucmd, dir);
							}
							else
							{
								TIMER_Set(NPC, "movenone", Q_irand(500, 1000));
								TIMER_Set(NPC, "movecenter", Q_irand(500, 1000));
							}
						}
					}
				}
			}
		}
	}
}

static void Jedi_CheckJumps()
{
	if (NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
	{
		NPC->client->ps.forceJumpCharge = 0;
		ucmd.upmove = 0;
		return;
	}
	vec3_t jump_vel = { 0, 0, 0 };

	if (NPC->client->ps.forceJumpCharge)
	{
		WP_GetVelocityForForceJump(NPC, jump_vel, &ucmd);
	}
	else if (ucmd.upmove > 0)
	{
		VectorCopy(NPC->client->ps.velocity, jump_vel);
		jump_vel[2] = JUMP_VELOCITY;
	}
	else
	{
		return;
	}
	if (!jump_vel[0] && !jump_vel[1])
	{
		return;
	}
	//Now predict where this is going
	//in steps, keep evaluating the trajectory until the new z pos is <= than current z pos, trace down from there
	trace_t trace = { qfalse };
	trajectory_t tr{};
	vec3_t last_pos = { 0 }, bottom = { 0 };

	VectorCopy(NPC->currentOrigin, tr.trBase);
	VectorCopy(jump_vel, tr.trDelta);
	tr.trType = TR_GRAVITY;
	tr.trTime = level.time;
	VectorCopy(NPC->currentOrigin, last_pos);

	//This may be kind of wasteful, especially on long throws... use larger steps?  Divide the travelTime into a certain hard number of slices?  Trace just to apex and down?
	for (int elapsed_time = 500; elapsed_time <= 4000; elapsed_time += 500)
	{
		vec3_t test_pos = { 0 };
		EvaluateTrajectory(&tr, level.time + elapsed_time, test_pos);
		if (test_pos[2] < last_pos[2])
		{
			//going down, don't check for BOTCLIP
			gi.trace(&trace, last_pos, NPC->mins, NPC->maxs, test_pos, NPC->s.number, NPC->clipmask,
				static_cast<EG2_Collision>(0), 0); //FIXME: include CONTENTS_BOTCLIP?
		}
		else
		{
			//going up, check for BOTCLIP
			gi.trace(&trace, last_pos, NPC->mins, NPC->maxs, test_pos, NPC->s.number, NPC->clipmask | CONTENTS_BOTCLIP,
				static_cast<EG2_Collision>(0), 0);
		}
		if (trace.allsolid || trace.startsolid)
		{
			goto jump_unsafe;
		}
		if (trace.fraction < 1.0f)
		{
			//hit something
			if (trace.contents & CONTENTS_BOTCLIP)
			{
				//hit a do-not-enter brush
				goto jump_unsafe;
			}
			//FIXME: trace through func_glass?
			break;
		}
		VectorCopy(test_pos, last_pos);
	}
	//okay, reached end of jump, now trace down from here for a floor
	VectorCopy(trace.endpos, bottom);
	if (bottom[2] > NPC->currentOrigin[2])
	{
		//only care about dist down from current height or lower
		bottom[2] = NPC->currentOrigin[2];
	}
	else if (NPC->currentOrigin[2] - bottom[2] > 400)
	{
		//whoa, long drop, don't do it!
		//probably no floor at end of jump, so don't jump
		goto jump_unsafe;
	}
	bottom[2] -= 128;
	gi.trace(&trace, trace.endpos, NPC->mins, NPC->maxs, bottom, NPC->s.number, NPC->clipmask,
		static_cast<EG2_Collision>(0), 0);
	if (trace.allsolid || trace.startsolid || trace.fraction < 1.0f)
	{
		//hit ground!
		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			//landed on an ent
			const gentity_t* groundEnt = &g_entities[trace.entityNum];
			if (groundEnt->svFlags & SVF_GLASS_BRUSH)
			{
				//don't land on breakable glass!
				goto jump_unsafe;
			}
		}
		return;
	}
jump_unsafe:
	//probably no floor at end of jump, so don't jump
	NPC->client->ps.forceJumpCharge = 0;
	ucmd.upmove = 0;
}

extern void RT_JetPackEffect(int duration);

void RT_CheckJump()
{
	int jump_ent_num = ENTITYNUM_NONE;
	vec3_t jump_pos = { 0, 0, 0 };

	if (!NPCInfo->goalEntity)
	{
		if (NPC->enemy)
		{
			//FIXME: debounce this?
			if (TIMER_Done(NPC, "roamTime")
				&& Q_irand(0, 9))
			{
				//okay to try to find another spot to be
				int cp_flags = CP_CLEAR | CP_HAS_ROUTE; //must have a clear shot at enemy
				const float enemy_dist_sq = DistanceHorizontalSquared(NPC->currentOrigin, NPC->enemy->currentOrigin);
				//FIXME: base these ranges on weapon
				if (enemy_dist_sq > 2048 * 2048)
				{
					//hmm, close in?
					cp_flags |= CP_APPROACH_ENEMY;
				}
				else if (enemy_dist_sq < 256 * 256)
				{
					//back off!
					cp_flags |= CP_RETREAT;
				}
				int send_flags = cp_flags;
				int cp = NPC_FindCombatPointRetry(NPC->currentOrigin,
					NPC->currentOrigin,
					NPC->currentOrigin,
					&send_flags,
					256,
					NPCInfo->lastFailedCombatPoint);
				if (cp == -1)
				{
					//try again, no route needed since we can rocket-jump to it!
					cp_flags &= ~CP_HAS_ROUTE;
					cp = NPC_FindCombatPointRetry(NPC->currentOrigin,
						NPC->currentOrigin,
						NPC->currentOrigin,
						&cp_flags,
						256,
						NPCInfo->lastFailedCombatPoint);
				}
				if (cp != -1)
				{
					NPC_SetMoveGoal(NPC, level.combatPoints[cp].origin, 8, qtrue, cp);
				}
				else
				{
					jump_ent_num = NPC->enemy->s.number;
					VectorCopy(NPC->enemy->currentOrigin, jump_pos);
				}
				TIMER_Set(NPC, "roamTime", Q_irand(3000, 12000));
			}
			else
			{
				jump_ent_num = NPC->enemy->s.number;
				VectorCopy(NPC->enemy->currentOrigin, jump_pos);
			}
		}
		else
		{
			return;
		}
	}
	else
	{
		jump_ent_num = NPCInfo->goalEntity->s.number;
		VectorCopy(NPCInfo->goalEntity->currentOrigin, jump_pos);
	}
	vec3_t vec2_goal = { 0 };
	VectorSubtract(jump_pos, NPC->currentOrigin, vec2_goal);
	if (fabs(vec2_goal[2]) < 32)
	{
		//not a big height diff, see how far it is
		vec2_goal[2] = 0;
		if (VectorLengthSquared(vec2_goal) < 256 * 256)
		{
			//too close!  Don't rocket-jump to it...
			return;
		}
	}
	//If we can't get straight at him
	if (!Jedi_ClearPathToSpot(jump_pos, jump_ent_num))
	{
		//hunt him down
		if ((NPC_ClearLOS(NPC->enemy) || NPCInfo->enemyLastSeenTime > level.time - 500)
			&& InFOV(jump_pos, NPC->currentOrigin, NPC->client->ps.viewangles, 20, 60))
		{
			if (NPC_TryJump(jump_pos)) // Rocket Trooper
			{
				//just do the jetpack effect for a litte bit
				RT_JetPackEffect(Q_irand(800, 1500));
				return;
			}
		}

		if (Jedi_Hunt() && !(NPCInfo->aiFlags & NPCAI_BLOCKED))
		{
			//can macro-navigate to him
			return;
		}
		//try to find a waypoint that can see enemy, jump from there
		if (STEER::HasBeenBlockedFor(NPC, 2000))
		{
			//try to jump to the blockedTargetPosition
			if (NPC_TryJump(NPCInfo->blockedTargetPosition)) // Rocket Trooper
			{
				//just do the jetpack effect for a litte bit
				RT_JetPackEffect(Q_irand(800, 1500));
			}
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////

// 2026-11-15 (DH, item 367, g_saberAIStabDown 1): a saber NPC whose enemy is knocked down goes in for the ground
// stab (LS_STABDOWN*) instead of standing over him. Before, the stab only came by chance: only when the AI happened to
// swing, only when a rank roll in PM_CheckStabDown passed (low ranks almost never), never for ensign / civilian ranks
// (PM_NPCSaberAttackFromQuad), and Jedi_HoldAtSaberReach took out the walk-in, so the NPC stood and watched.
// Fair and cinematic: a new knockdown is noticed after a short reaction time (easy 0.9 s .. hard 0.25 s, + 0-0.2 s),
// one try, then 1.5 - 2.5 s before the next; the stab has the usual range, facing and height checks, and a player
// on the ground can still roll or get up (PM_CheckStabDown only holds NPC victims down).
extern qboolean PM_InKnockDownOnGround(playerState_t* ps);
extern qboolean PM_InGetUpNoRoll(const playerState_t* ps);
extern cvar_t* g_saberAIStabDown;

// qtrue while this NPC is going for a ground stab: PM_CheckStabDown and PM_NPCSaberAttackFromQuad then skip
// their rank rolls, and Jedi_HoldAtSaberReach lets him step up to the body
qboolean Jedi_StabDownWanted(gentity_t* self)
{
	if (!g_saberAIStabDown || !g_saberAIStabDown->integer || !self || !self->NPC || !self->client)
	{
		return qfalse;
	}
	return TIMER_Done(self, "stabDownGo") ? qfalse : qtrue;
}

static qboolean Jedi_TryStabDownEnemy()
{
	if (!g_saberAIStabDown || !g_saberAIStabDown->integer || !NPC || !NPC->client || !NPCInfo)
	{
		return qfalse;
	}

	gentity_t* enemy = NPC->enemy;
	playerState_t* ps = &NPC->client->ps;

	if (!enemy || !enemy->client || enemy->health <= 0
		|| !PM_InKnockDownOnGround(&enemy->client->ps) //not lying on the ground
		|| PM_InGetUpNoRoll(&enemy->client->ps) //already getting up
		|| ps->weapon != WP_SABER || !ps->SaberActive() || ps->saberInFlight
		|| (ps->saber[0].saberFlags & SFL_NO_STABDOWN)
		|| (ps->dualSabers && (ps->saber[1].saberFlags & SFL_NO_STABDOWN))
		|| in_camera
		|| (NPCInfo->scriptFlags & SCF_DONT_FIRE)
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| ps->saberLockTime > level.time
		|| Jedi_CultistDestroyer(NPC))
	{
		TIMER_Set(NPC, "stabDownGo", -level.time);
		return qfalse;
	}

	// he has to lie about on my level (PM_CheckStabDown: no more than 20 above me) and not too far away
	const float z_diff = enemy->currentOrigin[2] - NPC->currentOrigin[2];
	vec3_t to_enemy = { 0 };
	VectorSubtract(enemy->currentOrigin, NPC->currentOrigin, to_enemy);
	to_enemy[2] = 0;
	const float edge_dist = VectorNormalize(to_enemy) - (NPC->maxs[0] + enemy->maxs[0]);

	if (z_diff > 20.0f || z_diff < -48.0f || edge_dist > 256.0f)
	{
		TIMER_Set(NPC, "stabDownGo", -level.time);
		return qfalse;
	}

	// a new knockdown: react after a moment (stabDownSeen runs out 0.3 s after he was last seen down)
	if (TIMER_Done(NPC, "stabDownSeen"))
	{
		static constexpr int react_time[4] = { 900, 600, 400, 250 };
		const int skill = G_DynSkill(g_spskill->integer < 0 ? 0 : g_spskill->integer > 3 ? 3 : g_spskill->integer);
		TIMER_Set(NPC, "stabDownReact", react_time[skill] + Q_irand(0, 200));
	}
	TIMER_Set(NPC, "stabDownSeen", 300);

	if (!TIMER_Done(NPC, "stabDownReact") || !TIMER_Done(NPC, "stabDownCooldown"))
	{
		return qfalse;
	}

	TIMER_Set(NPC, "stabDownGo", 500);

	// Jedi_Combat returns right after this, so keep the enemy's last seen spot current here
	VectorCopy(enemy->currentOrigin, NPCInfo->enemyLastSeenLocation);
	NPCInfo->enemyLastSeenTime = level.time;

	// face him and close in: no strafing, no jumping, no block stance
	Jedi_FaceEnemy(qtrue);
	NPC_UpdateAngles(qtrue, qtrue);
	VectorClear(ps->moveDir);
	ps->ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);
	ucmd.buttons &= ~(BUTTON_BLOCK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS);
	ucmd.rightmove = 0;
	ucmd.upmove = 0;
	ucmd.forwardmove = edge_dist > 16.0f ? 127 : 0;
	if (edge_dist > 96.0f)
	{
		ucmd.buttons &= ~BUTTON_WALKING;
	}
	else
	{
		ucmd.buttons |= BUTTON_WALKING;
	}

	vec3_t fwd = { 0 };
	const vec3_t yaw_angles = { 0, ps->viewangles[YAW], 0 };
	AngleVectors(yaw_angles, fwd, nullptr, nullptr);

	if (edge_dist <= 64.0f
		&& DotProduct(fwd, to_enemy) > 0.8f
		&& ps->weaponTime <= 0
		&& !PM_SaberInAttack(ps->saberMove)
		&& !PM_SaberInStart(ps->saberMove))
	{//in reach and facing him: stab down
		ucmd.buttons |= BUTTON_ATTACK;
		TIMER_Set(NPC, "stabDownCooldown", Q_irand(1500, 2500));

		if (d_JediAI->integer || g_DebugSaberCombat->integer)
		{
			gi.Printf(S_COLOR_GREEN"%s: enemy is down, stab down (%.0f away)\n", NPC->NPC_type, edge_dist);
		}
	}
	return qtrue;
}

// 2026-11-15 (DH, item 369, g_saberAIDFA 1): saber NPCs use the death-from-above jump attacks (strong style overhead
// slash LS_A_JUMP_T__B_ / LS_A_JUMP_PALP_, medium flip slash LS_A_FLIP_SLASH, fast / tavion flip stab LS_A_FLIP_STAB)
// with thought instead of by chance. Before, an NPC got one only when a random jump happened to come with an attack
// (33 % roll, PM_CheckFlipOverAttackMove / PM_CheckJumpForwardAttackMove), from the random kill-move table, or as a
// "jump-in" from 350+ units with no jump at all, so DFAs came at random moments and mostly whiffed.
// Now an NPC leaps only when it pays off: right distance (16 - 112 units edge to edge, same level, clear path), and the
// enemy is open: guard broken, staggered, his swing bounced off, recovering from his swing, worn down (block points
// under 30), worn out from swing spam, back turned, or no saber. Never into his swing or his wind-up, never at a fresh
// blocker holding guard, never while my own blocked swing has to wait for his block cycle (item 315).
// A new opening is noticed after a reaction time (easy 0.7 s .. hard 0.25 s, + 0-0.15 s), then one roll by opening
// quality x rank x skill; a failed roll waits 1.5 - 2.5 s, a DFA 4 - 12 s (shorter on harder skill). A missed DFA keeps
// its long landing recovery, which is the punish window.
extern cvar_t* g_saberAIDFA;
extern qboolean PM_StaggerAnim(int anim);
extern qboolean PM_SaberInTransitionAny(int move);

// qtrue while this NPC commits to a DFA: bg_pmove.cpp PM_NPCSmartDFAMove then gives him the DFA for his style, and
// the old random NPC DFA paths stay shut while g_saberAIDFA is on
static qboolean Jedi_SmartDFAOn()
{
	if (!g_saberAIDFA || !g_saberAIDFA->integer)
	{
		return qfalse;
	}
	return qtrue;
}

qboolean Jedi_DFAWanted(gentity_t* self)
{
	if (!Jedi_SmartDFAOn() || !self || !self->NPC || !self->client)
	{
		return qfalse;
	}
	return TIMER_Done(self, "dfaGo") ? qfalse : qtrue;
}

// how good a DFA chance the enemy gives right now: 0 none, 1 slight, 2 good, 3 wide open
static int Jedi_DFAEnemyOpening(gentity_t* enemy, const char** why)
{
	playerState_t* eps = &enemy->client->ps;

	if (enemy->s.weapon != WP_SABER || !eps->SaberActive() || eps->saberInFlight)
	{//can't parry a saber coming down on him
		*why = "no saber up";
		return 1;
	}
	if (PM_SaberInBrokenParry(eps->saberMove))
	{
		*why = "guard broken";
		return 3;
	}
	if (PM_StaggerAnim(eps->torsoAnim) || PM_StaggerAnim(eps->legsAnim))
	{
		*why = "staggered";
		return 3;
	}
	if (PM_SaberInStart(eps->saberMove) || PM_SaberInAttack(eps->saberMove)
		|| PM_SaberInSpecialAttack(eps->torsoAnim))
	{//never leap into his swing
		return 0;
	}
	if (PM_SaberInBounce(eps->saberMove))
	{
		*why = "his swing bounced";
		return 3;
	}
	if (eps->blockPoints < BLOCKPOINTS_THIRTY)
	{
		*why = "low block points";
		return 2;
	}
	if (eps->saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
	{//a swing spammer: make him pay
		*why = "worn out";
		return 2;
	}
	if (WP_SaberAIEnemyTurtling(enemy))
	{//a fresh blocker holding his guard: a DFA would just be blocked
		return 0;
	}
	vec3_t enemy_angles = { 0 };
	VectorSet(enemy_angles, 0, eps->viewangles[YAW], 0);
	if (!InFront(NPC->currentOrigin, enemy->currentOrigin, enemy_angles, -0.2f))
	{
		*why = "back turned";
		return 2;
	}
	if (PM_SaberInReturn(eps->saberMove))
	{
		*why = "recovering from his swing";
		return 1;
	}
	return 0;
}

static qboolean Jedi_TryDFA()
{
	if (!Jedi_SmartDFAOn() || !NPC || !NPC->client || !NPCInfo)
	{
		return qfalse;
	}
	gentity_t* enemy = NPC->enemy;
	playerState_t* ps = &NPC->client->ps;

	// my style has an overhead DFA: strong / desann / blaster leap slash, medium flip slash, fast / tavion flip stab
	const qboolean dfa_style = !ps->dualSabers
		&& (ps->saberAnimLevel == SS_STRONG || ps->saberAnimLevel == SS_DESANN || ps->saberAnimLevel == SS_BLASTER
			|| ps->saberAnimLevel == SS_MEDIUM || ps->saberAnimLevel == SS_FAST || ps->saberAnimLevel == SS_TAVION)
		? qtrue : qfalse;

	if (!dfa_style
		|| !enemy || !enemy->client || enemy->health <= 0
		|| enemy->client->ps.groundEntityNum == ENTITYNUM_NONE //he's in the air
		|| PM_InKnockDown(&enemy->client->ps) || PM_InRoll(&enemy->client->ps) //the ground stab (item 367) is for that
		|| enemy->maxs[2] <= 12 //too low to leap at
		|| ps->weapon != WP_SABER || !ps->SaberActive() || ps->saberInFlight
		|| ps->saber[0].jumpAtkFwdMove == LS_NONE //this saber cancels the jump attack
		|| ps->forcePowerLevel[FP_LEVITATION] <= FORCE_LEVEL_1 //can't force jump
		|| ps->forceRageRecoveryTime > level.time
		|| (NPC->flags & FL_LOCK_PLAYER_WEAPONS)
		|| NPCInfo->rank == RANK_CIVILIAN || NPCInfo->rank == RANK_ENSIGN //never did specials
		|| in_camera
		|| (NPCInfo->scriptFlags & SCF_DONT_FIRE)
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| PM_StaggerAnim(ps->torsoAnim) || PM_SaberInBrokenParry(ps->saberMove)
		|| ps->saberLockTime > level.time
		|| Jedi_CultistDestroyer(NPC)
		|| Jedi_WaitForBlockCycle())
	{
		TIMER_Set(NPC, "dfaGo", -level.time);
		return qfalse;
	}

	if (!TIMER_Done(NPC, "dfaGo"))
	{//committed last frame: the jump is on its way
		return qfalse;
	}

	// distance edge to edge, same level
	const float z_diff = enemy->currentOrigin[2] - NPC->currentOrigin[2];
	vec3_t to_enemy = { 0 };
	VectorSubtract(enemy->currentOrigin, NPC->currentOrigin, to_enemy);
	to_enemy[2] = 0;
	const float edge_dist = VectorNormalize(to_enemy) - (NPC->maxs[0] + enemy->maxs[0]);

	const char* why = "";
	const int opening = edge_dist >= 16.0f && edge_dist <= 112.0f && z_diff <= 32.0f && z_diff >= -24.0f
		? Jedi_DFAEnemyOpening(enemy, &why) : 0;

	if (!opening)
	{
		return qfalse;
	}

	// a new opening: react after a moment (dfaSeen runs out 0.3 s after it was last seen)
	const int skill = G_DynSkill(g_spskill->integer < 0 ? 0 : g_spskill->integer > 3 ? 3 : g_spskill->integer);
	if (TIMER_Done(NPC, "dfaSeen"))
	{
		static constexpr int react_time[4] = { 700, 500, 350, 250 };
		TIMER_Set(NPC, "dfaReact", react_time[skill] + Q_irand(0, 150));
		TIMER_Set(NPC, "dfaArmed", -level.time);
	}
	TIMER_Set(NPC, "dfaSeen", 300);

	if (!TIMER_Done(NPC, "dfaReact") || !TIMER_Done(NPC, "dfaCooldown"))
	{
		return qfalse;
	}

	// one roll per opening: quality x rank x skill
	int rank_pct = 0;
	switch (NPCInfo->rank)
	{
	case RANK_CREWMAN: rank_pct = 80; break; //acrobats
	case RANK_LT_JG: rank_pct = 35; break;
	case RANK_LT: rank_pct = 50; break;
	case RANK_LT_COMM: rank_pct = 65; break;
	case RANK_COMMANDER: rank_pct = 80; break;
	case RANK_CAPTAIN: rank_pct = 100; break;
	default: rank_pct = 0; break;
	}
	static constexpr int skill_pct[4] = { 50, 75, 100, 115 };
	static constexpr int opening_pct[4] = { 0, 30, 60, 90 };
	const int chance = opening_pct[opening] * rank_pct / 100 * skill_pct[skill] / 100;

	if (TIMER_Done(NPC, "dfaArmed"))
	{//not decided yet
		if (!TIMER_Done(NPC, "dfaRolled"))
		{
			return qfalse;
		}
		if (Q_irand(1, 100) > chance)
		{
			TIMER_Set(NPC, "dfaRolled", Q_irand(1500, 2500));
			return qfalse;
		}
		TIMER_Set(NPC, "dfaArmed", 800); //decided: leap as soon as I'm ready, while the opening lasts
	}

	// a clear path for the leap: nothing between us at jump height, room above me
	trace_t trace = { qfalse };
	vec3_t start = { 0 }, end = { 0 };
	VectorCopy(NPC->currentOrigin, start);
	start[2] += 24.0f;
	VectorCopy(enemy->currentOrigin, end);
	end[2] += 24.0f;
	gi.trace(&trace, start, NPC->mins, NPC->maxs, end, NPC->s.number, NPC->clipmask, static_cast<EG2_Collision>(0), 0);
	if (trace.allsolid || trace.startsolid || (trace.fraction < 1.0f && trace.entityNum != enemy->s.number))
	{
		TIMER_Set(NPC, "dfaArmed", -level.time);
		TIMER_Set(NPC, "dfaRolled", Q_irand(1500, 2500));
		return qfalse;
	}
	VectorCopy(NPC->currentOrigin, end);
	end[2] += 64.0f;
	gi.trace(&trace, NPC->currentOrigin, NPC->mins, NPC->maxs, end, NPC->s.number, NPC->clipmask, static_cast<EG2_Collision>(0), 0);
	if (trace.fraction < 1.0f)
	{
		TIMER_Set(NPC, "dfaArmed", -level.time);
		TIMER_Set(NPC, "dfaRolled", Q_irand(1500, 2500));
		return qfalse;
	}

	// must face him for the leap: turn now, leap on a later frame
	Jedi_FaceEnemy(qtrue);
	NPC_UpdateAngles(qtrue, qtrue);

	vec3_t fwd = { 0 };
	const vec3_t yaw_angles = { 0, ps->viewangles[YAW], 0 };
	AngleVectors(yaw_angles, fwd, nullptr, nullptr);

	if (DotProduct(fwd, to_enemy) < 0.85f
		|| ps->weaponTime > 0
		|| PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove)
		|| PM_SaberInTransitionAny(ps->saberMove) || PM_SaberInSpecialAttack(ps->torsoAnim)
		|| PM_InSpecialJump(ps->legsAnim))
	{//not ready yet: the decision stands while the opening lasts (dfaArmed)
		return qfalse;
	}

	// leap: attack with forward and nothing else (PM_Can_Do_Kill_Move), the pmove does the jump
	static constexpr int cooldown_min[4] = { 9000, 7000, 5000, 4000 };
	TIMER_Set(NPC, "dfaGo", 300);
	TIMER_Set(NPC, "dfaArmed", -level.time);
	TIMER_Set(NPC, "dfaCooldown", Q_irand(cooldown_min[skill], cooldown_min[skill] + 3000));

	VectorCopy(enemy->currentOrigin, NPCInfo->enemyLastSeenLocation);
	NPCInfo->enemyLastSeenTime = level.time;
	VectorClear(ps->moveDir);
	ps->ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);
	ucmd.buttons &= ~(BUTTON_BLOCK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS | BUTTON_WALKING);
	ucmd.buttons |= BUTTON_ATTACK;
	ucmd.forwardmove = 127;
	ucmd.rightmove = 0;
	ucmd.upmove = 0;

	if (d_JediAI->integer || g_DebugSaberCombat->integer)
	{
		gi.Printf(S_COLOR_GREEN"%s: DFA, enemy %s (%.0f away, %d%%)\n", NPC->NPC_type, why, edge_dist, chance);
	}
	return qtrue;
}

extern qboolean NPC_Should_Block(const gentity_t* npc);

static void Jedi_Combat()
{
	vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
	float enemy_dist = 0.0f, enemy_movespeed = 0.0f;

	// See where enemy will be 300 ms from now
	jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);

	if (Jedi_TryStabDownEnemy())
	{//enemy is down: going in for the ground stab (item 367)
		return;
	}

	if (Jedi_TryDFA())
	{//the enemy is open and in leaping range: death from above (item 369)
		return;
	}

	// ----------------------------------------------------------------------
	// GLOBAL BLOCK STANCE OVERRIDE
	// If this NPC should be blocking, hold position and face the enemy.
	// This MUST run before any movement / spacing logic.
	// ----------------------------------------------------------------------
	if (NPC_Should_Block(NPC) == qtrue)
	{
		// Mark stance flag
		if ((NPC->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) == 0)
		{
			NPC->client->ps.ManualBlockingFlags |= (1 << MBF_NPCBLOCKSTANCE);
		}

		// Face the enemy while blocking
		if (NPC->enemy != NULL)
		{
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}
	else
	{
		// Not blocking this frame ? ensure stance flag is clear
		NPC->client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);

		if (enemy_dist < 150.0f && (NPC->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) == 0)
		{
			NPC->client->ps.ManualBlockingFlags |= (1 << MBF_NPCBLOCKING);
		}
	}

	if (NPC_Jumping())
	{
		// I'm in the middle of a jump, so just see if I should attack
		Jedi_AttackDecide(enemy_dist);
		return;
	}

	if (TIMER_Done(NPC, "allyJediDelay"))
	{
		if ((!(NPC->client->ps.forcePowersActive & 1 << FP_GRIP) ||
			NPC->client->ps.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2)
			&& (!(NPC->client->ps.forcePowersActive & 1 << FP_GRASP) ||
				NPC->client->ps.forcePowerLevel[FP_GRASP] < FORCE_LEVEL_2))
		{
			// not gripping
			// If we can't get straight at him
			if (Jedi_ClearPathToSpot(enemy_dest, NPC->enemy->s.number) == qfalse)
			{
				// hunt him down
				if ((NPC_ClearLOS(NPC->enemy) == qtrue ||
					NPCInfo->enemyLastSeenTime > level.time - 500) &&
					NPC_FaceEnemy(qtrue))
				{
					if (NPC->client != NULL &&
						(NPC->client->NPC_class == CLASS_BOBAFETT ||
							NPC->client->NPC_class == CLASS_MANDO))
					{
						Boba_FireDecide();
					}
				}

				// Check for evasion
				if (TIMER_Done(NPC, "parryTime"))
				{
					// finished parrying
					if (NPC->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE &&
						NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
					{
						// wasn't blocked myself
						NPC->client->ps.saberBlocked = BLOCKED_NONE;
					}
				}

				if (Jedi_Hunt() == qtrue && (NPCInfo->aiFlags & NPCAI_BLOCKED) == 0)
				{
					// can macro-navigate to him
					if (enemy_dist < 384.0f &&
						Q_irand(0, 10) == 0 &&
						NPCInfo->blockedSpeechDebounceTime < level.time &&
						jediSpeechDebounceTime[NPC->client->playerTeam] < level.time &&
						NPC_ClearLOS(NPC->enemy) == qfalse)
					{
						if (!npc_is_dark_jedi(NPC))
						{
							G_AddVoiceEvent(NPC, Q_irand(EV_GIVEUP1, EV_GIVEUP4), 3000);
						}
						else
						{
							G_AddVoiceEvent(NPC, Q_irand(EV_JLOST1, EV_JLOST3), 3000);
						}
						jediSpeechDebounceTime[NPC->client->playerTeam] =
							NPCInfo->blockedSpeechDebounceTime = level.time + 3000;
					}

					if (NPC->client != NULL &&
						(NPC->client->NPC_class == CLASS_BOBAFETT ||
							NPC->client->NPC_class == CLASS_MANDO))
					{
						Boba_FireDecide();
					}

					return;
				}
				else if (Jedi_Track())
				{
					return;
				}
				if (NPC->s.weapon == WP_SABER && (g_spskill != NULL && g_spskill->integer != 0))
				{
					if (NPCInfo->aiFlags & NPCAI_BLOCKED)
					{//been blocked for a little while, try something else
						//try to jump to the blockedTargetPosition
						gentity_t* temp_goal = G_Spawn(); //ugh, this is NOT good...?
						G_SetOrigin(temp_goal, NPCInfo->blockedTargetPosition);
						gi.linkentity(temp_goal);
						if (Jedi_TryJump(temp_goal))
						{
							//going to jump to the dest
							G_FreeEntity(temp_goal);
							return;
						}
						G_FreeEntity(temp_goal);
					}
					else if (STEER::HasBeenBlockedFor(NPC, 2000))
					{//
						//try to jump to the blockedDest
						if (NPCInfo->blockedTargetEntity)
						{
							NPC_TryJump(NPCInfo->blockedTargetEntity);
						}
						else
						{
							NPC_TryJump(NPCInfo->blockedTargetPosition);
						}
					}
				}
			}
		}
		// else, we can see him or we can't track him at all

		// every few seconds, decide if we should advance or retreat
		Jedi_CombatTimersUpdate((int)enemy_dist);

		// maintain a distance from enemy appropriate for our aggression level
		Jedi_CombatDistance((int)enemy_dist);
	}

	if (NPC->client->NPC_class != CLASS_BOBAFETT &&
		NPC->client->NPC_class != CLASS_MANDO)
	{
		// Update our seen enemy position
		if ((NPC->enemy->client == NULL ||
			NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE) &&
			NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			VectorCopy(NPC->enemy->currentOrigin, NPCInfo->enemyLastSeenLocation);
		}
		NPCInfo->enemyLastSeenTime = level.time;
	}

	// Turn to face the enemy
	if (TIMER_Done(NPC, "noturn") && NPC_Jumping() == qfalse)
	{
		Jedi_FaceEnemy(qtrue);
	}
	NPC_UpdateAngles(qtrue, qtrue);

	// Check for evasion
	if (TIMER_Done(NPC, "parryTime"))
	{
		// finished parrying
		if (NPC->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE &&
			NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			// wasn't blocked myself
			NPC->client->ps.saberBlocked = BLOCKED_NONE;
		}
	}

	if (NPC->enemy->s.weapon == WP_SABER)
	{
		Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
	}
	else if (!in_camera)
	{
		NPC_CheckEvasion();

		if (!npc_is_dark_jedi(NPC))
		{
			G_AddVoiceEvent(NPC, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 2000);
		}
		else
		{
			G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 10000);
		}
	}

	Jedi_TimersApply();

	if (TIMER_Done(NPC, "allyJediDelay"))
	{
		if ((!NPC->client->ps.saberInFlight ||
			NPC->client->ps.saberAnimLevel == SS_DUAL && NPC->client->ps.saber[1].Active())
			&& (!(NPC->client->ps.forcePowersActive & 1 << FP_GRIP) || NPC->client->ps.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2)
			&& (!(NPC->client->ps.forcePowersActive & 1 << FP_GRASP) || NPC->client->ps.forcePowerLevel[FP_GRASP] < FORCE_LEVEL_2))
		{//not throwing saber or using force grip
			//see if we can attack
			if (Jedi_AttackDecide(enemy_dist) == qfalse)
			{// not attacking, decide what else to do
				qboolean attacked = qfalse;

				if (NPC->enemy
					&& NPC->client->ps.weaponTime <= 0
					&& NPC_IsAlive(NPC, NPC->enemy)
					&& Distance(NPC->enemy->currentOrigin, NPC->currentOrigin) <= 64
					&& (NPC->client->ps.weapon == WP_SABER)
					&& NPC->next_kick_time <= level.time
					&& NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
					&& !PM_InKnockDown(&NPC->client->ps) //lying on the ground or getting up: finish that first
					&& !PM_InGetUp(&NPC->client->ps)
					&& !PM_InRoll(&NPC->client->ps)
					&& fabs(NPC->enemy->currentOrigin[2] - NPC->currentOrigin[2]) < 32.0f
					&& InFront(NPC->enemy->currentOrigin, NPC->currentOrigin, NPC->client->ps.viewangles, 0.3f)
					&& Jedi_MeleeGoodMoment(NPC->enemy)
					&& irand(0, 100) > 75)
				{// Close range - switch to melee... KICK! (2026-11-09: only facing him, same height; g_saberAITactics:
					// only when he turtles or is worn down)
					if (d_JediAI->integer || g_DebugSaberCombat->integer)
					{
						Com_Printf(S_COLOR_RED"Debug: NPC kicking...\n");
					}
					NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
					int desiredAnim = 0;

					switch (irand(0, 4))
					{
					case 1: desiredAnim = BOTH_A7_KICK_F; break;
					case 2: desiredAnim = BOTH_A7_SLAP_L; break;
					case 3: desiredAnim = BOTH_A7_SLAP_R; break;
					case 4: desiredAnim = BOTH_A7_HILT; break;
					default: desiredAnim = BOTH_A7_KICK_F; break;
					}

					NPC_SetAnim(NPC, SETANIM_BOTH, desiredAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

					if (!npc_is_dark_jedi(NPC))
					{
						G_AddVoiceEvent(NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 2000);
					}
					else
					{
						G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 10000);
					}

					NPC->next_kick_time = level.time + 15000;

					// 2026-11-09: removed the instant "25% knock them over" here. It threw him and ran WP_AbsorbKick the moment
					// the anim started, before the foot or hand got there, and the kick trace in g_active hits again with the
					// same anim when it really lands (its pain sound path was also never formatted)

					attacked = qtrue;
				}
				else
				{//decide whether to advance or retreat
					if (NPC->enemy
						&& NPC->client->ps.weaponTime <= 0
						&& NPC_IsAlive(NPC, NPC->enemy)
						&& (NPC->s.weapon == WP_SABER) && (g_spskill != NULL && g_spskill->integer != 0))
					{
						if (TIMER_Done(NPC, "DashInTime") &&
							Jedi_DashInAllowed(NPC) &&
							Distance(NPC->enemy->currentOrigin, NPC->currentOrigin) > 128 &&
							Distance(NPC->enemy->currentOrigin, NPC->currentOrigin) < 256 &&
							NPC->client->ps.groundEntityNum != ENTITYNUM_NONE &&
							PM_InKnockDown(&NPC->client->ps) == qfalse)
						{//try to dash to TargetPosition
							JediDirectionalDashAttack(NPC, NPC->enemy);
							Jedi_DashInUsed(NPC);
							TIMER_Set(NPC, "DashInTime", Q_irand(3000, 6000));
							if (d_JediAI->integer || g_DebugSaberCombat->integer)
							{
								Com_Printf(S_COLOR_RED"Debug: NPC dashing to player...\n");
							}
						}
					}
					Jedi_CombatIdle(enemy_dist);

					if (!npc_is_dark_jedi(NPC))
					{
						G_AddVoiceEvent(NPC, Q_irand(EV_OUTFLANK1, EV_OUTFLANK2), 2000);
					}
					else
					{
						G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 10000);
					}
				}

				if (!attacked)
				{//if we didn't do a special melee attack, see if we want to do a regular attack
					attacked = Jedi_AttackDecide(enemy_dist);
				}
			}
			else
			{
				//stop taunting
				TIMER_Set(NPC, "taunting", -level.time);
			}
		}
		else
		{
			//we're gripping or throwing our saber, so don't do anything but maybe taunt
		}

		if (NPC->client->NPC_class == CLASS_BOBAFETT ||
			NPC->client->NPC_class == CLASS_MANDO)
		{
			Boba_FireDecide();
		}
		else if (NPC->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			RT_FireDecide();
		}
	}

	// Check for certain enemy special moves
	Jedi_CheckEnemyMovement(enemy_dist);
	// Make sure that we don't jump off ledges over long drops
	Jedi_CheckJumps();

	// Just make sure we don't strafe into walls or off cliffs
	if (VectorCompare(NPC->client->ps.moveDir, vec3_origin) &&
		NPC_MoveDirClear(ucmd.forwardmove, ucmd.rightmove, qtrue) == qfalse)
	{
		// uh-oh, we are going to fall or hit something
		navInfo_t info;
		NAV_GetLastMove(info);

		if ((info.flags & NIF_MACRO_NAV) == 0)
		{
			// micro-navigation told us to step off a ledge, try using macronav for now
			NPC_MoveToGoal(qfalse);
		}

		// reset the timers
		TIMER_Set(NPC, "strafeLeft", 0);
		TIMER_Set(NPC, "strafeRight", 0);
	}
}

/*
==========================================================================================
EXTERNALLY CALLED BEHAVIOR STATES
==========================================================================================
*/

/*
-------------------------
NPC_Jedi_Pain
-------------------------
*/

void NPC_Jedi_Pain(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, const vec3_t point, const int damage,
	const int mod, int hit_loc)
{
	if (attacker->s.weapon == WP_SABER)
	{
		//back off
		TIMER_Set(self, "parryTime", -1);
		if (self->client->NPC_class == CLASS_DESANN ||
			self->client->NPC_class == CLASS_VADER ||
			!Q_stricmp("Yoda", self->NPC_type) ||
			!Q_stricmp("md_Yoda", self->NPC_type))
		{
			//less for Desann
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 50;
		}
		else if (self->client->NPC_class == CLASS_SITHLORD)
		{
			//less for Desann
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 50;
		}
		else if (self->client->NPC_class == CLASS_VADER)
		{
			//less for Desann
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 50;
		}
		else if (self->NPC->rank >= RANK_LT_JG)
		{
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 100; //300
		}
		else
		{
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 200; //500
		}

		if (!Q_irand(0, 3))
		{
			//ouch... maybe switch up which saber power level we're using
			if ((self->client->ps.saberAnimLevel == SS_STRONG
				|| self->client->ps.saberAnimLevel == SS_MEDIUM
				|| (self->client->ps.saberAnimLevel == SS_DESANN || self->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
				|| self->client->ps.saberAnimLevel == SS_FAST
				|| self->client->ps.saberAnimLevel == SS_TAVION)
				&& !npc_is_staff_style(self)
				&& !npc_is_dual_style(self))
			{
				//my saber is not in a parrying position
				Jedi_AdjustSaberAnimLevel(self, Q_irand(SS_FAST, SS_STRONG));
			}
		}

		if (!Q_irand(0, 1))
		{
			Jedi_Aggression(self, -1);
		}
		if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
		{
			gi.Printf("(%d) PAIN: aggression %d, no parry until %d\n", level.time, self->NPC->stats.aggression,
				self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE]); // the real re-parry time (2026-11-09)
		}
		//for testing only
		// Figure out what quadrant the hit was in.
		if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
		{
			vec3_t diff = { 0 }, fwdangles{}, right = { 0 };

			VectorSubtract(point, self->client->renderInfo.eyePoint, diff);
			diff[2] = 0;
			fwdangles[1] = self->client->ps.viewangles[1];
			AngleVectors(fwdangles, nullptr, right, nullptr);
			const float rightdot = DotProduct(right, diff);
			const float zdiff = point[2] - self->client->renderInfo.eyePoint[2];

			gi.Printf("(%d) saber hit at height %4.2f, zdiff: %4.2f, rightdot: %4.2f\n", level.time,
				point[2] - self->absmin[2], zdiff, rightdot);
		}
	}
	else
	{
		//attack
		Jedi_Aggression(self, 2);
	}

	self->NPC->enemyCheckDebounceTime = 0;

	WP_ForcePowerStop(self, FP_GRIP);
	WP_ForcePowerStop(self, FP_GRASP);

	NPC_Pain(self, inflictor, attacker, point, damage, mod);

	if (!damage && self->health > 0)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_PUSHED1, EV_PUSHED3), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER3), 2000);
		}
	}

	//drop me from the ceiling if I'm on it
	if (Jedi_WaitingAmbush(self))
	{
		self->client->noclip = false;
	}
	if (self->client->ps.legsAnim == BOTH_CEILING_CLING)
	{
		NPC_SetAnim(self, SETANIM_LEGS, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	if (self->client->ps.torsoAnim == BOTH_CEILING_CLING)
	{
		NPC_SetAnim(self, SETANIM_TORSO, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}

	//check special defenses
	if (attacker
		&& attacker->client
		&& !OnSameTeam(self, attacker))
	{
		//hit by a client
		//FIXME: delay this until *after* the pain anim?
		if (mod == MOD_FORCE_GRIP
			|| mod == MOD_FORCE_LIGHTNING
			|| mod == MOD_LIGHTNING_STRIKE
			|| mod == MOD_FORCE_DRAIN)
		{
			//see if we should turn on absorb
			if ((self->client->ps.forcePowersKnown & 1 << FP_ABSORB) != 0
				&& (self->client->ps.forcePowersActive & 1 << FP_ABSORB) == 0)
			{
				//know absorb and not already using it
				if (attacker->s.number >= MAX_CLIENTS //enemy is an NPC
					|| Q_irand(0, g_spskill->integer + 1)) //enemy is player
				{
					if (Q_irand(0, self->NPC->rank) > RANK_ENSIGN)
					{
						if (!Q_irand(0, 5))
						{
							ForceAbsorb(self);
						}
					}
				}
			}
		}
		else if (damage > Q_irand(5, 20))
		{
			//respectable amount of normal damage
			if ((self->client->ps.forcePowersKnown & 1 << FP_PROTECT) != 0
				&& (self->client->ps.forcePowersActive & 1 << FP_PROTECT) == 0)
			{
				//know protect and not already using it
				if (attacker->s.number >= MAX_CLIENTS //enemy is an NPC
					|| Q_irand(0, g_spskill->integer + 1)) //enemy is player
				{
					if (Q_irand(0, self->NPC->rank) > RANK_ENSIGN)
					{
						if (!Q_irand(0, 1))
						{
							if (attacker->s.number < MAX_CLIENTS
								&& (self->NPC->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(self)
									|| self->client->NPC_class == CLASS_SHADOWTROOPER)
								&& Q_irand(0, 6 - g_spskill->integer))
							{
							}
							else
							{
								ForceProtect(self);
							}
						}
					}
				}
			}
		}
	}
}

static qboolean Jedi_CheckDanger()
{
	const int alert_event = NPC_CheckAlertEvents(qtrue, qtrue);
	if (level.alertEvents[alert_event].level >= AEL_DANGER)
	{
		//run away!
		if (!level.alertEvents[alert_event].owner
			|| !level.alertEvents[alert_event].owner->client
			|| level.alertEvents[alert_event].owner != NPC && level.alertEvents[alert_event].owner->client->playerTeam
			!=
			NPC->client->playerTeam)
		{
			//no owner
			return qfalse;
		}
		G_SetEnemy(NPC, level.alertEvents[alert_event].owner);
		NPCInfo->enemyLastSeenTime = level.time;
		TIMER_Set(NPC, "attackDelay", Q_irand(500, 2500));
		return qtrue;
	}
	return qfalse;
}

extern int g_crosshairEntNum;

static qboolean Jedi_CheckAmbushPlayer(void)
{
	if (player == NULL || player->client == NULL)
	{
		return qfalse;
	}

	if (NPC_ValidEnemy(player) == qfalse)
	{
		return qfalse;
	}

	// If NPC is cloaked OR player is not aiming at them
	if (NPC->client->ps.powerups[PW_CLOAKED] != 0 || g_crosshairEntNum != NPC->s.number)
	{
		//
		// *** PVS CHECK WITH OPTIONAL INVESTIGATION FALLBACK ***
		//
		if (gi.inPVS(player->currentOrigin, NPC->currentOrigin) == qfalse)
		{
			// Allow "suspicious" fallback if configured
			if (g_spskill != NULL && g_spskill->integer != 0)
			{
				const float range = (g_npc_is_smart_range != NULL)
					? (float)g_npc_is_smart_range->integer
					: 3500.0f;

				const float dist_sq = (float)DistanceSquared(player->currentOrigin, NPC->currentOrigin);

				if (dist_sq <= range * range)
				{
					// Generate a suspicious sight event
					vec3_t sightPos = { 0 };
					VectorCopy(NPC->currentOrigin, sightPos);

					AddSightEvent(
						player,        // entity being suspiciously observed
						sightPos,      // MUST be non-const float[3]
						range,
						AEL_SUSPICIOUS,
						0.0f);

					// Continue ambush evaluation
				}
				else
				{
					return qfalse;
				}
			}
			else
			{
				return qfalse;
			}
		}

		// If NPC is not cloaked, clear look target
		if (NPC->client->ps.powerups[PW_CLOAKED] == 0)
		{
			NPC_SetLookTarget(NPC, 0, 0);
		}

		// Height difference check
		const float z_diff = NPC->currentOrigin[2] - player->currentOrigin[2];
		if (z_diff <= 0.0f || z_diff > 512.0f)
		{
			return qfalse;
		}

		// Horizontal distance
		const float target_dist = DistanceHorizontalSquared(player->currentOrigin, NPC->currentOrigin);

		// If too far, no ambush
		if (target_dist > 147456.0f) // >384^2
		{
			return qfalse;
		}

		// If moderately far, check FOV
		if (target_dist > 4096.0f) // >64^2
		{
			if (NPC->client->ps.powerups[PW_CLOAKED] != 0)
			{
				if (InFOV(player, NPC, 30, 90) == qfalse)
				{
					return qfalse;
				}
			}
			else
			{
				if (InFOV(player, NPC, 45, 90) == qfalse)
				{
					return qfalse;
				}
			}
		}

		// Must have LOS
		if (NPC_ClearLOS(player) == qfalse)
		{
			return qfalse;
		}
	}

	// Commit ambush
	G_SetEnemy(NPC, player);
	NPCInfo->enemyLastSeenTime = level.time;
	TIMER_Set(NPC, "attackDelay", Q_irand(500, 2500));

	return qtrue;
}

void Jedi_Ambush(gentity_t* self)
{
	self->client->noclip = false;
	self->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
	NPC_SetAnim(self, SETANIM_BOTH, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	self->client->ps.weaponTime = NPC->client->ps.torsoAnimTimer;
	if (self->client->NPC_class != CLASS_BOBAFETT && self->client->NPC_class != CLASS_MANDO &&
		self->client->NPC_class != CLASS_ROCKETTROOPER)
	{
		self->client->ps.SaberActivate();
	}
	Jedi_Decloak(self);
	G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER3), 10000);
}

qboolean Jedi_WaitingAmbush(const gentity_t* self)
{
	if (self->spawnflags & JSF_AMBUSH && self->client->noclip)
	{
		return qtrue;
	}
	return qfalse;
}

/*
-------------------------
Jedi_Patrol
-------------------------
*/

static void Jedi_Patrol(void)
{
	NPC->client->ps.saberBlocked = BLOCKED_NONE;

	// AMBUSH WAITING STATE
	if (Jedi_WaitingAmbush(NPC) == qtrue)
	{
		NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_CEILING_CLING,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		if ((NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES) != 0)
		{
			if (Jedi_CheckAmbushPlayer() == qtrue ||
				Jedi_CheckDanger() == qtrue)
			{
				Jedi_Ambush(NPC);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}
		}
	}
	else if ((NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES) != 0)
	{
		// NORMAL PATROL ENEMY SCAN
		gentity_t* best_enemy = NULL;
		float best_enemy_dist = Q3_INFINITE;

		for (int i = 0; i < ENTITYNUM_WORLD; i++)
		{
			gentity_t* enemy = &g_entities[i];

			if (enemy == NULL || enemy->client == NULL)
			{
				continue;
			}
			if (NPC_ValidEnemy(enemy) == qfalse)
			{
				continue;
			}

			//
			// PVS CHECK WITH OPTIONAL INVESTIGATION FALLBACK
			//
			if (gi.inPVS(NPC->currentOrigin, enemy->currentOrigin) == qfalse)
			{
				if (g_spskill != NULL && g_spskill->integer != 0)
				{
					const float range = (g_npc_is_smart_range != NULL)
						? (float)g_npc_is_smart_range->integer
						: 3500.0f;

					const float dist_sq = (float)DistanceSquared(NPC->currentOrigin, enemy->currentOrigin);

					if (dist_sq <= range * range)
					{
						vec3_t sightPos = { 0 };
						VectorCopy(NPC->currentOrigin, sightPos);

						AddSightEvent(
							enemy,
							sightPos,
							range,
							AEL_SUSPICIOUS,
							0.0f
						);

						// Continue evaluating this enemy
					}
					else
					{
						continue;
					}
				}
				else
				{
					continue;
				}
			}

			// Enemy is potentially visible
			const float enemy_dist = DistanceSquared(NPC->currentOrigin, enemy->currentOrigin);

			if (enemy->s.number == 0 || enemy_dist < best_enemy_dist)
			{
				// Close enough or sufficiently investigated
				if (enemy_dist < (220.0f * 220.0f) ||
					(NPCInfo->investigateCount >= 3 &&
						NPC->client->ps.SaberActive() == qtrue))
				{
					G_SetEnemy(NPC, enemy);
					NPCInfo->stats.aggression = 3;
					break;
				}

				// Saber throw threat detection
				if (enemy->client->ps.saberInFlight == qtrue &&
					enemy->client->ps.SaberActive() == qtrue)
				{
					vec3_t saber_dir2_me = { 0 };
					vec3_t saber_move_dir = { 0 };

					const gentity_t* saber = &g_entities[enemy->client->ps.saberEntityNum];

					VectorSubtract(NPC->currentOrigin, saber->currentOrigin, saber_dir2_me);
					const float sabers_dist = VectorNormalize(saber_dir2_me);

					VectorCopy(saber->s.pos.trDelta, saber_move_dir);
					VectorNormalize(saber_move_dir);

					if (DotProduct(saber_move_dir, saber_dir2_me) > 0.5f &&
						sabers_dist < 200.0f)
					{
						G_SetEnemy(NPC, enemy);
						NPCInfo->stats.aggression = 3;
						break;
					}
				}

				best_enemy_dist = enemy_dist;
				best_enemy = enemy;
			}
		}

		// If no enemy set yet
		if (NPC->enemy == NULL)
		{
			if (best_enemy == NULL)
			{
				Jedi_AggressionErosion(-1);
			}
			else
			{
				if (NPC_ClearLOS(best_enemy) == qtrue)
				{
					if ((NPCInfo->aiFlags & NPCAI_NO_JEDI_DELAY) != 0)
					{
						if (DistanceHorizontalSquared(NPC->currentOrigin, best_enemy->currentOrigin) <
							(1024.0f * 1024.0f))
						{
							G_SetEnemy(NPC, best_enemy);
							NPCInfo->stats.aggression = 20;
						}
					}
					else if (best_enemy->s.number != 0)
					{
						G_SetEnemy(NPC, best_enemy);
						NPCInfo->stats.aggression = 3;
					}
					else if (NPC->client->NPC_class != CLASS_BOBAFETT &&
						NPC->client->NPC_class != CLASS_MANDO)
					{
						// Player detection stages
						if (TIMER_Done(NPC, "watchTime") == qtrue)
						{
							if (TIMER_Get(NPC, "watchTime") == -1)
							{
								TIMER_Set(NPC, "watchTime", Q_irand(3000, 5000));
								goto finish;
							}

							if (NPCInfo->investigateCount == 0)
							{
								G_AddVoiceEvent(NPC, Q_irand(EV_JDETECTED1, EV_JDETECTED3), 3000);
							}

							NPCInfo->investigateCount++;
							TIMER_Set(NPC, "watchTime", Q_irand(4000, 10000));
						}

						if (best_enemy_dist < (440.0f * 440.0f) ||
							NPCInfo->investigateCount >= 2)
						{
							NPC_FaceEntity(best_enemy, qtrue);

							if (best_enemy_dist < (330.0f * 330.0f))
							{
								if (NPC->client->ps.saberInFlight == qfalse)
								{
									NPC->client->ps.SaberActivate();
								}
							}
						}
						else if (best_enemy_dist < (550.0f * 550.0f) ||
							NPCInfo->investigateCount == 1)
						{
							if (TIMER_Done(NPC, "watchTime") == qtrue)
							{
								NPC_FaceEntity(best_enemy, qtrue);
							}
						}
						else
						{
							NPC_SetLookTarget(NPC, best_enemy->s.number, 0);
						}
					}
				}
				else if (TIMER_Done(NPC, "watchTime") == qtrue)
				{
					NPC_ClearLookTarget(NPC);
				}
			}
		}
	}

finish:

	// Move toward patrol goal
	if (UpdateGoal())
	{
		ucmd.buttons |= BUTTON_WALKING;
		NPC_MoveToGoal(qtrue);
	}

	NPC_UpdateAngles(qtrue, qtrue);

	if (NPC->enemy != NULL)
	{
		NPCInfo->enemyCheckDebounceTime =
			level.time + Q_irand(3000, 10000);
	}
}

static qboolean Jedi_CanPullBackSaber(const gentity_t* self)
{
	if (self->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN && !TIMER_Done(self, "parryTime"))
	{
		return qfalse;
	}

	if (self->NPC && (self->NPC->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(self)))
	{
		return qtrue;
	}

	if (self->painDebounceTime > level.time)
	{
		return qfalse;
	}

	return qtrue;
}

/*
-------------------------
NPC_BSJedi_FollowLeader
-------------------------
*/
extern qboolean NAV_CheckAhead(const gentity_t* self, vec3_t end, trace_t& trace, int clipmask);

void NPC_BSJedi_FollowLeader()
{
	// Reset saber block state
	NPC->client->ps.saberBlocked = BLOCKED_NONE;

	// Reduce aggression if not in combat
	if (NPC->enemy == nullptr)
	{
		TIMER_Set(NPC, "DeactivateTime", Q_irand(10000, 15000));
		Jedi_AggressionErosion(-1);
	}

	// ----------------------------------------------------------------------
	// If saber is not in hand, attempt to retrieve it
	// ----------------------------------------------------------------------
	if (NPC->client->ps.saberInFlight == qtrue)
	{
		const int saberEntNum = NPC->client->ps.saberEntityNum;

		if (saberEntNum > 0 && saberEntNum < ENTITYNUM_NONE)
		{
			gentity_t* saberEnt = &g_entities[saberEntNum];

			if (saberEnt->s.pos.trType == TR_STATIONARY)
			{
				if (Jedi_CanPullBackSaber(NPC) == qtrue)
				{
					NPC->client->ps.saberBlocked = BLOCKED_NONE;
					NPCInfo->goalEntity = saberEnt;

					ucmd.buttons |= BUTTON_ATTACK;

					if (NPC->enemy != nullptr && NPC->enemy->health > 0)
					{
						if (NPC_MoveToGoal(qtrue) == qfalse)
						{
							NPC_FaceEntity(NPCInfo->goalEntity, qtrue);
							NPC_TryJump(NPCInfo->goalEntity);
						}

						NPC_UpdateAngles(qtrue, qtrue);
						return;
					}
				}
			}
		}
	}

	// ----------------------------------------------------------------------
	// Navigation / obstacle handling
	// ----------------------------------------------------------------------
	if ((g_spskill != nullptr && g_spskill->integer != 0) &&
		NPCInfo->goalEntity != nullptr)
	{
		trace_t trace = { qfalse };

		if (Jedi_Jumping(NPCInfo->goalEntity) == qtrue)
		{
			return;
		}

		if (NAV_CheckAhead(NPC, NPCInfo->goalEntity->currentOrigin, trace,
			(NPC->clipmask & ~CONTENTS_BODY) | CONTENTS_BOTCLIP) == qfalse)
		{
			if (NPC_ClearLOS(NPCInfo->goalEntity) == qtrue &&
				NPC_FaceEntity(NPCInfo->goalEntity, qtrue) == qtrue)
			{
				if (Jedi_TryJump(NPCInfo->goalEntity) == qtrue)
				{
					return;
				}
			}
		}

		if ((NPCInfo->aiFlags & NPCAI_BLOCKED) != 0)
		{
			gentity_t* temp_goal = G_Spawn();
			G_SetOrigin(temp_goal, NPCInfo->blockedTargetPosition);
			gi.linkentity(temp_goal);

			if (Jedi_TryJump(temp_goal) == qtrue)
			{
				G_FreeEntity(temp_goal);
				return;
			}

			G_FreeEntity(temp_goal);
		}
		else if (STEER::HasBeenBlockedFor(NPC, 2000) == qtrue)
		{
			if (NPCInfo->blockedTargetEntity != nullptr)
			{
				NPC_TryJump(NPCInfo->blockedTargetEntity);
			}
			else
			{
				NPC_TryJump(NPCInfo->blockedTargetPosition);
			}
		}
	}

	// ----------------------------------------------------------------------
	// Normal follow movement
	// ----------------------------------------------------------------------
	NPC_BSFollowLeader();

	// ----------------------------------------------------------------------
	// Friendly saber followers walk when close AND the leader is walking
	// ----------------------------------------------------------------------
	if (NPC->client != nullptr &&
		NPC->client->leader != nullptr &&
		NPC->client->leader == &g_entities[0] &&                     // following player
		NPC->client->ps.weapon == WP_SABER &&
		NPC->client->ps.stats[STAT_HEALTH] > 0 &&
		NPC->enemy == nullptr &&                                     // no active enemy
		NPC->client->enemyTeam == TEAM_FREE &&                       // not in combat
		NPC->client->NPC_class != CLASS_VEHICLE &&
		NPC->client->NPC_class != CLASS_BOBAFETT &&
		NPC->client->NPC_class != CLASS_ROCKETTROOPER)
	{
		gentity_t* leader = NPC->client->leader;

		if (leader->client != nullptr)
		{
			const float followDist = Distance(NPC->currentOrigin, leader->currentOrigin);

			// Detect player holding WALK
			const qboolean leaderWalking =
				((leader->client->usercmd.buttons & BUTTON_WALKING) ? qtrue : qfalse);

			if (followDist < 350.0f && leaderWalking == qtrue)
			{
				NPC->client->ps.speed = NPCInfo->stats.walkSpeed;
				ucmd.buttons |= BUTTON_WALKING;
			}
		}
	}

	// ----------------------------------------------------------------------
	// Healing behaviour
	// ----------------------------------------------------------------------
	if (NPC->enemy == nullptr &&
		NPC->health < NPC->max_health &&
		((NPC->client->ps.forcePowersKnown & (1 << FP_HEAL)) != 0) &&
		((NPC->client->ps.forcePowersActive & (1 << FP_HEAL)) == 0) &&
		TIMER_Done(NPC, "FollowHealDebouncer") == qtrue)
	{
		if (Q_irand(0, 3) == 0)
		{
			TIMER_Set(NPC, "FollowHealDebouncer", Q_irand(12000, 18000));
			ForceHeal(NPC);
			G_AddVoiceEvent(NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), Q_irand(6000, 12000));
		}
		else
		{
			TIMER_Set(NPC, "FollowHealDebouncer", Q_irand(1000, 2000));
		}
	}
}

// return qtrue if NPC is allowed to perform a kata now
static qboolean NPC_CanDoKata(gentity_t* self)
{
	if (!self || !self->client || !self->NPC)
	{
		return qfalse;
	}

	// only high rank NPCs allowed
	if (self->NPC->rank < RANK_LT_COMM)
	{
		return qfalse;
	}

	// Cooldown
	if (!TIMER_Done(NPC, "noKata"))
	{
		return qfalse;
	}

	// require a valid enemy with client state
	gentity_t* enemy = self->enemy;
	if (!enemy || !enemy->client)
	{
		return qfalse;
	}

	return qtrue;
}

static qboolean Jedi_CheckKataAttack()
{
	if (!TIMER_Done(NPC, "KataTime"))
	{
		//still doin kata from last time
		return qfalse;
	}
	if (NPC_CanDoKata(NPC))
	{
		//only top-level guys and bosses do this
		if (ucmd.buttons & BUTTON_ATTACK)
		{
			//attacking
			if (g_saberNewControlScheme->integer
				&& !(ucmd.buttons & BUTTON_FORCE_FOCUS)
				|| !g_saberNewControlScheme->integer
				&& !(ucmd.buttons & BUTTON_ALT_ATTACK))
			{
				//not already going to do a kata move somehow
				if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//on the ground
					if (ucmd.upmove <= 0 && NPC->client->ps.forceJumpCharge <= 0)
					{
						//not going to try to jump
						// --- Special attack frequency modifier ---
						float freqMod = 1.0f;
						if (g_npcSpecialAttackFreq && g_npcSpecialAttackFreq->value > 0.0f)
						{
							freqMod = g_npcSpecialAttackFreq->value;
						}
						// Clamp to [0.01, 10.0] for sanity
						if (freqMod < 0.01f) freqMod = 0.01f;
						if (freqMod > 10.0f) freqMod = 10.0f;

						bool doSpecial = false;
						if (Q_irand(0, g_spskill->integer + 1) && !Q_irand(0, 9))
						{
							// Default chance
							if (freqMod >= 1.0f || Q_flrand(0.0f, 1.0f) < freqMod)
							{
								doSpecial = true;
							}
						}
						else if (freqMod < 1.0f && Q_flrand(0.0f, 1.0f) < freqMod)
						{
							// If freqMod is low, allow a rare special even if the above failed
							doSpecial = true;
						}
						if (doSpecial)
						{
							ucmd.upmove = 0;
							VectorClear(NPC->client->ps.moveDir);
							if (g_saberNewControlScheme->integer)
							{
								ucmd.buttons |= BUTTON_FORCE_FOCUS;
							}
							else
							{
								ucmd.buttons |= BUTTON_ALT_ATTACK;
							}
							NPC->lastKataTime = level.time + 60000;
							return qtrue;
						}
					}
				}
			}
		}
		TIMER_Set(NPC, "KataTime", Q_irand(5000, 7000));
	}
	return qfalse;
}

// Helper: return qtrue if the NPC class is one of the excluded large/animal/boss types
static qboolean NPC_IsExcludedForGestures(gentity_t* NPC)
{
	if (!NPC || !NPC->client)
	{
		return qfalse;
	}

	switch (NPC->client->NPC_class)
	{
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_SAND_CREATURE:
	case CLASS_DESANN:
		return qtrue;
	default:
		return qfalse;
	}
}

// Helper: return qtrue if both NPC and enemy are on the ground and NPC is in a neutral state
qboolean NPC_CanReactToEnemy(gentity_t* NPC, gentity_t* enemy)
{
	if (!NPC || !NPC->client || !enemy || !enemy->client)
	{
		return qfalse;
	}

	// must both be on ground
	if (NPC->client->ps.groundEntityNum == ENTITYNUM_NONE ||
		enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	// NPC must not be attacking or in special saber animations
	if (PM_SaberInAttack(NPC->client->ps.saberMove) ||
		PM_SaberInStart(NPC->client->ps.saberMove) ||
		PM_SpinningSaberAnim(NPC->client->ps.torsoAnim) ||
		PM_SaberInSpecialAttack(NPC->client->ps.torsoAnim))
	{
		return qfalse;
	}

	// enemy must be in front of NPC
	if (!InFront(enemy->currentOrigin, NPC->currentOrigin, NPC->client->ps.viewangles, 0.7f))
	{
		return qfalse;
	}

	return qtrue;
}

// Helper: play gloat voice and optionally deactivate saber
void NPC_PlayGloatAndMaybeSheathe(gentity_t* NPC)
{
	if (!NPC || !NPC->client)
	{
		return;
	}

	if (NPC->s.weapon == WP_SABER)
	{
		WP_DeactivateSaber(NPC);
	}

	G_AddVoiceEvent(NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), Q_irand(12000, 15000));
}

void NPC_HandleSpeechDebounceAndIncrement(gentity_t* NPC)
{
	if (!NPC || !NPC->client)
	{
		return;
	}

	if (!TIMER_Done(NPC, "talkDebounce") || Q_irand(0, 10))
	{
		return;
	}

	if (NPCInfo->enemyCheckDebounceTime >= 8)
	{
		return;
	}

	int speech = -1;
	switch (NPCInfo->enemyCheckDebounceTime)
	{
	case 0:
	case 1:
	case 2:
		speech = EV_TAUNT1 + NPCInfo->enemyCheckDebounceTime;
		break;
	case 3:
	case 4:
	case 5:
		speech = EV_GLOAT1 + (NPCInfo->enemyCheckDebounceTime - 3);
		break;
	case 6:
	case 7:
		speech = EV_COMBAT1 + (NPCInfo->enemyCheckDebounceTime - 6);
		break;
	default:
		break;
	}

	NPCInfo->enemyCheckDebounceTime++;

	if (speech != -1)
	{
		G_AddVoiceEvent(NPC, speech, Q_irand(3000, 5000));
		TIMER_Set(NPC, "talkDebounce", Q_irand(5000, 7000));
	}
}

/*
-------------------------
Jedi_Attack
-------------------------
*/

// =====================================================
// Jedi_Attack Cinematic Hybrid System
// =====================================================

// Assumes these globals/types exist in your codebase:
// - gentity_t, playerState_t, npcInfo_t *NPCInfo, gentity_t *NPC
// - usercmd_t ucmd;
// - qboolean in_camera;
// - TIMER_Set, TIMER_Done, Jedi_Move, Jedi_FaceEnemy, NPC_UpdateAngles
// - ForceThrow, PM_SaberInBrokenParry, PM_SaberInSpecialAttack,
//   PM_SpinningSaberAnim, PM_SaberInTransition, InFront, etc.

// =====================
// Input Helpers
// =====================

static inline void JediPressAttack(void)
{
	ucmd.buttons |= BUTTON_ATTACK;
}

static inline void JediPressAltAttack(void)
{
	ucmd.buttons |= BUTTON_ALT_ATTACK;
}

// =====================
// Combo Container
// =====================

typedef struct saberCombo_s
{
	qboolean          valid;
	saberMoveName_t  moves[4];
	int               length;
	qboolean          useForcePushFinisher;
} saberCombo_t;

// =====================
// Cinematic Signature Combos
// =====================

// Fast style (agile, mostly directional, occasional acrobatics)
static const saberMoveName_t s_fastSignatureCombos[][4] =
{
	// Pure directional, quick exchanges
	{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,          LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,          LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_A_T2B,          LS_NONE },

	// Directional into light acrobatic finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_A_LUNGE,        LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_FLIP_SLASH,   LS_NONE },

	// Slightly more cinematic: special in the middle, directional close
	{ LS_A_FLIP_STAB, LS_A_R2L, LS_A_T2B,        LS_NONE }
};

// Medium style (balanced, classic Jedi duelist)
static const saberMoveName_t s_mediumSignatureCombos[][4] =
{
	// Core directional chains
	{ LS_A_TL2BR, LS_A_L2R,   LS_A_TR2BL,        LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_A_T2B,          LS_NONE },
	{ LS_A_L2R,   LS_A_T2B,   LS_A_R2L,          LS_NONE },

	// Directional into a controlled special finisher
	{ LS_A_TL2BR, LS_A_TR2BL, LS_SPINATTACK,     LS_NONE },
	{ LS_A_L2R,   LS_A_R2L,   LS_A_BACKFLIP_ATK, LS_NONE },

	// Slightly more cinematic: special in the middle
	{ LS_A_LUNGE, LS_A_R2L,   LS_A_T2B,          LS_NONE }
};

// Strong style (heavy, aggressive, Sith-like)
static const saberMoveName_t s_strongSignatureCombos[][4] =
{
	// Heavy directional pressure
	{ LS_A_T2B,   LS_A_BR2TL, LS_A_T2B,          LS_NONE },
	{ LS_A_R2L,   LS_A_L2R,   LS_A_T2B,          LS_NONE },
	{ LS_A_TR2BL, LS_A_TL2BR, LS_A_T2B,          LS_NONE },

	// Directional into brutal special finisher
	{ LS_A_T2B,   LS_A_BR2TL, LS_SPINATTACK,     LS_NONE },
	{ LS_A_R2L,   LS_A_T2B,   LS_A_LUNGE,        LS_NONE },

	// Cinematic: special in the middle, heavy close
	{ LS_A_FLIP_SLASH, LS_A_R2L, LS_A_T2B,       LS_NONE }
};

// Dual style (flashy, flowing, more specials but still grounded)
static const saberMoveName_t s_dualSignatureCombos[][4] =
{
	// Directional dual chains
	{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,              LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,              LS_NONE },

	// Dual spin as finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_DUAL_SPIN_PROTECT,  LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_SPINATTACK_DUAL,    LS_NONE },

	// Cinematic: special in the middle
	{ LS_SPINATTACK_ALORA, LS_A_R2L, LS_A_T2B,       LS_NONE }
};

// Staff style (wide arcs, Maul-like, a bit more special-heavy)
static const saberMoveName_t s_staffSignatureCombos[][4] =
{
	// Wide directional arcs
	{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,          LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,          LS_NONE },

	// Staff special as finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_STAFF_SOULCAL,  LS_NONE },
	{ LS_A_T2B,   LS_A_BR2TL, LS_STAFF_SOULCAL,  LS_NONE },

	// Cinematic: special in the middle
	{ LS_STAFF_SOULCAL, LS_A_R2L, LS_A_T2B,      LS_NONE }
};

// Light cinematic pool (shorter, safer)
static const saberMoveName_t s_lightComboPool[][3] =
{
	{ LS_A_L2R,   LS_A_R2L,   LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_NONE },
	{ LS_A_R2L,   LS_A_T2B,   LS_NONE },
	{ LS_A_L2R,   LS_A_T2B,   LS_NONE }
};

// Heavy/aggressive pool (longer, riskier)
static const saberMoveName_t s_heavyComboPool[][4] =
{
	{ LS_A_T2B,   LS_A_BR2TL, LS_A_T2B,        LS_NONE },
	{ LS_A_R2L,   LS_A_L2R,   LS_A_T2B,        LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,        LS_NONE },

	// Occasional cinematic finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_SPINATTACK,   LS_NONE },
	{ LS_A_T2B,   LS_A_BR2TL, LS_A_LUNGE,      LS_NONE }
};

static const saberMoveName_t s_duelistCounterPool[][3] =
{
	{ LS_A_R2L,   LS_A_T2B,   LS_NONE },
	{ LS_A_L2R,   LS_A_T2B,   LS_NONE },
	{ LS_A_TR2BL, LS_A_TL2BR, LS_NONE },

	// Occasional stylish punish
	{ LS_A_LUNGE, LS_A_T2B,   LS_NONE }
};

// =====================
// Distance Helpers
// =====================

static float JediDistanceToEnemy(gentity_t* self)
{
	if (!self || !self->enemy)
	{
		return 99999.0f;
	}

	vec3_t diff = { 0 };
	VectorSubtract(self->enemy->currentOrigin, self->currentOrigin, diff);
	return VectorLength(diff);
}

static qboolean JediInAttackRange(gentity_t* self, float minDist, float maxDist)
{
	const float dist = JediDistanceToEnemy(self);
	return (dist >= minDist && dist <= maxDist) ? qtrue : qfalse;
}

static qboolean JediHasLineOfSight(gentity_t* self)
{
	if (!self || !self->enemy)
	{
		return qfalse;
	}

	vec3_t enemyOrg = { 0 };
	vec3_t selfOrg = { 0 };
	vec3_t viewAngles = { 0 };

	VectorCopy(self->enemy->currentOrigin, enemyOrg);
	VectorCopy(self->currentOrigin, selfOrg);
	VectorCopy(self->client->ps.viewangles, viewAngles);

	return InFront(enemyOrg, selfOrg, viewAngles, 0.5f);
}

// =====================
// Cooldown Helpers
// =====================

static qboolean JediAttackCooldownReady(gentity_t* self)
{
	return TIMER_Done(self, "cinematicAttackCooldown") ? qtrue : qfalse;
}

static void JediSetAttackCooldown(gentity_t* self, int ms)
{
	TIMER_Set(self, "cinematicAttackCooldown", ms);
}

// =====================
// Kata Helpers
// =====================

static qboolean Jedi_CanUseKata(gentity_t* self)
{
	const playerState_t* ps = &self->client->ps;

	// Must not be defending
	if (ps->saberBlocked != BLOCKED_NONE)
	{
		return qfalse;
	}

	// Must not already be in a committed saber move
	if (ps->saberMove != LS_NONE && !PM_SaberInTransition(ps->saberMove))
	{
		return qfalse;
	}

	// Must have some Force
	if (ps->forcePower < 20)
	{
		return qfalse;
	}

	// Must be aggressive enough
	if (NPCInfo->stats.aggression < 5)
	{
		return qfalse;
	}

	// Must have some distance (no point-blank katas)
	if (JediDistanceToEnemy(self) < 200.0f)
	{
		return qfalse;
	}

	// Cooldown
	if (!TIMER_Done(NPC, "noKata"))
	{
		return qfalse;
	}

	return qtrue;
}

// =====================
// Spacing Handler
// =====================

static void JediHandleSpacing(gentity_t* self)
{
	if (!self || !self->enemy)
	{
		return;
	}

	const float dist = JediDistanceToEnemy(self);
	const qboolean airborne = (qboolean)(self->client->ps.groundEntityNum == ENTITYNUM_NONE);

	// =====================================================
	// 1. Long-range: Jump-in attacks (350+ units)
	// =====================================================
	if (dist > 350.0f)
	{
		// Do NOT allow jump-ins during cinematic camera
		if (!in_camera)
		{
			// Only attempt a jump-in every 2–4 seconds
			if (level.time >= self->NPC->jumpTime)
			{
				// 1 in 20 chance per attempt
				if (!Q_irand(0, 19))
				{
					Jedi_FaceEnemy(qtrue);
					NPC_UpdateAngles(qtrue, qtrue);

					// Jump forward
					ucmd.upmove = 127;
					ucmd.forwardmove = 127;

					// Only trigger saber special once airborne
					if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
					{
						// Only allow these if kata conditions are met
						if (Jedi_CanUseKata(self))
						{
							switch (Q_irand(0, 2))
							{
							case 0:
								self->client->ps.saberMove = Jedi_SmartDFAOn() ? LS_A_LUNGE : LS_A_JUMP_T__B_; // DFA (item 369: with g_saberAIDFA the AI picks its DFAs in Jedi_TryDFA; this one had no jump and came from 350+ units)
								break;
							case 1:
								self->client->ps.saberMove = LS_A_LUNGE;      // Lunge
								break;
							case 2:
								self->client->ps.saberMove = LS_SPINATTACK;   // Spin
								break;
							}
							TIMER_Set(NPC, "noKata", jedi_get_kata_cooldown_duration());
						}
					}

					// Set next allowed jump-in time (2–4 seconds)
					self->NPC->jumpTime = level.time + Q_irand(2000, 4000);

					return;
				}
			}
		}

		// Normal chase (also used during _camera)
		NPCInfo->goalEntity = self->enemy;
		Jedi_Move(self->enemy, qfalse);
		ucmd.forwardmove = 127;
		Jedi_FaceEnemy(qtrue);
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	// =====================================================
	// 2. Mid-range: Dash-in lunges (200–350 units)
	// =====================================================
	if (dist > 200.0f)
	{
		if (level.time >= self->NPC->jumpTime)
		{
			// 1 in 10 chance per attempt
			if (!Q_irand(0, 9))
			{
				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);

				// Burst forward
				ucmd.forwardmove = 127;

				if (airborne && !in_camera)
				{
					// Only allow this special if kata is allowed
					if (Jedi_CanUseKata(self))
					{
						self->client->ps.saberMove = LS_A_LUNGE; // was BOTH_LUNGE2_B__T_ (an anim number, out of range as a saber move)
						self->client->ps.weaponTime = 400; // weaponTime counts down, it is not a time stamp
						TIMER_Set(NPC, "noKata", jedi_get_kata_cooldown_duration());
					}
				}

				// Set next allowed jump-in time (2–4 seconds)
				self->NPC->jumpTime = level.time + Q_irand(2000, 4000);

				return;
			}
		}

		// Normal chase
		NPCInfo->goalEntity = self->enemy;
		Jedi_Move(self->enemy, qfalse);
		ucmd.forwardmove = 127;
		Jedi_FaceEnemy(qtrue);
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	// =====================================================
	// 3. Close-range: Circle-strafe approach (80–200 units)
	// =====================================================
	vec3_t pvel = { 0 };
	if (self->enemy->client)
	{
		VectorCopy(self->enemy->client->ps.velocity, pvel);
	}
	else
	{
		VectorClear(pvel); // or copy from self->enemy->s.pos.trDelta if appropriate
	}

	float pSpeed = VectorLength(pvel);

	// bug fix 2026-11-10: the checks below read pvel[0] / pvel[1], the WORLD x / y velocity, as if they were the
	// enemy's motion toward / across the NPC, so "backing up" (forwardmove 127) fired whenever he walked toward world
	// -x, even straight into the NPC. Now measured along the NPC -> enemy line and across it.
	vec3_t to_enemy_dir = { 0 }, side_dir = { 0 };
	VectorSubtract(self->enemy->currentOrigin, self->currentOrigin, to_enemy_dir);
	to_enemy_dir[2] = 0;
	VectorNormalize(to_enemy_dir);
	VectorSet(side_dir, to_enemy_dir[1], -to_enemy_dir[0], 0); // the NPC's right when it faces him
	const float p_away = DotProduct(pvel, to_enemy_dir); // > 0: he moves away from the NPC
	const float p_side = DotProduct(pvel, side_dir); // > 0: he moves to the NPC's right (his left)

	if (pSpeed > 50.0f)
	{
		// Player strafing right
		if (p_side < -80)
		{
			ucmd.rightmove = -64;
			ucmd.forwardmove = 48;
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}

		// Player strafing left
		if (p_side > 80)
		{
			ucmd.rightmove = 64;
			ucmd.forwardmove = 48;
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}

		// Player backing up
		if (p_away > 80)
		{
			ucmd.forwardmove = 127;
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}

		// Player rushing forward
		if (p_away < -80)
		{
			ucmd.rightmove = (Q_irand(0, 1) ? 64 : -64);
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}
	}

	// =====================================================
	// 4. Too close: back off slightly
	// =====================================================
	if (dist < 48.0f)
	{
		ucmd.forwardmove = -32;
		return;
	}

	// =====================================================
	// 5. Ideal range — do nothing
	// =====================================================
	// Let attack logic take over
}

// =====================
// Counterattack Handler
// =====================
constexpr auto AIFLAG_COUNTERATTACK = (1 << 20);
constexpr auto AIFLAG_HEAVYCOUNTER = (1 << 21);
constexpr auto AIFLAG_RIPOSTE = (1 << 22);
constexpr auto AIFLAG_FORCECOUNTER = (1 << 23);
constexpr auto AIFLAG_SPINCOUNTER = (1 << 24);

static void JediHandleCounterattacks(gentity_t* self)
{
	if (!self || !self->enemy || !self->client)
		return;

	saberBlockedType_t blockType = (saberBlockedType_t)self->client->ps.saberBlocked;

	// Use existing saberBlockingTime as the cooldown
	if (self->client->ps.saberBlockingTime > level.time)
		return;

	switch (blockType)
	{
	case BLOCKED_BOUNCE_MOVE:
	case BLOCKED_ATK_BOUNCE:
		self->NPC->aiFlags |= AIFLAG_COUNTERATTACK;
		break;

	case BLOCKED_PARRY_BROKEN:
		self->NPC->aiFlags |= AIFLAG_HEAVYCOUNTER;
		self->NPC->aiFlags |= AIFLAG_RIPOSTE;
		break;

	case BLOCKED_UPPER_RIGHT:
	case BLOCKED_UPPER_LEFT:
	case BLOCKED_LOWER_RIGHT:
	case BLOCKED_LOWER_LEFT:
	case BLOCKED_TOP:
		self->NPC->aiFlags |= AIFLAG_COUNTERATTACK;
		break;

	case BLOCKED_UPPER_RIGHT_PROJ:
	case BLOCKED_UPPER_LEFT_PROJ:
	case BLOCKED_LOWER_RIGHT_PROJ:
	case BLOCKED_LOWER_LEFT_PROJ:
	case BLOCKED_TOP_PROJ:
		self->NPC->aiFlags |= AIFLAG_FORCECOUNTER;
		break;

	case BLOCKED_BACK:
		self->NPC->aiFlags |= AIFLAG_SPINCOUNTER;
		break;

	default:
		return;
	}

	// Reuse saberBlockingTime as the counter cooldown
	self->client->ps.saberBlockingTime = level.time + 500;
}

static saberCombo_t JediBuildCombo(const saberMoveName_t* moves, int maxLen)
{
	saberCombo_t combo{};
	combo.valid = qtrue;
	combo.useForcePushFinisher = qfalse;

	for (int i = 0; i < maxLen; i++)
	{
		combo.moves[i] = moves[i];
		if (moves[i] == LS_NONE)
		{
			combo.length = i;
			return combo;
		}
	}

	combo.length = maxLen;
	return combo;
}

// =====================
// Combo Selection Logic
// =====================

static saberCombo_t JediChooseCombo(gentity_t* self)
{
	saberCombo_t combo{};
	combo.valid = qfalse;
	combo.length = 0;
	combo.useForcePushFinisher = qfalse;

	if (in_camera)
	{
		return combo; // don't do this in camera mode
	}

	if (!self || !self->enemy)
	{
		return combo;
	}

	// =====================
	// Counterattack Override
	// =====================
	if (self->NPC->aiFlags & AIFLAG_HEAVYCOUNTER)
	{
		const saberMoveName_t* chosen =
			s_heavyComboPool[Q_irand(0, ARRAY_LEN(s_heavyComboPool) - 1)];

		self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		return JediBuildCombo(chosen, 4);
	}

	if (self->NPC->aiFlags & AIFLAG_RIPOSTE)
	{
		const saberMoveName_t* chosen =
			s_duelistCounterPool[Q_irand(0, ARRAY_LEN(s_duelistCounterPool) - 1)];

		self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		return JediBuildCombo(chosen, 3);
	}

	if (self->NPC->aiFlags & AIFLAG_COUNTERATTACK)
	{
		const saberMoveName_t* chosen =
			s_lightComboPool[Q_irand(0, ARRAY_LEN(s_lightComboPool) - 1)];

		self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		return JediBuildCombo(chosen, 3);
	}

	if (self->NPC->aiFlags & AIFLAG_FORCECOUNTER)
	{
		self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		combo.valid = qtrue;
		combo.length = 1;
		combo.moves[0] = LS_NONE;
		combo.useForcePushFinisher = qtrue;
		return combo;
	}

	if (self->NPC->aiFlags & AIFLAG_SPINCOUNTER)
	{
		self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		combo.valid = qtrue;
		combo.length = 1;
		combo.moves[0] = LS_SPINATTACK;
		return combo;
	}

	// =====================
	// Normal Combo Logic
	// =====================

	const int style = self->client->ps.saberAnimLevel;

	// 70% chance signature combo, 30% chance pool combo
	const qboolean useSignature = (Q_irand(0, 9) < 7) ? qtrue : qfalse;

	const saberMoveName_t* chosen = NULL;
	int maxLen = 0;

	// -------------------------
	// Signature combos
	// -------------------------
	if (useSignature)
	{
		switch (style)
		{
		case SS_FAST:
		case SS_TAVION:
			chosen = s_fastSignatureCombos[Q_irand(0, ARRAY_LEN(s_fastSignatureCombos) - 1)];
			maxLen = 4;
			break;

		case SS_MEDIUM:
			chosen = s_mediumSignatureCombos[Q_irand(0, ARRAY_LEN(s_mediumSignatureCombos) - 1)];
			maxLen = 4;
			break;

		case SS_STRONG:
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
			chosen = s_strongSignatureCombos[Q_irand(0, ARRAY_LEN(s_strongSignatureCombos) - 1)];
			maxLen = 4;
			break;

		case SS_DUAL:
			chosen = s_dualSignatureCombos[Q_irand(0, ARRAY_LEN(s_dualSignatureCombos) - 1)];
			maxLen = 4;
			break;

		case SS_STAFF:
			chosen = s_staffSignatureCombos[Q_irand(0, ARRAY_LEN(s_staffSignatureCombos) - 1)];
			maxLen = 4;
			break;

		default:
			chosen = s_mediumSignatureCombos[Q_irand(0, ARRAY_LEN(s_mediumSignatureCombos) - 1)];
			maxLen = 4;
			break;
		}
	}
	else
	{
		// -------------------------
		// Pool combos
		// -------------------------

		// 20% chance heavy pool, 20% chance duelist counter pool, 60% light pool
		const int roll = Q_irand(0, 9);

		if (roll < 2)
		{
			chosen = s_heavyComboPool[Q_irand(0, ARRAY_LEN(s_heavyComboPool) - 1)];
			maxLen = 4;
		}
		else if (roll < 4)
		{
			chosen = s_duelistCounterPool[Q_irand(0, ARRAY_LEN(s_duelistCounterPool) - 1)];
			maxLen = 3;
		}
		else
		{
			chosen = s_lightComboPool[Q_irand(0, ARRAY_LEN(s_lightComboPool) - 1)];
			maxLen = 3;
		}
	}

	if (!chosen)
	{
		return combo;
	}

	// -------------------------
	// Copy moves into combo struct
	// -------------------------
	for (int i = 0; i < maxLen; i++)
	{
		combo.moves[i] = chosen[i];

		if (chosen[i] == LS_NONE)
		{
			maxLen = i;
			break;
		}
	}

	combo.length = maxLen;
	combo.valid = (maxLen > 0) ? qtrue : qfalse;

	if (!combo.valid)
	{
		return combo;
	}

	// -------------------------
	// Optional Force Push finisher
	// -------------------------
	if (combo.length >= 2 &&
		self->client->ps.forcePowerLevel[FP_PUSH] >= FORCE_LEVEL_1 &&
		self->client->ps.forcePower >= 10 &&
		!Q_irand(0, 5)) // ~1 in 6 combos get a Force Push finisher
	{
		combo.useForcePushFinisher = qtrue;
	}

	return combo;
}

// =====================
// Combo Execution Logic
// =====================

static void JediExecuteCombo(gentity_t* self, const saberCombo_t& combo)
{
	if (!self || !combo.valid || combo.length <= 0)
	{
		return;
	}

	// Execute each move in the combo (g_saberAIRhythm: only start a string of swings, Jedi_RhythmHold)
	if (Jedi_RhythmOn())
	{
		JediPressAttack();
	}
	else
		for (int i = 0; i < combo.length; i++)
		{
			saberMoveName_t move = combo.moves[i];
			if (move == LS_NONE)
			{
				break;
			}

			if (Jedi_SmartDFAOn() && (move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH || move == LS_A_JUMP_T__B_))
			{//item 369: no DFA out of a canned combo (no jump, no opening check), Jedi_TryDFA picks them
				move = LS_A_T2B;
			}
			self->client->ps.saberMove = move;
			JediPressAttack();
		}

	// Optional Force Push finisher
	if (combo.useForcePushFinisher)
	{
		if (self->client->ps.forcePower >= 10 &&
			self->client->ps.forcePowerLevel[FP_PUSH] >= FORCE_LEVEL_1)
		{
			ForceThrow(self, qfalse);
		}
	}

	// Apply cooldown so we don't spam combos
	JediSetAttackCooldown(self, Q_irand(40000, 90000));
}

// =====================
// Should the Jedi attempt a cinematic combo?
// =====================

static qboolean JediShouldAttack(gentity_t* self)
{
	if (!self || !self->enemy)
	{
		return qfalse;
	}

	// If too far away, move toward the enemy even in cinematic mode
	if (NPC->enemy)
	{
		float dist = JediDistanceToEnemy(NPC);

		if (dist > 192.0f)
		{
			// Move forward to close the gap
			ucmd.forwardmove = 64;

			// Face the enemy
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}

	// Do not override special saber states
	if (PM_SaberInBrokenParry(self->client->ps.saberMove) ||
		PM_SaberInSpecialAttack(self->client->ps.torsoAnim) ||
		PM_SpinningSaberAnim(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	// Must be on the ground
	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	// Enemy must also be on the ground (prevents weird mid-air combos)
	if (self->enemy->client &&
		self->enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	// Must have line of sight and be facing the enemy
	if (!JediHasLineOfSight(self))
	{
		return qfalse;
	}

	// Preferred cinematic combo range
	// (tight enough to hit, far enough to not clip)
	if (!JediInAttackRange(self, 64.0f, 192.0f))
	{
		return qfalse;
	}

	// Cooldown prevents spam
	if (!JediAttackCooldownReady(self))
	{
		return qfalse;
	}

	// Optional: avoid combos if stunned, pushed, or recovering
	if (self->client->ps.weaponTime > 0)
	{
		return qfalse;
	}

	return qtrue;
}

static void Jedi_Attack(void)
{
	const int curmove = NPC->client->ps.saberMove;

	// If in pain animation, do not attack
	if (NPC->painDebounceTime > level.time)
	{
		if (Q_irand(0, 1))
		{
			Jedi_FaceEnemy(qtrue);
		}

		NPC_UpdateAngles(qtrue, qtrue);

		// Handle Kyle grab sequence
		if (NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
		{
			if (NPC->client->ps.torsoAnimTimer <= 200)
			{
				if (Kyle_CanDoGrab() &&
					NPC_EnemyRangeFromBolt(NPC->handRBolt) < 88.0f)
				{
					// Perform grab
					if (g_spskill->integer >= 1)
					{
						NPC_GrabPlayer();
					}
					else
					{
						Kyle_GrabEnemy();
					}
					return;
				}

				// Missed grab
				NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_KYLE_MISS,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPC->client->ps.weaponTime = NPC->client->ps.torsoAnimTimer;
				return;
			}
		}
		return;
	}

	// Handle saber lock behavior
	if (NPC->client->ps.saberLockTime > level.time)
	{
		// Rare chance to Force Push out of a losing lock
		if (NPC->client->ps.forcePowerLevel[FP_PUSH] > FORCE_LEVEL_2 &&
			NPC->client->ps.saberLockTime < level.time + 5000 &&
			!Q_irand(0, 10))
		{
			if (!Jedi_Trainer(NPC) || g_saberLockCinematicCamera->integer < 1)
			{
				ForceThrow(NPC, qfalse);
			}
		}
		else
		{
			float chance = 0.0f;

			// Strong pushers
			if (NPC->client->NPC_class == CLASS_DESANN ||
				NPC->client->NPC_class == CLASS_SITHLORD ||
				NPC->client->NPC_class == CLASS_VADER ||
				NPC->client->NPC_class == CLASS_YODA ||
				!Q_stricmp("MD_Yoda", NPC->NPC_type) ||
				!Q_stricmp("md_yoda_ep2", NPC->NPC_type) ||
				!Q_stricmp("md_yod_mof", NPC->NPC_type) ||
				!Q_stricmp("md_yoda_gd", NPC->NPC_type) ||
				!Q_stricmp("Yoda", NPC->NPC_type) ||
				!Q_stricmp("md_grogu", NPC->NPC_type))
			{
				chance = (g_spskill->integer ? 4.0f : 3.0f);
			}
			// Mid-tier pushers
			else if (NPC->client->NPC_class == CLASS_TAVION ||
				NPC->client->NPC_class == CLASS_SHADOWTROOPER ||
				NPC->client->NPC_class == CLASS_ALORA ||
				(NPC->client->NPC_class == CLASS_KYLE && (NPC->spawnflags & 1)))
			{
				chance = 2.0f + g_spskill->value;
			}
			else if (NPC->client->NPC_class == CLASS_REBORN)
			{
				chance = 1.5f + g_spskill->value;
			}
			// Rank-based pushers
			else
			{
				constexpr float max_chance = static_cast<float>(RANK_LT) / 2.0f + 3.0f; //5?
				if (!g_spskill->value)
				{
					chance = static_cast<float>(NPCInfo->rank) / 2.0f;
				}
				else
				{
					chance = static_cast<float>(NPCInfo->rank) / 2.0f + 1.0f;
				}
				if (chance > max_chance)
				{
					chance = max_chance;
				}
			}

			// Boss modifiers
			if (NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
			{
				chance += Q_irand(0, 2);
			}
			else if (NPCInfo->aiFlags & NPCAI_SUBBOSS_CHARACTER)
			{
				chance += Q_irand(-1, 1);
			}

			// Attempt to push back in saber lock
			if (Q_flrand(-4.0f, chance) >= 0.0f &&
				!(NPC->client->ps.pm_flags & PMF_ATTACK_HELD))
			{
				ucmd.buttons |= BUTTON_ATTACK;
			}
		}

		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	// If we dropped our saber, go after it
	if (NPC->client->ps.saberInFlight)
	{
		// Saber is not in hand
		if (NPC->client->ps.saberEntityNum > 0 &&
			NPC->client->ps.saberEntityNum < ENTITYNUM_NONE) // player is 0
		{
			if (g_entities[NPC->client->ps.saberEntityNum].s.pos.trType == TR_STATIONARY)
			{
				// Saber fell to the ground, try to pull it back
				if (Jedi_CanPullBackSaber(NPC))
				{
					NPC->client->ps.saberBlocked = BLOCKED_NONE;
					NPCInfo->goalEntity = &g_entities[NPC->client->ps.saberEntityNum];
					ucmd.buttons |= BUTTON_ATTACK;

					if (NPC->enemy && NPC->enemy->health > 0)
					{
						// Get our saber back now
						Jedi_Move(NPCInfo->goalEntity, qfalse);
						NPC_UpdateAngles(qtrue, qtrue);

						if (NPC->enemy->s.weapon == WP_SABER)
						{
							// Continue evasion while retrieving saber
							vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
							float enemy_dist = 0.0f, enemy_movespeed = 0.0f;

							jedi_set_enemy_info(
								enemy_dest,
								enemy_dir,
								&enemy_dist,
								enemy_movedir,
								&enemy_movespeed,
								300);

							Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
						}
						return;
					}
				}
				else
				{
					if (NPC->enemy && NPC->enemy->health > 0)
					{
						if (NPC->enemy->s.weapon == WP_SABER)
						{
							//be sure to continue evasion even if can't pull back saber yet
							vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
							float enemy_dist = 0.0f, enemy_movespeed = 0.0f;
							jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);
							Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
						}
					}
				}
			}
			if (NPC->enemy && NPC->enemy->health > 0)
			{
				if (NPC->enemy->s.weapon == WP_SABER)
				{
					//be sure to continue evasion even if can't pull back saber yet
					vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
					float enemy_dist = 0.0f, enemy_movespeed = 0.0f;
					jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);
					Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
				}
			}
		}
	}

	if (NPC->enemy)
	{
		// Enemy is dead, and we killed them
		if (NPC->enemy->health <= 0 &&
			NPC->enemy->enemy == NPC &&
			(NPC->client->playerTeam != TEAM_PLAYER ||
				(NPC->client->NPC_class == CLASS_KYLE || NPC->client->NPC_class == CLASS_YODA &&
					(NPC->spawnflags & 1) && NPC->enemy == player)))
		{
			// Keep looking for other enemies
			NPCInfo->enemyCheckDebounceTime = 0;

			// Non-saber users that may gloat
			if (NPC->client->NPC_class == CLASS_BOBAFETT ||
				NPC->client->NPC_class == CLASS_MANDO ||
				(NPC->client->NPC_class == CLASS_REBORN && NPC->s.weapon != WP_SABER) ||
				NPC->client->NPC_class == CLASS_ROCKETTROOPER)
			{
				if (NPCInfo->walkDebounceTime < level.time && NPCInfo->walkDebounceTime >= 0)
				{
					TIMER_Set(NPC, "gloatTime", 10000);
					NPCInfo->walkDebounceTime = -1;
				}

				if (!TIMER_Done(NPC, "gloatTime"))
				{
					// Walk toward the fallen enemy if allowed to chase
					if (DistanceHorizontalSquared(NPC->client->renderInfo.eyePoint,
						NPC->enemy->currentOrigin) > 4096 &&
						(NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)) // 64 squared
					{
						NPCInfo->goalEntity = NPC->enemy;
						Jedi_Move(NPC->enemy, qfalse);
						ucmd.buttons |= BUTTON_WALKING;
					}
					else
					{
						TIMER_Set(NPC, "gloatTime", 0);
					}
				}
				else if (NPCInfo->walkDebounceTime == -1)
				{
					NPCInfo->walkDebounceTime = -2;
					G_AddVoiceEvent(NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 3000);
					jediSpeechDebounceTime[NPC->client->playerTeam] = level.time + 3000;
					NPCInfo->desiredPitch = 0;
					NPCInfo->goalEntity = nullptr;
				}

				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}

			// Clear parry timer and saber block state
			if (!TIMER_Done(NPC, "parryTime"))
			{
				TIMER_Set(NPC, "parryTime", -1);
				NPC->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + 500;
			}

			NPC->client->ps.saberBlocked = BLOCKED_NONE;

			if (NPC->client->ps.SaberActive() || NPC->client->ps.saberInFlight)
			{
				// Saber is still on (or in flight), erode aggression and keep facing enemy
				Jedi_AggressionErosion(-2);

				if (!NPC->client->ps.SaberActive() && !NPC->client->ps.saberInFlight)
				{
					// Saber turned off in hand, gloat
					G_AddVoiceEvent(NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 6000);
					jediSpeechDebounceTime[NPC->client->playerTeam] = level.time + 6000;
					NPCInfo->desiredPitch = 0;
					NPCInfo->goalEntity = nullptr;
				}

				TIMER_Set(NPC, "gloatTime", 10000);
			}

			if (NPC->client->ps.SaberActive() ||
				NPC->client->ps.saberInFlight ||
				!TIMER_Done(NPC, "gloatTime"))
			{
				// Keep walking toward the fallen enemy if allowed to chase
				if (DistanceHorizontalSquared(NPC->client->renderInfo.eyePoint,
					NPC->enemy->currentOrigin) > 4096 &&
					(NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)) // 64 squared
				{
					NPCInfo->goalEntity = NPC->enemy;
					Jedi_Move(NPC->enemy, qfalse);
					ucmd.buttons |= BUTTON_WALKING;
				}
				else
				{
					// Reached the body; optionally heal or recharge
					if (NPC->health < NPC->max_health)
					{
						if (NPC->client->ps.saber[0].type == SABER_SITH_SWORD &&
							NPC->weaponModel[0] != -1)
						{
							Tavion_SithSwordRecharge();
						}
						else if ((NPC->client->ps.forcePowersKnown & (1 << FP_HEAL)) &&
							!(NPC->client->ps.forcePowersActive & (1 << FP_HEAL)))
						{
							ForceHeal(NPC);

							if (npc_is_jedi(NPC))
							{
								// Do deflect taunt...
								G_AddVoiceEvent(NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 5000 + Q_irand(0, 15000));
							}
						}
					}
				}

				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}
		}
	}

	// If we do not have a valid enemy, handle special cases and idle
	if (NPC->enemy &&
		NPC->enemy->s.weapon == WP_TURRET &&
		!Q_stricmp("PAS", NPC->enemy->classname))
	{
		if (NPC->enemy->count <= 0)
		{
			// Turret is out of ammo
			if (NPC->enemy->activator && NPC_ValidEnemy(NPC->enemy->activator))
			{
				gentity_t* turretOwner = NPC->enemy->activator;
				G_ClearEnemy(NPC);
				G_SetEnemy(NPC, turretOwner);
			}
			else
			{
				G_ClearEnemy(NPC);
			}
		}
	}
	else if (NPC->enemy &&
		NPC->enemy->NPC &&
		(NPC->enemy->NPC->charmedTime > level.time ||
			NPC->enemy->NPC->darkCharmedTime > level.time))
	{
		// Enemy was charmed
		if (OnSameTeam(NPC, NPC->enemy))
		{
			// Now on our team
			G_ClearEnemy(NPC);
		}
	}

	if (NPC->client->playerTeam == TEAM_ENEMY &&
		NPC->client->enemyTeam == TEAM_PLAYER &&
		NPC->enemy &&
		NPC->enemy->client &&
		NPC->enemy->client->playerTeam != NPC->client->enemyTeam &&
		OnSameTeam(NPC, NPC->enemy) &&
		!(NPC->svFlags & SVF_LOCKEDENEMY))
	{
		// An evil Jedi somehow got another evil NPC as an enemy; likely charm expired
		if (!NPC_ValidEnemy(NPC->enemy))
		{
			G_ClearEnemy(NPC);
		}
	}

	NPC_CheckEnemy(qtrue, qtrue);

	if (!NPC->enemy)
	{
		NPC->client->ps.saberBlocked = BLOCKED_NONE;

		if (NPCInfo->tempBehavior == BS_HUNT_AND_KILL)
		{
			// Lost the target, revert to default behavior
			NPCInfo->tempBehavior = BS_DEFAULT;
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}

		Jedi_Patrol(); // Previously called Idle
		return;
	}

	// Always face enemy if we have one
	NPCInfo->combatMove = qtrue;

	// Track the enemy and attempt to kill them
	Jedi_Combat();

	if (!(NPCInfo->scriptFlags & SCF_CHASE_ENEMIES) ||
		((NPC->client->ps.forcePowersActive & (1 << FP_HEAL)) &&
			NPC->client->ps.forcePowerLevel[FP_HEAL] < FORCE_LEVEL_2))
	{
		// Do not move while healing or when not allowed to chase
		ucmd.forwardmove = 0;
		ucmd.rightmove = 0;

		if (ucmd.upmove > 0)
		{
			ucmd.upmove = 0;
		}

		NPC->client->ps.forceJumpCharge = 0;
		VectorClear(NPC->client->ps.moveDir);
	}

	// While in the air, clear movement to avoid jump issues
	if (NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		ucmd.forwardmove = 0;
		ucmd.rightmove = 0;
		VectorClear(NPC->client->ps.moveDir);
	}

	if (!TIMER_Done(NPC, "duck"))
	{
		ucmd.upmove = -127;
	}

	if ((NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER || NPCInfo->aiFlags & NPCAI_SUBBOSS_CHARACTER) ||
		NPC->client->NPC_class != CLASS_BOBAFETT &&
		NPC->client->NPC_class != CLASS_MANDO &&
		(NPC->client->NPC_class != CLASS_REBORN || NPC->s.weapon == WP_SABER) &&
		(NPC->client->NPC_class != CLASS_SITHLORD || NPC->s.weapon == WP_SABER) &&
		NPC->client->NPC_class != CLASS_ROCKETTROOPER)
	{
		if (PM_SaberInBrokenParry(NPC->client->ps.saberMove) ||
			NPC->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN)
		{
			// Do not pull saber while being blocked
			ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS | BUTTON_KICK | BUTTON_BLOCK | BUTTON_USE_FORCE);
		}
	}

	if ((NPCInfo->scriptFlags & SCF_DONT_FIRE) || // Not allowed to attack
		(((NPC->client->ps.forcePowersActive & (1 << FP_HEAL)) &&
			NPC->client->ps.forcePowerLevel[FP_HEAL] < FORCE_LEVEL_3)) ||
		((NPC->client->ps.saberEventFlags & SEF_INWATER) &&
			!NPC->client->ps.saberInFlight)) // Saber in water
	{
		ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS);
	}

	if (NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
	{
		ucmd.upmove = 0;
		NPC->client->ps.forceJumpCharge = 0;
	}

	if (NPC->client->NPC_class != CLASS_BOBAFETT &&
		NPC->client->NPC_class != CLASS_MANDO &&
		(NPC->client->NPC_class != CLASS_REBORN || NPC->s.weapon == WP_SABER) &&
		(NPC->client->NPC_class != CLASS_SITHLORD || NPC->s.weapon == WP_SABER) &&
		NPC->client->NPC_class != CLASS_ROCKETTROOPER)
	{
		Jedi_CheckDecreasesaber_anim_level();
	}    // Enemy attack vocalization (anger noises)
	if ((ucmd.buttons & BUTTON_ATTACK) && NPC->client->playerTeam == TEAM_ENEMY)
	{
		if (Q_irand(0, NPC->client->ps.saberAnimLevel) > 0 &&
			Q_irand(0, NPC->max_health + 10) > NPC->health &&
			!Q_irand(0, 3))
		{
			// More hurt + stronger attack = more likely to play anger sound
			G_AddVoiceEvent(NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 10000);
		}
	}

	// Kata attacks override everything else
	if (Jedi_CheckKataAttack())
	{
		// Doing a kata attack
	}
	else
	{
		// Special combat behavior for saber-using NPCs
		if (NPC->client->NPC_class != CLASS_BOBAFETT &&
			NPC->client->NPC_class != CLASS_MANDO &&
			(NPC->client->NPC_class != CLASS_REBORN || NPC->s.weapon == WP_SABER) &&
			(NPC->client->NPC_class != CLASS_SITHLORD || NPC->s.weapon == WP_SABER) &&
			NPC->client->NPC_class != CLASS_ROCKETTROOPER)
		{
			// High-tier NPCs may activate Force Speed if the player does
			if (NPC->client->NPC_class == CLASS_TAVION ||
				NPC->client->NPC_class == CLASS_YODA ||
				NPC->client->NPC_class == CLASS_SHADOWTROOPER ||
				NPC->client->NPC_class == CLASS_ALORA ||
				(g_spskill->integer &&
					(NPC->client->NPC_class == CLASS_DESANN ||
						NPC->client->NPC_class == CLASS_SITHLORD ||
						NPC->client->NPC_class == CLASS_VADER ||
						NPCInfo->rank >= Q_irand(RANK_CREWMAN, RANK_CAPTAIN))))
			{
				if (NPC->enemy &&
					NPC->enemy->s.number == 0 &&
					NPC->enemy->client &&
					(NPC->enemy->client->ps.forcePowersActive & (1 << FP_SPEED)) &&
					!(NPC->client->ps.forcePowersActive & (1 << FP_SPEED)))
				{
					int chance = 0;
					switch (g_spskill->integer)
					{
					case 0:
						chance = 9;
						break;
					case 1:
						chance = 3;
						break;
					case 2:
						chance = 1;
						break;
					default:
						break;
					}

					if (!Q_irand(0, chance))
					{
						ForceSpeed(NPC);
					}
				}
			}
		}

		// Alora special movement and attacks
		if (NPC->client->NPC_class == CLASS_ALORA && !npc_is_sith_lord(NPC))
		{
			// Special dual saber throw
			if (ucmd.buttons & BUTTON_ALT_ATTACK)
			{
				if (NPC->client->ps.saberAnimLevel == SS_DUAL &&
					!NPC->client->ps.saberInFlight)
				{
					if (Distance(NPC->enemy->currentOrigin, NPC->currentOrigin) >= 120)
					{
						NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_ALORA_SPIN_THROW,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
						NPC->client->ps.weaponTime = NPC->client->ps.torsoAnimTimer;
					}
				}
			}
			// Alora flip-toward-player behavior
			else if (NPC->enemy
				&& ucmd.forwardmove > 0
				&& fabs(static_cast<float>(ucmd.rightmove)) < 32
				&& !(ucmd.buttons & BUTTON_WALKING)
				&& !(ucmd.buttons & BUTTON_ATTACK)
				&& NPC->client->ps.saberMove == LS_READY
				&& (NPC->client->ps.legsAnim == BOTH_RUN_DUAL || NPC->client->ps.legsAnim == BOTH_RUN_DUAL_BDROID))
			{
				if (Distance(NPC->enemy->currentOrigin, NPC->currentOrigin) > 80)
				{
					if (NPC->client->ps.legsAnim == BOTH_FLIP_F
						|| NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_1_MD2
						|| NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_2_MD2
						|| NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_3_MD2
						|| NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_1
						|| NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_2
						|| NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_3)
					{
						if (NPC->client->ps.legsAnimTimer <= 200 && Q_irand(0, 2))
						{
							NPC_SetAnim(NPC, SETANIM_BOTH,
								Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3),
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
						}
					}
					else if (!Q_irand(0, 6))
					{
						NPC_SetAnim(NPC, SETANIM_BOTH,
							Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3),
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
					}
				}
			}
		}
	}

	/* -------------------------------------------------------------------------
	   Main cleaned interaction logic
	   - Call this where your original block ran.
	   - Preserves original animations, voice events and timing.
	   ------------------------------------------------------------------------- */
	if (NPC && NPC->enemy && NPC->enemy->s.number < MAX_CLIENTS)
	{
		gentity_t* enemy = NPC->enemy;

		// quick exclusion by class
		if (NPC_IsExcludedForGestures(NPC))
		{
			// excluded classes do nothing here
		}
		else if (NPC_CanReactToEnemy(NPC, enemy) && IsSurrendering(enemy))
		{
			// Enemy is surrendering: gloat and sheathe saber if needed
			NPC_PlayGloatAndMaybeSheathe(NPC);
			return;
		}
		else if (NPC_CanReactToEnemy(NPC, enemy) && IsCowering(enemy))
		{
			// Enemy is cowering: gloat and sheathe saber if needed
			NPC_PlayGloatAndMaybeSheathe(NPC);
			return;
		}
		else if (NPC_CanReactToEnemy(NPC, enemy) && (enemy->client->ps.communicatingflags & (1 << CF_RESPECTING)))
		{
			// Enemy is showing respect: NPC bows or handsignal and may speak
			if (NPC->s.weapon == WP_SABER)
			{
				WP_DeactivateSaber(NPC);
				NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

				NPC_HandleSpeechDebounceAndIncrement(NPC);
			}
			else
			{
				NPC_SetAnim(NPC, SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

				NPC_HandleSpeechDebounceAndIncrement(NPC);
			}
		}
		else if (NPC_CanReactToEnemy(NPC, enemy) && (enemy->client->ps.communicatingflags & (1 << CF_GESTURING)))
		{
			// Enemy gestured: return gesture or taunt depending on saber and saber level
			if (NPC->s.weapon == WP_SABER)
			{
				switch (NPC->client->ps.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
				case SS_MEDIUM:
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER (2026-10-14)
					NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_DUAL:
					NPC->client->ps.SaberActivate();
					NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_STAFF:
					NPC->client->ps.SaberActivate();
					NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				default:
					break;
				}

				NPC_HandleSpeechDebounceAndIncrement(NPC);
			}
			else
			{
				NPC_SetAnim(NPC, SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPC_HandleSpeechDebounceAndIncrement(NPC);
			}
		}
	}

	// =====================
	// Dynamic Cinematic/Raven Switching
	// =====================
	if (!NPC || !NPC->client)
	{
		return;
	}

	// Conditions that *allow* cinematic mode
	qboolean cinematicAllowed = qfalse;

	if (g_spskill->integer >= 1)
	{
		// 1. Low health increases chance of cinematic mode
		if (NPC->health < (NPC->max_health * 0.35f))
		{
			if (!Q_irand(0, 2)) // ~33% chance
			{
				cinematicAllowed = qtrue;
			}
		}

		// 2. Low blockpoints increases chance of cinematic mode
		if (NPC->client->ps.blockPoints < 30)
		{
			if (!Q_irand(0, 1)) // ~50% chance
			{
				cinematicAllowed = qtrue;
			}
		}

		// =====================
		// Cinematic Mode
		// =====================
		if (cinematicAllowed && JediShouldAttack(NPC) && TIMER_Done(NPC, "stabDownGo")) // not while going for a ground stab
		{
			JediHandleSpacing(NPC);
			JediHandleCounterattacks(NPC);

			saberCombo_t combo = JediChooseCombo(NPC);

			if (combo.valid)
			{
				JediExecuteCombo(NPC, combo);

				// IMPORTANT:
			// Do NOT return here.
			// We want Raven movement/pathing to continue.
			}
		}
	}

	// =====================
	// Otherwise: Raven fallback logic continues below
	// =====================

	// 2026-11-10 (DH): the cinematic spacing above runs after Jedi_TimersApply, so hold at saber reach again here
	Jedi_HoldAtSaberReach();

	// If NAV is not moving us but ucmds are, set movement speed manually
	if (VectorCompare(NPC->client->ps.moveDir, vec3_origin) &&
		(ucmd.forwardmove || ucmd.rightmove))
	{
		if (ucmd.buttons & BUTTON_WALKING)
		{
			NPC->client->ps.speed = NPCInfo->stats.walkSpeed;
		}
		else
		{
			NPC->client->ps.speed = NPCInfo->stats.runSpeed;
		}
	}

	if (PM_SaberInStart(curmove) || PM_SaberInTransition(curmove))
	{
		ucmd.buttons |= BUTTON_ATTACK;
	}
}

qboolean Rosh_BeingHealed(const gentity_t* self)
{
	if (self
		&& self->NPC
		&& self->client
		&& self->NPC->aiFlags & NPCAI_ROSH
		&& self->flags & FL_UNDYING
		&& (self->health == 1 //need healing
			|| self->client->ps.powerups[PW_INVINCIBLE] > level.time)) //being healed
	{
		return qtrue;
	}
	return qfalse;
}

qboolean Rosh_TwinPresent()
{
	const gentity_t* foundTwin = G_Find(nullptr, FOFS(NPC_type), "DKothos");
	if (!foundTwin
		|| foundTwin->health < 0)
	{
		foundTwin = G_Find(nullptr, FOFS(NPC_type), "VKothos");
	}
	if (!foundTwin
		|| foundTwin->health < 0)
	{
		//oh well, both twins are dead...
		return qfalse;
	}
	return qtrue;
}

qboolean Rosh_TwinNearBy(const gentity_t* self)
{
	const gentity_t* foundTwin = G_Find(nullptr, FOFS(NPC_type), "DKothos");
	if (!foundTwin
		|| foundTwin->health < 0)
	{
		foundTwin = G_Find(nullptr, FOFS(NPC_type), "VKothos");
	}
	if (!foundTwin
		|| foundTwin->health < 0)
	{
		//oh well, both twins are dead...
		return qfalse;
	}
	if (self->client
		&& foundTwin->client)
	{
		if (Distance(self->currentOrigin, foundTwin->currentOrigin) <= 512.0f
			&& G_ClearLineOfSight(self->client->renderInfo.eyePoint, foundTwin->client->renderInfo.eyePoint,
				foundTwin->s.number, MASK_OPAQUE))
		{
			//make them look charge me for a bit while I do this
			TIMER_Set(self, "chargeMeUp", Q_irand(2000, 4000));
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean Kothos_HealRosh()
{
	if (NPC->client
		&& NPC->client->leader
		&& NPC->client->leader->client)
	{
		if (DistanceSquared(NPC->client->leader->currentOrigin, NPC->currentOrigin) <= 256 * 256
			&& G_ClearLineOfSight(NPC->client->leader->client->renderInfo.eyePoint, NPC->client->renderInfo.eyePoint,
				NPC->s.number, MASK_OPAQUE))
		{
			//NPC_FaceEntity( NPC->client->leader, qtrue );
			NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_FORCE_2HANDEDLIGHTNING_HOLD,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPC->client->ps.torsoAnimTimer = 1000;

			if (NPC->ghoul2.size())
			{
				mdxaBone_t bolt_matrix = { 0 };
				vec3_t fx_org = { 0 }, fx_dir = { 0 };
				const vec3_t angles = { 0, NPC->currentAngles[YAW], 0 };

				gi.G2API_GetBoltMatrix(NPC->ghoul2, NPC->playerModel,
					Q_irand(0, 1) ? NPC->handLBolt : NPC->handRBolt,
					&bolt_matrix, angles, NPC->currentOrigin, cg.time ? cg.time : level.time,
					nullptr, NPC->s.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(bolt_matrix, ORIGIN, fx_org);
				VectorSubtract(NPC->client->leader->currentOrigin, fx_org, fx_dir);
				VectorNormalize(fx_dir);
				G_PlayEffect(G_EffectIndex("force/kothos_beam.efx"), fx_org, fx_dir);
			}
			//BEG HACK LINE
			gentity_t* tent = G_TempEntity(NPC->currentOrigin, EV_KOTHOS_BEAM);
			tent->svFlags |= SVF_BROADCAST;
			tent->s.otherEntityNum = NPC->s.number;
			tent->s.otherentityNum2 = NPC->client->leader->s.number;
			//END HACK LINE

			NPC->client->leader->health += Q_irand(1 + g_spskill->integer * 2, 4 + g_spskill->integer * 3);
			//from 1-5 to 4-10
			if (NPC->client->leader->client)
			{
				if (NPC->client->leader->client->ps.legsAnim == BOTH_FORCEHEAL_START
					&& NPC->client->leader->health >= NPC->client->leader->max_health)
				{
					//let him get up now
					NPC_SetAnim(NPC->client->leader, SETANIM_BOTH, BOTH_FORCEHEAL_STOP,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_PlayEffect(G_EffectIndex("force/kothos_recharge.efx"), NPC->client->leader->playerModel, 0,
						NPC->client->leader->s.number, NPC->client->leader->currentOrigin,
						NPC->client->leader->client->ps.torsoAnimTimer, qfalse);
					//make him invincible while we recharge him
					NPC->client->leader->client->ps.powerups[PW_INVINCIBLE] = level.time + NPC->client->leader->client->
						ps.torsoAnimTimer;
					NPC->client->leader->NPC->ignorePain = qfalse;
					NPC->client->leader->health = NPC->client->leader->max_health;
				}
				else
				{
					G_PlayEffect(G_EffectIndex("force/kothos_recharge.efx"), NPC->client->leader->playerModel, 0,
						NPC->client->leader->s.number, NPC->client->leader->currentOrigin, 500, qfalse);
					NPC->client->leader->client->ps.powerups[PW_INVINCIBLE] = level.time + 500;
				}
			}
			//decrement
			NPC->count--;
			if (!NPC->count)
			{
				TIMER_Set(NPC, "healRoshDebounce", Q_irand(5000, 10000));
				NPC->count = 100;
			}
			//now protect me, too
			if (g_spskill->integer)
			{
				//not on easy
				G_PlayEffect(G_EffectIndex("force/kothos_recharge.efx"), NPC->playerModel, 0, NPC->s.number,
					NPC->currentOrigin, 500, qfalse);
				NPC->client->ps.powerups[PW_INVINCIBLE] = level.time + 500;
			}
			return qtrue;
		}
	}
	return qfalse;
}

static void Kothos_PowerRosh()
{
	if (NPC->client
		&& NPC->client->leader)
	{
		if (Distance(NPC->client->leader->currentOrigin, NPC->currentOrigin) <= 512.0f
			&& G_ClearLineOfSight(NPC->client->leader->client->renderInfo.eyePoint, NPC->client->renderInfo.eyePoint,
				NPC->s.number, MASK_OPAQUE))
		{
			NPC_FaceEntity(NPC->client->leader, qtrue);
			NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_FORCELIGHTNING_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPC->client->ps.torsoAnimTimer = 500;
			G_PlayEffect(G_EffectIndex("force/kothos_beam.efx"), NPC->playerModel, NPC->handLBolt, NPC->s.number,
				NPC->currentOrigin, 500, qfalse);
			if (NPC->client->leader->client)
			{
				//hmm, give him some force?
				NPC->client->leader->client->ps.forcePower++;
			}
		}
	}
}

static qboolean Kothos_Retreat()
{
	STEER::Activate(NPC);
	STEER::Evade(NPC, NPC->enemy);
	STEER::AvoidCollisions(NPC, NPC->client->leader);
	STEER::DeActivate(NPC, &ucmd);
	if (NPCInfo->aiFlags & NPCAI_BLOCKED)
	{
		if (level.time - NPCInfo->blockedDebounceTime > 1000)
		{
			return qfalse;
		}
	}
	return qtrue;
}

static float Twins_DangerDist()
{
	switch (g_spskill->integer)
	{
	case 0:
		return TWINS_DANGER_DIST_EASY;
	case 1:
		return TWINS_DANGER_DIST_MEDIUM;
	case 2:
	default:
		return TWINS_DANGER_DIST_HARD;
	}
}

static qboolean Jedi_InSpecialMove()
{
	if (NPC->client->ps.torsoAnim == BOTH_KYLE_PA_1
		|| NPC->client->ps.torsoAnim == BOTH_KYLE_PA_2
		|| NPC->client->ps.torsoAnim == BOTH_KYLE_PA_3
		|| NPC->client->ps.torsoAnim == BOTH_PLAYER_PA_1
		|| NPC->client->ps.torsoAnim == BOTH_PLAYER_PA_2
		|| NPC->client->ps.torsoAnim == BOTH_PLAYER_PA_3
		|| NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_END
		|| NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRABBED)
	{
		NPC_UpdateAngles(qtrue, qtrue);
		return qtrue;
	}

	if (Jedi_InNoAIAnim(NPC))
	{
		//in special anims, don't do force powers or attacks, just face the enemy
		if (NPC->enemy)
		{
			NPC_FaceEnemy(qtrue);
		}
		else
		{
			NPC_UpdateAngles(qtrue, qtrue);
		}
		return qtrue;
	}

	if (NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_START
		|| NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_HOLD)
	{
		if (!TIMER_Done(NPC, "draining"))
		{
			ucmd.buttons |= BUTTON_FORCE_DRAIN;
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return qtrue;
	}

	if (NPC->client->ps.torsoAnim == BOTH_TAVION_SWORDPOWER)
	{
		NPC->health += Q_irand(1, 2);
		if (NPC->health > NPC->max_health)
		{
			NPC->health = NPC->max_health;
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return qtrue;
	}

	if (NPC->client->ps.torsoAnim == BOTH_SCEPTER_START)
	{
		if (NPC->client->ps.torsoAnimTimer <= 100)
		{
			//go into the hold
			G_PlayEffect(G_EffectIndex("scepter/beam.efx"), NPC->weaponModel[1], NPC->genericBolt1, NPC->s.number, NPC->currentOrigin, 10000, qtrue);

			NPC->client->ps.legsAnimTimer = NPC->client->ps.torsoAnimTimer = 0;
			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_SCEPTER_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPC->client->ps.torsoAnimTimer += 200;
			NPC->painDebounceTime = level.time + NPC->client->ps.torsoAnimTimer;
			NPC->client->ps.pm_time = NPC->client->ps.torsoAnimTimer;
			NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
			VectorClear(NPC->client->ps.velocity);
			VectorClear(NPC->client->ps.moveDir);
		}
		if (NPC->enemy)
		{
			NPC_FaceEnemy(qtrue);
		}
		else
		{
			NPC_UpdateAngles(qtrue, qtrue);
		}
		return qtrue;
	}

	if (NPC->client->ps.torsoAnim == BOTH_SCEPTER_HOLD)
	{
		if (NPC->client->ps.torsoAnimTimer <= 100)
		{
			NPC->s.loopSound = 0;
			G_StopEffect(G_EffectIndex("scepter/beam.efx"), NPC->weaponModel[1], NPC->genericBolt1, NPC->s.number);
			NPC->client->ps.legsAnimTimer = NPC->client->ps.torsoAnimTimer = 0;
			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_SCEPTER_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPC->painDebounceTime = level.time + NPC->client->ps.torsoAnimTimer;
			NPC->client->ps.pm_time = NPC->client->ps.torsoAnimTimer;
			NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
			VectorClear(NPC->client->ps.velocity);
			VectorClear(NPC->client->ps.moveDir);
		}
		else
		{
			NPC->s.loopSound = G_SoundIndex("sound/weapons/scepter/loop.wav");
			Tavion_ScepterDamage();
		}
		if (NPC->enemy)
		{
			NPC_FaceEnemy(qtrue);
		}
		else
		{
			NPC_UpdateAngles(qtrue, qtrue);
		}
		return qtrue;
	}

	if (NPC->client->ps.torsoAnim == BOTH_SCEPTER_STOP)
	{
		if (NPC->enemy)
		{
			NPC_FaceEnemy(qtrue);
		}
		else
		{
			NPC_UpdateAngles(qtrue, qtrue);
		}
		return qtrue;
	}
	if (NPC->client->ps.torsoAnim == BOTH_TAVION_SCEPTERGROUND)
	{
		if (NPC->client->ps.torsoAnimTimer <= 1200
			&& !NPC->count)
		{
			Tavion_ScepterSlam();
			NPC->count = 1;
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return qtrue;
	}

	if (Jedi_CultistDestroyer(NPC))
	{
		if (!NPC->takedamage)
		{
			//ready to explode
			if (NPC->useDebounceTime <= level.time)
			{
				//this should damage everyone - FIXME: except other destroyers?
				NPC->client->playerTeam = TEAM_FREE; //FIXME: will this destroy wampas, tusken & rancors?
				WP_Explode(NPC);
				return qtrue;
			}
			if (NPC->enemy)
			{
				NPC_FaceEnemy(qfalse);
			}
			return qtrue;
		}
	}

	if (NPC->client->NPC_class == CLASS_REBORN)
	{
		if (NPCInfo->aiFlags & NPCAI_HEAL_ROSH)
		{
			if (!NPC->client->leader)
			{
				//find Rosh
				NPC->client->leader = G_Find(nullptr, FOFS(NPC_type), "rosh_dark");
			}
			if (NPC->client->leader)
			{
				gentity_t* rosh = NPC->client->leader;

				if (!rosh->client)
				{
					// Rosh exists but has no client – nothing to do here
					NPC_UpdateAngles(qtrue, qtrue);
					return qtrue;
				}

				qboolean helping_rosh = qfalse;

				NPC->flags |= FL_LOCK_PLAYER_WEAPONS;
				rosh->flags |= FL_UNDYING;
				rosh->client->ps.forcePowersKnown |= FORCE_POWERS_ROSH_FROM_TWINS;

				if (rosh->client->ps.legsAnim == BOTH_FORCEHEAL_START)
				{
					if (TIMER_Done(NPC, "healRoshDebounce"))
					{
						if (Kothos_HealRosh())
						{
							helping_rosh = qtrue;
						}
						else
						{
							// can't get to him!
							NPC_BSJedi_FollowLeader();
							NPC_UpdateAngles(qtrue, qtrue);
							return qtrue;
						}
					}
				}

				if (helping_rosh)
				{
					WP_ForcePowerStop(NPC, FP_LIGHTNING_STRIKE);
					WP_ForcePowerStop(NPC, FP_LIGHTNING);
					WP_ForcePowerStop(NPC, FP_DRAIN);
					WP_ForcePowerStop(NPC, FP_GRIP);
					WP_ForcePowerStop(NPC, FP_GRASP);
					NPC_FaceEntity(NPC->client->leader, qtrue);
					return qtrue;
				}
				if (NPC->enemy && DistanceSquared(NPC->enemy->currentOrigin, NPC->currentOrigin) < Twins_DangerDist())
				{
					if (NPC->enemy && Kothos_Retreat())
					{
						NPC_FaceEnemy(qtrue);
						if (TIMER_Done(NPC, "attackDelay"))
						{
							if (NPC->painDebounceTime > level.time
								|| NPC->health < 100 && Q_irand(-20, (g_spskill->integer + 1) * 10) > 0
								|| !Q_irand(0, 80 - g_spskill->integer * 20))
							{
								NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
								switch (Q_irand(0, 7 + g_spskill->integer)) //on easy: no lightning
								{
								case 0:
								case 1:
								case 2:
								case 3:
									ForceThrow(NPC, qfalse, qfalse);
									NPC->client->ps.weaponTime = Q_irand(1000, 3000) + (2 - g_spskill->integer) * 1000;
									if (NPC->painDebounceTime <= level.time
										&& NPC->health >= 100)
									{
										TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
									}
									break;
								case 4:
								case 5:
									ForceDrain2(NPC);
									NPC->client->ps.weaponTime = Q_irand(3000, 6000) + (2 - g_spskill->integer) * 2000;
									TIMER_Set(NPC, "draining", NPC->client->ps.weaponTime);
									if (NPC->painDebounceTime <= level.time && NPC->health >= 100)
									{
										TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
									}
									break;
								case 6:
								case 7:

									if (NPC->enemy && InFOV(NPC->enemy->currentOrigin, NPC->currentOrigin,
										NPC->client->ps.viewangles, 20, 30))
									{
										NPC->client->ps.weaponTime = Q_irand(3000, 6000) + (2 - g_spskill->integer) *
											2000;
										TIMER_Set(NPC, "gripping", 3000);
										if (NPC->painDebounceTime <= level.time && NPC->health >= 100)
										{
											TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
										}
									}
									break;
								case 8:
								case 9:
								default:
									ForceLightning(NPC);
									if (NPC->client->ps.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
									{
										NPC->client->ps.weaponTime = Q_irand(3000, 6000) + (2 - g_spskill->integer) *
											2000;
										TIMER_Set(NPC, "holdLightning", NPC->client->ps.weaponTime);
									}
									if (NPC->painDebounceTime <= level.time
										&& NPC->health >= 100)
									{
										TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
									}
									break;
								}
							}
						}
						else
						{
							NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
						}
						Jedi_TimersApply();
						return qtrue;
					}
					NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
				}
				else if (!G_ClearLOS(NPC, NPC->client->leader)
					|| DistanceSquared(NPC->currentOrigin, NPC->client->leader->currentOrigin) > 512 * 512)
				{
					//can't see Rosh or too far away, catch up with him
					if (!TIMER_Done(NPC, "attackDelay"))
					{
						NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
					}
					NPC_BSJedi_FollowLeader();
					NPC_UpdateAngles(qtrue, qtrue);
					return qtrue;
				}
				else
				{
					if (!TIMER_Done(NPC, "attackDelay"))
					{
						NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
					}
					STEER::Activate(NPC);
					STEER::Stop(NPC);
					STEER::DeActivate(NPC, &ucmd);
					NPC_FaceEnemy(qtrue);
					return qtrue;
				}
			}
			NPC_UpdateAngles(qtrue, qtrue);
		}
		else if (NPCInfo->aiFlags & NPCAI_ROSH)
		{
			if (NPC->flags & FL_UNDYING)
			{
				//Vil and/or Dasariah still around to heal me
				if (NPC->health == 1 //need healing
					|| NPC->client->ps.powerups[PW_INVINCIBLE] > level.time) //being healed
				{
					if (Rosh_TwinPresent())
					{
						if (!NPC->client->ps.weaponTime)
						{
							//not attacking
							if (NPC->client->ps.legsAnim != BOTH_FORCEHEAL_START
								&& NPC->client->ps.legsAnim != BOTH_FORCEHEAL_STOP)
							{
								//get down and wait for Vil or Dasariah to help us
								//FIXME: sound?
								NPC->client->ps.legsAnimTimer = NPC->client->ps.torsoAnimTimer = 0;
								NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_FORCEHEAL_START,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								NPC->client->ps.torsoAnimTimer = NPC->client->ps.legsAnimTimer = -1;
								NPC->client->ps.SaberDeactivate();
								NPCInfo->ignorePain = qtrue;
							}
						}
						NPC->client->ps.saberBlocked = BLOCKED_NONE;
						NPC->client->ps.saberMove = NPC->client->ps.saberMoveNext = LS_NONE;
						NPC->painDebounceTime = level.time + 500;
						NPC->client->ps.pm_time = 500;
						NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
						VectorClear(NPC->client->ps.velocity);
						VectorClear(NPC->client->ps.moveDir);
						return qtrue;
					}
				}
			}
		}
	}

	if (PM_SuperBreakWinAnim(NPC->client->ps.torsoAnim))
	{
		NPC_FaceEnemy(qtrue);
		if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			VectorClear(NPC->client->ps.velocity);
		}
		VectorClear(NPC->client->ps.moveDir);
		ucmd.rightmove = ucmd.forwardmove = ucmd.upmove = 0;
		return qtrue;
	}

	return qfalse;
}

// g_npcEvasionFix (2026-11-22, AI audit item 3): the non-saber branch of NPC_CheckEvasion below made gunners flee
// (NPC_StartFlee: up to 4 combat point searches, a "take cover" shout and a new 0.5-2.5 s attackDelay) on EVERY frame the
// enemy looked their way, fired roughly their way, or any missile was within 256 units (their own bolts too). So a
// trooper you aimed at hardly ever fired back, and the searches cost CPU. With the fix: being looked at is no reason to
// run; a shot aimed at them (30 degrees, 1 in 4) or an incoming missile (not their own or a teammate's, flying towards
// them) gives a short dodge to cover, at most once every 2-4 s; checks run 4 times a second. 0 = the old behaviour.
static qboolean NPC_EvasionFixOn(void)
{
	static cvar_t* g_npcEvasionFix = nullptr;

	if (!g_npcEvasionFix)
	{
		g_npcEvasionFix = gi.cvar("g_npcEvasionFix", "1", CVAR_ARCHIVE);
	}
	return g_npcEvasionFix && g_npcEvasionFix->integer ? qtrue : qfalse;
}

static void NPC_GunnerEvasion(void)
{
	qboolean threat = qfalse;
	vec3_t shot_dir = { 0 }, ang = { 0 };

	if (!TIMER_Done(NPC, "evadeCheck") || !TIMER_Done(NPC, "flee"))
	{
		return;
	}
	TIMER_Set(NPC, "evadeCheck", 250);

	VectorSubtract(NPC->currentOrigin, NPC->enemy->currentOrigin, shot_dir);
	vectoangles(shot_dir, ang);

	if (NPC->enemy->client->ps.weaponstate == WEAPON_FIRING
		&& In_field_of_vision(NPC->enemy->client->ps.viewangles, 30, ang) == qtrue
		&& !Q_irand(0, 3))
	{
		threat = qtrue;
	}

	if (!threat)
	{
		static gentity_t* entity_list[MAX_GENTITIES];
		vec3_t mins = { 0 }, maxs = { 0 };

		for (int e = 0; e < 3; e++)
		{
			mins[e] = NPC->currentOrigin[e] - 256.0f;
			maxs[e] = NPC->currentOrigin[e] + 256.0f;
		}
		const int num_ents = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

		for (int i = 0; i < num_ents && !threat; i++)
		{
			const gentity_t* missile = entity_list[i];
			vec3_t to_me = { 0 };

			if (!missile || !missile->inuse || missile->s.eType != ET_MISSILE || missile->s.pos.trType == TR_STATIONARY)
			{
				continue;
			}
			if (missile->owner == NPC
				|| missile->owner && missile->owner->client && missile->owner->client->playerTeam == NPC->client->playerTeam)
			{
				continue; // our own or a teammate's shot
			}
			VectorSubtract(NPC->currentOrigin, missile->currentOrigin, to_me);
			if (DotProduct(missile->s.pos.trDelta, to_me) <= 0.0f)
			{
				continue; // flying away from us
			}
			threat = qtrue;
		}
	}

	if (threat)
	{
		NPC_StartFlee(NPC->enemy, NPC->enemy->currentOrigin, AEL_DANGER, 500, 1000);
		TIMER_Set(NPC, "evadeCheck", Q_irand(2000, 4000));
	}
}

void NPC_CheckEvasion(void)
{
	vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
	float enemy_dist = 0.0f;
	float enemy_movespeed = 0.0f;

	// Camera mode disables AI evasion
	if (in_camera == qtrue)
	{
		return;
	}

	// Validate enemy pointer
	if (NPC->enemy == NULL ||
		NPC->enemy->inuse == qfalse ||
		(NPC->enemy->NPC != NULL && NPC->enemy->health <= 0))
	{
		return;
	}

	// Only certain classes are allowed to evade
	switch (NPC->client->NPC_class)
	{
	case CLASS_BARTENDER:
	case CLASS_BESPIN_COP:
	case CLASS_CLAW:
	case CLASS_COMMANDO:
	case CLASS_GALAK:
	case CLASS_GRAN:
	case CLASS_IMPERIAL:
	case CLASS_IMPWORKER:
	case CLASS_JAN:
	case CLASS_LANDO:
	case CLASS_MONMOTHA:
	case CLASS_PRISONER:
	case CLASS_PROTOCOL:
	case CLASS_REBEL:
	case CLASS_REELO:
	case CLASS_RODIAN:
	case CLASS_TRANDOSHAN:
	case CLASS_WEEQUAY:
	case CLASS_BOBAFETT:
	case CLASS_MANDO:
	case CLASS_SABOTEUR:
	case CLASS_STORMTROOPER:
	case CLASS_CLONETROOPER:
	case CLASS_STORMCOMMANDO:
	case CLASS_SWAMPTROOPER:
	case CLASS_NOGHRI:
	case CLASS_UGNAUGHT:
	case CLASS_WOOKIE:
		break;

	default:
		return;
	}

	// Predict enemy position 300ms ahead
	jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);

	// Saber enemy ? use saber evasion
	if (NPC->enemy->s.weapon == WP_SABER)
	{
		Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
		return;
	}

	// Non-saber enemy
	if (NPC->enemy->client != NULL && NPC_EvasionFixOn())
	{
		NPC_GunnerEvasion();
		return;
	}
	if (NPC->enemy->client != NULL)
	{
		vec3_t shot_dir = { 0 };
		vec3_t ang = { 0 };

		VectorSubtract(NPC->currentOrigin, NPC->enemy->currentOrigin, shot_dir);
		vectoangles(shot_dir, ang);

		// Enemy firing directly at us
		if (NPC->enemy->client->ps.weaponstate == WEAPON_FIRING &&
			In_field_of_vision(NPC->enemy->client->ps.viewangles, 90, ang) == qtrue)
		{
			if (NPC->enemy->s.weapon == WP_SABER)
			{
				Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
			}
			else
			{
				NPC_StartFlee(NPC->enemy, NPC->enemy->currentOrigin, AEL_DANGER, 1000, 3000);
			}
			return;
		}

		// Enemy looking toward us
		if (In_field_of_vision(NPC->enemy->client->ps.viewangles, 60, ang) == qtrue)
		{
			if (NPC->enemy->s.weapon == WP_SABER)
			{
				Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
			}
			else
			{
				NPC_StartFlee(NPC->enemy, NPC->enemy->currentOrigin, AEL_DANGER, 1000, 3000);
			}
			return;
		}

		// --- Missile scan ---
		static gentity_t* entity_list[MAX_GENTITIES];
		vec3_t mins{};
		vec3_t maxs{};

		for (int e = 0; e < 3; e++)
		{
			mins[e] = NPC->currentOrigin[e] - 256.0f;
			maxs[e] = NPC->currentOrigin[e] + 256.0f;
		}

		const int num_ents = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

		for (int i = 0; i < num_ents; i++)
		{
			const gentity_t* missile = entity_list[i];

			if (missile == NULL)
			{
				continue;
			}
			if (missile->inuse == qfalse)
			{
				continue;
			}

			if (missile->s.eType == ET_MISSILE)
			{
				// Missile incoming ? evade
				if (NPC->enemy->s.weapon == WP_SABER)
				{
					Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
				}
				else
				{
					NPC_StartFlee(NPC->enemy, NPC->enemy->currentOrigin, AEL_DANGER, 1000, 3000);
				}
				return;
			}
		}
	}
}

// Warzone port (2026-11-02), Jedi fall save (UQ1's idea, own code): a Jedi NPC that walks or leaps off
// a ledge with no floor below uses the force to leap back to the last ground it stood on, or onto its
// enemy. Only NPCs whose NPC file gives them force jump; jetpack classes keep their own method.
// g_jediFallSave: 0 = off, 1 = not while pushed / thrown / knocked down (pit kills stay), 2 = always.
// One save per Jedi every 10 s.
static vec3_t s_jediLastGround[MAX_GENTITIES];
static int s_jediLastGroundTime[MAX_GENTITIES];

static int Jedi_FallSaveMode()
{
	static cvar_t* g_jediFallSave = nullptr;
	if (!g_jediFallSave)
	{
		g_jediFallSave = gi.cvar("g_jediFallSave", "1", CVAR_ARCHIVE);
	}
	return g_jediFallSave ? g_jediFallSave->integer : 0;
}

static void Jedi_FallSaveTrackGround()
{
	const int n = NPC->s.number;
	const int groundNum = NPC->client->ps.groundEntityNum;
	if (groundNum == ENTITYNUM_NONE || NPC->waterlevel >= 2 || (NPC->client->ps.pm_flags & PMF_TIME_KNOCKBACK))
	{
		return;
	}
	const gentity_t* ground = &g_entities[groundNum];
	if (groundNum != ENTITYNUM_WORLD && (ground->client || ground->s.eType == ET_MOVER))
	{
		//not on another character or a lift: that ground moves away
		return;
	}
	VectorCopy(NPC->currentOrigin, s_jediLastGround[n]);
	s_jediLastGroundTime[n] = level.time;
}

static qboolean Jedi_FallSaveDeadlyFall()
{
	//no floor within 512 below, or the floor is lava / slime / sky / a trigger_hurt
	trace_t trace = { qfalse };
	vec3_t down = { 0 };
	VectorCopy(NPC->currentOrigin, down);
	down[2] -= 512.0f;
	gi.trace(&trace, NPC->currentOrigin, NPC->mins, NPC->maxs, down, NPC->s.number,
		NPC->clipmask | CONTENTS_LAVA | CONTENTS_SLIME, G2_NOCOLLIDE, 0);
	if (trace.startsolid || trace.allsolid)
	{
		return qfalse;
	}
	if (trace.fraction >= 1.0f || (trace.contents & (CONTENTS_LAVA | CONTENTS_SLIME)) || (trace.surfaceFlags & SURF_SKY))
	{
		return qtrue;
	}
	vec3_t floor = { 0 };
	VectorCopy(trace.endpos, floor);
	gi.trace(&trace, NPC->currentOrigin, NPC->mins, NPC->maxs, floor, NPC->s.number, CONTENTS_TRIGGER, G2_NOCOLLIDE, 0);
	if (trace.fraction < 1.0f && trace.entityNum >= 0 && trace.entityNum < ENTITYNUM_WORLD
		&& g_entities[trace.entityNum].classname && !Q_stricmp(g_entities[trace.entityNum].classname, "trigger_hurt"))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean Jedi_CheckFallSave()
{
	gclient_t* client = NPC->client;
	Jedi_FallSaveTrackGround();

	if (client->ps.groundEntityNum != ENTITYNUM_NONE || client->ps.velocity[2] > -200.0f || NPC->health <= 0)
	{
		//only while really falling
		return qfalse;
	}
	const int mode = Jedi_FallSaveMode();
	if (mode <= 0
		|| !(client->ps.forcePowersKnown & (1 << FP_LEVITATION))
		|| client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1
		|| client->NPC_class == CLASS_BOBAFETT || client->NPC_class == CLASS_MANDO || client->NPC_class == CLASS_ROCKETTROOPER
		|| in_camera || NPCInfo->behaviorState == BS_CINEMATIC || (NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
		|| NPC->waterlevel >= 2 || (client->ps.eFlags & EF_FORCE_GRIPPED)
		|| !TIMER_Done(NPC, "jediFallSave") || !TIMER_Done(NPC, "forceJumpChasing"))
	{
		return qfalse;
	}
	if (mode == 1 && (PM_InKnockDown(&client->ps) || (client->ps.pm_flags & PMF_TIME_KNOCKBACK)))
	{
		//pushed or thrown off: no save, pit kills stay
		return qfalse;
	}
	if (!Jedi_FallSaveDeadlyFall())
	{
		return qfalse;
	}

	vec3_t dest = { 0 };
	int goal = ENTITYNUM_NONE;
	const int n = NPC->s.number;
	const gentity_t* enemy = NPC->enemy;
	if (enemy && enemy->client && enemy->health > 0 && enemy->client->ps.groundEntityNum != ENTITYNUM_NONE
		&& enemy->currentOrigin[2] > NPC->currentOrigin[2] - 64.0f
		&& DistanceSquared(enemy->currentOrigin, NPC->currentOrigin) < 1024.0f * 1024.0f)
	{
		//leap at the enemy
		VectorCopy(enemy->currentOrigin, dest);
		goal = enemy->s.number;
	}
	else if (s_jediLastGroundTime[n] > 0 && s_jediLastGroundTime[n] <= level.time && level.time - s_jediLastGroundTime[n] < 5000
		&& DistanceSquared(s_jediLastGround[n], NPC->currentOrigin) < 1024.0f * 1024.0f)
	{
		//back to where we stood, a little away from the edge if there is floor there
		VectorCopy(s_jediLastGround[n], dest);
		vec3_t back = { 0 };
		VectorSet(back, -client->ps.velocity[0], -client->ps.velocity[1], 0.0f);
		if (VectorNormalize(back) > 0.0f)
		{
			vec3_t inside = { 0 }, below = { 0 };
			trace_t trace = { qfalse };
			VectorMA(dest, 48.0f, back, inside);
			VectorCopy(inside, below);
			below[2] -= 64.0f;
			gi.trace(&trace, inside, NPC->mins, NPC->maxs, below, NPC->s.number, NPC->clipmask, G2_NOCOLLIDE, 0);
			if (!trace.startsolid && !trace.allsolid && trace.fraction < 1.0f && trace.plane.normal[2] > 0.7f)
			{
				VectorCopy(inside, dest);
			}
		}
	}
	else
	{
		return qfalse;
	}

	Jedi_Jump(dest, goal);
	if (client->ps.pm_flags & PMF_TIME_KNOCKBACK)
	{
		client->ps.pm_flags &= ~PMF_TIME_KNOCKBACK;
		client->ps.pm_time = 0;
	}
	NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_FORCEJUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	client->ps.forceJumpZStart = NPC->currentOrigin[2];
	client->ps.pm_flags |= PMF_JUMPING;
	client->ps.forcePowersActive |= 1 << FP_LEVITATION;
	G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/jump.mp3");
	TIMER_Set(NPC, "jediFallSave", 10000);
	TIMER_Set(NPC, "jumpChaseDebounce", Q_irand(2000, 3000));

	vec3_t dir = { 0 };
	VectorSubtract(dest, NPC->currentOrigin, dir);
	NPCInfo->desiredYaw = vectoyaw(dir);
	ucmd.forwardmove = 0;
	ucmd.rightmove = 0;
	ucmd.upmove = 0;
	VectorClear(client->ps.moveDir);
	NPC_UpdateAngles(qtrue, qtrue);
	return qtrue;
}

void NPC_BSJedi_Default()
{
	if (Jedi_CheckFallSave())
	{
		//falling to our death: force leap to safety (Warzone port)
		return;
	}

	if (Jedi_InSpecialMove())
	{
		return;
	}

	if (NPC->s.weapon == WP_SABER && NPC->client->ps.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_3)
	{
		//ramp up his blocking
		NPC->client->ps.forcePowerLevel[FP_SABER_DEFENSE] = FORCE_LEVEL_3;
	}

	Jedi_CheckCloak();

	if (!NPC->enemy)
	{
		//don't have an enemy, look for one
		if ((!npc_is_jedi(NPC)) ||
			NPC->client->NPC_class == CLASS_BOBAFETT ||
			NPC->client->NPC_class == CLASS_MANDO ||
			NPC->client->NPC_class == CLASS_REBORN && NPC->s.weapon != WP_SABER ||
			NPC->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			NPC_BSST_Patrol();
		}
		else
		{
			Jedi_Patrol();
		}
	}
	else
	{
		//have an enemy
		if (Jedi_WaitingAmbush(NPC))
		{
			//we were still waiting to drop down - must have had enemy set on me outside my AI
			Jedi_Ambush(NPC);
		}

		if (Jedi_CultistDestroyer(NPC)
			&& !NPCInfo->charmedTime)
		{
			//destroyer
			//permanent effect
			NPCInfo->charmedTime = Q3_INFINITE;
			NPC->client->ps.forcePowersActive |= 1 << FP_RAGE;
			NPC->client->ps.forcePowerDuration[FP_RAGE] = Q3_INFINITE;
			NPC->s.loopSound = G_SoundIndex("sound/movers/objects/green_beam_lp2.wav");
		}

		if (NPC->client->NPC_class == CLASS_BOBAFETT || NPC->client->NPC_class == CLASS_MANDO)
		{
			if (NPC->enemy->enemy != NPC && NPC->health == NPC->client->pers.maxHealth && DistanceSquared(
				NPC->currentOrigin, NPC->enemy->currentOrigin) > 800 * 800)
			{
				NPCInfo->scriptFlags |= SCF_ALT_FIRE;
				Boba_ChangeWeapon(WP_DISRUPTOR);
				NPC_BSSniper_Default();
				return;
			}
		}

		if (NPC->enemy->s.weapon != WP_SABER)
		{//force users
			// Normal non-saber enemy
			if (!in_camera)
			{
				NPC_CheckEvasion();
			}

			Jedi_Attack();
		}
		else
		{
			Jedi_Attack();
		}

		Jedi_HoldSwingForBlockCycle(); // 2026-11-10: blocked, no swing before his block has finished

		npc_check_speak(NPC);

		//if we have multiple-jedi combat, probably need to keep checking (at certain debounce intervals) for a better (closer, more active) enemy and switch if needbe...
		if ((!ucmd.buttons && !NPC->client->ps.forcePowersActive || NPC->enemy && NPC->enemy->health <= 0) && NPCInfo->
			enemyCheckDebounceTime < level.time)
		{
			//not doing anything (or walking toward a vanquished enemy
			gentity_t* sav_enemy = NPC->enemy;
			NPC->enemy = nullptr;
			gentity_t* new_enemy = NPC_CheckEnemy(static_cast<qboolean>(NPCInfo->confusionTime < level.time && NPCInfo->insanityTime < level.time), qfalse, qfalse);
			NPC->enemy = sav_enemy;
			if (new_enemy && new_enemy != sav_enemy)
			{
				//picked up a new enemy!
				NPC->lastEnemy = NPC->enemy;
				G_SetEnemy(NPC, new_enemy);
			}
			NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(1000, 3000);
		}
	}
	if (NPC->client->ps.saber[0].type == SABER_SITH_SWORD
		&& NPC->weaponModel[0] != -1)
	{
		if (NPC->health < 100
			&& !Q_irand(0, 20))
		{
			Tavion_SithSwordRecharge();
		}
	}
}

#else // MP game

#include "game/b_local.h"
#include "game/NPC_steer.h"
#include "game/g_nav.h"
#include "game/anims.h"
#include "game/w_saber.h"
#include "game/bg_weapons.h"

extern qboolean BG_SabersOff(const playerState_t* ps);

extern void CG_DrawAlert(vec3_t origin, float rating);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern void ForceJump(gentity_t* self, const usercmd_t* ucmd);
extern qboolean PM_InRoll(const playerState_t* ps);
extern void WP_ResistForcePush(gentity_t* self, const gentity_t* pusher, qboolean no_penalty);
extern qboolean G_EntIsBreakable(int entityNum);

#define	MAX_VIEW_DIST		2048
#define MAX_VIEW_SPEED		100
#define	JEDI_MAX_LIGHT_INTENSITY 64
#define	JEDI_MIN_LIGHT_THRESHOLD 10
#define	JEDI_MAX_LIGHT_THRESHOLD 50

#define	DISTANCE_SCALE		0.25f
#define	SPEED_SCALE			0.25f
#define	FOV_SCALE			0.5f
#define	LIGHT_SCALE			0.25f

#define	REALIZE_THRESHOLD	0.6f
#define CAUTIOUS_THRESHOLD	( REALIZE_THRESHOLD * 0.3 )

#define	MAX_CHECK_THRESHOLD	1

extern void NPC_ClearLookTarget(const gentity_t* self);
extern void NPC_SetLookTarget(const gentity_t* self, int entNum, int clear_time);
extern void NPC_TempLookTarget(const gentity_t* self, int lookEntNum, int minLookTime, int maxLookTime);
extern qboolean G_ExpandPointToBBox(vec3_t point, const vec3_t mins, const vec3_t maxs, int ignore, int clipmask);
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
void Boba_FireDecide(void);
extern void Player_CheckBurn(const gentity_t* self);
extern void player_Burn(const gentity_t* self);

extern gitem_t* BG_FindItemForAmmo(const ammo_t ammo);
extern void PM_AddFatigue(playerState_t* ps, int fatigue);

extern void ForceThrow(gentity_t* self, qboolean pull);
extern void ForceLightning(gentity_t* self);
extern void ForceHeal(gentity_t* self);
extern void ForceRage(gentity_t* self);
extern void ForceProtect(gentity_t* self);
extern void ForceAbsorb(gentity_t* self);
extern int WP_MissileBlockForBlock(int saber_block);
extern qboolean G_GetHitLocFromSurfName(gentity_t* ent, const char* surfName, int* hit_loc, vec3_t point, vec3_t dir,
	vec3_t blade_dir, int mod);
extern qboolean WP_ForcePowerUsable(const gentity_t* self, forcePowers_t forcePower);
extern qboolean WP_ForcePowerAvailable(const gentity_t* self, forcePowers_t forcePower, int overrideAmt);
extern void WP_ForcePowerStop(gentity_t* self, forcePowers_t forcePower);
extern void WP_DeactivateSaber(const gentity_t* self);
extern void WP_ActivateSaber(gentity_t* self);

extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInSpecialAttack(int anim);
extern qboolean PM_SaberInAttack(int move);
extern qboolean PM_SaberInBounce(const int move);
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_SaberInKnockaway(int move);
extern qboolean PM_SaberInReflect(int move);
extern qboolean PM_SaberInBrokenParry(int move);
extern qboolean PM_SaberInDeflect(int move);
extern qboolean PM_SpinningSaberAnim(int anim);
extern qboolean PM_FlippingAnim(int anim);
extern qboolean PM_RollingAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean BG_InRoll(const playerState_t* ps, int anim);
extern qboolean PM_CrouchAnim(int anim);
void NPC_CheckEvasion(void);
extern void ForceDashAnimDash(gentity_t* self);

extern qboolean NPC_SomeoneLookingAtMe(const gentity_t* ent);

extern int WP_GetVelocityForForceJump(const gentity_t* self, vec3_t jump_vel, const usercmd_t* ucmd);

extern void G_TestLine(vec3_t start, vec3_t end, int color, int time);

qboolean Jedi_WaitingAmbush(const gentity_t* self);
extern qboolean in_camera;

extern int bg_parryDebounce[];

static int jediSpeechDebounceTime[NPCTEAM_NUM_TEAMS]; //used to stop several jedi from speaking all at once
// playerTeam as an index into it (NPCTEAM_SOLO was past the end of the old TEAM_NUM_TEAMS array)
#define JEDI_SPEECH_TEAM(team) ((unsigned)(team) < NPCTEAM_NUM_TEAMS ? (team) : NPCTEAM_FREE)
//Local state enums
enum
{
	LSTATE_NONE = 0,
	LSTATE_UNDERFIRE,
	LSTATE_INVESTIGATE,
};

enum
{
	BTS_NONE,

	// Attack
	//--------
	BTS_RIFLE,
	// Uses Jedi / Seeker Movement
	BTS_MISSILE,
	// Uses Jedi / Seeker Movement
	BTS_SNIPER,
	// Uses Special Movement Internal To This File
	BTS_FLAMETHROW,
	// Locked In Place
	// Waiting
	//---------
	BTS_AMBUSHWAIT,
	// Goto CP & Wait

	BTS_MAX
};

// ---- externs for the SP port ----
extern qboolean BG_InKnockDown(int anim);
extern qboolean NPC_IsAlive(const gentity_t* self, const gentity_t* npc);
extern qboolean PM_InGetUp(const playerState_t* ps);
extern qboolean PM_SaberInMassiveBounce(int anim);
extern qboolean PM_SaberInBashedAnim(int anim);
extern qboolean PM_SaberInReturn(int move);
extern qboolean G_ValidEnemy(const gentity_t* self, const gentity_t* enemy);
extern qboolean NPC_IsOversized(const gentity_t* self);
extern qboolean IsSurrendering(const gentity_t* self);
extern qboolean IsCowering(const gentity_t* self);
extern void AddNPCBlockPointBonus(const gentity_t* self);
extern qboolean WP_AbsorbKick(gentity_t* hit_ent, gentity_t* pusher, vec3_t push_dir);
extern void ForceStasis(gentity_t* self);
extern void ForceDestruction(gentity_t* self);
extern void ForceLightningStrike(gentity_t* self);
extern void ForceFear(gentity_t* self);
extern qboolean BG_StabDownAnim(int anim);
extern int bg_parryDebounce[];
#ifndef SETANIM_AFLAG_BLOCKPACE
#define SETANIM_AFLAG_BLOCKPACE (SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART)
#endif
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern qboolean BG_IsAlreadyinTauntAnim(int anim);
extern qboolean PM_SaberInnonblockableAttack(int anim_in);
extern qboolean PM_Saberinstab(int move);
// SP's g_SerenityJediEngineMode: MP always uses mode 2 (block points)
static int jedi_engine_mode = 2;
// SP's in_camera: MP has no SP cinematic camera
static qboolean jedi_in_camera = qfalse;

// ---- SP top-level declarations (ported) ----
/*
#============================================================================
# Copyright (C) 2013 - 2018, SerenityJediEngine2027 contributors
#
# This file is part of the SerenityJediEngine2027 source code.
#
# SerenityJediEngine2027 is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, see <http://www.gnu.org/licenses/>.
#============================================================================
*/

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2019 SJE   		                    ///
///								    https://www.moddb.com/mods/movie-duels											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

//Externs

//Locals

/*
-------------------------
Jedi_SaberBlock

Pick proper block anim

FIXME: Based on difficulty level/enemy saber combat skill, make this decision-making more/less effective

NOTE: always blocking projectiles in this func!

-------------------------
*/

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////

/*
-------------------------
NPC_BSJedi_FollowLeader
-------------------------
*/

/*
-------------------------
Jedi_Attack
-------------------------
*/

// =====================================================
// Jedi_Attack Cinematic Hybrid System
// =====================================================

// =====================
// Combo Container
// =====================

typedef struct saberCombo_s
{
	qboolean          valid;
	saberMoveName_t  moves[4];
	int               length;
	qboolean          useForcePushFinisher;
} saberCombo_t;

// =====================
// Cinematic Signature Combos
// =====================

// Fast style (agile, mostly directional, occasional acrobatics)
static const saberMoveName_t s_fastSignatureCombos[][4] =
{
	// Pure directional, quick exchanges
	{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,          LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,          LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_A_T2B,          LS_NONE },

	// Directional into light acrobatic finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_A_LUNGE,        LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_FLIP_SLASH,   LS_NONE },

	// Slightly more cinematic: special in the middle, directional close
	{ LS_A_FLIP_STAB, LS_A_R2L, LS_A_T2B,        LS_NONE }
};

// Medium style (balanced, classic Jedi duelist)
static const saberMoveName_t s_mediumSignatureCombos[][4] =
{
	// Core directional chains
	{ LS_A_TL2BR, LS_A_L2R,   LS_A_TR2BL,        LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_A_T2B,          LS_NONE },
	{ LS_A_L2R,   LS_A_T2B,   LS_A_R2L,          LS_NONE },

	// Directional into a controlled special finisher
	{ LS_A_TL2BR, LS_A_TR2BL, LS_SPINATTACK,     LS_NONE },
	{ LS_A_L2R,   LS_A_R2L,   LS_A_BACKFLIP_ATK, LS_NONE },

	// Slightly more cinematic: special in the middle
	{ LS_A_LUNGE, LS_A_R2L,   LS_A_T2B,          LS_NONE }
};

// Strong style (heavy, aggressive, Sith-like)
static const saberMoveName_t s_strongSignatureCombos[][4] =
{
	// Heavy directional pressure
	{ LS_A_T2B,   LS_A_BR2TL, LS_A_T2B,          LS_NONE },
	{ LS_A_R2L,   LS_A_L2R,   LS_A_T2B,          LS_NONE },
	{ LS_A_TR2BL, LS_A_TL2BR, LS_A_T2B,          LS_NONE },

	// Directional into brutal special finisher
	{ LS_A_T2B,   LS_A_BR2TL, LS_SPINATTACK,     LS_NONE },
	{ LS_A_R2L,   LS_A_T2B,   LS_A_LUNGE,        LS_NONE },

	// Cinematic: special in the middle, heavy close
	{ LS_A_FLIP_SLASH, LS_A_R2L, LS_A_T2B,       LS_NONE }
};

// Dual style (flashy, flowing, more specials but still grounded)
static const saberMoveName_t s_dualSignatureCombos[][4] =
{
	// Directional dual chains
	{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,              LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,              LS_NONE },

	// Dual spin as finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_DUAL_SPIN_PROTECT,  LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_SPINATTACK_DUAL,    LS_NONE },

	// Cinematic: special in the middle
	{ LS_SPINATTACK_ALORA, LS_A_R2L, LS_A_T2B,       LS_NONE }
};

// Staff style (wide arcs, Maul-like, a bit more special-heavy)
static const saberMoveName_t s_staffSignatureCombos[][4] =
{
	// Wide directional arcs
	{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,          LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,          LS_NONE },

	// Staff special as finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_STAFF_SOULCAL,  LS_NONE },
	{ LS_A_T2B,   LS_A_BR2TL, LS_STAFF_SOULCAL,  LS_NONE },

	// Cinematic: special in the middle
	{ LS_STAFF_SOULCAL, LS_A_R2L, LS_A_T2B,      LS_NONE }
};

// Light cinematic pool (shorter, safer)
static const saberMoveName_t s_lightComboPool[][3] =
{
	{ LS_A_L2R,   LS_A_R2L,   LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_NONE },
	{ LS_A_R2L,   LS_A_T2B,   LS_NONE },
	{ LS_A_L2R,   LS_A_T2B,   LS_NONE }
};

// Heavy/aggressive pool (longer, riskier)
static const saberMoveName_t s_heavyComboPool[][4] =
{
	{ LS_A_T2B,   LS_A_BR2TL, LS_A_T2B,        LS_NONE },
	{ LS_A_R2L,   LS_A_L2R,   LS_A_T2B,        LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,        LS_NONE },

	// Occasional cinematic finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_SPINATTACK,   LS_NONE },
	{ LS_A_T2B,   LS_A_BR2TL, LS_A_LUNGE,      LS_NONE }
};

static const saberMoveName_t s_duelistCounterPool[][3] =
{
	{ LS_A_R2L,   LS_A_T2B,   LS_NONE },
	{ LS_A_L2R,   LS_A_T2B,   LS_NONE },
	{ LS_A_TR2BL, LS_A_TL2BR, LS_NONE },

	// Occasional stylish punish
	{ LS_A_LUNGE, LS_A_T2B,   LS_NONE }
};

// =====================
// Counterattack Handler
// =====================
#define AIFLAG_COUNTERATTACK ((1 << 20))
#define AIFLAG_HEAVYCOUNTER ((1 << 21))
#define AIFLAG_RIPOSTE ((1 << 22))
#define AIFLAG_FORCECOUNTER ((1 << 23))
#define AIFLAG_SPINCOUNTER ((1 << 24))

// ---- MP top-level declarations ----

extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);

extern void ChangeWeapon(const gentity_t* ent, int new_weapon);

float G_GroundDistance(const gentity_t* self);

#define	BOBA_FLAMEDURATION			3000

typedef struct wristWeapon_s
{
	int theMissile;
	int dummyForcePower;
	int whichWeapon;
	qboolean alt_fire;
	int maxShots;
	int animTimer;
	int animDelay;
	int fireAnim;
	qboolean fullyCharged;
	qboolean leftBolt;
	qboolean hold;
} wristWeapon_t;

wristWeapon_t missileStates[4] = {
	{
		BOBA_MISSILE_ROCKET, FP_FIRST, WP_ROCKET_LAUNCHER, qfalse, 1, BOBA_FLAMEDURATION, 150, BOTH_FLAMETHROWER,
		qfalse, qtrue, qtrue
	},
	{
		BOBA_MISSILE_LASER, FP_GRIP, WP_EMPLACED_GUN, qfalse, 5, BOBA_FLAMEDURATION, 150, BOTH_FLAMETHROWER, qfalse,
		qtrue, qtrue
	},
	{ BOBA_MISSILE_DART, FP_FIRST, WP_DISRUPTOR, qfalse, 1, 1500, 200, BOTH_PULL_IMPALE_STAB, qfalse, qfalse, qtrue },
	{ BOBA_MISSILE_VIBROBLADE, FP_DRAIN, WP_MELEE, qfalse, 1, 1000, 100, BOTH_PULL_IMPALE_STAB, qfalse, qfalse, qfalse }
};

extern void WP_FireWristMissile(gentity_t* ent, vec3_t start, vec3_t dir);

////////////////////////////////////////////////////////////////////////////////////////
// Defines
////////////////////////////////////////////////////////////////////////////////////////
#define		BOBA_FLAMEDURATION			3000
#define		BOBA_FLAMETHROWRANGE		128
#define		BOBA_FLAMETHROWSIZE			40
#define		BOBA_FLAMETHROWDAMAGEMIN	1//10
#define		BOBA_FLAMETHROWDAMAGEMAX	5//40
#define		BOBA_ROCKETRANGEMIN			300
#define		BOBA_ROCKETRANGEMAX			2000

extern qboolean PM_PainAnim(int anim);

extern qboolean WP_SaberCanTurnOffSomeBlades(const saberInfo_t* saber);
extern qboolean G_ValidSaberStyle(const gentity_t* ent, int saber_style);

extern qboolean G_InGetUpAnim(const playerState_t* ps);

extern qboolean PM_InOnGroundAnim(const int anim);

extern qboolean G_CanKickEntity(const gentity_t* self, const gentity_t* target);
extern saberMoveName_t G_PickAutoKick(gentity_t* self, const gentity_t* enemy);
extern float NPC_EnemyRangeFromBolt(int boltIndex);
extern qboolean PM_SaberInTransition(int move);
extern void ForceDrain(gentity_t* self);
extern qboolean PM_CrouchAnim(int anim);
static qboolean shoot;
static float enemyDist;
#define MELEE_DIST_SQUARED 6400

extern int PM_AnimLength(const animNumber_t anim);

extern qboolean PM_InRollIgnoreTimer(const playerState_t* ps);
extern qboolean PM_InAirKickingAnim(int anim);
extern qboolean BG_StabDownAnim(int anim);
extern qboolean PM_SuperBreakLoseAnim(int anim);
extern qboolean PM_SuperBreakWinAnim(int anim);

extern qboolean FlyingCreature(const gentity_t* ent);
extern qboolean NAV_DirSafe(const gentity_t* self, vec3_t dir, float dist);
extern qboolean NAV_MoveDirSafe(const gentity_t* self, const usercmd_t* cmd, float distScale);

/*
-------------------------
Jedi_SaberBlock

Pick proper block anim

FIXME: Based on difficulty level/enemy saber combat skill, make this decision-making more/less effective

NOTE: always blocking projectiles in this func!

-------------------------
*/
extern qboolean PM_LockedAnim(int anim);
extern qboolean G_FindClosestPointOnLineSegment(const vec3_t start, const vec3_t end, const vec3_t from, vec3_t result);

extern float wp_saber_length(const gentity_t* ent);

extern float ShortestLineSegBewteen2LineSegs(vec3_t start1, vec3_t end1, vec3_t start2, vec3_t end2, vec3_t close_pnt1,
	vec3_t close_pnt2);

extern qboolean NPC_CheckFallPositionOK(const gentity_t* NPC, vec3_t position);

static qboolean enemy_in_striking_range = qfalse;

extern float WP_SpeedOfMissileForWeapon(int wp, qboolean alt_fire);

#define	APEX_HEIGHT		200.0f
#define	PARA_WIDTH		(sqrt(APEX_HEIGHT)+sqrt(APEX_HEIGHT))
#define	JUMP_SPEED		200.0f

extern void G_UcmdMoveForDir(const gentity_t* self, usercmd_t* cmd, vec3_t dir);

extern void RT_FireDecide(void);

extern qboolean G_ClearLineOfSight(const vec3_t point1, const vec3_t point2, int ignore, int clipmask);

#define TWINS_DANGER_DIST_EASY (128.0f*128.0f)
#define TWINS_DANGER_DIST_MEDIUM (192.0f*192.0f)
#define TWINS_DANGER_DIST_HARD (256.0f*256.0f)

extern void WP_Explode(gentity_t* self);

extern void NPC_BSST_Patrol(void);
extern void NPC_BSSniper_Default(void);

// ---- prototypes ----
static int jedi_get_kata_cooldown_duration(void);
static qboolean Jedi_Trainer(const gentity_t* self);
static qboolean NPC_IsJedi(const gentity_t* self);
static qboolean npc_force_master(const gentity_t* self);
static qboolean npc_is_sith_lord(const gentity_t* self);
static qboolean npc_should_not_throw_saber(const gentity_t* self);
qboolean npc_is_light_jedi(const gentity_t* self);
qboolean npc_is_dark_jedi(const gentity_t* self);
static qboolean npc_is_staff_style(const gentity_t* self);
static qboolean npc_is_dual_style(const gentity_t* self);
static qboolean npc_can_do_slap(void);
void npc_cultist_destroyer_precache(void);
void npc_shadow_trooper_precache(void);
void npc_rosh_dark_precache(void);
static void npc_sbd_precache(void);
void Jedi_ClearTimers(const gentity_t* ent);
qboolean Jedi_CultistDestroyer(const gentity_t* self);
static qboolean Jedi_CultistForceUser(const gentity_t* self);
static qboolean jedi_forbidden_kicker(const gentity_t* self);
void Jedi_PlayBlockedPushSound(const gentity_t* self);
void Jedi_PlayDeflectSound(const gentity_t* self);
void NPC_Jedi_PlayConfusionSound(const gentity_t* self);
qboolean Jedi_StopKnockdown(gentity_t* self, const vec3_t push_dir);
void NPC_TavionScepter_Precache(void);
void NPC_TavionSithSword_Precache(void);
static void Tavion_ScepterDamage(void);
static void Tavion_ScepterSlam(void);
static void Tavion_StartScepterBeam(void);
static void Tavion_StartScepterSlam(void);
static void Tavion_SithSwordRecharge(void);
static void player_Decloak(gentity_t* self);
static qboolean self_is_gunner(const gentity_t* self);
void player_Cloak(gentity_t* self);
void Jedi_Cloak(gentity_t* self);
void Jedi_Decloak(gentity_t* self);
static void Jedi_CheckCloak(void);
static void Self_CheckCloak(gentity_t* self);
static void Jedi_Aggression(const gentity_t* self, const int change);
static void Jedi_AggressionErosion(const int amt);
void NPC_Jedi_RateNewEnemy(const gentity_t* self, const gentity_t* enemy);
static void Jedi_Rage(void);
static void Jedi_RageStop(const gentity_t* self);
static qboolean Jedi_BattleTaunt(void);
static qboolean Jedi_ClearPathToSpot(vec3_t dest, const int impact_ent_num);
qboolean NPC_MoveDirClear(const int forwardmove, const int rightmove, const qboolean reset);
static void Jedi_HoldPosition(void);
static qboolean Jedi_Move(gentity_t* goal, const qboolean retreat);
static qboolean Jedi_Hunt(void);
static void Jedi_StartBackOff(void);
static void JediDirectionalDashDodge(gentity_t* NPC, gentity_t* enemy);
static void JediDirectionalDashAttack(gentity_t* NPC, gentity_t* enemy);
static qboolean Jedi_Track(void);
static qboolean Jedi_Retreat(void);
static qboolean Jedi_Advance(void);
static void Jedi_AdjustSaberAnimLevel(const gentity_t* self, int new_level);
static void Jedi_CheckDecreasesaber_anim_level(void);
static qboolean Jedi_DecideKick(void);
void Kyle_GrabEnemy(void);
static void NPC_GrabPlayer(void);
void Kyle_TryGrab(void);
static qboolean Kyle_CanDoGrab(void);
static qboolean NPC_HandleSlapMelee(gentity_t* NPC, gentity_t* enemy, int enemyDist);
static void Jedi_CombatDistance(const int enemy_dist);
static qboolean Jedi_Strafe(const int strafe_time_min, const int strafe_time_max, const int next_strafe_time_min, const int next_strafe_time_max, const qboolean walking);
static evasionType_t Jedi_CheckFlipEvasions(gentity_t* self, const float rightdot);
int Jedi_ReCalcParryTime(const gentity_t* self, const evasionType_t evasion_type);
static qboolean Jedi_SaberBusy(const gentity_t* self);
static qboolean Jedi_InNoAIAnim(const gentity_t* self);
static void Jedi_CheckJumpEvasionSafety(usercmd_t* cmd, const evasionType_t evasion_type);
evasionType_t jedi_saber_block_go(gentity_t* self, usercmd_t* cmd, vec3_t p_hitloc, vec3_t phit_dir, const gentity_t* incoming, const float dist);
static evasionType_t Jedi_CheckEvadeSpecialAttacks(void);
static qboolean Jedi_SaberBlock(void);
static qboolean Jedi_EvasionRoll(gentity_t* ai_ent);
static void Jedi_EvasionSaber(vec3_t enemy_movedir, const float enemy_dist, vec3_t enemy_dir);
static gentity_t* Jedi_FindEnemyInCone(const gentity_t* self, gentity_t* fallback, const float minDot);
static void jedi_set_enemy_info(vec3_t enemy_dest, vec3_t enemy_dir, float* enemy_dist, vec3_t enemy_movedir, float* enemy_movespeed, const int prediction);
void NPC_EvasionSaber(void);
static void Jedi_FaceEnemy(const qboolean doPitch);
static void Jedi_DebounceDirectionChanges(void);
void Jedi_TimersApply(void);
static void Jedi_CombatTimersUpdate(const int enemy_dist);
static void Jedi_CombatIdle(const int enemy_dist);
static qboolean Jedi_AttackDecide(const int enemy_dist);
static qboolean Jedi_Jump(vec3_t dest, const int goal_ent_num);
static qboolean Jedi_TryJump(const gentity_t* goal);
static qboolean Jedi_Jumping(const gentity_t* goal);
static void Jedi_CheckEnemyMovement(const float enemy_dist);
static void Jedi_CheckJumps(void);
void RT_CheckJump(void);
static void Jedi_Combat(void);
void NPC_Jedi_Pain(gentity_t* self, gentity_t* attacker, const int damage);
static qboolean Jedi_CheckDanger(void);
qboolean Jedi_CheckAmbushPlayer(void);
void Jedi_Ambush(gentity_t* self);
qboolean Jedi_WaitingAmbush(const gentity_t* self);
static void Jedi_Patrol(void);
static qboolean Jedi_CanPullBackSaber(const gentity_t* self);
void NPC_BSJedi_FollowLeader(void);
static qboolean NPC_CanDoKata(gentity_t* self);
static qboolean Jedi_CheckKataAttack(void);
static qboolean NPC_IsExcludedForGestures(gentity_t* NPC);
static qboolean NPC_CanReactToEnemy(gentity_t* NPC, gentity_t* enemy);
static void NPC_PlayGloatAndMaybeSheathe(gentity_t* NPC);
static void NPC_HandleSpeechDebounceAndIncrement(gentity_t* NPC);
static inline void JediPressAttack(void);
static inline void JediPressAltAttack(void);
static float JediDistanceToEnemy(gentity_t* self);
static qboolean JediInAttackRange(gentity_t* self, float minDist, float maxDist);
static qboolean JediHasLineOfSight(gentity_t* self);
static qboolean JediAttackCooldownReady(gentity_t* self);
static void JediSetAttackCooldown(gentity_t* self, int ms);
static qboolean Jedi_CanUseKata(gentity_t* self);
static void JediHandleSpacing(gentity_t* self);
static void JediHandleCounterattacks(gentity_t* self);
static saberCombo_t JediBuildCombo(const saberMoveName_t* moves, int maxLen);
static saberCombo_t JediChooseCombo(gentity_t* self);
static void JediExecuteCombo(gentity_t* self, const saberCombo_t* combo);
static qboolean JediShouldAttack(gentity_t* self);
static void Jedi_Attack(void);
qboolean Rosh_BeingHealed(const gentity_t* self);
static qboolean Rosh_TwinPresent(void);
static qboolean Rosh_TwinNearBy(const gentity_t* self);
qboolean Kothos_HealRosh(void);
void Kothos_PowerRosh(void);
static qboolean Kothos_Retreat(void);
static float Twins_DangerDist(void);
static qboolean Jedi_InSpecialMove(void);
void NPC_CheckEvasion(void);
void NPC_BSJedi_Default(void);
extern void npc_check_speak(gentity_t* speaker_npc); // NPC_AI_Stormtrooper.c (SP: idle combat chatter, g_Advancedaitalk)
void Boba_Precache(void);
void Boba_ChangeWeapon(const int wp);
qboolean Boba_StopKnockdown(gentity_t* self, const gentity_t* pusher, const vec3_t push_dir, const qboolean force_knockdown);
static void Boba_SetJetpackAnims(const gentity_t* self);
void Boba_FlyStart(gentity_t* self);
void Boba_ForceFlyStart(gentity_t* self, const int jetTime);
void Boba_FlyStop(gentity_t* self);
qboolean Boba_Flying(const gentity_t* self);
void Boba_FlyThink(gentity_t* self);
void Boba_SetBolts(const gentity_t* self);
void Boba_JetpackDecideDefault(void);
void Boba_JetpackDecideCombat(void);
void Boba_ChooseWeapon(void);
void Boba_FireFlameThrower(gentity_t* self);
void Boba_StartFlameThrower(gentity_t* self);
void Boba_DoFlameThrower(gentity_t* self);
void Boba_DoSniper(const gentity_t* self);
void Boba_FireWristMissile(gentity_t* self, const int whichMissile);
void Boba_EndWristMissile(const gentity_t* self, const int which_missile);
void Boba_TacticsSelect(void);
void Boba_DoAmbushWait(gentity_t* self);
void Boba_Tactics(void);
float G_GroundDistance(const gentity_t* self);
void Boba_FireDecide(void);
void Sphereshield_On(gentity_t* self);
void Sphereshield_Off(gentity_t* self);
saberMoveName_t G_PickAutoMultiKick(gentity_t* self, qboolean allowSingles, qboolean storeMove);
qboolean Jedi_QuickReactions(gentity_t* self);
static qboolean PM_EvasionAnim(const int anim);
static qboolean PM_EvasionHoldAnim(const int anim);
static qboolean NPC_Should_Block(const gentity_t* npc);
static qboolean wp_saber_Off_Dash_Evasion(gentity_t* self, vec3_t hitloc);
static qboolean wp_saber_block_check_random(gentity_t* self, vec3_t hitloc);

// MP has no "being grasped" / "being drained" flag on the victim (SP EF_FORCE_GRASPED / EF_FORCE_DRAINED)
static qboolean jedi_being_grasped(const gentity_t* ent)
{
	if (!ent)
	{
		return qfalse;
	}
	for (int i = 0; i < level.num_entities; i++)
	{
		const gentity_t* holder = &g_entities[i];
		if (holder->inuse && holder->client && holder->client->graspEntityNum == ent->s.number + 1)
		{
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean jedi_being_drained(const gentity_t* ent)
{
	if (!ent)
	{
		return qfalse;
	}
	for (int i = 0; i < level.num_entities; i++)
	{
		const gentity_t* drainer = &g_entities[i];
		if (drainer->inuse && drainer->client && drainer->client->ps.fd.forcePowersActive & 1 << FP_DRAIN
			&& drainer->client->ps.fd.forceDrainEntNum == ent->s.number)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// Difficulty-based special attack helpers
static int jedi_get_kata_cooldown_duration(void)
{
	// Kata cooldown duration based on difficulty
	// Padawan (g_spskill 0): 10-16 seconds (more recovery time)
	// Jedi (g_spskill 1): 7-12 seconds (standard)
	// Jedi Knight / Jedi Master (g_spskill 2): 5-9 seconds (faster attacks)
	switch (g_npcspskill.integer)
	{
	case 0: // Padawan
		return Q_irand(10000, 16000);
	case 1: // Jedi
		return Q_irand(7000, 12000);
	case 2: // Jedi Knight / Jedi Master
	default:
		return Q_irand(5000, 9000);
	}
}

static qboolean Jedi_Trainer(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
	if (self->client->NPC_class == CLASS_KYLE
		&& self->s.weapon == WP_SABER
		&& Q_stricmp("JediSaberTrainer", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean NPC_IsJedi(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_SITHLORD:
	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LUKE:
	case CLASS_MORGANKATARN:
	case CLASS_REBORN:
	case CLASS_SHADOWTROOPER:
	case CLASS_TAVION:
	case CLASS_ALORA:
	case CLASS_YODA:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

static qboolean npc_force_master(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_SITHLORD:
	case CLASS_REBORN:
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

static qboolean npc_is_sith_lord(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
		return qtrue;
	default:
		break;
	}

	return qfalse;
}

static qboolean npc_should_not_throw_saber(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
	case CLASS_KYLE:
	case CLASS_LUKE:
		return qtrue;
	default:
		break;
	}

	return qfalse;
}

qboolean npc_is_light_jedi(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LUKE:
	case CLASS_MONMOTHA:
	case CLASS_MORGANKATARN:
	case CLASS_YODA:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

qboolean npc_is_dark_jedi(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_ALORA:
	case CLASS_DESANN:
	case CLASS_REBORN:
	case CLASS_SHADOWTROOPER:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

static qboolean npc_is_staff_style(const gentity_t* self)
{
	if (!Q_stricmp("md_magnaguard", self->NPC_type)
		|| !Q_stricmp("md_inquisitor", self->NPC_type)
		|| !Q_stricmp("md_inquisitor_rebels", self->NPC_type)
		|| !Q_stricmp("md_templeguard_inquisitor", self->NPC_type)
		|| !Q_stricmp("md_5thbrother", self->NPC_type)
		|| !Q_stricmp("md_7thsister", self->NPC_type)
		|| !Q_stricmp("md_8thbrother", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels2", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels3", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels4", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels5", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels6", self->NPC_type)
		|| !Q_stricmp("md_jbrute", self->NPC_type)
		|| !Q_stricmp("md_templeguard", self->NPC_type)
		|| !Q_stricmp("md_sidious_tcw", self->NPC_type)
		//
		|| !Q_stricmp("md_maul_tcw_staff", self->NPC_type)
		|| !Q_stricmp("md_maul_solo", self->NPC_type)
		|| !Q_stricmp("md_maul_solo_hood", self->NPC_type)
		|| !Q_stricmp("md_mau_luke", self->NPC_type)
		|| !Q_stricmp("md_mau_luke_robed", self->NPC_type)
		|| !Q_stricmp("md_mau_luke_hooded", self->NPC_type)
		//
		|| !Q_stricmp("md_savage", self->NPC_type)
		|| !Q_stricmp("md_galen", self->NPC_type)
		|| !Q_stricmp("md_galen_jt", self->NPC_type)
		|| !Q_stricmp("md_galencjr", self->NPC_type)
		|| !Q_stricmp("md_starkiller", self->NPC_type)
		|| !Q_stricmp("md_sithstalker", self->NPC_type)
		|| !Q_stricmp("md_stk_lord", self->NPC_type)
		|| !Q_stricmp("md_stk_tat", self->NPC_type)
		|| !Q_stricmp("darthdesolous", self->NPC_type)
		|| !Q_stricmp("purge_trooper", self->NPC_type)
		|| !Q_stricmp("cal_kestis_staff", self->NPC_type)
		|| !Q_stricmp("md_2ndsister", self->NPC_type)
		|| !Q_stricmp("md_shadowguard", self->NPC_type)
		|| !Q_stricmp("md_ven_dual", self->NPC_type)
		|| !Q_stricmp("md_pguard5", self->NPC_type)
		|| !Q_stricmp("md_mau_dof", self->NPC_type)
		|| !Q_stricmp("md_mau2_dof", self->NPC_type)
		|| !Q_stricmp("md_mau3_dof", self->NPC_type)
		|| !Q_stricmp("md_mag_egg", self->NPC_type)
		|| !Q_stricmp("md_mag_ga", self->NPC_type)
		|| !Q_stricmp("md_ven_ga", self->NPC_type)
		|| !Q_stricmp("darthphobos", self->NPC_type)
		|| !Q_stricmp("md_tus5_tc", self->NPC_type)
		|| !Q_stricmp("md_sta_tfu", self->NPC_type)
		|| !Q_stricmp("md_gua1_tfu", self->NPC_type)
		|| !Q_stricmp("md_sta_cs", self->NPC_type)
		|| !Q_stricmp("md_gua_am", self->NPC_type)
		|| !Q_stricmp("md_gua2_am", self->NPC_type)
		|| !Q_stricmp("md_mag_am", self->NPC_type)
		|| !Q_stricmp("md_mag2_am", self->NPC_type)
		|| !Q_stricmp("JediF", self->NPC_type)
		|| !Q_stricmp("JediMaster", self->NPC_type)
		|| !Q_stricmp("jedi_kdm1", self->NPC_type)
		|| !Q_stricmp("jedi_tf1", self->NPC_type)
		|| !Q_stricmp("reborn_staff", self->NPC_type)
		|| !Q_stricmp("reborn_staff2", self->NPC_type)
		|| !Q_stricmp("RebornMasterStaff", self->NPC_type)
		|| !Q_stricmp("md_jed7_jt", self->NPC_type)
		|| !Q_stricmp("md_jed12_jt", self->NPC_type)
		|| !Q_stricmp("md_jed14_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster3_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster5_jt", self->NPC_type)
		|| !Q_stricmp("md_guard_jt", self->NPC_type)
		|| !Q_stricmp("md_guardboss_jt", self->NPC_type)
		|| !Q_stricmp("md_jedibrute_jt", self->NPC_type)
		|| !Q_stricmp("md_maul", self->NPC_type)
		|| !Q_stricmp("md_maul_robed", self->NPC_type)
		|| !Q_stricmp("md_maul_hooded", self->NPC_type)
		|| !Q_stricmp("md_maul_wots", self->NPC_type)
		|| !Q_stricmp("md_vindican", self->NPC_type)
		|| !Q_stricmp("md_vindican_hooded", self->NPC_type)
		|| !Q_stricmp("md_bandon", self->NPC_type)
		|| !Q_stricmp("md_bastila", self->NPC_type)
		|| !Q_stricmp("md_bastila_robed", self->NPC_type)
		|| !Q_stricmp("md_bastila_dark", self->NPC_type))
	{
		//staff only
		return qtrue;
	}

	return qfalse;
}

static qboolean npc_is_dual_style(const gentity_t* self)
{
	// holding two sabers (an NPCS.NPC file's saber2, or a script's SET_SABER2 - e.g. Barriss in the Clone Wars
	// mission): dual, whatever the NPCS.NPC type. The names below are only the NPCs that start with two.
	if (self->client && (self->client->saber[1].model[0] != 0))
	{
		return qtrue;
	}
	if (!Q_stricmp("md_grievous", self->NPC_type)
		|| !Q_stricmp("md_grievous4", self->NPC_type)
		|| !Q_stricmp("md_grievous_robed", self->NPC_type)
		|| !Q_stricmp("md_clone_assassin", self->NPC_type)
		|| !Q_stricmp("md_jango", self->NPC_type)
		|| !Q_stricmp("md_jango_geo", self->NPC_type)
		|| !Q_stricmp("md_ani_ep2_dual", self->NPC_type)
		|| !Q_stricmp("md_serra", self->NPC_type)
		|| !Q_stricmp("md_ahsoka", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_padawan", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_tcw", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_eva", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_totj", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_mortis", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7_r", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7_y", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7_y_r", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_rebels", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_rebels_poncho", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_tm", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_h_tm", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_p_tm", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_ahs", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_h_ahs", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_p_ahs", self->NPC_type)
		|| !Q_stricmp("md_ventress", self->NPC_type)
		|| !Q_stricmp("md_ven_ns", self->NPC_type)
		|| !Q_stricmp("md_ven_bh", self->NPC_type)
		|| !Q_stricmp("md_ven_dg", self->NPC_type)
		|| !Q_stricmp("md_asharad", self->NPC_type)
		|| !Q_stricmp("md_asharad_tus", self->NPC_type)
		|| !Q_stricmp("boba_fett", self->NPC_type)
		|| !Q_stricmp("boba_fett_esb", self->NPC_type)
		|| !Q_stricmp("md_pguard4", self->NPC_type)
		|| !Q_stricmp("md_grie_egg", self->NPC_type)
		|| !Q_stricmp("md_grie3_egg", self->NPC_type)
		|| !Q_stricmp("md_grie4_egg", self->NPC_type)
		|| !Q_stricmp("md_fet_ga", self->NPC_type)
		|| !Q_stricmp("md_fet2_ga", self->NPC_type)
		|| !Q_stricmp("md_fet3_ga", self->NPC_type)
		|| !Q_stricmp("md_ven2_ga", self->NPC_type)
		|| !Q_stricmp("md_ket_jt", self->NPC_type)
		|| !Q_stricmp("md_fet_ka", self->NPC_type)
		|| !Q_stricmp("md_fet2_ka", self->NPC_type)
		|| !Q_stricmp("md_clo2_rt", self->NPC_type)
		|| !Q_stricmp("md_clo5_rt", self->NPC_type)
		|| !Q_stricmp("reborn_dual", self->NPC_type)
		|| !Q_stricmp("reborn_dual2", self->NPC_type)
		|| !Q_stricmp("alora_dual", self->NPC_type)
		|| !Q_stricmp("JediTrainer", self->NPC_type)
		|| !Q_stricmp("jedi_zf2", self->NPC_type)
		|| !Q_stricmp("RebornMasterDual", self->NPC_type)
		|| !Q_stricmp("Tavion_scepter", self->NPC_type)
		|| !Q_stricmp("md_jed6_jt", self->NPC_type)
		|| !Q_stricmp("md_jed11_jt", self->NPC_type)
		|| !Q_stricmp("md_jed13_jt", self->NPC_type)
		|| !Q_stricmp("md_jediknight2_jt", self->NPC_type)
		|| !Q_stricmp("md_jediveteran2_jt", self->NPC_type)
		|| !Q_stricmp("md_jediveteran3_jt", self->NPC_type)
		|| !Q_stricmp("md_serra_jt", self->NPC_type)
		|| !Q_stricmp("md_jango_dual", self->NPC_type)
		|| !Q_stricmp("stormie_tfa_riot", self->NPC_type)
		|| !Q_stricmp("armorer", self->NPC_type)
		|| !Q_stricmp("md_malicos", self->NPC_type)
		|| !Q_stricmp("purge_trooper_dual", self->NPC_type)
		|| !Q_stricmp("md_krayt", self->NPC_type)
		|| !Q_stricmp("md_krayt_reborn", self->NPC_type)
		|| !Q_stricmp("md_boc", self->NPC_type)
		|| !Q_stricmp("md_maul_tcw_dual", self->NPC_type)
		|| !Q_stricmp("md_revanr", self->NPC_type)
		|| !Q_stricmp("md_revanr_nomask", self->NPC_type)
		|| !Q_stricmp("md_revanr_nomask_nh", self->NPC_type))
	{
		//dual only
		return qtrue;
	}

	return qfalse;
}

static qboolean npc_can_do_slap(void)
{
	if (NPCS.NPC->health <= 1
		|| PM_SaberInStart(NPCS.NPC->client->ps.saberMove)
		|| PM_SaberInTransition(NPCS.NPC->client->ps.saberMove)
		|| BG_InKnockDown(NPCS.NPC->client->ps.legsAnim)
		|| BG_InKnockDown(NPCS.NPC->client->ps.torsoAnim)
		|| PM_InRoll(&NPCS.NPC->client->ps)
		|| PM_SuperBreakLoseAnim(NPCS.NPC->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(NPCS.NPC->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(NPCS.NPC->client->ps.torsoAnim)
		|| PM_InSpecialJump(NPCS.NPC->client->ps.torsoAnim)
		|| PM_SaberInBounce(NPCS.NPC->client->ps.saberMove)
		|| PM_SaberInKnockaway(NPCS.NPC->client->ps.saberMove)
		|| PM_SaberInBrokenParry(NPCS.NPC->client->ps.saberMove)
		|| jedi_forbidden_kicker(NPCS.NPC)
		|| NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| NPCS.NPC->client->NPC_class == CLASS_YODA
		|| (NPCS.NPC->client->ps.fd.blockPoints < BLOCKPOINTS_FIVE)
		|| NPCS.NPC->client->ps.fd.forcePower < BLOCKPOINTS_FIVE)
	{
		return qfalse;
	}

	if (NPCS.NPC->client->NPC_class == CLASS_SITHLORD
		|| NPCS.NPC->client->NPC_class == CLASS_DESANN
		|| NPCS.NPC->client->NPC_class == CLASS_VADER
		|| NPCS.NPC->client->NPC_class == CLASS_JEDI
		|| NPCS.NPC->client->NPC_class == CLASS_KYLE
		|| NPCS.NPC->client->NPC_class == CLASS_LUKE
		|| NPCS.NPC->client->NPC_class == CLASS_MORGANKATARN
		|| NPCS.NPC->client->NPC_class == CLASS_REBORN
		|| NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER
		|| NPCS.NPC->client->NPC_class == CLASS_TAVION
		|| NPCS.NPC->client->NPC_class == CLASS_ALORA)
	{
		return qtrue;
	}

	return qfalse;
}

void npc_cultist_destroyer_precache(void)
{
	G_SoundIndex("sound/movers/objects/green_beam_lp2.wav");
	G_EffectIndex("force/destruction_exp");
}

void npc_shadow_trooper_precache(void)
{
	RegisterItem(BG_FindItemForAmmo(AMMO_FORCE));
	G_SoundIndex("sound/chars/shadowtrooper/cloak.wav");
	G_SoundIndex("sound/chars/shadowtrooper/decloak.wav");
}

void npc_rosh_dark_precache(void)
{
	G_EffectIndex("force/kothos_recharge.efx");
	G_EffectIndex("force/kothos_beam.efx");
}

static void npc_sbd_precache(void)
{
	G_SoundIndex("sound/chars/SBD/SBDWalk2.mp3");
	G_SoundIndex("sound/chars/SBD/SBDRun.mp3");
	G_SoundIndex("sound/chars/SBD/SBDStep.mp3");
	G_SoundIndex("sound/chars/SBD/SBDStep1.mp3");
	G_SoundIndex("sound/chars/SBD/SBDStep2.mp3");
	G_SoundIndex("sound/chars/SBD/SBDStep3.wav");
}

void Jedi_ClearTimers(const gentity_t* ent)
{
	TIMER_Set(ent, "roamTime", 0);
	TIMER_Set(ent, "chatter", 0);
	TIMER_Set(ent, "strafeLeft", 0);
	TIMER_Set(ent, "strafeRight", 0);
	TIMER_Set(ent, "noStrafe", 0);
	TIMER_Set(ent, "walking", 0);
	TIMER_Set(ent, "taunting", 0);
	TIMER_Set(ent, "parryTime", 0);
	TIMER_Set(ent, "parryReCalcTime", 0);
	TIMER_Set(ent, "forceJumpChasing", 0);
	TIMER_Set(ent, "jumpChaseDebounce", 0);
	TIMER_Set(ent, "moveforward", 0);
	TIMER_Set(ent, "moveback", 0);
	TIMER_Set(ent, "movenone", 0);
	TIMER_Set(ent, "moveright", 0);
	TIMER_Set(ent, "moveleft", 0);
	TIMER_Set(ent, "movecenter", 0);
	TIMER_Set(ent, "saberLevelDebounce", 0);
	TIMER_Set(ent, "noRetreat", 0);
	TIMER_Set(ent, "holdLightning", 0);
	TIMER_Set(ent, "gripping", 0);
	TIMER_Set(ent, "draining", 0);
	TIMER_Set(ent, "noturn", 0);
	TIMER_Set(ent, "specialEvasion", 0);
	TIMER_Set(ent, "smackTime", 0);
	TIMER_Set(ent, "TalkTime", 0);
	TIMER_Set(ent, "blocking", 0);
	TIMER_Set(ent, "regenerate", 0);
	TIMER_Set(ent, "TalkTiming", 0);
	TIMER_Set(ent, "noKata", 0);
	TIMER_Set(ent, "kyleTakesSaber", 0);
	TIMER_Set(ent, "grasping", 0);
	TIMER_Set(ent, "DeactivateTime", 0);
}

qboolean Jedi_CultistDestroyer(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
	if (self->client->NPC_class == CLASS_REBORN
		&& self->s.weapon == WP_MELEE
		&& Q_stricmp("cultist_destroyer", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean Jedi_CultistForceUser(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
	if (self->client->NPC_class == CLASS_REBORN
		&& Q_stricmp("cultist_destroyer", self->NPC_type) == 0
		|| Q_stricmp("cultist_grip", self->NPC_type) == 0
		|| Q_stricmp("cultist_lightning", self->NPC_type) == 0
		|| Q_stricmp("cultist_drain", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean jedi_forbidden_kicker(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}

	if (Q_stricmp("md_gorc", self->NPC_type) == 0
		|| Q_stricmp("md_maw", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

void Jedi_PlayBlockedPushSound(const gentity_t* self)
{
	if (self->s.number >= 0 && self->s.number < MAX_CLIENTS)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_OUTFLANK1, EV_OUTFLANK2), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, EV_PUSHFAIL, 3000);
		}
	}
	else if (self->health > 0 && self->NPC && self->NPC->blockedSpeechDebounceTime < level.time)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_OUTFLANK1, EV_OUTFLANK2), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, EV_PUSHFAIL, 3000);
		}
		self->NPC->blockedSpeechDebounceTime = level.time + 3000;
	}
}

void Jedi_PlayDeflectSound(const gentity_t* self)
{
	if (self->s.number >= 0 && self->s.number < MAX_CLIENTS)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_CHASE1, EV_CHASE3), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 3000);
		}
	}
	else if (self->health > 0 && self->NPC && self->NPC->blockedSpeechDebounceTime < level.time)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_CHASE1, EV_CHASE3), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 3000);
		}
		self->NPC->blockedSpeechDebounceTime = level.time + 3000;
	}
}

void NPC_Jedi_PlayConfusionSound(const gentity_t* self)
{
	if (self->health > 0)
	{
		if (self->client
			&& (self->client->NPC_class == CLASS_ALORA
				|| self->client->NPC_class == CLASS_TAVION
				|| self->client->NPC_class == CLASS_DESANN
				|| self->client->NPC_class == CLASS_SITHLORD
				|| self->client->NPC_class == CLASS_VADER))
		{
			G_AddVoiceEvent(self, Q_irand(EV_CONFUSE1, EV_CONFUSE3), 2000);
		}
		else if (Q_irand(0, 1))
		{
			if (!npc_is_dark_jedi(self))
			{
				G_AddVoiceEvent(self, Q_irand(EV_ESCAPING1, EV_ESCAPING3), 2000);
			}
			else
			{
				G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT3), 2000);
			}
		}
		else
		{
			if (!npc_is_dark_jedi(self))
			{
				G_AddVoiceEvent(self, Q_irand(EV_CONFUSE1, EV_CONFUSE3), 2000);
			}
			else
			{
				G_AddVoiceEvent(self, Q_irand(EV_GLOAT1, EV_GLOAT3), 2000);
			}
		}
	}
}

qboolean Jedi_StopKnockdown(gentity_t* self, const vec3_t push_dir)
{
	if (self->s.number < MAX_CLIENTS || !self->NPC)
	{
		//only NPCs
		return qfalse;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1)
	{
		//only force-users
		return qfalse;
	}

	if (self->client->moveType == MT_FLYSWIM)
	{
		//can't knock me down when I'm flying
		return qtrue;
	}

	if (self->NPC && self->NPC->aiFlags & NPCAI_BOSS_CHARACTER)
	{
		//bosses always get out of a knockdown
	}
	else if (Q_irand(0, RANK_CAPTAIN + 5) > self->NPC->rank)
	{
		//lower their rank, the more likely they are fall down
		return qfalse;
	}

	vec3_t p_dir = { 0 }, fwd = { 0 }, right = { 0 };
	const vec3_t ang = { 0, self->r.currentAngles[YAW], 0 };
	const int strafe_time = Q_irand(1000, 2000);

	AngleVectors(ang, fwd, right, NULL);
	VectorNormalize2(push_dir, p_dir);
	const float f_dot = DotProduct(p_dir, fwd);
	const float r_dot = DotProduct(p_dir, right);

	//flip or roll with it
	usercmd_t temp_cmd = { 0 };
	if (f_dot >= 0.4f)
	{
		temp_cmd.forwardmove = 127;
		TIMER_Set(self, "moveforward", strafe_time);
	}
	else if (f_dot <= -0.4f)
	{
		temp_cmd.forwardmove = -127;
		TIMER_Set(self, "moveback", strafe_time);
	}
	else if (r_dot > 0)
	{
		temp_cmd.rightmove = 127;
		TIMER_Set(self, "strafeRight", strafe_time);
		TIMER_Set(self, "strafeLeft", -1);
	}
	else
	{
		temp_cmd.rightmove = -127;
		TIMER_Set(self, "strafeLeft", strafe_time);
		TIMER_Set(self, "strafeRight", -1);
	}
	G_AddEvent(self, EV_JUMP, 0);

	if (!Q_irand(0, 1))
	{
		//flip
		self->client->ps.fd.forceJumpCharge = 280;
		ForceJump(self, &temp_cmd);
	}
	else
	{
		//roll
		TIMER_Set(self, "duck", strafe_time);
	}
	self->painDebounceTime = 0; //so we do something

	return qtrue;
}

//===============================================================================================
//TAVION BOSS
//===============================================================================================
void NPC_TavionScepter_Precache(void)
{
	//precashe tavion boss scepter effects
	G_EffectIndex("scepter/beam_warmup.efx");
	G_EffectIndex("scepter/beam.efx");
	G_EffectIndex("scepter/slam_warmup.efx");
	G_EffectIndex("scepter/slam.efx");
	G_EffectIndex("scepter/impact.efx");
	G_SoundIndex("sound/weapons/scepter/loop.wav");
	G_SoundIndex("sound/weapons/scepter/slam_warmup.wav");
	G_SoundIndex("sound/weapons/scepter/beam_warmup.wav");
}

void NPC_TavionSithSword_Precache(void)
{
	//precashe tavion boss sithsword effects
	G_EffectIndex("scepter/recharge.efx");
	G_EffectIndex("scepter/invincibility.efx");
	G_EffectIndex("scepter/sword.efx");
	G_SoundIndex("sound/weapons/scepter/recharge.wav");
}

static void Tavion_ScepterDamage(void)
{
	//Damage code for tavion's scepter weapon.
	if (!NPCS.NPC->ghoul2 || !NPCS.NPC->client->weaponGhoul2[1])
	{
		//sanity checks
		return;
	}

	if (NPCS.NPC->NPC->genericBolt1 != -1)
	{
		const int curTime = level.time;
		qboolean hit = qfalse;
		int lastHit = ENTITYNUM_NONE;

		for (int time = curTime - 25; time <= curTime + 25 && !hit; time += 25)
		{
			mdxaBone_t boltMatrix = { 0 };
			vec3_t tip = { 0 }, dir = { 0 }, base = { 0 }, angles = { 0 };
			trace_t trace = { 0 };

			VectorSet(angles, 0, NPCS.NPC->r.currentAngles[YAW], 0);

			trap->G2API_GetBoltMatrix(NPCS.NPC->client->weaponGhoul2[1], 0,
				NPCS.NPC->NPC->genericBolt1,
				&boltMatrix, angles, NPCS.NPC->r.currentOrigin, time,
				NULL, NPCS.NPC->modelScale);
			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, base);
			BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, dir);
			VectorMA(base, 512, dir, tip);
			trap->Trace(&trace, base, vec3_origin, vec3_origin, tip, NPCS.NPC->s.number, MASK_SHOT, qfalse, 0, 0);
			if (trace.fraction < 1.0f)
			{
				//hit something
				gentity_t* traceEnt = &g_entities[trace.entityNum];

				//FIXME: too expensive!
				//if ( time == curTime )
				{
					//UGH
					G_PlayEffect(G_EffectIndex("scepter/impact.efx"), trace.endpos, trace.plane.normal);
				}

				if (traceEnt->takedamage
					&& trace.entityNum != lastHit
					&& (!traceEnt->client || traceEnt == NPCS.NPC->enemy || traceEnt->client->NPC_class != NPCS.NPC->
						client->NPC_class))
				{
					//smack
					const int dmg = Q_irand(10, 20) * (g_npcspskill.integer + 1); //NOTE: was 6-12
					G_Damage(traceEnt, NPCS.NPC, NPCS.NPC, vec3_origin, trace.endpos, dmg, DAMAGE_NO_KNOCKBACK,
						MOD_SABER); //MOD_MELEE );
					if (traceEnt->client)
					{
						if (!Q_irand(0, 2))
						{
							G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_CONFUSE1, EV_CONFUSE2), 10000);
						}
						else
						{
							G_AddVoiceEvent(NPCS.NPC, EV_JDETECTED3, 10000);
						}
						G_Throw(traceEnt, dir, Q_flrand(50, 80));
						if (traceEnt->health > 0 && !Q_irand(0, 2)) //FIXME: base on skill!
						{
							//do pain on enemy
							G_Knockdown(traceEnt, NPCS.NPC, dir, 300, qtrue);
						}
					}
					hit = qtrue;
					lastHit = trace.entityNum;
				}
			}
		}
	}
}

// ============================================================================
// Tavion_ScepterSlam
//
// Performs Tavion’s scepter slam attack, applying area damage, knockback,
// breakable destruction, and visual effects. Modernized to remove large stack
// allocations (fixing MSVC C6262), add safety checks, explicit qboolean usage,
// and debug prints instead of asserts.
// ============================================================================
static void Tavion_ScepterSlam(void)
{
	// ----------------------------------------------------------------------
	// Safety: validate NPC and weapon ghoul2
	// ----------------------------------------------------------------------
	if (NPCS.NPC == NULL)
	{
		Com_Printf("Tavion_ScepterSlam ERROR: NPCS.NPC == NULL\n");
		return;
	}

	if (NPCS.NPC->ghoul2 == NULL || NPCS.NPC->client == NULL)
	{
		Com_Printf("Tavion_ScepterSlam ERROR: NPC ghoul2 or client missing\n");
		return;
	}

	if (NPCS.NPC->client->weaponGhoul2[1] == NULL)
	{
		// No weapon model → cannot slam
		return;
	}

	// ----------------------------------------------------------------------
	// Add bolt
	// ----------------------------------------------------------------------
	const int boltIndex =
		trap->G2API_AddBolt(NPCS.NPC->client->weaponGhoul2[1], 0, "*weapon");

	if (boltIndex == -1)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Move large objects off the stack (fixes MSVC C6262)
	// ----------------------------------------------------------------------
	static mdxaBone_t boltMatrix;                // ~16 KB
	static int radius_ents[MAX_GENTITIES];       // 4096 bytes

	vec3_t handle = { 0 };
	vec3_t bottom = { 0 };
	vec3_t angles = { 0 };
	trace_t trace = { 0 };

	const float radius = 300.0f;
	const float halfRad = radius * 0.5f;

	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };
	vec3_t entDir = { 0 };

	// ----------------------------------------------------------------------
	// Compute bolt matrix
	// ----------------------------------------------------------------------
	VectorSet(angles, 0.0f, NPCS.NPC->r.currentAngles[YAW], 0.0f);

	trap->G2API_GetBoltMatrix(
		NPCS.NPC->ghoul2,
		2,
		boltIndex,
		&boltMatrix,
		angles,
		NPCS.NPC->r.currentOrigin,
		level.time,
		NULL,
		NPCS.NPC->modelScale);

	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, handle);

	VectorCopy(handle, bottom);
	bottom[2] -= 128.0f;

	// ----------------------------------------------------------------------
	// Trace downward to find ground impact point
	// ----------------------------------------------------------------------
	trap->Trace(
		&trace,
		handle,
		vec3_origin,
		vec3_origin,
		bottom,
		NPCS.NPC->s.number,
		MASK_SHOT,
		qfalse,
		0,
		0);

	G_PlayEffect(G_EffectIndex("scepter/slam.efx"), trace.endpos, trace.plane.normal);

	// ----------------------------------------------------------------------
	// Build bounding box for radius search
	// ----------------------------------------------------------------------
	for (int i = 0; i < 3; i++)
	{
		mins[i] = trace.endpos[i] - radius;
		maxs[i] = trace.endpos[i] + radius;
	}

	// ----------------------------------------------------------------------
	// Find entities in radius
	// ----------------------------------------------------------------------
	const int num_ents = trap->EntitiesInBox(mins, maxs, radius_ents, 128);

	for (int i = 0; i < num_ents; i++)
	{
		const int entNum = radius_ents[i];

		if (entNum < 0 || entNum >= MAX_GENTITIES)
		{
			continue;
		}

		gentity_t* radius_ent = &g_entities[entNum];

		if (radius_ent->inuse == qfalse)
		{
			continue;
		}

		if (radius_ent == NPCS.NPC)
		{
			continue; // skip self
		}

		// ------------------------------------------------------------------
		// Breakables
		// ------------------------------------------------------------------
		if (radius_ent->client == NULL)
		{
			if (G_EntIsBreakable(radius_ent->s.number) == qtrue)
			{
				G_Damage(radius_ent, NPCS.NPC, NPCS.NPC,
					vec3_origin,
					radius_ent->r.currentOrigin,
					100,
					0,
					MOD_ROCKET_SPLASH);
			}
			continue;
		}

		// ------------------------------------------------------------------
		// Held entities cannot be thrown
		// ------------------------------------------------------------------
		if (radius_ent->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
		{
			continue;
		}

		// ------------------------------------------------------------------
		// Compute distance from slam point
		// ------------------------------------------------------------------
		VectorSubtract(radius_ent->r.currentOrigin, trace.endpos, entDir);
		const float dist = VectorNormalize(entDir);

		if (dist > radius)
		{
			continue;
		}

		// ------------------------------------------------------------------
		// Damage if close enough
		// ------------------------------------------------------------------
		if (dist < halfRad)
		{
			G_Damage(radius_ent, NPCS.NPC, NPCS.NPC,
				vec3_origin,
				radius_ent->r.currentOrigin,
				Q_irand(20, 30),
				DAMAGE_NO_KNOCKBACK,
				MOD_ROCKET_SPLASH);
		}

		// ------------------------------------------------------------------
		// Throw non‑heavy NPCs
		// ------------------------------------------------------------------
		if (radius_ent->client->NPC_class != CLASS_RANCOR &&
			radius_ent->client->NPC_class != CLASS_ATST)
		{
			float throwStr = 0.0f;

			if (g_npcspskill.integer > 1)
			{
				throwStr = 10.0f + (radius - dist) * 0.5f;
				if (throwStr > 150.0f)
				{
					throwStr = 150.0f;
				}
			}
			else
			{
				throwStr = 10.0f + (radius - dist) * 0.25f;
				if (throwStr > 85.0f)
				{
					throwStr = 85.0f;
				}
			}

			entDir[2] += 0.1f;
			VectorNormalize(entDir);

			G_Throw(radius_ent, entDir, throwStr);

			if (radius_ent->health > 0)
			{
				if (dist < halfRad ||
					radius_ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					G_Knockdown(radius_ent, NPCS.NPC, vec3_origin, 500, qtrue);
				}
			}
		}
	}
}

static void Tavion_StartScepterBeam(void)
{
	//Activate the scepter beam for the current NPC.
	//RAFIXME:  This probably needs to be moved to client side.
	mdxaBone_t boltMatrix = { 0 };
	vec3_t dir = { 0 }, base = { 0 }, angles = { 0 };

	VectorSet(angles, 0, NPCS.NPC->r.currentAngles[YAW], 0);

	trap->G2API_GetBoltMatrix(NPCS.NPC->client->weaponGhoul2[1], 0, NPCS.NPC->NPC->genericBolt1, &boltMatrix, angles,
		NPCS.NPC->r.currentOrigin, level.time, NULL, NPCS.NPC->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, base);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, dir);

	G_PlayEffect(G_EffectIndex("scepter/beam_warmup.efx"), base, dir);
	G_SoundOnEnt(NPCS.NPC, CHAN_ITEM, "sound/weapons/scepter/beam_warmup.wav");
	NPCS.NPC->client->ps.legsTimer = NPCS.NPC->client->ps.torsoTimer = 0;
	NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_SCEPTER_START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	NPCS.NPC->client->ps.torsoTimer += 200;
	NPCS.NPC->painDebounceTime = level.time + NPCS.NPC->client->ps.torsoTimer;
	NPCS.NPC->client->ps.pm_time = NPCS.NPC->client->ps.torsoTimer;
	NPCS.NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	VectorClear(NPCS.NPC->client->ps.velocity);
	VectorClear(NPCS.NPC->client->ps.moveDir);
}

static void Tavion_StartScepterSlam(void)
{
	mdxaBone_t boltMatrix = { 0 };
	vec3_t dir = { 0 }, base = { 0 }, angles = { 0 };

	VectorSet(angles, 0, NPCS.NPC->r.currentAngles[YAW], 0);

	trap->G2API_GetBoltMatrix(NPCS.NPC->client->weaponGhoul2[1], 0,
		NPCS.NPC->NPC->genericBolt1,
		&boltMatrix, angles, NPCS.NPC->r.currentOrigin, level.time,
		NULL, NPCS.NPC->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, base);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, dir);
	G_PlayEffect(G_EffectIndex("scepter/slam_warmup.efx"), base, dir);
	G_SoundOnEnt(NPCS.NPC, CHAN_ITEM, "sound/weapons/scepter/slam_warmup.wav");
	NPCS.NPC->client->ps.legsTimer = NPCS.NPC->client->ps.torsoTimer = 0;
	NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_TAVION_SCEPTERGROUND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	NPCS.NPC->painDebounceTime = level.time + NPCS.NPC->client->ps.torsoTimer;
	NPCS.NPC->client->ps.pm_time = NPCS.NPC->client->ps.torsoTimer;
	NPCS.NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	VectorClear(NPCS.NPC->client->ps.velocity);
	VectorClear(NPCS.NPC->client->ps.moveDir);
	NPCS.NPC->count = 0;
}

static void Tavion_SithSwordRecharge(void)
{
	if (NPCS.NPC->client->ps.torsoAnim != BOTH_TAVION_SWORDPOWER
		&& NPCS.NPC->count
		&& TIMER_Done(NPCS.NPC, "rechargeDebounce")
		&& NPCS.NPC->client->weaponGhoul2[0])
	{
		mdxaBone_t boltMatrix = { 0 };
		vec3_t dir = { 0 }, base = { 0 }, angles = { 0 };

		VectorSet(angles, 0, NPCS.NPC->r.currentAngles[YAW], 0);

		NPCS.NPC->s.loopSound = G_SoundIndex("sound/weapons/scepter/recharge.wav");
		const int boltIndex = trap->G2API_AddBolt(NPCS.NPC->client->weaponGhoul2[0], 0, "*weapon");
		NPCS.NPC->client->ps.legsTimer = NPCS.NPC->client->ps.torsoTimer = 0;
		NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_TAVION_SWORDPOWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		//RAFIXME:  This probably needs to be moved to client side.
		trap->G2API_GetBoltMatrix(NPCS.NPC->client->weaponGhoul2[0], 0,
			boltIndex,
			&boltMatrix, angles, NPCS.NPC->r.currentOrigin, level.time,
			NULL, NPCS.NPC->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, base);
		BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, dir);
		G_PlayEffect(G_EffectIndex("scepter/recharge.efx"), base, dir);
		NPCS.NPC->painDebounceTime = level.time + NPCS.NPC->client->ps.torsoTimer;
		NPCS.NPC->client->ps.pm_time = NPCS.NPC->client->ps.torsoTimer;
		NPCS.NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
		VectorClear(NPCS.NPC->client->ps.velocity);
		VectorClear(NPCS.NPC->client->ps.moveDir);
		NPCS.NPC->client->ps.powerups[PW_INVINCIBLE] = level.time + NPCS.NPC->client->ps.torsoTimer + 10000;
		G_PlayEffect(G_EffectIndex("scepter/invincibility.efx"), NPCS.NPC->r.currentOrigin, NPCS.NPC->r.currentAngles);
		TIMER_Set(NPCS.NPC, "rechargeDebounce", NPCS.NPC->client->ps.torsoTimer + 10000 + Q_irand(10000, 20000));
		NPCS.NPC->count--;
		//now you have a chance of killing her
		NPCS.NPC->flags &= ~FL_UNDYING;
	}
}

//======================================================================================
//END TAVION BOSS
//======================================================================================

static void player_Decloak(gentity_t* self)
{
	if (self && self->client)
	{
		self->flags &= ~FL_NOTARGET;
		if (self->client->ps.powerups[PW_CLOAKED])
		{
			//Uncloak
			self->client->ps.powerups[PW_CLOAKED] = 0;
			G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/shadowtrooper/decloak.wav");
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_DRAIN_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
}

static qboolean self_is_gunner(const gentity_t* self)
{
	switch (self->client->ps.weapon)
	{
	case WP_NOGHRI_STICK:
	case WP_TUSKEN_RIFLE:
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
	case WP_STUN_BATON:
	case WP_BRYAR_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

void player_Cloak(gentity_t* self)
{
	if (self)
	{
		self->flags |= FL_NOTARGET;
		if (self->client)
		{
			if (!self->client->ps.powerups[PW_CLOAKED])
			{
				//cloak
				self->client->ps.powerups[PW_CLOAKED] = Q3_INFINITE;
				G_Sound(self, CHAN_ITEM, G_SoundIndex("sound/chars/shadowtrooper/cloak.wav"));
				self->client->ps.cloakFuel -= 15;
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_PROTECT_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
}

void Jedi_Cloak(gentity_t* self)
{
	if (self)
	{
		self->flags |= FL_NOTARGET;
		if (self->client)
		{
			if (!self->client->ps.powerups[PW_CLOAKED])
			{
				//cloak
				self->client->ps.powerups[PW_CLOAKED] = Q3_INFINITE;
				G_Sound(self, CHAN_ITEM, G_SoundIndex("sound/chars/shadowtrooper/cloak.wav"));
				self->client->ps.cloakFuel -= 15;

				if (self->client->ps.saberHolstered > 1)
				{
					NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_PROTECT_FAST,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
		}
	}
}

void Jedi_Decloak(gentity_t* self)
{
	if (self)
	{
		self->flags &= ~FL_NOTARGET;
		if (self->client)
		{
			if (self->client->ps.powerups[PW_CLOAKED])
			{
				//Uncloak
				self->client->ps.powerups[PW_CLOAKED] = 0;

				G_Sound(self, CHAN_ITEM, G_SoundIndex("sound/chars/shadowtrooper/decloak.wav"));

				if (!(self->r.svFlags & SVF_BOT))
				{
					NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_DRAIN_RELEASE,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
		}
	}
}

static void Jedi_CheckCloak(void)
{
	if (NPCS.NPC
		&& NPCS.NPC->client
		&& NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER
		&& Q_stricmpn("shadowtrooper", NPCS.NPC->NPC_type, 13) == 0)
	{
		if ((!NPCS.NPC->client->ps.saberHolstered) ||
			NPCS.NPC->health <= 0 ||
			NPCS.NPC->client->ps.saberInFlight ||
			(NPCS.NPC->client->ps.fd.forceGripBeingGripped > level.time) ||
			jedi_being_grasped(NPCS.NPC) ||
			jedi_being_drained(NPCS.NPC) ||
			NPCS.NPC->painDebounceTime > level.time)
		{
			//can't be cloaked if saber is on, or dead or saber in flight or taking pain or being gripped
			Jedi_Decloak(NPCS.NPC);
		}
		else if (NPCS.NPC->health > 0
			&& !NPCS.NPC->client->ps.saberInFlight
			&& !((NPCS.NPC->client->ps.fd.forceGripBeingGripped > level.time))
			&& !(jedi_being_drained(NPCS.NPC))
			&& !(jedi_being_grasped(NPCS.NPC))
			&& NPCS.NPC->painDebounceTime < level.time)
		{
			//still alive, have saber in hand, not taking pain and not being gripped
			if (!PM_SaberInAttack(NPCS.NPC->client->ps.saberMove))
			{
				Jedi_Cloak(NPCS.NPC);
			}
		}
	}
}

static void Self_CheckCloak(gentity_t* self)
{
	if (self && self->client)
	{
		if (self->health <= 0 ||
			self->client->ps.saberInFlight ||
			(self->client->ps.fd.forceGripBeingGripped > level.time) ||
			jedi_being_drained(self) ||
			jedi_being_grasped(self) ||
			self->painDebounceTime > level.time)
		{
			//can't be cloaked if saber is on, or dead or saber in flight or taking pain or being gripped
			player_Decloak(self);
		}
		else if (self->health > 0
			&& !self->client->ps.saberInFlight
			&& !((self->client->ps.fd.forceGripBeingGripped > level.time))
			&& !(jedi_being_drained(self))
			&& !(jedi_being_grasped(self))
			&& self->painDebounceTime < level.time)
		{
			//still alive, have saber in hand, not taking pain and not being gripped
			player_Cloak(self);
		}
	}
}

/*
==========================================================================================
AGGRESSION
==========================================================================================
*/
static void Jedi_Aggression(const gentity_t* self, const int change)
{
	int upper_threshold = 0, lower_threshold = 0;

	self->NPC->stats.aggression += change;

	if (self->client->playerTeam == NPCTEAM_PLAYER)
	{
		//good guys are less aggressive
		upper_threshold = 10;
		lower_threshold = 5;
	}
	else
	{
		//bad guys are more aggressive
		if (npc_is_sith_lord(self))
		{
			upper_threshold = 20;
			lower_threshold = 10;
		}
		else
		{
			upper_threshold = 15;
			lower_threshold = 5;
		}
	}

	if (self->NPC->stats.aggression > upper_threshold)
	{
		self->NPC->stats.aggression = upper_threshold;
	}
	else if (self->NPC->stats.aggression < lower_threshold)
	{
		self->NPC->stats.aggression = lower_threshold;
	}
}

static void Jedi_AggressionErosion(const int amt)
{
	if (TIMER_Done(NPCS.NPC, "roamTime"))
	{
		//the longer we're not alerted and have no enemy, the more our aggression goes down
		TIMER_Set(NPCS.NPC, "roamTime", Q_irand(2000, 5000));
		Jedi_Aggression(NPCS.NPC, amt);
	}

	if (TIMER_Done(NPCS.NPC, "DeactivateTime") && NPCS.NPCInfo->stats.aggression < 10 && (!NPCS.NPC->client->ps.saberHolstered))
	{
		if (!NPC_IsAlive(NPCS.NPC, NPCS.NPC->enemy))
		{//only if our enemy is dead, otherwise we might need it again soon,turn off the saber
			WP_DeactivateSaber(NPCS.NPC);
			NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 3000);
		}
	}

	if (NPCS.NPCInfo->stats.aggression < 4
		|| NPCS.NPCInfo->stats.aggression < 6 && NPCS.NPC->client->NPC_class == CLASS_DESANN
		|| NPCS.NPCInfo->stats.aggression < 6 && NPCS.NPC->client->NPC_class == CLASS_VADER)
	{
		//turn off the saber
		WP_DeactivateSaber(NPCS.NPC);
		NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 3000);
	}
}

void NPC_Jedi_RateNewEnemy(const gentity_t* self, const gentity_t* enemy)
{
	float health_aggression = 0.0f;
	float weapon_aggression = 0.0f;

	switch (enemy->s.weapon)
	{
	case WP_SABER:
		health_aggression = (float)(self->health) / 200.0f * 6.0f;
		weapon_aggression = 7; //go after him
		break;
	case WP_BLASTER:
		if (DistanceSquared(self->r.currentOrigin, enemy->r.currentOrigin) < 65536) //256 squared
		{
			health_aggression = (float)(self->health) / 200.0f * 8.0f;
			weapon_aggression = 8; //go after him
		}
		else
		{
			health_aggression = 8.0f - (float)(self->health) / 200.0f * 8.0f;
			weapon_aggression = 2; //hang back for a second
		}
		break;
	default:
		health_aggression = (float)(self->health) / 200.0f * 8.0f;
		weapon_aggression = 6; //approach
		break;
	}
	//Average these with current aggression
	const int new_aggression = ceil(
		(health_aggression + weapon_aggression + (float)(self->NPC->stats.aggression)) / 3.0f);
	Jedi_Aggression(self, new_aggression - self->NPC->stats.aggression);

	//don't taunt right away
	TIMER_Set(self, "chatter", Q_irand(4000, 7000));
}

static void Jedi_Rage(void)
{
	Jedi_Aggression(NPCS.NPC, 10 - NPCS.NPCInfo->stats.aggression + Q_irand(-2, 2));
	TIMER_Set(NPCS.NPC, "roamTime", 0);
	TIMER_Set(NPCS.NPC, "chatter", 0);
	TIMER_Set(NPCS.NPC, "walking", 0);
	TIMER_Set(NPCS.NPC, "taunting", 0);
	TIMER_Set(NPCS.NPC, "jumpChaseDebounce", 0);
	TIMER_Set(NPCS.NPC, "movenone", 0);
	TIMER_Set(NPCS.NPC, "movecenter", 0);
	TIMER_Set(NPCS.NPC, "noturn", 0);
	TIMER_Set(NPCS.NPC, "TalkTime", 0);
	TIMER_Set(NPCS.NPC, "TalkTiming", 0);
	ForceRage(NPCS.NPC);
}

static void Jedi_RageStop(const gentity_t* self)
{
	if (self->NPC)
	{
		//calm down and back off
		TIMER_Set(self, "roamTime", 0);
		Jedi_Aggression(self, Q_irand(-5, 0));
	}
}

/*
==========================================================================================
SPEAKING
==========================================================================================
*/

static qboolean Jedi_BattleTaunt(void)
{
	if (TIMER_Done(NPCS.NPC, "chatter")
		&& !Q_irand(0, 3)
		&& NPCS.NPCInfo->blockedSpeechDebounceTime < level.time
		&& jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time)
	{
		int event = -1;
		if (NPCS.NPC->enemy
			&& NPCS.NPC->enemy->client
			&& (NPCS.NPC->enemy->client->NPC_class == CLASS_RANCOR
				|| NPCS.NPC->enemy->client->NPC_class == CLASS_WAMPA
				|| NPCS.NPC->enemy->client->NPC_class == CLASS_SAND_CREATURE))
		{
			//never taunt these mindless creatures
			//NOTE: howlers?  tusken?  etc?  Only reborn?
		}
		else
		{
			if (NPCS.NPC->client->playerTeam == NPCTEAM_PLAYER
				&& NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->NPC_class == CLASS_JEDI)
			{
				//a jedi fighting a jedi - training
				if (NPCS.NPC->client->NPC_class == CLASS_JEDI && NPCS.NPCInfo->rank == RANK_COMMANDER)
				{
					//only trainer taunts
					event = EV_TAUNT1;
				}
			}
			else
			{
				//reborn or a jedi fighting an enemy
				event = Q_irand(EV_TAUNT1, EV_TAUNT3);
			}
			if (event != -1)
			{
				G_AddVoiceEvent(NPCS.NPC, event, 3000);
				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime = level.time + 6000;
				if (NPCS.NPCInfo->aiFlags & NPCAI_ROSH)
				{
					TIMER_Set(NPCS.NPC, "chatter", Q_irand(15000, 20000));
				}
				else
				{
					TIMER_Set(NPCS.NPC, "chatter", Q_irand(12000, 15000));
				}

				if (NPCS.NPC->enemy &&
					NPCS.NPC->enemy->NPC &&
					NPCS.NPC->enemy->s.weapon == WP_SABER &&
					NPCS.NPC->enemy->client && (NPCS.NPC->enemy->client->NPC_class == CLASS_JEDI))
				{
					G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 2000);
				}
				return qtrue;
			}
		}
	}
	return qfalse;
}

/*
==========================================================================================
MOVEMENT
==========================================================================================
*/
static qboolean Jedi_ClearPathToSpot(vec3_t dest, const int impact_ent_num)
{
	trace_t trace = { 0 };
	vec3_t mins = { 0 }, end = { 0 }, dir = { 0 };
	float drop = 0.0f;

	//Offset the step height
	VectorSet(mins, NPCS.NPC->r.mins[0], NPCS.NPC->r.mins[1], NPCS.NPC->r.mins[2] + STEPSIZE);

	trap->Trace(&trace, NPCS.NPC->r.currentOrigin, mins, NPCS.NPC->r.maxs, dest, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);

	//Do a simple check
	if (trace.allsolid || trace.startsolid)
	{
		//inside solid
		return qfalse;
	}

	if (trace.fraction < 1.0f)
	{
		//hit something
		if (impact_ent_num != ENTITYNUM_NONE && trace.entityNum == impact_ent_num)
		{
			//hit what we're going after
			return qtrue;
		}
		return qfalse;
	}

	//otherwise, clear path in a straight line.
	//Now at intervals of my size, go along the trace and trace down STEPSIZE to make sure there is a solid floor.
	VectorSubtract(dest, NPCS.NPC->r.currentOrigin, dir);
	const float dist = VectorNormalize(dir);
	if (dest[2] > NPCS.NPC->r.currentOrigin[2])
	{
		//going up, check for steps
		drop = STEPSIZE;
	}
	else
	{
		//going down or level, check for moderate drops
		drop = 64;
	}
	for (float i = NPCS.NPC->r.maxs[0] * 2; i < dist; i += NPCS.NPC->r.maxs[0] * 2)
	{
		vec3_t start = { 0 };
		VectorMA(NPCS.NPC->r.currentOrigin, i, dir, start);
		VectorCopy(start, end);
		end[2] -= drop;
		trap->Trace(&trace, start, mins, NPCS.NPC->r.maxs, end, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0); //NPCS.NPC->r.mins?
		if (trace.fraction < 1.0f || trace.allsolid || trace.startsolid)
		{
			//good to go
			continue;
		}
		//no floor here! (or a long drop?)
		return qfalse;
	}
	//we made it!
	return qtrue;
}

qboolean NPC_MoveDirClear(const int forwardmove, const int rightmove, const qboolean reset)
{
	vec3_t forward = { 0 }, right = { 0 }, test_pos = { 0 }, angles = { 0 }, mins = { 0 };
	trace_t trace = { 0 };
	float bottom_max = -STEPSIZE * 4 - 1;

	if (!forwardmove && !rightmove)
	{
		//not even moving
		return qtrue;
	}

	if (NPCS.ucmd.upmove > 0 || NPCS.NPC->client->ps.fd.forceJumpCharge)
	{
		//Going to jump
		return qtrue;
	}

	if (NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//in the air
		return qtrue;
	}

	VectorCopy(NPCS.NPC->r.mins, mins);
	mins[2] += STEPSIZE;
	angles[PITCH] = angles[ROLL] = 0;
	angles[YAW] = NPCS.NPC->client->ps.viewangles[YAW]; //Add NPCS.ucmd.angles[YAW]?
	AngleVectors(angles, forward, right, NULL);
	const float fwd_dist = (float)(forwardmove) / 2.0f;
	const float rt_dist = (float)(rightmove) / 2.0f;
	VectorMA(NPCS.NPC->r.currentOrigin, fwd_dist, forward, test_pos);
	VectorMA(test_pos, rt_dist, right, test_pos);
	trap->Trace(&trace, NPCS.NPC->r.currentOrigin, mins, NPCS.NPC->r.maxs, test_pos, NPCS.NPC->s.number, NPCS.NPC->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
	if (trace.allsolid || trace.startsolid)
	{
		if (reset)
		{
			trace.fraction = 1.0f;
		}
		VectorCopy(test_pos, trace.endpos);
	}
	if (trace.fraction < 0.6)
	{
		//Going to bump into something very close, don't move, just turn
		if (NPCS.NPC->enemy && trace.entityNum == NPCS.NPC->enemy->s.number || NPCS.NPCInfo->goalEntity && trace.entityNum ==
			NPCS.NPCInfo->goalEntity->s.number)
		{
			//okay to bump into enemy or goal
			return qtrue;
		}
		if (reset)
		{
			//actually want to screw with the NPCS.ucmd
			NPCS.ucmd.forwardmove = 0;
			NPCS.ucmd.rightmove = 0;
			VectorClear(NPCS.NPC->client->ps.moveDir);
		}
		return qfalse;
	}

	if (NPCS.NPCInfo->goalEntity)
	{
		qboolean enemy_in_air = qfalse;

		if (NPCS.NPC->NPC->goalEntity->client)
		{
			if (NPCS.NPC->NPC->goalEntity->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				enemy_in_air = qtrue;
			}
		}

		if (NPCS.NPCInfo->goalEntity->r.currentOrigin[2] < NPCS.NPC->r.currentOrigin[2])
		{
			//goal is below me, okay to step off at least that far plus stepheight
			if (!enemy_in_air)
			{
				bottom_max += NPCS.NPCInfo->goalEntity->r.currentOrigin[2] - NPCS.NPC->r.currentOrigin[2];
			}
		}
	}
	VectorCopy(trace.endpos, test_pos);
	test_pos[2] += bottom_max;

	trap->Trace(&trace, trace.endpos, mins, NPCS.NPC->r.maxs, test_pos, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);

	if (trace.allsolid || trace.startsolid)
	{
		//Not going off a cliff
		//Com_Printf( "%d walk off cliff okay (droptrace in solid)\n", level.time );
		return qtrue;
	}

	if (trace.fraction < 1.0)
	{
		//Not going off a cliff
		return qtrue;
	}

	//going to fall at least bottom_max, don't move, just turn... is this bad, though?  What if we want them to drop off?
	if (reset)
	{
		//actually want to screw with the NPCS.ucmd
		NPCS.ucmd.forwardmove *= -1.0; //= 0;
		NPCS.ucmd.rightmove *= -1.0; //= 0;
		VectorScale(NPCS.NPC->client->ps.moveDir, -1, NPCS.NPC->client->ps.moveDir);
	}
	return qfalse;
}

/*
-------------------------
Jedi_HoldPosition
-------------------------
*/

static void Jedi_HoldPosition(void)
{
	NPCS.NPCInfo->goalEntity = NULL;
}

/*
-------------------------
Jedi_Move
-------------------------
*/

static qboolean Jedi_Move(gentity_t* goal, const qboolean retreat)
{
	navInfo_t info SHR_NAVINFO_INIT;

	// bug fix 2026-11-10: the goal was set AFTER NPC_MoveToGoal (base JKA sets it first). One failed step (or bumping
	// the enemy) runs Jedi_HoldPosition, which clears the goal, and from then on every advance steered to no goal,
	// failed and cleared it again: two NPCs further apart than the close-range walk-in just stood there taunting.
	NPCS.NPCInfo->combatMove = qtrue;
	NPCS.NPCInfo->goalEntity = goal;

	const qboolean moved = NPC_MoveToGoal(qtrue);

	if (retreat)
	{
		NPCS.ucmd.forwardmove *= -1;
		NPCS.ucmd.rightmove *= -1;
		VectorScale(NPCS.NPC->client->ps.moveDir, -1, NPCS.NPC->client->ps.moveDir);
	}

	//Get the move info
	NAV_GetLastMove(&info);

	//If we hit our target, then stop and fire!
	if (info.flags & NIF_COLLISION && info.blocker == NPCS.NPC->enemy)
	{
		Jedi_HoldPosition();
	}

	//If our move failed, then reset
	if (moved == qfalse)
	{
		Jedi_HoldPosition();
	}
	return moved;
}

static qboolean Jedi_Hunt(void)
{
	if (NPCS.NPCInfo->stats.aggression > 1)
	{
		//approach enemy
		NPCS.NPCInfo->combatMove = qtrue;
		if (!(NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES))
		{
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
		if (NPCS.NPCInfo->goalEntity == NULL)
		{
			//hunt
			NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
		}
		else
		{
			//hunt
			NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
			NPCS.NPCInfo->goalRadius = 40.0f;
		}

		if (NPC_MoveToGoal(qfalse))
		{
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
	}
	return qfalse;
}

// ---------------------------------------------------------
// RETREAT MODE STARTS HERE
// ---------------------------------------------------------
static void Jedi_StartBackOff(void)
{
	TIMER_Set(NPCS.NPC, "roamTime", -level.time);
	TIMER_Set(NPCS.NPC, "strafeLeft", -level.time);
	TIMER_Set(NPCS.NPC, "strafeRight", -level.time);
	TIMER_Set(NPCS.NPC, "walking", -level.time);
	TIMER_Set(NPCS.NPC, "moveforward", -level.time);
	TIMER_Set(NPCS.NPC, "movenone", -level.time);
	TIMER_Set(NPCS.NPC, "moveright", -level.time);
	TIMER_Set(NPCS.NPC, "moveleft", -level.time);
	TIMER_Set(NPCS.NPC, "movecenter", -level.time);
	TIMER_Set(NPCS.NPC, "moveback", 1000);
	NPCS.ucmd.forwardmove = -127;
	NPCS.ucmd.rightmove = 0;
	NPCS.ucmd.upmove = 0;
	if (d_JediAI.integer || d_combatinfo.integer || g_DebugSaberCombat.integer)
	{
		Com_Printf("%s backing off from spin attack!\n", NPCS.NPC->NPC_type);
	}
	TIMER_Set(NPCS.NPC, "specialEvasion", 1000);
	TIMER_Set(NPCS.NPC, "noRetreat", -level.time);

	if (PM_PainAnim(NPCS.NPC->client->ps.legsAnim))
	{
		NPCS.NPC->client->ps.legsTimer = 0;
	}
	VectorClear(NPCS.NPC->client->ps.moveDir);
}

// Dash budget (2026-11-10). Bug fix: the dash-out cooldown (DashOutTime) only started at the 2nd dash, so until then the
// timer was always done and the count went back to 0 before every dash: an NPC dashed out as often as its force power
// let it, often on two frames in a row. Now 2 dashes, then the 5 - 10 s cooldown. With g_saberAITactics on, a dash-in
// uses the same budget and two dashes are at least 1.5 - 2.5 s apart, so an NPC can't dash in and straight back out.
static qboolean Jedi_DashTactics(void)
{
	return g_saberAITactics.integer ? qtrue : qfalse;
}

static qboolean Jedi_DashOutAllowed(gentity_t* self)
{
	if (self->Dash_NPC_Count >= 2 && TIMER_Done(self, "DashOutTime"))
	{
		self->Dash_NPC_Count = 0; // the cooldown is over: 2 more dashes
	}
	if (self->Dash_NPC_Count >= 2)
	{
		return qfalse;
	}
	return !Jedi_DashTactics() || TIMER_Done(self, "dashGap") ? qtrue : qfalse;
}

static void Jedi_DashOutUsed(gentity_t* self)
{
	self->Dash_NPC_Count++;
	if (self->Dash_NPC_Count >= 2)
	{
		TIMER_Set(self, "DashOutTime", Q_irand(5000, 10000)); // the 2nd dash: the cooldown starts
	}
	if (Jedi_DashTactics())
	{
		TIMER_Set(self, "dashGap", Q_irand(1500, 2500));
	}
}

static qboolean Jedi_DashInAllowed(gentity_t* self)
{
	return !Jedi_DashTactics() || Jedi_DashOutAllowed(self) ? qtrue : qfalse;
}

static void Jedi_DashInUsed(gentity_t* self)
{
	if (Jedi_DashTactics())
	{
		Jedi_DashOutUsed(self);
	}
}

static void JediDirectionalDashDodge(gentity_t* NPC, gentity_t* enemy)
{
	// -------------------------------------------------
	// DETERMINE DODGE DIRECTION BASED ON ATTACK ANGLE
	// -------------------------------------------------
	vec3_t toEnemy = { 0 };
	VectorSubtract(enemy->r.currentOrigin, NPC->r.currentOrigin, toEnemy);
	VectorNormalize(toEnemy);

	vec3_t fwd = { 0 }, right = { 0 };
	AngleVectors(NPC->client->ps.viewangles, fwd, right, NULL);

	float rightdot = DotProduct(toEnemy, right);

	if (rightdot > 0.3f)      // left dodge
		NPCS.ucmd.rightmove = -64;
	else if (rightdot < -0.3f) // right dodge
		NPCS.ucmd.rightmove = 64;
	else                // backward dodge
		NPCS.ucmd.forwardmove = -64;   // enemy in front ? backward dodge ONLY

	// -------------------------------------------------
	// VELOCITY BURST
	// -------------------------------------------------

	if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		NPC->client->ps.velocity[0] = NPC->client->ps.velocity[0] * 2.0f;
		NPC->client->ps.velocity[1] = NPC->client->ps.velocity[1] * 2.0f;

		// Kill any forward velocity (never dash into enemy)
		float forwardVel = DotProduct(NPC->client->ps.velocity, fwd);
		if (forwardVel > 0.0f)
		{
			vec3_t forwardPush = { 0 };
			VectorScale(fwd, forwardVel, forwardPush);
			VectorSubtract(NPC->client->ps.velocity, forwardPush, NPC->client->ps.velocity);
		}
		// -------------------------------------------------
		// DASH ANIMATION + SOUND
		// -------------------------------------------------

		NPC->client->pers.cmd.rightmove = NPCS.ucmd.rightmove;
		NPC->client->pers.cmd.forwardmove = NPCS.ucmd.forwardmove;

		// play dash anim (reads pers.cmd)
		ForceDashAnimDash(NPC);
		G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/dash.mp3");

		// ensure saber state is restored to "ready"
		// set both current and next to avoid races with other logic
		NPC->client->ps.saberMove = LS_READY;
	}
}

// ---------------------------------------------------------
// RETREAT MODE ENDS HERE
// ---------------------------------------------------------

static void JediDirectionalDashAttack(gentity_t* NPC, gentity_t* enemy)
{
	// Safety
	if (NPC == NULL || enemy == NULL || NPC->client == NULL)
	{
		return;
	}
	if (PM_InKnockDown(&NPC->client->ps))
	{
		return;
	}
	if (PM_InRoll(&NPC->client->ps))
	{
		return;
	}
	if (PM_InGetUp(&NPC->client->ps))
	{
		return;
	}

	// -------------------------------------------------
	// DETERMINE ATTACK DIRECTION (TOWARD ENEMY)
	// -------------------------------------------------
	vec3_t toEnemy = { 0 };
	VectorSubtract(enemy->r.currentOrigin, NPC->r.currentOrigin, toEnemy);
	VectorNormalize(toEnemy);

	vec3_t fwd = { 0 }, right = { 0 };
	AngleVectors(NPC->client->ps.viewangles, fwd, right, NULL);

	// Forward dash only (attack intent)
	NPCS.ucmd.forwardmove = 127;   // max forward input
	NPCS.ucmd.rightmove = 0;

	// -------------------------------------------------
	// VELOCITY BURST TOWARD ENEMY
	// -------------------------------------------------
	if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		// Strong forward push
		vec3_t dashVel = { 0 };
		VectorScale(toEnemy, 600.0f, dashVel);   // adjust strength as needed

		NPC->client->ps.velocity[0] = dashVel[0];
		NPC->client->ps.velocity[1] = dashVel[1];
		// keep Z velocity unchanged

		// -------------------------------------------------
		// DASH ANIMATION + SOUND
		// -------------------------------------------------
		NPC->client->pers.cmd.forwardmove = NPCS.ucmd.forwardmove;
		NPC->client->pers.cmd.rightmove = NPCS.ucmd.rightmove;

		ForceDashAnimDash(NPC);
		G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/dash.mp3");

		// Saber ready for attack
		NPC->client->ps.saberMove = LS_READY;
	}
}

static qboolean Jedi_Track(void)
{
	//if we're at all interested in fighting, go after him
	if (NPCS.NPCInfo->stats.aggression > 1)
	{//approach enemy
		NPCS.NPCInfo->combatMove = qtrue;
		NPC_SetMoveGoal(NPCS.NPC, NPCS.NPCInfo->enemyLastSeenLocation, 16, qtrue, -1, NULL);
		if (NPC_MoveToGoal(qfalse))
		{
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean Jedi_Retreat(void)
{
	if (!TIMER_Done(NPCS.NPC, "noRetreat"))
	{
		//don't actually move
		return qfalse;
	}
	return Jedi_Move(NPCS.NPC->enemy, qtrue);
}

static qboolean Jedi_Advance(void)
{
	if (NPCS.NPCInfo->aiFlags & NPCAI_HEAL_ROSH)
	{
		return qfalse;
	}
	if (!NPCS.NPC->client->ps.saberInFlight)
	{
		WP_ActivateSaber(NPCS.NPC);
	}
	return Jedi_Move(NPCS.NPC->enemy, qfalse);
}

static void Jedi_AdjustSaberAnimLevel(const gentity_t* self, int new_level)
{
	if (!self || !self->client)
	{
		return;
	}
	if (G_SaberBlasterAIKeep(self))
	{//a Kyle NPC stays in SS_BLASTER (g_saberAIBlaster, item 371): pistol out of saber reach, saber close up
		return;
	}
	//override stance with special saber style if we're using special sabers
	if (self->client->saber[0].model[0] && self->client->saber[1].model[0]
		&& !G_ValidSaberStyle(self, SS_DUAL))
	{
		self->client->ps.fd.saberAnimLevel = SS_DUAL;
		return;
	}
	if (self->client->saber[0].numBlades > 1
		&& WP_SaberCanTurnOffSomeBlades(&self->client->saber[0])
		&& !G_ValidSaberStyle(self, SS_STAFF))
	{
		self->client->ps.fd.saberAnimLevel = SS_STAFF;
		return;
	}

	// 2026-11-10 (audit): "if (self->client->playerTeam == NPCTEAM_ENEMY)" had the same code in both branches; kept one
	if (!Q_stricmp("cultist_saber_all", self->NPC_type)
		|| !Q_stricmp("cultist_saber_all_throw", self->NPC_type)
		|| !Q_stricmp("md_maul_tcw", self->NPC_type)
		|| !Q_stricmp("md_maul_cyber_tcw", self->NPC_type))
	{
		//use any, regardless of rank, etc.
	}
	else if (!Q_stricmp("cultist_saber", self->NPC_type)
		|| !Q_stricmp("cultist_saber_throw", self->NPC_type))
	{
		//fast only
		self->client->ps.fd.saberAnimLevel = SS_FAST;
	}
	else if (!Q_stricmp("cultist_saber_med", self->NPC_type)
		|| !Q_stricmp("cultist_saber_med_throw", self->NPC_type))
	{
		//med only
		self->client->ps.fd.saberAnimLevel = SS_MEDIUM;
	}
	else if (!Q_stricmp("cultist_saber_strong", self->NPC_type)
		|| !Q_stricmp("cultist_saber_strong_throw", self->NPC_type))
	{
		//strong only
		self->client->ps.fd.saberAnimLevel = SS_STRONG;
	}
	else if (!Q_stricmp("md_grievous", self->NPC_type)
		|| !Q_stricmp("md_grievous4", self->NPC_type)
		|| !Q_stricmp("md_grievous_robed", self->NPC_type)
		|| !Q_stricmp("md_clone_assassin", self->NPC_type)
		|| !Q_stricmp("md_jango", self->NPC_type)
		|| !Q_stricmp("md_jango_geo", self->NPC_type)
		|| !Q_stricmp("md_ani_ep2_dual", self->NPC_type)
		|| !Q_stricmp("md_serra", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_rebels", self->NPC_type)
		|| !Q_stricmp("md_ahsoka", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7", self->NPC_type)
		|| !Q_stricmp("md_ventress", self->NPC_type)
		|| !Q_stricmp("md_ven_ns", self->NPC_type)
		|| !Q_stricmp("md_ven_bh", self->NPC_type)
		|| !Q_stricmp("md_ven_dg", self->NPC_type)
		|| !Q_stricmp("md_asharad", self->NPC_type)
		|| !Q_stricmp("md_asharad_tus", self->NPC_type)
		|| !Q_stricmp("boba_fett", self->NPC_type)
		|| !Q_stricmp("boba_fett_esb", self->NPC_type)
		|| !Q_stricmp("md_pguard4", self->NPC_type)
		|| !Q_stricmp("md_grie_egg", self->NPC_type)
		|| !Q_stricmp("md_grie3_egg", self->NPC_type)
		|| !Q_stricmp("md_grie4_egg", self->NPC_type)
		|| !Q_stricmp("md_fet_ga", self->NPC_type)
		|| !Q_stricmp("md_fet2_ga", self->NPC_type)
		|| !Q_stricmp("md_fet3_ga", self->NPC_type)
		|| !Q_stricmp("md_ven2_ga", self->NPC_type)
		|| !Q_stricmp("md_ket_jt", self->NPC_type)
		|| !Q_stricmp("md_fet_ka", self->NPC_type)
		|| !Q_stricmp("md_fet2_ka", self->NPC_type)
		|| !Q_stricmp("md_clo2_rt", self->NPC_type)
		|| !Q_stricmp("md_clo5_rt", self->NPC_type)
		|| !Q_stricmp("reborn_dual", self->NPC_type)
		|| !Q_stricmp("reborn_dual2", self->NPC_type)
		|| !Q_stricmp("alora_dual", self->NPC_type)
		|| !Q_stricmp("JediTrainer", self->NPC_type)
		|| !Q_stricmp("jedi_zf2", self->NPC_type)
		|| !Q_stricmp("RebornMasterDual", self->NPC_type)
		|| !Q_stricmp("Tavion_scepter", self->NPC_type)
		|| !Q_stricmp("md_jed6_jt", self->NPC_type)
		|| !Q_stricmp("md_jed11_jt", self->NPC_type)
		|| !Q_stricmp("md_jed13_jt", self->NPC_type)
		|| !Q_stricmp("md_jediknight2_jt", self->NPC_type)
		|| !Q_stricmp("md_jediveteran2_jt", self->NPC_type)
		|| !Q_stricmp("md_jediveteran3_jt", self->NPC_type)
		|| !Q_stricmp("md_serra_jt", self->NPC_type))
	{
		//dual only
		self->client->ps.fd.saberAnimLevel = SS_DUAL;
	}
	else if (!Q_stricmp("md_magnaguard", self->NPC_type)
		|| !Q_stricmp("md_inquisitor", self->NPC_type)
		|| !Q_stricmp("md_5thbrother", self->NPC_type)
		|| !Q_stricmp("md_7thsister", self->NPC_type)
		|| !Q_stricmp("md_8thbrother", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels2", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels3", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels4", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels5", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels6", self->NPC_type)
		|| !Q_stricmp("md_jbrute", self->NPC_type)
		|| !Q_stricmp("md_templeguard", self->NPC_type)
		|| !Q_stricmp("md_sidious_tcw", self->NPC_type)
		|| !Q_stricmp("md_maul_tcw_staff", self->NPC_type)
		|| !Q_stricmp("md_savage", self->NPC_type)
		|| !Q_stricmp("md_galen", self->NPC_type)
		|| !Q_stricmp("md_galen_jt", self->NPC_type)
		|| !Q_stricmp("md_galencjr", self->NPC_type)
		|| !Q_stricmp("md_starkiller", self->NPC_type)
		|| !Q_stricmp("md_sithstalker", self->NPC_type)
		|| !Q_stricmp("md_stk_lord", self->NPC_type)
		|| !Q_stricmp("md_stk_tat", self->NPC_type)
		|| !Q_stricmp("darthdesolous", self->NPC_type)
		|| !Q_stricmp("purge_trooper", self->NPC_type)
		|| !Q_stricmp("cal_kestis_staff", self->NPC_type)
		|| !Q_stricmp("md_2ndsister", self->NPC_type)
		|| !Q_stricmp("md_shadowguard", self->NPC_type)
		|| !Q_stricmp("md_ven_dual", self->NPC_type)
		|| !Q_stricmp("md_pguard5", self->NPC_type)
		|| !Q_stricmp("md_mau_dof", self->NPC_type)
		|| !Q_stricmp("md_mau2_dof", self->NPC_type)
		|| !Q_stricmp("md_mau3_dof", self->NPC_type)
		|| !Q_stricmp("md_mag_egg", self->NPC_type)
		|| !Q_stricmp("md_mag_ga", self->NPC_type)
		|| !Q_stricmp("md_ven_ga", self->NPC_type)
		|| !Q_stricmp("md_mau_luke", self->NPC_type)
		|| !Q_stricmp("darthphobos", self->NPC_type)
		|| !Q_stricmp("md_tus5_tc", self->NPC_type)
		|| !Q_stricmp("md_sta_tfu", self->NPC_type)
		|| !Q_stricmp("md_gua1_tfu", self->NPC_type)
		|| !Q_stricmp("md_sta_cs", self->NPC_type)
		|| !Q_stricmp("md_gua_am", self->NPC_type)
		|| !Q_stricmp("md_gua2_am", self->NPC_type)
		|| !Q_stricmp("md_mag_am", self->NPC_type)
		|| !Q_stricmp("md_mag2_am", self->NPC_type)
		|| !Q_stricmp("JediF", self->NPC_type)
		|| !Q_stricmp("JediMaster", self->NPC_type)
		|| !Q_stricmp("jedi_kdm1", self->NPC_type)
		|| !Q_stricmp("jedi_tf1", self->NPC_type)
		|| !Q_stricmp("reborn_staff", self->NPC_type)
		|| !Q_stricmp("reborn_staff2", self->NPC_type)
		|| !Q_stricmp("RebornMasterStaff", self->NPC_type)
		|| !Q_stricmp("md_jed7_jt", self->NPC_type)
		|| !Q_stricmp("md_jed12_jt", self->NPC_type)
		|| !Q_stricmp("md_jed14_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster3_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster5_jt", self->NPC_type)
		|| !Q_stricmp("md_guard_jt", self->NPC_type)
		|| !Q_stricmp("md_guardboss_jt", self->NPC_type)
		|| !Q_stricmp("md_jedibrute_jt", self->NPC_type)
		|| !Q_stricmp("md_maul", self->NPC_type)
		|| !Q_stricmp("md_maul_robed", self->NPC_type)
		|| !Q_stricmp("md_maul_hooded", self->NPC_type)
		|| !Q_stricmp("md_maul_wots", self->NPC_type))
	{
		//staff only
		self->client->ps.fd.saberAnimLevel = SS_STAFF;
	}
	else
	{
		//use any, regardless of rank, etc.
	}
	if (!G_ValidSaberStyle(self, new_level))
	{
		for (int count = SS_FAST; count < SS_STAFF; count++)
		{
			new_level++;
			if (new_level > SS_STAFF)
			{
				new_level = SS_FAST;
			}

			if (G_ValidSaberStyle(self, new_level))
			{
				break;
			}
		}
	}

	//set stance
	self->client->ps.fd.saberAnimLevel = new_level;

	if (d_JediAI.integer || g_DebugSaberCombat.integer)
	{
		switch (self->client->ps.fd.saberAnimLevel)
		{
		case SS_FAST:
			Com_Printf(S_COLOR_GREEN"%s Saber Attack Set: fast\n", self->NPC_type);
			break;
		case SS_MEDIUM:
			Com_Printf(S_COLOR_YELLOW"%s Saber Attack Set: medium\n", self->NPC_type);
			break;
		case SS_STRONG:
			Com_Printf(S_COLOR_RED"%s Saber Attack Set: strong\n", self->NPC_type);
			break;
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
			Com_Printf(S_COLOR_RED"%s Saber Attack Set: desann\n", self->NPC_type);
			break;
		case SS_TAVION:
			Com_Printf(S_COLOR_RED"%s Saber Attack Set: tavion\n", self->NPC_type);
			break;
		case SS_DUAL:
			Com_Printf(S_COLOR_CYAN"%s Saber Attack Set: dual\n", self->NPC_type);
			break;
		case SS_STAFF:
			Com_Printf(S_COLOR_ORANGE"%s Saber Attack Set: staff\n", self->NPC_type);
			break;
		default:;
		}
	}
}

static void Jedi_CheckDecreasesaber_anim_level(void)
{
	if (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DUAL || NPCS.NPC->client->ps.fd.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (!NPCS.NPC->client->ps.weaponTime && !(NPCS.ucmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER)))
	{
		//not attacking
		if (TIMER_Done(NPCS.NPC, "saberLevelDebounce") && !Q_irand(0, 10))
		{
			if ((NPCS.NPC->client->ps.fd.saberAnimLevel == SS_STRONG
				|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_MEDIUM
				|| (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DESANN || NPCS.NPC->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
				|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_FAST
				|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_TAVION)
				&& NPCS.NPC->client->ps.fd.saberAnimLevel != SS_STAFF
				&& NPCS.NPC->client->ps.fd.saberAnimLevel != SS_DUAL
				&& !npc_is_staff_style(NPCS.NPC)
				&& !npc_is_dual_style(NPCS.NPC))
			{
				//my saber is not in a parrying position
				Jedi_AdjustSaberAnimLevel(NPCS.NPC, Q_irand(SS_FAST, SS_TAVION));
			}
			TIMER_Set(NPCS.NPC, "saberLevelDebounce", Q_irand(3000, 10000));
		}
	}
	else
	{
		TIMER_Set(NPCS.NPC, "saberLevelDebounce", Q_irand(1000, 5000));
	}
}

// Saber AI tactics (g_saberAITactics 1, SJE SP item 287 round 2, MP port 2026-11-09, DH: "kicks and slaps at
// appropriate times", NPCs "kick or slap when far too far away"). With it on, saber NPCs kick or slap a player only
// when it makes sense - he turtles behind his guard (holding block or parrying, not swinging) or his block points are
// low - and only when he is really in reach. NPC vs NPC fights are unchanged.
extern qboolean WP_SaberAIEnemyTurtling(const gentity_t* enemy);
extern qboolean WP_SaberAITauntWanted(const gentity_t* npc);
extern void WP_SaberAITauntClear(const gentity_t* npc);

// real reach (origin to origin, about the same height); the AI's enemy_dist is a straight distance minus the saber
// length, so it can't be used for fists and feet
static qboolean Jedi_MeleeTargetInReach(const gentity_t* self, const gentity_t* enemy, const float reach)
{
	if (!self || !enemy)
	{
		return qfalse;
	}
	if (fabs(enemy->r.currentOrigin[2] - self->r.currentOrigin[2]) > 48.0f)
	{
		return qfalse;
	}
	return DistanceSquared(self->r.currentOrigin, enemy->r.currentOrigin) <= reach * reach ? qtrue : qfalse;
}

extern int WP_SaberAITurtleTime(const gentity_t* enemy); // w_saberblocking.c, saber read pack (2026-11-22)
extern qboolean WP_SaberAISpamming(const gentity_t* enemy);
extern qboolean WP_SaberAIFinisherOn(void);
static qboolean Jedi_MeleeGoodMoment(const gentity_t* enemy)
{
	if (!g_saberAITactics.integer || !enemy || !enemy->client)
	{
		return qtrue; // old behaviour
	}
	if (enemy->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(enemy))
	{
		return qtrue; // NPC vs NPC unchanged
	}
	if (enemy->client->ps.fd.blockPoints < BLOCKPOINTS_THIRTY)
	{
		return qtrue; // worn down: punish him
	}
	return WP_SaberAIEnemyTurtling(enemy);
}

static qboolean Jedi_DecideKick(void)
{
	if (PM_InKnockDown(&NPCS.NPC->client->ps))
	{
		return qfalse;
	}
	if (PM_InRoll(&NPCS.NPC->client->ps))
	{
		return qfalse;
	}
	if (PM_InGetUp(&NPCS.NPC->client->ps))
	{
		return qfalse;
	}
	if (NPCS.NPC->enemy->s.number < MAX_CLIENTS)
	{
		// a player: never (g_saberAITactics 0). With tactics on, only when he turtles or is low on block points, and
		// only when he is really in reach (the callers check G_CanKickEntity as well) (2026-11-09)
		if (!g_saberAITactics.integer
			|| !Jedi_MeleeGoodMoment(NPCS.NPC->enemy)
			|| !Jedi_MeleeTargetInReach(NPCS.NPC, NPCS.NPC->enemy, 72.0f))
		{
			return qfalse;
		}
	}
	if (jedi_forbidden_kicker(NPCS.NPC))
	{
		//never kick
		return qfalse;
	}
	if (Q_irand(0, RANK_CAPTAIN + 5) > NPCS.NPCInfo->rank && WP_SaberAITurtleTime(NPCS.NPC->enemy) < 3000) // turtle break: 3 s+ always
	{
		//low chance, based on rank
		return qfalse;
	}
	if (Q_irand(0, 10) > NPCS.NPCInfo->stats.aggression && WP_SaberAITurtleTime(NPCS.NPC->enemy) < 3000)
	{
		//the madder the better
		return qfalse;
	}
	if (!TIMER_Done(NPCS.NPC, "kickDebounce"))
	{
		//just did one
		return qfalse;
	}
	if (NPCS.NPC->client->ps.weapon == WP_SABER)
	{
		if (NPCS.NPC->client->saber[0].saberFlags & SFL_NO_KICKS)
		{
			return qfalse;
		}
		if (jedi_forbidden_kicker(NPCS.NPC))
		{
			return qfalse;
		}
		if ((NPCS.NPC->client->saber[1].model[0] != 0) && NPCS.NPC->client->saber[1].saberFlags & SFL_NO_KICKS)
		{
			return qfalse;
		}
		if (NPCS.NPC->client->saber[0].saberFlags & SFL_NOT_THROWABLE)
		{
			return qfalse;
		}
		if (PM_SaberInMassiveBounce(NPCS.NPC->client->ps.torsoAnim) ||
			PM_SaberInBounce(NPCS.NPC->client->ps.saberMove) ||
			PM_SaberInBashedAnim(NPCS.NPC->client->ps.torsoAnim) ||
			PM_SaberInAttack(NPCS.NPC->client->ps.saberMove) ||
			PM_SaberInStart(NPCS.NPC->client->ps.saberMove) ||
			PM_SaberInReturn(NPCS.NPC->client->ps.saberMove))
		{
			return qfalse;
		}
	}
	//go for it!
	return qtrue;
}

/*
==========================================================================================
KYLE GRAPPLE CODE
==========================================================================================
*/

void Kyle_GrabEnemy(void)
{
	TIMER_Set(NPCS.NPC, "grabEnemyDebounce", NPCS.NPC->client->ps.torsoTimer + Q_irand(4000, 20000));
}

static void NPC_GrabPlayer(void)
{
	// SP grabs the player with a saber-lock grab (LOCK_KYLE_GRAB1/2), which MP's saber locks don't have
	Kyle_GrabEnemy();
	TIMER_Set(NPCS.NPC, "NPC_GrabPlayerDebounce", NPCS.NPC->client->ps.torsoTimer + Q_irand(20000, 30000));
}

void Kyle_TryGrab(void)
{
	//have the kyle boss NPC attempt a grab.
	NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_KYLE_GRAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	NPCS.NPC->client->ps.torsoTimer += 200;
	NPCS.NPC->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
	NPCS.NPC->client->ps.saberMove = LS_READY;
	VectorClear(NPCS.NPC->client->ps.velocity);
	VectorClear(NPCS.NPC->client->ps.moveDir);
	NPCS.ucmd.rightmove = NPCS.ucmd.forwardmove = NPCS.ucmd.upmove = 0;
	NPCS.NPC->painDebounceTime = level.time + NPCS.NPC->client->ps.torsoTimer;
	NPCS.NPC->client->ps.saberHolstered = 2;
}

static qboolean Kyle_CanDoGrab(void)
{
	if (NPCS.NPC->client->NPC_class == CLASS_KYLE)
	{
		if (NPCS.NPC->client->ps.fd.forcePower > BLOCKPOINTS_FULL
			&& NPCS.NPC->client->ps.fd.blockPoints > BLOCKPOINTS_FULL
			&& NPCS.NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_LIGHT)
		{
			//Boss Kyle
			if (NPCS.NPC->enemy && NPCS.NPC->enemy->client)
			{
				//have a valid enemy
				if (TIMER_Done(NPCS.NPC, "NPC_GrabPlayerDebounce"))
				{
					//okay to grab again
					if (NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
						&& NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
					{
						//me and enemy are on ground
						if (!PM_InOnGroundAnim(NPCS.NPC->enemy->client->ps.legsAnim))
						{
							if ((NPCS.NPC->client->ps.weaponTime <= 200 || NPCS.NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
								&& !NPCS.NPC->client->ps.saberInFlight)
							{
								if (fabs(NPCS.NPC->enemy->r.currentOrigin[2] - NPCS.NPC->r.currentOrigin[2]) <= 8.0f)
								{
									//close to same level of ground
									if (DistanceSquared(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) <= 10000.0f)
									{
										return qtrue;
									}
								}
							}
						}
					}
				}
			}
		}
	}
	else
	{
		if (NPCS.NPC->client->NPC_class == CLASS_KYLE && NPCS.NPC->spawnflags & 1)
		{
			//Boss Kyle
			if (NPCS.NPC->enemy && NPCS.NPC->enemy->client)
			{
				//have a valid enemy
				if (TIMER_Done(NPCS.NPC, "grabEnemyDebounce"))
				{
					//okay to grab again
					if (NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
						&& NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
					{
						//me and enemy are on ground
						if (!PM_InOnGroundAnim(NPCS.NPC->enemy->client->ps.legsAnim))
						{
							if ((NPCS.NPC->client->ps.weaponTime <= 200 || NPCS.NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
								&& !NPCS.NPC->client->ps.saberInFlight)
							{
								if (fabs(NPCS.NPC->enemy->r.currentOrigin[2] - NPCS.NPC->r.currentOrigin[2]) <= 8.0f)
								{
									//close to same level of ground
									if (DistanceSquared(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) <= 10000.0f)
									{
										return qtrue;
									}
								}
							}
						}
					}
				}
			}
		}
	}
	return qfalse;
}

/*
===========================
NPC_HandleSlapMelee

Handles all slap/kick melee logic.
Returns:
	qtrue  = slap logic consumed the frame
	qfalse = continue normal combat logic
===========================
*/
static qboolean NPC_HandleSlapMelee(gentity_t* NPC, gentity_t* enemy, int enemyDist)
{
	playerState_t* ps = &NPC->client->ps;

	if (enemy == NULL)
	{
		return qfalse;
	}

	// 2026-11-09: enemyDist is a straight distance minus the saber length, but it was compared with MELEE_DIST_SQUARED
	// (6400, a squared value), so NPCs started slaps - and landed them - from up to 6400 units away. Use the real
	// distance instead: within 80 units (MELEE_DIST_SQUARED) and about the same height.
	const qboolean in_reach = Jedi_MeleeTargetInReach(NPC, enemy, 80.0f);

	qboolean in_melee_range = (qboolean)
		(in_reach &&
			(ps->weaponTime == 0) &&
			(PM_InKnockDown(ps) == qfalse));

	(void)enemyDist;

	qboolean enemy_in_front = (qboolean)
		InFront(enemy->r.currentOrigin, NPC->r.currentOrigin, ps->viewangles, 0.3f);

	qboolean enemy_behind = (qboolean)
		(!enemy_in_front &&
			!InFront(enemy->r.currentOrigin, NPC->r.currentOrigin, ps->viewangles, 0.25f));

	int anim = ps->torsoAnim;

	qboolean in_slap_anim = (qboolean)
		(anim == BOTH_A7_SLAP_R ||
			anim == BOTH_A7_SLAP_L ||
			anim == BOTH_A7_KICK_B ||
			anim == BOTH_SWEEP_KICK ||
			anim == BOTH_A7_HILT);

	// ------------------------------------------------------------
	// 1. In a slap/kick this function started: handle the hit every frame (it used to sit behind the 1-in-4 roll of
	//    can_slap, so the hit landed late or not at all). Only when he is really in reach and in front, not already
	//    knocked down, and once per swing (the kick trace G_KickTrace can hit with the same anim) (2026-11-09)
	// ------------------------------------------------------------
	if (in_slap_anim == qtrue && TIMER_Done(NPC, "slapHitWindow") == qfalse)
	{
		if (TIMER_Done(NPC, "smackTime") == qtrue &&
			NPCS.NPCInfo->blockedDebounceTime == 0)
		{
			if (in_reach == qtrue && enemy_in_front == qtrue
				&& enemy->client
				&& !PM_InKnockDown(&enemy->client->ps)
				&& TIMER_Done(enemy, "kickedDebounce"))
			{
				vec3_t smack_dir = { 0 };
				VectorSubtract(enemy->r.currentOrigin, NPC->r.currentOrigin, smack_dir);
				smack_dir[2] += 20;
				VectorNormalize(smack_dir);

				// Punch sound
				G_Sound(enemy, CHAN_AUTO, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));

				// Pain sound
				G_Sound(enemy, CHAN_AUTO, G_SoundIndex(va("sound/chars/%s/misc/pain0%d",
					enemy->NPC_type, Q_irand(1, 3))));

				G_Damage(enemy, NPC, NPC, smack_dir, NPC->r.currentOrigin,
					(g_npcspskill.integer + 1) * Q_irand(2, 5),
					DAMAGE_NO_KNOCKBACK, MOD_MELEE);

				WP_AbsorbKick(enemy, NPC, smack_dir);
				TIMER_Set(enemy, "kickedDebounce", 500);

				NPCS.NPCInfo->blockedDebounceTime = 1;
			}
		}

		return qtrue;
	}

	// ------------------------------------------------------------
	// 2. can_slap
	// ------------------------------------------------------------
	qboolean can_slap = (qboolean)
		(g_npcspskill.integer > 1 &&
			!jedi_in_camera &&
			npc_can_do_slap() &&
			in_melee_range &&
			!(NPCS.ucmd.buttons & (BUTTON_ATTACK |
				BUTTON_ALT_ATTACK |
				BUTTON_FORCEPOWER |
				BUTTON_USE |
				BUTTON_BLOCK |
				BUTTON_FORCE_LIGHTNING |
				BUTTON_FORCEGRIP)) &&
			(PM_InKnockDown(ps) == qfalse) &&
			(Q_irand(0, 3) == 0));

	if (can_slap == qfalse)
	{
		return qfalse;
	}

	if (in_slap_anim == qtrue)
	{
		// a slap/kick anim started elsewhere: let it play
		return qtrue;
	}

	// ------------------------------------------------------------
	// 3. Not in slap anim - decide which melee attack to start
	// ------------------------------------------------------------
	if (in_melee_range == qfalse)
	{
		return qfalse;
	}

	// FRONT SLAP (g_saberAITactics: only when he turtles or is worn down)
	if (enemy_in_front == qtrue)
	{
		if (TIMER_Done(NPC, "attackDelay") == qtrue && Jedi_MeleeGoodMoment(enemy))
		{
			int swing_anim =
				(NPC->health > BLOCKPOINTS_HALF)
				? Q_irand(BOTH_A7_SLAP_L, BOTH_A7_SLAP_R)
				: BOTH_A7_HILT;

			G_Sound(enemy, CHAN_AUTO, G_SoundIndex(va("sound/weapons/melee/swing%d", Q_irand(1, 4))));
			G_AddVoiceEvent(NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 12000);

			NPC_SetAnim(NPC, SETANIM_BOTH, swing_anim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (ps->fd.blockPoints > BLOCKPOINTS_THIRTY)
			{
				TIMER_Set(NPC, "attackDelay",
					ps->torsoTimer + Q_irand(20000, 30000));
			}
			else
			{
				TIMER_Set(NPC, "attackDelay",
					ps->torsoTimer + Q_irand(5000, 10000));
			}

			TIMER_Set(NPC, "smackTime", 300);
			TIMER_Set(NPC, "slapHitWindow", ps->torsoTimer);
			NPCS.NPCInfo->blockedDebounceTime = 0;

			return qtrue;
		}
	}
	// BACK KICK
	else if (enemy_behind == qtrue)
	{
		if (TIMER_Done(NPC, "attackDelay") == qtrue)
		{
			int swing_anim = Q_irand(BOTH_A7_KICK_B, BOTH_SWEEP_KICK);

			G_Sound(enemy, CHAN_AUTO, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
			G_AddVoiceEvent(NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 12000);

			NPC_SetAnim(NPC, SETANIM_BOTH, swing_anim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (NPC->health > BLOCKPOINTS_HALF)
			{
				TIMER_Set(NPC, "attackDelay",
					ps->torsoTimer + Q_irand(15000, 20000));
			}
			else
			{
				TIMER_Set(NPC, "attackDelay",
					ps->torsoTimer + Q_irand(5000, 10000));
			}

			TIMER_Set(NPC, "smackTime", 300);
			TIMER_Set(NPC, "slapHitWindow", ps->torsoTimer);
			NPCS.NPCInfo->blockedDebounceTime = 0;

			return qtrue;
		}
	}

	return qfalse;     // no slap action taken
}

// Recover (g_saberAIRecover 1, SJE SP item 287, MP port 2026-11-09, DH: NPCs do what a player would do: back off to get
// health back, meditate for block points when it is safe). A saber NPC low on block points (< 30) or on health (<= 1/3,
// with Force Heal ready) backs off for up to 3-4 s, guard up, until it is 320+ units from its enemy; the meditation /
// heal of Jedi_CombatDistance (sections 4 and 5) then happens there. An enemy that runs it down is fought, meditation
// stops when the enemy comes within 192 units, and it can only start once every 30 s (easy) down to 15 s (hardest).
static qboolean Jedi_RecoverBackOff(const int enemy_dist)
{
	playerState_t* ps = &NPCS.NPC->client->ps;
	gentity_t* enemy = NPCS.NPC->enemy;
	const int skill = G_DynSkill(g_npcspskill.integer < 0 ? 0 : g_npcspskill.integer > 3 ? 3 : g_npcspskill.integer);

	if (!g_saberAIRecover.integer || jedi_in_camera || !enemy || !enemy->client || enemy->health <= 0
		|| ps->weapon != WP_SABER || G_ControlledByPlayer(NPCS.NPC))
	{
		return qfalse;
	}

	// meditating and the enemy is coming: get up
	if ((ps->legsAnim == BOTH_MEDITATE_SABER || ps->torsoAnim == BOTH_MEDITATE_SABER) && enemy_dist < 192)
	{
		ps->legsTimer = 0;
		ps->torsoTimer = 0;
		ps->powerups[PW_MEDITATE] = 0;
		TIMER_Set(NPCS.NPC, "recoverBackOff", -level.time);
		return qfalse;
	}

	if (PM_InKnockDown(ps) || ps->saberLockTime > level.time || ps->saberInFlight || Jedi_SaberBusy(NPCS.NPC))
	{
		return qfalse;
	}

	if (TIMER_Done(NPCS.NPC, "recoverBackOff"))
	{
		// not backing off: should it start?
		const qboolean low_bp = ps->fd.blockPoints < BLOCKPOINTS_THIRTY ? qtrue : qfalse;
		const qboolean low_health = NPCS.NPC->health <= ps->stats[STAT_MAX_HEALTH] / 3 && ps->fd.forcePowerLevel[FP_HEAL] > 0
			&& ps->fd.forcePower >= 25 && TIMER_Done(NPCS.NPC, "heal") ? qtrue : qfalse;

		if (!low_bp && !low_health)
		{
			return qfalse;
		}
		if (enemy_dist >= 320 || !TIMER_Done(NPCS.NPC, "recoverCooldown"))
		{
			return qfalse;
		}
		TIMER_Set(NPCS.NPC, "recoverBackOff", Q_irand(3000, 4000));
		TIMER_Set(NPCS.NPC, "recoverCooldown", 30000 - 5000 * skill);
		if (d_JediAI.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf("%s backs off to recover (%s)\n", NPCS.NPC->NPC_type, low_bp ? "block points" : "health");
		}
	}

	// backing off
	if (enemy_dist >= 320)
	{
		TIMER_Set(NPCS.NPC, "recoverBackOff", -level.time); // far enough: sections 4 / 5 meditate or heal
		return qfalse;
	}
	if (enemy_dist < 96 && InFront(enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, ps->viewangles, 0.3f))
	{
		TIMER_Set(NPCS.NPC, "recoverBackOff", -level.time); // run down: stand and fight
		return qfalse;
	}
	if (ps->saberHolstered)
	{
		WP_ActivateSaber(NPCS.NPC);
	}
	ps->speed = NPCS.NPCInfo->stats.runSpeed;
	NPCS.ucmd.buttons &= ~BUTTON_WALKING;
	TIMER_Set(NPCS.NPC, "noRetreat", -level.time);
	Jedi_Retreat();
	return qtrue;
}

// Taunt (g_saberAITactics 1, 2026-11-09): now and then, like a player would - right after it perfect-parried a player
// or broke his guard, or when the player backs off while it is still healthy. Only at a safe distance (128-400), never
// while either of them swings, and at most once every 20 s.
static qboolean Jedi_TacticalTaunt(const int enemy_dist)
{
	playerState_t* ps = &NPCS.NPC->client->ps;
	const gentity_t* enemy = NPCS.NPC->enemy;
	qboolean want = qfalse;

	if (!g_saberAITactics.integer
		|| jedi_in_camera
		|| !enemy || !enemy->client || enemy->health <= 0
		|| ps->weapon != WP_SABER || ps->saberHolstered || ps->saberInFlight
		|| enemy_dist < 128 || enemy_dist > 400
		|| ps->weaponTime > 0
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps)
		|| PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove)
		|| PM_SaberInAttack(enemy->client->ps.saberMove) || PM_SaberInStart(enemy->client->ps.saberMove)
		|| ps->torsoAnim == BOTH_ENGAGETAUNT || ps->torsoAnim == BOTH_DUAL_TAUNT || ps->torsoAnim == BOTH_STAFF_TAUNT
		|| !TIMER_Done(NPCS.NPC, "tacticalTaunt")
		|| !TIMER_Done(NPCS.NPC, "recoverBackOff"))
	{
		return qfalse;
	}

	want = WP_SaberAITauntWanted(NPCS.NPC);

	if (!want && NPCS.NPC->health > ps->stats[STAT_MAX_HEALTH] / 2 && !Q_irand(0, 40))
	{
		// he is backing off from me
		vec3_t away = { 0 };
		VectorSubtract(enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, away);
		away[2] = 0;
		VectorNormalize(away);
		if (DotProduct(enemy->client->ps.velocity, away) > 100.0f)
		{
			want = qtrue;
		}
	}

	if (!want)
	{
		return qfalse;
	}

	switch (ps->fd.saberAnimLevel)
	{
	case SS_DUAL:
		NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	case SS_STAFF:
		NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	default:
		NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	}
	G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 3000);
	WP_SaberAITauntClear(NPCS.NPC);
	TIMER_Set(NPCS.NPC, "tacticalTaunt", Q_irand(20000, 30000));
	if (d_JediAI.integer || g_DebugSaberCombat.integer)
	{
		Com_Printf(S_COLOR_YELLOW"Debug: %s taunts\n", NPCS.NPC->NPC_type);
	}
	return qfalse; // the taunt is torso only: keep moving / keeping distance as usual
}

static void Jedi_CombatDistance(const int enemy_dist)
{
	playerState_t* ps = &NPCS.NPC->client->ps;
	gentity_t* enemy = NPCS.NPC->enemy;

	// ------------------------------------------------------------
	// 1. Destroyer logic
	// ------------------------------------------------------------
	if (Jedi_CultistDestroyer(NPCS.NPC))
	{
		Jedi_Advance();
		ps->speed = NPCS.NPCInfo->stats.runSpeed;
		NPCS.ucmd.buttons &= ~BUTTON_WALKING;
		return;
	}

	// ------------------------------------------------------------
	// 2. Back off from spin attacks
	// ------------------------------------------------------------
	if (enemy_dist < 128 &&
		enemy &&
		enemy->client &&
		((enemy->client->ps.torsoAnim == BOTH_SPINATTACK6 || enemy->client->ps.torsoAnim == BOTH_SPINATTACK6_GRIEV) ||
			enemy->client->ps.torsoAnim == BOTH_SPINATTACK7 ||
			enemy->client->ps.torsoAnim == BOTH_SPINATTACKGRIEVOUS))
	{
		if (Q_irand(-3, NPCS.NPCInfo->rank) > RANK_CREWMAN)
		{
			Jedi_StartBackOff();
			return;
		}
	}

	// ------------------------------------------------------------
	// 3. retreat from kata or saber throw return
	// ------------------------------------------------------------
	if (enemy_dist < 128 &&
		!jedi_in_camera &&
		enemy &&
		enemy->client &&
		ps->weapon == WP_SABER &&
		enemy->s.weapon == WP_SABER &&
		!PM_SaberInMassiveBounce(ps->torsoAnim) &&
		!PM_SaberInBounce(ps->saberMove) && // bug fix 2026-11-10: was ps->torsoAnim (an anim in a saber-move check, never true)
		!PM_SaberInBashedAnim(ps->torsoAnim) &&
		!PM_InKnockDown(&NPCS.NPC->client->ps) &&
		InFront(enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, ps->viewangles, 0.7f) &&
		(PM_SaberInKata((saberMoveName_t)enemy->client->ps.saberMove) ||
			(ps->weapon == WP_SABER && (ps->saberInFlight || ps->saberEntityState == SES_RETURNING))))
	{
		// Up to 2 dashes, then the cooldown (Jedi_DashOutAllowed, bug fix 2026-11-10)
		if (Jedi_DashOutAllowed(NPCS.NPC) && NPCS.NPC->client->ps.fd.forcePower >= 50)
		{
			NPCS.NPC->client->ps.fd.forcePower -= 35;
			JediDirectionalDashDodge(NPCS.NPC, enemy);
			Jedi_DashOutUsed(NPCS.NPC);
			return;
		}
		else
		{
			// No more dashes → retreat
			Jedi_StartBackOff();
			return;
		}
	}

	// ------------------------------------------------------------
	// 3b. Recover (g_saberAIRecover): low on block points or health -> back off to a safe distance first
	// ------------------------------------------------------------
	if (Jedi_RecoverBackOff(enemy_dist))
	{
		return;
	}

	// 3c. Taunt now and then (g_saberAITactics)
	Jedi_TacticalTaunt(enemy_dist);

	// ------------------------------------------------------------
	// 4. Regenerate block points (Serenity mode 2)
	// ------------------------------------------------------------
	if (enemy_dist > 256 &&
		!jedi_in_camera &&
		TIMER_Done(NPCS.NPC, "regenerate") &&
		NPC_IsAlive(NPCS.NPC, enemy) &&
		enemy &&
		enemy->client &&
		ps->weapon == WP_SABER &&
		enemy->s.weapon == WP_SABER &&
		ps->weaponTime <= 0 &&
		!Jedi_SaberBusy(NPCS.NPC))
	{
		if (ps->fd.blockPoints < BLOCKPOINTS_THIRTY)
		{
			AddNPCBlockPointBonus(NPCS.NPC);

			if (NPCS.NPC->client->NPC_class == CLASS_SITHLORD ||
				NPCS.NPC->client->NPC_class == CLASS_DESANN ||
				NPCS.NPC->client->NPC_class == CLASS_VADER ||
				NPCS.NPC->client->NPC_class == CLASS_LUKE)
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_FORCEHEAL_QUICK,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_MEDITATE_SABER,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}

			TIMER_Set(NPCS.NPC, "regenerate", Q_irand(15000, 25000));
			ps->powerups[PW_MEDITATE] = level.time + ps->torsoTimer + 3000;
		}
	}

	// ------------------------------------------------------------
	// 5. Heal logic
	// ------------------------------------------------------------
	if (TIMER_Done(NPCS.NPC, "heal") &&
		enemy_dist > 256 &&
		!jedi_in_camera &&
		!Jedi_SaberBusy(NPCS.NPC) &&
		NPC_IsAlive(NPCS.NPC, enemy) &&
		ps->fd.forcePowerLevel[FP_HEAL] > 0 &&
		NPCS.NPC->health > 0 &&
		ps->weaponTime <= 0 &&
		ps->fd.forcePower >= 25 &&
		ps->fd.forcePowerDebounce[FP_HEAL] <= level.time &&
		WP_ForcePowerUsable(NPCS.NPC, FP_HEAL) &&
		NPCS.NPC->health <= ps->stats[STAT_MAX_HEALTH] / 3 &&
		NPCS.NPC->client->NPC_class != CLASS_OBJECT &&
		Q_irand(0, 2) == 2)
	{
		ForceHeal(NPCS.NPC);
		TIMER_Set(NPCS.NPC, "heal", Q_irand(10000, 15000));

		if (!enemy)
		{
			Jedi_AggressionErosion(-1);
		}
	}

	// ------------------------------------------------------------
	// 6. Saber users walk at close range
	// ------------------------------------------------------------
	if (!jedi_in_camera &&
		enemy &&
		enemy_dist < 100 &&
		NPC_IsAlive(NPCS.NPC, enemy) &&
		enemy->s.weapon == WP_SABER &&
		ps->weapon == WP_SABER &&
		InFront(enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, ps->viewangles, 0.9f))
	{
		if (enemy_dist < 60 ||
			(enemy_dist < 70 && ps->speed == NPCS.NPCInfo->stats.walkSpeed))
		{
			ps->speed = NPCS.NPCInfo->stats.walkSpeed;
			NPCS.ucmd.buttons |= BUTTON_WALKING;
		}
	}
	// ------------------------------------------------------------
	// 7. Saber style switching
	// ------------------------------------------------------------
	if (!jedi_in_camera &&
		enemy &&
		enemy_dist < 200 &&
		NPC_IsAlive(NPCS.NPC, enemy) &&
		enemy->s.weapon == WP_SABER &&
		ps->weapon == WP_SABER)
	{
		if (NPCS.NPC->saberPowerTime < level.time)
		{
			NPCS.NPC->saberPower = (qboolean)(Q_irand(1, 10) <= 5);
			NPCS.NPC->saberPowerTime = level.time + Q_irand(3000, 15000);
		}

		if (ps->fd.saberAnimLevel != SS_STAFF &&
			ps->fd.saberAnimLevel != SS_DUAL)
		{
			if (enemy->client->ps.fd.blockPoints > BLOCKPOINTS_MISSILE &&
				ps->fd.forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_2)
			{
				if (ps->fd.saberAnimLevel != SS_STRONG &&
					(ps->fd.saberAnimLevel != SS_DESANN && ps->fd.saberAnimLevel != SS_BLASTER) && // SS_BLASTER (2026-10-14)
					NPCS.NPC->saberPower)
				{
					Jedi_AdjustSaberAnimLevel(NPCS.NPC, Q_irand(SS_DESANN, SS_STRONG));
				}
			}
			else if (enemy->client->ps.fd.blockPoints > BLOCKPOINTS_FOURTY &&
				ps->fd.forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_1)
			{
				if (ps->fd.saberAnimLevel != SS_MEDIUM)
				{
					Jedi_AdjustSaberAnimLevel(NPCS.NPC, SS_MEDIUM);
				}
			}
			else
			{
				if (ps->fd.saberAnimLevel != SS_FAST &&
					ps->fd.saberAnimLevel != SS_TAVION)
				{
					Jedi_AdjustSaberAnimLevel(NPCS.NPC, Q_irand(SS_DESANN, SS_FAST));
				}
			}
		}
	}

	// -----------------------------------------
	// Slap/kick
	// -----------------------------------------
	if (NPC_HandleSlapMelee(NPCS.NPC, enemy, enemy_dist) == qtrue)
	{
		// Doing a slap/kick
		return;
	}

	// -----------------------------------------
	// Force power movement locks
	// -----------------------------------------

	if ((NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_GRIP)) &&
		NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
		// When gripping, don't move — but DO NOT exit the function
		return;
	}

	if (!TIMER_Done(NPCS.NPC, "gripping"))
	{
		TIMER_Set(NPCS.NPC, "gripping", -level.time);
		TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(0, 1000));
	}

	if ((NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_GRASP)) &&
		NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
	{
		return;
	}

	if (!TIMER_Done(NPCS.NPC, "grasping"))
	{
		TIMER_Set(NPCS.NPC, "grasping", -level.time);
		TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(0, 1000));
	}

	if ((NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_DRAIN)) &&
		NPCS.NPC->client->ps.fd.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_1)
	{
		return;
	}

	if (!TIMER_Done(NPCS.NPC, "draining"))
	{
		TIMER_Set(NPCS.NPC, "draining", -level.time);
		TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(0, 1000));
	}

	if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
		NPCS.NPC->client->NPC_class == CLASS_MANDO)
	{
		if (!TIMER_Done(NPCS.NPC, "flameTime"))
		{
			if (enemy_dist > 50)
			{
				Jedi_Advance();
			}
			else if (enemy_dist <= 0)
			{
				Jedi_Retreat();
			}
		}
		else if (enemy_dist < 200)
		{
			Jedi_Retreat();
		}
		else if (enemy_dist > 1024)
		{
			Jedi_Advance();
		}
		else
		{
			Jedi_Patrol();
		}
	}
	else if (NPCS.NPC->client->ps.legsAnim == BOTH_ALORA_SPIN_THROW_MD2)
	{
		//don't move at all when alora is doing her spin throw attack.
	}
	else if (NPCS.NPC->client->ps.legsAnim == BOTH_ALORA_SPIN_THROW)
	{
		// Don't move at all — but DO NOT exit the function
	}
	else if (NPCS.NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
	{
		if (NPCS.NPC->client->ps.torsoTimer <= 200)
		{
			if (Kyle_CanDoGrab() &&
				NPC_EnemyRangeFromBolt(NPCS.NPC->client->renderInfo.handRBolt) <= 72.0f)
			{
				if (NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
				{
					NPC_GrabPlayer();
				}
				else
				{
					Kyle_GrabEnemy();
				}
				return;
			}

			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_KYLE_MISS,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPCS.NPC->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
			return;
		}

		// Just sit here
		return;
	}
	else if (NPCS.NPC->client->ps.saberInFlight &&
		!PM_SaberInBrokenParry(NPCS.NPC->client->ps.saberMove) &&
		NPCS.NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
	{
		if (enemy_dist < NPCS.NPC->client->ps.saberEntityDist)
		{
			Jedi_Retreat();
		}
		else if (enemy_dist > NPCS.NPC->client->ps.saberEntityDist &&
			enemy_dist > 100)
		{
			Jedi_Advance();
		}

		if (NPCS.NPC->client->ps.weapon == WP_SABER &&
			NPCS.NPC->client->ps.saberEntityState == SES_LEAVING &&
			NPCS.NPC->client->ps.fd.forcePowerLevel[FP_SABERTHROW] > FORCE_LEVEL_1 &&
			!(NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_SPEED)) &&
			!(NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_LIGHTNING)) &&
			!(NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER))
		{
			NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
		}

		return;
	}
	else if (!TIMER_Done(NPCS.NPC, "taunting"))
	{
		if (enemy_dist <= 64)
		{
			NPCS.ucmd.buttons |= BUTTON_ATTACK;

			if (!NPCS.NPC->client->ps.saberInFlight)
			{
				WP_ActivateSaber(NPCS.NPC);
			}

			TIMER_Set(NPCS.NPC, "taunting", -level.time);
		}
		else if (NPCS.NPC->client->ps.torsoAnim == BOTH_GESTURE1 &&
			NPCS.NPC->client->ps.torsoTimer < 2000)
		{
			if (!NPCS.NPC->client->ps.saberInFlight)
			{
				WP_ActivateSaber(NPCS.NPC);
			}
		}

		return;
	}
	else if (NPCS.NPC->client->ps.saberEventFlags & SEF_LOCK_WON)
	{
		if (enemy_dist > 0)
		{
			Jedi_Advance();
		}

		if (enemy_dist > 128)
		{
			NPCS.NPC->client->ps.saberEventFlags &= ~SEF_LOCK_WON;
		}

		if (NPCS.NPC->enemy->painDebounceTime + 2000 < level.time)
		{
			NPCS.NPC->client->ps.saberEventFlags &= ~SEF_LOCK_WON;
		}

		TIMER_Set(NPCS.NPC, "strafeLeft", -1);
		TIMER_Set(NPCS.NPC, "strafeRight", -1);

		return;
	}
	else if (NPCS.NPC->enemy->client &&
		NPCS.NPC->enemy->s.weapon == WP_SABER &&
		NPCS.NPC->enemy->client->ps.saberLockTime > level.time &&
		NPCS.NPC->client->ps.saberLockTime < level.time)
	{
		if (enemy_dist < 64)
		{
			Jedi_Retreat();
		}

		return;
	}
	else if (NPCS.NPC->enemy->s.weapon == WP_TURRET &&
		!Q_stricmp("PAS", NPCS.NPC->enemy->classname) &&
		NPCS.NPC->enemy->s.apos.trType == TR_STATIONARY)
	{
		if (enemy_dist > forcePushPullRadius[FORCE_LEVEL_1] - 16)
		{
			Jedi_Advance();
		}

		int testlevel = (NPCS.NPC->client->ps.fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_1) ? FORCE_LEVEL_1 : NPCS.NPC->client->ps.fd.forcePowerLevel[FP_PUSH];

		if (enemy_dist < forcePushPullRadius[testlevel] - 16)
		{
			if (InFront(NPCS.NPC->enemy->r.currentOrigin,
				NPCS.NPC->client->renderInfo.eyePoint,
				NPCS.NPC->client->renderInfo.eyeAngles,
				0.6f))
			{
				ForceThrow(NPCS.NPC, qfalse);
			}
		}

		return;
	}
	else if (enemy_dist <= 64
		&& (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE
			|| !Q_stricmp("Yoda", NPCS.NPC->NPC_type)
			&& !Q_irand(0, 10)))
	{
		// can't use saber and they're in striking range
		if (!Q_irand(0, 5) &&
			InFront(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin,
				NPCS.NPC->client->ps.viewangles, 0.2f))
		{
			if ((NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE ||
				NPCS.NPC->client->pers.maxHealth - NPCS.NPC->health > NPCS.NPC->client->pers.maxHealth * 0.25f)
				&& WP_ForcePowerUsable(NPCS.NPC, FP_DRAIN)
				&& !Q_irand(0, 2))
			{
				TIMER_Set(NPCS.NPC, "draining", 3000);
				TIMER_Set(NPCS.NPC, "attackDelay", 3000);
				Jedi_Advance();
				return;
			}

			if (Jedi_DecideKick())
			{
				if (G_PickAutoMultiKick(NPCS.NPC, qfalse, qtrue) != LS_NONE
					|| (G_CanKickEntity(NPCS.NPC, NPCS.NPC->enemy) &&
						G_PickAutoKick(NPCS.NPC, NPCS.NPC->enemy) != LS_NONE))
				{
					TIMER_Set(NPCS.NPC, "kickDebounce", Q_irand(8000, 15000));
					return;
				}
			}
			ForceThrow(NPCS.NPC, qfalse);
		}

		Jedi_Retreat();
	}
	else if (enemy_dist <= 64
		&& NPCS.NPC->client->pers.maxHealth - NPCS.NPC->health > NPCS.NPC->client->pers.maxHealth * 0.25f
		&& (NPCS.NPC->client->ps.fd.forcePowersKnown & (1 << FP_DRAIN))
		&& WP_ForcePowerAvailable(NPCS.NPC, FP_DRAIN, 20)
		&& !Q_irand(0, 10)
		&& InFront(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin,
			NPCS.NPC->client->ps.viewangles, 0.2f))
	{
		TIMER_Set(NPCS.NPC, "draining", 3000);
		TIMER_Set(NPCS.NPC, "attackDelay", 3000);
		Jedi_Advance();
		return;
	}

	else if (enemy_dist <= -16)
	{
		if (!Q_irand(0, 30) && Kyle_CanDoGrab())
		{
			Kyle_TryGrab();
		}

		if ((NPCS.NPC->client->NPC_class == CLASS_TAVION && NPCS.NPC->client->weaponGhoul2[1] != NULL) && !Q_irand(0, 20))
		{
			Tavion_StartScepterSlam();
		}

		if (Jedi_DecideKick())
		{
			if (G_PickAutoMultiKick(NPCS.NPC, qfalse, qtrue) != LS_NONE
				|| (G_CanKickEntity(NPCS.NPC, NPCS.NPC->enemy) &&
					G_PickAutoKick(NPCS.NPC, NPCS.NPC->enemy) != LS_NONE))
			{
				TIMER_Set(NPCS.NPC, "kickDebounce", Q_irand(8000, 15000));
			}
		}

		Jedi_Retreat();
	}
	else if (enemy_dist <= 0)
	{
		if (NPCS.NPCInfo->stats.aggression < 4)
		{
			if (!Q_irand(0, 30) && Kyle_CanDoGrab())
			{
				Kyle_TryGrab();
			}

			if ((NPCS.NPC->client->NPC_class == CLASS_TAVION && NPCS.NPC->client->weaponGhoul2[1] != NULL) && !Q_irand(0, 20))
			{
				Tavion_StartScepterSlam();
			}

			if (Jedi_DecideKick())
			{
				if (G_PickAutoMultiKick(NPCS.NPC, qfalse, qtrue) != LS_NONE
					|| (G_CanKickEntity(NPCS.NPC, NPCS.NPC->enemy) &&
						G_PickAutoKick(NPCS.NPC, NPCS.NPC->enemy) != LS_NONE))
				{
					TIMER_Set(NPCS.NPC, "kickDebounce", Q_irand(8000, 15000));
				}
			}

			Jedi_Retreat();
		}
	}
	else if (enemy_dist > 256)
	{
		qboolean used_force = qfalse;

		if (NPCS.NPCInfo->stats.aggression < Q_irand(0, 20)
			&& NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth * 0.75f
			&& !Q_irand(0, 2))
		{
			if (NPCS.NPC->enemy &&
				NPCS.NPC->enemy->s.number < MAX_CLIENTS &&
				NPCS.NPC->client->NPC_class != CLASS_KYLE &&
				(NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER ||
					NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER) &&
				Q_irand(0, 3 - g_npcspskill.integer))
			{
				// bosses do this less
			}
			else if (NPCS.NPC->client->saber[0].type == SABER_SITH_SWORD &&
				NPCS.NPC->client->weaponGhoul2[0] != NULL)
			{
				Tavion_SithSwordRecharge();
				used_force = qtrue;
			}
			else if ((NPCS.NPC->client->ps.fd.forcePowersKnown & (1 << FP_HEAL)) &&
				!(NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_HEAL)) &&
				Q_irand(0, 1))
			{
				ForceHeal(NPCS.NPC);
				used_force = qtrue;

				if (NPC_IsJedi(NPCS.NPC))
				{
					G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 5000 + Q_irand(0, 15000));
				}
			}
			else if ((ps->fd.forcePowersKnown & 1 << FP_TELEPATHY) != 0
				&& (ps->fd.forcePowersActive & 1 << FP_TELEPATHY) == 0
				&& !Q_irand(0, 2))
			{
				ForceTelepathy(NPCS.NPC);
				used_force = qtrue;
			}
			else if ((NPCS.NPC->client->ps.fd.forcePowersKnown & (1 << FP_PROTECT)) &&
				!(NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_PROTECT)) &&
				Q_irand(0, 1))
			{
				ForceProtect(NPCS.NPC);
				used_force = qtrue;
			}
			else if ((NPCS.NPC->client->ps.fd.forcePowersKnown & (1 << FP_ABSORB)) &&
				!(NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_ABSORB)) &&
				Q_irand(0, 1))
			{
				ForceAbsorb(NPCS.NPC);
				used_force = qtrue;
			}
			else if ((NPCS.NPC->client->ps.fd.forcePowersKnown & (1 << FP_RAGE)) &&
				!(NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_RAGE)) &&
				Q_irand(0, 1))
			{
				Jedi_Rage();
				used_force = qtrue;
			}
		}
		if (enemy_dist > 384)
		{
			if (!Q_irand(0, 10) &&
				NPCS.NPCInfo->blockedSpeechDebounceTime < level.time &&
				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time)
			{
				if (NPC_ClearLOS4(NPCS.NPC->enemy))
				{
					G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_JCHASE1, EV_JCHASE3), 3000);
				}

				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] =
					NPCS.NPCInfo->blockedSpeechDebounceTime = level.time + 3000;
			}
		}

		if (NPCS.NPCInfo->stats.aggression > 0)
		{
			if (!used_force)
			{
				if (NPCS.NPC->enemy && NPCS.NPC->enemy->client &&
					((NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6 || NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6_GRIEV) ||
						NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK7))
				{
					// stay put
				}
				else
				{
					Jedi_Advance();
				}
			}
		}
	}
	else if (enemy_dist > 50)
	{
		if (enemy != NULL &&
			enemy->client != NULL &&
			(((enemy->client->ps.fd.forceGripBeingGripped > level.time)) != 0 ||
				(jedi_being_grasped(enemy)) != 0 ||
				(jedi_being_drained(enemy)) != 0))
		{
			//They're being gripped, rush them!
			if (NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//they're on the ground, so advance
				if (TIMER_Done(NPCS.NPC, "parryTime") || NPCS.NPCInfo->rank > RANK_LT)
				{
					//not parrying
					if (enemy_dist > 200 || !(NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE))
					{
						//far away or allowed to use saber
						Jedi_Advance();
					}
				}
			}
			if (enemy_dist > 128 && (NPCS.NPCInfo->rank >= RANK_LT_JG || WP_ForcePowerUsable(NPCS.NPC, FP_SABERTHROW))
				&& !Q_irand(0, 5)
				&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
				&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
				&& !(NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
			{
				//throw saber
				NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
			}
		}
		else if (NPCS.NPC->enemy && NPCS.NPC->enemy->client && jedi_being_grasped(NPCS.NPC->enemy))
		{
			//They're being gripped, rush them!
			if (NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//they're on the ground, so advance
				if (TIMER_Done(NPCS.NPC, "parryTime") || NPCS.NPCInfo->rank > RANK_LT)
				{
					//not parrying
					if (enemy_dist > 200 || !(NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE))
					{
						//far away or allowed to use saber
						Jedi_Advance();
					}
				}
			}
			if (enemy_dist > 128 &&
				(NPCS.NPCInfo->rank >= RANK_LT_JG || WP_ForcePowerUsable(NPCS.NPC, FP_SABERTHROW))
				&& !Q_irand(0, 5)
				&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
				&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
				&& !(NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
			{
				//throw saber
				NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
			}
		}
		else if (NPCS.NPC->enemy && NPCS.NPC->enemy->client && //valid enemy
			NPCS.NPC->enemy->client->ps.saberInFlight && (NPCS.NPC->enemy->client->ps.saberHolstered < 2) && //enemy throwing saber
			!NPCS.NPC->client->ps.weaponTime && //I'm not busy
			WP_ForcePowerAvailable(NPCS.NPC, FP_GRIP, 0) && //I can use the power
			!Q_irand(0, 10) && //don't do it all the time, averages to 1 check a second
			Q_irand(0, 6) < g_npcspskill.integer && //more likely on harder diff
			Q_irand(RANK_CIVILIAN, RANK_CAPTAIN) < NPCS.NPCInfo->rank //more likely against harder enemies
			&& InFOV3(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 20, 30))
		{
			//They're throwing their saber, grip them!
			//taunt
			if (TIMER_Done(NPCS.NPC, "chatter") && jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time && NPCS.NPCInfo->
				blockedSpeechDebounceTime < level.time)
			{
				G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime = level.time +
					3000;
				if (NPCS.NPCInfo->aiFlags & NPCAI_ROSH)
				{
					TIMER_Set(NPCS.NPC, "chatter", 16000);
				}
				else
				{
					TIMER_Set(NPCS.NPC, "chatter", 13000);
				}
			}

			//grip
			TIMER_Set(NPCS.NPC, "gripping", 3000);
			TIMER_Set(NPCS.NPC, "attackDelay", 3000);
		}
		else if (NPCS.NPC->enemy && NPCS.NPC->enemy->client && //valid enemy
			NPCS.NPC->enemy->client->ps.saberInFlight && (NPCS.NPC->enemy->client->ps.saberHolstered < 2) && //enemy throwing saber
			!NPCS.NPC->client->ps.weaponTime && //I'm not busy
			WP_ForcePowerAvailable(NPCS.NPC, FP_GRASP, 0) && //I can use the power
			!Q_irand(0, 10) && //don't do it all the time, averages to 1 check a second
			Q_irand(0, 6) < g_npcspskill.integer && //more likely on harder diff
			Q_irand(RANK_CIVILIAN, RANK_CAPTAIN) < NPCS.NPCInfo->rank //more likely against harder enemies
			&& InFOV3(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 20, 30))
		{
			//They're throwing their saber, grip them!
			//taunt
			if (TIMER_Done(NPCS.NPC, "chatter") && jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time && NPCS.NPCInfo->
				blockedSpeechDebounceTime < level.time)
			{
				G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime = level.time +
					3000;
				if (NPCS.NPCInfo->aiFlags & NPCAI_ROSH)
				{
					TIMER_Set(NPCS.NPC, "chatter", 16000);
				}
				else
				{
					TIMER_Set(NPCS.NPC, "chatter", 13000);
				}
			}

			//grip
			TIMER_Set(NPCS.NPC, "grasping", 3000);
			TIMER_Set(NPCS.NPC, "attackDelay", 3000);
		}
		else
		{
			if (enemy && enemy->client &&
				(enemy->client->ps.fd.forcePowersActive & 1 << FP_GRIP ||
					enemy->client->ps.fd.forcePowersActive & 1 << FP_GRASP))
			{
				//They're choking someone, probably an ally, run at them and do some sort of attack
				if (NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//they're on the ground, so advance
					if (TIMER_Done(NPCS.NPC, "parryTime") || NPCS.NPCInfo->rank > RANK_LT)
					{
						//not parrying
						if (enemy_dist > 200 || !(NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE))
						{
							//far away or allowed to use saber
							Jedi_Advance();
						}
					}
				}
			}
			else if (NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->ps.fd.forcePowersActive & 1 << FP_GRASP)
			{
				//They're choking someone, probably an ally, run at them and do some sort of attack
				if (NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//they're on the ground, so advance
					if (TIMER_Done(NPCS.NPC, "parryTime") || NPCS.NPCInfo->rank > RANK_LT)
					{
						//not parrying
						if (enemy_dist > 200 || !(NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE))
						{
							//far away or allowed to use saber
							Jedi_Advance();
						}
					}
				}
			}

			if ((NPCS.NPC->client->NPC_class == CLASS_KYLE || NPCS.NPC->client->NPC_class == CLASS_YODA)
				&& NPCS.NPC->spawnflags & 1
				&& (enemy && enemy->client && !enemy->client->ps.saberInFlight)
				&& TIMER_Done(NPCS.NPC, "kyleTakesSaber")
				&& !Q_irand(0, 20))
			{
				ForceThrow(NPCS.NPC, qtrue);
			}
			else if ((NPCS.NPC->client->NPC_class == CLASS_TAVION && NPCS.NPC->client->weaponGhoul2[1] != NULL) && !Q_irand(0, 20))
			{
				Tavion_StartScepterBeam();
				return;
			}
			else
			{
				int chance_scale = 0;
				if ((NPCS.NPC->client->NPC_class == CLASS_KYLE
					|| NPCS.NPC->client->NPC_class == CLASS_YODA) && NPCS.NPC->spawnflags & 1)
				{
					chance_scale = 4;
				}
				else if (enemy
					&& enemy->s.number < MAX_CLIENTS
					&& (NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER
						|| NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER))
				{
					chance_scale = 8 - g_npcspskill.integer * 2;
				}
				else if (NPCS.NPC->client->NPC_class == CLASS_DESANN)
				{
					chance_scale = 1;
				}
				else if (NPCS.NPC->client->NPC_class == CLASS_VADER)
				{
					chance_scale = 1;
				}
				else if (NPCS.NPCInfo->rank == RANK_ENSIGN)
				{
					chance_scale = 2;
				}
				else if (NPCS.NPCInfo->rank >= RANK_LT_JG)
				{
					chance_scale = 5;
				}
				if (chance_scale
					&& (enemy_dist > Q_irand(100, 200)
						|| (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE)
						|| (!Q_stricmp("Yoda", NPCS.NPC->NPC_type) && !Q_irand(0, 3)))
					&& enemy_dist < 500
					&& ((Q_irand(0, chance_scale * 10) < 5)
						|| (NPCS.NPC->enemy
							&& NPCS.NPC->enemy->client
							&& NPCS.NPC->enemy->client->ps.weapon != WP_SABER
							&& !Q_irand(0, chance_scale))))
				{
					//else, randomly try some kind of attack every now and then
					if ((NPCS.NPCInfo->rank == RANK_ENSIGN //old reborn crap
						|| NPCS.NPCInfo->rank > RANK_LT_JG) //old reborn crap
						&& (!Q_irand(0, 1) || NPCS.NPC->s.weapon != WP_SABER))
					{
						if (WP_ForcePowerUsable(NPCS.NPC, FP_PULL) && !Q_irand(0, 2))
						{
							ForceThrow(NPCS.NPC, qtrue);
							//maybe strafe too?
							TIMER_Set(NPCS.NPC, "duck", enemy_dist * 3);
							if (Q_irand(0, 1))
							{
								NPCS.ucmd.buttons |= BUTTON_ATTACK;
							}
						} /////////  lightning ////////////////////////////
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_LIGHTNING)
							&& (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE &&
								npc_is_sith_lord(NPCS.NPC) ||
								// these always use lightning, others half the time ("== 0" was missing: the chain was always qtrue)
								(Q_stricmp("md_snoke_cin", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_snoke", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_palpatine", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_mother_talzin", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_sidious_ep2", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_sidious", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_sidious_ep3_red", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_pal_mof", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_emperor", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_emperor_fas", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_emperor_ros", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("md_emperor_ros_blind", NPCS.NPC->NPC_type) == 0
									|| Q_stricmp("cultist_lightning", NPCS.NPC->NPC_type) == 0) ||
								Q_irand(0, 1)))
						{
							ForceLightning(NPCS.NPC);
							if (NPCS.NPC->client->ps.fd.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
							{
								NPCS.NPC->client->ps.weaponTime = Q_irand(1000, 3000 + g_npcspskill.integer * 500);
								TIMER_Set(NPCS.NPC, "holdLightning", NPCS.NPC->client->ps.weaponTime);
							}
							TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
						} ///////////// drain /////////////////////////
						else if (NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth * 0.75f
							&& Q_irand(FORCE_LEVEL_0, NPCS.NPC->client->ps.fd.forcePowerLevel[FP_DRAIN]) > FORCE_LEVEL_1
							&& WP_ForcePowerUsable(NPCS.NPC, FP_DRAIN)
							&& (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE && Q_stricmp("cultist_drain", NPCS.NPC->NPC_type) ||
								Q_irand(0, 1)))
						{
							ForceDrain(NPCS.NPC);
							NPCS.NPC->client->ps.weaponTime = Q_irand(1000, 3000 + g_npcspskill.integer * 500);
							TIMER_Set(NPCS.NPC, "draining", NPCS.NPC->client->ps.weaponTime);
							TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
						}
						////////////////////  New ForcePowers  ///////////////////////////

						////////////////////  FP_FEAR  //////////////////////////////////////
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_FEAR) && Q_irand(0, 2)
							&& NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->frozenTime < level.time)
						{
							ForceFear(NPCS.NPC);
							TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
						}

						/////////////////////  FP_LIGHTNING_STRIKE ////////////////////////////////
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_LIGHTNING_STRIKE)
							&& Q_irand(0, 1) && NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->frozenTime <
							level.time)
						{
							ForceLightningStrike(NPCS.NPC);
							TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_DESTRUCTION  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_DESTRUCTION)
							&& Q_irand(0, 1) && NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->frozenTime <
							level.time)
						{
							ForceDestruction(NPCS.NPC);
							TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_STASIS  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_STASIS) && Q_irand(0, 1) && NPCS.NPC->enemy && NPCS.NPC->enemy->
							client && NPCS.NPC->enemy->client->frozenTime < level.time)
						{
							ForceStasis(NPCS.NPC);
							TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_STASIS  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_STASIS) && Q_irand(0, 1) && NPCS.NPC->enemy && NPCS.NPC->enemy->
							client && NPCS.NPC->enemy->client->frozenTime < level.time)
						{
							ForceStasis(NPCS.NPC);
							TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_GRASP  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_GRASP)
							&& NPCS.NPC->enemy && InFOV3(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 20, 30)
							&& NPCS.NPCInfo->stats.aggression > Q_irand(5, 15)
							&& NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth * 0.75f
							&& !Q_irand(0, 2))
						{
							//taunt
							if (TIMER_Done(NPCS.NPC, "chatter") && jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.
								time && NPCS.NPCInfo->blockedSpeechDebounceTime < level.time)
							{
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
								jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime =
									level.time + 3000;
								if (NPCS.NPCInfo->aiFlags & NPCAI_ROSH)
								{
									TIMER_Set(NPCS.NPC, "chatter", 16000);
								}
								else
								{
									TIMER_Set(NPCS.NPC, "chatter", 13000);
								}
							}

							//grip
							TIMER_Set(NPCS.NPC, "grasping", 3000);
							TIMER_Set(NPCS.NPC, "attackDelay", 3000);
						}
						////////////////////  New ForcePowers end ///////////////////////////

						//////////////// FP_GRIP /////////////////////////

						else if (WP_ForcePowerUsable(NPCS.NPC, FP_GRIP)
							&& NPCS.NPC->enemy && InFOV3(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 20, 30))
						{
							//taunt
							if (TIMER_Done(NPCS.NPC, "chatter") && jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.
								time && NPCS.NPCInfo->blockedSpeechDebounceTime < level.time)
							{
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
								jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime =
									level.time + 3000;
								if (NPCS.NPCInfo->aiFlags & NPCAI_ROSH)
								{
									TIMER_Set(NPCS.NPC, "chatter", 16000);
								}
								else
								{
									TIMER_Set(NPCS.NPC, "chatter", 13000);
								}
							}

							//grip
							TIMER_Set(NPCS.NPC, "gripping", 3000);
							TIMER_Set(NPCS.NPC, "attackDelay", 3000);
						}
						else
						{
							if (!npc_should_not_throw_saber(NPCS.NPC) &&
								NPCS.NPC->client->ps.fd.forcePower > BLOCKPOINTS_KNOCKAWAY &&
								enemy_dist > 128 && WP_ForcePowerUsable(NPCS.NPC, FP_SABERTHROW)
								&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
								&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
								&& !(NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
							{
								//throw saber
								NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
							}
						}
					}
					else
					{
						if (!npc_should_not_throw_saber(NPCS.NPC) &&
							NPCS.NPC->client->ps.fd.forcePower > BLOCKPOINTS_KNOCKAWAY &&
							enemy_dist > 128 && (NPCS.NPCInfo->rank >= RANK_LT_JG
								|| WP_ForcePowerUsable(NPCS.NPC, FP_SABERTHROW))
							&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
							&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
							&& !(NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
						{
							//throw saber
							NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
						}
					}
				}
				//see if we should advance now
				else if (NPCS.NPCInfo->stats.aggression > 5)
				{
					//approach enemy
					if (TIMER_Done(NPCS.NPC, "parryTime") || NPCS.NPCInfo->rank > RANK_LT)
					{
						//not parrying
						if (!NPCS.NPC->enemy || !NPCS.NPC->enemy->client || NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
						{
							//they're on the ground, so advance
							if (enemy_dist > 200 || !(NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE))
							{
								//far away or allowed to use saber
								Jedi_Advance();
							}
						}
					}
				}
				else
				{
					//maintain this distance?
					//walk?
				}
			}
		}
	}
	else
	{
		if (!Q_irand(0, 30) && Kyle_CanDoGrab())
		{
			Kyle_TryGrab();
			return;
		}

		if (NPCS.NPCInfo->stats.aggression < 4)
		{
			if (Jedi_DecideKick())
			{
				if (G_PickAutoMultiKick(NPCS.NPC, qfalse, qtrue) != LS_NONE
					|| (G_CanKickEntity(NPCS.NPC, NPCS.NPC->enemy) &&
						G_PickAutoKick(NPCS.NPC, NPCS.NPC->enemy) != LS_NONE))
				{
					TIMER_Set(NPCS.NPC, "kickDebounce", Q_irand(8000, 15000));
					return;
				}
			}

			Jedi_Retreat();
		}
		else if (NPCS.NPCInfo->stats.aggression > 5)
		{
			if (enemy_dist > 0 && !(NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE))
			{
				if (TIMER_Done(NPCS.NPC, "parryTime") || NPCS.NPCInfo->rank > RANK_LT)
				{
					if (!NPCS.NPC->enemy->client ||
						NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
					{
						Jedi_Advance();
					}
				}
			}
		}
	}

	// really mad → rage
	if (enemy_dist > 1024 &&
		NPCS.NPCInfo->stats.aggression > Q_irand(5, 15) &&
		NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth * 0.75f &&
		!Q_irand(0, 2))
	{
		if ((NPCS.NPC->client->ps.fd.forcePowersKnown & (1 << FP_RAGE)) &&
			!(NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_RAGE)))
		{
			Jedi_Rage();
		}
	}
}

static qboolean Jedi_Strafe(const int strafe_time_min, const int strafe_time_max, const int next_strafe_time_min,
	const int next_strafe_time_max, const qboolean walking)
{
	if (Jedi_CultistDestroyer(NPCS.NPC))
	{
		//never strafe
		return qfalse;
	}
	if (NPCS.NPC->client->ps.saberEventFlags & SEF_LOCK_WON && NPCS.NPC->enemy && NPCS.NPC->enemy->painDebounceTime > level.time)
	{
		//don't strafe if pressing the advantage of winning a saberLock
		return qfalse;
	}
	if (TIMER_Done(NPCS.NPC, "strafeLeft") && TIMER_Done(NPCS.NPC, "strafeRight"))
	{
		qboolean strafed = qfalse;

		const int strafe_time = Q_irand(strafe_time_min, strafe_time_max);

		if (Q_irand(0, 1))
		{
			if (NPC_MoveDirClear(NPCS.ucmd.forwardmove, -127, qfalse))
			{
				TIMER_Set(NPCS.NPC, "strafeLeft", strafe_time);
				strafed = qtrue;
			}
			else if (NPC_MoveDirClear(NPCS.ucmd.forwardmove, 127, qfalse))
			{
				TIMER_Set(NPCS.NPC, "strafeRight", strafe_time);
				strafed = qtrue;
			}
		}
		else
		{
			if (NPC_MoveDirClear(NPCS.ucmd.forwardmove, 127, qfalse))
			{
				TIMER_Set(NPCS.NPC, "strafeRight", strafe_time);
				strafed = qtrue;
			}
			else if (NPC_MoveDirClear(NPCS.ucmd.forwardmove, -127, qfalse))
			{
				TIMER_Set(NPCS.NPC, "strafeLeft", strafe_time);
				strafed = qtrue;
			}
		}

		if (strafed)
		{
			TIMER_Set(NPCS.NPC, "noStrafe", strafe_time + Q_irand(next_strafe_time_min, next_strafe_time_max));
			if (walking)
			{
				//should be a slow strafe
				TIMER_Set(NPCS.NPC, "walking", strafe_time);
			}
			return qtrue;
		}
	}
	return qfalse;
}

static evasionType_t Jedi_CheckFlipEvasions(gentity_t* self, const float rightdot)
{
	if (!self)
	{
		return EVASION_NONE;
	}

	// No acrobatics flag
	if (self->NPC && (self->NPC->scriptFlags & SCF_NO_ACROBATICS))
	{
		return EVASION_NONE;
	}

	if (self->client)
	{
		// Bounty hunters / mandos can't flip
		if (self->client->NPC_class == CLASS_BOBAFETT ||
			self->client->NPC_class == CLASS_MANDO)
		{
			return EVASION_NONE;
		}

		// No fancy dodges when raging
		if (self->client->ps.fd.forceRageRecoveryTime > level.time ||
			(self->client->ps.fd.forcePowersActive & (1 << FP_RAGE)))
		{
			return EVASION_NONE;
		}
	}

	// Wall-run flip off the wall if already wall-running
	if (self->client &&
		(self->client->ps.legsAnim == BOTH_WALL_RUN_LEFT ||
			self->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT))
	{
		vec3_t right = { 0 };
		const vec3_t fwdAngles = { 0, self->client->ps.viewangles[YAW], 0 };
		int anim = -1;

		AngleVectors(fwdAngles, NULL, right, NULL);

		const float animLength = BG_AnimLength(self->localAnimIndex, (animNumber_t)(self->client->ps.legsAnim));

		if (self->client->ps.legsAnim == BOTH_WALL_RUN_LEFT && rightdot < 0.0f)
		{
			// running on a wall to the left, attack from the left
			if (animLength - self->client->ps.legsTimer > 400 &&
				self->client->ps.legsTimer > 400)
			{
				anim = BOTH_WALL_RUN_LEFT_FLIP;
			}
		}
		else if (self->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT && rightdot > 0.0f)
		{
			// running on a wall to the right, attack from the right
			if (animLength - self->client->ps.legsTimer > 400 &&
				self->client->ps.legsTimer > 400)
			{
				anim = BOTH_WALL_RUN_RIGHT_FLIP;
			}
		}

		if (anim != -1)
		{
			// flip off the wall
			if (anim == BOTH_WALL_RUN_LEFT_FLIP)
			{
				self->client->ps.velocity[0] *= 0.5f;
				self->client->ps.velocity[1] *= 0.5f;
				VectorMA(self->client->ps.velocity, 150.0f, right, self->client->ps.velocity);
			}
			else if (anim == BOTH_WALL_RUN_RIGHT_FLIP)
			{
				self->client->ps.velocity[0] *= 0.5f;
				self->client->ps.velocity[1] *= 0.5f;
				VectorMA(self->client->ps.velocity, -150.0f, right, self->client->ps.velocity);
			}

			int parts = SETANIM_LEGS;
			if (!self->client->ps.weaponTime)
			{
				parts = SETANIM_BOTH;
			}

			NPC_SetAnim(self, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			self->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
			G_AddEvent(self, EV_JUMP, 0);

			return EVASION_OTHER;
		}
	}
	// Cartwheels / wall-runs / wall-flips
	else if (self->client &&
		self->NPC && // needed for self->NPC->rank below
		self->client->NPC_class != CLASS_DESANN &&
		self->client->NPC_class != CLASS_VADER &&
		Q_irand(0, 1) &&
		!PM_InRoll(&self->client->ps) &&
		!PM_InKnockDown(&self->client->ps) &&
		!PM_SaberInSpecialAttack(self->client->ps.torsoAnim) &&
		(self->NPC->rank == RANK_CREWMAN || self->NPC->rank >= RANK_LT))
	{
		vec3_t fwd = { 0 }, right = { 0 }, traceto = { 0 };
		const vec3_t fwdAngles = { 0, self->client->ps.viewangles[YAW], 0 };
		const vec3_t maxs = { self->r.maxs[0], self->r.maxs[1], 24.0f };
		const vec3_t mins = { self->r.mins[0], self->r.mins[1], self->r.mins[2] + STEPSIZE };
		trace_t trace = { 0 };

		AngleVectors(fwdAngles, fwd, right, NULL);

		int parts = SETANIM_BOTH;
		int anim = 0;
		float speed = 0.0f;
		float check_dist = 0.0f;
		qboolean allow_cart_wheels = qtrue;

		if (self->client->ps.weapon == WP_SABER)
		{
			if (self->client->saber[0].saberFlags & SFL_NO_CARTWHEELS)
			{
				allow_cart_wheels = qfalse;
			}
			else if ((self->client->saber[1].model[0] != 0) &&
				(self->client->saber[1].saberFlags & SFL_NO_CARTWHEELS))
			{
				allow_cart_wheels = qfalse;
			}
		}
		if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1 || self->NPC->stats.move < 4)
		{
			//can't do no-handed cartwheels without a bit of force jumping ability or teh moves
			allow_cart_wheels = qfalse;
		}

		if (PM_SaberInAttack(self->client->ps.saberMove) ||
			PM_SaberInStart(self->client->ps.saberMove))
		{
			parts = SETANIM_LEGS;
		}

		if (rightdot >= 0.0f)
		{
			if (Q_irand(0, 1))
			{
				anim = BOTH_ARIAL_LEFT;
			}
			else
			{
				anim = BOTH_CARTWHEEL_LEFT;
			}
			check_dist = -128.0f;
			speed = -200.0f;
		}
		else
		{
			if (Q_irand(0, 1))
			{
				anim = BOTH_ARIAL_RIGHT;
			}
			else
			{
				anim = BOTH_CARTWHEEL_RIGHT;
			}
			check_dist = 128.0f;
			speed = 200.0f;
		}

		// trace in the direction we want to go
		VectorMA(self->r.currentOrigin, check_dist, right, traceto);
		trap->Trace(&trace, self->r.currentOrigin, mins, maxs, traceto, self->s.number, CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP, qfalse, 0, 0);

		if (trace.fraction >= 1.0f &&
			self->client->NPC_class == CLASS_ALORA &&
			allow_cart_wheels)
		{
			// clear ? do cartwheel/arial
			NPC_SetAnim(self, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			self->client->ps.weaponTime = self->client->ps.legsTimer;

			vec3_t vec_out = { 0 }, jumpRt = { 0 };
			VectorCopy(self->client->ps.viewangles, vec_out);
			vec_out[PITCH] = vec_out[ROLL] = 0.0f;

			AngleVectors(vec_out, NULL, jumpRt, NULL);
			VectorScale(jumpRt, speed, self->client->ps.velocity);

			self->client->ps.fd.forceJumpCharge = 0;
			self->client->ps.velocity[2] = 200.0f;
			self->client->ps.fd.forceJumpZStart = self->r.currentOrigin[2];
			self->client->ps.pm_flags |= PMF_JUMPING;

			if (self->client->NPC_class == CLASS_BOBAFETT ||
				self->client->NPC_class == CLASS_MANDO ||
				(self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER))
			{
				G_AddEvent(self, EV_JUMP, 0);
			}
			else
			{
				if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
				{
					G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
				}
				else
				{
					G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jump.mp3");
				}
			}

			return EVASION_CARTWHEEL;
		}

		if (!(trace.contents & CONTENTS_BOTCLIP))
		{
			// hit a wall, not a do-not-enter brush
			vec3_t ideal_normal = { 0 };
			VectorSubtract(self->r.currentOrigin, traceto, ideal_normal);
			VectorNormalize(ideal_normal);

			const gentity_t* traceEnt = &g_entities[trace.entityNum];
			if ((trace.entityNum < ENTITYNUM_WORLD && traceEnt && traceEnt->s.solid != SOLID_BMODEL) ||
				DotProduct(trace.plane.normal, ideal_normal) > 0.7f)
			{
				float best_check_dist = 0.0f;

				if (DotProduct(self->client->ps.velocity, fwd) < 200.0f)
				{
					// not running forward very fast
					if (trace.fraction * check_dist <= 32.0f)
					{
						best_check_dist = check_dist;
					}
					else
					{
						// too far from that wall, check the other side
						check_dist *= -1.0f;
						VectorMA(self->r.currentOrigin, check_dist, right, traceto);

						trap->Trace(&trace, self->r.currentOrigin, mins, maxs, traceto, self->s.number, CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP, qfalse, 0, 0);

						if (trace.fraction * check_dist <= 32.0f)
						{
							best_check_dist = check_dist;
						}
						else
						{
							// neither side has a wall within 32
							return EVASION_NONE;
						}
					}
				}

				// Try wall run
				if (best_check_dist != 0.0f)
				{
					qboolean allow_wall_runs = qtrue;

					if (self->client->ps.weapon == WP_SABER)
					{
						if (self->client->saber[0].saberFlags & SFL_NO_WALL_RUNS)
						{
							allow_wall_runs = qfalse;
						}
						else if ((self->client->saber[1].model[0] != 0) &&
							(self->client->saber[1].saberFlags & SFL_NO_WALL_RUNS))
						{
							allow_wall_runs = qfalse;
						}
					}

					if (allow_wall_runs)
					{
						if (best_check_dist > 0.0f)
						{
							anim = BOTH_WALL_RUN_RIGHT;
						}
						else
						{
							anim = BOTH_WALL_RUN_LEFT;
						}

						self->client->ps.velocity[2] = forceJumpStrength[FORCE_LEVEL_2] / 2.25f;

						int set_anim_parts = SETANIM_LEGS;
						if (!self->client->ps.weaponTime)
						{
							set_anim_parts = SETANIM_BOTH;
						}

						NPC_SetAnim(self, set_anim_parts, anim,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

						self->client->ps.fd.forceJumpZStart = self->r.currentOrigin[2];
						self->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

						if (self->client->NPC_class == CLASS_BOBAFETT ||
							self->client->NPC_class == CLASS_MANDO ||
							(self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER))
						{
							G_AddEvent(self, EV_JUMP, 0);
						}
						else
						{
							if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
							{
								G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
							}
							else
							{
								G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jump.mp3");
							}
						}

						return EVASION_OTHER;
					}
				}
			}
		}
	}

	return EVASION_NONE;
}

int Jedi_ReCalcParryTime(const gentity_t* self, const evasionType_t evasion_type)
{
	if (!self->client)
	{
		return 0;
	}
	if ((self->s.number < MAX_CLIENTS))
	{
		//player blocks how he wants
	}
	else if (self->NPC)
	{
		int base_time = 0;

		if (evasion_type == EVASION_DODGE)
		{
			base_time = self->client->ps.torsoTimer;
		}
		else if (evasion_type == EVASION_CARTWHEEL)
		{
			base_time = self->client->ps.torsoTimer;
		}
		else if (self->client->ps.saberInFlight)
		{
			base_time = Q_irand(1, 3) * 50;
		}
		else
		{
			if (qtrue)
			{
				switch (g_npcspskill.integer)
				{
				case 0:
					base_time = 400;
					break;
				case 1:
					base_time = 200;
					break;
				case 2:
				default:
					base_time = 100;
					break;
				}
			}

			if (g_saberAIDefend.integer)
			{// g_saberAIDefend: re-think the parry in 1 - 2 times the skill base (100 - 200 ms at the hardest) instead of
			 // +400 - 800 ms, so the NPC can meet a fast chain of swings and the attacker's fatigue does the work (2026-11-09)
				base_time += Q_irand(0, base_time);
			}
			else
			{
				base_time += 400 * Q_irand(1, 2);
			}

			if (evasion_type == EVASION_DUCK || evasion_type == EVASION_DUCK_PARRY)
			{
				base_time += 250; //300;//100;
			}
			else if (evasion_type == EVASION_JUMP || evasion_type == EVASION_JUMP_PARRY)
			{
				base_time += 400; //500;//50;
			}
			else if (evasion_type == EVASION_OTHER)
			{
				base_time += 50; //100;
			}
			else if (evasion_type == EVASION_FJUMP)
			{
				base_time += 300; //400;//100;
			}
		}

		return base_time;
	}
	return 0;
}

static qboolean Jedi_SaberBusy(const gentity_t* self)
{
	if (self->client->ps.torsoTimer > 300
		&& (PM_SaberInAttack(self->client->ps.saberMove) && self->client->ps.fd.saberAnimLevel == SS_STRONG
			|| PM_SpinningSaberAnim(self->client->ps.torsoAnim)
			|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
			|| PM_SaberInBrokenParry(self->client->ps.saberMove)
			|| PM_FlippingAnim(self->client->ps.torsoAnim)
			|| PM_RollingAnim(self->client->ps.torsoAnim)))
	{
		//my saber is not in a parrying position
		return qtrue;
	}
	return qfalse;
}

static qboolean Jedi_InNoAIAnim(const gentity_t* self)
{
	if (!self || !self->client)
	{
		//wtf???
		return qtrue;
	}

	if (NPCS.NPCInfo->rank >= RANK_COMMANDER)
	{
		//boss-level guys can multitask, the rest need to chill out during special moves
		return qfalse;
	}

	if (PM_KickingAnim(NPCS.NPC->client->ps.legsAnim)
		|| BG_StabDownAnim(NPCS.NPC->client->ps.legsAnim)
		|| PM_InAirKickingAnim(NPCS.NPC->client->ps.legsAnim)
		|| PM_InRollIgnoreTimer(&NPCS.NPC->client->ps)
		|| PM_SaberInKata((saberMoveName_t)(NPCS.NPC->client->ps.saberMove))
		|| PM_SuperBreakWinAnim(NPCS.NPC->client->ps.torsoAnim)
		|| PM_SuperBreakLoseAnim(NPCS.NPC->client->ps.torsoAnim))
	{
		return qtrue;
	}

	switch (self->client->ps.legsAnim)
	{
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FLIP_F:
	case BOTH_FLIP_B:
	case BOTH_FLIP_L:
	case BOTH_FLIP_R:
	case BOTH_DODGE_FL:
	case BOTH_DODGE_FR:
	case BOTH_DODGE_BL:
	case BOTH_DODGE_BR:
	case BOTH_DODGE_L:
	case BOTH_DODGE_R:
	case BOTH_DODGE_HOLD_FL:
	case BOTH_DODGE_HOLD_FR:
	case BOTH_DODGE_HOLD_BL:
	case BOTH_DODGE_HOLD_BR:
	case BOTH_DODGE_HOLD_L:
	case BOTH_DODGE_HOLD_R:
	case BOTH_FORCEWALLRUNFLIP_START:
	case BOTH_JUMPATTACK6:
	case BOTH_JUMPATTACK7:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_ROLL_STAB:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK6_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SLAP_R:
	case BOTH_SLAP_L:
	case BOTH_DASH_L:
	case BOTH_DASH_R:
	case BOTH_SMACK_R:
	case BOTH_SMACK_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void Jedi_CheckJumpEvasionSafety(usercmd_t* cmd, const evasionType_t evasion_type)
{
	if (evasion_type != EVASION_OTHER //not a FlipEvasion, which does it's own safety checks
		&& NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		//on terra firma right now
		if (NPCS.NPC->client->ps.velocity[2] > 0
			|| NPCS.NPC->client->ps.fd.forceJumpCharge
			|| cmd->upmove > 0)
		{
			//going to jump
			if (!NAV_MoveDirSafe(NPCS.NPC, cmd, NPCS.NPC->client->ps.speed * 10.0f))
			{
				//we can't jump in the dir we're pushing in
				//cancel the evasion
				NPCS.NPC->client->ps.velocity[2] = NPCS.NPC->client->ps.fd.forceJumpCharge = 0;
				cmd->upmove = 0;
				if (d_JediAI.integer || d_combatinfo.integer || g_DebugSaberCombat.integer)
				{
					Com_Printf(S_COLOR_RED"jump not safe, cancelling!");
				}
			}
			else if (NPCS.NPC->client->ps.velocity[0] || NPCS.NPC->client->ps.velocity[1])
			{
				//sliding
				vec3_t jump_dir = { 0 };
				const float jump_dist = VectorNormalize2(NPCS.NPC->client->ps.velocity, jump_dir);
				if (!NAV_DirSafe(NPCS.NPC, jump_dir, jump_dist))
				{
					//this jump combined with our momentum would send us into a do not enter brush, so cancel it
					//cancel the evasion
					NPCS.NPC->client->ps.velocity[2] = NPCS.NPC->client->ps.fd.forceJumpCharge = 0;
					cmd->upmove = 0;
					if (d_JediAI.integer || d_combatinfo.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf(S_COLOR_RED"jump not safe, cancelling!\n");
					}
				}
			}
			if (d_JediAI.integer || d_combatinfo.integer || g_DebugSaberCombat.integer)
			{
				Com_Printf(S_COLOR_GREEN"jump checked, is safe\n");
			}
		}
	}
}

evasionType_t jedi_saber_block_go(gentity_t* self, usercmd_t* cmd, vec3_t p_hitloc, vec3_t phit_dir,
	const gentity_t* incoming,
	const float dist) //dist = 0.0f
{
	vec3_t hitloc = { 0 }, hitdir = { 0 }, diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	int duck_chance = 0;
	int dodge_anim = -1;
	qboolean saber_busy = qfalse;
	evasionType_t evasion_type = EVASION_NONE;

	if (!self || !self->client)
	{
		return EVASION_NONE;
	}

	if (PM_LockedAnim(self->client->ps.torsoAnim)
		&& self->client->ps.torsoTimer)
	{
		//Never interrupt these...
		return EVASION_NONE;
	}
	if (PM_InSpecialJump(self->client->ps.legsAnim)
		&& PM_SaberInSpecialAttack(self->client->ps.torsoAnim))
	{
		return EVASION_NONE;
	}

	if (Jedi_InNoAIAnim(self))
	{
		return EVASION_NONE;
	}

	if (!incoming)
	{
		VectorCopy(p_hitloc, hitloc);
		VectorCopy(phit_dir, hitdir);

		if (self->client->ps.saberInFlight)
		{
			//DOH!  do non-saber evasion!
			saber_busy = qtrue;
		}
		else
		{
			saber_busy = Jedi_SaberBusy(self);
		}
	}
	else
	{
		if (incoming->s.weapon == WP_SABER)
		{
			//flying lightsaber, face it!
		}
		VectorCopy(incoming->r.currentOrigin, hitloc);
		VectorNormalize2(incoming->s.pos.trDelta, hitdir);
	}

	VectorSubtract(hitloc, self->client->renderInfo.eyePoint, diff);
	diff[2] = 0;
	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, NULL, right, NULL);

	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - self->client->renderInfo.eyePoint[2];

	qboolean do_dodge = qfalse;
	qboolean always_dodge_or_roll = qfalse;
	qboolean npc_can_dodge = qfalse;

	if (self->client->NPC_class == CLASS_BOBAFETT
		|| self->client->NPC_class == CLASS_MANDO)
	{
		return EVASION_NONE;
	}
	else
	{
		if ((self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER))
		{
			saber_busy = qtrue;
			always_dodge_or_roll = qtrue;
		}

		//see if we can dodge if need-be
		if (((dist > 16 && (Q_irand(0, 2) || saber_busy))
			|| self->client->ps.saberInFlight
			|| !(!self->client->ps.saberHolstered)
			|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)))
		{
			//either it will miss by a bit (and 25% chance) OR our saber is not in-hand OR saber is off

			if (self->NPC && (self->NPC->rank == RANK_CREWMAN || self->NPC->rank >= RANK_LT_JG))
			{
				//acrobat or fencer or above
				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && //on the ground
					!(self->client->ps.pm_flags & PMF_DUCKED) && cmd->upmove >= 0 && TIMER_Done(self, "duck")
					//not ducking
					&& !PM_InRoll(&self->client->ps) //not rolling
					&& !PM_InKnockDown(&self->client->ps) //not knocked down
					&& (self->client->ps.saberInFlight
						|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
						|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
						|| (!PM_SaberInAttack(self->client->ps.saberMove) //not attacking
							&& !PM_SaberInStart(self->client->ps.saberMove) //not starting an attack
							&& !PM_SpinningSaberAnim(self->client->ps.torsoAnim) //not in a saber spin
							&& !PM_SaberInSpecialAttack(self->client->ps.torsoAnim)))) //not in a special attack
				{
					//need to check all these because it overrides both torso and legs with the dodge
					do_dodge = qtrue;
				}
			}
		}
	}

	if ((self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
		|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
		|| self->client->NPC_class == CLASS_BOBAFETT
		|| self->client->NPC_class == CLASS_MANDO
		|| (self->s.weapon == WP_SABER && !(!self->client->ps.saberHolstered))
		|| (self->s.weapon == WP_SABER && self->client->ps.saberInFlight))
	{
		npc_can_dodge = qtrue;
	}

	// ============================
	// SECTION 2 — Upper-Tier Evasion Logic (Enhanced Blocking Version)
	// ============================

	qboolean do_roll = qfalse;

	// Reduce roll frequency dramatically
	if ((self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO //boba fett
		|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER) //non-saber reborn (cultist)
		|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER))
		&& !Q_irand(0, 5))
	{
		do_roll = qtrue;
	}

	// Cinematic + aggressive: bias away from dodge unless truly needed
	/*if (Jedi_ShouldDodge(self, saber_busy))
	{
		do_dodge = qtrue;
	}*/

	// Figure out what quadrant the block was in.
	if (d_JediAI.integer || g_DebugSaberCombat.integer)
	{
		Com_Printf("(%d) evading attack from height %4.2f, zdiff: %4.2f, rightdot: %4.2f\n", level.time,
			hitloc[2] - self->r.absmin[2], zdiff, rightdot);
	}

	if (zdiff >= -5)
	{
		if (incoming || !saber_busy || always_dodge_or_roll)
		{
			// ============================
			// RIGHT-SIDE ATTACK
			// ============================
			if (rightdot > 12 || (rightdot > 3 && zdiff < 5)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// Prefer blocking over dodging
				if (self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;
				}
				else
				{
					// Saber is in flight ? try dash evasion
					if (self->client->ps.saberInFlight)
					{
						if (wp_saber_Off_Dash_Evasion(self, hitloc))
						{
							evasion_type = EVASION_DASH;
							return EVASION_DASH;
						}
					}

					// fallback dodge only if absolutely needed
					if (do_dodge && Q_irand(0, 3) && npc_can_dodge)
					{
						dodge_anim = BOTH_DODGE_L;
						evasion_type = EVASION_DODGE;
					}
				}

				// small duck chance preserved
				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !NPC_IsOversized(self))
				{
					if (zdiff > 5)
					{
						TIMER_Start(self, "duck", Q_irand(500, 1500));
						evasion_type = EVASION_DUCK_PARRY;
					}
					else
					{
						duck_chance = 4; // slightly reduced
					}
				}

				if (d_JediAI.integer || g_DebugSaberCombat.integer)
				{
					Com_Printf("UR block\n");
				}
			}

			// ============================
			// LEFT-SIDE ATTACK
			// ============================
			else if (rightdot < -12 || (rightdot < -3 && zdiff < 5)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// Prefer blocking
				if (self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;
				}
				else
				{
					// Saber is in flight ? try dash evasion
					if (self->client->ps.saberInFlight)
					{
						if (wp_saber_Off_Dash_Evasion(self, hitloc))
						{
							evasion_type = EVASION_DASH;
							return EVASION_DASH;
						}
					}

					if (do_dodge && Q_irand(0, 3) && npc_can_dodge)
					{
						dodge_anim = BOTH_DODGE_R;
						evasion_type = EVASION_DODGE;
					}
				}

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !NPC_IsOversized(self))
				{
					if (zdiff > 5)
					{
						TIMER_Start(self, "duck", Q_irand(500, 1500));
						evasion_type = EVASION_DUCK_PARRY;
					}
					else
					{
						duck_chance = 4;
					}
				}

				if (d_JediAI.integer || g_DebugSaberCombat.integer)
				{
					Com_Printf("UL block\n");
				}
			}

			// ============================
			// FRONT / OVERHEAD ATTACK
			// ============================
			else
			{
				// Strong preference for parry
				if (self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;
				}
				else
				{
					// Saber is in flight ? try dash evasion
					if (self->client->ps.saberInFlight)
					{
						if (wp_saber_Off_Dash_Evasion(self, hitloc))
						{
							evasion_type = EVASION_DASH;
							return EVASION_DASH;
						}
					}

					// fallback roll (20% chance)
					if (NPCS.NPCInfo->stats.evasion >= 3 && Q_irand(0, 4) == 0)
					{
						dodge_anim = BOTH_ROLL_B;
						self->client->pers.cmd.forwardmove = -127;
						G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
						evasion_type = EVASION_DODGE;
					}
				}

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					duck_chance = 3; // reduced
				}

				if (d_JediAI.integer || g_DebugSaberCombat.integer)
				{
					Com_Printf("TOP block\n");
				}
			}
		}
	}
	// ============================
	// SECTION 3 — Mid-Tier Evasion Logic (Cinematic Jedi Master)
	// ============================

	else if (zdiff > -22)
	{
		// --------------------------------
		// Slightly low attack ? possible duck
		// --------------------------------
		if (zdiff < -10)
		{
			if (!NPC_IsOversized(self))
			{
				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					TIMER_Start(self, "duck", Q_irand(500, 1500));
					evasion_type = EVASION_DUCK;

					if (d_JediAI.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf("[BLOCK] Mid Low Duck\n");
					}
				}
			}
		}

		// --------------------------------
		// Determine dodge allowance based on skill level
		// --------------------------------
		int mode = g_npcspskill.integer;
		qboolean allowDodge = qtrue;

		switch (mode)
		{
		case 0: // vanilla
			allowDodge = (Q_irand(0, 10) == 0) ? qtrue : qfalse;  // ~9% chance to dodge
			break;

		case 1: // strong blocker
			allowDodge = (Q_irand(0, 4) == 0) ? qtrue : qfalse;   // 20% chance to dodge
			break;

		case 2: // Jedi Master
			allowDodge = qtrue;
			break;
		}

		// --------------------------------
		// Can we dodge or parry?
		// --------------------------------
		if (incoming || !saber_busy || always_dodge_or_roll)
		{
			// ============================
		 // MID — RIGHT-SIDE ATTACK
		 // ============================
			if (rightdot > 8 || (rightdot > 3 && zdiff < -11)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// 1. Prefer parry
				if (self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf("[BLOCK] Mid Right Parry\n");
					}
				}
				// 2. Saber in flight ? dash immediately
				else if (self->client->ps.saberInFlight)
				{
					if (wp_saber_Off_Dash_Evasion(self, hitloc))
					{
						evasion_type = EVASION_DASH;
						return EVASION_DASH;
					}
				}
				// 3. Dodge
				else if (do_dodge && allowDodge && npc_can_dodge)
				{
					dodge_anim = BOTH_DODGE_L;
					evasion_type = EVASION_DODGE;

					if (d_JediAI.integer)
					{
						Com_Printf("[DODGE] Mid Right Emergency Dodge Left\n");
					}
				}
				// 4. Roll
				else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
				{
					dodge_anim = BOTH_ROLL_L;
					self->client->pers.cmd.rightmove = -127;
					G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
					evasion_type = EVASION_DODGE;

					if (d_JediAI.integer)
					{
						Com_Printf("[ROLL] Mid Right Emergency Roll Left\n");
					}
				}
			}

			// ============================
			// MID — LEFT-SIDE ATTACK
			// ============================
			else if (rightdot < -8 || (rightdot < -3 && zdiff < -11)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf("[BLOCK] Mid Left Parry\n");
					}
				}
				// 2. Saber in flight ? dash immediately
				else if (self->client->ps.saberInFlight)
				{
					if (wp_saber_Off_Dash_Evasion(self, hitloc))
					{
						evasion_type = EVASION_DASH;
						return EVASION_DASH;
					}
				}
				else if (do_dodge && allowDodge && npc_can_dodge)
				{
					dodge_anim = BOTH_DODGE_R;
					evasion_type = EVASION_DODGE;

					if (d_JediAI.integer)
					{
						Com_Printf("[DODGE] Mid Left Emergency Dodge Right\n");
					}
				}
				else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
				{
					dodge_anim = BOTH_ROLL_R;
					self->client->pers.cmd.rightmove = 127;
					G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
					evasion_type = EVASION_DODGE;

					if (d_JediAI.integer)
					{
						Com_Printf("[ROLL] Mid Left Emergency Roll Right\n");
					}
				}
			}

			// ============================
			// MID — FRONT / OVERHEAD ATTACK
			// ============================
			else
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf("[BLOCK] Mid Front Parry\n");
					}
				}
				// 2. Saber in flight ? dash immediately
				else if (self->client->ps.saberInFlight)
				{
					if (wp_saber_Off_Dash_Evasion(self, hitloc))
					{
						evasion_type = EVASION_DASH;
						return EVASION_DASH;
					}
				}
				else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
				{
					dodge_anim = BOTH_ROLL_B;
					self->client->pers.cmd.forwardmove = -127;
					G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
					evasion_type = EVASION_DODGE;

					if (d_JediAI.integer)
					{
						Com_Printf("[ROLL] Mid Front Emergency Roll Back\n");
					}
				}
			}
		}
	}// ============================
	 // SECTION 4 — Low / Very-Low Evasion Logic (Cinematic Jedi Master)
	 // ============================

	else
	{
		// --------------------------------
		// Determine dodge allowance based on skill level
		// --------------------------------
		int mode = g_npcspskill.integer;
		qboolean allowDodge = qtrue;

		switch (mode)
		{
		case 0: // vanilla
			allowDodge = (Q_irand(0, 10) == 0) ? qtrue : qfalse; // ~9% chance to dodge
			break;

		case 1: // strong blocker
			allowDodge = (Q_irand(0, 4) == 0) ? qtrue : qfalse;   // 20% chance to dodge
			break;

		case 2: // Jedi Master
			allowDodge = qtrue;
			break;
		}

		// --------------------------------
		// Very low attacks or saber busy ? jump or parry
		// --------------------------------
		if (saber_busy || (zdiff < -36 && (zdiff < -44 || !Q_irand(0, 2))))
		{
			// If airborne ? duck to lift legs
			if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				TIMER_Start(self, "duck", Q_irand(500, 1500));
				evasion_type = EVASION_DUCK;

				if ((incoming && self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
					&& !self->client->ps.saberInFlight)
					|| !saber_busy)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_DUCK_PARRY;

					if (d_JediAI.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf("[BLOCK] Low Air Duck-Parry\n");
					}
				}
			}
			else
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf("[BLOCK] Low Parry\n");
					}
				}
				else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
				{
					// Emergency roll if saber cannot block
					if (rightdot > 0)
					{
						dodge_anim = BOTH_ROLL_L;
						self->client->pers.cmd.rightmove = -127;
						G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
						evasion_type = EVASION_DODGE;

						if (d_JediAI.integer)
						{
							Com_Printf("[ROLL] Low Emergency Roll Left\n");
						}
					}
					else
					{
						dodge_anim = BOTH_ROLL_R;
						self->client->pers.cmd.rightmove = 127;
						G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
						evasion_type = EVASION_DODGE;

						if (d_JediAI.integer)
						{
							Com_Printf("[ROLL] Low Emergency Roll Right\n");
						}
					}
				}

				// Flip evasions (rare cinematic flips)
				if ((evasion_type = Jedi_CheckFlipEvasions(self, rightdot)) != EVASION_NONE)
				{
					if (d_JediAI.integer)
					{
						Com_Printf("[DODGE] Low Flip Evasion\n");
					}
				}
				else if ((incoming && self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
					&& !self->client->ps.saberInFlight)
					|| !saber_busy)
				{
					// fallback parry
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (d_JediAI.integer || g_DebugSaberCombat.integer)
					{
						if (rightdot >= 0)
						{
							Com_Printf("[BLOCK] Low Right Parry\n");
						}
						else
						{
							Com_Printf("[BLOCK] Low Left Parry\n");
						}
					}
				}
				else
				{
					// fallback roll if saber cannot block
					if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
					{
						if (rightdot > 0)
						{
							dodge_anim = BOTH_ROLL_L;
							self->client->pers.cmd.rightmove = -127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (d_JediAI.integer)
							{
								Com_Printf("[ROLL] Low Fallback Roll Left\n");
							}
						}
						else
						{
							dodge_anim = BOTH_ROLL_R;
							self->client->pers.cmd.rightmove = 127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (d_JediAI.integer)
							{
								Com_Printf("[ROLL] Low Fallback Roll Right\n");
							}
						}
					}
				}
			}
		}
		else
		{
			// --------------------------------
			// Normal low parry (preferred)
			// --------------------------------
			if ((incoming && self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
				&& !self->client->ps.saberInFlight)
				|| !saber_busy)
			{
				wp_saber_block_check_random(self, hitloc);
				evasion_type = EVASION_PARRY;

				if (d_JediAI.integer || g_DebugSaberCombat.integer)
				{
					if (rightdot >= 0)
					{
						Com_Printf("[BLOCK] Low Right Parry\n");
					}
					else
					{
						Com_Printf("[BLOCK] Low Left Parry\n");
					}
				}

				// Thrown saber case
				if (incoming && incoming->s.weapon == WP_SABER)
				{
					if (self->s.weapon == WP_SABER && (!self->client->ps.saberHolstered)
						&& !self->client->ps.saberInFlight)
					{
						wp_saber_block_check_random(self, hitloc);
						evasion_type = EVASION_PARRY;

						if (d_JediAI.integer)
						{
							Com_Printf("[BLOCK] Low Thrown Saber Parry\n");
						}
					}
					else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
					{
						if (rightdot > 0)
						{
							dodge_anim = BOTH_ROLL_L;
							self->client->pers.cmd.rightmove = -127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (d_JediAI.integer)
							{
								Com_Printf("[ROLL] Low Thrown Saber Roll Left\n");
							}
						}
						else
						{
							dodge_anim = BOTH_ROLL_R;
							self->client->pers.cmd.rightmove = 127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (d_JediAI.integer)
							{
								Com_Printf("[ROLL] Low Thrown Saber Roll Right\n");
							}
						}
					}
				}
			}
		}
	}

	// ============================
	// SECTION 5 — Finalization & Post-Evasion Handling
	// ============================

	if (evasion_type == EVASION_NONE)
	{
		return EVASION_NONE;
	}

	// ======================================================================
	// see if it's okay to jump
	// ======================================================================
	Jedi_CheckJumpEvasionSafety(cmd, evasion_type);

	// ======================================================================
	// stop taunting / gripping / draining
	// ======================================================================
	TIMER_Set(self, "taunting", 0);

	// stop gripping
	TIMER_Set(self, "grasping", -level.time);
	WP_ForcePowerStop(self, FP_GRASP);

	TIMER_Set(self, "gripping", -level.time);
	WP_ForcePowerStop(self, FP_GRIP);

	// stop draining
	TIMER_Set(self, "draining", -level.time);
	WP_ForcePowerStop(self, FP_DRAIN);

	// ======================================================================
	// dodge animation handling
	// ======================================================================
	if (dodge_anim != -1)
	{
		// dodged
		evasion_type = EVASION_DODGE;

		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		self->client->ps.weaponTime = self->client->ps.torsoTimer;

		// force them to stop moving in this case
		self->client->ps.pm_time = self->client->ps.torsoTimer;

		// dodged, not block
		self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	}
	else
	{
		// ==================================================================
		// duck chance
		// ==================================================================
		if (duck_chance)
		{
			if (!Q_irand(0, duck_chance))
			{
				TIMER_Start(self, "duck", Q_irand(500, 1500));

				if (evasion_type == EVASION_PARRY)
				{
					evasion_type = EVASION_DUCK_PARRY;
				}
				else
				{
					evasion_type = EVASION_DUCK;
				}
			}
		}

		// ==================================================================
		// incoming projectile / saber block timing
		// ==================================================================
		if (incoming)
		{
			self->client->ps.saberBlocked =
				WP_MissileBlockForBlock(self->client->ps.saberBlocked);

			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}

	// ======================================================================
	// recalc parry timing
	// ======================================================================
	const int parry_re_calc_time = Jedi_ReCalcParryTime(self, evasion_type);

	if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE]
		< level.time + parry_re_calc_time)
	{
		self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] =
			level.time + parry_re_calc_time;
	}

	return evasion_type;
}

static evasionType_t Jedi_CheckEvadeSpecialAttacks(void)
{
	if (!NPCS.NPC
		|| !NPCS.NPC->client)
	{
		return EVASION_NONE;
	}

	if (!NPCS.NPC->enemy
		|| NPCS.NPC->enemy->health <= 0
		|| !NPCS.NPC->enemy->client)
	{
		//don't keep blocking him once he's dead (or if not a client)
		return EVASION_NONE;
	}

	if (NPCS.NPC->enemy->s.number >= MAX_CLIENTS)
	{
		//only do these against player
		return EVASION_NONE;
	}

	if (NPCS.NPC->health <= 10)
	{
		//only do these against player
		return EVASION_NONE;
	}

	if (!TIMER_Done(NPCS.NPC, "specialEvasion"))
	{
		//still evading from last time
		return EVASION_NONE;
	}

	if ((NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6 || NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6_GRIEV)
		|| NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK7
		|| NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACKGRIEVOUS)
	{
		//back away from these
		if (NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER
			|| NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER
			|| NPCS.NPC->client->NPC_class == CLASS_ALORA
			|| Q_irand(0, NPCS.NPCInfo->rank) > RANK_LT_JG)
		{
			//see if we should back off
			if (InFront(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->enemy->r.currentAngles, 0.0f))
			{
				//facing me
				float min_safe_dist_sq = NPCS.NPC->r.maxs[0] * 1.5f + NPCS.NPC->enemy->r.maxs[0] * 1.5f + NPCS.NPC->enemy->client->saber[0].blade[0].length + 24.0f;
				min_safe_dist_sq *= min_safe_dist_sq;
				if (DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) < min_safe_dist_sq)
				{
					//back off!
					Jedi_StartBackOff();
					return EVASION_OTHER;
				}
			}
		}
	}
	else
	{
		//check some other attacks?
		//check roll-stab
		if (NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_STAB
			|| (NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F
				|| NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F1 ||
				NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F2) && (NPCS.NPC->enemy->client->pers.cmd.buttons &
					BUTTON_ATTACK || NPCS.NPC->enemy->client->ps.pm_flags & PMF_ATTACK_HELD))
		{
			//either already in a roll-stab or may go into one
			if (NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER
				|| NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER
				|| NPCS.NPC->client->NPC_class == CLASS_ALORA
				|| Q_irand(-3, NPCS.NPCInfo->rank) > RANK_LT_JG)
			{
				//see if we should evade
				vec3_t yawOnlyAngles = { 0, NPCS.NPC->enemy->r.currentAngles[YAW], 0 };
				if (InFront(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin, yawOnlyAngles, 0.25f))
				{
					//facing me
					float min_safe_dist_sq = NPCS.NPC->r.maxs[0] * 1.5f + NPCS.NPC->enemy->r.maxs[0] * 1.5f + NPCS.NPC->enemy->client->saber[0].blade[0].length + 24.0f;
					min_safe_dist_sq *= min_safe_dist_sq;
					const float dist_sq = DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);
					if (dist_sq < min_safe_dist_sq)
					{
						//evade!
						qboolean do_jump = (qboolean)(NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_STAB ||
							dist_sq
							< 3000.0f); //not much time left, just jump!
						if (NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS
							|| !do_jump)
						{
							//roll?
							vec3_t enemy_right = { 0 }, dir2_me = { 0 };

							AngleVectors(yawOnlyAngles, NULL, enemy_right, NULL);
							VectorSubtract(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin, dir2_me);
							VectorNormalize(dir2_me);
							const float dot = DotProduct(enemy_right, dir2_me);

							NPCS.ucmd.forwardmove = 0;
							TIMER_Start(NPCS.NPC, "duck", Q_irand(500, 1500));
							NPCS.ucmd.upmove = -127;
							//NOTE: this *assumes* I'm facing him!
							if (dot > 0)
							{
								//I'm to his right
								if (!NPC_MoveDirClear(0, -127, qfalse))
								{
									//fuck, jump instead
									do_jump = qtrue;
								}
								else
								{
									TIMER_Start(NPCS.NPC, "strafeLeft", Q_irand(500, 1500));
									TIMER_Set(NPCS.NPC, "strafeRight", 0);
									NPCS.ucmd.rightmove = -127;
									if (d_JediAI.integer || d_combatinfo.integer)
									{
										Com_Printf("%s rolling left from roll-stab!\n", NPCS.NPC->NPC_type);
									}
									if (NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
									{
										//fuck it, just force it
										NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_ROLL_L,
											SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										G_AddEvent(NPCS.NPC, EV_ROLL, 0);
										NPCS.NPC->client->ps.saberMove = LS_NONE;
									}
								}
							}
							else
							{
								//I'm to his left
								if (!NPC_MoveDirClear(0, 127, qfalse))
								{
									//fuck, jump instead
									do_jump = qtrue;
								}
								else
								{
									TIMER_Start(NPCS.NPC, "strafeRight", Q_irand(500, 1500));
									TIMER_Set(NPCS.NPC, "strafeLeft", 0);
									NPCS.ucmd.rightmove = 127;
									if (d_JediAI.integer || d_combatinfo.integer)
									{
										Com_Printf("%s rolling right from roll-stab!\n", NPCS.NPC->NPC_type);
									}
									if (NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
									{
										//fuck it, just force it
										NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_ROLL_R,
											SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										G_AddEvent(NPCS.NPC, EV_ROLL, 0);
										NPCS.NPC->client->ps.saberMove = LS_NONE;
									}
								}
							}
							if (!do_jump)
							{
								TIMER_Set(NPCS.NPC, "specialEvasion", 3000);
								return EVASION_DUCK;
							}
						}
						//didn't roll, do jump
						if (NPCS.NPC->s.weapon != WP_SABER
							|| NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER
							|| NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER
							|| NPCS.NPC->client->NPC_class == CLASS_ALORA
							|| Q_irand(-3, NPCS.NPCInfo->rank) > RANK_CREWMAN)
						{
							//superjump
							NPCS.NPC->client->ps.fd.forceJumpCharge = 320; //FIXME: calc this intelligently
							if (Q_irand(0, 2))
							{
								//make it a backflip
								NPCS.ucmd.forwardmove = -127;
								TIMER_Set(NPCS.NPC, "roamTime", -level.time);
								TIMER_Set(NPCS.NPC, "strafeLeft", -level.time);
								TIMER_Set(NPCS.NPC, "strafeRight", -level.time);
								TIMER_Set(NPCS.NPC, "walking", -level.time);
								TIMER_Set(NPCS.NPC, "moveforward", -level.time);
								TIMER_Set(NPCS.NPC, "movenone", -level.time);
								TIMER_Set(NPCS.NPC, "moveright", -level.time);
								TIMER_Set(NPCS.NPC, "moveleft", -level.time);
								TIMER_Set(NPCS.NPC, "movecenter", -level.time);
								TIMER_Set(NPCS.NPC, "moveback", Q_irand(500, 1000));
								if (d_JediAI.integer || d_combatinfo.integer)
								{
									Com_Printf("%s backflipping from roll-stab!\n", NPCS.NPC->NPC_type);
								}
							}
							else
							{
								if (d_JediAI.integer || d_combatinfo.integer)
								{
									Com_Printf("%s force-jumping over roll-stab!\n", NPCS.NPC->NPC_type);
								}
							}
							TIMER_Set(NPCS.NPC, "specialEvasion", 3000);
							return EVASION_FJUMP;
						}
						//normal jump
						NPCS.ucmd.upmove = 127;
						if (d_JediAI.integer || d_combatinfo.integer)
						{
							Com_Printf("%s jumping over roll-stab!\n", NPCS.NPC->NPC_type);
						}
						TIMER_Set(NPCS.NPC, "specialEvasion", 2000);
						return EVASION_JUMP;
					}
				}
			}
		}
	}
	return EVASION_NONE;
}

static qboolean Jedi_SaberBlock(void)
{
	vec3_t hitloc = { 0 }, saber_tip_old = { 0 }, saber_tip = { 0 }, top = { 0 }, bottom = { 0 }, axis_point = { 0 }, saber_point = { 0 }, dir = { 0 };
	vec3_t point_dir = { 0 }, base_dir = { 0 }, tip_dir = { 0 };
	const vec3_t saber_maxs = { 4, 4, 4 };
	const vec3_t saber_mins = { -4, -4, -4 };
	float base_dir_perc = 0.0f;
	float dist = 0.0f, best_dist = Q3_INFINITE;
	int closest_saber_num = 0, closest_blade_num = 0;

	if (!TIMER_Done(NPCS.NPC, "parryReCalcTime"))
	{
		//can't do our own re-think of which parry to use yet
		return qfalse;
	}

	if (NPCS.NPC->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] > level.time)
	{
		//can't move the saber to another position yet
		return qfalse;
	}

	if (NPCS.NPC->enemy->health <= 0 || !NPCS.NPC->enemy->client)
	{
		//don't keep blocking him once he's dead (or if not a client)
		return qfalse;
	}

	for (int saber_num = 0; saber_num < MAX_SABERS; saber_num++)
	{
		for (int bladeNum = 0; bladeNum < NPCS.NPC->enemy->client->saber[saber_num].numBlades; bladeNum++)
		{
			if (NPCS.NPC->enemy->client->saber[saber_num].type != SABER_NONE
				&& NPCS.NPC->enemy->client->saber[saber_num].blade[bladeNum].length > 0)
			{
				//valid saber and this blade is on
				VectorMA(NPCS.NPC->enemy->client->saber[saber_num].blade[bladeNum].muzzlePointOld,
					NPCS.NPC->enemy->client->saber[saber_num].blade[bladeNum].length,
					NPCS.NPC->enemy->client->saber[saber_num].blade[bladeNum].muzzleDirOld, saber_tip_old);
				VectorMA(NPCS.NPC->enemy->client->saber[saber_num].blade[bladeNum].muzzlePoint,
					NPCS.NPC->enemy->client->saber[saber_num].blade[bladeNum].length,
					NPCS.NPC->enemy->client->saber[saber_num].blade[bladeNum].muzzleDir, saber_tip);

				VectorCopy(NPCS.NPC->r.currentOrigin, top);
				top[2] = NPCS.NPC->r.absmax[2];
				VectorCopy(NPCS.NPC->r.currentOrigin, bottom);
				bottom[2] = NPCS.NPC->r.absmin[2];

				dist = ShortestLineSegBewteen2LineSegs(
					NPCS.NPC->enemy->client->saber[saber_num].blade[bladeNum].muzzlePoint, saber_tip, bottom, top,
					saber_point, axis_point);
				if (dist < best_dist)
				{
					best_dist = dist;
					closest_saber_num = saber_num;
					closest_blade_num = bladeNum;
				}
			}
		}
	}

	if (best_dist > NPCS.NPC->r.maxs[0] * 5)
	{
		if (d_JediAI.integer || d_combatinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_RED"enemy saber dist: %4.2f\n", best_dist);
		}
		TIMER_Set(NPCS.NPC, "parryTime", -1);
		return qfalse;
	}

	dist = best_dist;

	if (d_JediAI.integer || d_combatinfo.integer || g_DebugSaberCombat.integer)
	{
		Com_Printf(S_COLOR_GREEN"enemy saber dist: %4.2f\n", dist);
	}

	//now use the closest blade for my evasion check
	VectorMA(NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzlePointOld,
		NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].length,
		NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzleDirOld, saber_tip_old);
	VectorMA(NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].length,
		NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzleDir, saber_tip);

	VectorCopy(NPCS.NPC->r.currentOrigin, top);
	top[2] = NPCS.NPC->r.absmax[2];
	VectorCopy(NPCS.NPC->r.currentOrigin, bottom);
	bottom[2] = NPCS.NPC->r.absmin[2];

	dist = ShortestLineSegBewteen2LineSegs(
		NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzlePoint, saber_tip, bottom, top,
		saber_point, axis_point);
	VectorSubtract(saber_point, NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		point_dir);
	const float point_dist = VectorLength(point_dir);

	if (NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].length <= 0)
	{
		base_dir_perc = 0.5f;
	}
	else
	{
		base_dir_perc = point_dist / NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].length;
	}
	VectorSubtract(NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzlePointOld, base_dir);
	VectorSubtract(saber_tip, saber_tip_old, tip_dir);
	VectorScale(base_dir, base_dir_perc, base_dir);
	VectorMA(base_dir, 1.0f - base_dir_perc, tip_dir, dir);
	VectorMA(saber_point, 200, dir, hitloc);

	//get the actual point of impact
	trace_t tr = { 0 };

	trap->Trace(&tr, saber_point, saber_mins, saber_maxs, hitloc, NPCS.NPC->enemy->s.number, CONTENTS_BODY, qfalse, 0, 0);

	if (tr.allsolid || tr.startsolid || tr.fraction >= 1.0f)
	{
		vec3_t saber_hit_point = { 0 };
		//estimate
		vec3_t dir2_me = { 0 };
		VectorSubtract(axis_point, saber_point, dir2_me);
		dist = VectorNormalize(dir2_me);

		if (DotProduct(dir, dir2_me) < 0.2f)
		{
			//saber is not swinging in my direction
			TIMER_Set(NPCS.NPC, "parryTime", -1);
			return qfalse;
		}
		ShortestLineSegBewteen2LineSegs(saber_point, hitloc, bottom, top, saber_hit_point, hitloc);
	}
	else
	{
		VectorCopy(tr.endpos, hitloc);
	}

	evasionType_t evasion_type = EVASION_NONE;

	if ((evasion_type = jedi_saber_block_go(NPCS.NPC, &NPCS.ucmd, hitloc, dir, NULL, dist)) != EVASION_NONE)
	{
		if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT
			|| NPCS.NPC->client->NPC_class == CLASS_MANDO)
		{
			jedi_dodge_evasion(NPCS.NPC, NULL, &tr, HL_NONE);
		}
		else
		{
			//did some sort of evasion
			if (evasion_type != EVASION_DODGE)
			{
				//(not dodge)
				if (!NPCS.NPC->client->ps.saberInFlight)
				{
					//make sure saber is on
					WP_ActivateSaber(NPCS.NPC);
				}

				//debounce our parry recalc time
				const int parry_re_calc_time = Jedi_ReCalcParryTime(NPCS.NPC, evasion_type);

				TIMER_Set(NPCS.NPC, "parryReCalcTime", Q_irand(0, parry_re_calc_time));

				if (d_JediAI.integer)
				{
					Com_Printf("Keep parry choice until: %d\n", level.time + parry_re_calc_time);
				}

				//determine how long to hold this anim
				if (TIMER_Done(NPCS.NPC, "parryTime"))
				{
					if (g_npcspskill.integer >= 1)
					{
						TIMER_Set(NPCS.NPC, "parryTime", Q_irand(1, 2) * parry_re_calc_time);
					}
					else
					{
						if (NPCS.NPC->client->NPC_class == CLASS_TAVION
							|| NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER
							|| NPCS.NPC->client->NPC_class == CLASS_ALORA)
						{
							TIMER_Set(NPCS.NPC, "parryTime", Q_irand(parry_re_calc_time / 2, parry_re_calc_time * 1.5));
						}
						else
						{
							//others hold it longer
							TIMER_Set(NPCS.NPC, "parryTime", Q_irand(1, 2) * parry_re_calc_time);
						}
					}
				}
			}
			else
			{
				//dodged
				int dodge_time = NPCS.NPC->client->ps.torsoTimer;
				if (NPCS.NPCInfo->rank > RANK_LT_JG &&
					(NPCS.NPC->client->NPC_class != CLASS_DESANN &&
						NPCS.NPC->client->NPC_class != CLASS_VADER))
				{
					//higher-level guys can dodge faster
					dodge_time -= 200;
				}
				TIMER_Set(NPCS.NPC, "parryReCalcTime", dodge_time);
				TIMER_Set(NPCS.NPC, "parryTime", dodge_time);
			}
		}
	}
	if (evasion_type != EVASION_DUCK_PARRY
		&& evasion_type != EVASION_JUMP_PARRY
		&& evasion_type != EVASION_JUMP
		&& evasion_type != EVASION_DUCK
		&& evasion_type != EVASION_FJUMP
		&& WP_ForcePowerUsable(NPCS.NPC, FP_LEVITATION))
	{
		if (Jedi_CheckEvadeSpecialAttacks() != EVASION_NONE)
		{
			//got a new evasion!
			//see if it's okay to jump
			Jedi_CheckJumpEvasionSafety(&NPCS.ucmd, evasion_type);
		}
	}
	return qtrue;
}

static qboolean Jedi_EvasionRoll(gentity_t* ai_ent)
{
	if (!ai_ent->enemy->client)
	{
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}
	if (ai_ent->client->NPC_class == CLASS_STORMTROOPER)
	{
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}
	if (ai_ent->enemy->client
		&& ai_ent->enemy->s.weapon == WP_SABER
		&& ai_ent->enemy->client->ps.saberLockTime > level.time)
	{
		//don't try to block/evade an enemy who is in a saberLock
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}
	if (ai_ent->client->ps.saberEventFlags & SEF_LOCK_WON && ai_ent->enemy->painDebounceTime > level.time)
	{
		//pressing the advantage of winning a saber lock
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}

	if (ai_ent->npc_roll_time >= level.time)
	{
		// Already in a roll...
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}

	// Init...
	ai_ent->npc_roll_direction = EVASION_ROLL_DIR_NONE;
	ai_ent->npc_roll_start = qfalse;

	qboolean can_roll_back = qfalse;
	qboolean can_roll_left = qfalse;
	qboolean can_roll_right = qfalse;

	trace_t tr = { 0 };
	vec3_t fwd = { 0 }, right = { 0 }, up = { 0 }, start = { 0 }, end = { 0 };
	AngleVectors(ai_ent->r.currentAngles, fwd, right, up);

	VectorSet(start, ai_ent->r.currentOrigin[0], ai_ent->r.currentOrigin[1], ai_ent->r.currentOrigin[2] + 24.0);
	VectorMA(start, -128, fwd, end);
	trap->Trace(&tr, start, NULL, NULL, end, ai_ent->s.number, MASK_NPCSOLID, qfalse, 0, 0);

	if (tr.fraction == 1.0 && !NPC_CheckFallPositionOK(ai_ent, end))
	{
		// We can roll back...
		can_roll_back = qtrue;
	}

	VectorMA(start, -128, right, end);
	trap->Trace(&tr, start, NULL, NULL, end, ai_ent->s.number, MASK_NPCSOLID, qfalse, 0, 0);

	if (tr.fraction == 1.0 && !NPC_CheckFallPositionOK(ai_ent, end))
	{
		// We can roll back...
		can_roll_left = qtrue;
	}

	VectorMA(start, 128, right, end);
	trap->Trace(&tr, start, NULL, NULL, end, ai_ent->s.number, MASK_NPCSOLID, qfalse, 0, 0);

	if (tr.fraction == 1.0 && !NPC_CheckFallPositionOK(ai_ent, end))
	{
		// We can roll back...
		can_roll_right = qtrue;
	}

	if (can_roll_back && can_roll_left && can_roll_right)
	{
		const int choice = Q_irand(0, 2);

		switch (choice)
		{
		case 2:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
			break;
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
			break;
		}

		return qtrue;
	}
	if (can_roll_back && can_roll_left)
	{
		const int choice = Q_irand(0, 1);

		switch (choice)
		{
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
			break;
		}

		return qtrue;
	}
	if (can_roll_back && can_roll_right)
	{
		const int choice = Q_irand(0, 1);

		switch (choice)
		{
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
			break;
		}

		return qtrue;
	}
	if (can_roll_left && can_roll_right)
	{
		const int choice = Q_irand(0, 1);

		switch (choice)
		{
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
			break;
		}

		return qtrue;
	}

	if (can_roll_left)
	{
		ai_ent->npc_roll_time = level.time + 5000;
		ai_ent->npc_roll_start = qtrue;
		ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
		return qtrue;
	}
	if (can_roll_right)
	{
		ai_ent->npc_roll_time = level.time + 5000;
		ai_ent->npc_roll_start = qtrue;
		ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
		return qtrue;
	}
	if (can_roll_back)
	{
		ai_ent->npc_roll_time = level.time + 5000;
		ai_ent->npc_roll_start = qtrue;
		ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
		return qtrue;
	}
	return qfalse;
}

/*
-------------------------
Jedi_EvasionSaber

defend if other is using saber and attacking me!
-------------------------
*/
static void Jedi_EvasionSaber(vec3_t enemy_movedir, const float enemy_dist, vec3_t enemy_dir)
{
	vec3_t dir_enemy2_me = { 0 };
	int evasion_chance = 30; //only step aside 30% if he's moving at me but not attacking
	qboolean enemy_attacking = qfalse;
	qboolean throwing_saber = qfalse;
	qboolean shooting_lightning = qfalse;

	if (!NPCS.NPC->enemy->client)
	{
		return;
	}
	if (NPCS.NPC->enemy->client
		&& NPCS.NPC->enemy->s.weapon == WP_SABER
		&& NPCS.NPC->enemy->client->ps.saberLockTime > level.time)
	{
		//don't try to block/evade an enemy who is in a saberLock
		return;
	}
	if (NPCS.NPC->client->ps.saberEventFlags & SEF_LOCK_WON
		&& NPCS.NPC->enemy->painDebounceTime > level.time)
	{
		//pressing the advantage of winning a saber lock
		return;
	}

	if (NPCS.NPC->enemy->client->ps.saberInFlight && !TIMER_Done(NPCS.NPC, "taunting"))
	{
		//if he's throwing his saber, stop taunting
		TIMER_Set(NPCS.NPC, "taunting", -level.time);
		if (!NPCS.NPC->client->ps.saberInFlight)
		{
			WP_ActivateSaber(NPCS.NPC);
		}
	}

	if (TIMER_Done(NPCS.NPC, "parryTime"))
	{
		if (NPCS.NPC->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE &&
			NPCS.NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			//wasn't blocked myself
			NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
		}
	}

	if (NPCS.NPC->enemy->client->ps.weaponTime &&
		NPCS.NPC->enemy->client->ps.weaponstate == WEAPON_FIRING)
	{
		if ((!NPCS.NPC->client->ps.saberInFlight ||
			(NPCS.NPC->client->saber[1].model[0] != 0) &&
			(NPCS.NPC->client->ps.saberHolstered == 0)) &&
			Jedi_SaberBlock())
		{
			return;
		}
	}
	else if (Jedi_CheckEvadeSpecialAttacks() != EVASION_NONE)
	{
		return;
	}

	VectorSubtract(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin, dir_enemy2_me);
	VectorNormalize(dir_enemy2_me);

	if (NPCS.NPC->enemy->client->ps.weaponTime && NPCS.NPC->enemy->client->ps.weaponstate == WEAPON_FIRING)
	{
		//enemy is attacking
		enemy_attacking = qtrue;
		evasion_chance = 90;
	}

	if (NPCS.NPC->enemy->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING
		|| NPCS.NPC->enemy->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING_STRIKE)
	{
		//enemy is shooting lightning
		enemy_attacking = qtrue;
		shooting_lightning = qtrue;
		evasion_chance = 50;
	}

	if (NPCS.NPC->enemy->client->ps.saberInFlight
		&& NPCS.NPC->enemy->client->ps.saberEntityNum != ENTITYNUM_NONE
		&& NPCS.NPC->enemy->client->ps.saberEntityState != SES_RETURNING)
	{
		//enemy is shooting lightning
		enemy_attacking = qtrue;
		throwing_saber = qtrue;
	}

	//FIXME: this needs to take skill and rank(reborn type) into account much more
	if (Q_irand(0, 100) < evasion_chance)
	{
		//check to see if he's coming at me
		float facing_amt = 0.0f;
		if (VectorCompare(enemy_movedir, vec3_origin) || shooting_lightning || throwing_saber)
		{
			//he's not moving (or he's using a ranged attack), see if he's facing me
			vec3_t enemy_fwd = { 0 };
			AngleVectors(NPCS.NPC->enemy->client->ps.viewangles, enemy_fwd, NULL, NULL);
			facing_amt = DotProduct(enemy_fwd, dir_enemy2_me);
		}
		else
		{
			//he's moving
			facing_amt = DotProduct(enemy_movedir, dir_enemy2_me);
		}

		if (flrand(0.25, 1) < facing_amt)
		{
			//coming at/facing me!
			int which_defense = 0;

			if (NPCS.NPC->client->ps.weaponTime ||
				NPCS.NPC->client->ps.saberInFlight ||
				(NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
					NPCS.NPC->client->NPC_class == CLASS_MANDO) ||
				NPCS.NPC->client->NPC_class == CLASS_REBORN &&
				NPCS.NPC->s.weapon != WP_SABER ||
				NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER)
			{
				//I'm attacking or recovering from a parry, can only try to strafe/jump right now
				if (Q_irand(0, 10) < NPCS.NPCInfo->stats.aggression)
				{
					return;
				}
				which_defense = 100;
			}
			else
			{
				if (shooting_lightning)
				{
					//check for lightning attack
					//only valid defense is strafe and/or jump
					which_defense = 100;
					if (NPCS.NPC->s.weapon == WP_SABER)
					{
						Jedi_SaberBlock();
					}
					else
					{
						//already chose one
					}
				}
				else if (throwing_saber)
				{
					//he's thrown his saber!  See if it's coming at me
					vec3_t saber_dir2_me = { 0 };
					vec3_t saber_move_dir = { 0 };
					const gentity_t* saber = &g_entities[NPCS.NPC->enemy->client->ps.saberEntityNum];
					VectorSubtract(NPCS.NPC->r.currentOrigin, saber->r.currentOrigin, saber_dir2_me);
					const float sabers_dist = VectorNormalize(saber_dir2_me);
					VectorCopy(saber->s.pos.trDelta, saber_move_dir);
					VectorNormalize(saber_move_dir);
					if (!Q_irand(0, 3))
					{
						Jedi_Aggression(NPCS.NPC, 1);
					}
					if (DotProduct(saber_move_dir, saber_dir2_me) > 0.5)
					{
						//it's heading towards me
						if (sabers_dist < 100)
						{
							//it's close
							which_defense = Q_irand(3, 6);
						}
						else if (sabers_dist < 200)
						{
							//got some time, yet, try pushing
							which_defense = Q_irand(0, 8);
						}
					}
				}
				if (which_defense)
				{
					if (NPCS.NPC->s.weapon == WP_SABER)
					{
						Jedi_SaberBlock();
					}
					else
					{
						Jedi_EvasionRoll(NPCS.NPC);
					}
				}
				else if (enemy_dist > 80 || !enemy_attacking)
				{
					//he's pretty far, or not swinging, just strafe
					if (VectorCompare(enemy_movedir, vec3_origin))
					{
						//if he's not moving, not swinging and far enough away, no evasion necc.
						return;
					}
					if (Q_irand(0, 10) < NPCS.NPCInfo->stats.aggression)
					{
						return;
					}
					which_defense = 100;
				}
				else
				{
					//he's getting close and swinging at me
					vec3_t fwd = { 0 };
					//see if I'm facing him
					AngleVectors(NPCS.NPC->client->ps.viewangles, fwd, NULL, NULL);
					if (DotProduct(enemy_dir, fwd) < 0.5)
					{
						//I'm not really facing him, best option is to strafe
						which_defense = Q_irand(5, 16);
					}
					else if (enemy_dist < 56)
					{
						//he's very close, maybe we should be more inclined to block or throw
						which_defense = Q_irand(Q_min(NPCS.NPCInfo->stats.aggression, 24), 24);
					}
					else
					{
						which_defense = Q_irand(2, 16);
					}
				}
			}

			if (which_defense >= 4 && which_defense <= 12)
			{
				//would try to block
				if (NPCS.NPC->client->ps.saberInFlight)
				{
					//can't, saber in not in hand, so fall back to strafe/jump
					which_defense = 100;
				}
			}

			switch (which_defense)
			{
			case 0:
			case 1:
			case 2:
			case 3:
				if (Jedi_DecideKick())
				{
					if (G_PickAutoMultiKick(NPCS.NPC, qfalse, qtrue) != LS_NONE
						|| (G_CanKickEntity(NPCS.NPC, NPCS.NPC->enemy) &&
							G_PickAutoKick(NPCS.NPC, NPCS.NPC->enemy) != LS_NONE))
					{
						TIMER_Set(NPCS.NPC, "kickDebounce", Q_irand(8000, 15000));
					}
				}
				else if ((NPCS.NPCInfo->rank == RANK_ENSIGN || NPCS.NPCInfo->rank > RANK_LT_JG) && TIMER_Done(NPCS.NPC, "parryTime"))
				{
					ForceThrow(NPCS.NPC, qfalse);
				}
				else if (!Jedi_SaberBlock())
				{
					Jedi_EvasionRoll(NPCS.NPC);
				}
				break;
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
				if (NPCS.NPC->s.weapon == WP_SABER)
				{
					Jedi_SaberBlock();
				}
				else
				{
					Jedi_EvasionRoll(NPCS.NPC);
				}
				break;
			default:
				if (!Q_irand(0, 5) || !Jedi_Strafe(300, 1000, 0, 1000, qfalse))
				{
					if (shooting_lightning || throwing_saber || enemy_dist < 80)
					{
						if (shooting_lightning || !Q_irand(0, 2) && NPCS.NPCInfo->stats.aggression < 4 && TIMER_Done(
							NPCS.NPC, "parryTime"))
						{
							if ((NPCS.NPCInfo->rank == RANK_ENSIGN || NPCS.NPCInfo->rank > RANK_LT_JG) && !shooting_lightning &&
								Q_irand(0, 2))
							{
								ForceThrow(NPCS.NPC, qfalse);
							}
							else if ((NPCS.NPCInfo->rank == RANK_CREWMAN || NPCS.NPCInfo->rank > RANK_LT_JG)
								&& !(NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
								&& NPCS.NPC->client->ps.fd.forceRageRecoveryTime < level.time
								&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
								&& !PM_InKnockDown(&NPCS.NPC->client->ps))
							{
								if (NPCS.NPC->s.weapon != WP_SABER)
								{
									//i dont have a saber can only try to jump right now
									NPCS.NPC->client->ps.fd.forceJumpCharge = 480;
									TIMER_Set(NPCS.NPC, "jumpChaseDebounce", Q_irand(10000, 15000));

									if (Q_irand(0, 2))
									{
										NPCS.ucmd.forwardmove = 127;
										VectorClear(NPCS.NPC->client->ps.moveDir);
									}
									else
									{
										NPCS.ucmd.forwardmove = -127;
										VectorClear(NPCS.NPC->client->ps.moveDir);
									}
								}
								else
								{
									if (NPCS.NPC->s.weapon == WP_SABER)
									{
										Jedi_SaberBlock();
									}
									else
									{
										Jedi_EvasionRoll(NPCS.NPC);
									}
								}
							}
							else
							{
								if (!Jedi_SaberBlock())
								{
									Jedi_EvasionRoll(NPCS.NPC);
								}
							}
						}
						else if (enemy_attacking && NPCS.NPC->s.weapon == WP_SABER)
						{
							Jedi_SaberBlock();
						}
						else
						{
							Jedi_EvasionRoll(NPCS.NPC);
						}
					}
					else if (!Jedi_SaberBlock())
					{
						Jedi_EvasionRoll(NPCS.NPC);
					}
				}
				else if (!Jedi_SaberBlock())
				{
					Jedi_EvasionRoll(NPCS.NPC);
				}
				else
				{
					//strafed
					if (d_JediAI.integer || d_combatinfo.integer)
					{
						Com_Printf("def strafe\n");
					}
					if (!(NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
						&& NPCS.NPC->client->ps.fd.forceRageRecoveryTime < level.time
						&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
						&& (NPCS.NPCInfo->rank == RANK_CREWMAN || NPCS.NPCInfo->rank > RANK_LT_JG)
						&& !PM_InKnockDown(&NPCS.NPC->client->ps) && !Q_irand(0, 5))
					{
						if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDO ||
							NPCS.NPC->client->NPC_class == CLASS_REBORN && NPCS.NPC->s.weapon != WP_SABER
							|| NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER)
						{
							NPCS.NPC->client->ps.fd.forceJumpCharge = 280;
						}
						else
						{
							if (NPCS.NPC->s.weapon == WP_SABER)
							{
								Jedi_SaberBlock();
							}
							else
							{
								NPCS.NPC->client->ps.fd.forceJumpCharge = 320;
							}
						}
						TIMER_Set(NPCS.NPC, "jumpChaseDebounce", Q_irand(2000, 5000));
					}
					else if (!Jedi_SaberBlock())
					{
						Jedi_EvasionRoll(NPCS.NPC);
					}
				}
				break;
			}
			TIMER_Set(NPCS.NPC, "walking", -level.time);
			TIMER_Set(NPCS.NPC, "taunting", -level.time);
		}
	}
}

/*
==========================================================================================
INTERNAL AI ROUTINES
==========================================================================================
*/
static gentity_t* Jedi_FindEnemyInCone(const gentity_t* self, gentity_t* fallback, const float minDot)
{
	// --- Early out: no client, no viewangles, no cone ---
	if (!self || !self->client)
	{
		return fallback;
	}

	// --- Forward direction ---
	vec3_t forward = { 0 };
	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);

	// --- Search bounds (1024 radius cube) ---
	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };

	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - 1024.0f;
		maxs[i] = self->r.currentOrigin[i] + 1024.0f;
	}

	// --- Large array moved static to avoid stack bloat ---
	static int entity_list[MAX_GENTITIES];

	const int numListed = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	// Track best enemy found
	gentity_t* bestEnemy = fallback;
	float bestDist = Q3_INFINITE;

	// --- Iterate through all entities in the box ---
	for (int e = 0; e < numListed; e++)
	{
		gentity_t* check = &g_entities[entity_list[e]];

		if (!check)
		{
			continue;
		}
		if (check == self)
		{
			continue;
		}
		if (check->inuse == qfalse)
		{
			continue;
		}
		if (!check->client)
		{
			continue;
		}
		if (check->client->playerTeam != self->client->enemyTeam)
		{
			continue;
		}
		if (check->health <= 0)
		{
			continue;
		}

		// --- PVS check ---
		if (trap->InPVS(check->r.currentOrigin, self->r.currentOrigin) == qfalse)
		{
			if (g_npcspskill.integer > 1)
			{
				const float range = (float)(g_npc_is_smart_range.integer);

				const float dist_sq = (float)(DistanceSquared(self->r.currentOrigin, check->r.currentOrigin));

				if (dist_sq <= range * range)
				{
					// Generate a suspicious sight event so NPCs can react even without PVS/LOS
					vec3_t sightPos = { 0 };
					VectorCopy(self->r.currentOrigin, sightPos);

					AddSightEvent(check, sightPos, range, AEL_SUSPICIOUS, 0.0f);

					// Fall through and allow further processing
				}
				else
				{
					continue;
				}
			}
			else
			{
				continue;
			}
		}

		// --- Direction + distance ---
		vec3_t dir = { 0 };
		VectorSubtract(check->r.currentOrigin, self->r.currentOrigin, dir);
		const float dist = VectorNormalize(dir);

		// --- Cone check ---
		if (DotProduct(dir, forward) < minDot)
		{
			continue;
		}

		// --- Line of sight check ---
		trace_t tr = { 0 };
		trap->Trace(&tr, self->r.currentOrigin, vec3_origin, vec3_origin, check->r.currentOrigin, self->s.number, MASK_SHOT, qfalse, 0, 0);

		if (tr.fraction < 1.0f && tr.entityNum != check->s.number)
		{
			continue;
		}

		// --- Closest enemy wins ---
		if (dist < bestDist)
		{
			bestDist = dist;
			bestEnemy = check;
		}
	}

	return bestEnemy;
}

static void jedi_set_enemy_info(vec3_t enemy_dest, vec3_t enemy_dir, float* enemy_dist, vec3_t enemy_movedir,
	float* enemy_movespeed, const int prediction)
{
	if (!NPCS.NPC || !NPCS.NPC->enemy)
	{
		//no valid enemy
		return;
	}
	if (!NPCS.NPC->enemy->client)
	{
		VectorClear(enemy_movedir);
		*enemy_movespeed = 0;
		VectorCopy(NPCS.NPC->enemy->r.currentOrigin, enemy_dest);
		enemy_dest[2] += NPCS.NPC->enemy->r.mins[2] + 24; //get it's origin to a height I can work with
		VectorSubtract(enemy_dest, NPCS.NPC->r.currentOrigin, enemy_dir);
		//FIXME: enemy_dist calc needs to include all blade lengths, and include distance from hand to start of blade....
		*enemy_dist = VectorNormalize(enemy_dir); // - (NPCS.NPC->client->ps.saberLengthMax + NPCS.NPC->r.maxs[0]*1.5 + 16);
	}
	else
	{
		//see where enemy is headed
		VectorCopy(NPCS.NPC->enemy->client->ps.velocity, enemy_movedir);
		*enemy_movespeed = VectorNormalize(enemy_movedir);
		//figure out where he'll be, say, 3 frames from now
		VectorMA(NPCS.NPC->enemy->r.currentOrigin, *enemy_movespeed * 0.001 * prediction, enemy_movedir, enemy_dest);
		//figure out what dir the enemy's estimated position is from me and how far from the tip of my saber he is
		VectorSubtract(enemy_dest, NPCS.NPC->r.currentOrigin, enemy_dir); //NPCS.NPC->client->renderInfo.muzzlePoint
		//FIXME: enemy_dist calc needs to include all blade lengths, and include distance from hand to start of blade....
		// 2026-11-11 (DH, as MD 9 item 336: NPC vs NPC saber swings stopped just short of each other): the extra 16 units
		// are left out, so saber NPCs keep a little closer (they back off below this distance) and only swing once in reach
		*enemy_dist = VectorNormalize(enemy_dir) - (NPCS.NPC->client->saber[0].blade[0].lengthMax + NPCS.NPC->r.maxs[0] * 1.5);
	}
	//init this to qfalse
	enemy_in_striking_range = qfalse;
	if (*enemy_dist <= 0.0f)
	{
		enemy_in_striking_range = qtrue;
	}
	else
	{
		//if he's too far away, see if he's at least facing us or coming towards us
		if (*enemy_dist <= 32.0f)
		{
			//has to be facing us
			vec3_t e_angles = { 0, NPCS.NPC->r.currentAngles[YAW], 0 };
			if (InFOV3(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin, e_angles, 30, 90))
			{
				//in striking range
				enemy_in_striking_range = qtrue;
			}
		}
		if (*enemy_dist >= 64.0f)
		{
			//we have to be approaching each other
			float v_dot = 0.0f;

			if (!VectorCompare(NPCS.NPC->client->ps.velocity, vec3_origin))
			{
				//I am moving, see if I'm moving toward the enemy
				vec3_t e_dir = { 0 };
				VectorSubtract(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, e_dir);
				VectorNormalize(e_dir);
				v_dot = DotProduct(e_dir, NPCS.NPC->client->ps.velocity);
			}
			else if (NPCS.NPC->enemy->client && !VectorCompare(NPCS.NPC->enemy->client->ps.velocity, vec3_origin))
			{
				//I'm not moving, but the enemy is, see if he's moving towards me
				vec3_t me_dir = { 0 };
				VectorSubtract(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin, me_dir);
				VectorNormalize(me_dir);
				v_dot = DotProduct(me_dir, NPCS.NPC->enemy->client->ps.velocity);
			}
			else
			{
				//neither of us is moving, below check will fail, so just return
				return;
			}
			if (v_dot >= *enemy_dist)
			{
				//moving towards each other
				enemy_in_striking_range = qtrue;
			}
		}
	}
}

void NPC_EvasionSaber(void)
{
	if (NPCS.ucmd.upmove <= 0 //not jumping
		&& (!NPCS.ucmd.upmove || !NPCS.ucmd.rightmove)) //either just ducking or just strafing (i.e.: not rolling
	{
		//see if we need to avoid their saber
		vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
		float enemy_dist = 0.0f, enemy_movespeed = 0.0f;
		//set enemy
		jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);
		Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
	}
}

// ============================================================================
// Jedi_FaceEnemy
//
// Updates desired yaw/pitch to face the enemy. Modernized to eliminate
// uninitialized 'angles' (MSVC C6001), add safety checks, explicit qboolean
// usage, and debug prints instead of asserts.
// ============================================================================
static void Jedi_FaceEnemy(const qboolean doPitch)
{
	vec3_t enemy_eyes = { 0 };
	vec3_t eyes = { 0 };
	vec3_t angles = { 0 };

	// ----------------------------------------------------------------------
	// Safety: validate NPC and enemy
	// ----------------------------------------------------------------------
	if (NPCS.NPC == NULL)
	{
		Com_Printf("Jedi_FaceEnemy ERROR: NPCS.NPC == NULL\n");
		return;
	}

	if (NPCS.NPC->enemy == NULL)
	{
		Com_Printf("Jedi_FaceEnemy ERROR: NPCS.NPC->enemy == NULL\n");
		return;
	}

	if (NPCS.NPC->client == NULL)
	{
		Com_Printf("Jedi_FaceEnemy ERROR: NPCS.NPC->client == NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Initialize angles to current facing (fixes MSVC C6001)
	// ----------------------------------------------------------------------
	VectorCopy(NPCS.NPC->client->ps.viewangles, angles);

	// ----------------------------------------------------------------------
	// Grip override: freeze facing direction
	// ----------------------------------------------------------------------
	if ((NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_GRIP)) &&
		NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
		NPCS.NPCInfo->desiredPitch = NPCS.NPC->client->ps.viewangles[PITCH];
		NPCS.NPCInfo->desiredYaw = NPCS.NPC->client->ps.viewangles[YAW];
		return;
	}

	// ----------------------------------------------------------------------
	// Compute eye positions
	// ----------------------------------------------------------------------
	CalcEntitySpot(NPCS.NPC, SPOT_HEAD, eyes);
	CalcEntitySpot(NPCS.NPC->enemy, SPOT_HEAD, enemy_eyes);

	// ----------------------------------------------------------------------
	// Boba/Mando leading logic
	// ----------------------------------------------------------------------
	if ((NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
		NPCS.NPC->client->NPC_class == CLASS_MANDO ||
		NPCS.NPC->client->pers.botclass == BCLASS_BOBAFETT ||
		NPCS.NPC->client->pers.botclass == BCLASS_MANDOLORIAN1 ||
		NPCS.NPC->client->pers.botclass == BCLASS_MANDOLORIAN2) &&
		TIMER_Done(NPCS.NPC, "flameTime") == qtrue &&
		NPCS.NPC->s.weapon != WP_NONE &&
		NPCS.NPC->s.weapon != WP_DISRUPTOR &&
		(NPCS.NPC->s.weapon != WP_ROCKET_LAUNCHER ||
			!(NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)) &&
		NPCS.NPC->s.weapon != WP_THERMAL &&
		NPCS.NPC->s.weapon != WP_TRIP_MINE &&
		NPCS.NPC->s.weapon != WP_DET_PACK &&
		NPCS.NPC->s.weapon != WP_STUN_BATON &&
		NPCS.NPC->s.weapon != WP_MELEE)
	{
		// Lead target when injured
		if (NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth * 0.5f)
		{
			const float missileSpeed =
				WP_SpeedOfMissileForWeapon(NPCS.NPC->s.weapon,
					(NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE));

			if (missileSpeed > 0.0f)
			{
				float eDist = Distance(eyes, enemy_eyes);
				eDist /= missileSpeed;

				VectorMA(enemy_eyes,
					eDist * flrand(0.95f, 1.25f),
					NPCS.NPC->enemy->client->ps.velocity,
					enemy_eyes);
			}
		}
	}

	// ----------------------------------------------------------------------
	// Determine facing direction based on animation state
	// ----------------------------------------------------------------------
	if (!NPCS.NPC->client->ps.saberInFlight &&
		(NPCS.NPC->client->ps.legsAnim == BOTH_A2_STABBACK1 ||
			NPCS.NPC->client->ps.legsAnim == BOTH_A2_STABBACK1B ||
			NPCS.NPC->client->ps.legsAnim == BOTH_CROUCHATTACKBACK1 ||
			NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK_BACK))
	{
		// Point away
		GetAnglesForDirection(enemy_eyes, eyes, angles);
	}
	else if (NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_R)
	{
		// keep enemy to right (fallback angles already initialized)
	}
	else if (NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_L)
	{
		// keep enemy to left (fallback angles already initialized)
	}
	else if (NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_RL ||
		NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_BF ||
		NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_S)
	{
		// ??? (fallback angles already initialized)
	}
	else
	{
		// Point toward enemy
		GetAnglesForDirection(eyes, enemy_eyes, angles);
	}

	// ----------------------------------------------------------------------
	// Apply desired yaw/pitch
	// ----------------------------------------------------------------------
	NPCS.NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);

	if (doPitch == qtrue)
	{
		NPCS.NPCInfo->desiredPitch = AngleNormalize360(angles[PITCH]);

		if (NPCS.NPC->client->ps.saberInFlight)
		{
			NPCS.NPCInfo->desiredPitch += 10.0f;
		}
	}
}

static void Jedi_DebounceDirectionChanges(void)
{
	if (NPCS.ucmd.forwardmove > 0)
	{
		if (!TIMER_Done(NPCS.NPC, "moveback") || !TIMER_Done(NPCS.NPC, "movenone"))
		{
			NPCS.ucmd.forwardmove = 0;
			//now we have to normalize the total movement again
			if (NPCS.ucmd.rightmove > 0)
			{
				NPCS.ucmd.rightmove = 127;
			}
			else if (NPCS.ucmd.rightmove < 0)
			{
				NPCS.ucmd.rightmove = -127;
			}
			VectorClear(NPCS.NPC->client->ps.moveDir);
			TIMER_Set(NPCS.NPC, "moveback", -level.time);
			if (TIMER_Done(NPCS.NPC, "movenone"))
			{
				TIMER_Set(NPCS.NPC, "movenone", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(NPCS.NPC, "moveforward"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(NPCS.NPC, "lastmoveforward"))
			{
				const int hold_dir_time = Q_irand(500, 2000);
				TIMER_Set(NPCS.NPC, "moveforward", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(NPCS.NPC, "lastmoveforward", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad... but what if it sends us colliding into the enemy?
			//if being forced to move forward, do a full-speed moveforward
			NPCS.ucmd.forwardmove = 127;
			VectorClear(NPCS.NPC->client->ps.moveDir);
		}
	}
	else if (NPCS.ucmd.forwardmove < 0)
	{
		if (!TIMER_Done(NPCS.NPC, "moveforward") || !TIMER_Done(NPCS.NPC, "movenone"))
		{
			NPCS.ucmd.forwardmove = 0;
			//now we have to normalize the total movement again
			if (NPCS.ucmd.rightmove > 0)
			{
				NPCS.ucmd.rightmove = 127;
			}
			else if (NPCS.ucmd.rightmove < 0)
			{
				NPCS.ucmd.rightmove = -127;
			}
			VectorClear(NPCS.NPC->client->ps.moveDir);
			TIMER_Set(NPCS.NPC, "moveforward", -level.time);
			if (TIMER_Done(NPCS.NPC, "movenone"))
			{
				TIMER_Set(NPCS.NPC, "movenone", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(NPCS.NPC, "moveback"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(NPCS.NPC, "lastmoveback"))
			{
				const int hold_dir_time = Q_irand(500, 2000);
				TIMER_Set(NPCS.NPC, "moveback", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(NPCS.NPC, "lastmoveback", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad...
			//if being forced to move back, do a full-speed moveback
			NPCS.ucmd.forwardmove = -127;
			VectorClear(NPCS.NPC->client->ps.moveDir);
		}
	}
	else if (!TIMER_Done(NPCS.NPC, "moveforward"))
	{
		//NOTE: edge checking should stop me if this is bad... but what if it sends us colliding into the enemy?
		NPCS.ucmd.forwardmove = 127;
		VectorClear(NPCS.NPC->client->ps.moveDir);
	}
	else if (!TIMER_Done(NPCS.NPC, "moveback"))
	{
		//NOTE: edge checking should stop me if this is bad...
		NPCS.ucmd.forwardmove = -127;
		VectorClear(NPCS.NPC->client->ps.moveDir);
	}
	//Time-debounce changes in right/left dir
	if (NPCS.ucmd.rightmove > 0)
	{
		if (!TIMER_Done(NPCS.NPC, "moveleft") || !TIMER_Done(NPCS.NPC, "movecenter"))
		{
			NPCS.ucmd.rightmove = 0;
			//now we have to normalize the total movement again
			if (NPCS.ucmd.forwardmove > 0)
			{
				NPCS.ucmd.forwardmove = 127;
			}
			else if (NPCS.ucmd.forwardmove < 0)
			{
				NPCS.ucmd.forwardmove = -127;
			}
			VectorClear(NPCS.NPC->client->ps.moveDir);
			TIMER_Set(NPCS.NPC, "moveleft", -level.time);
			if (TIMER_Done(NPCS.NPC, "movecenter"))
			{
				TIMER_Set(NPCS.NPC, "movecenter", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(NPCS.NPC, "moveright"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(NPCS.NPC, "lastmoveright"))
			{
				const int hold_dir_time = Q_irand(250, 1500);
				TIMER_Set(NPCS.NPC, "moveright", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(NPCS.NPC, "lastmoveright", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad...
			//if being forced to move back, do a full-speed moveright
			NPCS.ucmd.rightmove = 127;
			VectorClear(NPCS.NPC->client->ps.moveDir);
		}
	}
	else if (NPCS.ucmd.rightmove < 0)
	{
		if (!TIMER_Done(NPCS.NPC, "moveright") || !TIMER_Done(NPCS.NPC, "movecenter"))
		{
			NPCS.ucmd.rightmove = 0;
			//now we have to normalize the total movement again
			if (NPCS.ucmd.forwardmove > 0)
			{
				NPCS.ucmd.forwardmove = 127;
			}
			else if (NPCS.ucmd.forwardmove < 0)
			{
				NPCS.ucmd.forwardmove = -127;
			}
			VectorClear(NPCS.NPC->client->ps.moveDir);
			TIMER_Set(NPCS.NPC, "moveright", -level.time);
			if (TIMER_Done(NPCS.NPC, "movecenter"))
			{
				TIMER_Set(NPCS.NPC, "movecenter", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(NPCS.NPC, "moveleft"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(NPCS.NPC, "lastmoveleft"))
			{
				const int hold_dir_time = Q_irand(250, 1500);
				TIMER_Set(NPCS.NPC, "moveleft", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(NPCS.NPC, "lastmoveleft", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad...
			//if being forced to move back, do a full-speed moveleft
			NPCS.ucmd.rightmove = -127;
			VectorClear(NPCS.NPC->client->ps.moveDir);
		}
	}
	else if (!TIMER_Done(NPCS.NPC, "moveright"))
	{
		//NOTE: edge checking should stop me if this is bad...
		NPCS.ucmd.rightmove = 127;
		VectorClear(NPCS.NPC->client->ps.moveDir);
	}
	else if (!TIMER_Done(NPCS.NPC, "moveleft"))
	{
		//NOTE: edge checking should stop me if this is bad...
		NPCS.ucmd.rightmove = -127;
		VectorClear(NPCS.NPC->client->ps.moveDir);
	}
}

// 2026-11-11 (DH): the distance a saber NPC stops pressing in at: body contact (both body radii + 4). Holding at the
// full saber reach (item 314) and then at half of it (item 322) still left the NPCs too far away to land their swings.
static float Jedi_SaberHoldDistance(const gentity_t* self, const gentity_t* enemy)
{
	const float body_contact = self->r.maxs[0] + enemy->r.maxs[0] + 4.0f;
	return body_contact;
}

// qtrue while the enemy is still farther away than that (flat distance)
static qboolean Jedi_OutsideSaberHoldDistance(const gentity_t* self, const gentity_t* enemy)
{
	vec3_t diff = { 0 };
	VectorSubtract(enemy->r.currentOrigin, self->r.currentOrigin, diff);
	diff[2] = 0;
	return VectorLength(diff) > Jedi_SaberHoldDistance(self, enemy) ? qtrue : qfalse;
}

// 2026-11-10 (DH: "the npc should stop pressing forward at saberlength distance", videos: the NPC walked into the
// player's body and the fight turned into a shoving match): once the enemy is inside the NPC's saber reach (the same
// reach jedi_set_enemy_info uses for "in striking range": blade length + 1.5 x body radius + 16), any movement
// toward him is taken out. Strafing, circling and backing off stay. Item 300 made the advance code steer to the
// enemy again, and the close-range "pressure" walk-in (Jedi_CombatTimersUpdate, forwardmove 48 every 1-2 s, held
// at full speed for 0.5-2 s by Jedi_DebounceDirectionChanges) never looked at the distance, so it pushed into him.
// Left alone: cultist destroyers (they run in and blow up), stepping into an enemy kick / hilt bash / slap / A6
// attack (base JKA "run into the kick"), the NPC's own kick or grab, and while in the air.
static void Jedi_HoldAtSaberReach(void)
{
	gentity_t* npc = NPCS.NPC;
	playerState_t* ps = NULL;
	const playerState_t* eps = NULL;
	vec3_t to_enemy = { 0 };
	float dist = 0, reach = 0;
	qboolean held = qfalse;

	if (!npc || !npc->client || !npc->enemy || !npc->enemy->client || npc->enemy->health <= 0)
	{
		return;
	}

	if (!TIMER_Done(npc, "stabDownGo"))
	{//going in for a ground stab on a downed enemy (item 367)
		return;
	}

	ps = &npc->client->ps;
	eps = &npc->enemy->client->ps;

	if (ps->weapon != WP_SABER || ps->saberHolstered == 2 || ps->saberInFlight
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| Jedi_CultistDestroyer(npc)
		|| PM_KickingAnim(ps->legsAnim) || ps->torsoAnim == BOTH_KYLE_GRAB
		|| PM_KickingAnim(eps->legsAnim)
		|| eps->torsoAnim == BOTH_A7_HILT || eps->torsoAnim == BOTH_SLAP_R || eps->torsoAnim == BOTH_SLAP_L
		|| eps->torsoAnim == BOTH_A6_FB || eps->torsoAnim == BOTH_A6_LR)
	{
		return;
	}

	VectorSubtract(npc->enemy->r.currentOrigin, npc->r.currentOrigin, to_enemy);
	to_enemy[2] = 0;
	dist = VectorNormalize(to_enemy);
	reach = Jedi_SaberHoldDistance(npc, npc->enemy); // 2026-11-11 (DH): body contact

	if (dist > reach)
	{
		return;
	}

	// nav movement (NPC_MoveToGoal): moveDir drives the NPC whenever it is set
	if (!VectorCompare(ps->moveDir, vec3_origin))
	{
		const float toward = DotProduct(ps->moveDir, to_enemy);
		if (toward > 0.0f)
		{
			VectorMA(ps->moveDir, -toward, to_enemy, ps->moveDir); // keep only the sideways part (slower, not renormalised)
			if (VectorLengthSquared(ps->moveDir) < 0.01f)
			{
				VectorClear(ps->moveDir);
			}
			held = qtrue;
		}
	}

	// ucmd movement
	if (NPCS.ucmd.forwardmove || NPCS.ucmd.rightmove)
	{
		vec3_t yaw_angles = { 0 }, fwd = { 0 }, right = { 0 }, wish = { 0 };
		float toward = 0;

		VectorSet(yaw_angles, 0, ps->viewangles[YAW], 0);
		AngleVectors(yaw_angles, fwd, right, NULL);
		VectorScale(fwd, NPCS.ucmd.forwardmove, wish);
		VectorMA(wish, NPCS.ucmd.rightmove, right, wish);
		wish[2] = 0;

		toward = DotProduct(wish, to_enemy);
		if (toward > 0.0f)
		{
			float fm = 0, rm = 0;

			VectorMA(wish, -toward, to_enemy, wish);
			fm = DotProduct(wish, fwd);
			rm = DotProduct(wish, right);
			fm = fm > 127.0f ? 127.0f : (fm < -127.0f ? -127.0f : fm);
			rm = rm > 127.0f ? 127.0f : (rm < -127.0f ? -127.0f : rm);
			NPCS.ucmd.forwardmove = (signed char)fm;
			NPCS.ucmd.rightmove = (signed char)rm;
			held = qtrue;
		}
	}

	if (held)
	{
		// end the "keep moving forward" hold of Jedi_DebounceDirectionChanges too, or it pushes in again next frame
		TIMER_Set(npc, "moveforward", -level.time);
		if ((d_JediAI.integer || g_DebugSaberCombat.integer) && TIMER_Done(npc, "holdReachDebug"))
		{
			TIMER_Set(npc, "holdReachDebug", 1000);
			Com_Printf("Debug: %s holds at saber reach (%.0f of %.0f)\n", npc->NPC_type, dist, reach);
		}
	}
}

void Jedi_TimersApply(void)
{
	//use careful anim/slower movement if not already moving
	if (!NPCS.ucmd.forwardmove && !TIMER_Done(NPCS.NPC, "walking"))
	{
		NPCS.ucmd.buttons |= BUTTON_WALKING;
	}

	if (!TIMER_Done(NPCS.NPC, "taunting"))
	{
		NPCS.ucmd.buttons |= BUTTON_WALKING;
	}

	if (!NPCS.ucmd.rightmove)
	{
		//only if not already strafing
		if (!TIMER_Done(NPCS.NPC, "strafeLeft"))
		{
			if (NPCS.NPCInfo->desiredYaw > NPCS.NPC->client->ps.viewangles[YAW] + 60)
			{
				//we want to turn left, don't apply the strafing
			}
			else
			{
				//go ahead and strafe left
				NPCS.ucmd.rightmove = -127;
				VectorClear(NPCS.NPC->client->ps.moveDir);
			}
		}
		else if (!TIMER_Done(NPCS.NPC, "strafeRight"))
		{
			if (NPCS.NPCInfo->desiredYaw < NPCS.NPC->client->ps.viewangles[YAW] - 60)
			{
				//we want to turn right, don't apply the strafing
			}
			else
			{
				//go ahead and strafe left
				NPCS.ucmd.rightmove = 127;
				VectorClear(NPCS.NPC->client->ps.moveDir);
			}
		}
	}

	Jedi_DebounceDirectionChanges();
	Jedi_HoldAtSaberReach(); // 2026-11-10: no pushing into the enemy once he is in saber reach

	if (!TIMER_Done(NPCS.NPC, "gripping"))
	{
		NPCS.ucmd.buttons |= BUTTON_FORCEGRIP;
	}

	if (!TIMER_Done(NPCS.NPC, "grasping"))
	{
	}

	if (!TIMER_Done(NPCS.NPC, "draining"))
	{
		NPCS.ucmd.buttons |= BUTTON_FORCE_DRAIN;
	}

	if (!TIMER_Done(NPCS.NPC, "holdLightning"))
	{
		NPCS.ucmd.buttons |= BUTTON_FORCE_LIGHTNING;
	}
}

static void Jedi_CombatTimersUpdate(const int enemy_dist)
{
	if (Jedi_CultistDestroyer(NPCS.NPC) == qtrue)
	{
		// Cultist destroyers just get pushed into max aggression and bail
		Jedi_Aggression(NPCS.NPC, 5);
		return;
	}

	// BLOCK STANCE OVERRIDE
	// If the NPCS.NPC is in manual block stance, they must face their enemy.
	if ((NPCS.NPC->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) != 0)
	{
		// Always face the enemy while blocking
		if (NPCS.NPC->enemy != NULL)
		{
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}

	//===START MISSING CODE (restored / cleaned movement logic)===========================
	// Periodic roam/aggression adjustment based on enemy weapon and distance
	// Counter-stance (2026-11-25, bot / NPC plan phase 2): every 4-8 s a lieutenant or better may (1 in 3) take the
	// stance that does best against his enemy's (SHR_CounterSaberStyle, AI_Utils.c); single saber against single saber.
	if (TIMER_Done(NPCS.NPC, "counterStance"))
	{
		TIMER_Set(NPCS.NPC, "counterStance", Q_irand(4000, 8000));
		if (NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->ps.weapon == WP_SABER
			&& NPCS.NPCInfo->rank >= RANK_LT && !Q_irand(0, 2)
			&& npc_is_staff_style(NPCS.NPC) == qfalse && npc_is_dual_style(NPCS.NPC) == qfalse
			&& !PM_SaberInAttack(NPCS.NPC->client->ps.saberMove))
		{
			const int want = SHR_CounterSaberStyle(SHR_SABERSTYLE(&NPCS.NPC->enemy->client->ps));

			if (want && want != SHR_SABERSTYLE(&NPCS.NPC->client->ps))
			{
				Jedi_AdjustSaberAnimLevel(NPCS.NPC, want);
			}
		}
	}

	if (TIMER_Done(NPCS.NPC, "roamTime") == qtrue)
	{
		TIMER_Set(NPCS.NPC, "roamTime", Q_irand(2000, 5000));

		// Adjust aggression depending on what the enemy is doing
		if (NPCS.NPC->enemy != NULL && NPCS.NPC->enemy->client != NULL)
		{
			switch (NPCS.NPC->enemy->client->ps.weapon)
			{
			case WP_SABER:
				if ((!NPCS.NPC->enemy->client->ps.saberHolstered) == qfalse)
				{
					// Enemy is standing around with saber off: charge harder
					Jedi_Aggression(NPCS.NPC, 3);
				}
				// 2026-11-09 (SJE SP item 287 round 3, DH test: NPCs never block, just swing): this added +2 aggression every
				// 2-5 s against an enemy with his saber on, so in any saber duel aggression climbed to the cap (15, Sith lords
				// 20) within seconds and stayed there. At that level Jedi_EvasionSaber never defends: while the NPC attacks it
				// bails out when Q_irand(0, 10) < aggression (always), and close in it picks Q_irand(aggression, 24), which
				// never lands in the block range 4-12. Raven's code changed nothing here: aggression against a saber user now
				// only moves with what happens in the fight (hits, parries, pain).
				break;

			case WP_BLASTER:
			case WP_BRYAR_PISTOL:
			case WP_DISRUPTOR:
			case WP_BOWCASTER:
			case WP_REPEATER:
			case WP_Z6_ROTARY_CANNON:
			case WP_DEMP2:
			case WP_FLECHETTE:
			case WP_ROCKET_LAUNCHER:
			case WP_CONCUSSION:
			case WP_DROIDEKA:
			case WP_NOGHRI_STICK:
			case WP_TUSKEN_RIFLE:
				// Blaster logic:
				// 1) If they're not currently shooting at us, we can push in.
				if (NPCS.NPC->enemy->attackDebounceTime < level.time)
				{
					Jedi_Aggression(NPCS.NPC, 2);
				}
				// 2) If they're already close, we also push in.
				if (enemy_dist < 256)
				{
					Jedi_Aggression(NPCS.NPC, 2);
				}
				break;

			default:
				break;
			}
		}
	}

	// Always apply forward pressure when not attacking
	if (enemy_dist > 160)
	{
		if (d_JediAI.integer != 0)
		{
			Com_Printf("NPCS.NPC %s advancing (enemy_dist=%d)\n", NPCS.NPC->targetname, enemy_dist);
		}
		Jedi_Advance();

		if (NPCS.NPC->enemy != NULL)
		{
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}
	else
	{
		// Mid/close?range behaviour is still gated by the noStrafe timer
		if (TIMER_Done(NPCS.NPC, "noStrafe") == qtrue)
		{
			TIMER_Set(NPCS.NPC, "noStrafe", Q_irand(1000, 2000));

			// Mid-range: controlled advance
			if (enemy_dist > 80)
			{
				NPCS.ucmd.forwardmove = 48;
			}
			// Close range: light pressure + strafing
			else
			{
				if (!Q_irand(0, 4))
				{//start a strafe
					if (Jedi_Strafe(1000, 3000, 0, 4000, qtrue))
					{
						if (d_JediAI.integer)
						{
							Com_Printf("off strafe\n");
						}
					}
				}
				else if (NPCS.NPC->enemy && Jedi_OutsideSaberHoldDistance(NPCS.NPC, NPCS.NPC->enemy))
				{//postpone any strafing for a while
					// 2026-11-10 (DH): only walk in while he is still farther than the hold distance (2026-11-11: body contact);
					// this walk-in used to run at any distance, even with the NPC already in the enemy's body
					NPCS.ucmd.forwardmove = 48;
				}
			}

			// Always face the enemy while advancing/adjusting, if we have one
			if (NPCS.NPC->enemy != NULL)
			{
				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);
			}
		}
	}
	//===END MISSING CODE=================================================================

	// Saber event handling: adjust aggression and saber style based on combat outcomes
	if (NPCS.NPC->client->ps.saberEventFlags != 0)
	{
		int newFlags = NPCS.NPC->client->ps.saberEventFlags;

		// Parried
		if ((NPCS.NPC->client->ps.saberEventFlags & SEF_PARRIED) != 0)
		{
			TIMER_Set(NPCS.NPC, "parryTime", -1);

			if (NPCS.NPC->enemy != NULL &&
				(NPCS.NPC->enemy->client == NULL ||
					PM_SaberInKnockaway(NPCS.NPC->enemy->client->ps.saberMove) == qtrue))
			{
				// Enemy is in a bad state: advance
				Jedi_Aggression(NPCS.NPC, 2);

				if ((NPCS.NPC->client->ps.fd.saberAnimLevel == SS_STRONG
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_MEDIUM
					|| (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DESANN || NPCS.NPC->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_FAST
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPCS.NPC) == qfalse
					&& npc_is_dual_style(NPCS.NPC) == qfalse)
				{
					// Use a faster attack style after a good parry
					Jedi_AdjustSaberAnimLevel(NPCS.NPC, NPCS.NPC->client->ps.fd.saberAnimLevel - 1);
				}
			}
			else
			{
				if (Q_irand(0, 1) == 0)
				{
					Jedi_Aggression(NPCS.NPC, -1);
				}

				if (Q_irand(0, 1) == 0)
				{
					if ((NPCS.NPC->client->ps.fd.saberAnimLevel == SS_STRONG
						|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_MEDIUM
						|| (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DESANN || NPCS.NPC->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
						|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_FAST
						|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_TAVION)
						&& npc_is_staff_style(NPCS.NPC) == qfalse
						&& npc_is_dual_style(NPCS.NPC) == qfalse)
					{
						Jedi_AdjustSaberAnimLevel(NPCS.NPC, NPCS.NPC->client->ps.fd.saberAnimLevel - 1);
					}
				}
			}

			if (d_JediAI.integer != 0 || d_combatinfo.integer != 0 || g_DebugSaberCombat.integer != 0)
			{
				Com_Printf("(%d) PARRY: aggression %d, no parry until %d\n",
					level.time, NPCS.NPCInfo->stats.aggression, NPCS.NPC->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE]); // the real re-parry time (2026-11-09)
			}

			newFlags &= ~SEF_PARRIED;
		}

		// Hit enemy
		if (NPCS.NPC->client->ps.weaponTime == 0 &&
			(NPCS.NPC->client->ps.saberEventFlags & SEF_HITENEMY) != 0)
		{
			if (Q_irand(0, 1) == 0)
			{
				Jedi_Aggression(NPCS.NPC, -1);

				if (d_JediAI.integer != 0)
				{
					Com_Printf("(%d) HIT: agg %d\n", level.time, NPCS.NPCInfo->stats.aggression);
				}

				if (Q_irand(0, 3) == 0 &&
					NPCS.NPCInfo->blockedSpeechDebounceTime < level.time &&
					jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time &&
					NPCS.NPC->painDebounceTime < level.time - 1000)
				{
					if (!npc_is_dark_jedi(NPCS.NPC))
					{
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_ANGER1, EV_ANGER3), 2000);
					}
					else
					{
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 10000);
					}
					jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime = level.time + 13000;
				}
			}

			if (Q_irand(0, 2) == 0)
			{
				if ((NPCS.NPC->client->ps.fd.saberAnimLevel == SS_STRONG
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_MEDIUM
					|| (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DESANN || NPCS.NPC->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_FAST
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPCS.NPC) == qfalse
					&& npc_is_dual_style(NPCS.NPC) == qfalse)
				{
					// After a successful hit, sometimes go to a heavier style
					Jedi_AdjustSaberAnimLevel(NPCS.NPC, NPCS.NPC->client->ps.fd.saberAnimLevel + 1);
				}
			}

			newFlags &= ~SEF_HITENEMY;
		}

		// Blocked while attacking
		if ((NPCS.NPC->client->ps.saberEventFlags & SEF_BLOCKED) != 0)
		{
			// 2026-11-10 (DH): no new swing before the enemy has finished his block (Jedi_WaitForBlockCycle)
			TIMER_Set(NPCS.NPC, "blockedWait", 1500);

			if (PM_SaberInBrokenParry(NPCS.NPC->client->ps.saberMove) == qtrue ||
				NPCS.NPC->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN)
			{
				if (NPCS.NPC->client->ps.saberInFlight == qtrue)
				{
					// Lost saber as well
					Jedi_Aggression(NPCS.NPC, -5);
				}
				else
				{
					Jedi_Aggression(NPCS.NPC, -2);
				}

				if ((NPCS.NPC->client->ps.fd.saberAnimLevel == SS_STRONG
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_MEDIUM
					|| (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DESANN || NPCS.NPC->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_FAST
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPCS.NPC) == qfalse
					&& npc_is_dual_style(NPCS.NPC) == qfalse)
				{
					Jedi_AdjustSaberAnimLevel(NPCS.NPC, NPCS.NPC->client->ps.fd.saberAnimLevel + 1);
				}

				if (d_JediAI.integer != 0 || d_combatinfo.integer != 0 || g_DebugSaberCombat.integer != 0)
				{
					Com_Printf("(%d) KNOCK-BLOCKED: aggression %d\n",
						level.time, NPCS.NPCInfo->stats.aggression);
				}
			}
			else
			{
				if (Q_irand(0, 2) == 0)
				{
					Jedi_Aggression(NPCS.NPC, -1);

					if (d_JediAI.integer != 0 || d_combatinfo.integer != 0 || g_DebugSaberCombat.integer != 0)
					{
						Com_Printf("(%d) BLOCKED: aggression %d\n",
							level.time, NPCS.NPCInfo->stats.aggression);
					}
				}

				if (Q_irand(0, 1) == 0)
				{
					if ((NPCS.NPC->client->ps.fd.saberAnimLevel == SS_STRONG
						|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_MEDIUM
						|| (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DESANN || NPCS.NPC->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
						|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_FAST
						|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_TAVION)
						&& npc_is_staff_style(NPCS.NPC) == qfalse
						&& npc_is_dual_style(NPCS.NPC) == qfalse)
					{
						Jedi_AdjustSaberAnimLevel(NPCS.NPC, NPCS.NPC->client->ps.fd.saberAnimLevel + 1);
					}
				}
			}

			newFlags &= ~SEF_BLOCKED;
		}

		// Deflected a shot
		if ((NPCS.NPC->client->ps.saberEventFlags & SEF_DEFLECTED) != 0)
		{
			newFlags &= ~SEF_DEFLECTED;

			if (Q_irand(0, 3) == 0)
			{
				if ((NPCS.NPC->client->ps.fd.saberAnimLevel == SS_STRONG
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_MEDIUM
					|| (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DESANN || NPCS.NPC->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_FAST
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPCS.NPC) == qfalse
					&& npc_is_dual_style(NPCS.NPC) == qfalse)
				{
					Jedi_AdjustSaberAnimLevel(NPCS.NPC, NPCS.NPC->client->ps.fd.saberAnimLevel - 1);
				}
			}
		}

		// Hit a wall
		if ((NPCS.NPC->client->ps.saberEventFlags & SEF_HITWALL) != 0)
		{
			newFlags &= ~SEF_HITWALL;
		}

		// Hit some other damageable object
		if ((NPCS.NPC->client->ps.saberEventFlags & SEF_HITOBJECT) != 0)
		{
			if (Q_irand(0, 3) == 0)
			{
				if ((NPCS.NPC->client->ps.fd.saberAnimLevel == SS_STRONG
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_MEDIUM
					|| (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DESANN || NPCS.NPC->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_FAST
					|| NPCS.NPC->client->ps.fd.saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(NPCS.NPC) == qfalse
					&& npc_is_dual_style(NPCS.NPC) == qfalse)
				{
					Jedi_AdjustSaberAnimLevel(NPCS.NPC, NPCS.NPC->client->ps.fd.saberAnimLevel - 1);
				}
			}

			newFlags &= ~SEF_HITOBJECT;
		}

		// Commit updated saber event flags
		NPCS.NPC->client->ps.saberEventFlags = newFlags;
	}
}

static void Jedi_CombatIdle(const int enemy_dist)
{
	if (!TIMER_Done(NPCS.NPC, "parryTime"))
	{
		return;
	}
	if (NPCS.NPC->client->ps.saberInFlight)
	{
		//don't do this idle stuff if throwing saber
		return;
	}
	if (NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_RAGE
		|| NPCS.NPC->client->ps.fd.forceRageRecoveryTime > level.time)
	{
		//never taunt while raging or recovering from rage
		return;
	}
	if ((NPCS.NPC->client->NPC_class == CLASS_TAVION && NPCS.NPC->client->weaponGhoul2[1] != NULL))
	{
		//never taunt when holding scepter
		return;
	}
	if (NPCS.NPC->client->saber[0].type == SABER_SITH_SWORD)
	{
		//never taunt when holding sith sword
		return;
	}
	if (enemy_dist >= 64)
	{
		const int chance = 20;

		if (Q_irand(2, chance) < NPCS.NPCInfo->stats.aggression)
		{
			if (TIMER_Done(NPCS.NPC, "chatter"))
			{
				if (enemy_dist > 200
					&& (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDO)
					&& (NPCS.NPC->client->NPC_class != CLASS_REBORN || NPCS.NPC->s.weapon == WP_SABER)
					&& (NPCS.NPC->client->NPC_class != CLASS_SITHLORD || NPCS.NPC->s.weapon == WP_SABER)
					&& NPCS.NPC->client->NPC_class != CLASS_ROCKETTROOPER
					&& (!NPCS.NPC->client->ps.saberHolstered)
					&& !Q_irand(0, 5))
				{
					//taunt even more, turn off the saber
					if (NPCS.NPC->client->ps.fd.saberAnimLevel != SS_STAFF &&
						NPCS.NPC->client->ps.fd.saberAnimLevel != SS_DUAL)
					{
						//those taunts leave saber on
						WP_DeactivateSaber(NPCS.NPC);
					}
					NPCS.NPCInfo->stats.aggression = 3;
					if (NPCS.NPC->client->playerTeam != NPCTEAM_PLAYER && !Q_irand(0, 1))
					{
						TIMER_Set(NPCS.NPC, "chatter", Q_irand(12000, 15000));
						TIMER_Set(NPCS.NPC, "taunting", 12500);
					}
					else
					{
						Jedi_BattleTaunt();
						TIMER_Set(NPCS.NPC, "taunting", Q_irand(12000, 15000));
					}
				}
				else if (Jedi_BattleTaunt())
				{
					//taunt
				}
			}
		}
	}
}

// g_saberAIDefend (SJE SP item 287 round 6, MP port 2026-11-09): while the enemy swings his saber at me from close in,
// defend first instead of swinging back into his attack (an NPC that is attacking can't parry). Always defend against a
// swing spammer (fatigue at the HUD flash level); otherwise hold the guard by skill, 50/65/80/90%, re-rolled every
// 400 ms. A riposte window (perfect parry) still attacks.
extern qboolean WP_SaberClashParryHold(gentity_t* self, const gentity_t* enemy); // wp_saberblocking.cpp / w_saberblocking.c (g_saberClashParry)

static qboolean Jedi_DefendFirst(const int enemy_dist)
{
	static const int hold_chance[4] = { 50, 65, 80, 90 };
	const gentity_t* enemy = NULL;
	const playerState_t* eps = NULL;
	vec3_t enemy_origin = { 0 }, enemy_angles = { 0 };

	if (!g_saberAIDefend.integer)
	{
		return qfalse;
	}
	if (!NPCS.NPC || !NPCS.NPC->client || NPCS.NPC->s.weapon != WP_SABER || NPCS.NPC->client->ps.saberInFlight
		|| NPCS.NPC->client->ps.saberHolstered)
	{
		return qfalse;
	}
	enemy = NPCS.NPC->enemy;
	if (!enemy || !enemy->client || enemy->health <= 0 || enemy->s.weapon != WP_SABER
		|| enemy->client->ps.saberInFlight || enemy->client->ps.saberHolstered == 2)
	{
		return qfalse;
	}
	if (enemy_dist > 48)
	{
		return qfalse;
	}
	if (NPCS.NPC->client->ps.userInt3 & 1 << FLAG_RIPOSTEREADY)
	{// riposte window open: take it
		return qfalse;
	}
	eps = &enemy->client->ps;
	if (!PM_SaberInAttack(eps->saberMove) && !PM_SaberInStart(eps->saberMove) && !PM_SaberInSpecialAttack(eps->torsoAnim))
	{// he isn't swinging
		return qfalse;
	}
	VectorCopy(enemy->r.currentOrigin, enemy_origin);
	VectorCopy(eps->viewangles, enemy_angles);
	if (!InFront(NPCS.NPC->r.currentOrigin, enemy_origin, enemy_angles, 0.3f))
	{// not swinging at me
		return qfalse;
	}
	if (eps->saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH || WP_SaberAISpamming(enemy))
	{// a swing spammer (tired, or 4+ swings in 3 s: spam punish): always guard, let his fatigue break him
		return qtrue;
	}
	if (TIMER_Done(NPCS.NPC, "defendRoll"))
	{
		const int skill = G_DynSkill(g_npcspskill.integer < 0 ? 0 : g_npcspskill.integer > 3 ? 3 : g_npcspskill.integer);
		TIMER_Set(NPCS.NPC, "defendRoll", 400);
		if (Q_irand(1, 100) <= hold_chance[skill])
		{
			TIMER_Set(NPCS.NPC, "defendHold", 400);
			if (d_JediAI.integer || g_DebugSaberCombat.integer)
			{
				Com_Printf("(%d) DEFEND: %s holds guard vs swing (enemy fatigue %d)\n", level.time,
					NPCS.NPC->NPC_type, eps->saberFatigueChainCount);
			}
		}
	}
	return TIMER_Done(NPCS.NPC, "defendHold") ? qfalse : qtrue;
}

// 2026-11-10 (as SP; DH: NPCs must not swing spam; a blocked NPC may not swing again before the player has finished
// his block animation cycle). Jedi_CombatTimersUpdate starts "blockedWait" (at most 1.5 s) when the NPC's swing was
// blocked (SEF_BLOCKED). While it runs and the enemy is still in his parry, knockaway, reflect or block bounce (or a
// block is about to start), Jedi_AttackDecide does not attack and NPC_BSJedi_Default takes the attack button away.
static qboolean Jedi_EnemyInBlockCycle(const gentity_t* enemy)
{
	const playerState_t* eps = NULL;
	if (!enemy || !enemy->client || enemy->health <= 0)
	{
		return qfalse;
	}
	eps = &enemy->client->ps;

	if (eps->saberBlocked != BLOCKED_NONE && eps->saberBlocked != BLOCKED_PARRY_BROKEN)
	{//his block is about to start
		return qtrue;
	}
	return PM_SaberInParry(eps->saberMove) || PM_SaberInKnockaway(eps->saberMove)
		|| PM_SaberInReflect(eps->saberMove) || PM_SaberInBounce(eps->saberMove) ? qtrue : qfalse;
}

static qboolean Jedi_WaitForBlockCycle(void)
{
	if (!NPCS.NPC || !NPCS.NPC->client || TIMER_Done(NPCS.NPC, "blockedWait"))
	{
		return qfalse;
	}
	return Jedi_EnemyInBlockCycle(NPCS.NPC->enemy);
}

static void Jedi_HoldSwingForBlockCycle(void)
{
	if ((NPCS.ucmd.buttons & BUTTON_ATTACK) && Jedi_WaitForBlockCycle())
	{
		NPCS.ucmd.buttons &= ~BUTTON_ATTACK;

		if ((d_JediAI.integer || g_DebugSaberCombat.integer) && TIMER_Done(NPCS.NPC, "blockedWaitDebug"))
		{
			TIMER_Set(NPCS.NPC, "blockedWaitDebug", 500);
			Com_Printf(S_COLOR_GREEN"%s: blocked, waits for the enemy's block to finish\n", NPCS.NPC->NPC_type);
		}
	}
}

// g_saberAIRhythm (2026-11-22, AI audit item 8; archived, 1 = on): saber NPCs fight in strings of 2-3 swings, then
// pause 0.7-1.3 s (guard up, footwork) instead of chaining swing after swing, which gives the player the timing
// windows of a movie duel. The canned "cinematic combo" (JediExecuteCombo) wrote all its moves into saberMove in one
// frame, so only the last one counted; with the rhythm on it starts such a string instead. 0 = the old behaviour.
static int jedi_rhythm_move[MAX_GENTITIES];
static int jedi_rhythm_count[MAX_GENTITIES];
static int jedi_rhythm_want[MAX_GENTITIES];

static qboolean Jedi_RhythmOn(void)
{
#ifdef SP_GAME
	static cvar_t* cv = NULL;
	if (!cv)
	{
		cv = gi.cvar("g_saberAIRhythm", "1", CVAR_ARCHIVE);
	}
	return cv && cv->integer ? qtrue : qfalse;
#else
	static vmCvar_t cv;
	static qboolean registered = qfalse;
	if (!registered)
	{
		trap->Cvar_Register(&cv, "g_saberAIRhythm", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	else
	{
		trap->Cvar_Update(&cv);
	}
	return cv.integer ? qtrue : qfalse;
#endif
}

// qtrue: hold the next swing (the pause after a string of swings)
static qboolean Jedi_RhythmHold(gentity_t* self)
{
	int n = 0, move = 0;

	if (!Jedi_RhythmOn() || !self || !self->client || self->s.number < 0 || self->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	n = self->s.number;
	move = self->client->ps.saberMove;
	if (move != jedi_rhythm_move[n])
	{
		if (PM_SaberInAttack(move))
		{
			jedi_rhythm_count[n]++;
		}
		jedi_rhythm_move[n] = move;
	}
	if (!jedi_rhythm_want[n])
	{
		jedi_rhythm_want[n] = Q_irand(2, 3);
	}
	if (jedi_rhythm_count[n] >= jedi_rhythm_want[n])
	{
		jedi_rhythm_count[n] = 0;
		jedi_rhythm_want[n] = 0;
		TIMER_Set(self, "rhythmPause", Q_irand(700, 1300));
	}
	return TIMER_Done(self, "rhythmPause") ? qfalse : qtrue;
}

static qboolean Jedi_AttackDecide(const int enemy_dist)
{
	if (Jedi_WaitForBlockCycle())
	{//blocked: wait for the enemy's block to finish (2026-11-10)
		return qfalse;
	}

	if (!TIMER_Done(NPCS.NPC, "allyJediDelay"))
	{
		return qfalse;
	}

	// New: never touch NPCS.NPC->enemy if it's NULL
	if (!NPCS.NPC->enemy)
	{
		return qfalse;
	}

	if (Jedi_CultistDestroyer(NPCS.NPC))
	{
		//destroyer
		if (enemy_dist <= 32)
		{
			//go boom!
			NPCS.NPC->flags |= FL_GODMODE;
			NPCS.NPC->takedamage = qfalse;

			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_FORCE_RAGE, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			NPCS.NPC->client->ps.fd.forcePowersActive |= 1 << FP_RAGE;
			NPCS.NPC->painDebounceTime = NPCS.NPC->useDebounceTime = level.time + NPCS.NPC->client->ps.torsoTimer;
			return qtrue;
		}
		return qfalse;
	}

	// Guard all client access
	if (NPCS.NPC->enemy->client &&
		NPCS.NPC->enemy->s.weapon == WP_SABER &&
		NPCS.NPC->enemy->client->ps.saberLockTime > level.time &&
		NPCS.NPC->client->ps.saberLockTime < level.time)
	{
		//enemy is in a saberLock and we are not
		return qfalse;
	}

	if (NPCS.NPC->client->ps.saberEventFlags & SEF_LOCK_WON)
	{
		//we won a saber lock, press the advantage with an attack!
		int chance = 0;
		if (NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
		{
			//desann and luke
			chance = 20;
		}
		else if (NPCS.NPC->client->NPC_class == CLASS_TAVION
			|| NPCS.NPC->client->NPC_class == CLASS_ALORA)
		{
			//tavion
			chance = 10;
		}
		else if (NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER)
		{
			//shadowtrooper
			chance = 10;
		}
		else if (NPCS.NPC->client->NPC_class == CLASS_REBORN)
		{
			//fencer
			chance = 5;
		}
		else
		{
			chance = NPCS.NPCInfo->rank;
		}

		if (Q_irand(0, 30) < chance)
		{
			//based on skill with some randomness
			NPCS.NPC->client->ps.saberEventFlags &= ~SEF_LOCK_WON; //clear this now that we are using the opportunity
			TIMER_Set(NPCS.NPC, "noRetreat", Q_irand(500, 2000));
			NPCS.NPC->client->ps.weaponTime = NPCS.NPCInfo->shotTime = NPCS.NPC->attackDebounceTime = 0;
			NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
			WeaponThink();
			return qtrue;
		}
	}

	if (Jedi_DefendFirst(enemy_dist))
	{// g_saberAIDefend: guard against his swing, don't attack into it
		return qfalse;
	}
	if (NPCS.NPC->enemy && WP_SaberClashParryHold(NPCS.NPC, NPCS.NPC->enemy))
	{// g_saberClashParry (2026-12-12): a run of clashes: guard for his next swing instead of swinging into it
		return qfalse;
	}
	// g_saberAIFinisher (2026-11-22): the enemy is worn down (30 or fewer block points, or fatigue at the HUD flash level):
	// go for the kill straight out of a parry / knockaway
	if (WP_SaberAIFinisherOn() && NPCS.NPC->enemy && NPCS.NPC->enemy->client
		&& (NPCS.NPC->enemy->client->ps.fd.blockPoints <= BLOCKPOINTS_THIRTY
			|| NPCS.NPC->enemy->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
		&& (PM_SaberInParry(NPCS.NPC->client->ps.saberMove) || PM_SaberInKnockaway(NPCS.NPC->client->ps.saberMove))
		&& NPCS.NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN
		&& NPCS.NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY
		&& !(NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE))
	{
		NPCS.NPC->client->ps.weaponTime = 0;
		NPCS.NPCInfo->shotTime = 0;
		NPCS.NPC->attackDebounceTime = 0;
		NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
		WeaponThink();
		return qtrue;
	}

	// g_saberAITurtleBreak: a player who has held block for 4.5 s gets a force push (8-12 s apart)
	if (WP_SaberAITurtleTime(NPCS.NPC->enemy) >= 4500 && TIMER_Done(NPCS.NPC, "turtleBreakPush")
		&& NPCS.NPC->client->ps.fd.forcePowersKnown & 1 << FP_PUSH && enemy_dist < 128
		&& !(NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE))
	{
		TIMER_Set(NPCS.NPC, "turtleBreakPush", Q_irand(8000, 12000));
		ForceThrow(NPCS.NPC, qfalse);
		return qtrue;
	}
	// g_saberAIRhythm: the pause after a string of 2-3 swings (a riposte window still attacks)
	if (Jedi_RhythmHold(NPCS.NPC) && !(NPCS.NPC->client->ps.userInt3 & 1 << FLAG_RIPOSTEREADY))
	{
		return qfalse;
	}

	if (g_npcspskill.integer > 1 &&
		NPCS.NPC->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_1 &&
		NPCS.NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY &&
		NPCS.NPC->enemy &&
		NPCS.NPC->enemy->client &&
		NPCS.NPC->enemy->client->ps.fd.blockPoints > BLOCKPOINTS_HALF)
	{// smart NPCs can try to attack right out of a parry or knockaway if their enemy has high blockpoints
		if ((PM_SaberInParry(NPCS.NPC->client->ps.saberMove) ||
			PM_SaberInKnockaway(NPCS.NPC->client->ps.saberMove)) &&
			!npc_is_staff_style(NPCS.NPC) &&
			!npc_is_dual_style(NPCS.NPC) &&
			NPCS.NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			// try to attack straight from a parry
			NPCS.NPC->client->ps.weaponTime = 0;
			NPCS.NPCInfo->shotTime = 0;
			NPCS.NPC->attackDebounceTime = 0;
			NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
			Jedi_AdjustSaberAnimLevel(NPCS.NPC, Q_irand(SS_FAST, SS_MEDIUM)); // cinematic, harder hit to chew through block points
			WeaponThink();
			return qtrue;
		}
	}

	//try to hit them if we can
	if (!enemy_in_striking_range)
	{
		return qfalse;
	}

	if (!TIMER_Done(NPCS.NPC, "parryTime"))
	{
		return qfalse;
	}

	if (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE)
	{
		//not allowed to attack
		return qfalse;
	}

	if (!(NPCS.ucmd.buttons & BUTTON_ATTACK)
		&& !(NPCS.ucmd.buttons & BUTTON_ALT_ATTACK)
		&& !(NPCS.ucmd.buttons & BUTTON_FORCEPOWER))
	{
		//not already attacking
		if (CanShoot(NPCS.NPC->enemy, NPCS.NPC))
		{
			if (NPCS.NPC->s.weapon == WP_SABER)
			{
				//Try to attack
				Jedi_FaceEnemy(qtrue);

				if (!PM_SaberInAttack(NPCS.NPC->client->ps.saberMove) && !Jedi_SaberBusy(NPCS.NPC))
				{
					if (NPCS.NPC->health <= 30
						|| NPCS.NPC->client->ps.fd.forcePower < BLOCKPOINTS_THIRTY
						|| NPCS.NPC->client->ps.fd.blockPoints < BLOCKPOINTS_THIRTY)
					{
						// Back away while attacking...
						const int rand = irand(0, 100);

						if (rand < 20)
						{
							NPCS.NPC->client->pers.cmd.rightmove = 64;
						}
						else if (rand < 40)
						{
							NPCS.NPC->client->pers.cmd.rightmove = -64;
						}

						WeaponThink();

						if (rand > 90)
						{
							// Do a lunge, etc occasionally...
							NPCS.NPC->client->pers.cmd.upmove = -127;
							NPCS.NPC->client->pers.cmd.buttons |= BUTTON_ATTACK;
						}
					}
					else
					{
						const int rand = irand(0, 100);

						Jedi_Advance();

						if (rand < 20)
						{
							NPCS.NPC->client->pers.cmd.rightmove = 64;
						}
						else if (rand < 40)
						{
							NPCS.NPC->client->pers.cmd.rightmove = -64;
						}

						WeaponThink();

						if (rand > 90
							&& NPCS.NPC->client->ps.fd.blockPoints < BLOCKPOINTS_HALF)
						{
							// Do a lunge, etc occasionally...
							NPCS.NPC->client->pers.cmd.upmove = -127;
							NPCS.NPC->client->pers.cmd.buttons |= BUTTON_ATTACK;
						}
					}
				}
				else
				{
					//Try to attack
					WeaponThink();
				}
			}
			else
			{
				//Try to attack
				if (NPCS.NPC->health <= 30
					|| NPCS.NPC->client->ps.fd.forcePower < BLOCKPOINTS_THIRTY
					|| NPCS.NPC->client->ps.fd.blockPoints < BLOCKPOINTS_THIRTY
					|| NPCS.NPC->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HEAVYER)
				{
					// Back away while attacking...
					const int rand = irand(0, 100);

					if (!NPC_IsJedi(NPCS.NPC) && NPCS.NPC->client->ps.weapon != WP_SABER)
					{
						// non Jedi handle their own attack/retreats...
						Jedi_Retreat();
					}

					if (npc_force_master(NPCS.NPC) && NPCS.NPC->client->ps.weapon != WP_SABER)
					{
						// non Jedi handle their own attack/retreats...
						Jedi_Retreat();
					}

					if (rand < 20)
					{
						NPCS.NPC->client->pers.cmd.rightmove = 64;
					}
					else if (rand < 40)
					{
						NPCS.NPC->client->pers.cmd.rightmove = -64;
					}

					WeaponThink();
				}
			}
		}
		else
		{
			//Try to attack
			WeaponThink();
		}
	}

	if (NPCS.ucmd.buttons & BUTTON_ATTACK && !NPC_Jumping())
	{
		//attacking
		if (!NPCS.ucmd.rightmove)
		{
			//not already strafing
			if (!Q_irand(0, 3))
			{
				//25% chance of doing this
				vec3_t right = { 0 }, dir2enemy = { 0 };

				AngleVectors(NPCS.NPC->r.currentAngles, NULL, right, NULL);
				VectorSubtract(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentAngles, dir2enemy);
				if (DotProduct(right, dir2enemy) > 0)
				{
					//he's to my right, strafe left
					if (NPC_MoveDirClear(NPCS.ucmd.forwardmove, -127, qfalse))
					{
						NPCS.ucmd.rightmove = -127;
						VectorClear(NPCS.NPC->client->ps.moveDir);
					}
				}
				else
				{
					//he's to my left, strafe right
					if (NPC_MoveDirClear(NPCS.ucmd.forwardmove, 127, qfalse))
					{
						NPCS.ucmd.rightmove = 127;
						VectorClear(NPCS.NPC->client->ps.moveDir);
					}
				}
			}
		}
		return qtrue;
	}

	return qfalse;
}

static qboolean Jedi_Jump(vec3_t dest, const int goal_ent_num)
{
	if (qtrue)
	{
		float shot_speed = 300, best_impact_dist = Q3_INFINITE; //fireSpeed,
		vec3_t shot_vel = { 0 }, fail_case = { 0 };
		trace_t trace = { 0 };
		trajectory_t tr = { 0 };
		int hit_count = 0;
		const int max_hits = 7;
		vec3_t bottom = { 0 };

		while (hit_count < max_hits)
		{
			vec3_t target_dir = { 0 };
			VectorSubtract(dest, NPCS.NPC->r.currentOrigin, target_dir);
			const float target_dist = VectorNormalize(target_dir);

			VectorScale(target_dir, shot_speed, shot_vel);
			float travel_time = target_dist / shot_speed;
			shot_vel[2] += travel_time * 0.5 * NPCS.NPC->client->ps.gravity;

			if (!hit_count)
			{
				//save the first one as the worst case scenario
				VectorCopy(shot_vel, fail_case);
			}

			if (qtrue)
			{
				vec3_t last_pos = { 0 };
				const int time_step = 500;
				//do a rough trace of the path
				qboolean blocked = qfalse;

				VectorCopy(NPCS.NPC->r.currentOrigin, tr.trBase);
				VectorCopy(shot_vel, tr.trDelta);
				tr.trType = TR_GRAVITY;
				tr.trTime = level.time;
				travel_time *= 1000.0f;
				VectorCopy(NPCS.NPC->r.currentOrigin, last_pos);

				for (int elapsed_time = time_step; elapsed_time < floor(travel_time) + time_step; elapsed_time +=
					time_step)
				{
					vec3_t test_pos = { 0 };
					if ((float)(elapsed_time) > travel_time)
					{
						//cap it
						elapsed_time = floor(travel_time);
					}
					BG_EvaluateTrajectory(&tr, level.time + elapsed_time, test_pos);
					if (test_pos[2] < last_pos[2])
					{
						//going down, ignore botclip
						trap->Trace(&trace, last_pos, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, test_pos, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
					}
					else
					{
						//going up, check for botclip
						trap->Trace(&trace, last_pos, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, test_pos, NPCS.NPC->s.number, NPCS.NPC->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
					}

					if (trace.allsolid || trace.startsolid)
					{
						blocked = qtrue;
						break;
					}
					if (trace.fraction < 1.0f)
					{
						//hit something
						if (trace.entityNum == goal_ent_num)
						{
							break;
						}
						if (trace.contents & CONTENTS_BOTCLIP)
						{
							//hit a do-not-enter brush
							blocked = qtrue;
							break;
						}
						if (trace.plane.normal[2] > 0.7 && DistanceSquared(trace.endpos, dest) < 4096)
							//hit within 64 of desired location, should be okay
						{
							//close enough!
							break;
						}
						const float impact_dist = DistanceSquared(trace.endpos, dest);
						if (impact_dist < best_impact_dist)
						{
							best_impact_dist = impact_dist;
							VectorCopy(shot_vel, fail_case);
						}
						blocked = qtrue;
						break;
					}
					if (elapsed_time == floor(travel_time))
					{
						//reached end, all clear
						if (trace.fraction >= 1.0f)
						{
							VectorCopy(trace.endpos, bottom);
							bottom[2] -= 128;
							trap->Trace(&trace, trace.endpos, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, bottom, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
							if (trace.fraction >= 1.0f)
							{
								//would fall too far
								blocked = qtrue;
							}
						}
						break;
					}
					//all clear, try next slice
					VectorCopy(test_pos, last_pos);
				}
				if (blocked)
				{
					hit_count++;
					shot_speed = 300 + (hit_count - 2) * 100;
					if (hit_count >= 2)
					{
						//skip 300 since that was the first value we tested
						shot_speed += 100;
					}
				}
				else
				{
					//made it!
					break;
				}
			}
		}

		if (hit_count >= max_hits)
		{
			VectorCopy(fail_case, NPCS.NPC->client->ps.velocity);
		}
		VectorCopy(shot_vel, NPCS.NPC->client->ps.velocity);
	}
	return qtrue;
}

static qboolean Jedi_TryJump(const gentity_t* goal)
{
	if (NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
	{
		return qfalse;
	}
	if (TIMER_Done(NPCS.NPC, "jumpChaseDebounce"))
	{
		if (!goal->client || goal->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			if (!PM_InKnockDown(&NPCS.NPC->client->ps) && !PM_InRoll(&NPCS.NPC->client->ps))
			{
				//enemy is on terra firma
				vec3_t goal_diff = { 0 };
				VectorSubtract(goal->r.currentOrigin, NPCS.NPC->r.currentOrigin, goal_diff);
				const float goal_z_diff = goal_diff[2];
				goal_diff[2] = 0;
				const float goal_xy_dist = VectorNormalize(goal_diff);
				if (goal_xy_dist < 550 && goal_z_diff > -400)
				{
					qboolean debounce = qfalse;
					if (NPCS.NPC->health < 150 && (NPCS.NPC->health < 30 && goal_z_diff < 0 || goal_z_diff < -128))
					{
						//don't jump, just walk off... doesn't help with ledges, though
						debounce = qtrue;
					}
					else if (goal_z_diff < 32 && goal_xy_dist < 200)
					{
						//what is their ideal jump height?
						NPCS.ucmd.upmove = 127;
						debounce = qtrue;
					}
					else
					{
						if (goal_z_diff > 0 || goal_xy_dist > 128)
						{
							//Fake a force-jump
							//Screw it, just do my own calc & throw
							vec3_t dest = { 0 };
							VectorCopy(goal->r.currentOrigin, dest);
							if (goal == NPCS.NPC->enemy)
							{
								int side_try = 0;
								while (side_try < 10)
								{
									//FIXME: make it so it doesn't try the same spot again?
									if (Q_irand(0, 1))
									{
										dest[0] += NPCS.NPC->enemy->r.maxs[0] * 1.25;
									}
									else
									{
										dest[0] += NPCS.NPC->enemy->r.mins[0] * 1.25;
									}
									if (Q_irand(0, 1))
									{
										dest[1] += NPCS.NPC->enemy->r.maxs[1] * 1.25;
									}
									else
									{
										dest[1] += NPCS.NPC->enemy->r.mins[1] * 1.25;
									}
									trace_t trace = { 0 };
									vec3_t bottom = { 0 };
									VectorCopy(dest, bottom);
									bottom[2] -= 128;
									trap->Trace(&trace, dest, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, bottom, goal->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
									if (trace.fraction < 1.0f)
									{
										//hit floor, okay to land here
										break;
									}
									side_try++;
								}
								if (side_try >= 10)
								{
									//screw it, just jump right at him?
									VectorCopy(goal->r.currentOrigin, dest);
								}
							}
							if (Jedi_Jump(dest, goal->s.number))
							{
								{
									int jump_anim = 0;
									if ((NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
										NPCS.NPC->client->NPC_class == CLASS_MANDO)
										|| (NPCS.NPCInfo->rank != RANK_CREWMAN && NPCS.NPCInfo->rank <= RANK_LT_JG))
									{
										//can't do acrobatics
										jump_anim = BOTH_FORCEJUMP1;
									}
									else
									{
										jump_anim = BOTH_FLIP_F;
									}
									NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, jump_anim,
										SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}

								NPCS.NPC->client->ps.fd.forceJumpZStart = NPCS.NPC->r.currentOrigin[2];
								NPCS.NPC->client->ps.pm_flags |= PMF_JUMPING;

								NPCS.NPC->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
								NPCS.NPC->client->ps.fd.forcePowersActive |= 1 << FP_LEVITATION;

								if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
									NPCS.NPC->client->NPC_class == CLASS_MANDO)
								{
									G_SoundOnEnt(NPCS.NPC, CHAN_ITEM, "sound/boba/jeton.wav");
									NPCS.NPC->client->jetPackTime = level.time + Q_irand(1000, 3000);
								}
								else
								{
									if (NPCS.NPC->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
									{
										//short burst
										G_SoundOnEnt(NPCS.NPC, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
									}
									else
									{
										//holding it
										G_SoundOnEnt(NPCS.NPC, CHAN_BODY, "sound/weapons/force/jump.mp3");
									}
								}

								TIMER_Set(NPCS.NPC, "forceJumpChasing", Q_irand(2000, 3000));
								debounce = qtrue;
							}
						}
					}
					if (debounce)
					{
						//Don't jump again for another 2 to 5 seconds
						TIMER_Set(NPCS.NPC, "jumpChaseDebounce", Q_irand(2000, 5000));
						NPCS.ucmd.forwardmove = 127;
						VectorClear(NPCS.NPC->client->ps.moveDir);
						TIMER_Set(NPCS.NPC, "duck", -level.time);
						return qtrue;
					}
				}
			}
		}
	}
	return qfalse;
}

static qboolean Jedi_Jumping(const gentity_t* goal)
{
	if (!TIMER_Done(NPCS.NPC, "forceJumpChasing") && goal)
	{
		//force-jumping at the enemy
		if (!(NPCS.NPC->client->ps.pm_flags & PMF_JUMPING))
		{
			//landed
			TIMER_Set(NPCS.NPC, "forceJumpChasing", 0);
		}
		else
		{
			NPC_FaceEntity(goal, qtrue);
			return qtrue;
		}
	}
	return qfalse;
}

static void Jedi_CheckEnemyMovement(const float enemy_dist)
{
	if (!NPCS.NPC->enemy || !NPCS.NPC->enemy->client)
	{
		return;
	}

	if (!(NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER))
	{
		if (PM_KickingAnim(NPCS.NPC->enemy->client->ps.legsAnim)
			&& NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
			//FIXME: I'm relatively close to him
			&& (NPCS.NPC->enemy->client->ps.legsAnim == BOTH_A7_KICK_RL
				|| NPCS.NPC->enemy->client->ps.legsAnim == BOTH_A7_KICK_BF
				|| NPCS.NPC->enemy->client->ps.legsAnim == BOTH_A7_KICK_S
				|| NPCS.NPC->enemy->enemy && NPCS.NPC->enemy->enemy == NPCS.NPC)
			)
		{
			//run into the kick!
			NPCS.ucmd.forwardmove = NPCS.ucmd.rightmove = NPCS.ucmd.upmove = 0;
			VectorClear(NPCS.NPC->client->ps.moveDir);
			Jedi_Advance();
		}
		else if (NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_A7_HILT
			|| NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_SLAP_R
			|| NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_SLAP_L
			&& NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//run into the hilt bash
			//FIXME : only if in front!
			NPCS.ucmd.forwardmove = NPCS.ucmd.rightmove = NPCS.ucmd.upmove = 0;
			VectorClear(NPCS.NPC->client->ps.moveDir);
			Jedi_Advance();
		}
		else if ((NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_A6_FB
			|| NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_A6_LR)
			&& NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//run into the attack
			//FIXME : only if on R/L or F/B?
			NPCS.ucmd.forwardmove = NPCS.ucmd.rightmove = NPCS.ucmd.upmove = 0;
			VectorClear(NPCS.NPC->client->ps.moveDir);
			Jedi_Advance();
		}
		else if (NPCS.NPC->enemy->enemy && NPCS.NPC->enemy->enemy == NPCS.NPC)
		{
			//enemy is mad at *me*
			if (NPCS.NPC->enemy->client->ps.legsAnim == BOTH_JUMPFLIPSLASHDOWN1
				|| NPCS.NPC->enemy->client->ps.legsAnim == BOTH_JUMPFLIPSTABDOWN
				|| NPCS.NPC->enemy->client->ps.legsAnim == BOTH_FLIP_ATTACK7)
			{
				//enemy is flipping over me
				if (Q_irand(0, NPCS.NPCInfo->rank) < RANK_LT)
				{
					//be nice and stand still for him...
					NPCS.ucmd.forwardmove = NPCS.ucmd.rightmove = NPCS.ucmd.upmove = 0;
					VectorClear(NPCS.NPC->client->ps.moveDir);
					NPCS.NPC->client->ps.fd.forceJumpCharge = 0;
					TIMER_Set(NPCS.NPC, "strafeLeft", -1);
					TIMER_Set(NPCS.NPC, "strafeRight", -1);
					TIMER_Set(NPCS.NPC, "noStrafe", Q_irand(500, 1000));
					TIMER_Set(NPCS.NPC, "movenone", Q_irand(500, 1000));
					TIMER_Set(NPCS.NPC, "movecenter", Q_irand(500, 1000));
				}
			}
			else if (NPCS.NPC->enemy->client->ps.legsAnim == BOTH_WALL_FLIP_BACK1
				|| NPCS.NPC->enemy->client->ps.legsAnim == BOTH_WALL_FLIP_RIGHT
				|| NPCS.NPC->enemy->client->ps.legsAnim == BOTH_WALL_FLIP_LEFT
				|| NPCS.NPC->enemy->client->ps.legsAnim == BOTH_WALL_RUN_LEFT_FLIP
				|| NPCS.NPC->enemy->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT_FLIP)
			{
				//he's flipping off a wall
				if (NPCS.NPC->enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
				{
					//still in air
					if (enemy_dist < 256)
					{
						//close
						if (Q_irand(0, NPCS.NPCInfo->rank) < RANK_LT)
						{
							//be nice and stand still for him...
							//stop current movement
							NPCS.ucmd.forwardmove = NPCS.ucmd.rightmove = NPCS.ucmd.upmove = 0;
							VectorClear(NPCS.NPC->client->ps.moveDir);
							NPCS.NPC->client->ps.fd.forceJumpCharge = 0;
							TIMER_Set(NPCS.NPC, "strafeLeft", -1);
							TIMER_Set(NPCS.NPC, "strafeRight", -1);
							TIMER_Set(NPCS.NPC, "noStrafe", Q_irand(500, 1000));
							TIMER_Set(NPCS.NPC, "noturn", Q_irand(250, 500) * (3 - g_npcspskill.integer));

							vec3_t enemyFwd = { 0 }, dest = { 0 }, dir = { 0 };

							VectorCopy(NPCS.NPC->enemy->client->ps.velocity, enemyFwd);
							VectorNormalize(enemyFwd);
							VectorMA(NPCS.NPC->enemy->r.currentOrigin, -64, enemyFwd, dest);
							VectorSubtract(dest, NPCS.NPC->r.currentOrigin, dir);
							if (VectorNormalize(dir) > 32)
							{
								G_UcmdMoveForDir(NPCS.NPC, &NPCS.ucmd, dir);
							}
							else
							{
								TIMER_Set(NPCS.NPC, "movenone", Q_irand(500, 1000));
								TIMER_Set(NPCS.NPC, "movecenter", Q_irand(500, 1000));
							}
						}
					}
				}
			}
			else if (NPCS.NPC->enemy->client->ps.legsAnim == BOTH_A2_STABBACK1 ||
				NPCS.NPC->enemy->client->ps.legsAnim == BOTH_A2_STABBACK1B)
			{
				//he's stabbing backwards
				if (enemy_dist < 256 && enemy_dist > 64)
				{
					//close
					if (!InFront(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->enemy->r.currentAngles, 0.0f))
					{
						//behind him
						if (!Q_irand(0, NPCS.NPCInfo->rank))
						{
							//be nice and stand still for him...
							//stop current movement
							NPCS.ucmd.forwardmove = NPCS.ucmd.rightmove = NPCS.ucmd.upmove = 0;
							VectorClear(NPCS.NPC->client->ps.moveDir);
							NPCS.NPC->client->ps.fd.forceJumpCharge = 0;
							TIMER_Set(NPCS.NPC, "strafeLeft", -1);
							TIMER_Set(NPCS.NPC, "strafeRight", -1);
							TIMER_Set(NPCS.NPC, "noStrafe", Q_irand(500, 1000));

							vec3_t enemyFwd = { 0 }, dest = { 0 }, dir = { 0 };

							AngleVectors(NPCS.NPC->enemy->r.currentAngles, enemyFwd, NULL, NULL);
							VectorMA(NPCS.NPC->enemy->r.currentOrigin, -32, enemyFwd, dest);
							VectorSubtract(dest, NPCS.NPC->r.currentOrigin, dir);
							if (VectorNormalize(dir) > 64)
							{
								G_UcmdMoveForDir(NPCS.NPC, &NPCS.ucmd, dir);
							}
							else
							{
								TIMER_Set(NPCS.NPC, "movenone", Q_irand(500, 1000));
								TIMER_Set(NPCS.NPC, "movecenter", Q_irand(500, 1000));
							}
						}
					}
				}
			}
		}
	}
}

static void Jedi_CheckJumps(void)
{
	if (NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
	{
		NPCS.NPC->client->ps.fd.forceJumpCharge = 0;
		NPCS.ucmd.upmove = 0;
		return;
	}
	vec3_t jump_vel = { 0, 0, 0 };

	if (NPCS.NPC->client->ps.fd.forceJumpCharge)
	{
		WP_GetVelocityForForceJump(NPCS.NPC, jump_vel, &NPCS.ucmd);
	}
	else if (NPCS.ucmd.upmove > 0)
	{
		VectorCopy(NPCS.NPC->client->ps.velocity, jump_vel);
		jump_vel[2] = JUMP_VELOCITY;
	}
	else
	{
		return;
	}
	if (!jump_vel[0] && !jump_vel[1])
	{
		return;
	}
	//Now predict where this is going
	//in steps, keep evaluating the trajectory until the new z pos is <= than current z pos, trace down from there
	trace_t trace = { 0 };
	trajectory_t tr = { 0 };
	vec3_t last_pos = { 0 }, bottom = { 0 };

	VectorCopy(NPCS.NPC->r.currentOrigin, tr.trBase);
	VectorCopy(jump_vel, tr.trDelta);
	tr.trType = TR_GRAVITY;
	tr.trTime = level.time;
	VectorCopy(NPCS.NPC->r.currentOrigin, last_pos);

	//This may be kind of wasteful, especially on long throws... use larger steps?  Divide the travelTime into a certain hard number of slices?  Trace just to apex and down?
	for (int elapsed_time = 500; elapsed_time <= 4000; elapsed_time += 500)
	{
		vec3_t test_pos = { 0 };
		BG_EvaluateTrajectory(&tr, level.time + elapsed_time, test_pos);
		if (test_pos[2] < last_pos[2])
		{
			//going down, don't check for BOTCLIP
			trap->Trace(&trace, last_pos, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, test_pos, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0); //FIXME: include CONTENTS_BOTCLIP?
		}
		else
		{
			//going up, check for BOTCLIP
			trap->Trace(&trace, last_pos, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, test_pos, NPCS.NPC->s.number, NPCS.NPC->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
		}
		if (trace.allsolid || trace.startsolid)
		{
			goto jump_unsafe;
		}
		if (trace.fraction < 1.0f)
		{
			//hit something
			if (trace.contents & CONTENTS_BOTCLIP)
			{
				//hit a do-not-enter brush
				goto jump_unsafe;
			}
			//FIXME: trace through func_glass?
			break;
		}
		VectorCopy(test_pos, last_pos);
	}
	//okay, reached end of jump, now trace down from here for a floor
	VectorCopy(trace.endpos, bottom);
	if (bottom[2] > NPCS.NPC->r.currentOrigin[2])
	{
		//only care about dist down from current height or lower
		bottom[2] = NPCS.NPC->r.currentOrigin[2];
	}
	else if (NPCS.NPC->r.currentOrigin[2] - bottom[2] > 400)
	{
		//whoa, long drop, don't do it!
		//probably no floor at end of jump, so don't jump
		goto jump_unsafe;
	}
	bottom[2] -= 128;
	trap->Trace(&trace, trace.endpos, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, bottom, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
	if (trace.allsolid || trace.startsolid || trace.fraction < 1.0f)
	{
		//hit ground!
		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			//landed on an ent
			const gentity_t* groundEnt = &g_entities[trace.entityNum];
			if (groundEnt->r.svFlags & SVF_GLASS_BRUSH)
			{
				//don't land on breakable glass!
				goto jump_unsafe;
			}
		}
		return;
	}
jump_unsafe:
	//probably no floor at end of jump, so don't jump
	NPCS.NPC->client->ps.fd.forceJumpCharge = 0;
	NPCS.ucmd.upmove = 0;
}

extern qboolean NPC_TryJump_Pos(const vec3_t pos, float max_xy_dist, float max_z_diff);

void RT_CheckJump(void)
{
	int jump_ent_num = ENTITYNUM_NONE;
	vec3_t jump_pos = { 0, 0, 0 };

	if (!NPCS.NPCInfo->goalEntity)
	{
		if (NPCS.NPC->enemy)
		{
			//FIXME: debounce this?
			if (TIMER_Done(NPCS.NPC, "roamTime")
				&& Q_irand(0, 9))
			{
				//okay to try to find another spot to be
				int cp_flags = CP_CLEAR | CP_HAS_ROUTE; //must have a clear shot at enemy
				const float enemy_dist_sq = DistanceHorizontalSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);
				//FIXME: base these ranges on weapon
				if (enemy_dist_sq > 2048 * 2048)
				{
					//hmm, close in?
					cp_flags |= CP_APPROACH_ENEMY;
				}
				else if (enemy_dist_sq < 256 * 256)
				{
					//back off!
					cp_flags |= CP_RETREAT;
				}
				int send_flags = cp_flags;
				int cp = NPC_FindCombatPointRetry(NPCS.NPC->r.currentOrigin,
					NPCS.NPC->r.currentOrigin,
					NPCS.NPC->r.currentOrigin,
					&send_flags,
					256,
					NPCS.NPCInfo->lastFailedCombatPoint);
				if (cp == -1)
				{
					//try again, no route needed since we can rocket-jump to it!
					cp_flags &= ~CP_HAS_ROUTE;
					cp = NPC_FindCombatPointRetry(NPCS.NPC->r.currentOrigin,
						NPCS.NPC->r.currentOrigin,
						NPCS.NPC->r.currentOrigin,
						&cp_flags,
						256,
						NPCS.NPCInfo->lastFailedCombatPoint);
				}
				if (cp != -1)
				{
					NPC_SetMoveGoal(NPCS.NPC, level.combatPoints[cp].origin, 8, qtrue, cp, NULL);
				}
				else
				{
					jump_ent_num = NPCS.NPC->enemy->s.number;
					VectorCopy(NPCS.NPC->enemy->r.currentOrigin, jump_pos);
				}
				TIMER_Set(NPCS.NPC, "roamTime", Q_irand(3000, 12000));
			}
			else
			{
				jump_ent_num = NPCS.NPC->enemy->s.number;
				VectorCopy(NPCS.NPC->enemy->r.currentOrigin, jump_pos);
			}
		}
		else
		{
			return;
		}
	}
	else
	{
		jump_ent_num = NPCS.NPCInfo->goalEntity->s.number;
		VectorCopy(NPCS.NPCInfo->goalEntity->r.currentOrigin, jump_pos);
	}
	vec3_t vec2_goal = { 0 };
	VectorSubtract(jump_pos, NPCS.NPC->r.currentOrigin, vec2_goal);
	if (fabs(vec2_goal[2]) < 32)
	{
		//not a big height diff, see how far it is
		vec2_goal[2] = 0;
		if (VectorLengthSquared(vec2_goal) < 256 * 256)
		{
			//too close!  Don't rocket-jump to it...
			return;
		}
	}
	//If we can't get straight at him
	if (!Jedi_ClearPathToSpot(jump_pos, jump_ent_num))
	{
		//hunt him down
		if ((NPC_ClearLOS4(NPCS.NPC->enemy) || NPCS.NPCInfo->enemyLastSeenTime > level.time - 500)
			&& InFOV3(jump_pos, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 20, 60))
		{
			if (NPC_TryJump_Pos(jump_pos, 0, 0)) // Rocket Trooper (SP, DH 2026-11-03 NPC parity batch E)
			{
				//just do the jetpack effect for a litte bit
				G_PlayBoltedEffect(G_EffectIndex("rockettrooper/flameNEW"), NPCS.NPC, "*jet1");
				G_PlayBoltedEffect(G_EffectIndex("rockettrooper/flameNEW"), NPCS.NPC, "*jet2");
				G_SoundOnEnt(NPCS.NPC, CHAN_ITEM, "sound/chars/boba/bf_blast-off.wav");
				return;
			}
		}

		if (Jedi_Hunt() && !(NPCS.NPCInfo->aiFlags & NPCAI_BLOCKED))
		{
			//can macro-navigate to him
			return;
		}
		//try to find a waypoint that can see enemy, jump from there
	}
}

// 2026-11-15 (DH, item 367, g_saberAIStabDown 1, port of the SP change): a saber NPC whose enemy is knocked down goes
// in for the ground stab (LS_STABDOWN*) instead of standing over him. MP only gives the stab for an attack with
// forward and no sideways move while a knocked-down body is up to 164 units in front (PM_CheckStabDown), and NPCs
// mostly took the random quadrant attack instead (bg_saber.c), so it almost never came. A new knockdown is noticed
// after a short reaction time (easiest 0.9 s .. hardest 0.25 s, + 0-0.2 s), one try, then 1.5 - 2.5 s before the next.
static qboolean Jedi_EnemyLyingDown(const playerState_t* eps)
{
	switch (eps->legsAnim)
	{
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_RELEASED:
		return qtrue;
	default:
		return qfalse;
	}
}

// qtrue while this NPC is going for a ground stab: bg_saber.c then gives him the movement attack (the stab), not the
// random quadrant one, and Jedi_HoldAtSaberReach lets him step up to the body
extern qboolean Bot_StabDownWanted(const int client); // ai_main.c, item 368

qboolean Jedi_StabDownWanted(gentity_t* self)
{
	if (self && self->r.svFlags & SVF_BOT)
	{// saber bots too (item 368)
		return Bot_StabDownWanted(self->s.number);
	}
	if (!g_saberAIStabDown.integer || !self || !self->NPC || !self->client)
	{
		return qfalse;
	}
	return TIMER_Done(self, "stabDownGo") ? qfalse : qtrue;
}

static qboolean Jedi_TryStabDownEnemy(void)
{
	gentity_t* npc = NPCS.NPC;
	gentity_t* enemy = NULL;
	playerState_t* ps = NULL;
	vec3_t to_enemy = { 0 }, fwd = { 0 }, yaw_angles = { 0 };
	float z_diff = 0, edge_dist = 0;
	static const int react_time[4] = { 900, 600, 400, 250 };
	int skill = 0;

	if (!g_saberAIStabDown.integer || !npc || !npc->client || !NPCS.NPCInfo)
	{
		return qfalse;
	}

	enemy = npc->enemy;
	ps = &npc->client->ps;

	if (!enemy || !enemy->client || enemy->health <= 0
		|| !Jedi_EnemyLyingDown(&enemy->client->ps)
		|| ps->weapon != WP_SABER || ps->saberHolstered == 2 || ps->saberInFlight
		|| (npc->client->saber[0].saberFlags & SFL_NO_STABDOWN)
		|| (npc->client->saber[1].model[0] && (npc->client->saber[1].saberFlags & SFL_NO_STABDOWN))
		|| jedi_in_camera
		|| (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE)
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| ps->saberLockTime > level.time
		|| Jedi_CultistDestroyer(npc))
	{
		TIMER_Set(npc, "stabDownGo", -level.time);
		return qfalse;
	}

	// he has to lie about on my level and not too far away
	z_diff = enemy->r.currentOrigin[2] - npc->r.currentOrigin[2];
	VectorSubtract(enemy->r.currentOrigin, npc->r.currentOrigin, to_enemy);
	to_enemy[2] = 0;
	edge_dist = VectorNormalize(to_enemy) - (npc->r.maxs[0] + enemy->r.maxs[0]);

	if (z_diff > 20.0f || z_diff < -48.0f || edge_dist > 256.0f)
	{
		TIMER_Set(npc, "stabDownGo", -level.time);
		return qfalse;
	}

	// a new knockdown: react after a moment (stabDownSeen runs out 0.3 s after he was last seen down)
	if (TIMER_Done(npc, "stabDownSeen"))
	{
		skill = G_DynSkill(g_npcspskill.integer < 0 ? 0 : g_npcspskill.integer > 3 ? 3 : g_npcspskill.integer);
		TIMER_Set(npc, "stabDownReact", react_time[skill] + Q_irand(0, 200));
	}
	TIMER_Set(npc, "stabDownSeen", 300);

	if (!TIMER_Done(npc, "stabDownReact") || !TIMER_Done(npc, "stabDownCooldown"))
	{
		return qfalse;
	}

	TIMER_Set(npc, "stabDownGo", 500);

	// Jedi_Combat returns right after this, so keep the enemy's last seen spot current here
	VectorCopy(enemy->r.currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
	NPCS.NPCInfo->enemyLastSeenTime = level.time;

	// face him and close in: no strafing, no jumping, no block stance
	Jedi_FaceEnemy(qtrue);
	NPC_UpdateAngles(qtrue, qtrue);
	VectorClear(ps->moveDir);
	ps->ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);
	NPCS.ucmd.buttons &= ~(BUTTON_BLOCK | BUTTON_ALT_ATTACK);
	NPCS.ucmd.rightmove = 0;
	NPCS.ucmd.upmove = 0;
	NPCS.ucmd.forwardmove = 127; // the stab needs a forward attack (bg_saber.c PM_SaberAttackForMovement)
	if (edge_dist > 96.0f)
	{
		NPCS.ucmd.buttons &= ~BUTTON_WALKING;
	}
	else
	{
		NPCS.ucmd.buttons |= BUTTON_WALKING;
	}

	VectorSet(yaw_angles, 0, ps->viewangles[YAW], 0);
	AngleVectors(yaw_angles, fwd, NULL, NULL);

	if (edge_dist <= 64.0f
		&& DotProduct(fwd, to_enemy) > 0.8f
		&& ps->weaponTime <= 0
		&& !PM_SaberInAttack(ps->saberMove)
		&& !PM_SaberInStart(ps->saberMove))
	{//in reach and facing him: stab down
		NPCS.ucmd.buttons |= BUTTON_ATTACK;
		TIMER_Set(npc, "stabDownCooldown", Q_irand(1500, 2500));

		if (d_JediAI.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_GREEN"%s: enemy is down, stab down (%.0f away)\n", npc->NPC_type, edge_dist);
		}
	}
	return qtrue;
}

// 2026-11-15 (DH, item 369, g_saberAIDFA 1, port of the SP change): saber NPCs and bots use the death-from-above jump
// attacks (strong / desann / blaster leap slash LS_A_JUMP_T__B_, medium flip slash, fast / tavion flip stab) with
// thought instead of by chance. Before, they came from random jumps with an attack held, the random kill-move table and
// a "jump-in" from 350+ units with no jump at all. Now only at the right distance (16 - 112 units edge to edge, same
// level, clear path) when the enemy is open: guard broken, staggered, his swing bounced, recovering from his swing, worn
// down (block points under 30), worn out from swing spam, back turned, or no saber. Never into his swing or wind-up,
// never at a fresh blocker holding guard. A new opening is noticed after a reaction time, then one roll by opening
// quality x rank (bots: bot skill) x skill; a failed roll waits 1.5 - 2.5 s, a DFA 4 - 12 s. A missed DFA keeps its
// long landing recovery, the punish window. bg_saber.c PM_NPCSmartDFAMove gives the DFA for the style.
extern qboolean PM_StaggerAnim(int anim);
extern qboolean PM_SaberInTransitionAny(int move);
extern qboolean Bot_DFAWanted(const int client); // ai_main.c, item 369

qboolean Jedi_SmartDFAOn(void)
{
	return g_saberAIDFA.integer ? qtrue : qfalse;
}

// qtrue while this NPC / bot commits to a DFA
qboolean Jedi_DFAWanted(gentity_t* self)
{
	if (!g_saberAIDFA.integer || !self || !self->client)
	{
		return qfalse;
	}
	if (self->r.svFlags & SVF_BOT)
	{
		return Bot_DFAWanted(self->s.number);
	}
	if (!self->NPC)
	{
		return qfalse;
	}
	return TIMER_Done(self, "dfaGo") ? qfalse : qtrue;
}

// does this saber user's style have an overhead DFA (single saber, strong / desann / blaster / medium / fast / tavion)
qboolean Jedi_DFAStyle(const gentity_t* self)
{
	int style = 0;

	if (!self || !self->client || self->client->saber[1].model[0])
	{
		return qfalse;
	}
	style = self->client->ps.fd.saberAnimLevel;
	return style == SS_STRONG || style == SS_DESANN || style == SS_BLASTER
		|| style == SS_MEDIUM || style == SS_FAST || style == SS_TAVION ? qtrue : qfalse;
}

// how good a DFA chance the enemy gives "self" right now: 0 none, 1 slight, 2 good, 3 wide open (NPCs and bots)
int Jedi_DFAEnemyOpening(gentity_t* self, gentity_t* enemy, const char** why)
{
	playerState_t* eps = &enemy->client->ps;
	vec3_t enemy_angles = { 0 };

	if (eps->weapon != WP_SABER || eps->saberHolstered == 2 || eps->saberInFlight)
	{//can't parry a saber coming down on him
		*why = "no saber up";
		return 1;
	}
	if (PM_SaberInBrokenParry(eps->saberMove))
	{
		*why = "guard broken";
		return 3;
	}
	if (PM_StaggerAnim(eps->torsoAnim) || PM_StaggerAnim(eps->legsAnim))
	{
		*why = "staggered";
		return 3;
	}
	if (PM_SaberInStart(eps->saberMove) || PM_SaberInAttack(eps->saberMove)
		|| PM_SaberInSpecialAttack(eps->torsoAnim))
	{//never leap into his swing
		return 0;
	}
	if (PM_SaberInBounce(eps->saberMove))
	{
		*why = "his swing bounced";
		return 3;
	}
	if (eps->fd.blockPoints < BLOCKPOINTS_THIRTY)
	{
		*why = "low block points";
		return 2;
	}
	if (eps->saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
	{//a swing spammer: make him pay
		*why = "worn out";
		return 2;
	}
	if (WP_SaberAIEnemyTurtling(enemy))
	{//a fresh blocker holding his guard: a DFA would just be blocked
		return 0;
	}
	VectorSet(enemy_angles, 0, eps->viewangles[YAW], 0);
	if (!InFront(self->r.currentOrigin, enemy->r.currentOrigin, enemy_angles, -0.2f))
	{
		*why = "back turned";
		return 2;
	}
	if (PM_SaberInReturn(eps->saberMove))
	{
		*why = "recovering from his swing";
		return 1;
	}
	return 0;
}

// a clear path for the leap: nothing between us at jump height, room above me
qboolean Jedi_DFAPathClear(gentity_t* self, const gentity_t* enemy)
{
	trace_t trace = { 0 };
	vec3_t start = { 0 }, end = { 0 };

	VectorCopy(self->r.currentOrigin, start);
	start[2] += 24.0f;
	VectorCopy(enemy->r.currentOrigin, end);
	end[2] += 24.0f;
	trap->Trace(&trace, start, self->r.mins, self->r.maxs, end, self->s.number, self->clipmask, qfalse, 0, 0);
	if (trace.allsolid || trace.startsolid || (trace.fraction < 1.0f && trace.entityNum != enemy->s.number))
	{
		return qfalse;
	}
	VectorCopy(self->r.currentOrigin, end);
	end[2] += 64.0f;
	trap->Trace(&trace, self->r.currentOrigin, self->r.mins, self->r.maxs, end, self->s.number, self->clipmask, qfalse, 0, 0);
	return trace.fraction < 1.0f ? qfalse : qtrue;
}

static qboolean Jedi_TryDFA(void)
{
	gentity_t* npc = NPCS.NPC;
	gentity_t* enemy = NULL;
	playerState_t* ps = NULL;
	vec3_t to_enemy = { 0 }, fwd = { 0 }, yaw_angles = { 0 };
	float z_diff = 0, edge_dist = 0;
	const char* why = "";
	int opening = 0, skill = 0, rank_pct = 0, chance = 0;
	static const int react_time[4] = { 700, 500, 350, 250 };
	static const int skill_pct[4] = { 50, 75, 100, 115 };
	static const int opening_pct[4] = { 0, 30, 60, 90 };
	static const int cooldown_min[4] = { 9000, 7000, 5000, 4000 };

	if (!g_saberAIDFA.integer || !npc || !npc->client || !NPCS.NPCInfo)
	{
		return qfalse;
	}

	enemy = npc->enemy;
	ps = &npc->client->ps;

	if (!Jedi_DFAStyle(npc)
		|| !enemy || !enemy->client || enemy->health <= 0
		|| enemy->client->ps.groundEntityNum == ENTITYNUM_NONE //he's in the air
		|| PM_InKnockDown(&enemy->client->ps) || PM_InRoll(&enemy->client->ps) //the ground stab (item 367) is for that
		|| enemy->r.maxs[2] <= 12 //too low to leap at
		|| ps->weapon != WP_SABER || ps->saberHolstered == 2 || ps->saberInFlight
		|| npc->client->saber[0].jumpAtkFwdMove == LS_NONE //this saber cancels the jump attack
		|| ps->fd.forcePowerLevel[FP_LEVITATION] <= FORCE_LEVEL_1 //can't force jump
		|| ps->fd.forceRageRecoveryTime > level.time
		|| NPCS.NPCInfo->rank == RANK_CIVILIAN || NPCS.NPCInfo->rank == RANK_ENSIGN //never did specials
		|| jedi_in_camera
		|| (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE)
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| PM_StaggerAnim(ps->torsoAnim) || PM_SaberInBrokenParry(ps->saberMove)
		|| ps->saberLockTime > level.time
		|| Jedi_CultistDestroyer(npc)
		|| Jedi_WaitForBlockCycle())
	{
		TIMER_Set(npc, "dfaGo", -level.time);
		return qfalse;
	}

	if (!TIMER_Done(npc, "dfaGo"))
	{//committed last frame: the jump is on its way
		return qfalse;
	}

	// distance edge to edge, same level
	z_diff = enemy->r.currentOrigin[2] - npc->r.currentOrigin[2];
	VectorSubtract(enemy->r.currentOrigin, npc->r.currentOrigin, to_enemy);
	to_enemy[2] = 0;
	edge_dist = VectorNormalize(to_enemy) - (npc->r.maxs[0] + enemy->r.maxs[0]);

	opening = edge_dist >= 16.0f && edge_dist <= 112.0f && z_diff <= 32.0f && z_diff >= -24.0f
		? Jedi_DFAEnemyOpening(npc, enemy, &why) : 0;

	if (!opening)
	{
		return qfalse;
	}

	// a new opening: react after a moment (dfaSeen runs out 0.3 s after it was last seen)
	skill = G_DynSkill(g_npcspskill.integer < 0 ? 0 : g_npcspskill.integer > 3 ? 3 : g_npcspskill.integer);
	if (TIMER_Done(npc, "dfaSeen"))
	{
		TIMER_Set(npc, "dfaReact", react_time[skill] + Q_irand(0, 150));
		TIMER_Set(npc, "dfaArmed", -level.time);
	}
	TIMER_Set(npc, "dfaSeen", 300);

	if (!TIMER_Done(npc, "dfaReact") || !TIMER_Done(npc, "dfaCooldown"))
	{
		return qfalse;
	}

	// one roll per opening: quality x rank x skill
	switch (NPCS.NPCInfo->rank)
	{
	case RANK_CREWMAN: rank_pct = 80; break; //acrobats
	case RANK_LT_JG: rank_pct = 35; break;
	case RANK_LT: rank_pct = 50; break;
	case RANK_LT_COMM: rank_pct = 65; break;
	case RANK_COMMANDER: rank_pct = 80; break;
	case RANK_CAPTAIN: rank_pct = 100; break;
	default: rank_pct = 0; break;
	}
	chance = opening_pct[opening] * rank_pct / 100 * skill_pct[skill] / 100;

	if (TIMER_Done(npc, "dfaArmed"))
	{//not decided yet
		if (!TIMER_Done(npc, "dfaRolled"))
		{
			return qfalse;
		}
		if (Q_irand(1, 100) > chance)
		{
			TIMER_Set(npc, "dfaRolled", Q_irand(1500, 2500));
			return qfalse;
		}
		TIMER_Set(npc, "dfaArmed", 800); //decided: leap as soon as I'm ready, while the opening lasts
	}

	if (!Jedi_DFAPathClear(npc, enemy))
	{
		TIMER_Set(npc, "dfaArmed", -level.time);
		TIMER_Set(npc, "dfaRolled", Q_irand(1500, 2500));
		return qfalse;
	}

	// must face him for the leap: turn now, leap on a later frame
	Jedi_FaceEnemy(qtrue);
	NPC_UpdateAngles(qtrue, qtrue);

	VectorSet(yaw_angles, 0, ps->viewangles[YAW], 0);
	AngleVectors(yaw_angles, fwd, NULL, NULL);

	if (DotProduct(fwd, to_enemy) < 0.85f
		|| ps->weaponTime > 0
		|| PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove)
		|| PM_SaberInTransitionAny(ps->saberMove) || PM_SaberInSpecialAttack(ps->torsoAnim)
		|| PM_InSpecialJump(ps->legsAnim))
	{//not ready yet: the decision stands while the opening lasts (dfaArmed)
		return qfalse;
	}

	// leap: attack with forward and nothing else, bg_saber.c PM_NPCSmartDFAMove does the jump
	TIMER_Set(npc, "dfaGo", 300);
	TIMER_Set(npc, "dfaArmed", -level.time);
	TIMER_Set(npc, "dfaCooldown", Q_irand(cooldown_min[skill], cooldown_min[skill] + 3000));

	VectorCopy(enemy->r.currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
	NPCS.NPCInfo->enemyLastSeenTime = level.time;
	VectorClear(ps->moveDir);
	ps->ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);
	NPCS.ucmd.buttons &= ~(BUTTON_BLOCK | BUTTON_ALT_ATTACK | BUTTON_WALKING);
	NPCS.ucmd.buttons |= BUTTON_ATTACK;
	NPCS.ucmd.forwardmove = 127;
	NPCS.ucmd.rightmove = 0;
	NPCS.ucmd.upmove = 0;

	if (d_JediAI.integer || g_DebugSaberCombat.integer)
	{
		Com_Printf(S_COLOR_GREEN"%s: DFA, enemy %s (%.0f away, %d%%)\n", npc->NPC_type, why, edge_dist, chance);
	}
	return qtrue;
}

static void Jedi_Combat(void)
{
	vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
	float enemy_dist = 0.0f, enemy_movespeed = 0.0f;

	// See where enemy will be 300 ms from now
	jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);

	if (Jedi_TryStabDownEnemy())
	{//enemy is down: going in for the ground stab (item 367)
		return;
	}

	if (Jedi_TryDFA())
	{//the enemy is open and in leaping range: death from above (item 369)
		return;
	}

	// ----------------------------------------------------------------------
	// GLOBAL BLOCK STANCE OVERRIDE
	// If this NPCS.NPC should be blocking, hold position and face the enemy.
	// This MUST run before any movement / spacing logic.
	// ----------------------------------------------------------------------
	if (NPC_Should_Block(NPCS.NPC) == qtrue)
	{
		// Mark stance flag
		if ((NPCS.NPC->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) == 0)
		{
			NPCS.NPC->client->ps.ManualBlockingFlags |= (1 << MBF_NPCBLOCKSTANCE);
		}

		// Face the enemy while blocking
		if (NPCS.NPC->enemy != NULL)
		{
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}
	else
	{
		// Not blocking this frame ? ensure stance flag is clear
		NPCS.NPC->client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);

		if (enemy_dist < 150.0f && (NPCS.NPC->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) == 0)
		{
			NPCS.NPC->client->ps.ManualBlockingFlags |= (1 << MBF_NPCBLOCKING);
		}
	}

	if (NPC_Jumping())
	{
		// I'm in the middle of a jump, so just see if I should attack
		Jedi_AttackDecide(enemy_dist);
		return;
	}

	if (TIMER_Done(NPCS.NPC, "allyJediDelay"))
	{
		if ((!(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_GRIP) ||
			NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2)
			&& (!(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_GRASP) ||
				NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRASP] < FORCE_LEVEL_2))
		{
			// not gripping
			// If we can't get straight at him
			if (Jedi_ClearPathToSpot(enemy_dest, NPCS.NPC->enemy->s.number) == qfalse)
			{
				// hunt him down
				if ((NPC_ClearLOS4(NPCS.NPC->enemy) == qtrue ||
					NPCS.NPCInfo->enemyLastSeenTime > level.time - 500) &&
					NPC_FaceEnemy(qtrue))
				{
					if (NPCS.NPC->client != NULL &&
						(NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
							NPCS.NPC->client->NPC_class == CLASS_MANDO))
					{
						Boba_FireDecide();
					}
				}

				// Check for evasion
				if (TIMER_Done(NPCS.NPC, "parryTime"))
				{
					// finished parrying
					if (NPCS.NPC->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE &&
						NPCS.NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
					{
						// wasn't blocked myself
						NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
					}
				}

				if (Jedi_Hunt() == qtrue && (NPCS.NPCInfo->aiFlags & NPCAI_BLOCKED) == 0)
				{
					// can macro-navigate to him
					if (enemy_dist < 384.0f &&
						Q_irand(0, 10) == 0 &&
						NPCS.NPCInfo->blockedSpeechDebounceTime < level.time &&
						jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time &&
						NPC_ClearLOS4(NPCS.NPC->enemy) == qfalse)
					{
						if (!npc_is_dark_jedi(NPCS.NPC))
						{
							G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_GIVEUP1, EV_GIVEUP4), 3000);
						}
						else
						{
							G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_JLOST1, EV_JLOST3), 3000);
						}
						jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] =
							NPCS.NPCInfo->blockedSpeechDebounceTime = level.time + 3000;
					}

					if (NPCS.NPC->client != NULL &&
						(NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
							NPCS.NPC->client->NPC_class == CLASS_MANDO))
					{
						Boba_FireDecide();
					}

					return;
				}
				else if (Jedi_Track())
				{
					return;
				}
				if (NPCS.NPC->s.weapon == WP_SABER && (g_npcspskill.integer != 0))
				{
					if (NPCS.NPCInfo->aiFlags & NPCAI_BLOCKED)
					{//been blocked for a little while, try something else
						//try to jump to the blockedTargetPosition
						gentity_t* temp_goal = G_Spawn(); //ugh, this is NOT good...?
						G_SetOrigin(temp_goal, NPCS.NPCInfo->blockedDest);
						trap->LinkEntity((sharedEntity_t*)temp_goal);
						if (Jedi_TryJump(temp_goal))
						{
							//going to jump to the dest
							G_FreeEntity(temp_goal);
							return;
						}
						G_FreeEntity(temp_goal);
					}
				}
			}
		}
		// else, we can see him or we can't track him at all

		// every few seconds, decide if we should advance or retreat
		Jedi_CombatTimersUpdate((int)enemy_dist);

		// maintain a distance from enemy appropriate for our aggression level
		Jedi_CombatDistance((int)enemy_dist);
	}

	if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT &&
		NPCS.NPC->client->NPC_class != CLASS_MANDO)
	{
		// Update our seen enemy position
		if ((NPCS.NPC->enemy->client == NULL ||
			NPCS.NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE) &&
			NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			VectorCopy(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
		}
		NPCS.NPCInfo->enemyLastSeenTime = level.time;
	}

	// Turn to face the enemy
	if (TIMER_Done(NPCS.NPC, "noturn") && NPC_Jumping() == qfalse)
	{
		Jedi_FaceEnemy(qtrue);
	}
	NPC_UpdateAngles(qtrue, qtrue);

	// Check for evasion
	if (TIMER_Done(NPCS.NPC, "parryTime"))
	{
		// finished parrying
		if (NPCS.NPC->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE &&
			NPCS.NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			// wasn't blocked myself
			NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
		}
	}

	if (NPCS.NPC->enemy->s.weapon == WP_SABER)
	{
		Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
	}
	else if (!jedi_in_camera)
	{
		NPC_CheckEvasion();

		if (!npc_is_dark_jedi(NPCS.NPC))
		{
			G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 2000);
		}
		else
		{
			G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 10000);
		}
	}

	Jedi_TimersApply();

	if (TIMER_Done(NPCS.NPC, "allyJediDelay"))
	{
		if ((!NPCS.NPC->client->ps.saberInFlight ||
			NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DUAL && (NPCS.NPC->client->ps.saberHolstered == 0))
			&& (!(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_GRIP) || NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2)
			&& (!(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_GRASP) || NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRASP] < FORCE_LEVEL_2))
		{//not throwing saber or using force grip
			//see if we can attack
			if (Jedi_AttackDecide(enemy_dist) == qfalse)
			{// not attacking, decide what else to do
				qboolean attacked = qfalse;

				if (NPCS.NPC->enemy
					&& NPCS.NPC->client->ps.weaponTime <= 0
					&& NPC_IsAlive(NPCS.NPC, NPCS.NPC->enemy)
					&& Distance(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) <= 64
					&& (NPCS.NPC->client->ps.weapon == WP_SABER)
					&& NPCS.NPC->next_kick_time <= level.time
					&& NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
					&& !PM_InKnockDown(&NPCS.NPC->client->ps) //lying on the ground or getting up: finish that first
					&& !PM_InGetUp(&NPCS.NPC->client->ps)
					&& !PM_InRoll(&NPCS.NPC->client->ps)
					&& fabs(NPCS.NPC->enemy->r.currentOrigin[2] - NPCS.NPC->r.currentOrigin[2]) < 32.0f
					&& InFront(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 0.3f)
					&& Jedi_MeleeGoodMoment(NPCS.NPC->enemy)
					&& irand(0, 100) > 75)
				{// Close range - switch to melee... KICK! (2026-11-09: only facing him, same height; g_saberAITactics:
					// only when he turtles or is worn down)
					if (d_JediAI.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf(S_COLOR_RED"Debug: NPCS.NPC kicking...\n");
					}
					NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
					int desiredAnim = 0;

					switch (irand(0, 4))
					{
					case 1: desiredAnim = BOTH_A7_KICK_F; break;
					case 2: desiredAnim = BOTH_A7_SLAP_L; break;
					case 3: desiredAnim = BOTH_A7_SLAP_R; break;
					case 4: desiredAnim = BOTH_A7_HILT; break;
					default: desiredAnim = BOTH_A7_KICK_F; break;
					}

					NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, desiredAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

					if (!npc_is_dark_jedi(NPCS.NPC))
					{
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 2000);
					}
					else
					{
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 10000);
					}

					NPCS.NPC->next_kick_time = level.time + 15000;

					// 2026-11-09: removed the instant "25% knock them over" here. It threw him and ran WP_AbsorbKick the moment
					// the anim started, before the foot or hand got there, and the kick trace (G_KickTrace) hits again with the
					// same anim when it really lands (its pain sound path was also never formatted)

					attacked = qtrue;
				}
				else
				{//decide whether to advance or retreat
					if (NPCS.NPC->enemy
						&& NPCS.NPC->client->ps.weaponTime <= 0
						&& NPC_IsAlive(NPCS.NPC, NPCS.NPC->enemy)
						&& (NPCS.NPC->s.weapon == WP_SABER) && (g_npcspskill.integer != 0))
					{
						if (TIMER_Done(NPCS.NPC, "DashInTime") &&
							Jedi_DashInAllowed(NPCS.NPC) &&
							Distance(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) > 128 &&
							Distance(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) < 256 &&
							NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE &&
							PM_InKnockDown(&NPCS.NPC->client->ps) == qfalse)
						{//try to dash to TargetPosition
							JediDirectionalDashAttack(NPCS.NPC, NPCS.NPC->enemy);
							Jedi_DashInUsed(NPCS.NPC);
							TIMER_Set(NPCS.NPC, "DashInTime", Q_irand(3000, 6000));
							if (d_JediAI.integer || g_DebugSaberCombat.integer)
							{
								Com_Printf(S_COLOR_RED"Debug: NPCS.NPC dashing to player...\n");
							}
						}
					}
					Jedi_CombatIdle(enemy_dist);

					if (!npc_is_dark_jedi(NPCS.NPC))
					{
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_OUTFLANK1, EV_OUTFLANK2), 2000);
					}
					else
					{
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 10000);
					}
				}

				if (!attacked)
				{//if we didn't do a special melee attack, see if we want to do a regular attack
					attacked = Jedi_AttackDecide(enemy_dist);
				}
			}
			else
			{
				//stop taunting
				TIMER_Set(NPCS.NPC, "taunting", -level.time);
			}
		}
		else
		{
			//we're gripping or throwing our saber, so don't do anything but maybe taunt
		}

		if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
			NPCS.NPC->client->NPC_class == CLASS_MANDO)
		{
			Boba_FireDecide();
		}
		else if (NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			RT_FireDecide();
		}
	}

	// Check for certain enemy special moves
	Jedi_CheckEnemyMovement(enemy_dist);
	// Make sure that we don't jump off ledges over long drops
	Jedi_CheckJumps();

	// Just make sure we don't strafe into walls or off cliffs
	if (VectorCompare(NPCS.NPC->client->ps.moveDir, vec3_origin) &&
		NPC_MoveDirClear(NPCS.ucmd.forwardmove, NPCS.ucmd.rightmove, qtrue) == qfalse)
	{
		// uh-oh, we are going to fall or hit something
		navInfo_t info SHR_NAVINFO_INIT;
		NAV_GetLastMove(&info);

		if ((info.flags & NIF_MACRO_NAV) == 0)
		{
			// micro-navigation told us to step off a ledge, try using macronav for now
			NPC_MoveToGoal(qfalse);
		}

		// reset the timers
		TIMER_Set(NPCS.NPC, "strafeLeft", 0);
		TIMER_Set(NPCS.NPC, "strafeRight", 0);
	}
}

/*
==========================================================================================
EXTERNALLY CALLED BEHAVIOR STATES
==========================================================================================
*/

/*
-------------------------
NPC_Jedi_Pain
-------------------------
*/

void NPC_Jedi_Pain(gentity_t* self, gentity_t* attacker, const int damage)
{
	// MP pain callbacks only get attacker and damage; the rest comes from G_Damage's globals
	const int mod = gPainMOD;
	vec3_t point = { 0 };
	VectorCopy(gPainPoint, point);

	if (attacker->s.weapon == WP_SABER)
	{
		//back off
		TIMER_Set(self, "parryTime", -1);
		if (self->client->NPC_class == CLASS_DESANN ||
			self->client->NPC_class == CLASS_VADER ||
			!Q_stricmp("Yoda", self->NPC_type) ||
			!Q_stricmp("md_Yoda", self->NPC_type))
		{
			//less for Desann
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 50;
		}
		else if (self->client->NPC_class == CLASS_SITHLORD)
		{
			//less for Desann
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 50;
		}
		else if (self->client->NPC_class == CLASS_VADER)
		{
			//less for Desann
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 50;
		}
		else if (self->NPC->rank >= RANK_LT_JG)
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 100; //300
		}
		else
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 200; //500
		}

		if (!Q_irand(0, 3))
		{
			//ouch... maybe switch up which saber power level we're using
			if ((self->client->ps.fd.saberAnimLevel == SS_STRONG
				|| self->client->ps.fd.saberAnimLevel == SS_MEDIUM
				|| (self->client->ps.fd.saberAnimLevel == SS_DESANN || self->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
				|| self->client->ps.fd.saberAnimLevel == SS_FAST
				|| self->client->ps.fd.saberAnimLevel == SS_TAVION)
				&& !npc_is_staff_style(self)
				&& !npc_is_dual_style(self))
			{
				//my saber is not in a parrying position
				Jedi_AdjustSaberAnimLevel(self, Q_irand(SS_FAST, SS_STRONG));
			}
		}

		if (!Q_irand(0, 1))
		{
			Jedi_Aggression(self, -1);
		}
		if (d_JediAI.integer || d_combatinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf("(%d) PAIN: aggression %d, no parry until %d\n", level.time, self->NPC->stats.aggression,
				self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE]); // the real re-parry time (2026-11-09)
		}
		//for testing only
		// Figure out what quadrant the hit was in.
		if (d_JediAI.integer || d_combatinfo.integer || g_DebugSaberCombat.integer)
		{
			vec3_t diff = { 0 }, fwdangles = { 0 }, right = { 0 };

			VectorSubtract(point, self->client->renderInfo.eyePoint, diff);
			diff[2] = 0;
			fwdangles[1] = self->client->ps.viewangles[1];
			AngleVectors(fwdangles, NULL, right, NULL);
			const float rightdot = DotProduct(right, diff);
			const float zdiff = point[2] - self->client->renderInfo.eyePoint[2];

			Com_Printf("(%d) saber hit at height %4.2f, zdiff: %4.2f, rightdot: %4.2f\n", level.time,
				point[2] - self->r.absmin[2], zdiff, rightdot);
		}
	}
	else
	{
		//attack
		Jedi_Aggression(self, 2);
	}

	self->NPC->enemyCheckDebounceTime = 0;

	WP_ForcePowerStop(self, FP_GRIP);
	WP_ForcePowerStop(self, FP_GRASP);

	NPC_Pain(self, attacker, damage);

	if (!damage && self->health > 0)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_PUSHED1, EV_PUSHED3), 2000);
		}
		else
		{
			G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER3), 2000);
		}
	}

	//drop me from the ceiling if I'm on it
	if (Jedi_WaitingAmbush(self))
	{
		self->client->noclip = qfalse;
	}
	if (self->client->ps.legsAnim == BOTH_CEILING_CLING)
	{
		NPC_SetAnim(self, SETANIM_LEGS, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	if (self->client->ps.torsoAnim == BOTH_CEILING_CLING)
	{
		NPC_SetAnim(self, SETANIM_TORSO, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}

	//check special defenses
	if (attacker
		&& attacker->client
		&& !OnSameTeam(self, attacker))
	{
		//hit by a client
		//FIXME: delay this until *after* the pain anim?
		if (mod == MOD_FORCE_DARK
			|| mod == MOD_FORCE_LIGHTNING)
		{
			//see if we should turn on absorb
			if ((self->client->ps.fd.forcePowersKnown & 1 << FP_ABSORB) != 0
				&& (self->client->ps.fd.forcePowersActive & 1 << FP_ABSORB) == 0)
			{
				//know absorb and not already using it
				if (attacker->s.number >= MAX_CLIENTS //enemy is an NPCS.NPC
					|| Q_irand(0, g_npcspskill.integer + 1)) //enemy is player
				{
					if (Q_irand(0, self->NPC->rank) > RANK_ENSIGN)
					{
						if (!Q_irand(0, 5))
						{
							ForceAbsorb(self);
						}
					}
				}
			}
		}
		else if (damage > Q_irand(5, 20))
		{
			//respectable amount of normal damage
			if ((self->client->ps.fd.forcePowersKnown & 1 << FP_PROTECT) != 0
				&& (self->client->ps.fd.forcePowersActive & 1 << FP_PROTECT) == 0)
			{
				//know protect and not already using it
				if (attacker->s.number >= MAX_CLIENTS //enemy is an NPCS.NPC
					|| Q_irand(0, g_npcspskill.integer + 1)) //enemy is player
				{
					if (Q_irand(0, self->NPC->rank) > RANK_ENSIGN)
					{
						if (!Q_irand(0, 1))
						{
							if (attacker->s.number < MAX_CLIENTS
								&& (self->NPC->aiFlags & NPCAI_BOSS_CHARACTER
									|| self->client->NPC_class == CLASS_SHADOWTROOPER)
								&& Q_irand(0, 6 - g_npcspskill.integer))
							{
							}
							else
							{
								ForceProtect(self);
							}
						}
					}
				}
			}
		}
	}
}

static qboolean Jedi_CheckDanger(void)
{
	const int alert_event = NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_MINOR);
	if (level.alertEvents[alert_event].level >= AEL_DANGER)
	{
		//run away!
		if (!level.alertEvents[alert_event].owner
			|| !level.alertEvents[alert_event].owner->client
			|| level.alertEvents[alert_event].owner != NPCS.NPC && level.alertEvents[alert_event].owner->client->playerTeam
			!=
			NPCS.NPC->client->playerTeam)
		{
			//no owner
			return qfalse;
		}
		G_SetEnemy(NPCS.NPC, level.alertEvents[alert_event].owner);
		NPCS.NPCInfo->enemyLastSeenTime = level.time;
		TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(500, 2500));
		return qtrue;
	}
	return qfalse;
}

qboolean Jedi_CheckAmbushPlayer(void)
{
	float target_dist = 0.0f;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		gentity_t* player = &g_entities[i];

		if (!player || !player->client)
		{
			continue;
		}

		if (!NPC_ValidEnemy(player))
		{
			continue;
		}

		if (NPCS.NPC->client->ps.powerups[PW_CLOAKED] || !NPC_SomeoneLookingAtMe(NPCS.NPC))
			//rwwFIXMEFIXME: Need to pay attention to who is under crosshair for each player or something.
		{
			//if I'm not cloaked and the player's crosshair is on me, I will wake up, otherwise do this stuff down here...
			if (!trap->InPVS(player->r.currentOrigin, NPCS.NPC->r.currentOrigin))
			{
				//must be in same room
				if (jedi_engine_mode > 1 && g_npc_is_smart.integer != 0)
				{
					// SP smart AI (DH 2026-11-03, NPC parity batch E): a player out of sight but within range is a
					// suspicious sight to others around
					const float range = (float)g_npc_is_smart_range.integer;
					if (DistanceSquared(player->r.currentOrigin, NPCS.NPC->r.currentOrigin) <= range * range)
					{
						vec3_t sightPos = { 0 };
						VectorCopy(NPCS.NPC->r.currentOrigin, sightPos);
						AddSightEvent(player, sightPos, range, AEL_SUSPICIOUS, 0.0f);
					}
				}
				continue;
			}
			if (!NPCS.NPC->client->ps.powerups[PW_CLOAKED])
			{
				NPC_SetLookTarget(NPCS.NPC, 0, 0);
			}
			const float zDiff = NPCS.NPC->r.currentOrigin[2] - player->r.currentOrigin[2];
			if (zDiff <= 0 || zDiff > 512)
			{
				//never ambush if they're above me or way way below me
				continue;
			}

			//If the target is this close, then wake up regardless
			if ((target_dist = DistanceHorizontalSquared(player->r.currentOrigin, NPCS.NPC->r.currentOrigin)) > 4096)
			{
				//closer than 64 - always ambush
				if (target_dist > 147456)
				{
					//> 384, not close enough to ambush
					continue;
				}
				//Check FOV first
				if (NPCS.NPC->client->ps.powerups[PW_CLOAKED])
				{
					if (InFOV(player, NPCS.NPC, 30, 90) == qfalse)
					{
						continue;
					}
				}
				else
				{
					if (InFOV(player, NPCS.NPC, 45, 90) == qfalse)
					{
						continue;
					}
				}
			}

			if (!NPC_ClearLOS4(player))
			{
				continue;
			}
		}

		//Got him, return true;
		G_SetEnemy(NPCS.NPC, player);
		NPCS.NPCInfo->enemyLastSeenTime = level.time;
		TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(500, 2500));
		return qtrue;
	}

	//Didn't get anyone.
	return qfalse;
}

void Jedi_Ambush(gentity_t* self)
{
	self->client->noclip = qfalse;
	self->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
	NPC_SetAnim(self, SETANIM_BOTH, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	self->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
	if (self->client->NPC_class != CLASS_BOBAFETT && self->client->NPC_class != CLASS_MANDO &&
		self->client->NPC_class != CLASS_ROCKETTROOPER)
	{
		WP_ActivateSaber(self);
	}
	Jedi_Decloak(self);
	G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER3), 10000);
}

qboolean Jedi_WaitingAmbush(const gentity_t* self)
{
	if (self->spawnflags & JSF_AMBUSH && self->client->noclip)
	{
		return qtrue;
	}
	return qfalse;
}

/*
-------------------------
Jedi_Patrol
-------------------------
*/

static void Jedi_Patrol(void)
{
	NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;

	// AMBUSH WAITING STATE
	if (Jedi_WaitingAmbush(NPCS.NPC) == qtrue)
	{
		NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_CEILING_CLING,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		if ((NPCS.NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES) != 0)
		{
			if (Jedi_CheckAmbushPlayer() == qtrue ||
				Jedi_CheckDanger() == qtrue)
			{
				Jedi_Ambush(NPCS.NPC);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}
		}
	}
	else if ((NPCS.NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES) != 0)
	{
		// NORMAL PATROL ENEMY SCAN
		gentity_t* best_enemy = NULL;
		float best_enemy_dist = Q3_INFINITE;

		for (int i = 0; i < ENTITYNUM_WORLD; i++)
		{
			gentity_t* enemy = &g_entities[i];

			if (enemy == NULL || enemy->client == NULL)
			{
				continue;
			}
			if (NPC_ValidEnemy(enemy) == qfalse)
			{
				continue;
			}

			//
			// PVS CHECK WITH OPTIONAL INVESTIGATION FALLBACK
			//
			if (trap->InPVS(NPCS.NPC->r.currentOrigin, enemy->r.currentOrigin) == qfalse)
			{
				if (g_npcspskill.integer != 0)
				{
					const float range = (float)g_npc_is_smart_range.integer;

					const float dist_sq = (float)DistanceSquared(NPCS.NPC->r.currentOrigin, enemy->r.currentOrigin);

					if (dist_sq <= range * range)
					{
						vec3_t sightPos = { 0 };
						VectorCopy(NPCS.NPC->r.currentOrigin, sightPos);

						AddSightEvent(
							enemy,
							sightPos,
							range,
							AEL_SUSPICIOUS,
							0.0f
						);

						// Continue evaluating this enemy
					}
					else
					{
						continue;
					}
				}
				else
				{
					continue;
				}
			}

			// Enemy is potentially visible
			const float enemy_dist = DistanceSquared(NPCS.NPC->r.currentOrigin, enemy->r.currentOrigin);

			if (enemy->s.number < MAX_CLIENTS || enemy_dist < best_enemy_dist)
			{
				// Close enough or sufficiently investigated
				if (enemy_dist < (220.0f * 220.0f) ||
					(NPCS.NPCInfo->investigateCount >= 3 &&
						(!NPCS.NPC->client->ps.saberHolstered) == qtrue))
				{
					G_SetEnemy(NPCS.NPC, enemy);
					NPCS.NPCInfo->stats.aggression = 3;
					break;
				}

				// Saber throw threat detection
				if (enemy->client->ps.saberInFlight == qtrue &&
					(!enemy->client->ps.saberHolstered) == qtrue)
				{
					vec3_t saber_dir2_me = { 0 };
					vec3_t saber_move_dir = { 0 };

					const gentity_t* saber = &g_entities[enemy->client->ps.saberEntityNum];

					VectorSubtract(NPCS.NPC->r.currentOrigin, saber->r.currentOrigin, saber_dir2_me);
					const float sabers_dist = VectorNormalize(saber_dir2_me);

					VectorCopy(saber->s.pos.trDelta, saber_move_dir);
					VectorNormalize(saber_move_dir);

					if (DotProduct(saber_move_dir, saber_dir2_me) > 0.5f &&
						sabers_dist < 200.0f)
					{
						G_SetEnemy(NPCS.NPC, enemy);
						NPCS.NPCInfo->stats.aggression = 3;
						break;
					}
				}

				best_enemy_dist = enemy_dist;
				best_enemy = enemy;
			}
		}

		// If no enemy set yet
		if (NPCS.NPC->enemy == NULL)
		{
			if (best_enemy == NULL)
			{
				Jedi_AggressionErosion(-1);
			}
			else
			{
				if (NPC_ClearLOS4(best_enemy) == qtrue)
				{
					if ((NPCS.NPCInfo->aiFlags & NPCAI_NO_JEDI_DELAY) != 0)
					{
						if (DistanceHorizontalSquared(NPCS.NPC->r.currentOrigin, best_enemy->r.currentOrigin) <
							(1024.0f * 1024.0f))
						{
							G_SetEnemy(NPCS.NPC, best_enemy);
							NPCS.NPCInfo->stats.aggression = 20;
						}
					}
					else if (best_enemy->s.number >= MAX_CLIENTS)
					{
						G_SetEnemy(NPCS.NPC, best_enemy);
						NPCS.NPCInfo->stats.aggression = 3;
					}
					else if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT &&
						NPCS.NPC->client->NPC_class != CLASS_MANDO)
					{
						// Player detection stages
						if (TIMER_Done(NPCS.NPC, "watchTime") == qtrue)
						{
							if (TIMER_Get(NPCS.NPC, "watchTime") == -1)
							{
								TIMER_Set(NPCS.NPC, "watchTime", Q_irand(3000, 5000));
								goto finish;
							}

							if (NPCS.NPCInfo->investigateCount == 0)
							{
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_JDETECTED1, EV_JDETECTED3), 3000);
							}

							NPCS.NPCInfo->investigateCount++;
							TIMER_Set(NPCS.NPC, "watchTime", Q_irand(4000, 10000));
						}

						if (best_enemy_dist < (440.0f * 440.0f) ||
							NPCS.NPCInfo->investigateCount >= 2)
						{
							NPC_FaceEntity(best_enemy, qtrue);

							if (best_enemy_dist < (330.0f * 330.0f))
							{
								if (NPCS.NPC->client->ps.saberInFlight == qfalse)
								{
									WP_ActivateSaber(NPCS.NPC);
								}
							}
						}
						else if (best_enemy_dist < (550.0f * 550.0f) ||
							NPCS.NPCInfo->investigateCount == 1)
						{
							if (TIMER_Done(NPCS.NPC, "watchTime") == qtrue)
							{
								NPC_FaceEntity(best_enemy, qtrue);
							}
						}
						else
						{
							NPC_SetLookTarget(NPCS.NPC, best_enemy->s.number, 0);
						}
					}
				}
				else if (TIMER_Done(NPCS.NPC, "watchTime") == qtrue)
				{
					NPC_ClearLookTarget(NPCS.NPC);
				}
			}
		}
	}

finish:

	// Move toward patrol goal
	if (UpdateGoal())
	{
		NPCS.ucmd.buttons |= BUTTON_WALKING;
		NPC_MoveToGoal(qtrue);
	}

	NPC_UpdateAngles(qtrue, qtrue);

	if (NPCS.NPC->enemy != NULL)
	{
		NPCS.NPCInfo->enemyCheckDebounceTime =
			level.time + Q_irand(3000, 10000);
	}
}

static qboolean Jedi_CanPullBackSaber(const gentity_t* self)
{
	if (self->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN && !TIMER_Done(self, "parryTime"))
	{
		return qfalse;
	}

	if (self->NPC && (self->NPC->aiFlags & NPCAI_BOSS_CHARACTER))
	{
		return qtrue;
	}

	if (self->painDebounceTime > level.time)
	{
		return qfalse;
	}

	return qtrue;
}

/*
-------------------------
NPC_BSJedi_FollowLeader
-------------------------
*/
void NPC_BSJedi_FollowLeader(void)
{
	NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
	if (!NPCS.NPC->enemy)
	{
		Jedi_AggressionErosion(-1);
	}

	//did we drop our saber?  If so, go after it!
	if (NPCS.NPC->client->ps.saberInFlight)
	{
		//saber is not in hand
		if (NPCS.NPC->client->ps.saberEntityNum < ENTITYNUM_NONE && NPCS.NPC->client->ps.saberEntityNum > 0)
			//player is 0
		{
			//
			if (g_entities[NPCS.NPC->client->ps.saberEntityNum].s.pos.trType == TR_STATIONARY)
			{
				//fell to the ground, try to pick it up...
				if (Jedi_CanPullBackSaber(NPCS.NPC))
				{
					//FIXME: if it's on the ground and we just pulled it back to us, should we
					//		stand still for a bit to make sure it gets to us...?
					//		otherwise we could end up running away from it while it's on its
					//		way back to us and we could lose it again.
					NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
					NPCS.NPCInfo->goalEntity = &g_entities[NPCS.NPC->client->ps.saberEntityNum];
					NPCS.ucmd.buttons &= ~BUTTON_ALT_ATTACK;
					NPCS.ucmd.buttons |= BUTTON_ATTACK;
					if (NPCS.NPC->enemy && NPCS.NPC->enemy->health > 0)
					{
						//get our saber back NOW!
						if (!NPC_MoveToGoal(qtrue)) //Jedi_Move( NPCInfo->goalEntity, qfalse );
						{
							//can't nav to it, try jumping to it
							NPC_FaceEntity(NPCS.NPCInfo->goalEntity, qtrue);
							if (!Jedi_TryJump(NPCS.NPCInfo->goalEntity))
							{
								Jedi_Move(NPCS.NPCInfo->goalEntity, qfalse);
							}
						}
						NPC_UpdateAngles(qtrue, qtrue);
						return;
					}
				}
			}
		}
	}

	if (NPCS.NPCInfo->goalEntity)
	{
		trace_t trace = { 0 };

		if (Jedi_Jumping(NPCS.NPCInfo->goalEntity))
		{
			//in mid-jump
			return;
		}

		if (!NAV_CheckAhead(NPCS.NPC, NPCS.NPCInfo->goalEntity->r.currentOrigin, &trace,
			NPCS.NPC->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP))
		{
			//can't get straight to him
			if (NPC_ClearLOS4(NPCS.NPCInfo->goalEntity) && NPC_FaceEntity(NPCS.NPCInfo->goalEntity, qtrue))
			{
				//no line of sight
				if (Jedi_TryJump(NPCS.NPCInfo->goalEntity))
				{
					//started a jump
					return;
				}
				Jedi_Move(NPCS.NPCInfo->goalEntity, qfalse);
				return;
			}
		}
		if (NPCS.NPCInfo->aiFlags & NPCAI_BLOCKED)
		{
			//try to jump to the blockedDest
			if (fabs(NPCS.NPCInfo->blockedDest[2] - NPCS.NPC->r.currentOrigin[2]) > 64)
			{
				gentity_t* tempGoal = G_Spawn(); //ugh, this is NOT good...?
				G_SetOrigin(tempGoal, NPCS.NPCInfo->blockedDest);
				trap->LinkEntity((sharedEntity_t*)tempGoal);
				TIMER_Set(NPCS.NPC, "jumpChaseDebounce", -1);
				if (Jedi_TryJump(tempGoal))
				{
					//going to jump to the dest
					G_FreeEntity(tempGoal);
					return;
				}
				G_FreeEntity(tempGoal);
			}
		}
	}
	//try normal movement
	NPC_BSFollowLeader();

	// SP (DH 2026-11-03, NPC parity batch E): a friendly saber follower walks when close to a player leader who walks
	if (jedi_engine_mode > 1 && NPCS.NPC->s.weapon == WP_SABER && g_npc_is_smart.integer != 0 && NPCS.NPCInfo->goalEntity
		&& NPCS.NPC->client->leader
		&& NPCS.NPC->client->leader->s.number < MAX_CLIENTS
		&& NPCS.NPC->client->leader->client
		&& NPCS.NPC->health > 0
		&& !NPCS.NPC->enemy
		&& NPCS.NPC->client->enemyTeam == NPCTEAM_FREE
		&& NPCS.NPC->client->NPC_class != CLASS_VEHICLE
		&& NPCS.NPC->client->NPC_class != CLASS_BOBAFETT
		&& NPCS.NPC->client->NPC_class != CLASS_ROCKETTROOPER)
	{
		const gentity_t* leader = NPCS.NPC->client->leader;
		if (Distance(NPCS.NPC->r.currentOrigin, leader->r.currentOrigin) < 350.0f
			&& leader->client->pers.cmd.buttons & BUTTON_WALKING)
		{
			NPCS.NPC->client->ps.speed = NPCS.NPCInfo->stats.walkSpeed;
			NPCS.ucmd.buttons |= BUTTON_WALKING;
		}
	}

	if (!NPCS.NPC->enemy && NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth &&
		(NPCS.NPC->client->ps.fd.forcePowersKnown & 1 << FP_HEAL) != 0 &&
		(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_HEAL) == 0 &&
		TIMER_Done(NPCS.NPC, "FollowHealDebouncer"))
	{
		if (Q_irand(0, 3) == 0)
		{
			TIMER_Set(NPCS.NPC, "FollowHealDebouncer", Q_irand(12000, 18000));
			ForceHeal(NPCS.NPC);

			if (NPC_IsJedi(NPCS.NPC))
			{
				// Do deflect taunt...
				G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 5000 + Q_irand(0, 15000));
			}
		}
		else
		{
			TIMER_Set(NPCS.NPC, "FollowHealDebouncer", Q_irand(1000, 2000));
		}
	}
}

// return qtrue if NPCS.NPC is allowed to perform a kata now
static qboolean NPC_CanDoKata(gentity_t* self)
{
	if (!self || !self->client || !self->NPC)
	{
		return qfalse;
	}

	// only high rank NPCs allowed
	if (self->NPC->rank < RANK_LT_COMM)
	{
		return qfalse;
	}

	// Cooldown
	if (!TIMER_Done(NPCS.NPC, "noKata"))
	{
		return qfalse;
	}

	// require a valid enemy with client state
	gentity_t* enemy = self->enemy;
	if (!enemy || !enemy->client)
	{
		return qfalse;
	}

	return qtrue;
}

static qboolean Jedi_CheckKataAttack(void)
{
	if (!TIMER_Done(NPCS.NPC, "KataTime"))
	{
		//still doin kata from last time
		return qfalse;
	}
	if (NPC_CanDoKata(NPCS.NPC))
	{
		//only top-level guys and bosses do this
		if (NPCS.ucmd.buttons & BUTTON_ATTACK)
		{
			//attacking
			if (g_saberNewControlScheme.integer
				&& !(NPCS.ucmd.buttons & BUTTON_FORCEPOWER)
				|| !g_saberNewControlScheme.integer
				&& !(NPCS.ucmd.buttons & BUTTON_ALT_ATTACK))
			{
				//not already going to do a kata move somehow
				if (NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//on the ground
					if (NPCS.ucmd.upmove <= 0 && NPCS.NPC->client->ps.fd.forceJumpCharge <= 0)
					{
						//not going to try to jump
						// --- Special attack frequency modifier ---
						float freqMod = 1.0f;
						if (g_npcSpecialAttackFreq.value > 0.0f)
						{
							freqMod = g_npcSpecialAttackFreq.value;
						}
						// Clamp to [0.01, 10.0] for sanity
						if (freqMod < 0.01f) freqMod = 0.01f;
						if (freqMod > 10.0f) freqMod = 10.0f;

						qboolean doSpecial = qfalse;
						if (Q_irand(0, g_npcspskill.integer + 1) && !Q_irand(0, 9))
						{
							// Default chance
							if (freqMod >= 1.0f || flrand(0.0f, 1.0f) < freqMod)
							{
								doSpecial = qtrue;
							}
						}
						else if (freqMod < 1.0f && flrand(0.0f, 1.0f) < freqMod)
						{
							// If freqMod is low, allow a rare special even if the above failed
							doSpecial = qtrue;
						}
						if (doSpecial)
						{
							NPCS.ucmd.upmove = 0;
							VectorClear(NPCS.NPC->client->ps.moveDir);
							if (g_saberNewControlScheme.integer)
							{
								NPCS.ucmd.buttons |= BUTTON_FORCEPOWER;
							}
							else
							{
								NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
							}
							return qtrue;
						}
					}
				}
			}
		}
		TIMER_Set(NPCS.NPC, "KataTime", Q_irand(5000, 7000));
	}
	return qfalse;
}

// Helper: return qtrue if the NPC class is one of the excluded large/animal/boss types
static qboolean NPC_IsExcludedForGestures(gentity_t* NPC)
{
	if (!NPC || !NPC->client)
	{
		return qfalse;
	}

	switch (NPC->client->NPC_class)
	{
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_SAND_CREATURE:
	case CLASS_DESANN:
		return qtrue;
	default:
		return qfalse;
	}
}

// Helper: return qtrue if both NPC and enemy are on the ground and NPC is in a neutral state
static qboolean NPC_CanReactToEnemy(gentity_t* NPC, gentity_t* enemy)
{
	if (!NPC || !NPC->client || !enemy || !enemy->client)
	{
		return qfalse;
	}

	// must both be on ground
	if (NPC->client->ps.groundEntityNum == ENTITYNUM_NONE ||
		enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	// NPC must not be attacking or in special saber animations
	if (PM_SaberInAttack(NPC->client->ps.saberMove) ||
		PM_SaberInStart(NPC->client->ps.saberMove) ||
		PM_SpinningSaberAnim(NPC->client->ps.torsoAnim) ||
		PM_SaberInSpecialAttack(NPC->client->ps.torsoAnim))
	{
		return qfalse;
	}

	// enemy must be in front of NPC
	if (!InFront(enemy->r.currentOrigin, NPC->r.currentOrigin, NPC->client->ps.viewangles, 0.7f))
	{
		return qfalse;
	}

	return qtrue;
}

// Helper: play gloat voice and optionally deactivate saber
static void NPC_PlayGloatAndMaybeSheathe(gentity_t* NPC)
{
	if (!NPC || !NPC->client)
	{
		return;
	}

	if (NPC->s.weapon == WP_SABER)
	{
		WP_DeactivateSaber(NPC);
	}

	G_AddVoiceEvent(NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), Q_irand(12000, 15000));
}

static void NPC_HandleSpeechDebounceAndIncrement(gentity_t* NPC)
{
	if (!NPC || !NPC->client)
	{
		return;
	}

	if (!TIMER_Done(NPC, "talkDebounce") || Q_irand(0, 10))
	{
		return;
	}

	if (NPCS.NPCInfo->enemyCheckDebounceTime >= 8)
	{
		return;
	}

	int speech = -1;
	switch (NPCS.NPCInfo->enemyCheckDebounceTime)
	{
	case 0:
	case 1:
	case 2:
		speech = EV_TAUNT1 + NPCS.NPCInfo->enemyCheckDebounceTime;
		break;
	case 3:
	case 4:
	case 5:
		speech = EV_GLOAT1 + (NPCS.NPCInfo->enemyCheckDebounceTime - 3);
		break;
	case 6:
	case 7:
		speech = EV_COMBAT1 + (NPCS.NPCInfo->enemyCheckDebounceTime - 6);
		break;
	default:
		break;
	}

	NPCS.NPCInfo->enemyCheckDebounceTime++;

	if (speech != -1)
	{
		G_AddVoiceEvent(NPC, speech, Q_irand(3000, 5000));
		TIMER_Set(NPC, "talkDebounce", Q_irand(5000, 7000));
	}
}

// Assumes these globals/types exist in your codebase:
// - gentity_t, playerState_t, npcInfo_t *NPCS.NPCInfo, gentity_t *NPCS.NPC
// - usercmd_t NPCS.ucmd;
// - qboolean jedi_in_camera;
// - TIMER_Set, TIMER_Done, Jedi_Move, Jedi_FaceEnemy, NPC_UpdateAngles
// - ForceThrow, PM_SaberInBrokenParry, PM_SaberInSpecialAttack,
//   PM_SpinningSaberAnim, PM_SaberInTransition, InFront, etc.

// =====================
// Input Helpers
// =====================

static inline void JediPressAttack(void)
{
	NPCS.ucmd.buttons |= BUTTON_ATTACK;
}

static inline void JediPressAltAttack(void)
{
	NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
}

// =====================
// Distance Helpers
// =====================

static float JediDistanceToEnemy(gentity_t* self)
{
	if (!self || !self->enemy)
	{
		return 99999.0f;
	}

	vec3_t diff = { 0 };
	VectorSubtract(self->enemy->r.currentOrigin, self->r.currentOrigin, diff);
	return VectorLength(diff);
}

static qboolean JediInAttackRange(gentity_t* self, float minDist, float maxDist)
{
	const float dist = JediDistanceToEnemy(self);
	return (dist >= minDist && dist <= maxDist) ? qtrue : qfalse;
}

static qboolean JediHasLineOfSight(gentity_t* self)
{
	if (!self || !self->enemy)
	{
		return qfalse;
	}

	vec3_t enemyOrg = { 0 };
	vec3_t selfOrg = { 0 };
	vec3_t viewAngles = { 0 };

	VectorCopy(self->enemy->r.currentOrigin, enemyOrg);
	VectorCopy(self->r.currentOrigin, selfOrg);
	VectorCopy(self->client->ps.viewangles, viewAngles);

	return InFront(enemyOrg, selfOrg, viewAngles, 0.5f);
}

// =====================
// Cooldown Helpers
// =====================

static qboolean JediAttackCooldownReady(gentity_t* self)
{
	return TIMER_Done(self, "cinematicAttackCooldown") ? qtrue : qfalse;
}

static void JediSetAttackCooldown(gentity_t* self, int ms)
{
	TIMER_Set(self, "cinematicAttackCooldown", ms);
}

// =====================
// Kata Helpers
// =====================

static qboolean Jedi_CanUseKata(gentity_t* self)
{
	const playerState_t* ps = &self->client->ps;

	// Must not be defending
	if (ps->saberBlocked != BLOCKED_NONE)
	{
		return qfalse;
	}

	// Must not already be in a committed saber move
	if (ps->saberMove != LS_NONE && !PM_SaberInTransition(ps->saberMove))
	{
		return qfalse;
	}

	// Must have some Force
	if (ps->fd.forcePower < 20)
	{
		return qfalse;
	}

	// Must be aggressive enough
	if (NPCS.NPCInfo->stats.aggression < 5)
	{
		return qfalse;
	}

	// Must have some Distance (no point-blank katas)
	if (JediDistanceToEnemy(self) < 200.0f)
	{
		return qfalse;
	}

	// Cooldown
	if (!TIMER_Done(NPCS.NPC, "noKata"))
	{
		return qfalse;
	}

	return qtrue;
}

// =====================
// Spacing Handler
// =====================

static void JediHandleSpacing(gentity_t* self)
{
	if (!self || !self->enemy)
	{
		return;
	}

	const float dist = JediDistanceToEnemy(self);
	const qboolean airborne = (qboolean)(self->client->ps.groundEntityNum == ENTITYNUM_NONE);

	// =====================================================
	// 1. Long-range: Jump-in attacks (350+ units)
	// =====================================================
	if (dist > 350.0f)
	{
		// Do NOT allow jump-ins during cinematic camera
		if (!jedi_in_camera)
		{
			// Only attempt a jump-in every 2–4 seconds
			if (level.time >= self->NPC->jumpTime)
			{
				// 1 in 20 chance per attempt
				if (!Q_irand(0, 19))
				{
					Jedi_FaceEnemy(qtrue);
					NPC_UpdateAngles(qtrue, qtrue);

					// Jump forward
					NPCS.ucmd.upmove = 127;
					NPCS.ucmd.forwardmove = 127;

					// Only trigger saber special once airborne
					if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
					{
						// Only allow these if kata conditions are met
						if (Jedi_CanUseKata(self))
						{
							switch (Q_irand(0, 2))
							{
							case 0:
								self->client->ps.saberMove = Jedi_SmartDFAOn() ? LS_A_LUNGE : LS_A_JUMP_T__B_; // DFA (item 369: with g_saberAIDFA the AI picks its DFAs in Jedi_TryDFA; this one had no jump and came from 350+ units)
								break;
							case 1:
								self->client->ps.saberMove = LS_A_LUNGE;      // Lunge
								break;
							case 2:
								self->client->ps.saberMove = LS_SPINATTACK;   // Spin
								break;
							}
							TIMER_Set(NPCS.NPC, "noKata", jedi_get_kata_cooldown_duration());
						}
					}

					// Set next allowed jump-in time (2–4 seconds)
					self->NPC->jumpTime = level.time + Q_irand(2000, 4000);

					return;
				}
			}
		}

		// Normal chase (also used during _camera)
		NPCS.NPCInfo->goalEntity = self->enemy;
		Jedi_Move(self->enemy, qfalse);
		NPCS.ucmd.forwardmove = 127;
		Jedi_FaceEnemy(qtrue);
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	// =====================================================
	// 2. Mid-range: Dash-in lunges (200–350 units)
	// =====================================================
	if (dist > 200.0f)
	{
		if (level.time >= self->NPC->jumpTime)
		{
			// 1 in 10 chance per attempt
			if (!Q_irand(0, 9))
			{
				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);

				// Burst forward
				NPCS.ucmd.forwardmove = 127;

				if (airborne && !jedi_in_camera)
				{
					// Only allow this special if kata is allowed
					if (Jedi_CanUseKata(self))
					{
						self->client->ps.saberMove = LS_A_LUNGE;
						self->client->ps.weaponTime = 400;
						TIMER_Set(NPCS.NPC, "noKata", jedi_get_kata_cooldown_duration());
					}
				}

				// Set next allowed jump-in time (2–4 seconds)
				self->NPC->jumpTime = level.time + Q_irand(2000, 4000);

				return;
			}
		}

		// Normal chase
		NPCS.NPCInfo->goalEntity = self->enemy;
		Jedi_Move(self->enemy, qfalse);
		NPCS.ucmd.forwardmove = 127;
		Jedi_FaceEnemy(qtrue);
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	// =====================================================
	// 3. Close-range: Circle-strafe approach (80–200 units)
	// =====================================================
	vec3_t pvel = { 0 };
	if (self->enemy->client)
	{
		VectorCopy(self->enemy->client->ps.velocity, pvel);
	}
	else
	{
		VectorClear(pvel); // or copy from self->enemy->s.pos.trDelta if appropriate
	}

	float pSpeed = VectorLength(pvel);

	// bug fix 2026-11-10: the checks below read pvel[0] / pvel[1], the WORLD x / y velocity, as if they were the
	// enemy's motion toward / across the NPC, so "backing up" (forwardmove 127) fired whenever he walked toward world
	// -x, even straight into the NPC. Now measured along the NPC -> enemy line and across it.
	vec3_t to_enemy_dir = { 0 }, side_dir = { 0 };
	VectorSubtract(self->enemy->r.currentOrigin, self->r.currentOrigin, to_enemy_dir);
	to_enemy_dir[2] = 0;
	VectorNormalize(to_enemy_dir);
	VectorSet(side_dir, to_enemy_dir[1], -to_enemy_dir[0], 0); // the NPC's right when it faces him
	const float p_away = DotProduct(pvel, to_enemy_dir); // > 0: he moves away from the NPC
	const float p_side = DotProduct(pvel, side_dir); // > 0: he moves to the NPC's right (his left)

	if (pSpeed > 50.0f)
	{
		// Player strafing right
		if (p_side < -80)
		{
			NPCS.ucmd.rightmove = -64;
			NPCS.ucmd.forwardmove = 48;
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}

		// Player strafing left
		if (p_side > 80)
		{
			NPCS.ucmd.rightmove = 64;
			NPCS.ucmd.forwardmove = 48;
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}

		// Player backing up
		if (p_away > 80)
		{
			NPCS.ucmd.forwardmove = 127;
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}

		// Player rushing forward
		if (p_away < -80)
		{
			NPCS.ucmd.rightmove = (Q_irand(0, 1) ? 64 : -64);
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}
	}

	// =====================================================
	// 4. Too close: back off slightly
	// =====================================================
	if (dist < 48.0f)
	{
		NPCS.ucmd.forwardmove = -32;
		return;
	}

	// =====================================================
	// 5. Ideal range — do nothing
	// =====================================================
	// Let attack logic take over
}

static void JediHandleCounterattacks(gentity_t* self)
{
	if (!self || !self->enemy || !self->client)
		return;

	saberBlockedType_t blockType = (saberBlockedType_t)self->client->ps.saberBlocked;

	// Use existing saberBlockingTime as the cooldown
	if (self->client->ps.saberBlockingTime > level.time)
		return;

	switch (blockType)
	{
	case BLOCKED_BOUNCE_MOVE:
	case BLOCKED_ATK_BOUNCE:
		self->NPC->counterFlags |= AIFLAG_COUNTERATTACK;
		break;

	case BLOCKED_PARRY_BROKEN:
		self->NPC->counterFlags |= AIFLAG_HEAVYCOUNTER;
		self->NPC->counterFlags |= AIFLAG_RIPOSTE;
		break;

	case BLOCKED_UPPER_RIGHT:
	case BLOCKED_UPPER_LEFT:
	case BLOCKED_LOWER_RIGHT:
	case BLOCKED_LOWER_LEFT:
	case BLOCKED_TOP:
		self->NPC->counterFlags |= AIFLAG_COUNTERATTACK;
		break;

	case BLOCKED_UPPER_RIGHT_PROJ:
	case BLOCKED_UPPER_LEFT_PROJ:
	case BLOCKED_LOWER_RIGHT_PROJ:
	case BLOCKED_LOWER_LEFT_PROJ:
	case BLOCKED_TOP_PROJ:
		self->NPC->counterFlags |= AIFLAG_FORCECOUNTER;
		break;

	case BLOCKED_BACK:
		self->NPC->counterFlags |= AIFLAG_SPINCOUNTER;
		break;

	default:
		return;
	}

	// Reuse saberBlockingTime as the counter cooldown
	self->client->ps.saberBlockingTime = level.time + 500;
}

static saberCombo_t JediBuildCombo(const saberMoveName_t* moves, int maxLen)
{
	saberCombo_t combo = { 0 };
	combo.valid = qtrue;
	combo.useForcePushFinisher = qfalse;

	for (int i = 0; i < maxLen; i++)
	{
		combo.moves[i] = moves[i];
		if (moves[i] == LS_NONE)
		{
			combo.length = i;
			return combo;
		}
	}

	combo.length = maxLen;
	return combo;
}

// =====================
// Combo Selection Logic
// =====================

static saberCombo_t JediChooseCombo(gentity_t* self)
{
	saberCombo_t combo = { 0 };
	combo.valid = qfalse;
	combo.length = 0;
	combo.useForcePushFinisher = qfalse;

	if (jedi_in_camera)
	{
		return combo; // don't do this in camera mode
	}

	if (!self || !self->enemy)
	{
		return combo;
	}

	// =====================
	// Counterattack Override
	// =====================
	if (self->NPC->counterFlags & AIFLAG_HEAVYCOUNTER)
	{
		const saberMoveName_t* chosen =
			s_heavyComboPool[Q_irand(0, ARRAY_LEN(s_heavyComboPool) - 1)];

		self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		return JediBuildCombo(chosen, 4);
	}

	if (self->NPC->counterFlags & AIFLAG_RIPOSTE)
	{
		const saberMoveName_t* chosen =
			s_duelistCounterPool[Q_irand(0, ARRAY_LEN(s_duelistCounterPool) - 1)];

		self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		return JediBuildCombo(chosen, 3);
	}

	if (self->NPC->counterFlags & AIFLAG_COUNTERATTACK)
	{
		const saberMoveName_t* chosen =
			s_lightComboPool[Q_irand(0, ARRAY_LEN(s_lightComboPool) - 1)];

		self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		return JediBuildCombo(chosen, 3);
	}

	if (self->NPC->counterFlags & AIFLAG_FORCECOUNTER)
	{
		self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		combo.valid = qtrue;
		combo.length = 1;
		combo.moves[0] = LS_NONE;
		combo.useForcePushFinisher = qtrue;
		return combo;
	}

	if (self->NPC->counterFlags & AIFLAG_SPINCOUNTER)
	{
		self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
			AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
			AIFLAG_SPINCOUNTER);

		combo.valid = qtrue;
		combo.length = 1;
		combo.moves[0] = LS_SPINATTACK;
		return combo;
	}

	// =====================
	// Normal Combo Logic
	// =====================

	const int style = self->client->ps.fd.saberAnimLevel;

	// 70% chance signature combo, 30% chance pool combo
	const qboolean useSignature = (Q_irand(0, 9) < 7) ? qtrue : qfalse;

	const saberMoveName_t* chosen = NULL;
	int maxLen = 0;

	// -------------------------
	// Signature combos
	// -------------------------
	if (useSignature)
	{
		switch (style)
		{
		case SS_FAST:
		case SS_TAVION:
			chosen = s_fastSignatureCombos[Q_irand(0, ARRAY_LEN(s_fastSignatureCombos) - 1)];
			maxLen = 4;
			break;

		case SS_MEDIUM:
			chosen = s_mediumSignatureCombos[Q_irand(0, ARRAY_LEN(s_mediumSignatureCombos) - 1)];
			maxLen = 4;
			break;

		case SS_STRONG:
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
			chosen = s_strongSignatureCombos[Q_irand(0, ARRAY_LEN(s_strongSignatureCombos) - 1)];
			maxLen = 4;
			break;

		case SS_DUAL:
			chosen = s_dualSignatureCombos[Q_irand(0, ARRAY_LEN(s_dualSignatureCombos) - 1)];
			maxLen = 4;
			break;

		case SS_STAFF:
			chosen = s_staffSignatureCombos[Q_irand(0, ARRAY_LEN(s_staffSignatureCombos) - 1)];
			maxLen = 4;
			break;

		default:
			chosen = s_mediumSignatureCombos[Q_irand(0, ARRAY_LEN(s_mediumSignatureCombos) - 1)];
			maxLen = 4;
			break;
		}
	}
	else
	{
		// -------------------------
		// Pool combos
		// -------------------------

		// 20% chance heavy pool, 20% chance duelist counter pool, 60% light pool
		const int roll = Q_irand(0, 9);

		if (roll < 2)
		{
			chosen = s_heavyComboPool[Q_irand(0, ARRAY_LEN(s_heavyComboPool) - 1)];
			maxLen = 4;
		}
		else if (roll < 4)
		{
			chosen = s_duelistCounterPool[Q_irand(0, ARRAY_LEN(s_duelistCounterPool) - 1)];
			maxLen = 3;
		}
		else
		{
			chosen = s_lightComboPool[Q_irand(0, ARRAY_LEN(s_lightComboPool) - 1)];
			maxLen = 3;
		}
	}

	if (!chosen)
	{
		return combo;
	}

	// -------------------------
	// Copy moves into combo struct
	// -------------------------
	for (int i = 0; i < maxLen; i++)
	{
		combo.moves[i] = chosen[i];

		if (chosen[i] == LS_NONE)
		{
			maxLen = i;
			break;
		}
	}

	combo.length = maxLen;
	combo.valid = (maxLen > 0) ? qtrue : qfalse;

	if (!combo.valid)
	{
		return combo;
	}

	// -------------------------
	// Optional Force Push finisher
	// -------------------------
	if (combo.length >= 2 &&
		self->client->ps.fd.forcePowerLevel[FP_PUSH] >= FORCE_LEVEL_1 &&
		self->client->ps.fd.forcePower >= 10 &&
		!Q_irand(0, 5)) // ~1 in 6 combos get a Force Push finisher
	{
		combo.useForcePushFinisher = qtrue;
	}

	return combo;
}

// =====================
// Combo Execution Logic
// =====================

static void JediExecuteCombo(gentity_t* self, const saberCombo_t* combo)
{
	if (!self || !combo->valid || combo->length <= 0)
	{
		return;
	}

	// Execute each move in the combo (g_saberAIRhythm: only start a string of swings, Jedi_RhythmHold)
	if (Jedi_RhythmOn())
	{
		JediPressAttack();
	}
	else
		for (int i = 0; i < combo->length; i++)
		{
			saberMoveName_t move = combo->moves[i];
			if (move == LS_NONE)
			{
				break;
			}

			if (Jedi_SmartDFAOn() && (move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH || move == LS_A_JUMP_T__B_))
			{//item 369: no DFA out of a canned combo (no jump, no opening check), Jedi_TryDFA picks them
				move = LS_A_T2B;
			}
			self->client->ps.saberMove = move;
			JediPressAttack();
		}

	// Optional Force Push finisher
	if (combo->useForcePushFinisher)
	{
		if (self->client->ps.fd.forcePower >= 10 &&
			self->client->ps.fd.forcePowerLevel[FP_PUSH] >= FORCE_LEVEL_1)
		{
			ForceThrow(self, qfalse);
		}
	}

	// Apply cooldown so we don't spam combos
	JediSetAttackCooldown(self, Q_irand(40, 90) * 1000); // 2026-11-14: was Q_irand(40000, 90000), over the irand range limit (QRAND_MAX)
}

// =====================
// Should the Jedi attempt a cinematic combo?
// =====================

static qboolean JediShouldAttack(gentity_t* self)
{
	if (!self || !self->enemy)
	{
		return qfalse;
	}

	// If too far away, move toward the enemy even in cinematic mode
	if (NPCS.NPC->enemy)
	{
		float dist = JediDistanceToEnemy(NPCS.NPC);

		if (dist > 192.0f)
		{
			// Move forward to close the gap
			NPCS.ucmd.forwardmove = 64;

			// Face the enemy
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}

	// Do not override special saber states
	if (PM_SaberInBrokenParry(self->client->ps.saberMove) ||
		PM_SaberInSpecialAttack(self->client->ps.torsoAnim) ||
		PM_SpinningSaberAnim(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	// Must be on the ground
	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	// Enemy must also be on the ground (prevents weird mid-air combos)
	if (self->enemy->client &&
		self->enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	// Must have line of sight and be facing the enemy
	if (!JediHasLineOfSight(self))
	{
		return qfalse;
	}

	// Preferred cinematic combo range
	// (tight enough to hit, far enough to not clip)
	if (!JediInAttackRange(self, 64.0f, 192.0f))
	{
		return qfalse;
	}

	// Cooldown prevents spam
	if (!JediAttackCooldownReady(self))
	{
		return qfalse;
	}

	// Optional: avoid combos if stunned, pushed, or recovering
	if (self->client->ps.weaponTime > 0)
	{
		return qfalse;
	}

	return qtrue;
}

static void Jedi_Attack(void)
{
	const int curmove = NPCS.NPC->client->ps.saberMove;

	// If in pain animation, do not attack
	if (NPCS.NPC->painDebounceTime > level.time)
	{
		if (Q_irand(0, 1))
		{
			Jedi_FaceEnemy(qtrue);
		}

		NPC_UpdateAngles(qtrue, qtrue);

		// Handle Kyle grab sequence
		if (NPCS.NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
		{
			if (NPCS.NPC->client->ps.torsoTimer <= 200)
			{
				if (Kyle_CanDoGrab() &&
					NPC_EnemyRangeFromBolt(NPCS.NPC->client->renderInfo.handRBolt) < 88.0f)
				{
					// Perform grab
					if (g_npcspskill.integer >= 1)
					{
						NPC_GrabPlayer();
					}
					else
					{
						Kyle_GrabEnemy();
					}
					return;
				}

				// Missed grab
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_KYLE_MISS,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPCS.NPC->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
				return;
			}
		}
		return;
	}

	// Handle saber lock behavior
	if (NPCS.NPC->client->ps.saberLockTime > level.time)
	{
		// Rare chance to Force Push out of a losing lock
		if (NPCS.NPC->client->ps.fd.forcePowerLevel[FP_PUSH] > FORCE_LEVEL_2 &&
			NPCS.NPC->client->ps.saberLockTime < level.time + 5000 &&
			!Q_irand(0, 10))
		{
			if (!Jedi_Trainer(NPCS.NPC) || g_saberLockCinematicCamera.integer < 1)
			{
				ForceThrow(NPCS.NPC, qfalse);
			}
		}
		else
		{
			float chance = 0.0f;

			// Strong pushers
			if (NPCS.NPC->client->NPC_class == CLASS_DESANN ||
				NPCS.NPC->client->NPC_class == CLASS_SITHLORD ||
				NPCS.NPC->client->NPC_class == CLASS_VADER ||
				NPCS.NPC->client->NPC_class == CLASS_YODA ||
				!Q_stricmp("MD_Yoda", NPCS.NPC->NPC_type) ||
				!Q_stricmp("md_yoda_ep2", NPCS.NPC->NPC_type) ||
				!Q_stricmp("md_yod_mof", NPCS.NPC->NPC_type) ||
				!Q_stricmp("md_yoda_gd", NPCS.NPC->NPC_type) ||
				!Q_stricmp("Yoda", NPCS.NPC->NPC_type) ||
				!Q_stricmp("md_grogu", NPCS.NPC->NPC_type))
			{
				chance = (g_npcspskill.integer ? 4.0f : 3.0f);
			}
			// Mid-tier pushers
			else if (NPCS.NPC->client->NPC_class == CLASS_TAVION ||
				NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER ||
				NPCS.NPC->client->NPC_class == CLASS_ALORA ||
				(NPCS.NPC->client->NPC_class == CLASS_KYLE && (NPCS.NPC->spawnflags & 1)))
			{
				chance = 2.0f + g_npcspskill.value;
			}
			else if (NPCS.NPC->client->NPC_class == CLASS_REBORN)
			{
				chance = 1.5f + g_npcspskill.value;
			}
			// Rank-based pushers
			else
			{
				const float max_chance = (float)(RANK_LT) / 2.0f + 3.0f; //5?
				if (!g_npcspskill.value)
				{
					chance = (float)(NPCS.NPCInfo->rank) / 2.0f;
				}
				else
				{
					chance = (float)(NPCS.NPCInfo->rank) / 2.0f + 1.0f;
				}
				if (chance > max_chance)
				{
					chance = max_chance;
				}
			}

			// Boss modifiers
			if (NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
			{
				chance += Q_irand(0, 2);
			}
			else if (NPCS.NPCInfo->aiFlags & NPCAI_SUBBOSS_CHARACTER)
			{
				chance += Q_irand(-1, 1);
			}

			// Attempt to push back in saber lock
			if (flrand(-4.0f, chance) >= 0.0f &&
				!(NPCS.NPC->client->ps.pm_flags & PMF_ATTACK_HELD))
			{
				NPCS.ucmd.buttons |= BUTTON_ATTACK;
			}
		}

		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	// If we dropped our saber, go after it
	if (NPCS.NPC->client->ps.saberInFlight)
	{
		// Saber is not in hand
		if (NPCS.NPC->client->ps.saberEntityNum > 0 &&
			NPCS.NPC->client->ps.saberEntityNum < ENTITYNUM_NONE) // player is 0
		{
			if (g_entities[NPCS.NPC->client->ps.saberEntityNum].s.pos.trType == TR_STATIONARY)
			{
				// Saber fell to the ground, try to pull it back
				if (Jedi_CanPullBackSaber(NPCS.NPC))
				{
					NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
					NPCS.NPCInfo->goalEntity = &g_entities[NPCS.NPC->client->ps.saberEntityNum];
					NPCS.ucmd.buttons |= BUTTON_ATTACK;

					if (NPCS.NPC->enemy && NPCS.NPC->enemy->health > 0)
					{
						// Get our saber back now
						Jedi_Move(NPCS.NPCInfo->goalEntity, qfalse);
						NPC_UpdateAngles(qtrue, qtrue);

						if (NPCS.NPC->enemy->s.weapon == WP_SABER)
						{
							// Continue evasion while retrieving saber
							vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
							float enemy_dist = 0.0f, enemy_movespeed = 0.0f;

							jedi_set_enemy_info(
								enemy_dest,
								enemy_dir,
								&enemy_dist,
								enemy_movedir,
								&enemy_movespeed,
								300);

							Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
						}
						return;
					}
				}
				else
				{
					if (NPCS.NPC->enemy && NPCS.NPC->enemy->health > 0)
					{
						if (NPCS.NPC->enemy->s.weapon == WP_SABER)
						{
							//be sure to continue evasion even if can't pull back saber yet
							vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
							float enemy_dist = 0.0f, enemy_movespeed = 0.0f;
							jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);
							Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
						}
					}
				}
			}
			if (NPCS.NPC->enemy && NPCS.NPC->enemy->health > 0)
			{
				if (NPCS.NPC->enemy->s.weapon == WP_SABER)
				{
					//be sure to continue evasion even if can't pull back saber yet
					vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
					float enemy_dist = 0.0f, enemy_movespeed = 0.0f;
					jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);
					Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
				}
			}
		}
	}

	if (NPCS.NPC->enemy)
	{
		// Enemy is dead, and we killed them
		if (NPCS.NPC->enemy->health <= 0 &&
			NPCS.NPC->enemy->enemy == NPCS.NPC &&
			(NPCS.NPC->client->playerTeam != NPCTEAM_PLAYER ||
				(NPCS.NPC->client->NPC_class == CLASS_KYLE || NPCS.NPC->client->NPC_class == CLASS_YODA &&
					(NPCS.NPC->spawnflags & 1) && (NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS))))
		{
			// Keep looking for other enemies
			NPCS.NPCInfo->enemyCheckDebounceTime = 0;

			// Non-saber users that may gloat
			if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
				NPCS.NPC->client->NPC_class == CLASS_MANDO ||
				(NPCS.NPC->client->NPC_class == CLASS_REBORN && NPCS.NPC->s.weapon != WP_SABER) ||
				NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER)
			{
				if (NPCS.NPCInfo->walkDebounceTime < level.time && NPCS.NPCInfo->walkDebounceTime >= 0)
				{
					TIMER_Set(NPCS.NPC, "gloatTime", 10000);
					NPCS.NPCInfo->walkDebounceTime = -1;
				}

				if (!TIMER_Done(NPCS.NPC, "gloatTime"))
				{
					// Walk toward the fallen enemy if allowed to chase
					if (DistanceHorizontalSquared(NPCS.NPC->client->renderInfo.eyePoint,
						NPCS.NPC->enemy->r.currentOrigin) > 4096 &&
						(NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)) // 64 squared
					{
						NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
						Jedi_Move(NPCS.NPC->enemy, qfalse);
						NPCS.ucmd.buttons |= BUTTON_WALKING;
					}
					else
					{
						TIMER_Set(NPCS.NPC, "gloatTime", 0);
					}
				}
				else if (NPCS.NPCInfo->walkDebounceTime == -1)
				{
					NPCS.NPCInfo->walkDebounceTime = -2;
					G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 3000);
					jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = level.time + 3000;
					NPCS.NPCInfo->desiredPitch = 0;
					NPCS.NPCInfo->goalEntity = NULL;
				}

				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}

			// Clear parry timer and saber block state
			if (!TIMER_Done(NPCS.NPC, "parryTime"))
			{
				TIMER_Set(NPCS.NPC, "parryTime", -1);
				NPCS.NPC->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + 500;
			}

			NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;

			if ((!NPCS.NPC->client->ps.saberHolstered) || NPCS.NPC->client->ps.saberInFlight)
			{
				// Saber is still on (or in flight), erode aggression and keep facing enemy
				Jedi_AggressionErosion(-2);

				if (!(!NPCS.NPC->client->ps.saberHolstered) && !NPCS.NPC->client->ps.saberInFlight)
				{
					// Saber turned off in hand, gloat
					G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 6000);
					jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = level.time + 6000;
					NPCS.NPCInfo->desiredPitch = 0;
					NPCS.NPCInfo->goalEntity = NULL;
				}

				TIMER_Set(NPCS.NPC, "gloatTime", 10000);
			}

			if ((!NPCS.NPC->client->ps.saberHolstered) ||
				NPCS.NPC->client->ps.saberInFlight ||
				!TIMER_Done(NPCS.NPC, "gloatTime"))
			{
				// Keep walking toward the fallen enemy if allowed to chase
				if (DistanceHorizontalSquared(NPCS.NPC->client->renderInfo.eyePoint,
					NPCS.NPC->enemy->r.currentOrigin) > 4096 &&
					(NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)) // 64 squared
				{
					NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
					Jedi_Move(NPCS.NPC->enemy, qfalse);
					NPCS.ucmd.buttons |= BUTTON_WALKING;
				}
				else
				{
					// Reached the body; optionally heal or recharge
					if (NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth)
					{
						if (NPCS.NPC->client->saber[0].type == SABER_SITH_SWORD &&
							NPCS.NPC->client->weaponGhoul2[0] != NULL)
						{
							Tavion_SithSwordRecharge();
						}
						else if ((NPCS.NPC->client->ps.fd.forcePowersKnown & (1 << FP_HEAL)) &&
							!(NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_HEAL)))
						{
							ForceHeal(NPCS.NPC);

							if (NPC_IsJedi(NPCS.NPC))
							{
								// Do deflect taunt...
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 5000 + Q_irand(0, 15000));
							}
						}
					}
				}

				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}
		}
	}

	// If we do not have a valid enemy, handle special cases and idle
	if (NPCS.NPC->enemy &&
		NPCS.NPC->enemy->s.weapon == WP_TURRET &&
		!Q_stricmp("PAS", NPCS.NPC->enemy->classname))
	{
		if (NPCS.NPC->enemy->count <= 0)
		{
			// Turret is out of ammo
			if (NPCS.NPC->enemy->activator && NPC_ValidEnemy(NPCS.NPC->enemy->activator))
			{
				gentity_t* turretOwner = NPCS.NPC->enemy->activator;
				G_ClearEnemy(NPCS.NPC);
				G_SetEnemy(NPCS.NPC, turretOwner);
			}
			else
			{
				G_ClearEnemy(NPCS.NPC);
			}
		}
	}
	else if (NPCS.NPC->enemy &&
		NPCS.NPC->enemy->NPC &&
		(NPCS.NPC->enemy->NPC->charmedTime > level.time))
	{
		// Enemy was charmed
		if (OnSameTeam(NPCS.NPC, NPCS.NPC->enemy))
		{
			// Now on our team
			G_ClearEnemy(NPCS.NPC);
		}
	}

	if (NPCS.NPC->client->playerTeam == NPCTEAM_ENEMY &&
		NPCS.NPC->client->enemyTeam == NPCTEAM_PLAYER &&
		NPCS.NPC->enemy &&
		NPCS.NPC->enemy->client &&
		NPCS.NPC->enemy->client->playerTeam != NPCS.NPC->client->enemyTeam &&
		OnSameTeam(NPCS.NPC, NPCS.NPC->enemy) &&
		!(NPCS.NPC->r.svFlags & SVF_LOCKEDENEMY))
	{
		// An evil Jedi somehow got another evil NPCS.NPC as an enemy; likely charm expired
		if (!NPC_ValidEnemy(NPCS.NPC->enemy))
		{
			G_ClearEnemy(NPCS.NPC);
		}
	}

	NPC_CheckEnemy(qtrue, qtrue, qtrue);

	if (!NPCS.NPC->enemy)
	{
		NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;

		if (NPCS.NPCInfo->tempBehavior == BS_HUNT_AND_KILL)
		{
			// Lost the target, revert to default behavior
			NPCS.NPCInfo->tempBehavior = BS_DEFAULT;
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}

		Jedi_Patrol(); // Previously called Idle
		return;
	}

	// Always face enemy if we have one
	NPCS.NPCInfo->combatMove = qtrue;

	// Track the enemy and attempt to kill them
	Jedi_Combat();

	if (!(NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES) ||
		((NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_HEAL)) &&
			NPCS.NPC->client->ps.fd.forcePowerLevel[FP_HEAL] < FORCE_LEVEL_2))
	{
		// Do not move while healing or when not allowed to chase
		NPCS.ucmd.forwardmove = 0;
		NPCS.ucmd.rightmove = 0;

		if (NPCS.ucmd.upmove > 0)
		{
			NPCS.ucmd.upmove = 0;
		}

		NPCS.NPC->client->ps.fd.forceJumpCharge = 0;
		VectorClear(NPCS.NPC->client->ps.moveDir);
	}

	// While in the air, clear movement to avoid jump issues
	if (NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		NPCS.ucmd.forwardmove = 0;
		NPCS.ucmd.rightmove = 0;
		VectorClear(NPCS.NPC->client->ps.moveDir);
	}

	if (!TIMER_Done(NPCS.NPC, "duck"))
	{
		NPCS.ucmd.upmove = -127;
	}

	if ((NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER || NPCS.NPCInfo->aiFlags & NPCAI_SUBBOSS_CHARACTER) ||
		NPCS.NPC->client->NPC_class != CLASS_BOBAFETT &&
		NPCS.NPC->client->NPC_class != CLASS_MANDO &&
		(NPCS.NPC->client->NPC_class != CLASS_REBORN || NPCS.NPC->s.weapon == WP_SABER) &&
		(NPCS.NPC->client->NPC_class != CLASS_SITHLORD || NPCS.NPC->s.weapon == WP_SABER) &&
		NPCS.NPC->client->NPC_class != CLASS_ROCKETTROOPER)
	{
		if (PM_SaberInBrokenParry(NPCS.NPC->client->ps.saberMove) ||
			NPCS.NPC->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN)
		{
			// Do not pull saber while being blocked
			NPCS.ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER | BUTTON_KICK | BUTTON_BLOCK);
		}
	}

	if ((NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE) || // Not allowed to attack
		(((NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_HEAL)) &&
			NPCS.NPC->client->ps.fd.forcePowerLevel[FP_HEAL] < FORCE_LEVEL_3)) ||
		((NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER) &&
			!NPCS.NPC->client->ps.saberInFlight)) // Saber in water
	{
		NPCS.ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER);
	}

	if (NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
	{
		NPCS.ucmd.upmove = 0;
		NPCS.NPC->client->ps.fd.forceJumpCharge = 0;
	}

	if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT &&
		NPCS.NPC->client->NPC_class != CLASS_MANDO &&
		(NPCS.NPC->client->NPC_class != CLASS_REBORN || NPCS.NPC->s.weapon == WP_SABER) &&
		(NPCS.NPC->client->NPC_class != CLASS_SITHLORD || NPCS.NPC->s.weapon == WP_SABER) &&
		NPCS.NPC->client->NPC_class != CLASS_ROCKETTROOPER)
	{
		Jedi_CheckDecreasesaber_anim_level();
	}    // Enemy attack vocalization (anger noises)
	if ((NPCS.ucmd.buttons & BUTTON_ATTACK) && NPCS.NPC->client->playerTeam == NPCTEAM_ENEMY)
	{
		if (Q_irand(0, NPCS.NPC->client->ps.fd.saberAnimLevel) > 0 &&
			Q_irand(0, NPCS.NPC->client->pers.maxHealth + 10) > NPCS.NPC->health &&
			!Q_irand(0, 3))
		{
			// More hurt + stronger attack = more likely to play anger sound
			G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 10000);
		}
	}

	// Kata attacks override everything else
	if (Jedi_CheckKataAttack())
	{
		// Doing a kata attack
	}
	else
	{
		// Special combat behavior for saber-using NPCs
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT &&
			NPCS.NPC->client->NPC_class != CLASS_MANDO &&
			(NPCS.NPC->client->NPC_class != CLASS_REBORN || NPCS.NPC->s.weapon == WP_SABER) &&
			(NPCS.NPC->client->NPC_class != CLASS_SITHLORD || NPCS.NPC->s.weapon == WP_SABER) &&
			NPCS.NPC->client->NPC_class != CLASS_ROCKETTROOPER)
		{
			// High-tier NPCs may activate Force Speed if the player does
			if (NPCS.NPC->client->NPC_class == CLASS_TAVION ||
				NPCS.NPC->client->NPC_class == CLASS_YODA ||
				NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER ||
				NPCS.NPC->client->NPC_class == CLASS_ALORA ||
				(g_npcspskill.integer &&
					(NPCS.NPC->client->NPC_class == CLASS_DESANN ||
						NPCS.NPC->client->NPC_class == CLASS_SITHLORD ||
						NPCS.NPC->client->NPC_class == CLASS_VADER ||
						NPCS.NPCInfo->rank >= Q_irand(RANK_CREWMAN, RANK_CAPTAIN))))
			{
				if (NPCS.NPC->enemy &&
					NPCS.NPC->enemy->s.number < MAX_CLIENTS &&
					NPCS.NPC->enemy->client &&
					(NPCS.NPC->enemy->client->ps.fd.forcePowersActive & (1 << FP_SPEED)) &&
					!(NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_SPEED)))
				{
					int chance = 0;
					switch (g_npcspskill.integer)
					{
					case 0:
						chance = 9;
						break;
					case 1:
						chance = 3;
						break;
					case 2:
						chance = 1;
						break;
					default:
						break;
					}

					if (!Q_irand(0, chance))
					{
						ForceSpeed(NPCS.NPC, 0);
					}
				}
			}
		}

		// Alora special movement and attacks
		if (NPCS.NPC->client->NPC_class == CLASS_ALORA && !npc_is_sith_lord(NPCS.NPC))
		{
			// Special dual saber throw
			if (NPCS.ucmd.buttons & BUTTON_ALT_ATTACK)
			{
				if (NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DUAL &&
					!NPCS.NPC->client->ps.saberInFlight)
				{
					if (Distance(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) >= 120)
					{
						NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_ALORA_SPIN_THROW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						NPCS.NPC->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
					}
				}
			}
			// Alora flip-toward-player behavior
			else if (NPCS.NPC->enemy
				&& NPCS.ucmd.forwardmove > 0
				&& fabs((float)(NPCS.ucmd.rightmove)) < 32
				&& !(NPCS.ucmd.buttons & BUTTON_WALKING)
				&& !(NPCS.ucmd.buttons & BUTTON_ATTACK)
				&& NPCS.NPC->client->ps.saberMove == LS_READY
				&& (NPCS.NPC->client->ps.legsAnim == BOTH_RUN_DUAL || NPCS.NPC->client->ps.legsAnim == BOTH_RUN_DUAL_BDROID))
			{
				if (Distance(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) > 80)
				{
					if (NPCS.NPC->client->ps.legsAnim == BOTH_FLIP_F
						|| NPCS.NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_1_MD2
						|| NPCS.NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_2_MD2
						|| NPCS.NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_3_MD2
						|| NPCS.NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_1
						|| NPCS.NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_2
						|| NPCS.NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_3)
					{
						if (NPCS.NPC->client->ps.legsTimer <= 200 && Q_irand(0, 2))
						{
							NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
					else if (!Q_irand(0, 6))
					{
						NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
			}
		}
	}

	/* -------------------------------------------------------------------------
	   Main cleaned interaction logic
	   - Call this where your original block ran.
	   - Preserves original animations, voice events and timing.
	   ------------------------------------------------------------------------- */
	if (NPCS.NPC && NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS)
	{
		gentity_t* enemy = NPCS.NPC->enemy;

		// quick exclusion by class
		if (NPC_IsExcludedForGestures(NPCS.NPC))
		{
			// excluded classes do nothing here
		}
		else if (NPC_CanReactToEnemy(NPCS.NPC, enemy) && IsSurrendering(enemy))
		{
			// Enemy is surrendering: gloat and sheathe saber if needed
			NPC_PlayGloatAndMaybeSheathe(NPCS.NPC);
			return;
		}
		else if (NPC_CanReactToEnemy(NPCS.NPC, enemy) && IsCowering(enemy))
		{
			// Enemy is cowering: gloat and sheathe saber if needed
			NPC_PlayGloatAndMaybeSheathe(NPCS.NPC);
			return;
		}
		else if (NPC_CanReactToEnemy(NPCS.NPC, enemy) && (enemy->client->ps.communicatingflags & (1 << CF_RESPECTING)))
		{
			// Enemy is showing respect: NPCS.NPC bows or handsignal and may speak
			if (NPCS.NPC->s.weapon == WP_SABER)
			{
				WP_DeactivateSaber(NPCS.NPC);
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

				NPC_HandleSpeechDebounceAndIncrement(NPCS.NPC);
			}
			else
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

				NPC_HandleSpeechDebounceAndIncrement(NPCS.NPC);
			}
		}
		else if (NPC_CanReactToEnemy(NPCS.NPC, enemy) && (enemy->client->ps.communicatingflags & (1 << CF_GESTURING)))
		{
			// Enemy gestured: return gesture or taunt depending on saber and saber level
			if (NPCS.NPC->s.weapon == WP_SABER)
			{
				switch (NPCS.NPC->client->ps.fd.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
				case SS_MEDIUM:
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER (2026-10-14)
					NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_DUAL:
					WP_ActivateSaber(NPCS.NPC);
					NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_STAFF:
					WP_ActivateSaber(NPCS.NPC);
					NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				default:
					break;
				}

				NPC_HandleSpeechDebounceAndIncrement(NPCS.NPC);
			}
			else
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				NPC_HandleSpeechDebounceAndIncrement(NPCS.NPC);
			}
		}
	}

	// =====================
	// Dynamic Cinematic/Raven Switching
	// =====================
	if (!NPCS.NPC || !NPCS.NPC->client)
	{
		return;
	}

	// Conditions that *allow* cinematic mode
	qboolean cinematicAllowed = qfalse;

	if (g_npcspskill.integer >= 1)
	{
		// 1. Low health increases chance of cinematic mode
		if (NPCS.NPC->health < (NPCS.NPC->client->pers.maxHealth * 0.35f))
		{
			if (!Q_irand(0, 2)) // ~33% chance
			{
				cinematicAllowed = qtrue;
			}
		}

		// 2. Low blockpoints increases chance of cinematic mode
		if (NPCS.NPC->client->ps.fd.blockPoints < 30)
		{
			if (!Q_irand(0, 1)) // ~50% chance
			{
				cinematicAllowed = qtrue;
			}
		}

		// =====================
		// Cinematic Mode
		// =====================
		if (cinematicAllowed && JediShouldAttack(NPCS.NPC) && TIMER_Done(NPCS.NPC, "stabDownGo")) // not while going for a ground stab
		{
			JediHandleSpacing(NPCS.NPC);
			JediHandleCounterattacks(NPCS.NPC);

			saberCombo_t combo = JediChooseCombo(NPCS.NPC);

			if (combo.valid)
			{
				JediExecuteCombo(NPCS.NPC, &combo);

				// IMPORTANT:
			// Do NOT return here.
			// We want Raven movement/pathing to continue.
			}
		}
	}

	// =====================
	// Otherwise: Raven fallback logic continues below
	// =====================

	// 2026-11-10 (DH): the cinematic spacing above runs after Jedi_TimersApply, so hold at saber reach again here
	Jedi_HoldAtSaberReach();

	// If NAV is not moving us but ucmds are, set movement speed manually
	if (VectorCompare(NPCS.NPC->client->ps.moveDir, vec3_origin) &&
		(NPCS.ucmd.forwardmove || NPCS.ucmd.rightmove))
	{
		if (NPCS.ucmd.buttons & BUTTON_WALKING)
		{
			NPCS.NPC->client->ps.speed = NPCS.NPCInfo->stats.walkSpeed;
		}
		else
		{
			NPCS.NPC->client->ps.speed = NPCS.NPCInfo->stats.runSpeed;
		}
	}

	if (PM_SaberInStart(curmove) || PM_SaberInTransition(curmove))
	{
		NPCS.ucmd.buttons |= BUTTON_ATTACK;
	}
}

//added all SP code used for the Rosh boss fight
qboolean Rosh_BeingHealed(const gentity_t* self)
{
	if (self
		&& self->NPC
		&& self->client
		&& self->NPC->aiFlags & NPCAI_ROSH
		&& self->flags & FL_UNDYING
		&& (self->health == 1 //need healing
			|| self->client->ps.powerups[PW_INVINCIBLE] > level.time)) //being healed
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean Rosh_TwinPresent(void)
{
	const gentity_t* foundTwin = G_Find(NULL, FOFS(NPC_type), "DKothos");
	if (!foundTwin
		|| foundTwin->health < 0)
	{
		foundTwin = G_Find(NULL, FOFS(NPC_type), "VKothos");
	}
	if (!foundTwin
		|| foundTwin->health < 0)
	{
		//oh well, both twins are dead...
		return qfalse;
	}
	return qtrue;
}

static qboolean Rosh_TwinNearBy(const gentity_t* self)
{
	const gentity_t* foundTwin = G_Find(NULL, FOFS(NPC_type), "DKothos");
	if (!foundTwin
		|| foundTwin->health < 0)
	{
		foundTwin = G_Find(NULL, FOFS(NPC_type), "VKothos");
	}
	if (!foundTwin
		|| foundTwin->health < 0)
	{
		//oh well, both twins are dead...
		return qfalse;
	}
	if (self->client
		&& foundTwin->client)
	{
		if (Distance(self->r.currentOrigin, foundTwin->r.currentOrigin) <= 512.0f
			&& G_ClearLineOfSight(self->client->renderInfo.eyePoint, foundTwin->client->renderInfo.eyePoint,
				foundTwin->s.number, MASK_OPAQUE))
		{
			//make them look charge me for a bit while I do this
			TIMER_Set(self, "chargeMeUp", Q_irand(2000, 4000));
			return qtrue;
		}
	}
	return qfalse;
}

// SP plays force/kothos_recharge.efx on the model (DH 2026-11-03, NPC parity batch E)
static void Kothos_RechargeEffect(gentity_t* ent)
{
	vec3_t up = { 0, 0, 1 };
	G_PlayEffectID(G_EffectIndex("force/kothos_recharge.efx"), ent->r.currentOrigin, up);
}

qboolean Kothos_HealRosh(void)
{
	//this NPC attempts to heal the heal target (the rosh boss normally).
	if (NPCS.NPC->client
		&& NPCS.NPC->client->leader
		&& NPCS.NPC->client->leader->client)
	{
		if (DistanceSquared(NPCS.NPC->client->leader->r.currentOrigin, NPCS.NPC->r.currentOrigin) <= 256 * 256
			&& G_ClearLineOfSight(NPCS.NPC->client->leader->client->renderInfo.eyePoint,
				NPCS.NPC->client->renderInfo.eyePoint, NPCS.NPC->s.number, MASK_OPAQUE))
		{
			NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_FORCE_2HANDEDLIGHTNING_HOLD,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPCS.NPC->client->ps.torsoTimer = 1000;

			if (NPCS.NPC->ghoul2)
			{
				mdxaBone_t boltMatrix = { 0 };
				vec3_t fxOrg = { 0 }, fx_dir = { 0 }, angles = { 0 };

				VectorSet(angles, 0, NPCS.NPC->r.currentAngles[YAW], 0);

				trap->G2API_GetBoltMatrix(NPCS.NPC->ghoul2, 0,
					Q_irand(0, 1) ? NPCS.NPC->client->renderInfo.handLBolt : NPCS.NPC->client->renderInfo.handRBolt, // (SP)
					&boltMatrix, angles, NPCS.NPC->r.currentOrigin, level.time,
					NULL, NPCS.NPC->modelScale);
				BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, fxOrg);
				VectorSubtract(NPCS.NPC->client->leader->r.currentOrigin, fxOrg, fx_dir);
				VectorNormalize(fx_dir);
				G_PlayEffect(G_EffectIndex("force/kothos_beam.efx"), fxOrg, fx_dir);
			}

			NPCS.NPC->client->leader->health += Q_irand(1 + g_npcspskill.integer * 2, 4 + g_npcspskill.integer * 3);
			//from 1-5 to 4-10
			if (NPCS.NPC->client->leader->client)
			{
				if (NPCS.NPC->client->leader->client->ps.legsAnim == BOTH_FORCEHEAL_START
					&& NPCS.NPC->client->leader->health >= NPCS.NPC->client->leader->client->pers.maxHealth)
				{
					//let him get up now
					NPC_SetAnim(NPCS.NPC->client->leader, SETANIM_BOTH, BOTH_FORCEHEAL_STOP,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					NPCS.NPC->client->leader->flags &= ~FL_GODMODE;
					Kothos_RechargeEffect(NPCS.NPC->client->leader); // (SP: FIXME: temp effect)
					NPCS.NPC->client->leader->client->ps.powerups[PW_INVINCIBLE] = level.time + NPCS.NPC->client->leader
						->client->ps.torsoTimer;
					NPCS.NPC->client->leader->NPC->ignorePain = qfalse;
					NPCS.NPC->client->leader->health = NPCS.NPC->client->leader->client->pers.maxHealth;
				}
				else
				{
					Kothos_RechargeEffect(NPCS.NPC->client->leader); // (SP)
					NPCS.NPC->client->leader->client->ps.powerups[PW_INVINCIBLE] = level.time + 500;
				}
			}
			//decrement
			NPCS.NPC->count--;
			if (!NPCS.NPC->count)
			{
				TIMER_Set(NPCS.NPC, "healRoshDebounce", Q_irand(5000, 10000));
				NPCS.NPC->count = 100;
			}
			//now protect me, too
			if (g_npcspskill.integer)
			{
				//not on easy
				Kothos_RechargeEffect(NPCS.NPC); // (SP; MP gave Rosh god mode here and never took it away)
				NPCS.NPC->client->ps.powerups[PW_INVINCIBLE] = level.time + 500;
			}
			return qtrue;
		}
	}
	return qfalse;
}

void Kothos_PowerRosh(void)
{
	if (NPCS.NPC->client
		&& NPCS.NPC->client->leader)
	{
		if (Distance(NPCS.NPC->client->leader->r.currentOrigin, NPCS.NPC->r.currentOrigin) <= 512.0f
			&& G_ClearLineOfSight(NPCS.NPC->client->leader->client->renderInfo.eyePoint,
				NPCS.NPC->client->renderInfo.eyePoint, NPCS.NPC->s.number, MASK_OPAQUE))
		{
			NPC_FaceEntity(NPCS.NPC->client->leader, qtrue);
			NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, BOTH_FORCELIGHTNING_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPCS.NPC->client->ps.torsoTimer = 500;
			G_PlayBoltedEffect(G_EffectIndex("force/kothos_beam.efx"), NPCS.NPC, "*l_hand"); // (SP)
			if (NPCS.NPC->client->leader->client)
			{
				//hmm, give him some force?
				NPCS.NPC->client->leader->client->ps.fd.forcePower++;
			}
		}
	}
}

static qboolean Kothos_Retreat(void)
{
	// SP: back away from the enemy (steering, NPC_steer.c)
	STEER_Activate(NPCS.NPC);
	STEER_Evade(NPCS.NPC, NPCS.NPC->enemy);
	STEER_AvoidCollisions(NPCS.NPC, NPCS.NPC->client->leader);
	STEER_DeActivate(NPCS.NPC, &NPCS.ucmd);
	if (NPCS.NPCInfo->aiFlags & NPCAI_BLOCKED)
	{
		if (level.time - NPCS.NPCInfo->blockedDebounceTime > 1000)
		{
			return qfalse;
		}
	}
	return qtrue;
}

static float Twins_DangerDist(void)
{
	switch (g_npcspskill.integer)
	{
	case 0:
		return TWINS_DANGER_DIST_EASY;
	case 1:
		return TWINS_DANGER_DIST_MEDIUM;
	case 2:
	default:
		return TWINS_DANGER_DIST_HARD;
	}
}

static qboolean Jedi_InSpecialMove(void)
{
	if (NPCS.NPC->client->ps.torsoAnim == BOTH_KYLE_PA_1
		|| NPCS.NPC->client->ps.torsoAnim == BOTH_KYLE_PA_2
		|| NPCS.NPC->client->ps.torsoAnim == BOTH_KYLE_PA_3
		|| NPCS.NPC->client->ps.torsoAnim == BOTH_PLAYER_PA_1
		|| NPCS.NPC->client->ps.torsoAnim == BOTH_PLAYER_PA_2
		|| NPCS.NPC->client->ps.torsoAnim == BOTH_PLAYER_PA_3
		|| NPCS.NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_END
		|| NPCS.NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRABBED)
	{
		NPC_UpdateAngles(qtrue, qtrue);
		return qtrue;
	}

	if (Jedi_InNoAIAnim(NPCS.NPC))
	{
		//in special anims, don't do force powers or attacks, just face the enemy
		if (NPCS.NPC->enemy)
		{
			NPC_FaceEnemy(qtrue);
		}
		else
		{
			NPC_UpdateAngles(qtrue, qtrue);
		}
		return qtrue;
	}

	if (NPCS.NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_START
		|| NPCS.NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_HOLD)
	{
		if (!TIMER_Done(NPCS.NPC, "draining"))
		{
			//FIXME: what do we do if we ran out of power?  NPC's can't?
			//FIXME: don't keep turning to face enemy or we'll end up spinning around
			NPCS.ucmd.buttons |= BUTTON_FORCE_DRAIN;
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return qtrue;
	}

	if (NPCS.NPC->client->ps.torsoAnim == BOTH_TAVION_SWORDPOWER)
	{
		NPCS.NPC->health += Q_irand(1, 2);
		if (NPCS.NPC->health > NPCS.NPC->client->ps.stats[STAT_MAX_HEALTH])
		{
			NPCS.NPC->health = NPCS.NPC->client->ps.stats[STAT_MAX_HEALTH];
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return qtrue;
	}

	if (NPCS.NPC->client->ps.torsoAnim == BOTH_SCEPTER_START)
	{
		//going into the scepter laser attack
		if (NPCS.NPC->client->ps.torsoTimer <= 100)
		{
			//go into the hold
			NPCS.NPC->s.loopSound = G_SoundIndex("sound/weapons/scepter/loop.wav");
			//G_StopEffect(G_EffectIndex("scepter/beam.efx"), NPCS.NPC->weaponModel[1], NPCS.NPC->genericBolt1, NPCS.NPC->s.number);
			NPCS.NPC->client->ps.legsTimer = NPCS.NPC->client->ps.torsoTimer = 0;
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_SCEPTER_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPCS.NPC->client->ps.torsoTimer += 200;
			NPCS.NPC->painDebounceTime = level.time + NPCS.NPC->client->ps.torsoTimer;
			NPCS.NPC->client->ps.pm_time = NPCS.NPC->client->ps.torsoTimer;
			NPCS.NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
			VectorClear(NPCS.NPC->client->ps.velocity);
			VectorClear(NPCS.NPC->client->ps.moveDir);
		}
		if (NPCS.NPC->enemy)
		{
			NPC_FaceEnemy(qtrue);
		}
		else
		{
			NPC_UpdateAngles(qtrue, qtrue);
		}
		return qtrue;
	}
	if (NPCS.NPC->client->ps.torsoAnim == BOTH_SCEPTER_HOLD)
	{
		//in the scepter laser attack
		if (NPCS.NPC->client->ps.torsoTimer <= 100)
		{
			NPCS.NPC->s.loopSound = 0;
			//G_StopEffect(G_EffectIndex("scepter/beam.efx"), NPCS.NPC->weaponModel[1], NPCS.NPC->genericBolt1, NPC->s.number);
			NPCS.NPC->client->ps.legsTimer = NPCS.NPC->client->ps.torsoTimer = 0;
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_SCEPTER_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPCS.NPC->painDebounceTime = level.time + NPCS.NPC->client->ps.torsoTimer;
			NPCS.NPC->client->ps.pm_time = NPCS.NPC->client->ps.torsoTimer;
			NPCS.NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
			VectorClear(NPCS.NPC->client->ps.velocity);
			VectorClear(NPCS.NPC->client->ps.moveDir);
		}
		else
		{
			Tavion_ScepterDamage();
		}
		if (NPCS.NPC->enemy)
		{
			NPC_FaceEnemy(qtrue);
		}
		else
		{
			NPC_UpdateAngles(qtrue, qtrue);
		}
		return qtrue;
	}
	if (NPCS.NPC->client->ps.torsoAnim == BOTH_SCEPTER_STOP)
	{
		//coming out of the scepter laser attack
		if (NPCS.NPC->enemy)
		{
			NPC_FaceEnemy(qtrue);
		}
		else
		{
			NPC_UpdateAngles(qtrue, qtrue);
		}
		return qtrue;
	}
	if (NPCS.NPC->client->ps.torsoAnim == BOTH_TAVION_SCEPTERGROUND)
	{
		//specter slamming
		if (NPCS.NPC->client->ps.torsoTimer <= 1200
			&& !NPCS.NPC->count)
		{
			Tavion_ScepterSlam();
			NPCS.NPC->count = 1;
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return qtrue;
	}

	if (Jedi_CultistDestroyer(NPCS.NPC))
	{
		if (!NPCS.NPC->takedamage)
		{
			//ready to explode
			if (NPCS.NPC->useDebounceTime <= level.time)
			{
				//this should damage everyone - FIXME: except other destroyers?
				NPCS.NPC->client->playerTeam = NPCTEAM_FREE; //FIXME: will this destroy wampas, tusken & rancors?
				NPCS.NPC->splashDamage = 200; // rough match to SP
				NPCS.NPC->splashRadius = 512; // see above
				WP_Explode(NPCS.NPC);
				return qtrue;
			}
			if (NPCS.NPC->enemy)
			{
				NPC_FaceEnemy(qfalse);
			}
			return qtrue;
		}
	}

	if (NPCS.NPC->client->NPC_class == CLASS_REBORN)
	{
		//reborn!
		if (NPCS.NPCInfo->aiFlags & NPCAI_HEAL_ROSH)
		{
			//NPC heals Rosh
			if (!NPCS.NPC->client->leader)
			{
				//find Rosh
				NPCS.NPC->client->leader = G_Find(NULL, FOFS(NPC_type), "rosh_dark");
			}
			if (NPCS.NPC->client->leader)
			{
				//have our heal target
				qboolean helpingRosh = qfalse;
				NPCS.NPC->flags |= FL_LOCK_PLAYER_WEAPONS;
				NPCS.NPC->client->leader->flags |= FL_UNDYING;

				if (NPCS.NPC->client->leader->client)
				{
					NPCS.NPC->client->leader->client->ps.fd.forcePowersKnown |= FORCE_POWERS_ROSH_FROM_TWINS;
				}
				if (NPCS.NPC->client->leader->client
					&& NPCS.NPC->client->leader->client->ps.legsAnim == BOTH_FORCEHEAL_START
					&& TIMER_Done(NPCS.NPC, "healRoshDebounce"))
				{
					//our heal target is needing a heal
					if (Kothos_HealRosh())
					{
						helpingRosh = qtrue;
					}
					else
					{
						//not able to heal, probably not close enough, try to follow him to
						//get closer
						NPC_BSJedi_FollowLeader();
						NPC_UpdateAngles(qtrue, qtrue);
						return qtrue;
					}
				}

				if (helpingRosh)
				{
					//if we're healing Rosh, quit using force powers and face him.
					WP_ForcePowerStop(NPCS.NPC, FP_LIGHTNING);
					WP_ForcePowerStop(NPCS.NPC, FP_DRAIN);
					WP_ForcePowerStop(NPCS.NPC, FP_GRIP);
					NPC_FaceEntity(NPCS.NPC->client->leader, qtrue);
					return qtrue;
				}
				if (NPCS.NPC->enemy && DistanceSquared(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) <
					Twins_DangerDist())
				{
					//enemies to attack and close enough to our heal target.
					if (NPCS.NPC->enemy && Kothos_Retreat())
					{
						//not blocked in movement
						NPC_FaceEnemy(qtrue);
						if (TIMER_Done(NPCS.NPC, "attackDelay"))
						{
							//attack!
							if (NPCS.NPC->painDebounceTime > level.time //just get hurt
								|| NPCS.NPC->health < 100 && Q_irand(-20, (g_npcspskill.integer + 1) * 10) > 0
								//injured
								|| !Q_irand(0, 80 - g_npcspskill.integer * 20)) //just randomly
							{
								switch (Q_irand(0, 7 + g_npcspskill.integer)) //on easy: no lightning
								{
								case 0:
								case 1:
								case 2:
								case 3:
									//Push the bastard.
									ForceThrow(NPCS.NPC, qfalse);
									NPCS.NPC->client->ps.weaponTime = Q_irand(1000, 3000) + (2 - g_npcspskill.integer) *
										1000;
									if (NPCS.NPC->painDebounceTime <= level.time
										&& NPCS.NPC->health >= 100)
									{
										//have an attack delay if this attack isn't the result
										//of injury
										TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
									}
									break;
								case 4:
								case 5:
									NPCS.NPC->client->ps.weaponTime = Q_irand(3000, 6000) + (2 - g_npcspskill.integer) *
										2000;
									TIMER_Set(NPCS.NPC, "draining", NPCS.NPC->client->ps.weaponTime);
									if (NPCS.NPC->painDebounceTime <= level.time
										&& NPCS.NPC->health >= 100)
									{
										//have an attack delay if this attack isn't the result
										//of injury
										TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
									}
									break;
								case 6:
								case 7:
									//try to grip them
									if (NPCS.NPC->enemy && InFOV3(NPCS.NPC->enemy->r.currentOrigin,
										NPCS.NPC->r.currentOrigin,
										NPCS.NPC->client->ps.viewangles, 20, 30))
									{
										NPCS.NPC->client->ps.weaponTime = Q_irand(3000, 6000) + (2 - g_npcspskill.
											integer) * 2000;
										TIMER_Set(NPCS.NPC, "gripping", 3000);
										if (NPCS.NPC->painDebounceTime <= level.time
											&& NPCS.NPC->health >= 100)
										{
											//have an attack delay if this attack isn't the result
											//of injury
											TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
										}
									}
									break;
								case 8:
								case 9:
								default:
									//fly their ass.
									ForceLightning(NPCS.NPC);
									if (NPCS.NPC->client->ps.fd.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
									{
										NPCS.NPC->client->ps.weaponTime = Q_irand(3000, 6000) + (2 - g_npcspskill.
											integer) * 2000;
										TIMER_Set(NPCS.NPC, "holdLightning", NPCS.NPC->client->ps.weaponTime);
									}
									if (NPCS.NPC->painDebounceTime <= level.time
										&& NPCS.NPC->health >= 100)
									{
										TIMER_Set(NPCS.NPC, "attackDelay", NPCS.NPC->client->ps.weaponTime);
									}
									break;
								}
							}
						}
						else
						{
							NPCS.NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
						}
						Jedi_TimersApply();
						return qtrue;
					}
					NPCS.NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
				}
				else if (!G_ClearLOS4(NPCS.NPC, NPCS.NPC->client->leader)
					|| DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->client->leader->r.currentOrigin) > 512 *
					512)
				{
					//can't see Rosh or too far away, catch up with him
					if (!TIMER_Done(NPCS.NPC, "attackDelay"))
					{
						NPCS.NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
					}
					NPC_BSJedi_FollowLeader();
					NPC_UpdateAngles(qtrue, qtrue);
					return qtrue;
				}
				else
				{
					//no enemies and close to our heal target
					if (!TIMER_Done(NPCS.NPC, "attackDelay"))
					{
						NPCS.NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
					}

					NPC_FaceEnemy(qtrue);
					return qtrue;
				}
			}
			NPC_UpdateAngles(qtrue, qtrue);
		}
		else if (NPCS.NPCInfo->aiFlags & NPCAI_ROSH)
		{
			//I'm rosh!
			if (NPCS.NPC->flags & FL_UNDYING)
			{
				//Vil and/or Dasariah still around to heal me
				if (NPCS.NPC->health == 1 //need healing
					|| NPCS.NPC->flags & FL_GODMODE
					|| NPCS.NPC->client->ps.powerups[PW_INVINCIBLE] > level.time) //being healed
				{
					//FIXME: custom anims
					if (Rosh_TwinPresent())
					{
						//twins are still alive
						if (!NPCS.NPC->client->ps.weaponTime)
						{
							//not attacking
							if (NPCS.NPC->client->ps.legsAnim != BOTH_FORCEHEAL_START
								&& NPCS.NPC->client->ps.legsAnim != BOTH_FORCEHEAL_STOP)
							{
								//get down and wait for Vil or Dasariah to help us
								NPCS.NPC->client->ps.legsTimer = NPCS.NPC->client->ps.torsoTimer = 0;
								NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_FORCEHEAL_START,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								NPCS.NPC->client->ps.torsoTimer = NPCS.NPC->client->ps.legsTimer = -1;
								//hold the animation
								NPCS.NPC->client->ps.saberHolstered = 2; //turn saber off.
								NPCS.NPCInfo->ignorePain = qtrue;
							}
						}
						NPCS.NPC->client->ps.saberBlocked = BLOCKED_NONE;
						NPCS.NPC->client->ps.saberMove /* not sure what this is = NPC->client->ps.saberMoveNext*/ =
							LS_NONE;
						NPCS.NPC->painDebounceTime = level.time + 500;
						NPCS.NPC->client->ps.pm_time = 500;
						NPCS.NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
						VectorClear(NPCS.NPC->client->ps.velocity);
						VectorClear(NPCS.NPC->client->ps.moveDir);
						return qtrue;
					}
				}
			}
		}
	}

	if (PM_SuperBreakWinAnim(NPCS.NPC->client->ps.torsoAnim))
	{
		//striking down our saberlock victim.
		NPC_FaceEnemy(qtrue);
		if (NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//on the ground, don't move
			VectorClear(NPCS.NPC->client->ps.velocity);
		}
		VectorClear(NPCS.NPC->client->ps.moveDir);
		NPCS.ucmd.rightmove = NPCS.ucmd.forwardmove = NPCS.ucmd.upmove = 0;
		return qtrue;
	}
	return qfalse;
}

// ============================================================================
// NPC_CheckEvasion
//
// Evaluates whether the NPC should evade based on enemy weapon, direction,
// missile threats, and animation state. Modernized to eliminate large stack
// allocations (fixing MSVC C6262), add safety checks, explicit qboolean usage,
// and debug prints instead of asserts.
// ============================================================================
// g_npcEvasionFix (2026-11-22, AI audit item 3): the non-saber branch of NPC_CheckEvasion below made gunners flee
// (NPC_StartFlee: up to 4 combat point searches, a "take cover" shout and a new 0.5-2.5 s attackDelay) on EVERY frame the
// enemy looked their way, fired roughly their way, or any missile was within 256 units (their own bolts too). So a
// trooper you aimed at hardly ever fired back, and the searches cost CPU. With the fix: being looked at is no reason to
// run; a shot aimed at them (30 degrees, 1 in 4) or an incoming missile (not their own or a teammate's, flying towards
// them) gives a short dodge to cover, at most once every 2-4 s; checks run 4 times a second. 0 = the old behaviour.
static void NPC_GunnerEvasion(void)
{
	qboolean threat = qfalse;
	vec3_t shot_dir = { 0 }, ang = { 0 };

	if (!TIMER_Done(NPCS.NPC, "evadeCheck") || !TIMER_Done(NPCS.NPC, "flee"))
	{
		return;
	}
	TIMER_Set(NPCS.NPC, "evadeCheck", 250);

	VectorSubtract(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin, shot_dir);
	vectoangles(shot_dir, ang);

	if (NPCS.NPC->enemy->client->ps.weaponstate == WEAPON_FIRING
		&& in_field_of_vision(NPCS.NPC->enemy->client->ps.viewangles, 30, ang) == qtrue
		&& !Q_irand(0, 3))
	{
		threat = qtrue;
	}

	if (!threat)
	{
		static int entity_list[MAX_GENTITIES];
		vec3_t mins = { 0 }, maxs = { 0 };

		for (int e = 0; e < 3; e++)
		{
			mins[e] = NPCS.NPC->r.currentOrigin[e] - 256.0f;
			maxs[e] = NPCS.NPC->r.currentOrigin[e] + 256.0f;
		}
		const int num_ents = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

		for (int i = 0; i < num_ents && !threat; i++)
		{
			const gentity_t* missile = &g_entities[entity_list[i]];
			const gentity_t* owner = NULL;
			vec3_t to_me = { 0 };

			if (!missile->inuse || missile->s.eType != ET_MISSILE || missile->s.pos.trType == TR_STATIONARY)
			{
				continue;
			}
			owner = missile->r.ownerNum >= 0 && missile->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[missile->r.ownerNum] : NULL;
			if (owner == NPCS.NPC
				|| owner && owner->client && owner->client->playerTeam == NPCS.NPC->client->playerTeam)
			{
				continue; // our own or a teammate's shot (MP missiles use r.ownerNum, not owner)
			}
			VectorSubtract(NPCS.NPC->r.currentOrigin, missile->r.currentOrigin, to_me);
			if (DotProduct(missile->s.pos.trDelta, to_me) <= 0.0f)
			{
				continue; // flying away from us
			}
			threat = qtrue;
		}
	}

	if (threat)
	{
		NPC_StartFlee(NPCS.NPC->enemy, NPCS.NPC->enemy->r.currentOrigin, AEL_DANGER, 500, 1000);
		TIMER_Set(NPCS.NPC, "evadeCheck", Q_irand(2000, 4000));
	}
}

void NPC_CheckEvasion(void)
{
	vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
	float enemy_dist = 0.0f;
	float enemy_movespeed = 0.0f;

	// Camera mode disables AI evasion
	if (jedi_in_camera == qtrue)
	{
		return;
	}

	// Validate enemy pointer
	if (NPCS.NPC->enemy == NULL ||
		NPCS.NPC->enemy->inuse == qfalse ||
		(NPCS.NPC->enemy->NPC != NULL && NPCS.NPC->enemy->health <= 0))
	{
		return;
	}

	// Only certain classes are allowed to evade
	switch (NPCS.NPC->client->NPC_class)
	{
	case CLASS_BARTENDER:
	case CLASS_BESPIN_COP:
	case CLASS_CLAW:
	case CLASS_COMMANDO:
	case CLASS_GALAK:
	case CLASS_GRAN:
	case CLASS_IMPERIAL:
	case CLASS_IMPWORKER:
	case CLASS_JAN:
	case CLASS_LANDO:
	case CLASS_MONMOTHA:
	case CLASS_PRISONER:
	case CLASS_PROTOCOL:
	case CLASS_REBEL:
	case CLASS_REELO:
	case CLASS_RODIAN:
	case CLASS_TRANDOSHAN:
	case CLASS_WEEQUAY:
	case CLASS_BOBAFETT:
	case CLASS_MANDO:
	case CLASS_SABOTEUR:
	case CLASS_STORMTROOPER:
	case CLASS_CLONETROOPER:
	case CLASS_STORMCOMMANDO:
	case CLASS_SWAMPTROOPER:
	case CLASS_NOGHRI:
	case CLASS_UGNAUGHT:
	case CLASS_WOOKIE:
		break;

	default:
		return;
	}

	// Predict enemy position 300ms ahead
	jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);

	// Saber enemy ? use saber evasion
	if (NPCS.NPC->enemy->s.weapon == WP_SABER)
	{
		Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
		return;
	}

	// Non-saber enemy
	if (NPCS.NPC->enemy->client != NULL && g_npcEvasionFix.integer)
	{
		NPC_GunnerEvasion();
		return;
	}
	if (NPCS.NPC->enemy->client != NULL)
	{
		vec3_t shot_dir = { 0 };
		vec3_t ang = { 0 };

		VectorSubtract(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin, shot_dir);
		vectoangles(shot_dir, ang);

		// Enemy firing directly at us
		if (NPCS.NPC->enemy->client->ps.weaponstate == WEAPON_FIRING &&
			in_field_of_vision(NPCS.NPC->enemy->client->ps.viewangles, 90, ang) == qtrue)
		{
			if (NPCS.NPC->enemy->s.weapon == WP_SABER)
			{
				Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
			}
			else
			{
				NPC_StartFlee(NPCS.NPC->enemy, NPCS.NPC->enemy->r.currentOrigin, AEL_DANGER, 1000, 3000);
			}
			return;
		}

		// Enemy looking toward us
		if (in_field_of_vision(NPCS.NPC->enemy->client->ps.viewangles, 60, ang) == qtrue)
		{
			if (NPCS.NPC->enemy->s.weapon == WP_SABER)
			{
				Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
			}
			else
			{
				NPC_StartFlee(NPCS.NPC->enemy, NPCS.NPC->enemy->r.currentOrigin, AEL_DANGER, 1000, 3000);
			}
			return;
		}

		// --- Missile scan ---
		static int entity_list[MAX_GENTITIES];
		vec3_t mins = { 0 };
		vec3_t maxs = { 0 };

		for (int e = 0; e < 3; e++)
		{
			mins[e] = NPCS.NPC->r.currentOrigin[e] - 256.0f;
			maxs[e] = NPCS.NPC->r.currentOrigin[e] + 256.0f;
		}

		const int num_ents = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

		for (int i = 0; i < num_ents; i++)
		{
			const gentity_t* missile = &g_entities[entity_list[i]];

			if (missile == NULL)
			{
				continue;
			}
			if (missile->inuse == qfalse)
			{
				continue;
			}

			if (missile->s.eType == ET_MISSILE)
			{
				// Missile incoming ? evade
				if (NPCS.NPC->enemy->s.weapon == WP_SABER)
				{
					Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
				}
				else
				{
					NPC_StartFlee(NPCS.NPC->enemy, NPCS.NPC->enemy->r.currentOrigin, AEL_DANGER, 1000, 3000);
				}
				return;
			}
		}
	}
}

// Warzone port (2026-11-02), Jedi fall save (UQ1's idea, own code): a Jedi NPC that walks or leaps off
// a ledge with no floor below uses the force to leap back to the last ground it stood on, or onto its
// enemy. Only NPCs whose NPC file gives them force jump; jetpack classes keep their own method.
// g_jediFallSave: 0 = off, 1 = not while pushed / thrown / knocked down (pit kills stay), 2 = always.
// One save per Jedi every 10 s.
static vec3_t s_jediLastGround[MAX_GENTITIES];
static int s_jediLastGroundTime[MAX_GENTITIES];

static int Jedi_FallSaveMode(void)
{
	static vmCvar_t g_jediFallSave;
	static qboolean registered = qfalse;
	if (!registered)
	{
		trap->Cvar_Register(&g_jediFallSave, "g_jediFallSave", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	else
	{
		trap->Cvar_Update(&g_jediFallSave);
	}
	return g_jediFallSave.integer;
}

static void Jedi_FallSaveTrackGround(void)
{
	const int n = NPCS.NPC->s.number;
	const int groundNum = NPCS.NPC->client->ps.groundEntityNum;
	if (groundNum == ENTITYNUM_NONE || NPCS.NPC->waterlevel >= 2 || (NPCS.NPC->client->ps.pm_flags & PMF_TIME_KNOCKBACK))
	{
		return;
	}
	const gentity_t* ground = &g_entities[groundNum];
	if (groundNum != ENTITYNUM_WORLD && (ground->client || ground->s.eType == ET_MOVER))
	{
		//not on another character or a lift: that ground moves away
		return;
	}
	VectorCopy(NPCS.NPC->r.currentOrigin, s_jediLastGround[n]);
	s_jediLastGroundTime[n] = level.time;
}

static qboolean Jedi_FallSaveDeadlyFall(void)
{
	//no floor within 512 below, or the floor is lava / slime / sky / a trigger_hurt
	trace_t trace = { 0 };
	vec3_t down = { 0 };
	VectorCopy(NPCS.NPC->r.currentOrigin, down);
	down[2] -= 512.0f;
	trap->Trace(&trace, NPCS.NPC->r.currentOrigin, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, down, NPCS.NPC->s.number,
		NPCS.NPC->clipmask | CONTENTS_LAVA | CONTENTS_SLIME, qfalse, 0, 0);
	if (trace.startsolid || trace.allsolid)
	{
		return qfalse;
	}
	if (trace.fraction >= 1.0f || (trace.contents & (CONTENTS_LAVA | CONTENTS_SLIME)) || (trace.surfaceFlags & SURF_SKY))
	{
		return qtrue;
	}
	vec3_t floor = { 0 };
	VectorCopy(trace.endpos, floor);
	trap->Trace(&trace, NPCS.NPC->r.currentOrigin, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, floor, NPCS.NPC->s.number, CONTENTS_TRIGGER, qfalse, 0, 0);
	if (trace.fraction < 1.0f && trace.entityNum >= 0 && trace.entityNum < ENTITYNUM_WORLD
		&& g_entities[trace.entityNum].classname && !Q_stricmp(g_entities[trace.entityNum].classname, "trigger_hurt"))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean Jedi_CheckFallSave(void)
{
	gclient_t* client = NPCS.NPC->client;
	Jedi_FallSaveTrackGround();

	if (client->ps.groundEntityNum != ENTITYNUM_NONE || client->ps.velocity[2] > -200.0f || NPCS.NPC->health <= 0)
	{
		//only while really falling
		return qfalse;
	}
	const int mode = Jedi_FallSaveMode();
	if (mode <= 0
		|| !(client->ps.fd.forcePowersKnown & (1 << FP_LEVITATION))
		|| client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1
		|| client->NPC_class == CLASS_BOBAFETT || client->NPC_class == CLASS_MANDO || client->NPC_class == CLASS_ROCKETTROOPER
		|| jedi_in_camera || NPCS.NPCInfo->behaviorState == BS_CINEMATIC || (NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
		|| NPCS.NPC->waterlevel >= 2 || client->ps.fd.forceGripBeingGripped > level.time
		|| !TIMER_Done(NPCS.NPC, "jediFallSave") || !TIMER_Done(NPCS.NPC, "forceJumpChasing"))
	{
		return qfalse;
	}
	if (mode == 1 && (PM_InKnockDown(&client->ps) || (client->ps.pm_flags & PMF_TIME_KNOCKBACK)))
	{
		//pushed or thrown off: no save, pit kills stay
		return qfalse;
	}
	if (!Jedi_FallSaveDeadlyFall())
	{
		return qfalse;
	}

	vec3_t dest = { 0 };
	int goal = ENTITYNUM_NONE;
	const int n = NPCS.NPC->s.number;
	const gentity_t* enemy = NPCS.NPC->enemy;
	if (enemy && enemy->client && enemy->health > 0 && enemy->client->ps.groundEntityNum != ENTITYNUM_NONE
		&& enemy->r.currentOrigin[2] > NPCS.NPC->r.currentOrigin[2] - 64.0f
		&& DistanceSquared(enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) < 1024.0f * 1024.0f)
	{
		//leap at the enemy
		VectorCopy(enemy->r.currentOrigin, dest);
		goal = enemy->s.number;
	}
	else if (s_jediLastGroundTime[n] > 0 && s_jediLastGroundTime[n] <= level.time && level.time - s_jediLastGroundTime[n] < 5000
		&& DistanceSquared(s_jediLastGround[n], NPCS.NPC->r.currentOrigin) < 1024.0f * 1024.0f)
	{
		//back to where we stood, a little away from the edge if there is floor there
		VectorCopy(s_jediLastGround[n], dest);
		vec3_t back = { 0 };
		VectorSet(back, -client->ps.velocity[0], -client->ps.velocity[1], 0.0f);
		if (VectorNormalize(back) > 0.0f)
		{
			vec3_t inside = { 0 }, below = { 0 };
			trace_t trace = { 0 };
			VectorMA(dest, 48.0f, back, inside);
			VectorCopy(inside, below);
			below[2] -= 64.0f;
			trap->Trace(&trace, inside, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, below, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
			if (!trace.startsolid && !trace.allsolid && trace.fraction < 1.0f && trace.plane.normal[2] > 0.7f)
			{
				VectorCopy(inside, dest);
			}
		}
	}
	else
	{
		return qfalse;
	}

	Jedi_Jump(dest, goal);
	if (client->ps.pm_flags & PMF_TIME_KNOCKBACK)
	{
		client->ps.pm_flags &= ~PMF_TIME_KNOCKBACK;
		client->ps.pm_time = 0;
	}
	NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_FORCEJUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	client->ps.fd.forceJumpZStart = NPCS.NPC->r.currentOrigin[2];
	client->ps.pm_flags |= PMF_JUMPING;
	client->ps.fd.forcePowersActive |= 1 << FP_LEVITATION;
	G_SoundOnEnt(NPCS.NPC, CHAN_BODY, "sound/weapons/force/jump.mp3");
	TIMER_Set(NPCS.NPC, "jediFallSave", 10000);
	TIMER_Set(NPCS.NPC, "jumpChaseDebounce", Q_irand(2000, 3000));

	vec3_t dir = { 0 };
	VectorSubtract(dest, NPCS.NPC->r.currentOrigin, dir);
	NPCS.NPCInfo->desiredYaw = vectoyaw(dir);
	NPCS.ucmd.forwardmove = 0;
	NPCS.ucmd.rightmove = 0;
	NPCS.ucmd.upmove = 0;
	VectorClear(client->ps.moveDir);
	NPC_UpdateAngles(qtrue, qtrue);
	return qtrue;
}

void NPC_BSJedi_Default(void)
{
	if (Jedi_CheckFallSave())
	{
		//falling to our death: force leap to safety (Warzone port)
		return;
	}

	if (Jedi_InSpecialMove())
	{
		return;
	}

	Jedi_CheckCloak();

	// SP (SJE modes): saber NPCs always have at least level 3 saber defense
	if (NPCS.NPC->s.weapon == WP_SABER && NPCS.NPC->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_3)
	{
		NPCS.NPC->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = FORCE_LEVEL_3;
	}

	if (!NPCS.NPC->enemy)
	{
		//don't have an enemy, look for one
		if (!NPC_IsJedi(NPCS.NPC))
		{
			NPC_BSST_Patrol();
		}
		else
		{
			Jedi_Patrol();
		}
	}
	else //if ( NPC->enemy )
	{
		//have an enemy
		if (Jedi_WaitingAmbush(NPCS.NPC))
		{
			//we were still waiting to drop down - must have had enemy set on me outside my AI
			Jedi_Ambush(NPCS.NPC);
		}

		if (Jedi_CultistDestroyer(NPCS.NPC) && !NPCS.NPCInfo->charmedTime)
		{
			//destroyer
			//permanent effect
			NPCS.NPCInfo->charmedTime = Q3_INFINITE;
			NPCS.NPC->client->ps.fd.forcePowersActive |= 1 << FP_RAGE;
			NPCS.NPC->client->ps.fd.forcePowerDuration[FP_RAGE] = Q3_INFINITE;
			NPCS.NPC->s.loopSound = G_SoundIndex("sound/movers/objects/green_beam_lp2.wav");
		}

		if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT)
		{
			if (NPCS.NPC->enemy->enemy != NPCS.NPC && NPCS.NPC->health == NPCS.NPC->client->pers.maxHealth &&
				DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) > 800 * 800)
			{
				NPCS.NPCInfo->scriptFlags |= SCF_ALT_FIRE;
				Boba_ChangeWeapon(WP_DISRUPTOR);
				NPC_BSSniper_Default();
				return;
			}
		}

		if (NPCS.NPC->enemy->s.weapon != WP_SABER)
		{
			// Normal non-jedi enemy
			if (TIMER_Done(NPCS.NPC, "heal")
				&& !Jedi_SaberBusy(NPCS.NPC)
				&& NPCS.NPC->client->ps.fd.forcePowerLevel[FP_HEAL] > 0
				&& NPCS.NPC->health > 0
				&& NPCS.NPC->client->ps.weaponTime <= 0
				&& NPCS.NPC->client->ps.fd.forcePower >= 25
				&& NPCS.NPC->client->ps.fd.forcePowerDebounce[FP_HEAL] <= level.time
				&& WP_ForcePowerUsable(NPCS.NPC, FP_HEAL)
				&& NPCS.NPC->health <= NPCS.NPC->client->ps.stats[STAT_MAX_HEALTH] / 3
				&& Q_irand(0, 2) == 2)
			{
				// Try to heal...
				ForceHeal(NPCS.NPC);
				TIMER_Set(NPCS.NPC, "heal", Q_irand(5000, 10000));

				if (NPC_IsJedi(NPCS.NPC))
				{
					// Do deflect taunt...
					G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 5000 + Q_irand(0, 15000));
				}
			}
			else
			{
				// Check for an evasion method...
				if (!in_camera)
				{
					NPC_CheckEvasion();
				}

				if (NPC_IsJedi(NPCS.NPC))
				{
					// Do deflect taunt...
					G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 5000 + Q_irand(0, 15000));
				}
			}

			Jedi_Attack();
		}
		else
		{
			// Jedi/Sith.
			if (TIMER_Done(NPCS.NPC, "TalkTime"))
			{
				if (npc_is_dark_jedi(NPCS.NPC))
				{
					// Do taunt/anger...
					const int call_out = Q_irand(0, 3);

					switch (call_out)
					{
					case 3:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_JCHASE1, EV_JCHASE3), 5000 + Q_irand(0, 15000));
						break;
					case 2:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 5000 + Q_irand(0, 15000));
						break;
					case 1:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_ANGER1, EV_ANGER1), 5000 + Q_irand(0, 15000));
						break;
					default:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 5000 + Q_irand(0, 15000));
						break;
					}
				}
				else if (npc_is_light_jedi(NPCS.NPC))
				{
					// Do taunt...
					const int call_out = Q_irand(0, 2);

					switch (call_out)
					{
					case 2:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_JCHASE1, EV_JCHASE3), 5000 + Q_irand(0, 15000));
						break;
					case 1:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 5000 + Q_irand(0, 15000));
						break;
					default:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 5000 + Q_irand(0, 15000));
					}
				}
				else
				{
					// Do taunt/anger...
					const int call_out = Q_irand(0, 3);

					switch (call_out)
					{
					case 3:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_JCHASE1, EV_JCHASE3), 5000 + Q_irand(0, 15000));
						break;
					case 2:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 5000 + Q_irand(0, 15000));
						break;
					case 1:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_ANGER1, EV_ANGER1), 5000 + Q_irand(0, 15000));
						break;
					default:
						G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 5000 + Q_irand(0, 15000));
						break;
					}
				}
				TIMER_Set(NPCS.NPC, "TalkTime", 5000);
			}

			Jedi_Attack();
		}

		Jedi_HoldSwingForBlockCycle(); // 2026-11-10: blocked, no swing before his block has finished

		npc_check_speak(NPCS.NPC); // (SP)

		//if we have multiple-jedi combat, probably need to keep checking (at certain debounce intervals) for a better (closer, more active) enemy and switch if needbe...
		if ((!NPCS.ucmd.buttons && !NPCS.NPC->client->ps.fd.forcePowersActive || NPCS.NPC->enemy && NPCS.NPC->enemy->
			health <= 0) && NPCS.NPCInfo->enemyCheckDebounceTime < level.time)
		{
			//not doing anything (or walking toward a vanquished enemy - fixme: always taunt the player?), not using force powers and it's time to look again
			//FIXME: build a list of all local enemies (since we have to find best anyway) for other AI factors- like when to use group attacks, determine when to change tactics, when surrounded, when blocked by another in the enemy group, etc.  Should we build this group list or let the enemies maintain their own list and we just access it?
			gentity_t* sav_enemy = NPCS.NPC->enemy; //FIXME: what about NPC->lastEnemy?

			NPCS.NPC->enemy = NULL;
			gentity_t* newEnemy = NPC_CheckEnemy(NPCS.NPCInfo->confusionTime < level.time, qfalse, qfalse);
			NPCS.NPC->enemy = sav_enemy;
			if (newEnemy && newEnemy != sav_enemy)
			{
				//picked up a new enemy!
				NPCS.NPC->lastEnemy = NPCS.NPC->enemy;
				G_SetEnemy(NPCS.NPC, newEnemy);
			}
			NPCS.NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(1000, 3000);
		}
	}
	if (NPCS.NPC->client->saber[0].type == SABER_SITH_SWORD
		&& NPCS.NPC->client->weaponGhoul2[0])
	{
		//have sith sword, think about healing.
		if (NPCS.NPC->health < 100
			&& !Q_irand(0, 20))
		{
			Tavion_SithSwordRecharge();
		}
	}
}

void Boba_Precache(void)
{
	G_SoundIndex("sound/jetpack/ignite.wav");
	G_SoundIndex("sound/jetpack/idle.wav");
	G_SoundIndex("sound/jetpack/thrust.wav");
	G_SoundIndex("sound/chars/boba/bf_land.wav");
	G_SoundIndex("sound/weapons/boba/bf_flame.mp3");
	G_SoundIndex("sound/player/footsteps/boot1");
	G_SoundIndex("sound/player/footsteps/boot2");
	G_SoundIndex("sound/player/footsteps/boot3");
	G_SoundIndex("sound/player/footsteps/boot4");
	G_SoundIndex("sound/boba/jeton.wav");
	G_SoundIndex("sound/boba/jethover.wav");
	G_SoundIndex("sound/effects/combustfire.mp3");
	G_EffectIndex("boba/jet");
	G_EffectIndex("effects/flamethrower/flamethrower_mp.efx");
	G_EffectIndex("volumetric/black_smoke");
	G_EffectIndex("chunks/dustFall");
	G_EffectIndex("boba/fthrw");
	G_EffectIndex("flamethrower/flamethrower_mp");
	G_EffectIndex("flamethrower/flame_impact");
}

void Boba_ChangeWeapon(const int wp)
{
	if (NPCS.NPC->s.weapon == wp)
	{
		return;
	}
	NPC_ChangeWeapon(wp);
	G_AddEvent(NPCS.NPC, EV_GENERAL_SOUND, G_SoundIndex("sound/weapons/change.wav"));
}

qboolean Boba_StopKnockdown(gentity_t* self, const gentity_t* pusher, const vec3_t push_dir,
	const qboolean force_knockdown)
	//forceKnockdown = qfalse
{
	vec3_t pDir = { 0 }, fwd = { 0 }, right = { 0 }, ang = { 0 };

	if (self->client->NPC_class != CLASS_BOBAFETT
		|| self->client->pers.botclass != BCLASS_BOBAFETT
		|| self->client->pers.botclass != BCLASS_MANDOLORIAN1
		|| self->client->pers.botclass != BCLASS_MANDOLORIAN2)
	{
		return qfalse;
	}

	if (self->client->ps.eFlags2 & EF2_FLYING)
	{
		//can't knock me down when I'm flying
		return qtrue;
	}

	VectorSet(ang, 0, self->r.currentAngles[YAW], 0);
	const int strafeTime = Q_irand(1000, 2000);

	AngleVectors(ang, fwd, right, NULL);
	VectorNormalize2(push_dir, pDir);
	const float fDot = DotProduct(pDir, fwd);
	const float rDot = DotProduct(pDir, right);

	if (Q_irand(0, 2))
	{
		//flip or roll with it
		usercmd_t temp_Cmd = { 0 };
		if (fDot >= 0.4f)
		{
			temp_Cmd.forwardmove = 127;
			TIMER_Set(self, "moveforward", strafeTime);
		}
		else if (fDot <= -0.4f)
		{
			temp_Cmd.forwardmove = -127;
			TIMER_Set(self, "moveback", strafeTime);
		}
		else if (rDot > 0)
		{
			temp_Cmd.rightmove = 127;
			TIMER_Set(self, "strafeRight", strafeTime);
			TIMER_Set(self, "strafeLeft", -1);
		}
		else
		{
			temp_Cmd.rightmove = -127;
			TIMER_Set(self, "strafeLeft", strafeTime);
			TIMER_Set(self, "strafeRight", -1);
		}
		G_AddEvent(self, EV_JUMP, 0);
		if (!Q_irand(0, 1))
		{
			//flip
			self->client->ps.fd.forceJumpCharge = 280; //FIXME: calc this intelligently?
			ForceJump(self, &temp_Cmd);
		}
		else
		{
			//roll
			TIMER_Set(self, "duck", strafeTime);
		}
		self->painDebounceTime = 0; //so we do something
	}
	else if (!Q_irand(0, 1) && force_knockdown)
	{
		//resist
		WP_ResistForcePush(self, pusher, qtrue);
	}
	else
	{
		//fall down
		return qfalse;
	}

	return qtrue;
}

static void Boba_SetJetpackAnims(const gentity_t* self)
{
	vec3_t angs = { 0 }, mvnt = { 0 };
	int forwardmove = 0, rightmove = 0;

	if (!self)
		return;

	if (!(self->client->ps.eFlags2 & EF2_FLYING))
		return;

	if (!BG_AnimSetIsHumanoid(self->localAnimIndex))
		return;

	if (self->client->ps.legsTimer > 0)
		return;

	if (VectorLengthSquared(NPCS.NPC->client->ps.velocity) < 2048)
		return;

	vectoangles(NPCS.NPC->client->ps.velocity, angs);
	angs[YAW] -= NPCS.NPC->client->ps.viewangles[YAW];
	AngleVectors(angs, mvnt, NULL, NULL);

	if (mvnt[0] > 0)
	{
		rightmove = 1;
	}
	else if (mvnt[0] < 0)
	{
		rightmove = -1;
	}

	if (mvnt[1] > 0)
	{
		forwardmove = 1;
	}
	else if (mvnt[1] < 0)
	{
		forwardmove = -1;
	}
}

void Boba_FlyStart(gentity_t* self)
{
	//switch to seeker AI for a while
	if (TIMER_Done(self, "jetRecharge"))
	{
		self->client->ps.gravity = 0;
		if (self->NPC)
		{
			self->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
		}
		self->client->ps.eFlags2 |= EF2_FLYING; //moveType = MT_FLYSWIM;
		self->client->jetPackTime = level.time + Q_irand(3000, 10000);
		//take-off sound
		G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/boba/bf_blast-off.mp3");
		//jet loop sound
		self->s.loopSound = G_SoundIndex("sound/chars/boba/jethover.wav");
		if (self->NPC)
		{
			self->count = Q3_INFINITE; // SEEKER shot ammo count
		}
	}
}

void Boba_ForceFlyStart(gentity_t* self, const int jetTime)
{
	//switch to seeker AI for a while
	self->client->ps.gravity = 0;
	if (self->NPC)
	{
		self->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
		self->NPC->scriptFlags &= ~SCF_CROUCHED;
		self->NPC->scriptFlags &= ~SCF_RUNNING;
		self->NPC->scriptFlags &= ~SCF_WALKING;
		self->NPC->scriptFlags &= ~SCF_FORCED_MARCH;
	}
	self->client->ps.eFlags2 |= EF2_FLYING;
	self->client->jetPackTime = level.time + jetTime;
	//take-off sound
	G_Sound(self, CHAN_ITEM, G_SoundIndex("sound/chars/boba/bf_blast-off.mp3"));
	if (self->NPC)
	{
		self->count = Q3_INFINITE; // SEEKER shot ammo count
	}
}

void Boba_FlyStop(gentity_t* self)
{
	self->client->ps.gravity = g_gravity.value;
	if (self->NPC)
	{
		self->NPC->aiFlags &= ~NPCAI_CUSTOM_GRAVITY;
	}
	self->client->ps.eFlags2 &= ~EF2_FLYING;
	self->client->jetPackTime = 0;
	//stop jet loop sound
	self->s.loopSound = 0;
	G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/boba/bf_land.wav"); // SJE 2026-12-03: the jetpack-off sound, as SP
	if (self->NPC)
	{
		self->count = 0; // SEEKER shot ammo count
		TIMER_Set(self, "jetRecharge", Q_irand(1000, 5000));
		TIMER_Set(self, "jumpChaseDebounce", Q_irand(500, 2000));
	}
}

qboolean Boba_Flying(const gentity_t* self)
{
	return self->client->ps.eFlags2 & EF2_FLYING;
}

void Boba_FlyThink(gentity_t* self)
{
	if (Boba_Flying(self))
		if (self->client->jetPackTime < level.time)
		{
			Boba_FlyStop(self);
		}
}

void Boba_SetBolts(const gentity_t* self)
{
	if (self && self->client)
	{
		self->client->renderInfo.handLBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_hand");
		self->client->renderInfo.handRBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_hand");
	}
}

void Boba_JetpackDecideDefault(void)
{
	const float gDist = G_GroundDistance(NPCS.NPC);

	if (!NPCS.NPC->client->playerLeader)
	{
		if (!NPCS.NPC->enemy)
		{
			Boba_FlyThink(NPCS.NPC);
		}
		return;
	}

	if (NPCS.NPC->client->playerLeader->client->jetPackOn && NPCS.NPCInfo->defaultBehavior == BS_FOLLOW_LEADER)
	{
		if (TIMER_Done(NPCS.NPC, "jetpackGoGo"))
		{
			const int r = Q_irand(4000, 6500);

			if (NPCS.NPC->NPC->shouldJetOn)
			{
				NPCS.ucmd.rightmove = NPCS.ucmd.forwardmove = 0;
				NPCS.ucmd.upmove = 127;
				Boba_ForceFlyStart(NPCS.NPC, r);
				NPCS.NPC->NPC->shouldJetOn = qfalse;
			}
			else
			{
				NPCS.NPC->client->jetPackTime = level.time + r;
			}

			TIMER_Set(NPCS.NPC, "jetpackGoGo", r - FRAMETIME * 2);
		}
	}
	else
	{
		if (NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE
			&& NPCS.NPC->client->ps.fd.forceJumpZStart
			&& !PM_FlippingAnim(NPCS.NPC->client->ps.legsAnim)
			&& !Q_irand(0, 3)
			&& !Boba_Flying(NPCS.NPC))
		{
			//take off
			Boba_FlyStart(NPCS.NPC);
		}
		else if (gDist > 512 && !Boba_Flying(NPCS.NPC))
		{
			Boba_ForceFlyStart(NPCS.NPC, Q_irand(2500, 5000));
		}
		Boba_FlyThink(NPCS.NPC);
	}
}

void Boba_JetpackDecideCombat(void)
{
	const float gDist = G_GroundDistance(NPCS.NPC);

	if (NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE
		&& NPCS.NPC->client->ps.fd.forceJumpZStart
		&& !PM_FlippingAnim(NPCS.NPC->client->ps.legsAnim)
		&& !Boba_Flying(NPCS.NPC))
	{
		//take off
		Boba_FlyStart(NPCS.NPC);
	}
	else if (gDist > 512 && !Boba_Flying(NPCS.NPC))
	{
		Boba_ForceFlyStart(NPCS.NPC, Q_irand(2000, 10000) * NPCS.NPCInfo->stats.move);
	}

	Boba_FlyThink(NPCS.NPC);
}

void Boba_ChooseWeapon(void)
{
	if (TIMER_Done(NPCS.NPC, "nextWeaponDelay"))
	{
		if (Q_irand(0, 1))
		{
			NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
		}
		else
		{
			NPCS.NPCInfo->scriptFlags |= SCF_ALT_FIRE;
		}

		while (1)
		{
			const int nw = Q_irand(0, WP_NUM_WEAPONS - 1);

			if (HaveWeapon(nw))
			{
				const int hbw = NPC_HaveBetterWeapon(nw);
				if (hbw == 2 || hbw == 1 && Q_irand(0, 8))
					continue;

				Boba_ChangeWeapon(nw);
				break;
			}
		}

		TIMER_Set(NPCS.NPC, "nextWeaponDelay", Q_irand(5000, 12000));
	}
}

void Boba_FireFlameThrower(gentity_t* self)
{
	const int damage = Q_irand(8, 12);
	trace_t tr = { 0 };
	mdxaBone_t boltMatrix = { 0 };
	vec3_t start = { 0 }, end = { 0 }, dir = { 0 };
	const vec3_t trace_maxs = { 4, 4, 4 };
	const vec3_t trace_mins = { -4, -4, -4 };

	trap->G2API_GetBoltMatrix(self->ghoul2, 0, self->client->renderInfo.handLBolt,
		&boltMatrix, self->r.currentAngles, self->r.currentOrigin, level.time,
		NULL, self->modelScale);

	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, start);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, dir);
	VectorMA(start, 128, dir, end);

	trap->Trace(&tr, start, trace_mins, trace_maxs, end, self->s.number, MASK_SHOT, qfalse, 0, 0);

	gentity_t* traceEnt = &g_entities[tr.entityNum];

	if (tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage)
	{
		G_Damage(traceEnt, self, self, dir, tr.endpos, damage,
			DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_IGNORE_TEAM, MOD_BURNING);
		G_Throw(traceEnt, dir, 30);

		if (traceEnt->health > 0 && traceEnt->painDebounceTime > level.time)
		{
			G_Throw(traceEnt, dir, 30);

			if (damage && traceEnt->client)
			{
				G_PlayBoltedEffect(G_EffectIndex("flamethrower/flame_impact"), traceEnt, "thoracic");

				if (!PM_InRoll(&traceEnt->client->ps)
					&& !PM_InKnockDown(&traceEnt->client->ps))
				{
					G_SetAnim(traceEnt, &self->client->pers.cmd, SETANIM_TORSO, BOTH_FACEPROTECT,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				}
			}
			player_Burn(traceEnt);
		}
		else
		{
			Player_CheckBurn(traceEnt);
		}
	}
}

void Boba_StartFlameThrower(gentity_t* self)
{
	const int flameTime = 4000; //Q_irand( 1000, 3000 );
	mdxaBone_t boltMatrix = { 0 };
	vec3_t org = { 0 }, dir = { 0 };

	self->client->ps.torsoTimer = flameTime; //+1000;
	if (self->NPC)
	{
		TIMER_Set(self, "nextAttackDelay", flameTime);
		TIMER_Set(self, "walking", 0);
	}
	TIMER_Set(self, "flameTime", flameTime);
	G_SoundOnEnt(self, CHAN_WEAPON, "sound/effects/combustfire.mp3");

	trap->G2API_GetBoltMatrix(NPCS.NPC->ghoul2, 0, NPCS.NPC->client->renderInfo.handLBolt, &boltMatrix,
		NPCS.NPC->r.currentAngles,
		NPCS.NPC->r.currentOrigin, level.time, NULL, NPCS.NPC->modelScale);

	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, org);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, dir);

	G_PlayEffectID(G_EffectIndex("flamethrower/flamethrower_mp"), org, dir);
}

void Boba_DoFlameThrower(gentity_t* self)
{
	if (!self->NPC && self->client->ps.jetpackFuel < 10) // NPCs have no jetpack fuel: it blocked NPC Boba (2026-12-03)
	{
		return;
	}
	NPC_SetAnim(self, SETANIM_TORSO, BOTH_FLAMETHROWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	if (TIMER_Done(self, "nextAttackDelay") && TIMER_Done(self, "flameTime"))
	{
		Boba_StartFlameThrower(self);
	}
	Boba_FireFlameThrower(self);
}

void Boba_DoSniper(const gentity_t* self)
{
	if (TIMER_Done(self, "PickNewSniperPoint"))
	{
		TIMER_Set(self, "PickNewSniperPoint", Q_irand(15000, 25000));
		const int SniperPoint = NPC_FindCombatPoint(NPCS.NPC->r.currentOrigin, 0, NPCS.NPC->r.currentOrigin,
			CP_SNIPE | CP_CLEAR | CP_HAS_ROUTE | CP_TRYFAR | CP_HORZ_DIST_COLL,
			0, -1);
		if (SniperPoint != -1)
		{
			NPC_SetCombatPoint(SniperPoint);
			NPC_SetMoveGoal(NPCS.NPC, level.combatPoints[SniperPoint].origin, 16, qtrue, SniperPoint, NULL);
		}
	}

	// combatPoint is -1 when no sniper point was found (e.g. maps without combat points)
	if (NPCS.NPCInfo->combatPoint >= 0 && NPCS.NPCInfo->combatPoint < level.numCombatPoints &&
		Distance(NPCS.NPC->r.currentOrigin, level.combatPoints[NPCS.NPCInfo->combatPoint].origin) < 50.0f)
	{
		Boba_FireDecide();
	}

	NPC_FaceEnemy(qtrue);
	NPC_UpdateAngles(qtrue, qtrue);
}

// SP AI_BobaFett.cpp Boba_VibrobladePunch (DH 2026-11-03): the wrist vibroblade stab - melee out, grapple button in the air or
// crouched (g_active.c); a melee hit from the right hand a moment into BOTH_PULL_IMPALE_STAB
static void Boba_VibrobladePunch(gentity_t* self)
{
	const int dummyForcePower = FP_DRAIN;
	mdxaBone_t boltMatrix = { 0 };
	vec3_t muzzlePoint = { 0 }, muzzleDir = { 0 };

	if (!self->client->ps.fd.forcePowerDuration[dummyForcePower])
	{
		NPC_SetAnim(self, SETANIM_TORSO, BOTH_PULL_IMPALE_STAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		self->client->ps.torsoTimer = 1000;
		self->client->ps.fd.forcePowerDuration[dummyForcePower] = 1;
		G_SoundOnEnt(self, CHAN_WEAPON, va("sound/weapons/sword/swing%d.wav", Q_irand(1, 4)));
	}

	if (self->client->ps.torsoTimer > 900)
	{
		return;
	}
	if (self->client->ps.weaponTime > 0)
	{
		return;
	}
	if (self->client->ps.torsoTimer < 50)
	{
		self->client->ps.fd.forcePowerDuration[dummyForcePower] = 0;
		self->client->ps.torsoTimer = 0;
		return;
	}

	trap->G2API_GetBoltMatrix(self->ghoul2, 0, self->client->renderInfo.handRBolt, &boltMatrix, self->r.currentAngles,
		self->r.currentOrigin, level.time, NULL, self->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, muzzlePoint);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, muzzleDir);
	VectorCopy(muzzlePoint, self->client->renderInfo.muzzlePoint);
	VectorCopy(muzzleDir, self->client->renderInfo.muzzleDir);

	const int oldWeapon = self->s.weapon;
	self->s.weapon = WP_MELEE;
	self->client->ps.weaponTime += self->client->ps.torsoTimer;
	FireWeapon(self, qfalse);
	self->s.weapon = oldWeapon;
}
void Boba_FireWristMissile(gentity_t* self, const int whichMissile)
{
	static int shotsFired = 0; //only 5 shots allowed for wristlaser; only 1 for missile launcher or dart

	if (whichMissile == BOBA_MISSILE_VIBROBLADE)
	{
		if (self->client && self->health > 0)
		{
			Boba_VibrobladePunch(self); // (SP)
		}
		return;
	}

	if (self->s.number >= MAX_CLIENTS)
	{
		return;
	}

	if (!self->client)
	{
		return;
	}

	if (self->health <= 0)
	{
		return;
	}

	if (in_camera)
	{
		return;
	}

	const int dummyForcePower = missileStates[whichMissile].dummyForcePower;

	if (!self->client->ps.fd.forcePowerDuration[dummyForcePower])
	{
		NPC_SetAnim(self, SETANIM_TORSO, missileStates[whichMissile].fireAnim,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		self->client->ps.torsoTimer = missileStates[whichMissile].animTimer;
		self->client->ps.fd.forcePowerDuration[dummyForcePower] = 1;
		shotsFired = 0;
	}

	if (self->client->ps.torsoTimer > missileStates[whichMissile].animTimer - missileStates[whichMissile].animDelay)
	{
		return;
	}

	if (self->client->ps.weaponTime > 0)
	{
		return;
	}

	if (missileStates[whichMissile].hold)
	{
		if (self->client->ps.torsoTimer < 150)
		{
			self->client->ps.fd.forcePowerDuration[dummyForcePower] = 150;
			return;
		}
	}
	else
	{
		if (self->client->ps.torsoTimer < 50)
		{
			self->client->ps.fd.forcePowerDuration[dummyForcePower] = 0;
			self->client->ps.torsoTimer = 0;
			return;
		}
	}

	const int oldWeapon = self->s.weapon;

	self->s.weapon = missileStates[whichMissile].whichWeapon;
	qboolean alt_fire = missileStates[whichMissile].alt_fire;
	if (missileStates[whichMissile].fullyCharged)
	{
		self->client->ps.weaponChargeTime = 0;
	}

	const int addTime = weaponData[self->s.weapon].fireTime;
	self->client->ps.weaponTime += addTime;
	self->client->ps.lastShotTime = level.time;

	mdxaBone_t boltMatrix = { 0 };
	vec3_t muzzlePoint = { 0 };
	vec3_t muzzleDir = { 0 };

	//trap->G2API_GetBoltMatrix(self->ghoul2, 0, self->client->renderInfo.handLBolt, &boltMatrix, self->r.currentAngles, self->r.currentOrigin, level.time, NULL, self->modelScale);
	trap->G2API_GetBoltMatrix(self->ghoul2, 0,
		missileStates[whichMissile].leftBolt
		? self->genericBolt3
		: self->client->renderInfo.handLBolt, &boltMatrix, self->r.currentAngles,
		self->r.currentOrigin, level.time, NULL, self->modelScale);

	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, muzzlePoint);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, muzzleDir);
	// work the matrix axis stuff into the original axis and origins used.

	VectorCopy(muzzlePoint, self->client->renderInfo.muzzlePoint);
	VectorCopy(muzzleDir, self->client->renderInfo.muzzleDir);

	if (shotsFired >= missileStates[whichMissile].maxShots)
	{
		vec3_t ORIGIN = { 0, 0, 0 };
		G_PlayEffectID(G_EffectIndex("repeater/muzzle_smoke"), muzzlePoint, ORIGIN);
		self->client->ps.userInt3 &= ~(1 << FLAG_WRISTBLASTER);
		//play smoke
		return;
	}
	vec3_t ORIGIN = { 0, 0, 0 };
	G_PlayEffectID(G_EffectIndex("blaster/muzzle_flash"), muzzlePoint, ORIGIN);
	self->client->ps.userInt3 |= 1 << FLAG_WRISTBLASTER;

	WP_FireWristMissile(self, muzzlePoint, muzzleDir);
	shotsFired++;

	self->s.weapon = oldWeapon;
}

void Boba_EndWristMissile(const gentity_t* self, const int which_missile)
{
	if (missileStates[which_missile].hold)
	{
		self->client->ps.fd.forcePowerDuration[missileStates[which_missile].dummyForcePower] = 0;
		self->client->ps.torsoTimer = 0;
	}
}

void Boba_TacticsSelect(void)
{
	// Don't Change Tactics For A Little While
	//------------------------------------------
	TIMER_Set(NPCS.NPC, "Boba_TacticsSelect", Q_irand(8000, 15000));
	int nextState = NPCS.NPCInfo->localState;

	// Get Some Data That Will Help With The Selection Of The Next Tactic
	//--------------------------------------------------------------------
	const float enemyDistance = Distance(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);

	// Enemy Is Really Close
	//-----------------------
	if (NPCS.NPC->enemy->health <= 0) // SJE: was "!health > 0" - only true at exactly 0 health (SP: !enemy_alive)
	{
		nextState = BTS_RIFLE;
	}
	else if (enemyDistance < BOBA_FLAMETHROWRANGE)
	{
		// If It's Been Long Enough Since Our Last Flame Blast, Try To Torch The Enemy
		//-----------------------------------------------------------------------------
		if (TIMER_Done(NPCS.NPC, "nextFlameDelay"))
		{
			nextState = BTS_FLAMETHROW;
		}

		// Otherwise, He's Probably Too Close, So Try To Get Clear Of Him
		//----------------------------------------------------------------
		else
		{
			nextState = BTS_RIFLE;
		}
	}

	// Recently Saw The Enemy, Time For Some Good Ole Fighten!
	//---------------------------------------------------------
	else if (level.time - NPCS.NPCInfo->enemyLastSeenTime < 10000)
	{
		// At First, Boba will prefer to use his blaster against the player, but
		//  the more times he is driven away (NPC->count), he will be less likely to
		//  choose the blaster, and more likely to go for the missile launcher
		nextState = !(enemyDistance > BOBA_ROCKETRANGEMIN && enemyDistance < BOBA_ROCKETRANGEMAX) || // SJE: was "!enemyDistance > MIN" (always false) - SP: !enemy_in_rocket_range ||
			Q_irand(0, NPCS.NPC->count) < 1
			? BTS_RIFLE
			: BTS_MISSILE;
	}

	// Hmmm...  Havn't Seen The Player In A While, We Might Want To Try Something Sneaky
	//-----------------------------------------------------------------------------------
	else
	{
		int SnipePointsNear = qfalse; // TODO
		const int AmbushPointNear = qfalse; // TODO

		if (Q_irand(0, NPCS.NPC->count) > 0)
		{
			const int SniperPoint = NPC_FindCombatPoint(NPCS.NPC->r.currentOrigin, 0, NPCS.NPC->r.currentOrigin,
				CP_SNIPE | CP_CLEAR | CP_HAS_ROUTE | CP_TRYFAR |
				CP_HORZ_DIST_COLL, 0, -1);
			if (SniperPoint != -1)
			{
				NPC_SetCombatPoint(SniperPoint);
				NPC_SetMoveGoal(NPCS.NPC, level.combatPoints[SniperPoint].origin, 8, qtrue, SniperPoint, NULL);
				TIMER_Set(NPCS.NPC, "PickNewSniperPoint", Q_irand(15000, 25000));
				SnipePointsNear = qtrue;
			}
		}

		if (SnipePointsNear && TIMER_Done(NPCS.NPC, "Boba_NoSniperTime"))
		{
			TIMER_Set(NPCS.NPC, "Boba_NoSniperTime", 120000); // Don't snipe again for a while
			TIMER_Set(NPCS.NPC, "Boba_TacticsSelect", Q_irand(35000, 45000)); // More patience here
			nextState = BTS_SNIPER;
		}
		else
		{
			nextState = !(enemyDistance > BOBA_ROCKETRANGEMIN && enemyDistance < BOBA_ROCKETRANGEMAX) || // SJE: was "!enemyDistance > MIN" (always false) - SP: !enemy_in_rocket_range ||
				Q_irand(0, NPCS.NPC->count) < 1
				? BTS_RIFLE
				: BTS_MISSILE;
		}
	}

	// The Next State Has Been Selected, Now Change Weapon If Necessary
	//------------------------------------------------------------------
	if (nextState != NPCS.NPCInfo->localState)
	{
		NPCS.NPCInfo->localState = nextState;
		switch (NPCS.NPCInfo->localState)
		{
		case BTS_FLAMETHROW:
			Boba_ChangeWeapon(WP_NONE);
			Boba_DoFlameThrower(NPCS.NPC);
			break;

		case BTS_RIFLE:
			Boba_ChangeWeapon(WP_BLASTER);
			break;

		case BTS_MISSILE:
			Boba_ChangeWeapon(WP_ROCKET_LAUNCHER);
			break;

		case BTS_SNIPER:
			Boba_ChangeWeapon(WP_DISRUPTOR);
			break;

		case BTS_AMBUSHWAIT:
			Boba_ChangeWeapon(WP_NONE);
			break;
		default:;
		}
	}
}

void Boba_DoAmbushWait(gentity_t* self)
{}

void Boba_Tactics(void)
{
	if (!NPCS.NPC->enemy)
	{
		return;
	}

	// Think About Changing Tactics
	//------------------------------
	if (TIMER_Done(NPCS.NPC, "Boba_TacticsSelect"))
	{
		Boba_TacticsSelect();
	}

	// These Tactics Require Seeker & Jedi Movement
	//----------------------------------------------
	if (!NPCS.NPCInfo->localState ||
		NPCS.NPCInfo->localState == BTS_RIFLE ||
		NPCS.NPCInfo->localState == BTS_MISSILE)
	{
		return;
	}

	// Flame Thrower - Locked In Place
	//---------------------------------
	if (NPCS.NPCInfo->localState == BTS_FLAMETHROW)
	{
		Boba_DoFlameThrower(NPCS.NPC);
	}

	// Sniper - Move Around, And Take Shots
	//--------------------------------------
	else if (NPCS.NPCInfo->localState == BTS_SNIPER)
	{
		Boba_DoSniper(NPCS.NPC);
	}

	// Ambush Wait
	//------------
	else if (NPCS.NPCInfo->localState == BTS_AMBUSHWAIT)
	{
		Boba_DoAmbushWait(NPCS.NPC);
	}

	NPC_FacePosition(NPCS.NPC->enemy->r.currentOrigin, qtrue);
	NPC_UpdateAngles(qtrue, qtrue);
}

float G_GroundDistance(const gentity_t* self)
{
	if (!self)
	{
		//wtf?!!
		return Q3_INFINITE;
	}
	trace_t tr = { 0 };
	vec3_t down = { 0 };

	VectorCopy(self->r.currentOrigin, down);

	down[2] -= 4096;

	trap->Trace(&tr, self->client->ps.origin, self->r.mins, self->r.maxs, down, self->s.clientNum, MASK_SOLID, qfalse,
		0, 0);

	VectorSubtract(self->r.currentOrigin, tr.endpos, down);

	return VectorLength(down);
}

void Boba_FireDecide(void)
{
	qboolean enemyLOS = qfalse, enemyCS = qfalse, enemyInFOV = qfalse;
	qboolean shoot = qfalse, hitAlly = qfalse;
	vec3_t impactPos = { 0 }, enemyDir = { 0 }, shootDir = { 0 };

	if (NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE
		&& NPCS.NPC->client->ps.fd.forceJumpZStart
		&& !PM_FlippingAnim(NPCS.NPC->client->ps.legsAnim)
		&& !Q_irand(0, 10))
	{
		//take off
		Boba_FlyStart(NPCS.NPC);
	}

	if (!NPCS.NPC->enemy)
	{
		return;
	}

	Boba_JetpackDecideCombat();

	if (NPCS.NPC->enemy->s.weapon == WP_SABER)
	{
		NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
		Boba_ChangeWeapon(WP_ROCKET_LAUNCHER);
	}
	else
	{
		if (NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth * 0.5f)
		{
			NPCS.NPCInfo->scriptFlags |= SCF_ALT_FIRE;
			Boba_ChangeWeapon(WP_BLASTER);
			NPCS.NPCInfo->burstMin = 3;
			NPCS.NPCInfo->burstMean = 12;
			NPCS.NPCInfo->burstMax = 20;
			NPCS.NPCInfo->burstSpacing = Q_irand(300, 750); //attack debounce
		}
		else
		{
			NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
			Boba_ChangeWeapon(WP_BLASTER);
		}
	}

	VectorClear(impactPos);
	const float enemyDist = DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);

	VectorSubtract(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, enemyDir);
	VectorNormalize(enemyDir);
	AngleVectors(NPCS.NPC->client->ps.viewangles, shootDir, NULL, NULL);
	const float dot = DotProduct(enemyDir, shootDir);
	if (dot > 0.5f || enemyDist * (1.0f - dot) < 10000)
	{
		//enemy is in front of me or they're very close and not behind me
		enemyInFOV = qtrue;
	}

	if (enemyDist < 128 * 128 && enemyInFOV || !TIMER_Done(NPCS.NPC, "flameTime"))
	{
		//flamethrower
		Boba_DoFlameThrower(NPCS.NPC);
		enemyCS = qfalse;
		shoot = qfalse;
		NPCS.NPCInfo->enemyLastSeenTime = level.time;
		NPCS.ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
	}
	else if (enemyDist < MIN_ROCKET_DIST_SQUARED) //128
	{
		//enemy within 128
		if ((NPCS.NPC->client->ps.weapon == WP_FLECHETTE || NPCS.NPC->client->ps.weapon == WP_REPEATER) &&
			NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
		{
			//shooting an explosive, but enemy too close, switch to primary fire
			NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
			//FIXME: we can never go back to alt-fire this way since, after this, we don't know if we were initially supposed to use alt-fire or not...
		}
	}
	else if (enemyDist > 65536) //256 squared
	{
		if (NPCS.NPC->client->ps.weapon == WP_DISRUPTOR)
		{
			//sniping... should be assumed
			if (!(NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE))
			{
				//use primary fire
				NPCS.NPCInfo->scriptFlags |= SCF_ALT_FIRE;
				//reset fire-timing variables
				NPC_ChangeWeapon(WP_DISRUPTOR);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}
		}
	}

	//can we see our target?
	if (TIMER_Done(NPCS.NPC, "nextAttackDelay") && TIMER_Done(NPCS.NPC, "flameTime"))
	{
		if (NPC_ClearLOS4(NPCS.NPC->enemy))
		{
			NPCS.NPCInfo->enemyLastSeenTime = level.time;
			enemyLOS = qtrue;

			if (NPCS.NPC->client->ps.weapon == WP_NONE)
			{
				enemyCS = qfalse; //not true, but should stop us from firing
			}
			else
			{
				//can we shoot our target?
				if ((NPCS.NPC->client->ps.weapon == WP_ROCKET_LAUNCHER || NPCS.NPC->client->ps.weapon == WP_FLECHETTE
					&& NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE) && enemyDist < MIN_ROCKET_DIST_SQUARED) //128*128
				{
					enemyCS = qfalse; //not true, but should stop us from firing
					hitAlly = qtrue; //us!
					//FIXME: if too close, run away!
				}
				else if (enemyInFOV)
				{
					//if enemy is FOV, go ahead and check for shooting
					const int hit = NPC_ShotEntity(NPCS.NPC->enemy, impactPos);
					const gentity_t* hitEnt = &g_entities[hit];

					if (hit == NPCS.NPC->enemy->s.number
						|| hitEnt && hitEnt->client && hitEnt->client->playerTeam == NPCS.NPC->client->enemyTeam
						|| hitEnt && hitEnt->takedamage && (hitEnt->r.svFlags & SVF_GLASS_BRUSH || hitEnt->health <
							40 || NPCS.NPC->s.weapon == WP_EMPLACED_GUN))
					{
						//can hit enemy or enemy ally or will hit glass or other minor breakable (or in emplaced gun), so shoot anyway
						enemyCS = qtrue;
						//NPC_AimAdjust( 2 );//adjust aim better longer we have clear shot at enemy
						VectorCopy(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
					}
					else
					{
						//Hmm, have to get around this bastard
						//NPC_AimAdjust( 1 );//adjust aim better longer we can see enemy
						if (hitEnt && hitEnt->client && hitEnt->client->playerTeam == NPCS.NPC->client->playerTeam)
						{
							//would hit an ally, don't fire!!!
							hitAlly = qtrue;
						}
						else
						{
							//Check and see where our shot *would* hit... if it's not close to the enemy (within 256?), then don't fire
						}
					}
				}
				else
				{
					enemyCS = qfalse; //not true, but should stop us from firing
				}
			}
		}
		else if (trap->InPVS(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin))
		{
			NPCS.NPCInfo->enemyLastSeenTime = level.time;
		}

		if (NPCS.NPC->client->ps.weapon == WP_NONE)
		{
			shoot = qfalse;
		}
		else
		{
			if (enemyCS)
			{
				shoot = qtrue;
			}
		}

		if (!enemyCS)
		{
			//if have a clear shot, always try
			//See if we should continue to fire on their last position
			if (!hitAlly //we're not going to hit an ally
				&& enemyInFOV //enemy is in our FOV //FIXME: or we don't have a clear LOS?
				&& NPCS.NPCInfo->enemyLastSeenTime > 0) //we've seen the enemy
			{
				if (level.time - NPCS.NPCInfo->enemyLastSeenTime < 10000)
					//we have seem the enemy in the last 10 seconds
				{
					if (!Q_irand(0, 10))
					{
						//Fire on the last known position
						vec3_t muzzle = { 0 };
						qboolean tooClose = qfalse;
						qboolean tooFar = qfalse;

						CalcEntitySpot(NPCS.NPC, SPOT_HEAD, muzzle);
						if (VectorCompare(impactPos, vec3_origin))
						{
							//never checked ShotEntity this frame, so must do a trace...
							trace_t tr = { 0 };
							//vec3_t	mins = {-2,-2,-2}, maxs = {2,2,2};
							vec3_t forward = { 0 }, end = { 0 };
							AngleVectors(NPCS.NPC->client->ps.viewangles, forward, NULL, NULL);
							VectorMA(muzzle, 8192, forward, end);
							trap->Trace(&tr, muzzle, vec3_origin, vec3_origin, end, NPCS.NPC->s.number, MASK_SHOT,
								qfalse, 0, 0);
							VectorCopy(tr.endpos, impactPos);
						}

						//see if impact would be too close to me
						float distThreshold = 16384/*128*128*/; //default
						switch (NPCS.NPC->s.weapon)
						{
						case WP_ROCKET_LAUNCHER:
						case WP_FLECHETTE:
						case WP_THERMAL:
						case WP_TRIP_MINE:
						case WP_DET_PACK:
							distThreshold = 65536/*256*256*/;
							break;
						case WP_REPEATER:
							if (NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
							{
								distThreshold = 65536/*256*256*/;
							}
							break;
						default:
							break;
						}

						float dist = DistanceSquared(impactPos, muzzle);

						if (dist < distThreshold)
						{
							//impact would be too close to me
							tooClose = qtrue;
						}
						else if (level.time - NPCS.NPCInfo->enemyLastSeenTime > 5000 ||
							NPCS.NPCInfo->group && level.time - NPCS.NPCInfo->group->lastSeenEnemyTime > 5000)
						{
							//we've haven't seen them in the last 5 seconds
							//see if it's too far from where he is
							distThreshold = 65536/*256*256*/; //default
							switch (NPCS.NPC->s.weapon)
							{
							case WP_ROCKET_LAUNCHER:
							case WP_FLECHETTE:
							case WP_THERMAL:
							case WP_TRIP_MINE:
							case WP_DET_PACK:
								distThreshold = 262144/*512*512*/;
								break;
							case WP_REPEATER:
								if (NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
								{
									distThreshold = 262144/*512*512*/;
								}
								break;
							default:
								break;
							}
							dist = DistanceSquared(impactPos, NPCS.NPCInfo->enemyLastSeenLocation);
							if (dist > distThreshold)
							{
								//impact would be too far from enemy
								tooFar = qtrue;
							}
						}

						if (!tooClose && !tooFar)
						{
							vec3_t angles = { 0 };
							vec3_t dir = { 0 };
							//okay too shoot at last pos
							VectorSubtract(NPCS.NPCInfo->enemyLastSeenLocation, muzzle, dir);
							VectorNormalize(dir);
							vectoangles(dir, angles);

							NPCS.NPCInfo->desiredYaw = angles[YAW];
							NPCS.NPCInfo->desiredPitch = angles[PITCH];

							shoot = qtrue;
						}
					}
				}
			}
		}

		//FIXME: don't shoot right away!
		if (NPCS.NPC->client->ps.weaponTime > 0)
		{
			if (NPCS.NPC->s.weapon == WP_ROCKET_LAUNCHER)
			{
				if (!enemyLOS || !enemyCS)
				{
					//cancel it
					NPCS.NPC->client->ps.weaponTime = 0;
				}
				else
				{
					//delay our next attempt
					TIMER_Set(NPCS.NPC, "nextAttackDelay", Q_irand(500, 1000));
				}
			}
		}
		else if (shoot)
		{
			//try to shoot if it's time
			if (TIMER_Done(NPCS.NPC, "nextAttackDelay"))
			{
				if (!(NPCS.NPCInfo->scriptFlags & SCF_FIRE_WEAPON)) // we've already fired, no need to do it again here
				{
					WeaponThink();
				}
				//NASTY
				if (NPCS.NPC->s.weapon == WP_ROCKET_LAUNCHER
					&& NPCS.ucmd.buttons & BUTTON_ATTACK
					&& !Q_irand(0, 3))
				{
					//every now and then, shoot a homing rocket
					NPCS.ucmd.buttons &= ~BUTTON_ATTACK;
					NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
					NPCS.NPC->client->ps.weaponTime = Q_irand(500, 1500);
				}
			}
		}
	}
}

void Sphereshield_On(gentity_t* self)
{//cloak this entity
	if (!self || !self->client)
		return;

	// cooldown check
	if (!TIMER_Done(self, "sphereshield_cd"))
	{
		// still cooling down, ignore request
		return;
	}

	if (!self->client->ps.powerups[PW_SPHERESHIELDED])
	{//cloak
		self->client->ps.powerups[PW_SPHERESHIELDED] = Q3_INFINITE;
		G_SoundOnEnt(self, CHAN_ITEM, "sound/barrier/barrier_on.mp3");
		NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_PROTECT_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

void Sphereshield_Off(gentity_t* self)
{//decloak this entity
	if (!self || !self->client)
		return;

	if (self->client->ps.powerups[PW_SPHERESHIELDED])
	{//Uncloak
		self->client->ps.powerups[PW_SPHERESHIELDED] = 0;
		G_SoundOnEnt(self, CHAN_ITEM, "sound/barrier/barrier_off.mp3");
		NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_DRAIN_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		// start cooldown so it can't be immediately re-enabled
		TIMER_Set(self, "sphereshield_cd", Q_irand(10000, 15000));
	}
}

saberMoveName_t G_PickAutoMultiKick(gentity_t* self, qboolean allowSingles, qboolean storeMove)
{
	return LS_NONE;
}

qboolean Jedi_QuickReactions(gentity_t* self)
{
	if (NPC_IsJedi(self))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean PM_EvasionAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DODGE_FL: //# lean-dodge forward left
	case BOTH_DODGE_FR: //# lean-dodge forward right
	case BOTH_DODGE_BL: //# lean-dodge backwards left
	case BOTH_DODGE_BR: //# lean-dodge backwards right
	case BOTH_DODGE_L: //# lean-dodge left
	case BOTH_DODGE_R: //# lean-dodge right
	case BOTH_HOP_L: //# lean-dodge left
	case BOTH_HOP_R: //# lean-dodge right
	case BOTH_CROUCHDODGE: //# lean-dodge right
	case BOTH_DODGE_B:
		return qtrue;
	default:
		return PM_EvasionHoldAnim(anim);
	}
	//return qfalse;
}

static qboolean PM_EvasionHoldAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DODGE_HOLD_FL:
	case BOTH_DODGE_HOLD_FR:
	case BOTH_DODGE_HOLD_BL:
	case BOTH_DODGE_HOLD_BR:
	case BOTH_DODGE_HOLD_L:
	case BOTH_DODGE_HOLD_R:
	case BOTH_HOP_L: //# lean-dodge left
	case BOTH_HOP_R: //# lean-dodge right
	case BOTH_CROUCHDODGE: //# lean-dodge right
	case BOTH_DODGE_B:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean NPC_Should_Block(const gentity_t* npc)
{
	// Safety
	if (npc == NULL || npc->client == NULL)
	{
		return qfalse;
	}

	// Players and player‑controlled entities never use NPCS.NPC block logic
	if (npc->s.number < MAX_CLIENTS || G_ControlledByPlayer(npc) == qtrue)
	{
		return qfalse;
	}

	// No blocking during cinematic camera
	if (jedi_in_camera == qtrue)
	{
		return qfalse;
	}

	// Must be a saber user
	if (npc->client->ps.weapon != WP_SABER)
	{
		return qfalse;
	}

	// Saber must be active and not thrown
	if ((!npc->client->ps.saberHolstered) == qfalse ||
		npc->client->ps.saberInFlight == qtrue)
	{
		return qfalse;
	}

	// Cannot block while force‑affected
	if ((jedi_being_drained(npc)) ||
		((npc->client->ps.fd.forceGripBeingGripped > level.time)))
	{
		return qfalse;
	}

	// Cannot block during taunts
	if (BG_IsAlreadyinTauntAnim(npc->client->ps.torsoAnim) == qtrue)
	{
		return qfalse;
	}

	// Cannot block during non‑blockable saber attacks
	if (PM_SaberInnonblockableAttack(npc->client->ps.torsoAnim) == qtrue)
	{
		return qfalse;
	}

	// Cannot block while knocked down, rolling, special jumps, massive bounce, etc.
	if (npc->health <= 1 ||
		BG_InKnockDown(npc->client->ps.legsAnim) == qtrue ||
		BG_InKnockDown(npc->client->ps.torsoAnim) == qtrue ||
		PM_InRoll(&npc->client->ps) == qtrue ||
		PM_SuperBreakLoseAnim(npc->client->ps.torsoAnim) == qtrue ||
		PM_SuperBreakWinAnim(npc->client->ps.torsoAnim) == qtrue ||
		PM_SaberInSpecialAttack(npc->client->ps.torsoAnim) == qtrue ||
		PM_SaberInMassiveBounce(npc->client->ps.torsoAnim) == qtrue ||
		PM_SaberInBashedAnim(npc->client->ps.torsoAnim) == qtrue ||
		PM_Saberinstab(npc->client->ps.saberMove) == qtrue ||
		PM_InSpecialJump(npc->client->ps.torsoAnim) == qtrue ||
		npc->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	// Must have an enemy to block
	if (npc->enemy == NULL)
	{
		return qfalse;
	}

	// Distance‑based block stance logic
	// Block stance only at combat range (ported from MovieDuels): the distance left once the NPCS.NPC's
	// reach is taken off, as the Jedi AI measures it (<= 0 means the enemy is within saber reach).
	const float reach = npc->client->saber[0].blade[0].lengthMax + npc->r.maxs[0] * 1.5f + 16.0f;
	const float gap = Distance(npc->r.currentOrigin, npc->enemy->r.currentOrigin) - reach;

	// Tunable thresholds
	const float BLOCK_ENGAGE_GAP = 0.0f;    // enter block: enemy within reach
	const float BLOCK_RELEASE_GAP = 32.0f;  // exit block: a little beyond reach, so it doesn't flicker

	// Current stance flag
	const qboolean blockActive =
		((npc->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) != 0 ? qtrue : qfalse);

	// ENTER BLOCK STANCE
	if (blockActive == qfalse && gap <= BLOCK_ENGAGE_GAP)
	{
		return qtrue;
	}

	// EXIT BLOCK STANCE
	if (blockActive == qtrue && gap >= BLOCK_RELEASE_GAP)
	{
		return qfalse;
	}

	// If already blocking and still within the window → stay blocking
	return blockActive;
}

static qboolean wp_saber_Off_Dash_Evasion(gentity_t* self, vec3_t hitloc)
{
	if (!self || !self->client)
	{
		return qfalse;
	}

	// Compute direction from attacker to defender
	vec3_t diff = { 0 };
	VectorSubtract(hitloc, self->client->renderInfo.eyePoint, diff);
	diff[2] = 0.0f;
	VectorNormalize(diff);

	// Determine if attack is in front
	const qboolean in_front =
		InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, 0.3f);

	// Compute right vector for side‑dodge logic
	vec3_t fwdangles = { 0.0f, self->client->ps.viewangles[1], 0.0f };
	vec3_t right = { 0 };
	AngleVectors(fwdangles, NULL, right, NULL);

	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - self->client->renderInfo.eyePoint[2];

	// Movement direction for the dash
	vec3_t dir = { 0 };
	AngleVectors(self->client->ps.viewangles, dir, NULL, NULL);

	// Cannot dash if in a restricted state
	if (PM_SaberInStart(self->client->ps.saberMove) ||
		PM_SaberInTransition(self->client->ps.saberMove) ||
		BG_InKnockDown(self->client->ps.legsAnim) ||
		BG_InKnockDown(self->client->ps.torsoAnim) ||
		PM_InRoll(&self->client->ps) ||
		PM_SuperBreakWinAnim(self->client->ps.torsoAnim) ||
		PM_SaberInSpecialAttack(self->client->ps.torsoAnim) ||
		PM_InSpecialJump(self->client->ps.torsoAnim) ||
		self->client->ps.groundEntityNum == ENTITYNUM_NONE ||
		self->client->ps.fd.forcePower < BLOCKPOINTS_HALF ||
		self->client->ps.fd.blockPoints < BLOCKPOINTS_HALF)
	{
		return qfalse;
	}

	// ============================
	// DASH ANIMATION SELECTION
	// ============================

	if (!in_front)
	{
		// Attack from behind → forward dash
		NPC_SetAnim(self, SETANIM_TORSO, BOTH_DASH_F, SETANIM_AFLAG_PACE);
	}
	else if (zdiff > -5.0f)
	{
		// Horizontal attacks
		if (rightdot > 0.3f)
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_DASH_L, SETANIM_AFLAG_PACE);
		else if (rightdot < -0.3f)
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_DASH_R, SETANIM_AFLAG_PACE);
		else
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_DASH_B, SETANIM_AFLAG_PACE);
	}
	else if (zdiff > -22.0f)
	{
		// Mid‑height attacks
		if (rightdot > 0.1f)
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_DASH_L, SETANIM_AFLAG_PACE);
		else if (rightdot < -0.1f)
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_DASH_R, SETANIM_AFLAG_PACE);
		else
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_DASH_B, SETANIM_AFLAG_PACE);
	}
	else
	{
		// Low attacks
		if (rightdot >= 0.0f)
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_DASH_L, SETANIM_AFLAG_PACE);
		else
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_DASH_R, SETANIM_AFLAG_PACE);
	}

	// ============================
	// APPLY DASH VELOCITY
	// ============================

	// Proper dash impulse (instead of multiplying existing velocity)
	VectorScale(dir, 400.0f, self->client->ps.velocity);

	// ============================
	// SOUND (with spam protection)
	// ============================

	if (self->client->ps.fd.forcePowerDebounce[FP_SPEED] < level.time)
	{
		G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/dash.mp3");
		self->client->ps.fd.forcePowerDebounce[FP_SPEED] = level.time + 200;
	}

	// ============================
	// NPCS.NPC parry recalculation
	// ============================

	if (self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self))
	{
		const int parry_re_calc_time = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] <
			level.time + parry_re_calc_time)
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] =
				level.time + parry_re_calc_time;
		}
	}

	// Mark dashing
	self->client->ps.communicatingflags |= (1 << CF_DASHING);

	return qtrue;
}

static qboolean wp_saber_block_check_random(gentity_t* self, vec3_t hitloc)
{
	vec3_t diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	const qboolean inFront = InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, -0.7f);

	VectorSubtract(hitloc, self->client->renderInfo.eyePoint, diff);
	diff[2] = 0;
	VectorNormalize(diff);
	fwdangles[1] = self->client->ps.viewangles[1];
	// Ultimately we might care if the shot was ahead or behind, but for now, just quadrant is fine.
	AngleVectors(fwdangles, NULL, right, NULL);

	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - self->client->renderInfo.eyePoint[2];

	if (self->client->ps.weaponstate == WEAPON_DROPPING ||
		self->client->ps.weaponstate == WEAPON_RAISING)
	{
		return qfalse;
	}
	if (PM_SuperBreakLoseAnim(self->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (!inFront && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		switch (self->client->ps.fd.saberAnimLevel)
		{
		case SS_STAFF:
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_P7_S1_B_, SETANIM_AFLAG_PACE);
			break;
		case SS_DUAL:
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_P6_S1_B_, SETANIM_AFLAG_PACE);
			break;
		default:
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_P1_S1_B_, SETANIM_AFLAG_PACE);
			break;
		}
	}
	else if (zdiff > -5)
	{
		if (rightdot > 0.3)
		{
			self->client->ps.saberBlocked = BLOCKED_UPPER_RIGHT;
		}
		else if (rightdot < -0.3)
		{
			self->client->ps.saberBlocked = BLOCKED_UPPER_LEFT;
		}
		else
		{
			self->client->ps.saberBlocked = BLOCKED_TOP;
		}
	}
	else if (zdiff > -22)
	{
		if (zdiff < -10)
		{
			//NPCS.NPC should duck, but NPCS.NPC should never get here
		}
		if (rightdot > 0.1)
		{
			self->client->ps.saberBlocked = BLOCKED_UPPER_RIGHT;
		}
		else if (rightdot < -0.1)
		{
			self->client->ps.saberBlocked = BLOCKED_UPPER_LEFT;
		}
		else
		{
			self->client->ps.saberBlocked = BLOCKED_TOP;
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			self->client->ps.saberBlocked = BLOCKED_LOWER_RIGHT;
		}
		else
		{
			self->client->ps.saberBlocked = BLOCKED_LOWER_LEFT;
		}
	}

	if (self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self) && self->client->ps.saberBlocked != BLOCKED_NONE)
	{
		const int parry_re_calc_time = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time + parry_re_calc_time)
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + parry_re_calc_time;
		}
	}

	self->client->ps.userInt3 &= ~(1 << FLAG_PREBLOCK);
	return qtrue;
}

/*
-------------------------
jedi_npc_disruptor_dodge_evasion

SP's NPC version of the disruptor / concussion shot dodge (DH 2026-11-03, NPC parity batch E): an NPC on the ground
dodges by where the shot would hit (hop for the legs, a dodge to the side / back / front elsewhere); those who can't
flip (SP's list) jump up instead for a hit in the body; it then gets mad at the shooter. g_weapon.c calls this
for NPCs once it has decided the shot is dodged (and drained the force power, as SP's FATIGUE_DODGEING); qfalse: no
NPC dodge, the caller falls back to the player dodge.
-------------------------
*/
qboolean jedi_npc_disruptor_dodge_evasion(gentity_t* self, gentity_t* shooter, vec3_t dmg_origin, int hit_loc)
{
	int dodge_anim = -1;

	if (!self || !self->client || !self->NPC || self->health <= 0)
	{
		return qfalse;
	}
	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}
	if (self->client->ps.pm_time && self->client->ps.pm_flags & PMF_TIME_KNOCKBACK)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}
	if (self->client->ps.weapon == WP_TURRET
		|| self->client->ps.weapon == WP_EMPLACED_GUN) // (MP has no AT-ST weapons)
	{
		return qfalse;
	}

	if (hit_loc == -1 || hit_loc == HL_NONE)
	{
		hit_loc = G_GetHitLocation(self, dmg_origin);
	}

	const qboolean cantFlip = (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDO || self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER || self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER || self->client->NPC_class == CLASS_ROCKETTROOPER)
		? qtrue
		: qfalse;

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
	case HL_LEG_RT:
	case HL_LEG_LT:
		dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		break;
	case HL_WAIST:
	case HL_BACK:
		if (cantFlip)
		{
			self->client->ps.fd.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
		dodge_anim = BOTH_DODGE_BL;
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_BR;
		break;
	case HL_CHEST:
		if (cantFlip)
		{
			self->client->ps.fd.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_BL, BOTH_DODGE_BR);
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
		dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		break;
	default:;
	}

	if (dodge_anim != -1)
	{
		int extra_hold_time = 0;

		if (PM_EvasionAnim(self->client->ps.torsoAnim) && !PM_EvasionHoldAnim(self->client->ps.torsoAnim))
		{
			//already in a dodge: use the hold pose, don't start it all over again
			dodge_anim = BOTH_DODGE_HOLD_FL + (dodge_anim - BOTH_DODGE_FL);
			extra_hold_time = 200;
		}

		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/melee/swing4.wav"));

		if (extra_hold_time && self->client->ps.torsoTimer < extra_hold_time)
		{
			self->client->ps.torsoTimer += extra_hold_time;
		}
		self->client->ps.legsTimer = self->client->ps.torsoTimer;

		WP_ForcePowerStop(self, FP_GRIP);
		WP_ForcePowerStop(self, FP_GRASP);

		if (!self->enemy && G_ValidEnemy(self, shooter))
		{
			G_SetEnemy(self, shooter);
			Jedi_Aggression(self, 10);
		}
		return qtrue;
	}
	// (a jump up: SP counts that as dodged too only by the anim; here the caller's player dodge does the rest)
	return qfalse;
}

#endif