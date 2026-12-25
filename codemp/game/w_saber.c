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

#include "g_local.h"
#include "g_things.h"
#include "bg_local.h"
#include "w_saber.h"
#include "ai_main.h"
extern qboolean WP_SaberLockChance(qboolean fake_lock);
extern qboolean BG_VehicleModern(const Vehicle_t* p_veh); // (2026-12-12) g_vehicleModernControls (SpeederNPC.c)
extern float BG_WalkerHeadYaw(const vehicleInfo_t* info, float viewYaw, float bodyYaw); // (WalkerNPC.c)
extern void G_SaberSliceSetHit(const gentity_t* victim, const vec3_t point, const vec3_t swing_dir, const vec3_t blade_dir, float reach);
#include <string.h>
#include <qcommon\q_platform.h>
#include <qcommon\q_shared.h>
#include <qcommon\q_math.h>
#include "bg_public.h"
#include "anims.h"
#include <assert.h>
#include "g_public.h"
#include "bg_weapons.h"
#include <qcommon\q_string.h>
#include "b_public.h"
#include <qcommon\q_color.h>
#include "bg_vehicles.h"
#include <math.h>
#include "bg_saga.h"
#include "game/surfaceflags.h"
#include "teams.h"
#include "game/bg_modelanims.h" // SJE 2026-12-03: Yoda's bolt blocks

extern bot_state_t* botstates[MAX_CLIENTS];
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold);
extern void G_TestLine(vec3_t start, vec3_t end, int color, int time);
extern void G_BlockLine(vec3_t start, vec3_t end, int color, int time);
extern float VectorDistance(vec3_t v1, vec3_t v2);
qboolean G_FindClosestPointOnLineSegment(const vec3_t start, const vec3_t end, const vec3_t from, vec3_t result);
extern qboolean G_GetHitLocFromSurfName(gentity_t* ent, const char* surfName, int* hit_loc, vec3_t point, vec3_t dir, vec3_t blade_dir, int mod);
extern int G_GetHitLocation(const gentity_t* target, vec3_t ppoint);
int saberSpinSound = 0;
extern saberMoveName_t PM_SaberBounceForAttack(int move);
qboolean PM_SaberInTransition(int move);
qboolean PM_SaberInDeflect(int move);
qboolean PM_SaberInBrokenParry(int move);
qboolean PM_SaberInBounce(int move);
qboolean BG_SaberInReturn(int move);
extern qboolean BG_InKnockDown(int anim);
qboolean BG_StabDownAnim(int anim);
qboolean BG_SabersOff(const playerState_t* ps);
qboolean PM_SaberInTransitionAny(int move);
extern qboolean PM_SaberInAttackPure(int move);
qboolean WP_SaberBladeUseSecondBladeStyle(const saberInfo_t* saber, int bladeNum);
qboolean WP_SaberBladeDoTransitionDamage(const saberInfo_t* saber, int bladeNum);
void WP_SaberAddG2Model(gentity_t* saberent, const char* saber_model, qhandle_t saber_skin);
void WP_SaberRemoveG2Model(gentity_t* saberent);
extern qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps, int AnimIndex);
qboolean WalkCheck(const gentity_t* self);
qboolean WP_saberKnockOutOfHand(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity);
void WP_SaberWearHiltTrace(gentity_t* victim, const gentity_t* attacker);
qboolean WP_SaberDisarmed(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity);
extern qboolean PM_SuperBreakWinAnim(int anim);
extern stringID_table_t saber_moveTable[];
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];
qboolean WP_SaberBlockNonRandom(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
qboolean WP_SaberParryNonRandom(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
qboolean wp_saber_block_non_random_missile(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean g_accurate_blocking(const gentity_t* blocker, const gentity_t* attacker, vec3_t hit_loc);
extern void PM_AddFatigue(playerState_t* ps, int fatigue);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_StandingAnim(int anim);
extern saberMoveName_t PM_BrokenParryForParry(int move);
extern qboolean manual_saberblocking(const gentity_t* defender);
extern saberMoveName_t pm_broken_parry_for_attack(int move);
extern saberMoveName_t PM_KnockawayForParry(int move);
extern saberMoveName_t PM_KnockawayForParryOld(int move);
qboolean G_HeavyMelee(const gentity_t* attacker);
qboolean PM_RunningAnim(int anim);
extern void Boba_FlyStart(gentity_t* self);
extern qboolean in_camera;
extern qboolean G_IsMission(void); // g_ICARUScb.c
qboolean WP_NPCCinematicNoBlock(const gentity_t* ent);
extern qboolean PM_InGetUp(const playerState_t* ps);
extern qboolean PM_InRoll(const playerState_t* ps);
extern qboolean jedi_dodge_evasion(gentity_t* self, const gentity_t* shooter, trace_t* tr, int hit_loc);
extern qboolean PM_CrouchAnim(int anim);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern void AddFatigueMeleeBonus(const gentity_t* attacker, const gentity_t* victim);
extern qboolean npc_is_dark_jedi(const gentity_t* self);
extern qboolean npc_is_light_jedi(const gentity_t* self);
extern qboolean PM_SaberInMassiveBounce(const int anim);
extern qboolean PM_InForceGetUp(const playerState_t* ps);
extern void sab_beh_animate_slow_bounce_blocker(gentity_t* self);
extern void NPC_SetPainEvent(gentity_t* self);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern saberMoveName_t pm_block_the_attack(int move);
extern int g_block_the_attack(int move);
void WP_BlockPointsDrain(const gentity_t* self, int fatigue);
qboolean WP_BlockMasterClass(const gentity_t* self);
int WP_ClassBlockPointCost(const gentity_t* blocker, int cost, qboolean vs_blaster);
extern int Jedi_ReCalcParryTime(const gentity_t* self, evasionType_t evasion_type);
extern qboolean PM_SaberInnonblockableAttack(int anim);
extern qboolean NPC_IsAlive(const gentity_t* self, const gentity_t* npc);
//////////////////////////////////////////////////
extern qboolean sab_beh_attack_vs_block(gentity_t* attacker, gentity_t* blocker, int saberNum, int bladeNum, vec3_t hit_loc);
//////////////////////////////////////////////////
extern saberMoveName_t PM_AnimateOldKnockBack(int move);
extern int G_AnimateOldKnockBack(int move);
extern qboolean BG_IsAlreadyinTauntAnim(int anim);
extern qboolean PM_SaberInDamageMove(int move);
extern qboolean PM_SaberDoDamageAnim(int anim);
extern qboolean PM_SaberInTransitionDamageMove(const playerState_t* ps);
extern qboolean PM_InSlowBounce(const playerState_t* ps);
void DebounceSaberImpact(const gentity_t* self, const gentity_t* other_saberer, int rsaber_num, int rblade_num, int sabimpactentity_num);
extern qboolean BG_InFlipBack(int anim);
extern qboolean PM_SaberInBashedAnim(const int anim);
extern qboolean PM_SaberInReturn(int move);
extern qboolean PM_CrouchingAnim(int anim);
int PlayerCanAbsorbKick(const gentity_t* defender, const vec3_t push_dir);
int BotCanAbsorbKick(const gentity_t* defender, const vec3_t push_dir);
extern qboolean PM_Dyinganim(const playerState_t* ps);
extern int SabBeh_AnimateMassiveDualSlowBounce(int anim);
extern int SabBeh_AnimateMassiveStaffSlowBounce(int anim);
extern qboolean PM_SaberInFullDamageMove(const playerState_t* ps, const int animSetIndex);
extern void G_ClearEnemy(gentity_t* self);
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
extern void WP_BlockPointsRegenerate(const gentity_t* self, const int override_amt);
extern void PM_AddBlockFatigue(playerState_t* ps, int fatigue);
qboolean WP_SaberBouncedSaberDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
qboolean WP_SaberFatiguedParryDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern void WP_BlockPointsRegenerate_over_ride(const gentity_t* self, const int override_amt);
extern qboolean BG_FullBodyTauntAnim(int anim);
extern int PM_InGrappleMove(int anim);
extern qboolean PM_SaberInKillMove(int move);
extern qboolean PM_WalkingOrRunningAnim(int anim);
extern qboolean PM_RestAnim(int anim);
extern qboolean sab_beh_block_vs_attack(gentity_t* blocker, gentity_t* attacker, int saberNum, int bladeNum, vec3_t hit_loc);
extern qboolean BG_HopAnim(int anim);
extern void WP_ForcePowerRegenerate(const gentity_t* self, const int override_amt);
extern qboolean PM_SaberInOverHeadSlash(saberMoveName_t saberMove);
extern qboolean PM_SaberInBackAttack(saberMoveName_t saberMove);
void WP_thrownSaberTouch(gentity_t* saberent, gentity_t* other, const trace_t* trace);
qboolean WP_SaberCanBlockThrownSaber(gentity_t* self, vec3_t point, qboolean projectile);
void G_Beskar_Attack_Bounce(const gentity_t* self, gentity_t* other);
extern qboolean BG_SaberSprintAnim(int anim);
extern qboolean G_EntIsBreakable(int entityNum);
qboolean WP_saberCheckKnockdown_Thrown(gentity_t* saberent, gentity_t* saberOwner, const gentity_t* other);
qboolean WP_saberCheckKnockdown_Smashed(gentity_t* saberent, gentity_t* saberOwner, const gentity_t* other, int damage);
extern qboolean BG_SaberInPartialDamageMove(const playerState_t* ps, const int AnimIndex);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);

static float VectorBlockDistance(vec3_t v1, vec3_t v2)
{
	//returns the distance between the two points.
	vec3_t dir = { 0 };

	VectorSubtract(v2, v1, dir);
	return VectorLength(dir);
}

int G_GetParryForBlock(const int block)
{
	switch (block)
	{
	case BLOCKED_UPPER_RIGHT:
		return LS_PARRY_UR;
	case BLOCKED_UPPER_RIGHT_PROJ:
		return LS_K1_TR;
	case BLOCKED_UPPER_LEFT:
		return LS_PARRY_UL;
	case BLOCKED_UPPER_LEFT_PROJ:
		return LS_K1_TL;
	case BLOCKED_LOWER_RIGHT:
		return LS_PARRY_LR;
	case BLOCKED_LOWER_RIGHT_PROJ:
		return LS_REFLECT_LR;
	case BLOCKED_LOWER_LEFT:
		return LS_PARRY_LL;
	case BLOCKED_LOWER_LEFT_PROJ:
		return LS_REFLECT_LL;
	case BLOCKED_TOP:
		return LS_PARRY_UP;
	case BLOCKED_TOP_PROJ:
		return LS_REFLECT_UP;
	case BLOCKED_FRONT:
		return LS_PARRY_FRONT;
	case BLOCKED_FRONT_PROJ:
		return LS_REFLECT_FRONT;
	default:
		break;
	}

	return LS_NONE;
}

typedef struct
{
	const int* fast;
	const int* medium;
	const int* strong;
	const int* desann;
	const int* tavion;
	const int* dual;
	const int* staff;
	int count;
	qboolean blasterUsesDual; // SS_BLASTER (2026-10-14): blocking reactions use the SS_DUAL set
} saberReactionSet_t;

static QINLINE void G_PlayReaction(
	gentity_t* ent,
	const saberReactionSet_t* set,
	qboolean slowDual,
	qboolean slowStaff)
{
	if (PM_InGetUp(&ent->client->ps) || PM_InForceGetUp(&ent->client->ps))
		return;

	const int style = ent->client->ps.fd.saberAnimLevel;
	const int idx = Q_irand(0, set->count - 1);

	const int* anims =
		(style == SS_DUAL) ? set->dual :
		(style == SS_BLASTER && set->blasterUsesDual) ? set->dual : // SS_BLASTER (2026-10-14)
		(style == SS_STAFF) ? set->staff :
		(style == SS_MEDIUM) ? set->medium :
		(style == SS_STRONG) ? set->strong :
		((style == SS_DESANN || style == SS_BLASTER)) ? set->desann : // SS_BLASTER (2026-10-14)
		(style == SS_TAVION) ? set->tavion :
		set->fast; // fallback for SS_NONE + SS_FAST

	const int anim = anims[idx];

	G_SetAnim(ent, &ent->client->pers.cmd, SETANIM_TORSO, anim, SETANIM_AFLAG_PACE, 0);

	if (PM_SaberInMassiveBounce(ent->client->ps.torsoAnim))
	{
		ent->client->ps.saberMove = LS_NONE;
		ent->client->ps.saberBlocked = BLOCKED_NONE;
		ent->client->ps.weaponTime = ent->client->ps.torsoTimer;
		ent->client->MassiveBounceAnimTime = ent->client->ps.torsoTimer + level.time;
	}
	else if (!in_camera)
	{
		ent->client->ps.saberMove = LS_READY;
	}

	if (style == SS_DUAL && slowDual)
		SabBeh_AnimateMassiveDualSlowBounce(anim);
	else if (style == SS_STAFF && slowStaff)
		SabBeh_AnimateMassiveStaffSlowBounce(anim);
}
static const int bounce_dual[7] = {
	BOTH_B6_BL___, BOTH_B6_BR___, BOTH_B6_TL___, BOTH_B6_TR___,
	BOTH_B6_T____, BOTH_B6__L___, BOTH_B6__R___
};

static const int bounce_staff[7] = {
	BOTH_B7_BL___, BOTH_B7_BR___, BOTH_B7_TL___, BOTH_B7_TR___,
	BOTH_B7_T____, BOTH_B7__L___, BOTH_B7__R___
};

static const int bounce_fast[7] = {
	BOTH_B1_BL___, BOTH_B1_BR___, BOTH_B1_TL___, BOTH_B1_TR___,
	BOTH_B1_T____, BOTH_B1__L___, BOTH_B1__R___
};

static const int bounce_medium[7] = {
	BOTH_B2_BL___, BOTH_B2_BR___, BOTH_B2_TL___, BOTH_B2_TR___,
	BOTH_B2_T____, BOTH_B2__L___, BOTH_B2__R___
};

static const int bounce_strong[7] = {
	BOTH_B3_BL___, BOTH_B3_BR___, BOTH_B3_TL___, BOTH_B3_TR___,
	BOTH_B3_T____, BOTH_B3__L___, BOTH_B3__R___
};

static const int bounce_desann[7] = {
	BOTH_B4_BL___, BOTH_B4_BR___, BOTH_B4_TL___, BOTH_B4_TR___,
	BOTH_B4_T____, BOTH_B4__L___, BOTH_B4__R___
};

static const int bounce_tavion[7] = {
	BOTH_B5_BL___, BOTH_B5_BR___, BOTH_B5_TL___, BOTH_B5_TR___,
	BOTH_B5_T____, BOTH_B5__L___, BOTH_B5__R___
};

static const saberReactionSet_t REACT_BOUNCE = {
	bounce_fast,
	bounce_medium,
	bounce_strong,
	bounce_desann,
	bounce_tavion,
	bounce_dual,
	bounce_staff,
	7
};

static const int stag_dual[8] = {
	BOTH_V6_BR_S6, BOTH_V6__R_S6, BOTH_V6_TR_S6, BOTH_V6_T__S6,
	BOTH_V6_TL_S6, BOTH_V6__L_S6, BOTH_V6_BL_S6, BOTH_V6_B__S6
};

static const int stag_staff[8] = {
	BOTH_V7_BR_S7, BOTH_V7__R_S7, BOTH_V7_TR_S7, BOTH_V7_T__S7,
	BOTH_V7_TL_S7, BOTH_V7__L_S7, BOTH_V7_BL_S7, BOTH_V7_B__S7
};

static const int stag_fast[8] = {
	BOTH_V1_BR_S1, BOTH_V1__R_S1, BOTH_V1_TR_S1, BOTH_V1_T__S1,
	BOTH_V1_TL_S1, BOTH_V1__L_S1, BOTH_V1_BL_S1, BOTH_V1_B__S1
};

static const saberReactionSet_t REACT_STAGGER_ATTACK = {
	stag_fast, stag_fast, stag_fast, stag_fast, stag_fast,
	stag_dual, stag_staff,
	8
};

static const int knock_dual[6] = {
	BOTH_K6_S6_T_, BOTH_K6_S6_TR, BOTH_K6_S6_TL,
	BOTH_K6_S6_BL, BOTH_K6_S6_B_, BOTH_K6_S6_BR
};

static const int knock_staff[6] = {
	BOTH_K7_S7_T_, BOTH_K7_S7_TR, BOTH_K7_S7_TL,
	BOTH_K7_S7_BL, BOTH_K7_S7_B_, BOTH_K7_S7_BR
};

static const int knock_fast[6] = {
	BOTH_K1_S1_T_, BOTH_K1_S1_TR_OLD, BOTH_K1_S1_TL_OLD,
	BOTH_K1_S1_BL, BOTH_K1_S1_B_, BOTH_K1_S1_BR
};

static const saberReactionSet_t REACT_KNOCKAWAY = {
	knock_fast, knock_fast, knock_fast, knock_fast, knock_fast,
	knock_dual, knock_staff,
	6,
	qtrue // SS_BLASTER (2026-10-14)
};

static const int stag_hit[7] = {
	BOTH_BASHED1,
	BOTH_H1_S1_T_,
	BOTH_H1_S1_TR,
	BOTH_H1_S1_TL,
	BOTH_H1_S1_BL,
	BOTH_H1_S1_B_,
	BOTH_H1_S1_BR
};

static const int stumble_base[7] = {
	BOTH_BASHED1,
	BOTH_PAIN3,
	BOTH_PAIN2,
	BOTH_PAIN15,
	BOTH_PAIN12,
	BOTH_PAIN5,
	BOTH_PAIN7
};

static const saberReactionSet_t REACT_STUMBLE = {
	stumble_base, stumble_base, stumble_base, stumble_base, stumble_base,
	stumble_base, stumble_base,
	7
};

static const saberReactionSet_t REACT_STAGGER_HIT = {
	stag_hit, stag_hit, stag_hit, stag_hit, stag_hit,
	stag_hit, stag_hit,
	7
};

void G_BounceAttacker(gentity_t* atk)
{
	G_PlayReaction(atk, &REACT_BOUNCE, qfalse, qfalse);
}

void G_StaggerAttacker(gentity_t* atk)
{
	G_PlayReaction(atk, &REACT_STAGGER_ATTACK, qtrue, qtrue);
}

void g_fatigue_bp_knockaway(gentity_t* blocker)
{
	G_PlayReaction(blocker, &REACT_KNOCKAWAY, qfalse, qfalse);
}

void G_Stagger(gentity_t* hitEnt)
{
	G_PlayReaction(hitEnt, &REACT_STAGGER_HIT, qtrue, qtrue);
}

static void G_Stumble(gentity_t* hitEnt)
{
	G_PlayReaction(hitEnt, &REACT_STUMBLE, qfalse, qfalse);
}

void bg_reduce_blaster_mishap_level_advanced(playerState_t* ps)
{
	//reduces a player's mishap meter by one level
	// 2026-11-10 (audit): "if (ps->BlasterAttackChainCount > BLASTERMISHAPLEVEL_MIN)" had the same code in both branches; kept one
	ps->BlasterAttackChainCount = BLASTERMISHAPLEVEL_NONE;
}

void BG_ReduceSaberMishapLevel(playerState_t* ps)
{
	static const int order[] =
	{
		MISHAPLEVEL_MAX,
		MISHAPLEVEL_FULL,
		MISHAPLEVEL_THIRTEEN,
		MISHAPLEVEL_HUDFLASH,
		MISHAPLEVEL_ELEVEN,
		MISHAPLEVEL_TEN,
		MISHAPLEVEL_NINE,
		MISHAPLEVEL_HEAVY,
		MISHAPLEVEL_SEVEN,
		MISHAPLEVEL_SIX,
		MISHAPLEVEL_LIGHT,
		MISHAPLEVEL_FOUR,
		MISHAPLEVEL_THREE,
		MISHAPLEVEL_TWO,
		MISHAPLEVEL_MIN,
		MISHAPLEVEL_NONE
	};

	int level = ps->saberFatigueChainCount;

	// Find current level in the table
	for (int i = 0; i < ARRAY_LEN(order) - 1; i++)
	{
		if (level >= order[i])
		{
			ps->saberFatigueChainCount = order[i + 1];
			return;
		}
	}

	// If somehow below NONE, clamp
	ps->saberFatigueChainCount = MISHAPLEVEL_NONE;
}

//#ifdef DEBUG_SABER_BOX
static void G_DebugBoxLines(vec3_t mins, vec3_t maxs, const int duration)
{
	vec3_t start = { 0 };
	vec3_t end = { 0 };

	const float x = maxs[0] - mins[0];
	const float y = maxs[1] - mins[1];

	// top of box
	VectorCopy(maxs, start);
	VectorCopy(maxs, end);
	start[0] -= x;
	G_TestLine(start, end, 0x00000ff, duration);
	end[0] = start[0];
	end[1] -= y;
	G_TestLine(start, end, 0x00000ff, duration);
	start[1] = end[1];
	start[0] += x;
	G_TestLine(start, end, 0x00000ff, duration);
	G_TestLine(start, maxs, 0x00000ff, duration);
	// bottom of box
	VectorCopy(mins, start);
	VectorCopy(mins, end);
	start[0] += x;
	G_TestLine(start, end, 0x00000ff, duration);
	end[0] = start[0];
	end[1] += y;
	G_TestLine(start, end, 0x00000ff, duration);
	start[1] = end[1];
	start[0] -= x;
	G_TestLine(start, end, 0x00000ff, duration);
	G_TestLine(start, mins, 0x00000ff, duration);
}

static void G_DebugBlockBoxLines(vec3_t mins, vec3_t maxs, const int duration)
{
	vec3_t start = { 0 };
	vec3_t end = { 0 };

	const float x = maxs[0] - mins[0];
	const float y = maxs[1] - mins[1];

	// top of box
	VectorCopy(maxs, start);
	VectorCopy(maxs, end);
	start[0] -= x;
	G_BlockLine(start, end, 0x00000ff, duration);
	end[0] = start[0];
	end[1] -= y;
	G_BlockLine(start, end, 0x00000ff, duration);
	start[1] = end[1];
	start[0] += x;
	G_BlockLine(start, end, 0x00000ff, duration);
	G_BlockLine(start, maxs, 0x00000ff, duration);
	// bottom of box
	VectorCopy(mins, start);
	VectorCopy(mins, end);
	start[0] += x;
	G_BlockLine(start, end, 0x00000ff, duration);
	end[0] = start[0];
	end[1] += y;
	G_BlockLine(start, end, 0x00000ff, duration);
	start[1] = end[1];
	start[0] -= x;
	G_BlockLine(start, end, 0x00000ff, duration);
	G_BlockLine(start, mins, 0x00000ff, duration);
}

//#endif

//general check for performing certain attacks against others
qboolean G_CanBeEnemy(const gentity_t* self, const gentity_t* enemy)
{
	//ptrs!
	if (!self->inuse || !enemy->inuse || !self->client || !enemy->client)
		return qfalse;

	if (level.gametype < GT_TEAM)
		return qtrue;

	if (g_friendlyFire.integer)
		return qtrue;

	if (OnSameTeam(self, enemy))
		return qfalse;

	return qtrue;
}

//This function gets the attack power which is used to decide broken parries,
//knockaways, and numerous other things. It is not directly related to the
//actual amount of damage done, however. -rww
static QINLINE int g_saber_attack_power(gentity_t* ent, const qboolean attacking)
{
	assert(ent && ent->client);

	int base_level = ent->client->ps.fd.saberAnimLevel;

	if (base_level == SS_BLASTER)
	{
		base_level = SS_DESANN; // SS_BLASTER (2026-10-14): Desann's power
	}

	//Give "medium" strength for the two special stances.
	if (base_level == SS_DUAL)
	{
		base_level = 2;
	}
	else if (base_level == SS_STAFF)
	{
		base_level = 2;
	}

	if (attacking)
	{
		//the attacker gets a boost to help penetrate defense.
		//General boost up so the individual levels make a bigger difference.
		base_level *= 2;

		base_level++;

		//Get the "speed" of the swing, roughly, and add more power
		//to the attack based on it.
		if (ent->client->lastSaberStorageTime >= level.time - 50 &&
			ent->client->olderIsValid)
		{
			vec3_t v_sub = { 0 };
			int tolerance_amt = 0;

			//We want different "tolerance" levels for adding in the distance of the last swing
			//to the base power level depending on which stance we are using. Otherwise fast
			//would have more advantage than it should since the animations are all much faster.
			switch (ent->client->ps.fd.saberAnimLevel)
			{
			case SS_STRONG:
				tolerance_amt = 8;
				break;
			case SS_MEDIUM:
				tolerance_amt = 16;
				break;
			case SS_FAST:
				tolerance_amt = 24;
				break;
			default: //dual, staff, etc.
				tolerance_amt = 16;
				break;
			}

			VectorSubtract(ent->client->lastSaberBase_Always, ent->client->olderSaberBase, v_sub);
			int swing_dist = (int)VectorLength(v_sub);

			while (swing_dist > 0)
			{
				//I would like to do something more clever. But I suppose this works, at least for now.
				base_level++;
				swing_dist -= tolerance_amt;
			}
		}

#ifndef FINAL_BUILD
		if (g_saberDebugPrint.integer > 1)
		{
			Com_Printf("Client %i: ATT STR: %i\n", ent->s.number, base_level);
		}
#endif
	}

	if (ent->client->ps.brokenLimbs & 1 << BROKENLIMB_RARM || ent->client->ps.brokenLimbs & 1 <<
		BROKENLIMB_LARM)
	{
		//We're very weak when one of our arms is broken
		base_level *= 0.3;
	}

	//Cap at reasonable values now.
	if (base_level < 1)
	{
		base_level = 1;
	}
	else if (base_level > 16)
	{
		base_level = 16;
	}

	if (level.gametype == GT_POWERDUEL &&
		ent->client->sess.duelTeam == DUELTEAM_LONE)
	{
		//get more power then
		return base_level * 2;
	}
	if (attacking && level.gametype == GT_SIEGE)
	{
		//in siege, saber battles should be quicker and more biased toward the attacker
		return base_level * 3;
	}

	return base_level;
}

void WP_DeactivateSaber(gentity_t* self)
{
	// 2026-11-10 (audit): null check moved up, it came after the first use
	if (!self || !self->client)
	{
		return;
	}

	const qboolean blocking = ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;
	//Normal Blocking
	const qboolean is_holding_block_button_and_attack = ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK) != 0) ? qtrue : qfalse;
	//Active Blocking

	if (blocking || is_holding_block_button_and_attack)
	{
		return;
	}
	self->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCK);
	self->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
	self->client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
	self->client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKING);
	//keep my saber off!
	if (!self->client->ps.saberHolstered)
	{
		self->client->ps.saberHolstered = 2;

		//Doesn't matter ATM
		if (self->client->saber[0].soundOff)
		{
			G_Sound(self, CHAN_WEAPON, self->client->saber[0].soundOff);
		}

		if (self->client->saber[1].soundOff &&
			self->client->saber[1].model[0])
		{
			G_Sound(self, CHAN_WEAPON, self->client->saber[1].soundOff);
		}
	}
}

void WP_ActivateSaber(gentity_t* self)
{
	if (!self || !self->client)
	{
		return;
	}

	if (self->NPC &&
		self->client->ps.forceHandExtend == HANDEXTEND_JEDITAUNT &&
		self->client->ps.forceHandExtendTime - level.time > 200)
	{
		//if we're an NPC and in the middle of a taunt then stop it
		self->client->ps.forceHandExtend = HANDEXTEND_NONE;
		self->client->ps.forceHandExtendTime = 0;
	}
	else if (self->client->ps.fd.forceGripCripple)
	{
		//can't activate saber while being gripped
		return;
	}

	if (self->client->ps.saberHolstered == 2 && self->watertype != CONTENTS_WATER)
	{
		self->client->ps.saberHolstered = 0;
		if (self->client->saber[0].soundOn)
		{
			G_Sound(self, CHAN_WEAPON, self->client->saber[0].soundOn);
		}

		if (self->client->saber[1].soundOn)
		{
			G_Sound(self, CHAN_WEAPON, self->client->saber[1].soundOn);
		}
	}
}

#define PROPER_THROWN_VALUE 999 //Ah, well..

void WP_SaberUpdateSelf(gentity_t* ent)
{
	//  ent must exist
	if (!ent)
	{
		return; // cannot free a NULL pointer
	}

	//  check for invalid owner
	if (ent->r.ownerNum == ENTITYNUM_NONE)
	{
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}

	gentity_t* owner = &g_entities[ent->r.ownerNum];

	// validate owner
	if (!owner->inuse || !owner->client)
	{
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}

	playerState_t* ps = &owner->client->ps;

	// Saber is thrown
	if (ps->saberInFlight && owner->health > 0)
	{
		ent->genericValue5 = PROPER_THROWN_VALUE;
		ent->nextthink = level.time;
		return;
	}

	ent->genericValue5 = 0;

	// Conditions where saber should NOT block
	const qboolean saberInactive =
		ps->weapon != WP_SABER ||
		(ps->pm_flags & PMF_FOLLOW) ||
		owner->client->sess.sessionTeam == TEAM_SPECTATOR ||
		owner->client->tempSpectate >= level.time ||
		owner->health < 1 ||
		BG_SabersOff(ps) ||
		(!ps->fd.forcePowerLevel[FP_SABER_OFFENSE] && owner->s.eType != ET_NPC);

	if (saberInactive)
	{
		ent->r.contents = 0;
		ent->clipmask = 0;
	}
	else
	{
		// Debug box
		if ((d_saberInfo.integer || g_DebugSaberCombat.integer) &&
			!PM_SaberInAttack(ps->saberMove))
		{
			vec3_t dbg_mins = { 0 }, dbg_maxs = { 0 };
			VectorAdd(ent->r.currentOrigin, ent->r.mins, dbg_mins);
			VectorAdd(ent->r.currentOrigin, ent->r.maxs, dbg_maxs);
			G_DebugBlockBoxLines(dbg_mins, dbg_maxs, 10.0f / (float)sv_fps.integer * 100);
		}

		// Enable saber collision only when owner has recent blade storage
		if (ent->r.contents != CONTENTS_LIGHTSABER)
		{
			if (level.time - owner->client->lastSaberStorageTime <= 200)
			{
				ent->r.contents = CONTENTS_LIGHTSABER;
				ent->clipmask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER;
			}
		}
		else
		{
			ent->r.contents = CONTENTS_LIGHTSABER;
			ent->clipmask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER;
		}
	}

	trap->LinkEntity((sharedEntity_t*)ent);
	ent->nextthink = level.time;
}

static void WP_SaberGotHit(const gentity_t* self, gentity_t* other, trace_t* trace)
{
	const gentity_t* own = &g_entities[self->r.ownerNum];

	if (!own || !own->client)
	{
	}

	//Do something here..? Was handling projectiles here, but instead they're now handled in their own functions.
}

qboolean PM_SuperBreakLoseAnim(int anim);

#define SABER_BOX_SIZE 8.0f
#define SABER_BIG_BOX_SIZE 16.0f

static QINLINE void WP_SetSaberBoxSize(gentity_t* saberent)
{
	assert(saberent && saberent->inuse);

	gentity_t* owner = NULL;

	// Resolve owner
	const int ownerNum = saberent->r.ownerNum;
	if (ownerNum >= 0 && ownerNum < ENTITYNUM_WORLD)
	{
		gentity_t* test = &g_entities[ownerNum];
		if (test->inuse && test->client)
			owner = test;
	}

	if (!owner)
	{
#ifdef _DEBUG
		Com_Printf("^3WARNING:^7 Saber entity %d has no valid owner (ownerNum=%d)\n",
			saberent->s.number, saberent->r.ownerNum);
#endif
		return;
	}

	const qboolean dualSabers = (owner->client->saber[1].model[0] != 0);

	// Helper: zero the blocking box
#define ZERO_BOX() \
        VectorSet(saberent->r.mins, 0, 0, 0); \
        VectorSet(saberent->r.maxs, 0, 0, 0)

	// Helper: default big box
#define DEFAULT_BOX() \
        VectorSet(saberent->r.mins, -SABER_BOX_SIZE, -SABER_BOX_SIZE, -SABER_BOX_SIZE); \
        VectorSet(saberent->r.maxs,  SABER_BIG_BOX_SIZE, SABER_BIG_BOX_SIZE, SABER_BIG_BOX_SIZE)

	// Determine forced blocking blades
	qboolean alwaysBlock[MAX_SABERS][MAX_BLADES] = { qfalse };
	qboolean forceBlock = qfalse;

	if (PM_SaberInBrokenParry(owner->client->ps.saberMove) ||
		PM_SuperBreakLoseAnim(owner->client->ps.torsoAnim))
	{
		for (int s = 0; s < MAX_SABERS; s++)
		{
			if (s > 0 && !dualSabers)
				continue;

			const saberInfo_t* saber = &owner->client->saber[s];

			if (saber->saberFlags2 & SFL2_ALWAYS_BLOCK)
			{
				for (int b = 0; b < saber->numBlades; b++)
				{
					alwaysBlock[s][b] = qtrue;
					forceBlock = qtrue;
				}
			}

			if (saber->bladeStyle2Start > 0 &&
				(saber->saberFlags2 & SFL2_ALWAYS_BLOCK2))
			{
				for (int b = saber->bladeStyle2Start; b < saber->numBlades; b++)
				{
					alwaysBlock[s][b] = qtrue;
					forceBlock = qtrue;
				}
			}
		}

		if (!forceBlock)
		{
			ZERO_BOX();
			return;
		}
	}

	// Storage timeout checks
	if (level.time - owner->client->lastSaberStorageTime > 200)
	{
		DEFAULT_BOX();
		return;
	}

	if (owner->client->saber &&
		level.time - owner->client->saber[0].blade[0].storageTime > 100)
	{
		DEFAULT_BOX();
		return;
	}

	// Holster logic
	const int holstered = owner->client->ps.saberHolstered;

	if (dualSabers || owner->client->saber[0].numBlades > 1)
	{
		if (holstered > 1)
		{
			ZERO_BOX();
			return;
		}
	}
	else
	{
		if (holstered > 0)
		{
			ZERO_BOX();
			return;
		}
	}

	// Begin box expansion
	VectorCopy(saberent->r.currentOrigin, saberent->r.mins);
	VectorCopy(saberent->r.currentOrigin, saberent->r.maxs);

	for (int axis = 0; axis < 3; axis++)
	{
		for (int s = 0; s < MAX_SABERS; s++)
		{
			const saberInfo_t* saber = &owner->client->saber[s];
			if (!saber->model[0])
				break;

			if (dualSabers && holstered == 1 && s == 1)
				continue;

			for (int b = 0; b < saber->numBlades; b++)
			{
				if (b > 0 && !dualSabers && saber->numBlades > 1 && holstered == 1)
					break;

				if (forceBlock && !alwaysBlock[s][b])
					continue;

				vec3_t org = { 0 }, tip = { 0 };
				VectorCopy(saber->blade[b].muzzlePoint, org);
				VectorMA(org, saber->blade[b].lengthMax, saber->blade[b].muzzleDir, tip);

				if (org[axis] < saberent->r.mins[axis]) saberent->r.mins[axis] = org[axis];
				if (tip[axis] < saberent->r.mins[axis]) saberent->r.mins[axis] = tip[axis];

				if (org[axis] > saberent->r.maxs[axis]) saberent->r.maxs[axis] = org[axis];
				if (tip[axis] > saberent->r.maxs[axis]) saberent->r.maxs[axis] = tip[axis];
			}
		}
	}

	// Convert world-space extents to local-space extents
	VectorSubtract(saberent->r.mins, saberent->r.currentOrigin, saberent->r.mins);
	VectorSubtract(saberent->r.maxs, saberent->r.currentOrigin, saberent->r.maxs);
}

void wp_saber_init_blade_data(const gentity_t* ent)
{
	gentity_t* saberent = NULL;
	int i = 0;

	while (i < level.num_entities)
	{
		//make sure there are no other saber entities floating around that think they belong to this client.
		gentity_t* check_ent = &g_entities[i];

		if (check_ent->inuse && check_ent->neverFree &&
			check_ent->r.ownerNum == ent->s.number &&
			check_ent->classname && check_ent->classname[0] &&
			!Q_stricmp(check_ent->classname, "lightsaber"))
		{
			if (saberent)
			{
				//already have one
				check_ent->neverFree = qfalse;
				check_ent->think = G_FreeEntity;
				check_ent->nextthink = level.time;
			}
			else
			{
				//hmm.. well then, take it as my own.
				//free the bitch but don't issue a kg2 to avoid overflowing clients.
				check_ent->s.modelGhoul2 = 0;
				G_FreeEntity(check_ent);

				//now init it manually and reuse this ent slot.
				G_InitGentity(check_ent);
				saberent = check_ent;
			}
		}

		i++;
	}

	//We do not want the client to have any real knowledge of the entity whatsoever. It will only
	//ever be used on the server.
	if (!saberent)
	{
		//ok, make one then
		saberent = G_Spawn();
	}
	ent->client->ps.saberEntityNum = ent->client->saberStoredIndex = saberent->s.number;
	saberent->classname = "lightsaber";

	saberent->neverFree = qtrue; //the saber being removed would be a terrible thing.

	saberent->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	saberent->r.ownerNum = ent->s.number;

	saberent->clipmask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER;
	saberent->r.contents = CONTENTS_LIGHTSABER;

	WP_SetSaberBoxSize(saberent);

	saberent->mass = 10;

	saberent->s.eFlags |= EF_NODRAW;
	saberent->r.svFlags |= SVF_NOCLIENT;

	saberent->s.modelGhoul2 = 1;
	//should we happen to be removed (we belong to an NPC and he is removed) then
	//we want to attempt to remove our g2 instance on the client in case we had one.

	saberent->touch = WP_SaberGotHit;

	saberent->think = WP_SaberUpdateSelf;
	saberent->genericValue5 = 0;
	saberent->nextthink = level.time + 50;

	saberSpinSound = G_SoundIndex("sound/weapons/saber/saberspin.wav");
}

#define LOOK_DEFAULT_SPEED	0.15f
#define LOOK_TALKING_SPEED	0.15f

static QINLINE qboolean G_CheckLookTarget(const gentity_t* ent, vec3_t look_angles, float* looking_speed)
{
	if (ent->s.eType == ET_NPC &&
		ent->s.m_iVehicleNum &&
		ent->s.NPC_class != CLASS_VEHICLE)
	{
		//an NPC bolted to a vehicle should just look around randomly
		if (TIMER_Done(ent, "lookAround"))
		{
			ent->NPC->shootAngles[YAW] = flrand(0, 360);
			TIMER_Set(ent, "lookAround", Q_irand(500, 3000));
		}
		VectorSet(look_angles, 0, ent->NPC->shootAngles[YAW], 0);
		return qtrue;
	}
	//Now calc head angle to lookTarget, if any
	if (ent->client->renderInfo.lookTarget >= 0 && ent->client->renderInfo.lookTarget < ENTITYNUM_WORLD)
	{
		vec3_t look_dir = { 0 }, look_org = { 0 }, eye_org = { 0 };

		if (ent->client->renderInfo.lookMode == LM_ENT)
		{
			const gentity_t* look_cent = &g_entities[ent->client->renderInfo.lookTarget];
			if (look_cent)
			{
				if (look_cent != ent->enemy)
				{
					//We turn heads faster than headbob speed, but not as fast as if watching an enemy
					*looking_speed = LOOK_DEFAULT_SPEED;
				}
				if (look_cent->client)
				{
					VectorCopy(look_cent->client->renderInfo.eyePoint, look_org);
				}
				else if (look_cent->inuse && !VectorCompare(look_cent->r.currentOrigin, vec3_origin))
				{
					VectorCopy(look_cent->r.currentOrigin, look_org);
				}
				else
				{
					//at origin of world
					return qfalse;
				}
				//Look in dir of lookTarget
			}
		}
		else if (ent->client->renderInfo.lookMode == LM_INTEREST && ent->client->renderInfo.lookTarget > -1 && ent->
			client->renderInfo.lookTarget < MAX_INTEREST_POINTS)
		{
			VectorCopy(level.interestPoints[ent->client->renderInfo.lookTarget].origin, look_org);
		}
		else
		{
			return qfalse;
		}

		VectorCopy(ent->client->renderInfo.eyePoint, eye_org);

		VectorSubtract(look_org, eye_org, look_dir);

		vectoangles(look_dir, look_angles);

		for (int i = 0; i < 3; i++)
		{
			look_angles[i] = AngleNormalize180(look_angles[i]);
			ent->client->renderInfo.eyeAngles[i] = AngleNormalize180(ent->client->renderInfo.eyeAngles[i]);
		}
		AnglesSubtract(look_angles, ent->client->renderInfo.eyeAngles, look_angles);
		return qtrue;
	}

	return qfalse;
}

//rww - attempted "port" of the SP version which is completely client-side and
//uses illegal gentity access. I am trying to keep this from being too
//bandwidth-intensive.
//This is primarily droid stuff I guess, I'm going to try to handle all humanoid
//NPC stuff in with the actual player stuff if possible.
void NPC_SetBoneAngles(gentity_t* ent, const char* bone, vec3_t angles);

static QINLINE void G_G2NPCAngles(gentity_t* ent, matrix3_t legs, vec3_t angles)
{
	//===========================
	// Safety: validate pointers
	//===========================
	if (!ent)
	{
		return; // cannot operate on NULL entity
	}

	if (!ent->client)
	{
		return; // no client data → nothing to animate
	}

	//===========================
	// Only certain NPC classes use this logic
	//===========================
	const int npcClass = ent->client->NPC_class;

	if (npcClass != CLASS_PROBE &&
		npcClass != CLASS_R2D2 &&
		npcClass != CLASS_R5D2 &&
		npcClass != CLASS_ATST)
	{
		return; // other classes do not use this bone‑angle logic
	}

	//===========================
	// Local working variables
	//===========================
	vec3_t trailing_legs_angles = { 0.0f, 0.0f, 0.0f };
	vec3_t look_angles = { 0 };
	vec3_t view_angles = { 0 };

	const char* cranium_bone = "cranium";

	//===========================
	// Determine base angles
	//===========================
	if (ent->s.eType == ET_NPC &&
		ent->s.m_iVehicleNum != 0 &&
		ent->s.NPC_class != CLASS_VEHICLE)
	{
		// NPC bolted to a vehicle uses full body angles
		VectorCopy(ent->r.currentAngles, angles);
	}
	else
	{
		// Otherwise use view yaw only
		VectorCopy(ent->client->ps.viewangles, angles);
		angles[PITCH] = 0.0f;
	}

	//===========================
	// Prepare view → look angles
	//===========================
	VectorCopy(ent->client->ps.viewangles, view_angles);
	view_angles[PITCH] *= 0.5f; // droids pitch slower
	VectorCopy(view_angles, look_angles);

	//===========================
	// AT‑ST special torso pitch
	//===========================
	if (npcClass == CLASS_ATST)
	{
		// (2026-12-20, Jace: "AT ST bugging out. The head turns in the wrong way") only the body's pitch here, half the
		// view's, no yaw (as the original and SP, cg_players.cpp). Its yaw came along: the cgame draws the whole walker
		// turned to its yaw already (cg_players.c CG_G2PlayerAngles), so the cockpit was turned by the world yaw once
		// more (walking at a player at yaw 135 it looked to the side), and it could not tilt down at an enemy at its feet
		vec3_t body_pitch = { view_angles[PITCH], 0.0f, 0.0f };
		NPC_SetBoneAngles(ent, "thoracic", body_pitch);
	}

	// Droids cannot roll or pitch their head
	look_angles[PITCH] = 0.0f;
	look_angles[ROLL] = 0.0f;

	//===========================
	// AT‑ST trailing legs logic
	//===========================
	if (npcClass == CLASS_ATST)
	{
		// (2026-12-20) its legs are where the cgame draws them, at its yaw (SP's CG_ATSTLegsYaw lets them trail behind;
		// MP's cgame turns the whole walker): the head below turns relative to them, as SP's does to its legs. With yaw
		// 0 here it got the world yaw as its turn
		trailing_legs_angles[YAW] = ent->client->ps.viewangles[YAW];
		AnglesToAxis(trailing_legs_angles, legs);
	}
	else
	{
		// FIXME: original comment preserved
		// needs proper legs.yawing handling
	}

	//===========================
	// Look‑target smoothing
	//===========================
	{
		float looking_speed = 0.3f;
		const qboolean looking = (G_CheckLookTarget(ent, look_angles, &looking_speed)) ? qtrue : qfalse;

		// Droids cannot pitch or roll
		look_angles[PITCH] = 0.0f;
		look_angles[ROLL] = 0.0f;

		if (looking == qtrue)
		{
			// Keep smoothing active for 1 second after losing target
			ent->client->renderInfo.lookingDebounceTime = level.time + 1000;
		}
	}

	//===========================
	// Smooth head turning
	//===========================
	if (ent->client->renderInfo.lookingDebounceTime > level.time)
	{
		vec3_t old_look_angles = { 0 };
		VectorCopy(ent->client->renderInfo.lastHeadAngles, old_look_angles);

		// Normalize yaw
		look_angles[YAW] = AngleNormalize180(look_angles[YAW]);

		// Lerp toward new yaw
		if (VectorCompare(old_look_angles, look_angles) == qfalse)
		{
			look_angles[YAW] =
				old_look_angles[YAW] +
				(look_angles[YAW] - old_look_angles[YAW]) * 0.4f;
		}

		// Store for next frame
		VectorCopy(look_angles, ent->client->renderInfo.lastHeadAngles);
	}
	else
	{
		// No smoothing needed
		VectorCopy(look_angles, ent->client->renderInfo.lastHeadAngles);
	}

	//===========================
	// Final yaw adjustments
	//===========================
	if (npcClass == CLASS_ATST)
	{
		// AT‑ST head yaw relative to leg yaw
		VectorCopy(ent->client->ps.viewangles, look_angles);
		look_angles[PITCH] = 0.0f;
		look_angles[ROLL] = 0.0f;
		look_angles[YAW] -= trailing_legs_angles[YAW];
	}
	else
	{
		// Other droids: yaw relative to body yaw
		look_angles[PITCH] = 0.0f;
		look_angles[ROLL] = 0.0f;
		look_angles[YAW] -= ent->client->ps.viewangles[YAW];
	}

	//===========================
	// Apply final head angles
	//===========================
	NPC_SetBoneAngles(ent, cranium_bone, look_angles);
}

static QINLINE void G_G2PlayerAngles(gentity_t* ent, matrix3_t legs, vec3_t legs_angles)
{
	qboolean t_pitching = qfalse,
		t_yawing = qfalse,
		l_yawing = qfalse;
	float t_yaw_angle = ent->client->ps.viewangles[YAW],
		t_pitch_angle = 0,
		l_yaw_angle = ent->client->ps.viewangles[YAW];

	const int ci_legs = ent->client->ps.legsAnim;
	const int ci_torso = ent->client->ps.torsoAnim;

	vec3_t lerp_org = { 0 }, lerp_ang = { 0 };

	if (ent->s.eType == ET_NPC && ent->client)
	{
		//sort of hacky, but it saves a pretty big load off the server
		int i = 0;

		//If no real clients are in the same PVS then don't do any of this stuff, no one can see him anyway!
		while (i < MAX_CLIENTS)
		{
			const gentity_t* clEnt = &g_entities[i];

			if (clEnt && clEnt->inuse && clEnt->client &&
				trap->InPVS(clEnt->client->ps.origin, ent->client->ps.origin))
			{
				//this client can see him
				break;
			}

			i++;
		}

		if (i == MAX_CLIENTS)
		{
			//no one can see him, just return
			return;
		}
	}

	VectorCopy(ent->client->ps.origin, lerp_org);
	VectorCopy(ent->client->ps.viewangles, lerp_ang);

	if (BG_AnimSetIsHumanoidLike(ent->localAnimIndex))
	{
		vec3_t tur_angles = { 0 };
		//don't do these things on non-humanoids
		vec3_t look_angles = { 0 };
		const entityState_t* emplaced = NULL;

		if (ent->client->ps.hasLookTarget)
		{
			VectorSubtract(g_entities[ent->client->ps.lookTarget].r.currentOrigin, ent->client->ps.origin, look_angles);
			vectoangles(look_angles, look_angles);
			ent->client->lookTime = level.time + 1000;
		}
		else
		{
			VectorCopy(ent->client->ps.origin, look_angles);
		}
		look_angles[PITCH] = 0;

		if (ent->client->ps.emplacedIndex)
		{
			emplaced = &g_entities[ent->client->ps.emplacedIndex].s;
		}

		BG_G2PlayerAngles(ent->ghoul2, ent->client->renderInfo.motionBolt, &ent->s, level.time, lerp_org, lerp_ang,
			legs,
			legs_angles, &t_yawing, &t_pitching, &l_yawing, &t_yaw_angle, &t_pitch_angle, &l_yaw_angle,
			FRAMETIME,
			tur_angles,
			ent->modelScale, ci_legs, ci_torso, &ent->client->corrTime, look_angles,
			ent->client->lastHeadAngles,
			ent->client->lookTime, emplaced, NULL, ent->client->ps.ManualBlockingFlags, ent->localAnimIndex);

		if (ent->client->ps.heldByClient && ent->client->ps.heldByClient <= MAX_CLIENTS)
		{
			//then put our arm in this client's hand
			//is index+1 because index 0 is valid.
			const int held_by_index = ent->client->ps.heldByClient - 1;
			gentity_t* other = &g_entities[held_by_index];
			int l_hand_bolt = 0;

			if (other && other->inuse && other->client && other->ghoul2)
			{
				l_hand_bolt = trap->G2API_AddBolt(other->ghoul2, 0, "*l_hand");
			}
			else
			{
				//they left the game, perhaps?
				ent->client->ps.heldByClient = 0;
				return;
			}

			if (l_hand_bolt)
			{
				mdxaBone_t boltMatrix = { 0 };
				vec3_t bolt_org = { 0 };
				vec3_t t_angles = { 0 };

				VectorCopy(other->client->ps.viewangles, t_angles);
				t_angles[PITCH] = t_angles[ROLL] = 0;

				trap->G2API_GetBoltMatrix(other->ghoul2, 0, l_hand_bolt, &boltMatrix, t_angles,
					other->client->ps.origin,
					level.time, 0, other->modelScale);
				bolt_org[0] = boltMatrix.matrix[0][3];
				bolt_org[1] = boltMatrix.matrix[1][3];
				bolt_org[2] = boltMatrix.matrix[2][3];

				BG_IK_MoveArm(ent->ghoul2, l_hand_bolt, level.time, &ent->s, ent->client->ps.torsoAnim/*BOTH_DEAD1*/,
					bolt_org, &ent->client->ikStatus,
					ent->client->ps.origin, ent->client->ps.viewangles, ent->modelScale, 500, qfalse);
			}
		}
		else if (ent->client->ikStatus)
		{
			//make sure we aren't IKing if we don't have anyone to hold onto us.
			int l_hand_bolt = 0;

			if (ent && ent->inuse)
			{
				if (ent->client && ent->ghoul2)
				{
					l_hand_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*l_hand");
				}
				else
				{
					//This shouldn't happen, but just in case it does, we'll have a failsafe.
					ent->client->ikStatus = qfalse;
				}
			}

			if (l_hand_bolt)
			{
				BG_IK_MoveArm(ent->ghoul2, l_hand_bolt, level.time, &ent->s,
					ent->client->ps.torsoAnim/*BOTH_DEAD1*/, vec3_origin, &ent->client->ikStatus,
					ent->client->ps.origin, ent->client->ps.viewangles, ent->modelScale, 500, qtrue);
			}
		}
	}
	else if (ent->m_pVehicle && ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	{
		vec3_t look_angles = { 0 };

		VectorCopy(ent->client->ps.viewangles, legs_angles);
		legs_angles[PITCH] = 0;
		AnglesToAxis(legs_angles, legs);

		VectorCopy(ent->client->ps.viewangles, look_angles);
		look_angles[YAW] = look_angles[ROLL] = 0;
		if (BG_VehicleModern(ent->m_pVehicle) && ent->m_pVehicle->m_pPilot && ent->m_pVehicle->m_pPilot->playerState)
		{
			//(2026-12-12) g_vehicleModernControls: the head also turns toward the pilot's view, as far as lookYaw - the
			//muzzles go with it (WalkerNPC.c; the cgame turns the head it draws the same way, cg_players.c)
			look_angles[YAW] = BG_WalkerHeadYaw(ent->m_pVehicle->m_pVehicleInfo,
				ent->m_pVehicle->m_pPilot->playerState->viewangles[YAW], ent->client->ps.viewangles[YAW]);
		}

		BG_G2ATSTAngles(ent->ghoul2, level.time, look_angles);
	}
	else if (ent->NPC)
	{
		//an NPC not using a humanoid skeleton, do special angle stuff.
		if (ent->s.eType == ET_NPC &&
			ent->s.NPC_class == CLASS_VEHICLE &&
			ent->m_pVehicle &&
			ent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//fighters actually want to take pitch and roll into account for the axial angles
			VectorCopy(ent->client->ps.viewangles, legs_angles);
			AnglesToAxis(legs_angles, legs);
		}
		else
		{
			G_G2NPCAngles(ent, legs, legs_angles);
		}
	}
}

static qboolean WP_SaberAttacking(const gentity_t* self)
{
	if (PM_SaberInParry(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInDeflect(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInBounce(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInKnockaway(self->client->ps.saberMove))
	{
		return qfalse;
	}

	if (PM_SaberInAttack(self->client->ps.saberMove))
	{
		if (self->client->ps.weaponstate == WEAPON_FIRING && self->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE)
			// edit was BLOCKED_NONE
		{
			//if we're firing and not blocking, then we're attacking.
			return qtrue;
		}
	}

	if (PM_SaberInSpecial(self->client->ps.saberMove))
	{
		return qtrue;
	}

	return qfalse;
}

typedef enum
{
	LOCK_FIRST = 0,
	LOCK_TOP = LOCK_FIRST,
	LOCK_DIAG_TR,
	LOCK_DIAG_TL,
	LOCK_DIAG_BR,
	LOCK_DIAG_BL,
	LOCK_R,
	LOCK_L,
	LOCK_RANDOM,
	LOCK_KYLE_GRAB1,
	LOCK_KYLE_GRAB2,
	LOCK_KYLE_GRAB3,
	LOCK_FORCE_DRAIN
} sabersLockMode_t;

#define LOCK_IDEAL_DIST_TOP 32.0f
#define LOCK_IDEAL_DIST_CIRCLE 48.0f

static int G_SaberLockAnim(const int attacker_saber_style_in, const int defender_saber_style_in, const int top_or_side,
	const int lock_or_break_or_super_break,
	const int win_or_lose)
{
	// SS_BLASTER (2026-10-14): saberlocks use the dual saber lock anims (BOTH_LK_DL_*)
	const int attacker_saber_style = attacker_saber_style_in == SS_BLASTER ? SS_DUAL : attacker_saber_style_in;
	const int defender_saber_style = defender_saber_style_in == SS_BLASTER ? SS_DUAL : defender_saber_style_in;
	int base_anim = -1;
	if (lock_or_break_or_super_break == SABER_LOCK_LOCK)
	{
		//special case: if we're using the same style and locking
		if (attacker_saber_style == defender_saber_style
			|| attacker_saber_style >= SS_FAST && attacker_saber_style <= SS_TAVION && defender_saber_style >= SS_FAST
			&&
			defender_saber_style <= SS_TAVION)
		{
			//using same style
			if (win_or_lose == SABER_LOCK_LOSE)
			{
				//you want the defender's stance...
				switch (defender_saber_style)
				{
				case SS_DUAL:
					if (top_or_side == SABER_LOCK_TOP)
					{
						base_anim = BOTH_LK_DL_DL_T_L_2;
					}
					else
					{
						base_anim = BOTH_LK_DL_DL_S_L_2;
					}
					break;
				case SS_STAFF:
					if (top_or_side == SABER_LOCK_TOP)
					{
						base_anim = BOTH_LK_ST_ST_T_L_2;
					}
					else
					{
						base_anim = BOTH_LK_ST_ST_S_L_2;
					}
					break;
				default:
					if (top_or_side == SABER_LOCK_TOP)
					{
						base_anim = BOTH_LK_S_S_T_L_2;
					}
					else
					{
						base_anim = BOTH_LK_S_S_S_L_2;
					}
					break;
				}
			}
		}
	}
	if (base_anim == -1)
	{
		switch (attacker_saber_style)
		{
		case SS_DUAL:
			switch (defender_saber_style)
			{
			case SS_DUAL:
				base_anim = BOTH_LK_DL_DL_S_B_1_L;
				break;
			case SS_STAFF:
				base_anim = BOTH_LK_DL_ST_S_B_1_L;
				break;
			default: //single
				base_anim = BOTH_LK_DL_S_S_B_1_L;
				break;
			}
			break;
		case SS_STAFF:
			switch (defender_saber_style)
			{
			case SS_DUAL:
				base_anim = BOTH_LK_ST_DL_S_B_1_L;
				break;
			case SS_STAFF:
				base_anim = BOTH_LK_ST_ST_S_B_1_L;
				break;
			default: //single
				base_anim = BOTH_LK_ST_S_S_B_1_L;
				break;
			}
			break;
		default: //single
			switch (defender_saber_style)
			{
			case SS_DUAL:
				base_anim = BOTH_LK_S_DL_S_B_1_L;
				break;
			case SS_STAFF:
				base_anim = BOTH_LK_S_ST_S_B_1_L;
				break;
			default: //single
				base_anim = BOTH_LK_S_S_S_B_1_L;
				break;
			}
			break;
		}
		//side lock or top lock?
		if (top_or_side == SABER_LOCK_TOP)
		{
			base_anim += 5;
		}
		//lock, break or superbreak?
		if (lock_or_break_or_super_break == SABER_LOCK_LOCK)
		{
			base_anim += 2;
		}
		else
		{
			//a break or superbreak
			if (lock_or_break_or_super_break == SABER_LOCK_SUPER_BREAK)
			{
				base_anim += 3;
			}
			//winner or loser?
			if (win_or_lose == SABER_LOCK_WIN)
			{
				base_anim += 1;
			}
		}
	}
	return base_anim;
}

extern qboolean BG_CheckIncrementLockAnim(int anim, int win_or_lose); //bg_saber.c
#define LOCK_IDEAL_DIST_JKA 46.0f//all of the new saberlocks are 46.08 from each other because Richard Lico is da MAN

static QINLINE qboolean WP_SabersCheckLock2(gentity_t* attacker, gentity_t* defender, sabersLockMode_t lockMode)
{
	int attAnim = 0, defAnim = 0;
	float attStart = 0.5f, defStart = 0.5f;
	float ideal_dist = 48.0f;
	vec3_t att_angles = { 0, 0, 0 };
	vec3_t def_dir = { 0, 0, 0 };
	vec3_t def_angles = { 0, 0, 0 };
	vec3_t new_org = { 0, 0, 0 };
	vec3_t att_dir = { 0, 0, 0 };
	float diff = 0;
	trace_t trace = { 0 };

	//MATCH ANIMS

	if (lockMode == LOCK_KYLE_GRAB1
		|| lockMode == LOCK_KYLE_GRAB2
		|| lockMode == LOCK_KYLE_GRAB3)
	{
		float num_spins = 1.0f;
		ideal_dist = 46.0f; //42.0f;
		attStart = defStart = 0.0f;

		switch (lockMode)
		{
		default:
		case LOCK_KYLE_GRAB1:
			attAnim = BOTH_KYLE_PA_1;
			defAnim = BOTH_PLAYER_PA_1;
			num_spins = 2.0f;
			break;
		case LOCK_KYLE_GRAB2:
			attAnim = BOTH_KYLE_PA_3;
			defAnim = BOTH_PLAYER_PA_3;
			num_spins = 1.0f;
			break;
		case LOCK_KYLE_GRAB3:
			attAnim = BOTH_KYLE_PA_2;
			defAnim = BOTH_PLAYER_PA_2;
			num_spins = 3.0f;
			break;
		}
	}
	else if (lockMode == LOCK_FORCE_DRAIN)
	{
		ideal_dist = 46.0f; //42.0f;
		attStart = defStart = 0.0f;

		attAnim = BOTH_FORCE_DRAIN_GRAB_START;
		defAnim = BOTH_FORCE_DRAIN_GRABBED;
	}
	else
	{
		const int index_start = Q_irand(1, 5);

		if (lockMode == LOCK_RANDOM)
		{
			lockMode = (sabersLockMode_t)Q_irand(LOCK_FIRST, LOCK_RANDOM - 1);
		}
		if (attacker->client->ps.fd.saberAnimLevel >= SS_FAST
			&& attacker->client->ps.fd.saberAnimLevel <= SS_TAVION
			&& defender->client->ps.fd.saberAnimLevel >= SS_FAST
			&& defender->client->ps.fd.saberAnimLevel <= SS_TAVION)
		{
			switch (lockMode)
			{
			case LOCK_TOP:
				attAnim = BOTH_BF2LOCK;
				defAnim = BOTH_BF1LOCK;
				attStart = defStart = 0.5f;
				ideal_dist = LOCK_IDEAL_DIST_TOP;
				break;
			case LOCK_DIAG_TR:
				attAnim = BOTH_CCWCIRCLELOCK;
				defAnim = BOTH_CWCIRCLELOCK;
				attStart = defStart = 0.5f;
				ideal_dist = LOCK_IDEAL_DIST_CIRCLE;
				break;
			case LOCK_DIAG_TL:
				attAnim = BOTH_CWCIRCLELOCK;
				defAnim = BOTH_CCWCIRCLELOCK;
				attStart = defStart = 0.5f;
				ideal_dist = LOCK_IDEAL_DIST_CIRCLE;
				break;
			case LOCK_DIAG_BR:
				attAnim = BOTH_CWCIRCLELOCK;
				defAnim = BOTH_CCWCIRCLELOCK;
				attStart = defStart = 0.15f;
				ideal_dist = LOCK_IDEAL_DIST_CIRCLE;
				break;
			case LOCK_DIAG_BL:
				attAnim = BOTH_CCWCIRCLELOCK;
				defAnim = BOTH_CWCIRCLELOCK;
				attStart = defStart = 0.15f;
				ideal_dist = LOCK_IDEAL_DIST_CIRCLE;
				break;
			case LOCK_R:
				attAnim = BOTH_CCWCIRCLELOCK;
				defAnim = BOTH_CWCIRCLELOCK;
				attStart = defStart = 0.25f;
				ideal_dist = LOCK_IDEAL_DIST_CIRCLE;
				break;
			case LOCK_L:
				attAnim = BOTH_CWCIRCLELOCK;
				defAnim = BOTH_CCWCIRCLELOCK;
				attStart = defStart = 0.25f;
				ideal_dist = LOCK_IDEAL_DIST_CIRCLE;
				break;
			default:
				return qfalse;
				break;
			}
			G_Sound(attacker, CHAN_AUTO, G_SoundIndex(va("sound/weapons/saber/saber_locking_start%d.mp3", index_start)));
		}
		else
		{
			//use the new system
			ideal_dist = LOCK_IDEAL_DIST_JKA;
			//all of the new saberlocks are 46.08 from each other because Richard Lico is da MAN
			if (lockMode == LOCK_TOP)
			{
				//top lock
				attAnim = G_SaberLockAnim(attacker->client->ps.fd.saberAnimLevel,
					defender->client->ps.fd.saberAnimLevel, SABER_LOCK_TOP, SABER_LOCK_LOCK,
					SABER_LOCK_WIN);
				defAnim = G_SaberLockAnim(defender->client->ps.fd.saberAnimLevel,
					attacker->client->ps.fd.saberAnimLevel, SABER_LOCK_TOP, SABER_LOCK_LOCK,
					SABER_LOCK_LOSE);
				attStart = defStart = 0.5f;
			}
			else
			{
				//side lock
				switch (lockMode)
				{
				case LOCK_DIAG_TR:
					attAnim = G_SaberLockAnim(attacker->client->ps.fd.saberAnimLevel,
						defender->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_WIN);
					defAnim = G_SaberLockAnim(defender->client->ps.fd.saberAnimLevel,
						attacker->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_LOSE);
					attStart = defStart = 0.5f;
					break;
				case LOCK_DIAG_TL:
					attAnim = G_SaberLockAnim(attacker->client->ps.fd.saberAnimLevel,
						defender->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_LOSE);
					defAnim = G_SaberLockAnim(defender->client->ps.fd.saberAnimLevel,
						attacker->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_WIN);
					attStart = defStart = 0.5f;
					break;
				case LOCK_DIAG_BR:
					attAnim = G_SaberLockAnim(attacker->client->ps.fd.saberAnimLevel,
						defender->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_WIN);
					defAnim = G_SaberLockAnim(defender->client->ps.fd.saberAnimLevel,
						attacker->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_LOSE);
					if (BG_CheckIncrementLockAnim(attAnim, SABER_LOCK_WIN))
					{
						attStart = 0.85f; //move to end of anim
					}
					else
					{
						attStart = 0.15f; //start at beginning of anim
					}
					if (BG_CheckIncrementLockAnim(defAnim, SABER_LOCK_LOSE))
					{
						defStart = 0.85f; //start at end of anim
					}
					else
					{
						defStart = 0.15f; //start at beginning of anim
					}
					break;
				case LOCK_DIAG_BL:
					attAnim = G_SaberLockAnim(attacker->client->ps.fd.saberAnimLevel,
						defender->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_LOSE);
					defAnim = G_SaberLockAnim(defender->client->ps.fd.saberAnimLevel,
						attacker->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_WIN);
					if (BG_CheckIncrementLockAnim(attAnim, SABER_LOCK_WIN))
					{
						attStart = 0.85f; //move to end of anim
					}
					else
					{
						attStart = 0.15f; //start at beginning of anim
					}
					if (BG_CheckIncrementLockAnim(defAnim, SABER_LOCK_LOSE))
					{
						defStart = 0.85f; //start at end of anim
					}
					else
					{
						defStart = 0.15f; //start at beginning of anim
					}
					break;
				case LOCK_R:
					attAnim = G_SaberLockAnim(attacker->client->ps.fd.saberAnimLevel,
						defender->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_LOSE);
					defAnim = G_SaberLockAnim(defender->client->ps.fd.saberAnimLevel,
						attacker->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_WIN);
					if (BG_CheckIncrementLockAnim(attAnim, SABER_LOCK_WIN))
					{
						attStart = 0.75f; //move to end of anim
					}
					else
					{
						attStart = 0.25f; //start at beginning of anim
					}
					if (BG_CheckIncrementLockAnim(defAnim, SABER_LOCK_LOSE))
					{
						defStart = 0.75f; //start at end of anim
					}
					else
					{
						defStart = 0.25f; //start at beginning of anim
					}
					break;
				case LOCK_L:
					attAnim = G_SaberLockAnim(attacker->client->ps.fd.saberAnimLevel,
						defender->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_WIN);
					defAnim = G_SaberLockAnim(defender->client->ps.fd.saberAnimLevel,
						attacker->client->ps.fd.saberAnimLevel, SABER_LOCK_SIDE,
						SABER_LOCK_LOCK,
						SABER_LOCK_LOSE);
					//attacker starts with advantage
					if (BG_CheckIncrementLockAnim(attAnim, SABER_LOCK_WIN))
					{
						attStart = 0.75f; //move to end of anim
					}
					else
					{
						attStart = 0.25f; //start at beginning of anim
					}
					if (BG_CheckIncrementLockAnim(defAnim, SABER_LOCK_LOSE))
					{
						defStart = 0.75f; //start at end of anim
					}
					else
					{
						defStart = 0.25f; //start at beginning of anim
					}
					break;
				default:
					return qfalse;
				}
			}
			G_Sound(attacker, CHAN_AUTO, G_SoundIndex(va("sound/weapons/saber/saber_locking_start%d.mp3", index_start)));
		}
	}

	G_SetAnim(attacker, NULL, SETANIM_BOTH, attAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

	attacker->client->ps.saberLockFrame = bgAllAnims[attacker->localAnimIndex].anims[attAnim].firstFrame + bgAllAnims[attacker->localAnimIndex].anims[attAnim].numFrames * attStart;

	G_SetAnim(defender, NULL, SETANIM_BOTH, defAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

	defender->client->ps.saberLockFrame = bgAllAnims[defender->localAnimIndex].anims[defAnim].firstFrame + bgAllAnims[defender->localAnimIndex].anims[defAnim].numFrames * defStart;

	attacker->client->ps.saberLockHits = 0;
	defender->client->ps.saberLockHits = 0;

	attacker->client->ps.saberLockAdvance = qfalse;
	defender->client->ps.saberLockAdvance = qfalse;

	VectorClear(attacker->client->ps.velocity);
	VectorClear(defender->client->ps.velocity);
	attacker->client->ps.saberLockTime = defender->client->ps.saberLockTime = level.time + 10000;
	attacker->client->ps.saberLockEnemy = defender->s.number;
	defender->client->ps.saberLockEnemy = attacker->s.number;
	attacker->client->ps.weaponTime = defender->client->ps.weaponTime = Q_irand(1000, 3000);
	//delay 1 to 3 seconds before pushing
	attacker->client->ps.userInt3 &= ~(1 << FLAG_ATTACKFAKE);
	defender->client->ps.userInt3 &= ~(1 << FLAG_ATTACKFAKE);

	VectorSubtract(defender->r.currentOrigin, attacker->r.currentOrigin, def_dir);
	VectorCopy(attacker->client->ps.viewangles, att_angles);
	att_angles[YAW] = vectoyaw(def_dir);
	SetClientViewAngle(attacker, att_angles);
	def_angles[PITCH] = att_angles[PITCH] * -1;
	def_angles[YAW] = AngleNormalize180(att_angles[YAW] + 180);
	def_angles[ROLL] = 0;
	SetClientViewAngle(defender, def_angles);

	//MATCH POSITIONS
	diff = VectorNormalize(def_dir) - ideal_dist; //diff will be the total error in dist
	//try to move attacker half the diff towards the defender
	VectorMA(attacker->r.currentOrigin, diff * 0.5f, def_dir, new_org);

	trap->Trace(&trace, attacker->r.currentOrigin, attacker->r.mins, attacker->r.maxs, new_org, attacker->s.number,
		attacker->clipmask, qfalse, 0, 0);
	if (!trace.startsolid && !trace.allsolid)
	{
		G_SetOrigin(attacker, trace.endpos);
		if (attacker->client)
		{
			VectorCopy(trace.endpos, attacker->client->ps.origin);
		}
		trap->LinkEntity((sharedEntity_t*)attacker);
	}
	//now get the defender's dist and do it for him too
	VectorSubtract(attacker->r.currentOrigin, defender->r.currentOrigin, att_dir);
	diff = VectorNormalize(att_dir) - ideal_dist; //diff will be the total error in dist
	//try to move defender all of the remaining diff towards the attacker
	VectorMA(defender->r.currentOrigin, diff, att_dir, new_org);
	trap->Trace(&trace, defender->r.currentOrigin, defender->r.mins, defender->r.maxs, new_org, defender->s.number,
		defender->clipmask, qfalse, 0, 0);
	if (!trace.startsolid && !trace.allsolid)
	{
		if (defender->client)
		{
			VectorCopy(trace.endpos, defender->client->ps.origin);
		}
		G_SetOrigin(defender, trace.endpos);
		trap->LinkEntity((sharedEntity_t*)defender);
	}

	//DONE!
	return qtrue;
}

extern saberMoveData_t saberMoveData[LS_MOVE_MAX];

qboolean WP_SabersCheckLock(gentity_t* ent1, gentity_t* ent2)
{
	int lock_quad = 0;

	if (g_debugSaberLocks.integer)
	{
		WP_SabersCheckLock2(ent1, ent2, LOCK_RANDOM);
		return qtrue;
	}

	if (!g_saberLocking.integer)
	{
		return qfalse;
	}

	if (!ent1->client || !ent2->client)
	{
		return qfalse;
	}

	if (ent1->client->ps.weapon != WP_SABER || ent2->client->ps.weapon != WP_SABER
		|| ent1->client->ps.saberHolstered == 2 || ent2->client->ps.saberHolstered == 2)
	{
		//both need a lit saber in hand. A bot with a gun (or fists) still has its saber entity, and a saber that hit it
		//and was "blocked" by it could pull it into a saberlock.
		return qfalse;
	}

	if (ent1->s.eType == ET_NPC ||
		ent2->s.eType == ET_NPC)
	{
		//if either ents is NPC, then never let an NPC lock with someone on the same playerTeam
		if (ent1->client->playerTeam == ent2->client->playerTeam)
		{
			return qfalse;
		}
	}

	if (!ent1->client->ps.saberEntityNum ||
		!ent2->client->ps.saberEntityNum ||
		ent1->client->ps.saberInFlight ||
		ent2->client->ps.saberInFlight)
	{
		//can't get in lock if one of them has had the saber knocked out of his hand
		return qfalse;
	}

	if (fabs(ent1->r.currentOrigin[2] - ent2->r.currentOrigin[2]) > 16)
	{
		return qfalse;
	}

	if (ent1->client->ps.groundEntityNum == ENTITYNUM_NONE ||
		ent2->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	const float dist = DistanceSquared(ent1->r.currentOrigin, ent2->r.currentOrigin);

	if (dist < 64 || dist > 6400)
	{
		//between 8 and 80 from each other
		return qfalse;
	}

	if (PM_InSpecialJump(ent1->client->ps.legsAnim))
	{
		return qfalse;
	}
	if (PM_InSpecialJump(ent2->client->ps.legsAnim))
	{
		return qfalse;
	}

	if (BG_InRoll(&ent1->client->ps, ent1->client->ps.legsAnim))
	{
		return qfalse;
	}
	if (BG_InRoll(&ent2->client->ps, ent2->client->ps.legsAnim))
	{
		return qfalse;
	}

	if (ent1->client->ps.forceHandExtend != HANDEXTEND_NONE ||
		ent2->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		return qfalse;
	}

	if (ent1->client->ps.pm_flags & PMF_DUCKED ||
		ent2->client->ps.pm_flags & PMF_DUCKED)
	{
		return qfalse;
	}

	if (ent1->client->saber[0].saberFlags & SFL_NOT_LOCKABLE
		|| ent2->client->saber[0].saberFlags & SFL_NOT_LOCKABLE)
	{
		return qfalse;
	}
	if (ent1->client->saber[1].model
		&& ent1->client->saber[1].model[0]
		&& !ent1->client->ps.saberHolstered
		&& ent1->client->saber[1].saberFlags & SFL_NOT_LOCKABLE)
	{
		return qfalse;
	}
	if (ent2->client->saber[1].model
		&& ent2->client->saber[1].model[0]
		&& !ent2->client->ps.saberHolstered
		&& ent2->client->saber[1].saberFlags & SFL_NOT_LOCKABLE)
	{
		return qfalse;
	}

	//don't allow saberlocks while a player is in a slow bounce.  This was allowing players to spam attack fakes/saberlocks
	//and never let their opponent get out of a slow bounce.
	if (PM_InSlowBounce(&ent1->client->ps) || PM_InSlowBounce(&ent2->client->ps))
	{
		return qfalse;
	}

	if (!InFront(ent1->client->ps.origin, ent2->client->ps.origin, ent2->client->ps.viewangles, 0.4f))
	{
		return qfalse;
	}
	if (!InFront(ent2->client->ps.origin, ent1->client->ps.origin, ent1->client->ps.viewangles, 0.4f))
	{
		return qfalse;
	}

	if (PM_SaberInParry(ent1->client->ps.saberMove))
	{
		//use the endquad of the move
		lock_quad = saberMoveData[ent1->client->ps.saberMove].endQuad;
	}
	else
	{
		//use the startquad of the move
		lock_quad = saberMoveData[ent1->client->ps.saberMove].startQuad;
	}

	switch (lock_quad)
	{
	case Q_BR:
		return WP_SabersCheckLock2(ent1, ent2, LOCK_DIAG_BR);
	case Q_R:
		return WP_SabersCheckLock2(ent1, ent2, LOCK_R);
	case Q_TR:
		return WP_SabersCheckLock2(ent1, ent2, LOCK_DIAG_TR);
	case Q_T:
		return WP_SabersCheckLock2(ent1, ent2, LOCK_TOP);
	case Q_TL:
		return WP_SabersCheckLock2(ent1, ent2, LOCK_DIAG_TL);
	case Q_L:
		return WP_SabersCheckLock2(ent1, ent2, LOCK_L);
	case Q_BL:
		return WP_SabersCheckLock2(ent1, ent2, LOCK_DIAG_BL);
	case Q_B:
		return WP_SabersCheckLock2(ent1, ent2, LOCK_TOP);
	default:
		//this shouldn't happen.  just wing it
		return qfalse;
	}
}

extern qboolean g_standard_humanoid(gentity_t* self);

static void G_SaberBounce(const gentity_t* attacker, gentity_t* victim)
{
	if (victim->health <= 20)
	{
		return;
	}

	if (PM_SaberInnonblockableAttack(attacker->client->ps.torsoAnim))
	{
		return;
	}

	if (attacker->client->ps.saberFatigueChainCount < MISHAPLEVEL_HUDFLASH)
	{
		return;
	}

	if (!g_standard_humanoid(victim))
	{
		return;
	}

	if (attacker->r.svFlags & SVF_BOT)
	{
		return;
	}

	if (attacker->client->ps.saberBlocked == BLOCKED_NONE)
	{
		if (!PM_SaberInSpecialAttack(attacker->client->ps.torsoAnim))
		{
			if (WP_SaberAttacking(attacker))
			{
				// Saber is in attack, use bounce for this attack.
				attacker->client->ps.saberMove = PM_SaberBounceForAttack(attacker->client->ps.saberMove);
				attacker->client->ps.saberBlocked = BLOCKED_BOUNCE_MOVE;
			}
			else
			{
				// Saber is in defense, use defensive bounce.
				attacker->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
			}
		}
	}
}

extern int pm_saber_deflection_for_quad(int quad);

extern stringID_table_t animTable[MAX_ANIMATIONS + 1];

#define SABER_NO_DAMAGE 0
#define SABER_BLOCKING_DAMAGE 0.5
#define SABER_NONATTACK_DAMAGE 1
#define SABER_TRANSITION_DAMAGE 2

static float calc_trace_fraction(vec3_t start, vec3_t end, vec3_t endpos)
{
	const float fulldist = VectorDistance(start, end);
	const float dist = VectorDistance(start, endpos);

	if (fulldist > 0)
	{
		if (dist > 0)
		{
			return dist / fulldist;
		}
		return 0;
	}
	//I'm going to let it return 1 when the EndPos = End = Start
	return 1;
}

extern qboolean G_SaberSliceFleshAt(gentity_t* ent, int model_index, const vec3_t point); // g_combat.c

static QINLINE qboolean G_G2TraceCollide(trace_t* tr, vec3_t last_valid_start, vec3_t last_valid_end,
	vec3_t trace_mins,
	vec3_t trace_maxs)
{
	//Hit the ent with the normal trace, try the collision trace.
	G2Trace_t g2_trace = { 0 };
	int t_n = 0;
	float f_radius = 0;

	if (!d_saberGhoul2Collision.integer)
	{
		return qfalse;
	}

	if (!g_entities[tr->entityNum].inuse)
	{
		//don't do perpoly on corpses.
		return qfalse;
	}

	if (trace_mins[0] ||
		trace_mins[1] ||
		trace_mins[2] ||
		trace_maxs[0] ||
		trace_maxs[1] ||
		trace_maxs[2])
	{
		f_radius = (trace_maxs[0] - trace_mins[0]) / 2.0f;
	}

	memset(&g2_trace, 0, sizeof g2_trace);

	while (t_n < MAX_G2_COLLISIONS)
	{
		g2_trace[t_n].mEntityNum = -1;
		t_n++;
	}
	gentity_t* g2_hit = &g_entities[tr->entityNum];

	if (g2_hit && g2_hit->inuse && g2_hit->ghoul2)
	{
		vec3_t angles = { 0 };
		vec3_t g2_hit_origin = { 0 };

		angles[ROLL] = angles[PITCH] = 0;

		if (g2_hit->client)
		{
			VectorCopy(g2_hit->client->ps.origin, g2_hit_origin);
			angles[YAW] = g2_hit->client->ps.viewangles[YAW];
		}
		else
		{
			VectorCopy(g2_hit->r.currentOrigin, g2_hit_origin);
			angles[YAW] = g2_hit->r.currentAngles[YAW];
		}

		if (com_optvehtrace.integer &&
			g2_hit->s.eType == ET_NPC &&
			g2_hit->s.NPC_class == CLASS_VEHICLE &&
			g2_hit->m_pVehicle)
		{
			trap->G2API_CollisionDetectCache(g2_trace, g2_hit->ghoul2, angles, g2_hit_origin, level.time,
				g2_hit->s.number,
				last_valid_start, last_valid_end, g2_hit->modelScale, 0,
				g_g2TraceLod.integer,
				f_radius);
		}
		else
		{
			trap->G2API_CollisionDetect(g2_trace, g2_hit->ghoul2, angles, g2_hit_origin, level.time, g2_hit->s.number,
				last_valid_start, last_valid_end, g2_hit->modelScale, 0, g_g2TraceLod.integer,
				f_radius);
		}

		// DH 2026-12-03 (as SP: "ich kann nicht vorhandene Teile danach ein Lichtschwert schnitt verpassen visuell. Obwohl
		// da nichts mehr ist"): a hit on flesh the cuts of this body took away is no hit - it is only there unseen
		// (g_combat.c G_SaberSliceFleshAt; g_saberSliceGone 0 = as before). The nearest record that is flesh counts.
		int flesh_rec = 0;
		while (flesh_rec < MAX_G2_COLLISIONS && g2_trace[flesh_rec].mEntityNum == g2_hit->s.number && g2_hit->saberSliceCount > 0
			&& !G_SaberSliceFleshAt(g2_hit, g2_trace[flesh_rec].mModelindex, g2_trace[flesh_rec].mCollisionPosition))
		{
			flesh_rec++;
		}
		if (flesh_rec >= MAX_G2_COLLISIONS || g2_trace[flesh_rec].mEntityNum != g2_hit->s.number)
		{
			tr->fraction = 1.0f;
			tr->entityNum = ENTITYNUM_NONE;
			tr->startsolid = 0;
			tr->allsolid = 0;
			return qfalse;
		}
		//The ghoul2 trace result matches, so copy the collision position into the trace endpos and send it back.
		VectorCopy(g2_trace[flesh_rec].mCollisionPosition, tr->endpos);
		VectorCopy(g2_trace[flesh_rec].mCollisionNormal, tr->plane.normal);
		tr->fraction = calc_trace_fraction(last_valid_start, last_valid_end, tr->endpos);

		if (g2_hit->client)
		{
			g2_hit->client->g2LastSurfaceHit = g2_trace[flesh_rec].mSurfaceIndex;
			g2_hit->client->g2LastSurfaceTime = level.time;
			g2_hit->client->g2LastSurfaceModel = g2_trace[flesh_rec].mModelindex;
		}
		return qtrue;
	}

	return qfalse;
}

// Returns qtrue if point P lies inside triangle ABC (barycentric method)
static qboolean PointInTriangle_Barycentric(
	const vec3_t P,
	const vec3_t A,
	const vec3_t B,
	const vec3_t C)
{
	vec3_t v0 = { 0 }, v1 = { 0 }, v2 = { 0 };
	VectorSubtract(B, A, v0);
	VectorSubtract(C, A, v1);
	VectorSubtract(P, A, v2);

	float dot00 = DotProduct(v0, v0);
	float dot01 = DotProduct(v0, v1);
	float dot02 = DotProduct(v0, v2);
	float dot11 = DotProduct(v1, v1);
	float dot12 = DotProduct(v1, v2);

	float denom = dot00 * dot11 - dot01 * dot01;
	if (denom == 0.0f)
	{
		// Degenerate triangle (zero area)
		return qfalse;
	}

	float invDenom = 1.0f / denom;
	float u = (dot11 * dot02 - dot01 * dot12) * invDenom;
	float v = (dot00 * dot12 - dot01 * dot02) * invDenom;

	return (u >= 0.0f && v >= 0.0f && (u + v) <= 1.0f);
}

typedef struct saber_face_s
{
	vec3_t v1;
	vec3_t v2;
	vec3_t v3;
} saber_face_t;

// build faces around blade for collision checking -rww
static void g_build_saber_faces(
	const vec3_t base,
	const vec3_t tip,
	float radius,
	const vec3_t fwd,
	const vec3_t right,
	int* f_num,
	saber_face_t** f_list)
{
	static saber_face_t faces[12];
	int i = 0;
	const float* d1 = NULL;
	const float* d2 = NULL;
	vec3_t inv_fwd = { 0 };
	vec3_t inv_right = { 0 };

	VectorCopy(fwd, inv_fwd);
	VectorInverse(inv_fwd);
	VectorCopy(right, inv_right);
	VectorInverse(inv_right);

	while (i < 8)
	{
		if (i < 2)
		{
			// "left" surface
			d1 = fwd;
			d2 = inv_right;
		}
		else if (i < 4)
		{
			// "right" surface
			d1 = fwd;
			d2 = right;
		}
		else if (i < 6)
		{
			// "front" surface
			d1 = right;
			d2 = fwd;
		}
		else
		{
			// "back" surface
			d1 = right;
			d2 = inv_fwd;
		}

		// first triangle for this surface
		VectorMA(base, radius / 3.0f, d1, faces[i].v1);
		VectorMA(faces[i].v1, radius / 3.0f, d2, faces[i].v1);

		VectorMA(tip, radius / 3.0f, d1, faces[i].v2);
		VectorMA(faces[i].v2, radius / 3.0f, d2, faces[i].v2);

		VectorMA(tip, -radius / 3.0f, d1, faces[i].v3);
		VectorMA(faces[i].v3, radius / 3.0f, d2, faces[i].v3);

		i++;

		// second triangle for this surface
		VectorMA(tip, -radius / 3.0f, d1, faces[i].v1);
		VectorMA(faces[i].v1, radius / 3.0f, d2, faces[i].v1);

		VectorMA(base, radius / 3.0f, d1, faces[i].v2);
		VectorMA(faces[i].v2, radius / 3.0f, d2, faces[i].v2);

		VectorMA(base, -radius / 3.0f, d1, faces[i].v3);
		VectorMA(faces[i].v3, radius / 3.0f, d2, faces[i].v3);

		i++;
	}

	// top surface
	// face 1
	VectorMA(tip, radius / 3.0f, fwd, faces[i].v1);
	VectorMA(faces[i].v1, -radius / 3.0f, right, faces[i].v1);

	VectorMA(tip, radius / 3.0f, fwd, faces[i].v2);
	VectorMA(faces[i].v2, radius / 3.0f, right, faces[i].v2);

	VectorMA(tip, -radius / 3.0f, fwd, faces[i].v3);
	VectorMA(faces[i].v3, -radius / 3.0f, right, faces[i].v3);

	i++;

	// face 2
	VectorMA(tip, radius / 3.0f, fwd, faces[i].v1);
	VectorMA(faces[i].v1, radius / 3.0f, right, faces[i].v1);

	VectorMA(tip, -radius / 3.0f, fwd, faces[i].v2);
	VectorMA(faces[i].v2, -radius / 3.0f, right, faces[i].v2);

	VectorMA(tip, -radius / 3.0f, fwd, faces[i].v3);
	VectorMA(faces[i].v3, radius / 3.0f, right, faces[i].v3);

	i++;

	// bottom surface
	// face 1
	VectorMA(base, radius / 3.0f, fwd, faces[i].v1);
	VectorMA(faces[i].v1, -radius / 3.0f, right, faces[i].v1);

	VectorMA(base, radius / 3.0f, fwd, faces[i].v2);
	VectorMA(faces[i].v2, radius / 3.0f, right, faces[i].v2);

	VectorMA(base, -radius / 3.0f, fwd, faces[i].v3);
	VectorMA(faces[i].v3, -radius / 3.0f, right, faces[i].v3);

	i++;

	// face 2
	VectorMA(base, radius / 3.0f, fwd, faces[i].v1);
	VectorMA(faces[i].v1, radius / 3.0f, right, faces[i].v1);

	VectorMA(base, -radius / 3.0f, fwd, faces[i].v2);
	VectorMA(faces[i].v2, -radius / 3.0f, right, faces[i].v2);

	VectorMA(base, -radius / 3.0f, fwd, faces[i].v3);
	VectorMA(faces[i].v3, radius / 3.0f, right, faces[i].v3);

	i++;

	*f_num = i;        // always 12
	*f_list = faces;
}

// collision utility function -rww
// Builds a normalized plane equation from three points: Ax + By + Cz + D = 0
static void g_sab_col_calc_plane_eq(
	const vec3_t x,
	const vec3_t y,
	const vec3_t z,
	float* plane_eq)
{
	// Original unnormalized plane equation
	plane_eq[0] = x[1] * (y[2] - z[2]) + y[1] * (z[2] - x[2]) + z[1] * (x[2] - y[2]);
	plane_eq[1] = x[2] * (y[0] - z[0]) + y[2] * (z[0] - x[0]) + z[2] * (x[0] - y[0]);
	plane_eq[2] = x[0] * (y[1] - z[1]) + y[0] * (z[1] - x[1]) + z[0] * (x[1] - y[1]);
	plane_eq[3] = -(x[0] * (y[1] * z[2] - z[1] * y[2]) +
		y[0] * (z[1] * x[2] - x[1] * z[2]) +
		z[0] * (x[1] * y[2] - y[1] * x[2]));

	// Normalize the normal (A,B,C) and adjust D accordingly
	vec3_t n = { 0 };
	VectorSet(n, plane_eq[0], plane_eq[1], plane_eq[2]);

	float len = VectorLength(n);
	if (len > 0.0f)
	{
		float invLen = 1.0f / len;

		n[0] *= invLen;
		n[1] *= invLen;
		n[2] *= invLen;

		plane_eq[0] = n[0];
		plane_eq[1] = n[1];
		plane_eq[2] = n[2];

		// Recompute D so that the plane still passes through x
		plane_eq[3] = -DotProduct(n, x);
	}
}

// Collision utility function – returns which side of a plane a point lies on.
static int g_sab_col_point_relative_to_plane(
	const vec3_t pos,
	float* side,
	const float* plane_eq)
{
	*side = plane_eq[0] * pos[0] +
		plane_eq[1] * pos[1] +
		plane_eq[2] * pos[2] +
		plane_eq[3];

	if (*side > 0.0f)
		return 1;

	if (*side < 0.0f)
		return -1;

	return 0;
}

// Do actual collision check using generated saber "faces"
static qboolean g_saber_face_collision_check(
	int f_num,
	saber_face_t* f_list,
	const vec3_t atk_start,
	const vec3_t atk_end,
	vec3_t atk_mins,
	vec3_t atk_maxs,
	vec3_t impact_point)
{
	float side = 0.0f, side2 = 0.0f, dist = 0.0f;
	vec3_t dir = { 0 };

	// If mins/maxs are zero, give the saber a default thickness
	if (VectorCompare(atk_mins, vec3_origin) &&
		VectorCompare(atk_maxs, vec3_origin))
	{
		VectorSet(atk_mins, -1.0f, -1.0f, -1.0f);
		VectorSet(atk_maxs, 1.0f, 1.0f, 1.0f);
	}

	// Direction of the saber sweep
	VectorSubtract(atk_end, atk_start, dir);

	for (int i = 0; i < f_num; i++, f_list++)
	{
		float plane_eq[4] = { 0 };
		g_sab_col_calc_plane_eq(f_list->v1, f_list->v2, f_list->v3, plane_eq);

		int side_start = g_sab_col_point_relative_to_plane(atk_start, &side, plane_eq);
		int side_end = g_sab_col_point_relative_to_plane(atk_end, &side2, plane_eq);

		// No crossing of this face's plane
		if (side_start == side_end)
		{
			continue;
		}

		// plane_eq[0..2] is already a normalized normal
		vec3_t plane_normal = { 0 };
		VectorSet(plane_normal, plane_eq[0], plane_eq[1], plane_eq[2]);

		side2 = DotProduct(plane_normal, dir);
		if (side2 == 0.0f)
		{
			// Parallel to plane, skip
			continue;
		}

		dist = side / side2;

		vec3_t point = { 0 };
		VectorMA(atk_start, -dist, dir, point);

		// ---- Option A: conservative thickness test ----
		// 1) Center point
		if (PointInTriangle_Barycentric(point, f_list->v1, f_list->v2, f_list->v3))
		{
			VectorCopy(point, impact_point);
			return qtrue;
		}

		// 2) Point offset by atk_mins
		vec3_t p_min = { 0 };
		VectorAdd(point, atk_mins, p_min);
		if (PointInTriangle_Barycentric(p_min, f_list->v1, f_list->v2, f_list->v3))
		{
			VectorCopy(p_min, impact_point);
			return qtrue;
		}

		// 3) Point offset by atk_maxs
		vec3_t p_max = { 0 };
		VectorAdd(point, atk_maxs, p_max);
		if (PointInTriangle_Barycentric(p_max, f_list->v1, f_list->v2, f_list->v3))
		{
			VectorCopy(p_max, impact_point);
			return qtrue;
		}
	}

	return qfalse;
}

// Copies all the important data from one trace_t to another.
// Please note that this doesn't transfer ALL of the trace_t data.
static void trace_copy(const trace_t* a, trace_t* b)
{
	b->allsolid = a->allsolid;
	b->contents = a->contents;
	VectorCopy(a->endpos, b->endpos);
	b->entityNum = a->entityNum;
	b->fraction = a->fraction;
	// This is the only thing that's ever really used from the plane data.
	VectorCopy(a->plane.normal, b->plane.normal);
	b->startsolid = a->startsolid;
	b->surfaceFlags = a->surfaceFlags;
}

// Reset the trace to be "blank".
static void trace_clear(trace_t* tr, const vec3_t end)
{
	tr->fraction = 1.0f;
	VectorCopy(end, tr->endpos);
	tr->entityNum = ENTITYNUM_NONE;
}

// check for collision of 2 blades -rww
qboolean WP_SaberIsOff(const gentity_t* self, int saberNum);
qboolean WP_BladeIsOff(const gentity_t* self, int saberNum, int bladeNum);

static qboolean g_saber_collide(
	gentity_t* atk,
	gentity_t* def,
	vec3_t atk_start,
	vec3_t atk_end,
	vec3_t atk_mins,
	vec3_t atk_maxs,
	trace_t* tr)
{
	// Must have a valid defending client with sabers
	if (!def || !def->inuse || !def->client)
	{
		trace_clear(tr, atk_end);
		return qfalse;
	}

	if (def->client->ps.saberHolstered == 2)
	{
		// No sabers on.
		trace_clear(tr, atk_end);
		return qfalse;
	}

	for (int i = 0; i < MAX_SABERS; i++)
	{
		if (WP_SaberIsOff(def, i))
		{
			// Saber is off and can't be used.
			continue;
		}

		if (!def->client->saber[i].model ||
			!def->client->saber[i].model[0])
		{
			continue;
		}

		// Go through each blade on the defender's sabers
		for (int j = 0; j < def->client->saber[i].numBlades; j++)
		{
			if (WP_BladeIsOff(def, i, j))
			{
				// This particular blade is turned off.
				continue;
			}

			const bladeInfo_t* blade = &def->client->saber[i].blade[j];

			if (level.time - blade->storageTime >= 200)
			{
				// Blade data too old, skip.
				continue;
			}

			vec3_t tip = { 0 };
			vec3_t base = { 0 };
			vec3_t right = { 0 };
			vec3_t fwd = { 0 };
			vec3_t v = { 0 };

			// Recently updated: first get base and tip of blade
			VectorCopy(blade->muzzlePoint, base);
			VectorMA(base, blade->lengthMax, blade->muzzleDir, tip);

			// Now get relative angles between the points
			VectorSubtract(tip, base, v);
			vectoangles(v, v);
			AngleVectors(v, NULL, right, fwd);

			// Now build collision faces for this blade
			int           f_num = 0;
			saber_face_t* f_list = NULL;
			g_build_saber_faces(base, tip, blade->radius * 4.0f, fwd, right, &f_num, &f_list);

			if (f_num <= 0)
			{
				continue;
			}

#if 0
			if (atk && atk->inuse && atk->client && atk->s.number == 0)
			{
				int x = 0;
				saber_face_t* l = f_list;
				while (x < f_num)
				{
					G_TestLine(f_list->v1, f_list->v2, 0x0000ff, 100);
					G_TestLine(f_list->v2, f_list->v3, 0x0000ff, 100);
					G_TestLine(f_list->v3, f_list->v1, 0x0000ff, 100);

					f_list++;
					x++;
				}
				f_list = l;
			}
#endif

			if (g_saber_face_collision_check(f_num, f_list,
				atk_start, atk_end,
				atk_mins, atk_maxs,
				tr->endpos))
			{
				// Collided: determine the plane of impact for the viewlocking stuff.
				vec3_t result = { 0 };

				tr->fraction = calc_trace_fraction(atk_start, atk_end, tr->endpos);

				G_FindClosestPointOnLineSegment(base, tip, tr->endpos, result);
				VectorSubtract(tr->endpos, result, result);
				VectorCopy(result, tr->plane.normal);

				if (atk && atk->client)
				{
					atk->client->lastSaberCollided = i;
					atk->client->lastBladeCollided = j;
				}

				return qtrue;
			}
		}
	}

	trace_clear(tr, atk_end);
	return qfalse;
}

int BasicWeaponBlockCosts[MOD_MAX] =
{
	-1, //MOD_UNKNOWN,
	-1, //MOD_STUN_BATON,
	-1, //MOD_MELEE,
	20, //MOD_SABER,
	20, //MOD_BRYAR_PISTOL,
	10, //MOD_BRYAR_PISTOL_ALT,
	20, //MOD_BLASTER,
	20, //MOD_TURBLAST,
	20, //MOD_DISRUPTOR,
	20, //MOD_DISRUPTOR_SPLASH,
	20, //MOD_DISRUPTOR_SNIPER,
	20, //MOD_BOWCASTER,
	20, //MOD_REPEATER,
	20, //MOD_REPEATER_ALT,
	20, //MOD_REPEATER_ALT_SPLASH,
	20, //MOD_DEMP2,
	20, //MOD_DEMP2_ALT,
	20, //MOD_FLECHETTE,
	20, //MOD_FLECHETTE_ALT_SPLASH,
	20, //MOD_ROCKET,
	20, //MOD_ROCKET_SPLASH,
	20, //MOD_ROCKET_HOMING,
	20, //MOD_ROCKET_HOMING_SPLASH,
	20, //MOD_THERMAL,
	20, //MOD_THERMAL_SPLASH,
	20, //MOD_TRIP_MINE_SPLASH,
	20, //MOD_TIMED_MINE_SPLASH,
	20, //MOD_DET_PACK_SPLASH,
	-1, //MOD_VEHICLE,
	20, //MOD_CONC,
	20, //MOD_CONC_ALT,
	-1, //MOD_FORCE_DARK,
	20, //MOD_SENTRY,
	-1, //MOD_WATER,
	-1, //MOD_SLIME,
	-1, //MOD_LAVA,
	-1, //MOD_CRUSH,
	-1, //MOD_TELEFRAG,
	-1, //MOD_FALLING,
	-1, //MOD_SUICIDE,
	-1, //MOD_TARGET_LASER,
	-1, //MOD_TRIGGER_HURT,
	-1, //MOD_TEAM_CHANGE,
	-1, //MOD_COLLISION,
	-1, //MOD_VEH_EXPLOSION,
	20, //MOD_SEEKER,
	20, //MOD_ELECTROCUTE,
	-1, //MOD_SPECTATE,
	20, //MOD_HEADSHOT,
	20, //MOD_BODYSHOT,
	20, //MOD_FORCE_LIGHTNING,
	-1, //MOD_BURNING,
	-1, //MOD_GAS,

	//MOD_MAX
};

static int BasicSaberBlockCost(const int attackerStyle)
{
	//returns the basic saber block cost of blocking an attack from the given saber style.
	switch (attackerStyle)
	{
	case SS_DUAL:
		return 13;
	case SS_STAFF:
		return 13;
	case SS_TAVION:
		return 14;
	case SS_FAST:
		return 12;
	case SS_MEDIUM:
		return 15;
	case SS_DESANN:
	case SS_BLASTER: // SS_BLASTER (2026-10-14)
		return 16;
	case SS_STRONG:
		return 17;
	default:
		return 0;
	}
}

static qboolean IsMoving(const gentity_t* ent)
{
	if (!ent || !ent->client)
		return qfalse;

	if (ent->client->pers.cmd.upmove == 0 && ent->client->pers.cmd.forwardmove == 0 &&
		ent->client->pers.cmd.rightmove == 0)
		return qfalse;

	return qtrue;
}

int WP_SaberBlockCost(gentity_t* defender, const gentity_t* attacker, vec3_t hit_locs)
{
	// Unified block‑cost system for saber‑vs‑saber and saber‑vs‑projectile.
	float saber_block_cost = 0.0f;

	const qboolean attackerValid = (attacker && attacker->client) ? qtrue : qfalse;
	const qboolean defenderValid = (defender && defender->client) ? qtrue : qfalse;

	//===========================================================
	// Hard requirement: defender must be a valid client
	//===========================================================
	if (defenderValid == qfalse)
	{
		// No valid defender -> no meaningful block cost, avoid null deref.
		return 0;
	}

	//===========================================================
	// CASE 1: Projectile / non‑saber attacker
	//===========================================================
	if (attackerValid == qfalse || attacker->client->ps.weapon != WP_SABER)
	{
		saber_block_cost = DODGE_BOLTBLOCK;

		// Special pistol / SBD / Jawa tweaks
		if (attacker && attacker->client && attacker->activator)
		{
			const int actWpn = attacker->activator->s.weapon;

			if (actWpn == WP_BRYAR_PISTOL ||
				actWpn == WP_BRYAR_OLD)
			{
				saber_block_cost = 4.0f;
			}
		}

		// Non‑flechette shots add +2
		if (attackerValid == qtrue && attacker->client->ps.weapon != WP_FLECHETTE)
		{
			saber_block_cost += 2.0f;
		}

		//===========================================================
		// Projectile weapon‑specific logic
		//===========================================================
		if (attacker && attacker->activator)
		{
			const int actWpn = attacker->activator->s.weapon;

			// Flechette
			if (actWpn == WP_FLECHETTE)
			{
				const float distance = VectorBlockDistance(attacker->activator->r.currentOrigin,
					defender->r.currentOrigin);

				saber_block_cost = (WalkCheck(defender) == qtrue) ? 2.0f : 4.0f;

				if (defender->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] >= FORCE_LEVEL_3 &&
					defender->client->ps.saberAnimLevel != SS_MEDIUM)
				{
					saber_block_cost += 1.0f;
				}

				if (distance >= 200.0f)
				{
					saber_block_cost += 1.5f;
				}

				saber_block_cost += 1.0f;
			}
			// Bowcaster
			else if (actWpn == WP_BOWCASTER)
			{
				saber_block_cost = 3.0f;
			}
			// Disruptor
			else if (actWpn == WP_DISRUPTOR)
			{
				saber_block_cost = 10.0f;
			}
			// Tusken / DEMP2
			else if (actWpn == WP_DEMP2)
			{
				saber_block_cost = DODGE_TUSKENBLOCK * 3.0f;
			}
			// Repeater
			else if (actWpn == WP_REPEATER)
			{
				saber_block_cost = DODGE_REPEATERBLOCK;
			}
			// General projectile logic
			else if (
				actWpn == WP_BRYAR_PISTOL ||
				actWpn == WP_BRYAR_OLD ||
				actWpn == WP_EMPLACED_GUN)
			{
				const float distance = VectorBlockDistance(attacker->activator->r.currentOrigin,
					defender->r.currentOrigin);

				if (distance <= 125.0f)
				{
					saber_block_cost = DODGE_BOLTBLOCK * 3.0f;
				}
				else if (distance <= 300.0f)
				{
					saber_block_cost = DODGE_BOLTBLOCK * 2.0f;
				}
				else
				{
					saber_block_cost = DODGE_BOLTBLOCK;
				}
			}
			// Blaster rifle
			else if (actWpn == WP_BLASTER)
			{
				saber_block_cost = 2.5f;
			}
			else
			{
				saber_block_cost = DODGE_BOLTBLOCK;
			}

			// Defender attacking while blocking
			if (PM_SaberInAttack(defender->client->ps.saberMove) ||
				PM_SaberInStart(defender->client->ps.saberMove))
			{
				if (actWpn == WP_FLECHETTE)
				{
					saber_block_cost *= 1.5f;
				}
				else
				{
					saber_block_cost *= 2.0f;
				}
			}

			// Fast stance reduces cost
			if (defender->client->ps.saberAnimLevel == SS_FAST)
			{
				saber_block_cost -= 1.0f;
			}
		}

		// Defender movement / stance modifiers, applied after weapon-specific cost selection.
		if (defender->client->ps.weapon == WP_SABER)
		{
			if (defender->client->ps.fd.forcePowersActive & (1 << FP_SPEED))
			{
				saber_block_cost += 10.0f;
			}
			if (PM_RunningAnim(defender->client->ps.legsAnim))
			{
				saber_block_cost += 5.0f;
			}
			if (defender->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				saber_block_cost += 10.0f;
			}
			if (WalkCheck(defender) && IsMoving(defender))
			{
				saber_block_cost += 2.0f;
			}
		}
	}
	//===========================================================
	// CASE 2: Saber‑vs‑Saber special moves
	//===========================================================
	else if (attacker->client->ps.saberMove == LS_A_LUNGE ||
		attacker->client->ps.saberMove == LS_SPINATTACK ||
		attacker->client->ps.saberMove == LS_SPINATTACK_DUAL)
	{
		saber_block_cost = 0.75f * BasicSaberBlockCost(attacker->client->ps.saberAnimLevel);
	}
	else if (attacker->client->ps.saberMove == LS_ROLL_STAB)
	{
		saber_block_cost = 2.0f * BasicSaberBlockCost(attacker->client->ps.saberAnimLevel);
	}
	else if (attacker->client->ps.saberMove == LS_A_JUMP_T__B_)
	{
		saber_block_cost = 4.0f * BasicSaberBlockCost(attacker->client->ps.saberAnimLevel);
	}
	else if (attacker->client->ps.saberMove == LS_A_FLIP_STAB ||
		attacker->client->ps.saberMove == LS_A_FLIP_SLASH)
	{
		saber_block_cost = 2.0f * BasicSaberBlockCost(attacker->client->ps.saberAnimLevel);
	}
	//===========================================================
	// CASE 3: Normal saber swings
	//===========================================================
	else
	{
		const qboolean fakeAttack = ((attacker->client->ps.userInt3 & (1 << FLAG_ATTACKFAKE)) != 0) ? qtrue : qfalse;

		if (fakeAttack == qtrue)
		{
			if (attacker->client->ps.saberAnimLevel == SS_STRONG &&
				g_accurate_blocking(defender, attacker, hit_locs) == qfalse)
			{
				saber_block_cost = BasicSaberBlockCost(attacker->client->ps.saberAnimLevel) * 1.35f;
			}
			else
			{
				saber_block_cost = BasicSaberBlockCost(attacker->client->ps.saberAnimLevel) * 1.25f;
			}
		}
		else
		{
			saber_block_cost = BasicSaberBlockCost(attacker->client->ps.saberAnimLevel);
		}

		// Running attack bonus
		if (WalkCheck(attacker) == qfalse &&
			(defender->client->ps.userInt3 & (1 << FLAG_SLOWBOUNCE)) == 0 &&
			(defender->client->ps.userInt3 & (1 << FLAG_OLDSLOWBOUNCE)) == 0)
		{
			if (attacker->client->ps.saberAnimLevel == SS_DUAL)
			{
				saber_block_cost *= 3.0f;
			}
			else
			{
				saber_block_cost *= 1.5f;
			}
		}
	}

	//===========================================================
	// Block Cost Modifiers
	//===========================================================
	if (attackerValid == qtrue)
	{
		// Parry reduces cost
		if (g_accurate_blocking(defender, attacker, hit_locs) == qtrue)
		{
			if (defender->client->ps.saberAnimLevel == SS_FAST)
			{
				saber_block_cost /= 3.25f;
			}
			else
			{
				saber_block_cost /= 3.0f;
			}
		}

		// Attacker behind defender
		if (InFront(attacker->client->ps.origin,
			defender->client->ps.origin,
			defender->client->ps.viewangles,
			-0.7f) == qfalse)
		{
			if (defender->client->ps.saberAnimLevel == SS_STAFF)
			{
				const int defLvl = defender->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE];

				if (defLvl == FORCE_LEVEL_3)
				{
					saber_block_cost *= 1.0f;
				}
				else if (defLvl == FORCE_LEVEL_2)
				{
					saber_block_cost *= 1.50f;
				}
				else if (defLvl == FORCE_LEVEL_1)
				{
					saber_block_cost *= 1.75f;
				}
				else
				{
					saber_block_cost *= 2.0f;
				}
			}
			else
			{
				saber_block_cost *= 2.0f;
			}
		}

		// Clamp to body dodge cost
		if (saber_block_cost > BasicWeaponBlockCosts[MOD_SABER])
		{
			saber_block_cost = BasicWeaponBlockCosts[MOD_SABER];
		}
	}

	// Stumble / broken parry
	if (PM_SaberInBrokenParry(defender->client->ps.saberMove) == qtrue)
	{
		saber_block_cost *= 1.5f;
	}

	// Kicking
	if (PM_KickingAnim(defender->client->ps.legsAnim) == qtrue)
	{
		saber_block_cost *= 1.5f;
	}

	// Defender movement penalties
	if (WalkCheck(defender) == qfalse)
	{
		if (defender->NPC != NULL)
		{
			saber_block_cost *= 1.0f;
		}
		else
		{
			saber_block_cost *= 2.5f;
		}
	}

	// Airborne defender
	if (defender->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		if (defender->client->ps.saberAnimLevel == SS_DUAL)
		{
			saber_block_cost *= 0.5f;
		}
		else
		{
			saber_block_cost *= 2.0f;
		}
	}

	// Too soon after bolt block
	if (defender->client->ps.saberBlockingTime > level.time)
	{
		saber_block_cost *= 2.0f;
	}

	return (int)saber_block_cost;
}

qboolean wp_using_dual_saber_as_primary(const playerState_t* ps);

// NPC / bot block (g_saberNPCBlockBox 1, SJE SP item 287 rounds 4 + 7, MP port 2026-11-09; DH: swings stopped at an
// invisible box round the NPC, with no parry anim). An NPC parried every saber hit and a bot 80% of them the moment the
// swing touched their collision box (wider than the body), even when no parry anim could play. Now an NPC / bot that
// isn't swinging itself blocks only if it can show a parry right now; if it can't, the swing goes on to the model
// (ghoul2 collision) and hits. 0 = the old blocks.
static qboolean WP_SaberAIBlocker(const gentity_t* ent)
{
	return ent && ent->client && ((ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent)) || (ent->r.svFlags & SVF_BOT))
		? qtrue : qfalse;
}

// Can this NPC / bot play a parry anim now? The parry anim code's own checks (as SJE SP WP_SaberNPCCanShowParry).
static qboolean WP_SaberAICanShowParry(const gentity_t* ent)
{
	const playerState_t* ps = &ent->client->ps;

	if (ps->weaponstate == WEAPON_DROPPING || ps->weaponstate == WEAPON_RAISING)
	{
		return qfalse;
	}
	if (PM_SaberInAttack(ps->saberMove)
		|| PM_SaberInTransitionAny(ps->saberMove)
		|| PM_SaberInBounce(ps->saberMove)
		|| PM_SaberInBrokenParry(ps->saberMove)
		|| PM_SaberInKnockaway(ps->saberMove)
		|| PM_SuperBreakLoseAnim(ps->torsoAnim)
		|| PM_SuperBreakWinAnim(ps->torsoAnim)
		|| PM_SaberInMassiveBounce(ps->torsoAnim)
		|| PM_SaberInBashedAnim(ps->torsoAnim)
		|| PM_InRoll(ps)
		|| BG_InKnockDown(ps->legsAnim)
		|| BG_InKnockDown(ps->torsoAnim)
		|| PM_InKnockDown(ps))
	{
		return qfalse;
	}
	return ps->fd.blockPoints > BLOCKPOINTS_FAIL && ps->fd.forcePower > BLOCKPOINTS_DANGER ? qtrue : qfalse;
}

// The in-hand saber swing of atk reached self: with g_saberNPCBlockBox an NPC / bot that isn't swinging (a clash of two
// swings is handled as before) and can't show a parry doesn't block it.
static qboolean WP_SaberAINoParryShown(const gentity_t* self, const gentity_t* atk)
{
	if (!g_saberNPCBlockBox.integer || !WP_SaberAIBlocker(self) || !atk || !atk->client
		|| atk->client->ps.weapon != WP_SABER || atk->client->ps.saberInFlight)
	{
		return qfalse;
	}
	if (PM_SaberInAttack(self->client->ps.saberMove) || PM_SaberInSpecialAttack(self->client->ps.torsoAnim))
	{
		return qfalse;
	}
	if (WP_SaberAICanShowParry(self))
	{
		return qfalse;
	}
	if (g_DebugSaberCombat.integer && WP_SaberAIBlocker(self) && !(atk->r.svFlags & SVF_BOT) && atk->s.number < MAX_CLIENTS)
	{
		Com_Printf(S_COLOR_MAGENTA"%d no block: %s can't show a parry (BP %d)\n", level.time,
			self->NPC_type ? self->NPC_type : self->client->pers.netname, self->client->ps.fd.blockPoints);
	}
	return qtrue;
}

// (2026-12-23) Does the blade that strikes meet a blade of the one it strikes? SP's rule for an NPC's parry
// (WP_SaberDamageForTrace with WP_SabersIntersect and WP_SabersDistance): the two cross on their way since the last frame,
// or they are close. MP's server never sets blade[].length: lengthMax, and the check whether the blade is on.
#define SABER_EXTRAPOLATE_DIST 16.0f // (as SP)
#define SABER_SP_FRAME_MS 50
extern qboolean tri_tri_intersect(vec3_t V0, vec3_t V1, vec3_t V2, vec3_t U0, vec3_t U1, vec3_t U2);
extern float ShortestLineSegBewteen2LineSegs(vec3_t start1, vec3_t end1, vec3_t start2, vec3_t end2, vec3_t close_pnt1, vec3_t close_pnt2);

static void WP_SaberBladeSweep(const bladeInfo_t* blade, vec3_t base, vec3_t tip, vec3_t base_next, vec3_t tip_next)
{
	// the way it went in one frame of SP (sv_fps 20): MP's frames are shorter (40)
	const int frame_ms = level.time - level.previousTime;
	const float frames = frame_ms > 0 && frame_ms < SABER_SP_FRAME_MS ? (float)SABER_SP_FRAME_MS / frame_ms : 1.0f;
	vec3_t dir = { 0 }, dir_old = { 0 };

	VectorSubtract(blade->muzzlePointOld, blade->muzzlePoint, dir);
	VectorMA(blade->muzzlePoint, frames, dir, base);
	VectorNegate(dir, dir);
	VectorNormalize(dir);
	VectorMA(blade->muzzlePoint, SABER_EXTRAPOLATE_DIST, dir, base_next);

	VectorSubtract(blade->muzzleDirOld, blade->muzzleDir, dir);
	VectorMA(blade->muzzleDir, frames, dir, dir_old);
	VectorNormalize(dir_old);
	VectorMA(base, blade->lengthMax, dir_old, tip);
	VectorMA(base_next, blade->lengthMax, blade->muzzleDir, tip_next);
	VectorSubtract(tip_next, tip, dir);
	VectorNormalize(dir);
	VectorMA(tip_next, SABER_EXTRAPOLATE_DIST, dir, tip_next);
}

static qboolean WP_SaberBladesMeet(const gentity_t* atk, const int rSaberNum, const int rBladeNum, const gentity_t* def)
{
	const bladeInfo_t* a = &atk->client->saber[0].blade[0];
	const bladeInfo_t* d = &def->client->saber[0].blade[0];
	const float close_dist = g_saberRealisticCombat.integer ? 6.0f : 12.0f + g_npcspskill.integer * 4.0f;
	vec3_t base1, tip1, base_next1, tip_next1, base2, tip2, base_next2, tip_next2, point1, point2;

	VectorCopy(a->muzzlePoint, base1);
	VectorMA(base1, a->lengthMax, a->muzzleDir, tip1);
	VectorCopy(d->muzzlePoint, base2);
	VectorMA(base2, d->lengthMax, d->muzzleDir, tip2);
	if (ShortestLineSegBewteen2LineSegs(base1, tip1, base2, tip2, point1, point2) <= close_dist)
	{
		return qtrue;
	}

	WP_SaberBladeSweep(&atk->client->saber[rSaberNum].blade[rBladeNum], base1, tip1, base_next1, tip_next1);
	for (int i = 0; i < MAX_SABERS; i++)
	{
		if (!def->client->saber[i].model[0] || WP_SaberIsOff(def, i))
		{
			continue;
		}
		for (int j = 0; j < def->client->saber[i].numBlades; j++)
		{
			if (WP_BladeIsOff(def, i, j))
			{
				continue;
			}
			WP_SaberBladeSweep(&def->client->saber[i].blade[j], base2, tip2, base_next2, tip_next2);
			if (tri_tri_intersect(base1, tip1, base_next1, base2, tip2, base_next2)
				|| tri_tri_intersect(base1, tip1, base_next1, base2, tip2, tip_next2)
				|| tri_tri_intersect(base1, tip1, tip_next1, base2, tip2, base_next2)
				|| tri_tri_intersect(base1, tip1, tip_next1, base2, tip2, tip_next2))
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

int wp_saber_must_block(gentity_t* self, const gentity_t* atk, const qboolean check_b_box_block, vec3_t point, const int rSaberNum, const int rBladeNum)
{
	if (!self || !self->client || !atk)
	{
		return 0;
	}

	if (atk && atk->s.eType == ET_MISSILE &&
		(atk->s.weapon == WP_ROCKET_LAUNCHER ||
			atk->s.weapon == WP_THERMAL ||
			atk->s.weapon == WP_TRIP_MINE ||
			atk->s.weapon == WP_DET_PACK ||
			atk->methodOfDeath == MOD_REPEATER_ALT ||
			atk->methodOfDeath == MOD_CONC ||
			atk->methodOfDeath == MOD_CONC_ALT ||
			atk->methodOfDeath == MOD_FLECHETTE_ALT_SPLASH))
	{
		//can't block this stuff with a saber
		return 0;
	}

	if (self && self->client && self->client->MassiveBounceAnimTime > level.time)
	{
		return 0;
	}

	if (PM_SaberInKata(self->client->ps.saberMove))
	{
		return 0;
	}

	if (WP_SaberAINoParryShown(self, atk))
	{// g_saberNPCBlockBox: an NPC / bot blocks a swing only with a parry anim (2026-11-09)
		return 0;
	}

	// no saber in hand, nothing to block with - checked before the bots' cheat-block below, which let any bot (a
	// stormtrooper with a blaster too) block 80% of the saber hits
	if (self->client->ps.weapon != WP_SABER)
	{
		return 0;
	}
	if ((!self->client->ps.saberEntityNum || self->client->ps.saberInFlight)
		&& !wp_using_dual_saber_as_primary(&self->client->ps))
	{//our saber is dropped or in flight
		return 0;
	}

	if (!(((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)))
	{
		// NPCs never hold the block button: as SP (wp_saber_must_block), they parry any hit they can
		if (self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self))
		{
			if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim)
				|| PM_SaberInBashedAnim(self->client->ps.torsoAnim)
				|| PM_InGrappleMove(self->client->ps.torsoAnim)
				|| PM_SaberInBrokenParry(self->client->ps.saberMove)
				|| PM_KickMove(self->client->ps.saberMove)
				|| BG_FullBodyTauntAnim(self->client->ps.torsoAnim))
			{
				return 0;
			}
			// (2026-12-23) only a blow (SP: ent_attacking, and the players' check below): a blade that rests on him or swings
			// into the next blow cost him block points and made both of them bounce
			if (atk->client && atk->client->ps.weapon == WP_SABER && !atk->client->ps.saberInFlight
				&& !in_camera && !(atk->NPC && atk->NPC->behaviorState == BS_CINEMATIC) // (a scene's own sparks: scene_wanted)
				&& !PM_SaberInNonIdleDamageMove(&atk->client->ps, atk->localAnimIndex))
			{
				return 0;
			}
			// (2026-12-23) and only where the blades meet, as SP: a blow that reaches him elsewhere goes on to his body. MP
			// let him parry whatever touched his collision box, wherever his own blade was
			if (rSaberNum >= 0 && rBladeNum >= 0 && atk->client && atk->client->ps.weapon == WP_SABER
				&& !atk->client->ps.saberInFlight && self->client->ps.saberHolstered < 2 && !in_camera
				&& !WP_SaberBladesMeet(atk, rSaberNum, rBladeNum, self))
			{
				return 0;
			}
			return self->client->ps.saberHolstered < 2 ? 1 : 0;
		}
		// Bots cheat-block here
		if (self->r.svFlags & SVF_BOT)
		{// 20% chance to check blocking, 80% is blocking
			if (!Q_irand(0, 4))
			{
				return manual_saberblocking(self);
			}
			else
			{
				return 1;
			}
		}
		return 0;
	}

	if (PM_InGrappleMove(self->client->ps.torsoAnim))
	{
		//you can't block while doing a melee move.
		return 0;
	}

	if (PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		//you've been stunned from a broken parry
		return 0;
	}

	if (PM_KickMove(self->client->ps.saberMove))
	{
		return 0;
	}

	if (BG_FullBodyTauntAnim(self->client->ps.torsoAnim))
	{
		return 0;
	}

	if (self->client->ps.weapon != WP_SABER ||
		self->client->ps.weapon == WP_NONE ||
		self->client->ps.weapon == WP_MELEE) //saber not here
	{
		return 0;
	}

	if (self->client->ps.weapon == WP_SABER) //saber not here
	{
		if (!self->client->ps.saberEntityNum || self->client->ps.saberInFlight)
		{
			//our saber is currently dropped or in flight.
			if (!wp_using_dual_saber_as_primary(&self->client->ps))
			{
				//don't have a saber to block with
				return 0;
			}
		}
	}

	if (self->client->ps.weaponstate == WEAPON_RAISING)
	{
		// Bots cheat-block here
		if (self->r.svFlags & SVF_BOT)
		{// 20% chance to check blocking, 80% is blocking
			if (!Q_irand(0, 4))
			{
				return manual_saberblocking(self);
			}
			else
			{
				return 1;
			}
		}
		return 0;
	}

	if (!WalkCheck(self) &&
		(self->client->ps.fd.forcePowersActive & (1 << FP_SPEED)))
	{
		return 0;
	}

	if (PM_InKnockDown(&self->client->ps))
	{
		//can't block while knocked down or getting up from knockdown.
		return 0;
	}

	if (atk && atk->client && atk->client->ps.weapon == WP_SABER)
	{
		//player is attacking with saber
		if (!PM_SaberInNonIdleDamageMove(&atk->client->ps, atk->localAnimIndex))
		{
			// Bots cheat-block here
			if (self->r.svFlags & SVF_BOT)
			{// 20% chance to check blocking, 80% is blocking
				if (!Q_irand(0, 4))
				{
					return manual_saberblocking(self);
				}
				else
				{
					return 1;
				}
			}
			return 0;
		}

		if ((atk->client->ps.saberMove == LS_A_LUNGE ||
			atk->client->ps.saberMove == LS_SPINATTACK ||
			atk->client->ps.saberMove == LS_SPINATTACK_DUAL ||
			atk->client->ps.saberMove == LS_SPINATTACK_GRIEV ||
			atk->client->ps.saberMove == LS_GRIEVOUS_SPECIAL) &&
			(self->client->ps.userInt3 & (1 << FLAG_FATIGUED)))
		{
			//saber attacker, we can't block lunge attacks while fatigued.
			return 0;
		}

		if (PM_SuperBreakWinAnim(atk->client->ps.torsoAnim) &&
			self->client->ps.fd.blockPoints < BLOCKPOINTS_THIRTY)
		{
			//can't block super breaks when in critical fp.
			return 0;
		}

		// Can't block while running and hit from behind or mid-swing
		if (!WalkCheck(self) &&
			(!InFront(atk->client->ps.origin,
				self->client->ps.origin,
				self->client->ps.viewangles,
				-0.7f) ||
				PM_SaberInAttack(self->client->ps.saberMove) ||
				PM_SaberInStart(self->client->ps.saberMove)))
		{
			return 0;
		}
	}

	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return 0;
	}

	//check to see if we have the force to do this.
	if (self->client->ps.fd.blockPoints < WP_SaberBlockCost(self, atk, point))
	{
		// Bots cheat-block here
		if (self->r.svFlags & SVF_BOT)
		{// 20% chance to check blocking, 80% is blocking
			if (!Q_irand(0, 4))
			{
				return manual_saberblocking(self);
			}
			else
			{
				return 1;
			}
		}
		return 0;
	}

	// allow for blocking behind our backs
	if (!InFront(point, self->client->ps.origin, self->client->ps.viewangles, -0.7f))
	{
		return 1;
	}

	if (!check_b_box_block)
	{
		//don't do the additional checkBBoxBlock checks.  As such, we're safe to saber block.
		return 1;
	}

	if (atk &&
		atk->client &&
		atk->client->ps.weapon == WP_SABER &&
		PM_SuperBreakWinAnim(atk->client->ps.torsoAnim))
	{
		//never box block saberlock super break wins, it looks weird.
		return 0;
	}

	if (VectorCompare(point, vec3_origin))
	{
		//no hit position given, can't do blade movement check.
		return 0;
	}

	if (atk && atk->client && rSaberNum != -1 && rBladeNum != -1)
	{
		vec3_t saber_move_dir = { 0 };
		vec3_t dir_to_body = { 0 };
		vec3_t body_max = { 0 };
		vec3_t body_min = { 0 };
		vec3_t closest_body_point = { 0 };
		//player attacker, if they are here they're using their saber to attack.
		//Check to make sure that we only block the blade if it is moving towards the player

		//create a line seqment thru the center of the player.
		VectorCopy(self->client->ps.origin, body_min);
		VectorCopy(self->client->ps.origin, body_max);

		body_max[2] += self->r.maxs[2];
		body_min[2] -= self->r.mins[2];

		//find dirToBody
		G_FindClosestPointOnLineSegment(body_min, body_max, point, closest_body_point);

		VectorSubtract(closest_body_point, point, dir_to_body);

		//find current saber movement direction of the attacker
		VectorSubtract(atk->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint,
			atk->client->saber[rSaberNum].blade[rBladeNum].muzzlePointOld, saber_move_dir);

		if (DotProduct(dir_to_body, saber_move_dir) < 0)
		{
			//saber is moving away from defender
			return 0;
		}
	}

	return 1;
}

extern qboolean PM_InLedgeMove(int anim);

int wp_player_must_dodge(const gentity_t* self, const gentity_t* shooter)
{
	if (in_camera)
	{
		return qfalse;
	}

	if (!self || !self->client || self->health <= 0)
	{
		return qfalse;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (!(self->client->ps.fd.forcePowersKnown & 1 << FP_SABER_DEFENSE))
	{
		//doesn't have saber defense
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
		if (BG_HopAnim(self->client->ps.legsAnim) //in dodge hop
			|| BG_InRoll(&self->client->ps, self->client->ps.legsAnim)
			&& self->client->ps.userInt3 & 1 << FLAG_DODGEROLL)
		{
			//already doing a dodge
			return qtrue;
		}
		return qfalse;
	}

	if (PM_InKnockDown(&self->client->ps) ||
		(BG_InRoll(&self->client->ps, self->client->ps.legsAnim) ||
			BG_InKnockDown(self->client->ps.legsAnim)))
	{
		//can't Dodge while knocked down or getting up from knockdown.
		return qfalse;
	}

	if (self->client->ps.fd.forcePower < FATIGUE_DODGE)
	{
		//Not enough dodge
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

	if (self->client->ps.weaponTime > 0 || self->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (self->client->ps.weapon == WP_TURRET
		|| self->client->ps.weapon == WP_EMPLACED_GUN
		|| self->client->ps.weapon == WP_BRYAR_OLD)
	{
		return qfalse;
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

	if (self->NPC
		&& (self->client->NPC_class == CLASS_STORMTROOPER ||
			self->client->NPC_class == CLASS_STORMCOMMANDO ||
			self->client->NPC_class == CLASS_SWAMPTROOPER ||
			self->client->NPC_class == CLASS_CLONETROOPER ||
			self->client->NPC_class == CLASS_IMPWORKER ||
			self->client->NPC_class == CLASS_IMPERIAL ||
			self->client->NPC_class == CLASS_BATTLEDROID ||
			self->client->NPC_class == CLASS_SBD ||
			self->client->NPC_class == CLASS_SABER_DROID ||
			self->client->NPC_class == CLASS_SBD ||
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

	if (!WalkCheck(self)
		|| PM_SaberInAttack(self->client->ps.saberMove)
		|| PM_SaberInStart(self->client->ps.saberMove))
	{
		if (self->NPC)
		{
			//can't Dodge saber swings while running or in swing.
			return qtrue;
		}
		return qfalse;
	}

	if (((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
	{
		return qfalse;
	}

	return qtrue;
}

// Beam weapons use the SP rule: NPCs with a ready saber block without a block key; players must hold block.
int WP_SaberMustDisruptorBlock(gentity_t* self, const gentity_t* atk, const qboolean check_b_box_block, vec3_t point,
	const int rSaberNum, const int rBladeNum)
{
	const qboolean computer = self && self->client && ((self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self))
		|| (self->r.svFlags & SVF_BOT)) ? qtrue : qfalse;
	const qboolean saber_ready = self && self->client && self->client->ps.weapon == WP_SABER
		&& !BG_SabersOff(&self->client->ps) && !self->client->ps.saberInFlight ? qtrue : qfalse;

	if (!self || !self->client || !atk)
	{
		return 0;
	}
	if (atk->s.eType == ET_MISSILE
		&& (atk->s.weapon == WP_ROCKET_LAUNCHER || atk->s.weapon == WP_THERMAL
			|| atk->s.weapon == WP_TRIP_MINE || atk->s.weapon == WP_DET_PACK
			|| atk->methodOfDeath == MOD_CONC || atk->methodOfDeath == MOD_CONC_ALT
			|| atk->methodOfDeath == MOD_REPEATER_ALT || atk->methodOfDeath == MOD_FLECHETTE_ALT_SPLASH))
	{
		return 0;
	}
	if (!(self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)))
	{
		return computer && saber_ready ? 1 : 0;
	}
	if (PM_SaberInBrokenParry(self->client->ps.saberMove) || PM_InGrappleMove(self->client->ps.torsoAnim)
		|| PM_KickMove(self->client->ps.saberMove) || self->client->ps.weapon != WP_SABER
		|| self->client->ps.saberInFlight || PM_InKnockDown(&self->client->ps))
	{
		return 0;
	}
	if (self->client->ps.fd.blockPoints < WP_SaberBlockCost(self, atk, point))
	{
		return computer && saber_ready ? 1 : 0;
	}
	return 1;
}

int WP_SaberMustBoltBlock(gentity_t* self, const gentity_t* atk, const qboolean check_b_box_block, vec3_t point,
	const int rSaberNum, const int rBladeNum)
{
	if (!self || !self->client || !atk)
	{
		return 0;
	}

	if (atk && atk->s.eType == ET_MISSILE &&
		(atk->s.weapon == WP_ROCKET_LAUNCHER ||
			atk->s.weapon == WP_THERMAL ||
			atk->s.weapon == WP_TRIP_MINE ||
			atk->s.weapon == WP_DET_PACK ||
			atk->methodOfDeath == MOD_REPEATER_ALT ||
			atk->methodOfDeath == MOD_CONC ||
			atk->methodOfDeath == MOD_CONC_ALT ||
			atk->methodOfDeath == MOD_FLECHETTE_ALT_SPLASH))
	{
		//can't block this stuff with a saber
		return 0;
	}

	if (self && self->client && self->client->MassiveBounceAnimTime > level.time)
	{
		return 0;
	}

	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return 0;
	}

	if (!(((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)))
	{
		// bots and NPCs block bolts without the block button (as SP), but like a player they have to stand, not run in
		// force speed, face the bolt and have the block points for it (checked below). Bots returned 1 here for every
		// bolt - from behind, knocked down, in force speed - and NPCs never blocked a bolt that hit the body.
		if (!((self->r.svFlags & SVF_BOT) || self->s.number >= MAX_CLIENTS)
			|| self->client->ps.weapon != WP_SABER || BG_SabersOff(&self->client->ps) || self->client->ps.saberInFlight)
		{
			return 0;
		}
	}

	if (PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		//you've been stunned from a broken parry
		return 0;
	}

	if (PM_InGrappleMove(self->client->ps.torsoAnim))
	{
		//you can't block while doing a melee move.
		return 0;
	}

	if (PM_KickMove(self->client->ps.saberMove))
	{
		return 0;
	}

	if (self->client->ps.weapon != WP_SABER
		|| self->client->ps.weapon == WP_NONE
		|| self->client->ps.weapon == WP_MELEE) //saber not here
	{
		return 0;
	}

	if (self->client->ps.weapon == WP_SABER && self->client->ps.saberInFlight) //saber not here
	{
		//our saber is currently dropped or in flight.
		return 0;
	}

	if (self->client->ps.weaponstate == WEAPON_RAISING)
	{
		return 0; // (bots too: they blocked here regardless)
	}

	if (!WalkCheck(self) && self->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
	{
		//can't block while running in force speed.
		return 0;
	}

	if (PM_InKnockDown(&self->client->ps))
	{
		//can't block while knocked down or getting up from knockdown.
		return 0;
	}

	if (atk->s.eType == ET_MISSILE)
	{
		// Jedi cannot block shots from behind (the cone of a bolt that hits the blade, as SP). A bolt hitting the body
		// was blocked from any direction.
		// (2026-12-04, as SP) where the bolt COMES FROM, not where it is: hitting him it is on his body, and a bolt from
		// straight ahead that struck his shoulder or side lay off his centre to the side - out of the cone, not blocked.
		// The point 64 units back along its flight (from his centre)
		vec3_t bolt_org = { 0 }, bolt_dir = { 0 };
		VectorCopy(atk->s.pos.trDelta, bolt_dir);
		if (VectorNormalize(bolt_dir) > 0.0f)
		{
			VectorMA(self->r.currentOrigin, -64.0f, bolt_dir, bolt_org);
		}
		else
		{
			VectorCopy(atk->r.currentOrigin, bolt_org);
		}
		if (!InFront(bolt_org, self->r.currentOrigin, self->client->ps.viewangles, SABER_REFLECT_MISSILE_CONE))
		{
			return 0;
		}
	}

	if (atk && atk->client && atk->client->ps.weapon == WP_SABER)
	{
		//player is attacking with saber
		if (!PM_SaberInNonIdleDamageMove(&atk->client->ps, atk->localAnimIndex))
		{
			//saber attacker isn't in a real damaging move
			if (self->r.svFlags & SVF_BOT)
			{
				//bots just randomly parry to make up for them not intelligently parrying.
				if (self->client->ps.weapon == WP_SABER && !BG_SabersOff(&self->client->ps) && !self->client->ps.
					saberInFlight)
				{
					return 1;
				}
				return 0;
			}
			return 0;
		}

		if ((atk->client->ps.saberMove == LS_A_LUNGE
			|| atk->client->ps.saberMove == LS_SPINATTACK
			|| atk->client->ps.saberMove == LS_SPINATTACK_DUAL
			|| atk->client->ps.saberMove == LS_SPINATTACK_GRIEV
			|| atk->client->ps.saberMove == LS_GRIEVOUS_SPECIAL)
			&& self->client->ps.userInt3 & 1 << FLAG_FATIGUED)
		{
			//saber attacker, we can't block lunge attacks while fatigued.
			return 0;
		}

		if (PM_SuperBreakWinAnim(atk->client->ps.torsoAnim) && self->client->ps.fd.blockPoints < BLOCKPOINTS_THIRTY)
		{
			//can't block super breaks when in critical fp.
			return 0;
		}

		if (!WalkCheck(self)
			&& (!InFront(atk->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, -0.7f)
				|| PM_SaberInAttack(self->client->ps.saberMove)
				|| PM_SaberInStart(self->client->ps.saberMove)))
		{
			//can't block saber swings while running and hit from behind or in swing.
			if (self->r.svFlags & SVF_BOT)
			{
				//bots just randomly parry to make up for them not intelligently parrying.
				if (self->client->ps.weapon == WP_SABER && !BG_SabersOff(&self->client->ps) && !self->client->ps.
					saberInFlight)
				{
					return 1;
				}
				return 0;
			}
			return 0;
		}
	}

	//check to see if we have the BLOCKPOINTS to do this. (bots too: they blocked without them)
	if (self->client->ps.fd.blockPoints < WP_SaberBlockCost(self, atk, point))
	{
		return 0;
	}

	// allow for blocking behind our backs
	if (!InFront(point, self->client->ps.origin, self->client->ps.viewangles, -0.7f))
	{
		return 1;
	}

	if (!check_b_box_block)
	{
		//don't do the additional checkBBoxBlock checks.  As such, we're safe to saber block.
		return 1;
	}

	if (atk && atk->client && atk->client->ps.weapon == WP_SABER && PM_SuperBreakWinAnim(atk->client->ps.torsoAnim))
	{
		//never box block saberlock super break wins, it looks weird.
		return 0;
	}

	if (VectorCompare(point, vec3_origin))
	{
		//no hit position given, can't do blade movement check.
		return 0;
	}

	if (atk && atk->client && rSaberNum != -1 && rBladeNum != -1)
	{
		vec3_t body_min = { 0 };
		vec3_t body_max = { 0 };
		vec3_t closest_body_point = { 0 };
		vec3_t dir_to_body = { 0 };
		vec3_t saber_move_dir = { 0 };
		//player attacker, if they are here they're using their saber to attack.
		//Check to make sure that we only block the blade if it is moving towards the player

		//create a line seqment thru the center of the player.
		VectorCopy(self->client->ps.origin, body_min);
		VectorCopy(self->client->ps.origin, body_max);

		body_max[2] += self->r.maxs[2];
		body_min[2] -= self->r.mins[2];

		//find dirToBody
		G_FindClosestPointOnLineSegment(body_min, body_max, point, closest_body_point);

		VectorSubtract(closest_body_point, point, dir_to_body);

		//find current saber movement direction of the attacker
		VectorSubtract(atk->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint,
			atk->client->saber[rSaberNum].blade[rBladeNum].muzzlePointOld, saber_move_dir);

		if (DotProduct(dir_to_body, saber_move_dir) < 0)
		{
			//saber is moving away from defender
			return 0;
		}
	}

	return 1;
}

// Number of objects that a RealTrace can passthru when the ghoul2 trace fails.
#define MAX_REAL_PASSTHRU 8

// Default marker for empty slots.
#define REALTRACEDATADEFAULT -2

// Structure for storing temporarily removed entity contents.
typedef struct content_s
{
	int content;
	int entNum;
} content_t;

// Storage for passthrough entity content.
static content_t real_trace_content[MAX_REAL_PASSTHRU];

// ------------------------------------------------------------
// Initialize passthrough table
// ------------------------------------------------------------
static void init_real_trace_content(void)
{
	for (int i = 0; i < MAX_REAL_PASSTHRU; i++)
	{
		real_trace_content[i].content = REALTRACEDATADEFAULT;
		real_trace_content[i].entNum = REALTRACEDATADEFAULT;
	}
}

// ------------------------------------------------------------
// Add an entity to passthrough list and blank its contents
// Returns qtrue on success, qfalse if table is full
// ------------------------------------------------------------
static qboolean add_real_trace_content(const int entityNum)
{
	// Never blank out the world or "none"
	if (entityNum == ENTITYNUM_WORLD || entityNum == ENTITYNUM_NONE)
	{
		return qtrue;
	}

	for (int i = 0; i < MAX_REAL_PASSTHRU; i++)
	{
		if (real_trace_content[i].content == REALTRACEDATADEFAULT &&
			real_trace_content[i].entNum == REALTRACEDATADEFAULT)
		{
			// Found an empty slot — store original data
			real_trace_content[i].entNum = entityNum;
			real_trace_content[i].content = g_entities[entityNum].r.contents;

			// Blank the entity's contents so the next trace can pass through it
			g_entities[entityNum].r.contents = 0;
			return qtrue;
		}
	}

	// No free slots
	return qfalse;
}

//Restored all the entities that have been blanked out in the RealTrace
static void restore_real_trace_content(void)
{
	for (int i = 0; i < MAX_REAL_PASSTHRU; i++)
	{
		if (real_trace_content[i].entNum != REALTRACEDATADEFAULT)
		{
			if (real_trace_content[i].content != REALTRACEDATADEFAULT)
			{
				g_entities[real_trace_content[i].entNum].r.contents = real_trace_content[i].content;

				//Let's clean things out to be sure.
				real_trace_content[i].entNum = REALTRACEDATADEFAULT;
				real_trace_content[i].content = REALTRACEDATADEFAULT;
			}
			else
			{
				//
			}
		}
		else
		{
			//This data slot is blank.  This should mean that the rest are empty as well.
			break;
		}
	}
}

#define REALTRACE_MISS          0 // didn't hit anything
#define REALTRACE_HIT           1 // hit object normally
#define REALTRACE_SABERBLOCKHIT 2 // hit a player
#define REALTRACE_HIT_WORLD     3 // hit world

// Finish a real trace: restore content, classify result, and copy the closest trace.
static int finish_real_trace(trace_t* results, const trace_t* closest_trace, const vec3_t end)
{
	// Restore all entities we blanked out during real trace.
	restore_real_trace_content();

	// No hit: closest endpos is exactly the requested end.
	if (VectorCompare(closest_trace->endpos, end))
	{
		trace_clear(results, end);
		return REALTRACE_MISS;
	}

	// Hit the world.
	if (closest_trace->entityNum == ENTITYNUM_WORLD)
	{
		trace_copy(closest_trace, results);
		return REALTRACE_HIT_WORLD;
	}

	// Hit a client (player/NPC).
	if (closest_trace->entityNum >= 0 && closest_trace->entityNum < MAX_GENTITIES)
	{
		const gentity_t* current_ent = &g_entities[closest_trace->entityNum];

		if (current_ent && current_ent->inuse && current_ent->client)
		{
			trace_copy(closest_trace, results);
			return REALTRACE_SABERBLOCKHIT;
		}
	}

	// Hit some other entity.
	trace_copy(closest_trace, results);
	return REALTRACE_HIT;
}

// (2026-12-22, as SP's WP_IsScriptInvisible) an NPC a script has hidden (SET_INVISIBLE: the actors of a later scene) is not
// there: his blade hits nothing, neither he nor his blade can be hit. In MP a blow into the empty air clashed with the
// blade of an actor nobody saw (md_egg2_jedi).
qboolean WP_IsScriptInvisible(const gentity_t* ent)
{
	return ent && ent->inuse && ent->client && ent->s.number >= MAX_CLIENTS && ent->s.eFlags & EF_NODRAW ? qtrue : qfalse;
}

int g_real_trace(
	gentity_t* attacker,
	trace_t* tr,
	vec3_t start,
	vec3_t mins,
	vec3_t maxs,
	vec3_t end,
	int passEntityNum,
	int contentmask,
	int rSaberNum,
	int rBladeNum
)
{
	vec3_t current_start = { 0 };
	trace_t closest_trace = { 0 };
	float closest_fraction = 1.1f;

	const qboolean atk_is_saberer =
		(attacker && attacker->client && attacker->client->ps.weapon == WP_SABER);

	init_real_trace_content();

	if (atk_is_saberer)
	{
		attacker->client->lastSaberCollided = -1;
		attacker->client->lastBladeCollided = -1;
	}

	trace_clear(&closest_trace, end);
	VectorCopy(start, current_start);

	for (int misses = 0; misses < MAX_REAL_PASSTHRU; misses++)
	{
		vec3_t current_end_pos = { 0 };

		trap->Trace(
			tr,
			current_start,
			mins,
			maxs,
			end,
			passEntityNum,
			contentmask,
			qfalse,
			0,
			0
		);

		VectorCopy(tr->endpos, current_end_pos);
		const int current_entity_num = tr->entityNum;

		if (tr->startsolid)
		{
			VectorCopy(current_start, tr->endpos);
		}

		// No hit at all
		if (tr->entityNum == ENTITYNUM_NONE)
		{
			if (!VectorCompare(start, current_start))
			{
				tr->fraction = calc_trace_fraction(start, end, tr->endpos);
			}

			if (tr->fraction < closest_fraction)
			{
				trace_copy(tr, &closest_trace);
			}

			return finish_real_trace(tr, &closest_trace, end);
		}

		gentity_t* current_ent = &g_entities[tr->entityNum];

		// hidden by a script: the blade goes through him and through his blade (2026-12-22, as SP)
		if (WP_IsScriptInvisible(current_ent) || current_ent->inuse && !current_ent->client
			&& current_ent->r.contents & CONTENTS_LIGHTSABER && current_ent->r.contents != -1
			&& current_ent->r.ownerNum < ENTITYNUM_WORLD && WP_IsScriptInvisible(&g_entities[current_ent->r.ownerNum]))
		{
			trace_clear(tr, end);
			if (!add_real_trace_content(current_entity_num))
			{
				break;
			}
			continue;
		}

		// Saber block logic
		if (current_ent->inuse && current_ent->client)
		{
			if (attacker &&
				wp_saber_must_block(
					current_ent,
					attacker,
					qtrue,
					tr->endpos,
					rSaberNum,
					rBladeNum))
			{
				if (!VectorCompare(start, current_start))
				{
					tr->fraction = calc_trace_fraction(start, end, tr->endpos);
				}

				if (tr->fraction < closest_fraction)
				{
					restore_real_trace_content();
					tr->entityNum = current_ent->client->saberStoredIndex;
					return REALTRACE_SABERBLOCKHIT;
				}

				return finish_real_trace(tr, &closest_trace, end);
			}

			// Ghoul2 collision
			if (G_G2TraceCollide(tr, current_start, end, mins, maxs))
			{
				WP_SaberWearHiltTrace(current_ent, attacker); // breakable saber staffs: a hit on the hilt
			}
		}
		else if ((current_ent->r.contents & CONTENTS_LIGHTSABER) &&
			current_ent->r.contents != -1 &&
			current_ent->inuse)
		{
			// Saber vs saber collision
			gentity_t* saber_owner = &g_entities[current_ent->r.ownerNum];

			g_saber_collide(
				atk_is_saberer ? attacker : NULL,
				saber_owner,
				current_start,
				end,
				mins,
				maxs,
				tr
			);
		}
		else if (tr->entityNum < ENTITYNUM_WORLD)
		{
			// Ghoul2 or normal entity
			if (current_ent->inuse && current_ent->ghoul2)
			{
				G_G2TraceCollide(tr, current_start, end, mins, maxs);
			}
			else
			{
				if (!VectorCompare(start, current_start))
				{
					tr->fraction = calc_trace_fraction(start, end, tr->endpos);
				}

				if (tr->fraction < closest_fraction)
				{
					trace_copy(tr, &closest_trace);
				}

				return finish_real_trace(tr, &closest_trace, end);
			}
		}
		else
		{
			// Hit world
			if (!VectorCompare(start, current_start))
			{
				tr->fraction = calc_trace_fraction(start, end, tr->endpos);
			}

			if (tr->fraction < closest_fraction)
			{
				trace_copy(tr, &closest_trace);
			}

			return finish_real_trace(tr, &closest_trace, end);
		}

		// Update closest trace
		// (2026-12-23) the box was hit, but not the model in it (G_G2TraceCollide: "nothing", fraction 1): that is no hit,
		// for the second body on the way as for the first. It got the fraction of its box and so was a hit on nothing: a
		// bolt ended in the air over two bodies lying together, and nothing behind them could be hit.
		if (tr->entityNum != ENTITYNUM_NONE && !VectorCompare(start, current_start))
		{
			tr->fraction = calc_trace_fraction(start, end, tr->endpos);
		}

		if (tr->fraction < closest_fraction)
		{
			trace_copy(tr, &closest_trace);
			closest_fraction = tr->fraction;
		}

		// Add passthrough content
		if (!add_real_trace_content(current_entity_num))
		{
			break;
		}

		VectorCopy(current_end_pos, current_start);
	}

	return finish_real_trace(tr, &closest_trace, end);
}

static float wp_saber_blade_length(const saberInfo_t* saber)
{
	float len = 0.0f;
	for (int i = 0; i < saber->numBlades; i++)
	{
		if (saber->blade[i].lengthMax > len)
		{
			len = saber->blade[i].lengthMax;
		}
	}
	return len;
}

float wp_saber_length(const gentity_t* ent)
{
	//return largest length
	if (!ent || !ent->client)
	{
		return 0.0f;
	}
	float best_len = 0.0f;
	for (int i = 0; i < MAX_SABERS; i++)
	{
		const float len = wp_saber_blade_length(&ent->client->saber[i]);
		if (len > best_len)
		{
			best_len = len;
		}
	}
	return best_len;
}

extern saberInfo_t* BG_MySaber(int clientNum, int saberNum);

#define MAX_SABER_VICTIMS 8192
static int victimentity_num[MAX_SABER_VICTIMS];
static qboolean victimHitEffectDone[MAX_SABER_VICTIMS];
static float totalDmg[MAX_SABER_VICTIMS];
static vec3_t dmgDir[MAX_SABER_VICTIMS];
static vec3_t dmgSpot[MAX_SABER_VICTIMS];
static qboolean dismemberDmg[MAX_SABER_VICTIMS];
static int saberKnockbackFlags[MAX_SABER_VICTIMS];
static int numVictims = 0;

static void WP_SaberClearDamage(void)
{
	for (int ven = 0; ven < MAX_SABER_VICTIMS; ven++)
	{
		victimentity_num[ven] = ENTITYNUM_NONE;
	}
	memset(victimHitEffectDone, 0, sizeof victimHitEffectDone);
	memset(totalDmg, 0, sizeof totalDmg);
	memset(dmgDir, 0, sizeof dmgDir);
	memset(dmgSpot, 0, sizeof dmgSpot);
	memset(dismemberDmg, 0, sizeof dismemberDmg);
	memset(saberKnockbackFlags, 0, sizeof saberKnockbackFlags);
	numVictims = 0;
}

static void wp_saber_specific_do_hit(const gentity_t* self, const int saberNum, const int bladeNum, const gentity_t* victim, vec3_t impactpoint,
	const vec3_t impact_normal, const vec3_t blade_dir, const int dmg)
{
	qboolean is_droid = qfalse;

	if (victim->client)
	{
		const class_t npc_class = victim->client->NPC_class;

		if (npc_class == CLASS_SEEKER
			|| npc_class == CLASS_PROBE
			|| npc_class == CLASS_MOUSE
			|| npc_class == CLASS_SBD
			|| npc_class == CLASS_BATTLEDROID
			|| npc_class == CLASS_DROIDEKA
			|| npc_class == CLASS_GONK
			|| npc_class == CLASS_R2D2
			|| npc_class == CLASS_R5D2
			|| npc_class == CLASS_REMOTE
			|| npc_class == CLASS_MARK1
			|| npc_class == CLASS_MARK2
			|| npc_class == CLASS_PROTOCOL
			|| npc_class == CLASS_INTERROGATOR
			|| npc_class == CLASS_ATST
			|| npc_class == CLASS_SENTRY)
		{
			// special droid only behaviors
			is_droid = qtrue;
		}
	}

	gentity_t* te = G_TempEntity(impactpoint, EV_SABER_HIT);

	if (te)
	{
		te->s.otherEntityNum = victim->s.number;
		te->s.otherentityNum2 = self->s.number;
		te->s.weapon = saberNum;
		te->s.legsAnim = bladeNum;

		VectorCopy(impactpoint, te->s.origin);
		//send a real effect direction (the cgame uses angles as the fx dir), not the negated
		//impact position base JKA sent: the surface/G2 hit normal like SP, else back along the blade
		if (impact_normal && (impact_normal[0] || impact_normal[1] || impact_normal[2]))
		{
			VectorCopy(impact_normal, te->s.angles);
		}
		else if (blade_dir)
		{
			VectorScale(blade_dir, -1, te->s.angles);
		}
		else
		{
			VectorClear(te->s.angles);
		}

		if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
		{
			//don't let it play with no direction
			te->s.angles[1] = 1;
		}

		if (!is_droid && (victim->client || victim->s.eType == ET_NPC || victim->s.eType == ET_BODY))
		{
			if (dmg < 5)
			{
				te->s.eventParm = 3;
			}
			else if (dmg < 20)
			{
				te->s.eventParm = 2;
			}
			else
			{
				te->s.eventParm = 1;
			}
		}
		else
		{
			if (!WP_SaberBladeUseSecondBladeStyle(&self->client->saber[saberNum], bladeNum)
				&& self->client->saber[saberNum].saberFlags2 & SFL2_NO_CLASH_FLARE)
			{
				//don't do clash flare
			}
			else if (WP_SaberBladeUseSecondBladeStyle(&self->client->saber[saberNum], bladeNum)
				&& self->client->saber[saberNum].saberFlags2 & SFL2_NO_CLASH_FLARE2)
			{
				//don't do clash flare
			}
			else
			{
				if (dmg > SABER_NONATTACK_DAMAGE)
				{
					//I suppose I could tie this into the saberblock event, but I'm tired of adding flags to that thing.
					gentity_t* te_s = G_TempEntity(te->s.origin, EV_SABER_CLASHFLARE);
					VectorCopy(te->s.origin, te_s->s.origin);
				}
				te->s.eventParm = 0;
			}
		}
	}
}

static qboolean saberDoClashEffect = qfalse;
static vec3_t saberClashPos = { 0 };
static vec3_t saberClashNorm = { 0 };
static int saberClashEventParm = 1;
static int saberClashOther = -1; //the clientNum for the other player involved in the saber clash.
static int saberClashBlocker = ENTITYNUM_NONE; //entity number of the blocker, sent so the cgame can show the perfect-block effect
static QINLINE void G_SetViewLock(const gentity_t* self, vec3_t impact_pos, vec3_t impact_normal);
static QINLINE void G_SetViewLockDebounce(const gentity_t* self);

static void WP_SaberDoClash(const gentity_t* self, const int saberNum, const int bladeNum)
{
	if (saberDoClashEffect)
	{
		gentity_t* te = G_TempEntity(saberClashPos, EV_SABER_BLOCK);
		VectorCopy(saberClashPos, te->s.origin);
		VectorCopy(saberClashNorm, te->s.angles);
		te->s.eventParm = saberClashEventParm;
		te->s.otherentityNum2 = self->s.number;
		//otherEntityNum is not read for EV_SABER_BLOCK by older cgames, so this stays protocol compatible
		te->s.otherEntityNum = saberClashBlocker;
		te->s.weapon = saberNum;
		te->s.legsAnim = bladeNum;

		if (saberClashOther != -1 && PM_SaberInParry(g_entities[saberClashOther].client->ps.saberMove))
		{
			const gentity_t* other_owner = &g_entities[saberClashOther];

			G_SetViewLock(self, saberClashPos, saberClashNorm);
			G_SetViewLockDebounce(self);

			G_SetViewLock(other_owner, saberClashPos, saberClashNorm);
			G_SetViewLockDebounce(other_owner);
		}
	}
	saberDoClashEffect = qfalse;
}

static void WP_SaberBounceSound(gentity_t* ent, const int saberNum, const int bladeNum)
{
	if (!ent || !ent->client)
	{
		return;
	}
	const int index = Q_irand(1, 64);
	if (!WP_SaberBladeUseSecondBladeStyle(&ent->client->saber[saberNum], bladeNum)
		&& ent->client->saber[saberNum].bounceSound[0])
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[saberNum].bounceSound[Q_irand(0, 2)]);
	}
	else if (WP_SaberBladeUseSecondBladeStyle(&ent->client->saber[saberNum], bladeNum)
		&& ent->client->saber[saberNum].bounce2Sound[0])
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[saberNum].bounce2Sound[Q_irand(0, 2)]);
	}

	else if (!WP_SaberBladeUseSecondBladeStyle(&ent->client->saber[saberNum], bladeNum)
		&& ent->client->saber[saberNum].blockSound[0])
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[saberNum].blockSound[Q_irand(0, 2)]);
	}
	else if (WP_SaberBladeUseSecondBladeStyle(&ent->client->saber[saberNum], bladeNum)
		&& ent->client->saber[saberNum].block2Sound[0])
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[saberNum].block2Sound[Q_irand(0, 2)]);
	}
	else
	{
		G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/weapons/saber/saberbounce%d.wav", index)));
	}
}

static void WP_SaberBounceOnWallSound(gentity_t* ent, const int saberNum, const int bladeNum)
{
	if (!ent || !ent->client)
	{
		return;
	}
	const int index = Q_irand(1, 90);
	const int classicindex = Q_irand(1, 30);

	if (!WP_SaberBladeUseSecondBladeStyle(&ent->client->saber[saberNum], bladeNum)
		&& ent->client->saber[saberNum].bounceSound[0])
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[saberNum].bounceSound[Q_irand(0, 2)]);
	}
	else if (WP_SaberBladeUseSecondBladeStyle(&ent->client->saber[saberNum], bladeNum)
		&& ent->client->saber[saberNum].bounce2Sound[0])
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[saberNum].bounce2Sound[Q_irand(0, 2)]);
	}

	else if (!WP_SaberBladeUseSecondBladeStyle(&ent->client->saber[saberNum], bladeNum)
		&& ent->client->saber[saberNum].blockSound[0])
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[saberNum].blockSound[Q_irand(0, 2)]);
	}
	else if (WP_SaberBladeUseSecondBladeStyle(&ent->client->saber[saberNum], bladeNum)
		&& ent->client->saber[saberNum].block2Sound[0])
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[saberNum].block2Sound[Q_irand(0, 2)]);
	}
	else
	{
		if (ent->client->saber[saberNum].type == SABER_SINGLE_CLASSIC || ent->client->saber[saberNum].type == SABER_SINGLE_LUKE)
		{
			G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/weapons/saber/classicblock%d.mp3", classicindex)));
		}
		else
		{
			G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/weapons/saber/saberblock%d.mp3", index)));
		}
	}
}

static QINLINE void G_SetViewLockDebounce(const gentity_t* self)
{
	if (!WalkCheck(self))
	{
		//running pauses you longer
		self->client->viewLockTime = level.time + 500;
	}
	else if (PM_SaberInParry(G_GetParryForBlock(self->client->ps.saberBlocked)) //normal block (not a parry)
		|| !PM_SaberInKnockaway(self->client->ps.saberMove) //didn't parry
		&& self->client->ps.stats[STAT_HEALTH] < self->client->ps.stats[STAT_MAX_HEALTH] * .50)
	{
		//normal block or attacked with less than %50HP
		self->client->viewLockTime = level.time + 300;
	}
	else
	{
		self->client->viewLockTime = level.time;
	}
}

static QINLINE void G_SetViewLock(const gentity_t* self, vec3_t impact_pos, vec3_t impact_normal)
{
	//Sets the view/movement lock flags based on the given information
	vec3_t cross = { 0 };
	vec3_t length = { 0 };
	vec3_t forward = { 0 };
	vec3_t right = { 0 };
	vec3_t up = { 0 };

	if (!self || !self->client)
	{
		return;
	}

	//Since this is the only function that sets/unsets these flags.  We need to clear them
	//all before messing with them.  Otherwise we end up with all the flags piling up until
	//they are cleared.
	self->client->ps.userInt1 &= USERINT1_KEEP; // (the view lock bits; the trigger push and downed bits stay)

	if (VectorCompare(impact_normal, vec3_origin)
		|| self->client->ps.saberInFlight)
	{
		//bad impact surface normal or our saber is in flight
		return;
	}

	//find the impact point in terms of the player origin
	VectorSubtract(impact_pos, self->client->ps.origin, length);

	//Check for very low hits.  If it's very close to the lower bbox edge just skip view/move locking.
	//This is to prevent issues with many of the saber moves touching the ground naturally.
	if (length[2] < .8 * self->r.mins[2])
	{
		return;
	}

	CrossProduct(length, impact_normal, cross);

	if (cross[0] > 0)
	{
		self->client->ps.userInt1 |= LOCK_UP;
	}
	else if (cross[0] < 0)
	{
		self->client->ps.userInt1 |= LOCK_DOWN;
	}

	if (cross[2] > 0)
	{
		self->client->ps.userInt1 |= LOCK_RIGHT;
	}
	else if (cross[2] < 0)
	{
		self->client->ps.userInt1 |= LOCK_LEFT;
	}

	//Movement lock

	//Forward
	AngleVectors(self->client->ps.viewangles, forward, right, up);
	if (DotProduct(length, forward) < 0)
	{
		//lock backwards
		self->client->ps.userInt1 |= LOCK_MOVEBACK;
	}
	else if (DotProduct(length, forward) > 0)
	{
		//lock forwards
		self->client->ps.userInt1 |= LOCK_MOVEFORWARD;
	}

	if (DotProduct(length, right) < 0)
	{
		self->client->ps.userInt1 |= LOCK_MOVELEFT;
	}
	else if (DotProduct(length, right) > 0)
	{
		self->client->ps.userInt1 |= LOCK_MOVERIGHT;
	}

	if (DotProduct(length, up) > 0)
	{
		self->client->ps.userInt1 |= LOCK_MOVEDOWN;
	}
	else if (DotProduct(length, up) < 0)
	{
		self->client->ps.userInt1 |= LOCK_MOVEUP;
	}
}

void AnimateStun(gentity_t* self, gentity_t* inflictor, vec3_t impact)
{
	//place self into a stunned state.
	if (self->client->ps.weapon != WP_SABER)
	{
		//knock them down instead
		G_Knockdown(self, inflictor, vec3_origin, 50, qtrue);
	}
	else if (!PM_SaberInBrokenParry(self->client->ps.saberMove) && !PM_InKnockDown(&self->client->ps))
	{
		if (!PM_SaberInParry(G_GetParryForBlock(self->client->ps.saberBlocked)))
		{
			//not already in a parry position, get one
			WP_SaberParryNonRandom(self, impact, qfalse); // as SP
		}

		self->client->ps.saberMove = PM_BrokenParryForParry(G_GetParryForBlock(self->client->ps.saberBlocked));
		self->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;

		//make pain noise
		if (npc_is_dark_jedi(self))
		{
			// Do taunt/anger...
			const int call_out = Q_irand(0, 3);

			switch (call_out)
			{
			case 0:
			default:
				G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT3), 3000);
				break;
			case 1:
				G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER1), 3000);
				break;
			case 2:
				G_AddVoiceEvent(self, Q_irand(EV_COMBAT1, EV_COMBAT3), 3000);
				break;
			case 3:
				G_AddVoiceEvent(self, Q_irand(EV_JCHASE1, EV_JCHASE3), 3000);
				break;
			}
		}
		else if (npc_is_light_jedi(self))
		{
			// Do taunt...
			const int call_out = Q_irand(0, 3);

			switch (call_out)
			{
			case 0:
			default:
				G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT3), 3000);
				break;
			case 1:
				G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER1), 3000);
				break;
			case 2:
				G_AddVoiceEvent(self, Q_irand(EV_COMBAT1, EV_COMBAT3), 3000);
				break;
			case 3:
				G_AddVoiceEvent(self, Q_irand(EV_JCHASE1, EV_JCHASE3), 3000);
				break;
			}
		}
		else
		{
			// Do taunt/anger...
			const int call_out = Q_irand(0, 3);

			switch (call_out)
			{
			case 0:
			default:
				G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT3), 3000);
				break;
			case 1:
				G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER1), 3000);
				break;
			case 2:
				G_AddVoiceEvent(self, Q_irand(EV_COMBAT1, EV_COMBAT3), 3000);
				break;
			case 3:
				G_AddVoiceEvent(self, Q_irand(EV_JCHASE1, EV_JCHASE3), 3000);
				break;
			}
		}
	}
}

// Blaster-bolt block reactions (as SP): only BOLT_BLOCK_STAGGER_CHANCE % of them are a full stagger, the rest are a
// stumble. After a stagger the victim can only stumble for BOLT_BLOCK_STAGGER_COOLDOWN ms, so he never chains stagger,
// stagger, stagger.
#define BOLT_BLOCK_STAGGER_CHANCE	20		// percent
#define BOLT_BLOCK_STAGGER_COOLDOWN	10000	// ms
static int s_bolt_block_stagger_until[MAX_GENTITIES];

static void WP_BoltBlockStaggerOrStumble(gentity_t* victim)
{
	int* stagger_until = &s_bolt_block_stagger_until[victim->s.number];

	// a time left over from an earlier map (level.time restarted) - forget it
	if (*stagger_until - level.time > BOLT_BLOCK_STAGGER_COOLDOWN)
	{
		*stagger_until = 0;
	}

	if (level.time >= *stagger_until && Q_irand(1, 100) <= BOLT_BLOCK_STAGGER_CHANCE)
	{
		G_Stagger(victim);
		*stagger_until = level.time + BOLT_BLOCK_STAGGER_COOLDOWN;
	}
	else
	{
		G_Stumble(victim);
	}
}

static void WP_BoltBlockDisarm(gentity_t* victim)
{
	const int saber_ent_num = victim->client->ps.saberEntityNum;
	if (saber_ent_num > 0 && saber_ent_num < ENTITYNUM_WORLD)
	{
		vec3_t throw_dir = { 0, 0, 350 };
		// (2026-12-17) as SJE SP (saberShotOutOfHand): the saber is shot up out of the hand, at every skill level
		WP_saberKnockOutOfHand(&g_entities[saber_ent_num], victim, throw_dir);
	}
}

qboolean WP_BoltBlockVictimFatigued(gentity_t* victim)
{
	if (!victim || !victim->client)
	{
		return qfalse;
	}
	if (victim->s.weapon == WP_SABER && !BG_SabersOff(&victim->client->ps)
		&& victim->client->ps.fd.blockPoints <= BLOCKPOINTS_TEN)
	{
		WP_BoltBlockStaggerOrStumble(victim);
		WP_BoltBlockDisarm(victim);
		G_AddEvent(victim, EV_PAIN, victim->health);
	}
	return qtrue;
}

qboolean WP_BrokenBoltBlockKnockBack(gentity_t* victim)
{
	if (!victim || !victim->client)
	{
		return qfalse;
	}

	// only on low block points (as SP): this staggered on every call, and a bolt that glanced off the blade of someone
	// not blocking called it every time
	if (victim->s.weapon != WP_SABER || BG_SabersOff(&victim->client->ps)
		|| victim->client->ps.fd.blockPoints > BLOCKPOINTS_TWENTYFIVE)
	{
		return qfalse;
	}

	WP_BoltBlockStaggerOrStumble(victim);

	// Very low block points: the saber goes too, with the SP skill-specific outcome.
	if (victim->client->ps.fd.blockPoints <= BLOCKPOINTS_TEN)
	{
		WP_BoltBlockDisarm(victim);
		G_AddEvent(victim, EV_PAIN, victim->health);
	}

	return qtrue;
}

//Check to see if the player is actually walking or just standing
qboolean WalkCheck(const gentity_t* self)
{
	if (PM_RunningAnim(self->client->ps.legsAnim))
	{
		return qfalse;
	}

	return qtrue;
}

qboolean pm_walking_or_standing(const gentity_t* self)
{
	//mainly for checking if we can guard well
	if (PM_WalkingAnim(self->client->ps.legsAnim)
		|| PM_StandingAnim(self->client->ps.legsAnim)
		|| PM_CrouchAnim(self->client->ps.legsAnim))
	{
		return qtrue;
	}
	return qfalse;
}

static void DoNormalDodge(gentity_t* self, const int dodge_anim)
{
	//have self go into the given dodgeAnim
	//Our own happy way of forcing an anim:
	self->client->ps.forceHandExtend = HANDEXTEND_DODGE;
	self->client->ps.forceDodgeAnim = dodge_anim;
	self->client->ps.forceHandExtendTime = level.time + 300;
	self->client->ps.weaponTime = 300;
	self->client->ps.saberMove = LS_NONE;

	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));
}

static qboolean DodgeRollCheck(const gentity_t* self, const int dodge_anim, vec3_t forward, vec3_t right)
{
	//checks to see if there's a cliff in the direction that dodgeAnim would travel.
	vec3_t mins = { 0 }, maxs = { 0 }, traceto_mod = { 0 }, tracefrom_mod = { 0 }, moveDir = { 0 };
	trace_t tr = { 0 };
	int dodge_distance = 200; //how far away do we do the scans.

	//determine which direction we're traveling in.
	if (dodge_anim == BOTH_ROLL_F ||
		dodge_anim == BOTH_ROLL_F1 ||
		dodge_anim == BOTH_ROLL_F2 ||
		dodge_anim == BOTH_HOP_F)
	{
		//forward rolls
		VectorCopy(forward, moveDir);
	}
	else if (dodge_anim == BOTH_ROLL_B || dodge_anim == BOTH_HOP_B)
	{
		//backward rolls
		VectorCopy(forward, moveDir);
		VectorScale(moveDir, -1, moveDir);
	}
	else if (dodge_anim == BOTH_GETUP_BROLL_R
		|| dodge_anim == BOTH_GETUP_FROLL_R
		|| dodge_anim == BOTH_ROLL_R
		|| dodge_anim == BOTH_HOP_R)
	{
		//right rolls
		VectorCopy(right, moveDir);
	}
	else if (dodge_anim == BOTH_GETUP_BROLL_L
		|| dodge_anim == BOTH_GETUP_FROLL_L
		|| dodge_anim == BOTH_ROLL_L
		|| dodge_anim == BOTH_HOP_L)
	{
		//left rolls
		VectorCopy(right, moveDir);
		VectorScale(moveDir, -1, moveDir);
	}
	else
	{
		return qfalse;
	}

	if (dodge_anim == BOTH_HOP_L || dodge_anim == BOTH_HOP_R)
	{
		//left/right hops are shorter
		dodge_distance = 120;
	}

	//set up the trace positions
	VectorCopy(self->client->ps.origin, tracefrom_mod);
	VectorMA(tracefrom_mod, dodge_distance, moveDir, traceto_mod);

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -10; //was -18, changed because bots were hopping over the flag stands
	//on ctf1
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 32;

	//check for solids/or players in the way.
	trap->Trace(&tr, tracefrom_mod, mins, maxs, traceto_mod, self->client->ps.clientNum, MASK_PLAYERSOLID, qfalse, 0,
		0);

	if (tr.fraction != 1 || tr.startsolid)
	{
		//something is in the way.
		return qfalse;
	}

	VectorCopy(traceto_mod, tracefrom_mod);

	//check for 20+ feet drops
	traceto_mod[2] -= 200;

	trap->Trace(&tr, tracefrom_mod, mins, maxs, traceto_mod, self->client->ps.clientNum, MASK_SOLID, qfalse, 0, 0);
	if (tr.fraction == 1 && !tr.startsolid)
	{
		//CLIFF!
		return qfalse;
	}

	const int contents = trap->PointContents(tr.endpos, -1);
	if (contents & (CONTENTS_SLIME | CONTENTS_LAVA))
	{
		//the fall point is inside something we don't want to fall to
		return qfalse;
	}

	return qtrue;
}

extern qboolean PM_InKnockDown(const playerState_t* ps);
//Returns qfalse if hit effects/damage is still suppose to be applied.
qboolean G_DoDodge(gentity_t* self, gentity_t* shooter, vec3_t dmg_origin, int hit_loc, int* dmg, const int mod)
{
	// 2026-11-10 (audit): null check moved up, it came after the first use
	if (!self || !self->client || !self->inuse || self->health <= 0)
	{
		return qfalse;
	}

	int dodge_anim = -1;
	int dpcost = BasicWeaponBlockCosts[mod];
	const int saved_dmg = *dmg;
	qboolean no_action = qfalse;

	if (in_camera)
	{
		return qfalse;
	}

	if (self->NPC &&
		(self->client->NPC_class == CLASS_STORMTROOPER
			|| self->client->NPC_class == CLASS_STORMCOMMANDO
			|| self->client->NPC_class == CLASS_SWAMPTROOPER
			|| self->client->NPC_class == CLASS_CLONETROOPER
			|| self->client->NPC_class == CLASS_IMPWORKER
			|| self->client->NPC_class == CLASS_IMPERIAL
			|| self->client->NPC_class == CLASS_SABER_DROID
			|| self->client->NPC_class == CLASS_ASSASSIN_DROID
			|| self->client->NPC_class == CLASS_GONK
			|| self->client->NPC_class == CLASS_MOUSE
			|| self->client->NPC_class == CLASS_PROBE
			|| self->client->NPC_class == CLASS_PROTOCOL
			|| self->client->NPC_class == CLASS_R2D2
			|| self->client->NPC_class == CLASS_R5D2
			|| self->client->NPC_class == CLASS_SEEKER
			|| self->client->NPC_class == CLASS_INTERROGATOR))
	{
		// don't get Dodge.
		return qfalse;
	}

	if (dpcost == -1)
	{
		//can't dodge this.
		return qfalse;
	}

	if (self->client->ps.stats[STAT_DODGE] < 30)
	{
		//Not enough dodge
		return qfalse;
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

	if (BG_HopAnim(self->client->ps.legsAnim) //in dodge hop
		|| BG_InRoll(&self->client->ps, self->client->ps.legsAnim)
		&& self->client->ps.userInt3 & 1 << FLAG_DODGEROLL //in dodge roll
		|| mod != MOD_SABER && self->client->ps.forceHandExtend == HANDEXTEND_DODGE)
	{
		//already doing a dodge
		return qtrue;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE
		&& mod != MOD_REPEATER_ALT_SPLASH
		&& mod != MOD_FLECHETTE_ALT_SPLASH
		&& mod != MOD_ROCKET_SPLASH
		&& mod != MOD_ROCKET_HOMING_SPLASH
		&& mod != MOD_THERMAL_SPLASH
		&& mod != MOD_TRIP_MINE_SPLASH
		&& mod != MOD_TIMED_MINE_SPLASH
		&& mod != MOD_DET_PACK_SPLASH)
	{
		//can't dodge direct fire in mid-air
		return qfalse;
	}

	if (PM_InKnockDown(&self->client->ps)
		|| BG_InRoll(&self->client->ps, self->client->ps.legsAnim)
		|| BG_InKnockDown(self->client->ps.legsAnim))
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

	if (mod == MOD_MELEE)
	{
		//don't dodge melee attacks for now.
		return qfalse;
	}

	if (BG_IsAlreadyinTauntAnim(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (self->client->ps.weapon == WP_SABER)
	{
		return qfalse; //dont do if we are already blocking
	}

	if (self->client->ps.weapon == WP_SABER && ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (self->client->ps.weapon == WP_SABER && PM_CrouchingAnim(self->client->ps.legsAnim))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (self->client->ps.weapon == WP_SABER && PM_SaberInAttack(self->client->ps.saberMove))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (self->r.svFlags & SVF_BOT
		&& self->client->ps.weapon == WP_SABER
		&& self->client->ps.fd.forcePower < FATIGUE_DODGEINGBOT)
		// if your not a mando or jedi or low FP then you cant dodge
	{
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT
		&& (self->client->ps.weapon != WP_SABER &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN1 &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN2 &&
			self->client->pers.botclass != BCLASS_FORCE_DARK_NO_SABER &&
			self->client->pers.botclass != BCLASS_FORCE_LIGHT_NO_SABER &&
			self->client->pers.botclass != BCLASS_BOBAFETT)
		|| self->client->ps.fd.forcePower < FATIGUE_DODGEINGBOT)
		// if your not a mando or jedi or low FP then you cant dodge
	{
		return qfalse;
	}

	if (self->client->ps.fd.forcePower < FATIGUE_DODGE && !(self->r.svFlags & SVF_BOT))
	{
		//Not enough dodge
		return qfalse;
	}

	if (mod == MOD_SABER && shooter && shooter->client)
	{
		//special saber moves have special effects.
		if (shooter->client->ps.saberMove == LS_A_LUNGE
			|| shooter->client->ps.saberMove == LS_SPINATTACK
			|| shooter->client->ps.saberMove == LS_SPINATTACK_DUAL
			|| shooter->client->ps.saberMove == LS_SPINATTACK_GRIEV)
		{
			//attacker is doing lunge special
			if (self->client->ps.userInt3 & 1 << FLAG_FATIGUED)
			{
				//can't dodge a lunge special while fatigued
				return qfalse;
			}
		}

		if (PM_SuperBreakWinAnim(shooter->client->ps.torsoAnim) && self->client->ps.fd.forcePower < 50)
		{
			//can't block super breaks if we're low on DP.
			return qfalse;
		}

		if (!WalkCheck(self)
			|| PM_SaberInAttack(self->client->ps.saberMove)
			|| PM_SaberInStart(self->client->ps.saberMove))
		{
			if (self->NPC)
			{
				//can't Dodge saber swings while running or in swing.
				return qtrue;
			}
			return qfalse;
		}
	}

	if (*dmg <= DODGE_MINDAM && mod != MOD_REPEATER)
	{
		dpcost = (int)(dpcost * ((float)*dmg / DODGE_MINDAM));
		no_action = qtrue;
	}
	else if (self->client->ps.forceHandExtend == HANDEXTEND_DODGE)
	{
		//you're already dodging but you got hit again.
		dpcost = 0;
	}

	if (mod == MOD_DISRUPTOR_SNIPER && shooter && shooter->client)
	{
		int damage = 0;

		if (shooter->genericValue6 <= 10)
		{
			damage = 10;
		}
		else if (shooter->genericValue6 <= 25)
		{
			damage = 20;
		}
		else if (shooter->genericValue6 < 59)
		{
			damage = 50;
		}
		else if (shooter->genericValue6 == 60)
		{
			damage = 100;
		}

		if (self->client->ps.stats[STAT_DODGE] > damage)
		{
			dpcost = damage;
		}
		else
		{
			return qfalse;
		}
	}

	if (dpcost < self->client->ps.stats[STAT_DODGE])
	{
		G_DodgeDrain(self, shooter, dpcost);
	}
	else if (dpcost != 0 && self->client->ps.stats[STAT_DODGE])
	{
		//still have enough DP for a partial dodge.
		//Scale damage as is appropriate
		*dmg = (int)(*dmg * (self->client->ps.stats[STAT_DODGE] / (float)dpcost));
		G_DodgeDrain(self, shooter, self->client->ps.stats[STAT_DODGE]);
	}
	else
	{
		//not enough DP left
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT) //bots only get 1
	{
		if (self->client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER ||
			self->client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER)
		{
			PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
		}
		else
		{
			PM_AddFatigue(&self->client->ps, FATIGUE_DODGEINGBOT);
		}
	}
	else
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEING);
	}

	if (no_action)
	{
		return qtrue;
	}

	if (mod == MOD_REPEATER_ALT_SPLASH
		|| mod == MOD_FLECHETTE_ALT_SPLASH
		|| mod == MOD_ROCKET_SPLASH
		|| mod == MOD_ROCKET_HOMING_SPLASH
		|| mod == MOD_THERMAL_SPLASH
		|| mod == MOD_TRIP_MINE_SPLASH
		|| mod == MOD_TIMED_MINE_SPLASH
		|| mod == MOD_DET_PACK_SPLASH
		|| mod == MOD_ROCKET)
	{
		//splash damage dodge, dodged by throwing oneself away from the blast into a knockdown
		vec3_t blow_back_dir = { 0 };
		int blow_back_power = saved_dmg;
		VectorSubtract(self->client->ps.origin, dmg_origin, blow_back_dir);
		VectorNormalize(blow_back_dir);

		if (blow_back_power > 1000)
		{
			//clamp blow back power level
			blow_back_power = 1000;
		}
		blow_back_power *= 2;
		G_Throw(self, blow_back_dir, blow_back_power);
		G_Knockdown(self, shooter, blow_back_dir, 600, qtrue);
		return qtrue;
	}

	/*===========================================================================
	doing a positional dodge for direct hit damage (like sabers or blaster bolts)
	===========================================================================*/
	if (hit_loc == -1)
	{
		//Use the last surface impact data as the hit location
		if (d_saberGhoul2Collision.integer && self->client
			&& self->client->g2LastSurfaceModel == G2MODEL_PLAYER
			&& self->client->g2LastSurfaceTime == level.time)
		{
			char hit_surface[MAX_QPATH] = { 0 };

			trap->G2API_GetSurfaceName(self->ghoul2, self->client->g2LastSurfaceHit, 0, hit_surface);

			if (hit_surface[0])
			{
				G_GetHitLocFromSurfName(self, hit_surface, &hit_loc, dmg_origin, vec3_origin, vec3_origin, MOD_SABER);
			}
		}
		else
		{
			//ok, that didn't work.  Try the old math way.
			hit_loc = G_GetHitLocation(self, dmg_origin);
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
		if (self->client->ps.forceHandExtend != HANDEXTEND_DODGE && !PM_InKnockDown(&self->client->ps))
		{
			//do a simple dodge
			DoNormalDodge(self, dodge_anim);
		}
		else
		{
			//can't just do a simple dodge
			int rolled = 0;
			vec3_t tangles = { 0 };
			vec3_t forward = { 0 };
			vec3_t right = { 0 };
			vec3_t impactpoint = { 0 };
			int x = 0;
			int fall_check_max = 0;

			VectorSubtract(dmg_origin, self->client->ps.origin, impactpoint);
			VectorNormalize(impactpoint);

			VectorSet(tangles, 0, self->client->ps.viewangles[YAW], 0);

			AngleVectors(tangles, forward, right, NULL);

			const float fdot = DotProduct(impactpoint, forward);
			const float rdot = DotProduct(impactpoint, right);

			if (PM_InKnockDown(&self->client->ps))
			{
				//ground dodge roll
				fall_check_max = 2;
				if (rdot < 0)
				{
					//Right
					if (self->client->ps.legsAnim == BOTH_KNOCKDOWN3
						|| self->client->ps.legsAnim == BOTH_KNOCKDOWN5
						|| self->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
					{
						rolled = BOTH_GETUP_FROLL_R;
					}
					else
					{
						rolled = BOTH_GETUP_BROLL_R;
					}
				}
				else
				{
					//left
					if (self->client->ps.legsAnim == BOTH_KNOCKDOWN3
						|| self->client->ps.legsAnim == BOTH_KNOCKDOWN5
						|| self->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
					{
						rolled = BOTH_GETUP_FROLL_L;
					}
					else
					{
						rolled = BOTH_GETUP_BROLL_L;
					}
				}
			}
			else
			{
				//normal Dodge rolls.
				fall_check_max = 4;
				if (fabs(fdot) > fabs(rdot))
				{
					//Forward/Back
					if (fdot < 0)
					{
						//Forward
						rolled = BOTH_HOP_F;
					}
					else
					{
						//Back
						rolled = BOTH_HOP_B;
					}
				}
				else
				{
					//Right/Left
					if (rdot < 0)
					{
						//Right
						rolled = BOTH_HOP_R;
					}
					else
					{
						//Left
						rolled = BOTH_HOP_L;
					}
				}
			}

			for (x = 0; x < fall_check_max; x++)
			{
				//check for a valid rolling direction..namely someplace where we
				//won't roll off cliffs
				if (DodgeRollCheck(self, rolled, forward, right))
				{
					//passed check
					break;
				}

				//otherwise, rotate to try the next possible direction
				//reset to start of possible moves if we're at the end of the list
				//for the perspective roll type.
				if (rolled == BOTH_GETUP_BROLL_R)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_BROLL_L;
				}
				else if (rolled == BOTH_GETUP_BROLL_L)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_BROLL_R;
				}
				else if (rolled == BOTH_GETUP_FROLL_R)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_FROLL_L;
				}
				else if (rolled == BOTH_GETUP_FROLL_L)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_FROLL_R;
				}
				else if (rolled == BOTH_ROLL_R)
				{
					//reset to start of the possible normal roll directions
					if (self->client->ps.weapon == WP_SABER)
					{
						rolled = BOTH_ROLL_F;
					}
					else if (self->client->ps.weapon == WP_MELEE)
					{
						rolled = BOTH_ROLL_F2;
					}
					else
					{
						rolled = BOTH_ROLL_F1;
					}
				}
				else if (rolled == BOTH_HOP_R)
				{
					//reset to the start of possible hop directions
					rolled = BOTH_HOP_F;
				}
				else
				{
					//just advance the roll move
					rolled++;
				}
			}

			if (x == fall_check_max)
			{
				//we don't have a valid position to dodge roll to. just do a normal dodge
				DoNormalDodge(self, dodge_anim);
			}
			else
			{
				//ok, we can do the dodge hops/rolls
				if (PM_InKnockDown(&self->client->ps)
					|| BG_HopAnim(rolled))
				{
					//ground dodge roll
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, rolled,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				}
				else
				{
					//normal dodge roll
					self->client->ps.legsTimer = 0;
					self->client->ps.legsAnim = 0;
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, rolled,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 150);
					G_AddEvent(self, EV_ROLL, 0);
					self->r.maxs[2] = self->client->ps.crouchheight;
					self->client->ps.viewheight = DEFAULT_VIEWHEIGHT;
					self->client->ps.pm_flags &= ~PMF_DUCKED;
					self->client->ps.pm_flags |= PMF_ROLLING;
				}

				//set the dodge roll flag
				self->client->ps.userInt3 |= 1 << FLAG_DODGEROLL;

				//set weapontime
				self->client->ps.weaponTime = self->client->ps.torsoTimer;

				//clear out the old dodge move.
				self->client->ps.forceHandExtend = HANDEXTEND_NONE;
				self->client->ps.forceDodgeAnim = 0;
				self->client->ps.forceHandExtendTime = 0;
				self->client->ps.saberMove = LS_NONE;
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));
			}
		}
		return qtrue;
	}
	return qfalse;
}

static qboolean G_DoSaberDodge(gentity_t* dodger, gentity_t* attacker, vec3_t dmg_origin, int hit_loc, int* dmg, const int mod)
{
	// 2026-11-10 (audit): null check moved up, it came after the first use
	if (!dodger || !dodger->client || !dodger->inuse || dodger->health <= 0)
	{
		return qfalse;
	}

	int dodge_anim = -1;
	int dpcost = BasicWeaponBlockCosts[MOD_SABER];
	const int saved_dmg = *dmg;
	qboolean no_action = qfalse;

	if (in_camera)
	{
		return qfalse;
	}

	if (dodger->NPC &&
		(dodger->client->NPC_class == CLASS_STORMTROOPER
			|| dodger->client->NPC_class == CLASS_STORMCOMMANDO
			|| dodger->client->NPC_class == CLASS_SWAMPTROOPER
			|| dodger->client->NPC_class == CLASS_CLONETROOPER
			|| dodger->client->NPC_class == CLASS_IMPWORKER
			|| dodger->client->NPC_class == CLASS_IMPERIAL
			|| dodger->client->NPC_class == CLASS_SABER_DROID
			|| dodger->client->NPC_class == CLASS_ASSASSIN_DROID
			|| dodger->client->NPC_class == CLASS_GONK
			|| dodger->client->NPC_class == CLASS_MOUSE
			|| dodger->client->NPC_class == CLASS_PROBE
			|| dodger->client->NPC_class == CLASS_PROTOCOL
			|| dodger->client->NPC_class == CLASS_R2D2
			|| dodger->client->NPC_class == CLASS_R5D2
			|| dodger->client->NPC_class == CLASS_SEEKER
			|| dodger->client->NPC_class == CLASS_INTERROGATOR))
	{
		// don't get Dodge.
		return qfalse;
	}

	if (dpcost == -1)
	{
		//can't dodge this.
		return qfalse;
	}

	//check for private duel conditions
	if (attacker && attacker->client)
	{
		if (attacker->client->ps.duelInProgress && attacker->client->ps.duelIndex != dodger->s.number)
		{
			//enemy client is in duel with someone else.
			return qfalse;
		}

		if (dodger->client->ps.duelInProgress && dodger->client->ps.duelIndex != attacker->s.number)
		{
			//we're in a duel with someone else.
			return qfalse;
		}
	}

	if (BG_HopAnim(dodger->client->ps.legsAnim) //in dodge hop
		|| BG_InRoll(&dodger->client->ps, dodger->client->ps.legsAnim)
		&& dodger->client->ps.userInt3 & 1 << FLAG_DODGEROLL //in dodge roll
		|| mod != MOD_SABER && dodger->client->ps.forceHandExtend == HANDEXTEND_DODGE)
	{
		//already doing a dodge
		return qtrue;
	}

	if (dodger->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge direct fire in mid-air
		return qfalse;
	}

	if (PM_InKnockDown(&dodger->client->ps)
		|| BG_InRoll(&dodger->client->ps, dodger->client->ps.legsAnim)
		|| BG_InKnockDown(dodger->client->ps.legsAnim))
	{
		//can't Dodge while knocked down or getting up from knockdown.
		return qfalse;
	}

	if (dodger->client->ps.forceHandExtend == HANDEXTEND_CHOKE
		|| PM_InGrappleMove(dodger->client->ps.torsoAnim) > 1)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (BG_IsAlreadyinTauntAnim(dodger->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (dodger->client->ps.legsAnim == BOTH_MEDITATE || dodger->client->ps.legsAnim == BOTH_MEDITATE_SABER)
	{//can't dodge while meditating.
		return qfalse;
	}

	if (dodger->client->ps.weapon == WP_SABER && ((dodger->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (dodger->client->ps.weapon == WP_SABER && PM_CrouchingAnim(dodger->client->ps.legsAnim))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (!(dodger->client->pers.cmd.buttons & BUTTON_USE) && !(dodger->r.svFlags & SVF_BOT))
	{
		return qfalse;
	}

	if (dodger->r.svFlags & SVF_BOT //A bot
		&& dodger->client->ps.weapon == WP_SABER // with a saber
		&& (dodger->client->ps.fd.blockPoints <= FATIGUE_DODGEINGBOT ||
			dodger->client->ps.fd.forcePower <= FATIGUE_DODGEINGBOT ||
			dodger->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY))// if your low then you cant dodge
	{
		return qfalse;
	}

	if ((dodger->r.svFlags & SVF_BOT
		&& dodger->client->ps.weapon != WP_SABER
		&& dodger->client->pers.botclass != BCLASS_MANDOLORIAN
		&& dodger->client->pers.botclass != BCLASS_MANDOLORIAN1
		&& dodger->client->pers.botclass != BCLASS_MANDOLORIAN2
		&& dodger->client->pers.botclass != BCLASS_BOBAFETT))// if your not a mando or jedi then you cant dodge
	{
		return qfalse;
	}

	if (dodger->r.svFlags & SVF_BOT
		&& dodger->client->pers.botclass == BCLASS_MANDOLORIAN
		&& dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
		&& dodger->client->pers.botclass == BCLASS_MANDOLORIAN2
		&& dodger->client->pers.botclass == BCLASS_BOBAFETT && dodger->client->ps.fd.forcePower <= FATIGUE_DODGEINGBOT)// if your a mando low FP then you cant dodge
	{
		return qfalse;
	}

	if (dodger->client->ps.fd.forcePower < dpcost + FATIGUE_DODGEING && !(dodger->r.svFlags & SVF_BOT)) //player
	{
		//Not enough dodge
		return qfalse;
	}

	if (mod == MOD_SABER && attacker && attacker->client)
	{
		//special saber moves have special effects.
		if (attacker->client->ps.saberMove == LS_A_LUNGE
			|| attacker->client->ps.saberMove == LS_SPINATTACK
			|| attacker->client->ps.saberMove == LS_SPINATTACK_DUAL
			|| attacker->client->ps.saberMove == LS_SPINATTACK_GRIEV)
		{
			//attacker is doing lunge special
			if (dodger->client->ps.userInt3 & 1 << FLAG_FATIGUED)
			{
				//can't dodge a lunge special while fatigued
				return qfalse;
			}
		}

		if (PM_SuperBreakWinAnim(attacker->client->ps.torsoAnim) && dodger->client->ps.fd.forcePower < 50)
		{
			//can't block super breaks if we're low on DP.
			return qfalse;
		}

		if (!WalkCheck(dodger)
			|| PM_SaberInAttack(dodger->client->ps.saberMove)
			|| PM_SaberInStart(dodger->client->ps.saberMove))
		{
			return qfalse;
		}
	}

	if (*dmg <= DODGE_MINDAM && mod == MOD_SABER)
	{
		dpcost = (int)(dpcost * ((float)*dmg / DODGE_MINDAM));
		no_action = qtrue;
	}
	else if (dodger->client->ps.forceHandExtend == HANDEXTEND_DODGE)
	{
		//you're already dodging but you got hit again.
		dpcost = 0;
	}

	if (dodger->r.svFlags & SVF_BOT) //bots only get 1
	{
		PM_AddFatigue(&dodger->client->ps, FATIGUE_DODGEINGBOT);
	}
	else
	{
		PM_AddFatigue(&dodger->client->ps, dpcost);
	}

	if (no_action)
	{
		return qtrue;
	}

	if (mod == MOD_REPEATER_ALT_SPLASH
		|| mod == MOD_FLECHETTE_ALT_SPLASH
		|| mod == MOD_ROCKET_SPLASH
		|| mod == MOD_ROCKET_HOMING_SPLASH
		|| mod == MOD_THERMAL_SPLASH
		|| mod == MOD_TRIP_MINE_SPLASH
		|| mod == MOD_TIMED_MINE_SPLASH
		|| mod == MOD_DET_PACK_SPLASH
		|| mod == MOD_ROCKET)
	{
		//splash damage dodge, dodged by throwing oneself away from the blast into a knockdown
		vec3_t blow_back_dir = { 0 };
		int blow_back_power = saved_dmg;
		VectorSubtract(dodger->client->ps.origin, dmg_origin, blow_back_dir);
		VectorNormalize(blow_back_dir);

		if (blow_back_power > 1000)
		{
			//clamp blow back power level
			blow_back_power = 1000;
		}
		blow_back_power *= 2;
		G_Throw(dodger, blow_back_dir, blow_back_power);
		G_Knockdown(dodger, attacker, blow_back_dir, 600, qtrue);
		return qtrue;
	}

	/*===========================================================================
	doing a positional dodge for direct hit damage (like sabers or blaster bolts)
	===========================================================================*/
	if (hit_loc == -1)
	{
		//Use the last surface impact data as the hit location
		if (d_saberGhoul2Collision.integer && dodger->client
			&& dodger->client->g2LastSurfaceModel == G2MODEL_PLAYER
			&& dodger->client->g2LastSurfaceTime == level.time)
		{
			char hit_surface[MAX_QPATH] = { 0 };

			trap->G2API_GetSurfaceName(dodger->ghoul2, dodger->client->g2LastSurfaceHit, 0, hit_surface);

			if (hit_surface[0])
			{
				G_GetHitLocFromSurfName(dodger, hit_surface, &hit_loc, dmg_origin, vec3_origin, vec3_origin, MOD_SABER);
			}
		}
		else
		{
			//ok, that didn't work.  Try the old math way.
			hit_loc = G_GetHitLocation(dodger, dmg_origin);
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
		if (dodger->client->pers.botclass == BCLASS_MANDOLORIAN
			|| dodger->client->pers.botclass == BCLASS_BOBAFETT
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			dodger->client->jetPackOn = qtrue;
			dodger->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			dodger->client->ps.eFlags |= EF_JETPACK_FLAMING;
			dodger->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(dodger);
			dodger->client->ps.fd.forceJumpCharge = 280;
			dodger->client->jetPackTime = level.time + 30000;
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
		if (dodger->client->pers.botclass == BCLASS_MANDOLORIAN
			|| dodger->client->pers.botclass == BCLASS_BOBAFETT
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			dodger->client->jetPackOn = qtrue;
			dodger->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			dodger->client->ps.eFlags |= EF_JETPACK_FLAMING;
			dodger->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(dodger);
			dodger->client->ps.fd.forceJumpCharge = 280;
			dodger->client->jetPackTime = (dodger->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_CHEST:
		if (dodger->client->pers.botclass == BCLASS_MANDOLORIAN
			|| dodger->client->pers.botclass == BCLASS_BOBAFETT
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			dodger->client->jetPackOn = qtrue;
			dodger->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			dodger->client->ps.eFlags |= EF_JETPACK_FLAMING;
			dodger->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(dodger);
			dodger->client->ps.fd.forceJumpCharge = 280;
			dodger->client->jetPackTime = (dodger->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = BOTH_DODGE_B;
		}
		break;
	case HL_WAIST:
		if (dodger->client->pers.botclass == BCLASS_MANDOLORIAN
			|| dodger->client->pers.botclass == BCLASS_BOBAFETT
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			dodger->client->jetPackOn = qtrue;
			dodger->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			dodger->client->ps.eFlags |= EF_JETPACK_FLAMING;
			dodger->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(dodger);
			dodger->client->ps.fd.forceJumpCharge = 280;
			dodger->client->jetPackTime = (dodger->client->jetPackTime + level.time) / 2 + 10000;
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
		if (dodger->client->ps.forceHandExtend != HANDEXTEND_DODGE && !PM_InKnockDown(&dodger->client->ps))
		{
			//do a simple dodge
			DoNormalDodge(dodger, dodge_anim);
		}
		else
		{
			//can't just do a simple dodge
			int rolled = 0;
			vec3_t tangles = { 0 };
			vec3_t forward = { 0 };
			vec3_t right = { 0 };
			vec3_t impactpoint = { 0 };
			int x = 0;
			int fall_check_max = 0;

			VectorSubtract(dmg_origin, dodger->client->ps.origin, impactpoint);
			VectorNormalize(impactpoint);

			VectorSet(tangles, 0, dodger->client->ps.viewangles[YAW], 0);

			AngleVectors(tangles, forward, right, NULL);

			const float fdot = DotProduct(impactpoint, forward);
			const float rdot = DotProduct(impactpoint, right);

			if (PM_InKnockDown(&dodger->client->ps))
			{
				//ground dodge roll
				fall_check_max = 2;
				if (rdot < 0)
				{
					//Right
					if (dodger->client->ps.legsAnim == BOTH_KNOCKDOWN3
						|| dodger->client->ps.legsAnim == BOTH_KNOCKDOWN5
						|| dodger->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
					{
						rolled = BOTH_GETUP_FROLL_R;
					}
					else
					{
						rolled = BOTH_GETUP_BROLL_R;
					}
				}
				else
				{
					//left
					if (dodger->client->ps.legsAnim == BOTH_KNOCKDOWN3
						|| dodger->client->ps.legsAnim == BOTH_KNOCKDOWN5
						|| dodger->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
					{
						rolled = BOTH_GETUP_FROLL_L;
					}
					else
					{
						rolled = BOTH_GETUP_BROLL_L;
					}
				}
			}
			else
			{
				//normal Dodge rolls.
				fall_check_max = 4;
				if (fabs(fdot) > fabs(rdot))
				{
					//Forward/Back
					if (fdot < 0)
					{
						//Forward
						rolled = BOTH_HOP_F;
					}
					else
					{
						//Back
						rolled = BOTH_HOP_B;
					}
				}
				else
				{
					//Right/Left
					if (rdot < 0)
					{
						//Right
						rolled = BOTH_HOP_R;
					}
					else
					{
						//Left
						rolled = BOTH_HOP_L;
					}
				}
			}

			for (x = 0; x < fall_check_max; x++)
			{
				//check for a valid rolling direction..namely someplace where we
				//won't roll off cliffs
				if (DodgeRollCheck(dodger, rolled, forward, right))
				{
					//passed check
					break;
				}

				//otherwise, rotate to try the next possible direction
				//reset to start of possible moves if we're at the end of the list
				//for the perspective roll type.
				if (rolled == BOTH_GETUP_BROLL_R)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_BROLL_L;
				}
				else if (rolled == BOTH_GETUP_BROLL_L)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_BROLL_R;
				}
				else if (rolled == BOTH_GETUP_FROLL_R)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_FROLL_L;
				}
				else if (rolled == BOTH_GETUP_FROLL_L)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_FROLL_R;
				}
				else if (rolled == BOTH_ROLL_R)
				{
					//reset to start of the possible normal roll directions
					if (dodger->client->ps.weapon == WP_SABER)
					{
						rolled = BOTH_ROLL_F;
					}
					else if (dodger->client->ps.weapon == WP_MELEE)
					{
						rolled = BOTH_ROLL_F2;
					}
					else
					{
						rolled = BOTH_ROLL_F1;
					}
				}
				else if (rolled == BOTH_HOP_R)
				{
					//reset to the start of possible hop directions
					rolled = BOTH_HOP_F;
				}
				else
				{
					//just advance the roll move
					rolled++;
				}
			}

			if (x == fall_check_max)
			{
				//we don't have a valid position to dodge roll to. just do a normal dodge
				DoNormalDodge(dodger, dodge_anim);
			}
			else
			{
				//ok, we can do the dodge hops/rolls
				if (PM_InKnockDown(&dodger->client->ps)
					|| BG_HopAnim(rolled))
				{
					//ground dodge roll
					G_SetAnim(dodger, &dodger->client->pers.cmd, SETANIM_BOTH, rolled,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				}
				else
				{
					//normal dodge roll
					dodger->client->ps.legsTimer = 0;
					dodger->client->ps.legsAnim = 0;
					G_SetAnim(dodger, &dodger->client->pers.cmd, SETANIM_BOTH, rolled,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 150);
					G_AddEvent(dodger, EV_ROLL, 0);
					dodger->r.maxs[2] = dodger->client->ps.crouchheight;
					dodger->client->ps.viewheight = DEFAULT_VIEWHEIGHT;
					dodger->client->ps.pm_flags &= ~PMF_DUCKED;
					dodger->client->ps.pm_flags |= PMF_ROLLING;
				}

				//set the dodge roll flag
				dodger->client->ps.userInt3 |= 1 << FLAG_DODGEROLL;

				//set weapontime
				dodger->client->ps.weaponTime = dodger->client->ps.torsoTimer;

				//clear out the old dodge move.
				dodger->client->ps.forceHandExtend = HANDEXTEND_NONE;
				dodger->client->ps.forceDodgeAnim = 0;
				dodger->client->ps.forceHandExtendTime = 0;
				dodger->client->ps.saberMove = LS_NONE;
				G_Sound(dodger, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));
			}
		}
		return qtrue;
	}
	return qfalse;
}

static int hit_loc[MAX_SABER_VICTIMS];
static vec3_t saberHitLocation;
static qboolean hitDismember[MAX_SABER_VICTIMS];
static int hitDismemberLoc[MAX_SABER_VICTIMS];

void WP_SaberClearDamageForEntNum(gentity_t* attacker, const int entityNum, const int saberNum, const int bladeNum)
{
	float knock_back_scale = 0.0f;
	if (attacker && attacker->client)
	{
		if (!WP_SaberBladeUseSecondBladeStyle(&attacker->client->saber[saberNum], bladeNum)
			&& attacker->client->saber[saberNum].knockbackScale > 0.0f)
		{
			knock_back_scale = attacker->client->saber[saberNum].knockbackScale;
		}
		else if (WP_SaberBladeUseSecondBladeStyle(&attacker->client->saber[saberNum], bladeNum)
			&& attacker->client->saber[saberNum].knockbackScale2 > 0.0f)
		{
			knock_back_scale = attacker->client->saber[saberNum].knockbackScale2;
		}
	}

	for (int i = 0; i < numVictims; i++)
	{
		if (victimentity_num[i] == entityNum)
		{
			//hold on a sec, let's still do any accumulated knockback
			if (knock_back_scale)
			{
				gentity_t* victim = &g_entities[victimentity_num[i]];
				if (victim && victim->client)
				{
					vec3_t center = { 0 }, dir_to_center = { 0 };
					float knock_down_thresh_hold = 0.0f;
					const float knockback = knock_back_scale * totalDmg[i] * 0.5f;

					VectorAdd(victim->r.absmin, victim->r.absmax, center);
					VectorScale(center, 0.5, center);
					VectorSubtract(victim->r.currentOrigin, saberHitLocation, dir_to_center);
					VectorNormalize(dir_to_center);
					G_Throw(victim, dir_to_center, knockback);
					if (victim->client->ps.groundEntityNum != ENTITYNUM_NONE
						&& dir_to_center[2] <= 0)
					{
						//hit downward on someone who is standing on firm ground, so more likely to knock them down
						knock_down_thresh_hold = Q_irand(25, 50);
					}
					else
					{
						knock_down_thresh_hold = Q_irand(75, 125);
					}

					if (knockback > knock_down_thresh_hold)
					{
						G_Knockdown(victim, attacker, dir_to_center, 350, qtrue);
					}
				}
			}
			//now clear everything
			totalDmg[i] = 0; //no damage
			hit_loc[i] = HL_NONE;
			hitDismemberLoc[i] = HL_NONE;
			hitDismember[i] = qfalse;
			victimentity_num[i] = ENTITYNUM_NONE; //like we never hit him
		}
	}
}

/*
---------------------------------------------------------
Saber Slam Trace and Radius Damage
---------------------------------------------------------
*/
static qboolean WP_GetSaberBoltOrigin(gentity_t* ent, int saberNum, const char** boltNames, int boltCount, vec3_t outOrigin)
{
	if (ent == NULL)
	{
		return qfalse;
	}

	if (saberNum < 0 || saberNum > 1)
	{
		return qfalse;
	}

	void* saberGhoul = ent->client->weaponGhoul2[saberNum];
	if (saberGhoul == NULL)
	{
		return qfalse;
	}

	// ----------------------------------------------------------------------
	// Bolt name candidates
	// ----------------------------------------------------------------------
	const char* defaultNames[] =
	{
		"*blade1",
		"*blade2",
		"blade1",
		"blade2",
		"tag_blade1",
		"tag_blade2"
	};

	const char** names = boltNames;
	int namesCount = boltCount;

	if (names == NULL || boltCount == 0)
	{
		names = defaultNames;
		namesCount = (int)(sizeof(defaultNames) / sizeof(defaultNames[0]));
	}

	// ----------------------------------------------------------------------
	// Try each bolt name until one succeeds
	// ----------------------------------------------------------------------
	static int boltIndexCache[MAX_GENTITIES][2];
	static qboolean boltIndexInit = qfalse;
	if (!boltIndexInit)
	{
		memset(boltIndexCache, -1, sizeof(boltIndexCache));
		boltIndexInit = qtrue;
	}

	int boltIndex = boltIndexCache[ent->s.number][saberNum];

	if (boltIndex == -1)
	{
		for (int i = 0; i < namesCount; i++)
		{
			if (names[i] == NULL)
			{
				continue;
			}

			boltIndex = trap->G2API_AddBolt(saberGhoul, 0, names[i]);

			if (boltIndex != -1)
			{
				boltIndexCache[ent->s.number][saberNum] = boltIndex;
				break;
			}
		}
	}

	if (boltIndex == -1)
	{
		// Log the attempted names for easier debugging
		Com_Printf("WP_GetSaberBoltOrigin: no bolt found for ent %d saber %d\n", ent->s.number, saberNum);
		for (int i = 0; i < namesCount; i++)
		{
			if (names[i])
			{
				Com_Printf("  tried: %s\n", names[i]);
			}
		}
		return qfalse;
	}

	// ----------------------------------------------------------------------
	// Compute bolt matrix
	// ----------------------------------------------------------------------
	mdxaBone_t boltMatrix = { 0 };
	vec3_t angles = { 0 };
	vec3_t tmpOrigin = { 0 };

	VectorSet(angles, 0.0f, ent->r.currentAngles[YAW], 0.0f);

	trap->G2API_GetBoltMatrix(
		saberGhoul,
		0,
		boltIndex,
		&boltMatrix,
		angles,
		ent->r.currentOrigin,
		level.time,
		NULL,
		ent->modelScale);

	// Convert matrix to world-space origin
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tmpOrigin);
	VectorCopy(tmpOrigin, outOrigin);

	return qtrue;
}

static void G_PlayerSaberSmash(gentity_t* owner)
{
	// Basic null safety
	if (owner == NULL)
	{
		return;
	}

	if (owner->ghoul2 == NULL || owner->client == NULL)
	{
		return;
	}

	if (owner->client->weaponGhoul2[0] == NULL &&
		owner->client->weaponGhoul2[1] == NULL)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Bolt name candidates
	// ----------------------------------------------------------------------
	const char* bladeCandidates[] =
	{
		"*blade1",
		"*blade2"
	};

	vec3_t bladeOrigin = { 0 };

	// Try secondary saber first, then primary
	const int numBladeCandidates = (int)(sizeof(bladeCandidates) / sizeof(bladeCandidates[0]));

	qboolean gotBoltOrigin = qfalse;

	if (WP_GetSaberBoltOrigin(owner, 1, bladeCandidates, numBladeCandidates, bladeOrigin) == qtrue)
	{
		gotBoltOrigin = qtrue;
	}
	else if (WP_GetSaberBoltOrigin(owner, 0, bladeCandidates, numBladeCandidates, bladeOrigin) == qtrue)
	{
		gotBoltOrigin = qtrue;
	}

	if (gotBoltOrigin == qfalse)
	{
		// No blade bolt found on either saber
		return;
	}

	// ----------------------------------------------------------------------
	// Choose weapon ghoul (secondary if present, else primary)
	// ----------------------------------------------------------------------
	void* weaponGhoul = NULL;

	if (owner->client->weaponGhoul2[1] != NULL)
	{
		weaponGhoul = owner->client->weaponGhoul2[1];
	}
	else
	{
		weaponGhoul = owner->client->weaponGhoul2[0];
	}

	if (weaponGhoul == NULL)
	{
		return;
	}

	// Add bolt on chosen weapon ghoul
	const int boltIndex = trap->G2API_AddBolt(weaponGhoul, 0, bladeCandidates[0]);
	if (boltIndex == -1)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Move large objects off the stack (fixes MSVC C6262)
	// ----------------------------------------------------------------------
	static mdxaBone_t boltMatrix;                // ~16 KB
	static int        radius_ents[MAX_GENTITIES];

	vec3_t handle = { 0.0f, 0.0f, 0.0f };
	vec3_t bottom = { 0.0f, 0.0f, 0.0f };
	vec3_t angles = { 0 };
	trace_t trace = { 0 };

	const float radius = 300.0f;
	const float halfRad = radius * 0.5f;

	vec3_t mins = { 0.0f, 0.0f, 0.0f };
	vec3_t maxs = { 0.0f, 0.0f, 0.0f };
	vec3_t entDir = { 0 };

	// ----------------------------------------------------------------------
	// Compute bolt matrix (use owner->ghoul2 model index 2 as in your code)
	// ----------------------------------------------------------------------
	VectorSet(angles, 0.0f, owner->r.currentAngles[YAW], 0.0f);

	trap->G2API_GetBoltMatrix(
		owner->ghoul2,
		2,
		boltIndex,
		&boltMatrix,
		angles,
		owner->r.currentOrigin,
		level.time,
		NULL,
		owner->modelScale);

	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, handle);

	VectorCopy(handle, bottom);
	bottom[2] -= 256.0f; // deep enough to guarantee floor impact

	// ----------------------------------------------------------------------
	// Trace downward to find ground impact point
	// ----------------------------------------------------------------------
	trap->Trace(
		&trace,
		handle,
		vec3_origin,
		vec3_origin,
		bottom,
		owner->s.number,
		MASK_SHOT,
		qfalse,
		0,
		0);

	// ----------------------------------------------------------------------
	// Emit EV_SABER_SLAM at impact point with ground normal
	// ----------------------------------------------------------------------
	{
		gentity_t* te = G_TempEntity(trace.endpos, EV_SABER_SLAM);

		if (te != NULL)
		{
			// origin and normal
			VectorCopy(trace.endpos, te->s.origin);
			VectorCopy(trace.plane.normal, te->s.angles);

			// owner and saber info (for future use if needed)
			te->s.otherEntityNum = owner->s.number;
			te->s.otherentityNum2 = owner->s.number;
			te->s.weapon = owner->client->ps.weapon;
			te->s.legsAnim = 0;

			// eventParm can be used for strength tiers later
			te->s.eventParm = 1;
		}
	}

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
	const int maxRadiusEnts = 128;
	const int num_ents = trap->EntitiesInBox(mins, maxs, radius_ents, maxRadiusEnts);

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

		if (radius_ent == owner)
		{
			continue; // skip self
		}

		// ------------------------------------------------------------------
		// Breakables (non‑client entities)
		// ------------------------------------------------------------------
		if (radius_ent->client == NULL)
		{
			if (G_EntIsBreakable(radius_ent->s.number) == qtrue)
			{
				G_Damage(
					radius_ent,
					owner,
					owner,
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
		if ((radius_ent->client->ps.eFlags2 & EF2_HELD_BY_MONSTER) != 0)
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
			G_Damage(
				radius_ent,
				owner,
				owner,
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
			float throwStr = 10.0f + (radius - dist) * 0.25f;

			if (throwStr > 85.0f)
			{
				throwStr = 85.0f;
			}

			entDir[2] += 0.1f;
			VectorNormalize(entDir);

			G_Throw(radius_ent, entDir, throwStr);

			if (radius_ent->health > 0)
			{
				if (dist < halfRad ||
					radius_ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					G_Knockdown(radius_ent, owner, vec3_origin, 500, qtrue);
				}
			}
		}
	}
}

// SECTION 1 — Function header and variable setup
// ------------------------------------------------------------
// Behaviour preserved 100%. Only safety, clarity, and structure improved.
// ------------------------------------------------------------

qboolean WP_SaberTryStickInBody(gentity_t* owner, gentity_t* victim);
static qboolean WP_SaberTryStickInBodyDmg(gentity_t* owner, gentity_t* victim, int damage);
static qboolean WP_SaberThrowerIsYoda(const gentity_t* owner);
static qboolean WP_SaberStuckInBody(const gentity_t* saberEnt);
static qboolean WP_SaberBodyCanStick(const gentity_t* owner, const gentity_t* victim);
static void WP_SaberBodyNoCutThisHit(const gentity_t* victim);

// Single-hit rule (bug fix 2026-11-10, as SP): the victims each attacker has already hit in the current swing.
// This replaces client->saberHitEntityBitMask, an int shifted by entity number, which only worked for entities 0..31:
// from 32 on (every NPC) the shift was undefined behaviour and wrapped, so an NPC shared a bit with a player or bot
// (NPC 40 with client 8) and a hit on one blocked the damage to the other for the rest of the swing. The field is
// kept, unused.
#define MAX_SWING_VICTIMS 32
static short swingVictims[MAX_GENTITIES][MAX_SWING_VICTIMS];
static unsigned char swingVictimCount[MAX_GENTITIES];
// The saber move each attacker had at the last swing check. A change to an attack, start or transition move begins
// a new swing (see WP_SaberPositionUpdate).
static short swingLastMove[MAX_GENTITIES];

static void WP_SwingHitsReset(const gentity_t* ent)
{
	swingVictimCount[ent->s.number] = 0;
}

static qboolean WP_SwingAlreadyHit(const gentity_t* ent, const gentity_t* victim)
{
	for (int i = 0; i < swingVictimCount[ent->s.number]; i++)
	{
		if (swingVictims[ent->s.number][i] == victim->s.number)
		{
			return qtrue;
		}
	}
	return qfalse;
}

static void WP_SwingAddHit(const gentity_t* ent, const gentity_t* victim)
{
	if (swingVictimCount[ent->s.number] < MAX_SWING_VICTIMS && !WP_SwingAlreadyHit(ent, victim))
	{
		swingVictims[ent->s.number][swingVictimCount[ent->s.number]++] = (short)victim->s.number;
	}
}

static qboolean WP_HeldByVictim(const gentity_t* self, const gentity_t* victim)
{
	return self->client && victim && (self->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
		&& self->client->ps.hasLookTarget && self->client->ps.lookTarget == victim->s.number ? qtrue : qfalse;
}

static qboolean WP_ThrownSaberHitsDroidShield(const gentity_t* ent); // (2026-12-23)
static void WP_ThrownSaberOffDroidShield(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* droid, vec3_t pos,
	vec3_t normal);
/*
Missions: a player's thrown saber does to an NPC without a saber what one throw does in SP (2026-12-23). There the blade stays
in the body and cuts every 50 ms, a hundred each time: two or three cuts before a man reels out of it, ten to thirteen on a
hazard trooper or a rancor (measured). MP's saber drops at the first touch, so that one does them all, whether the blade finds
him first (CheckSaberDamage, it was 50) or the saber itself (WP_CheckThrownSaberDamaged, 30). Saber users parry it in both
games. How it flies stays MP's.
*/
#define SABER_THROWN_CUT_DAMAGE		100

static int WP_ThrownSaberCuts(const gentity_t* saber_owner, const gentity_t* victim)
{
	if (!G_IsMission() || saber_owner->s.number >= MAX_CLIENTS || saber_owner->r.svFlags & SVF_BOT
		|| !victim->client || victim->s.eType != ET_NPC || victim->s.weapon == WP_SABER || victim->health <= 0)
	{
		return 0;
	}
	switch (victim->client->NPC_class)
	{
	case CLASS_VEHICLE:
		return 0;
	case CLASS_HAZARD_TROOPER:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
		return 10;
	default:
		return 2;
	}
}

static void WP_ThrownSaberCutBody(gentity_t* saber_owner, gentity_t* victim, vec3_t dir, vec3_t point, const int cuts, int dflags)
{
	if (!(dflags & (DAMAGE_SABER_KNOCKBACK1 | DAMAGE_SABER_KNOCKBACK1_B2)))
	{
		dflags |= DAMAGE_NO_KNOCKBACK; // (as SP's)
	}
	for (int cut = 0; cut < cuts && victim->inuse && victim->client && victim->health > 0; cut++)
	{
		if (cut || cuts > 2)
		{
			// only the first cut can meet an arm or a hand, the others go through the body (and SP knows no places on the
			// big ones): no less damage for the place
			victim->client->g2LastSurfaceTime = 0;
		}
		G_Damage(victim, saber_owner, saber_owner, dir, point, SABER_THROWN_CUT_DAMAGE, dflags, MOD_SABER);
	}
	saber_owner->client->ps.saberAttackWound = level.time + 500; // (this throw is done with him)
}

// where on the model it hits: along its way, and if that passes beside the body, towards its middle at the saber's height.
// (The box trace to his origin found the hip or a leg, whatever was hit.) qfalse: the box it is
static qboolean WP_ThrownSaberModelPoint(const gentity_t* saberent, const gentity_t* victim, trace_t* tr)
{
	vec3_t blade_mins = { -8.0f, -8.0f, -8.0f };
	vec3_t blade_maxs = { 8.0f, 8.0f, 8.0f };
	vec3_t way = { 0 }, from = { 0 }, to = { 0 };
	trace_t model = *tr;

	VectorCopy(saberent->s.pos.trDelta, way);
	if (VectorNormalize(way) > 0.0f)
	{
		VectorMA(saberent->r.currentOrigin, -32.0f, way, from);
		VectorMA(saberent->r.currentOrigin, 96.0f, way, to);
		model.entityNum = victim->s.number;
		if (G_G2TraceCollide(&model, from, to, blade_mins, blade_maxs))
		{
			*tr = model;
			return qtrue;
		}
	}
	VectorCopy(saberent->r.currentOrigin, from);
	VectorCopy(victim->client->ps.origin, to);
	to[2] = Com_Clamp(victim->r.absmin[2] + 8.0f, victim->r.absmax[2] - 8.0f, from[2]);
	model = *tr;
	model.entityNum = victim->s.number;
	if (G_G2TraceCollide(&model, from, to, blade_mins, blade_maxs))
	{
		*tr = model;
		return qtrue;
	}
	return qfalse;
}

static QINLINE qboolean CheckSaberDamage(gentity_t* self, const int rSaberNum, const int rBladeNum, vec3_t saber_start, vec3_t saber_end, const int trMask)
{
	trace_t tr = { 0 };
	vec3_t dir = { 0 };
	vec3_t saber_tr_mins = { 0 }, saber_tr_maxs = { 0 };
	int self_saber_level = 0;
	int dmg = 0;
	qboolean idle_damage = qfalse;
	qboolean did_hit = qfalse;
	qboolean passthru = qfalse;
	int sabimpactdebounce = 0;
	int sabimpactentity_num = 0;
	qboolean saber_hit_wall = qfalse;
	gentity_t* blocker = NULL;

	// --- NULL SAFETY ---
	// This function assumes self and self->client are valid.
	// Adding these checks prevents crashes without changing gameplay.
	if (!self || !self->client)
	{
		return qfalse;
	}

	if (WP_IsScriptInvisible(self))
	{
		return qfalse; // (hidden by a script: his blade hits nothing)
	}

	if (rSaberNum == 0 && self->client->ps.saberInFlight && self->client->ps.saberEntityNum
		&& WP_SaberStuckInBody(&g_entities[self->client->ps.saberEntityNum]))
	{//the thrown saber is stuck in a body: its blade does no damage (Yoda's repeats its hit by itself, WP_SaberBallisticsThink)
		return qfalse;
	}

	int hasBounceFlag = (self->client->saber[rSaberNum].saberFlags & SFL_BOUNCE_ON_WALLS) ? 1 : 0;
	int cvarBounce = (g_SaberBounceOnWalls.integer != 0) ? 1 : 0;
	int inAttackPure = PM_SaberInAttackPure(self->client->ps.saberMove) ? 1 : 0;
	int isJumpMove = (self->client->ps.saberMove == LS_A_JUMP_T__B_ || self->client->ps.saberMove == LS_A_JUMP_PALP_) ? 1 : 0;
	int isSmashTorso = (self->client->ps.torsoAnim == BOTH_SMASHDOWN_SINGLE || self->client->ps.torsoAnim == BOTH_SMASHDOWN_SINGLE_MD9 ||
		self->client->ps.torsoAnim == BOTH_SMASHDOWN_STAFF ||
		self->client->ps.torsoAnim == BOTH_SMASHDOWN_DUAL) ? 1 : 0;
	int partialDamage = BG_SaberInPartialDamageMove(&self->client->ps, self->client->ps.torsoAnim) ? 1 : 0;

	// --- BOUNDS SAFETY ---
	// Prevent invalid saber index access.
	if (rSaberNum < 0 || rSaberNum >= MAX_SABERS ||
		rBladeNum < 0 || rBladeNum >= MAX_BLADES)
	{
		return qfalse;
	}

	if (!(self->client->ps.fd.forcePowersActive & 1 << FP_SPEED))
	{
		if (partialDamage) //if this is true dont do damage
		{
			return qfalse;
		}
	}

	// --- READABILITY IMPROVEMENT ---
	// Extracted constants for clarity.
	float saber_box_size = d_saberBoxTraceSize.value;
	const float hilt_radius = self->client->saber[rSaberNum].blade[rBladeNum].radius * 1.2f;
	const qboolean self_is_holding_block_button = ((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean self_active_blocking = ((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean self_m_blocking = ((self->client->ps.ManualBlockingFlags & (1 << MBF_PERFECTBLOCKING)) != 0) ? qtrue : qfalse;
	const qboolean saber_in_kill_move = PM_SaberInKillMove(self->client->ps.saberMove);

	// --- INITIALIZE TRACE STRUCT ---
	// Prevents undefined values in unused fields.
	Com_Memset(&tr, 0, sizeof(tr)); // make startsolid and entityNum well-defined

	// ------------------------------------------------------------
	// SECTION 2 — Saber-off logic, event flag resets, saber level,
	//              and saber trace box sizing
	// ------------------------------------------------------------

	// If sabers are off OR saberEntityNum is zero while not dual-wielding,
	// the original code returns qtrue to avoid interpolation issues.
	// Behaviour preserved exactly.
	if (BG_SabersOff(&self->client->ps) ||
		(!self->client->ps.saberEntityNum &&
			self->client->ps.fd.saber_anim_levelBase != SS_DUAL))
	{
		self->client->ps.saberBlocked = BLOCKED_NONE;
		return qtrue;
	}

	// Player-only logic (self->s.number == 0)
	// This clears saber event flags when attacking or when no events should persist.
	if (self->s.number == 0)
	{
		if (PM_SaberInAttack(self->client->ps.saberMove))
		{
			// Ensure the player is considered attacking, not blocking.
			self->client->ps.saberEventFlags &= ~SEF_PARRIED;
			self->client->ps.saberEventFlags &= ~SEF_DEFLECTED;
		}

		// Clear all saber event flags.
		self->client->ps.saberEventFlags &= ~SEF_EVENTS;
	}

	// Saber attack power level (unchanged behaviour)
	self_saber_level = g_saber_attack_power(self, WP_SaberAttacking(self));

	// ------------------------------------------------------------
	// SABER BLADE BOX SIZE CALCULATION
	// This determines the bounding box used for saber traces.
	// Behaviour preserved exactly; only formatting and clarity improved.
	// ------------------------------------------------------------

	if (self->client->ps.weaponTime <= 0)
	{
		// No active attack → no extended trace box.
		VectorClear(saber_tr_mins);
		VectorClear(saber_tr_maxs);
	}
	else if (self_is_holding_block_button ||
		self_active_blocking ||
		self_m_blocking ||
		PM_SaberInFullDamageMove(&self->client->ps, self->localAnimIndex))
	{
		// Blocking or full-damage moves use a larger trace box.
		saber_box_size += (d_saberBoxTraceSize.value + hilt_radius * 0.5f) * 3.0f;

		VectorSet(saber_tr_mins,
			-saber_box_size,
			-saber_box_size,
			-saber_box_size);

		VectorSet(saber_tr_maxs,
			saber_box_size * 3,
			saber_box_size * 3,
			saber_box_size * 4);
	}
	else
	{
		// Normal attack trace box.
		saber_box_size += self->client->saber[rSaberNum].blade[rBladeNum].radius * 0.5f;

		VectorSet(saber_tr_mins,
			-saber_box_size,
			-saber_box_size,
			-saber_box_size);

		VectorSet(saber_tr_maxs,
			saber_box_size * 3,
			saber_box_size * 3,
			saber_box_size * 3);
	}

	// ------------------------------------------------------------
	// SECTION 3 — Real trace call and early hit/miss handling
	// ------------------------------------------------------------

	// Perform the actual saber trace.
	// NOTE: g_real_trace now correctly takes const vec3_t parameters,
	// so this call is 100% warning‑free.
	const int real_trace_result = g_real_trace(
		self,
		&tr,
		saber_start,
		saber_tr_mins,
		saber_tr_maxs,
		saber_end,
		self->s.number,
		trMask,
		rSaberNum,
		rBladeNum
	);

	// If we missed entirely or only hit the world, treat it as a non‑blocked swing.
	if (real_trace_result == REALTRACE_MISS)
	{
		if (isSmashTorso)
		{
			// allow later floor/world heuristics to run
		}
		else
		{
			self->client->ps.saberBlocked = BLOCKED_NONE;
			return qtrue;
		}
	}

	// If the trace reached full length without hitting anything solid.
	if (tr.fraction == 1.0f && !tr.startsolid)
	{
		return qfalse;
	}

	// ------------------------------------------------------------
	// INITIAL DAMAGE DETERMINATION
	// Behaviour preserved exactly; only structure and readability improved.
	// ------------------------------------------------------------

	// Case 1: Saber is thrown and has hit something.
	if (self->client->ps.saberInFlight &&
		rSaberNum == 0 &&
		self->client->ps.saberAttackWound < level.time)
	{
		dmg = SABER_NORHITDAMAGE;
	}
	// Case 2: Full damage moves
	else if (PM_SaberInFullDamageMove(&self->client->ps, self->localAnimIndex))
	{
		if (g_saberRealisticCombat.integer)
		{
			if (g_saberRealisticCombat.integer > 1)
			{
				if (g_saberRealisticCombat.integer > 2)
				{
					if (PM_KickMove(self->client->ps.saberMove) ||
						PM_KickingAnim(self->client->ps.legsAnim) ||
						PM_KickingAnim(self->client->ps.torsoAnim))
					{
						dmg = SABER_NO_DAMAGE;
					}
					else if (saber_in_kill_move)
					{
						dmg = SABER_KILLDAMAGE;
					}
					else if (self->client->ps.saberMove == LS_PULL_ATTACK_STAB)
					{
						dmg = SABER_NORHITDAMAGE;
					}
					else
					{
						dmg = g_saberdebug.integer ? SABER_DEBUGTDAMAGE : SABER_MAXHITDAMAGE;
					}
				}
				else
				{
					if (PM_KickMove(self->client->ps.saberMove) ||
						PM_KickingAnim(self->client->ps.legsAnim) ||
						PM_KickingAnim(self->client->ps.torsoAnim))
					{
						dmg = SABER_NO_DAMAGE;
					}
					else if (saber_in_kill_move)
					{
						dmg = SABER_MAXHITDAMAGE;
					}
					else if (self->client->ps.saberMove == LS_PULL_ATTACK_STAB)
					{
						dmg = SABER_NORHITDAMAGE;
					}
					else
					{
						dmg = g_saberdebug.integer ? SABER_DEBUGTDAMAGE : SABER_SJEHITDAMAGE;
					}
				}
			}
			else
			{
				if (PM_KickMove(self->client->ps.saberMove) ||
					PM_KickingAnim(self->client->ps.legsAnim) ||
					PM_KickingAnim(self->client->ps.torsoAnim))
				{
					dmg = SABER_NO_DAMAGE;
				}
				else if (saber_in_kill_move)
				{
					dmg = SABER_MAXHITDAMAGE;
				}
				else if (self->client->ps.saberMove == LS_PULL_ATTACK_STAB)
				{
					dmg = SABER_NORHITDAMAGE;
				}
				else
				{
					dmg = g_saberdebug.integer ? SABER_DEBUGTDAMAGE : SABER_NORHITDAMAGE;
				}
			}
		}
		else
		{
			if (PM_KickMove(self->client->ps.saberMove) ||
				PM_KickingAnim(self->client->ps.legsAnim) ||
				PM_KickingAnim(self->client->ps.torsoAnim))
			{
				dmg = SABER_NO_DAMAGE;
			}
			else if (saber_in_kill_move)
			{
				dmg = SABER_MAXHITDAMAGE;
			}
			else if (self->client->ps.saberMove == LS_PULL_ATTACK_STAB)
			{
				dmg = SABER_NORHITDAMAGE;
			}
			else
			{
				dmg = g_saberdebug.integer ? SABER_DEBUGTDAMAGE : SABER_MINHITDAMAGE;
			}
		}
	}
	// Case 3: Transition damage moves
	else if (PM_SaberInTransitionDamageMove(&self->client->ps))
	{
		dmg = SABER_NONATTACK_DAMAGE;
		idle_damage = qtrue;
	}
	// Case 4: Blocking (no damage)
	else if ((self_is_holding_block_button ||
		self_active_blocking ||
		self_m_blocking ||
		self->client->ps.saberManualBlockingTime > level.time) &&
		!PM_SaberInSpecialAttack(self->client->ps.torsoAnim) &&
		!(self->r.svFlags & SVF_BOT))
	{
		dmg = SABER_NO_DAMAGE;
		idle_damage = qtrue;
	}
	// Case 5: Idle damage
	else
	{
		dmg = SABER_NONATTACK_DAMAGE;
		idle_damage = qtrue;
	}

	// ------------------------------------------------------------
	// EARLY EXIT IF DAMAGE IS ZERO
	// ------------------------------------------------------------
	if (!dmg)
	{
		// If we hit a client or a saber blade, treat as a hit.
		if (tr.entityNum < MAX_CLIENTS ||
			(g_entities[tr.entityNum].inuse &&
				(g_entities[tr.entityNum].r.contents & CONTENTS_LIGHTSABER)))
		{
			return qtrue;
		}

		return qfalse;
	}

	// (2026-12-23) as SP: a thrown saber is knocked away by the assassin droid's shield
	if (self->client->ps.saberInFlight && rSaberNum == 0 && self->client->ps.saberEntityNum > 0
		&& self->client->ps.saberEntityNum < ENTITYNUM_WORLD && tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD
		&& WP_ThrownSaberHitsDroidShield(&g_entities[tr.entityNum]))
	{
		WP_ThrownSaberOffDroidShield(&g_entities[self->client->ps.saberEntityNum], self, &g_entities[tr.entityNum],
			tr.endpos, tr.plane.normal);
		return qfalse;
	}

	// ------------------------------------------------------------
	// SECTION 4 — Damage scaling, limb penalties, class bonuses,
	//              direction vector, and wall-hit detection
	// ------------------------------------------------------------

	// If this is a real damaging hit (not idle damage), apply global and saber-specific scaling.
	if (dmg > SABER_NONATTACK_DAMAGE)
	{
		// Global damage scale
		dmg = (int)(dmg * g_saberDamageScale.value);

		// Saber-specific damage scale (primary blade)
		if (!WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].damageScale != 1.0f)
		{
			dmg = (int)ceilf(dmg * self->client->saber[rSaberNum].damageScale);
		}
		// Saber-specific damage scale (secondary blade)
		else if (WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].damageScale2 != 1.0f)
		{
			dmg = (int)ceilf(dmg * self->client->saber[rSaberNum].damageScale2);
		}

		// Broken limb penalty
		if ((self->client->ps.brokenLimbs & (1 << BROKENLIMB_RARM)) ||
			(self->client->ps.brokenLimbs & (1 << BROKENLIMB_LARM)))
		{
			dmg = (int)(dmg * 0.3f);

			// Ensure minimum damage stays above idle threshold
			if (dmg <= SABER_NONATTACK_DAMAGE)
			{
				dmg = SABER_NONATTACK_DAMAGE + 1;
			}
		}
	}

	// Jedi Master bonus (double damage)
	if (dmg > SABER_NONATTACK_DAMAGE && self->client->ps.isJediMaster)
	{
		dmg *= 2;
	}

	// Siege class bonus (double damage)
	if (dmg > SABER_NONATTACK_DAMAGE &&
		level.gametype == GT_SIEGE &&
		self->client->siegeClass != -1 &&
		(bgSiegeClasses[self->client->siegeClass].classflags & (1 << CFL_MORESABERDMG)))
	{
		dmg *= 2;
	}

	// The blade of a cutscene's actor who is not striking touches another one and nothing happens, as SP (WP_SaberDamageTrace:
	// contact counts only in WEAPON_FIRING). Two actors who hold their blades crossed were thrown out of the script's
	// animation into a broken parry, with a clash flare over the whole picture (2026-12-22). The same for the blade of a
	// player whom the scene keeps out of the picture: he stands where an actor stands, and touches him a moment before the
	// camera is on. Sparks, sound and flare, but still no parry, when the script asks for them (SP G_InCinematicSaberAnim:
	// SET_SABERCOLLISIONS, BOTH_CIN_16 / 17)
	const gentity_t* touched = tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD ? &g_entities[tr.entityNum] : NULL;
	if (touched && !touched->client && touched->r.contents & CONTENTS_LIGHTSABER && touched->r.ownerNum >= 0
		&& touched->r.ownerNum < ENTITYNUM_WORLD)
	{
		touched = &g_entities[touched->r.ownerNum]; // (the blade's own entity)
	}
	// An actor who is struck does not parry either (SP: G_NPCCinematicNoBlock in the parries), but the blow sparks.
	const qboolean scene_touch = idle_damage && (in_camera || WP_NPCCinematicNoBlock(self))
		|| WP_NPCCinematicNoBlock(touched) ? qtrue : qfalse;
	const qboolean scene_wanted = scene_touch && self->NPC && self->NPC->behaviorState == BS_CINEMATIC
		&& (self->client->saberCollisions || self->client->ps.torsoAnim == BOTH_CIN_16
			|| self->client->ps.torsoAnim == BOTH_CIN_17) ? qtrue : qfalse;
	const qboolean scene_sparks = scene_wanted || !idle_damage ? qtrue : qfalse;

	// ------------------------------------------------------------
	// Direction vector for knockback and damage application
	// ------------------------------------------------------------
	VectorSubtract(saber_end, saber_start, dir);
	VectorNormalize(dir);

	// ------------------------------------------------------------
	// Wall hit detection
	// ------------------------------------------------------------

	gentity_t* hitEnt = &g_entities[tr.entityNum];

	if (real_trace_result == REALTRACE_HIT_WORLD ||
		tr.entityNum == ENTITYNUM_WORLD ||
		tr.entityNum < 0 ||
		tr.entityNum >= MAX_GENTITIES ||
		tr.startsolid != 0 || //this still crashes the game when i smashdown on breakable objects.
		(tr.entityNum >= 0 && tr.entityNum < MAX_GENTITIES &&
			g_entities[tr.entityNum].s.eType == ET_TERRAIN))
	{
		// world/wall hit
		self->client->ps.saberEventFlags |= SEF_HITWALL;
		saber_hit_wall = qtrue;
	}
	else
	{
		if (hitEnt->takedamage ||
			hitEnt->s.eType == ET_MOVER ||
			hitEnt->s.modelindex ||
			hitEnt->s.eType == ET_ITEM ||
			hitEnt->s.eType == ET_GENERAL)
		{
			// breakable / interactive object
			self->client->ps.saberEventFlags |= SEF_HITOBJECT;
			saber_hit_wall = qfalse;
		}
		else
		{
			// fallback to wall behavior
			self->client->ps.saberEventFlags |= SEF_HITWALL;
			saber_hit_wall = qtrue;
		}
	}

	// A damaging saber swing knocks the nearest physics thing along the blade's travel - not a thrown saber (Jace
	// 2026-12-18: it bounces off a crate, sticks in it or breaks it as before the physics)
	if (dmg > SABER_NONATTACK_DAMAGE && !self->client->ps.saberInFlight)
	{
		const bladeInfo_t* swung = &self->client->saber[rSaberNum].blade[rBladeNum];
		vec3_t tip_now = { 0 }, tip_before = { 0 }, swing = { 0 };
		VectorMA(swung->muzzlePoint, swung->lengthMax, swung->muzzleDir, tip_now);
		VectorMA(swung->muzzlePointOld, swung->lengthMax, swung->muzzleDirOld, tip_before);
		VectorSubtract(tip_now, tip_before, swing);
		if (VectorLengthSquared(swing) < 1.0f)
		{
			VectorCopy(dir, swing);
		}
		G_ThingSaberBlade(self, saber_start, saber_end, swing);
	}

	// ------------------------------------------------------------
	// CASE 1 — Hit a damageable entity (player or NPC)
	// ------------------------------------------------------------
	if (hitEnt->takedamage &&
		(hitEnt->health > 0 || !(hitEnt->s.eFlags & EF_DISINTEGRATION)) &&
		tr.entityNum != self->s.number &&
		hitEnt->inuse)
	{
		blocker = hitEnt;

		// Duel protection: cannot hit someone not in your duel
		if (hitEnt->client &&
			hitEnt->client->ps.duelInProgress &&
			hitEnt->client->ps.duelIndex != self->s.number)
		{
			return qfalse;
		}

		if (self->client->ps.duelInProgress &&
			self->client->ps.duelIndex != hitEnt->s.number)
		{
			return qfalse;
		}

		// Check if the defender must block this attack
		if (wp_saber_must_block(blocker, self, qfalse, tr.endpos, rSaberNum, rBladeNum))
		{
			// Debug print (unchanged behaviour)
			if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_CYAN "Players Blocking starts here 1\n");
			}

			// Defender blocks → attacker is parried
			did_hit = qfalse;

			if (!scene_touch)
			{
				// Blocker performs parry behaviour
				sab_beh_block_vs_attack(blocker, self, rSaberNum, rBladeNum, tr.endpos);

				// Attacker bounces off the block
				sab_beh_attack_vs_block(self, blocker, rSaberNum, rBladeNum, tr.endpos);
			}
			else if (!scene_sparks)
			{
				blocker = NULL;
			}
		}
		else
		{
			// Defender did NOT block → this is a real hit
			did_hit = qtrue;
			blocker = NULL;
		}
	}

	// ------------------------------------------------------------
	// CASE 2 — Hit a lightsaber blade (saber-on-saber collision)
	// ------------------------------------------------------------
	else if ((hitEnt->r.contents & CONTENTS_LIGHTSABER) &&
		hitEnt->r.contents != -1 &&
		hitEnt->inuse)
	{
		blocker = &g_entities[hitEnt->r.ownerNum];

		// Invalid saber owner → ignore
		if (!blocker->inuse || !blocker->client)
		{
			return qfalse;
		}

		// Duel protection
		if (blocker->client->ps.duelInProgress &&
			blocker->client->ps.duelIndex != self->s.number)
		{
			return qfalse;
		}

		if (self->client->ps.duelInProgress &&
			self->client->ps.duelIndex != blocker->s.number)
		{
			return qfalse;
		}

		// Saber is thrown and we hit it → deactivate it
		if (blocker->client->ps.saberInFlight &&
			!wp_using_dual_saber_as_primary(&blocker->client->ps))
		{
			WP_saberCheckKnockdown_Smashed(hitEnt, blocker, self, dmg);
			blocker = NULL;
		}
		else if (real_trace_result == REALTRACE_SABERBLOCKHIT || real_trace_result == REALTRACE_HIT)
		{
			// Fake saber hit used for bounding-box saber blocking
			// (the script's sparks come whenever the blades cross, as SP: "cinematic saber anims always intersect")
			if (scene_wanted || wp_saber_must_block(blocker, self, qfalse, tr.endpos, -1, -1))
			{
				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_CYAN "REALTRACE Blocking starts here 1\n");
				}

				did_hit = qfalse;

				if (!scene_touch)
				{
					// Blocker parries
					sab_beh_block_vs_attack(blocker, self, rSaberNum, rBladeNum, tr.endpos);

					// Attacker bounces
					sab_beh_attack_vs_block(self, blocker, rSaberNum, rBladeNum, tr.endpos);
				}
				else if (!scene_sparks)
				{
					blocker = NULL;
				}
			}
			else
			{
				did_hit = qtrue;
				blocker = NULL;
			}
		}
	}

	// ------------------------------------------------------------
	// CASE 3 — Hit the world (wall, terrain)
	// ------------------------------------------------------------
	else if (real_trace_result == REALTRACE_HIT_WORLD)
	{
		did_hit = qtrue;
		blocker = NULL;
	}

	// ------------------------------------------------------------
	// CASE 4 — Missed entirely
	// ------------------------------------------------------------
	else if (real_trace_result == REALTRACE_MISS)
	{
		did_hit = qfalse;
		blocker = NULL;
	}

	// ------------------------------------------------------------
	// SABER IMPACT DEBOUNCE LOGIC
	// Prevents repeated hits on the same entity too quickly.
	// ------------------------------------------------------------

	sabimpactdebounce = idle_damage ?
		g_saberDmgDelay_Idle.integer :
		g_saberDmgDelay_Wound.integer;

	sabimpactentity_num = blocker ?
		blocker->client->ps.saberEntityNum :
		tr.entityNum;

	// If we recently hit this same entity/blade, skip
	if (self->client->sabimpact[rSaberNum][rBladeNum].entityNum == sabimpactentity_num &&
		level.time - self->client->sabimpact[rSaberNum][rBladeNum].Debounce < sabimpactdebounce)
	{
		// If last impact was saber-on-saber
		if (self->client->sabimpact[rSaberNum][rBladeNum].bladeNum != -1 ||
			self->client->sabimpact[rSaberNum][rBladeNum].saberNum != -1)
		{
			if (blocker &&
				self->client->sabimpact[rSaberNum][rBladeNum].bladeNum == self->client->lastBladeCollided &&
				self->client->sabimpact[rSaberNum][rBladeNum].saberNum == self->client->lastSaberCollided)
			{
				return qtrue;
			}
		}
		else
		{
			// Last impact was this saber
			return qtrue;
		}
	}

	// ------------------------------------------------------------
	// SABER CLASH EFFECT SETUP
	// ------------------------------------------------------------
	if (blocker)
	{
		saberDoClashEffect = qtrue;
		VectorCopy(tr.endpos, saberClashPos);
		VectorCopy(tr.plane.normal, saberClashNorm);
		saberClashEventParm = 1;
		saberClashBlocker = blocker->s.number;

		// Only lock view if one player is in an attack move
		if (!idle_damage || PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex))
		{
			saberClashOther = blocker->s.number;
		}
		else
		{
			saberClashOther = -1;
		}
	}
	// ------------------------------------------------------------
	// SECTION 6 — Damage application, beskar, knockback, bounce logic
	// ------------------------------------------------------------

	if (did_hit &&
		(!OnSameTeam(self, hitEnt) || g_friendlySaber.integer))
	{
		int dflags = 0;
		gentity_t* victim = hitEnt;

		// --------------------------------------------------------
		// SINGLE-HIT ENFORCEMENT
		// --------------------------------------------------------
		// Checked first (bug fix 2026-11-10, as SP): the dodge, beskar bounce, hit-confirm and interrupt rules below must
		// happen once per victim per swing. They ran before this check, i.e. on every frame of contact.
		if (WP_SwingAlreadyHit(self, victim) && !WP_HeldByVictim(self, victim))
		{
			if (!PM_SaberInKata(self->client->ps.saberMove) &&
				!PM_SaberInKillMove(self->client->ps.saberMove) &&
				self->client->ps.saberLockTime < level.time)
			{ // If we already hit this entity, and we're not in a kata or kill move, don't hit again
				// Already hit this player with this saber swing → skip
				if (g_HitTracking.integer && (victim->r.svFlags & SVF_BOT || victim->NPC))
				{
					Com_Printf(S_COLOR_RED "Single-hit enforcement: skip if already damaged this swing\n");
				}
				DebounceSaberImpact(self, blocker, rSaberNum, rBladeNum, sabimpactentity_num);
				return qtrue;
			}
		}

		// Random index for beskar impact sound
		const int index = Q_irand(1, 3);

		// --------------------------------------------------------
		// SABER DODGE CHECK
		// --------------------------------------------------------
		if (dmg <= SABER_NONATTACK_DAMAGE ||
			G_DoSaberDodge(victim, self, tr.endpos, -1, &dmg, MOD_SABER))
		{
			self->client->ps.saberIdleWound = level.time + 350;

			// Add saber impact debounce
			DebounceSaberImpact(self, blocker, rSaberNum, rBladeNum, sabimpactentity_num);
			return qtrue;
		}

		// --------------------------------------------------------
		// BESKAR ARMOUR HANDLING
		// --------------------------------------------------------
		if ((victim->flags & FL_SABERDAMAGE_RESIST) && !Q_irand(0, 1))
		{
			dflags |= DAMAGE_NO_DAMAGE;

			G_Beskar_Attack_Bounce(self, victim);
			G_Sound(victim, CHAN_BODY, G_SoundIndex(va("sound/weapons/impacts/beskar_impact%d.mp3", index)));
		}

		// Perfect parry (SJE SP item 287, MP port 2026-11-09; DH: a perfect parry costs block points, never shield). The
		// perfect block code (sab_beh_attack_vs_block / sab_beh_block_vs_attack, w_saberblocking.c) takes the attacker's
		// block points, gives the riposte window (g_saberPerfectParry) and clears the damage of the parried hit. A second
		// perfect parry here zeroed every hit while the ATTACKER's own perfect-block timing flag was up, took 10 shield
		// (STAT_ARMOR) from him and stunned him 350 ms: removed. The defender's flag is only read now, so a hit on a
		// perfect-blocking defender doesn't count for the hit-confirm.
		const qboolean perfectParry = victim->client &&
			(victim->client->ps.ManualBlockingFlags & (1 << MBF_PERFECTBLOCKING)) != 0 ? qtrue : qfalse;
		// Hit-confirm chain boost (g_saberHitConfirm, default 0 since 2026-11-09): landing a hit speeds up the next
		// chain swing
		if (g_saberHitConfirm.integer && !perfectParry && !(dflags & DAMAGE_NO_DAMAGE) && victim->client)
		{
			// reduce weaponTime to let the next swing chain faster
			self->client->ps.weaponTime = (int)(self->client->ps.weaponTime * 0.5f);
			if (self->client->ps.weaponTime < 50)
				self->client->ps.weaponTime = 50;
		}

		// Startup wind-up interrupt (g_saberHitConfirm, default 0 since 2026-11-09): a hit on a victim who is starting
		// an attack bypasses armor and cancels his swing
		if (g_saberHitConfirm.integer &&
			victim->client &&
			!perfectParry &&
			PM_SaberInAttack(victim->client->ps.saberMove) &&
			victim->client->ps.weaponstate == WEAPON_FIRING)
		{
			dflags |= DAMAGE_NO_ARMOR;
			victim->client->ps.saberAttackChainCount = 0;
			victim->client->ps.saberMove = LS_READY;
			victim->client->ps.weaponstate = WEAPON_IDLE;
		}

		// --------------------------------------------------------
		// DISMEMBERMENT FLAGS
		// --------------------------------------------------------
		// a blunt weapon (saber file "noDismemberment") cuts a dead NPC no further. The test was the wrong way round: only
		// those weapons did, and no normal blade could, as it can in SP (2026-12-23)
		if (!WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].saberFlags2 & SFL2_NO_DISMEMBERMENT)
		{
			dflags |= DAMAGE_NO_DISMEMBER;
		}

		if (WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].saberFlags2 & SFL2_NO_DISMEMBERMENT2)
		{
			dflags |= DAMAGE_NO_DISMEMBER;
		}

		// --------------------------------------------------------
		// KNOCKBACK FLAGS
		// --------------------------------------------------------
		if (!WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].knockbackScale > 0.0f)
		{
			dflags |= (rSaberNum < 1) ?
				DAMAGE_SABER_KNOCKBACK1 :
				DAMAGE_SABER_KNOCKBACK2;
		}

		if (WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].knockbackScale > 0.0f)
		{
			dflags |= (rSaberNum < 1) ?
				DAMAGE_SABER_KNOCKBACK1_B2 :
				DAMAGE_SABER_KNOCKBACK2_B2;
		}

		// --------------------------------------------------------
		// WALL DAMAGE SCALING (unchanged)
		// --------------------------------------------------------
		if (!victim->client)
		{
			float damage = dmg * g_saberWallDamageScale.value;
			dmg = (int)damage;
		}

		// --------------------------------------------------------
		// CAMERA SHAKE + SABER BOUNCE (heavy hits only)
		// --------------------------------------------------------
		if (dmg >= SABER_TRANSITION_DAMAGE)
		{
			if (!(self->r.svFlags & SVF_BOT) && victim->health >= 1)
			{
				CGCam_BlockShakeMP(self->s.origin, self, 0.25f, 100);
				G_SaberBounce(self, victim);
			}
		}

		// --------------------------------------------------------
		// Tracking damage to player
		// --------------------------------------------------------

		if (!PM_SaberInKata(self->client->ps.saberMove) &&
			!PM_SaberInKillMove(self->client->ps.saberMove) &&
			self->client->ps.saberLockTime < level.time)
		{ // If we already hit this entity, and we're not in a kata or kill move, don't hit again
			if (g_HitTracking.integer && (victim->r.svFlags & SVF_BOT || victim->NPC))
			{
				Com_Printf(S_COLOR_RED "Tracking damage to player %d\n", victim->s.number);
			}
			WP_SwingAddHit(self, victim);
		}

		// --------------------------------------------------------
		// APPLY DAMAGE
		// --------------------------------------------------------
		const qboolean vic_was_alive = victim->health > 0 ? qtrue : qfalse;
		const int vic_health_before = victim->health;
		if (vic_was_alive && rSaberNum == 0 && self->client->ps.saberInFlight && self->client->ps.saberEntityNum
			&& WP_SaberBodyCanStick(self, victim))
		{// the thrown saber sticks in the body if this hit kills: a normal death, no saber cut or ragdoll (DH 2026-11-01)
			WP_SaberBodyNoCutThisHit(victim);
		}
		{
			// the blade and its swing, so a killing hit can cut the body where the blade touched (g_combat.c G_SaberSlice)
			const bladeInfo_t* blade = &self->client->saber[rSaberNum].blade[rBladeNum];
			const float len = blade->lengthMax > 0.0f ? blade->lengthMax : 40.0f;
			vec3_t tip = { 0 }, tip_old = { 0 }, swing = { 0 };
			VectorMA(blade->muzzlePoint, len, blade->muzzleDir, tip);
			VectorMA(blade->muzzlePointOld, len, blade->muzzleDirOld, tip_old);
			VectorSubtract(tip, tip_old, swing);
			if (VectorLengthSquared(swing) < 1.0f && self->client->olderIsValid)
			{
				VectorSubtract(self->client->lastSaberBase_Always, self->client->olderSaberBase, swing);
			}
			G_SaberSliceSetHit(victim, tr.endpos, swing, dir, (saber_tr_maxs[0] - saber_tr_mins[0]) * 0.5f);
		}
		if (WP_HeldByVictim(self, victim) && victim->s.number >= MAX_CLIENTS && victim->client
			&& victim->client->NPC_class == CLASS_WAMPA && !(dflags & DAMAGE_NO_DAMAGE))
		{
			dmg = 1731;
		}
		const int cuts = self->client->ps.saberInFlight && rSaberNum == 0 && !(dflags & DAMAGE_NO_DAMAGE)
			&& self->client->ps.saberAttackWound < level.time ? WP_ThrownSaberCuts(self, victim) : 0; // (missions)
		if (cuts)
		{
			dmg = SABER_THROWN_CUT_DAMAGE;
			WP_ThrownSaberCutBody(self, victim, dir, tr.endpos, cuts, dflags);
		}
		else
		{
			G_Damage(victim, self, self, dir, tr.endpos, dmg, dflags, MOD_SABER);
		}

		if (vic_was_alive && rSaberNum == 0 && self->client->ps.saberInFlight && self->client->ps.saberEntityNum
			&& (victim->health <= 0 || (victim->health < vic_health_before && WP_SaberThrowerIsYoda(self))))
		{// the thrown saber killed (or Yoda's throw did damage): it sticks in the body
			WP_SaberTryStickInBodyDmg(self, victim, dmg);
		}

		// Saber-specific hit behaviour
		if (isSmashTorso == qfalse)  // suppress normal hit FX during smashdown floor impact
		{
			wp_saber_specific_do_hit(self, rSaberNum, rBladeNum, victim, tr.endpos, tr.plane.normal, dir, dmg);
		}

		// If the victim died, prevent saber bounce passthrough
		if (victim->health <= 0 && !isSmashTorso)
		{
			passthru = qtrue;
		}

		// --------------------------------------------------------
		// EVENT FLAGS FOR JEDI AI
		// --------------------------------------------------------
		if (victim->client)
		{
			if (self->enemy && self->enemy == victim)
			{
				self->client->ps.saberEventFlags |= SEF_HITENEMY;
			}
			else
			{
				self->client->ps.saberEventFlags |= SEF_HITOBJECT;
			}
		}
	}

	// ------------------------------------------------------------
	// SABER-IN-FLIGHT SPECIAL CASE
	// ------------------------------------------------------------
	if (self->client->ps.saberInFlight &&
		!wp_using_dual_saber_as_primary(&self->client->ps))
	{
		WP_saberCheckKnockdown_Smashed(&g_entities[self->client->ps.saberEntityNum], self, blocker, dmg);
	}
	else
	{
		// --------------------------------------------------------
		// SABER LOCK CHANCE
		// --------------------------------------------------------
		if (blocker && blocker->inuse && blocker->client)
		{
			if (dmg > SABER_NONATTACK_DAMAGE ||
				PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex))
			{
				if (WP_SaberLockChance(qfalse)) // 2026-11-10: g_saberLockRandomNess (w_saberblocking.c), with g_saberLockFactor
				{
					if (WP_SabersCheckLock(self, blocker))
					{
						self->client->ps.userInt3 |= (1 << FLAG_SABERLOCK_ATTACKER);
						self->client->ps.saberBlocked = BLOCKED_NONE;
						blocker->client->ps.saberBlocked = BLOCKED_NONE;

						DebounceSaberImpact(self, blocker, rSaberNum, rBladeNum, sabimpactentity_num);
						return qtrue;
					}
				}
			}
		}

		// --------------------------------------------------------
		// SABER BOUNCE LOGIC
		// --------------------------------------------------------
		if (!passthru)
		{
			if (saber_hit_wall)
			{
				// Bounce on wall if allowed - a floor does not bounce (as SP: a swing into the floor goes on as when the
				// bounce is off)
				if ((hasBounceFlag || cvarBounce == 1) &&
					(inAttackPure || isJumpMove) &&
					(tr.startsolid || tr.plane.normal[2] < MIN_WALK_NORMAL))
				{
					WP_SaberBounceOnWallSound(self, rSaberNum, rBladeNum);
					self->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
					self->client->ps.saberBounceMove =
						LS_D1_BR + (saberMoveData[self->client->ps.saberMove].startQuad - Q_BR);
				}
				// Reflect from wall while blocking
				else if (((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) &&
					(inAttackPure == qfalse) &&
					(PM_CrouchAnim(self->client->ps.legsAnim) == qfalse) &&
					(PM_WalkingAnim(self->client->ps.legsAnim) == qfalse) &&
					(PM_RunningAnim(self->client->ps.legsAnim) == qfalse) &&
					(self->client->buttons & BUTTON_WALKING) &&
					!(self->r.svFlags & SVF_BOT))
				{
					self->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
					self->client->ps.saberBounceMove =
						LS_D1_BR + (saberMoveData[self->client->ps.saberMove].startQuad - Q_BR);
				}
				else if ((isSmashTorso == qtrue) && (partialDamage == qfalse))
				{
					if (self->client->ps.saberSmashTriggered == qfalse)
					{
						G_PlayerSaberSmash(self);
						self->client->ps.saberSmashTriggered = qtrue;
					}
				}
			}
			else
			{
				// Normal bounce (not idle)
				if ((!idle_damage) && // if this is idle damage, don't bounce
					(!PM_SaberInNonIdleDamageMove(&self->client->ps, self->localAnimIndex))) // if this is a full damage move, don't bounce
				{
					if (!(self->client->ps.saberLockTime >= level.time || // if this is a saber lock, don't bounce
						(blocker && blocker->inuse && blocker->client && !PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex) && // if the defender is not in a non-idle damage move, don't bounce
							blocker->client->ps.saberBlocked == BLOCKED_NONE))) // if the defender is not blocking, don't bounce
					{
						self->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE; // bounce off the defender
					}
				}
			}
		}
	}

	// ------------------------------------------------------------
	// DEFENDER ANIMATIONS
	// ------------------------------------------------------------
	if (blocker && blocker->inuse && blocker->client)
	{
		// If the defender was in a damaging move, not in a saberlock,
		// and the attacker reacted (or was in an attack move),
		// then the defender should also bounce.
		if (PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex) &&
			blocker->client->ps.saberLockTime < level.time &&
			(self->client->ps.saberBlocked != BLOCKED_NONE || !idle_damage))
		{
			blocker->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
		}
	}

	// ------------------------------------------------------------
	// FINAL: Add saber impact debounce and return
	// ------------------------------------------------------------
	DebounceSaberImpact(self, blocker, rSaberNum, rBladeNum, sabimpactentity_num);
	return qtrue;
}

qboolean PM_SaberInTransitionAny(int move);
qboolean WP_ForcePowerUsable(const gentity_t* self, forcePowers_t forcePower);
qboolean InFOV3(vec3_t spot, vec3_t from, vec3_t fromAngles, int hFOV, int vFOV);
qboolean Jedi_WaitingAmbush(const gentity_t* self);
void Jedi_Ambush(gentity_t* self);
evasionType_t jedi_saber_block_go(gentity_t* self, usercmd_t* cmd, vec3_t p_hitloc, vec3_t phit_dir,
	const gentity_t* incoming,
	float dist);
void NPC_SetLookTarget(const gentity_t* self, int entNum, int clear_time);
int blockedfor_quad(int quad);
int invert_quad(int quad);
extern qboolean Rosh_BeingHealed(const gentity_t* self);
extern qboolean WP_ComputerSaberistBlocking(const gentity_t* ent);

static qboolean wp_npc_in_normal_ai(const gentity_t* ent)
{
	if (!ent->NPC)
	{
		return qfalse;
	}
	const bState_t state = ent->NPC->tempBehavior != BS_DEFAULT ? ent->NPC->tempBehavior
		: ent->NPC->behaviorState == BS_DEFAULT ? ent->NPC->defaultBehavior : ent->NPC->behaviorState;
	switch (state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_INVESTIGATE:
	case BS_DEFAULT:
	case BS_FOLLOW_LEADER:
	case BS_FOLLOW_OVERRIDE:
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean WP_NPCCinematicNoBlock(const gentity_t* ent)
{
	if (!ent || !ent->client || !ent->NPC || ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
	{
		return qfalse;
	}
	return in_camera || ent->NPC->behaviorState == BS_CINEMATIC ? qtrue : qfalse;
}

static qboolean wp_npc_thrown_saber(const gentity_t* ent, const gentity_t* owner)
{
	return !ent->client && !(ent->s.eFlags & EF_NODRAW) && owner && owner->inuse && owner->client
		&& owner->client->ps.saberEntityNum == ent->s.number && owner->client->ps.saberInFlight
		&& !BG_SabersOff(&owner->client->ps) && (owner->health > 0 || g_saberRealisticCombat.integer >= 2)
		? qtrue : qfalse;
}

static qboolean wp_npc_not_ally(const gentity_t* self, const gentity_t* owner)
{
	return !owner || !owner->client || owner->client->playerTeam != self->client->playerTeam ? qtrue : qfalse;
}

static void wp_saber_start_missile_block_check_npc(gentity_t* self)
{
	static int entity_list[MAX_GENTITIES];
	vec3_t mins = { 0 }, maxs = { 0 }, forward = { 0 }, trace_to = { 0 }, ent_dir = { 0 };
	trace_t tr = { 0 };
	gentity_t* incoming = NULL;
	const float radius = 256.0f;
	const int npc_class = self->client->NPC_class;
	const qboolean boba_like = npc_class == CLASS_BOBAFETT || npc_class == CLASS_MANDO
		|| npc_class == CLASS_JANGO || npc_class == CLASS_JANGODUAL;
	qboolean dodge_only_sabers = qfalse;
	float closest_dist = radius;

	if ((self->NPC->scriptFlags & SCF_IGNORE_ALERTS) || self->health <= 0 || PM_InKnockDown(&self->client->ps)
		|| PM_SuperBreakLoseAnim(self->client->ps.torsoAnim) || PM_SuperBreakWinAnim(self->client->ps.torsoAnim)
		|| Rosh_BeingHealed(self))
	{
		return;
	}
	if (npc_class == CLASS_ROCKETTROOPER)
	{
		if (self->client->ps.groundEntityNum != ENTITYNUM_NONE || Q_irand(0, 4 - g_npcspskill.integer))
		{
			return;
		}
		dodge_only_sabers = Q_irand(0, 1) ? qtrue : qfalse;
	}
	if (boba_like && Q_irand(0, 2 - g_npcspskill.integer))
	{
		return;
	}
	if (!boba_like && (npc_class != CLASS_REBORN || self->s.weapon == WP_SABER)
		&& (npc_class != CLASS_ROCKETTROOPER || self->NPC->rank < RANK_LT))
	{
		if (self->client->ps.weapon != WP_SABER || self->client->ps.saberInFlight
			|| (self->client->saber[0].saberFlags & SFL_NOT_ACTIVE_BLOCKING)
			|| self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1
			|| self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] > level.time
			|| self->client->ps.fd.forcePowersActive & ((1 << FP_LIGHTNING) | (1 << FP_LIGHTNING_STRIKE)
				| (1 << FP_DRAIN) | (1 << FP_PUSH) | (1 << FP_GRIP) | (1 << FP_GRASP)))
		{
			return;
		}
	}
	vec3_t yaw_angles = { 0, self->client->ps.viewangles[YAW], 0 };
	AngleVectors(yaw_angles, forward, NULL, NULL);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - radius;
		maxs[i] = self->r.currentOrigin[i] + radius;
	}
	const int count = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* missile = &g_entities[entity_list[i]];
		gentity_t* owner;
		vec3_t dir = { 0 }, missile_dir = { 0 };
		if (missile == self || !missile->inuse || missile->r.ownerNum == self->s.number)
		{
			continue;
		}
		owner = missile->r.ownerNum >= 0 && missile->r.ownerNum < ENTITYNUM_WORLD
			? &g_entities[missile->r.ownerNum] : NULL;
		const qboolean thrown_saber = wp_npc_thrown_saber(missile, owner);
		if (dodge_only_sabers && !thrown_saber)
		{
			continue;
		}
		// (2026-12-23) a saber knocked out of a hand is a missile too (WP_saberKnockDown), also while it lies on the floor:
		// the duelists around it parried it like a shot, three times a second. SP reacts to a saber in flight only
		if ((missile->s.eType != ET_MISSILE && !(missile->s.eFlags & EF_MISSILE_STICK) || missile->s.weapon == WP_SABER)
			&& !thrown_saber)
		{
			continue;
		}
		VectorSubtract(missile->r.currentOrigin, self->r.currentOrigin, dir);
		const float dist = VectorNormalize(dir);
		if (missile->s.weapon == WP_THERMAL)
		{
			if (dist < missile->splashRadius && missile->nextthink < level.time + 600 && missile->count
				&& self->client->ps.groundEntityNum != ENTITYNUM_NONE
				&& (missile->s.pos.trType == TR_STATIONARY || missile->s.pos.trType == TR_INTERPOLATE
					|| DotProduct(dir, forward) < SABER_REFLECT_MISSILE_CONE || !WP_ForcePowerUsable(self, FP_PUSH)))
			{
				self->client->ps.fd.forceJumpCharge = 480;
			}
			else if (!boba_like && (npc_class != CLASS_REBORN || self->s.weapon == WP_SABER)
				&& npc_class != CLASS_ROCKETTROOPER && npc_class != CLASS_GUARD && wp_npc_not_ally(self, owner))
			{
				ForceThrow(self, qfalse);
			}
			continue;
		}
		if (missile->splashDamage && missile->splashRadius && !(missile->s.powerups & (1 << PW_FORCE_PROJECTILE))
			&& Q_stricmp(missile->classname ? missile->classname : "", "turret_proj")
			&& !boba_like && npc_class != CLASS_ROCKETTROOPER)
		{
			if (missile->s.pos.trType == TR_STATIONARY && (missile->s.eFlags & EF_MISSILE_STICK)
				&& (npc_class != CLASS_REBORN || self->s.weapon == WP_SABER)
				&& InFOV3(missile->r.currentOrigin, self->client->renderInfo.eyePoint, self->client->ps.viewangles, 90, 90)
				&& G_ClearLOS4(self, missile))
			{
				vec3_t throw_dir = { 0 };
				ForceThrow(self, qfalse);
				missile->s.pos.trType = TR_GRAVITY;
				missile->s.eType = ET_MISSILE;
				missile->s.eFlags &= ~EF_MISSILE_STICK;
				missile->flags |= FL_BOUNCE_HALF;
				AngleVectors(missile->r.currentAngles, throw_dir, NULL, NULL);
				VectorMA(missile->r.currentOrigin, missile->r.maxs[0] + 4, throw_dir, missile->r.currentOrigin);
				VectorCopy(missile->r.currentOrigin, missile->s.pos.trBase);
				VectorScale(throw_dir, 300, missile->s.pos.trDelta);
				missile->s.pos.trDelta[2] += 150;
				VectorMA(missile->s.pos.trDelta, 800, dir, missile->s.pos.trDelta);
				missile->s.pos.trTime = level.time;
				missile->r.ownerNum = self->s.number;
				missile->splashDamage /= 3;
				missile->splashRadius /= 3;
				missile->nextthink = level.time + Q_irand(500, 3000);
			}
			else if (dist < missile->splashRadius && self->client->ps.groundEntityNum != ENTITYNUM_NONE
				&& (DotProduct(dir, forward) < SABER_REFLECT_MISSILE_CONE || !WP_ForcePowerUsable(self, FP_PUSH)))
			{
				self->client->ps.fd.forceJumpCharge = 480;
			}
			else if ((npc_class != CLASS_REBORN || self->s.weapon == WP_SABER)
				&& npc_class != CLASS_GUARD && wp_npc_not_ally(self, owner))
			{
				ForceThrow(self, qfalse);
			}
			continue;
		}
		if (missile->s.weapon != WP_SABER && DotProduct(dir, forward) < SABER_REFLECT_MISSILE_CONE)
		{
			continue;
		}
		VectorCopy(missile->s.pos.trDelta, missile_dir);
		VectorNormalize(missile_dir);
		if (DotProduct(dir, missile_dir) > 0 || dist >= closest_dist)
		{
			continue;
		}
		VectorCopy(self->r.currentOrigin, trace_to);
		trace_to[2] = self->r.absmax[2] - 4;
		trap->Trace(&tr, missile->r.currentOrigin, missile->r.mins, missile->r.maxs, trace_to,
			missile->s.number, missile->clipmask, qfalse, 0, 0);
		if ((tr.allsolid || tr.startsolid || (tr.fraction < 1.0f && tr.entityNum != self->s.number
			&& tr.entityNum != self->client->ps.saberEntityNum)))
		{
			VectorNormalize2(missile->s.pos.trDelta, ent_dir);
			VectorMA(missile->r.currentOrigin, radius, ent_dir, trace_to);
			trap->Trace(&tr, missile->r.currentOrigin, missile->r.mins, missile->r.maxs, trace_to,
				missile->s.number, missile->clipmask, qfalse, 0, 0);
			if (tr.allsolid || tr.startsolid || (tr.fraction < 1.0f && tr.entityNum != self->s.number
				&& tr.entityNum != self->client->ps.saberEntityNum))
			{
				continue;
			}
		}
		if (!self->enemy && owner && owner->inuse && owner->health >= 0
			&& (!owner->client || owner->client->playerTeam != self->client->playerTeam))
		{
			G_SetEnemy(self, owner);
		}
		closest_dist = dist;
		incoming = missile;
	}
	if (!incoming)
	{
		return;
	}
	SaveNPCGlobals();
	SetNPCGlobals(self);
	if (Jedi_WaitingAmbush(self))
	{
		Jedi_Ambush(self);
	}
	if ((boba_like || npc_class == CLASS_ROCKETTROOPER) && (self->client->ps.eFlags2 & EF2_FLYING)
		&& incoming->methodOfDeath != MOD_ROCKET_HOMING)
	{
		if (!Q_irand(0, 1))
		{
			self->NPC->standTime = 0;
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + Q_irand(1000, 2000);
		}
		if (!Q_irand(0, 1))
		{
			TIMER_Set(self, "heightChange", Q_irand(1000, 3000));
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + Q_irand(1000, 2000);
		}
	}
	else if (npc_class != CLASS_ROCKETTROOPER
		&& jedi_saber_block_go(self, &self->NPC->last_ucmd, NULL, NULL, incoming, 0.0f) != EVASION_NONE)
	{
		if (!boba_like && (npc_class != CLASS_REBORN || self->s.weapon == WP_SABER)
			&& npc_class != CLASS_GROGU && self->s.weapon == WP_SABER)
		{
			WP_ActivateSaber(self);
		}
	}
	RestoreNPCGlobals();
}

void wp_saber_start_missile_block_check(gentity_t* self, usercmd_t* ucmd)
{
	qboolean swing_block = qfalse;
	qboolean closest_swing_block = qfalse; //default setting makes the compiler happy.
	int swing_block_quad = Q_T;
	int closest_swing_quad = Q_T;
	float dist = 0.0f;
	gentity_t* ent = NULL, * incoming = NULL;
	static int entity_list[MAX_GENTITIES];
	int num_listed_entities = 0;
	int i = 0, e = 0;
	vec3_t mins = { 0 }, maxs = { 0 };
	float closest_dist = 0.0f, radius = 256;
	vec3_t forward = { 0 }, fwdangles = { 0 };
	trace_t trace = { 0 };
	vec3_t trace_to = { 0 }, ent_dir = { 0 };
	float look_t_dist = -1;
	gentity_t* look_t = NULL;
	qboolean do_full_routine = qtrue;
	if (!self || !self->client)
	{
		return;
	}

	//keep this updated even if we don't get below
	if (!(self->client->ps.eFlags2 & EF2_HELD_BY_MONSTER))
	{
		//lookTarget is set by and to the monster that's holding you, no other operations can change that
		self->client->ps.hasLookTarget = qfalse;

		// a humanoid NPC's look target (a script's SET_LOOK_TARGET, his AI): the clients turn his head to it by these
		// two (CG_G2PlayerAngles), as SP's CG_CheckLookTarget does. Set here: the lines that did it sit below all the
		// returns (no saber, block not held, ...), so an NPC's look target never reached a client. Players and NPCs
		// only - the clients know no place for other targets
		if (self->s.eType == ET_NPC && BG_AnimSetIsHumanoidLike(self->localAnimIndex)
			&& self->client->renderInfo.lookTarget >= 0 && self->client->renderInfo.lookTarget < ENTITYNUM_WORLD
			&& self->client->renderInfo.lookTarget != self->s.number)
		{
			const gentity_t* look_ent = &g_entities[self->client->renderInfo.lookTarget];

			// (or a script's marker, camera, ship ... that every client gets: Q3_LookTarget)
			if (look_ent->inuse && (look_ent->client || look_ent->r.linked && look_ent->r.svFlags & SVF_BROADCAST
				&& !(look_ent->r.svFlags & SVF_NOCLIENT) && !VectorCompare(look_ent->r.currentOrigin, vec3_origin)))
			{
				self->client->ps.hasLookTarget = qtrue;
				self->client->ps.lookTarget = look_ent->s.number;
			}
		}
	}

	if (self->s.eType == ET_NPC && self->NPC && !G_ControlledByPlayer(self)
		&& !(self->r.svFlags & SVF_BOT))
	{
		if (wp_npc_in_normal_ai(self) && !WP_NPCCinematicNoBlock(self))
		{
			wp_saber_start_missile_block_check_npc(self);
		}
		return;
	}

	if (self->client->ps.weapon != WP_SABER) //saber not here
	{
		return;
	}
	else if (self->client->ps.weapon == WP_SABER && BG_SabersOff(&self->client->ps))
	{
		//saber not currently in use or available, attempt to use our hands instead.
		do_full_routine = qfalse;
	}
	else if (self->client->ps.weapon == WP_SABER && self->client->ps.saberInFlight)
	{
		//saber not currently in use or available, attempt to use our hands instead.
		do_full_routine = qfalse;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
	{
		//you have not the SKILLZ
		do_full_routine = qfalse;
	}

	if (!(self->r.svFlags & SVF_BOT) && !((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
	{
		return;
	}

	if (!WalkCheck(self)
		&& (PM_SaberInAttack(self->client->ps.saberMove)
			|| PM_SaberInStart(self->client->ps.saberMove)))
	{
		//this was put in to help bolts stop swings a bit. I dont know why it helps but it does :p
		do_full_routine = qfalse;
	}

	else if (self->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
	{
		//can't block while zapping
		do_full_routine = qfalse;
	}
	else if (self->client->ps.fd.forcePowersActive & 1 << FP_DRAIN)
	{
		//can't block while draining
		do_full_routine = qfalse;
	}
	else if (self->client->ps.fd.forcePowersActive & 1 << FP_PUSH)
	{
		//can't block while shoving
		do_full_routine = qfalse;
	}
	else if (self->client->ps.fd.forcePowersActive & 1 << FP_GRIP)
	{
		//can't block while gripping (FIXME: or should it break the grip?  Pain should break the grip, I think...)
		do_full_routine = qfalse;
	}

	//you should be able to update block positioning if you're already in a block.
	if (self->client->ps.weaponTime > 0 && !PM_SaberInParry(self->client->ps.saberMove))
	{
		//don't autoblock while busy with stuff
		return;
	}

	if (self->client->saber[0].saberFlags & SFL_NOT_ACTIVE_BLOCKING)
	{
		//can't actively block with this saber type
		return;
	}

	if (self->health <= 0)
	{
		//dead don't try to block (NOTE: actual deflection happens in missile code)
		return;
	}

	if (PM_InKnockDown(&self->client->ps))
	{
		//can't block when knocked down
		return;
	}

	if (self->s.eType != ET_NPC && BG_SabersOff(&self->client->ps))
	{
		// Players do not auto-activate an inactive saber for pre-blocking.
		do_full_routine = qfalse;
	}

	if (self->s.eType == ET_PLAYER)
	{
		//don't do this if already attacking!
		if (ucmd->buttons & BUTTON_ATTACK
			|| PM_SaberInAttack(self->client->ps.saberMove)
			|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
			|| PM_SaberInTransitionAny(self->client->ps.saberMove))
		{
			do_full_routine = qfalse;
		}
	}

	//leaving it now.
	if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] > level.time)
	{
		//can't block while gripping (FIXME: or should it break the grip?  Pain should break the grip, I think...)
		do_full_routine = qfalse;
	}

	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, forward, NULL, NULL);

	for (i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - radius;
		maxs[i] = self->r.currentOrigin[i] + radius;
	}

	num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	closest_dist = radius;

	for (e = 0; e < num_listed_entities; e++)
	{
		float dot1 = 0.0f;
		vec3_t dir = { 0 };
		ent = &g_entities[entity_list[e]];
		swing_block = qfalse;

		if (ent == self)
			continue;

		//as long as we're here I'm going to get a look target too, I guess. -rww
		if (self->s.eType == ET_PLAYER &&
			ent->client &&
			(ent->s.eType == ET_NPC || ent->s.eType == ET_PLAYER) &&
			!OnSameTeam(ent, self) &&
			ent->client->sess.sessionTeam != TEAM_SPECTATOR &&
			!(ent->client->ps.pm_flags & PMF_FOLLOW) &&
			(ent->s.eType != ET_NPC || ent->s.NPC_class != CLASS_VEHICLE) && //don't look at vehicle NPCs
			ent->health > 0)
		{
			//seems like a valid enemy to look at.
			vec3_t vec_sub = { 0 };
			float vec_len = 0.0f;

			VectorSubtract(self->client->ps.origin, ent->client->ps.origin, vec_sub);
			vec_len = VectorLength(vec_sub);

			if (look_t_dist == -1 || vec_len < look_t_dist)
			{
				trace_t tr = { 0 };
				vec3_t my_eyes = { 0 };

				VectorCopy(self->client->ps.origin, my_eyes);
				my_eyes[2] += self->client->ps.viewheight;

				trap->Trace(&tr, my_eyes, NULL, NULL, ent->client->ps.origin, self->s.number, MASK_PLAYERSOLID, qfalse,
					0, 0);

				if (tr.fraction == 1.0f || tr.entityNum == ent->s.number)
				{
					//we have a clear line of sight to him, so it's all good.
					look_t = ent;
					look_t_dist = vec_len;
				}
			}
		}

		if (ent->r.ownerNum == self->s.number)
			continue;
		if (!ent->inuse)
			continue;
		if (ent->s.eType != ET_MISSILE && !(ent->s.eFlags & EF_MISSILE_STICK)
			|| ent->s.weapon == WP_SABER) // (2026-12-23: one knocked out of a hand is a missile, but not flying at him)
		{
			//not a normal projectile
			gentity_t* p_owner = NULL;

			if (ent->r.ownerNum < 0 || ent->r.ownerNum >= ENTITYNUM_WORLD)
			{
				//not going to be a client then.
				continue;
			}

			p_owner = &g_entities[ent->r.ownerNum];

			if (!p_owner->inuse || !p_owner->client)
			{
				continue; //not valid cl owner
			}

			if (!p_owner->client->ps.saberEntityNum ||
				p_owner->client->ps.saberEntityNum != ent->s.number)
			{
				//the saber is knocked away and/or not flying actively, or this ent is not the cl's saber ent at all
				continue;
			}
			//allow the blocking of normal saber swings
			if (!p_owner->client->ps.saberInFlight)
			{
				//active saber blade, treat differently.
				swing_block = qtrue;
				if (PM_SaberInNonIdleDamageMove(&p_owner->client->ps, p_owner->localAnimIndex))
				{
					//attacking
					swing_block_quad = invert_quad(saberMoveData[p_owner->client->ps.saberMove].startQuad);
				}
				else if (PM_SaberInStart(p_owner->client->ps.saberMove)
					|| PM_SaberInTransition(p_owner->client->ps.saberMove))
				{
					//preparing to attack
					swing_block_quad = invert_quad(saberMoveData[p_owner->client->ps.saberMove].endQuad);
				}
				else
				{
					//not attacking
					continue;
				}
			}

			//If we get here then it's ok to be treated as a thrown saber, I guess.
		}
		else
		{
			if (ent->s.pos.trType == TR_STATIONARY && self->s.eType == ET_PLAYER)
			{
				//nothing you can do with a stationary missile if you're the player
				continue;
			}
		}

		//see if they're in front of me
		VectorSubtract(ent->r.currentOrigin, self->r.currentOrigin, dir);
		dist = VectorNormalize(dir);

		if (dist > 150 && swing_block)
		{
			//don't block swings that are too far away.
			continue;
		}

		//handle detpacks, proximity mines and tripmines
		if (ent->s.weapon == WP_THERMAL)
		{
			// Human players do not push thermals away; only bots retain that behavior.
			if ((self->r.svFlags & SVF_BOT) && dist < ent->splashRadius
				&& !OnSameTeam(&g_entities[ent->r.ownerNum], self))
			{
				if (dist < ent->splashRadius &&
					ent->nextthink < level.time + 600 &&
					ent->count &&
					self->client->ps.groundEntityNum != ENTITYNUM_NONE &&
					(ent->s.pos.trType == TR_STATIONARY ||
						ent->s.pos.trType == TR_INTERPOLATE ||
						(dot1 = DotProduct(dir, forward)) < SABER_REFLECT_MISSILE_CONE))
				{
					//TD is close enough to hurt me, I'm on the ground and the thing is at rest or behind me and about to blow up, or I don't have force-push so force-jump!
					if (self->client->pers.botclass == BCLASS_BOBAFETT
						|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
						|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
					{
						//jump out of the way
						self->client->ps.fd.forceJumpCharge = 480;
						PM_AddFatigue(&self->client->ps, FORCE_LONGJUMP_POWER);
					}
				}
				else if (((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)
					&& self->client->pers.botclass != BCLASS_BOBAFETT
					&& self->client->pers.botclass != BCLASS_MANDOLORIAN1
					&& self->client->pers.botclass != BCLASS_MANDOLORIAN2)
				{
					ForceThrow(self, qfalse);
					PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
				}
				else if (self->r.svFlags & SVF_BOT && self->client->ps.fd.forcePowerLevel[FP_PUSH] > 1)
				{
					ForceThrow(self, qfalse);
					PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
				}
			}
			continue;
		}
		// (a turret's bolt has a little splash, but it is a blaster bolt: blocked like one, not pushed away as an
		// explosive - 2026-12-12, Jace; SP's turret bolts have no splash at all)
		if (ent->splashDamage && ent->splashRadius && !(ent->s.powerups & 1 << PW_FORCE_PROJECTILE)
			&& Q_stricmp(ent->classname ? ent->classname : "", "turret_proj"))
		{
			//exploding missile
			if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
			{
				//a placed explosive like a tripmine or detpack
				if (InFOV3(ent->r.currentOrigin, self->client->renderInfo.eyePoint, self->client->ps.viewangles, 90, 90))
				{
					//in front of me
					if (G_ClearLOS4(self, ent))
					{
						//can see it
						vec3_t throw_dir = { 0 };
						//make the gesture
						if (((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)
							&& self->client->pers.botclass != BCLASS_BOBAFETT
							&& self->client->pers.botclass != BCLASS_MANDOLORIAN1
							&& self->client->pers.botclass != BCLASS_MANDOLORIAN2)
						{
							ForceThrow(self, qfalse);
							PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
						}
						//take it off the wall and toss it
						ent->s.pos.trType = TR_GRAVITY;
						ent->s.eType = ET_MISSILE;
						ent->s.eFlags &= ~EF_MISSILE_STICK;
						ent->flags |= FL_BOUNCE_HALF;
						AngleVectors(ent->r.currentAngles, throw_dir, NULL, NULL);
						VectorMA(ent->r.currentOrigin, ent->r.maxs[0] + 4, throw_dir, ent->r.currentOrigin);
						VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
						VectorScale(throw_dir, 300, ent->s.pos.trDelta);
						ent->s.pos.trDelta[2] += 150;
						VectorMA(ent->s.pos.trDelta, 800, dir, ent->s.pos.trDelta);
						ent->s.pos.trTime = level.time; // move a bit on the very first frame
						VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
						ent->r.ownerNum = self->s.number;
						// make it explode, but with less damage
						ent->splashDamage /= 3;
						ent->splashRadius /= 3;
						ent->nextthink = level.time + Q_irand(500, 3000);
					}
				}
			}
			else if (dist < ent->splashRadius
				&& self->client->ps.groundEntityNum != ENTITYNUM_NONE
				&& DotProduct(dir, forward) < SABER_REFLECT_MISSILE_CONE)
			{
				//try to evade it
				if (self->client->pers.botclass == BCLASS_BOBAFETT
					|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
					|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
				{
					//jump out of the way
					self->client->ps.fd.forceJumpCharge = 480;
					PM_AddFatigue(&self->client->ps, FORCE_LONGJUMP_POWER);
				}
			}
			else if (((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)
				&& self->client->pers.botclass != BCLASS_BOBAFETT
				&& self->client->pers.botclass != BCLASS_MANDOLORIAN1
				&& self->client->pers.botclass != BCLASS_MANDOLORIAN2)
			{
				if (!self->s.number && self->client->ps.fd.forcePowerLevel[FP_PUSH] == 1 && dist >= 192)
				{
					//player with push 1 has to wait until it's closer otherwise the push misses
				}
				else
				{
					ForceThrow(self, qfalse);
					PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
				}
			}
			else if (self->r.svFlags & SVF_BOT && self->client->ps.fd.forcePowerLevel[FP_PUSH] > 1)
			{
				ForceThrow(self, qfalse);
				PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
			}
			//otherwise, can't block it, so we're screwed
			continue;
		}

		if (!do_full_routine)
		{
			//don't care about the rest then
			continue;
		}

		if (ent->s.weapon != WP_SABER)
		{
			//only block shots coming from behind
			if ((dot1 = DotProduct(dir, forward)) < SABER_REFLECT_MISSILE_CONE)
				continue;
		}

		//see if they're heading towards me
		if (!swing_block)
		{
			float dot2 = 0.0f;
			vec3_t missile_dir = { 0 };
			VectorCopy(ent->s.pos.trDelta, missile_dir);
			VectorNormalize(missile_dir);
			if ((dot2 = DotProduct(dir, missile_dir)) > 0)
				continue;
		}

		if (dist < closest_dist)
		{
			VectorCopy(self->r.currentOrigin, trace_to);
			trace_to[2] = self->r.absmax[2] - 4;
			trap->Trace(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, trace_to, ent->s.number, ent->clipmask,
				qfalse, 0, 0);
			if (trace.allsolid || trace.startsolid || trace.fraction < 1.0f && trace.entityNum != self->s.number &&
				trace.entityNum != self->client->ps.saberEntityNum)
			{
				//okay, try one more check
				VectorNormalize2(ent->s.pos.trDelta, ent_dir);
				VectorMA(ent->r.currentOrigin, radius, ent_dir, trace_to);
				trap->Trace(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, trace_to, ent->s.number,
					ent->clipmask, qfalse, 0, 0);
				if (trace.allsolid || trace.startsolid || trace.fraction < 1.0f && trace.entityNum != self->s.number &&
					trace.entityNum != self->client->ps.saberEntityNum)
				{
					//can't hit me, ignore it
					continue;
				}
			}
			if (self->s.eType == ET_NPC)
			{
				//An NPC
				if (self->NPC && !self->enemy && ent->r.ownerNum != ENTITYNUM_NONE)
				{
					gentity_t* owner = &g_entities[ent->r.ownerNum];
					if (owner->health >= 0 && (!owner->client || owner->client->playerTeam != self->client->playerTeam))
					{
						G_SetEnemy(self, owner);
					}
				}
			}
			//FIXME: if NPC, predict the intersection between my current velocity/path and the missile's, see if it intersects my bounding box (+/-saberLength?), don't try to deflect unless it does?
			closest_dist = dist;
			incoming = ent;
			closest_swing_block = swing_block;
			closest_swing_quad = swing_block_quad;
		}
	}

	if (self->s.eType == ET_NPC && BG_AnimSetIsHumanoidLike(self->localAnimIndex))
	{
		//humanoid NPCs don't set angles based on server angles for looking, unlike other NPCs
		if (self->client && self->client->renderInfo.lookTarget < ENTITYNUM_WORLD)
		{
			look_t = &g_entities[self->client->renderInfo.lookTarget];
		}
	}

	if (look_t)
	{
		//we got a look target at some point so we'll assign it then.
		if (!(self->client->ps.eFlags2 & EF2_HELD_BY_MONSTER))
		{
			//lookTarget is set by and to the monster that's holding you, no other operations can change that
			self->client->ps.hasLookTarget = qtrue;
			self->client->ps.lookTarget = look_t->s.number;
		}
	}

	if (!do_full_routine)
	{
		//then we're done now
		return;
	}

	if (incoming)
	{
		if (self->NPC)
		{
			if (Jedi_WaitingAmbush(self))
			{
				Jedi_Ambush(self);
			}
			if (self->client->NPC_class == CLASS_BOBAFETT
				|| self->client->pers.botclass == BCLASS_BOBAFETT
				|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
				|| self->client->pers.botclass == BCLASS_MANDOLORIAN2
				&& self->client->ps.eFlags2 & EF2_FLYING //moveType == MT_FLYSWIM
				&& incoming->methodOfDeath != MOD_ROCKET_HOMING)
			{
				//a hovering Boba Fett, not a tracking rocket
				if (!Q_irand(0, 1))
				{
					//strafe
					self->NPC->standTime = 0;
					self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + Q_irand(1000, 2000);
				}
				if (!Q_irand(0, 1))
				{
					//go up/down
					TIMER_Set(self, "heightChange", Q_irand(1000, 3000));
					self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + Q_irand(1000, 2000);
				}
			}
			else if (jedi_saber_block_go(self, &self->NPC->last_ucmd, NULL, NULL, incoming, 0.0f) != EVASION_NONE)
			{
				//make sure to turn on your saber if it's not on
				if (self->client->NPC_class != CLASS_BOBAFETT
					&& self->client->NPC_class != CLASS_ROCKETTROOPER
					&& self->client->NPC_class != CLASS_REBORN
					&& self->client->pers.botclass != BCLASS_BOBAFETT
					&& self->client->pers.botclass != BCLASS_MANDOLORIAN1
					&& self->client->pers.botclass != BCLASS_MANDOLORIAN2)
				{
					if (self->s.weapon == WP_SABER)
					{
						WP_ActivateSaber(self);
					}
				}
			}
		}
		else // player
		{
			gentity_t* blocker = self;
			gentity_t* shooter = incoming->r.ownerNum >= 0 && incoming->r.ownerNum < ENTITYNUM_WORLD
				? &g_entities[incoming->r.ownerNum] : NULL;

			if (blocker->client->ps.saberHolstered == 2)
			{
				WP_ActivateSaber(blocker);
			}
			if (closest_swing_block && blocker->health > 0)
			{
				blocker->client->ps.saberBlocked = blockedfor_quad(closest_swing_quad);
				blocker->client->ps.userInt3 |= 1 << FLAG_PREBLOCK;
			}
			else if (blocker->health > 0 && ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK))
				|| ((blocker->r.svFlags & SVF_BOT) ? WP_ComputerSaberistBlocking(blocker)
					: (blocker->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) != 0)))
			{
				wp_saber_block_non_random_missile(blocker, incoming->r.currentOrigin, qtrue);
			}
			else
			{
				vec3_t start = { 0 }, end = { 0 }, diff = { 0 };
				VectorNormalize2(incoming->s.pos.trDelta, ent_dir);
				VectorSubtract(incoming->r.currentOrigin, blocker->r.currentOrigin, diff);
				const float scale = VectorLength(diff);
				VectorMA(incoming->r.currentOrigin, scale, ent_dir, start);
				VectorCopy(blocker->r.currentOrigin, end);
				end[2] += blocker->maxs[2] * 0.75f;
				trap->Trace(&trace, start, incoming->mins, incoming->maxs, end, incoming->s.number, MASK_SHOT,
					qfalse, 0, 0);
				jedi_dodge_evasion(blocker, shooter, &trace, HL_NONE);
			}
			if (shooter && shooter->inuse && shooter->client && (!blocker->enemy || blocker->enemy->s.weapon != WP_SABER))
			{
				blocker->enemy = shooter;
				NPC_SetLookTarget(blocker, shooter->s.number, level.time + 1000);
			}
		}
	}
}

#define MIN_SABER_SLICE_DISTANCE 50

#define MIN_SABER_SLICE_RETURN_DISTANCE 30

// (2026-12-23) SP (WP_SaberDamageForTrace): a thrown saber that hits the assassin droid's shield is knocked away and
// falls; the thrower has to get it back
extern void Jedi_PlayDeflectSound(const gentity_t* self);
static void WP_saberKnockDown(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* other);
static qboolean WP_ThrownSaberHitsDroidShield(const gentity_t* ent)
{
	return ent && ent->client && ent->health > 0 && ent->s.eType == ET_NPC
		&& ent->client->NPC_class == CLASS_ASSASSIN_DROID && ent->flags & FL_SHIELDED ? qtrue : qfalse;
}

static void WP_ThrownSaberOffDroidShield(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* droid, vec3_t pos,
	vec3_t normal)
{
	gentity_t* te = G_TempEntity(pos, EV_SABER_BLOCK);
	VectorCopy(pos, te->s.origin);
	VectorCopy(normal, te->s.angles);
	if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
	{
		te->s.angles[1] = 1;
	}
	te->s.eventParm = 1;
	te->s.weapon = 0; // saberNum
	te->s.legsAnim = 0; // bladeNum
	te->s.otherEntityNum = ENTITYNUM_NONE;
	te->s.otherentityNum2 = saber_owner->s.number;
	Jedi_PlayDeflectSound(droid);
	WP_saberKnockDown(saberent, saber_owner, droid);
	saber_owner->client->ps.saberAttackWound = level.time + 500;
}

#define SABER_THROWN_HIT_DAMAGE 30
#define SABER_THROWN_RETURN_HIT_DAMAGE 5

static QINLINE qboolean WP_CheckThrownSaberDamaged(gentity_t* saberent,
	gentity_t* saber_owner,
	gentity_t* ent,
	const int  dist,
	const int  returning,
	const qboolean no_d_check)
{
	vec3_t    vecsub = { 0 };
	float     veclen = 0.0f;
	gentity_t* te = NULL;

	if (!saber_owner || !saber_owner->client)
		return qfalse;

	if (saber_owner->client->ps.saberAttackWound > level.time)
		return qfalse;

	// ============================================================
	//  HIT A CLIENT
	// ============================================================
	if (ent &&
		ent->client &&
		ent->inuse &&
		!WP_IsScriptInvisible(ent) && // (2026-12-22, as SP: hidden by a script)
		ent->s.number != saber_owner->s.number &&
		ent->health > 0 &&
		ent->takedamage &&
		trap->InPVS(ent->client->ps.origin, saberent->r.currentOrigin) &&
		ent->client->sess.sessionTeam != TEAM_SPECTATOR &&
		(ent->client->pers.connected || ent->s.eType == ET_NPC))
	{
		// Duel checks
		if (ent->client->ps.duelInProgress &&
			ent->client->ps.duelIndex != saber_owner->s.number)
		{
			return qfalse;
		}

		if (saber_owner->client->ps.duelInProgress &&
			saber_owner->client->ps.duelIndex != ent->s.number)
		{
			return qfalse;
		}

		// Distance check
		VectorSubtract(saberent->r.currentOrigin, ent->client->ps.origin, vecsub);
		veclen = VectorLength(vecsub);

		if (veclen < dist)
		{
			trace_t tr = { 0 };
			// Slightly expanded trace box ONLY for saber‑blocking
			static const vec3_t blockMins = { -16.0f, -16.0f, -16.0f };
			static const vec3_t blockMaxs = { 16.0f,  16.0f,  16.0f };

			trap->Trace(&tr,
				saberent->r.currentOrigin,
				blockMins,
				blockMaxs,
				ent->client->ps.origin,
				saberent->s.number,
				MASK_SHOT,
				qfalse,
				0,
				0);

			if (tr.fraction == 1.0f || tr.entityNum == ent->s.number)
			{
				if (WP_ThrownSaberHitsDroidShield(ent))
				{
					WP_ThrownSaberOffDroidShield(saberent, saber_owner, ent, tr.endpos, tr.plane.normal);
					return qfalse;
				}

				// Try to block
				if (WP_SaberCanBlockThrownSaber(ent, tr.endpos, qtrue))
				{
					WP_SaberParryNonRandom(ent, tr.endpos, qfalse); // as SP (thrown saber block)
					// Blocked
					te = G_TempEntity(tr.endpos, EV_SABER_BLOCK);
					VectorCopy(tr.endpos, te->s.origin);
					VectorCopy(tr.plane.normal, te->s.angles);

					if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
						te->s.angles[1] = 1;

					te->s.eventParm = 1;
					te->s.weapon = 0; // saberNum
					te->s.legsAnim = 0; // bladeNum
					//no blocker: SP never plays the perfect-block effect for thrown saber blocks
					te->s.otherEntityNum = ENTITYNUM_NONE;
					//the thrower, so the cgame reads the right saber (custom block fx, no-clash-flare flags) instead of client 0
					te->s.otherentityNum2 = saber_owner->s.number;

					if (WP_saberCheckKnockdown_Thrown(saberent, saber_owner, &g_entities[tr.entityNum]))
					{
						// Knocked out of the air
						return qfalse;
					}

					if (!returning)
					{
						// Return to owner if blocked
						WP_thrownSaberTouch(saberent, saberent, NULL);
					}

					saber_owner->client->ps.saberAttackWound = level.time + 500;
					return qfalse;
				}
				else
				{
					// Good hit
					vec3_t dir = { 0 };
					int    dflags = 0;
					const int cuts = returning ? 0 : WP_ThrownSaberCuts(saber_owner, ent); // (missions)

					if (cuts)
					{
						WP_ThrownSaberModelPoint(saberent, ent, &tr);
					}

					VectorSubtract(tr.endpos, saberent->r.currentOrigin, dir);
					VectorNormalize(dir);

					if (!dir[0] && !dir[1] && !dir[2])
						dir[1] = 1;

					if (saber_owner->client->saber[0].saberFlags2 & SFL2_NO_DISMEMBERMENT)
						dflags |= DAMAGE_NO_DISMEMBER;

					if (saber_owner->client->saber[0].knockbackScale > 0.0f)
						dflags |= DAMAGE_SABER_KNOCKBACK1;

					const int dmg = cuts ? SABER_THROWN_CUT_DAMAGE
						: (saber_owner->client->ps.isJediMaster)
						? saberent->damage * 2
						: saberent->damage;

					const qboolean vic_was_alive = ent->health > 0 ? qtrue : qfalse;
					const int vic_health_before = ent->health;
					if (vic_was_alive && !returning && WP_SaberBodyCanStick(saber_owner, ent))
					{// the throw sticks in the body if this hit kills: a normal death, no saber cut or ragdoll (DH 2026-11-01)
						WP_SaberBodyNoCutThisHit(ent);
					}
					if (cuts)
					{
						WP_ThrownSaberCutBody(saber_owner, ent, dir, tr.endpos, cuts, dflags);
					}
					else
					{
						G_Damage(ent, saber_owner, saber_owner, dir, tr.endpos, dmg, dflags, MOD_SABER);
					}
					// the throw killed (or Yoda's throw did damage): the saber sticks in the body (and doesn't go back to the owner below)
					const qboolean stuck_in_body = vic_was_alive && !returning
						&& (ent->health <= 0 || (ent->health < vic_health_before && WP_SaberThrowerIsYoda(saber_owner)))
						? WP_SaberTryStickInBodyDmg(saber_owner, ent, dmg) : qfalse;

					te = G_TempEntity(tr.endpos, EV_SABER_HIT);
					te->s.otherEntityNum = ent->s.number;
					te->s.otherentityNum2 = saber_owner->s.number;
					te->s.weapon = 0; // saberNum
					te->s.legsAnim = 0; // bladeNum
					VectorCopy(tr.endpos, te->s.origin);
					VectorCopy(tr.plane.normal, te->s.angles);

					if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
						te->s.angles[1] = 1;

					te->s.eventParm = 1;

					if (!returning && !stuck_in_body)
					{
						// Return to owner after hit
						WP_thrownSaberTouch(saberent, saberent, NULL);
					}

					saber_owner->client->ps.saberAttackWound = level.time + 500;
				}
			}
		}
	}
	// ============================================================
	//  HIT A NON‑CLIENT
	// ============================================================
	else if (ent &&
		!ent->client &&
		ent->inuse &&
		ent->takedamage &&
		ent->health > 0 &&
		ent->s.number != saber_owner->s.number &&
		ent->s.number != saberent->s.number &&
		(no_d_check || trap->InPVS(ent->r.currentOrigin, saberent->r.currentOrigin)))
	{
		if (no_d_check)
		{
			veclen = 0.0f;
		}
		else
		{
			VectorSubtract(saberent->r.currentOrigin, ent->r.currentOrigin, vecsub);
			veclen = VectorLength(vecsub);
		}

		if (veclen < dist)
		{
			trace_t tr = { 0 };
			vec3_t  ent_origin = { 0 };

			if (ent->s.eType == ET_MOVER)
			{
				VectorSubtract(ent->r.absmax, ent->r.absmin, ent_origin);
				VectorMA(ent->r.absmin, 0.5f, ent_origin, ent_origin);
				VectorAdd(ent->r.absmin, ent->r.absmax, ent_origin);
				VectorScale(ent_origin, 0.5f, ent_origin);
			}
			else
			{
				VectorCopy(ent->r.currentOrigin, ent_origin);
			}

			trap->Trace(&tr,
				saberent->r.currentOrigin,
				NULL,
				NULL,
				ent_origin,
				saberent->s.number,
				MASK_SHOT,
				qfalse,
				0,
				0);

			if (tr.fraction == 1.0f || tr.entityNum == ent->s.number)
			{
				vec3_t dir = { 0 };
				int    dflags = 0;

				VectorSubtract(tr.endpos, ent_origin, dir);
				VectorNormalize(dir);

				if (saber_owner->client->saber[0].saberFlags2 & SFL2_NO_DISMEMBERMENT)
					dflags |= DAMAGE_NO_DISMEMBER;

				if (saber_owner->client->saber[0].knockbackScale > 0.0f)
					dflags |= DAMAGE_SABER_KNOCKBACK1;

				const int dmg = (ent->s.eType == ET_NPC) ? 40 : 5;
				G_Damage(ent, saber_owner, saber_owner, dir, tr.endpos, dmg, dflags, MOD_SABER);

				te = G_TempEntity(tr.endpos, EV_SABER_HIT);
				te->s.otherEntityNum = ENTITYNUM_NONE; // no throw damage link
				te->s.otherentityNum2 = saber_owner->s.number;
				te->s.weapon = 0; // saberNum
				te->s.legsAnim = 0; // bladeNum
				VectorCopy(tr.endpos, te->s.origin);
				VectorCopy(tr.plane.normal, te->s.angles);

				if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
					te->s.angles[1] = 1;

				if (ent->s.eType == ET_MOVER)
				{
					if (saber_owner &&
						saber_owner->client &&
						(saber_owner->client->saber[0].saberFlags2 & SFL2_NO_CLASH_FLARE))
					{
						// No clash flare
						G_FreeEntity(te);
					}
					else
					{
						gentity_t* te_s = G_TempEntity(te->s.origin, EV_SABER_CLASHFLARE);
						VectorCopy(te->s.origin, te_s->s.origin);
						te->s.eventParm = 0;
					}
				}
				else
				{
					te->s.eventParm = 1;
				}

				if (!returning)
				{
					// Return to owner after hit
					WP_thrownSaberTouch(saberent, saberent, NULL);
				}

				saber_owner->client->ps.saberAttackWound = level.time + 500;
			}
		}
	}

	return qtrue;
}

#define THROWN_SABER_COMP

static QINLINE void WP_saberMoveBack(gentity_t* ent)
{
	vec3_t origin = { 0 }, old_org = { 0 };

	ent->s.pos.trType = TR_LINEAR;

	VectorCopy(ent->r.currentOrigin, old_org);
	// get current position
	BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);
	//Get current angles?
	BG_EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);

	VectorCopy(origin, ent->r.currentOrigin);
}

static void SaberBounceSound(gentity_t* self, gentity_t* other, trace_t* trace)
{
	VectorCopy(self->r.currentAngles, self->s.apos.trBase);
	self->s.apos.trBase[PITCH] = 90;
}

static void DeadSaberThink(gentity_t* saberent)
{
	if (saberent->s.owner != ENTITYNUM_NONE && g_entities[saberent->s.owner].s.eFlags & EF_DEAD)
	{
		saberent->s.owner = ENTITYNUM_NONE;
	}
	if (saberent->speed < level.time)
	{
		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	G_RunObject(saberent);
}

static void MakeDeadSaber(const gentity_t* ent)
{
	//spawn a "dead" saber entity here so it looks like the saber fell out of the air.
	//This entity will remove itself after a very short time period.
	vec3_t startorg = { 0 };
	vec3_t startang = { 0 };
	const gentity_t* owner = NULL;
	//trace stuct used for determining if it's safe to spawn at current location
	trace_t tr = { 0 };

	if (level.gametype == GT_JEDIMASTER)
	{
		return;
	}

	gentity_t* saberent = G_Spawn();

	VectorCopy(ent->r.currentOrigin, startorg);
	VectorCopy(ent->r.currentAngles, startang);

	saberent->classname = "deadsaber";

	saberent->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	saberent->r.ownerNum = ent->s.number;

	saberent->clipmask = MASK_PLAYERSOLID;
	saberent->r.contents = CONTENTS_TRIGGER; //0;

	VectorSet(saberent->r.mins, -3.0f, -3.0f, -1.5f);
	VectorSet(saberent->r.maxs, 3.0f, 3.0f, 1.5f);

	saberent->touch = SaberBounceSound;

	saberent->think = DeadSaberThink;
	saberent->nextthink = level.time;

	trap->Trace(&tr, startorg, saberent->r.mins, saberent->r.maxs, startorg, saberent->s.number, saberent->clipmask,
		qfalse, 0, 0);
	if (tr.startsolid || tr.fraction != 1)
	{
		//bad position, try popping our origin up a bit
		startorg[2] += 20;
		trap->Trace(&tr, startorg, saberent->r.mins, saberent->r.maxs, startorg, saberent->s.number, saberent->clipmask,
			qfalse, 0, 0);
		if (tr.startsolid || tr.fraction != 1)
		{
			//still no luck, try using our owner's origin
			owner = &g_entities[ent->r.ownerNum];
			if (owner->inuse && owner->client)
			{
				G_SetOrigin(saberent, owner->client->ps.origin);
			}
		}
	}

	VectorCopy(startorg, saberent->s.pos.trBase);
	VectorCopy(startang, saberent->s.apos.trBase);

	VectorCopy(startorg, saberent->s.origin);
	VectorCopy(startang, saberent->s.angles);

	VectorCopy(startorg, saberent->r.currentOrigin);
	VectorCopy(startang, saberent->r.currentAngles);

	saberent->s.apos.trType = TR_GRAVITY;
	saberent->s.apos.trDelta[0] = Q_irand(200, 800);
	saberent->s.apos.trDelta[1] = Q_irand(200, 800);
	saberent->s.apos.trDelta[2] = Q_irand(200, 800);
	saberent->s.apos.trTime = level.time - 50;

	saberent->s.pos.trType = TR_GRAVITY;
	saberent->s.pos.trTime = level.time - 50;
	saberent->flags = FL_BOUNCE_HALF;
	if (ent->r.ownerNum >= 0 && ent->r.ownerNum < ENTITYNUM_WORLD)
	{
		owner = &g_entities[ent->r.ownerNum];

		if (owner->inuse && owner->client &&
			owner->client->saber[0].model[0])
		{
			WP_SaberAddG2Model(saberent, owner->client->saber[0].model, owner->client->saber[0].skin);
			saberent->s.owner = owner->s.number;
		}
		else
		{
			G_FreeEntity(saberent);
			return;
		}
	}

	saberent->s.modelGhoul2 = 1;
	saberent->s.g2radius = 20;

	saberent->s.eType = ET_MISSILE;
	saberent->s.weapon = WP_SABER;

	saberent->speed = level.time + 4000;

	saberent->bounceCount = 12;

	//fall off in the direction the real saber was headed
	VectorCopy(ent->s.pos.trDelta, saberent->s.pos.trDelta);

	WP_saberMoveBack(saberent);
	saberent->s.pos.trType = TR_GRAVITY;

	trap->LinkEntity((sharedEntity_t*)saberent);
}

#define MAX_LEAVE_TIME 2000
#define MAX_BOT_LEAVE_TIME 1750
#define MAX_PLAYER_LEAVE_TIME 1500
#define MIN_LEAVE_TIME 1250

void WP_saberReactivate(gentity_t* saberent, gentity_t* saber_owner);
void WP_saberBackToOwner(gentity_t* saberent);

static void DownedSaberThink(gentity_t* saberent)
{
	qboolean not_disowned = qfalse;
	qboolean pull_back = qfalse;

	saberent->nextthink = level.time;

	if (saberent->r.ownerNum == ENTITYNUM_NONE)
	{
		MakeDeadSaber(saberent);

		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	gentity_t* saber_own = &g_entities[saberent->r.ownerNum];

	if (!saber_own ||
		!saber_own->inuse ||
		!saber_own->client ||
		saber_own->client->sess.sessionTeam == TEAM_SPECTATOR ||
		saber_own->client->ps.pm_flags & PMF_FOLLOW)
	{
		MakeDeadSaber(saberent);

		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (saber_own->client->ps.saberEntityNum)
	{
		if (saber_own->client->ps.saberEntityNum == saberent->s.number)
		{
			//owner shouldn't have this set if we're thinking in here. Must've fallen off a cliff and instantly respawned or something.
			not_disowned = qtrue;
		}
		else
		{
			//This should never happen, but just in case..
			assert(!"ULTRA BAD THING");
			MakeDeadSaber(saberent);

			saberent->think = G_FreeEntity;
			saberent->nextthink = level.time;
			return;
		}
	}

	if (not_disowned || saber_own->health < 1 || !saber_own->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE])
	{
		//He's dead, just go back to our normal saber status
		saber_own->client->ps.saberEntityNum = saber_own->client->saberStoredIndex;

#ifdef _DEBUG
		if (saber_own->client->saberStoredIndex != saberent->s.number)
		{
			//I'm paranoid.
			saberent->think = G_FreeEntity;
			saberent->nextthink = level.time;
			return;
		}
#endif

		WP_saberReactivate(saberent, saber_own);

		if (saber_own->health < 1)
		{
			saber_own->client->ps.saberInFlight = qfalse;
			MakeDeadSaber(saberent);
		}

		saberent->touch = WP_SaberGotHit;
		saberent->think = WP_SaberUpdateSelf;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		saberent->r.svFlags |= SVF_NOCLIENT;
		saberent->s.loopSound = 0;
		saberent->s.loopIsSoundset = qfalse;

		if (saber_own->health > 0)
		{
			//only set this if he's alive. If dead we want to reflect the lack of saber on the corpse, as he died with his saber out.
			saber_own->client->ps.saberInFlight = qfalse;
			WP_SaberRemoveG2Model(saberent);
		}
		saber_own->client->ps.saberEntityState = 0;
		saber_own->client->ps.saberThrowDelay = level.time + 500;
		saber_own->client->ps.saberCanThrow = qfalse;

		return;
	}

	if (((level.time - saber_own->client->saberKnockedTime > MAX_PLAYER_LEAVE_TIME
		&& (saber_own->client->pers.cmd.buttons & BUTTON_ATTACK)) || (saberent->s.pos.trType == TR_STATIONARY
			&& ((saber_own->client->pers.cmd.buttons & BUTTON_ATTACK) || saber_own->client->ps.forceHandExtend == HANDEXTEND_SABERPULL)))
		&& !(saber_own->r.svFlags & SVF_BOT))
	{
		pull_back = qtrue;
	}
	else if (saber_own->r.svFlags & SVF_BOT)
	{
		// 2026-11-10 (audit): "if (saber_own->client->ps.fd.saberAnimLevel != SS_DUAL && level.time - saber_own->client->s...)" had the same code in both branches; kept one
		pull_back = qtrue;
	}
	else if (level.time - saber_own->client->saberKnockedTime > MAX_LEAVE_TIME)
	{
		pull_back = qtrue;
	}
	if (saber_own->flags & FL_NO_SABER_RETURN && saber_own->s.eType == ET_NPC)
	{// a script keeps this NPC's saber on the floor (SET_NO_SABER_RETURN, as SP's FL_NO_SABER_RETURN)
		pull_back = qfalse;
	}

	if (pull_back)
	{
		//Get going back to the owner.
		saber_own->client->ps.saberEntityNum = saber_own->client->saberStoredIndex;

#ifdef _DEBUG
		if (saber_own->client->saberStoredIndex != saberent->s.number)
		{
			//I'm paranoid.
			saber_own->client->saberStoredIndex = saber_own->client->ps.saberEntityNum = saberent->s.number;
		}
#endif
		WP_saberReactivate(saberent, saber_own);

		saberent->touch = WP_SaberGotHit;

		saberent->think = WP_saberBackToOwner;
		saberent->speed = 0;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		saberent->r.contents = CONTENTS_LIGHTSABER;

		G_Sound(saber_own, CHAN_BODY, G_SoundIndex("sound/weapons/force/pull.wav"));
		//reset the angle physics so we don't have don't have weird spinning on return
		VectorCopy(saberent->r.currentAngles, saberent->s.apos.trBase);
		VectorClear(saberent->s.apos.trDelta);
		saberent->s.apos.trType = TR_STATIONARY;

		return;
	}

	G_RunObject(saberent);
	saberent->nextthink = level.time;
}

static void DrownedSaberTouch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	//similar to SaberBounceSound but the saber's owners can also pick up their saber by crouching or rolling over it
	VectorCopy(self->r.currentAngles, self->s.apos.trBase);
	self->s.apos.trBase[PITCH] = 90;

	//be able to pick up a dead saber by crouching/rolling over it while on the ground or by catching it mid-air.
	if (other->s.number != self->r.ownerNum || !other || !other->client)
	{
		//not our owner, or our owner is bad, ignore touch
		return;
	}

	if (self->s.pos.trType == TR_STATIONARY //saber isn't bouncing around.
		//and in a roll or crouching
		&& (BG_InRoll(&other->client->ps, other->client->ps.legsAnim) || PM_CrouchAnim(other->client->ps.legsAnim)))
	{
		other->client->ps.saberEntityNum = other->client->saberStoredIndex;

#ifdef _DEBUG
		if (other->client->saberStoredIndex != self->s.number)
		{
			//I'm paranoid.
			assert(!"Bad saber index!!!");
		}
#endif
		WP_saberReactivate(self, other);

		self->r.contents = CONTENTS_LIGHTSABER;

		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saber_catch.mp3"));

		if (other->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
		{
			other->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
		}
		if (other->client->ps.fd.blockPoints < BLOCKPOINTS_TWENTYFIVE)
		{
			WP_BlockPointsRegenerate(other, BLOCKPOINTS_TWENTYFIVE);
		}

		other->client->ps.saberInFlight = qfalse;
		other->client->ps.saberEntityState = 0;
		other->client->ps.saberCanThrow = qfalse;
		other->client->ps.saberThrowDelay = level.time + 300;

		if (other->client->ps.forceHandExtend == HANDEXTEND_SABERPULL)
		{
			other->client->ps.forceHandExtend = HANDEXTEND_SABERCATCH;
			other->client->ps.forceHandExtendTime = level.time + 200;
		}

		self->touch = WP_SaberGotHit;

		self->think = WP_SaberUpdateSelf;
		self->genericValue5 = 0;
		self->nextthink = level.time + 50;
		WP_SaberRemoveG2Model(self);

		//auto reactive the blade
		other->client->ps.saberHolstered = 0;

		if (other->client->saber[0].soundOn)
		{
			//make activation noise if we have one.
			G_Sound(other, CHAN_WEAPON, other->client->saber[0].soundOn);
		}
	}
}

void WP_saberReactivate(gentity_t* saberent, gentity_t* saber_owner)
{
	saberent->s.saberInFlight = qtrue;

	saberent->s.apos.trType = TR_LINEAR;

	if (saber_owner->client->ps.fd.saberAnimLevel == SS_STAFF)
	{
		saberent->s.apos.trType = TR_LINEAR;
		saberent->s.apos.trDelta[0] = 0;
		saberent->s.apos.trDelta[1] = 800;
		saberent->s.apos.trDelta[2] = 0;
	}
	else
	{
		switch (saber_owner->client->ps.fd.forcePowerLevel[FP_SABERTHROW])
		{
		default:
		case FORCE_LEVEL_1:
			saberent->s.apos.trDelta[0] = 600;
			break;
		case FORCE_LEVEL_2:
			saberent->s.apos.trDelta[0] = 800;
			break;
		case FORCE_LEVEL_3:
			saberent->s.apos.trDelta[0] = 1000;
			break;
		}
		saberent->s.apos.trDelta[1] = 0;
		saberent->s.apos.trDelta[2] = 0;
	}

	saberent->s.pos.trType = TR_LINEAR;
	saberent->s.eType = ET_GENERAL;
	saberent->s.eFlags = 0;
	saberent->s.otherentityNum2 = 0;
	VectorClear(saberent->s.angles2); // out of a body it was stuck in
	saberent->s.modelGhoul2 = 127;

	saberent->parent = saber_owner;

	saberent->genericValue5 = 0;

	WP_SetSaberBoxSize(saberent);

	saberent->touch = WP_thrownSaberTouch;

	saberent->s.weapon = WP_SABER;

	saber_owner->client->ps.saberEntityState = 1;

	trap->LinkEntity((sharedEntity_t*)saberent);
}

#define SABER_BOTRETRIEVE_DELAY 1500
#define SABER_RETRIEVE_DELAY    3000   // Players wait 3 seconds before retrieval
#define SABER_STUCK_TIME        6000   // SP's SES_STUCK_TIME: a player's saber stuck in a wall falls out after 6 seconds

static void WP_saberKnockDown(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* other)
{
	trace_t tr = { 0 };

	// ------------------------------------------------------------
	// Saber is no longer attached to the player
	// ------------------------------------------------------------
	saber_owner->client->ps.saberEntityNum = 0;
	saberent->s.otherentityNum2 = 0;
	VectorClear(saberent->s.angles2); // out of a body it was stuck in

	// Bots retrieve faster than players
	if (saber_owner->r.svFlags & SVF_BOT)
	{
		saber_owner->client->saberKnockedTime = level.time + SABER_BOTRETRIEVE_DELAY;
	}
	else
	{
		saber_owner->client->saberKnockedTime = level.time + SABER_RETRIEVE_DELAY;
	}

	// ------------------------------------------------------------
	// Setup collision and bounding box
	// ------------------------------------------------------------
	saberent->clipmask = MASK_SOLID;

	if (saber_owner->client->ps.fd.saberAnimLevel != SS_DUAL)
	{
		saberent->r.contents = CONTENTS_TRIGGER;
	}

	VectorSet(saberent->r.mins, -3.0f, -3.0f, -1.5f);
	VectorSet(saberent->r.maxs, 3.0f, 3.0f, 1.5f);

	// ------------------------------------------------------------
	// Ensure saber is not spawned inside geometry
	// ------------------------------------------------------------
	trap->Trace(&tr, saberent->r.currentOrigin, saberent->r.mins, saberent->r.maxs,
		saberent->r.currentOrigin, saberent->s.number, saberent->clipmask,
		qfalse, 0, 0);

	if (tr.startsolid || tr.fraction != 1.0f)
	{
		saberent->r.currentOrigin[2] += 20.0f;
		G_SetOrigin(saberent, saberent->r.currentOrigin);

		trap->Trace(&tr, saberent->r.currentOrigin, saberent->r.mins, saberent->r.maxs,
			saberent->r.currentOrigin, saberent->s.number, saberent->clipmask,
			qfalse, 0, 0);

		if (tr.startsolid || tr.fraction != 1.0f)
		{
			G_SetOrigin(saberent, saber_owner->client->ps.origin);
		}
	}

	// ------------------------------------------------------------
	// Angular velocity (spin)
	// ------------------------------------------------------------
	saberent->s.apos.trType = TR_GRAVITY;
	saberent->s.apos.trDelta[0] = Q_irand(200, 800);
	saberent->s.apos.trDelta[1] = Q_irand(200, 800);
	saberent->s.apos.trDelta[2] = Q_irand(200, 800);
	saberent->s.apos.trTime = level.time - 50;

	// ------------------------------------------------------------
	// Linear physics
	// ------------------------------------------------------------
	saberent->s.pos.trType = TR_GRAVITY;
	saberent->s.pos.trTime = level.time - 50;

	saberent->flags |= FL_BOUNCE_HALF;

	// ------------------------------------------------------------
	// Ghoul2 model setup
	// ------------------------------------------------------------
	WP_SaberAddG2Model(saberent,
		saber_owner->client->saber[0].model,
		saber_owner->client->saber[0].skin);

	saberent->s.modelGhoul2 = 1;
	saberent->s.g2radius = 20;

	// ------------------------------------------------------------
	// Entity classification
	// ------------------------------------------------------------
	saberent->s.eType = ET_MISSILE;
	saberent->s.weapon = WP_SABER;

	saberent->speed = level.time + 4000;

	// ------------------------------------------------------------
	// FIXED: Saber stops bouncing after 3 impacts
	// ------------------------------------------------------------
	saberent->bounceCount = 3;

	// ------------------------------------------------------------
	// NEW FIX: Stop spinning once bounceCount is exhausted
	// ------------------------------------------------------------
	// This prevents the saber from spinning forever on the floor.
	VectorClear(saberent->s.apos.trDelta);
	saberent->s.apos.trType = TR_STATIONARY;

	saberent->s.owner = saber_owner->s.number;

	saberent->s.loopSound = 0;
	saberent->s.loopIsSoundset = qfalse;

	saberent->r.svFlags &= ~SVF_NOCLIENT;

	// ------------------------------------------------------------
	// Saber behaviour callbacks
	// ------------------------------------------------------------
	saberent->touch = DrownedSaberTouch;
	saberent->think = DownedSaberThink;
	saberent->nextthink = level.time;

	// ------------------------------------------------------------
	// If knocked by someone else, deflect in their facing direction
	// ------------------------------------------------------------
	if (saber_owner != other && other->inuse && other->client)
	{
		vec3_t other_fwd = { 0 };
		const float deflect_speed = 200.0f;

		AngleVectors(other->client->ps.viewangles, other_fwd, NULL, NULL);

		saberent->s.pos.trDelta[0] = other_fwd[0] * deflect_speed;
		saberent->s.pos.trDelta[1] = other_fwd[1] * deflect_speed;
		saberent->s.pos.trDelta[2] = other_fwd[2] * deflect_speed;
	}

	trap->LinkEntity((sharedEntity_t*)saberent);

	// ------------------------------------------------------------
	// Saber power-off sounds
	// ------------------------------------------------------------
	if (saber_owner->client->saber[0].soundOff)
	{
		G_Sound(saberent, CHAN_BODY, saber_owner->client->saber[0].soundOff);
	}

	if (saber_owner->client->saber[1].soundOff &&
		saber_owner->client->saber[1].model[0])
	{
		G_Sound(saber_owner, CHAN_BODY, saber_owner->client->saber[1].soundOff);
	}

	// ------------------------------------------------------------
	// Holster blades depending on style
	// ------------------------------------------------------------
	if (saber_owner->client->ps.fd.saberAnimLevel == SS_DUAL)
	{
		saber_owner->client->ps.saberHolstered = 1;
	}
	else
	{
		saber_owner->client->ps.saberHolstered = 2;
	}
}

//sort of a silly macro I guess. But if I change anything in here I'll probably want it to be everywhere.
#define SABERINVALID (!saberent || !saberOwner || !other || !saberent->inuse || !saberOwner->inuse || !other->inuse || !saberOwner->client || !other->client || !saberOwner->client->ps.saberEntityNum || saberOwner->client->ps.saberLockTime > (level.time-100))

void WP_SaberRemoveG2Model(gentity_t* saberent)
{
	if (saberent->ghoul2)
	{
		trap->G2API_RemoveGhoul2Models(&saberent->ghoul2);
	}
}

void WP_SaberAddG2Model(gentity_t* saberent, const char* saber_model, const qhandle_t saber_skin)
{
	WP_SaberRemoveG2Model(saberent);
	if (saber_model && saber_model[0])
	{
		saberent->s.modelIndex = G_model_index(saber_model);
	}
	else
	{
		saberent->s.modelIndex = G_model_index(DEFAULT_SABER_MODEL);
	}
	//FIXME: use customSkin?
	trap->G2API_InitGhoul2Model(&saberent->ghoul2, saber_model, saberent->s.modelIndex, saber_skin, 0, 0, 0);
}

// (2026-12-23) SP's grace time (its WP_SaberDisarmed): whoever is worn out keeps his saber the first time, that only starts
// the clock (10 s on g_npcspskill 0, else 8 s). Worn out again after it ran out, and before the same time has gone by once
// more, he loses it. qtrue: he keeps it now. (MP started a clock that had run out again: nobody ever lost it.)
qboolean WP_SaberDisarmProtected(gentity_t* self)
{
	playerState_t* ps = &self->client->ps;
	const int protect_ms = g_npcspskill.integer <= 0 ? 10000 : 8000;

	if (!ps->saberDisarmProtectTime || level.time - ps->saberDisarmProtectTime > protect_ms
		|| ps->saberDisarmProtectTime - level.time > protect_ms) // (from before a restart of the map)
	{
		ps->saberDisarmProtectTime = level.time + protect_ms;
	}
	if (ps->saberDisarmProtectTime > level.time)
	{
		self->client->pers.cmd.buttons &= ~BUTTON_ATTACK; // no strike at once
		return qtrue;
	}
	ps->saberDisarmProtectTime = 0; // the next time starts it anew
	return qfalse;
}

qboolean WP_SaberDisarmed(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity)
{
	if (!saberent || !saber_owner ||
		!saberent->inuse || !saber_owner->inuse ||
		!saber_owner->client)
	{
		return qfalse;
	}

	// Saber entity index 0 is valid, so check < 0 for invalid
	if (saber_owner->client->ps.saberEntityNum < 0)
	{
		return qfalse;
	}

	// Must have a recently updated saber base
	if (level.time - saber_owner->client->lastSaberStorageTime > 150)
	{
		return qfalse;
	}

	// Recently in saberlock? Don't disarm.
	if (saber_owner->client->ps.saberLockTime > level.time - 100)
	{
		return qfalse;
	}

	// Not disarmable at all
	if (saber_owner->client->saber[0].saberFlags & SFL_NOT_DISARMABLE)
	{
		return qfalse;
	}

	// If velocity is zero, don't bother
	if (VectorCompare(velocity, vec3_origin))
	{
		return qfalse;
	}

	if (!G_IsMission() && saber_owner->s.eType != ET_NPC)
	{// outside Missions players and bots keep the saber here, as before
		saber_owner->client->pers.cmd.buttons &= ~BUTTON_ATTACK;

		return qtrue;
	}

	if (WP_SaberDisarmProtected(saber_owner))
	{
		saber_owner->client->pers.cmd.buttons &= ~BUTTON_ATTACK;
	}

	return WP_saberKnockOutOfHand(saberent, saber_owner, velocity);
}

//Make the saber go flying directly out of the owner's hand in the specified direction
qboolean WP_saberKnockOutOfHand(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity)
{
	if (!saberent || !saber_owner ||
		!saberent->inuse || !saber_owner->inuse ||
		!saber_owner->client)
	{
		return qfalse;
	}

	if (!saber_owner->client->ps.saberEntityNum)
	{
		//already gone
		return qfalse;
	}

	if (level.time - saber_owner->client->lastSaberStorageTime > 50)
	{
		//must have a reasonably updated saber base pos
		return qfalse;
	}

	if (saber_owner->client->ps.saberLockTime > level.time - 100)
	{
		return qfalse;
	}
	if (saber_owner->client->saber[0].saberFlags & SFL_NOT_DISARMABLE)
	{
		return qfalse;
	}

	saber_owner->client->ps.saberInFlight = qtrue;
	saber_owner->client->ps.saberEntityState = 1;

	saberent->s.saberInFlight = qfalse; //qtrue;

	saberent->s.pos.trType = TR_LINEAR;
	saberent->s.eType = ET_GENERAL;
	saberent->s.eFlags = 0;

	WP_SaberAddG2Model(saberent, saber_owner->client->saber[0].model, saber_owner->client->saber[0].skin);

	saberent->s.modelGhoul2 = 127;

	saberent->parent = saber_owner;

	saberent->damage = SABER_THROWN_HIT_DAMAGE;
	saberent->methodOfDeath = MOD_SABER;
	saberent->splashMethodOfDeath = MOD_SABER;
	saberent->s.solid = 2;
	saberent->r.contents = CONTENTS_LIGHTSABER;

	saberent->genericValue5 = 0;

	VectorSet(saberent->r.mins, -24.0f, -24.0f, -8.0f);
	VectorSet(saberent->r.maxs, 24.0f, 24.0f, 8.0f);

	saberent->s.genericenemyindex = saber_owner->s.number + 1024;
	saberent->s.weapon = WP_SABER;

	saberent->genericValue5 = 0;

	G_SetOrigin(saberent, saber_owner->client->lastSaberBase_Always); //use this as opposed to the right hand bolt,
	//because I don't want to risk reconstructing the skel again to get it here. And it isn't worth storing.
	WP_saberKnockDown(saberent, saber_owner, saber_owner);
	saber_owner->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCK);
	saber_owner->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
	saber_owner->client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
	saber_owner->client->ps.ManualBlockingFlags &= ~(1 << MBF_BLOCKWALKING);
	saber_owner->client->ps.userInt3 &= ~(1 << FLAG_BLOCKING);
	saber_owner->client->ps.ManualBlockingTime = 0; //Blocking time 1 on
	saber_owner->client->ps.ManualMBlockingTime = 0;
	VectorCopy(velocity, saberent->s.pos.trDelta); //override the velocity on the knocked away saber.

	//don't pull it back on the next frame
	if (saber_owner->client && level.time - saber_owner->client->saberKnockedTime <= MAX_LEAVE_TIME)
	{
		return qtrue;
	}

	WP_BlockPointsRegenerate(saber_owner, BLOCKPOINTS_FATIGUE); //BP Reward blocker

	return qtrue;
}

// SET_SABER_ORIGIN on an NPC (SP's WP_SetSaberOrigin): his saber leaves the hand and drops at this place - the saber
// on the floor of a cutscene. It lies as one knocked out of his hand: he gets it back after a moment (DownedSaberThink)
// unless the script also set SET_NO_SABER_RETURN. One that already lies somewhere is moved there
void WP_SetSaberOriginNPC(gentity_t* self, vec3_t new_org)
{
	gentity_t* saberent;

	if (!self || !self->client || self->s.eType != ET_NPC)
	{
		return;
	}
	if (self->client->ps.saberEntityNum > 0 && self->client->ps.saberEntityNum < ENTITYNUM_WORLD)
	{
		if (self->client->ps.saberInFlight)
		{// thrown and on its way
			return;
		}
		saberent = &g_entities[self->client->ps.saberEntityNum];
		// WP_saberKnockOutOfHand starts it at the blade's last stored place and wants that one fresh; the place is set below
		self->client->lastSaberStorageTime = level.time;
		if (!WP_saberKnockOutOfHand(saberent, self, vec3_origin))
		{
			return;
		}
	}
	else
	{
		saberent = &g_entities[self->client->saberStoredIndex];
		if (!self->client->saberStoredIndex || !saberent->inuse || saberent->think != DownedSaberThink)
		{// he has no saber, or it is not lying around
			return;
		}
	}
	G_SetOrigin(saberent, new_org);
	saberent->s.pos.trType = TR_GRAVITY; // falls to the floor from there
	saberent->s.pos.trTime = level.time;
	trap->LinkEntity((sharedEntity_t*)saberent);
}

//Knock the saber out of the hands of saberOwner using the net momentum between saberOwner and others net momentum
qboolean WP_ButterFingers(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* other, const trace_t* tr)
{
	vec3_t svelocity = { 0 }, ovelocity = { 0 };
	vec3_t sswing = { 0 }, oswing = { 0 };
	vec3_t dir = { 0 };

	VectorClear(svelocity);
	VectorClear(ovelocity);
	VectorClear(sswing);
	VectorClear(oswing);

	if (!saber_owner->client->olderIsValid || level.time - saber_owner->client->lastSaberStorageTime >= 200
		|| !saber_owner->client->ps.saberEntityNum || saber_owner->client->ps.saberInFlight)
	{
		//old or bad saberOwner data or you don't have a saber in your hand.  We're kind of screwed so just return.
		return qfalse;
	}
	VectorSubtract(saber_owner->client->lastSaberBase_Always, saber_owner->client->olderSaberBase, sswing);
	VectorAdd(saber_owner->client->ps.velocity, sswing, sswing);

	if (other && other->client && other->inuse)
	{
		if (other->client->olderIsValid && level.time - other->client->lastSaberStorageTime >= 200
			&& other->client->ps.saberEntityNum && !other->client->ps.saberInFlight)
		{
			VectorSubtract(other->client->lastSaberBase_Always, other->client->olderSaberBase, oswing);
			VectorCopy(other->client->ps.velocity, ovelocity);
			VectorAdd(ovelocity, oswing, oswing);
		}
		else if (other->client->ps.velocity)
		{
			VectorCopy(other->client->ps.velocity, oswing);
		}
	}
	else
	{
		//No useable client data....ok  Let's try just bouncing off of the impact surface then.
		//scale things back a bit for realism.
		VectorScale(sswing, SABER_ELASTIC_RATIO, sswing);

		if (DotProduct(tr->plane.normal, sswing) > 0)
		{
			//weird impact as the saber is moving away from the impact plane.  Oh well.
			VectorScale(tr->plane.normal, -VectorLength(sswing), oswing);
		}
		else
		{
			VectorScale(tr->plane.normal, VectorLength(sswing), oswing);
		}
	}

	if (DotProduct(sswing, oswing) > 0)
	{
		VectorSubtract(oswing, sswing, dir);
	}
	else
	{
		VectorAdd(oswing, sswing, dir);
	}
	//don't pull it back on the next frame
	if (level.time - saber_owner->client->saberKnockedTime <= MAX_LEAVE_TIME)
	{
		saber_owner->client->buttons &= ~BUTTON_ATTACK;
	}

	return WP_saberKnockOutOfHand(saberent, saber_owner, dir);
}

extern qboolean BG_InExtraDefenseSaberMove(int move);

//Called upon an enemy actually slashing into a thrown saber
qboolean WP_saberCheckKnockdown_Smashed(gentity_t* saberent, gentity_t* saberOwner, const gentity_t* other,
	const int damage)
{
	if (SABERINVALID)
	{
		return qfalse;
	}

	if (!saberOwner->client->ps.saberInFlight)
	{
		//can only do this if the saber is already actually in flight
		return qfalse;
	}

	if (other
		&& other->inuse
		&& other->client
		&& BG_InExtraDefenseSaberMove(other->client->ps.saberMove))
	{
		//make sure the blow was strong enough
		WP_saberKnockDown(saberent, saberOwner, other);
		return qtrue;
	}

	if (damage > 10)
	{
		//make sure the blow was strong enough
		WP_saberKnockDown(saberent, saberOwner, other);
		return qtrue;
	}
	return qtrue;
}

//Called upon blocking a thrown saber. If the throw level compared to the blocker's defense level
//is inferior, or equal and a random factor is met, then the saber will be tossed to the ground.
qboolean WP_saberCheckKnockdown_Thrown(gentity_t* saberent, gentity_t* saberOwner, const gentity_t* other)
{
	qboolean toss_it = qfalse;

	if (SABERINVALID)
	{
		return qfalse;
	}

	const int defen_level = other->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE];
	const int throw_level = saberOwner->client->ps.fd.forcePowerLevel[FP_SABERTHROW];

	if (defen_level > throw_level)
	{
		toss_it = qtrue;
	}
	else if (defen_level == throw_level && Q_irand(1, 10) <= 4)
	{
		toss_it = qtrue;
	}

	if (toss_it)
	{
		WP_saberKnockDown(saberent, saberOwner, other);
		return qtrue;
	}

	return qfalse;
}

// The speed a returning thrown saber flies at, by how far it still is from its owner's hand (Jace 2026-12-17; the same
// in SJE + MD9, SP + MP, for players, bots and NPCs): 700, then it slows down step by step as it comes in - 600, 500,
// 400, 300, 200 - to 100 for the last metre before the catch
static float WP_SaberReturnSpeed(const float dist)
{
	if (dist > 320.0f)
	{
		return 600.0f;
	}
	if (dist > 272.0f)
	{
		return 550.0f;
	}
	if (dist > 224.0f)
	{
		return 500.0f;
	}
	if (dist > 176.0f)
	{
		return 450.0f;
	}
	if (dist > 128.0f)
	{
		return 400.0f;
	}
	if (dist > 80.0f)
	{
		return 350.0f;
	}
	return 300.0f; // the last metre
}

void WP_saberBackToOwner(gentity_t* saberent)
{
	gentity_t* saber_owner = &g_entities[saberent->r.ownerNum];
	vec3_t dir = { 0 };

	if (saberent->r.ownerNum == ENTITYNUM_NONE)
	{
		MakeDeadSaber(saberent);
		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (!saber_owner->inuse ||
		!saber_owner->client ||
		saber_owner->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		MakeDeadSaber(saberent);
		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (saber_owner->client->ps.forceHandExtend != HANDEXTEND_SABERPULL)
	{
		saber_owner->client->ps.forceHandExtend = HANDEXTEND_SABERPULL;
	}

	if (saber_owner->health < 1 ||
		!saber_owner->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE])
	{
		saberent->touch = WP_SaberGotHit;
		saberent->think = WP_SaberUpdateSelf;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		if (saber_owner->client &&
			saber_owner->client->saber[0].soundOff)
		{
			G_Sound(saberent, CHAN_AUTO, saber_owner->client->saber[0].soundOff);
		}

		MakeDeadSaber(saberent);

		saberent->r.svFlags |= SVF_NOCLIENT;
		saberent->r.contents = CONTENTS_LIGHTSABER;
		WP_SetSaberBoxSize(saberent);
		saberent->s.loopSound = 0;
		saberent->s.loopIsSoundset = qfalse;
		WP_SaberRemoveG2Model(saberent);

		saber_owner->client->ps.saberInFlight = qfalse;
		saber_owner->client->ps.saberEntityState = 0;
		saber_owner->client->ps.saberThrowDelay = level.time + 500;
		saber_owner->client->ps.saberCanThrow = qfalse;

		return;
	}

	assert(saber_owner->client->ps.saberEntityNum == saberent->s.number ||
		saber_owner->client->saberStoredIndex == saberent->s.number);

	saber_owner->client->ps.saberEntityNum = saberent->s.number;
	saberent->r.contents = CONTENTS_LIGHTSABER;

	VectorSubtract(saberent->pos1, saberent->r.currentOrigin, dir);
	const float owner_len = VectorLength(dir);

	if (saberent->speed < level.time)
	{
		float base_speed = 0.0f;

		VectorNormalize(dir);

		WP_saberMoveBack(saberent);
		VectorCopy(saberent->r.currentOrigin, saberent->s.pos.trBase);

		// (Jace 2026-12-17) 700, slowing down to 100 for the last metre (WP_SaberReturnSpeed) - everyone the same, each frame
		base_speed = WP_SaberReturnSpeed(owner_len);
		saberent->speed = level.time;
		VectorScale(dir, base_speed, saberent->s.pos.trDelta);

		saberent->s.pos.trTime = level.time;
	}

	if (saber_owner->client->ps.saberEntityNum == saberent->s.number)
	{
		if (!(saber_owner->client->saber[0].saberFlags & SFL_RETURN_DAMAGE) ||
			saber_owner->client->ps.saberHolstered)
		{
			saberent->s.saberInFlight = qfalse;
		}

		saberent->s.loopSound = saber_owner->client->saber[0].soundLoop;
		saberent->s.loopIsSoundset = qfalse;

		if (saber_owner->client->ps.forceHandExtend != HANDEXTEND_SABERPULL &&
			owner_len <= 180)
		{
			saber_owner->client->ps.forceHandExtend = HANDEXTEND_SABERPULL;
		}

		// SABER CATCH
		if (owner_len <= 32)
		{
			G_Sound(saberent, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saber_catch.mp3"));

			if (saber_owner->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
			{
				saber_owner->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
			}
			if (saber_owner->client->ps.fd.blockPoints < BLOCKPOINTS_TWENTYFIVE)
			{
				WP_BlockPointsRegenerate(saber_owner, BLOCKPOINTS_TWENTYFIVE);
			}

			saber_owner->client->ps.saberInFlight = qfalse;
			saber_owner->client->ps.saberEntityState = 0;
			saber_owner->client->ps.saberCanThrow = qfalse;
			saber_owner->client->ps.saberThrowDelay = level.time + 300;

			if (saber_owner->client->ps.forceHandExtend == HANDEXTEND_SABERPULL)
			{
				saber_owner->client->ps.forceHandExtend = HANDEXTEND_SABERCATCH;
				saber_owner->client->ps.forceHandExtendTime = level.time + 200;
			}

			// fatigue + regen
			if (saber_owner->r.svFlags & SVF_BOT)
			{
				// Reset extreme fatigue
				if (saber_owner->client->ps.saberFatigueChainCount >= MISHAPLEVEL_TEN)
				{
					saber_owner->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
				}

				// Regenerate block and force
				WP_BlockPointsRegenerate(saber_owner, BLOCKPOINTS_TWENTYFIVE);
				WP_ForcePowerRegenerate(saber_owner, BLOCKPOINTS_TWENTYFIVE);

				// Reset saber state
				saber_owner->client->ps.saberMove = LS_READY;
				saber_owner->client->ps.saberBlocked = BLOCKED_NONE;

				// (2026-11-09, DH: bots freeze for a few seconds after catching their thrown saber) A bot no longer
				// plays a second draw anim (BOTH_STAND1TO2) 1.2 s after the catch and a style switch with the put away
				// anim (BOTH_STAND2TO1) 2.5 s after it: the catch itself already plays the draw (HANDEXTEND_SABERCATCH),
				// as for a player, and the bot AI picks its style in the fight. Any of those still pending is cleared.
				saber_owner->client->botPendingFlags &= ~(BOT_SABER_PENDING_MASK | BOT_PENDING_STAND_ANIM);
			}
			else
			{
				if (saber_owner->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
					saber_owner->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
			}

			saberent->touch = WP_SaberGotHit;
			saberent->think = WP_SaberUpdateSelf;
			saberent->genericValue5 = 0;
			saberent->nextthink = level.time + 50;
			WP_SaberRemoveG2Model(saberent);
			saber_owner->client->ps.saberHolstered = 0;

			if (saber_owner->client->saber[0].soundOn)
			{
				G_Sound(saber_owner, CHAN_WEAPON, saber_owner->client->saber[0].soundOn);
			}

			return;
		}

		WP_saberMoveBack(saberent);
	}

	saberent->nextthink = level.time;
}

void WP_thrownSaberBallistics(gentity_t* saberEnt, const gentity_t* saber_own, qboolean stuck);

void WP_thrownSaberTouch(gentity_t* saberent, gentity_t* other, const trace_t* trace)
{
	gentity_t* hitEnt = other;
	gentity_t* saber_own = &g_entities[saberent->r.ownerNum];

	if (other && other->s.number == saberent->r.ownerNum)
	{
		return;
	}
	if (other &&
		!(saber_own->r.svFlags & SVF_BOT) && // players' sabers only (this tested the world entity)
		other->s.number == ENTITYNUM_WORLD &&
		saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_2)
	{
		// Reject floors and ceilings
		if (trace->plane.normal[2] >= 0.8f || trace->plane.normal[2] <= -0.8f)
		{
			// too horizontal to stick
		}
		else
		{
			// Blade direction is the UP vector, not forward
			vec3_t bladeDir = { 0 };
			AngleVectors(saberent->r.currentAngles, NULL, NULL, bladeDir);

			// Wall normal points OUT of the wall → invert it
			vec3_t wallInward = { 0 };
			VectorScale(trace->plane.normal, -1.0f, wallInward);

			// Blade must be pointing INTO the wall (SP's 0.35, 2026-12-15)
			if (DotProduct(bladeDir, wallInward) > 0.35f)
			{
				WP_thrownSaberBallistics(saberent, saber_own, qtrue);
				return;
			}
		}
	}

	if (other && other->r.ownerNum < MAX_CLIENTS &&
		other->r.contents & CONTENTS_LIGHTSABER &&
		g_entities[other->r.ownerNum].client &&
		g_entities[other->r.ownerNum].inuse)
	{
		hitEnt = &g_entities[other->r.ownerNum];
	}

	//we'll skip the dist check, since we don't really care about that (we just hit it physically)
	void (*think_before)(gentity_t*) = saberent->think;
	WP_CheckThrownSaberDamaged(saberent, &g_entities[saberent->r.ownerNum], hitEnt, 256, 0, qtrue);
	if (WP_SaberStuckInBody(saberent) || saberent->think != think_before)
	{//the throw killed and the saber stuck in the body, or the hit already sent it down / back to its owner
		//(WP_CheckThrownSaberDamaged calls this again for that: no second knockdown)
		return;
	}
	VectorCopy(saberent->r.currentOrigin, saberent->s.pos.trBase);
	VectorCopy(saberent->r.currentAngles, saberent->s.apos.trBase);

	if (saber_own->r.svFlags & SVF_BOT && level.time - saber_own->client->saberKnockedTime > SABER_BOTRETRIEVE_DELAY)
	{
		WP_saberReactivate(saberent, saber_own);

		saberent->touch = WP_SaberGotHit;
		saberent->think = WP_saberBackToOwner;
		saberent->speed = 0;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		saberent->r.contents = CONTENTS_LIGHTSABER;
	}
	else
	{
		WP_saberKnockDown(saberent, saber_own, saber_own);
	}
}

#define SABER_MAX_THROW_DISTANCE 1000

// Players use SP's held-flight timing and steering; bots keep MP's normal retrieval rules.
#define SABER_THROW_SP_DIST			400.0f
#define SABER_THROW_SP_DIST1		256.0f
#define SABER_THROW_SP_MIN_OUT		1000
#define SABER_THROW_SP_MAX_OUT		3000

static vec3_t s_saberThrowOrigin[MAX_GENTITIES];
static int s_saberThrowTime[MAX_GENTITIES];
static int s_saberThrowDrain[MAX_GENTITIES];

// Send the thrown saber back to its owner's hand (as the bots' release below, without their retrieve delay).
// (Jace 2026-12-17, as MD9 SP WP_SaberReturn in its modes 1 and 2) with g_sabermustreturn 0 a player can't call his
// thrown saber back while his Force is under 5, his block points under 12, or he holds block: it flies on (and ends
// on the floor) until he can
static qboolean WP_SaberThrowCantComeBack(const gentity_t* saber_own)
{
	const playerState_t* ps = &saber_own->client->ps;

	if (g_sabermustreturn.integer || saber_own->r.svFlags & SVF_BOT)
	{
		return qfalse;
	}
	return ps->fd.forcePower < 5 || ps->fd.blockPoints < 12
		|| ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK | 1 << MBF_HOLDINGBLOCKANDATTACK) ? qtrue : qfalse;
}

static void WP_SaberThrowComeBack(gentity_t* saberent, gentity_t* saber_own)
{
	if (WP_SaberThrowCantComeBack(saber_own))
	{
		return; // (it flies on)
	}
	saberent->s.eFlags &= ~EF_MISSILE_STICK;
	WP_saberReactivate(saberent, saber_own);
	saberent->touch = WP_SaberGotHit;
	saberent->think = WP_saberBackToOwner;
	saberent->speed = 0;
	saberent->genericValue5 = 0;
	saberent->nextthink = level.time;
	saberent->r.contents = CONTENTS_LIGHTSABER;
}

// DH 2026-11-01 (TFU: lift an enemy with grip, throw the saber into him): while my grip / grasp holds an enemy the
// thrown saber flies at his chest, not where the crosshair is (g_saberThrowGripAim 0 = old). dir_out = from -> chest
static qboolean WP_SaberThrowGripAim(const gentity_t* self, const vec3_t from, vec3_t dir_out)
{
	const gentity_t* target = NULL;
	vec3_t chest = { 0 }, dir = { 0 };

	if (!g_saberThrowGripAim.integer || !self->client)
	{
		return qfalse;
	}
	if (self->client->ps.fd.forcePowersActive & (1 << FP_GRIP)
		&& self->client->ps.fd.forceGripentity_num >= 0 && self->client->ps.fd.forceGripentity_num < ENTITYNUM_WORLD)
	{
		target = &g_entities[self->client->ps.fd.forceGripentity_num];
	}
	else if (self->client->ps.fd.forcePowersActive & (1 << FP_GRASP)
		&& self->client->graspEntityNum > 0 && self->client->graspEntityNum <= ENTITYNUM_WORLD)
	{
		target = &g_entities[self->client->graspEntityNum - 1];
	}
	if (!target || target == self || !target->inuse || !target->client || target->health <= 0)
	{
		return qfalse;
	}
	VectorCopy(target->r.currentOrigin, chest);
	chest[2] += target->r.maxs[2] * 0.5f;
	VectorSubtract(chest, from, dir);
	if (VectorNormalize(dir) < 1.0f)
	{
		return qfalse;
	}
	VectorCopy(dir, dir_out);
	return qtrue;
}

// WP_SaberThrowShouldDrop (Jace 2026-12-17): a player's thrown saber flies by MP's own rules again (SP's flight,
// WP_SaberThrowSPFlight, is gone). Where it ends - let go, level 3 out of Force, as far as its level throws - with
// g_sabermustreturn 0 at saber throw 2 and 3 it falls to the ground, but only once it is past where saber throw 1
// turns back (256 from the eyes): closer, it comes back. Level 1 and g_sabermustreturn 1: it comes back. Players
// only - bots keep their own rules. The same in SJE + MD9, SP + MP.
static qboolean WP_SaberThrowShouldDrop(const gentity_t* saberent, const gentity_t* saber_own)
{
	vec3_t eye = { 0 };

	if (g_sabermustreturn.integer || !saber_own->client
		|| saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] < FORCE_LEVEL_2)
	{
		return qfalse;
	}
	VectorCopy(saber_own->client->ps.origin, eye);
	eye[2] += saber_own->client->ps.viewheight;
	return Distance(eye, saberent->r.currentOrigin) >= SABER_THROW_SP_DIST1 ? qtrue : qfalse;
}

// the end of a player's throw: it falls, or comes back to his hand (WP_SaberThrowShouldDrop)
static void WP_SaberThrowPlayerEnd(gentity_t* saberent, gentity_t* saber_own)
{
	if (WP_SaberThrowShouldDrop(saberent, saber_own))
	{
		G_RunObject(saberent);
		WP_thrownSaberBallistics(saberent, saber_own, qfalse);
	}
	else
	{
		WP_SaberThrowComeBack(saberent, saber_own);
	}
}

static void WP_saberFirstThrown(gentity_t* saberent)
{
	vec3_t v_sub = { 0 };
	gentity_t* saber_own = &g_entities[saberent->r.ownerNum];

	if (saberent->r.ownerNum == ENTITYNUM_NONE)
	{
		MakeDeadSaber(saberent);

		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (!saber_own ||
		!saber_own->inuse ||
		!saber_own->client ||
		saber_own->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		MakeDeadSaber(saberent);

		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (saber_own->health < 1 || !saber_own->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE])
	{
		//He's dead, just go back to our normal saber status
		saberent->touch = WP_SaberGotHit;
		saberent->think = WP_SaberUpdateSelf;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		if (saber_own->client &&
			saber_own->client->saber[0].soundOff)
		{
			G_Sound(saberent, CHAN_AUTO, saber_own->client->saber[0].soundOff);
		}
		MakeDeadSaber(saberent);

		saberent->r.svFlags |= SVF_NOCLIENT;
		saberent->r.contents = CONTENTS_LIGHTSABER;
		WP_SetSaberBoxSize(saberent);
		saberent->s.loopSound = 0;
		saberent->s.loopIsSoundset = qfalse;
		WP_SaberRemoveG2Model(saberent);

		saber_own->client->ps.saberInFlight = qfalse;
		saber_own->client->ps.saberEntityState = 0;
		saber_own->client->ps.saberThrowDelay = level.time + 500;
		saber_own->client->ps.saberCanThrow = qfalse;

		return;
	}

	if (BG_HasYsalamiri(level.gametype, &saber_own->client->ps))
	{
		WP_thrownSaberBallistics(saberent, saber_own, qfalse);
		goto runMin;
	}

	if (!BG_CanUseFPNow(level.gametype, &saber_own->client->ps, level.time, FP_SABERTHROW))
	{
		WP_thrownSaberBallistics(saberent, saber_own, qfalse);
		goto runMin;
	}

	VectorSubtract(saber_own->client->ps.origin, saberent->r.currentOrigin, v_sub);
	const float v_len = VectorLength(v_sub);

	if (v_len >= 300 && saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] == FORCE_LEVEL_1)
	{
		if (!(saber_own->r.svFlags & SVF_BOT))
		{
			// saber throw level 1 at its full distance: a player's comes back (as SP)
			WP_SaberThrowComeBack(saberent, saber_own);
			goto runMin;
		}
		WP_thrownSaberBallistics(saberent, saber_own, qfalse);
		goto runMin;
	}

	if (v_len >= SABER_MAX_THROW_DISTANCE * saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW])
	{
		if (!(saber_own->r.svFlags & SVF_BOT))
		{
			WP_SaberThrowPlayerEnd(saberent, saber_own); // as far as its level throws: falls or comes back (2026-12-17)
			goto runMin;
		}
		WP_thrownSaberBallistics(saberent, saber_own, qfalse);
		goto runMin;
	}

	if (!(saber_own->client->pers.cmd.buttons & BUTTON_ALT_ATTACK) && !(saber_own->r.svFlags & SVF_BOT))
	{
		// a player let go: falls or comes back (WP_SaberThrowShouldDrop, 2026-12-17)
		WP_SaberThrowPlayerEnd(saberent, saber_own);
		goto runMin;
	}
	if (!(saber_own->client->pers.cmd.buttons & BUTTON_ALT_ATTACK))
	{
		//we want to pull the saber back.
		saberent->s.eFlags &= ~EF_MISSILE_STICK;
		WP_saberReactivate(saberent, saber_own);
		saberent->touch = WP_SaberGotHit;

		if (level.time - saber_own->client->saberKnockedTime > SABER_BOTRETRIEVE_DELAY)
		{
			saberent->think = WP_saberBackToOwner;
		}
		else
		{
			G_RunObject(saberent);
			WP_thrownSaberBallistics(saberent, saber_own, qfalse);
		}
		saberent->speed = 0;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;
		saberent->r.contents = CONTENTS_LIGHTSABER;
	}

	if (saber_own->client->ps.fd.forcePowerDebounce[FP_SABERTHROW] < level.time
		&& saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_3)
	{
		WP_ForcePowerDrain(&saber_own->client->ps, FP_SABERTHROW, 2);
		if (saber_own->client->ps.fd.forcePower < 1)
		{
			WP_ForcePowerStop(saber_own, FP_SABERTHROW);
			if (!(saber_own->r.svFlags & SVF_BOT))
			{
				// a player's level 3 throw out of Force: falls or comes back (WP_SaberThrowShouldDrop, 2026-12-17)
				saber_own->client->ps.fd.forcePowerDebounce[FP_SABERTHROW] = level.time + 1000;
				WP_SaberThrowPlayerEnd(saberent, saber_own);
				goto runMin;
			}
		}

		saber_own->client->ps.fd.forcePowerDebounce[FP_SABERTHROW] = level.time + 1000;
	}

	// we don't want to have any physical control over the thrown saber's path. basejka code.
	//bots need this!
	if (saber_own->r.svFlags & SVF_BOT && saberent->speed < level.time)
	{
		vec3_t fwd = { 0 }, trace_from = { 0 }, trace_to = { 0 }, dir = { 0 };
		trace_t tr = { 0 };

		AngleVectors(saber_own->client->ps.viewangles, fwd, 0, 0);

		VectorCopy(saber_own->client->ps.origin, trace_from);
		trace_from[2] += saber_own->client->ps.viewheight;

		VectorCopy(trace_from, trace_to);
		if (saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_3)
		{
			trace_to[0] += fwd[0] * 300;
			trace_to[1] += fwd[1] * 300;
			trace_to[2] += fwd[2] * 300;
		}
		else
		{
			//
		}

		if (level.time > SABER_BOTRETRIEVE_DELAY)
		{
			WP_saberMoveBack(saberent);
		}

		VectorCopy(saberent->r.currentOrigin, saberent->s.pos.trBase);

		if (saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_3)
		{
			//if highest saber throw rank, we can direct the saber toward players directly by looking at them
			trap->Trace(&tr, trace_from, NULL, NULL, trace_to, saber_own->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		}
		else
		{
			trap->Trace(&tr, trace_from, NULL, NULL, trace_to, saber_own->s.number, MASK_SOLID, qfalse, 0, 0);
		}

		VectorSubtract(tr.endpos, saberent->r.currentOrigin, dir);

		VectorNormalize(dir);

		VectorScale(dir, 500, saberent->s.pos.trDelta);
		saberent->s.pos.trTime = level.time;

		if (saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_3)
		{
			//we'll treat them to a quicker update rate if their throw rank is high enough
			saberent->speed = level.time + 300;
		}
		else
		{
			saberent->speed = level.time + 400;
		}
	}
	// holding an enemy with grip / grasp: the thrown saber keeps flying into him while he is lifted (DH 2026-11-01)
	if (!(saber_own->r.svFlags & SVF_BOT) && saberent->think == WP_saberFirstThrown
		&& saberent->s.pos.trType == TR_LINEAR && !(saberent->s.eFlags & EF_MISSILE_STICK))
	{
		vec3_t aim = { 0 };
		if (WP_SaberThrowGripAim(saber_own, saberent->r.currentOrigin, aim))
		{
			float speed = VectorLength(saberent->s.pos.trDelta);
			if (speed < 400.0f)
			{
				speed = 400.0f;
			}
			VectorCopy(saberent->r.currentOrigin, saberent->s.pos.trBase);
			VectorScale(aim, speed, saberent->s.pos.trDelta);
			// 2026-12-22: from here on since the last frame. With level.time it was where it is now, in every frame: the saber
			// hung in the air beside the hand and never came to the one he holds
			saberent->s.pos.trTime = level.previousTime;
		}
	}
runMin:
	G_RunObject(saberent);
}

void UpdateClientRenderBolts(gentity_t* self, vec3_t render_origin, vec3_t render_angles)
{
	mdxaBone_t boltMatrix = { 0 };
	renderInfo_t* ri = &self->client->renderInfo;

	if (!self->ghoul2)
	{
		VectorCopy(self->client->ps.origin, ri->headPoint);
		VectorCopy(self->client->ps.origin, ri->handRPoint);
		VectorCopy(self->client->ps.origin, ri->handLPoint);
		VectorCopy(self->client->ps.origin, ri->torsoPoint);
		VectorCopy(self->client->ps.origin, ri->crotchPoint);
		VectorCopy(self->client->ps.origin, ri->footRPoint);
		VectorCopy(self->client->ps.origin, ri->footLPoint);
	}
	else
	{
		//head
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->headBolt, &boltMatrix, render_angles, render_origin, level.time,
			NULL, self->modelScale);
		ri->headPoint[0] = boltMatrix.matrix[0][3];
		ri->headPoint[1] = boltMatrix.matrix[1][3];
		ri->headPoint[2] = boltMatrix.matrix[2][3];

		//right hand
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handRBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->handRPoint[0] = boltMatrix.matrix[0][3];
		ri->handRPoint[1] = boltMatrix.matrix[1][3];
		ri->handRPoint[2] = boltMatrix.matrix[2][3];

		//left hand
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handLBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->handLPoint[0] = boltMatrix.matrix[0][3];
		ri->handLPoint[1] = boltMatrix.matrix[1][3];
		ri->handLPoint[2] = boltMatrix.matrix[2][3];

		//chest
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->torsoBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->torsoPoint[0] = boltMatrix.matrix[0][3];
		ri->torsoPoint[1] = boltMatrix.matrix[1][3];
		ri->torsoPoint[2] = boltMatrix.matrix[2][3];

		//crotch
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->crotchBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->crotchPoint[0] = boltMatrix.matrix[0][3];
		ri->crotchPoint[1] = boltMatrix.matrix[1][3];
		ri->crotchPoint[2] = boltMatrix.matrix[2][3];

		//right foot
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->footRBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->footRPoint[0] = boltMatrix.matrix[0][3];
		ri->footRPoint[1] = boltMatrix.matrix[1][3];
		ri->footRPoint[2] = boltMatrix.matrix[2][3];

		//left foot
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->footLBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->footLPoint[0] = boltMatrix.matrix[0][3];
		ri->footLPoint[1] = boltMatrix.matrix[1][3];
		ri->footLPoint[2] = boltMatrix.matrix[2][3];
	}

	self->client->renderInfo.boltValidityTime = level.time;
}

static void UpdateClientRenderinfo(gentity_t* self, vec3_t render_origin, vec3_t render_angles)
{
	renderInfo_t* ri = &self->client->renderInfo;
	if (ri->mPCalcTime < level.time)
	{
		//We're just going to give rough estimates on most of this stuff,
		//it's not like most of it matters.

#if 0 //#if 0'd since it's a waste setting all this to 0 each frame.
		//Should you wish to make any of this valid then feel free to do so.
		ri->headYawRangeLeft = ri->headYawRangeRight = ri->headPitchRangeUp = ri->headPitchRangeDown = 0;
		ri->torsoYawRangeLeft = ri->torsoYawRangeRight = ri->torsoPitchRangeUp = ri->torsoPitchRangeDown = 0;

		ri->torsoFpsMod = ri->legsFpsMod = 0;

		VectorClear(ri->customRGB);
		ri->customAlpha = 0;
		ri->renderFlags = 0;
		ri->lockYaw = 0;

		VectorClear(ri->headAngles);
		VectorClear(ri->torsoAngles);

		//VectorClear(ri->eyeAngles);

		ri->legsYaw = 0;
#endif

		if (self->ghoul2 &&
			self->ghoul2 != ri->lastG2)
		{
			//the g2 instance changed, so update all the bolts.
			//rwwFIXMEFIXME: Base on skeleton used? Assuming humanoid currently.
			ri->lastG2 = self->ghoul2;

			if (BG_AnimSetIsHumanoidLike(self->localAnimIndex))
			{
				ri->headBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*head_eyes");
				ri->handRBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_hand");
				ri->handLBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_hand");
				ri->torsoBolt = trap->G2API_AddBolt(self->ghoul2, 0, "thoracic");
				ri->crotchBolt = trap->G2API_AddBolt(self->ghoul2, 0, "pelvis");
				ri->footRBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_leg_foot");
				ri->footLBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_leg_foot");
				ri->motionBolt = trap->G2API_AddBolt(self->ghoul2, 0, "Motion");
			}
			else
			{
				ri->headBolt = -1;
				ri->handRBolt = -1;
				ri->handLBolt = -1;
				ri->torsoBolt = -1;
				ri->crotchBolt = -1;
				ri->footRBolt = -1;
				ri->footLBolt = -1;
				ri->motionBolt = -1;
			}

			ri->lastG2 = self->ghoul2;
		}

		VectorCopy(self->client->ps.viewangles, self->client->renderInfo.eyeAngles);

		//we'll just say the legs/torso are whatever the first frame of our current anim is.
		ri->torsoFrame = bgAllAnims[self->localAnimIndex].anims[self->client->ps.torsoAnim].firstFrame;
		ri->legsFrame = bgAllAnims[self->localAnimIndex].anims[self->client->ps.legsAnim].firstFrame;
		if (g_debugServerSkel.integer)
		{
			//Alright, I was doing this, but it's just too slow to do every frame.
			//From now on if we want this data to be valid we're going to have to make a verify call for it before
			//accessing it. I'm only doing this now if we want to debug the server skel by drawing lines from bolt
			//positions every frame.
			mdxaBone_t boltMatrix = { 0 };

			if (!self->ghoul2)
			{
				VectorCopy(self->client->ps.origin, ri->headPoint);
				VectorCopy(self->client->ps.origin, ri->handRPoint);
				VectorCopy(self->client->ps.origin, ri->handLPoint);
				VectorCopy(self->client->ps.origin, ri->torsoPoint);
				VectorCopy(self->client->ps.origin, ri->crotchPoint);
				VectorCopy(self->client->ps.origin, ri->footRPoint);
				VectorCopy(self->client->ps.origin, ri->footLPoint);
			}
			else
			{
				//head
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->headBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->headPoint[0] = boltMatrix.matrix[0][3];
				ri->headPoint[1] = boltMatrix.matrix[1][3];
				ri->headPoint[2] = boltMatrix.matrix[2][3];

				//right hand
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handRBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->handRPoint[0] = boltMatrix.matrix[0][3];
				ri->handRPoint[1] = boltMatrix.matrix[1][3];
				ri->handRPoint[2] = boltMatrix.matrix[2][3];

				//left hand
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handLBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->handLPoint[0] = boltMatrix.matrix[0][3];
				ri->handLPoint[1] = boltMatrix.matrix[1][3];
				ri->handLPoint[2] = boltMatrix.matrix[2][3];

				//chest
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->torsoBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->torsoPoint[0] = boltMatrix.matrix[0][3];
				ri->torsoPoint[1] = boltMatrix.matrix[1][3];
				ri->torsoPoint[2] = boltMatrix.matrix[2][3];

				//crotch
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->crotchBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->crotchPoint[0] = boltMatrix.matrix[0][3];
				ri->crotchPoint[1] = boltMatrix.matrix[1][3];
				ri->crotchPoint[2] = boltMatrix.matrix[2][3];

				//right foot
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->footRBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->footRPoint[0] = boltMatrix.matrix[0][3];
				ri->footRPoint[1] = boltMatrix.matrix[1][3];
				ri->footRPoint[2] = boltMatrix.matrix[2][3];

				//left foot
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->footLBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->footLPoint[0] = boltMatrix.matrix[0][3];
				ri->footLPoint[1] = boltMatrix.matrix[1][3];
				ri->footLPoint[2] = boltMatrix.matrix[2][3];
			}

			//Now draw the skel for debug
			G_TestLine(ri->headPoint, ri->torsoPoint, 0x000000ff, 50);
			G_TestLine(ri->torsoPoint, ri->handRPoint, 0x000000ff, 50);
			G_TestLine(ri->torsoPoint, ri->handLPoint, 0x000000ff, 50);
			G_TestLine(ri->torsoPoint, ri->crotchPoint, 0x000000ff, 50);
			G_TestLine(ri->crotchPoint, ri->footRPoint, 0x000000ff, 50);
			G_TestLine(ri->crotchPoint, ri->footLPoint, 0x000000ff, 50);
		}

		//muzzle point calc (we are going to be cheap here)
		VectorCopy(ri->muzzlePoint, ri->muzzlePointOld);
		VectorCopy(self->client->ps.origin, ri->muzzlePoint);
		VectorCopy(ri->muzzleDir, ri->muzzleDirOld);
		AngleVectors(self->client->ps.viewangles, ri->muzzleDir, 0, 0);
		ri->mPCalcTime = level.time;

		VectorCopy(self->client->ps.origin, ri->eyePoint);
		ri->eyePoint[2] += self->client->ps.viewheight;
	}
}

#define STAFF_KICK_RANGE 16
extern void G_GetBoltPosition(gentity_t* self, int boltIndex, vec3_t pos, int modelIndex); //NPC_utils.c

extern qboolean BG_InKnockDown(int anim);

static void WP_HolsterSaberAndPlayOffSounds(gentity_t* hitEnt)
{
	if (!hitEnt || !hitEnt->client)
	{
		return;
	}

	if (!hitEnt->client->ps.saberHolstered)
	{
		if (hitEnt->client->saber[0].soundOff)
		{
			G_Sound(hitEnt, CHAN_WEAPON, hitEnt->client->saber[0].soundOff);
		}
		if (hitEnt->client->saber[1].soundOff)
		{
			G_Sound(hitEnt, CHAN_WEAPON, hitEnt->client->saber[1].soundOff);
		}
		hitEnt->client->ps.saberHolstered = 2;
	}
}

extern qboolean PM_KnockDownAnim(int anim);
static void WP_KnockdownAndDrain(gentity_t* hitEnt, gentity_t* pusher, int knockAnimMin, int knockAnimMax, qboolean addFatigueBonus, qboolean useAbsorbDrain)
{
	if (!hitEnt || !hitEnt->client)
	{
		return;
	}

	const qboolean isBot = (qboolean)((hitEnt->r.svFlags & SVF_BOT) != 0); // read after the null check (2026-11-09)

	G_SetAnim(hitEnt, &hitEnt->client->pers.cmd, SETANIM_BOTH, (knockAnimMin == knockAnimMax) ? knockAnimMin : Q_irand(knockAnimMin, knockAnimMax), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

	if (useAbsorbDrain)
	{
		WP_BlockPointsDrain(hitEnt, FATIGUE_BP_ABSORB);
	}
	else
	{
		WP_BlockPointsDrain(hitEnt, FATIGUE_BLOCKPOINTDRAIN);
	}

	if (addFatigueBonus && pusher)
	{
		AddFatigueMeleeBonus(pusher, hitEnt);
	}

	G_Sound(hitEnt, CHAN_BODY, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));

	WP_HolsterSaberAndPlayOffSounds(hitEnt);

	if (isBot)
	{
		hitEnt->client->ps.legsTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
		hitEnt->client->ps.torsoTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
	}
	else
	{
		//player holds extra long so you have more time to decide to do the quick getup
		if (PM_KnockDownAnim(hitEnt->client->ps.legsAnim))
		{
			hitEnt->client->ps.legsTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
			hitEnt->client->ps.torsoTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
		}
	}
}

static qboolean wp_npc_can_absorb_kick(const gentity_t* defender, const vec3_t push_dir);

qboolean WP_AbsorbKick(gentity_t* hitEnt, gentity_t* pusher, vec3_t push_dir)
{
	if (!hitEnt || !hitEnt->client || !pusher || !pusher->client)
	{
		return qfalse;
	}

	const qboolean is_holding_block_button_and_attack = ((hitEnt->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;

	const qboolean is_holding_block_button = ((hitEnt->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	const qboolean npc_blocking = ((hitEnt->client->ps.ManualBlockingFlags & (1 << MBF_NPCKICKBLOCK)) != 0) ? qtrue : qfalse;

	const qboolean isPlayer = (qboolean)((hitEnt->r.svFlags & SVF_BOT) == 0);

	const qboolean isBot = (qboolean)((hitEnt->r.svFlags & SVF_BOT) != 0);

	// an NPC (no bot, not steered by a player) absorbs by SP's rule. It was for bots only here, so every kick or slap from
	// the front threw a saber NPC down, and the next one finished him with the ground stab: the ally whose death ends the
	// mission was dead after seconds (2026-12-22)
	const qboolean npcAbsorbs = wp_npc_can_absorb_kick(hitEnt, push_dir);

	// ============================================================
	// 1. Player absorb (manual block)
	// ============================================================
	if (PlayerCanAbsorbKick(hitEnt, push_dir) &&
		(is_holding_block_button || is_holding_block_button_and_attack) &&
		isPlayer)
	{
		if (hitEnt->client->ps.fd.blockPoints > 50)
		{
			G_Stagger(hitEnt);
		}
		else
		{
			G_Stumble(hitEnt);
		}

		WP_BlockPointsDrain(hitEnt, FATIGUE_BP_ABSORB);
		G_Sound(hitEnt, CHAN_BODY, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
		return qtrue;
	}

	// ============================================================
	// 2. Bot / NPC absorb
	// ============================================================
	if (npcAbsorbs || (BotCanAbsorbKick(hitEnt, push_dir) && npc_blocking && isBot))
	{
		// 2026-11-09 (SJE SP item 287 round 2, DH: NPCs/bots absorb a kick and turn the knockdown into a backflip). It was
		// the wrong way round: a fresh bot (BP and FP > 50) staggered AND switched its saber off, a tired one backflipped,
		// and the flip played standing on the floor with no lift. Now a fresh bot backflips out of it as a real jump (like
		// the player's back-jump flip; the kick's throw pushes it back), a tired one only staggers, and the saber stays on.
		// Sabers that forbid flips (SFL_NO_FLIPS) stagger.
		const qboolean can_flip = (qboolean)(!(hitEnt->client->saber[0].saberFlags & SFL_NO_FLIPS)
			&& (hitEnt->client->saber[1].model[0] == 0 || !(hitEnt->client->saber[1].saberFlags & SFL_NO_FLIPS)));

		if (hitEnt->client->ps.fd.blockPoints > 50 && hitEnt->client->ps.fd.forcePower > 50 && can_flip)
		{
			G_SetAnim(hitEnt, &hitEnt->client->pers.cmd,
				SETANIM_BOTH,
				Q_irand(BOTH_FLIP_BACK1, BOTH_FLIP_BACK3),
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD,
				0);
			hitEnt->client->ps.pm_flags |= PMF_JUMP_HELD;
			hitEnt->client->ps.groundEntityNum = ENTITYNUM_NONE;
			hitEnt->client->ps.fd.forceJumpZStart = hitEnt->client->ps.origin[2];
			hitEnt->client->spJumpZStart = hitEnt->client->ps.origin[2]; // (SP: jumpZStart; g_missionSPFall)
			hitEnt->client->ps.velocity[2] = JUMP_VELOCITY;
			G_AddEvent(hitEnt, EV_JUMP, 0);
			WP_BlockPointsDrain(hitEnt, FATIGUE_BP_ABSORB);
		}
		else
		{
			G_Stagger(hitEnt);
			WP_BlockPointsDrain(hitEnt, FATIGUE_BP_ABSORB);
		}

		G_Sound(hitEnt, CHAN_BODY, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
		return qtrue;
	}

	// ============================================================
	// 3. Non‑absorb: actual hits
	// ============================================================

	// Uppercut / melee stance
	if (pusher->client->ps.torsoAnim == BOTH_MELEEUP ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_T ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_LT ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_RT ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_BR ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_BL ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_B ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_T ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_LT ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_RT ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_BR ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_BL ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_B)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN1, BOTH_KNOCKDOWN2, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
		return qtrue;
	}

	// Wookie slap / Tusken lunge
	if (pusher->client->ps.torsoAnim == BOTH_WOOKIE_SLAP ||
		pusher->client->ps.torsoAnim == BOTH_TUSKENLUNGE1)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_SLAPDOWNRIGHT, BOTH_SLAPDOWNLEFT, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
		return qtrue;
	}

	// Front kick
	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_F ||
		pusher->client->ps.legsAnim == BOTH_A7_KICK_F2 ||
		pusher->client->ps.torsoAnim == BOTH_TUSKENATTACK1 ||
		pusher->client->ps.torsoAnim == BOTH_TUSKENATTACK2 ||
		pusher->client->ps.torsoAnim == BOTH_TUSKENATTACK3)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN1, BOTH_KNOCKDOWN2, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		if (pusher->client->ps.legsAnim == BOTH_A7_KICK_F2)
		{
			G_Sound(hitEnt, CHAN_BODY, G_SoundIndex(va("sound/weapons/melee/swing%d", Q_irand(1, 4))));
		}
		else if (pusher->client->ps.torsoAnim == BOTH_TUSKENATTACK1 ||
			pusher->client->ps.torsoAnim == BOTH_TUSKENATTACK2 ||
			pusher->client->ps.torsoAnim == BOTH_TUSKENATTACK3)
		{
			G_Sound(hitEnt, CHAN_BODY, G_SoundIndex("sound/movers/objects/saber_slam"));
		}

		return qtrue;
	}

	// Roundhouse
	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_B)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN1, BOTH_KNOCKDOWN5, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
		return qtrue;
	}

	// Backkick variants
	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_B2)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN5, BOTH_KNOCKDOWN5, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
		return qtrue;
	}

	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_B3)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN4, BOTH_KNOCKDOWN4, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
		return qtrue;
	}

	// Vader's sweep kick knocks down like SP's version.
	if (pusher->client->ps.legsAnim == BOTH_SWEEP_KICK || pusher->client->ps.legsAnim == BOTH_SWEEP_KICK_GALEN)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN3, BOTH_KNOCKDOWN3, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
		return qtrue;
	}

	// Side kicks
	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_R ||
		pusher->client->ps.legsAnim == BOTH_A7_KICK_L)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN2, BOTH_KNOCKDOWN2, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
		return qtrue;
	}

	// Right slap
	if (pusher->client->ps.torsoAnim == BOTH_A7_SLAP_R ||
		pusher->client->ps.torsoAnim == BOTH_SMACK_R)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_SLAPDOWNRIGHT, BOTH_SLAPDOWNRIGHT, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
		return qtrue;
	}

	// Left slap
	if (pusher->client->ps.torsoAnim == BOTH_A7_SLAP_L ||
		pusher->client->ps.torsoAnim == BOTH_SMACK_L)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_SLAPDOWNLEFT, BOTH_SLAPDOWNLEFT, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
		return qtrue;
	}

	// Hilt bash
	if (pusher->client->ps.torsoAnim == BOTH_A7_HILT)
	{
		G_SetAnim(hitEnt, &hitEnt->client->pers.cmd,
			SETANIM_BOTH,
			BOTH_BASHED1,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD,
			0);

		WP_BlockPointsDrain(hitEnt, FATIGUE_BLOCKPOINTDRAIN);
		AddFatigueMeleeBonus(pusher, hitEnt);
		G_Sound(hitEnt, CHAN_BODY, G_SoundIndex("sound/movers/objects/saber_slam"));

		return qtrue;
	}

	// Default: generic knockdown
	WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN1, BOTH_KNOCKDOWN2, qfalse, qtrue);
	G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);
	return qtrue;
}

extern void G_ThrownDeathAnimForDeathAnim(gentity_t* hitEnt, vec3_t impactPoint);

extern void G_Kick_Throw(gentity_t* targ, const vec3_t new_dir, float push);

static gentity_t* G_KickTrace(gentity_t* ent, vec3_t kick_dir, const float kick_dist, vec3_t kick_end, const int kick_damage,
	const float kick_push,
	const qboolean do_sound_on_walls)
{
	vec3_t trace_org = { 0 }, trace_end = { 0 };
	const vec3_t kick_maxs = { 4, 4, 4 };
	const vec3_t kick_mins = { -2, -2, -2 };
	trace_t trace = { 0 };
	gentity_t* hitEnt = NULL;

	if (kick_end && !VectorCompare(kick_end, vec3_origin))
	{
		//they passed us the end point of the trace, just use that
		//this makes the trace flat
		VectorSet(trace_org, ent->r.currentOrigin[0], ent->r.currentOrigin[1], kick_end[2]);
		VectorCopy(kick_end, trace_end);
		// (2026-12-23) a sweep goes along the floor: its box began in the floor and hit nothing else (SP too)
		const float lowest = ent->r.currentOrigin[2] + ent->r.mins[2] - kick_mins[2] + 1.0f;
		if (trace_end[2] < lowest)
		{
			trace_org[2] = trace_end[2] = lowest;
		}
	}
	else
	{
		//extrude
		VectorSet(trace_org, ent->r.currentOrigin[0], ent->r.currentOrigin[1],
			ent->r.currentOrigin[2] + ent->maxs[2] * 0.5f);
		VectorMA(trace_org, kick_dist, kick_dir, trace_end);
	}

	if (d_saberKickTweak.integer)
	{
		trap->Trace(&trace, trace_org, kick_mins, kick_maxs, trace_end, ent->s.number, MASK_SHOT, qfalse,
			G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_THICK | G2TRFLAG_HITCORPSES,
			g_g2TraceLod.integer);
	}
	else
	{
		trap->Trace(&trace, trace_org, kick_mins, kick_maxs, trace_end, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	}

	if (trace.fraction < 1.0f || trace.startsolid && trace.entityNum < ENTITYNUM_NONE)
	{
		if (ent->client->jediKickTime > level.time)
		{
			if (trace.entityNum == ent->client->jediKickIndex)
			{
				//we are hitting the same ent we last hit in this same anim, don't hit it again
				return NULL;
			}
			TIMER_Remove(ent, "kickSoundDebounce");
		}
		ent->client->jediKickIndex = trace.entityNum;
		ent->client->jediKickTime = level.time + ent->client->ps.legsTimer;

		hitEnt = &g_entities[trace.entityNum];

		if (hitEnt->inuse)
		{
			//we hit an entity
			if (hitEnt->client)
			{
				if (!(hitEnt->client->ps.pm_flags & PMF_TIME_KNOCKBACK)
					&& TIMER_Done(hitEnt, "kickedDebounce") && G_CanBeEnemy(ent, hitEnt))
				{
					if (PM_InKnockDown(&hitEnt->client->ps) && !PM_InGetUp(&hitEnt->client->ps))
					{
						//don't hit people who are knocked down or being knocked down (okay to hit people getting up, though)
						return NULL;
					}
					if (PM_InRoll(&hitEnt->client->ps))
					{
						//can't hit people who are rolling
						return NULL;
					}
					if (PM_Dyinganim(&hitEnt->client->ps))
					{
						//don't hit people who are in a death anim
						return NULL;
					}
					//don't hit same ent more than once per kick
					if (hitEnt->takedamage)
					{
						//hurt it
						if (!in_camera && WP_AbsorbKick(hitEnt, ent, kick_dir))
						{
							//but the lucky devil absorbed it by backflipping
							//toss them back a bit and make sure that the kicker gets the kill if the player falls off a cliff or something.
							if (hitEnt->client)
							{
								hitEnt->client->ps.otherKiller = ent->s.number;
								hitEnt->client->ps.otherKillerDebounceTime = level.time + 10000;
								hitEnt->client->ps.otherKillerTime = level.time + 10000;
								hitEnt->client->otherKillerMOD = MOD_MELEE;
								hitEnt->client->otherKillerVehWeapon = 0;
								hitEnt->client->otherKillerWeaponType = WP_NONE;
								hitEnt->client->ps.saberMove = LS_READY;
							}
							// a hilt bash only shoves him, as SP (2026-10-29: 20, a kick throws harder), where an NPC gives or takes it.
							// Between two players it throws as it always did here (2026-12-23)
							G_Kick_Throw(hitEnt, kick_dir, ent->client->ps.torsoAnim == BOTH_A7_HILT
								&& (ent->s.eType == ET_NPC || hitEnt->s.eType == ET_NPC) ? 20 : 70);
							// Each kick counts once, as SP (g_active.cpp G_KickTrace, 2026-12-22): this path never set kickedDebounce.
							// The kicker's own memory (jediKickIndex) is lost as soon as his trace hits something else in between,
							// then the same kick hit again and each hit added to the throw.
							TIMER_Set(hitEnt, "kickedDebounce",
								ent->client->ps.torsoAnim == BOTH_A7_HILT && ent->client->ps.torsoTimer > 500 ? ent->client->ps.torsoTimer : 500);
							return hitEnt;
						}
						G_Damage(hitEnt, ent, ent, kick_dir, trace.endpos, kick_damage * 0.2f, DAMAGE_NO_KNOCKBACK,
							MOD_MELEE);
					}
					//do kick hit sound and impact effect
					if (TIMER_Done(ent, "kickSoundDebounce"))
					{
						if (ent->client->ps.torsoAnim == BOTH_A7_HILT)
						{
							G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/movers/objects/saber_slam"));
						}
						else
						{
							vec3_t fx_org = { 0 }, fx_dir = { 0 };
							VectorCopy(kick_dir, fx_dir);
							VectorMA(trace.endpos, Q_flrand(5.0f, 10.0f), fx_dir, fx_org);
							VectorScale(fx_dir, -1, fx_dir);
							G_PlayEffectID(G_EffectIndex("melee/kick_impact.efx"), fx_org, fx_dir);
							G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
						}
						TIMER_Set(ent, "kickSoundDebounce", 1000);
					}
					TIMER_Set(hitEnt, "kickedDebounce", 500);

					if (ent->client->ps.torsoAnim == BOTH_A7_HILT ||
						ent->client->ps.torsoAnim == BOTH_SMACK_L ||
						ent->client->ps.torsoAnim == BOTH_SMACK_R ||
						ent->client->ps.torsoAnim == BOTH_A7_SLAP_R ||
						ent->client->ps.torsoAnim == BOTH_A7_SLAP_L)
					{
						//hit in head
						if (hitEnt->health > 0)
						{
							//knock down
							if (kick_push >= 150.0f && !Q_irand(0, 1))
							{
								//knock them down
								if (!(hitEnt->flags & FL_NO_KNOCKBACK))
								{
									G_Kick_Throw(hitEnt, kick_dir, 80);
								}
								G_Knockdown(hitEnt, ent, kick_dir, 80, qtrue);
							}
							else
							{
								//force them to play a pain anim
								// 2026-11-10 (audit): "if (hitEnt->s.number < MAX_CLIENTS)" had the same code in both branches; kept one
								NPC_SetPainEvent(hitEnt);
								//GEntity_PainFunc(hitEnt, ent, ent, hitEnt->r.currentOrigin, 0, MOD_MELEE);
							}
							//just so we don't hit him again...
							hitEnt->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
							hitEnt->client->ps.pm_time = 100;
						}
						else
						{
							if (!(hitEnt->flags & FL_NO_KNOCKBACK))
							{
								G_Kick_Throw(hitEnt, kick_dir, 80);
							}
							//see if we should play a better looking death on them
							G_ThrownDeathAnimForDeathAnim(hitEnt, trace.endpos);
						}
					}
					else if (ent->client->ps.legsAnim == BOTH_GETUP_BROLL_B
						|| ent->client->ps.legsAnim == BOTH_GETUP_BROLL_F
						|| ent->client->ps.legsAnim == BOTH_GETUP_FROLL_B
						|| ent->client->ps.legsAnim == BOTH_GETUP_FROLL_F)
					{
						if (hitEnt->health > 0)
						{
							//knock down
							if (hitEnt->client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								//he's in the air?  Send him flying back
								if (!(hitEnt->flags & FL_NO_KNOCKBACK))
								{
									G_Kick_Throw(hitEnt, kick_dir, 80);
								}
							}
							else
							{
								//just so we don't hit him again...
								hitEnt->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
								hitEnt->client->ps.pm_time = 100;
							}
							//knock them down
							G_Knockdown(hitEnt, ent, kick_dir, 80, qtrue);
						}
						else
						{
							if (!(hitEnt->flags & FL_NO_KNOCKBACK))
							{
								G_Kick_Throw(hitEnt, kick_dir, 80);
							}
							//see if we should play a better looking death on them
							G_ThrownDeathAnimForDeathAnim(hitEnt, trace.endpos);
						}
					}
					else if (hitEnt->health <= 0)
					{
						//we kicked a dead guy
						if (!(hitEnt->flags & FL_NO_KNOCKBACK))
						{
							G_Kick_Throw(hitEnt, kick_dir, kick_push * 2);
						}
						G_ThrownDeathAnimForDeathAnim(hitEnt, trace.endpos);
					}
					else
					{
						if (!(hitEnt->flags & FL_NO_KNOCKBACK))
						{
							G_Kick_Throw(hitEnt, kick_dir, 80);
						}
						if ((hitEnt->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY ||
							hitEnt->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HEAVY)
							&& !((hitEnt->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
						{
							//knockdown
							if (hitEnt->client->ps.fd.saberAnimLevel == SS_STAFF)
							{
								sab_beh_animate_slow_bounce_blocker(hitEnt);
							}
							else
							{
								if (kick_push >= 150.0f && !Q_irand(0, 2))
								{
									G_Knockdown(hitEnt, ent, kick_dir, 90, qtrue);
								}
								else
								{
									G_Knockdown(hitEnt, ent, kick_dir, 80, qtrue);
								}
							}
						}
						else if ((ent->client->ps.fd.saberAnimLevel == SS_DESANN || ent->client->ps.fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
							&& (hitEnt->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY ||
								hitEnt->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HEAVY)
							&& !((hitEnt->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
						{
							//knockdown
							if (kick_push >= 150.0f && !Q_irand(0, 2))
							{
								G_Knockdown(hitEnt, ent, kick_dir, 90, qtrue);
							}
							else
							{
								G_Knockdown(hitEnt, ent, kick_dir, 80, qtrue);
							}
						}
						else if (kick_push >= 150.0f && !Q_irand(0, 2))
						{
							G_Knockdown(hitEnt, ent, kick_dir, 90, qtrue);
						}
						else
						{
							//stumble
							AnimateStun(hitEnt, ent, trace.endpos);
						}
					}
				}
			}
			else
			{
				if (do_sound_on_walls)
				{
					//do kick hit sound and impact effect
					if (TIMER_Done(ent, "kickSoundDebounce"))
					{
						if (ent->client->ps.torsoAnim == BOTH_A7_HILT)
						{
							G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/movers/objects/saber_slam"));
						}
						else
						{
							G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
							//G_PlayEffect(G_EffectIndex("melee/kick_impact.efx"), trace.endpos, trace.plane.normal);
						}
						TIMER_Set(ent, "kickSoundDebounce", 1000);
					}
				}
			}
		}
	}
	return hitEnt;
}

static void G_PunchSomeMofos(gentity_t* ent)
{
	trace_t tr = { 0 };
	const renderInfo_t* ri = &ent->client->renderInfo;
	int boltIndex = 0;

	if (ent->client->ps.torsoAnim == BOTH_MELEE1 ||
		ent->client->ps.torsoAnim == BOTH_MELEE3 ||
		ent->client->ps.torsoAnim == BOTH_MELEE_L ||
		ent->client->ps.torsoAnim == BOTH_MELEE_R)
	{
		boltIndex = ri->handLBolt;
	}
	else
	{
		boltIndex = ri->handRBolt;
	}

	if (boltIndex != -1)
	{
		vec3_t hand = { 0 };
		vec3_t maxs = { 0 };
		vec3_t mins = { 0 };
		//safety check, this shouldn't ever not be valid
		G_GetBoltPosition(ent, boltIndex, hand, 0);

		//Set bbox size
		VectorSet(maxs, 6, 6, 6);
		VectorScale(maxs, -1, mins);

		trap->Trace(&tr, ent->client->ps.origin, mins, maxs, hand, ent->s.number, MASK_SHOT, qfalse,
			G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_THICK | G2TRFLAG_HITCORPSES,
			g_g2TraceLod.integer);

		if (tr.fraction != 1)
		{
			//hit something
			vec3_t forward = { 0 };
			gentity_t* tr_ent = &g_entities[tr.entityNum];

			VectorSubtract(hand, ent->client->ps.origin, forward);
			VectorNormalize(forward);

			//Prevent punches from hitting the same entity more than once
			if (ent->client->jediKickTime > level.time)
			{
				if (tr.entityNum == ent->client->jediKickIndex)
				{
					//we are hitting the same ent we last hit in this same anim, don't hit it again
					return;
				}
			}
			ent->client->jediKickIndex = tr.entityNum;
			ent->client->jediKickTime = level.time + ent->client->ps.torsoTimer;

			G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));

			if (tr_ent->takedamage && tr_ent->client)
			{
				//special duel checks
				if (tr_ent->client->ps.duelInProgress &&
					tr_ent->client->ps.duelIndex != ent->s.number)
				{
					return;
				}

				if (ent->client &&
					ent->client->ps.duelInProgress &&
					ent->client->ps.duelIndex != tr_ent->s.number)
				{
					return;
				}

				tr_ent->client->ps.otherKiller = ent->s.number;
				tr_ent->client->ps.otherKillerDebounceTime = level.time + 10000;
				tr_ent->client->ps.otherKillerTime = level.time + 10000;
				tr_ent->client->otherKillerMOD = MOD_MELEE;
				tr_ent->client->otherKillerVehWeapon = 0;
				tr_ent->client->otherKillerWeaponType = WP_NONE;
			}

			if (tr_ent->takedamage)
			{
				//damage them, do more damage if we're in the second right hook
				int dmg = MELEE_SWING1_DAMAGE;

				if (ent->client && ent->client->ps.torsoAnim == BOTH_MELEE2)
				{
					//do a tad bit more damage on the second swing
					dmg = MELEE_SWING2_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_GRAN)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_EXTRA_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_CHEWIE)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_WOOKIE)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_WOOKIEMELEE)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_SBD)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_EXTRA_DAMAGE;
				}
				if (ent->client->ps.torsoAnim == BOTH_WOOKIE_SLAP)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->ps.torsoAnim == BOTH_MELEEUP)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_EXTRA_DAMAGE;
				}

				if (G_HeavyMelee(ent))
				{
					//2x damage for heavy melee class
					dmg *= 2;
				}

				G_Damage(tr_ent, ent, ent, forward, tr.endpos, dmg, DAMAGE_NO_ARMOR, MOD_MELEE);
			}
		}
	}
}

static void G_KickSomeMofos(gentity_t* ent)
{
	vec3_t kick_dir = { 0 }, kick_end = { 0 }, kick_dir2 = { 0 }, kick_end2 = { 0 }, fwd_angs = { 0 };
	float anim_length = BG_AnimLength(ent->localAnimIndex, ent->client->ps.legsAnim);
	float elapsed_time = anim_length - ent->client->ps.legsTimer;
	float remaining_time = anim_length - elapsed_time;
	float kick_dist = ent->r.maxs[0] * 1.5f + (m_nerf.integer & 1 << EOC_STAFFKICK
		? STAFF_KICK_RANGE
		: 2.25 * STAFF_KICK_RANGE) + 8.0f; //fudge factor of 8
	float kick_dist2 = kick_dist;
	int kick_damage = Q_irand(3, 8);
	int kick_damage2 = Q_irand(3, 8);
	int kick_push = flrand(50.0f, 100.0f);
	int kick_push2 = flrand(50.0f, 100.0f);
	qboolean do_kick = qfalse;
	qboolean do_kick2 = qfalse;
	renderInfo_t* ri = &ent->client->renderInfo;
	qboolean kick_sound_on_walls = qfalse;

	VectorSet(kick_dir, 0.0f, 0.0f, 0.0f);
	VectorSet(kick_end, 0.0f, 0.0f, 0.0f);
	VectorSet(kick_dir2, 0.0f, 0.0f, 0.0f);
	VectorSet(kick_end2, 0.0f, 0.0f, 0.0f);
	VectorSet(fwd_angs, 0.0f, ent->client->ps.viewangles[YAW], 0.0f);

	if (ent->client->ps.torsoAnim == BOTH_A7_HILT)
	{
		if (elapsed_time >= 250 && remaining_time >= 250)
		{
			//front
			do_kick = qtrue;
			if (ri->handRBolt != -1)
			{
				//actually trace to a bolt
				G_GetBoltPosition(ent, ri->handRBolt, kick_end, 0);
				VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
				kick_dir[2] = 0; //ah, flatten it, I guess...
				VectorNormalize(kick_dir);
				//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
				VectorMA(kick_end, 8.0f, kick_dir, kick_end);
			}
			else
			{
				//guess
				AngleVectors(fwd_angs, kick_dir, NULL, NULL);
			}
		}
	}
	else
	{
		switch (ent->client->ps.legsAnim)
		{
		case BOTH_A7_SOULCAL:
			kick_push = flrand(150.0f, 250.0f);
			if (elapsed_time >= 1400 && elapsed_time <= 1500)
			{
				//right leg
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			break;
		case BOTH_ARIAL_F1:
			if (elapsed_time >= 550 && elapsed_time <= 1000)
			{
				//right leg
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			if (elapsed_time >= 800 && elapsed_time <= 1200)
			{
				//left leg
				do_kick2 = qtrue;
				if (ri->footLBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir2[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir2);
					VectorMA(kick_end2, 8.0f, kick_dir2, kick_end2);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir2, NULL, NULL);
				}
			}
			break;
		case BOTH_ARIAL_LEFT_MD9:
		case BOTH_ARIAL_RIGHT_MD9:
		case BOTH_ARIAL_LEFT:
		case BOTH_ARIAL_RIGHT:
			if (elapsed_time >= 200 && elapsed_time <= 600)
			{
				//lead leg
				int foot_bolt = ent->client->ps.legsAnim == BOTH_ARIAL_LEFT ? ri->footLBolt : ri->footRBolt;
				//mirrored anims
				do_kick = qtrue;
				if (foot_bolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, foot_bolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			if (elapsed_time >= 400 && elapsed_time <= 850)
			{
				//trailing leg
				int foot_bolt = ent->client->ps.legsAnim == BOTH_ARIAL_LEFT ? ri->footLBolt : ri->footRBolt;
				//mirrored anims
				do_kick2 = qtrue;
				if (foot_bolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, foot_bolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir2);
					VectorMA(kick_end, 8.0f, kick_dir2, kick_end2);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			break;
		case BOTH_CARTWHEEL_LEFT:
		case BOTH_CARTWHEEL_RIGHT:
			if (elapsed_time >= 200 && elapsed_time <= 600)
			{
				//lead leg
				int foot_bolt = ent->client->ps.legsAnim == BOTH_CARTWHEEL_LEFT ? ri->footLBolt : ri->footRBolt;
				//mirrored anims
				do_kick = qtrue;
				if (foot_bolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, foot_bolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			if (elapsed_time >= 350 && elapsed_time <= 650)
			{
				//trailing leg
				int foot_bolt = ent->client->ps.legsAnim == BOTH_CARTWHEEL_LEFT ? ri->footLBolt : ri->footRBolt;
				//mirrored anims
				do_kick2 = qtrue;
				if (foot_bolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, foot_bolt, kick_end2, 0);
					VectorSubtract(kick_end2, ent->r.currentOrigin, kick_dir2);
					kick_dir2[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir2);
					VectorMA(kick_end2, 8.0f, kick_dir2, kick_end2);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir2, NULL, NULL);
				}
			}
			break;
		case BOTH_JUMPATTACK7:
			if (elapsed_time >= 300 && elapsed_time <= 900)
			{
				//right knee
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			if (elapsed_time >= 600 && elapsed_time <= 900)
			{
				//left leg
				do_kick2 = qtrue;
				if (ri->footLBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footLBolt, kick_end2, 0);
					VectorSubtract(kick_end2, ent->r.currentOrigin, kick_dir2);
					kick_dir2[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir2);
					VectorMA(kick_end2, 8.0f, kick_dir2, kick_end2);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir2, NULL, NULL);
				}
			}
			break;
		case BOTH_BUTTERFLY_FL1_MD9:
		case BOTH_BUTTERFLY_FL1:
		case BOTH_BUTTERFLY_FR1:
			if (elapsed_time >= 950 && elapsed_time <= 1300)
			{
				//lead leg
				int foot_bolt = ent->client->ps.legsAnim == BOTH_BUTTERFLY_FL1 ? ri->footLBolt : ri->footRBolt;
				//mirrored anims
				do_kick = qtrue;
				if (foot_bolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, foot_bolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			if (elapsed_time >= 1150 && elapsed_time <= 1600)
			{
				//trailing leg
				int foot_bolt = ent->client->ps.legsAnim == BOTH_BUTTERFLY_FL1 ? ri->footLBolt : ri->footRBolt;
				//mirrored anims
				do_kick2 = qtrue;
				if (foot_bolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, foot_bolt, kick_end2, 0);
					VectorSubtract(kick_end2, ent->r.currentOrigin, kick_dir2);
					kick_dir2[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir2);
					VectorMA(kick_end2, 8.0f, kick_dir2, kick_end2);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir2, NULL, NULL);
				}
			}
			break;
		case BOTH_BUTTERFLY_LEFT:
		case BOTH_BUTTERFLY_RIGHT:
			if (elapsed_time >= 100 && elapsed_time <= 450
				|| elapsed_time >= 1100 && elapsed_time <= 1350)
			{
				//lead leg
				int foot_bolt = ent->client->ps.legsAnim == BOTH_BUTTERFLY_LEFT ? ri->footLBolt : ri->footRBolt;
				//mirrored anims
				do_kick = qtrue;
				if (foot_bolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, foot_bolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			if (elapsed_time >= 900 && elapsed_time <= 1600)
			{
				//trailing leg
				int foot_bolt = ent->client->ps.legsAnim == BOTH_BUTTERFLY_LEFT ? ri->footLBolt : ri->footRBolt;
				//mirrored anims
				do_kick2 = qtrue;
				if (foot_bolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, foot_bolt, kick_end2, 0);
					VectorSubtract(kick_end2, ent->r.currentOrigin, kick_dir2);
					kick_dir2[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir2);
					VectorMA(kick_end2, 8.0f, kick_dir2, kick_end2);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir2, NULL, NULL);
				}
			}
			break;
		case BOTH_GETUP_BROLL_B_MD9:
		case BOTH_GETUP_FROLL_B_MD9:
		case BOTH_GETUP_FROLL_F_MD9:
		case BOTH_GETUP_BROLL_B:
		case BOTH_GETUP_BROLL_F:
		case BOTH_GETUP_FROLL_B:
		case BOTH_GETUP_FROLL_F:
			kick_push = flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
			if (elapsed_time >= 250 && remaining_time >= 250)
			{
				//front
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			break;
		case BOTH_A7_KICK_F_AIR2:
		case BOTH_A7_KICK_F_AIR:
			kick_push = flrand(150.0f, 250.0f);
			kick_sound_on_walls = qtrue;
			if (elapsed_time >= 100 && remaining_time >= 500)
			{
				//front
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			break;
		case BOTH_A7_KICK_F:
		case BOTH_A7_KICK_F2:
			kick_sound_on_walls = qtrue;
			if (elapsed_time >= 250 && remaining_time >= 250)
			{
				//front
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
			}
			break;
		case BOTH_A7_KICK_B_AIR:
			kick_push = flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
			kick_sound_on_walls = qtrue;
			if (elapsed_time >= 100 && remaining_time >= 400)
			{
				//back
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
			}
			break;
		case BOTH_A7_KICK_B3_MD9:
		case BOTH_A7_KICK_B:
		case BOTH_A7_KICK_B3:
		case BOTH_A7_KICK_B2:
			kick_sound_on_walls = qtrue;
			if (elapsed_time >= 250 && remaining_time >= 250)
			{
				//back
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
			}
			break;
		case BOTH_A7_KICK_R_AIR:
			kick_push = flrand(150.0f, 250.0f);
			kick_sound_on_walls = qtrue;
			if (elapsed_time >= 150 && remaining_time >= 300)
			{
				//left
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
			}
			break;
		case BOTH_A7_KICK_R:
			kick_sound_on_walls = qtrue;
			//FIXME: push right?
			if (elapsed_time >= 250 && remaining_time >= 250)
			{
				//right
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
				}
			}
			break;
		case BOTH_A7_SLAP_R_MD9:
		case BOTH_A7_SLAP_R:
			if (level.framenum & 1)
			{
				//back
				int handBolt = ent->client->ps.legsAnim == BOTH_A7_SLAP_R ? ri->handRBolt : ri->handLBolt;
				//mirrored anims
				do_kick = qtrue;
				kick_dist = 80;
				if (handBolt != -1) //changed to accomodate teh new hand hand anim
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, handBolt, kick_end, 0); //changed to accomodate teh new hand hand anim
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
			}
			else if (ri->handLBolt != -1) //for hand slap
			{
				//actually trace to a bolt
				if (elapsed_time >= 250 && remaining_time >= 250)
				{
					//right, though either would do
					do_kick = qtrue;
					kick_dist = 80;
					G_GetBoltPosition(ent, ri->handLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0;
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
			}
			else if (ri->elbowLBolt != -1) //for hand slap
			{
				//actually trace to a bolt
				if (elapsed_time >= 250 && remaining_time >= 250)
				{
					//right, though either would do
					do_kick = qtrue;
					kick_dist = 80;
					G_GetBoltPosition(ent, ri->elbowLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
			}
			break;
		case BOTH_MELEEUP_MD9:
		case BOTH_KYLE_GRAB: //right slap
		case BOTH_KYLE_MISS: //right slap
		case BOTH_KYLE_PA_1: //right slap
		case BOTH_KYLE_PA_2: //right slap
		case BOTH_KYLE_PA_3: //right slap
		case MELEE_STANCE_HOLD_T: //right slap
		case MELEE_STANCE_HOLD_RT: //right slap
		case MELEE_STANCE_HOLD_BR:
		case MELEE_STANCE_T: //right slap
		case MELEE_STANCE_RT: //right slap
		case MELEE_STANCE_BR:
		case BOTH_MELEE_R://right slap
		case BOTH_MELEE2://right slap
		case BOTH_MELEE4://right slap
		case BOTH_MELEEUP://right slap
		case BOTH_TUSKENLUNGE1:
		case BOTH_TUSKENATTACK2:
		case BOTH_WOOKIE_SLAP:
		case BOTH_FJSS_TL_BR:
		case BOTH_SMACK_R:
			kick_sound_on_walls = qtrue;
			//FIXME: push right?
			if (level.framenum & 1)
			{
				//right
				do_kick = qtrue;
				if (ri->handRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->handRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
				else if (ri->elbowRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->elbowRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
				else if (ri->handLBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->handLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
				else if (ri->elbowLBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->elbowLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
				}
			}
			break;
		case BOTH_A7_KICK_L_AIR:
			kick_push = flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
			kick_sound_on_walls = qtrue;
			if (elapsed_time >= 150 && remaining_time >= 300)
			{
				//left
				do_kick = qtrue;
				if (ri->footLBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
			}
			break;
		case BOTH_A7_KICK_L:
			kick_sound_on_walls = qtrue;
			//FIXME: push left?
			if (elapsed_time >= 250 && remaining_time >= 250)
			{
				//left
				do_kick = qtrue;
				if (ri->footLBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
			}
			break;
		case BOTH_A7_SLAP_L_MD9:
		case BOTH_A7_SLAP_L:
			if (level.framenum & 1)
			{
				//back
				int handBolt = ent->client->ps.legsAnim == BOTH_A7_SLAP_L ? ri->handLBolt : ri->handRBolt;
				//mirrored anims
				do_kick = qtrue;
				kick_dist = 80;
				if (handBolt != -1) //changed to accomodate teh new hand hand anim
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, handBolt, kick_end, 0); //changed to accomodate teh new hand hand anim
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
			}
			else if (ri->handLBolt != -1) //for hand slap
			{
				//actually trace to a bolt
				if (elapsed_time >= 250 && remaining_time >= 250)
				{
					//right, though either would do
					do_kick = qtrue;
					kick_dist = 80;
					G_GetBoltPosition(ent, ri->handLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
			}
			else if (ri->elbowLBolt != -1) //for hand slap
			{
				//actually trace to a bolt
				if (elapsed_time >= 250 && remaining_time >= 250)
				{
					//right, though either would do
					do_kick = qtrue;
					kick_dist = 80;
					G_GetBoltPosition(ent, ri->elbowLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
			}
			break;
		case BOTH_FJSS_TR_BL_MD9:
		case BOTH_MELEE3_MD9:
		case MELEE_STANCE_HOLD_LT: //left slap
		case MELEE_STANCE_HOLD_BL: //left slap
		case MELEE_STANCE_HOLD_B: //left slap
		case MELEE_STANCE_LT: //left slap
		case MELEE_STANCE_BL: //left slap
		case MELEE_STANCE_B: //left slap
		case BOTH_MELEE_L://left slap
		case BOTH_MELEE1://left slap
		case BOTH_MELEE3://left slap
		case BOTH_TUSKENATTACK1:
		case BOTH_TUSKENATTACK3:
		case BOTH_FJSS_TR_BL:
		case BOTH_SMACK_L:
			kick_sound_on_walls = qtrue;
			//FIXME: push left?
			if (level.framenum & 1)
			{
				//right
				do_kick = qtrue;
				if (ri->handLBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->handLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
				else if (ri->handRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->handRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 20.0f, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
			}
			break;
		case BOTH_A7_KICK_S:
			kick_push = flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
			if (ri->footRBolt != -1)
			{
				//actually trace to a bolt
				if (elapsed_time >= 550
					&& elapsed_time <= 1050)
				{
					do_kick = qtrue;
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
					VectorMA(kick_end, 8.0f, kick_dir, kick_end);
				}
			}
			else
			{
				//guess
				if (elapsed_time >= 400 && elapsed_time < 500)
				{
					//front
					do_kick = qtrue;
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
				else if (elapsed_time >= 500 && elapsed_time < 600)
				{
					//front-right?
					do_kick = qtrue;
					fwd_angs[YAW] += 45;
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
				else if (elapsed_time >= 600 && elapsed_time < 700)
				{
					//right
					do_kick = qtrue;
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
				}
				else if (elapsed_time >= 700 && elapsed_time < 800)
				{
					//back-right?
					do_kick = qtrue;
					fwd_angs[YAW] += 45;
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
				}
				else if (elapsed_time >= 800 && elapsed_time < 900)
				{
					//back
					do_kick = qtrue;
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
				else if (elapsed_time >= 900 && elapsed_time < 1000)
				{
					//back-left?
					do_kick = qtrue;
					fwd_angs[YAW] += 45;
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
				else if (elapsed_time >= 1000 && elapsed_time < 1100)
				{
					//left
					do_kick = qtrue;
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
				else if (elapsed_time >= 1100 && elapsed_time < 1200)
				{
					//front-left?
					do_kick = qtrue;
					fwd_angs[YAW] += 45;
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
			}
			break;
		case BOTH_A7_KICK_BF:
			kick_push = flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
			if (elapsed_time < 1500)
			{
				//auto-aim!
				//overridAngles = PM_AdjustAnglesForBFKick(ent, ucmd, fwdAngs, qboolean(elapsedTime<850)) ? qtrue : overridAngles;
			}
			if (ri->footRBolt != -1)
			{
				//actually trace to a bolt
				if (elapsed_time >= 750 && elapsed_time < 850
					|| elapsed_time >= 1400 && elapsed_time < 1500)
				{
					//right, though either would do
					do_kick = qtrue;
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
					VectorMA(kick_end, 8, kick_dir, kick_end);
				}
			}
			else
			{
				//guess
				if (elapsed_time >= 250 && elapsed_time < 350)
				{
					//front
					do_kick = qtrue;
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
				}
				else if (elapsed_time >= 350 && elapsed_time < 450)
				{
					//back
					do_kick = qtrue;
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
			}
			break;
		case BOTH_SWEEP_KICK:
			kick_sound_on_walls = qtrue;
			if (elapsed_time >= 250 && remaining_time >= 250)
			{
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0;
					VectorNormalize(kick_dir);
					VectorMA(kick_end, 16.0f, kick_dir, kick_end);
				}
				else
				{
					AngleVectors(fwd_angs, kick_dir, NULL, NULL);
					VectorScale(kick_dir, -1.0f, kick_dir);
				}
			}
			break;
		case BOTH_A7_KICK_RL:
			kick_sound_on_walls = qtrue;
			kick_push = flrand(150.0f, 250.0f);
			if (elapsed_time >= 250 && elapsed_time < 350)
			{
				//right
				do_kick = qtrue;
				if (ri->footRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footRBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
					VectorMA(kick_end, 8, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
				}
			}
			else if (elapsed_time >= 350 && elapsed_time < 450)
			{
				//left
				do_kick = qtrue;
				if (ri->footLBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ri->footLBolt, kick_end, 0);
					VectorSubtract(kick_end, ent->r.currentOrigin, kick_dir);
					kick_dir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kick_dir);
					//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
					VectorMA(kick_end, 8, kick_dir, kick_end);
				}
				else
				{
					//guess
					AngleVectors(fwd_angs, NULL, kick_dir, NULL);
					VectorScale(kick_dir, -1, kick_dir);
				}
			}
			break;
		default:;
		}
	}

	if (do_kick)
	{
		G_KickTrace(ent, kick_dir, kick_dist, kick_end, kick_damage, kick_push, kick_sound_on_walls);
	}
	if (do_kick2)
	{
		G_KickTrace(ent, kick_dir2, kick_dist2, kick_end2, kick_damage2, kick_push2, kick_sound_on_walls);
	}
}

static QINLINE qboolean G_PrettyCloseIGuess(float a, const float b, const float tolerance)
{
	if (a - b < tolerance &&
		a - b > -tolerance)
	{
		return qtrue;
	}

	return qfalse;
}

static void G_GrabSomeMofos(gentity_t* self)
{
	renderInfo_t* ri = &self->client->renderInfo;
	mdxaBone_t boltMatrix = { 0 };
	vec3_t flatAng = { 0 };
	vec3_t pos = { 0 };
	vec3_t grabMins = { 0 }, grabMaxs = { 0 };
	trace_t trace = { 0 };

	if (!self->ghoul2 || ri->handRBolt == -1)
	{ //no good
		return;
	}

	VectorSet(flatAng, 0.0f, self->client->ps.viewangles[1], 0.0f);
	trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handRBolt, &boltMatrix, flatAng, self->client->ps.origin, level.time, NULL, self->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, pos);

	VectorSet(grabMins, -4.0f, -4.0f, -4.0f);
	VectorSet(grabMaxs, 4.0f, 4.0f, 4.0f);

	//trace from my origin to my hand, if we hit anyone then get 'em
	trap->Trace(&trace, self->client->ps.origin, grabMins, grabMaxs, pos, self->s.number, MASK_SHOT, qfalse, G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_THICK | G2TRFLAG_HITCORPSES, g_g2TraceLod.integer);

	if (trace.fraction != 1.0f && trace.entityNum < ENTITYNUM_WORLD)
	{
		gentity_t* grabbed = &g_entities[trace.entityNum];

		if (grabbed->inuse && (grabbed->s.eType == ET_PLAYER || grabbed->s.eType == ET_NPC) &&
			grabbed->client && grabbed->health > 0 &&
			G_CanBeEnemy(self, grabbed) &&
			G_PrettyCloseIGuess(grabbed->client->ps.origin[2], self->client->ps.origin[2], 4.0f) &&
			(!PM_InGrappleMove(grabbed->client->ps.torsoAnim) || grabbed->client->ps.torsoAnim == BOTH_KYLE_GRAB) &&
			(!PM_InGrappleMove(grabbed->client->ps.legsAnim) || grabbed->client->ps.legsAnim == BOTH_KYLE_GRAB))
		{ //grabbed an active player/npc
			int tortureAnim = -1;
			int correspondingAnim = -1;

			if (self->client->pers.cmd.forwardmove > 0)
			{ //punch grab
				tortureAnim = BOTH_KYLE_PA_1;
				correspondingAnim = BOTH_PLAYER_PA_1;
			}
			else if (self->client->pers.cmd.forwardmove < 0)
			{ //knee-throw
				tortureAnim = BOTH_KYLE_PA_2;
				correspondingAnim = BOTH_PLAYER_PA_2;
			}
			else
			{ //head lock
				tortureAnim = BOTH_KYLE_PA_3;
				correspondingAnim = BOTH_PLAYER_PA_3;
			}

			if (tortureAnim == -1 || correspondingAnim == -1)
			{
				if (self->client->ps.torsoTimer < 300 && !self->client->grappleState)
				{ //you failed to grab anyone, play the "failed to grab" anim
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_KYLE_MISS, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
					if (self->client->ps.torsoAnim == BOTH_KYLE_MISS)
					{ //providing the anim set succeeded..
						self->client->ps.weaponTime = self->client->ps.torsoTimer;
					}
				}
				return;
			}

			self->client->grappleIndex = grabbed->s.number;
			self->client->grappleState = 1;

			grabbed->client->grappleIndex = self->s.number;
			grabbed->client->grappleState = 20;

			//time to crack some heads
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, tortureAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			if (self->client->ps.torsoAnim == tortureAnim)
			{ //providing the anim set succeeded..
				self->client->ps.weaponTime = self->client->ps.torsoTimer;
			}

			G_SetAnim(grabbed, &grabbed->client->pers.cmd, SETANIM_BOTH, correspondingAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			if (grabbed->client->ps.torsoAnim == correspondingAnim)
			{ //providing the anim set succeeded..
				if (grabbed->client->ps.weapon == WP_SABER)
				{ //turn it off
					if (!grabbed->client->ps.saberHolstered)
					{
						grabbed->client->ps.saberHolstered = 2;
						if (grabbed->client->saber[0].soundOff)
						{
							G_Sound(grabbed, CHAN_AUTO, grabbed->client->saber[0].soundOff);
						}
						if (grabbed->client->saber[1].soundOff &&
							grabbed->client->saber[1].model[0])
						{
							G_Sound(grabbed, CHAN_AUTO, grabbed->client->saber[1].soundOff);
						}
					}
				}
				if (grabbed->client->ps.torsoTimer < self->client->ps.torsoTimer)
				{ //make sure they stay in the anim at least as long as the grabber
					grabbed->client->ps.torsoTimer = self->client->ps.torsoTimer;
				}
				grabbed->client->ps.weaponTime = grabbed->client->ps.torsoTimer;
			}
		}
	}

	if (self->client->ps.torsoTimer < 300 && !self->client->grappleState)
	{ //you failed to grab anyone, play the "failed to grab" anim
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_KYLE_MISS, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		if (self->client->ps.torsoAnim == BOTH_KYLE_MISS)
		{ //providing the anim set succeeded..
			self->client->ps.weaponTime = self->client->ps.torsoTimer;
		}
	}
}

extern void G_LimbSaberSweep(const gentity_t* owner, const vec3_t base, const vec3_t tip, const vec3_t tip_old, float dt);

void WP_SaberPositionUpdate(gentity_t* self, usercmd_t* ucmd)
{
	//rww - keep the saber position as updated as possible on the server so that we can try to do realistic-looking contact stuff
	//Note that this function also does the majority of working in maintaining the server g2 client instance (updating angles/anims/etc)
	gentity_t* mySaber = NULL;
	mdxaBone_t boltMatrix = { 0 };
	vec3_t properAngles = { 0 }, properOrigin = { 0 };
	vec3_t boltAngles = { 0 }, boltOrigin = { 0 };
	vec3_t end = { 0 };
	vec3_t legAxis[3] = { 0 };
	vec3_t rawAngles = { 0 };
	int returnAfterUpdate = 0;
	float animSpeedScale = 1.0f;
	int saberNum = 0;
	qboolean clientOverride = qfalse;
	gentity_t* vehEnt = NULL;
	float fVSpeed = 0;
	vec3_t addVel = { 0 };

	const qboolean self_is_holding_block_button = ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;

#ifdef _DEBUG
	if (g_disableServerG2.integer)
	{
		return;
	}
#endif

	if (self && self->inuse && self->client)
	{
		if (self->client->saberCycleQueue)
		{
			self->client->ps.fd.saberDrawAnimLevel = self->client->saberCycleQueue;
		}
		else
		{
			self->client->ps.fd.saberDrawAnimLevel = self->client->ps.fd.saberAnimLevel;
		}
	}

	if (self &&
		self->inuse &&
		self->client &&
		self->client->saberCycleQueue &&
		(self->client->ps.weaponTime <= 0 || self->health < 1))
	{
		//we cycled attack levels while we were busy, so update now that we aren't (even if that means we're dead)
		self->client->ps.fd.saberAnimLevel = self->client->saberCycleQueue;
		self->client->saberCycleQueue = 0;
	}

	if (!self ||
		!self->inuse ||
		!self->client ||
		!self->ghoul2 ||
		!g2SaberInstance)
	{
		return;
	}

	if (ucmd->buttons & BUTTON_THERMALTHROW)
	{
		//player wants to snap throw a grenade
		if (self->client->ps.weaponTime <= 0 //not currently using a weapon
			&& BG_HasWeapon(self->client->ps.stats, WP_THERMAL) && self->client->ps.ammo[AMMO_THERMAL] > 0)
			//have a thermal
		{
			//throw!
			self->s.weapon = WP_THERMAL; //temp switch weapons so we can toss it.
			self->client->ps.weaponChargeTime = level.time - 450; //throw at medium power
			FireWeapon(self, qfalse);
			self->s.weapon = self->client->ps.weapon; //restore weapon
			self->client->ps.weaponTime = weaponData[WP_THERMAL].fireTime;
			self->client->ps.ammo[AMMO_THERMAL]--;
			G_SetAnim(self, NULL, SETANIM_TORSO, BOTH_MELEE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
	}

	if (PM_PunchAnim(self->client->ps.torsoAnim))
	{
		G_PunchSomeMofos(self);
	}
	else if (PM_KickingAnim(self->client->ps.legsAnim))
	{
		//do some kick traces and stuff if we're in the appropriate anim
		G_KickSomeMofos(self);
	}
	else if (self->client->ps.torsoAnim == BOTH_KYLE_GRAB)
	{//try to grab someone
		G_GrabSomeMofos(self);
	}
	else if (self->client->grappleState)
	{
		gentity_t* grappler = &g_entities[self->client->grappleIndex];

		if (!grappler->inuse || !grappler->client || grappler->client->grappleIndex != self->s.number ||
			!PM_InGrappleMove(grappler->client->ps.torsoAnim) || !PM_InGrappleMove(grappler->client->ps.legsAnim) ||
			!PM_InGrappleMove(self->client->ps.torsoAnim) || !PM_InGrappleMove(self->client->ps.legsAnim) ||
			!self->client->grappleState || !grappler->client->grappleState ||
			grappler->health < 1 || self->health < 1 ||
			!G_PrettyCloseIGuess(self->client->ps.origin[2], grappler->client->ps.origin[2], 4.0f))
		{
			self->client->grappleState = 0;

			//Special case for BOTH_KYLE_PA_3 This don't look correct otherwise.
			if (self->client->ps.torsoAnim == BOTH_KYLE_PA_3 && (self->client->ps.torsoTimer > 100 ||
				self->client->ps.legsTimer > 100))
			{
				self->client->ps.torsoTimer = self->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_STAND1, SETANIM_FLAG_OVERRIDE, 0);
				self->client->ps.weaponTime = self->client->ps.torsoTimer = 0;
			}
			else if ((PM_InGrappleMove(self->client->ps.torsoAnim) && self->client->ps.torsoTimer > 100) ||
				(PM_InGrappleMove(self->client->ps.legsAnim) && self->client->ps.legsTimer > 100))
			{ //if they're pretty far from finishing the anim then shove them into another anim
				self->client->ps.torsoTimer = self->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_KYLE_MISS, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				if (self->client->ps.torsoAnim == BOTH_KYLE_MISS)
				{ //providing the anim set succeeded..
					self->client->ps.weaponTime = self->client->ps.torsoTimer;
				}
			}
		}
		else
		{
			vec3_t grapAng = { 0 };

			VectorSubtract(grappler->client->ps.origin, self->client->ps.origin, grapAng);

			if (VectorLength(grapAng) > 64.0f)
			{ //too far away, break it off
				if ((PM_InGrappleMove(self->client->ps.torsoAnim) && self->client->ps.torsoTimer > 100) ||
					(PM_InGrappleMove(self->client->ps.legsAnim) && self->client->ps.legsTimer > 100))
				{
					self->client->grappleState = 0;

					self->client->ps.torsoTimer = self->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_KYLE_MISS, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
					if (self->client->ps.torsoAnim == BOTH_KYLE_MISS)
					{ //providing the anim set succeeded..
						self->client->ps.weaponTime = self->client->ps.torsoTimer;
					}
				}
			}
			else
			{
				vectoangles(grapAng, grapAng);
				SetClientViewAngle(self, grapAng);

				if (self->client->grappleState >= 20)
				{ //grapplee
					//try to position myself at the correct distance from my grappler
					float idealDist = 0.0f;
					vec3_t gFwd = { 0 }, idealSpot = { 0 };
					trace_t trace = { 0 };

					// 2026-11-10 (audit): "if (grappler->client->ps.torsoAnim == BOTH_KYLE_PA_1)" had the same code in both branches; kept one
					{ //head lock
						idealDist = 46.0f;
					}

					AngleVectors(grappler->client->ps.viewangles, gFwd, 0, 0);
					VectorMA(grappler->client->ps.origin, idealDist, gFwd, idealSpot);

					trap->Trace(&trace, self->client->ps.origin, self->r.mins, self->r.maxs, idealSpot, self->s.number, self->clipmask, qfalse, 0, 0);
					if (!trace.startsolid && !trace.allsolid && trace.fraction == 1.0f)
					{ //go there
						G_SetOrigin(self, idealSpot);
						VectorCopy(idealSpot, self->client->ps.origin);
					}
				}
				else if (self->client->grappleState >= 1)
				{ //grappler
					if (grappler->client->ps.weapon == WP_SABER)
					{ //make sure their saber is shut off
						if (!grappler->client->ps.saberHolstered)
						{
							grappler->client->ps.saberHolstered = 2;
							if (grappler->client->saber[0].soundOff)
							{
								G_Sound(grappler, CHAN_AUTO, grappler->client->saber[0].soundOff);
							}
							if (grappler->client->saber[1].soundOff &&
								grappler->client->saber[1].model[0])
							{
								G_Sound(grappler, CHAN_AUTO, grappler->client->saber[1].soundOff);
							}
						}
					}

					//check for smashy events
					if (self->client->ps.torsoAnim == BOTH_KYLE_PA_1)
					{ //grab punch
						if (self->client->grappleState == 1)
						{ //smack
							if (self->client->ps.torsoTimer < 3400)
							{
								int grapplerAnim = grappler->client->ps.torsoAnim;
								int grapplerTime = grappler->client->ps.torsoTimer;

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 10, 0, MOD_MELEE);
								//G_Sound( grappler, CHAN_AUTO, G_SoundIndex( va( "sound/weapons/melee/punch%d", Q_irand( 1, 4 ) ) ) );

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoAnim = grapplerAnim;
									grappler->client->ps.torsoTimer = grapplerTime;
									grappler->client->ps.legsAnim = grapplerAnim;
									grappler->client->ps.legsTimer = grapplerTime;
									grappler->client->ps.weaponTime = grapplerTime;
								}
								self->client->grappleState++;
							}
						}
						else if (self->client->grappleState == 2)
						{ //smack!
							if (self->client->ps.torsoTimer < 2550)
							{
								int grapplerAnim = grappler->client->ps.torsoAnim;
								int grapplerTime = grappler->client->ps.torsoTimer;

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 10, 0, MOD_MELEE);
								//G_Sound( grappler, CHAN_AUTO, G_SoundIndex( va( "sound/weapons/melee/punch%d", Q_irand( 1, 4 ) ) ) );

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoAnim = grapplerAnim;
									grappler->client->ps.torsoTimer = grapplerTime;
									grappler->client->ps.legsAnim = grapplerAnim;
									grappler->client->ps.legsTimer = grapplerTime;
									grappler->client->ps.weaponTime = grapplerTime;
								}
								self->client->grappleState++;
							}
						}
						else
						{ //SMACK!
							if (self->client->ps.torsoTimer < 1300)
							{
								vec3_t tossDir = { 0 };

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 30, 0, MOD_MELEE);

								self->client->grappleState = 0;

								VectorSubtract(grappler->client->ps.origin, self->client->ps.origin, tossDir);
								VectorNormalize(tossDir);
								VectorScale(tossDir, 250.0f, tossDir);
								tossDir[2] = 200.0f;

								VectorAdd(grappler->client->ps.velocity, tossDir, grappler->client->ps.velocity);

								if (grappler->health > 0)
								{ //if still alive knock them down
									//grappler->client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
									//No more Yeeting them across the map
									G_Knockdown(grappler, self, tossDir, 100, qtrue);
									grappler->client->ps.torsoTimer = grappler->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
									G_SetAnim(grappler, &grappler->client->pers.cmd, SETANIM_BOTH, BOTH_KNOCKDOWN1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

									grappler->client->ps.forceHandExtendTime = level.time + 500;

									//Count as kill for attacker if the other player falls to his death.
									grappler->client->ps.otherKiller = self->s.number;
									grappler->client->ps.otherKillerTime = level.time + 8000;
									grappler->client->ps.otherKillerDebounceTime = level.time + 100;
								}
							}
						}
					}
					else if (self->client->ps.torsoAnim == BOTH_KYLE_PA_2)
					{ //knee throw
						if (self->client->grappleState == 1)
						{ //knee to the face
							if (self->client->ps.torsoTimer < 3200)
							{
								int grapplerAnim = grappler->client->ps.torsoAnim;
								int grapplerTime = grappler->client->ps.torsoTimer;

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 20, 0, MOD_MELEE);

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoAnim = grapplerAnim;
									grappler->client->ps.torsoTimer = grapplerTime;
									grappler->client->ps.legsAnim = grapplerAnim;
									grappler->client->ps.legsTimer = grapplerTime;
									grappler->client->ps.weaponTime = grapplerTime;
								}
								self->client->grappleState++;
							}
						}
						else if (self->client->grappleState == 2)
						{ //smashed on the ground
							if (self->client->ps.torsoTimer < 2000)
							{
								//don't do damage on this one, it would look very freaky if they died
								G_EntitySound(grappler, CHAN_VOICE, G_SoundIndex("*pain100.wav"));
								self->client->grappleState++;
							}
						}
						else
						{ //and another smash
							if (self->client->ps.torsoTimer < 1000)
							{
								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 30, 0, MOD_MELEE);

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoTimer = 500;
									SetClientViewAngle(grappler, grapAng);
									grappler->client->ps.torsoTimer = grappler->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
									G_SetAnim(grappler, &grappler->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
									grappler->client->grappleState = 0;
								}
								else
								{ //override death anim
									SetClientViewAngle(grappler, grapAng);
									grappler->client->ps.torsoAnim = BOTH_DEADFLOP1;
									grappler->client->ps.legsAnim = BOTH_DEADFLOP1;
								}

								self->client->grappleState = 0;
							}
						}
					}
					else if (self->client->ps.torsoAnim == BOTH_KYLE_PA_3)
					{//Head Lock
						if ((self->client->grappleState == 1 && self->client->ps.torsoTimer < 5034) ||
							(self->client->grappleState == 2 && self->client->ps.torsoTimer < 3965))
						{//choke noises
							self->client->grappleState++;
						}
						else if (self->client->grappleState == 3)
						{ //throw to ground
							if (self->client->ps.torsoTimer < 2379)
							{
								int grapplerAnim = grappler->client->ps.torsoAnim;
								int grapplerTime = grappler->client->ps.torsoTimer;

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 50, 0, MOD_MELEE);

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoAnim = grapplerAnim;
									grappler->client->ps.torsoTimer = grapplerTime;
									grappler->client->ps.legsAnim = grapplerAnim;
									grappler->client->ps.legsTimer = grapplerTime;
									grappler->client->ps.weaponTime = grapplerTime;
								}
								else
								{//he bought it.  Make sure it looks right.
									//set the correct exit player angle
									SetClientViewAngle(grappler, grapAng);

									grappler->client->ps.torsoAnim = BOTH_DEADFLOP1;
									grappler->client->ps.legsAnim = BOTH_DEADFLOP1;
								}
								self->client->grappleState++;
							}
						}
						else if (self->client->grappleState == 4)
						{
							if (self->client->ps.torsoTimer < 758)
							{
								vec3_t tossDir = { 0 };

								VectorSubtract(grappler->client->ps.origin, self->client->ps.origin, tossDir);
								VectorNormalize(tossDir);
								VectorScale(tossDir, 250.0f, tossDir);
								tossDir[2] = 200.0f;

								VectorAdd(grappler->client->ps.velocity, tossDir, grappler->client->ps.velocity);

								if (grappler->health > 0)
								{//racc - knock this mofo down
									grappler->client->ps.torsoTimer = 500;
									//grappler->client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
									//No more Yeeting them across the map
									G_Knockdown(grappler, self, tossDir, 200, qtrue);
									grappler->client->ps.torsoTimer = grappler->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
									G_SetAnim(grappler, &grappler->client->pers.cmd, SETANIM_BOTH, BOTH_KNOCKDOWN3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

									grappler->client->ps.forceHandExtendTime = level.time + 500;
									grappler->client->grappleState = 0;

									//Count as kill for attacker if the other player falls to his death.
									grappler->client->ps.otherKiller = self->s.number;
									grappler->client->ps.otherKillerTime = level.time + 8000;
									grappler->client->ps.otherKillerDebounceTime = level.time + 100;
								}
							}
						}
					}
					else
					{ //?
					}
				}
			}
		}
	}

	//If this is a listen server (client+server running on same machine),
	//then lets try to steal the skeleton/etc data off the client instance
	//for this entity to save us processing time.
	clientOverride = trap->G2API_OverrideServer(self->ghoul2);

	saberNum = self->client->ps.saberEntityNum;

	if (!saberNum)
	{
		saberNum = self->client->saberStoredIndex;
	}

	if (!saberNum)
	{
		returnAfterUpdate = 1;
		goto nextStep;
	}

	mySaber = &g_entities[saberNum];

	if (self->health < 1)
	{
		//we don't want to waste precious CPU time calculating saber positions for corpses. But we want to avoid the saber ent position lagging on spawn, so..
		//I guess it's good to keep the position updated even when contents are 0
		if (mySaber && (mySaber->r.contents & CONTENTS_LIGHTSABER || mySaber->r.contents == 0) && !self->client->ps.saberInFlight)
		{
			//Since we haven't got a bolt position, place it on top of the player origin.
			VectorCopy(self->client->ps.origin, mySaber->r.currentOrigin);
		}
	}

	if (PM_SuperBreakWinAnim(self->client->ps.torsoAnim))
	{
		self->client->ps.weaponstate = WEAPON_FIRING;
	}
	if (self->client->ps.weapon != WP_SABER ||
		self->client->ps.weaponstate == WEAPON_RAISING ||
		self->client->ps.weaponstate == WEAPON_DROPPING ||
		self->health < 1)
	{
		if (!self->client->ps.saberInFlight)
		{
			returnAfterUpdate = 1;
		}
	}

	if (self->client->ps.saberThrowDelay < level.time)
	{
		if (self->client->saber[0].saberFlags & SFL_NOT_THROWABLE)
		{
			//cant throw it normally!
			if (self->client->saber[0].saberFlags & SFL_SINGLE_BLADE_THROWABLE)
			{
				//but can throw it if only have 1 blade on
				if (self->client->saber[0].numBlades > 1
					&& self->client->ps.saberHolstered == 1)
				{
					//have multiple blades and only one blade on
					self->client->ps.saberCanThrow = qtrue; //qfalse;
					//huh? want to be able to throw then right?
				}
				else
				{
					//multiple blades on, can't throw
					self->client->ps.saberCanThrow = qfalse;
				}
			}
			else
			{
				//never can throw it
				self->client->ps.saberCanThrow = qfalse;
			}
		}
		else
		{
			//can throw it!
			self->client->ps.saberCanThrow = qtrue;
		}
	}
nextStep:
	if (self->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
	{
		//animSpeedScale = 2;
	}

	// factor in different lightsaber moves here
	if (self->client->ps.saberMove >= LS_A_TL2BR &&
		self->client->ps.saberMove <= LS_A_BACKSTAB)
	{
		animSpeedScale = 0.8;
	}

	VectorCopy(self->client->ps.origin, properOrigin);

	//try to predict the origin based on velocity so it's more like what the client is seeing
	VectorCopy(self->client->ps.velocity, addVel);
	VectorNormalize(addVel);

	if (self->client->ps.velocity[0] < 0)
	{
		fVSpeed += (-self->client->ps.velocity[0]);
	}
	else
	{
		fVSpeed += self->client->ps.velocity[0];
	}
	if (self->client->ps.velocity[1] < 0)
	{
		fVSpeed += (-self->client->ps.velocity[1]);
	}
	else
	{
		fVSpeed += self->client->ps.velocity[1];
	}
	if (self->client->ps.velocity[2] < 0)
	{
		fVSpeed += (-self->client->ps.velocity[2]);
	}
	else
	{
		fVSpeed += self->client->ps.velocity[2];
	}

	fVSpeed *= 1.6f / sv_fps.value;

	//Cap it off at reasonable values so the saber box doesn't go flying ahead of us or
	//something if we get a big speed boost from something.
	if (fVSpeed > 70)
	{
		fVSpeed = 70;
	}
	if (fVSpeed < -70)
	{
		fVSpeed = -70;
	}

	properOrigin[0] += addVel[0] * fVSpeed;
	properOrigin[1] += addVel[1] * fVSpeed;
	properOrigin[2] += addVel[2] * fVSpeed;

	properAngles[0] = 0;
	if (self->s.number < MAX_CLIENTS && self->client->ps.m_iVehicleNum)
	{
		vehEnt = &g_entities[self->client->ps.m_iVehicleNum];
		if (vehEnt->inuse && vehEnt->client && vehEnt->m_pVehicle)
		{
			properAngles[1] = vehEnt->m_pVehicle->m_vOrientation[YAW];
		}
		else
		{
			properAngles[1] = self->client->ps.viewangles[YAW];
			vehEnt = NULL;
		}
	}
	else
	{
		properAngles[1] = self->client->ps.viewangles[YAW];
	}
	properAngles[2] = 0;

	AnglesToAxis(properAngles, legAxis);

	UpdateClientRenderinfo(self, properOrigin, properAngles);

	if (!clientOverride && !G_JoltRagged(self))
	{ //if we get the client instance we don't need to do this
		// (DH 2026-12-12: not on a ragdoll of the physics - g_ragphys.c turns its spine as its parts lie)
		G_G2PlayerAngles(self, legAxis, properAngles);
	}

	if (vehEnt)
	{
		properAngles[1] = vehEnt->m_pVehicle->m_vOrientation[YAW];
	}

	if (returnAfterUpdate && saberNum)
	{ //We don't even need to do GetBoltMatrix if we're only in here to keep the g2 server instance in sync
		//but keep our saber entity in sync too, just copy it over our origin.

		//I guess it's good to keep the position updated even when contents are 0
		if (mySaber && ((mySaber->r.contents & CONTENTS_LIGHTSABER) || mySaber->r.contents == 0) && !self->client->ps.saberInFlight)
		{ //Since we haven't got a bolt position, place it on top of the player origin.
			VectorCopy(self->client->ps.origin, mySaber->r.currentOrigin);
		}

		goto finalUpdate;
	}

	if (returnAfterUpdate)
	{
		goto finalUpdate;
	}

	//We'll get data for blade 0 first no matter what it is and stick them into
	//the constant ("_Always") values. Later we will handle going through each blade.
	trap->G2API_GetBoltMatrix(self->ghoul2, 1, 0, &boltMatrix, properAngles, properOrigin, level.time, NULL, self->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, boltOrigin);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, boltAngles);

	//immediately store these values so we don't have to recalculate this again
	if (self->client->lastSaberStorageTime && level.time - self->client->lastSaberStorageTime < 200)
	{
		//alright
		VectorCopy(self->client->lastSaberBase_Always, self->client->olderSaberBase);
		self->client->olderIsValid = qtrue;
	}
	else
	{
		self->client->olderIsValid = qfalse;
	}

	VectorCopy(boltOrigin, self->client->lastSaberBase_Always);
	VectorCopy(boltAngles, self->client->lastSaberDir_Always);
	self->client->lastSaberStorageTime = level.time;

	VectorCopy(boltAngles, rawAngles);

	VectorMA(boltOrigin, self->client->saber[0].blade[0].lengthMax, boltAngles, end);

	if (self->client->ps.saberEntityNum)
	{
		//I guess it's good to keep the position updated even when contents are 0
		if (mySaber && (mySaber->r.contents & CONTENTS_LIGHTSABER || mySaber->r.contents == 0) && !self->client->ps.saberInFlight)
		{
			//place it roughly in the middle of the saber..
			VectorMA(boltOrigin, self->client->saber[0].blade[0].lengthMax, boltAngles, mySaber->r.currentOrigin);
		}
	}

	boltAngles[YAW] = self->client->ps.viewangles[YAW];

	if (self->client->ps.saberInFlight)
	{
		//do the thrown-saber stuff
		gentity_t* saberent = &g_entities[saberNum];

		if (saberent)
		{
			if (!self->client->ps.saberEntityState && self->client->ps.saberEntityNum)
			{
				vec3_t startorg = { 0 }, startang = { 0 }, dir = { 0 };

				VectorCopy(boltOrigin, saberent->r.currentOrigin);

				VectorCopy(boltOrigin, startorg);
				VectorCopy(boltAngles, startang);

				startang[0] = 90;
				//Instead of this we'll sort of fake it and slowly tilt it down on the client via
				//a per frame method (which doesn't actually affect where or how the saber hits)

				saberent->r.svFlags &= ~SVF_NOCLIENT;
				VectorCopy(startorg, saberent->s.pos.trBase);
				VectorCopy(startang, saberent->s.apos.trBase);
				VectorCopy(startorg, s_saberThrowOrigin[self->s.number]);
				s_saberThrowTime[self->s.number] = level.time;
				s_saberThrowDrain[self->s.number] = level.time;

				VectorCopy(startorg, saberent->s.origin);
				VectorCopy(startang, saberent->s.angles);

				saberent->s.saberInFlight = qtrue;

				saberent->s.apos.trType = TR_LINEAR;

				if (self->client->ps.fd.saberAnimLevel == SS_STAFF)
				{
					saberent->s.apos.trDelta[0] = 0;
					saberent->s.apos.trDelta[1] = 800;
					saberent->s.apos.trDelta[2] = 0;
				}
				else
				{
					switch (self->client->ps.fd.forcePowerLevel[FP_SABERTHROW])
					{
					default:
					case FORCE_LEVEL_1:
						saberent->s.apos.trDelta[0] = 600;
						break;
					case FORCE_LEVEL_2:
						saberent->s.apos.trDelta[0] = 800;
						break;
					case FORCE_LEVEL_3:
						saberent->s.apos.trDelta[0] = 1000;
						break;
					}
					saberent->s.apos.trDelta[1] = 0;
					saberent->s.apos.trDelta[2] = 0;
				}

				saberent->s.pos.trType = TR_LINEAR;
				saberent->s.eType = ET_GENERAL;
				saberent->s.eFlags = 0;

				WP_SaberAddG2Model(saberent, self->client->saber[0].model, self->client->saber[0].skin);

				saberent->s.modelGhoul2 = 127;

				saberent->parent = self;

				self->client->ps.saberEntityState = 1;

				//Projectile stuff:
				AngleVectors(self->client->ps.viewangles, dir, NULL, NULL);
				WP_SaberThrowGripAim(self, startorg, dir); // holding an enemy with grip / grasp: thrown into him (DH 2026-11-01)

				saberent->nextthink = level.time + FRAMETIME;
				saberent->think = WP_saberFirstThrown;

				saberent->damage = SABER_THROWN_HIT_DAMAGE;
				saberent->methodOfDeath = MOD_SABER;
				saberent->splashMethodOfDeath = MOD_SABER;
				saberent->s.solid = 2;
				saberent->r.contents = CONTENTS_LIGHTSABER;

				saberent->genericValue5 = 0;

				VectorSet(saberent->r.mins, SABERMINS_X, SABERMINS_Y, SABERMINS_Z);
				VectorSet(saberent->r.maxs, SABERMAXS_X, SABERMAXS_Y, SABERMAXS_Z);

				saberent->s.genericenemyindex = self->s.number + 1024;

				saberent->touch = WP_thrownSaberTouch;

				saberent->s.weapon = WP_SABER;

				VectorScale(dir, 400, saberent->s.pos.trDelta);
				saberent->s.pos.trTime = level.time;

				if (self->client->saber[0].spinSound)
				{
					saberent->s.loopSound = self->client->saber[0].spinSound;
				}
				else
				{
					saberent->s.loopSound = saberSpinSound;
				}
				saberent->s.loopIsSoundset = qfalse;

				self->client->dangerTime = level.time;
				self->client->ps.eFlags &= ~EF_INVULNERABLE;
				self->client->invulnerableTimer = 0;

				trap->LinkEntity((sharedEntity_t*)saberent);
			}
			else if (self->client->ps.saberEntityNum) //only do this stuff if your saber is active and has not been knocked out of the air.
			{
				VectorCopy(boltOrigin, saberent->pos1);
				trap->LinkEntity((sharedEntity_t*)saberent);

				if (saberent->genericValue5 == PROPER_THROWN_VALUE)
				{
					//return to the owner now, this is a bad state to be in for here..
					saberent->genericValue5 = 0;
					saberent->think = WP_SaberUpdateSelf;
					saberent->nextthink = level.time;
					WP_SaberRemoveG2Model(saberent);

					self->client->ps.saberInFlight = qfalse;
					self->client->ps.saberEntityState = 0;
					self->client->ps.saberThrowDelay = level.time + 500;
					self->client->ps.saberCanThrow = qfalse;
				}
			}
		}
	}

	if (!BG_SabersOff(&self->client->ps))
	{
		int rSaberNum = 0;
		int rBladeNum = 0;
		gentity_t* saberent = &g_entities[saberNum];

		if (!self->client->ps.saberInFlight && saberent)
		{
			saberent->r.svFlags |= SVF_NOCLIENT;
			saberent->r.contents = CONTENTS_LIGHTSABER;
			WP_SetSaberBoxSize(saberent);
			saberent->s.loopSound = 0;
			saberent->s.loopIsSoundset = qfalse;
		}

		if (self->client->ps.saberLockTime > level.time && self->client->ps.saberEntityNum)
		{
			while (rSaberNum < MAX_SABERS)
			{
				rBladeNum = 0;
				while (rBladeNum < self->client->saber[rSaberNum].numBlades)
				{
					//Don't bother updating the bolt for each blade for this, it's just a very rough fallback method for during saberlocks
					VectorCopy(boltOrigin, self->client->saber[rSaberNum].blade[rBladeNum].trail.base);
					VectorCopy(end, self->client->saber[rSaberNum].blade[rBladeNum].trail.tip);
					self->client->saber[rSaberNum].blade[rBladeNum].trail.lastTime = level.time;

					rBladeNum++;
				}

				rSaberNum++;
			}
			self->client->hasCurrentPosition = qtrue;

			self->client->ps.saberBlocked = BLOCKED_NONE;

			goto finalUpdate;
		}

		//reset it in case we used it for cycling before
		rSaberNum = rBladeNum = 0;

		if (self->client->ps.saberInFlight)
		{
			//if saber is thrown then only do the standard stuff for the left hand saber
			if (!self->client->ps.saberEntityNum)
			{
				//however, if saber is not in flight but rather knocked away, our left saber is off, and thus we may do nothing.
				rSaberNum = 1; //was 2?
			}
			else
			{
				//thrown saber still in flight, so do damage
				rSaberNum = 0; //was 1?
			}
		}

		// Reset hit tracking when a new swing begins
		if (!PM_SaberInKata(self->client->ps.saberMove) &&
			!PM_SaberInKillMove(self->client->ps.saberMove) &&
			self->client->ps.saberLockTime < level.time)
		{ // If we already hit this entity, and we're not in a kata or kill move, don't hit again
			// Bug fix 2026-11-10 (as SP): a new swing also begins when the attacker goes into a new attack, start or transition
			// move. saberAttackSequence (the torso anim) is only saved on the WEAPON_FIRING path of PM_WeaponLightsaber, and
			// never while the block button is held. Moves set before that path returns (spin, leap, roll-stab and pull
			// attacks, the chain on attack release) kept the old sequence, so the new swing did no damage to an enemy the old
			// swing had already hit.
			const int swing_move = self->client->ps.saberMove;
			const qboolean new_swing_move = swing_move != swingLastMove[self->s.number]
				&& (PM_SaberInAttack(swing_move) || PM_SaberInStart(swing_move) || PM_SaberInTransition(swing_move)) ? qtrue : qfalse;
			if (self->client->ps.saberAttackSequence != self->client->saberLastAttackSequence || new_swing_move)
			{
				if (g_HitTracking.integer && !(self->r.svFlags & SVF_BOT) && !(self->NPC))
				{
					Com_Printf(S_COLOR_RED "Reset hit tracking when a new swing begins\n");
				}
				WP_SwingHitsReset(self);
				self->client->saberLastAttackSequence = self->client->ps.saberAttackSequence;
			}
		}

		swingLastMove[self->s.number] = (short)self->client->ps.saberMove;

		WP_SaberClearDamage();
		saberDoClashEffect = qfalse;

		//Now cycle through each saber and each blade on the saber and do damage traces.
		while (rSaberNum < MAX_SABERS)
		{
			if (!self->client->saber[rSaberNum].model[0])
			{
				rSaberNum++;
				continue;
			}

			//for now I'm keeping a broken right arm swingable, it will just look and act damaged
			//but still be useable

			if (rSaberNum == 1 && (self->client->ps.brokenLimbs & 1 << BROKENLIMB_LARM || rSaberNum == 1 && self->client->ps.m_iVehicleNum))
			{
				//don't to saber 1 if the left arm is broken
				break;
			}
			if (rSaberNum == 1 && self->client->ps.m_iVehicleNum)
			{
				// (2026-12-14) as SP: a rider has no second saber (cg_players.c CG_RiderSecondSaber): its
				// blades do nothing while he rides
				break;
			}
			if (rSaberNum > 0
				&& self->client->saber[1].model
				&& self->client->saber[1].model[0]
				&& self->client->ps.saberHolstered == 1
				&& (!self->client->ps.saberInFlight || self->client->ps.saberEntityNum))
			{
				//don't to saber 2 if it's off
				break;
			}
			rBladeNum = 0;
			while (rBladeNum < self->client->saber[rSaberNum].numBlades)
			{
				//update muzzle data for the blade
				VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint, self->client->saber[rSaberNum].blade[rBladeNum].muzzlePointOld);
				VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDirOld);

				if (!(g_Enhanced_saberTweaks.integer & SABERTWEAK_TWOBLADEDEFLECTFIX)
					&& rBladeNum > 0 //more than one blade
					&& !self->client->saber[1].model[0] //not using dual blades
					&& self->client->saber[rSaberNum].numBlades > 1 //using a multi-bladed saber
					&& self->client->ps.saberHolstered == 1) //
				{
					//don't to extra blades if they're off
					break;
				}
				//get the new data
				//then update the bolt pos/dir. rblade_num corresponds to the bolt index because blade bolts are added in order.
				if (rSaberNum == 0 && self->client->ps.saberInFlight)
				{
					if (!self->client->ps.saberEntityNum)
					{
						//dropped it... shouldn't get here, but...
						rSaberNum++;
						rBladeNum = 0;
						continue;
					}
					gentity_t* saberEnt = &g_entities[self->client->ps.saberEntityNum];
					vec3_t saber_org = { 0 }, saber_angles = { 0 };
					if (!saberEnt
						|| !saberEnt->inuse
						|| !saberEnt->ghoul2)
					{
						//wtf?
						rSaberNum++;
						rBladeNum = 0;
						continue;
					}
					if (saberent->s.saberInFlight)
					{
						//spinning
						BG_EvaluateTrajectory(&saberEnt->s.pos, level.time + 50, saber_org);
						BG_EvaluateTrajectory(&saberEnt->s.apos, level.time + 50, saber_angles);
					}
					else
					{
						//coming right back
						vec3_t saber_dir = { 0 };
						BG_EvaluateTrajectory(&saberEnt->s.pos, level.time, saber_org);
						VectorSubtract(self->r.currentOrigin, saber_org, saber_dir);
						vectoangles(saber_dir, saber_angles);
					}
					trap->G2API_GetBoltMatrix(saberEnt->ghoul2, 0, rBladeNum, &boltMatrix, saber_angles, saber_org, level.time, NULL, self->modelScale);
					BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint);
					BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir);
					VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint, boltOrigin);
					VectorMA(boltOrigin, self->client->saber[rSaberNum].blade[rBladeNum].lengthMax, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir, end);
				}
				else
				{
					trap->G2API_GetBoltMatrix(self->ghoul2, rSaberNum + 1, rBladeNum, &boltMatrix, properAngles, properOrigin, level.time, NULL, self->modelScale);
					BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint);
					BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir);
					VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint, boltOrigin);
					VectorMA(boltOrigin, self->client->saber[rSaberNum].blade[rBladeNum].lengthMax, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir, end);
				}

				if (self->client->ps.saberHolstered != 2)
				{
					// DH 2026-12-03 (as single player): a swung blade throws the cut-off body parts it goes through (g_limbPhysics)
					const bladeInfo_t* sweep_blade = &self->client->saber[rSaberNum].blade[rBladeNum];
					const int sweep_ms = level.time - sweep_blade->storageTime;
					if (sweep_ms > 0 && sweep_ms <= 100 && sweep_blade->lengthMax > 0.0f)
					{
						vec3_t sweep_tip = { 0 }, sweep_tip_old = { 0 };
						VectorMA(sweep_blade->muzzlePoint, sweep_blade->lengthMax, sweep_blade->muzzleDir, sweep_tip);
						VectorMA(sweep_blade->muzzlePointOld, sweep_blade->lengthMax, sweep_blade->muzzleDirOld, sweep_tip_old);
						G_LimbSaberSweep(self, sweep_blade->muzzlePoint, sweep_tip, sweep_tip_old, sweep_ms * 0.001f);
					}
				}
				self->client->saber[rSaberNum].blade[rBladeNum].storageTime = level.time;

				if (self->client->hasCurrentPosition && d_saberInterpolate.integer == 1)
				{
					if (self->client->ps.weaponTime <= 0)
					{
						//don't bother doing the extra stuff unless actually attacking. This is in attempt to save CPU.
						CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT);
					}
					else if (d_saberInterpolate.integer == 1)
					{
						int trMask = CONTENTS_LIGHTSABER | CONTENTS_BODY;
						int s_n = 0;
						qboolean gotHit = qfalse;
						qboolean clientUnlinked[MAX_CLIENTS] = { 0 };
						qboolean skipSaberTrace = qfalse;

						if (!g_saberTraceSaberFirst.integer)
						{
							skipSaberTrace = qtrue;
						}
						else if (g_saberTraceSaberFirst.integer >= 2 &&
							level.gametype != GT_DUEL &&
							level.gametype != GT_POWERDUEL &&
							!self->client->ps.duelInProgress)
						{
							//if value is >= 2, and not in a duel, skip
							skipSaberTrace = qtrue;
						}

						if (skipSaberTrace)
						{
							//skip the saber-contents-only trace and get right to the full trace
							trMask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT;
						}
						else
						{
							while (s_n < MAX_CLIENTS)
							{
								if (g_entities[s_n].inuse && g_entities[s_n].client && g_entities[s_n].r.linked &&
									g_entities[s_n].health > 0 && g_entities[s_n].r.contents & CONTENTS_BODY)
								{
									//Take this mask off before the saber trace, because we want to hit the saber first
									g_entities[s_n].r.contents &= ~CONTENTS_BODY;
									clientUnlinked[s_n] = qtrue;
								}
								else
								{
									clientUnlinked[s_n] = qfalse;
								}
								s_n++;
							}
						}

						while (!gotHit)
						{
							if (!CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, trMask))
							{
								vec3_t oldSaberStart = { 0 };
								vec3_t oldSaberEnd = { 0 };
								vec3_t saberAngleNow = { 0 };
								vec3_t saberAngleBefore = { 0 };
								float delta_x = 0.0f;
								float delta_y = 0.0f;
								float delta_z = 0.0f;

								if (level.time - self->client->saber[rSaberNum].blade[rBladeNum].trail.lastTime > 100)
								{
									//no valid last pos, use current
									VectorCopy(boltOrigin, oldSaberStart);
									VectorCopy(end, oldSaberEnd);
								}
								else
								{
									//trace from last pos
									VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].trail.base, oldSaberStart);
									VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].trail.tip, oldSaberEnd);
								}

								VectorSubtract(oldSaberEnd, oldSaberStart, saberAngleBefore);
								vectoangles(saberAngleBefore, saberAngleBefore);

								VectorSubtract(end, boltOrigin, saberAngleNow);
								vectoangles(saberAngleNow, saberAngleNow);

								delta_x = AngleDelta(saberAngleBefore[0], saberAngleNow[0]);
								delta_y = AngleDelta(saberAngleBefore[1], saberAngleNow[1]);
								delta_z = AngleDelta(saberAngleBefore[2], saberAngleNow[2]);

								if ((delta_x != 0 || delta_y != 0 || delta_z != 0) && delta_x < 180 && delta_y < 180 &&
									delta_z < 180 && (PM_SaberInAttack(self->client->ps.saberMove) ||
										PM_SaberInTransition(self->client->ps.saberMove)))
								{
									vec3_t saber_sub_base = { 0 };
									vec3_t saber_mid_end = { 0 };
									vec3_t saber_mid_point = { 0 };
									vec3_t saber_mid_angle = { 0 };
									vec3_t saber_mid_dir = { 0 };
									//don't go beyond here if we aren't attacking/transitioning or the angle is too large.
									//and don't bother if the angle is the same
									saber_mid_angle[0] = saberAngleBefore[0] + delta_x / 2;
									saber_mid_angle[1] = saberAngleBefore[1] + delta_y / 2;
									saber_mid_angle[2] = saberAngleBefore[2] + delta_z / 2;

									//Now that I have the angle, I'll just say the base for it is the difference between the two start
									//points (even though that's quite possibly completely false)
									VectorSubtract(boltOrigin, oldSaberStart, saber_sub_base);
									saber_mid_point[0] = boltOrigin[0] + saber_sub_base[0] * 0.5;
									saber_mid_point[1] = boltOrigin[1] + saber_sub_base[1] * 0.5;
									saber_mid_point[2] = boltOrigin[2] + saber_sub_base[2] * 0.5;

									AngleVectors(saber_mid_angle, saber_mid_dir, 0, 0);
									saber_mid_end[0] = saber_mid_point[0] + saber_mid_dir[0] * self->client->saber[rSaberNum].blade[rBladeNum].lengthMax;
									saber_mid_end[1] = saber_mid_point[1] + saber_mid_dir[1] * self->client->saber[rSaberNum].blade[rBladeNum].lengthMax;
									saber_mid_end[2] = saber_mid_point[2] + saber_mid_dir[2] * self->client->saber[rSaberNum].blade[rBladeNum].lengthMax;

									//I'll just trace straight out and not even trace between positions to save speed.
									if (CheckSaberDamage(self, rSaberNum, rBladeNum, saber_mid_point, saber_mid_end, trMask))
									{
										gotHit = qtrue;
									}
								}
							}
							else
							{
								gotHit = qtrue;
							}

							if (g_saberTraceSaberFirst.integer)
							{
								s_n = 0;
								while (s_n < MAX_CLIENTS)
								{
									if (clientUnlinked[s_n])
									{
										//Make clients clip properly again.
										if (g_entities[s_n].inuse && g_entities[s_n].health > 0)
										{
											g_entities[s_n].r.contents |= CONTENTS_BODY;
										}
									}
									s_n++;
								}
							}

							if (!gotHit)
							{
								if (trMask != (MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT))
								{
									trMask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT;
								}
								else
								{
									gotHit = qtrue; //break out of the loop
								}
							}
						}
					}
					else if (d_saberInterpolate.integer) //anything but 0 or 1, use the old plain method.
					{
						if (!CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT))
						{
							CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT);
						}
					}
				}
				else if (self->client->hasCurrentPosition && d_saberInterpolate.integer == 2)
				{
					//Super duper interplotation system
					if (level.time - self->client->saber[rSaberNum].blade[rBladeNum].trail.lastTime < 100 &&
						(PM_SaberInFullDamageMove(&self->client->ps, self->localAnimIndex) || self_is_holding_block_button))
					{
						vec3_t olddir = { 0 };
						float dist = (d_saberBoxTraceSize.value + self->client->saber[rSaberNum].blade[rBladeNum].radius) * 0.5f;
						VectorSubtract(self->client->saber[rSaberNum].blade[rBladeNum].trail.tip, self->client->saber[rSaberNum].blade[rBladeNum].trail.base, olddir);
						VectorNormalize(olddir);

						//start off by firing a trace down the old saber position to see if it's still inside something.
						if (CheckSaberDamage(self, rSaberNum, rBladeNum, self->client->saber[rSaberNum].blade[rBladeNum].trail.base, self->client->saber[rSaberNum].blade[rBladeNum].trail.tip, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT))
						{
							//saber was still in something at it's previous position, just check damage there.
						}
						else
						{
							//fire a series of traces thru the space the saber moved thru where it moved during the last frame.
							//This is done linearly so it's not going to 100% accurately reflect the normally curved movement
							//of the saber.
							while (dist < self->client->saber[rSaberNum].blade[rBladeNum].lengthMax)
							{
								vec3_t startpos = { 0 };
								vec3_t endpos = { 0 };
								//set new blade position
								VectorMA(boltOrigin, dist, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir, endpos);

								//set old blade position
								VectorMA(self->client->saber[rSaberNum].blade[rBladeNum].trail.base, dist, olddir, startpos);

								if (CheckSaberDamage(self, rSaberNum, rBladeNum, startpos, endpos, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT))
								{
									//saber hit something, that's good enough for us!
									break;
								}

								//didn't hit anything, slide down the blade a bit and try again.
								dist += d_saberBoxTraceSize.value + self->client->saber[rSaberNum].blade[rBladeNum].radius;
							}
						}
					}
					else
					{
						//out of date blade position data or not in full damage move,
						//just do a single ghoul2 trace to keep the CPU useage down.
						CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT);
					}
				}
				else
				{
					CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT);
				}

				VectorCopy(boltOrigin, self->client->saber[rSaberNum].blade[rBladeNum].trail.base);
				VectorCopy(end, self->client->saber[rSaberNum].blade[rBladeNum].trail.tip);
				self->client->saber[rSaberNum].blade[rBladeNum].trail.lastTime = level.time;
				self->client->hasCurrentPosition = qtrue;

				//do hit effects
				WP_SaberDoClash(self, rSaberNum, rBladeNum);

				rBladeNum++;
			}

			rSaberNum++;
		}

		if (mySaber && mySaber->inuse)
		{
			trap->LinkEntity((sharedEntity_t*)mySaber);
		}

		if (!self->client->ps.saberInFlight)
		{
			self->client->ps.saberEntityState = 0;
		}
	}
finalUpdate:

	//Update the previous frame viewangle storage.
	VectorCopy(self->client->ps.viewangles, self->client->prevviewangle);
	self->client->prevviewtime = level.time;

	if (self->client->viewLockTime < level.time)
	{
		self->client->ps.userInt1 &= USERINT1_KEEP; // (the view lock bits; the trigger push and downed bits stay)
	}

	if (clientOverride)
	{
		//if we get the client instance we don't even need to bother setting anims and stuff
		return;
	}

	G_UpdateClientAnims(self, animSpeedScale);
}

int WP_MissileBlockForBlock(const int saber_block)
{
	switch (saber_block)
	{
	case BLOCKED_UPPER_RIGHT:
		return BLOCKED_UPPER_RIGHT_PROJ;
	case BLOCKED_UPPER_LEFT:
		return BLOCKED_UPPER_LEFT_PROJ;
	case BLOCKED_LOWER_RIGHT:
		return BLOCKED_LOWER_RIGHT_PROJ;
	case BLOCKED_LOWER_LEFT:
		return BLOCKED_LOWER_LEFT_PROJ;
	case BLOCKED_TOP:
		return BLOCKED_TOP_PROJ;
	case BLOCKED_FRONT:
		return BLOCKED_FRONT_PROJ;
	case BLOCKED_BACK:
		return BLOCKED_BACK;
	default:;
	}
	return saber_block;
}

static float wp_block_force_chance(const gentity_t* defender)
{
	float block_factor = 1.0f;

	if (defender->r.svFlags & SVF_BOT || defender->s.eType == ET_NPC)
	{
		//bots just randomly parry to make up for them not intelligently parrying.
		if (defender->client->ps.fd.forcePower <= BLOCKPOINTS_HALF)
		{
			switch (defender->client->ps.fd.forcePowerLevel[FP_ABSORB])
			{
				// These actually make more sense to be separate from SABER blocking arcs.
			case FORCE_LEVEL_3:
				block_factor = 0.6f;
				break;
			case FORCE_LEVEL_2:
				block_factor = 0.5f;
				break;
			case FORCE_LEVEL_1:
				block_factor = 0.4f;
				break;
			default:
				block_factor = 0.1f;
				break;
			}
		}
		else
		{
			switch (defender->client->ps.fd.forcePowerLevel[FP_ABSORB])
			{
				// These actually make more sense to be separate from SABER blocking arcs.
			case FORCE_LEVEL_3:
				block_factor = 0.9f;
				break;
			case FORCE_LEVEL_2:
				block_factor = 0.8f;
				break;
			case FORCE_LEVEL_1:
				block_factor = 0.7f;
				break;
			default:
				block_factor = 0.1f;
				break;
			}
		}
	}

	return block_factor;
}

float manual_forceblocking(const gentity_t* defender)
{
	const float block_factor = wp_block_force_chance(defender);
	qboolean ForceNoSaber = qfalse;

	if (defender->client->ps.fd.forcePower <= BLOCKPOINTS_FATIGUE)
	{
		return 0.0f;
	}

	if (defender->client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER ||
		defender->client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER)
	{
		ForceNoSaber = qtrue;
	}

	if (!WalkCheck(defender) || defender->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return 0.0f;
	}

	if (!(defender->client->ps.fd.forcePowersKnown & (1 << FP_ABSORB)) && !ForceNoSaber)
	{
		return 0.0f;
	}

	if (defender->health <= 1
		|| PM_InKnockDown(&defender->client->ps)
		|| BG_InRoll(&defender->client->ps, defender->client->ps.legsAnim)
		|| PM_SuperBreakLoseAnim(defender->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(defender->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(defender->client->ps.torsoAnim)
		|| PM_InSpecialJump(defender->client->ps.torsoAnim)
		|| defender->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| !WalkCheck(defender)
		|| in_camera)
	{
		return 0.0f;
	}

	if (!(defender->client->buttons & BUTTON_BLOCK))
	{
		if (defender->r.svFlags & SVF_BOT ||
			defender->s.eType == ET_NPC ||
			(defender->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(defender)))
		{
			return block_factor;
		}

		return 0.0f;
	}

	return 1.0f;
}

qboolean Block_Button_Held(const gentity_t* defender)
{
	if (defender->client->ps.pm_flags & PMF_BLOCK_HELD)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean manual_saberblocking(const gentity_t* defender)
{
	const qboolean saber_in_kill_move = PM_SaberInKillMove(defender->client->ps.saberMove);

	if (defender->r.svFlags & SVF_BOT && defender->client->ps.weapon != WP_SABER)
	{
		return qfalse;
	}

	if (saber_in_kill_move)
	{
		return qfalse;
	}

	if (PM_RestAnim(defender->client->ps.legsAnim))
	{
		return qfalse;
	}

	if (!(defender->client->ps.fd.forcePowersKnown & 1 << FP_SABER_DEFENSE))
	{
		//doesn't have saber defense
		return qfalse;
	}

	if (defender->client->ps.weapon != WP_SABER
		|| defender->client->ps.weapon == WP_NONE
		|| defender->client->ps.weapon == WP_MELEE) //saber not here
	{
		return qfalse;
	}

	if (defender->client->ps.weapon == WP_SABER
		&& defender->client->ps.saberInFlight)
	{
		//saber not currently in use or available.
		return qfalse;
	}

	if (defender->health <= 1
		|| PM_InKnockDown(&defender->client->ps)
		|| BG_InFlipBack(defender->client->ps.torsoAnim)
		|| BG_InRoll(&defender->client->ps, defender->client->ps.legsAnim)
		|| PM_SuperBreakLoseAnim(defender->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(defender->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(defender->client->ps.torsoAnim)
		|| PM_InSpecialJump(defender->client->ps.torsoAnim)
		|| PM_SaberInBounce(defender->client->ps.saberMove)
		|| PM_SaberInKnockaway(defender->client->ps.saberMove)
		|| PM_SaberInBrokenParry(defender->client->ps.saberMove)
		|| PM_SaberInMassiveBounce(defender->client->ps.torsoAnim)
		|| PM_SaberInBashedAnim(defender->client->ps.torsoAnim)
		|| defender->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| defender->client->ps.fd.blockPoints < BLOCKPOINTS_FIVE
		|| defender->client->ps.fd.forcePower < BLOCKPOINTS_FIVE)
	{
		return qfalse;
	}

	if (defender->client->buttons & BUTTON_ALT_ATTACK ||
		defender->client->buttons & BUTTON_FORCE_LIGHTNING ||
		defender->client->buttons & BUTTON_FORCEPOWER ||
		defender->client->buttons & BUTTON_FORCE_DRAIN ||
		defender->client->buttons & BUTTON_FORCEGRIP ||
		defender->client->buttons & BUTTON_DASH)
	{
		return qfalse;
	}

	if (WP_SaberAttacking(defender))
	{
		if (defender->r.svFlags & SVF_BOT)
		{
			//bots just randomly parry to make up for them not intelligently parrying.
			return qtrue;
		}
		return qfalse;
	}

	if (!(defender->client->buttons & BUTTON_BLOCK))
	{
		if (defender->r.svFlags & SVF_BOT)
		{
			//bots just randomly parry to make up for them not intelligently parrying.
			return qtrue;
		}
		return qfalse;
	}
	return qtrue;
}

float manual_running_and_saberblocking(const gentity_t* defender)
{
	if (defender->r.svFlags & SVF_BOT && defender->client->ps.weapon != WP_SABER)
	{
		return qfalse;
	}

	// 2026-11-26 (as SP): only while running. Without this, standing still with block held counted as "running and
	// blocking" too, and that branch (g_active.c) never clears MBF_HOLDINGBLOCKANDATTACK: after block + attack, letting
	// go of attack left the player in the block + attack (defensive) stance until block was let go as well.
	if (!PM_RunningAnim(defender->client->ps.legsAnim))
	{
		return qfalse;
	}

	if (defender->client->buttons & BUTTON_ATTACK)
	{
		return qfalse;
	}

	if (defender->client->buttons & BUTTON_WALKING)
	{
		return qfalse;
	}

	if (!(defender->client->ps.fd.forcePowersKnown & 1 << FP_SABER_DEFENSE))
	{
		//doesn't have saber defense
		return qfalse;
	}

	if (defender->health <= 1
		|| PM_InKnockDown(&defender->client->ps)
		|| BG_InRoll(&defender->client->ps, defender->client->ps.legsAnim)
		|| PM_SuperBreakLoseAnim(defender->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(defender->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(defender->client->ps.torsoAnim)
		|| PM_InSpecialJump(defender->client->ps.torsoAnim)
		|| PM_SaberInBounce(defender->client->ps.saberMove)
		|| PM_SaberInKnockaway(defender->client->ps.saberMove)
		|| PM_SaberInMassiveBounce(defender->client->ps.torsoAnim)
		|| PM_SaberInBashedAnim(defender->client->ps.torsoAnim)
		|| PM_SaberInBrokenParry(defender->client->ps.saberMove)
		|| defender->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| defender->client->ps.fd.blockPoints < BLOCKPOINTS_FIVE
		|| defender->client->ps.fd.forcePower < BLOCKPOINTS_FIVE)
	{
		return qfalse;
	}

	if (defender->client->ps.weapon != WP_SABER
		|| defender->client->ps.weapon == WP_NONE
		|| defender->client->ps.weapon == WP_MELEE) //saber not here
	{
		return qfalse;
	}

	if (defender->client->ps.weapon == WP_SABER
		&& defender->client->ps.saberInFlight)
	{
		//saber not currently in use or available.
		return qfalse;
	}

	if (defender->client->buttons & BUTTON_ALT_ATTACK ||
		defender->client->buttons & BUTTON_FORCE_LIGHTNING ||
		defender->client->buttons & BUTTON_FORCEPOWER ||
		defender->client->buttons & BUTTON_FORCE_DRAIN ||
		defender->client->buttons & BUTTON_FORCEGRIP ||
		defender->client->buttons & BUTTON_DASH)
	{
		return qfalse;
	}

	if (WP_SaberAttacking(defender) && defender->r.svFlags & SVF_BOT)
	{
		//bots just randomly parry to make up for them not intelligently parrying.
		return qtrue;
	}

	if (!(defender->client->buttons & BUTTON_BLOCK))
	{
		if (defender->r.svFlags & SVF_BOT)
		{
			//bots just randomly parry to make up for them not intelligently parrying.
			return qtrue;
		}
		return qfalse;
	}
	return qtrue;
}

qboolean manual_meleeblocking(const gentity_t* defender) //Is this guy blocking or not?
{
	const qboolean is_sprinting = ((defender->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING) != 0) ? qtrue : qfalse;

	if (defender->client->ps.weapon == WP_MELEE
		&& !G_IsRidingVehicle(defender) // no melee block stance on a vehicle
		&& (!(defender->client->buttons & BUTTON_WALKING))
		&& defender->client->buttons & BUTTON_BLOCK
		&& !PM_KickMove(defender->client->ps.saberMove)
		&& !PM_KickingAnim(defender->client->ps.torsoAnim)
		&& !PM_KickingAnim(defender->client->ps.legsAnim)
		&& !PM_InRoll(&defender->client->ps)
		&& !PM_InKnockDown(&defender->client->ps)
		&& !PM_RunningAnim(defender->client->ps.legsAnim)
		&& !PM_WalkingAnim(defender->client->ps.legsAnim)
		&& !is_sprinting
		&& !(defender->client->ps.pm_flags & PMF_DUCKED))
	{
		return qtrue;
	}
	return qfalse;
}

qboolean manual_melee_dodging(const gentity_t* defender) //Is this guy dodgeing or not?
{
	if (defender->client->pers.botclass == BCLASS_BOBAFETT || defender->client->pers.botclass == BCLASS_MANDOLORIAN || defender->
		client->pers.botclass == BCLASS_MANDOLORIAN1 || defender->client->pers.botclass == BCLASS_MANDOLORIAN2)
	{
		return qfalse;
	}
	if (!PM_WalkingOrRunningAnim(defender->client->ps.legsAnim)
		&& defender->client->buttons & BUTTON_USE
		&& !(defender->client->buttons & BUTTON_WALKING)
		&& !(defender->client->buttons & BUTTON_BLOCK)
		&& !PM_KickMove(defender->client->ps.saberMove)
		&& !PM_KickingAnim(defender->client->ps.torsoAnim)
		&& !PM_KickingAnim(defender->client->ps.legsAnim)
		&& !PM_InRoll(&defender->client->ps)
		&& !PM_InKnockDown(&defender->client->ps)
		&& !(defender->client->ps.pm_flags & PMF_DUCKED))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean wp_npc_saber_blocking(const gentity_t* defender)
{
	const playerState_t* ps = &defender->client->ps;
	if (ps->weapon != WP_SABER || BG_SabersOff(ps) || ps->saberInFlight
		|| BG_IsAlreadyinTauntAnim(ps->torsoAnim) || ps->fd.forceGripBeingGripped > level.time
		|| PM_SaberInKata(ps->saberMove) || defender->client->NPC_class == CLASS_GUARD || in_camera)
	{
		return qfalse;
	}
	if (defender->health <= 1 || BG_InKnockDown(ps->legsAnim) || BG_InKnockDown(ps->torsoAnim)
		|| PM_InRoll(ps) || PM_SuperBreakLoseAnim(ps->torsoAnim) || PM_SuperBreakWinAnim(ps->torsoAnim)
		|| PM_SaberInSpecialAttack(ps->torsoAnim) || PM_SaberInMassiveBounce(ps->torsoAnim)
		|| PM_SaberInBashedAnim(ps->torsoAnim) || PM_InSpecialJump(ps->torsoAnim)
		|| ps->groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}
	return qtrue;
}

qboolean WP_ComputerSaberistBlocking(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return qfalse;
	}
	if (ent->r.svFlags & SVF_BOT)
	{
		return wp_npc_saber_blocking(ent);
	}
	return (ent->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) != 0 ? qtrue : qfalse;
}

float manual_npc_saberblocking(const gentity_t* defender)
{
	if (!defender || !defender->client)
	{
		return 0.0f;
	}
	if (defender->s.eType == ET_NPC && defender->NPC && !(defender->r.svFlags & SVF_BOT)
		&& !G_ControlledByPlayer(defender))
	{
		return wp_npc_saber_blocking(defender) ? 1.0f : 0.0f;
	}
	if (!(defender->r.svFlags & SVF_BOT))
	{
		return 0.0f;
	}

	if (defender->r.svFlags & SVF_BOT && defender->client->ps.weapon != WP_SABER)
	{
		return 0.0f;
	}

	if (BG_IsAlreadyinTauntAnim(defender->client->ps.torsoAnim))
	{
		return 0.0f;
	}

	if (PM_SaberInKata(defender->client->ps.saberMove))
	{
		return 0.0f;
	}

	if (defender->health <= 1
		|| PM_InKnockDown(&defender->client->ps)
		|| BG_InRoll(&defender->client->ps, defender->client->ps.legsAnim)
		|| PM_SuperBreakLoseAnim(defender->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(defender->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(defender->client->ps.torsoAnim)
		|| PM_InSpecialJump(defender->client->ps.torsoAnim)
		|| PM_SaberInBounce(defender->client->ps.saberMove)
		|| PM_SaberInKnockaway(defender->client->ps.saberMove)
		|| PM_SaberInMassiveBounce(defender->client->ps.torsoAnim)
		|| PM_SaberInBashedAnim(defender->client->ps.torsoAnim)
		|| PM_SaberInBrokenParry(defender->client->ps.saberMove)
		|| defender->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| defender->client->ps.fd.blockPoints < BLOCKPOINTS_FIVE
		|| defender->client->ps.fd.forcePower < BLOCKPOINTS_FIVE)
	{
		return 0.0f;
	}

	if (defender->client->ps.weapon != WP_SABER
		|| defender->client->ps.weapon == WP_NONE
		|| defender->client->ps.weapon == WP_MELEE) //saber not here
	{
		return 0.0f;
	}

	if (defender->client->ps.weapon == WP_SABER
		&& defender->client->ps.saberInFlight)
	{
		//saber not currently in use or available.
		return 0.0f;
	}

	if (defender->client->ps.weapon == WP_SABER && defender->client->ps.saberHolstered)
	{
		//saber not currently in use or available.
		return 0.0f;
	}

	if (PM_SaberInMassiveBounce(defender->client->ps.torsoAnim) || PM_SaberInBashedAnim(defender->client->ps.torsoAnim))
	{
		return 0.0f;
	}

	if (WP_SaberAttacking(defender) && defender->client->ps.saberFatigueChainCount < MISHAPLEVEL_HUDFLASH)
	{
		//bots just randomly parry to make up for them not intelligently parrying.
		return 1.0f;
	}

	return 1.0f;
}

int PlayerCanAbsorbKick(const gentity_t* defender, const vec3_t push_dir) //Can the player absorb a kick
{
	vec3_t p_l_angles = { 0 }, p_l_fwd = { 0 };

	if (!defender || !defender->client)
	{
		//non-humanoids can't absorb kicks.
		return qfalse;
	}

	const qboolean is_holding_block_button = ((defender->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;
	//Normal Blocking (read after the null check, 2026-11-09)
	if (!is_holding_block_button) // Must be holding Block button
	{
		// Not doing any blocking can't absorb kicks.
		return qfalse;
	}

	if (!WalkCheck(defender))
	{
		// runners cant absorb kick
		return qfalse;
	}
	// Cant absorb kick if
	if (defender->health <= 1 // low health (so dead people dont do it)
		|| BG_InKnockDown(defender->client->ps.legsAnim) // In a Knockdown (legs)
		|| BG_InKnockDown(defender->client->ps.torsoAnim) // In a Knockdown (torso)
		|| PM_InRoll(&defender->client->ps) // In a roll
		|| BG_InFlipBack(defender->client->ps.torsoAnim) // Flipping back
		|| PM_SuperBreakLoseAnim(defender->client->ps.torsoAnim) // lost a saber lock
		|| PM_SuperBreakWinAnim(defender->client->ps.torsoAnim) // won a saber lock
		|| PM_SaberInSpecialAttack(defender->client->ps.torsoAnim) // A special saber attack
		|| PM_InSpecialJump(defender->client->ps.torsoAnim) // A Force jump
		|| PM_SaberInBounce(defender->client->ps.saberMove) // Saber is bouncing
		|| PM_SaberInKnockaway(defender->client->ps.saberMove) // Saber is being knocked away
		|| PM_SaberInBrokenParry(defender->client->ps.saberMove) // Your parry got smashed open
		|| PM_KickMove(defender->client->ps.saberMove) // If you are doing a kick / melee / slap
		|| WP_SaberAttacking(defender) // you are saber attacking
		|| PM_InGrappleMove(defender->client->ps.torsoAnim) // Trying to grab
		|| defender->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1
		// No force saber deference (Gunners cant do it at all)
		|| defender->client->ps.eFlags2 & EF2_FLYING // Bobafett flying cant do it
		|| defender->client->ps.groundEntityNum == ENTITYNUM_NONE // Your in the air (jumping).
		|| defender->client->ps.fd.blockPoints < FATIGUE_DODGEING // Less than 35 Block points
		|| defender->client->ps.fd.forcePower < FATIGUE_DODGEING // Less than 35 Force points
		|| defender->client->ps.saberFatigueChainCount >= MISHAPLEVEL_TEN) // Your saber fatigued
	{
		return qfalse;
	}

	VectorSet(p_l_angles, 0, defender->client->ps.viewangles[YAW], 0);
	AngleVectors(p_l_angles, p_l_fwd, NULL, NULL);

	if (DotProduct(p_l_fwd, push_dir) > 0.2f)
	{
		//not hit in the front, can't absorb kick.
		return qfalse;
	}

	return qtrue; // If all that stuff above is clear then you can convert a knockdown in to a stagger
}

int BotCanAbsorbKick(const gentity_t* defender, const vec3_t push_dir) //Can the player absorb a kick
{
	vec3_t p_l_angles = { 0 }, p_l_fwd = { 0 };

	if (!defender || !defender->client)
	{
		//non-humanoids can't absorb kicks.
		return qfalse;
	}

	if (!WalkCheck(defender))
	{
		// runners cant absorb kick
		return qfalse;
	}
	// Cant absorb kick if
	if (defender->health <= 1 // low health (so dead people dont do it)
		|| BG_InKnockDown(defender->client->ps.legsAnim) // In a Knockdown (legs)
		|| BG_InKnockDown(defender->client->ps.torsoAnim) // In a Knockdown (torso)
		|| PM_InRoll(&defender->client->ps) // In a roll
		|| BG_InFlipBack(defender->client->ps.torsoAnim) // Flipping back
		|| PM_SuperBreakLoseAnim(defender->client->ps.torsoAnim) // lost a saber lock
		|| PM_SuperBreakWinAnim(defender->client->ps.torsoAnim) // won a saber lock
		|| PM_SaberInSpecialAttack(defender->client->ps.torsoAnim) // A special saber attack
		|| PM_InSpecialJump(defender->client->ps.torsoAnim) // A Force jump
		|| PM_SaberInBounce(defender->client->ps.saberMove) // Saber is bouncing
		|| PM_SaberInKnockaway(defender->client->ps.saberMove) // Saber is being knocked away
		|| PM_SaberInBrokenParry(defender->client->ps.saberMove) // Your parry got smashed open
		|| PM_KickMove(defender->client->ps.saberMove) // If you are doing a kick / melee / slap
		|| WP_SaberAttacking(defender) // you are saber attacking
		|| PM_InGrappleMove(defender->client->ps.torsoAnim) // Trying to grab
		|| defender->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1
		// No force saber deference (Gunners cant do it at all)
		|| defender->client->ps.eFlags2 & EF2_FLYING // Bobafett flying cant do it
		|| defender->client->ps.groundEntityNum == ENTITYNUM_NONE // Your in the air (jumping).
		|| defender->client->ps.fd.blockPoints < FATIGUE_DODGEING // Less than 35 Block points
		|| defender->client->ps.fd.forcePower < FATIGUE_DODGEING // Less than 35 Force points
		|| defender->client->ps.saberFatigueChainCount >= MISHAPLEVEL_TEN) // Your saber fatigued
	{
		return qfalse;
	}

	VectorSet(p_l_angles, 0, defender->client->ps.viewangles[YAW], 0);
	AngleVectors(p_l_angles, p_l_fwd, NULL, NULL);

	if (DotProduct(p_l_fwd, push_dir) > 0.2f)
	{
		//not hit in the front, can't absorb kick.
		return qfalse;
	}

	return qtrue; // If all that stuff above is clear then you can convert a knockdown in to a stagger
}

// can this NPC take a kick or slap standing, as SP (wp_saber.cpp BotCanAbsorbKick, 2026-12-22): hit from the front, on the
// ground, able to defend with a saber, and not lying, rolling, attacking, kicking, jumping or losing a saber lock. SP asks
// neither for a slow walk nor for block points: a tired NPC only staggers instead of flipping back
static qboolean wp_npc_can_absorb_kick(const gentity_t* defender, const vec3_t push_dir)
{
	vec3_t p_l_angles = { 0 }, p_l_fwd = { 0 };

	if (!defender || !defender->client || defender->s.eType != ET_NPC || !defender->NPC
		|| defender->r.svFlags & SVF_BOT || G_ControlledByPlayer(defender) || WP_NPCCinematicNoBlock(defender))
	{
		return qfalse;
	}

	const playerState_t* ps = &defender->client->ps;

	if (defender->health <= 1
		|| BG_InKnockDown(ps->legsAnim)
		|| BG_InKnockDown(ps->torsoAnim)
		|| PM_InRoll(ps)
		|| BG_InFlipBack(ps->torsoAnim)
		|| PM_SuperBreakLoseAnim(ps->torsoAnim)
		|| PM_SuperBreakWinAnim(ps->torsoAnim)
		|| PM_SaberInSpecialAttack(ps->torsoAnim)
		|| PM_InSpecialJump(ps->torsoAnim)
		|| PM_SaberInBounce(ps->saberMove)
		|| PM_SaberInKnockaway(ps->saberMove)
		|| PM_SaberInBrokenParry(ps->saberMove)
		|| PM_KickMove(ps->saberMove)
		|| WP_SaberAttacking(defender)
		|| PM_InGrappleMove(ps->torsoAnim)
		|| ps->fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1
		|| ps->eFlags2 & EF2_FLYING
		|| ps->groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	VectorSet(p_l_angles, 0, ps->viewangles[YAW], 0);
	AngleVectors(p_l_angles, p_l_fwd, NULL, NULL);

	return DotProduct(p_l_fwd, push_dir) > -0.2f ? qfalse : qtrue; // only from the front
}

float Manual_NPCKickAbsorbing(const gentity_t* defender)
{
	if (!(defender->r.svFlags & SVF_BOT))
	{
		return qfalse;
	}

	if (defender->client->ps.saberFatigueChainCount > MISHAPLEVEL_TEN && (defender->client->ps.fd.forcePower <=
		BLOCKPOINTS_HALF || defender->client->ps.fd.blockPoints <= BLOCKPOINTS_HALF))
	{
		return qfalse;
	}

	if (defender->health <= 1
		|| PM_InKnockDown(&defender->client->ps)
		|| BG_InRoll(&defender->client->ps, defender->client->ps.legsAnim)
		|| PM_SuperBreakLoseAnim(defender->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(defender->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(defender->client->ps.torsoAnim)
		|| PM_InSpecialJump(defender->client->ps.torsoAnim)
		|| PM_SaberInBounce(defender->client->ps.saberMove)
		|| PM_SaberInReturn(defender->client->ps.saberMove)
		|| PM_SaberInKnockaway(defender->client->ps.saberMove)
		|| PM_SaberInBrokenParry(defender->client->ps.saberMove)
		|| PM_SaberInMassiveBounce(defender->client->ps.torsoAnim)
		|| PM_SaberInBashedAnim(defender->client->ps.torsoAnim)
		|| defender->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| defender->client->ps.fd.blockPoints < BLOCKPOINTS_THIRTY
		|| defender->client->ps.fd.forcePower < BLOCKPOINTS_THIRTY
		|| defender->client->ps.userInt3 & 1 << FLAG_FATIGUED)
	{
		return qfalse;
	}

	if (defender->client->ps.weapon != WP_SABER
		|| defender->client->ps.weapon == WP_NONE
		|| defender->client->ps.weapon == WP_MELEE) //saber not here
	{
		return qfalse;
	}

	if (defender->client->ps.weapon == WP_SABER
		&& defender->client->ps.saberInFlight)
	{
		//saber not currently in use or available.
		return qfalse;
	}

	if (defender->client->ps.weapon == WP_SABER
		&& defender->client->ps.saberHolstered)
	{
		//saber not currently in use or available.
		return qfalse;
	}

	if (!WalkCheck(defender))
	{
		//can't block while running.
		return qfalse;
	}

	if (defender->r.svFlags & SVF_BOT)
	{
		return qtrue;
	}

	return qtrue;
}

extern qboolean BG_FullBodyEmoteAnim(int anim);
extern qboolean BG_FullBodyCowerstartAnim(int anim);

qboolean IsSurrendering(const gentity_t* self)
{
	if (self->r.svFlags & SVF_BOT)
	{
		return qfalse;
	}

	if (self->client->ps.weapon != WP_SABER)
	{
		return qfalse;
	}

	if (!BG_FullBodyEmoteAnim(self->client->ps.torsoAnim))
	{
		// Ignore players surrendering
		return qfalse;
	}

	return qtrue;
}

qboolean IsCowering(const gentity_t* self)
{
	if (self->r.svFlags & SVF_BOT)
	{
		return qfalse;
	}

	if (!BG_FullBodyCowerstartAnim(self->client->ps.torsoAnim))
	{
		// Ignore players surrendering
		return qfalse;
	}

	return qtrue;
}

extern qboolean BG_FullBodyRespectAnim(int anim);

qboolean IsRespecting(const gentity_t* self)
{
	if (self->r.svFlags & SVF_BOT)
	{
		return qfalse;
	}

	if (!BG_FullBodyRespectAnim(self->client->ps.torsoAnim))
	{
		// Ignore players surrendering
		return qfalse;
	}

	return qtrue;
}

extern qboolean BG_AnimRequiresResponce(int anim);

qboolean IsAnimRequiresResponce(const gentity_t* self)
{
	if (self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self))
	{
		return qfalse;
	}

	if (!BG_AnimRequiresResponce(self->client->ps.torsoAnim))
	{
		// Ignore players surrendering
		return qfalse;
	}

	return qtrue;
}

// SP WP_SaberMBlockDirection (wp_saber.cpp): the pose by where the hit comes from (behind, then top / middle / bottom and right /
// middle / left), the saber style and the animation style. Generated from SP's code (work\stylemap\posechain.pl).
static void WP_SaberPoseAnim_MBlock(gentity_t* self, const float zdiff, const float rightdot, const qboolean in_front)
{
	if (!in_front && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		switch (self->client->ps.fd.saberAnimLevel)
		{
		case SS_STAFF:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		case SS_DUAL:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		default:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		}
		self->client->ps.weaponTime = Q_irand(300, 600);
	}
	else if (zdiff > -5)
	{
		if (rightdot > 0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B7_TR___, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B6_TR___, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_TR_ALT, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B7_TL___, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B6_TL___, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_TL_ALT, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else if (zdiff > -20)
	{
		if (zdiff < -10)
		{
			//hmm, pretty low, but not low enough to use the low block
		}
		if (rightdot > 0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B7_TR___, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B6_TR___, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_TR_ALT, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B7_TL___, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B6_TL___, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_TL_ALT, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
				//BOTTOM RIGHT
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B7_BR___, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B6_BR___, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B1_BR___, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
				//BOTTOM LEFT
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B7_BL___, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B6_BL___, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_B1_BL___, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
}

// SP WP_SaberBlockNonRandom (wp_saber.cpp): the pose by where the hit comes from (behind, then top / middle / bottom and right /
// middle / left), the saber style and the animation style. Generated from SP's code (work\stylemap\posechain.pl).
static void WP_SaberPoseAnim_NonRandom(gentity_t* self, const float zdiff, const float rightdot, const qboolean in_front)
{
	if (!in_front && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		switch (self->client->ps.fd.saberAnimLevel)
		{
		case SS_STAFF:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		case SS_DUAL:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		default:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		}
		self->client->ps.weaponTime = Q_irand(300, 600);
	}
	else if (zdiff > -5)
	{
		if (rightdot > 0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				if (self->client->NPC_class == CLASS_DESANN)
				{
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_TR_ALT, SETANIM_AFLAG_PACE, 0);
				}
				else
				{
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TR, SETANIM_AFLAG_PACE, 0);
				}
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				if (self->client->NPC_class == CLASS_DESANN)
				{
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_TL_ALT, SETANIM_AFLAG_PACE, 0);
				}
				else
				{
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TL, SETANIM_AFLAG_PACE, 0);
				}
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else if (zdiff > -20)
	{
		if (zdiff < -10)
		{
			//hmm, pretty low, but not low enough to use the low block, so we need to duck
		}
		if (rightdot > 0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TR, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TL, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BR, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BL, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
}

// SP WP_SaberBouncedSaberDirection (wp_saber.cpp): the pose by where the hit comes from (behind, then top / middle / bottom and right /
// middle / left), the saber style and the animation style. Generated from SP's code (work\stylemap\posechain.pl).
static void WP_SaberPoseAnim_Bounce(gentity_t* self, const float zdiff, const float rightdot, const qboolean in_front)
{
	if (!in_front && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		switch (self->client->ps.fd.saberAnimLevel)
		{
		case SS_STAFF:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		case SS_DUAL:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		default:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		}
		self->client->ps.weaponTime = Q_irand(300, 600);
	}
	else if (zdiff > -5)
	{
		if (rightdot > 0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R7_TR_S7, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R6_TR_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R1_TR_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R7_TL_S7, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R6_TL_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R1_TL_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else if (zdiff > -20)
	{
		if (zdiff < -10)
		{
			//hmm, pretty low, but not low enough to use the low block
		}
		if (rightdot > 0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R7_TR_S7, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R6_TR_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R1_TR_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R7_TL_S7, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R6_TL_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R1_TL_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BR, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BL, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
}

// SP WP_SaberFatiguedParryDirection (wp_saber.cpp): the pose by where the hit comes from (behind, then top / middle / bottom and right /
// middle / left), the saber style and the animation style. Generated from SP's code (work\stylemap\posechain.pl).
static void WP_SaberPoseAnim_FatiguedParry(gentity_t* self, const float zdiff, const float rightdot, const qboolean in_front)
{
	if (!in_front && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		switch (self->client->ps.fd.saberAnimLevel)
		{
		case SS_STAFF:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		case SS_DUAL:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		default:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		}
		self->client->ps.weaponTime = Q_irand(300, 600);
	}
	else if (zdiff > -5)
	{
		if (rightdot > 0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V7_TR_S7, SETANIM_AFLAG_PACE, 0); //TOP RIGHT
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V6_TR_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V1_TR_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V7_TL_S7, SETANIM_AFLAG_PACE, 0); //TOP LEFT
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V6_TL_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V1_TL_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V7_T__S7, SETANIM_AFLAG_PACE, 0); //TOP TOP
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V6_T__S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V1_T__S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else if (zdiff > -20)
	{
		if (zdiff < -10)
		{
			//hmm, pretty low, but not low enough to use the low block
		}
		if (rightdot > 0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V7__R_S7, SETANIM_AFLAG_PACE, 0); //TOP RIGHT
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V6__R_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V1__R_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V7__L_S7, SETANIM_AFLAG_PACE, 0); //TOP LEFT
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V6__L_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V1_TL_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V7_T__S7, SETANIM_AFLAG_PACE, 0); //TOP TOP
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V6_T__S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V1_T__S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V7_BR_S7, SETANIM_AFLAG_PACE, 0); //BOTTOM RIGHT
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V6_BR_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V1_BR_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V7_BL_S7, SETANIM_AFLAG_PACE, 0); //BOTTOM LEFT
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V6_BL_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_V1_BL_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
}

// SP wp_saber_block_non_random_missile (wp_saber.cpp): the pose by where the hit comes from (behind, then top / middle / bottom and right /
// middle / left), the saber style and the animation style. Generated from SP's code (work\stylemap\posechain.pl).
static void WP_SaberPoseAnim_NonRandomMissile(gentity_t* self, const float zdiff, const float rightdot, const qboolean in_front)
{
	if (!in_front && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		switch (self->client->ps.fd.saberAnimLevel)
		{
		case SS_STAFF:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		case SS_DUAL:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		default:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		}
		self->client->ps.weaponTime = Q_irand(300, 600);
	}
	else if (zdiff > -5)
	{
		if (rightdot > 0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TR, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TL, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else if (zdiff > -20)
	{
		if (zdiff < -10)
		{
			//hmm, pretty low, but not low enough to use the low block
		}
		if (rightdot > 0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TR, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TL, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BR, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BL, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
}

// SP WP_SaberBlockBolt (wp_saber.cpp): the pose by where the hit comes from (behind, then top / middle / bottom and right /
// middle / left), the saber style and the animation style. Generated from SP's code (work\stylemap\posechain.pl).
// SJE 2026-12-02 (as SP, MD9 WP_SaberBlockBolt_AMD): a saber blocking a blaster bolt in front of him uses the
// BOTH_BOLT_BLOCK_ anims, by where the bolt comes in (high / middle / low, right / left / middle) and the style: SS_FAST /
// SS_MEDIUM / SS_STRONG two-handed, SS_DESANN / SS_TAVION / SS_BLASTER one-handed (SS_BLASTER: the pistol in the other
// hand), SS_DUAL and SS_STAFF their own. The two-handed and one-handed styles keep BOTH_SABER_BLOCKBOLT for a bolt
// straight at them (SS_BLASTER has its own). -1 = the usual block (from behind, or the model lacks the anim)
static const int saberBoltBlockAnims[4][7] =
{ // TOP_RIGHT, TOP_LEFT, TOP_MIDDLE, MIDDLE_RIGHT, MIDDLE_LEFT, BOTTOM_RIGHT, BOTTOM_LEFT
	{ BOTH_BOLT_BLOCK_TWO_HAND_TOP_RIGHT, BOTH_BOLT_BLOCK_TWO_HAND_TOP_LEFT, BOTH_BOLT_BLOCK_TWO_HAND_TOP_MIDDLE, BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_RIGHT, BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_LEFT, BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_RIGHT, BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_LEFT }, // TWO_HAND
	{ BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT, BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT, BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE, BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT, BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT, BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT, BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT }, // SINGLE_HAND
	{ BOTH_BOLT_BLOCK_DUAL_TOP_RIGHT, BOTH_BOLT_BLOCK_DUAL_TOP_LEFT, BOTH_BOLT_BLOCK_DUAL_TOP_MIDDLE, BOTH_BOLT_BLOCK_DUAL_MIDDLE_RIGHT, BOTH_BOLT_BLOCK_DUAL_MIDDLE_LEFT, BOTH_BOLT_BLOCK_DUAL_BOTTOM_RIGHT, BOTH_BOLT_BLOCK_DUAL_BOTTOM_LEFT }, // DUAL
	{ BOTH_BOLT_BLOCK_STAFF_TOP_RIGHT, BOTH_BOLT_BLOCK_STAFF_TOP_LEFT, BOTH_BOLT_BLOCK_STAFF_TOP_MIDDLE, BOTH_BOLT_BLOCK_STAFF_MIDDLE_RIGHT, BOTH_BOLT_BLOCK_STAFF_MIDDLE_LEFT, BOTH_BOLT_BLOCK_STAFF_BOTTOM_RIGHT, BOTH_BOLT_BLOCK_STAFF_BOTTOM_LEFT }, // STAFF
};

static int WP_SaberBoltBlockAnim(const gentity_t* self, const float zdiff, const float rightdot, const qboolean in_front)
{
	const int style = self->client->ps.fd.saberAnimLevel;
	int fam = 1;
	int slot = 0;
	int anim = 0;
	// SJE 2026-12-03: the model (game/bg_modelanims.h). A model group with its own single hand bolt blocks (Yoda)
	// blocks with them in every one handed style, as SP
	const char* model = self->client->modelname;
	const qboolean model_blocks = BG_ModelSaberAnim(model, BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE) >= 0 ? qtrue : qfalse;

	if (!in_front)
	{
		return -1;
	}
	switch (style)
	{
	case SS_FAST:
	case SS_MEDIUM:
	case SS_STRONG:
		fam = model_blocks ? 1 : 0;
		break;
	case SS_DUAL:
		fam = 2;
		break;
	case SS_STAFF:
		fam = 3;
		break;
	default: // SS_DESANN, SS_TAVION, SS_BLASTER
		fam = 1;
		break;
	}
	if (zdiff > -5)
	{
		slot = rightdot > 0.3f ? 0 : rightdot < -0.3f ? 1 : 2;
	}
	else if (zdiff > -20)
	{
		slot = rightdot > 0.1f ? 3 : rightdot < -0.1f ? 4 : 2;
	}
	else
	{
		slot = rightdot >= 0 ? 5 : 6;
	}
	if (slot == 2 && fam <= 1 && style != SS_BLASTER && !model_blocks)
	{
		return -1; // straight at him: BOTH_SABER_BLOCKBOLT, as before (Yoda uses his own)
	}
	anim = saberBoltBlockAnims[fam][slot];
	if (model_blocks)
	{
		const int model_anim = BG_ModelSaberAnim(model, anim); // SJE 2026-12-03: Yoda's own bolt blocks, as SP
		if (model_anim >= 0 && BG_HasAnimation(self->localAnimIndex, model_anim))
		{
			return model_anim;
		}
	}
	return BG_HasAnimation(self->localAnimIndex, anim) ? anim : -1;
}

static void WP_SaberPoseAnim_BlockBolt(gentity_t* self, const float zdiff, const float rightdot, const qboolean in_front)
{
	const int bolt_anim = WP_SaberBoltBlockAnim(self, zdiff, rightdot, in_front);

	if (bolt_anim >= 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, bolt_anim, SETANIM_AFLAG_PACE, 0); // SJE 2026-12-02: the BOTH_BOLT_BLOCK_ anims
	}
	else if (!in_front && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		switch (self->client->ps.fd.saberAnimLevel)
		{
		case SS_STAFF:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		case SS_DUAL:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		default:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		}
		self->client->ps.weaponTime = Q_irand(300, 600);
	}
	else if (zdiff > -5)
	{
		if (rightdot > 0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R7_TR_S7, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R6_TR_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R1_TR_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
		}
		else if (rightdot < -0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R7_TL_S7, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R6_TL_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R1_TL_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_SABER_BLOCKBOLT, SETANIM_AFLAG_PACE, 0);
				break;
			}
		}
	}
	else if (zdiff > -20)
	{
		if (zdiff < -10)
		{
			//hmm, pretty low, but not low enough to use the low block
		}
		if (rightdot > 0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R7_TR_S7, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R6_TR_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R1_TR_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
		}
		else if (rightdot < -0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R7_TL_S7, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R6_TL_S6, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_R1_TL_S1, SETANIM_AFLAG_PACE, 0);
				break;
			}
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_K6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_SABER_BLOCKBOLT, SETANIM_AFLAG_PACE, 0);
				break;
			}
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BR, SETANIM_AFLAG_PACE, 0);
				break;
			}
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BL, SETANIM_AFLAG_PACE, 0);
				break;
			}
		}
	}
}

qboolean WP_SaberMBlockDirection(gentity_t* self, vec3_t hitloc, const qboolean missileBlock)
{
	vec3_t diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	vec3_t cl_eye = { 0 };
	const qboolean inFront = InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, -0.7f);

	VectorCopy(self->client->ps.origin, cl_eye);
	cl_eye[2] += self->client->ps.viewheight;
	VectorSubtract(hitloc, cl_eye, diff);
	diff[2] = 0;
	VectorNormalize(diff);
	fwdangles[1] = self->client->ps.viewangles[1];
	// Ultimately we might care if the shot was ahead or behind, but for now, just quadrant is fine.
	AngleVectors(fwdangles, NULL, right, NULL);
	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - cl_eye[2];

	if (self->client->ps.weaponstate == WEAPON_DROPPING ||
		self->client->ps.weaponstate == WEAPON_RAISING)
	{
		//don't block
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (PM_SaberInAttack(self->client->ps.saberMove) ||
		PM_SuperBreakLoseAnim(self->client->ps.torsoAnim) ||
		PM_SuperBreakWinAnim(self->client->ps.torsoAnim) ||
		PM_SaberInBrokenParry(self->client->ps.saberMove) ||
		PM_SaberInKnockaway(self->client->ps.saberMove) ||
		BG_InRoll(&self->client->ps, self->client->ps.legsAnim))
	{
		//don't block
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		// can't block in a stagger animation
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (self->client->ps.fd.blockPoints <= BLOCKPOINTS_FAIL || self->client->ps.fd.forcePower <= BLOCKPOINTS_DANGER)
	{
		return qfalse;
	}

	// SJE SP master: the pose comes from SP's chain (SP's region thresholds and weaponTime)
	WP_SaberPoseAnim_MBlock(self, zdiff, rightdot, inFront);
	if (!inFront && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		self->client->ps.saberBlocked = BLOCKED_BACK;
	}

	if (missileBlock)
	{
		self->client->ps.saberBlocked = WP_MissileBlockForBlock(self->client->ps.saberBlocked);
		self->client->ps.weaponTime = Q_irand(300, 600);
	}

	if (/*self->r.svFlags & SVF_BOT &&*/ self->client->ps.saberBlocked != BLOCKED_NONE)
	{
		const int parryReCalcTime = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time + parryReCalcTime)
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + parryReCalcTime;
		}
	}

	self->client->ps.userInt3 &= ~(1 << FLAG_PREBLOCK);
	return qtrue;
}

qboolean WP_SaberBlockNonRandom(gentity_t* self, vec3_t hitloc, const qboolean missileBlock)
{
	vec3_t diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	vec3_t cl_eye = { 0 };
	const qboolean inFront = InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, -0.7f);

	VectorCopy(self->client->ps.origin, cl_eye);
	cl_eye[2] += self->client->ps.viewheight;
	VectorSubtract(hitloc, cl_eye, diff);
	diff[2] = 0;
	VectorNormalize(diff);
	fwdangles[1] = self->client->ps.viewangles[1];
	// Ultimately we might care if the shot was ahead or behind, but for now, just quadrant is fine.
	AngleVectors(fwdangles, NULL, right, NULL);
	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - cl_eye[2];

	if (self->client->ps.weaponstate == WEAPON_DROPPING ||
		self->client->ps.weaponstate == WEAPON_RAISING)
	{
		//don't block
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (PM_SaberInAttack(self->client->ps.saberMove) ||
		PM_SuperBreakLoseAnim(self->client->ps.torsoAnim) ||
		PM_SuperBreakWinAnim(self->client->ps.torsoAnim) ||
		PM_SaberInBrokenParry(self->client->ps.saberMove) ||
		PM_SaberInKnockaway(self->client->ps.saberMove) ||
		BG_InRoll(&self->client->ps, self->client->ps.legsAnim))
	{
		//don't block
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		// can't block in a stagger animation
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (self->client->ps.fd.blockPoints <= BLOCKPOINTS_FAIL || self->client->ps.fd.forcePower <= BLOCKPOINTS_DANGER)
	{
		return qfalse;
	}

	// SJE SP master: the pose comes from SP's chain (SP's region thresholds and weaponTime)
	WP_SaberPoseAnim_NonRandom(self, zdiff, rightdot, inFront);
	if (!inFront && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		self->client->ps.saberBlocked = BLOCKED_BACK;
	}

	if (missileBlock)
	{
		self->client->ps.saberBlocked = WP_MissileBlockForBlock(self->client->ps.saberBlocked);
		self->client->ps.weaponTime = Q_irand(300, 600);
	}

	if (self->client->ps.saberBlocked != BLOCKED_NONE)
	{
		const int parryReCalcTime = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time + parryReCalcTime)
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + parryReCalcTime;
		}
	}

	self->client->ps.userInt3 &= ~(1 << FLAG_PREBLOCK);
	return qtrue;
}

// SP WP_SaberParryNonRandom (wp_saber.cpp): the pose by where the hit comes from (behind, then top / middle / bottom and right /
// middle / left), the saber style and the animation style. Generated from SP's code (work\stylemap\posechain.pl).
static void WP_SaberPoseAnim_ParryNonRandom(gentity_t* self, const float zdiff, const float rightdot, const qboolean in_front)
{
	if (!in_front && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		switch (self->client->ps.fd.saberAnimLevel)
		{
		case SS_STAFF:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		case SS_DUAL:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		default:
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_B_, SETANIM_AFLAG_PACE, 0);
			break;
		}
		self->client->ps.weaponTime = Q_irand(300, 600);
	}
	else if (zdiff > -5)
	{
		if (rightdot > 0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TR, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.3)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TL, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else if (zdiff > -20)
	{
		if (zdiff < -10)
		{
			//hmm, pretty low, but not low enough to use the low block, so we need to duck
		}
		if (rightdot > 0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TR, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else if (rightdot < -0.1)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_TL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_TL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_TL, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_T_, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_T_, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_T_, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BR, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BR, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BR, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
		else
		{
			switch (self->client->ps.fd.saberAnimLevel)
			{
			case SS_STAFF:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P7_S7_BL, SETANIM_AFLAG_PACE, 0);
				break;
			case SS_DUAL:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P6_S6_BL, SETANIM_AFLAG_PACE, 0);
				break;
			default:
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, BOTH_P1_S1_BL, SETANIM_AFLAG_PACE, 0);
				break;
			}
			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}
}

// SP WP_SaberParryNonRandom: the parry pose when stunned (AnimateStun) or blocking a thrown saber - always plays (no
// "can't block now" checks) and a wider front (-0.6)
qboolean WP_SaberParryNonRandom(gentity_t* self, vec3_t hitloc, const qboolean missileBlock)
{
	vec3_t diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	vec3_t cl_eye = { 0 };
	const qboolean inFront = InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, -0.6f);

	VectorCopy(self->client->ps.origin, cl_eye);
	cl_eye[2] += self->client->ps.viewheight;
	VectorSubtract(hitloc, cl_eye, diff);
	diff[2] = 0;
	VectorNormalize(diff);
	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, NULL, right, NULL);
	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - cl_eye[2];

	WP_SaberPoseAnim_ParryNonRandom(self, zdiff, rightdot, inFront);

	if (missileBlock)
	{
		self->client->ps.saberBlocked = WP_MissileBlockForBlock(self->client->ps.saberBlocked);
		self->client->ps.weaponTime = Q_irand(300, 600);
	}

	if (self->client->ps.saberBlocked != BLOCKED_NONE)
	{
		const int parryReCalcTime = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time + parryReCalcTime)
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + parryReCalcTime;
		}
	}

	self->client->ps.userInt3 &= ~(1 << FLAG_PREBLOCK);
	return qtrue;
}

qboolean WP_SaberBouncedSaberDirection(gentity_t* self, vec3_t hitloc, const qboolean missileBlock)
{
	vec3_t diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	vec3_t cl_eye = { 0 };
	const qboolean inFront = InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, -0.7f);

	VectorCopy(self->client->ps.origin, cl_eye);
	cl_eye[2] += self->client->ps.viewheight;
	VectorSubtract(hitloc, cl_eye, diff);
	diff[2] = 0;
	VectorNormalize(diff);
	fwdangles[1] = self->client->ps.viewangles[1];
	// Ultimately we might care if the shot was ahead or behind, but for now, just quadrant is fine.
	AngleVectors(fwdangles, NULL, right, NULL);
	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - cl_eye[2];

	if (self->client->ps.weaponstate == WEAPON_DROPPING ||
		self->client->ps.weaponstate == WEAPON_RAISING)
	{
		//don't block
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (PM_SaberInAttack(self->client->ps.saberMove) ||
		PM_SuperBreakLoseAnim(self->client->ps.torsoAnim) ||
		PM_SuperBreakWinAnim(self->client->ps.torsoAnim) ||
		PM_SaberInBrokenParry(self->client->ps.saberMove) ||
		PM_SaberInKnockaway(self->client->ps.saberMove) ||
		BG_InRoll(&self->client->ps, self->client->ps.legsAnim))
	{
		//don't block
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		// can't block in a stagger animation
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (self->client->ps.fd.blockPoints <= BLOCKPOINTS_FAIL || self->client->ps.fd.forcePower <= BLOCKPOINTS_DANGER)
	{
		return qfalse;
	}

	// SJE SP master: the pose comes from SP's chain (SP's region thresholds and weaponTime)
	WP_SaberPoseAnim_Bounce(self, zdiff, rightdot, inFront);
	if (!inFront && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		self->client->ps.saberBlocked = BLOCKED_BACK;
	}

	if (missileBlock)
	{
		self->client->ps.saberBlocked = WP_MissileBlockForBlock(self->client->ps.saberBlocked);
		self->client->ps.weaponTime = Q_irand(300, 600);
	}

	if (self->r.svFlags & SVF_BOT && self->client->ps.saberBlocked != BLOCKED_NONE)
	{
		const int parryReCalcTime = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time + parryReCalcTime)
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + parryReCalcTime;
		}
	}

	self->client->ps.userInt3 &= ~(1 << FLAG_PREBLOCK);
	return qtrue;
}

qboolean WP_SaberFatiguedParryDirection(gentity_t* self, vec3_t hitloc, const qboolean missileBlock)
{
	vec3_t diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	vec3_t cl_eye = { 0 };
	const qboolean inFront = InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, -0.7f);

	VectorCopy(self->client->ps.origin, cl_eye);
	cl_eye[2] += self->client->ps.viewheight;
	VectorSubtract(hitloc, cl_eye, diff);
	diff[2] = 0;
	VectorNormalize(diff);
	fwdangles[1] = self->client->ps.viewangles[1];
	// Ultimately we might care if the shot was ahead or behind, but for now, just quadrant is fine.
	AngleVectors(fwdangles, NULL, right, NULL);
	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - cl_eye[2];

	if (self->client->ps.weaponstate == WEAPON_DROPPING ||
		self->client->ps.weaponstate == WEAPON_RAISING)
	{
		//don't block
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (PM_SaberInAttack(self->client->ps.saberMove) ||
		PM_SuperBreakLoseAnim(self->client->ps.torsoAnim) ||
		PM_SuperBreakWinAnim(self->client->ps.torsoAnim) ||
		PM_SaberInBrokenParry(self->client->ps.saberMove) ||
		PM_SaberInKnockaway(self->client->ps.saberMove) ||
		BG_InRoll(&self->client->ps, self->client->ps.legsAnim))
	{
		//don't block
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		// can't block in a stagger animation
		if (self->health > 0
			&& self->r.svFlags & SVF_BOT
			&& self->client->ps.weapon == WP_SABER)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (self->client->ps.fd.blockPoints <= BLOCKPOINTS_FAIL || self->client->ps.fd.forcePower <= BLOCKPOINTS_DANGER)
	{
		return qfalse;
	}

	// SJE SP master: the pose comes from SP's chain (SP's region thresholds and weaponTime)
	WP_SaberPoseAnim_FatiguedParry(self, zdiff, rightdot, inFront);
	if (!inFront && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		self->client->ps.saberBlocked = BLOCKED_BACK;
	}

	if (missileBlock)
	{
		self->client->ps.saberBlocked = WP_MissileBlockForBlock(self->client->ps.saberBlocked);
		self->client->ps.weaponTime = Q_irand(300, 600);
	}

	if (self->r.svFlags & SVF_BOT && self->client->ps.saberBlocked != BLOCKED_NONE)
	{
		const int parryReCalcTime = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time + parryReCalcTime)
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + parryReCalcTime;
		}
	}

	self->client->ps.userInt3 &= ~(1 << FLAG_PREBLOCK);
	return qtrue;
}

// missile blocks
static qboolean WP_BotFallbackBlock(gentity_t* self)
{
	return (self->health > 0 &&
		(self->r.svFlags & SVF_BOT) &&
		self->client->ps.weapon == WP_SABER);
}

// ============================================================
//  MAIN FUNCTION (CLEANED)
// ============================================================

qboolean wp_saber_block_non_random_missile(gentity_t* self, vec3_t hitloc, const qboolean missileBlock)
{
	if (!self || !self->client || !hitloc)
		return qfalse;

	// Compute directional info
	vec3_t cl_eye = { 0 }, diff = { 0 }, right = { 0 }, fwdangles = { 0 };
	VectorCopy(self->client->ps.origin, cl_eye);
	cl_eye[2] += self->client->ps.viewheight;

	VectorSubtract(hitloc, cl_eye, diff);
	const float zdiff = diff[2];
	diff[2] = 0;
	VectorNormalize(diff);

	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, NULL, right, NULL);

	const float rightdot = DotProduct(right, diff);
	const qboolean inFront = InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, -0.7f);

	// Cannot block during weapon raise/drop
	if (self->client->ps.weaponstate == WEAPON_DROPPING ||
		self->client->ps.weaponstate == WEAPON_RAISING)
	{
		return WP_BotFallbackBlock(self);
	}

	// Cannot block during attack, superbreak, broken parry, knockaway, roll
	if (PM_SaberInAttack(self->client->ps.saberMove) ||
		PM_SuperBreakLoseAnim(self->client->ps.torsoAnim) ||
		PM_SuperBreakWinAnim(self->client->ps.torsoAnim) ||
		PM_SaberInBrokenParry(self->client->ps.saberMove) ||
		PM_SaberInKnockaway(self->client->ps.saberMove) ||
		BG_InRoll(&self->client->ps, self->client->ps.legsAnim))
	{
		return WP_BotFallbackBlock(self);
	}

	// Cannot block during massive bounce or bashed
	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) ||
		PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return WP_BotFallbackBlock(self);
	}

	// Must have block points and force
	if (self->client->ps.fd.blockPoints <= BLOCKPOINTS_FAIL ||
		self->client->ps.fd.forcePower <= BLOCKPOINTS_DANGER)
	{
		return qfalse;
	}

	// ============================================================
	//  BLOCK DIRECTION SELECTION
	// ============================================================

	// SJE SP master: the pose comes from SP's chain (SP's region thresholds and weaponTime)
	WP_SaberPoseAnim_NonRandomMissile(self, zdiff, rightdot, inFront);
	if (!inFront)
	{
		self->client->ps.saberBlocked = BLOCKED_BACK;
	}

	if (missileBlock)
	{
		self->client->ps.saberBlocked =
			WP_MissileBlockForBlock(self->client->ps.saberBlocked);

		self->client->ps.weaponTime = Q_irand(300, 600);
	}

	// Bot parry timing
	if ((self->r.svFlags & SVF_BOT) &&
		self->client->ps.saberBlocked != BLOCKED_NONE)
	{
		const int t = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time + t)
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + t;
	}

	self->client->ps.userInt3 &= ~(1 << FLAG_PREBLOCK);
	return qtrue;
}

qboolean WP_SaberBlockBolt(gentity_t* self, vec3_t hitloc, const qboolean missileBlock)
{
	vec3_t diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	vec3_t cl_eye = { 0 };
	const qboolean inFront = InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, -0.7f);

	VectorCopy(self->client->ps.origin, cl_eye);
	cl_eye[2] += self->client->ps.viewheight;
	VectorSubtract(hitloc, cl_eye, diff);
	diff[2] = 0;
	VectorNormalize(diff);
	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, NULL, right, NULL);
	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - cl_eye[2];

	if (self->client->ps.weaponstate == WEAPON_DROPPING || self->client->ps.weaponstate == WEAPON_RAISING)
	{
		return self->health > 0 && (self->r.svFlags & SVF_BOT || self->s.eType == ET_NPC)
			&& self->client->ps.weapon == WP_SABER ? qtrue : qfalse;
	}
	if (PM_SaberInAttack(self->client->ps.saberMove) || PM_SuperBreakLoseAnim(self->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(self->client->ps.torsoAnim) || PM_SaberInBrokenParry(self->client->ps.saberMove)
		|| PM_SaberInKnockaway(self->client->ps.saberMove) || BG_InRoll(&self->client->ps, self->client->ps.legsAnim)
		|| BG_InKnockDown(self->client->ps.legsAnim) || BG_InKnockDown(self->client->ps.torsoAnim)
		|| PM_InKnockDown(&self->client->ps))
	{
		return qfalse;
	}
	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return qfalse;
	}
	if (self->client->ps.fd.blockPoints <= BLOCKPOINTS_FAIL)
	{
		return qfalse;
	}

	// SJE SP master: the pose comes from SP's chain (SP's region thresholds and weaponTime)
	WP_SaberPoseAnim_BlockBolt(self, zdiff, rightdot, inFront);
	if (!inFront && self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] >= FORCE_LEVEL_1)
	{
		self->client->ps.saberBlocked = BLOCKED_BACK;
	}

	if (missileBlock)
	{
		self->client->ps.saberBlocked = WP_MissileBlockForBlock(self->client->ps.saberBlocked);
		self->client->ps.weaponTime = Q_irand(300, 600);
	}

	if ((self->r.svFlags & SVF_BOT || (self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self)))
		&& self->client->ps.saberBlocked != BLOCKED_NONE)
	{
		const int parryReCalcTime = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time + parryReCalcTime)
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + parryReCalcTime;
		}
	}

	self->client->ps.userInt3 &= ~(1 << FLAG_PREBLOCK);
	return qtrue;
}

extern float Q_clamp(float min, float value, float max);

qboolean WP_SaberCanBlockThrownSaber(gentity_t* self, vec3_t point, qboolean projectile)
{
	if (!self || !self->client || !point)
	{
		return qfalse;
	}

	// Must be manually blocking unless bot fallback applies
	if (!(((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)))
	{
		// Bots get a simplified fallback: if saber is active, they can block
		if (self->r.svFlags & SVF_BOT)
		{
			return manual_saberblocking(self) ? qtrue : qfalse;
		}
		return qfalse;
	}

	// Cannot block while in broken parry
	if (PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		return qfalse;
	}

	// Saber must be in hand
	if (!self->client->ps.saberEntityNum)
	{
		return qfalse;
	}

	// Saber must be active
	if (BG_SabersOff(&self->client->ps))
	{
		return qfalse;
	}

	// Must be using a saber
	if (self->client->ps.weapon != WP_SABER)
	{
		return qfalse;
	}

	// Cannot block while saber is thrown (your own saber in flight)
	if (self->client->ps.saberInFlight)
	{
		return qfalse;
	}

	// If this is a projectile (thrown saber / missile), run the non-random block logic
	if (projectile == qtrue)
	{
		// This function actually plays the block anim and sets saberBlocked.
		return wp_saber_block_non_random_missile(self, point, qtrue);
	}

	// Non-projectile case: allowed to block, let higher-level code decide anim
	return qtrue;
}

qboolean HasSetSaberOnly(void)
{
	int i = 0;
	int w_disable = 0;

	if (level.gametype == GT_JEDIMASTER)
	{
		//set to 0
		return qfalse;
	}

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		w_disable = g_duelWeaponDisable.integer;
	}
	else
	{
		w_disable = g_weaponDisable.integer;
	}

	while (i < WP_NUM_WEAPONS)
	{
		if (!(WP_MASK_HAS(w_disable, i)) &&
			i != WP_SABER && i != WP_NONE)
		{
			return qfalse;
		}

		i++;
	}

	return qtrue;
}

//additional kick code used by NPCs to choice kick moves.
extern float G_GroundDistance(const gentity_t* self);
extern qboolean G_CheckEnemyPresence(int dir, float radius);

static saberMoveName_t G_ChooseAutoKick(const gentity_t* self, const gentity_t* enemy, const qboolean inAir)
{
	vec3_t v_fwd = { 0 };
	vec3_t v_rt = { 0 };
	vec3_t enemy_dir = { 0 };
	vec3_t fwd_angs = { 0 };
	saberMoveName_t kick_move = LS_NONE;
	if (!self || !self->client)
	{
		return LS_NONE;
	}
	if (!enemy)
	{
		return LS_NONE;
	}
	/*if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return LS_NONE;
	}*/
	VectorSet(fwd_angs, 0, self->client->ps.viewangles[YAW], 0);
	VectorSubtract(enemy->r.currentOrigin, self->r.currentOrigin, enemy_dir);
	VectorNormalize(enemy_dir); //not necessary, I guess, but doesn't happen often
	AngleVectors(fwd_angs, v_fwd, v_rt, NULL);
	const float f_dot = DotProduct(enemy_dir, v_fwd);
	const float r_dot = DotProduct(enemy_dir, v_rt);
	if (fabs(r_dot) > 0.5f && fabs(f_dot) < 0.5f)
	{
		//generally to one side
		if (r_dot > 0)
		{
			//kick right
			if (self->client->ps.weapon == WP_SABER && !BG_SabersOff(&self->client->ps))
			{
				kick_move = LS_SLAP_R;
			}
			else
			{
				kick_move = LS_KICK_R;
			}
		}
		else
		{
			//kick left
			if (self->client->ps.weapon == WP_SABER && !BG_SabersOff(&self->client->ps))
			{
				kick_move = LS_SLAP_L;
			}
			else
			{
				kick_move = LS_KICK_L;
			}
		}
	}
	else if (fabs(f_dot) > 0.5f && fabs(r_dot) < 0.5f)
	{
		//generally in front or behind us
		if (f_dot > 0)
		{
			//kick fwd
			if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && self->client->ps.weapon == WP_SABER && !
				BG_SabersOff(&self->client->ps))
			{
				kick_move = LS_KICK_F2;
			}
			else
			{
				kick_move = LS_KICK_F;
			}
		}
		else
		{
			//kick back
			if (PM_CrouchingAnim(self->client->ps.legsAnim))
			{
				kick_move = LS_KICK_B3;
			}
			else
			{
				kick_move = LS_KICK_B;
			}
		}
	}
	else
	{
		//diagonal to us, kick would miss
	}
	if (kick_move != LS_NONE && inAir)
	{
		//have a valid one to do
		if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			//if in air, convert kick to an in-air kick
			const float g_dist = G_GroundDistance(self);
			//let's only allow air kicks if a certain distance from the ground
			//it's silly to be able to do them right as you land.
			//also looks wrong to transition from a non-complete flip anim...
			if ((!PM_FlippingAnim(self->client->ps.legsAnim) || self->client->ps.legsTimer <= 0) &&
				g_dist > 64.0f && //strict minimum
				g_dist > -self->client->ps.velocity[2] - 64.0f)
				//make sure we are high to ground relative to downward velocity as well
			{
				switch (kick_move)
				{
				case LS_KICK_F:
					kick_move = LS_KICK_F_AIR;
					break;
				case LS_KICK_F2:
					kick_move = LS_KICK_F_AIR2;
					break;
				case LS_KICK_B:
					kick_move = LS_KICK_B_AIR;
					break;
				case LS_KICK_B2:
					kick_move = LS_KICK_B_AIR;
					break;
				case LS_KICK_B3:
					kick_move = LS_KICK_B_AIR;
					break;
				case LS_SLAP_R:
					kick_move = LS_KICK_R_AIR;
					break;
				case LS_SMACK_R:
					kick_move = LS_KICK_R_AIR;
					break;
				case LS_KICK_R:
					kick_move = LS_KICK_R_AIR;
					break;
				case LS_SLAP_L:
					kick_move = LS_KICK_L_AIR;
					break;
				case LS_SMACK_L:
					kick_move = LS_KICK_L_AIR;
					break;
				case LS_KICK_L:
					kick_move = LS_KICK_L_AIR;
					break;
				default: //oh well, can't do any other kick move while in-air
					kick_move = LS_NONE;
					break;
				}
			}
			else
			{
				//leave it as a normal kick unless we're too high up
				if (g_dist > 128.0f || self->client->ps.velocity[2] >= 0)
				{
					//off ground, but too close to ground
					kick_move = LS_NONE;
				}
			}
		}
	}
	return kick_move;
}

static void G_StartAutoKick(gentity_t* self, const saberMoveName_t kick_move)
{
	const int kick_anim = saberMoveData[kick_move].animToUse;
	if (kick_anim != -1)
	{
		G_SetAnim(self, NULL, SETANIM_BOTH, kick_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		self->client->ps.weaponTime = self->client->ps.legsTimer;
		self->client->ps.saberMove = kick_move;
	}
}

saberMoveName_t G_PickAutoKick(gentity_t* self, const gentity_t* enemy)
{
	const saberMoveName_t kick_move = G_ChooseAutoKick(self, enemy, qtrue);
	if (kick_move != LS_NONE)
	{
		G_StartAutoKick(self, kick_move);
	}
	return kick_move;
}

static qboolean G_KickFoe(const gentity_t* self, const gentity_t* ent)
{
	if (ent->s.number < MAX_CLIENTS && self->s.number < MAX_CLIENTS)
	{
		return ent->client->sess.sessionTeam == TEAM_SPECTATOR || level.gametype >= GT_TEAM && OnSameTeam(self, ent)
			? qfalse
			: qtrue;
	}
	return ent->client->playerTeam == self->client->playerTeam ? qfalse : qtrue;
}

saberMoveName_t G_PickAutoMultiKick(gentity_t* self, const qboolean allowSingles, const qboolean storeMove)
{
	static int entity_list[MAX_GENTITIES];

	if (!self || !self->client)
	{
		return LS_NONE;
	}
	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return LS_NONE;
	}

	const float half_width = self->r.maxs[0] * 1.5f;
	const float radius = half_width * 2.0f + STAFF_KICK_RANGE + 24.0f;
	vec3_t mins, maxs;
	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - radius;
		maxs[i] = self->r.currentOrigin[i] + radius;
	}
	const int num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	saberMoveName_t best_kick = LS_NONE;
	float best_dist_to_ent = Q3_INFINITE;
	int enemies_front = 0, enemies_back = 0, enemies_right = 0, enemies_left = 0, enemies_spin = 0;

	for (int e = 0; e < num_listed_entities; e++)
	{
		const gentity_t* ent = &g_entities[entity_list[e]];
		if (ent == self || !ent->inuse || !ent->client || ent->health <= 0 || ent->r.ownerNum == self->s.number
			|| !G_KickFoe(self, ent))
		{
			continue;
		}

		const float dist_to_ent = DistanceSquared(ent->r.currentOrigin, self->r.currentOrigin);
		if (dist_to_ent > radius * radius)
		{
			continue;
		}

		const saberMoveName_t selected_kick = G_ChooseAutoKick(self, ent, qfalse);
		switch (selected_kick)
		{
		case LS_KICK_F:
		case LS_KICK_F2:
			enemies_front++;
			break;
		case LS_KICK_B:
		case LS_KICK_B3:
			enemies_back++;
			break;
		case LS_KICK_R:
			enemies_right++;
			break;
		case LS_KICK_L:
			enemies_left++;
			break;
		default:
			if (selected_kick != LS_NONE)
			{
				enemies_spin++;
			}
			break;
		}
		if (allowSingles && selected_kick != LS_NONE && dist_to_ent < best_dist_to_ent)
		{
			best_dist_to_ent = dist_to_ent;
			best_kick = selected_kick;
		}
	}

	const qboolean vader = self->s.eType == ET_NPC || self->NPC ? self->client->NPC_class == CLASS_VADER
		: self->client->pers.botclass == BCLASS_VADER;
	saberMoveName_t kick_move = LS_NONE;
	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		if (enemies_front && enemies_back && enemies_front + enemies_back - (enemies_right + enemies_left) > 1)
		{
			kick_move = vader ? LS_KICK_F : LS_KICK_BF;
		}
		else if (enemies_right && enemies_left && enemies_right + enemies_left - (enemies_front + enemies_back) > 1)
		{
			kick_move = vader ? LS_KICK_R : LS_KICK_RL;
		}
		else if ((enemies_front || enemies_back) && (enemies_right || enemies_left) || enemies_spin > 1)
		{
			kick_move = vader ? LS_KICK_SWEEP : LS_KICK_S;
		}
	}
	if (kick_move == LS_NONE)
	{
		kick_move = best_kick;
	}
	if (kick_move != LS_NONE && storeMove)
	{
		G_StartAutoKick(self, kick_move);
	}
	return kick_move;
}

void G_AdjustAnglesForBFKick(gentity_t* self)
{
	static int entity_list[MAX_GENTITIES];
	if (!self || !self->client || self->health <= 0 || self->client->ps.legsAnim != BOTH_A7_KICK_BF)
	{
		return;
	}
	const float elapsed_time = BG_AnimLength(self->localAnimIndex, self->client->ps.legsAnim) - self->client->ps.legsTimer;
	if (elapsed_time >= 1500)
	{
		return;
	}
	const qboolean aim_front = elapsed_time < 850 ? qtrue : qfalse;
	const float radius = self->r.maxs[0] * 3.0f + STAFF_KICK_RANGE + 24.0f;
	vec3_t mins, maxs, fwd_angs, v_fwd;
	float best_dist = Q3_INFINITE, best_dot = -1.1f, best_yaw = Q3_INFINITE;

	VectorSet(fwd_angs, 0.0f, self->client->ps.viewangles[YAW], 0.0f);
	AngleVectors(fwd_angs, v_fwd, NULL, NULL);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - radius;
		maxs[i] = self->r.currentOrigin[i] + radius;
	}
	const int num_listed = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	for (int e = 0; e < num_listed; e++)
	{
		const gentity_t* ent = &g_entities[entity_list[e]];
		vec3_t to_ent;
		if (ent == self || !ent->inuse || !ent->client || ent->health <= 0 || ent->r.ownerNum == self->s.number
			|| !G_KickFoe(self, ent) || PM_InKnockDown(&ent->client->ps))
		{
			continue;
		}
		VectorSubtract(ent->r.currentOrigin, self->r.currentOrigin, to_ent);
		const float dist = VectorNormalize(to_ent);
		if (dist > radius)
		{
			continue;
		}
		if (!aim_front)
		{
			VectorScale(to_ent, -1.0f, to_ent);
		}
		const float dot = DotProduct(to_ent, v_fwd);
		if (dot < 0.0f)
		{
			continue;
		}
		if (dot > best_dot || best_dot - dot < 0.25f && dist < best_dist - 8.0f)
		{
			best_dot = dot;
			best_dist = dist;
			best_yaw = vectoyaw(to_ent);
		}
	}

	vec3_t angles;
	VectorCopy(self->client->ps.viewangles, angles);
	if (best_yaw != Q3_INFINITE && best_yaw != fwd_angs[YAW])
	{
		const float ang_diff = AngleNormalize180(AngleSubtract(best_yaw, fwd_angs[YAW]));
		if (fabs(ang_diff) <= 3.0f)
		{
			angles[YAW] = best_yaw;
		}
		else
		{
			angles[YAW] += ang_diff > 0.0f ? 3.0f : -3.0f;
		}
	}
	SetClientViewAngle(self, angles);
}

static qboolean G_EnemyInKickRange(const gentity_t* self, const gentity_t* enemy)
{
	//is the enemy within kick range?
	if (!self || !enemy)
	{
		return qfalse;
	}
	if (fabs(self->r.currentOrigin[2] - enemy->r.currentOrigin[2]) < 32)
	{
		//generally at same height
		if (DistanceHorizontal(self->r.currentOrigin, enemy->r.currentOrigin) <= STAFF_KICK_RANGE + 8.0f + self->r.
			maxs[0] * 1.5f + enemy->r.maxs[0] * 1.5f)
		{
			//within kicking range!
			return qtrue;
		}
	}
	return qfalse;
}

extern qboolean BG_InKnockDown(int anim);

qboolean G_CanKickEntity(const gentity_t* self, const gentity_t* target)
{
	//can we kick the given target?
	if (target && target->client
		&& !BG_InKnockDown(target->client->ps.legsAnim)
		&& G_EnemyInKickRange(self, target))
	{
		return qtrue;
	}
	return qfalse;
}

static void WP_SaberBallisticsTouch(gentity_t* saberent, const gentity_t* other, trace_t* trace)
{
	//touch function for sabers in ballistics mode
	gentity_t* saber_own = &g_entities[saberent->r.ownerNum];

	if (other && other->s.number == saberent->r.ownerNum)
	{
		//racc - we hit our owner, just ignore it.
		return;
	}

	//knock the saber down after impact.
	WP_saberKnockDown(saberent, saber_own, other);
}

//This is the bounce count used for ballistic sabers.  We watch this value to know
//when to make the switch to a simple dropped saber.
#define BALLISTICSABER_BOUNCECOUNT 10

//===========================
// Thrown saber stuck in the body of the enemy it killed: s.otherentityNum2 = the body, s.angles2 = the throw
// direction (the clients put the saber on the body's chest bone, CG_SaberBodyStickPlace), genericValue14 = when it
// falls out (2-5 s). Retrieve as the wall stick (WP_SaberBallisticsThink); falls out early when the body respawns.
//===========================
#define SABER_BODY_DAMAGE_INTERVAL 500 // Yoda's throw stuck in a living target: its hit repeats this often (ms)
static int s_saberBodyDamage[MAX_GENTITIES]; // by saber entity: the damage that repeats (0 = none, a corpse)
static int s_saberBodyNextDamage[MAX_GENTITIES]; // by saber entity: when it next repeats
static qboolean s_saberBodyAlive[MAX_GENTITIES]; // by saber entity: the target was alive when it stuck
static int s_saberBodySpawnCount[MAX_GENTITIES]; // by saber entity: the target client's spawn count then

// Yoda's throw sticks in the target on every hit that does damage (not only a kill), and keeps hurting it
static qboolean WP_SaberThrowerIsYoda(const gentity_t* owner)
{
	if (!owner || !owner->client)
	{
		return qfalse;
	}
	return owner->client->pers.botclass == BCLASS_YODA ? qtrue : qfalse;
}

static qboolean WP_SaberStuckInBody(const gentity_t* saberEnt)
{
	return (saberEnt->s.eFlags & EF_MISSILE_STICK) && !VectorCompare(saberEnt->s.angles2, vec3_origin) ? qtrue : qfalse;
}

static int s_saberNoCutEnt = ENTITYNUM_NONE; // this hit's victim, when the throw sticks in it if the hit kills
static int s_saberNoCutTime = -1;

static void WP_SaberBodyNoCutThisHit(const gentity_t* victim)
{
	s_saberNoCutEnt = victim->s.number;
	s_saberNoCutTime = level.time;
}

// DH 2026-11-01: a body a thrown saber sticks in (or is stuck in) dies a normal death: no saber cut and no
// dismemberment (g_combat.c G_CheckForDismemberment); the clients give it no ragdoll (cg_players.c CG_RagDoll)
qboolean WP_SaberBodyNoCut(const gentity_t* body)
{
	if (!body)
	{
		return qfalse;
	}
	if (body->s.number == s_saberNoCutEnt && level.time == s_saberNoCutTime)
	{
		return qtrue;
	}
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* owner = &g_entities[i];
		// (2026-12-22: by saberStoredIndex - ps.saberEntityNum is 0 from the moment the saber sticks, thrownSaberBallistics: no
		// body was ever found here, one with a saber in it was cut apart all the same)
		if (!owner->inuse || !owner->client || !owner->client->ps.saberInFlight || !owner->client->saberStoredIndex)
		{
			continue;
		}
		const gentity_t* saberEnt = &g_entities[owner->client->saberStoredIndex];
		if (WP_SaberStuckInBody(saberEnt) && saberEnt->s.otherentityNum2 == body->s.number)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the player's throw would stick in victim if this hit kills it (the checks of WP_SaberTryStickInBodyDmg, before G_Damage)
static qboolean WP_SaberBodyCanStick(const gentity_t* owner, const gentity_t* victim)
{
	if (!owner || !owner->client || !victim || victim == owner || !victim->client)
	{
		return qfalse;
	}
	if (owner->s.number >= MAX_CLIENTS || owner->r.svFlags & SVF_BOT)
	{//players only
		return qfalse;
	}
	if (owner->client->ps.fd.forcePowerLevel[FP_SABERTHROW] < FORCE_LEVEL_3
		|| !owner->client->ps.saberInFlight || !owner->client->ps.saberEntityNum)
	{
		return qfalse;
	}
	const gentity_t* saberEnt = &g_entities[owner->client->ps.saberEntityNum];
	if (saberEnt->s.pos.trType != TR_LINEAR || saberEnt->s.eFlags & EF_MISSILE_STICK)
	{//not flying under the throw
		return qfalse;
	}
	return qtrue;
}

static void WP_SaberFallFromBody(gentity_t* saberEnt, gentity_t* saber_owner)
{
	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("SABER BODY STICK: falls out at %i\n", level.time);
	}
	saberEnt->s.otherentityNum2 = 0;
	VectorClear(saberEnt->s.angles2);
	VectorClear(saberEnt->s.pos.trDelta);
	VectorClear(saberEnt->s.apos.trDelta);
	saberEnt->speed = 0;
	WP_saberKnockDown(saberEnt, saber_owner, saber_owner);
	// not picked up: it comes back by itself 5-10 s later (DownedSaberThink: MAX_LEAVE_TIME after saberKnockedTime)
	saber_owner->client->saberKnockedTime = level.time + Q_irand(5000, 10000) - MAX_LEAVE_TIME;
}

// the player's throw killed victim: the saber sticks in the body
qboolean WP_SaberTryStickInBody(gentity_t* owner, gentity_t* victim)
{
	return WP_SaberTryStickInBodyDmg(owner, victim, 0);
}

// as above; Yoda's throw (still the player's, Saber Throw 3) also sticks on a hit that did damage without killing:
// that hit (damage) then repeats until the saber falls out or is taken back (WP_SaberBodyStuckDamage)
static qboolean WP_SaberTryStickInBodyDmg(gentity_t* owner, gentity_t* victim, const int damage)
{
	vec3_t flight = { 0 };

	if (!owner || !owner->client || !victim || victim == owner || !victim->client)
	{
		return qfalse;
	}
	if (owner->s.number >= MAX_CLIENTS || owner->r.svFlags & SVF_BOT)
	{//players only
		return qfalse;
	}
	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("SABER BODY STICK: throw killed %s\n", victim->classname);
	}
	if (owner->client->ps.fd.forcePowerLevel[FP_SABERTHROW] < FORCE_LEVEL_3
		|| !owner->client->ps.saberInFlight || !owner->client->ps.saberEntityNum)
	{
		return qfalse;
	}
	gentity_t* saberEnt = &g_entities[owner->client->ps.saberEntityNum];
	if (saberEnt->s.pos.trType != TR_LINEAR || saberEnt->s.eFlags & EF_MISSILE_STICK)
	{//not flying under the throw
		return qfalse;
	}

	// the blade points the way the saber was flying: in at the front, out the back
	VectorCopy(saberEnt->s.pos.trDelta, flight);
	if (VectorNormalize(flight) < 1.0f)
	{
		VectorSubtract(victim->r.currentOrigin, saberEnt->r.currentOrigin, flight);
		if (VectorNormalize(flight) < 0.1f)
		{
			return qfalse;
		}
	}

	WP_thrownSaberBallistics(saberEnt, owner, qtrue);
	saberEnt->s.otherentityNum2 = victim->s.number;
	VectorCopy(flight, saberEnt->s.angles2);
	saberEnt->genericValue14 = level.time + Q_irand(2000, 5000);
	// still alive (Yoda's throw): the hit repeats while it is stuck
	s_saberBodyAlive[saberEnt->s.number] = victim->health > 0 ? qtrue : qfalse;
	s_saberBodyDamage[saberEnt->s.number] = victim->health > 0 && damage > 0 ? damage : 0;
	s_saberBodyNextDamage[saberEnt->s.number] = level.time + SABER_BODY_DAMAGE_INTERVAL;
	s_saberBodySpawnCount[saberEnt->s.number] = victim->s.number < MAX_CLIENTS ? victim->client->ps.persistant[PERS_SPAWN_COUNT] : 0;
	G_SetOrigin(saberEnt, victim->r.currentOrigin);
	trap->LinkEntity((sharedEntity_t*)saberEnt);
	G_Sound(saberEnt, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saber_impale_sizzle.mp3")); // the impale sizzle, once, as the thrown saber sticks in the body (DH 2026-11-01)

	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("SABER BODY STICK: stuck in %s at %i\n", victim->classname, level.time);
	}
	return qtrue;
}

// the body the saber is stuck in respawned: a client with a new spawn, or a corpse that is alive again
static qboolean WP_SaberBodyRespawned(const gentity_t* saberEnt, const gentity_t* body)
{
	const int n = saberEnt->s.number;
	if (body->s.number < MAX_CLIENTS&& body->client->ps.persistant[PERS_SPAWN_COUNT] != s_saberBodySpawnCount[n])
	{
		return qtrue;
	}
	return !s_saberBodyAlive[n] && body->health > 0 ? qtrue : qfalse;
}

// Yoda's throw stuck in a living target: the hit that stuck repeats every SABER_BODY_DAMAGE_INTERVAL until the
// saber falls out or is taken back; once the target is dead it is a corpse stick (no more damage)
static void WP_SaberBodyStuckDamage(gentity_t* saberEnt, gentity_t* saber_owner, gentity_t* body)
{
	const int n = saberEnt->s.number;
	vec3_t dir = { 0 };

	if (s_saberBodyDamage[n] <= 0 || body->health <= 0)
	{
		s_saberBodyDamage[n] = 0;
		return;
	}
	if (level.time < s_saberBodyNextDamage[n])
	{
		return;
	}
	s_saberBodyNextDamage[n] = level.time + SABER_BODY_DAMAGE_INTERVAL;

	VectorCopy(saberEnt->s.angles2, dir); // the throw direction
	if (VectorNormalize(dir) < 0.1f)
	{
		VectorSet(dir, 0, 0, -1);
	}
	G_Damage(body, saberEnt, saber_owner, dir, body->r.currentOrigin, s_saberBodyDamage[n],
		DAMAGE_NO_KNOCKBACK | DAMAGE_NO_DISMEMBER, MOD_SABER);
	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("SABER BODY STICK: stuck saber hurts %s for %d, health now %d\n", body->classname,
			s_saberBodyDamage[n], body->health);
	}
}

static void WP_SaberBallisticsThink(gentity_t* saberEnt)
{
	//think function for sabers in ballistics mode
	//G_RunObject(saberEnt);

	saberEnt->nextthink = level.time;

	if (saberEnt->r.ownerNum == ENTITYNUM_NONE
		|| !g_entities[saberEnt->r.ownerNum].inuse || !g_entities[saberEnt->r.ownerNum].client)
	{//the owner is gone (left the game): a dead saber, as DownedSaberThink
		MakeDeadSaber(saberEnt);
		saberEnt->think = G_FreeEntity;
		saberEnt->nextthink = level.time;
		return;
	}

	if (WP_SaberStuckInBody(saberEnt))
	{
		gentity_t* saber_owner = &g_entities[saberEnt->r.ownerNum];
		gentity_t* body = &g_entities[saberEnt->s.otherentityNum2];

		if (saber_owner->health <= 0 || level.time >= saberEnt->genericValue14
			|| !body->inuse || !body->client || WP_SaberBodyRespawned(saberEnt, body)) // gone, or respawned
		{
			WP_SaberFallFromBody(saberEnt, saber_owner);
			return;
		}
		// the server keeps it at the body (pickup range); the clients draw it on the chest bone. 2026-12-22: at its chest,
		// when the server's physics moves the body - one that a grip holds hangs up to 80 units behind its entity, and
		// taken back or falling out the saber started there
		{
			vec3_t place = { 0 }, hips = { 0 }, chest = { 0 }, front = { 0 };
			VectorCopy(body->r.currentOrigin, place);
			if (G_JoltRagLies(body, hips, chest, front))
			{
				VectorCopy(chest, place);
			}
			G_SetOrigin(saberEnt, place);
		}
		trap->LinkEntity((sharedEntity_t*)saberEnt);
		// Yoda's throw in a living target: keeps hurting it
		WP_SaberBodyStuckDamage(saberEnt, saber_owner, body);
	}

	if (saberEnt->s.eFlags & EF_MISSILE_STICK)
	{
		vec3_t dir = { 0 };
		gentity_t* saber_owner = &g_entities[saberEnt->r.ownerNum];

		//racc - Apparently pos1 is the hand bolt.
		VectorSubtract(saber_owner->r.currentOrigin, saberEnt->r.currentOrigin, dir);

		const float owner_len = VectorLength(dir);

		if (owner_len <= 32)
		{
			//racc - picked up the saber.
			G_Sound(saberEnt, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saber_catch.mp3"));
			G_SetAnim(saber_owner, NULL, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

			if (saber_owner->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
			{
				saber_owner->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
			}
			if (saber_owner->client->ps.fd.blockPoints < BLOCKPOINTS_TWENTYFIVE)
			{
				WP_BlockPointsRegenerate(saber_owner, BLOCKPOINTS_TWENTYFIVE);
			}

			saberEnt->s.eFlags &= ~EF_MISSILE_STICK;
			WP_saberReactivate(saberEnt, saber_owner);

			saberEnt->speed = 0;
			saberEnt->genericValue5 = 0;
			saberEnt->nextthink = level.time;

			saberEnt->r.contents = CONTENTS_LIGHTSABER;

			saber_owner->client->ps.saberInFlight = qfalse;
			saber_owner->client->ps.saberEntityState = 0;
			saber_owner->client->ps.saberCanThrow = qfalse;
			saber_owner->client->ps.saberThrowDelay = level.time + 300;

			saberEnt->touch = WP_SaberGotHit;

			saberEnt->think = WP_SaberUpdateSelf;
			saberEnt->genericValue5 = 0;
			saberEnt->nextthink = level.time + 50;
			WP_SaberRemoveG2Model(saberEnt);

			saber_owner->client->ps.saberEntityNum = saber_owner->client->saberStoredIndex;
			return;
		}
		if (saber_owner->client->pers.cmd.buttons & BUTTON_ATTACK
			&& level.time >= saber_owner->client->saberKnockedTime // SP: SES_STUCK_RETRIEVE_DELAY after it stuck (2026-12-15)
			&& !(saber_owner->client->pers.cmd.buttons & BUTTON_BLOCK)
			&& !(saber_owner->r.svFlags & SVF_BOT))
		{
			//we want to pull the saber back.
			saberEnt->s.eFlags &= ~EF_MISSILE_STICK;

			WP_saberReactivate(saberEnt, saber_owner);

			saberEnt->touch = WP_SaberGotHit;

			saberEnt->think = WP_saberBackToOwner;
			saberEnt->speed = 0;
			saberEnt->genericValue5 = 0;
			saberEnt->nextthink = level.time;

			saberEnt->r.contents = CONTENTS_LIGHTSABER;
		}
		else if (level.time - saber_owner->client->saberKnockedTime > (saber_owner->r.svFlags & SVF_BOT
			? MAX_LEAVE_TIME : SABER_STUCK_TIME - SABER_RETRIEVE_DELAY)) // a player's: SP's SES_STUCK_TIME (2026-12-15)
		{
			//We left it too long.  Just have it turn off and fall to the ground.
			VectorClear(saberEnt->s.pos.trDelta);
			VectorClear(saberEnt->s.apos.trDelta);
			saberEnt->speed = 0;
			WP_saberKnockDown(saberEnt, saber_owner, saber_owner);
		}
	}
	else
	{
		//flying thru the air
		gentity_t* saberOwn = &g_entities[saberEnt->r.ownerNum];
		if (saberEnt->bounceCount != BALLISTICSABER_BOUNCECOUNT)
		{
			//we've hit an object and bounced off it, go to dead saber mode
			WP_saberKnockDown(saberEnt, saberOwn, saberOwn);
		}
		else if (!(saberOwn->r.svFlags & SVF_BOT) && saberOwn->health > 0 && saberOwn->client->ps.saberInFlight
			&& saberOwn->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_2
			&& saberOwn->client->pers.cmd.buttons & BUTTON_ATTACK && !(saberOwn->client->pers.cmd.buttons & BUTTON_BLOCK)
			&& !BG_HasYsalamiri(level.gametype, &saberOwn->client->ps)
			&& BG_CanUseFPNow(level.gametype, &saberOwn->client->ps, level.time, FP_SABERTHROW)
			&& !WP_SaberThrowCantComeBack(saberOwn))
		{
			// (Jace 2026-12-18) a player's saber throw 2 / 3 that fell past the point of return: attack before it reaches
			// the floor calls it back to his hand
			WP_saberReactivate(saberEnt, saberOwn);
			saberEnt->touch = WP_SaberGotHit;
			saberEnt->think = WP_saberBackToOwner;
			saberEnt->speed = 0;
			saberEnt->genericValue5 = 0;
			saberEnt->nextthink = level.time;
			saberEnt->r.contents = CONTENTS_LIGHTSABER;
		}
		else
		{
			G_RunObject(saberEnt);
		}
	}
}

void WP_thrownSaberBallistics(gentity_t* saberEnt, const gentity_t* saber_own, const qboolean stuck)
{
	//this function converts the saber from thrown saber that's being held on course by the force into a saber that's just ballastically moving.
	const saberInfo_t* saber1 = BG_MySaber(saber_own->clientNum, 0);

	if (stuck)
	{
		//lightsaber is stuck in something, just hang there.
		VectorClear(saberEnt->s.pos.trDelta);
		VectorClear(saberEnt->s.apos.trDelta);

		//set the sticky eflag
		saberEnt->s.eFlags = EF_MISSILE_STICK;

		//don't move at all.
		saberEnt->s.pos.trType = TR_STATIONARY;
		saberEnt->s.apos.trType = TR_STATIONARY;

		//set the force retrieve timer so we'll know when to pull it out
		//of the object with the force/turn off saber.
		if (saber_own->r.svFlags & SVF_BOT)
		{
			saber_own->client->saberKnockedTime = level.time + SABER_BOTRETRIEVE_DELAY;
		}
		else
		{
			saber_own->client->saberKnockedTime = level.time + SABER_RETRIEVE_DELAY;
		}

		//no more loop sound!
		saberEnt->s.loopSound = saber_own->client->saber[0].soundLoop;
		saberEnt->s.loopIsSoundset = qfalse;

		//don't actually bounce on impact with walls.
		saberEnt->bounceCount = 0;

		// Make sure WP_SaberBallisticsThink runs again
		saberEnt->think = WP_SaberBallisticsThink;
		saberEnt->nextthink = level.time + 50;
	}
	else
	{
		//otherwise, just move by normal ballistic physics
		//spin just like we were in our saber throw.

		// Ballistic movement (gravity + spin)
		saberEnt->s.apos.trType = TR_LINEAR;

		if (saber_own->client->ps.fd.saberAnimLevel == SS_STAFF)
		{
			saberEnt->s.apos.trType = TR_LINEAR;
			saberEnt->s.apos.trDelta[0] = 0;
			saberEnt->s.apos.trDelta[1] = 800;
			saberEnt->s.apos.trDelta[2] = 0;
		}
		else
		{
			switch (saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW])
			{
			default:
			case FORCE_LEVEL_1:
				saberEnt->s.apos.trDelta[0] = 600;
				break;
			case FORCE_LEVEL_2:
				saberEnt->s.apos.trDelta[0] = 800;
				break;
			case FORCE_LEVEL_3:
				saberEnt->s.apos.trDelta[0] = 1000;
				break;
			}
			saberEnt->s.apos.trDelta[1] = 0;
			saberEnt->s.apos.trDelta[2] = 0;
		}

		//but now gravity has an effect.
		saberEnt->s.pos.trType = TR_GRAVITY;

		//clear the entity flags
		saberEnt->s.eFlags = 0;

		saberEnt->bounceCount = BALLISTICSABER_BOUNCECOUNT;
	}

	//set up for saber style bouncing
	saberEnt->flags |= FL_BOUNCE_HALF;

	//set transect timers and initial positions
	saberEnt->s.apos.trTime = level.time;
	VectorCopy(saberEnt->r.currentAngles, saberEnt->s.apos.trBase);

	saberEnt->s.pos.trTime = level.time;
	VectorCopy(saberEnt->r.currentOrigin, saberEnt->s.pos.trBase);

	//let the player know that they've lost control of the saber.
	saber_own->client->ps.saberEntityNum = 0;

	//set the appropriate function pointer stuff
	saberEnt->think = WP_SaberBallisticsThink;
	saberEnt->touch = WP_SaberBallisticsTouch;
	saberEnt->nextthink = level.time + FRAMETIME;

	trap->LinkEntity((sharedEntity_t*)saberEnt);

	//add the saber model to our gentity ghoul2 instance
	WP_SaberAddG2Model(saberEnt, saber_own->client->saber[0].model,
		saber_own->client->saber[0].skin);

	saberEnt->s.modelGhoul2 = 1;
	saberEnt->s.g2radius = 20;

	saberEnt->s.eType = ET_MISSILE;
	saberEnt->s.weapon = WP_SABER;
	saberEnt->s.owner = saber_own->s.number; // the clients draw the blades with the owner's saber (CG_Missile)
	saberEnt->s.otherentityNum2 = 0;
	VectorClear(saberEnt->s.angles2); // not stuck in a body (WP_SaberTryStickInBody sets it after this)
}

void DebounceSaberImpact(const gentity_t* self, const gentity_t* other_saberer, const int rsaber_num,
	const int rblade_num, const int sabimpactentity_num)
{
	//this function adds the necessary denounces for saber impacts so that we can do
	//consistant damage to players

	//add basic saber impact debounce
	self->client->sabimpact[rsaber_num][rblade_num].entityNum = sabimpactentity_num;
	self->client->sabimpact[rsaber_num][rblade_num].Debounce = level.time;

	if (other_saberer)
	{
		//we hit an enemy saber so update our sabimpactdebounce data with that info for us and the enemy.
		self->client->sabimpact[rsaber_num][rblade_num].saberNum = self->client->lastSaberCollided;
		self->client->sabimpact[rsaber_num][rblade_num].bladeNum = self->client->lastBladeCollided;

		//Also add this impact to the otherowner so he doesn't do do his behavior rolls twice.
		other_saberer->client->sabimpact[self->client->lastSaberCollided][self->client->lastBladeCollided].entityNum =
			self->client->ps.saberEntityNum;
		other_saberer->client->sabimpact[self->client->lastSaberCollided][self->client->lastBladeCollided].Debounce =
			level.time;
		other_saberer->client->sabimpact[self->client->lastSaberCollided][self->client->lastBladeCollided].saberNum =
			rsaber_num;
		other_saberer->client->sabimpact[self->client->lastSaberCollided][self->client->lastBladeCollided].bladeNum =
			rblade_num;
	}
	else
	{
		//blank out the saber blade impact stuff since we didn't hit another guy's saber
		self->client->sabimpact[rsaber_num][rblade_num].saberNum = -1;
		self->client->sabimpact[rsaber_num][rblade_num].bladeNum = -1;
	}
}

qboolean WP_SaberIsOff(const gentity_t* self, const int saberNum)
{
	//this function checks to see if a given saber is off.
	switch (self->client->ps.saberHolstered)
	{
	case 0:
		//all sabers on
		return qfalse;

	case 1:
		//one saber off, one saber on, depends on situation.
	{
		//one saber off, one saber on, depends on situation.
		if (self->client->ps.fd.saberAnimLevel == SS_DUAL && self->client->ps.saberInFlight && !self->client->ps.
			saberEntityNum)
		{
			//special case where the secondary blade is lit instead of the primary
			if (saberNum == 0)
			{
				//primary is off
				return qtrue;
			}
			//secondary is on
			return qfalse;
		}
		//the normal case
		if (saberNum == 0)
		{
			//primary is on
			return qfalse;
		}
		//secondary is off
		return qtrue;
	}
	case 2:
		//all sabers off
		return qtrue;
	default:
		return qtrue;
	}
}

qboolean WP_BladeIsOff(const gentity_t* self, const int saberNum, const int bladeNum)
{
	//checks to see if a given saber blade is supposed to be off.  This function does not check to see if the
	//saber or saber blade actually exists.

	//We have this function to account for the special cases with dual sabers where one saber has been dropped.

	if (saberNum > 0)
	{
		//secondary sabers are all on/all off.
		if (WP_SaberIsOff(self, saberNum))
		{
			//blades are all off
			return qtrue;
		}
		//blades are all on
		return qfalse;
	}
	//primary blade
	//based on number of blades on saber
	if (WP_SaberIsOff(self, saberNum)) //This function accounts for the weird saber throw situations.
	{
		//saber is off, all blades are off
		return qtrue;
	}
	//saber is on, secondary blades status is based on saberHolstered value.
	if (bladeNum > 0 && self->client->ps.saberHolstered == 1)
	{
		//secondaries are off
		return qtrue;
	}
	//blade is on.
	return qfalse;
}

qboolean wp_using_dual_saber_as_primary(const playerState_t* ps)
{
	//indicates that the player is in the very special case of using their dual saber
	//as their primary saber when their primary saber is dropped.
	if (ps->fd.saberAnimLevel == SS_DUAL
		&& ps->saberInFlight
		&& ps->saberHolstered)
	{
		return qtrue;
	}

	return qfalse;
}

qboolean WP_DoingForcedAnimationForForcePowers(const gentity_t* self)
{
	if (!self->client)
	{
		return qfalse;
	}
	if (self->client->ps.legsAnim == BOTH_FORCE_ABSORB_START ||
		self->client->ps.legsAnim == BOTH_FORCE_ABSORB_END ||
		self->client->ps.legsAnim == BOTH_FORCE_ABSORB ||
		self->client->ps.torsoAnim == BOTH_FORCE_RAGE ||
		self->client->ps.legsAnim == BOTH_FORCE_PROTECT)
	{
		return qtrue;
	}
	return qfalse;
}

// ---------------------------------------------------------------------------------------------------------------
// Burning (2026-10-15, after Jedi Knight Galaxies' "standard-fire" buff; as SP wp_saber.cpp). A character hit by flame
// (the flamethrowers, any MOD_BURNING damage - see G_Damage) catches fire for BURN_DURATION ms: BURN_DAMAGE every
// BURN_DAMAGE_RATE ms (MOD_BURNING, credited to whoever lit them). Rolling or going into water (waist deep) puts the
// fire out early, dying ends it, more flame refreshes the time. PEF_BURNING (playerState, copied to the entityState
// and sent to every client) makes the cgame play the SJE burning effect on the lower back (cg_players.c CG_Player).
// Player_CheckBurn runs every frame for every client (ClientThink_real).
// ---------------------------------------------------------------------------------------------------------------
#define BURN_DURATION		6000
#define BURN_DAMAGE			2
#define BURN_DAMAGE_RATE	500

static int s_burnEndTime[MAX_GENTITIES];
static int s_burnNextDamage[MAX_GENTITIES];
static int s_burnAttacker[MAX_GENTITIES];

// in water (waist deep) or rolling: the fire goes out / doesn't catch
static qboolean G_BurnPutOut(const gentity_t* self)
{
	// water only: lava / slime are "water" to waterlevel too, and lava lights you (P_WorldEffects)
	return self->waterlevel >= 2 && self->watertype & CONTENTS_WATER || PM_InRoll(&self->client->ps) ? qtrue : qfalse;
}

// Map fire (2026-10-15): fires in maps are an fx_runner playing a flame effect, hurting with its DAMAGE spawnflag or a
// trigger_hurt around it. An effect counts as fire if its file name says so.
static qboolean G_IsFireEffectName(const char* name)
{
	static const char* fire_words[] = { "fire", "flame", "burn", "torch", "lava", "inferno", "blaze" };
	char lower[MAX_QPATH] = { 0 };
	int i = 0;

	if (!name || !name[0])
	{
		return qfalse;
	}
	for (i = 0; name[i] && i < MAX_QPATH - 1; i++)
	{
		lower[i] = (char)tolower((unsigned char)name[i]);
	}
	lower[i] = 0;
	for (i = 0; i < (int)(sizeof fire_words / sizeof fire_words[0]); i++)
	{
		if (strstr(lower, fire_words[i]))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// an fx_runner whose effect is fire
qboolean G_FxRunnerIsFire(const gentity_t* ent)
{
	char name[MAX_QPATH] = { 0 };

	if (!ent || ent->s.modelIndex <= 0)
	{
		return qfalse;
	}
	trap->GetConfigstring(CS_EFFECTS + ent->s.modelIndex, name, sizeof name);
	return G_IsFireEffectName(name);
}

// a fire fx_runner inside (or within 48 units of) this trigger's box: a trigger_hurt there is a fire
qboolean G_NearFireEffect(const gentity_t* area)
{
	int i = 0, a = 0;

	for (i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		const gentity_t* fx = &g_entities[i];
		qboolean inside = qtrue;

		if (!fx->inuse || !fx->classname || Q_stricmp(fx->classname, "fx_runner") != 0)
		{
			continue;
		}
		for (a = 0; a < 3; a++)
		{
			if (fx->r.currentOrigin[a] < area->r.absmin[a] - 48.0f
				|| fx->r.currentOrigin[a] > area->r.absmax[a] + 48.0f)
			{
				inside = qfalse;
				break;
			}
		}
		if (inside && G_FxRunnerIsFire(fx))
		{
			return qtrue;
		}
	}
	return qfalse;
}

void player_StopBurn(const gentity_t* self)
{
	if (self && self->client)
	{
		self->client->ps.PlayerEffectFlags &= ~(1 << PEF_BURNING);
		s_burnEndTime[self->s.number] = 0;
	}
}

// set a character on fire, or keep them burning longer; attacker (may be NULL) gets the kill
void G_SetOnFire(gentity_t* self, gentity_t* attacker)
{
	int num = 0;

	if (!self || !self->client || self->health <= 0 || self->s.eFlags & EF_NODRAW)
	{
		return;
	}
	if (G_BurnPutOut(self))
	{
		return;
	}
	num = self->s.number;

	if (!(self->client->ps.PlayerEffectFlags & 1 << PEF_BURNING) || s_burnEndTime[num] < level.time)
	{
		// newly lit
		self->client->ps.PlayerEffectFlags |= 1 << PEF_BURNING;
		s_burnNextDamage[num] = level.time + BURN_DAMAGE_RATE;
	}
	s_burnEndTime[num] = level.time + BURN_DURATION;
	s_burnAttacker[num] = attacker && attacker != self ? attacker->s.number : ENTITYNUM_NONE;
}

// every frame for every client (ClientThink_real): the damage, and putting the fire out
void Player_CheckBurn(const gentity_t* self)
{
	int num = 0;
	gentity_t* ent = NULL;
	gentity_t* attacker = NULL;

	if (!self || !self->client || !(self->client->ps.PlayerEffectFlags & 1 << PEF_BURNING))
	{
		return;
	}
	num = self->s.number;

	if (self->health <= 0 || s_burnEndTime[num] < level.time || G_BurnPutOut(self))
	{
		player_StopBurn(self);
		return;
	}

	if (s_burnNextDamage[num] > level.time)
	{
		return;
	}
	s_burnNextDamage[num] = level.time + BURN_DAMAGE_RATE;

	ent = &g_entities[num];
	attacker = NULL;
	if (s_burnAttacker[num] >= 0 && s_burnAttacker[num] < ENTITYNUM_WORLD && g_entities[s_burnAttacker[num]].inuse)
	{
		attacker = &g_entities[s_burnAttacker[num]];
	}
	// inflictor = the burning character itself: G_Damage doesn't relight them from their own fire
	G_Damage(ent, ent, attacker, NULL, ent->client->ps.origin, BURN_DAMAGE,
		DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC | DAMAGE_NO_ARMOR, MOD_BURNING);
}

// old entry point (flamethrower hits): G_Damage has already lit them for MOD_BURNING damage; this only lights a
// character that isn't burning yet (no attacker known)
void player_Burn(const gentity_t* self)
{
	if (self && self->client && !(self->client->ps.PlayerEffectFlags & 1 << PEF_BURNING))
	{
		G_SetOnFire((gentity_t*)self, NULL);
	}
}

void player_Freeze(const gentity_t* self);

static void player_StopFreeze(const gentity_t* self)
{
	if (self && self->client)
	{
		// 2026-11-10 (audit): "if (self->client->ps.PlayerEffectFlags & 1 << PEF_FREEZING)" had the same code in both branches; kept one
		//UnFreeze
		self->client->ps.PlayerEffectFlags &= ~(1 << PEF_FREEZING);
	}
}

void Player_CheckFreeze(const gentity_t* self)
{
	if (self && self->client)
	{
		// 2026-11-10 (audit): "if (self->health <= 0 || self->painDebounceTime < level.time)" had the same code in both branches; kept one
		player_StopFreeze(self);
	}
}

void player_Freeze(const gentity_t* self)
{
	if ((self->s.number < MAX_CLIENTS || G_ControlledByPlayer(self)) && self && self->client)
	{
		if (!(self->client->ps.PlayerEffectFlags & 1 << PEF_FREEZING))
		{
			self->client->ps.PlayerEffectFlags |= 1 << PEF_FREEZING;
		}
		else
		{
			player_StopFreeze(self);
		}
	}

	TIMER_Set(self, "FreezeDebounce", 1000);
}

void WP_BlockPointsDrain(const gentity_t* self, const int fatigue)
{
	if (self->client->ps.fd.blockPoints > fatigue)
	{
		self->client->ps.fd.blockPoints -= fatigue;
	}
	else
	{
		self->client->ps.fd.blockPoints = 0;
	}

	if (self->client->ps.fd.blockPoints < 0)
	{
		self->client->ps.fd.blockPoints = 0;
	}

	if (self->client->ps.fd.blockPoints <= BLOCKPOINTS_HALF)
	{
		//Pop the Fatigued flag
		self->client->ps.userInt3 |= 1 << FLAG_BLOCKDRAINED;
	}
}

// SJE: the master-level saber classes - they pay fewer block points (WP_ClassBlockPointCost) and
// regenerate them 25% faster (WP_BlockPointsUpdate)
qboolean WP_BlockMasterClass(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}

	if (self->s.eType == ET_NPC && !(self->r.svFlags & SVF_BOT))
	{
		switch (self->client->NPC_class)
		{
		case CLASS_SITHLORD:
		case CLASS_DESANN:
		case CLASS_VADER:
		case CLASS_KYLE:
		case CLASS_GALEN:
		case CLASS_TAVION:
		case CLASS_YODA:
		case CLASS_LUKE:
			return qtrue;
		default:
			return qfalse;
		}
	}

	switch (self->client->pers.botclass)
	{
	case BCLASS_SITHLORD:
	case BCLASS_DESANN:
	case BCLASS_VADER:
	case BCLASS_KYLE:
	case BCLASS_TAVION:
	case BCLASS_YODA:
	case BCLASS_LUKE:
		return qtrue;
	default:
		return qfalse;
	}
}

int WP_ClassBlockPointCost(const gentity_t* blocker, const int cost, const qboolean vs_blaster)
{
	if (cost <= 0 || !WP_BlockMasterClass(blocker))
	{
		return cost;
	}

	const int percent = vs_blaster ? 60 : 80; // pay 60% / 80% of the normal cost
	const int reduced = (cost * percent + 50) / 100; // rounded
	return reduced < 1 ? 1 : reduced;
}

void G_Beskar_Attack_Bounce(const gentity_t* self, gentity_t* other)
{
	if (self->client->ps.saberBlocked == BLOCKED_NONE)
	{
		if (!PM_SaberInSpecialAttack(self->client->ps.torsoAnim))
		{
			if (WP_SaberAttacking(self))
			{
				// Saber is in attack, use bounce for this attack.
				self->client->ps.saberBounceMove = PM_SaberBounceForAttack(self->client->ps.saberMove);
				self->client->ps.saberBlocked = BLOCKED_BOUNCE_MOVE;
			}
			else
			{
				// Saber is in defense, use defensive bounce.
				self->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
			}
		}
	}
}