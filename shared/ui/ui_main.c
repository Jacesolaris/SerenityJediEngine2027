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
/*
=======================================================================

USER INTERFACE MAIN

=======================================================================
*/

#include <algorithm>
#include <vector>

#include "server/exe_headers.h"
#include "q_profile.h"
#else
/*
=======================================================================

USER INTERFACE MAIN

=======================================================================
*/

// use this to get a demo build without an explicit demo build, i.e. to get the demo ui files to build
//#define PRE_RELEASE_TADEMO

#include <stdlib.h>

#include "ghoul2/G2.h"
#endif

#include "ui/ui_local.h"

#ifdef SP_GAME
#include "ui/menudef.h"

#include "ui/ui_shared.h"
#endif
#include "ui/ui_pazaak.h"

#ifdef SP_GAME
#include "ghoul2/G2.h"

#include "game/bg_public.h"
#include "game/anims.h"
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];

#include "qcommon/stringed_ingame.h"
#include "qcommon/stv_version.h"
#include "qcommon/q_shared.h"

extern qboolean ItemParse_model_g2anim_go(itemDef_t* item, const char* animName);
extern qboolean ItemParse_asset_model_go(itemDef_t* item, const char* name);
extern qboolean ItemParse_model_g2skin_go(itemDef_t* item, const char* skinName);
extern qboolean UI_SaberModelForSaber(const char* saber_name, char* saberModel);
extern qboolean UI_SaberSkinForSaber(const char* saber_name, char* saberSkin);
#else
#include "qcommon/qfiles.h"
#include "qcommon/game_version.h"
#include "ui/ui_force.h"
#include "cgame/animtable.h" //we want this to be compiled into the module because we access it in the shared module.
#include "game/bg_saga.h"
#include "ui/ui_shared.h"
#endif
extern void UI_SaberAttachToChar(itemDef_t* item);

#ifdef SP_GAME
extern void Item_RunScript(itemDef_t* item, const char* s); //from ui_shared;
extern qboolean PC_Script_Parse(const char** out);
extern void FS_Restart();

constexpr auto LISTBUFSIZE = 10240;

static struct
{
	char listBuf[LISTBUFSIZE]; //	The list of file names read in

	// For scrolling through file names
	int currentLine; //	Index to currentSaveFileComments[] currently highlighted
	int saveFileCnt; //	Number of save files read in

	int awaitingSave; //	Flag to see if user wants to overwrite a game.

	char* savegameMap;
	int savegameFromFlag;
} s_savegame;

constexpr auto MAX_SAVELOADFILES = 100;
constexpr auto MAX_SAVELOADNAME = 32;

#ifdef JK2_MODE
byte screenShotBuf[SG_SCR_WIDTH * SG_SCR_HEIGHT * 4];
#endif

using savedata_t = struct
{
	char* currentSaveFileName; // file name of savegame
	char currentSaveFileComments[iSG_COMMENT_SIZE]; // file comment
	char currentSaveFileDateTimeString[iSG_COMMENT_SIZE]; // file time and date
	time_t currentSaveFileDateTime;
	char currentSaveFileMap[MAX_TOKEN_CHARS]; // map save game is from
};

static savedata_t s_savedata[MAX_SAVELOADFILES];
void UI_SetActiveMenu(const char* menuname, const char* menuID);
void ReadSaveDirectory();
void Item_RunScript(itemDef_t* item, const char* s);
qboolean Item_SetFocus(itemDef_t* item, float x, float y);

qboolean Asset_Parse(char** buffer);
menuDef_t* Menus_FindByName(const char* p);
void Menus_HideItems(const char* menuName);
int Text_Height(const char* text, float scale, int iFontIndex);
int Text_Width(const char* text, float scale, int iFontIndex);
void _UI_DrawTopBottom(float x, float y, float w, float h, float size);
void _UI_DrawSides(float x, float y, float w, float h, float size);
void UI_CheckVid1Data(const char* menu_to, const char* warning_menu_name);
void UI_GetVideoSetup();
void UI_UpdateVideoSetup();
static void UI_UpdateCharacterCvars();
static void UI_GetCharacterCvars();
static void UI_UpdateSaberCvars();
static void UI_GetSaberCvars();
static void UI_ResetSaberCvars();
static void UI_InitAllocForcePowers(const char* forceName);
static void UI_AffectForcePowerLevel(const char* forceName);
static void UI_ShowForceLevelDesc(const char* forceName);
static void UI_ResetForceLevels();
static void UI_ClearWeapons();
static void UI_GiveWeapon(int weapon_index);
static void UI_EquipWeapon(int weapon_index);
static void UI_LoadMissionSelectMenu(const char* cvarName);
static void UI_AddWeaponSelection(int weapon_index, int ammoIndex, int ammoAmount, const char* iconItemName,
	const char* litIconItemName, const char* hexBackground, const char* soundfile);
static void UI_AddThrowWeaponSelection(int weapon_index, int ammoIndex, int ammoAmount, const char* iconItemName,
	const char* litIconItemName, const char* hexBackground, const char* soundfile);
static void UI_RemoveWeaponSelection(int weapon_selection_index);
static void UI_RemoveThrowWeaponSelection();
static void UI_HighLightWeaponSelection(int selectionslot);
static void UI_NormalWeaponSelection(int selectionslot);
static void UI_NormalThrowSelection();
static void UI_HighLightThrowSelection();
static void UI_ClearInventory();
static void UI_GiveInventory(int itemIndex, int amount);
static void UI_ForcePowerWeaponsButton(qboolean activeFlag);
static void UI_UpdateCharacterSkin();
static void UI_UpdateCharacter(qboolean changedModel);
static void UI_UpdateSaberType();
static void UI_UpdateSaberHilt(qboolean second_saber);
//static void		UI_UpdateSaberColor( qboolean second_saber );
static void UI_InitWeaponSelect();
static void UI_WeaponHelpActive();

static void UI_UpdateFightingStyle();
static void UI_UpdateFightingStyleChoices();
static void UI_CalcForceStatus();

static void UI_DecrementForcePowerLevel();
static void UI_DecrementCurrentForcePower();
static void UI_ShutdownForceHelp();
static void UI_ForceHelpActive();

#ifndef JK2_MODE
static void UI_DemoSetForceLevels();
#endif // !JK2_MODE

static void UI_RecordForceLevels();
static void UI_RecordWeapons();
static void UI_ResetCharacterListBoxes();

void UI_LoadMenus(const char* menuFile, const qboolean reset);
static void UI_OwnerDraw(float x, float y, float w, float h, float text_x, float text_y, int ownerDraw,
	int ownerDrawFlags, int align, float special, float scale, vec4_t color, qhandle_t shader,
	int textStyle, int iFontIndex);
static qboolean UI_OwnerDrawVisible(int flags);
int UI_OwnerDrawWidth(int ownerDraw, float scale);
static void UI_Update(const char* name);
void UI_UpdateCvars();
void UI_ResetDefaults();
void UI_AdjustSaveGameListBox(int currentLine);

void Menus_CloseByName(const char* p);
#else
const char* forcepowerDesc[NUM_FORCE_POWERS] =
{
	"@MENUS_OF_EFFECT_JEDI_ONLY_NEFFECT",
	"@MENUS_DURATION_IMMEDIATE_NAREA",
	"@MENUS_DURATION_5_SECONDS_NAREA",
	"@MENUS_DURATION_INSTANTANEOUS",
	"@MENUS_INSTANTANEOUS_EFFECT_NAREA",
	"@MENUS_DURATION_VARIABLE_20",
	"@MENUS_DURATION_INSTANTANEOUS_NAREA",
	"@MENUS_OF_EFFECT_LIVING_PERSONS",
	"@MENUS_DURATION_VARIABLE_10",
	"@MENUS_DURATION_VARIABLE_NAREA",
	"@MENUS_DURATION_CONTINUOUS_NAREA",
	"@MENUS_OF_EFFECT_JEDI_ALLIES_NEFFECT",
	"@MENUS_EFFECT_JEDI_ALLIES_NEFFECT",
	"@MENUS_VARIABLE_NAREA_OF_EFFECT",
	"@MENUS_EFFECT_NAREA_OF_EFFECT",
	"@SP_INGAME_FORCE_SABER_OFFENSE_DESC",
	"@SP_INGAME_FORCE_SABER_DEFENSE_DESC",
	"@SP_INGAME_FORCE_SABER_THROW_DESC",
	"@SP_INGAME_FORCE_STASIS_DESC",
	"@SP_INGAME_FORCE_DESTRUCTION_DESC",
	"@SP_INGAME_FORCE_GRASP_DESC",
	"@SP_INGAME_FORCE_REPULSE_DESC",
	"@SP_INGAME_FORCE_LIGHTNINGSTRIKE_DESC",
	"@SP_INGAME_FORCE_FEAR_DESC",
	"@SP_INGAME_FORCE_DEADLYSIGHT_DESC",
	"@SP_INGAME_FORCE_BLAST_DESC",
	"@SP_INGAME_FORCE_INSANITY_DESC",
	"@SP_INGAME_FORCE_BLINDING_DESC",
	"@DARKSTASIS_DESC",
	"@PROJECTION_DESC"
};
#endif

// Movedata Sounds
enum
{
	MDS_NONE = 0,
	MDS_FORCE_JUMP,
	MDS_ROLL,
	MDS_SABER,
	MDS_MOVE_SOUNDS_MAX
};

enum
{
	MD_ACROBATICS = 0,
	MD_SINGLE_FAST,
	MD_SINGLE_MEDIUM,
	MD_SINGLE_STRONG,
	MD_DUAL_SABERS,
	MD_SABER_STAFF,
	MD_MOVE_TITLE_MAX
};

// Some hard coded badness
// At some point maybe this should be externalized to a .dat file
const char* datapadMoveTitleData[MD_MOVE_TITLE_MAX] =
{
	"@MENUS_ACROBATICS",
	"@MENUS_SINGLE_FAST",
	"@MENUS_SINGLE_MEDIUM",
	"@MENUS_SINGLE_STRONG",
	"@MENUS_DUAL_SABERS",
	"@MENUS_SABER_STAFF",
};

const char* datapadMoveTitleBaseAnims[MD_MOVE_TITLE_MAX] =
{
	"BOTH_RUN1",
	"BOTH_SABERFAST_STANCE",
	"BOTH_STAND2",
	"BOTH_SABERSLOW_STANCE",
	"BOTH_SABERDUAL_STANCE",
	"BOTH_SABERSTAFF_STANCE",
};

#ifdef SP_GAME
constexpr auto MAX_MOVES = 16;

using datpadmovedata_t = struct
{
#else
#define MAX_MOVES 16

typedef struct datpadmovedata_s
{
#endif
	const char* title;
	const char* desc;
	const char* anim;
	short sound;
#ifdef SP_GAME
};
#else
} datpadmovedata_t;
#endif

static datpadmovedata_t datapadMoveData[MD_MOVE_TITLE_MAX][MAX_MOVES] =
{
	{
		// Acrobatics
		{ "@MENUS_FORCE_JUMP1", "@MENUS_FORCE_JUMP1_DESC", "BOTH_FORCEJUMP1", MDS_FORCE_JUMP },
		{ "@MENUS_FORCE_FLIP", "@MENUS_FORCE_FLIP_DESC", "BOTH_FLIP_F", MDS_FORCE_JUMP },
		{ "@MENUS_ROLL", "@MENUS_ROLL_DESC", "BOTH_ROLL_F", MDS_ROLL },
		{ "@MENUS_BACKFLIP_OFF_WALL", "@MENUS_BACKFLIP_OFF_WALL_DESC", "BOTH_WALL_FLIP_BACK1", MDS_FORCE_JUMP },
		{ "@MENUS_SIDEFLIP_OFF_WALL", "@MENUS_SIDEFLIP_OFF_WALL_DESC", "BOTH_WALL_FLIP_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_WALL_RUN", "@MENUS_WALL_RUN_DESC", "BOTH_WALL_RUN_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_LONG_JUMP", "@MENUS_LONG_JUMP_DESC", "BOTH_FORCELONGLEAP_START", MDS_FORCE_JUMP },
		{ "@MENUS_WALL_GRAB_JUMP", "@MENUS_WALL_GRAB_JUMP_DESC", "BOTH_FORCEWALLREBOUND_FORWARD", MDS_FORCE_JUMP },
		{
			"@MENUS_RUN_UP_WALL_BACKFLIP", "@MENUS_RUN_UP_WALL_BACKFLIP_DESC", "BOTH_FORCEWALLRUNFLIP_START",
			MDS_FORCE_JUMP
		},
		{ "@MENUS_JUMPUP_FROM_KNOCKDOWN", "@MENUS_JUMPUP_FROM_KNOCKDOWN_DESC", "BOTH_KNOCKDOWN3", MDS_NONE },
		{ "@MENUS_JUMPKICK_FROM_KNOCKDOWN", "@MENUS_JUMPKICK_FROM_KNOCKDOWN_DESC", "BOTH_KNOCKDOWN2", MDS_NONE },
		{ "@MENUS_ROLL_FROM_KNOCKDOWN", "@MENUS_ROLL_FROM_KNOCKDOWN_DESC", "BOTH_KNOCKDOWN1", MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		//Single Saber, Fast Style
		{ "@MENUS_STAB_BACK", "@MENUS_STAB_BACK_DESC", "BOTH_A2_STABBACK1", MDS_SABER },
		{ "@MENUS_LUNGE_ATTACK", "@MENUS_LUNGE_ATTACK_DESC", "BOTH_LUNGE2_B__T_", MDS_SABER },
		{ "@MENUS_FORCE_PULL_IMPALE", "@MENUS_FORCE_PULL_IMPALE_DESC", "BOTH_PULL_IMPALE_STAB", MDS_SABER },
		{ "@MENUS_FAST_ATTACK_KATA", "@MENUS_FAST_ATTACK_KATA_DESC", "BOTH_A1_SPECIAL", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN", MDS_FORCE_JUMP },
		{ "@MENUS_CARTWHEEL", "@MENUS_CARTWHEEL_DESC", "BOTH_ARIAL_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB2_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		//Single Saber, Medium Style
		{ "@MENUS_SLASH_BACK", "@MENUS_SLASH_BACK_DESC", "BOTH_ATTACK_BACK", MDS_SABER },
		{ "@MENUS_FLIP_ATTACK", "@MENUS_FLIP_ATTACK_DESC", "BOTH_JUMPFLIPSLASHDOWN1", MDS_FORCE_JUMP },
		{ "@MENUS_FORCE_PULL_SLASH", "@MENUS_FORCE_PULL_SLASH_DESC", "BOTH_PULL_IMPALE_SWING", MDS_SABER },
		{ "@MENUS_MEDIUM_ATTACK_KATA", "@MENUS_MEDIUM_ATTACK_KATA_DESC", "BOTH_A2_SPECIAL", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN", MDS_FORCE_JUMP },
		{ "@MENUS_CARTWHEEL", "@MENUS_CARTWHEEL_DESC", "BOTH_ARIAL_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB2_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		//Single Saber, Strong Style
		{ "@MENUS_SLASH_BACK", "@MENUS_SLASH_BACK_DESC", "BOTH_ATTACK_BACK", MDS_SABER },
		{ "@MENUS_JUMP_ATTACK", "@MENUS_JUMP_ATTACK_DESC", "BOTH_FORCELEAP2_T__B_", MDS_FORCE_JUMP },
		{ "@MENUS_FORCE_PULL_SLASH", "@MENUS_FORCE_PULL_SLASH_DESC", "BOTH_PULL_IMPALE_SWING", MDS_SABER },
		{ "@MENUS_STRONG_ATTACK_KATA", "@MENUS_STRONG_ATTACK_KATA_DESC", "BOTH_A3_SPECIAL", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN", MDS_FORCE_JUMP },
		{ "@MENUS_CARTWHEEL", "@MENUS_CARTWHEEL_DESC", "BOTH_ARIAL_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB2_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		//Dual Sabers
		{ "@MENUS_SLASH_BACK", "@MENUS_SLASH_BACK_DESC", "BOTH_ATTACK_BACK", MDS_SABER },
		{ "@MENUS_FLIP_FORWARD_ATTACK", "@MENUS_FLIP_FORWARD_ATTACK_DESC", "BOTH_JUMPATTACK6", MDS_FORCE_JUMP },
		{ "@MENUS_DUAL_SABERS_TWIRL", "@MENUS_DUAL_SABERS_TWIRL_DESC", "BOTH_SPINATTACK6", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN_DUAL", MDS_FORCE_JUMP },
		{ "@MENUS_DUAL_SABER_BARRIER", "@MENUS_DUAL_SABER_BARRIER_DESC", "BOTH_A6_SABERPROTECT", MDS_SABER },
		{ "@MENUS_DUAL_STAB_FRONT_BACK", "@MENUS_DUAL_STAB_FRONT_BACK_DESC", "BOTH_A6_FB", MDS_SABER },
		{ "@MENUS_DUAL_STAB_LEFT_RIGHT", "@MENUS_DUAL_STAB_LEFT_RIGHT_DESC", "BOTH_A6_LR", MDS_SABER },
		{ "@MENUS_CARTWHEEL", "@MENUS_CARTWHEEL_DESC", "BOTH_ARIAL_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		// Saber Staff
		{ "@MENUS_STAB_BACK", "@MENUS_STAB_BACK_DESC", "BOTH_A2_STABBACK1", MDS_SABER },
		{ "@MENUS_BACK_FLIP_ATTACK", "@MENUS_BACK_FLIP_ATTACK_DESC", "BOTH_JUMPATTACK7", MDS_FORCE_JUMP },
		{ "@MENUS_SABER_STAFF_TWIRL", "@MENUS_SABER_STAFF_TWIRL_DESC", "BOTH_SPINATTACK7", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN_STAFF", MDS_FORCE_JUMP },
		{ "@MENUS_SPINNING_KATA", "@MENUS_SPINNING_KATA_DESC", "BOTH_A7_SOULCAL", MDS_SABER },
		{ "@MENUS_KICK1", "@MENUS_KICK1_DESC", "BOTH_A7_KICK_F", MDS_FORCE_JUMP },
		{ "@MENUS_JUMP_KICK", "@MENUS_JUMP_KICK_DESC", "BOTH_A7_KICK_F_AIR", MDS_FORCE_JUMP },
		{ "@MENUS_SPLIT_KICK", "@MENUS_SPLIT_KICK_DESC", "BOTH_A7_KICK_RL", MDS_FORCE_JUMP },
		{ "@MENUS_SPIN_KICK", "@MENUS_SPIN_KICK_DESC", "BOTH_A7_KICK_S", MDS_FORCE_JUMP },
		{ "@MENUS_FLIP_KICK", "@MENUS_FLIP_KICK_DESC", "BOTH_A7_KICK_BF", MDS_FORCE_JUMP },
		{ "@MENUS_BUTTERFLY_ATTACK", "@MENUS_BUTTERFLY_ATTACK_DESC", "BOTH_BUTTERFLY_FR1", MDS_SABER },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB2_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	}
};

#ifdef SP_GAME
static int gamecodetoui[] = { 4, 2, 3, 0, 5, 1, 6 };

uiInfo_t uiInfo;

static void UI_RegisterCvars();
void UI_Load();

static int UI_GetScreenshotFormatForString(const char* str)
{
	if (!Q_stricmp(str, "jpg") || !Q_stricmp(str, "jpeg"))
		return SSF_JPEG;
	if (!Q_stricmp(str, "tga"))
		return SSF_TGA;
	if (!Q_stricmp(str, "png"))
		return SSF_PNG;
	return -1;
}

static const char* UI_GetScreenshotFormatString(const int format)
{
	switch (format)
	{
	default:
	case SSF_JPEG:
		return "jpg";
	case SSF_TGA:
		return "tga";
	case SSF_PNG:
		return "png";
	}
}

using cvarTable_t = struct cvarTable_s
{
	vmCvar_t* vmCvar;
	const char* cvarName;
	const char* defaultString;
	void (*update)();
	uint32_t cvarFlags;
};

vmCvar_t ui_menuFiles;
vmCvar_t ui_hudFiles;
vmCvar_t ui_hudScale; // cg_hudScale, registered here too so the Setup menu's HUD Scale slider has it before cgame has loaded (SJE 2026-12-02)

vmCvar_t ui_char_anim;
vmCvar_t ui_char_model;
vmCvar_t ui_char_skin_head;
vmCvar_t ui_char_skin_torso;
vmCvar_t ui_char_skin_legs;
vmCvar_t ui_saber_type;
vmCvar_t ui_saber;
vmCvar_t ui_saber2;
vmCvar_t ui_saber_color;
vmCvar_t ui_saber2_color;
vmCvar_t ui_char_color_red;
vmCvar_t ui_char_color_green;
vmCvar_t ui_char_color_blue;
vmCvar_t ui_PrecacheModels;
vmCvar_t ui_screenshotType;

vmCvar_t ui_char_color_2_red;
vmCvar_t ui_char_color_2_green;
vmCvar_t ui_char_color_2_blue;

vmCvar_t ui_rgb_saber_red;
vmCvar_t ui_rgb_saber_green;
vmCvar_t ui_rgb_saber_blue;

vmCvar_t ui_rgb_saber2_red;
vmCvar_t ui_rgb_saber2_green;
vmCvar_t ui_rgb_saber2_blue;

vmCvar_t ui_SFXSabers;
vmCvar_t ui_SFXSabersGlowSize;
vmCvar_t ui_SFXSabersCoreSize;

vmCvar_t ui_SFXSabersGlowSizeBF2;
vmCvar_t ui_SFXSabersCoreSizeBF2;
vmCvar_t ui_SFXSabersGlowSizeSFX;
vmCvar_t ui_SFXSabersCoreSizeSFX;
vmCvar_t ui_SFXSabersGlowSizeEP1;
vmCvar_t ui_SFXSabersCoreSizeEP1;
vmCvar_t ui_SFXSabersGlowSizeEP2;
vmCvar_t ui_SFXSabersCoreSizeEP2;
vmCvar_t ui_SFXSabersGlowSizeEP3;
vmCvar_t ui_SFXSabersCoreSizeEP3;
vmCvar_t ui_SFXSabersGlowSizeOT;
vmCvar_t ui_SFXSabersCoreSizeOT;
vmCvar_t ui_SFXSabersGlowSizeTFA;
vmCvar_t ui_SFXSabersCoreSizeTFA;
vmCvar_t ui_SFXSabersGlowSizeCSM;
vmCvar_t ui_SFXSabersCoreSizeCSM;

vmCvar_t ui_hilt_color_red;
vmCvar_t ui_hilt_color_green;
vmCvar_t ui_hilt_color_blue;

vmCvar_t ui_hilt2_color_red;
vmCvar_t ui_hilt2_color_green;
vmCvar_t ui_hilt2_color_blue;

vmCvar_t ui_char_model_angle;

vmCvar_t ui_com_outcast;
vmCvar_t ui_g_newgameplusJKA;
vmCvar_t ui_g_newgameplusJKO;
vmCvar_t ui_com_rend2;
vmCvar_t ui_r_AdvancedsurfaceSprites;
vmCvar_t ui_dynamicHud; // cg_dynamicHud, registered here too so the Game Options menu shows On before cgame has loaded

static void UI_UpdateScreenshot()
{
	qboolean changed = qfalse;
	// check some things
	if (ui_screenshotType.string[0] && isalpha(ui_screenshotType.string[0]))
	{
		const int ssf = UI_GetScreenshotFormatForString(ui_screenshotType.string);
		if (ssf == -1)
		{
			ui.Printf("UI Screenshot Format Type '%s' unrecognised, defaulting to JPEG\n", ui_screenshotType.string);
			uiInfo.uiDC.screenshotFormat = SSF_JPEG;
			changed = qtrue;
		}
		else
			uiInfo.uiDC.screenshotFormat = ssf;
	}
	else if (ui_screenshotType.integer < SSF_JPEG || ui_screenshotType.integer > SSF_PNG)
	{
		ui.Printf("ui_screenshotType %i is out of range, defaulting to 0 (JPEG)\n", ui_screenshotType.integer);
		uiInfo.uiDC.screenshotFormat = SSF_JPEG;
		changed = qtrue;
	}
	else
	{
		uiInfo.uiDC.screenshotFormat = atoi(ui_screenshotType.string);
		changed = qtrue;
	}

	if (changed)
	{
		Cvar_Set("ui_screenshotType", UI_GetScreenshotFormatString(uiInfo.uiDC.screenshotFormat));
		Cvar_Update(&ui_screenshotType);
	}
}

vmCvar_t r_ratiofix;

static void UI_Set2DRatio()
{
	if (r_ratiofix.integer)
	{
		uiInfo.uiDC.widthRatioCoef = static_cast<float>(SCREEN_WIDTH * uiInfo.uiDC.glconfig.vidHeight) / static_cast<
			float>(SCREEN_HEIGHT * uiInfo.uiDC.glconfig.vidWidth);
	}
	else
	{
		uiInfo.uiDC.widthRatioCoef = 1.0f;
	}
}

static cvarTable_t cvarTable[] =
{
	{ &ui_menuFiles, "ui_menuFiles", "ui/menus.txt", nullptr, CVAR_ARCHIVE },

	{ &ui_hudFiles, "cg_hudFiles", "ui/sje-hud.txt", nullptr, CVAR_ARCHIVE },

	{ &ui_hudScale, "cg_hudScale", "0.7", nullptr, CVAR_ARCHIVE },

	{ &ui_char_anim, "ui_char_anim", "BOTH_MENUIDLE1", nullptr, 0 },

	{ &ui_char_model, "ui_char_model", "", nullptr, 0 }, //these are filled in by the "g_*" versions on load
	{ &ui_char_skin_head, "ui_char_skin_head", "", nullptr, 0 },
	//the "g_*" versions are initialized in UI_Init, ui_atoms.cpp
	{ &ui_char_skin_torso, "ui_char_skin_torso", "", nullptr, 0 },
	{ &ui_char_skin_legs, "ui_char_skin_legs", "", nullptr, 0 },

	{ &ui_saber_type, "ui_saber_type", "", nullptr, 0 },
	{ &ui_saber, "ui_saber", "", nullptr, 0 },
	{ &ui_saber2, "ui_saber2", "", nullptr, 0 },
	{ &ui_saber_color, "ui_saber_color", "", nullptr, 0 },
	{ &ui_saber2_color, "ui_saber2_color", "", nullptr, 0 },

	{ &ui_char_color_red, "ui_char_color_red", "", nullptr, 0 },
	{ &ui_char_color_green, "ui_char_color_green", "", nullptr, 0 },
	{ &ui_char_color_blue, "ui_char_color_blue", "", nullptr, 0 },

	{ &ui_char_color_2_red,		"ui_char_color_2_red",	"", nullptr, 0 },
	{ &ui_char_color_2_green,		"ui_char_color_2_green",	"", nullptr, 0 },
	{ &ui_char_color_2_blue,		"ui_char_color_2_blue",	"", nullptr, 0 },

	{ &ui_PrecacheModels, "ui_PrecacheModels", "0", nullptr, CVAR_ARCHIVE },

	{ &ui_screenshotType, "ui_screenshotType", "jpg", UI_UpdateScreenshot, CVAR_ARCHIVE },

	{ &ui_rgb_saber_red, "ui_rgb_saber_red", "", nullptr, 0 },
	{ &ui_rgb_saber_blue, "ui_rgb_saber_blue", "", nullptr, 0 },
	{ &ui_rgb_saber_green, "ui_rgb_saber_green", "", nullptr, 0 },
	{ &ui_rgb_saber2_red, "ui_rgb_saber2_red", "", nullptr, 0 },
	{ &ui_rgb_saber2_blue, "ui_rgb_saber2_blue", "", nullptr, 0 },
	{ &ui_rgb_saber2_green, "ui_rgb_saber2_green", "", nullptr, 0 },

	{ &ui_hilt_color_red,		"ui_hilt_color_red",	"", nullptr, 0 },
	{ &ui_hilt_color_green,		"ui_hilt_color_green",	"", nullptr, 0 },
	{ &ui_hilt_color_blue,		"ui_hilt_color_blue",	"", nullptr, 0 },

	{ &ui_hilt2_color_red,		"ui_hilt2_color_red",	"", nullptr, 0 },
	{ &ui_hilt2_color_green,	"ui_hilt2_color_green",	"", nullptr, 0 },
	{ &ui_hilt2_color_blue,		"ui_hilt2_color_blue",	"", nullptr, 0 },

	{ &ui_SFXSabers, "cg_SFXSabers", "3", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSize, "cg_SFXSabersGlowSize", "0.6f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSize, "cg_SFXSabersCoreSize", "0.5f", nullptr, CVAR_ARCHIVE },

	{ &ui_SFXSabersGlowSizeBF2, "cg_SFXSabersGlowSizeBF2", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeBF2, "cg_SFXSabersCoreSizeBF2", "0.5f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeSFX, "cg_SFXSabersGlowSizeSFX", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeSFX, "cg_SFXSabersCoreSizeSFX", "0.5f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeEP1, "cg_SFXSabersGlowSizeEP1", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeEP1, "cg_SFXSabersCoreSizeEP1", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeEP2, "cg_SFXSabersGlowSizeEP2", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeEP2, "cg_SFXSabersCoreSizeEP2", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeEP3, "cg_SFXSabersGlowSizeEP3", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeEP3, "cg_SFXSabersCoreSizeEP3", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeOT, "cg_SFXSabersGlowSizeOT", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeOT, "cg_SFXSabersCoreSizeOT", "0.9f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeTFA, "cg_SFXSabersGlowSizeTFA", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeTFA, "cg_SFXSabersCoreSizeTFA", "0.8f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeCSM, "cg_SFXSabersGlowSizeCSM", "1.0f", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeCSM, "cg_SFXSabersCoreSizeCSM", "1.0f", nullptr, CVAR_ARCHIVE },

	{ &ui_char_model_angle, "ui_char_model_angle", "175", nullptr, 0 },

	{ &ui_com_outcast, "com_outcast", "0", nullptr, CVAR_ARCHIVE | CVAR_SAVEGAME },

	{ &r_ratiofix, "r_ratiofix", "0", UI_Set2DRatio, CVAR_ARCHIVE },

	{ &ui_g_newgameplusJKA, "g_newgameplusJKA", "0", nullptr, CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },

	{ &ui_g_newgameplusJKO, "g_newgameplusJKO", "0", nullptr, CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },

	{ &ui_com_rend2, "com_rend2", "1", nullptr, CVAR_ARCHIVE | CVAR_SAVEGAME },

	{ &ui_r_AdvancedsurfaceSprites, "r_advancedlod", "1", nullptr, CVAR_ARCHIVE | CVAR_SAVEGAME },

	{ &ui_dynamicHud, "cg_dynamicHud", "1", nullptr, CVAR_ARCHIVE },
};

constexpr auto FP_UPDATED_NONE = -1;
constexpr auto NOWEAPON = -1;

static constexpr size_t cvarTableSize = std::size(cvarTable);

void Text_Paint(float x, float y, float scale, vec4_t color, const char* text, int iMaxPixelWidth, int style,
	int iFontIndex);
int Key_GetCatcher();

constexpr auto UI_FPS_FRAMES = 4;

extern void SE_CheckForLanguageUpdates();

void _UI_Refresh(const int realtime)
{
	static int index;
	static int previousTimes[UI_FPS_FRAMES];

	UI_Pazaak_Frame(); // the singleplayer Pazaak match

	if (!(Key_GetCatcher() & KEYCATCH_UI))
	{
		return;
	}

	SE_CheckForLanguageUpdates();

	if (Menus_AnyFullScreenVisible())
	{
		//if not in full screen, don't mess with ghoul2
		//rww - ghoul2 needs to know what time it is even if the client/server are not running
		//FIXME: this screws up the game when you go back to the game...
		re.G2API_SetTime(realtime, 0);
		re.G2API_SetTime(realtime, 1);
	}

	uiInfo.uiDC.frameTime = realtime - uiInfo.uiDC.realTime;
	uiInfo.uiDC.realTime = realtime;

	previousTimes[index % UI_FPS_FRAMES] = uiInfo.uiDC.frameTime;
	index++;
	if (index > UI_FPS_FRAMES)
	{
		// average multiple frames together to smooth changes out a bit
		int total = 0;
		for (int i = 0; i < UI_FPS_FRAMES; i++)
		{
			total += previousTimes[i];
		}
		if (!total)
		{
			total = 1;
		}
		uiInfo.uiDC.FPS = static_cast<float>(1000 * UI_FPS_FRAMES) / total;
	}

	UI_UpdateCvars();

	if (Menu_Count() > 0)
	{
		// paint all the menus
		Menu_PaintAll();
	}

	// draw cursor
	UI_SetColor(nullptr);
	if (Menu_Count() > 0)
	{
		if (uiInfo.uiDC.cursorShow == qtrue)
		{
			if (ui_com_outcast.integer == 0 || ui_com_outcast.integer == 6 || ui_com_outcast.integer == 7)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_luke);
			}
			else if (ui_com_outcast.integer == 1 || ui_com_outcast.integer == 4 || ui_com_outcast.integer == 8)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_katarn);
			}
			else if (ui_com_outcast.integer == 2 || ui_com_outcast.integer == 3 || ui_com_outcast.integer == 5)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_kylo);
			}
			else
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor);
			}
		}
	}
}

#define MODSBUFSIZE (MAX_MODS * MAX_QPATH)

/*
===============
UI_LoadMods
===============
*/
static void UI_LoadMods()
{
	char dirlist[MODSBUFSIZE];

	uiInfo.modCount = 0;

	const int numdirs = FS_GetFileList("$modlist", "", dirlist, sizeof dirlist);
	char* dirptr = dirlist;
	for (int i = 0; i < numdirs; i++)
	{
		const int dirlen = strlen(dirptr) + 1;
		const char* descptr = dirptr + dirlen;
		uiInfo.modList[uiInfo.modCount].modName = String_Alloc(dirptr);
		uiInfo.modList[uiInfo.modCount].modDescr = String_Alloc(descptr);
		dirptr += dirlen + strlen(descptr) + 1;
		uiInfo.modCount++;
		if (uiInfo.modCount >= MAX_MODS)
		{
			break;
		}
	}
}

void UI_ReloadStrings_f(void)
{
	SE_NewLanguage();
	SE_LoadLanguage(se_language->string, SE_FALSE);
}

/*
================
vmMain

This is the only way control passes into the module.
This must be the very first function compiled into the .qvm file
================
*/
extern "C" Q_EXPORT intptr_t QDECL vmMain(int command, int arg0, int arg1, int arg2, int arg3, int arg4, int arg5,
	int arg6, int arg7, int arg8, int arg9, int arg10, int arg11)
{
	return 0;
}

/*
================
Text_Paint
================
*/
// iMaxPixelWidth is 0 here for no limit (but gets converted to -1), else max printable pixel width relative to start pos
//
void Text_Paint(const float x, const float y, const float scale, vec4_t color, const char* text,
	const int iMaxPixelWidth, const int style,
	int iFontIndex)
{
	if (iFontIndex == 0)
	{
		iFontIndex = uiInfo.uiDC.Assets.qhMediumFont;
	}
	// kludge.. convert JK2 menu styles to SOF2 printstring ctrl codes...
	//
	int iStyleOR = 0;
	switch (style)
	{
		//	case  ITEM_TEXTSTYLE_NORMAL:			iStyleOR = 0;break;					// JK2 normal text
		//	case  ITEM_TEXTSTYLE_BLINK:				iStyleOR = STYLE_BLINK;break;		// JK2 fast blinking
	case ITEM_TEXTSTYLE_PULSE: iStyleOR = STYLE_BLINK;
		break; // JK2 slow pulsing
	case ITEM_TEXTSTYLE_SHADOWED: iStyleOR = STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	case ITEM_TEXTSTYLE_OUTLINED: iStyleOR = STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	case ITEM_TEXTSTYLE_OUTLINESHADOWED: iStyleOR = STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	case ITEM_TEXTSTYLE_SHADOWEDMORE: iStyleOR = STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	default:;
	}

	ui.R_Font_DrawString(x, // int ox
		y, // int oy
		text, // const char *text
		color, // paletteRGBA_c c
		iStyleOR | iFontIndex, // const int iFontHandle
		!iMaxPixelWidth ? -1 : iMaxPixelWidth, // iMaxPixelWidth (-1 = none)
		scale // const float scale = 1.0f
	);
}

/*
================
Text_PaintWithCursor
================
*/
// iMaxPixelWidth is 0 here for no-limit
/*
===========================
Text_PaintWithCursor
- Draws text and a blinking cursor.
- Fixed MSVC C6386 by clamping iCopyCount to sizeof(sTemp) - 1.
===========================
*/
static void Text_PaintWithCursor(const float x,
	const float y,
	const float scale,
	vec4_t color,
	const char* text,
	const int cursorPos,
	const char cursor,
	const int iMaxPixelWidth,
	const int style,
	const int iFontIndex)
{
	/* Draw the base text first */
	Text_Paint(x, y, scale, color, text, iMaxPixelWidth, style, iFontIndex);

	/* Temporary buffer for measuring pixel width */
	char sTemp[1024];

	/* Compute safe copy length */
	int iCopyCount = (iMaxPixelWidth > 0)
		? Q_min(static_cast<int>(strlen(text)), iMaxPixelWidth)
		: static_cast<int>(strlen(text));

	iCopyCount = Q_min(iCopyCount, cursorPos);

	/* Clamp to avoid buffer overrun (fixes C6386) */
	iCopyCount = Q_min(iCopyCount, static_cast<int>(sizeof(sTemp) - 1));

	/* Copy safely */
	if (iCopyCount > 0)
	{
		memcpy(sTemp, text, iCopyCount);
	}

	/* Always null‑terminate */
	sTemp[iCopyCount] = '\0';

	/* Measure pixel width of the substring */
	const int iNextXpos = ui.R_Font_StrLenPixels(sTemp, iFontIndex, scale);

	/* Draw the cursor at the correct pixel offset */
	Text_Paint(x + iNextXpos,
		y,
		scale,
		color,
		va("%c", cursor),
		iMaxPixelWidth,
		style | ITEM_TEXTSTYLE_BLINK,
		iFontIndex);
}

// ------------------------------------------------------------------------------------------------------------------
// The saber builder (from JA Enhanced): ext_data/sabers/*.csab list hilts built from part skins
// (models/weapons2/<folder>/<root><n>.skin, each with an icon_<root><n> image). The saber menu picks one skin per part
// (ui_saber_skin1-5 / ui_saber2_skin1-5, copied to g_saber_skin1-5 / g_saber2_skin1-5 by "updatesabercvars"), and the
// game and the menu preview use "models/weapons2/<folder>/|_|<part1>|<part2>|<part3>|<part4>|<part5>" as the hilt's
// skin (the renderer puts the parts together).
// ------------------------------------------------------------------------------------------------------------------
extern void Menu_ShowItemByName(menuDef_t* menu, const char* p, qboolean bShow);
#else
static siegeClassDesc_t g_UIClassDescriptions[MAX_SIEGE_CLASSES];
static siegeTeam_t* siegeTeam1 = NULL, * siegeTeam2 = NULL;
static int g_UIGloballySelectedSiegeClass = -1;

//Cut down version of the stuff used in the game code
//This is just the bare essentials of what we need to load animations properly for ui ghoul2 models.
//This function doesn't need to be sync'd with the BG_ version in bg_panimate.c unless some sort of fundamental change
//is made. Just make sure the variables/functions accessed in ui_shared.c exist in both modules.
qboolean UIPAFtextLoaded = qfalse;
animation_t uiHumanoidAnimations[MAX_TOTALANIMATIONS];
//humanoid animations are the only ones that are statically allocated.

bgLoadedAnim_t bgAllAnims[MAX_ANIM_FILES];
int uiNumAllAnims = 1; //start off at 0, because 0 will always be assigned to humanoid.

static animation_t* UI_AnimsetAlloc(void)
{
	assert(uiNumAllAnims < MAX_ANIM_FILES);
	if (uiNumAllAnims >= MAX_ANIM_FILES)
	{
		// SJE: release-build guard (was only an assert): never write past bgAllAnims
		Com_Printf(S_COLOR_YELLOW "WARNING: UI_AnimsetAlloc: no free animation slot (MAX_ANIM_FILES %d)\n", MAX_ANIM_FILES);
		return NULL;
	}
	bgAllAnims[uiNumAllAnims].anims = (animation_t*)BG_Alloc(sizeof(animation_t) * MAX_TOTALANIMATIONS);

	return bgAllAnims[uiNumAllAnims].anims;
}

/*
======================
UI_ParseAnimationFile

Read a configuration file containing animation counts and rates
models/players/visor/animation.cfg, etc

======================
*/
static char UIPAFtext[262144]; // MD->SJE parity (2026-10-13): 256 KB (was 180000), as bg_panimate.c BG_ANIM_TEXT_BUFFER_SIZE

int UI_ParseAnimationFile(const char* filename, animation_t* animset, qboolean is_humanoid)
{
	char* text_p = NULL;
	int i = 0;
	int used_index = 0;
	int nextIndex = uiNumAllAnims;

	fileHandle_t f = 0;

	if (!is_humanoid)
	{
		i = 1;
		while (i < uiNumAllAnims)
		{
			//see if it's been loaded already
			if (!Q_stricmp(bgAllAnims[i].filename, filename))
			{
				animset = bgAllAnims[i].anims;
				return i; //alright, we already have it.
			}
			i++;
		}

		//Looks like it has not yet been loaded. Allocate space for the anim set if we need to, and continue along.
		if (!animset)
		{
			if (strstr(filename, "players/_humanoid/"))
			{
				//then use the static humanoid set.
				animset = uiHumanoidAnimations;
				is_humanoid = qtrue;
				nextIndex = 0;
			}
			else
			{
				animset = UI_AnimsetAlloc();

				if (!animset)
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
		assert(animset);
	}
#endif

	// load the file
	if (!UIPAFtextLoaded || !is_humanoid)
	{
		//rww - We are always using the same animation config now. So only load it once.
		const int len = trap->FS_Open(filename, &f, FS_READ);

		if (!f)
		{
			return -1;
		}
		if (len >= sizeof UIPAFtext - 1)
		{
			trap->FS_Close(f);
			Com_Error(ERR_DROP, "%s exceeds the allowed ui-side animation buffer!", filename);
		}

		trap->FS_Read(UIPAFtext, len, f);
		UIPAFtext[len] = 0;
		trap->FS_Close(f);
	}
	else
	{
		return 0; //humanoid index
	}

	// parse the text
	text_p = UIPAFtext;

	//FIXME: have some way of playing anims backwards... negative numFrames?

	//initialize anim array so that from 0 to MAX_ANIMATIONS, set default values of 0 1 0 100
	for (i = 0; i < MAX_ANIMATIONS; i++)
	{
		animset[i].firstFrame = 0;
		animset[i].numFrames = 0;
		animset[i].loopFrames = -1;
		animset[i].frameLerp = 100;
	}

	COM_BeginParseSession("UI_ParseAnimationFile");

	// read information for each frame
	while (1)
	{
		const char* token = COM_Parse(&text_p);

		if (!token || !token[0])
		{
			break;
		}

		const int animNum = GetIDForString(animTable, token);
		if (animNum == -1)
		{
			//#ifndef FINAL_BUILD
#ifdef _DEBUG
			//Com_Printf(S_COLOR_RED"WARNING: Unknown token %s in %s\n", token, filename);
#endif
			continue;
		}

		token = COM_Parse(&text_p);
		if (!token)
		{
			break;
		}
		animset[animNum].firstFrame = atoi(token);

		token = COM_Parse(&text_p);
		if (!token)
		{
			break;
		}
		animset[animNum].numFrames = atoi(token);

		token = COM_Parse(&text_p);
		if (!token)
		{
			break;
		}
		animset[animNum].loopFrames = atoi(token);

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
			animset[animNum].frameLerp = floor(1000.0f / fps);
		}
		else
		{
			animset[animNum].frameLerp = ceil(1000.0f / fps);
		}
	}

#ifdef _DEBUG
	//Check the array, and print the ones that have nothing in them.
	/*
	for(i = 0; i < MAX_ANIMATIONS; i++)
	{
		if (animTable[i].name != NULL)		// This animation reference exists.
		{
			if (animset[i].firstFrame <= 0 && animset[i].numFrames <=0)
			{	// This is an empty animation reference.
				Com_Printf("***ANIMTABLE reference #%d (%s) is empty!\n", i, animTable[i].name);
			}
		}
	}
	*/
#endif // _DEBUG

	if (is_humanoid)
	{
		bgAllAnims[0].anims = animset;
		Q_strncpyz(bgAllAnims[0].filename, filename, sizeof bgAllAnims[0].filename);
		UIPAFtextLoaded = qtrue;

		used_index = 0;
	}
	else
	{
		bgAllAnims[nextIndex].anims = animset;
		Q_strncpyz(bgAllAnims[nextIndex].filename, filename, sizeof bgAllAnims[nextIndex].filename);

		used_index = nextIndex;

		if (nextIndex)
		{
			//don't bother increasing the number if this ended up as a humanoid load.
			uiNumAllAnims++;
		}
		else
		{
			UIPAFtextLoaded = qtrue;
			used_index = 0;
		}
	}

	return used_index;
}

//menuDef_t *Menus_FindByName(const char *p);
void Menu_ShowItemByName(menuDef_t* menu, const char* p, const qboolean bShow);

void UpdateForceUsed();

char holdSPString[MAX_STRING_CHARS] = { 0 };

uiInfo_t uiInfo;

static void UI_StartServerRefresh(qboolean full);
static void UI_StopServerRefresh(void);
static void UI_DoServerRefresh(void);
static void UI_BuildServerDisplayList(int force);
static void UI_BuildServerStatus(qboolean force);
static void UI_BuildFindPlayerList(qboolean force);
static int QDECL UI_ServersQsortCompare(const void* arg1, const void* arg2);
static int UI_MapCountByGameType(qboolean singlePlayer);
static int UI_HeadCountByColor(void);
static void UI_ParseGameInfo(const char* teamFile);
static const char* UI_SelectedMap(int index, int* actual);
static int UI_GetIndexFromSelection(int actual);
static void UI_SiegeClassCnt(int team);

int uiSkinColor = TEAM_FREE;
int uiHoldSkinColor = TEAM_FREE;
// Stores the skin color so that in non-team games, the player screen remembers the team you chose, in case you're coming back from the force powers screen.

static const char* skillLevels[] = {
	"SKILL1", // "Initiate"
	"SKILL2", // "Padawan"
	"SKILL3", // "Jedi"
	"SKILL4", // "Jedi Knight"
	"SKILL5" // "Jedi Master"
};
static const size_t numSkillLevels = ARRAY_LEN(skillLevels);

static const char* gameTypes[] =
{
	"FFA",
	"Holocron",
	"JediMaster",
	"Duel",
	"PowerDuel",
	"SP",
	"Team FFA",
	"Siege",
	"CTF",
	"CTY",
	"MB",
};
static const int numGameTypes = ARRAY_LEN(gameTypes);

static char* netNames[] = {
	"???",
	"UDP",
	NULL
};

static const int numNetNames = ARRAY_LEN(netNames) - 1;

const char* UI_GetStringEdString(const char* refSection, const char* refName);

const char* UI_TeamName(int team)
{
	if (team == TEAM_RED)
		return "RED";
	if (team == TEAM_BLUE)
		return "BLUE";
	if (team == TEAM_SPECTATOR)
		return "SPECTATOR";
	return "FREE";
}

// returns either string or NULL for OOR...
//
static const char* GetCRDelineatedString(const char* psStripFileRef, const char* psStripStringRef, int iIndex)
{
	static char sTemp[256];
	const char* psList = UI_GetStringEdString(psStripFileRef, psStripStringRef);

	while (iIndex--)
	{
		psList = strchr(psList, '\n');
		if (!psList)
		{
			return NULL; // OOR
		}
		psList++;
	}

	Q_strncpyz(sTemp, psList, sizeof sTemp);
	char* p = strchr(sTemp, '\n');
	if (p)
	{
		*p = '\0';
	}

	return sTemp;
}

static const char* GetMonthAbbrevString(int iMonth)
{
	const char* p = GetCRDelineatedString("MP_INGAME", "MONTHS", iMonth);

	return p ? p : "Jan"; // sanity
}

#define UIAS_LOCAL				0
#define UIAS_GLOBAL1			1
#define UIAS_GLOBAL2			2
#define UIAS_GLOBAL3			3
#define UIAS_GLOBAL4			4
#define UIAS_GLOBAL5			5
#define UIAS_FAVORITES			6

#define UI_MAX_MASTER_SERVERS	5

// Convert ui's net source to AS_* used by trap calls.
static int UI_SourceForLAN(void)
{
	switch (ui_netSource.integer)
	{
	default:
	case UIAS_LOCAL:
		return AS_LOCAL;
	case UIAS_GLOBAL1:
	case UIAS_GLOBAL2:
	case UIAS_GLOBAL3:
	case UIAS_GLOBAL4:
	case UIAS_GLOBAL5:
		return AS_GLOBAL;
	case UIAS_FAVORITES:
		return AS_FAVORITES;
	}
}

static const int numNetSources = 7; // now hard-entered in StringEd file
static const char* GetNetSourceString(int iSource)
{
	static char result[256] = { 0 };

	Q_strncpyz(result, GetCRDelineatedString("MP_INGAME", "NET_SOURCES", UI_SourceForLAN()), sizeof result);

	if (iSource >= UIAS_GLOBAL1 && iSource <= UIAS_GLOBAL5)
	{
		Q_strcat(result, sizeof result, va(" %d", iSource));
	}

	return result;
}

void AssetCache(void)
{
	//if (Assets.textFont == NULL) {
	//}
	//Com_Printf("Menu Size: %i bytes\n", sizeof(Menus));
	uiInfo.uiDC.Assets.gradientBar = trap->R_RegisterShaderNoMip(ASSET_GRADIENTBAR);
	uiInfo.uiDC.Assets.fxBasePic = trap->R_RegisterShaderNoMip(ART_FX_BASE);
	uiInfo.uiDC.Assets.fxPic[0] = trap->R_RegisterShaderNoMip(ART_FX_RED);
	uiInfo.uiDC.Assets.fxPic[1] = trap->R_RegisterShaderNoMip(ART_FX_ORANGE);
	//trap->R_RegisterShaderNoMip( ART_FX_YELLOW );
	uiInfo.uiDC.Assets.fxPic[2] = trap->R_RegisterShaderNoMip(ART_FX_YELLOW);
	//trap->R_RegisterShaderNoMip( ART_FX_GREEN );
	uiInfo.uiDC.Assets.fxPic[3] = trap->R_RegisterShaderNoMip(ART_FX_GREEN);
	//trap->R_RegisterShaderNoMip( ART_FX_TEAL );
	uiInfo.uiDC.Assets.fxPic[4] = trap->R_RegisterShaderNoMip(ART_FX_BLUE);
	uiInfo.uiDC.Assets.fxPic[5] = trap->R_RegisterShaderNoMip(ART_FX_PURPLE);
	//trap->R_RegisterShaderNoMip( ART_FX_CYAN );
	uiInfo.uiDC.Assets.fxPic[6] = trap->R_RegisterShaderNoMip(ART_FX_WHITE);
	uiInfo.uiDC.Assets.scrollBar = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR);
	uiInfo.uiDC.Assets.scrollBarArrowDown = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWDOWN);
	uiInfo.uiDC.Assets.scrollBarArrowUp = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWUP);
	uiInfo.uiDC.Assets.scrollBarArrowLeft = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWLEFT);
	uiInfo.uiDC.Assets.scrollBarArrowRight = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWRIGHT);
	uiInfo.uiDC.Assets.scrollBarThumb = trap->R_RegisterShaderNoMip(ASSET_SCROLL_THUMB);
	uiInfo.uiDC.Assets.sliderBar = trap->R_RegisterShaderNoMip(ASSET_SLIDER_BAR);
	uiInfo.uiDC.Assets.sliderThumb = trap->R_RegisterShaderNoMip(ASSET_SLIDER_THUMB);

	// Icons for various server settings.
	uiInfo.uiDC.Assets.needPass = trap->R_RegisterShaderNoMip("gfx/menus/needpass");
	uiInfo.uiDC.Assets.noForce = trap->R_RegisterShaderNoMip("gfx/menus/noforce");
	uiInfo.uiDC.Assets.forceRestrict = trap->R_RegisterShaderNoMip("gfx/menus/forcerestrict");
	uiInfo.uiDC.Assets.saberOnly = trap->R_RegisterShaderNoMip("gfx/menus/saberonly");
	uiInfo.uiDC.Assets.trueJedi = trap->R_RegisterShaderNoMip("gfx/menus/truejedi");

	for (int n = 0; n < NUM_CROSSHAIRS; n++)
	{
		uiInfo.uiDC.Assets.crosshairShader[n] = trap->R_RegisterShaderNoMip(va("gfx/2d/crosshair%c", 'a' + n));
	}
}

int MenuFontToHandle(int i_menu_font)
{
	switch (i_menu_font)
	{
	case 1: return uiInfo.uiDC.Assets.qhSmallFont;
	case 2: return uiInfo.uiDC.Assets.qhMediumFont;
	case 3: return uiInfo.uiDC.Assets.qhBigFont;
	case 4: return uiInfo.uiDC.Assets.qhSmall2Font;
	default:;
	}

	return uiInfo.uiDC.Assets.qhMediumFont; // 0;
}

static void Text_Paint(float x, float y, float scale, vec4_t color, const char* text, float adjust, int iMaxPixelWidth, int style,
	int i_menu_font)
{
	int iStyleOR = 0;

	const int iFontIndex = MenuFontToHandle(i_menu_font);
	//
	// kludge.. convert JK2 menu styles to SOF2 printstring ctrl codes...
	//
	switch (style)
	{
	case ITEM_TEXTSTYLE_NORMAL: iStyleOR = 0;
		break; // JK2 normal text
	case ITEM_TEXTSTYLE_BLINK: iStyleOR = STYLE_BLINK;
		break; // JK2 fast blinking
	case ITEM_TEXTSTYLE_PULSE: iStyleOR = STYLE_BLINK;
		break; // JK2 slow pulsing
	case ITEM_TEXTSTYLE_SHADOWED: iStyleOR = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow
	case ITEM_TEXTSTYLE_OUTLINED: iStyleOR = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow
	case ITEM_TEXTSTYLE_OUTLINESHADOWED: iStyleOR = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow
	case ITEM_TEXTSTYLE_SHADOWEDMORE: iStyleOR = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow
	default:;
	}

	trap->R_Font_DrawString(x, // int ox
		y, // int oy
		text, // const char *text
		color, // paletteRGBA_c c
		iStyleOR | iFontIndex, // const int iFontHandle
		!iMaxPixelWidth ? -1 : iMaxPixelWidth, // iCharLimit (-1 = none)
		scale // const float scale = 1.0f
	);
}

static void Text_PaintWithCursor(float x, float y, float scale, vec4_t color, const char* text, int cursorPos, char cursor,
	int iMaxPixelWidth, int style, int i_menu_font)
{
	Text_Paint(x, y, scale, color, text, 0, iMaxPixelWidth, style, i_menu_font);

	// now print the cursor as well...  (excuse the braces, it's for porting C++ to C)
	//
	{
		char sTemp[1024] = { 0 };
		int iCopyCount = iMaxPixelWidth > 0 ? Q_min((int)strlen(text), iMaxPixelWidth) : (int)strlen(text);
		iCopyCount = Q_min(iCopyCount, cursorPos);
		iCopyCount = Q_min(iCopyCount, (int)sizeof(sTemp) - 1);

		// copy text into temp buffer for pixel measure...
		//
		if (iCopyCount < 0)
		{
			iCopyCount = 0; // the cursor is before the part of the text that is shown: the copy ran over the end and crashed
		}
		strncpy(sTemp, text, iCopyCount);
		sTemp[iCopyCount] = '\0';

		{
			const int iFontIndex = MenuFontToHandle(i_menu_font);
			const int iNextXpos = trap->R_Font_StrLenPixels(sTemp, iFontIndex, scale);

			Text_Paint(x + iNextXpos, y, scale, color, va("%c", cursor), 0, iMaxPixelWidth, style | ITEM_TEXTSTYLE_BLINK,
				i_menu_font);
		}
	}
}

// maxX param is initially an X limit, but is also used as feedback. 0 = text was clipped to fit within, else maxX = next pos
//
static void Text_Paint_Limit(float* maxX, float x, float y, float scale, vec4_t color, const char* text, float adjust,
	int limit, int i_menu_font)
{
	// this is kinda dirty, but...
	//
	const int iFontIndex = MenuFontToHandle(i_menu_font);

	//float fMax = *maxX;
	const int iPixelLen = trap->R_Font_StrLenPixels(text, iFontIndex, scale);
	if (x + iPixelLen > *maxX)
	{
		// whole text won't fit, so we need to print just the amount that does...
		//  Ok, this is slow and tacky, but only called occasionally, and it works...
		//
		char sTemp[4096] = { 0 }; // lazy assumption
		const char* psText = text;
		char* psOut = &sTemp[0];
		char* psOutLastGood = psOut;

		while (*psText && x + trap->R_Font_StrLenPixels(sTemp, iFontIndex, scale) <= *maxX
			&& psOut < &sTemp[sizeof sTemp - 1])
		{
			int iAdvanceCount = 0;
			psOutLastGood = psOut;

			const unsigned int uiLetter = trap->R_AnyLanguage_ReadCharFromString(psText, &iAdvanceCount, NULL);
			psText += iAdvanceCount;

			if (uiLetter > 255)
			{
				*psOut++ = uiLetter >> 8;
				*psOut++ = uiLetter & 0xFF;
			}
			else
			{
				*psOut++ = uiLetter & 0xFF;
			}
		}
		*psOutLastGood = '\0';

		*maxX = 0; // feedback
		Text_Paint(x, y, scale, color, sTemp, adjust, limit, ITEM_TEXTSTYLE_NORMAL, i_menu_font);
	}
	else
	{
		// whole text fits fine, so print it all...
		//
		*maxX = x + iPixelLen; // feedback the next position, as the caller expects
		Text_Paint(x, y, scale, color, text, adjust, limit, ITEM_TEXTSTYLE_NORMAL, i_menu_font);
	}
}
void UI_LoadMenus(const char* menuFile, const qboolean reset);

static void UI_LoadNonIngame()
{
	const char* menuSet = UI_Cvar_VariableString("ui_menuFilesMP");
	if (menuSet == NULL || menuSet[0] == '\0')
	{
		menuSet = "ui/SJE_MP/mpmenus.txt";
	}
	UI_LoadMenus(menuSet, qfalse);
	uiInfo.inGameLoad = qfalse;
}

/*
===============
UI_BuildPlayerList
===============
*/
static void UI_BuildPlayerList()
{
	uiClientState_t cs = { 0 };
	int n = 0;
	char info[MAX_INFO_STRING] = { 0 };

	trap->GetClientState(&cs);
	trap->GetConfigString(CS_PLAYERS + cs.clientNum, info, MAX_INFO_STRING);
	uiInfo.playerNumber = cs.clientNum;
	uiInfo.teamLeader = atoi(Info_ValueForKey(info, "tl"));
	const int team = atoi(Info_ValueForKey(info, "t"));
	trap->GetConfigString(CS_SERVERINFO, info, sizeof info);
	const int count = atoi(Info_ValueForKey(info, "sv_maxclients"));
	uiInfo.playerCount = 0;
	uiInfo.myTeamCount = 0;
	int playerTeamNumber = 0;
	for (n = 0; n < count; n++)
	{
		trap->GetConfigString(CS_PLAYERS + n, info, MAX_INFO_STRING);

		if (info[0])
		{
			Q_strncpyz(uiInfo.playerNames[uiInfo.playerCount], Info_ValueForKey(info, "n"), MAX_NETNAME);
			Q_StripColor(uiInfo.playerNames[uiInfo.playerCount]);
			uiInfo.playerIndexes[uiInfo.playerCount] = n;
			uiInfo.playerCount++;
			const int team2 = atoi(Info_ValueForKey(info, "t"));
			if (team2 == team && n != uiInfo.playerNumber)
			{
				Q_strncpyz(uiInfo.teamNames[uiInfo.myTeamCount], Info_ValueForKey(info, "n"), MAX_NETNAME);
				Q_StripColor(uiInfo.teamNames[uiInfo.myTeamCount]);
				uiInfo.teamclientNums[uiInfo.myTeamCount] = n;
				if (uiInfo.playerNumber == n)
				{
					playerTeamNumber = uiInfo.myTeamCount;
				}
				uiInfo.myTeamCount++;
			}
		}
	}

	if (!uiInfo.teamLeader)
	{
		trap->Cvar_Set("cg_selectedPlayer", va("%d", playerTeamNumber));
	}

	n = trap->Cvar_VariableValue("cg_selectedPlayer");
	if (n < 0 || n > uiInfo.myTeamCount)
	{
		n = 0;
	}

	if (n < uiInfo.myTeamCount)
	{
		trap->Cvar_Set("cg_selectedPlayerName", uiInfo.teamNames[n]);
	}
	else
	{
		trap->Cvar_Set("cg_selectedPlayerName", "Everyone");
	}

	if (!team || team == TEAM_SPECTATOR || !uiInfo.teamLeader)
	{
		n = uiInfo.myTeamCount;
		trap->Cvar_Set("cg_selectedPlayer", va("%d", n));
		trap->Cvar_Set("cg_selectedPlayerName", "N/A");
	}
}

void UI_ParseMenu(const char* menuFile);

static void UI_LoadSingleMenuFile(const char* menuFile)
{
	//load in a single menu file
	trap->PC_LoadGlobalDefines("ui/SJE_MP/menudef.h"); //Load globaldefines for parsing.
	UI_ParseMenu(menuFile);
	trap->PC_RemoveAllGlobalDefines(); //Close globaldefines.
}

// a SOLO cutscene skip runs the game fast (g_ICARUScb.c G_CameraSkip: timescale above 1 until the cutscene's camera
// goes off). The in-game menu pauses a solo game, so the camera could not go off and the game stayed fast behind the
// menu - its videos (gfx/menus/tutorial) ran fast too, and the engine's video player crashed (Jace 2026-12-19,
// kejim_post). So a menu that pauses the game puts it back to normal speed; the skipped cutscene goes on unseen and
// unheard at normal speed when the game goes on. Only in a game on this machine (a remote server's timescale is its own)
static void UI_PauseNormalSpeed(void)
{
	if (trap->Cvar_VariableValue("sv_running") && trap->Cvar_VariableValue("timescale") > 1.0f)
	{
		trap->Cvar_Set("timescale", "1");
	}
}

/*
-------------------------
The datapad (the missions' objective list) closes on its own key, as SP's (Jace 2026-12-22; SP: ui_shared.cpp
Menu_HandleKey). The key only counts when it is pressed while the menu is open and then let go: held down it repeats, and
would close the menu it has just opened, or open it again.
-------------------------
*/
static qboolean ui_datapadKeyReady; // the key that opened it was let go
static qboolean ui_datapadKeyDown; // ... and pressed again

static qboolean UI_IsDatapadKey(int key)
{
	char bind[256] = { 0 };

	if (key & K_CHAR_FLAG || key < 0 || key >= MAX_KEYS)
	{
		return qfalse;
	}
	if (key >= 'a' && key <= 'z')
	{
		key += 'A' - 'a'; // (binds are kept on the capital)
	}
	trap->Key_GetBindingBuf(key, bind, sizeof bind);
	return !Q_stricmp(bind, "datapad") || !Q_stricmp(bind, "missionobjectives") ? qtrue : qfalse;
}

// SP's datapad (2026-12-22): its five menus, SP's own files
static qboolean UI_InDatapad(void)
{
	const menuDef_t* menu = Menu_GetFocused();

	return menu && menu->window.name && !Q_stricmpn(menu->window.name, "datapad", 7) ? qtrue : qfalse;
}

// the moves page: the datapad's, or the rules menu's
static menuDef_t* UI_MovesMenu(void)
{
	return Menus_FindByName(UI_InDatapad() ? "datapadMovesMenu" : "rulesMenu_moves");
}

static void UI_DatapadLoad(const char* menuFile, const char* menuName)
{
	fileHandle_t f = 0;

	if (menuName && Menus_FindByName(menuName) || trap->FS_Open(menuFile, &f, FS_READ) <= 0)
	{
		if (f)
		{
			trap->FS_Close(f);
		}
		return; // it is loaded, or not there
	}
	trap->FS_Close(f);
	UI_LoadSingleMenuFile(menuFile);
}

// opens SP's datapad: on the new force power, else on the mission page (SP ui_main.cpp UI_DataPadMenu). qfalse: SP's menus
// are not there
static qboolean UI_DatapadOpen(void)
{
	static const char* const pages[][2] = {
		{ "ui/datapadmission.menu", "datapadMissionMenu" },
		{ "ui/datapadweapons.menu", "datapadWeaponsMenu" },
		{ "ui/datapadinventory.menu", "datapadInventoryMenu" },
		{ "ui/datapadforcepowers.menu", "datapadForcePowersMenu" },
		{ "ui/datapadmoves.menu", "datapadMovesMenu" },
	};

	if (!trap->CG_DrawDataPad)
	{
		return qfalse;
	}
	for (int i = 0; i < (int)ARRAY_LEN(pages); i++)
	{
		menuDef_t* menu = NULL;

		UI_DatapadLoad(pages[i][0], pages[i][1]);
		menu = Menus_FindByName(pages[i][1]);
		if (menu)
		{
			// SP's files have "visible 1": just loaded they are all open at once, and the hidden moves page took the mouse
			// (crash 2026-12-22). Only the page activated below is open
			menu->window.flags &= ~(WINDOW_HASFOCUS | WINDOW_VISIBLE);
			// SP's numbers for the lists of the moves page are MP's for the player's torso and leg skins
			for (int k = 0; k < menu->itemCount; k++)
			{
				if (menu->items[k]->special == 21)
				{
					menu->items[k]->special = FEEDER_MOVES;
				}
				else if (menu->items[k]->special == 22)
				{
					menu->items[k]->special = FEEDER_MOVES_TITLES;
				}
			}
			menu->fullScreen = qfalse; // (the client hardly runs the cgame behind a full screen menu; its black covers all)
		}
	}
	if (!Menus_FindByName("datapadMissionMenu"))
	{
		return qfalse;
	}
	// a SOLO game stops meanwhile, as SP's
	UI_PauseNormalSpeed();
	trap->Cvar_Set("cl_paused", "1");
	if (trap->Cvar_VariableValue("cg_updatedDataPadForcePower1") && Menus_FindByName("datapadForcePowersMenu"))
	{
		Menus_ActivateByName("datapadForcePowersMenu");
	}
	else
	{
		Menus_ActivateByName("datapadMissionMenu");
	}
	return qtrue;
}

static void UI_DatapadClose(void)
{
	trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
	trap->Key_ClearStates();
	trap->Cvar_Set("cl_paused", "0");
	Menus_CloseAll();
	// what was new was seen
	trap->Cvar_Set("cg_updatedDataPadForcePower1", "0");
	trap->Cvar_Set("cg_updatedDataPadForcePower2", "0");
	trap->Cvar_Set("cg_updatedDataPadForcePower3", "0");
	trap->Cvar_Set("cg_updatedDataPadObjective", "0");
}

static void UI_DatapadOpened(void)
{
	ui_datapadKeyReady = qtrue;
	ui_datapadKeyDown = qfalse;
	for (int i = 0; i < MAX_KEYS; i++)
	{
		if (trap->Key_IsDown(i) && UI_IsDatapadKey(i))
		{
			ui_datapadKeyReady = qfalse;
			break;
		}
	}
}

// qtrue: it was the datapad's key in the datapad
static qboolean UI_DatapadKey(const int key, const qboolean down)
{
	const menuDef_t* menu = Menu_GetFocused();

	if (!menu || !menu->window.name)
	{
		return qfalse;
	}
	if (UI_InDatapad() && key == A_ESCAPE)
	{
		if (down)
		{
			trap->S_StartLocalSound(trap->S_RegisterSound("sound/interface/esc.wav"), CHAN_LOCAL_SOUND);
			UI_DatapadClose();
		}
		return qtrue;
	}
	if (!UI_InDatapad() && !Q_stristr(menu->window.name, "/missionobjectives") || !UI_IsDatapadKey(key))
	{
		return qfalse;
	}
	if (down)
	{
		if (ui_datapadKeyReady)
		{
			ui_datapadKeyDown = qtrue;
		}
	}
	else if (ui_datapadKeyDown)
	{
		// as the menu's own onESC (uiScript closeingame)
		ui_datapadKeyDown = qfalse;
		trap->S_StartLocalSound(trap->S_RegisterSound("sound/interface/button1.wav"), CHAN_LOCAL_SOUND);
		UI_DatapadClose();
	}
	else
	{
		ui_datapadKeyReady = qtrue;
	}
	return qtrue;
}

static void UI_SetActiveMenu(uiMenuCommand_t menu)
{
	// this should be the ONLY way the menu system is brought up
	// enusure minumum menu data is cached
	if (Menu_Count() > 0)
	{
		char buf[256] = { 0 };
		vec3_t v = { 0 };
		v[0] = v[1] = v[2] = 0;
		switch (menu)
		{
		case UIMENU_NONE:
			trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
			trap->Key_ClearStates();
			trap->Cvar_Set("cl_paused", "0");
			Menus_CloseAll();

			return;
		case UIMENU_MAIN:
		{
			//	trap->Cvar_Set( "sv_killserver", "1" );
			trap->Key_SetCatcher(KEYCATCH_UI);
			//	trap->S_StartLocalSound( trap_S_RegisterSound("sound/misc/menu_background.wav", qfalse) , CHAN_LOCAL_SOUND );
			//	trap->S_StartBackgroundTrack("sound/misc/menu_background.wav", NULL);
			if (uiInfo.inGameLoad)
				UI_LoadNonIngame();

			Menus_CloseAll();
			Menus_ActivateByName("main");
			trap->Cvar_VariableStringBuffer("com_errorMessage", buf, sizeof buf);

			if (buf[0])
			{
				if (!ui_singlePlayerActive.integer)
				{
					Menus_ActivateByName("error_popmenu");
				}
				else
				{
					trap->Cvar_Set("com_errorMessage", "");
				}
			}
			return;
		}

		case UIMENU_TEAM:
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_ActivateByName("team");
			return;
		case UIMENU_POSTGAME:
			//trap->Cvar_Set( "sv_killserver", "1" );
			trap->Key_SetCatcher(KEYCATCH_UI);
			if (uiInfo.inGameLoad)
				UI_LoadNonIngame();
			Menus_CloseAll();
			Menus_ActivateByName("endofgame");
			return;
		case UIMENU_INGAME:
			UI_PauseNormalSpeed();
			trap->Cvar_Set("cl_paused", "1");
			trap->Key_SetCatcher(KEYCATCH_UI);
			UI_BuildPlayerList();
			Menus_CloseAll();
			Menus_ActivateByName("ingame");
			return;
		case UIMENU_PLAYERCONFIG:
			// trap->Cvar_Set( "cl_paused", "1" );
			trap->Key_SetCatcher(KEYCATCH_UI);
			UI_BuildPlayerList();
			Menus_CloseAll();
			Menus_ActivateByName("ingame_player");
			UpdateForceUsed();
			return;
		case UIMENU_PLAYERFORCE:
			// trap->Cvar_Set( "cl_paused", "1" );
			trap->Key_SetCatcher(KEYCATCH_UI);
			UI_BuildPlayerList();
			Menus_CloseAll();
			Menus_ActivateByName("ingame_playerforce");
			UpdateForceUsed();
			return;
		case UIMENU_SIEGEMESSAGE:
			// trap->Cvar_Set( "cl_paused", "1" );
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("siege_popmenu");
			return;
		case UIMENU_SIEGEOBJECTIVES:
			// trap->Cvar_Set( "cl_paused", "1" );
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("ingame_siegeobjectives");
			return;
		case UIMENU_VOICECHAT:
			// trap->Cvar_Set( "cl_paused", "1" );
			// No chatin non-siege games.

			if (trap->Cvar_VariableValue("g_gametype") < GT_TEAM)
			{
				return;
			}

			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("ingame_voicechat");
			return;
		case UIMENU_CLOSEALL:
			Menus_CloseAll();
			return;
		case UIMENU_CLASSSEL:
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("ingame_siegeclass");
			return;
		case UIMENU_BRIEFING:
			trap->Cvar_VariableStringBuffer("ui_menubrief", buf, sizeof buf);
			UI_DatapadOpened(); // (before Key_SetCatcher: it forgets which keys are held)
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			if (Q_stristr(buf, "/missionobjectives") && UI_DatapadOpen())
			{
				return; // SP's datapad
			}
			if (!Menus_ActivateByName(buf))
			{
				//menu not loaded.  Try loading a .menu with the same name as this menu.
				UI_LoadSingleMenuFile(va("ui/%s.menu", buf));
				Menus_ActivateByName(buf);
			}
			return;
		case UIMENU_ADMIN:
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("ingame_admin");
			return;
		}
	}
}

static void UI_DrawCenteredPic(qhandle_t image, int w, int h)
{
	const int x = (SCREEN_WIDTH - w) / 2;
	const int y = (SCREEN_HEIGHT - h) / 2;
	UI_DrawHandlePic(x, y, w, h, image);
}

int frameCount = 0;
int startTime;

static void UI_BuildPlayerList();
char parsedFPMessage[1024];

extern int FPMessageTime;

void Text_PaintCenter(float x, float y, float scale, vec4_t color, const char* text, float adjust, int i_menu_font);

const char* UI_GetStringEdString(const char* refSection, const char* refName)
{
	static char text[1024] = { 0 };

	trap->SE_GetStringTextString(va("%s_%s", refSection, refName), text, sizeof text);
	return text;
}

void UI_SetColor(const float* rgba)
{
	trap->R_SetColor(rgba);
}

/*
=================
_UI_Shutdown
=================
*/
void UI_CleanupGhoul2(void);
void UI_FreeAllSpecies(void);
void UI_FreeAllCustomSabers(void);

char* defaultMenu = NULL;

static char* GetMenuBuffer(const char* filename)
{
	fileHandle_t f = 0;
	static char buf[MAX_MENUFILE];

	const int len = trap->FS_Open(filename, &f, FS_READ);
	if (!f)
	{
		trap->Print(S_COLOR_RED "menu file not found: %s, using default\n", filename);
		return defaultMenu;
	}
	if (len >= MAX_MENUFILE)
	{
		trap->Print(S_COLOR_RED "menu file too large: %s is %i, max allowed is %i\n", filename, len, MAX_MENUFILE);
		trap->FS_Close(f);
		return defaultMenu;
	}

	trap->FS_Read(buf, len, f);
	buf[len] = 0;
	trap->FS_Close(f);
	//COM_Compress(buf);
	return buf;
}

char sAll[15] = { 0 };
char sJediAcademy[30] = { 0 };

static const char* UI_FilterDescription(int value)
{
	if (value <= 0 || value > uiInfo.modCount)
	{
		return sAll;
	}

	return uiInfo.modList[value - 1].modDescr;
}

static const char* UI_FilterDir(int value)
{
	if (value <= 0 || value > uiInfo.modCount)
	{
		return "";
	}

	return uiInfo.modList[value - 1].modName;
}

static const char* handicapValues[] = {
	"None", "95", "90", "85", "80", "75", "70", "65", "60", "55", "50", "45", "40", "35", "30", "25", "20", "15", "10",
	"5",NULL
};

static void UI_DrawHandicap(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	const int h = Com_Clamp(5, 100, trap->Cvar_VariableValue("handicap"));
	const int i = 20 - h / 5;

	Text_Paint(rect->x, rect->y, scale, color, handicapValues[i], 0, 0, textStyle, i_menu_font);
}

static void UI_DrawClanName(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	Text_Paint(rect->x, rect->y, scale, color, UI_Cvar_VariableString("ui_teamName"), 0, 0, textStyle, i_menu_font);
}

static void UI_SetCapFragLimits(qboolean uiVars)
{
	const int cap = 5;
	const int frag = 10;

	if (uiVars)
	{
		trap->Cvar_Set("ui_captureLimit", va("%d", cap));
		trap->Cvar_Set("ui_fragLimit", va("%d", frag));
	}
	else
	{
		trap->Cvar_Set("capturelimit", va("%d", cap));
		trap->Cvar_Set("fraglimit", va("%d", frag));
	}
}

static const char* UI_GetGameTypeName(int gtEnum)
{
	switch (gtEnum)
	{
	case GT_FFA:
		return UI_GetStringEdString("MENUS", "FREE_FOR_ALL"); //"Free For All";
	case GT_HOLOCRON:
		return UI_GetStringEdString("MENUS", "HOLOCRON_FFA"); //"Holocron FFA";
	case GT_JEDIMASTER:
		return UI_GetStringEdString("SJE_MENUS", "JEDIMASTER"); //"Jedi Master";??
	case GT_SINGLE_PLAYER:
		return UI_GetStringEdString("SJE_MENUS", "COOP"); //"Team FFA";
	case GT_DUEL:
		return UI_GetStringEdString("MENUS", "DUEL"); //"Team FFA";
	case GT_POWERDUEL:
		return UI_GetStringEdString("MENUS", "POWERDUEL"); //"Team FFA";
	case GT_TEAM:
		return UI_GetStringEdString("MENUS", "TEAM_FFA"); //"Team FFA";
	case GT_SIEGE:
		return UI_GetStringEdString("MENUS", "SIEGE"); //"Siege";
	case GT_CTF:
		return UI_GetStringEdString("MENUS", "CAPTURE_THE_FLAG"); //"Capture the Flag";
	case GT_CTY:
		return UI_GetStringEdString("MENUS", "CAPTURE_THE_YSALIMARI"); //"Capture the Ysalamiri";
	default:;
	}
	return UI_GetStringEdString("MENUS", "SAGA"); //"Team FFA";
}

// ui_gameType assumes gametype 0 is -1 ALL and will not show
static void UI_DrawGameType(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	Text_Paint(rect->x, rect->y, scale, color, UI_GetGameTypeName(uiInfo.gameTypes[ui_gametype.integer].gtEnum), 0, 0,
		textStyle, i_menu_font);
}

static void UI_DrawNetGameType(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int gt = ui_netGametype.integer;

	// Clamp safely
	if (gt < 0 || gt >= uiInfo.numGameTypes)
	{
		gt = 0;
		trap->Cvar_Set("ui_netGametype", "0");
		trap->Cvar_Update(&ui_netGametype);
		trap->Cvar_Set("ui_actualNetGametype", "0");
		trap->Cvar_Update(&ui_actualNetGametype);
	}

	// SAFE: use clamped local variable
	Text_Paint(rect->x, rect->y, scale, color,
		UI_GetGameTypeName(uiInfo.gameTypes[gt].gtEnum),
		0, 0, textStyle, i_menu_font);
}

static void UI_DrawAutoSwitch(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	const int switchVal = trap->Cvar_VariableValue("cg_autoswitch");
	const char* switchString = "AUTOSWITCH1";

	switch (switchVal)
	{
	case 2:
		switchString = "AUTOSWITCH2";
		break;
	case 3:
		switchString = "AUTOSWITCH3";
		break;
	case 0:
		switchString = "AUTOSWITCH0";
		break;
	default:
		break;
	}

	const char* stripString = UI_GetStringEdString("MP_INGAME", (char*)switchString);

	if (stripString)
	{
		Text_Paint(rect->x, rect->y, scale, color, stripString, 0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawJoinGameType(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int gt = ui_joinGametype.integer;

	// Clamp safely
	if (gt < 0 || gt >= uiInfo.numJoinGameTypes)
	{
		gt = 0;
		trap->Cvar_Set("ui_joinGametype", "0");
		trap->Cvar_Update(&ui_joinGametype);
	}

	// SAFE: use clamped local variable
	Text_Paint(rect->x, rect->y, scale, color,
		UI_GetGameTypeName(uiInfo.joinGameTypes[gt].gtEnum),
		0, 0, textStyle, i_menu_font);
}

static int UI_TeamIndexFromName(const char* name)
{
	if (name && *name)
	{
		for (int i = 0; i < uiInfo.teamCount; i++)
		{
			if (Q_stricmp(name, uiInfo.teamList[i].teamName) == 0)
			{
				return i;
			}
		}
	}

	return 0;
}

static void UI_DrawClanLogo(rectDef_t* rect, float scale, vec4_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (i >= 0 && i < uiInfo.teamCount)
	{
		trap->R_SetColor(color);

		if (uiInfo.teamList[i].teamIcon == -1)
		{
			uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
			uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(
				va("%s_metal", uiInfo.teamList[i].imageName));
			uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
		}

		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon);
		trap->R_SetColor(NULL);
	}
}

static void UI_DrawClanCinematic(rectDef_t* rect, float scale, vec4_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (i >= 0 && i < uiInfo.teamCount)
	{
		if (uiInfo.teamList[i].cinematic >= -2)
		{
			if (uiInfo.teamList[i].cinematic == -1)
			{
				uiInfo.teamList[i].cinematic = trap->CIN_PlayCinematic(va("%s.roq", uiInfo.teamList[i].imageName), 0, 0,
					0, 0, CIN_loop | CIN_silent);
			}
			if (uiInfo.teamList[i].cinematic >= 0)
			{
				trap->CIN_RunCinematic(uiInfo.teamList[i].cinematic);
				trap->CIN_SetExtents(uiInfo.teamList[i].cinematic, rect->x, rect->y, rect->w, rect->h);
				trap->CIN_DrawCinematic(uiInfo.teamList[i].cinematic);
			}
			else
			{
				trap->R_SetColor(color);
				UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Metal);
				trap->R_SetColor(NULL);
				uiInfo.teamList[i].cinematic = -2;
			}
		}
		else
		{
			trap->R_SetColor(color);
			UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon);
			trap->R_SetColor(NULL);
		}
	}
}

static void UI_DrawPreviewCinematic(rectDef_t* rect, float scale, vec4_t color)
{
	if (uiInfo.previewMovie > -2)
	{
		uiInfo.previewMovie = trap->CIN_PlayCinematic(va("%s.roq", uiInfo.movieList[uiInfo.movieIndex]), 0, 0, 0, 0,
			CIN_loop | CIN_silent);
		if (uiInfo.previewMovie >= 0)
		{
			trap->CIN_RunCinematic(uiInfo.previewMovie);
			trap->CIN_SetExtents(uiInfo.previewMovie, rect->x, rect->y, rect->w, rect->h);
			trap->CIN_DrawCinematic(uiInfo.previewMovie);
		}
		else
		{
			uiInfo.previewMovie = -2;
		}
	}
}

static void UI_DrawSkill(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int i = trap->Cvar_VariableValue("g_spSkill");
	if (i < 1 || i > numSkillLevels)
	{
		i = 1;
	}
	Text_Paint(rect->x, rect->y, scale, color, (char*)UI_GetStringEdString("MP_INGAME", (char*)skillLevels[i - 1]), 0,
		0, textStyle, i_menu_font);
}

static void UI_DrawGenericNum(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int type, int i_menu_font)
{
	char s[256] = { 0 };

	int i = val;
	if (i < min || i > max)
	{
		i = min;
	}

	Com_sprintf(s, sizeof s, "%i\0", val);
	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawForceMastery(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int i_menu_font)
{
	int i = val;
	if (i < min)
	{
		i = min;
	}
	if (i > max)
	{
		i = max;
	}

	const char* s = (char*)UI_GetStringEdString("MP_INGAME", forceMasteryLevels[i]);
	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawSkinColor(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int i_menu_font)
{
	char s[256] = { 0 };

	switch (val)
	{
	case TEAM_RED:
		trap->SE_GetStringTextString("MENUS_TEAM_RED", s, sizeof s);
		//		Com_sprintf(s, sizeof(s), "Red\0");
		break;
	case TEAM_BLUE:
		trap->SE_GetStringTextString("MENUS_TEAM_BLUE", s, sizeof s);
		//		Com_sprintf(s, sizeof(s), "Blue\0");
		break;
	default:
		trap->SE_GetStringTextString("MENUS_DEFAULT", s, sizeof s);
		//		Com_sprintf(s, sizeof(s), "Default\0");
		break;
	}

	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawForceSide(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int i_menu_font)
{
	char s[256] = { 0 };
	menuDef_t* menu = NULL;

	char info[MAX_INFO_VALUE] = { 0 };

	info[0] = '\0';
	trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

	if (atoi(Info_ValueForKey(info, "g_forceBasedTeams")))
	{
		switch ((int)trap->Cvar_VariableValue("ui_myteam"))
		{
		case TEAM_RED:
			uiForceSide = FORCE_DARKSIDE;
			color[0] = 0.2f;
			color[1] = 0.2f;
			color[2] = 0.2f;
			break;
		case TEAM_BLUE:
			uiForceSide = FORCE_LIGHTSIDE;
			color[0] = 0.2f;
			color[1] = 0.2f;
			color[2] = 0.2f;
			break;
		default:
			break;
		}
	}

	if (val == FORCE_LIGHTSIDE)
	{
		trap->SE_GetStringTextString("MENUS_FORCEDESC_LIGHT", s, sizeof s);
		menu = Menus_FindByName("forcealloc");
		if (menu)
		{
			Menu_ShowItemByName(menu, "lightpowers", qtrue);
			Menu_ShowItemByName(menu, "darkpowers", qfalse);
			Menu_ShowItemByName(menu, "darkpowers_team", qfalse);

			Menu_ShowItemByName(menu, "lightpowers_team", qtrue); //(ui_gameType.integer >= GT_TEAM));
		}
		menu = Menus_FindByName("ingame_playerforce");
		if (menu)
		{
			Menu_ShowItemByName(menu, "lightpowers", qtrue);
			Menu_ShowItemByName(menu, "darkpowers", qfalse);
			Menu_ShowItemByName(menu, "darkpowers_team", qfalse);

			Menu_ShowItemByName(menu, "lightpowers_team", qtrue); //(ui_gameType.integer >= GT_TEAM));
		}
	}
	else
	{
		trap->SE_GetStringTextString("MENUS_FORCEDESC_DARK", s, sizeof s);
		menu = Menus_FindByName("forcealloc");
		if (menu)
		{
			Menu_ShowItemByName(menu, "lightpowers", qfalse);
			Menu_ShowItemByName(menu, "lightpowers_team", qfalse);
			Menu_ShowItemByName(menu, "darkpowers", qtrue);

			Menu_ShowItemByName(menu, "darkpowers_team", qtrue); //(ui_gameType.integer >= GT_TEAM));
		}
		menu = Menus_FindByName("ingame_playerforce");
		if (menu)
		{
			Menu_ShowItemByName(menu, "lightpowers", qfalse);
			Menu_ShowItemByName(menu, "lightpowers_team", qfalse);
			Menu_ShowItemByName(menu, "darkpowers", qtrue);

			Menu_ShowItemByName(menu, "darkpowers_team", qtrue); //(ui_gameType.integer >= GT_TEAM));
		}
	}

	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static qboolean UI_HasSetSaberOnly(const char* info, const int gametype)
{
	int i = 0;
	int wDisable = 0;

	if (gametype == GT_JEDIMASTER)
	{
		//set to 0
		return qfalse;
	}

	if (gametype == GT_DUEL || gametype == GT_POWERDUEL)
	{
		wDisable = atoi(Info_ValueForKey(info, "g_duelWeaponDisable"));
	}
	else
	{
		wDisable = atoi(Info_ValueForKey(info, "g_weaponDisable"));
	}

	while (i < WP_NUM_WEAPONS)
	{
		if (!(WP_MASK_HAS(wDisable, i)) &&
			i != WP_SABER && i != WP_NONE)
		{
			return qfalse;
		}

		i++;
	}

	return qtrue;
}

static qboolean UI_AllForceDisabled(int force)
{
	if (force)
	{
		for (int i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (!(force & 1 << i))
			{
				return qfalse;
			}
		}

		return qtrue;
	}

	return qfalse;
}

qboolean UI_TrueJediEnabled(void)
{
	char info[MAX_INFO_STRING] = { 0 };
	int trueJedi = 0;

	trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

	//already have serverinfo at this point for stuff below. Don't bother trying to use ui_forcePowerDisable.
	//if (ui_forcePowerDisable.integer)
	//if (atoi(Info_ValueForKey(info, "g_forcePowerDisable")))
	const int disabledForce = atoi(Info_ValueForKey(info, "g_forcePowerDisable"));
	const qboolean allForceDisabled = UI_AllForceDisabled(disabledForce);
	const int gametype = atoi(Info_ValueForKey(info, "g_gametype"));
	const qboolean saberOnly = UI_HasSetSaberOnly(info, gametype);

	if (gametype == GT_HOLOCRON
		|| gametype == GT_JEDIMASTER
		|| saberOnly
		|| allForceDisabled)
	{
		trueJedi = 0;
	}
	else
	{
		trueJedi = atoi(Info_ValueForKey(info, "g_jediVmerc"));
	}
	return trueJedi != 0;
}

static void UI_DrawJediNonJedi(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int i_menu_font)
{
	char s[256] = { 0 };
	//menuDef_t *menu;

	char info[MAX_INFO_VALUE] = { 0 };

	int i = val;
	if (i < min || i > max)
	{
		i = min;
	}

	info[0] = '\0';
	trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

	if (!UI_TrueJediEnabled())
	{
		//true jedi mode is not on, do not draw this button type
		return;
	}

	if (val == FORCE_NONJEDI)
		trap->SE_GetStringTextString("MENUS_NO", s, sizeof s);
	else
		trap->SE_GetStringTextString("MENUS_YES", s, sizeof s);

	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawTeamName(rectDef_t* rect, float scale, vec4_t color, qboolean blue, int textStyle, int i_menu_font)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString(blue ? "ui_blueTeam" : "ui_redTeam"));
	if (i >= 0 && i < uiInfo.teamCount)
	{
		Text_Paint(rect->x, rect->y, scale, color, va("%s: %s", blue ? "Blue" : "Red", uiInfo.teamList[i].teamName),
			0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawTeamMember(rectDef_t* rect, float scale, vec4_t color, qboolean blue, int num, int textStyle,
	int i_menu_font)
{
	// 0 - None
	// 1 - Human
	// 2..NumCharacters - Bot
	int value = trap->Cvar_VariableValue(va(blue ? "ui_blueteam%i" : "ui_redteam%i", num));
	const char* text = NULL;
	const int maxcl = trap->Cvar_VariableValue("sv_maxClients");
	vec4_t finalColor = { 0 };
	int numval = num;

	numval *= 2;

	if (blue)
	{
		numval -= 1;
	}

	finalColor[0] = color[0];
	finalColor[1] = color[1];
	finalColor[2] = color[2];
	finalColor[3] = color[3];

	if (numval > maxcl)
	{
		finalColor[0] *= 0.5;
		finalColor[1] *= 0.5;
		finalColor[2] *= 0.5;

		value = -1;
	}

	if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SIEGE)
	{
		if (value > 1)
		{
			value = 1;
		}
	}

	if (value <= 1)
	{
		if (value == -1)
		{
			//text = "Closed";
			text = UI_GetStringEdString("MENUS", "CLOSED");
		}
		else
		{
			//text = "Human";
			text = UI_GetStringEdString("MENUS", "HUMAN");
		}
	}
	else
	{
		value -= 2;
		if (value >= UI_GetNumBots())
		{
			value = 1;
		}
		text = UI_GetBotNameByNumber(value);
	}

	Text_Paint(rect->x, rect->y, scale, finalColor, text, 0, 0, textStyle, i_menu_font);
}

int SCREENSHOT_TOTAL = -1;
int SCREENSHOT_CHOICE = 0;
int SCREENSHOT_NEXT_UPDATE_TIME = 0;
static char* UI_GetCurrentLevelshot(void);

static void UI_DrawMapPreview(rectDef_t* rect, float scale, vec4_t color, qboolean net)
{
	int map = net ? ui_currentNetMap.integer : ui_currentMap.integer;
	if (map < 0 || map > uiInfo.mapCount)
	{
		if (net)
		{
			trap->Cvar_Set("ui_currentNetMap", "0");
			trap->Cvar_Update(&ui_currentNetMap);
		}
		else
		{
			trap->Cvar_Set("ui_currentMap", "0");
			trap->Cvar_Update(&ui_currentMap);
		}
		map = 0;
	}

	if (uiInfo.mapList[map].levelShot == -1)
	{
		uiInfo.mapList[map].levelShot = trap->R_RegisterShaderNoMip(uiInfo.mapList[map].imageName);
	}

	if (uiInfo.mapList[map].levelShot > 0)
	{
		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.mapList[map].levelShot);
	}
	else
	{
		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, trap->R_RegisterShaderNoMip(UI_GetCurrentLevelshot()));
	}
}

static void UI_DrawMapCinematic(rectDef_t* rect, float scale, vec4_t color, qboolean net)
{
	int map = net ? ui_currentNetMap.integer : ui_currentMap.integer;
	if (map < 0 || map > uiInfo.mapCount)
	{
		if (net)
		{
			trap->Cvar_Set("ui_currentNetMap", "0");
			trap->Cvar_Update(&ui_currentNetMap);
		}
		else
		{
			trap->Cvar_Set("ui_currentMap", "0");
			trap->Cvar_Update(&ui_currentMap);
		}
		map = 0;
	}

	if (uiInfo.mapList[map].cinematic >= -1)
	{
		if (uiInfo.mapList[map].cinematic == -1)
		{
			uiInfo.mapList[map].cinematic = trap->CIN_PlayCinematic(va("%s.roq", uiInfo.mapList[map].mapLoadName), 0, 0,
				0, 0, CIN_loop | CIN_silent);
		}
		if (uiInfo.mapList[map].cinematic >= 0)
		{
			trap->CIN_RunCinematic(uiInfo.mapList[map].cinematic);
			trap->CIN_SetExtents(uiInfo.mapList[map].cinematic, rect->x, rect->y, rect->w, rect->h);
			trap->CIN_DrawCinematic(uiInfo.mapList[map].cinematic);
		}
		else
		{
			uiInfo.mapList[map].cinematic = -2;
		}
	}
	else
	{
		UI_DrawMapPreview(rect, scale, color, net);
	}
}

static void UI_SetForceDisabled(int force)
{
	int i = 0;

	if (force != 0)
	{
		while (i < NUM_FORCE_POWERS)
		{
			if ((force & (1 << i)) != 0)
			{
				// Mark this power as disabled
				uiForcePowersDisabled[i] = qtrue;

				// ------------------------------------------------------------
				// No free powers at all — including FP_LEVITATION.
				// Only Saber Offense/Defense keep Raven's special-case behaviour.
				// ------------------------------------------------------------
				if (i == FP_SABER_OFFENSE)
				{
					uiForcePowersRank[i] = 3;   // Raven behaviour preserved
				}
				else if (i == FP_SABER_DEFENSE)
				{
					uiForcePowersRank[i] = 3;   // Raven behaviour preserved
				}
				else
				{
					uiForcePowersRank[i] = 0;   // Everything else becomes 0
				}
			}
			else
			{
				// Power is not disabled
				uiForcePowersDisabled[i] = qfalse;
			}

			i++;
		}
	}
	else
	{
		// No powers disabled — clear all flags
		i = 0;
		while (i < NUM_FORCE_POWERS)
		{
			uiForcePowersDisabled[i] = qfalse;
			i++;
		}
	}
}

// The game type on create server has changed - make the HUMAN/BOTS fields active
static void UpdateBotButtons(void)
{
	menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return;
	}

	if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SIEGE
		|| uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SINGLE_PLAYER && !trap->Cvar_VariableValue("g_missionBots"))
	{
		// (Missions with g_missionBots 0: humans only - 2026-11-25)
		Menu_ShowItemByName(menu, "humanbotfield", qfalse);
		Menu_ShowItemByName(menu, "humanbotnonfield", qtrue);
	}
	else
	{
		Menu_ShowItemByName(menu, "humanbotfield", qtrue);
		Menu_ShowItemByName(menu, "humanbotnonfield", qfalse);
	}
}

static void UpdateForceStatus()
{
	menuDef_t* menu = Menus_FindByName("ingame_player");
	if (menu)
	{
		char info[MAX_INFO_STRING] = { 0 };

		trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

		//already have serverinfo at this point for stuff below. Don't bother trying to use ui_forcePowerDisable.
		//if (ui_forcePowerDisable.integer)
		//if (atoi(Info_ValueForKey(info, "g_forcePowerDisable")))
		const int disabledForce = atoi(Info_ValueForKey(info, "g_forcePowerDisable"));
		const qboolean allForceDisabled = UI_AllForceDisabled(disabledForce);
		const qboolean trueJedi = UI_TrueJediEnabled();

		if (!trueJedi || allForceDisabled)
		{
			Menu_ShowItemByName(menu, "jedinonjedi", qfalse);
		}
		else
		{
			Menu_ShowItemByName(menu, "jedinonjedi", qtrue);
		}
		if (allForceDisabled == qtrue || trueJedi && uiJediNonJedi == FORCE_NONJEDI)
		{
			// No force stuff
			Menu_ShowItemByName(menu, "noforce", qtrue);
			Menu_ShowItemByName(menu, "yesforce", qfalse);
			// We don't want the saber explanation to say "configure saber attack 1" since we can't.
			Menu_ShowItemByName(menu, "sabernoneconfigme", qfalse);
		}
		else
		{
			UI_SetForceDisabled(disabledForce);
			Menu_ShowItemByName(menu, "noforce", qfalse);
			Menu_ShowItemByName(menu, "yesforce", qtrue);
		}

		//Moved this to happen after it's done with force power disabling stuff
		if (uiForcePowersRank[FP_SABER_OFFENSE] > 0 || ui_freeSaber.integer)
		{
			// Show lightsaber stuff.
			Menu_ShowItemByName(menu, "nosaber", qfalse);
			Menu_ShowItemByName(menu, "yessaber", qtrue);
		}
		else
		{
			Menu_ShowItemByName(menu, "nosaber", qtrue);
			Menu_ShowItemByName(menu, "yessaber", qfalse);
		}

		// The leftmost button should be "apply" unless you are in spectator, where you can join any team.
		if ((int)trap->Cvar_VariableValue("ui_myteam") != TEAM_SPECTATOR)
		{
			Menu_ShowItemByName(menu, "playerapply", qtrue);
			Menu_ShowItemByName(menu, "playerforcejoin", qfalse);
			Menu_ShowItemByName(menu, "playerforcered", qtrue);
			Menu_ShowItemByName(menu, "playerforceblue", qtrue);
			Menu_ShowItemByName(menu, "playerforcespectate", qtrue);
		}
		else
		{
			// Set or reset buttons based on choices
			if (atoi(Info_ValueForKey(info, "g_gametype")) >= GT_TEAM)
			{
				// This is a team-based game.
				Menu_ShowItemByName(menu, "playerforcespectate", qtrue);

				// This is disabled, always show both sides from spectator.
				Menu_ShowItemByName(menu, "playerforcered", qtrue);
				Menu_ShowItemByName(menu, "playerforceblue", qtrue);
			}
			else
			{
				Menu_ShowItemByName(menu, "playerforcered", qfalse);
				Menu_ShowItemByName(menu, "playerforceblue", qfalse);
			}

			Menu_ShowItemByName(menu, "playerapply", qfalse);
			Menu_ShowItemByName(menu, "playerforcejoin", qtrue);
			Menu_ShowItemByName(menu, "playerforcespectate", qtrue);
		}
	}

	if (!UI_TrueJediEnabled())
	{
		// Take the current team and force a skin color based on it.
		char info[MAX_INFO_STRING] = { 0 };

		trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

		const int gametype = atoi(Info_ValueForKey(info, "g_gametype"));

		if (gametype == GT_SINGLE_PLAYER)
		{
			//even thou players are on a team for CoOp, they act like they're not
			uiSkinColor = uiHoldSkinColor;
		}
		else
		{
			switch ((int)trap->Cvar_VariableValue("ui_myteam"))
			{
			case TEAM_RED:
				uiSkinColor = TEAM_RED;
				break;
			case TEAM_BLUE:
				uiSkinColor = TEAM_BLUE;
				break;
			default:
				if (gametype >= GT_TEAM)
				{
					uiSkinColor = TEAM_FREE;
				}
				else // A bit of a hack so non-team games will remember which skin set you chose in the player menu
				{
					uiSkinColor = uiHoldSkinColor;
				}
				break;
			}
		}
	}
}

static void UI_DrawNetSource(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (ui_netSource.integer < 0 || ui_netSource.integer >= numNetSources)
	{
		trap->Cvar_Set("ui_netSource", "0");
		trap->Cvar_Update(&ui_netSource);
	}

	trap->SE_GetStringTextString("MENUS_SOURCE", holdSPString, sizeof holdSPString);
	Text_Paint(rect->x, rect->y, scale, color, va("%s %s", holdSPString,
		GetNetSourceString(ui_netSource.integer)), 0, 0, textStyle,
		i_menu_font);
}

static void UI_DrawNetMapPreview(rectDef_t* rect, float scale, vec4_t color)
{
	if (uiInfo.serverStatus.currentServerPreview > 0)
	{
		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.serverStatus.currentServerPreview);
	}
	else
	{
		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, trap->R_RegisterShaderNoMip(UI_GetCurrentLevelshot()));
	}
}

static void UI_DrawNetMapCinematic(rectDef_t* rect, float scale, vec4_t color)
{
	if (ui_currentNetMap.integer < 0 || ui_currentNetMap.integer > uiInfo.mapCount)
	{
		trap->Cvar_Set("ui_currentNetMap", "0");
		trap->Cvar_Update(&ui_currentNetMap);
	}

	if (uiInfo.serverStatus.currentServerCinematic >= 0)
	{
		trap->CIN_RunCinematic(uiInfo.serverStatus.currentServerCinematic);
		trap->CIN_SetExtents(uiInfo.serverStatus.currentServerCinematic, rect->x, rect->y, rect->w, rect->h);
		trap->CIN_DrawCinematic(uiInfo.serverStatus.currentServerCinematic);
	}
	else
	{
		UI_DrawNetMapPreview(rect, scale, color);
	}
}

static void UI_DrawNetFilter(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	// Load the localized "Game:" label
	trap->SE_GetStringTextString("MENUS_GAME", holdSPString, sizeof holdSPString);

	//Only show SerenityJediEngine2027 as the filter option, since that's the only one that works for MP
	const char* fixedGameName = "SerenityJediEngine2027"; //SERVER FILTER

	Text_Paint(
		rect->x,
		rect->y,
		scale,
		color,
		va("%s %s", holdSPString, fixedGameName),
		0,
		0,
		textStyle,
		i_menu_font
	);
}

static void UI_DrawTier(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int i = trap->Cvar_VariableValue("ui_currentTier");
	if (i < 0 || i >= uiInfo.tierCount)
	{
		i = 0;
	}
	Text_Paint(rect->x, rect->y, scale, color, va("Tier: %s", uiInfo.tierList[i].tierName), 0, 0, textStyle, i_menu_font);
}

static void UI_DrawTierMap(rectDef_t* rect, int index)
{
	int i = trap->Cvar_VariableValue("ui_currentTier");
	if (i < 0 || i >= uiInfo.tierCount)
	{
		i = 0;
	}

	if (uiInfo.tierList[i].mapHandles[index] == -1)
	{
		uiInfo.tierList[i].mapHandles[index] = trap->R_RegisterShaderNoMip(
			va("levelshots/%s", uiInfo.tierList[i].maps[index]));
	}

	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.tierList[i].mapHandles[index]);
}

static const char* UI_EnglishMapName(const char* map)
{
	for (int i = 0; i < uiInfo.mapCount; i++)
	{
		if (Q_stricmp(map, uiInfo.mapList[i].mapLoadName) == 0)
		{
			return uiInfo.mapList[i].mapName;
		}
	}
	return "";
}

static void UI_DrawTierMapName(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int i = trap->Cvar_VariableValue("ui_currentTier");
	if (i < 0 || i >= uiInfo.tierCount)
	{
		i = 0;
	}
	int j = trap->Cvar_VariableValue("ui_currentMap");
	if (j < 0 || j >= MAPS_PER_TIER)
	{
		j = 0;
	}

	Text_Paint(rect->x, rect->y, scale, color, UI_EnglishMapName(uiInfo.tierList[i].maps[j]), 0, 0, textStyle,
		i_menu_font);
}

static void UI_DrawTierGameType(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int i = trap->Cvar_VariableValue("ui_currentTier");
	if (i < 0 || i >= uiInfo.tierCount)
	{
		i = 0;
	}
	int j = trap->Cvar_VariableValue("ui_currentMap");
	if (j < 0 || j >= MAPS_PER_TIER)
	{
		j = 0;
	}

	Text_Paint(rect->x, rect->y, scale, color, uiInfo.gameTypes[uiInfo.tierList[i].gameTypes[j]].gameType, 0, 0,
		textStyle, i_menu_font);
}

static const char* UI_AIFromName(const char* name)
{
	for (int j = 0; j < uiInfo.aliasCount; j++)
	{
		if (Q_stricmp(uiInfo.aliasList[j].name, name) == 0)
		{
			return uiInfo.aliasList[j].ai;
		}
	}
	return "Kyle";
}

/*
static qboolean updateOpponentModel = qtrue;
static void UI_DrawOpponent(rectDef_t *rect) {
  static playerInfo_t info2;
  char model[MAX_QPATH];
  char headmodel[MAX_QPATH];
  char team[256];
	vec3_t	viewangles;
	vec3_t	moveangles;

	if (updateOpponentModel) {
		strcpy(model, UI_Cvar_VariableString("ui_opponentModel"));
	  strcpy(headmodel, UI_Cvar_VariableString("ui_opponentModel"));
		team[0] = '\0';

	memset( &info2, 0, sizeof(playerInfo_t) );
	viewangles[YAW]   = 180 - 10;
	viewangles[PITCH] = 0;
	viewangles[ROLL]  = 0;
	VectorClear( moveangles );
	UI_PlayerInfo_SetModel( &info2, model, headmodel, "");
	UI_PlayerInfo_SetInfo( &info2, TORSO_WEAPONREADY3, TORSO_WEAPONREADY3, viewangles, vec3_origin, WP_BRYAR_PISTOL, qfalse );
		UI_RegisterClientModelname( &info2, model, headmodel, team);
	updateOpponentModel = qfalse;
  }

  UI_DrawPlayer( rect->x, rect->y, rect->w, rect->h, &info2, uiInfo.uiDC.realTime / 2);
}
*/
static void UI_NextOpponent()
{
	int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	const int j = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	i++;
	if (i >= uiInfo.teamCount)
	{
		i = 0;
	}
	if (i == j)
	{
		i++;
		if (i >= uiInfo.teamCount)
		{
			i = 0;
		}
	}
	trap->Cvar_Set("ui_opponentName", uiInfo.teamList[i].teamName);
}

static void UI_PriorOpponent()
{
	int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	const int j = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	i--;
	if (i < 0)
	{
		i = uiInfo.teamCount - 1;
	}
	if (i == j)
	{
		i--;
		if (i < 0)
		{
			i = uiInfo.teamCount - 1;
		}
	}
	trap->Cvar_Set("ui_opponentName", uiInfo.teamList[i].teamName);
}

static void UI_DrawPlayerLogo(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon);
	trap->R_SetColor(NULL);
}

static void UI_DrawPlayerLogoMetal(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Metal);
	trap->R_SetColor(NULL);
}

static void UI_DrawPlayerLogoName(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Name);
	trap->R_SetColor(NULL);
}

static void UI_DrawOpponentLogo(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon);
	trap->R_SetColor(NULL);
}

static void UI_DrawOpponentLogoMetal(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Metal);
	trap->R_SetColor(NULL);
}

static void UI_DrawOpponentLogoName(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Name);
	trap->R_SetColor(NULL);
}

static void UI_DrawAllMapsSelection(rectDef_t* rect, float scale, vec4_t color, int textStyle, qboolean net,
	int i_menu_font)
{
	const int map = net ? ui_currentNetMap.integer : ui_currentMap.integer;
	if (map >= 0 && map < uiInfo.mapCount)
	{
		Text_Paint(rect->x, rect->y, scale, color, uiInfo.mapList[map].mapName, 0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawOpponentName(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	Text_Paint(rect->x, rect->y, scale, color, UI_Cvar_VariableString("ui_opponentName"), 0, 0, textStyle, i_menu_font);
}
int Text_Width(const char* text, float scale, int i_menu_font);

static int UI_OwnerDrawWidth(int ownerDraw, float scale)
{
	int i = 0;
	int h = 0;
	int value = 0;
	int findex = 0;
	int iUse = 0;
	const char* text = NULL;
	const char* s = NULL;

	switch (ownerDraw)
	{
	case UI_HANDICAP:
		h = Com_Clamp(5, 100, trap->Cvar_VariableValue("handicap"));
		i = 20 - h / 5;
		s = handicapValues[i];
		break;
	case UI_SKIN_COLOR:
		switch (uiSkinColor)
		{
		case TEAM_RED:
			//			s = "Red";
			s = (char*)UI_GetStringEdString("MENUS", "TEAM_RED");
			break;
		case TEAM_BLUE:
			//			s = "Blue";
			s = (char*)UI_GetStringEdString("MENUS", "TEAM_BLUE");
			break;
		default:
			//			s = "Default";
			s = (char*)UI_GetStringEdString("MENUS", "DEFAULT");
			break;
		}
		break;
	case UI_FORCE_SIDE:
		i = uiForceSide;
		if (i < 1 || i > 2)
		{
			i = 1;
		}

		if (i == FORCE_LIGHTSIDE)
		{
			//			s = "Light";
			s = (char*)UI_GetStringEdString("MENUS", "FORCEDESC_LIGHT");
		}
		else
		{
			//			s = "Dark";
			s = (char*)UI_GetStringEdString("MENUS", "FORCEDESC_DARK");
		}
		break;
	case UI_JEDI_NONJEDI:
		i = uiJediNonJedi;
		if (i < 0 || i > 1)
		{
			i = 0;
		}

		if (i == FORCE_NONJEDI)
		{
			//			s = "Non-Jedi";
			s = (char*)UI_GetStringEdString("MENUS", "NO");
		}
		else
		{
			//			s = "Jedi";
			s = (char*)UI_GetStringEdString("MENUS", "YES");
		}
		break;
	case UI_FORCE_RANK:
		i = uiForceRank;
		if (i < 1 || i > MAX_FORCE_RANK)
		{
			i = 1;
		}

		s = (char*)UI_GetStringEdString("MP_INGAME", forceMasteryLevels[i]);
		break;
	case UI_FORCE_RANK_HEAL:
	case UI_FORCE_RANK_LEVITATION:
	case UI_FORCE_RANK_SPEED:
	case UI_FORCE_RANK_PUSH:
	case UI_FORCE_RANK_PULL:
	case UI_FORCE_RANK_TELEPATHY:
	case UI_FORCE_RANK_GRIP:
	case UI_FORCE_RANK_LIGHTNING:
	case UI_FORCE_RANK_RAGE:
	case UI_FORCE_RANK_PROTECT:
	case UI_FORCE_RANK_ABSORB:
	case UI_FORCE_RANK_TEAM_HEAL:
	case UI_FORCE_RANK_TEAM_FORCE:
	case UI_FORCE_RANK_DRAIN:
	case UI_FORCE_RANK_SEE:
	case UI_FORCE_RANK_SABERATTACK:
	case UI_FORCE_RANK_SABERDEFEND:
	case UI_FORCE_RANK_SABERTHROW:
	case UI_FORCE_RANK_STASIS:
	case UI_FORCE_RANK_DESTRUCTION:
	case UI_FORCE_RANK_GRASP:
	case UI_FORCE_RANK_REPULSE:
	case UI_FORCE_RANK_LIGHTNING_STRIKE:
	case UI_FORCE_RANK_FEAR:
	case UI_FORCE_RANK_DEADLYSIGHT:
	case UI_FORCE_RANK_BLAST:
	case UI_FORCE_RANK_INSANITY:
	case UI_FORCE_RANK_BLINDING:
	case UI_FORCE_RANK_DARK_STASIS:
	case UI_FORCE_RANK_PROJECTION:
		findex = UI_FORCE_RANK_INDEX(ownerDraw);
		//this will give us the index as long as UI_FORCE_RANK is always one below the first force rank index
		i = uiForcePowersRank[findex];

		if (i < 0 || i > NUM_FORCE_POWER_LEVELS - 1)
		{
			i = 0;
		}

		s = va("%i", uiForcePowersRank[findex]);
		break;
	case UI_CLANNAME:
		s = UI_Cvar_VariableString("ui_teamName");
		break;
	case UI_GAMETYPE:
		s = uiInfo.gameTypes[ui_gametype.integer].gameType;
		break;
	case UI_SKILL:
		i = trap->Cvar_VariableValue("g_spSkill");
		if (i < 1 || i > numSkillLevels)
		{
			i = 1;
		}
		s = (char*)UI_GetStringEdString("MP_INGAME", (char*)skillLevels[i - 1]);
		break;
	case UI_BLUETEAMNAME:
		i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_blueTeam"));
		if (i >= 0 && i < uiInfo.teamCount)
		{
			s = va("%s: %s", (char*)UI_GetStringEdString("MENUS", "TEAM_BLUE"), uiInfo.teamList[i].teamName);
		}
		break;
	case UI_REDTEAMNAME:
		i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_redTeam"));
		if (i >= 0 && i < uiInfo.teamCount)
		{
			s = va("%s: %s", (char*)UI_GetStringEdString("MENUS", "TEAM_RED"), uiInfo.teamList[i].teamName);
		}
		break;
	case UI_BLUETEAM1:
	case UI_BLUETEAM2:
	case UI_BLUETEAM3:
	case UI_BLUETEAM4:
	case UI_BLUETEAM5:
	case UI_BLUETEAM6:
	case UI_BLUETEAM7:
	case UI_BLUETEAM8:
		if (ownerDraw <= UI_BLUETEAM5)
		{
			iUse = ownerDraw - UI_BLUETEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 274; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}

		value = trap->Cvar_VariableValue(va("ui_blueteam%i", iUse));
		if (value <= 1)
		{
			text = "Human";
		}
		else
		{
			value -= 2;
			if (value >= uiInfo.aliasCount)
			{
				value = 1;
			}
			text = uiInfo.aliasList[value].name;
		}
		s = va("%i. %s", iUse, text);
		break;
	case UI_REDTEAM1:
	case UI_REDTEAM2:
	case UI_REDTEAM3:
	case UI_REDTEAM4:
	case UI_REDTEAM5:
	case UI_REDTEAM6:
	case UI_REDTEAM7:
	case UI_REDTEAM8:
		if (ownerDraw <= UI_REDTEAM5)
		{
			iUse = ownerDraw - UI_REDTEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 277; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}

		value = trap->Cvar_VariableValue(va("ui_redteam%i", iUse));
		if (value <= 1)
		{
			text = "Human";
		}
		else
		{
			value -= 2;
			if (value >= uiInfo.aliasCount)
			{
				value = 1;
			}
			text = uiInfo.aliasList[value].name;
		}
		s = va("%i. %s", iUse, text);
		break;
	case UI_NETSOURCE:
		if (ui_netSource.integer < 0 || ui_netSource.integer >= numNetSources)
		{
			trap->Cvar_Set("ui_netSource", "0");
			trap->Cvar_Update(&ui_netSource);
		}
		trap->SE_GetStringTextString("MENUS_SOURCE", holdSPString, sizeof holdSPString);
		s = va("%s %s", holdSPString, GetNetSourceString(ui_netSource.integer));
		break;
	case UI_NETFILTER:
		trap->SE_GetStringTextString("MENUS_GAME", holdSPString, sizeof holdSPString);

		//Only show SerenityJediEngine2027 as the filter option, since that's the only one that works for MP
		s = va("%s %s", holdSPString, "SerenityJediEngine2027"); //SERVER FILTER
		break;
	case UI_TIER:
		break;
	case UI_TIER_MAPNAME:
		break;
	case UI_TIER_GAMETYPE:
		break;
	case UI_ALLMAPS_SELECTION:
		break;
	case UI_OPPONENT_NAME:
		break;
	case UI_KEYBINDSTATUS:
		if (Display_KeyBindPending())
		{
			s = UI_GetStringEdString("MP_INGAME", "WAITING_FOR_NEW_KEY");
		}
		else
		{
			//	s = "Press ENTER or CLICK to change, Press BACKSPACE to clear";
		}
		break;
	case UI_SERVERREFRESHDATE:
		s = UI_Cvar_VariableString(va("ui_lastServerRefresh_%i", ui_netSource.integer));
		break;
	default:
		break;
	}

	if (s)
	{
		return Text_Width(s, scale, 0);
	}
	return 0;
}

static void UI_DrawBotName(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int value = uiInfo.botIndex;
	if (value >= UI_GetNumBots())
	{
		value = 0;
	}
	const char* text = UI_GetBotNameByNumber(value);
	Text_Paint(rect->x, rect->y, scale, color, text, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawBotSkill(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (uiInfo.skillIndex >= 0 && uiInfo.skillIndex < numSkillLevels)
	{
		Text_Paint(rect->x, rect->y, scale, color,
			(char*)UI_GetStringEdString("MP_INGAME", (char*)skillLevels[uiInfo.skillIndex]), 0, 0, textStyle,
			i_menu_font);
	}
}

static void UI_DrawRedBlue(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (trap->Cvar_VariableValue("g_gametype") == GT_SINGLE_PLAYER)
	{
		//print different team names for CoOp
		Text_Paint(rect->x, rect->y, scale, color,
			uiInfo.redBlue == 2
			? UI_GetStringEdString("SJE_MENUS", "PLAYERTEAM")
			: UI_GetStringEdString("SJE_MENUS", "ENEMYTEAM"), 0, 0, textStyle, i_menu_font);
	}
	else
	{
		Text_Paint(rect->x, rect->y, scale, color,
			uiInfo.redBlue == 1
			? UI_GetStringEdString("MP_INGAME", "RED")
			: uiInfo.redBlue == 2
			? UI_GetStringEdString("MP_INGAME", "BLUE")
			: "Auto (faction)", 0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawSelectedPlayer(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (uiInfo.uiDC.realTime > uiInfo.playerRefresh)
	{
		uiInfo.playerRefresh = uiInfo.uiDC.realTime + 3000;
		UI_BuildPlayerList();
	}
	Text_Paint(rect->x, rect->y, scale, color, UI_Cvar_VariableString("cg_selectedPlayerName"), 0, 0, textStyle,
		i_menu_font);
}

static void UI_DrawServerRefreshDate(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (uiInfo.serverStatus.refreshActive)
	{
		vec4_t lowLight = { 0 }, newColor = { 0 };
		lowLight[0] = 0.8 * color[0];
		lowLight[1] = 0.8 * color[1];
		lowLight[2] = 0.8 * color[2];
		lowLight[3] = 0.8 * color[3];
		LerpColor(color, lowLight, newColor, 0.5f + 0.5f * sinf((float)uiInfo.uiDC.realTime / (float)PULSE_DIVISOR));

		trap->SE_GetStringTextString("MP_INGAME_GETTINGINFOFORSERVERS", holdSPString, sizeof holdSPString);
		Text_Paint(rect->x, rect->y, scale, newColor,
			va((char*)holdSPString, trap->LAN_GetServerCount(UI_SourceForLAN())), 0, 0, textStyle, i_menu_font);
	}
	else
	{
		char buff[64] = { 0 };
		Q_strncpyz(buff, UI_Cvar_VariableString(va("ui_lastServerRefresh_%i", ui_netSource.integer)), sizeof buff);
		trap->SE_GetStringTextString("MP_INGAME_SERVER_REFRESHTIME", holdSPString, sizeof holdSPString);

		Text_Paint(rect->x, rect->y, scale, color, va("%s: %s", holdSPString, buff), 0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawServerMOTD(rectDef_t* rect, float scale, vec4_t color, int i_menu_font)
{
	if (uiInfo.serverStatus.motdLen)
	{
		float maxX = 0.0f;

		if (uiInfo.serverStatus.motdWidth == -1)
		{
			uiInfo.serverStatus.motdWidth = 0;
			uiInfo.serverStatus.motdPaintX = rect->x + 1;
			uiInfo.serverStatus.motdPaintX2 = -1;
		}

		if (uiInfo.serverStatus.motdOffset > uiInfo.serverStatus.motdLen)
		{
			uiInfo.serverStatus.motdOffset = 0;
			uiInfo.serverStatus.motdPaintX = rect->x + 1;
			uiInfo.serverStatus.motdPaintX2 = -1;
		}

		if (uiInfo.uiDC.realTime > uiInfo.serverStatus.motdTime)
		{
			uiInfo.serverStatus.motdTime = uiInfo.uiDC.realTime + 10;
			if (uiInfo.serverStatus.motdPaintX <= rect->x + 2)
			{
				if (uiInfo.serverStatus.motdOffset < uiInfo.serverStatus.motdLen)
				{
					uiInfo.serverStatus.motdPaintX += Text_Width(
						&uiInfo.serverStatus.motd[uiInfo.serverStatus.motdOffset], scale, 1) - 1;
					uiInfo.serverStatus.motdOffset++;
				}
				else
				{
					uiInfo.serverStatus.motdOffset = 0;
					if (uiInfo.serverStatus.motdPaintX2 >= 0)
					{
						uiInfo.serverStatus.motdPaintX = uiInfo.serverStatus.motdPaintX2;
					}
					else
					{
						uiInfo.serverStatus.motdPaintX = rect->x + rect->w - 2;
					}
					uiInfo.serverStatus.motdPaintX2 = -1;
				}
			}
			else
			{
				//serverStatus.motdPaintX--;
				uiInfo.serverStatus.motdPaintX -= 2;
				if (uiInfo.serverStatus.motdPaintX2 >= 0)
				{
					//serverStatus.motdPaintX2--;
					uiInfo.serverStatus.motdPaintX2 -= 2;
				}
			}
		}

		maxX = rect->x + rect->w - 2;
		Text_Paint_Limit(&maxX, uiInfo.serverStatus.motdPaintX, rect->y + rect->h - 3, scale, color,
			&uiInfo.serverStatus.motd[uiInfo.serverStatus.motdOffset], 0, 0, i_menu_font);
		if (uiInfo.serverStatus.motdPaintX2 >= 0)
		{
			float maxX2 = rect->x + rect->w - 2;
			Text_Paint_Limit(&maxX2, uiInfo.serverStatus.motdPaintX2, rect->y + rect->h - 3, scale, color,
				uiInfo.serverStatus.motd, 0, uiInfo.serverStatus.motdOffset, i_menu_font);
		}
		if (uiInfo.serverStatus.motdOffset && maxX > 0)
		{
			// if we have an offset ( we are skipping the first part of the string ) and we fit the string
			if (uiInfo.serverStatus.motdPaintX2 == -1)
			{
				uiInfo.serverStatus.motdPaintX2 = rect->x + rect->w - 2;
			}
		}
		else
		{
			uiInfo.serverStatus.motdPaintX2 = -1;
		}
	}
}
static void UI_DrawCrosshair(rectDef_t* rect, float scale, vec4_t color);
static void UI_DrawGLInfo(rectDef_t* rect, float scale, vec4_t color, int textStyle, int iFontIndex);
static void UI_DrawKeyBindStatus(rectDef_t* rect, float scale, vec4_t color, int textStyle, int iFontIndex);
static void UI_Version(rectDef_t* rect, float scale, vec4_t color, int iFontIndex);

/*
=================
UI_OwnerDraw
=================
*/
// FIXME: table drive
//
static void UI_OwnerDraw(float x, float y, float w, float h, float text_x, float text_y, int ownerDraw,
	int ownerDrawFlags, int align, float special, float scale, vec4_t color, qhandle_t shader,
	int textStyle, int i_menu_font)
{
	rectDef_t rect = { 0 };
	int findex = 0;
	int drawRank = 0;
	int iUse = 0;

	rect.x = x + text_x;
	rect.y = y + text_y;
	rect.w = w;
	rect.h = h;

	// SP's datapad menus: 203 - 206 are SP's numbers for its pages (other things in MP's own menus)
	if (ownerDraw >= 203 && ownerDraw <= 206 && UI_InDatapad())
	{
		trap->CG_DrawDataPad(ownerDraw - 203);
		return;
	}

	if (UI_Pazaak_OwnerDraw(ownerDraw, x, y, w, h, shader))
	{
		return;
	}

	switch (ownerDraw)
	{
	case UI_HANDICAP:
		UI_DrawHandicap(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_SKIN_COLOR:
		UI_DrawSkinColor(&rect, scale, color, textStyle, uiSkinColor, TEAM_FREE, TEAM_BLUE, i_menu_font);
		break;
	case UI_FORCE_SIDE:
		UI_DrawForceSide(&rect, scale, color, textStyle, uiForceSide, 1, 2, i_menu_font);
		break;
	case UI_JEDI_NONJEDI:
		UI_DrawJediNonJedi(&rect, scale, color, textStyle, uiJediNonJedi, 0, 1, i_menu_font);
		break;
	case UI_FORCE_POINTS:
		UI_DrawGenericNum(&rect, scale, color, textStyle, uiForceAvailable, 1, forceMasteryPoints[MAX_FORCE_RANK],
			ownerDraw, i_menu_font);
		break;
	case UI_FORCE_MASTERY_SET:
		UI_DrawForceMastery(&rect, scale, color, textStyle, uiForceRank, 0, MAX_FORCE_RANK, i_menu_font);
		break;
	case UI_FORCE_RANK:
		UI_DrawForceMastery(&rect, scale, color, textStyle, uiForceRank, 0, MAX_FORCE_RANK, i_menu_font);
		break;
	case UI_FORCE_RANK_HEAL:
	case UI_FORCE_RANK_LEVITATION:
	case UI_FORCE_RANK_SPEED:
	case UI_FORCE_RANK_PUSH:
	case UI_FORCE_RANK_PULL:
	case UI_FORCE_RANK_TELEPATHY:
	case UI_FORCE_RANK_GRIP:
	case UI_FORCE_RANK_LIGHTNING:
	case UI_FORCE_RANK_RAGE:
	case UI_FORCE_RANK_PROTECT:
	case UI_FORCE_RANK_ABSORB:
	case UI_FORCE_RANK_TEAM_HEAL:
	case UI_FORCE_RANK_TEAM_FORCE:
	case UI_FORCE_RANK_DRAIN:
	case UI_FORCE_RANK_SEE:
	case UI_FORCE_RANK_SABERATTACK:
	case UI_FORCE_RANK_SABERDEFEND:
	case UI_FORCE_RANK_SABERTHROW:
	case UI_FORCE_RANK_STASIS:
	case UI_FORCE_RANK_DESTRUCTION:
	case UI_FORCE_RANK_GRASP:
	case UI_FORCE_RANK_REPULSE:
	case UI_FORCE_RANK_LIGHTNING_STRIKE:
	case UI_FORCE_RANK_FEAR:
	case UI_FORCE_RANK_DEADLYSIGHT:
	case UI_FORCE_RANK_BLAST:
	case UI_FORCE_RANK_INSANITY:
	case UI_FORCE_RANK_BLINDING:
	case UI_FORCE_RANK_DARK_STASIS:
	case UI_FORCE_RANK_PROJECTION:
		findex = UI_FORCE_RANK_INDEX(ownerDraw);
		//this will give us the index as long as UI_FORCE_RANK is always one below the first force rank index
		if (uiForcePowerDarkLight[findex] && uiForceSide != uiForcePowerDarkLight[findex])
		{
			color[0] *= 0.5;
			color[1] *= 0.5;
			color[2] *= 0.5;
		}
		drawRank = uiForcePowersRank[findex];

		UI_DrawForceStars(&rect, scale, color, textStyle, findex, drawRank, 0, NUM_FORCE_POWER_LEVELS - 1);
		break;
	case UI_EFFECTS:
		break;
	case UI_PLAYERMODEL:
		//UI_DrawPlayerModel(&rect);
		break;
	case UI_CLANNAME:
		UI_DrawClanName(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_CLANLOGO:
		UI_DrawClanLogo(&rect, scale, color);
		break;
	case UI_CLANCINEMATIC:
		UI_DrawClanCinematic(&rect, scale, color);
		break;
	case UI_PREVIEWCINEMATIC:
		UI_DrawPreviewCinematic(&rect, scale, color);
		break;
	case UI_GAMETYPE:
		UI_DrawGameType(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_NETGAMETYPE:
		UI_DrawNetGameType(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_AUTOSWITCHLIST:
		UI_DrawAutoSwitch(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_JOINGAMETYPE:
		UI_DrawJoinGameType(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_MAPPREVIEW:
		UI_DrawMapPreview(&rect, scale, color, qtrue);
		break;
	case UI_MAP_TIMETOBEAT:
		break;
	case UI_MAPCINEMATIC:
		UI_DrawMapCinematic(&rect, scale, color, qfalse);
		break;
	case UI_STARTMAPCINEMATIC:
		UI_DrawMapCinematic(&rect, scale, color, qtrue);
		break;
	case UI_SKILL:
		UI_DrawSkill(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_TOTALFORCESTARS:
		//      UI_DrawTotalForceStars(&rect, scale, color, textStyle);
		break;
	case UI_BLUETEAMNAME:
		UI_DrawTeamName(&rect, scale, color, qtrue, textStyle, i_menu_font);
		break;
	case UI_REDTEAMNAME:
		UI_DrawTeamName(&rect, scale, color, qfalse, textStyle, i_menu_font);
		break;
	case UI_BLUETEAM1:
	case UI_BLUETEAM2:
	case UI_BLUETEAM3:
	case UI_BLUETEAM4:
	case UI_BLUETEAM5:
	case UI_BLUETEAM6:
	case UI_BLUETEAM7:
	case UI_BLUETEAM8:
		if (ownerDraw <= UI_BLUETEAM5)
		{
			iUse = ownerDraw - UI_BLUETEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 274; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}
		UI_DrawTeamMember(&rect, scale, color, qtrue, iUse, textStyle, i_menu_font);
		break;
	case UI_REDTEAM1:
	case UI_REDTEAM2:
	case UI_REDTEAM3:
	case UI_REDTEAM4:
	case UI_REDTEAM5:
	case UI_REDTEAM6:
	case UI_REDTEAM7:
	case UI_REDTEAM8:
		if (ownerDraw <= UI_REDTEAM5)
		{
			iUse = ownerDraw - UI_REDTEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 277; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}
		UI_DrawTeamMember(&rect, scale, color, qfalse, iUse, textStyle, i_menu_font);
		break;
	case UI_NETSOURCE:
		UI_DrawNetSource(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_NETMAPPREVIEW:
		UI_DrawNetMapPreview(&rect, scale, color);
		break;
	case UI_NETMAPCINEMATIC:
		UI_DrawNetMapCinematic(&rect, scale, color);
		break;
	case UI_NETFILTER:
		UI_DrawNetFilter(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_TIER:
		UI_DrawTier(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_OPPONENTMODEL:
		//UI_DrawOpponent(&rect);
		break;
	case UI_TIERMAP1:
		UI_DrawTierMap(&rect, 0);
		break;
	case UI_TIERMAP2:
		UI_DrawTierMap(&rect, 1);
		break;
	case UI_TIERMAP3:
		UI_DrawTierMap(&rect, 2);
		break;
	case UI_PLAYERLOGO:
		UI_DrawPlayerLogo(&rect, color);
		break;
	case UI_PLAYERLOGO_METAL:
		UI_DrawPlayerLogoMetal(&rect, color);
		break;
	case UI_PLAYERLOGO_NAME:
		UI_DrawPlayerLogoName(&rect, color);
		break;
	case UI_OPPONENTLOGO:
		UI_DrawOpponentLogo(&rect, color);
		break;
	case UI_OPPONENTLOGO_METAL:
		UI_DrawOpponentLogoMetal(&rect, color);
		break;
	case UI_OPPONENTLOGO_NAME:
		UI_DrawOpponentLogoName(&rect, color);
		break;
	case UI_TIER_MAPNAME:
		UI_DrawTierMapName(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_TIER_GAMETYPE:
		UI_DrawTierGameType(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_ALLMAPS_SELECTION:
		UI_DrawAllMapsSelection(&rect, scale, color, textStyle, qtrue, i_menu_font);
		break;
	case UI_MAPS_SELECTION:
		UI_DrawAllMapsSelection(&rect, scale, color, textStyle, qfalse, i_menu_font);
		break;
	case UI_OPPONENT_NAME:
		UI_DrawOpponentName(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_BOTNAME:
		UI_DrawBotName(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_BOTSKILL:
		UI_DrawBotSkill(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_REDBLUE:
		UI_DrawRedBlue(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_CROSSHAIR:
		UI_DrawCrosshair(&rect, scale, color);
		break;
	case UI_SELECTEDPLAYER:
		UI_DrawSelectedPlayer(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_SERVERREFRESHDATE:
		UI_DrawServerRefreshDate(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_SERVERMOTD:
		UI_DrawServerMOTD(&rect, scale, color, i_menu_font);
		break;
	case UI_GLINFO:
		UI_DrawGLInfo(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_KEYBINDSTATUS:
		UI_DrawKeyBindStatus(&rect, scale, color, textStyle, i_menu_font);
		break;
	case UI_VERSION:
		UI_Version(&rect, scale, color, i_menu_font);
		break;
	default:
		break;
	}
}

static qboolean UI_OwnerDrawVisible(int flags)
{
	qboolean vis = qtrue;

	while (flags)
	{
		if (flags & UI_SHOW_FFA)
		{
			if (trap->Cvar_VariableValue("g_gametype") != GT_FFA &&
				trap->Cvar_VariableValue("g_gametype") != GT_HOLOCRON &&
				trap->Cvar_VariableValue("g_gametype") != GT_JEDIMASTER)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_FFA;
		}
		if (flags & UI_SHOW_NOTFFA)
		{
			if (trap->Cvar_VariableValue("g_gametype") == GT_FFA ||
				trap->Cvar_VariableValue("g_gametype") == GT_HOLOCRON ||
				trap->Cvar_VariableValue("g_gametype") != GT_JEDIMASTER)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_NOTFFA;
		}
		if (flags & UI_SHOW_LEADER)
		{
			// these need to show when this client can give orders to a player or a group
			if (!uiInfo.teamLeader)
			{
				vis = qfalse;
			}
			else
			{
				// if showing yourself
				if (cg_selectedPlayer.integer < uiInfo.myTeamCount && uiInfo.teamclientNums[cg_selectedPlayer.
					integer] == uiInfo.playerNumber)
				{
					vis = qfalse;
				}
			}
			flags &= ~UI_SHOW_LEADER;
		}
		if (flags & UI_SHOW_NOTLEADER)
		{
			// these need to show when this client is assigning their own status or they are NOT the leader
			if (uiInfo.teamLeader)
			{
				// if not showing yourself
				if (!(cg_selectedPlayer.integer < uiInfo.myTeamCount && uiInfo.teamclientNums[cg_selectedPlayer.
					integer] == uiInfo.playerNumber))
				{
					vis = qfalse;
				}
				// these need to show when this client can give orders to a player or a group
			}
			flags &= ~UI_SHOW_NOTLEADER;
		}
		if (flags & UI_SHOW_FAVORITESERVERS)
		{
			// this assumes you only put this type of display flag on something showing in the proper context
			if (ui_netSource.integer != UIAS_FAVORITES)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_FAVORITESERVERS;
		}
		if (flags & UI_SHOW_NOTFAVORITESERVERS)
		{
			// this assumes you only put this type of display flag on something showing in the proper context
			if (ui_netSource.integer == UIAS_FAVORITES)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_NOTFAVORITESERVERS;
		}
		if (flags & UI_SHOW_ANYTEAMGAME)
		{
			if (uiInfo.gameTypes[ui_gametype.integer].gtEnum <= GT_TEAM)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_ANYTEAMGAME;
		}
		if (flags & UI_SHOW_ANYNONTEAMGAME)
		{
			if (uiInfo.gameTypes[ui_gametype.integer].gtEnum > GT_TEAM)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_ANYNONTEAMGAME;
		}
		if (flags & UI_SHOW_NETANYTEAMGAME)
		{
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum <= GT_TEAM)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_NETANYTEAMGAME;
		}
		if (flags & UI_SHOW_NETANYNONTEAMGAME)
		{
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum > GT_TEAM)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_NETANYNONTEAMGAME;
		}
		else
		{
			flags = 0;
		}
	}
	return vis;
}

static qboolean UI_Handicap_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int h = Com_Clamp(5, 100, trap->Cvar_VariableValue("handicap"));
		if (key == A_MOUSE2)
		{
			h -= 5;
		}
		else
		{
			h += 5;
		}
		if (h > 100)
		{
			h = 5;
		}
		else if (h < 5)
		{
			h = 100;
		}
		trap->Cvar_Set("handicap", va("%i", h));
		return qtrue;
	}
	return qfalse;
}

extern void Item_RunScript(itemDef_t* item, const char* s); //from ui_shared;

// For hot keys on the chat main menu.
static qboolean UI_Chat_Main_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "attack");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "defend");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "request");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "reply");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "spot");
	}
	else if (key == A_6 || key == A_CARET)
	{
		item = Menu_FindItemByName(menu, "tactics");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Attack_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "att_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "att_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "att_03");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Defend_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "def_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "def_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "def_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "def_04");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Request_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "req_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "req_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "req_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "req_04");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "req_05");
	}
	else if (key == A_6 || key == A_CARET)
	{
		item = Menu_FindItemByName(menu, "req_06");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Reply_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "rep_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "rep_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "rep_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "rep_04");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "rep_05");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Spot_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "spot_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "spot_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "spot_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "spot_04");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "spot_05");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Tactical_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "tac_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "tac_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "tac_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "tac_04");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "tac_05");
	}
	else if (key == A_6 || key == A_CARET)
	{
		item = Menu_FindItemByName(menu, "tac_06");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

static qboolean UI_GameType_HandleKey(int flags, float* special, int key, qboolean resetMap)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		const int oldCount = UI_MapCountByGameType(qtrue);
		int value = ui_gametype.integer;

		// hard coded mess here
		if (key == A_MOUSE2)
		{
			value--;
			if (value == 2)
			{
				value = 1;
			}
			else if (value < 2)
			{
				value = uiInfo.numGameTypes - 1;
			}
		}
		else
		{
			value++;
			if (value >= uiInfo.numGameTypes)
			{
				value = 1;
			}
			else if (value == 2)
			{
				value = 3;
			}
		}

		trap->Cvar_Set("ui_gametype", va("%d", value));
		trap->Cvar_Update(&ui_gametype);
		UI_SetCapFragLimits(qtrue);
		if (resetMap && oldCount != UI_MapCountByGameType(qtrue))
		{
			trap->Cvar_Set("ui_currentMap", "0");
			trap->Cvar_Update(&ui_currentMap);
			Menu_SetFeederSelection(NULL, FEEDER_MAPS, 0, NULL);
		}
		return qtrue;
	}
	return qfalse;
}

// If we're in the solo menu, don't let them see siege maps.
static qboolean UI_InSoloMenu(void)
{
	const char* name = "solo_gametypefield";

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu (either video or ingame video, I would assume)

	if (!menu)
	{
		return qfalse;
	}

	const itemDef_t* item = Menu_FindItemByName(menu, name);
	if (item)
	{
		return qtrue;
	}

	return qfalse;
}

static qboolean UI_NetGameType_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int value = ui_netGametype.integer;

		if (key == A_MOUSE2)
		{
			value--;
			if (UI_InSoloMenu())
			{
				if (uiInfo.gameTypes[value].gtEnum == GT_SIEGE)
				{
					value--;
				}
			}
		}
		else
		{
			value++;
			if (UI_InSoloMenu())
			{
				if (uiInfo.gameTypes[value].gtEnum == GT_SIEGE)
				{
					value++;
				}
			}
		}

		if (value < 0)
		{
			value = uiInfo.numGameTypes - 1;
		}
		else if (value >= uiInfo.numGameTypes)
		{
			value = 0;
		}

		trap->Cvar_Set("ui_netGametype", va("%d", value));
		trap->Cvar_Update(&ui_netGametype);
		trap->Cvar_Set("ui_actualNetGametype", va("%d", uiInfo.gameTypes[ui_netGametype.integer].gtEnum));
		trap->Cvar_Update(&ui_actualNetGametype);
		trap->Cvar_Set("ui_currentNetMap", "0");
		trap->Cvar_Update(&ui_currentNetMap);
		UI_MapCountByGameType(qfalse);
		Menu_SetFeederSelection(NULL, FEEDER_ALLMAPS, 0, NULL);
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_AutoSwitch_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int switchVal = trap->Cvar_VariableValue("cg_autoswitch");

		if (key == A_MOUSE2)
		{
			switchVal--;
		}
		else
		{
			switchVal++;
		}

		if (switchVal < 0)
		{
			switchVal = 2;
		}
		else if (switchVal >= 3)
		{
			switchVal = 0;
		}

		trap->Cvar_Set("cg_autoswitch", va("%i", switchVal));
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_JoinGameType_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int value = ui_joinGametype.integer;

		if (key == A_MOUSE2)
		{
			value--;
		}
		else
		{
			value++;
		}

		if (value < 0)
		{
			value = uiInfo.numJoinGameTypes - 1;
		}
		else if (value >= uiInfo.numJoinGameTypes)
		{
			value = 0;
		}

		trap->Cvar_Set("ui_joinGametype", va("%d", value));
		trap->Cvar_Update(&ui_joinGametype);
		UI_BuildServerDisplayList(qtrue);
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_Skill_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int i = trap->Cvar_VariableValue("g_spSkill");

		if (key == A_MOUSE2)
		{
			i--;
		}
		else
		{
			i++;
		}

		if (i < 1)
		{
			i = numSkillLevels;
		}
		else if (i > numSkillLevels)
		{
			i = 1;
		}

		trap->Cvar_Set("g_spSkill", va("%i", i));
		trap->Cvar_Update(&g_spSkill);
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_TeamName_HandleKey(int flags, float* special, int key, qboolean blue)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int i = UI_TeamIndexFromName(UI_Cvar_VariableString(blue ? "ui_blueTeam" : "ui_redTeam"));

		if (key == A_MOUSE2)
		{
			i--;
		}
		else
		{
			i++;
		}

		if (i >= uiInfo.teamCount)
		{
			i = 0;
		}
		else if (i < 0)
		{
			i = uiInfo.teamCount - 1;
		}

		trap->Cvar_Set(blue ? "ui_blueTeam" : "ui_redTeam", uiInfo.teamList[i].teamName);

		return qtrue;
	}
	return qfalse;
}

static qboolean UI_TeamMember_HandleKey(int flags, float* special, int key, qboolean blue, int num)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		// 0 - None
		// 1 - Human
		// 2..NumCharacters - Bot
		const char* cvar = va(blue ? "ui_blueteam%i" : "ui_redteam%i", num);
		int value = trap->Cvar_VariableValue(cvar);
		const int maxcl = trap->Cvar_VariableValue("sv_maxClients");
		int numval = num;

		numval *= 2;

		if (blue)
		{
			numval -= 1;
		}

		if (numval > maxcl)
		{
			return qfalse;
		}

		if (value < 1)
		{
			value = 1;
		}

		if (key == A_MOUSE2)
		{
			value--;
		}
		else
		{
			value++;
		}

		/*if (ui_actualNetGameType.integer >= GT_TEAM) {
		if (value >= uiInfo.characterCount + 2) {
		value = 0;
		} else if (value < 0) {
		value = uiInfo.characterCount + 2 - 1;
		}
		} else {*/
		if (value >= UI_GetNumBots() + 2)
		{
			value = 1;
		}
		else if (value < 1)
		{
			value = UI_GetNumBots() + 2 - 1;
		}
		//}

		trap->Cvar_Set(cvar, va("%i", value));
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_NetSource_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int value = ui_netSource.integer;

		if (key == A_MOUSE2)
		{
			value--;
		}
		else
		{
			value++;
		}

		if (value >= UIAS_GLOBAL1 && value <= UIAS_GLOBAL5)
		{
			while (value >= UIAS_GLOBAL1 && value <= UIAS_GLOBAL5)
			{
				char cvarname[sizeof"sv_master1"] = { 0 };
				char masterstr[2] = { 0 };
				Com_sprintf(cvarname, sizeof cvarname, "sv_master%d", value);
				trap->Cvar_VariableStringBuffer(cvarname, masterstr, sizeof masterstr);
				if (*masterstr)
					break;

				if (key == A_MOUSE2)
				{
					value--;
				}
				else
				{
					value++;
				}
			}
		}

		if (value >= numNetSources)
		{
			value = 0;
		}
		else if (value < 0)
		{
			value = numNetSources - 1;
		}

		trap->Cvar_Set("ui_netSource", va("%d", value));
		trap->Cvar_Update(&ui_netSource);

		UI_BuildServerDisplayList(qtrue);
		if (!(ui_netSource.integer >= UIAS_GLOBAL1 && ui_netSource.integer <= UIAS_GLOBAL5))
		{
			UI_StartServerRefresh(qtrue);
		}
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_NetFilter_HandleKey(int flags, float* special, int key)
{ //SERVER FILTER
	//Only show SerenityJediEngine2027 as the filter option, since that's the only one that works for MP
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int value = ui_serverFilterType.integer;

		if (key == A_MOUSE2)
		{
			value = 0;
		}
		else
		{
			value = 0;
		}

		trap->Cvar_Set("ui_serverFilterType", va("%d", value));
		trap->Cvar_Update(&ui_serverFilterType);

		UI_BuildServerDisplayList(qtrue);
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_OpponentName_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		if (key == A_MOUSE2)
		{
			UI_PriorOpponent();
		}
		else
		{
			UI_NextOpponent();
		}
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_BotName_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		//		int game = trap->Cvar_VariableValue("g_gametype");
		int value = uiInfo.botIndex;

		if (key == A_MOUSE2)
		{
			value--;
		}
		else
		{
			value++;
		}

		/*
		if (game >= GT_TEAM) {
		if (value >= uiInfo.characterCount + 2) {
		value = 0;
		} else if (value < 0) {
		value = uiInfo.characterCount + 2 - 1;
		}
		} else {
		*/
		if (value >= UI_GetNumBots()/* + 2*/)
		{
			value = 0;
		}
		else if (value < 0)
		{
			value = UI_GetNumBots()/* + 2*/ - 1;
		}
		//}
		uiInfo.botIndex = value;
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_BotSkill_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		if (key == A_MOUSE2)
		{
			uiInfo.skillIndex--;
		}
		else
		{
			uiInfo.skillIndex++;
		}
		if (uiInfo.skillIndex >= numSkillLevels)
		{
			uiInfo.skillIndex = 0;
		}
		else if (uiInfo.skillIndex < 0)
		{
			uiInfo.skillIndex = numSkillLevels - 1;
		}
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_RedBlue_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		uiInfo.redBlue = (uiInfo.redBlue + 1) % 3; // 0 Auto (the bot's faction picks the team), 1 Red, 2 Blue
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_SelectedPlayer_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		UI_BuildPlayerList();
		if (!uiInfo.teamLeader)
		{
			return qfalse;
		}
		int selected = trap->Cvar_VariableValue("cg_selectedPlayer");

		if (key == A_MOUSE2)
		{
			selected--;
		}
		else
		{
			selected++;
		}

		if (selected > uiInfo.myTeamCount)
		{
			selected = 0;
		}
		else if (selected < 0)
		{
			selected = uiInfo.myTeamCount;
		}

		if (selected == uiInfo.myTeamCount)
		{
			trap->Cvar_Set("cg_selectedPlayerName", "Everyone");
		}
		else
		{
			trap->Cvar_Set("cg_selectedPlayerName", uiInfo.teamNames[selected]);
		}
		trap->Cvar_Set("cg_selectedPlayer", va("%d", selected));
	}
	return qfalse;
}
static qboolean UI_Crosshair_HandleKey(int flags, float* special, int key);

/*
static qboolean UI_VoiceChat_HandleKey(int flags, float *special, int key)
{
	qboolean ret = qfalse;

	switch(key)
	{
		case A_1:
		case A_KP_1:
			ret = qtrue;
			break;
		case A_2:
		case A_KP_2:
			ret = qtrue;
			break;
	}

	return ret;
}
*/

static qboolean UI_OwnerDrawHandleKey(int ownerDraw, int flags, float* special, int key)
{
	int findex = 0;
	int iUse = 0;

	switch (ownerDraw)
	{
	case UI_HANDICAP:
		return UI_Handicap_HandleKey(flags, special, key);
	case UI_SKIN_COLOR:
		return UI_SkinColor_HandleKey(flags, special, key, uiSkinColor, TEAM_FREE, TEAM_BLUE, ownerDraw);
	case UI_FORCE_SIDE:
		return UI_ForceSide_HandleKey(flags, special, key, uiForceSide, 1, 2, ownerDraw);
	case UI_JEDI_NONJEDI:
		return UI_JediNonJedi_HandleKey(flags, special, key, uiJediNonJedi, 0, 1, ownerDraw);
	case UI_FORCE_MASTERY_SET:
		return UI_ForceMaxRank_HandleKey(flags, special, key, uiForceRank, 1, MAX_FORCE_RANK, ownerDraw);
	case UI_FORCE_RANK:
		break;
	case UI_CHAT_MAIN:
		return UI_Chat_Main_HandleKey(key);
	case UI_CHAT_ATTACK:
		return UI_Chat_Attack_HandleKey(key);
	case UI_CHAT_DEFEND:
		return UI_Chat_Defend_HandleKey(key);
	case UI_CHAT_REQUEST:
		return UI_Chat_Request_HandleKey(key);
	case UI_CHAT_REPLY:
		return UI_Chat_Reply_HandleKey(key);
	case UI_CHAT_SPOT:
		return UI_Chat_Spot_HandleKey(key);
	case UI_CHAT_TACTICAL:
		return UI_Chat_Tactical_HandleKey(key);
	case UI_FORCE_RANK_HEAL:
	case UI_FORCE_RANK_LEVITATION:
	case UI_FORCE_RANK_SPEED:
	case UI_FORCE_RANK_PUSH:
	case UI_FORCE_RANK_PULL:
	case UI_FORCE_RANK_TELEPATHY:
	case UI_FORCE_RANK_GRIP:
	case UI_FORCE_RANK_LIGHTNING:
	case UI_FORCE_RANK_RAGE:
	case UI_FORCE_RANK_PROTECT:
	case UI_FORCE_RANK_ABSORB:
	case UI_FORCE_RANK_TEAM_HEAL:
	case UI_FORCE_RANK_TEAM_FORCE:
	case UI_FORCE_RANK_DRAIN:
	case UI_FORCE_RANK_SEE:
	case UI_FORCE_RANK_SABERATTACK:
	case UI_FORCE_RANK_SABERDEFEND:
	case UI_FORCE_RANK_SABERTHROW:
	case UI_FORCE_RANK_STASIS:
	case UI_FORCE_RANK_DESTRUCTION:
	case UI_FORCE_RANK_GRASP:
	case UI_FORCE_RANK_REPULSE:
	case UI_FORCE_RANK_LIGHTNING_STRIKE:
	case UI_FORCE_RANK_FEAR:
	case UI_FORCE_RANK_DEADLYSIGHT:
	case UI_FORCE_RANK_BLAST:
	case UI_FORCE_RANK_INSANITY:
	case UI_FORCE_RANK_BLINDING:
	case UI_FORCE_RANK_DARK_STASIS:
	case UI_FORCE_RANK_PROJECTION:
		findex = UI_FORCE_RANK_INDEX(ownerDraw);
		//this will give us the index as long as UI_FORCE_RANK is always one below the first force rank index
		return UI_ForcePowerRank_HandleKey(flags, special, key, uiForcePowersRank[findex], 0,
			NUM_FORCE_POWER_LEVELS - 1, ownerDraw);
	case UI_EFFECTS:
		break;
	case UI_GAMETYPE:
		return UI_GameType_HandleKey(flags, special, key, qtrue);
	case UI_NETGAMETYPE:
		return UI_NetGameType_HandleKey(flags, special, key);
	case UI_AUTOSWITCHLIST:
		return UI_AutoSwitch_HandleKey(flags, special, key);
	case UI_JOINGAMETYPE:
		return UI_JoinGameType_HandleKey(flags, special, key);
	case UI_SKILL:
		return UI_Skill_HandleKey(flags, special, key);
	case UI_BLUETEAMNAME:
		return UI_TeamName_HandleKey(flags, special, key, qtrue);
	case UI_REDTEAMNAME:
		return UI_TeamName_HandleKey(flags, special, key, qfalse);
	case UI_BLUETEAM1:
	case UI_BLUETEAM2:
	case UI_BLUETEAM3:
	case UI_BLUETEAM4:
	case UI_BLUETEAM5:
	case UI_BLUETEAM6:
	case UI_BLUETEAM7:
	case UI_BLUETEAM8:
		if (ownerDraw <= UI_BLUETEAM5)
		{
			iUse = ownerDraw - UI_BLUETEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 274; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}

		UI_TeamMember_HandleKey(flags, special, key, qtrue, iUse);
		break;
	case UI_REDTEAM1:
	case UI_REDTEAM2:
	case UI_REDTEAM3:
	case UI_REDTEAM4:
	case UI_REDTEAM5:
	case UI_REDTEAM6:
	case UI_REDTEAM7:
	case UI_REDTEAM8:
		if (ownerDraw <= UI_REDTEAM5)
		{
			iUse = ownerDraw - UI_REDTEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 277; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}
		UI_TeamMember_HandleKey(flags, special, key, qfalse, iUse);
		break;
	case UI_NETSOURCE:
		UI_NetSource_HandleKey(flags, special, key);
		break;
	case UI_NETFILTER:
		UI_NetFilter_HandleKey(flags, special, key);
		break;
	case UI_OPPONENT_NAME:
		UI_OpponentName_HandleKey(flags, special, key);
		break;
	case UI_BOTNAME:
		return UI_BotName_HandleKey(flags, special, key);
	case UI_BOTSKILL:
		return UI_BotSkill_HandleKey(flags, special, key);
	case UI_REDBLUE:
		UI_RedBlue_HandleKey(flags, special, key);
		break;
	case UI_CROSSHAIR:
		UI_Crosshair_HandleKey(flags, special, key);
		break;
	case UI_SELECTEDPLAYER:
		UI_SelectedPlayer_HandleKey(flags, special, key);
		break;
		//	case UI_VOICECHAT:
		//		UI_VoiceChat_HandleKey(flags, special, key);
		//		break;
	default:
		break;
	}

	return qfalse;
}

/*
=================
UI_ServersQsortCompare
=================
*/
static int QDECL UI_ServersQsortCompare(const void* arg1, const void* arg2)
{
	return trap->LAN_CompareServers(UI_SourceForLAN(), uiInfo.serverStatus.sortKey, uiInfo.serverStatus.sortDir,
		*(int*)arg1, *(int*)arg2);
}

/*
=================
UI_ServersSort
=================
*/
static void UI_ServersSort(int column, qboolean force)
{
	if (!force)
	{
		if (uiInfo.serverStatus.sortKey == column)
		{
			return;
		}
	}

	uiInfo.serverStatus.sortKey = column;
	qsort(&uiInfo.serverStatus.displayServers[0], uiInfo.serverStatus.numDisplayServers, sizeof(int),
		UI_ServersQsortCompare);
}

#define MODSBUFSIZE (MAX_MODS * MAX_QPATH)

/*
===============
UI_LoadMods
===============
*/
static void UI_LoadMods()
{
	char dirlist[MODSBUFSIZE] = { 0 };
	char version[MAX_CVAR_VALUE_STRING] = { 0 };

	trap->SE_GetStringTextString("MENUS_ALL", sAll, sizeof sAll);

	// To still display base game with old engine
	Q_strncpyz(version, UI_Cvar_VariableString("version"), sizeof version);
	if (strstr(version, "2003"))
	{
		trap->SE_GetStringTextString("MENUS_JEDI_ACADEMY", sJediAcademy, sizeof sJediAcademy);
		uiInfo.modList[0].modName = String_Alloc("");
		uiInfo.modList[0].modDescr = String_Alloc(sJediAcademy);
		uiInfo.modCount = 1;
	}
	else
		uiInfo.modCount = 0;

	const int numdirs = trap->FS_GetFileList("$modlist", "", dirlist, sizeof dirlist);
	char* dirptr = dirlist;
	for (int i = 0; i < numdirs; i++)
	{
		const int dirlen = strlen(dirptr) + 1;
		const char* descptr = dirptr + dirlen;
		uiInfo.modList[uiInfo.modCount].modName = String_Alloc(dirptr);
		uiInfo.modList[uiInfo.modCount].modDescr = String_Alloc(descptr);
		dirptr += dirlen + strlen(descptr) + 1;
		uiInfo.modCount++;
		if (uiInfo.modCount >= MAX_MODS)
		{
			break;
		}
	}
}

/*
===============
UI_LoadMovies
===============
*/
static void UI_LoadMovies()
{
	char movielist[4096] = { 0 };

	uiInfo.movieCount = trap->FS_GetFileList("video", "roq", movielist, 4096);

	if (uiInfo.movieCount)
	{
		if (uiInfo.movieCount > MAX_MOVIES)
		{
			uiInfo.movieCount = MAX_MOVIES;
		}
		char* moviename = movielist;
		for (int i = 0; i < uiInfo.movieCount; i++)
		{
			const int len = strlen(moviename);
			if (!Q_stricmp(moviename + len - 4, ".roq"))
			{
				moviename[len - 4] = '\0';
			}
			Q_strupr(moviename);
			uiInfo.movieList[i] = String_Alloc(moviename);
			moviename += len + 1;
		}
	}
}

/*
===============
UI_LoadDemos
===============
*/
#define MAX_DEMO_FOLDER_DEPTH (8)

typedef struct loadDemoContext_s
{
	int depth;
	qboolean warned;
	char demoList[MAX_DEMOLIST];
	char directoryList[MAX_DEMOLIST];
	char* dirListHead;
} loadDemoContext_t;

static void UI_LoadDemosInDirectory(loadDemoContext_t* ctx, const char* directory)
{
	char demoExt[32] = { 0 };
	int protocol = trap->Cvar_VariableValue("com_protocol");
	int protocolLegacy = trap->Cvar_VariableValue("com_legacyprotocol");

	if (ctx->depth > MAX_DEMO_FOLDER_DEPTH)
	{
		if (!ctx->warned)
		{
			ctx->warned = qtrue;
			Com_Printf(S_COLOR_YELLOW "WARNING: Maximum demo folder depth (%d) was reached.\n",
				MAX_DEMO_FOLDER_DEPTH);
		}

		return;
	}

	ctx->depth++;

	if (!protocol)
		protocol = trap->Cvar_VariableValue("protocol");
	if (protocolLegacy == protocol)
		protocolLegacy = 0;

	Com_sprintf(demoExt, sizeof demoExt, ".%s%d", DEMO_EXTENSION, protocol);

	uiInfo.demoCount += trap->FS_GetFileList(directory, demoExt, ctx->demoList, sizeof ctx->demoList);

	char* demoname = ctx->demoList;

	for (int j = 0; j < 2; j++)
	{
		if (uiInfo.demoCount > MAX_DEMOS)
			uiInfo.demoCount = MAX_DEMOS;

		for (; uiInfo.loadedDemos < uiInfo.demoCount; uiInfo.loadedDemos++)
		{
			char dirPath[MAX_QPATH] = { 0 };

			Q_strncpyz(dirPath, directory + strlen(DEMO_DIRECTORY), sizeof dirPath);
			Q_strcat(dirPath, sizeof dirPath, "/");
			const size_t len = strlen(demoname);
			Com_sprintf(uiInfo.demoList[uiInfo.loadedDemos], sizeof uiInfo.demoList[0], "%s%s", dirPath + 1,
				demoname);
			demoname += len + 1;
		}

		if (!j)
		{
			if (protocolLegacy > 0 && uiInfo.demoCount < MAX_DEMOS)
			{
				Com_sprintf(demoExt, sizeof demoExt, ".%s%d", DEMO_EXTENSION, protocolLegacy);
				uiInfo.demoCount += trap->FS_GetFileList(directory, demoExt, ctx->demoList, sizeof ctx->demoList);
				demoname = ctx->demoList;
			}
			else
				break;
		}
	}

	const char* dirListEnd = ctx->directoryList + sizeof ctx->directoryList;
	if (ctx->dirListHead < dirListEnd)
	{
		int i = 0;
		const int dirListSpaceRemaining = dirListEnd - ctx->dirListHead;
		const int numFiles = trap->FS_GetFileList(directory, "/", ctx->dirListHead, dirListSpaceRemaining);

		// Find end of this list so we have a base pointer for the child folders to use
		char* dirList = ctx->dirListHead;
		for (i = 0; i < numFiles; i++)
		{
			ctx->dirListHead += strlen(ctx->dirListHead) + 1;
		}
		ctx->dirListHead++;

		// Iterate through child directories
		char* childDirListBase = ctx->dirListHead;
		char* fileName = dirList;
		for (i = 0; i < numFiles; i++)
		{
			const size_t len = strlen(fileName);

			if (Q_stricmp(fileName, ".") && Q_stricmp(fileName, "..") && len)
				UI_LoadDemosInDirectory(ctx, va("%s/%s", directory, fileName));

			ctx->dirListHead = childDirListBase;
			fileName += len + 1;
		}

		assert(fileName + 1 == childDirListBase);
	}

	ctx->depth--;
}

static void InitLoadDemoContext(loadDemoContext_t* ctx)
{
	ctx->warned = qfalse;
	ctx->depth = 0;
	ctx->dirListHead = ctx->directoryList;
}

/*
================
UI_LoadDemos

Loads demo list into uiInfo.
Uses UI_Alloc instead of stack allocation to avoid C6262.
================
*/
static void UI_LoadDemos(void)
{
	loadDemoContext_t* pLoadDemoContext = NULL;

	// Allocate context on heap instead of large stack object
	pLoadDemoContext = (loadDemoContext_t*)UI_Alloc(sizeof(loadDemoContext_t));
	if (pLoadDemoContext == NULL)
	{
		Com_Printf(S_COLOR_RED "UI_LoadDemos: failed to allocate loadDemoContext\n" S_COLOR_WHITE);
		return;
	}

	InitLoadDemoContext(pLoadDemoContext);

	uiInfo.demoCount = 0;
	uiInfo.loadedDemos = 0;
	memset(uiInfo.demoList, 0, sizeof(uiInfo.demoList));

	UI_LoadDemosInDirectory(pLoadDemoContext, DEMO_DIRECTORY);

	// UI_Alloc memory is not freed — UI memory is arena‑based and freed on UI restart
}

static qboolean UI_SetNextMap(int actual, int index)
{
	for (int i = actual + 1; i < uiInfo.mapCount; i++)
	{
		if (uiInfo.mapList[i].active)
		{
			Menu_SetFeederSelection(NULL, FEEDER_MAPS, index + 1, "skirmish");
			return qtrue;
		}
	}
	return qfalse;
}

static void UI_StartSkirmish(qboolean next)
{
	int i = 0;
	char buff[MAX_STRING_CHARS] = { 0 };

	int temp = trap->Cvar_VariableValue("g_gametype");
	trap->Cvar_Set("ui_gameType", va("%i", temp));

	if (next)
	{
		int actual = 0;
		const int index = trap->Cvar_VariableValue("ui_mapIndex");
		UI_MapCountByGameType(qtrue);
		UI_SelectedMap(index, &actual);
		if (UI_SetNextMap(actual, index))
		{
		}
		else
		{
			UI_GameType_HandleKey(0, 0, A_MOUSE1, qfalse);
			UI_MapCountByGameType(qtrue);
			Menu_SetFeederSelection(NULL, FEEDER_MAPS, 0, "skirmish");
		}
	}

	const int g = uiInfo.gameTypes[ui_gametype.integer].gtEnum;
	trap->Cvar_SetValue("g_gametype", g);
	trap->Cmd_ExecuteText(EXEC_APPEND,
		va("wait ; wait ; map %s\n", uiInfo.mapList[ui_currentMap.integer].mapLoadName));
	const float skill = trap->Cvar_VariableValue("g_spSkill");
	trap->Cvar_Set("ui_scoreMap", uiInfo.mapList[ui_currentMap.integer].mapName);

	int k = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));

	trap->Cvar_Set("ui_singlePlayerActive", "1");

	// set up sp overrides, will be replaced on postgame
	temp = trap->Cvar_VariableValue("capturelimit");
	trap->Cvar_Set("ui_saveCaptureLimit", va("%i", temp));
	temp = trap->Cvar_VariableValue("fraglimit");
	trap->Cvar_Set("ui_saveFragLimit", va("%i", temp));
	temp = trap->Cvar_VariableValue("duel_fraglimit");
	trap->Cvar_Set("ui_saveDuelLimit", va("%i", temp));

	UI_SetCapFragLimits(qfalse);

	temp = trap->Cvar_VariableValue("cg_drawTimer");
	trap->Cvar_Set("ui_drawTimer", va("%i", temp));
	temp = trap->Cvar_VariableValue("g_doWarmup");
	trap->Cvar_Set("ui_doWarmup", va("%i", temp));
	temp = trap->Cvar_VariableValue("g_friendlyFire");
	trap->Cvar_Set("ui_friendlyFire", va("%i", temp));
	temp = trap->Cvar_VariableValue("sv_maxClients");
	trap->Cvar_Set("ui_maxClients", va("%i", temp));
	temp = trap->Cvar_VariableValue("g_warmup");
	trap->Cvar_Set("ui_Warmup", va("%i", temp));
	temp = trap->Cvar_VariableValue("sv_pure");
	trap->Cvar_Set("ui_pure", va("%i", temp));

	trap->Cvar_Set("cg_cameraOrbit", "0");
	trap->Cvar_Set("cg_drawTimer", "1");
	trap->Cvar_Set("g_doWarmup", "1");
	trap->Cvar_Set("g_warmup", "15");
	trap->Cvar_Set("sv_pure", "0");
	trap->Cvar_Set("g_friendlyFire", "0");

	if (trap->Cvar_VariableValue("ui_recordSPDemo"))
	{
		Com_sprintf(buff, MAX_STRING_CHARS, "%s_%i", uiInfo.mapList[ui_currentMap.integer].mapLoadName, g);
		trap->Cvar_Set("ui_recordSPDemoName", buff);
	}

	int delay = 500;

	if (g == GT_DUEL || g == GT_POWERDUEL)
	{
		temp = uiInfo.mapList[ui_currentMap.integer].teamMembers * 2;
		trap->Cvar_Set("sv_maxClients", va("%d", temp));
		Com_sprintf(buff, sizeof buff, "wait ; addbot %s %f "", %i \n",
			uiInfo.mapList[ui_currentMap.integer].opponentName, skill, delay);
		trap->Cmd_ExecuteText(EXEC_APPEND, buff);
	}
	else if (g == GT_HOLOCRON || g == GT_JEDIMASTER)
	{
		temp = uiInfo.mapList[ui_currentMap.integer].teamMembers * 2;
		trap->Cvar_Set("sv_maxClients", va("%d", temp));
		for (i = 0; i < uiInfo.mapList[ui_currentMap.integer].teamMembers; i++)
		{
			Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s %i %s\n",
				UI_AIFromName(uiInfo.teamList[k].teamMembers[i]), skill, g == GT_HOLOCRON ? "" : "Blue",
				delay, uiInfo.teamList[k].teamMembers[i]);
			trap->Cmd_ExecuteText(EXEC_APPEND, buff);
			delay += 500;
		}
		k = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
		for (i = 0; i < uiInfo.mapList[ui_currentMap.integer].teamMembers - 1; i++)
		{
			Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s %i %s\n",
				UI_AIFromName(uiInfo.teamList[k].teamMembers[i]), skill, g == GT_HOLOCRON ? "" : "Red",
				delay, uiInfo.teamList[k].teamMembers[i]);
			trap->Cmd_ExecuteText(EXEC_APPEND, buff);
			delay += 500;
		}
	}
	else
	{
		temp = uiInfo.mapList[ui_currentMap.integer].teamMembers * 2;
		trap->Cvar_Set("sv_maxClients", va("%d", temp));
		for (i = 0; i < uiInfo.mapList[ui_currentMap.integer].teamMembers; i++)
		{
			Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s %i %s\n",
				UI_AIFromName(uiInfo.teamList[k].teamMembers[i]), skill, g == GT_FFA ? "" : "Blue", delay,
				uiInfo.teamList[k].teamMembers[i]);
			trap->Cmd_ExecuteText(EXEC_APPEND, buff);
			delay += 500;
		}
		k = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
		for (i = 0; i < uiInfo.mapList[ui_currentMap.integer].teamMembers - 1; i++)
		{
			Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s %i %s\n",
				UI_AIFromName(uiInfo.teamList[k].teamMembers[i]), skill, g == GT_FFA ? "" : "Red", delay,
				uiInfo.teamList[k].teamMembers[i]);
			trap->Cmd_ExecuteText(EXEC_APPEND, buff);
			delay += 500;
		}
	}
	if (g >= GT_TEAM)
	{
		trap->Cmd_ExecuteText(EXEC_APPEND, "wait 5; team Red\n");
	}
}

int gUISelectedMap = 0;

// If the game type is siege, hide the addbot button. I would have done a cvar text on that item,
// but it already had one on it.
static void UI_SetBotButton(void)
{
	const int gameType = trap->Cvar_VariableValue("g_gametype");

	const int server = trap->Cvar_VariableValue("sv_running");

	// If in siege or a client, don't show add bot button
	if (gameType == GT_SIEGE || server == 0) // If it's not siege, don't worry about it
	{
		const char* name = "addBot";
		menuDef_t* menu = Menu_GetFocused(); // Get current menu (either video or ingame video, I would assume)

		if (!menu)
		{
			return;
		}

		const itemDef_t* item = Menu_FindItemByName(menu, name);
		if (item)
		{
			Menu_ShowItemByName(menu, name, qfalse);
		}
	}
}

// Update the model cvar and everything is good.
static void UI_UpdateCharacterCvars(void)
{
	char skin[MAX_QPATH] = { 0 };
	char model[MAX_QPATH] = { 0 };
	char head[MAX_QPATH] = { 0 };
	char torso[MAX_QPATH] = { 0 };
	char legs[MAX_QPATH] = { 0 };

	trap->Cvar_VariableStringBuffer("ui_char_model", model, sizeof model);
	trap->Cvar_VariableStringBuffer("ui_char_skin_head", head, sizeof head);
	trap->Cvar_VariableStringBuffer("ui_char_skin_torso", torso, sizeof torso);
	trap->Cvar_VariableStringBuffer("ui_char_skin_legs", legs, sizeof legs);

	Com_sprintf(skin, sizeof skin, "%s/%s|%s|%s",
		model,
		head,
		torso,
		legs
	);

	trap->Cvar_Set("model", skin);

	trap->Cvar_Set("char_color_red", UI_Cvar_VariableString("ui_char_color_red"));
	trap->Cvar_Set("char_color_green", UI_Cvar_VariableString("ui_char_color_green"));
	trap->Cvar_Set("char_color_blue", UI_Cvar_VariableString("ui_char_color_blue"));
	trap->Cvar_Set("ui_selectedmodel_index", "-1");
}

static void UI_GetCharacterCvars(void)
{
	int i = 0;

	trap->Cvar_Set("ui_char_color_red", UI_Cvar_VariableString("char_color_red"));
	trap->Cvar_Set("ui_char_color_green", UI_Cvar_VariableString("char_color_green"));
	trap->Cvar_Set("ui_char_color_blue", UI_Cvar_VariableString("char_color_blue"));

	const char* model = UI_Cvar_VariableString("model");
	char* skin = strrchr(model, '/');
	if (skin && strchr(model, '|')) //we have a multipart custom jedi
	{
		char skinhead[MAX_QPATH] = { 0 };
		char skintorso[MAX_QPATH] = { 0 };
		char skinlower[MAX_QPATH] = { 0 };

		*skin = 0;
		skin++;
		//now get the the individual files

		//advance to second
		char* p2 = strchr(skin, '|');
		assert(p2);
		*p2 = 0;
		p2++;
		Q_strncpyz(skinhead, skin, sizeof skinhead);

		//advance to third
		skin = strchr(p2, '|');
		assert(skin);
		*skin = 0;
		skin++;
		Q_strncpyz(skintorso, p2, sizeof skintorso);

		Q_strncpyz(skinlower, skin, sizeof skinlower);

		trap->Cvar_Set("ui_char_model", model);
		trap->Cvar_Set("ui_char_skin_head", skinhead);
		trap->Cvar_Set("ui_char_skin_torso", skintorso);
		trap->Cvar_Set("ui_char_skin_legs", skinlower);

		for (i = 0; i < uiInfo.playerSpeciesCount; i++)
		{
			if (!Q_stricmp(model, uiInfo.playerSpecies[i].Name))
			{
				uiInfo.playerSpeciesIndex = i;
				break;
			}
		}
	}
	else
	{
		model = UI_Cvar_VariableString("ui_char_model");
		for (i = 0; i < uiInfo.playerSpeciesCount; i++)
		{
			if (!Q_stricmp(model, uiInfo.playerSpecies[i].Name))
			{
				uiInfo.playerSpeciesIndex = i;
				return; //FOUND IT, don't fall through
			}
		}
		//nope, didn't find it.
		uiInfo.playerSpeciesIndex = 0; //jic
		trap->Cvar_Set("ui_char_model", uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name);
		trap->Cvar_Set("ui_char_skin_head", "head_a1");
		trap->Cvar_Set("ui_char_skin_torso", "torso_a1");
		trap->Cvar_Set("ui_char_skin_legs", "lower_a1");
	}
}

static void UI_SetSiegeObjectiveGraphicPos(menuDef_t* menu, const char* itemName, const char* cvarName)
{
	const char* holdVal = NULL;
	char* hold_buf = NULL;

	itemDef_t* item = Menu_FindItemByName(menu, itemName);

	if (item)
	{
		char cvarBuf[1024] = { 0 };
		// get cvar data
		trap->Cvar_VariableStringBuffer(cvarName, cvarBuf, sizeof cvarBuf);

		hold_buf = cvarBuf;
		if (String_Parse(&hold_buf, &holdVal))
		{
			item->window.rectClient.x = atof(holdVal);
			if (String_Parse(&hold_buf, &holdVal))
			{
				item->window.rectClient.y = atof(holdVal);
				if (String_Parse(&hold_buf, &holdVal))
				{
					item->window.rectClient.w = atof(holdVal);
					if (String_Parse(&hold_buf, &holdVal))
					{
						item->window.rectClient.h = atof(holdVal);

						item->window.rect.x = item->window.rectClient.x;
						item->window.rect.y = item->window.rectClient.y;

						item->window.rect.w = item->window.rectClient.w;
						item->window.rect.h = item->window.rectClient.h;
					}
				}
			}
		}
	}
}

static void UI_FindCurrentSiegeTeamClass(void)
{
	const int myTeam = (int)trap->Cvar_VariableValue("ui_myteam");
	char* itemname = NULL;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (myTeam != TEAM_RED && myTeam != TEAM_BLUE)
	{
		return;
	}

	// If the player is on a team,
	if (myTeam == TEAM_RED)
	{
		itemDef_t* item = Menu_FindItemByName(menu, "onteam1");
		if (item)
		{
			Item_RunScript(item, item->action);
		}
	}
	else if (myTeam == TEAM_BLUE)
	{
		itemDef_t* item = Menu_FindItemByName(menu, "onteam2");
		if (item)
		{
			Item_RunScript(item, item->action);
		}
	}

	const int baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

	// Find correct class button and activate it.
	switch (baseClass)
	{
	case SPC_INFANTRY:
		itemname = "class1_button";
		break;
	case SPC_HEAVY_WEAPONS:
		itemname = "class2_button";
		break;
	case SPC_DEMOLITIONIST:
		itemname = "class3_button";
		break;
	case SPC_VANGUARD:
		itemname = "class4_button";
		break;
	case SPC_SUPPORT:
		itemname = "class5_button";
		break;
	case SPC_JEDI:
		itemname = "class6_button";
		break;
	default:
		return;
	}

	itemDef_t* item = Menu_FindItemByName(menu, itemname);
	if (item)
	{
		Item_RunScript(item, item->action);
	}
}

static void UI_UpdateSiegeObjectiveGraphics(void)
{
	int teamI = 0, objI = 0;

	menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// Hiding a bunch of fields because the opening section of the siege menu was getting too long
	Menu_ShowGroup(menu, "class_button", qfalse);
	Menu_ShowGroup(menu, "class_count", qfalse);
	Menu_ShowGroup(menu, "feeders", qfalse);
	Menu_ShowGroup(menu, "classdescription", qfalse);
	Menu_ShowGroup(menu, "minidesc", qfalse);
	Menu_ShowGroup(menu, "obj_longdesc", qfalse);
	Menu_ShowGroup(menu, "objective_pic", qfalse);
	Menu_ShowGroup(menu, "stats", qfalse);
	Menu_ShowGroup(menu, "forcepowerlevel", qfalse);

	// Get objective icons for each team
	for (teamI = 1; teamI < 3; teamI++)
	{
		for (objI = 1; objI < 8; objI++)
		{
			Menu_SetItemBackground(menu, va("tm%i_icon%i", teamI, objI),
				va("*team%i_objective%i_mapicon", teamI, objI));
			Menu_SetItemBackground(menu, va("tm%i_l_icon%i", teamI, objI),
				va("*team%i_objective%i_mapicon", teamI, objI));
		}
	}

	// Now get their placement on the map
	for (teamI = 1; teamI < 3; teamI++)
	{
		for (objI = 1; objI < 8; objI++)
		{
			UI_SetSiegeObjectiveGraphicPos(menu, va("tm%i_icon%i", teamI, objI),
				va("team%i_objective%i_mappos", teamI, objI));
		}
	}
}

saber_colors_t TranslateSaberColor(const char* name);

// the saber builder (below)
static customSaberInfo_t* UI_CustomSaberByName(const char* saberName);
static void UI_CustomSaberParts(const int saberNum, char* out, const int outSize);

static void UI_UpdateSaberCvars(void)
{
	trap->Cvar_Set("saber1", UI_Cvar_VariableString("ui_saber"));
	trap->Cvar_Set("saber2", UI_Cvar_VariableString("ui_saber2"));

	{// the saber builder: a built hilt's parts go in the userinfo (saber1_skin / saber2_skin)
		char parts[MAX_QPATH] = { 0 };
		UI_CustomSaberParts(0, parts, sizeof parts);
		trap->Cvar_Set("saber1_skin", UI_CustomSaberByName(UI_Cvar_VariableString("ui_saber")) ? parts : "");
		UI_CustomSaberParts(1, parts, sizeof parts);
		trap->Cvar_Set("saber2_skin", UI_CustomSaberByName(UI_Cvar_VariableString("ui_saber2")) ? parts : "");
	}

	saber_colors_t colorI = TranslateSaberColor(UI_Cvar_VariableString("ui_saber_color"));
	trap->Cvar_Set("color1", va("%d", colorI));
	trap->Cvar_Set("g_saber_color", UI_Cvar_VariableString("ui_saber_color"));

	colorI = TranslateSaberColor(UI_Cvar_VariableString("ui_saber2_color"));
	trap->Cvar_Set("color2", va("%d", colorI));
	trap->Cvar_Set("g_saber2_color", UI_Cvar_VariableString("ui_saber2_color"));
}

// More hard coded goodness for the menus.
static void UI_SetSaberBoxesandHilts(void)
{
	qboolean getBig = qfalse;
	char sType[MAX_QPATH] = { 0 };

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu (either video or ingame video, I would assume)

	if (!menu)
	{
		return;
	}

	trap->Cvar_VariableStringBuffer("ui_saber_type", sType, sizeof sType);

	if (Q_stricmp("dual", sType) != 0)
	{
		getBig = qtrue;
	}

	else if (Q_stricmp("staff", sType) != 0)
	{
		getBig = qtrue;
	}

	if (!getBig)
	{
		return;
	}

	itemDef_t* item = Menu_FindItemByName(menu, "box2middle");

	if (item)
	{
		item->window.rect.x = 212;
		item->window.rect.y = 126;
		item->window.rect.w = 219;
		item->window.rect.h = 44;
	}

	item = Menu_FindItemByName(menu, "box2bottom");

	if (item)
	{
		item->window.rect.x = 212;
		item->window.rect.y = 170;
		item->window.rect.w = 219;
		item->window.rect.h = 60;
	}

	item = Menu_FindItemByName(menu, "box3middle");

	if (item)
	{
		item->window.rect.x = 418;
		item->window.rect.y = 126;
		item->window.rect.w = 219;
		item->window.rect.h = 44;
	}

	item = Menu_FindItemByName(menu, "box3bottom");

	if (item)
	{
		item->window.rect.x = 418;
		item->window.rect.y = 170;
		item->window.rect.w = 219;
		item->window.rect.h = 60;
	}
}

extern qboolean UI_SaberSkinForSaber(const char* saber_name, char* saberSkin);
extern qboolean ItemParse_asset_model_go(itemDef_t* item, const char* name, int* runTimeLength);
extern qboolean ItemParse_model_g2skin_go(itemDef_t* item, const char* skinName);
#endif

// ------------------------------------------------------------------------------------------------------------------
// The saber builder (from JA Enhanced): ext_data/sabers/*.csab list hilts built from part skins
// (models/weapons2/<folder>/<root><n>.skin, each with an icon_<root><n> image). The saber_custom / saber_custom2 popups
// pick one skin per part (ui_saber_skin1-5 / ui_saber2_skin1-5); "updatesabercvars" sends them as the userinfo
// saber1_skin / saber2_skin ("p1|p2|p3|p4|p5"), and every client's cgame and the menu preview use
// "models/weapons2/<folder>/|_|p1|p2|p3|p4|p5" as the hilt's skin (the renderer puts the parts together).
// ------------------------------------------------------------------------------------------------------------------
static customSaberInfo_t* UI_CustomSaberByName(const char* saberName)
{
	if (!saberName || !saberName[0] || !uiInfo.customSabers)
	{
		return NULL;
	}
	for (int i = 0; i < uiInfo.customSabersCount; i++)
	{
		if (uiInfo.customSabers[i].SaberName[0] && !Q_stricmp(uiInfo.customSabers[i].SaberName, saberName))
		{
			return &uiInfo.customSabers[i];
		}
	}
	return NULL;
}

// a part list's feeder: which saber (0 / 1), which part (0-4), and the built saber it lists (nullptr: none)
static customSaberInfo_t* UI_CustomSaberForFeeder(const float feederID, int* saberNum, int* part)
{
	const int id = (int)(feederID);
	if (id >= FEEDER_SABER_SKIN_1 && id <= FEEDER_SABER_SKIN_5)
	{
		*saberNum = 0;
		*part = id - FEEDER_SABER_SKIN_1;
	}
	else if (id >= FEEDER_SABER2_SKIN_1 && id <= FEEDER_SABER2_SKIN_5)
	{
		*saberNum = 1;
		*part = id - FEEDER_SABER2_SKIN_1;
	}
	else
	{
		return NULL;
	}
	const int idx = *saberNum ? uiInfo.customSabers2Index : uiInfo.customSabersIndex;
	if (!uiInfo.customSabers || idx < 0 || idx >= uiInfo.customSabersCount)
	{
		return NULL;
	}
	return &uiInfo.customSabers[idx];
}

static void UI_CustomSaberPartCvar(const int saberNum, const int part, char* out, const int outSize)
{
	Com_sprintf(out, outSize, "ui_saber%s_skin%d", saberNum ? "2" : "", part + 1);
}

#ifdef SP_GAME
// the menu preview's skin for a built saber; qfalse: not a built saber
qboolean UI_CustomSaberSkin(const char* saberName, char* saberSkin, const int saberNum)
{
	if (!UI_CustomSaberByName(saberName))
	{
		return qfalse;
	}
	char skinRoot[MAX_QPATH];
	if (!UI_SaberModelForSaber(saberName, skinRoot))
	{
		return qfalse;
	}
	int l = static_cast<int>(strlen(skinRoot));
	while (l > 0 && skinRoot[l] != '/')
	{// back to the hilt's folder
		l--;
	}
	if (skinRoot[l] != '/')
	{
		return qfalse;
	}
	skinRoot[l + 1] = 0;
	Q_strcat(skinRoot, sizeof skinRoot, "|_");
	for (int part = 0; part < MAX_CUSTOM_SABER_PARTS; part++)
	{
		char cvarName[32];
		UI_CustomSaberPartCvar(saberNum, part, cvarName, sizeof cvarName);
		Q_strcat(skinRoot, sizeof skinRoot, "|");
		Q_strcat(skinRoot, sizeof skinRoot, Cvar_VariableString(cvarName));
	}
	Q_strncpyz(saberSkin, skinRoot, MAX_QPATH);
	return qtrue;
}
#else
// the parts of a built saber as "p1|p2|p3|p4|p5" (the userinfo saber1_skin / saber2_skin)
static void UI_CustomSaberParts(const int saberNum, char* out, const int outSize)
{
	out[0] = 0;
	for (int part = 0; part < MAX_CUSTOM_SABER_PARTS; part++)
	{
		char cvarName[32] = { 0 };
		UI_CustomSaberPartCvar(saberNum, part, cvarName, sizeof cvarName);
		if (part)
		{
			Q_strcat(out, outSize, "|");
		}
		Q_strcat(out, outSize, UI_Cvar_VariableString(cvarName));
	}
}

// the menu preview's skin for a built saber; qfalse: not a built saber
qboolean UI_CustomSaberSkin(const char* saberName, char* saberSkin, const int saberNum)
{
	char skinRoot[MAX_QPATH] = { 0 };
	char cvarName[MAX_QPATH] = { 0 };

	if (!UI_CustomSaberByName(saberName) || !UI_SaberModelForSaber(saberName, skinRoot))
	{
		return qfalse;
	}
	UI_CustomSaberParts(saberNum, cvarName, sizeof cvarName);
	return BG_SaberBuiltSkin(saberName, skinRoot, cvarName, saberSkin, MAX_QPATH);
}
#endif

// the built saber this menu edits: every part cvar set to one of its skins (the first if it isn't one of them), the
// part lists' cursors on them, and their titles / descriptions; qfalse: the saber isn't a built one
static qboolean UI_CustomSaberSetup(const int saberNum)
{
#ifdef SP_GAME
	char model[MAX_QPATH];
	DC->getCVarString(saberNum ? "ui_saber2" : "ui_saber", model, sizeof model);
#else
	char model[MAX_QPATH] = { 0 };
	trap->Cvar_VariableStringBuffer(saberNum ? "ui_saber2" : "ui_saber", model, sizeof model);
#endif
	customSaberInfo_t* saber = UI_CustomSaberByName(model);
	if (!saber)
	{
		return qfalse;
	}
	const int idx = (int)(saber - uiInfo.customSabers);
	if (saberNum)
	{
		uiInfo.customSabers2Index = idx;
	}
	else
	{
		uiInfo.customSabersIndex = idx;
	}

	const menuDef_t* menu = Menu_GetFocused();
	for (int part = 0; part < MAX_CUSTOM_SABER_PARTS; part++)
	{
#ifdef SP_GAME
		const saberPartSkin_t* skins = &saber->Skin[part];
		char cvarName[32];
		UI_CustomSaberPartCvar(saberNum, part, cvarName, sizeof cvarName);
		const char* current = Cvar_VariableString(cvarName);
		int cursor = -1;
#else
		saberPartSkin_t* skins = &saber->Skin[part];
		char cvarName[32] = { 0 };
		char current[MAX_QPATH] = { 0 };
		int cursor = -1;

		UI_CustomSaberPartCvar(saberNum, part, cvarName, sizeof cvarName);
		trap->Cvar_VariableStringBuffer(cvarName, current, sizeof current);
#endif
		for (int i = 0; i < skins->count; i++)
		{
			if (!Q_stricmp(skins->skins[i].name, current))
			{
				cursor = i;
				break;
			}
		}
		if (cursor < 0)
		{
			cursor = 0;
#ifdef SP_GAME
			Cvar_Set(cvarName, skins->count > 0 ? skins->skins[0].name : "");
#else
			trap->Cvar_Set(cvarName, skins->count > 0 ? skins->skins[0].name : "");
#endif
		}
		if (!menu)
		{
			continue;
		}
		itemDef_t* item = Menu_FindItemByName(menu, va("skin%dlistbox", part + 1));
		if (item)
		{
			item->cursorPos = cursor;
#ifdef SP_GAME
			if (item->typeData)
			{
				static_cast<listBoxDef_t*>(item->typeData)->cursorPos = cursor;
#else
			if (item->type == ITEM_TYPE_LISTBOX && item->typeData.listbox)
			{
				item->typeData.listbox->cursorPos = cursor;
#endif
			}
			item->descText = saber->Skin[part].desc;
		}
		item = Menu_FindItemByName(menu, va("skin%dbut", part + 1));
		if (item)
		{
			item->text = saber->Skin[part].name;
			item->descText = saber->Skin[part].desc;
		}
	}
	return qtrue;
}

#ifdef SP_GAME
// the saber menu's hilt lists (hiltbut, hiltbut2: single hilts; hiltbut_staves: staffs) get the built sabers too
static void UI_CorrectSaberList()
{
	const menuDef_t* menu = Menu_GetFocused();
	if (!menu || !uiInfo.customSabers)
	{
		return;
	}
	const char* lists[] = { "hiltbut", "hiltbut2", "hiltbut_staves" };
	for (int l = 0; l < 3; l++)
	{
		itemDef_t* item = Menu_FindItemByName(menu, lists[l]);
		if (!item || item->type != ITEM_TYPE_MULTI || !item->typeData)
		{
			continue;
		}
		const qboolean staffList = l == 2 ? qtrue : qfalse;
		multiDef_t* multiPtr = static_cast<multiDef_t*>(item->typeData);
		for (int i = 0; i < uiInfo.customSabersCount && multiPtr->count < MAX_MULTI_CVARS; i++)
		{
			const customSaberInfo_t* saber = &uiInfo.customSabers[i];
			if (saber->isStaff != staffList)
			{
				continue;
			}
			qboolean listed = qfalse;
			for (int j = 0; j < multiPtr->count; j++)
			{
				if (multiPtr->cvarStr[j] && !Q_stricmp(multiPtr->cvarStr[j], saber->SaberName))
				{
					listed = qtrue;
					break;
				}
			}
			if (!listed)
			{
				multiPtr->cvarList[multiPtr->count] = saber->SaberLongName[0] ? saber->SaberLongName : saber->SaberName;
				multiPtr->cvarStr[multiPtr->count] = saber->SaberName;
				multiPtr->count++;
			}
		}
	}
}

// .csab: <saberName> { saberlongname "..." foldername <folder> skin1-5 <root> skin1-5name/desc "..." isStaff 0/1 }
static qboolean UI_ParseCustomSaberData(const char* buf, customSaberInfo_t& saber)
{
	const char* p = buf;
	COM_BeginParseSession();
#else
static qboolean UI_ParseCustomSaberData(const char* buf, customSaberInfo_t* saber)
{
	const char* p = buf;
	COM_BeginParseSession("csab");
#endif

	const char* token = COM_ParseExt(&p, qtrue);
	if (!token[0])
	{
#ifdef SP_GAME
		COM_EndParseSession();
		return qfalse;
	}
	Q_strncpyz(saber.SaberName, token, sizeof saber.SaberName);
#else
		return qfalse;
	}
	Q_strncpyz(saber->SaberName, token, sizeof saber->SaberName);
#endif

	token = COM_ParseExt(&p, qtrue);
	if (token[0] != '{')
	{
#ifdef SP_GAME
		COM_EndParseSession();
#endif
		return qfalse;
	}
	token = COM_ParseExt(&p, qtrue);
	while (token[0] != '}')
	{
#ifdef SP_GAME
		if (!token[0])
		{
			COM_EndParseSession();
			return qfalse;
		}
		char key[32];
#else
		char key[32] = { 0 };

		if (!token[0])
		{
			return qfalse;
		}
#endif
		Q_strncpyz(key, token, sizeof key);
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
#ifdef SP_GAME
			COM_EndParseSession();
#endif
			return qfalse;
		}
		if (!Q_stricmp(key, "saberlongname"))
		{
#ifdef SP_GAME
			Q_strncpyz(saber.SaberLongName, token, sizeof saber.SaberLongName);
		}
		else if (!Q_stricmp(key, "foldername"))
		{
			Q_strncpyz(saber.FolderName, token, sizeof saber.FolderName);
		}
		else if (!Q_stricmp(key, "isStaff"))
		{
			saber.isStaff = atoi(token) ? qtrue : qfalse;
#else
			Q_strncpyz(saber->SaberLongName, token, sizeof saber->SaberLongName);
		}
		else if (!Q_stricmp(key, "foldername"))
		{
			Q_strncpyz(saber->FolderName, token, sizeof saber->FolderName);
		}
		else if (!Q_stricmp(key, "isStaff"))
		{
			saber->isStaff = atoi(token) ? qtrue : qfalse;
#endif
		}
		else if (!Q_stricmpn(key, "skin", 4) && key[4] >= '1' && key[4] <= '5')
		{
#ifdef SP_GAME
			saberPartSkin_t& part = saber.Skin[key[4] - '1'];
#else
			saberPartSkin_t* part = &saber->Skin[key[4] - '1'];
#endif
			if (!key[5])
			{// skinN <root>: its skins are <root>_*.skin
#ifdef SP_GAME
				Q_strncpyz(part.root, token, sizeof part.root - 1);
				Q_strcat(part.root, sizeof part.root, "_");
			}
			else if (!Q_stricmp(&key[5], "name"))
			{
				Q_strncpyz(part.name, token, sizeof part.name);
			}
			else if (!Q_stricmp(&key[5], "desc"))
			{
				Q_strncpyz(part.desc, token, sizeof part.desc);
			}
		}
		token = COM_ParseExt(&p, qtrue);
	}
	COM_EndParseSession();
	return saber.FolderName[0] ? qtrue : qfalse;
#else
				Q_strncpyz(part->root, token, sizeof part->root - 1);
				Q_strcat(part->root, sizeof part->root, "_");
			}
			else if (!Q_stricmp(&key[5], "name"))
			{
				Q_strncpyz(part->name, token, sizeof part->name);
			}
			else if (!Q_stricmp(&key[5], "desc"))
			{
				Q_strncpyz(part->desc, token, sizeof part->desc);
			}
		}
		token = COM_ParseExt(&p, qtrue);
	}
	return saber->FolderName[0] ? qtrue : qfalse;
#endif
}

static void UI_FreeCustomSaber(customSaberInfo_t* saber)
{
#ifdef SP_GAME
	for (auto& part : saber->Skin)
	{
#else
	for (int part = 0; part < MAX_CUSTOM_SABER_PARTS; part++)
	{
#endif
#pragma warning(suppress: 6001) // false positive: each saber is memset to 0 before it is filled (UI_BuildCustomSaber_List)
#ifdef SP_GAME
		free(part.skins);
#else
		free(saber->Skin[part].skins);
#endif
	}
	memset(saber, 0, sizeof(customSaberInfo_t));
}

#ifdef SP_GAME
void UI_FreeAllCustomSabers()
{
#else
void UI_FreeAllCustomSabers(void)
{
#endif
	for (int i = 0; i < uiInfo.customSabersCount; i++)
	{
		UI_FreeCustomSaber(&uiInfo.customSabers[i]);
	}
	free(uiInfo.customSabers);
	uiInfo.customSabers = NULL;
	uiInfo.customSabersCount = 0;
	uiInfo.customSabersMax = 0;
	uiInfo.customSabersIndex = 0;
	uiInfo.customSabers2Index = 0;
}

static qboolean UI_CustomSaberIconExists(const char* folder, const char* skinName)
{
#ifdef SP_GAME
	const char* exts[] = { "jpg", "png", "tga" };
	for (const auto ext : exts)
	{
		fileHandle_t f = 0;
		ui.FS_FOpenFile(va("models/weapons2/%s/icon_%s.%s", folder, skinName, ext), &f, FS_READ);
		if (f)
		{
			ui.FS_FCloseFile(f);
			return qtrue;
		}
	}
	return qfalse;
}

static void UI_BuildCustomSaber_List()
{
#else
	static const char* exts[] = { "jpg", "png", "tga" };
	for (int i = 0; i < (int)ARRAY_LEN(exts); i++)
	{
		fileHandle_t f = 0;
		trap->FS_Open(va("models/weapons2/%s/icon_%s.%s", folder, skinName, exts[i]), &f, FS_READ);
		if (f)
		{
			trap->FS_Close(f);
			return qtrue;
		}
	}
	return qfalse;
}

static void UI_BuildCustomSaber_List(void)
{
	static char csabList[2048];
	static char buffer[4096];
	static char filelist[4096];
#endif
	UI_FreeAllCustomSabers();
	uiInfo.customSabersMax = 8;
	uiInfo.customSabers = (customSaberInfo_t*)(malloc(uiInfo.customSabersMax * sizeof(customSaberInfo_t)));
	if (!uiInfo.customSabers)
	{
		uiInfo.customSabersMax = 0;
		return;
	}

#ifdef SP_GAME
	char csabList[2048];
	const int fileCnt = ui.FS_GetFileList("ext_data/sabers", ".csab", csabList, sizeof csabList);
#else
	const int fileCnt = trap->FS_GetFileList("ext_data/sabers", ".csab", csabList, sizeof csabList);
#endif
	const char* holdChar = csabList;
	for (int i = 0; i < fileCnt; i++, holdChar += strlen(holdChar) + 1)
	{
		fileHandle_t f = 0;
#ifdef SP_GAME
		const int len = ui.FS_FOpenFile(va("ext_data/sabers/%s", holdChar), &f, FS_READ);
		if (len <= 0 || !f)
		{
			if (f)
			{
				ui.FS_FCloseFile(f);
			}
			continue;
		}
		static char buffer[4096];
		const int readLen = len < static_cast<int>(sizeof buffer) - 1 ? len : static_cast<int>(sizeof buffer) - 1;
		ui.FS_Read(buffer, readLen, f);
		ui.FS_FCloseFile(f);
#else
		const int len = trap->FS_Open(va("ext_data/sabers/%s", holdChar), &f, FS_READ);
		if (len <= 0 || !f)
		{
			if (f)
			{
				trap->FS_Close(f);
			}
			continue;
		}
		const int readLen = len < (int)sizeof buffer - 1 ? len : (int)sizeof buffer - 1;
		trap->FS_Read(buffer, readLen, f);
		trap->FS_Close(f);
#endif
		buffer[readLen] = 0;

		if (uiInfo.customSabersCount >= uiInfo.customSabersMax)
		{
			void* newPtr = realloc(uiInfo.customSabers, (size_t)(uiInfo.customSabersMax) * 2 * sizeof(customSaberInfo_t));
			if (!newPtr)
			{
				break;
			}
			uiInfo.customSabers = (customSaberInfo_t*)(newPtr);
			uiInfo.customSabersMax *= 2;
		}
		customSaberInfo_t* saber = &uiInfo.customSabers[uiInfo.customSabersCount];
		memset(saber, 0, sizeof(customSaberInfo_t));
#ifdef SP_GAME
		if (!UI_ParseCustomSaberData(buffer, *saber))
		{
#else
		if (!UI_ParseCustomSaberData(buffer, saber))
		{
#endif
			Com_Printf("UI_BuildCustomSaber_List: error parsing file: %s\n", holdChar);
#ifdef SP_GAME
			continue;
		}

		// its part skins: <root><n>.skin with an icon
		char filelist[4096];
		const int numfiles = ui.FS_GetFileList(va("models/weapons2/%s", saber->FolderName), ".skin", filelist, sizeof filelist);
#else
			UI_FreeCustomSaber(saber);
			continue;
		}

		// its part skins: <root><n>.skin with an icon
		const int numfiles = trap->FS_GetFileList(va("models/weapons2/%s", saber->FolderName), ".skin", filelist,
			sizeof filelist);
#endif
		const char* fileptr = filelist;
		int partsFound = 0;
#ifndef SP_GAME
		int partsWanted = 0;
#endif
		for (int j = 0; j < numfiles; j++, fileptr += strlen(fileptr) + 1)
		{
#ifdef SP_GAME
			char skinName[64];
#else
			char skinName[64] = { 0 };
#endif
			COM_StripExtension(fileptr, skinName, sizeof skinName);
			for (int part = 0; part < MAX_CUSTOM_SABER_PARTS; part++)
			{
#ifdef SP_GAME
				saberPartSkin_t& skins = saber->Skin[part];
				if (!skins.root[0] || Q_stricmpn(skinName, skins.root, static_cast<int>(strlen(skins.root))))
				{
					continue;
				}
				if (!UI_CustomSaberIconExists(saber->FolderName, skinName))
				{
					break;
				}
				if (skins.count >= skins.max)
				{
					const int newMax = skins.max ? skins.max * 2 : 8;
					void* newPtr = realloc(skins.skins, newMax * sizeof(skinName_t));
					if (!newPtr)
					{
						break;
					}
					skins.skins = static_cast<skinName_t*>(newPtr);
					memset(skins.skins + skins.max, 0, (static_cast<size_t>(newMax) - skins.max) * sizeof(skinName_t)); // the new entries start cleared
					skins.max = newMax;
				}
				if (skins.count >= skins.max)
				{
#else
				saberPartSkin_t* skins = &saber->Skin[part];
				if (!skins->root[0] || Q_stricmpn(skinName, skins->root, (int)strlen(skins->root)))
				{
					continue;
				}
				if (strlen(skinName) >= SKIN_LENGTH || !UI_CustomSaberIconExists(saber->FolderName, skinName))
				{
					break;
				}
				if (skins->count >= skins->max)
				{
					const int newMax = skins->max ? skins->max * 2 : 8;
					void* newPtr = realloc(skins->skins, newMax * sizeof(skinName_t));
					if (!newPtr)
					{
						break;
					}
					skins->skins = (skinName_t*)newPtr;
					memset(skins->skins + skins->max, 0, ((size_t)newMax - skins->max) * sizeof(skinName_t)); // the new entries start cleared
					skins->max = newMax;
				}
				if (skins->count >= skins->max)
				{
#endif
					break; // (cannot happen: grown above; tells the analyser the index is in range)
				}
#ifdef SP_GAME
				Q_strncpyz(skins.skins[skins.count++].name, skinName, SKIN_LENGTH);
				partsFound |= 1 << part;
				break;
			}
		}
		int partsWanted = 0;
#else
				Q_strncpyz(skins->skins[skins->count++].name, skinName, SKIN_LENGTH);
				partsFound |= 1 << part;
				break;
			}
		}
#endif
		for (int part = 0; part < MAX_CUSTOM_SABER_PARTS; part++)
		{
			if (saber->Skin[part].root[0])
			{
				partsWanted |= 1 << part;
			}
		}
		if (!partsWanted || partsFound != partsWanted)
		{// a part without any skins: skip this hilt
			Com_Printf("UI_BuildCustomSaber_List: %s has a part without skins, skipped\n", holdChar);
			UI_FreeCustomSaber(saber);
			continue;
		}
		uiInfo.customSabersCount++;
	}
}

#ifdef SP_GAME
static const char* UI_FeederItemText(const float feederID, const int index, const int column, qhandle_t* handle)
{
	*handle = -1;

	if (feederID >= FEEDER_SABER_SKIN_1 && feederID <= FEEDER_SABER2_SKIN_5)
	{// the saber builder's part lists
		int saberNum = 0, part = 0;
		const customSaberInfo_t* saber = UI_CustomSaberForFeeder(feederID, &saberNum, &part);
		if (saber && index >= 0 && index < saber->Skin[part].count)
		{
			*handle = ui.R_RegisterShaderNoMip(va("models/weapons2/%s/icon_%s", saber->FolderName, saber->Skin[part].skins[index].name));
			return saber->Skin[part].skins[index].name;
		}
		return "";
	}

	if (feederID == FEEDER_SAVEGAMES)
	{
		if (column == 0)
		{
			return s_savedata[index].currentSaveFileComments;
		}
		return s_savedata[index].currentSaveFileDateTimeString;
	}
	if (feederID == FEEDER_MOVES)
	{
		return datapadMoveData[uiInfo.movesTitleIndex][index].title;
	}
	if (feederID == FEEDER_MOVES_TITLES)
	{
		return datapadMoveTitleData[index];
	}
	if (feederID == FEEDER_PLAYER_SPECIES)
	{
		if (index >= 0 && index < uiInfo.playerSpeciesCount)
		{
			return uiInfo.playerSpecies[index].Name;
		}
	}
	else if (feederID == FEEDER_LANGUAGES)
	{
		return SE_GetLanguageName(index);
	}
	else if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			*handle = ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].
				name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			*handle = ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].
				name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			*handle = ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name;
		}
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			*handle = ui.R_RegisterShaderNoMip(uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader);
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader;
		}
	}
	else if (feederID == FEEDER_MODS)
	{
		if (index >= 0 && index < uiInfo.modCount)
		{
			if (uiInfo.modList[index].modDescr && *uiInfo.modList[index].modDescr)
			{
				return uiInfo.modList[index].modDescr;
			}
			return uiInfo.modList[index].modName;
		}
	}

	return "";
}

static qhandle_t UI_FeederItemImage(const float feederID, const int index)
{
	if (feederID >= FEEDER_SABER_SKIN_1 && feederID <= FEEDER_SABER2_SKIN_5)
	{// the saber builder's part icons
		int saberNum = 0, part = 0;
		const customSaberInfo_t* saber = UI_CustomSaberForFeeder(feederID, &saberNum, &part);
		if (saber && index >= 0 && index < saber->Skin[part].count)
		{
			return ui.R_RegisterShaderNoMip(va("models/weapons2/%s/icon_%s", saber->FolderName, saber->Skin[part].skins[index].name));
		}
		return 0;
	}
	if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			//return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadIcons[index];
			return ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name));
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			//return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoIcons[index];
			return ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name));
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			//return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegIcons[index];
			return ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name));
		}
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			return ui.R_RegisterShaderNoMip(uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader);
		}
	}
	/*	else if (feederID == FEEDER_ALLMAPS || feederID == FEEDER_MAPS)
		{
			int actual;
			UI_SelectedMap(index, &actual);
			index = actual;
			if (index >= 0 && index < uiInfo.mapCount)
			{
				if (uiInfo.mapList[index].levelShot == -1)
				{
					uiInfo.mapList[index].levelShot = trap_R_RegisterShaderNoMip(uiInfo.mapList[index].imageName);
				}
				return uiInfo.mapList[index].levelShot;
			}
		}
	*/
	return 0;
}

/*
=================
CreateNextSaveName
=================
*/
static int CreateNextSaveName(char* fileName)
{
	// Loop through all the save games and look for the first open name
	for (int i = 0; i < MAX_SAVELOADFILES; i++)
	{
		if (com_outcast && com_outcast->integer == 0) //playing academy
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_Academy_%02d", i);
		}
		else if (com_outcast && com_outcast->integer == 1) //playing outcast
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_Outcast_%02d", i);
		}
		else if (com_outcast && com_outcast->integer == 2) //playing creative
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_Creative_%02d", i);
		}
		else if (com_outcast && com_outcast->integer == 3) //playing yav
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_Yav_%02d", i);
		}
		else if (com_outcast && com_outcast->integer == 4) //playing darkforces
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_Darkforces_%02d", i);
		}
		else if (com_outcast && com_outcast->integer == 5) //playing kotor
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_Kotor_%02d", i);
		}
		else if (com_outcast && com_outcast->integer == 6) //playing survival
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_Survival_%02d", i);
		}
		else if (com_outcast && com_outcast->integer == 7) //playing nina
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_Nina_%02d", i);
		}
		else if (com_outcast && com_outcast->integer == 8) //playing veng
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_Veng_%02d", i);
		}
		else
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "jedi_%02d", i);
		}

		if (!ui.SG_GetSaveGameComment(fileName, nullptr, nullptr))
		{
			return qtrue;
		}
	}

	return qfalse;
}

/*
===============
UI_DeferMenuScript

Return true if the menu script should be deferred for later
===============
*/
static qboolean UI_DeferMenuScript(const char** args)
{
#else
/*
===============
UI_DeferMenuScript

Return true if the menu script should be deferred for later
===============
*/
static qboolean UI_DeferMenuScript(char** args)
{
#endif
	const char* name = NULL;

	// Whats the reason for being deferred?
	if (!String_Parse(args, &name))
	{
		return qfalse;
	}

	// Handle the custom cases
	if (!Q_stricmp(name, "VideoSetup"))
	{
		const char* warningMenuName = NULL;

		// No warning menu specified
		if (!String_Parse(args, &warningMenuName))
		{
			return qfalse;
		}

		// Defer if the video options were modified
#ifdef SP_GAME
		const qboolean deferred = Cvar_VariableIntegerValue("ui_r_modified") ? qtrue : qfalse;
#else
		const qboolean deferred = trap->Cvar_VariableValue("ui_r_modified") ? qtrue : qfalse;
#endif

		if (deferred)
		{
			// Open the warning menu
			Menus_OpenByName(warningMenuName);
		}

		return deferred;
	}

#ifdef SP_GAME
	return qfalse;
}

/*
===============
UI_RunMenuScript
===============
*/
static qboolean UI_RunMenuScript(const char** args)
{
	const char* name = nullptr, * name2 = nullptr, * mapName = nullptr, * menuName = nullptr, * warningMenuName = nullptr;

	if (String_Parse(args, &name))
	{
		if (UI_Pazaak_Script(name, args))
		{
			return qtrue; // pzk_*
		}
		if (Q_stricmp(name, "resetdefaults") == 0)
		{
			UI_ResetDefaults();
		}
		else if (Q_stricmp(name, "saveControls") == 0)
		{
			Controls_SetConfig();
		}
		else if (Q_stricmp(name, "loadControls") == 0)
		{
			Controls_GetConfig();
		}
		else if (Q_stricmp(name, "clearError") == 0)
		{
			Cvar_Set("com_errorMessage", "");
		}
		else if (Q_stricmp(name, "ReadSaveDirectory") == 0)
		{
			s_savegame.saveFileCnt = -1; //force a refresh at drawtime
			//			ReadSaveDirectory();
		}
		else if (Q_stricmp(name, "loadAuto") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "load auto\n"); //load game menu
		}
		else if (Q_stricmp(name, "loadgame") == 0)
		{
			if (s_savedata[s_savegame.currentLine].currentSaveFileName) // && (*s_file_desc_field.field.buffer))
			{
				Menus_CloseAll();
				ui.Cmd_ExecuteText(EXEC_APPEND,
					va("load %s\n", s_savedata[s_savegame.currentLine].currentSaveFileName));
			}
			// after loading a game, the list box (and it's highlight) get's reset back to 0, but currentLine sticks around, so set it to 0 here
			s_savegame.currentLine = 0;
		}
		else if (Q_stricmp(name, "deletegame") == 0)
		{
			if (s_savedata[s_savegame.currentLine].currentSaveFileName) // A line was chosen
			{
#ifndef FINAL_BUILD
				ui.Printf(va("%s\n", "Attempting to delete game"));
#endif

				ui.Cmd_ExecuteText(EXEC_NOW, va("wipe %s\n", s_savedata[s_savegame.currentLine].currentSaveFileName));

				if (s_savegame.currentLine > 0 && s_savegame.currentLine + 1 == s_savegame.saveFileCnt)
				{
					s_savegame.currentLine--;
					// yeah this is a pretty bad hack
					// adjust cursor position of listbox so correct item is highlighted
					UI_AdjustSaveGameListBox(s_savegame.currentLine);
				}

				//				ReadSaveDirectory();	//refresh
				s_savegame.saveFileCnt = -1; //force a refresh at drawtime
			}
		}
		else if (Q_stricmp(name, "savegame") == 0)
		{
			char fileName[MAX_SAVELOADNAME];
			char description[64];

			CreateNextSaveName(fileName); // Get a name to save to

			// Save description line
			ui.Cvar_VariableStringBuffer("ui_gameDesc", description, sizeof description);
			ui.SG_StoreSaveGameComment(description);

			ui.Cmd_ExecuteText(EXEC_APPEND, va("save %s\n", fileName));
			s_savegame.saveFileCnt = -1; //force a refresh the next time around
		}
		else if (Q_stricmp(name, "LoadMods") == 0)
		{
			UI_LoadMods();
		}
		else if (Q_stricmp(name, "RunMod") == 0)
		{
			if (uiInfo.modList[uiInfo.modIndex].modName)
			{
				Cvar_Set("fs_game", uiInfo.modList[uiInfo.modIndex].modName);
				FS_Restart();
				Cbuf_ExecuteText(EXEC_APPEND, "vid_restart;");
			}
		}
		else if (Q_stricmp(name, "Quit") == 0)
		{
			Cbuf_ExecuteText(EXEC_NOW, "quit");
		}
		else if (Q_stricmp(name, "Controls") == 0)
		{
			Cvar_Set("cl_paused", "1");
			trap_Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("setup_menu2");
		}
		else if (Q_stricmp(name, "Leave") == 0)
		{
			Cbuf_ExecuteText(EXEC_APPEND, "disconnect\n");
			trap_Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
		}
		else if (Q_stricmp(name, "getvideosetup") == 0)
		{
			UI_GetVideoSetup();
		}
		else if (Q_stricmp(name, "updatevideosetup") == 0)
		{
			UI_UpdateVideoSetup();
		}
		else if (Q_stricmp(name, "nextDataPadForcePower") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpforcenext\n");
		}
		else if (Q_stricmp(name, "prevDataPadForcePower") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpforceprev\n");
		}
		else if (Q_stricmp(name, "nextDataPadWeapon") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpweapnext\n");
		}
		else if (Q_stricmp(name, "prevDataPadWeapon") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpweapprev\n");
		}
		else if (Q_stricmp(name, "nextDataPadInventory") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpinvnext\n");
		}
		else if (Q_stricmp(name, "prevDataPadInventory") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpinvprev\n");
		}
		else if (Q_stricmp(name, "checkvid1data") == 0) // Warn user data has changed before leaving screen?
		{
			String_Parse(args, &menuName);

			String_Parse(args, &warningMenuName);

			UI_CheckVid1Data(menuName, warningMenuName);
		}
		else if (Q_stricmp(name, "startgame") == 0)
		{
			Menus_CloseAll();
			if (Cvar_VariableIntegerValue("com_demo"))
			{
				ui.Cmd_ExecuteText(EXEC_APPEND, "map demo\n");
			}
			else
			{
				ui.Cmd_ExecuteText(EXEC_APPEND, "map yavin1\n");
			}
		}
		else if (Q_stricmp(name, "startoutcast") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map kejim_post\n");
		}
		else if (Q_stricmp(name, "startdemo") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map jodemo\n");
		}
		else if (Q_stricmp(name, "startdarkforces") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map secbase\n");
		}
		else if (Q_stricmp(name, "startdarkforces2") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map 01nar\n");
		}
		else if (Q_stricmp(name, "startdeception") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map yavindec\n");
		}
		else if (Q_stricmp(name, "starthoth") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map imphoth_a\n");
		}
		else if (Q_stricmp(name, "startkessel") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map kessel\n");
		}
		else if (Q_stricmp(name, "starttournament") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map tournament_ruins\n");
		}
		else if (Q_stricmp(name, "startprivateer") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map intro\n");
		}
		else if (Q_stricmp(name, "startredemption") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map redemption1\n");
		}
		else if (Q_stricmp(name, "startrendar") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map drlevel1\n");
		}
		else if (Q_stricmp(name, "startvalley") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map sith_valley\n");
		}
		else if (Q_stricmp(name, "starttatooine") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map cot\n");
		}
		else if (Q_stricmp(name, "startvengance") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map part_1\n");
		}
		else if (Q_stricmp(name, "startpuzzle") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map puzzler\n");
		}
		else if (Q_stricmp(name, "startnina") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map nina01\n");
		}
		else if (Q_stricmp(name, "startyav") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map level0\n");
		}
		else if (Q_stricmp(name, "startvengence") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map part_1\n");
		}
		else if (Q_stricmp(name, "startmap") == 0)
		{
			Menus_CloseAll();

			String_Parse(args, &mapName);

			ui.Cmd_ExecuteText(EXEC_APPEND, va("maptransition %s\n", mapName));
		}
		else if (Q_stricmp(name, "closeingame") == 0)
		{
			trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
			trap_Key_ClearStates();
			Cvar_Set("cl_paused", "0");
			Menus_CloseAll();

			if (1 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailed_menu"); //JKA version 1
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else if (2 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailedJKO_Menu"); //JKO version 2
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else if (3 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailedCR_menu"); //CREATIVE version 3
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else if (4 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailedYAV_menu"); //YAVIN version 4
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else if (5 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailedDF_menu"); //darkforces version 5
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else if (6 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailedKOTOR_menu"); //KOTOR version 6
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else if (7 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailedSUV_menu"); //SURVIVAL version 7
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else if (8 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailedNINA_menu"); //nina version 8
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else if (9 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailedVENG_menu"); //VENGENCE version 9
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else
			{
				Menus_ActivateByName("mainhud");
			}
		}
		else if (Q_stricmp(name, "closedatapad") == 0)
		{
			trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
			trap_Key_ClearStates();
			Cvar_Set("cl_paused", "0");
			Menus_CloseAll();
			Menus_ActivateByName("mainhud");

			Cvar_Set("cg_updatedDataPadForcePower1", "0");
			Cvar_Set("cg_updatedDataPadForcePower2", "0");
			Cvar_Set("cg_updatedDataPadForcePower3", "0");
			Cvar_Set("cg_updatedDataPadObjective", "0");
		}
		else if (Q_stricmpn(name, "closesaber", 10) == 0)
		{
			// closesaberMenu / closesaberjkaMenu / closesaberkotorMenu / closesaberNINAMenu:
			// if we're in that saber menu when creating a character, close it and go back to its character menu
			if (!Cvar_VariableIntegerValue("saber_menu"))
			{
				const char* suffix = name + 10;
				Menus_CloseByName(va("saber%s", suffix));
				if (Menus_FindByName(va("character%s", suffix)))
				{
					Menus_OpenByName(va("character%s", suffix));
				}
				else
				{
					Menus_OpenByName("characterMenu");
				}
			}
		}
		else if (Q_stricmp(name, "clearmouseover") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();

			if (menu)
			{
				const char* itemName = nullptr;
				String_Parse(args, &itemName);
				itemDef_t* item = Menu_FindItemByName(menu, itemName);
				if (item)
				{
					item->window.flags &= ~WINDOW_MOUSEOVER;
				}
			}
		}
		else if (Q_stricmp(name, "setMovesListDefault") == 0)
		{
			uiInfo.movesTitleIndex = 2;
		}
		else if (Q_stricmp(name, "resetMovesDesc") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();

			if (menu)
			{
				itemDef_t* item = Menu_FindItemByName(menu, "item_desc");
				if (item)
				{
					const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
					if (listPtr)
					{
						listPtr->cursorPos = 0;
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}
			}
		}
		else if (Q_stricmp(name, "resetMovesList") == 0)
		{
			const menuDef_t* menu = Menus_FindByName("datapadMovesMenu");
			//update saber models
			if (menu)
			{
				itemDef_t* item = Menu_FindItemByName(menu, "character");
				if (item)
				{
					UI_SaberAttachToChar(item);
				}
			}

			Cvar_Set("ui_move_desc", " ");
		}
		//		else if (Q_stricmp(name, "setanisotropicmax") == 0)
		//		{
		//			r_ext_texture_filter_anisotropic->value;
		//		}
		else if (Q_stricmp(name, "setMoveCharacter") == 0)
		{
			UI_GetCharacterCvars();
			UI_GetSaberCvars();

			uiInfo.movesTitleIndex = 0;

			const menuDef_t* menu = Menus_FindByName("datapadMovesMenu");

			if (menu)
			{
				itemDef_t* item = Menu_FindItemByName(menu, "character");
				if (item)
				{
					const modelDef_t* modelPtr = static_cast<modelDef_t*>(item->typeData);
					if (modelPtr)
					{
						char skin[MAX_QPATH];
						uiInfo.movesBaseAnim = datapadMoveTitleBaseAnims[uiInfo.movesTitleIndex];
						ItemParse_model_g2anim_go(item, uiInfo.movesBaseAnim);

						uiInfo.moveAnimTime = 0;
						DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", modelPtr->g2anim, qtrue);
						Com_sprintf(skin, sizeof skin, "models/players/%s/|%s|%s|%s",
							Cvar_VariableString("g_char_model"),
							Cvar_VariableString("g_char_skin_head"),
							Cvar_VariableString("g_char_skin_torso"),
							Cvar_VariableString("g_char_skin_legs")
						);

						ItemParse_model_g2skin_go(item, skin);
						UI_SaberAttachToChar(item);
					}
				}
			}
		}
		else if (Q_stricmp(name, "glCustom") == 0)
		{
			Cvar_Set("ui_r_glCustom", "4");
		}
		else if (Q_stricmp(name, "character") == 0)
		{
			UI_UpdateCharacter(qfalse);
		}
		else if (Q_stricmp(name, "characterchanged") == 0)
		{
			UI_UpdateCharacter(qtrue);
		}
		else if (Q_stricmp(name, "char_skin") == 0)
		{
			UI_UpdateCharacterSkin();
		}
		else if (Q_stricmp(name, "saber_type") == 0)
		{
			UI_UpdateSaberType();
		}
		else if (Q_stricmp(name, "correctsaberlist") == 0)
		{// the saber builder: its hilts in the hilt lists
			UI_CorrectSaberList();
		}
		else if (Q_stricmp(name, "saber_custom") == 0)
		{// the saber builder's page for the first saber
			UI_CustomSaberSetup(0);
			UI_UpdateSaberHilt(qfalse);
		}
		else if (Q_stricmp(name, "saber2_custom") == 0)
		{// and for the second
			UI_CustomSaberSetup(1);
			UI_UpdateSaberHilt(qtrue);
		}
		else if (Q_stricmp(name, "saber_hilt") == 0)
		{
			UI_UpdateSaberHilt(qfalse);
		}
		else if (Q_stricmp(name, "saber_color") == 0)
		{
			//			UI_UpdateSaberColor( qfalse );
		}
		else if (Q_stricmp(name, "saber2_hilt") == 0)
		{
			UI_UpdateSaberHilt(qtrue);
		}
		else if (Q_stricmp(name, "saber2_color") == 0)
		{
			//			UI_UpdateSaberColor( qtrue );
		}
		else if (Q_stricmp(name, "updatecharcvars") == 0)
		{
			UI_UpdateCharacterCvars();
		}
		else if (Q_stricmp(name, "getcharcvars") == 0)
		{
			UI_GetCharacterCvars();
		}
		else if (Q_stricmp(name, "updatesabercvars") == 0)
		{
			UI_UpdateSaberCvars();
		}
		else if (Q_stricmp(name, "getsabercvars") == 0)
		{
			UI_GetSaberCvars();
		}
		else if (Q_stricmp(name, "resetsabercvardefaults") == 0)
		{
			// NOTE : ONLY do this if saber menu is set properly (ie. first time we enter this menu)
			if (!Cvar_VariableIntegerValue("saber_menu"))
			{
				UI_ResetSaberCvars();
			}
		}
		else if (Q_stricmp(name, "updatefightingstylechoices") == 0)
		{
			UI_UpdateFightingStyleChoices();
		}
		else if (Q_stricmp(name, "initallocforcepower") == 0)
		{
			const char* forceName = nullptr;
			String_Parse(args, &forceName);

			UI_InitAllocForcePowers(forceName);
		}
		else if (Q_stricmp(name, "affectforcepowerlevel") == 0)
		{
			const char* forceName = nullptr;
			String_Parse(args, &forceName);

			UI_AffectForcePowerLevel(forceName);
		}
		else if (Q_stricmp(name, "decrementcurrentforcepower") == 0)
		{
			UI_DecrementCurrentForcePower();
		}
		else if (Q_stricmp(name, "shutdownforcehelp") == 0)
		{
			UI_ShutdownForceHelp();
		}
		else if (Q_stricmp(name, "forcehelpactive") == 0)
		{
			UI_ForceHelpActive();
		}
#ifndef JK2_MODE
		else if (Q_stricmp(name, "demosetforcelevels") == 0)
		{
			UI_DemoSetForceLevels();
		}
#endif // !JK2_MODE
		else if (Q_stricmp(name, "recordforcelevels") == 0)
		{
			UI_RecordForceLevels();
		}
		else if (Q_stricmp(name, "recordweapons") == 0)
		{
			UI_RecordWeapons();
		}
		else if (Q_stricmp(name, "showforceleveldesc") == 0)
		{
			const char* forceName = nullptr;
			String_Parse(args, &forceName);

			UI_ShowForceLevelDesc(forceName);
		}
		else if (Q_stricmp(name, "resetforcelevels") == 0)
		{
			UI_ResetForceLevels();
		}
		else if (Q_stricmp(name, "weaponhelpactive") == 0)
		{
			UI_WeaponHelpActive();
		}
		// initialize weapon selection screen
		else if (Q_stricmp(name, "initweaponselect") == 0)
		{
			UI_InitWeaponSelect();
		}
		else if (Q_stricmp(name, "clearweapons") == 0)
		{
			UI_ClearWeapons();
		}
		else if (Q_stricmp(name, "stopgamesounds") == 0)
		{
			trap_S_StopSounds();
		}
		else if (Q_stricmp(name, "loadmissionselectmenu") == 0)
		{
			const char* cvarName = nullptr;
			String_Parse(args, &cvarName);

			if (cvarName)
			{
				UI_LoadMissionSelectMenu(cvarName);
			}
		}
		else if (Q_stricmp(name, "calcforcestatus") == 0)
		{
			UI_CalcForceStatus();
		}
		else if (Q_stricmp(name, "giveweapon") == 0)
		{
			const char* weapon_index = nullptr;
			String_Parse(args, &weapon_index);
			UI_GiveWeapon(atoi(weapon_index));
		}
		else if (Q_stricmp(name, "equipweapon") == 0)
		{
			const char* weapon_index = nullptr;
			String_Parse(args, &weapon_index);
			UI_EquipWeapon(atoi(weapon_index));
		}
		else if (Q_stricmp(name, "addweaponselection") == 0)
		{
			const char* weapon_index = nullptr;
			String_Parse(args, &weapon_index);
			if (!weapon_index)
			{
				return qfalse;
			}

			const char* ammoIndex = nullptr;
			String_Parse(args, &ammoIndex);
			if (!ammoIndex)
			{
				return qfalse;
			}

			const char* ammoAmount = nullptr;
			String_Parse(args, &ammoAmount);
			if (!ammoAmount)
			{
				return qfalse;
			}

			const char* itemName = nullptr;
			String_Parse(args, &itemName);
			if (!itemName)
			{
				return qfalse;
			}

			const char* litItemName = nullptr;
			String_Parse(args, &litItemName);
			if (!litItemName)
			{
				return qfalse;
			}

			const char* backgroundName = nullptr;
			String_Parse(args, &backgroundName);
			if (!backgroundName)
			{
				return qfalse;
			}

			const char* soundfile = nullptr;
			String_Parse(args, &soundfile);

			UI_AddWeaponSelection(atoi(weapon_index), atoi(ammoIndex), atoi(ammoAmount), itemName, litItemName,
				backgroundName, soundfile);
		}
		else if (Q_stricmp(name, "addthrowweaponselection") == 0)
		{
			const char* weapon_index = nullptr;
			String_Parse(args, &weapon_index);
			if (!weapon_index)
			{
				return qfalse;
			}

			const char* ammoIndex = nullptr;
			String_Parse(args, &ammoIndex);
			if (!ammoIndex)
			{
				return qfalse;
			}

			const char* ammoAmount = nullptr;
			String_Parse(args, &ammoAmount);
			if (!ammoAmount)
			{
				return qfalse;
			}

			const char* itemName = nullptr;
			String_Parse(args, &itemName);
			if (!itemName)
			{
				return qfalse;
			}

			const char* litItemName = nullptr;
			String_Parse(args, &litItemName);
			if (!litItemName)
			{
				return qfalse;
			}

			const char* backgroundName = nullptr;
			String_Parse(args, &backgroundName);
			if (!backgroundName)
			{
				return qfalse;
			}

			const char* soundfile = nullptr;
			String_Parse(args, &soundfile);

			UI_AddThrowWeaponSelection(atoi(weapon_index), atoi(ammoIndex), atoi(ammoAmount), itemName, litItemName,
				backgroundName, soundfile);
		}
		else if (Q_stricmp(name, "removeweaponselection") == 0)
		{
			const char* weapon_index = nullptr;
			String_Parse(args, &weapon_index);
			if (weapon_index)
			{
				UI_RemoveWeaponSelection(atoi(weapon_index));
			}
		}
		else if (Q_stricmp(name, "removethrowweaponselection") == 0)
		{
			UI_RemoveThrowWeaponSelection();
		}
		else if (Q_stricmp(name, "normalthrowselection") == 0)
		{
			UI_NormalThrowSelection();
		}
		else if (Q_stricmp(name, "highlightthrowselection") == 0)
		{
			UI_HighLightThrowSelection();
		}
		else if (Q_stricmp(name, "normalweaponselection") == 0)
		{
			const char* slotIndex = nullptr;
			String_Parse(args, &slotIndex);
			if (!slotIndex)
			{
				return qfalse;
			}

			UI_NormalWeaponSelection(atoi(slotIndex));
		}
		else if (Q_stricmp(name, "highlightweaponselection") == 0)
		{
			const char* slotIndex = nullptr;
			String_Parse(args, &slotIndex);
			if (!slotIndex)
			{
				return qfalse;
			}

			UI_HighLightWeaponSelection(atoi(slotIndex));
		}
		else if (Q_stricmp(name, "clearinventory") == 0)
		{
			UI_ClearInventory();
		}
		else if (Q_stricmp(name, "giveinventory") == 0)
		{
			const char* inventoryIndex = nullptr, * amount = nullptr;
			String_Parse(args, &inventoryIndex);
			String_Parse(args, &amount);
			UI_GiveInventory(atoi(inventoryIndex), atoi(amount));
		}
		else if (Q_stricmp(name, "updatefightingstyle") == 0)
		{
			UI_UpdateFightingStyle();
		}
		else if (Q_stricmp(name, "update") == 0)
		{
			if (String_Parse(args, &name2))
			{
				UI_Update(name2);
			}
			else
			{
				Com_Printf("update missing cmd\n");
			}
		}
		else if (Q_stricmp(name, "load_quick") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "load quick\n");
		}
		else if (Q_stricmp(name, "load_auto") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "load *respawn\n");
			//death menu, might load a saved game instead if they just loaded on this map
		}
		else if (Q_stricmp(name, "decrementforcepowerlevel") == 0)
		{
			UI_DecrementForcePowerLevel();
		}
		else if (Q_stricmp(name, "getmousepitch") == 0)
		{
			Cvar_Set("ui_mousePitch", trap_Cvar_VariableValue("m_pitch") >= 0 ? "0" : "1");
		}
		else if (Q_stricmp(name, "resetcharacterlistboxes") == 0)
		{
			UI_ResetCharacterListBoxes();
		}
		else if (Q_stricmp(name, "LaunchMP") == 0)
		{
			// TODO for MAC_PORT, will only be valid for non-JK2 mode
		}
		else if (Q_stricmp(name, "reload_strings") == 0)
		{
			UI_ReloadStrings_f();
		}
		else
		{
			Com_Printf("unknown UI script %s\n", name);
		}
	}

	return qtrue;
}
#else
	if (!Q_stricmp(name, "RulesBackout"))
	{
		const qboolean deferred = trap->Cvar_VariableValue("ui_rules_backout") ? qtrue : qfalse;

		trap->Cvar_Set("ui_rules_backout", "0");

		return deferred;
	}

	return qfalse;
}

// the saber builder: the saber menu's preview item of a saber (the saber_custom popups have the focus but the
// saber is in the saber menu under them)
static itemDef_t* UI_FindSaberItem(const menuDef_t** menu, const char* itemName)
{
	itemDef_t* item = *menu ? Menu_FindItemByName(*menu, itemName) : NULL;
	if (!item)
	{
		extern menuDef_t Menus[];
		extern int menuCount;
		for (int i = 0; i < menuCount && !item; i++)
		{
			if (&Menus[i] != *menu && Menus[i].window.flags & WINDOW_VISIBLE)
			{
				item = Menu_FindItemByName(&Menus[i], itemName);
				if (item)
				{
					*menu = &Menus[i];
				}
			}
		}
	}
	return item;
}

static void UI_UpdateSaberColor(qboolean second_saber)
{
	char str[32] = { 0 };

	// Saber 1
	Com_sprintf(str, sizeof(str), "%i,%i,%i",
		ui_sab1_r.integer, ui_sab1_g.integer, ui_sab1_b.integer);
	trap->Cvar_Set("rgb_saber1", str);

	// Saber 2
	Com_sprintf(str, sizeof(str), "%i,%i,%i",
		ui_sab2_r.integer, ui_sab2_g.integer, ui_sab2_b.integer);
	trap->Cvar_Set("rgb_saber2", str);
}

const char* SaberColorToString(saber_colors_t color);
void ParseRGBSaber(char* str, vec3_t c);
void UI_ParseScriptedSaber(char* script, int snum);

static void UI_GetSaberCvars(void)
{
	char strgb1[64] = { 0 }, strgb2[64] = { 0 };
	char scr1[256] = { 0 }, scr2[256] = { 0 };
	vec3_t c1 = { 0 }, c2 = { 0 };

	trap->Cvar_Set("ui_saber", UI_Cvar_VariableString("saber1"));
	trap->Cvar_Set("ui_saber2", UI_Cvar_VariableString("saber2"));

	for (int saberNum = 0; saberNum < 2; saberNum++)
	{// the saber builder: the parts of a built hilt from the userinfo (saber1_skin / saber2_skin: "p1|p2|...")
		char parts[MAX_QPATH] = { 0 };
		char* p = parts;
		Q_strncpyz(parts, UI_Cvar_VariableString(saberNum ? "saber2_skin" : "saber1_skin"), sizeof parts);
		for (int part = 0; part < MAX_CUSTOM_SABER_PARTS; part++)
		{
			char cvarName[32] = { 0 };
			char* bar = p ? strchr(p, '|') : NULL;
			if (bar)
			{
				*bar = 0;
			}
			UI_CustomSaberPartCvar(saberNum, part, cvarName, sizeof cvarName);
			trap->Cvar_Set(cvarName, p ? p : "");
			p = bar ? bar + 1 : NULL;
		}
	}

	trap->Cvar_Set("g_saber_color", SaberColorToString(trap->Cvar_VariableValue("color1")));
	trap->Cvar_Set("g_saber2_color", SaberColorToString(trap->Cvar_VariableValue("color2")));

	trap->Cvar_Set("ui_saber_color", UI_Cvar_VariableString("g_saber_color"));
	trap->Cvar_Set("ui_saber2_color", UI_Cvar_VariableString("g_saber2_color"));

	strncpy(strgb1, UI_Cvar_VariableString("rgb_saber1"), sizeof strgb1);
	strncpy(strgb2, UI_Cvar_VariableString("rgb_saber2"), sizeof strgb2);

	ParseRGBSaber(strgb1, c1);
	ParseRGBSaber(strgb2, c2);

	trap->Cvar_Set("ui_sab1_r", va("%f", c1[0]));
	trap->Cvar_Set("ui_sab1_g", va("%f", c1[1]));
	trap->Cvar_Set("ui_sab1_b", va("%f", c1[2]));

	trap->Cvar_Set("ui_sab2_r", va("%f", c2[0]));
	trap->Cvar_Set("ui_sab2_g", va("%f", c2[1]));
	trap->Cvar_Set("ui_sab2_b", va("%f", c2[2]));

	strncpy(scr1, UI_Cvar_VariableString("rgb_script1"), sizeof scr1);
	strncpy(scr2, UI_Cvar_VariableString("rgb_script2"), sizeof scr2);

	if (scr1[0] != ':')
	{
		trap->Cvar_Set("rgb_script1", ":255,0,255:500:0,0,255:500:");
		strncpy(scr1, ":255,0,255:500:0,0,255:500:\0", sizeof scr1);
	}
	if (scr2[0] != ':')
	{
		trap->Cvar_Set("rgb_script2", ":0,255,255:500:0,0,255:500:");
		strncpy(scr2, ":0,255,255:500:0,0,255:500:\0", sizeof scr2);
	}

	UI_ParseScriptedSaber(scr1, 0);
	UI_ParseScriptedSaber(scr2, 1);
}

extern qboolean ItemParse_model_g2anim_go(itemDef_t* item, const char* animName);

const char* saberSingleHiltInfo[MAX_SABER_HILTS];
const char* saberStaffHiltInfo[MAX_SABER_HILTS];

qboolean UI_SaberProperNameForSaber(const char* saber_name, char* saberProperName);
void WP_SaberGetHiltInfo(const char* singleHilts[MAX_SABER_HILTS], const char* staffHilts[MAX_SABER_HILTS]);

/*
==================
UI_CheckServerName
==================
*/
static void UI_CheckServerName(void)
{
	qboolean changed = qfalse;

	char hostname[MAX_HOSTNAMELENGTH] = { 0 };
	char* c = hostname;

	trap->Cvar_VariableStringBuffer("sv_hostname", hostname, sizeof hostname);

	while (*c)
	{
		if (*c == '\\' || *c == ';' || *c == '"')
		{
			*c = '.';
			changed = qtrue;
		}
		c++;
	}
	if (changed)
	{
		trap->Cvar_Set("sv_hostname", hostname);
	}
}

/*
==================
UI_CheckPassword
==================
*/
static qboolean UI_CheckPassword(void)
{
	static char info[MAX_STRING_CHARS];

	const int index = uiInfo.serverStatus.currentServer;
	if (index < 0 || index >= uiInfo.serverStatus.numDisplayServers)
	{
		// warning?
		return qfalse;
	}

	trap->LAN_GetServerInfo(UI_SourceForLAN(), uiInfo.serverStatus.displayServers[index], info, MAX_STRING_CHARS);

	if (atoi(Info_ValueForKey(info, "needpass")))
	{
		Menus_OpenByName("password_request");
		return qfalse;
	}

	// This isn't going to make it (too late in dev), like James said I should check to see when we receive
	// a packet *if* we do indeed get a 0 ping just make it 1 so then a 0 ping is guaranteed to be bad
	/*
	// also check ping!
	ping = atoi(Info_ValueForKey(info, "ping"));
	// NOTE : PING -- it's very questionable as to whether a ping of < 0 or <= 0 indicates a bad server
	// what I do know, is that getting "ping" from the ServerInfo on a bad server returns 0.
	// So I'm left with no choice but to not allow you to enter a server with a ping of 0
	if( ping <= 0 )
	{
		Menus_OpenByName("bad_server");
		return qfalse;
	}
	*/

	return qtrue;
}

/*
==================
UI_JoinServer
==================
*/
static void UI_JoinServer(void)
{
	char buff[1024] = { 0 };

	//	trap->Cvar_Set("cg_thirdPerson", "0");
	trap->Cvar_Set("cg_cameraOrbit", "0");
	trap->Cvar_Set("ui_singlePlayerActive", "0");
	if (uiInfo.serverStatus.currentServer >= 0 && uiInfo.serverStatus.currentServer < uiInfo.serverStatus.
		numDisplayServers)
	{
		trap->LAN_GetServerAddressString(UI_SourceForLAN()/*ui_netSource.integer*/,
			uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer],
			buff, sizeof buff);
		trap->Cmd_ExecuteText(EXEC_APPEND, va("connect %s\n", buff));
	}
}

static int UI_SiegeClassNum(siegeClass_t* scl)
{
	for (int i = 0; i < bgNumSiegeClasses; i++)
	{
		if (&bgSiegeClasses[i] == scl)
			return i;
	}

	return 0;
}

//called every time a class is selected from a feeder, sets info for shaders to be displayed in the menu about the class -rww
static void UI_SiegeSetCvarsForClass(siegeClass_t* scl)
{
	int i = 0;
	int count = 0;
	char shader[MAX_QPATH] = { 0 };

	//let's clear the things out first
	while (i < WP_NUM_WEAPONS)
	{
		trap->Cvar_Set(va("ui_class_weapon%i", i), "gfx/2d/select");
		i++;
	}
	//now for inventory items
	i = 0;
	while (i < HI_NUM_HOLDABLE)
	{
		trap->Cvar_Set(va("ui_class_item%i", i), "gfx/2d/select");
		i++;
	}
	//now for force powers
	i = 0;
	while (i < NUM_FORCE_POWERS)
	{
		trap->Cvar_Set(va("ui_class_power%i", i), "gfx/2d/select");
		i++;
	}

	//now health and armor
	trap->Cvar_Set("ui_class_health", "0");
	trap->Cvar_Set("ui_class_armor", "0");

	trap->Cvar_Set("ui_class_icon", "");

	if (!scl)
	{
		//no select?
		return;
	}

	//set cvars for which weaps we have
	i = 0;
	trap->Cvar_Set(va("ui_class_weapondesc%i", count), " "); // Blank it out to start with
	while (i < WP_NUM_WEAPONS)
	{
		if (WP_MASK_HAS(scl->weapons, i))
		{
			if (i == WP_SABER)
			{
				//we want to see what kind of saber they have, and set the cvar based on that
				char saberType[1024] = { 0 };

				if (scl->saber1[0] &&
					scl->saber2[0])
				{
					Q_strncpyz(saberType, "gfx/hud/w_icon_duallightsaber", sizeof saberType);
				} //fixme: need saber data access on ui to determine if staff, "gfx/hud/w_icon_saberstaff"
				else
				{
					char buf[1024] = { 0 };
					if (scl->saber1[0] && UI_SaberTypeForSaber(scl->saber1, buf))
					{
						if (!Q_stricmp(buf, "SABER_STAFF") ||
							!Q_stricmp(buf, "SABER_STAFF_UNSTABLE") ||
							!Q_stricmp(buf, "SABER_STAFF_SFX") ||
							!Q_stricmp(buf, "SABER_STAFF_THIN") ||
							!Q_stricmp(buf, "SABER_STAFF_MAUL"))
						{
							Q_strncpyz(saberType, "gfx/hud/w_icon_saberstaff", sizeof saberType);
						}
						else
						{
							Q_strncpyz(saberType, "gfx/hud/w_icon_lightsaber", sizeof saberType);
						}
					}
					else
					{
						Q_strncpyz(saberType, "gfx/hud/w_icon_lightsaber", sizeof saberType);
					}
				}

				trap->Cvar_Set(va("ui_class_weapon%i", count), saberType);
				trap->Cvar_Set(va("ui_class_weapondesc%i", count), "@MENUS_AN_ELEGANT_WEAPON_FOR");
				count++;
				trap->Cvar_Set(va("ui_class_weapondesc%i", count), " "); // Blank it out to start with
			}
			else
			{
				const gitem_t* item = BG_FindItemForWeapon(i);
				trap->Cvar_Set(va("ui_class_weapon%i", count), item->icon);
				trap->Cvar_Set(va("ui_class_weapondesc%i", count), item->description);
				count++;
				trap->Cvar_Set(va("ui_class_weapondesc%i", count), " "); // Blank it out to start with
			}
		}

		i++;
	}

	//now for inventory items
	i = 0;
	count = 0;

	while (i < HI_NUM_HOLDABLE)
	{
		if (scl->invenItems & 1 << i)
		{
			const gitem_t* item = BG_FindItemForHoldable(i);
			trap->Cvar_Set(va("ui_class_item%i", count), item->icon);
			trap->Cvar_Set(va("ui_class_itemdesc%i", count), item->description);
			count++;
		}
		else
		{
			trap->Cvar_Set(va("ui_class_itemdesc%i", count), " ");
		}
		i++;
	}

	//now for force powers
	i = 0;
	count = 0;

	while (i < NUM_FORCE_POWERS)
	{
		trap->Cvar_Set(va("ui_class_powerlevel%i", i), "0"); // Zero this out to start.
		if (i < 9)
		{
			trap->Cvar_Set(va("ui_class_powerlevelslot%i", i), "0"); // Zero this out to start.
		}

		if (scl->forcePowerLevels[i])
		{
			trap->Cvar_Set(va("ui_class_powerlevel%i", count), va("%i", scl->forcePowerLevels[i]));
			trap->Cvar_Set(va("ui_class_power%i", count), HolocronIcons[i]);
			count++;
		}

		i++;
	}

	//now health and armor
	trap->Cvar_Set("ui_class_health", va("%i", scl->maxhealth));
	trap->Cvar_Set("ui_class_armor", va("%i", scl->maxarmor));
	trap->Cvar_Set("ui_class_speed", va("%3.2f", scl->speed));

	//now get the icon path based on the shader index
	if (scl->classShader)
	{
		trap->R_ShaderNameFromIndex(shader, scl->classShader);
	}
	else
	{
		//no shader
		shader[0] = 0;
	}
	trap->Cvar_Set("ui_class_icon", shader);
}

static int g_siegedFeederForcedSet = 0;

static void UI_UpdateCvarsForClass(const int team, const int baseClass, const int index)
{
	// Is it a valid team
	if (team == SIEGETEAM_TEAM1 ||
		team == SIEGETEAM_TEAM2)
	{
		// Is it a valid base class?
		if (baseClass >= SPC_INFANTRY && baseClass < SPC_MAX)
		{
			// A valid index?
			if (index >= 0 && index < BG_SiegeCountBaseClass(team, baseClass))
			{
				if (!g_siegedFeederForcedSet)
				{
					siegeClass_t* holdClass = BG_GetClassOnBaseClass(team, baseClass, index);
					if (holdClass) //clicked a valid item
					{
						g_UIGloballySelectedSiegeClass = UI_SiegeClassNum(holdClass);
						trap->Cvar_Set("ui_classDesc", g_UIClassDescriptions[g_UIGloballySelectedSiegeClass].desc);
						g_siegedFeederForcedSet = 1;
						Menu_SetFeederSelection(NULL, FEEDER_SIEGE_BASE_CLASS, -1, NULL);
						UI_SiegeSetCvarsForClass(holdClass);

						const char* hold_buf = BG_GetUIPortraitFile(team, baseClass, index);
						if (hold_buf)
						{
							trap->Cvar_Set("ui_classPortrait", hold_buf);
						}
					}
				}
				g_siegedFeederForcedSet = 0;
			}
			else
			{
				trap->Cvar_Set("ui_classDesc", " ");
			}
		}
	}
}

static void UI_ClampMaxPlayers(void)
{
	// duel requires 2 players
	if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_DUEL)
	{
		if ((int)trap->Cvar_VariableValue("sv_maxClients") < 2)
			trap->Cvar_Set("sv_maxClients", "2");
	}

	// power duel requires 3 players
	else if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_POWERDUEL)
	{
		if ((int)trap->Cvar_VariableValue("sv_maxClients") < 3)
			trap->Cvar_Set("sv_maxClients", "3");
	}

	// can never exceed MAX_CLIENTS
	if ((int)trap->Cvar_VariableValue("sv_maxClients") > MAX_CLIENTS)
	{
		trap->Cvar_Set("sv_maxClients", XSTRING(MAX_CLIENTS));
	}
}

static void UI_UpdateSiegeStatusIcons(void)
{
	const menuDef_t* menu = Menu_GetFocused();

	if (menu)
	{
		int i = 0;
		for (i = 0; i < 7; i++) Menu_SetItemBackground(menu, va("wpnicon0%d", i), va("*ui_class_weapon%d", i));
		for (i = 0; i < 7; i++) Menu_SetItemBackground(menu, va("itemicon0%d", i), va("*ui_class_item%d", i));
		for (i = 0; i < 10; i++) Menu_SetItemBackground(menu, va("forceicon0%d", i), va("*ui_class_power%d", i));
		for (i = 10; i < 15; i++) Menu_SetItemBackground(menu, va("forceicon%d", i), va("*ui_class_power%d", i));
	}
}

qboolean UI_SJEChars_Script(const char* name, char** args);

void UI_SetArenasSolo(qboolean solo); // ui_gameinfo.c: the SOLO menu's map list (Jace 2026-12-20)
qboolean UI_FeederSelection(float feederFloat, int index, itemDef_t* item);
void UI_GetVideoSetup(void);
void UI_UpdateVideoSetup(void);
static void UI_ResetCharacterListBoxes(void);
void UI_UpdateCharacterSkin(void);
static void UI_UpdateCharacter(qboolean changedModel);
static void UI_Update(const char* name);
static void UI_UpdateSaberType(void);
static void UI_UpdateSaberHilt(qboolean second_saber);

static void UI_RunMenuScript(char** args)
{
	const char* name = NULL, * name2 = NULL;

	if (String_Parse(args, &name))
	{
		if (UI_Pazaak_Script(name, args))
		{
			return; // pzk_*
		}
		if (UI_SJEChars_Script(name, args))
		{
			return; // sje_char_* (the Select Character menu, ui_sjechars.c)
		}
		char buff[1024] = { 0 };
		if (Q_stricmp(name, "StartServer") == 0)
		{
			int i = 0, added = 0;
			float skill = 0.0f;
			int warmupTime = 0;
			int doWarmup = 0;

			trap->Cvar_Set("cg_cameraOrbit", "0");

			// always off: this exe can't be a dedicated server (the DED exe is), but the renderer reads "dedicated" and then loads
			// models without the part it needs to draw them, which crashed the game as soon as a player or saber was drawn
			trap->Cvar_Set("dedicated", "0");
			trap->Cvar_SetValue("g_gametype", Com_Clamp(0, GT_MAX_GAME_TYPE, uiInfo.gameTypes[ui_netGametype.integer].gtEnum));
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SINGLE_PLAYER && trap->Cvar_VariableValue("sv_maxClients") < 8)
			{
				// Missions (2026-11-25): room for players waiting in the squad's queue (g_missionMaxPlayers in the game)
				trap->Cvar_Set("sv_maxClients", "8");
			}
			trap->Cmd_ExecuteText(EXEC_APPEND, va("wait ; wait ; map %s\n", uiInfo.mapList[ui_currentNetMap.integer].mapLoadName));
			skill = trap->Cvar_VariableValue("g_spSkill");

			//Cap the warmup values in case the user tries a dumb setting.
			warmupTime = trap->Cvar_VariableValue("g_warmup");
			doWarmup = trap->Cvar_VariableValue("g_doWarmup");

			if (doWarmup && warmupTime < 1)
			{
				trap->Cvar_Set("g_doWarmup", "0");
			}
			if (warmupTime < 5)
			{
				trap->Cvar_Set("g_warmup", "5");
			}
			if (warmupTime > 120)
			{
				trap->Cvar_Set("g_warmup", "120");
			}

			if (trap->Cvar_VariableValue("g_gametype") == GT_DUEL ||
				trap->Cvar_VariableValue("g_gametype") == GT_POWERDUEL)
			{
				//always set fraglimit 1 when starting a duel game
				trap->Cvar_Set("fraglimit", "1");
				trap->Cvar_Set("timelimit", "0");
			}

			for (i = 0; i < PLAYERS_PER_TEAM; i++)
			{
				if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SINGLE_PLAYER
					&& (i >= 2 || !trap->Cvar_VariableValue("g_missionBots")))
				{
					break; // Missions: the menu's 4 places only, and bots only with g_missionBots 1
				}
				int bot = trap->Cvar_VariableValue(va("ui_blueteam%i", i + 1));
				int maxcl = trap->Cvar_VariableValue("sv_maxClients");

				if (bot > 1)
				{
					int numval = i + 1;

					numval *= 2;

					numval -= 1;

					if (numval <= maxcl)
					{
						if (ui_actualNetGametype.integer >= GT_TEAM)
						{
							Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s\n", UI_GetBotNameByNumber(bot - 2),
								skill, "Blue");
						}
						else
						{
							Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f \n", UI_GetBotNameByNumber(bot - 2),
								skill);
						}
						trap->Cmd_ExecuteText(EXEC_APPEND, buff);
						added++;
					}
				}
				bot = trap->Cvar_VariableValue(va("ui_redteam%i", i + 1));
				if (bot > 1)
				{
					int numval = i + 1;

					numval *= 2;

					if (numval <= maxcl)
					{
						if (ui_actualNetGametype.integer >= GT_TEAM)
						{
							Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s\n", UI_GetBotNameByNumber(bot - 2),
								skill, "Red");
						}
						else
						{
							Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f \n", UI_GetBotNameByNumber(bot - 2),
								skill);
						}
						trap->Cmd_ExecuteText(EXEC_APPEND, buff);
						added++;
					}
				}
				if (added >= maxcl)
				{
					//this means the client filled up all their slots in the UI with bots. So stretch out an extra slot for them, and then stop adding bots.
					trap->Cvar_Set("sv_maxClients", va("%i", added + 1));
					break;
				}
			}
		}
		else if (Q_stricmp(name, "updateSPMenu") == 0)
		{
			UI_SetCapFragLimits(qtrue);
			UI_MapCountByGameType(qtrue);
			trap->Cvar_SetValue("ui_mapIndex", UI_GetIndexFromSelection(ui_currentMap.integer));
			trap->Cvar_Update(&ui_mapIndex);
			Menu_SetFeederSelection(NULL, FEEDER_MAPS, ui_mapIndex.integer, "skirmish");
			UI_GameType_HandleKey(0, 0, A_MOUSE1, qfalse);
			UI_GameType_HandleKey(0, 0, A_MOUSE2, qfalse);
		}
		else if (Q_stricmp(name, "resetDefaults") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "cvar_restart\n");
			Controls_SetDefaults();
			trap->Cmd_ExecuteText(EXEC_APPEND, "exec SerenityJediEngine2027-MP-default.cfg\n");
			trap->Cmd_ExecuteText(EXEC_APPEND, "vid_restart\n");
		}
		else if (Q_stricmp(name, "loadArenas") == 0)
		{
			if (trap->Cvar_VariableValue("g_gametype") != GT_SINGLE_PLAYER)
			{
				UI_LoadArenas();
			}
			else
			{
				UI_LoadSPArenas();
			}
			UI_MapCountByGameType(qfalse);
			Menu_SetFeederSelection(NULL, FEEDER_ALLMAPS, gUISelectedMap, "createserver");
			uiForceRank = trap->Cvar_VariableValue("g_maxForceRank");
		}
		else if (Q_stricmp(name, "loadArenasSolo") == 0 || Q_stricmp(name, "loadArenasGame") == 0)
		{
			// (Jace 2026-12-20) the SOLO menu: as loadArenas, a <name>.arenasolo in place of its <name>.arena (ui_gameinfo.c)
			// (2026-12-21) loadArenasGame, the in-game menus (ingame_admin): the list of the game being played, so the SOLO
			// list only in a SOLO game this client is running (a listen server: sv_running, not dedicated)
			UI_SetArenasSolo(Q_stricmp(name, "loadArenasSolo") == 0
				|| (trap->Cvar_VariableValue("ui_singlePlayerActive") && trap->Cvar_VariableValue("sv_running")
					&& !trap->Cvar_VariableValue("dedicated")) ? qtrue : qfalse);
			if (trap->Cvar_VariableValue("g_gametype") != GT_SINGLE_PLAYER)
			{
				UI_LoadArenas();
			}
			else
			{
				UI_LoadSPArenas();
			}
			UI_MapCountByGameType(qfalse);
			Menu_SetFeederSelection(NULL, FEEDER_ALLMAPS, gUISelectedMap, "createserver");
			uiForceRank = trap->Cvar_VariableValue("g_maxForceRank");
			UI_SetArenasSolo(qfalse);
		}
		else if (Q_stricmp(name, "saveControls") == 0)
		{
			Controls_SetConfig();
		}
		else if (Q_stricmp(name, "loadControls") == 0)
		{
			Controls_GetConfig();
		}
		else if (Q_stricmp(name, "clearError") == 0)
		{
			trap->Cvar_Set("com_errorMessage", "");
		}
		else if (Q_stricmp(name, "loadGameInfo") == 0)
		{
			UI_ParseGameInfo("ui/SJE_MP/gameinfo.txt");
		}
		else if (Q_stricmp(name, "RefreshServers") == 0)
		{
			UI_StartServerRefresh(qtrue);
			UI_BuildServerDisplayList(qtrue);
		}
		else if (Q_stricmp(name, "RefreshFilter") == 0)
		{
			UI_StartServerRefresh(qfalse);
			UI_BuildServerDisplayList(qtrue);
		}
		else if (Q_stricmp(name, "LoadDemos") == 0)
		{
			UI_LoadDemos();
		}
		else if (Q_stricmp(name, "LoadMovies") == 0)
		{
			UI_LoadMovies();
		}
		else if (Q_stricmp(name, "LoadMods") == 0)
		{
			UI_LoadMods();
		}
		else if (Q_stricmp(name, "playMovie") == 0)
		{
			if (uiInfo.previewMovie >= 0)
			{
				trap->CIN_StopCinematic(uiInfo.previewMovie);
			}
			trap->Cmd_ExecuteText(EXEC_APPEND, va("cinematic %s.roq 2\n", uiInfo.movieList[uiInfo.movieIndex]));
		}
		else if (Q_stricmp(name, "RunMod") == 0)
		{
			trap->Cvar_Set("fs_game", uiInfo.modList[uiInfo.modIndex].modName);
			trap->Cmd_ExecuteText(EXEC_APPEND, "vid_restart;");
		}
		else if (Q_stricmp(name, "RunDemo") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, va("demo \"%s\"\n", uiInfo.demoList[uiInfo.demoIndex]));
		}
		else if (Q_stricmp(name, "Quake3") == 0)
		{
			trap->Cvar_Set("fs_game", "");
			trap->Cmd_ExecuteText(EXEC_APPEND, "vid_restart;");
		}
		else if (Q_stricmp(name, "closeJoin") == 0)
		{
			if (uiInfo.serverStatus.refreshActive)
			{
				UI_StopServerRefresh();
				uiInfo.serverStatus.nextDisplayRefresh = 0;
				uiInfo.nextServerStatusRefresh = 0;
				uiInfo.nextFindPlayerRefresh = 0;
				UI_BuildServerDisplayList(qtrue);
			}
			else
			{
				Menus_CloseByName("joinserver");
				Menus_OpenByName("main");
			}
		}
		else if (Q_stricmp(name, "StopRefresh") == 0)
		{
			UI_StopServerRefresh();
			uiInfo.serverStatus.nextDisplayRefresh = 0;
			uiInfo.nextServerStatusRefresh = 0;
			uiInfo.nextFindPlayerRefresh = 0;
		}
		else if (Q_stricmp(name, "UpdateFilter") == 0)
		{
			trap->Cvar_Update(&ui_netSource);
			if (ui_netSource.integer == UIAS_LOCAL || !uiInfo.serverStatus.numDisplayServers)
			{
				UI_StartServerRefresh(qtrue);
			}
			UI_BuildServerDisplayList(qtrue);
			UI_FeederSelection(FEEDER_SERVERS, 0, NULL);

			UI_LoadMods();
		}
		else if (Q_stricmp(name, "ServerStatus") == 0)
		{
			trap->LAN_GetServerAddressString(UI_SourceForLAN(),
				uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer],
				uiInfo.serverStatusAddress, sizeof uiInfo.serverStatusAddress);
			UI_BuildServerStatus(qtrue);
		}
		else if (Q_stricmp(name, "FoundPlayerServerStatus") == 0)
		{
			Q_strncpyz(uiInfo.serverStatusAddress,
				uiInfo.foundPlayerServerAddresses[uiInfo.currentFoundPlayerServer],
				sizeof uiInfo.serverStatusAddress);
			UI_BuildServerStatus(qtrue);
			Menu_SetFeederSelection(NULL, FEEDER_FINDPLAYER, 0, NULL);
		}
		else if (Q_stricmp(name, "FindPlayer") == 0)
		{
			UI_BuildFindPlayerList(qtrue);
			// clear the displayed server status info
			uiInfo.serverStatusInfo.numLines = 0;
			Menu_SetFeederSelection(NULL, FEEDER_FINDPLAYER, 0, NULL);
		}
		else if (Q_stricmp(name, "missionSaves") == 0)
		{
			// Missions (DH 2026-11-03): the host game menu's Continue buttons are active only when there is a saved mission
			// (missions/ja.sav, missions/jo.sav: written by the game at each checkpoint, g_target.c)
			static const char* campaigns[2][2] = { { "ja", "ui_missionSaveJA" },{ "jo", "ui_missionSaveJO" } };
			for (int c = 0; c < 2; c++)
			{
				fileHandle_t f = 0;
				const int len = trap->FS_Open(va("missions/%s.sav", campaigns[c][0]), &f, FS_READ);
				if (f)
				{
					trap->FS_Close(f);
				}
				trap->Cvar_Set(campaigns[c][1], f && len > 0 ? "1" : "0");
			}
		}
		else if (Q_stricmp(name, "checkservername") == 0)
		{
			UI_CheckServerName();
		}
		else if (Q_stricmp(name, "checkpassword") == 0)
		{
			if (UI_CheckPassword())
			{
				UI_JoinServer();
			}
		}
		else if (Q_stricmp(name, "JoinServer") == 0)
		{
			UI_JoinServer();
		}
		else if (Q_stricmp(name, "FoundPlayerJoinServer") == 0)
		{
			trap->Cvar_Set("ui_singlePlayerActive", "0");
			if (uiInfo.currentFoundPlayerServer >= 0 && uiInfo.currentFoundPlayerServer < uiInfo.
				numFoundPlayerServers)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("connect %s\n",
						uiInfo.foundPlayerServerAddresses[uiInfo.currentFoundPlayerServer]));
			}
		}
		else if (Q_stricmp(name, "Quit") == 0)
		{
			trap->Cvar_Set("ui_singlePlayerActive", "0");
			trap->Cmd_ExecuteText(EXEC_NOW, "quit");
		}
		else if (Q_stricmp(name, "Controls") == 0)
		{
			UI_PauseNormalSpeed();
			trap->Cvar_Set("cl_paused", "1");
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("setup_menu2");
		}
		else if (Q_stricmp(name, "Leave") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "disconnect\n");
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("main");
		}
		else if (Q_stricmp(name, "getvideosetup") == 0)
		{
			UI_GetVideoSetup();
		}
		else if (Q_stricmp(name, "getsaberhiltinfo") == 0)
		{
			WP_SaberGetHiltInfo(saberSingleHiltInfo, saberStaffHiltInfo);
		}
		// On the solo game creation screen, we can't see siege maps
		else if (Q_stricmp(name, "checkforsiege") == 0)
		{
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SIEGE)
			{
				// fake out the handler to advance to the next game type
				UI_NetGameType_HandleKey(0, NULL, A_MOUSE1);
			}
		}
		else if (Q_stricmp(name, "updatevideosetup") == 0)
		{
			UI_UpdateVideoSetup();
		}
		else if (Q_stricmp(name, "ServerSort") == 0)
		{
			int sortColumn = 0;
			if (Int_Parse(args, &sortColumn))
			{
				// if same column we're already sorting on then flip the direction
				if (sortColumn == uiInfo.serverStatus.sortKey)
				{
					uiInfo.serverStatus.sortDir = !uiInfo.serverStatus.sortDir;
				}
				// make sure we sort again
				UI_ServersSort(sortColumn, qtrue);
			}
		}
		else if (Q_stricmp(name, "nextSkirmish") == 0)
		{
			UI_StartSkirmish(qtrue);
		}
		else if (Q_stricmp(name, "SkirmishStart") == 0)
		{
			UI_StartSkirmish(qfalse);
		}
		else if (Q_stricmp(name, "closeingame") == 0)
		{
			trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
			trap->Key_ClearStates();
			trap->Cvar_Set("cl_paused", "0");
			Menus_CloseAll();
		}
		else if (Q_stricmp(name, "voteMap") == 0)
		{
			if (ui_currentNetMap.integer >= 0 && ui_currentNetMap.integer < uiInfo.mapCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callvote map %s\n",
						uiInfo.mapList[ui_currentNetMap.integer].mapLoadName));
			}
		}
		else if (Q_stricmp(name, "voteKick") == 0)
		{
			if (uiInfo.playerIndex >= 0 && uiInfo.playerIndex < uiInfo.playerCount)
			{
				//trap->Cmd_ExecuteText( EXEC_APPEND, va("callvote kick \"%s\"\n",uiInfo.playerNames[uiInfo.playerIndex]) );
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callvote clientkick \"%i\"\n", uiInfo.playerIndexes[uiInfo.playerIndex]));
			}
		}
		else if (Q_stricmp(name, "voteGame") == 0)
		{
			if (ui_netGametype.integer >= 0 && ui_netGametype.integer < uiInfo.numGameTypes)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callvote g_gametype %i\n",
						uiInfo.gameTypes[ui_netGametype.integer].gtEnum));
			}
		}
		else if (Q_stricmp(name, "voteLeader") == 0)
		{
			if (uiInfo.teamIndex >= 0 && uiInfo.teamIndex < uiInfo.myTeamCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callteamvote leader \"%s\"\n", uiInfo.teamNames[uiInfo.teamIndex]));
			}
		}
		else if (Q_stricmp(name, "voteTeamKick") == 0)
		{
			if (uiInfo.teamIndex >= 0 && uiInfo.teamIndex < uiInfo.myTeamCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callteamvote kick \"%s\"\n", uiInfo.teamNames[uiInfo.teamIndex]));
			}
		}
		else if (Q_stricmp(name, "addBot") == 0)
		{
			if (trap->Cvar_VariableValue("g_gametype") >= GT_SINGLE_PLAYER)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("addbot \"%s\" %i %s\n", UI_GetBotNameByNumber(uiInfo.botIndex),
						uiInfo.skillIndex + 1, trap->Cvar_VariableValue("g_gametype") == GT_SINGLE_PLAYER ? (uiInfo.redBlue == 2 ? "Blue" : "Red") : uiInfo.redBlue == 1 ? "Red" : uiInfo.redBlue == 2 ? "Blue" : "auto"));
			}
			else
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("addbot \"%s\" %i %s\n", UI_GetBotNameByNumber(uiInfo.botIndex),
						uiInfo.skillIndex + 1, trap->Cvar_VariableValue("g_gametype") == GT_SINGLE_PLAYER ? (uiInfo.redBlue == 2 ? "Blue" : "Red") : uiInfo.redBlue == 1 ? "Red" : uiInfo.redBlue == 2 ? "Blue" : "auto"));
			}
		}
		else if (Q_stricmp(name, "addFavorite") == 0)
		{
			if (ui_netSource.integer != UIAS_FAVORITES)
			{
				char string[MAX_HOSTNAMELENGTH] = { 0 };
				char addr[MAX_ADDRESSLENGTH] = { 0 };

				trap->LAN_GetServerInfo(UI_SourceForLAN(),
					uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer], buff,
					MAX_STRING_CHARS);
				string[0] = addr[0] = '\0';
				Q_strncpyz(string, Info_ValueForKey(buff, "hostname"), sizeof string);
				Q_strncpyz(addr, Info_ValueForKey(buff, "addr"), sizeof addr);
				if (strlen(string) > 0 && strlen(addr) > 0)
				{
					int res = 0;
					res = trap->LAN_AddServer(AS_FAVORITES, string, addr);
					if (res == 0)
					{
						// server already in the list
						Com_Printf("Favorite already in list\n");
					}
					else if (res == -1)
					{
						// list full
						Com_Printf("Favorite list full\n");
					}
					else
					{
						// successfully added
						Com_Printf("Added favorite server %s\n", addr);
					}
				}
			}
		}
		else if (Q_stricmp(name, "deleteFavorite") == 0)
		{
			if (ui_netSource.integer == UIAS_FAVORITES)
			{
				char addr[MAX_ADDRESSLENGTH] = { 0 };
				trap->LAN_GetServerInfo(
					AS_FAVORITES, uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer], buff,
					MAX_STRING_CHARS);
				addr[0] = '\0';
				Q_strncpyz(addr, Info_ValueForKey(buff, "addr"), sizeof addr);
				if (strlen(addr) > 0)
				{
					trap->LAN_RemoveServer(AS_FAVORITES, addr);
				}
			}
		}
		else if (Q_stricmp(name, "createFavorite") == 0)
		{
			//	if (ui_netSource.integer == UIAS_FAVORITES)
			//rww - don't know why this check was here.. why would you want to only add new favorites when the filter was favorites?
			{
				char string[MAX_HOSTNAMELENGTH] = { 0 };
				char addr[MAX_ADDRESSLENGTH] = { 0 };

				string[0] = addr[0] = '\0';
				Q_strncpyz(string, UI_Cvar_VariableString("ui_favoriteName"), sizeof string);
				Q_strncpyz(addr, UI_Cvar_VariableString("ui_favoriteAddress"), sizeof addr);
				if (/*strlen(name) > 0 &&*/ strlen(addr) > 0)
				{
					int res = 0;
					res = trap->LAN_AddServer(AS_FAVORITES, string, addr);
					if (res == 0)
					{
						// server already in the list
						Com_Printf("Favorite already in list\n");
					}
					else if (res == -1)
					{
						// list full
						Com_Printf("Favorite list full\n");
					}
					else
					{
						// successfully added
						Com_Printf("Added favorite server %s\n", addr);
					}
				}
			}
		}
		else if (Q_stricmp(name, "orders") == 0)
		{
			const char* orders = NULL;
			if (String_Parse(args, &orders))
			{
				int selectedPlayer = trap->Cvar_VariableValue("cg_selectedPlayer");
				if (selectedPlayer < uiInfo.myTeamCount)
				{
					Q_strncpyz(buff, orders, sizeof buff);
					trap->Cmd_ExecuteText(EXEC_APPEND, va(buff, uiInfo.teamclientNums[selectedPlayer]));
					trap->Cmd_ExecuteText(EXEC_APPEND, "\n");
				}
				else
				{
					int i = 0;
					for (i = 0; i < uiInfo.myTeamCount; i++)
					{
						if (uiInfo.playerNumber == uiInfo.teamclientNums[i])
						{
							continue;
						}
						Com_sprintf(buff, sizeof buff, orders, uiInfo.teamclientNums[i]);
						trap->Cmd_ExecuteText(EXEC_APPEND, buff);
						trap->Cmd_ExecuteText(EXEC_APPEND, "\n");
					}
				}
				trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
				trap->Key_ClearStates();
				trap->Cvar_Set("cl_paused", "0");
				Menus_CloseAll();
			}
		}
		else if (Q_stricmp(name, "voiceOrdersTeam") == 0)
		{
			const char* orders = NULL;
			if (String_Parse(args, &orders))
			{
				int selectedPlayer = trap->Cvar_VariableValue("cg_selectedPlayer");
				if (selectedPlayer == uiInfo.myTeamCount)
				{
					trap->Cmd_ExecuteText(EXEC_APPEND, orders);
					trap->Cmd_ExecuteText(EXEC_APPEND, "\n");
				}
				trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
				trap->Key_ClearStates();
				trap->Cvar_Set("cl_paused", "0");
				Menus_CloseAll();
			}
		}
		else if (Q_stricmp(name, "voiceOrders") == 0)
		{
			const char* orders = NULL;
			if (String_Parse(args, &orders))
			{
				int selectedPlayer = trap->Cvar_VariableValue("cg_selectedPlayer");

				if (selectedPlayer == uiInfo.myTeamCount)
				{
					selectedPlayer = -1;
					Q_strncpyz(buff, orders, sizeof buff);
					trap->Cmd_ExecuteText(EXEC_APPEND, va(buff, selectedPlayer));
				}
				else
				{
					Q_strncpyz(buff, orders, sizeof buff);
					trap->Cmd_ExecuteText(EXEC_APPEND, va(buff, uiInfo.teamclientNums[selectedPlayer]));
				}
				trap->Cmd_ExecuteText(EXEC_APPEND, "\n");

				trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
				trap->Key_ClearStates();
				trap->Cvar_Set("cl_paused", "0");
				Menus_CloseAll();
			}
		}
		else if (Q_stricmp(name, "setForce") == 0)
		{
			const char* forceName = NULL;

			if (String_Parse(args, &forceName))
			{
				if (Q_stricmp("none", forceName) == 0)
				{
					UI_UpdateClientForcePowers(NULL);
				}
				else if (Q_stricmp("same", forceName) == 0)
				{
					//stay on current team
					int myTeam = (int)trap->Cvar_VariableValue("ui_myteam");
					if (myTeam != TEAM_SPECTATOR)
					{
						UI_UpdateClientForcePowers(UI_TeamName(myTeam));
						//will cause him to respawn, if it's been 5 seconds since last one
					}
					else
					{
						UI_UpdateClientForcePowers(NULL); //just update powers
					}
				}
				else
				{
					UI_UpdateClientForcePowers(forceName);
				}
			}
			else
			{
				UI_UpdateClientForcePowers(NULL);
			}
		}
		else if (Q_stricmp(name, "setsiegeclassandteam") == 0)
		{
			int team = (int)trap->Cvar_VariableValue("ui_holdteam");
			int oldteam = (int)trap->Cvar_VariableValue("ui_startsiegeteam");
			qboolean goTeam = qtrue;
			char newclassString[512] = { 0 };
			char startclassString[512] = { 0 };

			trap->Cvar_VariableStringBuffer("ui_mySiegeClass", newclassString, sizeof newclassString);
			trap->Cvar_VariableStringBuffer("ui_startsiegeclass", startclassString, sizeof startclassString);

			// Was just a spectator - is still just a spectator
			if (oldteam == team && oldteam == 3)
			{
				goTeam = qfalse;
			}
			// If new team and class match old team and class, just return to the game.
			else if (oldteam == team)
			{
				// Classes match?
				if (g_UIGloballySelectedSiegeClass != -1)
				{
					if (strcmp(startclassString, bgSiegeClasses[g_UIGloballySelectedSiegeClass].name) == 0)
					{
						goTeam = qfalse;
					}
				}
			}

			if (goTeam)
			{
				if (team == 1) // Team red
				{
					trap->Cvar_Set("ui_team", va("%d", team));
				}
				else if (team == 2) // Team blue
				{
					trap->Cvar_Set("ui_team", va("%d", team));
				}
				else if (team == 3) // Team spectator
				{
					trap->Cvar_Set("ui_team", va("%d", team));
				}

				if (g_UIGloballySelectedSiegeClass != -1)
				{
					trap->Cmd_ExecuteText(EXEC_APPEND,
						va("siegeclass \"%s\"\n",
							bgSiegeClasses[g_UIGloballySelectedSiegeClass].name));
				}
			}
		}
		else if (Q_stricmp(name, "setBotButton") == 0)
		{
			UI_SetBotButton();
		}
		else if (Q_stricmp(name, "saveTemplate") == 0)
		{
			UI_SaveForceTemplate();
		}
		else if (Q_stricmp(name, "refreshForce") == 0)
		{
			UI_UpdateForcePowers();
		}
		else if (Q_stricmp(name, "glCustom") == 0)
		{
			trap->Cvar_Set("ui_r_glCustom", "4");
		}
		else if (Q_stricmp(name, "closedatapad") == 0)
		{
			UI_DatapadClose();
		}
		// (SP's datapad: the arrows; the cgame's commands)
		else if (Q_stricmp(name, "nextDataPadForcePower") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpforcenext\n");
		}
		else if (Q_stricmp(name, "prevDataPadForcePower") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpforceprev\n");
		}
		else if (Q_stricmp(name, "nextDataPadWeapon") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpweapnext\n");
		}
		else if (Q_stricmp(name, "prevDataPadWeapon") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpweapprev\n");
		}
		else if (Q_stricmp(name, "nextDataPadInventory") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpinvnext\n");
		}
		else if (Q_stricmp(name, "prevDataPadInventory") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpinvprev\n");
		}
		else if (Q_stricmp(name, "setMovesListDefault") == 0)
		{
			uiInfo.movesTitleIndex = 2;
			if (UI_InDatapad())
			{
				// the figure at once: SP's menu only sets it up when the mouse moves
				char* set = "setMoveCharacter";
				UI_RunMenuScript(&set);
			}
		}
		else if (Q_stricmp(name, "resetMovesList") == 0)
		{
			menuDef_t* menu = NULL;
			menu = UI_MovesMenu();
			//update saber models
			if (menu)
			{
				itemDef_t* item = Menu_FindItemByName(menu, "character");
				if (item)
				{
					UI_SaberAttachToChar(item);
				}
			}

			trap->Cvar_Set("ui_move_desc", " ");
		}
		else if (Q_stricmp(name, "resetcharacterlistboxes") == 0)
		{
			UI_ResetCharacterListBoxes();
		}
		else if (Q_stricmp(name, "setMoveCharacter") == 0)
		{
			menuDef_t* menu = NULL;
			int animRunLength = 0;

			UI_GetCharacterCvars();

			uiInfo.movesTitleIndex = 0;
			if (UI_InDatapad())
			{
				// (the list stays with the title shown above it)
				uiInfo.movesTitleIndex = Com_Clampi(0, MD_MOVE_TITLE_MAX - 1, (int)trap->Cvar_VariableValue("ui_move_title"));
			}

			menu = UI_MovesMenu();

			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "character");
				if (item)
				{
					modelDef_t* modelPtr = NULL;
					modelPtr = item->typeData.model;
					if (modelPtr)
					{
						char skin[MAX_QPATH] = { 0 };

						uiInfo.movesBaseAnim = datapadMoveTitleBaseAnims[uiInfo.movesTitleIndex];
						ItemParse_model_g2anim_go(item, uiInfo.movesBaseAnim);
						uiInfo.moveAnimTime = 0;

						Com_sprintf(skin, sizeof skin, "models/players/%s/model.glm",
							UI_Cvar_VariableString("ui_char_model"));
						ItemParse_asset_model_go(item, skin, &animRunLength);

						UI_UpdateCharacterSkin();
						UI_SaberAttachToChar(item);
					}
				}
			}
		}
		else if (Q_stricmp(name, "character") == 0)
		{
			UI_UpdateCharacter(qfalse);
		}
		else if (Q_stricmp(name, "characterchanged") == 0)
		{
			UI_UpdateCharacter(qtrue);
		}
		else if (Q_stricmp(name, "updatecharcvars") == 0
			|| Q_stricmp(name, "updatecharmodel") == 0)
		{
			UI_UpdateCharacterCvars();
		}
		else if (Q_stricmp(name, "getcharcvars") == 0)
		{
			UI_GetCharacterCvars();
		}
		else if (Q_stricmp(name, "char_skin") == 0)
		{
			UI_UpdateCharacterSkin();
		}
		else if (Q_stricmp(name, "setui_dualforcepower") == 0)
		{
			int forcePowerDisable = trap->Cvar_VariableValue("g_forcePowerDisable");
			int	i = 0, forceBitFlag = 0;

			// Turn off all powers but a few
			for (i = 0; i < NUM_FORCE_POWERS; i++)
			{
				if ((i != FP_LEVITATION) &&
					(i != FP_PUSH) &&
					(i != FP_PULL) &&
					(i != FP_SABERTHROW) &&
					(i != FP_SABER_DEFENSE) &&
					(i != FP_SABER_OFFENSE))
				{
					forceBitFlag |= (1 << i);
				}
			}

			if (forcePowerDisable == 0)
			{
				trap->Cvar_Set("ui_dualforcepower", "0");
			}
			else if (forcePowerDisable == forceBitFlag)
			{
				trap->Cvar_Set("ui_dualforcepower", "2");
			}
			else
			{
				trap->Cvar_Set("ui_dualforcepower", "1");
			}
		}
		else if (Q_stricmp(name, "dualForcePowers") == 0)
		{
			int	dualforcePower = 0, i = 0, forcePowerDisable = 0;
			dualforcePower = trap->Cvar_VariableValue("ui_dualforcepower");

			if (dualforcePower == 0)	// All force powers
			{
				forcePowerDisable = 0;
			}
			else if (dualforcePower == 1)	// Remove All force powers
			{
				// It was set to something, so might as well make sure it got all flags set.
				for (i = 0; i < NUM_FORCE_POWERS; i++)
				{
					forcePowerDisable |= (1 << i);
				}
			}
			else if (dualforcePower == 2)	// Limited force powers
			{
				forcePowerDisable = 0;

				// Turn off all powers but a few
				for (i = 0; i < NUM_FORCE_POWERS; i++)
				{
					if ((i != FP_LEVITATION) &&
						(i != FP_PUSH) &&
						(i != FP_PULL) &&
						(i != FP_SABERTHROW) &&
						(i != FP_SABER_DEFENSE) &&
						(i != FP_SABER_OFFENSE))
					{
						forcePowerDisable |= (1 << i);
					}
				}
			}

			trap->Cvar_Set("g_forcePowerDisable", va("%i", forcePowerDisable));
		}
		else if (Q_stricmp(name, "forcePowersDisable") == 0)
		{
			int	forcePowerDisable = 0, i = 0;

			forcePowerDisable = trap->Cvar_VariableValue("g_forcePowerDisable");

			// It was set to something, so might as well make sure it got all flags set.
			if (forcePowerDisable)
			{
				for (i = 0; i < NUM_FORCE_POWERS; i++)
				{
					forcePowerDisable |= (1 << i);
				}

				trap->Cvar_Set("g_forcePowerDisable", va("%i", forcePowerDisable));
			}
		}
		else if (Q_stricmp(name, "weaponDisable") == 0)
		{
			int	weaponDisable = 0, i = 0;
			const char* cvarString = NULL;

			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_DUEL ||
				uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_POWERDUEL)
			{
				cvarString = "g_duelWeaponDisable";
			}
			else
			{
				cvarString = "g_weaponDisable";
			}

			weaponDisable = trap->Cvar_VariableValue(cvarString);

			// It was set to something, so might as well make sure it got all flags set.
			if (weaponDisable)
			{
				for (i = 0; i < WP_NUM_WEAPONS; i++)
				{
					if (i != WP_SABER)
					{
						WP_MASK_ADD(weaponDisable, i);
					}
				}

				trap->Cvar_Set(cvarString, va("%i", weaponDisable));
			}
		}
		// If this is siege, change all the bots to humans, because we faked it earlier
		//  swapping humans for bots on the menu
		else if (Q_stricmp(name, "setSiegeNoBots") == 0)
		{
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SIEGE)
			{
				int i = 0;
				int redValue = 0;
				int blueValue = 0;
				//hmm, I guess I'll set bot_minplayers to 0 here too. -rww
				trap->Cvar_Set("bot_minplayers", "0");

				for (i = 1; i < 9; i++)
				{
					blueValue = trap->Cvar_VariableValue(va("ui_blueteam%i", i));
					if (blueValue > 1)
					{
						trap->Cvar_Set(va("ui_blueteam%i", i), "1");
					}

					redValue = trap->Cvar_VariableValue(va("ui_redteam%i", i));
					if (redValue > 1)
					{
						trap->Cvar_Set(va("ui_redteam%i", i), "1");
					}
				}
			}
		}
		else if (Q_stricmp(name, "clearmouseover") == 0)
		{
			menuDef_t* menu = Menu_GetFocused();

			if (menu)
			{
				itemDef_t* item = NULL;
				int count = 0, j = 0;
				const char* itemName = NULL;
				String_Parse(args, &itemName);

				count = Menu_ItemsMatchingGroup(menu, itemName);

				for (j = 0; j < count; j++)
				{
					item = Menu_GetMatchingItemByNumber(menu, j, itemName);
					if (item != NULL)
					{
						item->window.flags &= ~WINDOW_MOUSEOVER;
					}
				}
			}
		}
		else if (Q_stricmp(name, "updateForceStatus") == 0)
		{
			UpdateForceStatus();
		}
		else if (Q_stricmp(name, "update") == 0)
		{
			if (String_Parse(args, &name2))
			{
				UI_Update(name2);
			}
		}
		else if (Q_stricmp(name, "setBotButtons") == 0)
		{
			UpdateBotButtons();
		}
		else if (Q_stricmp(name, "getsabercvars") == 0)
		{
			UI_GetSaberCvars();
		}
		else if (Q_stricmp(name, "setsaberboxesandhilts") == 0)
		{
			UI_SetSaberBoxesandHilts();
		}
		else if (Q_stricmp(name, "saber_type") == 0)
		{
			UI_UpdateSaberType();
		}
		else if (Q_stricmp(name, "saber_hilt") == 0)
		{
			UI_UpdateSaberHilt(qfalse);
		}
		else if (Q_stricmp(name, "saber_custom") == 0)
		{// the saber builder's page for the first saber
			UI_CustomSaberSetup(0);
			UI_UpdateSaberHilt(qfalse);
		}
		else if (Q_stricmp(name, "saber2_custom") == 0)
		{// and for the second
			UI_CustomSaberSetup(1);
			UI_UpdateSaberHilt(qtrue);
		}
		else if (Q_stricmp(name, "saber_color") == 0)
		{
			UI_UpdateSaberColor(qfalse);
		}
		else if (Q_stricmp(name, "setscreensaberhilt") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "hiltbut");
				if (item)
				{
					if (saberSingleHiltInfo[item->cursorPos])
					{
						trap->Cvar_Set("ui_saber", saberSingleHiltInfo[item->cursorPos]);
					}
				}
			}
		}
		else if (Q_stricmp(name, "setscreensaberhilt1") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "hiltbut1");
				if (item)
				{
					if (saberSingleHiltInfo[item->cursorPos])
					{
						trap->Cvar_Set("ui_saber", saberSingleHiltInfo[item->cursorPos]);
					}
				}
			}
		}
		else if (Q_stricmp(name, "setscreensaberhilt2") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "hiltbut2");
				if (item)
				{
					if (saberSingleHiltInfo[item->cursorPos])
					{
						trap->Cvar_Set("ui_saber2", saberSingleHiltInfo[item->cursorPos]);
					}
				}
			}
		}
		else if (Q_stricmp(name, "setscreensaberstaff") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "hiltbut_staves");
				if (item)
				{
					if (saberSingleHiltInfo[item->cursorPos])
					{
						trap->Cvar_Set("ui_saber", saberStaffHiltInfo[item->cursorPos]);
					}
				}
			}
		}
		else if (Q_stricmp(name, "saber2_hilt") == 0)
		{
			UI_UpdateSaberHilt(qtrue);
		}
		else if (Q_stricmp(name, "saber2_color") == 0)
		{
			UI_UpdateSaberColor(qtrue);
		}
		else if (Q_stricmp(name, "updatesabercvars") == 0)
		{
			UI_UpdateSaberCvars();
		}
		else if (Q_stricmp(name, "updatesiegeobjgraphics") == 0)
		{
			int team = (int)trap->Cvar_VariableValue("ui_team");
			trap->Cvar_Set("ui_holdteam", va("%d", team));

			UI_UpdateSiegeObjectiveGraphics();
		}
		else if (Q_stricmp(name, "setsiegeobjbuttons") == 0)
		{
			const char* itemArg = NULL;
			const char* cvarLitArg = NULL;
			const char* cvarNormalArg = NULL;
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				// Set the new item to the background
				if (String_Parse(args, &itemArg))
				{
					itemDef_t* item = NULL;
					char string[512] = { 0 };
					// Set the old button to it's original background
					trap->Cvar_VariableStringBuffer("currentObjMapIconItem", string, sizeof string);
					item = Menu_FindItemByName(menu, string);
					if (item)
					{
						char string2[512] = { 0 };
						// A cvar holding the name of a cvar - how crazy is that?
						trap->Cvar_VariableStringBuffer("currentObjMapIconBackground", string, sizeof string);
						trap->Cvar_VariableStringBuffer(string, string2, sizeof string2);
						Menu_SetItemBackground(menu, item->window.name, string2);

						// Re-enable this button
						Menu_ItemDisable(menu, item->window.name, qfalse);
					}

					// Set the new item to the given background
					item = Menu_FindItemByName(menu, itemArg);
					if (item)
					{
						// store item name
						trap->Cvar_Set("currentObjMapIconItem", item->window.name);
						if (String_Parse(args, &cvarNormalArg))
						{
							// Store normal background
							trap->Cvar_Set("currentObjMapIconBackground", cvarNormalArg);
							// Get higlight background
							if (String_Parse(args, &cvarLitArg))
							{
								// set hightlight background
								trap->Cvar_VariableStringBuffer(cvarLitArg, string, sizeof string);
								Menu_SetItemBackground(menu, item->window.name, string);
								// Disable button
								Menu_ItemDisable(menu, item->window.name, qtrue);
							}
						}
					}
				}
			}
		}
		else if (Q_stricmp(name, "updatesiegeclasscnt") == 0)
		{
			const char* forceName = NULL;

			if (String_Parse(args, &forceName))
			{
				UI_SiegeClassCnt(atoi(forceName));
			}
		}
		else if (Q_stricmp(name, "updatesiegecvars") == 0)
		{
			int team = 0, baseClass = 0;

			team = (int)trap->Cvar_VariableValue("ui_holdteam");
			baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

			UI_UpdateCvarsForClass(team, baseClass, 0);
		}
		// Save current team and class
		else if (Q_stricmp(name, "setteamclassicons") == 0)
		{
			int team = (int)trap->Cvar_VariableValue("ui_holdteam");
			char classString[512] = { 0 };

			trap->Cvar_VariableStringBuffer("ui_mySiegeClass", classString, sizeof classString);

			trap->Cvar_Set("ui_startsiegeteam", va("%d", team));
			trap->Cvar_Set("ui_startsiegeclass", classString);

			// If player is already on a team, set up icons to show it.
			UI_FindCurrentSiegeTeamClass();
		}
		else if (Q_stricmp(name, "updatesiegeweapondesc") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "base_class_weapons_feed");
				if (item)
				{
					char info[MAX_INFO_VALUE] = { 0 };
					trap->Cvar_VariableStringBuffer(va("ui_class_weapondesc%i", item->cursorPos), info,
						sizeof info);
					trap->Cvar_Set("ui_itemforceinvdesc", info);
				}
			}
		}
		else if (Q_stricmp(name, "updatesiegeinventorydesc") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "base_class_inventory_feed");
				if (item)
				{
					char info[MAX_INFO_VALUE] = { 0 };
					trap->Cvar_VariableStringBuffer(va("ui_class_itemdesc%i", item->cursorPos), info, sizeof info);
					trap->Cvar_Set("ui_itemforceinvdesc", info);
				}
			}
		}
		else if (Q_stricmp(name, "updatesiegeforcedesc") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "base_class_force_feed");
				if (item)
				{
					int i = 0;
					char info[MAX_STRING_CHARS] = { 0 };

					trap->Cvar_VariableStringBuffer(va("ui_class_power%i", item->cursorPos), info, sizeof info);

					//count them up
					for (i = 0; i < NUM_FORCE_POWERS; i++)
					{
						if (strcmp(HolocronIcons[i], info) == 0)
						{
							trap->Cvar_Set("ui_itemforceinvdesc", forcepowerDesc[i]);
						}
					}
				}
			}
		}
		else if (Q_stricmp(name, "resetitemdescription") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "itemdescription");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
						listPtr->cursorPos = 0;
					}
					item->cursorPos = 0;
				}
			}
		}
		else if (Q_stricmp(name, "resetsiegelistboxes") == 0)
		{
			menuDef_t* menu = NULL;
			itemDef_t* item = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				item = Menu_FindItemByName(menu, "description");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}
			}

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				item = Menu_FindItemByName(menu, "base_class_weapons_feed");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}

				item = Menu_FindItemByName(menu, "base_class_inventory_feed");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}

				item = Menu_FindItemByName(menu, "base_class_force_feed");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}
			}
		}
		else if (Q_stricmp(name, "updatesiegestatusicons") == 0)
		{
			UI_UpdateSiegeStatusIcons();
		}
		else if (Q_stricmp(name, "setcurrentNetMap") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "maplist");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						trap->Cvar_Set("ui_currentNetMap", va("%d", listPtr->cursorPos));
					}
				}
			}
		}
		else if (Q_stricmp(name, "adminSyncGametype") == 0)
		{
			// The admin menu's change map panel (2026-12-11): its game type selector (UI_NETGAMETYPE) starts at the game
			// being played, the map list shows that game type's maps and the map being played is picked. Changing the game
			// type there lists that type's maps (UI_NetGameType_HandleKey); "Adminchangemap" sends the type with the map.
			char info[MAX_INFO_STRING] = { 0 };
			const char* mapName;
			int gametype, gt = 0, sel = 0, shown = 0;

			trap->GetConfigString(CS_SERVERINFO, info, sizeof info);
			gametype = atoi(Info_ValueForKey(info, "g_gametype"));
			mapName = Info_ValueForKey(info, "mapname");
			for (gt = 0; gt < uiInfo.numGameTypes; gt++)
			{
				if (uiInfo.gameTypes[gt].gtEnum == gametype)
				{
					trap->Cvar_Set("ui_netGametype", va("%d", gt));
					trap->Cvar_Update(&ui_netGametype);
					trap->Cvar_Set("ui_actualNetGametype", va("%d", gametype));
					trap->Cvar_Update(&ui_actualNetGametype);
					break;
				}
			}
			UI_MapCountByGameType(qfalse);
			for (int i = 0; i < uiInfo.mapCount; i++)
			{
				if (!uiInfo.mapList[i].active)
				{
					continue;
				}
				if (mapName[0] && !Q_stricmp(uiInfo.mapList[i].mapLoadName, mapName))
				{
					sel = shown;
					break;
				}
				shown++;
			}
			Menu_SetFeederSelection(NULL, FEEDER_ALLMAPS, sel, "ingame_admin");
			// the new map's NPCs and bots start as they are now (2026-12-12): g_allowNPC and bot_minplayers from the
			// server info (as the launcher's Allow NPCs / Bots rows)
			{
				const char* slotIndex = Info_ValueForKey(info, "g_allowNPC");
				const char* bots = Info_ValueForKey(info, "bot_minplayers");

				trap->Cvar_Set("ui_adminAllowNPC", slotIndex[0] ? (atoi(slotIndex) ? "1" : "0") : "1");
				trap->Cvar_Set("ui_adminBots", bots[0] ? va("%d", atoi(bots)) : "0");
			}
		}
		else if (Q_stricmp(name, "resetmaplist") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "maplist");
				if (item)
				{
					uiInfo.uiDC.feederSelection(item->special, item->cursorPos, item);
				}
			}
		}
		else if (Q_stricmp(name, "getmousepitch") == 0)
		{
			trap->Cvar_Set("ui_mousePitch", trap->Cvar_VariableValue("m_pitch") >= 0 ? "0" : "1");
		}
		else if (Q_stricmp(name, "clampmaxplayers") == 0)
		{
			UI_ClampMaxPlayers();
		}
		else if (Q_stricmp(name, "LaunchSP") == 0)
		{
			// TODO for MAC_PORT
		}
		else if (Q_stricmp(name, "loadmissionselectmenu") == 0)
		{
			//used by menus to load up the approprate menus for the mission selection menus
			trap->Cmd_ExecuteText(EXEC_APPEND, "disconnect\n");
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("main");
		}
		else if (Q_stricmp(name, "AdminMenuKick") == 0)
		{
			if (uiInfo.playerIndex >= 0 && uiInfo.playerIndex < uiInfo.playerCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND, va("Adminkick \"%i\"\n", uiInfo.playerIndexes[uiInfo.playerIndex]));
			}
		}
		else if (Q_stricmp(name, "AdminMenuChangeMap") == 0)
		{
			if (ui_netGametype.integer >= 0 && ui_netGametype.integer < uiInfo.numGameTypes && ui_currentNetMap.integer >= 0 && ui_currentNetMap.integer < uiInfo.mapCount)
			{
				// with the panel's Allow NPCs and Bots (2026-12-12, as the launcher)
				trap->Cmd_ExecuteText(EXEC_APPEND, va("Adminchangemap %i %s %i %i\n", uiInfo.gameTypes[ui_netGametype.integer].gtEnum,
					uiInfo.mapList[ui_currentNetMap.integer].mapLoadName, trap->Cvar_VariableValue("ui_adminAllowNPC") ? 1 : 0,
					(int)trap->Cvar_VariableValue("ui_adminBots")));
			}
		}
		else if (Q_stricmp(name, "AdminMenuPunish") == 0)
		{
			if (uiInfo.playerIndex >= 0 && uiInfo.playerIndex < uiInfo.playerCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND, va("Adminpunish \"%i\"\n", uiInfo.playerIndexes[uiInfo.playerIndex]));
			}
		}
		else if (Q_stricmp(name, "AdminMenuPlayer") == 0 || Q_stricmp(name, "AdminMenuCommand") == 0)
		{
			// The admin menu's new panels (2026-11-18): "uiScript AdminMenuPlayer <command> [cvar...]" runs an admin
			// command on the player picked in the list, "uiScript AdminMenuCommand <command> [cvar...]" one without a
			// player; each cvar's value goes after it (a time, a reason, a message, a ban id)
			const qboolean on_player = Q_stricmp(name, "AdminMenuPlayer") == 0 ? qtrue : qfalse;
			const char* word = NULL;
			char command[64] = { 0 };
			char line[512] = { 0 };

			if (!String_Parse(args, &word) || !word || !word[0] || strpbrk(word, ";\"\n\r "))
			{
				return;
			}
			Q_strncpyz(command, word, sizeof command);
			if (on_player)
			{
				if (uiInfo.playerIndex < 0 || uiInfo.playerIndex >= uiInfo.playerCount)
				{
					return;
				}
				Com_sprintf(line, sizeof line, "%s \"%i\"", command, uiInfo.playerIndexes[uiInfo.playerIndex]);
			}
			else
			{
				Q_strncpyz(line, command, sizeof line);
			}
			while (String_Parse(args, &word) && word && word[0] && word[0] != ';')
			{
				char value[256] = { 0 };
				Q_strncpyz(value, UI_Cvar_VariableString(word), sizeof value);
				Q_strstrip(value, ";\"\n\r", "    ");
				if (value[0])
				{
					Q_strcat(line, sizeof line, " ");
					Q_strcat(line, sizeof line, value);
				}
			}
			Q_strcat(line, sizeof line, "\n");
			trap->Cmd_ExecuteText(EXEC_APPEND, line);
		}
		else if (Q_stricmp(name, "AdminMenuSpawnHolocron") == 0)
		{
			char typeBuf[MAX_QPATH] = { 0 };
			const char* raw = UI_Cvar_VariableString("ui_selectedHolocron");

			// Defensive: no value, bail
			if (!raw || !raw[0])
			{
				return;
			}

			// Make a real copy, avoid dangling cvar pointer
			Q_strncpyz(typeBuf, raw, sizeof(typeBuf));

			if (!typeBuf[0])
			{
				return;
			}

			// Build command safely, no va()
			char cmd[256] = { 0 };
			Com_sprintf(cmd, sizeof(cmd), "addholocron \"%s\"\n", typeBuf);

			trap->Cmd_ExecuteText(EXEC_APPEND, cmd);
		}
		else
		{
			Com_Printf("unknown UI script %s\n", name);
		}
	}
}
#endif

/*
=================
UI_GetValue
=================
*/
static float UI_GetValue(int ownerDraw)
{
	return 0;
}

#ifdef SP_GAME
//Force Warnings
enum
{
	FW_VERY_LIGHT = 0,
	FW_SEMI_LIGHT,
	FW_NEUTRAL,
	FW_SEMI_DARK,
	FW_VERY_DARK
};

const char* lukeForceStatusSounds[] =
{
	"sound/chars/luke/misc/MLUK_03.mp3", // Very Light
	"sound/chars/luke/misc/MLUK_04.mp3", // Semi Light
	"sound/chars/luke/misc/MLUK_05.mp3", // Neutral
	"sound/chars/luke/misc/MLUK_01.mp3", // Semi dark
	"sound/chars/luke/misc/MLUK_02.mp3", // Very dark
};

const char* kyleForceStatusSounds[] =
{
	"sound/chars/kyle/misc/MKYK_05.mp3", // Very Light
	"sound/chars/kyle/misc/MKYK_04.mp3", // Semi Light
	"sound/chars/kyle/misc/MKYK_03.mp3", // Neutral
	"sound/chars/kyle/misc/MKYK_01.mp3", // Semi dark
	"sound/chars/kyle/misc/MKYK_02.mp3", // Very dark
};

static void UI_CalcForceStatus()
{
	short index = 0;
	qboolean lukeFlag = qtrue;
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player
	char value[256];

	if (!cl)
	{
		return;
	}
	const playerState_t* p_state = cl->gentity->client;

	if (!cl->gentity || !cl->gentity->client)
	{
		return;
	}

	memset(value, 0, sizeof value);

	const float lightSide = p_state->forcePowerLevel[FP_HEAL] +
		p_state->forcePowerLevel[FP_TELEPATHY] +
		p_state->forcePowerLevel[FP_PROTECT] +
		p_state->forcePowerLevel[FP_ABSORB] +
		p_state->forcePowerLevel[FP_STASIS] +
		p_state->forcePowerLevel[FP_GRASP] +
		p_state->forcePowerLevel[FP_REPULSE] +
		p_state->forcePowerLevel[FP_BLAST] +
		p_state->forcePowerLevel[FP_BLINDING] +
		p_state->forcePowerLevel[FP_PROJECTION];

	const float darkSide = p_state->forcePowerLevel[FP_GRIP] +
		p_state->forcePowerLevel[FP_LIGHTNING] +
		p_state->forcePowerLevel[FP_RAGE] +
		p_state->forcePowerLevel[FP_DRAIN] +
		p_state->forcePowerLevel[FP_DESTRUCTION] +
		p_state->forcePowerLevel[FP_LIGHTNING_STRIKE] +
		p_state->forcePowerLevel[FP_FEAR] +
		p_state->forcePowerLevel[FP_DEADLYSIGHT] +
		p_state->forcePowerLevel[FP_INSANITY] +
		p_state->forcePowerLevel[FP_DARK_STASIS];

	const float total = lightSide + darkSide;

	const float percent = lightSide / total;

	const short who = Q_irand(0, 100);
	if (percent >= 0.90f) //  90 - 100%
	{
		index = FW_VERY_LIGHT;
		if (who < 50)
		{
			strcpy(value, "vlk"); // Very light Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "vll"); // Very light Luke
		}
	}
	else if (percent > 0.60f)
	{
		index = FW_SEMI_LIGHT;
		if (who < 50)
		{
			strcpy(value, "slk"); // Semi-light Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "sll"); // Semi-light light Luke
		}
	}
	else if (percent > 0.40f)
	{
		index = FW_NEUTRAL;
		if (who < 50)
		{
			strcpy(value, "ntk"); // Neutral Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "ntl"); // Netural Luke
		}
	}
	else if (percent > 0.10f)
	{
		index = FW_SEMI_DARK;
		if (who < 50)
		{
			strcpy(value, "sdk"); // Semi-dark Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "sdl"); // Semi-Dark Luke
		}
	}
	else
	{
		index = FW_VERY_DARK;
		if (who < 50)
		{
			strcpy(value, "vdk"); // Very dark Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "vdl"); // Very Dark Luke
		}
	}

	Cvar_Set("ui_forcestatus", value);

	if (lukeFlag)
	{
		DC->startLocalSound(DC->registerSound(lukeForceStatusSounds[index], qfalse), CHAN_VOICE);
	}
	else
	{
		DC->startLocalSound(DC->registerSound(kyleForceStatusSounds[index], qfalse), CHAN_VOICE);
	}
}

/*
=================
UI_StopCinematic
=================
*/
static void UI_StopCinematic(int handle)
{
	if (handle >= 0)
	{
		trap_CIN_StopCinematic(handle);
	}
	else
	{
		handle = abs(handle);
		if (handle == UI_MAPCINEMATIC)
		{
			// FIXME - BOB do we need this?
			//			if (uiInfo.mapList[ui_currentMap.integer].cinematic >= 0)
			//			{
			//				trap_CIN_StopCinematic(uiInfo.mapList[ui_currentMap.integer].cinematic);
			//				uiInfo.mapList[ui_currentMap.integer].cinematic = -1;
			//			}
		}
		else if (handle == UI_NETMAPCINEMATIC)
		{
			// FIXME - BOB do we need this?
			//			if (uiInfo.serverStatus.currentServerCinematic >= 0)
			//			{
			//				trap_CIN_StopCinematic(uiInfo.serverStatus.currentServerCinematic);
			//				uiInfo.serverStatus.currentServerCinematic = -1;
			//			}
		}
		else if (handle == UI_CLANCINEMATIC)
		{
			// FIXME - BOB do we need this?
			//			int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
			//			if (i >= 0 && i < uiInfo.teamCount)
			//			{
			//				if (uiInfo.teamList[i].cinematic >= 0)
			//				{
			//					trap_CIN_StopCinematic(uiInfo.teamList[i].cinematic);
			//					uiInfo.teamList[i].cinematic = -1;
			//				}
			//			}
		}
	}
}

static void UI_HandleLoadSelection()
{
	Cvar_Set("ui_SelectionOK", va("%d", s_savegame.currentLine < s_savegame.saveFileCnt));
	if (s_savegame.currentLine >= s_savegame.saveFileCnt)
		return;
#ifdef JK2_MODE
	Cvar_Set("ui_gameDesc", s_savedata[s_savegame.currentLine].currentSaveFileComments);	// set comment

	if (!ui.SG_GetSaveImage(s_savedata[s_savegame.currentLine].currentSaveFileName, &screenShotBuf))
	{
		memset(screenShotBuf, 0, (SG_SCR_WIDTH * SG_SCR_HEIGHT * 4));
	}
#endif
}

/*
=================
UI_FeederCount
=================
*/
static int UI_FeederCount(const float feederID)
{
#else
static void UI_GetTeamColor(vec4_t* color)
{}

static void UI_SetSiegeTeams(void)
{
	static char info[MAX_INFO_VALUE];
	char* mapname = NULL;
	char levelname[MAX_QPATH] = { 0 };
	static char btime[1024];
	static char teams[2048];
	static char teamInfo[MAX_SIEGE_INFO_SIZE];
	static char team1[1024];
	static char team2[1024];
	fileHandle_t f = 0;

	// Get the map name from the server info
	if (trap->GetConfigString(CS_SERVERINFO, info, sizeof info))
	{
		mapname = Info_ValueForKey(info, "mapname");
	}

	if (!mapname || !mapname[0])
	{
		return;
	}

	const int gametype = atoi(Info_ValueForKey(info, "g_gametype"));

	// If the server we are connected to is not siege we cannot choose a class anyway
	if (gametype != GT_SIEGE)
	{
		return;
	}

	Com_sprintf(levelname, sizeof levelname, "maps/%s.siege", mapname);

	if (!levelname[0])
	{
		return;
	}

	const int len = trap->FS_Open(levelname, &f, FS_READ);

	if (!f)
	{
		return;
	}

	if (len >= MAX_SIEGE_INFO_SIZE)
	{
		trap->FS_Close(f);
		return;
	}

	trap->FS_Read(siege_info, len, f);
	siege_info[len] = 0; // ensure null terminated

	trap->FS_Close(f);

	// Found the .siege file
	if (BG_SiegeGetValueGroup(siege_info, "Teams", teams))
	{
		char buf[1024] = { 0 };

		trap->Cvar_VariableStringBuffer("cg_siegeTeam1", buf, 1024);
		if (buf[0] && Q_stricmp(buf, "none"))
		{
			Q_strncpyz(team1, buf, sizeof team1);
		}
		else
		{
			BG_SiegeGetPairedValue(teams, "team1", team1);
		}

		trap->Cvar_VariableStringBuffer("cg_siegeTeam2", buf, 1024);
		if (buf[0] && Q_stricmp(buf, "none"))
		{
			Q_strncpyz(team2, buf, sizeof team2);
		}
		else
		{
			BG_SiegeGetPairedValue(teams, "team2", team2);
		}
	}
	else
	{
		return;
	}

	// Set the team themes so we know what classes to make available for selection
	if (BG_SiegeGetValueGroup(siege_info, team1, teamInfo))
	{
		if (BG_SiegeGetPairedValue(teamInfo, "UseTeam", btime))
		{
			BG_SiegeSetTeamTheme(SIEGETEAM_TEAM1, btime);
		}
	}
	if (BG_SiegeGetValueGroup(siege_info, team2, teamInfo))
	{
		if (BG_SiegeGetPairedValue(teamInfo, "UseTeam", btime))
		{
			BG_SiegeSetTeamTheme(SIEGETEAM_TEAM2, btime);
		}
	}

	siegeTeam1 = BG_SiegeFindThemeForTeam(SIEGETEAM_TEAM1);
	siegeTeam2 = BG_SiegeFindThemeForTeam(SIEGETEAM_TEAM2);

	// set the default description for the default selection
	if (!siegeTeam1 || !siegeTeam1->classes[0])
	{
		Com_Error(ERR_DROP, "Error loading teams in UI");
	}

	Menu_SetFeederSelection(NULL, FEEDER_SIEGE_TEAM1, 0, NULL);
	Menu_SetFeederSelection(NULL, FEEDER_SIEGE_TEAM2, -1, NULL);
}

static void UI_SiegeClassCnt(const int team)
{
	UI_SetSiegeTeams();

	trap->Cvar_Set("ui_infantry_cnt", va("%d", BG_SiegeCountBaseClass(team, 0)));
	trap->Cvar_Set("ui_vanguard_cnt", va("%d", BG_SiegeCountBaseClass(team, 1)));
	trap->Cvar_Set("ui_support_cnt", va("%d", BG_SiegeCountBaseClass(team, 2)));
	trap->Cvar_Set("ui_jedi_cnt", va("%d", BG_SiegeCountBaseClass(team, 3)));
	trap->Cvar_Set("ui_demo_cnt", va("%d", BG_SiegeCountBaseClass(team, 4)));
	trap->Cvar_Set("ui_heavy_cnt", va("%d", BG_SiegeCountBaseClass(team, 5)));
}

/*
==================
UI_MapCountByGameType
==================
*/
static int UI_MapCountByGameType(qboolean singlePlayer)
{
	int c = 0;
	int game = singlePlayer
		? uiInfo.gameTypes[ui_gametype.integer].gtEnum
		: uiInfo.gameTypes[ui_netGametype.integer].gtEnum;

	//Since GT_CTY uses the same entities as CTF, use the same map sets
	if (game == GT_CTY)
		game = GT_CTF;

	for (int i = 0; i < uiInfo.mapCount; i++)
	{
		uiInfo.mapList[i].active = qfalse;
		if (uiInfo.mapList[i].typeBits & 1 << game)
		{
			if (singlePlayer)
			{
				if (!(uiInfo.mapList[i].typeBits & 1 << GT_SINGLE_PLAYER))
				{
					continue;
				}
			}
			c++;
			uiInfo.mapList[i].active = qtrue;
		}
	}
	return c;
}

static qboolean UI_hasSkinForBase(const char* base, const char* team)
{
	char test[1024] = { 0 };
	fileHandle_t f = 0;

	Com_sprintf(test, sizeof test, "models/players/%s/%s/lower_default.skin", base, team);
	trap->FS_Open(test, &f, FS_READ);
	if (f != 0)
	{
		trap->FS_Close(f);
		return qtrue;
	}
	Com_sprintf(test, sizeof test, "models/players/characters/%s/%s/lower_default.skin", base, team);
	trap->FS_Open(test, &f, FS_READ);
	if (f != 0)
	{
		trap->FS_Close(f);
		return qtrue;
	}
	return qfalse;
}

/*
==================
UI_HeadCountByColor
==================
*/
static int UI_HeadCountByColor(void)
{
	char* teamname = NULL;

	int c = 0;

	switch (uiSkinColor)
	{
	case TEAM_BLUE:
		teamname = "/blue";
		break;
	case TEAM_RED:
		teamname = "/red";
		break;
	default:
		teamname = "/default";
	}

	// Count each head with this color
	for (int i = 0; i < uiInfo.q3HeadCount; i++)
	{
		if (uiInfo.q3HeadNames[i][0] && strstr(uiInfo.q3HeadNames[i], teamname))
		{
			c++;
		}
	}
	return c;
}

int Q_isprintext(int c);
int Q_isgraph(int c);
/*
==================
UI_ServerInfoIsValid

Return false if the infostring contains nonprinting characters,
or if the hostname is blank/undefined
==================
*/
static qboolean UI_ServerInfoIsValid(char* info)
{
	char* c = NULL;

	for (c = info; *c; c++)
	{
		if (!Q_isprintext(*(unsigned char*)c)) //isprint
			return qfalse;
	}

	for (c = Info_ValueForKey(info, "hostname"); *c; c++)
	{
		if (Q_isgraph(*(unsigned char*)c)) //isgraph
			return qtrue;
	}

	return qfalse;
}

/*
==================
UI_InsertServerIntoDisplayList
==================
*/
static void UI_InsertServerIntoDisplayList(int num, int position)
{
	static char info[MAX_STRING_CHARS] = { 0 };

	if (position < 0 || position > uiInfo.serverStatus.numDisplayServers)
	{
		return;
	}

	trap->LAN_GetServerInfo(UI_SourceForLAN(), num, info, sizeof info);

	uiInfo.serverStatus.numDisplayServers++;
	for (int i = uiInfo.serverStatus.numDisplayServers; i > position; i--)
	{
		uiInfo.serverStatus.displayServers[i] = uiInfo.serverStatus.displayServers[i - 1];
	}
	uiInfo.serverStatus.displayServers[position] = num;
}

/*
==================
UI_RemoveServerFromDisplayList
==================
*/
static void UI_RemoveServerFromDisplayList(int num)
{
	for (int i = 0; i < uiInfo.serverStatus.numDisplayServers; i++)
	{
		if (uiInfo.serverStatus.displayServers[i] == num)
		{
			uiInfo.serverStatus.numDisplayServers--;
			for (int j = i; j < uiInfo.serverStatus.numDisplayServers; j++)
			{
				uiInfo.serverStatus.displayServers[j] = uiInfo.serverStatus.displayServers[j + 1];
			}
			return;
		}
	}
}

/*
==================
UI_BinaryServerInsertion
==================
*/
static void UI_BinaryServerInsertion(int num)
{
	// use binary search to insert server
	int len = uiInfo.serverStatus.numDisplayServers;
	int mid = len;
	int offset = 0;
	int res = 0;
	while (mid > 0)
	{
		mid = len >> 1;
		//
		res = trap->LAN_CompareServers(UI_SourceForLAN(), uiInfo.serverStatus.sortKey,
			uiInfo.serverStatus.sortDir, num,
			uiInfo.serverStatus.displayServers[offset + mid]);
		// if equal
		if (res == 0)
		{
			UI_InsertServerIntoDisplayList(num, offset + mid);
			return;
		}
		// if larger
		if (res == 1)
		{
			offset += mid;
			len -= mid;
		}
		// if smaller
		else
		{
			len -= mid;
		}
	}
	if (res == 1)
	{
		offset++;
	}
	UI_InsertServerIntoDisplayList(num, offset);
}

/*
==================
UI_BuildServerDisplayList
==================
*/
static void UI_BuildServerDisplayList(int force) {
	int i = 0, count = 0, clients = 0, maxClients = 0, ping = 0, game = 0, len = 0, passw = 0/*, visible*/;
	char info[MAX_STRING_CHARS] = { 0 };
	//	qboolean startRefresh = qtrue; TTimo: unused
	int	lanSource = 0;

	if (!(force || uiInfo.uiDC.realTime > uiInfo.serverStatus.nextDisplayRefresh)) {
		return;
	}
	// if we shouldn't reset
	if (force == 2) {
		force = 0;
	}

	// do motd updates here too
	trap->Cvar_VariableStringBuffer("cl_motdString", uiInfo.serverStatus.motd, sizeof(uiInfo.serverStatus.motd));
	len = strlen(uiInfo.serverStatus.motd);
	if (len == 0) {
		Q_strncpyz(uiInfo.serverStatus.motd, "Welcome to SerenityJediEngine2027 MP!", sizeof(uiInfo.serverStatus.motd));
		len = strlen(uiInfo.serverStatus.motd);
	}
	if (len != uiInfo.serverStatus.motdLen) {
		uiInfo.serverStatus.motdLen = len;
		uiInfo.serverStatus.motdWidth = -1;
	}

	lanSource = UI_SourceForLAN();

	if (force) {
		// clear number of displayed servers
		uiInfo.serverStatus.numDisplayServers = 0;
		uiInfo.serverStatus.numPlayersOnServers = 0;
		// set list box index to zero
		Menu_SetFeederSelection(NULL, FEEDER_SERVERS, 0, NULL);
		// mark all servers as visible so we store ping updates for them
		trap->LAN_MarkServerVisible(lanSource, -1, qtrue);
	}

	// get the server count (comes from the master)
	count = trap->LAN_GetServerCount(lanSource);
	if (count == -1 || (ui_netSource.integer == UIAS_LOCAL && count == 0)) {
		// still waiting on a response from the master
		uiInfo.serverStatus.numDisplayServers = 0;
		uiInfo.serverStatus.numPlayersOnServers = 0;
		uiInfo.serverStatus.nextDisplayRefresh = uiInfo.uiDC.realTime + 500;
		return;
	}

	trap->Cvar_Update(&ui_browserFilterInvalidInfo);
	trap->Cvar_Update(&ui_browserShowEmpty);
	trap->Cvar_Update(&ui_browserShowFull);
	trap->Cvar_Update(&ui_browserShowPasswordProtected);
	trap->Cvar_Update(&ui_serverFilterType);
	trap->Cvar_Update(&ui_joinGametype);

	//	visible = qfalse;
	for (i = 0; i < count; i++) {
		// if we already got info for this server
		if (!trap->LAN_ServerIsVisible(lanSource, i)) {
			continue;
		}
		//		visible = qtrue;
				// get the ping for this server
		ping = trap->LAN_GetServerPing(lanSource, i);
		if (ping > 0 || ui_netSource.integer == UIAS_FAVORITES) {
			trap->LAN_GetServerInfo(lanSource, i, info, MAX_STRING_CHARS);

			// don't list servers with invalid info
			if (ui_browserFilterInvalidInfo.integer != 0 && !UI_ServerInfoIsValid(info)) {
				trap->LAN_MarkServerVisible(lanSource, i, qfalse);
				continue;
			}

			//Only show SerenityJediEngine2027 as the filter option, since that's the only one that works for MP
			{
				const char* hostname = Info_ValueForKey(info, "hostname");

				if (Q_stricmp(hostname, "SerenityJediEngine2027") != 0)//SERVER FILTER
				{
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			clients = atoi(Info_ValueForKey(info, "clients"));
			uiInfo.serverStatus.numPlayersOnServers += clients;

			if (ui_browserShowEmpty.integer == 0) {
				if (clients == 0) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			if (ui_browserShowFull.integer == 0) {
				maxClients = atoi(Info_ValueForKey(info, "sv_maxclients"));
				if (clients == maxClients) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			if (ui_browserShowPasswordProtected.integer == 0) {
				passw = atoi(Info_ValueForKey(info, "needpass"));
				if (passw && !ui_browserShowPasswordProtected.integer) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			if (uiInfo.joinGameTypes[ui_joinGametype.integer].gtEnum != -1) {
				game = atoi(Info_ValueForKey(info, "gametype"));
				if (game != uiInfo.joinGameTypes[ui_joinGametype.integer].gtEnum) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			if (ui_serverFilterType.integer > 0 && ui_serverFilterType.integer <= uiInfo.modCount) {
				if (Q_stricmp(Info_ValueForKey(info, "game"), UI_FilterDir(ui_serverFilterType.integer)) != 0) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}
			// make sure we never add a favorite server twice
			if (ui_netSource.integer == UIAS_FAVORITES) {
				UI_RemoveServerFromDisplayList(i);
			}
			// insert the server into the list
			UI_BinaryServerInsertion(i);
			// done with this server
			if (ping > 0) {
				trap->LAN_MarkServerVisible(lanSource, i, qfalse);
			}
		}
	}

	uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime;

	// if there were no servers visible for ping updates
//	if (!visible) {
//		UI_StopServerRefresh();
//		uiInfo.serverStatus.nextDisplayRefresh = 0;
//	}
}

typedef struct serverStatusCvar_s
{
	char* name, * altName;
} serverStatusCvar_t;

serverStatusCvar_t serverStatusCvars[] = {
	{ "sv_hostname", "Name" },
	{ "Address", "" },
	{ "gamename", "Game name" },
	{ "g_gametype", "Game type" },
	{ "mapname", "Map" },
	{ "version", "" },
	{ "protocol", "" },
	{ "timelimit", "" },
	{ "fraglimit", "" },
	{ NULL, NULL }
};

/*
==================
UI_SortServerStatusInfo
==================
*/
static void UI_SortServerStatusInfo(serverStatusInfo_t* info)
{
	// FIXME: if "gamename" == "base" or "missionpack" then
	// replace the gametype number by FFA, CTF etc.
	//
	int index = 0;
	const int numLines = Com_Clampi(0, MAX_SERVERSTATUS_LINES, info->numLines);
	for (int i = 0; serverStatusCvars[i].name; i++)
	{
		for (int j = 0; j < numLines; j++)
		{
			if (!info->lines[j][1] || info->lines[j][1][0])
			{
				continue;
			}
			if (!Q_stricmp(serverStatusCvars[i].name, info->lines[j][0]))
			{
				// swap lines
				char* tmp1 = info->lines[index][0];
				char* tmp2 = info->lines[index][3];
				info->lines[index][0] = info->lines[j][0];
				info->lines[index][3] = info->lines[j][3];
				info->lines[j][0] = tmp1;
				info->lines[j][3] = tmp2;
				//
				if (strlen(serverStatusCvars[i].altName))
				{
					info->lines[index][0] = serverStatusCvars[i].altName;
				}
				index++;
			}
		}
	}
}

/*
==================
UI_GetServerStatusInfo
==================
*/
static int UI_GetServerStatusInfo(const char* serverAddress, serverStatusInfo_t* info)
{
	if (!info)
	{
		trap->LAN_ServerStatus(serverAddress, NULL, 0);
		return qfalse;
	}
	memset(info, 0, sizeof * info);
	if (trap->LAN_ServerStatus(serverAddress, info->text, sizeof info->text))
	{
		Q_strncpyz(info->address, serverAddress, sizeof info->address);
		char* p = info->text;
		info->numLines = 0;
		info->lines[info->numLines][0] = "Address";
		info->lines[info->numLines][1] = "";
		info->lines[info->numLines][2] = "";
		info->lines[info->numLines][3] = info->address;
		info->numLines++;
		// get the cvars
		while (p && *p)
		{
			p = strchr(p, '\\');
			if (!p) break;
			*p++ = '\0';
			if (*p == '\\')
				break;
			info->lines[info->numLines][0] = p;
			info->lines[info->numLines][1] = "";
			info->lines[info->numLines][2] = "";
			p = strchr(p, '\\');
			if (!p) break;
			*p++ = '\0';
			info->lines[info->numLines][3] = p;

			info->numLines++;
			if (info->numLines >= MAX_SERVERSTATUS_LINES)
				break;
		}
		// get the player list
		if (info->numLines < MAX_SERVERSTATUS_LINES - 3)
		{
			// empty line
			info->lines[info->numLines][0] = "";
			info->lines[info->numLines][1] = "";
			info->lines[info->numLines][2] = "";
			info->lines[info->numLines][3] = "";
			info->numLines++;
			// header
			info->lines[info->numLines][0] = "num";
			info->lines[info->numLines][1] = "score";
			info->lines[info->numLines][2] = "ping";
			info->lines[info->numLines][3] = "name";
			info->numLines++;
			// parse players
			int i = 0;
			int len = 0;
			while (p && *p)
			{
				if (*p == '\\')
					*p++ = '\0';
				char* score = p;
				p = strchr(p, ' ');
				if (!p)
					break;
				*p++ = '\0';
				char* ping = p;
				p = strchr(p, ' ');
				if (!p)
					break;
				*p++ = '\0';
				char* name = p;
				Com_sprintf(&info->pings[len], sizeof info->pings - len, "%d", i);
				info->lines[info->numLines][0] = &info->pings[len];
				len += strlen(&info->pings[len]) + 1;
				info->lines[info->numLines][1] = score;
				info->lines[info->numLines][2] = ping;
				info->lines[info->numLines][3] = name;
				info->numLines++;
				if (info->numLines >= MAX_SERVERSTATUS_LINES)
					break;
				p = strchr(p, '\\');
				if (!p)
					break;
				*p++ = '\0';
				//
				i++;
			}
		}
		UI_SortServerStatusInfo(info);
		return qtrue;
	}
	return qfalse;
}

/*
==================
UI_BuildFindPlayerList
==================
*/
static void UI_BuildFindPlayerList(qboolean force)
{
	static int num_found;
	int i = 0;
	serverStatusInfo_t info = { 0 };

	if (!force)
	{
		if (!uiInfo.nextFindPlayerRefresh || uiInfo.nextFindPlayerRefresh > uiInfo.uiDC.realTime)
		{
			return;
		}
	}
	else
	{
		memset(&uiInfo.pendingServerStatus, 0, sizeof uiInfo.pendingServerStatus);
		uiInfo.numFoundPlayerServers = 0;
		uiInfo.currentFoundPlayerServer = 0;
		trap->Cvar_VariableStringBuffer("ui_findPlayer", uiInfo.findPlayerName, sizeof uiInfo.findPlayerName);
		Q_StripColor(uiInfo.findPlayerName);
		// should have a string of some length
		if (!strlen(uiInfo.findPlayerName))
		{
			uiInfo.nextFindPlayerRefresh = 0;
			return;
		}
		// set resend time
		int resend = ui_serverStatusTimeOut.integer / 2 - 10;
		if (resend < 50)
		{
			resend = 50;
		}
		trap->Cvar_Set("cl_serverStatusResendTime", va("%d", resend));
		// reset all server status requests
		trap->LAN_ServerStatus(NULL, NULL, 0);
		//
		uiInfo.numFoundPlayerServers = 1;

		trap->SE_GetStringTextString("MENUS_SEARCHING", holdSPString, sizeof holdSPString);
		trap->Cvar_Set("ui_playerServersFound", va(holdSPString, uiInfo.pendingServerStatus.num, num_found));
		num_found = 0;
	}
	for (i = 0; i < MAX_SERVERSTATUSREQUESTS; i++)
	{
		// if this pending server is valid
		if (uiInfo.pendingServerStatus.server[i].valid)
		{
			// try to get the server status for this server
			if (UI_GetServerStatusInfo(uiInfo.pendingServerStatus.server[i].adrstr, &info))
			{
				//
				num_found++;
				// parse through the server status lines
				for (int j = 0; j < info.numLines; j++)
				{
					char name[MAX_NAME_LENGTH + 2] = { 0 };
					// should have ping info
					if (!info.lines[j][2] || !info.lines[j][2][0])
					{
						continue;
					}
					// clean string first
					Q_strncpyz(name, info.lines[j][3], sizeof name);
					Q_StripColor(name);
					// if the player name is a substring
					if (Q_stristr(name, uiInfo.findPlayerName))
					{
						// add to found server list if we have space (always leave space for a line with the number found)
						if (uiInfo.numFoundPlayerServers < MAX_FOUNDPLAYER_SERVERS - 1)
						{
							//
							Q_strncpyz(uiInfo.foundPlayerServerAddresses[uiInfo.numFoundPlayerServers - 1],
								uiInfo.pendingServerStatus.server[i].adrstr,
								sizeof uiInfo.foundPlayerServerAddresses[0]);
							Q_strncpyz(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1],
								uiInfo.pendingServerStatus.server[i].name,
								sizeof uiInfo.foundPlayerServerNames[0]);
							uiInfo.numFoundPlayerServers++;
						}
						else
						{
							// can't add any more so we're done
							uiInfo.pendingServerStatus.num = uiInfo.serverStatus.numDisplayServers;
						}
					}
				}

				trap->SE_GetStringTextString("MENUS_SEARCHING", holdSPString, sizeof holdSPString);
				trap->Cvar_Set("ui_playerServersFound", va(holdSPString, uiInfo.pendingServerStatus.num, num_found));
				uiInfo.pendingServerStatus.server[i].valid = qfalse;
			}
		}
		// if empty pending slot or timed out
		if (!uiInfo.pendingServerStatus.server[i].valid ||
			uiInfo.pendingServerStatus.server[i].startTime < uiInfo.uiDC.realTime - ui_serverStatusTimeOut.integer)
		{
			if (uiInfo.pendingServerStatus.server[i].valid)
			{
				// timed out
			}
			// reset server status request for this address
			UI_GetServerStatusInfo(uiInfo.pendingServerStatus.server[i].adrstr, NULL);
			// reuse pending slot
			uiInfo.pendingServerStatus.server[i].valid = qfalse;
			// if we didn't try to get the status of all servers in the main browser yet
			if (uiInfo.pendingServerStatus.num < uiInfo.serverStatus.numDisplayServers)
			{
				char infoString[MAX_STRING_CHARS] = { 0 };
				uiInfo.pendingServerStatus.server[i].startTime = uiInfo.uiDC.realTime;
				const int lanSource = UI_SourceForLAN();
				trap->LAN_GetServerAddressString(
					lanSource, uiInfo.serverStatus.displayServers[uiInfo.pendingServerStatus.num],
					uiInfo.pendingServerStatus.server[i].adrstr,
					sizeof uiInfo.pendingServerStatus.server[i].adrstr);
				trap->LAN_GetServerInfo(
					lanSource, uiInfo.serverStatus.displayServers[uiInfo.pendingServerStatus.num], infoString,
					sizeof infoString);
				Q_strncpyz(uiInfo.pendingServerStatus.server[i].name, Info_ValueForKey(infoString, "hostname"),
					sizeof uiInfo.pendingServerStatus.server[0].name);
				uiInfo.pendingServerStatus.server[i].valid = qtrue;
				uiInfo.pendingServerStatus.num++;

				trap->SE_GetStringTextString("MENUS_SEARCHING", holdSPString, sizeof holdSPString);
				trap->Cvar_Set("ui_playerServersFound", va(holdSPString, uiInfo.pendingServerStatus.num, num_found));
			}
		}
	}
	for (i = 0; i < MAX_SERVERSTATUSREQUESTS; i++)
	{
		if (uiInfo.pendingServerStatus.server[i].valid)
		{
			break;
		}
	}
	// if still trying to retrieve server status info
	if (i < MAX_SERVERSTATUSREQUESTS)
	{
		uiInfo.nextFindPlayerRefresh = uiInfo.uiDC.realTime + 25;
	}
	else
	{
		trap->SE_GetStringTextString("MENUS_SERVERS_FOUNDWITH", holdSPString, sizeof holdSPString);
		// add a line that shows the number of servers found
		if (!uiInfo.numFoundPlayerServers)
		{
			trap->Cvar_Set("ui_playerServersFound", va(holdSPString,
				0,
				"s",
				uiInfo.findPlayerName));
		}
		else
		{
			trap->Cvar_Set("ui_playerServersFound", va(holdSPString,
				uiInfo.numFoundPlayerServers - 1,
				uiInfo.numFoundPlayerServers == 2 ? "" : "s",
				uiInfo.findPlayerName));
		}
		uiInfo.nextFindPlayerRefresh = 0;
		// show the server status info for the selected server
		UI_FeederSelection(FEEDER_FINDPLAYER, uiInfo.currentFoundPlayerServer, NULL);
	}
}

/*
==================
UI_BuildServerStatus
==================
*/
static void UI_BuildServerStatus(qboolean force)
{
	if (uiInfo.nextFindPlayerRefresh)
	{
		return;
	}
	if (!force)
	{
		if (!uiInfo.nextServerStatusRefresh || uiInfo.nextServerStatusRefresh > uiInfo.uiDC.realTime)
		{
			return;
		}
	}
	else
	{
		Menu_SetFeederSelection(NULL, FEEDER_SERVERSTATUS, 0, NULL);
		uiInfo.serverStatusInfo.numLines = 0;
		// reset all server status requests
		trap->LAN_ServerStatus(NULL, NULL, 0);
	}
	if (uiInfo.serverStatus.currentServer < 0 || uiInfo.serverStatus.currentServer > uiInfo.serverStatus.
		numDisplayServers || uiInfo.serverStatus.numDisplayServers == 0)
	{
		return;
	}
	if (UI_GetServerStatusInfo(uiInfo.serverStatusAddress, &uiInfo.serverStatusInfo))
	{
		uiInfo.nextServerStatusRefresh = 0;
		UI_GetServerStatusInfo(uiInfo.serverStatusAddress, NULL);
	}
	else
	{
		uiInfo.nextServerStatusRefresh = uiInfo.uiDC.realTime + 500;
	}
}

/*
==================
UI_FeederCount
==================
*/
static int UI_FeederCount(float feederID)
{
	int team = 0, baseClass = 0, count = 0, i = 0;
	static char info[MAX_STRING_CHARS];
#endif
	if (feederID >= FEEDER_SABER_SKIN_1 && feederID <= FEEDER_SABER2_SKIN_5)
	{// the saber builder's part lists
		int saberNum = 0, part = 0;
		const customSaberInfo_t* saber = UI_CustomSaberForFeeder(feederID, &saberNum, &part);
		return saber ? saber->Skin[part].count : 0;
	}

#ifdef SP_GAME
	if (feederID == FEEDER_SAVEGAMES)
	{
		if (s_savegame.saveFileCnt == -1)
		{
			ReadSaveDirectory(); //refresh
			UI_HandleLoadSelection();
#ifndef JK2_MODE
			UI_AdjustSaveGameListBox(s_savegame.currentLine);
#endif
		}
		return s_savegame.saveFileCnt;
	}
	// count number of moves for the current title
	if (feederID == FEEDER_MOVES)
	{
		int count = 0;

		for (int i = 0; i < MAX_MOVES; i++)
		{
			if (datapadMoveData[uiInfo.movesTitleIndex][i].title)
			{
				count++;
			}
		}

		return count;
	}
	if (feederID == FEEDER_MOVES_TITLES)
	{
		return MD_MOVE_TITLE_MAX;
	}
	if (feederID == FEEDER_MODS)
	{
		return uiInfo.modCount;
	}
	if (feederID == FEEDER_LANGUAGES)
	{
		return uiInfo.languageCount;
	}
	if (feederID == FEEDER_PLAYER_SPECIES)
	{
		return uiInfo.playerSpeciesCount;
	}
	if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
#else
	switch ((int)feederID)
	{
	case FEEDER_SABER_SINGLE_INFO:

		for (i = 0; i < MAX_SABER_HILTS; i++)
		{
			if (saberSingleHiltInfo[i])
			{
				count++;
			}
			else
			{
				//done
				break;
			}
		}
		return count;

	case FEEDER_SABER_STAFF_INFO:

		for (i = 0; i < MAX_SABER_HILTS; i++)
		{
			if (saberStaffHiltInfo[i])
			{
				count++;
			}
			else
			{
				//done
				break;
			}
		}
		return count;

	case FEEDER_Q3HEADS:
		return UI_HeadCountByColor();

	case FEEDER_SIEGE_TEAM1:
		if (!siegeTeam1)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam1)
			{
				return 0;
			}
		}
		return siegeTeam1->numClasses;
	case FEEDER_SIEGE_TEAM2:
		if (!siegeTeam2)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam2)
			{
				return 0;
			}
		}
		return siegeTeam2->numClasses;

	case FEEDER_FORCECFG:
	{
		if (uiForceSide == FORCE_LIGHTSIDE)
		{
			return uiInfo.forceConfigCount - uiInfo.forceConfigLightIndexBegin;
		}
		return uiInfo.forceConfigLightIndexBegin + 1;
	}
	//return uiInfo.forceConfigCount;

	case FEEDER_CINEMATICS:
		return uiInfo.movieCount;

	case FEEDER_MAPS:
	case FEEDER_ALLMAPS:
		return UI_MapCountByGameType(feederID == FEEDER_MAPS ? qtrue : qfalse);

	case FEEDER_SERVERS:
		return uiInfo.serverStatus.numDisplayServers;

	case FEEDER_SERVERSTATUS:
		return Com_Clampi(0, MAX_SERVERSTATUS_LINES, uiInfo.serverStatusInfo.numLines);

	case FEEDER_FINDPLAYER:
		return uiInfo.numFoundPlayerServers;

	case FEEDER_PLAYER_LIST:
		if (uiInfo.uiDC.realTime > uiInfo.playerRefresh)
		{
			uiInfo.playerRefresh = uiInfo.uiDC.realTime + 3000;
			UI_BuildPlayerList();
		}
		return uiInfo.playerCount;

	case FEEDER_TEAM_LIST:
		if (uiInfo.uiDC.realTime > uiInfo.playerRefresh)
		{
			uiInfo.playerRefresh = uiInfo.uiDC.realTime + 3000;
			UI_BuildPlayerList();
		}
		return uiInfo.myTeamCount;

	case FEEDER_MODS:
		return uiInfo.modCount;

	case FEEDER_DEMOS:
		return uiInfo.demoCount;

	case FEEDER_MOVES:

		for (i = 0; i < MAX_MOVES; i++)
		{
			if (datapadMoveData[uiInfo.movesTitleIndex][i].title)
			{
				count++;
			}
		}

		return count;

	case FEEDER_MOVES_TITLES:
		return MD_MOVE_TITLE_MAX;

	case FEEDER_PLAYER_SPECIES:
		return uiInfo.playerSpeciesCount;

	case FEEDER_PLAYER_SKIN_HEAD:
#endif
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount;

#ifdef SP_GAME
	}
	if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
#else
	case FEEDER_PLAYER_SKIN_TORSO:
#endif
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount;

#ifdef SP_GAME
	}
	if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
#else
	case FEEDER_PLAYER_SKIN_LEGS:
#endif
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount;

#ifdef SP_GAME
	}
	if (feederID == FEEDER_COLORCHOICES)
	{
#else
	case FEEDER_COLORCHOICES:
#endif
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount;

#ifdef SP_GAME
	}

	return 0;
}

/*
=================
UI_FeederSelection
=================
*/
static void UI_FeederSelection(const float feederID, const int index, itemDef_t* item)
{
#else
	case FEEDER_SIEGE_BASE_CLASS:
		team = (int)trap->Cvar_VariableValue("ui_team");
		baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

		if (team == SIEGETEAM_TEAM1 ||
			team == SIEGETEAM_TEAM2)
		{
			// Is it a valid base class?
			if (baseClass >= SPC_INFANTRY && baseClass < SPC_MAX)
			{
				return BG_SiegeCountBaseClass(team, baseClass);
			}
		}
		return 0;

		// Get the count of weapons
	case FEEDER_SIEGE_CLASS_WEAPONS:
		//count them up
		for (i = 0; i < WP_NUM_WEAPONS; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_weapon%i", i), info, sizeof info);
			if (Q_stricmp(info, "gfx/2d/select") != 0)
			{
				count++;
			}
		}

		return count;

		// Get the count of inventory
	case FEEDER_SIEGE_CLASS_INVENTORY:
		//count them up
		for (i = 0; i < HI_NUM_HOLDABLE; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_item%i", i), info, sizeof info);
			// A hack so health and ammo dispenser icons don't show up.
			if (Q_stricmp(info, "gfx/2d/select") != 0 &&
				Q_stricmp(info, "gfx/hud/i_icon_health_disp") != 0 &&
				Q_stricmp(info, "gfx/hud/i_icon_ammo_disp") != 0)
			{
				count++;
			}
		}
		return count;

		// Get the count of force powers
	case FEEDER_SIEGE_CLASS_FORCE:
		//count them up
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_power%i", i), info, sizeof info);
			if (Q_stricmp(info, "gfx/2d/select") != 0)
			{
				count++;
			}
		}
		return count;
	case FEEDER_HOLOCRON_LIST:
		return uiInfo.holocronCount;
	default:;
	}

	return 0;
}

static const char* UI_SelectedMap(int index, int* actual)
{
	int c = 0;
	*actual = 0;

	for (int i = 0; i < uiInfo.mapCount; i++)
	{
		if (uiInfo.mapList[i].active)
		{
			if (c == index)
			{
				*actual = i;
				return uiInfo.mapList[i].mapName;
			}
			c++;
		}
	}
	return "";
}

/*
==================
UI_HeadCountByColor
==================
*/
static const char* UI_SelectedTeamHead(int index, int* actual)
{
	char* teamname = NULL;
	int c = 0;

	switch (uiSkinColor)
	{
	case TEAM_BLUE:
		teamname = "/blue";
		break;
	case TEAM_RED:
		teamname = "/red";
		break;
	default:
		teamname = "/default";
		break;
	}

	// Count each head with this color

	for (int i = 0; i < uiInfo.q3HeadCount; i++)
	{
		if (uiInfo.q3HeadNames[i][0] && strstr(uiInfo.q3HeadNames[i], teamname))
		{
			if (c == index)
			{
				*actual = i;
				return uiInfo.q3HeadNames[i];
			}
			c++;
		}
	}
	return "";
}

static int UI_GetIndexFromSelection(int actual)
{
	int c = 0;
	for (int i = 0; i < uiInfo.mapCount; i++)
	{
		if (uiInfo.mapList[i].active)
		{
			if (i == actual)
			{
				return c;
			}
			c++;
		}
	}
	return 0;
}

static void UI_UpdatePendingPings()
{
	trap->LAN_ResetPings(UI_SourceForLAN());
	uiInfo.serverStatus.refreshActive = qtrue;
	uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime + 1000;
}

static const char* UI_FeederItemText(float feederID, int index, int column,
	qhandle_t* handle, qhandle_t* handle2, qhandle_t* handle3)
{
	static char info[MAX_STRING_CHARS];
	// don't change this size without changing the sizes inside the SaberProperName calls
	static char hostname[MAX_HOSTNAMELENGTH] = { 0 };
	static int lastColumn = -1;
	*handle = *handle2 = *handle3 = -1;

	if (feederID >= FEEDER_SABER_SKIN_1 && feederID <= FEEDER_SABER2_SKIN_5)
	{// the saber builder's part lists
		int saberNum = 0, part = 0;
		const customSaberInfo_t* saber = UI_CustomSaberForFeeder(feederID, &saberNum, &part);
		if (saber && index >= 0 && index < saber->Skin[part].count)
		{
			*handle = trap->R_RegisterShaderNoMip(va("models/weapons2/%s/icon_%s", saber->FolderName,
				saber->Skin[part].skins[index].name));
			return saber->Skin[part].skins[index].name;
		}
		return "";
	}

	if (feederID == FEEDER_SABER_SINGLE_INFO)
	{
		//char *saberProperName=0;
		UI_SaberProperNameForSaber(saberSingleHiltInfo[index], info);
		return info;
	}
	if (feederID == FEEDER_SABER_STAFF_INFO)
	{
		//char *saberProperName=0;
		UI_SaberProperNameForSaber(saberStaffHiltInfo[index], info);
		return info;
	}
	if (feederID == FEEDER_Q3HEADS)
	{
		int actual = 0;
		return UI_SelectedTeamHead(index, &actual);
	}
	if (feederID == FEEDER_SIEGE_TEAM1)
	{
		return ""; //nothing I guess, the description part can cover this
		/*
		if (!siegeTeam1)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam1)
			{
				return "";
			}
		}

		if (siegeTeam1->classes[index])
		{
			return siegeTeam1->classes[index]->name;
		}
		return "";
		*/
	}
	if (feederID == FEEDER_SIEGE_TEAM2)
	{
		return ""; //nothing I guess, the description part can cover this
		/*
		if (!siegeTeam1)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam1)
			{
				return "";
			}
		}

		if (siegeTeam2->classes[index])
		{
			return siegeTeam2->classes[index]->name;
		}
		return "";
		*/
	}
	if (feederID == FEEDER_FORCECFG)
	{
		if (index >= 0 && index < uiInfo.forceConfigCount)
		{
			if (index == 0)
			{
				//always show "custom"
				return uiInfo.forceConfigNames[index];
			}
			if (uiForceSide == FORCE_LIGHTSIDE)
			{
				index += uiInfo.forceConfigLightIndexBegin;
				if (index < 0)
				{
					return NULL;
				}
				if (index >= uiInfo.forceConfigCount)
				{
					return NULL;
				}
				return uiInfo.forceConfigNames[index];
			}
			if (uiForceSide == FORCE_DARKSIDE)
			{
				index += uiInfo.forceConfigDarkIndexBegin;
				if (index < 0)
				{
					return NULL;
				}
				if (index > uiInfo.forceConfigLightIndexBegin)
				{
					//dark gets read in before light
					return NULL;
				}
				if (index >= uiInfo.forceConfigCount)
				{
					return NULL;
				}
				return uiInfo.forceConfigNames[index];
			}
			return NULL;
		}
	}
	else if (feederID == FEEDER_MAPS || feederID == FEEDER_ALLMAPS)
	{
		int actual = 0;
		return UI_SelectedMap(index, &actual);
	}
	else if (feederID == FEEDER_SERVERS)
	{
		if (index >= 0 && index < uiInfo.serverStatus.numDisplayServers)
		{
			static int lastTime = 0;
			static char needPass[32];
			static char clientBuff[32];
			int game = 0;
			if (lastColumn != column || lastTime > uiInfo.uiDC.realTime + 5000)
			{
				trap->LAN_GetServerInfo(UI_SourceForLAN(), uiInfo.serverStatus.displayServers[index], info,
					MAX_STRING_CHARS);
				lastColumn = column;
				lastTime = uiInfo.uiDC.realTime;
			}
			const int ping = atoi(Info_ValueForKey(info, "ping"));
			if (ping == -1)
			{
				// if we ever see a ping that is out of date, do a server refresh
				// UI_UpdatePendingPings();
			}
			switch (column)
			{
			case SORT_HOST:
			{
				if (ping < 0)
				{
					return Info_ValueForKey(info, "addr");
				}
				const int gametype = atoi(Info_ValueForKey(info, "gametype"));
				//check for password
				if (atoi(Info_ValueForKey(info, "needpass")))
				{
					*handle3 = uiInfo.uiDC.Assets.needPass;
				}
				//check for saberonly and restricted force powers
				if (gametype != GT_JEDIMASTER)
				{
					qboolean saberOnly = qtrue;
					qboolean allForceDisabled = qfalse;
					int i = 0;

					//check force
					const qboolean restrictedForce = atoi(Info_ValueForKey(info, "fdisable"));
					if (UI_AllForceDisabled(restrictedForce))
					{
						//all force powers are disabled
						allForceDisabled = qtrue;
						*handle2 = uiInfo.uiDC.Assets.noForce;
					}
					else if (restrictedForce)
					{
						//at least one force power is disabled
						*handle2 = uiInfo.uiDC.Assets.forceRestrict;
					}

					//check weaps
					const int wDisable = atoi(Info_ValueForKey(info, "wdisable"));

					while (i < WP_NUM_WEAPONS)
					{
						if (!(WP_MASK_HAS(wDisable, i)) && i != WP_SABER && i != WP_NONE)
						{
							saberOnly = qfalse;
						}

						i++;
					}
					if (saberOnly)
					{
						*handle = uiInfo.uiDC.Assets.saberOnly;
					}
					else if (atoi(Info_ValueForKey(info, "truejedi")) != 0)
					{
						if (gametype != GT_HOLOCRON
							&& gametype != GT_JEDIMASTER
							&& !saberOnly
							&& !allForceDisabled)
						{
							//truejedi is on and allowed in this mode
							*handle = uiInfo.uiDC.Assets.trueJedi;
						}
					}
				}
				if (ui_netSource.integer == UIAS_LOCAL)
				{
					int nettype = atoi(Info_ValueForKey(info, "nettype"));

					if (nettype < 0 || nettype >= numNetNames)
					{
						nettype = 0;
					}

					Com_sprintf(hostname, sizeof hostname, "%s [%s]",
						Info_ValueForKey(info, "hostname"),
						netNames[nettype]);
					return hostname;
				}
				if (atoi(Info_ValueForKey(info, "sv_allowAnonymous")) != 0)
				{
					// anonymous server
					Com_sprintf(hostname, sizeof hostname, "(A) %s",
						Info_ValueForKey(info, "hostname"));
				}
				else
				{
					Com_sprintf(hostname, sizeof hostname, "%s",
						Info_ValueForKey(info, "hostname"));
				}
				return hostname;
			}
			case SORT_MAP:
				return Info_ValueForKey(info, "mapname");
			case SORT_CLIENTS:
				Com_sprintf(clientBuff, sizeof clientBuff, "%s (%s)", Info_ValueForKey(info, "clients"),
					Info_ValueForKey(info, "sv_maxclients"));
				return clientBuff;
			case SORT_GAME:
				game = atoi(Info_ValueForKey(info, "gametype"));
				if (game >= 0 && game < numGameTypes)
				{
					Q_strncpyz(needPass, gameTypes[game], sizeof needPass);
				}
				else
				{
					if (ping <= 0)
						Q_strncpyz(needPass, "Inactive", sizeof needPass);
					Q_strncpyz(needPass, "Unknown", sizeof needPass);
				}

				return needPass;
			case SORT_PING:
			{
				if (ping < 0)
				{
					return "...";
				}
				return Info_ValueForKey(info, "ping");
			}
			default:;
			}
		}
	}
	else if (feederID == FEEDER_SERVERSTATUS)
	{
		if (index >= 0 && index < uiInfo.serverStatusInfo.numLines)
		{
			if (column >= 0 && column < 4)
			{
				return uiInfo.serverStatusInfo.lines[index][column];
			}
		}
	}
	else if (feederID == FEEDER_FINDPLAYER)
	{
		if (index >= 0 && index < uiInfo.numFoundPlayerServers)
		{
			//return uiInfo.foundPlayerServerAddresses[index];
			return uiInfo.foundPlayerServerNames[index];
		}
	}
	else if (feederID == FEEDER_PLAYER_LIST)
	{
		if (index >= 0 && index < uiInfo.playerCount)
		{
			return uiInfo.playerNames[index];
		}
	}
	else if (feederID == FEEDER_TEAM_LIST)
	{
		if (index >= 0 && index < uiInfo.myTeamCount)
		{
			return uiInfo.teamNames[index];
		}
	}
	else if (feederID == FEEDER_MODS)
	{
		if (index >= 0 && index < uiInfo.modCount)
		{
			if (uiInfo.modList[index].modDescr && *uiInfo.modList[index].modDescr)
			{
				return uiInfo.modList[index].modDescr;
			}
			return uiInfo.modList[index].modName;
		}
	}
	else if (feederID == FEEDER_CINEMATICS)
	{
		if (index >= 0 && index < uiInfo.movieCount)
		{
			return uiInfo.movieList[index];
		}
	}
	else if (feederID == FEEDER_DEMOS)
	{
		if (index >= 0 && index < uiInfo.demoCount)
		{
			return uiInfo.demoList[index];
		}
	}
	else if (feederID == FEEDER_MOVES)
	{
		return datapadMoveData[uiInfo.movesTitleIndex][index].title;
	}
	else if (feederID == FEEDER_MOVES_TITLES)
	{
		return datapadMoveTitleData[index];
	}
	else if (feederID == FEEDER_PLAYER_SPECIES)
	{
		if (index >= 0 && index < uiInfo.playerSpeciesCount)
		{
			return uiInfo.playerSpecies[index].Name;
		}
	}
	else if (feederID == FEEDER_LANGUAGES)
	{
		return 0;
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			*handle = trap->R_RegisterShaderNoMip(
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader);
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			*handle = trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[
					index].name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			*handle = trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[
					index].name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			*handle = trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index]
				.name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name;
		}
	}
	else if (feederID == FEEDER_SIEGE_BASE_CLASS)
	{
		return "";
	}
	else if (feederID == FEEDER_SIEGE_CLASS_WEAPONS)
	{
		return "";
	}
	else if (feederID == FEEDER_HOLOCRON_LIST)
	{
		if (index >= 0 && index < uiInfo.holocronCount)
		{
			return uiInfo.holocronNames[index];
		}
		return "";
	}
	return "";
}

static qhandle_t UI_FeederItemImage(float feederID, int index)
{
	int validCnt = 0, i = 0;
	static char info[MAX_STRING_CHARS];

	if (feederID >= FEEDER_SABER_SKIN_1 && feederID <= FEEDER_SABER2_SKIN_5)
	{// the saber builder's part icons
		int saberNum = 0, part = 0;
		const customSaberInfo_t* saber = UI_CustomSaberForFeeder(feederID, &saberNum, &part);
		if (saber && index >= 0 && index < saber->Skin[part].count)
		{
			return trap->R_RegisterShaderNoMip(va("models/weapons2/%s/icon_%s", saber->FolderName,
				saber->Skin[part].skins[index].name));
		}
		return 0;
	}

	if (feederID == FEEDER_SABER_SINGLE_INFO)
	{
		return 0;
	}
	if (feederID == FEEDER_SABER_STAFF_INFO)
	{
		return 0;
	}
	if (feederID == FEEDER_Q3HEADS)
	{
		int actual = 0;
		UI_SelectedTeamHead(index, &actual);
		index = actual;

		if (index >= 0 && index < uiInfo.q3HeadCount)
		{
			//we want it to load them as it draws them, like the TA feeder
			//return uiInfo.q3HeadIcons[index];
			const int selModel = trap->Cvar_VariableValue("ui_selectedmodel_index");

			if (selModel != -1)
			{
				if (uiInfo.q3SelectedHead != selModel)
				{
					uiInfo.q3SelectedHead = selModel;
					//UI_FeederSelection(FEEDER_Q3HEADS, uiInfo.q3SelectedHead);
					Menu_SetFeederSelection(NULL, FEEDER_Q3HEADS, selModel, NULL);
				}
			}

			if (!uiInfo.q3HeadIcons[index])
			{
				//this isn't the best way of doing this I guess, but I didn't want a whole seperate string array
				//for storing shader names. I can't just replace q3HeadNames with the shader name, because we
				//print what's in q3HeadNames and the icon name would look funny.
				char iconNameFromSkinName[256] = { 0 };

				int i1 = strlen(uiInfo.q3HeadNames[index]);

				while (uiInfo.q3HeadNames[index][i1] != '/')
				{
					i1--;
				}

				i1++;
				int skinPlace = i1; //remember that this is where the skin name begins

				//now, build a full path out of what's in q3HeadNames, into iconNameFromSkinName
				Com_sprintf(iconNameFromSkinName, sizeof iconNameFromSkinName, "models/players/%s",
					uiInfo.q3HeadNames[index]);

				i1 = strlen(iconNameFromSkinName);

				while (iconNameFromSkinName[i1] != '/')
				{
					i1--;
				}

				i1++;
				iconNameFromSkinName[i1] = 0; //terminate, and append..
				Q_strcat(iconNameFromSkinName, 256, "icon_");

				//and now, for the final step, append the skin name from q3HeadNames onto the end of iconNameFromSkinName
				i1 = strlen(iconNameFromSkinName);

				while (uiInfo.q3HeadNames[index][skinPlace])
				{
					iconNameFromSkinName[i1] = uiInfo.q3HeadNames[index][skinPlace];
					i1++;
					skinPlace++;
				}
				iconNameFromSkinName[i1] = 0;

				//and now we are ready to register (thankfully this will only happen once)
				uiInfo.q3HeadIcons[index] = trap->R_RegisterShaderNoMip(iconNameFromSkinName);
			}
			return uiInfo.q3HeadIcons[index];
		}
	}
	else if (feederID == FEEDER_SIEGE_TEAM1)
	{
		if (!siegeTeam1)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam1)
			{
				return 0;
			}
		}

		if (siegeTeam1->classes[index])
		{
			return siegeTeam1->classes[index]->uiPortraitShader;
		}
		return 0;
	}
	else if (feederID == FEEDER_SIEGE_TEAM2)
	{
		if (!siegeTeam2)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam2)
			{
				return 0;
			}
		}

		if (siegeTeam2->classes[index])
		{
			return siegeTeam2->classes[index]->uiPortraitShader;
		}
		return 0;
	}
	else if (feederID == FEEDER_ALLMAPS || feederID == FEEDER_MAPS)
	{
		int actual = 0;
		UI_SelectedMap(index, &actual);
		index = actual;
		if (index >= 0 && index < uiInfo.mapCount)
		{
			if (uiInfo.mapList[index].levelShot == -1)
			{
				uiInfo.mapList[index].levelShot = trap->R_RegisterShaderNoMip(uiInfo.mapList[index].imageName);
			}
			return uiInfo.mapList[index].levelShot;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			//return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadIcons[index];
			return trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].
				name));
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			//return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoIcons[index];
			return trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].
				name));
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			//return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegIcons[index];
			return trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].
				name));
		}
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			return trap->R_RegisterShaderNoMip(uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader);
		}
	}

	else if (feederID == FEEDER_SIEGE_BASE_CLASS)
	{
		const int team = (int)trap->Cvar_VariableValue("ui_team");
		const int baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

		if (team == SIEGETEAM_TEAM1 ||
			team == SIEGETEAM_TEAM2)
		{
			// Is it a valid base class?
			if (baseClass >= SPC_INFANTRY && baseClass < SPC_MAX)
			{
				if (index >= 0)
				{
					return BG_GetUIPortrait(team, baseClass, index);
				}
			}
		}
	}
	else if (feederID == FEEDER_SIEGE_CLASS_WEAPONS)
	{
		validCnt = 0;
		//count them up
		for (i = 0; i < WP_NUM_WEAPONS; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_weapon%i", i), info, sizeof info);
			if (Q_stricmp(info, "gfx/2d/select") != 0)
			{
				if (validCnt == index)
				{
					return trap->R_RegisterShaderNoMip(info);
				}
				validCnt++;
			}
		}
	}
	else if (feederID == FEEDER_SIEGE_CLASS_INVENTORY)
	{
		validCnt = 0;
		//count them up
		for (i = 0; i < HI_NUM_HOLDABLE; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_item%i", i), info, sizeof info);
			// A hack so health and ammo dispenser icons don't show up.
			if (Q_stricmp(info, "gfx/2d/select") != 0
				&& Q_stricmp(info, "gfx/hud/i_icon_health_disp") != 0 &&
				Q_stricmp(info, "gfx/hud/i_icon_ammo_disp") != 0)
			{
				if (validCnt == index)
				{
					return trap->R_RegisterShaderNoMip(info);
				}
				validCnt++;
			}
		}
	}
	else if (feederID == FEEDER_SIEGE_CLASS_FORCE)
	{
		int slotI = 0;

		validCnt = 0;

		const menuDef_t* menu = Menu_GetFocused(); // Get current menu
		if (menu)
		{
			const itemDef_t* item = Menu_FindItemByName(menu, "base_class_force_feed");
			if (item)
			{
				const listBoxDef_t* listPtr = item->typeData.listbox;
				if (listPtr)
				{
					slotI = listPtr->startPos;
				}
			}
		}

		//count them up
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_power%i", i), info, sizeof info);
			if (Q_stricmp(info, "gfx/2d/select") != 0)
			{
				if (validCnt == index)
				{
					static char info2[MAX_STRING_CHARS];
					trap->Cvar_VariableStringBuffer(va("ui_class_powerlevel%i", validCnt), info2, sizeof info2);

					trap->Cvar_Set(va("ui_class_powerlevelslot%i", index - slotI), info2);
					return trap->R_RegisterShaderNoMip(info);
				}
				validCnt++;
			}
		}
	}

	return 0;
}

qboolean UI_FeederSelection(float feederFloat, int index, itemDef_t* item)
{
	static char info[MAX_STRING_CHARS];
	const int feederID = feederFloat;
#endif
	if (feederID >= FEEDER_SABER_SKIN_1 && feederID <= FEEDER_SABER2_SKIN_5)
	{// the saber builder: this part's skin, and the preview hilt with it
		int saberNum = 0, part = 0;
#ifdef SP_GAME
		const customSaberInfo_t* saber = UI_CustomSaberForFeeder(feederID, &saberNum, &part);
#else
		const customSaberInfo_t* saber = UI_CustomSaberForFeeder(feederFloat, &saberNum, &part);
#endif
		if (saber && index >= 0 && index < saber->Skin[part].count)
		{
#ifdef SP_GAME
			char cvarName[32];
#else
			char cvarName[32] = { 0 };
#endif
			UI_CustomSaberPartCvar(saberNum, part, cvarName, sizeof cvarName);
#ifdef SP_GAME
			Cvar_Set(cvarName, saber->Skin[part].skins[index].name);
#else
			trap->Cvar_Set(cvarName, saber->Skin[part].skins[index].name);
#endif
			UI_UpdateSaberHilt(saberNum ? qtrue : qfalse);
		}
#ifdef SP_GAME
		return;
	}
	if (feederID == FEEDER_SAVEGAMES)
	{
		s_savegame.currentLine = index;
		UI_HandleLoadSelection();
	}
	else if (feederID == FEEDER_MOVES)
	{
		const menuDef_t* menu = Menus_FindByName("datapadMovesMenu");
#else
		return qtrue;
	}

	if (feederID == FEEDER_Q3HEADS)
	{
		int actual = 0;
		UI_SelectedTeamHead(index, &actual);
		uiInfo.q3SelectedHead = index;
		trap->Cvar_Set("ui_selectedmodel_index", va("%i", index));
		index = actual;
		if (index >= 0 && index < uiInfo.q3HeadCount)
		{
			trap->Cvar_Set("model", uiInfo.q3HeadNames[index]); //standard model
			trap->Cvar_Set("char_color_red", "255"); //standard colors
			trap->Cvar_Set("char_color_green", "255");
			trap->Cvar_Set("char_color_blue", "255");
		}
	}
	else if (feederID == FEEDER_MOVES)
	{
		const menuDef_t* menu = UI_MovesMenu();
#endif

		if (menu)
		{
			itemDef_t* item_def_s = Menu_FindItemByName(menu, "character");
			if (item_def_s)
			{
#ifdef SP_GAME
				const modelDef_t* modelPtr = static_cast<modelDef_t*>(item_def_s->typeData);
				if (modelPtr)
				{
					if (datapadMoveData[uiInfo.movesTitleIndex][index].anim)
					{
						char skin[MAX_QPATH];
#else
				const modelDef_t* modelPtr = item_def_s->typeData.model;
				if (modelPtr)
				{
					char skin[MAX_QPATH] = { 0 };
					int animRunLength = 0;
#endif
						ItemParse_model_g2anim_go(item_def_s, datapadMoveData[uiInfo.movesTitleIndex][index].anim);

#ifdef SP_GAME
						uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item_def_s->ghoul2[0], "model_root",
							modelPtr->g2anim,
							qtrue);

						uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
#else
					Com_sprintf(skin, sizeof skin, "models/players/%s/model.glm",
						UI_Cvar_VariableString("ui_char_model"));
					ItemParse_asset_model_go(item_def_s, skin, &animRunLength);
					UI_UpdateCharacterSkin();

					uiInfo.moveAnimTime = uiInfo.uiDC.realTime + animRunLength;

					if (datapadMoveData[uiInfo.movesTitleIndex][index].anim)
					{
#endif

						// Play sound for anim
						if (datapadMoveData[uiInfo.movesTitleIndex][index].sound == MDS_FORCE_JUMP)
						{
#ifdef SP_GAME
							DC->startLocalSound(uiInfo.uiDC.Assets.datapadmoveJumpSound, CHAN_LOCAL);
#else
							trap->S_StartLocalSound(uiInfo.uiDC.Assets.moveJumpSound, CHAN_LOCAL);
#endif
						}
						else if (datapadMoveData[uiInfo.movesTitleIndex][index].sound == MDS_ROLL)
						{
#ifdef SP_GAME
							DC->startLocalSound(uiInfo.uiDC.Assets.datapadmoveRollSound, CHAN_LOCAL);
#else
							trap->S_StartLocalSound(uiInfo.uiDC.Assets.moveRollSound, CHAN_LOCAL);
#endif
						}
						else if (datapadMoveData[uiInfo.movesTitleIndex][index].sound == MDS_SABER)
						{
							// Randomly choose one sound
							const int soundI = Q_irand(1, 6);
							const sfxHandle_t* soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound1;
							if (soundI == 2)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound2;
							}
							else if (soundI == 3)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound3;
							}
							else if (soundI == 4)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound4;
							}
							else if (soundI == 5)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound5;
							}
							else if (soundI == 6)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound6;
							}

#ifdef SP_GAME
							DC->startLocalSound(*soundPtr, CHAN_LOCAL);
#else
							trap->S_StartLocalSound(*soundPtr, CHAN_LOCAL);
#endif
						}

						if (datapadMoveData[uiInfo.movesTitleIndex][index].desc)
						{
#ifdef SP_GAME
							Cvar_Set("ui_move_desc", datapadMoveData[uiInfo.movesTitleIndex][index].desc);
						}

						Com_sprintf(skin, sizeof skin, "models/players/%s/|%s|%s|%s",
							Cvar_VariableString("g_char_model"),
							Cvar_VariableString("g_char_skin_head"),
							Cvar_VariableString("g_char_skin_torso"),
							Cvar_VariableString("g_char_skin_legs")
						);

						ItemParse_model_g2skin_go(item_def_s, skin);
					}
#else
							trap->Cvar_Set("ui_move_desc", datapadMoveData[uiInfo.movesTitleIndex][index].desc);
						}
					}
					UI_SaberAttachToChar(item_def_s);
#endif
				}
			}
		}
	}
	else if (feederID == FEEDER_MOVES_TITLES)
	{
		uiInfo.movesTitleIndex = index;
		uiInfo.movesBaseAnim = datapadMoveTitleBaseAnims[uiInfo.movesTitleIndex];
#ifdef SP_GAME
		const menuDef_t* menu = Menus_FindByName("datapadMovesMenu");
#else
		const menuDef_t* menu = UI_MovesMenu();
#endif

		if (menu)
		{
			itemDef_t* item_def_s = Menu_FindItemByName(menu, "character");
			if (item_def_s)
			{
#ifdef SP_GAME
				const modelDef_t* modelPtr = static_cast<modelDef_t*>(item_def_s->typeData);
				if (modelPtr)
				{
#else
				const modelDef_t* modelPtr = item_def_s->typeData.model;
				if (modelPtr)
				{
					char skin[MAX_QPATH] = { 0 };
					int animRunLength = 0;

					uiInfo.movesBaseAnim = datapadMoveTitleBaseAnims[uiInfo.movesTitleIndex];
#endif
					ItemParse_model_g2anim_go(item_def_s, uiInfo.movesBaseAnim);

#ifdef SP_GAME
					uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item_def_s->ghoul2[0], "model_root", modelPtr->g2anim,
						qtrue);
				}
			}
		}
#else
					Com_sprintf(skin, sizeof skin, "models/players/%s/model.glm",
						UI_Cvar_VariableString("ui_char_model"));
					ItemParse_asset_model_go(item_def_s, skin, &animRunLength);

					UI_UpdateCharacterSkin();
				}
			}
		}
	}
	else if (feederID == FEEDER_SIEGE_TEAM1)
	{
		if (!g_siegedFeederForcedSet)
		{
			g_UIGloballySelectedSiegeClass = UI_SiegeClassNum(siegeTeam1->classes[index]);
			trap->Cvar_Set("ui_classDesc", g_UIClassDescriptions[g_UIGloballySelectedSiegeClass].desc);

			//g_siegedFeederForcedSet = 1;
			//Menu_SetFeederSelection(NULL, FEEDER_SIEGE_TEAM2, -1, NULL);

			UI_SiegeSetCvarsForClass(siegeTeam1->classes[index]);
		}
		g_siegedFeederForcedSet = 0;
	}
	else if (feederID == FEEDER_SIEGE_TEAM2)
	{
		if (!g_siegedFeederForcedSet)
		{
			g_UIGloballySelectedSiegeClass = UI_SiegeClassNum(siegeTeam2->classes[index]);
			trap->Cvar_Set("ui_classDesc", g_UIClassDescriptions[g_UIGloballySelectedSiegeClass].desc);

			//g_siegedFeederForcedSet = 1;
			//Menu_SetFeederSelection(NULL, FEEDER_SIEGE_TEAM2, -1, NULL);

			UI_SiegeSetCvarsForClass(siegeTeam2->classes[index]);
		}
		g_siegedFeederForcedSet = 0;
	}
	else if (feederID == FEEDER_FORCECFG)
	{
		int newindex = index;

		if (uiForceSide == FORCE_LIGHTSIDE)
		{
			newindex += uiInfo.forceConfigLightIndexBegin;
			if (newindex >= uiInfo.forceConfigCount)
			{
				return qfalse;
			}
		}
		else
		{
			//else dark
			newindex += uiInfo.forceConfigDarkIndexBegin;
			if (newindex >= uiInfo.forceConfigCount || newindex > uiInfo.forceConfigLightIndexBegin)
			{
				//dark gets read in before light
				return qfalse;
			}
		}

		if (index >= 0 && index < uiInfo.forceConfigCount)
		{
			UI_ForceConfigHandle(uiInfo.forceConfigSelected, index);
			uiInfo.forceConfigSelected = index;
		}
	}
	else if (feederID == FEEDER_MAPS || feederID == FEEDER_ALLMAPS)
	{
		int actual = 0;

		const int map = feederID == FEEDER_ALLMAPS ? ui_currentNetMap.integer : ui_currentMap.integer;
		if (uiInfo.mapList[map].cinematic >= 0)
		{
			trap->CIN_StopCinematic(uiInfo.mapList[map].cinematic);
			uiInfo.mapList[map].cinematic = -1;
		}
		const char* checkValid = UI_SelectedMap(index, &actual);

		if (!checkValid || !checkValid[0])
		{
			//this isn't a valid map to select, so reselect the current
			index = ui_mapIndex.integer;
			UI_SelectedMap(index, &actual);
		}

		trap->Cvar_Set("ui_mapIndex", va("%d", index));
		gUISelectedMap = index;
		ui_mapIndex.integer = index;

		if (feederID == FEEDER_MAPS)
		{
			trap->Cvar_Set("ui_currentMap", va("%d", actual));
			trap->Cvar_Update(&ui_currentMap);
			uiInfo.mapList[ui_currentMap.integer].cinematic = trap->CIN_PlayCinematic(
				va("%s.roq", uiInfo.mapList[ui_currentMap.integer].mapLoadName), 0, 0, 0, 0,
				CIN_loop | CIN_silent);
		}
		else
		{
			trap->Cvar_Set("ui_currentNetMap", va("%d", actual));
			trap->Cvar_Update(&ui_currentNetMap);
			uiInfo.mapList[ui_currentNetMap.integer].cinematic = trap->CIN_PlayCinematic(
				va("%s.roq", uiInfo.mapList[ui_currentNetMap.integer].mapLoadName), 0, 0, 0, 0,
				CIN_loop | CIN_silent);
		}
	}
	else if (feederID == FEEDER_SERVERS)
	{
		uiInfo.serverStatus.currentServer = index;
		trap->LAN_GetServerInfo(UI_SourceForLAN(), uiInfo.serverStatus.displayServers[index], info,
			MAX_STRING_CHARS);
		uiInfo.serverStatus.currentServerPreview = trap->R_RegisterShaderNoMip(
			va("levelshots/%s", Info_ValueForKey(info, "mapname")));
		if (uiInfo.serverStatus.currentServerCinematic >= 0)
		{
			trap->CIN_StopCinematic(uiInfo.serverStatus.currentServerCinematic);
			uiInfo.serverStatus.currentServerCinematic = -1;
		}
		const char* mapName = Info_ValueForKey(info, "mapname");
		if (mapName && *mapName)
		{
			uiInfo.serverStatus.currentServerCinematic = trap->CIN_PlayCinematic(
				va("%s.roq", mapName), 0, 0, 0, 0, CIN_loop | CIN_silent);
		}
	}
	else if (feederID == FEEDER_SERVERSTATUS)
	{
		//
	}
	else if (feederID == FEEDER_FINDPLAYER)
	{
		uiInfo.currentFoundPlayerServer = index;
		//
		if (index < uiInfo.numFoundPlayerServers - 1)
		{
			// build a new server status for this server
			Q_strncpyz(uiInfo.serverStatusAddress,
				uiInfo.foundPlayerServerAddresses[uiInfo.currentFoundPlayerServer],
				sizeof uiInfo.serverStatusAddress);
			Menu_SetFeederSelection(NULL, FEEDER_SERVERSTATUS, 0, NULL);
			UI_BuildServerStatus(qtrue);
		}
	}
	else if (feederID == FEEDER_PLAYER_LIST)
	{
		uiInfo.playerIndex = index;
	}
	else if (feederID == FEEDER_TEAM_LIST)
	{
		uiInfo.teamIndex = index;
#endif
	}
	else if (feederID == FEEDER_MODS)
	{
		uiInfo.modIndex = index;
	}
#ifdef SP_GAME
	else if (feederID == FEEDER_PLAYER_SPECIES)
	{
		if (index >= 0 && index < uiInfo.playerSpeciesCount)
		{
			uiInfo.playerSpeciesIndex = index;
		}
	}
	else if (feederID == FEEDER_LANGUAGES)
	{
		uiInfo.languageCountIndex = index;
#else
	else if (feederID == FEEDER_CINEMATICS)
	{
		uiInfo.movieIndex = index;
		if (uiInfo.previewMovie >= 0)
		{
			trap->CIN_StopCinematic(uiInfo.previewMovie);
		}
		uiInfo.previewMovie = -1;
	}
	else if (feederID == FEEDER_DEMOS)
	{
		uiInfo.demoIndex = index;
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			Item_RunScript(item, uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].actionText);
		}
#endif
	}
	else if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
#ifdef SP_GAME
			Cvar_Set("ui_char_skin_head", uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name);
#else
			trap->Cvar_Set("ui_char_skin_head",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name);
#endif
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
#ifdef SP_GAME
			Cvar_Set("ui_char_skin_torso", uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name);
#else
			trap->Cvar_Set("ui_char_skin_torso",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name);
#endif
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
#ifdef SP_GAME
			Cvar_Set("ui_char_skin_legs", uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name);
		}
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			Item_RunScript(item, uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].actionText);
		}
	}
	/*	else if (feederID == FEEDER_CINEMATICS)
		{
			uiInfo.movieIndex = index;
			if (uiInfo.previewMovie >= 0)
			{
				trap_CIN_StopCinematic(uiInfo.previewMovie);
			}
			uiInfo.previewMovie = -1;
		}
		else if (feederID == FEEDER_DEMOS)
		{
			uiInfo.demoIndex = index;
		}
	*/
}

void Key_KeynumToStringBuf(int keynum, char* buf, int buflen);
void Key_GetBindingBuf(int keynum, char* buf, int buflen);

static qboolean UI_Crosshair_HandleKey(int flags, float* special, const int key)
{
#else
			trap->Cvar_Set("ui_char_skin_legs",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name);
		}
	}
	else if (feederID == FEEDER_PLAYER_SPECIES)
	{
		if (index >= 0 && index < uiInfo.playerSpeciesCount)
		{
			uiInfo.playerSpeciesIndex = index;
		}
	}
	else if (feederID == FEEDER_LANGUAGES)
	{
		uiInfo.languageCountIndex = index;
	}
	else if (feederID == FEEDER_SIEGE_BASE_CLASS)
	{
		const int team = (int)trap->Cvar_VariableValue("ui_team");
		const int baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

		UI_UpdateCvarsForClass(team, baseClass, index);
	}
	else if (feederID == FEEDER_SIEGE_CLASS_WEAPONS)
	{
		//		trap->Cvar_VariableStringBuffer( va("ui_class_weapondesc%i", index), info, sizeof(info) );
		//		trap->Cvar_Set( "ui_itemforceinvdesc", info );
	}
	else if (feederID == FEEDER_SIEGE_CLASS_INVENTORY)
	{
		//		trap->Cvar_VariableStringBuffer( va("ui_class_itemdesc%i", index), info, sizeof(info) );
		//		trap->Cvar_Set( "ui_itemforceinvdesc", info );
	}
	else if (feederID == FEEDER_SIEGE_CLASS_FORCE)
	{
		//		int validCnt = 0;

		trap->Cvar_VariableStringBuffer(va("ui_class_power%i", index), info, sizeof info);

		//count them up
		for (int i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (strcmp(HolocronIcons[i], info) == 0)
			{
				trap->Cvar_Set("ui_itemforceinvdesc", forcepowerDesc[i]);
			}
		}
	}
	else if (feederID == FEEDER_HOLOCRON_LIST)
	{
		uiInfo.holocronIndex = index;  // store the selection
		trap->Cvar_Set("ui_selectedHolocron", uiInfo.holocronNames[index]);
	}
	return qtrue;
}

static qboolean UI_Crosshair_HandleKey(int flags, float* special, int key)
{
#endif
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		if (key == A_MOUSE2)
		{
			uiInfo.currentCrosshair--;
		}
		else
		{
			uiInfo.currentCrosshair++;
		}

		if (uiInfo.currentCrosshair >= NUM_CROSSHAIRS)
		{
			uiInfo.currentCrosshair = 0;
		}
		else if (uiInfo.currentCrosshair < 0)
		{
			uiInfo.currentCrosshair = NUM_CROSSHAIRS - 1;
		}
#ifdef SP_GAME
		Cvar_Set("cg_drawCrosshair", va("%d", uiInfo.currentCrosshair));
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_OwnerDrawHandleKey(const int ownerDraw, const int flags, float* special, const int key)
{
	switch (ownerDraw)
	{
	case UI_CROSSHAIR:
		UI_Crosshair_HandleKey(flags, special, key);
		break;
	default:
		break;
	}

	return qfalse;
}

//unfortunately we cannot rely on any game/cgame module code to do our animation stuff,
//because the ui can be loaded while the game/cgame are not loaded. So we're going to recreate what we need here.
#undef MAX_ANIM_FILES
#define MAX_ANIM_FILES 32

class ui_animFileSet_t
{
public:
	char filename[MAX_QPATH];
	animation_t animations[MAX_ANIMATIONS];
}; // ui_animFileSet_t
static ui_animFileSet_t ui_knownAnimFileSets[MAX_ANIM_FILES];

int ui_numKnownAnimFileSets;

/*
==============================
UI_ParseAnimationFile

Parses animation.cfg into the UI animation table.
Modern version using shared AnimCFG helpers.
==============================
*/
static qboolean UI_ParseAnimationFile(const char* af_filename)
{
	// Sized to the file instead of a fixed 180 KB buffer.
	std::vector<char> text;

	animation_t* animations = ui_knownAnimFileSets[ui_numKnownAnimFileSets].animations;

	// Load animation.cfg using renderer cache
	if (!AnimCFG_Load(re.GetAnimationCFG, af_filename, text))
	{
		return qfalse;
	}

	const char* text_p = text.data();

	// Initialise all animations with defaults
	for (int i = 0; i < MAX_ANIMATIONS; i++)
	{
		animations[i].firstFrame = 0;
		animations[i].numFrames = 0;
		animations[i].loopFrames = -1;
		animations[i].frameLerp = 100;
	}

	COM_BeginParseSession();

	while (qtrue)
	{
		// Read animation name
		const char* token = COM_Parse(&text_p);
		if (!token || !token[0])
		{
			break; // EOF
		}

		const int animNum = GetIDForString(animTable, token);
		if (animNum < 0 || animNum >= MAX_ANIMATIONS)
		{
			// Skip unknown tokens until end of line
			do
			{
				token = COM_ParseExt(&text_p, qfalse);
			} while (token && token[0] != '\0');

			continue;
		}

		// Preserve name for warnings
		char anim_name[MAX_QPATH];
		Q_strncpyz(anim_name, token, sizeof(anim_name));

		// Read row values
		AnimCFG_Row row;
		if (!AnimCFG_ReadRow(&text_p, row))
		{
			Com_Printf(S_COLOR_YELLOW "WARNING: %s has an incomplete row for %s, ignored\n",
				af_filename, anim_name);
			continue;
		}

		// Store validated row
		AnimCFG_Store(animations[animNum], row, anim_name, af_filename);
	}

	COM_EndParseSession();
	return qtrue;
}

static qboolean UI_ParseAnimFileSet(const char* animCFG, int* animFileIndex)
{
	//Not going to bother parsing the sound config here.
	char afilename[MAX_QPATH];
	char strippedName[MAX_QPATH];
	int i = 0;

	Q_strncpyz(strippedName, animCFG, sizeof strippedName);
	char* slash = strrchr(strippedName, '/');
	if (slash)
	{
		// truncate modelName to find just the dir not the extension
		*slash = 0;
	}

	//if this anims file was loaded before, don't parse it again, just point to the correct table of info
	for (i = 0; i < ui_numKnownAnimFileSets; i++)
	{
		if (Q_stricmp(ui_knownAnimFileSets[i].filename, strippedName) == 0)
		{
			*animFileIndex = i;
			return qtrue;
		}
	}

	if (ui_numKnownAnimFileSets == MAX_ANIM_FILES)
	{
		//TOO MANY!
		for (i = 0; i < MAX_ANIM_FILES; i++)
		{
			Com_Printf("animfile[%d]: %s\n", i, ui_knownAnimFileSets[i].filename);
		}
		Com_Error(ERR_FATAL, "UI_ParseAnimFileSet: %d == MAX_ANIM_FILES == %d", ui_numKnownAnimFileSets,
			MAX_ANIM_FILES);
	}

	//Okay, time to parse in a new one
	Q_strncpyz(ui_knownAnimFileSets[ui_numKnownAnimFileSets].filename, strippedName,
		sizeof ui_knownAnimFileSets[ui_numKnownAnimFileSets].filename);

	// Load and parse animations.cfg file
	Com_sprintf(afilename, sizeof afilename, "%s/animation.cfg", strippedName);
	if (!UI_ParseAnimationFile(afilename))
	{
		*animFileIndex = -1;
		return qfalse;
	}

	//set index and increment
	*animFileIndex = ui_numKnownAnimFileSets++;

	return qtrue;
}

static int UI_G2SetAnim(CGhoul2Info* ghlInfo, const char* boneName, const int animNum, const qboolean freeze)
{
	int animIndex = 0;

	const char* GLAName = re.G2API_GetGLAName(ghlInfo);

	if (!GLAName || !GLAName[0])
	{
		return 0;
	}

	UI_ParseAnimFileSet(GLAName, &animIndex);

	if (animIndex != -1)
	{
		const animation_t* anim = &ui_knownAnimFileSets[animIndex].animations[animNum];
		if (anim->numFrames <= 0)
		{
			return 0;
		}
		const int sFrame = anim->firstFrame;
		const int eFrame = anim->firstFrame + anim->numFrames;
		int flags = BONE_ANIM_OVERRIDE;
		const int time = uiInfo.uiDC.realTime;
		const float animSpeed = 50.0f / anim->frameLerp;

		// Freeze anim if it's not looping, special hack for datapad moves menu
		if (freeze)
		{
			if (anim->loopFrames == -1)
			{
				flags = BONE_ANIM_OVERRIDE_FREEZE;
			}
			else
			{
				flags = BONE_ANIM_OVERRIDE_LOOP;
			}
		}
		else if (anim->loopFrames != -1)
		{
			flags = BONE_ANIM_OVERRIDE_LOOP;
		}
		flags |= BONE_ANIM_BLEND;
		constexpr int blendTime = 150;

		re.G2API_SetBoneAnim(ghlInfo, boneName, sFrame, eFrame, flags, animSpeed, time, -1, blendTime);

		return anim->frameLerp * (anim->numFrames - 2);
	}

	return 0;
}

static qboolean UI_ParseColorData(const char* buf, playerSpeciesInfo_t& species)
{
	const char* p = buf;

	COM_BeginParseSession();

	species.ColorCount = 0;
	species.ColorMax = 16;

	// Initial allocation
	species.Color = static_cast<playerColor_t*>(
		malloc(species.ColorMax * sizeof(playerColor_t)));

	if (!species.Color)
	{
		COM_EndParseSession();
		return qfalse;
	}

	while (p)
	{
#else
		trap->Cvar_Set("cg_drawCrosshair", va("%d", uiInfo.currentCrosshair));
		return qtrue;
	}
	return qfalse;
}

static qboolean GameType_Parse(char** p, qboolean join)
{
	const char* token = COM_ParseExt(p, qtrue);

	if (token[0] != '{')
	{
		return qfalse;
	}

	if (join)
	{
		uiInfo.numJoinGameTypes = 0;
	}
	else
	{
		uiInfo.numGameTypes = 0;
	}

	while (1)
	{
		token = COM_ParseExt(p, qtrue);

		if (Q_stricmp(token, "}") == 0)
		{
			return qtrue;
		}

		if (!token || token[0] == 0)
		{
			return qfalse;
		}

		if (token[0] == '{')
		{
			// two tokens per line, character name and sex
			if (join)
			{
				if (!String_Parse(p, &uiInfo.joinGameTypes[uiInfo.numJoinGameTypes].gameType) || !Int_Parse(
					p, &uiInfo.joinGameTypes[uiInfo.numJoinGameTypes].gtEnum))
				{
					return qfalse;
				}
			}
			else
			{
				if (!String_Parse(p, &uiInfo.gameTypes[uiInfo.numGameTypes].gameType) || !Int_Parse(
					p, &uiInfo.gameTypes[uiInfo.numGameTypes].gtEnum))
				{
					return qfalse;
				}
			}

			if (join)
			{
				if (uiInfo.numJoinGameTypes < MAX_GAMETYPES)
				{
					uiInfo.numJoinGameTypes++;
				}
				else
				{
					Com_Printf("Too many net game types, last one replace!\n");
				}
			}
			else
			{
				if (uiInfo.numGameTypes < MAX_GAMETYPES)
				{
					uiInfo.numGameTypes++;
				}
				else
				{
					Com_Printf("Too many game types, last one replace!\n");
				}
			}

			token = COM_ParseExt(p, qtrue);
			if (token[0] != '}')
			{
				return qfalse;
			}
		}
	}
}

static qboolean MapList_Parse(char** p)
{
	const char* token = COM_ParseExt(p, qtrue);

	if (token[0] != '{')
	{
		return qfalse;
	}

	uiInfo.mapCount = 0;

	while (1)
	{
		token = COM_ParseExt(p, qtrue);

		if (Q_stricmp(token, "}") == 0)
		{
			return qtrue;
		}

		if (!token || token[0] == 0)
		{
			return qfalse;
		}

		if (token[0] == '{')
		{
			if (!String_Parse(p, &uiInfo.mapList[uiInfo.mapCount].mapName) || !String_Parse(
				p, &uiInfo.mapList[uiInfo.mapCount].mapLoadName)
				|| !Int_Parse(p, &uiInfo.mapList[uiInfo.mapCount].teamMembers))
			{
				return qfalse;
			}

			if (!String_Parse(p, &uiInfo.mapList[uiInfo.mapCount].opponentName))
			{
				return qfalse;
			}

			uiInfo.mapList[uiInfo.mapCount].typeBits = 0;

			while (1)
			{
				token = COM_ParseExt(p, qtrue);
				if (token[0] >= '0' && token[0] <= '9')
				{
					uiInfo.mapList[uiInfo.mapCount].typeBits |= (1 << (token[0] - 0x030));
				}
				else
				{
					break;
				}
			}
			uiInfo.mapList[uiInfo.mapCount].cinematic = -1;
			uiInfo.mapList[uiInfo.mapCount].levelShot = trap->R_RegisterShaderNoMip(
				va("levelshots/%s_small", uiInfo.mapList[uiInfo.mapCount].mapLoadName));

			if (uiInfo.mapCount < MAX_MAPS)
			{
				uiInfo.mapCount++;
			}
			else
			{
				Com_Printf("Too many maps, last one replaced!\n");
			}
		}
	}
}

static void UI_ParseGameInfo(const char* teamFile) {
	char* token = NULL;
	char* p = NULL;
	char* buff = NULL;
	//int mode = 0; TTimo: unused

	buff = GetMenuBuffer(teamFile);
	if (!buff) {
		return;
	}

	p = buff;

	COM_BeginParseSession("UI_ParseGameInfo");

	while (1) {
		token = COM_ParseExt((const char**)(&p), qtrue);
		if (!token || token[0] == 0 || token[0] == '}') {
			break;
		}

		if (Q_stricmp(token, "}") == 0) {
			break;
		}

		if (Q_stricmp(token, "gametypes") == 0) {
			if (GameType_Parse(&p, qfalse)) {
				continue;
			}
			else {
				break;
			}
		}

		if (Q_stricmp(token, "joingametypes") == 0) {
			if (GameType_Parse(&p, qtrue)) {
				continue;
			}
			else {
				break;
			}
		}

		if (Q_stricmp(token, "maps") == 0) {
			// start a new menu
			MapList_Parse(&p);
		}
	}
}

static void UI_Pause(qboolean b)
{
	if (b)
	{
		// pause the game and set the ui keycatcher
		UI_PauseNormalSpeed();
		trap->Cvar_Set("cl_paused", "1");
		trap->Key_SetCatcher(KEYCATCH_UI);
	}
	else
	{
		// unpause the game and clear the ui keycatcher
		trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
		trap->Key_ClearStates();
		trap->Cvar_Set("cl_paused", "0");
	}
}

static int UI_PlayCinematic(const char* name, float x, float y, float w, float h)
{
	return trap->CIN_PlayCinematic(name, x, y, w, h, CIN_loop | CIN_silent);
}

static void UI_StopCinematic(int handle)
{
	if (handle >= 0)
	{
		trap->CIN_StopCinematic(handle);
	}
	else
	{
		handle = abs(handle);
		if (handle == UI_MAPCINEMATIC)
		{
			if (uiInfo.mapList[ui_currentMap.integer].cinematic >= 0)
			{
				trap->CIN_StopCinematic(uiInfo.mapList[ui_currentMap.integer].cinematic);
				uiInfo.mapList[ui_currentMap.integer].cinematic = -1;
			}
		}
		else if (handle == UI_NETMAPCINEMATIC)
		{
			if (uiInfo.serverStatus.currentServerCinematic >= 0)
			{
				trap->CIN_StopCinematic(uiInfo.serverStatus.currentServerCinematic);
				uiInfo.serverStatus.currentServerCinematic = -1;
			}
		}
		else if (handle == UI_CLANCINEMATIC)
		{
			const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
			if (i >= 0 && i < uiInfo.teamCount)
			{
				if (uiInfo.teamList[i].cinematic >= 0)
				{
					trap->CIN_StopCinematic(uiInfo.teamList[i].cinematic);
					uiInfo.teamList[i].cinematic = -1;
				}
			}
		}
	}
}

static void UI_DrawCinematic(int handle, float x, float y, float w, float h)
{
	trap->CIN_SetExtents(handle, x, y, w, h);
	trap->CIN_DrawCinematic(handle);
}

static void UI_RunCinematicFrame(int handle)
{
	trap->CIN_RunCinematic(handle);
}

/*
=================
UI_LoadForceConfig_List
=================
Looks in the directory for force config files (.fcf) and loads the name in
*/
void UI_LoadForceConfig_List(void)
{
	int numfiles = 0;
	char filelist[2048] = { 0 };
	int filelen = 0;
	qboolean lightSearch = qfalse;

	uiInfo.forceConfigCount = 0;
	Com_sprintf(uiInfo.forceConfigNames[uiInfo.forceConfigCount],
		sizeof uiInfo.forceConfigNames[uiInfo.forceConfigCount], "Custom");
	uiInfo.forceConfigCount++;
	//Always reserve index 0 as the "custom" config

nextSearch:
	if (lightSearch)
	{
		//search light side folder
		numfiles = trap->FS_GetFileList("Account/Rebels", "fcf", filelist, 2048);
		uiInfo.forceConfigLightIndexBegin = uiInfo.forceConfigCount - 1;
	}
	else
	{
		//search dark side folder
		numfiles = trap->FS_GetFileList("Account/Empire", "fcf", filelist, 2048);
		uiInfo.forceConfigDarkIndexBegin = uiInfo.forceConfigCount - 1;
	}

	char* fileptr = filelist;

	for (int j = 0; j < numfiles && uiInfo.forceConfigCount < MAX_FORCE_CONFIGS; j++, fileptr += filelen + 1)
	{
		char configname[128] = { 0 };
		filelen = strlen(fileptr);
		COM_StripExtension(fileptr, configname, sizeof configname);

		if (lightSearch)
		{
			uiInfo.forceConfigSide[uiInfo.forceConfigCount] = qtrue; //light side config
		}
		else
		{
			uiInfo.forceConfigSide[uiInfo.forceConfigCount] = qfalse; //dark side config
		}

		Com_sprintf(uiInfo.forceConfigNames[uiInfo.forceConfigCount],
			sizeof uiInfo.forceConfigNames[uiInfo.forceConfigCount], configname);
		uiInfo.forceConfigCount++;
	}

	if (!lightSearch)
	{
		lightSearch = qtrue;
		goto nextSearch;
	}
}

/*
=================
bIsImageFile
builds path and scans for valid image extentions
=================
*/
static qboolean bIsImageFile(const char* dirptr, const char* skinname)
{
	char fpath[MAX_QPATH] = { 0 };
	int f = 0;

	Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.jpg", dirptr, skinname);
	trap->FS_Open(fpath, &f, FS_READ);
	if (!f)
	{
		//not there, try png
		Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.png", dirptr, skinname);
		trap->FS_Open(fpath, &f, FS_READ);
	}
	if (!f)
	{
		//not there, try tga
		Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.tga", dirptr, skinname);
		trap->FS_Open(fpath, &f, FS_READ);
	}
	if (f)
	{
		trap->FS_Close(f);
		return qtrue;
	}

	return qfalse;
}

/*
===========================
UI_BuildQ3Model_List

Builds the list of Q3-style player heads.
Moves large buffers off the stack to avoid MSVC C6262.
===========================
*/
static void UI_BuildQ3Model_List(void)
{
	// Allocate large buffers on heap instead of stack
	char* dirlist = (char*)UI_Alloc(16384);
	char* filelist = (char*)UI_Alloc(16384);

	if (!dirlist || !filelist)
	{
		Com_Printf(S_COLOR_RED "UI_BuildQ3Model_List: failed to allocate buffers\n" S_COLOR_WHITE);
		return;
	}

	char skinname[64] = { 0 };
	int dirlen = 0;
	int filelen = 0;

	uiInfo.q3HeadCount = 0;
	uiInfo.loadedDemos = 0;

	// ---------------------------------------------------------
	// Iterate directory of all player models
	// ---------------------------------------------------------
	const int numdirs = trap->FS_GetFileList("models/players", "/", dirlist, 16384);
	char* dirptr = dirlist;

	for (int i = 0; i < numdirs && uiInfo.q3HeadCount < MAX_Q3PLAYERMODELS; i++, dirptr += dirlen + 1)
	{
		dirlen = strlen(dirptr);

		if (dirlen && dirptr[dirlen - 1] == '/')
		{
			dirptr[dirlen - 1] = '\0';
		}

		if (!strcmp(dirptr, ".") || !strcmp(dirptr, ".."))
		{
			continue;
		}

		// Fill filelist buffer
		const int numfiles = trap->FS_GetFileList(va("models/players/%s", dirptr), "skin", filelist, 16384);
		char* fileptr = filelist;

		for (int j = 0; j < numfiles && uiInfo.q3HeadCount < MAX_Q3PLAYERMODELS; j++, fileptr += filelen + 1)
		{
			filelen = strlen(fileptr);

			COM_StripExtension(fileptr, skinname, sizeof(skinname));

			const int skin_len = strlen(skinname);
			int k = 0;

			// Skip to underscore
			while (k < skin_len && skinname[k] && skinname[k] != '_')
			{
				k++;
			}

			// Trim prefix before underscore
			if (skinname[k] == '_')
			{
				int p = 0;
				while (skinname[k])
				{
					skinname[p] = skinname[k];
					k++;
					p++;
				}
				skinname[p] = '\0';
			}

			const char* check = &skinname[1];

			if (bIsImageFile(dirptr, check) == qtrue)
			{
				qboolean icon_exists = qfalse;

				if (skinname[0] == '_')
				{
					skinname[0] = '/';
				}

				// Check for duplicates
				for (int s = 0; s < uiInfo.q3HeadCount; s++)
				{
					if (!Q_stricmp(va("%s%s", dirptr, skinname), uiInfo.q3HeadNames[s]))
					{
						icon_exists = qtrue;
						break;
					}
				}

				if (icon_exists == qtrue)
				{
					continue;
				}

				// Store head name
				Com_sprintf(
					uiInfo.q3HeadNames[uiInfo.q3HeadCount],
					sizeof(uiInfo.q3HeadNames[uiInfo.q3HeadCount]),
					"%s%s",
					dirptr,
					skinname
				);

				uiInfo.q3HeadIcons[uiInfo.q3HeadCount] = 0;
				uiInfo.q3HeadCount++;
			}

			if (uiInfo.q3HeadCount >= MAX_Q3PLAYERMODELS)
			{
				return;
			}
		}
	}
}

static void UI_SiegeInit(void)
{
	//Load the player class types
	BG_SiegeLoadClasses(g_UIClassDescriptions);

	if (!bgNumSiegeClasses)
	{
		//We didn't find any?!
		Com_Error(ERR_DROP, "Couldn't find any player classes for Siege");
	}

	//Now load the teams since we have class data.
	BG_SiegeLoadTeams();

	if (!bgNumSiegeTeams)
	{
		//React same as with classes.
		Com_Error(ERR_DROP, "Couldn't find any player teams for Siege");
	}
}

/*
=================
UI_ParseColorData
=================
*//*
===============================
UI_ParseColorData

Parses color entries from a buffer into a species->Color array.
Expands dynamically as needed. Returns qtrue on success, qfalse on error.
===============================
*/
static qboolean UI_ParseColorData(char* buf, playerSpeciesInfo_t* species, char* file)
{
	const char* p = buf;

	COM_BeginParseSession(file);

	// Initialize color storage
	species->ColorCount = 0;
	species->ColorMax = 16;

	species->Color = (playerColor_t*)malloc(species->ColorMax * sizeof(playerColor_t));
	if (species->Color == NULL)
	{
		Com_Printf(S_COLOR_RED "UI_ParseColorData: malloc failed for initial Color array\n" S_COLOR_WHITE);
		return qfalse;
	}

	while (p != NULL)
	{
#endif
		// Read shader token
		const char* token = COM_ParseExt(&p, qtrue);
		if (token[0] == '\0')
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return (species.ColorCount != 0) ? qtrue : qfalse;
		}

		// Expand array if needed (SAFE REALLOC)
		if (species.ColorCount >= species.ColorMax)
		{
			species.ColorMax *= 2;

			void* newPtr = realloc(species.Color,
				species.ColorMax * sizeof(playerColor_t));

			if (!newPtr)
			{
				// Free everything allocated so far
				free(species.Color);
				species.Color = nullptr;

				COM_EndParseSession();
				return qfalse;
			}

			species.Color = static_cast<playerColor_t*>(newPtr);
		}

		// Prepare new entry
		memset(&species.Color[species.ColorCount], 0, sizeof(playerColor_t));
		Q_strncpyz(species.Color[species.ColorCount].shader, token, MAX_QPATH);
#else
			// End of file — success
			return qtrue;
		}

		// Expand array if needed
		if (species->ColorCount >= species->ColorMax)
		{
			species->ColorMax *= 2;

			playerColor_t* newPtr = (playerColor_t*)realloc(
				species->Color,
				species->ColorMax * sizeof(playerColor_t)
			);

			if (newPtr == NULL)
			{
				Com_Printf(S_COLOR_RED "UI_ParseColorData: realloc failed expanding Color array\n" S_COLOR_WHITE);
				free(species->Color);
				species->Color = NULL;
				return qfalse;
			}

			species->Color = newPtr;
		}

		// Clear the new entry
		memset(&species->Color[species->ColorCount], 0, sizeof(playerColor_t));

		// Store shader name
		Q_strncpyz(species->Color[species->ColorCount].shader, token, MAX_QPATH);
#endif

		// Expect '{'
		token = COM_ParseExt(&p, qtrue);
		if (token[0] != '{')
		{
#ifdef SP_GAME
			COM_EndParseSession();
#else
			Com_Printf(S_COLOR_RED "UI_ParseColorData: Expected '{' after shader '%s' in %s\n" S_COLOR_WHITE,
				species->Color[species->ColorCount].shader, file);
#endif
			return qfalse;
		}

		// Parse action block
		token = COM_ParseExt(&p, qtrue);
		while (token[0] != '}')
		{
			if (token[0] == '\0')
			{
#ifdef SP_GAME
				COM_EndParseSession();
				return qfalse;
			}

			Q_strcat(species.Color[species.ColorCount].actionText,
				ACTION_BUFFER_SIZE, token);
			Q_strcat(species.Color[species.ColorCount].actionText,
				ACTION_BUFFER_SIZE, " ");

			token = COM_ParseExt(&p, qtrue);
		}

		species.ColorCount++;
	}

	COM_EndParseSession();
	return qtrue; // logically unreachable, but kept for completeness
}

/*
=================
bIsImageFile
builds path and scans for valid image extentions
=================
*/
static qboolean IsImageFile(const char* dirptr, const char* skinname, const qboolean building)
{
	char fpath[MAX_QPATH];
	int f = 0;

	Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.jpg", dirptr, skinname);
	ui.FS_FOpenFile(fpath, &f, FS_READ);
	if (!f)
	{
		//not there, try png
		Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.png", dirptr, skinname);
		ui.FS_FOpenFile(fpath, &f, FS_READ);
	}
	if (!f)
	{
		//not there, try tga
		Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.tga", dirptr, skinname);
		ui.FS_FOpenFile(fpath, &f, FS_READ);
	}
	if (f)
	{
		ui.FS_FCloseFile(f);
		if (building) ui.R_RegisterShaderNoMip(fpath);
		return qtrue;
	}

	return qfalse;
}
#else
				Com_Printf(S_COLOR_RED "UI_ParseColorData: Unexpected EOF inside action block in %s\n" S_COLOR_WHITE, file);
				return qfalse;
			}

			Q_strcat(species->Color[species->ColorCount].actionText, ACTION_BUFFER_SIZE, token);
			Q_strcat(species->Color[species->ColorCount].actionText, ACTION_BUFFER_SIZE, " ");

			token = COM_ParseExt(&p, qtrue);
		}

		// Completed one color entry
		species->ColorCount++;
	}

	// Should never reach here
	return qtrue;
}
#endif

static void UI_FreeSpecies(playerSpeciesInfo_t* species)
{
	free(species->SkinHead);
	free(species->SkinTorso);
	free(species->SkinLeg);
	free(species->Color);
	memset(species, 0, sizeof(playerSpeciesInfo_t));
}

#ifdef SP_GAME
void UI_FreeAllSpecies()
{
#else
void UI_FreeAllSpecies(void)
{
#endif
	for (int i = 0; i < uiInfo.playerSpeciesCount; i++)
	{
		UI_FreeSpecies(&uiInfo.playerSpecies[i]);
	}
	free(uiInfo.playerSpecies);

	uiInfo.playerSpeciesCount = 0;
	uiInfo.playerSpecies = NULL;
}

/*
=================
PlayerModel_BuildList
=================
*/
// Build the list of player species/models from models/players
static void UI_BuildPlayerModel_List(const qboolean inGameLoad)
{
#ifdef SP_GAME
	PROFILE_ZONE("Load: UI player model list");
	static constexpr size_t DIR_LIST_SIZE = 16384;
#else
	static const size_t DIR_LIST_SIZE = 16384;

	size_t dirListSize = DIR_LIST_SIZE;
	char  stackDirList[8192] = { 0 };
	int   dirlen = 0;
#endif

	// Allocate directory list on heap (avoid large stack usage)
	char* dirlist = (char*)(malloc(DIR_LIST_SIZE));
	if (dirlist == NULL)
	{
#ifdef SP_GAME
		Com_Printf(S_COLOR_RED "ERROR: UI_BuildPlayerModel_List: Failed to allocate %zu bytes for player model directory list.\n",
			DIR_LIST_SIZE);
		return;
	}

	const int building = Cvar_VariableIntegerValue("com_buildscript");
#else
		Com_Printf(
			S_COLOR_YELLOW
			"WARNING: Failed to allocate %u bytes of memory for player model directory list. "
			"Using stack allocated buffer of %u bytes instead.\n",
			(unsigned int)DIR_LIST_SIZE,
			(unsigned int)sizeof(stackDirList)
		);

		dirlist = stackDirList;
		dirListSize = sizeof(stackDirList);
	}
#endif

	// Reset species info
	uiInfo.playerSpeciesCount = 0;
	uiInfo.playerSpeciesIndex = 0;
	uiInfo.playerSpeciesMax = 8;

	uiInfo.playerSpecies = (playerSpeciesInfo_t*)(
		malloc(uiInfo.playerSpeciesMax * sizeof(playerSpeciesInfo_t)));

	if (uiInfo.playerSpecies == NULL)
	{
#ifdef SP_GAME
		free(dirlist);
		Com_Printf(S_COLOR_RED "ERROR: UI_BuildPlayerModel_List: Failed to allocate initial playerSpecies array.\n");
		return;
	}

	// Get list of player model directories
	int dirlen = 0;
	const int numdirs = ui.FS_GetFileList("models/players", "/", dirlist, static_cast<int>(DIR_LIST_SIZE));
#else
		Com_Printf(S_COLOR_RED "UI_BuildPlayerModel_List: failed to allocate initial playerSpecies array\n" S_COLOR_WHITE);
		if (dirlist != stackDirList)
		{
			free(dirlist);
		}
		return;
	}

	// iterate directory of all player models
	const int numdirs = trap->FS_GetFileList("models/players", "/", dirlist, (int)dirListSize);
#endif
	char* dirptr = dirlist;

	for (int i = 0; i < numdirs; i++, dirptr += dirlen + 1)
	{
		int f = 0;
#ifdef SP_GAME
		char fpath[MAX_QPATH];

		dirlen = static_cast<int>(strlen(dirptr));
		if (dirlen <= 0)
		{
			continue;
		}
#else
		char fpath[MAX_QPATH] = { 0 };

		dirlen = (int)strlen(dirptr);

		if (dirlen > 0)
		{
#endif

		// Strip trailing slash
		if (dirptr[dirlen - 1] == '/')
		{
			dirptr[dirlen - 1] = '\0';
			dirlen--;
#ifdef SP_GAME
			if (dirlen <= 0)
			{
				continue;
			}
		}

		// Skip "." and ".."
		if (strcmp(dirptr, ".") == 0 || strcmp(dirptr, "..") == 0)
		{
			continue;
		}

		// Look for PlayerChoice.txt
		if (ui_com_outcast.integer == 0)
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoice.txt", dirptr); //academy version
		}
		else if (ui_com_outcast.integer == 1)
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoicejko.txt", dirptr); //outcast version
		}
		else if (ui_com_outcast.integer == 2)
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoice.txt", dirptr); //mod version
		}
		else if (ui_com_outcast.integer == 3)
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoice.txt", dirptr); //yavIV version
		}
		else if (ui_com_outcast.integer == 4)
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoicejko.txt", dirptr); //darkforces version
		}
		else if (ui_com_outcast.integer == 5)
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoice.txt", dirptr); //kotor version
		}
		else if (ui_com_outcast.integer == 6)
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoice.txt", dirptr); //survival version
		}
		else if (ui_com_outcast.integer == 7)
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoice.txt", dirptr); //nina version
		}
		else if (ui_com_outcast.integer == 8)
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoice_veng.txt", dirptr); //veng version
		}
		else
		{
			Com_sprintf(fpath, sizeof fpath, "models/players/%s/PlayerChoice.txt", dirptr); // default version
		}
		const int filelenChoice = ui.FS_FOpenFile(fpath, &f, FS_READ);

		if (f == 0 || filelenChoice <= 0)
		{
			if (f != 0)
			{
				ui.FS_FCloseFile(f);
			}
			continue;
		}

		// Read PlayerChoice.txt into buffer
		std::vector<char> buffer(static_cast<size_t>(filelenChoice) + 1u);
		ui.FS_Read(buffer.data(), filelenChoice, f);
		ui.FS_FCloseFile(f);

		buffer[static_cast<size_t>(filelenChoice)] = '\0';
#else
			}
		}
		else
		{
			continue;
		}

		if (strcmp(dirptr, ".") == 0 || strcmp(dirptr, "..") == 0)
		{
			continue;
		}

		Com_sprintf(fpath, sizeof(fpath), "models/players/%s/PlayerChoice.txt", dirptr);

		const int filelenChoice = trap->FS_Open(fpath, &f, FS_READ);

		if (f != 0)
		{
			char filelist[2048] = { 0 };
			int  iSkinParts = 0;

			// safe size_t arithmetic to avoid overflow
			size_t allocSize = (size_t)filelenChoice + 1u;
			if (allocSize <= 1u)
			{
				trap->FS_Close(f);
				Com_Printf(S_COLOR_RED "UI_BuildPlayerModel_List: invalid file length for %s\n" S_COLOR_WHITE, fpath);
				continue;
			}

			char* buffer = (char*)malloc(allocSize);
			if (buffer == NULL)
			{
				trap->FS_Close(f);
				Com_Error(ERR_FATAL, "Could not allocate %zu bytes to read %s", allocSize, fpath);
				return;
			}

			trap->FS_Read(buffer, filelenChoice, f);
			trap->FS_Close(f);

			buffer[filelenChoice] = '\0';
#endif

		// Expand species array if needed
		if (uiInfo.playerSpeciesCount >= uiInfo.playerSpeciesMax)
		{
			uiInfo.playerSpeciesMax *= 2;

#ifdef SP_GAME
			void* newPtr = realloc(uiInfo.playerSpecies,
				uiInfo.playerSpeciesMax * sizeof(playerSpeciesInfo_t));

			if (newPtr == nullptr)
			{
				free(dirlist);
				Com_Printf(S_COLOR_RED "ERROR: UI_BuildPlayerModel_List: realloc failed for playerSpecies.\n");
				return;
			}

			uiInfo.playerSpecies = static_cast<playerSpeciesInfo_t*>(newPtr);
#else
				playerSpeciesInfo_t* newPtr = (playerSpeciesInfo_t*)realloc(
					uiInfo.playerSpecies,
					uiInfo.playerSpeciesMax * sizeof(playerSpeciesInfo_t)
				);

				if (newPtr == NULL)
				{
					Com_Printf(S_COLOR_RED "UI_BuildPlayerModel_List: realloc failed expanding playerSpecies array\n" S_COLOR_WHITE);
					free(buffer);
					if (dirlist != stackDirList)
					{
						free(dirlist);
					}
					return;
				}

				uiInfo.playerSpecies = newPtr;
#endif
		}

		// Initialize new species entry
		playerSpeciesInfo_t* species = &uiInfo.playerSpecies[uiInfo.playerSpeciesCount];
		memset(species, 0, sizeof(playerSpeciesInfo_t));
		Q_strncpyz(species->Name, dirptr, MAX_QPATH);

#ifdef SP_GAME
		if (UI_ParseColorData(buffer.data(), *species) == qfalse)
		{
			ui.Printf("UI_BuildPlayerModel_List: Errors parsing '%s'\n", fpath);
#else
			if (UI_ParseColorData(buffer, species, fpath) == qfalse)
			{
				Com_Printf(S_COLOR_RED "UI_BuildPlayerModel_List: Errors parsing '%s'\n" S_COLOR_WHITE, fpath);
#endif
		}

		// Initial skin array sizes
		species->SkinHeadMax = 8;
		species->SkinTorsoMax = 8;
		species->SkinLegMax = 8;

		species->SkinHead = (skinName_t*)(malloc(species->SkinHeadMax * sizeof(skinName_t)));
		species->SkinTorso = (skinName_t*)(malloc(species->SkinTorsoMax * sizeof(skinName_t)));
		species->SkinLeg = (skinName_t*)(malloc(species->SkinLegMax * sizeof(skinName_t)));

#ifdef SP_GAME
		if (species->SkinHead == nullptr || species->SkinTorso == nullptr || species->SkinLeg == nullptr)
		{
			UI_FreeSpecies(species);
			continue;
		}

		int iSkinParts = 0;

		// Scan .skin files for this model
		char filelist[2048];
		const int numfiles = ui.FS_GetFileList(
			va("models/players/%s", dirptr),
			".skin",
			filelist,
			sizeof(filelist));

		char* fileptr = filelist;

		for (int j = 0; j < numfiles; j++)
		{
			// Always compute filelen BEFORE advancing fileptr
			const int filelen = static_cast<int>(strlen(fileptr));
			if (filelen <= 0)
			{
				fileptr++;
				continue;
			}

			char skinname[64];
			COM_StripExtension(fileptr, skinname, sizeof(skinname));

			// Advance pointer safely to next entry
			fileptr += filelen + 1;

			if (building != 0)
			{
				ui.FS_FOpenFile(va("models/players/%s/%s", dirptr, skinname), &f, FS_READ);
				if (f != 0)
				{
					ui.FS_FCloseFile(f);
				}

				ui.FS_FOpenFile(va("models/players/%s/sounds.cfg", dirptr), &f, FS_READ);
				if (f != 0)
				{
					ui.FS_FCloseFile(f);
				}

				ui.FS_FOpenFile(va("models/players/%s/animevents.cfg", dirptr), &f, FS_READ);
				if (f != 0)
				{
					ui.FS_FCloseFile(f);
				}
			}

			if (IsImageFile(dirptr, skinname, (building != 0) ? qtrue : qfalse) == qfalse)
			{
				continue;
			}
#else
			free(buffer);

			if (!species->SkinHead || !species->SkinTorso || !species->SkinLeg)
			{
				Com_Printf(S_COLOR_RED "UI_BuildPlayerModel_List: out of memory for '%s' skins\n" S_COLOR_WHITE, dirptr);
				UI_FreeSpecies(species);
				continue;
			}

			const int numfiles = trap->FS_GetFileList(
				va("models/players/%s", dirptr),
				".skin",
				filelist,
				(int)sizeof(filelist)
			);

			char* fileptr = filelist;
			int   filelen = 0;

			for (int j = 0; j < numfiles; j++, fileptr += filelen + 1)
			{
				char skinname[64] = { 0 };

				if (trap->Cvar_VariableValue("fs_copyfiles") > 0.0f)
				{
					trap->FS_Open(va("models/players/%s/%s", dirptr, fileptr), &f, FS_READ);
					if (f != 0)
					{
						trap->FS_Close(f);
					}
				}

				filelen = (int)strlen(fileptr);
				COM_StripExtension(fileptr, skinname, sizeof(skinname));

				if (bIsImageFile(dirptr, skinname) == qtrue)
				{
#endif

			// -----------------------------
			// HEAD SKINS
			// -----------------------------
			if (Q_stricmpn(skinname, "head_", 5) == 0)
			{
				if (species->SkinHeadCount >= species->SkinHeadMax)
				{
					species->SkinHeadMax *= 2;

#ifdef SP_GAME
					void* newPtr = realloc(species->SkinHead,
						species->SkinHeadMax * sizeof(skinName_t));

					if (newPtr == nullptr)
					{
						UI_FreeSpecies(species);
						species->SkinHead = nullptr;
						species->SkinTorso = nullptr;
						species->SkinLeg = nullptr;
						break;
					}

					species->SkinHead = static_cast<skinName_t*>(newPtr);
#else
							skinName_t* newHead = (skinName_t*)realloc(
								species->SkinHead,
								species->SkinHeadMax * sizeof(skinName_t)
							);

							if (newHead == NULL)
							{
								Com_Printf(S_COLOR_RED "UI_BuildPlayerModel_List: realloc failed expanding SkinHead\n" S_COLOR_WHITE);
								species->SkinHeadMax /= 2; // the array did not grow
								// skip just this skin (freeing the species here left Max = 0 for the next skin: realloc(0) + write)
								continue;
							}

							species->SkinHead = newHead;
#endif
				}

				Q_strncpyz(species->SkinHead[species->SkinHeadCount].name, skinname, SKIN_LENGTH);
				species->SkinHeadCount++;
				iSkinParts |= (1 << 0);
			}
			// -----------------------------
			// TORSO SKINS
			// -----------------------------
			else if (Q_stricmpn(skinname, "torso_", 6) == 0)
			{
				if (species->SkinTorsoCount >= species->SkinTorsoMax)
				{
					species->SkinTorsoMax *= 2;

#ifdef SP_GAME
					void* newPtr = realloc(species->SkinTorso,
						species->SkinTorsoMax * sizeof(skinName_t));

					if (newPtr == nullptr)
					{
						UI_FreeSpecies(species);
						species->SkinHead = nullptr;
						species->SkinTorso = nullptr;
						species->SkinLeg = nullptr;
						break;
					}

					species->SkinTorso = static_cast<skinName_t*>(newPtr);
#else
							skinName_t* newTorso = (skinName_t*)realloc(
								species->SkinTorso,
								species->SkinTorsoMax * sizeof(skinName_t)
							);

							if (newTorso == NULL)
							{
								Com_Printf(S_COLOR_RED "UI_BuildPlayerModel_List: realloc failed expanding SkinTorso\n" S_COLOR_WHITE);
								species->SkinTorsoMax /= 2; // the array did not grow
								// skip just this skin (freeing the species here left Max = 0 for the next skin: realloc(0) + write)
								continue;
							}

							species->SkinTorso = newTorso;
#endif
				}

				Q_strncpyz(species->SkinTorso[species->SkinTorsoCount].name, skinname, SKIN_LENGTH);
				species->SkinTorsoCount++;
				iSkinParts |= (1 << 1);
			}
			// -----------------------------
			// LEG SKINS
			// -----------------------------
			else if (Q_stricmpn(skinname, "lower_", 6) == 0)
			{
				if (species->SkinLegCount >= species->SkinLegMax)
				{
					species->SkinLegMax *= 2;

#ifdef SP_GAME
					void* newPtr = realloc(species->SkinLeg,
						species->SkinLegMax * sizeof(skinName_t));

					if (newPtr == nullptr)
					{
						UI_FreeSpecies(species);
						species->SkinHead = nullptr;
						species->SkinTorso = nullptr;
						species->SkinLeg = nullptr;
						break;
					}

					species->SkinLeg = static_cast<skinName_t*>(newPtr);
#else
							skinName_t* newLeg = (skinName_t*)realloc(
								species->SkinLeg,
								species->SkinLegMax * sizeof(skinName_t)
							);

							if (newLeg == NULL)
							{
								Com_Printf(S_COLOR_RED "UI_BuildPlayerModel_List: realloc failed expanding SkinLeg\n" S_COLOR_WHITE);
								species->SkinLegMax /= 2; // the array did not grow
								// skip just this skin (freeing the species here left Max = 0 for the next skin: realloc(0) + write)
								continue;
							}

							species->SkinLeg = newLeg;
#endif
				}

				Q_strncpyz(species->SkinLeg[species->SkinLegCount].name, skinname, SKIN_LENGTH);
				species->SkinLegCount++;
				iSkinParts |= (1 << 2);
			}
		}

#ifdef SP_GAME
		// Must have head + torso + legs (bits 0,1,2 set → 7)
		if (iSkinParts != 7)
		{
#else
			}

			if (iSkinParts < 7)
			{
#endif
				// didn't get a skin for each, then skip this model.
			UI_FreeSpecies(species);
			continue;
		}

		uiInfo.playerSpeciesCount++;

#ifdef SP_GAME
		// Optional precache (skip for rend2)
		if (ui_com_rend2.integer == 0)
		{
			if (inGameLoad == qfalse && ui_PrecacheModels.integer != 0)
			{
				CGhoul2Info_v ghoul2;
#else
			if (com_rend2.integer == 0)
			{
				if ((inGameLoad == qfalse) && (ui_PrecacheModels.integer != 0))
				{
					void* ghoul2 = NULL;
#endif
				Com_sprintf(fpath, sizeof(fpath), "models/players/%s/model.glm", dirptr);

#ifdef SP_GAME
				const int g2Model = DC->g2_InitGhoul2Model(ghoul2, fpath, 0, 0, 0, 0, 0);
				if (g2Model >= 0)
				{
					DC->g2_RemoveGhoul2Model(ghoul2, 0);
				}
			}
		}
	}

	free(dirlist);
}

/*
================
UI_Shutdown
=================
*/
void UI_Shutdown()
{
#else
					const int g2Model = trap->G2API_InitGhoul2Model(&ghoul2, fpath, 0, 0, 0, 0, 0);
					if (g2Model >= 0)
					{
						trap->G2API_CleanGhoul2Models(&ghoul2);
					}
				}
			}
		}
	}

	if (dirlist != stackDirList)
	{
		free(dirlist);
	}
}

void UI_Shutdown(void)
{
	trap->LAN_SaveCachedServers();
	UI_CleanupGhoul2();
#endif
	UI_FreeAllSpecies();
	UI_FreeAllCustomSabers(); // the saber builder

#ifdef SP_GAME
	// UI_Init adds it again on the next UI start ("Cmd_AddCommand: reload_strings already defined")
	Cmd_RemoveCommand("reload_strings");
}

/*
=================
UI_Init
=================
*/
void _UI_Init(const qboolean inGameLoad)
{
	PROFILE_ZONE("Load: UI init");
	// Get the list of possible languages
#ifndef JK2_MODE
	uiInfo.languageCount = SE_GetNumLanguages(); // this does a dir scan, so use carefully
#else
	// sod it, parse every menu strip file until we find a gap in the sequence...
	//
	for (int i = 0; i < 10; i++)
	{
		if (!ui.SP_Register(va("menus%d", i), /*SP_REGISTER_REQUIRED|*/SP_REGISTER_MENU))
			break;
	}
#endif

	uiInfo.inGameLoad = inGameLoad;

	UI_RegisterCvars();

	UI_InitMemory();

	// cache redundant calulations
	trap_GetGlconfig(&uiInfo.uiDC.glconfig);

	// for 640x480 virtualized screen
	uiInfo.uiDC.yscale = uiInfo.uiDC.glconfig.vidHeight * (1.0 / 480.0);
	uiInfo.uiDC.xscale = uiInfo.uiDC.glconfig.vidWidth * (1.0 / 640.0);
	if (uiInfo.uiDC.glconfig.vidWidth * 480 > uiInfo.uiDC.glconfig.vidHeight * 640)
	{
		// wide screen
		uiInfo.uiDC.bias = 0.5 * (uiInfo.uiDC.glconfig.vidWidth - uiInfo.uiDC.glconfig.vidHeight * (640.0 / 480.0));
	}
	else
	{
		// no wide screen
		uiInfo.uiDC.bias = 0;
	}

	Init_Display(&uiInfo.uiDC);

	uiInfo.uiDC.drawText = &Text_Paint;
	uiInfo.uiDC.drawHandlePic = &UI_DrawHandlePic;
	uiInfo.uiDC.drawRect = &_UI_DrawRect;
	uiInfo.uiDC.drawSides = &_UI_DrawSides;
	uiInfo.uiDC.drawTextWithCursor = &Text_PaintWithCursor;
	uiInfo.uiDC.executeText = &Cbuf_ExecuteText;
	uiInfo.uiDC.drawTopBottom = &_UI_DrawTopBottom;
	uiInfo.uiDC.feederCount = &UI_FeederCount;
	uiInfo.uiDC.feederSelection = &UI_FeederSelection;
	uiInfo.uiDC.fillRect = &UI_FillRect;
	uiInfo.uiDC.getBindingBuf = &Key_GetBindingBuf;
	uiInfo.uiDC.getCVarString = Cvar_VariableStringBuffer;
	uiInfo.uiDC.getCVarValue = trap_Cvar_VariableValue;
	uiInfo.uiDC.getOverstrikeMode = &trap_Key_GetOverstrikeMode;
	uiInfo.uiDC.getValue = &UI_GetValue;
	uiInfo.uiDC.keynumToStringBuf = &Key_KeynumToStringBuf;
	uiInfo.uiDC.modelBounds = &trap_R_ModelBounds;
	uiInfo.uiDC.ownerDrawVisible = &UI_OwnerDrawVisible;
	uiInfo.uiDC.ownerDrawWidth = &UI_OwnerDrawWidth;
	uiInfo.uiDC.ownerDrawItem = &UI_OwnerDraw;
	uiInfo.uiDC.Print = &Com_Printf;
	uiInfo.uiDC.registerSound = &trap_S_RegisterSound;
	uiInfo.uiDC.registerModel = ui.R_RegisterModel;
	uiInfo.uiDC.clearScene = &trap_R_ClearScene;
	uiInfo.uiDC.addRefEntityToScene = &trap_R_AddRefEntityToScene;
	uiInfo.uiDC.renderScene = &trap_R_RenderScene;
	uiInfo.uiDC.runScript = &UI_RunMenuScript;
	uiInfo.uiDC.deferScript = &UI_DeferMenuScript;
	uiInfo.uiDC.setBinding = &trap_Key_SetBinding;
	uiInfo.uiDC.setColor = &UI_SetColor;
	uiInfo.uiDC.setCVar = Cvar_Set;
	uiInfo.uiDC.setOverstrikeMode = &trap_Key_SetOverstrikeMode;
	uiInfo.uiDC.startLocalSound = &trap_S_StartLocalSound;
	uiInfo.uiDC.stopCinematic = &UI_StopCinematic;
	uiInfo.uiDC.textHeight = &Text_Height;
	uiInfo.uiDC.textWidth = &Text_Width;
	uiInfo.uiDC.feederItemImage = &UI_FeederItemImage;
	uiInfo.uiDC.feederItemText = &UI_FeederItemText;
	uiInfo.uiDC.ownerDrawHandleKey = &UI_OwnerDrawHandleKey;

	uiInfo.uiDC.registerSkin = re.RegisterSkin;

	uiInfo.uiDC.g2_SetSkin = re.G2API_SetSkin;
	uiInfo.uiDC.g2_SetBoneAnim = re.G2API_SetBoneAnim;
	uiInfo.uiDC.g2_RemoveGhoul2Model = re.G2API_RemoveGhoul2Model;
	uiInfo.uiDC.g2_InitGhoul2Model = re.G2API_InitGhoul2Model;
	uiInfo.uiDC.g2_CleanGhoul2Models = re.G2API_CleanGhoul2Models;
	uiInfo.uiDC.g2_AddBolt = re.G2API_AddBolt;
	uiInfo.uiDC.g2_GetBoltMatrix = re.G2API_GetBoltMatrix;
	uiInfo.uiDC.g2_GiveMeVectorFromMatrix = re.G2API_GiveMeVectorFromMatrix;

	uiInfo.uiDC.g2hilev_SetAnim = UI_G2SetAnim;

	UI_BuildPlayerModel_List(inGameLoad);
	UI_BuildCustomSaber_List(); // the saber builder's hilts (ext_data/sabers/*.csab)

	String_Init();

	const char* menuSet = UI_Cvar_VariableString("ui_menuFiles");

	if (menuSet == nullptr || menuSet[0] == '\0')
	{
		menuSet = "ui/menus.txt";
	}

	if (inGameLoad)
	{
		if (ui_com_outcast.integer == 0)
		{
			UI_LoadMenus("ui/ingame.txt", qtrue); //academy version
		}
		else if (ui_com_outcast.integer == 1)
		{
			UI_LoadMenus("ui/ingame_jko.txt", qtrue); //outcast version
		}
		else if (ui_com_outcast.integer == 2)
		{
			UI_LoadMenus("ui/ingame_cr.txt", qtrue); //mod version
		}
		else if (ui_com_outcast.integer == 3)
		{
			UI_LoadMenus("ui/ingame_yav.txt", qtrue); //yavIV version
		}
		else if (ui_com_outcast.integer == 4)
		{
			UI_LoadMenus("ui/ingame_df.txt", qtrue); //darkforces version
		}
		else if (ui_com_outcast.integer == 5)
		{
			UI_LoadMenus("ui/ingame_kt.txt", qtrue); //kotor version
		}
		else if (ui_com_outcast.integer == 6)
		{
			UI_LoadMenus("ui/ingame_suv.txt", qtrue); //survival version
		}
		else if (ui_com_outcast.integer == 7)
		{
			UI_LoadMenus("ui/ingame_nina.txt", qtrue); //nina version
		}
		else if (ui_com_outcast.integer == 8)
		{
			UI_LoadMenus("ui/ingame_veng.txt", qtrue); //veng version
		}
		else
		{
			UI_LoadMenus("ui/ingame.txt", qtrue);
		}
	}
	else
	{
		UI_LoadMenus(menuSet, qtrue);
	}

	Menus_CloseAll();

	uiInfo.uiDC.whiteShader = ui.R_RegisterShaderNoMip("white");

	AssetCache();

	uis.debugMode = qfalse;

	// sets defaults for ui temp cvars
	uiInfo.effectsColor = static_cast<int>(trap_Cvar_VariableValue("color")) - 1;
	if (uiInfo.effectsColor < 0)
	{
		uiInfo.effectsColor = 0;
	}
	uiInfo.effectsColor = gamecodetoui[uiInfo.effectsColor];
	uiInfo.currentCrosshair = static_cast<int>(trap_Cvar_VariableValue("cg_drawCrosshair"));
	Cvar_Set("ui_mousePitch", trap_Cvar_VariableValue("m_pitch") >= 0 ? "0" : "1");

	Cvar_Set("cg_endcredits", "0"); // Reset value
	Cvar_Set("ui_missionfailed", "0"); // reset

	uiInfo.forcePowerUpdated = FP_UPDATED_NONE;
	uiInfo.selectedWeapon1 = NOWEAPON;
	uiInfo.selectedWeapon2 = NOWEAPON;
	uiInfo.selectedThrowWeapon = NOWEAPON;

	uiInfo.uiDC.Assets.nullSound = trap_S_RegisterSound("sound/null", qfalse);

#ifndef JK2_MODE
	//FIXME hack to prevent error in jk2 by disabling
	trap_S_RegisterSound("sound/interface/weapon_deselect", qfalse);
#endif
}

/*
=================
UI_RegisterCvars
=================
*/
static void UI_RegisterCvars()
{
	size_t i = 0;
	const cvarTable_t* cv = nullptr;

	for (i = 0, cv = cvarTable; i < cvarTableSize; i++, cv++)
	{
		Cvar_Register(cv->vmCvar, cv->cvarName, cv->defaultString, cv->cvarFlags);
		if (cv->update)
			cv->update();
	}
}

/*
=================
UI_ParseMenu
=================
*/
void UI_ParseMenu(const char* menuFile)
{
	char* buffer = nullptr, * holdBuffer = nullptr;
	//	pc_token_t token;

	//Com_DPrintf("Parsing menu file: %s\n", menuFile);
	const int len = PC_StartParseSession(menuFile, &buffer);

	holdBuffer = buffer;

	if (len <= 0)
	{
		Com_Printf("UI_ParseMenu: Unable to load menu %s\n", menuFile);
		return;
	}

	while (true)
	{
		char* token2 = PC_ParseExt();

		if (!*token2)
		{
			break;
		}
		/*
				if ( menuCount == MAX_MENUS )
				{
					PC_ParseWarning("Too many menus!");
					break;
				}
		*/
		if (*token2 == '{')
		{
			continue;
		}
		if (*token2 == '}')
		{
			break;
		}
		if (Q_stricmp(token2, "assetGlobalDef") == 0)
		{
			if (Asset_Parse(&holdBuffer))
			{
				continue;
			}
			break;
		}
		if (Q_stricmp(token2, "menudef") == 0)
		{
			// start a new menu
			Menu_New(holdBuffer);
			continue;
		}

		PC_ParseWarning(va("Invalid keyword '%s'", token2));
	}

	PC_EndParseSession(buffer);
}

/*
=================
Load_Menu
	Load current menu file
=================
*/
static qboolean Load_Menu(const char** holdBuffer)
{
	const char* token2 = COM_ParseExt(holdBuffer, qtrue);

	if (!token2[0])
	{
		return qfalse;
	}

	if (*token2 != '{')
	{
		return qfalse;
	}

	while (true)
	{
		token2 = COM_ParseExt(holdBuffer, qtrue);

		if (!token2 || token2 == nullptr)
		{
			return qfalse;
		}

		if (*token2 == '}')
		{
			return qtrue;
		}
		UI_ParseMenu(token2);
	}
}
#else
}

static qhandle_t UI_RegisterShaderNoMip(const char* name)
{
	if (*name == '*')
	{
		char buf[MAX_CVAR_VALUE_STRING] = { 0 };

		trap->Cvar_VariableStringBuffer(name + 1, buf, sizeof buf);

		if (buf[0])
			return trap->R_RegisterShaderNoMip(buf);
	}

	return trap->R_RegisterShaderNoMip(name);
}
int Text_Height(const char* text, float scale, int i_menu_font);
void _UI_DrawRect(float x, float y, float width, float height, float size, const float* color);
void _UI_DrawSides(float x, float y, float w, float h, float size);
void _UI_DrawTopBottom(float x, float y, float w, float h, float size);

/*
=================
UI_Init
=================
*/
static void UI_Init(qboolean inGameLoad)
{
	// Get the list of possible languages
	uiInfo.languageCount = trap->SE_GetNumLanguages(); // this does a dir scan, so use carefully

	uiInfo.inGameLoad = inGameLoad;

	//initialize all these cvars to "0"
	UI_SiegeSetCvarsForClass(NULL);

	UI_SiegeInit();

	UI_UpdateForcePowers();

	UI_RegisterCvars();
	UI_InitMemory();

	// cache redundant calulations
	trap->GetGlconfig(&uiInfo.uiDC.glconfig);

	// for 640x480 virtualized screen
	uiInfo.uiDC.yscale = uiInfo.uiDC.glconfig.vidHeight * (1.0 / 480.0);
	uiInfo.uiDC.xscale = uiInfo.uiDC.glconfig.vidWidth * (1.0 / 640.0);
	if (uiInfo.uiDC.glconfig.vidWidth * 480 > uiInfo.uiDC.glconfig.vidHeight * 640)
	{
		// wide screen
		uiInfo.uiDC.bias = 0.5 * (uiInfo.uiDC.glconfig.vidWidth - uiInfo.uiDC.glconfig.vidHeight * (640.0 /
			480.0));
	}
	else
	{
		// no wide screen
		uiInfo.uiDC.bias = 0;
	}

	//UI_Load();
	uiInfo.uiDC.registerShaderNoMip = UI_RegisterShaderNoMip;
	uiInfo.uiDC.setColor = &UI_SetColor;
	uiInfo.uiDC.drawHandlePic = &UI_DrawHandlePic;
	uiInfo.uiDC.drawStretchPic = trap->R_DrawStretchPic;
	uiInfo.uiDC.drawText = &Text_Paint;
	uiInfo.uiDC.textWidth = &Text_Width;
	uiInfo.uiDC.textHeight = &Text_Height;
	uiInfo.uiDC.registerModel = trap->R_RegisterModel;
	uiInfo.uiDC.modelBounds = trap->R_ModelBounds;
	uiInfo.uiDC.fillRect = &UI_FillRect;
	uiInfo.uiDC.drawRect = &_UI_DrawRect;
	uiInfo.uiDC.drawSides = &_UI_DrawSides;
	uiInfo.uiDC.drawTopBottom = &_UI_DrawTopBottom;
	uiInfo.uiDC.clearScene = trap->R_ClearScene;
	uiInfo.uiDC.drawSides = &_UI_DrawSides;
	uiInfo.uiDC.addRefEntityToScene = trap->R_AddRefEntityToScene;
	uiInfo.uiDC.renderScene = trap->R_RenderScene;
	uiInfo.uiDC.RegisterFont = trap->R_RegisterFont;
	uiInfo.uiDC.Font_StrLenPixels = trap->R_Font_StrLenPixels;
	uiInfo.uiDC.Font_StrLenChars = trap->R_Font_StrLenChars;
	uiInfo.uiDC.Font_HeightPixels = trap->R_Font_HeightPixels;
	uiInfo.uiDC.Font_DrawString = trap->R_Font_DrawString;
	uiInfo.uiDC.Language_IsAsian = trap->R_Language_IsAsian;
	uiInfo.uiDC.Language_UsesSpaces = trap->R_Language_UsesSpaces;
	uiInfo.uiDC.AnyLanguage_ReadCharFromString = trap->R_AnyLanguage_ReadCharFromString;
	uiInfo.uiDC.ownerDrawItem = &UI_OwnerDraw;
	uiInfo.uiDC.getValue = &UI_GetValue;
	uiInfo.uiDC.ownerDrawVisible = &UI_OwnerDrawVisible;
	uiInfo.uiDC.runScript = &UI_RunMenuScript;
	uiInfo.uiDC.deferScript = &UI_DeferMenuScript;
	uiInfo.uiDC.getTeamColor = &UI_GetTeamColor;
	uiInfo.uiDC.setCVar = trap->Cvar_Set;
	uiInfo.uiDC.getCVarString = trap->Cvar_VariableStringBuffer;
	uiInfo.uiDC.getCVarValue = trap->Cvar_VariableValue;
	uiInfo.uiDC.drawTextWithCursor = &Text_PaintWithCursor;
	uiInfo.uiDC.setOverstrikeMode = trap->Key_SetOverstrikeMode;
	uiInfo.uiDC.getOverstrikeMode = trap->Key_GetOverstrikeMode;
	uiInfo.uiDC.startLocalSound = trap->S_StartLocalSound;
	uiInfo.uiDC.ownerDrawHandleKey = &UI_OwnerDrawHandleKey;
	uiInfo.uiDC.feederCount = &UI_FeederCount;
	uiInfo.uiDC.feederItemImage = &UI_FeederItemImage;
	uiInfo.uiDC.feederItemText = &UI_FeederItemText;
	uiInfo.uiDC.feederSelection = &UI_FeederSelection;
	uiInfo.uiDC.setBinding = trap->Key_SetBinding;
	uiInfo.uiDC.getBindingBuf = trap->Key_GetBindingBuf;
	uiInfo.uiDC.keynumToStringBuf = trap->Key_KeynumToStringBuf;
	uiInfo.uiDC.executeText = trap->Cmd_ExecuteText;
	uiInfo.uiDC.Error = Com_Error;
	uiInfo.uiDC.Print = Com_Printf;
	uiInfo.uiDC.Pause = &UI_Pause;
	uiInfo.uiDC.ownerDrawWidth = &UI_OwnerDrawWidth;
	uiInfo.uiDC.registerSound = trap->S_RegisterSound;
	uiInfo.uiDC.startBackgroundTrack = trap->S_StartBackgroundTrack;
	uiInfo.uiDC.stopBackgroundTrack = trap->S_StopBackgroundTrack;
	uiInfo.uiDC.playCinematic = &UI_PlayCinematic;
	uiInfo.uiDC.stopCinematic = &UI_StopCinematic;
	uiInfo.uiDC.drawCinematic = &UI_DrawCinematic;
	uiInfo.uiDC.runCinematicFrame = &UI_RunCinematicFrame;
	uiInfo.uiDC.ext.Font_StrLenPixels = trap->ext.R_Font_StrLenPixels;

	Init_Display(&uiInfo.uiDC);

	UI_BuildPlayerModel_List(inGameLoad);
	UI_BuildCustomSaber_List(); // the saber builder's hilts (ext_data/sabers/*.csab)

	String_Init();

	uiInfo.uiDC.cursor = trap->R_RegisterShaderNoMip("menu/art/3_cursor2");
	uiInfo.uiDC.whiteShader = trap->R_RegisterShaderNoMip("white");

	AssetCache();

	uiInfo.teamCount = 0;
	uiInfo.characterCount = 0;
	uiInfo.aliasCount = 0;

	UI_ParseGameInfo("ui/SJE_MP/gameinfo.txt");

	const char* menuSet = UI_Cvar_VariableString("ui_menuFilesMP");
	if (menuSet == NULL || menuSet[0] == '\0')
	{
		menuSet = "ui/SJE_MP/mpmenus.txt";
	}

#if 1
	if (inGameLoad)
	{
		UI_LoadMenus("ui/SJE_MP/mpingame.txt", qtrue);
	}
	else if (!ui_bypassMainMenuLoad.integer)
	{
		UI_LoadMenus(menuSet, qtrue);
	}
#else //this was adding quite a giant amount of time to the load time
	UI_LoadMenus(menuSet, qtrue);
	UI_LoadMenus("ui/SJE_MP/mpingame.txt", qtrue);
#endif

	{
		char buf[MAX_NETNAME] = { 0 };
		Q_strncpyz(buf, UI_Cvar_VariableString("name"), sizeof buf);
		trap->Cvar_Register(NULL, "ui_Name", buf, CVAR_INTERNAL);
		trap->Cvar_Register(NULL, "ui_adminpass", UI_Cvar_VariableString("g_adminpassword"), CVAR_INTERNAL);
	}

	Menus_CloseAll();

	trap->LAN_LoadCachedServers();

	UI_BuildQ3Model_List();
	UI_LoadBots();

	UI_LoadForceConfig_List();

	UI_InitForceShaders();

	// sets defaults for ui temp cvars
	uiInfo.currentCrosshair = (int)trap->Cvar_VariableValue("cg_drawCrosshair");
	trap->Cvar_Set("ui_mousePitch", trap->Cvar_VariableValue("m_pitch") >= 0 ? "0" : "1");
	trap->Cvar_Set("ui_mousePitchVeh", trap->Cvar_VariableValue("m_pitchVeh") >= 0 ? "0" : "1");

	uiInfo.serverStatus.currentServerCinematic = -1;
	uiInfo.previewMovie = -1;

	trap->Cvar_Register(NULL, "debug_protocol", "", 0);

	trap->Cvar_Set("ui_actualNetGameType", va("%d", ui_netGametype.integer));
	trap->Cvar_Update(&ui_actualNetGametype);

	uiInfo.holocronCount = 10;
	uiInfo.holocronNames[0] = "Push";
	uiInfo.holocronNames[1] = "Pull";
	uiInfo.holocronNames[2] = "Speed";
	uiInfo.holocronNames[3] = "Grip";
	uiInfo.holocronNames[4] = "Lightning";
	uiInfo.holocronNames[5] = "Rage";
	uiInfo.holocronNames[6] = "Protect";
	uiInfo.holocronNames[7] = "Absorb";
	uiInfo.holocronNames[8] = "Heal";
	uiInfo.holocronNames[9] = "Sight";
}
static qboolean Asset_Parse(int handle);

void UI_ParseMenu(const char* menuFile)
{
	pc_token_t token = { 0 };

	const int len = trap->PC_LoadSource(menuFile);
	if (!len)
	{
		return;
	}

	while (1)
	{
		memset(&token, 0, sizeof(pc_token_t));
		if (!trap->PC_ReadToken(len, &token))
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

		if (token.string[0] == '}')
		{
			break;
		}

		if (Q_stricmp(token.string, "assetGlobalDef") == 0)
		{
			if (Asset_Parse(len))
			{
				continue;
			}
			break;
		}

		if (Q_stricmp(token.string, "menudef") == 0)
		{
			// start a new menu
			Menu_New(len);
		}
	}
	trap->PC_FreeSource(len);
}

static qboolean Load_Menu(int handle)
{
	pc_token_t token = { 0 };

	if (!trap->PC_ReadToken(handle, &token))
		return qfalse;
	if (token.string[0] != '{')
	{
		return qfalse;
	}

	while (1)
	{
		if (!trap->PC_ReadToken(handle, &token))
			return qfalse;

		if (token.string[0] == 0)
		{
			return qfalse;
		}

		if (token.string[0] == '}')
		{
			return qtrue;
		}

		UI_ParseMenu(token.string);
	}
}
#endif

/*
=================
UI_LoadMenus
	Load all menus based on the files listed in the data file in menuFile (default "ui/menus.txt")
=================
*/
void UI_LoadMenus(const char* menuFile, const qboolean reset)
{
#ifdef SP_GAME
	PROFILE_ZONE("Load: UI menus");
	PROFILE_TEXT(menuFile);
	char* buffer = nullptr;
	const char* holdBuffer = nullptr;

	const int start = Sys_Milliseconds();

	int len = ui.FS_ReadFile(menuFile, reinterpret_cast<void**>(&buffer));

	if (len < 1)
	{
		Com_Printf(va(S_COLOR_YELLOW "menu file not found: %s, using default\n", menuFile));
		len = ui.FS_ReadFile("ui/menus.txt", reinterpret_cast<void**>(&buffer));

		if (len < 1)
		{
			Com_Error(ERR_FATAL, "%s",
				va("default menu file not found: ui/menus.txt, unable to continue!\n", menuFile));
		}
	}

	if (reset)
	{
		Menu_Reset();
	}

	holdBuffer = buffer;
	COM_BeginParseSession();
	while (true)
	{
		const char* token2 = COM_ParseExt(&holdBuffer, qtrue);
		if (!*token2)
		{
			break;
		}

		if (*token2 == 0 || *token2 == '}') // End of the menus file
		{
			break;
		}

		if (*token2 == '{')
		{
			continue;
		}
		if (Q_stricmp(token2, "loadmenu") == 0)
		{
			if (Load_Menu(&holdBuffer))
			{
				continue;
			}
			break;
		}
		Com_Printf("Unknown keyword '%s' in menus file %s\n", token2, menuFile);
	}
	COM_EndParseSession();

	Com_Printf("UI menu load time = %d milli seconds\n", Sys_Milliseconds() - start);
#else
	pc_token_t token = { 0 };

	const int start = trap->Milliseconds();

	trap->PC_LoadGlobalDefines("ui/SJE_MP/menudef.h");

	int len = trap->PC_LoadSource(menuFile);
	if (!len)
	{
		Com_Printf(S_COLOR_YELLOW "menu file not found: %s, using default\n", menuFile);
		len = trap->PC_LoadSource("ui/SJE_MP/mpmenus.txt");
		if (!len)
		{
			trap->Error(ERR_DROP, S_COLOR_RED "default menu file not found: ui/SJE_MP/mpmenus.txt, unable to continue!\n");
		}
	}

	if (reset)
	{
		Menu_Reset();
	}

	while (1)
	{
		if (!trap->PC_ReadToken(len, &token))
			break;
		if (token.string[0] == 0 || token.string[0] == '}')
		{
			break;
		}

		if (token.string[0] == '}')
		{
			break;
		}

		if (Q_stricmp(token.string, "loadmenu") == 0)
		{
			if (Load_Menu(len))
			{
				continue;
			}
			break;
		}
	}

	Com_Printf("UI menu load time = %d milli seconds\n", trap->Milliseconds() - start);
#endif

	Com_Printf("-----------------------------------------------------------------\n");
	Com_Printf("--------------------- Client Initialization ---------------------\n");
	Com_Printf("-----------------------------------------------------------------\n");
#ifdef SP_GAME
	Com_Printf("---------- Genuine SerenityJediEngine-(Solaris Edition)SP--------\n");
#else
	Com_Printf("---------- genuine SerenityJediEngine-(Solaris Edition)MP--------\n");
#endif
	Com_Printf("---------------------Build date 25/12/2026-----------------------\n"); // build date
	Com_Printf("---------------------------Build 01------------------------------\n");
	Com_Printf("-----------------------------------------------------------------\n");
	Com_Printf("------------------------LightSaber-------------------------------\n");
	Com_Printf("-----------An elegant weapon for a more civilized age------------\n");
	Com_Printf("-----------------------------------------------------------------\n");

#ifdef SP_GAME
	Com_Printf("------Type (seta cl_noprint 0) to see text------\n");
	Com_Printf("------Type (helpdebug) to open debug command list------\n");

	ui.FS_FreeFile(buffer); //let go of the buffer
}

/*
=================
UI_Load
=================
*/
void UI_Load()
{
	const char* menuSet = nullptr;
	char lastName[1024];
#else
	Com_Printf("---------Type (Adminlogin <password>) to log in as admin---------\n");

	trap->PC_FreeSource(len);

	trap->PC_RemoveAllGlobalDefines();
}

void UI_Load(void)
{
	char* menuSet = NULL;
	char lastName[1024] = { 0 };
	const int gametype = 0;
#endif
	const menuDef_t* menu = Menu_GetFocused();

	if (menu && menu->window.name)
	{
#ifdef SP_GAME
		strcpy(lastName, menu->window.name);
#else
		Q_strncpyz(lastName, menu->window.name, sizeof lastName);
#endif
	}
	else
	{
		lastName[0] = 0;
	}

	if (uiInfo.inGameLoad)
	{
#ifdef SP_GAME
		if (ui_com_outcast.integer == 0)
		{
			menuSet = "ui/ingame.txt"; //academy version
		}
		else if (ui_com_outcast.integer == 1)
		{
			menuSet = "ui/ingame_jko.txt"; //outcast version
		}
		else if (ui_com_outcast.integer == 2)
		{
			menuSet = "ui/ingame_cr.txt"; //mod version
		}
		else if (ui_com_outcast.integer == 3)
		{
			menuSet = "ui/ingame_yav.txt"; //yavIV version
		}
		else if (ui_com_outcast.integer == 4)
		{
			menuSet = "ui/ingame_df.txt"; //darkforces version
		}
		else if (ui_com_outcast.integer == 5)
		{
			menuSet = "ui/ingame_kt.txt"; //KOTOR version
		}
		else if (ui_com_outcast.integer == 6)
		{
			menuSet = "ui/ingame_suv.txt"; //survival version
		}
		else if (ui_com_outcast.integer == 7)
		{
			menuSet = "ui/ingame_nina.txt"; //nina version
		}
		else if (ui_com_outcast.integer == 8)
		{
			menuSet = "ui/ingame_veng.txt"; //veng version
		}
		else
		{
			menuSet = "ui/ingame.txt";
		}
	}
	else
	{
		menuSet = UI_Cvar_VariableString("ui_menuFiles");
	}
	if (menuSet == nullptr || menuSet[0] == '\0')
	{
		menuSet = "ui/menus.txt";
	}

	String_Init();
#else
		menuSet = "ui/SJE_MP/mpingame.txt";
	}
	else
	{
		menuSet = UI_Cvar_VariableString("ui_menuFilesMP");
	}
	if (menuSet == NULL || menuSet[0] == '\0')
	{
		menuSet = "ui/SJE_MP/mpmenus.txt";
	}

	String_Init();

#ifdef PRE_RELEASE_TADEMO
	UI_ParseGameInfo("demogameinfo.txt");
#else
	UI_ParseGameInfo("ui/SJE_MP/gameinfo.txt");
#endif

	if (gametype != GT_SINGLE_PLAYER)
	{
		UI_LoadBots();
		UI_LoadArenas();
	}
#endif

	UI_LoadMenus(menuSet, qtrue);
	Menus_CloseAll();
	Menus_ActivateByName(lastName);
}

#ifdef SP_GAME
/*
=================
Asset_Parse
=================
*/
qboolean Asset_Parse(char** buffer)
{
	const char* tempStr = nullptr;
	int pointSize = 0;

	char* token = PC_ParseExt();

	if (!token)
	{
		return qfalse;
	}

	if (*token != '{')
	{
		return qfalse;
	}

	while (true)
	{
		token = PC_ParseExt();

		if (!token)
		{
			return qfalse;
		}

		if (*token == '}')
		{
			return qtrue;
		}

		// fonts
		if (Q_stricmp(token, "smallFont") == 0) //legacy, really it only matters which order they are registered
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'smallFont'");
				return qfalse;
			}

			UI_RegisterFont(tempStr);

			//not used anymore
			if (PC_ParseInt(&pointSize))
			{
				//				PC_ParseWarning("Bad 2nd parameter for keyword 'smallFont'");
			}

			continue;
		}

		if (Q_stricmp(token, "mediumFont") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'font'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.qhMediumFont = UI_RegisterFont(tempStr);
			uiInfo.uiDC.Assets.fontRegistered = qtrue;

			//not used
			if (PC_ParseInt(&pointSize))
			{
				//				PC_ParseWarning("Bad 2nd parameter for keyword 'font'");
			}
			continue;
		}

		if (Q_stricmp(token, "bigFont") == 0) //legacy
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'bigFont'");
				return qfalse;
			}

			UI_RegisterFont(tempStr);

			if (PC_ParseInt(&pointSize))
			{
				//				PC_ParseWarning("Bad 2nd parameter for keyword 'bigFont'");
			}

			continue;
		}

#ifdef JK2_MODE
		if (Q_stricmp(token, "stripedFile") == 0)
		{
			if (!PC_ParseStringMem((const char**)&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'stripedFile'");
				return qfalse;
			}

			char sTemp[1024];
			Q_strncpyz(sTemp, tempStr, sizeof(sTemp));
			if (!ui.SP_Register(sTemp, /*SP_REGISTER_REQUIRED|*/SP_REGISTER_MENU))
			{
				PC_ParseWarning(va("(.SP file \"%s\" not found)", sTemp));
				//return qfalse;	// hmmm... dunno about this, don't want to break scripts for just missing subtitles
			}
			else
			{
				//				extern void AddMenuPackageRetryKey(const char *);
				//				AddMenuPackageRetryKey(sTemp);
			}

			continue;
		}
#endif

		// gradientbar
		if (Q_stricmp(token, "gradientbar") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'gradientbar'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.gradientBar = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		// enterMenuSound
		if (Q_stricmp(token, "menuEnterSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'menuEnterSound'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.menuEnterSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// exitMenuSound
		if (Q_stricmp(token, "menuExitSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'menuExitSound'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuExitSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// itemFocusSound
		if (Q_stricmp(token, "itemFocusSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'itemFocusSound'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.itemFocusSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// menuBuzzSound
		if (Q_stricmp(token, "menuBuzzSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'menuBuzzSound'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuBuzzSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// Chose a force power from the ingame force allocation screen (the one where you get to allocate a force power point)
		if (Q_stricmp(token, "forceChosenSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'forceChosenSound'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.forceChosenSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// Unchose a force power from the ingame force allocation screen (the one where you get to allocate a force power point)
		if (Q_stricmp(token, "forceUnchosenSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'forceUnchosenSound'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.forceUnchosenSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveRollSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveRollSound'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveRollSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveJumpSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveRoll'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveJumpSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound1") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound1'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound1 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound2") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound2'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound2 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound3") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound3'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound3 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound4") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound4'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound4 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound5") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound5'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound5 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound6") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound6'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound6 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "cursor") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_katarn") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_katarn'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_katarn = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_kylo") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_kylo'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_kylo = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_luke") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_luke'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_luke = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "fadeClamp") == 0)
		{
			if (PC_ParseFloat(&uiInfo.uiDC.Assets.fadeClamp))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'fadeClamp'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "fadeCycle") == 0)
		{
			if (PC_ParseInt(&uiInfo.uiDC.Assets.fadeCycle))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'fadeCycle'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "fadeAmount") == 0)
		{
			if (PC_ParseFloat(&uiInfo.uiDC.Assets.fadeAmount))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'fadeAmount'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "shadowX") == 0)
		{
			if (PC_ParseFloat(&uiInfo.uiDC.Assets.shadowX))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'shadowX'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "shadowY") == 0)
		{
			if (PC_ParseFloat(&uiInfo.uiDC.Assets.shadowY))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'shadowY'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "shadowColor") == 0)
		{
			if (PC_ParseColor(&uiInfo.uiDC.Assets.shadowColor))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'shadowColor'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.shadowFadeClamp = uiInfo.uiDC.Assets.shadowColor[3];
			continue;
		}

		// precaching various sound files used in the menus
		if (Q_stricmp(token, "precacheSound") == 0)
		{
			if (PC_Script_Parse(&tempStr))
			{
				char* soundFile = nullptr;
				do
				{
					soundFile = COM_ParseExt(&tempStr, qfalse);
					if (soundFile[0] != 0 && soundFile[0] != ';')
					{
						if (!trap_S_RegisterSound(soundFile, qfalse))
						{
							PC_ParseWarning("Can't locate precache sound");
						}
					}
				} while (soundFile[0]);
			}
		}
	}
}

/*
=================
UI_Update
=================
*/
static void UI_Update(const char* name)
{
	const int val = trap_Cvar_VariableValue(name);

	if (Q_stricmp(name, "s_khz") == 0)
	{
		ui.Cmd_ExecuteText(EXEC_APPEND, "snd_restart\n");
		return;
	}

	if (Q_stricmp(name, "ui_SetName") == 0)
	{
		Cvar_Set("name", UI_Cvar_VariableString("ui_Name"));
	}
	else if (Q_stricmp(name, "ui_GetName") == 0)
	{
		Cvar_Set("ui_Name", UI_Cvar_VariableString("name"));
	}
	else if (Q_stricmp(name, "ui_r_colorbits") == 0)
	{
		switch (val)
		{
		case 0:
			Cvar_SetValue("ui_r_depthbits", 0);
			break;

		case 16:
			Cvar_SetValue("ui_r_depthbits", 16);
			break;

		case 32:
			Cvar_SetValue("ui_r_depthbits", 24);
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_r_lodbias") == 0)
	{
		switch (val)
		{
		case 0:
			Cvar_SetValue("ui_r_subdivisions", 4);
			break;
		case 1:
			Cvar_SetValue("ui_r_subdivisions", 12);
			break;

		case 2:
			Cvar_SetValue("ui_r_subdivisions", 20);
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_r_glCustom") == 0)
	{
		switch (val)
		{
		case 0: // high quality

			Cvar_SetValue("ui_r_fullScreen", 0);
			Cvar_SetValue("ui_r_subdivisions", 4);
			Cvar_SetValue("ui_r_lodbias", 0);
			Cvar_SetValue("ui_r_colorbits", 32);
			Cvar_SetValue("ui_r_depthbits", 24);
			Cvar_SetValue("ui_r_picmip", 0);
			Cvar_SetValue("ui_r_mode", 4);
			Cvar_SetValue("ui_r_texturebits", 32);
			Cvar_SetValue("ui_r_fastSky", 0);
			Cvar_SetValue("ui_r_inGameVideo", 1);
			Cvar_SetValue("ui_cg_shadows", 3);
			Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_LINEAR");
			break;

		case 1: // normal
			Cvar_SetValue("ui_r_fullScreen", 0);
			Cvar_SetValue("ui_r_subdivisions", 4);
			Cvar_SetValue("ui_r_lodbias", 0);
			Cvar_SetValue("ui_r_colorbits", 0);
			Cvar_SetValue("ui_r_depthbits", 24);
			Cvar_SetValue("ui_r_picmip", 1);
			Cvar_SetValue("ui_r_mode", 3);
			Cvar_SetValue("ui_r_texturebits", 0);
			Cvar_SetValue("ui_r_fastSky", 0);
			Cvar_SetValue("ui_r_inGameVideo", 1);
			Cvar_SetValue("ui_cg_shadows", 3);
			Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_LINEAR");
			break;

		case 2: // fast

			Cvar_SetValue("ui_r_fullScreen", 0);
			Cvar_SetValue("ui_r_subdivisions", 12);
			Cvar_SetValue("ui_r_lodbias", 1);
			Cvar_SetValue("ui_r_colorbits", 0);
			Cvar_SetValue("ui_r_depthbits", 0);
			Cvar_SetValue("ui_r_picmip", 2);
			Cvar_SetValue("ui_r_mode", 3);
			Cvar_SetValue("ui_r_texturebits", 0);
			Cvar_SetValue("ui_r_fastSky", 1);
			Cvar_SetValue("ui_r_inGameVideo", 0);
			Cvar_SetValue("ui_cg_shadows", 1);
			Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_NEAREST");
			break;

		case 3: // fastest

			Cvar_SetValue("ui_r_fullScreen", 0);
			Cvar_SetValue("ui_r_subdivisions", 20);
			Cvar_SetValue("ui_r_lodbias", 2);
			Cvar_SetValue("ui_r_colorbits", 16);
			Cvar_SetValue("ui_r_depthbits", 16);
			Cvar_SetValue("ui_r_mode", 3);
			Cvar_SetValue("ui_r_picmip", 3);
			Cvar_SetValue("ui_r_texturebits", 16);
			Cvar_SetValue("ui_r_fastSky", 1);
			Cvar_SetValue("ui_r_inGameVideo", 0);
			Cvar_SetValue("ui_cg_shadows", 0);
			Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_NEAREST");
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_mousePitch") == 0)
	{
		if (val == 0)
		{
			Cvar_SetValue("m_pitch", 0.022f);
		}
		else
		{
			Cvar_SetValue("m_pitch", -0.022f);
		}
	}
	else
	{
		//failure!!
		Com_Printf("unknown UI script UPDATE %s\n", name);
	}
}

constexpr auto ASSET_SCROLLBAR = "gfx/menus/scrollbar.tga";
constexpr auto ASSET_SCROLLBAR_ARROWDOWN = "gfx/menus/scrollbar_arrow_dwn_a.tga";
constexpr auto ASSET_SCROLLBAR_ARROWUP = "gfx/menus/scrollbar_arrow_up_a.tga";
constexpr auto ASSET_SCROLLBAR_ARROWLEFT = "gfx/menus/scrollbar_arrow_left.tga";
constexpr auto ASSET_SCROLLBAR_ARROWRIGHT = "gfx/menus/scrollbar_arrow_right.tga";
constexpr auto ASSET_SCROLL_THUMB = "gfx/menus/scrollbar_thumb.tga";
constexpr auto ASSET_KATARN = "gfx/menus/cursor_katarn.tga";
constexpr auto ASSET_KYLO = "gfx/menus/cursor_kylo.tga";
constexpr auto ASSET_LUKE = "gfx/menus/cursor_luke.tga";

/*
=================
AssetCache
=================
*/
void AssetCache()
{
	PROFILE_ZONE("Load: UI asset cache");
	//	int n;
	uiInfo.uiDC.Assets.scrollBar = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR);
	uiInfo.uiDC.Assets.scrollBarArrowDown = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWDOWN);
	uiInfo.uiDC.Assets.scrollBarArrowUp = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWUP);
	uiInfo.uiDC.Assets.scrollBarArrowLeft = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWLEFT);
	uiInfo.uiDC.Assets.scrollBarArrowRight = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWRIGHT);
	uiInfo.uiDC.Assets.scrollBarThumb = ui.R_RegisterShaderNoMip(ASSET_SCROLL_THUMB);

	uiInfo.uiDC.Assets.sliderBar = ui.R_RegisterShaderNoMip("menu/new/slider");
	uiInfo.uiDC.Assets.sliderThumb = ui.R_RegisterShaderNoMip("menu/new/sliderthumb");

	uiInfo.uiDC.Assets.cursor_katarn = ui.R_RegisterShaderNoMip(ASSET_KATARN);
	uiInfo.uiDC.Assets.cursor_kylo = ui.R_RegisterShaderNoMip(ASSET_KYLO);
	uiInfo.uiDC.Assets.cursor_luke = ui.R_RegisterShaderNoMip(ASSET_LUKE);
}

/*
================
_UI_DrawSides
=================
*/
void _UI_DrawSides(const float x, const float y, const float w, const float h, float size)
{
	size *= uiInfo.uiDC.xscale;
	trap_R_DrawStretchPic(x, y, size, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap_R_DrawStretchPic(x + w - size, y, size, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}

/*
================
_UI_DrawTopBottom
=================
*/
void _UI_DrawTopBottom(const float x, const float y, const float w, const float h, float size)
{
	size *= uiInfo.uiDC.yscale;
	trap_R_DrawStretchPic(x, y, w, size, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap_R_DrawStretchPic(x, y + h - size, w, size, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}

/*
================
UI_DrawRect

Coordinates are 640*480 virtual values
=================
*/
void _UI_DrawRect(const float x, const float y, const float width, const float height, const float size,
	const float* color)
{
	trap_R_SetColor(color);

	_UI_DrawTopBottom(x, y, width, height, size);
	_UI_DrawSides(x, y, width, height, size);

	trap_R_SetColor(nullptr);
}

/*
=================
UI_UpdateCvars
=================
*/
void UI_UpdateCvars()
{
	size_t i = 0;
	const cvarTable_t* cv = nullptr;

	for (i = 0, cv = cvarTable; i < cvarTableSize; i++, cv++)
	{
		if (cv->vmCvar)
		{
			const int modCount = cv->vmCvar->modificationCount;
			Cvar_Update(cv->vmCvar);
			if (cv->vmCvar->modificationCount != modCount)
			{
				if (cv->update)
					cv->update();
			}
		}
	}
}

/*
=================
UI_DrawEffects
=================
*/
static void UI_DrawEffects(const rectDef_t* rect, float scale, vec4_t color)
{
	UI_DrawHandlePic(rect->x, rect->y - 14, 128, 8, 0/*uiInfo.uiDC.Assets.fxBasePic*/);
	UI_DrawHandlePic(rect->x + uiInfo.effectsColor * 16 + 8, rect->y - 16, 16, 12,
		0/*uiInfo.uiDC.Assets.fxPic[uiInfo.effectsColor]*/);
}

/*
=================
UI_Version
=================
*/
static void UI_Version(const rectDef_t* rect, const float scale, vec4_t color, const int iFontIndex)
{
	const int width = DC->textWidth(Q3_VERSION, scale, 0);

	DC->drawText(rect->x - width, rect->y, scale, color, Q3_VERSION, 0, ITEM_TEXTSTYLE_SHADOWED, iFontIndex);
}
#else
static qboolean Asset_Parse(int handle)
{
	pc_token_t token = { 0 };

	if (!trap->PC_ReadToken(handle, &token))
		return qfalse;
	if (Q_stricmp(token.string, "{") != 0)
	{
		return qfalse;
	}

	while (1)
	{
		memset(&token, 0, sizeof(pc_token_t));

		if (!trap->PC_ReadToken(handle, &token))
			return qfalse;

		if (Q_stricmp(token.string, "}") == 0)
		{
			return qtrue;
		}

		// font
		if (Q_stricmp(token.string, "font") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(handle, &token) || !PC_Int_Parse(handle, &pointSize))
			{
				return qfalse;
			}
			//trap->R_RegisterFont(tempStr, pointSize, &uiInfo.uiDC.Assets.textFont);
			uiInfo.uiDC.Assets.qhMediumFont = trap->R_RegisterFont(token.string);
			uiInfo.uiDC.Assets.fontRegistered = qtrue;
			continue;
		}

		if (Q_stricmp(token.string, "smallFont") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(handle, &token) || !PC_Int_Parse(handle, &pointSize))
			{
				return qfalse;
			}
			//trap->R_RegisterFont(token, pointSize, &uiInfo.uiDC.Assets.smallFont);
			uiInfo.uiDC.Assets.qhSmallFont = trap->R_RegisterFont(token.string);
			continue;
		}

		if (Q_stricmp(token.string, "small2Font") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(handle, &token) || !PC_Int_Parse(handle, &pointSize))
			{
				return qfalse;
			}
			//trap->R_RegisterFont(token, pointSize, &uiInfo.uiDC.Assets.smallFont);
			uiInfo.uiDC.Assets.qhSmall2Font = trap->R_RegisterFont(token.string);
			continue;
		}

		if (Q_stricmp(token.string, "bigFont") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(handle, &token) || !PC_Int_Parse(handle, &pointSize))
			{
				return qfalse;
			}
			//trap->R_RegisterFont(token, pointSize, &uiInfo.uiDC.Assets.bigFont);
			uiInfo.uiDC.Assets.qhBigFont = trap->R_RegisterFont(token.string);
			continue;
		}

		if (Q_stricmp(token.string, "cursor") == 0)
		{
			if (!PC_String_Parse(handle, &uiInfo.uiDC.Assets.cursorStr))
			{
				Com_Printf(S_COLOR_YELLOW, "Bad 1st parameter for keyword 'cursor'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor = trap->R_RegisterShaderNoMip(uiInfo.uiDC.Assets.cursorStr);
			continue;
		}

		// gradientbar
		if (Q_stricmp(token.string, "gradientbar") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.gradientBar = trap->R_RegisterShaderNoMip(token.string);
			continue;
		}

		// enterMenuSound
		if (Q_stricmp(token.string, "menuEnterSound") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuEnterSound = trap->S_RegisterSound(token.string);
			continue;
		}

		// exitMenuSound
		if (Q_stricmp(token.string, "menuExitSound") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuExitSound = trap->S_RegisterSound(token.string);
			continue;
		}

		// itemFocusSound
		if (Q_stricmp(token.string, "itemFocusSound") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.itemFocusSound = trap->S_RegisterSound(token.string);
			continue;
		}

		// menuBuzzSound
		if (Q_stricmp(token.string, "menuBuzzSound") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuBuzzSound = trap->S_RegisterSound(token.string);
			continue;
		}

		if (Q_stricmp(token.string, "fadeClamp") == 0)
		{
			if (!PC_Float_Parse(handle, &uiInfo.uiDC.Assets.fadeClamp))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "fadeCycle") == 0)
		{
			if (!PC_Int_Parse(handle, &uiInfo.uiDC.Assets.fadeCycle))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "fadeAmount") == 0)
		{
			if (!PC_Float_Parse(handle, &uiInfo.uiDC.Assets.fadeAmount))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "shadowX") == 0)
		{
			if (!PC_Float_Parse(handle, &uiInfo.uiDC.Assets.shadowX))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "shadowY") == 0)
		{
			if (!PC_Float_Parse(handle, &uiInfo.uiDC.Assets.shadowY))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "shadowColor") == 0)
		{
			if (!PC_Color_Parse(handle, &uiInfo.uiDC.Assets.shadowColor))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.shadowFadeClamp = uiInfo.uiDC.Assets.shadowColor[3];
			continue;
		}

		if (Q_stricmp(token.string, "moveRollSound") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.moveRollSound = trap->S_RegisterSound(token.string);
			}
			continue;
		}

		if (Q_stricmp(token.string, "moveJumpSound") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.moveJumpSound = trap->S_RegisterSound(token.string);
			}

			continue;
		}
		if (Q_stricmp(token.string, "datapadmoveSaberSound1") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound1 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound2") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound2 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound3") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound3 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound4") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound4 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound5") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound5 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound6") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound6 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		// precaching various sound files used in the menus
		if (Q_stricmp(token.string, "precacheSound") == 0)
		{
			const char* tempStr = NULL;
			if (PC_Script_Parse(handle, &tempStr))
			{
				char* soundFile = NULL;
				do
				{
					soundFile = COM_ParseExt(&tempStr, qfalse);
					if (soundFile[0] != 0 && soundFile[0] != ';')
					{
						trap->S_RegisterSound(soundFile);
					}
				} while (soundFile[0]);
			}
		}
	}
}

static void UI_Update(const char* name)
{
	const int val = trap->Cvar_VariableValue(name);

	if (Q_stricmp(name, "s_khz") == 0)
	{
		trap->Cmd_ExecuteText(EXEC_APPEND, "snd_restart\n");
		return;
	}

	if (!Q_stricmp(name, "ui_SetName"))
	{
		char buf[MAX_NETNAME] = { 0 };
		Q_strncpyz(buf, UI_Cvar_VariableString("ui_Name"), sizeof buf);
		trap->Cvar_Set("name", buf);
	}
	else if (Q_stricmp(name, "ui_SetAdminPass") == 0)
	{
		trap->Cmd_ExecuteText(EXEC_APPEND, va("adminlogin \"%s\"\n", UI_Cvar_VariableString("ui_adminpass")));
	}
	else if (Q_stricmp(name, "ui_setRate") == 0)
	{
		const float rate = trap->Cvar_VariableValue("rate");
		if (rate >= 5000)
		{
			trap->Cvar_Set("cl_maxpackets", "30");
			trap->Cvar_Set("cl_packetdup", "1");
		}
		else if (rate >= 4000)
		{
			trap->Cvar_Set("cl_maxpackets", "15");
			trap->Cvar_Set("cl_packetdup", "2"); // favor less prediction errors when there's packet loss
		}
		else
		{
			trap->Cvar_Set("cl_maxpackets", "15");
			trap->Cvar_Set("cl_packetdup", "1"); // favor lower bandwidth
		}
	}
	else if (Q_stricmp(name, "ui_GetAdminPass") == 0)
	{
		trap->Cvar_Set("ui_adminpass", UI_Cvar_VariableString("g_adminpassword"));
	}
	else if (!Q_stricmp(name, "ui_GetName"))
	{
		char buf[MAX_NETNAME] = { 0 };
		Q_strncpyz(buf, UI_Cvar_VariableString("name"), sizeof buf);
		trap->Cvar_Set("ui_Name", buf);
	}
	else if (Q_stricmp(name, "ui_r_colorbits") == 0)
	{
		switch (val)
		{
		case 0:
			trap->Cvar_SetValue("ui_r_depthbits", 0);
			break;

		case 16:
			trap->Cvar_SetValue("ui_r_depthbits", 16);
			break;

		case 32:
			trap->Cvar_SetValue("ui_r_depthbits", 24);
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_r_lodbias") == 0)
	{
		switch (val)
		{
		case 0:
			trap->Cvar_SetValue("ui_r_subdivisions", 4);
			break;
		case 1:
			trap->Cvar_SetValue("ui_r_subdivisions", 12);
			break;

		case 2:
			trap->Cvar_SetValue("ui_r_subdivisions", 20);
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_r_glCustom") == 0)
	{
		switch (val)
		{
		case 0: // high quality

			trap->Cvar_SetValue("ui_r_fullScreen", 0);
			trap->Cvar_SetValue("ui_r_subdivisions", 4);
			trap->Cvar_SetValue("ui_r_lodbias", 0);
			trap->Cvar_SetValue("ui_r_colorbits", 32);
			trap->Cvar_SetValue("ui_r_depthbits", 24);
			trap->Cvar_SetValue("ui_r_picmip", 0);
			trap->Cvar_SetValue("ui_r_mode", 4);
			trap->Cvar_SetValue("ui_r_texturebits", 32);
			trap->Cvar_SetValue("ui_r_fastSky", 0);
			trap->Cvar_SetValue("ui_r_inGameVideo", 1);
			trap->Cvar_SetValue("ui_cg_shadows", 3);
			trap->Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_LINEAR");
			break;

		case 1: // normal
			trap->Cvar_SetValue("ui_r_fullScreen", 0);
			trap->Cvar_SetValue("ui_r_subdivisions", 4);
			trap->Cvar_SetValue("ui_r_lodbias", 0);
			trap->Cvar_SetValue("ui_r_colorbits", 0);
			trap->Cvar_SetValue("ui_r_depthbits", 24);
			trap->Cvar_SetValue("ui_r_picmip", 1);
			trap->Cvar_SetValue("ui_r_mode", 3);
			trap->Cvar_SetValue("ui_r_texturebits", 0);
			trap->Cvar_SetValue("ui_r_fastSky", 0);
			trap->Cvar_SetValue("ui_r_inGameVideo", 1);
			trap->Cvar_SetValue("ui_cg_shadows", 3);
			trap->Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_LINEAR");
			break;

		case 2: // fast

			trap->Cvar_SetValue("ui_r_fullScreen", 0);
			trap->Cvar_SetValue("ui_r_subdivisions", 12);
			trap->Cvar_SetValue("ui_r_lodbias", 1);
			trap->Cvar_SetValue("ui_r_colorbits", 0);
			trap->Cvar_SetValue("ui_r_depthbits", 0);
			trap->Cvar_SetValue("ui_r_picmip", 2);
			trap->Cvar_SetValue("ui_r_mode", 3);
			trap->Cvar_SetValue("ui_r_texturebits", 0);
			trap->Cvar_SetValue("ui_r_fastSky", 1);
			trap->Cvar_SetValue("ui_r_inGameVideo", 0);
			trap->Cvar_SetValue("ui_cg_shadows", 1);
			trap->Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_NEAREST");
			break;

		case 3: // fastest

			trap->Cvar_SetValue("ui_r_fullScreen", 0);
			trap->Cvar_SetValue("ui_r_subdivisions", 20);
			trap->Cvar_SetValue("ui_r_lodbias", 2);
			trap->Cvar_SetValue("ui_r_colorbits", 16);
			trap->Cvar_SetValue("ui_r_depthbits", 16);
			trap->Cvar_SetValue("ui_r_mode", 3);
			trap->Cvar_SetValue("ui_r_picmip", 3);
			trap->Cvar_SetValue("ui_r_texturebits", 16);
			trap->Cvar_SetValue("ui_r_fastSky", 1);
			trap->Cvar_SetValue("ui_r_inGameVideo", 0);
			trap->Cvar_SetValue("ui_cg_shadows", 0);
			trap->Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_NEAREST");
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_mousePitch") == 0)
	{
		if (val == 0) trap->Cvar_SetValue("m_pitch", 0.022f);
		else trap->Cvar_SetValue("m_pitch", -0.022f);
	}
	else if (Q_stricmp(name, "ui_mousePitchVeh") == 0)
	{
		if (val == 0) trap->Cvar_SetValue("m_pitchVeh", 0.022f);
		else trap->Cvar_SetValue("m_pitchVeh", -0.022f);
	}
}

void _UI_DrawSides(float x, float y, float w, float h, float size)
{
	size *= uiInfo.uiDC.xscale;
	trap->R_DrawStretchPic(x, y, size, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap->R_DrawStretchPic(x + w - size, y, size, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}

void _UI_DrawTopBottom(float x, float y, float w, float h, float size)
{
	size *= uiInfo.uiDC.yscale;
	trap->R_DrawStretchPic(x, y, w, size, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap->R_DrawStretchPic(x, y + h - size, w, size, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}

/*
================
UI_DrawRect

Coordinates are 640*480 virtual values
=================
*/
void _UI_DrawRect(float x, float y, float width, float height, float size, const float* color)
{
	trap->R_SetColor(color);

	_UI_DrawTopBottom(x, y, width, height, size);
	// the sides only between the top and bottom lines: the corners were drawn twice, so see-through boxes had darker
	// corners (2026-11-16, fix from Jedi Knight Galaxies)
	_UI_DrawSides(x, y + size * uiInfo.uiDC.yscale, width, height - 2 * size * uiInfo.uiDC.yscale, size);

	trap->R_SetColor(NULL);
}

/*
=================
UI_Version
=================
*/
static void UI_Version(rectDef_t* rect, float scale, vec4_t color, int iFontIndex)
{
	const int width = uiInfo.uiDC.textWidth(JK_VERSION, scale, iFontIndex);

	uiInfo.uiDC.drawText(rect->x - width, rect->y, scale, color, JK_VERSION, 0, 0, 0, iFontIndex);
}
#endif

/*
=================
UI_DrawKeyBindStatus
=================
*/
static void UI_DrawKeyBindStatus(rectDef_t* rect, float scale, vec4_t color, int textStyle, int iFontIndex)
{
	if (Display_KeyBindPending())
	{
#ifdef SP_GAME
		Text_Paint(rect->x, rect->y, scale, color, SE_GetString("MENUS_WAITINGFORKEY"), 0, textStyle, iFontIndex);
	}
	else
	{
		//		Text_Paint(rect->x, rect->y, scale, color, ui.SP_GetStringTextString("MENUS_ENTERTOCHANGE"), 0, textStyle, iFontIndex);
	}
}

/*
=================
UI_DrawKeyBindStatus
=================
*/
static void UI_DrawGLInfo(const rectDef_t* rect, const float scale, vec4_t color, const int textStyle,
	const int iFontIndex)
{
	constexpr auto MAX_LINES = 64;
	char buff[4096]{};
	char* eptr = buff;
	const char* lines[MAX_LINES]{};
	int numLines = 0, i = 0;

	int y = rect->y;
	Text_Paint(rect->x, y, scale, color, va("GL_VENDOR: %s", uiInfo.uiDC.glconfig.vendor_string), rect->w, textStyle,
		iFontIndex);
	y += 15;
	Text_Paint(rect->x, y, scale, color,
		va("GL_VERSION: %s: %s", uiInfo.uiDC.glconfig.version_string, uiInfo.uiDC.glconfig.renderer_string),
		rect->w, textStyle, iFontIndex);
	y += 15;
	Text_Paint(rect->x, y, scale, color, "GL_PIXELFORMAT:", rect->w, textStyle, iFontIndex);
	y += 15;
	Text_Paint(rect->x, y, scale, color,
		va("Color(%d-bits) Z(%d-bits) stencil(%d-bits)", uiInfo.uiDC.glconfig.colorBits,
			uiInfo.uiDC.glconfig.depthBits, uiInfo.uiDC.glconfig.stencilBits), rect->w, textStyle, iFontIndex);
	y += 15;
	// build null terminated extension strings
	Q_strncpyz(buff, uiInfo.uiDC.glconfig.extensions_string, sizeof buff);
	int testy = y - 16;
	while (testy <= rect->y + rect->h && *eptr && numLines < MAX_LINES)
	{
		while (*eptr && *eptr == ' ')
			*eptr++ = '\0';

		// track start of valid string
		if (*eptr && *eptr != ' ')
		{
			lines[numLines++] = eptr;
			testy += 16;
		}

		while (*eptr && *eptr != ' ')
			eptr++;
	}

	numLines--;
	while (i < numLines)
	{
		Text_Paint(rect->x, y, scale, color, lines[i++], rect->w, textStyle, iFontIndex);
		y += 16;
	}
}

static void UI_DrawCrosshair(const rectDef_t* rect, float scale, vec4_t color)
{
	trap_R_SetColor(color);
	if (uiInfo.currentCrosshair < 0 || uiInfo.currentCrosshair >= NUM_CROSSHAIRS)
	{
		uiInfo.currentCrosshair = 0;
	}
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.uiDC.Assets.crosshairShader[uiInfo.currentCrosshair]);
	trap_R_SetColor(nullptr);
}

/*
=================
UI_OwnerDraw
=================
*/
static void UI_OwnerDraw(float x, float y, float w, float h, const float text_x, const float text_y,
	const int ownerDraw,
	int ownerDrawFlags, int align, float special, const float scale, vec4_t color,
	qhandle_t shader,
	const int textStyle, const int iFontIndex)
{
	rectDef_t rect{};

	rect.x = x + text_x;
	rect.y = y + text_y;
	rect.w = w;
	rect.h = h;

	if (UI_Pazaak_OwnerDraw(ownerDraw, x, y, w, h, shader))
	{
		return;
	}

	switch (ownerDraw)
	{
	case UI_EFFECTS:
		UI_DrawEffects(&rect, scale, color);
		break;
	case UI_VERSION:
		UI_Version(&rect, scale, color, iFontIndex);
		break;

	case UI_DATAPAD_MISSION:
		ui.Draw_DataPad(DP_HUD);
		ui.Draw_DataPad(DP_OBJECTIVES);
		break;

	case UI_DATAPAD_WEAPONS:
		ui.Draw_DataPad(DP_HUD);
		ui.Draw_DataPad(DP_WEAPONS);
		break;

	case UI_DATAPAD_INVENTORY:
		ui.Draw_DataPad(DP_HUD);
		ui.Draw_DataPad(DP_INVENTORY);
		break;

	case UI_DATAPAD_FORCEPOWERS:
		ui.Draw_DataPad(DP_HUD);
		ui.Draw_DataPad(DP_FORCEPOWERS);
		break;

	case UI_ALLMAPS_SELECTION: //saved game thumbnail

		int levelshot;
		levelshot = ui.
			R_RegisterShaderNoMip(va("levelshots/%s", s_savedata[s_savegame.currentLine].currentSaveFileMap));
#ifdef JK2_MODE
		if (screenShotBuf[0])
		{
			ui.DrawStretchRaw(x, y, w, h, SG_SCR_WIDTH, SG_SCR_HEIGHT, screenShotBuf, 0, qtrue);
		}
		else
#endif
			if (levelshot)
			{
				ui.R_DrawStretchPic(x, y, w, h, 0, 0, 1, 1, levelshot);
			}
			else
			{
				UI_DrawHandlePic(x, y, w, h, uis.menuBackShader);
			}

		ui.R_Font_DrawString(x, // int ox
			y + h, // int oy
			s_savedata[s_savegame.currentLine].currentSaveFileMap, // const char *text
			color, // paletteRGBA_c c
			iFontIndex, // const int iFontHandle
			w, //-1,		// iMaxPixelWidth (-1 = none)
			scale // const float scale = 1.0f
		);
		break;
	case UI_PREVIEWCINEMATIC:
		// FIXME BOB - make this work?
		//			UI_DrawPreviewCinematic(&rect, scale, color);
		break;
	case UI_CROSSHAIR:
		UI_DrawCrosshair(&rect, scale, color);
		break;
	case UI_GLINFO:
		UI_DrawGLInfo(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_KEYBINDSTATUS:
		UI_DrawKeyBindStatus(&rect, scale, color, textStyle, iFontIndex);
		break;
	default:
		break;
	}
}

/*
=================
UI_OwnerDrawVisible
=================
*/
static qboolean UI_OwnerDrawVisible(int flags)
{
	constexpr qboolean vis = qtrue;

	while (flags)
	{
		/*		if (flags & UI_SHOW_DEMOAVAILABLE)
				{
					if (!uiInfo.demoAvailable)
					{
						vis = qfalse;
					}
					flags &= ~UI_SHOW_DEMOAVAILABLE;
				}
				else
		*/
		{
			flags = 0;
		}
	}
	return vis;
}

/*
=================
Text_Width
=================
*/
int Text_Width(const char* text, const float scale, int iFontIndex)
{
	// temp code until Bob retro-fits all menus to have font specifiers...
	//
	if (iFontIndex == 0)
	{
		iFontIndex = uiInfo.uiDC.Assets.qhMediumFont;
	}
	return ui.R_Font_StrLenPixels(text, iFontIndex, scale);
}

/*
=================
UI_OwnerDrawWidth
=================
*/
int UI_OwnerDrawWidth(const int ownerDraw, const float scale)
{
	//	int i, h, value;
	//	const char *text;
	const char* s = nullptr;

	switch (ownerDraw)
	{
	case UI_KEYBINDSTATUS:
		if (Display_KeyBindPending())
		{
			s = SE_GetString("MENUS_WAITINGFORKEY");
		}
		else
		{
			//			s = ui.SP_GetStringTextString("MENUS_ENTERTOCHANGE");
		}
		break;

		// FIXME BOB
		//	case UI_SERVERREFRESHDATE:
		//		s = UI_Cvar_VariableString(va("ui_lastServerRefresh_%i", ui_netSource.integer));
		//		break;
	default:
		break;
	}

	if (s)
	{
		return Text_Width(s, scale, 0);
	}
	return 0;
}

/*
=================
Text_Height
=================
*/
int Text_Height(const char* text, const float scale, int iFontIndex)
{
	// temp until Bob retro-fits all menu files with font specifiers...
	//
	if (iFontIndex == 0)
	{
		iFontIndex = uiInfo.uiDC.Assets.qhMediumFont;
	}
	return ui.R_Font_HeightPixels(iFontIndex, scale);
}

/*
=================
UI_MouseEvent
=================
*/
//JLFMOUSE  CALLED EACH FRAME IN UI
void _UI_MouseEvent(const int dx, const int dy)
{
	// update mouse screen position
	uiInfo.uiDC.cursorx += dx;
	if (uiInfo.uiDC.cursorx < 0)
	{
		uiInfo.uiDC.cursorx = 0;
	}
	else if (uiInfo.uiDC.cursorx > SCREEN_WIDTH)
	{
		uiInfo.uiDC.cursorx = SCREEN_WIDTH;
	}

	uiInfo.uiDC.cursory += dy;
	if (uiInfo.uiDC.cursory < 0)
	{
		uiInfo.uiDC.cursory = 0;
	}
	else if (uiInfo.uiDC.cursory > SCREEN_HEIGHT)
	{
		uiInfo.uiDC.cursory = SCREEN_HEIGHT;
	}
#else
		Text_Paint(rect->x, rect->y, scale, color, UI_GetStringEdString("MP_INGAME", "WAITING_FOR_NEW_KEY"), 0, 0,
			textStyle, iFontIndex);
	}
	else
	{
		//		Text_Paint(rect->x, rect->y, scale, color, "Press ENTER or CLICK to change, Press BACKSPACE to clear", 0, 0, textStyle,i_menu_font);
	}
}

static void UI_DrawGLInfo(rectDef_t* rect, float scale, vec4_t color, int textStyle, int iFontIndex)
{
	char buff[4096] = { 0 };
	int i = 0;

	Text_Paint(rect->x + 2, rect->y, scale, color, va("GL_VENDOR: %s", uiInfo.uiDC.glconfig.vendor_string), 0, rect->w,
		textStyle, iFontIndex);
	Text_Paint(rect->x + 2, rect->y + 15, scale, color,
		va("GL_VERSION: %s: %s", uiInfo.uiDC.glconfig.version_string, uiInfo.uiDC.glconfig.renderer_string), 0,
		rect->w, textStyle, iFontIndex);
	Text_Paint(rect->x + 2, rect->y + 30, scale, color,
		va("GL_PIXELFORMAT: color(%d-bits) Z(%d-bits) stencil(%d-bits)", uiInfo.uiDC.glconfig.colorBits,
			uiInfo.uiDC.glconfig.depthBits, uiInfo.uiDC.glconfig.stencilBits), 0, rect->w, textStyle, iFontIndex);

	// build null terminated extension strings
	Q_strncpyz(buff, uiInfo.uiDC.glconfig.extensions_string, sizeof buff);
	int y = rect->y + 45;

	const char* extensionName = strtok(buff, " ");
	while (y < rect->y + rect->h && extensionName != NULL)
	{
		if (i % 2 == 0)
		{
			Text_Paint(rect->x + 2, y, scale, color, extensionName, 0, rect->w / 2, textStyle, iFontIndex);
		}
		else
		{
			Text_Paint(rect->x + rect->w / 2, y, scale, color, extensionName, 0, rect->w / 2, textStyle, iFontIndex);
			y += 11;
		}

		extensionName = strtok(NULL, " ");
		i++;
	}
}

static void UI_DrawCrosshair(rectDef_t* rect, float scale, vec4_t color)
{
	trap->R_SetColor(color);
	if (uiInfo.currentCrosshair < 0 || uiInfo.currentCrosshair >= NUM_CROSSHAIRS)
	{
		uiInfo.currentCrosshair = 0;
	}

	const float size = Q_min(rect->w, rect->h);
	UI_DrawHandlePic(rect->x, rect->y, size, size, uiInfo.uiDC.Assets.crosshairShader[uiInfo.currentCrosshair]);
	trap->R_SetColor(NULL);
}

int Text_Width(const char* text, float scale, int i_menu_font)
{
	const int iFontIndex = MenuFontToHandle(i_menu_font);

	return trap->R_Font_StrLenPixels(text, iFontIndex, scale);
}

int Text_Height(const char* text, float scale, int i_menu_font)
{
	const int iFontIndex = MenuFontToHandle(i_menu_font);

	return trap->R_Font_HeightPixels(iFontIndex, scale);
}

/*
=================
UI_MouseEvent
=================
*/
static void UI_MouseEvent(int dx, int dy)
{
	// update mouse screen position
	uiInfo.uiDC.cursorx += dx;
	if (uiInfo.uiDC.cursorx < 0)
		uiInfo.uiDC.cursorx = 0;
	else if (uiInfo.uiDC.cursorx > SCREEN_WIDTH)
		uiInfo.uiDC.cursorx = SCREEN_WIDTH;

	uiInfo.uiDC.cursory += dy;
	if (uiInfo.uiDC.cursory < 0)
		uiInfo.uiDC.cursory = 0;
	else if (uiInfo.uiDC.cursory > SCREEN_HEIGHT)
		uiInfo.uiDC.cursory = SCREEN_HEIGHT;
#endif

	if (Menu_Count() > 0)
	{
		//menuDef_t *menu = Menu_GetFocused();
		//Menu_HandleMouseMove(menu, uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory);
		Display_MouseMove(NULL, uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory);
	}
}

#ifndef SP_GAME
// Missions (DH 2026-11-03): the host game menu's Continue JA / JO buttons (createserver.menu) test one cvar each:
// ui_missionContinueJA / JO = 0 hidden (the game type is not Missions), 1 shown greyed out (Missions, no save yet),
// 2 shown and usable (Missions and missions/<campaign>.sav exists: ui_missionSaveJA / JO, uiScript missionSaves).
// Set every frame the value changes, so it follows the game type selector.
static void UI_MissionContinueCvars(void)
{
	static const char* campaigns[2][2] = { { "ui_missionSaveJA", "ui_missionContinueJA" },{ "ui_missionSaveJO", "ui_missionContinueJO" } };
	static int last[2] = { -1, -1 };
	const qboolean missions = ui_netGametype.integer >= 0 && ui_netGametype.integer < uiInfo.numGameTypes
		&& uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SINGLE_PLAYER ? qtrue : qfalse;

	for (int c = 0; c < 2; c++)
	{
		const int value = !missions ? 0 : trap->Cvar_VariableValue(campaigns[c][0]) ? 2 : 1;
		if (value != last[c])
		{
			last[c] = value;
			trap->Cvar_Set(campaigns[c][1], va("%i", value));
		}
	}
}
#define	UI_FPS_FRAMES	4

static void UI_Refresh(int realtime)
{
	static int index;
	static int previousTimes[UI_FPS_FRAMES];

	trap->G2API_SetTime(realtime, 0);
	trap->G2API_SetTime(realtime, 1);
	//ghoul2 timer must be explicitly updated during ui rendering.

	UI_MissionContinueCvars(); // (Missions: the Continue buttons)

	// the first frame after the UI starts (also after vid_restart) has no previous time: realTime is still 0 and the
	// difference would be the whole session time, which drove the menu fades far out of range (Fade); clamp the rest
	uiInfo.uiDC.frameTime = uiInfo.uiDC.realTime ? realtime - uiInfo.uiDC.realTime : 0;
	if (uiInfo.uiDC.frameTime < 0)
		uiInfo.uiDC.frameTime = 0;
	else if (uiInfo.uiDC.frameTime > 1000)
		uiInfo.uiDC.frameTime = 1000;
	uiInfo.uiDC.realTime = realtime;

	previousTimes[index % UI_FPS_FRAMES] = uiInfo.uiDC.frameTime;
	index++;
	if (index > UI_FPS_FRAMES)
	{
		// average multiple frames together to smooth changes out a bit
		int total = 0;
		for (int i = 0; i < UI_FPS_FRAMES; i++)
		{
			total += previousTimes[i];
		}
		if (!total)
		{
			total = 1;
		}
		const float fTotal = (float)total;
		uiInfo.uiDC.FPS = (1000.0f * (float)UI_FPS_FRAMES) / fTotal;
	}

	UI_UpdateCvars();

	if (Menu_Count() > 0)
	{
		// paint all the menus
		Menu_PaintAll();
		// refresh server browser list
		UI_DoServerRefresh();
		// refresh server status
		UI_BuildServerStatus(qfalse);
		// refresh find player list
		UI_BuildFindPlayerList(qfalse);
	}
	// draw cursor
	UI_SetColor(NULL);
	if (Menu_Count() > 0 && trap->Key_GetCatcher() & KEYCATCH_UI)
	{
		UI_DrawHandlePic((float)uiInfo.uiDC.cursorx, (float)uiInfo.uiDC.cursory, 40.0f, 40.0f,
			uiInfo.uiDC.Assets.cursor);
		//UI_DrawHandlePic( uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor);
	}

	if (ui_rankChange.integer)
	{
		FPMessageTime = realtime + 3000;

		if (!parsedFPMessage[0] /*&& uiMaxRank > ui_rankChange.integer*/)
		{
			const char* printMessage = UI_GetStringEdString("MP_INGAME", "SET_NEW_RANK");

			int i = 0;
			int p = 0;
			int linecount = 0;

			while (printMessage[i] && p < 1024)
			{
				parsedFPMessage[p] = printMessage[i];
				p++;
				i++;
				linecount++;

				if (linecount > 64 && printMessage[i] == ' ')
				{
					parsedFPMessage[p] = '\n';
					p++;
					linecount = 0;
				}
			}
			parsedFPMessage[p] = '\0';
		}

		uiMaxRank = ui_rankChange.integer;
		uiForceRank = uiMaxRank;

		//Use BG_LegalizedForcePowers and transfer the result into the UI force settings
		UI_ReadLegalForce();

		if (ui_freeSaber.integer && uiForcePowersRank[FP_SABER_OFFENSE] < 1)
		{
			uiForcePowersRank[FP_SABER_OFFENSE] = 1;
		}
		if (ui_freeSaber.integer && uiForcePowersRank[FP_SABER_DEFENSE] < 1)
		{
			uiForcePowersRank[FP_SABER_DEFENSE] = 1;
		}
		trap->Cvar_Set("ui_rankChange", "0");

		//remember to update the force power count after changing the max rank
		UpdateForceUsed();
	}

	if (ui_freeSaber.integer)
	{
		bgForcePowerCost[FP_SABER_OFFENSE][FORCE_LEVEL_1] = 0;
		bgForcePowerCost[FP_SABER_DEFENSE][FORCE_LEVEL_1] = 0;
	}
	else
	{
		bgForcePowerCost[FP_SABER_OFFENSE][FORCE_LEVEL_1] = 1;
		bgForcePowerCost[FP_SABER_DEFENSE][FORCE_LEVEL_1] = 1;
	}
}
#endif

/*
=================
UI_KeyEvent
=================
*/
// A game controller works the menus like a mouse and keyboard: a stick moves the pointer (IN_GamepadMenuPointer),
// A clicks, X is the right mouse button, B and Start go back (Escape), Y is Enter, the D-pad is the arrow keys
// and the shoulder buttons scroll like the mouse wheel.
// Not while the controls menu waits for a key to bind: it needs the real button.
static int UI_GamepadMenuKey(const int key)
{
	if (Display_KeyBindPending())
	{
		return key;
	}

	switch (key)
	{
	case A_PAD0_A: return A_MOUSE1;
	case A_PAD0_X: return A_MOUSE2;
	case A_PAD0_B:
	case A_PAD0_START: return A_ESCAPE;
	case A_PAD0_Y: return A_ENTER;
	case A_PAD0_DPAD_UP: return A_CURSOR_UP;
	case A_PAD0_DPAD_DOWN: return A_CURSOR_DOWN;
	case A_PAD0_DPAD_LEFT: return A_CURSOR_LEFT;
	case A_PAD0_DPAD_RIGHT: return A_CURSOR_RIGHT;
	case A_PAD0_LEFTSHOULDER: return A_MWHEELUP;
	case A_PAD0_RIGHTSHOULDER: return A_MWHEELDOWN;
	default: return key;
	}
}

#ifdef SP_GAME
void _UI_KeyEvent(const int pressed_key, const qboolean down)
{
	const int key = UI_GamepadMenuKey(pressed_key);

	if (down && UI_Pazaak_ChallengeKey(key))
	{
#else
static void UI_KeyEvent(int key, qboolean down)
{
	if (UI_DatapadKey(key, down))
	{
#endif
		return; // the pazaak challenge question: escape / N = no, Y = yes
	}

#ifndef SP_GAME
	key = UI_GamepadMenuKey(key);
#endif

	if (key == A_ESCAPE && down && UI_Pazaak_Active())
	{
		UI_Pazaak_OnEsc(); // the Pazaak board asks to forfeit or quit instead of closing
		return;
	}

	if (Menu_Count() > 0)
	{
		menuDef_t* menu = Menu_GetFocused();
		if (menu)
		{
#ifdef SP_GAME
			if (key == A_ESCAPE && down && !Menus_AnyFullScreenVisible() && !(menu->window.flags & WINDOW_IGNORE_ESCAPE))
			{
#else
			if (key == A_ESCAPE && down && !Menus_AnyFullScreenVisible())
			{
#endif
				Menus_CloseAll();
			}
			else
			{
				Menu_HandleKey(menu, key, down);
			}
		}
		else
		{
#ifdef SP_GAME
			trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
			trap_Key_ClearStates();
			Cvar_Set("cl_paused", "0");
		}
	}
}

/*
=================
UI_Report
=================
*/
void UI_Report()
{
	String_Report();
}

/*
=================
UI_DataPadMenu
=================
*/
void UI_DataPadMenu()
{
	Menus_CloseByName("mainhud");

	const int newForcePower = static_cast<int>(trap_Cvar_VariableValue("cg_updatedDataPadForcePower1"));
	const int newObjective = static_cast<int>(trap_Cvar_VariableValue("cg_updatedDataPadObjective"));

	if (newForcePower)
	{
		Menus_ActivateByName("datapadForcePowersMenu");
	}
	else if (newObjective)
	{
		Menus_ActivateByName("datapadMissionMenu");
	}
	else
	{
		Menus_ActivateByName("datapadMissionMenu");
	}
	ui.Key_SetCatcher(KEYCATCH_UI);
}

/*
=================
UI_InGameMenu
=================
*/
void UI_InGameMenu(const char* menuID)
{
	if (com_outcast && com_outcast->integer == 1) // JKO: grab the game view (before the menu covers it) for the save game screenshot
	{
		ui.PrecacheScreenshot();
	}
	Menus_CloseByName("mainhud");

	if (menuID)
	{
		Menus_ActivateByName(menuID);
	}
	else
	{
		if (ui_com_outcast.integer == 0)
		{
			Menus_ActivateByName("ingameMainMenu"); //academy version
		}
		else if (ui_com_outcast.integer == 1)
		{
			Menus_ActivateByName("ingame_jkoMainMenu"); //outcast version
		}
		else if (ui_com_outcast.integer == 2)
		{
			Menus_ActivateByName("ingame_crMainMenu"); //mod version
		}
		else if (ui_com_outcast.integer == 3)
		{
			Menus_ActivateByName("ingame_yavMainMenu"); //yavIV version
		}
		else if (ui_com_outcast.integer == 4)
		{
			Menus_ActivateByName("ingame_dfMainMenu"); //darkforces version
		}
		else if (ui_com_outcast.integer == 5)
		{
			Menus_ActivateByName("ingame_ktMainMenu"); //kotor version
		}
		else if (ui_com_outcast.integer == 6)
		{
			Menus_ActivateByName("ingame_suvMainMenu"); //survival version
		}
		else if (ui_com_outcast.integer == 7)
		{
			Menus_ActivateByName("ingame_ninaMainMenu"); //nina version
		}
		else if (ui_com_outcast.integer == 8)
		{
			Menus_ActivateByName("ingame_vengMainMenu"); //veng version
		}
		else
		{
			Menus_ActivateByName("ingameMainMenu");
		}
	}
	ui.Key_SetCatcher(KEYCATCH_UI);
}

qboolean _UI_IsFullscreen()
{
	return Menus_AnyFullScreenVisible();
}

/*
=======================================================================

MAIN MENU

=======================================================================
*/

/*
===============
UI_MainMenu

The main menu only comes up when not in a game,
so make sure that the attract loop server is down
and that local cinematics are killed
===============
*/
void UI_MainMenu()
{
	char buf[1024];
	ui.Cvar_Set("sv_killserver", "1"); // let the demo server know it should shut down

	ui.Key_SetCatcher(KEYCATCH_UI);

	const menuDef_t* m = Menus_ActivateByName("mainMenu");
	if (!m)
	{
		//wha? try again
		UI_LoadMenus("ui/menus.txt", qfalse);
	}
	ui.Cvar_VariableStringBuffer("com_errorMessage", buf, sizeof buf);
	if (strlen(buf))
	{
		Menus_ActivateByName("error_popmenu");
	}
}

/*
===============
UI_JkoToJkaMenu

The end of Jedi Outcast goes straight on to Jedi Academy (2026-10-31, DH): yavin_final's last cinematic
(scriptsjk2/cinematics/cinematic37) sets the cvar sje_jkoToJka 1 before the closing credits. When the credits end the
game disconnects and asks for the main menu; instead the Academy new game starts at the character menu, then the saber
menu, whose start button runs "map yavin1" (uiScript startgame). Does what the main menu's Academy button and the new
game menu's difficulty buttons do (ui/mainjka.menu, ui/newgame.menu); the difficulty stays the Outcast game's one.
===============
*/
qboolean UI_JkoToJkaMenu()
{
	if (!Cvar_VariableIntegerValue("sje_jkoToJka"))
	{
		return qfalse;
	}
	Cvar_Set("sje_jkoToJka", "0");
	ui.Cvar_Set("sv_killserver", "1"); // as UI_MainMenu
	ui.Key_SetCatcher(KEYCATCH_UI);

	// switch the campaign to Academy (the map name sets it again when yavin1 loads)
	Cvar_Set("com_outcast", "0");
	ui.Cmd_ExecuteText(EXEC_APPEND, "reload_strings\n");
	ui.Cmd_ExecuteText(EXEC_APPEND, "music music/vjun3/vjun3_explore\n");

	// the character list was built for Outcast (PlayerChoicejko.txt): build the Academy one (PlayerChoice.txt)
	UI_FreeAllSpecies();
	UI_BuildPlayerModel_List(qfalse);

	// the new game defaults (ui/newgame.menu difficulty buttons)
	ui.Cmd_ExecuteText(EXEC_APPEND, "exec playerTeam player\n");
	Cvar_Set("g_char_model", "jedi_hm");
	Cvar_Set("g_char_skin_head", "head_b1");
	Cvar_Set("g_char_skin_torso", "torso_b1");
	Cvar_Set("g_char_skin_legs", "lower_b1");
	Cvar_Set("g_saber", "Kyle");
	Cvar_Set("g_saber2", "none");
	Cvar_Set("g_saber_color", "blue");
	ui.Cmd_ExecuteText(EXEC_APPEND, "exec ext_data/class/resetclass.cfg\n");
	UI_ClearWeapons();

	Menus_CloseAll();
	if (!Menus_ActivateByName("characterMenu"))
	{
		UI_LoadMenus("ui/menus.txt", qfalse);
		if (!Menus_ActivateByName("characterMenu"))
		{
			Menus_ActivateByName("mainMenu"); // no Academy character menu: the normal main menu
		}
	}
	return qtrue;
}

void UI_MainplusjkaMenu()
{
	char buf[1024];
	ui.Cvar_Set("sv_killserver", "1"); // let the demo server know it should shut down

	ui.Key_SetCatcher(KEYCATCH_UI);

	const menuDef_t* m = Menus_ActivateByName("mainplusjkaMenu");
	if (!m)
	{
		//wha? try again
		UI_LoadMenus("ui/menus.txt", qfalse);
	}
	ui.Cvar_VariableStringBuffer("com_errorMessage", buf, sizeof buf);
	if (strlen(buf))
	{
		Menus_ActivateByName("error_popmenu");
	}
}

void UI_MainplusbothMenu()
{
	char buf[1024];
	ui.Cvar_Set("sv_killserver", "1"); // let the demo server know it should shut down

	ui.Key_SetCatcher(KEYCATCH_UI);

	const menuDef_t* m = Menus_ActivateByName("mainplusbothMenu");
	if (!m)
	{
		//wha? try again
		UI_LoadMenus("ui/menus.txt", qfalse);
	}
	ui.Cvar_VariableStringBuffer("com_errorMessage", buf, sizeof buf);
	if (strlen(buf))
	{
		Menus_ActivateByName("error_popmenu");
	}
}

void UI_MainplusjkoMenu()
{
	char buf[1024];
	ui.Cvar_Set("sv_killserver", "1"); // let the demo server know it should shut down

	ui.Key_SetCatcher(KEYCATCH_UI);

	const menuDef_t* m = Menus_ActivateByName("mainplusjkoMenu");
	if (!m)
	{
		//wha? try again
		UI_LoadMenus("ui/menus.txt", qfalse);
	}
	ui.Cvar_VariableStringBuffer("com_errorMessage", buf, sizeof buf);
	if (strlen(buf))
	{
		Menus_ActivateByName("error_popmenu");
	}
}

int SCREENSHOT_TOTAL = -1;
int SCREENSHOT_CHOICE = 0;
int SCREENSHOT_NEXT_UPDATE_TIME = 0;
#else
			trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
			trap->Key_ClearStates();
			trap->Cvar_Set("cl_paused", "0");
		}
	}
}

void UI_Report(void)
{
	String_Report();
}
#endif

static char* UI_GetCurrentLevelshot(void)
{
#ifdef SP_GAME
	const int time = Sys_Milliseconds(); //cg.time
#else
	const int time = trap->Milliseconds();
#endif

	if (SCREENSHOT_NEXT_UPDATE_TIME < time)
	{
		if (SCREENSHOT_TOTAL < 0)
		{
			// Count and register them...
			SCREENSHOT_TOTAL = 0;

#ifdef SP_GAME
			while (true)
			{
#else
			while (1)
			{
#endif
				char screenShot[128] = { 0 };

				strcpy(screenShot, va("menu/art/unknownmap%i", SCREENSHOT_TOTAL));

#ifdef SP_GAME
				if (!ui.R_RegisterShaderNoMip(screenShot))
				{
#else
				if (!trap->R_RegisterShaderNoMip(screenShot))
				{
#endif
					// Found the last one...
					break;
				}
				SCREENSHOT_TOTAL++;
			}
			SCREENSHOT_TOTAL--;
		}
		SCREENSHOT_NEXT_UPDATE_TIME = time + 2500;
		SCREENSHOT_CHOICE++;

#ifdef SP_GAME
		if (SCREENSHOT_CHOICE > SCREENSHOT_TOTAL)
		{
			SCREENSHOT_CHOICE = 0;
		}
#else
		if (SCREENSHOT_CHOICE > SCREENSHOT_TOTAL) SCREENSHOT_CHOICE = 0;
#endif
	}

	return va("menu/art/unknownmap%i", SCREENSHOT_CHOICE);
}

#ifdef SP_GAME
/*
=================
Menu_Cache
=================
*/
void Menu_Cache(void)
{
	uis.cursor = ui.R_RegisterShaderNoMip("menu/new/crosshairb");
	// Common menu graphics
	uis.whiteShader = ui.R_RegisterShader("white");

	if (ui_com_outcast.integer == 3)
	{
		uis.menuBackShader = ui.R_RegisterShaderNoMip("menu/art/unknownmap_yav");
	}
	else if (ui_com_outcast.integer == 4)
	{
		uis.menuBackShader = ui.R_RegisterShaderNoMip("menu/art/unknownmap_df");
	}
	else if (ui_com_outcast.integer == 5)
	{
		uis.menuBackShader = ui.R_RegisterShaderNoMip("menu/art/unknownmap_kotor");
	}
	else if (ui_com_outcast.integer == 6)
	{
		uis.menuBackShader = ui.R_RegisterShaderNoMip("menu/art/unknownmap_sv");
	}
	else if (ui_com_outcast.integer == 7)
	{
		uis.menuBackShader = ui.R_RegisterShaderNoMip("menu/art/unknownmap_nina");
	}
	else if (ui_com_outcast.integer == 8)
	{
		uis.menuBackShader = ui.R_RegisterShaderNoMip("menu/art/unknownmap_veng");
	}
	else
	{
		uis.menuBackShader = ui.R_RegisterShaderNoMip(UI_GetCurrentLevelshot());
	}
}

/*
=================
UI_UpdateVideoSetup

Copies the temporary user interface version of the video cvars into
their real counterparts.  This is to create a interface which allows
you to discard your changes if you did something you didnt want
=================
*/
void UI_UpdateVideoSetup()
{
	Cvar_Set("r_mode", Cvar_VariableString("ui_r_mode"));
	Cvar_Set("r_fullscreen", Cvar_VariableString("ui_r_fullscreen"));
	Cvar_Set("r_colorbits", Cvar_VariableString("ui_r_colorbits"));
	Cvar_Set("r_lodbias", Cvar_VariableString("ui_r_lodbias"));
	Cvar_Set("r_picmip", Cvar_VariableString("ui_r_picmip"));
	Cvar_Set("r_texturebits", Cvar_VariableString("ui_r_texturebits"));
	Cvar_Set("r_texturemode", Cvar_VariableString("ui_r_texturemode"));
	Cvar_Set("r_detailtextures", Cvar_VariableString("ui_r_detailtextures"));
	Cvar_Set("r_ext_compress_textures", Cvar_VariableString("ui_r_ext_compress_textures"));
	Cvar_Set("r_depthbits", Cvar_VariableString("ui_r_depthbits"));
	Cvar_Set("r_subdivisions", Cvar_VariableString("ui_r_subdivisions"));
	Cvar_Set("r_fastSky", Cvar_VariableString("ui_r_fastSky"));
	Cvar_Set("r_inGameVideo", Cvar_VariableString("ui_r_inGameVideo"));
	Cvar_Set("r_allowExtensions", Cvar_VariableString("ui_r_allowExtensions"));
	Cvar_Set("cg_shadows", Cvar_VariableString("ui_cg_shadows"));
	Cvar_Set("ui_r_modified", "0");

	Cbuf_ExecuteText(EXEC_APPEND, "vid_restart;");
}

/*
=================
UI_GetVideoSetup

Retrieves the current actual video settings into the temporary user
interface versions of the cvars.
=================
*/
void UI_GetVideoSetup()
{
	Cvar_Register(nullptr, "ui_r_glCustom", "4", CVAR_ARCHIVE);

	// Make sure the cvars are registered as read only.
	Cvar_Register(nullptr, "ui_r_mode", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_fullscreen", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_colorbits", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_lodbias", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_picmip", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_texturebits", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_texturemode", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_detailtextures", "1", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_ext_compress_textures", "1", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_depthbits", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_subdivisions", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_fastSky", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_inGameVideo", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_allowExtensions", "1", CVAR_ROM);
	Cvar_Register(nullptr, "ui_cg_shadows", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_modified", "0", CVAR_ROM);

	// Copy over the real video cvars into their temporary counterparts
	Cvar_Set("ui_r_mode", Cvar_VariableString("r_mode"));
	Cvar_Set("ui_r_colorbits", Cvar_VariableString("r_colorbits"));
	Cvar_Set("ui_r_fullscreen", Cvar_VariableString("r_fullscreen"));
	Cvar_Set("ui_r_lodbias", Cvar_VariableString("r_lodbias"));
	Cvar_Set("ui_r_picmip", Cvar_VariableString("r_picmip"));
	Cvar_Set("ui_r_texturebits", Cvar_VariableString("r_texturebits"));
	Cvar_Set("ui_r_texturemode", Cvar_VariableString("r_texturemode"));
	Cvar_Set("ui_r_detailtextures", Cvar_VariableString("r_detailtextures"));
	Cvar_Set("ui_r_ext_compress_textures", Cvar_VariableString("r_ext_compress_textures"));
	Cvar_Set("ui_r_depthbits", Cvar_VariableString("r_depthbits"));
	Cvar_Set("ui_r_subdivisions", Cvar_VariableString("r_subdivisions"));
	Cvar_Set("ui_r_fastSky", Cvar_VariableString("r_fastSky"));
	Cvar_Set("ui_r_inGameVideo", Cvar_VariableString("r_inGameVideo"));
	Cvar_Set("ui_r_allowExtensions", Cvar_VariableString("r_allowExtensions"));
	Cvar_Set("ui_cg_shadows", Cvar_VariableString("cg_shadows"));
	Cvar_Set("ui_r_modified", "0");
}

static void UI_SetSexandSoundForModel(const char* char_model)
{
	int f = 0;
	char sound_path[MAX_QPATH]{};
	qboolean isFemale = qfalse;

	int i = ui.FS_FOpenFile(va("models/players/%s/sounds.cfg", char_model), &f, FS_READ);
	if (!f)
	{
		//no?  oh bother.
		Cvar_Reset("snd");
		Cvar_Reset("sex");
		return;
	}

	sound_path[0] = 0;

	ui.FS_Read(&sound_path, i, f);

	while (i >= 0 && sound_path[i] != '\n')
	{
		if (sound_path[i] == 'f')
		{
			isFemale = qtrue;
			sound_path[i] = 0;
		}

		i--;
	}

	i = 0;

	while (sound_path[i] && sound_path[i] != '\r' && sound_path[i] != '\n')
	{
		i++;
	}
	sound_path[i] = 0;

	ui.FS_FCloseFile(f);

	Cvar_Set("snd", sound_path);
	if (isFemale)
	{
		Cvar_Set("sex", "f");
	}
	else
	{
		Cvar_Set("sex", "m");
	}
}

static void UI_UpdateCharacterCvars()
{
	const char* char_model = Cvar_VariableString("ui_char_model");
	UI_SetSexandSoundForModel(char_model);
	Cvar_Set("g_char_model", char_model);
	Cvar_Set("g_char_skin_head", Cvar_VariableString("ui_char_skin_head"));
	Cvar_Set("g_char_skin_torso", Cvar_VariableString("ui_char_skin_torso"));
	Cvar_Set("g_char_skin_legs", Cvar_VariableString("ui_char_skin_legs"));
	Cvar_Set("g_char_color_red", Cvar_VariableString("ui_char_color_red"));
	Cvar_Set("g_char_color_green", Cvar_VariableString("ui_char_color_green"));
	Cvar_Set("g_char_color_blue", Cvar_VariableString("ui_char_color_blue"));

	Cvar_Set("g_char_head_model", Cvar_VariableString("ui_char_head_model"));
	Cvar_Set("g_char_head_skin", Cvar_VariableString("ui_char_head_skin"));

	Cvar_Set("g_char_color_2_red", Cvar_VariableString("ui_char_color_2_red"));
	Cvar_Set("g_char_color_2_green", Cvar_VariableString("ui_char_color_2_green"));
	Cvar_Set("g_char_color_2_blue", Cvar_VariableString("ui_char_color_2_blue"));
}

static void UI_GetCharacterCvars()
{
	Cvar_Set("ui_char_skin_head", Cvar_VariableString("g_char_skin_head"));
	Cvar_Set("ui_char_skin_torso", Cvar_VariableString("g_char_skin_torso"));
	Cvar_Set("ui_char_skin_legs", Cvar_VariableString("g_char_skin_legs"));
	Cvar_Set("ui_char_color_red", Cvar_VariableString("g_char_color_red"));
	Cvar_Set("ui_char_color_green", Cvar_VariableString("g_char_color_green"));
	Cvar_Set("ui_char_color_blue", Cvar_VariableString("g_char_color_blue"));

	Cvar_Set("ui_char_head_model", Cvar_VariableString("g_char_head_model"));
	Cvar_Set("ui_char_head_skin", Cvar_VariableString("g_char_head_skin"));

	Cvar_Set("ui_char_color_2_red", Cvar_VariableString("g_char_color_2_red"));
	Cvar_Set("ui_char_color_2_green", Cvar_VariableString("g_char_color_2_green"));
	Cvar_Set("ui_char_color_2_blue", Cvar_VariableString("g_char_color_2_blue"));

	const char* model = Cvar_VariableString("g_char_model");
	Cvar_Set("ui_char_model", model);

	for (int i = 0; i < uiInfo.playerSpeciesCount; i++)
	{
		if (!Q_stricmp(model, uiInfo.playerSpecies[i].Name))
		{
			uiInfo.playerSpeciesIndex = i;
		}
	}
}

extern saber_colors_t TranslateSaberColor(const char* name);

static void UI_UpdateSaberCvars()
{
	Cvar_Set("g_saber_type", Cvar_VariableString("ui_saber_type"));
	Cvar_Set("g_saber", Cvar_VariableString("ui_saber"));
	Cvar_Set("g_saber2", Cvar_VariableString("ui_saber2"));
	Cvar_Set("g_saber_color", Cvar_VariableString("ui_saber_color"));
	Cvar_Set("g_saber2_color", Cvar_VariableString("ui_saber2_color"));
	for (int part = 1; part <= MAX_CUSTOM_SABER_PARTS; part++)
	{// the saber builder's part skins
		char from[32], to[32];
		Com_sprintf(from, sizeof from, "ui_saber_skin%d", part);
		Com_sprintf(to, sizeof to, "g_saber_skin%d", part);
		Cvar_Set(to, Cvar_VariableString(from));
		Com_sprintf(from, sizeof from, "ui_saber2_skin%d", part);
		Com_sprintf(to, sizeof to, "g_saber2_skin%d", part);
		Cvar_Set(to, Cvar_VariableString(from));
	}

	// SJE: only a colour the menu really set (an empty one, as in a fresh profile, came out as custom RGB black "x000000":
	// the first drawn saber was a white core without colour or glow)
	if (Cvar_VariableString("ui_saber_color")[0] && TranslateSaberColor(Cvar_VariableString("ui_saber_color")) >= SABER_RGB)
	{
		char rgb_color[8];
		Com_sprintf(rgb_color, 8, "x%02x%02x%02x", Cvar_VariableIntegerValue("ui_rgb_saber_red"),
			Cvar_VariableIntegerValue("ui_rgb_saber_green"),
			Cvar_VariableIntegerValue("ui_rgb_saber_blue"));
		Cvar_Set("g_saber_color", rgb_color);
	}

	if (Cvar_VariableString("ui_saber2_color")[0] && TranslateSaberColor(Cvar_VariableString("ui_saber2_color")) >= SABER_RGB)
	{
		char rgb_color[8];
		Com_sprintf(rgb_color, 8, "x%02x%02x%02x", Cvar_VariableIntegerValue("ui_rgb_saber2_red"),
			Cvar_VariableIntegerValue("ui_rgb_saber2_green"),
			Cvar_VariableIntegerValue("ui_rgb_saber2_blue"));
		Cvar_Set("g_saber2_color", rgb_color);
	}

	Cvar_Set("g_hilt_color_red", Cvar_VariableString("ui_hilt_color_red"));
	Cvar_Set("g_hilt_color_blue", Cvar_VariableString("ui_hilt_color_blue"));
	Cvar_Set("g_hilt_color_green", Cvar_VariableString("ui_hilt_color_green"));

	Cvar_Set("g_hilt2_color_red", Cvar_VariableString("ui_hilt2_color_red"));
	Cvar_Set("g_hilt2_color_blue", Cvar_VariableString("ui_hilt2_color_blue"));
	Cvar_Set("g_hilt2_color_green", Cvar_VariableString("ui_hilt2_color_green"));
}

static void UI_UpdateFightingStyleChoices()
{
	//
	if (!Q_stricmp("staff", Cvar_VariableString("ui_saber_type")))
	{
		Cvar_Set("ui_fightingstylesallowed", "0");
		Cvar_Set("ui_newfightingstyle", "4"); // SS_STAFF
	}
	else if (!Q_stricmp("dual", Cvar_VariableString("ui_saber_type")))
	{
		Cvar_Set("ui_fightingstylesallowed", "0");
		Cvar_Set("ui_newfightingstyle", "3"); // SS_DUAL
	}
	else
	{
		// Get player state
		const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

		if (cl && cl->gentity && cl->gentity->client)
		{
			const playerState_t* p_state = cl->gentity->client;

			// Knows Fast style?
			if (p_state->saberStylesKnown & 1 << SS_FAST)
			{
				// And Medium?
				if (p_state->saberStylesKnown & 1 << SS_MEDIUM)
				{
					Cvar_Set("ui_fightingstylesallowed", "6"); // Has FAST and MEDIUM, so can only choose STRONG
					Cvar_Set("ui_newfightingstyle", "2"); // STRONG
				}
				else
				{
					Cvar_Set("ui_fightingstylesallowed", "1"); // Has FAST, so can choose from MEDIUM and STRONG
					Cvar_Set("ui_newfightingstyle", "1"); // MEDIUM
				}
			}
			// Knows Medium style?
			else if (p_state->saberStylesKnown & 1 << SS_MEDIUM)
			{
				// And Strong?
				if (p_state->saberStylesKnown & 1 << SS_STRONG)
				{
					Cvar_Set("ui_fightingstylesallowed", "4"); // Has MEDIUM and STRONG, so can only choose FAST
					Cvar_Set("ui_newfightingstyle", "0"); // FAST
				}
				else
				{
					Cvar_Set("ui_fightingstylesallowed", "2"); // Has MEDIUM, so can choose from FAST and STRONG
					Cvar_Set("ui_newfightingstyle", "0"); // FAST
				}
			}
			// Knows Strong style?
			else if (p_state->saberStylesKnown & 1 << SS_STRONG)
			{
				// And Fast
				if (p_state->saberStylesKnown & 1 << SS_FAST)
				{
					Cvar_Set("ui_fightingstylesallowed", "5"); // Has STRONG and FAST, so can only take MEDIUM
					Cvar_Set("ui_newfightingstyle", "1"); // MEDIUM
				}
				else
				{
					Cvar_Set("ui_fightingstylesallowed", "3"); // Has STRONG, so can choose from FAST and MEDIUM
					Cvar_Set("ui_newfightingstyle", "1"); // MEDIUM
				}
			}
			else // They have nothing, which should not happen
			{
				Cvar_Set("ui_currentfightingstyle", "1"); // Default MEDIUM
				Cvar_Set("ui_newfightingstyle", "0"); // FAST??
				Cvar_Set("ui_fightingstylesallowed", "0"); // Default to no new styles allowed
			}

			// Determine current style
			if (p_state->saberAnimLevel == SS_FAST)
			{
				Cvar_Set("ui_currentfightingstyle", "0"); // FAST
			}
			else if (p_state->saberAnimLevel == SS_STRONG)
			{
				Cvar_Set("ui_currentfightingstyle", "2"); // STRONG
			}
			else
			{
				Cvar_Set("ui_currentfightingstyle", "1"); // default MEDIUM
			}
		}
		else // No client so this must be first time
		{
			Cvar_Set("ui_currentfightingstyle", "1"); // Default to MEDIUM
			Cvar_Set("ui_fightingstylesallowed", "0"); // Default to no new styles allowed
			Cvar_Set("ui_newfightingstyle", "1"); // MEDIUM
		}
	}
}

constexpr auto MAX_POWER_ENUMS = 28;

using powerEnum_t = struct
{
	const char* title;
	short powerEnum;
};

static powerEnum_t powerEnums[MAX_POWER_ENUMS] =
{
#ifndef JK2_MODE
	{ "absorb", FP_ABSORB },
#endif // !JK2_MODE

	{ "heal", FP_HEAL },
	{ "mindtrick", FP_TELEPATHY },

#ifndef JK2_MODE
	{ "protect", FP_PROTECT },
#endif // !JK2_MODE

	// Core powers
	{ "jump", FP_LEVITATION },
	{ "pull", FP_PULL },
	{ "push", FP_PUSH },

#ifndef JK2_MODE
	{ "sense", FP_SEE },
#endif // !JK2_MODE

	{ "stasis", FP_STASIS },
	{ "speed", FP_SPEED },
	{ "sabdef", FP_SABER_DEFENSE },
	{ "saboff", FP_SABER_OFFENSE },
	{ "sabthrow", FP_SABERTHROW },

	// Dark powers
#ifndef JK2_MODE
	{ "drain", FP_DRAIN },
#endif // !JK2_MODE

	{ "grip", FP_GRIP },
	{ "lightning", FP_LIGHTNING },

#ifndef JK2_MODE
	{ "rage", FP_RAGE },
	{ "destruction", FP_DESTRUCTION },

	{ "grasp", FP_GRASP },
	{ "repulse", FP_REPULSE },
	{ "strike", FP_LIGHTNING_STRIKE },
	{ "fear", FP_FEAR },
	{ "deadlysight", FP_DEADLYSIGHT },
	{ "blast", FP_BLAST },
	{ "insanity", FP_INSANITY },
	{ "blinding", FP_BLINDING },
	{ "darkstasis", FP_DARK_STASIS },
	{ "projection", FP_PROJECTION },
#endif // !JK2_MODE
};

// Find the index to the Force Power in powerEnum array
static qboolean UI_GetForcePowerIndex(const char* forceName, short* forcePowerI)
{
	// Find a match for the forceName passed in
	for (int i = 0; i < MAX_POWER_ENUMS; i++)
	{
		if (!Q_stricmp(forceName, powerEnums[i].title))
		{
			*forcePowerI = i;
			return qtrue;
		}
	}

	*forcePowerI = FP_UPDATED_NONE; // Didn't find it

	return qfalse;
}

// Set the fields for the allocation of force powers (Used by Force Power Allocation screen)
static void UI_InitAllocForcePowers(const char* forceName)
{
	short forcePowerI = 0;
	int forcelevel = 0;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (!UI_GetForcePowerIndex(forceName, &forcePowerI))
	{
		return;
	}

	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	// NOTE: this UIScript can be called outside the running game now, so handle that case
	// by getting info frim UIInfo instead of PlayerState
	if (cl)
	{
		const playerState_t* p_state = cl->gentity->client;
		forcelevel = p_state->forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}
	else
	{
		forcelevel = uiInfo.forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}

	char itemName[128];
	Com_sprintf(itemName, sizeof itemName, "%s_hexpic", powerEnums[forcePowerI].title);
	itemDef_t* item = Menu_FindItemByName(menu, itemName);

	if (item)
	{
		char itemGraphic[128];
		Com_sprintf(itemGraphic, sizeof itemGraphic, "gfx/menus/hex_pattern_%d", forcelevel >= 4 ? 3 : forcelevel);
		item->window.background = ui.R_RegisterShaderNoMip(itemGraphic);

		// If maxed out on power - don't allow update
		if (forcelevel >= 3)
		{
			Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[forcePowerI].title);
			item = Menu_FindItemByName(menu, itemName);
			if (item)
			{
				item->action = nullptr; //you are bad, no action for you!
				item->descText = nullptr; //no desc either!
			}
		}
	}

	// Set weapons button to inactive
	UI_ForcePowerWeaponsButton(qfalse);
}

// Flip flop between being able to see the text showing the Force Point has or hasn't been allocated (Used by Force Power Allocation screen)
static void UI_SetPowerTitleText(const qboolean showAllocated)
{
	itemDef_t* item = nullptr;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (showAllocated)
	{
		// Show the text saying the force point has been allocated
		item = Menu_FindItemByName(menu, "allocated_text");
		if (item)
		{
			item->window.flags |= WINDOW_VISIBLE;
		}

		// Hide text saying the force point needs to be allocated
		item = Menu_FindItemByName(menu, "allocate_text");
		if (item)
		{
			item->window.flags &= ~WINDOW_VISIBLE;
		}
	}
	else
	{
		// Hide the text saying the force point has been allocated
		item = Menu_FindItemByName(menu, "allocated_text");
		if (item)
		{
			item->window.flags &= ~WINDOW_VISIBLE;
		}

		// Show text saying the force point needs to be allocated
		item = Menu_FindItemByName(menu, "allocate_text");
		if (item)
		{
			item->window.flags |= WINDOW_VISIBLE;
		}
	}
}

static int UI_CountForcePowers(void)
{
	const client_t* cl = &svs.clients[0];

	if (cl && cl->gentity)
	{
		const playerState_t* ps = cl->gentity->client;

		return ps->forcePowerLevel[FP_HEAL] +
			ps->forcePowerLevel[FP_TELEPATHY] +
			ps->forcePowerLevel[FP_PROTECT] +
			ps->forcePowerLevel[FP_ABSORB] +
			ps->forcePowerLevel[FP_GRIP] +
			ps->forcePowerLevel[FP_LIGHTNING] +
			ps->forcePowerLevel[FP_RAGE] +
			ps->forcePowerLevel[FP_DRAIN];
	}
	else
	{
		return uiInfo.forcePowerLevel[FP_HEAL] +
			uiInfo.forcePowerLevel[FP_TELEPATHY] +
			uiInfo.forcePowerLevel[FP_PROTECT] +
			uiInfo.forcePowerLevel[FP_ABSORB] +
			uiInfo.forcePowerLevel[FP_GRIP] +
			uiInfo.forcePowerLevel[FP_LIGHTNING] +
			uiInfo.forcePowerLevel[FP_RAGE] +
			uiInfo.forcePowerLevel[FP_DRAIN];
	}
}

//. Find weapons button and make active/inactive  (Used by Force Power Allocation screen)
static void UI_ForcePowerWeaponsButton(qboolean activeFlag)
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// Cheats are on so lets always let us pass or total light and dark powers are at maximum level 3   ( 3 levels * ( 4ls + 4ds ) = 24 )
	if ((trap_Cvar_VariableValue("helpUsObi") != 0) || (UI_CountForcePowers() >= 24))
	{
		activeFlag = qtrue;
	}

	const auto item = Menu_FindItemByName(menu, "weaponbutton");
	if (item)
	{
		// Make it active
		if (activeFlag)
		{
			item->window.flags &= ~WINDOW_INACTIVE;
		}
		else
		{
			item->window.flags |= WINDOW_INACTIVE;
		}
	}
}

void UI_SetItemColor(itemDef_t* item, const char* itemname, const char* name, vec4_t color);

static void UI_SetHexPicLevel(const menuDef_t* menu, const int forcePowerI, const int powerLevel,
	const qboolean goldFlag)
{
	char itemName[128];

	// Find proper hex picture on menu
	Com_sprintf(itemName, sizeof itemName, "%s_hexpic", powerEnums[forcePowerI].title);
	itemDef_t* item = Menu_FindItemByName(menu, itemName);

	// Now give it the proper hex graphic
	if (item)
	{
		char itemGraphic[128];
		if (goldFlag)
		{
			Com_sprintf(itemGraphic, sizeof itemGraphic, "gfx/menus/hex_pattern_%d_gold",
				powerLevel >= 4 ? 3 : powerLevel);
		}
		else
		{
			Com_sprintf(itemGraphic, sizeof itemGraphic, "gfx/menus/hex_pattern_%d", powerLevel >= 4 ? 3 : powerLevel);
		}

		item->window.background = ui.R_RegisterShaderNoMip(itemGraphic);

		Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[forcePowerI].title);
		item = Menu_FindItemByName(menu, itemName);
		if (item)
		{
			if (goldFlag)
			{
				// Change description text to tell player they can decrement the force point
				item->descText = "@MENUS_REMOVEFP";
			}
			else
			{
				// Change description text to tell player they can increment the force point
				item->descText = "@MENUS_ADDFP";
			}
		}
	}
}

void UI_SetItemVisible(menuDef_t* menu, const char* itemname, qboolean visible);

// if this is the first time into the force power allocation screen, show the INSTRUCTION screen
static void UI_ForceHelpActive()
{
	const int tier_storyinfo = Cvar_VariableIntegerValue("tier_storyinfo");

	// First time, show instructions
	if (tier_storyinfo == 1)
	{
		Menus_ActivateByName("ingameForceHelp");
	}
}

#ifndef JK2_MODE
// Set the force levels depending on the level chosen
static void UI_DemoSetForceLevels()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	char buffer[MAX_STRING_CHARS];

	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player
	const playerState_t* p_state = nullptr;
	if (cl)
	{
		p_state = cl->gentity->client;
	}

	ui.Cvar_VariableStringBuffer("ui_demo_level", buffer, sizeof buffer);
	if (Q_stricmp(buffer, "t1_sour") == 0)
	{
		// NOTE : always set the uiInfo powers
		// level 1 in all core powers
		uiInfo.forcePowerLevel[FP_LEVITATION] = 1;
		uiInfo.forcePowerLevel[FP_SPEED] = 1;
		uiInfo.forcePowerLevel[FP_PUSH] = 1;
		uiInfo.forcePowerLevel[FP_PULL] = 1;
		uiInfo.forcePowerLevel[FP_SEE] = 1;
		uiInfo.forcePowerLevel[FP_SABER_OFFENSE] = 1;
		uiInfo.forcePowerLevel[FP_SABER_DEFENSE] = 1;
		uiInfo.forcePowerLevel[FP_SABERTHROW] = 1;
		// plus these extras
		uiInfo.forcePowerLevel[FP_HEAL] = 1;
		uiInfo.forcePowerLevel[FP_TELEPATHY] = 1;
		uiInfo.forcePowerLevel[FP_GRIP] = 1;

		// and set the rest to zero
		uiInfo.forcePowerLevel[FP_ABSORB] = 0;
		uiInfo.forcePowerLevel[FP_PROTECT] = 0;
		uiInfo.forcePowerLevel[FP_DRAIN] = 0;
		uiInfo.forcePowerLevel[FP_LIGHTNING] = 0;
		uiInfo.forcePowerLevel[FP_RAGE] = 0;
		uiInfo.forcePowerLevel[FP_STASIS] = 0;
		uiInfo.forcePowerLevel[FP_DESTRUCTION] = 0;

		uiInfo.forcePowerLevel[FP_GRASP] = 0;
		uiInfo.forcePowerLevel[FP_REPULSE] = 0;
		uiInfo.forcePowerLevel[FP_LIGHTNING_STRIKE] = 0;
		uiInfo.forcePowerLevel[FP_FEAR] = 0;
		uiInfo.forcePowerLevel[FP_DEADLYSIGHT] = 0;
		uiInfo.forcePowerLevel[FP_BLAST] = 0;

		uiInfo.forcePowerLevel[FP_INSANITY] = 0;
		uiInfo.forcePowerLevel[FP_BLINDING] = 0;
		uiInfo.forcePowerLevel[FP_DARK_STASIS] = 0;
		uiInfo.forcePowerLevel[FP_PROJECTION] = 0;
	}
	else
	{
		// level 3 in all core powers
		uiInfo.forcePowerLevel[FP_LEVITATION] = 3;
		uiInfo.forcePowerLevel[FP_SPEED] = 3;
		uiInfo.forcePowerLevel[FP_PUSH] = 3;
		uiInfo.forcePowerLevel[FP_PULL] = 3;
		uiInfo.forcePowerLevel[FP_SEE] = 3;
		uiInfo.forcePowerLevel[FP_SABER_OFFENSE] = 3;
		uiInfo.forcePowerLevel[FP_SABER_DEFENSE] = 3;
		uiInfo.forcePowerLevel[FP_SABERTHROW] = 3;

		// plus these extras
		uiInfo.forcePowerLevel[FP_HEAL] = 1;
		uiInfo.forcePowerLevel[FP_TELEPATHY] = 1;
		uiInfo.forcePowerLevel[FP_GRIP] = 2;
		uiInfo.forcePowerLevel[FP_LIGHTNING] = 1;
		uiInfo.forcePowerLevel[FP_PROTECT] = 1;

		// and set the rest to zero

		uiInfo.forcePowerLevel[FP_ABSORB] = 0;
		uiInfo.forcePowerLevel[FP_DRAIN] = 0;
		uiInfo.forcePowerLevel[FP_RAGE] = 0;
		uiInfo.forcePowerLevel[FP_STASIS] = 0;
		uiInfo.forcePowerLevel[FP_DESTRUCTION] = 0;

		uiInfo.forcePowerLevel[FP_GRASP] = 0;
		uiInfo.forcePowerLevel[FP_REPULSE] = 0;
		uiInfo.forcePowerLevel[FP_LIGHTNING_STRIKE] = 0;
		uiInfo.forcePowerLevel[FP_FEAR] = 0;
		uiInfo.forcePowerLevel[FP_DEADLYSIGHT] = 0;
		uiInfo.forcePowerLevel[FP_BLAST] = 0;

		uiInfo.forcePowerLevel[FP_INSANITY] = 0;
		uiInfo.forcePowerLevel[FP_BLINDING] = 0;
		uiInfo.forcePowerLevel[FP_DARK_STASIS] = 0;
		uiInfo.forcePowerLevel[FP_PROJECTION] = 0;
	}

	if (p_state)
	{
		//i am carrying over from a previous level, so get the increased power! (non-core only)
		uiInfo.forcePowerLevel[FP_HEAL] = Q_max(p_state->forcePowerLevel[FP_HEAL], uiInfo.forcePowerLevel[FP_HEAL]);
		uiInfo.forcePowerLevel[FP_TELEPATHY] = Q_max(p_state->forcePowerLevel[FP_TELEPATHY],
			uiInfo.forcePowerLevel[FP_TELEPATHY]);
		uiInfo.forcePowerLevel[FP_GRIP] = Q_max(p_state->forcePowerLevel[FP_GRIP], uiInfo.forcePowerLevel[FP_GRIP]);
		uiInfo.forcePowerLevel[FP_LIGHTNING] = Q_max(p_state->forcePowerLevel[FP_LIGHTNING],
			uiInfo.forcePowerLevel[FP_LIGHTNING]);
		uiInfo.forcePowerLevel[FP_PROTECT] = Q_max(p_state->forcePowerLevel[FP_PROTECT],
			uiInfo.forcePowerLevel[FP_PROTECT]);

		uiInfo.forcePowerLevel[FP_ABSORB] =
			Q_max(p_state->forcePowerLevel[FP_ABSORB], uiInfo.forcePowerLevel[FP_ABSORB]);
		uiInfo.forcePowerLevel[FP_DRAIN] = Q_max(p_state->forcePowerLevel[FP_DRAIN], uiInfo.forcePowerLevel[FP_DRAIN]);
		uiInfo.forcePowerLevel[FP_RAGE] = Q_max(p_state->forcePowerLevel[FP_RAGE], uiInfo.forcePowerLevel[FP_RAGE]);
		uiInfo.forcePowerLevel[FP_STASIS] =
			Q_max(p_state->forcePowerLevel[FP_STASIS], uiInfo.forcePowerLevel[FP_STASIS]);
		uiInfo.forcePowerLevel[FP_DESTRUCTION] = Q_max(p_state->forcePowerLevel[FP_DESTRUCTION],
			uiInfo.forcePowerLevel[FP_DESTRUCTION]);
		uiInfo.forcePowerLevel[FP_INSANITY] = Q_max(p_state->forcePowerLevel[FP_INSANITY],
			uiInfo.forcePowerLevel[FP_INSANITY]);

		uiInfo.forcePowerLevel[FP_GRASP] = Q_max(p_state->forcePowerLevel[FP_GRASP], uiInfo.forcePowerLevel[FP_GRASP]);
		uiInfo.forcePowerLevel[FP_REPULSE] = Q_max(p_state->forcePowerLevel[FP_REPULSE],
			uiInfo.forcePowerLevel[FP_REPULSE]);
		uiInfo.forcePowerLevel[FP_LIGHTNING_STRIKE] = Q_max(p_state->forcePowerLevel[FP_FEAR],
			uiInfo.forcePowerLevel[FP_LIGHTNING_STRIKE]);
		uiInfo.forcePowerLevel[FP_FEAR] = Q_max(p_state->forcePowerLevel[FP_FEAR], uiInfo.forcePowerLevel[FP_FEAR]);
		uiInfo.forcePowerLevel[FP_DEADLYSIGHT] = Q_max(p_state->forcePowerLevel[FP_DEADLYSIGHT],
			uiInfo.forcePowerLevel[FP_DEADLYSIGHT]);
		uiInfo.forcePowerLevel[FP_BLAST] = Q_max(p_state->forcePowerLevel[FP_BLAST], uiInfo.forcePowerLevel[FP_BLAST]);
		uiInfo.forcePowerLevel[FP_BLINDING] = Q_max(p_state->forcePowerLevel[FP_BLINDING],
			uiInfo.forcePowerLevel[FP_BLINDING]);
		uiInfo.forcePowerLevel[FP_DARK_STASIS] = Q_max(p_state->forcePowerLevel[FP_DARK_STASIS],
			uiInfo.forcePowerLevel[FP_DARK_STASIS]);
		uiInfo.forcePowerLevel[FP_PROJECTION] = Q_max(p_state->forcePowerLevel[FP_PROJECTION],
			uiInfo.forcePowerLevel[FP_PROJECTION]);
	}
}
#endif // !JK2_MODE

// record the force levels into a cvar so when restoring player from map transition
// the force levels are set up correctly
static void UI_RecordForceLevels()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	auto s2 = "";
	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		s2 = va("%s %i", s2, uiInfo.forcePowerLevel[i]);
	}
	Cvar_Set("demo_playerfplvl", s2);
}

// record the weapons into a cvar so when restoring player from map transition
// the force levels are set up correctly
static void UI_RecordWeapons()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	int wpns = 0;
	// always add blaster and saber
	wpns |= 1 << WP_SABER;
	wpns |= 1 << WP_BLASTER_PISTOL;
	wpns |= 1 << uiInfo.selectedWeapon1;
	wpns |= 1 << uiInfo.selectedWeapon2;
	wpns |= 1 << uiInfo.selectedThrowWeapon;
	const auto s2 = va("%i", wpns);

	Cvar_Set("demo_playerwpns", s2);
}

// Shut down the help screen in the force power allocation screen
static void UI_ShutdownForceHelp()
{
	char itemName[128];
	itemDef_t* item = nullptr;
	vec4_t color = { 0.65f, 0.65f, 0.65f, 1.0f };

	menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// Not in upgrade mode so turn on all the force buttons, the big forceicon and description text
	if (uiInfo.forcePowerUpdated == FP_UPDATED_NONE)
	{
		// We just decremented a field so turn all buttons back on
		// Make it so all  buttons can be clicked
		for (int i = 0; i < MAX_POWER_ENUMS; i++)
		{
			Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[i].title);

			UI_SetItemVisible(menu, itemName, qtrue);
		}

		UI_SetItemVisible(menu, "force_icon", qtrue);
		UI_SetItemVisible(menu, "force_desc", qtrue);
		UI_SetItemVisible(menu, "leveltext", qtrue);

		// Set focus on the top left button
		item = Menu_FindItemByName(menu, "absorb_fbutton");
		item->window.flags |= WINDOW_HASFOCUS;

		if (item->onFocus)
		{
			Item_RunScript(item, item->onFocus);
		}
	}
	// In upgrade mode so just turn the deallocate button on
	else
	{
		UI_SetItemVisible(menu, "force_icon", qtrue);
		UI_SetItemVisible(menu, "force_desc", qtrue);
		UI_SetItemVisible(menu, "deallocate_fbutton", qtrue);

		item = Menu_FindItemByName(menu, va("%s_fbutton", powerEnums[uiInfo.forcePowerUpdated].title));
		if (item)
		{
			item->window.flags |= WINDOW_HASFOCUS;
		}

		// Get player state
		const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

		if (!cl) // No client, get out
		{
			return;
		}

		const playerState_t* p_state = cl->gentity->client;

		if (uiInfo.forcePowerUpdated == FP_UPDATED_NONE)
		{
			return;
		}

		// Update level description
		Com_sprintf(
			itemName,
			sizeof itemName,
			"%s_level%ddesc",
			powerEnums[uiInfo.forcePowerUpdated].title,
			p_state->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum]
		);

		item = Menu_FindItemByName(menu, itemName);
		if (item)
		{
			item->window.flags |= WINDOW_VISIBLE;
		}
	}

	// If one was a chosen force power, high light it again.
	if (uiInfo.forcePowerUpdated > FP_UPDATED_NONE)
	{
		char itemhexName[128];
		char itemiconName[128];
		vec4_t color2 = { 1.0f, 1.0f, 1.0f, 1.0f };

		Com_sprintf(itemhexName, sizeof itemhexName, "%s_hexpic", powerEnums[uiInfo.forcePowerUpdated].title);
		Com_sprintf(itemiconName, sizeof itemiconName, "%s_iconpic", powerEnums[uiInfo.forcePowerUpdated].title);

		UI_SetItemColor(item, itemhexName, "forecolor", color2);
		UI_SetItemColor(item, itemiconName, "forecolor", color2);
	}
	else
	{
		// Un-grey-out all icons
		UI_SetItemColor(item, "hexpic", "forecolor", color);
		UI_SetItemColor(item, "iconpic", "forecolor", color);
	}
}

// Decrement force power level (Used by Force Power Allocation screen)
static void UI_DecrementCurrentForcePower()
{
	itemDef_t* item = nullptr;
	vec4_t color = { 0.65f, 0.65f, 0.65f, 1.0f };

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player
	playerState_t* p_state = nullptr;
	int forcelevel = 0;

	if (cl)
	{
		p_state = cl->gentity->client;
		forcelevel = p_state->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum];
	}
	else
	{
		forcelevel = uiInfo.forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum];
	}

	if (uiInfo.forcePowerUpdated == FP_UPDATED_NONE)
	{
		return;
	}

	DC->startLocalSound(uiInfo.uiDC.Assets.forceUnchosenSound, CHAN_AUTO);

	if (forcelevel > 0)
	{
		if (p_state)
		{
			p_state->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum]--; // Decrement it
			forcelevel = p_state->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum];
			// Turn off power if level is 0
			if (p_state->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum] < 1)
			{
				p_state->forcePowersKnown &= ~(1 << powerEnums[uiInfo.forcePowerUpdated].powerEnum);
			}
		}
		else
		{
			uiInfo.forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum]--; // Decrement it
			forcelevel = uiInfo.forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum];
		}
	}

	UI_SetHexPicLevel(menu, uiInfo.forcePowerUpdated, forcelevel, qfalse);

	UI_ShowForceLevelDesc(powerEnums[uiInfo.forcePowerUpdated].title);

	// We just decremented a field so turn all buttons back on
	// Make it so all  buttons can be clicked
	for (short i = 0; i < MAX_POWER_ENUMS; i++)
	{
		char itemName[128];
		Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[i].title);
		item = Menu_FindItemByName(menu, itemName);
		if (item) // This is okay, because core powers don't have a hex button
		{
			item->window.flags |= WINDOW_VISIBLE;
		}
	}

	// Show point has not been allocated
	UI_SetPowerTitleText(qfalse);

	// Make weapons button inactive
	UI_ForcePowerWeaponsButton(qfalse);

	// Hide the deallocate button
	item = Menu_FindItemByName(menu, "deallocate_fbutton");
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE; //

		// Un-grey-out all icons
		UI_SetItemColor(item, "hexpic", "forecolor", color);
		UI_SetItemColor(item, "iconpic", "forecolor", color);
	}

	item = Menu_FindItemByName(menu, va("%s_fbutton", powerEnums[uiInfo.forcePowerUpdated].title));
	if (item)
	{
		item->window.flags |= WINDOW_HASFOCUS;
	}

	uiInfo.forcePowerUpdated = FP_UPDATED_NONE; // It's as if nothing happened.
}

void Item_MouseEnter(itemDef_t* item, float x, float y);

// Try to increment force power level (Used by Force Power Allocation screen)
static void UI_AffectForcePowerLevel(const char* forceName)
{
	short forcePowerI = 0;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (!UI_GetForcePowerIndex(forceName, &forcePowerI))
	{
		return;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player
	playerState_t* p_state = nullptr;
	int forcelevel = 0;
	if (cl)
	{
		p_state = cl->gentity->client;
		forcelevel = p_state->forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}
	else
	{
		forcelevel = uiInfo.forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}

	if (forcelevel > 2)
	{
		// Too big, can't be incremented
		return;
	}

	// Increment power level.
	DC->startLocalSound(uiInfo.uiDC.Assets.forceChosenSound, CHAN_AUTO);

	uiInfo.forcePowerUpdated = forcePowerI; // Remember which power was updated

	if (p_state)
	{
		p_state->forcePowerLevel[powerEnums[forcePowerI].powerEnum]++; // Increment it
		p_state->forcePowersKnown |= 1 << powerEnums[forcePowerI].powerEnum;
		forcelevel = p_state->forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}
	else
	{
		uiInfo.forcePowerLevel[powerEnums[forcePowerI].powerEnum]++; // Increment it
		forcelevel = uiInfo.forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}

	UI_SetHexPicLevel(menu, uiInfo.forcePowerUpdated, forcelevel, qtrue);

	UI_ShowForceLevelDesc(forceName);

	// A field was updated, so make it so others can't be
	if (uiInfo.forcePowerUpdated > FP_UPDATED_NONE)
	{
		itemDef_t* item = nullptr;
		vec4_t color = { 0.25f, 0.25f, 0.25f, 1.0f };

		// Make it so none of the other buttons can be clicked
		for (short i = 0; i < MAX_POWER_ENUMS; i++)
		{
			char itemName[128];
			if (i == uiInfo.forcePowerUpdated)
			{
				continue;
			}

			Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[i].title);
			item = Menu_FindItemByName(menu, itemName);
			if (item) // This is okay, because core powers don't have a hex button
			{
				item->window.flags &= ~WINDOW_VISIBLE;
			}
		}

		// Show point has been allocated
		UI_SetPowerTitleText(qtrue);

		// Make weapons button active
		UI_ForcePowerWeaponsButton(qtrue);

		// Make user_info
		Cvar_Set("ui_forcepower_inc", va("%d", uiInfo.forcePowerUpdated));

		// Just grab an item to hand it to the function.
		item = Menu_FindItemByName(menu, "deallocate_fbutton");
		if (item)
		{
			// Show all icons as greyed-out
			UI_SetItemColor(item, "hexpic", "forecolor", color);
			UI_SetItemColor(item, "iconpic", "forecolor", color);

			item->window.flags |= WINDOW_HASFOCUS;
		}
	}
}

static void UI_DecrementForcePowerLevel()
{
	const int forcePowerI = Cvar_VariableIntegerValue("ui_forcepower_inc");
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	playerState_t* p_state = cl->gentity->client;

	p_state->forcePowerLevel[powerEnums[forcePowerI].powerEnum]--; // Decrement it
}

// Show force level description that matches current player level (Used by Force Power Allocation screen)
static void UI_ShowForceLevelDesc(const char* forceName)
{
	short forcePowerI = 0;
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (!UI_GetForcePowerIndex(forceName, &forcePowerI))
	{
		return;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}
	const playerState_t* p_state = cl->gentity->client;

	char itemName[128];

	// Update level description
	Com_sprintf(
		itemName,
		sizeof itemName,
		"%s_level%ddesc",
		powerEnums[forcePowerI].title,
		p_state->forcePowerLevel[powerEnums[forcePowerI].powerEnum]
	);

	itemDef_t* item = Menu_FindItemByName(menu, itemName);
	if (item)
	{
		item->window.flags |= WINDOW_VISIBLE;
	}
}

// Reset force level powers screen to what it was before player upgraded them (Used by Force Power Allocation screen)
static void UI_ResetForceLevels()
{
	// What force ppower had the point added to it?
	if (uiInfo.forcePowerUpdated != FP_UPDATED_NONE)
	{
		// Get player state
		const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

		if (!cl) // No client, get out
		{
			return;
		}
		playerState_t* p_state = cl->gentity->client;

		// Decrement that power
		p_state->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum]--;

		itemDef_t* item = nullptr;

		const menuDef_t* menu = Menu_GetFocused(); // Get current menu

		if (!menu)
		{
			return;
		}

		char itemName[128];

		// Make it so all  buttons can be clicked
		for (int i = 0; i < MAX_POWER_ENUMS; i++)
		{
			Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[i].title);
			item = Menu_FindItemByName(menu, itemName);
			if (item) // This is okay, because core powers don't have a hex button
			{
				item->window.flags |= WINDOW_VISIBLE;
			}
		}

		UI_SetPowerTitleText(qfalse);

		Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[uiInfo.forcePowerUpdated].title);
		item = Menu_FindItemByName(menu, itemName);
		if (item)
		{
			// Change description text to tell player they can increment the force point
			item->descText = "@MENUS_ADDFP";
		}

		uiInfo.forcePowerUpdated = FP_UPDATED_NONE;
	}

	UI_ForcePowerWeaponsButton(qfalse);
}

// Set the Players known saber style
static void UI_UpdateFightingStyle()
{
	int saberStyle = 0;

	const int fightingStyle = Cvar_VariableIntegerValue("ui_newfightingstyle");

	if (fightingStyle == 1)
	{
		saberStyle = SS_MEDIUM;
	}
	else if (fightingStyle == 2)
	{
		saberStyle = SS_STRONG;
	}
	else if (fightingStyle == 3)
	{
		saberStyle = SS_DUAL;
	}
	else if (fightingStyle == 4)
	{
		saberStyle = SS_STAFF;
	}
	else // 0 is Fast
	{
		saberStyle = SS_FAST;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	// No client, get out
	if (cl && cl->gentity && cl->gentity->client)
	{
		playerState_t* p_state = cl->gentity->client;
		p_state->saberStylesKnown |= 1 << saberStyle;
	}
	else // Must be at the beginning of the game so the client hasn't been created, shove data in a cvar
	{
		Cvar_Set("g_fighting_style", va("%d", saberStyle));
	}
}

static void UI_ResetCharacterListBoxes()
{
	const menuDef_t* menu = Menus_FindByName("characterMenu");
#else
/*
=================
UI_UpdateVideoSetup

Copies the temporary user interface version of the video cvars into
their real counterparts.  This is to create a interface which allows
you to discard your changes if you did something you didnt want
=================
*/
void UI_UpdateVideoSetup(void)
{
	trap->Cvar_Set("r_mode", UI_Cvar_VariableString("ui_r_mode"));
	trap->Cvar_Set("r_fullscreen", UI_Cvar_VariableString("ui_r_fullscreen"));
	trap->Cvar_Set("r_colorbits", UI_Cvar_VariableString("ui_r_colorbits"));
	trap->Cvar_Set("r_lodbias", UI_Cvar_VariableString("ui_r_lodbias"));
	trap->Cvar_Set("r_picmip", UI_Cvar_VariableString("ui_r_picmip"));
	trap->Cvar_Set("r_texturebits", UI_Cvar_VariableString("ui_r_texturebits"));
	trap->Cvar_Set("r_texturemode", UI_Cvar_VariableString("ui_r_texturemode"));
	trap->Cvar_Set("r_detailtextures", UI_Cvar_VariableString("ui_r_detailtextures"));
	trap->Cvar_Set("r_ext_compress_textures", UI_Cvar_VariableString("ui_r_ext_compress_textures"));
	trap->Cvar_Set("r_depthbits", UI_Cvar_VariableString("ui_r_depthbits"));
	trap->Cvar_Set("r_subdivisions", UI_Cvar_VariableString("ui_r_subdivisions"));
	trap->Cvar_Set("r_fastSky", UI_Cvar_VariableString("ui_r_fastSky"));
	trap->Cvar_Set("r_inGameVideo", UI_Cvar_VariableString("ui_r_inGameVideo"));
	trap->Cvar_Set("r_allowExtensions", UI_Cvar_VariableString("ui_r_allowExtensions"));
	trap->Cvar_Set("cg_shadows", UI_Cvar_VariableString("ui_cg_shadows"));
	trap->Cvar_Set("ui_r_modified", "0");

	trap->Cmd_ExecuteText(EXEC_APPEND, "vid_restart;");
}

/*
=================
UI_GetVideoSetup

Retrieves the current actual video settings into the temporary user
interface versions of the cvars.
=================
*/
void UI_GetVideoSetup(void)
{
	trap->Cvar_Register(NULL, "ui_r_glCustom", "4", CVAR_INTERNAL | CVAR_ARCHIVE);

	// Make sure the cvars are registered as read only.
	trap->Cvar_Register(NULL, "ui_r_mode", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_fullscreen", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_colorbits", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_lodbias", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_picmip", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_texturebits", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_texturemode", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_detailtextures", "1", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_ext_compress_textures", "1", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_depthbits", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_subdivisions", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_fastSky", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_inGameVideo", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_allowExtensions", "1", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_cg_shadows", "2", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_modified", "0", CVAR_ROM | CVAR_INTERNAL);

	// Copy over the real video cvars into their temporary counterparts
	trap->Cvar_Set("ui_r_mode", UI_Cvar_VariableString("r_mode"));
	trap->Cvar_Set("ui_r_colorbits", UI_Cvar_VariableString("r_colorbits"));
	trap->Cvar_Set("ui_r_fullscreen", UI_Cvar_VariableString("r_fullscreen"));
	trap->Cvar_Set("ui_r_lodbias", UI_Cvar_VariableString("r_lodbias"));
	trap->Cvar_Set("ui_r_picmip", UI_Cvar_VariableString("r_picmip"));
	trap->Cvar_Set("ui_r_texturebits", UI_Cvar_VariableString("r_texturebits"));
	trap->Cvar_Set("ui_r_texturemode", UI_Cvar_VariableString("r_texturemode"));
	trap->Cvar_Set("ui_r_detailtextures", UI_Cvar_VariableString("r_detailtextures"));
	trap->Cvar_Set("ui_r_ext_compress_textures", UI_Cvar_VariableString("r_ext_compress_textures"));
	trap->Cvar_Set("ui_r_depthbits", UI_Cvar_VariableString("r_depthbits"));
	trap->Cvar_Set("ui_r_subdivisions", UI_Cvar_VariableString("r_subdivisions"));
	trap->Cvar_Set("ui_r_fastSky", UI_Cvar_VariableString("r_fastSky"));
	trap->Cvar_Set("ui_r_inGameVideo", UI_Cvar_VariableString("r_inGameVideo"));
	trap->Cvar_Set("ui_r_allowExtensions", UI_Cvar_VariableString("r_allowExtensions"));
	trap->Cvar_Set("ui_cg_shadows", UI_Cvar_VariableString("cg_shadows"));
	trap->Cvar_Set("ui_r_modified", "0");
}

static void UI_ResetCharacterListBoxes(void)
{
	const menuDef_t* menu = Menu_GetFocused();
#endif

	if (menu)
	{
		listBoxDef_t* listPtr = NULL;
		itemDef_t* item = Menu_FindItemByName(menu, "headlistbox");
		if (item)
		{
#ifdef SP_GAME
			const auto list_box_def_s = static_cast<listBoxDef_t*>(item->typeData);
			if (list_box_def_s)
			{
				list_box_def_s->cursorPos = 0;
#else
			listPtr = item->typeData.listbox;
			if (listPtr)
			{
				listPtr->cursorPos = 0;
#endif
			}
			item->cursorPos = 0;
		}

		item = Menu_FindItemByName(menu, "torsolistbox");
		if (item)
		{
#ifdef SP_GAME
			listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
			listPtr = item->typeData.listbox;
#endif
			if (listPtr)
			{
				listPtr->cursorPos = 0;
			}
			item->cursorPos = 0;
		}

		item = Menu_FindItemByName(menu, "lowerlistbox");
		if (item)
		{
#ifdef SP_GAME
			listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
			listPtr = item->typeData.listbox;
#endif
			if (listPtr)
			{
				listPtr->cursorPos = 0;
			}
			item->cursorPos = 0;
		}

		item = Menu_FindItemByName(menu, "colorbox");
		if (item)
		{
#ifdef SP_GAME
			listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
			listPtr = item->typeData.listbox;
#endif
			if (listPtr)
			{
				listPtr->cursorPos = 0;
			}
			item->cursorPos = 0;
		}
	}
}

#ifdef SP_GAME
static void UI_ClearInventory()
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* p_state = cl->gentity->client;

		for (int i = 0; i < MAX_INVENTORY; i++)
		{
			p_state->inventory[i] = 0;
		}
	}
}

static void UI_GiveInventory(const int itemIndex, const int amount)
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* p_state = cl->gentity->client;

		if (itemIndex < MAX_INVENTORY)
		{
			p_state->inventory[itemIndex] = amount;
		}
	}
}

//. Find weapons allocation screen BEGIN button and make active/inactive
static void UI_WeaponAllocBeginButton(const qboolean activeFlag)
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	const int weap = Cvar_VariableIntegerValue("weapon_menu");

	itemDef_t* item = Menu_GetMatchingItemByNumber(menu, weap, "beginmission");

	if (item)
	{
		// Make it active
		if (activeFlag)
		{
			item->window.flags &= ~WINDOW_INACTIVE;
		}
		else
		{
			item->window.flags |= WINDOW_INACTIVE;
		}
	}
}

// If we have both weapons and the throwable weapon, turn on the begin mission button,
// otherwise, turn it off
static void UI_WeaponsSelectionsComplete()
{
	// We need two weapons and one throwable
	if (uiInfo.selectedWeapon1 != NOWEAPON &&
		uiInfo.selectedWeapon2 != NOWEAPON &&
		uiInfo.selectedThrowWeapon != NOWEAPON)
	{
		UI_WeaponAllocBeginButton(qtrue); // Turn it on
	}
	else
	{
		UI_WeaponAllocBeginButton(qfalse); // Turn it off
	}
}

// if this is the first time into the weapon allocation screen, show the INSTRUCTION screen
static void UI_WeaponHelpActive()
{
	const int tier_storyinfo = Cvar_VariableIntegerValue("tier_storyinfo");

	menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// First time, show instructions
	if (tier_storyinfo == 1)
	{
		UI_SetItemVisible(menu, "weapon_button", qfalse);

		UI_SetItemVisible(menu, "inst_stuff", qtrue);
	}
	// just act like normal
	else
	{
		UI_SetItemVisible(menu, "weapon_button", qtrue);

		UI_SetItemVisible(menu, "inst_stuff", qfalse);
	}
}

static void UI_InitWeaponSelect()
{
	UI_WeaponAllocBeginButton(qfalse);
	uiInfo.selectedWeapon1 = NOWEAPON;
	uiInfo.selectedWeapon2 = NOWEAPON;
	uiInfo.selectedThrowWeapon = NOWEAPON;
}

static void UI_ClearWeapons()
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* p_state = cl->gentity->client;

		// Clear out any weapons for the player
		p_state->stats[STAT_WEAPONS] = 0;

		p_state->weapon = WP_NONE;
	}
}

static void UI_GiveWeapon(const int weapon_index)
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* p_state = cl->gentity->client;

		if (weapon_index < WP_NUM_WEAPONS)
		{
			p_state->stats[STAT_WEAPONS] |= 1 << weapon_index;
		}
	}
}

static void UI_EquipWeapon(const int weapon_index)
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* p_state = cl->gentity->client;

		if (weapon_index < WP_NUM_WEAPONS)
		{
			p_state->weapon = weapon_index;
			//force it to change
			//CG_ChangeWeapon( wp );
		}
	}
}

static void UI_LoadMissionSelectMenu(const char* cvarName)
{
	const int holdLevel = static_cast<int>(trap_Cvar_VariableValue(cvarName));

	// Figure out which tier menu to load
	if (holdLevel > 0 && holdLevel < 5)
	{
		UI_LoadMenus("ui/tier1.txt", qfalse);

		Menus_CloseByName("ingameMissionSelect1");
	}
	else if (holdLevel > 6 && holdLevel < 10)
	{
		UI_LoadMenus("ui/tier2.txt", qfalse);

		Menus_CloseByName("ingameMissionSelect2");
	}
	else if (holdLevel > 11 && holdLevel < 15)
	{
		UI_LoadMenus("ui/tier3.txt", qfalse);

		Menus_CloseByName("ingameMissionSelect3");
	}
}

// Update the player weapons with the chosen weapon
/*
===========================
UI_AddWeaponSelection
- Adds a weapon to one of the two selectable slots.
- Fixed MSVC C6011 by validating iconItem and litIconItem before dereferencing.
===========================
*/
static void UI_AddWeaponSelection(const int weapon_index,
	const int ammoIndex,
	const int ammoAmount,
	const char* iconItemName,
	const char* litIconItemName,
	const char* hexBackground,
	const char* soundfile)
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	const itemDef_s* iconItem = Menu_FindItemByName(menu, iconItemName);
	const itemDef_s* litIconItem = Menu_FindItemByName(menu, litIconItemName);

	/* Safety: prevent NULL dereference */
	if (!iconItem || !litIconItem)
	{
		Com_Printf("^1UI_AddWeaponSelection: Missing iconItem '%s' or litIconItem '%s'\n",
			iconItemName ? iconItemName : "(null)",
			litIconItemName ? litIconItemName : "(null)");
		return;
	}

	const char* chosenItemName = nullptr;
	const char* chosenButtonName = nullptr;

	/* Prevent duplicate selection */
	if (weapon_index == uiInfo.selectedWeapon1)
	{
		UI_RemoveWeaponSelection(1);
		return;
	}
	if (weapon_index == uiInfo.selectedWeapon2)
	{
		UI_RemoveWeaponSelection(2);
		return;
	}

	/* Choose slot 1 or slot 2 */
	if (uiInfo.selectedWeapon1 == NOWEAPON)
	{
		chosenItemName = "chosenweapon1_icon";
		chosenButtonName = "chosenweapon1_button";

		uiInfo.selectedWeapon1 = weapon_index;
		uiInfo.selectedWeapon1AmmoIndex = ammoIndex;

		memcpy(uiInfo.selectedWeapon1ItemName, hexBackground,
			sizeof uiInfo.selectedWeapon1ItemName);

		uiInfo.litWeapon1Icon = litIconItem->window.background;
		uiInfo.unlitWeapon1Icon = iconItem->window.background;

		uiInfo.weapon1ItemButton = uiInfo.runScriptItem;
		uiInfo.weapon1ItemButton->descText = "@MENUS_CLICKREMOVE";
	}
	else if (uiInfo.selectedWeapon2 == NOWEAPON)
	{
		chosenItemName = "chosenweapon2_icon";
		chosenButtonName = "chosenweapon2_button";

		uiInfo.selectedWeapon2 = weapon_index;
		uiInfo.selectedWeapon2AmmoIndex = ammoIndex;

		memcpy(uiInfo.selectedWeapon2ItemName, hexBackground,
			sizeof uiInfo.selectedWeapon2ItemName);

		uiInfo.litWeapon2Icon = litIconItem->window.background;
		uiInfo.unlitWeapon2Icon = iconItem->window.background;

		uiInfo.weapon2ItemButton = uiInfo.runScriptItem;
		uiInfo.weapon2ItemButton->descText = "@MENUS_CLICKREMOVE";
	}
	else
	{
		/* Both slots full */
		return;
	}

	/* Update chosen weapon icon */
	itemDef_s* item = Menu_FindItemByName(menu, chosenItemName);
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	/* Enable chosen weapon button */
	item = Menu_FindItemByName(menu, chosenButtonName);
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	/* Switch hex background to ON */
	item = Menu_FindItemByName(menu, hexBackground);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 1.0f;
		item->window.foreColor[2] = 0.0f;
		item->window.foreColor[3] = 1.0f;
	}

	/* Add weapon + ammo to player state */
	const client_t* cl = &svs.clients[0];

	if (cl && cl->gentity && cl->gentity->client)
	{
		playerState_t* p_state = cl->gentity->client;

		if (weapon_index > 0 && weapon_index < WP_NUM_WEAPONS)
		{
			p_state->stats[STAT_WEAPONS] |= (1 << weapon_index);
		}

		if (ammoIndex > 0 && ammoIndex < AMMO_MAX)
		{
			p_state->ammo[ammoIndex] = ammoAmount;
		}
	}

	/* Play selection sound */
	if (soundfile)
	{
		DC->startLocalSound(DC->registerSound(soundfile, qfalse), CHAN_LOCAL);
	}

	/* Check if mission begin button should activate */
	UI_WeaponsSelectionsComplete();
}

// Update the player weapons with the chosen weapon
static void UI_RemoveWeaponSelection(const int weapon_selection_index)
{
	const char* chosenItemName = nullptr, * chosenButtonName = nullptr, * background = nullptr;
	int ammoIndex = 0, weapon_index = 0;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	// Which item has it?
	if (weapon_selection_index == 1)
	{
		chosenItemName = "chosenweapon1_icon";
		chosenButtonName = "chosenweapon1_button";
		background = uiInfo.selectedWeapon1ItemName;
		ammoIndex = uiInfo.selectedWeapon1AmmoIndex;
		weapon_index = uiInfo.selectedWeapon1;

		if (uiInfo.weapon1ItemButton)
		{
			uiInfo.weapon1ItemButton->descText = "@MENUS_CLICKSELECT";
			uiInfo.weapon1ItemButton = nullptr;
		}
	}
	else if (weapon_selection_index == 2)
	{
		chosenItemName = "chosenweapon2_icon";
		chosenButtonName = "chosenweapon2_button";
		background = uiInfo.selectedWeapon2ItemName;
		ammoIndex = uiInfo.selectedWeapon2AmmoIndex;
		weapon_index = uiInfo.selectedWeapon2;

		if (uiInfo.weapon2ItemButton)
		{
			uiInfo.weapon2ItemButton->descText = "@MENUS_CLICKSELECT";
			uiInfo.weapon2ItemButton = nullptr;
		}
	}
	else
	{
		return;
	}

	// Reset background of upper icon
	itemDef_s* item = Menu_FindItemByName(menu, background);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 0.5f;
		item->window.foreColor[2] = 0.0f;
		item->window.foreColor[3] = 1.0f;
	}

	// Hide it icon
	item = Menu_FindItemByName(menu, chosenItemName);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Hide button
	item = Menu_FindItemByName(menu, chosenButtonName);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	// NOTE : this UIScript can now be run from outside the game, so don't
	// return out here, just skip this part
	if (cl) // No client, get out
	{
		// Remove weapon
		if (cl->gentity && cl->gentity->client)
		{
			playerState_t* p_state = cl->gentity->client;

			if (weapon_index > 0 && weapon_index < WP_NUM_WEAPONS)
			{
				p_state->stats[STAT_WEAPONS] &= ~(1 << weapon_index);
			}

			// Remove ammo too
			if (ammoIndex > 0 && ammoIndex < AMMO_MAX)
			{
				// But don't take it away if the other weapon is using that ammo
				if (uiInfo.selectedWeapon1AmmoIndex != uiInfo.selectedWeapon2AmmoIndex)
				{
					p_state->ammo[ammoIndex] = 0;
				}
			}
		}
	}

	// Now do a little clean up
	if (weapon_selection_index == 1)
	{
		uiInfo.selectedWeapon1 = NOWEAPON;
		memset(uiInfo.selectedWeapon1ItemName, 0, sizeof uiInfo.selectedWeapon1ItemName);
		uiInfo.selectedWeapon1AmmoIndex = 0;
	}
	else if (weapon_selection_index == 2)
	{
		uiInfo.selectedWeapon2 = NOWEAPON;
		memset(uiInfo.selectedWeapon2ItemName, 0, sizeof uiInfo.selectedWeapon2ItemName);
		uiInfo.selectedWeapon2AmmoIndex = 0;
	}

#ifndef JK2_MODE
	//FIXME hack to prevent error in jk2 by disabling
	DC->startLocalSound(DC->registerSound("sound/interface/weapon_deselect.mp3", qfalse), CHAN_LOCAL);
#endif

	UI_WeaponsSelectionsComplete(); // Test to see if the mission begin button should turn on or off
}

static void UI_NormalWeaponSelection(const int selectionslot)
{
	itemDef_s* item = nullptr;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu
	if (!menu)
	{
		return;
	}

	if (selectionslot == 1)
	{
		item = Menu_FindItemByName(menu, "chosenweapon1_icon");
		if (item)
		{
			item->window.background = uiInfo.unlitWeapon1Icon;
		}
	}

	if (selectionslot == 2)
	{
		item = Menu_FindItemByName(menu, "chosenweapon2_icon");
		if (item)
		{
			item->window.background = uiInfo.unlitWeapon2Icon;
		}
	}
}

static void UI_HighLightWeaponSelection(const int selectionslot)
{
	itemDef_s* item = nullptr;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu
	if (!menu)
	{
		return;
	}

	if (selectionslot == 1)
	{
		item = Menu_FindItemByName(menu, "chosenweapon1_icon");
		if (item)
		{
			item->window.background = uiInfo.litWeapon1Icon;
		}
	}

	if (selectionslot == 2)
	{
		item = Menu_FindItemByName(menu, "chosenweapon2_icon");
		if (item)
		{
			item->window.background = uiInfo.litWeapon2Icon;
		}
	}
}

// Update the player throwable weapons (okay it's a bad description) with the chosen weapon
/*
===========================
UI_AddThrowWeaponSelection
- Adds a throwable weapon to the selection slot.
- Fixed MSVC C6011 by validating iconItem and litIconItem before dereferencing.
===========================
*/
static void UI_AddThrowWeaponSelection(const int weapon_index,
	const int ammoIndex,
	const int ammoAmount,
	const char* iconItemName,
	const char* litIconItemName,
	const char* hexBackground,
	const char* soundfile)
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	const itemDef_s* iconItem = Menu_FindItemByName(menu, iconItemName);
	const itemDef_s* litIconItem = Menu_FindItemByName(menu, litIconItemName);

	/* Safety: prevent NULL dereference */
	if (!iconItem || !litIconItem)
	{
		Com_Printf("^1UI_AddThrowWeaponSelection: Missing iconItem '%s' or litIconItem '%s'\n",
			iconItemName ? iconItemName : "(null)",
			litIconItemName ? litIconItemName : "(null)");
		return;
	}

	/* Already selected? */
	if (uiInfo.selectedThrowWeapon != NOWEAPON)
	{
		if (uiInfo.selectedThrowWeapon == weapon_index)
		{
			UI_RemoveThrowWeaponSelection();
		}
		return;
	}

	const char* chosenItemName = "chosenthrowweapon_icon";
	const char* chosenButtonName = "chosenthrowweapon_button";

	uiInfo.selectedThrowWeapon = weapon_index;
	uiInfo.selectedThrowWeaponAmmoIndex = ammoIndex;
	uiInfo.weaponThrowButton = uiInfo.runScriptItem;

	if (uiInfo.weaponThrowButton)
	{
		uiInfo.weaponThrowButton->descText = "@MENUS_CLICKREMOVE";
	}

	memcpy(uiInfo.selectedThrowWeaponItemName,
		hexBackground,
		sizeof uiInfo.selectedThrowWeaponItemName);

	/* Save lit/unlit icons */
	uiInfo.litThrowableIcon = litIconItem->window.background;
	uiInfo.unlitThrowableIcon = iconItem->window.background;

	/* Update chosen icon */
	itemDef_s* item = Menu_FindItemByName(menu, chosenItemName);
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	/* Enable chosen button */
	item = Menu_FindItemByName(menu, chosenButtonName);
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	/* Switch hex background ON */
	item = Menu_FindItemByName(menu, hexBackground);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 0.0f;
		item->window.foreColor[2] = 1.0f;
		item->window.foreColor[3] = 1.0f;
	}

	/* Add weapon + ammo to player state */
	const client_t* cl = &svs.clients[0];

	if (cl && cl->gentity && cl->gentity->client)
	{
		playerState_t* p_state = cl->gentity->client;

		if (weapon_index > 0 && weapon_index < WP_NUM_WEAPONS)
		{
			p_state->stats[STAT_WEAPONS] |= (1 << weapon_index);
		}

		if (ammoIndex > 0 && ammoIndex < AMMO_MAX)
		{
			p_state->ammo[ammoIndex] = ammoAmount;
		}
	}

	/* Play sound */
	if (soundfile)
	{
		DC->startLocalSound(DC->registerSound(soundfile, qfalse), CHAN_LOCAL);
	}

	UI_WeaponsSelectionsComplete();
}

// Update the player weapons with the chosen throw weapon
static void UI_RemoveThrowWeaponSelection()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	// Weapon not chosen
	if (uiInfo.selectedThrowWeapon == NOWEAPON)
	{
		return;
	}

	const auto chosenItemName = "chosenthrowweapon_icon";
	const auto chosenButtonName = "chosenthrowweapon_button";
	const char* background = uiInfo.selectedThrowWeaponItemName;

	// Reset background of upper icon
	itemDef_s* item = Menu_FindItemByName(menu, background);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 0.0f;
		item->window.foreColor[2] = 0.5f;
		item->window.foreColor[3] = 1.0f;
	}

	// Hide it icon
	item = Menu_FindItemByName(menu, chosenItemName);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Hide button
	item = Menu_FindItemByName(menu, chosenButtonName);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Get player state

	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	// NOTE : this UIScript can now be run from outside the game, so don't
	// return out here, just skip this part
	if (cl) // No client, get out
	{
		// Remove weapon
		if (cl->gentity && cl->gentity->client)
		{
			playerState_t* p_state = cl->gentity->client;

			if (uiInfo.selectedThrowWeapon > 0 && uiInfo.selectedThrowWeapon < WP_NUM_WEAPONS)
			{
				p_state->stats[STAT_WEAPONS] &= ~(1 << uiInfo.selectedThrowWeapon);
			}

			// Remove ammo too
			if (uiInfo.selectedThrowWeaponAmmoIndex > 0 && uiInfo.selectedThrowWeaponAmmoIndex < AMMO_MAX)
			{
				p_state->ammo[uiInfo.selectedThrowWeaponAmmoIndex] = 0;
			}
		}
	}

	// Now do a little clean up
	uiInfo.selectedThrowWeapon = NOWEAPON;
	memset(uiInfo.selectedThrowWeaponItemName, 0, sizeof uiInfo.selectedThrowWeaponItemName);
	uiInfo.selectedThrowWeaponAmmoIndex = 0;

	if (uiInfo.weaponThrowButton)
	{
		uiInfo.weaponThrowButton->descText = "@MENUS_CLICKSELECT";
		uiInfo.weaponThrowButton = nullptr;
	}

#ifndef JK2_MODE
	//FIXME hack to prevent error in jk2 by disabling
	DC->startLocalSound(DC->registerSound("sound/interface/weapon_deselect.mp3", qfalse), CHAN_LOCAL);
#endif

	UI_WeaponsSelectionsComplete(); // Test to see if the mission begin button should turn on or off
}

static void UI_NormalThrowSelection()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu
	if (!menu)
	{
		return;
	}

	itemDef_s* item = Menu_FindItemByName(menu, "chosenthrowweapon_icon");
	item->window.background = uiInfo.unlitThrowableIcon;
}

static void UI_HighLightThrowSelection()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu
	if (!menu)
	{
		return;
	}

	itemDef_s* item = Menu_FindItemByName(menu, "chosenthrowweapon_icon");
	item->window.background = uiInfo.litThrowableIcon;
}

static void UI_GetSaberCvars()
{
	Cvar_Set("ui_saber_type", Cvar_VariableString("g_saber_type"));
	Cvar_Set("ui_saber", Cvar_VariableString("g_saber"));
	Cvar_Set("ui_saber2", Cvar_VariableString("g_saber2"));
	Cvar_Set("ui_saber_color", Cvar_VariableString("g_saber_color"));
	Cvar_Set("ui_saber2_color", Cvar_VariableString("g_saber2_color"));
	for (int part = 1; part <= MAX_CUSTOM_SABER_PARTS; part++)
	{// the saber builder's part skins
		char from[32], to[32];
		Com_sprintf(from, sizeof from, "g_saber_skin%d", part);
		Com_sprintf(to, sizeof to, "ui_saber_skin%d", part);
		Cvar_Set(to, Cvar_VariableString(from));
		Com_sprintf(from, sizeof from, "g_saber2_skin%d", part);
		Com_sprintf(to, sizeof to, "ui_saber2_skin%d", part);
		Cvar_Set(to, Cvar_VariableString(from));
	}

	const saber_colors_t saberColour = TranslateSaberColor(Cvar_VariableString("ui_saber_color"));

	if (saberColour >= SABER_RGB)
	{
		Cvar_SetValue("ui_rgb_saber_red", saberColour & 0xff);
		Cvar_SetValue("ui_rgb_saber_green", saberColour >> 8 & 0xff);
		Cvar_SetValue("ui_rgb_saber_blue", saberColour >> 16 & 0xff);
	}

	const saber_colors_t saber2Colour = TranslateSaberColor(Cvar_VariableString("ui_saber2_color"));

	if (saber2Colour >= SABER_RGB)
	{
		Cvar_SetValue("ui_rgb_saber2_red", saber2Colour & 0xff);
		Cvar_SetValue("ui_rgb_saber2_green", saber2Colour >> 8 & 0xff);
		Cvar_SetValue("ui_rgb_saber2_blue", saber2Colour >> 16 & 0xff);
	}

	Cvar_Set("ui_newfightingstyle", "0");

	Cvar_Set("ui_hilt_color_red", Cvar_VariableString("g_hilt_color_red"));
	Cvar_Set("ui_hilt_color_blue", Cvar_VariableString("g_hilt_color_blue"));
	Cvar_Set("ui_hilt_color_green", Cvar_VariableString("g_hilt_color_green"));

	Cvar_Set("ui_hilt2_color_red", Cvar_VariableString("g_hilt2_color_red"));
	Cvar_Set("ui_hilt2_color_blue", Cvar_VariableString("g_hilt2_color_blue"));
	Cvar_Set("ui_hilt2_color_green", Cvar_VariableString("g_hilt2_color_green"));
}

static void UI_ResetSaberCvars()
{
	Cvar_Set("g_saber_type", "single");
	Cvar_Set("g_saber", "single_1");
	Cvar_Set("g_saber2", "");

	Cvar_Set("ui_saber_type", "single");
	Cvar_Set("ui_saber", "single_1");
	Cvar_Set("ui_saber2", "");
}

extern qboolean ItemParse_asset_model_go(itemDef_t* item, const char* name);
extern qboolean ItemParse_model_g2skin_go(itemDef_t* item, const char* skinName);

static void UI_UpdateCharacterSkin()
{
	char skin[MAX_QPATH];
#else
void UI_UpdateCharacterSkin(void)
{
	char skin[MAX_QPATH] = { 0 };
	char model[MAX_QPATH] = { 0 };
	char head[MAX_QPATH] = { 0 };
	char torso[MAX_QPATH] = { 0 };
	char legs[MAX_QPATH] = { 0 };
#endif

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	itemDef_t* item = Menu_FindItemByName(menu, "character");

#ifndef SP_GAME
	if (!item && UI_InDatapad())
	{
		return; // (a page of the datapad without the figure)
	}
#endif

	if (!item)
	{
		Com_Error(ERR_FATAL, "UI_UpdateCharacterSkin: Could not find item (character) in menu (%s)", menu->window.name);
	}

#ifdef SP_GAME
	Com_sprintf(skin, sizeof skin, "models/players/%s/|%s|%s|%s",
		Cvar_VariableString("ui_char_model"),
		Cvar_VariableString("ui_char_skin_head"),
		Cvar_VariableString("ui_char_skin_torso"),
		Cvar_VariableString("ui_char_skin_legs")
	);

	ItemParse_model_g2skin_go(item, skin);
}

static void UI_UpdateCharacter(const qboolean changedModel)
{
	char modelPath[MAX_QPATH];
#else
	trap->Cvar_VariableStringBuffer("ui_char_model", model, sizeof model);
	trap->Cvar_VariableStringBuffer("ui_char_skin_head", head, sizeof head);
	trap->Cvar_VariableStringBuffer("ui_char_skin_torso", torso, sizeof torso);
	trap->Cvar_VariableStringBuffer("ui_char_skin_legs", legs, sizeof legs);

	Com_sprintf(skin, sizeof skin, "models/players/%s/|%s|%s|%s",
		model,
		head,
		torso,
		legs
	);

	ItemParse_model_g2skin_go(item, skin);
}

static void UI_UpdateCharacter(qboolean changedModel)
{
	char modelPath[MAX_QPATH] = { 0 };
	int animRunLength = 0;
#endif

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	itemDef_t* item = Menu_FindItemByName(menu, "character");

#ifndef SP_GAME
	if (!item && UI_InDatapad())
	{
		return; // (a page of the datapad without the figure)
	}
#endif

	if (!item)
	{
		Com_Error(ERR_FATAL, "UI_UpdateCharacter: Could not find item (character) in menu (%s)", menu->window.name);
	}

	ItemParse_model_g2anim_go(item, ui_char_anim.string);

#ifdef SP_GAME
	Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm", Cvar_VariableString("ui_char_model"));
	ItemParse_asset_model_go(item, modelPath);
#else
	Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm",
		UI_Cvar_VariableString("ui_char_model"));
	ItemParse_asset_model_go(item, modelPath, &animRunLength);
#endif

	if (changedModel)
	{
		//set all skins to first skin since we don't know you always have all skins
		//FIXME: could try to keep the same spot in each list as you swtich models
		UI_FeederSelection(FEEDER_PLAYER_SKIN_HEAD, 0, item); //fixme, this is not really the right item!!
		UI_FeederSelection(FEEDER_PLAYER_SKIN_TORSO, 0, item);
		UI_FeederSelection(FEEDER_PLAYER_SKIN_LEGS, 0, item);
		UI_FeederSelection(FEEDER_COLORCHOICES, 0, item);
	}
	UI_UpdateCharacterSkin();
}

#ifdef SP_GAME
void UI_UpdateSaberType()
{
	char sType[MAX_QPATH];
	DC->getCVarString("ui_saber_type", sType, sizeof sType);
#else
static void UI_UpdateSaberType(void)
{
	char sType[MAX_QPATH] = { 0 };
	trap->Cvar_VariableStringBuffer("ui_saber_type", sType, sizeof sType);
#endif
	if (Q_stricmp("single", sType) == 0 ||
		Q_stricmp("staff", sType) == 0)
	{
#ifdef SP_GAME
		DC->setCVar("ui_saber2", "");
	}
}

static void UI_UpdateSaberHilt(const qboolean second_saber)
{
	char model[MAX_QPATH];
	char modelPath[MAX_QPATH];
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu (either video or ingame video, I would assume)

	if (!menu)
	{
		return;
	}

	const char* itemName = nullptr;
	const char* saberCvarName = nullptr;
	if (second_saber)
	{
#else
		const menuDef_t* menu = Menu_GetFocused();
		itemDef_t* customButton = menu ? Menu_FindItemByName(menu, "customicon2") : NULL;

		trap->Cvar_Set("ui_saber2", "");
		if (customButton)
		{// the saber builder: no second saber, no gear for it
			customButton->window.flags &= ~WINDOW_VISIBLE;
		}
	}
}

static void UI_UpdateSaberHilt(qboolean second_saber)
{
	char  model[MAX_QPATH] = { 0 };
	char  modelPath[MAX_QPATH] = { 0 };
	char* itemName = NULL;
	char* saberCvarName = NULL;
	int   animRunLength = 0;

	const menuDef_t* menu = Menu_GetFocused();
	if (menu == NULL)
	{
		return;
	}

	if (second_saber == qtrue)
	{
#endif
		itemName = "saber2";
		saberCvarName = "ui_saber2";
	}
	else
	{
		itemName = "saber";
		saberCvarName = "ui_saber";
	}

#ifdef SP_GAME
	itemDef_t* item = Menu_FindItemByName(menu, itemName);

	if (!item)
	{// the saber builder's popup (saber_custom) has the focus - the saber is in the open saber menu under it
		extern menuDef_t Menus[];
		extern int menuCount;
		for (int i = 0; i < menuCount && !item; i++)
		{
			if (&Menus[i] != menu && Menus[i].window.flags & WINDOW_VISIBLE)
			{
				item = Menu_FindItemByName(&Menus[i], itemName);
				if (item)
				{
					menu = &Menus[i];
				}
			}
		}
	}

	if (!item)
	{
		Com_Error(ERR_FATAL, "UI_UpdateSaberHilt: Could not find item (%s) in menu (%s)", itemName, menu->window.name);
	}
	DC->getCVarString(saberCvarName, model, sizeof model);
#else
	itemDef_t* item = UI_FindSaberItem(&menu, itemName);

	if (item == NULL)
	{
#ifndef FINAL_BUILD
		Com_Printf(
			S_COLOR_RED
			"UI_UpdateSaberHilt: Could not find item (%s) in menu (%s)\n",
			itemName,
			menu->window.name
		);
#endif
		return;  // *** FIX: Prevent NULL dereference ***
	}

	// Read saber name from cvar
	trap->Cvar_VariableStringBuffer(saberCvarName, model, sizeof(model));

	// Update UI text
	item->text = model;

	// the saber builder: a built hilt gets valid part skins and its "customise" (gear) button
	{
#endif

	// the saber builder: a built hilt gets valid part skins and its "customise" button
	const qboolean customSaber = UI_CustomSaberSetup(second_saber ? 1 : 0);
	itemDef_t* customButton = Menu_FindItemByName(menu, second_saber ? "customicon2" : "customicon");
	if (customButton)
	{
		if (customSaber)
		{
			customButton->window.flags |= WINDOW_VISIBLE;
		}
		else
		{
			customButton->window.flags &= ~WINDOW_VISIBLE;
		}
	}

#ifdef SP_GAME
	//read this from the sabers.cfg
	if (UI_SaberModelForSaber(model, modelPath))
	{
		char skinPath[MAX_QPATH];
		//successfully found a model
		ItemParse_asset_model_go(item, modelPath); //set the model

		if (UI_CustomSaberSkin(model, skinPath, second_saber ? 1 : 0) || UI_SaberSkinForSaber(model, skinPath))
		{
#else
	}

	// Resolve saber model path
	if (UI_SaberModelForSaber(model, modelPath) == qtrue)
	{
		char skinPath[MAX_QPATH] = { 0 };

		// Load model
		ItemParse_asset_model_go(item, modelPath, &animRunLength);

		// Load skin (if any; a built hilt's parts first)
		if (UI_CustomSaberSkin(model, skinPath, second_saber ? 1 : 0) || UI_SaberSkinForSaber(model, skinPath) == qtrue)
		{
#endif
			ItemParse_model_g2skin_go(item, skinPath); //apply the skin
		}
		else
		{
			ItemParse_model_g2skin_go(item, NULL); //apply the skin
		}
	}
}

#ifdef SP_GAME
char GoToMenu[1024];

/*
=================
Menus_SaveGoToMenu
=================
*/
static void Menus_SaveGoToMenu(const char* menuTo)
{
	memcpy(GoToMenu, menuTo, sizeof GoToMenu);
}

/*
=================
UI_CheckVid1Data
=================
*/
void UI_CheckVid1Data(const char* menu_to, const char* warning_menu_name)
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu (either video or ingame video, I would assume)

	if (!menu)
	{
		Com_Printf(S_COLOR_YELLOW"WARNING: No videoMenu was found. Video data could not be checked\n");
		return;
	}

	const itemDef_t* apply_changes = Menu_FindItemByName(menu, "applyChanges");

	if (!apply_changes)
	{
		//		Menus_CloseAll();
		Menus_OpenByName(menu_to);
		return;
	}

	if (apply_changes->window.flags & WINDOW_VISIBLE) // Is the APPLY CHANGES button active?
	{
		Menus_OpenByName(warning_menu_name); // Give warning
	}
	else
	{
		//		Menus_CloseAll();
		//		Menus_OpenByName(menuTo);
	}
}

/*
=================
UI_ResetDefaults
=================
*/
void UI_ResetDefaults()
{
	ui.Cmd_ExecuteText(EXEC_APPEND, "cvar_restart\n");
	Controls_SetDefaults();
	ui.Cmd_ExecuteText(EXEC_APPEND, "exec SerenityJediEngine2027-SP-default.cfg\n");
	ui.Cmd_ExecuteText(EXEC_APPEND, "vid_restart\n");
}

/*
=======================
UI_SortSaveGames
=======================
*/
static int UI_SortSaveGames(const void* A, const void* B)
{
	const int& a = ((savedata_t*)A)->currentSaveFileDateTime;
	const int& b = ((savedata_t*)B)->currentSaveFileDateTime;

	if (a > b)
	{
		return -1;
	}
	return a < b;
}

/*
=======================
UI_AdjustSaveGameListBox
=======================
*/
// Yeah I could get fired for this... in a world of good and bad, this is bad
// I wish we passed in the menu item to RunScript(), oh well...
void UI_AdjustSaveGameListBox(const int currentLine)
{
	// could be in either the ingame or shell load menu (I know, I know it's bad)
	const menuDef_t* menu = Menus_FindByName("loadgameMenu");

	if (!menu)
	{
		if (ui_com_outcast.integer == 0)
		{
			menu = Menus_FindByName("ingameloadJKAMenu"); //academy version
		}
		else if (ui_com_outcast.integer == 1)
		{
			menu = Menus_FindByName("ingameloadJKOMenu"); //outcast version
		}
		else if (ui_com_outcast.integer == 2)
		{
			menu = Menus_FindByName("ingameloadCRMenu"); //mod version
		}
		else if (ui_com_outcast.integer == 3)
		{
			menu = Menus_FindByName("ingameloadYAVMenu"); //yavIV version
		}
		else if (ui_com_outcast.integer == 4)
		{
			menu = Menus_FindByName("ingameloadDFMenu"); //darkforces version
		}
		else if (ui_com_outcast.integer == 5)
		{
			menu = Menus_FindByName("ingameloadKOTORMenu"); //KOTOR version
		}
		else if (ui_com_outcast.integer == 6)
		{
			menu = Menus_FindByName("ingameloadSUVMenu"); //survival version
		}
		else if (ui_com_outcast.integer == 7)
		{
			menu = Menus_FindByName("ingameloadNINAMenu"); //nina version
		}
		else if (ui_com_outcast.integer == 8)
		{
			menu = Menus_FindByName("ingameloadVENGMenu"); //veng version
		}
		else
		{
			menu = Menus_FindByName("ingameloadMenu"); //default version
		}
	}

	if (menu)
	{
		itemDef_t* item = Menu_FindItemByName(menu, "loadgamelist");
		if (item)
		{
			const auto list_ptr = static_cast<listBoxDef_t*>(item->typeData);
			if (list_ptr)
			{
				list_ptr->cursorPos = currentLine;
			}

			item->cursorPos = currentLine;
		}
	}
}

/*
=================
ReadSaveDirectory
=================
*/
//JLFSAVEGAME MPNOTUSED
/*
===========================
ReadSaveDirectory
- Reads savegame directory and populates s_savedata.
- Fixed MSVC C28183 by safely handling NULL from localtime() and asctime().
===========================
*/
void ReadSaveDirectory(void)
{
	char* holdChar = nullptr;
	int len = 0;
	int fileCnt = 0;

	/* Clear save data */
	memset(s_savedata, 0, sizeof s_savedata);
	s_savegame.saveFileCnt = 0;

	Cvar_Set("ui_gameDesc", "");
	Cvar_Set("ui_SelectionOK", "0");

#ifdef JK2_MODE
	memset(screenShotBuf, 0, (SG_SCR_WIDTH * SG_SCR_HEIGHT * 4));
#endif

	/* Select correct save directory */
	if (ui_com_outcast.integer == 0)
	{
		if (!ui_g_newgameplusJKA.integer)
		{
			fileCnt = ui.FS_GetFileList("Account/Saved-Missions-JediAcademy",
				".sav",
				s_savegame.listBuf,
				LISTBUFSIZE);
		}
		else
		{
			fileCnt = ui.FS_GetFileList("Account/Saved-Missions-JediAcademyplus",
				".sav",
				s_savegame.listBuf,
				LISTBUFSIZE);
		}
	}
	else if (ui_com_outcast.integer == 1)
	{
		if (!ui_g_newgameplusJKO.integer)
		{
			fileCnt = ui.FS_GetFileList("Account/Saved-Missions-JediOutcast",
				".sav",
				s_savegame.listBuf,
				LISTBUFSIZE);
		}
		else
		{
			fileCnt = ui.FS_GetFileList("Account/Saved-Missions-JediOutcastplus",
				".sav",
				s_savegame.listBuf,
				LISTBUFSIZE);
		}
	}
	else if (ui_com_outcast.integer == 2)
	{
		fileCnt = ui.FS_GetFileList("Account/Saved-Missions-JediCreative",
			".sav",
			s_savegame.listBuf,
			LISTBUFSIZE);
	}
	else if (ui_com_outcast.integer == 3)
	{
		fileCnt = ui.FS_GetFileList("Account/Saved-Missions-Yavin4",
			".sav",
			s_savegame.listBuf,
			LISTBUFSIZE);
	}
	else if (ui_com_outcast.integer == 4)
	{
		fileCnt = ui.FS_GetFileList("Account/Saved-Missions-DarkForces",
			".sav",
			s_savegame.listBuf,
			LISTBUFSIZE);
	}
	else if (ui_com_outcast.integer == 5)
	{
		fileCnt = ui.FS_GetFileList("Account/Saved-Missions-Kotor",
			".sav",
			s_savegame.listBuf,
			LISTBUFSIZE);
	}
	else if (ui_com_outcast.integer == 6)
	{
		fileCnt = ui.FS_GetFileList("Account/Saved-Missions-Survival",
			".sav",
			s_savegame.listBuf,
			LISTBUFSIZE);
	}
	else if (ui_com_outcast.integer == 7)
	{
		fileCnt = ui.FS_GetFileList("Account/Saved-Missions-Nina",
			".sav",
			s_savegame.listBuf,
			LISTBUFSIZE);
	}
	else if (ui_com_outcast.integer == 8)
	{
		fileCnt = ui.FS_GetFileList("Account/Saved-Missions-Veng",
			".sav",
			s_savegame.listBuf,
			LISTBUFSIZE);
	}
	else
	{
		if (!ui_g_newgameplusJKA.integer)
		{
			fileCnt = ui.FS_GetFileList("Account/Saved-Missions-JediAcademy",
				".sav",
				s_savegame.listBuf,
				LISTBUFSIZE);
		}
		else
		{
			fileCnt = ui.FS_GetFileList("Account/Saved-Missions-JediAcademyplus",
				".sav",
				s_savegame.listBuf,
				LISTBUFSIZE);
		}
	}

	Cvar_Set("ui_ResumeOK", "0");

	holdChar = s_savegame.listBuf;

	for (int i = 0; i < fileCnt; i++)
	{
		len = strlen(holdChar);

		/* Strip extension safely */
		if (len >= 4)
		{
			holdChar[len - 4] = '\0';
		}

		if (Q_stricmp("current", holdChar) != 0)
		{
			time_t result = 0;

			if (Q_stricmp("auto", holdChar) == 0)
			{
				Cvar_Set("ui_ResumeOK", "1");
			}
			else
			{
				/* Validate savegame and extract metadata */
				result = ui.SG_GetSaveGameComment(
					holdChar,
					s_savedata[s_savegame.saveFileCnt].currentSaveFileComments,
					s_savedata[s_savegame.saveFileCnt].currentSaveFileMap);

				if (result != 0)
				{
					s_savedata[s_savegame.saveFileCnt].currentSaveFileName = holdChar;
					s_savedata[s_savegame.saveFileCnt].currentSaveFileDateTime = result;

					/* Safe localtime() */
					const tm* localTime = localtime(&result);

					if (localTime)
					{
						/* Safe asctime() */
						const char* asc = asctime(localTime);

						if (asc)
						{
							strcpy(s_savedata[s_savegame.saveFileCnt].currentSaveFileDateTimeString, asc);
						}
						else
						{
							/* Fallback if asctime() fails */
							strcpy(s_savedata[s_savegame.saveFileCnt].currentSaveFileDateTimeString,
								"Unknown Date\n");
						}
					}
					else
					{
						/* Fallback if localtime() fails */
						strcpy(s_savedata[s_savegame.saveFileCnt].currentSaveFileDateTimeString,
							"Unknown Date\n");
					}

					s_savegame.saveFileCnt++;

					if (s_savegame.saveFileCnt == MAX_SAVELOADFILES)
					{
						break;
					}
				}
			}
		}

		holdChar += len + 1;
	}

	qsort(s_savedata,
		s_savegame.saveFileCnt,
		sizeof(savedata_t),
		UI_SortSaveGames);
}
#else
static void UI_ReadableSize(char* buf, int bufsize, int value)
{
	if (value > 1024 * 1024 * 1024)
	{
		// gigs
		Com_sprintf(buf, bufsize, "%d", value / (1024 * 1024 * 1024));
		Com_sprintf(buf + strlen(buf), bufsize - strlen(buf), ".%02d GB",
			value % (1024 * 1024 * 1024) * 100 / (1024 * 1024 * 1024));
	}
	else if (value > 1024 * 1024)
	{
		// megs
		Com_sprintf(buf, bufsize, "%d", value / (1024 * 1024));
		Com_sprintf(buf + strlen(buf), bufsize - strlen(buf), ".%02d MB",
			value % (1024 * 1024) * 100 / (1024 * 1024));
	}
	else if (value > 1024)
	{
		// kilos
		Com_sprintf(buf, bufsize, "%d KB", value / 1024);
	}
	else
	{
		// bytes
		Com_sprintf(buf, bufsize, "%d bytes", value);
	}
}

// Assumes time is in msec
static void UI_PrintTime(char* buf, int bufsize, int time)
{
	time /= 1000; // change to seconds

	if (time > 3600)
	{
		// in the hours range
		Com_sprintf(buf, bufsize, "%d hr %2d min", time / 3600, time % 3600 / 60);
	}
	else if (time > 60)
	{
		// mins
		Com_sprintf(buf, bufsize, "%2d min %2d sec", time / 60, time % 60);
	}
	else
	{
		// secs
		Com_sprintf(buf, bufsize, "%2d sec", time);
	}
}

void Text_PaintCenter(float x, float y, float scale, vec4_t color, const char* text, float adjust, int i_menu_font)
{
	const int len = Text_Width(text, scale, i_menu_font);

	const float halfLen = (float)len * 0.5f;

	Text_Paint(
		x - halfLen,
		y,
		scale,
		color,
		text,
		0,
		0,
		ITEM_TEXTSTYLE_SHADOWEDMORE,
		i_menu_font
	);
}

static void UI_DisplayDownloadInfo(const char* downloadName, float centerPoint, float yStart, float scale,
	int i_menu_font)
{
	char sDownLoading[256] = { 0 };
	char sEstimatedTimeLeft[256] = { 0 };
	char sTransferRate[256] = { 0 };
	char sOf[20] = { 0 };
	char sCopied[256] = { 0 };
	char sSec[20] = { 0 };
	char dlSizeBuf[64] = { 0 }, totalSizeBuf[64] = { 0 };

	const vec4_t colorLtGreyAlpha = { 0, 0, 0, .5 };

	UI_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, colorLtGreyAlpha);

	const char* s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 0); // "Downloading:"
	Q_strncpyz(sDownLoading, s ? s : "", sizeof sDownLoading);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 1); // "Estimated time left:"
	Q_strncpyz(sEstimatedTimeLeft, s ? s : "", sizeof sEstimatedTimeLeft);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 2); // "Transfer rate:"
	Q_strncpyz(sTransferRate, s ? s : "", sizeof sTransferRate);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 3); // "of"
	Q_strncpyz(sOf, s ? s : "", sizeof sOf);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 4); // "copied"
	Q_strncpyz(sCopied, s ? s : "", sizeof sCopied);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 5); // "sec."
	Q_strncpyz(sSec, s ? s : "", sizeof sSec);

	const int downloadSize = trap->Cvar_VariableValue("cl_downloadSize");
	const int downloadCount = trap->Cvar_VariableValue("cl_downloadCount");
	const int downloadTime = trap->Cvar_VariableValue("cl_downloadTime");

	const int leftWidth = 320;

	UI_SetColor(colorWhite);

	Text_PaintCenter(centerPoint, yStart + 112, scale, colorWhite, sDownLoading, 0, i_menu_font);
	Text_PaintCenter(centerPoint, yStart + 192, scale, colorWhite, sEstimatedTimeLeft, 0, i_menu_font);
	Text_PaintCenter(centerPoint, yStart + 248, scale, colorWhite, sTransferRate, 0, i_menu_font);

	if (downloadSize > 0)
	{
		s = va("%s (%d%%)", downloadName, (int)((float)downloadCount * 100.0f / downloadSize));
	}
	else
	{
		s = downloadName;
	}

	Text_PaintCenter(centerPoint, yStart + 136, scale, colorWhite, s, 0, i_menu_font);

	UI_ReadableSize(dlSizeBuf, sizeof dlSizeBuf, downloadCount);
	UI_ReadableSize(totalSizeBuf, sizeof totalSizeBuf, downloadSize);

	if (downloadCount < 4096 || !downloadTime)
	{
		Text_PaintCenter(leftWidth, yStart + 216, scale, colorWhite, "estimating", 0, i_menu_font);
		Text_PaintCenter(leftWidth, yStart + 160, scale, colorWhite,
			va("(%s %s %s %s)", dlSizeBuf, sOf, totalSizeBuf, sCopied), 0, i_menu_font);
	}
	else
	{
		int xferRate = 0;
		char xferRateBuf[64] = { 0 };
		if ((uiInfo.uiDC.realTime - downloadTime) / 1000)
		{
			xferRate = downloadCount / ((uiInfo.uiDC.realTime - downloadTime) / 1000);
		}
		else
		{
			xferRate = 0;
		}
		UI_ReadableSize(xferRateBuf, sizeof xferRateBuf, xferRate);

		// Extrapolate estimated completion time
		if (downloadSize && xferRate)
		{
			char dlTimeBuf[64] = { 0 };
			const int n = downloadSize / xferRate; // estimated time for entire d/l in secs

			// We do it in K (/1024) because we'd overflow around 4MB
			UI_PrintTime(dlTimeBuf, sizeof dlTimeBuf,
				(n - downloadCount / 1024 * n / (downloadSize / 1024)) * 1000);

			Text_PaintCenter(leftWidth, yStart + 216, scale, colorWhite, dlTimeBuf, 0, i_menu_font);
			Text_PaintCenter(leftWidth, yStart + 160, scale, colorWhite,
				va("(%s %s %s %s)", dlSizeBuf, sOf, totalSizeBuf, sCopied), 0, i_menu_font);
		}
		else
		{
			Text_PaintCenter(leftWidth, yStart + 216, scale, colorWhite, "estimating", 0, i_menu_font);
			if (downloadSize)
			{
				Text_PaintCenter(leftWidth, yStart + 160, scale, colorWhite,
					va("(%s %s %s %s)", dlSizeBuf, sOf, totalSizeBuf, sCopied), 0, i_menu_font);
			}
			else
			{
				Text_PaintCenter(leftWidth, yStart + 160, scale, colorWhite, va("(%s %s)", dlSizeBuf, sCopied), 0,
					i_menu_font);
			}
		}

		if (xferRate)
		{
			Text_PaintCenter(leftWidth, yStart + 272, scale, colorWhite, va("%s/%s", xferRateBuf, sSec), 0,
				i_menu_font);
		}
	}
}

/*
========================
UI_DrawConnectScreen

This will also be overlaid on the cgame info screen during loading
to prevent it from blinking away too rapidly on local or lan games.
========================
*/
static void UI_DrawConnectScreen(qboolean overlay)
{
	const char* s = NULL;
	uiClientState_t cstate = { 0 };
	char info[MAX_INFO_VALUE] = { 0 };
	float centerPoint = 0.0f, yStart = 0.0f, scale = 0.0f;

	char sStringEdTemp[256] = { 0 };

	menuDef_t* menu = Menus_FindByName("Connect");

	if (!overlay && menu)
	{
		Menu_Paint(menu, qtrue);
	}

	if (!overlay)
	{
		centerPoint = 320;
		yStart = 130;
		scale = 1.0f; // -ste
	}
	else
	{
		centerPoint = 320;
		yStart = 32;
		scale = 1.0f; // -ste
		return;
	}

	// see what information we should display
	trap->GetClientState(&cstate);

	info[0] = '\0';
	if (trap->GetConfigString(CS_SERVERINFO, info, sizeof info))
	{
		trap->SE_GetStringTextString("MENUS_LOADING_MAPNAME", sStringEdTemp, sizeof sStringEdTemp);
		Text_PaintCenter(centerPoint, yStart, scale, colorWhite,
			va(/*"Loading %s"*/sStringEdTemp, Info_ValueForKey(info, "mapname")), 0, FONT_SMALL2);
	}

	if (!Q_stricmp(cstate.servername, "localhost"))
	{
		trap->SE_GetStringTextString("MENUS_STARTING_UP", sStringEdTemp, sizeof sStringEdTemp);
		Text_PaintCenter(centerPoint, yStart + 48, scale, colorWhite, sStringEdTemp, ITEM_TEXTSTYLE_SHADOWEDMORE,
			FONT_SMALL2);
	}
	else
	{
		char text[256] = { 0 };
		trap->SE_GetStringTextString("MENUS_CONNECTING_TO", sStringEdTemp, sizeof sStringEdTemp);
		Q_strncpyz(text, va(/*"Connecting to %s"*/sStringEdTemp, cstate.servername), sizeof text);
		Text_PaintCenter(centerPoint, yStart + 48, scale, colorWhite, text, ITEM_TEXTSTYLE_SHADOWEDMORE,
			FONT_SMALL2);
	}

	// display global MOTD at bottom
	Text_PaintCenter(centerPoint, 425, scale, colorWhite, Info_ValueForKey(cstate.updateInfoString, "motd"), 0,
		FONT_SMALL2);
	// print any server info (server full, bad version, etc)
	if (cstate.connState < CA_CONNECTED)
	{
		Text_PaintCenter(centerPoint, yStart + 176, scale, colorWhite, cstate.messageString, 0, FONT_SMALL2);
	}

	switch (cstate.connState)
	{
	case CA_CONNECTING:
	{
		trap->SE_GetStringTextString("MENUS_AWAITING_CONNECTION", sStringEdTemp, sizeof sStringEdTemp);
		s = va(/*"Awaiting connection...%i"*/sStringEdTemp, cstate.connectPacketCount);
	}
	break;
	case CA_CHALLENGING:
	{
		trap->SE_GetStringTextString("MENUS_AWAITING_CHALLENGE", sStringEdTemp, sizeof sStringEdTemp);
		s = va(/*"Awaiting challenge...%i"*/sStringEdTemp, cstate.connectPacketCount);
	}
	break;
	case CA_CONNECTED:
	{
		char downloadName[MAX_INFO_VALUE] = { 0 };

		trap->Cvar_VariableStringBuffer("cl_downloadName", downloadName, sizeof downloadName);
		if (*downloadName)
		{
			UI_DisplayDownloadInfo(downloadName, centerPoint, yStart, scale, FONT_SMALL2);
			return;
		}
	}
	trap->SE_GetStringTextString("MENUS_AWAITING_GAMESTATE", sStringEdTemp, sizeof sStringEdTemp);
	s = /*"Awaiting gamestate..."*/sStringEdTemp;
	break;
	case CA_LOADING:
		return;
	case CA_PRIMED:
		return;
	default:
		return;
	}

	if (Q_stricmp(cstate.servername, "localhost"))
	{
		Text_PaintCenter(centerPoint, yStart + 80, scale, colorWhite, s, 0, FONT_SMALL2);
	}
	// password required / connection rejected information goes here
}

/*
=================
ArenaServers_StopRefresh
=================
*/
static void UI_StopServerRefresh(void)
{
	if (!uiInfo.serverStatus.refreshActive)
	{
		// not currently refreshing
		return;
	}
	uiInfo.serverStatus.refreshActive = qfalse;
	Com_Printf("%d servers listed in browser with %d players.\n",
		uiInfo.serverStatus.numDisplayServers,
		uiInfo.serverStatus.numPlayersOnServers);
	const int count = trap->LAN_GetServerCount(UI_SourceForLAN());
	if (count - uiInfo.serverStatus.numDisplayServers > 0)
	{
		Com_Printf("%d servers not listed due to filters, packet loss, invalid info, or pings higher than %d\n",
			count - uiInfo.serverStatus.numDisplayServers,
			(int)trap->Cvar_VariableValue("cl_maxPing"));
	}
}

/*
=================
UI_DoServerRefresh
=================
*/
static void UI_DoServerRefresh(void)
{
	qboolean wait = qfalse;

	if (!uiInfo.serverStatus.refreshActive)
	{
		return;
	}
	if (ui_netSource.integer != UIAS_FAVORITES)
	{
		if (ui_netSource.integer == UIAS_LOCAL)
		{
			if (!trap->LAN_GetServerCount(AS_LOCAL))
			{
				wait = qtrue;
			}
		}
		else
		{
			if (trap->LAN_GetServerCount(AS_GLOBAL) < 0)
			{
				wait = qtrue;
			}
		}
	}

	if (uiInfo.uiDC.realTime < uiInfo.serverStatus.refreshtime)
	{
		if (wait)
		{
			return;
		}
	}

	// if still trying to retrieve pings
	if (trap->LAN_UpdateVisiblePings(UI_SourceForLAN()))
	{
		uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime + 1000;
	}
	else if (!wait)
	{
		// get the last servers in the list
		UI_BuildServerDisplayList(2);
		// stop the refresh
		UI_StopServerRefresh();
	}
	//
	UI_BuildServerDisplayList(qfalse);
}

/*
=================
UI_StartServerRefresh
=================
*/
static void UI_StartServerRefresh(qboolean full)
{
	qtime_t q = { 0 };
	trap->RealTime(&q);
	trap->Cvar_Set(va("ui_lastServerRefresh_%i", ui_netSource.integer),
		va("%s-%i, %i @ %i:%02i", GetMonthAbbrevString(q.tm_mon), q.tm_mday, 1900 + q.tm_year, q.tm_hour,
			q.tm_min));

	if (!full)
	{
		UI_UpdatePendingPings();
		return;
	}

	uiInfo.serverStatus.refreshActive = qtrue;
	uiInfo.serverStatus.nextDisplayRefresh = uiInfo.uiDC.realTime + 1000;
	// clear number of displayed servers
	uiInfo.serverStatus.numDisplayServers = 0;
	uiInfo.serverStatus.numPlayersOnServers = 0;
	const int lanSource = UI_SourceForLAN();
	// mark all servers as visible so we store ping updates for them
	trap->LAN_MarkServerVisible(lanSource, -1, qtrue);
	// reset all the pings
	trap->LAN_ResetPings(lanSource);
	//
	if (ui_netSource.integer == UIAS_LOCAL)
	{
		trap->Cmd_ExecuteText(EXEC_NOW, "localservers\n");
		uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime + 1000;
		return;
	}

	uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime + 5000;
	if (ui_netSource.integer >= UIAS_GLOBAL1 && ui_netSource.integer <= UIAS_GLOBAL5)
	{
		char* ptr = UI_Cvar_VariableString("debug_protocol");
		if (strlen(ptr))
		{
			trap->Cmd_ExecuteText(EXEC_NOW, va("globalservers %d %s full empty\n", ui_netSource.integer - 1, ptr));
		}
		else
		{
			trap->Cmd_ExecuteText(EXEC_NOW, va("globalservers %d %d full empty\n", ui_netSource.integer - 1,
				(int)trap->Cvar_VariableValue("protocol")));
		}
	}
}

/*
============
GetModuleAPI
============
*/

uiImport_t* trap = NULL;

Q_EXPORT uiExport_t* QDECL GetModuleAPI(int apiVersion, uiImport_t* import)
{
	static uiExport_t uie = { 0 };

	assert(import);
	trap = import;
	Com_Printf = trap->Print;
	Com_Error = trap->Error;

	memset(&uie, 0, sizeof uie);

	if (apiVersion != UI_API_VERSION)
	{
		trap->Print("Mismatched UI_API_VERSION: expected %i, got %i\n", UI_API_VERSION, apiVersion);
		return NULL;
	}

	uie.Init = UI_Init;
	uie.Shutdown = UI_Shutdown;
	uie.KeyEvent = UI_KeyEvent;
	uie.MouseEvent = UI_MouseEvent;
	uie.Refresh = UI_Refresh;
	uie.IsFullscreen = Menus_AnyFullScreenVisible;
	uie.SetActiveMenu = UI_SetActiveMenu;
	uie.ConsoleCommand = UI_ConsoleCommand;
	uie.DrawConnectScreen = UI_DrawConnectScreen;
	uie.MenuReset = Menu_Reset;

	return &uie;
}

/*
============
vmMain
============
*/

Q_EXPORT intptr_t vmMain(int command, intptr_t arg0, intptr_t arg1, intptr_t arg2, intptr_t arg3, intptr_t arg4,
	intptr_t arg5, intptr_t arg6, intptr_t arg7, intptr_t arg8, intptr_t arg9, intptr_t arg10,
	intptr_t arg11)
{
	switch (command)
	{
	case UI_GETAPIVERSION:
		return UI_LEGACY_API_VERSION;

	case UI_INIT:
		UI_Init(arg0);
		return 0;

	case UI_SHUTDOWN:
		UI_Shutdown();
		return 0;

	case UI_KEY_EVENT:
		UI_KeyEvent(arg0, arg1);
		return 0;

	case UI_MOUSE_EVENT:
		UI_MouseEvent(arg0, arg1);
		return 0;

	case UI_REFRESH:
		UI_Refresh(arg0);
		return 0;

	case UI_IS_FULLSCREEN:
		return Menus_AnyFullScreenVisible();

	case UI_SET_ACTIVE_MENU:
		UI_SetActiveMenu(arg0);
		return 0;

	case UI_CONSOLE_COMMAND:
		return UI_ConsoleCommand(arg0);

	case UI_DRAW_CONNECT_SCREEN:
		UI_DrawConnectScreen(arg0);
		return 0;

	case UI_MENU_RESET:
		Menu_Reset();
		return 0;
	default:;
	}

	return -1;
}
#endif
