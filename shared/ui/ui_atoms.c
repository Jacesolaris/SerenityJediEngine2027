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

#ifdef SP_GAME
/**********************************************************************
	UI_ATOMS.C

	User interface building blocks and support functions.
**********************************************************************/

#include "server/exe_headers.h"
#endif
/**********************************************************************
	UI_ATOMS.C

	User interface building blocks and support functions.
**********************************************************************/
#include "ui/ui_local.h"
#include "ui/ui_pazaak.h"

#ifdef SP_GAME
#include "ui/gameinfo.h"
#include "qcommon/stv_version.h"

uiimport_t ui;
uiStatic_t uis;

//externs
static void UI_LoadMenu_f();
static void UI_SaveMenu_f();

//locals

/*
=================
UI_ForceMenuOff
=================
*/
static void UI_ForceMenuOff()
{
	ui.Key_SetCatcher(ui.Key_GetCatcher() & ~KEYCATCH_UI);
	ui.Key_ClearStates();
	ui.Cvar_Set("cl_paused", "0");
}

extern vmCvar_t ui_g_newgameplusJKA;
extern vmCvar_t ui_g_newgameplusJKO;
extern vmCvar_t ui_com_outcast;
extern vmCvar_t ui_com_rend2;

extern qboolean UI_JkoToJkaMenu();

