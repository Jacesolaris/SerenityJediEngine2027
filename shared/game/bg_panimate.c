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

#ifdef SP_GAME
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

#include "game/common_headers.h"

// define GAME_INCLUDE so that g_public.h does not define the
// short, server-visible gclient_t and gentity_t structures,
// because we define the full size ones in this file
#define GAME_INCLUDE
#endif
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
#ifdef SP_GAME
#include "game/g_shared.h"
#include "game/bg_local.h"
#include "cgame/cg_local.h"
#include "game/anims.h"
extern int PM_ModelSaberAnim(int anim); // SJE 2026-12-03: bg_pmove.cpp
#include "game/bg_modelanims.h" // SJE 2026-12-03: the model groups' own anims (PM_SetAnimFinal)
#include "game/Q3_Interface.h"
#include "game/g_local.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include <cmath>
#include <cgame\cg_camera.h>
#endif
#include "game/bg_public.h"
#ifdef SP_GAME
#include <qcommon\q_platform.h>
#include <qcommon\q_math.h>
#include "game/ghoul2_shared.h"
#include "game/surfaceflags.h"
#include "game/ai.h"
#else
#include "game/anims.h"
#endif
#include "game/teams.h"
#ifdef SP_GAME
#include "game/b_local.h"
#include "game/weapons.h"
#include <cstdlib>
#include "game/statindex.h"
#else
#include "cgame/animtable.h"

#ifdef _GAME
#include "game/g_local.h"
#elif _CGAME
#include "cgame/cg_local.h"
#elif UI_BUILD
#include "ui/ui_local.h"
#endif
#include "game/bg_weapons.h"
#include <math.h>
#include <string.h>
#include <assert.h>
#endif
#include <qcommon\q_string.h>
#ifdef SP_GAME
#include "game/g_functions.h"
#else
#include <stdlib.h>
#include <qcommon\q_math.h>
#include <qcommon\qfiles.h>
#include <qcommon\q_color.h>
#include <qcommon\q_platform.h>
#include "game/bg_vehicles.h"
#endif

// SS_BLASTER saber attack / transition anim speed (SS_FAST is 1.1): Jace 2026-10-30
#define SABERBLASTER_SABER_ANIM_SPEED	1.3f
// SS_BLASTER top-to-bottom attack: BOTH_PULL_IMPALE_STAB (PM_SetSaberMove) holds its stab pose a long time, so it plays
// faster for SS_BLASTER only (item 318, DH 2026-11-10). Raise to shorten it more, 1.0f = as before.
#define SABERBLASTER_IMPALE_STAB_SPEED	1.75f

#ifdef SP_GAME
extern pmove_t* pm;
extern pml_t pml;
extern cvar_t* g_ICARUSDebug;
extern cvar_t* g_timescale;
extern cvar_t* g_synchSplitAnims;
#ifdef _DEBUG
extern cvar_t* d_animLog;
extern cvar_t* d_animLogEnt;
#endif
#ifndef FINAL_BUILD
extern cvar_t* g_AnimWarning;
#endif
extern cvar_t* g_noFootSlide;
extern cvar_t* g_gaitFootMatch;
extern cvar_t* g_gaitBlend;
extern cvar_t* g_gaitBlendRunning;

// (MD team) the blend between two walk / run cycles keeps the old cycle running (Ghoul2 held it on one frame: the legs
// mixed a frozen pose into the moving one) - BONE_ANIM_BLEND_RUNNING with the blend, g_gaitBlendRunning
static int PM_BlendRunningFlags(const int flags, const bool running)
{
	return running && flags & BONE_ANIM_BLEND ? flags | BONE_ANIM_BLEND_RUNNING : flags;
}
extern cvar_t* g_gaitBlendSide;
extern qboolean PM_StrafeAnim(int anim);
extern qboolean PM_StrafeLeftAnim(int anim);

// A side step into the side step to the other side (D <-> A): the hips turn round from one side to the other
static qboolean PM_SideStepReversal(const int old_anim, const int new_anim)
{
	return old_anim >= 0 && old_anim < MAX_ANIMATIONS && PM_StrafeAnim(old_anim) && PM_StrafeAnim(new_anim)
		&& !PM_StrafeLeftAnim(old_anim) != !PM_StrafeLeftAnim(new_anim) ? qtrue : qfalse;
}
extern cvar_t* g_noFootSlideRunScale;
extern cvar_t* g_noFootSlideWalkScale;
extern cvar_t* g_saberAnimSpeed;
extern cvar_t* g_saberPerfectParry;
extern cvar_t* g_saberAutoAim;
extern cvar_t* g_speederControlScheme;
extern cvar_t* g_saberNewControlScheme;
extern cvar_t* g_noIgniteTwirl;

extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold = 0.0f);
extern void WP_ForcePowerDrain(const gentity_t* self, forcePowers_t force_power, int override_amt);
extern qboolean ValidAnimFileIndex(int index);
extern int G_AnimGLAOffset(int file_index, int gla_slot);
extern qboolean PM_ControlledByPlayer();
extern qboolean PM_KickingAnim(int anim);
extern qboolean PM_DroidMelee(int npc_class);
extern qboolean PM_PainAnim(int anim);
extern qboolean PM_JumpingAnim(int anim);
extern qboolean PM_FlippingAnim(int anim);
extern qboolean PM_RollingAnim(int anim);
extern qboolean PM_SwimmingAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InRoll(const playerState_t* ps);
extern qboolean PM_DodgeAnim(int anim);
extern qboolean PM_InSlopeAnim(int anim);
extern qboolean PM_ForceAnim(int anim);
extern qboolean PM_InKnockDownOnGround(playerState_t* ps);
extern qboolean PM_InSpecialJump(int anim);
extern qboolean PM_RunningAnim(int anim);
extern qboolean PM_AimedWeaponGaitAnim(int anim);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_WindAnim(int anim);
extern qboolean PM_SaberStanceAnim(int anim);
extern qboolean PM_SaberDrawPutawayAnim(int anim);
extern void PM_SetJumped(float height, qboolean force);
extern qboolean PM_InGetUpNoRoll(const playerState_t* ps);
extern qboolean PM_CrouchAnim(int anim);
extern qboolean G_TryingKataAttack(const usercmd_t* cmd);
extern qboolean G_TryingCartwheel(const gentity_t* self, const usercmd_t* cmd);
extern qboolean G_TryingJumpAttack(const gentity_t* self, const usercmd_t* cmd);
extern qboolean G_TryingJumpForwardAttack(const gentity_t* self, const usercmd_t* cmd);
extern qboolean G_TryingLungeAttack(const gentity_t* self, const usercmd_t* cmd);
extern qboolean G_TryingPullAttack(const gentity_t* self, const usercmd_t* cmd, qboolean am_pulling);
extern qboolean G_InCinematicSaberAnim(const gentity_t* self);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern qboolean PM_InSaberAnim(int anim);
extern int g_crosshairEntNum;
extern int PM_ReturnforQuad(int quad);
int PM_AnimLength(const int index, const animNumber_t anim);
qboolean PM_LockedAnim(int anim);
qboolean PM_StandingAnim(int anim);
qboolean PM_StandingidleAnim(int anim);
qboolean PM_InOnGroundAnim(playerState_t* ps);
qboolean PM_SuperBreakWinAnim(int anim);
qboolean PM_SuperBreakLoseAnim(int anim);
qboolean PM_LockedAnim(int anim);
saberMoveName_t PM_SaberFlipOverAttackMove();
qboolean PM_CheckFlipOverAttackMove(qboolean checkEnemy);
qboolean PM_NPCRandomDFAAllowed(); // item 369, below
saberMoveName_t PM_SaberLungeAttackMove(qboolean fallback_to_normal_lunge);
qboolean PM_CheckLungeAttackMove();
extern qboolean PM_SpinningSaberAnim(int anim);
extern qboolean PM_BounceAnim(int anim);
qboolean PM_SaberReturnAnim(int anim);
qboolean PM_StandingAtReadyAnim(int anim);
extern qboolean PM_WalkingOrRunningAnim(int anim);
extern qboolean IsSurrendering(const gentity_t* self);
extern qboolean PM_Can_Do_Kill_Move();
extern qboolean PM_SaberInMassiveBounce(const int anim);

// Silly, but I'm replacing these macros so they are shorter!
#define AFLAG_IDLE	(SETANIM_FLAG_NORMAL)
#define AFLAG_ACTIVE (SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS)
#define AFLAG_WAIT (SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS)
#define AFLAG_FINISH (SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS)

