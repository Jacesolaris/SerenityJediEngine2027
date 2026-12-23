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

// BG_PAnimate.c
// game and cgame, NOT ui

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/movie-duels											            ///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

#include "qcommon/q_shared.h"
#include "bg_public.h"
#include "anims.h"
#include "teams.h"
#include "cgame/animtable.h"

#ifdef _GAME
#include "g_local.h"
#elif _CGAME
#include "cgame/cg_local.h"
#elif UI_BUILD
#include "ui/ui_local.h"
#endif
#include "bg_weapons.h"
#include <math.h>
#include <string.h>
#include <assert.h>
#include <qcommon\q_string.h>
#include <stdlib.h>
#include <qcommon\q_math.h>
#include <qcommon\qfiles.h>
#include <qcommon\q_color.h>
#include <qcommon\q_platform.h>
#include "bg_vehicles.h"

// SS_BLASTER saber attack / transition anim speed (SS_FAST is 1.1): Jace 2026-10-30
#define SABERBLASTER_SABER_ANIM_SPEED	1.3f
// SS_BLASTER top-to-bottom attack: BOTH_PULL_IMPALE_STAB (PM_SetSaberMove) holds its stab pose a long time, so it plays
// faster for SS_BLASTER only (item 318, DH 2026-11-10). Raise to shorten it more, 1.0f = as before.
#define SABERBLASTER_IMPALE_STAB_SPEED	1.75f

qboolean PM_SaberInTransition(int move);
qboolean PM_SaberInDeflect(int move);
extern qboolean PM_SaberInBounce(const int move);
extern qboolean PM_SaberInBrokenParry(int move);
extern saberInfo_t* BG_MySaber(int clientNum, int saberNum);
extern qboolean PM_InBackFlip(int anim);
extern qboolean PM_SaberInMassiveBounce(int anim);
extern qboolean PM_SaberInBashedAnim(int anim);
extern qboolean BG_IsAlreadyinTauntAnim(int anim);
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_SaberInKnockaway(int move);
extern qboolean PM_SaberInReflect(int move);
extern int PM_AnimLength(animNumber_t anim);
/*
==============================================================================
BEGIN: Animation utility functions (sequence checking)
==============================================================================
*/
//Called regardless of pm validity:

// FIXME - Most of these functions are totally stateless and stupid. Don't
// need multiple copies of this, but it's much easier (and less likely to
// break in the future) if I keep separate namespace versions now.

