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

#include "cgame/cgi_names.h"

#ifdef SP_GAME
#include "cgame/cg_media.h"
#include "cgame/cg_holster.h"
#include "cgame/FxScheduler.h"

#include "client/vmachine.h"
#include "g_local.h"

#include "qcommon/sstring.h"
#include "qcommon/ojk_saved_game_helper.h"
#include "game/wp_saber.h"
#include "game/md_brushcrates.h"
#include "game/md_closedmodel.h"
#include <map>
#include <g_shared.h>
#include <qcommon\q_math.h>
#include <bg_public.h>
#include <ghoul2_shared.h>
#include <statindex.h>
#include <g_vehicles.h>
#include "cgame/FxPrimitives.h"
#include <g_public.h>
#include "cgame/FxUtil.h"
#include <qcommon\q_color.h>
#include "game/surfaceflags.h"
#include <icarus\StdAfx.h>
#include <cassert>
#include <string.h>
#include <cstdarg>
#else
// cg_main.c -- initialization and primary entry point for cgame
#include "cgame/cg_local.h"

#include "ui/ui_shared.h"
#include <game\bg_weapons.h>
#endif
#include <qcommon\q_string.h>
#ifdef SP_GAME
#include <weapons.h>
#include "cgame/cg_camera.h"
#include <iterator>
#include <rd-common\tr_types.h>
#else
#include <stdlib.h>
#include <string.h>
#include <qcommon\qfiles.h>
#include <ui\menudef.h>
#include <qcommon\q_color.h>
#include <game\bg_vehicles.h>
#include <game\bg_public.h>
#endif
#include <qcommon\q_shared.h>
#ifdef SP_GAME
#include <g_items.h>
#endif
#include <qcommon\q_platform.h>
#ifdef SP_GAME
#include "cgame/cg_local.h"

//NOTENOTE: Be sure to change the mirrored code in g_shared.h
using namePrecache_m = std::map<sstring_t, unsigned char>;
extern namePrecache_m* as_preCacheMap;
extern void CG_RegisterNPCCustomSounds(clientInfo_t* ci);
extern int G_ParseAnimFileSet(const char* skeletonName, const char* modelName = nullptr);
extern void CG_DrawDataPadInventorySelect();
extern void G_StartNextItemEffect(gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f,
	int spin_time = 0);

void CG_Init(int serverCommandSequence);
qboolean CG_ConsoleCommand();
void CG_Shutdown();
int CG_GetCameraPos(vec3_t camerapos);
int CG_GetCameraAng(vec3_t cameraang);
void UseItem(int itemNum);
const char* CG_DisplayBoxedText(int iBoxX, int iBoxY, int iBoxWidth, int iBoxHeight,
	const char* psText, int iFontHandle, float fScale,
	const vec4_t v4Color);

constexpr auto NUM_CHUNKS = 6;
/*
Ghoul2 Insert Start
*/

void CG_ResizeG2Bolt(boltInfo_v* bolt, int newCount);
void CG_ResizeG2Surface(surfaceInfo_v* surface, int newCount);
void CG_ResizeG2Bone(boneInfo_v* bone, int newCount);
void CG_ResizeG2(CGhoul2Info_v* ghoul2, int newCount);
void CG_ResizeG2TempBone(mdxaBone_v* tempBone, int newCount);
/*
Ghoul2 Insert End
*/

void CG_LoadHudMenu();
int inv_icons[INV_MAX];
const char* inv_names[] =
{
	"ELECTROBINOCULARS",
	"BACTA CANISTER",
	"SEEKER",
	"LIGHT AMP GOGGLES",
	"ASSAULT SENTRY",
	"GOODIE KEY",
	"GOODIE KEY",
	"GOODIE KEY",
	"GOODIE KEY",
	"GOODIE KEY",
	"SECURITY KEY",
	"SECURITY KEY",
	"SECURITY KEY",
	"SECURITY KEY",
	"SECURITY KEY",
	"CLOAK",
	//"JETPACK",
	"BARRIER",
};

int force_icons[NUM_FORCE_POWERS];
int force_icons_off[NUM_FORCE_POWERS]; // the weapon wheel's dimmed copies (CG_MDWheel_OffIcon)
static int flame_force_icon = 0; // gfx/hud/i_icon_flame: Force Lightning slot for flamethrower users

void CG_DrawDataPadHUD(const centity_t* cent);
void CG_DrawDataPadObjectives(const centity_t* cent);
void CG_DrawIconBackground();
void CG_DrawDataPadIconBackground(int backgroundType);
void CG_DrawDataPadWeaponSelect();
void CG_DrawDataPadForceSelect();

/*
================
vmMain

This is the only way control passes into the cgame module.
This must be the very first function compiled into the .q3vm file
================
*/
extern "C" Q_EXPORT intptr_t QDECL vmMain(const intptr_t command, const intptr_t arg0, intptr_t arg1, intptr_t arg2,
	intptr_t arg3,
	intptr_t arg4, intptr_t arg5, intptr_t arg6, intptr_t arg7)
{
	centity_t* cent = nullptr;

	switch (command)
	{
	case CG_INIT:
		CG_Init(arg0);
		return 0;
	case CG_SHUTDOWN:
		CG_Shutdown();
		return 0;
	case CG_CONSOLE_COMMAND:
		return CG_ConsoleCommand();
	case CG_DRAW_ACTIVE_FRAME:
		CG_DrawActiveFrame(arg0, static_cast<stereoFrame_t>(arg1));
		return 0;
	case CG_CROSSHAIR_PLAYER:
		return CG_CrosshairPlayer();
	case CG_CAMERA_POS:
		return CG_GetCameraPos(reinterpret_cast<float*>(arg0));
	case CG_CAMERA_ANG:
		return CG_GetCameraAng(reinterpret_cast<float*>(arg0));
		/*
		Ghoul2 Insert Start
		*/
	case CG_RESIZE_G2:
		CG_ResizeG2(reinterpret_cast<CGhoul2Info_v*>(arg0), arg1);
		return 0;
	case CG_RESIZE_G2_BOLT:
		CG_ResizeG2Bolt(reinterpret_cast<boltInfo_v*>(arg0), arg1);
		return 0;
	case CG_RESIZE_G2_BONE:
		CG_ResizeG2Bone(reinterpret_cast<boneInfo_v*>(arg0), arg1);
		return 0;
	case CG_RESIZE_G2_SURFACE:
		CG_ResizeG2Surface(reinterpret_cast<surfaceInfo_v*>(arg0), arg1);
		return 0;
	case CG_RESIZE_G2_TEMPBONE:
		CG_ResizeG2TempBone(reinterpret_cast<mdxaBone_v*>(arg0), arg1);
		return 0;

		/*
		Ghoul2 Insert End
		*/
	case CG_DRAW_DATAPAD_HUD:
		if (cg.snap)
		{
			cent = &cg_entities[cg.snap->ps.clientNum];
			CG_DrawDataPadHUD(cent);
		}
		return 0;

	case CG_DRAW_DATAPAD_OBJECTIVES:
		if (cg.snap)
		{
			cent = &cg_entities[cg.snap->ps.clientNum];
			CG_DrawDataPadObjectives(cent);
		}
		return 0;

	case CG_DRAW_DATAPAD_WEAPONS:
		if (cg.snap)
		{
			CG_DrawDataPadIconBackground(ICON_WEAPONS);
			CG_DrawDataPadWeaponSelect();
		}
		return 0;
	case CG_DRAW_DATAPAD_INVENTORY:
		if (cg.snap)
		{
			CG_DrawDataPadIconBackground(ICON_INVENTORY);
			CG_DrawDataPadInventorySelect();
		}
		return 0;
	case CG_DRAW_DATAPAD_FORCEPOWERS:
		if (cg.snap)
		{
			CG_DrawDataPadIconBackground(ICON_FORCE);
			CG_DrawDataPadForceSelect();
		}
		return 0;
	default:;
	}
	return -1;
}

vmCvar_t r_ratiofix;

static void CG_Set2DRatio()
{
	if (r_ratiofix.integer)
	{
		cgs.widthRatioCoef = static_cast<float>(SCREEN_WIDTH * cgs.glconfig.vidHeight) / static_cast<float>(
			SCREEN_HEIGHT * cgs.glconfig.vidWidth);
	}
	else
	{
		cgs.widthRatioCoef = 1.0f;
	}
}

/*
Ghoul2 Insert Start
*/

void CG_ResizeG2Bolt(boltInfo_v* bolt, const int newCount)
{
	bolt->resize(newCount);
}

void CG_ResizeG2Surface(surfaceInfo_v* surface, const int newCount)
{
	surface->resize(newCount);
}

void CG_ResizeG2Bone(boneInfo_v* bone, const int newCount)
{
	bone->resize(newCount);
}

void CG_ResizeG2(CGhoul2Info_v* ghoul2, const int newCount)
{
	ghoul2->resize(newCount);
}

void CG_ResizeG2TempBone(mdxaBone_v* tempBone, const int newCount)
{
	tempBone->resize(newCount);
}

/*
Ghoul2 Insert End
*/

cg_t cg;
cgs_t cgs;
centity_t cg_entities[MAX_GENTITIES];

centity_t* cg_permanents[MAX_GENTITIES];
int cg_numpermanents = 0;

weaponInfo_t cg_weapons[WP_NUM_WEAPONS]; // WP_NUM_WEAPONS: 33 with the Z-6 (MAX_WEAPONS is 32)
itemInfo_t cg_items[MAX_ITEMS];

using inventoryInfo_t = struct
{
	qboolean registered; // Has the player picked it up
	qboolean active; // Is it the chosen inventory item
	int count; // Count of items.
	char description[128];
};

inventoryInfo_t cg_inventory[INV_MAX];

vmCvar_t cg_runpitch;
vmCvar_t cg_runroll;
vmCvar_t cg_bobup;
vmCvar_t cg_bobpitch;
vmCvar_t cg_bobroll;
vmCvar_t cg_shadows;
vmCvar_t cg_renderToTextureFX;
vmCvar_t cg_shadowCullDistance;
vmCvar_t cg_footsteps;
vmCvar_t cg_saberEntMarks;
vmCvar_t cg_paused;
vmCvar_t cg_drawTimer;
vmCvar_t cg_drawFPS;
vmCvar_t cg_clothForcePush;
vmCvar_t cg_clothExplosion;
vmCvar_t cg_clothFans;
vmCvar_t cg_clothMapExplosion;
vmCvar_t cg_traceCull;
vmCvar_t cg_drawSnapshot;
vmCvar_t cg_drawAmmoWarning;
vmCvar_t cg_drawCrosshair;
vmCvar_t cg_drawCrosshairNames;
vmCvar_t cg_DrawCrosshairItem;
vmCvar_t cg_crosshairIdentifyTarget;
vmCvar_t cg_dynamicCrosshair;
vmCvar_t cg_adaptiveCrosshair;
vmCvar_t cg_crosshairForceHint;
vmCvar_t cg_crosshairX;
vmCvar_t cg_crosshairY;
vmCvar_t cg_crosshairSize;
vmCvar_t cg_crosshairDualSize;
vmCvar_t cg_weaponcrosshairs;
vmCvar_t cg_draw2D;
vmCvar_t cg_drawStatus;
vmCvar_t cg_drawHUD;
vmCvar_t cg_debugAnim;
#ifndef FINAL_BUILD
vmCvar_t	cg_debugAnimTarget;
#endif
vmCvar_t cg_gun_frame;
vmCvar_t cg_gun_x;
vmCvar_t cg_gun_y;
vmCvar_t cg_gun_z;
vmCvar_t cg_debugSaber;
vmCvar_t cg_debugEvents;
vmCvar_t cg_errorDecay;
vmCvar_t cg_addMarks;
vmCvar_t cg_drawGun;
vmCvar_t cg_autoswitch;
vmCvar_t cg_simpleItems;
vmCvar_t cg_fov;
vmCvar_t cg_fovAspectAdjust;
vmCvar_t cg_sprintFov; // sprint camera (2026-10-31): degrees the view widens while sprinting (0 = off)
vmCvar_t cg_sprintFovTime; // sprint camera: ms to ease in / out
vmCvar_t cg_endcredits;
vmCvar_t cg_updatedDataPadForcePower1;
vmCvar_t cg_updatedDataPadForcePower2;
vmCvar_t cg_updatedDataPadForcePower3;
vmCvar_t cg_updatedDataPadObjective;
vmCvar_t cg_drawBreath;
vmCvar_t cg_drawAirBar;
vmCvar_t cg_saberSliceCaps;
vmCvar_t cg_saberSliceCoolTime;
vmCvar_t cg_saberSliceRenderer;
vmCvar_t cg_roffdebug;
#ifndef FINAL_BUILD
vmCvar_t	cg_roffval1;
vmCvar_t	cg_roffval2;
vmCvar_t	cg_roffval3;
vmCvar_t	cg_roffval4;
#endif
vmCvar_t cg_thirdPerson;
vmCvar_t cg_thirdPersonRange;
vmCvar_t cg_thirdPersonMaxRange;
vmCvar_t cg_thirdPersonAngle;
vmCvar_t cg_thirdPersonPitchOffset;
vmCvar_t cg_thirdPersonVertOffset;
vmCvar_t cg_thirdPersonCameraDamp;
vmCvar_t cg_thirdPersonTargetDamp;
vmCvar_t cg_gunAutoFirst;

vmCvar_t cg_thirdPersonAlpha;
vmCvar_t cg_thirdPersonAutoAlpha;
vmCvar_t cg_thirdPersonHorzOffset;

vmCvar_t cg_stereoSeparation;
vmCvar_t cg_developer;
vmCvar_t cg_timescale;
vmCvar_t cg_skippingcin;

vmCvar_t cg_pano;
vmCvar_t cg_panoNumShots;

vmCvar_t fx_freeze;
vmCvar_t fx_debug;
vmCvar_t fx_optimizedParticles;

vmCvar_t cg_missionInfoFlashTime;
vmCvar_t cg_hudFiles;

vmCvar_t cg_neverHearThatDumbBeepingSoundAgain;

vmCvar_t cg_VariantSoundCap; // 0 = no capping, else cap to (n) max (typically just 1, but allows more)
vmCvar_t cg_turnAnims;
vmCvar_t cg_motionBoneComp;
vmCvar_t cg_distributeMBCorrection;
vmCvar_t cg_reliableAnimEvents;

vmCvar_t cg_smoothPlayerPos;
vmCvar_t cg_smoothPlayerPlat;
vmCvar_t cg_smoothPlayerPlatAccel;
vmCvar_t cg_g2Marks;
vmCvar_t fx_expensivePhysics;
vmCvar_t cg_debugHealthBars;
vmCvar_t cg_drawblockpointbar;
vmCvar_t cg_drawStaminaBar;

vmCvar_t cg_SFXSabers;
vmCvar_t cg_SFXSabersGlowSize;
vmCvar_t cg_SFXSabersCoreSize;
vmCvar_t cg_saberSolidCore;
vmCvar_t cg_saberLightClassic;

vmCvar_t cg_SFXSabersGlowSizeBF2;
vmCvar_t cg_SFXSabersCoreSizeBF2;
vmCvar_t cg_SFXSabersGlowSizeSFX;
vmCvar_t cg_SFXSabersCoreSizeSFX;
vmCvar_t cg_SFXSabersGlowSizeEP1;
vmCvar_t cg_SFXSabersCoreSizeEP1;
vmCvar_t cg_SFXSabersGlowSizeEP2;
vmCvar_t cg_SFXSabersCoreSizeEP2;
vmCvar_t cg_SFXSabersGlowSizeEP3;
vmCvar_t cg_SFXSabersCoreSizeEP3;
vmCvar_t cg_SFXSabersGlowSizeOT;
vmCvar_t cg_SFXSabersCoreSizeOT;
vmCvar_t cg_SFXSabersGlowSizeTFA;
vmCvar_t cg_SFXSabersCoreSizeTFA;
vmCvar_t cg_SFXSabersGlowSizeCSM;
vmCvar_t cg_SFXSabersCoreSizeCSM;

vmCvar_t cg_ignitionSpeed;
vmCvar_t cg_ignitionSpeedstaff;
vmCvar_t cg_ignitionSpeedvader;

vmCvar_t cg_smoothCamera;
vmCvar_t cg_speedTrail;
vmCvar_t cg_precacheWeaponVariants;
vmCvar_t cg_gunCounters; // 2026-11-16: ammo counters on the SJE guns' first-person models (0 = off)
vmCvar_t cg_variantViewModels; // 2026-11-16: the SJE guns use their own first-person models (0 = the base weapon's)
vmCvar_t cg_saberLightRadius; // saber-only light (DH 2026-10-27): cg_saberLightRadius / cg_saberLightIntensity scale only lightsaber light, on top of r_dlightRadius / r_dlightIntensity
vmCvar_t cg_lightningFxInterval; // force lightning bolt copies (DH 2026-11-02)
vmCvar_t cg_lightningMarks; // force lightning scorch marks (DH 2026-11-02)
vmCvar_t cg_lightningMarkInterval;
vmCvar_t cg_saberLightIntensity;
vmCvar_t cg_wheelSlowmo; // weapon / force wheel (cg_main.cpp): 1 = the game runs at a quarter speed while it is open
vmCvar_t cg_wheelHold; // weapon / force wheel: 0 = a press opens it and it stays open (as MD), 1 = held open (old)
vmCvar_t cg_fovViewmodel;
vmCvar_t cg_fovViewmodelAdjust;

vmCvar_t cg_scaleVehicleSensitivity;
vmCvar_t cg_scaleJoystickSensitivity;
vmCvar_t cg_vehicleStickYaw;
vmCvar_t cg_vehicleStickPitch;
vmCvar_t cg_vehicleStickEaseIn;
vmCvar_t cg_fighterCamTight; // (2026-10-13)
vmCvar_t cg_vehCamPreset; // (2026-12-14) the vehicle camera (cg_view.cpp)
vmCvar_t cg_vehCamDistance;
vmCvar_t cg_vehCamFx;
vmCvar_t cg_vehCamShake;
vmCvar_t cg_vehCamRoll;

vmCvar_t cg_SaberInnonblockableAttackWarning;
vmCvar_t cg_IsSaberDoingAttackDamage;
vmCvar_t cg_DebugSaberCombat;

vmCvar_t cg_drawRadar;
vmCvar_t cg_dynamicHud; // the HUD fades out when the player is not in action (CG_DynamicHudAlpha, cg_draw.cpp)
vmCvar_t cg_dynamicHudTime; // how long (ms) the HUD stays after the last action before it fades out
vmCvar_t cg_dynamicHudRange; // an enemy within this range (and in sight, or after the player) keeps the HUD on
vmCvar_t cg_drawVehLeadIndicator; // flying a fighter: where to aim at a moving enemy ship (CG_DrawVehicleTargets)

vmCvar_t cg_trueguns;
vmCvar_t cg_holsteredweapons; // cg_holster.cpp: 0 = off, 1 = the player only, 2 = everyone
vmCvar_t cg_holsterHide; // cg_holster.cpp: the guns the player doesn't carry on his body (hex mask of weapon numbers; weapon wheel "Holster")
vmCvar_t cg_holsterdebug;
vmCvar_t cg_holsterdebug_boneindex;
vmCvar_t cg_holsterdebug_posoffset;
vmCvar_t cg_blasterHipPullIn; // SS_BLASTER (2026-10-15): how far the left hip blaster style pistol moves in towards the body
vmCvar_t cg_holsterdebug_angoffset;
vmCvar_t cg_fpls;
vmCvar_t cg_trueroll;
vmCvar_t cg_trueflip;
vmCvar_t cg_truespin;
vmCvar_t cg_truemoveroll;
vmCvar_t cg_truesaberonly;
vmCvar_t cg_trueeyeposition;
vmCvar_t cg_trueinvertsaber;
vmCvar_t cg_truefov;
vmCvar_t cg_truebobbing;
vmCvar_t cg_awardsounds;

vmCvar_t cg_weaponBob;
vmCvar_t cg_fallingBob;

vmCvar_t cg_gunMomentumDamp;
vmCvar_t cg_gunMomentumFall;
vmCvar_t cg_gunMomentumEnable;
vmCvar_t cg_gunMomentumInterval;

vmCvar_t cg_jumpSounds;
vmCvar_t cg_rollSounds;

vmCvar_t cg_missionstatusscreen;

vmCvar_t cg_com_outcast;

vmCvar_t cg_drawwidescreenmodesp;

vmCvar_t cg_SpinningBarrels;

vmCvar_t cg_Weather;

vmCvar_t cg_hudRatio;
vmCvar_t cg_hudScale;

vmCvar_t cg_newgameplusJKA;

vmCvar_t cg_newgameplusJKO;

vmCvar_t cg_saberLockCinematicCamera;
vmCvar_t cg_saberLockMeter;

vmCvar_t cg_AimingCinematicCamera;
vmCvar_t cg_aimShoulder;
vmCvar_t cg_aimCamHorzOffset;

vmCvar_t cg_com_rend2;

vmCvar_t cg_textprintscale;
vmCvar_t cg_subtitleSize; // (2026-10-13) g_subtitlesize

using cvarTable_t = struct
{
	vmCvar_t* vmCvar;
	const char* cvarName;
	const char* defaultString;
	int cvarFlags;
};

static cvarTable_t cvarTable[] = {
	{ &cg_autoswitch, "cg_autoswitch", "1", CVAR_ARCHIVE },
	{ &cg_drawGun, "cg_drawGun", "1", CVAR_ARCHIVE },
	{ &cg_fov, "cg_fov", "80", CVAR_ARCHIVE },
	{ &cg_fovAspectAdjust, "cg_fovAspectAdjust", "1", CVAR_ARCHIVE },
	{ &cg_sprintFov, "cg_sprintFov", "15", CVAR_ARCHIVE },
	{ &cg_sprintFovTime, "cg_sprintFovTime", "300", CVAR_ARCHIVE },
	{ &cg_stereoSeparation, "cg_stereoSeparation", "0.4", CVAR_ARCHIVE },
	{ &cg_shadows, "cg_shadows", "3", CVAR_ARCHIVE },
	{ &cg_renderToTextureFX, "cg_renderToTextureFX", "1", CVAR_ARCHIVE },
	{ &cg_shadowCullDistance, "r_shadowRange", "1000", CVAR_ARCHIVE },
	{ &cg_footsteps, "cg_footsteps", "3", CVAR_ARCHIVE },
	//1 = sounds, 2 = sounds & effects, 3 = sounds, effects & marks, 4 = always
	{ &cg_saberEntMarks, "cg_saberEntMarks", "1", CVAR_ARCHIVE },

	{ &cg_draw2D, "cg_draw2D", "1", CVAR_ARCHIVE },
	{ &cg_drawStatus, "cg_drawStatus", "1", CVAR_ARCHIVE },
	{ &cg_drawHUD, "cg_drawHUD", "1", 0 },
	{ &cg_drawTimer, "cg_drawTimer", "0", CVAR_ARCHIVE },
	{ &cg_drawFPS, "cg_drawFPS", "1", CVAR_ARCHIVE },
	{ &cg_clothForcePush, "cg_clothForcePush", "2", CVAR_ARCHIVE },	// force push/pull blows capes and robes (0 = off, 2 = twice as strong)
	{ &cg_clothExplosion, "cg_clothExplosion", "2", CVAR_ARCHIVE },	// explosions blow capes and robes (0 = off, 2 = twice as strong)
	{ &cg_clothMapExplosion, "cg_clothMapExplosion", "2", CVAR_ARCHIVE },	// the map's explosions (crates, barrels, breakables) blow capes and robes (0 = off, 2 = twice as strong)
	{ &cg_clothFans, "cg_clothFans", "2", CVAR_ARCHIVE },	// the map's pushers (jump pads, air streams) blow capes and robes (0 = off, 2 = stream twice as far ahead of the push)
	{ &cg_traceCull, "cg_traceCull", "1", CVAR_ARCHIVE },	// cgame traces skip entities their move can't reach (0 = test them all, as before)
	{ &cg_drawSnapshot, "cg_drawSnapshot", "0", CVAR_ARCHIVE },
	{ &cg_drawAmmoWarning, "cg_drawAmmoWarning", "1", CVAR_ARCHIVE },
	{ &cg_drawCrosshair, "cg_drawCrosshair", "1", CVAR_ARCHIVE },
	{ &cg_dynamicCrosshair, "cg_dynamicCrosshair", "1", CVAR_ARCHIVE },
	{ &cg_adaptiveCrosshair, "cg_adaptiveCrosshair", "1", CVAR_ARCHIVE },
	{ &cg_drawCrosshairNames, "cg_drawCrosshairNames", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },
	{ &cg_DrawCrosshairItem, "cg_DrawCrosshairItem", "1", CVAR_ARCHIVE },
	// NOTE : I also create this in UI_Init()
	{ &cg_crosshairIdentifyTarget, "cg_crosshairIdentifyTarget", "1", CVAR_ARCHIVE },
	{ &cg_crosshairForceHint, "cg_crosshairForceHint", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },
	{ &cg_endcredits, "cg_endcredits", "0", 0 },
	{ &cg_updatedDataPadForcePower1, "cg_updatedDataPadForcePower1", "0", 0 },
	{ &cg_updatedDataPadForcePower2, "cg_updatedDataPadForcePower2", "0", 0 },
	{ &cg_updatedDataPadForcePower3, "cg_updatedDataPadForcePower3", "0", 0 },
	{ &cg_updatedDataPadObjective, "cg_updatedDataPadObjective", "0", 0 },

	{ &cg_crosshairSize, "cg_crosshairSize", "20", CVAR_ARCHIVE },
	{ &cg_crosshairDualSize, "cg_crosshairDualSize", "30", CVAR_ARCHIVE },
	{ &cg_weaponcrosshairs, "cg_weaponcrosshairs", "1", CVAR_ARCHIVE },
	{ &cg_crosshairX, "cg_crosshairX", "0", CVAR_ARCHIVE },
	{ &cg_crosshairY, "cg_crosshairY", "0", CVAR_ARCHIVE },
	{ &cg_simpleItems, "cg_simpleItems", "0", CVAR_ARCHIVE },
	// NOTE : I also create this in UI_Init()
	{ &cg_addMarks, "cg_marks", "1", CVAR_ARCHIVE },
	// NOTE : I also create these weapon sway cvars in UI_Init()
	{ &cg_runpitch, "cg_runpitch", "0.002", CVAR_ARCHIVE },
	{ &cg_runroll, "cg_runroll", "0.005", CVAR_ARCHIVE },
	{ &cg_bobup, "cg_bobup", "0.005", CVAR_ARCHIVE },
	{ &cg_bobpitch, "cg_bobpitch", "0.002", CVAR_ARCHIVE },
	{ &cg_bobroll, "cg_bobroll", "0.002", CVAR_ARCHIVE },

	{ &cg_debugAnim, "cg_debuganim", "0", CVAR_CHEAT },
#ifndef FINAL_BUILD
	{ &cg_debugAnimTarget, "cg_debugAnimTarget", "0", CVAR_CHEAT },
#endif
	{ &cg_gun_frame, "gun_frame", "0", CVAR_CHEAT },
	{ &cg_gun_x, "cg_gunX", "0", CVAR_ARCHIVE },
	{ &cg_gun_y, "cg_gunY", "0", CVAR_ARCHIVE },
	{ &cg_gun_z, "cg_gunZ", "0", CVAR_ARCHIVE },
	{ &cg_debugSaber, "cg_debugsaber", "0", CVAR_CHEAT },
	{ &cg_debugEvents, "cg_debugevents", "0", CVAR_CHEAT },
	{ &cg_errorDecay, "cg_errordecay", "100", 0 },

	{ &cg_drawBreath, "cg_drawBreath", "0", CVAR_ARCHIVE }, // Added 11/07/02
	{ &cg_saberSliceCaps, "cg_saberSliceCaps", "0", CVAR_ARCHIVE }, // old saber slice cut face discs: 0 off (the renderers draw the inside of the model), 1 vanilla renderer only, 2 always
	{ &cg_saberSliceCoolTime, "cg_saberSliceCoolTime", "6000", CVAR_ARCHIVE }, // ms for a saber cut face to cool from orange to dark red
	{ &cg_saberSliceRenderer, "cl_renderer", "rd-vanilla", 0 }, // read only: which renderer draws the cut faces
	{ &cg_drawAirBar, "cg_drawAirBar", "1", CVAR_ARCHIVE }, // blue breath bar above the HUD while air runs out under water (DH 2026-10-25)
	{ &cg_roffdebug, "cg_roffdebug", "0" },
#ifndef FINAL_BUILD
	{ &cg_roffval1, "cg_roffval1", "0" },
	{ &cg_roffval2, "cg_roffval2", "0" },
	{ &cg_roffval3, "cg_roffval3", "0" },
	{ &cg_roffval4, "cg_roffval4", "0" },
#endif
	{ &cg_thirdPerson, "cg_thirdPerson", "1", CVAR_SAVEGAME },
	{ &cg_thirdPersonRange, "cg_thirdPersonRange", "90", CVAR_ARCHIVE },
	{ &cg_thirdPersonMaxRange, "cg_thirdPersonMaxRange", "150", 0 },
	{ &cg_thirdPersonAngle, "cg_thirdPersonAngle", "0", 0 },
	{ &cg_thirdPersonPitchOffset, "cg_thirdPersonPitchOffset", "0", 0 },
	{ &cg_thirdPersonVertOffset, "cg_thirdPersonVertOffset", "16", 0 },
	{ &cg_thirdPersonCameraDamp, "cg_thirdPersonCameraDamp", "0.3", 0 },
	{ &cg_thirdPersonTargetDamp, "cg_thirdPersonTargetDamp", "0.5", 0 },

	{ &cg_drawRadar, "cg_drawRadar", "1", CVAR_ARCHIVE },
	{ &cg_dynamicHud, "cg_dynamicHud", "1", CVAR_ARCHIVE },
	{ &cg_dynamicHudTime, "cg_dynamicHudTime", "15000", CVAR_ARCHIVE },
	{ &cg_dynamicHudRange, "cg_dynamicHudRange", "1024", CVAR_ARCHIVE },
	{ &cg_drawVehLeadIndicator, "cg_drawVehLeadIndicator", "1", CVAR_ARCHIVE },

	{ &cg_thirdPersonHorzOffset, "cg_thirdPersonHorzOffset", "0", 0 },
	{ &cg_thirdPersonAlpha, "cg_thirdPersonAlpha", "1.0", CVAR_ARCHIVE },
	{ &cg_thirdPersonAutoAlpha, "cg_thirdPersonAutoAlpha", "0", 0 },
	// NOTE: also declare this in UI_Init
	{ &cg_gunAutoFirst, "cg_gunAutoFirst", "0", CVAR_ARCHIVE },

	{ &cg_pano, "pano", "0", 0 },
	{ &cg_panoNumShots, "panoNumShots", "10", 0 },

	{ &fx_freeze, "fx_freeze", "0", 0 },
	{ &fx_debug, "fx_debug", "0", 0 },
	{ &fx_optimizedParticles, "fx_optimizedParticles", "0", 0 },
	// the following variables are created in other parts of the system,
	// but we also reference them here

	{ &cg_paused, "cl_paused", "0", CVAR_ROM },
	{ &cg_developer, "developer", "", 0 },
	{ &cg_timescale, "timescale", "1", 0 },
	{ &cg_skippingcin, "skippingCinematic", "0", CVAR_ROM },
	{ &cg_missionInfoFlashTime, "cg_missionInfoFlashTime", "10000", 0 },
	{ &cg_hudFiles, "cg_hudFiles", "ui/sje-hud.txt", CVAR_ARCHIVE },

	{ &cg_VariantSoundCap, "cg_VariantSoundCap", "0", 0 },
	{ &cg_turnAnims, "cg_turnAnims", "0", 0 },
	{ &cg_motionBoneComp, "cg_motionBoneComp", "2", 0 },
	{ &cg_distributeMBCorrection, "cg_distributeMBCorrection", "1", 0 },
	{ &cg_reliableAnimEvents, "cg_reliableAnimEvents", "1", CVAR_ARCHIVE },
	{ &cg_smoothPlayerPos, "cg_smoothPlayerPos", "0.5", 0 },
	{ &cg_smoothPlayerPlat, "cg_smoothPlayerPlat", "0.75", 0 },
	{ &cg_smoothPlayerPlatAccel, "cg_smoothPlayerPlatAccel", "3.25", 0 },
	{ &cg_g2Marks, "cg_g2Marks", "1", CVAR_ARCHIVE },
	{ &fx_expensivePhysics, "fx_expensivePhysics", "1", CVAR_ARCHIVE },
	{ &cg_debugHealthBars, "cg_debugHealthBars", "0", CVAR_ARCHIVE },
	{ &cg_drawblockpointbar, "cg_drawblockpointbar", "0", CVAR_ARCHIVE },
	{ &cg_drawStaminaBar, "cg_drawStaminaBar", "1", CVAR_ARCHIVE }, // the stamina (saber fatigue) bar with the block point bars over the heads (2026-11-03)

	{ &cg_SFXSabers, "cg_SFXSabers", "3", CVAR_ARCHIVE },
	{ &cg_SFXSabersGlowSize, "cg_SFXSabersGlowSize", "0.6f", CVAR_ARCHIVE },
	{ &cg_SFXSabersCoreSize, "cg_SFXSabersCoreSize", "0.5f", CVAR_ARCHIVE },
	{ &cg_saberSolidCore, "cg_saberSolidCore", "0", CVAR_ARCHIVE }, // 0 = additive core as before, 1 = solid core, 2 = solid + white-hot centre
	{ &cg_saberLightClassic, "cg_saberLightClassic", "1", CVAR_ARCHIVE }, // 1 = saber light ignores r_dlightIntensity / r_dlightRadius (as SJE2026), 0 = boosted

	{ &cg_SFXSabersGlowSizeBF2, "cg_SFXSabersGlowSizeBF2", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersCoreSizeBF2, "cg_SFXSabersCoreSizeBF2", "0.5f", CVAR_ARCHIVE },
	{ &cg_SFXSabersGlowSizeSFX, "cg_SFXSabersGlowSizeSFX", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersCoreSizeSFX, "cg_SFXSabersCoreSizeSFX", "0.5f", CVAR_ARCHIVE },
	{ &cg_SFXSabersGlowSizeEP1, "cg_SFXSabersGlowSizeEP1", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersCoreSizeEP1, "cg_SFXSabersCoreSizeEP1", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersGlowSizeEP2, "cg_SFXSabersGlowSizeEP2", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersCoreSizeEP2, "cg_SFXSabersCoreSizeEP2", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersGlowSizeEP3, "cg_SFXSabersGlowSizeEP3", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersCoreSizeEP3, "cg_SFXSabersCoreSizeEP3", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersGlowSizeOT, "cg_SFXSabersGlowSizeOT", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersCoreSizeOT, "cg_SFXSabersCoreSizeOT", "0.9f", CVAR_ARCHIVE },
	{ &cg_SFXSabersGlowSizeTFA, "cg_SFXSabersGlowSizeTFA", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersCoreSizeTFA, "cg_SFXSabersCoreSizeTFA", "0.8f", CVAR_ARCHIVE },
	{ &cg_SFXSabersGlowSizeCSM, "cg_SFXSabersGlowSizeCSM", "1.0f", CVAR_ARCHIVE },
	{ &cg_SFXSabersCoreSizeCSM, "cg_SFXSabersCoreSizeCSM", "1.0f", CVAR_ARCHIVE },

	{ &cg_ignitionSpeed, "cg_ignitionSpeed", "1.0", CVAR_ARCHIVE },
	{ &cg_ignitionSpeedstaff, "cg_ignitionSpeedstaff", "1.0", CVAR_ARCHIVE },
	{ &cg_ignitionSpeedvader, "cg_ignitionSpeedvader", "0.8", CVAR_ARCHIVE },

	{ &cg_smoothCamera, "cg_smoothCamera", "1", CVAR_ARCHIVE },
	{ &cg_speedTrail, "cg_speedTrail", "0", CVAR_ARCHIVE },
	{ &cg_precacheWeaponVariants, "cg_precacheWeaponVariants", "1", CVAR_ARCHIVE },
	{ &cg_variantViewModels, "cg_variantViewModels", "1", CVAR_ARCHIVE },
	{ &cg_gunCounters, "cg_gunCounters", "1", CVAR_ARCHIVE },
	{ &cg_saberLightRadius, "cg_saberLightRadius", "0.703125", CVAR_ARCHIVE }, // saber light reach (1 = as before)
	{ &cg_lightningFxInterval, "cg_lightningFxInterval", "50", CVAR_ARCHIVE }, // ms between new copies of the force lightning bolt effect (16 = as before)
	{ &cg_lightningMarks, "cg_lightningMarks", "1", CVAR_ARCHIVE }, // force lightning scorch / burn marks that fade (0 = off)
	{ &cg_lightningMarkInterval, "cg_lightningMarkInterval", "100", CVAR_ARCHIVE }, // ms between lightning marks per caster
	{ &cg_saberLightIntensity, "cg_saberLightIntensity", "1.070312", CVAR_ARCHIVE }, // saber light strength (1 = as before)
	{ &cg_wheelSlowmo, "cg_wheelSlowmo", "1", CVAR_ARCHIVE }, // weapon / force wheel: slow the game while it is open
	{ &cg_wheelHold, "cg_wheelHold", "0", CVAR_ARCHIVE }, // weapon / force wheel: 0 stays open after a press, 1 held open
	{ &cg_fovViewmodel, "cg_fovViewmodel", "0", CVAR_ARCHIVE },
	{ &cg_fovViewmodelAdjust, "cg_fovViewmodelAdjust", "1", CVAR_ARCHIVE },

	{ &cg_scaleVehicleSensitivity, "cg_scaleVehicleSensitivity", "1", CVAR_ARCHIVE },
	{ &cg_scaleJoystickSensitivity, "cg_scaleJoystickSensitivity", "1", CVAR_ARCHIVE },
	//how fast a stick (the look keys) turns the view in a vehicle, as a fraction of its speed on foot, and how many
	//milliseconds a turn takes to come up to that speed (0 = at once)
	{ &cg_vehicleStickYaw, "cg_vehicleStickYaw", "0.3", CVAR_ARCHIVE },
	{ &cg_vehicleStickPitch, "cg_vehicleStickPitch", "0.22", CVAR_ARCHIVE },
	{ &cg_vehicleStickEaseIn, "cg_vehicleStickEaseIn", "400", CVAR_ARCHIVE },
	//(2026-10-13) fighters: 1 = closer chase camera (x 0.8 of the vehicle cameraRange), 0 = the old camera
	{ &cg_fighterCamTight, "cg_fighterCamTight", "1", CVAR_ARCHIVE },
	//(2026-12-14) the vehicle camera (cg_view.cpp, the same in MP): 1 = the player's camera preset shapes it, 0 = the vehicle's camera alone
	{ &cg_vehCamPreset, "cg_vehCamPreset", "1", CVAR_ARCHIVE },
	// x its range, 0.5 .. 3 (the "vehcam" command steps it: normal, far, very far, close)
	{ &cg_vehCamDistance, "cg_vehCamDistance", "1", CVAR_ARCHIVE },
	// the pilot's speed effects (pulls back, wider view, kick, shake, lean): 0 = off .. 2
	{ &cg_vehCamFx, "cg_vehCamFx", "1", CVAR_ARCHIVE },
	// the shake in a boost: 0 = none .. 2
	{ &cg_vehCamShake, "cg_vehCamShake", "1", CVAR_ARCHIVE },
	// the part of the vehicle's bank the camera leans with: 0 = none
	{ &cg_vehCamRoll, "cg_vehCamRoll", "0.25", CVAR_ARCHIVE },

	{ &cg_trueguns, "cg_trueguns", "0", CVAR_ARCHIVE },
	{ &cg_holsteredweapons, "cg_holsteredweapons", "2", CVAR_ARCHIVE },
	{ &cg_holsterHide, "cg_holsterHide", "", CVAR_ARCHIVE },
	{ &cg_holsterdebug, "cg_holsterdebug", "0", 0 },
	{ &cg_holsterdebug_boneindex, "cg_holsterdebug_boneindex", "0", 0 },
	{ &cg_holsterdebug_posoffset, "cg_holsterdebug_posoffset", "0.0 0.0 0.0", 0 },
	{ &cg_blasterHipPullIn, "cg_blasterHipPullIn", "2.5", 0 }, // SS_BLASTER (2026-10-15), not archived
	{ &cg_holsterdebug_angoffset, "cg_holsterdebug_angoffset", "0.0 0.0 0.0", 0 },
	{ &cg_fpls, "cg_fpls", "1", CVAR_ARCHIVE },
	{ &cg_trueroll, "cg_trueroll", "0", CVAR_ARCHIVE },
	{ &cg_trueflip, "cg_trueflip", "0", CVAR_ARCHIVE },
	{ &cg_truespin, "cg_truespin", "0", CVAR_ARCHIVE },
	{ &cg_truemoveroll, "cg_truemoveroll", "0", CVAR_ARCHIVE },
	{ &cg_truesaberonly, "cg_truesaberonly", "0", CVAR_ARCHIVE },
	{ &cg_trueeyeposition, "cg_trueeyeposition", "0.0", 0 },
	{ &cg_trueinvertsaber, "cg_trueinvertsaber", "0", CVAR_ARCHIVE },
	{ &cg_truefov, "cg_truefov", "90", CVAR_ARCHIVE },
	{ &cg_truebobbing, "cg_truebobbing", "1", CVAR_ARCHIVE },

	{ &cg_weaponBob, "cg_weaponBob", "1", CVAR_ARCHIVE },
	{ &cg_fallingBob, "cg_fallingBob", "1", CVAR_ARCHIVE },
	{ &cg_awardsounds, "cg_awardsounds", "1", CVAR_ARCHIVE },

	{ &cg_gunMomentumDamp, "cg_gunMomentumDamp", "0.001", CVAR_ARCHIVE },
	{ &cg_gunMomentumFall, "cg_gunMomentumFall", "0.5", CVAR_ARCHIVE },
	{ &cg_gunMomentumEnable, "cg_gunMomentumEnable", "0", CVAR_ARCHIVE },
	{ &cg_gunMomentumInterval, "cg_gunMomentumInterval", "75", CVAR_ARCHIVE },

	{ &cg_jumpSounds, "cg_jumpSounds", "1", CVAR_ARCHIVE },
	{ &cg_rollSounds, "cg_rollSounds", "1", CVAR_ARCHIVE },

	{ &cg_missionstatusscreen, "cg_missionstatusscreen", "1", CVAR_ARCHIVE },

	{ &cg_com_outcast, "com_outcast", "0", CVAR_ARCHIVE | CVAR_SAVEGAME },

	{ &cg_drawwidescreenmodesp, "cg_drawwidescreenmodesp", "1", CVAR_ARCHIVE },

	{ &cg_SpinningBarrels, "cg_SpinningBarrels", "1", CVAR_ROM },

	{ &cg_Weather, "r_weather", "0", CVAR_ARCHIVE },

	{ &r_ratiofix, "r_ratiofix", "0", CVAR_ARCHIVE },
	{ &cg_hudRatio, "cg_hudRatio", "1", CVAR_ARCHIVE },
	{ &cg_hudScale, "cg_hudScale", "0.7", CVAR_ARCHIVE }, // HUD size, 0.25 .. 1.1 (1 = the original size; SJE 2026-12-01, menu slider 0.6 .. 1.1)

	{ &cg_SaberInnonblockableAttackWarning, "g_SaberInnonblockableAttackWarning", "0",CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },
	{ &cg_IsSaberDoingAttackDamage, "g_IsSaberDoingAttackDamage", "0", CVAR_ARCHIVE },
	{ &cg_DebugSaberCombat, "g_DebugSaberCombat", "0", CVAR_ARCHIVE },

	{ &cg_newgameplusJKA, "g_newgameplusJKA", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },

	{ &cg_newgameplusJKO, "g_newgameplusJKO", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },

	{ &cg_saberLockCinematicCamera, "g_saberLockCinematicCamera", "1", CVAR_ARCHIVE },
	{ &cg_saberLockMeter, "cg_saberLockMeter", "1", CVAR_ARCHIVE }, // saber lock meter on the HUD (2026-11-09)

	{ &cg_AimingCinematicCamera, "g_AimingCinematicCamera", "1", CVAR_ARCHIVE },
	{ &cg_aimShoulder, "cg_aimShoulder", "1", CVAR_ARCHIVE }, // aiming camera over the right shoulder (x model size); 0 = centred
	{ &cg_aimCamHorzOffset, "cg_aimCamHorzOffset", "0", CVAR_ARCHIVE }, // aiming camera's side offset, used instead of cg_thirdPersonHorzOffset (same on every camera preset)

	{ &cg_com_rend2, "com_rend2", "1", CVAR_ARCHIVE | CVAR_SAVEGAME },

	{ &cg_textprintscale, "cg_textprintscale", "0.66f", CVAR_ARCHIVE },

	{ &cg_subtitleSize, "g_subtitlesize", "0.5", CVAR_ARCHIVE }, // (2026-10-13) subtitle/caption size, clamped 0.25 - 2.0
};

static constexpr size_t cvarTableSize = std::size(cvarTable);

/*
=================
CG_RegisterCvars
=================
*/
void CG_RegisterCvars()
{
	size_t i = 0;
	cvarTable_t* cv = nullptr;

	for (i = 0, cv = cvarTable; i < cvarTableSize; i++, cv++)
	{
		cgi_Cvar_Register(cv->vmCvar, cv->cvarName, cv->defaultString, cv->cvarFlags);
		if (cv->vmCvar == &r_ratiofix)
		{
			CG_Set2DRatio();
		}
	}
}

/*
=================
CG_UpdateCvars
=================
*/
void CG_UpdateCvars()
{
	size_t i = 0;
	cvarTable_t* cv = nullptr;

	for (i = 0, cv = cvarTable; i < cvarTableSize; i++, cv++)
	{
		if (cv->vmCvar)
		{
			const int mod_count = cv->vmCvar->modificationCount;
			cgi_Cvar_Update(cv->vmCvar);
			if (cv->vmCvar->modificationCount > mod_count && cv->vmCvar == &r_ratiofix)
			{
				CG_Set2DRatio();
			}
		}
	}
}

int CG_CrosshairPlayer()
{
	if (cg.time > cg.crosshairClientTime + 1000)
	{
		return -1;
	}
	return cg.crosshairclientNum;
}

static int CG_GetCameraPosAsIs(vec3_t camerapos)
{
	if (in_camera)
	{
		VectorCopy(client_camera.origin, camerapos);
		return 1;
	}
	if (cg_entities[0].gent && cg_entities[0].gent->client && cg_entities[0].gent->client->ps.viewEntity > 0 &&
		cg_entities[0].gent->client->ps.viewEntity < ENTITYNUM_WORLD)
		//else if ( cg.snap && cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD )
	{
		//in an entity camera view
		if (g_entities[cg_entities[0].gent->client->ps.viewEntity].client && cg.renderingThirdPerson)
		{
			VectorCopy(g_entities[cg_entities[0].gent->client->ps.viewEntity].client->renderInfo.eyePoint,
				camerapos);
		}
		else
		{
			VectorCopy(g_entities[cg_entities[0].gent->client->ps.viewEntity].currentOrigin, camerapos);
		}
		//VectorCopy( cg_entities[cg_entities[0].gent->client->ps.viewEntity].lerpOrigin, camerapos );
		/*
		if ( g_entities[cg.snap->ps.viewEntity].client && cg.renderingThirdPerson )
		{
			VectorCopy( g_entities[cg.snap->ps.viewEntity].client->renderInfo.eyePoint, camerapos );
		}
		else
		{//use the g_ent because it may not have gotten over to the client yet...
			VectorCopy( g_entities[cg.snap->ps.viewEntity].currentOrigin, camerapos );
		}
		*/
		return 1;
	}
	if (cg.renderingThirdPerson)
	{
		//in third person
		//FIXME: what about hacks that render in third person regardless of this value?
		VectorCopy(cg.refdef.vieworg, camerapos);
		return 1;
	}
	if (cg.snap && (cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE))
		//implied: !cg.renderingThirdPerson
	{
		//first person saber hack
		VectorCopy(cg.refdef.vieworg, camerapos);
		return 1;
	}
	if (cg_trueguns.integer && !cg.zoomMode)
	{
		//in third person
		//FIXME: what about hacks that render in third person regardless of this value?
		VectorCopy(cg.refdef.vieworg, camerapos);
		return 1;
	}
	return 0;
}

static qboolean CG_PointInLevel(const vec3_t point)
{
	return gi.inPVS(point, point);
}

static void CG_ViewPointInLevel(vec3_t point)
{
	static vec3_t last_in = { 0.0f, 0.0f, 0.0f }, last_out = { 0.0f, 0.0f, 0.0f };
	static qboolean last_moved = qfalse;
	if (last_moved && VectorCompare(point, last_in))
	{
		VectorCopy(last_out, point);
		return;
	}
	last_moved = qfalse;
	if (CG_PointInLevel(point) || (cgi_CM_PointContents(point, 0) & MASK_SOLID))
	{
		return;
	}
	static const float ring[] = { 16.0f, 32.0f, 48.0f, 64.0f, 96.0f, 128.0f, 192.0f, 256.0f };
	static const float dirs[10][3] = {
		{ 1.0f, 0.0f, 0.0f },{ -1.0f, 0.0f, 0.0f },{ 0.0f, 1.0f, 0.0f },{ 0.0f, -1.0f, 0.0f },
		{ 0.707f, 0.707f, 0.0f },{ -0.707f, 0.707f, 0.0f },{ 0.707f, -0.707f, 0.0f },{ -0.707f, -0.707f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };
	for (const float radius : ring)
	{
		for (const auto& dir : dirs)
		{
			vec3_t test;
			VectorMA(point, radius, dir, test);
			if (!CG_PointInLevel(test))
			{
				continue;
			}
			trace_t trace;
			cgi_CM_BoxTrace(&trace, point, test, vec3_origin, vec3_origin, 0, MASK_SOLID);
			if (trace.startsolid || trace.fraction < 1.0f)
			{
				continue;
			}
			VectorCopy(point, last_in);
			VectorCopy(test, point);
			VectorCopy(test, last_out);
			last_moved = qtrue;
			return;
		}
	}
}

int CG_GetCameraPos(vec3_t camerapos)
{
	if (CG_GetCameraPosAsIs(camerapos))
	{
		CG_ViewPointInLevel(camerapos);
		return 1;
	}
	const gentity_t* player = cg_entities[0].gent;
	if (player && player->client)
	{
		VectorCopy(player->client->ps.origin, camerapos);
		camerapos[2] += player->client->ps.viewheight;
		if (!CG_PointInLevel(camerapos))
		{
			CG_ViewPointInLevel(camerapos);
			return 1;
		}
	}
	return 0;
}

int CG_GetCameraAng(vec3_t cameraang)
{
	if (in_camera)
	{
		VectorCopy(client_camera.angles, cameraang);
		return 1;
	}
	VectorCopy(cg.refdefViewAngles, cameraang);
	return 1;
}

void CG_Printf(const char* msg, ...)
{
	va_list argptr = {};
	char text[1024] = {};

	va_start(argptr, msg);
	Q_vsnprintf(text, sizeof text, msg, argptr);
	va_end(argptr);

	cgi_Printf(text);
}

NORETURN void CG_Error(const char* msg, ...)
{
	va_list argptr = {};
	char text[1024] = {};

	va_start(argptr, msg);
	Q_vsnprintf(text, sizeof text, msg, argptr);
	va_end(argptr);

	cgi_Error(text);
}

/*
================
CG_Argv
================
*/
const char* CG_Argv(const int arg)
{
	static char buffer[MAX_STRING_CHARS];
#else
#include <qcommon\q_math.h>
#include "cgame/cg_public.h"
// display context for new ui stuff
displayContextDef_t cgDC;

extern int cgSiegeRoundState;
extern int cgSiegeRoundTime;
/*
Ghoul2 Insert Start
*/
void CG_InitItems(void);
/*
Ghoul2 Insert End
*/

void CG_InitJetpackGhoul2(void);
void CG_CleanJetpackGhoul2(void);

void CG_Init(int serverMessageNum, int serverCommandSequence, int clientNum);
void CG_Shutdown(void);

void CG_CalcEntityLerpPositions(centity_t* cent);
void CG_ROFF_NotetrackCallback(const centity_t* cent, const char* notetrack);

void UI_CleanupGhoul2(void);

static int C_PointContents(void);
static void C_GetLerpOrigin(void);
static void C_GetLerpData(void);
static void C_Trace(void);
static void C_G2Trace(void);
static void C_G2Mark(void);
static int CG_RagCallback(int callType);
static void C_ImpactMark(void);

extern autoMapInput_t cg_autoMapInput; //cg_view.c
extern int cg_autoMapInputTime;
extern vec3_t cg_autoMapAngle;

void CG_MiscEnt(void);
void CG_DoCameraShake(vec3_t origin, float intensity, int radius, int time);

//do we have any force powers that we would normally need to cycle to?
static qboolean CG_NoUseableForce(void)
{
	int i = FP_HEAL;
	while (i < NUM_FORCE_POWERS)
	{
		if (i != FP_SABERTHROW &&
			i != FP_SABER_OFFENSE &&
			i != FP_SABER_DEFENSE &&
			i != FP_LEVITATION)
		{
			//valid selectable power
			if (cg.predictedPlayerState.fd.forcePowersKnown & 1 << i)
			{
				//we have it
				return qfalse;
			}
		}
		i++;
	}

	//no useable force powers, I guess.
	return qtrue;
}

static int C_PointContents(void)
{
	const TCGPointContents* data = &cg.sharedBuffer.pointContents;
	return CG_PointContents(data->mPoint, data->mPassentity_num);
}

static void C_GetLerpOrigin(void)
{
	TCGVectorData* data = &cg.sharedBuffer.vectorData;
	VectorCopy(cg_entities[data->mEntityNum].lerpOrigin, data->mPoint);
}

// only used by FX system to pass to getboltmat
static void C_GetLerpData(void)
{
	TCGGetBoltData* data = &cg.sharedBuffer.getBoltData;

	VectorCopy(cg_entities[data->mEntityNum].lerpOrigin, data->mOrigin);
	VectorCopy(cg_entities[data->mEntityNum].modelScale, data->mScale);
	VectorCopy(cg_entities[data->mEntityNum].lerpAngles, data->mAngles);
	if (cg_entities[data->mEntityNum].currentState.eType == ET_PLAYER)
	{
		// normal player
		data->mAngles[PITCH] = 0.0f;
		data->mAngles[ROLL] = 0.0f;
		if (!VectorCompare(cg_entities[data->mEntityNum].turAngles, vec3_origin))
		{
			// the angles the model is drawn with (its legs' yaw, as the cgame's own bolt code uses, and SP's
			// renderAngles): with the view yaw an effect bolted to a hand was turned by the torso's twist, the
			// Possessed Tavion scepter beam well off target (2026-10-24)
			VectorCopy(cg_entities[data->mEntityNum].turAngles, data->mAngles);
		}
	}
	else if (cg_entities[data->mEntityNum].currentState.eType == ET_NPC)
	{
		// an NPC
		const Vehicle_t* p_veh = cg_entities[data->mEntityNum].m_pVehicle;
		if (!p_veh)
		{
			// for vehicles, we may or may not want to 0 out pitch and roll
			data->mAngles[PITCH] = 0.0f;
			data->mAngles[ROLL] = 0.0f;
		}
		else if (p_veh->m_pVehicleInfo->type == VH_SPEEDER)
		{
			// speeder wants no pitch but a roll
			data->mAngles[PITCH] = 0.0f;
		}
		else if (p_veh->m_pVehicleInfo->type != VH_FIGHTER)
		{
			// fighters want all angles
			data->mAngles[PITCH] = 0.0f;
			data->mAngles[ROLL] = 0.0f;
		}
	}
}

// while > 0, the effects' traces (a line's end, the effects engine's FX_ORG2_FROM_TRACE) go no further than this: a trip
// mine's beam is drawn as far as the game's reaches (cg_ents.c)
float cg_fxTraceMax = 0.0f;

static void C_Trace(void)
{
	TCGTrace* td = &cg.sharedBuffer.trace;
	vec3_t dir = { 0 };

	VectorSubtract(td->mEnd, td->mStart, dir);
	if (cg_fxTraceMax > 0.0f && VectorNormalize(dir) > cg_fxTraceMax)
	{
		VectorMA(td->mStart, cg_fxTraceMax, dir, td->mEnd);
	}
	CG_Trace(&td->mResult, td->mStart, td->mMins, td->mMaxs, td->mEnd, td->mSkipNumber, td->mMask);
	if (cg_fxTraceMax > 0.0f && td->mResult.fraction >= 1.0f)
	{
		// (nothing there: the glow at its end faces back along it, as off a wall)
		VectorScale(dir, -1, td->mResult.plane.normal);
	}
}

static void C_G2Trace(void)
{
	TCGTrace* td = &cg.sharedBuffer.trace;
	CG_G2Trace(&td->mResult, td->mStart, td->mMins, td->mMaxs, td->mEnd, td->mSkipNumber, td->mMask);
}

static void C_G2Mark(void)
{
	const TCGG2Mark* td = &cg.sharedBuffer.g2Mark;
	trace_t tr = { 0 };
	vec3_t end = { 0 };

	VectorMA(td->start, 64.0f, td->dir, end);
	CG_G2Trace(&tr, td->start, NULL, NULL, end, ENTITYNUM_NONE, MASK_PLAYERSOLID);

	if (tr.entityNum < ENTITYNUM_WORLD && cg_entities[tr.entityNum].ghoul2)
	{
		// hit someone with a ghoul2 instance, let's project the decal on them then.
		centity_t* cent = &cg_entities[tr.entityNum];

		//	CG_TestLine( tr.endpos, end, 2000, 0x0000ff, 1 );

		CG_AddGhoul2Mark(td->shader, td->size, tr.endpos, end, tr.entityNum, cent->lerpOrigin, cent->lerpAngles[YAW],
			cent->ghoul2, cent->modelScale, Q_irand(2000, 4000));
		// I'm making fx system decals have a very short lifetime.
	}
}

static void CG_DebugBoxLines(vec3_t mins, vec3_t maxs, const int duration)
{
	vec3_t start = { 0 }, end = { 0 }, vert = { 0 };
	const float x = maxs[0] - mins[0];
	const float y = maxs[1] - mins[1];

	start[2] = maxs[2];
	vert[2] = mins[2];

	vert[0] = mins[0];
	vert[1] = mins[1];
	start[0] = vert[0];
	start[1] = vert[1];
	CG_TestLine(start, vert, duration, 0x00000ff, 1);

	vert[0] = mins[0];
	vert[1] = maxs[1];
	start[0] = vert[0];
	start[1] = vert[1];
	CG_TestLine(start, vert, duration, 0x00000ff, 1);

	vert[0] = maxs[0];
	vert[1] = mins[1];
	start[0] = vert[0];
	start[1] = vert[1];
	CG_TestLine(start, vert, duration, 0x00000ff, 1);

	vert[0] = maxs[0];
	vert[1] = maxs[1];
	start[0] = vert[0];
	start[1] = vert[1];
	CG_TestLine(start, vert, duration, 0x00000ff, 1);

	// top of box
	VectorCopy(maxs, start);
	VectorCopy(maxs, end);
	start[0] -= x;
	CG_TestLine(start, end, duration, 0x00000ff, 1);
	end[0] = start[0];
	end[1] -= y;
	CG_TestLine(start, end, duration, 0x00000ff, 1);
	start[1] = end[1];
	start[0] += x;
	CG_TestLine(start, end, duration, 0x00000ff, 1);
	CG_TestLine(start, maxs, duration, 0x00000ff, 1);
	// bottom of box
	VectorCopy(mins, start);
	VectorCopy(mins, end);
	start[0] += x;
	CG_TestLine(start, end, duration, 0x00000ff, 1);
	end[0] = start[0];
	end[1] += y;
	CG_TestLine(start, end, duration, 0x00000ff, 1);
	start[1] = end[1];
	start[0] -= x;
	CG_TestLine(start, end, duration, 0x00000ff, 1);
	CG_TestLine(start, mins, duration, 0x00000ff, 1);
}

// the server's saber combat debug cvar (the debug renderer's ragdoll boxes and lines only show with it on)
static qboolean CG_SaberCombatDebug(void)
{
	char buf[8] = { 0 };
	trap->Cvar_VariableStringBuffer("g_DebugSaberCombat", buf, sizeof buf);
	return atoi(buf) ? qtrue : qfalse;
}

//handle ragdoll callbacks, for events and debugging -rww
static int CG_RagCallback(const int callType)
{
	switch (callType)
	{
	case RAG_CALLBACK_DEBUGBOX:
	{
		ragCallbackDebugBox_t* callData = &cg.sharedBuffer.rcbDebugBox;

		// the debug renderer's ragdoll boxes (a bone stuck in solid): only with the saber combat debug on
		if (CG_SaberCombatDebug())
		{
			CG_DebugBoxLines(callData->mins, callData->maxs, callData->duration);
		}
	}
	break;
	case RAG_CALLBACK_DEBUGLINE:
	{
		ragCallbackDebugLine_t* callData = &cg.sharedBuffer.rcbDebugLine;

		if (CG_SaberCombatDebug())
		{
			CG_TestLine(callData->start, callData->end, callData->time, callData->color, callData->radius);
		}
	}
	break;
	case RAG_CALLBACK_BONESNAP:
	{
		ragCallbackBoneSnap_t* callData = &cg.sharedBuffer.rcbBoneSnap;
		centity_t* cent = &cg_entities[callData->entNum];
		const int snapSound = trap->S_RegisterSound(va("sound/player/bodyfall_human%i.wav", Q_irand(1, 3)));

		trap->S_StartSound(cent->lerpOrigin, callData->entNum, CHAN_AUTO, snapSound);
	}
	case RAG_CALLBACK_BONEIMPACT:
		break;
	case RAG_CALLBACK_BONEINSOLID:
#if 0
	{
		ragCallbackBoneInSolid_t* callData = &cg.sharedBuffer.rcbBoneInSolid;

		if (callData->solidCount > 16)
		{ //don't bother if we're just tapping into solidity, we'll probably recover on our own
			centity_t* cent = &cg_entities[callData->entNum];
			vec3_t slideDir;

			VectorSubtract(cent->lerpOrigin, callData->bonePos, slideDir);
			VectorAdd(cent->ragOffsets, slideDir, cent->ragOffsets);

			cent->hasRagOffset = qtrue;
		}
	}
#endif
	break;
	case RAG_CALLBACK_TRACELINE:
	{
		ragCallbackTraceLine_t* callData = &cg.sharedBuffer.rcbTraceLine;

		CG_Trace(&callData->tr, callData->start, callData->mins, callData->maxs,
			callData->end, callData->ignore, callData->mask | CONTENTS_THINGBOX);
	}
	break;
	default:
		Com_Error(ERR_DROP, "Invalid callType in CG_RagCallback");
		break;
	}

	return 0;
}

static void C_ImpactMark(void)
{
	const TCGImpactMark* data = &cg.sharedBuffer.impactMark;

	//	CG_ImpactMark( (int)arg0, (const float *)arg1, (const float *)arg2, (float)arg3, (float)arg4, (float)arg5, (float)arg6,
	//		(float)arg7, qtrue, (float)arg8, qfalse );

	CG_ImpactMark(data->mHandle, data->mPoint, data->mAngle, data->mRotation, data->mRed, data->mGreen, data->mBlue,
		data->mAlphaStart, qtrue, data->mSizeStart, qfalse);
}

void CG_MiscEnt(void)
{
	TCGMiscEnt* data = &cg.sharedBuffer.miscEnt;

	if (cgs.numMiscStaticModels >= MAX_STATIC_MODELS)
	{
		trap->Error(ERR_DROP, "^1MAX_STATIC_MODELS(%i) hit", MAX_STATIC_MODELS);
	}

	const int modelIndex = trap->R_RegisterModel(data->mModel);
	if (modelIndex == 0)
	{
		trap->Error(ERR_DROP, "client_model failed to load model '%s'", data->mModel);
		return;
	}

	cg_staticmodel_t* staticmodel = &cgs.miscStaticModels[cgs.numMiscStaticModels++];
	staticmodel->model = modelIndex;
	AnglesToAxis(data->mAngles, staticmodel->axes);
	for (int i = 0; i < 3; i++)
	{
		VectorScale(staticmodel->axes[i], data->mScale[i], staticmodel->axes[i]);
	}

	VectorCopy(data->mOrigin, staticmodel->org);
	staticmodel->zoffset = 0.f;

	if (staticmodel->model)
	{
		vec3_t mins = { 0 }, maxs = { 0 };

		trap->R_ModelBounds(staticmodel->model, mins, maxs);

		VectorScaleVector(mins, data->mScale, mins);
		VectorScaleVector(maxs, data->mScale, maxs);

		staticmodel->radius = RadiusFromBounds(mins, maxs);
	}
	else
	{
		staticmodel->radius = 0;
	}
}

/*
Ghoul2 Insert Start
*/
/*
void CG_ResizeG2Bolt(boltInfo_v *bolt, int newCount)
{
	bolt->resize(newCount);
}

void CG_ResizeG2Surface(surfaceInfo_v *surface, int newCount)
{
	surface->resize(newCount);
}

void CG_ResizeG2Bone(boneInfo_v *bone, int newCount)
{
	bone->resize(newCount);
}

void CG_ResizeG2(CGhoul2Info_v *ghoul2, int newCount)
{
	ghoul2->resize(newCount);
}

void CG_ResizeG2TempBone(mdxaBone_v *tempBone, int newCount)
{
	tempBone->resize(newCount);
}
*/
/*
Ghoul2 Insert End
*/
cg_t cg;
cgs_t cgs;
qhandle_t cg_forceIconsOff[NUM_FORCE_POWERS]; // the weapon wheel's dimmed force icons (cg_weapons.c)
centity_t cg_entities[MAX_GENTITIES];

centity_t* cg_permanents[MAX_GENTITIES]; //rwwRMG - added
int cg_numpermanents = 0;

weaponInfo_t cg_weapons[WP_NUM_WEAPONS];
itemInfo_t cg_items[MAX_ITEMS];
int CG_CrosshairPlayer(void);
int CG_LastAttacker(void);
static void _CG_MouseEvent(const int x, const int y);
static qboolean CG_IncomingConsoleCommand(void);
static void CG_GetOrigin(const int entID, vec3_t out);
static void CG_GetAngles(const int entID, vec3_t out);
static trajectory_t* CG_GetOriginTrajectory(const int entID);
static trajectory_t* CG_GetAngleTrajectory(const int entID);
static void _CG_ROFF_NotetrackCallback(const int entID, const char* notetrack);
static void CG_MapChange(void);
static void CG_AutomapInput(void);
static void CG_FX_CameraShake(void);

/*
================
vmMain

This is the only way control passes into the module.
This must be the very first function compiled into the .q3vm file
================
*/
Q_EXPORT intptr_t vmMain(const int command, const intptr_t arg0, const intptr_t arg1, const intptr_t arg2, intptr_t arg3, intptr_t arg4,
	intptr_t arg5, intptr_t arg6, intptr_t arg7, intptr_t arg8, intptr_t arg9, intptr_t arg10, intptr_t arg11)
{
	switch (command) {
	case CG_INIT:
		CG_Init(arg0, arg1, arg2);
		return 0;

	case CG_SHUTDOWN:
		CG_Shutdown();
		return 0;

	case CG_CONSOLE_COMMAND:
		return CG_ConsoleCommand();

	case CG_DRAW_ACTIVE_FRAME:
		CG_DrawActiveFrame(arg0, arg1, arg2);
		return 0;

	case CG_CROSSHAIR_PLAYER:
		return CG_CrosshairPlayer();

	case CG_LAST_ATTACKER:
		return CG_LastAttacker();

	case CG_KEY_EVENT:
		CG_KeyEvent(arg0, arg1);
		return 0;

	case CG_MOUSE_EVENT:
		_CG_MouseEvent(arg0, arg1);
		return 0;

	case CG_EVENT_HANDLING:
		CG_EventHandling(arg0);
		return 0;

	case CG_POINT_CONTENTS:
		return C_PointContents();

	case CG_GET_LERP_ORIGIN:
		C_GetLerpOrigin();
		return 0;

	case CG_GET_LERP_DATA:
		C_GetLerpData();
		return 0;

	case CG_GET_GHOUL2:
		return (intptr_t)cg_entities[arg0].ghoul2; //NOTE: This is used by the effect bolting which is actually not used at all.
		//I'm fairly sure if you try to use it with vm's it will just give you total
		//garbage. In other words, use at your own risk.

	case CG_GET_MODEL_LIST:
		return (intptr_t)cgs.game_models;

	case CG_CALC_LERP_POSITIONS:
		CG_CalcEntityLerpPositions(&cg_entities[arg0]);
		return 0;

	case CG_TRACE:
		C_Trace();
		return 0;

	case CG_GET_SORTED_FORCE_POWER:
		return forcePowerSorted[arg0];

	case CG_G2TRACE:
		C_G2Trace();
		return 0;

	case CG_G2MARK:
		C_G2Mark();
		return 0;

	case CG_RAG_CALLBACK:
		return CG_RagCallback(arg0);

	case CG_INCOMING_CONSOLE_COMMAND:
		return CG_IncomingConsoleCommand();

	case CG_GET_USEABLE_FORCE:
		return CG_NoUseableForce();

	case CG_GET_ORIGIN:
		CG_GetOrigin(arg0, (float*)arg1);
		return 0;

	case CG_GET_ANGLES:
		CG_GetAngles(arg0, (float*)arg1);
		return 0;

	case CG_GET_ORIGIN_TRAJECTORY:
		return (intptr_t)CG_GetOriginTrajectory(arg0);

	case CG_GET_ANGLE_TRAJECTORY:
		return (intptr_t)CG_GetAngleTrajectory(arg0);

	case CG_ROFF_NOTETRACK_CALLBACK:
		_CG_ROFF_NotetrackCallback(arg0, (const char*)arg1);
		return 0;

	case CG_IMPACT_MARK:
		C_ImpactMark();
		return 0;

	case CG_MAP_CHANGE:
		CG_MapChange();
		return 0;

	case CG_AUTOMAP_INPUT:
		CG_AutomapInput();
		return 0;

	case CG_MISC_ENT:
		CG_MiscEnt();
		return 0;

	case CG_FX_CAMERASHAKE:
		CG_FX_CameraShake();
		return 0;

	default:
		trap->Error(ERR_DROP, "vmMain: unknown command %i", command);
		break;
	}
	return -1;
}
int CG_CrosshairPlayer(void)
{
	if (cg.time > cg.crosshairClientTime + 1000)
		return -1;

	if (cg.crosshairclientNum >= MAX_CLIENTS)
		return -1;

	return cg.crosshairclientNum;
}

int CG_LastAttacker(void)
{
	if (!cg.attackerTime)
		return -1;

	return cg.snap->ps.persistant[PERS_ATTACKER];
}

/*
================
CG_Argv
================
*/
const char* CG_Argv(const int arg)
{
	static char buffer[MAX_STRING_CHARS] = { 0 };
#endif

	cgi_Argv(arg, buffer, sizeof buffer);

	return buffer;
}

#ifdef SP_GAME
//========================================================================

/*
=================
CG_RegisterItemSounds

The server says this item is used on this level
=================
*/
void CG_RegisterItemSounds(const int itemNum)
{
	char data[MAX_QPATH] = {};
#else
/*
================
CG_Argc
================
*/
int CG_Argc(void)
{
	return trap->Cmd_Argc();
}

/*
=================
CG_RegisterItemSounds

The server says this item is used on this level
=================
*/
static void CG_RegisterItemSounds(const int itemNum)
{
	char data[MAX_QPATH] = { 0 };
	char* start = NULL;
	int len = 0;
#endif

	const gitem_t* item = &bg_itemlist[itemNum];

	if (item->pickup_sound)
	{
		cgi_S_RegisterSound(item->pickup_sound);
	}

	// parse the space seperated precache string for other media
#ifdef SP_GAME
	const char* s = item->sounds;
	if (!s || !s[0])
		return;

	while (*s)
	{
		const char* start = s;
		while (*s && *s != ' ')
		{
			s++;
		}

		const int len = s - start;
		if (len >= MAX_QPATH || len < 5)
		{
			CG_Error("PrecacheItem: %s has bad precache string",
				item->classname);
#else
	char* s = item->sounds;
	if (!s || !s[0])
		return;

	while (*s)
	{
		start = s;
		while (*s && *s != ' ')
		{
			s++;
		}

		len = s - start;
		if (len >= MAX_QPATH || len < 5)
		{
			trap->Error(ERR_DROP, "PrecacheItem: %s has bad precache string",
				item->classname);
#endif
			return;
		}
		memcpy(data, start, len);
		data[len] = 0;
		if (*s)
		{
			s++;
		}

#ifdef SP_GAME
		if (strcmp(data + len - 3, "wav") == 0)
		{
			cgi_S_RegisterSound(data);
		}
	}
}

/*
======================
CG_LoadingString

======================
*/
void CG_LoadingString(const char* s)
{
	Q_strncpyz(cg.infoScreenText, s, sizeof cg.infoScreenText);
	cgi_UpdateScreen();
}

static void CG_AS_Register()
{
	CG_LoadingString("ambient sound sets");

	assert(as_preCacheMap);

	//Load the ambient sets

	cgi_AS_AddPrecacheEntry("#clear"); // ;-)
	//FIXME: Don't ask... I had to get around a really nasty MS error in the templates with this...
	namePrecache_m::iterator pi;
	STL_ITERATE(pi, (*as_preCacheMap))
	{
		cgi_AS_AddPrecacheEntry((*pi).first.c_str());
	}

	cgi_AS_ParseSets();
}

/*
=================
CG_RegisterSounds

called during a precache command
=================
*/
static void CG_RegisterSounds()
{
	int i = 0;

	CG_AS_Register();

	CG_LoadingString("general sounds");

	//FIXME: add to cg.media?
	cgi_S_RegisterSound("sound/player/fallsplat.wav");
#else
		trap->S_RegisterSound(data);
	}

	// parse the space seperated precache string for other media
	s = item->precaches;
	if (!s || !s[0])
		return;

	while (*s)
	{
		start = s;
		while (*s && *s != ' ')
		{
			s++;
		}

		len = s - start;
		if (len >= MAX_QPATH || len < 5)
		{
			trap->Error(ERR_DROP, "PrecacheItem: %s has bad precache string",
				item->classname);
			return;
		}
		memcpy(data, start, len);
		data[len] = 0;
		if (*s)
		{
			s++;
		}

		if (strcmp(data + len - 3, "efx") == 0)
		{
			trap->FX_RegisterEffect(data);
		}
	}
}
const char* CG_ConfigString(const int index);

static void CG_AS_Register(void)
{
	const char* soundName = NULL;

	//	CG_LoadingString( "ambient sound sets" );

	//Load the ambient sets
#if 0 //as_preCacheMap was game-side.. that is evil.
	trap->AS_AddPrecacheEntry("#clear");	// ;-)
	//FIXME: Don't ask... I had to get around a really nasty MS error in the templates with this...
	namePrecache_m::iterator	pi;
	STL_ITERATE(pi, as_preCacheMap)
	{
		cgi_AS_AddPrecacheEntry(((*pi).first).c_str());
	}
#else
	trap->AS_AddPrecacheEntry("#clear");

	for (int i = 1; i < MAX_AMBIENT_SETS; i++)
	{
		soundName = CG_ConfigString(CS_AMBIENT_SET + i);
		if (!soundName || !soundName[0])
		{
			break;
		}

		trap->AS_AddPrecacheEntry(soundName);
	}
	soundName = CG_ConfigString(CS_GLOBAL_AMBIENT_SET);
	if (soundName && soundName[0] && Q_stricmp(soundName, "default"))
	{
		//global soundset
		trap->AS_AddPrecacheEntry(soundName);
	}
#endif

	trap->AS_ParseSets();
}

/*
=============================================================================

WEATHER SHOWN

The server's weather is the "*<command>" CS_EFFECTS strings: the map's entities (fx_rain ...), the map's default from
its Weather/<mapname>.cfg file and the "weather" command (game g_weather.c). What this client shows:
- cg_weather 0 (or r_weather below 0): no weather at all.
- r_weather 1 - 9 (the menu's weather selector): that preset instead of the server's weather.
- r_weather 0: the server's weather, so the map's default.
The renderer gets it from here only (it no longer reads r_weather itself), and it is rebuilt when a cvar changes and
on every CG_Init (map load, vid_restart). The saber rain fizz follows what is shown (bg_weather.c); the acid rain
damage is the server's and follows its weather whatever is shown.

=============================================================================
*/

static qboolean cgWeatherReady; // the renderer has a world for this map: weather commands can go to it

// -1: none, 0: the server's weather, 1 - 9: the player's preset
static int CG_WeatherShown(void)
{
	if (!cg_weather.integer || r_weather.integer < 0)
	{
		return -1;
	}
	if (BG_WeatherPresetName(r_weather.integer))
	{
		return r_weather.integer;
	}
	return 0;
}

static void CG_WeatherSend(const char* command)
{
	trap->RE_WorldEffectCommand(command);

	// the gameplay copy of the shown weather (saber rain fizz)
	BG_WeatherParseCommand(&cgs.weather, command);
}

// sends the renderer the whole weather this client shows
void CG_ApplyWeather(void)
{
	if (!cgWeatherReady)
	{
		return;
	}

	CG_WeatherSend("clear");

	const int shown = CG_WeatherShown();
	if (shown > 0)
	{
		CG_WeatherSend(BG_WeatherPresetName(shown));
	}
	else if (shown == 0)
	{
		// all the server's weather strings in index order, as they came (old ones are blanked, so skip empty slots)
		for (int i = 1; i < MAX_FX; i++)
		{
			const char* s = CG_ConfigString(CS_EFFECTS + i);
			if (s[0] == '*')
			{
				CG_WeatherSend(s + 1);
			}
		}
	}
}

// r_weather / cg_weather changed (menu, console): show the new choice now
void CG_WeatherCvarChanged(void)
{
	CG_ApplyWeather();
}

// the server's weather as the game keeps it (g_weather.c: all the "*" strings in index order when the map starts, each
// new one as it comes), whatever this client shows - the wind brace is predicted from it (bg_weather.c BG_WeatherGust)
static void CG_ServerWeatherRescan(void)
{
	BG_WeatherReset(&cgs.serverWeather);
	for (int i = 1; i < MAX_FX; i++)
	{
		const char* s = CG_ConfigString(CS_EFFECTS + i);
		if (s[0] == '*')
		{
			BG_WeatherParseCommand(&cgs.serverWeather, s);
		}
	}
}

const bgWeatherState_t* CG_ServerWeather(void)
{
	return &cgs.serverWeather;
}

//a global weather effect (rain, snow, etc): a CS_EFFECTS string starting with '*' arrived or changed
void CG_ParseWeatherEffect(const char* str)
{
	BG_WeatherParseCommand(&cgs.serverWeather, str); // the server's weather, whatever this client shows

	// before the map is up CG_Init sends them all; with the player's own choice or no weather they don't show
	if (!cgWeatherReady || CG_WeatherShown() != 0)
	{
		return;
	}
	CG_WeatherSend(str + 1); //pass the '*'
}

extern int cgSiegeRoundBeganTime;

void CG_ParseSiegeState(const char* str)
{
	int i = 0;
	int j = 0;
	//	int prevState = cgSiegeRoundState;
	char b[1024] = { 0 };

	while (str[i] && str[i] != '|')
	{
		b[j] = str[i];
		i++;
		j++;
	}
	b[j] = 0;
	cgSiegeRoundState = atoi(b);

	if (str[i] == '|')
	{
		j = 0;
		i++;
		while (str[i])
		{
			b[j] = str[i];
			i++;
			j++;
		}
		b[j] = 0;
		//		if (cgSiegeRoundState != prevState)
		{
			//it changed
			cgSiegeRoundTime = atoi(b);
			if (cgSiegeRoundState == 0 || cgSiegeRoundState == 2)
			{
				cgSiegeRoundBeganTime = cgSiegeRoundTime;
			}
		}
	}
	else
	{
		cgSiegeRoundTime = cg.time;
	}
}

/*
=================
CG_RegisterSounds

called during a precache command
=================
*/
void CG_PrecacheNPCSounds(const char* str);
void CG_ParseSiegeObjectiveStatus(const char* str);
extern int cg_beatingSiegeTime;
extern int cg_siegeWinTeam;

static void CG_RegisterSounds(void)
{
	int i = 0;
	char items[MAX_ITEMS + 1] = { 0 };
	const char* soundName = NULL;

	CG_AS_Register();

	//	CG_LoadingString( "sounds" );

	trap->S_RegisterSound("sound/weapons/melee/punch1.mp3");
	trap->S_RegisterSound("sound/weapons/melee/punch2.mp3");
	trap->S_RegisterSound("sound/weapons/melee/punch3.mp3");
	trap->S_RegisterSound("sound/weapons/melee/punch4.mp3");
	trap->S_RegisterSound("sound/movers/objects/saber_slam");

	trap->S_RegisterSound("sound/player/bodyfall_human1.wav");
	trap->S_RegisterSound("sound/player/bodyfall_human2.wav");
	trap->S_RegisterSound("sound/player/bodyfall_human3.wav");

	//test effects
	trap->FX_RegisterEffect("effects/mp/test_sparks.efx");
	trap->FX_RegisterEffect("effects/mp/test_wall_impact.efx");

	cgs.media.oneMinuteSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM004");
	cgs.media.fiveMinuteSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM005");
	cgs.media.oneFragSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM001");
	cgs.media.twoFragSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM002");
	cgs.media.threeFragSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM003");
	cgs.media.count3Sound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM035");
	cgs.media.count2Sound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM036");
	cgs.media.count1Sound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM037");
	cgs.media.countFightSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM038");

	cgs.media.hackerIconShader = trap->R_RegisterShaderNoMip("gfx/mp/c_icon_tech");

	cgs.media.redSaberGlowShader = trap->R_RegisterShader("gfx/effects/sabers/red_glow");
	cgs.media.redSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/red_line");
	cgs.media.orangeSaberGlowShader = trap->R_RegisterShader("gfx/effects/sabers/orange_glow");
	cgs.media.orangeSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/orange_line");
	cgs.media.yellowSaberGlowShader = trap->R_RegisterShader("gfx/effects/sabers/yellow_glow");
	cgs.media.yellowSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/yellow_line");
	cgs.media.greenSaberGlowShader = trap->R_RegisterShader("gfx/effects/sabers/green_glow");
	cgs.media.greenSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/green_line");
	cgs.media.blueSaberGlowShader = trap->R_RegisterShader("gfx/effects/sabers/blue_glow");
	cgs.media.blueSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/blue_line");
	cgs.media.purpleSaberGlowShader = trap->R_RegisterShader("gfx/effects/sabers/purple_glow");
	cgs.media.purpleSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/purple_line");
	cgs.media.saberSolidCoreShader = trap->R_RegisterShader("gfx/effects/sabers/solidcore_mask");
	cgs.media.saberSolidCoreHotShader = trap->R_RegisterShader("gfx/effects/sabers/solidcore_hot");
	cgs.media.saberBlurShader = trap->R_RegisterShader("gfx/effects/sabers/saberBlur");
	cgs.media.unstableBlurShader = trap->R_RegisterShader("gfx/effects/TFASabers/trail_unstable");
	cgs.media.swordTrailShader = trap->R_RegisterShader("gfx/effects/sabers/swordTrail");
	cgs.media.sfxSaberTrailShader = trap->R_RegisterShader("gfx/effects/sabers/saber_trail");
	cgs.media.sfxSaberBladeShader = trap->R_RegisterShader("gfx/effects/sabers/saber_blade");
	cgs.media.sfxSaberBlade2Shader = trap->R_RegisterShader("gfx/effects/sabers/saber_blade_rgb");
	cgs.media.sfxSaberEndShader = trap->R_RegisterShader("gfx/effects/sabers/saber_end");
	cgs.media.sfxSaberEnd2Shader = trap->R_RegisterShader("gfx/effects/sabers/saber_end_rgb");
	cgs.media.rgbSaberGlowShader = trap->R_RegisterShader("gfx/effects/sabers/rgb_glow");
	cgs.media.rgbSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/rgb_line");
	cgs.media.rgbSaberCore2Shader = trap->R_RegisterShader("gfx/effects/sabers/rgb_core");
	cgs.media.blackSaberGlowShader = trap->R_RegisterShader("gfx/effects/sabers/black_glow");
	cgs.media.blackSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/black_blade");
	cgs.media.blackSaberTrail = trap->R_RegisterShader("gfx/effects/sabers/blacksaberBlur");
	cgs.media.whiteIgniteFlare = trap->R_RegisterShader("gfx/effects/sabers/white_ignite_flare");
	cgs.media.blackIgniteFlare = trap->R_RegisterShader("gfx/effects/sabers/black_ignite_flare");
	cgs.media.whiteIgniteFlare02 = trap->R_RegisterShader("gfx/effects/sabers/white_ignite_flare02");
	cgs.media.blackIgniteFlare02 = trap->R_RegisterShader("gfx/effects/sabers/black_ignite_flare02");
	cgs.media.redIgniteFlare = trap->R_RegisterShader("gfx/effects/sabers/red_ignite_flare");
	cgs.media.greenIgniteFlare = trap->R_RegisterShader("gfx/effects/sabers/green_ignite_flare");
	cgs.media.purpleIgniteFlare = trap->R_RegisterShader("gfx/effects/sabers/purple_ignite_flare");
	cgs.media.blueIgniteFlare = trap->R_RegisterShader("gfx/effects/sabers/blue_ignite_flare");
	cgs.media.orangeIgniteFlare = trap->R_RegisterShader("gfx/effects/sabers/orange_ignite_flare");
	cgs.media.yellowIgniteFlare = trap->R_RegisterShader("gfx/effects/sabers/yellow_ignite_flare");
	cgs.media.limeSaberGlowShader = trap->R_RegisterShader("gfx/effects/sabers/lime_glow");
	cgs.media.limeSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/lime_line");
	//TFA Sabers
	cgs.media.rgbTFASaberCoreShader = trap->R_RegisterShader("gfx/effects/TFASabers/blade_TFA");
	//cgs.media.unstableRedSaberCoreShader = trap->R_RegisterShader("gfx/effects/sabers/saber_blade_unstable");
	cgs.media.unstableRedSaberCoreShader = trap->R_RegisterShader("gfx/effects/TFASabers/blade_TFA");

	//Original Trilogy Sabers
	cgs.media.otSaberCoreShader = trap->R_RegisterShader("gfx/effects/OTsabers/ot_saberCore");
	cgs.media.redOTGlowShader = trap->R_RegisterShader("gfx/effects/OTsabers/ot_redGlow");
	cgs.media.orangeOTGlowShader = trap->R_RegisterShader("gfx/effects/OTsabers/ot_orangeGlow");
	cgs.media.yellowOTGlowShader = trap->R_RegisterShader("gfx/effects/OTsabers/ot_yellowGlow");
	cgs.media.greenOTGlowShader = trap->R_RegisterShader("gfx/effects/OTsabers/ot_greenGlow");
	cgs.media.blueOTGlowShader = trap->R_RegisterShader("gfx/effects/OTsabers/ot_blueGlow");
	cgs.media.purpleOTGlowShader = trap->R_RegisterShader("gfx/effects/OTsabers/ot_purpleGlow");

	//Episode I Sabers
	cgs.media.ep1SaberCoreShader = trap->R_RegisterShader("gfx/effects/Ep1Sabers/saber_core");
	cgs.media.redEp1GlowShader = trap->R_RegisterShader("gfx/effects/Ep1Sabers/red_glowa");
	cgs.media.orangeEp1GlowShader = trap->R_RegisterShader("gfx/effects/Ep1Sabers/orange_glowa");
	cgs.media.yellowEp1GlowShader = trap->R_RegisterShader("gfx/effects/Ep1Sabers/yellow_glowa");
	cgs.media.greenEp1GlowShader = trap->R_RegisterShader("gfx/effects/Ep1Sabers/green_glowa");
	cgs.media.blueEp1GlowShader = trap->R_RegisterShader("gfx/effects/Ep1Sabers/blue_glowa");
	cgs.media.purpleEp1GlowShader = trap->R_RegisterShader("gfx/effects/Ep1Sabers/purple_glowa");
	//Episode II Sabers
	cgs.media.ep2SaberCoreShader = trap->R_RegisterShader("gfx/effects/Ep2Sabers/saber_core");
	cgs.media.redEp2GlowShader = trap->R_RegisterShader("gfx/effects/Ep2Sabers/red_glowa");
	cgs.media.orangeEp2GlowShader = trap->R_RegisterShader("gfx/effects/Ep2Sabers/orange_glowa");
	cgs.media.yellowEp2GlowShader = trap->R_RegisterShader("gfx/effects/Ep2Sabers/yellow_glowa");
	cgs.media.greenEp2GlowShader = trap->R_RegisterShader("gfx/effects/Ep2Sabers/green_glowa");
	cgs.media.blueEp2GlowShader = trap->R_RegisterShader("gfx/effects/Ep2Sabers/blue_glowa");
	cgs.media.purpleEp2GlowShader = trap->R_RegisterShader("gfx/effects/Ep2Sabers/purple_glowa");
	//Episode III Sabers
	cgs.media.ep3SaberCoreShader = trap->R_RegisterShader("gfx/effects/Ep3Sabers/saber_core");
	cgs.media.redEp3GlowShader = trap->R_RegisterShader("gfx/effects/Ep3Sabers/red_glowa");
	cgs.media.orangeEp3GlowShader = trap->R_RegisterShader("gfx/effects/Ep3Sabers/orange_glowa");
	cgs.media.yellowEp3GlowShader = trap->R_RegisterShader("gfx/effects/Ep3Sabers/yellow_glowa");
	cgs.media.greenEp3GlowShader = trap->R_RegisterShader("gfx/effects/Ep3Sabers/green_glowa");
	cgs.media.blueEp3GlowShader = trap->R_RegisterShader("gfx/effects/Ep3Sabers/blue_glowa");
	cgs.media.purpleEp3GlowShader = trap->R_RegisterShader("gfx/effects/Ep3Sabers/purple_glowa");

	cgs.media.forceCoronaShader = trap->R_RegisterShaderNoMip("gfx/hud/force_swirl");

	cgs.media.yellowDroppedSaberShader = trap->R_RegisterShader("gfx/effects/yellow_glow");

	cgs.media.rivetMarkShader = trap->R_RegisterShader("gfx/damage/rivetmark");

	trap->R_RegisterShader("gfx/effects/saberFlare");

	trap->R_RegisterShader("powerups/ysalimarishell");

	trap->R_RegisterShader("gfx/effects/forcePush");

	trap->R_RegisterShader("gfx/misc/red_dmgshield");
	trap->R_RegisterShader("gfx/misc/red_portashield");
	trap->R_RegisterShader("gfx/misc/blue_dmgshield");
	trap->R_RegisterShader("gfx/misc/blue_portashield");

	trap->R_RegisterShader("models/map_objects/imp_mine/turret_chair_dmg.tga");

	trap->S_RegisterSound("sound/weapons/saber/saberlockstart.mp3");
	trap->S_RegisterSound("sound/weapons/saber/saberlockend.mp3");

	for (i = 1; i < 5; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saber_locking_start%d.mp3", i));
	}

	for (i = 1; i < 5; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saber_locking_end%d.mp3wav", i));
	}
	for (i = 1; i < 11; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saberhup%i", i));
	}

	for (i = 1; i < 90; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saberblock%i", i));
	}

	for (i = 1; i < 4; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/bounce%i", i));
	}

	for (i = 1; i < 4; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saber_goodparry%i", i));
	}

	for (i = 1; i < 4; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saber_perfectblock%i", i));
	}

	for (i = 1; i < 4; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saberknock%i", i));
	}

	for (i = 1; i < 18; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saberkill%d.mp3", i));
	}
	for (i = 1; i < 5; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saberhit_droid%d.mp3", i));
	}
	for (i = 1; i < 12; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saberstabdown%d.mp3", i));
	}
	for (i = 1; i < 18; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/saber/saberstrikewall%d.mp3", i));
	}

	trap->S_RegisterSound("sound/effects/fireburst");

	trap->S_RegisterSound("sound/weapons/saber/enemy_saber_on");
	trap->S_RegisterSound("sound/weapons/saber/enemy_saber_off");

	trap->S_RegisterSound("sound/weapons/saber/saberhum1");
	trap->S_RegisterSound("sound/weapons/saber/saberhum2");
	trap->S_RegisterSound("sound/weapons/saber/saberhum3");
	trap->S_RegisterSound("sound/weapons/saber/saberhum4");
	trap->S_RegisterSound("sound/weapons/saber/saberhum5");
	trap->S_RegisterSound("sound/weapons/saber/saberhum6");
	trap->S_RegisterSound("sound/weapons/saber/saberhum7");
	trap->S_RegisterSound("sound/weapons/saber/saberhum8");
	trap->S_RegisterSound("sound/weapons/saber/saberhum9");
	trap->S_RegisterSound("sound/weapons/saber/saberon");
	trap->S_RegisterSound("sound/weapons/saber/saberon1");
	trap->S_RegisterSound("sound/weapons/saber/saberon2");
	trap->S_RegisterSound("sound/weapons/saber/saberon3");
	trap->S_RegisterSound("sound/weapons/saber/saberon4");
	trap->S_RegisterSound("sound/weapons/saber/saberon5");
	trap->S_RegisterSound("sound/weapons/saber/saberon6");
	trap->S_RegisterSound("sound/weapons/saber/saberoff");
	trap->S_RegisterSound("sound/weapons/saber/saberoffquick");
	trap->S_RegisterSound("sound/weapons/saber/saberhitwall1");
	trap->S_RegisterSound("sound/weapons/saber/saberhitwall2");
	trap->S_RegisterSound("sound/weapons/saber/saberhitwall3");
	trap->S_RegisterSound("sound/weapons/saber/saberhit");
	trap->S_RegisterSound("sound/weapons/saber/saberhit1");
	trap->S_RegisterSound("sound/weapons/saber/saberhit2");
	trap->S_RegisterSound("sound/weapons/saber/saberhit3");
	trap->S_RegisterSound("sound/weapons/saber/saberhit4");
	trap->S_RegisterSound("sound/weapons/saber/saberhit5");
	trap->S_RegisterSound("sound/weapons/saber/saberhit6");
	trap->S_RegisterSound("sound/weapons/saber/saberhit7");
	trap->S_RegisterSound("sound/weapons/saber/saberhit8");
	trap->S_RegisterSound("sound/weapons/saber/saberhit9");
	trap->S_RegisterSound("sound/weapons/saber/saberhit10");
	trap->S_RegisterSound("sound/weapons/saber/saberhit11");
	trap->S_RegisterSound("sound/weapons/saber/saberhit12");
	trap->S_RegisterSound("sound/weapons/saber/saberhit13");
	trap->S_RegisterSound("sound/weapons/saber/saberhit14");
	trap->S_RegisterSound("sound/weapons/saber/saberhit15");

	trap->S_RegisterSound("sound/weapons/saber/saber_catch.mp3");
	trap->S_RegisterSound("sound/weapons/saber/sabercatch.mp3");

	trap->S_RegisterSound("sound/weapons/saber/lightning1");
	trap->S_RegisterSound("sound/weapons/saber/lightning2");
	trap->S_RegisterSound("sound/weapons/saber/lightning3");

	cgs.media.teamHealSound = trap->S_RegisterSound("sound/weapons/force/teamheal.wav");
	cgs.media.teamRegenSound = trap->S_RegisterSound("sound/weapons/force/teamforce.wav");

	trap->S_RegisterSound("sound/weapons/force/heal.wav");
	trap->S_RegisterSound("sound/weapons/force/speed.mp3");
	trap->S_RegisterSound("sound/weapons/force/dash.mp3");
	trap->S_RegisterSound("sound/weapons/force/see.wav");
	trap->S_RegisterSound("sound/weapons/force/rage.mp3");
	trap->S_RegisterSound("sound/weapons/force/lightning.mp3");
	trap->S_RegisterSound("sound/weapons/force/lightning2.wav");
	trap->S_RegisterSound("sound/weapons/force/lightning3.mp3");
	trap->S_RegisterSound("sound/weapons/force/DarkStasis.mp3");
	trap->S_RegisterSound("sound/weapons/force/DarkStasis1.mp3");
	trap->S_RegisterSound("sound/weapons/force/DarkStasis2.mp3");
	trap->S_RegisterSound("sound/weapons/force/DarkStasis3.mp3");
	trap->S_RegisterSound("sound/weapons/force/Darkstasisloop.wav");

	trap->S_RegisterSound("sound/weapons/force/lightninghit1.mp3");
	trap->S_RegisterSound("sound/weapons/force/lightninghit2.mp3");
	trap->S_RegisterSound("sound/weapons/force/lightninghit3.mp3");
	trap->S_RegisterSound("sound/weapons/force/drain.wav");
	trap->S_RegisterSound("sound/weapons/force/jumpbuild.mp3");
	trap->S_RegisterSound("sound/weapons/force/distract.wav");
	trap->S_RegisterSound("sound/weapons/force/distractstop.wav");
	trap->S_RegisterSound("sound/weapons/force/pull.wav");
	trap->S_RegisterSound("sound/weapons/force/push.mp3");
	trap->S_RegisterSound("sound/weapons/force/pushlow.mp3");
	trap->S_RegisterSound("sound/weapons/force/pushed.mp3");
	trap->S_RegisterSound("sound/weapons/force/pushhard.mp3");
	trap->S_RegisterSound("sound/weapons/force/pushyoda.mp3");
	trap->S_RegisterSound("sound/weapons/force/destruction.mp3");
	trap->S_RegisterSound("sound/weapons/force/repulsepush.wav");
	trap->S_RegisterSound("sound/flamethrower/flamethrower");

	for (i = 1; i < 3; i++)
	{
		trap->S_RegisterSound(va("sound/weapons/thermal/bounce%i.wav", i));
	}

	trap->S_RegisterSound("sound/movers/switches/switch2.wav");
	trap->S_RegisterSound("sound/movers/switches/switch3.wav");
	trap->S_RegisterSound("sound/ambience/spark5.wav");
	trap->S_RegisterSound("sound/chars/turret/ping.wav");
	trap->S_RegisterSound("sound/chars/turret/startup.wav");
	trap->S_RegisterSound("sound/chars/turret/shutdown.wav");
	trap->S_RegisterSound("sound/chars/turret/move.wav");
	trap->S_RegisterSound("sound/player/pickuphealth.wav");
	trap->S_RegisterSound("sound/player/pickupshield.wav");

	trap->S_RegisterSound("sound/effects/glassbreak1.wav");

	trap->S_RegisterSound("sound/weapons/rocket/tick.wav");
	trap->S_RegisterSound("sound/weapons/rocket/lock.wav");

	trap->S_RegisterSound("sound/weapons/force/speedloop.wav");

	trap->S_RegisterSound("sound/weapons/force/protecthit.mp3"); //PDSOUND_PROTECTHIT
	trap->S_RegisterSound("sound/weapons/force/protect.mp3"); //PDSOUND_PROTECT
	trap->S_RegisterSound("sound/weapons/force/absorbhit.mp3"); //PDSOUND_ABSORBHIT
	trap->S_RegisterSound("sound/weapons/force/absorb.mp3"); //PDSOUND_ABSORB
	trap->S_RegisterSound("sound/weapons/force/jump.mp3"); //PDSOUND_FORCEJUMP
	trap->S_RegisterSound("sound/weapons/force/jumpsmall.mp3"); //PDSOUND_FORCEJUMP
	trap->S_RegisterSound("sound/weapons/force/grip.mp3"); //PDSOUND_FORCEGRIP
	trap->S_RegisterSound("sound/weapons/force/griploop.wav"); //PDSOUND_FORCEGRIP
	trap->S_RegisterSound("sound/weapons/force/force_grasp.mp3"); //PDSOUND_FORCEGRASP

	if (cgs.gametype >= GT_TEAM || com_buildScript.integer)
	{
		cgs.media.redLeadsSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM046");
		cgs.media.blueLeadsSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM045");
		cgs.media.teamsTiedSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM032");

		cgs.media.redScoredSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM044");
		cgs.media.blueScoredSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM043");

		if (cgs.gametype == GT_CTF || com_buildScript.integer)
		{
			cgs.media.redFlagReturnedSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM042");
			cgs.media.blueFlagReturnedSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM041");
			cgs.media.redTookFlagSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM040");
			cgs.media.blueTookFlagSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM039");
		}
		if (cgs.gametype == GT_CTY)
		{
			cgs.media.redYsalReturnedSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM050");
			cgs.media.blueYsalReturnedSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM049");
			cgs.media.redTookYsalSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM048");
			cgs.media.blueTookYsalSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM047");
		}
	}

	cgs.media.drainSound = trap->S_RegisterSound("sound/weapons/force/drained.mp3");

	cgs.media.happyMusic = trap->S_RegisterSound("music/goodsmall.mp3");
	cgs.media.dramaticFailure = trap->S_RegisterSound("music/badsmall.mp3");

	//PRECACHE ALL MUSIC HERE (don't need to precache normally because it's streamed off the disk)
	if (com_buildScript.integer)
	{
		trap->S_StartBackgroundTrack("music/mp/duel.mp3", "music/mp/duel.mp3", qfalse);
	}

	cg.loadLCARSStage = 1;
#endif

	cgs.media.selectSound = cgi_S_RegisterSound("sound/weapons/change.wav");

#ifdef SP_GAME
	cgs.media.selectSound2 = cgi_S_RegisterSound("sound/interface/sub_select.wav");
	//	cgs.media.useNothingSound = cgi_S_RegisterSound( "sound/items/use_nothing.wav" );

	cgs.media.noAmmoSound = cgi_S_RegisterSound("sound/weapons/noammo.wav");
#else
	cgs.media.teleInSound = trap->S_RegisterSound("sound/player/telein.wav");
	cgs.media.teleOutSound = trap->S_RegisterSound("sound/player/teleout.wav");
	cgs.media.respawnSound = trap->S_RegisterSound("sound/items/respawn1.wav");

	trap->S_RegisterSound("sound/movers/objects/objectHit.wav");

	cgs.media.talkSound = trap->S_RegisterSound("sound/player/talk.wav");
#endif
	//	cgs.media.talkSound = 	cgi_S_RegisterSound( "sound/interface/communicator.wav" );
	cgs.media.landSound = cgi_S_RegisterSound("sound/player/land1.wav");
#ifndef SP_GAME
	cgs.media.fallSound = trap->S_RegisterSound("sound/player/fallsplat.wav");

	cgs.media.crackleSound = trap->S_RegisterSound("sound/effects/energy_crackle.wav");
	//#ifdef JK2AWARDS
	cgs.media.impressiveSound = trap->S_RegisterSound("sound/player/impressiveSound.mp3");
	cgs.media.excellentSound = trap->S_RegisterSound("sound/player/excellentSound.mp3");
	cgs.media.deniedSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM017");
	cgs.media.humiliationSound = trap->S_RegisterSound("sound/player/humiliationSound.mp3");
	cgs.media.defendSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM024");
#endif
	//#endif

	cgs.media.rollSound = cgi_S_RegisterSound("sound/player/roll1.wav");
#ifdef SP_GAME
	theFxScheduler.RegisterEffect("env/slide_dust");

	cgs.media.overchargeFastSound = cgi_S_RegisterSound("sound/weapons/overchargeFast.wav");
	cgs.media.overchargeSlowSound = cgi_S_RegisterSound("sound/weapons/overchargeSlow.wav");
	cgs.media.overchargeLoopSound = cgi_S_RegisterSound("sound/weapons/overchargeLoop.wav");
	cgs.media.overchargeEndSound = cgi_S_RegisterSound("sound/weapons/overchargeEnd.wav");
#endif

	cgs.media.batteryChargeSound = cgi_S_RegisterSound("sound/interface/pickup_battery.wav");

#ifdef SP_GAME
	cgs.media.messageLitSound = cgi_S_RegisterSound("sound/interface/update");
#else
	cgs.media.messageLitSound = trap->S_RegisterSound("sound/interface/update.wav");

	cgs.media.noforceSound = trap->S_RegisterSound("sound/weapons/force/noforce");
#endif

	cgs.media.overload = cgi_S_RegisterSound("sound/weapons/force/overload");
	cgs.media.overheatgun = cgi_S_RegisterSound("sound/vehicles/weapons/imp_blaster/impact.mp3");
#ifdef SP_GAME
	cgs.media.noforceSound = cgi_S_RegisterSound("sound/weapons/force/noforce");
#endif

	cgs.media.watrInSound = cgi_S_RegisterSound("sound/player/watr_in.wav");
	cgs.media.watrOutSound = cgi_S_RegisterSound("sound/player/watr_out.wav");
	cgs.media.watrUnSound = cgi_S_RegisterSound("sound/player/watr_un.wav");

#ifdef SP_GAME
	cgs.media.impressiveSound = cgi_S_RegisterSound("sound/player/impressiveSound.mp3");
	cgs.media.excellentSound = cgi_S_RegisterSound("sound/player/excellentSound.mp3");
	cgs.media.deniedSound = cgi_S_RegisterSound("sound/chars/protocol/misc/40MOM017");
	cgs.media.humiliationSound = cgi_S_RegisterSound("sound/player/humiliationSound.mp3");
	cgs.media.defendSound = cgi_S_RegisterSound("sound/chars/protocol/misc/40MOM024");
#endif

	cgs.media.atstWaterInSound[0] = cgi_S_RegisterSound("sound/chars/atst/atst_water_in1.wav");
	cgs.media.atstWaterInSound[1] = cgi_S_RegisterSound("sound/chars/atst/atst_water_in2.wav");
	cgs.media.atstWaterOutSound[0] = cgi_S_RegisterSound("sound/chars/atst/atst_water_out1.wav");
	cgs.media.atstWaterOutSound[1] = cgi_S_RegisterSound("sound/chars/atst/atst_water_out2.wav");

#ifdef SP_GAME
	if (gi.totalMapContents() & CONTENTS_LAVA)
	{
#endif
		cgs.media.lavaInSound = cgi_S_RegisterSound("sound/player/inlava.wav");
		cgs.media.lavaOutSound = cgi_S_RegisterSound("sound/player/watr_out.wav");
#ifdef SP_GAME
		cgs.media.lavaUnSound = cgi_S_RegisterSound("sound/player/muckexit.wav");
	}
#else
	cgs.media.lavaUnSound = trap->S_RegisterSound("sound/player/watr_un.wav");

	cgs.media.explosionModel = trap->R_RegisterModel("models/map_objects/mp/sphere.md3");
	cgs.media.surfaceExplosionShader = trap->R_RegisterShader("surfaceExplosion");

	cgs.media.disruptorShader = trap->R_RegisterShader("gfx/effects/burn");

	if (com_buildScript.integer)
	{
		trap->R_RegisterShader("gfx/effects/turretflashdie");
	}

	cgs.media.solidWhite = trap->R_RegisterShader("gfx/effects/solidWhite_cull");

	trap->R_RegisterShader("gfx/misc/mp_light_enlight_disable");
	trap->R_RegisterShader("gfx/misc/mp_dark_enlight_disable");

	trap->R_RegisterModel("models/map_objects/mp/sphere.md3");
	trap->R_RegisterModel("models/items/remote.md3");

	cgs.media.holocronPickup = trap->S_RegisterSound("sound/player/holocron.wav");
#endif
	// Zoom
	cgs.media.zoomStart = cgi_S_RegisterSound("sound/interface/zoomstart.wav");
	cgs.media.zoomLoop = cgi_S_RegisterSound("sound/interface/zoomloop.wav");
	cgs.media.zoomEnd = cgi_S_RegisterSound("sound/interface/zoomend.wav");

#ifdef SP_GAME
	cgi_S_RegisterSound("sound/chars/turret/startup.wav");
	cgi_S_RegisterSound("sound/chars/turret/shutdown.wav");
	cgi_S_RegisterSound("sound/chars/turret/ping.wav");
	cgi_S_RegisterSound("sound/chars/turret/move.wav");
	cgi_S_RegisterSound("sound/player/use_sentry");
	cgi_R_RegisterModel("models/items/psgun.glm");
	theFxScheduler.RegisterEffect("turret/explode");
	theFxScheduler.RegisterEffect("sparks/spark_exp_nosnd");
#endif

	for (i = 0; i < 4; i++)
	{
		char name[MAX_QPATH] = { 0 };
		Com_sprintf(name, sizeof name, "sound/player/footsteps/stone_step%i.wav", i + 1);
#ifdef SP_GAME
		cgs.media.footsteps[FOOTSTEP_NORMAL][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/metal_step%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_METAL][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/stone_step%i.wav", i + 1);
#endif
		cgs.media.footsteps[FOOTSTEP_STONEWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/stone_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_STONERUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/metal_step%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_METALWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/metal_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_METALRUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/pipe_step%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_PIPEWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/pipe_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_PIPERUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/water_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_SPLASH][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/water_walk%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_WADE][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/water_wade_0%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_SWIM][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/snow_step%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_SNOWWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/snow_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_SNOWRUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/sand_walk%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_SANDWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/sand_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_SANDRUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/grass_step%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_GRASSWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/grass_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_GRASSRUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/dirt_step%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_DIRTWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/dirt_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_DIRTRUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/mud_walk%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_MUDWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/mud_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_MUDRUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/gravel_walk%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_GRAVELWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/gravel_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_GRAVELRUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/rug_step%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_RUGWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/rug_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_RUGRUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/wood_walk%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_WOODWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/wood_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_WOODRUN][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/SBD_walk%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_SBDWALK][i] = cgi_S_RegisterSound(name);

		Com_sprintf(name, sizeof name, "sound/player/footsteps/SBD_run%i.wav", i + 1);
		cgs.media.footsteps[FOOTSTEP_SBDRUN][i] = cgi_S_RegisterSound(name);
	}

#ifdef SP_GAME
	cg.loadLCARSStage = 1;
	CG_LoadingString("item sounds");

	// only register the items that the server says we need
	char items[MAX_ITEMS + 1] = {};
#endif
	//Raz: Fixed buffer overflow
	Q_strncpyz(items, CG_ConfigString(CS_ITEMS), sizeof items);

	for (i = 1; i < bg_numItems; i++)
	{
#ifdef SP_GAME
		if (items[i] == '1') //even with sound pooling, don't clutter it for low end machines
		{
			CG_RegisterItemSounds(i);
		}
	}

	cg.loadLCARSStage = 2;
	CG_LoadingString("preregistered sounds");

	for (i = 1; i < MAX_SOUNDS; i++)
	{
		const char* soundName = CG_ConfigString(CS_SOUNDS + i);
#else
		if (items[i] == '1' || com_buildScript.integer)
		{
			CG_RegisterItemSounds(i);
		}
	}

	for (i = 1; i < MAX_SOUNDS; i++)
	{
		soundName = CG_ConfigString(CS_SOUNDS + i);
#endif
		if (!soundName[0])
		{
			break;
		}
		if (soundName[0] == '*')
		{
#ifdef SP_GAME
			continue; // custom sound
		}
		if (!(i & 7))
		{
			CG_LoadingString(soundName);
		}
		cgs.sound_precache[i] = cgi_S_RegisterSound(soundName);
	}
}

/*
=============================================================================

CLIENT INFO

=============================================================================
*/

/*
==========================
CG_RegisterClientSkin
==========================
*/
static qboolean CG_RegisterClientSkin(clientInfo_t* ci,
	const char* headModelName, const char* headSkinName,
	const char* torsoModelName, const char* torsoSkinName,
	const char* legsModelName, const char* legsSkinName)
{
	char lfilename[MAX_QPATH] = {};

	Com_sprintf(lfilename, sizeof lfilename, "models/players/%s/lower_%s.skin", legsModelName, legsSkinName);
	ci->legsSkin = cgi_R_RegisterSkin(lfilename);

	if (!ci->legsSkin)
	{
		//		Com_Printf( "Failed to load skin file: %s : %s\n", legsModelName, legsSkinName );
		//return qfalse;
	}

	if (torsoModelName && torsoSkinName && torsoModelName[0] && torsoSkinName[0])
	{
		char tfilename[MAX_QPATH] = {};
		Com_sprintf(tfilename, sizeof tfilename, "models/players/%s/upper_%s.skin", torsoModelName, torsoSkinName);
		ci->torsoSkin = cgi_R_RegisterSkin(tfilename);

		if (!ci->torsoSkin)
		{
			Com_Printf("Failed to load skin file: %s : %s\n", torsoModelName, torsoSkinName);
			return qfalse;
		}
	}

	if (headModelName && headSkinName && headModelName[0] && headSkinName[0])
	{
		char hfilename[MAX_QPATH] = {};
		Com_sprintf(hfilename, sizeof hfilename, "models/players/%s/head_%s.skin", headModelName, headSkinName);
		ci->headSkin = cgi_R_RegisterSkin(hfilename);

		if (!ci->headSkin)
		{
			Com_Printf("Failed to load skin file: %s : %s\n", headModelName, headSkinName);
			return qfalse;
		}
	}

	return qtrue;
}

/*
==========================
CG_RegisterClientModelname
==========================
*/
qboolean CG_RegisterClientModelname(clientInfo_t* ci,
	const char* headModelName, const char* headSkinName,
	const char* torsoModelName, const char* torsoSkinName,
	const char* legsModelName, const char* legsSkinName)
{
	/*
	Ghoul2 Insert Start
	*/
#if 1
	char filename[MAX_QPATH] = {};

	if (!legsModelName || !legsModelName[0])
	{
		return qtrue;
	}
	Com_sprintf(filename, sizeof filename, "models/players/%s/lower.mdr", legsModelName);
	ci->legsModel = cgi_R_RegisterModel(filename);
	if (!ci->legsModel)
	{
		//he's not skeletal, try the old way
		Com_sprintf(filename, sizeof filename, "models/players/%s/lower.md3", legsModelName);
		ci->legsModel = cgi_R_RegisterModel(filename);
		if (!ci->legsModel)
		{
			Com_Printf(S_COLOR_RED"Failed to load model file %s\n", filename);
			return qfalse;
		}
	}

	if (torsoModelName && torsoModelName[0])
	{
		//You are trying to set one
		Com_sprintf(filename, sizeof filename, "models/players/%s/upper.mdr", torsoModelName);
		ci->torsoModel = cgi_R_RegisterModel(filename);
		if (!ci->torsoModel)
		{
			//he's not skeletal, try the old way
			Com_sprintf(filename, sizeof filename, "models/players/%s/upper.md3", torsoModelName);
			ci->torsoModel = cgi_R_RegisterModel(filename);
			if (!ci->torsoModel)
			{
				Com_Printf(S_COLOR_RED"Failed to load model file %s\n", filename);
				return qfalse;
			}
		}
	}
	else
	{
		ci->torsoModel = 0;
	}

	if (headModelName && headModelName[0])
	{
		//You are trying to set one
		Com_sprintf(filename, sizeof filename, "models/players/%s/head.md3", headModelName);
		ci->headModel = cgi_R_RegisterModel(filename);
		if (!ci->headModel)
		{
			Com_Printf(S_COLOR_RED"Failed to load model file %s\n", filename);
			return qfalse;
		}
	}
	else
	{
		ci->headModel = 0;
	}

	// if any skins failed to load, return failure
	if (!CG_RegisterClientSkin(ci, headModelName, headSkinName, torsoModelName, torsoSkinName, legsModelName,
		legsSkinName))
	{
		//Com_Printf( "Failed to load skin file: %s : %s/%s : %s/%s : %s\n", headModelName, headSkinName, torsoModelName, torsoSkinName, legsModelName, legsSkinName );
		return qfalse;
	}

	//FIXME: for now, uses the legs model dir for anim cfg, but should we set this in some sort of NPCs.cfg?
	// load the animation file set
	ci->animFileIndex = G_ParseAnimFileSet(legsModelName);
	if (ci->animFileIndex < 0)
	{
		Com_Printf(S_COLOR_RED"Failed to load animation file set models/players/%s\n", legsModelName);
		return qfalse;
	}
#endif
	/*
	Ghoul2 Insert End
	*/
	return qtrue;
}

void CG_RegisterClientRenderInfo(clientInfo_t* ci, const renderInfo_t* ri)
{
	char headModelName[MAX_QPATH] = {};
	char torsoModelName[MAX_QPATH] = {};
	char legsModelName[MAX_QPATH] = {};
	char headSkinName[MAX_QPATH] = {};
	char torsoSkinName[MAX_QPATH] = {};
	char legsSkinName[MAX_QPATH] = {};

	if (!ri->legsModelName[0])
	{
		//Must have at LEAST a legs model
		return;
	}

	Q_strncpyz(legsModelName, ri->legsModelName, sizeof legsModelName);
	//Legs skin
	char* slash = strchr(legsModelName, '/');
	if (!slash)
	{
		// modelName didn not include a skin name
		Q_strncpyz(legsSkinName, "default", sizeof legsSkinName);
	}
	else
	{
		Q_strncpyz(legsSkinName, slash + 1, sizeof legsSkinName);
		// truncate modelName
		*slash = 0;
	}

	if (ri->torsoModelName[0])
	{
		Q_strncpyz(torsoModelName, ri->torsoModelName, sizeof torsoModelName);
		//Torso skin
		slash = strchr(torsoModelName, '/');
		if (!slash)
		{
			// modelName didn't include a skin name
			Q_strncpyz(torsoSkinName, "default", sizeof torsoSkinName);
		}
		else
		{
			Q_strncpyz(torsoSkinName, slash + 1, sizeof torsoSkinName);
			// truncate modelName
			*slash = 0;
		}
	}
	else
	{
		torsoModelName[0] = 0;
	}

	//Head
	if (ri->headModelName[0])
	{
		Q_strncpyz(headModelName, ri->headModelName, sizeof headModelName);
		//Head skin
		slash = strchr(headModelName, '/');
		if (!slash)
		{
			// modelName didn not include a skin name
			Q_strncpyz(headSkinName, "default", sizeof headSkinName);
		}
		else
		{
			Q_strncpyz(headSkinName, slash + 1, sizeof headSkinName);
			// truncate modelName
			*slash = 0;
		}
	}
	else
	{
		headModelName[0] = 0;
	}

	if (!CG_RegisterClientModelname(ci, headModelName, headSkinName, torsoModelName, torsoSkinName, legsModelName,
		legsSkinName))
	{
		if (!CG_RegisterClientModelname(ci, DEFAULT_HEADMODEL, "default", DEFAULT_TORSOMODEL, "default",
			DEFAULT_LEGSMODEL, "default"))
		{
			CG_Error("DEFAULT_MODELS failed to register");
		}
	}
}

//-------------------------------------
// CG_RegisterEffects
//
// Handles precaching all effect files
//	and any shader, model, or sound
//	files an effect may use.
//-------------------------------------
extern void CG_InitGlass();
extern void cgi_RE_WorldEffectCommand(const char* command);

extern cvar_t* g_delayedShutdown;

static void CG_RegisterEffects()
{
	char* effectName = nullptr;
	int i = 0, numFailed = 0;

	// Register external effects
	for (i = 1; i < MAX_FX; i++)
	{
		effectName = const_cast<char*>(CG_ConfigString(CS_EFFECTS + i));

		if (!effectName[0])
		{
			break;
		}

		if (!theFxScheduler.RegisterEffect(effectName))
		{
			//assert(0);
			numFailed++;
		}
	}

	// Start world effects
	for (i = 1; i < MAX_WORLD_FX; i++)
	{
		effectName = const_cast<char*>(CG_ConfigString(CS_WORLD_FX + i));

		if (!effectName[0])
		{
			break;
		}

		cgi_RE_WorldEffectCommand(effectName);
	}

	// Set up the glass effects mini-system.
	CG_InitGlass();

	cgs.effects.mHyperspaceStars = theFxScheduler.RegisterEffect("ships/hyperspace_stars");

	//footstep effects
	cgs.effects.footstepMud = theFxScheduler.RegisterEffect("materials/mud");
	cgs.effects.footstepSand = theFxScheduler.RegisterEffect("materials/sand");
	cgs.effects.footstepSnow = theFxScheduler.RegisterEffect("materials/snow");
	cgs.effects.footstepGravel = theFxScheduler.RegisterEffect("materials/gravel");
	//landing effects
	cgs.effects.landingMud = theFxScheduler.RegisterEffect("materials/mud_large");
	cgs.effects.landingSand = theFxScheduler.RegisterEffect("materials/sand_large");
	cgs.effects.landingDirt = theFxScheduler.RegisterEffect("materials/dirt_large");
	cgs.effects.landingSnow = theFxScheduler.RegisterEffect("materials/snow_large");
	cgs.effects.landingGravel = theFxScheduler.RegisterEffect("materials/gravel_large");
	cgs.effects.landingLava = theFxScheduler.RegisterEffect("materials/dirt_large");
	cgs.effects.mSaberFriction = theFxScheduler.RegisterEffect("saber/saber_friction");
	cgs.effects.mSaberLock = theFxScheduler.RegisterEffect("saber/saber_lock");
	//splashes
	if (gi.totalMapContents() & CONTENTS_WATER)
	{
		theFxScheduler.RegisterEffect("env/water_impact");
		theFxScheduler.RegisterEffect("misc/waterbreath");
		theFxScheduler.RegisterEffect("misc/waterbreathSith");
	}
	if (gi.totalMapContents() & CONTENTS_LAVA)
	{
		theFxScheduler.RegisterEffect("env/lava_splash");
	}
	if (gi.totalMapContents() & CONTENTS_SLIME)
	{
		theFxScheduler.RegisterEffect("env/acid_splash");
	}
	theFxScheduler.RegisterEffect("misc/breath");
	theFxScheduler.RegisterEffect("misc/breathSith");

	theFxScheduler.RegisterEffect("force/strike_flare");
}

/*
void CG_RegisterClientModels (int entityNum)

Only call if clientInfo->infoValid is not true

For players and NPCs to register their models
*/
void CG_RegisterClientModels(const int entityNum)
{
	if (entityNum < 0 || entityNum > ENTITYNUM_WORLD)
	{
		return;
	}

	const gentity_t* ent = &g_entities[entityNum];

	if (!ent->client)
	{
		return;
	}

	ent->client->clientInfo.infoValid = qtrue;

	if (ent->playerModel != -1 && ent->ghoul2.size())
	{
		return;
	}

	CG_RegisterClientRenderInfo(&ent->client->clientInfo, &ent->client->renderInfo);

	if (entityNum < MAX_CLIENTS)
	{
		memcpy(&cgs.clientinfo[entityNum], &ent->client->clientInfo, sizeof(clientInfo_t));
	}
}

//===================================================================================

forceTicPos_t forceTicPos[] =
{
	{ 11, 41, 20, 10, "gfx/hud/DataPadforce_tick1", NULL_HANDLE }, // Left Top
	{ 12, 45, 20, 10, "gfx/hud/DataPadforce_tick2", NULL_HANDLE },
	{ 14, 49, 20, 10, "gfx/hud/DataPadforce_tick3", NULL_HANDLE },
	{ 17, 52, 20, 10, "gfx/hud/DataPadforce_tick4", NULL_HANDLE },
	{ 22, 55, 10, 10, "gfx/hud/DataPadforce_tick5", NULL_HANDLE },
	{ 28, 57, 10, 20, "gfx/hud/DataPadforce_tick6", NULL_HANDLE },
	{ 34, 59, 10, 10, "gfx/hud/DataPadforce_tick7", NULL_HANDLE }, // Left bottom

	{ 46, 59, -10, 10, "gfx/hud/DataPadforce_tick7", NULL_HANDLE }, // Right bottom
	{ 52, 57, -10, 20, "gfx/hud/DataPadforce_tick6", NULL_HANDLE },
	{ 58, 55, -10, 10, "gfx/hud/DataPadforce_tick5", NULL_HANDLE },
	{ 63, 52, -20, 10, "gfx/hud/DataPadforce_tick4", NULL_HANDLE },
	{ 66, 49, -20, 10, "gfx/hud/DataPadforce_tick3", NULL_HANDLE },
	{ 68, 45, -20, 10, "gfx/hud/DataPadforce_tick2", NULL_HANDLE },
	{ 69, 41, -20, 10, "gfx/hud/DataPadforce_tick1", NULL_HANDLE }, // Right top
};

forceTicPos_t ammoTicPos[] =
{
	{ 12, 34, 10, 10, "gfx/hud/DataPadammo_tick7-l", NULL_HANDLE }, // Bottom
	{ 13, 28, 10, 10, "gfx/hud/DataPadammo_tick6-l", NULL_HANDLE },
	{ 15, 23, 10, 10, "gfx/hud/DataPadammo_tick5-l", NULL_HANDLE },
	{ 19, 19, 10, 10, "gfx/hud/DataPadammo_tick4-l", NULL_HANDLE },
	{ 23, 15, 10, 10, "gfx/hud/DataPadammo_tick3-l", NULL_HANDLE },
	{ 29, 12, 10, 10, "gfx/hud/DataPadammo_tick2-l", NULL_HANDLE },
	{ 34, 11, 10, 10, "gfx/hud/DataPadammo_tick1-l", NULL_HANDLE },

	{ 47, 11, -10, 10, "gfx/hud/DataPadammo_tick1-r", NULL_HANDLE },
	{ 52, 12, -10, 10, "gfx/hud/DataPadammo_tick2-r", NULL_HANDLE },
	{ 58, 15, -10, 10, "gfx/hud/DataPadammo_tick3-r", NULL_HANDLE },
	{ 62, 19, -10, 10, "gfx/hud/DataPadammo_tick4-r", NULL_HANDLE },
	{ 66, 23, -10, 10, "gfx/hud/DataPadammo_tick5-r", NULL_HANDLE },
	{ 68, 28, -10, 10, "gfx/hud/DataPadammo_tick6-r", NULL_HANDLE },
	{ 69, 34, -10, 10, "gfx/hud/DataPadammo_tick7-r", NULL_HANDLE },
};

forceTicPos_t JK2ammoTicPos[] =
{
	{ 12, 34, 10, 10, "gfx/hud/JK2ammo_tick7-l", NULL_HANDLE }, // Bottom
	{ 13, 28, 10, 10, "gfx/hud/JK2ammo_tick6-l", NULL_HANDLE },
	{ 15, 23, 10, 10, "gfx/hud/JK2ammo_tick5-l", NULL_HANDLE },
	{ 19, 19, 10, 10, "gfx/hud/JK2ammo_tick4-l", NULL_HANDLE },
	{ 23, 15, 10, 10, "gfx/hud/JK2ammo_tick3-l", NULL_HANDLE },
	{ 29, 12, 10, 10, "gfx/hud/JK2ammo_tick2-l", NULL_HANDLE },
	{ 34, 11, 10, 10, "gfx/hud/JK2ammo_tick1-l", NULL_HANDLE },

	{ 47, 11, -10, 10, "gfx/hud/JK2ammo_tick1-r", NULL_HANDLE },
	{ 52, 12, -10, 10, "gfx/hud/JK2ammo_tick2-r", NULL_HANDLE },
	{ 58, 15, -10, 10, "gfx/hud/JK2ammo_tick3-r", NULL_HANDLE },
	{ 62, 19, -10, 10, "gfx/hud/JK2ammo_tick4-r", NULL_HANDLE },
	{ 66, 23, -10, 10, "gfx/hud/JK2ammo_tick5-r", NULL_HANDLE },
	{ 68, 28, -10, 10, "gfx/hud/JK2ammo_tick6-r", NULL_HANDLE },
	{ 69, 34, -10, 10, "gfx/hud/JK2ammo_tick7-r", NULL_HANDLE },
};

HUDMenuItem_t forceTics[] =
{
	{ "rightHUD", "force_tic1SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "force_tic2SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "force_tic3SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "force_tic4SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
};

forceTicPos_t JK2forceTicPos[] =
{
	{ 11, 41, 20, 10, "gfx/hud/JK2force_tick1", NULL_HANDLE }, // Left Top
	{ 12, 45, 20, 10, "gfx/hud/JK2force_tick2", NULL_HANDLE },
	{ 14, 49, 20, 10, "gfx/hud/JK2force_tick3", NULL_HANDLE },
	{ 17, 52, 20, 10, "gfx/hud/JK2force_tick4", NULL_HANDLE },
	{ 22, 55, 10, 10, "gfx/hud/JK2force_tick5", NULL_HANDLE },
	{ 28, 57, 10, 20, "gfx/hud/JK2force_tick6", NULL_HANDLE },
	{ 34, 59, 10, 10, "gfx/hud/JK2force_tick7", NULL_HANDLE }, // Left bottom

	{ 46, 59, -10, 10, "gfx/hud/JK2force_tick7", NULL_HANDLE }, // Right bottom
	{ 52, 57, -10, 20, "gfx/hud/JK2force_tick6", NULL_HANDLE },
	{ 58, 55, -10, 10, "gfx/hud/JK2force_tick5", NULL_HANDLE },
	{ 63, 52, -20, 10, "gfx/hud/JK2force_tick4", NULL_HANDLE },
	{ 66, 49, -20, 10, "gfx/hud/JK2force_tick3", NULL_HANDLE },
	{ 68, 45, -20, 10, "gfx/hud/JK2force_tick2", NULL_HANDLE },
	{ 69, 41, -20, 10, "gfx/hud/JK2force_tick1", NULL_HANDLE }, // Right top
};

HUDMenuItem_t ammoTics[] =
{
	{ "rightHUD", "ammo_tic1SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "ammo_tic2SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "ammo_tic3SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "ammo_tic4SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
};

HUDMenuItem_t mishapTics[] =
{
	{ "rightHUD", "mishap_tic1", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "mishap_tic2", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "mishap_tic3", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "mishap_tic4", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
};

HUDMenuItem_t sabfatticS[] =
{
	{ "rightHUD", "sabfat_tic1", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic2", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic3", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic4", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic5", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic6", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic7", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic8", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic9", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic10", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic11", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic12", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic13", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic14", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "rightHUD", "sabfat_tic14", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
};

HUDMenuItem_t armorTics[] =
{
	{ "leftHUD", "armor_tic1SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "leftHUD", "armor_tic2SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE },
	{ "leftHUD", "armor_tic3SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE },
	{ "leftHUD", "armor_tic4SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE },
};

HUDMenuItem_t healthTics[] =
{
	{ "leftHUD", "health_tic1SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Top
	{ "leftHUD", "health_tic2SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, //
	{ "leftHUD", "health_tic3SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, //
	{ "leftHUD", "health_tic4SP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // Bottom
};

HUDMenuItem_t otherHUDBits[] =
{
	{ "lefthud", "healthamount", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_HEALTHAMOUNT
	{ "lefthud", "healthamountalt", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_HEALTHAMOUNTALT
	{ "lefthud", "armoramount", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_ARMORAMOUNT
	{ "lefthud", "blockpointamount", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_BLOCKAMOUNT
	{ "lefthud", "JK2blockpointamount", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_JK2BLOCKAMOUNT
	{ "righthud", "forceamount", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_FORCEAMOUNT
	{ "righthud", "JK2forceamount", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_JK2FORCEAMOUNT
	{ "righthud", "ammoamount", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_AMMOAMOUNT
	{ "righthud", "saberstyle_strongSP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SABERSTYLE_STRONG
	{ "righthud", "saberstyle_mediumSP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SABERSTYLE_MEDIUM
	{ "righthud", "saberstyle_fastSP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SABERSTYLE_FAST
	{ "righthud", "saberstyle_tavionSP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SABERSTYLE_TAVION
	{ "righthud", "saberstyle_desannSP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SABERSTYLE_DESANN
	{ "righthud", "saberstyle_staffSP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SABERSTYLE_STAFF
	{ "righthud", "saberstyle_dualSP", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SABERSTYLE_DUAL
	{ "righthud", "weapontype_sbd_blaster", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SBD_BLASTER
	{ "righthud", "weapontype_wrist", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_WRIST
	{ "righthud", "weapontype_stun_baton", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_STUN_BATON
	{ "righthud", "weapontype_briar_pistol", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_BRIAR_PISTOL
	{ "righthud", "weapontype_blaster_pistol", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE },
	// OHB_BLASTER_PISTOL
	{ "righthud", "weapontype_blaster", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_BLASTER
	{ "righthud", "weapontype_bowcaster", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_BOWCASTER
	{ "righthud", "weapontype_concussion", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_CONCUSSION
	{ "righthud", "weapontype_demp2", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_DEMP2
	{ "righthud", "weapontype_detpack", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_DETPACK
	{ "righthud", "weapontype_disruptor", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_DISRUPTOR
	{ "righthud", "weapontype_flachette", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_FLACHETTE
	{ "righthud", "weapontype_repeater", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_REPEATER
	{ "righthud", "weapontype_thermal", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_THERMAL
	{ "righthud", "weapontype_rocket", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_ROCKET
	{ "righthud", "weapontype_tripmine", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_TRIPMINE
	{ "righthud", "weapontype_melee", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_MELEE
	{ "righthud", "weapontype_droideka", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_DEKA
	{ "righthud", "weapontype_z6rotarycannon", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_Z6_ROTARY_CANNON
	{ "lefthud", "scanline", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SCANLINE_LEFT
	{ "righthud", "scanline", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_SCANLINE_RIGHT
	{ "lefthud", "frame", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_FRAME_LEFT
	{ "righthud", "frame", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_FRAME_RIGHT
	{ "righthud", "MBlockingMode", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_MBLOCKINGMODE
	{ "righthud", "BlockingMode", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_BLOCKINGMODE
	{ "righthud", "NotBlocking", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_NOTBLOCKING
	{ "righthud", "JK2MBlockingMode", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_JK2MBLOCKINGMODE
	{ "righthud", "JK2BlockingMode", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_JK2BLOCKINGMODE
	{ "righthud", "JK2NotBlocking", 0, 0, 0, 0,{ 0.0f, 0.0f, 0.0f, 0.0f }, NULL_HANDLE }, // OHB_JK2NOTBLOCKING
};

extern void CG_NPC_Precache(gentity_t* spawner);
qboolean NPCsPrecached = qfalse;
#else
			if (soundName[1] == '$')
			{
				//an NPC soundset
				CG_PrecacheNPCSounds(soundName);
			}
			continue; // custom sound
		}
		cgs.gameSounds[i] = trap->S_RegisterSound(soundName);
	}

	for (i = 1; i < MAX_FX; i++)
	{
		soundName = CG_ConfigString(CS_EFFECTS + i);
		if (!soundName[0])
		{
			// the server blanks old weather strings, so there can be effects after an empty slot
			cgs.gameEffects[i] = 0;
			continue;
		}

		if (soundName[0] == '*')
		{
			//it's a special global weather effect: CG_ApplyWeather sends them once the map is loaded
			cgs.gameEffects[i] = 0;
		}
		else
		{
			cgs.gameEffects[i] = trap->FX_RegisterEffect(soundName);
		}
	}

	// register all the server specified icons
	for (i = 1; i < MAX_ICONS; i++)
	{
		const char* iconName = CG_ConfigString(CS_ICONS + i);
		if (!iconName[0])
		{
			break;
		}

		cgs.gameIcons[i] = trap->R_RegisterShaderNoMip(iconName);
	}

	soundName = CG_ConfigString(CS_SIEGE_STATE);

	if (soundName[0])
	{
		CG_ParseSiegeState(soundName);
	}

	soundName = CG_ConfigString(CS_SIEGE_WINTEAM);

	if (soundName[0])
	{
		cg_siegeWinTeam = atoi(soundName);
	}

	if (cgs.gametype == GT_SIEGE || CG_SiegeMissionsTFFA()) // SJE (2026-10-16): also siege missions in Team FFA
	{
		CG_ParseSiegeObjectiveStatus(CG_ConfigString(CS_SIEGE_OBJECTIVES));
		cg_beatingSiegeTime = atoi(CG_ConfigString(CS_SIEGE_TIMEOVERRIDE));
		if (cg_beatingSiegeTime)
		{
			CG_SetSiegeTimerCvar(cg_beatingSiegeTime);
		}
	}

	cg.loadLCARSStage = 2;

	// FIXME: only needed with item
	cgs.media.deploySeeker = trap->S_RegisterSound("sound/chars/seeker/misc/hiss");
	cgs.media.medkitSound = trap->S_RegisterSound("sound/items/use_bacta.wav");
	cgs.media.medkitSound2 = trap->S_RegisterSound("sound/items/use_bacta2.wav");

	cgs.media.winnerSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM006");
	cgs.media.loserSound = trap->S_RegisterSound("sound/chars/protocol/misc/40MOM010");
}

//-------------------------------------
// CG_RegisterEffects
//
// Handles precaching all effect files
//	and any shader, model, or sound
//	files an effect may use.
//-------------------------------------
static void CG_RegisterEffects(void)
{
	/*
	const char	*effectName;
	int			i;

	for ( i = 1 ; i < MAX_FX ; i++ )
	{
		effectName = CG_ConfigString( CS_EFFECTS + i );

		if ( !effectName[0] )
		{
			break;
		}

		trap->FX_RegisterEffect( effectName );
	}
	*/
	//the above was redundant as it's being done in CG_RegisterSounds

	// Set up the glass effects mini-system.
	CG_InitGlass();

	//footstep effects
	cgs.effects.footstepMud = trap->FX_RegisterEffect("materials/mud");
	cgs.effects.footstepSand = trap->FX_RegisterEffect("materials/sand");
	cgs.effects.footstepSnow = trap->FX_RegisterEffect("materials/snow");
	cgs.effects.footstepGravel = trap->FX_RegisterEffect("materials/gravel");
	//landing effects
	cgs.effects.landingMud = trap->FX_RegisterEffect("materials/mud_large");
	cgs.effects.landingSand = trap->FX_RegisterEffect("materials/sand_large");
	cgs.effects.landingDirt = trap->FX_RegisterEffect("materials/dirt_large");
	cgs.effects.landingSnow = trap->FX_RegisterEffect("materials/snow_large");
	cgs.effects.landingGravel = trap->FX_RegisterEffect("materials/gravel_large");
	//splashes
	cgs.effects.waterSplash = trap->FX_RegisterEffect("env/water_impact");
	cgs.effects.lavaSplash = trap->FX_RegisterEffect("env/lava_splash");
	cgs.effects.acidSplash = trap->FX_RegisterEffect("env/acid_splash");
	cgs.effects.breath = trap->FX_RegisterEffect("misc/breath");
	cgs.effects.mapBreath = trap->FX_RegisterEffect("misc/breath");
	cgs.effects.mapWaterBreath = trap->FX_RegisterEffect("misc/waterbreath");
}

//===================================================================================

extern char* forceHolocronModels[];
int CG_HandleAppendedSkin(const char* modelName);
void CG_CacheG2AnimInfo(const char* modelName);
#endif

/*
=================
CG_IsWeaponUsablePlayer

These weapons are not really used by the player, so let's not preregister them.
Some weapons like the noghri stick can be used by the player
but those are in special circumstances.
=================
*/
static qboolean CG_IsWeaponUsablePlayer(const int weaponNum)
{
#ifdef SP_GAME
	if (weaponNum == WP_ATST_MAIN || weaponNum == WP_ATST_SIDE || weaponNum == WP_EMPLACED_GUN
		|| weaponNum == WP_BOT_LASER || weaponNum == WP_TURRET || weaponNum == WP_TIE_FIGHTER
		|| weaponNum == WP_RAPID_FIRE_CONC || weaponNum == WP_JAWA || weaponNum == WP_TUSKEN_RIFLE
		|| weaponNum == WP_TUSKEN_STAFF || weaponNum == WP_SCEPTER || weaponNum == WP_NOGHRI_STICK)
	{
		return qfalse;
	}

	return qtrue;
}

/*
=================
CG_PrepRefresh

Call before entering a new level, or after changing renderers
This function may execute for a couple of minutes with a slow disk.
=================
*/
void CG_CreateMiscEnts();
static void CG_CratesBeforeWorld(); // (the map's big crates of brushes, below)
static void CG_CratesAfterWorld();

static void CG_RegisterGraphics()
{
	int i = 0;
	char items[MAX_ITEMS + 1] = {};
	const char* sb_nums[11] = {
#else
	if (weaponNum == WP_EMPLACED_GUN || weaponNum == WP_TURRET)
	{
		return qfalse;
	}

	return qtrue;
}

/*
=================
CG_RegisterGraphics

This function may execute for a couple of minutes with a slow disk.
=================
*/
static void CG_RegisterGraphics(void)
{
	int i = 0;
	char items[MAX_ITEMS + 1] = { 0 };

	static char* sb_nums[11] = {
#endif
		"gfx/2d/numbers/zero",
		"gfx/2d/numbers/one",
		"gfx/2d/numbers/two",
		"gfx/2d/numbers/three",
		"gfx/2d/numbers/four",
		"gfx/2d/numbers/five",
		"gfx/2d/numbers/six",
		"gfx/2d/numbers/seven",
		"gfx/2d/numbers/eight",
		"gfx/2d/numbers/nine",
		"gfx/2d/numbers/minus",
	};

#ifdef SP_GAME
	const char* sb_t_nums[11] = {
#else
	static char* sb_t_nums[11] = {
#endif
		"gfx/2d/numbers/t_zero",
		"gfx/2d/numbers/t_one",
		"gfx/2d/numbers/t_two",
		"gfx/2d/numbers/t_three",
		"gfx/2d/numbers/t_four",
		"gfx/2d/numbers/t_five",
		"gfx/2d/numbers/t_six",
		"gfx/2d/numbers/t_seven",
		"gfx/2d/numbers/t_eight",
		"gfx/2d/numbers/t_nine",
		"gfx/2d/numbers/t_minus",
	};

#ifdef SP_GAME
	const char* sb_c_nums[11] = {
#else
	static char* sb_c_nums[11] = {
#endif
		"gfx/2d/numbers/c_zero",
		"gfx/2d/numbers/c_one",
		"gfx/2d/numbers/c_two",
		"gfx/2d/numbers/c_three",
		"gfx/2d/numbers/c_four",
		"gfx/2d/numbers/c_five",
		"gfx/2d/numbers/c_six",
		"gfx/2d/numbers/c_seven",
		"gfx/2d/numbers/c_eight",
		"gfx/2d/numbers/c_nine",
		"gfx/2d/numbers/t_minus", //?????
	};

#ifdef SP_GAME
	// Clean, then register...rinse...repeat...
	CG_LoadingString("effects");
	FX_Init();
	CG_RegisterEffects();
#endif

	// clear any references to old media
	memset(&cg.refdef, 0, sizeof cg.refdef);
	cgi_R_ClearScene();

#ifdef SP_GAME
	cg.loadLCARSStage = 3;
#endif
	CG_LoadingString(cgs.mapname);

	CG_CratesBeforeWorld(); // (the map's big crates of brushes: cg_mapcrates.c)
	cgi_R_LoadWorldMap(cgs.mapname);
	CG_CratesAfterWorld();

#ifdef SP_GAME
	cg.loadLCARSStage = 4;
	CG_LoadingString("game media shaders");
#else
	// precache status bar pics
	//	CG_LoadingString( "game media" );

	for (i = 0; i < 11; i++)
	{
		cgs.media.numberShaders[i] = trap->R_RegisterShader(sb_nums[i]);
	}

	cg.loadLCARSStage = 3;
#endif

	for (i = 0; i < 11; i++)
	{
		cgs.media.numberShaders[i] = cgi_R_RegisterShaderNoMip(sb_nums[i]);
		cgs.media.smallnumberShaders[i] = cgi_R_RegisterShaderNoMip(sb_t_nums[i]);
		cgs.media.chunkyNumberShaders[i] = cgi_R_RegisterShaderNoMip(sb_c_nums[i]);
	}

#ifndef SP_GAME
	trap->R_RegisterShaderNoMip("gfx/mp/pduel_icon_lone");
	trap->R_RegisterShaderNoMip("gfx/mp/pduel_icon_double");
	trap->R_RegisterShaderNoMip("gfx/effects/irid_shield");

	cgs.media.balloonShader = trap->R_RegisterShader("gfx/mp/chat_icon");
	cgs.media.vchatShader = trap->R_RegisterShader("gfx/mp/vchat_icon");

	cgs.media.deferShader = trap->R_RegisterShaderNoMip("gfx/2d/defer.tga");
#endif

	cgs.media.radarShader = cgi_R_RegisterShaderNoMip("gfx/menus/radar/radar.png");
#ifdef SP_GAME
	cgs.media.radarScanShader = cgi_R_RegisterShader("gfx/hud/Radarscanline");
#else
	cgs.media.radarScanShader = trap->R_RegisterShaderNoMip("gfx/hud/Radarscanline");
#endif

	cgs.media.siegeItemShader = cgi_R_RegisterShaderNoMip("gfx/menus/radar/goalitem");
#ifdef SP_GAME
	cgs.media.mAutomapPlayerIcon = cgi_R_RegisterShaderNoMip("gfx/menus/radar/arrow_w");
	cgs.media.mAutomapRocketIcon = cgi_R_RegisterShaderNoMip("gfx/menus/radar/rocket");

	// FIXME: conditionally do this??  Something must be wrong with inventory item caching..?
	cgi_R_RegisterModel("models/items/remote.md3");
	cgi_R_RegisterModel("models/map_objects/mp/shield.md3");

	cgs.media.explosionModel = cgi_R_RegisterModel("models/weaphits/explosion.md3");
	cgs.media.surfaceExplosionShader = cgi_R_RegisterShader("surfaceExplosion");

	cgs.media.halfShieldModel = cgi_R_RegisterModel("models/weaphits/testboom.md3");
	cgs.media.halfShieldShader = cgi_R_RegisterModel("halfShieldShell");

	cgs.media.solidWhiteShader = cgi_R_RegisterShader("gfx/effects/solidWhite");
	cgs.media.refractShader = cgi_R_RegisterShader("effects/refraction");

	//on players
	cgs.media.personalShieldShader = cgi_R_RegisterShader("gfx/misc/personalshield");
	cgs.media.cloakedShader = cgi_R_RegisterShader("gfx/effects/cloakedShader");
	cgi_R_RegisterShader("gfx/misc/ion_shield");
#else
	cgs.media.mAutomapPlayerIcon = trap->R_RegisterShader("gfx/menus/radar/arrow_w");
	cgs.media.mAutomapRocketIcon = trap->R_RegisterShader("gfx/menus/radar/rocket");

	cgs.media.wireframeAutomapFrame_left = trap->R_RegisterShader("gfx/mp_automap/mpauto_frame_left");
	cgs.media.wireframeAutomapFrame_right = trap->R_RegisterShader("gfx/mp_automap/mpauto_frame_right");
	cgs.media.wireframeAutomapFrame_top = trap->R_RegisterShader("gfx/mp_automap/mpauto_frame_top");
	cgs.media.wireframeAutomapFrame_bottom = trap->R_RegisterShader("gfx/mp_automap/mpauto_frame_bottom");

	cgs.media.lagometerShader = trap->R_RegisterShaderNoMip("gfx/2d/lag");
	cgs.media.connectionShader = trap->R_RegisterShaderNoMip("gfx/2d/net");

	trap->FX_InitSystem(&cg.refdef);
	CG_RegisterEffects();
#endif

	cgs.media.boltShader = cgi_R_RegisterShader("gfx/misc/blueLine");

#ifdef SP_GAME
	cgs.media.disruptorShader = cgi_R_RegisterShader("gfx/effects/burn");

	cgs.media.medalImpressive = cgi_R_RegisterShader("medal_impressive");
	cgs.media.medalExcellent = cgi_R_RegisterShader("medal_excellent");
	cgs.media.medalGauntlet = cgi_R_RegisterShader("medal_gauntlet");
	cgs.media.medalDefend = cgi_R_RegisterShader("medal_defend");
	cgs.media.medalAssist = cgi_R_RegisterShader("medal_assist");
	cgs.media.medalCapture = cgi_R_RegisterShader("medal_capture");

	cgs.media.balloonShader = cgi_R_RegisterShader("gfx/mp/chat_icon");

	cgs.media.meditateShader = cgi_R_RegisterShader("powerups/enlightenmentshell");
#else
	cgs.effects.turretShotEffect = trap->FX_RegisterEffect("turret/shot");
	cgs.effects.mEmplacedDeadSmoke = trap->FX_RegisterEffect("emplaced/dead_smoke.efx");
	cgs.effects.mEmplacedExplode = trap->FX_RegisterEffect("emplaced/explode.efx");
	cgs.effects.mTurretExplode = trap->FX_RegisterEffect("turret/explode.efx");
	cgs.effects.mSparkExplosion = trap->FX_RegisterEffect("sparks/spark_explosion.efx");
	cgs.effects.mTripmineExplosion = trap->FX_RegisterEffect("tripMine/explosion.efx");
	cgs.effects.mDetpackExplosion = trap->FX_RegisterEffect("detpack/explosion.efx");
	cgs.effects.mFlechetteAltBlow = trap->FX_RegisterEffect("flechette/alt_blow.efx");
	cgs.effects.mStunBatonFleshImpact = trap->FX_RegisterEffect("stunBaton/flesh_impact.efx");
	cgs.effects.mAltDetonate = trap->FX_RegisterEffect("demp2/altDetonate.efx");
	cgs.effects.mSparksExplodeNoSound = trap->FX_RegisterEffect("sparks/spark_exp_nosnd");
	cgs.effects.mTripMineLaser = trap->FX_RegisterEffect("tripMine/laser.efx");
	cgs.effects.mEmplacedMuzzleFlash = trap->FX_RegisterEffect("effects/emplaced/muzzle_flash");
	cgs.effects.mConcussionAltRing = trap->FX_RegisterEffect("concussion/alt_ring");

	cgs.effects.mHyperspaceStars = trap->FX_RegisterEffect("ships/hyperspace_stars");
	cgs.effects.mBlackSmoke = trap->FX_RegisterEffect("volumetric/black_smoke");
	cgs.effects.mShipDestDestroyed = trap->FX_RegisterEffect("effects/ships/dest_destroyed.efx");
	cgs.effects.mShipDestBurning = trap->FX_RegisterEffect("effects/ships/dest_burning.efx");
	cgs.effects.mBobaJet = trap->FX_RegisterEffect("effects/boba/jet.efx");
	cgs.effects.mBlueJet = trap->FX_RegisterEffect("effects/rockettrooper/flamenew.efx");

	cgs.effects.itemCone = trap->FX_RegisterEffect("mp/itemcone.efx");
	cgs.effects.mTurretMuzzleFlash = trap->FX_RegisterEffect("effects/turret/muzzle_flash.efx");

	cgs.effects.mSparks = trap->FX_RegisterEffect("sparks/spark_nosnd.efx"); //sparks/spark.efx
	cgs.effects.mboil = trap->FX_RegisterEffect("saber/boil.efx");
	cgs.effects.mSaberRainFizz = trap->FX_RegisterEffect("saber/fizz.efx");
	cgs.effects.mSaberCut = trap->FX_RegisterEffect("saber/saber_cut.efx");
	cgs.effects.mDroidCut = trap->FX_RegisterEffect("saber/saber_cut_droid.efx");
	cgs.effects.mDroidtouch = trap->FX_RegisterEffect("saber/saber_touch_droid.efx");
	cgs.effects.mSaberBlock = trap->FX_RegisterEffect("saber/saber_block.efx");
	cgs.effects.mSaberprfectBlock = trap->FX_RegisterEffect("saber/saber_goodparry.efx");
	cgs.effects.mSaberBodyHit = trap->FX_RegisterEffect("saber/saber_bodyhit.efx");
	cgs.effects.mSaberlimb_Bolton = trap->FX_RegisterEffect("saber/limb_bolton.efx");

	cgs.effects.mSaberBloodSparks = trap->FX_RegisterEffect("sparks/blood_sparks.efx");
	cgs.effects.mSaberBloodSparksSmall = trap->FX_RegisterEffect("saber/blood_sparks_25_mp.efx");
	cgs.effects.mSaberBloodSparksMid = trap->FX_RegisterEffect("saber/blood_sparks_50_mp.efx");
	cgs.effects.mSaberBloodSparks2 = trap->FX_RegisterEffect("sparks/blood_sparks2");

	cgs.effects.mSpawn = trap->FX_RegisterEffect("mp/spawn.efx");
	cgs.effects.mJediSpawn = trap->FX_RegisterEffect("mp/jedispawn.efx");
	cgs.effects.mBlasterDeflect = trap->FX_RegisterEffect("blaster/deflect.efx");
	cgs.effects.mBlasterDeflectpassthrough = trap->FX_RegisterEffect("blaster/deflect_passthrough.efx");
	if (!cgs.effects.mBlasterDeflectpassthrough)
	{
		// (2026-12-23) no pak has this effect: every other bolt a saber turned away went without sparks, SP always shows them
		cgs.effects.mBlasterDeflectpassthrough = trap->FX_RegisterEffect("blaster/deflect.efx");
	}
	cgs.effects.mBlasterSmoke = trap->FX_RegisterEffect("blaster/smoke_bolton");
	cgs.effects.mForceConfustionOld = trap->FX_RegisterEffect("force/confusion_old.efx");
	cgs.effects.mSaberFriction = trap->FX_RegisterEffect("saber/saber_friction.efx");
	cgs.effects.mSaberLock = trap->FX_RegisterEffect("saber/saber_lock.efx");

	cgs.effects.forceLightning = trap->FX_RegisterEffect("effects/force/lightning.efx");
	cgs.effects.forceLightningWide = trap->FX_RegisterEffect("effects/force/lightningwide.efx");
	cgs.effects.forceDrain = trap->FX_RegisterEffect("effects/mp/drain.efx");
	cgs.effects.forceDrainWide = trap->FX_RegisterEffect("effects/mp/drainwide.efx");
	cgs.effects.forceDrained = trap->FX_RegisterEffect("effects/mp/drainhit.efx");

	cgs.effects.forceInvincibility = trap->FX_RegisterEffect("force/invin.efx");

	cgs.effects.Bobaflamethrower = trap->FX_RegisterEffect("effects/boba/fthrw.efx");
	cgs.effects.flamethrower = trap->FX_RegisterEffect("effects/flamethrower/flamethrower_mp.efx");
	cgs.effects.flame_impact = trap->FX_RegisterEffect("effects/flamethrower/flame_impact.efx");

	cgs.effects.redlightningwide = trap->FX_RegisterEffect("force/redlightningwide");
	cgs.effects.redlightning = trap->FX_RegisterEffect("force/redlightning");
	cgs.effects.greenlightningwide = trap->FX_RegisterEffect("force/greenlightningwide");
	cgs.effects.greenlightning = trap->FX_RegisterEffect("force/greenlightning");
	cgs.effects.purplelightningwide = trap->FX_RegisterEffect("force/purplelightningwide");
	cgs.effects.purplelightning = trap->FX_RegisterEffect("force/purplelightning");

	cgs.effects.yellowlightningwide = trap->FX_RegisterEffect("force/yellowlightningwide");
	cgs.effects.yellowlightning = trap->FX_RegisterEffect("force/yellowlightning");

	cgs.effects.mDisruptorDeathSmoke = trap->FX_RegisterEffect("disruptor/death_smoke");

	for (i = 0; i < NUM_CROSSHAIRS; i++)
	{
		cgs.media.crosshairShader[i] = trap->R_RegisterShaderNoMip(va("gfx/2d/crosshair%c", 'a' + i));
	}
	// the force hint round the crosshair (a mover that can be pushed / pulled, CG_DrawCrosshair) - it was never
	// registered in MP: handle 0, the renderer's default image, an empty grey box with a white frame (2026-12-12)
	cgs.media.forceCoronaShader = trap->R_RegisterShaderNoMip("gfx/hud/force_swirl");

	cg.loadLCARSStage = 4;

	cgs.media.backTileShader = trap->R_RegisterShader("gfx/2d/backtile");

	cgs.effects.saberSlamEffect = trap->FX_RegisterEffect("saber/sabersmash.efx");

	cgs.media.itemRespawningPlaceholder = trap->R_RegisterShader("powerups/placeholder");
	cgs.media.itemRespawningRezOut = trap->R_RegisterShader("powerups/rezout");

	cgs.media.playerShieldDamage = trap->R_RegisterShader("gfx/misc/personalshield");
	cgs.media.protectShader = trap->R_RegisterShader("gfx/misc/forceprotect");
	cgs.media.forceSightBubble = trap->R_RegisterShader("gfx/misc/sightbubble");
	cgs.media.forceShell = trap->R_RegisterShader("powerups/forceshell");
	cgs.media.sightShell = trap->R_RegisterShader("powerups/sightshell");

	cgs.media.itemHoloModel = trap->R_RegisterModel("models/map_objects/mp/holo.md3");

	//
	// Register holocron models.
	// Reason:
	// - GT_HOLOCRON requires them (vanilla behavior)
	// - Admin can spawn holocrons in any gametype
	// - Registration is cheap and renderer‑safe
	// - Prevents missing-model bugs outside GT_HOLOCRON
	//
	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (forceHolocronModels[i] != NULL &&
			forceHolocronModels[i][0] != '\0')
		{
			trap->R_RegisterModel(forceHolocronModels[i]);
		}
	}

	if (cgs.gametype == GT_CTF || cgs.gametype == GT_CTY || com_buildScript.integer)
	{
		if (com_buildScript.integer)
		{
			trap->R_RegisterModel("models/flags/r_flag.md3");
			trap->R_RegisterModel("models/flags/b_flag.md3");
			trap->R_RegisterModel("models/flags/r_flag_ysal.md3");
			trap->R_RegisterModel("models/flags/b_flag_ysal.md3");
		}

		if (cgs.gametype == GT_CTF)
		{
			cgs.media.redFlagModel = trap->R_RegisterModel("models/flags/r_flag.md3");
			cgs.media.blueFlagModel = trap->R_RegisterModel("models/flags/b_flag.md3");
		}
		else if (cgs.gametype == GT_CTY)
		{
			cgs.media.redFlagModel = trap->R_RegisterModel("models/flags/r_flag_ysal.md3");
			cgs.media.blueFlagModel = trap->R_RegisterModel("models/flags/b_flag_ysal.md3");
		}

		trap->R_RegisterShaderNoMip("gfx/hud/mpi_rflag_x");
		trap->R_RegisterShaderNoMip("gfx/hud/mpi_bflag_x");

		trap->R_RegisterShaderNoMip("gfx/hud/mpi_rflag_ys");
		trap->R_RegisterShaderNoMip("gfx/hud/mpi_bflag_ys");

		trap->R_RegisterShaderNoMip("gfx/hud/mpi_rflag");
		trap->R_RegisterShaderNoMip("gfx/hud/mpi_bflag");

		trap->R_RegisterShaderNoMip("gfx/2d/net.tga");

		trap->R_RegisterShaderNoMip("gfx/2d/jsense");
		trap->R_RegisterShaderNoMip("gfx/2d/dmgsense");
		trap->R_RegisterShaderNoMip("gfx/2d/cloaksense");
		trap->R_RegisterShaderNoMip("gfx/2d/firesense");
		trap->R_RegisterShaderNoMip("gfx/2d/stasissense");
		trap->R_RegisterShaderNoMip("gfx/2d/droid_view");
	}

	if (cgs.gametype >= GT_TEAM || com_buildScript.integer)
	{
		cgs.media.teamRedShader = trap->R_RegisterShader("sprites/team_red");
		cgs.media.teamBlueShader = trap->R_RegisterShader("sprites/team_blue");
		//cgs.media.redQuadShader = trap->R_RegisterShader("powerups/blueflag" );
		cgs.media.teamStatusBar = trap->R_RegisterShader("gfx/2d/colorbar.tga");
	}
	else if (cgs.gametype == GT_JEDIMASTER)
	{
		cgs.media.teamRedShader = trap->R_RegisterShader("sprites/team_red");
	}

	if (cgs.gametype == GT_POWERDUEL || com_buildScript.integer)
	{
		cgs.media.powerDuelAllyShader = trap->R_RegisterShader("gfx/mp/pduel_icon_double");
		//trap->R_RegisterShader("gfx/mp/pduel_gameicon_ally");
	}

	cgs.media.heartShader = trap->R_RegisterShaderNoMip("ui/assets/statusbar/selectedhealth.tga");
#endif

	cgs.media.ysaliredShader = cgi_R_RegisterShader("powerups/ysaliredshell");
	cgs.media.ysaliblueShader = cgi_R_RegisterShader("powerups/ysaliblueshell");
	cgs.media.ysalimariShader = cgi_R_RegisterShader("powerups/ysalimarishell");
	cgs.media.boonShader = cgi_R_RegisterShader("powerups/boonshell");
	cgs.media.endarkenmentShader = cgi_R_RegisterShader("powerups/endarkenmentshell");
	cgs.media.enlightenmentShader = cgi_R_RegisterShader("powerups/enlightenmentshell");
	cgs.media.invulnerabilityShader = cgi_R_RegisterShader("powerups/invulnerabilityshell");
	cgs.media.galakShader = cgi_R_RegisterShader("gfx/effects/irid_shield");

#ifdef SP_GAME
	cgs.media.barriershader = cgi_R_RegisterShader("gfx/effects/barrier_shield");

	// FIXME: do these conditionally
	cgi_R_RegisterShader("gfx/2d/workingCamera");
	cgi_R_RegisterShader("gfx/2d/brokenCamera");
	cgi_R_RegisterShader("gfx/effects/irid_shield");
	// for galak, but he doesn't have his own weapon so I can't register the shader there.
	cgi_R_RegisterShader("gfx/effects/barrier_shield");

	cgi_R_RegisterShader("gfx/effects/yellowflash");
	cgi_R_RegisterShader("gfx/effects/yellowline");

	//interface
	for (i = 0; i < NUM_CROSSHAIRS; i++)
	{
		cgs.media.crosshairShader[i] = cgi_R_RegisterShaderNoMip(va("gfx/2d/crosshair%c", 'a' + i));
	}
	cgs.media.backTileShader = cgi_R_RegisterShader("gfx/2d/backtile");
	//cgs.media.noammoShader = cgi_R_RegisterShaderNoMip("gfx/hud/noammo");
	cgs.media.weaponIconBackground = cgi_R_RegisterShaderNoMip("gfx/hud/background");
	cgs.media.weaponProngsOn = cgi_R_RegisterShaderNoMip("gfx/hud/prong_on_w");
	cgs.media.weaponProngsOff = cgi_R_RegisterShaderNoMip("gfx/hud/prong_off");
	cgs.media.forceProngsOn = cgi_R_RegisterShaderNoMip("gfx/hud/prong_on_f");
	cgs.media.forceIconBackground = cgi_R_RegisterShaderNoMip("gfx/hud/background_f");
	cgs.media.inventoryIconBackground = cgi_R_RegisterShaderNoMip("gfx/hud/background_i");
	cgs.media.inventoryProngsOn = cgi_R_RegisterShaderNoMip("gfx/hud/prong_on_i");
	cgs.media.dataPadFrame = cgi_R_RegisterShaderNoMip("gfx/hud/datapad2");
	//cgs.media.dataPadFrame			= cgi_R_RegisterShaderNoMip( "gfx/menus/datapad");
	//cgs.media.hitmarkerGraphic = cgi_R_RegisterShaderNoMip("gfx/2d/crosshair_hitmarker.tga");

	//gore decal shaders -rww
	cgs.media.bdecal_bodyburn1 = cgi_R_RegisterShader("gfx/damage/bodyburnmark1");
	cgs.media.bdecal_burnmark1 = cgi_R_RegisterShader("gfx/damage/burnmark1");
	// force lightning burn marks (JKG burn line images, shaders/zz_lightningburn.shader; 2026-11-04)
	cgs.media.lightningBurnShader = cgi_R_RegisterShader("gfx/burnmarks/lightningburn");
	cgs.media.lightningBurnAshShader = cgi_R_RegisterShader("gfx/burnmarks/lightningburn_ash");
	cgs.media.lightningBurnGlowShader = cgi_R_RegisterShader("gfx/burnmarks/lightningburn_glow");
	cgs.media.lightningBurnBodyShader = cgi_R_RegisterShader("gfx/burnmarks/lightningburn_body");
	cgs.media.bdecal_saberglowmark = cgi_R_RegisterShader("gfx/damage/saberglowmark");
	cgs.media.bdecal_saberglow = cgi_R_RegisterShader("gfx/effects/saberDamageGlow");
	cgs.media.saberSliceCapShader = cgi_R_RegisterShader("gfx/effects/saberslice_cap");

	cg.loadLCARSStage = 5;
	CG_LoadingString("game media models");
#else
	//#ifdef JK2AWARDS
	cgs.media.medalImpressive = trap->R_RegisterShaderNoMip("medal_impressive");
	cgs.media.medalExcellent = trap->R_RegisterShaderNoMip("medal_excellent");
	cgs.media.medalGauntlet = trap->R_RegisterShaderNoMip("medal_gauntlet");
	cgs.media.medalDefend = trap->R_RegisterShaderNoMip("medal_defend");
	cgs.media.medalAssist = trap->R_RegisterShaderNoMip("medal_assist");
	cgs.media.medalCapture = trap->R_RegisterShaderNoMip("medal_capture");
	//#endif

	// Binocular interface
	cgs.media.binocularCircle = trap->R_RegisterShader("gfx/2d/binCircle");
	cgs.media.binocularMask = trap->R_RegisterShader("gfx/2d/binMask");
	cgs.media.binocularArrow = trap->R_RegisterShader("gfx/2d/binSideArrow");
	cgs.media.binocularTri = trap->R_RegisterShader("gfx/2d/binTopTri");
	cgs.media.binocularStatic = trap->R_RegisterShader("gfx/2d/binocularWindow");
	cgs.media.binocularOverlay = trap->R_RegisterShader("gfx/2d/binocularNumOverlay");
	cgs.media.useableHint = trap->R_RegisterShader("gfx/hud/useableHint");
	cgs.media.npcBarBack = trap->R_RegisterShaderNoMip("gfx/2d/npcbar_back");
	cgs.media.npcBarFill = trap->R_RegisterShaderNoMip("gfx/2d/npcbar_fill");
	cgs.media.npcBarFrame = trap->R_RegisterShaderNoMip("gfx/2d/npcbar_frame");

	cg.loadLCARSStage = 5;
#endif

	// Chunk models
	//FIXME: jfm:? bother to conditionally load these if an ent has this material type?
	for (i = 0; i < NUM_CHUNK_MODELS; i++)
	{
		cgs.media.chunkModels[CHUNK_METAL2][i] =
			cgi_R_RegisterModel(va("models/chunks/metal/metal1_%i.md3", i + 1));
		//_ /switched\ _
		cgs.media.chunkModels[CHUNK_METAL1][i] =
			cgi_R_RegisterModel(va("models/chunks/metal/metal2_%i.md3", i + 1));
		//  \switched/
		cgs.media.chunkModels[CHUNK_ROCK1][i] = cgi_R_RegisterModel(va("models/chunks/rock/rock1_%i.md3", i + 1));
		cgs.media.chunkModels[CHUNK_ROCK2][i] = cgi_R_RegisterModel(va("models/chunks/rock/rock2_%i.md3", i + 1));
		cgs.media.chunkModels[CHUNK_ROCK3][i] = cgi_R_RegisterModel(va("models/chunks/rock/rock3_%i.md3", i + 1));
		cgs.media.chunkModels[CHUNK_CRATE1][i] =
			cgi_R_RegisterModel(va("models/chunks/crate/crate1_%i.md3", i + 1));
		cgs.media.chunkModels[CHUNK_CRATE2][i] =
			cgi_R_RegisterModel(va("models/chunks/crate/crate2_%i.md3", i + 1));
		cgs.media.chunkModels[CHUNK_WHITE_METAL][i] = cgi_R_RegisterModel(
			va("models/chunks/metal/wmetal1_%i.md3", i + 1));
	}

	cgs.media.hitmarkerSound = cgi_S_RegisterSound("sound/player/hitmarker");
	cgs.media.chunkSound = cgi_S_RegisterSound("sound/weapons/explosions/glasslcar");
	cgs.media.grateSound = cgi_S_RegisterSound("sound/effects/grate_destroy");
	cgs.media.rockBreakSound = cgi_S_RegisterSound("sound/effects/wall_smash");
	cgs.media.rockBounceSound[0] = cgi_S_RegisterSound("sound/effects/stone_bounce");
	cgs.media.rockBounceSound[1] = cgi_S_RegisterSound("sound/effects/stone_bounce2");
	cgs.media.metalBounceSound[0] = cgi_S_RegisterSound("sound/effects/metal_bounce");
	cgs.media.metalBounceSound[1] = cgi_S_RegisterSound("sound/effects/metal_bounce2");
	cgs.media.glassChunkSound = cgi_S_RegisterSound("sound/weapons/explosions/glassbreak1");
	cgs.media.crateBreakSound[0] = cgi_S_RegisterSound("sound/weapons/explosions/crateBust1");
	cgs.media.crateBreakSound[1] = cgi_S_RegisterSound("sound/weapons/explosions/crateBust2");

#ifdef SP_GAME
	cgs.media.weaponbox = cgi_R_RegisterShaderNoMip("gfx/interface/weapon_box");

	//Models & Shaders
	cgs.media.damageBlendBlobShader = cgi_R_RegisterShader("gfx/misc/borgeyeflare");

	cgs.media.HUDblockpoint1 = cgi_R_RegisterShaderNoMip("gfx/hud/blockpoint1");
	cgs.media.HUDblockpoint2 = cgi_R_RegisterShaderNoMip("gfx/hud/blockpoint2");

	cgs.media.HUDblockpointMB1 = cgi_R_RegisterShaderNoMip("gfx/hud/blockpointMB1");
	cgs.media.HUDblockpointMB2 = cgi_R_RegisterShaderNoMip("gfx/hud/blockpointMB2");

	// Datapad stuff from JKO
	cgs.media.HUDRightFrame = cgi_R_RegisterShaderNoMip("gfx/hud/hudrightframe");
	cgs.media.HUDInnerRight = cgi_R_RegisterShaderNoMip("gfx/hud/hudright_innerframe");
	cgs.media.HUDLeftFrame = cgi_R_RegisterShaderNoMip("gfx/hud/hudleftframe");
	cgs.media.HUDInnerLeft = cgi_R_RegisterShaderNoMip("gfx/hud/hudleft_innerframe");
	cgs.media.HUDHealth = cgi_R_RegisterShaderNoMip("gfx/hud/Datapadhealth");
	cgs.media.HUDHealthTic = cgi_R_RegisterShaderNoMip("gfx/hud/DataPadhealth_tic");
	cgs.media.HUDArmor1 = cgi_R_RegisterShaderNoMip("gfx/hud/Datapadarmor1");
	cgs.media.HUDArmor2 = cgi_R_RegisterShaderNoMip("gfx/hud/Datapadarmor2");
	cgs.media.HUDSaberStyleFast = cgi_R_RegisterShader("gfx/hud/DataPadsaber_stylesfast");
	cgs.media.HUDSaberStyleMed = cgi_R_RegisterShader("gfx/hud/DataPadsaber_stylesmed");
	cgs.media.HUDSaberStyleStrong = cgi_R_RegisterShader("gfx/hud/DataPadsaber_stylesstrong");
	cgs.media.HUDSaberStyleDesann = cgi_R_RegisterShader("gfx/hud/DataPadsaber_stylesDesann");
	cgs.media.HUDSaberStyleTavion = cgi_R_RegisterShader("gfx/hud/DataPadsaber_styletavion");
	cgs.media.HUDSaberStyleStaff = cgi_R_RegisterShader("gfx/hud/DataPadsaber_stylesStaff");
	cgs.media.HUDSaberStyleDuels = cgi_R_RegisterShader("gfx/hud/DataPadsaber_stylesDuels");

	//JK2 HUD ONLY

	cgs.media.JK2HUDArmor1 = cgi_R_RegisterShaderNoMip("gfx/hud/JK2armor1");
	cgs.media.JK2HUDArmor2 = cgi_R_RegisterShaderNoMip("gfx/hud/JK2armor2");

	cgs.media.JK2HUDHealth = cgi_R_RegisterShaderNoMip("gfx/hud/JK2health");
	cgs.media.JK2HUDHealthTic = cgi_R_RegisterShaderNoMip("gfx/hud/JK2health_tic");
	cgs.media.JK2HUDInnerLeft = cgi_R_RegisterShaderNoMip("gfx/hud/JK2hudleft_innerframe");
	cgs.media.JK2HUDLeftFrame = cgi_R_RegisterShaderNoMip("gfx/hud/JK2static_test");

	cgs.media.JK2HUDSaberStyleFast = cgi_R_RegisterShader("gfx/hud/JK2saber_stylesFast");
	cgs.media.JK2HUDSaberStyleMed = cgi_R_RegisterShader("gfx/hud/JK2saber_stylesMed");
	cgs.media.JK2HUDSaberStyleStrong = cgi_R_RegisterShader("gfx/hud/JK2saber_stylesStrong");
	cgs.media.JK2HUDSaberStyleDesann = cgi_R_RegisterShader("gfx/hud/JK2saber_stylesDesann");
	cgs.media.JK2HUDSaberStyleTavion = cgi_R_RegisterShader("gfx/hud/JK2saber_stylesTavion");
	cgs.media.JK2HUDSaberStyleStaff = cgi_R_RegisterShader("gfx/hud/JK2saber_stylesStaff");
	cgs.media.JK2HUDSaberStyleDuels = cgi_R_RegisterShader("gfx/hud/JK2saber_stylesDuals");

	cgs.media.JK2HUDRightFrame = cgi_R_RegisterShaderNoMip("gfx/hud/JK2hudrightframe");
	cgs.media.JK2HUDInnerRight = cgi_R_RegisterShaderNoMip("gfx/hud/JK2hudright_innerframe");

	for (i = 0; i < MAX_DATAPADTICS; i++)
	{
		forceTicPos[i].tic = cgi_R_RegisterShaderNoMip(forceTicPos[i].file);
		ammoTicPos[i].tic = cgi_R_RegisterShaderNoMip(ammoTicPos[i].file);
		JK2forceTicPos[i].tic = cgi_R_RegisterShaderNoMip(JK2forceTicPos[i].file);
		JK2ammoTicPos[i].tic = cgi_R_RegisterShaderNoMip(JK2ammoTicPos[i].file);
	}

	cg.loadLCARSStage = 6;

	cgs.media.messageLitOn = cgi_R_RegisterShaderNoMip("gfx/hud/message_on");
	cgs.media.messageLitOff = cgi_R_RegisterShaderNoMip("gfx/hud/message_off");
	cgs.media.messageObjCircle = cgi_R_RegisterShaderNoMip("gfx/hud/objective_circle");

	cgs.media.DPForcePowerOverlay = cgi_R_RegisterShader("gfx/hud/force_swirl");

	//NOTE: we should only cache this if there is a vehicle or emplaced gun somewhere on the map
	cgs.media.emplacedHealthBarShader = cgi_R_RegisterShaderNoMip("gfx/hud/health_frame");

	// battery charge shader when using a gonk
	cgs.media.batteryChargeShader = cgi_R_RegisterShader("gfx/2d/battery");
	cgi_R_RegisterShader("gfx/2d/droid_view");
	cgs.media.useableHint = cgi_R_RegisterShader("gfx/hud/useableHint");
	cgs.media.npcBarBack = cgi_R_RegisterShaderNoMip("gfx/2d/npcbar_back");
	cgs.media.npcBarFill = cgi_R_RegisterShaderNoMip("gfx/2d/npcbar_fill");
	cgs.media.npcBarFrame = cgi_R_RegisterShaderNoMip("gfx/2d/npcbar_frame");

	cgs.media.hackerIconShader = cgi_R_RegisterShader("gfx/mp/c_icon_tech");

	// Load up other HUD bits
	for (i = 0; i < OHB_MAX; i++)
	{
		cgi_UI_GetMenuItemInfo(
			otherHUDBits[i].menuName,
			otherHUDBits[i].itemName,
			&otherHUDBits[i].xPos,
			&otherHUDBits[i].yPos,
			&otherHUDBits[i].width,
			&otherHUDBits[i].height,
			otherHUDBits[i].color,
			&otherHUDBits[i].background);
	}

	// Get all the info for each HUD piece
	for (i = 0; i < MAX_HUD_TICS; i++)
	{
		cgi_UI_GetMenuItemInfo(
			healthTics[i].menuName,
			healthTics[i].itemName,
			&healthTics[i].xPos,
			&healthTics[i].yPos,
			&healthTics[i].width,
			&healthTics[i].height,
			healthTics[i].color,
			&healthTics[i].background);

		cgi_UI_GetMenuItemInfo(
			armorTics[i].menuName,
			armorTics[i].itemName,
			&armorTics[i].xPos,
			&armorTics[i].yPos,
			&armorTics[i].width,
			&armorTics[i].height,
			armorTics[i].color,
			&armorTics[i].background);

		cgi_UI_GetMenuItemInfo(
			forceTics[i].menuName,
			forceTics[i].itemName,
			&forceTics[i].xPos,
			&forceTics[i].yPos,
			&forceTics[i].width,
			&forceTics[i].height,
			forceTics[i].color,
			&forceTics[i].background);

		cgi_UI_GetMenuItemInfo(
			ammoTics[i].menuName,
			ammoTics[i].itemName,
			&ammoTics[i].xPos,
			&ammoTics[i].yPos,
			&ammoTics[i].width,
			&ammoTics[i].height,
			ammoTics[i].color,
			&ammoTics[i].background);

		cgi_UI_GetMenuItemInfo(
			mishapTics[i].menuName,
			mishapTics[i].itemName,
			&mishapTics[i].xPos,
			&mishapTics[i].yPos,
			&mishapTics[i].width,
			&mishapTics[i].height,
			mishapTics[i].color,
			&mishapTics[i].background);
	}

	for (i = 0; i < MAX_SJEHUD_TICS; i++)
	{
		cgi_UI_GetMenuItemInfo(
			sabfatticS[i].menuName,
			sabfatticS[i].itemName,
			&sabfatticS[i].xPos,
			&sabfatticS[i].yPos,
			&sabfatticS[i].width,
			&sabfatticS[i].height,
			sabfatticS[i].color,
			&sabfatticS[i].background);
	}

	memset(cg_items, 0, sizeof cg_items);
	memset(cg_weapons, 0, sizeof cg_weapons);
	CG_ClearWeaponVariantMedia(); // 2026-11-16: their model handles go with the level
#else
	/*
	Ghoul2 Insert Start
	*/
	CG_InitItems();
	/*
	Ghoul2 Insert End
	*/
	memset(cg_weapons, 0, sizeof cg_weapons);
#endif

	// only register the items that the server says we need
	Q_strncpyz(items, CG_ConfigString(CS_ITEMS), sizeof items);

	for (i = 1; i < bg_numItems; i++)
	{
#ifdef SP_GAME
		if (items[i] == '1')
		{
			if (bg_itemlist[i].classname)
			{
				CG_LoadingString(bg_itemlist[i].classname);
				CG_RegisterItemVisuals(i);
			}
		}
		if (bg_itemlist[i].giType == IT_HOLDABLE)
		{
			if (bg_itemlist[i].giTag < INV_MAX)
			{
				inv_icons[bg_itemlist[i].giTag] = cgi_R_RegisterShaderNoMip(bg_itemlist[i].icon);
			}
		}
	}

	// the MP portable shield (item_shield, 2026-12-03) has no items.dat entry
	inv_icons[INV_SHIELDWALL] = cgi_R_RegisterShaderNoMip("gfx/hud/i_icon_shieldwall");

	cgs.media.rageRecShader = cgi_R_RegisterShaderNoMip("gfx/mp/f_icon_ragerec");
	//etc.
	cgi_R_RegisterShader("gfx/misc/test_crackle"); //CG_DoGlassQuad

	// wall marks
	cgs.media.scavMarkShader = cgi_R_RegisterShader("gfx/damage/burnmark4");
	cgs.media.rivetMarkShader = cgi_R_RegisterShader("gfx/damage/rivetmark");
#else
		if (items[i] == '1' || com_buildScript.integer)
		{
			CG_LoadingItem(i);
			CG_RegisterItemVisuals(i);
		}
	}

	cg.loadLCARSStage = 6;

	cgs.media.glassShardShader = trap->R_RegisterShader("gfx/misc/test_crackle");
#endif

	// doing one shader just makes it look like a shell.  By using two shaders with different bulge offsets and different texture scales, it has a much more chaotic look
	cgs.media.electricBodyShader = cgi_R_RegisterShader("gfx/misc/electric");
	cgs.media.electricBody2Shader = cgi_R_RegisterShader("gfx/misc/fullbodyelectric2");
	cgs.media.overlayIceShader = cgi_R_RegisterShader("gfx/PlayerOverlays/ice");
	cgs.media.overlayCarboniteShader = cgi_R_RegisterShader("gfx/PlayerOverlays/carbonite");
	cgs.media.overlayStunShader = cgi_R_RegisterShader("gfx/PlayerOverlays/stun");

#ifdef SP_GAME
	cgs.media.shockBodyShader = cgi_R_RegisterShader("gfx/misc/shockbody");
	cgs.media.shockBody2Shader = cgi_R_RegisterShader("gfx/misc/fullshockbody");
	cgs.media.shockShader = cgi_R_RegisterShader("gfx/misc/shockLine");

	cgs.media.shadowMarkShader = cgi_R_RegisterShader("markShadow");
	cgs.media.wakeMarkShader = cgi_R_RegisterShader("wake");
#endif
	cgs.media.fsrMarkShader = cgi_R_RegisterShader("footstep_r");
	cgs.media.fslMarkShader = cgi_R_RegisterShader("footstep_l");
	cgs.media.fshrMarkShader = cgi_R_RegisterShader("footstep_heavy_r");
	cgs.media.fshlMarkShader = cgi_R_RegisterShader("footstep_heavy_l");

#ifdef SP_GAME
	cgi_S_RegisterSound("sound/effects/energy_crackle.wav");

	CG_LoadingString("map brushes");
#else
	cgs.media.refractionShader = trap->R_RegisterShader("effects/refraction");

	cgs.media.cloakedShader = trap->R_RegisterShader("gfx/effects/cloakedShader");

	// wall marks
	cgs.media.shadowMarkShader = trap->R_RegisterShader("markShadow");
	cgs.media.wakeMarkShader = trap->R_RegisterShader("wake");

	cgs.media.HUDblockpoint1 = trap->R_RegisterShader("gfx/hud/blockpoint1");
	cgs.media.HUDblockpoint2 = trap->R_RegisterShader("gfx/hud/blockpoint2");

	cgs.media.HUDblockpointMB1 = trap->R_RegisterShader("gfx/hud/blockpointMB1");
	cgs.media.HUDblockpointMB2 = trap->R_RegisterShader("gfx/hud/blockpointMB2");

	cgs.media.viewPainShader = trap->R_RegisterShader("gfx/misc/borgeyeflare");
	cgs.media.viewPainShader_Shields = trap->R_RegisterShader("gfx/mp/dmgshader_shields");
	cgs.media.viewPainShader_ShieldsAndHealth = trap->R_RegisterShader("gfx/mp/dmgshader_shieldsandhealth");
#endif
	// register the inline models
	int break_point = cgs.numInlineModels = cgi_CM_NumInlineModels();
#ifdef SP_GAME
	assert(static_cast<size_t>(cgs.numInlineModels) < sizeof cgs.inlineDrawModel / sizeof cgs.inlineDrawModel[0]);
#endif
	for (i = 1; i < cgs.numInlineModels; i++)
	{
		char name[10] = { 0 };
		vec3_t mins = { 0 }, maxs = { 0 };

		Com_sprintf(name, sizeof name, "*%i", i);
		cgs.inlineDrawModel[i] = cgi_R_RegisterModel(name);

		if (!cgs.inlineDrawModel[i])
		{
			break_point = i;
			break;
		}

		cgi_R_ModelBounds(cgs.inlineDrawModel[i], mins, maxs);
		for (int j = 0; j < 3; j++)
		{
#ifdef SP_GAME
			cgs.inlineModelMidpoints[i][j] = mins[j] + 0.5 * (maxs[j] - mins[j]);
		}
	}

	cg.loadLCARSStage = 7;
	CG_LoadingString("map models");
	// register all the server specified models
	for (i = 1; i < MAX_MODELS; i++)
	{
		const char* modelName = CG_ConfigString(CS_MODELS + i);
		if (!modelName[0])
		{
			break;
		}
		CG_ClosedModelMake(modelName); // (one the game draws closed: made first)
		cgs.model_draw[i] = cgi_R_RegisterModel(modelName);
		//		OutputDebugString(va("### CG_RegisterGraphics(): cgs.model_draw[%d] = \"%s\"\n",i,modelName));
	}

	cg.loadLCARSStage = 8;

	/*
	Ghoul2 Insert Start
	*/
	CG_LoadingString("skins");
	// register all the server specified models
	for (i = 1; i < MAX_CHARSKINS; i++)
	{
		const char* modelName = CG_ConfigString(CS_CHARSKINS + i);
		if (!modelName[0])
		{
			break;
		}
		cgs.skins[i] = cgi_R_RegisterSkin(modelName);
		if (!cgs.skins[i] && strchr(modelName, '|'))
		{
			// a skin of several parts that lacks one is turned down at the first call and comes with the parts it has at
			// the next. At the map start the game has asked before us; after a video restart (and in a saved game) nobody
			// has, and a figure that lived on the second answer stood there without a skin
			cgs.skins[i] = cgi_R_RegisterSkin(modelName);
		}
	}

	/*
	Ghoul2 Insert End
	*/

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		//feedback( va("client %i", i ) );
		CG_NewClientinfo(i);
	}

	for (i = 0; i < ENTITYNUM_WORLD; i++)
	{
		if (g_entities[i].inuse)
		{
			if (g_entities[i].client)
			{
				CG_LoadingString(va("client %s", g_entities[i].client->clientInfo.name));
				CG_RegisterClientModels(i);
				if (i != 0)
				{
					//Client weapons already precached
					CG_RegisterWeapon(g_entities[i].client->ps.weapon);
					if (g_entities[i].client->ps.saber[0].g2MarksShader[0])
					{
						cgi_R_RegisterShader(g_entities[i].client->ps.saber[0].g2MarksShader);
					}
					if (g_entities[i].client->ps.saber[0].g2MarksShader2[0])
					{
						cgi_R_RegisterShader(g_entities[i].client->ps.saber[0].g2MarksShader2);
					}
					if (g_entities[i].client->ps.saber[0].g2WeaponMarkShader[0])
					{
						cgi_R_RegisterShader(g_entities[i].client->ps.saber[0].g2WeaponMarkShader);
					}
					if (g_entities[i].client->ps.saber[0].g2WeaponMarkShader2[0])
					{
						cgi_R_RegisterShader(g_entities[i].client->ps.saber[0].g2WeaponMarkShader2);
					}
					if (g_entities[i].client->ps.saber[1].g2MarksShader[0])
					{
						cgi_R_RegisterShader(g_entities[i].client->ps.saber[1].g2MarksShader);
					}
					if (g_entities[i].client->ps.saber[1].g2MarksShader2[0])
					{
						cgi_R_RegisterShader(g_entities[i].client->ps.saber[1].g2MarksShader2);
					}
					if (g_entities[i].client->ps.saber[1].g2WeaponMarkShader[0])
					{
						cgi_R_RegisterShader(g_entities[i].client->ps.saber[1].g2WeaponMarkShader);
					}
					if (g_entities[i].client->ps.saber[1].g2WeaponMarkShader2[0])
					{
						cgi_R_RegisterShader(g_entities[i].client->ps.saber[1].g2WeaponMarkShader2);
					}
					// Custom saber glow, blade & dlight color code
					if (g_entities[i].client->ps.saber[0].glowshader[0])
					{
						cgs.media.customSaberGlowShader = cgi_R_RegisterShader(
							g_entities[i].client->ps.saber[0].glowshader);
					}
					if (g_entities[i].client->ps.saber[0].bladeshader[0])
					{
						cgs.media.customSaberCoreShader = cgi_R_RegisterShader(
							g_entities[i].client->ps.saber[0].bladeshader);
					}
					CG_RegisterNPCCustomSounds(&g_entities[i].client->clientInfo);
				}
			}
			else if (g_entities[i].svFlags & SVF_NPC_PRECACHE && g_entities[i].NPC_type && g_entities[i].NPC_type[0])
			{
				//Precache the NPC_type
				CG_LoadingString(va("NPC %s", g_entities[i].NPC_type));
				CG_NPC_Precache(&g_entities[i]);
			}
		}
	}
#else
			cgs.inlineModelMidpoints[i][j] = mins[j] + 0.5f * (maxs[j] - mins[j]);
		}
	}

	cg.loadLCARSStage = 7;

	// register all the server specified models
	for (i = 1; i < MAX_MODELS; i++)
	{
		char modelName[MAX_QPATH] = { 0 };

		const char* cModelName = CG_ConfigString(CS_MODELS + i);
		if (!cModelName[0])
		{
			break;
		}

		strcpy(modelName, cModelName);
		if (strstr(modelName, ".glm") || modelName[0] == '$')
		{
			//Check to see if it has a custom skin attached.
			CG_HandleAppendedSkin(modelName);
			CG_CacheG2AnimInfo(modelName);
		}

		if (modelName[0] != '$' && modelName[0] != '@')
		{
			//don't register vehicle names and saber names as models.
			CG_ClosedModelMake(modelName); // (one the server draws closed: made first)
			cgs.game_models[i] = trap->R_RegisterModel(modelName);
		}
		else
		{
			//FIXME: register here so that stuff gets precached!!!
			cgs.game_models[i] = 0;
		}
	}
	cg.loadLCARSStage = 8;
#endif

	// Preregister all of the weapons that were not already
	// registered to avoid lag when using cheats like "give all".
	for (i = 0; i < WP_NUM_WEAPONS; i++)
	{
		if (CG_IsWeaponUsablePlayer(i))
		{
			CG_RegisterWeapon(i);
		}
	}

	// the weapon variants (the SJE guns) too, so their first shot doesn't stutter (cg_precacheWeaponVariants)
#ifdef SP_GAME
	CG_LoadingString("weapon variants");
	CG_PrecacheWeaponVariants();

	CG_LoadingString("static models");
	CG_CreateMiscEnts();

	cg.loadLCARSStage = 9;

	NPCsPrecached = qtrue;

	extern cvar_t* com_buildScript;

	if (com_buildScript->integer)
	{
		cgi_R_RegisterShader("gfx/misc/nav_cpoint");
		cgi_R_RegisterShader("gfx/misc/nav_line");
		cgi_R_RegisterShader("gfx/misc/nav_arrow");
		cgi_R_RegisterShader("gfx/misc/nav_node");
	}
#else
	CG_PrecacheWeaponVariants();
#endif

	//	CG_LoadingString( "BSP instances" );

	for (i = 1; i < MAX_SUB_BSP; i++)
	{
		vec3_t mins = { 0 }, maxs = { 0 };
		int j = 0;

		const char* bspName = CG_ConfigString(CS_BSP_MODELS + i);
		if (!bspName[0])
		{
			break;
		}
#ifdef SP_GAME
		CG_LoadingString("BSP instances");
#endif

		cgi_CM_LoadMap(bspName, qtrue);
		cgs.inlineDrawModel[break_point] = cgi_R_RegisterModel(bspName);
		cgi_R_ModelBounds(cgs.inlineDrawModel[break_point], mins, maxs);
		for (j = 0; j < 3; j++)
		{
#ifdef SP_GAME
			cgs.inlineModelMidpoints[break_point][j] = mins[j] + 0.5 * (maxs[j] - mins[j]);
#else
			cgs.inlineModelMidpoints[break_point][j] = mins[j] + 0.5f * (maxs[j] - mins[j]);
#endif
		}
		break_point++;
		for (int sub = 1; sub < MAX_MODELS; sub++)
		{
			char temp[MAX_QPATH] = { 0 };
			Com_sprintf(temp, MAX_QPATH, "*%d-%d", i, sub);
			cgs.inlineDrawModel[break_point] = cgi_R_RegisterModel(temp);
			if (!cgs.inlineDrawModel[break_point])
			{
				break;
			}
			cgi_R_ModelBounds(cgs.inlineDrawModel[break_point], mins, maxs);
			for (j = 0; j < 3; j++)
			{
#ifdef SP_GAME
				cgs.inlineModelMidpoints[break_point][j] = mins[j] + 0.5 * (maxs[j] - mins[j]);
			}
			break_point++;
		}
	}

	int maxTerrains = (int)MAX_TERRAINS;

	if (maxTerrains > 1)
	{
		for (int i = 1; i < maxTerrains; ++i)
		{
			const char* terrainInfo = CG_ConfigString(CS_TERRAINS + i);

			if (terrainInfo == NULL || terrainInfo[0] == '\0')
			{
				break;
			}

			CG_LoadingString("Creating terrain");

			const int terrain_id = cgi_CM_RegisterTerrain(terrainInfo);

			cgi_RMG_Init(terrain_id, terrainInfo);

			// Send terrainInfo to renderer
			cgi_RE_InitRendererTerrain(terrainInfo);
		}
	}

	for (i = 1; i < MAX_ICONS; i++)
	{
		const char* iconName = const_cast<char*>(CG_ConfigString(CS_ICONS + i));

		if (!iconName[0])
		{
			break;
		}

		cgs.media.radarIcons[i] = cgi_R_RegisterShaderNoMip(iconName);
	}
}
#else
				cgs.inlineModelMidpoints[break_point][j] = mins[j] + 0.5f * (maxs[j] - mins[j]);
			}
			break_point++;
		}
	}

	CG_InitG2Weapons();

	cg.loadLCARSStage = 9;

	// new stuff
	cgs.media.patrolShader = trap->R_RegisterShaderNoMip("ui/assets/statusbar/patrol.tga");
	cgs.media.assaultShader = trap->R_RegisterShaderNoMip("ui/assets/statusbar/assault.tga");
	cgs.media.campShader = trap->R_RegisterShaderNoMip("ui/assets/statusbar/camp.tga");
	cgs.media.followShader = trap->R_RegisterShaderNoMip("ui/assets/statusbar/follow.tga");
	cgs.media.defendShader = trap->R_RegisterShaderNoMip("ui/assets/statusbar/defend.tga");
	cgs.media.retrieveShader = trap->R_RegisterShaderNoMip("ui/assets/statusbar/retrieve.tga");
	cgs.media.escortShader = trap->R_RegisterShaderNoMip("ui/assets/statusbar/escort.tga");
	cgs.media.cursor = trap->R_RegisterShaderNoMip("menu/art/3_cursor2");
	cgs.media.sizeCursor = trap->R_RegisterShaderNoMip("ui/assets/sizecursor.tga");
	cgs.media.selectCursor = trap->R_RegisterShaderNoMip("ui/assets/selectcursor.tga");
	//cgs.media.hitmarkerGraphic = trap->R_RegisterShaderNoMip("gfx/2d/crosshair_hitmarker.tga");

	cgs.media.halfShieldModel = trap->R_RegisterModel("models/weaphits/testboom.md3");
	cgs.media.halfShieldShader = trap->R_RegisterShader("halfShieldShell");

	trap->FX_RegisterEffect("force/force_touch");
}

const char* CG_GetStringEdString(char* refSection, char* refName)
{
	static char text[2][1024];	//just incase it's nested
	static int		index = 0;

	index ^= 1;
	if (!trap->SE_GetStringTextString(va("%s_%s", refSection, refName), text[index], sizeof(text[0])))
	{
		// a reference from a package of its own (DARKSTASIS_NAME: strings/English/darkstasis.str), as it is
		trap->SE_GetStringTextString(refName, text[index], sizeof(text[0]));
	}
	return text[index];
}

int CG_GetClassCount(team_t team, int siegeClass);
int CG_GetTeamNonScoreCount(team_t team);

static void CG_SiegeCountCvars(void)
{
	int classGfx[6] = { 0 };

	trap->Cvar_Set("ui_tm1_cnt", va("%d", CG_GetTeamNonScoreCount(TEAM_RED)));
	trap->Cvar_Set("ui_tm2_cnt", va("%d", CG_GetTeamNonScoreCount(TEAM_BLUE)));
	trap->Cvar_Set("ui_tm3_cnt", va("%d", CG_GetTeamNonScoreCount(TEAM_SPECTATOR)));

	// This is because the only way we can match up classes is by the gfx handle.
	classGfx[0] = trap->R_RegisterShaderNoMip("gfx/mp/c_icon_infantry");
	classGfx[1] = trap->R_RegisterShaderNoMip("gfx/mp/c_icon_heavy_weapons");
	classGfx[2] = trap->R_RegisterShaderNoMip("gfx/mp/c_icon_demolitionist");
	classGfx[3] = trap->R_RegisterShaderNoMip("gfx/mp/c_icon_vanguard");
	classGfx[4] = trap->R_RegisterShaderNoMip("gfx/mp/c_icon_support");
	classGfx[5] = trap->R_RegisterShaderNoMip("gfx/mp/c_icon_jedi_general");

	trap->Cvar_Set("ui_tm1_c0_cnt", va("%d", CG_GetClassCount(TEAM_RED, classGfx[0])));
	trap->Cvar_Set("ui_tm1_c1_cnt", va("%d", CG_GetClassCount(TEAM_RED, classGfx[1])));
	trap->Cvar_Set("ui_tm1_c2_cnt", va("%d", CG_GetClassCount(TEAM_RED, classGfx[2])));
	trap->Cvar_Set("ui_tm1_c3_cnt", va("%d", CG_GetClassCount(TEAM_RED, classGfx[3])));
	trap->Cvar_Set("ui_tm1_c4_cnt", va("%d", CG_GetClassCount(TEAM_RED, classGfx[4])));
	trap->Cvar_Set("ui_tm1_c5_cnt", va("%d", CG_GetClassCount(TEAM_RED, classGfx[5])));

	trap->Cvar_Set("ui_tm2_c0_cnt", va("%d", CG_GetClassCount(TEAM_BLUE, classGfx[0])));
	trap->Cvar_Set("ui_tm2_c1_cnt", va("%d", CG_GetClassCount(TEAM_BLUE, classGfx[1])));
	trap->Cvar_Set("ui_tm2_c2_cnt", va("%d", CG_GetClassCount(TEAM_BLUE, classGfx[2])));
	trap->Cvar_Set("ui_tm2_c3_cnt", va("%d", CG_GetClassCount(TEAM_BLUE, classGfx[3])));
	trap->Cvar_Set("ui_tm2_c4_cnt", va("%d", CG_GetClassCount(TEAM_BLUE, classGfx[4])));
	trap->Cvar_Set("ui_tm2_c5_cnt", va("%d", CG_GetClassCount(TEAM_BLUE, classGfx[5])));
}

/*
=======================
CG_BuildSpectatorString

=======================
*/
void CG_BuildSpectatorString(void)
{
	int i = 0;
	cg.spectatorList[0] = 0;

	// Count up the number of players per team and per class
	CG_SiegeCountCvars();

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (cgs.clientinfo[i].infoValid && cgs.clientinfo[i].team == TEAM_SPECTATOR)
		{
			Q_strcat(cg.spectatorList, sizeof cg.spectatorList, va("%s     ", cgs.clientinfo[i].name));
		}
	}
	i = strlen(cg.spectatorList);
	if (i != cg.spectatorLen)
	{
		cg.spectatorLen = i;
		cg.spectatorWidth = -1;
	}
}

/*
===================
CG_RegisterClients
===================
*/
static void CG_RegisterClients(void)
{
	CG_LoadingClient(cg.clientNum);
	CG_NewClientInfo(cg.clientNum, qfalse);

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (cg.clientNum == i)
		{
			continue;
		}

		const char* clientInfo = CG_ConfigString(CS_PLAYERS + i);
		if (!clientInfo[0])
		{
			continue;
		}
		CG_LoadingClient(i);
		CG_NewClientInfo(i, qfalse);
	}
	CG_BuildSpectatorString();
}
#endif

//===========================================================================

/*
=================
CG_ConfigString
=================
*/
const char* CG_ConfigString(const int index)
{
#ifdef SP_GAME
	if (index < 0 || index >= MAX_CONFIGSTRINGS)
	{
		CG_Error("CG_ConfigString: bad index: %i", index);
	}

	/* Use the canonical compile-time count so the analyzer can prove safety */
	const size_t offsetsCount = (size_t)MAX_CONFIGSTRINGS;
#else
	/* Validate index BEFORE touching any arrays */
	if ((unsigned)index >= MAX_CONFIGSTRINGS)
	{
		trap->Error(ERR_DROP, "CG_ConfigString: bad index: %i", index);
		return ""; // trap->Error never returns (the analyser cannot see that)
	}

	/* Determine the number of entries in the stringOffsets array at compile time */
	const size_t offsetsCount = sizeof(cgs.gameState.stringOffsets) / sizeof(cgs.gameState.stringOffsets[0]);
#endif

	/* Use size_t for safe indexing */
	const size_t idx = (size_t)index;

	/* Extra safety: ensure the index fits the actual offsets array */
	if (idx >= offsetsCount)
	{
#ifdef SP_GAME
		CG_Error("CG_ConfigString: index %zu out of range for stringOffsets (count %zu)", idx, offsetsCount);
#else
		trap->Error(ERR_DROP, "CG_ConfigString: index %zu out of range for stringOffsets (count %zu)", idx, offsetsCount);
		return ""; // trap->Error never returns (the analyser cannot see that)
#endif
	}

	/* Now safe to read the offset */
	const int offset = cgs.gameState.stringOffsets[idx];

	/* Validate offset (do NOT drop client) */
	if (offset < 0 || (unsigned)offset >= (unsigned)cgs.gameState.dataCount)
	{
		return "";
	}

	return cgs.gameState.stringData + offset;
}

#ifdef SP_GAME
//==================================================================

void CG_LinkCentsToGents()
{
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		cg_entities[i].gent = &g_entities[i];
	}
}
#endif

/*
======================
CG_StartMusic

======================
*/
void CG_StartMusic(const qboolean bForceStart)
{
#ifdef SP_GAME
	const char* s = nullptr;
#else
	char* s = NULL;
#endif
	char parm1[MAX_QPATH] = { 0 }, parm2[MAX_QPATH] = { 0 };

	// start the background music
#ifdef SP_GAME
	s = const_cast<char*>(CG_ConfigString(CS_MUSIC));
	COM_BeginParseSession();
#else
	s = (char*)CG_ConfigString(CS_MUSIC);
#endif
	Q_strncpyz(parm1, COM_Parse(&s), sizeof parm1);
	Q_strncpyz(parm2, COM_Parse(&s), sizeof parm2);

#ifdef SP_GAME
	COM_EndParseSession();

	cgi_S_StartBackgroundTrack(parm1, parm2, static_cast<qboolean>(!bForceStart));
}

/*
======================
CG_GameStateReceived

Displays the info screen while loading media
======================
*/

int iCGResetCount = 0;
qboolean qbVidRestartOccured = qfalse;

extern void CG_ClearAnimEvtCache();

//===================
qboolean gbUseTheseValuesFromLoadSave = qfalse; // MUST default to this
int gi_cg_forcepowerSelect;
int gi_cg_inventorySelect;
//===================

static void CG_GameStateReceived()
{
	// clear everything
	CG_ClearAnimEvtCache(); // else sound handles wrong after vid_restart

	qbVidRestartOccured = qtrue;
	iCGResetCount++;
	if (iCGResetCount == 1) // this will only equal 1 first time, after each vid_restart it just gets higher.
	{
		//	This non-clear is so the user can vid_restart during scrolling text without losing it.
		qbVidRestartOccured = qfalse;
	}

	if (!qbVidRestartOccured)
	{
		CG_Init_CG();
		cg.weaponSelect = WP_NONE;
		cg.forcepowerSelect = FP_HEAL;
	}

	memset(cg_weapons, 0, sizeof cg_weapons);
	CG_ClearWeaponVariantMedia(); // 2026-11-16: their model handles go with the level
	memset(cg_items, 0, sizeof cg_items);

	CG_LinkCentsToGents();

	if (gbUseTheseValuesFromLoadSave)
	{
		gbUseTheseValuesFromLoadSave = qfalse; // ack
		cg.forcepowerSelect = gi_cg_forcepowerSelect;
		cg.inventorySelect = gi_cg_inventorySelect;
	}

	// get the rendering configuration from the client system
	cgi_GetGlconfig(&cgs.glconfig);

	// get the gamestate from the client system
	cgi_GetGameState(&cgs.gameState);

	CG_ParseServerinfo();

	// load the new map
	cgs.media.levelLoad = cgi_R_RegisterShaderNoMip("gfx/hud/mp_levelload");
	CG_LoadingString("collision map");

	cgi_CM_LoadMap(cgs.mapname, qfalse);

	CG_RegisterSounds();

	CG_RegisterGraphics();

	CG_LoadingString("music");
	CG_StartMusic(qfalse);

	// remove the last loading update
	cg.infoScreenText[0] = 0;

	CGCam_Init();

	CG_ClearLightStyles();

	// Okay so this doesn't exactly belong here
	cg.messageLitActive = qfalse;
	cg.forceHUDActive = qtrue;
	cg.forceHUDTotalFlashTime = 0;
	cg.forceHUDNextFlashTime = 0;

	cg.mishapHUDActive = qtrue;
	cg.mishapHUDTotalFlashTime = 0;
	cg.mishapHUDNextFlashTime = 0;

	cg.blockHUDActive = qtrue;
	cg.blockHUDTotalFlashTime = 0;
	cg.blockHUDNextFlashTime = 0;
}

void CG_WriteTheEvilCGHackStuff()
{
	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	saved_game.write_chunk<int32_t>(
		INT_ID('F', 'P', 'S', 'L'),
		cg.forcepowerSelect);

	saved_game.write_chunk<int32_t>(
		INT_ID('I', 'V', 'S', 'L'),
		cg.inventorySelect);
}

void CG_ReadTheEvilCGHackStuff()
{
	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	saved_game.read_chunk<int32_t>(
		INT_ID('F', 'P', 'S', 'L'),
		gi_cg_forcepowerSelect);

	saved_game.read_chunk<int32_t>(
		INT_ID('I', 'V', 'S', 'L'),
		gi_cg_inventorySelect);

	gbUseTheseValuesFromLoadSave = qtrue;
}

/*
Ghoul2 Insert Start
*/

// initialise the cg_entities structure
void CG_Init_CG()
{
	memset(&cg, 0, sizeof cg);
}

constexpr auto MAX_MISC_ENTS = 2000;

using cgMiscEntData_t = struct cgMiscEntData_s
{
	char model[MAX_QPATH];
	qhandle_t hModel;
	vec3_t origin;
	vec3_t angles;
	vec3_t scale;
	float radius;
	float zOffset; //some models need a z offset for culling, because of stupid wrong model origins
	qboolean hidden; // taken by the game: an entity of its own now (g_things.cpp, a crate one lifts - DH 2026-12-12)
	int hideFor; // ... from when that entity (its number + 1; 0: none) is drawn - hidden at once, none of the two was drawn
	int hideBy; // ... till it came in the next snapshot, the crate blinked out as it was taken; or by this time at the latest
	qboolean boundsRead; // its model's box, read once (CG_MiscEntBounds)
	vec3_t modelLo, modelHi;
};

static cgMiscEntData_t MiscEnts[MAX_MISC_ENTS]; //statically allocated for now.
static int NumMiscEnts = 0;

int CG_CreateMiscEntFromGent(const gentity_t* ent, const vec3_t scale, const float zOff)
{
	//store the model data
	if (NumMiscEnts == MAX_MISC_ENTS)
	{
		Com_Error(ERR_DROP, "Maximum misc_model_static reached (%d)\n", MAX_MISC_ENTS);
	}

	if (!ent || !ent->model || !ent->model[0])
	{
		Com_Error(ERR_DROP, "misc_model_static with no model.");
	}
	const size_t len = strlen(ent->model);
	if (len < 4 || Q_stricmp(&ent->model[len - 4], ".md3") != 0)
	{
		Com_Error(ERR_DROP, "misc_model_static model(%s) is not an md3.", ent->model);
	}
	cgMiscEntData_t* MiscEnt = &MiscEnts[NumMiscEnts++];
	memset(MiscEnt, 0, sizeof * MiscEnt);

	strcpy(MiscEnt->model, ent->model);
	VectorCopy(ent->s.angles, MiscEnt->angles);
	VectorCopy(scale, MiscEnt->scale);
	VectorCopy(ent->s.origin, MiscEnt->origin);
	MiscEnt->zOffset = zOff;
	return NumMiscEnts - 1;
}

// the game took it: drawn no more (or again)
void CG_MiscEntHide(const int index, const qboolean hide)
{
	if (index >= 0 && index < NumMiscEnts)
	{
		MiscEnts[index].hidden = hide;
		MiscEnts[index].hideFor = 0;
	}
}

// the game took it as entity 'entnum': drawn no more once that is
constexpr int MISC_HIDE_LATEST = 500; // ms

void CG_MiscEntHideFor(const int index, const int entnum)
{
	if (index >= 0 && index < NumMiscEnts && entnum >= 0 && entnum < MAX_GENTITIES)
	{
		MiscEnts[index].hidden = qfalse;
		MiscEnts[index].hideFor = entnum + 1;
		MiscEnts[index].hideBy = cg.time + MISC_HIDE_LATEST;
	}
}

// the box of an md3's own vertices in its first frame. (Some models carry a frame box of -512 .. 512 - Movie Duels' own of
// models/map_objects/imperial/crate_01, cairn/cargo_big and more -; the renderer's box of them is that one.)
static qboolean CG_MD3VertexBounds(const char* name, vec3_t lo, vec3_t hi)
{
	unsigned char* buf = nullptr;
	const long len = gi.FS_ReadFile(name, reinterpret_cast<void**>(&buf));
	if (len <= 0 || !buf)
	{
		return qfalse;
	}
	const auto read_int = [&](const long at) -> int
		{
			int v = 0;
			if (at >= 0 && at + 4 <= len)
			{
				memcpy(&v, buf + at, 4);
			}
			return v;
		};
	qboolean any = qfalse;
	if (len >= 108 && memcmp(buf, "IDP3", 4) == 0)
	{
		const int num_surfaces = read_int(84);
		long surface = read_int(100);
		for (int i = 0; i < num_surfaces && surface > 0 && surface + 108 <= len; i++)
		{
			const int num_verts = read_int(surface + 80);
			const long xyz = surface + read_int(surface + 100);
			if (num_verts > 0 && xyz > surface && xyz + num_verts * 8L <= len)
			{
				for (int v = 0; v < num_verts; v++)
				{
					short c[3];
					memcpy(c, buf + xyz + v * 8L, sizeof c);
					for (int k = 0; k < 3; k++)
					{
						const float at = c[k] * (1.0f / 64.0f);
						if (!any)
						{
							lo[k] = hi[k] = at;
						}
						else
						{
							lo[k] = at < lo[k] ? at : lo[k];
							hi[k] = at > hi[k] ? at : hi[k];
						}
					}
					any = qtrue;
				}
			}
			const int next = read_int(surface + 104);
			if (next <= 0)
			{
				break;
			}
			surface += next;
		}
	}
	gi.FS_FreeFile(buf);
	return any;
}

// the box round its model as the map put it down (scaled, turned; in the world). qfalse: its model is not loaded (yet)
qboolean CG_MiscEntBounds(const int index, vec3_t mins, vec3_t maxs)
{
	if (index < 0 || index >= NumMiscEnts || !MiscEnts[index].hModel)
	{
		return qfalse;
	}
	cgMiscEntData_t* misc = &MiscEnts[index];
	if (!misc->boundsRead)
	{
		cgi_R_ModelBounds(misc->hModel, misc->modelLo, misc->modelHi);
		qboolean wrong = qfalse; // (the frame box of -512 .. 512: its vertices' instead)
		for (int k = 0; k < 3; k++)
		{
			wrong = wrong || misc->modelHi[k] - misc->modelLo[k] >= 1000.0f ? qtrue : qfalse;
		}
		if (wrong)
		{
			CG_MD3VertexBounds(misc->model, misc->modelLo, misc->modelHi);
		}
		misc->boundsRead = qtrue;
	}
	vec3_t lo = {}, hi = {}, axis[3] = {};
	VectorCopy(misc->modelLo, lo);
	VectorCopy(misc->modelHi, hi);
	AnglesToAxis(misc->angles, axis);
	VectorCopy(misc->origin, mins);
	VectorCopy(misc->origin, maxs);
	for (int corner = 0; corner < 8; corner++)
	{
		const float local[3] = { (corner & 1 ? hi[0] : lo[0]) * misc->scale[0], (corner & 2 ? hi[1] : lo[1]) * misc->scale[1],
			(corner & 4 ? hi[2] : lo[2]) * misc->scale[2] };
		for (int i = 0; i < 3; i++)
		{
			const float at = misc->origin[i] + local[0] * axis[0][i] + local[1] * axis[1][i] + local[2] * axis[2][i];
			if (!corner)
			{
				mins[i] = maxs[i] = at;
			}
			else
			{
				mins[i] = at < mins[i] ? at : mins[i];
				maxs[i] = at > maxs[i] ? at : maxs[i];
			}
		}
	}
	return qtrue;
}

#define VectorScaleVector(a,b,c)		(((c)[0]=(a)[0]*(b)[0]),((c)[1]=(a)[1]*(b)[1]),((c)[2]=(a)[2]*(b)[2]))
//call on standard model load to spawn the queued stuff
void CG_CreateMiscEnts()
{
	for (int i = 0; i < NumMiscEnts; i++)
	{
		vec3_t maxs = {};
		vec3_t mins = {};
		cgMiscEntData_t* MiscEnt = &MiscEnts[i];

		MiscEnt->hModel = cgi_R_RegisterModel(MiscEnt->model);
		if (MiscEnt->hModel == 0)
		{
			// 2026-12-23: the map is played without it. Leaving the game here made a map unplayable over a missing nut or
			// crate (mp/hoth1, mp/ffa_rog1). CG_DrawMiscEnts does not draw it.
			Com_Printf(S_COLOR_YELLOW "WARNING: misc_model_static: there is no model '%s', the map is played without it\n", MiscEnt->model);
			continue;
		}

		cgi_R_ModelBounds(MiscEnt->hModel, mins, maxs);

		VectorScaleVector(mins, MiscEnt->scale, mins);
		VectorScaleVector(maxs, MiscEnt->scale, maxs);
		MiscEnt->radius = DistanceSquared(mins, maxs);
	}
}

extern void CG_DrawCrates();

void CG_DrawMiscEnts()
{
	cgMiscEntData_t* MiscEnt = MiscEnts;
	refEntity_t refEnt = {};
	vec3_t cullOrigin = {};

	memset(&refEnt, 0, sizeof refEnt);
	refEnt.reType = RT_MODEL;
	refEnt.frame = 0;
	refEnt.renderfx = RF_LIGHTING_ORIGIN;
	for (int i = 0; i < NumMiscEnts; i++)
	{
		if (MiscEnt->hideFor && (cg_entities[MiscEnt->hideFor - 1].currentValid || cg.time >= MiscEnt->hideBy))
		{
			MiscEnt->hidden = qtrue; // (the game's entity of it is drawn now)
			MiscEnt->hideFor = 0;
		}
		if (MiscEnt->hidden || !MiscEnt->hModel)
		{
			MiscEnt++;
			continue;
		}
		VectorCopy(MiscEnt->origin, cullOrigin);
		cullOrigin[2] += MiscEnt->zOffset + 1.0f;

		if (gi.inPVS(cg.refdef.vieworg, cullOrigin))
		{
			vec3_t difference = {};
			VectorSubtract(MiscEnt->origin, cg.refdef.vieworg, difference);
			if (VectorLengthSquared(difference) - MiscEnt->radius <= 8192 * 8192/*RMG_distancecull.value*/)
			{
				//fixme: need access to the real cull dist here
				refEnt.hModel = MiscEnt->hModel;
				AnglesToAxis(MiscEnt->angles, refEnt.axis);
				VectorCopy(MiscEnt->scale, refEnt.modelScale);
				VectorCopy(MiscEnt->origin, refEnt.origin);
				VectorCopy(cullOrigin, refEnt.lightingOrigin);
				ScaleModelAxis(&refEnt);
				cgi_R_AddRefEntityToScene(&refEnt);
			}
		}
		MiscEnt++;
	}
	CG_DrawCrates();
}

// ===========================================================================
// The map's big crates of brushes (g_things.cpp, shared/game/md_brushcrates.h - DH 2026-12-12: "das auch bei uns die
// grossen kisten gehen / kann man was machen das die eine Unterseite haben? so das es nicht leer ist? und durchsichtig?").
// They are surfaces of the world, as the map compiler left them: no side under them, none against the next crate. One the
// game makes a thing is drawn as its entity, with a model made here of the crate - a closed box, its textures on all six
// sides -, and its surfaces of the world are hidden (the renderer's HideWorldSurface). So are those of the crates that
// share a surface with it (the map compiler joined their sides into one) and of those it touches (their side against it
// has no surface): those are drawn here as such models, where they stand. A crate is so:
//   WORLD - drawn by the renderer as the world's surfaces (as the map is)
//   MODEL - drawn here as its model, where it stands (its brush is still the world's)
//   THING - an entity of the game, drawn as one (CG_CrateHideFor: from when that entity is drawn)
// ===========================================================================
enum cgCrateState_t : byte
{
	CRATE_WORLD,
	CRATE_MODEL,
	CRATE_THING
};

struct cgCrate_t
{
	byte state;
	int hideFor; // a thing from when that entity (its number + 1; 0: none) is drawn ...
	int hideBy; // ... or by this time at the latest
	qhandle_t hModel; // (CRATE_MODEL: registered when it becomes one)
};

static cgCrate_t s_cgCrates[MDC_MOST];
static qboolean s_cratesWorld = qfalse; // the renderer has the world they are of: its surfaces can be hidden

static long CG_CrateReadFile(const char* path, void** buffer)
{
	return static_cast<long>(gi.FS_ReadFile(path, buffer));
}

static void CG_CrateFreeFile(void* buffer)
{
	gi.FS_FreeFile(buffer);
}

// A model the game draws closed - one of the map's it made a thing of (g_things.cpp Thing_StaticWake; DH 2026-12-12: "die
// anderen map objekte sind unten auch ohne texturen"): made from the map's model, a file in memory under its own name,
// before the renderer reads it. (Again for each name the game gives: the same bytes.)
void CG_ClosedModelMake(const char* name)
{
	char model[MAX_QPATH];
	if (!name || !MDM_OpenName(name, model, sizeof model))
	{
		return;
	}
	void* buffer = nullptr;
	const long len = CG_CrateReadFile(model, &buffer);
	if (len <= 0 || !buffer)
	{
		return;
	}
	const unsigned char* closed = nullptr;
	int caps = 0;
	const int closed_len = MDM_Close(static_cast<const unsigned char*>(buffer), static_cast<int>(len), &closed, &caps);
	if (closed_len > 0 && closed)
	{
		cgi_FS_VirtualFile(name, closed, closed_len);
	}
	CG_CrateFreeFile(buffer);
}

// a new map, a loaded game (G_ThingsReset): all are the world's again (the renderer reads the world anew)
void CG_CratesReset()
{
	memset(s_cgCrates, 0, sizeof s_cgCrates);
	s_cratesWorld = qfalse;
}

// can the game make it a thing now (the world is read here with it, and its surfaces can be hidden)?
qboolean CG_CrateReady(const int crate)
{
	return s_cratesWorld && crate >= 0 && crate < MDC_Count() ? qtrue : qfalse;
}

// its surfaces of the world as its state has them
static void CG_CrateSurfaces(const int crate)
{
	if (!s_cratesWorld)
	{
		return; // (CG_CratesAfterWorld)
	}
	const mdCrate_t* c = MDC_Crate(crate);
	for (int s = 0; s < c->numSurfaces; s++)
	{
		cgi_R_HideWorldSurface(c->surfaces[s], s_cgCrates[crate].state != CRATE_WORLD ? qtrue : qfalse);
	}
}

// drawn as its model from now on (the world's crate no more), and so are those that share a surface with it
static void CG_CrateModel(const int crate)
{
	const int count = MDC_Count();
	const int group = MDC_Crate(crate)->group;
	for (int o = 0; o < count; o++)
	{
		if (s_cgCrates[o].state != CRATE_WORLD || MDC_Crate(o)->group != group)
		{
			continue;
		}
		char name[MAX_QPATH];
		MDC_ModelName(o, name, sizeof name);
		s_cgCrates[o].hModel = cgi_R_RegisterModel(name);
		s_cgCrates[o].state = CRATE_MODEL;
		CG_CrateSurfaces(o);
	}
}

// it is a thing: the entity of the game draws it; those it touches, and those that share a surface with it, are models now
static void CG_CrateThing(const int crate)
{
	CG_CrateModel(crate);
	s_cgCrates[crate].state = CRATE_THING;
	s_cgCrates[crate].hideFor = 0;
	const int count = MDC_Count();
	for (int o = 0; o < count; o++)
	{
		if (o != crate && s_cgCrates[o].state == CRATE_WORLD && MDC_Touch(crate, o))
		{
			CG_CrateModel(o);
		}
	}
}

// the game made it a thing (a loaded game's): at once
void CG_CrateHide(const int crate)
{
	if (crate >= 0 && crate < MDC_Count())
	{
		CG_CrateThing(crate);
	}
}

// the game made it the thing 'entnum': once that entity is drawn (at once, the crate blinked out till the next snapshot
// brought it)
void CG_CrateHideFor(const int crate, const int entnum)
{
	if (crate >= 0 && crate < MDC_Count() && entnum >= 0 && entnum < MAX_GENTITIES && s_cgCrates[crate].state != CRATE_THING)
	{
		s_cgCrates[crate].hideFor = entnum + 1;
		s_cgCrates[crate].hideBy = cg.time + MISC_HIDE_LATEST;
	}
}

extern qboolean G_ThingCratesOn(); // g_things.cpp

// CG_RegisterGraphics, before the renderer reads the world: its surfaces of crates are to be kept apart (rend2 joins
// surfaces of one leaf into one - a crate's could be hidden no more)
static void CG_CratesBeforeWorld()
{
	s_cratesWorld = qfalse;
	if (!G_ThingCratesOn() || !cgi_R_HideWorldSurface(-1, qfalse))
	{
		return; // (off, or a renderer that cannot hide them: none becomes a thing - CG_CrateReady)
	}
	const int count = MDC_Load(Info_ValueForKey(CG_ConfigString(CS_SERVERINFO), "mapname"), CG_CrateReadFile, CG_CrateFreeFile);
	static int surfaces[MDC_MOST * MDC_MOST_SURFACES];
	int n = 0;
	for (int c = 0; c < count; c++)
	{
		const mdCrate_t* crate = MDC_Crate(c);
		for (int s = 0; s < crate->numSurfaces; s++)
		{
			surfaces[n++] = crate->surfaces[s];
		}
	}
	if (n)
	{
		cgi_R_WorldSurfacesApart(surfaces, n);
	}
}

// ... and after it: their models to be read as files (for the entities, for here), and what the game made things already
// (a loaded game's) hidden
static void CG_CratesAfterWorld()
{
	const char* map = Info_ValueForKey(CG_ConfigString(CS_SERVERINFO), "mapname");
	if (!G_ThingCratesOn() || !cgi_R_HideWorldSurface(-1, qfalse) || Q_stricmp(MDC_Map(), map) != 0)
	{
		return;
	}
	static unsigned char md3[MDC_MODEL_MOST];
	const int count = MDC_Count();
	for (int c = 0; c < count; c++)
	{
		char name[MAX_QPATH];
		MDC_ModelName(c, name, sizeof name);
		const int len = MDC_Model(c, md3, sizeof md3);
		if (len > 0)
		{
			cgi_FS_VirtualFile(name, md3, len);
		}
	}
	s_cratesWorld = qtrue;
	for (int c = 0; c < count; c++)
	{
		if (s_cgCrates[c].state != CRATE_WORLD)
		{
			char name[MAX_QPATH];
			MDC_ModelName(c, name, sizeof name);
			s_cgCrates[c].hModel = cgi_R_RegisterModel(name);
			CG_CrateSurfaces(c);
		}
	}
}

// each frame: those to be things once their entity is drawn; those drawn as models here
void CG_DrawCrates()
{
	if (!s_cratesWorld)
	{
		return;
	}
	const int count = MDC_Count();
	refEntity_t ref = {};
	ref.reType = RT_MODEL;
	ref.renderfx = RF_LIGHTING_ORIGIN;
	for (int c = 0; c < count; c++)
	{
		cgCrate_t* crate = &s_cgCrates[c];
		if (crate->hideFor && (cg_entities[crate->hideFor - 1].currentValid || cg.time >= crate->hideBy))
		{
			CG_CrateThing(c); // (the game's entity of it is drawn now)
		}
		if (crate->state != CRATE_MODEL || !crate->hModel)
		{
			continue;
		}
		const mdCrate_t* box = MDC_Crate(c);
		const vec3_t angles = { 0.0f, box->yaw, 0.0f };
		ref.hModel = crate->hModel;
		AnglesToAxis(angles, ref.axis);
		VectorCopy(box->origin, ref.origin);
		VectorCopy(box->origin, ref.lightingOrigin);
		cgi_R_AddRefEntityToScene(&ref);
	}
}

static void CG_TransitionPermanent()
{
#else
	if (strcmp(parm1, "") == 0 && strcmp(parm2, "") == 0)
	{
		//no music file given, turn off the music
		trap->S_StopBackgroundTrack();
	}
	else
	{
		trap->S_StartBackgroundTrack(parm1, parm2, !bForceStart);
	}
}

/*

/*
Ghoul2 Insert Start
*/

// initialise the cg_entities structure - take into account the ghoul2 stl stuff in the active snap shots
void CG_Init_CG(void)
{
	memset(&cg, 0, sizeof cg);
}
//jk2 hud

static void CG_TransitionPermanent(void)
{
#endif
	centity_t* cent = cg_entities;

	cg_numpermanents = 0;
	for (int i = 0; i < MAX_GENTITIES; i++, cent++)
	{
		if (cgi_GetDefaultState(i, &cent->currentState))
		{
#ifdef SP_GAME
			cent->nextState = &cent->currentState;
#else
			cent->nextState = cent->currentState;
#endif
			VectorCopy(cent->currentState.origin, cent->lerpOrigin);
			VectorCopy(cent->currentState.angles, cent->lerpAngles);
			cent->currentValid = qtrue;

			cg_permanents[cg_numpermanents++] = cent;
		}
	}
}

#ifdef SP_GAME
/*
Ghoul2 Insert End
*/

/*
=================
CG_PreInit

Called when DLL loads (after subsystem restart, but before gamestate is received)
=================
*/
void CG_PreInit()
{
	CG_Init_CG();

	memset(&cgs, 0, sizeof cgs);
	iCGResetCount = 0;

	CG_RegisterCvars();

	//moved from CG_GameStateReceived because it's loaded sooner now
	CG_InitLocalEntities();

	CG_InitMarkPolys();
}

/*
=================
CG_Init

Called after every level change or subsystem restart
=================
*/
int cg_mediaEpoch = 0; // (cg_local.h)

void CG_Init(const int serverCommandSequence)
{
	cgs.serverCommandSequence = serverCommandSequence;
	cg_mediaEpoch++; // the renderer's handles are new from here on: statics that keep one register again
	CG_MDWheel_Reset();
	CG_ClothWindZonesReset();	// a new map or renderer: the pushers' wind zones are sent again (cg_clothFans)
	CG_ClothMapBlastUp(qtrue);	// the map's explosions may blow mesh cloth now (cg_clothMapExplosion)

	// Wall marks and local entities keep the renderer's shader handles. This also runs after vid_restart (the SP cgame is
	// not unloaded), where the new renderer - e.g. vanilla -> rend2 - numbers its shaders differently: marks made before
	// the switch were drawn with the old handles ("R_GetShaderByHandle: out of range hShader" every frame, or a wrong
	// shader). A level restart already clears them (CG_RestartLevel); start empty here too.
	CG_InitLocalEntities();
	CG_InitMarkPolys();

	cgi_Cvar_Set("cg_drawHUD", "1");

	// fonts...
	//
	cgs.media.charsetShader = cgi_R_RegisterShaderNoMip("gfx/2d/charsgrid_med");

	cgs.media.qhFontSmall = cgi_R_RegisterFont("ocr_a");
	cgs.media.qhFontMedium = cgi_R_RegisterFont("ergoec");

	cgs.media.whiteShader = cgi_R_RegisterShader("white");
	cgs.media.loadTick = cgi_R_RegisterShaderNoMip("gfx/hud/load_tick");
	cgs.media.loadTickCap = cgi_R_RegisterShaderNoMip("gfx/hud/load_tick_cap");
	cgs.media.load_SerenitySaberSystems = cgi_R_RegisterShaderNoMip("gfx/hud/load_SerenitySaberSystems");

	const char* force_icon_files[NUM_FORCE_POWERS] =
	{
		//icons matching enums forcePowers_t
		"gfx/mp/f_icon_lt_heal", //FP_HEAL,
		"gfx/mp/f_icon_levitation", //FP_LEVITATION,
		"gfx/mp/f_icon_speed", //FP_SPEED,
		"gfx/mp/f_icon_push", //FP_PUSH,
		"gfx/mp/f_icon_pull", //FP_PULL,
		"gfx/mp/f_icon_lt_telepathy", //FP_TELEPATHY,
		"gfx/mp/f_icon_dk_grip", //FP_GRIP,
		"gfx/mp/f_icon_dk_l1", //FP_LIGHTNING,
		"gfx/mp/f_icon_saber_throw", //FP_SABERTHROW
		"gfx/mp/f_icon_saber_defend", //FP_SABERDEFEND,
		"gfx/mp/f_icon_saber_attack", //FP_SABERATTACK,
		"gfx/mp/f_icon_dk_rage", //FP_RAGE,
		"gfx/mp/f_icon_lt_protect", //FP_PROTECT,
		"gfx/mp/f_icon_lt_absorb", //FP_ABSORB,
		"gfx/mp/f_icon_dk_drain", //FP_DRAIN,
		"gfx/mp/f_icon_sight", //FP_SEE,
		"gfx/mp/f_icon_lt_stasis", //FP_STASIS,
		"gfx/mp/f_icon_dk_destruction", //FP_DESTRUCTION,
		"gfx/mp/f_icon_lt_grasp", //FP_GRASP
		"gfx/mp/f_icon_repulse", //FP_REPULSE
		"gfx/mp/f_icon_lt_lightning_strike", //FP_LIGHTNING_STRIKE
		"gfx/mp/f_icon_dk_fear", //FP_FEAR
		"gfx/mp/f_icon_dk_deadlysight", //FP_DEADLYSIGHT
		"gfx/mp/f_icon_lt_blast", //FP_BLAST
		"gfx/mp/f_icon_dk_insanity", //FP_INSANITY,
		"gfx/mp/f_icon_lt_blinding", //FP_BLINDING,
		"gfx/mp/f_icon_dk_stasis", //FP_DARK_STASIS
		"gfx/mp/f_icon_lt_sjeprojection", //FP_PROJECTION (SJE's own icon)
	};

	// Precache inventory icons
	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (force_icon_files[i])
		{
			force_icons[i] = cgi_R_RegisterShaderNoMip(force_icon_files[i]);
			// the weapon wheel's dimmed copy (0 when shaders/md_wheelicons.shader is not installed)
			const char* base = strrchr(force_icon_files[i], '/');
			force_icons_off[i] = cgi_R_RegisterShaderNoMip(va("gfx/menus/weaponwheel/off/%s", base ? base + 1 : force_icon_files[i]));
		}
	}
	flame_force_icon = cgi_R_RegisterShaderNoMip("gfx/hud/i_icon_flame");

	CG_LoadHudMenu(); // load new hud stuff

	cgi_UI_Menu_OpenByName("loadscreen");

	//rww - Moved from CG_GameStateReceived (we don't want to clear perm ents)
	memset(cg_entities, 0, sizeof cg_entities);

	CG_TransitionPermanent();

	cg.loadLCARSStage = 0;

	CG_GameStateReceived();

	CG_InitConsoleCommands();

	CG_TrueViewInit();

	IT_LoadWeatherParms();

	cg.weaponPickupTextTime = 0;

	cg.missionInfoFlashTime = 0;
	cg.missionStatusShow = qfalse;

	cg.missionFailedScreen = qfalse; // Screen hasn't been opened.
	cgi_UI_MenuCloseAll(); // So the loadscreen menu will turn off just after the opening snapshot
}

/*
=================
CG_Shutdown

Called before every level change or subsystem restart
=================
*/
void CG_Shutdown()
{
	CG_ClothMapBlastUp(qfalse);	// the cgame stops: the game's explosions no longer blow mesh cloth through it
	in_camera = false;
	CG_MDWheel_Reset();
	FX_Free();
	CG_HolsterShutdown();
}

//// DEBUG STUFF
/*
-------------------------
CG_DrawNode
-------------------------
*/
void CG_DrawNode(vec3_t origin, const int type)
{
	localEntity_t* ex = CG_AllocLocalEntity();

	ex->leType = LE_SPRITE;
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 51;
	VectorCopy(origin, ex->refEntity.origin);

	ex->refEntity.customShader = cgi_R_RegisterShader("gfx/misc/nav_node");

	float scale = 16.0f;

	switch (type)
	{
	case NODE_NORMAL:
		ex->color[0] = 255;
		ex->color[1] = 255;
		ex->color[2] = 0;
		break;

	case NODE_FLOATING:
		ex->color[0] = 0;
		ex->color[1] = 255;
		ex->color[2] = 255;
		scale += 16.0f;
		break;

	case NODE_GOAL:
		ex->color[0] = 255;
		ex->color[1] = 0;
		ex->color[2] = 0;
		scale += 16.0f;
		break;

	case NODE_NAVGOAL:
		ex->color[0] = 0;
		ex->color[1] = 255;
		ex->color[2] = 0;
		break;
	default:;
	}

	ex->radius = scale;
}

/*
-------------------------
CG_DrawRadius
-------------------------
*/

void CG_DrawRadius(vec3_t origin, const unsigned int radius, const int type)
{
	localEntity_t* ex = CG_AllocLocalEntity();

	ex->leType = LE_QUAD;
	ex->radius = radius;
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 51;
	VectorCopy(origin, ex->refEntity.origin);

	ex->refEntity.customShader = cgi_R_RegisterShader("gfx/misc/nav_radius");

	switch (type)
	{
	case NODE_NORMAL:
		ex->color[0] = 255;
		ex->color[1] = 255;
		ex->color[2] = 0;
		break;

	case NODE_FLOATING:
		ex->color[0] = 0;
		ex->color[1] = 255;
		ex->color[2] = 255;
		break;

	case NODE_GOAL:
		ex->color[0] = 255;
		ex->color[1] = 0;
		ex->color[2] = 0;
		break;

	case NODE_NAVGOAL:
		ex->color[0] = 0;
		ex->color[1] = 255;
		ex->color[2] = 0;
		break;
	default:;
	}
}

/*
-------------------------
CG_DrawEdge
-------------------------
*/

void CG_DrawEdge(vec3_t start, vec3_t end, const int type)
{
	switch (type)
	{
		// NAVIGATION EDGES BETWEEN POINTS
		//=====================================
	case EDGE_NORMAL:
	{
		FX_AddLine(start, end, 4.0f, 0.5f, 0.5f, 51, cgi_R_RegisterShader("gfx/misc/nav_line"));
	}
	break;
	case EDGE_LARGE:
	{
		FX_AddLine(start, end, 15.0f, 0.5f, 0.5f, 51, cgi_R_RegisterShader("gfx/misc/nav_line"));
	}
	break;
	case EDGE_BLOCKED:
	{
		vec3_t color = { 255, 0, 0 }; // RED
		FX_AddLine(start, end, 4.0f, 0.5f, 0.5f, color, color, 51, cgi_R_RegisterShader("gfx/misc/nav_line"), 0);
	}
	break;
	case EDGE_FLY:
	{
		vec3_t color = { 0, 255, 255 }; // GREEN
		FX_AddLine(start, end, 4.0f, 0.5f, 0.5f, color, color, 51, cgi_R_RegisterShader("gfx/misc/nav_line"), 0);
	}
	break;
	case EDGE_JUMP:
	{
		vec3_t color = { 0, 0, 255 }; // BLUE
		FX_AddLine(start, end, 4.0f, 0.5f, 0.5f, color, color, 51, cgi_R_RegisterShader("gfx/misc/nav_line"), 0);
	}
	break;

	// EDGE NODES
	//=====================================
	case EDGE_NODE_NORMAL:
	{
		vec3_t color = { 155, 155, 155 };
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 151, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;
	case EDGE_NODE_FLOATING:
	{
		vec3_t color = { 155, 155, 0 };
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 151, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;
	case EDGE_NODE_GOAL:
	{
		vec3_t color = { 0, 0, 155 };
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 151, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;
	case EDGE_NODE_COMBAT:
	{
		vec3_t color = { 155, 0, 0 };
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 151, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;

	// NEAREST NAV
	//=====================================
	case EDGE_NEARESTVALID:
	{
		vec3_t color = { 155, 155, 155 }; // WHITE
		FX_AddLine(-1, start, end, 1.0f, 1.0f, 0, 1.0f, 1.0f, FX_ALPHA_LINEAR, color, color, 0, 51,
			cgi_R_RegisterShader("gfx/misc/whiteline2"), 0, 0);
	}
	break;

	case EDGE_NEARESTINVALID:
	{
		vec3_t color = { 155, 0, 0 }; // WHITE
		FX_AddLine(-1, start, end, 1.0f, 1.0f, 0, 1.0f, 1.0f, FX_ALPHA_LINEAR, color, color, 0, 51,
			cgi_R_RegisterShader("gfx/misc/whiteline2"), 0, 0);
	}
	break;

	// NEAREST NAV CELLS
	//=====================================
	case EDGE_CELL:
	{
		vec3_t color = { 155, 155, 155 }; // WHITE
		FX_AddLine(-1, start, end, 1.0f, 1.0f, 0, 1.0f, 1.0f, FX_ALPHA_LINEAR, color, color, 0, 51,
			cgi_R_RegisterShader("gfx/misc/whiteline2"), 0, 0);
	}
	break;
	case EDGE_CELL_EMPTY:
	{
		vec3_t color = { 255, 0, 0 }; // RED
		FX_AddLine(-1, start, end, 1.0f, 1.0f, 0, 1.0f, 1.0f, FX_ALPHA_LINEAR, color, color, 0, 51,
			cgi_R_RegisterShader("gfx/misc/whiteline2"), 0, 0);
	}
	break;

	// ACTOR PATHS
	//=============
	case EDGE_PATH:
	{
		vec3_t color = { 0, 0, 155 }; // WHITE
		FX_AddLine(start, end, 5.0f, 0.5f, 0.5f, color, color, 151, cgi_R_RegisterShader("gfx/misc/nav_arrow_new"), 0);
	}
	break;

	case EDGE_PATHBLOCKED:
	{
		vec3_t color = { 255, 0, 0 }; // RED
		FX_AddLine(start, end, 5.0f, 0.5f, 0.5f, color, color, 151, cgi_R_RegisterShader("gfx/misc/nav_arrow_new"), 0);
		break;
	}

	case EDGE_FOLLOWPOS:
	{
		vec3_t color = { 0, 255, 0 }; // GREEN
		FX_AddLine(start, end, 5.0f, 0.5f, 0.5f, color, color, 151, cgi_R_RegisterShader("gfx/misc/nav_arrow_new"), 0);
		break;
	}

	// STEERING
	//=====================================
	case EDGE_IMPACT_SAFE:
	{
		vec3_t color = { 155, 155, 155 }; // WHITE
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 151, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;
	case EDGE_IMPACT_POSSIBLE:
	{
		vec3_t color = { 255, 0, 0 }; // RED
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 151, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;
	case EDGE_VELOCITY:
	{
		vec3_t color = { 0, 255, 0 }; // GREEN
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 151, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;
	case EDGE_THRUST:
	{
		vec3_t color = { 0, 0, 255 }; // BLUE
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 151, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;

	// MISC Colored Lines
	//=====================================
	case EDGE_WHITE_ONESECOND:
	{
		vec3_t color = { 155, 155, 155 }; // WHITE
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 1051, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;
	case EDGE_WHITE_TWOSECOND:
	{
		vec3_t color = { 155, 155, 155 }; // WHITE
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 1051, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;
	case EDGE_RED_ONESECOND:
	{
		vec3_t color = { 255, 0, 0 }; // RED
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 2051, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;
	case EDGE_RED_TWOSECOND:
	{
		vec3_t color = { 255, 0, 0 }; // RED
		FX_AddLine(start, end, 1.0f, 1.0f, 1.0f, color, color, 2051, cgi_R_RegisterShader("gfx/misc/whiteline2"), 0);
	}
	break;

	default:
		break;
	}
}

//so shared code can get the local time depending on the side it's executed on
int BG_GetTime(void)
{
	return cg.time;
}

/*
-------------------------
CG_DrawCombatPoint
-------------------------
*/

void CG_DrawCombatPoint(vec3_t origin, int type)
{
	localEntity_t* ex = CG_AllocLocalEntity();

	ex->leType = LE_SPRITE;
	ex->startTime = cg.time;
	ex->radius = 8;
	ex->endTime = ex->startTime + 51;
	VectorCopy(origin, ex->refEntity.origin);

	ex->refEntity.customShader = cgi_R_RegisterShader("gfx/misc/nav_cpoint");

	ex->color[0] = 255;
	ex->color[1] = 0;
	ex->color[2] = 255;
}

/*
-------------------------
CG_DrawAlert
-------------------------
*/

void CG_DrawAlert(vec3_t origin, const float rating)
{
	vec3_t drawPos = {};

	VectorCopy(origin, drawPos);
	drawPos[2] += 48;

	vec3_t startRGB{};

	//Fades from green at 0, to red at 1
	startRGB[0] = rating;
	startRGB[1] = 1 - rating;
	startRGB[2] = 0;

	FX_AddSprite(drawPos, nullptr, nullptr, 16, 1.0f, 1.0f, startRGB, startRGB, 0, 0, 50, cgs.media.whiteShader);
}

constexpr auto MAX_MENUDEFFILE = 8192;

//
// ==============================
// new hud stuff ( mission pack )
// ==============================
//
static qboolean CG_Asset_Parse(const char** p)
{
	const char* tempStr = nullptr;
	int pointSize = 0;

	const char* token = COM_ParseExt(p, qtrue);

	if (!token)
	{
		return qfalse;
	}

	if (Q_stricmp(token, "{") != 0)
	{
		return qfalse;
	}

	while (true)
	{
		token = COM_ParseExt(p, qtrue);
		if (!token)
		{
			return qfalse;
		}

		if (Q_stricmp(token, "}") == 0)
		{
			return qtrue;
		}

		// font
		if (Q_stricmp(token, "font") == 0)
		{
			/*
						int pointSize;

						cgi_UI_Parse_String(tempStr);
						cgi_UI_Parse_Int(&pointSize);

						if (!tempStr || !pointSize)
						{
							return qfalse;
						}
			*/
			//			cgDC.registerFont(tempStr, pointSize, &cgDC.Assets.textFont);
			continue;
		}

		// smallFont
		if (Q_stricmp(token, "smallFont") == 0)
		{
			if (!COM_ParseString(p, &tempStr) || !COM_ParseInt(p, &pointSize))
			{
				return qfalse;
			}
			//			cgDC.registerFont(tempStr, pointSize, &cgDC.Assets.smallFont);
			continue;
		}

		// smallFont - because the HUD file needs it for MP.
		if (Q_stricmp(token, "small2Font") == 0)
		{
			if (!COM_ParseString(p, &tempStr) || !COM_ParseInt(p, &pointSize))
			{
				return qfalse;
			}
			//			cgDC.registerFont(tempStr, pointSize, &cgDC.Assets.smallFont);
			continue;
		}

		// font
		if (Q_stricmp(token, "bigfont") == 0)
		{
			int point_size = 0;
			if (!COM_ParseString(p, &tempStr) || !COM_ParseInt(p, &point_size))
			{
				return qfalse;
			}
			//			cgDC.registerFont(tempStr, pointSize, &cgDC.Assets.bigFont);
			continue;
		}

		// gradientbar
		if (Q_stricmp(token, "gradientbar") == 0)
		{
			if (!COM_ParseString(p, &tempStr))
			{
				return qfalse;
			}
			//			cgDC.Assets.gradientBar = trap_R_RegisterShaderNoMip(tempStr);
			continue;
		}

		// enterMenuSound
		if (Q_stricmp(token, "menuEnterSound") == 0)
		{
			if (!COM_ParseString(p, &tempStr))
			{
				return qfalse;
			}
			//			cgDC.Assets.menuEnterSound = trap_S_RegisterSound( tempStr );
			continue;
		}

		// exitMenuSound
		if (Q_stricmp(token, "menuExitSound") == 0)
		{
			if (!COM_ParseString(p, &tempStr))
			{
				return qfalse;
			}
			//			cgDC.Assets.menuExitSound = trap_S_RegisterSound( tempStr );
			continue;
		}

		// itemFocusSound
		if (Q_stricmp(token, "itemFocusSound") == 0)
		{
			if (!COM_ParseString(p, &tempStr))
			{
				return qfalse;
			}
			//			cgDC.Assets.itemFocusSound = trap_S_RegisterSound( tempStr );
			continue;
		}

		// menuBuzzSound
		if (Q_stricmp(token, "menuBuzzSound") == 0)
		{
			if (!COM_ParseString(p, &tempStr))
			{
				return qfalse;
			}
			//			cgDC.Assets.menuBuzzSound = trap_S_RegisterSound( tempStr );
			continue;
		}

		if (Q_stricmp(token, "cursor") == 0)
		{
			//			if (!COM_ParseString(p, &cgDC.Assets.cursorStr))
			//			{
			//				return qfalse;
			//			}
			//			cgDC.Assets.cursor = trap_R_RegisterShaderNoMip( cgDC.Assets.cursorStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_katarn") == 0)
		{
			//			if (!COM_ParseString(p, &cgDC.Assets.cursorStr))
			//			{
			//				return qfalse;
			//			}
			//			cgDC.Assets.cursor_katarn = trap_R_RegisterShaderNoMip( cgDC.Assets.cursorStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_kylo") == 0)
		{
			//			if (!COM_ParseString(p, &cgDC.Assets.cursorStr))
			//			{
			//				return qfalse;
			//			}
			//			cgDC.Assets.cursor_kylo = trap_R_RegisterShaderNoMip( cgDC.Assets.cursorStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_luke") == 0)
		{
			//			if (!COM_ParseString(p, &cgDC.Assets.cursorStr))
			//			{
			//				return qfalse;
			//			}
			//			cgDC.Assets.cursor_luke = trap_R_RegisterShaderNoMip( cgDC.Assets.cursorStr);
			continue;
		}

		if (Q_stricmp(token, "fadeClamp") == 0)
		{
			//			if (!COM_ParseFloat(p, &cgDC.Assets.fadeClamp))
			//			{
			//				return qfalse;
			//			}
			continue;
		}

		if (Q_stricmp(token, "fadeCycle") == 0)
		{
			//			if (!COM_ParseInt(p, &cgDC.Assets.fadeCycle))
			//			{
			//				return qfalse;
			//			}
			continue;
		}

		if (Q_stricmp(token, "fadeAmount") == 0)
		{
			//			if (!COM_ParseFloat(p, &cgDC.Assets.fadeAmount))
			//			{
			//				return qfalse;
			//			}
			continue;
		}

		if (Q_stricmp(token, "shadowX") == 0)
		{
			//			if (!COM_ParseFloat(p, &cgDC.Assets.shadowX))
			//			{
			//				return qfalse;
			//			}
			continue;
		}

		if (Q_stricmp(token, "shadowY") == 0)
		{
			//			if (!COM_ParseFloat(p, &cgDC.Assets.shadowY))
			//			{
			//				return qfalse;
			//			}
			continue;
		}

		if (Q_stricmp(token, "shadowColor") == 0)
		{
		}
	}
}

void cgi_UI_EndParseSession(char* buf);

/*
=================
CG_ParseMenu();
=================
*/
static void CG_ParseMenu(const char* menuFile)
{
	char* token = nullptr;
	char* buf = nullptr;

	//Com_Printf("Parsing menu file:%s\n", menuFile);

	int result = cgi_UI_StartParseSession(const_cast<char*>(menuFile), &buf);

	if (!result)
	{
		Com_Printf("Unable to load hud menu file:%s. Using default ui/testhud.menu.\n", menuFile);
		result = cgi_UI_StartParseSession("ui/testhud.menu", &buf);
		if (!result)
		{
			Com_Printf("Unable to load default ui/testhud.menu.\n");
			cgi_UI_EndParseSession(buf);
			return;
		}
	}

	char* p = buf;
	while (true)
	{
		cgi_UI_ParseExt(&token);

		if (!*token) // All done?
		{
			break;
		}

		//if ( Q_stricmp( token, "{" ) ) {
		//	Com_Printf( "Missing { in menu file\n" );
		//	break;
		//}

		//if ( menuCount == MAX_MENUS ) {
		//	Com_Printf( "Too many menus!\n" );
		//	break;
		//}

		//		if ( *token == '}' )
		//		{
		//			break;
		//		}

		if (Q_stricmp(token, "assetGlobalDef") == 0)
		{
			/*
			if (CG_Asset_Parse(handle))
			{
				continue;
			}
			else
			{
				break;
			}
			*/
		}

		if (Q_stricmp(token, "menudef") == 0)
		{
			// start a new menu
			cgi_UI_Menu_New(p);
		}
	}

	cgi_UI_EndParseSession(buf);
}
#else
static void CG_DestroyAllGhoul2(void);

/*
=================
CG_Shutdown

Called before every level change or subsystem restart
=================
*/
void CG_Shutdown(void)
{
	CG_MDWheel_Reset();
	CG_MapStaticsRestore(); // (the brushes of the map's crates this client took out come back)
	CG_MapCratesRestore(); // (... and of its big crates of brushes)
	BG_ClearAnimsets(); //free all dynamic allocations made through the engine

	CG_DestroyAllGhoul2();

	//	Com_Printf("... FX System Cleanup\n");
	trap->FX_FreeSystem();
	trap->ROFF_Clean();

	//reset weather
	trap->RE_WorldEffectCommand("die");

	UI_CleanupGhoul2();
	//If there was any ghoul2 stuff in our side of the shared ui code, then remove it now.

	// some mods may need to do cleanup work here,
	// like closing files or archiving session data
}

//========================================================================

//so shared code can get the local time depending on the side it's executed on
int BG_GetTime(void)
{
	return cg.time;
}

static char* CG_GetMenuBuffer(const char* filename)
{
	fileHandle_t f = 0;
	static char buf[MAX_MENUFILE];

	const int len = trap->FS_Open(filename, &f, FS_READ);
	if (!f)
	{
		trap->Print(S_COLOR_RED "menu file not found: %s, using default\n", filename);
		return NULL;
	}
	if (len >= MAX_MENUFILE)
	{
		trap->Print(S_COLOR_RED "menu file too large: %s is %i, max allowed is %i\n", filename, len, MAX_MENUFILE);
		trap->FS_Close(f);
		return NULL;
	}

	trap->FS_Read(buf, len, f);
	buf[len] = 0;
	trap->FS_Close(f);

	return buf;
}

//
// ==============================
// new hud stuff ( mission pack )
// ==============================
//
static qboolean CG_Asset_Parse(const int p)
{
	pc_token_t token = { 0 };

	if (!trap->PC_ReadToken(p, &token))
		return qfalse;
	if (Q_stricmp(token.string, "{") != 0)
	{
		return qfalse;
	}

	while (1)
	{
		if (!trap->PC_ReadToken(p, &token))
			return qfalse;

		if (Q_stricmp(token.string, "}") == 0)
		{
			return qtrue;
		}

		// font
		if (Q_stricmp(token.string, "font") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(p, &token) || !PC_Int_Parse(p, &pointSize))
			{
				return qfalse;
			}

			//			cgDC.registerFont(token.string, pointSize, &cgDC.Assets.textFont);
			cgDC.Assets.qhMediumFont = cgDC.RegisterFont(token.string);
			continue;
		}

		// smallFont
		if (Q_stricmp(token.string, "smallFont") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(p, &token) || !PC_Int_Parse(p, &pointSize))
			{
				return qfalse;
			}
			//			cgDC.registerFont(token.string, pointSize, &cgDC.Assets.smallFont);
			cgDC.Assets.qhSmallFont = cgDC.RegisterFont(token.string);
			continue;
		}

		// smallFont
		if (Q_stricmp(token.string, "small2Font") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(p, &token) || !PC_Int_Parse(p, &pointSize))
			{
				return qfalse;
			}
			//			cgDC.registerFont(token.string, pointSize, &cgDC.Assets.smallFont);
			cgDC.Assets.qhSmall2Font = cgDC.RegisterFont(token.string);
			continue;
		}

		// font
		if (Q_stricmp(token.string, "bigfont") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(p, &token) || !PC_Int_Parse(p, &pointSize))
			{
				return qfalse;
			}
			//			cgDC.registerFont(token.string, pointSize, &cgDC.Assets.bigFont);
			cgDC.Assets.qhBigFont = cgDC.RegisterFont(token.string);
			continue;
		}

		// gradientbar
		if (Q_stricmp(token.string, "gradientbar") == 0)
		{
			if (!trap->PC_ReadToken(p, &token))
			{
				return qfalse;
			}
			cgDC.Assets.gradientBar = trap->R_RegisterShaderNoMip(token.string);
			continue;
		}

		// enterMenuSound
		if (Q_stricmp(token.string, "menuEnterSound") == 0)
		{
			if (!trap->PC_ReadToken(p, &token))
			{
				return qfalse;
			}
			cgDC.Assets.menuEnterSound = trap->S_RegisterSound(token.string);
			continue;
		}

		// exitMenuSound
		if (Q_stricmp(token.string, "menuExitSound") == 0)
		{
			if (!trap->PC_ReadToken(p, &token))
			{
				return qfalse;
			}
			cgDC.Assets.menuExitSound = trap->S_RegisterSound(token.string);
			continue;
		}

		// itemFocusSound
		if (Q_stricmp(token.string, "itemFocusSound") == 0)
		{
			if (!trap->PC_ReadToken(p, &token))
			{
				return qfalse;
			}
			cgDC.Assets.itemFocusSound = trap->S_RegisterSound(token.string);
			continue;
		}

		// menuBuzzSound
		if (Q_stricmp(token.string, "menuBuzzSound") == 0)
		{
			if (!trap->PC_ReadToken(p, &token))
			{
				return qfalse;
			}
			cgDC.Assets.menuBuzzSound = trap->S_RegisterSound(token.string);
			continue;
		}

		if (Q_stricmp(token.string, "cursor") == 0)
		{
			if (!PC_String_Parse(p, &cgDC.Assets.cursorStr))
			{
				return qfalse;
			}
			cgDC.Assets.cursor = trap->R_RegisterShaderNoMip(cgDC.Assets.cursorStr);
			continue;
		}

		if (Q_stricmp(token.string, "fadeClamp") == 0)
		{
			if (!PC_Float_Parse(p, &cgDC.Assets.fadeClamp))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "fadeCycle") == 0)
		{
			if (!PC_Int_Parse(p, &cgDC.Assets.fadeCycle))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "fadeAmount") == 0)
		{
			if (!PC_Float_Parse(p, &cgDC.Assets.fadeAmount))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "shadowX") == 0)
		{
			if (!PC_Float_Parse(p, &cgDC.Assets.shadowX))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "shadowY") == 0)
		{
			if (!PC_Float_Parse(p, &cgDC.Assets.shadowY))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "shadowColor") == 0)
		{
			if (!PC_Color_Parse(p, &cgDC.Assets.shadowColor))
			{
				return qfalse;
			}
			cgDC.Assets.shadowFadeClamp = cgDC.Assets.shadowColor[3];
		}
	}
}

static void CG_ParseMenu(const char* menuFile)
{
	pc_token_t token = { 0 };

	int result = trap->PC_LoadSource(menuFile);
	if (!result)
		result = trap->PC_LoadSource("ui/testhud.menu");
	if (!result)
		return;

	while (1)
	{
		if (!trap->PC_ReadToken(result, &token))
		{
			break;
		}

		if (token.string[0] == '}')
		{
			break;
		}

		if (Q_stricmp(token.string, "assetGlobalDef") == 0)
		{
			if (CG_Asset_Parse(result))
			{
				continue;
			}
			break;
		}

		if (Q_stricmp(token.string, "menudef") == 0)
		{
			// start a new menu
			Menu_New(result);
		}
	}
	trap->PC_FreeSource(result);
}
#endif

/*
=================
CG_Load_Menu();

=================
*/
static qboolean CG_Load_Menu(const char** p)
{
	const char* token = COM_ParseExt(p, qtrue);

	if (token[0] != '{')
	{
		return qfalse;
	}

#ifdef SP_GAME
	while (true)
	{
#else
	while (1)
	{
#endif
		token = COM_ParseExt(p, qtrue);

		if (Q_stricmp(token, "}") == 0)
		{
			return qtrue;
		}

		if (!token || token[0] == 0)
		{
			return qfalse;
		}

		CG_ParseMenu(token);
	}
}

#ifdef SP_GAME
/*
=================
CG_LoadMenus();

=================
*/
void CG_LoadMenus(const char* menuFile)
{
	const char* p = nullptr;
	fileHandle_t f = 0;
	char buf[MAX_MENUDEFFILE] = {};

	int len = cgi_FS_FOpenFile(menuFile, &f, FS_READ);

	if (!f)
	{
		if (Q_isanumber(menuFile))
		{
			CG_Printf(S_COLOR_GREEN "hud menu file skipped, using default\n");
		}
		else
		{
			CG_Printf(S_COLOR_YELLOW "hud menu file not found: %s, using default\n", menuFile);
#else
static qboolean CG_OwnerDrawHandleKey(int ownerDraw, int flags, float* special, int key)
{
	return qfalse;
}

static int CG_FeederCount(const float feederID)
{
	int i = 0;
	int count = 0;
	if (feederID == FEEDER_REDTEAM_LIST)
	{
		for (i = 0; i < cg.numScores; i++)
		{
			if (cg.scores[i].team == TEAM_RED)
			{
				count++;
			}
		}
	}
	else if (feederID == FEEDER_BLUETEAM_LIST)
	{
		for (i = 0; i < cg.numScores; i++)
		{
			if (cg.scores[i].team == TEAM_BLUE)
			{
				count++;
			}
		}
	}
	else if (feederID == FEEDER_SCOREBOARD)
	{
		return cg.numScores;
	}
	return count;
}

void CG_SetScoreSelection(void* p)
{
	menuDef_t* menu = p;
	const playerState_t* ps = &cg.snap->ps;
	int i = 0, blue = 0;
	int red = blue = 0;
	for (i = 0; i < cg.numScores; i++)
	{
		if (cg.scores[i].team == TEAM_RED)
		{
			red++;
		}
		else if (cg.scores[i].team == TEAM_BLUE)
		{
			blue++;
		}
		if (ps->clientNum == cg.scores[i].client)
		{
			cg.selectedScore = i;
		}
	}

	if (menu == NULL)
	{
		// just interested in setting the selected score
		return;
	}

	if (cgs.gametype >= GT_TEAM)
	{
		int feeder = FEEDER_REDTEAM_LIST;
		i = red;
		if (cg.scores[cg.selectedScore].team == TEAM_BLUE)
		{
			feeder = FEEDER_BLUETEAM_LIST;
			i = blue;
		}
		Menu_SetFeederSelection(menu, feeder, i, NULL);
	}
	else
	{
		Menu_SetFeederSelection(menu, FEEDER_SCOREBOARD, cg.selectedScore, NULL);
	}
}

// FIXME: might need to cache this info
static clientInfo_t* CG_InfoFromScoreIndex(const int index, const int team, int* scoreIndex)
{
	if (cgs.gametype >= GT_TEAM)
	{
		int count = 0;
		for (int i = 0; i < cg.numScores; i++)
		{
			if (cg.scores[i].team == team)
			{
				if (count == index)
				{
					*scoreIndex = i;
					return &cgs.clientinfo[cg.scores[i].client];
				}
				count++;
			}
		}
	}
	*scoreIndex = index;
	return &cgs.clientinfo[cg.scores[index].client];
}

static const char* CG_FeederItemText(const float feederID, const int index, const int column,
	qhandle_t* handle1, qhandle_t* handle2, qhandle_t* handle3)
{
	int scoreIndex = 0;
	int team = -1;

	*handle1 = *handle2 = *handle3 = -1;

	if (feederID == FEEDER_REDTEAM_LIST)
	{
		team = TEAM_RED;
	}
	else if (feederID == FEEDER_BLUETEAM_LIST)
	{
		team = TEAM_BLUE;
	}

	const clientInfo_t* info = CG_InfoFromScoreIndex(index, team, &scoreIndex);
	const score_t* sp = &cg.scores[scoreIndex];

	if (info && info->infoValid)
	{
		gitem_t* item = NULL;
		switch (column)
		{
		case 0:
			if (info->powerups & 1 << PW_NEUTRALFLAG)
			{
				item = BG_FindItemForPowerup(PW_NEUTRALFLAG);
				*handle1 = cg_items[ITEM_INDEX(item)].icon;
			}
			else if (info->powerups & 1 << PW_REDFLAG)
			{
				item = BG_FindItemForPowerup(PW_REDFLAG);
				*handle1 = cg_items[ITEM_INDEX(item)].icon;
			}
			else if (info->powerups & 1 << PW_BLUEFLAG)
			{
				item = BG_FindItemForPowerup(PW_BLUEFLAG);
				*handle1 = cg_items[ITEM_INDEX(item)].icon;
			}
			else
			{
				/*
				if ( info->botSkill > 0 && info->botSkill <= 5 ) {
					*handle1 = cgs.media.botSkillShaders[ info->botSkill - 1 ];
				} else if ( info->handicap < 100 ) {
				return va("%i", info->handicap );
				}
				*/
			}
			break;
		case 1:
		{
			if (team == -1)
			{
				return "";
			}
			*handle1 = CG_StatusHandle(info->teamTask);
		}
		break;
		case 2:
			if (cg.snap->ps.stats[STAT_CLIENTS_READY] & 1 << sp->client)
			{
				return "Ready";
			}
			if (team == -1)
			{
				if (cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL)
				{
					return va("%i/%i", info->wins, info->losses);
				}
				if (info->infoValid && info->team == TEAM_SPECTATOR)
				{
					return "Spectator";
				}
				return "";
			}
			if (info->teamLeader)
			{
				return "Leader";
			}
			break;
		case 3:
			return info->name;
		case 4:
			return va("%i", info->score);
		case 5:
			return va("%4i", sp->time);
		case 6:
			if (sp->ping == -1)
			{
				return "connecting";
			}
			return va("%4i", sp->ping);
		default:;
		}
	}

	return "";
}

static qhandle_t CG_FeederItemImage(float feederID, int index)
{
	return 0;
}

static qboolean CG_FeederSelection(const float feederID, const int index, itemDef_t* item)
{
	if (cgs.gametype >= GT_TEAM)
	{
		const int team = feederID == FEEDER_REDTEAM_LIST ? TEAM_RED : TEAM_BLUE;
		int count = 0;
		for (int i = 0; i < cg.numScores; i++)
		{
			if (cg.scores[i].team == team)
			{
				if (index == count)
				{
					cg.selectedScore = i;
				}
				count++;
			}
		}
	}
	else
	{
		cg.selectedScore = index;
	}

	return qtrue;
}

static float CG_Cvar_Get(const char* cvar)
{
	char buff[128] = { 0 };
	trap->Cvar_VariableStringBuffer(cvar, buff, sizeof buff);
	return atof(buff);
}

static void CG_Text_PaintWithCursor(const float x, const float y, const float scale, vec4_t color, const char* text, int cursorPos, char cursor,
	const int limit, const int style, const int i_menu_font)
{
	CG_Text_Paint(x, y, scale, color, text, 0, limit, style, i_menu_font);
}

static int CG_OwnerDrawWidth(const int ownerDraw, const float scale)
{
	switch (ownerDraw)
	{
	case CG_GAME_TYPE:
		return CG_Text_Width(BG_GetGametypeString(cgs.gametype), scale, FONT_MEDIUM);
	case CG_GAME_STATUS:
		return CG_Text_Width(CG_GetGameStatusText(), scale, FONT_MEDIUM);
	case CG_KILLER:
		return CG_Text_Width(CG_GetKillerText(), scale, FONT_MEDIUM);
	case CG_RED_NAME:
		return CG_Text_Width(DEFAULT_REDTEAM_NAME/*cg_redTeamName.string*/, scale, FONT_MEDIUM);
	case CG_BLUE_NAME:
		return CG_Text_Width(DEFAULT_BLUETEAM_NAME/*cg_blueTeamName.string*/, scale, FONT_MEDIUM);
	default:;
	}
	return 0;
}

static int CG_PlayCinematic(const char* name, const float x, const float y, const float w, const float h)
{
	return trap->CIN_PlayCinematic(name, x, y, w, h, CIN_loop);
}

static void CG_StopCinematic(const int handle)
{
	trap->CIN_StopCinematic(handle);
}

static void CG_DrawCinematic(const int handle, const float x, const float y, const float w, const float h)
{
	trap->CIN_SetExtents(handle, x, y, w, h);
	trap->CIN_DrawCinematic(handle);
}

static void CG_RunCinematicFrame(const int handle)
{
	trap->CIN_RunCinematic(handle);
}

/*
=================
CG_LoadMenus();

=================
*/
void CG_LoadMenus(const char* menuFile)
{
	fileHandle_t f = 0;
	int          len = 0;
	const char* p = NULL;

	// Local static buffer for menu file contents
	static char buf[MAX_MENUDEFFILE];

	// ------------------------------------------------------------
	// 1. Try to load the requested menu file
	// ------------------------------------------------------------
	len = trap->FS_Open(menuFile, &f, FS_READ);

	if (len <= 0 || f == 0)
	{
		if (Q_isanumber(menuFile))
		{
			trap->Print(S_COLOR_GREEN "hud menu file skipped, using default\n");
		}
		else
		{
			trap->Print(S_COLOR_YELLOW "hud menu file not found: %s, using default\n", menuFile);
#endif
		}

		len = cgi_FS_FOpenFile("ui/sje-hud.txt", &f, FS_READ);
#ifdef SP_GAME
		if (!f)
		{
			cgi_Error(S_COLOR_RED "default menu file not found: ui/sje-hud.txt, unable to continue!\n");
#else
		if (len <= 0 || f == 0)
		{
			trap->Error(ERR_DROP,
				S_COLOR_RED "default hud menu file not found: ui/sje-hud.txt, unable to continue!");
#endif
		}
	}

	// ------------------------------------------------------------
	// 2. Validate file size
	// ------------------------------------------------------------
	if (len >= MAX_MENUDEFFILE)
	{
		cgi_FS_FCloseFile(f);
#ifdef SP_GAME
		cgi_Error(
			va(S_COLOR_RED "menu file too large: %s is %i, max allowed is %i", menuFile, len, MAX_MENUDEFFILE));
		return;
	}

	cgi_FS_Read(buf, len, f);
	buf[len] = 0;
	cgi_FS_FCloseFile(f);

	p = buf;

	COM_BeginParseSession();
	while (true)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		if (!token || token[0] == 0 || token[0] == '}')
		{
			break;
		}

		if (Q_stricmp(token, "}") == 0)
		{
#else
		trap->Error(ERR_DROP,
			S_COLOR_RED "menu file too large: %s is %i bytes, max allowed is %i",
			menuFile, len, MAX_MENUDEFFILE);
	}

	// ------------------------------------------------------------
	// 3. Read file into buffer (safe, clamped)
	// ------------------------------------------------------------
	const int readSize = (len < MAX_MENUDEFFILE - 1) ? len : (MAX_MENUDEFFILE - 1);

	trap->FS_Read(buf, readSize, f);
	buf[readSize] = '\0';  // Proper null terminator

	trap->FS_Close(f);

	p = buf;

	// ------------------------------------------------------------
	// 4. Parse menu definitions
	// ------------------------------------------------------------
	COM_BeginParseSession("CG_LoadMenus");

	while (qtrue)
	{
		const char* token = COM_ParseExt(&p, qtrue);

		if (!token || token[0] == '\0')
		{
			break;
		}

		if (token[0] == '}' || Q_stricmp(token, "}") == 0)
		{
#endif
			break;
		}

		if (Q_stricmp(token, "loadmenu") == 0)
		{
#ifdef SP_GAME
			if (CG_Load_Menu(&p))
			{
				continue;
			}
			break;
		}
	}
	COM_EndParseSession();
}

/*
=================
CG_LoadHudMenu();

=================
*/
void CG_LoadHudMenu()
{
#else
			if (CG_Load_Menu(&p) == qtrue)
			{
				continue;
			}

			break;
		}
	}
}

/*
=================
CG_LoadHudMenu();

=================
*/
void CG_LoadHudMenu()
{
	cgDC.registerShaderNoMip = trap->R_RegisterShaderNoMip;
	cgDC.setColor = trap->R_SetColor;
	cgDC.drawHandlePic = &CG_DrawPic;
	cgDC.drawStretchPic = trap->R_DrawStretchPic;
	cgDC.drawText = &CG_Text_Paint;
	cgDC.textWidth = &CG_Text_Width;
	cgDC.textHeight = &CG_Text_Height;
	cgDC.registerModel = trap->R_RegisterModel;
	cgDC.modelBounds = trap->R_ModelBounds;
	cgDC.fillRect = &CG_FillRect;
	cgDC.drawRect = &CG_DrawRect;
	cgDC.drawSides = &CG_DrawSides;
	cgDC.drawTopBottom = &CG_DrawTopBottom;
	cgDC.clearScene = trap->R_ClearScene;
	cgDC.addRefEntityToScene = trap->R_AddRefEntityToScene;
	cgDC.renderScene = trap->R_RenderScene;
	cgDC.RegisterFont = trap->R_RegisterFont;
	cgDC.Font_StrLenPixels = trap->R_Font_StrLenPixels;
	cgDC.Font_StrLenChars = trap->R_Font_StrLenChars;
	cgDC.Font_HeightPixels = trap->R_Font_HeightPixels;
	cgDC.Font_DrawString = trap->R_Font_DrawString;
	cgDC.Language_IsAsian = trap->R_Language_IsAsian;
	cgDC.Language_UsesSpaces = trap->R_Language_UsesSpaces;
	cgDC.AnyLanguage_ReadCharFromString = trap->R_AnyLanguage_ReadCharFromString;
	cgDC.ownerDrawItem = &CG_OwnerDraw;
	cgDC.getValue = &CG_GetValue;
	cgDC.ownerDrawVisible = &CG_OwnerDrawVisible;
	cgDC.runScript = &CG_RunMenuScript;
	cgDC.deferScript = &CG_DeferMenuScript;
	cgDC.getTeamColor = &CG_GetTeamColor;
	cgDC.setCVar = trap->Cvar_Set;
	cgDC.getCVarString = trap->Cvar_VariableStringBuffer;
	cgDC.getCVarValue = CG_Cvar_Get;
	cgDC.drawTextWithCursor = &CG_Text_PaintWithCursor;
	cgDC.startLocalSound = trap->S_StartLocalSound;
	cgDC.ownerDrawHandleKey = &CG_OwnerDrawHandleKey;
	cgDC.feederCount = &CG_FeederCount;
	cgDC.feederItemImage = &CG_FeederItemImage;
	cgDC.feederItemText = &CG_FeederItemText;
	cgDC.feederSelection = &CG_FeederSelection;
	cgDC.Error = Com_Error;
	cgDC.Print = Com_Printf;
	cgDC.ownerDrawWidth = &CG_OwnerDrawWidth;
	cgDC.registerSound = trap->S_RegisterSound;
	cgDC.startBackgroundTrack = trap->S_StartBackgroundTrack;
	cgDC.stopBackgroundTrack = trap->S_StopBackgroundTrack;
	cgDC.playCinematic = &CG_PlayCinematic;
	cgDC.stopCinematic = &CG_StopCinematic;
	cgDC.drawCinematic = &CG_DrawCinematic;
	cgDC.runCinematicFrame = &CG_RunCinematicFrame;
	cgDC.ext.Font_StrLenPixels = trap->ext.R_Font_StrLenPixels;

	Init_Display(&cgDC);

	Menu_Reset();
#endif
	const char* hudSet = cg_hudFiles.string;
	if (hudSet[0] == '\0')
	{
		hudSet = "ui/sje-hud.txt";
	}

	CG_LoadMenus(hudSet);
}

#ifdef SP_GAME
/*
==============================================================================

INVENTORY SELECTION

==============================================================================
*/

/*
===============
CG_InventorySelectable
===============
*/
static qboolean CG_InventorySelectable(const int index)
{
	if (cg.snap->ps.inventory[index]) // Is there any in the inventory?
	{
		return qtrue;
	}

	return qfalse;
}

/*
===============
SetInventoryTime
===============
*/
static void SetInventoryTime()
{
	if (cg.weaponSelectTime + WEAPON_SELECT_TIME > cg.time ||
		// The Weapon HUD was currently active to just swap it out with Force HUD
		cg.forcepowerSelectTime + WEAPON_SELECT_TIME > cg.time)
		// The Force HUD was currently active to just swap it out with Force HUD
	{
		cg.weaponSelectTime = 0;
		cg.forcepowerSelectTime = 0;
		cg.inventorySelectTime = cg.time + 130.0f;
	}
	else
	{
		cg.inventorySelectTime = cg.time;
	}
}

/*
===============
CG_DPPrevInventory_f
===============
*/
void CG_DPPrevInventory_f()
{
	if (!cg.snap)
	{
		return;
	}

	const int original = cg.DataPadInventorySelect;

	for (int i = 0; i < INV_MAX; i++)
	{
		cg.DataPadInventorySelect--;

		if (cg.DataPadInventorySelect < INV_ELECTROBINOCULARS || cg.DataPadInventorySelect >= INV_MAX)
		{
			cg.DataPadInventorySelect = INV_MAX - 1;
		}

		if (CG_InventorySelectable(cg.DataPadInventorySelect))
		{
			return;
		}
	}

	cg.DataPadInventorySelect = original;
}

/*
===============
CG_DPNextInventory_f
===============
*/
void CG_DPNextInventory_f()
{
	if (!cg.snap)
	{
		return;
	}

	const int original = cg.DataPadInventorySelect;

	for (int i = 0; i < INV_MAX; i++)
	{
		cg.DataPadInventorySelect++;

		if (cg.DataPadInventorySelect < INV_ELECTROBINOCULARS || cg.DataPadInventorySelect >= INV_MAX)
		{
			cg.DataPadInventorySelect = INV_ELECTROBINOCULARS;
		}

		if (CG_InventorySelectable(cg.DataPadInventorySelect) && inv_icons[cg.DataPadInventorySelect])
		{
			return;
		}
	}

	cg.DataPadInventorySelect = original;
}

/*
===============
CG_NextInventory_f
===============
*/
void cg_next_inventory_f()
{
	if (!cg.snap)
	{
		return;
	}

	// The first time it's been hit so just show inventory but don't advance in inventory.
	const float* color = CG_FadeColor(cg.inventorySelectTime, WEAPON_SELECT_TIME);
	if (!color)
	{
		SetInventoryTime();
		return;
	}

	const int original = cg.inventorySelect;

	for (int i = 0; i < INV_MAX; i++)
	{
		cg.inventorySelect++;

		if (cg.inventorySelect < INV_ELECTROBINOCULARS || cg.inventorySelect >= INV_MAX)
		{
			if (cg_entities[0].gent->s.weapon == WP_DROIDEKA)
			{
				cg.inventorySelect = INV_BARRIER;
			}
			else
			{
				cg.inventorySelect = INV_ELECTROBINOCULARS;
			}
		}

		if (CG_InventorySelectable(cg.inventorySelect) && inv_icons[cg.inventorySelect])
		{
			G_StartNextItemEffect(cg_entities[0].gent, MEF_NO_SPIN, 700, 0.3f, 0);
			cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.selectSound2);
			SetInventoryTime();
			return;
		}
	}

	cg.inventorySelect = original;
}

/*
===============
CG_PrevInventory_f
===============
*/
void cg_prev_inventory_f()
{
	if (!cg.snap)
	{
		return;
	}

	// The first time it's been hit so just show inventory but don't advance in inventory.
	const float* color = CG_FadeColor(cg.inventorySelectTime, WEAPON_SELECT_TIME);
	if (!color)
	{
		SetInventoryTime();
		return;
	}

	for (constexpr int i = 0; i < INV_MAX;)
	{
		cg.inventorySelect--;

		if (cg.inventorySelect < INV_ELECTROBINOCULARS || cg.inventorySelect >= INV_MAX)
		{
			if (cg_entities[0].gent->s.weapon == WP_DROIDEKA)
			{
				cg.inventorySelect = INV_BARRIER;
			}
			else
			{
				cg.inventorySelect = INV_MAX - 1;
			}
		}

		if (CG_InventorySelectable(cg.inventorySelect) && inv_icons[cg.inventorySelect])
		{
			G_StartNextItemEffect(cg_entities[0].gent, MEF_NO_SPIN, 700, 0.3f, 0);
			cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.selectSound2);
			SetInventoryTime();
			return;
		}
	}
}

/*
===================
FindInventoryItemTag
===================
*/
static gitem_t* FindInventoryItemTag(const int tag)
{
	for (int i = 1; i < bg_numItems; i++)
	{
		if (bg_itemlist[i].giTag == tag && bg_itemlist[i].giType == IT_HOLDABLE)
			// I guess giTag's aren't unique amongst items..must also make sure it's a holdable
		{
			return &bg_itemlist[i];
		}
	}

	return nullptr;
}

/*
===================
CG_DrawInventorySelect
===================
*/

extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);

void cg_draw_inventory_select()
{
	int i = 0;
	int icon_cnt = 0;
	int side_left_icon_cnt = 0, side_right_icon_cnt = 0;
	constexpr vec4_t text_color = { .312f, .75f, .621f, 1.0f };
	char text[1024] = { 0 };

	// don't display if dead
	if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 || cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity <
		ENTITYNUM_WORLD)
	{
		return;
	}

	if (cg.inventorySelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return;
	}

	const bool is_on_veh = G_IsRidingVehicle(cg_entities[0].gent) != nullptr;

	if (is_on_veh) //PM_WeaponOkOnVehicle
	{
		return;
	}

	int x2 = 0, y2 = 0, w2 = 0, h2 = 0;
	if (!cgi_UI_GetMenuInfo("inventoryselecthud", &x2, &y2, &w2, &h2))
	{
		return;
	}

	cg.iconSelectTime = cg.inventorySelectTime;

	// showing weapon select clears pickup item display, but not the blend blob
	cg.itemPickupTime = 0;

	// count the number of items owned
	int count = 0;
	for (i = 0; i < INV_MAX; i++)
	{
		if (CG_InventorySelectable(i) && inv_icons[i])
		{
			count++;
		}
	}

	if (!count)
	{
		cgi_SP_GetStringTextString("SP_INGAME_EMPTY_INV", text, sizeof text);
		const int w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontSmall, 1.0f);
		const int x = (SCREEN_WIDTH - w) / 2;
		CG_DrawProportionalString(x, y2 + 22, text, CG_CENTER | CG_SMALLFONT, colorTable[CT_ICON_BLUE]);
		return;
	}

	constexpr int side_max = 3; // Max number of icons on the side

	// Calculate how many icons will appear to either side of the center one
	const int hold_count = count - 1; // -1 for the center icon
	if (hold_count == 0) // No icons to either side
	{
		side_left_icon_cnt = 0;
		side_right_icon_cnt = 0;
	}
	else if (count > 2 * side_max) // Go to the max on each side
	{
		side_left_icon_cnt = side_max;
		side_right_icon_cnt = side_max;
	}
	else // Less than max, so do the calc
	{
		side_left_icon_cnt = hold_count / 2;
		side_right_icon_cnt = hold_count - side_left_icon_cnt;
	}

	i = cg.inventorySelect - 1;
	if (i < 0)
	{
		i = INV_MAX - 1;
	}

	constexpr int small_icon_size = 22;
	constexpr int big_icon_size = 45;
	constexpr int pad = 16;

	constexpr int x = 320;
	constexpr int y = 410;

	// Left side ICONS
	// Work backwards from current icon
	int hold_x = x - (big_icon_size / 2 + pad + small_icon_size);
	//height = smallIconSize * cg.iconHUDPercent;
	float add_x = static_cast<float>(small_icon_size) * .75;

	for (icon_cnt = 0; icon_cnt < side_left_icon_cnt; i--)
	{
		if (i < 0)
		{
			i = INV_MAX - 1;
		}

		if (!CG_InventorySelectable(i) || !inv_icons[i])
		{
			continue;
		}

		++icon_cnt; // Good icon

		if (inv_icons[i])
		{
			cgi_R_SetColor(nullptr);
			CG_DrawPic(hold_x, y + 10, small_icon_size, small_icon_size, inv_icons[i]);

			cgi_R_SetColor(colorTable[CT_ICON_BLUE]);
			CG_DrawNumField(hold_x + add_x, y + small_icon_size, 2, cg.snap->ps.inventory[i], 6, 12,
				NUM_FONT_SMALL, qfalse);

			hold_x -= small_icon_size + pad;
		}
	}

	// Current Center Icon
	//height = bigIconSize * cg.iconHUDPercent;
	if (inv_icons[cg.inventorySelect])
	{
		cgi_R_SetColor(nullptr);
		CG_DrawPic(x - big_icon_size / 2.0f, y - (big_icon_size - small_icon_size) / 2.0f + 10, big_icon_size,
			big_icon_size,
			inv_icons[cg.inventorySelect]);
		add_x = static_cast<float>(big_icon_size) * .75;
		cgi_R_SetColor(colorTable[CT_ICON_BLUE]);
		CG_DrawNumField(x - big_icon_size / 2.0f + add_x, y, 2, cg.snap->ps.inventory[cg.inventorySelect], 6, 12,
			NUM_FONT_SMALL, qfalse);

		if (inv_names[cg.inventorySelect])
		{
			// FIXME: This is ONLY a temp solution, the icon stuff, etc, should all just use items.dat for everything
			const gitem_t* item = FindInventoryItemTag(cg.inventorySelect);

			if (item && item->classname && item->classname[0])
			{
				char itemName[256] = {}, data[1024] = {}; // FIXME: do these really need to be this large??  does it matter?

				Com_sprintf(itemName, sizeof itemName, "SP_INGAME_%s", item->classname);

				if (cgi_SP_GetStringTextString(itemName, data, sizeof data))
				{
					const int w = cgi_R_Font_StrLenPixels(data, cgs.media.qhFontSmall, 1.0f);
					const int ox = (SCREEN_WIDTH - w) / 2;

					cgi_R_Font_DrawString(ox, SCREEN_HEIGHT - 24, data, text_color, cgs.media.qhFontSmall, -1,
						1.0f);
				}
			}
		}
	}

	i = cg.inventorySelect + 1;
	if (i > INV_MAX - 1)
	{
		i = 0;
	}

	// Right side ICONS
	// Work forwards from current icon
	hold_x = x + big_icon_size / 2 + pad;
	add_x = static_cast<float>(small_icon_size) * .75;
	for (icon_cnt = 0; icon_cnt < side_right_icon_cnt; i++)
	{
		if (i > INV_MAX - 1)
		{
			i = 0;
		}

		if (!CG_InventorySelectable(i) || !inv_icons[i])
		{
			continue;
		}

		++icon_cnt; // Good icon

		if (inv_icons[i])
		{
			cgi_R_SetColor(nullptr);
			CG_DrawPic(hold_x, y + 10, small_icon_size, small_icon_size, inv_icons[i]);

			cgi_R_SetColor(colorTable[CT_ICON_BLUE]);
			CG_DrawNumField(hold_x + add_x, y + small_icon_size, 2, cg.snap->ps.inventory[i], 6, 12,
				NUM_FONT_SMALL, qfalse);

			hold_x += small_icon_size + pad;
		}
	}
}

int cgi_UI_GetItemText(char* menuFile, char* itemName, char* text);

const char* inventoryDesc[15] =
{
	"NEURO_SAAV_DESC",
	"BACTA_DESC",
	"INQUISITOR_DESC",
	"LA_GOGGLES_DESC",
	"PORTABLE_SENTRY_DESC",
	"GOODIE_KEY_DESC",
	"SECURITY_KEY_DP_DESC",
	"CLOAK_DESC",
	//"JETPACK_DESC",
	"BARRIER_DESC",
};

/*
===================
CG_DrawDataPadInventorySelect
===================
*/
void CG_DrawDataPadInventorySelect()
{
	int i = 0;
	int iconCnt = 0;
	int sideLeftIconCnt = 0, sideRightIconCnt = 0;
	char text[1024] = { 0 };
	constexpr vec4_t textColor = { .312f, .75f, .621f, 1.0f };

	// count the number of items owned
	int count = 0;
	for (i = 0; i < INV_MAX; i++)
	{
		if (CG_InventorySelectable(i) && inv_icons[i])
		{
			count++;
		}
	}

	if (!count)
	{
		cgi_SP_GetStringTextString("SP_INGAME_EMPTY_INV", text, sizeof text);
		const int w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontSmall, 1.0f);
		const int x = (SCREEN_WIDTH - w) / 2;
		CG_DrawProportionalString(x, 300 + 22, text, CG_CENTER | CG_SMALLFONT, colorTable[CT_ICON_BLUE]);
		return;
	}

	constexpr int sideMax = 1; // Max number of icons on the side

	// Calculate how many icons will appear to either side of the center one
	const int hold_count = count - 1; // -1 for the center icon
	if (hold_count == 0) // No icons to either side
	{
		sideLeftIconCnt = 0;
		sideRightIconCnt = 0;
	}
	else if (count > 2 * sideMax) // Go to the max on each side
	{
		sideLeftIconCnt = sideMax;
		sideRightIconCnt = sideMax;
	}
	else // Less than max, so do the calc
	{
		sideLeftIconCnt = hold_count / 2;
		sideRightIconCnt = hold_count - sideLeftIconCnt;
	}

	i = cg.DataPadInventorySelect - 1;
	if (i < 0)
	{
		i = INV_MAX - 1;
	}

	constexpr int smallIconSize = 22;
	constexpr int bigIconSize = 45;
	constexpr int bigPad = 64;
	constexpr int pad = 32;

	constexpr int centerXPos = 320;
	constexpr int graphicYPos = 300;

	// Left side ICONS
	// Work backwards from current icon
	int hold_x = centerXPos - (bigIconSize / 2 + bigPad + smallIconSize);
	float add_x = static_cast<float>(smallIconSize) * .75;

	for (iconCnt = 0; iconCnt < sideLeftIconCnt; i--)
	{
		if (i < 0)
		{
			i = INV_MAX - 1;
		}

		if (!CG_InventorySelectable(i) || !inv_icons[i])
		{
			continue;
		}

		++iconCnt; // Good icon

		if (inv_icons[i])
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(hold_x, graphicYPos + 10, smallIconSize, smallIconSize, inv_icons[i]);

			cgi_R_SetColor(colorTable[CT_ICON_BLUE]);
			CG_DrawNumField(hold_x + add_x, graphicYPos + smallIconSize, 2, cg.snap->ps.inventory[i], 6, 12,
				NUM_FONT_SMALL, qfalse);

			hold_x -= smallIconSize + pad;
		}
	}

	// Current Center Icon
	if (inv_icons[cg.DataPadInventorySelect])
	{
		cgi_R_SetColor(colorTable[CT_WHITE]);
		CG_DrawPic(centerXPos - bigIconSize / 2.0f, graphicYPos - (bigIconSize - smallIconSize) / 2.0f + 10,
			bigIconSize, bigIconSize, inv_icons[cg.DataPadInventorySelect]);
		add_x = static_cast<float>(bigIconSize) * .75;
		cgi_R_SetColor(colorTable[CT_ICON_BLUE]);
		CG_DrawNumField(centerXPos - bigIconSize / 2.0f + add_x, graphicYPos, 2,
			cg.snap->ps.inventory[cg.DataPadInventorySelect], 6, 12,
			NUM_FONT_SMALL, qfalse);
	}

	i = cg.DataPadInventorySelect + 1;
	if (i > INV_MAX - 1)
	{
		i = 0;
	}

	// Right side ICONS
	// Work forwards from current icon
	hold_x = centerXPos + bigIconSize / 2 + bigPad;
	add_x = static_cast<float>(smallIconSize) * .75;
	for (iconCnt = 0; iconCnt < sideRightIconCnt; i++)
	{
		if (i > INV_MAX - 1)
		{
			i = 0;
		}

		if (!CG_InventorySelectable(i) || !inv_icons[i])
		{
			continue;
		}

		++iconCnt; // Good icon

		if (inv_icons[i])
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(hold_x, graphicYPos + 10, smallIconSize, smallIconSize, inv_icons[i]);

			cgi_R_SetColor(colorTable[CT_ICON_BLUE]);
			CG_DrawNumField(hold_x + add_x, graphicYPos + smallIconSize, 2, cg.snap->ps.inventory[i], 6, 12,
				NUM_FONT_SMALL, qfalse);

			hold_x += smallIconSize + pad;
		}
	}

	// draw the weapon description
	if (cg.DataPadInventorySelect >= 0 && cg.DataPadInventorySelect < 13)
	{
		if (!cgi_SP_GetStringTextString(va("SP_INGAME_%s", inventoryDesc[cg.DataPadInventorySelect]), text, sizeof text))
		{
			cgi_SP_GetStringTextString(va("SPMOD_INGAME_%s", inventoryDesc[cg.DataPadInventorySelect]), text, sizeof text);
		}

		if (text[0])
		{
			CG_DisplayBoxedText(70, 50, 500, 300, text, cgs.media.qhFontSmall, 0.7f, textColor);
		}
	}
}

/*
===============
SetForcePowerTime
===============
*/
static void SetForcePowerTime()
{
	if (cg.weaponSelectTime + WEAPON_SELECT_TIME > cg.time ||
		// The Weapon HUD was currently active to just swap it out with Force HUD
		cg.inventorySelectTime + WEAPON_SELECT_TIME > cg.time)
		// The Inventory HUD was currently active to just swap it out with Force HUD
	{
		cg.weaponSelectTime = 0;
		cg.inventorySelectTime = 0;
		cg.forcepowerSelectTime = cg.time + 130.0f;
	}
	else
	{
		cg.forcepowerSelectTime = cg.time;
	}
}

int showPowers[MAX_SHOWPOWERS] =
{
	FP_ABSORB,
	FP_HEAL,
	FP_PROTECT,
	FP_TELEPATHY,
	FP_LIGHTNING_STRIKE,
	FP_BLAST,
	FP_BLINDING,
	FP_PROJECTION,

	FP_STASIS,
	FP_SPEED,
	FP_PUSH,
	FP_PULL,
	FP_SEE,
	FP_GRASP,
	FP_REPULSE,

	FP_DRAIN,
	FP_LIGHTNING,
	FP_RAGE,
	FP_GRIP,
	FP_DESTRUCTION,
	FP_FEAR,
	FP_DEADLYSIGHT,
	FP_INSANITY,
	FP_DARK_STASIS,
};

const char* showPowersName[MAX_SHOWPOWERS] =
{
	"SP_INGAME_ABSORB2",
	"SP_INGAME_HEAL2",
	"SP_INGAME_PROTECT2",
	"SP_INGAME_MINDTRICK2",
	"SP_INGAME_LIGHTNING_STRIKE2",
	"SP_INGAME_BLAST2",
	"SP_INGAME_BLINDING2",
	"PROJECTION_NAME",

	"SP_INGAME_STASIS2",
	"SP_INGAME_SPEED2",
	"SP_INGAME_PUSH2",
	"SP_INGAME_PULL2",
	"SP_INGAME_SEEING2",
	"SP_INGAME_GRASP2",
	"SP_INGAME_REPULSE2",

	"SP_INGAME_DRAIN2",
	"SP_INGAME_LIGHTNING2",
	"SP_INGAME_DARK_RAGE2",
	"SP_INGAME_GRIP2",
	"SP_INGAME_DESTRUCTION2",
	"SP_INGAME_FEAR2",
	"SP_INGAME_DEADLYSIGHT2",
	"SP_INGAME_INSANITY2",
	"DARKSTASIS_NAME",
};

// Keep these with groups light side, core, and dark side
int showDataPadPowers[MAX_DPSHOWPOWERS] =
{
	// Light side
	FP_ABSORB,
	FP_HEAL,
	FP_PROTECT,
	FP_TELEPATHY,
	FP_LIGHTNING_STRIKE,
	FP_BLAST,
	FP_BLINDING,
	FP_STASIS,
	FP_PROJECTION,

	// Core Powers
	FP_LEVITATION,
	FP_SPEED,
	FP_PUSH,
	FP_PULL,
	FP_SABERTHROW,
	FP_SABER_DEFENSE,
	FP_SABER_OFFENSE,
	FP_SEE,
	FP_GRASP,
	FP_REPULSE,

	//Dark Side
	FP_DRAIN,
	FP_LIGHTNING,
	FP_RAGE,
	FP_GRIP,
	FP_DESTRUCTION,
	FP_FEAR,
	FP_DEADLYSIGHT,
	FP_INSANITY,
	FP_DARK_STASIS,
};

/*
===============
CG_ForcePowerIcon

The force select icon. The flamethrower users (BUTTON_FORCE_LIGHTNING -> Mando_DoFlameThrower, wp_saber.cpp) see the
flame icon in the Force Lightning slot.
===============
*/
static qboolean CG_PlayerUsesFlamethrower()
{
	const gentity_t* player = &g_entities[0];

	return player->client && (player->client->NPC_class == CLASS_BOBAFETT
		|| player->client->NPC_class == CLASS_MANDO) ? qtrue : qfalse;
}

static int CG_ForcePowerIcon(const int power)
{
	if (power == FP_LIGHTNING && flame_force_icon && CG_PlayerUsesFlamethrower())
	{
		return flame_force_icon;
	}
	return force_icons[power];
}

// the force select name: "Flamethrower" (sp_ingame.str FLAMETHROWER2) in the Force Lightning slot for the flamethrower
// users; a language without the string keeps "Lightning"
static const char* CG_ForcePowerName(const int index)
{
	if (showPowers[index] == FP_LIGHTNING && CG_PlayerUsesFlamethrower())
	{
		char test[64] = {};

		if (cgi_SP_GetStringTextString("SP_INGAME_FLAMETHROWER2", test, sizeof test))
		{
			return "SP_INGAME_FLAMETHROWER2";
		}
	}
	return showPowersName[index];
}

/*
===============
ForcePower_Valid
===============
*/
static qboolean ForcePower_Valid(const int index)
{
	const gentity_t* player = &g_entities[0];

	assert(MAX_SHOWPOWERS == sizeof showPowers / sizeof showPowers[0]);
	assert(index < MAX_SHOWPOWERS); //is this a valid index?
	if (player->client->ps.forcePowersKnown & 1 << showPowers[index] &&
		player->client->ps.forcePowerLevel[showPowers[index]]) // Does he have the force power?
	{
		return qtrue;
	}

	return qfalse;
}

/*
===============
CG_NextForcePower_f
===============
*/
void CG_NextForcePower_f()
{
	const gentity_t* player = &g_entities[0];

	if (!cg.snap || in_camera)
	{
		return;
	}

	if (!player->client->ps.forcePowersKnown)
	{
		cg_next_inventory_f();
		return;
	}

	SetForcePowerTime();

	if (cg.forcepowerSelectTime + WEAPON_SELECT_TIME < cg.time)
	{
		return;
	}

	const int original = cg.forcepowerSelect;

	for (int i = 0; i < MAX_SHOWPOWERS; i++)
	{
		cg.forcepowerSelect++;

		if (cg.forcepowerSelect >= MAX_SHOWPOWERS)
		{
			cg.forcepowerSelect = 0;
		}

		if (ForcePower_Valid(cg.forcepowerSelect)) // Does he have the force power?
		{
			cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.selectSound2);
			G_StartNextItemEffect(cg_entities[0].gent, MEF_NO_SPIN, 700, 0.3f, 0);
			return;
		}
	}

	cg.forcepowerSelect = original;
}

/*
===============
CG_PrevForcePower_f
===============
*/
void CG_PrevForcePower_f()
{
	const gentity_t* player = &g_entities[0];

	if (!cg.snap || in_camera)
	{
		return;
	}

	if (!player->client->ps.forcePowersKnown)
	{
		cg_prev_inventory_f();
		return;
	}

	SetForcePowerTime();

	if (cg.forcepowerSelectTime + WEAPON_SELECT_TIME < cg.time)
	{
		return;
	}

	const int original = cg.forcepowerSelect;

	for (int i = 0; i < MAX_SHOWPOWERS; i++)
	{
		cg.forcepowerSelect--;

		if (cg.forcepowerSelect < 0)
		{
			cg.forcepowerSelect = MAX_SHOWPOWERS - 1;
		}

		if (ForcePower_Valid(cg.forcepowerSelect)) // Does he have the force power?
		{
			cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.selectSound2);
			G_StartNextItemEffect(cg_entities[0].gent, MEF_NO_SPIN, 700, 0.3f, 0);
			return;
		}
	}

	cg.forcepowerSelect = original;
}

/*
===================
CG_DrawForceSelect
===================
*/
void CG_DrawForceSelect()
{
	int i = 0;
	int sideLeftIconCnt = 0, sideRightIconCnt = 0;
	int iconCnt = 0;
	char text[1024] = { 0 };
	constexpr int yOffset = 0;
	int sideMax = 0;
	int smallIconSize = 0, bigIconSize = 0;

	// don't display if dead
	if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 || cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity <
		ENTITYNUM_WORLD)
	{
		return;
	}

	if (cg.forcepowerSelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return;
	}

	// count the number of powers owned
	int count = 0;

	for (i = 0; i < MAX_SHOWPOWERS; ++i)
	{
		if (ForcePower_Valid(i))
		{
			count++;
		}
	}

	if (count == 0) // If no force powers, don't display
	{
		return;
	}
	const bool is_on_veh = G_IsRidingVehicle(cg_entities[0].gent) != nullptr;
	cg.iconSelectTime = cg.forcepowerSelectTime;

	// showing weapon select clears pickup item display, but not the blend blob
	cg.itemPickupTime = 0;

	if (is_on_veh) //PM_WeaponOkOnVehicle
	{
		sideMax = 1; // Max number of icons on the side
	}
	else
	{
		sideMax = 3; // Max number of icons on the side
	}

	// Calculate how many icons will appear to either side of the center one
	const int hold_count = count - 1; // -1 for the center icon
	if (hold_count == 0) // No icons to either side
	{
		sideLeftIconCnt = 0;
		sideRightIconCnt = 0;
	}
	else if (count > 2 * sideMax) // Go to the max on each side
	{
		sideLeftIconCnt = sideMax;
		sideRightIconCnt = sideMax;
	}
	else // Less than max, so do the calc
	{
		sideLeftIconCnt = hold_count / 2;
		sideRightIconCnt = hold_count - sideLeftIconCnt;
	}

	if (is_on_veh) //PM_WeaponOkOnVehicle
	{
		smallIconSize = 11;
		bigIconSize = 22.5;
	}
	else
	{
		smallIconSize = 22;
		bigIconSize = 45;
	}
	constexpr int pad = 12;

	constexpr int x = 320;
	constexpr int y = 425;

	i = cg.forcepowerSelect - 1;
	if (i < 0)
	{
		i = MAX_SHOWPOWERS - 1;
	}

	cgi_R_SetColor(nullptr);
	// Work backwards from current icon
	int hold_x = x - (bigIconSize / 2 + pad + smallIconSize);
	for (iconCnt = 1; iconCnt < sideLeftIconCnt + 1; i--)
	{
		if (i < 0)
		{
			i = MAX_SHOWPOWERS - 1;
		}

		if (!ForcePower_Valid(i)) // Does he have this power?
		{
			continue;
		}

		++iconCnt; // Good icon

		if (CG_ForcePowerIcon(showPowers[i]))
		{
			if (is_on_veh) //PM_WeaponOkOnVehicle
			{
				CG_DrawPic(hold_x, y - 10 + yOffset, smallIconSize, smallIconSize, CG_ForcePowerIcon(showPowers[i]));
				hold_x -= smallIconSize + pad;
			}
			else
			{
				CG_DrawPic(hold_x, y + yOffset, smallIconSize, smallIconSize, CG_ForcePowerIcon(showPowers[i]));
				hold_x -= smallIconSize + pad;
			}
		}
	}

	// Current Center Icon
	if (CG_ForcePowerIcon(showPowers[cg.forcepowerSelect]))
	{
		if (is_on_veh) //PM_WeaponOkOnVehicle
		{
			CG_DrawPic(x - bigIconSize / static_cast<float>(2), y - (static_cast<float>(bigIconSize) - smallIconSize) / 2 - 10 + yOffset, bigIconSize,
				bigIconSize, CG_ForcePowerIcon(showPowers[cg.forcepowerSelect]));
		}
		else
		{
			CG_DrawPic(x - bigIconSize / static_cast<float>(2), y - (static_cast<float>(bigIconSize) - smallIconSize) / 2 + yOffset, bigIconSize,
				bigIconSize, CG_ForcePowerIcon(showPowers[cg.forcepowerSelect]));
		}
	}

	i = cg.forcepowerSelect + 1;
	if (i >= MAX_SHOWPOWERS)
	{
		i = 0;
	}

	// Work forwards from current icon
	hold_x = x + bigIconSize / 2 + pad;
	for (iconCnt = 1; iconCnt < sideRightIconCnt + 1; i++)
	{
		if (i >= MAX_SHOWPOWERS)
		{
			i = 0;
		}

		if (!ForcePower_Valid(i)) // Does he have this power?
		{
			continue;
		}

		++iconCnt; // Good icon

		if (CG_ForcePowerIcon(showPowers[i]))
		{
			if (is_on_veh) //PM_WeaponOkOnVehicle
			{
				CG_DrawPic(hold_x, y - 10 + yOffset, smallIconSize, smallIconSize, CG_ForcePowerIcon(showPowers[i]));
				hold_x += smallIconSize + pad;
			}
			else
			{
				CG_DrawPic(hold_x, y + yOffset, smallIconSize, smallIconSize, CG_ForcePowerIcon(showPowers[i]));
				hold_x += smallIconSize + pad;
			}
		}
	}

	if (is_on_veh) //PM_WeaponOkOnVehicle
	{
		//
	}
	else
	{
		// This only a temp solution.
		if (cgi_SP_GetStringTextString(CG_ForcePowerName(cg.forcepowerSelect), text, sizeof text))
		{
			const int w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontSmall, 1.0f);
			const int ox = (SCREEN_WIDTH - w) / 2;
			cgi_R_Font_DrawString(ox, SCREEN_HEIGHT - 24 + yOffset, text, colorTable[CT_ICON_BLUE],
				cgs.media.qhFontSmall, -1, 1.0f);
		}
	}
}

/*
===============
ForcePowerDataPad_Valid
===============
*/
static qboolean ForcePowerDataPad_Valid(const int index)
{
	const gentity_t* player = &g_entities[0];

	assert(index < MAX_DPSHOWPOWERS);
	if (player->client->ps.forcePowersKnown & 1 << showDataPadPowers[index] &&
		player->client->ps.forcePowerLevel[showDataPadPowers[index]]) // Does he have the force power?
	{
		return qtrue;
	}

	return qfalse;
}

/*
===============
CG_DPNextForcePower_f
===============
*/
void CG_DPNextForcePower_f()
{
	if (!cg.snap)
	{
		return;
	}

	const int original = cg.DataPadforcepowerSelect;

	for (int i = 0; i < MAX_DPSHOWPOWERS; i++)
	{
		cg.DataPadforcepowerSelect++;

		if (cg.DataPadforcepowerSelect >= MAX_DPSHOWPOWERS)
		{
			cg.DataPadforcepowerSelect = 0;
		}

		if (ForcePowerDataPad_Valid(cg.DataPadforcepowerSelect)) // Does he have the force power?
		{
			return;
		}
	}

	cg.DataPadforcepowerSelect = original;
}

/*
===============
CG_DPPrevForcePower_f
===============
*/
void CG_DPPrevForcePower_f()
{
	if (!cg.snap)
	{
		return;
	}

	const int original = cg.DataPadforcepowerSelect;

	for (int i = 0; i < MAX_DPSHOWPOWERS; i++)
	{
		cg.DataPadforcepowerSelect--;

		if (cg.DataPadforcepowerSelect < 0)
		{
			cg.DataPadforcepowerSelect = MAX_DPSHOWPOWERS - 1;
		}

		if (ForcePowerDataPad_Valid(cg.DataPadforcepowerSelect)) // Does he have the force power?
		{
			return;
		}
	}

	cg.DataPadforcepowerSelect = original;
}

// a force power text: SP_INGAME, then SPMOD_INGAME; the Dark Stasis and Projection texts are in their own packages
// (darkstasis.str, projection.str)
static int CG_ForceDescText(const char* reference, char* text, const int text_size)
{
	if (!Q_stricmpn(reference, "DARKSTASIS_", 11) || !Q_stricmpn(reference, "PROJECTION_", 11))
	{
		return cgi_SP_GetStringTextString(reference, text, text_size);
	}
	if (!cgi_SP_GetStringTextString(va("SP_INGAME_%s", reference), text, text_size))
	{
		return cgi_SP_GetStringTextString(va("SPMOD_INGAME_%s", reference), text, text_size);
	}
	return 1;
}

const char* forcepowerDesc[NUM_FORCE_POWERS] =
{
	"FORCE_ABSORB_DESC",
	"FORCE_HEAL_DESC",
	"FORCE_PROTECT_DESC",
	"FORCE_MIND_TRICK_DESC",
	"FORCE_LIGHTNINGSTRIKE_DESC",
	"FORCE_BLAST_DESC",
	"FORCE_BLINDING_DESC",
	"FORCE_STASIS_DESC",
	"PROJECTION_DESC",

	"FORCE_JUMP_DESC",
	"FORCE_SPEED_DESC",
	"FORCE_PUSH_DESC",
	"FORCE_PULL_DESC",
	"FORCE_SABER_THROW_DESC",
	"FORCE_SABER_DEFENSE_DESC",
	"FORCE_SABER_OFFENSE_DESC",
	"FORCE_SENSE_DESC",
	"FORCE_GRASP_DESC",
	"FORCE_REPULSE_DESC",

	"FORCE_DRAIN_DESC",
	"FORCE_LIGHTNING_DESC",
	"FORCE_RAGE_DESC",
	"FORCE_GRIP_DESC",
	"FORCE_DESTRUCTION_DESC",
	"FORCE_FEAR_DESC",
	"FORCE_DEADLYSIGHT_DESC",
	"FORCE_INSANITY_DESC",
	"DARKSTASIS_DESC",
};

const char* forcepowerLvl1Desc[NUM_FORCE_POWERS] =
{
	"FORCE_ABSORB_LVL1_DESC",
	"FORCE_HEAL_LVL1_DESC",
	"FORCE_PROTECT_LVL1_DESC",
	"FORCE_MIND_TRICK_LVL1_DESC",
	"FORCE_LIGHTNING_STRIKE_LVL1_DESC",
	"FORCE_BLAST_LVL1_DESC",
	"FORCE_BLINDING_LVL1_DESC",
	"FORCE_STASIS_LVL1_DESC",
	"PROJECTION_LVL1_DESC",

	"FORCE_JUMP_LVL1_DESC",
	"FORCE_SPEED_LVL1_DESC",
	"FORCE_PUSH_LVL1_DESC",
	"FORCE_PULL_LVL1_DESC",
	"FORCE_SABER_THROW_LVL1_DESC",
	"FORCE_SABER_DEFENSE_LVL1_DESC",
	"FORCE_SABER_OFFENSE_LVL1_DESC",
	"FORCE_SENSE_LVL1_DESC",
	"FORCE_GRASP_LVL1_DESC",
	"FORCE_REPULSE_LVL1_DESC",

	"FORCE_DRAIN_LVL1_DESC",
	"FORCE_LIGHTNING_LVL1_DESC",
	"FORCE_RAGE_LVL1_DESC",
	"FORCE_GRIP_LVL1_DESC",
	"FORCE_DESTRUCTION_LVL1_DESC",
	"FORCE_FEAR_LVL1_DESC",
	"FORCE_DEADLYSIGHT_LVL1_DESC",
	"FORCE_INSANITY_LVL1_DESC",
	"DARKSTASIS_LVL1_DESC",
};

const char* forcepowerLvl2Desc[NUM_FORCE_POWERS] =
{
	"FORCE_ABSORB_LVL2_DESC",
	"FORCE_HEAL_LVL2_DESC",
	"FORCE_PROTECT_LVL2_DESC",
	"FORCE_MIND_TRICK_LVL2_DESC",
	"FORCE_LIGHTNING_STRIKE_LVL2_DESC",
	"FORCE_BLAST_LVL2_DESC",
	"FORCE_BLINDING_LVL2_DESC",
	"FORCE_STASIS_LVL2_DESC",
	"PROJECTION_LVL2_DESC",

	"FORCE_JUMP_LVL2_DESC",
	"FORCE_SPEED_LVL2_DESC",
	"FORCE_PUSH_LVL2_DESC",
	"FORCE_PULL_LVL2_DESC",
	"FORCE_SABER_THROW_LVL2_DESC",
	"FORCE_SABER_DEFENSE_LVL2_DESC",
	"FORCE_SABER_OFFENSE_LVL2_DESC",
	"FORCE_SENSE_LVL2_DESC",
	"FORCE_GRASP_LVL2_DESC",
	"FORCE_REPULSE_LVL2_DESC",

	"FORCE_DRAIN_LVL2_DESC",
	"FORCE_LIGHTNING_LVL2_DESC",
	"FORCE_RAGE_LVL2_DESC",
	"FORCE_GRIP_LVL2_DESC",
	"FORCE_DESTRUCTION_LVL2_DESC",
	"FORCE_FEAR_LVL2_DESC",
	"FORCE_DEADLYSIGHT_LVL2_DESC",
	"FORCE_INSANITY_LVL2_DESC",
	"DARKSTASIS_LVL2_DESC",
};

const char* forcepowerLvl3Desc[NUM_FORCE_POWERS] =
{
	"FORCE_ABSORB_LVL3_DESC",
	"FORCE_HEAL_LVL3_DESC",
	"FORCE_PROTECT_LVL3_DESC",
	"FORCE_MIND_TRICK_LVL3_DESC",
	"FORCE_LIGHTNING_STRIKE_LVL3_DESC",
	"FORCE_BLAST_LVL3_DESC",
	"FORCE_BLINDING_LVL3_DESC",
	"FORCE_STASIS_LVL3_DESC",
	"PROJECTION_LVL3_DESC",

	"FORCE_JUMP_LVL3_DESC",
	"FORCE_SPEED_LVL3_DESC",
	"FORCE_PUSH_LVL3_DESC",
	"FORCE_PULL_LVL3_DESC",
	"FORCE_SABER_THROW_LVL3_DESC",
	"FORCE_SABER_DEFENSE_LVL3_DESC",
	"FORCE_SABER_OFFENSE_LVL3_DESC",
	"FORCE_SENSE_LVL3_DESC",
	"FORCE_GRASP_LVL3_DESC",
	"FORCE_REPULSE_LVL3_DESC",

	"FORCE_DRAIN_LVL3_DESC",
	"FORCE_LIGHTNING_LVL3_DESC",
	"FORCE_RAGE_LVL3_DESC",
	"FORCE_GRIP_LVL3_DESC",
	"FORCE_DESTRUCTION_LVL3_DESC",
	"FORCE_FEAR_LVL3_DESC",
	"FORCE_DEADLYSIGHT_LVL3_DESC",
	"FORCE_INSANITY_LVL3_DESC",
	"DARKSTASIS_LVL3_DESC",
};

/*
===================
CG_DrawDataPadForceSelect
===================
*/
void CG_DrawDataPadForceSelect()
{
	int i = 0;
	int sideLeftIconCnt = 0, sideRightIconCnt = 0;
	int iconCnt = 0;
	char text[1024] = { 0 };
	char text2[1024] = { 0 };

	// count the number of powers known
	int count = 0;
	for (i = 0; i < MAX_DPSHOWPOWERS; i++)
	{
		if (ForcePowerDataPad_Valid(i))
		{
			count++;
		}
	}

	if (count < 1) // If no force powers, don't display
	{
		return;
	}

	// Time to switch new icon colors
	cg.iconSelectTime = cg.forcepowerSelectTime;

	constexpr int side_max = 1; // Max number of icons on the side

	// Calculate how many icons will appear to either side of the center one
	const int hold_count = count - 1; // -1 for the center icon
	if (hold_count == 0) // No icons to either side
	{
		sideLeftIconCnt = 0;
		sideRightIconCnt = 0;
	}
	else if (count > 2 * side_max) // Go to the max on each side
	{
		sideLeftIconCnt = side_max;
		sideRightIconCnt = side_max;
	}
	else // Less than max, so do the calc
	{
		sideLeftIconCnt = hold_count / 2;
		sideRightIconCnt = hold_count - sideLeftIconCnt;
	}

	constexpr int smallIconSize = 22;
	constexpr int bigIconSize = 45;
	constexpr int bigPad = 64;
	constexpr int pad = 32;

	constexpr int centerXPos = 320;
	constexpr int graphicYPos = 310;

	i = cg.DataPadforcepowerSelect - 1;
	if (i < 0)
	{
		i = MAX_DPSHOWPOWERS - 1;
	}

	// Print icons to the left of the center
	cgi_R_SetColor(colorTable[CT_WHITE]);

	// Work backwards from current icon
	int hold_x = centerXPos - (bigIconSize / 2 + bigPad + smallIconSize);
	for (iconCnt = 1; iconCnt < sideLeftIconCnt + 1; i--)
	{
		if (i < 0)
		{
			i = MAX_DPSHOWPOWERS - 1;
		}

		if (!ForcePowerDataPad_Valid(i)) // Does he have this power?
		{
			continue;
		}

		++iconCnt; // Good icon

		if (force_icons[showDataPadPowers[i]])
		{
			CG_DrawPic(hold_x, graphicYPos, smallIconSize, smallIconSize, force_icons[showDataPadPowers[i]]);
		}

		// A new force power
		if (cg_updatedDataPadForcePower1.integer - 1 == showDataPadPowers[i] ||
			cg_updatedDataPadForcePower2.integer - 1 == showDataPadPowers[i] ||
			cg_updatedDataPadForcePower3.integer - 1 == showDataPadPowers[i])
		{
			CG_DrawPic(hold_x, graphicYPos, smallIconSize, smallIconSize, cgs.media.DPForcePowerOverlay);
		}

		if (force_icons[showDataPadPowers[i]])
		{
			hold_x -= smallIconSize + pad;
		}
	}

	// Current Center Icon
	if (force_icons[showDataPadPowers[cg.DataPadforcepowerSelect]])
	{
		cgi_R_SetColor(colorTable[CT_WHITE]);
		CG_DrawPic(centerXPos - bigIconSize / 2.0f, graphicYPos - (bigIconSize - smallIconSize) / 2.0f, bigIconSize,
			bigIconSize, force_icons[showDataPadPowers[cg.DataPadforcepowerSelect]]);

		// New force power
		if (cg_updatedDataPadForcePower1.integer - 1 == showDataPadPowers[cg.DataPadforcepowerSelect] ||
			cg_updatedDataPadForcePower2.integer - 1 == showDataPadPowers[cg.DataPadforcepowerSelect] ||
			cg_updatedDataPadForcePower3.integer - 1 == showDataPadPowers[cg.DataPadforcepowerSelect])
		{
			CG_DrawPic(centerXPos - bigIconSize / 2.0f, graphicYPos - (bigIconSize - smallIconSize) / 2.0f,
				bigIconSize,
				bigIconSize, cgs.media.DPForcePowerOverlay);
		}
	}

	i = cg.DataPadforcepowerSelect + 1;
	if (i >= MAX_DPSHOWPOWERS)
	{
		i = 0;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);

	// Work forwards from current icon
	hold_x = centerXPos + bigIconSize / 2 + bigPad;
	for (iconCnt = 1; iconCnt < sideRightIconCnt + 1; i++)
	{
		if (i >= MAX_DPSHOWPOWERS)
		{
			i = 0;
		}

		if (!ForcePowerDataPad_Valid(i)) // Does he have this power?
		{
			continue;
		}

		++iconCnt; // Good icon

		if (force_icons[showDataPadPowers[i]])
		{
			CG_DrawPic(hold_x, graphicYPos, smallIconSize, smallIconSize, force_icons[showDataPadPowers[i]]);
		}

		// A new force power
		if (cg_updatedDataPadForcePower1.integer - 1 == showDataPadPowers[i] ||
			cg_updatedDataPadForcePower2.integer - 1 == showDataPadPowers[i] ||
			cg_updatedDataPadForcePower3.integer - 1 == showDataPadPowers[i])
		{
			CG_DrawPic(hold_x, graphicYPos, smallIconSize, smallIconSize, cgs.media.DPForcePowerOverlay);
		}

		if (force_icons[showDataPadPowers[i]])
		{
			hold_x += smallIconSize + pad;
		}
	}

	CG_ForceDescText(forcepowerDesc[cg.DataPadforcepowerSelect], text, sizeof text);

	if (player->client->ps.forcePowerLevel[showDataPadPowers[cg.DataPadforcepowerSelect]] == 1)
	{
		CG_ForceDescText(forcepowerLvl1Desc[cg.DataPadforcepowerSelect], text2, sizeof text2);
	}
	else if (player->client->ps.forcePowerLevel[showDataPadPowers[cg.DataPadforcepowerSelect]] == 2)
	{
		CG_ForceDescText(forcepowerLvl2Desc[cg.DataPadforcepowerSelect], text2, sizeof text2);
	}
	else
	{
		CG_ForceDescText(forcepowerLvl3Desc[cg.DataPadforcepowerSelect], text2, sizeof text2);
	}

	if (text[0])
	{
		constexpr short textbox_x_pos = 40;
		constexpr short textbox_y_pos = 60;
		constexpr int textbox_width = 560;
		constexpr int textbox_height = 300;
		constexpr float text_scale = 1.0f;

		CG_DisplayBoxedText(textbox_x_pos, textbox_y_pos, textbox_width, textbox_height, va("%s%s", text, text2),
			4,
			text_scale,
			colorTable[CT_ICON_BLUE]
		);
	}
}
/*
===============================================================================
Weapon / force wheel (ported from MovieDuels, Jace 2026-10-29)

Press the key bound to +md_wheel (Weapon Wheel) or +md_forcewheel (Force Wheel): a radial overlay of the player's
weapons or force powers, every slot in a fixed place, the ones he doesn't carry / know faded. It stays open (as MD,
DH 2026-11-01); point with the mouse, press the same key again or attack to take it; the other wheel key or the mouse
wheel switches the rings. cg_wheelHold 1: the old way, held open while the key is down, the pick on letting go.
While it is open the mouse turns the view only a little (the turn moves the pointer; the view is given back on close)
and, with cg_wheelSlowmo 1, the game runs at a quarter speed.
===============================================================================
*/
constexpr int MDW_MAX_ITEMS = 64;
constexpr float MDW_PANEL = 240.0f; // half size of the slice scene (virtual 480-high units, kept round on wide screens)
// the panel: a round, square crop of the MovieDuels team's art (WeaponWheelPanel.tga, 2048x1024, made for a stretched 16:9
// screen), glow and all: gfx/menus/weaponwheel/WeaponWheelPanelRound.tga (1024x1024, Claude_Edits pk3). Its gold rim's
// inner edge is 0.789 of its half size (284 / 360); that edge goes at MDW_ART_RIM, as the old art's rim
constexpr float MDW_ART_RIM = 181.0f;
constexpr float MDW_ART_HALF = MDW_ART_RIM * 360.0f / 284.0f;
constexpr float MDW_RIM = 180.0f; // the slices reach the gold rim
constexpr float MDW_INNER = 106.0f; // the slices start here (inside it: the names)
constexpr float MDW_RADIUS = 146.0f; // the icon ring
constexpr float MDW_ICON = 28.0f;
constexpr float MDW_ICON_HOVER = 38.0f;
constexpr float MDW_SCENE_DIST = 100.0f; // the slice polygons: a small 3D scene in front of a 90 degree camera
constexpr float MDW_DEADZONE = 30.0f; // pointer this close to the centre = nothing picked
constexpr float MDW_POINTER_MAX = 175.0f;
constexpr float MDW_SENSITIVITY = 0.15f; // the mouse sensitivity while the wheel is open
constexpr float MDW_POINTER_SCALE = 20.0f; // pointer units per degree of that (reduced) turn
constexpr float MDW_TIMESCALE = 0.25f; // the game speed while the wheel is open

extern cvar_t* g_timescale;
extern vmCvar_t cg_wheelSlowmo; // 1: the game runs at a quarter speed while the wheel is open
extern vmCvar_t cg_wheelHold; // 0: a press opens the wheel and it stays open, 1: held open while the key is down
extern qboolean playerUsableWeapons[WP_NUM_WEAPONS];
void CG_ChangeWeapon(int num);

static struct
{
	bool open;
	int ring; // 0 weapons, 1 force powers (showPowers indexes)
	float px, py; // the pointer, relative to the centre
	int hover; // index in items[], -1 none
	int items[MDW_MAX_ITEMS];
	bool avail[MDW_MAX_ITEMS]; // carried / known (the others are shown faded and can't be picked)
	int numItems;
	vec3_t openAngles; // the view when it opened (usercmd angles), given back on close
	vec3_t lastAngles;
	int lastButtons;
	float oldTimescale; // the timescale before the wheel slowed the game, 0: the wheel didn't change it
	bool blockButtons; // attack / alt attack belong to the wheel (also the press that closed it, until let go)
	qhandle_t panelShader, sliceShader;
	sfxHandle_t clickSound;
	bool keyDown[2]; // the Weapon Wheel / Force Wheel key is down (its auto-repeat is not a second press)
} mdWheel;

static void CG_MDWheel_GetCmd(usercmd_t* cmd)
{
	memset(cmd, 0, sizeof * cmd);
	cgi_GetUserCmd(cgi_GetCurrentCmdNumber(), cmd);
}

static qboolean CG_MDWheel_CanOpen()
{
	const gentity_t* player = &g_entities[0];

	if (!cg.snap || in_camera || !player->client || cg.snap->ps.viewEntity
		|| cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 || cg.predictedPlayerState.pm_type != PM_NORMAL
		|| player->client->NPC_class == CLASS_ATST || player->client->NPC_class == CLASS_SBD
		|| player->client->NPC_class == CLASS_DROIDEKA)
	{
		return qfalse;
	}
	return qtrue;
}

// the guns a player can carry: always on the wheel, faded when he doesn't carry them (playerUsableWeapons without the
// AT-ST's two guns); others (NPC / vehicle weapons) only while he has them
static bool CG_MDWheel_PlayerWeapon(const int weapon)
{
	return weapon > WP_NONE && weapon < WP_NUM_WEAPONS && playerUsableWeapons[weapon] && weapon != WP_ATST_MAIN
		&& weapon != WP_ATST_SIDE;
}

// the weapon ring by type, clockwise from the top: 0 saber and melee, 1 pistols, 2 rifles, 3 heavy weapons,
// 4 explosives
static int CG_MDWheel_WeaponGroup(const int weapon)
{
	switch (weapon)
	{
	case WP_SABER:
	case WP_MELEE:
	case WP_STUN_BATON:
	case WP_TUSKEN_STAFF:
	case WP_NOGHRI_STICK:
	case WP_SCEPTER:
		return 0;
	case WP_BLASTER_PISTOL:
	case WP_BRYAR_PISTOL:
	case WP_SBD_PISTOL:
	case WP_WRIST_BLASTER:
	case WP_JAWA:
		return 1;
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_TUSKEN_RIFLE:
		return 2;
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
		return 4;
	default:
		return 3; // repeater, DEMP2, flechette, rocket launcher, concussion, Z-6, NPC / vehicle guns
	}
}

// the force ring: neutral powers across the top, light side down the right, dark side down the
// left (the sides as the icon colours and the showPowers groups). 0 neutral, 1 light, 2 dark
static int CG_MDWheel_ForceSide(const int power)
{
	switch (power)
	{
	case FP_ABSORB:
	case FP_HEAL:
	case FP_PROTECT:
	case FP_TELEPATHY:
	case FP_LIGHTNING_STRIKE:
	case FP_BLAST:
	case FP_BLINDING:
	case FP_PROJECTION:
		return 1;
	case FP_DRAIN:
	case FP_LIGHTNING:
	case FP_RAGE:
	case FP_GRIP:
	case FP_DESTRUCTION:
	case FP_FEAR:
	case FP_DEADLYSIGHT:
	case FP_INSANITY:
	case FP_DARK_STASIS:
		return 2;
	default:
		return 0;
	}
}

static void CG_MDWheel_AddItem(const int item, const bool avail)
{
	if (mdWheel.numItems < MDW_MAX_ITEMS)
	{
		mdWheel.avail[mdWheel.numItems] = avail;
		mdWheel.items[mdWheel.numItems++] = item;
	}
}

// every slot in a fixed place: all player weapons / all selectable force powers (showPowers), carried / known or not.
// Slot 0 is straight up, the others follow clockwise
static void CG_MDWheel_BuildItems()
{
	const gentity_t* player = &g_entities[0];

	mdWheel.numItems = 0;
	if (mdWheel.ring == 0)
	{
		// by type; in a type in weapon order (the saber is weapon 1: first, straight up)
		for (int group = 0; group <= 4; group++)
		{
			for (int weapon = WP_NONE + 1; weapon < WP_NUM_WEAPONS; weapon++)
			{
				if (CG_MDWheel_WeaponGroup(weapon) != group)
				{
					continue;
				}
				const bool owned = BG_HasWeapon(&player->client->ps, weapon) && playerUsableWeapons[weapon];
				if (owned || CG_MDWheel_PlayerWeapon(weapon))
				{
					CG_MDWheel_AddItem(weapon, owned);
				}
			}
		}
	}
	else
	{
		int side[3][MAX_SHOWPOWERS] = {};
		int count[3] = {};
		for (int i = 0; i < MAX_SHOWPOWERS; i++)
		{
			const int s = CG_MDWheel_ForceSide(showPowers[i]);
			side[s][count[s]++] = i;
		}
		// the middle neutral power straight up, the rest of them on to the right; the light side down the right; the
		// dark side up the left (its first power at the top); the first neutral powers back to the top
		const int mid = count[0] / 2;
		for (int k = mid; k < count[0]; k++)
		{
			CG_MDWheel_AddItem(side[0][k], ForcePower_Valid(side[0][k]) ? true : false);
		}
		for (int k = 0; k < count[1]; k++)
		{
			CG_MDWheel_AddItem(side[1][k], ForcePower_Valid(side[1][k]) ? true : false);
		}
		for (int k = count[2] - 1; k >= 0; k--)
		{
			CG_MDWheel_AddItem(side[2][k], ForcePower_Valid(side[2][k]) ? true : false);
		}
		for (int k = 0; k < mid; k++)
		{
			CG_MDWheel_AddItem(side[0][k], ForcePower_Valid(side[0][k]) ? true : false);
		}
	}
}

static void CG_MDWheel_UpdateHover()
{
	mdWheel.hover = -1;
	if (mdWheel.numItems <= 0 || mdWheel.px * mdWheel.px + mdWheel.py * mdWheel.py < MDW_DEADZONE * MDW_DEADZONE)
	{
		return;
	}
	// clockwise from straight up, item 0 at the top
	float a = atan2f(mdWheel.px, -mdWheel.py);
	if (a < 0.0f)
	{
		a += 2.0f * static_cast<float>(M_PI);
	}
	const float step = 2.0f * static_cast<float>(M_PI) / static_cast<float>(mdWheel.numItems);
	mdWheel.hover = static_cast<int>((a + step * 0.5f) / step) % mdWheel.numItems;
}

static void CG_MDWheel_Close(const qboolean pick)
{
	if (!mdWheel.open)
	{
		return;
	}
	mdWheel.open = false;

	if (pick && cg.snap && mdWheel.hover >= 0 && mdWheel.hover < mdWheel.numItems && mdWheel.avail[mdWheel.hover])
	{
		const int item = mdWheel.items[mdWheel.hover];
		if (mdWheel.ring == 0 && item > WP_NONE && item < WP_NUM_WEAPONS)
		{
			CG_ChangeWeapon(item);
		}
		else if (ForcePower_Valid(item))
		{
			cg.forcepowerSelect = item;
			SetForcePowerTime();
		}
	}

	// the game speed back, unless something else (force speed, a cinematic skip) changed it meanwhile
	if (mdWheel.oldTimescale > 0.0f && fabsf(g_timescale->value - MDW_TIMESCALE) < 0.001f)
	{
		cgi_Cvar_Set("timescale", va("%g", mdWheel.oldTimescale));
	}
	mdWheel.oldTimescale = 0.0f;

	// the view where it was when the wheel opened
	cgi_SetUserCmdAngles(mdWheel.openAngles[PITCH], mdWheel.openAngles[YAW], mdWheel.openAngles[ROLL]);
}

// a new level / a loaded game / the cgame closing: the wheel is gone, the game speed back
void CG_MDWheel_Reset()
{
	if (mdWheel.open && mdWheel.oldTimescale > 0.0f && g_timescale && fabsf(g_timescale->value - MDW_TIMESCALE) < 0.001f)
	{
		cgi_Cvar_Set("timescale", va("%g", mdWheel.oldTimescale));
	}
	mdWheel.open = false;
	mdWheel.oldTimescale = 0.0f;
	mdWheel.blockButtons = false;
	mdWheel.keyDown[0] = mdWheel.keyDown[1] = false;
	mdWheel.panelShader = 0; // registered again (a vid_restart can change the renderer's handles)
}

static void CG_MDWheel_Open(const int ring)
{
	if (mdWheel.open || !CG_MDWheel_CanOpen())
	{
		return;
	}
	mdWheel.ring = ring;
	if (!mdWheel.panelShader)
	{
		// the panel art and the slice shader (shaders/sje_weaponwheel.shader, Claude_Edits pk3)
		mdWheel.panelShader = cgi_R_RegisterShaderNoMip("gfx/menus/weaponwheel/WeaponWheelPanelRound");
		mdWheel.sliceShader = cgi_R_RegisterShaderNoMip("gfx/menus/weaponwheel/slice");
		mdWheel.clickSound = cgi_S_RegisterSound("sound/interface/button1.wav");
	}

	usercmd_t cmd = {};
	CG_MDWheel_GetCmd(&cmd);
	for (int i = 0; i < 3; i++)
	{
		mdWheel.openAngles[i] = mdWheel.lastAngles[i] = SHORT2ANGLE(cmd.angles[i]);
	}
	mdWheel.lastButtons = cmd.buttons;
	mdWheel.open = true;
	mdWheel.blockButtons = true;
	mdWheel.px = mdWheel.py = 0.0f;
	mdWheel.hover = -1;

	// slow the game down (not when force speed or a cinematic skip runs the timescale already) - only with
	// cg_wheelSlowmo 1
	mdWheel.oldTimescale = 0.0f;
	if (cg_wheelSlowmo.integer && fabsf(g_timescale->value - 1.0f) < 0.001f)
	{
		mdWheel.oldTimescale = g_timescale->value;
		cgi_Cvar_Set("timescale", va("%g", MDW_TIMESCALE));
	}
}

// a wheel key pressed (0 Weapon Wheel, 1 Force Wheel). cg_wheelHold 0 (as MD): closed - it opens on that ring; open -
// the same key again takes the pick, the other wheel key switches to its ring. cg_wheelHold 1: opens, held open.
static void CG_MDWheel_KeyDown(const int ring)
{
	if (mdWheel.keyDown[ring])
	{
		return; // the key's auto-repeat
	}
	mdWheel.keyDown[ring] = true;
	if (!mdWheel.open)
	{
		CG_MDWheel_Open(ring);
		return;
	}
	if (cg_wheelHold.integer)
	{
		return;
	}
	if (mdWheel.ring == ring)
	{
		CG_MDWheel_Close(qtrue);
	}
	else
	{
		mdWheel.ring = ring;
		mdWheel.hover = -1;
		cgi_S_StartLocalSound(mdWheel.clickSound, CHAN_LOCAL_SOUND);
	}
}

static void CG_MDWheel_KeyUp(const int ring)
{
	mdWheel.keyDown[ring] = false;
	if (cg_wheelHold.integer)
	{
		CG_MDWheel_Close(qtrue); // held open: the pick on letting go
	}
}

// +md_wheel / -md_wheel (the Weapon Wheel bind)
void CG_MDWheel_Down_f()
{
	CG_MDWheel_KeyDown(0);
}

// +md_forcewheel / -md_forcewheel: the same wheel on the force ring (the Force Wheel bind)
void CG_MDWheel_ForceDown_f()
{
	CG_MDWheel_KeyDown(1);
}

void CG_MDWheel_Up_f()
{
	CG_MDWheel_KeyUp(0);
}

void CG_MDWheel_ForceUp_f()
{
	CG_MDWheel_KeyUp(1);
}

// "md_wheel_menu [force]": the old wheel menus' binds ("uimenu ingameweaponwheelMenu" / "uimenu ingameforcewheelMenu",
// the only ones the Controls menu can set) run this from the menus' onOpen.
void CG_MDWheel_Menu_f()
{
	cgi_UI_MenuCloseAll(); // the UI lets go of the keys (and the pause) on the next key event
	if (mdWheel.open)
	{
		CG_MDWheel_Close(qtrue);
	}
	else
	{
		CG_MDWheel_Open(!Q_stricmp(CG_Argv(1), "force") ? 1 : 0);
	}
}

// weapnext / weapprev (the mouse wheel) switch the rings while the wheel is open
qboolean CG_MDWheel_SwitchRing()
{
	if (!mdWheel.open)
	{
		return qfalse;
	}
	mdWheel.ring ^= 1;
	mdWheel.hover = -1;
	cgi_S_StartLocalSound(mdWheel.clickSound, CHAN_LOCAL_SOUND);
	return qtrue;
}

// the mouse sensitivity scale while the wheel is open (cg_view.cpp, cgi_SetUserCmdValue)
float CG_MDWheel_SensitivityScale()
{
	return mdWheel.open ? MDW_SENSITIVITY : 1.0f;
}

// the player's attack / alt attack are the wheel's (g_active.cpp ClientThink)
qboolean CG_MDWheel_BlocksButtons()
{
	return mdWheel.blockButtons ? qtrue : qfalse;
}

// alt attack on a carried gun: drawn on the body (holstered) or not (cg_holsterHide), at once (as MD 9)
static void CG_MDWheel_ToggleOnPerson(const int weapon)
{
	// grenades / mines / det packs are never drawn on the body
	if (weapon <= WP_NONE || weapon == WP_MELEE || weapon == WP_SABER || weapon >= 64 ||
		weapon == WP_THERMAL || weapon == WP_TRIP_MINE || weapon == WP_DET_PACK)
	{
		return;
	}
	const unsigned long long mask = strtoull(cg_holsterHide.string, nullptr, 16) ^ 1ull << weapon;
	cgi_Cvar_Set("cg_holsterHide", mask ? va("%llx", mask) : "");
	cgi_Cvar_Update(&cg_holsterHide);
	cgi_S_StartLocalSound(mdWheel.clickSound, CHAN_LOCAL_SOUND);
}

// every frame, before the usercmd values are sent (cg_view.cpp): the mouse turn moves the pointer, attack picks,
// alt attack toggles the pointed gun's holster
void CG_MDWheel_Frame()
{
	usercmd_t cmd = {};

	if (!mdWheel.open)
	{
		if (mdWheel.blockButtons)
		{
			// the attack press that closed the wheel doesn't fire: the buttons stay the wheel's until let go
			CG_MDWheel_GetCmd(&cmd);
			if (!(cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
			{
				mdWheel.blockButtons = false;
			}
		}
		return;
	}
	if (!CG_MDWheel_CanOpen())
	{
		CG_MDWheel_Close(qfalse);
		return;
	}

	CG_MDWheel_GetCmd(&cmd);
	vec3_t angles = {};
	for (int i = 0; i < 3; i++)
	{
		angles[i] = SHORT2ANGLE(cmd.angles[i]);
	}
	mdWheel.px -= AngleSubtract(angles[YAW], mdWheel.lastAngles[YAW]) * MDW_POINTER_SCALE;
	mdWheel.py += AngleSubtract(angles[PITCH], mdWheel.lastAngles[PITCH]) * MDW_POINTER_SCALE;
	VectorCopy(angles, mdWheel.lastAngles);
	const float d = sqrtf(mdWheel.px * mdWheel.px + mdWheel.py * mdWheel.py);
	if (d > MDW_POINTER_MAX)
	{
		mdWheel.px *= MDW_POINTER_MAX / d;
		mdWheel.py *= MDW_POINTER_MAX / d;
	}

	CG_MDWheel_BuildItems();
	CG_MDWheel_UpdateHover();

	const int pressed = cmd.buttons & ~mdWheel.lastButtons;
	mdWheel.lastButtons = cmd.buttons;
	if (pressed & BUTTON_ATTACK)
	{
		CG_MDWheel_Close(qtrue);
	}
	else if (pressed & BUTTON_ALT_ATTACK && mdWheel.ring == 0 && mdWheel.hover >= 0 && mdWheel.avail[mdWheel.hover])
	{
		CG_MDWheel_ToggleOnPerson(mdWheel.items[mdWheel.hover]);
	}
}

static const char* CG_MDWheel_WeaponName(const int weapon)
{
	static char text[256];
	const gitem_t* item = cg_weapons[weapon].item;

	if (!item || !item->classname)
	{
		return "";
	}
	if (cgi_SP_GetStringTextString(va("SP_INGAME_%s", item->classname), text, sizeof text))
	{
		return text;
	}
	return item->classname;
}

static void CG_MDWheel_CenterText(const float y, float scale, const vec4_t color, const char* text, const float ax)
{
	if (text && text[0])
	{
		// long names are scaled down to stay inside the inner ring
		const float maxWidth = 230.0f * ax;
		float width = static_cast<float>(cgi_R_Font_StrLenPixels(text, cgs.media.qhFontSmall, scale));
		if (width > maxWidth)
		{
			scale *= maxWidth / width;
			width = static_cast<float>(cgi_R_Font_StrLenPixels(text, cgs.media.qhFontSmall, scale));
		}
		cgi_R_Font_DrawString(static_cast<int>(320.0f - width * 0.5f), static_cast<int>(y), text, color,
			cgs.media.qhFontSmall, -1, scale);
	}
}

// a point of the wheel (x right, y up, virtual 480-high units from the centre) in the slice scene
static void CG_MDWheel_VertXY(polyVert_t* v, const float x, const float y, const vec4_t c)
{
	constexpr float k = MDW_SCENE_DIST / MDW_PANEL;
	v->xyz[0] = MDW_SCENE_DIST;
	v->xyz[1] = -x * k;
	v->xyz[2] = y * k;
	v->st[0] = v->st[1] = 0.0f;
	for (int i = 0; i < 4; i++)
	{
		const float f = c[i] < 0.0f ? 0.0f : c[i] > 1.0f ? 1.0f : c[i];
		v->modulate[i] = static_cast<byte>(f * 255.0f);
	}
}

// radius r at angle a (radians, clockwise from straight up)
static void CG_MDWheel_Vert(polyVert_t* v, const float r, const float a, const vec4_t c)
{
	CG_MDWheel_VertXY(v, sinf(a) * r, cosf(a) * r, c);
}

// a ring sector from angle a0 to a1, radius r0 (colour c0) to r1 (c1): the colours blend across it
static void CG_MDWheel_Sector(const float r0, const float r1, const float a0, const float a1, const vec4_t c0,
	const vec4_t c1)
{
	constexpr float maxStep = 1.0f * static_cast<float>(M_PI) / 180.0f; // 1 degree: smooth arcs
	int steps = static_cast<int>(ceilf(fabsf(a1 - a0) / maxStep));
	if (steps < 1)
	{
		steps = 1;
	}
	for (int s = 0; s < steps; s++)
	{
		polyVert_t v[4] = {};
		const float s0 = a0 + (a1 - a0) * static_cast<float>(s) / static_cast<float>(steps);
		const float s1 = a0 + (a1 - a0) * static_cast<float>(s + 1) / static_cast<float>(steps);
		CG_MDWheel_Vert(&v[0], r0, s0, c0);
		CG_MDWheel_Vert(&v[1], r1, s0, c1);
		CG_MDWheel_Vert(&v[2], r1, s1, c1);
		CG_MDWheel_Vert(&v[3], r0, s1, c0);
		cgi_R_AddPolyToScene(mdWheel.sliceShader, 4, v);
	}
}

// a straight line out from the centre at angle a, from r0 to r1, w wide
static void CG_MDWheel_Spoke(const float a, const float r0, const float r1, const float w, const vec4_t c)
{
	polyVert_t v[4] = {};
	const float sx = sinf(a), sy = cosf(a);
	const float tx = sy * w * 0.5f, ty = -sx * w * 0.5f; // across the line
	CG_MDWheel_VertXY(&v[0], sx * r0 - tx, sy * r0 - ty, c);
	CG_MDWheel_VertXY(&v[1], sx * r1 - tx, sy * r1 - ty, c);
	CG_MDWheel_VertXY(&v[2], sx * r1 + tx, sy * r1 + ty, c);
	CG_MDWheel_VertXY(&v[3], sx * r0 + tx, sy * r0 + ty, c);
	cgi_R_AddPolyToScene(mdWheel.sliceShader, 4, v);
}

// the colour c with no alpha
static void CG_MDWheel_Clear(vec4_t out, const vec4_t c)
{
	out[0] = c[0];
	out[1] = c[1];
	out[2] = c[2];
	out[3] = 0.0f;
}

// a line out from the centre with soft sides: a solid core w wide and f either side fading to nothing (no jagged edges)
static void CG_MDWheel_SoftSpoke(const float a, const float r0, const float r1, const float w, const float f,
	const vec4_t c)
{
	const float sx = sinf(a), sy = cosf(a);
	const float nx = sy, ny = -sx; // across the line
	vec4_t clear = {};
	CG_MDWheel_Clear(clear, c);
	CG_MDWheel_Spoke(a, r0, r1, w, c);
	for (int side = -1; side <= 1; side += 2)
	{
		polyVert_t v[4] = {};
		const float o0 = static_cast<float>(side) * w * 0.5f, o1 = static_cast<float>(side) * (w * 0.5f + f);
		CG_MDWheel_VertXY(&v[0], sx * r0 + nx * o0, sy * r0 + ny * o0, c);
		CG_MDWheel_VertXY(&v[1], sx * r1 + nx * o0, sy * r1 + ny * o0, c);
		CG_MDWheel_VertXY(&v[2], sx * r1 + nx * o1, sy * r1 + ny * o1, clear);
		CG_MDWheel_VertXY(&v[3], sx * r0 + nx * o1, sy * r0 + ny * o1, clear);
		cgi_R_AddPolyToScene(mdWheel.sliceShader, 4, v);
	}
}

// a ring band from r0 to r1 with soft edges: f inside and outside fading to nothing
static void CG_MDWheel_SoftArc(const float r0, const float r1, const float f, const float a0, const float a1,
	const vec4_t c)
{
	vec4_t clear = {};
	CG_MDWheel_Clear(clear, c);
	CG_MDWheel_Sector(r0, r1, a0, a1, c, c);
	CG_MDWheel_Sector(r0 - f, r0, a0, a1, clear, c);
	CG_MDWheel_Sector(r1, r1 + f, a0, a1, c, clear);
}

// slot n's slice (Outer Worlds style): a soft gradient getting stronger towards the rim, a brighter band along the rim,
// and soft edges
static void CG_MDWheel_Slice(const int n, const vec3_t rgb, const float alphaIn, const float alphaOut,
	const float edgeAlpha)
{
	constexpr float band = 14.0f; // the brighter band inside the rim
	const float step = 2.0f * static_cast<float>(M_PI) / static_cast<float>(mdWheel.numItems);
	const float a0 = (static_cast<float>(n) - 0.5f) * step, a1 = (static_cast<float>(n) + 0.5f) * step;
	vec4_t cIn = {}, cOut = {}, cBand = {}, cEdge = {};

	VectorCopy(rgb, cIn);
	VectorCopy(rgb, cOut);
	VectorCopy(rgb, cBand);
	VectorCopy(rgb, cEdge);
	cIn[3] = alphaIn;
	cOut[3] = alphaOut;
	cBand[3] = alphaOut + (edgeAlpha - alphaOut) * 0.4f;
	cEdge[3] = edgeAlpha;
	CG_MDWheel_Sector(MDW_INNER, MDW_RIM - band, a0, a1, cIn, cOut);
	CG_MDWheel_Sector(MDW_RIM - band, MDW_RIM, a0, a1, cOut, cBand);
	if (edgeAlpha > 0.0f)
	{
		CG_MDWheel_SoftArc(MDW_RIM - 2.4f, MDW_RIM, 0.9f, a0, a1, cEdge); // along the rim
		CG_MDWheel_SoftArc(MDW_INNER, MDW_INNER + 1.2f, 0.9f, a0, a1, cEdge); // the inner end
		if (mdWheel.numItems > 1)
		{
			CG_MDWheel_SoftSpoke(a0, MDW_INNER, MDW_RIM, 1.2f, 0.9f, cEdge);
			CG_MDWheel_SoftSpoke(a1, MDW_INNER, MDW_RIM, 1.2f, 0.9f, cEdge);
		}
	}
}

// the dividers and the slices, drawn as polygons in a small scene over the panel (square in pixels: round anywhere)
static void CG_MDWheel_DrawSlices(const int current)
{
	// the panel's gold rim, #ab7e2e
	static constexpr vec3_t rim = { 171.0f / 255.0f, 126.0f / 255.0f, 46.0f / 255.0f };
	static constexpr vec3_t greyRgb = { 0.62f, 0.62f, 0.62f };
	static constexpr vec4_t divider = { 171.0f / 255.0f, 126.0f / 255.0f, 46.0f / 255.0f, 0.5f };

	if (!mdWheel.sliceShader || mdWheel.numItems <= 0 || cgs.glconfig.vidHeight <= 0)
	{
		return;
	}
	cgi_R_ClearScene();
	if (mdWheel.numItems > 1)
	{
		const float step = 2.0f * static_cast<float>(M_PI) / static_cast<float>(mdWheel.numItems);
		for (int n = 0; n < mdWheel.numItems; n++)
		{
			CG_MDWheel_SoftSpoke((static_cast<float>(n) + 0.5f) * step, MDW_INNER, MDW_RIM, 0.7f, 0.8f, divider);
		}
	}
	for (int n = 0; n < mdWheel.numItems; n++)
	{
		if (mdWheel.items[n] == current && mdWheel.avail[n] && n != mdWheel.hover)
		{
			CG_MDWheel_Slice(n, rim, 0.03f, 0.2f, 0.55f); // the one in hand: a fainter slice
		}
	}
	if (mdWheel.hover >= 0 && mdWheel.hover < mdWheel.numItems)
	{
		if (mdWheel.avail[mdWheel.hover])
		{
			CG_MDWheel_Slice(mdWheel.hover, rim, 0.08f, 0.55f, 1.0f);
		}
		else
		{
			CG_MDWheel_Slice(mdWheel.hover, greyRgb, 0.03f, 0.2f, 0.45f); // can't be picked
		}
	}

	refdef_t rd = {};
	rd.rdflags = RDF_NOWORLDMODEL;
	AxisClear(rd.viewaxis);
	rd.fov_x = rd.fov_y = 90.0f;
	rd.width = rd.height = static_cast<int>(2.0f * MDW_PANEL * static_cast<float>(cgs.glconfig.vidHeight) / 480.0f);
	rd.x = (cgs.glconfig.vidWidth - rd.width) / 2;
	rd.y = (cgs.glconfig.vidHeight - rd.height) / 2;
	rd.time = cg.time;
	cgi_R_RenderScene(&rd);
}

// a soft dark disc (radius r, centre x, y in wheel units, y up) over an icon
static void CG_MDWheel_DarkDisc(const float x, const float y, const float r, const float alpha)
{
	const int steps = 32;
	vec4_t dark = { 0.0f, 0.0f, 0.0f, 0.0f };
	vec4_t clear = { 0.0f, 0.0f, 0.0f, 0.0f };
	dark[3] = alpha;
	for (int i = 0; i < steps; i++)
	{
		const float a0 = 2.0f * static_cast<float>(M_PI) * static_cast<float>(i) / static_cast<float>(steps), a1 = 2.0f * static_cast<float>(M_PI) * static_cast<float>(i + 1) / static_cast<float>(steps);
		polyVert_t v[4] = {};
		// the solid middle
		CG_MDWheel_VertXY(&v[0], x, y, dark);
		CG_MDWheel_VertXY(&v[1], x + sinf(a0) * r * 0.85f, y + cosf(a0) * r * 0.85f, dark);
		CG_MDWheel_VertXY(&v[2], x + sinf(a1) * r * 0.85f, y + cosf(a1) * r * 0.85f, dark);
		cgi_R_AddPolyToScene(mdWheel.sliceShader, 3, v);
		// the soft edge
		CG_MDWheel_VertXY(&v[0], x + sinf(a0) * r * 0.85f, y + cosf(a0) * r * 0.85f, dark);
		CG_MDWheel_VertXY(&v[1], x + sinf(a0) * r * 1.05f, y + cosf(a0) * r * 1.05f, clear);
		CG_MDWheel_VertXY(&v[2], x + sinf(a1) * r * 1.05f, y + cosf(a1) * r * 1.05f, clear);
		cgi_R_AddPolyToScene(mdWheel.sliceShader, 3, v);
		CG_MDWheel_VertXY(&v[0], x + sinf(a0) * r * 0.85f, y + cosf(a0) * r * 0.85f, dark);
		CG_MDWheel_VertXY(&v[1], x + sinf(a1) * r * 1.05f, y + cosf(a1) * r * 1.05f, clear);
		CG_MDWheel_VertXY(&v[2], x + sinf(a1) * r * 0.85f, y + cosf(a1) * r * 0.85f, dark);
		cgi_R_AddPolyToScene(mdWheel.sliceShader, 3, v);
	}
}

// a force power not known is drawn with its dimmed copy (gfx/menus/weaponwheel/off/<icon>, shaders/md_wheelicons.shader
// in the Claude pk3: the same picture, but it takes the draw colour). Only when that shader is missing does the dark disc
// below go over it: the disc is round and the icons' corners stuck out of it (white dots, Jace 2026-11-05)
static bool CG_MDWheel_OffIcon(const int n)
{
	const int power = mdWheel.ring == 1 && n >= 0 && n < mdWheel.numItems ? showPowers[mdWheel.items[n]] : -1;
	return power >= 0 && power < NUM_FORCE_POWERS && force_icons_off[power]
		&& CG_ForcePowerIcon(power) == force_icons[power];
}

// the force powers not known, greyed out as the weapons not carried: their icons' shaders ignore the draw colour (they
// stayed bright), so a dark disc goes over each, drawn after the icons (Jace 2026-10-29)
static void CG_MDWheel_GreyUnknownForce(const float iconSize)
{
	int dark = 0;
	if (mdWheel.ring != 1 || !mdWheel.sliceShader || mdWheel.numItems <= 0 || cgs.glconfig.vidHeight <= 0)
	{
		return;
	}
	cgi_R_ClearScene();
	for (int n = 0; n < mdWheel.numItems; n++)
	{
		if (mdWheel.avail[n] || CG_MDWheel_OffIcon(n))
		{
			continue;
		}
		const float a = 2.0f * static_cast<float>(M_PI) * static_cast<float>(n) / static_cast<float>(mdWheel.numItems);
		const float size = n == mdWheel.hover ? iconSize * MDW_ICON_HOVER / MDW_ICON : iconSize;
		CG_MDWheel_DarkDisc(sinf(a) * MDW_RADIUS, cosf(a) * MDW_RADIUS, size * 0.5f, 0.68f);
		dark++;
	}
	if (!dark)
	{
		return;
	}
	refdef_t rd = {};
	rd.rdflags = RDF_NOWORLDMODEL;
	AxisClear(rd.viewaxis);
	rd.fov_x = rd.fov_y = 90.0f;
	rd.width = rd.height = (int)(2.0f * MDW_PANEL * static_cast<float>(cgs.glconfig.vidHeight) / 480.0f);
	rd.x = (cgs.glconfig.vidWidth - rd.width) / 2;
	rd.y = (cgs.glconfig.vidHeight - rd.height) / 2;
	rd.time = cg.time;
	cgi_R_RenderScene(&rd);
}

void CG_DrawMDWheel()
{
	static constexpr vec4_t dim = { 0.0f, 0.0f, 0.0f, 0.35f };
	static constexpr vec4_t gold = { 0.875f, 0.718f, 0.121f, 1.0f };
	static constexpr vec4_t white = { 1.0f, 1.0f, 1.0f, 1.0f };
	static constexpr vec4_t grey = { 0.7f, 0.7f, 0.7f, 0.9f };
	static constexpr vec4_t greyed = { 0.5f, 0.5f, 0.5f, 0.85f };
	const unsigned long long hidden = strtoull(cg_holsterHide.string, nullptr, 16);

	if (!mdWheel.open || !cg.snap)
	{
		return;
	}

	// the 640x480 screen is stretched to the window: squeeze x to keep the wheel round
	const float ax = cgs.glconfig.vidWidth > 0 && cgs.glconfig.vidHeight > 0
		? static_cast<float>(cgs.glconfig.vidHeight) * 640.0f / (static_cast<float>(cgs.glconfig.vidWidth) * 480.0f)
		: 1.0f;
	constexpr float mx = 320.0f, my = 240.0f;
	const int current = mdWheel.ring == 0 ? cg.weaponSelect : cg.forcepowerSelect;
	// the icons get smaller when many share the ring
	const float slotArc = mdWheel.numItems > 0
		? 2.0f * static_cast<float>(M_PI) * MDW_RADIUS / static_cast<float>(mdWheel.numItems) : MDW_ICON;
	const float iconSize = slotArc * 0.82f < MDW_ICON ? slotArc * 0.82f : MDW_ICON;

	CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, dim);
	cgi_R_SetColor(nullptr);
	CG_DrawPic(mx - MDW_ART_HALF * ax, my - MDW_ART_HALF, 2.0f * MDW_ART_HALF * ax, 2.0f * MDW_ART_HALF, mdWheel.panelShader);
	CG_MDWheel_DrawSlices(current);

	for (int n = 0; n < mdWheel.numItems; n++)
	{
		const int item = mdWheel.items[n];
		const float a = 2.0f * static_cast<float>(M_PI) * static_cast<float>(n) / static_cast<float>(mdWheel.numItems);
		const float size = n == mdWheel.hover ? iconSize * MDW_ICON_HOVER / MDW_ICON : iconSize;
		const float x = mx + sinf(a) * MDW_RADIUS * ax, y = my - cosf(a) * MDW_RADIUS;
		qhandle_t icon = 0;
		vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };

		if (mdWheel.ring == 0)
		{
			CG_RegisterWeapon(item);
			const int ammoIndex = weaponData[item].ammoIndex;
			const int perShot = weaponData[item].energyPerShot < weaponData[item].altEnergyPerShot
				? weaponData[item].energyPerShot : weaponData[item].altEnergyPerShot;
			const bool usable = !mdWheel.avail[n] || ammoIndex == AMMO_NONE || cg.snap->ps.ammo[ammoIndex] >= perShot;
			icon = usable || !cg_weapons[item].weaponIconNoAmmo ? cg_weapons[item].weaponIcon : cg_weapons[item].weaponIconNoAmmo;
			if (!mdWheel.avail[n])
			{
				color[3] = 0.25f; // not carried
			}
			else if (!usable)
			{
				color[3] = 0.5f;
			}
			// MD 2026-11-06: no red tint on a weapon whose holster is off (the Holster text says it)
		}
		else
		{
			icon = CG_ForcePowerIcon(showPowers[item]);
			if (!mdWheel.avail[n])
			{
				// not known: faded as a weapon not carried, with the icon's dimmed copy (it takes the colour; the
				// normal icon's shader ignores it)
				if (CG_MDWheel_OffIcon(n))
				{
					icon = force_icons_off[showPowers[item]];
					color[0] = color[1] = color[2] = 0.6f;
					color[3] = 0.45f;
				}
				else
				{
					color[0] = color[1] = color[2] = 0.45f;
					color[3] = 0.4f;
				}
			}
		}

		if (icon)
		{
			cgi_R_SetColor(color);
			CG_DrawPic(x - size * 0.5f * ax, y - size * 0.5f, size * ax, size, icon);
		}
	}
	cgi_R_SetColor(nullptr);
	CG_MDWheel_GreyUnknownForce(iconSize);

	// the centre: ring name, the pointed item, its ammo (or why it can't be picked), the controls
	CG_MDWheel_CenterText(my - 86.0f, 0.6f, gold, mdWheel.ring == 0 ? "WEAPONS" : "FORCE POWERS", ax);
	if (mdWheel.numItems == 0)
	{
		CG_MDWheel_CenterText(my - 20.0f, 0.7f, grey, mdWheel.ring == 0 ? "No weapons" : "No force powers", ax);
	}
	else if (mdWheel.hover >= 0)
	{
		const int item = mdWheel.items[mdWheel.hover];
		const bool avail = mdWheel.avail[mdWheel.hover];
		if (mdWheel.ring == 0 && item > WP_NONE && item < WP_NUM_WEAPONS)
		{
			CG_MDWheel_CenterText(my - 38.0f, 0.75f, avail ? white : greyed, CG_MDWheel_WeaponName(item), ax);
			if (!avail)
			{
				CG_MDWheel_CenterText(my - 12.0f, 0.6f, greyed, "Not carried", ax);
			}
			else
			{
				if (weaponData[item].ammoIndex != AMMO_NONE)
				{
					CG_MDWheel_CenterText(my - 12.0f, 0.6f, grey,
						va("Ammo: %d", cg.snap->ps.ammo[weaponData[item].ammoIndex]), ax);
				}
				if (item != WP_MELEE && item != WP_SABER && item != WP_THERMAL && item != WP_TRIP_MINE && item != WP_DET_PACK && item < 64)
				{
					CG_MDWheel_CenterText(my + 12.0f, 0.55f, grey,
						hidden & 1ull << item ? "Holster: Disabled" : "Holster: Enabled", ax);
				}
			}
		}
		else if (mdWheel.ring == 1)
		{
			char text[256] = {};
			if (!cgi_SP_GetStringTextString(CG_ForcePowerName(item), text, sizeof text))
			{
				Q_strncpyz(text, CG_ForcePowerName(item), sizeof text);
			}
			CG_MDWheel_CenterText(my - 26.0f, 0.75f, avail ? white : greyed, text, ax);
			if (!avail)
			{
				CG_MDWheel_CenterText(my - 2.0f, 0.6f, greyed, "Not known", ax);
			}
		}
	}
	CG_MDWheel_CenterText(my + 44.0f, 0.45f, grey,
		mdWheel.ring == 0 ? "Mouse wheel: force powers" : "Mouse wheel: weapons", ax);
	if (mdWheel.ring == 0)
	{
		CG_MDWheel_CenterText(my + 60.0f, 0.45f, grey, "Alt attack: holster", ax);
	}

	// the pointer
	CG_FillRect(mx + mdWheel.px * ax - 2.0f * ax, my + mdWheel.py - 2.0f, 4.0f * ax, 4.0f, white);
}
#else
void cg_next_inventory_f(void)
{
	if (!cg.snap)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg.itemSelect != -1)
	{
		cg.snap->ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(cg.itemSelect, IT_HOLDABLE);
	}
	BG_CycleInven(&cg.snap->ps, 1);

	if (cg.snap->ps.stats[STAT_HOLDABLE_ITEM])
	{
		cg.itemSelect = bg_itemlist[cg.snap->ps.stats[STAT_HOLDABLE_ITEM]].giTag;
		cg.invenSelectTime = cg.time;
	}
}

void cg_prev_inventory_f(void)
{
	if (!cg.snap)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg.itemSelect != -1)
	{
		cg.snap->ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(cg.itemSelect, IT_HOLDABLE);
	}
	BG_CycleInven(&cg.snap->ps, -1);

	if (cg.snap->ps.stats[STAT_HOLDABLE_ITEM])
	{
		cg.itemSelect = bg_itemlist[cg.snap->ps.stats[STAT_HOLDABLE_ITEM]].giTag;
		cg.invenSelectTime = cg.time;
	}
}

static void CG_AssetCache()
{
	cgDC.Assets.gradientBar = trap->R_RegisterShaderNoMip(ASSET_GRADIENTBAR);
	cgDC.Assets.fxBasePic = trap->R_RegisterShaderNoMip(ART_FX_BASE);
	cgDC.Assets.fxPic[0] = trap->R_RegisterShaderNoMip(ART_FX_RED);
	cgDC.Assets.fxPic[1] = trap->R_RegisterShaderNoMip(ART_FX_YELLOW);
	cgDC.Assets.fxPic[2] = trap->R_RegisterShaderNoMip(ART_FX_GREEN);
	cgDC.Assets.fxPic[3] = trap->R_RegisterShaderNoMip(ART_FX_TEAL);
	cgDC.Assets.fxPic[4] = trap->R_RegisterShaderNoMip(ART_FX_BLUE);
	cgDC.Assets.fxPic[5] = trap->R_RegisterShaderNoMip(ART_FX_CYAN);
	cgDC.Assets.fxPic[6] = trap->R_RegisterShaderNoMip(ART_FX_WHITE);
	cgDC.Assets.scrollBar = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR);
	cgDC.Assets.scrollBarArrowDown = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWDOWN);
	cgDC.Assets.scrollBarArrowUp = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWUP);
	cgDC.Assets.scrollBarArrowLeft = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWLEFT);
	cgDC.Assets.scrollBarArrowRight = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWRIGHT);
	cgDC.Assets.scrollBarThumb = trap->R_RegisterShaderNoMip(ASSET_SCROLL_THUMB);
	cgDC.Assets.sliderBar = trap->R_RegisterShaderNoMip(ASSET_SLIDER_BAR);
	cgDC.Assets.sliderThumb = trap->R_RegisterShaderNoMip(ASSET_SLIDER_THUMB);
}

// initialise the cg_entities structure - take into account the ghoul2 stl stuff
void CG_Init_CGents(void)
{
	memset(&cg_entities, 0, sizeof cg_entities);
}

void CG_InitItems(void)
{
	memset(cg_items, 0, sizeof cg_items);
}

/*
Ghoul2 Insert End
*/

extern playerState_t* cgSendPS[MAX_GENTITIES]; //is not MAX_CLIENTS because NPCs exceed MAX_CLIENTS
void CG_PmoveClientPointerUpdate();

void WP_SaberLoadParms();
void BG_VehicleLoadParms(void);

/*
=================
CG_Init

Called after every level change or subsystem restart
Will perform callbacks to make the loading info screen update.
=================
*/
void CG_Init(const int serverMessageNum, const int serverCommandSequence, const int clientNum)
{
	static gitem_t* item;
	char buf[64] = { 0 };

	BG_InitAnimsets(); //clear it out

	trap->RegisterSharedMemory(cg.sharedBuffer.raw);

	//Load external vehicle data
	BG_VehicleLoadParms();
	BG_LoadWeaponVariants(); // weapon variants (2026-10-31): the SJE guns (same file as the game, same order)
	BG_LoadPersonalShields(); // personal shields (2026-11-16): the HUD bar needs the capacities

	CG_Init_CGents();
	CG_Init_CG();
	CG_InitItems();

	//create the global jetpack instance
	CG_InitJetpackGhoul2();

	CG_PmoveClientPointerUpdate();

	//Load sabers.cfg data
	WP_SaberLoadParms();

	// this is kinda dumb as well, but I need to pre-load some fonts in order to have the text available
	//	to say I'm loading the assets.... which includes loading the fonts. So I'll set these up as reasonable
	//	defaults, then let the menu asset parser (which actually specifies the ingame fonts) load over them
	//	if desired during parse.  Dunno how legal it is to store in these cgDC things, but it causes no harm
	//	and even if/when they get overwritten they'll be legalised by the menu asset parser :-)
	//	CG_LoadFonts();
	cgDC.Assets.qhSmallFont = trap->R_RegisterFont("ocr_a");
	cgDC.Assets.qhMediumFont = trap->R_RegisterFont("ergoec");
	cgDC.Assets.qhBigFont = cgDC.Assets.qhMediumFont;

	memset(&cgs, 0, sizeof cgs);
	memset(cg_weapons, 0, sizeof cg_weapons);

	// menu font: overhead names and the weapon / force wheel (as MD8 / SP). After the memset: set before it, it was
	// always 0 and both fell back to the small fonts
	cgs.media.qhFontMenu = trap->R_RegisterFont("albertus_bold");

	cg.clientNum = clientNum;

	cgs.processedSnapshotNum = serverMessageNum;
	cgs.serverCommandSequence = serverCommandSequence;

	cg.loadLCARSStage = 0;

	cg.itemSelect = -1;
	cg.forceSelect = -1;

	// load a few needed things before we do any screen updates
	cgs.media.charsetShader = trap->R_RegisterShaderNoMip("gfx/2d/charsgrid_med");
	cgs.media.whiteShader = trap->R_RegisterShader("white");

	cgs.media.loadBarLED = trap->R_RegisterShaderNoMip("gfx/hud/load_tick");
	cgs.media.loadBarLEDCap = trap->R_RegisterShaderNoMip("gfx/hud/load_tick_cap");
	cgs.media.loadBarLEDSurround = trap->R_RegisterShaderNoMip("gfx/hud/mp_levelload");

	// Force HUD set up
	cg.forceHUDActive = qtrue;
	cg.forceHUDTotalFlashTime = 0;
	cg.forceHUDNextFlashTime = 0;

	cg.mishapHUDActive = qtrue;
	cg.mishapHUDTotalFlashTime = 0;
	cg.mishapHUDNextFlashTime = 0;

	cg.blockHUDActive = qtrue;
	cg.blockHUDTotalFlashTime = 0;
	cg.blockHUDNextFlashTime = 0;

	cg.messageLitActive = qfalse;

	int i = WP_NONE + 1;
	while (i <= LAST_USEABLE_WEAPON)
	{
		item = BG_FindItemForWeapon(i);

		if (item && item->icon && item->icon[0])
		{
			cgs.media.weaponIcons[i] = trap->R_RegisterShaderNoMip(item->icon);
			cgs.media.weaponIcons_NA[i] = trap->R_RegisterShaderNoMip(va("%s_na", item->icon));
		}
		else
		{
			//make sure it is zero'd (default shader)
			cgs.media.weaponIcons[i] = 0;
			cgs.media.weaponIcons_NA[i] = 0;
		}
		i++;
	}
	trap->Cvar_VariableStringBuffer("com_buildscript", buf, sizeof buf);
	if (atoi(buf))
	{
		trap->R_RegisterShaderNoMip("gfx/hud/w_icon_saberstaff");
		trap->R_RegisterShaderNoMip("gfx/hud/w_icon_duallightsaber");
	}
	i = 0;

	// HUD artwork for cycling inventory,weapons and force powers
	cgs.media.weaponIconBackground = trap->R_RegisterShaderNoMip("gfx/hud/background");
	cgs.media.weaponProngsOn = trap->R_RegisterShaderNoMip("gfx/hud/prong_on_w");
	cgs.media.weaponProngsOff = trap->R_RegisterShaderNoMip("gfx/hud/prong_off");
	cgs.media.forceProngsOn = trap->R_RegisterShaderNoMip("gfx/hud/prong_on_f");
	cgs.media.forceIconBackground = trap->R_RegisterShaderNoMip("gfx/hud/background_f");
	cgs.media.inventoryIconBackground = trap->R_RegisterShaderNoMip("gfx/hud/background_i");
	cgs.media.inventoryProngsOn = trap->R_RegisterShaderNoMip("gfx/hud/prong_on_i");
	cgs.media.load_SerenitySaberSystems = trap->R_RegisterShaderNoMip("gfx/hud/load_SerenitySaberSystems");

	//rww - precache holdable item icons here
	while (i < bg_numItems)
	{
		if (bg_itemlist[i].giType == IT_HOLDABLE)
		{
			if (bg_itemlist[i].icon)
			{
				// (the binoculars are the light amp goggles in a mission on a Jedi Outcast map, item 750)
				cgs.media.invenIcons[bg_itemlist[i].giTag] = trap->R_RegisterShaderNoMip(
					cgs.laGogglesMap && bg_itemlist[i].giTag == HI_BINOCULARS ? "gfx/hud/i_icon_goggles" : bg_itemlist[i].icon);
			}
			else
			{
				cgs.media.invenIcons[bg_itemlist[i].giTag] = 0;
			}
		}

		i++;
	}

	//rww - precache force power icons here
	i = 0;

	while (i < NUM_FORCE_POWERS)
	{
		cgs.media.forcePowerIcons[i] = trap->R_RegisterShaderNoMip(HolocronIcons[i]);
		// the weapon wheel's dimmed copy (0 when shaders/md_wheelicons.shader is not installed)
		{
			const char* base = HolocronIcons[i] ? strrchr(HolocronIcons[i], '/') : NULL;
			cg_forceIconsOff[i] = HolocronIcons[i]
				? trap->R_RegisterShaderNoMip(va("gfx/menus/weaponwheel/off/%s", base ? base + 1 : HolocronIcons[i])) : 0;
		}

		i++;
	}
	cgs.media.rageRecShader = trap->R_RegisterShaderNoMip("gfx/mp/f_icon_ragerec");

	//body decal shaders -rww
	cgs.media.bdecal_bodyburn1 = trap->R_RegisterShader("gfx/damage/bodyburnmark1");
	cgs.media.bdecal_saberglow = trap->R_RegisterShader("gfx/damage/saberglowmark");
	cgs.media.bdecal_burn1 = trap->R_RegisterShader("gfx/damage/bodybigburnmark1");
	cgs.media.mSaberDamageGlow = trap->R_RegisterShader("gfx/effects/saberDamageGlow");
	// force lightning burn marks (JKG burn line images, shaders/zz_lightningburn.shader; 2026-11-04)
	cgs.media.lightningBurnShader = trap->R_RegisterShader("gfx/burnmarks/lightningburn");
	cgs.media.lightningBurnAshShader = trap->R_RegisterShader("gfx/burnmarks/lightningburn_ash");
	cgs.media.lightningBurnGlowShader = trap->R_RegisterShader("gfx/burnmarks/lightningburn_glow");
	cgs.media.lightningBurnBodyShader = trap->R_RegisterShader("gfx/burnmarks/lightningburn_body");
	cgs.media.saberSliceCapShader = trap->R_RegisterShader("gfx/effects/saberslice_cap");

	//jk2 hud
	cgs.media.JK2HUDLeftFrame = trap->R_RegisterShaderNoMip("gfx/hud/JK2static_test");
	cgs.media.JK2HUDInnerLeft = trap->R_RegisterShaderNoMip("gfx/hud/JK2hudleft_innerframe");

	cgs.media.JK2HUDRightFrame = trap->R_RegisterShaderNoMip("gfx/hud/JK2hudrightframe");
	cgs.media.JK2HUDInnerRight = trap->R_RegisterShaderNoMip("gfx/hud/JK2hudright_innerframe");

	cgs.media.JK2HUDArmor1 = trap->R_RegisterShaderNoMip("gfx/hud/JK2armor1");
	cgs.media.JK2HUDArmor2 = trap->R_RegisterShaderNoMip("gfx/hud/JK2armor2");
	cgs.media.JK2HUDArmorTic = trap->R_RegisterShaderNoMip("gfx/hud/JK2armor_tic");

	cgs.media.JK2HUDHealth = trap->R_RegisterShaderNoMip("gfx/hud/JK2health");
	cgs.media.JK2HUDHealthTic = trap->R_RegisterShaderNoMip("gfx/hud/JK2health_tic");

	cgs.media.JK2HUDSaberStyleFast = trap->R_RegisterShaderNoMip("gfx/hud/JK2saber_stylesFast");
	cgs.media.JK2HUDSaberStyleMed = trap->R_RegisterShaderNoMip("gfx/hud/JK2saber_stylesMed");
	cgs.media.JK2HUDSaberStyleStrong = trap->R_RegisterShaderNoMip("gfx/hud/JK2saber_stylesStrong");
	cgs.media.JK2HUDSaberStyleDesann = trap->R_RegisterShaderNoMip("gfx/hud/JK2saber_stylesDesann");
	cgs.media.JK2HUDSaberStyleTavion = trap->R_RegisterShaderNoMip("gfx/hud/JK2saber_stylesTavion");
	cgs.media.JK2HUDSaberStyleStaff = trap->R_RegisterShaderNoMip("gfx/hud/JK2saber_stylesStaff");
	cgs.media.JK2HUDSaberStyleDuels = trap->R_RegisterShaderNoMip("gfx/hud/JK2saber_stylesDuals");

	cgs.media.messageLitOn = trap->R_RegisterShaderNoMip("gfx/hud/message_on");
	cgs.media.messageLitOff = trap->R_RegisterShaderNoMip("gfx/hud/message_off");
	cgs.media.messageObjCircle = trap->R_RegisterShaderNoMip("gfx/hud/objective_circle");

	// Load tics
	for (i = 0; i < MAX_TICS; i++)
	{
		JK2forceTicPos[i].tic = trap->R_RegisterShaderNoMip(JK2forceTicPos[i].file);
		JK2ammoTicPos[i].tic = trap->R_RegisterShaderNoMip(JK2ammoTicPos[i].file);
	}

	CG_RegisterCvars();

	CG_InitConsoleCommands();
	CG_MDWheel_Reset();

	cg.renderingThirdPerson = cg_thirdPerson.integer;

	cg.weaponSelect = WP_BRYAR_PISTOL;

	cgs.redflag = cgs.blueflag = -1; // For compatibily, default to unset for
	cgs.flagStatus = -1;
	// old servers

	// get the rendering configuration from the client system
	trap->GetGlconfig(&cgs.glconfig);
	cgs.screenXScale = cgs.glconfig.vidWidth / 640.0;
	cgs.screenYScale = cgs.glconfig.vidHeight / 480.0;

	// get the gamestate from the client system
	trap->GetGameState(&cgs.gameState);

	CG_TransitionPermanent(); //rwwRMG - added

	// check version
	const char* s = CG_ConfigString(CS_GAME_VERSION);
	if (strcmp(s, GAME_VERSION) != 0)
	{
		trap->Error(ERR_DROP, "Client/Server game mismatch: %s/%s", GAME_VERSION, s);
	}

	s = CG_ConfigString(CS_LEVEL_START_TIME);
	cgs.levelStartTime = atoi(s);

	CG_ParseServerinfo();

	trap->CM_LoadMap(cgs.mapname, qfalse);

	String_Init();

	cg.loading = qtrue; // force players to load instead of defer

	//make sure saber data is loaded before this! (so we can precache the appropriate hilts)
	CG_InitSiegeMode();

	// no weather until the map is loaded (CG_ApplyWeather below)
	cgWeatherReady = qfalse;
	BG_WeatherReset(&cgs.weather);
	CG_ServerWeatherRescan(); // (the gameplay copy of the server's weather: all of it now, new strings as they come)

	CG_RegisterSounds();

	CG_TrueViewInit();

	CG_RegisterGraphics();

	// the world is loaded: the weather this client shows (the server's, the player's r_weather choice, or none)
	cgWeatherReady = qtrue;
	CG_ApplyWeather();
	CG_ClothWindZonesUp();	// the map's pushers as wind for mesh cloth (cg_clothFans); a new renderer has none

	CG_RegisterClients(); // if low on memory, some clients will be deferred

	CG_AssetCache();
	CG_LoadHudMenu(); // load new hud stuff

	cg.loading = qfalse; // future players will be deferred

	CG_InitLocalEntities();

	CG_InitMarkPolys();

	// remove the last loading update
	cg.infoScreenText[0] = 0;

	// Make sure we have update values (scores)
	CG_SetConfigValues();

	CG_StartMusic(qfalse);

	CG_ClearLightStyles();

	trap->R_InitializeWireframeAutomap();

	CG_LoadingString("");

	CG_ShaderStateChanged();

	trap->S_ClearLoopingSounds();

	cg.distanceCull = trap->R_GetDistanceCull();

	CG_ParseEntitiesFromString();
	CG_MapStaticsUpdate(); // (those the server made things of before this client came)
	CG_MapCratesUpdate(); // (... and its big crates of brushes)
}

//makes sure returned string is in localized format
const char* CG_GetLocationString(const char* loc)
{
	static char text[1024] = { 0 };

	if (!loc || loc[0] != '@')
	{
		//just a raw string
		return loc;
	}

	trap->SE_GetStringTextString(loc + 1, text, sizeof text);
	return text;
}

//clean up all the ghoul2 allocations, the nice and non-hackly way -rww
void CG_KillCEntityG2(int entNum);

static void CG_DestroyAllGhoul2(void)
{
	int i = 0;

	//	Com_Printf("... CGameside GHOUL2 Cleanup\n");
	while (i < MAX_GENTITIES)
	{
		//free all dynamically allocated npc client info structs and ghoul2 instances
		CG_KillCEntityG2(i);
		i++;
	}

	//Clean the weapon instances
	CG_ShutDownG2Weapons();

	i = 0;
	while (i < MAX_ITEMS)
	{
		//and now for items
		int j = 0;
		while (j < MAX_ITEM_MODELS)
		{
			if (cg_items[i].g2Models[j] && trap->G2_HaveWeGhoul2Models(cg_items[i].g2Models[j]))
			{
				trap->G2API_CleanGhoul2Models(&cg_items[i].g2Models[j]);
				cg_items[i].g2Models[j] = NULL;
			}
			j++;
		}
		i++;
	}

	//Clean the global jetpack instance
	CG_CleanJetpackGhoul2();
}

/*
===============
CG_NextForcePower_f
===============
*/
void CG_NextForcePower_f(void)
{
	usercmd_t cmd = { 0 };
	if (!cg.snap)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	const int current = trap->GetCurrentCmdNumber();
	trap->GetUserCmd(current, &cmd);
	if (cmd.buttons & BUTTON_USE || CG_NoUseableForce())
	{
		cg_next_inventory_f();
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.forceSelect != -1)
	{
		cg.snap->ps.fd.forcePowerSelected = cg.forceSelect;
	}

	bg_cycle_force(&cg.snap->ps, 1);

	if (cg.snap->ps.fd.forcePowersKnown & 1 << cg.snap->ps.fd.forcePowerSelected)
	{
		cg.forceSelect = cg.snap->ps.fd.forcePowerSelected;
		cg.forceSelectTime = cg.time;
	}
}

/*
===============
CG_PrevForcePower_f
===============
*/
void CG_PrevForcePower_f(void)
{
	usercmd_t cmd = { 0 };
	if (!cg.snap)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	const int current = trap->GetCurrentCmdNumber();
	trap->GetUserCmd(current, &cmd);
	if (cmd.buttons & BUTTON_USE || CG_NoUseableForce())
	{
		cg_prev_inventory_f();
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}
	if (cg.forceSelect != -1)
	{
		cg.snap->ps.fd.forcePowerSelected = cg.forceSelect;
	}

	bg_cycle_force(&cg.snap->ps, -1);

	if (cg.snap->ps.fd.forcePowersKnown & 1 << cg.snap->ps.fd.forcePowerSelected)
	{
		cg.forceSelect = cg.snap->ps.fd.forcePowerSelected;
		cg.forceSelectTime = cg.time;
	}
}

static void _CG_MouseEvent(const int x, const int y)
{
	cgDC.cursorx = cgs.cursorX;
	cgDC.cursory = cgs.cursorY;
	CG_MouseEvent(x, y);
}

static qboolean CG_IncomingConsoleCommand(void)
{
	//rww - let mod authors filter client console messages so they can cut them off if they want.
	//return qtrue if the command is ok. Otherwise, you can set char 0 on the command str to 0 and return
	//qfalse to not execute anything, or you can fill conCommand in with something valid and return 0
	//in order to have that string executed in place. Some example code:
#if 0
	TCGIncomingConsoleCommand* icc = &cg.sharedBuffer.icc;
	if (strstr(icc->conCommand, "wait"))
	{ //filter out commands contaning wait
		Com_Printf("You can't use commands containing the string wait with MyMod v1.0\n");
		icc->conCommand[0] = 0;
		return qfalse;
	}
	else if (strstr(icc->conCommand, "blah"))
	{ //any command containing the string "blah" is redirected to "quit"
		strcpy(icc->conCommand, "quit");
		return qfalse;
	}
#endif
	return qtrue;
}

static void CG_GetOrigin(const int entID, vec3_t out)
{
	VectorCopy(cg_entities[entID].currentState.pos.trBase, out);
}

static void CG_GetAngles(const int entID, vec3_t out)
{
	VectorCopy(cg_entities[entID].currentState.apos.trBase, out);
}

static trajectory_t* CG_GetOriginTrajectory(const int entID)
{
	return &cg_entities[entID].nextState.pos;
}

static trajectory_t* CG_GetAngleTrajectory(const int entID)
{
	return &cg_entities[entID].nextState.apos;
}

static void _CG_ROFF_NotetrackCallback(const int entID, const char* notetrack)
{
	CG_ROFF_NotetrackCallback(&cg_entities[entID], notetrack);
}

static void CG_MapChange(void)
{
	// this may be called more than once for a given map change, as the server is going to attempt to send out
	// multiple broadcasts in hopes that the client will receive one of them
	cg.mMapChange = qtrue;
}

static void CG_AutomapInput(void)
{
	const autoMapInput_t* autoInput = &cg.sharedBuffer.autoMapInput;

	memcpy(&cg_autoMapInput, autoInput, sizeof(autoMapInput_t));

#if 0
	if (!arg0) //if this is non-0, it's actually a one-frame mouse event
		cg_autoMapInputTime = cg.time + 1000;
	else
#endif
	{
		if (cg_autoMapInput.yaw) cg_autoMapAngle[YAW] += cg_autoMapInput.yaw;
		if (cg_autoMapInput.pitch) cg_autoMapAngle[PITCH] += cg_autoMapInput.pitch;
		cg_autoMapInput.yaw = 0.0f;
		cg_autoMapInput.pitch = 0.0f;
	}
}

extern void CG_DrawDataPad(int page); // (cg_newDraw.c: SP's datapad)

static void CG_FX_CameraShake(void)
{
	TCGCameraShake* data = &cg.sharedBuffer.cameraShake;
	CG_DoCameraShake(data->mOrigin, data->mIntensity, data->mRadius, data->mTime);
}

/*
============
GetModuleAPI
============
*/

cgameImport_t* trap = NULL;

// ---------------------------------------------------------------------------------------------------------------
// HUD scale (cg_hudScale, SJE 2026-12-01): the cgame works with its own copy of the engine's import table, in
// which the 2D draw calls go through the functions below. While the HUD is drawn (CG_HudScaleBegin .. End) they
// scale every picture, text and scissor box on its way to the renderer - the HUD menus too, as ui_shared draws
// through trap - so every HUD part keeps its own layout and only gets smaller. Otherwise they pass it on as given.
// ---------------------------------------------------------------------------------------------------------------
static cgameImport_t cg_trapCopy;
static cgameImport_t cg_trapReal; // the engine's functions
static int cg_hudXMode = HUDX_OFF;
static float cg_hudXScale = 1.0f;

void CG_HudScaleBegin(const int mode)
{
	float s = cg_hudScale.value;
	if (s < 0.25f)
	{
		s = 0.25f;
	}
	if (s > 1.1f)
	{
		s = 1.1f; // SJE 2026-12-02: up to 1.1 (the menu slider goes 0.6 .. 1.1)
	}
	cg_hudXScale = s;
	cg_hudXMode = s != 1.0f ? mode : HUDX_OFF;
}

void CG_HudScaleEnd(void)
{
	cg_hudXMode = HUDX_OFF;
	cg_hudXScale = 1.0f;
}

static void CG_HudXRect(float* x, float* y, float* w, float* h)
{
	if (cg_hudXMode == HUDX_OFF)
	{
		return;
	}
	const float s = cg_hudXScale;
	const float x0 = *x, x1 = *x + *w, y0 = *y, y1 = *y + *h;
	const float lo = x0 < x1 ? x0 : x1, hi = x0 < x1 ? x1 : x0;
	const float top = y0 < y1 ? y0 : y1, bottom = y0 < y1 ? y1 : y0;
	float ax = 320.0f, ay = 480.0f; // HUDX_CENTER: towards the bottom centre
	float nx0 = 0.0f, nx1 = 0.0f;
	if (cg_hudXMode == HUDX_AUTO)
	{
		// towards the corner / edge the piece is in (a piece across the middle shrinks towards the middle)
		ax = hi <= 320.0f ? 0.0f : lo >= 320.0f ? 640.0f : 320.0f;
		ay = bottom <= 240.0f ? 0.0f : top >= 240.0f ? 480.0f : 240.0f;
	}
	if (cg_hudXMode == HUDX_STRETCH)
	{
		// every edge follows its own side, so a bar between the two HUD bezels still reaches both of them
		nx0 = x0 <= 320.0f ? x0 * s : 640.0f - (640.0f - x0) * s;
		nx1 = x1 <= 320.0f ? x1 * s : 640.0f - (640.0f - x1) * s;
	}
	else
	{
		nx0 = ax + (x0 - ax) * s;
		nx1 = ax + (x1 - ax) * s;
	}
	*x = nx0;
	*w = nx1 - nx0;
	*y = ay + (y0 - ay) * s;
	*h = ay + (y1 - ay) * s - *y;
}

static void CG_HudX_DrawStretchPic(float x, float y, float w, float h, float s1, float t1, float s2, float t2,
	qhandle_t hShader)
{
	CG_HudXRect(&x, &y, &w, &h);
	cg_trapReal.R_DrawStretchPic(x, y, w, h, s1, t1, s2, t2, hShader);
}

static void CG_HudX_DrawRotatePic(float x, float y, float w, float h, float s1, float t1, float s2, float t2,
	float a1, qhandle_t hShader)
{
	CG_HudXRect(&x, &y, &w, &h);
	cg_trapReal.R_DrawRotatePic(x, y, w, h, s1, t1, s2, t2, a1, hShader);
}

static void CG_HudX_DrawRotatePic2(float x, float y, float w, float h, float s1, float t1, float s2, float t2,
	float a1, qhandle_t hShader)
{
	CG_HudXRect(&x, &y, &w, &h);
	cg_trapReal.R_DrawRotatePic2(x, y, w, h, s1, t1, s2, t2, a1, hShader);
}

static void CG_HudX_Scissor(float x, float y, float w, float h)
{
	CG_HudXRect(&x, &y, &w, &h);
	cg_trapReal.R_Scissor(x, y, w, h);
}

static void CG_HudX_Font_DrawString(int ox, int oy, const char* text, const float* rgba, int setIndex,
	int iCharLimit, float scale)
{
	if (cg_hudXMode != HUDX_OFF && text)
	{
		// the text box moves like a picture would, the letters get smaller by the same amount
		float x = (float)ox, y = (float)oy;
		float w = (float)cg_trapReal.R_Font_StrLenPixels(text, setIndex, scale);
		float h = (float)cg_trapReal.R_Font_HeightPixels(setIndex, scale);
		CG_HudXRect(&x, &y, &w, &h);
		ox = (int)(x >= 0.0f ? x + 0.5f : x - 0.5f);
		oy = (int)(y >= 0.0f ? y + 0.5f : y - 0.5f);
		scale *= cg_hudXScale;
	}
	cg_trapReal.R_Font_DrawString(ox, oy, text, rgba, setIndex, iCharLimit, scale);
}

Q_EXPORT cgameExport_t* QDECL GetModuleAPI(const int apiVersion, cgameImport_t* import)
{
	static cgameExport_t cge = { 0 };

	assert(import);
	// HUD scale: our own copy of the import table, with the 2D draw calls going through CG_HudX_* (see above)
	cg_trapReal = *import;
	cg_trapCopy = *import;
	cg_trapCopy.R_DrawStretchPic = CG_HudX_DrawStretchPic;
	cg_trapCopy.R_DrawRotatePic = CG_HudX_DrawRotatePic;
	cg_trapCopy.R_DrawRotatePic2 = CG_HudX_DrawRotatePic2;
	cg_trapCopy.R_Scissor = CG_HudX_Scissor;
	cg_trapCopy.R_Font_DrawString = CG_HudX_Font_DrawString;
	trap = &cg_trapCopy;
	Com_Printf = trap->Print;
	Com_Error = trap->Error;

	memset(&cge, 0, sizeof cge);

	if (apiVersion != CGAME_API_VERSION)
	{
		trap->Print("Mismatched CGAME_API_VERSION: expected %i, got %i\n", CGAME_API_VERSION, apiVersion);
		return NULL;
	}

	cge.Init = CG_Init;
	cge.Shutdown = CG_Shutdown;
	cge.ConsoleCommand = CG_ConsoleCommand;
	cge.DrawActiveFrame = CG_DrawActiveFrame;
	cge.CrosshairPlayer = CG_CrosshairPlayer;
	cge.LastAttacker = CG_LastAttacker;
	cge.KeyEvent = CG_KeyEvent;
	cge.MouseEvent = _CG_MouseEvent;
	cge.EventHandling = CG_EventHandling;
	cge.PointContents = C_PointContents;
	cge.GetLerpOrigin = C_GetLerpOrigin;
	cge.GetLerpData = C_GetLerpData;
	cge.Trace = C_Trace;
	cge.G2Trace = C_G2Trace;
	cge.G2Mark = C_G2Mark;
	cge.RagCallback = CG_RagCallback;
	cge.IncomingConsoleCommand = CG_IncomingConsoleCommand;
	cge.NoUseableForce = CG_NoUseableForce;
	cge.GetOrigin = CG_GetOrigin;
	cge.GetAngles = CG_GetAngles;
	cge.GetOriginTrajectory = CG_GetOriginTrajectory;
	cge.GetAngleTrajectory = CG_GetAngleTrajectory;
	cge.ROFF_NotetrackCallback = _CG_ROFF_NotetrackCallback;
	cge.MapChange = CG_MapChange;
	cge.AutomapInput = CG_AutomapInput;
	cge.MiscEnt = CG_MiscEnt;
	cge.CameraShake = CG_FX_CameraShake;
	cge.DrawDataPad = CG_DrawDataPad;

	return &cge;
}
#endif