//FIXME: add the alternate anims for each style?
saberMoveData_t saberMoveData[LS_MOVE_MAX] = {
	//							NB:randomized
	// name		anim(do all styles?)startQ	endQ	setanimflag		blend,	blocking	chain_idle		chain_attack	trailLen
	{ "None", BOTH_STAND1, Q_R, Q_R, AFLAG_IDLE, 350, BLK_NO, LS_NONE, LS_NONE, 0 }, // LS_NONE		= 0,

	// General movements with saber
	{ "Ready", BOTH_STAND2, Q_R, Q_R, AFLAG_IDLE, 350, BLK_WIDE, LS_READY, LS_S_R2L, 0 }, // LS_READY,
	{ "Draw", BOTH_STAND1TO2, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW,
	{ "Draw2", BOTH_SABER_IGNITION, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW2,
	{ "Draw3", BOTH_GRIEVOUS_SABERON, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW3,
	{ "Putaway", BOTH_STAND2TO1, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY,

	// Attacks
	//UL2LR
	{ "TL2BR Att", BOTH_A1_TL_BR, Q_TL, Q_BR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_TL2BR, LS_R_TL2BR, 200 }, // LS_A_TL2BR
	//SLASH LEFT
	{ "L2R Att", BOTH_A1__L__R, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_L2R, LS_R_L2R, 200 }, // LS_A_L2R
	//LL2UR
	{ "BL2TR Att", BOTH_A1_BL_TR, Q_BL, Q_TR, AFLAG_ACTIVE, 50, BLK_TIGHT, LS_R_BL2TR, LS_R_BL2TR, 200 }, // LS_A_BL2TR
	//LR2UL
	{ "BR2TL Att", BOTH_A1_BR_TL, Q_BR, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_BR2TL, LS_R_BR2TL, 200 }, // LS_A_BR2TL
	//SLASH RIGHT
	{ "R2L Att", BOTH_A1__R__L, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_R2L, LS_R_R2L, 200 }, // LS_A_R2L
	//UR2LL
	{ "TR2BL Att", BOTH_A1_TR_BL, Q_TR, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_TR2BL, LS_R_TR2BL, 200 }, // LS_A_TR2BL
	//SLASH DOWN
	{ "T2B Att", BOTH_A1_T__B_, Q_T, Q_B, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_T2B, LS_R_T2B, 200 }, // LS_A_T2B
	//special attacks
	{ "Back Stab", BOTH_A2_STABBACK1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_BACKSTAB
	{ "Back Stab_b", BOTH_A2_STABBACK1B, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_BACKSTAB_B
	{ "Back Att", BOTH_ATTACK_BACK, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_BACK
	{ "CR Back Att", BOTH_CROUCHATTACKBACK1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_BACK_CR
	{ "RollStab", BOTH_ROLL_STAB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_ROLL_STAB
	{ "Lunge Att", BOTH_LUNGE2_B__T_, Q_B, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_LUNGE
	{ "Jump Att", BOTH_FORCELEAP2_T__B_, Q_T, Q_B, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_JUMP_T__B__
	{ "Palp Att", BOTH_FORCELEAP_PALP, Q_T, Q_B, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_JUMP_PALP_
	{ "Flip Stab", BOTH_JUMPFLIPSTABDOWN, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_T___R, 200 },
	// LS_A_FLIP_STAB
	{ "Flip Slash", BOTH_JUMPFLIPSLASHDOWN1, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R_T_, 200 },
	// LS_A_FLIP_SLASH
	{ "DualJump Atk", BOTH_JUMPATTACK6, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_BL_TR, 200 },
	// LS_JUMPATTACK_DUAL
	{ "DualJump Atkgrie", BOTH_GRIEVOUS_LUNGE, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_BL_TR, 200 },
	// LS_GRIEVOUS_LUNGE

	{ "DualJumpAtkL_A", BOTH_ARIAL_LEFT, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_A_TL2BR, 200 },
	// LS_JUMPATTACK_ARIAL_LEFT
	{ "DualJumpAtkR_A", BOTH_ARIAL_RIGHT, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_A_TR2BL, 200 },
	// LS_JUMPATTACK_ARIAL_RIGHT

	{ "DualJumpAtkL_A", BOTH_CARTWHEEL_LEFT, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_TL_BR, 200 },
	// LS_JUMPATTACK_CART_LEFT
	{ "DualJumpAtkR_A", BOTH_CARTWHEEL_RIGHT, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_TR_BL, 200 },
	// LS_JUMPATTACK_CART_RIGHT

	{ "DualJumpAtkLStaff", BOTH_BUTTERFLY_FL1, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__L__R, 200 },
	// LS_JUMPATTACK_STAFF_LEFT
	{ "DualJumpAtkRStaff", BOTH_BUTTERFLY_FR1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R__L, 200 },
	// LS_JUMPATTACK_STAFF_RIGHT

	{ "ButterflyLeft", BOTH_BUTTERFLY_LEFT, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__L__R, 200 },
	// LS_BUTTERFLY_LEFT
	{ "ButterflyRight", BOTH_BUTTERFLY_RIGHT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R__L, 200 },
	// LS_BUTTERFLY_RIGHT

	{ "BkFlip Atk", BOTH_JUMPATTACK7, Q_B, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_T___R, 200 },
	// LS_A_BACKFLIP_ATK
	{ "DualSpinAtk", BOTH_SPINATTACK6, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_SPINATTACK_DUAL
	{ "DualSpinAtkgrie", BOTH_SPINATTACKGRIEVOUS, Q_R, Q_R,AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_SPINATTACK_GRIEV
	{ "StfSpinAtk", BOTH_SPINATTACK7, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_SPINATTACK
	{ "LngLeapAtk", BOTH_FORCELONGLEAP_ATTACK, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_LEAP_ATTACK
	{ "SwoopAtkR", BOTH_VS_ATR_S, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 200 }, // LS_SWOOP_ATTACK_RIGHT
	{ "SwoopAtkL", BOTH_VS_ATL_S, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 200 }, // LS_SWOOP_ATTACK_LEFT
	{ "TauntaunAtkR", BOTH_VT_ATR_S, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_TAUNTAUN_ATTACK_RIGHT
	{ "TauntaunAtkL", BOTH_VT_ATL_S, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_TAUNTAUN_ATTACK_LEFT
	{ "StfKickFwd", BOTH_A7_KICK_F, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_F
	{ "StfKickFwd2", BOTH_A7_KICK_F2, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_F2
	{ "StfKickBack", BOTH_A7_KICK_B, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_B
	{ "StfKickBack2", BOTH_A7_KICK_B2, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_B2
	{ "StfKickBack3", BOTH_A7_KICK_B3, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_B3
	{ "StfKickRight", BOTH_A7_KICK_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_R
	{ "StfslapRight", BOTH_A7_SLAP_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_R
	{ "StfKickLeft", BOTH_A7_KICK_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_L
	{ "StfslapLeft", BOTH_A7_SLAP_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_L
	{ "StfKickSpin", BOTH_A7_KICK_S, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_S
	{ "StfKickBkFwd", BOTH_A7_KICK_BF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_BF
	{ "StfKickSplit", BOTH_A7_KICK_RL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_RL
	{ "StfKickFwdAir", BOTH_A7_KICK_F_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_F_AIR
	{ "StfKickFwdAir2", BOTH_A7_KICK_F_AIR2, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_F_AIR2
	{ "StfKickBackAir", BOTH_A7_KICK_B_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_B_AIR
	{ "StfKickRightAir", BOTH_A7_KICK_R_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_R_AIR
	{ "StfKickLeftAir", BOTH_A7_KICK_L_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },// LS_KICK_L_AIR

	{ "StabDown", BOTH_STABDOWN, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_STABDOWN
	{ "StabDownStf", BOTH_STABDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },	// LS_STABDOWN_STAFF
	{ "StabDownDual", BOTH_STABDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },		// LS_STABDOWN_DUAL
	{ "StabDownbhd", BOTH_STABDOWN_BACKHAND, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },	// LS_STABDOWN_BACKHAND

	{ "SmashDown", BOTH_SMASHDOWN_SINGLE, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },   // LS_SMASHDOWN_SINGLE
	{ "smashDownStf", BOTH_SMASHDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SMASHDOWN_STAFF
	{ "SmashDownDual", BOTH_SMASHDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SMASHDOWN_DUAL

	{ "dualspinprot", BOTH_A6_SABERPROTECT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },
	// LS_DUAL_SPIN_PROTECT
	{ "dualspinprotgrie", BOTH_GRIEVOUS_PROTECT, Q_R, Q_R,AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },
	// LS_DUAL_SPIN_PROTECT_GRIE
	{ "StfSoulCal", BOTH_A7_SOULCAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },
	// LS_STAFF_SOULCAL
	{ "specialyoda", BOTH_YODA_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },
	// LS_YODA_SPECIAL
	{ "specialfast", BOTH_A1_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A1_SPECIAL
	{ "specialmed", BOTH_A2_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A2_SPECIAL
	{ "specialstr", BOTH_A3_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A3_SPECIAL
	{ "specialtav", BOTH_A4_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A4_SPECIAL
	{ "specialdes", BOTH_A5_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A5_SPECIAL
	{ "specialgri", BOTH_GRIEVOUS_SPIN, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },
	// LS_GRIEVOUS_SPECIAL
	{ "upsidedwnatk", BOTH_FLIP_ATTACK7, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_UPSIDE_DOWN_ATTACK
	{ "pullatkstab", BOTH_PULL_IMPALE_STAB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_PULL_ATTACK_STAB
	{ "pullatkswing", BOTH_PULL_IMPALE_SWING, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_PULL_ATTACK_SWING
	{ "AloraSpinAtk", BOTH_ALORA_SPIN_SLASH, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_SPINATTACK_ALORA
	{ "Dual FB Atk", BOTH_A6_FB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_DUAL_FB
	{ "Dual LR Atk", BOTH_A6_LR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_DUAL_LR
	{ "StfHiltBash", BOTH_A7_HILT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_HILT_BASH
	{ "StfsmackRight", BOTH_SMACK_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_SMACK_R
	{ "StfsmackLeft", BOTH_SMACK_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_SMACK_L

	//starts
	{ "TL2BR St", BOTH_S1_S1_TL, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_TL2BR, LS_A_TL2BR, 200 }, // LS_S_TL2BR
	{ "L2R St", BOTH_S1_S1__L, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_L2R, LS_A_L2R, 200 }, // LS_S_L2R
	{ "BL2TR St", BOTH_S1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_BL2TR, LS_A_BL2TR, 200 }, // LS_S_BL2TR
	{ "BR2TL St", BOTH_S1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_BR2TL, LS_A_BR2TL, 200 }, // LS_S_BR2TL
	{ "R2L St", BOTH_S1_S1__R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_R2L, LS_A_R2L, 200 }, // LS_S_R2L
	{ "TR2BL St", BOTH_S1_S1_TR, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_TR2BL, LS_A_TR2BL, 200 }, // LS_S_TR2BL
	{ "T2B St", BOTH_S1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_T2B, LS_A_T2B, 200 }, // LS_S_T2B

	//returns
	{ "TL2BR Ret", BOTH_R1_BR_S1, Q_BR, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_TL2BR
	{ "L2R Ret", BOTH_R1__R_S1, Q_R, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_L2R
	{ "BL2TR Ret", BOTH_R1_TR_S1, Q_TR, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_BL2TR
	{ "BR2TL Ret", BOTH_R1_TL_S1, Q_TL, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_BR2TL
	{ "R2L Ret", BOTH_R1__L_S1, Q_L, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_R2L
	{ "TR2BL Ret", BOTH_R1_BL_S1, Q_BL, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_TR2BL
	{ "T2B Ret", BOTH_R1_B__S1, Q_B, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_T2B

	//Transitions
	{ "BR2R Trans", BOTH_T1_BR__R, Q_BR, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
	//# Fast arc bottom right to right
	{ "BR2TR Trans", BOTH_T1_BR_TR, Q_BR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
	//# Fast arc bottom right to top right		(use: BOTH_T1_TR_BR)
	{ "BR2T Trans", BOTH_T1_BR_T_, Q_BR, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
	//# Fast arc bottom right to top			(use: BOTH_T1_T__BR)
	{ "BR2TL Trans", BOTH_T1_BR_TL, Q_BR, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
	//# Fast weak spin bottom right to top left
	{ "BR2L Trans", BOTH_T1_BR__L, Q_BR, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
	//# Fast weak spin bottom right to left
	{ "BR2BL Trans", BOTH_T1_BR_BL, Q_BR, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
	//# Fast weak spin bottom right to bottom left
	{ "R2BR Trans", BOTH_T1__R_BR, Q_R, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
	//# Fast arc right to bottom right			(use: BOTH_T1_BR__R)
	{ "R2TR Trans", BOTH_T1__R_TR, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
	//# Fast arc right to top right
	{ "R2T Trans", BOTH_T1__R_T_, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
	//# Fast ar right to top				(use: BOTH_T1_T___R)
	{ "R2TL Trans", BOTH_T1__R_TL, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
	//# Fast arc right to top left
	{ "R2L Trans", BOTH_T1__R__L, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
	//# Fast weak spin right to left
	{ "R2BL Trans", BOTH_T1__R_BL, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
	//# Fast weak spin right to bottom left
	{ "TR2BR Trans", BOTH_T1_TR_BR, Q_TR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
	//# Fast arc top right to bottom right
	{ "TR2R Trans", BOTH_T1_TR__R, Q_TR, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
	//# Fast arc top right to right			(use: BOTH_T1__R_TR)
	{ "TR2T Trans", BOTH_T1_TR_T_, Q_TR, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
	//# Fast arc top right to top				(use: BOTH_T1_T__TR)
	{ "TR2TL Trans", BOTH_T1_TR_TL, Q_TR, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
	//# Fast arc top right to top left
	{ "TR2L Trans", BOTH_T1_TR__L, Q_TR, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
	//# Fast arc top right to left
	{ "TR2BL Trans", BOTH_T1_TR_BL, Q_TR, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
	//# Fast weak spin top right to bottom left
	{ "T2BR Trans", BOTH_T1_T__BR, Q_T, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
	//# Fast arc top to bottom right
	{ "T2R Trans", BOTH_T1_T___R, Q_T, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
	//# Fast arc top to right
	{ "T2TR Trans", BOTH_T1_T__TR, Q_T, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
	//# Fast arc top to top right
	{ "T2TL Trans", BOTH_T1_T__TL, Q_T, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
	//# Fast arc top to top left
	{ "T2L Trans", BOTH_T1_T___L, Q_T, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 }, //# Fast arc top to left
	{ "T2BL Trans", BOTH_T1_T__BL, Q_T, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
	//# Fast arc top to bottom left
	{ "TL2BR Trans", BOTH_T1_TL_BR, Q_TL, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
	//# Fast weak spin top left to bottom right
	{ "TL2R Trans", BOTH_T1_TL__R, Q_TL, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
	//# Fast arc top left to right			(use: BOTH_T1__R_TL)
	{ "TL2TR Trans", BOTH_T1_TL_TR, Q_TL, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
	//# Fast arc top left to top right			(use: BOTH_T1_TR_TL)
	{ "TL2T Trans", BOTH_T1_TL_T_, Q_TL, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
	//# Fast arc top left to top				(use: BOTH_T1_T__TL)
	{ "TL2L Trans", BOTH_T1_TL__L, Q_TL, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
	//# Fast arc top left to left				(use: BOTH_T1__L_TL)
	{ "TL2BL Trans", BOTH_T1_TL_BL, Q_TL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
	//# Fast arc top left to bottom left
	{ "L2BR Trans", BOTH_T1__L_BR, Q_L, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
	//# Fast weak spin left to bottom right
	{ "L2R Trans", BOTH_T1__L__R, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
	//# Fast weak spin left to right
	{ "L2TR Trans", BOTH_T1__L_TR, Q_L, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
	//# Fast arc left to top right			(use: BOTH_T1_TR__L)
	{ "L2T Trans", BOTH_T1__L_T_, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
	//# Fast arc left to top				(use: BOTH_T1_T___L)
	{ "L2TL Trans", BOTH_T1__L_TL, Q_L, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
	//# Fast arc left to top left
	{ "L2BL Trans", BOTH_T1__L_BL, Q_L, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
	//# Fast arc left to bottom left			(use: BOTH_T1_BL__L)
	{ "BL2BR Trans", BOTH_T1_BL_BR, Q_BL, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
	//# Fast weak spin bottom left to bottom right
	{ "BL2R Trans", BOTH_T1_BL__R, Q_BL, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
	//# Fast weak spin bottom left to right
	{ "BL2TR Trans", BOTH_T1_BL_TR, Q_BL, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
	//# Fast weak spin bottom left to top right
	{ "BL2T Trans", BOTH_T1_BL_T_, Q_BL, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
	//# Fast arc bottom left to top			(use: BOTH_T1_T__BL)
	{ "BL2TL Trans", BOTH_T1_BL_TL, Q_BL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
	//# Fast arc bottom left to top left		(use: BOTH_T1_TL_BL)
	{ "BL2L Trans", BOTH_T1_BL__L, Q_BL, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
	//# Fast arc bottom left to left

	//Bounces
	{ "Bounce BR", BOTH_B1_BR___, Q_BR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_T1_BR_TR, 150 },
	{ "Bounce R", BOTH_B1__R___, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_T1__R__L, 150 },
	{ "Bounce TR", BOTH_B1_TR___, Q_TR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_TR_TL, 150 },
	{ "Bounce T", BOTH_B1_T____, Q_T, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_T__BL, 150 },
	{ "Bounce TL", BOTH_B1_TL___, Q_TL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_T1_TL_TR, 150 },
	{ "Bounce L", BOTH_B1__L___, Q_L, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_T1__L__R, 150 },
	{ "Bounce BL", BOTH_B1_BL___, Q_BL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_T1_BL_TR, 150 },

	//Deflected attacks (like bounces, but slide off enemy saber, not straight back)
	{ "Deflect BR", BOTH_D1_BR___, Q_BR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_T1_BR_TR, 150 },
	{ "Deflect R", BOTH_D1__R___, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_T1__R__L, 150 },
	{ "Deflect TR", BOTH_D1_TR___, Q_TR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_TR_TL, 150 },
	{ "Deflect T", BOTH_B1_T____, Q_T, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_T__BL, 150 },
	{ "Deflect TL", BOTH_D1_TL___, Q_TL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_T1_TL_TR, 150 },
	{ "Deflect L", BOTH_D1__L___, Q_L, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_T1__L__R, 150 },
	{ "Deflect BL", BOTH_D1_BL___, Q_BL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_T1_BL_TR, 150 },
	{ "Deflect B", BOTH_D1_B____, Q_B, Q_B, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_T__BL, 150 },

	//Reflected attacks
	{ "Reflected BR", BOTH_V1_BR_S1, Q_BR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_BR
	{ "Reflected R", BOTH_V1__R_S1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1__R
	{ "Reflected TR", BOTH_V1_TR_S1, Q_TR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_TR
	{ "Reflected T", BOTH_V1_T__S1, Q_T, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_T_
	{ "Reflected TL", BOTH_V1_TL_S1, Q_TL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_TL
	{ "Reflected L", BOTH_V1__L_S1, Q_L, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1__L
	{ "Reflected BL", BOTH_V1_BL_S1, Q_BL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_BL
	{ "Reflected B", BOTH_V1_B__S1, Q_B, Q_B, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_B_

	// Broken parries
	{ "BParry Top", BOTH_H1_S1_T_, Q_T, Q_B, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_UP,
	{ "BParry UR", BOTH_H1_S1_TR, Q_TR, Q_BL, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_UR,
	{ "BParry UL", BOTH_H1_S1_TL, Q_TL, Q_BR, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_UL,
	{ "BParry LR", BOTH_H1_S1_BR, Q_BL, Q_TR, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LR,
	{ "BParry Bot", BOTH_H1_S1_B_, Q_B, Q_T, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LR
	{ "BParry LL", BOTH_H1_S1_BL, Q_BR, Q_TL, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LL

	// Knockaways
	{ "Knock Top", BOTH_K1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_T__BR, 150 }, // LS_PARRY_UP,
	{ "Knock UR", BOTH_K1_S1_TR, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_TR__R, 150 }, // LS_PARRY_UR,
	{ "Knock UL", BOTH_K1_S1_TL, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_T1_TL__L, 150 }, // LS_PARRY_UL,
	{ "Knock LR", BOTH_K1_S1_BR, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_T1_BL_TL, 150 }, // LS_PARRY_LR,
	{ "Knock LL", BOTH_K1_S1_BL, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_T1_BR_TR, 150 }, // LS_PARRY_LL

	// Parry
	{ "Parry Top", BOTH_P1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_UP,
	{ "Parry Front", BOTH_P1_S1_T1_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_FRONT,
	{ "Parry Walk", BOTH_PARRY_WALK, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_WALK,
	{ "Parry Walk_dual", BOTH_PARRY_WALK_DUAL, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 },
	// LS_PARRY_WALK_DUAL,
	{ "Parry Walk_staff", BOTH_PARRY_WALK_STAFF, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 },
	// LS_PARRY_WALK_STAFF,
	{ "Parry UR", BOTH_P1_S1_TR, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 }, // LS_PARRY_UR,
	{ "Parry UL", BOTH_P1_S1_TL, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 }, // LS_PARRY_UL,
	{ "Parry LR", BOTH_P1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_A_BR2TL, 150 }, // LS_PARRY_LR,
	{ "Parry LL", BOTH_P1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_A_BL2TR, 150 }, // LS_PARRY_LL

	// Reflecting a missile
	{ "Reflect Top", BOTH_P1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 300 }, // LS_REFLECT_UP,
	{ "Reflect Front", BOTH_P1_S1_T1_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 },
	// LS_REFLECT_FRONT,
	{ "Parry UR", BOTH_P1_S1_TR, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 }, // LS_PARRY_UR,
	{ "Parry UL", BOTH_P1_S1_TL, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 }, // LS_PARRY_UL,
	{ "Parry LR", BOTH_P1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_A_BR2TL, 150 }, // LS_PARRY_LR,
	{ "Parry LL", BOTH_P1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_A_BL2TR, 150 }, // LS_PARRY_LL

	{ "Reflect Attack_L", BOTH_BLOCKATTACK_LEFT, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 },
	// LS_REFLECT_ATTACK_LEFT
	{ "Reflect Attack_R", BOTH_BLOCKATTACK_RIGHT, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_REFLECT_ATTACK_RIGHT,
	{ "Reflect Attack_F", BOTH_P7_S7_T_, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_REFLECT_ATTACK_FRONT,

	{ "Block Full_R", BOTH_K1_S1_TR_ALT, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_BLOCK_FULL_RIGHT,
	{ "Block Full_L", BOTH_K1_S1_TL_ALT, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_BLOCK_FULL_LEFT,

	{ "Block Perfect_R", BOTH_K1_S1_TR_PB, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_PERFECTBLOCK_RIGHT,
	{ "Block Perfect_L", BOTH_K1_S1_TL_PB, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_PERFECTBLOCK_LEFT,

	{ "Knock Full_R", BOTH_K1_S1_TR_OLD, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_KNOCK_RIGHT,
	{ "Knock Full_L", BOTH_K1_S1_TL_OLD, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_KNOCK_LEFT,

	{ "JumpDashAtk", BOTH_FORCEJUMPDASH_ATTACK, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_JUMPDASH_ATTACK (the force jump dash's attack, as LS_LEAP_ATTACK)
};

saberMoveName_t transitionMove[Q_NUM_QUADS][Q_NUM_QUADS] =
{
	{
		LS_NONE, //Can't transition to same pos!
		LS_T1_BR__R, //40
		LS_T1_BR_TR,
		LS_T1_BR_T_,
		LS_T1_BR_TL,
		LS_T1_BR__L,
		LS_T1_BR_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1__R_BR, //46
		LS_NONE, //Can't transition to same pos!
		LS_T1__R_TR,
		LS_T1__R_T_,
		LS_T1__R_TL,
		LS_T1__R__L,
		LS_T1__R_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_TR_BR, //52
		LS_T1_TR__R,
		LS_NONE, //Can't transition to same pos!
		LS_T1_TR_T_,
		LS_T1_TR_TL,
		LS_T1_TR__L,
		LS_T1_TR_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_T__BR, //58
		LS_T1_T___R,
		LS_T1_T__TR,
		LS_NONE, //Can't transition to same pos!
		LS_T1_T__TL,
		LS_T1_T___L,
		LS_T1_T__BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_TL_BR, //64
		LS_T1_TL__R,
		LS_T1_TL_TR,
		LS_T1_TL_T_,
		LS_NONE, //Can't transition to same pos!
		LS_T1_TL__L,
		LS_T1_TL_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1__L_BR, //70
		LS_T1__L__R,
		LS_T1__L_TR,
		LS_T1__L_T_,
		LS_T1__L_TL,
		LS_NONE, //Can't transition to same pos!
		LS_T1__L_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_BL_BR, //76
		LS_T1_BL__R,
		LS_T1_BL_TR,
		LS_T1_BL_T_,
		LS_T1_BL_TL,
		LS_T1_BL__L,
		LS_NONE, //Can't transition to same pos!
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_BL_BR, //NOTE: there are no transitions from bottom, so re-use the bottom right transitions
		LS_T1_BR__R,
		LS_T1_BR_TR,
		LS_T1_BR_T_,
		LS_T1_BR_TL,
		LS_T1_BR__L,
		LS_T1_BR_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	}
};
#else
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
#endif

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

#ifdef SP_GAME
int PM_PowerLevelForSaberAnim(const playerState_t* ps, const int saberNum)
{
	int anim = ps->torsoAnim;
	const int anim_time_elapsed = PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
		static_cast<animNumber_t>(anim)) - ps->torsoAnimTimer;

	if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_D1_B____))
	{
		if (ps->saber[0].type == SABER_LANCE)
		{
			return FORCE_LEVEL_4;
		}
		if (ps->saber[0].type == SABER_TRIDENT)
		{
			return FORCE_LEVEL_3;
		}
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
		|| BG_InAnimRange(anim, BOTH_P7_S7_T_, BOTH_P7_S7_BR)
		|| BG_InAnimRange(anim, BOTH_SABERSTAFF_STANCE_ALT, BOTH_P7_S7_BR))
	{
		//parries
		switch (ps->saberAnimLevel)
		{
		case BOTH_K1_S1_TR_MD:
		case BOTH_K1_S1_TL_MD:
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
	case BOTH_A2_STABBACK1:
	case BOTH_A2_STABBACK1B:
	{
		if (ps->torsoAnimTimer < 450)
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
		if (ps->torsoAnimTimer < 500)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_CROUCHATTACKBACK1:
		if (ps->torsoAnimTimer < 800)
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
	case BOTH_K1_S1_TR_MD:
	case BOTH_K1_S1_TL_MD:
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
		if (ps->torsoAnimTimer < 400)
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
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_FORCELEAP_PALP:
	case BOTH_FORCELEAP2_T__B_:
	{
		if (ps->torsoAnimTimer < 400)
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
		if (ps->torsoAnimTimer <= 900)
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
		if (ps->torsoAnimTimer <= 1200)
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
		if (ps->torsoAnimTimer >= 1450
			&& anim_time_elapsed >= 400
			|| ps->torsoAnimTimer >= 400
			&& anim_time_elapsed >= 1100)
		{
			//pretty much sideways
			return FORCE_LEVEL_3;
		}
		return FORCE_LEVEL_0;
	case BOTH_JUMPATTACK7:
	{
		if (ps->torsoAnimTimer <= 1200)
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
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACKGRIEVOUS:
		if (anim_time_elapsed <= 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_SPINATTACK7:
	{
		if (ps->torsoAnimTimer <= 500)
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
		if (ps->torsoAnimTimer <= 900)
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
		if (ps->torsoAnimTimer <= 850)
		{
			//end of anim
			return FORCE_LEVEL_3;
		}
		break;
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_DUAL:
		if (ps->torsoAnimTimer <= 900)
		{
			//end of anim
			return FORCE_LEVEL_3;
		}
		break;
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_A6_SABERPROTECT:
	case BOTH_GRIEVOUS_PROTECT:
	{
		if (ps->torsoAnimTimer < 650)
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
		if (ps->torsoAnimTimer < 650)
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
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_YODA_SPECIAL:
	case BOTH_A1_SPECIAL:
	{
		if (ps->torsoAnimTimer < 600)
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
		if (ps->torsoAnimTimer < 300)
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
		if (ps->torsoAnimTimer < 700)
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
		if (ps->torsoAnimTimer < 700)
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
		if (ps->torsoAnimTimer < 700)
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
	case BOTH_GRAPPLE_FIRE:
	case BOTH_PULL_IMPALE_STAB:
		if (ps->torsoAnimTimer < 1000)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_PULL_IMPALE_SWING:
	{
		if (ps->torsoAnimTimer < 500) //750 )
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
		if (ps->torsoAnimTimer < 900)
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
		if (ps->torsoAnimTimer < 900)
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
		if (ps->torsoAnimTimer < 250)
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
		if (ps->torsoAnimTimer < 250)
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
		if (ps->torsoAnimTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_S_ST_S_SB_1_W:
		if (ps->torsoAnimTimer < 300)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	{
		if (ps->torsoAnimTimer < 700)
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
		if (ps->torsoAnimTimer < 150)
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
		if (ps->torsoAnimTimer < 950)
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
		if (saberNum != 0)
		{
			//only right hand saber does damage in this suber break
			return FORCE_LEVEL_0;
		}
		if (ps->torsoAnimTimer < 900)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 450)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_DL_S_T_SB_1_W:
		if (saberNum != 0)
		{
			//only right hand saber does damage in this suber break
			return FORCE_LEVEL_0;
		}
		if (ps->torsoAnimTimer < 250)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 150)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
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
		if (ps->torsoAnimTimer < 800)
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
		//FIXME: break up
		if (ps->torsoAnimTimer < 1000)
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
#else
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
#endif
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
#ifndef SP_GAME
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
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
#ifdef SP_GAME
	case BOTH_YODA_SPECIAL:
#endif
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
#ifndef SP_GAME
	case BOTH_YODA_SPECIAL:
#endif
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
#ifdef SP_GAME
		return static_cast<qboolean>(anim == saberMoveData[saberMove].animToUse);
#else
		return anim == saberMoveData[saberMove].animToUse;
#endif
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
#ifndef SP_GAME
	case LS_LEAP_ATTACK2:
#endif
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
#ifndef SP_GAME
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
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

#ifndef SP_GAME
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
#endif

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
#ifndef SP_GAME
qboolean PM_BounceAnim(int anim);
#endif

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

#ifdef SP_GAME
qboolean PM_SaberInKillAttack(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_A6_FB_MD9:
	case BOTH_A6_LR_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A2_STABBACK1:
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
#else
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
#endif
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
#ifdef SP_GAME
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_JUMPATTACK6:
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK7:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A6_SABERPROTECT_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A1_SPECIAL_YODA: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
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
#else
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
#endif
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
#ifndef SP_GAME
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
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
#ifdef SP_GAME
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_KICK_L:
#else
	case BOTH_A7_KICK_L:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_L:
#endif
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
#ifndef SP_GAME
	case BOTH_YODA_SPECIAL:
#endif
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
#ifdef SP_GAME
	case BOTH_YODA_SPECIAL:
#endif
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
#ifdef SP_GAME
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
#endif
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
#ifndef SP_GAME
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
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
#ifndef SP_GAME
	case LS_LEAP_ATTACK2:
#endif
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
#ifndef SP_GAME
	case LS_KICK_SWEEP:
#endif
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

#ifdef SP_GAME
static qboolean PM_SaberInAttackback(const int move)
{
	if (!in_camera && (move == LS_A_BACK || move == LS_A_BACK_CR || move == LS_A_BACKSTAB))
	{
		return qtrue;
	}
	return qfalse;
}
#endif

qboolean PM_SaberInTransition(const int move)
{
	if (move >= LS_T1_BR__R && move <= LS_T1_BL__L)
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

#ifdef SP_GAME
qboolean PM_SaberInBounce(const int move)
{
	if (move >= LS_B1_BR && move <= LS_B1_BL)
	{
		return qtrue;
	}
	if (move >= LS_D1_BR && move <= LS_D1_BL)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInBrokenParry(const int move)
{
	if (move == 139 || move == 133)
	{
		return qfalse;
	}
	if (move >= LS_V1_BR && move <= LS_V1_B_)
	{
		return qtrue;
	}
	if (move >= LS_H1_T_ && move <= LS_H1_BL)
	{
		return qtrue;
	}
	return qfalse;
}
#endif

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

qboolean PM_SaberInbackblock(const int move)
{
	switch (move)
	{
#ifdef SP_GAME
	case BOTH_P7_S1_B_:
	case BOTH_P6_S1_B_:
	case BOTH_P1_S1_B_:
#else
	case BOTH_P6_S1_B1__MD9:
	case BOTH_P7_S1_B1_:
	case BOTH_P6_S1_B1_:
	case BOTH_P1_S1_B1_:
#endif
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
#ifdef SP_GAME
	case BOTH_BLOCK_BACK_HOLD_L_MD9:
	case BOTH_BLOCK_BACK_HOLD_R_MD9:
#else
	case BOTH_P6_S1_B1__MD9:
#endif
	case BOTH_P1_S1_T_:
	case BOTH_P1_S1_T1_:
	case BOTH_P1_S1_BL:
	case BOTH_P1_S1_BR:
	case BOTH_P1_S1_TL:
	case BOTH_P1_S1_TR:
	case BOTH_P1_S1_B_:
#ifndef SP_GAME
	case BOTH_P1_S1_B1_:
#endif

	case BOTH_P6_S6_T_:
	case BOTH_P6_S6_BL:
	case BOTH_P6_S6_BR:
	case BOTH_P6_S6_TL:
	case BOTH_P6_S6_TR:
	case BOTH_P6_S1_B_:
#ifndef SP_GAME
	case BOTH_P6_S1_B1_:
#endif

	case BOTH_P7_S7_T_:
	case BOTH_P7_S7_BL:
	case BOTH_P7_S7_BR:
	case BOTH_P7_S7_TL:
	case BOTH_P7_S7_TR:
	case BOTH_P7_S1_B_:

#ifdef SP_GAME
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
#else
	case BOTH_P7_S1_B1_:
#endif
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
#ifndef SP_GAME
	case LS_LEAP_ATTACK2:
#endif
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
#ifndef SP_GAME
	case LS_KICK_SWEEP:
#endif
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

#ifdef SP_GAME
qboolean WP_SaberAttacking(const gentity_t* self)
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
#endif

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
#ifdef SP_GAME
	case LS_HILT_BASH:
	case LS_SMACK_R:
	case LS_SMACK_L:
#else
	case LS_KICK_SWEEP:
#endif
	case LS_KICK_F_AIR:
	case LS_KICK_F_AIR2:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
#ifndef SP_GAME
	case LS_HILT_BASH:
	case LS_SMACK_R:
	case LS_SMACK_L:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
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
#ifndef SP_GAME
		case BOTH_FORCELONGLEAP_ATTACK2:
#endif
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
#ifndef SP_GAME
		case LS_LEAP_ATTACK2:
#endif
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
#ifndef SP_GAME
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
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

#ifdef SP_GAME
saberMoveName_t PM_BrokenParryForParry(const int move)
{
#else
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
#endif
	switch (move)
	{
	case LS_REFLECT_ATTACK_FRONT:
	case LS_PARRY_FRONT:
	case LS_PARRY_WALK:
	case LS_PARRY_WALK_DUAL:
	case LS_PARRY_WALK_STAFF:
	case LS_PARRY_UP:
#ifdef SP_GAME
	{
		if (Q_irand(0, 1))
		{
			return LS_H1_B_;
		}
		return LS_H1_T_;
	}
	case LS_PARRY_UR:
		return LS_H1_TR;
	case LS_PARRY_UL:
		return LS_H1_TL;
	case LS_PARRY_LR:
		return LS_H1_BR;
	case LS_PARRY_LL:
		return LS_H1_BL;
	case LS_READY:
		return LS_H1_B_;
	default:;
	}
	return LS_NONE;
#else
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
#endif
}

/////////////////////////////////////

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

//////////////////////////////////////////////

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

#ifdef SP_GAME
int G_KnockawayForParry(const int move)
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
		return LS_K1_TR; //push up, slightly to right
	case LS_REFLECT_ATTACK_LEFT:
	case LS_PARRY_UL:
		return LS_K1_TL; //push up and to left
	case LS_PARRY_LR:
		return LS_K1_BR; //push down and to left
	case LS_PARRY_LL:
		return LS_K1_BL; //push down and to right
	}
}
#endif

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

#ifdef SP_GAME
saberMoveName_t PM_AttackMoveForQuad(const int quad)
{
	switch (quad)
	{
	case Q_B:
	case Q_BR:
		return LS_A_BR2TL;
	case Q_R:
		return LS_A_R2L;
	case Q_TR:
		return LS_A_TR2BL;
	case Q_T:
		return LS_A_T2B;
	case Q_TL:
		return LS_A_TL2BR;
	case Q_L:
		return LS_A_L2R;
	case Q_BL:
		return LS_A_BL2TR;
	default:;
	}
	return LS_NONE;
}

int saber_moveTransitionAngle[Q_NUM_QUADS][Q_NUM_QUADS] =
{
	{
		0, //Q_BR,Q_BR,
		45, //Q_BR,Q_R,
		90, //Q_BR,Q_TR,
		135, //Q_BR,Q_T,
		180, //Q_BR,Q_TL,
		215, //Q_BR,Q_L,
		270, //Q_BR,Q_BL,
		45, //Q_BR,Q_B,
	},
	{
		45, //Q_R,Q_BR,
		0, //Q_R,Q_R,
		45, //Q_R,Q_TR,
		90, //Q_R,Q_T,
		135, //Q_R,Q_TL,
		180, //Q_R,Q_L,
		215, //Q_R,Q_BL,
		90, //Q_R,Q_B,
	},
	{
		90, //Q_TR,Q_BR,
		45, //Q_TR,Q_R,
		0, //Q_TR,Q_TR,
		45, //Q_TR,Q_T,
		90, //Q_TR,Q_TL,
		135, //Q_TR,Q_L,
		180, //Q_TR,Q_BL,
		135, //Q_TR,Q_B,
	},
	{
		135, //Q_T,Q_BR,
		90, //Q_T,Q_R,
		45, //Q_T,Q_TR,
		0, //Q_T,Q_T,
		45, //Q_T,Q_TL,
		90, //Q_T,Q_L,
		135, //Q_T,Q_BL,
		180, //Q_T,Q_B,
	},
	{
		180, //Q_TL,Q_BR,
		135, //Q_TL,Q_R,
		90, //Q_TL,Q_TR,
		45, //Q_TL,Q_T,
		0, //Q_TL,Q_TL,
		45, //Q_TL,Q_L,
		90, //Q_TL,Q_BL,
		135, //Q_TL,Q_B,
	},
	{
		215, //Q_L,Q_BR,
		180, //Q_L,Q_R,
		135, //Q_L,Q_TR,
		90, //Q_L,Q_T,
		45, //Q_L,Q_TL,
		0, //Q_L,Q_L,
		45, //Q_L,Q_BL,
		90, //Q_L,Q_B,
	},
	{
		270, //Q_BL,Q_BR,
		215, //Q_BL,Q_R,
		180, //Q_BL,Q_TR,
		135, //Q_BL,Q_T,
		90, //Q_BL,Q_TL,
		45, //Q_BL,Q_L,
		0, //Q_BL,Q_BL,
		45, //Q_BL,Q_B,
	},
	{
		45, //Q_B,Q_BR,
		90, //Q_B,Q_R,
		135, //Q_B,Q_TR,
		180, //Q_B,Q_T,
		135, //Q_B,Q_TL,
		90, //Q_B,Q_L,
		45, //Q_B,Q_BL,
		0 //Q_B,Q_B,
	}
};

static int PM_SaberAttackChainAngle(const int move1, const int move2)
{
	if (move1 == -1 || move2 == -1)
	{
		return -1;
	}
	return saber_moveTransitionAngle[saberMoveData[move1].endQuad][saberMoveData[move2].startQuad];
}

qboolean PM_SaberKataDone(const int curmove = LS_NONE, const int newmove = LS_NONE)
{
	if (pm->ps->forceRageRecoveryTime > level.time)
	{
		//rage recovery, only 1 swing at a time (tired)
		if (pm->ps->saberAttackChainCount > MISHAPLEVEL_NONE)
		{
			//swung once
			return qtrue;
		}
		//allow one attack
		return qfalse;
	}
	else if (pm->ps->forcePowersActive & 1 << FP_RAGE)
	{
		//infinite chaining when raged
		return qfalse;
	}
	else if (pm->ps->saber[0].maxChain == -1)
	{
		return qfalse;
	}
	else if (pm->ps->saber[0].maxChain != 0)
	{
		if (pm->ps->saberAttackChainCount >= pm->ps->saber[0].maxChain)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (pm->ps->saberAnimLevel == SS_DESANN || pm->ps->saberAnimLevel == SS_BLASTER || pm->ps->saberAnimLevel == SS_TAVION) // SS_BLASTER (2026-10-14)
	{
		//desann and tavion can link up as many attacks as they want
		return qfalse;
	}
	if (pm->ps->saberAnimLevel == SS_STAFF)
	{
		return qfalse;
	}
	else if (pm->ps->saberAnimLevel == SS_DUAL)
	{
		return qfalse;
	}
	else if (pm->ps->saberAnimLevel == FORCE_LEVEL_3)
	{
		if (curmove == LS_NONE || newmove == LS_NONE)
		{
			if (pm->ps->saberAnimLevel >= FORCE_LEVEL_3 && pm->ps->saberAttackChainCount > Q_irand(MISHAPLEVEL_NONE, MISHAPLEVEL_MIN))
			{
				return qtrue;
			}
		}
		else if (pm->ps->saberAttackChainCount > Q_irand(MISHAPLEVEL_TWO, MISHAPLEVEL_THREE))
		{
			return qtrue;
		}
		else if (pm->ps->saberAttackChainCount > MISHAPLEVEL_NONE)
		{
			const int chain_angle = PM_SaberAttackChainAngle(curmove, newmove);
			if (chain_angle < 135 || chain_angle > 215)
			{
				//if trying to chain to a move that doesn't continue the momentum
				return qtrue;
			}
			if (chain_angle == 180)
			{
				//continues the momentum perfectly, allow it to chain 66% of the time
				if (pm->ps->saberAttackChainCount > MISHAPLEVEL_MIN)
				{
					return qtrue;
				}
			}
			else
			{
				//would continue the movement somewhat, 50% chance of continuing
				if (pm->ps->saberAttackChainCount > MISHAPLEVEL_TWO)
				{
					return qtrue;
				}
			}
		}
	}
	else
	{
		if (newmove == LS_A_TL2BR ||
			newmove == LS_A_L2R ||
			newmove == LS_A_BL2TR ||
			newmove == LS_A_BR2TL ||
			newmove == LS_A_R2L ||
			newmove == LS_A_TR2BL)
		{ //lower chaining tolerance for spinning saber anims
			int chainTolerance = 0;

			if (pm->ps->saberAnimLevel == FORCE_LEVEL_1)
			{
				chainTolerance = 5;
			}
			else
			{
				chainTolerance = 3;
			}

			if (pm->ps->saberAttackChainCount >= chainTolerance && Q_irand(MISHAPLEVEL_MIN, pm->ps->saberAttackChainCount) > chainTolerance)
			{
				return qtrue;
			}
		}
		if ((pm->ps->saberAnimLevel == FORCE_LEVEL_2 || pm->ps->saberAnimLevel == SS_DUAL)
			&& pm->ps->saberAttackChainCount > Q_irand(MISHAPLEVEL_TWO, MISHAPLEVEL_LIGHT))
		{
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean PM_CheckEnemyInBack(const float backCheckDist)
{
	if (!pm->gent || !pm->gent->client)
	{
		return qfalse;
	}
	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& !g_saberAutoAim->integer && pm->cmd.forwardmove >= 0)
	{
		//don't auto-backstab
		return qfalse;
	}
	if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
	{
		//only when on ground
		return qfalse;
	}
	trace_t trace;
	vec3_t end = {}, fwd = {};
	const vec3_t fwdAngles = { 0, pm->ps->viewangles[YAW], 0 };

	AngleVectors(fwdAngles, fwd, nullptr, nullptr);
	VectorMA(pm->ps->origin, -backCheckDist, fwd, end);

	pm->trace(&trace, pm->ps->origin, vec3_origin, vec3_origin, end, pm->ps->clientNum, CONTENTS_SOLID | CONTENTS_BODY,
		static_cast<EG2_Collision>(0), 0);
	if (trace.fraction < 1.0f && trace.entityNum < ENTITYNUM_WORLD)
	{
		gentity_t* traceEnt = &g_entities[trace.entityNum];
		if (traceEnt
			&& traceEnt->health > 0
			&& traceEnt->client
			&& traceEnt->client->playerTeam == pm->gent->client->enemyTeam
			&& traceEnt->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
			{
				//player
				if (pm->gent)
				{
					//set player enemy to traceEnt so he auto-aims at him
					pm->gent->enemy = traceEnt;
				}
			}
			return qtrue;
		}
	}
	return qfalse;
}

static saberMoveName_t PM_PickBackStab()
{
	if (!pm->gent || !pm->gent->client)
	{
		return LS_READY;
	}
	if (pm->ps->dualSabers
		&& pm->ps->saber[1].Active())
	{
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			return LS_A_BACK_CR;
		}
		return LS_A_BACK;
	}
	if (pm->gent->client->ps.saberAnimLevel == SS_TAVION)
	{
		if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
			|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND) //saber backhand
		{
			return LS_A_BACKSTAB_B;
		}
		return LS_A_BACKSTAB;
	}
	if ((pm->gent->client->ps.saberAnimLevel == SS_DESANN || pm->gent->client->ps.saberAnimLevel == SS_BLASTER)) // SS_BLASTER (2026-10-14)
	{
		if (pm->ps->saberMove == LS_READY || !Q_irand(0, 3))
		{
			if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND
				|| pm->ps->saber[0].type == SABER_STAFF_MAUL) //saber backhand
			{
				return LS_A_BACKSTAB_B;
			}
			return LS_A_BACKSTAB;
		}
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			return LS_A_BACK_CR;
		}
		return LS_A_BACK;
	}
	if (pm->ps->saberAnimLevel == FORCE_LEVEL_2
		|| pm->ps->saberAnimLevel == SS_DUAL)
	{
		//using medium attacks or dual sabers
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			return LS_A_BACK_CR;
		}
		return LS_A_BACK;
	}
	if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
		|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND
		|| pm->ps->saber[0].type == SABER_STAFF_MAUL) //saber backhand
	{
		return LS_A_BACKSTAB_B;
	}
	return LS_A_BACKSTAB;
}

extern qboolean Jedi_StabDownWanted(gentity_t* self); // AI_Jedi.cpp, item 367

static saberMoveName_t PM_CheckStabDown()
{
	if (!pm->gent || !pm->gent->enemy || !pm->gent->enemy->client)
	{
		return LS_NONE;
	}
	if (pm->ps->saber[0].saberFlags & SFL_NO_STABDOWN)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers
		&& pm->ps->saber[1].saberFlags & SFL_NO_STABDOWN)
	{
		return LS_NONE;
	}
	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
	{
		//player
		if (G_TryingKataAttack(&pm->cmd))
		{
			//want to try a special
			return LS_NONE;
		}
	}
	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		//player
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE) //in air
		{
			//sorry must be on ground (or have just jumped)
			if (level.time - pm->ps->lastOnGround <= 50 && pm->ps->pm_flags & PMF_JUMPING)
			{
				//just jumped, it's okay
			}
			else
			{
				return LS_NONE;
			}
		}
		pm->ps->velocity[2] = 0;
		pm->cmd.upmove = 0;
	}
	else if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		//NPC
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE) //in air
		{
			//sorry must be on ground (or have just jumped)
			if (level.time - pm->ps->lastOnGround <= 250 && pm->ps->pm_flags & PMF_JUMPING)
			{
				//just jumped, it's okay
			}
			else
			{
				return LS_NONE;
			}
		}
		if (!pm->gent->NPC)
		{
			//wtf???
			return LS_NONE;
		}
		if (!Jedi_StabDownWanted(pm->gent) // the AI went in for the stab on purpose (g_saberAIStabDown, item 367)
			&& Q_irand(0, RANK_CAPTAIN) > pm->gent->NPC->rank)
		{
			//lower ranks do this less often
			return LS_NONE;
		}
	}
	vec3_t enemy_dir = {}, face_fwd = {};
	const vec3_t facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
	AngleVectors(facing_angles, face_fwd, nullptr, nullptr);
	VectorSubtract(pm->gent->enemy->currentOrigin, pm->ps->origin, enemy_dir);
	const float enemy_z_diff = enemy_dir[2];
	enemy_dir[2] = 0;
	const float enemy_h_dist = VectorNormalize(enemy_dir) - (pm->gent->maxs[0] + pm->gent->enemy->maxs[0]);
	const float dot = DotProduct(enemy_dir, face_fwd);

	if (dot > 0.65f
		&& enemy_h_dist <= 164 //was 112
		&& PM_InKnockDownOnGround(&pm->gent->enemy->client->ps) //still on ground
		&& !PM_InGetUpNoRoll(&pm->gent->enemy->client->ps) //not getting up yet
		&& enemy_z_diff <= 20)
	{
		//guy is on the ground below me, do a top-down attack
		if (pm->gent->enemy->s.number >= MAX_CLIENTS
			|| !G_ControlledByPlayer(pm->gent->enemy))
		{
			//don't get up while I'm doing this
			//stop them from trying to get up for at least another 3 seconds
			TIMER_Set(pm->gent->enemy, "noGetUpStraight", 3000);
		}
		//pick the right anim
		if (pm->ps->saberAnimLevel == SS_DUAL
			|| pm->ps->dualSabers && pm->ps->saber[1].Active())
		{
			return LS_STABDOWN_DUAL;
		}
		if (pm->ps->saberAnimLevel == SS_STAFF)
		{
			if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
				|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND) //saber backhand
			{
				return LS_STABDOWN_BACKHAND;
			}
			return LS_STABDOWN_STAFF;
		}
		return LS_STABDOWN;
	}
	return LS_NONE;
}

extern saberMoveName_t PM_NPCSaberAttackFromQuad(int quad);

saberMoveName_t PM_AttackForEnemyPos(const qboolean allow_fb, const qboolean allow_stab_down)
{
	saberMoveName_t auto_move = LS_INVALID;

	if (!pm->gent->enemy)
	{
		return LS_NONE;
	}

	vec3_t enemy_org = {}, enemy_dir = {}, face_fwd = {}, face_right = {}, face_up = {};
	const vec3_t facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
	AngleVectors(facing_angles, face_fwd, face_right, face_up);
	//FIXME: predict enemy position?
	if (pm->gent->enemy->client)
	{
		//VectorCopy( pm->gent->enemy->currentOrigin, enemy_org );
		//HMM... using this will adjust for bbox size, so let's do that...
		vec3_t size = {};
		VectorSubtract(pm->gent->enemy->absmax, pm->gent->enemy->absmin, size);
		VectorMA(pm->gent->enemy->absmin, 0.5, size, enemy_org);

		VectorSubtract(pm->gent->enemy->client->renderInfo.eyePoint, pm->ps->origin, enemy_dir);
	}
	else
	{
		if (pm->gent->enemy->bmodel && VectorCompare(vec3_origin, pm->gent->enemy->currentOrigin))
		{
			//a brush model without an origin brush
			vec3_t size = {};
			VectorSubtract(pm->gent->enemy->absmax, pm->gent->enemy->absmin, size);
			VectorMA(pm->gent->enemy->absmin, 0.5, size, enemy_org);
		}
		else
		{
			VectorCopy(pm->gent->enemy->currentOrigin, enemy_org);
		}
		VectorSubtract(enemy_org, pm->ps->origin, enemy_dir);
	}
	const float enemy_z_diff = enemy_dir[2];
	const float enemy_dist = VectorNormalize(enemy_dir);
	const float dot = DotProduct(enemy_dir, face_fwd);
	if (dot > 0)
	{
		//enemy is in front
		if (allow_stab_down)
		{
			//okay to try this
			const saberMoveName_t stab_down_move = PM_CheckStabDown();
			if (stab_down_move != LS_NONE)
			{
				return stab_down_move;
			}
		}
		if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
			&& dot > 0.65f
			&& enemy_dist <= 64 && pm->gent->enemy->client
			&& (enemy_z_diff <= 20 || PM_InKnockDownOnGround(&pm->gent->enemy->client->ps) || PM_CrouchAnim(
				pm->gent->enemy->client->ps.legsAnim)))
		{
			//swing down at them
			return LS_A_T2B;
		}
		if (allow_fb)
		{
			//directly in front anim allowed
			if (!(pm->ps->saber[0].saberFlags & SFL_NO_BACK_ATTACK)
				&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_BACK_ATTACK)))
			{
				//okay to do backstabs with this saber
				if (enemy_dist > 200 || pm->gent->enemy->health <= 0)
				{
					//hmm, look in back for an enemy
					if (pm->ps->clientNum && !PM_ControlledByPlayer())
					{
						//player should never do this automatically
						if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
						{
							//only when on ground
							if (pm->gent && pm->gent->client && pm->gent->NPC && pm->gent->NPC->rank >= RANK_LT_JG &&
								Q_irand(0, pm->gent->NPC->rank) > RANK_ENSIGN)
							{
								//only fencers and higher can do this, higher rank does it more
								if (PM_CheckEnemyInBack(100))
								{
									return PM_PickBackStab();
								}
							}
						}
					}
				}
			}
			//this is the default only if they're *right* in front...
			if (pm->ps->clientNum && !PM_ControlledByPlayer()
				|| (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
				BG_AllowThirdPersonSpecialMove(pm->ps) && !cg.zoomMode)
			{
				//NPC or player not in 1st person
				if (PM_CheckFlipOverAttackMove(qtrue))
				{
					//enemy must be close and in front
					return PM_SaberFlipOverAttackMove();
				}
			}
			if (PM_CheckLungeAttackMove())
			{
				//NPC
				auto_move = PM_SaberLungeAttackMove(qtrue);
			}
			else
			{
				auto_move = LS_A_T2B;
			}
		}
		else
		{
			//pick a random one
			if (Q_irand(0, 1))
			{
				auto_move = LS_A_TR2BL;
			}
			else
			{
				auto_move = LS_A_TL2BR;
			}
		}
		const float dot_r = DotProduct(enemy_dir, face_right);
		if (dot_r > 0.35)
		{
			//enemy is to far right
			auto_move = LS_A_L2R;
		}
		else if (dot_r < -0.35)
		{
			//far left
			auto_move = LS_A_R2L;
		}
		else if (dot_r > 0.15)
		{
			//enemy is to near right
			auto_move = LS_A_TR2BL;
		}
		else if (dot_r < -0.15)
		{
			//near left
			auto_move = LS_A_TL2BR;
		}
		if (DotProduct(enemy_dir, face_up) > 0.5)
		{
			//enemy is above me
			if (auto_move == LS_A_TR2BL)
			{
				auto_move = LS_A_BL2TR;
			}
			else if (auto_move == LS_A_TL2BR)
			{
				auto_move = LS_A_BR2TL;
			}
		}
	}
	else if (allow_fb)
	{
		//back attack allowed
		if (!(pm->ps->saber[0].saberFlags & SFL_NO_BACK_ATTACK)
			&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_BACK_ATTACK)))
		{
			//okay to do backstabs with this saber
			if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
			{
				//only when on ground
				if (!pm->gent->enemy->client || pm->gent->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//enemy not a client or is a client and on ground
					if (dot < -0.75f
						&& enemy_dist < 128
						&& (pm->ps->saberAnimLevel == SS_FAST || pm->ps->saberAnimLevel == SS_STAFF || pm->gent->client
							&& (pm->gent->client->NPC_class == CLASS_TAVION || pm->gent->client->NPC_class ==
								CLASS_ALORA) && Q_irand(0, 2)))
					{
						//fast back-stab
						if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
						{
							//can't do it while ducked?
							if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() || pm->gent->NPC && pm->
								gent->NPC->rank >= RANK_LT_JG)
							{
								//only fencers and above can do this
								if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
									|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND) //saber backhand
								{
									auto_move = LS_A_BACKSTAB_B;
								}
								else
								{
									auto_move = LS_A_BACKSTAB;
								}
							}
						}
					}
					else if (pm->ps->saberAnimLevel != SS_FAST
						&& pm->ps->saberAnimLevel != SS_STAFF)
					{
						//higher level back spin-attacks
						if (pm->ps->clientNum && !PM_ControlledByPlayer() || (pm->ps->clientNum < MAX_CLIENTS ||
							PM_ControlledByPlayer()) && BG_AllowThirdPersonSpecialMove(pm->ps) && !cg.zoomMode)
						{
							if (pm->ps->pm_flags & PMF_DUCKED || pm->cmd.upmove < 0)
							{
								auto_move = LS_A_BACK_CR;
							}
							else
							{
								auto_move = LS_A_BACK;
							}
						}
					}
				}
			}
		}
	}
	return auto_move;
}

qboolean PM_InSecondaryStyle()
{
	if (pm->ps->saber[0].numBlades > 1
		&& pm->ps->saber[0].singleBladeStyle
		&& pm->ps->saber[0].stylesForbidden & 1 << pm->ps->saber[0].singleBladeStyle
		&& pm->ps->saberAnimLevel == pm->ps->saber[0].singleBladeStyle)
	{
		return qtrue;
	}

	if (pm->ps->dualSabers
		&& !pm->ps->saber[1].Active()) //pm->ps->saberAnimLevel != SS_DUAL )
	{
		return qtrue;
	}
	return qfalse;
}

saberMoveName_t PM_SaberLungeAttackMove(const qboolean fallback_to_normal_lunge)
{
	vec3_t fwdAngles = {}, jumpFwd = {};

	if (in_camera)
	{
		return LS_NONE; // don't do this in camera mode
	}

	WP_ForcePowerDrain(pm->gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);

	//see if we have an overridden (or cancelled) lunge move
	if (pm->ps->saber[0].lungeAtkMove != LS_INVALID)
	{
		if (pm->ps->saber[0].lungeAtkMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].lungeAtkMove);
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].lungeAtkMove != LS_INVALID)
		{
			if (pm->ps->saber[1].lungeAtkMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].lungeAtkMove);
			}
		}
	}
	//no overrides, cancelled?
	if (pm->ps->saber[0].lungeAtkMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].lungeAtkMove == LS_NONE)
		{
			return LS_NONE;
		}
	}
	//do normal checks
	if (pm->gent->client->NPC_class == CLASS_ALORA && !Q_irand(0, 3))
	{
		//alora NPC
		return LS_SPINATTACK_ALORA;
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[0].type == SABER_DUAL_GRIE)
		{
			return LS_GRIEVOUS_SPECIAL;
		}
		if (pm->ps->saber[0].type == SABER_DUAL_GRIE4)
		{
			return LS_SPINATTACK_GRIEV;
		}
		return LS_SPINATTACK_DUAL;
	}
	switch (pm->ps->saberAnimLevel)
	{
	case SS_DUAL:
	{
		if (pm->ps->saber[0].type == SABER_DUAL_GRIE)
		{
			return LS_GRIEVOUS_SPECIAL;
		}
		if (pm->ps->saber[0].type == SABER_DUAL_GRIE4)
		{
			return LS_SPINATTACK_GRIEV;
		}
		return LS_SPINATTACK_DUAL;
	}
	case SS_STAFF:
		return LS_SPINATTACK;
		break;
	case SS_TAVION:
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, nullptr, nullptr);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 50;
		PM_AddEvent(EV_JUMP);

		if (pm->ps->forcePower < BLOCKPOINTS_KNOCKAWAY)
		{
			return LS_A_LUNGE;
		}
		else
		{
			return LS_PULL_ATTACK_STAB;
		}
		break;
	case SS_FAST:
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, nullptr, nullptr);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 50;
		PM_AddEvent(EV_JUMP);
		return LS_A_LUNGE;
		break;
	case SS_STRONG:
	case SS_DESANN:
		if (fallback_to_normal_lunge)
		{
			VectorCopy(pm->ps->viewangles, fwdAngles);
			fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
			//do the lunge
			AngleVectors(fwdAngles, jumpFwd, nullptr, nullptr);
			VectorScale(jumpFwd, 150, pm->ps->velocity);
			pm->ps->velocity[2] = 50;
			PM_AddEvent(EV_JUMP);
			if (pm->ps->saber[0].type == SABER_SINGLE_YODA || pm->ps->saber[0].type == SABER_SINGLE_PALP)
			{
				return LS_A_JUMP_PALP_;
			}
			return LS_A_JUMP_T__B_;
		}
		break;
	case SS_BLASTER:
		return LS_SPINATTACK;
		break;
	default: //normal lunge
		if (fallback_to_normal_lunge)
		{
			VectorCopy(pm->ps->viewangles, fwdAngles);
			fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
			//do the lunge
			AngleVectors(fwdAngles, jumpFwd, nullptr, nullptr);
			VectorScale(jumpFwd, 150, pm->ps->velocity);
			pm->ps->velocity[2] = 50;
			PM_AddEvent(EV_JUMP);
			return LS_A_LUNGE;
		}
		break;
	}
	return LS_NONE;
}

qboolean PM_CheckLungeAttackMove()
{
	if (in_camera)
	{
		return qfalse; // don't do this in camera mode
	}
	//check to see if it's cancelled?
	if (pm->ps->saber[0].lungeAtkMove == LS_NONE)
	{
		if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].lungeAtkMove == LS_NONE
				|| pm->ps->saber[1].lungeAtkMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].lungeAtkMove == LS_NONE)
		{
			if (pm->ps->saber[0].lungeAtkMove == LS_NONE
				|| pm->ps->saber[0].lungeAtkMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks
	if (pm->ps->saberAnimLevel == SS_FAST //fast
		|| pm->ps->saberAnimLevel == SS_MEDIUM
		|| pm->ps->saberAnimLevel == SS_STRONG
		|| pm->ps->saberAnimLevel == SS_DUAL //dual
		|| pm->ps->saberAnimLevel == SS_STAFF //staff
		|| pm->ps->saberAnimLevel == SS_DESANN
		|| pm->ps->saberAnimLevel == SS_BLASTER // SS_BLASTER (2026-10-14)
		|| pm->ps->saberAnimLevel == SS_TAVION
		|| pm->ps->dualSabers)
	{
		//alt+back+attack using fast, dual or staff attacks
		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			//NPC
			if (pm->cmd.upmove < 0 || pm->ps->pm_flags & PMF_DUCKED)
			{
				//ducking
				if (pm->ps->legsAnim == BOTH_STAND2
					|| (pm->ps->legsAnim == BOTH_SABERFAST_STANCE || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_GRIEV || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_LUKE || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MACE || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_VADER || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_YODA)
					|| (pm->ps->legsAnim == BOTH_SABERSLOW_STANCE || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_LUKE || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_VADER)
					|| (pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_BDROID || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_MAUL)
					|| pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_IDLE
					|| (pm->ps->legsAnim == BOTH_SABERDUAL_STANCE || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_MAUL)
					|| pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_GRIEVOUS
					|| pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_IDLE
					|| (pm->ps->legsAnim == BOTH_SABERTAVION_STANCE || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MACE || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_VADER)
					|| (pm->ps->legsAnim == BOTH_SABERDESANN_STANCE || pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_MACE)
					|| pm->ps->legsAnim == BOTH_SABERSTANCE_STANCE
					|| (pm->ps->legsAnim == BOTH_SABERYODA_STANCE)
					|| pm->ps->legsAnim == BOTH_SABERBACKHAND_STANCE
					|| pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_ALT
					|| pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_ALT
					|| pm->ps->legsAnim == BOTH_SABERSTANCE_STANCE_ALT
					|| pm->ps->legsAnim == BOTH_SABEROBI_STANCE
					|| pm->ps->legsAnim == BOTH_SABEREADY_STANCE
					|| pm->ps->legsAnim == BOTH_SABER_REY_STANCE
					|| level.time - pm->ps->lastStationary <= 500)
				{
					//standing or just stopped standing
					if (pm->gent
						&& pm->gent->NPC //NPC
						&& pm->gent->NPC->rank >= RANK_LT_JG //high rank
						&& (pm->gent->NPC->rank == RANK_LT_JG || Q_irand(-3, pm->gent->NPC->rank) >= RANK_LT_JG)
						&& !Q_irand(0, 3 - g_spskill->integer))
					{
						//only fencer and higher can do this
						if ((pm->ps->saberAnimLevel == SS_DESANN || pm->ps->saberAnimLevel == SS_BLASTER)) // SS_BLASTER (2026-10-14)
						{
							if (!Q_irand(0, 4))
							{
								return qtrue;
							}
						}
						else
						{
							return qtrue;
						}
					}
				}
			}
		}
		else
		{
			//player
			if (G_TryingLungeAttack(pm->gent, &pm->cmd)
				&& PM_Can_Do_Kill_Move())
				//have enough force power to pull it off
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}

saberMoveName_t PM_SaberJumpForwardAttackMove()
{
	//see if we have an overridden (or cancelled) kata move
	if (pm->ps->saber[0].jumpAtkFwdMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkFwdMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkFwdMove);
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove != LS_INVALID)
		{
			if (pm->ps->saber[1].jumpAtkFwdMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkFwdMove);
			}
		}
	}
	//no overrides, cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
		{
			return LS_NONE;
		}
	}

	if (!PM_Can_Do_Kill_Move())
	{
		return LS_NONE;
	}
	if (pm->ps->saberAnimLevel == SS_DUAL || pm->ps->saberAnimLevel == SS_STAFF)
	{
		pm->cmd.upmove = 0; //no jump just yet

		if (pm->ps->saberAnimLevel == SS_STAFF)
		{
			if (Q_irand(0, 1))
			{
				return LS_JUMPATTACK_STAFF_LEFT;
			}
			return LS_JUMPATTACK_STAFF_RIGHT;
		}

		if (pm->ps->saber[0].type == SABER_DUAL_GRIE4 || pm->ps->saber[0].type == SABER_DUAL_GRIE || pm->ps->saber[0].type ==
			SABER_SINGLE_PALP
			&& pm->ps->saberAnimLevel == SS_DUAL)
		{
			return LS_GRIEVOUS_LUNGE;
		}
		return LS_JUMPATTACK_DUAL;
	}
	vec3_t fwdAngles = {}, jump_fwd = {};

	VectorCopy(pm->ps->viewangles, fwdAngles);
	fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
	AngleVectors(fwdAngles, jump_fwd, nullptr, nullptr);
	VectorScale(jump_fwd, 200, pm->ps->velocity);
	pm->ps->velocity[2] = 180;
	pm->ps->forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height
	pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

	//FIXME: NPCs yell?
	PM_AddEvent(EV_JUMP);
	if (pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
	{
		//short burst
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
	}
	else
	{
		//holding it
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
	}
	pm->cmd.upmove = 0;

	if (pm->ps->saber[0].type == SABER_SINGLE_YODA || pm->ps->saber[0].type == SABER_SINGLE_PALP)
	{
		return LS_A_JUMP_PALP_;
	}
	WP_ForcePowerDrain(pm->gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
	return LS_A_JUMP_T__B_;
}

saberMoveName_t PM_NPC_Force_Leap_Attack()
{
	vec3_t fwdAngles = {}, jump_fwd = {};

	// see if we have an overridden (or cancelled) kata move
	if (pm->ps->saber[0].jumpAtkFwdMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkFwdMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkFwdMove);
		}
	}

	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove != LS_INVALID)
		{
			if (pm->ps->saber[1].jumpAtkFwdMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkFwdMove);
			}
		}
	}

	// no overrides, cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
	{
		return LS_NONE;
	}

	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
		{
			return LS_NONE;
		}
	}

	if (pm->ps->saberAnimLevel == SS_DUAL || pm->ps->saberAnimLevel == SS_STAFF)
	{
		pm->cmd.upmove = 0; // no jump just yet

		if (pm->ps->saberAnimLevel == SS_STAFF)
		{
			if (Q_irand(0, 1))
			{
				return LS_JUMPATTACK_STAFF_LEFT;
			}
			return LS_JUMPATTACK_STAFF_RIGHT;
		}

		return LS_JUMPATTACK_DUAL;
	}
	else if (pm->ps->saberAnimLevel == SS_FAST ||
		pm->ps->saberAnimLevel == SS_TAVION ||
		pm->ps->saberAnimLevel == SS_MEDIUM)
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		AngleVectors(fwdAngles, jump_fwd, nullptr, nullptr);
		VectorScale(jump_fwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 250;

		if (pm->gent &&
			pm->gent->enemy &&
			pm->gent->enemy->inuse)
		{
			// go higher for taller enemies
			pm->ps->velocity[2] *= (pm->gent->enemy->maxs[2] - pm->gent->enemy->mins[2]) / 64.0f;

			// go higher for enemies higher than you, lower for those lower than you
			const float z_diff = pm->gent->enemy->currentOrigin[2] - pm->ps->origin[2];
			pm->ps->velocity[2] += z_diff * 1.5f;

			// clamp to decent-looking values
			if (z_diff <= 0 && pm->ps->velocity[2] < 200)
			{
				// if we're on same level, don't let me jump so low, I clip into the ground
				pm->ps->velocity[2] = 200;
			}
			else if (pm->ps->velocity[2] < 50)
			{
				pm->ps->velocity[2] = 50;
			}
			else if (pm->ps->velocity[2] > 400)
			{
				pm->ps->velocity[2] = 400;
			}
		}

		pm->ps->forceJumpZStart = pm->ps->origin[2]; // so we don't take damage if we land at same height
		pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

		PM_AddEvent(EV_JUMP);

		if (pm->gent &&
			pm->gent->client &&
			pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			// short burst
			G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
		}
		else if (pm->gent)
		{
			// holding it
			G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
		}

		pm->cmd.upmove = 0;

		if (pm->gent)
		{
			pm->gent->angle = pm->ps->viewangles[YAW]; // so we know what yaw we started this at
		}

		if (pm->ps->saberAnimLevel == SS_MEDIUM)
		{
			return LS_A_FLIP_SLASH;
		}
		else
		{
			return LS_A_FLIP_STAB;
		}
	}
	else
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		AngleVectors(fwdAngles, jump_fwd, nullptr, nullptr);
		VectorScale(jump_fwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 180;
		pm->ps->forceJumpZStart = pm->ps->origin[2]; // so we don't take damage if we land at same height
		pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

		PM_AddEvent(EV_JUMP);

		if (pm->gent &&
			pm->gent->client &&
			pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			// short burst
			G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
		}
		else if (pm->gent)
		{
			// holding it
			G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
		}

		pm->cmd.upmove = 0;
		return LS_A_JUMP_T__B_;
	}
}

static qboolean PM_CheckJumpForwardAttackMove()
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return qfalse;
	}

	//check to see if it's cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
	{
		if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE
				|| pm->ps->saber[1].jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
		{
			if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE
				|| pm->ps->saber[0].jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks

	if (pm->cmd.forwardmove > 0 //going forward
		&& pm->ps->forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
		&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //can force jump
		&& pm->gent && !(pm->gent->flags & FL_LOCK_PLAYER_WEAPONS)
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250))
	{
		if (pm->ps->saberAnimLevel == SS_DUAL
			|| pm->ps->saberAnimLevel == SS_STAFF)
		{
			//dual and staff
			if (!PM_SaberInTransitionAny(pm->ps->saberMove) //not going to/from/between an attack anim
				&& !PM_SaberInAttack(pm->ps->saberMove) //not in attack anim
				&& pm->ps->weaponTime <= 0 //not busy
				&& pm->cmd.buttons & BUTTON_ATTACK) //want to attack
			{
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPC
					if (pm->cmd.upmove > 0 || pm->ps->pm_flags & PMF_JUMPING) //jumping NPC
					{
						if (pm->gent
							&& pm->gent->NPC
							&& (pm->gent->NPC->rank == RANK_CREWMAN || pm->gent->NPC->rank >= RANK_LT))
						{
							return qtrue;
						}
					}
				}
				else
				{
					//PLAYER
					if (G_TryingJumpForwardAttack(pm->gent, &pm->cmd)
						&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, FATIGUE_JUMPATTACK))
						//have enough power to attack
					{
						return qtrue;
					}
				}
			}
		}
		//check strong
		else if (pm->ps->saberAnimLevel == SS_STRONG //strong style
			|| pm->ps->saberAnimLevel == SS_DESANN
			|| pm->ps->saberAnimLevel == SS_BLASTER) //desann // SS_BLASTER (2026-10-14)
		{
			if (!pm->ps->dualSabers)
			{
				//strong attack: jump-hack
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPC
					if (pm->cmd.upmove > 0 || pm->ps->pm_flags & PMF_JUMPING) //NPC jumping
					{
						if (pm->gent
							&& pm->gent->NPC
							&& PM_NPCRandomDFAAllowed() // item 369: with g_saberAIDFA only when the AI chose it
							&& (pm->gent->NPC->rank == RANK_CREWMAN || pm->gent->NPC->rank >= RANK_LT))
						{
							//only acrobat or boss and higher can do this
							if (pm->ps->legsAnim == BOTH_STAND2
								|| (pm->ps->legsAnim == BOTH_SABERFAST_STANCE || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_GRIEV || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_LUKE || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MACE || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_VADER || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_YODA)
								|| (pm->ps->legsAnim == BOTH_SABERSLOW_STANCE || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_LUKE || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_VADER)
								|| (pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_BDROID || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_MAUL)
								|| pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_IDLE
								|| (pm->ps->legsAnim == BOTH_SABERDUAL_STANCE || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_MAUL)
								|| pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_GRIEVOUS
								|| pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_IDLE
								|| (pm->ps->legsAnim == BOTH_SABERTAVION_STANCE || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MACE || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_VADER)
								|| (pm->ps->legsAnim == BOTH_SABERDESANN_STANCE || pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_MACE)
								|| pm->ps->legsAnim == BOTH_SABERSTANCE_STANCE
								|| (pm->ps->legsAnim == BOTH_SABERYODA_STANCE)
								|| pm->ps->legsAnim == BOTH_SABERBACKHAND_STANCE
								|| pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_ALT
								|| pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_ALT
								|| pm->ps->legsAnim == BOTH_SABERSTANCE_STANCE_ALT
								|| pm->ps->legsAnim == BOTH_SABEROBI_STANCE
								|| pm->ps->legsAnim == BOTH_SABEREADY_STANCE
								|| pm->ps->legsAnim == BOTH_SABER_REY_STANCE
								|| level.time - pm->ps->lastStationary <= 250)
							{
								//standing or just started moving
								if (pm->gent->client
									&& (pm->gent->client->NPC_class == CLASS_DESANN || pm->gent->client->NPC_class ==
										CLASS_SITHLORD || pm->gent->client->NPC_class == CLASS_VADER))
								{
									if (!Q_irand(0, 1))
									{
										return qtrue;
									}
								}
								else
								{
									return qtrue;
								}
							}
						}
					}
				}
				else
				{
					//player
					if (G_TryingJumpForwardAttack(pm->gent, &pm->cmd)
						&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, FATIGUE_JUMPATTACK))
					{
						return qtrue;
					}
				}
			}
		}
	}
	return qfalse;
}

saberMoveName_t PM_SaberFlipOverAttackMove()
{
	// Check for overridden (or cancelled) kata move
	if (pm->ps->saber[0].jumpAtkFwdMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkFwdMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkFwdMove);
		}
	}

	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove != LS_INVALID)
		{
			if (pm->ps->saber[1].jumpAtkFwdMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkFwdMove);
			}
		}
	}

	// No overrides, cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
	{
		return LS_NONE;
	}

	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
		{
			return LS_NONE;
		}
	}

	if (!PM_Can_Do_Kill_Move())
	{
		return LS_NONE;
	}

	vec3_t fwdAngles = {}, jumpFwd = {};

	VectorCopy(pm->ps->viewangles, fwdAngles);
	fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
	AngleVectors(fwdAngles, jumpFwd, nullptr, nullptr);

	// Forward velocity
	if (pm->ps->saberAnimLevel == SS_FAST || pm->ps->saberAnimLevel == SS_TAVION)
	{
		VectorScale(jumpFwd, 200, pm->ps->velocity);
	}
	else
	{
		VectorScale(jumpFwd, 150, pm->ps->velocity);
	}

	// Base vertical velocity
	pm->ps->velocity[2] = 250;

	// Adjust jump height based on enemy size and height difference
	if (pm->gent &&
		pm->gent->enemy &&
		pm->gent->enemy->inuse)
	{
		// Taller enemies → higher jump
		pm->ps->velocity[2] *= (pm->gent->enemy->maxs[2] - pm->gent->enemy->mins[2]) / 64.0f;

		// Height difference adjustment
		const float z_diff = pm->gent->enemy->currentOrigin[2] - pm->ps->origin[2];
		pm->ps->velocity[2] += z_diff * 1.5f;

		// Clamp to good-looking values
		if (z_diff <= 0 && pm->ps->velocity[2] < 200)
		{
			pm->ps->velocity[2] = 200;
		}
		else if (pm->ps->velocity[2] < 50)
		{
			pm->ps->velocity[2] = 50;
		}
		else if (pm->ps->velocity[2] > 400)
		{
			pm->ps->velocity[2] = 400;
		}
	}

	pm->ps->forceJumpZStart = pm->ps->origin[2];
	pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

	PM_AddEvent(EV_JUMP);

	// Safe pointer chain check for sound selection
	if (pm->gent &&
		pm->gent->client &&
		pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
	{
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
	}
	else if (pm->gent)
	{
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
	}

	pm->cmd.upmove = 0;

	if (pm->gent)
	{
		pm->gent->angle = pm->ps->viewangles[YAW];
	}

	WP_ForcePowerDrain(pm->gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);

	if (pm->ps->saberAnimLevel == SS_FAST || pm->ps->saberAnimLevel == SS_TAVION)
	{
		return LS_A_FLIP_STAB;
	}

	return LS_A_FLIP_SLASH;
}

qboolean PM_CheckFlipOverAttackMove(const qboolean checkEnemy)
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return qfalse;
	}
	//check to see if it's cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
	{
		if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE
				|| pm->ps->saber[1].jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
		{
			if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE
				|| pm->ps->saber[0].jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks

	if ((pm->ps->saberAnimLevel == SS_MEDIUM //medium
		|| pm->ps->saberAnimLevel == SS_FAST
		|| pm->ps->saberAnimLevel == SS_TAVION) //tavion
		&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //can force jump
		&& !(pm->gent->flags & FL_LOCK_PLAYER_WEAPONS)
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250)
		//on ground or just jumped
		)
	{
		qboolean try_move = qfalse;
		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			//NPC
			if (pm->cmd.upmove > 0 //want to jump
				|| pm->ps->pm_flags & PMF_JUMPING) //jumping
			{
				//flip over-forward down-attack
				if (pm->gent->NPC
					&& (pm->gent->NPC->rank == RANK_CREWMAN || pm->gent->NPC->rank >= RANK_LT)
					&& PM_NPCRandomDFAAllowed() // item 369: with g_saberAIDFA only when the AI chose it
					&& !Q_irand(0, 2)) //NPC who can do this, 33% chance
				{
					//only player or acrobat or boss and higher can do this
					try_move = qtrue;
				}
			}
		}
		else
		{
			//player
			if (G_TryingJumpForwardAttack(pm->gent, &pm->cmd)
				&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, FATIGUE_JUMPATTACK)) //have enough power
			{
				if (!pm->cmd.rightmove)
				{
					if ((pm->ps->legsAnim == BOTH_JUMP1 || pm->ps->legsAnim == BOTH_JUMP1_MAUL || pm->ps->legsAnim == BOTH_JUMP1_VADER || pm->ps->legsAnim == BOTH_JUMP1_YODA)
						|| pm->ps->legsAnim == BOTH_JUMP2
						|| (pm->ps->legsAnim == BOTH_FORCEJUMP1 || pm->ps->legsAnim == BOTH_FORCEJUMP1_VADER)
						|| pm->ps->legsAnim == BOTH_FORCEJUMP2
						|| (pm->ps->legsAnim == BOTH_INAIR1 || pm->ps->legsAnim == BOTH_INAIR1_ANI)
						|| pm->ps->legsAnim == BOTH_FORCEINAIR1)
					{
						//in a non-flip forward jump
						try_move = qtrue;
					}
				}
			}
		}

		if (try_move)
		{
			if (!checkEnemy)
			{
				//based just on command input
				return qtrue;
			}
			//based on presence of enemy
			if (pm->gent->enemy) //have an enemy
			{
				vec3_t fwdAngles = { 0, pm->ps->viewangles[YAW], 0 };
				if (pm->gent->enemy->health > 0
					&& pm->ps->forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
					&& pm->gent->enemy->maxs[2] > 12
					&& (!pm->gent->enemy->client || !PM_InKnockDownOnGround(&pm->gent->enemy->client->ps))
					&& DistanceSquared(pm->gent->currentOrigin, pm->gent->enemy->currentOrigin) < 10000
					&& InFront(pm->gent->enemy->currentOrigin, pm->gent->currentOrigin, fwdAngles, 0.3f))
				{
					//enemy must be alive, not low to ground, close and in front
					return qtrue;
				}
			}
			return qfalse;
		}
	}
	return qfalse;
}

// 2026-11-15 (DH, item 369, g_saberAIDFA 1): NPC DFAs (overhead slash / flip slash / flip stab) come from the AI's
// decision (AI_Jedi.cpp Jedi_TryDFA -> Jedi_DFAWanted) instead of random jumps and the random kill-move table.
extern cvar_t* g_saberAIDFA;
extern qboolean Jedi_DFAWanted(gentity_t* self);

static qboolean PM_SmartDFAOn()
{
	if (!g_saberAIDFA || !g_saberAIDFA->integer)
	{
		return qfalse;
	}
	return qtrue;
}

// may this NPC take a DFA from the old random paths? With g_saberAIDFA on, only while the AI wants one.
qboolean PM_NPCRandomDFAAllowed()
{
	if (!PM_SmartDFAOn() || !pm->gent)
	{
		return qtrue;
	}
	return Jedi_DFAWanted(pm->gent);
}

// the DFA for the NPC's style when the AI committed to one, else LS_NONE: strong / desann / blaster leap into the
// overhead slash (LS_A_JUMP_T__B_, LS_A_JUMP_PALP_ for yoda / palpatine sabers), medium flip slash, fast / tavion
// flip stab (PM_SaberFlipOverAttackMove). Both set their own jump.
saberMoveName_t PM_NPCSmartDFAMove()
{
	if (!PM_SmartDFAOn()
		|| pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()
		|| !pm->gent || !pm->gent->client || !Jedi_DFAWanted(pm->gent)
		|| pm->ps->dualSabers
		|| pm->ps->groundEntityNum == ENTITYNUM_NONE)
	{
		return LS_NONE;
	}

	saberMoveName_t move = LS_NONE;

	switch (pm->ps->saberAnimLevel)
	{
	case SS_STRONG:
	case SS_DESANN:
	case SS_BLASTER:
		move = PM_SaberJumpForwardAttackMove();
		break;
	case SS_MEDIUM:
	case SS_FAST:
	case SS_TAVION:
		move = PM_SaberFlipOverAttackMove();
		break;
	default:
		break;
	}

	return move;
}

saberMoveName_t PM_SaberBackflipAttackMove()
{
	//see if we have an overridden (or cancelled) kata move
	if (pm->ps->saber[0].jumpAtkBackMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkBackMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkBackMove);
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkBackMove != LS_INVALID)
		{
			if (pm->ps->saber[1].jumpAtkBackMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkBackMove);
			}
		}
	}
	//no overrides, cancelled?
	if (pm->ps->saber[0].jumpAtkBackMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkBackMove == LS_NONE)
		{
			return LS_NONE;
		}
	}
	pm->cmd.upmove = 0; //no jump just yet
	return LS_A_BACKFLIP_ATK;
}

qboolean PM_CheckBackflipAttackMove()
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return qfalse;
	}

	//check to see if it's cancelled?
	if (pm->ps->saber[0].jumpAtkBackMove == LS_NONE)
	{
		if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].jumpAtkBackMove == LS_NONE
				|| pm->ps->saber[1].jumpAtkBackMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkBackMove == LS_NONE)
		{
			if (pm->ps->saber[0].jumpAtkBackMove == LS_NONE
				|| pm->ps->saber[0].jumpAtkBackMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks

	if (pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //can force jump
		&& pm->ps->forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
		&& pm->gent && !(pm->gent->flags & FL_LOCK_PLAYER_WEAPONS)
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250))
		//on ground or just jumped (if not player)
	{
		if (pm->cmd.forwardmove < 0 //moving backwards
			&& pm->ps->saberAnimLevel == SS_STAFF //using staff
			&& (pm->cmd.upmove > 0 || pm->ps->pm_flags & PMF_JUMPING)) //jumping
		{
			//jumping backwards and using staff
			if (!PM_SaberInTransitionAny(pm->ps->saberMove) //not going to/from/between an attack anim
				&& !PM_SaberInAttack(pm->ps->saberMove) //not in attack anim
				&& pm->ps->weaponTime <= 0 //not busy
				&& pm->cmd.buttons & BUTTON_ATTACK) //want to attack
			{
				//not already attacking
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPC
					if (pm->gent
						&& pm->gent->NPC
						&& (pm->gent->NPC->rank == RANK_CREWMAN || pm->gent->NPC->rank >= RANK_LT))
					{
						//acrobat or boss and higher can do this
						return qtrue;
					}
				}
				else
				{
					//player
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

static saberMoveName_t PM_CheckDualSpinProtect()
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return LS_NONE;
	}

	//see if we have an overridden (or cancelled) kata move
	if (pm->ps->saber[0].kataMove != LS_INVALID)
	{
		if (pm->ps->saber[0].kataMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].kataMove);
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].kataMove != LS_INVALID)
		{
			if (pm->ps->saber[1].kataMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].kataMove);
			}
		}
	}
	//no overrides, cancelled?
	if (pm->ps->saber[0].kataMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].kataMove == LS_NONE)
		{
			return LS_NONE;
		}
	}
	//do normal checks
	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

	if (pm->ps->saberMove == LS_READY //ready
		&& pm->ps->saberAnimLevel == SS_DUAL //using dual saber style
		&& pm->ps->saber[0].Active() && pm->ps->saber[1].Active() //both sabers on
		&& G_TryingKataAttack(&pm->cmd)
		&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER, qtrue, isPlayer)
		//pm->ps->forcePower >= SABER_ALT_ATTACK_POWER//DUAL_SPIN_PROTECT_POWER//force push 3
		&& pm->cmd.buttons & BUTTON_ATTACK) //pressing attack
	{
		//FIXME: some NPC logic to do this?
		if (pm->gent)
		{
			G_DrainPowerForSpecialMove(pm->gent, FP_PUSH, SABER_ALT_ATTACK_POWER, qtrue);
			//drain the required force power
		}

		if (pm->ps->saber[0].type == SABER_DUAL_GRIE)
		{
			return LS_DUAL_SPIN_PROTECT_GRIE;
		}
		if (pm->ps->saber[0].type == SABER_DUAL_GRIE4)
		{
			return LS_DUAL_SPIN_PROTECT_GRIE;
		}
		if (pm->ps->saber[0].type == SABER_DAGGER)
		{
			return LS_STAFF_SOULCAL;
		}
		if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
			|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND)
		{
			return LS_STAFF_SOULCAL;
		}
		return LS_DUAL_SPIN_PROTECT;
	}
	return LS_NONE;
}

static saberMoveName_t PM_CheckStaffKata()
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return LS_NONE;
	}

	//see if we have an overridden (or cancelled) kata move
	if (pm->ps->saber[0].kataMove != LS_INVALID)
	{
		if (pm->ps->saber[0].kataMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].kataMove);
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].kataMove != LS_INVALID)
		{
			if (pm->ps->saber[1].kataMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].kataMove);
			}
		}
	}
	//no overrides, cancelled?
	if (pm->ps->saber[0].kataMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].kataMove == LS_NONE)
		{
			return LS_NONE;
		}
	}
	//do normal checks
	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

	if (pm->ps->saberMove == LS_READY //ready
		&& pm->ps->saberAnimLevel == SS_STAFF //using dual saber style
		&& pm->ps->saber[0].Active() //saber on
		&& G_TryingKataAttack(&pm->cmd)
		&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER, qtrue, isPlayer)
		&& pm->cmd.buttons & BUTTON_ATTACK) //pressing attack
	{
		//FIXME: some NPC logic to do this?
		if (pm->gent)
		{
			G_DrainPowerForSpecialMove(pm->gent, FP_LEVITATION, SABER_ALT_ATTACK_POWER, qtrue);
			//drain the required force power
		}
		return LS_STAFF_SOULCAL;
	}
	return LS_NONE;
}

extern qboolean WP_ForceThrowable(gentity_t* ent, const gentity_t* forward_ent, const gentity_t* self, qboolean pull,
	float cone,
	float radius, vec3_t forward);

saberMoveName_t PM_CheckPullAttack()
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return LS_NONE;
	}

	if (pm->ps->saber[0].saberFlags & SFL_NO_PULL_ATTACK)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers
		&& pm->ps->saber[1].saberFlags & SFL_NO_PULL_ATTACK)
	{
		return LS_NONE;
	}

	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

	if ((pm->ps->saberMove == LS_READY || PM_SaberInReturn(pm->ps->saberMove) || PM_SaberInReflect(pm->ps->saberMove))
		//ready
		&& pm->ps->groundEntityNum != ENTITYNUM_NONE
		&& pm->ps->saberAnimLevel >= SS_FAST
		&& pm->ps->saberAnimLevel <= SS_STRONG
		&& G_TryingPullAttack(pm->gent, &pm->cmd, qfalse)
		&& pm->cmd.buttons & BUTTON_ATTACK //attacking
		&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, FATIGUE_JUMPATTACK, qfalse, isPlayer))
	{
		qboolean doMove = g_saberNewControlScheme->integer ? qtrue : qfalse;
		//in new control scheme, can always do this, even if there's no-one to do it to

		saberMoveName_t pullAttackMove = LS_NONE;
		if (pm->ps->saberAnimLevel == SS_FAST)
		{
			pullAttackMove = LS_PULL_ATTACK_STAB;
		}
		else
		{
			pullAttackMove = LS_PULL_ATTACK_SWING;
		}

		if (g_crosshairEntNum < ENTITYNUM_WORLD && pm->gent && pm->gent->client)
		{
			gentity_t* targ_ent = &g_entities[g_crosshairEntNum];

			if (targ_ent->client
				&& targ_ent->health > 0
				&& !PM_InOnGroundAnim(&targ_ent->client->ps)
				&& !PM_LockedAnim(targ_ent->client->ps.legsAnim)
				&& !PM_SuperBreakLoseAnim(targ_ent->client->ps.legsAnim)
				&& !PM_SuperBreakWinAnim(targ_ent->client->ps.legsAnim)
				&& targ_ent->client->ps.saberLockTime <= 0
				&& WP_ForceThrowable(targ_ent, targ_ent, pm->gent, qtrue, 1.0f, 0.0f, nullptr))
			{
				if (!g_saberNewControlScheme->integer)
				{
					//in old control scheme, make sure they're close or far enough away for the move we'll be doing
					const float targ_dist = Distance(targ_ent->currentOrigin, pm->ps->origin);
					if (pullAttackMove == LS_PULL_ATTACK_STAB)
					{
						//must be closer than 512
						if (targ_dist > 384.0f)
						{
							return LS_NONE;
						}
					}
					else
					{
						//must be farther than 256
						if (targ_dist > 512.0f)
						{
							return LS_NONE;
						}
						if (targ_dist < 192.0f)
						{
							return LS_NONE;
						}
					}
				}

				vec3_t targ_angles = { 0, targ_ent->client->ps.viewangles[YAW], 0 };
				if (InFront(pm->ps->origin, targ_ent->currentOrigin, targ_angles))
				{
					NPC_SetAnim(targ_ent, SETANIM_BOTH, BOTH_PULLED_INAIR_F, SETANIM_FLAG_OVERRIDE, SETANIM_FLAG_HOLD);
				}
				else
				{
					NPC_SetAnim(targ_ent, SETANIM_BOTH, BOTH_PULLED_INAIR_B, SETANIM_FLAG_OVERRIDE, SETANIM_FLAG_HOLD);
				}
				//hold the anim until I'm with done pull anim
				targ_ent->client->ps.legsAnimTimer = targ_ent->client->ps.torsoAnimTimer = PM_AnimLength(
					pm->gent->client->clientInfo.animFileIndex,
					static_cast<animNumber_t>(saberMoveData[pullAttackMove].animToUse));
				//set pullAttackTime
				pm->gent->client->ps.pullAttackTime = targ_ent->client->ps.pullAttackTime = level.time + targ_ent->
					client
					->ps.legsAnimTimer;
				//make us know about each other
				pm->gent->client->ps.pullAttackEntNum = g_crosshairEntNum;
				targ_ent->client->ps.pullAttackEntNum = pm->ps->clientNum;
				//do effect and sound on me
				pm->ps->powerups[PW_FORCE_PUSH] = level.time + 1000;
				if (pm->gent)
				{
					G_Sound(pm->gent, G_SoundIndex("sound/weapons/force/pull.wav"));
				}
				doMove = qtrue;
			}
		}
		if (doMove)
		{
			if (pm->gent)
			{
				G_DrainPowerForSpecialMove(pm->gent, FP_PULL, FATIGUE_JUMPATTACK);
			}
			return pullAttackMove;
		}
	}
	return LS_NONE;
}

static saberMoveName_t PM_CheckPlayerAttackFromParry(const int curmove)
{
	if (curmove >= LS_PARRY_UP && curmove <= LS_REFLECT_LL)
	{
		//in a parry
		switch (saberMoveData[curmove].endQuad)
		{
		case Q_T:
			return LS_A_T2B;
		case Q_TR:
			return LS_A_TR2BL;
		case Q_TL:
			return LS_A_TL2BR;
		case Q_BR:
			return LS_A_BR2TL;
		case Q_BL:
			return LS_A_BL2TR;
		default:;
		}
	}
	return LS_NONE;
}

constexpr auto SPECIAL_ATTACK_DISTANCE = 128;
extern qboolean npc_is_sith_lord(const gentity_t* self);
qboolean PM_Can_Do_Kill_Lunge(void)
{
	trace_t tr;
	vec3_t flatAng = {};
	vec3_t fwd = {}, back{};
	const vec3_t trmins = { -15.0f, -15.0f, -8.0f };
	const vec3_t trmaxs = { 15.0f,  15.0f,  8.0f };

	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	const int clientNum = pm->ps->clientNum;
	const int killLungeCooldownMs = 30000; // 30 seconds

	// If this is an NPC (entity numbers >= MAX_CLIENTS), check NPC cooldown field.
	if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
	{
		gentity_t* ent = &g_entities[clientNum];

		if (!ent || !ent->NPC)
		{
			return qfalse;
		}

		if (level.time < ent->NPC->lastKataTime)
		{
			return qfalse;
		}

		if (npc_is_sith_lord(ent))
		{
			return qfalse;
		}
	}

	VectorCopy(pm->ps->viewangles, flatAng);
	flatAng[PITCH] = 0;

	AngleVectors(flatAng, fwd, NULL, NULL);

	back[0] = pm->ps->origin[0] + fwd[0] * SPECIAL_ATTACK_DISTANCE;
	back[1] = pm->ps->origin[1] + fwd[1] * SPECIAL_ATTACK_DISTANCE;
	back[2] = pm->ps->origin[2] + fwd[2] * SPECIAL_ATTACK_DISTANCE;

	pm->trace(&tr, pm->ps->origin, trmins, trmaxs, back, pm->ps->clientNum,
		MASK_PLAYERSOLID, (EG2_Collision)0, 0);

	if (tr.fraction != 1.0f && tr.entityNum >= 0 && tr.entityNum < MAX_CLIENTS)
	{
		// Hit a client — start cooldown for NPCs (and optionally players)
		if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
		{
			gentity_t* ent = &g_entities[clientNum];
			if (ent && ent->NPC)
			{
				ent->NPC->lastKataTime = level.time + killLungeCooldownMs;
			}
		}
		else if (clientNum >= 0 && clientNum < MAX_CLIENTS)
		{
			static int lastKillLungeTime[MAX_CLIENTS] = { 0 };
			lastKillLungeTime[clientNum] = level.time + killLungeCooldownMs;
		}

		return qtrue;
	}

	return qfalse;
}

qboolean PM_Can_Do_Kill_Lunge_back(void)
{
	trace_t tr;
	vec3_t flatAng = {};
	vec3_t fwd = {}, back{};
	const vec3_t trmins = { -15.0f, -15.0f, -8.0f };
	const vec3_t trmaxs = { 15.0f,  15.0f,  8.0f };

	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	const int clientNum = pm->ps->clientNum;
	const int killLungeCooldownMs = 30000; // 30 seconds

	// NPC cooldown check
	if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
	{
		gentity_t* ent = &g_entities[clientNum];
		if (!ent || !ent->NPC)
		{
			return qfalse;
		}
		if (level.time < ent->NPC->lastKataTime)
		{
			return qfalse;
		}

		if (npc_is_sith_lord(ent))
		{
			return qfalse;
		}
	}

	VectorCopy(pm->ps->viewangles, flatAng);
	flatAng[PITCH] = 0;

	AngleVectors(flatAng, fwd, NULL, NULL);

	back[0] = pm->ps->origin[0] - fwd[0] * SPECIAL_ATTACK_DISTANCE;
	back[1] = pm->ps->origin[1] - fwd[1] * SPECIAL_ATTACK_DISTANCE;
	back[2] = pm->ps->origin[2] - fwd[2] * SPECIAL_ATTACK_DISTANCE;

	pm->trace(&tr, pm->ps->origin, trmins, trmaxs, back, pm->ps->clientNum,
		MASK_PLAYERSOLID, (EG2_Collision)0, 0);

	if (tr.fraction != 1.0f && tr.entityNum >= 0 && tr.entityNum < MAX_CLIENTS)
	{
		// Hit a client behind us — start cooldown for NPCs (and optionally players)
		if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
		{
			gentity_t* ent = &g_entities[clientNum];
			if (ent && ent->NPC)
			{
				ent->NPC->lastKataTime = level.time + killLungeCooldownMs;
			}
		}
		else if (clientNum >= 0 && clientNum < MAX_CLIENTS)
		{
			static int lastKillLungeBackTime[MAX_CLIENTS] = { 0 };
			lastKillLungeBackTime[clientNum] = level.time + killLungeCooldownMs;
		}

		return qtrue;
	}

	return qfalse;
}

saberMoveName_t PM_SaberAttackForMovement(const int forwardmove, const int rightmove, const int curmove)
{
	qboolean noSpecials = qfalse;
	saberMoveName_t newmove = LS_NONE;

	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		noSpecials = qtrue;
	}

	saberMoveName_t overrideJumpRightAttackMove = LS_INVALID;

	if (pm->ps->saber[0].jumpAtkRightMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkRightMove != LS_NONE)
		{
			//actually overriding
			overrideJumpRightAttackMove = static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkRightMove);
		}
		else if (pm->ps->dualSabers
			&& pm->ps->saber[1].jumpAtkRightMove > LS_NONE)
		{
			//would be cancelling it, but check the second saber, too
			overrideJumpRightAttackMove = static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkRightMove);
		}
		else
		{
			//nope, just cancel it
			overrideJumpRightAttackMove = LS_NONE;
		}
	}
	else if (pm->ps->dualSabers
		&& pm->ps->saber[1].jumpAtkRightMove != LS_INVALID)
	{
		//first saber not overridden, check second
		overrideJumpRightAttackMove = static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkRightMove);
	}

	saberMoveName_t override_jump_left_attack_move = LS_INVALID;
	if (pm->ps->saber[0].jumpAtkLeftMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkLeftMove != LS_NONE)
		{
			//actually overriding
			override_jump_left_attack_move = static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkLeftMove);
		}
		else if (pm->ps->dualSabers
			&& pm->ps->saber[1].jumpAtkLeftMove > LS_NONE)
		{
			//would be cancelling it, but check the second saber, too
			override_jump_left_attack_move = static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkLeftMove);
		}
		else
		{
			//nope, just cancel it
			override_jump_left_attack_move = LS_NONE;
		}
	}
	else if (pm->ps->dualSabers
		&& pm->ps->saber[1].jumpAtkLeftMove != LS_INVALID)
	{
		//first saber not overridden, check second
		override_jump_left_attack_move = static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkLeftMove);
	}

	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

	if (rightmove > 0)
	{
		//moving right
		if (!noSpecials
			&& overrideJumpRightAttackMove != LS_NONE
			&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250)
			//on ground or just jumped
			&& (pm->cmd.buttons & BUTTON_ATTACK && !(pm->cmd.buttons & BUTTON_BLOCK)) //hitting attack
			&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //have force jump 1 at least
			&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_LR, qfalse, isPlayer)
			&& (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() && pm->cmd.upmove > 0 //jumping NPC
				|| (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
				G_TryingCartwheel(pm->gent, &pm->cmd))) //focus-holding player
		{
			//cartwheel right
			vec3_t right = {};
			const vec3_t fwdAngles = { 0, pm->ps->viewangles[YAW], 0 };
			if (pm->gent)
			{
				G_DrainPowerForSpecialMove(pm->gent, FP_LEVITATION, SABER_ALT_ATTACK_POWER_LR);
			}
			pm->cmd.upmove = 0;

			if (overrideJumpRightAttackMove != LS_INVALID)
			{
				//overridden with another move
				return overrideJumpRightAttackMove;
			}
			if (pm->ps->saberAnimLevel == SS_STAFF)
			{
				AngleVectors(fwdAngles, nullptr, right, nullptr);
				pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
				VectorMA(pm->ps->velocity, 190, right, pm->ps->velocity);
				return LS_BUTTERFLY_RIGHT;
			}
			if (!(pm->ps->saber[0].saberFlags & SFL_NO_CARTWHEELS)
				&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_CARTWHEELS)))
			{
				//okay to do cartwheels with this saber
				AngleVectors(fwdAngles, nullptr, right, nullptr);
				pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
				VectorMA(pm->ps->velocity, 190, right, pm->ps->velocity);
				PM_SetJumped(JUMP_VELOCITY, qtrue);
				return LS_JUMPATTACK_ARIAL_RIGHT;
			}
		}
		else if (pm->ps->legsAnim != BOTH_CARTWHEEL_RIGHT && pm->ps->legsAnim != BOTH_ARIAL_RIGHT)
		{
			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			if (forwardmove > 0)
			{
				//forward right = TL2BR slash
				return LS_A_TL2BR;
			}
			if (forwardmove < 0)
			{
				//backward right = BL2TR uppercut
				return LS_A_BL2TR;
			}
			//just right is a left slice
			return LS_A_L2R;
		}
	}
	else if (rightmove < 0)
	{
		//moving left
		if (!noSpecials
			&& override_jump_left_attack_move != LS_NONE
			&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250)
			//on ground or just jumped
			&& (pm->cmd.buttons & BUTTON_ATTACK && !(pm->cmd.buttons & BUTTON_BLOCK)) //hitting attack
			&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //have force jump 1 at least
			&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_LR, qfalse, isPlayer)//have enough power
			&& (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() && pm->cmd.upmove > 0 //jumping NPC
				|| (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
				G_TryingCartwheel(pm->gent, &pm->cmd)/*(pm->cmd.buttons&BUTTON_FORCE_FOCUS)*/))
			//focus-holding player
		{
			//cartwheel left
			vec3_t right = {};
			const vec3_t fwdAngles = { 0, pm->ps->viewangles[YAW], 0 };
			if (pm->gent)
			{
				G_DrainPowerForSpecialMove(pm->gent, FP_LEVITATION, SABER_ALT_ATTACK_POWER_LR);
			}
			pm->cmd.upmove = 0;
			if (overrideJumpRightAttackMove != LS_INVALID)
			{
				//overridden with another move
				return overrideJumpRightAttackMove;
			}
			if (pm->ps->saberAnimLevel == SS_STAFF)
			{
				AngleVectors(fwdAngles, nullptr, right, nullptr);
				pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
				VectorMA(pm->ps->velocity, -190, right, pm->ps->velocity);
				return LS_BUTTERFLY_LEFT;
			}
			if (!(pm->ps->saber[0].saberFlags & SFL_NO_CARTWHEELS)
				&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_CARTWHEELS)))
			{
				//okay to do cartwheels with this saber
				AngleVectors(fwdAngles, nullptr, right, nullptr);
				pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
				VectorMA(pm->ps->velocity, -190, right, pm->ps->velocity);
				PM_SetJumped(JUMP_VELOCITY, qtrue);
				return LS_JUMPATTACK_CART_LEFT;
			}
		}
		else if (pm->ps->legsAnim != BOTH_CARTWHEEL_LEFT && pm->ps->legsAnim != BOTH_ARIAL_LEFT)
		{
			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			if (forwardmove > 0)
			{
				//forward left = TR2BL slash
				return LS_A_TR2BL;
			}
			if (forwardmove < 0)
			{
				//backward left = BR2TL uppercut
				return LS_A_BR2TL;
			}
			//just left is a right slice
			return LS_A_R2L;
		}
	}
	else
	{
		//not moving left or right
		if (forwardmove > 0)
		{
			//forward= T2B slash
			const saberMoveName_t stab_down_move = noSpecials ? LS_NONE : PM_CheckStabDown();
			if (stab_down_move != LS_NONE)
			{
				return stab_down_move;
			}
			if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && BG_AllowThirdPersonSpecialMove(pm->ps)
				&& !cg.zoomMode) //player in third person, not zoomed in
			{
				//player in thirdperson, not zoomed in
				//flip-over attack logic
				if (!noSpecials && PM_CheckFlipOverAttackMove(qfalse))
				{
					//flip over-forward down-attack
					return PM_SaberFlipOverAttackMove();
				}
				//lunge attack logic
				if (PM_CheckLungeAttackMove())
				{
					return PM_SaberLungeAttackMove(qtrue);
				}
				//jump forward attack logic
				if (!noSpecials && PM_CheckJumpForwardAttackMove())
				{
					return PM_SaberJumpForwardAttackMove();
				}
			}

			//player NPC with enemy: autoMove logic
			if (pm->gent
				&& pm->gent->enemy
				&& pm->gent->enemy->client)
			{
				//I have an active enemy
				if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
				{
					//a player who is running at an enemy
					//if the enemy is not a jedi, don't use top-down, pick a diagonal or side attack
					if (pm->gent->enemy->s.weapon != WP_SABER
						&& pm->gent->enemy->client->NPC_class != CLASS_REMOTE //too small to do auto-aiming accurately
						&& pm->gent->enemy->client->NPC_class != CLASS_SEEKER //too small to do auto-aiming accurately
						&& pm->gent->enemy->client->NPC_class != CLASS_GONK //too short to do auto-aiming accurately
						&& pm->gent->enemy->client->NPC_class != CLASS_HOWLER //too short to do auto-aiming accurately
						&& g_saberAutoAim->integer)
					{
						const saberMoveName_t auto_move = PM_AttackForEnemyPos(qfalse,
							static_cast<qboolean>(pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()));
						if (auto_move != LS_INVALID)
						{
							return auto_move;
						}
					}
				}

				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()) //NPC ONLY
				{
					//NPC
					if (PM_CheckFlipOverAttackMove(qtrue))
					{
						return PM_SaberFlipOverAttackMove();
					}
				}
			}

			//Regular NPCs
			if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()) //NPC ONLY
			{
				//NPC or player in third person, not zoomed in
				//fwd jump attack logic
				if (PM_CheckJumpForwardAttackMove())
				{
					return PM_SaberJumpForwardAttackMove();
				}
				//lunge attack logic
				if (PM_CheckLungeAttackMove())
				{
					return PM_SaberLungeAttackMove(qtrue);
				}
			}

			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			return LS_A_T2B;
		}
		if (forwardmove < 0)
		{
			//backward= T2B slash//B2T uppercut?
			if (g_saberNewControlScheme->integer)
			{
				const saberMoveName_t pull_atk = PM_CheckPullAttack();
				if (pull_atk != LS_NONE)
				{
					return pull_atk;
				}
			}

			if (g_saberNewControlScheme->integer
				&& (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
				&& pm->cmd.buttons & BUTTON_FORCE_FOCUS) //Holding focus, trying special backwards attacks
			{
				//player lunge attack logic
				if ((pm->ps->dualSabers //or dual
					|| pm->ps->saberAnimLevel == SS_STAFF) //or staff
					&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, FATIGUE_JUMPATTACK))
					//have enough force power to pull it off
				{
					//alt+back+attack using fast, dual or staff attacks
					PM_SaberLungeAttackMove(qfalse);
				}
			}
			else if (pm->ps->clientNum && !PM_ControlledByPlayer() //NPC
				|| (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
				BG_AllowThirdPersonSpecialMove(pm->ps) && !cg.zoomMode) //player in third person, not zooomed
			{
				//NPC or player in third person, not zoomed
				if (PM_CheckBackflipAttackMove())
				{
					return PM_SaberBackflipAttackMove(); //backflip attack
				}
				//check backstabs
				if (!(pm->ps->saber[0].saberFlags & SFL_NO_BACK_ATTACK)
					&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_BACK_ATTACK)))
				{
					//okay to do backstabs with this saber
					if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
					{
						//only when on ground
						if (pm->gent && pm->gent->enemy)
						{
							//FIXME: or just trace for a valid enemy standing behind me?  And no enemy in front?
							vec3_t enemy_dir = {}, face_fwd = {};
							const vec3_t facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
							AngleVectors(facing_angles, face_fwd, nullptr, nullptr);
							VectorSubtract(pm->gent->enemy->currentOrigin, pm->ps->origin, enemy_dir);
							const float dot = DotProduct(enemy_dir, face_fwd);
							if (dot < 0)
							{
								//enemy is behind me
								if (dot < -0.75f
									&& DistanceSquared(pm->gent->currentOrigin, pm->gent->enemy->currentOrigin) < 16384
									//128 squared
									&& (pm->ps->saberAnimLevel == SS_FAST || pm->ps->saberAnimLevel == SS_STAFF || pm->
										gent->client && (pm->gent->client->NPC_class == CLASS_TAVION || pm->gent->client
											->NPC_class == CLASS_ALORA) && Q_irand(0, 1)))
								{
									//fast attacks and Tavion
									if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
									{
										//can't do it while ducked?
										if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() || pm->gent->
											NPC && pm->gent->NPC->rank >= RANK_LT_JG)
										{
											//only fencers and above can do this
											if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND
												|| pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND) //saber backhand
											{
												return LS_A_BACKSTAB_B;
											}
											return LS_A_BACKSTAB;
										}
									}
									else if (pm->ps->pm_flags & PMF_DUCKED || pm->cmd.upmove < 0)
									{
										return LS_A_BACK_CR;
									}
								}
								else if (pm->ps->saberAnimLevel != SS_FAST
									&& pm->ps->saberAnimLevel != SS_STAFF)
								{
									//medium and higher attacks
									if (pm->ps->pm_flags & PMF_DUCKED || pm->cmd.upmove < 0)
									{
										return LS_A_BACK_CR;
									}
									return LS_A_BACK;
								}
							}
							else
							{
								//enemy in front
								const float enemy_dist_sq = DistanceSquared(
									pm->gent->currentOrigin, pm->gent->enemy->currentOrigin);
								if ((pm->ps->saberAnimLevel == FORCE_LEVEL_1 ||
									pm->ps->saberAnimLevel == SS_STAFF ||
									pm->gent->client->NPC_class == CLASS_TAVION ||
									pm->gent->client->NPC_class == CLASS_ALORA ||
									pm->gent->client->NPC_class == CLASS_DESANN && !Q_irand(0, 3)) &&
									enemy_dist_sq > 16384 ||
									pm->gent->enemy->health <= 0) //128 squared
								{
									//my enemy is pretty far in front of me and I'm using fast attacks
									if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() ||
										pm->gent && pm->gent->client && pm->gent->NPC && pm->gent->NPC->rank >=
										RANK_LT_JG && Q_irand(0, pm->gent->NPC->rank) > RANK_ENSIGN)
									{
										//only fencers and higher can do this, higher rank does it more
										if (PM_CheckEnemyInBack(128))
										{
											return PM_PickBackStab();
										}
									}
								}
								else if ((pm->ps->saberAnimLevel >= FORCE_LEVEL_2 || pm->gent->client->NPC_class ==
									CLASS_DESANN) && enemy_dist_sq > 40000 || pm->gent->enemy->health <= 0)
									//200 squared
								{
									//enemy is very faw away and I'm using medium/strong attacks
									if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() ||
										pm->gent && pm->gent->client && pm->gent->NPC && pm->gent->NPC->rank >=
										RANK_LT_JG && Q_irand(0, pm->gent->NPC->rank) > RANK_ENSIGN)
									{
										//only fencers and higher can do this, higher rank does it more
										if (PM_CheckEnemyInBack(164))
										{
											return PM_PickBackStab();
										}
									}
								}
							}
						}
						else
						{
							//no current enemy
							if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->gent && pm->gent->
								client)
							{
								//only player
								if (PM_CheckEnemyInBack(128))
								{
									return PM_PickBackStab();
								}
							}
						}
					}
				}
			}

			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			return LS_A_T2B;
		}
		//not moving in any direction
		if (PM_SaberInParry(curmove) || PM_SaberInBrokenParry(curmove))
		{
			//parries, return to the start position if a direction isn't given.
			newmove = LS_READY;
		}
		else if (PM_SaberInBounce(curmove) || PM_SaberInMassiveBounce(pm->ps->torsoAnim))
		{
			//bounces, parries, etc return to the start position if a direction isn't given.
			if (pm->ps->clientNum && !PM_ControlledByPlayer())
			{
				//use NPC random
				newmove = LS_READY;
			}
			else
			{
				//player uses chain-attack
				newmove = saberMoveData[curmove].chain_attack;
			}
			if (PM_SaberKataDone(curmove, newmove))
			{
				return saberMoveData[curmove].chain_idle;
			}
			return newmove;
		}
		else if (PM_SaberInKnockaway(curmove))
		{
			//bounces should go to their default attack if you don't specify a direction but are attacking
			if (pm->ps->clientNum && !PM_ControlledByPlayer() && Q_irand(0, 3))
			{
				//use NPC random
				newmove = PM_NPCSaberAttackFromQuad(saberMoveData[curmove].endQuad);
			}
			else
			{
				if (pm->ps->saberAnimLevel == SS_FAST || pm->ps->saberAnimLevel == SS_TAVION)
				{
					//player is in fast attacks, so come right back down from the same spot
					newmove = PM_AttackMoveForQuad(saberMoveData[curmove].endQuad);
				}
				else
				{
					//use a transition to wrap to another attack from a different dir
					newmove = saberMoveData[curmove].chain_attack;
				}
			}
			if (PM_SaberKataDone(curmove, newmove))
			{
				return saberMoveData[curmove].chain_idle;
			}
			return newmove;
		}
		else if (curmove == LS_A_FLIP_STAB
			|| curmove == LS_A_FLIP_SLASH
			|| curmove >= LS_PARRY_UP && curmove <= LS_REFLECT_LL)
		{
			//Not moving at all, not too busy to attack
			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);

			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			if (pm->ps->clientNum || g_saberAutoAim->integer)
			{
				//auto-aim
				if (pm->gent && pm->gent->enemy)
				{
					//based on enemy position, pick a proper attack
					const saberMoveName_t auto_move = PM_AttackForEnemyPos(
						qtrue, static_cast<qboolean>(pm->ps->clientNum >= MAX_CLIENTS));
					if (auto_move != LS_INVALID)
					{
						return auto_move;
					}
				}
				else if (fabs(pm->ps->viewangles[0]) > 30)
				{
					//looking far up or far down uses the top to bottom attack, presuming you want a vertical attack
					return LS_A_T2B;
				}
			}
			else
			{
				//for now, just pick a random attack
				return static_cast<saberMoveName_t>(Q_irand(LS_A_TL2BR, LS_A_T2B));
			}
		}
		else if (curmove == LS_READY)
		{
			return static_cast<saberMoveName_t>(Q_irand(LS_A_TL2BR, LS_A_T2B));
		}
	}

	return newmove;
}

saberMoveName_t PM_SaberAnimTransitionMove(const saberMoveName_t curmove, const saberMoveName_t newmove)
{
	int retmove = newmove;
	if (curmove == LS_READY)
	{
		//just standing there
		switch (newmove)
		{
		case LS_A_TL2BR:
		case LS_A_L2R:
		case LS_A_BL2TR:
		case LS_A_BR2TL:
		case LS_A_R2L:
		case LS_A_TR2BL:
		case LS_A_T2B:
			//transition is the start
			retmove = LS_S_TL2BR + (newmove - LS_A_TL2BR);
			break;
		default:
			break;
		}
	}
	else
	{
		switch (newmove)
		{
			//transitioning to ready pose
		case LS_READY:
			switch (curmove)
			{
				//transitioning from an attack
			case LS_A_TL2BR:
			case LS_A_L2R:
			case LS_A_BL2TR:
			case LS_A_BR2TL:
			case LS_A_R2L:
			case LS_A_TR2BL:
			case LS_A_T2B:
				//transition is the return
				retmove = LS_R_TL2BR + (newmove - LS_A_TL2BR);
				break;
			case LS_B1_BR:
			case LS_B1__R:
			case LS_B1_TR:
			case LS_B1_T_:
			case LS_B1_TL:
			case LS_B1__L:
			case LS_B1_BL:
				//transitioning from a parry/reflection/knockaway/broken parry
			case LS_PARRY_UP:
			case LS_PARRY_FRONT:
			case LS_PARRY_WALK:
			case LS_PARRY_WALK_DUAL:
			case LS_PARRY_WALK_STAFF:
			case LS_PARRY_UR:
			case LS_PARRY_UL:
			case LS_PARRY_LR:
			case LS_PARRY_LL:
			case LS_REFLECT_UP:
			case LS_REFLECT_FRONT:
			case LS_REFLECT_UR:
			case LS_REFLECT_UL:
			case LS_REFLECT_LR:
			case LS_REFLECT_LL:
			case LS_REFLECT_ATTACK_LEFT:
			case LS_REFLECT_ATTACK_RIGHT:
			case LS_REFLECT_ATTACK_FRONT:
			case LS_BLOCK_FULL_RIGHT:
			case LS_BLOCK_FULL_LEFT:
			case LS_PERFECTBLOCK_RIGHT:
			case LS_PERFECTBLOCK_LEFT:
			case LS_KNOCK_RIGHT:
			case LS_KNOCK_LEFT:
			case LS_K1_T_:
			case LS_K1_TR:
			case LS_K1_TL:
			case LS_K1_BR:
			case LS_K1_BL:
			case LS_V1_BR:
			case LS_V1__R:
			case LS_V1_TR:
			case LS_V1_T_:
			case LS_V1_TL:
			case LS_V1__L:
			case LS_V1_BL:
			case LS_V1_B_:
			case LS_H1_T_:
			case LS_H1_TR:
			case LS_H1_TL:
			case LS_H1_BR:
			case LS_H1_BL:
				retmove = PM_ReturnforQuad(saberMoveData[curmove].endQuad);
				break;
			default:;
			}
			break;
			//transitioning to an attack
		case LS_A_TL2BR:
		case LS_A_L2R:
		case LS_A_BL2TR:
		case LS_A_BR2TL:
		case LS_A_R2L:
		case LS_A_TR2BL:
		case LS_A_T2B:
			if (newmove == curmove)
			{
				if (PM_SaberKataDone(curmove, newmove))
				{
					//done with this kata, must return to ready before attack again
					retmove = LS_R_TL2BR + (newmove - LS_A_TL2BR);
				}
				else
				{
					//okay to chain to another attack
					retmove = transitionMove[saberMoveData[curmove].endQuad][saberMoveData[newmove].startQuad];
				}
			}
			else if (saberMoveData[curmove].endQuad == saberMoveData[newmove].startQuad)
			{
				//new move starts from same quadrant
				retmove = newmove;
			}
			else
			{
				switch (curmove)
				{
					//transitioning from an attack
				case LS_A_TL2BR:
				case LS_A_L2R:
				case LS_A_BL2TR:
				case LS_A_BR2TL:
				case LS_A_R2L:
				case LS_A_TR2BL:
				case LS_A_T2B:
				case LS_D1_BR:
				case LS_D1__R:
				case LS_D1_TR:
				case LS_D1_T_:
				case LS_D1_TL:
				case LS_D1__L:
				case LS_D1_BL:
				case LS_D1_B_:
					retmove = transitionMove[saberMoveData[curmove].endQuad][saberMoveData[newmove].startQuad];
					break;
					//transitioning from a return
				case LS_R_TL2BR:
				case LS_R_L2R:
				case LS_R_BL2TR:
				case LS_R_BR2TL:
				case LS_R_R2L:
				case LS_R_TR2BL:
				case LS_R_T2B:
					//transition is the start
					retmove = LS_S_TL2BR + (newmove - LS_A_TL2BR);
					break;
					//transitioning from a bounce
					//bounces should transition to transitions before attacks.
				case LS_B1_BR:
				case LS_B1__R:
				case LS_B1_TR:
				case LS_B1_T_:
				case LS_B1_TL:
				case LS_B1__L:
				case LS_B1_BL:
					//transitioning from a parry/reflection/knockaway/broken parry
				case LS_PARRY_UP:
				case LS_PARRY_FRONT:
				case LS_PARRY_WALK:
				case LS_PARRY_WALK_DUAL:
				case LS_PARRY_WALK_STAFF:
				case LS_PARRY_UR:
				case LS_PARRY_UL:
				case LS_PARRY_LR:
				case LS_PARRY_LL:
				case LS_REFLECT_UP:
				case LS_REFLECT_FRONT:
				case LS_REFLECT_UR:
				case LS_REFLECT_UL:
				case LS_REFLECT_LR:
				case LS_REFLECT_LL:
				case LS_REFLECT_ATTACK_LEFT:
				case LS_REFLECT_ATTACK_RIGHT:
				case LS_REFLECT_ATTACK_FRONT:
				case LS_BLOCK_FULL_RIGHT:
				case LS_BLOCK_FULL_LEFT:
				case LS_PERFECTBLOCK_RIGHT:
				case LS_PERFECTBLOCK_LEFT:
				case LS_KNOCK_RIGHT:
				case LS_KNOCK_LEFT:
				case LS_K1_T_:
				case LS_K1_TR:
				case LS_K1_TL:
				case LS_K1_BR:
				case LS_K1_BL:
				case LS_V1_BR:
				case LS_V1__R:
				case LS_V1_TR:
				case LS_V1_T_:
				case LS_V1_TL:
				case LS_V1__L:
				case LS_V1_BL:
				case LS_V1_B_:
				case LS_H1_T_:
				case LS_H1_TR:
				case LS_H1_TL:
				case LS_H1_BR:
				case LS_H1_BL:
					retmove = transitionMove[saberMoveData[curmove].endQuad][saberMoveData[newmove].startQuad];
					break;
					//NB: transitioning from transitions is fine
				default:
					break;
				}
			}
			break;
			//transitioning to any other anim is not supported
		default:
			break;
		}
	}

	if (retmove == LS_NONE)
	{
		return newmove;
	}

	return static_cast<saberMoveName_t>(retmove);
}

/*
-------------------------
PM_LegsAnimForFrame
Returns animNumber for current frame
-------------------------
*/
int PM_LegsAnimForFrame(gentity_t* ent, const int legs_frame)
{
	//Must be a valid client
	if (ent->client == nullptr)
		return -1;

	//Must have a file index entry
	if (ValidAnimFileIndex(ent->client->clientInfo.animFileIndex) == qfalse)
		return -1;

	const animation_t* animations = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations;
	const int glaIndex = gi.G2API_GetAnimIndex(&ent->ghoul2[0]) ? 1 : 0; // offset -> GLA slot (item 355)

	for (int animation = 0; animation < BOTH_CIN_1; animation++) //first anim after last legs
	{
		if (BG_InAnimRange(animation, TORSO_DROPWEAP1, LEGS_TURN1 - 1)) //first legs only anim
		{
			//not a possible legs anim
			continue;
		}

		if (animations[animation].glaIndex != glaIndex)
		{
			continue;
		}

		if (animations[animation].firstFrame > legs_frame)
		{
			//This anim starts after this frame
			continue;
		}

		if (animations[animation].firstFrame + animations[animation].numFrames < legs_frame)
		{
			//This anim ends before this frame
			continue;
		}
		//else, must be in this anim!
		return animation;
	}

	//Not in ANY torsoAnim?  SHOULD NEVER HAPPEN
	//	assert(0);
	return -1;
}

int PM_ValidateAnimRange(const int startFrame, const int endFrame, const float animSpeed)
{
	//given a startframe and endframe, see if that lines up with any known animation
	const animation_t* animations = level.knownAnimFileSets[0].animations;

	for (int anim = 0; anim < MAX_ANIMATIONS; anim++)
	{
		if (animSpeed < 0)
		{
			//playing backwards
			if (animations[anim].firstFrame == endFrame)
			{
				if (animations[anim].numFrames + animations[anim].firstFrame == startFrame)
				{
					//Com_Printf( "valid reverse anim: %s\n", animTable[anim].name );
					return anim;
				}
			}
		}
		else
		{
			//playing forwards
			if (animations[anim].firstFrame == startFrame)
			{
				//This anim starts on this frame
				if (animations[anim].firstFrame + animations[anim].numFrames == endFrame)
				{
					//This anim ends on this frame
					//Com_Printf( "valid forward anim: %s\n", animTable[anim].name );
					return anim;
				}
			}
		}
		//else, must not be this anim!
	}

	//Not in ANY anim?  SHOULD NEVER HAPPEN
	Com_Printf("invalid anim range %d to %d, speed %4.2f\n", startFrame, endFrame, animSpeed);
	return -1;
}

/*
-------------------------
PM_TorsoAnimForFrame
Returns animNumber for current frame
-------------------------
*/
int PM_TorsoAnimForFrame(gentity_t* ent, const int torso_frame)
{
	//Must be a valid client
	if (ent->client == nullptr)
		return -1;

	//Must have a file index entry
	if (ValidAnimFileIndex(ent->client->clientInfo.animFileIndex) == qfalse)
		return -1;

	const animation_t* animations = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations;
	const int glaIndex = gi.G2API_GetAnimIndex(&ent->ghoul2[0]) ? 1 : 0; // offset -> GLA slot (item 355)

	for (int animation = 0; animation < LEGS_TURN1; animation++) //first legs only anim
	{
		if (animations[animation].glaIndex != glaIndex)
		{
			continue;
		}

		if (animations[animation].firstFrame > torso_frame)
		{
			//This anim starts after this frame
			continue;
		}

		if (animations[animation].firstFrame + animations[animation].numFrames < torso_frame)
		{
			//This anim ends before this frame
			continue;
		}
		//else, must be in this anim!
		return animation;
	}

	//Not in ANY torsoAnim?  SHOULD NEVER HAPPEN
	//	assert(0);
	return -1;
}

qboolean PM_FinishedCurrentLegsAnim(gentity_t* self)
{
	int junk = 0;
	float currentFrame = 0.0f, animSpeed = 0.0f;

	if (!self->client)
	{
		return qtrue;
	}

	gi.G2API_GetBoneAnimIndex(&self->ghoul2[self->playerModel], self->rootBone, cg.time ? cg.time : level.time,
		&currentFrame, &junk, &junk, &junk, &animSpeed, nullptr);
	const int cur_frame = floor(currentFrame);

	const int legs_anim = self->client->ps.legsAnim;
	const animation_t* animations = level.knownAnimFileSets[self->client->clientInfo.animFileIndex].animations;

	if (cur_frame >= animations[legs_anim].firstFrame + (animations[legs_anim].numFrames - 2))
	{
		return qtrue;
	}

	return qfalse;
}

/*
-------------------------
PM_HasAnimation
-------------------------
*/

qboolean PM_HasAnimation(const gentity_t* ent, const int animation)
{
	//Must be a valid client
	if (!ent || ent->client == nullptr)
		return qfalse;

	//must be a valid anim number
	if (animation < 0 || animation >= MAX_ANIMATIONS)
	{
		return qfalse;
	}
	//Must have a file index entry
	if (ValidAnimFileIndex(ent->client->clientInfo.animFileIndex) == qfalse)
		return qfalse;

	const animation_t* animations = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations;

	//No frames, no anim
	if (animations[animation].numFrames == 0)
		return qfalse;

	//Has the sequence
	return qtrue;
}

int PM_PickAnim(const gentity_t* self, const int minAnim, const int maxAnim)
{
	int anim = 0;
	int count = 0;

	if (!self)
	{
		return Q_irand(minAnim, maxAnim);
	}
#else
qboolean BG_HasAnimation(const int AnimIndex, const int animation);

int PM_PickAnim(const int self, const int minAnim, const int maxAnim)
{
	int anim = 0;
	int count = 0;
#endif

	do
	{
		anim = Q_irand(minAnim, maxAnim);
		count++;
#ifdef SP_GAME
	} while (!PM_HasAnimation(self, anim) && count < 1000);

	return anim;
}

/*
-------------------------
PM_AnimLength
-------------------------
*/

int PM_AnimLength(const int index, const animNumber_t anim)
{
	if (!ValidAnimFileIndex(index) || static_cast<int>(anim) < 0 || anim >= MAX_ANIMATIONS)
	{
		return 0;
	}
	return level.knownAnimFileSets[index].animations[anim].numFrames * abs(
		level.knownAnimFileSets[index].animations[anim].frameLerp);
}

/*
-------------------------
PM_SetLegsAnimTimer
-------------------------
*/
void BG_SetLegsAnimTimer(playerState_t* ps, int time)
{
	ps->legsAnimTimer = time;

	if (ps->legsAnimTimer < 0 && time != -1)
	{//Cap timer to 0 if was counting down, but let it be -1 if that was intentional.  NOTENOTE Yeah this seems dumb, but it mirrors SP.
		ps->legsAnimTimer = 0;
	}
}

void PM_SetLegsAnimTimer(gentity_t* ent, int* legsAnimTimer, const int time)
{
	*legsAnimTimer = time;

	if (*legsAnimTimer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional
		*legsAnimTimer = 0;
	}

	if (!*legsAnimTimer && ent && Q3_TaskIDPending(ent, TID_ANIM_LOWER))
	{
		//Waiting for legsAnimTimer to complete, and it just got set to zero
		if (!Q3_TaskIDPending(ent, TID_ANIM_BOTH))
		{
			//Not waiting for top
			Q3_TaskIDComplete(ent, TID_ANIM_LOWER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&ent->taskID[TID_ANIM_LOWER]); //Bottom is done, regardless
			if (!Q3_TaskIDPending(ent, TID_ANIM_UPPER))
			{
				//top is done and we're done
				Q3_TaskIDComplete(ent, TID_ANIM_BOTH);
			}
		}
	}
}

/*
-------------------------
PM_SetTorsoAnimTimer
-------------------------
*/

void PM_SetTorsoAnimTimer(gentity_t* ent, int* torsoAnimTimer, const int time)
{
	*torsoAnimTimer = time;

	if (*torsoAnimTimer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional
		*torsoAnimTimer = 0;
	}

	if (!*torsoAnimTimer && ent && Q3_TaskIDPending(ent, TID_ANIM_UPPER))
	{
		//Waiting for torsoAnimTimer to complete, and it just got set to zero
		if (!Q3_TaskIDPending(ent, TID_ANIM_BOTH))
		{
			//Not waiting for bottom
			Q3_TaskIDComplete(ent, TID_ANIM_UPPER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&ent->taskID[TID_ANIM_UPPER]); //Top is done, regardless
			if (!Q3_TaskIDPending(ent, TID_ANIM_LOWER))
			{
				//lower is done and we're done
				Q3_TaskIDComplete(ent, TID_ANIM_BOTH);
			}
		}
	}
}

void PM_SaberStartTransAnim(const int saberAnimLevel, const int anim, float* animSpeed, const gentity_t* gent, const int fatigued)
{
	// Double jump: its forward flip plays twice as fast (bg_pmove.cpp PM_CheckDoubleJump)
	extern qboolean pm_doubleJumpFlipAnim;
	if (anim == BOTH_FLIP_F && pm_doubleJumpFlipAnim)
	{
#else
	} while (!BG_HasAnimation(self, anim) && count < 1000);

	if (count == 1000)
	{
		//guess we just don't have a death anim then.
		return -1;
	}

	return anim;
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
qboolean PM_BounceAnim(int anim);

void PM_SaberStartTransAnim(const int clientNum, const int saberAnimLevel, const int weapon, const int anim, float* animSpeed, const int fatigued)
{
	// Double jump: its forward flip plays twice as fast (bg_pmove.c PM_CheckDoubleJump, FLAG_DOUBLEJUMPFLIP)
	if (anim == BOTH_FLIP_F && fatigued & 1 << FLAG_DOUBLEJUMPFLIP)
	{
#endif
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
#ifdef SP_GAME
	// SS_BLASTER (Kyle): its top-to-bottom attack is BOTH_PULL_IMPALE_STAB, which holds the stab pose a long time; it
	// plays faster (item 318). No return: the saber speeds below still apply.
	if (anim == BOTH_PULL_IMPALE_STAB && saberAnimLevel == SS_BLASTER)
	{
#else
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
#endif
		*animSpeed *= SABERBLASTER_IMPALE_STAB_SPEED;
	}
	char buf[128] = { 0 };

	// Read global saber animation speed multiplier
	SHR_Cvar_VariableStringBuffer("g_saberAnimSpeed", buf, sizeof buf);
#ifdef SP_GAME
	const float saberanimscale = atof(buf);

	// Only sabers use this system
	if (!gent || !gent->client || gent->client->ps.weapon != WP_SABER)
	{
#else
	const float saberanimscale = buf[0] && atof(buf) > 0.0f ? atof(buf) : 1.0f;

	// Only sabers use this system
	if (weapon != WP_SABER)
	{
#endif
		return;
	}

	//======================================================================
	// 1. Base JKA speeds for all modes
	//======================================================================
	if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_ROLL_STAB))
	{
#ifdef SP_GAME
		if (g_saberAnimSpeed->value != 1.0f)
		{
			*animSpeed *= g_saberAnimSpeed->value;
		}
		else
		{
			// Saber 0
			if (gent->client->ps.saber[0].animSpeedScale != 1.0f)
			{
				*animSpeed *= gent->client->ps.saber[0].animSpeedScale;
			}

			// Saber 1 (dual)
			if (gent->client->ps.dualSabers &&
				gent->client->ps.saber[1].animSpeedScale != 1.0f)
			{
				*animSpeed *= gent->client->ps.saber[1].animSpeedScale;
			}
		}
	}

	//======================================================================
	// 2. Scepter dual-saber special case
	//======================================================================
	if (gent->client->ps.stats[STAT_WEAPONS] & 1 << WP_SCEPTER &&
		gent->client->ps.dualSabers &&
		saberAnimLevel == SS_DUAL &&
		gent->weaponModel[1])
	{
		if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_H7_S7_BR))
		{
			*animSpeed *= 0.75f;
		}
	}

	//======================================================================
	// 3. Rage recovery slows animations
	//======================================================================
	if (gent->client->ps.forceRageRecoveryTime > level.time)
	{
		if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_H1_S1_BR))
		{
			*animSpeed *= 0.75f;
		}
	}

	//======================================================================
	// 4. Civilian NPCs have slower fast attacks
	//======================================================================
	else if (gent->NPC && gent->NPC->rank == RANK_CIVILIAN)
	{
		if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_R1_TR_S1))
		{
			const qboolean isSpin = PM_SpinningSaberAnim(anim) ? qtrue : qfalse;

			if (!isSpin)
			{
				*animSpeed *= 0.75f;
			}
			return;
		}
	}

	//======================================================================
	// 5. Lance / Trident saber types slow fast attacks
	//======================================================================
	else if (gent->client &&
		(gent->client->ps.saber[0].type == SABER_LANCE ||
			gent->client->ps.saber[0].type == SABER_TRIDENT))
	{
		if (BG_InAnimRange(anim, BOTH_A1_T__B_, BOTH_R1_TR_S1))
		{
			const qboolean isSpin = PM_SpinningSaberAnim(anim) ? qtrue : qfalse;

			if (!isSpin)
			{
				*animSpeed *= 0.75f;
			}
			return;
#else
		const saberInfo_t* gent = BG_MySaber(clientNum, 0);

		if (gent && gent->animSpeedScale != 1.0f)
		{
			*animSpeed *= gent->animSpeedScale;
		}

		gent = BG_MySaber(clientNum, 1);

		if (gent && gent->animSpeedScale != 1.0f)
		{
			*animSpeed *= gent->animSpeedScale;
#endif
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
		// 6B. Fatigue: Slow Bounce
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
		// 6C. Fatigue: Old Slow Bounce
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
		// 6D. Fatigue: Parried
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
		// 6E. Fatigue: Blocked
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
		// 6F. Fatigue: Massive Bounce
		//==============================================================
		else if ((fatigued & (1 << FLAG_MBLOCKBOUNCE)) != 0)
		{
			const qboolean isMassive = PM_SaberInMassiveBounce(anim) ? qtrue : qfalse;

			if (isMassive)
			{
				*animSpeed *= 0.5f;
			}
		}

#ifdef SP_GAME
		//==============================================================
		// 6H. Yoda special case
		//==============================================================
		else if (gent->client && gent->client->NPC_class == CLASS_YODA)
		{
			*animSpeed *= 1.25f;
		}
#endif

		//==============================================================
		// 6I. Saber style scaling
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

#ifdef SP_GAME
	// Riposte (g_saberPerfectParry, 2026-11-09): the riposte swing after a perfect parry plays 15% faster
	// (saberRiposteTime < 0 while it runs, set in PM_SetSaberMove)
	if (gent->client->ps.saberRiposteTime < 0 && -gent->client->ps.saberRiposteTime > level.time
		&& g_saberPerfectParry && g_saberPerfectParry->integer)
	{
		*animSpeed *= 1.15f;
	}
}

extern qboolean player_locked;
extern qboolean PlayerAffectedByStasis();
extern qboolean MatrixMode;

float PM_GetTimeScaleMod(const gentity_t* gent)
{
	if (g_timescale->value)
	{
		if (!MatrixMode
			&& gent->client->ps.legsAnim != BOTH_FORCELONGLEAP_START
			&& gent->client->ps.legsAnim != BOTH_FORCELONGLEAP_ATTACK
			&& gent->client->ps.legsAnim != BOTH_FORCELONGLEAP_LAND
			&& gent->client->ps.legsAnim != BOTH_FORCEJUMPDASH_START
			&& gent->client->ps.legsAnim != BOTH_FORCEJUMPDASH_ATTACK
			&& gent->client->ps.legsAnim != BOTH_FORCEJUMPDASH_LAND)
		{
			if (gent && gent->s.clientNum == 0 && !player_locked && !PlayerAffectedByStasis() && gent->client->ps.
				forcePowersActive & 1 << FP_SPEED)
			{
				return 1.0 / g_timescale->value;
			}
			if (gent && gent->client && gent->client->ps.forcePowersActive & 1 << FP_SPEED)
			{
				return 1.0 / g_timescale->value;
			}
		}
	}
	return 1.0f;
}

/*
-------------------------
PM_SetAnimFinal
-------------------------
*/
// The walk/run playback speed follows the measured move speed (g_noFootSlide), which changes a little
// on every pmove. Re-setting the anim for every tiny change restarted it from its current frame with the
// start time rounded to whole milliseconds: at high frame rates (300+ fps, one player pmove every 2-3 ms)
// the player's walk/run anims crawled, jittered or stuck. Only a change of more than 5% re-sets it now.
static bool PM_AnimSpeedUnchanged(const float playing, const float wanted)
{
	if (playing == wanted)
	{
		return true;
	}
	return fabsf(playing - wanted) <= 0.05f * fabsf(wanted);
}

// Dying in water (DH 2026-10-25): BOTH_DEATH19, played 25% slower (PM_SetAnimFinal); the body floats from its frame
// 20 (bg_pmove PM_WaterMove) and ragdolls from its frame 45 (G_RagDoll). Returns how many of its frames have played,
// or -1 when the legs are not in it.
float PM_WaterDeathFrame(const gentity_t* gent)
{
	if (!gent || !gent->client || gent->client->ps.legsAnim != BOTH_DEATH19 || !ValidAnimFileIndex(gent->client->clientInfo.animFileIndex))
	{
		return -1.0f;
	}
	const animation_t& a = level.knownAnimFileSets[gent->client->clientInfo.animFileIndex].animations[BOTH_DEATH19];
	const float msPerFrame = fabsf(a.frameLerp) / 0.75f;
	if (msPerFrame <= 0.0f)
	{
		return -1.0f;
	}
	return (a.numFrames - 1) - gent->client->ps.legsAnimTimer / msPerFrame;
}
// The frame of the first right-foot step event (AEV_FOOTSTEP, right foot) of the legs events of a character's
// animation set within the frames first .. end - 1 of one GLA, or -1
static int PM_RightFootStepFrame(const gentity_t* gent, const int first, const int end, const int gla_index)
{
	const int file_index = gent->client->clientInfo.animFileIndex;
	if (file_index < 0 || file_index >= level.numKnownAnimFileSets)
	{
		return -1;
	}
	const animFileSet_t& set = level.knownAnimFileSets[file_index];
	int best = -1;
	for (int i = 0; i < set.legsAnimEventCount && i < MAX_ANIM_EVENTS; i++)
	{
		const animevent_t& e = set.legsAnimEvents[i];
		if (e.eventType == AEV_FOOTSTEP && e.glaIndex == gla_index && e.keyFrame >= first && e.keyFrame < end
			&& (e.eventData[AED_FOOTSTEP_TYPE] == FOOTSTEP_R || e.eventData[AED_FOOTSTEP_TYPE] == FOOTSTEP_HEAVY_R)
			&& (best < 0 || e.keyFrame < best))
		{
			best = e.keyFrame;
		}
	}
	return best;
}

// (MD team) Until when a bone's blend into a new anim runs, per entity (legs = the root bone, torso = lower_lumbar).
// Ghoul2 drops a running blend whenever the anim is set again without BONE_ANIM_BLEND; PM_SetAnimFinal does not set
// the same anim again (a speed change, a frame sync) before this time.
static int pm_legsBlendEnd[MAX_GENTITIES];
static int pm_torsoBlendEnd[MAX_GENTITIES];

// Modern ledge grab, the mantle (bg_pmove.cpp PM_CheckMantle): the pull up is entered part way through its clip. Set
// to 0..1 around the PM_SetAnim call, the anim starts that far through; -1 (always, but for that call): from its start.
float pm_setAnimStartQ = -1.0f;

extern qboolean BG_InDeathAnim(int anim);
extern qboolean BG_LedgePullAnim(int anim);
extern qboolean BG_LedgeSetClimbAnim(int anim);
extern int BG_LedgeSetBlend(int old_anim, int new_anim);
extern float BG_LedgeAnimSpeed(const gentity_t* gent, int anim);

void PM_SetAnimFinal(int* torso_anim, int* legs_anim, const int setAnimParts, int anim, const int setAnimFlags,
	int* torso_anim_timer,
	int* legs_anim_timer, gentity_t* gent, int blendTime) // default blendTime=350
{
	// BASIC SETUP AND SAFETY CHECKING
	//=================================

	// If It Is A Busted Entity, Don't Do Anything Here.
	//---------------------------------------------------
	if (!gent || !gent->client)
	{
		return;
	}

	// SJE 2026-12-03: the model group's own version of this anim (game/bg_modelanims.h BG_ModelAnim: Yoda, Vader, Cal,
	// battle droids ...), when the model has it
	if (anim >= 0 && anim < MAX_ANIMATIONS && BG_ModelAnimRemapped(anim)
		&& gent->playerModel >= 0 && gent->ghoul2.size() > gent->playerModel)
	{
		const int model_anim = BG_ModelAnim(gent->ghoul2[gent->playerModel].mFileName, anim);
		if (model_anim >= 0 && PM_HasAnimation(gent, model_anim))
		{
			anim = model_anim;
		}
	}

	// Make Sure This Character Has Such An Anim And A Model
	//-------------------------------------------------------
	if (anim < 0 || anim >= MAX_ANIMATIONS || !ValidAnimFileIndex(gent->client->clientInfo.animFileIndex))
	{
#ifndef FINAL_BUILD
		if (g_AnimWarning->integer)
		{
			if (anim < 0 || anim >= MAX_ANIMATIONS)
			{
				gi.Printf(S_COLOR_RED"PM_SetAnimFinal: Invalid Anim Index (%d)!\n", anim);
			}
			else
			{
				gi.Printf(S_COLOR_RED"PM_SetAnimFinal: Invalid Anim File Index (%d)!\n", gent->client->clientInfo.animFileIndex);
			}
		}
#endif
		return;
	}

	// Get Global Time Properties
	//----------------------------
	float time_scale_mod = PM_GetTimeScaleMod(gent);
	const int actual_time = cg.time ? cg.time : level.time;
	const animation_t* animations = level.knownAnimFileSets[gent->client->clientInfo.animFileIndex].animations;
	const animation_t& cur_anim = animations[anim];

	// Make Sure This Character Has Such An Anim And A Model
	//-------------------------------------------------------
	if (animations[anim].numFrames == 0)
	{
#ifndef FINAL_BUILD
		static int	LastAnimWarningNum = 0;
		if (LastAnimWarningNum != anim)
		{
			if ((cg_debugAnim.integer == 3) ||												// 3 = do everyone
				(cg_debugAnim.integer == 1 && gent->s.number == 0) ||							// 1 = only the player
				(cg_debugAnim.integer == 2 && gent->s.number != 0) ||							// 2 = only everyone else
				(cg_debugAnim.integer == 4 && gent->s.number != cg_debugAnimTarget.integer))	// 4 = specific entnum
			{
				gi.Printf(S_COLOR_RED"PM_SetAnimFinal: Anim %s does not exist in this model (%s)!\n", animTable[anim].name, gent->NPC_type);
			}
		}
		LastAnimWarningNum = anim;
#endif
		return;
	}

	// If It's Not A Ghoul 2 Model, Just Remember The Anims And Stop, Because Everything Beyond This Is Ghoul2
	//---------------------------------------------------------------------------------------------------------
	if (!gi.G2API_HaveWeGhoul2Models(gent->ghoul2))
	{
		if (setAnimParts & SETANIM_TORSO)
		{
			*torso_anim = anim;
		}
		if (setAnimParts & SETANIM_LEGS)
		{
			*legs_anim = anim;
		}
		return;
	}

	// Lower Offensive Skill Slows Down The Saber Start Attack Animations
	//--------------------------------------------------------------------
	PM_SaberStartTransAnim(gent->client->ps.saberAnimLevel, anim, &time_scale_mod, gent, gent->userInt3);

	time_scale_mod *= BG_LedgeAnimSpeed(gent, anim); // quicker on a ledge with Force Jump 2 or more

	// dying in water: the death anim plays 25% slower, then the body ragdolls and floats (DH 2026-10-25)
	if (gent->health <= 0 && gent->waterlevel >= 2 && BG_InDeathAnim(anim))
	{
		time_scale_mod *= 0.75f;
	}

	// SETUP VALUES FOR INCOMMING ANIMATION
	//======================================
	const bool anim_foot_move = PM_WalkingAnim(anim) || PM_RunningAnim(anim) || anim == BOTH_CROUCH1WALK || anim ==
		BOTH_CROUCH1WALKBACK;
	const bool anim_holdless = (setAnimFlags & SETANIM_FLAG_HOLDLESS) != 0;
	const bool anim_hold = (setAnimFlags & SETANIM_FLAG_HOLD) != 0;
	const bool anim_restart = (setAnimFlags & SETANIM_FLAG_RESTART) != 0;
	const bool anim_pace = (setAnimFlags & SETANIM_FLAG_PACE) != 0;
	const bool anim_override = (setAnimFlags & SETANIM_FLAG_OVERRIDE) != 0;
	const bool anim_sync = g_synchSplitAnims->integer != 0 && !anim_restart && !anim_pace;
	float anim_current = -1.0f;
	float animSpeed = 50.0f / cur_anim.frameLerp * time_scale_mod;
	// animSpeed is 1.0 if the frameLerp (ms/frame) is 50 (20 fps).
	const float anim_fps = abs(cur_anim.frameLerp);
	const auto anim_dur_m_sec = static_cast<int>((cur_anim.numFrames - 1) * anim_fps / time_scale_mod);
	const int anim_hold_m_sec = anim_holdless && time_scale_mod == 1.0f
		? (anim_dur_m_sec > 1 ? anim_dur_m_sec - 1 : anim_fps)
		: anim_dur_m_sec;
	int anim_flags = cur_anim.loopFrames != -1 ? BONE_ANIM_OVERRIDE_LOOP : BONE_ANIM_OVERRIDE_FREEZE;
	int anim_start = cur_anim.firstFrame;
	int anim_end = cur_anim.firstFrame + animations[anim].numFrames;

	// modern ledge grab: the pull up's last frame is drawn where the next stand pose is (cg_players.cpp
	// CG_LedgeClimbOffset), a blend from it would slide the body back over the ledge (MD9 f0b67d6 / 47294ae)
	extern cvar_t* g_ledgeGrabModern;
	// (a climb of the two ledge sets ends on its origin, crouched or standing: that one blends)
	if (g_ledgeGrabModern && g_ledgeGrabModern->integer && setAnimParts & SETANIM_LEGS && BG_LedgePullAnim(*legs_anim)
		&& !BG_LedgeSetClimbAnim(*legs_anim) && !BG_LedgePullAnim(anim))
	{
		blendTime = 0;
	}
	// the two ledge sets: longer blends where 100 msec show a jump (the old grab's end to the WALL hang pose, the FREE
	// set's clips, out of a climb)
	if (setAnimParts & SETANIM_LEGS && blendTime > 0 && BG_LedgeSetBlend(*legs_anim, anim) > blendTime)
	{
		blendTime = BG_LedgeSetBlend(*legs_anim, anim);
	}

	// If We Have A Blend Timer, Add The Blend Flag
	//----------------------------------------------
	if (blendTime > 0)
	{
		anim_flags |= BONE_ANIM_BLEND;
	}

	// If Animation Is Going Backwards, Swap Last And First Frames
	//-------------------------------------------------------------
	if (animSpeed < 0.0f)
	{
#if 0
		if (g_AnimWarning->integer == 1)
		{
			if (animFlags & BONE_ANIM_OVERRIDE_LOOP)
			{
				gi.Printf(S_COLOR_YELLOW"PM_SetAnimFinal: WARNING: Anim (%s) looping backwards!\n", animTable[anim].name);
			}
		}
#endif

		const int temp = anim_end;
		anim_end = anim_start;
		anim_start = temp;
		blendTime = 0;
	}

	// If The Animation Is Walking Or Running, Attempt To Scale The Playback Speed To Match
	//--------------------------------------------------------------------------------------
	// Not when standing still: a walk/run anim started on a stationary entity is a scripted pose (e.g. JKO
	// cinematic27 sets BOTH_WALK1TALKCOMM1 with an infinite hold before Kyle starts walking). Scaling by a
	// resultspeed of 0 froze it at 1% speed for the whole hold, so he slid along in one frame.
	if (g_noFootSlide->integer
		&& anim_foot_move
		&& (gent->resultspeed >= 1.0f || !in_camera)
		&& animSpeed >= 0.0f
		//FIXME: either read speed from animation.cfg or only do this for NPCs
		//for whom we've specifically determined the proper numbers!
		&& gent->client->NPC_class != CLASS_HOWLER
		&& gent->client->NPC_class != CLASS_WAMPA
		&& gent->client->NPC_class != CLASS_GONK
		&& gent->client->NPC_class != CLASS_GLIDER
		&& gent->client->NPC_class != CLASS_SAND_CREATURE
		&& gent->client->NPC_class != CLASS_MOUSE
		&& gent->client->NPC_class != CLASS_MINEMONSTER
		&& gent->client->NPC_class != CLASS_PROBE
		&& gent->client->NPC_class != CLASS_BARTENDER
		&& gent->client->NPC_class != CLASS_PROTOCOL
		&& gent->client->NPC_class != CLASS_R2D2
		&& gent->client->NPC_class != CLASS_R5D2
		&& gent->client->NPC_class != CLASS_SEEKER
		// the mark2 droid's kneeling down and getting up use the run start / stop slots: no run, it stands while they
		// play, so they played at 1% speed (a kneel of 115 seconds)
		&& !(gent->client->NPC_class == CLASS_MARK2 && (anim == BOTH_RUN1START || anim == BOTH_RUN1STOP)))
	{
		const bool walking = !!PM_WalkingAnim(anim);
		const bool has_dual = gent->client->ps.saberAnimLevel == SS_DUAL;
		const bool has_staff = gent->client->ps.saberAnimLevel == SS_STAFF;
		float move_speed_of_anim = 0.0f;

		if (anim == BOTH_CROUCH1WALK || anim == BOTH_CROUCH1WALKBACK)
		{
			move_speed_of_anim = 75.0f;
		}
		else
		{
			if (gent->client->NPC_class == CLASS_HAZARD_TROOPER)
			{
				move_speed_of_anim = 50.0f;
			}
			else if (gent->client->NPC_class == CLASS_RANCOR)
			{
				move_speed_of_anim = 173.0f;
			}
			else
			{
				if (walking)
				{
					if (has_dual || has_staff)
					{
						move_speed_of_anim = 100.0f;
					}
					else
					{
						move_speed_of_anim = 50.0f;
					}
				}
				else
				{
					if (has_staff)
					{
						move_speed_of_anim = 250.0f;
					}
					else
					{
						move_speed_of_anim = 150.0f;
					}
				}
			}
		}

		animSpeed *= gent->resultspeed / move_speed_of_anim;
		if (animSpeed < 0.01f)
		{
			animSpeed = 0.01f;
		}

		// Make Sure Not To Play Too Fast An Anim
		//----------------------------------------
		const float max_playback_speed = 1.5f * time_scale_mod;
		if (animSpeed > max_playback_speed)
		{
			animSpeed = max_playback_speed;
		}
	}

	// GET VALUES FOR EXISTING BODY ANIMATION
	//==========================================
	float body_speed = 0.0f;
	float body_current = 0.0f;
	int body_start = 0;
	int body_end = 0;
	int body_flags = 0;
	const int body_anim = *legs_anim;
	const int body_bone = gent->rootBone;
	const bool body_timer_on = *legs_anim_timer > 0 || *legs_anim_timer == -1;
	bool body_play = setAnimParts & SETANIM_LEGS && body_bone != -1 && (anim_override || !body_timer_on);
	const bool body_animating = !!gi.G2API_GetBoneAnimIndex(&gent->ghoul2[gent->playerModel], body_bone, actual_time,
		&body_current, &body_start, &body_end, &body_flags,
		&body_speed,
		nullptr);
	const bool body_on_anim_now = body_animating && body_anim == anim && body_start == anim_start && body_end ==
		anim_end;
	bool body_match_tors_frame = false;

	// GET VALUES FOR EXISTING TORSO ANIMATION
	//===========================================
	float tors_speed = 0.0f;
	float tors_current = 0.0f;
	int tors_start = 0;
	int tors_end = 0;
	int tors_flags = 0;
	const int tors_anim = *torso_anim;
	const int tors_bone = gent->lowerLumbarBone;
	const bool tors_timer_on = *torso_anim_timer > 0 || *torso_anim_timer == -1;
	bool tors_play = gent->client->NPC_class != CLASS_RANCOR && setAnimParts & SETANIM_TORSO && tors_bone != -1 && (
		anim_override || !tors_timer_on);
	// Dark Stasis: the cast throw owns the torso until it is over, nothing cuts it short (2026-10-27, DH)
	if (tors_play && tors_anim == BOTH_SUPERPUSH && anim != BOTH_SUPERPUSH && *torso_anim_timer > 0
		&& gent->client->ps.forcePowersActive & 1 << FP_DARK_STASIS && gent->health > 0)
	{
		tors_play = false;
	}
	const bool tors_animating = !!gi.G2API_GetBoneAnimIndex(&gent->ghoul2[gent->playerModel], tors_bone, actual_time,
		&tors_current, &tors_start, &tors_end, &tors_flags,
		&tors_speed,
		nullptr);
	const bool tors_on_anim_now = tors_animating && tors_anim == anim && tors_start == anim_start && tors_end ==
		anim_end;
	bool tors_match_body_frame = false;

	// APPLY SYNC TO TORSO
	//=====================
	if (anim_sync && tors_play && !body_play && body_on_anim_now && (!tors_on_anim_now || tors_current != body_current))
	{
		tors_match_body_frame = true;
		anim_current = body_current;
	}
	if (anim_sync && body_play && !tors_play && tors_on_anim_now && (!body_on_anim_now || body_current != tors_current))
	{
		body_match_tors_frame = true;
		anim_current = tors_current;
	}

	// If Already Doing These Exact Parameters, Then Don't Play
	//----------------------------------------------------------
	// (MD team) ... nor while the blend into it still runs (see PM_BlendRunning)
	const int blend_ent = gent->s.number;
	if (!anim_restart && !in_camera && blend_ent >= 0 && blend_ent < MAX_GENTITIES)
	{
		if (tors_play && tors_on_anim_now && actual_time < pm_torsoBlendEnd[blend_ent])
		{
			tors_play = false;
		}
		if (body_play && body_on_anim_now && actual_time < pm_legsBlendEnd[blend_ent])
		{
			body_play = false;
		}
	}
	if (!anim_restart && !anim_pace)
	{
		tors_play &= !(tors_on_anim_now && PM_AnimSpeedUnchanged(tors_speed, animSpeed) && !tors_match_body_frame);
		body_play &= !(body_on_anim_now && PM_AnimSpeedUnchanged(body_speed, animSpeed) && !body_match_tors_frame);
	}

#ifndef FINAL_BUILD
	if ((cg_debugAnim.integer == 3) ||												// 3 = do everyone
		(cg_debugAnim.integer == 1 && gent->s.number == 0) ||							// 1 = only the player
		(cg_debugAnim.integer == 2 && gent->s.number != 0) ||							// 2 = only everyone else
		(cg_debugAnim.integer == 4 && gent->s.number != cg_debugAnimTarget.integer)) 	// 4 = specific entnum
	{
		if (body_play || tors_play) // 2026-11-10: old names (bodyPlay, torsPlay, actualTime) here broke any build without FINAL_BUILD
		{
			const char* entName = gent->targetname;
			const char* location;

			// Select Entity Name
			//--------------------
			if (!entName || !entName[0])
			{
				entName = gent->NPC_targetname;
			}
			if (!entName || !entName[0])
			{
				entName = gent->NPC_type;
			}
			if (!entName || !entName[0])
			{
				entName = gent->classname;
			}
			if (!entName || !entName[0])
			{
				entName = "UNKNOWN";
			}

			// Select Play Location
			//----------------------
			if (body_play && tors_play)
			{
				location = "BOTH ";
			}
			else if (body_play)
			{
				location = "LEGS ";
			}
			else
			{
				location = "TORSO";
			}

			// Print It!
			//-----------
			Com_Printf("[%10d] ent[%3d-%18s] %s anim[%3d] - %s\n",
				actual_time,
				gent->s.number,
				entName,
				location,
				anim,
				animTable[anim].name);
		}
	}
#endif

#ifdef _DEBUG
	// d_animLog 1 (Debug builds only, 2026-11-03): the anims the player (and entity d_animLogEnt) start on the legs /
	// torso, in the same lines as MP's d_animLog (bg_panimate.c BG_AnimLog), to compare SP and MP. No gameplay change.
	if (d_animLog && d_animLog->integer && (body_play || tors_play)
		&& (gent->s.number == 0 || gent->s.number == d_animLogEnt->integer) && anim >= 0 && anim < MAX_ANIMATIONS)
	{
		Com_Printf("ANIMLOG %8d ent %3d %-5s %4d %s\n", actual_time, gent->s.number,
			body_play && tors_play ? "BOTH" : body_play ? "LEGS" : "TORSO", anim, animTable[anim].name);
	}
#endif

	// the mantle: this anim starts part way through its clip (pm_setAnimStartQ)
	if (pm_setAnimStartQ >= 0.0f)
	{
		if (animSpeed > 0.0f && anim_end - anim_start > 1)
		{
			anim_current = static_cast<float>(anim_start) + pm_setAnimStartQ * static_cast<float>(anim_end - anim_start - 1);
		}
		pm_setAnimStartQ = -1.0f;
	}

	bool tors_blend_running = false, legs_blend_running = false;
	// PLAY ON THE TORSO
	//========================
	if (tors_play)
	{
		// from one walk / run cycle into another: as slowly as the legs (g_gaitBlend)
		if (g_gaitBlend && g_gaitBlend->integer > blendTime && !in_camera && tors_animating && tors_anim != anim && !anim_restart
			&& tors_anim >= 0 && tors_anim < MAX_ANIMATIONS && anim_foot_move && (PM_WalkingAnim(tors_anim) || PM_RunningAnim(tors_anim)))
		{
			blendTime = g_gaitBlend->integer;
		}
		if (g_gaitBlendSide && g_gaitBlendSide->integer > blendTime && !in_camera && tors_animating && !anim_restart
			&& PM_SideStepReversal(tors_anim, anim))
		{
			blendTime = g_gaitBlendSide->integer;
		}
		// ... and the cycle it comes from runs on during the blend (g_gaitBlendRunning)
		tors_blend_running = g_gaitBlendRunning && g_gaitBlendRunning->integer && !in_camera && tors_animating && tors_anim != anim
			&& !anim_restart && tors_anim >= 0 && tors_anim < MAX_ANIMATIONS && anim_foot_move
			&& (PM_WalkingAnim(tors_anim) || PM_RunningAnim(tors_anim));
		*torso_anim = anim;
		const float old_anim_current = anim_current;
		if (anim_current != body_current && tors_on_anim_now && !anim_restart && !anim_pace && !tors_match_body_frame)
		{
			anim_current = tors_current;
		}

		gi.G2API_SetAnimIndex(&gent->ghoul2[gent->playerModel],
			G_AnimGLAOffset(gent->client->clientInfo.animFileIndex, cur_anim.glaIndex)); // item 355
		if (!(tors_on_anim_now && !anim_restart) && anim_flags & BONE_ANIM_BLEND && blend_ent >= 0 && blend_ent < MAX_GENTITIES)
		{
			pm_torsoBlendEnd[blend_ent] = actual_time + blendTime;
		}
		gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], tors_bone,
			anim_start,
			anim_end,
			PM_BlendRunningFlags(tors_on_anim_now && !anim_restart && !anim_pace ? anim_flags & ~BONE_ANIM_BLEND : anim_flags, tors_blend_running),
			animSpeed,
			actual_time,
			anim_current,
			blendTime);

		if (gent->motionBone != -1)
		{
			gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], gent->motionBone,
				anim_start,
				anim_end,
				PM_BlendRunningFlags(tors_on_anim_now && !anim_restart && !anim_pace ? anim_flags & ~BONE_ANIM_BLEND : anim_flags, tors_blend_running),
				animSpeed,
				actual_time,
				anim_current,
				blendTime);
		}

		anim_current = old_anim_current;

		// If This Animation Is To Be Locked And Held, Calculate The Duration And Set The Timer
		//--------------------------------------------------------------------------------------
		if (anim_hold || anim_holdless)
		{
			PM_SetTorsoAnimTimer(gent, torso_anim_timer, anim_hold_m_sec);
		}
	}

	// PLAY ON THE WHOLE BODY
	//========================
	if (body_play)
	{
		*legs_anim = anim;

		if (body_on_anim_now && !anim_restart && !anim_pace && !body_match_tors_frame)
		{
			anim_current = body_current;
		}
		// 2026-11-15 (DH): going from one walk / run cycle to another keeps the step it was at. A new cycle always
		// started on its first frame, so when walk and run swapped every few frames (holding walk on a controller)
		// the legs restarted over and over and stood frozen while the character moved (protocol droid player).
		else if (!anim_restart && !anim_pace && !body_match_tors_frame && body_animating && anim_foot_move
			&& cur_anim.loopFrames != -1 && body_anim != anim && (PM_WalkingAnim(body_anim) || PM_RunningAnim(body_anim))
			&& body_end - body_start > 1 && anim_end - anim_start > 1)
		{
			float cycle = (body_current - static_cast<float>(body_start)) / static_cast<float>(body_end - body_start);
			if (cycle < 0.0f || cycle >= 1.0f)
			{
				cycle = 0.0f;
			}
			// ... at the same point of the step: as far after the new cycle's right-foot step as the old one was after its
			// own (g_gaitFootMatch; the cycles put their steps at different places - by share the feet jumped to another
			// step at every change between forward, backward and sideways)
			if (g_gaitFootMatch && g_gaitFootMatch->integer && !in_camera && animations[body_anim].glaIndex == cur_anim.glaIndex)
			{
				const int old_step = PM_RightFootStepFrame(gent, body_start, body_end, cur_anim.glaIndex);
				const int new_step = PM_RightFootStepFrame(gent, anim_start, anim_end, cur_anim.glaIndex);
				if (old_step >= 0 && new_step >= 0)
				{
					cycle = (body_current - static_cast<float>(old_step)) / static_cast<float>(body_end - body_start)
						+ static_cast<float>(new_step - anim_start) / static_cast<float>(anim_end - anim_start);
					cycle -= floorf(cycle);
				}
			}
			// ... and the legs blend into it over g_gaitBlend ms (a leg animation blends in 100 ms: between two cycles that
			// read as a cut - the legs jumped from forward to sideways while the upper body turned smoothly)
			if (g_gaitBlend && g_gaitBlend->integer > blendTime && !in_camera)
			{
				blendTime = g_gaitBlend->integer;
			}
			// ... and from a side step into the one to the other side more slowly: the hips turn round (g_gaitBlendSide)
			if (g_gaitBlendSide && g_gaitBlendSide->integer > blendTime && !in_camera && PM_SideStepReversal(body_anim, anim))
			{
				blendTime = g_gaitBlendSide->integer;
			}
			// ... and the cycle it comes from runs on during the blend (g_gaitBlendRunning)
			legs_blend_running = g_gaitBlendRunning && g_gaitBlendRunning->integer && !in_camera;
			anim_current = static_cast<float>(anim_start) + cycle * static_cast<float>(anim_end - anim_start);
		}

		gi.G2API_SetAnimIndex(&gent->ghoul2[gent->playerModel],
			G_AnimGLAOffset(gent->client->clientInfo.animFileIndex, cur_anim.glaIndex)); // item 355
		if (!(body_on_anim_now && !anim_restart) && anim_flags & BONE_ANIM_BLEND && blend_ent >= 0 && blend_ent < MAX_GENTITIES)
		{
			pm_legsBlendEnd[blend_ent] = actual_time + blendTime;
		}
		gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], body_bone,
			anim_start,
			anim_end,
			PM_BlendRunningFlags(body_on_anim_now && !anim_restart && !anim_pace ? anim_flags & ~BONE_ANIM_BLEND : anim_flags, legs_blend_running),
			animSpeed,
			actual_time,
			anim_current,
			blendTime);

		// If This Animation Is To Be Locked And Held, Calculate The Duration And Set The Timer
		//--------------------------------------------------------------------------------------
		if (anim_hold || anim_holdless)
		{
			PM_SetLegsAnimTimer(gent, legs_anim_timer, anim_hold_m_sec);
		}
	}

	// PRINT SOME DEBUG TEXT OF EXISTING VALUES
	//==========================================
}

// 2026-11-15 (DH): a walk / run cycle this model doesn't have becomes its plain one. Models with a skeleton of their
// own (the protocol droid: WALK1 / RUN1 and few others) were given saber, staff, dual, pistol... walk and run anims
// they lack; PM_SetAnimFinal skips those, so the old anim stayed (a protocol droid player with the saber out slid
// along in the stand pose). Only walk / run anims change, and only when missing.
static int PM_MoveAnimFallback(const gentity_t* ent, const int anim)
{
	if (!ent || !ent->client || anim < 0 || anim >= MAX_ANIMATIONS
		|| !(PM_WalkingAnim(anim) || PM_RunningAnim(anim)) || PM_HasAnimation(ent, anim))
	{
		return anim;
	}
	const bool back = strstr(animTable[anim].name, "BACK") != nullptr;
	const int walk[] = { back ? BOTH_WALKBACK1 : BOTH_WALK1, BOTH_WALK1 };
	const int run[] = { back ? BOTH_RUNBACK1 : BOTH_RUN1, BOTH_RUN1, BOTH_WALK1 };
	const int* list = PM_RunningAnim(anim) ? run : walk;
	const int count = PM_RunningAnim(anim) ? 3 : 2;
	for (int i = 0; i < count; i++)
	{
		if (PM_HasAnimation(ent, list[i]))
		{
			return list[i];
		}
	}
	return anim;
}

extern qboolean pm_gunStanceTorsoLock; // bg_pmove.cpp: PM_TorsoAnimation runs for its flags only (g_gunStance)
void PM_SetAnim(const pmove_t* pm, int setAnimParts, int anim, const int setAnimFlags, const int blendTime)
{
	if (pm_gunStanceTorsoLock)
	{
		return; // the gun stance holds both halves (PM_GunStance) (MD9 PR #27)
	}
	anim = PM_MoveAnimFallback(pm->gent, anim);

	if (pm->ps->pm_type >= PM_DEAD)
	{
		//FIXME: sometimes we'll want to set anims when your dead... twitches, impacts, etc.
		return;
	}

	if (pm->gent == nullptr)
	{
		return;
	}

	if (pm->ps->stasisTime > level.time)
	{
		return;
	}

	if (pm->ps->stasisJediTime > level.time)
	{
		return;
	}

	if (!pm->gent || pm->gent->health > 0)
	{
		//don't lock anims if the guy is dead
		if (pm->ps->torsoAnimTimer
			&& PM_LockedAnim(pm->ps->torsoAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			setAnimParts &= ~SETANIM_TORSO;
		}

		if (pm->ps->legsAnimTimer
			&& PM_LockedAnim(pm->ps->legsAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			setAnimParts &= ~SETANIM_LEGS;
		}
	}

	if (!setAnimParts)
	{
		return;
	}

	if (setAnimFlags & SETANIM_FLAG_OVERRIDE)
	{
		if (setAnimParts & SETANIM_TORSO)
		{
			if (setAnimFlags & SETANIM_FLAG_RESTART || pm->ps->torsoAnim != anim)
			{
				PM_SetTorsoAnimTimer(pm->gent, &pm->ps->torsoAnimTimer, 0);
			}
		}
		if (setAnimParts & SETANIM_LEGS)
		{
			if (setAnimFlags & SETANIM_FLAG_RESTART || pm->ps->legsAnim != anim)
			{
				PM_SetLegsAnimTimer(pm->gent, &pm->ps->legsAnimTimer, 0);
			}
		}
	}

	PM_SetAnimFinal(&pm->ps->torsoAnim, &pm->ps->legsAnim, setAnimParts, anim, setAnimFlags, &pm->ps->torsoAnimTimer,
		&pm->ps->legsAnimTimer, &g_entities[pm->ps->clientNum], blendTime); //was pm->gent
}

static bool TorsoAgainstWindTest(gentity_t* ent)
{
	if (ent && //valid ent
		ent->client && //a client
		!in_camera && //not in a cutscene: the script's anim (sitting, talking) stays
		ent->client->ps.groundEntityNum != ENTITYNUM_NONE &&
		//either not holding a saber or the saber is in the ready pose
		(ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) &&
		gi.WE_GetWindGusting(ent->currentOrigin) &&
		gi.WE_IsOutside(ent->currentOrigin))
	{
		if (Q_stricmp(level.mapname, "t2_wedge") != 0)
		{
			vec3_t wind_dir = {};
			if (gi.WE_GetWindVector(wind_dir, ent->currentOrigin))
			{
				vec3_t fwd = {};
				VectorScale(wind_dir, -1.0f, wind_dir);
				AngleVectors(pm->gent->currentAngles, fwd, nullptr, nullptr);

				if (DotProduct(fwd, wind_dir) > 0.65f)
				{
					// (MD 8e267d8, DH) sprinting or holding a block: no brace pose, and not 'wind anim active' either - this
					// returned true without the anim, the callers left the torso as it was and the upper body froze in its
					// last pose. With the blade lit: no brace pose either (it took the place of the saber stance, the saber
					// held up in one hand for as long as the player faced the wind). Saber off and other weapons as before.
					if (ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING ||
						ent->client->ps.PlayerEffectFlags & 1 << PEF_WEAPONSPRINTING ||
						ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK ||
						ent->client->ps.weapon == WP_SABER && ent->client->ps.SaberActive())
					{
						return false;
					}
					if (ent->client->ps.weapon != WP_SABER &&
						!(pm->ps->PlayerEffectFlags & 1 << PEF_SPRINTING) &&
						!(pm->ps->PlayerEffectFlags & 1 << PEF_WEAPONSPRINTING) &&
						!(pm->ps->communicatingflags & (1 << CF_AIMINGGUN)))
					{
						if (ent->client && ent->client->ps.torsoAnim != BOTH_WIND)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_WIND, SETANIM_FLAG_NORMAL, 400);
						}
					}
					else
					{
						if (!((ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) &&
							!(pm->ps->PlayerEffectFlags & 1 << PEF_SPRINTING) &&
							!(pm->ps->PlayerEffectFlags & 1 << PEF_WEAPONSPRINTING))
						{
							if (ent->client && ent->client->ps.torsoAnim != BOTH_WIND)
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_WIND, SETANIM_FLAG_NORMAL, 400);
							}
						}
					}
					// active only while the anim really plays (a model without it, or an anim that could not be set yet,
					// leaves the torso to the normal logic instead of freezing it)
					return ent->client->ps.torsoAnim == BOTH_WIND;
				}
			}
		}
	}
	return false;
}
#else
	// Riposte (g_saberPerfectParry, 2026-11-09): the riposte swing after a perfect parry plays 15% faster
	// (FLAG_RIPOSTE in userInt3 while it runs, set in PM_SetSaberMove; networked, so every client plays it the same)
	if (fatigued & 1 << FLAG_RIPOSTE)
	{
		*animSpeed *= 1.15f;
	}
}
#endif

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
#ifndef SP_GAME
	case BOTH_SPRINT_MP:
#endif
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

#ifdef SP_GAME
/*
-------------------------
PM_TorsoAnimLightsaber
-------------------------
*/

// Note that this function is intended to set the animation for the player, but
// only does idle-ish anims.  Anything that has a timer associated, such as attacks and blocks,
// are set by PM_WeaponLightsaber()

extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
extern qboolean PM_LandingAnim(int anim);
qboolean PM_InCartwheel(int anim);

static void PM_TorsoAnimLightsaber()
{
	// *********************************************************
	// WEAPON_READY
	// *********************************************************

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (is_holding_block_button)) ? qtrue : qfalse;

	if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
		//holding an enemy aloft with force-grip
		return;
	}

	if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
	{
		//holding an enemy aloft with force-grasp
		return;
	}

	if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
	{
		//lightning
		return;
	}

	if (pm->ps->forcePowersActive & 1 << FP_DRAIN)
	{
		//drain
		return;
	}

	if (pm->ps->saber[0].blade[0].active
		&& pm->ps->saber[0].blade[0].length < 3
		&& !(pm->ps->saberEventFlags & SEF_HITWALL)
		&& pm->ps->weaponstate == WEAPON_RAISING)
	{// igniting
		if (!G_IsRidingVehicle(pm->gent) &&
			!IsSurrendering(pm->gent) &&
			!PM_InLedgeMove(pm->ps->legsAnim) &&
			!PM_InLedgeMove(pm->ps->torsoAnim))
		{
			if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
			{// npc
				PM_SetSaberMove(LS_DRAW);
			}
			else
			{
				if (!g_noIgniteTwirl->integer && !is_holding_block_button) //twirl on
				{
					if (PM_RunningAnim(pm->ps->legsAnim) || pm->ps->groundEntityNum == ENTITYNUM_NONE || in_camera)
					{//running or in air or in camera
						switch (pm->ps->saberAnimLevel)
						{
						case SS_DUAL:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_STAFF:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_BLASTER: // SS_BLASTER (2026-10-14)
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_NONE:
						case SS_FAST:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_TAVION:
						case SS_DESANN:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						default:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						}
					}
					else if (PM_WalkingAnim(pm->ps->legsAnim))
					{//walking
						switch (pm->ps->saberAnimLevel)
						{
						case SS_DUAL:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_STAFF:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_NONE:
						case SS_FAST:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_TAVION:
						case SS_DESANN:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_BLASTER: // SS_BLASTER (2026-10-14): draw anim placeholder
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						default:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						}
					}
					else
					{// standing
						switch (pm->ps->saberAnimLevel)
						{
						case SS_DUAL:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_STAFF:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_BLASTER: // SS_BLASTER (2026-10-14): draw anim placeholder
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_NONE:
						case SS_FAST:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_TAVION:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_DESANN:
							if (pm->ps->saber[0].type == SABER_SINGLE_BACKHAND || pm->ps->saber[0].type == SABER_SINGLE_ASBACKHAND) //saber backhand
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_SINGLE_YODA)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_SINGLE_DOOKU)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_DOOKU_SMALLDRAW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_UNSTABLE || pm->ps->saber[0].type == SABER_SINGLE_KYLO_REN)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERSTANCE_STANCE_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_SINGLE_OBIWAN)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SHOWOFF_OBI, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_SFX || pm->ps->saber[0].type == SABER_SINGLE_REY)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->saber[0].type == SABER_DUAL_GRIE || pm->ps->saber[0].type == SABER_DUAL_GRIE4)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							break;
						default:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						}
					}
				}
				else // twirl is off or we are doing a ledge move, so just do a normal draw anim
				{
					// no anim
				}
			}
		}
		return;
	}

	if (pm->ps->weaponTime > 0)
	{
		// weapon is already busy.
		if (pm->ps->torsoAnim == BOTH_TOSS1
			|| pm->ps->torsoAnim == BOTH_TOSS2)
		{
			//in toss
			if (!pm->ps->torsoAnimTimer)
			{
				//weird, get out of it, I guess
				PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			}
		}
		return;
	}

	if (pm->ps->weaponstate == WEAPON_READY ||
		pm->ps->weaponstate == WEAPON_CHARGING ||
		pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		//ready
		if (pm->ps->weapon == WP_SABER && pm->ps->SaberLength() || !g_noIgniteTwirl->integer)
		{
			//saber is on
			// Select the proper idle Lightsaber attack move from the chart.
			if (pm->ps->saberMove > LS_READY && pm->ps->saberMove < LS_MOVE_MAX)
			{
				PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
			}
			else
			{
				if (PM_JumpingAnim(pm->ps->legsAnim)
					|| PM_LandingAnim(pm->ps->legsAnim)
					|| PM_InCartwheel(pm->ps->legsAnim)
					|| PM_FlippingAnim(pm->ps->legsAnim))
				{
					PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
				}
				else
				{
					if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
						BOTH_BUTTON_HOLD)
					{
						//using something
						if (!pm->ps->useTime)
						{
							//stopped holding it, release
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						} //else still holding, leave it as it is
					}
					else
					{
						//This controls saber movement anims //JaceSolaris
						if (((pm->ps->legsAnim == BOTH_WALK_STAFF || pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL)
							|| (pm->ps->legsAnim == BOTH_WALK_DUAL || pm->ps->legsAnim == BOTH_WALK_DUAL_ANI || pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL)
							|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
							|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
							|| pm->ps->legsAnim == BOTH_WALK1
							|| pm->ps->legsAnim == BOTH_WALKBACK1
							|| pm->ps->legsAnim == BOTH_WALK2
							|| pm->ps->legsAnim == BOTH_WALK1_KYLE // SJE 2026-12-02: the Kyle Katarn saber walk
							|| pm->ps->legsAnim == BOTH_WALK1_LUKE // SJE 2026-12-02: the Luke saber walk
							|| pm->ps->legsAnim == BOTH_WALK1_CAL // SJE 2026-12-02: the Cal Kestis saber walk
							|| pm->ps->legsAnim == BOTH_WALK2_YODA // SJE 2026-12-03: the Yoda saber walk
							|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
							|| BG_ModelMoveVariant(pm->ps->legsAnim) // SJE 2026-12-03: every model group\'s moves
							|| pm->ps->legsAnim == BOTH_WALKBACK2
							|| PM_StrafeAnim(pm->ps->legsAnim)) // a walked side step keeps its own upper body (the run ones are PM_RunningAnim) (MD9 PR #27)
							&& pm->ps->saberBlockingTime < cg.time
							&& !is_holding_block_button_and_attack
							&& !is_holding_block_button
							&& !is_walking_and_blocking)
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time)
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetSaberMove(LS_READY);
						}
					}
				}
			}
		}
		else if (TorsoAgainstWindTest(pm->gent))
		{
		}
		else if (BG_ModelMoveVariant(pm->ps->legsAnim))
		{
			// SJE 2026-12-03: the model groups' own moves (Yoda, Vader, battle droids ...)
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN1, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_SPRINT)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SPRINT, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_SPRINT_SABER)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SPRINT_SABER, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN2, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN3)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN3, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN3_MP)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN3_MP, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_JOG_BLASTER || pm->ps->legsAnim == BOTH_SPRINT_BLASTER)
		{
			// SJE 2026-12-02: the gun run / sprint (was BOTH_RUN3 / BOTH_RUN3_MP)
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN4, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_JOG_PISTOL || (pm->ps->legsAnim == BOTH_SPRINT_PISTOL || pm->ps->legsAnim == BOTH_SPRINT_PISTOL_BDROID))
		{
			// SJE 2026-12-02: the pistol run / sprint (was BOTH_RUN5 / BOTH_SPRINT)
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN5)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN5, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN6)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN6, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN7)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN7, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN8)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN8, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN9)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN9, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_RUN10)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN10, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if ((pm->ps->legsAnim == BOTH_RUN_STAFF || pm->ps->legsAnim == BOTH_RUN_STAFF_BDROID || pm->ps->legsAnim == BOTH_RUN_STAFF_MAUL))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN_STAFF, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if ((pm->ps->legsAnim == BOTH_RUN_DUAL || pm->ps->legsAnim == BOTH_RUN_DUAL_BDROID))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN_DUAL, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_VADERRUN1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_VADERRUN1, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_VADERRUN2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_VADERRUN2, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK1, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_MENUIDLE1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_MENUIDLE1, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK2, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK2B)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK2B, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK3)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK3, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK4, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if ((pm->ps->legsAnim == BOTH_WALK_STAFF || pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK_STAFF, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if ((pm->ps->legsAnim == BOTH_WALK_DUAL || pm->ps->legsAnim == BOTH_WALK_DUAL_ANI || pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK_DUAL, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK5)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK5, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK6)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK6, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK7)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK7, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK8)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK8, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK9)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK9, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_WALK10)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK10, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_CROUCH1IDLE && pm->ps->clientNum != 0) //player falls through
		{
			pm->ps->saberMove = LS_READY;
		}
		else if ((pm->ps->legsAnim == BOTH_JUMP1 || pm->ps->legsAnim == BOTH_JUMP1_MAUL || pm->ps->legsAnim == BOTH_JUMP1_VADER || pm->ps->legsAnim == BOTH_JUMP1_YODA))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_JUMP1, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_JUMP2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_JUMP2, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else
		{
			//Used to default to both_stand1 which is an arms-down anim
			// Select the next proper pose for the lightsaber assuming that there are no attacks.
			if (pm->ps->saberMove > LS_READY && pm->ps->saberMove < LS_MOVE_MAX)
			{
				PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
			}
			else
			{
				if (PM_JumpingAnim(pm->ps->legsAnim)
					|| PM_LandingAnim(pm->ps->legsAnim)
					|| PM_InCartwheel(pm->ps->legsAnim)
					|| PM_FlippingAnim(pm->ps->legsAnim))
				{
					PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
				}
				else
				{
					if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
						BOTH_BUTTON_HOLD)
					{
						//using something
						if (!pm->ps->useTime)
						{
							//stopped holding it, release
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						} //else still holding, leave it as it is
					}
					else
					{
						PM_SetSaberMove(LS_READY);
					}
				}
			}
		}
	}

	// *********************************************************
	// WEAPON_IDLE
	// *********************************************************

	else if (pm->ps->weaponstate == WEAPON_IDLE)
	{
		if (TorsoAgainstWindTest(pm->gent))
		{
		}
		else if (pm->ps->legsAnim == BOTH_GUARD_LOOKAROUND1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if ((pm->ps->legsAnim == BOTH_GUARD_IDLE1 || pm->ps->legsAnim == BOTH_GUARD_IDLE1_BDROID))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if ((pm->ps->legsAnim == BOTH_STAND1IDLE1 || pm->ps->legsAnim == BOTH_STAND1IDLE1_BDROID || pm->ps->legsAnim == BOTH_STAND1IDLE1_CAL || pm->ps->legsAnim == BOTH_STAND1IDLE1_GRIEV || pm->ps->legsAnim == BOTH_STAND1IDLE1_JANGO || pm->ps->legsAnim == BOTH_STAND1IDLE1_MAUL || pm->ps->legsAnim == BOTH_STAND1IDLE1_VADER || pm->ps->legsAnim == BOTH_STAND1IDLE1_YODA)
			|| (pm->ps->legsAnim == BOTH_STAND2IDLE1 || pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_STAND2IDLE1_DF2 || pm->ps->legsAnim == BOTH_STAND2IDLE1_KOTOR || pm->ps->legsAnim == BOTH_STAND2IDLE1_LUKE || pm->ps->legsAnim == BOTH_STAND2IDLE1_MACE || pm->ps->legsAnim == BOTH_STAND2IDLE1_VADER)
			|| pm->ps->legsAnim == BOTH_STAND2IDLE2
			|| (pm->ps->legsAnim == BOTH_STAND3IDLE1 || pm->ps->legsAnim == BOTH_STAND3IDLE1_BDROID || pm->ps->legsAnim == BOTH_STAND3IDLE1_JANGO)
			|| pm->ps->legsAnim == BOTH_STAND5IDLE1
			|| pm->ps->legsAnim == BOTH_MENUIDLE1
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2 || pm->ps->legsAnim == TORSO_WEAPONIDLE2_CLO || pm->ps->legsAnim == TORSO_WEAPONIDLE2_JANGO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE3 || pm->ps->legsAnim == TORSO_WEAPONIDLE3_BDROID)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE4 || pm->ps->legsAnim == TORSO_WEAPONIDLE4_BDROID))
		{
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND2TO4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2TO4, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND4TO2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4TO2, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else
		{
			qboolean saber_in_air = qtrue;

			if (pm->ps->saberInFlight)
			{
				// guiding saber
				if (PM_SaberInBrokenParry(pm->ps->saberMove) ||
					pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
					PM_DodgeAnim(pm->ps->torsoAnim))
				{
					saber_in_air = qfalse;
				}

				int saberEntNum = pm->ps->saberEntityNum;

				if (saberEntNum > 0 &&
					saberEntNum < ENTITYNUM_WORLD &&
					g_entities[saberEntNum].inuse &&
					g_entities[saberEntNum].s.pos.trType == TR_STATIONARY)
				{
					// fell to the ground and we're not trying to pull it back
					saber_in_air = qfalse;
				}
			}
			if (pm->ps->saberInFlight
				&& saber_in_air
				&& (!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
			{
				if (!PM_ForceAnim(pm->ps->torsoAnim)
					|| pm->ps->torsoAnimTimer < 300)
				{
					//don't interrupt a force power anim
					if (pm->ps->torsoAnim != BOTH_LOSE_SABER && !PM_SaberInMassiveBounce(pm->ps->torsoAnim)
						|| !pm->ps->torsoAnimTimer)
					{
						switch (pm->gent->client->ps.saberAnimLevel)
						{
						case SS_FAST:
						case SS_TAVION:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_DESANN:
						case SS_DUAL:
							PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_BLASTER: // SS_BLASTER (2026-10-14)
							PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						case SS_STAFF:
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							break;
						default:;
						}
					}
				}
			}
			else
			{
				//saber is on
				// Idle for Lightsaber
				if (pm->gent && pm->gent->client)
				{
					if (!G_InCinematicSaberAnim(pm->gent))
					{
						pm->gent->client->ps.SaberDeactivateTrail(0);
					}
				}
				// Idle for idle/ready Lightsaber
				// Select the proper idle Lightsaber attack move from the chart.
				if (pm->ps->saberMove > LS_READY && pm->ps->saberMove < LS_MOVE_MAX)
				{
					PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
				}
				else
				{
					if (PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_LandingAnim(pm->ps->legsAnim)
						|| PM_InCartwheel(pm->ps->legsAnim)
						|| PM_FlippingAnim(pm->ps->legsAnim))
					{
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
							BOTH_BUTTON_HOLD)
						{
							//using something
							if (!pm->ps->useTime)
							{
								//stopped holding it, release
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							} //else still holding, leave it as it is
						}
						else
						{
							//This controls saber movement anims //JaceSolaris
							if (((pm->ps->legsAnim == BOTH_WALK_STAFF || pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL)
								|| (pm->ps->legsAnim == BOTH_WALK_DUAL || pm->ps->legsAnim == BOTH_WALK_DUAL_ANI || pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL)
								|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
								|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
								|| pm->ps->legsAnim == BOTH_WALK1
								|| pm->ps->legsAnim == BOTH_WALKBACK1
								|| pm->ps->legsAnim == BOTH_WALK2
								|| pm->ps->legsAnim == BOTH_WALK1_KYLE // SJE 2026-12-02: the Kyle Katarn saber walk
								|| pm->ps->legsAnim == BOTH_WALK1_LUKE // SJE 2026-12-02: the Luke saber walk
								|| pm->ps->legsAnim == BOTH_WALK1_CAL // SJE 2026-12-02: the Cal Kestis saber walk
								|| pm->ps->legsAnim == BOTH_WALK2_YODA // SJE 2026-12-03: the Yoda saber walk
								|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
								|| BG_ModelMoveVariant(pm->ps->legsAnim) // SJE 2026-12-03: every model group\'s moves
								|| pm->ps->legsAnim == BOTH_WALKBACK2
								|| PM_StrafeAnim(pm->ps->legsAnim)) // a walked side step keeps its own upper body (the run ones are PM_RunningAnim) (MD9 PR #27)
								&& pm->ps->saberBlockingTime < cg.time
								&& !is_holding_block_button_and_attack
								&& !is_holding_block_button
								&& !is_walking_and_blocking)
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time)
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else
							{
								PM_SetSaberMove(LS_READY);
							}
						}
					}
				}
			}
		}
	}
}

static qboolean PM_IsPistoleer()
{
	switch (pm->ps->weapon)
	{
	case WP_BRYAR_PISTOL:
	case WP_SBD_PISTOL:
	case WP_JAWA:
	case WP_BLASTER_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean PM_CanAimGun()
{
	switch (pm->ps->weapon)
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
	case WP_CONCUSSION:
	case WP_BRYAR_PISTOL:
	case WP_TUSKEN_RIFLE:
	case WP_SBD_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void PM_HandleGunnerAim(qboolean is_walking_and_blocking)
{
	// Only apply to gunner-type weapons
	if (PM_CanAimGun() == qfalse)
	{
		return;
	}

	if (is_walking_and_blocking)
	{// If the player is walking and blocking, we want to apply any aim adjustments
		if (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
		{
			pm->ps->communicatingflags |= (1u << CF_AIMINGGUN);

			if (pm->ps->clientNum >= 0 && pm->ps->clientNum < MAX_CLIENTS)
			{
				g_entities[pm->ps->clientNum].client->IsAiming = qtrue;
			}
		}
	}
}

// ============================================================================
// PM_RemoveGunnerAimFlag
//
// Clears all gunner aim-related flags (CF_AIMINGGUN).
// This helper is called whenever gunner aiming should stop.
// ============================================================================
void PM_RemoveGunnerAimFlag(qboolean removeFlag)
{
	// ----------------------------------------------------------------------
	// Safety: validate pm and pm->ps
	// ----------------------------------------------------------------------
	if (pm == NULL || pm->ps == NULL)
	{
		Com_Printf("PM_RemoveGunnerAimFlag ERROR: pm or pm->ps is NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Only remove sprint flags when explicitly requested
	// ----------------------------------------------------------------------
	if (removeFlag == qtrue)
	{
		// Check if any gunner aim flag is active
		if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
		{
			// Clear aiming gun flag
			pm->ps->communicatingflags &= ~(1 << CF_AIMINGGUN);
			g_entities[pm->ps->clientNum].client->IsAiming = qfalse;
		}
	}
}
/*
-------------------------
PM_TorsoAnimation
-------------------------
*/

// Hold an NPC's gun aim pose while its weapon is busy (e.g. crouched and aiming) without starting
// it again. The torso code runs every frame; setting the fire anim with SETANIM_FLAG_RESTART (or
// again after its hold timer ran out) replayed it every frame or every ~250 ms and the NPC looked
// like it kept trying to shoot. The finished anim freezes on its last frame (the aim pose); real
// shots still restart it in PM_Weapon. (Ported from MovieDuels.)
static void PM_HoldTorsoAimPose(pmove_t* pm, const int anim)
{
	if (pm_gunStanceTorsoLock)
	{
		return; // (it would keep the torso timer up)
	}
	if (pm->ps->torsoAnimTimer == -1)
	{
		return; // (2026-12-23) a script holds this pose until it says otherwise (SET_ANIM_HOLDTIME -1)
	}
	if (pm->ps->torsoAnim != anim)
	{
		PM_SetAnim(pm, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	if (pm->ps->torsoAnimTimer < 100)
	{
		pm->ps->torsoAnimTimer = 100; // keep SETANIM_FLAG_NORMAL anims from replacing it
	}
}

void PM_TorsoAnimation()
{
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (pm->cmd.buttons & BUTTON_BLOCK)) ? qtrue : qfalse;

	if (PM_InKnockDown(pm->ps) || PM_InRoll(pm->ps))
	{
		//in knockdown
		return;
	}

	if (pm->ps->pm_flags & PMF_STUCK_TO_WALL && PM_InLedgeMove(pm->ps->legsAnim) && PM_InLedgeMove(pm->ps->torsoAnim))
	{
		// on a ledge with a gun in his hand (the mantle keeps it): its ready and aim poses stay off the ledge clip
		return;
	}

	if (pm->ps->eFlags & EF_HELD_BY_WAMPA)
	{
		return;
	}

	if (pm->ps->eFlags & EF_FORCE_DRAINED)
	{
		//being drained
		return;
	}
	if (pm->ps->forcePowersActive & 1 << FP_DRAIN
		&& pm->ps->forceDrainentity_num < ENTITYNUM_WORLD)
	{
		//draining
		return;
	}

	if (pm->gent && pm->gent->NPC && pm->gent->NPC->scriptFlags & SCF_FORCED_MARCH)
	{
		return;
	}

	if (pm->gent != nullptr && pm->gent->client)
	{
		pm->gent->client->renderInfo.torsoFpsMod = 1.0f;
	}

	if (pm->gent && pm->ps && pm->ps->eFlags & EF_LOCKED_TO_WEAPON)
	{
		if (pm->gent->owner && pm->gent->owner->e_UseFunc == useF_emplaced_gun_use) //ugly way to tell, but...
		{
			//full body
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_GUNSIT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //SETANIM_FLAG_NORMAL
		}
		else
		{
			//torso
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUNSIT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//SETANIM_FLAG_NORMAL
		}
		return;
	}

	if (pm->ps->taunting > level.time)
	{
		if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_ALORA)
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_ALORA_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//SETANIM_FLAG_NORMAL
		}
		else if (pm->ps->weapon == WP_SABER && pm->ps->saberAnimLevel == SS_DUAL && PM_HasAnimation(
			pm->gent, BOTH_DUAL_TAUNT))
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//SETANIM_FLAG_NORMAL
		}
		else if (pm->ps->weapon == WP_SABER
			&& pm->ps->saberAnimLevel == SS_STAFF)
		{
			//turn on the blades
			if (PM_HasAnimation(pm->gent, BOTH_STAFF_TAUNT))
			{
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				//SETANIM_FLAG_NORMAL
			}
		}
		else if (PM_HasAnimation(pm->gent, BOTH_GESTURE1))
		{
			if (pm->ps->weapon == WP_DISRUPTOR || pm->ps->weapon == WP_TUSKEN_RIFLE)
			{
				//2-handed PUSH
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_TUSKENTAUNT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				//SETANIM_FLAG_NORMAL
			}
			else
			{
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_GESTURE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				//SETANIM_FLAG_NORMAL
			}

			pm->gent->client->ps.SaberActivateTrail(100);
		}
		else
		{
			//PM_SetAnim(pm,SETANIM_TORSO,TORSO_WEAPONIDLE1,SETANIM_FLAG_NORMAL);
		}
		return;
	}

	if (pm->ps->weapon == WP_SABER) // WP_LIGHTSABER
	{
		qboolean saber_in_air = qfalse;
		if (pm->ps->SaberLength() && !pm->ps->saberInFlight && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer))
		{
			PM_TorsoAnimLightsaber();
		}
		else
		{
			if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
			{
				//holding an enemy aloft with force-grip
				return;
			}
			if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
			{
				//holding an enemy aloft with force-grasp
				return;
			}
			if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] >
				FORCE_LEVEL_1)
			{
				//lightning
				return;
			}
			if (pm->ps->forcePowersActive & 1 << FP_DRAIN)
			{
				//drain
				return;
			}

			saber_in_air = qtrue;

			if (PM_SaberInBrokenParry(pm->ps->saberMove) ||
				pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
				PM_DodgeAnim(pm->ps->torsoAnim))
			{
				//we're stuck in a broken parry
				PM_TorsoAnimLightsaber();
			}
			else
			{
				int saberEntNum = pm->ps->saberEntityNum;

				if (saberEntNum > 0 &&
					saberEntNum < ENTITYNUM_WORLD &&
					g_entities[saberEntNum].inuse &&
					g_entities[saberEntNum].s.pos.trType == TR_STATIONARY)
				{
					saber_in_air = qfalse;
				}

				if (pm->ps->saberInFlight
					&& saber_in_air
					&& (!pm->ps->dualSabers //not using 2 sabers
						|| !pm->ps->saber[1].Active() //left one off
						|| (pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_CAL || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_DF2 || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_GRIEV || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_KOTOR || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_MAUL) //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_GRIEVOUS //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_IDLE //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_ALT
						|| (pm->ps->torsoAnim == BOTH_SABERPULL || pm->ps->torsoAnim == BOTH_SABERPULL_MAUL || pm->ps->torsoAnim == BOTH_SABERPULL_VADER || pm->ps->torsoAnim == BOTH_SABERPULL_YODA) //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL_ALT //not attacking
						|| (pm->ps->torsoAnim == BOTH_STAND1 || pm->ps->torsoAnim == BOTH_STAND1_BDROID) //not attacking
						|| PM_RunningAnim(pm->ps->torsoAnim) //not attacking
						|| PM_WalkingAnim(pm->ps->torsoAnim) //not attacking
						|| PM_JumpingAnim(pm->ps->torsoAnim) //not attacking
						|| PM_SwimmingAnim(pm->ps->torsoAnim))) //not attacking
				{
					if (!PM_ForceAnim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer < 300)
					{
						//don't interrupt a force power anim
						if (pm->ps->torsoAnim != BOTH_LOSE_SABER && !PM_SaberInMassiveBounce(pm->ps->torsoAnim)
							|| !pm->ps->torsoAnimTimer)
						{
							switch (pm->gent->client->ps.saberAnimLevel)
							{
							case SS_FAST:
							case SS_TAVION:
							case SS_MEDIUM:
							case SS_STRONG:
							case SS_DESANN:
							case SS_DUAL:
								PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							case SS_BLASTER: // SS_BLASTER (2026-10-14)
								PM_SetAnim(pm, SETANIM_TORSO, PM_ModelSaberAnim(BOTH_SABERPULL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							case SS_STAFF:
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							default:;
							}
						}
					}
				}
				else
				{
					if (PM_InSlopeAnim(pm->ps->legsAnim))
					{
						if (pm->ps->SaberLength() > 0 && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer))
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
							BOTH_BUTTON_HOLD)
						{
							//using something
							if (!pm->ps->useTime)
							{
								//stopped holding it, release
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							} //else still holding, leave it as it is
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
					}
				}
			}
		}

		if (pm->ps->weaponTime <= 0 && (pm->ps->saberMove == LS_READY || pm->ps->SaberLength() == 0) && !saber_in_air)
		{
			TorsoAgainstWindTest(pm->gent);
		}
		return;
	}

	if (PM_ForceAnim(pm->ps->torsoAnim)
		&& pm->ps->torsoAnimTimer > 0)
	{
		//in a force anim, don't do a stand anim
		return;
	}

	// a kick (e.g. the crouched back kick) is a whole-body anim: while it plays, the gun torso code below must not
	// put the arms back in a weapon pose (crouched counts as "weapon busy" and forces TORSO_WEAPONREADY with override)
	if (PM_KickingAnim(pm->ps->torsoAnim)
		&& pm->ps->torsoAnimTimer > 0)
	{
		return;
	}

	qboolean weaponBusy = qfalse;
	// this is the ammount of time the gun is considered busy and stays in position after the last shot was fired

	if (pm->ps->weapon == WP_NONE)
	{
		weaponBusy = qfalse;
	}
	else if (pm->ps->weaponstate == WEAPON_FIRING || pm->ps->weaponstate == WEAPON_CHARGING || pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 2500 && cg.renderingThirdPerson && PM_IsPistoleer() && (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN))))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 1000 && cg.renderingThirdPerson && PM_IsPistoleer() && (pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 3000 && cg.renderingThirdPerson && (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN))))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 1000 && cg.renderingThirdPerson && (pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 4000 && !cg.renderingThirdPerson)
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->weaponTime > 0)
	{
		weaponBusy = qtrue;
	}
	else if (pm->gent && pm->gent->client->fireDelay > 0)
	{
		weaponBusy = qtrue;
	}
	else if (TorsoAgainstWindTest(pm->gent))
	{
		return;
	}
	else if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && cg.zoomTime > cg.time - 5000)
	{
		//if we used binoculars recently, aim weapon
		weaponBusy = qtrue;
		pm->ps->weaponstate = WEAPON_IDLE;
	}
	else if (pm->ps->pm_flags & PMF_DUCKED)
	{
		//ducking is considered on alert... plus looks stupid to have arms hanging down when crouched
		weaponBusy = qtrue;
	}

	// The pistol walk (Jace 2026-12-12, the same in SP and MP): the legs walk with BOTH_WALK_PISTOL, the upper body plays
	// BOTH_WALK8 over it - not the whole aimed pistol clip. One pistol (two have their own walk), not while aiming (walk +
	// block), shooting, a held torso anim or a grip / lightning; anyone who walks with it (player and NPCs)
	if (pm->ps->legsAnim == BOTH_WALK_PISTOL
		&& (pm->ps->weapon == WP_BLASTER_PISTOL || pm->ps->weapon == WP_BRYAR_PISTOL)
		&& !(pm->gent && pm->gent->weaponModel[1] > 0)
		&& !is_walking_and_blocking
		&& !(pm->ps->forcePowersActive & (1 << FP_GRIP | 1 << FP_LIGHTNING | 1 << FP_GRASP))
		&& pm->ps->weaponTime <= 0 && pm->ps->torsoAnimTimer <= 0 && !(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
		&& PM_HasAnimation(pm->gent, BOTH_WALK8))
	{
		PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK8, SETANIM_FLAG_NORMAL);
		if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
		{
			PM_RemoveGunnerAimFlag(qtrue);
		}
		return;
	}

	// the player in one of his aimed weapon gaits (the gun held on target): the upper body plays the whole clip in every
	// weapon state, also while and after shooting - no aim pose, no fixed walking pose over it (DH 2026-11-29). A held
	// anim (reload, weapon change, pain) still runs out first (SETANIM_FLAG_NORMAL); aim mode and force powers as before
	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& pm->ps->weapon != WP_NONE && pm->ps->weapon != WP_SABER && pm->ps->weapon != WP_MELEE
		&& PM_AimedWeaponGaitAnim(pm->ps->legsAnim)
		&& !is_walking_and_blocking
		&& !(pm->ps->forcePowersActive & (1 << FP_GRIP | 1 << FP_LIGHTNING | 1 << FP_GRASP))
		// SJE (Jace 2026-12-04): not while he shoots - the shot plays its fire anim over the walk / run as before (MD9 keeps
		// the gait clip on the upper body while shooting too), the aimed gait comes back once the fire anim is over
		&& pm->ps->weaponTime <= 0 && pm->ps->torsoAnimTimer <= 0 && !(pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
	{
		PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
		if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
		{
			PM_RemoveGunnerAimFlag(qtrue);
		}
		return;
	}

	if (pm->ps->weapon == WP_NONE ||
		pm->ps->weaponstate == WEAPON_READY ||
		pm->ps->weaponstate == WEAPON_CHARGING ||
		pm->ps->weaponstate == WEAPON_CHARGING_ALT
		&& !PM_SaberInBounce(pm->ps->saberMove)
		&& !PM_SaberInReturn(pm->ps->saberMove)
		&& !PM_SaberInMassiveBounce(pm->ps->torsoAnim))
	{ //if the weapon is idle, and not in a saber bounce, return to a stand anim
		if (pm->ps->weapon == WP_SABER && pm->ps->SaberLength() && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK1, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN1 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN1, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_SPRINT && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SPRINT, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_SPRINT_SABER && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SPRINT_SABER, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN2 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN2, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN3 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN3, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN3_MP && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN3_MP, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_JOG_BLASTER || pm->ps->legsAnim == BOTH_SPRINT_BLASTER) && !weaponBusy)
		{
			// SJE 2026-12-02: the gun run / sprint (was BOTH_RUN3 / BOTH_RUN3_MP)
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN4 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN4, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN5 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN5, SETANIM_FLAG_NORMAL);
		}
		else if ((BG_ModelMoveVariant(pm->ps->legsAnim)) && !weaponBusy)
		{
			// SJE 2026-12-03: the model groups' own moves (Yoda, Vader, battle droids ...)
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_JOG_PISTOL || (pm->ps->legsAnim == BOTH_SPRINT_PISTOL || pm->ps->legsAnim == BOTH_SPRINT_PISTOL_BDROID)) && !weaponBusy)
		{
			// SJE 2026-12-02: the pistol run / sprint (was BOTH_RUN5 / BOTH_SPRINT)
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN6 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN6, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN7 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN7, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN8 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN8, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN9 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN9, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_RUN10 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN10, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_RUN_STAFF || pm->ps->legsAnim == BOTH_RUN_STAFF_BDROID || pm->ps->legsAnim == BOTH_RUN_STAFF_MAUL) && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN_STAFF, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_RUN_DUAL || pm->ps->legsAnim == BOTH_RUN_DUAL_BDROID) && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_RUN_DUAL, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_VADERRUN1 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_VADERRUN1, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_VADERRUN2 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_VADERRUN2, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_WALK1 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK1, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_MENUIDLE1 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_MENUIDLE1, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_WALK2 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK2, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_WALK2B && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK2B, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_WALK_STAFF || pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL) && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK_STAFF, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_WALK_DUAL || pm->ps->legsAnim == BOTH_WALK_DUAL_ANI || pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL) && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK_DUAL, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_WALK8 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK8, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_WALK9 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK9, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_WALK10 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_WALK10, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_CROUCH1IDLE && pm->ps->clientNum != 0) //player falls through
		{
			//PM_SetAnim(pm,SETANIM_TORSO,BOTH_CROUCH1IDLE,SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_JUMP1 || pm->ps->legsAnim == BOTH_JUMP1_MAUL || pm->ps->legsAnim == BOTH_JUMP1_VADER || pm->ps->legsAnim == BOTH_JUMP1_YODA) && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_JUMP1, SETANIM_FLAG_NORMAL, 100); // Only blend over 100ms
		}
		else if (pm->ps->legsAnim == BOTH_JUMP2 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_JUMP2, SETANIM_FLAG_NORMAL, 100); // Only blend over 100ms
		}
		else if (pm->ps->legsAnim == BOTH_SWIM_IDLE1 && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SWIM_IDLE1, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_SWIMFORWARD && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SWIMFORWARD, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == SBD_WALK_WEAPON && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, SBD_WALK_WEAPON, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == SBD_WALK_NORMAL && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, SBD_WALK_NORMAL, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == SBD_WALKBACK_NORMAL && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, SBD_WALKBACK_NORMAL, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == SBD_WALKBACK_WEAPON && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, SBD_WALKBACK_WEAPON, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == SBD_RUNBACK_NORMAL && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, SBD_RUNBACK_NORMAL, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == SBD_RUNING_WEAPON && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, SBD_RUNING_WEAPON, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == SBD_RUNBACK_WEAPON && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, SBD_RUNBACK_WEAPON, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_PRONEIDLE && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_PRONEIDLE, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_FIREPRONE && !weaponBusy)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_FIREPRONE, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->weapon == WP_NONE)
		{
			const int legsAnim = pm->ps->legsAnim;
			PM_SetAnim(pm, SETANIM_TORSO, legsAnim, SETANIM_FLAG_NORMAL);
		}
		else
		{//Used to default to both_stand1 which is an arms-down anim
			if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim == BOTH_BUTTON_HOLD)
			{
				//using something
				if (!pm->ps->useTime)
				{
					//stopped holding it, release
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				} //else still holding, leave it as it is
			}
			else if (pm->gent != nullptr
				&& (pm->gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent))
				&& pm->ps->weaponstate != WEAPON_CHARGING
				&& pm->ps->weaponstate != WEAPON_CHARGING_ALT
				&& !PM_SaberInBounce(pm->ps->saberMove)
				&& !PM_SaberInReturn(pm->ps->saberMove)
				&& !PM_SaberInMassiveBounce(pm->ps->torsoAnim))
			{
				//PLayer- temp hack for weapon frame
				if (PM_WalkingAnim(pm->ps->legsAnim) || PM_RunningAnim(pm->ps->legsAnim)
					|| PM_JumpingAnim(pm->ps->legsAnim) || PM_SwimmingAnim(pm->ps->legsAnim))
				{
					// moving: keep the torso PM_TorsoAnimFromLegs gave (the stand pose below locked the arms down at
					// his sides while walking with no weapon, melee or a gun in WEAPON_READY, e.g. after SET_WEAPON)
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
				{
					//ignore
				}
				else if (pm->ps->weapon == WP_MELEE)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDMELEE, SETANIM_FLAG_NORMAL);
				}
				else
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
				}
			}
			else if (PM_InSpecialJump(pm->ps->legsAnim))
			{
				//use legs anim
			}
			else
			{
				switch (pm->ps->weapon)
				{
					// ********************************************************
				case WP_SABER:
					if (pm->ps->saberMove > LS_NONE && pm->ps->saberMove < LS_MOVE_MAX)
					{
						PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
					}
					break;
					// ********************************************************

				case WP_BRYAR_PISTOL:
				case WP_BLASTER_PISTOL:
				case WP_JAWA:
					if (!weaponBusy)
					{ // not shooting: hold a ready pose, the anims below are fire anims (MovieDuels fix)
						if (pm->gent && pm->gent->weaponModel[1] > 0)
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
						}
						break;
					}
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{//dual pistols fire
						PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
					}
					else
					{//single pistols fire
						PM_HoldTorsoAimPose(pm, BOTH_ATTACK2);
					}
					break;
				case WP_SBD_PISTOL: //SBD WEAPON
					if (pm->ps->weaponstate == WEAPON_CHARGING_ALT || weaponBusy)
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
						{
							PM_SetAnim(pm, SETANIM_TORSO, SBD_WEAPON_OUT_STANDING, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
						}
					}
					else if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
						{
							PM_SetAnim(pm, SETANIM_TORSO, SBD_WEAPON_OUT_STANDING, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_DROIDEKA:
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{
						//dual pistols
						if (weaponBusy)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						//single pistols
						if (weaponBusy)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_NONE:
					//NOTE: should never get here
					break;
				case WP_MELEE:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
						{
							//ignore
						}
						else if (pm->gent && pm->gent->client && !PM_DroidMelee(pm->gent->client->NPC_class))
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND6, SETANIM_FLAG_NORMAL);
						}
						else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
						{
							PM_SetAnim(pm, SETANIM_TORSO, SBD_WEAPON_STANDING, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDMELEE, SETANIM_FLAG_NORMAL);
						}
					}
					break;
				case WP_TUSKEN_STAFF:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
					}
					break;

				case WP_NOGHRI_STICK:
					PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
					break;

				case WP_STUN_BATON:
				case WP_BLASTER:
				case WP_BOWCASTER:
				case WP_DEMP2:
				case WP_FLECHETTE:
				case WP_REPEATER:
				case WP_Z6_ROTARY_CANNON:
				case WP_CONCUSSION:
				case WP_ROCKET_LAUNCHER:
					if (!weaponBusy && !(pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH))
					{ // not shooting: hold the rifle ready pose, the anims below are fire anims (MovieDuels fix)
						PM_SetAnim(pm, SETANIM_TORSO, cg.renderingThirdPerson ? TORSO_WEAPONREADY3 : BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
						break;
					}
					if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
					{
						if (pm->gent->alt_fire)
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);
						}
						else
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK1);
						}
					}
					else
					{
						if (pm->gent->alt_fire || pm->gent->client->NPC_class == CLASS_BATTLEDROID)
						{ //alt fire
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);// from hip
						}
						else
						{ //normal fire
							if (cg.renderingThirdPerson)
							{ //third person
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK4); // from shoulder
							}
							else
							{ // first person
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
							}
						}
					}
					break;

				case WP_TUSKEN_RIFLE:
				case WP_DISRUPTOR:
					if (pm->ps->weaponstate != WEAPON_FIRING
						&& pm->ps->weaponstate != WEAPON_CHARGING
						&& pm->ps->weaponstate != WEAPON_CHARGING_ALT
						|| PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running sniper weapon uses normal ready
						// 2026-11-10 (audit): "if (pm->ps->clientNum)" had the same code in both branches; kept one
						// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
						PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (pm->ps->clientNum)
						{
							// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
						}
					}
					break;
				case WP_BOT_LASER:
					PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2);
					break;
				case WP_THERMAL:
					if (pm->ps->weaponstate != WEAPON_FIRING
						&& pm->ps->weaponstate != WEAPON_CHARGING
						&& pm->ps->weaponstate != WEAPON_CHARGING_ALT
						&& (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim)))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && (pm->ps->weaponstate ==
							WEAPON_CHARGING || pm->ps->weaponstate == WEAPON_CHARGING_ALT))
						{
							//player pulling back to throw
							if (PM_StandingAnim(pm->ps->legsAnim))
							{
								PM_SetAnim(pm, SETANIM_LEGS, BOTH_THERMAL_READY,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->legsAnim == BOTH_THERMAL_READY)
							{
								//sigh... hold it so pm_footsteps doesn't override
								if (pm->ps->legsAnimTimer < 100)
								{
									pm->ps->legsAnimTimer = 100;
								}
							}
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_THERMAL_READY,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							if (weaponBusy)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY10, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND9, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;
				case WP_TRIP_MINE:
				case WP_DET_PACK:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						// 2026-11-10 (audit): "if (weaponBusy)" had the same code in both branches; kept one
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
					}
					break;
				default:
					if (pm->gent->alt_fire)
					{
						PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					break;
				}
			}
		}
	}
	else if (pm->ps->weaponstate == WEAPON_IDLE)
	{
		if (pm->ps->legsAnim == BOTH_GUARD_LOOKAROUND1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_GUARD_IDLE1 || pm->ps->legsAnim == BOTH_GUARD_IDLE1_BDROID))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_STAND1IDLE1 || pm->ps->legsAnim == BOTH_STAND1IDLE1_BDROID || pm->ps->legsAnim == BOTH_STAND1IDLE1_CAL || pm->ps->legsAnim == BOTH_STAND1IDLE1_GRIEV || pm->ps->legsAnim == BOTH_STAND1IDLE1_JANGO || pm->ps->legsAnim == BOTH_STAND1IDLE1_MAUL || pm->ps->legsAnim == BOTH_STAND1IDLE1_VADER || pm->ps->legsAnim == BOTH_STAND1IDLE1_YODA)
			|| (pm->ps->legsAnim == BOTH_STAND2IDLE1 || pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_STAND2IDLE1_DF2 || pm->ps->legsAnim == BOTH_STAND2IDLE1_KOTOR || pm->ps->legsAnim == BOTH_STAND2IDLE1_LUKE || pm->ps->legsAnim == BOTH_STAND2IDLE1_MACE || pm->ps->legsAnim == BOTH_STAND2IDLE1_VADER)
			|| pm->ps->legsAnim == BOTH_STAND2IDLE2
			|| (pm->ps->legsAnim == BOTH_STAND3IDLE1 || pm->ps->legsAnim == BOTH_STAND3IDLE1_BDROID || pm->ps->legsAnim == BOTH_STAND3IDLE1_JANGO)
			|| pm->ps->legsAnim == BOTH_STAND5IDLE1
			|| pm->ps->legsAnim == BOTH_MENUIDLE1
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2 || pm->ps->legsAnim == TORSO_WEAPONIDLE2_CLO || pm->ps->legsAnim == TORSO_WEAPONIDLE2_JANGO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE3 || pm->ps->legsAnim == TORSO_WEAPONIDLE3_BDROID)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE4 || pm->ps->legsAnim == TORSO_WEAPONIDLE4_BDROID))
		{
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND2TO4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2TO4, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_STAND4TO2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4TO2, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_STAND4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_SWIM_IDLE1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SWIM_IDLE1, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_SWIMFORWARD)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SWIMFORWARD, SETANIM_FLAG_NORMAL);
		}
		else if (PM_InSpecialJump(pm->ps->legsAnim))
		{
			//PM_SetAnim( pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL );
		}
		else if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim == BOTH_BUTTON_HOLD)
		{
			//using something
			if (!pm->ps->useTime)
			{
				//stopped holding it, release
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			} //else still holding, leave it as it is
		}
		else
		{
			if (!weaponBusy
				&& (PM_RunningAnim(pm->ps->legsAnim) && (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
				|| PM_JumpingAnim(pm->ps->legsAnim)
				|| PM_SwimmingAnim(pm->ps->legsAnim))
			{
				//running w/1-handed or light 2-handed weapon uses full-body anim if you're not using the weapon right now
				PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			}
			else
			{
				switch (pm->ps->weapon)
				{
					// ********************************************************
				case WP_SABER: // WP_LIGHTSABER
					// Shouldn't get here, should go to TorsoAnimLightsaber
					break;
					// ********************************************************

				case WP_BRYAR_PISTOL:
				case WP_BLASTER_PISTOL:
				case WP_JAWA:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{//dual pistols position
						if (weaponBusy)
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{ //not busy, so just hold the idle anim
							if (cg.renderingThirdPerson)
							{
								if (pm->cmd.buttons & BUTTON_WALKING)
								{
									if (is_walking_and_blocking == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUNSIT1, SETANIM_FLAG_NORMAL);

										PM_HandleGunnerAim(is_walking_and_blocking);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_DUELPISTOL_STAND, SETANIM_FLAG_NORMAL);

										if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
										{
											PM_RemoveGunnerAimFlag(qtrue);
										}
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);

									if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{// First peraon duel pistols, so just hold the idle anim
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{//single pistols position
						if (weaponBusy)
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK2);

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{
							if (cg.renderingThirdPerson)
							{
								if (pm->cmd.buttons & BUTTON_WALKING)
								{
									if (is_walking_and_blocking == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);

										PM_HandleGunnerAim(is_walking_and_blocking);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);

										if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
										{
											PM_RemoveGunnerAimFlag(qtrue);
										}
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);

									if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_DROIDEKA:
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{
						//dual pistols
						if (weaponBusy)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						//single pistols
						if (weaponBusy)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_SBD_PISTOL: //SBD WEAPON
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
						{
							PM_SetAnim(pm, SETANIM_TORSO, SBD_WEAPON_OUT_STANDING, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
						}

						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
					}
					else if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
						{
							PM_SetAnim(pm, SETANIM_TORSO, SBD_WEAPON_STANDING, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
						}

						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
					}
					break;

				case WP_NONE:
					//NOTE: should never get here
					break;

				case WP_MELEE:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
						{
							//ignore
						}
						else if (pm->gent && pm->gent->client && !PM_DroidMelee(pm->gent->client->NPC_class))
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDMELEE, SETANIM_FLAG_NORMAL);
						}
						else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_SBD)
						{
							PM_SetAnim(pm, SETANIM_TORSO, SBD_WEAPON_STANDING, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDMELEE, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_TUSKEN_STAFF:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
					}
					break;

				case WP_NOGHRI_STICK:
					if (weaponBusy)
					{
						PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
					}
					break;

					// (DH 2026-12-10) the stun baton is aimed and held like the bowcaster (MD9 SP): its own case is gone
				case WP_STUN_BATON:
				case WP_BLASTER:
				case WP_BOWCASTER:
				case WP_DEMP2:
				case WP_FLECHETTE:
				case WP_REPEATER:
				case WP_Z6_ROTARY_CANNON:
				case WP_CONCUSSION:
				case WP_ROCKET_LAUNCHER:
				case WP_DISRUPTOR:

					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{ // weapon is busy, so don't change the anim
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
						{
							if (pm->gent->alt_fire)
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK1);
							}
						}
						else
						{
							if (pm->gent->alt_fire || pm->gent->client->NPC_class == CLASS_BATTLEDROID)
							{ //alt fire
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);// from hip

								if (cg.renderingThirdPerson)
								{
									if (is_walking_and_blocking == qtrue)
									{
										PM_HandleGunnerAim(is_walking_and_blocking);
									}
									else
									{
										if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
										{
											PM_RemoveGunnerAimFlag(qtrue);
										}
									}
								}
							}
							else
							{ //normal fire
								if (cg.renderingThirdPerson)
								{ //third person
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK4); // from shoulder

									if (is_walking_and_blocking == qtrue)
									{
										PM_HandleGunnerAim(is_walking_and_blocking);
									}
									else
									{
										if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
										{
											PM_RemoveGunnerAimFlag(qtrue);
										}
									}
								}
								else
								{ // first person
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP); // from center of body
								}
							}
						}
					}
					else
					{ // weapon is not busy, so set the idle anim
						if (cg.renderingThirdPerson)
						{
							if (pm->cmd.buttons & BUTTON_WALKING)
							{
								if (is_walking_and_blocking == qtrue)
								{
									// battle droids aim from the hip, as they fire (BOTH_ATTACK3 above), not from the shoulder (DH 2026-11-08)
									PM_SetAnim(pm, SETANIM_TORSO, pm->gent->client->NPC_class == CLASS_BATTLEDROID ? TORSO_WEAPONREADY3 : TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);

									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);

									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_TUSKEN_RIFLE:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					// 2026-11-10 (audit): "if (pm->ps->weaponstate != WEAPON_FIRING && pm->ps->weaponstate != WEAPON_CHARGING && pm->p...)" had the same code in both branches; kept one
					if (pm->ps->clientNum)
					{
						if (weaponBusy)
						{
							if (cg.renderingThirdPerson)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (cg.renderingThirdPerson)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_BOT_LASER:
					PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2);
					break;

				case WP_THERMAL:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (weaponBusy)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE10, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND9, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_TRIP_MINE:
				case WP_DET_PACK:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (weaponBusy)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND9, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				default:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{
						if (pm->gent->alt_fire)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (cg.renderingThirdPerson)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						if (pm->gent->alt_fire)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (cg.renderingThirdPerson)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
					}
				}
			}
		}
	}
}

//=========================================================================
// Anim checking utils
//=========================================================================

int PM_GetTurnAnim(const gentity_t* gent, const int anim)
{
	if (!gent)
	{
		return -1;
	}

	switch (anim)
	{
	case BOTH_STAND1_BDROID:
	case BOTH_STAND9IDLE1_ANI:
	case BOTH_STAND9IDLE1_MD:
	case BOTH_STAND1IDLE1_YODA:
	case BOTH_STAND1IDLE1_VADER:
	case BOTH_STAND1IDLE1_GALEN:
	case BOTH_STAND1IDLE1_JANGO:
	case BOTH_STAND1IDLE1_BDROID:
	case BOTH_STAND1IDLE1_CAL:
	case BOTH_STAND1IDLE1_GRIEV:
	case BOTH_STAND1IDLE1_PAL:
	case BOTH_STAND1IDLE1_MAUL:
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_BEN:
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
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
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
	case BOTH_STAND1: //# Standing idle: no weapon: hands down
	case BOTH_STAND1IDLE1: //# Random standing idle
	case BOTH_STAND2: //# Standing idle with a weapon
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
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
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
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
	case BOTH_STAND2IDLE1: //# Random standing idle
	case BOTH_STAND2IDLE2: //# Random standing idle
	case BOTH_STAND3: //# Standing hands behind back: at ease: etc.
	case BOTH_STAND3IDLE1: //# Random standing idle
	case BOTH_STAND4: //# two handed: gun down: relaxed stand
	case BOTH_STAND5: //# standing idle, no weapon, hand down, back straight
	case BOTH_STAND5IDLE1: //# Random standing idle
	case BOTH_STAND6: //# one handed: gun at side: relaxed stand
	case BOTH_STAND2TO4: //# Transition from stand2 to stand4
	case BOTH_STAND4TO2: //# Transition from stand4 to stand2
	case BOTH_GESTURE1: //# Generic gesture: non-specific
	case BOTH_GESTURE2: //# Generic gesture: non-specific
	case BOTH_TALK1: //# Generic talk anim
	case BOTH_TALK2: //# Generic talk anim
	case BOTH_MENUIDLE1:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE4:
	{
		if (PM_HasAnimation(gent, LEGS_TURN1))
		{
			return LEGS_TURN1;
		}
		return -1;
	}
	case BOTH_ATTACK2_JANGO:
	case BOTH_ATTACK2_CLO:
	case BOTH_ATTACK3_BDROID:
	case BOTH_GUARD_IDLE1_BDROID:
	case BOTH_ATTACK_DUAL_JANGO:
	case BOTH_ATTACK_FP_JANGO:
	case BOTH_ATTACK2_MD9:
	case BOTH_MELEE3_MD9:
	case BOTH_MELEEUP_MD9:
	case BOTH_ATTACK1: //# Attack with generic 1-handed weapon
	case BOTH_ATTACK2: //# Attack with generic 2-handed weapon
	case BOTH_ATTACK3: //# Attack with heavy 2-handed weapon
	case BOTH_ATTACK4: //# Attack with ???
	case BOTH_ATTACK_FP:
	case BOTH_ATTACK_DUAL:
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
	case BOTH_GUARD_LOOKAROUND1: //# Cradling weapon and looking around
	case BOTH_GUARD_IDLE1: //# Cradling weapon and standing
	{
		if (PM_HasAnimation(gent, LEGS_TURN2))
		{
			return LEGS_TURN2;
		}
		return -1;
	}
	default:
		return -1;
	}
}

int PM_TurnAnimForLegsAnim(const gentity_t* gent, const int anim)
{
	if (!gent)
	{
		return -1;
	}

	switch (anim)
	{
	case BOTH_STAND1_BDROID:
	case BOTH_STAND9IDLE1_ANI:
	case BOTH_STAND9IDLE1_MD:
	case BOTH_STAND1IDLE1_YODA:
	case BOTH_STAND1IDLE1_VADER:
	case BOTH_STAND1IDLE1_GALEN:
	case BOTH_STAND1IDLE1_JANGO:
	case BOTH_STAND1IDLE1_BDROID:
	case BOTH_STAND1IDLE1_CAL:
	case BOTH_STAND1IDLE1_GRIEV:
	case BOTH_STAND1IDLE1_PAL:
	case BOTH_STAND1IDLE1_MAUL:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STANDYODA_STICK:
	case BOTH_STANDYODAIDLE_STICK:
	case BOTH_STANDYODAIDLE_STICK_YODA:
	case TORSO_WEAPONIDLE2_JANGO:
	case TORSO_WEAPONIDLE2_CLO:
	case TORSO_WEAPONIDLE2_REB:
	case TORSO_WEAPONIDLE2P:
	case TORSO_WEAPONIDLE3_BDROID:
	case TORSO_WEAPONIDLE4_BDROID:
	case BOTH_STAND1_REELO:
	case TORSO_WEAPONIDLE2_MD9:
	case BOTH_STAND1: //# Standing idle: no weapon: hands down
	case BOTH_STAND1IDLE1: //# Random standing idle
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE4:
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND1))
		{
			return BOTH_TURNSTAND1;
		}
		return -1;
	}
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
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
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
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
	case BOTH_SABER_REY_STANCE_MD9:
	case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
	case BOTH_SABEREADY_STANCE_MD9:
	case BOTH_SABERSTAFF_STANCE_ALT_MD9:
	case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
	case BOTH_SABERYODA_STANCE_MD9:
	case BOTH_STAND2: //single-saber, medium style
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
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
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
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
	case BOTH_STAND2IDLE1: //# Random standing idle
	case BOTH_STAND2IDLE2: //# Random standing idle
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND2))
		{
			return BOTH_TURNSTAND2;
		}
		return -1;
	}
	case BOTH_STAND3IDLE1_BDROID:
	case BOTH_STAND3IDLE1_JANGO:
	case BOTH_STAND3: //# Standing hands behind back: at ease: etc.
	case BOTH_GUARD_IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_STAND3IDLE1: //# Random standing idle
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND3))
		{
			return BOTH_TURNSTAND3;
		}
		return -1;
	}
	case BOTH_STAND4: //# two handed: gun down: relaxed stand
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND4))
		{
			return BOTH_TURNSTAND4;
		}
		return -1;
	}
	case BOTH_STAND5_REELO:
	case BOTH_STAND5_MD9:
	case BOTH_STAND5: //# standing idle, no weapon, hand down, back straight
	case BOTH_STAND5IDLE1: //# Random standing idle
	case BOTH_MENUIDLE1:
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND5))
		{
			return BOTH_TURNSTAND5;
		}
		return -1;
	}
	case BOTH_CROUCH1: //# Transition from standing to crouch
	case BOTH_CROUCH1IDLE: //# Crouching idle
	{
		if (PM_HasAnimation(gent, BOTH_TURNCROUCH1))
		{
			return BOTH_TURNCROUCH1;
		}
		return -1;
	}
	default:
		return -1;
	}
}

