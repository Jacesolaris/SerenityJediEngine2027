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

#ifdef XCVAR_PROTO
#define XCVAR_DEF( name, defVal, update, flags ) extern vmCvar_t name;
#endif

#ifdef XCVAR_DECL
#define XCVAR_DEF( name, defVal, update, flags ) vmCvar_t name;
#endif

#ifdef XCVAR_LIST
#define XCVAR_DEF( name, defVal, update, flags ) { & name , #name , defVal , update , flags },
#endif

XCVAR_DEF(bg_fighterAltControl, "0", NULL, CVAR_SYSTEMINFO)
XCVAR_DEF(g_fighterArcade, "1", NULL, CVAR_SYSTEMINFO)	// (2026-10-13) fighter flight model, value from the server (bg prediction)
XCVAR_DEF(g_fighterTurnScale, "1.6", NULL, CVAR_SYSTEMINFO)	// (2026-10-13) fighter turn rate scale, value from the server (bg prediction)
XCVAR_DEF(g_vehicleModernControls, "1", NULL, CVAR_SYSTEMINFO)	// (2026-12-12) swoop / speeder handling, value from the server (bg prediction, SpeederNPC.c; the chase camera, cg_view.c)
XCVAR_DEF(g_speederTurnScale, "1", NULL, CVAR_SYSTEMINFO)	// (2026-12-12) swoop / speeder turn rate scale, value from the server (bg prediction)
XCVAR_DEF(cg_fighterCamTight, "1", NULL, CVAR_ARCHIVE)	// (2026-10-13) fighters: 1 = closer chase camera that does not swing out when strafing, 0 = the old camera
XCVAR_DEF(cg_vehCamPreset, "1", NULL, CVAR_ARCHIVE)	// (2026-12-14) vehicle camera: 1 = the player's camera preset shapes it, 0 = the vehicle's camera alone
XCVAR_DEF(cg_vehCamDistance, "1", NULL, CVAR_ARCHIVE)	// (2026-12-14) vehicle camera: x its range, 0.5 .. 3 (the "vehcam" command steps it: normal, far, very far, close)
XCVAR_DEF(cg_vehCamFx, "1", NULL, CVAR_ARCHIVE)	// (2026-12-14) vehicle camera: the pilot's speed effects (pulls back, wider view, kick, shake, lean), 0 = off .. 2
XCVAR_DEF(cg_vehCamShake, "1", NULL, CVAR_ARCHIVE)	// (2026-12-14) vehicle camera: the shake in a boost, 0 = none .. 2
XCVAR_DEF(cg_vehCamRoll, "0.25", NULL, CVAR_ARCHIVE)	// (2026-12-14) vehicle camera: the part of the vehicle's bank it leans with, 0 = none
XCVAR_DEF(g_repulseHoverHeight, "90", NULL, CVAR_SYSTEMINFO)	// Force Repulse hover height, value from the server (bg_pmove)
XCVAR_DEF(broadsword, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_animBlend, "1", NULL, CVAR_NONE)
XCVAR_DEF(cg_animSpeed, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_auraShell, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_autoSwitch, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_bobPitch, "0.002", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_bobRoll, "0.002", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_bobUp, "0.005", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_cameraOrbit, "0", NULL, CVAR_CHEAT)
XCVAR_DEF(cg_cameraOrbitDelay, "50", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_centerTime, "8", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_chatBeep, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_chatBox, "10000", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_chatBoxHeight, "350", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_crosshairForceHint, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_crosshairHealth, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_crosshairSize, "20", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_crosshairX, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_crosshairY, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_currentSelectedPlayer, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_draw2D, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_draw3DIcons, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawAmmoWarning, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawCrosshair, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawCrosshairNames, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_DrawCrosshairItem, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawEnemyInfo, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawFPS, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_clothForcePush, "2", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_clothExplosion, "2", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_clothMapExplosion, "2", NULL, CVAR_ARCHIVE)	// the map's explosions (crates, barrels, breakables) blow capes and robes (0 = off, 2 = twice as strong)
XCVAR_DEF(cg_clothFans, "2", CG_ClothWindZones, CVAR_ARCHIVE)	// the map's pushers (jump pads, air streams) blow capes and robes (0 = off, 2 = stream twice as far ahead of the push)
XCVAR_DEF(cg_traceCull, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_weather, "1", CG_WeatherCvarChanged, CVAR_ARCHIVE) // 0: show no weather at all (r_weather picks which)
XCVAR_DEF(r_weather, "0", CG_WeatherCvarChanged, CVAR_ARCHIVE) // menu weather selector: 0 the map's / server's, 1-9 own preset
XCVAR_DEF(cg_drawFriend, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawGun, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawIcons, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawRadar, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_dynamicHud, "1", NULL, CVAR_ARCHIVE) // the HUD fades out when the player is not in action (CG_DynamicHudAlpha)
XCVAR_DEF(cg_dynamicHudTime, "15000", NULL, CVAR_ARCHIVE) // ms the HUD stays after the last action before it fades out
XCVAR_DEF(cg_dynamicHudRange, "1024", NULL, CVAR_ARCHIVE) // an enemy in sight within this range keeps the HUD on
XCVAR_DEF(cg_drawRewards, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawScores, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawSnapshot, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawStatus, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_hudScale, "0.7", NULL, CVAR_ARCHIVE) // HUD size, 0.25 .. 1.1 (1 = the original size; SJE 2026-12-01, menu slider 0.6 .. 1.1)
XCVAR_DEF(cg_drawTeamOverlay, "0", CG_TeamOverlayChange, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawTimer, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawVehLeadIndicator, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_dynamicCrosshair, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_adaptiveCrosshair, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(g_saberTargetLock, "1", NULL, CVAR_ARCHIVE) // hold block with a saber: the view turns to the enemy nearest the crosshair (cg_draw.c CG_SaberTargetLock)
XCVAR_DEF(g_vehicleTargetLock, "1", NULL, CVAR_ARCHIVE) // hold block piloting an armed vehicle: it steers gently to the enemy nearest the crosshair (cg_draw.c CG_VehicleTargetLock)
XCVAR_DEF(g_aimConverge, "1", NULL, CVAR_SYSTEMINFO) // (2026-12-21) the server's: my gun shoots at the middle of my screen, the crosshair stays there (cg_draw.c CG_PlayerAimRay); the same default as the game's (one cvar on a listen server)
XCVAR_DEF(cg_camView, "", NULL, CVAR_ARCHIVE | CVAR_USERINFO) // (2026-12-21) my view with a gun in hand and my camera settings, for the server's aim (cg_view.c CG_UpdateCamView); set by the cgame
XCVAR_DEF(g_gunTargetLock, "1", NULL, CVAR_ARCHIVE) // 1: aiming a gun (walk + block), 2: any gun in the hand - the aim is pulled onto the enemy nearest the crosshair in a small arc (cg_draw.c CG_GunTargetLock)
XCVAR_DEF(cg_dynamicCrosshairPrecision, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_debugAnim, "0", NULL, CVAR_CHEAT)
XCVAR_DEF(cg_gaitBlend, "250", NULL, CVAR_ARCHIVE) // ms legs + upper body blend from one walk / run cycle into another (SP g_gaitBlend; 0 = 100 as before)
XCVAR_DEF(cg_gaitBlendSide, "400", NULL, CVAR_ARCHIVE) // ms of the blend from a side step into the one to the other side (SP g_gaitBlendSide; 0 = cg_gaitBlend)
XCVAR_DEF(cg_gaitBlendRunning, "1", NULL, CVAR_ARCHIVE) // the walk / run cycle blended from keeps running during the blend (SP g_gaitBlendRunning; 0 = held on one frame as before)
XCVAR_DEF(cg_gaitFootMatch, "1", NULL, CVAR_ARCHIVE) // a new walk / run cycle starts at the same point of the step, by the right-foot step events (SP g_gaitFootMatch)
XCVAR_DEF(cg_debugGun, "0", NULL, CVAR_CHEAT)
XCVAR_DEF(cg_debugSaber, "0", NULL, CVAR_CHEAT)
XCVAR_DEF(cg_debugPosition, "0", NULL, CVAR_CHEAT)
XCVAR_DEF(cg_debugEvents, "0", NULL, CVAR_CHEAT)
XCVAR_DEF(cg_duelHeadAngles, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_dismember, "2", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_saberSliceCaps, "0", NULL, CVAR_ARCHIVE) // old saber slice cut face discs: 0 off (the renderers draw the inside of the model), 1 vanilla renderer only, 2 always
XCVAR_DEF(cg_saberSliceCoolTime, "6000", NULL, CVAR_ARCHIVE) // ms for a saber cut face to cool from orange to dark red
XCVAR_DEF(cg_saberSliceGone, "1", NULL, CVAR_ARCHIVE) // DH 2026-12-03: a cut's glowing face and embers only where the body or piece has that face (0 = as before)
XCVAR_DEF(cg_ragGripSwing, "1", NULL, CVAR_ARCHIVE) // DH 2026-12-03: a dead body held by Force Grip / Grasp hangs by the head and swings (0 = as before)
XCVAR_DEF(cg_ragGripSwingPace, "2.5", NULL, CVAR_NONE) // ... how fast its joints follow while it is held (the solver's own pace: 0.4)
XCVAR_DEF(cg_limbLimp, "1", NULL, CVAR_ARCHIVE) // DH 2026-12-03: a cut-off part's joints give way - an arm bends at the elbow, a trunk's arms and head hang (cg_limbbody.c; 0 = every part one rigid piece)
XCVAR_DEF(cg_limbHoldSwing, "1", NULL, CVAR_ARCHIVE) // DH 2026-12-04: a cut-off part in the grip hangs on the point it was taken by and swings (cg_limbbody.c; 0 = carried stiff)
XCVAR_DEF(cg_ragCutLimbs, "1", NULL, CVAR_ARCHIVE) // DH 2026-12-03: a body's ragdoll has no collision points on limbs that have been cut off (0 = as before)
XCVAR_DEF(cg_saberStuckRag, "1", NULL, CVAR_ARCHIVE) // DH 2026-12-03: a body with a thrown saber stuck in it becomes a ragdoll all the same (0 = never a ragdoll, as before)
XCVAR_DEF(cg_deferPlayers, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_errorDecay, "100", NULL, CVAR_NONE)
XCVAR_DEF(cg_fallingBob, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_footsteps, "3", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_forceModel, "0", CG_ForceModelChange, CVAR_ARCHIVE)
XCVAR_DEF(cg_saberlockfov, "60", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_fov, "80", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_fovAspectAdjust, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_sprintFov, "15", NULL, CVAR_ARCHIVE) // sprint camera (2026-10-31): degrees the view widens while sprinting (0 = off; the original used 20)
XCVAR_DEF(cg_sprintFovTime, "300", NULL, CVAR_ARCHIVE) // sprint camera: ms to ease in / out
XCVAR_DEF(cg_fovViewmodel, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_fovViewmodelAdjust, "1", NULL, CVAR_ARCHIVE)
#if 0
XCVAR_DEF(cg_fpls, "0", NULL, CVAR_NONE)
#endif
XCVAR_DEF(cg_g2TraceLod, "2", NULL, CVAR_NONE)
XCVAR_DEF(cg_ghoul2Marks, "16", NULL, CVAR_SYSTEMINFO)
XCVAR_DEF(cg_gunX, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_gunY, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_gunZ, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_hudFiles, "ui/sje-hud.txt", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_jumpSounds, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_lagometer, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_marks, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_noPlayerAnims, "0", NULL, CVAR_CHEAT)
XCVAR_DEF(cg_noPredict, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_noProjectileTrail, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_predictItems, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_renderToTextureFX, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_repeaterOrb, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_runPitch, "0.002", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_runRoll, "0.005", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_saberClientVisualCompensation, "1", NULL, CVAR_NONE)
XCVAR_DEF(cg_saberContact, "1", NULL, CVAR_NONE)
// 0 (as SP and base JKA): saber wall marks are mark polys - 10 s, a 1.5 s glow, at most MAX_MARK_POLYS of them.
// 1: FX polys that stay cg_saberDynamicMarkTime ms (they piled up in the FX pool).
XCVAR_DEF(cg_saberDynamicMarks, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_saberDynamicMarkTime, "10000", NULL, CVAR_NONE) // as SP: burn marks last MARK_TOTAL_TIME (10 s), was 60000
XCVAR_DEF(cg_saberModelTraceEffect, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_saberTrail, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_scoreboardBots, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_scorePlums, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_stereoSeparation, "0.4", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_shadows, "3", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_simpleItems, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_showMiss, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_showVehBounds, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_showVehMiss, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_smoothCamera, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_smoothClients, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_snapshotTimeout, "10", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_speedTrail, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_precacheWeaponVariants, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_gunCounters, "1", NULL, CVAR_ARCHIVE) // 2026-11-16: ammo counters on the SJE guns' first-person models
XCVAR_DEF(cg_variantViewModels, "1", NULL, CVAR_ARCHIVE) // 2026-11-16: the SJE guns use their own first-person models
XCVAR_DEF(cg_saberLightRadius, "0.703125", NULL, CVAR_ARCHIVE) // saber-only light (DH 2026-10-27): cg_saberLightRadius / cg_saberLightIntensity scale only lightsaber light, on top of r_dlightRadius / r_dlightIntensity (1 = as before)
XCVAR_DEF(cg_saberLightIntensity, "1.070312", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_stats, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_teamChatBeep, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_teamChatsOnly, "0", NULL, CVAR_ARCHIVE)
// (DH 2026-12-07) voice chat, kept by the engine (client/cl_voip.cpp): who talks (bit mask, hex) + show it or not
XCVAR_DEF(cl_voipSpeakers, "0000000000000000", NULL, CVAR_ROM | CVAR_TEMP)
XCVAR_DEF(cl_voipShowSpeakers, "1", NULL, CVAR_ARCHIVE)
// (DH 2026-12-10) the one human against bots in a team game: his bot teammates' voice lines are heard map-wide and
// show on the voice chat list like a real player talking (cg_draw.c CG_BotVoice*)
XCVAR_DEF(cg_voipBotTeammates, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_thirdPerson, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_thirdPersonAlpha, "1.0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_thirdPersonAngle, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_thirdPersonCameraDamp, "0.3", NULL, CVAR_NONE)
XCVAR_DEF(cg_thirdPersonHorzOffset, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_thirdPersonPitchOffset, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_thirdPersonRange, "90", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_turnInPlace, "1", NULL, CVAR_ARCHIVE) // standing, the legs stay and step round with a turn clip: 0 as before, 1 every figure, 2 the own figure only
XCVAR_DEF(cg_turnInPlaceBlend, "1", NULL, CVAR_NONE) // into and out of a step the pose is blended; 0: in one frame
XCVAR_DEF(cg_turnInPlaceDebug, "0", NULL, CVAR_NONE) // prints the own figure's steps
XCVAR_DEF(cg_turnInPlaceMax, "80", NULL, CVAR_NONE) // degrees view against legs past which the legs are dragged along
XCVAR_DEF(cg_turnInPlaceStart, "60", NULL, CVAR_NONE) // degrees view against legs at which the legs step round
XCVAR_DEF(cg_thirdPersonSpecialCam, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_thirdPersonTargetDamp, "0.5", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_thirdPersonVertOffset, "16", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_timescaleFadeEnd, "1", NULL, CVAR_NONE)
XCVAR_DEF(cg_timescaleFadeSpeed, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_viewsize, "100", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_weaponBob, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cl_paused, "0", NULL, CVAR_ROM)
XCVAR_DEF(com_buildScript, "0", NULL, CVAR_NONE)
XCVAR_DEF(com_cameraMode, "0", NULL, CVAR_CHEAT)
XCVAR_DEF(com_optvehtrace, "0", NULL, CVAR_NONE)
XCVAR_DEF(debugBB, "0", NULL, CVAR_NONE)
XCVAR_DEF(forcepowers, DEFAULT_FORCEPOWERS, NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(g_synchronousClients, "0", NULL, CVAR_SYSTEMINFO)
XCVAR_DEF(model, "jedi_hm/head_b1|torso_b1|lower_b1", NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(pmove_fixed, "0", NULL, CVAR_SYSTEMINFO)
XCVAR_DEF(pmove_float, "0", NULL, CVAR_SYSTEMINFO)
XCVAR_DEF(pmove_msec, "8", NULL, CVAR_SYSTEMINFO)
XCVAR_DEF(r_autoMap, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(r_autoMapX, "496", NULL, CVAR_ARCHIVE)
XCVAR_DEF(r_autoMapY, "32", NULL, CVAR_ARCHIVE)
XCVAR_DEF(r_autoMapW, "128", NULL, CVAR_ARCHIVE)
XCVAR_DEF(r_autoMapH, "128", NULL, CVAR_ARCHIVE)
XCVAR_DEF(sv_running, "0", CG_SVRunningChange, CVAR_ROM)
XCVAR_DEF(teamoverlay, "0", NULL, CVAR_ROM | CVAR_USERINFO)
XCVAR_DEF(timescale, "1", NULL, CVAR_CHEAT)
XCVAR_DEF(ui_about_gametype, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_fraglimit, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_capturelimit, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_duellimit, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_timelimit, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_maxclients, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_dmflags, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_mapname, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_hostname, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_needpass, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_about_botminplayers, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_myteam, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm1_c0_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm1_c1_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm1_c2_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm1_c3_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm1_c4_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm1_c5_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm1_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm2_c0_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm2_c1_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm2_c2_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm2_c3_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm2_c4_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm2_c5_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm2_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_tm3_cnt, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(cg_SFXSabers, "3", NULL, CVAR_ARCHIVE)
XCVAR_DEF(rgb_saber1, "0,0,0", NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(rgb_saber2, "0,0,0", NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(saber1_skin, "", NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(saber2_skin, "", NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(rgb_script1, ":255,0,255:500:0,0,255:500:", NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(rgb_script2, ":0,255,255:500:0,0,255:500:", NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(team_sabercolours, "2", NULL, CVAR_ARCHIVE)
XCVAR_DEF(ui_menubrief, "0", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(cg_holsteredweapons, "2", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_holsterHide, "", NULL, CVAR_ARCHIVE | CVAR_USERINFO)	// the guns not carried on the body (hex mask of weapon numbers; weapon wheel "Holster"), sent to the others as "hh"
XCVAR_DEF(cg_ignitionSpeed, "1.0", NULL, CVAR_ARCHIVE) // saber ignition / retraction speed, as SP (CG_SaberIgnitionStep)
XCVAR_DEF(cg_ignitionSpeedstaff, "1.0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_ignitionSpeedvader, "0.8", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_holsterdebug, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_holsterdebug_boneindex, "0", NULL, CVAR_NONE)
XCVAR_DEF(cg_holsterdebug_posoffset, "0.0 0.0 0.0", NULL, CVAR_NONE)
XCVAR_DEF(cg_holsterdebug_angoffset, "0.0 0.0 0.0", NULL, CVAR_NONE)

XCVAR_DEF(cg_trueguns, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_trueroll, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_trueflip, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_truespin, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_truemoveroll, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_truesaberonly, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_trueeyeposition, "0.0", NULL, CVAR_NONE)
XCVAR_DEF(cg_trueinvertsaber, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_truefov, "90", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_truebobbing, "1", NULL, CVAR_ARCHIVE)

XCVAR_DEF(g_vehAutoAimLead, "0", NULL, CVAR_ARCHIVE)

XCVAR_DEF(SJE_clientplugin, CURRENT_SJE_CLIENTVERSION, NULL, CVAR_USERINFO | CVAR_ROM)
XCVAR_DEF(cg_centerfailTime, "20", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_awardsounds, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersGlowSize, "0.6f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSize, "0.5f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_saberSolidCore, "0", NULL, CVAR_ARCHIVE) // 0 = additive core as before, 1 = solid core, 2 = solid + white-hot centre
XCVAR_DEF(cg_saberLightClassic, "1", NULL, CVAR_ARCHIVE) // 1 = saber light ignores r_dlightIntensity / r_dlightRadius (as SJE2026), 0 = boosted

XCVAR_DEF(cg_SFXSabersGlowSizeBF2, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSizeBF2, "0.5f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersGlowSizeSFX, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSizeSFX, "0.5f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersGlowSizeEP1, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSizeEP1, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersGlowSizeEP2, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSizeEP2, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersGlowSizeEP3, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSizeEP3, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersGlowSizeOT, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSizeOT, "0.9f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersGlowSizeTFA, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSizeTFA, "0.8f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersGlowSizeCSM, "1.0f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSizeCSM, "1.0f", NULL, CVAR_ARCHIVE)

XCVAR_DEF(cg_gunMomentumDamp, "0.001", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_gunMomentumFall, "0.5", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_gunMomentumEnable, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_gunMomentumInterval, "75", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_rollSounds, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawwidescreenmodemp, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SpinningBarrels, "1", NULL, CVAR_ROM | CVAR_INTERNAL) // the repeater's and the Z-6's barrels spin (as MovieDuels)
XCVAR_DEF(cg_weaponcrosshairs, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_crosshairDualSize, "30", NULL, CVAR_ARCHIVE)
XCVAR_DEF(g_DebugSaberCombat, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(d_attackinfo, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(com_outcast, "0", NULL, CVAR_SYSTEMINFO) // the server's value (systeminfo): JKO on a Jedi Outcast map, as the server sets it (2026-12-12)
XCVAR_DEF(cg_outcastpusheffect, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(g_SaberInnonblockableAttackWarning, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(g_IsSaberDoingAttackDamage, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(g_AllowLedgeGrab, "1", NULL, CVAR_SYSTEMINFO)
XCVAR_DEF(g_ledgeGrabMinAir, "16", NULL, CVAR_SYSTEMINFO) // a ledge is grabbed only with the feet this high off the floor (DH 2026-10-26; 0 = old)
XCVAR_DEF(g_ledgeGrabModern, "1", NULL, CVAR_SYSTEMINFO) // the server's value: 1 = the modern ledge grab (DH 2026-12-12) with the mantle, 2 = without the mantle, 0 = the old one
XCVAR_DEF(g_ledgeGrabBigSpeed, "200", NULL, CVAR_SYSTEMINFO) // the server's value: the speed at the ledge from which the big grab clip plays (the prediction picks the same clip)
XCVAR_DEF(g_saberLockCinematicCamera, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_saberLockMeter, "1", NULL, CVAR_ARCHIVE) // saber lock meter at the bottom of the screen (2026-11-09)
XCVAR_DEF(g_AimingCinematicCamera, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_aimShoulder, "1", NULL, CVAR_ARCHIVE)	// aiming camera over the right shoulder (x model size); 0 = centred
XCVAR_DEF(cg_aimCamHorzOffset, "0", NULL, CVAR_ARCHIVE)	// aiming camera's side offset, used instead of cg_thirdPersonHorzOffset (same on every camera preset)
XCVAR_DEF(cg_oversizedview, "110", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_undersizedview, "60", NULL, CVAR_ARCHIVE)
XCVAR_DEF(com_rend2, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_textprintscale, "0.66f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_subtitles, "0", NULL, CVAR_ARCHIVE) // SP g_subtitles: the text of the scripts' voice lines; 1 = all, 2 = in cutscenes only (2026-12-22)
XCVAR_DEF(g_noIgniteTwirl, "0", NULL, CVAR_SYSTEMINFO)
XCVAR_DEF(in_joystick, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_scaleJoystickSensitivity, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_debugHealthBars, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawblockpointbar, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawStaminaBar, "1", NULL, CVAR_ARCHIVE) // the stamina (saber fatigue) bar with the block point bars over the heads (2026-11-03)
XCVAR_DEF(cg_drawAirBar, "1", NULL, CVAR_ARCHIVE) // blue breath bar above the HUD while air runs out under water (DH 2026-10-25)
XCVAR_DEF(cg_missingSoundsSilent, "1", NULL, CVAR_ARCHIVE) // a model without a sound file of its own plays nothing, not the generic voice (DH 2026-10-26; 0 = old)
XCVAR_DEF(g_allowattackordermarker, "0", NULL, CVAR_ARCHIVE) // show the enemy marked by my ally attack order
XCVAR_DEF(cg_drawfatiguepointbar, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(g_Bloodmist, "1", NULL, CVAR_ARCHIVE) // SP: blood mist from cut humanoid limbs instead of smoke (cg_ents.c CG_LimbCutEffect) (DH 2026-11-11)

XCVAR_DEF(cg_lightningFxInterval, "50", NULL, CVAR_ARCHIVE) // force lightning (DH 2026-11-02): ms between new copies of the bolt effect from the hands (fewer overlapping lines); 16 = as before
XCVAR_DEF(cg_lightningMarks, "1", NULL, CVAR_ARCHIVE) // force lightning leaves fading scorch marks on walls and burn marks on bodies (DH 2026-11-02); 0 = off
XCVAR_DEF(cg_lightningMarkInterval, "100", NULL, CVAR_ARCHIVE) // ms between lightning scorch marks per caster
XCVAR_DEF(cg_footIK, "1", NULL, CVAR_ARCHIVE) // a figure's feet sit on the ground under them (cg_players.c CG_FootIK, SP cg_footIK; 0 = off; the server's bg_footIK 0 turns it off too)
XCVAR_DEF(cg_footIKMove, "1", NULL, CVAR_ARCHIVE) // ... also while he walks / runs
XCVAR_DEF(cg_footIKTilt, "1", NULL, CVAR_ARCHIVE) // ... the foot lies along a slope
XCVAR_DEF(cg_footIKRange, "1500", NULL, CVAR_ARCHIVE) // ... for figures nearer than this (0 = all)
XCVAR_DEF(cg_footIKDebug, "0", NULL, CVAR_NONE) // 1 = a FUSSIK line per figure every 200 ms, 2 = every frame + the renderer's KNIE lines for the own player
XCVAR_DEF(cg_footIKRunDrop, "1", NULL, CVAR_NONE) // 0 .. 1: how much of the pelvis' way down he takes while he runs
XCVAR_DEF(cg_footIKMoveLift, "9", NULL, CVAR_NONE) // the most an ankle is raised while he walks / runs
XCVAR_DEF(cg_footIKStandLift, "18", NULL, CVAR_NONE) // the most an ankle is raised while he stands
XCVAR_DEF(cg_footIKLean, "1", NULL, CVAR_ARCHIVE) // he leans into the slope under his way; standing, the pelvis rolls towards the higher foot
XCVAR_DEF(cg_footIKLeanScale, "1", NULL, CVAR_NONE) // 0 .. 2 times that lean
XCVAR_DEF(cg_thirdPersonStepSmooth, "1", NULL, CVAR_ARCHIVE) // third person: a step up comes into the picture smoothly (cg_view.c, SP; 0 = as before, +2 = a KAMSTUFE line per frame)
#undef XCVAR_DEF
