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

XCVAR_DEF(capturelimit, "0", NULL, CVAR_ARCHIVE | CVAR_NORESTART | CVAR_SERVERINFO) // fixme init'd to 8 in game module
XCVAR_DEF(cg_drawCrosshair, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_drawCrosshairNames, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_DrawCrosshairItem, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_dynamicHud, "1", NULL, CVAR_ARCHIVE) // registered here too so the Game Options menu shows On before cgame has loaded
XCVAR_DEF(cg_hudScale, "0.7", NULL, CVAR_ARCHIVE) // registered here too so the Setup menu's HUD Scale slider has it (and it is saved) before cgame has loaded
XCVAR_DEF(cg_marks, "1", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_selectedPlayer, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(cg_selectedPlayerName, "", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(g_botsFile, "", NULL, CVAR_INIT | CVAR_ROM)
XCVAR_DEF(g_spSkill, "2", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(g_warmup, "20", NULL, CVAR_ARCHIVE)
XCVAR_DEF(se_language, "english", NULL, CVAR_ARCHIVE | CVAR_NORESTART)
XCVAR_DEF(ui_PrecacheModels, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(ui_actualNetGametype, "3", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_blueteam, DEFAULT_BLUETEAM_NAME, NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_blueteam1, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_blueteam2, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_blueteam3, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_blueteam4, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_blueteam5, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_blueteam6, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_blueteam7, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_blueteam8, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_browserFilterInvalidInfo, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_browserShowEmpty, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_browserShowFull, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_browserShowPasswordProtected, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_bypassMainMenuLoad, "0", NULL, CVAR_INTERNAL)
XCVAR_DEF(ui_captureLimit, "5", NULL, CVAR_INTERNAL)
XCVAR_DEF(ui_char_anim, "BOTH_MENUIDLE1", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_char_color_blue, "255", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_char_color_green, "255", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_char_color_red, "255", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_char_model, "jedi_hm", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_char_skin_head, "head_b1", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_char_skin_legs, "lower_b1", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_char_skin_torso, "torso_b1", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_ctf_capturelimit, "8", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_ctf_friendly, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_ctf_timelimit, "30", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_currentMap, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_currentNetMap, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_currentOpponent, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_dedicated, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_ffa_fraglimit, "20", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_ffa_timelimit, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_findPlayer, "Kyle", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_forcePowerDisable, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_fragLimit, "10", NULL, CVAR_INTERNAL)
XCVAR_DEF(ui_freeSaber, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_gametype, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_joinGametype, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_lastServerRefresh_0, "", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_lastServerRefresh_1, "", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_lastServerRefresh_2, "", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_lastServerRefresh_3, "", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_lastServerRefresh_4, "", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_lastServerRefresh_5, "", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_lastServerRefresh_6, "", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_mapIndex, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_menuFilesMP, "ui/SJE_MP/mpmenus.txt", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_netGametype, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_netSource, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_opponentName, DEFAULT_BLUETEAM_NAME, NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_rankChange, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_recordSPDemo, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_redteam, DEFAULT_REDTEAM_NAME, NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_redteam1, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL) //rww - these used to all default to 0 (closed).. I changed them to 1 (human)
XCVAR_DEF(ui_redteam2, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_redteam3, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_redteam4, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_redteam5, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_redteam6, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_redteam7, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_redteam8, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_saber, DEFAULT_SABER, NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber2, "none", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber2_color, "yellow", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber_color, "yellow", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber_type, "single", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber_skin1, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber_skin2, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber_skin3, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber_skin4, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber_skin5, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber2_skin1, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber2_skin2, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber2_skin3, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber2_skin4, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(ui_saber2_skin5, "", NULL, CVAR_ROM | CVAR_INTERNAL)
XCVAR_DEF(saber1_skin, "", NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(saber2_skin, "", NULL, CVAR_USERINFO | CVAR_ARCHIVE)
XCVAR_DEF(ui_scoreAccuracy, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreAssists, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreBase, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreCaptures, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreDefends, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreExcellents, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreGauntlets, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreImpressives, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scorePerfect, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreScore, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreShutoutBonus, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreSkillBonus, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreTeam, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreTime, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_scoreTimeBonus, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_selectedmodel_index, "16", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_serverFilterType, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL) //SERVER FILTER was 1
XCVAR_DEF(ui_serverStatusTimeOut, "7000", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_screenshotType, "jpg", UI_UpdateScreenshot, CVAR_ARCHIVE)
XCVAR_DEF(ui_singlePlayerActive, "0", NULL, CVAR_INTERNAL)
XCVAR_DEF(ui_team_fraglimit, "0", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_team_friendly, "1", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)
XCVAR_DEF(ui_team_timelimit, "20", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)

XCVAR_DEF(ui_sab1_r, "255", NULL, CVAR_INTERNAL)
XCVAR_DEF(ui_sab1_g, "255", NULL, CVAR_INTERNAL)
XCVAR_DEF(ui_sab1_b, "255", NULL, CVAR_INTERNAL)
XCVAR_DEF(ui_sab2_r, "255", NULL, CVAR_INTERNAL)
XCVAR_DEF(ui_sab2_g, "255", NULL, CVAR_INTERNAL)
XCVAR_DEF(ui_sab2_b, "255", NULL, CVAR_INTERNAL)

XCVAR_DEF(cg_SFXSabers, "3", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersGlowSize, "0.6f", NULL, CVAR_ARCHIVE)
XCVAR_DEF(cg_SFXSabersCoreSize, "0.5", NULL, CVAR_ARCHIVE)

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
XCVAR_DEF(ui_char_model_angle, "180", NULL, CVAR_ARCHIVE)
XCVAR_DEF(com_rend2, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(g_cursor, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(ui_selectedHolocron, "", NULL, CVAR_ARCHIVE | CVAR_INTERNAL)

// Missions cutscene rows of the create server / solo game menus (2026-11-16): the game's defaults, so the menu shows them right before a server ever ran
XCVAR_DEF(g_missionCutscenes, "0", NULL, CVAR_ARCHIVE)
XCVAR_DEF(g_missionSkipIntro, "1", NULL, CVAR_ARCHIVE)
#undef XCVAR_DEF