qboolean PM_InOnGroundAnim(playerState_t* ps)
{
	switch (ps->legsAnim)
	{
#else
qboolean PM_InOnGroundAnim(const int ps)
{
	switch (ps)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
#endif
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
	case BOTH_SLEEP1: //# laying on back-r knee up-r hand on torso
#ifdef SP_GAME
		return qtrue;
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
#endif
	case BOTH_KNOCKDOWN1: //#
	case BOTH_KNOCKDOWN2: //#
	case BOTH_KNOCKDOWN3: //#
	case BOTH_KNOCKDOWN4: //#
	case BOTH_KNOCKDOWN5: //#
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
#ifdef SP_GAME
	case BOTH_LK_DL_ST_T_SB_1_L:
	case BOTH_RELEASED:
		if (ps->legsAnimTimer < 500)
		{
			//pretty much horizontal by this point
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsAnimTimer < 300)
		{
			//pretty much horizontal by this point
			return qtrue;
		}
		break;
#endif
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
#ifdef SP_GAME
		if (ps->legsAnimTimer > PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ps->legsAnim)) - 400)
		{
			//still pretty much horizontal at this point
			return qtrue;
		}
		break;
	default:;
	}

	return qfalse;
}

qboolean PM_InOnGroundAnims(const int anim)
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
#else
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
#endif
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
#ifndef SP_GAME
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
#endif
	case BOTH_SLEEP1: //# laying on back-rknee up-rhand on torso