/*
=================
UI_SetActiveMenu -
	this should be the ONLY way the menu system is brought up

=================
*/
void UI_SetActiveMenu(const char* menuname, const char* menuID)
{
	// this should be the ONLY way the menu system is brought up (besides the UI_ConsoleCommand below)

	if (cls.state != CA_DISCONNECTED && !ui.SG_GameAllowedToSaveHere(qtrue)) //don't check full sytem, only if incamera
	{
		return;
	}

	if (!menuname)
	{
		UI_ForceMenuOff();
		return;
	}

	//make sure force-speed and slowmodeath doesn't slow down menus - NOTE: they should reset the timescale when the game un-pauses
	Cvar_SetValue("timescale", 1.0f);

	UI_Cursor_Show(qtrue);

	// enusure minumum menu data is cached
	Menu_Cache();

	if (Q_stricmp(menuname, "mainMenu") == 0)
	{
		if (UI_JkoToJkaMenu())
		{
			// the end of Jedi Outcast: on to the Jedi Academy character menu (2026-10-31)
			return;
		}
		if (!ui_g_newgameplusJKA.integer && !ui_g_newgameplusJKO.integer)
		{
			UI_MainMenu();
		}
		else
		{
			if (ui_g_newgameplusJKA.integer && !ui_g_newgameplusJKO.integer)
			{
				UI_MainplusjkaMenu();
			}
			else if (ui_g_newgameplusJKO.integer && !ui_g_newgameplusJKA.integer)
			{
				UI_MainplusjkoMenu();
			}
			else if (ui_g_newgameplusJKO.integer && ui_g_newgameplusJKA.integer)
			{
				UI_MainplusbothMenu();
			}
		}
		return;
	}

	if (Q_stricmp(menuname, "mainplusjkaMenu") == 0)
	{
		if (!ui_g_newgameplusJKA.integer)
		{
			UI_MainMenu();
		}
		else
		{
			UI_MainplusjkaMenu();
		}
		return;
	}

	if (Q_stricmp(menuname, "mainplusjkoMenu") == 0)
	{
		if (!ui_g_newgameplusJKO.integer)
		{
			UI_MainMenu();
		}
		else
		{
			UI_MainplusjkoMenu();
		}
		return;
	}

	if (Q_stricmp(menuname, "mainplusbothMenu") == 0)
	{
		UI_MainplusbothMenu();
		return;
	}

	if ((Q_stricmp(menuname, "ingame") == 0) ||      //academy version
		(Q_stricmp(menuname, "ingame_jko") == 0) ||  //outcast version
		(Q_stricmp(menuname, "ingame_cr") == 0) ||   //mod version
		(Q_stricmp(menuname, "ingame_yav") == 0) ||  //yavIV version
		(Q_stricmp(menuname, "ingame_df") == 0) ||   //darkforces version
		(Q_stricmp(menuname, "ingame_kt") == 0) ||   //kotor version
		(Q_stricmp(menuname, "ingame_suv") == 0) ||  //survival version
		(Q_stricmp(menuname, "ingame_nina") == 0) ||  //nina version
		(Q_stricmp(menuname, "ingame_veng") == 0))   //veng version
	{
		ui.Cvar_Set("cl_paused", "1");
		UI_InGameMenu(menuID);
		return;
	}

	if (Q_stricmp(menuname, "datapad") == 0)
	{
		ui.Cvar_Set("cl_paused", "1");
		UI_DataPadMenu();
		return;
	}
#ifndef JK2_MODE
	if (Q_stricmp(menuname, "missionfailedJKO_menu") == 0)
	{
		Menus_CloseAll();
		Menus_ActivateByName("missionfailedJKO_menu");
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
	if (Q_stricmp(menuname, "missionfailedCR_menu") == 0)
	{
		Menus_CloseAll();
		Menus_ActivateByName("missionfailedCR_menu");
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
	if (Q_stricmp(menuname, "missionfailedYAV_menu") == 0)
	{
		Menus_CloseAll();
		Menus_ActivateByName("missionfailedYAV_menu");
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
	if (Q_stricmp(menuname, "missionfailedDF_menu") == 0)
	{
		Menus_CloseAll();
		Menus_ActivateByName("missionfailedDF_menu");
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
	if (Q_stricmp(menuname, "missionfailedKOTOR_menu") == 0)
	{
		Menus_CloseAll();
		Menus_ActivateByName("missionfailedKOTOR_menu");
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
	if (Q_stricmp(menuname, "missionfailedSUV_menu") == 0)
	{
		Menus_CloseAll();
		Menus_ActivateByName("missionfailedSUV_menu");
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
	if (Q_stricmp(menuname, "missionfailedNINA_menu") == 0)
	{
		Menus_CloseAll();
		Menus_ActivateByName("missionfailedNINA_menu");
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
	if (Q_stricmp(menuname, "missionfailedVENG_menu") == 0)
	{
		Menus_CloseAll();
		Menus_ActivateByName("missionfailedVENG_menu");
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
	/////////////////////////////////////////////////////
	if (Q_stricmp(menuname, "missionfailed_menu") == 0)
	{
		Menus_CloseAll();
		if (ui_com_outcast.integer == 0)
		{
			Menus_ActivateByName("missionfailed_menu"); //academy version
		}
		else if (ui_com_outcast.integer == 1)
		{
			Menus_ActivateByName("missionfailedJKO_menu"); //outcast version
		}
		else if (ui_com_outcast.integer == 2)
		{
			Menus_ActivateByName("missionfailedCR_menu"); //CREATIVE version
		}
		else if (ui_com_outcast.integer == 3)
		{
			Menus_ActivateByName("missionfailedYAV_menu"); //yavIV version
		}
		else if (ui_com_outcast.integer == 4)
		{
			Menus_ActivateByName("missionfailedDF_menu"); //darkforces version
		}
		else if (ui_com_outcast.integer == 5)
		{
			Menus_ActivateByName("missionfailedKOTOR_menu"); //KOTOR version
		}
		else if (ui_com_outcast.integer == 6)
		{
			Menus_ActivateByName("missionfailedSUV_menu"); //survival version
		}
		else if (ui_com_outcast.integer == 7)
		{
			Menus_ActivateByName("missionfailedNINA_menu"); //nina version
		}
		else if (ui_com_outcast.integer == 8)
		{
			Menus_ActivateByName("missionfailedVENG_menu"); //veng version
		}
		else
		{
			Menus_ActivateByName("missionfailed_menu"); //default version
		}
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
#endif
}

/*
=================
UI_Argv
=================
*/
static char* UI_Argv(const int arg)
{
	static char buffer[MAX_STRING_CHARS];

	ui.Argv(arg, buffer, sizeof buffer);

	return buffer;
}
#else
#define NUM_UI_ARGSTRS (4)
#define UI_ARGSTR_MASK (NUM_UI_ARGSTRS-1)
static char tempArgStrs[NUM_UI_ARGSTRS][MAX_STRING_CHARS];

static char* UI_Argv(int arg) {
	static int index = 0;
	char* s = tempArgStrs[index++ & UI_ARGSTR_MASK];
	trap->Cmd_Argv(arg, s, MAX_STRING_CHARS);
	return s;
}

#define NUM_UI_CVARSTRS (4)
#define UI_CVARSTR_MASK (NUM_UI_CVARSTRS-1)
static char tempCvarStrs[NUM_UI_CVARSTRS][MAX_CVAR_VALUE_STRING];
#endif

/*
=================
UI_Cvar_VariableString
=================
*/
char* UI_Cvar_VariableString(const char* name)
{
#ifdef SP_GAME
	static char buffer[MAX_STRING_CHARS];

	ui.Cvar_VariableStringBuffer(name, buffer, sizeof buffer);

	return buffer;
}

/*
=================
UI_Cache
=================
*/
static void UI_Cache_f()
{
	Menu_Cache();
#ifndef JK2_MODE
	for (int index = 0; index < 5; index++)
	{
		extern const char* kyleForceStatusSounds[];
		extern const char* lukeForceStatusSounds[];
		DC->registerSound(lukeForceStatusSounds[index], qfalse);
		DC->registerSound(kyleForceStatusSounds[index], qfalse);
	}
	for (int index = 1; index <= 18; index++)
	{
		DC->registerSound(va("sound/chars/storyinfo/%d", index), qfalse);
	}
	trap_S_RegisterSound("sound/chars/kyle/04kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/05kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/07kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/14kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/21kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/24kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/25kyk001.mp3", qfalse);

	trap_S_RegisterSound("sound/chars/luke/06luk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/luke/08luk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/luke/22luk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/luke/23luk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/protocol/12pro001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/protocol/15pro001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/protocol/16pro001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/wedge/13wea001.mp3", qfalse);

	Menus_ActivateByName("ingameMissionSelect1");
	Menus_ActivateByName("ingameMissionSelect2");
	Menus_ActivateByName("ingameMissionSelect3");
	Menus_ActivateByName("ingameMissionSelectNINA");
#endif
}

/*
=================
UI_ConsoleCommand
=================
*/
void UI_Load(); //in UI_main.cpp

qboolean UI_ConsoleCommand()
{
	if (UI_Pazaak_ConsoleCommand(UI_Argv(0)))
	{
		return qtrue; // uipzk_start, uipzk_stop
	}

	if (!ui.SG_GameAllowedToSaveHere(qtrue)) //only check if incamera
	{
		return qfalse;
	}

	const char* cmd = UI_Argv(0);

	// ensure minimum menu data is available
	Menu_Cache();

	if (Q_stricmp(cmd, "ui_cache") == 0)
	{
		UI_Cache_f();
		return qtrue;
	}

	if (Q_stricmp(cmd, "levelselect") == 0)
	{
		UI_LoadMenu_f();
		return qtrue;
	}

	if (Q_stricmp(cmd, "ui_teamOrders") == 0)
	{
		UI_SaveMenu_f();
		return qtrue;
	}

	if (Q_stricmp(cmd, "ui_report") == 0)
	{
		UI_Report();
		return qtrue;
	}

	if (Q_stricmp(cmd, "ui_load") == 0)
	{
		UI_Load();
		return qtrue;
	}

	return qfalse;
}

/*
=================
UI_Init
=================
*/

extern void UI_ReloadStrings_f(void);
void UI_Init(const int apiVersion, const uiimport_t* uiimport, const qboolean inGameLoad)
{
	ui = *uiimport;

	if (apiVersion != UI_API_VERSION)
	{
		ui.Error(ERR_FATAL, "Bad UI_API_VERSION: expected %i, got %i\n", UI_API_VERSION, apiVersion);
	}

	// get static data (glconfig, media)
	ui.GetGlconfig(&uis.glconfig);

	uis.scaley = uis.glconfig.vidHeight * (1.0 / 480.0);
	uis.scalex = uis.glconfig.vidWidth * (1.0 / 640.0);

	Menu_Cache(); Menu_Cache();

	// -----------------------------
	// REGISTER reload_strings HERE
	// -----------------------------
	Cmd_AddCommand("reload_strings", UI_ReloadStrings_f);
	// -----------------------------

	ui.Cvar_Create("cg_drawCrosshair", "1", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_marks", "1", CVAR_ARCHIVE);
	ui.Cvar_Create("s_language", "english", CVAR_ARCHIVE | CVAR_NORESTART);
#ifndef JK2_MODE
	ui.Cvar_Create("g_char_model", "jedi_hm", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_skin_head", "head_b1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_skin_torso", "torso_b1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_skin_legs", "lower_b1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_color_red", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_color_green", "255", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_color_blue", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber_type", "single", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber", "single_1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber2", "", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber_color", "green", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber2_color", "yellow", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	ui.Cvar_Create("ui_forcepower_inc", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("tier_storyinfo", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("tiers_complete", "", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("ui_prisonerobj_currtotal", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("ui_prisonerobj_mintotal", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);

	ui.Cvar_Create("g_dismemberment", "3", CVAR_ARCHIVE); //0 = none, 1 = arms and hands, 2 = legs, 3 = waist and head
	ui.Cvar_Create("cg_gunAutoFirst", "0", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_crosshairIdentifyTarget", "1", CVAR_ARCHIVE);
	ui.Cvar_Create("g_subtitles", "0", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_marks", "1", CVAR_ARCHIVE);
	ui.Cvar_Create("d_slowmodeath", "0", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_shadows", "3", CVAR_ARCHIVE);

	ui.Cvar_Create("cg_runpitch", "0.002", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_runroll", "0.005", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_bobup", "0.005", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_bobpitch", "0.002", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_bobroll", "0.002", CVAR_ARCHIVE);

	ui.Cvar_Create("ui_disableWeaponSway", "0", CVAR_ARCHIVE);

	ui.Cvar_Create("d_slowmoaction", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

#endif

	_UI_Init(inGameLoad);
}

/*
================
UI_DrawNamedPic
=================
*/
static void UI_DrawNamedPic(const float x, const float y, const float width, const float height, const char* picname)
{
	const qhandle_t hShader = ui.R_RegisterShaderNoMip(picname);
	ui.R_DrawStretchPic(x, y, width, height, 0, 0, 1, 1, hShader);
}

/*
================
UI_DrawHandlePic
=================
*/
void UI_DrawHandlePic(const float x, const float y, float w, float h, const qhandle_t hShader)
{
#else
	static int index = 0;
	char* s = tempCvarStrs[index++ & UI_ARGSTR_MASK];
	trap->Cvar_VariableStringBuffer(name, s, MAX_CVAR_VALUE_STRING);
	return s;
}

static void	UI_Cache_f(void) {
	Display_CacheAll();
	if (trap->Cmd_Argc() == 2) {
		for (int i = 0; i < uiInfo.q3HeadCount; i++) {
			trap->Print("model %s\n", uiInfo.q3HeadNames[i]);
		}
	}
}

static void UI_OpenMenu_f(void) {
	Menus_CloseAll();
	if (Menus_ActivateByName(UI_Argv(1)))
		trap->Key_SetCatcher(KEYCATCH_UI);
}

static void UI_OpenSiegeMenu_f(void) {
	if (trap->Cvar_VariableValue("g_gametype") == GT_SIEGE) {
		Menus_CloseAll();
		if (Menus_ActivateByName(UI_Argv(1)))
			trap->Key_SetCatcher(KEYCATCH_UI);
	}
}

typedef struct consoleCommand_s {
	const char* cmd;
	void		(*func)(void);
} consoleCommand_t;

qboolean UI_SJEChars_ConsoleCommand(const char* cmd);

static int cmdcmp(const void* a, const void* b)
{
	return Q_stricmp(a, ((consoleCommand_t*)b)->cmd);
}

static consoleCommand_t	commands[] = {
	{ "ui_cache",			UI_Cache_f },
	{ "ui_load",			UI_Load },
	{ "ui_openmenu",		UI_OpenMenu_f },
	{ "ui_opensiegemenu",	UI_OpenSiegeMenu_f },
	{ "ui_report",			UI_Report },
};

static const size_t num_commands = ARRAY_LEN(commands);

/*
=================
UI_ConsoleCommand

The string has been tokenized and can be retrieved with
Cmd_Argc() / Cmd_Argv()
=================
*/
qboolean UI_ConsoleCommand(int realTime) {
	// as UI_Refresh: no previous time yet (realTime 0) = no frame time, and never a negative or huge one
	uiInfo.uiDC.frameTime = uiInfo.uiDC.realTime ? realTime - uiInfo.uiDC.realTime : 0;
	if (uiInfo.uiDC.frameTime < 0)
		uiInfo.uiDC.frameTime = 0;
	else if (uiInfo.uiDC.frameTime > 1000)
		uiInfo.uiDC.frameTime = 1000;
	uiInfo.uiDC.realTime = realTime;

	if (UI_Pazaak_ConsoleCommand(UI_Argv(0)))
	{
		return qtrue; // uipzk
	}

	if (UI_SJEChars_ConsoleCommand(UI_Argv(0)))
	{
		return qtrue; // sje_charlist, sje_charmenu (ui_sjechars.c)
	}

	const consoleCommand_t* cmd = (consoleCommand_t*)Q_LinearSearch(UI_Argv(0), commands, num_commands,
		sizeof commands[0], cmdcmp);

	if (!cmd)
		return qfalse;

	cmd->func();
	return qtrue;
}

void UI_DrawHandlePic(float x, float y, float w, float h, qhandle_t hShader) {
#endif
	float s0 = 0.0f;
	float s1 = 0.0f;
	float t0 = 0.0f;
	float t1 = 0.0f;

	if (w < 0) {	// flip about vertical
		// flip about horizontal
		w = -w;
		s0 = 1;
		s1 = 0;
	}
	else
	{
		s0 = 0;
		s1 = 1;
	}

	if (h < 0) {	// flip about horizontal
		// flip about vertical
		h = -h;
		t0 = 1;
		t1 = 0;
	}
	else
	{
		t0 = 0;
		t1 = 1;
	}

#ifdef SP_GAME
	ui.R_DrawStretchPic(x, y, w, h, s0, t0, s1, t1, hShader);
}

/*
================
UI_FillRect

Coordinates are 640*480 virtual values
=================
*/
void UI_FillRect(const float x, const float y, const float width, const float height, const float* color)
{
	ui.R_SetColor(color);

	ui.R_DrawStretchPic(x, y, width, height, 0, 0, 0, 0, uis.whiteShader);

	ui.R_SetColor(nullptr);
}

/*
=================
UI_UpdateScreen
=================
*/
void UI_UpdateScreen()
{
	ui.UpdateScreen();
}

/*
===============
UI_LoadMenu_f
===============
*/
static void UI_LoadMenu_f()
{
	trap_Key_SetCatcher(KEYCATCH_UI);
	if (ui_com_outcast.integer == 0)
	{
		Menus_ActivateByName("ingameloadJKAMenu"); //academy version
	}
	else if (ui_com_outcast.integer == 1)
	{
		Menus_ActivateByName("ingameloadJKOMenu"); //outcast version
	}
	else if (ui_com_outcast.integer == 2)
	{
		Menus_ActivateByName("ingameloadCRMenu"); //creative version
	}
	else if (ui_com_outcast.integer == 3)
	{
		Menus_ActivateByName("ingameloadYAVMenu"); //yavIV version
	}
	else if (ui_com_outcast.integer == 4)
	{
		Menus_ActivateByName("ingameloadDFMenu"); //darkforces version
	}
	else if (ui_com_outcast.integer == 5)
	{
		Menus_ActivateByName("ingameloadKOTORMenu"); //KOTOR version
	}
	else if (ui_com_outcast.integer == 6)
	{
		Menus_ActivateByName("ingameloadSUVMenu"); //survival version
	}
	else if (ui_com_outcast.integer == 7)
	{
		Menus_ActivateByName("ingameloadNINAMenu"); //nina version
	}
	else if (ui_com_outcast.integer == 8)
	{
		Menus_ActivateByName("ingameloadVENGMenu"); //veng version
	}
	else
	{
		Menus_ActivateByName("ingameloadMenu"); //default version
	}
}

/*
===============
UI_SaveMenu_f
===============
*/
static void UI_SaveMenu_f()
{
	if (com_outcast && com_outcast->integer == 1) // JKO: grab the game view for the save game screenshot
	{
		ui.PrecacheScreenshot();
	}

	trap_Key_SetCatcher(KEYCATCH_UI);
	if (ui_com_outcast.integer == 0)
	{
		Menus_ActivateByName("ingamesaveJKAMenu"); //academy version
	}
	else if (ui_com_outcast.integer == 1)
	{
		Menus_ActivateByName("ingamesaveJKOMenu"); //outcast version
	}
	else if (ui_com_outcast.integer == 2)
	{
		Menus_ActivateByName("ingamesaveCRMenu"); //creative version
	}
	else if (ui_com_outcast.integer == 3)
	{
		Menus_ActivateByName("ingamesaveYAVMenu"); //yavIV version
	}
	else if (ui_com_outcast.integer == 4)
	{
		Menus_ActivateByName("ingamesaveDFMenu"); //darkforces version
	}
	else if (ui_com_outcast.integer == 5)
	{
		Menus_ActivateByName("ingamesaveKOTORMenu"); //KOTOR version
	}
	else if (ui_com_outcast.integer == 6)
	{
		Menus_ActivateByName("ingamesaveSUVMenu"); //survival version
	}
	else if (ui_com_outcast.integer == 7)
	{
		Menus_ActivateByName("ingamesaveNINAMenu"); //nina version
	}
	else if (ui_com_outcast.integer == 8)
	{
		Menus_ActivateByName("ingamesaveVENGMenu"); //veng version
	}
	else
	{
		Menus_ActivateByName("ingamesaveMenu"); //default version
	}
}

//--------------------------------------------

/*
=================
UI_SetColor
=================
*/
void UI_SetColor(const float* rgba)
{
	trap_R_SetColor(rgba);
}

/*
=================
UI_RegisterFont
=================
*/

int UI_RegisterFont(const char* fontName)
{
	int iFontIndex = ui.R_RegisterFont(fontName);
	if (iFontIndex == 0)
	{
		iFontIndex = ui.R_RegisterFont("ergoec"); // fall back
	}

	return iFontIndex;
}
#else
	trap->R_DrawStretchPic(x, y, w, h, s0, t0, s1, t1, hShader);
}

/*
================
UI_FillRect

Coordinates are 640*480 virtual values
=================
*/
void UI_FillRect(float x, float y, float width, float height, const float* color) {
	trap->R_SetColor(color);
	trap->R_DrawStretchPic(x, y, width, height, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap->R_SetColor(NULL);
}

void UI_DrawSides(float x, float y, float w, float h) {
	trap->R_DrawStretchPic(x, y, 1, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap->R_DrawStretchPic(x + w - 1, y, 1, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}

void UI_DrawTopBottom(float x, float y, float w, float h) {
	trap->R_DrawStretchPic(x, y, w, 1, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap->R_DrawStretchPic(x, y + h - 1, w, 1, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}
/*
================
UI_DrawRect

Coordinates are 640*480 virtual values
=================
*/
void UI_DrawRect(float x, float y, float width, float height, const float* color) {
	trap->R_SetColor(color);

	UI_DrawTopBottom(x, y, width, height);
	UI_DrawSides(x, y, width, height);

	trap->R_SetColor(NULL);
}
#endif