qboolean PM_SaberStanceAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STAND1_BDROID:
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND_BLOCKING_ON_FORWARD:
	case BOTH_STAND_BLOCKING_ON_FORWARD_ANI:
	case BOTH_STAND_BLOCKING_ON_FORWARD_VADER:
	case BOTH_STAND_BLOCKING_ON_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_FORWARD_REY:
	case BOTH_STAND_BLOCKING_ON_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV:
	case BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU:
	case BOTH_STAND_BLOCKING_ON_BACK:
	case BOTH_STAND_BLOCKING_ON_BACK_ANI:
	case BOTH_STAND_BLOCKING_ON_BACK_VADER:
	case BOTH_STAND_BLOCKING_ON_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_BACK_REY:
	case BOTH_STAND_BLOCKING_ON_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_BACK_GRIEV:
	case BOTH_STAND_BLOCKING_ON_BACK_DOOKU:
	case BOTH_STAND_BLOCKING_ON_RIGHT:
	case BOTH_STAND_BLOCKING_ON_RIGHT_VADER:
	case BOTH_STAND_BLOCKING_ON_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_RIGHT_REY:
	case BOTH_STAND_BLOCKING_ON_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU:
	case BOTH_STAND_BLOCKING_ON_LEFT:
	case BOTH_STAND_BLOCKING_ON_LEFT_ANI:
	case BOTH_STAND_BLOCKING_ON_LEFT_VADER:
	case BOTH_STAND_BLOCKING_ON_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_LEFT_REY:
	case BOTH_STAND_BLOCKING_ON_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_LEFT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_LEFT_DOOKU:
	case BOTH_STAND_BLOCKING_ON_RIGHT_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL:
	case BOTH_SABERFAST_STANCE_JKA:
	case BOTH_SABERFAST_STANCE_JKA_ANI:
	case BOTH_SABERFAST_STANCE_JKA_BEN:
	case BOTH_SABERFAST_STANCE_JKA_VADER:
	case BOTH_SABERFAST_STANCE_JKA_PAL:
	case BOTH_SABERFAST_STANCE_JKA_DOOKU:
	case BOTH_SABERFAST_STANCE_JKA_MAUL:
	case BOTH_SABERFAST_STANCE_JKA_LUKE:
	case BOTH_SABERFAST_STANCE_JKA_MACE:
	case BOTH_SABERFAST_STANCE_JKA_OBI:
	case BOTH_SABERFAST_STANCE_JKA_KOTOR:
	case BOTH_SABERFAST_STANCE_JKA_DF2:
	case BOTH_SABERFAST_STANCE_JKA_OBI3:
	case BOTH_SABERFAST_STANCE_JKA_REN:
	case BOTH_SABERFAST_STANCE_JKA_REY:
	case BOTH_SABERFAST_STANCE_JKA_CAL:
	case BOTH_SABERSLOW_STANCE_JKA:
	case BOTH_SABERSLOW_STANCE_JKA_ANI:
	case BOTH_SABERSLOW_STANCE_JKA_BEN:
	case BOTH_SABERSLOW_STANCE_JKA_VADER:
	case BOTH_SABERSLOW_STANCE_JKA_GALEN:
	case BOTH_SABERSLOW_STANCE_JKA_LUKE:
	case BOTH_SABERSLOW_STANCE_JKA_GON:
	case BOTH_SABERSLOW_STANCE_JKA_OBI:
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
	case BOTH_SABERSLOW_STANCE_JKA_DF2:
	case BOTH_SABERSLOW_STANCE_JKA_OBI3:
	case BOTH_SABERSLOW_STANCE_JKA_REN:
	case BOTH_SABERSLOW_STANCE_JKA_REY:
	case BOTH_SABERSLOW_STANCE_JKA_PAL:
	case BOTH_SABERSLOW_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERSTAFF_STANCE_JKA_MD:
	case BOTH_SABERSTAFF_STANCE_JKA_KOTOR:
	case BOTH_SABERSTAFF_STANCE_JKA_DF2:
	case BOTH_SABERSTAFF_STANCE_JKA_BDROID:
	case BOTH_SABERSTAFF_STANCE_JKA_CAL:
	case BOTH_SABERSTAFF_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_WALK_STANCE:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA_GALEN:
	case BOTH_SABERDUAL_STANCE_JKA_MD:
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
	case BOTH_SABERDUAL_STANCE_JKA_DF2:
	case BOTH_SABERDUAL_STANCE_JKA_CAL:
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
	case BOTH_SABERDUAL_STANCE_JKA_PAL:
	case BOTH_SABERDUAL_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_BEN:
	case BOTH_SABERTAVION_STANCE_JKA_YODA:
	case BOTH_SABERTAVION_STANCE_JKA_VADER:
	case BOTH_SABERTAVION_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_MACE:
	case BOTH_SABERTAVION_STANCE_JKA_DF2:
	case BOTH_SABERTAVION_STANCE_JKA_OBI3:
	case BOTH_SABERTAVION_STANCE_JKA_REN:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERDESANN_STANCE_JKA_ANI:
	case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
	case BOTH_SABERDESANN_STANCE_JKA_MACE:
	case BOTH_SABERDESANN_STANCE_JKA_DF2:
	case BOTH_SABERDESANN_STANCE_JKA_CAL:
	case BOTH_STANDYODA_STICK:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
	case BOTH_STAND1_REELO:
	case BOTH_SABER_REY_STANCE_MD9:
	case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
	case BOTH_SABEREADY_STANCE_MD9:
	case BOTH_SABERSTAFF_STANCE_ALT_MD9:
	case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
	case BOTH_SABERYODA_STANCE_MD9:
	case BOTH_STAND1: //not really a saberstance anim, actually... "saber off" stance
	case BOTH_STAND2: //single-saber, medium style
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERSTANCE_STANCE: //similar to stand2
	case BOTH_SABERYODA_STANCE: //YODA saber style
	case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
	case BOTH_SABERDUAL_STANCE_ALT: //alt dual
	case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
	case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
	case BOTH_SABEROBI_STANCE: //obiwan
	case BOTH_SABEREADY_STANCE: //ready
	case BOTH_SABER_REY_STANCE: //rey
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_RestAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_MEDITATE: // default taunt
	case BOTH_MEDITATE1: // default taunt
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_ReloadAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_RIFLERELOAD:
	case BOTH_RIFLERELOAD_BDROID:
	case BOTH_RIFLERECHARGE:
	case BOTH_RIFLERECHARGE_BDROID:
	case BOTH_RIFLEFAIL:
	case BOTH_RIFLEFAIL_BDROID:
	case BOTH_ROCKETRELOAD:
	case BOTH_ROCKETCHARGE:
	case BOTH_ROCKETFAIL:
	case BOTH_PISTOLRELOAD:
	case BOTH_PISTOLRELOAD_JANGO:
	case BOTH_PISTOLCHARGE:
	case BOTH_PISTOLCHARGE_BEN:
	case BOTH_PISTOLFAIL:
	case BOTH_PISTOLFAIL_JANGO:
	case BOTH_RECHARGE:
	case BOTH_RELOAD:
	case BOTH_RELOADFAIL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_WeponRestAnim(const int anim)
{
	switch (anim)
	{
	case TORSO_WEAPONREST2:
	case TORSO_WEAPONREST2_JANGO:
	case TORSO_WEAPONREST2_CLO:
	case TORSO_WEAPONREST3:
	case TORSO_WEAPONREST3_BDROID:
	case TORSO_WEAPONREST4:
	case BOTH_STAND1IDLE1_YODA:
	case BOTH_STAND1IDLE1_VADER:
	case BOTH_STAND1IDLE1_GALEN:
	case BOTH_STAND1IDLE1_JANGO:
	case BOTH_STAND1IDLE1_BDROID:
	case BOTH_STAND1IDLE1_CAL:
	case BOTH_STAND1IDLE1_GRIEV:
	case BOTH_STAND1IDLE1_PAL:
	case BOTH_STAND1IDLE1_MAUL:
	case BOTH_STAND9IDLE1_ANI:
	case BOTH_STAND9IDLE1_MD:
	case BOTH_WALK_BLASTER:
	case BOTH_WALK_BAZOOKA:
	case BOTH_WALK_HEAVY:
	case BOTH_WALK_PISTOL:
	case BOTH_WALK_GRENADE:
	case BOTH_JOG_BAZOOKA:
	case BOTH_JOG_BAZOOKA_GALEN:
	case BOTH_JOG_BLASTER:
	case BOTH_JOG_BLASTER_GALEN:
	case BOTH_JOG_DOUBLE_PISTOL:
	case BOTH_JOG_DOUBLE_PISTOL_GALEN:
	case BOTH_JOG_GRENADE:
	case BOTH_JOG_GRENADE_GALEN:
	case BOTH_JOG_HEAVY:
	case BOTH_JOG_HEAVY_GALEN:
	case BOTH_JOG_MINIGUN:
	case BOTH_JOG_MINIGUN_GALEN:
	case BOTH_JOG_PISTOL:
	case BOTH_JOG_PISTOL_GALEN:
	case BOTH_SPRINT_BAZOOKA:
	case BOTH_SPRINT_BAZOOKA_BDROID:
	case BOTH_SPRINT_BLASTER:
	case BOTH_SPRINT_DOUBLE_PISTOL:
	case BOTH_SPRINT_DOUBLE_PISTOL_BDROID:
	case BOTH_SPRINT_GRENADE:
	case BOTH_SPRINT_GRENADE_BDROID:
	case BOTH_SPRINT_HEAVY:
	case BOTH_SPRINT_HEAVY_BDROID:
	case BOTH_SPRINT_MINIGUN:
	case BOTH_SPRINT_MINIGUN_BDROID:
	case BOTH_SPRINT_PISTOL:
	case BOTH_SPRINT_PISTOL_BDROID:
	case BOTH_DUELPISTOL_STAND_MD9:
	case BOTH_STAND1IDLE1:
	case BOTH_STAND9IDLE1:
	case BOTH_STAND3IDLE1:
	case BOTH_STAND3IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_STAND3IDLE1_JANGO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_DUELPISTOL_STAND:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_Saberinstab(const int move)
{
	switch (move)
	{
	case LS_ROLL_STAB:
	case LS_A_BACKSTAB:
	case LS_A_BACKSTAB_B:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
	case LS_PULL_ATTACK_SWING:
	case LS_A_JUMP_T__B_:
	case LS_A_JUMP_PALP_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_CrouchAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SIT1: //# Normal chair sit.
	case BOTH_SIT2: //# Lotus position.
	case BOTH_SIT3: //# Sitting in tired position: elbows on knees
	case BOTH_CROUCH1: //# Transition from standing to crouch
	case BOTH_CROUCH1IDLE: //# Crouching idle
	case BOTH_CROUCH1WALK: //# Walking while crouched
	case BOTH_CROUCH1WALKBACK: //# Walking while crouched
	case BOTH_CROUCH2: //# Transition from standing to crouch
	case BOTH_CROUCH2TOSTAND1: //# going from crouch2 to stand1
	case BOTH_CROUCH3: //# Desann crouching down to Kyle (cin 9)
	case BOTH_KNEES1: //# Tavion on her knees
	case BOTH_CROUCHATTACKBACK1: //FIXME: not if in middle of anim?
	case BOTH_ROLL_STAB:
	case BOTH_STAND_TO_KNEEL:
	case BOTH_KNEEL_TO_STAND:
	case BOTH_TURNCROUCH1:
	case BOTH_CROUCH4:
	case BOTH_KNEES2: //# Tavion on her knees looking down
	case BOTH_KNEES2TO1: //# Transition of KNEES2 to KNEES1
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_LungeAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LUNGE2_B__T_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_CrouchingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_CROUCH1: //# Transition from standing to crouch
	case BOTH_CROUCH2: //# Transition from standing to crouch
	case BOTH_CROUCH1IDLE: //# Crouching idle
	case BOTH_CROUCH1WALK: //# Walking while crouched
	case BOTH_CROUCH1WALKBACK: //# Walking while crouched
	case BOTH_CROUCH2TOSTAND1: //# going from crouch2 to stand1
	case BOTH_CROUCH3: //# Desann crouching down to Kyle (cin 9)
	case BOTH_CROUCHATTACKBACK1: //FIXME: not if in middle of anim?
	case BOTH_TURNCROUCH1:
	case BOTH_CROUCH4:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InSpecialJump(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_ARIAL_LEFT_MD9:
	case BOTH_ARIAL_RIGHT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_LEFT:
	case BOTH_WALL_RUN_LEFT_STOP:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
	case BOTH_FORCELONGLEAP_START:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCEJUMPDASH_START:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_FORCEWALLRUNFLIP_START:
	case BOTH_FORCEWALLRUNFLIP_END:
	case BOTH_FORCEWALLRUNFLIP_ALT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_FLIP_HOLD7:
	case BOTH_FLIP_LAND:
	case BOTH_A7_SOULCAL:
		return qtrue;
	default:;
	}
	if (PM_InReboundJump(anim))
	{
		return qtrue;
	}
	if (PM_InReboundHold(anim))
	{
		return qtrue;
	}
	if (PM_InReboundRelease(anim))
	{
		return qtrue;
	}
	if (PM_InBackFlip(anim))
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_InSaberStandAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STAND1_REELO:
	case BOTH_SABER_REY_STANCE_MD9:
	case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
	case BOTH_SABEREADY_STANCE_MD9:
	case BOTH_SABERSTAFF_STANCE_ALT_MD9:
	case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
	case BOTH_SABERYODA_STANCE_MD9:
	case BOTH_STAND1: //not really a saber stance anim, actually... "saber off" stance
	case BOTH_STAND1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_STAND2: //single-saber, medium style
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_LUKE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_MACE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSLOW_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_LUKE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_JKA_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_MACE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDESANN_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDESANN_STANCE_JKA_MACE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA: // SP's JKA-table stances (SP lists them next to the plain ones; their style
	case BOTH_SABERSLOW_STANCE_JKA: // versions count as these through BG_UnstyleAnim)
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERSTANCE_STANCE: //similar to stand2
	case BOTH_SABERYODA_STANCE: //YODA saber style
	case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
	case BOTH_SABERDUAL_STANCE_ALT: //alt dual
	case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
	case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
	case BOTH_SABEROBI_STANCE: //obiwan
	case BOTH_SABEREADY_STANCE: //ready
	case BOTH_SABER_REY_STANCE: //rey
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean PM_InWallHoldMove(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEWALLHOLD_BACK:
	case BOTH_FORCEWALLHOLD_FORWARD:
	case BOTH_FORCEWALLHOLD_LEFT:
	case BOTH_FORCEWALLHOLD_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InLedgeMove(const int anim)
{
	switch (anim)
	{
	case BOTH_LEDGE_WALL_IDLE: // (the two sets, 2026-12-13; 2026-12-17: missing here, the grab let go at once)
	case BOTH_LEDGE_WALL_LEFT:
	case BOTH_LEDGE_WALL_RIGHT:
	case BOTH_LEDGE_WALL_CLIMB:
	case BOTH_LEDGE_FREE_IDLE:
	case BOTH_LEDGE_FREE_LEFT:
	case BOTH_LEDGE_FREE_RIGHT:
	case BOTH_LEDGE_FREE_CLIMB1:
	case BOTH_LEDGE_FREE_CLIMB2:
	case BOTH_LEDGE_WALL_GRAB: // (the sets' own grabs, 2026-12-14)
	case BOTH_LEDGE_WALL_BIG_GRAB:
	case BOTH_LEDGE_FREE_GRAB:
	case BOTH_LEDGE_FREE_BIG_GRAB:
	case BOTH_LEDGE_GRAB_GALEN:
	case BOTH_LEDGE_HOLD_GALEN:
	case BOTH_LEDGE_HOLD_IDLE_GALEN:
	case BOTH_LEDGE_LEFT_GALEN:
	case BOTH_LEDGE_RIGHT_GALEN:
	case BOTH_LEDGE_MERCPULL_GALEN:
	case BOTH_LEDGE_JEDIPULL:
	case BOTH_LEDGE_JEDIPULL_GALEN:
	case BOTH_LEDGE_HOLD_IDLE:
	case BOTH_LEDGE_LEFT_MD9:
	case BOTH_LEDGE_RIGHT_MD9:
	case BOTH_LEDGE_MERCPULL_MD9:
	case BOTH_LEDGE_HOLD_MD9:
	case BOTH_LEDGE_GRAB_MD9:
	case BOTH_LEDGE_GRAB:
	case BOTH_LEDGE_HOLD:
	case BOTH_LEDGE_LEFT:
	case BOTH_LEDGE_RIGHT:
	case BOTH_LEDGE_MERCPULL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InAmputateMove(const int anim)
{
	switch (anim)
	{
	case BOTH_RIGHTHANDCHOPPEDOFF:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean In_LedgeIdle(const int anim)
{
	switch (anim)
	{
	case BOTH_LEDGE_WALL_IDLE: // (the two sets, 2026-12-13; 2026-12-17: missing here, as MD9)
	case BOTH_LEDGE_FREE_IDLE:
	case BOTH_LEDGE_WALL_GRAB:
	case BOTH_LEDGE_WALL_BIG_GRAB:
	case BOTH_LEDGE_FREE_GRAB:
	case BOTH_LEDGE_FREE_BIG_GRAB:
	case BOTH_LEDGE_GRAB_GALEN:
	case BOTH_LEDGE_HOLD_GALEN:
	case BOTH_LEDGE_HOLD_IDLE_GALEN:
	case BOTH_LEDGE_LEFT_GALEN:
	case BOTH_LEDGE_RIGHT_GALEN:
	case BOTH_LEDGE_MERCPULL_GALEN:
	case BOTH_LEDGE_JEDIPULL:
	case BOTH_LEDGE_JEDIPULL_GALEN:
	case BOTH_LEDGE_HOLD_IDLE:
	case BOTH_LEDGE_HOLD_MD9:
	case BOTH_LEDGE_GRAB_MD9:
	case BOTH_LEDGE_GRAB:
	case BOTH_LEDGE_HOLD:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_DirectFlippingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FLIP_B_MD9:
	case BOTH_FLIP_F: //# Flip forward
	case BOTH_FLIP_B: //# Flip backwards
	case BOTH_FLIP_L: //# Flip left
	case BOTH_FLIP_R: //# Flip right
		return qtrue;
	default:;
	}

	return qfalse;
}

qboolean PM_KnockAwayStaffAndDuels(const int move)
{
	switch (move)
	{
	case BOTH_K6_S6_T__MD9:
	case BOTH_K7_S7_B__MD9:
	case BOTH_K7_S7_T__MD9:
	case BOTH_K6_S6_BL:
	case BOTH_K6_S6_BR:
	case BOTH_K6_S6_B_:
	case BOTH_K6_S6_TL:
	case BOTH_K6_S6_TR:
	case BOTH_K6_S6_T_:
	case BOTH_K7_S7_BL:
	case BOTH_K7_S7_BR:
	case BOTH_K7_S7_B_:
	case BOTH_K7_S7_TL:
	case BOTH_K7_S7_TR:
	case BOTH_K7_S7_T_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInAttackPure(const int move)
{
	if (move >= LS_A_TL2BR && move <= LS_A_T2B)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInAttack(const int move)
{
	if (move >= LS_A_TL2BR && move <= LS_A_T2B)
	{
		return qtrue;
	}
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
	case LS_A_BACKSTAB_B:
	case LS_ROLL_STAB:
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
	case LS_A_JUMP_PALP_:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_JUMPATTACK_DUAL:
	case LS_GRIEVOUS_LUNGE:
	case LS_JUMPATTACK_ARIAL_LEFT:
	case LS_JUMPATTACK_ARIAL_RIGHT:
	case LS_JUMPATTACK_CART_LEFT:
	case LS_JUMPATTACK_CART_RIGHT:
	case LS_JUMPATTACK_STAFF_LEFT:
	case LS_JUMPATTACK_STAFF_RIGHT:
	case LS_BUTTERFLY_LEFT:
	case LS_BUTTERFLY_RIGHT:
	case LS_A_BACKFLIP_ATK:
	case LS_SPINATTACK_DUAL:
	case LS_SPINATTACK_GRIEV:
	case LS_SPINATTACK:
	case LS_LEAP_ATTACK:
	case LS_LEAP_ATTACK2:
	case LS_JUMPDASH_ATTACK:
	case LS_SWOOP_ATTACK_RIGHT:
	case LS_SWOOP_ATTACK_LEFT:
	case LS_TAUNTAUN_ATTACK_RIGHT:
	case LS_TAUNTAUN_ATTACK_LEFT:
	case LS_KICK_F:
	case LS_KICK_F2:
	case LS_KICK_B:
	case LS_KICK_B2:
	case LS_KICK_B3:
	case LS_KICK_R:
	case LS_SLAP_R:
	case LS_KICK_L:
	case LS_SLAP_L:
	case LS_KICK_S:
	case LS_KICK_BF:
	case LS_KICK_RL:
	case LS_KICK_SWEEP:
	case LS_KICK_F_AIR:
	case LS_KICK_F_AIR2:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
	case LS_STABDOWN:
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
	case LS_STABDOWN_BACKHAND:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
	case LS_DUAL_SPIN_PROTECT:
	case LS_DUAL_SPIN_PROTECT_GRIE:
	case LS_STAFF_SOULCAL:
	case LS_YODA_SPECIAL:
	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
	case LS_DUAL_FB:
	case LS_DUAL_LR:
	case LS_HILT_BASH:
	case LS_SMACK_R:
	case LS_SMACK_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInKata(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_YODA_SPECIAL:
	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
	case LS_DUAL_SPIN_PROTECT:
	case LS_DUAL_SPIN_PROTECT_GRIE:
	case LS_STAFF_SOULCAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
		return qtrue;
	default:
		break;
	}
	return qfalse;
}

qboolean PM_SaberInSmashdown(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
		//case LS_STABDOWN_WINDU:
			///////////////////////////////////////////
	case LS_SMASHDOWN_DUAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
		//////////////////////////////////////////
		return qtrue;
	default:
		break;
	}
	return qfalse;
}

qboolean PM_SaberInOverHeadSlash(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
		return qtrue;
	default:;
	}

	return qfalse;
}

qboolean PM_SaberInBackAttack(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
		return qtrue;
	default:;
	}

	return qfalse;
}

qboolean PM_LockedAnim(const int anim)
{
	//anims that can *NEVER* be overridden, regardless
	switch (anim)
	{
	case BOTH_PLAYER_PA_2_MD9:
	case BOTH_KYLE_PA_1:
	case BOTH_KYLE_PA_2:
	case BOTH_KYLE_PA_3:
	case BOTH_PLAYER_PA_1:
	case BOTH_PLAYER_PA_2:
	case BOTH_PLAYER_PA_3:
	case BOTH_PLAYER_PA_3_FLY:
	case BOTH_TAVION_SCEPTERGROUND:
	case BOTH_TAVION_SWORDPOWER:
	case BOTH_SCEPTER_START:
	case BOTH_SCEPTER_HOLD:
	case BOTH_SCEPTER_STOP:
	case BOTH_GRABBED: //#
	case BOTH_RELEASED: //#	when Wampa drops player, transitions into fall on back
	case BOTH_HANG_IDLE: //#
	case BOTH_HANG_ATTACK: //#
	case BOTH_HANG_PAIN: //#
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_FaceProtectAnim(const int anim)
{
	//Protect face against lightning and fire
	switch (anim)
	{
	case BOTH_FACEPROTECT:
		return qtrue;
	default:;
	}
	return qfalse;
}

static int PM_AnimLevelForSaberAnim(const int anim)
{
	if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_D1_B____))
	{
		return FORCE_LEVEL_1;
	}
	if (BG_InAnimRange(anim, BOTH_A2_T__B_, BOTH_D2_B____))
	{
		return FORCE_LEVEL_2;
	}
	if (BG_InAnimRange(anim, BOTH_A3_T__B_, BOTH_D3_B____))
	{
		return FORCE_LEVEL_3;
	}
	if (BG_InAnimRange(anim, BOTH_A4_T__B_, BOTH_D4_B____))
	{
		//desann
		return FORCE_LEVEL_4;
	}
	if (BG_InAnimRange(anim, BOTH_A5_T__B_, BOTH_D5_B____))
	{
		//tavion
		return FORCE_LEVEL_5;
	}
	if (BG_InAnimRange(anim, BOTH_A6_T__B_, BOTH_D6_B____))
	{
		//dual
		return SS_DUAL;
	}
	if (BG_InAnimRange(anim, BOTH_A7_T__B_, BOTH_D7_B____))
	{
		//staff
		return SS_STAFF;
	}
	return FORCE_LEVEL_0;
}

qboolean PM_SaberDrawPutawayAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STAND1TO2_YODA:
	case BOTH_STAND1TO2_VADER:
	case BOTH_STAND1TO2_REN:
	case BOTH_STAND1TO2_CAL:
	case BOTH_STAND1TO2_PAL:
	case BOTH_STAND1TO2_DOOKU:
	case BOTH_STAND1TO2_MAUL:
	case BOTH_STAND2TO1_YODA:
	case BOTH_STAND2TO1_VADER:
	case BOTH_STAND2TO1_REN:
	case BOTH_STAND2TO1_CAL:
	case BOTH_STAND2TO1_PAL:
	case BOTH_STAND2TO1_DOOKU:
	case BOTH_STAND2TO1_MAUL:
	case BOTH_S1_S7_GALEN:
	case BOTH_S1_S7_CAL:
	case BOTH_S1_S7_MAUL:
	case BOTH_S1_S7_AMD:
	case BOTH_S7_S1_GALEN:
	case BOTH_S7_S1_MAUL:
	case BOTH_S1_S6_GALEN:
	case BOTH_S1_S6_GRIEV:
	case BOTH_S1_S6_PAL:
	case BOTH_S1_S6_MAUL:
	case BOTH_S6_S1_GALEN:
	case BOTH_S6_S1_PAL:
	case BOTH_S6_S1_MAUL:
	case BOTH_SABER_BACKHAND_IGNITION_MD9:
	case BOTH_STAND1TO2:
	case BOTH_STAND2TO1:
	case BOTH_S1_S7:
	case BOTH_S7_S1:
	case BOTH_S1_S6:
	case BOTH_S6_S1:
	case BOTH_DOOKU_FULLDRAW:
	case BOTH_DOOKU_SMALLDRAW:
	case BOTH_SABER_IGNITION:
	case BOTH_SABER_IGNITION_JFA:
	case BOTH_SABER_BACKHAND_IGNITION:
	case BOTH_GRIEVOUS_SABERON:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InAnimForSaberMove(int anim, const int saberMove)
{
	switch (anim)
	{
		//special case anims
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_KICK_F_MD:
	case BOTH_KICK_F_MD_GALEN:
	case BOTH_SWEEP_KICK:
	case BOTH_SWEEP_KICK_GALEN:
	case BOTH_FLYING_KICK:
	case BOTH_FLYING_KICK_GALEN:
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_A7_SLAP_R_GALEN:
	case BOTH_A7_SLAP_L_GALEN:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_A6_FB_MD9:
	case BOTH_A6_LR_MD9:
	case BOTH_A7_HILT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_STABDOWN_STAFF_MD9:
	case BOTH_A7_SLAP_R_MD9:
	case BOTH_A7_SLAP_L_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_A7_KICK_B3_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_STABDOWN_BACKHAND_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_A2_STABBACK1:
	case BOTH_A2_STABBACK1B:
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_A7_KICK_F:
	case BOTH_A7_KICK_F2:
	case BOTH_A7_KICK_B:
	case BOTH_A7_KICK_B2:
	case BOTH_A7_KICK_B3:
	case BOTH_A7_KICK_R:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_KICK_L:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
	case BOTH_A7_KICK_F_AIR:
	case BOTH_A7_KICK_F_AIR2:
	case BOTH_A7_KICK_B_AIR:
	case BOTH_A7_KICK_R_AIR:
	case BOTH_A7_KICK_L_AIR:
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_ALORA_SPIN_SLASH_MD2:
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SMACK_R:
	case BOTH_SMACK_L:
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_DL_T_SB_1_W:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_DL_T_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
	case BOTH_LK_DL_ST_T_SB_1_W:
	case BOTH_LK_DL_S_S_SB_1_W:
	case BOTH_LK_DL_S_T_SB_1_W:
	case BOTH_LK_ST_DL_S_SB_1_W:
	case BOTH_LK_ST_DL_T_SB_1_W:
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
	case BOTH_HANG_ATTACK:
		return qtrue;
	default:;
	}
	if (PM_SaberDrawPutawayAnim(anim))
	{
		if (saberMove == LS_DRAW || saberMove == LS_DRAW2 || saberMove == LS_DRAW3 || saberMove == LS_PUTAWAY)
		{
			return qtrue;
		}
		return qfalse;
	}
	if (PM_SaberStanceAnim(anim))
	{
		if (saberMove == LS_READY)
		{
			return qtrue;
		}
		return qfalse;
	}
	const int anim_level = PM_AnimLevelForSaberAnim(anim);
	if (anim_level <= 0)
	{
		//NOTE: this will always return false for the ready poses and putaway/draw...
		return qfalse;
	}
	//drop the anim to the first level and start the checks there
	anim -= (anim_level - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
	//check level 1
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	//check level 2
	anim += SABER_ANIM_GROUP_SIZE;
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	//check level 3
	anim += SABER_ANIM_GROUP_SIZE;
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	//check level 4
	anim += SABER_ANIM_GROUP_SIZE;
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	//check level 5
	anim += SABER_ANIM_GROUP_SIZE;
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	if (BG_InAnimRange(anim, BOTH_P1_S1_T_, BOTH_H1_S1_BR))
	{
		//parries, knockaways and broken parries
		return anim == saberMoveData[saberMove].animToUse;
	}
	return qfalse;
}

qboolean PM_SaberInDamageMove(const int move)
{
	if (move >= LS_A_TL2BR && move <= LS_A_T2B)
	{
		return qtrue;
	}
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
	case LS_A_BACKSTAB_B:
	case LS_ROLL_STAB:
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
	case LS_A_JUMP_PALP_:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_JUMPATTACK_DUAL:
	case LS_GRIEVOUS_LUNGE:
	case LS_JUMPATTACK_ARIAL_LEFT:
	case LS_JUMPATTACK_ARIAL_RIGHT:
	case LS_JUMPATTACK_CART_LEFT:
	case LS_JUMPATTACK_CART_RIGHT:
	case LS_JUMPATTACK_STAFF_LEFT:
	case LS_JUMPATTACK_STAFF_RIGHT:
	case LS_BUTTERFLY_LEFT:
	case LS_BUTTERFLY_RIGHT:
	case LS_A_BACKFLIP_ATK:
	case LS_SPINATTACK_DUAL:
	case LS_SPINATTACK_GRIEV:
	case LS_SPINATTACK:
	case LS_LEAP_ATTACK:
	case LS_LEAP_ATTACK2:
	case LS_JUMPDASH_ATTACK:
	case LS_SWOOP_ATTACK_RIGHT:
	case LS_SWOOP_ATTACK_LEFT:
	case LS_TAUNTAUN_ATTACK_RIGHT:
	case LS_TAUNTAUN_ATTACK_LEFT:
	case LS_STABDOWN:
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
	case LS_STABDOWN_BACKHAND:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
	case LS_DUAL_SPIN_PROTECT:
	case LS_DUAL_SPIN_PROTECT_GRIE:
	case LS_STAFF_SOULCAL:
	case LS_YODA_SPECIAL:
	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
	case LS_DUAL_FB:
	case LS_DUAL_LR:
	case LS_HILT_BASH:
	case LS_SMACK_R:
	case LS_SMACK_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberDoDamageAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_A6_FB_MD9:
	case BOTH_A6_LR_MD9:
	case BOTH_A7_HILT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_STABDOWN_STAFF_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_STABDOWN_BACKHAND_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_A2_STABBACK1:
	case BOTH_A2_STABBACK1B:
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_ALORA_SPIN_SLASH_MD2:
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SMACK_R:
	case BOTH_SMACK_L:
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_DL_T_SB_1_W:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_DL_T_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
	case BOTH_LK_DL_ST_T_SB_1_W:
	case BOTH_LK_DL_S_S_SB_1_W:
	case BOTH_LK_DL_S_T_SB_1_W:
	case BOTH_LK_ST_DL_S_SB_1_W:
	case BOTH_LK_ST_DL_T_SB_1_W:
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
	case BOTH_HANG_ATTACK:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_BoltBlockingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_P7_S1_B__GALEN:
	case BOTH_P6_S1_B__GALEN:
	case BOTH_P1_S1_B__GALEN:
	case BOTH_R7_TR_S7_GALEN:
	case BOTH_R7_TL_S7_GALEN:
	case BOTH_R1_TR_S1:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_DOOKU:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_YODA:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_VADER:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_DOOKU:
	case BOTH_B1_BL____MD9:
	case BOTH_B1_BR____MD9:
	case BOTH_K1_S1_T__MD9:
	case BOTH_K6_S6_T__MD9:
	case BOTH_K7_S7_T__MD9:
	case BOTH_R7_TL_S7_MD9:
	case BOTH_R7_TR_S7_MD9:
	case BOTH_P6_S1_B1__MD9:
	case BOTH_P7_S1_B_:
	case BOTH_P7_S1_B1_:
	case BOTH_P6_S1_B_:
	case BOTH_P6_S1_B1_:
	case BOTH_P1_S1_B_:
	case BOTH_P1_S1_B1_:
	case BOTH_R7_TR_S7:
	case BOTH_R6_TR_S6:
	case BOTH_R2_TR_S1:
	case BOTH_R7_TL_S7:
	case BOTH_R6_TL_S6:
	case BOTH_R1_TL_S1:
	case BOTH_K7_S7_T_:
	case BOTH_K6_S6_T_:
	case BOTH_K1_S1_T_:
		//
	case BOTH_B7_TR___:
	case BOTH_B6_TR___:
	case BOTH_K1_S1_TR_ALT:
	case BOTH_B7_TL___:
	case BOTH_B6_TL___:
	case BOTH_K1_S1_TL_ALT:
	case BOTH_B7_BR___:
	case BOTH_B6_BR___:
	case BOTH_B1_BR___:
	case BOTH_B7_BL___:
	case BOTH_B6_BL___:
	case BOTH_B1_BL___:
		//
	case BOTH_V7_T__S7:
	case BOTH_V6_T__S6:
	case BOTH_V1_T__S1:
	case BOTH_V7_TR_S7:
	case BOTH_V6_TR_S6:
	case BOTH_V1_TR_S1:
	case BOTH_V7_TL_S7:
	case BOTH_V6_TL_S6:
	case BOTH_V1_TL_S1:
	case BOTH_V7_BR_S7:
	case BOTH_V6_BR_S6:
	case BOTH_V1_BR_S1:
	case BOTH_V7_BL_S7:
	case BOTH_V6_BL_S6:
	case BOTH_V1_BL_S1:
		//New Bolt block anims
	case BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_BACKHAND_TOP_LEFT:
	case BOTH_BOLT_BLOCK_BACKHAND_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_BACKHAND_TOP_RIGHT:
		//
	case BOTH_BOLT_BLOCK_DUAL_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_DUAL_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_DUAL_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_DUAL_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_DUAL_TOP_LEFT:
	case BOTH_BOLT_BLOCK_DUAL_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_DUAL_TOP_RIGHT:
		//
	case BOTH_BOLT_BLOCK_STAFF_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_STAFF_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_STAFF_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_STAFF_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_STAFF_TOP_LEFT:
	case BOTH_BOLT_BLOCK_STAFF_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_STAFF_TOP_RIGHT:
		//
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT:
		//
	case BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_LEFT:
	case BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_RIGHT:
	case BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_LEFT:
	case BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_RIGHT:
	case BOTH_BOLT_BLOCK_TWO_HAND_TOP_LEFT:
	case BOTH_BOLT_BLOCK_TWO_HAND_TOP_MIDDLE:
	case BOTH_BOLT_BLOCK_TWO_HAND_TOP_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InKataAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_YODA_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean G_DrawSaberTrailForAnimation(const int anim)
{
	if (PM_SaberInMassiveBounce(anim) ||
		PM_SaberInBashedAnim(anim) ||
		PM_BoltBlockingAnim(anim) ||
		PM_SaberDrawPutawayAnim(anim) ||
		BG_IsAlreadyinTauntAnim(anim))
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_InKataBotDashDodgeAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A6_SABERPROTECT_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A1_SPECIAL_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_YODA_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK6_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPINATTACK7:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_KnockDownAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_StaggerAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BASHED1:
	case BOTH_H1_S1_T_:
	case BOTH_H1_S1_TR:
	case BOTH_H1_S1_TL:
	case BOTH_H1_S1_BL:
	case BOTH_H1_S1_B_:
	case BOTH_H1_S1_BR:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInKillMove(const int move)
{
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
	case LS_A_BACKSTAB_B:
	case LS_ROLL_STAB:
	case LS_A_JUMP_T__B_:
	case LS_A_JUMP_PALP_:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_LEAP_ATTACK:
	case LS_LEAP_ATTACK2:
	case LS_JUMPDASH_ATTACK:
	case LS_STABDOWN:
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
	case LS_STABDOWN_BACKHAND:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInSpecial(const int move)
{
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
	case LS_A_BACKSTAB_B:
	case LS_ROLL_STAB:
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
	case LS_A_JUMP_PALP_:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_JUMPATTACK_DUAL:
	case LS_GRIEVOUS_LUNGE:
	case LS_JUMPATTACK_ARIAL_LEFT:
	case LS_JUMPATTACK_ARIAL_RIGHT:
	case LS_JUMPATTACK_CART_LEFT:
	case LS_JUMPATTACK_CART_RIGHT:
	case LS_JUMPATTACK_STAFF_LEFT:
	case LS_JUMPATTACK_STAFF_RIGHT:
	case LS_BUTTERFLY_LEFT:
	case LS_BUTTERFLY_RIGHT:
	case LS_A_BACKFLIP_ATK:
	case LS_SPINATTACK_DUAL:
	case LS_SPINATTACK_GRIEV:
	case LS_SPINATTACK:
	case LS_LEAP_ATTACK:
	case LS_LEAP_ATTACK2:
	case LS_JUMPDASH_ATTACK:
	case LS_SWOOP_ATTACK_RIGHT:
	case LS_SWOOP_ATTACK_LEFT:
	case LS_TAUNTAUN_ATTACK_RIGHT:
	case LS_TAUNTAUN_ATTACK_LEFT:
	case LS_KICK_F:
	case LS_KICK_F2:
	case LS_KICK_B:
	case LS_KICK_B2:
	case LS_KICK_B3:
	case LS_KICK_R:
	case LS_SLAP_R:
	case LS_KICK_L:
	case LS_SLAP_L:
	case LS_KICK_S:
	case LS_KICK_BF:
	case LS_KICK_RL:
	case LS_KICK_SWEEP:
	case LS_KICK_F_AIR:
	case LS_KICK_F_AIR2:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
	case LS_STABDOWN:
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
	case LS_STABDOWN_BACKHAND:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
	case LS_DUAL_SPIN_PROTECT:
	case LS_DUAL_SPIN_PROTECT_GRIE:
	case LS_STAFF_SOULCAL:
	case LS_YODA_SPECIAL:
	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
	case LS_DUAL_FB:
	case LS_DUAL_LR:
	case LS_HILT_BASH:
	case LS_SMACK_R:
	case LS_SMACK_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_KickMove(const int move)
{
	switch (move)
	{
	case LS_KICK_F:
	case LS_KICK_F2:
	case LS_KICK_B:
	case LS_KICK_B2:
	case LS_KICK_B3:
	case LS_KICK_R:
	case LS_SLAP_R:
	case LS_KICK_L:
	case LS_SLAP_L:
	case LS_KICK_S:
	case LS_KICK_BF:
	case LS_KICK_RL:
	case LS_KICK_SWEEP:
	case LS_KICK_F_AIR:
	case LS_KICK_F_AIR2:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
	case LS_HILT_BASH:
	case LS_SMACK_R:
	case LS_SMACK_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInIdle(const int move)
{
	switch (move)
	{
	case LS_NONE:
	case LS_READY:
	case LS_DRAW:
	case LS_DRAW2:
	case LS_DRAW3:
	case LS_PUTAWAY:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_InExtraDefenseSaberMove(const int move)
{
	switch (move)
	{
	case LS_SPINATTACK_DUAL:
	case LS_SPINATTACK_GRIEV:
	case LS_SPINATTACK:
	case LS_DUAL_SPIN_PROTECT:
	case LS_DUAL_SPIN_PROTECT_GRIE:
	case LS_STAFF_SOULCAL:
	case LS_YODA_SPECIAL:
	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
	case LS_JUMPATTACK_DUAL:
	case LS_GRIEVOUS_LUNGE:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_FlippingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FLIP_B_ANI:
	case BOTH_FLIP_B_GALEN:
	case BOTH_FLIP_F_ANI:
	case BOTH_FLIP_F_GALEN:
	case BOTH_FLIP_L_ANI:
	case BOTH_FLIP_L_GALEN:
	case BOTH_FLIP_R_ANI:
	case BOTH_FLIP_R_GALEN:
	case BOTH_ARIAL_LEFT_MD9:
	case BOTH_ARIAL_RIGHT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FLIP_B_MD9:
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_ALORA_FLIP_2_MD2_MD9:
	case BOTH_ALORA_FLIP_B_MD2_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_FLIP_F: //# Flip forward
	case BOTH_FLIP_B: //# Flip backwards
	case BOTH_FLIP_L: //# Flip left
	case BOTH_FLIP_R: //# Flip right
	case BOTH_ALORA_FLIP_1_MD2:
	case BOTH_ALORA_FLIP_2_MD2:
	case BOTH_ALORA_FLIP_3_MD2:
	case BOTH_ALORA_FLIP_1:
	case BOTH_ALORA_FLIP_2:
	case BOTH_ALORA_FLIP_3:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_ALORA_FLIP_B_MD2:
	case BOTH_ALORA_FLIP_B:
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_LEFT:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_LEFT_STOP:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_FORCEWALLRUNFLIP_END:
	case BOTH_FORCEWALLRUNFLIP_ALT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_A7_SOULCAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SpinningSaberAnim(const int anim)
{
	switch (anim)
	{
		//level 1 - FIXME: level 1 will have *no* spins
	case BOTH_T5__R__L_YODA:
	case BOTH_T5_BR_TL_YODA:
	case BOTH_T5_TL_BR_YODA:
	case BOTH_T5__L__R_YODA:
	case BOTH_T5_BL__R_YODA:
	case BOTH_T5_BL_TR_YODA:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_T1_BL_TR_MD9:
	case BOTH_T1_BL__R_MD9:
	case BOTH_T1_BR_TL_MD9:
	case BOTH_T1_TL_BR_MD9:
	case BOTH_T1_TR_BL_MD9:
	case BOTH_T1__L_BR_MD9:
	case BOTH_T1__L__R_MD9:
	case BOTH_T1__R__L_MD9:
	case BOTH_T6_BL_TR_MD9:
	case BOTH_T6_BL__R_MD9:
	case BOTH_T6__L_TR_MD9:
	case BOTH_T6__L__R_MD9:
	case BOTH_T6__R__L_MD9:
	case BOTH_T1_BR_BL:
	case BOTH_T1__R__L:
	case BOTH_T1__R_BL:
	case BOTH_T1_TR_BL:
	case BOTH_T1_BR_TL:
	case BOTH_T1_BR__L:
	case BOTH_T1_TL_BR:
	case BOTH_T1__L_BR:
	case BOTH_T1__L__R:
	case BOTH_T1_BL_BR:
	case BOTH_T1_BL__R:
	case BOTH_T1_BL_TR:
		//level 2
	case BOTH_T2_BR__L:
	case BOTH_T2_BR_BL:
	case BOTH_T2__R_BL:
	case BOTH_T2__L_BR:
	case BOTH_T2_BL_BR:
	case BOTH_T2_BL__R:
		//level 3
	case BOTH_T3_BR__L:
	case BOTH_T3_BR_BL:
	case BOTH_T3__R_BL:
	case BOTH_T3__L_BR:
	case BOTH_T3_BL_BR:
	case BOTH_T3_BL__R:
		//level 4
	case BOTH_T4_BR__L:
	case BOTH_T4_BR_BL:
	case BOTH_T4__R_BL:
	case BOTH_T4__L_BR:
	case BOTH_T4_BL_BR:
	case BOTH_T4_BL__R:
		//level 5
	case BOTH_T5_BR_BL:
	case BOTH_T5__R__L:
	case BOTH_T5__R_BL:
	case BOTH_T5_TR_BL:
	case BOTH_T5_BR_TL:
	case BOTH_T5_BR__L:
	case BOTH_T5_TL_BR:
	case BOTH_T5__L_BR:
	case BOTH_T5__L__R:
	case BOTH_T5_BL_BR:
	case BOTH_T5_BL__R:
	case BOTH_T5_BL_TR:
		//level 6
	case BOTH_T6_BR_TL:
	case BOTH_T6__R_TL:
	case BOTH_T6__R__L:
	case BOTH_T6__R_BL:
	case BOTH_T6_TR_TL:
	case BOTH_T6_TR__L:
	case BOTH_T6_TR_BL:
	case BOTH_T6_T__TL:
	case BOTH_T6_T__BL:
	case BOTH_T6_TL_BR:
	case BOTH_T6__L_BR:
	case BOTH_T6__L__R:
	case BOTH_T6_TL__R:
	case BOTH_T6_TL_TR:
	case BOTH_T6__L_TR:
	case BOTH_T6__L_T_:
	case BOTH_T6_BL_T_:
	case BOTH_T6_BR__L:
	case BOTH_T6_BR_BL:
	case BOTH_T6_BL_BR:
	case BOTH_T6_BL__R:
	case BOTH_T6_BL_TR:
		//level 7
	case BOTH_T7_BR_TL:
	case BOTH_T7_BR__L:
	case BOTH_T7_BR_BL:
	case BOTH_T7__R__L:
	case BOTH_T7__R_BL:
	case BOTH_T7_TR__L:
	case BOTH_T7_T___R:
	case BOTH_T7_TL_BR:
	case BOTH_T7__L_BR:
	case BOTH_T7__L__R:
	case BOTH_T7_BL_BR:
	case BOTH_T7_BL__R:
	case BOTH_T7_BL_TR:
	case BOTH_T7_TL_TR:
	case BOTH_T7_T__BR:
	case BOTH_T7__L_TR:
	case BOTH_V7_BL_S7:
		//special
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInSpecialAttack(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_KICK_F_MD:
	case BOTH_KICK_F_MD_GALEN:
	case BOTH_SWEEP_KICK:
	case BOTH_SWEEP_KICK_GALEN:
	case BOTH_FLYING_KICK:
	case BOTH_FLYING_KICK_GALEN:
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_A7_SLAP_R_GALEN:
	case BOTH_A7_SLAP_L_GALEN:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_A6_FB_MD9:
	case BOTH_A6_LR_MD9:
	case BOTH_A7_HILT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_STABDOWN_STAFF_MD9:
	case BOTH_A7_SLAP_R_MD9:
	case BOTH_A7_SLAP_L_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_A7_KICK_B3_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_STABDOWN_BACKHAND_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_A2_STABBACK1:
	case BOTH_A2_STABBACK1B:
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_A7_KICK_F:
	case BOTH_A7_KICK_F2:
	case BOTH_A7_KICK_B:
	case BOTH_A7_KICK_B2:
	case BOTH_A7_KICK_B3:
	case BOTH_A7_KICK_R:
	case BOTH_A7_KICK_L:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
	case BOTH_A7_KICK_F_AIR:
	case BOTH_A7_KICK_F_AIR2:
	case BOTH_A7_KICK_B_AIR:
	case BOTH_A7_KICK_R_AIR:
	case BOTH_A7_KICK_L_AIR:
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_YODA_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_ALORA_SPIN_SLASH_MD2:
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SMACK_R:
	case BOTH_SMACK_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInnonblockableAttack(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_A6_FB_MD9:
	case BOTH_A6_LR_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_STABDOWN_STAFF_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_STABDOWN_BACKHAND_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_ATTACK_BACK:
	case BOTH_A2_STABBACK1:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_ALORA_SPIN_SLASH_MD2:
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InAirKickingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FLYING_KICK:
	case BOTH_FLYING_KICK_GALEN:
	case BOTH_A7_KICK_F_AIR:
	case BOTH_A7_KICK_F_AIR2:
	case BOTH_A7_KICK_B_AIR:
	case BOTH_A7_KICK_R_AIR:
	case BOTH_A7_KICK_L_AIR:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_PunchAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_MELEE3_MD9:
	case BOTH_MELEEUP_MD9:
	case BOTH_MELEE1:
	case BOTH_MELEE2:
	case BOTH_MELEE3:
	case BOTH_MELEE4:
	case BOTH_MELEE5:
	case BOTH_MELEE6:
	case BOTH_MELEE_L:
	case BOTH_MELEE_R:
	case BOTH_MELEEUP:
	case BOTH_WOOKIE_SLAP:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_KickingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_KICK_F_MD:
	case BOTH_KICK_F_MD_GALEN:
	case BOTH_SWEEP_KICK:
	case BOTH_SWEEP_KICK_GALEN:
	case BOTH_A7_SLAP_R_GALEN:
	case BOTH_A7_SLAP_L_GALEN:
	case BOTH_A7_HILT_MD9:
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_A7_SLAP_R_MD9:
	case BOTH_A7_SLAP_L_MD9:
	case BOTH_A7_KICK_B3_MD9:
	case BOTH_A7_KICK_F:
	case BOTH_A7_KICK_F2:
	case BOTH_A7_KICK_B:
	case BOTH_A7_KICK_B2:
	case BOTH_A7_KICK_B3:
	case BOTH_A7_KICK_R:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_KICK_L:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
	case BOTH_A7_HILT:
	case BOTH_SMACK_R:
	case BOTH_SMACK_L:
		//NOT kicks, but do kick traces anyway
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case MELEE_STANCE_HOLD_LT:
	case MELEE_STANCE_HOLD_RT:
	case MELEE_STANCE_HOLD_BL:
	case MELEE_STANCE_HOLD_BR:
	case MELEE_STANCE_HOLD_B:
	case MELEE_STANCE_HOLD_T:
	case BOTH_TUSKENLUNGE1:
	case BOTH_TUSKENATTACK1:
	case BOTH_TUSKENATTACK2:
	case BOTH_TUSKENATTACK3:
		return qtrue;
	default:
		return PM_InAirKickingAnim(anim);
	}
}

int PM_InGrappleMove(const int anim)
{
	switch (anim)
	{
	case BOTH_KYLE_GRAB:
	case BOTH_KYLE_MISS:
		return 1; //grabbing at someone
	case BOTH_KYLE_PA_1:
	case BOTH_KYLE_PA_2:
	case BOTH_KYLE_PA_3:
		return 2; //beating the shit out of someone
	case BOTH_PLAYER_PA_2_MD9:
	case BOTH_PLAYER_PA_1:
	case BOTH_PLAYER_PA_2:
	case BOTH_PLAYER_PA_3:
	case BOTH_PLAYER_PA_FLY:
		return 3; //getting the shit beaten out of you
	default:;
	}

	return 0;
}

qboolean PM_SaberCanInterruptMove(const int move, const int anim)
{
	if (PM_InAnimForSaberMove(anim, move))
	{
		switch (move)
		{
		case BOTH_FORCELEAP2_T__B__PAL:
		case BOTH_SPINATTACK6_GRIEV:
		case BOTH_A1_SPECIAL_YODA:
		case BOTH_A2_SPECIAL_ANI:
		case BOTH_A6_SABERPROTECT_GRIEV:
		case BOTH_GRAPPLE_FIRE:
		case BOTH_FORCELONGLEAP_ATTACK2:
		case LS_A_BACK:
		case LS_A_BACK_CR:
		case LS_A_BACKSTAB:
		case LS_A_BACKSTAB_B:
		case LS_ROLL_STAB:
		case LS_A_LUNGE:
		case LS_A_JUMP_T__B_:
		case LS_A_JUMP_PALP_:
		case LS_A_FLIP_STAB:
		case LS_A_FLIP_SLASH:
		case LS_JUMPATTACK_DUAL:
		case LS_GRIEVOUS_LUNGE:
		case LS_JUMPATTACK_CART_LEFT:
		case LS_JUMPATTACK_CART_RIGHT:
		case LS_JUMPATTACK_STAFF_LEFT:
		case LS_JUMPATTACK_STAFF_RIGHT:
		case LS_BUTTERFLY_LEFT:
		case LS_BUTTERFLY_RIGHT:
		case LS_A_BACKFLIP_ATK:
		case LS_SPINATTACK_DUAL:
		case LS_SPINATTACK_GRIEV:
		case LS_SPINATTACK:
		case LS_LEAP_ATTACK:
		case LS_LEAP_ATTACK2:
		case LS_JUMPDASH_ATTACK:
		case LS_SWOOP_ATTACK_RIGHT:
		case LS_SWOOP_ATTACK_LEFT:
		case LS_TAUNTAUN_ATTACK_RIGHT:
		case LS_TAUNTAUN_ATTACK_LEFT:
		case LS_KICK_S:
		case LS_KICK_BF:
		case LS_KICK_RL:
		case LS_STABDOWN:
		case LS_STABDOWN_STAFF:
		case LS_STABDOWN_DUAL:
		case LS_STABDOWN_BACKHAND:
		case LS_SMASHDOWN_SINGLE:
		case LS_SMASHDOWN_STAFF:
		case LS_SMASHDOWN_DUAL:
		case LS_DUAL_SPIN_PROTECT:
		case LS_DUAL_SPIN_PROTECT_GRIE:
		case LS_STAFF_SOULCAL:
		case LS_YODA_SPECIAL:
		case LS_A1_SPECIAL:
		case LS_A2_SPECIAL:
		case LS_A3_SPECIAL:
		case LS_A4_SPECIAL:
		case LS_A5_SPECIAL:
		case LS_GRIEVOUS_SPECIAL:
		case LS_UPSIDE_DOWN_ATTACK:
		case LS_PULL_ATTACK_STAB:
		case LS_PULL_ATTACK_SWING:
		case LS_SPINATTACK_ALORA:
		case LS_DUAL_FB:
		case LS_DUAL_LR:
		case LS_HILT_BASH:
		case LS_SMACK_R:
		case LS_SMACK_L:
			return qfalse;
		default:;
		}

		if (PM_SaberInAttackPure(move))
		{
			return qfalse;
		}
		if (PM_SaberInStart(move))
		{
			return qfalse;
		}
		if (PM_SaberInTransition(move))
		{
			return qfalse;
		}
		if (PM_SaberInBounce(move))
		{
			return qfalse;
		}
		if (PM_SaberInBrokenParry(move))
		{
			return qfalse;
		}
		if (PM_SaberInDeflect(move))
		{
			return qfalse;
		}
		if (PM_SaberInParry(move))
		{
			return qfalse;
		}
		if (PM_SaberInKnockaway(move))
		{
			return qfalse;
		}
		if (PM_SaberInReflect(move))
		{
			return qfalse;
		}
	}
	switch (anim)
	{
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_A6_FB_MD9:
	case BOTH_A6_LR_MD9:
	case BOTH_A7_HILT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_STABDOWN_STAFF_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_STABDOWN_BACKHAND_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_A2_STABBACK1:
	case BOTH_A2_STABBACK1B:
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_ALORA_SPIN_SLASH_MD2:
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SMACK_R:
	case BOTH_SMACK_L:
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_DL_T_SB_1_W:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_DL_T_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
	case BOTH_LK_DL_ST_T_SB_1_W:
	case BOTH_LK_DL_S_S_SB_1_W:
	case BOTH_LK_DL_S_T_SB_1_W:
	case BOTH_LK_ST_DL_S_SB_1_W:
	case BOTH_LK_ST_DL_T_SB_1_W:
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
	case BOTH_HANG_ATTACK:
		return qfalse;
	default:;
	}
	return qtrue;
}

saberMoveName_t pm_broken_parry_for_attack(const int move)
{
	switch (saberMoveData[move].startQuad)
	{
	case Q_B:
		return LS_V1_B_;
	case Q_BR:
		return LS_V1_BR;
	case Q_R:
		return LS_V1__R;
	case Q_TR:
		return LS_V1_TR;
	case Q_T:
		return LS_V1_T_;
	case Q_TL:
		return LS_V1_TL;
	case Q_L:
		return LS_V1__L;
	case Q_BL:
		return LS_V1_BL;
	default:;
	}
	return LS_NONE;
}

saberMoveName_t pm_block_the_attack(const int move)
{
	switch (move)
	{
	case BLOCKED_FRONT:
	case BLOCKED_BLOCKATTACK_FRONT:
	case BLOCKED_TOP: //LS_PARRY_UP:
		return LS_K1_T_; //push up
	case BLOCKED_BLOCKATTACK_RIGHT:
	case BLOCKED_UPPER_RIGHT: //LS_PARRY_UR:
	default:
		return LS_BLOCK_FULL_RIGHT; //push up, slightly to right
	case BLOCKED_BLOCKATTACK_LEFT:
	case BLOCKED_UPPER_LEFT: //LS_PARRY_UL:
		return LS_BLOCK_FULL_LEFT; //push up and to left
	case BLOCKED_LOWER_RIGHT: //LS_PARRY_LR:
		return LS_K1_BR; //push down and to left
	case BLOCKED_LOWER_LEFT: //LS_PARRY_LL:
		return LS_K1_BL; //push down and to right
	}
}

int g_block_the_attack(const int move)
{
	switch (move)
	{
	case LS_REFLECT_ATTACK_FRONT:
	case LS_PARRY_FRONT:
	case LS_PARRY_WALK:
	case LS_PARRY_WALK_DUAL:
	case LS_PARRY_WALK_STAFF:
	case LS_PARRY_UP:
		return LS_K1_T_; //push up
	case LS_REFLECT_ATTACK_RIGHT:
	case LS_PARRY_UR:
	default:
		return LS_BLOCK_FULL_RIGHT; //push up, slightly to right
	case LS_REFLECT_ATTACK_LEFT:
	case LS_PARRY_UL:
		return LS_BLOCK_FULL_LEFT; //push up and to left
	case LS_PARRY_LR:
		return LS_K1_BR; //push down and to left
	case LS_PARRY_LL:
		return LS_K1_BL; //push down and to right
	}
}

saberMoveName_t PM_KnockawayForParry(const int move)
{
	switch (move)
	{
	case BLOCKED_FRONT:
	case BLOCKED_BLOCKATTACK_FRONT:
	case BLOCKED_TOP: //LS_PARRY_UP:
		return LS_K1_T_; //push up
	case BLOCKED_BLOCKATTACK_RIGHT:
	case BLOCKED_UPPER_RIGHT: //LS_PARRY_UR:
	default:
		return LS_K1_TR; //push up, slightly to right
	case BLOCKED_BLOCKATTACK_LEFT:
	case BLOCKED_UPPER_LEFT: //LS_PARRY_UL:
		return LS_K1_TL; //push up and to left
	case BLOCKED_LOWER_RIGHT: //LS_PARRY_LR:
		return LS_K1_BR; //push down and to left
	case BLOCKED_LOWER_LEFT: //LS_PARRY_LL:
		return LS_K1_BL; //push down and to right
	}
}

saberMoveName_t PM_KnockawayForParryOld(const int move)
{
	switch (move)
	{
	case BLOCKED_FRONT:
	case BLOCKED_BLOCKATTACK_FRONT:
	case BLOCKED_TOP: //LS_PARRY_UP:
		return LS_K1_T_; //push up
	case BLOCKED_BLOCKATTACK_RIGHT:
	case BLOCKED_UPPER_RIGHT: //LS_PARRY_UR:
	default:
		return LS_REFLECT_ATTACK_RIGHT; //push up, slightly to right
	case BLOCKED_BLOCKATTACK_LEFT:
	case BLOCKED_UPPER_LEFT: //LS_PARRY_UL:
		return LS_REFLECT_ATTACK_LEFT; //push up and to left
	case BLOCKED_LOWER_RIGHT: //LS_PARRY_LR:
		return LS_K1_BR; //push down and to left
	case BLOCKED_LOWER_LEFT: //LS_PARRY_LL:
		return LS_K1_BL; //push down and to right
	}
}

saberMoveName_t PM_AnimateOldKnockBack(const int move)
{
	switch (move)
	{
	case BLOCKED_FRONT:
	case BLOCKED_BLOCKATTACK_FRONT:
	case BLOCKED_TOP: //LS_PARRY_UP:
		return LS_K1_T_; //push up
	case BLOCKED_BLOCKATTACK_RIGHT:
	case BLOCKED_UPPER_RIGHT: //LS_PARRY_UR:
	default:
		return LS_KNOCK_RIGHT; //push up, slightly to right
	case BLOCKED_BLOCKATTACK_LEFT:
	case BLOCKED_UPPER_LEFT: //LS_PARRY_UL:
		return LS_KNOCK_LEFT; //push up and to left
	case BLOCKED_LOWER_RIGHT: //LS_PARRY_LR:
		return LS_K1_BR; //push down and to left
	case BLOCKED_LOWER_LEFT: //LS_PARRY_LL:
		return LS_K1_BL; //push down and to right
	}
}

int G_AnimateOldKnockBack(const int move)
{
	switch (move)
	{
	case LS_REFLECT_ATTACK_FRONT:
	case LS_PARRY_FRONT:
	case LS_PARRY_WALK:
	case LS_PARRY_WALK_DUAL:
	case LS_PARRY_WALK_STAFF:
	case LS_PARRY_UP:
		return LS_K1_T_; //push up
	case LS_REFLECT_ATTACK_RIGHT:
	case LS_PARRY_UR:
	default:
		return LS_KNOCK_RIGHT; //push up, slightly to right
	case LS_REFLECT_ATTACK_LEFT:
	case LS_PARRY_UL:
		return LS_KNOCK_LEFT; //push up and to left
	case LS_PARRY_LR:
		return LS_K1_BR; //push down and to left
	case LS_PARRY_LL:
		return LS_K1_BL; //push down and to right
	}
}

qboolean PM_InRollIgnoreTimer(const playerState_t* ps)
{
	// Check the argument, not the global pm (stale outside Pmove, e.g. when called from ClientThink).
	if (!ps)
	{
		return qfalse;
	}

	switch (ps->legsAnim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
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

qboolean PM_InRoll(const playerState_t* ps)
{
	// Check the argument, not the global pm (stale outside Pmove, e.g. when called from ClientThink).
	if (!ps)
	{
		return qfalse;
	}
	if (ps->legsTimer && PM_InRollIgnoreTimer(ps))
	{
		return qtrue;
	}

	return qfalse;
}

qboolean BG_InRoll(const playerState_t* ps, const int anim)
{
	switch (anim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
		if (ps->legsTimer > 0)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}

static qboolean BG_InSpecialDeathAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DEATH_ROLL: //# Death anim from a roll
	case BOTH_DEATH_FLIP: //# Death anim from a flip
	case BOTH_DEATH_SPIN_90_R: //# Death anim when facing 90 degrees right
	case BOTH_DEATH_SPIN_90_L: //# Death anim when facing 90 degrees left
	case BOTH_DEATH_SPIN_180: //# Death anim when facing backwards
	case BOTH_DEATH_LYING_UP: //# Death anim when lying on back
	case BOTH_DEATH_LYING_DN: //# Death anim when lying on front
	case BOTH_DEATH_FALLING_DN: //# Death anim when falling on face
	case BOTH_DEATH_FALLING_UP: //# Death anim when falling on back
	case BOTH_DEATH_CROUCHED: //# Death anim when crouched
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean BG_InDeathAnim(const int anim)
{
	//Purposely does not cover stumble death and fall death...
	switch (anim)
	{
	case BOTH_DEATH14_SITUP_MD9:
	case BOTH_DEATH4_MD9:
	case BOTH_DEATH1: //# First Death anim
	case BOTH_DEATH2: //# Second Death anim
	case BOTH_DEATH3: //# Third Death anim
	case BOTH_DEATH4: //# Fourth Death anim
	case BOTH_DEATH5: //# Fifth Death anim
	case BOTH_DEATH6: //# Sixth Death anim
	case BOTH_DEATH7: //# Seventh Death anim
	case BOTH_DEATH8: //#
	case BOTH_DEATH9: //#
	case BOTH_DEATH10: //#
	case BOTH_DEATH11: //#
	case BOTH_DEATH12: //#
	case BOTH_DEATH13: //#
	case BOTH_DEATH14: //#
	case BOTH_DEATH14_UNGRIP: //# Desann's end death (cin #35)
	case BOTH_DEATH14_SITUP: //# Tavion sitting up after having been thrown (cin #23)
	case BOTH_DEATH15: //#
	case BOTH_DEATH16: //#
	case BOTH_DEATH17: //#
	case BOTH_DEATH18: //#
	case BOTH_DEATH19: //#
	case BOTH_DEATH20: //#
	case BOTH_DEATH21: //#
	case BOTH_DEATH22: //#
	case BOTH_DEATH23: //#
	case BOTH_DEATH24: //#
	case BOTH_DEATH25: //#

	case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
	case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
	case BOTH_DEATHFORWARD3: //# Tavion's falling in cin# 23
	case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
	case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward

	case BOTH_DEATH1IDLE: //# Idle while close to death
	case BOTH_LYINGDEATH1: //# Death to play when killed lying down
	case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
	case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
	case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
	case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
		//# #sep case BOTH_ DEAD POSES # Should be last frame of corresponding previous anims
	case BOTH_DEAD1: //# First Death finished pose
	case BOTH_DEAD2: //# Second Death finished pose
	case BOTH_DEAD3: //# Third Death finished pose
	case BOTH_DEAD4: //# Fourth Death finished pose
	case BOTH_DEAD5: //# Fifth Death finished pose
	case BOTH_DEAD6: //# Sixth Death finished pose
	case BOTH_DEAD7: //# Seventh Death finished pose
	case BOTH_DEAD8: //#
	case BOTH_DEAD9: //#
	case BOTH_DEAD10: //#
	case BOTH_DEAD11: //#
	case BOTH_DEAD12: //#
	case BOTH_DEAD13: //#
	case BOTH_DEAD14: //#
	case BOTH_DEAD15: //#
	case BOTH_DEAD16: //#
	case BOTH_DEAD17: //#
	case BOTH_DEAD18: //#
	case BOTH_DEAD19: //#
	case BOTH_DEAD20: //#
	case BOTH_DEAD21: //#
	case BOTH_DEAD22: //#
	case BOTH_DEAD23: //#
	case BOTH_DEAD24: //#
	case BOTH_DEAD25: //#
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
	case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
	case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
	case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
	case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
	case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
		//# #sep case BOTH_ DEAD TWITCH/FLOP # React to being shot from death poses
	case BOTH_DEADFLOP1: //# React to being shot from First Death finished pose
	case BOTH_DEADFLOP2: //# React to being shot from Second Death finished pose
	case BOTH_DISMEMBER_HEAD1: //#
	case BOTH_DISMEMBER_TORSO1: //#
	case BOTH_DISMEMBER_LLEG: //#
	case BOTH_DISMEMBER_RLEG: //#
	case BOTH_DISMEMBER_RARM: //#
	case BOTH_DISMEMBER_LARM: //#
		return qtrue;
	default:
		return BG_InSpecialDeathAnim(anim);
	}
}

qboolean PM_InKnockDownOnly(const int anim)
{
	switch (anim)
	{
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_InSaberLockOld(const int anim)
{
	switch (anim)
	{
	case BOTH_BF2LOCK:
	case BOTH_BF1LOCK:
	case BOTH_CWCIRCLELOCK:
	case BOTH_CCWCIRCLELOCK:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InSaberLock(const int anim)
{
	switch (anim)
	{
	case BOTH_LK_S_DL_S_L_1: //lock if I'm using single vs. a dual
	case BOTH_LK_S_DL_T_L_1: //lock if I'm using single vs. a dual
	case BOTH_LK_S_ST_S_L_1: //lock if I'm using single vs. a staff
	case BOTH_LK_S_ST_T_L_1: //lock if I'm using single vs. a staff
	case BOTH_LK_S_S_S_L_1: //lock if I'm using single vs. a single and I initiated
	case BOTH_LK_S_S_T_L_1: //lock if I'm using single vs. a single and I initiated
	case BOTH_LK_DL_DL_S_L_1: //lock if I'm using dual vs. dual and I initiated
	case BOTH_LK_DL_DL_T_L_1: //lock if I'm using dual vs. dual and I initiated
	case BOTH_LK_DL_ST_S_L_1: //lock if I'm using dual vs. a staff
	case BOTH_LK_DL_ST_T_L_1: //lock if I'm using dual vs. a staff
	case BOTH_LK_DL_S_S_L_1: //lock if I'm using dual vs. a single
	case BOTH_LK_DL_S_T_L_1: //lock if I'm using dual vs. a single
	case BOTH_LK_ST_DL_S_L_1: //lock if I'm using staff vs. dual
	case BOTH_LK_ST_DL_T_L_1: //lock if I'm using staff vs. dual
	case BOTH_LK_ST_ST_S_L_1: //lock if I'm using staff vs. a staff and I initiated
	case BOTH_LK_ST_ST_T_L_1: //lock if I'm using staff vs. a staff and I initiated
	case BOTH_LK_ST_S_S_L_1: //lock if I'm using staff vs. a single
	case BOTH_LK_ST_S_T_L_1: //lock if I'm using staff vs. a single
	case BOTH_LK_S_S_S_L_2:
	case BOTH_LK_S_S_T_L_2:
	case BOTH_LK_DL_DL_S_L_2:
	case BOTH_LK_DL_DL_T_L_2:
	case BOTH_LK_ST_ST_S_L_2:
	case BOTH_LK_ST_ST_T_L_2:
		return qtrue;
	default:
		return BG_InSaberLockOld(anim);
	}
	//return qfalse;
}

//Called only where pm is valid (not all require pm, but some do):
qboolean PM_InCartwheel(const int anim)
{
	switch (anim)
	{
	case BOTH_ARIAL_LEFT_MD9:
	case BOTH_ARIAL_RIGHT_MD9:
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InButterfly(const int anim)
{
	switch (anim)
	{
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_StandingAnim(const int anim)
{
	if (BG_GunStancePoseAnim(anim))
	{
		return qtrue; // the gun stances of the weapon set (bg_gunStance)
	}
	//NOTE: does not check idles or special (cinematic) stands
	switch (anim)
	{
	case BOTH_STAND1_BDROID:
	case BOTH_ATTACK3_BDROID:
	case BOTH_STANDYODA_STICK:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND1_REELO:
	case BOTH_SABER_REY_STANCE_MD9:
	case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
	case BOTH_SABEREADY_STANCE_MD9:
	case BOTH_SABERSTAFF_STANCE_ALT_MD9:
	case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
	case BOTH_SABERYODA_STANCE_MD9:
	case BOTH_STANDMELEE:
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_LUKE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_MACE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSLOW_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_LUKE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_JKA_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_MACE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDESANN_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDESANN_STANCE_JKA_MACE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA: // SP's JKA-table stances (SP lists them next to the plain ones; their style
	case BOTH_SABERSLOW_STANCE_JKA: // versions count as these through BG_UnstyleAnim)
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERSTANCE_STANCE: //similar to stand2
	case BOTH_SABERYODA_STANCE: //YODA saber style
	case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
	case BOTH_SABERDUAL_STANCE_ALT: //alt dual
	case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
	case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
	case BOTH_SABEROBI_STANCE: //obiwan
	case BOTH_SABEREADY_STANCE: //ready
	case BOTH_SABER_REY_STANCE: //rey
	case BOTH_STAND1:
	case BOTH_STAND2:
	case BOTH_STAND3:
	case BOTH_GUARD_IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_STAND4:
	case BOTH_ATTACK3:
	case BOTH_ATTACK5:
	case BOTH_ATTACK6:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_StandingAtReadyAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_SABERFAST_STANCE_JKA:
	case BOTH_SABERFAST_STANCE_JKA_ANI:
	case BOTH_SABERFAST_STANCE_JKA_BEN:
	case BOTH_SABERFAST_STANCE_JKA_VADER:
	case BOTH_SABERFAST_STANCE_JKA_PAL:
	case BOTH_SABERFAST_STANCE_JKA_DOOKU:
	case BOTH_SABERFAST_STANCE_JKA_MAUL:
	case BOTH_SABERFAST_STANCE_JKA_LUKE:
	case BOTH_SABERFAST_STANCE_JKA_MACE:
	case BOTH_SABERFAST_STANCE_JKA_OBI:
	case BOTH_SABERFAST_STANCE_JKA_KOTOR:
	case BOTH_SABERFAST_STANCE_JKA_DF2:
	case BOTH_SABERFAST_STANCE_JKA_OBI3:
	case BOTH_SABERFAST_STANCE_JKA_REN:
	case BOTH_SABERFAST_STANCE_JKA_REY:
	case BOTH_SABERFAST_STANCE_JKA_CAL:
	case BOTH_SABERSLOW_STANCE_JKA:
	case BOTH_SABERSLOW_STANCE_JKA_ANI:
	case BOTH_SABERSLOW_STANCE_JKA_BEN:
	case BOTH_SABERSLOW_STANCE_JKA_VADER:
	case BOTH_SABERSLOW_STANCE_JKA_GALEN:
	case BOTH_SABERSLOW_STANCE_JKA_LUKE:
	case BOTH_SABERSLOW_STANCE_JKA_GON:
	case BOTH_SABERSLOW_STANCE_JKA_OBI:
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
	case BOTH_SABERSLOW_STANCE_JKA_DF2:
	case BOTH_SABERSLOW_STANCE_JKA_OBI3:
	case BOTH_SABERSLOW_STANCE_JKA_REN:
	case BOTH_SABERSLOW_STANCE_JKA_REY:
	case BOTH_SABERSLOW_STANCE_JKA_PAL:
	case BOTH_SABERSLOW_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERSTAFF_STANCE_JKA_MD:
	case BOTH_SABERSTAFF_STANCE_JKA_KOTOR:
	case BOTH_SABERSTAFF_STANCE_JKA_DF2:
	case BOTH_SABERSTAFF_STANCE_JKA_BDROID:
	case BOTH_SABERSTAFF_STANCE_JKA_CAL:
	case BOTH_SABERSTAFF_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_WALK_STANCE:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA_GALEN:
	case BOTH_SABERDUAL_STANCE_JKA_MD:
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
	case BOTH_SABERDUAL_STANCE_JKA_DF2:
	case BOTH_SABERDUAL_STANCE_JKA_CAL:
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
	case BOTH_SABERDUAL_STANCE_JKA_PAL:
	case BOTH_SABERDUAL_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_BEN:
	case BOTH_SABERTAVION_STANCE_JKA_YODA:
	case BOTH_SABERTAVION_STANCE_JKA_VADER:
	case BOTH_SABERTAVION_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_MACE:
	case BOTH_SABERTAVION_STANCE_JKA_DF2:
	case BOTH_SABERTAVION_STANCE_JKA_OBI3:
	case BOTH_SABERTAVION_STANCE_JKA_REN:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERDESANN_STANCE_JKA_ANI:
	case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
	case BOTH_SABERDESANN_STANCE_JKA_MACE:
	case BOTH_SABERDESANN_STANCE_JKA_DF2:
	case BOTH_SABERDESANN_STANCE_JKA_CAL:
	case BOTH_STAND1_BDROID:
	case BOTH_STAND1IDLE1_YODA:
	case BOTH_STAND1IDLE1_VADER:
	case BOTH_STAND1IDLE1_GALEN:
	case BOTH_STAND1IDLE1_JANGO:
	case BOTH_STAND1IDLE1_BDROID:
	case BOTH_STAND1IDLE1_CAL:
	case BOTH_STAND1IDLE1_GRIEV:
	case BOTH_STAND1IDLE1_PAL:
	case BOTH_STAND1IDLE1_MAUL:
	case BOTH_STAND9IDLE1_ANI:
	case BOTH_STAND9IDLE1_MD:
	case BOTH_STAND2IDLE1_ANI:
	case BOTH_STAND2IDLE1_VADER:
	case BOTH_STAND2IDLE1_GALEN:
	case BOTH_STAND2IDLE1_LUKE:
	case BOTH_STAND2IDLE1_GON:
	case BOTH_STAND2IDLE1_MACE:
	case BOTH_STAND2IDLE1_OBI:
	case BOTH_STAND2IDLE1_KOTOR:
	case BOTH_STAND2IDLE1_DF2:
	case BOTH_STAND2IDLE1_OBI3:
	case BOTH_STAND2IDLE1_REN:
	case BOTH_STAND2IDLE1_REY:
	case BOTH_STAND2IDLE1_PAL:
	case BOTH_STAND3IDLE1_BDROID:
	case BOTH_STAND3IDLE1_JANGO:
	case BOTH_STANDYODA_STICK:
	case BOTH_STANDYODAIDLE_STICK:
	case BOTH_STANDYODAIDLE_STICK_YODA:
	case TORSO_WEAPONIDLE2_JANGO:
	case TORSO_WEAPONIDLE2_CLO:
	case TORSO_WEAPONIDLE2_REB:
	case TORSO_WEAPONIDLE2P:
	case TORSO_WEAPONIDLE3_BDROID:
	case TORSO_WEAPONIDLE4_BDROID:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STAND1_REELO:
	case BOTH_STAND5_REELO:
	case BOTH_STAND5_MD9:
	case TORSO_WEAPONIDLE2_MD9:
	case BOTH_SABER_REY_STANCE_MD9:
	case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
	case BOTH_SABEREADY_STANCE_MD9:
	case BOTH_SABERSTAFF_STANCE_ALT_MD9:
	case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
	case BOTH_SABERYODA_STANCE_MD9:
	case BOTH_STANDMELEE:
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERSTANCE_STANCE: //similar to stand2
	case BOTH_SABERYODA_STANCE: //YODA saber style
	case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
	case BOTH_SABERDUAL_STANCE_ALT: //alt dual
	case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
	case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
	case BOTH_SABEROBI_STANCE: //obiwan
	case BOTH_SABEREADY_STANCE: //ready
	case BOTH_SABER_REY_STANCE: //rey
	case BOTH_STAND1:
	case BOTH_STAND1IDLE1:
	case BOTH_STAND2:
	case BOTH_STAND2IDLE1:
	case BOTH_STAND2IDLE2:
	case BOTH_STAND3:
	case BOTH_GUARD_IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_STAND3IDLE1:
	case BOTH_STAND4:
	case BOTH_STAND5:
	case BOTH_STAND5IDLE1:
	case BOTH_MENUIDLE1:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE4:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InKnockDownOnGround(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_RELEASED:
	{
		//at end of fall down anim
		return qtrue;
	}
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
		if (BG_AnimLength(0, (animNumber_t)ps->legsAnim) - ps->legsTimer < 500)
		{
			//at beginning of getup anim
			return qtrue;
		}
		break;
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		if (BG_AnimLength(0, (animNumber_t)ps->legsAnim) - ps->legsTimer < 500)
		{
			//at beginning of getup anim
			return qtrue;
		}
		break;
	case BOTH_LK_DL_ST_T_SB_1_L:
		if (ps->legsTimer < 1000)
		{
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsTimer < 300)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}

qboolean BG_StabDownAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STABDOWN_STAFF_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_STABDOWN_BACKHAND_MD9:
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

saberMoveName_t PM_SaberBounceForAttack(const int move)
{
	switch (saberMoveData[move].startQuad)
	{
	case Q_B:
	case Q_BR:
		return LS_B1_BR;
	case Q_R:
		return LS_B1__R;
	case Q_TR:
		return LS_B1_TR;
	case Q_T:
		return LS_B1_T_;
	case Q_TL:
		return LS_B1_TL;
	case Q_L:
		return LS_B1__L;
	case Q_BL:
		return LS_B1_BL;
	default:;
	}
	return LS_NONE;
}

int invert_quad(const int quad)
{
	//Returns the reflection quad for the given quad.
	//This is used for setting a player's block direction based on his attacker's move's start/end quad.
	switch (quad)
	{
	case Q_B:
		return Q_B;
	case Q_BR:
		return Q_BL;
	case Q_R:
		return Q_L;
	case Q_TR:
		return Q_TL;
	case Q_T:
		return Q_T;
	case Q_TL:
		return Q_TR;
	case Q_L:
		return Q_R;
	case Q_BL:
		return Q_BR;
	default:
		return quad;
	}
}

int pm_saber_deflection_for_quad(const int quad)
{
	switch (quad)
	{
	case Q_B:
		return LS_D1_B_;
	case Q_BR:
		return LS_D1_BR;
	case Q_R:
		return LS_D1__R;
	case Q_TR:
		return LS_D1_TR;
	case Q_T:
		return LS_D1_T_;
	case Q_TL:
		return LS_D1_TL;
	case Q_L:
		return LS_D1__L;
	case Q_BL:
		return LS_D1_BL;
	default:;
	}
	return LS_NONE;
}

qboolean PM_SaberInDeflect(const int move)
{
	if (move >= LS_D1_BR && move <= LS_D1_B_)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInParry(const int move)
{
	if (move >= LS_PARRY_UP && move <= LS_REFLECT_ATTACK_FRONT)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInKnockaway(const int move)
{
	switch (move)
	{
	case LS_K1_T_:
	case LS_K1_TR:
	case LS_K1_TL:
	case LS_K1_BR:
	case LS_K1_BL:
		//
	case LS_BLOCK_FULL_RIGHT:
	case LS_BLOCK_FULL_LEFT:
	case LS_REFLECT_ATTACK_RIGHT:
	case LS_REFLECT_ATTACK_LEFT:
	case LS_PERFECTBLOCK_RIGHT:
	case LS_PERFECTBLOCK_LEFT:
	case LS_KNOCK_RIGHT:
	case LS_KNOCK_LEFT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInReflect(const int move)
{
	if (move >= LS_REFLECT_UP && move <= LS_REFLECT_LL)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInStart(const int move)
{
	if (move >= LS_S_TL2BR && move <= LS_S_T2B)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInReturn(const int move)
{
	if (move >= LS_R_TL2BR && move <= LS_R_T2B)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean BG_SaberInReturn(const int move)
{
	return PM_SaberInReturn(move);
}

qboolean PM_SaberInbackblock(const int move)
{
	switch (move)
	{
	case BOTH_P6_S1_B1__MD9:
	case BOTH_P7_S1_B1_:
	case BOTH_P6_S1_B1_:
	case BOTH_P1_S1_B1_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_IsInBlockingAnim(const int move)
{
	switch (move)
	{
	case BOTH_P1_S1_B__GALEN:
	case BOTH_P6_S1_B__GALEN:
	case BOTH_P7_S1_B__GALEN:
	case BOTH_P6_S6_BL_MD:
	case BOTH_P6_S6_BR_MD:
	case BOTH_P6_S6_T__MD:
	case BOTH_P7_S7_BL_MD:
	case BOTH_P7_S7_BR_MD:
	case BOTH_P7_S7_BL_MD_GALEN:
	case BOTH_P7_S7_BR_MD_GALEN:
	case BOTH_P7_S7_T__MD_GALEN:
	case BOTH_P7_S7_TL_MD_GALEN:
	case BOTH_P7_S7_TR_MD_GALEN:
	case BOTH_P6_S1_B1__MD9:
	case BOTH_P1_S1_T_:
	case BOTH_P1_S1_T1_:
	case BOTH_P1_S1_BL:
	case BOTH_P1_S1_BR:
	case BOTH_P1_S1_TL:
	case BOTH_P1_S1_TR:
	case BOTH_P1_S1_B_:
	case BOTH_P1_S1_B1_:

	case BOTH_P6_S6_T_:
	case BOTH_P6_S6_BL:
	case BOTH_P6_S6_BR:
	case BOTH_P6_S6_TL:
	case BOTH_P6_S6_TR:
	case BOTH_P6_S1_B_:
	case BOTH_P6_S1_B1_:

	case BOTH_P7_S7_T_:
	case BOTH_P7_S7_BL:
	case BOTH_P7_S7_BR:
	case BOTH_P7_S7_TL:
	case BOTH_P7_S7_TR:
	case BOTH_P7_S1_B_:
	case BOTH_P7_S1_B1_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InSaberAnim(const int anim)
{
	if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_H1_S1_BR))
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInMassiveBounce(const int anim)
{
	switch (anim)
	{
	case BOTH_B1_BL____MD9:
	case BOTH_B1_BR____MD9:
	case BOTH_B1_TL____MD9:
	case BOTH_B1_TR____MD9:
	case BOTH_B1_T_____MD9:
	case BOTH_B1__L____MD9:
	case BOTH_B1__R____MD9:
	case BOTH_B2_BL____MD9:
	case BOTH_B2_BR____MD9:
	case BOTH_B2_TL____MD9:
	case BOTH_B2_TR____MD9:
	case BOTH_B2_T_____MD9:
	case BOTH_B2__L____MD9:
	case BOTH_B2__R____MD9:
	case BOTH_B3_BL____MD9:
	case BOTH_B3_BR____MD9:
	case BOTH_B3_TL____MD9:
	case BOTH_B3_TR____MD9:
	case BOTH_B3_T_____MD9:
	case BOTH_B3__L____MD9:
	case BOTH_B3__R____MD9:
	case BOTH_K1_S1_T__MD9:
	case BOTH_K6_S6_T__MD9:
	case BOTH_K7_S7_B__MD9:
	case BOTH_K7_S7_T__MD9:
	case BOTH_BASHED1:
	case BOTH_H1_S1_T_:
	case BOTH_H1_S1_TR:
	case BOTH_H1_S1_TL:
	case BOTH_H1_S1_BL:
	case BOTH_H1_S1_B_:
	case BOTH_H1_S1_BR:
		//
	case BOTH_V1_BR_S1:
	case BOTH_V1__R_S1:
	case BOTH_V1_TR_S1:
	case BOTH_V1_T__S1:
	case BOTH_V1_TL_S1:
	case BOTH_V1__L_S1:
	case BOTH_V1_BL_S1:
	case BOTH_V1_B__S1:
		//
	case BOTH_V6_BR_S6:
	case BOTH_V6__R_S6:
	case BOTH_V6_TR_S6:
	case BOTH_V6_T__S6:
	case BOTH_V6_TL_S6:
	case BOTH_V6__L_S6:
	case BOTH_V6_BL_S6:
	case BOTH_V6_B__S6:
		//
	case BOTH_V7_BR_S7:
	case BOTH_V7__R_S7:
	case BOTH_V7_TR_S7:
	case BOTH_V7_T__S7:
	case BOTH_V7_TL_S7:
	case BOTH_V7__L_S7:
	case BOTH_V7_BL_S7:
	case BOTH_V7_B__S7:
		//
	case BOTH_B1_BL___:
	case BOTH_B1_BR___:
	case BOTH_B1_TL___:
	case BOTH_B1_TR___:
	case BOTH_B1_T____:
	case BOTH_B1__L___:
	case BOTH_B1__R___:
		//
	case BOTH_B2_BL___:
	case BOTH_B2_BR___:
	case BOTH_B2_TL___:
	case BOTH_B2_TR___:
	case BOTH_B2_T____:
	case BOTH_B2__L___:
	case BOTH_B2__R___:
		//
	case BOTH_B3_BL___:
	case BOTH_B3_BR___:
	case BOTH_B3_TL___:
	case BOTH_B3_TR___:
	case BOTH_B3_T____:
	case BOTH_B3__L___:
	case BOTH_B3__R___:
		//
	case BOTH_B4_BL___:
	case BOTH_B4_BR___:
	case BOTH_B4_TL___:
	case BOTH_B4_TR___:
	case BOTH_B4_T____:
	case BOTH_B4__L___:
	case BOTH_B4__R___:
		//
	case BOTH_B5_BL___:
	case BOTH_B5_BR___:
	case BOTH_B5_TL___:
	case BOTH_B5_TR___:
	case BOTH_B5_T____:
	case BOTH_B5__L___:
	case BOTH_B5__R___:
		//
	case BOTH_B6_BL___:
	case BOTH_B6_BR___:
	case BOTH_B6_TL___:
	case BOTH_B6_TR___:
	case BOTH_B6_T____:
	case BOTH_B6__L___:
	case BOTH_B6__R___:
		//
	case BOTH_B7_BL___:
	case BOTH_B7_BR___:
	case BOTH_B7_TL___:
	case BOTH_B7_TR___:
	case BOTH_B7_T____:
	case BOTH_B7__L___:
	case BOTH_B7__R___:
		//
	case BOTH_K1_S1_T_: //# knockaway saber top
	case BOTH_K1_S1_TR_OLD: //# knockaway saber top right
	case BOTH_K1_S1_TL_OLD: //# knockaway saber top left
	case BOTH_K1_S1_BL: //# knockaway saber bottom left
	case BOTH_K1_S1_B_: //# knockaway saber bottom
	case BOTH_K1_S1_BR: //# knockaway saber bottom right
		//
	case BOTH_K6_S6_T_: //# knockaway saber top
	case BOTH_K6_S6_TR: //# knockaway saber top right
	case BOTH_K6_S6_TL: //# knockaway saber top left
	case BOTH_K6_S6_BL: //# knockaway saber bottom left
	case BOTH_K6_S6_B_: //# knockaway saber bottom
	case BOTH_K6_S6_BR: //# knockaway saber bottom right
		//
	case BOTH_K7_S7_T_: //# knockaway saber top
	case BOTH_K7_S7_TR: //# knockaway saber top right
	case BOTH_K7_S7_TL: //# knockaway saber top left
	case BOTH_K7_S7_BL: //# knockaway saber bottom left
	case BOTH_K7_S7_B_: //# knockaway saber bottom
	case BOTH_K7_S7_BR: //# knockaway saber bottom right
		return qtrue;
	default:;
	}
	return qfalse;
}

int SabBeh_AnimateMassiveDualSlowBounce(const int anim)
{
	switch (anim)
	{
	case BOTH_H1_S1_T_:
		return BOTH_H6_S6_T_;
	case BOTH_H1_S1_TR:
		return BOTH_H6_S6_TR;
	case BOTH_H1_S1_TL:
		return BOTH_H6_S6_TL;
	case BOTH_H1_S1_BR:
		return BOTH_H6_S6_BR;
	case BOTH_H1_S1_BL:
		return BOTH_H6_S6_BL;
	case BOTH_H1_S1_B_:
		return BOTH_H6_S6_B_;
	default:;
	}
	return anim;
}

int SabBeh_AnimateMassiveStaffSlowBounce(const int anim)
{
	switch (anim)
	{
	case BOTH_H1_S1_T_:
		return BOTH_H7_S7_T_;
	case BOTH_H1_S1_TR:
		return BOTH_H7_S7_TR;
	case BOTH_H1_S1_TL:
		return BOTH_H7_S7_TL;
	case BOTH_H1_S1_BR:
		return BOTH_H7_S7_BR;
	case BOTH_H1_S1_BL:
		return BOTH_H7_S7_BL;
	case BOTH_H1_S1_B_:
		return BOTH_H7_S7_B_;
	default:;
	}
	return anim;
}

qboolean PM_SaberInBashedAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BASHED1:
	case BOTH_PAIN3:
	case BOTH_PAIN2:
	case BOTH_PAIN5:
	case BOTH_PAIN7:
	case BOTH_PAIN12:
	case BOTH_PAIN15:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean BG_InWalk(const int anim)
{
	switch (anim)
	{
	case BOTH_WALK_DUAL_MD9:
	case BOTH_WALK1:
	case BOTH_WALK1_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALK1_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALK1_MDA_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALK1_STICK_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALK1_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALK1TALKCOMM1:
	case BOTH_WALK2:
	case BOTH_WALK1_KYLE: // SJE 2026-12-02: the Kyle saber walk
	case BOTH_WALK1_LUKE: // SJE 2026-12-02: the Luke saber walk
	case BOTH_WALK1_CAL: // SJE 2026-12-02: the Cal Kestis saber walk
	case BOTH_WALK5:
	case BOTH_WALK6:
	case BOTH_WALK7:
	case BOTH_WALK_DUAL:
	case BOTH_WALK_DUAL_ANI: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALK_DUAL_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALK_STAFF:
	case BOTH_WALK_STAFF_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALKBACK1:
	case BOTH_WALKBACK1_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALKBACK1_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALKBACK2_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALKBACK2_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALKBACK_DUAL_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALKBACK_STAFF_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_WALKBACK2:
	case BOTH_WALKBACK_DUAL:
	case BOTH_WALKBACK_STAFF:
	case BOTH_MENUIDLE1:
	case BOTH_PARRY_WALK:
	case BOTH_PARRY_WALK_DUAL:
	case BOTH_PARRY_WALK_STAFF:
		return qtrue;

	default:
		return qfalse;
	}
}

qboolean PM_InForceGetUp(const playerState_t* ps)
{
	//racc - Are we in a getup animation that uses the Force?
	switch (ps->legsAnim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		if (ps->legsTimer)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}

qboolean PM_InGetUp(const playerState_t* ps)
{
	//racc - player in getup animation.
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
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		if (ps->legsTimer)
		{
			return qtrue;
		}
		break;
	default:
		return PM_InForceGetUp(ps);
	}
	//what the hell, redundant, but...
	return qfalse;
}

qboolean PM_Dyinganim(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_DEATH14_SITUP_MD9:
	case BOTH_DEATH4_MD9:
	case BOTH_DEATH1: //# First Death anim
	case BOTH_DEATH2: //# Second Death anim
	case BOTH_DEATH3: //# Third Death anim
	case BOTH_DEATH4: //# Fourth Death anim
	case BOTH_DEATH5: //# Fifth Death anim
	case BOTH_DEATH6: //# Sixth Death anim
	case BOTH_DEATH7: //# Seventh Death anim
	case BOTH_DEATH8: //#
	case BOTH_DEATH9: //#
	case BOTH_DEATH10: //#
	case BOTH_DEATH11: //#
	case BOTH_DEATH12: //#
	case BOTH_DEATH13: //#
	case BOTH_DEATH14: //#
	case BOTH_DEATH14_UNGRIP: //# Desann's end death (cin #35)
	case BOTH_DEATH14_SITUP: //# Tavion sitting up after having been thrown (cin #23)
	case BOTH_DEATH15: //#
	case BOTH_DEATH16: //#
	case BOTH_DEATH17: //#
	case BOTH_DEATH18: //#
	case BOTH_DEATH19: //#
	case BOTH_DEATH20: //#
	case BOTH_DEATH21: //#
	case BOTH_DEATH22: //#
	case BOTH_DEATH23: //#
	case BOTH_DEATH24: //#
	case BOTH_DEATH25: //#
	case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
	case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
	case BOTH_DEATHFORWARD3: //# Tavion's falling in cin# 23
	case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
	case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward
	case BOTH_DEATH1IDLE: //# Idle while close to death
	case BOTH_LYINGDEATH1: //# Death to play when killed lying down
	case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
	case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
	case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
	case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
	case BOTH_DEAD1: //# First Death finished pose
	case BOTH_DEAD2: //# Second Death finished pose
	case BOTH_DEAD3: //# Third Death finished pose
	case BOTH_DEAD4: //# Fourth Death finished pose
	case BOTH_DEAD5: //# Fifth Death finished pose
	case BOTH_DEAD6: //# Sixth Death finished pose
	case BOTH_DEAD7: //# Seventh Death finished pose
	case BOTH_DEAD8: //#
	case BOTH_DEAD9: //#
	case BOTH_DEAD10: //#
	case BOTH_DEAD11: //#
	case BOTH_DEAD12: //#
	case BOTH_DEAD13: //#
	case BOTH_DEAD14: //#
	case BOTH_DEAD15: //#
	case BOTH_DEAD16: //#
	case BOTH_DEAD17: //#
	case BOTH_DEAD18: //#
	case BOTH_DEAD19: //#
	case BOTH_DEAD20: //#
	case BOTH_DEAD21: //#
	case BOTH_DEAD22: //#
	case BOTH_DEAD23: //#
	case BOTH_DEAD24: //#
	case BOTH_DEAD25: //#
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
	case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
	case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
	case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
	case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
	case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
	case BOTH_DEADFLOP1: //# React to being shot from First Death finished pose
	case BOTH_DEADFLOP2: //# React to being shot from Second Death finished pose
	case BOTH_DISMEMBER_HEAD1: //#
	case BOTH_DISMEMBER_TORSO1: //#
	case BOTH_DISMEMBER_LLEG: //#
	case BOTH_DISMEMBER_RLEG: //#
	case BOTH_DISMEMBER_RARM: //#
	case BOTH_DISMEMBER_LARM: //#
	case BOTH_DEATH_ROLL: //# Death anim from a roll
	case BOTH_DEATH_FLIP: //# Death anim from a flip
	case BOTH_DEATH_SPIN_90_R: //# Death anim when facing 90 degrees right
	case BOTH_DEATH_SPIN_90_L: //# Death anim when facing 90 degrees left
	case BOTH_DEATH_SPIN_180: //# Death anim when facing backwards
	case BOTH_DEATH_LYING_UP: //# Death anim when lying on back
	case BOTH_DEATH_LYING_DN: //# Death anim when lying on front
	case BOTH_DEATH_FALLING_DN: //# Death anim when falling on face
	case BOTH_DEATH_FALLING_UP: //# Death anim when falling on back
	case BOTH_DEATH_CROUCHED: //# Death anim when crouched
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean PM_InKnockDown(const playerState_t* ps)
{
	// Check the argument, not the global pm (stale outside Pmove, e.g. when called from ClientThink).
	if (!ps)
	{
		return qfalse;
	}

	switch (ps->legsAnim)
	{
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_RELEASED:
		return qtrue;
	case BOTH_LK_DL_ST_T_SB_1_L:
		if (ps->legsTimer < 550)
		{
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsTimer < 300)
		{
			return qtrue;
		}
		break;
	default:
		return PM_InGetUp(ps);
	}
	return qfalse;
}

qboolean BG_InFlipBack(const int anim)
{
	switch (anim)
	{
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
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
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_BASHED1:
	case BOTH_PAIN2:
	case BOTH_PAIN3:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InSlapDown(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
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
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_BASHED1:
		return qtrue;
	default:;
	}
	return qfalse;
}

int pm_power_level_for_saber_anims(const playerState_t* ps)
{
	const int anim = ps->torsoAnim;
	const int anim_timer = ps->torsoAnim;
	const int anim_time_elapsed = BG_AnimLength(0, anim) - anim_timer;

	if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_D1_B____))
	{
		return FORCE_LEVEL_1;
	}
	if (BG_InAnimRange(anim, BOTH_A2_T__B_, BOTH_D2_B____))
	{
		return FORCE_LEVEL_2;
	}
	if (BG_InAnimRange(anim, BOTH_A3_T__B_, BOTH_D3_B____))
	{
		return FORCE_LEVEL_3;
	}
	if (BG_InAnimRange(anim, BOTH_A4_T__B_, BOTH_D4_B____))
	{
		//desann
		return FORCE_LEVEL_4;
	}
	if (BG_InAnimRange(anim, BOTH_A5_T__B_, BOTH_D5_B____))
	{
		//tavion
		return FORCE_LEVEL_2;
	}
	if (BG_InAnimRange(anim, BOTH_A6_T__B_, BOTH_D6_B____))
	{
		//dual
		return FORCE_LEVEL_2;
	}
	if (BG_InAnimRange(anim, BOTH_A7_T__B_, BOTH_D7_B____))
	{
		//staff
		return FORCE_LEVEL_2;
	}
	if (BG_InAnimRange(anim, BOTH_P1_S1_T_, BOTH_P1_S1_BR)
		|| BG_InAnimRange(anim, BOTH_P6_S6_T_, BOTH_P6_S6_BR)
		|| BG_InAnimRange(anim, BOTH_P7_S7_T_, BOTH_P7_S7_BR))
	{
		//parries
		switch (ps->fd.saberAnimLevel)
		{
		case BOTH_K1_S1_BL:
		case SS_STRONG:
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER (2026-10-14)
			return FORCE_LEVEL_3;
		case SS_TAVION:
		case SS_STAFF:
		case SS_DUAL:
		case SS_MEDIUM:
			return FORCE_LEVEL_2;
		case SS_FAST:
			return FORCE_LEVEL_1;
		default:
			return FORCE_LEVEL_0;
		}
	}
	if (BG_InAnimRange(anim, BOTH_K1_S1_T_, BOTH_K1_S1_BR)
		|| BG_InAnimRange(anim, BOTH_K6_S6_T_, BOTH_K6_S6_BR)
		|| BG_InAnimRange(anim, BOTH_K7_S7_T_, BOTH_K7_S7_BR))
	{
		//knockaways
		return FORCE_LEVEL_3;
	}
	if (BG_InAnimRange(anim, BOTH_V1_BR_S1, BOTH_V1_B__S1)
		|| BG_InAnimRange(anim, BOTH_V6_BR_S6, BOTH_V6_B__S6)
		|| BG_InAnimRange(anim, BOTH_V7_BR_S7, BOTH_V7_B__S7))
	{
		//knocked-away attacks
		return FORCE_LEVEL_1;
	}
	if (BG_InAnimRange(anim, BOTH_H1_S1_T_, BOTH_H1_S1_BR)
		|| BG_InAnimRange(anim, BOTH_H6_S6_T_, BOTH_H6_S6_BR)
		|| BG_InAnimRange(anim, BOTH_H7_S7_T_, BOTH_H7_S7_BR))
	{
		//broken parries
		return FORCE_LEVEL_0;
	}
	switch (anim)
	{
	case BOTH_A2_STABBACK1B:
	case BOTH_A2_STABBACK1:
	{
		if (ps->torsoTimer < 450)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 400)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_ATTACK_BACK:
		if (ps->torsoTimer < 500)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_CROUCHATTACKBACK1:
		if (ps->torsoTimer < 800)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
		//FIXME: break up?
		return FORCE_LEVEL_3;
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
		//FIXME: break up?
		return FORCE_LEVEL_3;
	case BOTH_K1_S1_T__MD9:
	case BOTH_K1_S1_T_: //# knockaway saber top
	case BOTH_K1_S1_TR: //# knockaway saber top right
	case BOTH_K1_S1_TL: //# knockaway saber top left
	case BOTH_K1_S1_BL: //# knockaway saber bottom left
	case BOTH_K1_S1_B_: //# knockaway saber bottom
	case BOTH_K1_S1_BR: //# knockaway saber bottom right
		//
	case BOTH_BLOCKATTACK_LEFT:
	case BOTH_BLOCKATTACK_RIGHT:
	case BOTH_K1_S1_TR_ALT:
	case BOTH_K1_S1_TL_ALT:
	case BOTH_K1_S1_TR_OLD:
	case BOTH_K1_S1_TL_OLD:
	case BOTH_K1_S1_TR_PB:
	case BOTH_K1_S1_TL_PB:
		return FORCE_LEVEL_3;
	case BOTH_LUNGE2_B__T_:
	{
		if (ps->torsoTimer < 400)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 150)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_FORCELEAP_PALP:
	case BOTH_FORCELEAP2_T__B_:
	{
		if (ps->torsoTimer < 400)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 550)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
		return FORCE_LEVEL_3; //???
	case BOTH_JUMPFLIPSLASHDOWN1:
	{
		if (ps->torsoTimer <= 900)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 550)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_JUMPFLIPSTABDOWN:
	{
		if (ps->torsoTimer <= 1200)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed <= 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
		if (ps->torsoTimer >= 1450
			&& anim_time_elapsed >= 400
			|| ps->torsoTimer >= 400
			&& anim_time_elapsed >= 1100)
		{
			//pretty much sideways
			return FORCE_LEVEL_3;
		}
		return FORCE_LEVEL_0;
	case BOTH_JUMPATTACK7:
	{
		if (ps->torsoTimer <= 1200)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK6_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPINATTACKGRIEVOUS:
		if (anim_time_elapsed <= 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_SPINATTACK7:
	{
		if (ps->torsoTimer <= 500)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 500)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCEJUMPDASH_ATTACK:
		if (anim_time_elapsed <= 200)
		{
			//1st four frames of anim
			return FORCE_LEVEL_3;
		}
		break;
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_STABDOWN:
	case BOTH_SMASHDOWN_SINGLE:
		if (ps->torsoTimer <= 900)
		{
			//end of anim
			return FORCE_LEVEL_3;
		}
		break;
	case BOTH_STABDOWN_STAFF_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_STABDOWN_BACKHAND_MD9:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_SMASHDOWN_STAFF:
		if (ps->torsoTimer <= 850)
		{
			//end of anim
			return FORCE_LEVEL_3;
		}
		break;
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_DUAL:
		if (ps->torsoTimer <= 900)
		{
			//end of anim
			return FORCE_LEVEL_3;
		}
		break;
	case BOTH_A6_SABERPROTECT:
	case BOTH_A6_SABERPROTECT_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_GRIEVOUS_PROTECT:
	{
		if (ps->torsoTimer < 650)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//start of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A7_SOULCAL:
	{
		if (ps->torsoTimer < 650)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 600)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_YODA_SPECIAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A1_SPECIAL_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	{
		if (ps->torsoTimer < 600)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_A2_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	{
		if (ps->torsoTimer < 300)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A3_SPECIAL:
	{
		if (ps->torsoTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A4_SPECIAL:
	{
		if (ps->torsoTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_A5_SPECIAL:
	{
		if (ps->torsoTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_FLIP_ATTACK7:
		return FORCE_LEVEL_3;
	case BOTH_PULL_IMPALE_STAB:
		if (ps->torsoTimer < 1000)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_PULL_IMPALE_SWING:
	{
		if (ps->torsoTimer < 500) //750 )
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 650) //600 )
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_ALORA_SPIN_SLASH_MD2:
	{
		if (ps->torsoTimer < 900)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_ALORA_SPIN_SLASH:
	{
		if (ps->torsoTimer < 900)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A6_FB_MD9:
	case BOTH_A6_FB:
	{
		if (ps->torsoTimer < 250)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A6_LR_MD9:
	case BOTH_A6_LR:
	{
		if (ps->torsoTimer < 250)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A7_HILT_MD9:
	case BOTH_A7_HILT:
	case BOTH_SMACK_R:
	case BOTH_SMACK_L:
		return FORCE_LEVEL_0;
		//===SABERLOCK SUPERBREAKS START===========================================================================
	case BOTH_LK_S_DL_T_SB_1_W:
		if (ps->torsoTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_S_ST_S_SB_1_W:
		if (ps->torsoTimer < 300)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	{
		if (ps->torsoTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 400)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	{
		if (ps->torsoTimer < 150)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 400)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_DL_DL_T_SB_1_W:
		return FORCE_LEVEL_5;
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
		if (anim_time_elapsed < 1000)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_DL_ST_T_SB_1_W:
	{
		if (ps->torsoTimer < 950)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 650)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_DL_S_S_SB_1_W:
	{
		if (ps->torsoTimer < 900)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 450)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_DL_S_T_SB_1_W:
	{
		if (ps->torsoTimer < 250)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 150)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_ST_DL_S_SB_1_W:
		return FORCE_LEVEL_5;
	case BOTH_LK_ST_DL_T_SB_1_W:
		//special suberbreak - doesn't kill, just kicks them backwards
		return FORCE_LEVEL_0;
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	{
		if (ps->torsoTimer < 800)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 350)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
		return FORCE_LEVEL_5;
		//===SABERLOCK SUPERBREAKS START===========================================================================
	case BOTH_HANG_ATTACK:
		//FIXME: break up
	{
		//FIxME: break up
		if (ps->torsoTimer < 1000)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
		//sweet spot
		return FORCE_LEVEL_5;
	}
	case BOTH_ROLL_STAB:
	{
		if (anim_time_elapsed > 400)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	}
	default:;
	}
	return FORCE_LEVEL_0;
}

qboolean PM_PainAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_PAIN19:
	case BOTH_PAIN1: //# First take pain anim
	case BOTH_PAIN2: //# Second take pain anim
	case BOTH_PAIN3: //# Third take pain anim
	case BOTH_PAIN4: //# Fourth take pain anim
	case BOTH_PAIN5: //# Fifth take pain anim - from behind
	case BOTH_PAIN6: //# Sixth take pain anim - from behind
	case BOTH_PAIN7: //# Seventh take pain anim - from behind
	case BOTH_PAIN8: //# Eight take pain anim - from behind
	case BOTH_PAIN9: //#
	case BOTH_PAIN10: //#
	case BOTH_PAIN11: //#
	case BOTH_PAIN12: //#
	case BOTH_PAIN13: //#
	case BOTH_PAIN14: //#
	case BOTH_PAIN15: //#
	case BOTH_PAIN16: //#
	case BOTH_PAIN17: //#
	case BOTH_PAIN18: //#
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_DodgeHoldAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DODGE_HOLD_FL:
	case BOTH_DODGE_HOLD_FR:
	case BOTH_DODGE_HOLD_BL:
	case BOTH_DODGE_HOLD_BR:
	case BOTH_DODGE_HOLD_L:
	case BOTH_DODGE_HOLD_R:
	case BOTH_CROUCHDODGE:
	case BOTH_DODGE_B:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_DodgeAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DASH_L_GALEN:
	case BOTH_DASH_R_GALEN:
	case BOTH_DODGE_FL: //# lean-dodge forward left
	case BOTH_DODGE_FR: //# lean-dodge forward right
	case BOTH_DODGE_BL: //# lean-dodge backwards left
	case BOTH_DODGE_BR: //# lean-dodge backwards right
	case BOTH_DODGE_L: //# lean-dodge left
	case BOTH_DODGE_R: //# lean-dodge right
	case BOTH_CROUCHDODGE:
	case BOTH_DODGE_B:
	case BOTH_HOP_L:
	case BOTH_HOP_R:
		return qtrue;
	default:
		return PM_DodgeHoldAnim(anim);
	}
}

qboolean PM_BlockHoldAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_BACK_HOLD_L_MD9:
	case BOTH_BLOCK_BACK_HOLD_R_MD9:
	case BOTH_BLOCK_HOLD_FL:
	case BOTH_BLOCK_HOLD_FR:
	case BOTH_BLOCK_HOLD_BL:
	case BOTH_BLOCK_HOLD_BR:
	case BOTH_BLOCK_HOLD_L:
	case BOTH_BLOCK_HOLD_R:
	case BOTH_BLOCK_BACK_HOLD_L:
	case BOTH_BLOCK_BACK_HOLD_R:
	case BOTH_BLOCK_HOLD_L_DUAL:
	case BOTH_BLOCK_HOLD_R_DUAL:
	case BOTH_BLOCK_HOLD_L_STAFF:
	case BOTH_BLOCK_HOLD_R_STAFF:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_BlockAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_L_STAFF_GALEN:
	case BOTH_BLOCK_R_STAFF_GALEN:
	case BOTH_BLOCK_FL:
	case BOTH_BLOCK_FR:
	case BOTH_BLOCK_BL:
	case BOTH_BLOCK_BR:
	case BOTH_BLOCK_L:
	case BOTH_BLOCK_R:
	case BOTH_BLOCK_BACK_L:
	case BOTH_BLOCK_BACK_R:
	case BOTH_BLOCK_L_DUAL:
	case BOTH_BLOCK_R_DUAL:
	case BOTH_BLOCK_L_STAFF:
	case BOTH_BLOCK_R_STAFF:
		return qtrue;
	default:
		return PM_BlockHoldAnim(anim);
	}
}

qboolean PM_BlockHoldDualAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_HOLD_L_DUAL:
	case BOTH_BLOCK_HOLD_R_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_BlockDualAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_L_DUAL:
	case BOTH_BLOCK_R_DUAL:
		return qtrue;
	default:
		return PM_BlockHoldDualAnim(anim);
	}
}

qboolean PM_BlockHoldStaffAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_HOLD_L_STAFF:
	case BOTH_BLOCK_HOLD_R_STAFF:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_BlockStaffAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BLOCK_L_STAFF_GALEN:
	case BOTH_BLOCK_R_STAFF_GALEN:
	case BOTH_BLOCK_L_STAFF:
	case BOTH_BLOCK_R_STAFF:
		return qtrue;
	default:
		return PM_BlockHoldStaffAnim(anim);
	}
}

//melee kungfu==========================
qboolean PM_MeleeblockHoldAnim(const int anim)
{
	switch (anim)
	{
	case MELEE_STANCE_HOLD_LT:
	case MELEE_STANCE_HOLD_RT:
	case MELEE_STANCE_HOLD_BL:
	case MELEE_STANCE_HOLD_BR:
	case MELEE_STANCE_HOLD_B:
	case MELEE_STANCE_HOLD_T:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_MeleeblockAnim(const int anim)
{
	switch (anim)
	{
	case MELEE_STANCE_LT:
	case MELEE_STANCE_RT:
	case MELEE_STANCE_BL:
	case MELEE_STANCE_BR:
	case MELEE_STANCE_B:
	case MELEE_STANCE_T:
		return qtrue;
	default:
		return PM_MeleeblockHoldAnim(anim);
	}
}

qboolean PM_ForceJumpingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEJUMP1_VADER:
	case BOTH_FORCEJUMP1_PAL:
	case BOTH_FORCELAND1_VADER:
	case BOTH_FORCELAND1_PAL:
	case BOTH_GRAPPLE_PULL:
	case BOTH_FORCEJUMP1: //# Jump - wind-up and leave ground
	case BOTH_FORCEJUMP2: //# Jump - wind-up and leave ground
	case BOTH_FORCEINAIR1: //# In air loop (from jump)
	case BOTH_FORCELAND1: //# Landing (from in air loop)
	case BOTH_FORCEJUMPBACK1: //# Jump backwards - wind-up and leave ground
	case BOTH_FORCEINAIRBACK1: //# In air loop (from jump back)
	case BOTH_FORCELANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_FORCEJUMPLEFT1: //# Jump left - wind-up and leave ground
	case BOTH_FORCEINAIRLEFT1: //# In air loop (from jump left)
	case BOTH_FORCELANDLEFT1: //# Landing left(from in air loop)
	case BOTH_FORCEJUMPRIGHT1: //# Jump right - wind-up and leave ground
	case BOTH_FORCEINAIRRIGHT1: //# In air loop (from jump right)
	case BOTH_FORCELANDRIGHT1: //# Landing right(from in air loop)
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_JumpingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_JUMP1_ANI:
	case BOTH_JUMP1_YODA:
	case BOTH_JUMP1_VADER:
	case BOTH_JUMP1_GALEN:
	case BOTH_JUMP1_MAUL:
	case BOTH_INAIR1_ANI:
	case BOTH_INAIR1_GALEN:
	case BOTH_LAND1_ANI:
	case BOTH_LAND1_YODA:
	case BOTH_LAND1_VADER:
	case BOTH_LAND1_GALEN:
	case BOTH_LAND1_MAUL:
	case BOTH_INAIRLEFT1_GALEN:
	case BOTH_INAIRRIGHT1_GALEN:
	case BOTH_INAIRBACK1_MD9:
	case BOTH_INAIRLEFT1_MD9:
	case BOTH_INAIRRIGHT1_MD9:
	case BOTH_JUMP2_MD9:
	case BOTH_JUMP1: //# Jump - wind-up and leave ground
	case BOTH_JUMP2: //# Jump - wind-up and leave ground
	case BOTH_INAIR1: //# In air loop (from jump)
	case BOTH_LAND1: //# Landing (from in air loop)
	case BOTH_LAND2: //# Landing Hard (from a great height)
	case BOTH_JUMPBACK1: //# Jump backwards - wind-up and leave ground
	case BOTH_INAIRBACK1: //# In air loop (from jump back)
	case BOTH_LANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_JUMPLEFT1: //# Jump left - wind-up and leave ground
	case BOTH_INAIRLEFT1: //# In air loop (from jump left)
	case BOTH_LANDLEFT1: //# Landing left(from in air loop)
	case BOTH_JUMPRIGHT1: //# Jump right - wind-up and leave ground
	case BOTH_INAIRRIGHT1: //# In air loop (from jump right)
	case BOTH_LANDRIGHT1: //# Landing right(from in air loop)
		return qtrue;
	default:
		if (PM_InAirKickingAnim(anim))
		{
			return qtrue;
		}
		return PM_ForceJumpingAnim(anim);
	}
}

qboolean PM_LandingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LAND1_ANI:
	case BOTH_LAND1_YODA:
	case BOTH_LAND1_VADER:
	case BOTH_LAND1_GALEN:
	case BOTH_LAND1_MAUL:
	case BOTH_FORCELAND1_VADER:
	case BOTH_FORCELAND1_PAL:
	case BOTH_LAND1: //# Landing (from in air loop)
	case BOTH_LAND2: //# Landing Hard (from a great height)
	case BOTH_LANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_LANDLEFT1: //# Landing left(from in air loop)
	case BOTH_LANDRIGHT1: //# Landing right(from in air loop)
	case BOTH_FORCELAND1: //# Landing (from in air loop)
	case BOTH_FORCELANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_FORCELANDLEFT1: //# Landing left(from in air loop)
	case BOTH_FORCELANDRIGHT1: //# Landing right(from in air loop)
	case BOTH_FORCELONGLEAP_LAND: //# Landing right(from in air loop)
	case BOTH_FORCEJUMPDASH_LAND:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_ForceAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEPUSH_YODA:
	case BOTH_FORCEPUSH_VADER:
	case BOTH_FORCEPUSH_GALEN:
	case BOTH_FORCEPUSH_OBI3:
	case BOTH_FORCEPUSH_REN:
	case BOTH_FORCEPUSH_CAL:
	case BOTH_FORCEPUSH_PAL:
	case BOTH_FORCEPUSH_DOOKU:
	case BOTH_FORCEPUSH_MAUL:
	case BOTH_DUAL_PUSH:
	case BOTH_DUAL_PUSH_GALEN:
	case BOTH_FORCEPULL_YODA:
	case BOTH_FORCEPULL_VADER:
	case BOTH_FORCEPULL_GALEN:
	case BOTH_FORCEPULL_DF2:
	case BOTH_FORCEPULL_OBI3:
	case BOTH_FORCEPULL_REN:
	case BOTH_FORCEPULL_CAL:
	case BOTH_FORCEPULL_PAL:
	case BOTH_FORCEPULL_DOOKU:
	case BOTH_FORCEPULL_MAUL:
	case BOTH_MINDTRICK1_YODA:
	case BOTH_MINDTRICK1_CAL:
	case BOTH_MINDTRICK2_YODA:
	case BOTH_MINDTRICK2_PAL:
	case BOTH_MINDTRICK2_DOOKU:
	case BOTH_MINDTRICK2_OBI3:
	case BOTH_MINDTRICK2_CAL:
	case BOTH_FORCELIGHTNING_GALEN:
	case BOTH_FORCELIGHTNING_PAL:
	case BOTH_FORCELIGHTNING_DOOKU:
	case BOTH_FORCELIGHTNING_HOLD_GALEN:
	case BOTH_FORCELIGHTNING_HOLD_DOOKU:
	case BOTH_FORCELIGHTNING_RELEASE_GALEN:
	case BOTH_FORCELIGHTNING_RELEASE_DOOKU:
	case BOTH_FORCEGRIP1_ANI:
	case BOTH_FORCEGRIP1_VADER:
	case BOTH_FORCEGRIP1_GALEN:
	case BOTH_FORCEGRIP1_REN:
	case BOTH_FORCEGRIP1_PAL:
	case BOTH_FORCEGRIP1_DOOKU:
	case BOTH_FORCEGRIP1_MAUL:
	case BOTH_FORCEGRIP_RELEASE_ANI:
	case BOTH_FORCEGRIP_RELEASE_GALEN:
	case BOTH_FORCEGRIP_RELEASE_MAUL:
	case BOTH_FORCE_2HANDEDLIGHTNING_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_PAL:
	case BOTH_FORCEGRIP1_MD9:
	case BOTH_FORCEGRIP3_MD9:
	case BOTH_FORCEHEAL_QUICK_MD9:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_MD9:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_MD9:
	case BOTH_CHOKE1: //being choked...???
	case BOTH_GESTURE1: //taunting...
	case BOTH_RESISTPUSH: //# plant yourself to resist force push/pulls.
	case BOTH_RESISTPUSH2: //# plant yourself to resist force push/pulls.
	case BOTH_YODA_RESISTFORCE: //# plant yourself to resist force push/pulls.
	case BOTH_FORCEPUSH: //# Use off-hand to do force power.
	case BOTH_FORCEPULL: //# Use off-hand to do force power.
	case BOTH_MINDTRICK1: //# Use off-hand to do mind trick
	case BOTH_MINDTRICK2: //# Use off-hand to do distraction
	case BOTH_FORCELIGHTNING: //# Use off-hand to do lightning
	case BOTH_FORCELIGHTNING_START:
	case BOTH_FORCELIGHTNING_HOLD: //# Use off-hand to do lightning
	case BOTH_FLAMETHROWER: //# Use off-hand to do lightning
	case BOTH_FLAMETHROWER_JANGO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_FORCELIGHTNING_RELEASE: //# Use off-hand to do lightning
	case BOTH_FORCEHEAL_START: //# Healing meditation pose start
	case BOTH_FORCEHEAL_STOP: //# Healing meditation pose end
	case BOTH_FORCEHEAL_QUICK: //# Healing meditation gesture
	case BOTH_FORCEGRIP1: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP_HOLD: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP_OLD: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP_RELEASE: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP3: //# force-gripping
	case BOTH_FORCE_RAGE:
	case BOTH_FORCE_2HANDEDLIGHTNING:
	case BOTH_FORCE_2HANDEDLIGHTNING_START:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD:
	case BOTH_FORCE_2HANDEDLIGHTNING_NEW:
	case BOTH_FORCE_2HANDEDLIGHTNING_OLD:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE:
	case BOTH_FORCE_DRAIN:
	case BOTH_FORCE_DRAIN_START:
	case BOTH_FORCE_DRAIN_HOLD:
	case BOTH_FORCE_DRAIN_GRAB_HOLD_OLD:
	case BOTH_FORCE_DRAIN_RELEASE:
	case BOTH_FORCE_ABSORB:
	case BOTH_FORCE_ABSORB_START:
	case BOTH_FORCE_ABSORB_END:
	case BOTH_FORCE_PROTECT:
	case BOTH_FORCE_PROTECT_FAST:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_BounceAnim(int anim);

qboolean PM_SaberReturnAnim(const int anim)
{
	if (BG_InAnimRange(anim, BOTH_R1_B__S1, BOTH_R1_TR_S1)
		|| BG_InAnimRange(anim, BOTH_R2_B__S1, BOTH_R2_TR_S1)
		|| BG_InAnimRange(anim, BOTH_R3_B__S1, BOTH_R3_TR_S1)
		|| BG_InAnimRange(anim, BOTH_R4_B__S1, BOTH_R4_TR_S1)
		|| BG_InAnimRange(anim, BOTH_R5_B__S1, BOTH_R5_TR_S1)
		|| BG_InAnimRange(anim, BOTH_R6_B__S6, BOTH_R6_TR_S6)
		|| BG_InAnimRange(anim, BOTH_R7_B__S7, BOTH_R7_TR_S7))
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SpinningAnim(const int anim)
{
	return PM_SpinningSaberAnim(anim);
}

qboolean PM_InOnGroundAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_DEAD1:
	case BOTH_DEAD2:
	case BOTH_DEAD3:
	case BOTH_DEAD4:
	case BOTH_DEAD5:
	case BOTH_DEADFORWARD1:
	case BOTH_DEADBACKWARD1:
	case BOTH_DEADFORWARD2:
	case BOTH_DEADBACKWARD2:
	case BOTH_LYINGDEATH1:
	case BOTH_LYINGDEAD1:
	case BOTH_SLEEP1: //# laying on back-rknee up-rhand on torso
	case BOTH_KNOCKDOWN1: //#
	case BOTH_KNOCKDOWN2: //#
	case BOTH_KNOCKDOWN3: //#
	case BOTH_KNOCKDOWN4: //#
	case BOTH_KNOCKDOWN5: //#
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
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

// anims: the anim table the entity plays (G_EntAnims in the game). Not pm->animations: the only caller is NPC AI
// (SHR_InOnGroundAnims), which runs outside Pmove, where pm still points at the last Pmove's long-gone stack copy.
qboolean PM_InOnGroundAnims(const playerState_t* ps, const animation_t* anims)
{
	switch (ps->legsAnim)
	{
	case BOTH_DEAD1:
	case BOTH_DEAD2:
	case BOTH_DEAD3:
	case BOTH_DEAD4:
	case BOTH_DEAD5:
	case BOTH_DEADFORWARD1:
	case BOTH_DEADBACKWARD1:
	case BOTH_DEADFORWARD2:
	case BOTH_DEADBACKWARD2:
	case BOTH_LYINGDEATH1:
	case BOTH_LYINGDEAD1:
	case BOTH_PAIN2WRITHE1: //# Transition from upright position to writhing on ground anim
	case BOTH_WRITHING1: //# Lying on ground writhing in pain
	case BOTH_WRITHING1RLEG: //# Lying on ground writhing in pain: holding right leg
	case BOTH_WRITHING1LLEG: //# Lying on ground writhing in pain: holding left leg
	case BOTH_WRITHING2: //# Lying on stomach writhing in pain
	case BOTH_INJURED1: //# Lying down: against wall - can also be sleeping
	case BOTH_CRAWLBACK1: //# Lying on back: crawling backwards with elbows
	case BOTH_INJURED2: //# Injured pose 2
	case BOTH_INJURED3: //# Injured pose 3
	case BOTH_INJURED6: //# Injured pose 6
	case BOTH_INJURED6ATTACKSTART: //# Start attack while in injured 6 pose
	case BOTH_INJURED6ATTACKSTOP: //# End attack while in injured 6 pose
	case BOTH_INJURED6COMBADGE: //# Hit com badge while in injured 6 pose
	case BOTH_INJURED6POINT: //# Chang points to door while in injured state
	case BOTH_SLEEP1: //# laying on back-rknee up-rhand on torso
	case BOTH_SLEEP2: //# on floor-back against wall-arms crossed
	case BOTH_SLEEP5: //# Laying on side sleeping on flat surface
	case BOTH_SLEEP_IDLE1: //# rub face and nose while asleep from sleep pose 1
	case BOTH_SLEEP_IDLE2: //# shift position while asleep - stays in sleep2
	case BOTH_SLEEP1_NOSE: //# Scratch nose from SLEEP1 pose
	case BOTH_SLEEP2_SHIFT: //# Shift in sleep from SLEEP2 pose
	case BOTH_DOWNTOPRONE: //#
	case BOTH_PRONEIDLE: //#
	case BOTH_FIREPRONE: //#
		return qtrue;
	case BOTH_KNOCKDOWN1: //#
	case BOTH_KNOCKDOWN2: //#
	case BOTH_KNOCKDOWN3: //#
	case BOTH_KNOCKDOWN4: //#
	case BOTH_KNOCKDOWN5: //#
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_LK_DL_ST_T_SB_1_L:
	case BOTH_RELEASED:
		if (ps->legsTimer < 500)
		{
			//pretty much horizontal by this point
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsTimer < 300)
		{
			//pretty much horizontal by this point
			return qtrue;
		}
		break;
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
	case BOTH_STANDFROMPRONE:
		if (anims && ps->legsTimer > (int)(anims[ps->legsAnim].numFrames * fabs((float)anims[ps->legsAnim].frameLerp)) - 400)
		{
			//still pretty much horizontal at this point
			return qtrue;
		}
		break;
	default:;
	}

	return qfalse;
}

qboolean PM_InRollComplete(const playerState_t* ps, const int anim)
{
	switch (anim)
	{
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
		if (ps->legsTimer < 1)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}

qboolean PM_CanRollFromSoulCal(const playerState_t* ps)
{
	if (ps->legsAnim == BOTH_A7_SOULCAL
		&& ps->legsTimer < 700
		&& ps->legsTimer > 250)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SuperBreakLoseAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LK_S_DL_S_SB_1_L: //super break I lost
	case BOTH_LK_S_DL_T_SB_1_L: //super break I lost
	case BOTH_LK_S_ST_S_SB_1_L: //super break I lost
	case BOTH_LK_S_ST_T_SB_1_L: //super break I lost
	case BOTH_LK_S_S_S_SB_1_L: //super break I lost
	case BOTH_LK_S_S_T_SB_1_L: //super break I lost
	case BOTH_LK_DL_DL_S_SB_1_L: //super break I lost
	case BOTH_LK_DL_DL_T_SB_1_L: //super break I lost
	case BOTH_LK_DL_ST_S_SB_1_L: //super break I lost
	case BOTH_LK_DL_ST_T_SB_1_L: //super break I lost
	case BOTH_LK_DL_S_S_SB_1_L: //super break I lost
	case BOTH_LK_DL_S_T_SB_1_L: //super break I lost
	case BOTH_LK_ST_DL_S_SB_1_L: //super break I lost
	case BOTH_LK_ST_DL_T_SB_1_L: //super break I lost
	case BOTH_LK_ST_ST_S_SB_1_L: //super break I lost
	case BOTH_LK_ST_ST_T_SB_1_L: //super break I lost
	case BOTH_LK_ST_S_S_SB_1_L: //super break I lost
	case BOTH_LK_ST_S_T_SB_1_L: //super break I lost
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SuperBreakWinAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LK_S_DL_S_SB_1_W: //super break I won
	case BOTH_LK_S_DL_T_SB_1_W: //super break I won
	case BOTH_LK_S_ST_S_SB_1_W: //super break I won
	case BOTH_LK_S_ST_T_SB_1_W: //super break I won
	case BOTH_LK_S_S_S_SB_1_W: //super break I won
	case BOTH_LK_S_S_T_SB_1_W: //super break I won
	case BOTH_LK_DL_DL_S_SB_1_W: //super break I won
	case BOTH_LK_DL_DL_T_SB_1_W: //super break I won
	case BOTH_LK_DL_ST_S_SB_1_W: //super break I won
	case BOTH_LK_DL_ST_T_SB_1_W: //super break I won
	case BOTH_LK_DL_S_S_SB_1_W: //super break I won
	case BOTH_LK_DL_S_T_SB_1_W: //super break I won
	case BOTH_LK_ST_DL_S_SB_1_W: //super break I won
	case BOTH_LK_ST_DL_T_SB_1_W: //super break I won
	case BOTH_LK_ST_ST_S_SB_1_W: //super break I won
	case BOTH_LK_ST_ST_T_SB_1_W: //super break I won
	case BOTH_LK_ST_S_S_SB_1_W: //super break I won
	case BOTH_LK_ST_S_T_SB_1_W: //super break I won
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberLockBreakAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BF1BREAK:
	case BOTH_BF2BREAK:
	case BOTH_CWCIRCLEBREAK:
	case BOTH_CCWCIRCLEBREAK:
	case BOTH_LK_S_DL_S_B_1_L: //normal break I lost
	case BOTH_LK_S_DL_S_B_1_W: //normal break I won
	case BOTH_LK_S_DL_T_B_1_L: //normal break I lost
	case BOTH_LK_S_DL_T_B_1_W: //normal break I won
	case BOTH_LK_S_ST_S_B_1_L: //normal break I lost
	case BOTH_LK_S_ST_S_B_1_W: //normal break I won
	case BOTH_LK_S_ST_T_B_1_L: //normal break I lost
	case BOTH_LK_S_ST_T_B_1_W: //normal break I won
	case BOTH_LK_S_S_S_B_1_L: //normal break I lost
	case BOTH_LK_S_S_S_B_1_W: //normal break I won
	case BOTH_LK_S_S_T_B_1_L: //normal break I lost
	case BOTH_LK_S_S_T_B_1_W: //normal break I won
	case BOTH_LK_DL_DL_S_B_1_L: //normal break I lost
	case BOTH_LK_DL_DL_S_B_1_W: //normal break I won
	case BOTH_LK_DL_DL_T_B_1_L: //normal break I lost
	case BOTH_LK_DL_DL_T_B_1_W: //normal break I won
	case BOTH_LK_DL_ST_S_B_1_L: //normal break I lost
	case BOTH_LK_DL_ST_S_B_1_W: //normal break I won
	case BOTH_LK_DL_ST_T_B_1_L: //normal break I lost
	case BOTH_LK_DL_ST_T_B_1_W: //normal break I won
	case BOTH_LK_DL_S_S_B_1_L: //normal break I lost
	case BOTH_LK_DL_S_S_B_1_W: //normal break I won
	case BOTH_LK_DL_S_T_B_1_L: //normal break I lost
	case BOTH_LK_DL_S_T_B_1_W: //normal break I won
	case BOTH_LK_ST_DL_S_B_1_L: //normal break I lost
	case BOTH_LK_ST_DL_S_B_1_W: //normal break I won
	case BOTH_LK_ST_DL_T_B_1_L: //normal break I lost
	case BOTH_LK_ST_DL_T_B_1_W: //normal break I won
	case BOTH_LK_ST_ST_S_B_1_L: //normal break I lost
	case BOTH_LK_ST_ST_S_B_1_W: //normal break I won
	case BOTH_LK_ST_ST_T_B_1_L: //normal break I lost
	case BOTH_LK_ST_ST_T_B_1_W: //normal break I won
	case BOTH_LK_ST_S_S_B_1_L: //normal break I lost
	case BOTH_LK_ST_S_S_B_1_W: //normal break I won
	case BOTH_LK_ST_S_T_B_1_L: //normal break I lost
	case BOTH_LK_ST_S_T_B_1_W: //normal break I won
		return qtrue;
	default:;
	}
	return PM_SuperBreakLoseAnim(anim) || PM_SuperBreakWinAnim(anim);
}

qboolean BG_KnockDownAnim(const int anim)
{
	//racc - is this a "normal" knockdown animation?
	switch (anim)
	{
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_KnockDownAnimExtended(const int anim)
{
	//racc - check anim to see if it's one of the getting-knock downed/have-been-knockdown ones.
	//This doesn't include any of the knockdown getup animations
	switch (anim)
	{
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
		//special anims:
	case BOTH_RELEASED:
	case BOTH_LK_DL_ST_T_SB_1_L:
	case BOTH_PLAYER_PA_3_FLY:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_DeathCinAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DEATH14_SITUP_MD9:
	case BOTH_DEATH4_MD9:
	case BOTH_DEATH1: //# First Death anim
	case BOTH_DEATH2: //# Second Death anim
	case BOTH_DEATH3: //# Third Death anim
	case BOTH_DEATH4: //# Fourth Death anim
	case BOTH_DEATH5: //# Fifth Death anim
	case BOTH_DEATH6: //# Sixth Death anim
	case BOTH_DEATH7: //# Seventh Death anim
	case BOTH_DEATH8: //#
	case BOTH_DEATH9: //#
	case BOTH_DEATH10: //#
	case BOTH_DEATH11: //#
	case BOTH_DEATH12: //#
	case BOTH_DEATH13: //#
	case BOTH_DEATH14: //#
	case BOTH_DEATH14_UNGRIP: //# Desann's end death (cin #35)
	case BOTH_DEATH14_SITUP: //# Tavion sitting up after having been thrown (cin #23)
	case BOTH_DEATH15: //#
	case BOTH_DEATH16: //#
	case BOTH_DEATH17: //#
	case BOTH_DEATH18: //#
	case BOTH_DEATH19: //#
	case BOTH_DEATH20: //#
	case BOTH_DEATH21: //#
	case BOTH_DEATH22: //#
	case BOTH_DEATH23: //#
	case BOTH_DEATH24: //#
	case BOTH_DEATH25: //#

	case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
	case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
	case BOTH_DEATHFORWARD3: //# Tavion's falling in cin# 23
	case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
	case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward

	case BOTH_DEATH1IDLE: //# Idle while close to death
	case BOTH_LYINGDEATH1: //# Death to play when killed lying down
	case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
	case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
	case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
	case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
		//# #sep case BOTH_ DEAD POSES # Should be last frame of corresponding previous anims
	case BOTH_DEAD1: //# First Death finished pose
	case BOTH_DEAD2: //# Second Death finished pose
	case BOTH_DEAD3: //# Third Death finished pose
	case BOTH_DEAD4: //# Fourth Death finished pose
	case BOTH_DEAD5: //# Fifth Death finished pose
	case BOTH_DEAD6: //# Sixth Death finished pose
	case BOTH_DEAD7: //# Seventh Death finished pose
	case BOTH_DEAD8: //#
	case BOTH_DEAD9: //#
	case BOTH_DEAD10: //#
	case BOTH_DEAD11: //#
	case BOTH_DEAD12: //#
	case BOTH_DEAD13: //#
	case BOTH_DEAD14: //#
	case BOTH_DEAD15: //#
	case BOTH_DEAD16: //#
	case BOTH_DEAD17: //#
	case BOTH_DEAD18: //#
	case BOTH_DEAD19: //#
	case BOTH_DEAD20: //#
	case BOTH_DEAD21: //#
	case BOTH_DEAD22: //#
	case BOTH_DEAD23: //#
	case BOTH_DEAD24: //#
	case BOTH_DEAD25: //#
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
	case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
	case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
	case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
	case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
	case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
		//# #sep case BOTH_ DEAD TWITCH/FLOP # React to being shot from death poses
	case BOTH_DEADFLOP1: //# React to being shot from First Death finished pose
	case BOTH_DEADFLOP2: //# React to being shot from Second Death finished pose
	case BOTH_DISMEMBER_HEAD1: //#
	case BOTH_DISMEMBER_TORSO1: //#
	case BOTH_DISMEMBER_LLEG: //#
	case BOTH_DISMEMBER_RLEG: //#
	case BOTH_DISMEMBER_RARM: //#
	case BOTH_DISMEMBER_LARM: //#
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_FullBodyTauntAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SHOWOFF_FAST_BEN:
	case BOTH_SHOWOFF_FAST_OBI3:
	case BOTH_SHOWOFF_FAST_REN:
	case BOTH_DUAL_TAUNT_MD9:
	case BOTH_VICTORY_MEDIUM_MD9:
	case BOTH_GESTURE1:
	case BOTH_DUAL_TAUNT:
	case BOTH_STAFF_TAUNT:
	case BOTH_BOW:
	case BOTH_MEDITATE:
	case BOTH_MEDITATE1:
	case BOTH_SHOWOFF_FAST:
	case BOTH_SHOWOFF_MEDIUM:
	case BOTH_SHOWOFF_STRONG:
	case BOTH_SHOWOFF_DUAL:
	case BOTH_SHOWOFF_STAFF:
	case BOTH_VICTORY_FAST:
	case BOTH_VICTORY_MEDIUM:
	case BOTH_VICTORY_STRONG:
	case BOTH_VICTORY_DUAL:
	case BOTH_VICTORY_STAFF:
	case BOTH_SHOWOFF_OBI:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_FullBodyEmoteAnim(const int anim)
{
	switch (anim)
	{
	case PLAYER_SURRENDER_START:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_FullBodyRespectAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BOW:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_FullBodyCowerstartAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_COWER1:
	case BOTH_COWER1_START:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_FullBodyCowerAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_COWER1:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_IsAlreadyinTauntAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SHOWOFF_FAST_BEN:
	case BOTH_SHOWOFF_FAST_OBI3:
	case BOTH_SHOWOFF_FAST_REN:
	case BOTH_RIFLERELOAD:
	case BOTH_RIFLERELOAD_BDROID:
	case BOTH_RIFLERECHARGE:
	case BOTH_RIFLERECHARGE_BDROID:
	case BOTH_RIFLEFAIL:
	case BOTH_RIFLEFAIL_BDROID:
	case BOTH_ROCKETRELOAD:
	case BOTH_ROCKETCHARGE:
	case BOTH_ROCKETFAIL:
	case BOTH_PISTOLRELOAD:
	case BOTH_PISTOLRELOAD_JANGO:
	case BOTH_PISTOLCHARGE:
	case BOTH_PISTOLCHARGE_BEN:
	case BOTH_PISTOLFAIL:
	case BOTH_PISTOLFAIL_JANGO:
	case BOTH_DUAL_TAUNT_MD9:
	case BOTH_VICTORY_MEDIUM_MD9:
	case BOTH_ALORA_TAUNT_MD2_MD9:
	case BOTH_ENGAGETAUNT:
	case BOTH_GESTURE1:
	case BOTH_GESTURE2:
	case BOTH_GESTURE3:
	case BOTH_DUAL_TAUNT:
	case BOTH_STAFF_TAUNT:
	case BOTH_ALORA_TAUNT:
	case BOTH_ALORA_TAUNT_MD2:
	case BOTH_BOW:
	case BOTH_SHOWOFF_FAST:
	case BOTH_SHOWOFF_MEDIUM:
	case BOTH_SHOWOFF_STRONG:
	case BOTH_SHOWOFF_DUAL:
	case BOTH_SHOWOFF_STAFF:
	case BOTH_VICTORY_FAST:
	case BOTH_VICTORY_MEDIUM:
	case BOTH_VICTORY_STRONG:
	case BOTH_VICTORY_DUAL:
	case BOTH_VICTORY_STAFF:
	case PLAYER_SURRENDER_START:
	case BOTH_TUSKENTAUNT1:
	case BOTH_SHOWOFF_OBI:
	case TORSO_HANDSIGNAL4:
	case TORSO_HANDSIGNAL3:
	case TORSO_HANDSIGNAL2:
	case TORSO_HANDSIGNAL1:
	case BOTH_VADERTAUNT:
	case BOTH_COWER1:
		//
	case BOTH_RELOADFAIL:
	case BOTH_RELOAD:
	case BOTH_RECHARGE:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_Bobaspecialanim(const int anim)
{
	switch (anim)
	{
	case BOTH_RIFLERELOAD:
	case BOTH_RIFLERELOAD_BDROID:
	case BOTH_RIFLERECHARGE:
	case BOTH_RIFLERECHARGE_BDROID:
	case BOTH_RIFLEFAIL:
	case BOTH_RIFLEFAIL_BDROID:
	case BOTH_ROCKETRELOAD:
	case BOTH_ROCKETCHARGE:
	case BOTH_ROCKETFAIL:
	case BOTH_PISTOLRELOAD:
	case BOTH_PISTOLRELOAD_JANGO:
	case BOTH_PISTOLCHARGE:
	case BOTH_PISTOLCHARGE_BEN:
	case BOTH_PISTOLFAIL:
	case BOTH_PISTOLFAIL_JANGO:
	case BOTH_ATTACK2_JANGO:
	case BOTH_ATTACK2_CLO:
	case BOTH_ATTACK3_BDROID:
	case BOTH_ATTACK_DUAL_JANGO:
	case BOTH_ATTACK_FP_JANGO:
	case BOTH_READY_DUAL:
	case BOTH_FLAMETHROWER_GALEN:
	case BOTH_FLAMETHROWER_JANGO:
	case BOTH_FORCELIGHTNING_HOLD_GALEN:
	case BOTH_FORCELIGHTNING_HOLD_DOOKU:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GESTURE1:
	case BOTH_TUSKENTAUNT1:
	case TORSO_HANDSIGNAL4:
	case TORSO_HANDSIGNAL3:
	case TORSO_HANDSIGNAL2:
	case TORSO_HANDSIGNAL1:
		//
	case BOTH_RELOADFAIL:
	case BOTH_RELOAD:
	case BOTH_RECHARGE:
		//
	case BOTH_FLAMETHROWER:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_FORCELIGHTNING_HOLD:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_AnimRequiresResponce(const int anim)
{
	switch (anim)
	{
	case BOTH_ENGAGETAUNT_DOOKU:
	case BOTH_GESTURE1:
	case BOTH_ENGAGETAUNT:
		return qtrue;
	default:;
	}
	return qfalse;
}

/*
=============
BG_AnimLength

Get the "length" of an anim given the local anim index (which skeleton)
and anim number. Obviously does not take things like the length of the
anim while force speeding (as an example) and whatnot into account.
=============
*/
int BG_AnimLength(const int index, const animNumber_t anim)
{
	if ((int)anim < 0 || anim >= MAX_ANIMATIONS)
	{
		return 0;
	}
	return bgAllAnims[index].anims[anim].numFrames * fabs(bgAllAnims[index].anims[anim].frameLerp);
}

//just use whatever pm->animations is
int PM_AnimLength(const animNumber_t anim)
{
	if (!pm->animations || (int)anim < 0 || anim >= MAX_ANIMATIONS)
	{
		return 0;
	}
	return pm->animations[anim].numFrames * fabs(pm->animations[anim].frameLerp);
}

qboolean PM_SaberInTransition(const int move)
{
	if (move >= LS_T1_BR__R && move <= LS_T1_BL__L)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInTransitionAny(const int move)
{
	if (PM_SaberInStart(move))
	{
		return qtrue;
	}
	if (PM_SaberInTransition(move))
	{
		return qtrue;
	}
	if (PM_SaberInReturn(move))
	{
		return qtrue;
	}
	return qfalse;
}

/*
==============================================================================
END: Animation utility functions (sequence checking)
==============================================================================
*/

static void BG_FlipPart(playerState_t* ps, const int part)
{
	if (part == SETANIM_TORSO)
	{
		if (ps->torsoFlip)
		{
			ps->torsoFlip = qfalse;
		}
		else
		{
			ps->torsoFlip = qtrue;
		}
	}
	else if (part == SETANIM_LEGS)
	{
		if (ps->legsFlip)
		{
			ps->legsFlip = qfalse;
		}
		else
		{
			ps->legsFlip = qtrue;
		}
	}
}

qboolean bgpa_ftext_loaded = qfalse;
animation_t bgHumanoidAnimations[MAX_TOTALANIMATIONS];
//humanoid animations are the only ones that are statically allocated.

bgLoadedAnim_t bgAllAnims[MAX_ANIM_FILES];
int bgNumAllAnims = 2;
//start off at 2, because 0 will always be assigned to humanoid, and 1 will always be rocket trooper

// the _humanoid set (index 0) - not a model with a skeleton of its own (SJE port of MD9 PR #27)
qboolean BG_IsHumanoidAnims(const animation_t* animations)
{
	return animations && (animations == bgHumanoidAnimations || animations == bgAllAnims[0].anims) ? qtrue : qfalse;
}

//ALWAYS call on game/cgame init
void BG_InitAnimsets(void)
{
	memset(&bgAllAnims, 0, sizeof bgAllAnims);
	bgpa_ftext_loaded = qfalse; // FIXME - The PC doesn't seem to need this, but why?
}

//ALWAYS call on game/cgame shutdown
void BG_ClearAnimsets(void)
{}

static animation_t* BG_AnimsetAlloc(void)
{
	assert(bgNumAllAnims < MAX_ANIM_FILES);
	if (bgNumAllAnims >= MAX_ANIM_FILES)
	{
		// SJE: release-build guard (was only an assert): never write past bgAllAnims
		Com_Printf(S_COLOR_YELLOW "WARNING: all %d animation sets are in use, cannot load another one\n", MAX_ANIM_FILES);
		return NULL;
	}
	bgAllAnims[bgNumAllAnims].anims = (animation_t*)BG_Alloc(sizeof(animation_t) * MAX_TOTALANIMATIONS);

	return bgAllAnims[bgNumAllAnims].anims;
}

static void BG_AnimsetFree()
{}

// MD->SJE parity (2026-10-13): the animation.cfg / animevents.cfg text buffers (bgpa_ftext, bgAnimEvtTextBuffer), static
// (not on the stack). 256 KB, so MovieDuels' master _humanoid files (animation.cfg 120,872 bytes, animevents.cfg 97,208
// bytes) load with headroom; they were 120000 / 80000 ("exceeds the allowed game-side animation buffer" / "too long").
#define BG_ANIM_TEXT_BUFFER_SIZE	262144

#ifdef _CGAME //none of this is actually needed server side. Could just be moved to cgame code but it's here since it used to tie in a lot with the anim loading stuff.

stringID_table_t animEventTypeTable[MAX_ANIM_EVENTS + 1] =
{
	ENUM2STRING(AEV_SOUND), //# animID AEV_SOUND framenum sound_path randomlow randomhi chance to play
	ENUM2STRING(AEV_FOOTSTEP), //# animID AEV_FOOTSTEP framenum footstepType
	ENUM2STRING(AEV_EFFECT), //# animID AEV_EFFECT framenum effect path boltName
	ENUM2STRING(AEV_FIRE), //# animID AEV_FIRE framenum alt fire chance to fire
	ENUM2STRING(AEV_MOVE), //# animID AEV_MOVE framenum forward push right push up push
	ENUM2STRING(AEV_SOUNDCHAN), //# animID AEV_SOUNDCHAN framenum CHANNEL sound_path randomlow randomhi chance to play
	ENUM2STRING(AEV_SABER_SWING), //# animID AEV_SABER_SWING framenum CHANNEL randomlow randomhi chance to play
	ENUM2STRING(AEV_SABER_SPIN), //# animID AEV_SABER_SPIN framenum CHANNEL chance to play
	ENUM2STRING(AEV_AMBIENT),
	//must be terminated
	{ NULL, -1 }
};

stringID_table_t footstepTypeTable[NUM_FOOTSTEP_TYPES + 1] =
{
	ENUM2STRING(FOOTSTEP_R),
	ENUM2STRING(FOOTSTEP_L),
	ENUM2STRING(FOOTSTEP_HEAVY_R),
	ENUM2STRING(FOOTSTEP_HEAVY_L),
	ENUM2STRING(FOOTSTEP_SBD_R),
	ENUM2STRING(FOOTSTEP_SBD_L),
	ENUM2STRING(FOOTSTEP_HEAVY_SBD_R),
	ENUM2STRING(FOOTSTEP_HEAVY_SBD_L),
	//must be terminated
	{ NULL, -1 }
};

int CheckAnimFrameForEventType(const animevent_t* anim_events, const int key_frame, const animEventType_t event_type)
{
	for (int i = 0; i < MAX_ANIM_EVENTS; i++)
	{
		if (event_type == AEV_AMBIENT)
		{
			//find the ambient animevent
			if (anim_events[i].eventType == AEV_AMBIENT)
				return i;
		}
		else if (anim_events[i].keyFrame == key_frame)
		{
			//there is an animevent on this frame already
			if (anim_events[i].eventType == event_type)
			{
				//and it is of the same type
				return i;
			}
		}
	}
	//nope
	return -1;
}

static void ParseAnimationEvtBlock(const char* aeb_filename, animevent_t* anim_events, const animation_t* animations, const char** text_p)
{
	const char* token;
	int num, n, lowest_val, highest_val, cur_anim_event, last_anim_event = 0;

	// get past starting bracket
	while (1)
	{
		token = COM_Parse(text_p);
		if (!Q_stricmp(token, "{"))
		{
			break;
		}
	}

	//NOTE: instead of a blind increment, increase the index
	//			this way if we have an event on an anim that already
	//			has an event of that type, it stomps it

	// read information for each frame
	while (1)
	{
		char string_data[MAX_QPATH];
		if (last_anim_event >= MAX_ANIM_EVENTS)
		{
			Com_Error(ERR_DROP, "ParseAnimationEvtBlock: number events in animEvent file %s > MAX_ANIM_EVENTS(%i)",
				aeb_filename, MAX_ANIM_EVENTS);
			return;
		}
		// Get base frame of sequence
		token = COM_Parse(text_p);
		if (!token || !token[0])
		{
			break;
		}

		if (!Q_stricmp(token, "}")) // At end of block
		{
			break;
		}

		//Parse ambient sound
		if (!Q_stricmp(token, "AEV_AMBIENT"))
		{
			//It's an ambient sound, do your thing.
			//AEV_AMBIENT intervals random factor sound_path randomlow randomhi chance to play
			//see if this frame already has an event of this type on it, if so, overwrite it
			cur_anim_event = CheckAnimFrameForEventType(anim_events, 0, AEV_AMBIENT);
			if (cur_anim_event == -1)
			{
				//this anim frame doesn't already have an event of this type on it
				cur_anim_event = last_anim_event;
			}
			anim_events[cur_anim_event].eventType = AEV_AMBIENT;

			//Lets grab the time intervals
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[cur_anim_event].ambtime = atoi(token);

			//Lets grab the random factor
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[cur_anim_event].ambrandom = atoi(token);

			//set sound channel
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (stricmp(token, "CHAN_VOICE_ATTEN") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_ATTEN;
			}
			else if (stricmp(token, "CHAN_VOICE_GLOBAL") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_GLOBAL;
			}
			else if (stricmp(token, "CHAN_ANNOUNCER") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_ANNOUNCER;
			}
			else if (stricmp(token, "CHAN_BODY") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_BODY;
			}
			else if (stricmp(token, "CHAN_WEAPON") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_WEAPON;
			}
			else if (stricmp(token, "CHAN_VOICE") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE;
			}
			else
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_AUTO;
			}

			//get sound string
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			strcpy(string_data, token);
			//get lowest value
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			lowest_val = atoi(token);
			//get highest value
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			highest_val = atoi(token);
			//Now precache all the sounds
			if (lowest_val && highest_val)
			{
				if (highest_val - lowest_val >= MAX_RANDOM_ANIM_SOUNDS)
				{
					highest_val = lowest_val + (MAX_RANDOM_ANIM_SOUNDS - 1);
				}
				for (n = lowest_val, num = AED_SOUNDINDEX_START; n <= highest_val && num <= AED_SOUNDINDEX_END; n++, num
					++)
				{
					if (string_data[0] == '*' && n == lowest_val)
					{
						//You only need to do this once
						anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = 0;
						anim_events[cur_anim_event].eventData[AED_CSOUND_RANDSTART] = lowest_val;
						if (!anim_events[cur_anim_event].stringData)
						{
							anim_events[cur_anim_event].stringData = (char*)BG_Alloc(MAX_QPATH);
						}
						strcpy(anim_events[cur_anim_event].stringData, string_data);
					}
					else if (string_data[0] != '*')
						//else
					{
						anim_events[cur_anim_event].eventData[num] = trap->S_RegisterSound(va(string_data, n));
					}
				}
				anim_events[cur_anim_event].eventData[AED_SOUND_NUMRANDOMSNDS] = num - 1;
			}
			else
			{
				if (string_data[0] == '*')
				{
					anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = 0;
					anim_events[cur_anim_event].eventData[AED_CSOUND_RANDSTART] = 0;
					if (!anim_events[cur_anim_event].stringData)
					{
						anim_events[cur_anim_event].stringData = (char*)BG_Alloc(MAX_QPATH);
					}
					strcpy(anim_events[cur_anim_event].stringData, string_data);
				}
				else
				{
					anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = trap->S_RegisterSound(string_data);
				}
			}

			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_SOUND_PROBABILITY] = atoi(token);

			//bump the AnimEvent counter if this took the last number.
			if (cur_anim_event == last_anim_event)
			{
				last_anim_event++;
			}
			continue;
		}

		//Compare to same table as animations used
		//	so we don't have to use actual numbers for animation first frames,
		//	just need offsets.
		//This way when animation numbers change, this table won't have to be updated,
		//	at least not much.
		const int anim_num = GetIDForString(animTable, token);
		if (anim_num == -1)
		{
			//Unrecognized ANIM ENUM name, or we're skipping this line, keep going till you get a good one
			//Com_Printf(S_COLOR_YELLOW"WARNING: Unknown token %s in animEvent file %s\n", token, aeb_filename );
			while (token[0])
			{
				token = COM_ParseExt(text_p, qfalse); //returns empty string when next token is EOL
			}
			continue;
		}

		if (animations[anim_num].numFrames == 0)
		{
			//we don't use this anim
			// SJE (2026-10-16): no warning - a model's animation.cfg leaving out anims an animevents file lists (staff /
			// dual walks and runs on the JK2 skeleton) is normal, the entry is just skipped
			//Com_Printf(S_COLOR_YELLOW"WARNING: %s mpanimevents.cfg: anim %s not used by this model\n", aeb_filename, 				token);
			//skip this entry
			SkipRestOfLine(text_p);
			continue;
		}

		token = COM_Parse(text_p);
		const animEventType_t event_type = GetIDForString(animEventTypeTable, token);
		if (event_type == AEV_NONE || event_type == (animEventType_t)-1)
		{
			//Unrecognized ANIM EVENT TYPE, or we're skipping this line, keep going till you get a good one
			//Com_Printf(S_COLOR_YELLOW"WARNING: Unknown token %s in animEvent file %s\n", token, aeb_filename );
			continue;
		}

		//set our start frame
		int key_frame = animations[anim_num].firstFrame;
		// Get offset to frame within sequence
		token = COM_Parse(text_p);
		if (!token)
		{
			break;
		}
		key_frame += atoi(token);

		//see if this frame already has an event of this type on it, if so, overwrite it
		cur_anim_event = CheckAnimFrameForEventType(anim_events, key_frame, event_type);
		if (cur_anim_event == -1)
		{
			//this anim frame doesn't already have an event of this type on it
			cur_anim_event = last_anim_event;
		}

		//now that we know which event index we're going to plug the data into, start doing it
		anim_events[cur_anim_event].eventType = event_type;
		anim_events[cur_anim_event].keyFrame = key_frame;

		//now read out the proper data based on the type
		switch (anim_events[cur_anim_event].eventType)
		{
		case AEV_SOUNDCHAN: //# animID AEV_SOUNDCHAN framenum CHANNEL sound_path randomlow randomhi chance to play
			token = COM_Parse(text_p);
			if (!token)
				break;

			if (!Q_stricmp(token, "CHAN_VOICE_ATTEN"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_ATTEN;
			else if (!Q_stricmp(token, "CHAN_VOICE_GLOBAL"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_GLOBAL;
			else if (!Q_stricmp(token, "CHAN_ANNOUNCER"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_ANNOUNCER;
			else if (!Q_stricmp(token, "CHAN_BODY"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_BODY;
			else if (!Q_stricmp(token, "CHAN_WEAPON"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_WEAPON;
			else if (!Q_stricmp(token, "CHAN_VOICE"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE;
			else
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_AUTO;

			//fall through to normal sound
		case AEV_SOUND: //# animID AEV_SOUND framenum sound_path randomlow randomhi chance to play
			//get sound string
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			strcpy(string_data, token);
			//get lowest value
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			lowest_val = atoi(token);
			//get highest value
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			highest_val = atoi(token);
			//Now precache all the sounds
			//NOTE: If we can be assured sequential handles, we can store sound indices
			//		instead of strings, unfortunately, if these sounds were previously
			//		registered, we cannot be guaranteed sequential indices.  Thus an array
			if (lowest_val && highest_val)
			{
				//assert(highestVal - lowestVal < MAX_RANDOM_ANIM_SOUNDS);
				if (highest_val - lowest_val >= MAX_RANDOM_ANIM_SOUNDS)
				{
					highest_val = lowest_val + (MAX_RANDOM_ANIM_SOUNDS - 1);
				}
				for (n = lowest_val, num = AED_SOUNDINDEX_START; n <= highest_val && num <= AED_SOUNDINDEX_END; n++, num
					++)
				{
					if (string_data[0] == '*')
					{
						//FIXME? Would be nice to make custom sounds work with mpanimevents.
						anim_events[cur_anim_event].eventData[num] = 0;
					}
					else
					{
						anim_events[cur_anim_event].eventData[num] = trap->S_RegisterSound(va(string_data, n));
					}
				}
				anim_events[cur_anim_event].eventData[AED_SOUND_NUMRANDOMSNDS] = num - 1;
			}
			else
			{
				if (string_data[0] == '*')
				{
					//FIXME? Would be nice to make custom sounds work with mpanimevents.
					anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = 0;
				}
				else
				{
					anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = trap->S_RegisterSound(string_data);
				}
#ifndef FINAL_BUILD
				if (!animEvents[curAnimEvent].eventData[AED_SOUNDINDEX_START] &&
					stringData[0] != '*')
				{//couldn't register it - file not found
					Com_Printf(S_COLOR_RED "ParseAnimationSndBlock: sound %s does not exist (mpanimevents.cfg %s)!\n", stringData, aeb_filename);
				}
#endif
				anim_events[cur_anim_event].eventData[AED_SOUND_NUMRANDOMSNDS] = 0;
			}
			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_SOUND_PROBABILITY] = atoi(token);

			//last part - cheat and check and see if it's a special overridable saber sound we know of...
			if (!Q_stricmpn("sound/weapons/saber/saberhup", string_data, 28))
			{
				//a saber swing
				anim_events[cur_anim_event].eventType = AEV_SABER_SWING;
				anim_events[cur_anim_event].eventData[AED_SABER_SWING_saber_num] = 0;
				//since we don't know which one they meant if we're hacking this, always use first saber
				anim_events[cur_anim_event].eventData[AED_SABER_SWING_PROBABILITY] = anim_events[cur_anim_event].
					eventData[
						AED_SOUND_PROBABILITY];
				if (lowest_val < 4)
				{
					//fast swing
					anim_events[cur_anim_event].eventData[AED_SABER_SWING_TYPE] = 0; //SWING_FAST;
				}
				else if (lowest_val < 7)
				{
					//medium swing
					anim_events[cur_anim_event].eventData[AED_SABER_SWING_TYPE] = 1; //SWING_MEDIUM;
				}
				else
				{
					//strong swing
					anim_events[cur_anim_event].eventData[AED_SABER_SWING_TYPE] = 2; //SWING_STRONG;
				}
			}
			else if (!Q_stricmpn("sound/weapons/saber/saberspin", string_data, 29))
			{
				//a saber spin
				anim_events[cur_anim_event].eventType = AEV_SABER_SPIN;
				anim_events[cur_anim_event].eventData[AED_SABER_SPIN_saber_num] = 0;
				//since we don't know which one they meant if we're hacking this, always use first saber
				anim_events[cur_anim_event].eventData[AED_SABER_SPIN_PROBABILITY] = anim_events[cur_anim_event].
					eventData[
						AED_SOUND_PROBABILITY];
				if (string_data[29] == 'o')
				{
					//saberspinoff
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 0;
				}
				else if (string_data[29] == '1')
				{
					//saberspin1
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 2;
				}
				else if (string_data[29] == '2')
				{
					//saberspin2
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 3;
				}
				else if (string_data[29] == '3')
				{
					//saberspin3
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 4;
				}
				else if (string_data[29] == '%')
				{
					//saberspin%d
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 5;
				}
				else
				{
					//just plain saberspin
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 1;
				}
			}
			break;
		case AEV_FOOTSTEP: //# animID AEV_FOOTSTEP framenum footstepType
			//get footstep type
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[cur_anim_event].eventData[AED_FOOTSTEP_TYPE] = GetIDForString(footstepTypeTable, token);
			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_FOOTSTEP_PROBABILITY] = atoi(token);
			break;
		case AEV_EFFECT: //# animID AEV_EFFECT framenum effectpath boltName
			//get effect index
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[cur_anim_event].eventData[AED_EFFECTINDEX] = trap->FX_RegisterEffect(token);
			//get bolt index
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (Q_stricmp("none", token) != 0 && Q_stricmp("NULL", token) != 0)
			{
				//actually are specifying a bolt to use
				if (!anim_events[cur_anim_event].stringData)
				{
					//eh, whatever. no dynamic stuff, so this will do.
					anim_events[cur_anim_event].stringData = (char*)BG_Alloc(2048);
				}
				strcpy(anim_events[cur_anim_event].stringData, token);
			}
			//NOTE: this string will later be used to add a bolt and store the index, as below:
			//animEvent->eventData[AED_BOLTINDEX] = trap->G2API_AddBolt( &cent->gent->ghoul2[cent->gent->playerModel], animEvent->stringData );
			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_EFFECT_PROBABILITY] = atoi(token);
			break;
		case AEV_FIRE: //# animID AEV_FIRE framenum altfire chance to fire
			//get altfire
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_FIRE_ALT] = atoi(token);
			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_FIRE_PROBABILITY] = atoi(token);
			break;
		case AEV_MOVE: //# animID AEV_MOVE framenum forwardpush rightpush uppush
			//get forward push
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_MOVE_FWD] = atoi(token);
			//get right push
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_MOVE_RT] = atoi(token);
			//get upwards push
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_MOVE_UP] = atoi(token);
			break;
		default: //unknown?
			SkipRestOfLine(text_p);
			continue;
		}

		if (cur_anim_event == last_anim_event)
		{
			last_anim_event++;
		}
	}
}

/*
======================
BG_ParseAnimationEvtFile

Loads and parses an animation-event configuration file:
	models/players/<model>/mpanimevents.cfg

Supports:
- optional "include" directives
- upper/lower event blocks
- caching to avoid re-parsing
- recursive include protection
======================
*/
bgLoadedEvents_t bgAllEvents[MAX_ANIM_FILES];
int bgNumAnimEvents = 1;
static int bg_animParseIncluding = 0;

// Single shared text buffer for animation event parsing.
// Replaces the old 80 KB stack allocation.
static char bgAnimEvtTextBuffer[BG_ANIM_TEXT_BUFFER_SIZE]; // MD->SJE parity (2026-10-13): was 80000
// how much of it the files being read take: an included file is read behind the text of the file that includes it - it
// used to overwrite it, and the lines after the include (the battle droid's own sounds) were lost (2026-12-21)
static int bgAnimEvtTextUsed = 0;

// The Master set's events (slot 0) as the start of another slot's; the strings are copied, a later line may rewrite them
static void BG_CopyAnimEvents(animevent_t* to, const animevent_t* from)
{
	for (int i = 0; i < MAX_ANIM_EVENTS; i++)
	{
		to[i] = from[i];
		if (from[i].stringData)
		{
			to[i].stringData = (char*)BG_Alloc(MAX_QPATH);
			Q_strncpyz(to[i].stringData, from[i].stringData, MAX_QPATH);
		}
	}
}

int BG_ParseAnimationEvtFile(const char* as_filename, const int animFileIndex, const int eventFileIndex)
{
	const char* text_p = NULL;
	const int text_start = bg_animParseIncluding > 0 ? bgAnimEvtTextUsed : 0;
	char* text = bgAnimEvtTextBuffer + text_start;      // static global buffer
	char sfilename[MAX_QPATH];
	fileHandle_t f = 0;
	int i;
	int used_index = -1;

	assert(animFileIndex < MAX_ANIM_FILES);
	assert(eventFileIndex < MAX_ANIM_FILES);

	// Determine which event index to use
	const int forced_index = (eventFileIndex == -1) ? 0 : eventFileIndex;

	if (forced_index < 0 || forced_index >= MAX_ANIM_FILES || animFileIndex < 0 || animFileIndex >= MAX_ANIM_FILES)
	{
		// SJE: release-build guard (the asserts above only work in debug builds)
		Com_Printf(S_COLOR_YELLOW "WARNING: no free animation event slot for %s\n", as_filename);
		return 0;
	}

	// Skip if already parsed (unless inside an include)
	if (bg_animParseIncluding <= 0)
	{
		if (bgAllEvents[forced_index].eventsParsed)
			return forced_index;
	}

	animevent_t* legs_anim_events = bgAllEvents[forced_index].legsAnimEvents;
	animevent_t* torso_anim_events = bgAllEvents[forced_index].torsoAnimEvents;
	const animation_t* animations = bgAllAnims[animFileIndex].anims;

	// Check if this file was already loaded (avoid duplicates)
	if (bg_animParseIncluding <= 0)
	{
		for (i = 0; i < bgNumAnimEvents && forced_index != 0; i++)
		{
			if (!Q_stricmp(as_filename, bgAllEvents[i].filename))
				return i;
		}
	}

	// Build full path to mpanimevents.cfg
	// safe vehicle-based selection of event file
	if (as_filename && strstr(as_filename, "droideka2"))
	{
		Com_sprintf(sfilename, sizeof(sfilename), "models/players/droideka/animevents.cfg");
	}
	else if (as_filename && strstr(as_filename, "SBD2/default"))
	{
		Com_sprintf(sfilename, sizeof(sfilename), "models/players/SBD/animevents.cfg");
	}
	else
	{
		Com_sprintf(sfilename, sizeof(sfilename), "%smpanimevents.cfg", as_filename);
	}

	// Initialize event arrays (only when not inside an include)
	if (bg_animParseIncluding <= 0)
	{
		for (i = 0; i < MAX_ANIM_EVENTS; i++)
		{
			torso_anim_events[i].eventType = AEV_NONE;
			legs_anim_events[i].eventType = AEV_NONE;

			torso_anim_events[i].keyFrame = -1;
			legs_anim_events[i].keyFrame = -1;

			torso_anim_events[i].stringData = NULL;
			legs_anim_events[i].stringData = NULL;

			for (int j = 0; j < AED_ARRAY_SIZE; j++)
			{
				torso_anim_events[i].eventData[j] = -1;
				legs_anim_events[i].eventData[j] = -1;
			}

			torso_anim_events[i].ambtime = 0;
			legs_anim_events[i].ambtime = 0;
			torso_anim_events[i].ambrandom = 0;
			legs_anim_events[i].ambrandom = 0;
		}
	}

	// Load file
	int len = trap->FS_Open(sfilename, &f, FS_READ);
	if (len <= 0 && strstr(sfilename, "mpanimevents.cfg"))
	{
		// no MP events file here: use the animevents.cfg SP and MP share (as MD MP). Own skeletons keep their step
		// sounds there (galak_mech, assassin_droid, ...), so without this they had no footsteps in MP
		if (f)
		{
			trap->FS_Close(f);
			f = 0;
		}
		Com_sprintf(sfilename, sizeof(sfilename), "%sanimevents.cfg", as_filename);
		len = trap->FS_Open(sfilename, &f, FS_READ);
	}
	if (len <= 0 && bg_animParseIncluding <= 0 && animFileIndex > 0 && bgAllAnims[animFileIndex].filename[0])
	{
		// a model on its own skeleton keeps its events next to its skeleton's animation.cfg when that is in another
		// folder: try (mp)animevents.cfg in the anim set's folder (as MD MP)
		char setDir[MAX_QPATH];
		Q_strncpyz(setDir, bgAllAnims[animFileIndex].filename, sizeof setDir);
		char* setSlash = Q_strrchr(setDir, '/');
		if (setSlash && Q_stricmpn(setDir, as_filename, (int)(setSlash - setDir) + 1))
		{
			setSlash[1] = 0;
			for (i = 0; i < 2 && len <= 0; i++)
			{
				if (f)
				{
					trap->FS_Close(f);
					f = 0;
				}
				Com_sprintf(sfilename, sizeof(sfilename), "%s%sanimevents.cfg", setDir, i == 0 ? "mp" : "");
				len = trap->FS_Open(sfilename, &f, FS_READ);
			}
		}
	}

	// As SP (NPC_stats.cpp): a model on the Master set has the Master's events and its own file's on top. Here only the
	// files with an "include _humanoid" had them: every other NPC (Obi-Wan, Qui-Gon, the clones...) walked without a
	// footstep. No file of its own: the Master's slot itself (2026-12-21)
	const qboolean on_master = bg_animParseIncluding <= 0 && forced_index != 0 && animFileIndex == 0 ? qtrue : qfalse;
	if (on_master)
	{
		if (!bgAllEvents[0].eventsParsed)
		{
			BG_ParseAnimationEvtFile("models/players/_humanoid/", 0, -1);
		}
		if (len <= 0)
		{
			if (f)
			{
				trap->FS_Close(f);
			}
			return 0;
		}
		BG_CopyAnimEvents(torso_anim_events, bgAllEvents[0].torsoAnimEvents);
		BG_CopyAnimEvents(legs_anim_events, bgAllEvents[0].legsAnimEvents);
	}

	if (len <= 0)
	{
		if (f)
		{
			trap->FS_Close(f);
		}
		goto finish;
	}

	if (len >= (int)sizeof(bgAnimEvtTextBuffer) - text_start - 1)
	{
		trap->FS_Close(f);
#ifndef FINAL_BUILD
		Com_Error(ERR_DROP, "File %s too long\n", sfilename);
#else
		Com_Printf("File %s too long\n", sfilename);
#endif
		goto finish;
	}

	trap->FS_Read(text, len, f);
	text[len] = '\0';
	trap->FS_Close(f);
	bgAnimEvtTextUsed = text_start + len + 1;

	text_p = text;

	COM_BeginParseSession("BG_ParseAnimationEvtFile");

	// Parse tokens
	while (1)
	{
		const char* token = COM_Parse(&text_p);
		if (!token || !token[0])
			break;

		// include <otherfile>
		if (!Q_stricmp(token, "include"))
		{
			const char* include_filename = COM_Parse(&text_p);
			if (include_filename && !(on_master && !Q_stricmp(include_filename, "_humanoid"))) // (it has those already)
			{
				char full_i_path[MAX_QPATH];
				Com_sprintf(full_i_path, sizeof(full_i_path),
					"models/players/%s/", include_filename);

				bg_animParseIncluding++;
				BG_ParseAnimationEvtFile(full_i_path, animFileIndex, forced_index);
				bg_animParseIncluding--;
				bgAnimEvtTextUsed = text_start + len + 1;
			}
			continue;
		}

		// UPPER or LOWER event blocks
		if (!Q_stricmp(token, "UPPEREVENTS"))
		{
			ParseAnimationEvtBlock(as_filename, torso_anim_events, animations, &text_p);
		}
		else if (!Q_stricmp(token, "LOWEREVENTS"))
		{
			ParseAnimationEvtBlock(as_filename, legs_anim_events, animations, &text_p);
		}
	}

	used_index = forced_index;

finish:

	// Mark as parsed (only when not inside include)
	if (bg_animParseIncluding <= 0)
	{
		bgAllEvents[forced_index].eventsParsed = qtrue;
		Q_strncpyz(bgAllEvents[forced_index].filename, as_filename,
			sizeof(bgAllEvents[forced_index].filename));

		if (forced_index != 0)
			bgNumAnimEvents++;

		// SJE: a model without an mpanimevents.cfg (rockettrooper, many creatures) still gets this (empty, initialised)
		// event slot. It used to get -1, which callers store in eventAnimIndex and later index bgAllEvents[-1] with
		// (crash in CG_PlayerAnimEventDo). Later calls for the same file already returned this slot.
		used_index = forced_index;
	}

	return used_index;
}
#endif

/*
======================
BG_ParseAnimationFile

Read a configuration file containing animation counts and rates
models/players/visor/animation.cfg, etc

======================
*/
int bg_parse_animation_file(const char* filename, animation_t* anim_set, const qboolean is_humanoid)
{
	char* text_p = NULL;
	int i = 0;
	int used_index = 0;
	int next_index = bgNumAllAnims;
	qboolean dyn_alloc = qfalse;
	static char bgpa_ftext[BG_ANIM_TEXT_BUFFER_SIZE]; // MD->SJE parity (2026-10-13): was 120000
	fileHandle_t f = 0;

	bgpa_ftext[0] = '\0';

	if (!is_humanoid)
	{
		i = 0;
		while (i < bgNumAllAnims)
		{
			//see if it's been loaded already
			if (!Q_stricmp(bgAllAnims[i].filename, filename))
			{
				bgAllAnims[i].anims;
				return i; //alright, we already have it.
			}
			i++;
		}

		//Looks like it has not yet been loaded. Allocate space for the anim set if we need to, and continue along.
		if (!anim_set)
		{
			if (strstr(filename, "players/_humanoid/"))
			{
				//then use the static humanoid set.
				anim_set = bgHumanoidAnimations;
				next_index = 0;
			}
			else if (strstr(filename, "players/rockettrooper/"))
			{
				//rockettrooper always index 1
				next_index = 1;
				anim_set = BG_AnimsetAlloc();
				dyn_alloc = qtrue;
				//so we know to free this memory in case we have to return early. Don't want any leaks.

				if (!anim_set)
				{
					assert(!"Anim set alloc failed!");
					return -1;
				}
			}
			else
			{
				anim_set = BG_AnimsetAlloc();
				dyn_alloc = qtrue;
				//so we know to free this memory in case we have to return early. Don't want any leaks.

				if (!anim_set)
				{
					assert(!"Anim set alloc failed!");
					return -1;
				}
			}
		}
	}
#ifdef _DEBUG
	else
	{
		assert(anim_set);
	}
#endif

	// load the file
	if (!bgpa_ftext_loaded || !is_humanoid)
	{
		//rww - We are always using the same animation config now. So only load it once.
		const int len = trap->FS_Open(filename, &f, FS_READ);
		if (len <= 0 || len >= sizeof bgpa_ftext - 1)
		{
			trap->FS_Close(f);
			if (dyn_alloc)
			{
				BG_AnimsetFree();
			}
			if (len > 0)
			{
				Com_Error(ERR_DROP, "%s exceeds the allowed game-side animation buffer!", filename);
			}
			return -1;
		}

		trap->FS_Read(bgpa_ftext, len, f);

		bgpa_ftext[len] = 0;
		trap->FS_Close(f);
	}
	else
	{
		if (dyn_alloc)
		{
			assert(!"Should not have allocated dynamically for humanoid");
			BG_AnimsetFree();
		}
		return 0; //humanoid index
	}

	// parse the text
	text_p = bgpa_ftext;

	//initialize anim array so that from 0 to MAX_ANIMATIONS, set default values of 0 1 0 100
	for (i = 0; i < MAX_ANIMATIONS; i++)
	{
		anim_set[i].firstFrame = 0;
		anim_set[i].numFrames = 0;
		anim_set[i].loopFrames = -1;
		anim_set[i].frameLerp = 100;
	}

	// read information for each frame
	while (1)
	{
		char* token = COM_Parse(&text_p);

		if (!token || !token[0])
		{
			break;
		}

		const int anim_num = GetIDForString(animTable, token);
		if (anim_num == -1)
		{
#ifdef _DEBUG
			if (strcmp(token, "ROOT"))
			{
				Com_Printf(S_COLOR_RED"WARNING: Unknown token %s in %s\n", token, filename);
			}
			while (token[0])
			{
				token = COM_ParseExt(&text_p, qfalse); //returns empty string when next token is EOL
			}
#endif
			continue;
		}

		token = COM_Parse(&text_p);
		if (!token)
		{
			break;
		}
		anim_set[anim_num].firstFrame = atoi(token);

		token = COM_Parse(&text_p);
		if (!token)
		{
			break;
		}
		anim_set[anim_num].numFrames = atoi(token);

		token = COM_Parse(&text_p);
		if (!token)
		{
			break;
		}
		anim_set[anim_num].loopFrames = atoi(token);

		token = COM_Parse(&text_p);
		if (!token)
		{
			break;
		}
		float fps = atof(token);
		if (fps == 0)
		{
			fps = 1; //Don't allow divide by zero error
		}
		if (fps < 0)
		{
			//backwards
			anim_set[anim_num].frameLerp = floor(1000.0f / fps);

			//Slow down saber moves...
			for (int x = 4; x < LS_MOVE_MAX; x++)
			{
				if (saberMoveData[x].animToUse + 77 * 4 == anim_num) // SS_TAVION
				{
					anim_set[anim_num].frameLerp *= 1.2;
					break;
				}
				if (saberMoveData[x].animToUse + 77 * 5 == anim_num) // SS_DUAL
				{
					anim_set[anim_num].frameLerp *= 1.1;
					break;
				}
				if (saberMoveData[x].animToUse + 77 * 6 == anim_num) // SS_STAFF
				{
					anim_set[anim_num].frameLerp *= 1.1;
					break;
				}
			}
		}
		else
		{
			anim_set[anim_num].frameLerp = ceil(1000.0f / fps);

			//Slow down saber moves...
			for (int x = 4; x < LS_MOVE_MAX; x++)
			{
				if (saberMoveData[x].animToUse + 77 * 4 == anim_num) // SS_TAVION
				{
					anim_set[anim_num].frameLerp *= 1.2;
					break;
				}
				if (saberMoveData[x].animToUse + 77 * 5 == anim_num) // SS_DUAL
				{
					anim_set[anim_num].frameLerp *= 1.1;
					break;
				}
				if (saberMoveData[x].animToUse + 77 * 6 == anim_num) // SS_STAFF
				{
					anim_set[anim_num].frameLerp *= 1.1;
					break;
				}
			}
		}
	}

	if (is_humanoid)
	{
		bgAllAnims[0].anims = anim_set;
		strcpy(bgAllAnims[0].filename, filename);
		bgpa_ftext_loaded = qtrue;

		used_index = 0;
	}
	else
	{
		bgAllAnims[next_index].anims = anim_set;
		strcpy(bgAllAnims[next_index].filename, filename);

		used_index = bgNumAllAnims;

		if (next_index > 1)
		{
			//don't bother increasing the number if this ended up as a humanoid/rockettrooper load.
			bgNumAllAnims++;
		}
		else
		{
			// SJE: only the slot 0 (_humanoid) load means "humanoid text loaded". The rockettrooper slot 1 used to set
			// this too, so when a rockettrooper loaded first the _humanoid set was never loaded (NULL slot 0).
			if (next_index == 0)
			{
				bgpa_ftext_loaded = qtrue;
			}
			used_index = next_index;
		}
	}

	return used_index;
}

static qboolean BG_AnimHasFrames(const animation_t* animations, const int anim)
{
	return anim >= 0 && anim < MAX_ANIMATIONS && animations[anim].numFrames > 0 ? qtrue : qfalse;
}
/*
======================
SJE: per-model skeletons (ported from SJE SP's G_LoadAnimFileSet)

A model.glm names the GLA (skeleton) it is animated with. Like SP, the anim set is the animation.cfg in that GLA's
folder. Each set remembers whether its GLA has the humanoid bones, so a second humanoid skeleton (for example
_humanoid_yoda) gets all the humanoid-only code (bolts, ragdoll, head look, Motion bone...) like _humanoid does,
while creature skeletons keep the creature path. Everything is read from the files, so the game and cgame (and
server and clients) always come to the same answer.
======================
*/
// SJE: the glm/gla file readers, BG_ModelSkeletonFlags, BG_ClassIsCreature and BG_ClassSkeletonOk are in bg_skeleton.c
// (shared with the ui, which needs the same playable rules for its character menu).
extern qboolean BG_GLAIsHumanoid(const char* glaName);

int BG_ParseAnimationFileForGLA(const char* glaName)
{
	char cfgName[MAX_QPATH] = { 0 };

	if (!glaName || !glaName[0])
	{
		return -1;
	}

	Q_strncpyz(cfgName, glaName, sizeof cfgName);
	char* slash = Q_strrchr(cfgName, '/');
	if (!slash)
	{
		return -1;
	}
	*slash = 0;
	if (strlen(cfgName) + strlen("/animation.cfg") >= sizeof cfgName)
	{
		return -1;
	}
	Q_strcat(cfgName, sizeof cfgName, "/animation.cfg");

	const int index = bg_parse_animation_file(cfgName, NULL, qfalse);

	if (index > 1 && index < MAX_ANIM_FILES && !bgAllAnims[index].skelChecked)
	{
		bgAllAnims[index].skelChecked = qtrue;
		bgAllAnims[index].humanoidSkel = BG_GLAIsHumanoid(glaName);
#ifdef _DEBUG // the skeleton each animation set uses: Debug builds only (it printed on every join)
#ifdef _GAME
		Com_Printf("Animation set %d (game): %s, %s skeleton\n", index, cfgName,
			bgAllAnims[index].humanoidSkel ? "humanoid" : "non-humanoid");
#else
		Com_Printf("Animation set %d (cgame): %s, %s skeleton\n", index, cfgName,
			bgAllAnims[index].humanoidSkel ? "humanoid" : "non-humanoid");
#endif
#endif
	}
	return index;
}

// the anim set slot these anims belong to (-1 if unknown)
static int BG_AnimSetIndexFor(const animation_t* animations)
{
	if (!animations)
	{
		return -1;
	}
	if (BG_IsHumanoidAnims(animations))
	{
		return 0;
	}
	for (int i = 0; i < MAX_ANIM_FILES; i++)
	{
		if (bgAllAnims[i].anims == animations)
		{
			return i;
		}
	}
	return -1;
}

static int BG_ResolveOwnSkelAnim(const animation_t* animations, const int anim, const qboolean legs)
{
	if (!animations || anim < 0 || anim >= MAX_ANIMATIONS || BG_IsHumanoidAnims(animations) ||
		animations[anim].numFrames > 0)
	{
		return anim;
	}

	const int index = BG_AnimSetIndexFor(animations);
	if (index <= 0) // the tables exist for own-skeleton and dedicated humanoid sets only
	{
		return anim;
	}

	const short* table = legs ? bgAllAnims[index].resolveLegs : bgAllAnims[index].resolveTorso;
	return table ? table[anim] : anim;
}

static int BG_AnimSetSkelClass(const animation_t* animations)
{
	const int index = BG_AnimSetIndexFor(animations);
	return index > 0 ? bgAllAnims[index].skelClass : CLASS_NONE;
}

qboolean BG_AnimSetIsHumanoid(const int animIndex)
{
	if (animIndex == 0)
	{
		return qtrue;
	}
	if (animIndex < 0 || animIndex >= MAX_ANIM_FILES)
	{
		return qfalse;
	}
	return bgAllAnims[animIndex].humanoidSkel ? qtrue : qfalse;
}

qboolean BG_AnimSetIsHumanoidLike(const int animIndex)
{
	return animIndex <= 1 || BG_AnimSetIsHumanoid(animIndex) ? qtrue : qfalse;
}

// bg_parse_animation_file always puts players/rockettrooper/animation.cfg in slot 1
qboolean BG_AnimSetIsRocketTrooper(const int animIndex)
{
	return animIndex == 1 && bgAllAnims[1].anims ? qtrue : qfalse;
}

// The gonk's own set (models/players/gonk/animation.cfg). In SP every gonk has CLASS_GONK, also the player (the gonk's NPC
// file); in MP a player or bot drawn as the gonk has no NPC class and the class of the class menu, so its set tells it
qboolean BG_AnimSetIsGonk(const int animIndex)
{
	static const char gonkSet[] = "models/players/gonk/";
	return animIndex > 0 && animIndex < MAX_ANIM_FILES && !Q_stricmpn(bgAllAnims[animIndex].filename, gonkSet,
		(int)strlen(gonkSet)) ? qtrue : qfalse;
}

// The NPC class whose (odd) bone layout this skeleton has, for the class-keyed bone code (BG_ClassHasBadBones and
// BG_BoneOrientationsForClass). NPCs: their class, as before. Players and bots have no NPC class: the skeleton they
// were given decides (SJE MP loads the rockettrooper's own skeleton for a rockettrooper player now).
int BG_SkeletonClass(const int NPC_class, const int animIndex)
{
	if (NPC_class != CLASS_NONE)
	{
		return NPC_class;
	}
	if (BG_AnimSetIsRocketTrooper(animIndex))
	{
		return CLASS_ROCKETTROOPER;
	}
	return CLASS_NONE;
}

// SJE: the jetpack classes. As SP (bg_pmove PM_CheckJump: Boba, Mando and the rockettrooper fly with the jetpack):
// a double tap of jump in the air turns the jetpack on for players, bots hold jump to jet and use the flight AI.
qboolean BG_ClassIsJetpackFlyer(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_BOBAFETT:
	case BCLASS_MANDOLORIAN:
	case BCLASS_MANDOLORIAN1:
	case BCLASS_MANDOLORIAN2:
	case BCLASS_ROCKETTROOPER:
		return qtrue;
	default:
		return qfalse;
	}
}

// SJE: classes whose jets are built into the player model (tags *jet1/*jet2, like SP's rockettrooper NPC): the
// jetpack item works as usual, but the separate jetpack model is never drawn and the flames come from the model's jets.
qboolean BG_ClassHasBuiltInJetpack(const int botclass)
{
	return botclass == BCLASS_ROCKETTROOPER ? qtrue : qfalse;
}

// (BG_ModelSkeletonFlags / BG_ModelOwnSkeletonGLA: bg_skeleton.c)

// ---------------------------------------------------------------------------------------------------------------
// SJE: creature and droid player classes. Values from the SP NPC files (ext_data/npcs/*.npc) and the SP class code.
// ---------------------------------------------------------------------------------------------------------------
// (BG_ClassIsCreature / BG_ClassSkeletonOk: bg_skeleton.c)

// SP: r2d2/r5d2.npc WP_STUN_BATON, gonk.npc and protocol.npc WP_NONE (no melee for any of them)
qboolean BG_ClassHasNoFists(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_R2D2:
	case BCLASS_R5D2:
	case BCLASS_GONK:
	case BCLASS_PROTOCOL:
		return qtrue;
	default:
		return qfalse;
	}
}

// SP bg_pmove PM_GentCantJump
qboolean BG_ClassCantJump(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_R2D2:
	case BCLASS_R5D2:
	case BCLASS_GONK:
	case BCLASS_PROTOCOL:
		return qtrue;
	default:
		return qfalse;
	}
}

// a model on its own (not humanoid) skeleton with no real jump anim: no BOTH_JUMP1, or one that only repeats the stand
// pose (galak_mech). It can't jump (as SP, whose NPCs of these never jump); the jump key plays a taunt (G_NoJumpTaunt)
qboolean BG_AnimSetCantJump(const int animIndex)
{
	if (animIndex <= 0 || animIndex >= MAX_ANIM_FILES || animIndex >= bgNumAllAnims || BG_AnimSetIsHumanoidLike(animIndex))
	{
		return qfalse;
	}
	const animation_t* anims = bgAllAnims[animIndex].anims;
	if (!anims)
	{
		return qfalse;
	}
	if (anims[BOTH_JUMP1].numFrames <= 0)
	{
		return qtrue;
	}
	return anims[BOTH_JUMP1].firstFrame == anims[BOTH_STAND1].firstFrame
		&& anims[BOTH_JUMP1].numFrames == anims[BOTH_STAND1].numFrames ? qtrue : qfalse;
}

// a model on its own (not humanoid) skeleton with no real crouch anim: no BOTH_CROUCH1IDLE, or one that only repeats the
// stand pose (protocol droid, R2/R5, gonk, saber droid, the creatures). Players and bots on it don't crouch (full
// height, PmoveSingle); the crouch key plays a taunt (G_NoJumpTaunt)
qboolean BG_AnimSetCantCrouch(const int animIndex)
{
	if (animIndex <= 0 || animIndex >= MAX_ANIM_FILES || animIndex >= bgNumAllAnims || BG_AnimSetIsHumanoidLike(animIndex))
	{
		return qfalse;
	}
	const animation_t* anims = bgAllAnims[animIndex].anims;
	if (!anims)
	{
		return qfalse;
	}
	if (anims[BOTH_CROUCH1IDLE].numFrames <= 0)
	{
		return qtrue;
	}
	return anims[BOTH_CROUCH1IDLE].firstFrame == anims[BOTH_STAND1].firstFrame
		&& anims[BOTH_CROUCH1IDLE].numFrames == anims[BOTH_STAND1].numFrames ? qtrue : qfalse;
}

// classes whose anims always move the whole body (beasts and the weaponless / handless droids): the cgame drives
// lower_lumbar with the legs anim, and their attacks are whole-body anims
qboolean BG_ClassIsWholeBody(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_R2D2:
	case BCLASS_R5D2:
	case BCLASS_GONK:
	case BCLASS_PROTOCOL:
	case BCLASS_WAMPA:
	case BCLASS_RANCOR:
	case BCLASS_HOWLER:
	case BCLASS_MINEMONSTER:
		return qtrue;
	default:
		return qfalse;
	}
}

// SJE (owner decision 2026-10-11): the smallest creatures (gonk, howler, mine monster) are 30-32 units tall in SP, which put
// their first-person eye 2-4 units above the origin (26-28 above the floor, with the model filling the view). They get
// this minimum height instead: stand maxs 20, view height 16 (eye 40 above the floor, 4 below the top of the bbox).
#define CREATURE_MIN_HEIGHT	44

// bbox from the SP .npc "width" (mins/maxs x and y) and "height"/"crouchheight" (maxs z = value + DEFAULT_MINS_2).
// Only classes whose size differs from a human; the humanoid-shaped droids keep the normal player box.
qboolean BG_ClassCreatureSize(const int botclass, float* halfWidth, int* standheight, int* crouchheight)
{
	float w = 0.0f;
	int h = 0, c = 0;

	switch (botclass)
	{
	case BCLASS_R2D2:	// r2d2.npc / r5d2.npc: width 12, height 40
	case BCLASS_R5D2:
		w = 12;
		h = 40;
		c = 40;
		break;
	case BCLASS_GONK:	// gonk.npc: width 12, height 32
		w = 12;
		h = CREATURE_MIN_HEIGHT;	// SP 32
		c = CREATURE_MIN_HEIGHT;
		break;
	case BCLASS_WAMPA:	// wampa.npc: width 30, height 128, crouchheight 80 (scale 150)
		w = 30;
		h = 128;
		c = 80;
		break;
	case BCLASS_RANCOR:	// rancor.npc: width 60, height 160, crouchheight 128 - at 70% (owner decision 2026-10-11: the SP
		// rancor did not fit MP maps; its model scale is 70 too, g_classmodels.h / BG_ClassCreatureScale)
		w = 42;
		h = 112;
		c = 90;
		break;
	case BCLASS_HOWLER:	// howler.npc: height 32, crouchheight 32, no width (SP default 15)
		w = 15;
		h = CREATURE_MIN_HEIGHT;	// SP 32
		c = CREATURE_MIN_HEIGHT;
		break;
	case BCLASS_MINEMONSTER:	// minemonster.npc: width 9, height 30
		w = 9;
		h = CREATURE_MIN_HEIGHT;	// SP 30
		c = CREATURE_MIN_HEIGHT;
		break;
	default:
		return qfalse;
	}
	if (halfWidth)
	{
		*halfWidth = w;
	}
	if (standheight)
	{
		*standheight = h + DEFAULT_MINS_2;
	}
	if (crouchheight)
	{
		*crouchheight = c + DEFAULT_MINS_2;
	}
	return qtrue;
}

// SP .npc "scale" of the creature classes (the model is drawn at this size; the bbox above matches it)
int BG_ClassCreatureScale(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_WAMPA:
		return 150;
	case BCLASS_R2D2:
	case BCLASS_R5D2:
	case BCLASS_GONK:
	case BCLASS_HOWLER:
	case BCLASS_MINEMONSTER:
		return 100;
	case BCLASS_RANCOR:	// 70% of SP (owner decision 2026-10-11)
		return 70;
	default:
		return 0;
	}
}

// The attack anims the SP AI of these classes plays (AI_Wampa, AI_Rancor, AI_Howler, AI_MineMonster), primary / alt fire.
// R2/R5: the stun zap (BOTH_ATTACK3, as WeaponAttackAnim; the r2d2 cfg aliases it to a jolt).
int BG_ClassCreatureAttackAnim(const int botclass, const int weapon, const qboolean alt)
{
	switch (botclass)
	{
	case BCLASS_WAMPA:	// slash / backhand
		return weapon == WP_MELEE ? alt ? BOTH_ATTACK3 : BOTH_ATTACK1 : -1;
	case BCLASS_RANCOR:	// smash / bite
		return weapon == WP_MELEE ? alt ? BOTH_MELEE2 : BOTH_MELEE1 : -1;
	case BCLASS_HOWLER:	// lunge / tongue
		return weapon == WP_MELEE ? alt ? BOTH_ATTACK2 : BOTH_ATTACK1 : -1;
	case BCLASS_MINEMONSTER:	// bite / big bite
		return weapon == WP_MELEE ? alt ? BOTH_ATTACK2 : BOTH_ATTACK1 : -1;
	case BCLASS_R2D2:
	case BCLASS_R5D2:
		return weapon == WP_STUN_BATON ? BOTH_ATTACK3 : -1;
	default:
		return -1;
	}
}

int BG_ClassCreatureNPCClass(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_R2D2:
		return CLASS_R2D2;
	case BCLASS_R5D2:
		return CLASS_R5D2;
	case BCLASS_GONK:
		return CLASS_GONK;
	case BCLASS_PROTOCOL:
		return CLASS_PROTOCOL;
	case BCLASS_WAMPA:
		return CLASS_WAMPA;
	case BCLASS_RANCOR:
		return CLASS_RANCOR;
	case BCLASS_HOWLER:
		return CLASS_HOWLER;
	case BCLASS_MINEMONSTER:
		return CLASS_MINEMONSTER;
	case BCLASS_ASSASSIN_DROID:
		return CLASS_ASSASSIN_DROID;
	case BCLASS_HAZARDTROOPER:
		return CLASS_HAZARD_TROOPER;
	case BCLASS_SABER_DROID:
		return CLASS_SABER_DROID;
	default:
		return CLASS_NONE;
	}
}

/*
===================
LEGS Animations
Base animation for overall body
===================
*/
#if defined(_GAME) && defined(_DEBUG)
// d_animLog 1 (Debug builds only, 2026-11-03): the anims the player (client 0) and entity d_animLogEnt start on the
// legs / torso, server side, in the same lines as SP's d_animLog (bg_panimate.cpp PM_SetAnimFinal), to compare them
static void BG_AnimLog(const playerState_t* ps, const char* part, const int anim, const qboolean restart)
{
	if (d_animLog.integer && (ps->clientNum == 0 || ps->clientNum == d_animLogEnt.integer) && anim >= 0
		&& anim < MAX_ANIMATIONS)
	{
		Com_Printf("ANIMLOG %8d ent %3d %-5s %4d %s%s\n", level.time, ps->clientNum, part, anim, animTable[anim].name,
			restart ? " (restart)" : "");
	}
}
#endif

// (2026-12-22) an anim number that is none (-1, an anim nobody picked): the snapshot sends it as 65535, and every client dropped
// out with "Bad animation number: 65535". The one he plays goes on; the server's console says who it was, once a second
static qboolean BG_BadAnim(const playerState_t* ps, const char* part, const int anim)
{
	if (anim >= 0 && anim < MAX_TOTALANIMATIONS)
	{
		return qfalse;
	}
#ifdef _GAME
	{
		static int told;

		if (level.time > told + 1000 || level.time < told)
		{
			const gentity_t* ent = ps->clientNum >= 0 && ps->clientNum < ENTITYNUM_WORLD ? &g_entities[ps->clientNum] : NULL;
			const int legs = ps->legsAnim, torso = ps->torsoAnim;

			told = level.time;
			Com_Printf("^3BG_SetAnim: bad anim %d (%s) for %s %d: legs %s, torso %s, weapon %d, health %d\n", anim, part,
				ent && ent->NPC_type ? ent->NPC_type : "client", ps->clientNum,
				legs >= 0 && legs < MAX_ANIMATIONS ? animTable[legs].name : "?",
				torso >= 0 && torso < MAX_ANIMATIONS ? animTable[torso].name : "?", ps->weapon, ps->stats[STAT_HEALTH]);
		}
	}
#endif
	return qtrue;
}

static void BG_StartLegsAnim(playerState_t* ps, const int anim)
{
	if (BG_BadAnim(ps, "legs", anim))
	{
		return;
	}
	if (ps->pm_type >= PM_DEAD)
	{
		//vehicles are allowed to do this.. IF it's a vehicle death anim
		if (ps->clientNum < MAX_CLIENTS || anim != BOTH_VT_DEATH1)
		{
			return;
		}
	}
	if (ps->legsTimer > 0)
	{
		return; // a high priority animation is running
	}
#if defined(_GAME) && defined(_DEBUG)
	BG_AnimLog(ps, "LEGS", anim, ps->legsAnim == anim ? qtrue : qfalse);
#endif

	if (ps->legsAnim == anim)
	{
		BG_FlipPart(ps, SETANIM_LEGS);
	}
#ifdef _GAME
	else if (g_entities[ps->clientNum].s.legsAnim == anim)
	{
		//toggled anim to one anim then back to the one we were at previously in
		//one frame, indicating that anim should be restarted.
		BG_FlipPart(ps, SETANIM_LEGS);
	}
#endif
	ps->legsAnim = anim;
}

static void BG_StartTorsoAnim(playerState_t* ps, int anim);

// MovieDuels: the droideka's rolled-up / folding legs anims (SP): its torso plays the same anim (the ball has no
// separate torso pose), so walker-pose torso bones never mix with ball-pose legs
static qboolean BG_DekaRollAnim(const int anim)
{
	return anim == BOTH_RUN1 || anim == BOTH_RUNBACK1 || anim == BOTH_RUN1START || anim == BOTH_RUN1STOP ? qtrue : qfalse;
}

static qboolean PM_DekaRolling(void)
{
	return pm && pm->ps && pm->ps->stats[STAT_HEALTH] > 0 && pm->ps->pm_type < PM_DEAD &&
		BG_DekaRollAnim(pm->ps->legsAnim) && BG_AnimSetSkelClass(pm->animations) == CLASS_DROIDEKA ? qtrue : qfalse;
}

// keep the droideka's torso on its legs anim while it rolls (called after every legs change and once per pmove)
void PM_DekaSyncTorso(void)
{
	if (!PM_DekaRolling() || pm->ps->torsoAnim == pm->ps->legsAnim)
	{
		return;
	}
	BG_StartTorsoAnim(pm->ps, pm->ps->legsAnim);
	pm->ps->torsoTimer = pm->ps->legsTimer;
}

// SP (PM_SetAnimFinal, "Make Sure This Character Has Such An Anim"): an anim the model's set has no frames for is not
// set, the model keeps what it plays. BG_SetAnim does that here as well; the setters below did not. For the sets of
// other skeletons (droids, creatures): the mark2 droid has no stand, so its kneel stays when its hold time is over -
// the stand it does not have used to replace it, and its AI started the kneel again every second, for ever.
static qboolean PM_OtherSkelLacksAnim(const int anim)
{
	if (!pm->animations || anim < 0 || anim >= MAX_ANIMATIONS || BG_AnimHasFrames(pm->animations, anim))
	{
		return qfalse;
	}
	const int index = BG_AnimSetIndexFor(pm->animations);
	return index > 0 && bgAllAnims[index].skelChecked && !bgAllAnims[index].humanoidSkel ? qtrue : qfalse;
}

extern qboolean pm_gunStanceLock; // bg_pmove.c: the gun stance holds both halves (bg_gunStance; MD9 PR #27)
void PM_ContinueLegsAnim(int anim)
{
	if (pm_gunStanceLock)
	{
		return;
	}
	// own skeleton: the anim it plays for this one, resolved before the early-out (else the BG_FlipPart in
	// BG_StartLegsAnim would restart a looping anim every frame)
	anim = BG_ResolveOwnSkelAnim(pm->animations, anim, qtrue);
	if (PM_OtherSkelLacksAnim(anim))
	{
		return;
	}

	if (pm->ps->legsAnim == anim)
	{
		return;
	}
	if (pm->ps->legsTimer > 0 || pm->ps->legsTimer == -1)
	{
		return; // a high priority animation is running
	}

	BG_StartLegsAnim(pm->ps, anim);
	PM_DekaSyncTorso();
}

void PM_ForceLegsAnim(int anim)
{
	const int requested = anim;
	anim = BG_ResolveOwnSkelAnim(pm->animations, anim, qtrue);

	if (anim != requested && pm->ps->legsAnim == anim)
	{
		return; // a substituted anim that is already playing: don't restart it every frame (see PM_StartTorsoAnim)
	}
	if (PM_OtherSkelLacksAnim(anim))
	{
		return;
	}

	if (PM_InSpecialJump(pm->ps->legsAnim) &&
		pm->ps->legsTimer > 0 &&
		!PM_InSpecialJump(anim))
	{
		return;
	}

	if (BG_InRoll(pm->ps, pm->ps->legsAnim) &&
		pm->ps->legsTimer > 0 &&
		!BG_InRoll(pm->ps, anim))
	{
		return;
	}

	pm->ps->legsTimer = 0;
	BG_StartLegsAnim(pm->ps, anim);
	PM_DekaSyncTorso();
}

/*
===================
TORSO Animations
Override animations for upper body
===================
*/
static void BG_StartTorsoAnim(playerState_t* ps, int anim)
{
	if (BG_BadAnim(ps, "torso", anim))
	{
		return;
	}
	if (ps->pm_type >= PM_DEAD)
	{
		return;
	}
#if defined(_GAME) && defined(_DEBUG)
	BG_AnimLog(ps, "TORSO", anim, ps->torsoAnim == anim ? qtrue : qfalse);
#endif

	if (ps->torsoAnim == anim)
	{
		BG_FlipPart(ps, SETANIM_TORSO);
	}
#ifdef _GAME
	else if (g_entities[ps->clientNum].s.torsoAnim == anim)
	{
		//toggled anim to one anim then back to the one we were at previously in
		//one frame, indicating that anim should be restarted.
		BG_FlipPart(ps, SETANIM_TORSO);
	}
#endif
	ps->torsoAnim = anim;
}

// SP's PM_TorsoAnimation does nothing for an NPC a script makes march with his hands up (SET_FORCED_MARCH, the warden
// on artus_detention): his torso keeps TORSO_SURRENDER_START, which his AI sets (AI_Default.c NPC_BSDefault). MP has no
// PM_TorsoAnimation - pmove's torso anims come through PM_StartTorsoAnim / PM_SetAnim - so these leave his torso alone;
// the game's NPC_SetAnim (BG_SetAnim) still plays a script's anims on it, as in SP.
static qboolean PM_ForcedMarchTorso(void)
{
#ifdef _GAME
	const gentity_t* self = pm->ps->clientNum >= MAX_CLIENTS && pm->ps->clientNum < ENTITYNUM_WORLD
		? &g_entities[pm->ps->clientNum] : NULL;
	return self && self->NPC && (self->NPC->scriptFlags & SCF_FORCED_MARCH) ? qtrue : qfalse;
#else
	return qfalse;
#endif
}

extern qboolean pm_gunStanceLock;

extern void BG_SetTorsoAnimTimer(playerState_t* ps, int time);

void PM_StartTorsoAnim(int anim)
{
	if (pm_gunStanceLock || PM_ForcedMarchTorso())
	{
		return;
	}
	const int requested = anim;
	anim = BG_ResolveOwnSkelAnim(pm->animations, anim, qfalse); // own skeleton: the anim it plays for this one

	if (anim != requested && pm->ps->torsoAnim == anim)
	{
		// a substituted anim that is already playing: code that compares torsoAnim with the anim it asks for
		// (e.g. "torsoAnim != PM_GetWeaponReadyAnim()") would otherwise restart it (BG_FlipPart) every frame
		return;
	}

	if (PM_DekaRolling() && anim != pm->ps->legsAnim)
	{// rolling droideka: the torso stays on the legs anim
		PM_DekaSyncTorso();
		return;
	}
	if (PM_OtherSkelLacksAnim(anim))
	{
		return;
	}
	if (pm->ps->torsoTimer == -1 && anim != pm->ps->torsoAnim)
	{// (2026-12-17) an action's anim (a shot...) ends a script's torso hold (timer -1), as in SP, where these anims are
		// set with SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD and get a timer of their own. Left at -1, the weapon poses
		// after it would wait for ever (PM_StartGunTorsoPose leaves a held torso alone).
		BG_SetTorsoAnimTimer(pm->ps, 0);
	}
	BG_StartTorsoAnim(pm->ps, anim);
}

/*
-------------------------
PM_SetLegsAnimTimer
-------------------------
*/
#ifdef _GAME
extern void Q3_TaskIDClear(int* taskID);
#endif

void BG_SetLegsAnimTimer(playerState_t* ps, const int time)
{
	ps->legsTimer = time;

	if (ps->legsTimer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional.  NOTENOTE Yeah this seems dumb, but it mirrors SP.
		ps->legsTimer = 0;
	}
#ifdef _GAME
	if (!ps->legsTimer && trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_LOWER))
	{
		//Waiting for legsAnimTimer to complete, and it just got set to zero
		if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_BOTH))
		{
			//Not waiting for top
			trap->ICARUS_TaskIDComplete((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_LOWER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&g_entities[ps->clientNum].taskID[TID_ANIM_LOWER]); //Bottom is done, regardless
			if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_UPPER))
			{
				//top is done and we're done
				trap->ICARUS_TaskIDComplete((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_BOTH);
			}
		}
	}
#endif
}

/*
-------------------------
PM_SetTorsoAnimTimer
-------------------------
*/
void BG_SetTorsoAnimTimer(playerState_t* ps, const int time)
{
	ps->torsoTimer = time;

	if (ps->torsoTimer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional.  NOTENOTE Yeah this seems dumb, but it mirrors SP.
		ps->torsoTimer = 0;
	}
#ifdef _GAME
	if (!ps->torsoTimer && trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_UPPER))
	{
		//Waiting for torsoAnimTimer to complete, and it just got set to zero
		if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_BOTH))
		{
			//Not waiting for bottom
			trap->ICARUS_TaskIDComplete((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_UPPER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&g_entities[ps->clientNum].taskID[TID_ANIM_UPPER]); //Top is done, regardless
			if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_LOWER))
			{
				//lower is done and we're done
				trap->ICARUS_TaskIDComplete((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_BOTH);
			}
		}
	}
#endif
}

void PM_SaberStartTransAnim(const int clientNum, const int saberAnimLevel, const int weapon, const int anim, float* animSpeed, const int fatigued)
{
	// Double jump: its forward flip plays twice as fast (bg_pmove.c PM_CheckDoubleJump, FLAG_DOUBLEJUMPFLIP)
	if (anim == BOTH_FLIP_F && fatigued & 1 << FLAG_DOUBLEJUMPFLIP)
	{
		*animSpeed *= 2.0f;
		return;
	}
	// Wall-run (Fallen Order style): the run lasts as long as its animation, so it plays slower and longer (in MP the
	// server timers and every client's playback both come through here, so they stay the same)
	if (anim == BOTH_WALL_RUN_LEFT || anim == BOTH_WALL_RUN_RIGHT)
	{
		*animSpeed *= WALL_RUN_ANIM_SCALE;
		return;
	}
	// Force long leap: SP starts it under force speed 3 (timescale 0.25) and its PM_SetAnimFinal times the start anim
	// with that speed-up (1 / 0.25), so the leap (held while this anim runs) lasts 2.65 s / 4. MP has no timescale.
	if (anim == BOTH_FORCELONGLEAP_START || anim == BOTH_FORCEJUMPDASH_START) // the jump dash pose plays as the leap's
	{
		*animSpeed *= LONG_LEAP_START_ANIM_SCALE;
		return;
	}
	// SS_BLASTER (Kyle): its top-to-bottom attack is BOTH_PULL_IMPALE_STAB, which holds the stab pose a long time; it
	// plays faster (item 318). No return: the saber speeds below still apply.
	if (anim == BOTH_PULL_IMPALE_STAB && saberAnimLevel == SS_BLASTER && weapon == WP_SABER)
	{
		*animSpeed *= SABERBLASTER_IMPALE_STAB_SPEED;
	}
	char buf[128] = { 0 };

	// Read global saber animation speed multiplier: the server's cvar, which reaches the clients as systeminfo. Where a
	// client lacks it (it used to be server-only) the empty string read as 0 froze every medium-style swing on that
	// client's screen - its own and everybody else's - and gave its predicted swings endless timers. Missing or not
	// above 0: 1, the default.
	trap->Cvar_VariableStringBuffer("g_saberAnimSpeed", buf, sizeof buf);
	const float saberanimscale = buf[0] && atof(buf) > 0.0f ? atof(buf) : 1.0f;

	// Only sabers use this system
	if (weapon != WP_SABER)
	{
		return;
	}

	//==============================================================
	// 1. Apply saber-specific animSpeedScale (per-saber .sab file)
	//==============================================================
	if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_ROLL_STAB))
	{
		const saberInfo_t* saber = BG_MySaber(clientNum, 0);

		if (saber && saber->animSpeedScale != 1.0f)
		{
			*animSpeed *= saber->animSpeedScale;
		}

		saber = BG_MySaber(clientNum, 1);

		if (saber && saber->animSpeedScale != 1.0f)
		{
			*animSpeed *= saber->animSpeedScale;
		}
	}

	//==============================================================
	// 2. Main animation-range block
	//==============================================================
	if ((BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_H7_S7_BR)) ||
		(BG_InAnimRange(anim, BOTH_T1_BR__R, BOTH_T1_BL_TL)) ||
		(BG_InAnimRange(anim, BOTH_T2_BR__R, BOTH_T2_BL_TL)) ||
		(BG_InAnimRange(anim, BOTH_T3_BR__R, BOTH_T3_BL_TL)) ||
		(BG_InAnimRange(anim, BOTH_T4_BR__R, BOTH_T4_BL_TL)) ||
		(BG_InAnimRange(anim, BOTH_T5_BR__R, BOTH_T5_BL_TL)) ||
		(BG_InAnimRange(anim, BOTH_T6_BR__R, BOTH_T6_BL_TL)) ||
		(BG_InAnimRange(anim, BOTH_T7_BR__R, BOTH_T7_BL_TL)) ||
		(BG_InAnimRange(anim, BOTH_S1_S1_T_, BOTH_S1_S1_TR)) ||
		(BG_InAnimRange(anim, BOTH_S2_S1_T_, BOTH_S2_S1_TR)) ||
		(BG_InAnimRange(anim, BOTH_S3_S1_T_, BOTH_S3_S1_TR)) ||
		(BG_InAnimRange(anim, BOTH_S4_S1_T_, BOTH_S4_S1_TR)) ||
		(BG_InAnimRange(anim, BOTH_S5_S1_T_, BOTH_S5_S1_TR)))
	{
		//==============================================================
		// 2A. Fatigue: Attack Fatigue
		//==============================================================
		if ((fatigued & (1 << FLAG_ATTACKFATIGUE)) != 0)
		{
			// excludes each anim individually.
			if (anim != BOTH_FORCEWALLRELEASE_FORWARD &&
				anim != BOTH_FORCEWALLRUNFLIP_START &&
				anim != BOTH_FORCEWALLRUNFLIP_END &&
				anim != BOTH_JUMPFLIPSTABDOWN &&
				anim != BOTH_JUMPFLIPSLASHDOWN1 &&
				anim != BOTH_LUNGE2_B__T_)
			{
				*animSpeed *= 0.85f;
			}
		}

		//==============================================================
		// 2B. Fatigue: Slow Bounce
		//==============================================================
		else if ((fatigued & (1 << FLAG_SLOWBOUNCE)) != 0)
		{
			const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
			const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

			if (isBounce)
			{
				*animSpeed *= 0.6f;
			}
			else if (isReturn)
			{
				*animSpeed *= 0.8f;
			}
		}

		//==============================================================
		// 2C. Fatigue: Old Slow Bounce
		//==============================================================
		else if ((fatigued & (1 << FLAG_OLDSLOWBOUNCE)) != 0)
		{
			const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
			const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

			if (isBounce || isReturn)
			{
				*animSpeed *= 0.6f;
			}
		}

		//==============================================================
		// 2D. Fatigue: Parried
		//==============================================================
		else if ((fatigued & (1 << FLAG_PARRIED)) != 0)
		{
			const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
			const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

			if (isBounce || isReturn)
			{
				*animSpeed *= 0.90f;
			}
		}

		//==============================================================
		// 2E. Fatigue: Blocked
		//==============================================================
		else if ((fatigued & (1 << FLAG_BLOCKED)) != 0)
		{
			const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
			const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

			if (isBounce || isReturn)
			{
				*animSpeed *= 0.85f;
			}
		}

		//==============================================================
		// 2F. Fatigue: Massive Bounce
		//==============================================================
		else if ((fatigued & (1 << FLAG_MBLOCKBOUNCE)) != 0)
		{
			const qboolean isMassive = PM_SaberInMassiveBounce(anim) ? qtrue : qfalse;

			if (isMassive)
			{
				*animSpeed *= 0.5f;
			}
		}

		//==============================================================
		// 2G. No fatigue flags → apply saber style scaling
		//==============================================================
		else
		{
			switch (saberAnimLevel)
			{
			case SS_DUAL:
				if (BG_InAnimRange(anim, BOTH_H6_S6_T_, BOTH_H6_S6_BR))
				{
					*animSpeed *= 0.6f;
				}
				else
				{
					*animSpeed *= 0.90f;
				}
				break;

			case SS_STAFF:
				if (BG_InAnimRange(anim, BOTH_H7_S7_T_, BOTH_H7_S7_BR))
				{
					*animSpeed *= 0.8f;
				}
				else
				{
					*animSpeed *= 0.90f;
				}
				break;

			case SS_FAST:
				*animSpeed *= 1.1f;
				break;
			case SS_BLASTER: // SS_BLASTER: faster saber attacks than SS_FAST (Jace 2026-10-30)
				*animSpeed *= SABERBLASTER_SABER_ANIM_SPEED;
				break;
			case SS_MEDIUM:
				*animSpeed *= 1.0f;
				break;
			case SS_STRONG:
			case SS_DESANN:
				*animSpeed *= 0.95f;
				break;

			case SS_TAVION:
				*animSpeed *= 0.9f;
				break;

			default:
				*animSpeed *= saberanimscale;
				break;
			}
		}
	}

	// Riposte (g_saberPerfectParry, 2026-11-09): the riposte swing after a perfect parry plays 15% faster
	// (FLAG_RIPOSTE in userInt3 while it runs, set in PM_SetSaberMove; networked, so every client plays it the same)
	if (fatigued & 1 << FLAG_RIPOSTE)
	{
		*animSpeed *= 1.15f;
	}
}

/*
-------------------------
PM_SetAnimFinal
-------------------------
*/
qboolean PM_RunningAnim(int anim);
qboolean PM_WalkingAnim(int anim);

static void BG_SetAnimFinal(playerState_t* ps, const animation_t* animations, const int setAnimParts, const int anim, const int setAnimFlags)
{
	float editAnimSpeed = 1;

	if (!animations)
	{
		return;
	}

	assert(anim > -1);
	assert(animations[anim].firstFrame > 0 || animations[anim].numFrames > 0);

	PM_SaberStartTransAnim(ps->clientNum, ps->fd.saberAnimLevel, ps->weapon, anim, &editAnimSpeed, ps->userInt3);

	// Set torso anim
	if (setAnimParts & SETANIM_TORSO)
	{
		// Don't reset if it's already running the anim
		if (ps->torsoAnim == anim && !(setAnimFlags & SETANIM_FLAG_RESTART) && !(setAnimFlags & SETANIM_FLAG_PACE))
		{
			goto setAnimLegs;
		}
		// or if a more important anim is running
		if ((ps->torsoTimer > 0 || ps->torsoTimer == -1) &&
			(setAnimFlags & SETANIM_FLAG_PACE && ps->torsoAnim == anim
				|| !(setAnimFlags & SETANIM_FLAG_OVERRIDE)))
		{
			goto setAnimLegs;
		}

		// or while the Dark Stasis cast throw plays: it owns the torso until it is over (2026-10-27, DH)
		if (ps->torsoAnim == BOTH_SUPERPUSH && anim != BOTH_SUPERPUSH && ps->torsoTimer > 0
			&& ps->fd.forcePowersActive & 1 << FP_DARK_STASIS && ps->stats[STAT_HEALTH] > 0)
		{
			goto setAnimLegs;
		}

		BG_StartTorsoAnim(ps, anim);

		if (setAnimFlags & SETANIM_FLAG_HOLD)
		{
			if (setAnimFlags & SETANIM_FLAG_HOLDLESS)
			{
				// Make sure to only wait in full 1/20 sec server frame intervals.
				if (editAnimSpeed > 0)
				{
					if (animations[anim].numFrames < 2)
					{
						//single frame animations should just run with one frame worth of animation.
						ps->torsoTimer = fabs(animations[anim].frameLerp) * (1 / editAnimSpeed);
					}
					else
					{
						ps->torsoTimer = ((double)animations[anim].numFrames - 1) * fabs(animations[anim].frameLerp) * (1 /
							editAnimSpeed);
					}

					if (ps->torsoTimer > 1)
					{
						//set the timer to be one unit of time less than the actual animation time so the timer will expire on the frame at which the animation finishes.
						ps->torsoTimer--;
					}
				}
			}
			else
			{
				ps->torsoTimer = animations[anim].numFrames * fabs(animations[anim].frameLerp);
				if ((anim == BOTH_FORCELONGLEAP_START || anim == BOTH_FORCEJUMPDASH_START) && editAnimSpeed > 0)
				{// the long leap start anim is timed at its played speed (SP: under force speed)
					ps->torsoTimer = (int)(ps->torsoTimer / editAnimSpeed);
				}
			}
		}
	}

setAnimLegs:
	// Set legs anim
	if (setAnimParts & SETANIM_LEGS)
	{
		// Don't reset if it's already running the anim
		if (ps->legsAnim == anim && !(setAnimFlags & SETANIM_FLAG_RESTART) && !(setAnimFlags & SETANIM_FLAG_PACE))
		{
			goto setAnimDone;
		}
		// or if a more important anim is running
		if ((ps->legsTimer > 0 || ps->legsTimer == -1) && (setAnimFlags & SETANIM_FLAG_PACE && ps->legsAnim ==
			anim
			|| !(setAnimFlags & SETANIM_FLAG_OVERRIDE)))
		{
			goto setAnimDone;
		}

		BG_StartLegsAnim(ps, anim);

		if (setAnimFlags & SETANIM_FLAG_HOLD)
		{
			if (setAnimFlags & SETANIM_FLAG_HOLDLESS)
			{
				int dur = ((double)animations[anim].numFrames - 1) * fabs(animations[anim].frameLerp);
				const int speedDif = dur - dur * editAnimSpeed;
				dur += speedDif;
				if (dur > 1)
				{
					ps->legsTimer = dur - 1;
				}
				else
				{
					ps->legsTimer = fabs(animations[anim].frameLerp);
				}
			}
			else
			{
				ps->legsTimer = animations[anim].numFrames * fabs(animations[anim].frameLerp);
				if ((anim == BOTH_FORCELONGLEAP_START || anim == BOTH_FORCEJUMPDASH_START) && editAnimSpeed > 0)
				{// the long leap start anim is timed at its played speed (SP: under force speed)
					ps->legsTimer = (int)(ps->legsTimer / editAnimSpeed);
				}
			}

			if (PM_RunningAnim(anim) ||
				PM_WalkingAnim(anim)) //these guys are ok, they don't actually reference pm
			{
				if (ps->fd.forcePowersActive & 1 << FP_SPEED)
				{
					ps->legsTimer /= 1.7;
				}
			}
		}
	}

setAnimDone:
	return;
}

// Dying in water (DH 2026-10-25): BOTH_DEATH19, played 25% slower (cg_players.c, g_combat.c); the body floats from
// its frame 20 (bg_pmove PM_WaterMove) and ragdolls from its frame 45 (g_active.c, g_client.c BodyFloat). Returns how
// many of its frames have played, or -1 when the legs are not in it.
float BG_WaterDeathFrame(const playerState_t* ps, const animation_t* anims)
{
	if (!ps || !anims || ps->legsAnim != BOTH_DEATH19)
	{
		return -1.0f;
	}
	const float msPerFrame = fabs(anims[BOTH_DEATH19].frameLerp) / 0.75f;
	if (msPerFrame <= 0.0f)
	{
		return -1.0f;
	}
	return (anims[BOTH_DEATH19].numFrames - 1) - ps->legsTimer / msPerFrame;
}
static void PM_SetAnimFinal(const int setAnimParts, const int anim, const int setAnimFlags)
{
	BG_SetAnimFinal(pm->ps, pm->animations, setAnimParts, anim, setAnimFlags);
}

qboolean BG_HasAnimation(const int AnimIndex, const int animation)
{
	//must be a valid anim number
	if (animation < 0 || animation >= MAX_ANIMATIONS)
	{
		return qfalse;
	}

	//Must have a file index entry
	if (AnimIndex < 0 || AnimIndex > bgNumAllAnims)
		return qfalse;

	const animation_t* animations = bgAllAnims[AnimIndex].anims;

	//No frames, no anim
	if (animations[animation].numFrames == 0)
		return qfalse;

	//Has the sequence
	return qtrue;
}

int PM_PickAnim(const int AnimIndex, const int min_anim, const int max_anim)
{
	int anim = 0;
	int count = 0;

	do
	{
		anim = Q_irand(min_anim, max_anim);
		count++;
	} while (!BG_HasAnimation(AnimIndex, anim) && count < 1000);

	if (count == 1000)
	{
		//guess we just don't have a death anim then.
		return -1;
	}

	return anim;
}

//I want to be able to use this on a playerstate even when we are not the focus
//of a pmove too so I have ported it to true BGishness.
//Please do not reference pm in this function or any functions that it calls,
//or I will cry. -rww
#if defined(_GAME) || defined(_CGAME)
extern int BG_ModelRemapAnim(const playerState_t* ps, const animation_t* animations, int anim); // SJE 2026-12-03: bg_pmove.c
#endif

void BG_SetAnim(playerState_t* ps, const animation_t* animations, int setAnimParts, int anim, const int setAnimFlags)
{
	if (BG_BadAnim(ps, "set", anim))
	{
		return;
	}
	if (!animations)
	{
		animations = bgAllAnims[0].anims;
	}
#if defined(_GAME) || defined(_CGAME)
	anim = BG_ModelRemapAnim(ps, animations, anim); // SJE 2026-12-03: the model group's own anims (Yoda, Vader, Cal ...), as SP
#endif

	// sje: a model on its own skeleton plays what its set has for an anim it lacks (SP's choice for MP's class
	// anims, the set's own death/knockdown/jump... variants) instead of freezing in its last pose
	if (!BG_IsHumanoidAnims(animations) && anim >= 0 && anim < MAX_ANIMATIONS && animations[anim].numFrames <= 0)
	{
		const int legsAnim = BG_ResolveOwnSkelAnim(animations, anim, qtrue);
		const int torsoAnim = BG_ResolveOwnSkelAnim(animations, anim, qfalse);

		if ((setAnimParts & SETANIM_BOTH) == SETANIM_BOTH && legsAnim != torsoAnim)
		{// different anims on the torso and the legs (e.g. SBD_WEAPON_STANDING: weapon ready / stand)
			BG_SetAnim(ps, animations, SETANIM_TORSO, torsoAnim, setAnimFlags);
			BG_SetAnim(ps, animations, SETANIM_LEGS, legsAnim, setAnimFlags);
			return;
		}
		anim = setAnimParts & SETANIM_TORSO ? torsoAnim : legsAnim;
	}

	if (animations[anim].firstFrame == 0 && animations[anim].numFrames == 0)
	{
		if (anim == BOTH_RUNBACK1 ||
			anim == BOTH_WALKBACK1 ||
			anim == BOTH_RUN1)
		{
			//hack for droids
			anim = BOTH_WALK2;
		}

		if (animations[anim].firstFrame == 0 && animations[anim].numFrames == 0)
		{
			// (DH 2026-12-10) the set has no frames for this anim (a cutscene's BOTH_CIN_* on a model without it): the
			// current anim goes on. But a figure that has no anim with frames yet (a cutscene actor whose first anim is
			// this one) stood in its skeleton's frame 0, the T pose: it stands instead
			const qboolean torsoBare = (setAnimParts & SETANIM_TORSO) && (ps->torsoAnim < 0 || ps->torsoAnim >= MAX_ANIMATIONS
				|| animations[ps->torsoAnim].numFrames <= 0) ? qtrue : qfalse;
			const qboolean legsBare = (setAnimParts & SETANIM_LEGS) && (ps->legsAnim < 0 || ps->legsAnim >= MAX_ANIMATIONS
				|| animations[ps->legsAnim].numFrames <= 0) ? qtrue : qfalse;

			if ((!torsoBare && !legsBare) || animations[BOTH_STAND1].numFrames <= 0)
			{
				//still? Just return then I guess.
				return;
			}
			anim = BOTH_STAND1;
		}
	}

	if (ps->stats[STAT_HEALTH] > 0)
	{
		//don't lock anims if the guy is dead
		if (ps->torsoTimer
			&& PM_LockedAnim(ps->torsoAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			setAnimParts &= ~SETANIM_TORSO;
		}

		if (ps->legsTimer
			&& PM_LockedAnim(ps->legsAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			setAnimParts &= ~SETANIM_LEGS;
		}
	}

	if (setAnimFlags & SETANIM_FLAG_OVERRIDE)
	{
		if (setAnimParts & SETANIM_TORSO)
		{
			if (setAnimFlags & SETANIM_FLAG_RESTART || ps->torsoAnim != anim)
			{
				BG_SetTorsoAnimTimer(ps, 0);
			}
		}
		if (setAnimParts & SETANIM_LEGS)
		{
			if (setAnimFlags & SETANIM_FLAG_RESTART || ps->legsAnim != anim)
			{
				BG_SetLegsAnimTimer(ps, 0);
			}
		}
	}

	BG_SetAnimFinal(ps, animations, setAnimParts, anim, setAnimFlags);
}

void PM_SetAnim(const int setAnimParts, const int anim, const int setAnimFlags)
{
	if (pm_gunStanceLock)
	{
		return;
	}
	if ((setAnimParts & SETANIM_TORSO) && !(setAnimParts & SETANIM_LEGS) && PM_ForcedMarchTorso())
	{// forced to march: his torso keeps its surrender pose (above)
		return;
	}
	if ((setAnimParts & SETANIM_TORSO) && !(setAnimParts & SETANIM_LEGS) && PM_DekaRolling())
	{// rolling droideka: the torso stays on the legs anim
		PM_DekaSyncTorso();
		return;
	}

	BG_SetAnim(pm->ps, pm->animations, setAnimParts, anim, setAnimFlags);

	if (setAnimParts & SETANIM_LEGS)
	{
		PM_DekaSyncTorso();
	}
}

float BG_GetSelfTorsoAnimPoint(const playerState_t* ps, const int animSetIndex)
{
	// Safety
	if (ps == NULL)
	{
		return 0.0f;
	}

	// Validate animSetIndex
	const int bgAnimsCount = (int)(sizeof(bgAllAnims) / sizeof(bgAllAnims[0]));
	if (animSetIndex < 0 || animSetIndex >= bgAnimsCount)
	{
		return 0.0f;
	}

	if (bgAllAnims[animSetIndex].anims == NULL)
	{
		return 0.0f;
	}

	// Validate torsoAnim
	const int torsoAnim = ps->torsoAnim;
	if (torsoAnim < 0)
	{
		return 0.0f;
	}

	const animation_t* anim = &bgAllAnims[animSetIndex].anims[torsoAnim];

	if (anim->numFrames <= 0)
	{
		return 0.0f;
	}

	// Compute animation length
	float animSpeedFactor = 1.0f;
	PM_SaberStartTransAnim(ps->clientNum, ps->fd.saberAnimLevel, ps->weapon, ps->torsoAnim, &animSpeedFactor, ps->userInt3);

	float attackAnimLength = 0.0f;

	if (animSpeedFactor > 0.0f)
	{
		if (anim->numFrames < 2)
		{
			attackAnimLength = fabs(anim->frameLerp) * (1.0f / animSpeedFactor);
		}
		else
		{
			attackAnimLength = ((double)anim->numFrames - 1) * fabs(anim->frameLerp) * (1.0f / animSpeedFactor);
		}

		if (attackAnimLength > 1.0f)
		{
			attackAnimLength -= 1.0f;
		}
	}

	if (attackAnimLength <= 0.0f)
	{
		return 0.0f;
	}

	const float timeRemaining = (float)ps->torsoTimer;
	const float timeElapsed = attackAnimLength - timeRemaining;

	float percent = timeElapsed / attackAnimLength;

	// Clamp
	if (percent < 0.0f)
	{
		percent = 0.0f;
	}
	else if (percent > 1.0f)
	{
		percent = 1.0f;
	}

	return percent;
}

float BG_GetLegsAnimPoint(const playerState_t* ps, const int animSetIndex)
{
	// Safety: validate playerState
	if (ps == NULL)
	{
		//Com_Printf("BG_GetLegsAnimPoint: ps == NULL\n");
		return 0.0f;
	}

	// Validate animSetIndex
	const int bgAnimsCount = (int)(sizeof(bgAllAnims) / sizeof(bgAllAnims[0]));
	if (animSetIndex < 0 || animSetIndex >= bgAnimsCount)
	{
		//Com_Printf("BG_GetLegsAnimPoint: animSetIndex %d out of range\n", animSetIndex);
		return 0.0f;
	}

	// Validate anim table pointer
	if (bgAllAnims[animSetIndex].anims == NULL)
	{
		//Com_Printf("BG_GetLegsAnimPoint: bgAllAnims[%d].anims == NULL\n", animSetIndex);
		return 0.0f;
	}

	// Validate legsAnim
	const int legsAnim = ps->legsAnim;
	if (legsAnim < 0)
	{
		//Com_Printf("BG_GetLegsAnimPoint: legsAnim < 0 (%d)\n", legsAnim);
		return 0.0f;
	}

	const animation_t* anim = &bgAllAnims[animSetIndex].anims[legsAnim];

	// Validate animation frame count
	if (anim->numFrames <= 0)
	{
		//Com_Printf("BG_GetLegsAnimPoint: anim->numFrames <= 0 for legsAnim %d\n", legsAnim);
		return 0.0f;
	}

	// Compute animation speed factor
	float animSpeedFactor = 1.0f;
	PM_SaberStartTransAnim(ps->clientNum, ps->fd.saberAnimLevel, ps->weapon, ps->legsAnim, &animSpeedFactor, ps->userInt3);

	float attackAnimLength = 0.0f;

	if (animSpeedFactor > 0.0f)
	{
		if (anim->numFrames < 2)
		{
			attackAnimLength = fabs(anim->frameLerp) * (1.0f / animSpeedFactor);
		}
		else
		{
			attackAnimLength = ((double)anim->numFrames - 1) * fabs(anim->frameLerp) * (1.0f / animSpeedFactor);
		}

		if (attackAnimLength > 1.0f)
		{
			attackAnimLength -= 1.0f;
		}
	}

	if (attackAnimLength <= 0.0f)
	{
		//Com_Printf("BG_GetLegsAnimPoint: attackAnimLength <= 0\n");
		return 0.0f;
	}

	const float timeRemaining = (float)ps->legsTimer;
	const float timeElapsed = attackAnimLength - timeRemaining;

	float percent = timeElapsed / attackAnimLength;

	// Clamp
	if (percent < 0.0f)
	{
		percent = 0.0f;
	}
	else if (percent > 1.0f)
	{
		percent = 1.0f;
	}

	return percent;
}

qboolean BG_HopAnim(const int anim)
{
	//check to see if anim is a hop animation.
	switch (anim)
	{
	case BOTH_HOP_R:
	case BOTH_HOP_L:
	case BOTH_HOP_F:
	case BOTH_HOP_B:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_BounceAnim(const int anim)
{
	//check for saber bounce animation
	if (BG_InAnimRange(anim, BOTH_B1_BR___, BOTH_B1_BL___)
		|| BG_InAnimRange(anim, BOTH_B2_BR___, BOTH_B2_BL___)
		|| BG_InAnimRange(anim, BOTH_B3_BR___, BOTH_B3_BL___)
		|| BG_InAnimRange(anim, BOTH_B4_BR___, BOTH_B4_BL___)
		|| BG_InAnimRange(anim, BOTH_B5_BR___, BOTH_B5_BL___)
		|| BG_InAnimRange(anim, BOTH_B6_BR___, BOTH_B6_BL___)
		|| BG_InAnimRange(anim, BOTH_B7_BR___, BOTH_B7_BL___))
	{
		return qtrue;
	}

	return qfalse;
}

qboolean BG_SprintAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SPRINT_VADER:
	case BOTH_SPRINT_BDROID:
	case BOTH_SPRINT_GRIEV:
	case BOTH_SPRINT_PAL:
	case BOTH_SPRINT:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_MP:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_SaberSprintAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SPRINT_SINGLE_LIGHTSABER:
	case BOTH_SPRINT_STAFF_LIGHTSABER:
	case BOTH_SPRINT_DUAL_LIGHTSABER:
	case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
	case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_ANI:
	case BOTH_SPRINT_STAFF_LIGHTSABER_ANI:
	case BOTH_SPRINT_STAFF_LIGHTSABER_GALEN:
	case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
	case BOTH_SPRINT_SABER:
	case BOTH_SPRINT_SABER_MP:
	case BOTH_RUN_DUAL:
	case BOTH_RUN_DUAL_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN_STAFF:
	case BOTH_RUN_STAFF_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN_STAFF_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_WeaponSprintAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SPRINT_BAZOOKA:
	case BOTH_SPRINT_BAZOOKA_BDROID:
	case BOTH_SPRINT_BLASTER:
	case BOTH_SPRINT_DOUBLE_PISTOL:
	case BOTH_SPRINT_DOUBLE_PISTOL_BDROID:
	case BOTH_SPRINT_GRENADE:
	case BOTH_SPRINT_GRENADE_BDROID:
	case BOTH_SPRINT_HEAVY:
	case BOTH_SPRINT_HEAVY_BDROID:
	case BOTH_SPRINT_MINIGUN:
	case BOTH_SPRINT_MINIGUN_BDROID:
	case BOTH_SPRINT_PISTOL:
	case BOTH_SPRINT_PISTOL_BDROID:
	case BOTH_SPRINT:
	case BOTH_SPRINT_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SPRINT_MP:
	case BOTH_RUN1:
	case BOTH_RUN1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN1_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN1_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN1_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN1_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN2_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN2_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN2_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN2_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN_DUAL_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN_STAFF_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN_STAFF_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_RUN2:
	case BOTH_JOG_BLASTER: // SJE 2026-12-02: the gun run / sprint (was BOTH_RUN3 / BOTH_RUN3_MP)
	case BOTH_RUN3:
	case BOTH_RUN3_MP:
	case BOTH_RUN4:
	case BOTH_JOG_PISTOL: // SJE 2026-12-02: the pistol run / sprint (was BOTH_RUN5 / BOTH_SPRINT)
	case BOTH_RUN5:
	case BOTH_RUN6:
	case BOTH_RUN7:
	case BOTH_RUN8:
	case BOTH_RUN9:
	case BOTH_RUN10:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean manual_saberreadyanim(const int anim)
{
	//check for saber block animation
	switch (anim)
	{
		//special case anims
	case BOTH_STAND1_REELO:
	case BOTH_SABER_REY_STANCE_MD9:
	case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
	case BOTH_SABEREADY_STANCE_MD9:
	case BOTH_SABERSTAFF_STANCE_ALT_MD9:
	case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
	case BOTH_SABERYODA_STANCE_MD9:
	case BOTH_STAND1: //not really a saberstance anim, actually... "saber off" stance
	case BOTH_STAND1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_STAND2: //single-saber, medium style
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_LUKE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_MACE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSLOW_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_LUKE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSLOW_STANCE_JKA_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_JKA_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_MACE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_MAUL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERTAVION_STANCE_JKA_VADER: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDESANN_STANCE_JKA_DF2: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERDESANN_STANCE_JKA_MACE: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_SABERFAST_STANCE_JKA: // SP's JKA-table stances (SP lists them next to the plain ones; their style
	case BOTH_SABERSLOW_STANCE_JKA: // versions count as these through BG_UnstyleAnim)
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERSTANCE_STANCE: //similar to stand2
	case BOTH_SABERYODA_STANCE: //YODA saber style
	case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
	case BOTH_SABERDUAL_STANCE_ALT: //alt dual
	case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
	case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
	case BOTH_SABEROBI_STANCE: //obiwan
	case BOTH_SABEREADY_STANCE: //ready
	case BOTH_SABER_REY_STANCE: //rey
		return qtrue;
	default:;
	}
	return qfalse;
}