#ifndef SP_GAME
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
#endif
	case BOTH_KNOCKDOWN1: //#
	case BOTH_KNOCKDOWN2: //#
	case BOTH_KNOCKDOWN3: //#
	case BOTH_KNOCKDOWN4: //#
	case BOTH_KNOCKDOWN5: //#
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
#ifndef SP_GAME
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
#endif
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
#ifdef SP_GAME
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

static qboolean PM_InSpecialDeathAnim()
{
	switch (pm->ps->legsAnim)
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

qboolean PM_InDeathAnim()
{
	//Purposely does not cover stumbledeath and falldeath...
	switch (pm->ps->legsAnim)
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
		return PM_InSpecialDeathAnim();
	}
#else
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
#endif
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

#ifndef SP_GAME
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
#endif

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
#ifdef SP_GAME
	//NOTE: does not check idles or special (cinematic) stands
	switch (anim)
	{
		// the gun stances of the weapon set (g_gunStance)
	case BOTH_STANCE_READY_BLASTER:
	case BOTH_STANCE_READY_BLASTER_IDLE:
	case BOTH_STANCE_READY_PISTOL:
	case BOTH_STANCE_READY_PISTOL_IDLE:
	case BOTH_STANCE_READY_DOUBLE_PISTOL:
	case BOTH_STANCE_READY_DOUBLE_PISTOL_IDLE:
	case BOTH_STANCE_READY_HEAVY:
	case BOTH_STANCE_READY_HEAVY_IDLE:
	case BOTH_STANCE_READY_MINIGUN:
	case BOTH_STANCE_READY_MINIGUN_IDLE:
	case BOTH_STANCE_READY_BAZOOKA:
	case BOTH_STANCE_READY_BAZOOKA_IDLE:
	case BOTH_STANCE_READY_GRENADE:
	case BOTH_STANCE_READY_GRENADE_IDLE:
#else
	if (BG_GunStancePoseAnim(anim))
	{
		return qtrue; // the gun stances of the weapon set (bg_gunStance)
	}
	//NOTE: does not check idles or special (cinematic) stands
	switch (anim)
	{
#endif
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
#ifdef SP_GAME
	case BOTH_STANDMELEE:
#else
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
#endif
	case BOTH_STAND1:
	case BOTH_STAND2:
	case BOTH_STAND3:
	case BOTH_GUARD_IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_STAND4:
	case BOTH_ATTACK3:
#ifdef SP_GAME
	case BOTH_ATTACK_FP:
	case BOTH_ATTACK_FP_JANGO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_ATTACK_DUAL:
	case BOTH_ATTACK_DUAL_JANGO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
#endif
	case BOTH_ATTACK5:
	case BOTH_ATTACK6:
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean PM_StandingidleAnim(const int anim)
{
	//NOTE: does not check idles or special (cinematic) stands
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
	case BOTH_ATTACK3_BDROID:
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
	case BOTH_ATTACK3:
	case BOTH_ATTACK_FP:
	case BOTH_ATTACK_FP_JANGO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_ATTACK_DUAL:
	case BOTH_ATTACK_DUAL_JANGO: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
	case BOTH_ATTACK5:
	case BOTH_ATTACK6:
	case BOTH_MENUIDLE1:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE4:
		return qtrue;
	default:;
	}
	return qfalse;
}
#endif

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

#ifdef SP_GAME
qboolean PM_StabDownAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STABDOWN_STAFF_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_STABDOWN_BACKHAND_MD9:
	case BOTH_STABDOWN:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_LungRollAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_ROLL_STAB:
	case BOTH_LUNGE2_B__T_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_GoingToAttackDown(const playerState_t* ps)
{
	if (PM_StabDownAnim(ps->torsoAnim) //stabbing downward
		|| ps->saberMove == LS_A_LUNGE //lunge
		|| ps->saberMove == LS_A_JUMP_T__B_ //death from above
		|| ps->saberMove == LS_A_JUMP_PALP_ //death from above
		|| ps->saberMove == LS_A_T2B //attacking top to bottom
		|| ps->saberMove == LS_S_T2B //starting at attack downward
		|| PM_SaberInTransition(ps->saberMove) && saberMoveData[ps->saberMove].endQuad == Q_T)
		//transitioning to a top to bottom attack
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_ForceUsingSaberAnim(const int anim)
{
	//saber/acrobatic anims that should prevent you from recharging force power while you're in them...
	switch (anim)
	{
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_FORCEJUMP1_VADER:
	case BOTH_FORCEJUMP1_PAL:
	case BOTH_FORCELAND1_VADER:
	case BOTH_FORCELAND1_PAL:
	case BOTH_FLIP_F_ANI:
	case BOTH_FLIP_F_GALEN:
	case BOTH_FLIP_L_ANI:
	case BOTH_FLIP_L_GALEN:
	case BOTH_FLIP_R_ANI:
	case BOTH_FLIP_R_GALEN:
	case BOTH_DASH_L_GALEN:
	case BOTH_DASH_R_GALEN:
	case BOTH_GRAPPLE_PULL:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_ARIAL_LEFT_MD9:
	case BOTH_ARIAL_RIGHT_MD9:
	case BOTH_BUTTERFLY_FL1_MD9:
	case BOTH_FJSS_TR_BL_MD9:
	case BOTH_FLIP_B_MD9:
	case BOTH_FLIP_BACK1_MD9:
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_SMASHDOWN_SINGLE_MD9:
	case BOTH_SMASHDOWN_STAFF_MD9:
	case BOTH_A5_SPECIAL_MD9:
	case BOTH_ALORA_FLIP_2_MD2_MD9:
	case BOTH_ALORA_FLIP_B_MD2_MD9:
	case BOTH_GRIEVOUS_LUNGE_MD9:
	case BOTH_GRIEVOUS_SPIN_MD9:
	case BOTH_YODA_SPECIAL_MD9:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_FORCELONGLEAP_START:
	case BOTH_FORCEJUMPDASH_START:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_FORCEWALLRUNFLIP_START:
	case BOTH_FORCEWALLRUNFLIP_END:
	case BOTH_FORCEWALLRUNFLIP_ALT:
	case BOTH_FORCEWALLREBOUND_FORWARD:
	case BOTH_FORCEWALLREBOUND_LEFT:
	case BOTH_FORCEWALLREBOUND_BACK:
	case BOTH_FORCEWALLREBOUND_RIGHT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_FLIP_HOLD7:
	case BOTH_FLIP_LAND:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
	case BOTH_FLIP_LEFT:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_ALORA_FLIP_B_MD2:
	case BOTH_ALORA_FLIP_B:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_LEFT:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_RUN_LEFT_STOP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_FORCEJUMP1:
	case BOTH_FORCEJUMP2:
	case BOTH_FORCEINAIR1:
	case BOTH_FORCELAND1:
	case BOTH_FORCEJUMPBACK1:
	case BOTH_FORCEINAIRBACK1:
	case BOTH_FORCELANDBACK1:
	case BOTH_FORCEJUMPLEFT1:
	case BOTH_FORCEINAIRLEFT1:
	case BOTH_FORCELANDLEFT1:
	case BOTH_FORCEJUMPRIGHT1:
	case BOTH_FORCEINAIRRIGHT1:
	case BOTH_FORCELANDRIGHT1:
	case BOTH_FLIP_F:
	case BOTH_FLIP_B:
	case BOTH_FLIP_L:
	case BOTH_FLIP_R:
	case BOTH_ALORA_FLIP_1_MD2:
	case BOTH_ALORA_FLIP_2_MD2:
	case BOTH_ALORA_FLIP_3_MD2:
	case BOTH_ALORA_FLIP_1:
	case BOTH_ALORA_FLIP_2:
	case BOTH_ALORA_FLIP_3:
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
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_WALL_FLIP_BACK2:
	case BOTH_SPIN1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_DEFLECTSLASH__R__L_FIN:
	case BOTH_ARIAL_F1:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean G_HasKnockdownAnims(const gentity_t* ent)
{
	if (PM_HasAnimation(ent, BOTH_KNOCKDOWN1)
		&& PM_HasAnimation(ent, BOTH_KNOCKDOWN2)
		&& PM_HasAnimation(ent, BOTH_KNOCKDOWN3)
		&& PM_HasAnimation(ent, BOTH_KNOCKDOWN4)
		&& PM_HasAnimation(ent, BOTH_KNOCKDOWN5)
		&& PM_HasAnimation(ent, BOTH_SLAPDOWNRIGHT)
		&& PM_HasAnimation(ent, BOTH_SLAPDOWNLEFT))
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_InAttackRoll(const int anim)
{
	switch (anim)
	{
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
		return qtrue;
	default:;
	}
	return qfalse;
}
#endif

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
#ifndef SP_GAME
int BG_AnimLength(const int index, const animNumber_t anim);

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

qboolean BG_SaberInReturn(const int move)
{
	return PM_SaberInReturn(move);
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

qboolean PM_SpinningAnim(const int anim)
{
	return PM_SpinningSaberAnim(anim);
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
#endif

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
#ifdef SP_GAME
		return static_cast<qboolean>(PM_SuperBreakLoseAnim(anim) || PM_SuperBreakWinAnim(anim));
	default:;
	}
	return qfalse;
}

qboolean PM_GetupAnimNoMove(const int legsAnim)
{
	switch (legsAnim)
	{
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
		return qtrue;
	default:;
	}
	return qfalse;
}
#else
		return qtrue;
	default:;
	}
	return PM_SuperBreakLoseAnim(anim) || PM_SuperBreakWinAnim(anim);
}
#endif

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

#ifndef SP_GAME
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
#endif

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

#ifdef SP_GAME
qboolean PM_SaberInRollStab(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_ROLL_STAB:
		return qtrue;
	default:;
	}

	return qfalse;
}

qboolean PM_SaberInLungeStab(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_A_LUNGE:
		return qtrue;
	default:;
	}

	return qfalse;
}
#endif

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
#ifndef SP_GAME
	case LS_LEAP_ATTACK2:
#endif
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

qboolean PM_CanRollFromSoulCal(const playerState_t* ps)
{
	if (ps->legsAnim == BOTH_A7_SOULCAL
		&& ps->SHR_legsAnimTimer < 700
		&& ps->SHR_legsAnimTimer > 250)
	{
		return qtrue;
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

#ifdef SP_GAME
qboolean BG_AnimIsSurrenderingandRequiresResponce(const int anim)
{
	switch (anim)
	{
	case PLAYER_SURRENDER_START:
	case BOTH_COWER1_START:
#else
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

int BG_ResolveOwnSkelAnim(const animation_t* animations, const int anim, const qboolean legs)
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
	const float ledgeSpeed = BG_LedgeAnimSpeed(ps->PlayerEffectFlags, anim); // quicker on a ledge with Force Jump 2 or more
	editAnimSpeed *= ledgeSpeed;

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
				ps->torsoTimer = (int)(ps->torsoTimer / ledgeSpeed);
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
				// (2026-12-24) the ledge speed on its own, as SP divides by it: with it in the sum below a climb at twice its
				// speed had no time left, it was over at once and he fell off the ledge
				const int speedDif = dur - dur * (editAnimSpeed / ledgeSpeed);
				dur += speedDif;
				dur = (int)(dur / ledgeSpeed);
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
				ps->legsTimer = (int)(ps->legsTimer / ledgeSpeed);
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
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}
