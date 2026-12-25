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
//
// string allocation/managment

// leave this at the top of all UI_xxxx files for PCH reasons...
//
#include "server/exe_headers.h"

#include "ui/ui_local.h"

//rww - added for ui ghoul2 models
#define UI_SHARED_CPP

#include "game/anims.h"
#include "cgame/animtable.h"

#include "ui/ui_shared.h"
#include "ui/menudef.h"

#include "qcommon/stringed_ingame.h"

void UI_LoadMenus(const char* menuFile, qboolean reset);
extern void UI_SaberLoadParms();
extern qboolean ui_saber_parms_parsed;
extern void UI_CacheSaberGlowGraphics();

extern vmCvar_t ui_char_color_red;
extern vmCvar_t ui_char_color_green;
extern vmCvar_t ui_char_color_blue;

extern vmCvar_t	ui_char_color_2_red;
extern vmCvar_t	ui_char_color_2_green;
extern vmCvar_t	ui_char_color_2_blue;

extern vmCvar_t    ui_hilt_color_red;
extern vmCvar_t    ui_hilt_color_green;
extern vmCvar_t    ui_hilt_color_blue;

extern vmCvar_t    ui_hilt2_color_red;
extern vmCvar_t    ui_hilt2_color_green;
extern vmCvar_t    ui_hilt2_color_blue;

extern vmCvar_t ui_rgb_saber_red;
extern vmCvar_t ui_rgb_saber_green;
extern vmCvar_t ui_rgb_saber_blue;

extern vmCvar_t ui_rgb_saber2_red;
extern vmCvar_t ui_rgb_saber2_green;
extern vmCvar_t ui_rgb_saber2_blue;

extern vmCvar_t ui_char_model_angle;
extern vmCvar_t ui_com_outcast;
void Menu_HandleMouseMove(menuDef_t* menu, float x, float y);
void* UI_Alloc(int size);
void Controls_GetConfig();
void Fade(int* flags, float* f, const float clamp, int* nextTime, const int offsetTime, const qboolean bFlags, const float fadeAmount);
void Item_Init(itemDef_t* item);
void Item_InitControls(itemDef_t* item);
qboolean Item_Parse(itemDef_t* item);
void Item_RunScript(itemDef_t* item, const char* s);
void Item_SetupKeywordHash();
void Item_Text_AutoWrapped_Paint(itemDef_t* item);
void Item_UpdatePosition(itemDef_t* item);
void Item_ValidateTypeData(itemDef_t* item);
void LerpColor(vec4_t a, vec4_t b, vec4_t c, float t);
itemDef_t* Menu_FindItemByName(const menuDef_t* menu, const char* p);
itemDef_t* Menu_GetMatchingItemByNumber(const menuDef_t* menu, int index, const char* name);
void Menu_Paint(menuDef_t* menu, qboolean forcePaint);
void Menu_SetupKeywordHash();
void Menus_ShowItems(const char* menuName);
qboolean ParseRect(const char** p, rectDef_t* r);
const char* String_Alloc(const char* p);
void ToWindowCoords(float* x, float* y, windowDef_t* window);
void Window_Paint(Window* w, float fadeAmount, float fadeClamp, float fadeCycle);
int Item_ListBox_ThumbDrawPosition(itemDef_t* item);
int Item_ListBox_ThumbPosition(itemDef_t* item);
int Item_ListBox_MaxScroll(itemDef_t* item);
static qboolean Rect_ContainsPoint(const rectDef_t* rect, float x, float y);
static qboolean Item_Paint(itemDef_t* item, const qboolean bDraw);
int Item_TextScroll_ThumbDrawPosition(itemDef_t* item);
static void Item_TextScroll_BuildLines(itemDef_t* item);

//static qboolean debugMode = qfalse;
static qboolean g_waitingForKey = qfalse;
static qboolean g_editingField = qfalse;

static itemDef_t* g_bindItem = nullptr;
static itemDef_t* g_editItem = nullptr;
static itemDef_t* itemCapture = nullptr; // item that has the mouse captured ( if any )

constexpr auto DOUBLE_CLICK_DELAY = 300;
static int lastListBoxClickTime = 0;

static void (*captureFunc)(void* p) = nullptr;
static void* captureData = nullptr;

#ifdef CGAME
#define MEM_POOL_SIZE  (1 * 1024 * 1024) // was 256 * 1024
#else
constexpr auto MEM_POOL_SIZE = 8 * 1024 * 1024;
#endif

constexpr auto SCROLL_TIME_START = 500;
constexpr auto SCROLL_TIME_ADJUST = 150;
constexpr auto SCROLL_TIME_ADJUSTOFFSET = 40;
constexpr auto SCROLL_TIME_FLOOR = 20;

using scrollInfo_t = struct scrollInfo_s
{
#else
//
// string allocation/managment

#ifdef _CGAME
#include "cgame/cg_local.h"
#elif UI_BUILD
#include "ui/ui_local.h"
#endif

#include "ui/ui_shared.h"
#include "game/bg_public.h"
#include "game/anims.h"
#include "ghoul2/G2.h"
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];
extern void UI_UpdateCharacterSkin(void);

const char* HolocronIcons[NUM_FORCE_POWERS] = {
	"gfx/mp/f_icon_lt_heal", //FP_HEAL,
	"gfx/mp/f_icon_levitation", //FP_LEVITATION,
	"gfx/mp/f_icon_speed", //FP_SPEED,
	"gfx/mp/f_icon_push", //FP_PUSH,
	"gfx/mp/f_icon_pull", //FP_PULL,
	"gfx/mp/f_icon_lt_telepathy", //FP_TELEPATHY,
	"gfx/mp/f_icon_dk_grip", //FP_GRIP,
	"gfx/mp/f_icon_dk_l1", //FP_LIGHTNING,
	"gfx/mp/f_icon_dk_rage", //FP_RAGE,
	"gfx/mp/f_icon_lt_protect", //FP_PROTECT,
	"gfx/mp/f_icon_lt_absorb", //FP_ABSORB,
	"gfx/mp/f_icon_lt_healother", //FP_TEAM_HEAL,
	"gfx/mp/f_icon_dk_forceother", //FP_TEAM_FORCE,
	"gfx/mp/f_icon_dk_drain", //FP_DRAIN,
	"gfx/mp/f_icon_sight", //FP_SEE,
	"gfx/mp/f_icon_saber_attack", //FP_SABER_OFFENSE,
	"gfx/mp/f_icon_saber_defend", //FP_SABER_DEFENSE,
	"gfx/mp/f_icon_saber_throw", //FP_SABERTHROW
	"gfx/mp/f_icon_lt_stasis", //FP_STASIS
	"gfx/mp/f_icon_dk_destruction", //FP_DESTRUCTION
	"gfx/mp/f_icon_lt_grasp", //FP_GRASP
	"gfx/mp/f_icon_repulse", //FP_REPULSE
	"gfx/mp/f_icon_lt_lightning_strike", //FP_LIGHTNING_STRIKE
	"gfx/mp/f_icon_dk_fear", //FP_FEAR
	"gfx/mp/f_icon_dk_deadlysight", //FP_DEADLYSIGHT
	"gfx/mp/f_icon_lt_blast", //FP_BLAST
	"gfx/mp/f_icon_dk_insanity", //FP_INSANITY
	"gfx/mp/f_icon_lt_blinding", //FP_BLINDING
	"gfx/mp/f_icon_dk_stasis", //FP_DARK_STASIS
	"gfx/mp/f_icon_lt_sjeprojection" //FP_PROJECTION (SJE's own icon)
};

#define SCROLL_TIME_START					500
#define SCROLL_TIME_ADJUST					150
#define SCROLL_TIME_ADJUSTOFFSET			40
#define SCROLL_TIME_FLOOR					20

typedef struct scrollInfo_s
{
#endif
	int nextScrollTime;
	int nextAdjustTime;
	int adjustValue;
	int scrollKey;
	float xStart;
	float yStart;
	itemDef_t* item;
	qboolean scrollDir;
#ifdef SP_GAME
};

static scrollInfo_t scrollInfo;

static char memoryPool[MEM_POOL_SIZE];
static int allocPoint, outOfMemory;

displayContextDef_t* DC = nullptr;
#else
} scrollInfo_t;

#ifdef UI_BUILD // Defined in ui_main.c, not in the namespace
// Some extern functions hoisted from the middle of this file to get all the non-cgame,
// non-namespace stuff together
extern void UI_SaberDrawBlades(itemDef_t* item, vec3_t origin, vec3_t angles);

extern void UI_SaberLoadParms(void);
extern qboolean ui_saber_parms_parsed;
extern void UI_CacheSaberGlowGraphics(void);
#endif //

qboolean Item_SetFocus(itemDef_t* item, float x, float y);

static scrollInfo_t scrollInfo;

static void (*captureFunc)(void* p) = NULL;
static void* captureData = NULL;
static itemDef_t* itemCapture = NULL; // item that has the mouse captured ( if any )

displayContextDef_t* DC = NULL;

static qboolean g_waitingForKey = qfalse;
static qboolean g_editingField = qfalse;

static itemDef_t* g_bindItem = NULL;
static itemDef_t* g_editItem = NULL;
#endif

menuDef_t Menus[MAX_MENUS]; // defined menus
int menuCount = 0; // how many

menuDef_t* menuStack[MAX_OPEN_MENUS];
int openMenuCount = 0;

#ifdef SP_GAME
static int strPoolIndex = 0;
static char strPool[STRING_POOL_SIZE];

using stringDef_t = struct stringDef_s
{
	stringDef_s* next;
	const char* str;
};

constexpr auto HASH_TABLE_SIZE = 2048;

static int strHandleCount = 0;
static stringDef_t* strHandle[HASH_TABLE_SIZE];

using itemFlagsDef_t = struct itemFlagsDef_s
{
	const char* string;
	int value;
};
#else
static qboolean debugMode = qfalse;

#define DOUBLE_CLICK_DELAY 300
static int lastListBoxClickTime = 0;

void Item_RunScript(itemDef_t* item, const char* s);
void Item_SetupKeywordHash(void);
void Menu_SetupKeywordHash(void);
int BindingIDFromName(const char* name);
qboolean Item_Bind_HandleKey(itemDef_t* item, int key, qboolean down);
itemDef_t* Menu_SetPrevCursorItem(menuDef_t* menu);
itemDef_t* Menu_SetNextCursorItem(menuDef_t* menu);
static qboolean Menu_OverActiveItem(menuDef_t* menu, float x, float y);
static void Item_TextScroll_BuildLines(itemDef_t* item);
void Menu_SetItemText(const menuDef_t* menu, const char* itemName, const char* text);
extern qboolean ItemParse_asset_model_go(itemDef_t* item, const char* name, int* runTimeLength);
extern qboolean ItemParse_model_g2anim_go(itemDef_t* item, const char* animName);

#ifdef _CGAME
#define MEM_POOL_SIZE  (1 * 1024 * 1024) // was 256 * 1024
#else
#define MEM_POOL_SIZE  (8 * 1024 * 1024)
#endif

static char memoryPool[MEM_POOL_SIZE];
static int allocPoint;
static qboolean outOfMemory;

typedef struct itemFlagsDef_s
{
	const char* string;
	int value;
} itemFlagsDef_t;
#endif

itemFlagsDef_t itemFlags[] = {
	{ "WINDOW_INACTIVE", WINDOW_INACTIVE },
	{ NULL, 0 }
};

#ifdef SP_GAME
const char* styles[] = {
	"WINDOW_STYLE_EMPTY",
	"WINDOW_STYLE_FILLED",
	"WINDOW_STYLE_GRADIENT",
	"WINDOW_STYLE_SHADER",
	"WINDOW_STYLE_TEAMCOLOR",
	"WINDOW_STYLE_CINEMATIC",
	nullptr
};

const char* types[] = {
	"ITEM_TYPE_TEXT",
	"ITEM_TYPE_BUTTON",
	"ITEM_TYPE_RADIOBUTTON",
	"ITEM_TYPE_CHECKBOX",
	"ITEM_TYPE_EDITFIELD",
	"ITEM_TYPE_COMBO",
	"ITEM_TYPE_LISTBOX",
	"ITEM_TYPE_MODEL",
	"ITEM_TYPE_OWNERDRAW",
	"ITEM_TYPE_NUMERICFIELD",
	"ITEM_TYPE_SLIDER",
	"ITEM_TYPE_YESNO",
	"ITEM_TYPE_MULTI",
	"ITEM_TYPE_BIND",
	"ITEM_TYPE_TEXTSCROLL",
	"ITEM_TYPE_INTSLIDER",
	"ITEM_TYPE_SLIDER_ROTATE",
	"ITEM_TYPE_MODEL_ITEM",
	nullptr
};

const char* alignment[] = {
	"ITEM_ALIGN_LEFT",
	"ITEM_ALIGN_CENTER",
	"ITEM_ALIGN_RIGHT",
	nullptr
};
#else
extern int MenuFontToHandle(int i_menu_font);

qboolean UI_OutOfMemory(void)
{
	return outOfMemory;
}

#define HASH_TABLE_SIZE 2048
#endif

/*
==================
Init_Display

Initializes the display with a structure to all the drawing routines
 ==================
*/
void Init_Display(displayContextDef_t* dc)
{
	DC = dc;
}

/*
==================
Window_Init

Initializes a window structure ( windowDef_t ) with defaults

==================
*/
#ifdef SP_GAME
static void Window_Init(Window* w)
{
#else
static void Window_Init(windowDef_t* w)
{
#endif
	memset(w, 0, sizeof(windowDef_t));
	w->borderSize = 1;
	w->foreColor[0] = w->foreColor[1] = w->foreColor[2] = w->foreColor[3] = 1.0;
	w->cinematic = -1;
}

/*
=================
PC_SourceError
=================
*/
#ifdef SP_GAME
static void PC_SourceError(int handle, char* format, ...)
{
	char filename[128]{};
	va_list argptr;
#else
static void PC_SourceError(const int handle, char* format, ...)
{
	int line = 0;
	char filename[128] = { 0 };
	va_list argptr = { 0 };
#endif
	static char string[4096];

	va_start(argptr, format);
	Q_vsnprintf(string, sizeof string, format, argptr);
	va_end(argptr);

	filename[0] = '\0';
#ifdef SP_GAME
	constexpr int line = 0;
#else
	line = 0;
	trap->PC_SourceFileAndLine(handle, filename, &line);
#endif

	Com_Printf(S_COLOR_RED "ERROR: %s, line %d: %s\n", filename, line, string);
}

#ifdef SP_GAME
/*
=================
PC_ParseStringMem
=================
*/
qboolean PC_ParseStringMem(const char** out)
{
	const char* temp = nullptr;

	if (PC_ParseString(&temp))
	{
		return qfalse;
	}

	*out = String_Alloc(temp);

	return qtrue;
}

/*
=================
PC_ParseRect
=================
*/
static qboolean PC_ParseRect(rectDef_t* r)
{
	if (!PC_ParseFloat(&r->x))
	{
		if (!PC_ParseFloat(&r->y))
		{
			if (!PC_ParseFloat(&r->w))
			{
				if (!PC_ParseFloat(&r->h))
				{
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

/*
=================
PC_Script_Parse
=================
*/
qboolean PC_Script_Parse(const char** out)
{
	char script[4096]{};

	script[0] = 0;
	// scripts start with { and have ; separated command lists.. commands are command, arg..
	// basically we want everything between the { } as it will be interpreted at run time

	char* token2 = PC_ParseExt();
	if (!token2)
	{
		return qfalse;
	}

	if (*token2 != '{')
	{
		return qfalse;
	}

	while (true)
	{
		token2 = PC_ParseExt();
		if (!token2)
		{
			return qfalse;
		}

		if (*token2 == '}') // End of the script?
		{
			*out = String_Alloc(script);
			return qtrue;
		}

		if (*(token2 + 1) != '\0')
		{
			Q_strcat(script, sizeof script, va("\"%s\"", token2));
		}
		else
		{
			Q_strcat(script, sizeof script, token2);
		}
		Q_strcat(script, sizeof script, " ");
	}
}

//--------------------------------------------------------------------------------------------
//	Menu Keyword Parse functions
//--------------------------------------------------------------------------------------------

/*
=================
MenuParse_font
=================
*/
static qboolean MenuParse_font(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (!PC_ParseStringMem(&menu->font))
	{
#else
static void PC_Script_GluePaths(char* s);
const char* String_Alloc(const char* p);

qboolean PC_Script_Parse(const int handle, const char** out)
{
	char script[2048] = { 0 };
	pc_token_t token = { 0 };

	script[0] = 0;
	// scripts start with { and have ; separated command lists.. commands are command, arg..
	// basically we want everything between the { } as it will be interpreted at run time

	if (!trap->PC_ReadToken(handle, &token))
		return qfalse;
	if (Q_stricmp(token.string, "{") != 0)
	{
		return qfalse;
	}

	while (1)
	{
		if (!trap->PC_ReadToken(handle, &token))
			return qfalse;

		if (Q_stricmp(token.string, "}") == 0)
		{
			PC_Script_GluePaths(script);
			*out = String_Alloc(script);
			return qtrue;
		}

		// the precompiler reads "-204" as "-" and "204": put negative numbers back together (as SP reads them),
		// else e.g. "transition2 character -204 114 900 1000" runs as "0 204 114 900"
		if (token.string[0] == '-' && token.string[1] == '\0')
		{
			if (!trap->PC_ReadToken(handle, &token))
				return qfalse;

			if (token.type == TT_NUMBER)
			{
				Q_strcat(script, 2048, va("\"-%s\" ", token.string));
				continue;
			}

			Q_strcat(script, 2048, "- ");

			if (Q_stricmp(token.string, "}") == 0)
			{
				PC_Script_GluePaths(script);
				*out = String_Alloc(script);
				return qtrue;
			}
		}

		if (token.string[1] != '\0')
		{
			Q_strcat(script, 2048, va("\"%s\"", token.string));
		}
		else
		{
			Q_strcat(script, 2048, token.string);
		}
		Q_strcat(script, 2048, " ");
	}
}
qboolean PC_String_Parse(const int handle, const char** out);

/*
===============
Menu Keyword Parse functions
===============
*/

static qboolean MenuParse_font(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (!PC_String_Parse(handle, &menu->font))
	{
#endif
		return qfalse;
	}

	if (!DC->Assets.fontRegistered)
	{
#ifdef SP_GAME
		DC->Assets.qhMediumFont = DC->registerFont(menu->font);
#else
		//DC->registerFont(menu->font, 48, &DC->Assets.textFont);
		DC->Assets.qhMediumFont = DC->RegisterFont(menu->font);
#endif
		DC->Assets.fontRegistered = qtrue;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_name
=================
*/
static qboolean MenuParse_name(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (!PC_ParseStringMem((const char**)&menu->window.name))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_fullscreen
=================
*/

static qboolean MenuParse_fullscreen(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt((int*)&menu->fullScreen))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_rect
=================
*/

static qboolean MenuParse_rect(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (!PC_ParseRect(&menu->window.rect))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_style
=================
*/
static qboolean MenuParse_style(itemDef_t* item)
{
	const char* tempStr = nullptr;
	const auto menu = (menuDef_t*)item;

	if (PC_ParseString(&tempStr))
	{
		return qfalse;
	}

	int i = 0;
	while (styles[i])
	{
		if (Q_stricmp(tempStr, styles[i]) == 0)
		{
			menu->window.style = i;
			break;
		}
		i++;
	}

	if (styles[i] == nullptr)
	{
		PC_ParseWarning(va("Unknown menu style value '%s'", tempStr));
	}
	return qtrue;
}

/*
=================
MenuParse_visible
=================
*/
static qboolean MenuParse_visible(itemDef_t* item)
{
	int i = 0;
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt(&i))
	{
#else
static qboolean MenuParse_name(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (!PC_String_Parse(handle, &menu->window.name))
	{
		return qfalse;
	}
	if (Q_stricmp(menu->window.name, "main") == 0)
	{
		// default main as having focus
		//menu->window.flags |= WINDOW_HASFOCUS;
	}
	return qtrue;
}
qboolean PC_Int_Parse(const int handle, int* i);

static qboolean MenuParse_fullscreen(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	byteAlias_t fullscreen = { 0 };
	if (!PC_Int_Parse(handle, &fullscreen.i))
	{
		return qfalse;
	}
	// ReSharper disable once CppObjectMemberMightNotBeInitialized
	menu->fullScreen = fullscreen.qb;
	return qtrue;
}
qboolean PC_Rect_Parse(const int handle, rectDef_t* r);

static qboolean MenuParse_rect(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (!PC_Rect_Parse(handle, &menu->window.rect))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_style
=================
*/
static qboolean MenuParse_style(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Int_Parse(handle, &menu->window.style))
	{
		Com_Printf(S_COLOR_YELLOW "Unknown menu style value\n");
		return qfalse;
	}

	return qtrue;
}

static qboolean MenuParse_visible(itemDef_t* item, const int handle)
{
	int i = 0;
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Int_Parse(handle, &i))
	{
#endif
		return qfalse;
	}

	if (i)
	{
		menu->window.flags |= WINDOW_VISIBLE;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_ignoreescape
=================
*/
static qboolean MenuParse_ignoreescape(itemDef_t* item)
{
	int i = 0;
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt(&i))
	{
		return qfalse;
	}

	if (i)
	{
		menu->window.flags |= WINDOW_IGNORE_ESCAPE;
	}
	return qtrue;
}

/*
=================
MenuParse_onOpen
=================
*/
static qboolean MenuParse_onOpen(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (!PC_Script_Parse(&menu->onOpen))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_onClose
=================
*/
static qboolean MenuParse_onClose(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (!PC_Script_Parse(&menu->onClose))
	{
		return qfalse;
	}
	return qtrue;
}

//JLFACCEPT MPMOVED
/*
=================
MenuParse_onAccept
=================
*/
static qboolean MenuParse_onAccept(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (!PC_Script_Parse(&menu->onAccept))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_onESC
=================
*/
static qboolean MenuParse_onESC(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (!PC_Script_Parse(&menu->onESC))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_border
=================
*/
static qboolean MenuParse_border(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt(&menu->window.border))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_borderSize
=================
*/
static qboolean MenuParse_borderSize(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseFloat(&menu->window.borderSize))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_backcolor
=================
*/
static qboolean MenuParse_backcolor(itemDef_t* item)
{
	float f = 0.0f;
	const auto menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (PC_ParseFloat(&f))
		{
#else
static qboolean MenuParse_onOpen(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (!PC_Script_Parse(handle, &menu->onOpen))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MenuParse_onClose(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (!PC_Script_Parse(handle, &menu->onClose))
	{
		return qfalse;
	}
	return qtrue;
}

//JLFACCEPT MPMOVED
/*
=================
MenuParse_onAccept
=================
*/
static qboolean MenuParse_onAccept(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Script_Parse(handle, &menu->onAccept))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MenuParse_onESC(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (!PC_Script_Parse(handle, &menu->onESC))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MenuParse_border(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (!PC_Int_Parse(handle, &menu->window.border))
	{
		return qfalse;
	}
	return qtrue;
}
qboolean PC_Float_Parse(const int handle, float* f);

static qboolean MenuParse_borderSize(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (!PC_Float_Parse(handle, &menu->window.borderSize))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MenuParse_backcolor(itemDef_t* item, const int handle)
{
	float f = 0.0f;
	menuDef_t* menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
#endif
			return qfalse;
		}
		menu->window.backColor[i] = f;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_forecolor
=================
*/
static qboolean MenuParse_forecolor(itemDef_t* item)
{
	float f = 0.0f;
	const auto menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (PC_ParseFloat(&f))
		{
#else
static qboolean MenuParse_forecolor(itemDef_t* item, const int handle)
{
	float f = 0.0f;
	menuDef_t* menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
#endif
			return qfalse;
		}
		if (f < 0)
		{
			//special case for player color
			menu->window.flags |= WINDOW_PLAYERCOLOR;
			return qtrue;
		}
		menu->window.foreColor[i] = f;
		menu->window.flags |= WINDOW_FORECOLORSET;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_bordercolor
=================
*/
static qboolean MenuParse_bordercolor(itemDef_t* item)
{
	float f = 0.0f;
	const auto menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (PC_ParseFloat(&f))
		{
#else
static qboolean MenuParse_bordercolor(itemDef_t* item, const int handle)
{
	float f = 0.0f;
	menuDef_t* menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
#endif
			return qfalse;
		}
		menu->window.borderColor[i] = f;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_focuscolor
=================
*/
static qboolean MenuParse_focuscolor(itemDef_t* item)
{
	float f = 0.0f;
	const auto menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (PC_ParseFloat(&f))
		{
#else
static qboolean MenuParse_focuscolor(itemDef_t* item, const int handle)
{
	float f = 0.0f;
	menuDef_t* menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
#endif
			return qfalse;
		}
		menu->focusColor[i] = f;
	}
	return qtrue;
}

/*
=================
MenuParse_focuscolor
=================
*/
#ifdef SP_GAME
static qboolean MenuParse_appearanceIncrement(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseFloat(&menu->appearanceIncrement))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_descAlignment
=================
*/
static qboolean MenuParse_descAlignment(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;
	const char* tempStr = nullptr;

	if (PC_ParseString(&tempStr))
	{
		return qfalse;
	}

	int i = 0;
	while (alignment[i])
	{
		if (Q_stricmp(tempStr, alignment[i]) == 0)
		{
			menu->descAlignment = i;
			break;
		}
		i++;
	}

	if (alignment[i] == nullptr)
	{
		PC_ParseWarning(va("Unknown desc alignment value '%s'", tempStr));
	}

	return qtrue;
}

/*
=================
MenuParse_descTextStyle
=================
*/
static qboolean MenuParse_descTextStyle(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt(&menu->descTextStyle))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_descX
=================
*/
static qboolean MenuParse_descX(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt(&menu->descX))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_descY
=================
*/
static qboolean MenuParse_descY(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt(&menu->descY))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_descScale
=================
*/
static qboolean MenuParse_descScale(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseFloat(&menu->descScale))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_descColor
=================
*/
static qboolean MenuParse_descColor(itemDef_t* item)
{
	float f = 0.0f;
	const auto menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (PC_ParseFloat(&f))
		{
#else
static qboolean MenuParse_appearanceIncrement(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Float_Parse(handle, &menu->appearanceIncrement))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_descAlignment
=================
*/
static qboolean MenuParse_descAlignment(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Int_Parse(handle, &menu->descAlignment))
	{
		Com_Printf(S_COLOR_YELLOW "Unknown desc alignment value\n");
		return qfalse;
	}

	return qtrue;
}

/*
=================
MenuParse_descX
=================
*/
static qboolean MenuParse_descX(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Int_Parse(handle, &menu->descX))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_descY
=================
*/
static qboolean MenuParse_descY(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Int_Parse(handle, &menu->descY))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_descScale
=================
*/
static qboolean MenuParse_descScale(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Float_Parse(handle, &menu->descScale))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_descColor
=================
*/
static qboolean MenuParse_descColor(itemDef_t* item, const int handle)
{
	float f = 0.0f;
	menuDef_t* menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
#endif
			return qfalse;
		}
		menu->descColor[i] = f;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_disablecolor
=================
*/
static qboolean MenuParse_disablecolor(itemDef_t* item)
{
	float f = 0.0f;
	const auto menu = (menuDef_t*)item;

	for (int i = 0; i < 4; i++)
	{
		if (PC_ParseFloat(&f))
		{
#else
static qboolean MenuParse_disablecolor(itemDef_t* item, const int handle)
{
	float f = 0.0f;
	menuDef_t* menu = (menuDef_t*)item;
	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
#endif
			return qfalse;
		}
		menu->disableColor[i] = f;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_outlinecolor
=================
*/
static qboolean MenuParse_outlinecolor(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseColor(&menu->window.outlineColor))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_background
=================
*/
static qboolean MenuParse_background(itemDef_t* item)
{
	const char* buff = nullptr;
	const auto menu = (menuDef_t*)item;

	if (PC_ParseString(&buff))
	{
		return qfalse;
	}

	menu->window.background = ui.R_RegisterShaderNoMip(buff);
	return qtrue;
}

/*
=================
MenuParse_cinematic
=================
*/
static qboolean MenuParse_cinematic(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (!PC_ParseStringMem(&menu->window.cinematicName))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_ownerdrawFlag
=================
*/
static qboolean MenuParse_ownerdrawFlag(itemDef_t* item)
{
	int i = 0;
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt(&i))
	{
#else
qboolean PC_Color_Parse(const int handle, vec4_t* c);

static qboolean MenuParse_outlinecolor(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (!PC_Color_Parse(handle, &menu->window.outlineColor))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MenuParse_background(itemDef_t* item, const int handle)
{
	pc_token_t buff = { 0 };
	menuDef_t* menu = (menuDef_t*)item;

	if (!trap->PC_ReadToken(handle, &buff))
	{
		return qfalse;
	}
	menu->window.background = DC->registerShaderNoMip(buff.string);
	return qtrue;
}

static qboolean MenuParse_cinematic(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_String_Parse(handle, &menu->window.cinematicName))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MenuParse_ownerdrawFlag(itemDef_t* item, const int handle)
{
	int i = 0;
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Int_Parse(handle, &i))
	{
#endif
		return qfalse;
	}
	menu->window.ownerDrawFlags |= i;
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_ownerdraw
=================
*/
static qboolean MenuParse_ownerdraw(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt(&menu->window.ownerDraw))
	{
		return qfalse;
	}
	return qtrue;
}

/*
=================
MenuParse_popup
=================
*/
static qboolean MenuParse_popup(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;
#else
static qboolean MenuParse_ownerdraw(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Int_Parse(handle, &menu->window.ownerDraw))
	{
		return qfalse;
	}
	return qtrue;
}

// decoration
static qboolean MenuParse_popup(itemDef_t* item, int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
#endif
	menu->window.flags |= WINDOW_POPUP;
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_outOfBounds
=================
*/
static qboolean MenuParse_outOfBounds(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;
#else
static qboolean MenuParse_outOfBounds(itemDef_t* item, int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
#endif

	menu->window.flags |= WINDOW_OOB_CLICK;
	return qtrue;
}

#ifdef SP_GAME
/*
=================
MenuParse_soundLoop
=================
*/
static qboolean MenuParse_soundLoop(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (!PC_ParseStringMem(&menu->soundName))
	{
		return qfalse;
	}
	return qtrue;
}

/*
================
MenuParse_fadeClamp
================
*/
static qboolean MenuParse_fadeClamp(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseFloat(&menu->fadeClamp))
	{
		return qfalse;
	}
	return qtrue;
}

/*
================
MenuParse_fadeAmount
================
*/
static qboolean MenuParse_fadeAmount(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseFloat(&menu->fadeAmount))
	{
		return qfalse;
	}
	return qtrue;
}

/*
================
MenuParse_fadeCycle
================
*/
static qboolean MenuParse_fadeCycle(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;

	if (PC_ParseInt(&menu->fadeCycle))
	{
		return qfalse;
	}
	return qtrue;
}
#else
static qboolean MenuParse_soundLoop(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_String_Parse(handle, &menu->soundName))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MenuParse_fadeClamp(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Float_Parse(handle, &menu->fadeClamp))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MenuParse_fadeAmount(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Float_Parse(handle, &menu->fadeAmount))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MenuParse_fadeCycle(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;

	if (!PC_Int_Parse(handle, &menu->fadeCycle))
	{
		return qfalse;
	}
	return qtrue;
}
#endif

/*
===============
Item_ApplyHacks
Hacks to fix issues with Team Arena menu scripts
===============
*/
static void Item_ApplyHacks(itemDef_t* item)
{
#if !defined(_WIN32) || ( defined(_WIN32) && defined(idx64) )
	// Fix length of favorite address in createfavorite.menu
	if (item->type == ITEM_TYPE_MULTI && item->cvar && !Q_stricmp(item->cvar, "s_UseOpenAL")) {
		if (item->parent)
		{
			menuDef_t* parent = (menuDef_t*)item->parent;
			VectorSet4(parent->disableColor, 0.5f, 0.5f, 0.5f, 1.0f);
			item->disabled = qtrue;
			// Just in case it had focus
			item->window.flags &= ~WINDOW_MOUSEOVER;
			Com_Printf("Disabling eax field because current platform does not support EAX.\n");
		}
	}

	if (item->type == ITEM_TYPE_TEXT && item->window.name && !Q_stricmp(item->window.name, "eax_icon") && item->cvarTest && !Q_stricmp(item->cvarTest, "s_UseOpenAL") && item->enableCvar && (item->cvarFlags & CVAR_HIDE)) {
		if (item->parent)
		{
			menuDef_t* parent = (menuDef_t*)item->parent;
			VectorSet4(parent->disableColor, 0.5f, 0.5f, 0.5f, 1.0f);
			item->disabled = item->disabledHidden = qtrue;
			// Just in case it had focus
			item->window.flags &= ~WINDOW_MOUSEOVER;
			Com_Printf("Hiding eax_icon object because current platform does not support EAX.\n");
		}
	}
#endif

#ifdef SP_GAME
	if (item->type == ITEM_TYPE_MULTI && item->window.name && !Q_stricmp(item->window.name, "sound_quality"))
	{
		auto multiPtr = static_cast<multiDef_t*>(item->typeData);
		qboolean found = qfalse;
		for (int i = 0; i < multiPtr->count; i++)
		{
			if (multiPtr->cvarValue[i] == 44)
			{
				found = qtrue;
				break;
			}
		}
		if (!found && multiPtr->count < MAX_MULTI_CVARS)
		{
			multiPtr->cvarList[multiPtr->count] = String_Alloc("@MENUS_VERY_HIGH");
			multiPtr->cvarValue[multiPtr->count] = 44;
			multiPtr->count++;
			Com_Printf("Extended sound quality field to contain very high option.\n");
		}
	}

	if (item->type == ITEM_TYPE_MULTI && item->window.name && !Q_stricmp(item->window.name, "voice") && item->cvar && !
		Q_stricmp(item->cvar, "g_subtitles"))
	{
		auto multiPtr = static_cast<multiDef_t*>(item->typeData);
#else
	// Fix length of favorite address in createfavorite.menu
	if (item->type == ITEM_TYPE_EDITFIELD && item->cvar && !Q_stricmp(item->cvar, "ui_favoriteAddress"))
	{
		editFieldDef_t* editField = item->typeData.edit;

		// enough to hold an IPv6 address plus null
		if (editField->maxChars < 48)
		{
			Com_Printf("Extended create favorite address edit field length to hold an IPv6 address\n");
			editField->maxChars = 48;
		}
	}

	if (item->type == ITEM_TYPE_EDITFIELD && item->cvar && (!Q_stricmp(item->cvar, "ui_Name") || !Q_stricmp(
		item->cvar, "ui_findplayer")))
	{
		editFieldDef_t* editField = item->typeData.edit;

		// enough to hold a full player name
		if (editField->maxChars < MAX_NAME_LENGTH)
		{
			if (editField->maxPaintChars > editField->maxChars)
			{
				editField->maxPaintChars = editField->maxChars;
			}

			Com_Printf("Extended player name field using cvar %s to %d characters\n", item->cvar, MAX_NAME_LENGTH);
			editField->maxChars = MAX_NAME_LENGTH;
		}
	}

	if (item->type == ITEM_TYPE_MULTI && item->window.name && !Q_stricmp(item->window.name, "sound_quality"))
	{
		multiDef_t* multiPtr = item->typeData.multi;
#endif
		qboolean found = qfalse;
		for (int i = 0; i < multiPtr->count; i++)
		{
#ifdef SP_GAME
			if (multiPtr->cvarValue[i] == 1)
			{
#else
			if (multiPtr->cvarValue[i] == 44)
			{
#endif
				found = qtrue;
				break;
			}
		}
		if (!found && multiPtr->count < MAX_MULTI_CVARS)
		{
#ifdef SP_GAME
			multiPtr->cvarList[multiPtr->count] = String_Alloc("@MENUS_ALL_VOICEOVERS");
			multiPtr->cvarValue[multiPtr->count] = 1;
			multiPtr->count++;
			Com_Printf("Extended subtitles field to contain all voiceovers option.\n");
		}
	}

#ifdef JK2_MODE
	if (item->type == ITEM_TYPE_MULTI && item->window.name && !Q_stricmp(item->window.name, "video_mode") && item->cvar && !Q_stricmp(item->cvar, "r_ext_texture_filter_anisotropic"))
	{
		{
			memset(item->typeData, 0, sizeof(multiDef_t));
		}

		item->cvarFlags = CVAR_DISABLE;
		item->type = ITEM_TYPE_SLIDER;

		Item_ValidateTypeData(item);

		const auto editPtr = static_cast<editFieldDef_t*>(item->typeData);
		editPtr->minVal = 0.5f;
		editPtr->maxVal = cls.glconfig.maxTextureFilterAnisotropy;
		editPtr->defVal = 1.0f;
		Com_Printf("Converted anisotropic filter field to slider.\n");
	}
#endif
}

/*
================
MenuParse_itemDef
================
*/
static qboolean MenuParse_itemDef(itemDef_t* item)
{
	const auto menu = (menuDef_t*)item;
	if (menu->itemCount < MAX_MENUITEMS)
	{
		itemDef_t* newItem = menu->items[menu->itemCount] = static_cast<itemDef_s*>(UI_Alloc(sizeof(itemDef_t)));
#else
			multiPtr->cvarList[multiPtr->count] = String_Alloc("@MENUS_VERY_HIGH");
			multiPtr->cvarValue[multiPtr->count] = 44;
			multiPtr->count++;
			Com_Printf("Extended sound quality field to contain very high setting.\n");
		}
	}
}
void* UI_Alloc(const int size);
void Item_Init(itemDef_t* item);
static qboolean Item_Parse(const int handle, itemDef_t* item);
void Item_InitControls(itemDef_t* item);

static qboolean MenuParse_itemDef(itemDef_t* item, const int handle)
{
	menuDef_t* menu = (menuDef_t*)item;
	if (menu->itemCount < MAX_MENUITEMS)
	{
		itemDef_t* newItem = menu->items[menu->itemCount] = (itemDef_t*)UI_Alloc(sizeof(itemDef_t));
#endif
		if (!newItem)
		{
			// SJE: UI memory pool exhausted - fail the parse instead of writing through NULL
			return qfalse;
		}
		Item_Init(newItem);
#ifdef SP_GAME
		if (!Item_Parse(newItem))
		{
#else
		if (!Item_Parse(handle, newItem))
		{
#endif
			return qfalse;
		}
		Item_InitControls(newItem);
		newItem->parent = menu->items[menu->itemCount]->parent = menu;
		menu->itemCount++;
		Item_ApplyHacks(newItem);
	}
#ifdef SP_GAME
	else
	{
		PC_ParseWarning(va("Exceeded item/menu max of %d", MAX_MENUITEMS));
	}
	return qtrue;
}

constexpr auto KEYWORDHASH_SIZE = 512;

using keywordHash_t = struct keywordHash_s
{
	const char* keyword;
	qboolean(*func)(itemDef_t* item);
	keywordHash_s* next;
};

keywordHash_t menuParseKeywords[] = {
	{ "appearanceIncrement", MenuParse_appearanceIncrement },
	{ "backcolor", MenuParse_backcolor, },
	{ "background", MenuParse_background, },
	{ "border", MenuParse_border, },
	{ "bordercolor", MenuParse_bordercolor, },
	{ "borderSize", MenuParse_borderSize, },
	{ "cinematic", MenuParse_cinematic, },
	{ "descAlignment", MenuParse_descAlignment },
	{ "descTextStyle", MenuParse_descTextStyle },
	{ "descColor", MenuParse_descColor },
	{ "descX", MenuParse_descX },
	{ "descY", MenuParse_descY },
	{ "descScale", MenuParse_descScale },
	{ "disablecolor", MenuParse_disablecolor, },
	{ "fadeClamp", MenuParse_fadeClamp, },
	{ "fadeCycle", MenuParse_fadeCycle, },
	{ "fadeAmount", MenuParse_fadeAmount, },
	{ "focuscolor", MenuParse_focuscolor, },
	{ "font", MenuParse_font, },
	{ "forecolor", MenuParse_forecolor, },
	{ "fullscreen", MenuParse_fullscreen, },
	{ "itemDef", MenuParse_itemDef, },
	{ "name", MenuParse_name, },
	{ "onClose", MenuParse_onClose, },
	//JLFACCEPT MPMOVED
	{ "onAccept", MenuParse_onAccept, },
	{ "onESC", MenuParse_onESC, },
	{ "onOpen", MenuParse_onOpen, },
	{ "outlinecolor", MenuParse_outlinecolor, },
	{ "outOfBoundsClick", MenuParse_outOfBounds, },
	{ "ownerdraw", MenuParse_ownerdraw, },
	{ "ownerdrawFlag", MenuParse_ownerdrawFlag, },
	{ "popup", MenuParse_popup, },
	{ "rect", MenuParse_rect, },
	{ "soundLoop", MenuParse_soundLoop, },
	{ "style", MenuParse_style, },
	{ "visible", MenuParse_visible, },
	{ "ignoreescape", MenuParse_ignoreescape, },
	{ nullptr, nullptr, }
};

keywordHash_t* menuParseKeywordHash[KEYWORDHASH_SIZE];

/*
================
KeywordHash_Key
================
*/
static int KeywordHash_Key(const char* keyword)
{
	int hash = 0;
	for (int i = 0; keyword[i] != '\0'; i++)
	{
		if (keyword[i] >= 'A' && keyword[i] <= 'Z')
			hash += (keyword[i] + ('a' - 'A')) * (119 + i);
		else
			hash += keyword[i] * (119 + i);
	}
	hash = (hash ^ hash >> 10 ^ hash >> 20) & KEYWORDHASH_SIZE - 1;
	return hash;
}

/*
================
KeywordHash_Add
================
*/
static void KeywordHash_Add(keywordHash_t* table[], keywordHash_t* key)
{
	const int hash = KeywordHash_Key(key->keyword);
	key->next = table[hash];
	table[hash] = key;
}

/*
===============
KeywordHash_Find
===============
*/
static keywordHash_t* KeywordHash_Find(keywordHash_t* table[], const char* keyword)
{
	const int hash = KeywordHash_Key(keyword);
	for (keywordHash_t* key = table[hash]; key; key = key->next)
	{
		if (!Q_stricmp(key->keyword, keyword))
			return key;
	}
	return nullptr;
}
#else
	return qtrue;
}
#endif

/*
================
hashForString

return a hash value for the string
================
*/
static unsigned hashForString(const char* str)
{
	unsigned hash = 0;
	int i = 0;
	while (str[i] != '\0')
	{
#ifdef SP_GAME
		const char letter = tolower(static_cast<unsigned char>(str[i]));
#else
		const char letter = tolower(str[i]);
#endif
		hash += (unsigned)(letter) * (i + 119);
		i++;
	}
	hash &= HASH_TABLE_SIZE - 1;
	return hash;
}

#ifndef SP_GAME
typedef struct stringDef_s
{
	struct stringDef_s* next;
	const char* str;
} stringDef_t;

static int strPoolIndex = 0;
static char strPool[STRING_POOL_SIZE];

static int strHandleCount = 0;
static stringDef_t* strHandle[HASH_TABLE_SIZE];
#endif

/*
=================
String_Alloc
=================
*/
const char* String_Alloc(const char* p)
{
	if (p == NULL)
	{
		return NULL;
	}

	if (*p == 0)
	{
#ifdef SP_GAME
		static auto staticNULL = "";
#else
		static const char* staticNULL = "";
#endif
		return staticNULL;
	}

	const unsigned hash = hashForString(p);

	stringDef_t* str = strHandle[hash];
	while (str)
	{
		if (strcmp(p, str->str) == 0)
		{
			return str->str;
		}
		str = str->next;
	}

	const int len = strlen(p);
	if (len + strPoolIndex + 1 < STRING_POOL_SIZE)
	{
		const int ph = strPoolIndex;
		strcpy(&strPool[strPoolIndex], p);
		strPoolIndex += len + 1;

		str = strHandle[hash];
		stringDef_t* last = str;
		while (last && last->next)
		{
			last = last->next;
		}

#ifdef SP_GAME
		str = static_cast<stringDef_s*>(UI_Alloc(sizeof(stringDef_t)));
#else
		str = (stringDef_t*)UI_Alloc(sizeof(stringDef_t));
#endif
		str->next = NULL;
		str->str = &strPool[ph];
		if (last)
		{
			last->next = str;
		}
		else
		{
			strHandle[hash] = str;
		}

		return &strPool[ph];
	}

#ifdef SP_GAME
	Com_Printf("WARNING: Ran out of strPool space\n");
#else
	//Increase STRING_POOL_SIZE.
	Com_Printf(S_COLOR_RED, "String pool has been exhausted.\n");
#endif

	return NULL;
}

/*
=================
String_Report
=================
*/
void String_Report()
{
	Com_Printf("Memory/String Pool Info\n");
	Com_Printf("----------------\n");
	float f = strPoolIndex;
	f /= STRING_POOL_SIZE;
	f *= 100;
	Com_Printf("String Pool is %.1f%% full, %i bytes out of %i used.\n", f, strPoolIndex, STRING_POOL_SIZE);
	f = allocPoint;
	f /= MEM_POOL_SIZE;
	f *= 100;
	Com_Printf("Memory Pool is %.1f%% full, %i bytes out of %i used.\n", f, allocPoint, MEM_POOL_SIZE);
}
#ifndef SP_GAME
void UI_InitMemory(void);
void Controls_GetConfig(void);
#endif

/*
=================
String_Init
=================
*/
void String_Init()
{
	for (int i = 0; i < HASH_TABLE_SIZE; i++)
	{
#ifdef SP_GAME
		strHandle[i] = nullptr;
	}

	strHandleCount = 0;
	strPoolIndex = 0;
#else
		strHandle[i] = 0;
	}
	strHandleCount = 0;
	strPoolIndex = 0;
	menuCount = 0;
	openMenuCount = 0;
#endif
	UI_InitMemory();
	Item_SetupKeywordHash();
	Menu_SetupKeywordHash();

	if (DC && DC->getBindingBuf)
	{
		Controls_GetConfig();
	}
}

//---------------------------------------------------------------------------------------------------------
//		Memory
//---------------------------------------------------------------------------------------------------------

/*
===============
UI_Alloc
===============
*/
void* UI_Alloc(const int size)
{
	if (allocPoint + size > MEM_POOL_SIZE)
	{
		outOfMemory = qtrue;
		if (DC->Print)
		{
			DC->Print("UI_Alloc: Failure. Out of memory!\n");
		}
		return NULL;
	}

	char* p = &memoryPool[allocPoint];

	allocPoint += size + 15 & ~15;

	return p;
}

/*
===============
UI_InitMemory
===============
*/
#ifdef SP_GAME
void UI_InitMemory()
{
	allocPoint = 0;
	outOfMemory = qfalse;
}
#else
void UI_InitMemory(void)
{
	allocPoint = 0;
	outOfMemory = qfalse;
}

#if 0
/*
=================
PC_SourceWarning
=================
*/
static void PC_SourceWarning(int handle, char* format, ...) {
	int line;
	char filename[128];
	va_list argptr;
	static char string[4096];

	va_start(argptr, format);
	Q_vsnprintf(string, sizeof(string), format, argptr);
	va_end(argptr);

	filename[0] = '\0';
	line = 0;
	trap->PC_SourceFileAndLine(handle, filename, &line);

	Com_Printf(S_COLOR_YELLOW "WARNING: %s, line %d: %s\n", filename, line, string);
}
#endif

/*
=================
Float_Parse
=================
*/
qboolean Float_Parse(char** p, float* f)
{
	const char* token = COM_ParseExt(p, qfalse);
	if (token && token[0] != 0)
	{
		*f = atof(token);
		return qtrue;
	}
	return qfalse;
}

/*
=================
PC_Float_Parse
=================
*/
qboolean PC_Float_Parse(const int handle, float* f)
{
	pc_token_t token = { 0 };
	int negative = qfalse;

	if (!trap->PC_ReadToken(handle, &token))
		return qfalse;

	if (token.string[0] == '-')
	{
		if (!trap->PC_ReadToken(handle, &token))
			return qfalse;
		negative = qtrue;
	}
	if (token.type != TT_NUMBER)
	{
		PC_SourceError(handle, "expected float but found %s", token.string);
		return qfalse;
	}
	if (negative)
		*f = -token.floatvalue;
	else
		*f = token.floatvalue;
	return qtrue;
}

/*
=================
Color_Parse
=================
*/
qboolean Color_Parse(char** p, vec4_t* c)
{
	float f = 0.0f;

	for (int i = 0; i < 4; i++)
	{
		if (!Float_Parse(p, &f))
		{
			return qfalse;
		}
		(*c)[i] = f;
	}
	return qtrue;
}

/*
=================
PC_Color_Parse
=================
*/
qboolean PC_Color_Parse(const int handle, vec4_t* c)
{
	float f = 0.0f;

	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
			return qfalse;
		}
		(*c)[i] = f;
	}
	return qtrue;
}

/*
=================
PC_Int_Parse
=================
*/
qboolean PC_Int_Parse(const int handle, int* i)
{
	pc_token_t token = { 0 };
	int negative = qfalse;

	if (!trap->PC_ReadToken(handle, &token))
		return qfalse;
	if (token.string[0] == '-')
	{
		if (!trap->PC_ReadToken(handle, &token))
			return qfalse;
		negative = qtrue;
	}
	if (token.type != TT_NUMBER)
	{
		PC_SourceError(handle, "expected integer but found %s", token.string);
		return qfalse;
	}
	*i = token.intvalue;
	if (negative)
		*i = -*i;
	return qtrue;
}

/*
=================
PC_Rect_Parse
=================
*/
qboolean PC_Rect_Parse(const int handle, rectDef_t* r)
{
	if (PC_Float_Parse(handle, &r->x))
	{
		if (PC_Float_Parse(handle, &r->y))
		{
			if (PC_Float_Parse(handle, &r->w))
			{
				if (PC_Float_Parse(handle, &r->h))
				{
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

/*
=================
PC_String_Parse
=================
*/
qboolean PC_String_Parse(const int handle, const char** out)
{
	pc_token_t token = { 0 };

	if (!trap->PC_ReadToken(handle, &token))
	{
		return qfalse;
	}

	// Save some memory by not return the end squiggy as an allocated string
	if (!Q_stricmp(token.string, "}"))
	{
		static char* squiggy = "}";
		*out = squiggy;
	}
	else
	{
		*out = String_Alloc(token.string);
	}
	return qtrue;
}

/*
=================
PC_Script_Parse
=================
*/
// The precompiler splits an unquoted path (play sound/interface/sub_select) into "sound" / "interface" / "sub_select",
// which ran as "unknown UI script interface" and so on and played nothing: put such paths back together (2026-11-16)
static void PC_Script_GluePaths(char* s)
{
	char* r = s;
	char* w = s;

	while (*r)
	{
		if (r[0] == '"' && r[1] == ' ' && r[2] == '/' && r[3] == ' ' && r[4] == '"')
		{
			*w++ = '/';
			r += 5;
			continue;
		}
		*w++ = *r++;
	}
	*w = 0;
}

static qboolean IsVisible(const int flags)
{
	return flags & WINDOW_VISIBLE && !(flags & WINDOW_FADINGOUT);
}
#endif

/*
===============
Menu_ItemsMatchingGroup
===============
*/
int Menu_ItemsMatchingGroup(const menuDef_t* menu, const char* name)
{
	int count = 0;

	for (int i = 0; i < menu->itemCount; i++)
	{
#ifdef SP_GAME
		if (!menu->items[i]->window.name && !menu->items[i]->window.group)
		{
#else
		if (!VALIDSTRING(menu->items[i]->window.name) && !VALIDSTRING(menu->items[i]->window.group))
		{
#endif
			Com_Printf(S_COLOR_YELLOW"WARNING: item has neither name or group\n");
			continue;
		}

#ifdef SP_GAME
		if (Q_stricmp(menu->items[i]->window.name, name) == 0 || menu->items[i]->window.group && Q_stricmp(
			menu->items[i]->window.group, name) == 0)
		{
			count++;
		}
#else
		if (!Q_stricmp(menu->items[i]->window.name, name) || VALIDSTRING(menu->items[i]->window.group) && !Q_stricmp(
			menu->items[i]->window.group, name))
			count++;
#endif
	}

	return count;
}

/*
===============
Menu_GetMatchingItemByNumber
===============
*/
itemDef_t* Menu_GetMatchingItemByNumber(const menuDef_t* menu, const int index, const char* name)
{
	int count = 0;
	for (int i = 0; i < menu->itemCount; i++)
	{
		if (Q_stricmp(menu->items[i]->window.name, name) == 0 || menu->items[i]->window.group && Q_stricmp(
			menu->items[i]->window.group, name) == 0)
		{
			if (count == index)
			{
				return menu->items[i];
			}
			count++;
		}
	}
	return NULL;
}

/*
===============
Menu_FadeItemByName
===============
*/
static void Menu_FadeItemByName(menuDef_t* menu, const char* p, const qboolean fadeOut)
{
	const int count = Menu_ItemsMatchingGroup(menu, p);
	for (int i = 0; i < count; i++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber(menu, i, p);
		if (item != NULL)
		{
			if (fadeOut)
			{
				item->window.flags |= WINDOW_FADINGOUT | WINDOW_VISIBLE;
				item->window.flags &= ~WINDOW_FADINGIN;
			}
			else
			{
				item->window.flags |= WINDOW_VISIBLE | WINDOW_FADINGIN;
				item->window.flags &= ~WINDOW_FADINGOUT;
			}
		}
	}
}
#ifndef SP_GAME
qboolean String_Parse(char** p, const char** out);
itemDef_t* Menu_FindItemByName(const menuDef_t* menu, const char* p);

static qboolean Script_SetItemRectCvar(itemDef_t* item, char** args)
{
	const char* itemName = NULL;
	const char* cvarName = NULL;
	const char* holdVal = NULL;
	char* hold_buf = NULL;
	itemDef_t* item2 = 0;

	// expecting item group and cvar to get value from
	if (String_Parse(args, &itemName) && String_Parse(args, &cvarName))
	{
		item2 = Menu_FindItemByName(item->parent, itemName);

		if (item2)
		{
			char cvarBuf[1024] = { 0 };
			// get cvar data
			DC->getCVarString(cvarName, cvarBuf, sizeof cvarBuf);

			hold_buf = cvarBuf;
			if (String_Parse(&hold_buf, &holdVal))
			{
				const menuDef_t* menu = (menuDef_t*)item->parent;

				item2->window.rectClient.x = atof(holdVal) + menu->window.rect.x;
				if (String_Parse(&hold_buf, &holdVal))
				{
					item2->window.rectClient.y = atof(holdVal) + menu->window.rect.y;
					if (String_Parse(&hold_buf, &holdVal))
					{
						item2->window.rectClient.w = atof(holdVal);
						if (String_Parse(&hold_buf, &holdVal))
						{
							item2->window.rectClient.h = atof(holdVal);

							item2->window.rect.x = item2->window.rectClient.x;
							item2->window.rect.y = item2->window.rectClient.y;
							item2->window.rect.w = item2->window.rectClient.w;
							item2->window.rect.h = item2->window.rectClient.h;

							return qtrue;
						}
					}
				}
			}
		}
	}

	// Default values in case things screw up
	if (item2)
	{
		item2->window.rectClient.x = 0;
		item2->window.rectClient.y = 0;
		item2->window.rectClient.w = 0;
		item2->window.rectClient.h = 0;
	}

	return qtrue;
}

static qboolean Script_SetTeamColor(itemDef_t* item, char** args)
{
	if (DC->getTeamColor)
	{
		vec4_t color = { 0 };
		DC->getTeamColor(&color);
		for (int i = 0; i < 4; i++)
		{
			item->window.backColor[i] = color[i];
		}
	}
	return qtrue;
}

static qboolean Script_SetItemColor(itemDef_t* item, char** args)
{
	const char* itemname = NULL;
	const char* name = NULL;
	vec4_t color = { 0 };

	// expecting type of color to set and 4 args for the color
	if (String_Parse(args, &itemname) && String_Parse(args, &name))
	{
		// Is is specifying a cvar to get the item name from?
		char buff[1024] = { 0 }; // outside the if: itemname may point into it below
		if (itemname[0] == '*')
		{
			itemname += 1;
			DC->getCVarString(itemname, buff, sizeof buff);
			itemname = buff;
		}

		const int count = Menu_ItemsMatchingGroup(item->parent, itemname);

		if (!Color_Parse(args, &color))
		{
			return qtrue;
		}

		for (int j = 0; j < count; j++)
		{
			itemDef_t* item2 = Menu_GetMatchingItemByNumber(item->parent, j, itemname);
			if (item2 != NULL)
			{
				vec4_t* out = NULL;
				if (Q_stricmp(name, "backcolor") == 0)
				{
					out = &item2->window.backColor;
				}
				else if (Q_stricmp(name, "forecolor") == 0)
				{
					out = &item2->window.foreColor;
					item2->window.flags |= WINDOW_FORECOLORSET;
				}
				else if (Q_stricmp(name, "bordercolor") == 0)
				{
					out = &item2->window.borderColor;
				}

				if (out)
				{
					for (int i = 0; i < 4; i++)
					{
						(*out)[i] = color[i];
					}
				}
			}
		}
	}

	return qtrue;
}

static qboolean Script_SetItemColorCvar(itemDef_t* item, char** args)
{
	const char* itemname = NULL;
	char* colorCvarName = NULL, * hold_buf = NULL, * holdVal = NULL;
	const char* name = NULL;
	vec4_t color = { 0.0f };

	// expecting type of color to set and 4 args for the color
	if (String_Parse(args, &itemname) && String_Parse(args, &name))
	{
		char cvarBuf[1024] = { 0 };

		// Is is specifying a cvar to get the item name from?
		char buff[1024] = { 0 }; // outside the if: itemname may point into it below
		if (itemname[0] == '*')
		{
			itemname += 1;
			DC->getCVarString(itemname, buff, sizeof buff);
			itemname = buff;
		}

		const int count = Menu_ItemsMatchingGroup(item->parent, itemname);

		// Get the cvar with the color
		if (!String_Parse(args, &colorCvarName))
		{
			return qtrue;
		}
		DC->getCVarString(colorCvarName, cvarBuf, sizeof cvarBuf);

		hold_buf = cvarBuf;
		if (String_Parse(&hold_buf, &holdVal))
		{
			color[0] = atof(holdVal);
			if (String_Parse(&hold_buf, &holdVal))
			{
				color[1] = atof(holdVal);
				if (String_Parse(&hold_buf, &holdVal))
				{
					color[2] = atof(holdVal);
					if (String_Parse(&hold_buf, &holdVal))
					{
						color[3] = atof(holdVal);
					}
				}
			}
		}

		for (int j = 0; j < count; j++)
		{
			itemDef_t* item2 = Menu_GetMatchingItemByNumber(item->parent, j, itemname);
			if (item2 != NULL)
			{
				vec4_t* out = NULL;
				if (Q_stricmp(name, "backcolor") == 0)
				{
					out = &item2->window.backColor;
				}
				else if (Q_stricmp(name, "forecolor") == 0)
				{
					out = &item2->window.foreColor;
					item2->window.flags |= WINDOW_FORECOLORSET;
				}
				else if (Q_stricmp(name, "bordercolor") == 0)
				{
					out = &item2->window.borderColor;
				}

				if (out)
				{
					for (int i = 0; i < 4; i++)
					{
						(*out)[i] = color[i];
					}
				}
			}
		}
	}

	return qtrue;
}

void Menu_ShowGroup(menuDef_t* menu, const char* groupName, const qboolean showFlag)
{
	const int count = Menu_ItemsMatchingGroup(menu, groupName);
	for (int j = 0; j < count; j++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber(menu, j, groupName);
		if (item != NULL)
		{
			if (showFlag)
			{
				item->window.flags |= WINDOW_VISIBLE;
			}
			else
			{
				item->window.flags &= ~(WINDOW_VISIBLE | WINDOW_HASFOCUS);
			}
		}
	}
}
#endif

/*
===============
Menu_ShowItemByName
===============
*/
void Menu_ShowItemByName(menuDef_t* menu, const char* p, const qboolean bShow)
{
	const int count = Menu_ItemsMatchingGroup(menu, p);

#ifdef SP_GAME
	if (!count)
	{
		Com_Printf(S_COLOR_YELLOW"WARNING: Menu_ShowItemByName - unable to locate any items named: \"%s\"\n", p);
	}
#endif

	for (int i = 0; i < count; i++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber(menu, i, p);
		if (item != NULL)
		{
			if (bShow)
			{
				item->window.flags |= WINDOW_VISIBLE;
			}
			else
			{
#ifdef SP_GAME
				item->window.flags &= ~(WINDOW_VISIBLE | WINDOW_HASFOCUS);
#else
				item->window.flags &= ~WINDOW_VISIBLE;
#endif
				// stop cinematics playing in the window
				if (item->window.cinematic >= 0)
				{
					DC->stopCinematic(item->window.cinematic);
					item->window.cinematic = -1;
				}
			}
		}
	}
}

/*
===============
Menu_GetFocused
===============
*/
menuDef_t* Menu_GetFocused()
{
	for (int i = 0; i < menuCount; i++)
	{
		if (Menus[i].window.flags & WINDOW_HASFOCUS && Menus[i].window.flags & WINDOW_VISIBLE)
		{
			return &Menus[i];
		}
	}

	return NULL;
}
#ifndef SP_GAME
menuDef_t* Menus_ActivateByName(const char* p);
#endif

/*
===============
Menus_OpenByName
===============
*/
void Menus_OpenByName(const char* p)
{
	Menus_ActivateByName(p);
}

/*
===============
Menus_FindByName
===============
*/
menuDef_t* Menus_FindByName(const char* p)
{
	for (int i = 0; i < menuCount; i++)
	{
		if (Q_stricmp(Menus[i].window.name, p) == 0)
		{
			return &Menus[i];
		}
	}
	return NULL;
}
#ifndef SP_GAME
void Menus_Activate(menuDef_t* menu);

void Menus_ShowByName(const char* p)
{
	menuDef_t* menu = Menus_FindByName(p);
	if (menu)
	{
		Menus_Activate(menu);
	}
}
#endif

/*
===============
Menu_RunCloseScript
===============
*/
static void Menu_RunCloseScript(menuDef_t* menu)
{
	if (menu && menu->window.flags & WINDOW_VISIBLE && menu->onClose)
	{
#ifdef SP_GAME
		itemDef_t item;
#else
		itemDef_t item = { 0 };
#endif
		item.parent = menu;
		Item_RunScript(&item, menu->onClose);
	}
}

#ifdef SP_GAME
/*
===============
Item_ActivateByName
===============
*/
static void Item_ActivateByName(const char* menuName, const char* itemName)
{
	const menuDef_t* menu = Menus_FindByName(menuName);

	itemDef_t* item = Menu_FindItemByName(menu, itemName);

	if (item != nullptr)
	{
		item->window.flags &= ~WINDOW_INACTIVE;
	}
}
#endif

/*
===============
Menus_CloseByName
===============
*/
void Menus_CloseByName(const char* p)
{
	menuDef_t* menu = Menus_FindByName(p);

	// If the menu wasnt found just exit
	if (menu == NULL)
	{
		return;
	}

	// Run the close script for the menu
	Menu_RunCloseScript(menu);

	// If this window had the focus then take it away
	if (menu->window.flags & WINDOW_HASFOCUS)
	{
		// If there is something still in the open menu list then
		// set it to have focus now
		if (openMenuCount)
		{
			// Subtract one from the open menu count to prepare to
			// remove the top menu from the list
			openMenuCount -= 1;

			// Set the top menu to have focus now
			menuStack[openMenuCount]->window.flags |= WINDOW_HASFOCUS;

			// Remove the top menu from the list
			menuStack[openMenuCount] = NULL;
		}
	}

	// Window is now invisible and doenst have focus
	menu->window.flags &= ~(WINDOW_VISIBLE | WINDOW_HASFOCUS);
}

/*
===============
Menu_FindItemByName
===============
*/
itemDef_t* Menu_FindItemByName(const menuDef_t* menu, const char* p)
{
	if (menu == NULL || p == NULL)
	{
		return NULL;
	}

	for (int i = 0; i < menu->itemCount; i++)
	{
		if (Q_stricmp(p, menu->items[i]->window.name) == 0)
		{
			return menu->items[i];
		}
	}

	return NULL;
}

/*
=================
Menu_ClearFocus
=================
*/
static itemDef_t* Menu_ClearFocus(const menuDef_t* menu)
{
	itemDef_t* ret = NULL;

#ifdef SP_GAME
	if (menu == nullptr)
	{
		return nullptr;
	}
	for (int i = 0; i < menu->itemCount; i++)
	{
		if (menu->items[i]->window.flags & WINDOW_HASFOCUS)
		{
			ret = menu->items[i];
#else
	if (menu == NULL)
		return NULL;

	for (int i = 0; i < menu->itemCount; i++)
	{
		if (menu->items[i]->window.flags & WINDOW_HASFOCUS)
			ret = menu->items[i];
#endif
			menu->items[i]->window.flags &= ~WINDOW_HASFOCUS;
#ifdef SP_GAME
			if (menu->items[i]->leaveFocus)
			{
				Item_RunScript(menu->items[i], menu->items[i]->leaveFocus);
			}
		}
#else
		if (menu->items[i]->leaveFocus)
			Item_RunScript(menu->items[i], menu->items[i]->leaveFocus);
#endif
	}
	return ret;
}

// Set all the items within a given menu, with the given itemName, to the given shader
void Menu_SetItemBackground(const menuDef_t* menu, const char* itemName, const char* background)
{
	if (!menu) // No menu???
	{
		return;
	}

#ifdef SP_GAME
	const int count = Menu_ItemsMatchingGroup(menu, itemName);

	for (int j = 0; j < count; j++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber(menu, j, itemName);
		if (item != nullptr)
		{
			//			item->window.background = DC->registerShaderNoMip(background);
			item->window.background = ui.R_RegisterShaderNoMip(background);
#else
	const int count = Menu_ItemsMatchingGroup((menuDef_t*)menu, itemName);

	for (int j = 0; j < count; j++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber((menuDef_t*)menu, j, itemName);
		if (item != NULL)
		{
			item->window.background = DC->registerShaderNoMip(background);
#endif
		}
	}
}

// Set all the items within a given menu, with the given itemName, to the given text
void Menu_SetItemText(const menuDef_t* menu, const char* itemName, const char* text)
{
	if (!menu) // No menu???
	{
		return;
	}

#ifdef SP_GAME
	const int count = Menu_ItemsMatchingGroup(menu, itemName);

	for (int j = 0; j < count; j++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber(menu, j, itemName);
		if (item != nullptr)
		{
			if (text[0] == '*')
			{
				item->cvar = text + 1;
				// Just copying what was in ItemParse_cvar()
				if (item->typeData)
				{
					const auto editPtr = static_cast<editFieldDef_t*>(item->typeData);
					editPtr->minVal = -1;
					editPtr->maxVal = -1;
					editPtr->defVal = -1;
				}
			}
			else
			{
				if (item->type == ITEM_TYPE_TEXTSCROLL)
				{
					const auto scrollPtr = static_cast<textScrollDef_t*>(item->typeData);
#else
	const int count = Menu_ItemsMatchingGroup((menuDef_t*)menu, itemName);

	for (int j = 0; j < count; j++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber((menuDef_t*)menu, j, itemName);
		if (item != NULL)
		{
			if (text[0] == '*')
			{
				item->text = NULL; // Null this out because this would take presidence over cvar text.
				item->cvar = text + 1;
				switch (item->type)
				{
				case ITEM_TYPE_EDITFIELD:
				case ITEM_TYPE_NUMERICFIELD:
				case ITEM_TYPE_YESNO:
				case ITEM_TYPE_BIND:
				case ITEM_TYPE_SLIDER:
				case ITEM_TYPE_TEXT:
				{
					if (item->typeData.edit)
					{
						item->typeData.edit->minVal = -1;
						item->typeData.edit->maxVal = -1;
						item->typeData.edit->defVal = -1;
					}
					break;
				}
				case ITEM_TYPE_SLIDER_ROTATE:
				{
					if (item->typeData.edit)
					{
						item->typeData.edit->range = 720;
						item->typeData.edit->minVal = -1;
						item->typeData.edit->maxVal = -1;
						item->typeData.edit->defVal = -1;
					}
					break;
				}
				default:
					break;
				}
			}
			else
			{
				item->text = text;
				if (item->type == ITEM_TYPE_TEXTSCROLL)
				{
					textScrollDef_t* scrollPtr = item->typeData.textscroll;
#endif
					if (scrollPtr)
					{
						scrollPtr->startPos = 0;
						scrollPtr->endPos = 0;
					}

#ifdef SP_GAME
					if (item->cvar)
					{
						char cvartext[1024];
						DC->getCVarString(item->cvar, cvartext, sizeof cvartext);
						// item->text is kept and repainted later, so it must not point at this stack buffer.
						item->text = const_cast<char*>(String_Alloc(cvartext));
					}
					else
					{
						item->text = (char*)text;
					}

					Item_TextScroll_BuildLines(item);
				}
				else
				{
					item->text = (char*)text;
				}
			}
		}
	}
}
#else
					Item_TextScroll_BuildLines(item);
				}
			}
		}
	}
}

int FPMessageTime = 0;
void Item_UpdatePosition(itemDef_t* item);
#endif

/*
=================
Menu_TransitionItemByName
=================
*/
static void Menu_TransitionItemByName(menuDef_t* menu, const char* p, const rectDef_t* rectFrom, const rectDef_t* rectTo,
	const int time, const float amt)
{
	const int count = Menu_ItemsMatchingGroup(menu, p);
	for (int i = 0; i < count; i++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber(menu, i, p);
		if (item != NULL)
		{
			if (!rectFrom)
			{
				rectFrom = &item->window.rect;
				//if there are more than one of these with the same name, they'll all use the FIRST one's FROM.
			}
			item->window.flags |= WINDOW_INTRANSITION | WINDOW_VISIBLE;
			item->window.offsetTime = time;
			memcpy(&item->window.rectClient, rectFrom, sizeof(rectDef_t));
			memcpy(&item->window.rectEffects, rectTo, sizeof(rectDef_t));
			item->window.rectEffects2.x = fabs(rectTo->x - rectFrom->x) / amt;
			item->window.rectEffects2.y = fabs(rectTo->y - rectFrom->y) / amt;
			item->window.rectEffects2.w = fabs(rectTo->w - rectFrom->w) / amt;
			item->window.rectEffects2.h = fabs(rectTo->h - rectFrom->h) / amt;
			Item_UpdatePosition(item);
		}
	}
}

/*
=================
Menu_TransitionItemByName
=================
*/
//JLF MOVED
#define _TRANS3
#ifdef _TRANS3
static void Menu_Transition3ItemByName(menuDef_t* menu, const char* p, const float minx, const float miny, const float minz,
	const float maxx, const float maxy, const float maxz, const float fovtx,
	const float fovty,
	const int time, const float amt)
{
	const int count = Menu_ItemsMatchingGroup(menu, p);
	for (int i = 0; i < count; i++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber(menu, i, p);
		if (item != NULL)
		{
			if (item->type == ITEM_TYPE_MODEL || item->type == ITEM_TYPE_MODEL_ITEM)
			{
#ifdef SP_GAME
				const auto modelptr = static_cast<modelDef_t*>(item->typeData);
#else
				modelDef_t* modelptr = item->typeData.model;
#endif

				item->window.flags |= WINDOW_INTRANSITIONMODEL | WINDOW_VISIBLE;
				item->window.offsetTime = time;
				modelptr->fov_x2 = fovtx;
				modelptr->fov_y2 = fovty;
				VectorSet(modelptr->g2maxs2, maxx, maxy, maxz);
				VectorSet(modelptr->g2mins2, minx, miny, minz);

				modelptr->g2maxsEffect[0] = fabs(modelptr->g2maxs2[0] - modelptr->g2maxs[0]) / amt;
				modelptr->g2maxsEffect[1] = fabs(modelptr->g2maxs2[1] - modelptr->g2maxs[1]) / amt;
				modelptr->g2maxsEffect[2] = fabs(modelptr->g2maxs2[2] - modelptr->g2maxs[2]) / amt;

				modelptr->g2minsEffect[0] = fabs(modelptr->g2mins2[0] - modelptr->g2mins[0]) / amt;
				modelptr->g2minsEffect[1] = fabs(modelptr->g2mins2[1] - modelptr->g2mins[1]) / amt;
				modelptr->g2minsEffect[2] = fabs(modelptr->g2mins2[2] - modelptr->g2mins[2]) / amt;

				modelptr->fov_Effectx = fabs(modelptr->fov_x2 - modelptr->fov_x) / amt;
				modelptr->fov_Effecty = fabs(modelptr->fov_y2 - modelptr->fov_y) / amt;
			}
		}
	}
}

#endif

#ifndef SP_GAME
#define MAX_DEFERRED_SCRIPT		2048

char ui_deferredScript[MAX_DEFERRED_SCRIPT];
itemDef_t* ui_deferredScriptItem = NULL;
#endif

/*
=================
Menu_OrbitItemByName
=================
*/
static void Menu_OrbitItemByName(menuDef_t* menu, const char* p, const float x, const float y, const float cx, const float cy,
	const int time)
{
	const int count = Menu_ItemsMatchingGroup(menu, p);
	for (int i = 0; i < count; i++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber(menu, i, p);
		if (item != NULL)
		{
			item->window.flags |= WINDOW_ORBITING | WINDOW_VISIBLE;
			item->window.offsetTime = time;
			item->window.rectEffects.x = cx;
			item->window.rectEffects.y = cy;
			item->window.rectClient.x = x;
			item->window.rectClient.y = y;
			Item_UpdatePosition(item);
		}
	}
}

void Menu_ItemDisable(menuDef_t* menu, const char* name, const qboolean disableFlag)
{
	const int count = Menu_ItemsMatchingGroup(menu, name);
	// Loop through all items that have this name
	for (int j = 0; j < count; j++)
	{
		itemDef_t* itemFound = Menu_GetMatchingItemByNumber(menu, j, name);
		if (itemFound != NULL)
		{
			itemFound->disabled = disableFlag;
			// Just in case it had focus
			itemFound->window.flags &= ~WINDOW_MOUSEOVER;
		}
	}
}

/*
=================
Rect_Parse
=================
*/
#ifdef SP_GAME
qboolean Rect_Parse(const char** p, rectDef_t* r)
{
	if (!COM_ParseFloat(p, &r->x))
	{
		if (!COM_ParseFloat(p, &r->y))
		{
			if (!COM_ParseFloat(p, &r->w))
			{
				if (!COM_ParseFloat(p, &r->h))
				{
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

static qboolean Script_SetItemRect(itemDef_t* item, const char** args)
{
	const char* itemname = nullptr;
	rectDef_t rect;

	// expecting type of color to set and 4 args for the color
	if (String_Parse(args, &itemname))
	{
		const int count = Menu_ItemsMatchingGroup(static_cast<menuDef_t*>(item->parent), itemname);
#else
qboolean Rect_Parse(char** p, rectDef_t* r)
{
	if (Float_Parse(p, &r->x))
	{
		if (Float_Parse(p, &r->y))
		{
			if (Float_Parse(p, &r->w))
			{
				if (Float_Parse(p, &r->h))
				{
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

static qboolean Script_SetItemRect(itemDef_t* item, char** args)
{
	const char* itemname = NULL;
	rectDef_t rect = { 0 };

	// expecting type of color to set and 4 args for the color
	if (String_Parse(args, &itemname))
	{
		const int count = Menu_ItemsMatchingGroup(item->parent, itemname);
#endif

		if (!Rect_Parse(args, &rect))
		{
			return qtrue;
		}

#ifdef SP_GAME
		for (int j = 0; j < count; j++)
		{
			itemDef_t* item2 = Menu_GetMatchingItemByNumber(static_cast<menuDef_t*>(item->parent), j, itemname);
#else
		const menuDef_t* menu = (menuDef_t*)item->parent;

		for (int j = 0; j < count; j++)
		{
			itemDef_t* item2 = Menu_GetMatchingItemByNumber(menu, j, itemname);
#endif
			if (item2 != NULL)
			{
				const rectDef_t* out = &item2->window.rect;

				if (out)
				{
#ifdef SP_GAME
					item2->window.rect.x = rect.x;
					item2->window.rect.y = rect.y;
#else
					item2->window.rect.x = rect.x + menu->window.rect.x;
					item2->window.rect.y = rect.y + menu->window.rect.y;
#endif
					item2->window.rect.w = rect.w;
					item2->window.rect.h = rect.h;
				}
			}
		}
	}
	return qtrue;
}

#ifdef SP_GAME
/*
=================
Script_SetItemBackground
=================
*/
static qboolean Script_SetItemBackground(itemDef_t* item, const char** args)
{
#else
static qboolean Script_SetItemBackground(itemDef_t* item, char** args)
{
#endif
	const char* itemName = NULL;
	const char* name = NULL;

	// expecting name of shader
	if (String_Parse(args, &itemName) && String_Parse(args, &name))
	{
#ifdef SP_GAME
		Menu_SetItemBackground(static_cast<menuDef_t*>(item->parent), itemName, name);
	}
	return qtrue;
}

/*
=================
Script_SetItemText
=================
*/
static qboolean Script_SetItemText(itemDef_t* item, const char** args)
{
#else
		Menu_SetItemBackground(item->parent, itemName, name);
	}
	return qtrue;
}

static qboolean Script_SetItemText(itemDef_t* item, char** args)
{
#endif
	const char* itemName = NULL;
	const char* text = NULL;

	// expecting text
	if (String_Parse(args, &itemName) && String_Parse(args, &text))
	{
#ifdef SP_GAME
		Menu_SetItemText(static_cast<menuDef_t*>(item->parent), itemName, text);
	}
	return qtrue;
}

/*
=================
Script_FadeIn
=================
*/
static qboolean Script_FadeIn(itemDef_t* item, const char** args)
{
#else
		Menu_SetItemText(item->parent, itemName, text);
	}
	return qtrue;
}

static qboolean Script_FadeIn(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	if (String_Parse(args, &name))
	{
#ifdef SP_GAME
		Menu_FadeItemByName(static_cast<menuDef_t*>(item->parent), name, qfalse);
	}

	return qtrue;
}

/*
=================
Script_FadeOut
=================
*/
static qboolean Script_FadeOut(itemDef_t* item, const char** args)
{
#else
		Menu_FadeItemByName(item->parent, name, qfalse);
	}

	return qtrue;
}

static qboolean Script_FadeOut(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	if (String_Parse(args, &name))
	{
#ifdef SP_GAME
		Menu_FadeItemByName(static_cast<menuDef_t*>(item->parent), name, qtrue);
	}

	return qtrue;
}

/*
=================
Script_Show
=================
*/
static qboolean Script_Show(itemDef_t* item, const char** args)
{
#else
		Menu_FadeItemByName(item->parent, name, qtrue);
	}
	return qtrue;
}

static qboolean Script_Show(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	if (String_Parse(args, &name))
	{
#ifdef SP_GAME
		Menu_ShowItemByName(static_cast<menuDef_t*>(item->parent), name, qtrue);
	}

	return qtrue;
}

/*
=================
Script_ShowMenu
=================
*/
static qboolean Script_ShowMenu(itemDef_t* item, const char** args)
{
	const char* name = nullptr;
	if (String_Parse(args, &name))
	{
		Menus_ShowItems(name);
	}

	return qtrue;
}

/*
=================
Script_Hide
=================
*/
static qboolean Script_Hide(itemDef_t* item, const char** args)
{
#else
		Menu_ShowItemByName(item->parent, name, qtrue);
	}
	return qtrue;
}

static qboolean Script_Hide(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	if (String_Parse(args, &name))
	{
#ifdef SP_GAME
		Menu_ShowItemByName(static_cast<menuDef_t*>(item->parent), name, qfalse);
	}

	return qtrue;
}

/*
=================
Script_SetColor
=================
*/
static qboolean Script_SetColor(itemDef_t* item, const char** args)
{
#else
		Menu_ShowItemByName(item->parent, name, qfalse);
	}
	return qtrue;
}

static qboolean Script_SetColor(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	float f = 0.0f;

	// expecting type of color to set and 4 args for the color
	if (String_Parse(args, &name))
	{
		vec4_t* out = NULL;
		if (Q_stricmp(name, "backcolor") == 0)
		{
			out = &item->window.backColor;
			item->window.flags |= WINDOW_BACKCOLORSET;
		}
		else if (Q_stricmp(name, "forecolor") == 0)
		{
			out = &item->window.foreColor;
			item->window.flags |= WINDOW_FORECOLORSET;
		}
		else if (Q_stricmp(name, "bordercolor") == 0)
		{
			out = &item->window.borderColor;
		}

		if (out)
		{
			for (int i = 0; i < 4; i++)
			{
#ifdef SP_GAME
				//				if (!Float_Parse(args, &f))
				if (COM_ParseFloat(args, &f))
				{
#else
				if (!Float_Parse(args, &f))
				{
#endif
					return qtrue;
				}
				(*out)[i] = f;
			}
		}
	}

	return qtrue;
}

#ifdef SP_GAME
/*
=================
Script_Open
=================
*/
static qboolean Script_Open(itemDef_t* item, const char** args)
{
#else
static qboolean Script_Open(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	if (String_Parse(args, &name))
	{
		Menus_OpenByName(name);
	}

	return qtrue;
}

#ifdef SP_GAME
static qboolean Script_OpenGoToMenu(itemDef_t* item, const char** args)
{
	Menus_OpenByName(GoToMenu); // Give warning
	return qtrue;
}

/*
=================
Script_Close
=================
*/
static qboolean Script_Close(itemDef_t* item, const char** args)
{
#else
void Menus_CloseAll();

static qboolean Script_Close(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	if (String_Parse(args, &name))
	{
		if (Q_stricmp(name, "all") == 0)
		{
			Menus_CloseAll();
		}
		else
		{
			Menus_CloseByName(name);
		}
	}

	return qtrue;
}

#ifdef SP_GAME
/*
=================
Script_Activate
=================
*/
static qboolean Script_Activate(itemDef_t* item, const char** args)
{
	const char* name = nullptr, * menu = nullptr;

	if (String_Parse(args, &menu))
	{
		if (String_Parse(args, &name))
		{
			Item_ActivateByName(menu, name);
		}
	}

	return qtrue;
}

/*
=================
Script_SetBackground
=================
*/
static qboolean Script_SetBackground(itemDef_t* item, const char** args)
{
#else
static qboolean Script_SetBackground(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	// expecting name to set asset to
	if (String_Parse(args, &name))
	{
		item->window.background = DC->registerShaderNoMip(name);
	}

	return qtrue;
}

#ifdef SP_GAME
/*
=================
Script_SetAsset
=================
*/
static qboolean Script_SetAsset(itemDef_t* item, const char** args)
{
#else
static qboolean Script_SetAsset(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	// expecting name to set asset to
	if (String_Parse(args, &name))
	{
		// check for a model
		if (item->type == ITEM_TYPE_MODEL || item->type == ITEM_TYPE_MODEL_ITEM)
		{
		}
	}

	return qtrue;
}

#ifdef SP_GAME
/*
=================
Script_SetFocus
=================
*/
static qboolean Script_SetFocus(itemDef_t* item, const char** args)
{
#else
qboolean Int_Parse(char** p, int* i);

// Set item disable flags
static qboolean Script_Disable(itemDef_t* item, char** args)
{
	char* name = NULL;
	int value = 0;

	if (String_Parse(args, &name))
	{
		// Is is specifying a cvar to get the item name from?
		char buff[1024] = { 0 }; // outside the if: name may point into it below
		if (name[0] == '*')
		{
			name += 1;
			DC->getCVarString(name, buff, sizeof buff);
			name = buff;
		}

		if (Int_Parse(args, &value))
		{
			menuDef_t* menu = Menu_GetFocused();
			Menu_ItemDisable(menu, name, value);
		}
	}

	return qtrue;
}

// Scale the given item instantly.
static qboolean Script_Scale(itemDef_t* item, char** args)
{
	const char* name = NULL;
	float scale = 0.0f;
	rectDef_t rectTo = { 0 };

	if (String_Parse(args, &name))
	{
		// Is is specifying a cvar to get the item name from?
		char buff[1024] = { 0 }; // outside the if: name may point into it below
		if (name[0] == '*')
		{
			name += 1;
			DC->getCVarString(name, buff, sizeof buff);
			name = buff;
		}

		const int count = Menu_ItemsMatchingGroup(item->parent, name);

		if (Float_Parse(args, &scale))
		{
			for (int j = 0; j < count; j++)
			{
				const itemDef_t* itemFound = Menu_GetMatchingItemByNumber(item->parent, j, name);
				if (itemFound != NULL)
				{
					rectTo.h = itemFound->window.rect.h * scale;
					rectTo.w = itemFound->window.rect.w * scale;

					rectTo.x = itemFound->window.rect.x + (itemFound->window.rect.h - rectTo.h) / 2;
					rectTo.y = itemFound->window.rect.y + (itemFound->window.rect.w - rectTo.w) / 2;

					Menu_TransitionItemByName(item->parent, name, 0, &rectTo, 1, 1);
				}
			}
		}
	}

	return qtrue;
}

static qboolean Script_SetFocus(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;

	if (String_Parse(args, &name))
	{
#ifdef SP_GAME
		itemDef_t* focus_item = Menu_FindItemByName(static_cast<menuDef_t*>(item->parent), name);
#else
		itemDef_t* focus_item = Menu_FindItemByName(item->parent, name);
#endif
		if (focus_item && !(focus_item->window.flags & WINDOW_DECORATION) && !(focus_item->window.flags &
			WINDOW_HASFOCUS))
		{
#ifdef SP_GAME
			Menu_ClearFocus(static_cast<menuDef_t*>(item->parent));
#else
			Menu_ClearFocus(item->parent);
#endif
			//JLF
			focus_item->window.flags |= WINDOW_HASFOCUS;
			//END JLF

			if (focus_item->onFocus)
			{
				Item_RunScript(focus_item, focus_item->onFocus);
			}
			if (DC->Assets.itemFocusSound)
			{
				DC->startLocalSound(DC->Assets.itemFocusSound, CHAN_LOCAL_SOUND);
			}
		}
	}

	return qtrue;
}

#ifdef SP_GAME
/*
=================
Script_SetItemFlag
=================
*/
static qboolean Script_SetItemFlag(itemDef_t* item, const char** args)
{
	const char* itemName = nullptr, * number = nullptr;

	if (String_Parse(args, &itemName))
	{
		item = Menu_FindItemByName(static_cast<menuDef_t*>(item->parent), itemName);

		if (String_Parse(args, &number))
		{
			const int amount = atoi(number);
			item->window.flags |= amount;
		}
	}

	return qtrue;
}

void UI_SetItemVisible(menuDef_t* menu, const char* itemname, const qboolean visible)
{
	const int count = Menu_ItemsMatchingGroup(menu, itemname);

	for (int j = 0; j < count; j++)
	{
		itemDef_t* item = Menu_GetMatchingItemByNumber(menu, j, itemname);
		if (item != nullptr)
		{
			if (visible == qtrue)
			{
				item->window.flags |= WINDOW_VISIBLE;
			}
			else
			{
				item->window.flags &= ~WINDOW_VISIBLE;
			}
		}
	}
}

void UI_SetItemColor(itemDef_t* item, const char* itemname, const char* name, vec4_t color)
{
	const int count = Menu_ItemsMatchingGroup(static_cast<menuDef_t*>(item->parent), itemname);

	for (int j = 0; j < count; j++)
	{
		itemDef_t* item2 = Menu_GetMatchingItemByNumber(static_cast<menuDef_t*>(item->parent), j, itemname);
		if (item2 != nullptr)
		{
			vec4_t* out = nullptr;
			if (Q_stricmp(name, "backcolor") == 0)
			{
				out = &item2->window.backColor;
			}
			else if (Q_stricmp(name, "forecolor") == 0)
			{
				out = &item2->window.foreColor;
				item2->window.flags |= WINDOW_FORECOLORSET;
			}
			else if (Q_stricmp(name, "bordercolor") == 0)
			{
				out = &item2->window.borderColor;
			}

			if (out)
			{
				for (int i = 0; i < 4; i++)
				{
					(*out)[i] = color[i];
				}
			}
		}
	}
}

/*
=================
Script_SetItemColor
=================
*/
static qboolean Script_SetItemColor(itemDef_t* item, const char** args)
{
	const char* itemname = nullptr;
	const char* name = nullptr;
	vec4_t color;

	// expecting type of color to set and 4 args for the color
	if (String_Parse(args, &itemname) && String_Parse(args, &name))
	{
		if (COM_ParseVec4(args, &color))
		{
			return qtrue;
		}

		UI_SetItemColor(item, itemname, name, color);
	}

	return qtrue;
}

/*
=================
Script_Defer

Defers the rest of the script based on the defer condition.  The deferred
portion of the script can later be run with the "rundeferred"
=================
*/
static qboolean Script_Defer(itemDef_t* item, const char** args)
{
	// Should the script be deferred?
	if (DC->deferScript(args))
	{
		// Need the item the script was being run on
		uiInfo.deferredScriptItem = item;

		// Save the rest of the script
		Q_strncpyz(uiInfo.deferredScript, *args, MAX_DEFERRED_SCRIPT);

		// No more running
		return qfalse;
	}

	// Keep running the script, its ok
	return qtrue;
}

/*
=================
Script_RunDeferred

Runs the last deferred script, there can only be one script deferred at a
time so be careful of recursion
=================
*/
static qboolean Script_RunDeferred(itemDef_t* item, const char** args)
{
	// Make sure there is something to run.
	if (!uiInfo.deferredScript[0] || !uiInfo.deferredScriptItem)
	{
		return qtrue;
	}

	// Run the deferred script now
	Item_RunScript(uiInfo.deferredScriptItem, uiInfo.deferredScript);

	return qtrue;
}

/*
=================
Script_Delay

Delays the rest of the script for the specified amount of time
=================
*/
static qboolean Script_Delay(itemDef_t* item, const char** args)
{
	int time = 0;

	if (Int_Parse(args, &time))
	{
		item->window.flags |= WINDOW_SCRIPTWAITING;
		item->window.delayTime = DC->realTime + time; // Flag to set delay time on next paint
		item->window.delayedScript = (char*)*args; // Copy current location, we'll resume executing here later
	}
	else
	{
		Com_Printf(S_COLOR_YELLOW"WARNING: Script_Delay: error parsing\n");
	}

	// Stop running
	return qfalse;
}

/*
=================
Script_Transition

transition		rtvscr		321 0 202 264  415 0 202 264  20 25
=================
*/
static qboolean Script_Transition(itemDef_t* item, const char** args)
{
	const char* name = nullptr;
	rectDef_t rectFrom, rectTo;
	int time = 0;
	float amt = 0.0f;

	if (String_Parse(args, &name))
	{
		if (ParseRect(args, &rectFrom) && ParseRect(args, &rectTo) && Int_Parse(args, &time) && !
			COM_ParseFloat(args, &amt))
		{
			Menu_TransitionItemByName(static_cast<menuDef_t*>(item->parent), name, &rectFrom, &rectTo, time, amt);
		}
		else
		{
			Com_Printf(S_COLOR_YELLOW"WARNING: Script_Transition: error parsing '%s'\n", name);
		}
	}

	return qtrue;
}

/*
=================
Script_Transition2
uses current origin instead of specifing a starting origin

transition2		lfvscr		25 0 202 264  20 25
=================
*/
static qboolean Script_Transition2(itemDef_t* item, const char** args)
{
	const char* name = nullptr;
	rectDef_t rectTo;
#else
/*
=================
Script_Defer

Defers the rest of the script based on the defer condition.  The deferred
portion of the script can later be run with the "rundeferred"
=================
*/
static qboolean Script_Defer(itemDef_t* item, char** args)
{
	// Should the script be deferred?
	if (DC->deferScript(args))
	{
		// Need the item the script was being run on
		// Esc and the accept key run their script on an item that is gone when the key press is over: keep a copy of that one,
		// or "rundeferred" (Discard in the video settings warning) reads freed stack memory and crashes
		static itemDef_t deferredItem;
		const menuDef_t* parent = item->parent;
		int i = 0;

		while (parent && i < parent->itemCount && parent->items[i] != item)
		{
			i++;
		}
		if (parent && i == parent->itemCount)
		{
			deferredItem = *item;
			item = &deferredItem;
		}
		ui_deferredScriptItem = item;

		// Save the rest of the script
		Q_strncpyz(ui_deferredScript, *args, MAX_DEFERRED_SCRIPT);

		// No more running
		return qfalse;
	}

	// Keep running the script, its ok
	return qtrue;
}

/*
=================
Script_RunDeferred

Runs the last deferred script, there can only be one script deferred at a
time so be careful of recursion
=================
*/
static qboolean Script_RunDeferred(itemDef_t* item, char** args)
{
	// Make sure there is something to run.
	if (!ui_deferredScript[0] || !ui_deferredScriptItem)
	{
		return qtrue;
	}

	// Run the deferred script now
	Item_RunScript(ui_deferredScriptItem, ui_deferredScript);

	return qtrue;
}

static qboolean Script_Transition(itemDef_t* item, char** args)
{
	const char* name = NULL;
	rectDef_t rectFrom = { 0 }, rectTo = { 0 };
	int time = 0;
	float amt = 0.0f;

	if (String_Parse(args, &name))
	{
		if (Rect_Parse(args, &rectFrom) && Rect_Parse(args, &rectTo) && Int_Parse(args, &time) &&
			Float_Parse(args, &amt))
		{
			Menu_TransitionItemByName(item->parent, name, &rectFrom, &rectTo, time, amt);
		}
	}

	return qtrue;
}

static qboolean Script_SetPlayerModel(itemDef_t* item, char** args)
{
	const char* name = NULL;
	if (String_Parse(args, &name))
	{
		DC->setCVar("model", name);
	}

	return qtrue;
}
qboolean ParseRect(const char** p, rectDef_t* r);

/*
=================
Script_Transition2
uses current origin instead of specifing a starting origin

transition2		lfvscr		25 0 202 264  20 25
=================
*/
static qboolean Script_Transition2(itemDef_t* item, char** args)
{
	const char* name = NULL;
	rectDef_t rectTo = { 0 };
#endif
	int time = 0;
	float amt = 0.0f;

	if (String_Parse(args, &name))
	{
		if (ParseRect(args, &rectTo) && Int_Parse(args, &time) && !COM_ParseFloat(args, &amt))
		{
#ifdef SP_GAME
			Menu_TransitionItemByName(static_cast<menuDef_t*>(item->parent), name, nullptr, &rectTo, time, amt);
#else
			Menu_TransitionItemByName(item->parent, name, 0, &rectTo, time, amt);
#endif
		}
		else
		{
			Com_Printf(S_COLOR_YELLOW"WARNING: Script_Transition2: error parsing '%s'\n", name);
		}
	}

	return qtrue;
}

#ifdef _TRANS3
#ifdef SP_GAME
/*
JLF MPMOVED
=================
Script_Transition3

used exclusively with model views
uses current origin instead of specifing a starting origin

transition3		lfvscr		(min extent) (max extent) (fovx,y)  20 25
=================
*/
static qboolean Script_Transition3(itemDef_t* item, const char** args)
{
	const char* name = nullptr;
	const char* value = nullptr;
#else
/*
JLF
=================
Script_Transition3

used exclusively with model views
uses current origin instead of specifing a starting origin

transition3		lfvscr		(min extent) (max extent) (fovx,y)  20 25
=================
*/
static qboolean Script_Transition3(itemDef_t* item, char** args)
{
	const char* name = NULL, * value = NULL;
#endif

	if (String_Parse(args, &name))
	{
		if (String_Parse(args, &value))
		{
			const float minx = atof(value);
			if (String_Parse(args, &value))
			{
				const float miny = atof(value);
				if (String_Parse(args, &value))
				{
					const float minz = atof(value);
					if (String_Parse(args, &value))
					{
						const float maxx = atof(value);
						if (String_Parse(args, &value))
						{
							const float maxy = atof(value);
							if (String_Parse(args, &value))
							{
								const float maxz = atof(value);
								if (String_Parse(args, &value))
								{
									const float fovtx = atof(value);
									if (String_Parse(args, &value))
									{
										const float fovty = atof(value);

										if (String_Parse(args, &value))
										{
											const int time = atoi(value);
											if (String_Parse(args, &value))
											{
												const float amt = atof(value);
												//set up the variables
#ifdef SP_GAME
												Menu_Transition3ItemByName(static_cast<menuDef_t*>(item->parent),
													name,
													minx, miny, minz,
													maxx, maxy, maxz,
													fovtx, fovty,
													time, amt);
#else
												Menu_Transition3ItemByName(item->parent,
													name,
													minx, miny, minz,
													maxx, maxy, maxz,
													fovtx, fovty,
													time, amt);
#endif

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
		}
	}
	if (name)
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: Script_Transition2: error parsing '%s'\n", name);
	}
	return qtrue;
}
#endif

#ifdef SP_GAME
extern void Item_RunScript(itemDef_t* item_item, const char* s); //from ui_shared;

//only works on some feeders
static int GetCurrentFeederIndex(itemDef_t* item)
{
	const float feederID = item->special;
	const char* name = nullptr;
	int i = 0, max = 0;

	if (feederID == FEEDER_PLAYER_SPECIES)
	{
		return uiInfo.playerSpeciesIndex;
	}
	if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		name = Cvar_VariableString("ui_char_skin_head");
		max = uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount;
		for (i = 0; i < max; i++)
		{
			if (!Q_stricmp(name, uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[i].name))
			{
				return i;
			}
		}
		return -1;
	}
	if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		name = Cvar_VariableString("ui_char_skin_torso");
		max = uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount;
		for (i = 0; i < max; i++)
		{
			if (!Q_stricmp(name, uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[i].name))
			{
				return i;
			}
		}
		return -1;
	}
	if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		name = Cvar_VariableString("ui_char_skin_legs");
		max = uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount;
		for (i = 0; i < max; i++)
		{
			if (!Q_stricmp(name, uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[i].name))
			{
				return i;
			}
		}
		return -1;
	}
	if (feederID == FEEDER_COLORCHOICES)
	{
		const int currR = Cvar_VariableIntegerValue("ui_char_color_red");
		const int currG = Cvar_VariableIntegerValue("ui_char_color_green");
		const int currB = Cvar_VariableIntegerValue("ui_char_color_blue");

		max = uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount;
		for (i = 0; i < max; i++)
		{
			Item_RunScript(item, uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[i].actionText);
			const int newR = Cvar_VariableIntegerValue("ui_char_color_red");
			const int newG = Cvar_VariableIntegerValue("ui_char_color_green");
			const int newB = Cvar_VariableIntegerValue("ui_char_color_blue");
			if (currR == newR && currG == newG && currB == newB)
				return i;
		}
		return -1;
	}

	return -1;
}

static qboolean Script_IncrementFeeder(itemDef_t* item, const char** args)
{
	const int feedercount = uiInfo.uiDC.feederCount(item->special);
	int value = GetCurrentFeederIndex(item);
	value++;
	if (value >= feedercount)
		value = 0;
	DC->feederSelection(item->special, value, item);
	return qtrue;
}

static qboolean Script_DecrementFeeder(itemDef_t* item, const char** args)
{
	const int feedercount = uiInfo.uiDC.feederCount(item->special);
	int value = GetCurrentFeederIndex(item);
	value--;
	if (value < 0)
		value = feedercount - 1;
	DC->feederSelection(item->special, value, item);
	return qtrue;
}

/*
=================
Script_SetCvar
=================
*/
static qboolean Script_SetCvar(itemDef_t* item, const char** args)
{
#else
static qboolean Script_SetCvar(itemDef_t* item, char** args)
{
#endif
	const char* cvar = NULL, * val = NULL;
	if (String_Parse(args, &cvar) && String_Parse(args, &val))
	{
#ifdef SP_GAME
		if (!Q_stricmp(val, "(NULL)"))
		{
			DC->setCVar(cvar, "");
		}
		else
		{
			DC->setCVar(cvar, val);
		}
	}

	return qtrue;
}

/*
=================
Script_Exec
=================
*/
static qboolean Script_Exec(itemDef_t* item, const char** args)
{
	const char* val = nullptr;
	if (String_Parse(args, &val))
	{
#else
		DC->setCVar(cvar, val);
	}
	return qtrue;
}

static qboolean Script_SetCvarToCvar(itemDef_t* item, char** args)
{
	const char* cvar = NULL, * val = NULL;
	if (String_Parse(args, &cvar) && String_Parse(args, &val))
	{
		char cvarBuf[1024] = { 0 };
		DC->getCVarString(val, cvarBuf, sizeof cvarBuf);
		DC->setCVar(cvar, cvarBuf);
	}
	return qtrue;
}

static qboolean Script_Exec(itemDef_t* item, char** args)
{
	char* val = NULL;
	if (String_Parse(args, &val))
	{
		char* s = strstr(val, "vstr");
		if (s)
		{
			char buf[MAX_QPATH] = { 0 };
			s += 5;
			DC->getCVarString(s, buf, MAX_QPATH);
			strcpy(val, buf);
		}
		//MP doesn't apprenently doesn't like the maptransition command.  use map instead
		s = strstr(val, "maptransition");
		if (s)
		{
			s += 14;
			strcpy(val, va("map %s", s));
		}
#endif
		DC->executeText(EXEC_APPEND, va("%s ; ", val));
	}

	return qtrue;
}

#ifdef SP_GAME
/*
=================
Script_Play
=================
*/
static qboolean Script_Play(itemDef_t* item, const char** args)
{
#else
static qboolean Script_Play(itemDef_t* item, char** args)
{
#endif
	const char* val = NULL;
	if (String_Parse(args, &val))
	{
#ifdef SP_GAME
		DC->startLocalSound(DC->registerSound(val, qfalse), CHAN_AUTO);
	}

	return qtrue;
}

/*
=================
Script_PlayVoice
=================
*/
static qboolean Script_PlayVoice(itemDef_t* item, const char** args)
{
#else
		DC->startLocalSound(DC->registerSound(val), CHAN_AUTO);
	}
	return qtrue;
}

static qboolean Script_PlayVoice(itemDef_t* item, char** args)
{
#endif
	//this is for playing voices on whatever ghoul2 model is currently playing on the screen
	const char* val = NULL;
	if (String_Parse(args, &val))
	{
#ifdef SP_GAME
		DC->startLocalSound(DC->registerSound(val, qfalse), CHAN_VOICE);
	}

	return qtrue;
}

/*
=================
Script_StopVoice
=================
*/
static qboolean Script_StopVoice(itemDef_t* item, const char** args)
{
	DC->startLocalSound(uiInfo.uiDC.Assets.nullSound, CHAN_VOICE);

	return qtrue;
}

/*
=================
Script_Orbit
=================
*/
static qboolean Script_Orbit(itemDef_t* item, const char** args)
{
#else
		DC->startLocalSound(DC->registerSound(val), CHAN_VOICE);
	}
	return qtrue;
}

static qboolean Script_Orbit(itemDef_t* item, char** args)
{
#endif
	const char* name = NULL;
	float cx = 0.0f, cy = 0.0f, x = 0.0f, y = 0.0f;
	int time = 0;

	if (String_Parse(args, &name))
	{
#ifdef SP_GAME
		//		if ( Float_Parse(args, &x) && Float_Parse(args, &y) && Float_Parse(args, &cx) && Float_Parse(args, &cy) && Int_Parse(args, &time) )
		if (!COM_ParseFloat(args, &x) && !COM_ParseFloat(args, &y) && !COM_ParseFloat(args, &cx) && !
			COM_ParseFloat(args, &cy) && Int_Parse(args, &time))
		{
			Menu_OrbitItemByName(static_cast<menuDef_t*>(item->parent), name, x, y, cx, cy, time);
		}
	}

	return qtrue;
}

commandDef_t commandList[] =
{
	{ "activate", &Script_Activate }, // menu
	{ "close", &Script_Close }, // menu
	{ "exec", &Script_Exec }, // group/name
	{ "fadein", &Script_FadeIn }, // group/name
	{ "fadeout", &Script_FadeOut }, // group/name
	{ "hide", &Script_Hide }, // group/name
	{ "open", &Script_Open }, // menu
	{ "openGoToMenu", &Script_OpenGoToMenu }, //
	{ "orbit", &Script_Orbit }, // group/name
	{ "play", &Script_Play }, // group/name
	{ "playVoice", &Script_PlayVoice }, // group/name
	{ "stopVoice", &Script_StopVoice }, // group/name
	{ "setasset", &Script_SetAsset }, // works on this
	{ "setbackground", &Script_SetBackground }, // works on this
	{ "setcolor", &Script_SetColor }, // works on this
	{ "setcvar", &Script_SetCvar }, // group/name
	{ "setfocus", &Script_SetFocus }, // sets this background color to team color
	{ "setitemcolor", &Script_SetItemColor }, // group/name
	{ "setitemflag", &Script_SetItemFlag }, // name
	{ "show", &Script_Show }, // group/name
	{ "showMenu", &Script_ShowMenu }, // menu
	{ "transition", &Script_Transition }, // group/name
	{ "transition2", &Script_Transition2 }, // group/name
	{ "setitembackground", &Script_SetItemBackground }, // group/name
	{ "setitemtext", &Script_SetItemText }, // group/name
	{ "setitemrect", &Script_SetItemRect }, // group/name
	{ "defer", &Script_Defer }, //
	{ "rundeferred", &Script_RunDeferred }, //
	{ "delay", &Script_Delay }, // works on this (script)
	{ "transition3", &Script_Transition3 }, // model exclusive transition
	{ "incrementfeeder", &Script_IncrementFeeder },
	{ "decrementfeeder", &Script_DecrementFeeder }
};

int scriptCommandCount = sizeof commandList / sizeof(commandDef_t);
#else
		if (Float_Parse(args, &x) && Float_Parse(args, &y) && Float_Parse(args, &cx) && Float_Parse(args, &cy) &&
			Int_Parse(args, &time))
		{
			Menu_OrbitItemByName(item->parent, name, x, y, cx, cy, time);
		}
	}

	return qtrue;
}
#endif

/*
===============
Item_Init
===============
*/
void Item_Init(itemDef_t* item)
{
	memset(item, 0, sizeof(itemDef_t));
	item->textscale = 0.55f;
	Window_Init(&item->window);
}

/*
===============
Item_Multi_Setting
===============
*/
static const char* Item_Multi_Setting(itemDef_t* item)
{
#ifdef SP_GAME
	const multiDef_t* multiPtr = static_cast<multiDef_t*>(item->typeData);
	if (multiPtr)
	{
		float value = 0;
		char buff[1024];
#else
	const multiDef_t* multiPtr = item->typeData.multi;
	if (multiPtr)
	{
		float value = 0;
		char buff[2048] = { 0 };
#endif
		if (multiPtr->strDef)
		{
			if (item->cvar)
			{
				DC->getCVarString(item->cvar, buff, sizeof buff);
			}
#ifdef SP_GAME
			else
			{
			}
#endif
		}
		else
		{
			if (item->cvar) // Was a cvar given?
			{
				value = DC->getCVarValue(item->cvar);
			}
#ifdef SP_GAME
			else
			{
				value = item->value;
			}
#endif
		}

		for (int i = 0; i < multiPtr->count; i++)
		{
			if (multiPtr->strDef)
			{
				if (Q_stricmp(buff, multiPtr->cvarStr[i]) == 0)
				{
					return multiPtr->cvarList[i];
				}
			}
			else
			{
				if (multiPtr->cvarValue[i] == value)
				{
					return multiPtr->cvarList[i];
				}
			}
		}
	}
	return "@MENUS_CUSTOM";
}

#ifdef SP_GAME
//---------------------------------------------------------------------------------------------------------
//		Item Keyword Parse functions
//---------------------------------------------------------------------------------------------------------

/*
===============
ItemParse_name
	name <string>
===============
*/
static qboolean ItemParse_name(itemDef_t* item)
{
	if (!PC_ParseStringMem((const char**)&item->window.name))
	{
		return qfalse;
	}

	return qtrue;
}

static int MenuFontToReal(int menuFontIndex)
{
	static int fonthandle_aurabesh;
	static int fonthandle_ergoec;
	static int fonthandle_anewhope;
	static int fonthandle_arialnb;

	static qboolean fontsRegistered = qfalse;

	if (!fontsRegistered)
	{ // Only try registering the fonts once
		fonthandle_aurabesh = UI_RegisterFont("aurabesh");
		fonthandle_ergoec = UI_RegisterFont("ergoec");
		fonthandle_anewhope = UI_RegisterFont("anewhope");
		fonthandle_arialnb = UI_RegisterFont("arialnb");

		fontsRegistered = qtrue;
	}

	// Default fonts from a clean installation
	switch (menuFontIndex) {
	case 1: return fonthandle_aurabesh;
	case 2: return fonthandle_ergoec;
	case 3: return fonthandle_anewhope;
	case 4: return fonthandle_arialnb;

	default:
		return DC->Assets.qhMediumFont;
	}
}

static qboolean ItemParse_font(itemDef_t* item)
{
	if (PC_ParseInt(&item->font))
	{
		return qfalse;
	}

	// Translate to real font
	item->font = MenuFontToReal(item->font);

	return qtrue;
}

/*
===============
ItemParse_focusSound
	name <string>
===============
*/
static qboolean ItemParse_focusSound(itemDef_t* item)
{
	const char* temp = nullptr;

	if (PC_ParseString(&temp))
	{
		return qfalse;
	}
	item->focusSound = DC->registerSound(temp, qfalse);
	return qtrue;
}

/*
===============
ItemParse_text
	text <string>
===============
*/
static qboolean ItemParse_text(itemDef_t* item)
{
	if (!PC_ParseStringMem((const char**)&item->text))
	{
		return qfalse;
	}

	return qtrue;
}

/*
===============
ItemParse_descText
	text <string>
===============
*/
static qboolean ItemParse_descText(itemDef_t* item)
{
	if (!PC_ParseStringMem(&item->descText))
	{
		return qfalse;
	}

	return qtrue;
}

/*
===============
ItemParse_text
	text <string>
===============
*/
static qboolean ItemParse_text2(itemDef_t* item)
{
	if (!PC_ParseStringMem((const char**)&item->text2))
	{
		return qfalse;
	}

	return qtrue;
}

/*
===============
ItemParse_group
	group <string>
===============
*/
static qboolean ItemParse_group(itemDef_t* item)
{
	if (!PC_ParseStringMem((const char**)&item->window.group))
	{
		return qfalse;
	}

	return qtrue;
}

/*
===============
ItemParse_asset_model
	asset_model <string>
===============
*/

qboolean ItemParse_asset_model_go(itemDef_t* item, const char* name)
{
	Item_ValidateTypeData(item);
	const modelDef_t* modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (strlen(name) >= 4 && !Q_stricmp(&name[strlen(name) - 4], ".glm"))
	{
		//it's a ghoul2 model then
		if (item->ghoul2.size() && item->ghoul2[0].mModelindex >= 0)
		{
			DC->g2_RemoveGhoul2Model(item->ghoul2, 0);
			item->flags &= ~ITF_G2VALID;
		}
		const int g2Model = DC->g2_InitGhoul2Model(item->ghoul2, name, 0, 0, 0, 0, 0);
		if (g2Model >= 0)
		{
			item->flags |= ITF_G2VALID;

			if (modelPtr->g2anim)
			{
				//does the menu request this model be playing an animation?
				DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", modelPtr->g2anim, qfalse);
			}
			if (modelPtr->g2skin)
			{
				DC->g2_SetSkin(&item->ghoul2[0], 0, modelPtr->g2skin);
				//this is going to set the surfs on/off matching the skin file
			}
		}
	}
	else if (!item->asset)
	{
		//guess it's just an md3
		item->asset = DC->registerModel(name);
		item->flags &= ~ITF_G2VALID;
	}
	return qtrue;
}

static qboolean ItemParse_asset_model(itemDef_t* item)
{
	const char* temp = nullptr;
	Item_ValidateTypeData(item);

	if (PC_ParseString(&temp))
	{
		return qfalse;
	}
	char modelPath[MAX_QPATH];

	if (!Q_stricmp(temp, "ui_char_model"))
	{
		Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm", Cvar_VariableString("g_char_model"));
	}
	else
	{
		Com_sprintf(modelPath, sizeof modelPath, temp);
	}
	return ItemParse_asset_model_go(item, modelPath);
}

/*
===============
ItemParse_asset_model
	asset_shader <string>
===============
*/
static qboolean ItemParse_asset_shader(itemDef_t* item)
{
	const char* temp = nullptr;

	if (PC_ParseString(&temp))
	{
		return qfalse;
	}
	item->asset = DC->registerShaderNoMip(temp);
	return qtrue;
}

/*
===============
ItemParse_asset_model
	model_origin <number> <number> <number>
===============
*/
static qboolean ItemParse_model_origin(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (PC_ParseFloat(&modelPtr->origin[0]))
	{
		if (PC_ParseFloat(&modelPtr->origin[1]))
		{
			if (PC_ParseFloat(&modelPtr->origin[2]))
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

/*
===============
ItemParse_model_fovx
	model_fovx <number>
===============
*/
static qboolean ItemParse_model_fovx(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (PC_ParseFloat(&modelPtr->fov_x))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_model_fovy
	model_fovy <number>
===============
*/
static qboolean ItemParse_model_fovy(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (PC_ParseFloat(&modelPtr->fov_y))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_model_rotation
	model_rotation <integer>
===============
*/
static qboolean ItemParse_model_rotation(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (PC_ParseInt(&modelPtr->rotationSpeed))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_model_angle
	model_angle <integer>
===============
*/
static qboolean ItemParse_model_angle(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (PC_ParseInt(&modelPtr->angle))
	{
		return qfalse;
	}
	return qtrue;
}

// model_g2mins <number> <number> <number>
static qboolean ItemParse_model_g2mins(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (!PC_ParseFloat(&modelPtr->g2mins[0]))
	{
		if (!PC_ParseFloat(&modelPtr->g2mins[1]))
		{
			if (!PC_ParseFloat(&modelPtr->g2mins[2]))
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// model_g2maxs <number> <number> <number>
static qboolean ItemParse_model_g2maxs(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (!PC_ParseFloat(&modelPtr->g2maxs[0]))
	{
		if (!PC_ParseFloat(&modelPtr->g2maxs[1]))
		{
			if (!PC_ParseFloat(&modelPtr->g2maxs[2]))
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// model_g2skin <string>
qboolean ItemParse_model_g2skin_go(itemDef_t* item, const char* skinName)
{
	Item_ValidateTypeData(item);
	const auto modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (!skinName || !skinName[0])
	{
		//it was parsed cor~rectly so still return true.
		modelPtr->g2skin = 0;
		DC->g2_SetSkin(&item->ghoul2[0], -1, 0); //turn off custom skin
		return qtrue;
	}

	modelPtr->g2skin = DC->registerSkin(skinName);
	if (item->ghoul2.IsValid())
	{
		DC->g2_SetSkin(&item->ghoul2[0], 0, modelPtr->g2skin);
		//this is going to set the surfs on/off matching the skin file
	}

	return qtrue;
}

static qboolean ItemParse_model_g2skin(itemDef_t* item)
{
	const char* skinName = nullptr;

	if (PC_ParseString(&skinName))
	{
		return qfalse;
	}

	return ItemParse_model_g2skin_go(item, skinName);
}
#else
/*
===============
Item Keyword Parse functions
===============
*/

// name <string>
static qboolean ItemParse_name(itemDef_t* item, const int handle)
{
	if (!PC_String_Parse(handle, &item->window.name))
	{
		return qfalse;
	}
	return qtrue;
}
void Item_ValidateTypeData(itemDef_t* item);

static qboolean ItemParse_font(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	if (!PC_Int_Parse(handle, &item->i_menu_font))
	{
		return qfalse;
	}
	return qtrue;
}

// name <string>
static qboolean ItemParse_focusSound(itemDef_t* item, const int handle)
{
	pc_token_t temp = { 0 };
	if (!trap->PC_ReadToken(handle, &temp))
	{
		return qfalse;
	}
	item->focusSound = DC->registerSound(temp.string);
	return qtrue;
}

// text <string>
static qboolean ItemParse_text(itemDef_t* item, const int handle)
{
	if (!PC_String_Parse(handle, &item->text))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_descText
	text <string>
===============
*/
static qboolean ItemParse_descText(itemDef_t* item, const int handle)
{
	if (!PC_String_Parse(handle, &item->descText))
	{
		return qfalse;
	}

	return qtrue;
}

/*
===============
ItemParse_text
	text <string>
===============
*/
static qboolean ItemParse_text2(itemDef_t* item, const int handle)
{
	if (!PC_String_Parse(handle, &item->text2))
	{
		return qfalse;
	}

	return qtrue;
}

// group <string>
static qboolean ItemParse_group(itemDef_t* item, const int handle)
{
	if (!PC_String_Parse(handle, &item->window.group))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_asset_model(itemDef_t* item, const int handle)
{
	int animRunLength = 0;
	pc_token_t temp = { 0 };

	Item_ValidateTypeData(item);

	if (!trap->PC_ReadToken(handle, &temp))
	{
		return qfalse;
	}

#ifdef UI_BUILD
	if (!Q_stricmp(temp.string, "ui_char_model"))
	{
		char modelPath[MAX_QPATH] = { 0 };
		char ui_char_model[MAX_QPATH] = { 0 };
		trap->Cvar_VariableStringBuffer("ui_char_model", ui_char_model, sizeof ui_char_model);
		Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm", ui_char_model);
		return ItemParse_asset_model_go(item, modelPath, &animRunLength);
	}
#endif
	return ItemParse_asset_model_go(item, temp.string, &animRunLength);
}

// asset_shader <string>
static qboolean ItemParse_asset_shader(itemDef_t* item, const int handle)
{
	pc_token_t temp = { 0 };
	if (!trap->PC_ReadToken(handle, &temp))
	{
		return qfalse;
	}
	item->asset = DC->registerShaderNoMip(temp.string);
	return qtrue;
}

// model_origin <number> <number> <number>
static qboolean ItemParse_model_origin(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (PC_Float_Parse(handle, &modelPtr->origin[0]))
	{
		if (PC_Float_Parse(handle, &modelPtr->origin[1]))
		{
			if (PC_Float_Parse(handle, &modelPtr->origin[2]))
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// model_fovx <number>
static qboolean ItemParse_model_fovx(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (!PC_Float_Parse(handle, &modelPtr->fov_x))
	{
		return qfalse;
	}
	return qtrue;
}

// model_fovy <number>
static qboolean ItemParse_model_fovy(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (!PC_Float_Parse(handle, &modelPtr->fov_y))
	{
		return qfalse;
	}
	return qtrue;
}

// model_rotation <integer>
static qboolean ItemParse_model_rotation(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (!PC_Int_Parse(handle, &modelPtr->rotationSpeed))
	{
		return qfalse;
	}
	return qtrue;
}

// model_angle <integer>
static qboolean ItemParse_model_angle(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (!PC_Int_Parse(handle, &modelPtr->angle))
	{
		return qfalse;
	}
	return qtrue;
}

// model_g2mins <number> <number> <number>
static qboolean ItemParse_model_g2mins(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (PC_Float_Parse(handle, &modelPtr->g2mins[0]))
	{
		if (PC_Float_Parse(handle, &modelPtr->g2mins[1]))
		{
			if (PC_Float_Parse(handle, &modelPtr->g2mins[2]))
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// model_g2maxs <number> <number> <number>
static qboolean ItemParse_model_g2maxs(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (PC_Float_Parse(handle, &modelPtr->g2maxs[0]))
	{
		if (PC_Float_Parse(handle, &modelPtr->g2maxs[1]))
		{
			if (PC_Float_Parse(handle, &modelPtr->g2maxs[2]))
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}
#endif

// model_g2anim <number>
qboolean ItemParse_model_g2anim_go(itemDef_t* item, const char* animName)
{
	int i = 0;

	Item_ValidateTypeData(item);
#ifdef SP_GAME
	const auto modelPtr = static_cast<modelDef_t*>(item->typeData);
#else
	modelDef_t* modelPtr = item->typeData.model;
#endif

	if (!animName || !animName[0])
	{
		//it was parsed correctly so still return true.
		return qtrue;
	}

	while (i < MAX_ANIMATIONS)
	{
		if (!Q_stricmp(animName, animTable[i].name))
		{
			//found it
			modelPtr->g2anim = animTable[i].id;
			return qtrue;
		}
		i++;
	}

	Com_Printf("Could not find '%s' in the anim table\n", animName);
	return qtrue;
}

#ifdef SP_GAME
static qboolean ItemParse_model_g2anim(itemDef_t* item)
{
	const char* animName = nullptr;

	if (PC_ParseString(&animName))
	{
		return qfalse;
	}

	return ItemParse_model_g2anim_go(item, animName);
}

/*
===============
ItemParse_rect
	rect <rectangle>
===============
*/
static qboolean ItemParse_rect(itemDef_t* item)
{
	if (!PC_ParseRect(&item->window.rectClient))
	{
		return qfalse;
	}

	return qtrue;
}

/*
===============
ItemParse_flag
	flag <integer>
===============
*/
/*
===========================
ItemParse_flag
- Parses a flag token and applies it to the item.
- Fixed MSVC C6385 by adding bounds checks and avoiding out-of-range access.
===========================
*/
static qboolean ItemParse_flag(itemDef_t* item)
{
	const char* tempStr = nullptr;

	/* Read next string token */
	if (PC_ParseString(&tempStr))
	{
		return qfalse;
	}

	/* Determine number of entries in itemFlags safely */
	const int itemFlagsCount = sizeof(itemFlags) / sizeof(itemFlags[0]);

	int i = 0;
	qboolean found = qfalse;

	/* Search for matching flag string */
	for (i = 0; i < itemFlagsCount; i++)
	{
		if (itemFlags[i].string == nullptr)
		{
			break; /* reached sentinel */
		}

		if (Q_stricmp(tempStr, itemFlags[i].string) == 0)
		{
			item->window.flags |= itemFlags[i].value;
			found = qtrue;
			break;
		}
	}

	/* If not found, warn safely */
	if (found == qfalse)
	{
		PC_ParseWarning(va("Unknown item flag value '%s'", tempStr));
	}

	return qtrue;
}

/*
===============
ItemParse_style
	style <integer>
===============
*/
static qboolean ItemParse_style(itemDef_t* item)
{
	const char* tempStr = nullptr;

	if (PC_ParseString(&tempStr))
	{
		return qfalse;
	}

	int i = 0;
	while (styles[i])
	{
		if (Q_stricmp(tempStr, styles[i]) == 0)
		{
			item->window.style = i;
			break;
		}
		i++;
	}

	if (styles[i] == nullptr)
	{
		PC_ParseWarning(va("Unknown item style value '%s'", tempStr));
	}

	return qtrue;
}

/*
===============
ItemParse_decoration
	decoration
===============
*/
static qboolean ItemParse_decoration(itemDef_t* item)
{
#else
// rect <rectangle>
static qboolean ItemParse_rect(itemDef_t* item, const int handle)
{
	if (!PC_Rect_Parse(handle, &item->window.rectClient))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===========================
ItemParse_flag

Safely parse a flag token and set the corresponding bit in item->window.flags.
Avoids out-of-bounds reads by using the compile-time size of itemFlags.
Returns qtrue on success, qfalse on parse failure.
===========================
*/
static qboolean ItemParse_flag(itemDef_t* item, const int handle)
{
	size_t i = 0;
	pc_token_t tempStr = { 0 };

	/* Read a token from the parser; explicit check for failure */
	if (trap->PC_ReadToken(handle, &tempStr) == 0)
	{
		return qfalse;
	}

	/* Determine number of entries in itemFlags safely at compile time */
	const size_t itemFlagsCount = sizeof(itemFlags) / sizeof(itemFlags[0]);

	/* Search for a matching flag string within bounds */
	for (i = 0; i < itemFlagsCount; ++i)
	{
		/* If the table uses a NULL sentinel, stop early */
		if (itemFlags[i].string == NULL)
		{
			break;
		}

		if (Q_stricmp(tempStr.string, itemFlags[i].string) == 0)
		{
			item->window.flags |= itemFlags[i].value;
			return qtrue;
		}
	}

	/* No match found: print a warning and return success (original behaviour returned qtrue) */
	Com_Printf(S_COLOR_YELLOW "Unknown item style value '%s'\n", tempStr.string);

	return qtrue;
}

// decoration
static qboolean ItemParse_decoration(itemDef_t* item, int handle)
{
#endif
	item->window.flags |= WINDOW_DECORATION;
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_notselectable
	notselectable
===============
*/
static qboolean ItemParse_notselectable(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
// notselectable
static qboolean ItemParse_notselectable(itemDef_t* item, int handle)
{
	Item_ValidateTypeData(item);
	listBoxDef_t* listPtr = item->typeData.listbox;
#endif

	if (item->type == ITEM_TYPE_LISTBOX && listPtr)
	{
		listPtr->notselectable = qtrue;
	}
	return qtrue;
}

/*
===============
ItemParse_scrollhidden
	scrollhidden
===============
*/
#ifdef SP_GAME
static qboolean ItemParse_scrollhidden(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
static qboolean ItemParse_scrollhidden(itemDef_t* item, int handle)
{
	Item_ValidateTypeData(item);
	listBoxDef_t* listPtr = item->typeData.listbox;
#endif

	if (item->type == ITEM_TYPE_LISTBOX && listPtr)
	{
		listPtr->scrollhidden = qtrue;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_wrapped
	manually wrapped
===============
*/
static qboolean ItemParse_wrapped(itemDef_t* item)
{
#else
// manually wrapped
static qboolean ItemParse_wrapped(itemDef_t* item, int handle)
{
#endif
	item->window.flags |= WINDOW_WRAPPED;
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_autowrapped
	auto wrapped
===============
*/
static qboolean ItemParse_autowrapped(itemDef_t* item)
{
#else
// auto wrapped
static qboolean ItemParse_autowrapped(itemDef_t* item, int handle)
{
#endif
	item->window.flags |= WINDOW_AUTOWRAPPED;
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_horizontalscroll
	horizontalscroll
===============
*/
static qboolean ItemParse_horizontalscroll(itemDef_t* item)
{
#else
// horizontalscroll
static qboolean ItemParse_horizontalscroll(itemDef_t* item, int handle)
{
#endif
	item->window.flags |= WINDOW_HORIZONTAL;
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_type
	type <integer>
===============
*/
static qboolean ItemParse_type(itemDef_t* item)
{
	const char* tempStr = nullptr;

	if (PC_ParseString(&tempStr))
	{
		return qfalse;
	}

	int i = 0;
	while (types[i])
	{
		if (Q_stricmp(tempStr, types[i]) == 0)
		{
			item->type = i;
			break;
		}
		i++;
	}

	if (types[i] == nullptr)
	{
		PC_ParseWarning(va("Unknown item type value '%s'", tempStr));
	}
	else
	{
		Item_ValidateTypeData(item);
	}
	return qtrue;
}

/*
===============
ItemParse_elementwidth
	 elementwidth, used for listbox image elements
	 uses textalignx for storage
===============
*/
static qboolean ItemParse_elementwidth(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
	if (PC_ParseFloat(&listPtr->elementWidth))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_elementheight
	elementheight, used for listbox image elements
	uses textaligny for storage
===============
*/
static qboolean ItemParse_elementheight(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
	if (PC_ParseFloat(&listPtr->elementHeight))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_feeder
	feeder <float>
===============
*/
static qboolean ItemParse_feeder(itemDef_t* item)
{
	if (PC_ParseFloat(&item->special))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_elementtype
	elementtype, used to specify what type of elements a listbox contains
	uses textstyle for storage
===============
*/
static qboolean ItemParse_elementtype(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}

	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
	if (PC_ParseInt(&listPtr->elementStyle))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_columns
	columns sets a number of columns and an x pos and width per..
===============
*/
static qboolean ItemParse_columns(itemDef_t* item)
{
	int num = 0;

	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}

	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
	if (!PC_ParseInt(&num))
	{
		if (num > MAX_LB_COLUMNS)
		{
			num = MAX_LB_COLUMNS;
		}
		listPtr->numColumns = num;
		for (int i = 0; i < num; i++)
		{
			int pos = 0, width = 0, maxChars = 0;

			if (!PC_ParseInt(&pos) && !PC_ParseInt(&width) && !PC_ParseInt(&maxChars))
			{
#else
// elementwidth, used for listbox image elements
// uses textalignx for storage
static qboolean ItemParse_elementwidth(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	listBoxDef_t* listPtr = item->typeData.listbox;
	if (!listPtr || !PC_Float_Parse(handle, &listPtr->elementWidth))
	{
		return qfalse;
	}
	return qtrue;
}

// elementheight, used for listbox image elements
// uses textaligny for storage
static qboolean ItemParse_elementheight(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	listBoxDef_t* listPtr = item->typeData.listbox;
	if (!listPtr || !PC_Float_Parse(handle, &listPtr->elementHeight))
	{
		return qfalse;
	}
	return qtrue;
}

// feeder <float>
static qboolean ItemParse_feeder(itemDef_t* item, const int handle)
{
	if (!PC_Float_Parse(handle, &item->special))
	{
		return qfalse;
	}
	return qtrue;
}

// elementtype, used to specify what type of elements a listbox contains
// uses textstyle for storage
static qboolean ItemParse_elementtype(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	listBoxDef_t* listPtr = item->typeData.listbox;
	if (!listPtr || !PC_Int_Parse(handle, &listPtr->elementStyle))
	{
		return qfalse;
	}
	return qtrue;
}

// columns sets a number of columns and an x pos and width per..
static qboolean ItemParse_columns(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	listBoxDef_t* listPtr = item->typeData.listbox;
	if (listPtr && PC_Int_Parse(handle, &listPtr->numColumns))
	{
		if (listPtr->numColumns > MAX_LB_COLUMNS)
		{
			listPtr->numColumns = MAX_LB_COLUMNS;
		}
		for (int i = 0; i < listPtr->numColumns; i++)
		{
			int pos = 0, width = 0, maxChars = 0;

			if (PC_Int_Parse(handle, &pos) && PC_Int_Parse(handle, &width) && PC_Int_Parse(handle, &maxChars))
			{
#endif
				listPtr->columnInfo[i].pos = pos;
				listPtr->columnInfo[i].width = width;
				listPtr->columnInfo[i].maxChars = maxChars;
			}
			else
			{
				return qfalse;
			}
		}
	}
	else
	{
		return qfalse;
	}

	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_border
===============
*/
static qboolean ItemParse_border(itemDef_t* item)
{
	if (PC_ParseInt(&item->window.border))
	{
		return qfalse;
	}

	return qtrue;
}

/*
===============
ItemParse_bordersize
===============
*/
static qboolean ItemParse_bordersize(itemDef_t* item)
{
	if (PC_ParseFloat(&item->window.borderSize))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_visible
===============
*/
static qboolean ItemParse_visible(itemDef_t* item)
{
	int i = 0;

	if (PC_ParseInt(&i))
	{
#else
static qboolean ItemParse_border(itemDef_t* item, const int handle)
{
	if (!PC_Int_Parse(handle, &item->window.border))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_bordersize(itemDef_t* item, const int handle)
{
	if (!PC_Float_Parse(handle, &item->window.borderSize))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_visible(itemDef_t* item, const int handle)
{
	int i = 0;

	if (!PC_Int_Parse(handle, &i))
	{
#endif
		return qfalse;
	}
	if (i)
	{
		item->window.flags |= WINDOW_VISIBLE;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_ownerdraw
===============
*/
static qboolean ItemParse_ownerdraw(itemDef_t* item)
{
	if (PC_ParseInt(&item->window.ownerDraw))
	{
#else
static qboolean ItemParse_ownerdraw(itemDef_t* item, const int handle)
{
	if (!PC_Int_Parse(handle, &item->window.ownerDraw))
	{
#endif
		return qfalse;
	}
	item->type = ITEM_TYPE_OWNERDRAW;
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_align
===============
*/
static qboolean ItemParse_align(itemDef_t* item)
{
	if (PC_ParseInt(&item->alignment))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_align
===============
*/
static qboolean ItemParse_Appearance_slot(itemDef_t* item)
{
	if (PC_ParseInt(&item->appearanceSlot))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_textalign
===============
*/
static qboolean ItemParse_textalign(itemDef_t* item)
{
	const char* tempStr = nullptr;

	if (PC_ParseString(&tempStr))
	{
		return qfalse;
	}

	int i = 0;
	while (alignment[i])
	{
		if (Q_stricmp(tempStr, alignment[i]) == 0)
		{
			item->textalignment = i;
			break;
		}
		i++;
	}

	if (alignment[i] == nullptr)
	{
		PC_ParseWarning(va("Unknown text alignment value '%s'", tempStr));
	}

	return qtrue;
}

/*
===============
ItemParse_text2alignx
===============
*/
static qboolean ItemParse_text2alignx(itemDef_t* item)
{
	if (PC_ParseFloat(&item->text2alignx))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_text2aligny
===============
*/
static qboolean ItemParse_text2aligny(itemDef_t* item)
{
	if (PC_ParseFloat(&item->text2aligny))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_textalignx
===============
*/
static qboolean ItemParse_textalignx(itemDef_t* item)
{
	if (PC_ParseFloat(&item->textalignx))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_textaligny
===============
*/
static qboolean ItemParse_textaligny(itemDef_t* item)
{
	if (PC_ParseFloat(&item->textaligny))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_textscale
===============
*/
static qboolean ItemParse_textscale(itemDef_t* item)
{
	if (PC_ParseFloat(&item->textscale))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_textstyle
===============
*/
static qboolean ItemParse_textstyle(itemDef_t* item)
{
	if (PC_ParseInt(&item->textStyle))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_invertyesno
===============
*/
static qboolean ItemParse_invertyesno(itemDef_t* item)
{
	if (PC_ParseInt(&item->invertYesNo))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_xoffset (used for yes/no and multi)
===============
*/
static qboolean ItemParse_xoffset(itemDef_t* item)
{
	if (PC_ParseInt(&item->xoffset))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_backcolor
===============
*/
static qboolean ItemParse_backcolor(itemDef_t* item)
{
	float f = 0.0f;

	for (float& i : item->window.backColor)
	{
		if (PC_ParseFloat(&f))
		{
			return qfalse;
		}
		i = f;
	}
	return qtrue;
}

/*
===============
ItemParse_forecolor
===============
*/
static qboolean ItemParse_forecolor(itemDef_t* item)
{
	float f = 0.0f;

	for (int i = 0; i < 4; i++)
	{
		if (PC_ParseFloat(&f))
		{
#else
static qboolean ItemParse_align(itemDef_t* item, const int handle)
{
	if (!PC_Int_Parse(handle, &item->alignment))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_align
===============
*/
static qboolean ItemParse_Appearance_slot(itemDef_t* item, const int handle)
{
	if (!PC_Int_Parse(handle, &item->appearanceSlot))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_text2alignx
===============
*/
static qboolean ItemParse_text2alignx(itemDef_t* item, const int handle)
{
	if (!PC_Float_Parse(handle, &item->text2alignx))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_text2aligny
===============
*/
static qboolean ItemParse_text2aligny(itemDef_t* item, const int handle)
{
	if (!PC_Float_Parse(handle, &item->text2aligny))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_textalignx(itemDef_t* item, const int handle)
{
	if (!PC_Float_Parse(handle, &item->textalignx))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_textaligny(itemDef_t* item, const int handle)
{
	if (!PC_Float_Parse(handle, &item->textaligny))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_textscale(itemDef_t* item, const int handle)
{
	if (!PC_Float_Parse(handle, &item->textscale))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_textstyle(itemDef_t* item, const int handle)
{
	if (!PC_Int_Parse(handle, &item->textStyle))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_invertyesno
===============
*/
//JLFYESNO MPMOVED
static qboolean ItemParse_invertyesno(itemDef_t* item, const int handle)
{
	if (!PC_Int_Parse(handle, &item->invertYesNo))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_xoffset (used for yes/no and multi)
===============
*/
static qboolean ItemParse_xoffset(itemDef_t* item, const int handle)
{
	if (PC_Int_Parse(handle, &item->xoffset))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_backcolor(itemDef_t* item, const int handle)
{
	float f = 0.0f;

	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
			return qfalse;
		}
		item->window.backColor[i] = f;
	}
	return qtrue;
}

static qboolean ItemParse_forecolor(itemDef_t* item, const int handle)
{
	float f = 0.0f;

	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
#endif
			return qfalse;
		}
		if (f < 0)
		{
			//special case for player color
			item->window.flags |= WINDOW_PLAYERCOLOR;
			return qtrue;
		}
		item->window.foreColor[i] = f;
		item->window.flags |= WINDOW_FORECOLORSET;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_bordercolor
===============
*/
static qboolean ItemParse_bordercolor(itemDef_t* item)
{
	float f = 0.0f;

	for (int i = 0; i < 4; i++)
	{
		if (PC_ParseFloat(&f))
		{
#else
static qboolean ItemParse_bordercolor(itemDef_t* item, const int handle)
{
	float f = 0.0f;

	for (int i = 0; i < 4; i++)
	{
		if (!PC_Float_Parse(handle, &f))
		{
#endif
			return qfalse;
		}
		item->window.borderColor[i] = f;
	}
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_outlinecolor
===============
*/
static qboolean ItemParse_outlinecolor(itemDef_t* item)
{
	if (PC_ParseColor(&item->window.outlineColor))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_background
===============
*/
static qboolean ItemParse_background(itemDef_t* item)
{
	const char* temp = nullptr;

	if (PC_ParseString(&temp))
	{
		return qfalse;
	}
	item->window.background = ui.R_RegisterShaderNoMip(temp);
	return qtrue;
}

/*
===============
ItemParse_cinematic
===============
*/
static qboolean ItemParse_cinematic(itemDef_t* item)
{
	if (!PC_ParseStringMem(&item->window.cinematicName))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_doubleClick
===============
*/
static qboolean ItemParse_doubleClick(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}

	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);

	if (!PC_Script_Parse(&listPtr->doubleClick))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_onFocus
===============
*/
static qboolean ItemParse_onFocus(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->onFocus))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_leaveFocus
===============
*/
static qboolean ItemParse_leaveFocus(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->leaveFocus))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_mouseEnter
===============
*/
static qboolean ItemParse_mouseEnter(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->mouseEnter))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_mouseExit
===============
*/
static qboolean ItemParse_mouseExit(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->mouseExit))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_mouseEnterText
===============
*/
static qboolean ItemParse_mouseEnterText(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->mouseEnterText))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_mouseExitText
===============
*/
static qboolean ItemParse_mouseExitText(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->mouseExitText))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_accept
===============
*/
static qboolean ItemParse_accept(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->accept))
	{
		return qfalse;
	}
	return qtrue;
}

//JLFDPADSCRIPT
/*
===============
ItemParse_selectionNext
===============
*/
static qboolean ItemParse_selectionNext(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->selectionNext))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_selectionPrev
===============
*/
static qboolean ItemParse_selectionPrev(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->selectionPrev))
	{
		return qfalse;
	}
	return qtrue;
}

// END JLFDPADSCRIPT

/*
===============
ItemParse_action
===============
*/
static qboolean ItemParse_action(itemDef_t* item)
{
	if (!PC_Script_Parse(&item->action))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_special
===============
*/
static qboolean ItemParse_special(itemDef_t* item)
{
	if (PC_ParseFloat(&item->special))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_cvarTest
===============
*/
static qboolean ItemParse_cvarTest(itemDef_t* item)
{
	if (!PC_ParseStringMem(&item->cvarTest))
	{
		return qfalse;
	}
	return qtrue;
}

/*
===============
ItemParse_cvar
===============
*/
static qboolean ItemParse_cvar(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	if (!PC_ParseStringMem((const char**)&item->cvar))
	{
		return qfalse;
	}

	if (item->typeData)
	{
		editFieldDef_t* editPtr = nullptr;
#else
static qboolean ItemParse_outlinecolor(itemDef_t* item, const int handle)
{
	if (!PC_Color_Parse(handle, &item->window.outlineColor))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_background(itemDef_t* item, const int handle)
{
	pc_token_t temp = { 0 };

	if (!trap->PC_ReadToken(handle, &temp))
	{
		return qfalse;
	}
	item->window.background = DC->registerShaderNoMip(temp.string);
	return qtrue;
}

static qboolean ItemParse_cinematic(itemDef_t* item, const int handle)
{
	if (!PC_String_Parse(handle, &item->window.cinematicName))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_doubleClick(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	listBoxDef_t* listPtr = item->typeData.listbox;

	if (!listPtr || !PC_Script_Parse(handle, &listPtr->doubleClick))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_onFocus(itemDef_t* item, const int handle)
{
	if (!PC_Script_Parse(handle, &item->onFocus))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_leaveFocus(itemDef_t* item, const int handle)
{
	if (!PC_Script_Parse(handle, &item->leaveFocus))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_mouseEnter(itemDef_t* item, const int handle)
{
	if (!PC_Script_Parse(handle, &item->mouseEnter))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_mouseExit(itemDef_t* item, const int handle)
{
	if (!PC_Script_Parse(handle, &item->mouseExit))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_mouseEnterText(itemDef_t* item, const int handle)
{
	if (!PC_Script_Parse(handle, &item->mouseEnterText))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_mouseExitText(itemDef_t* item, const int handle)
{
	if (!PC_Script_Parse(handle, &item->mouseExitText))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_action(itemDef_t* item, const int handle)
{
	if (!PC_Script_Parse(handle, &item->action))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_special(itemDef_t* item, const int handle)
{
	if (!PC_Float_Parse(handle, &item->special))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_cvarTest(itemDef_t* item, const int handle)
{
	if (!PC_String_Parse(handle, &item->cvarTest))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_cvar(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	if (!PC_String_Parse(handle, &item->cvar))
	{
		return qfalse;
	}
#endif
		switch (item->type)
		{
		case ITEM_TYPE_EDITFIELD:
		case ITEM_TYPE_NUMERICFIELD:
		case ITEM_TYPE_YESNO:
		case ITEM_TYPE_BIND:
		case ITEM_TYPE_SLIDER:
		case ITEM_TYPE_INTSLIDER:
		case ITEM_TYPE_TEXT:
#ifdef SP_GAME
		case ITEM_TYPE_TEXTSCROLL:
			editPtr = static_cast<editFieldDef_t*>(item->typeData);
			editPtr->minVal = -1;
			editPtr->maxVal = -1;
			editPtr->defVal = -1;
			break;
		case ITEM_TYPE_SLIDER_ROTATE:
			editPtr = static_cast<editFieldDef_t*>(item->typeData);
			editPtr->range = 720;
			editPtr->minVal = -1;
			editPtr->maxVal = -1;
			editPtr->defVal = -1;
			break;
		default:;
		}
	}
	return qtrue;
}

/*
===============
ItemParse_maxChars
===============
*/
static qboolean ItemParse_maxChars(itemDef_t* item)
{
	int maxChars = 0;

	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}

	if (PC_ParseInt(&maxChars))
	{
		return qfalse;
	}
	const auto editPtr = static_cast<editFieldDef_t*>(item->typeData);
	editPtr->maxChars = maxChars;
	return qtrue;
}

/*
===============
ItemParse_maxPaintChars
===============
*/
static qboolean ItemParse_maxPaintChars(itemDef_t* item)
{
	int maxChars = 0;

	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}

	if (PC_ParseInt(&maxChars))
	{
		return qfalse;
	}
	const auto editPtr = static_cast<editFieldDef_t*>(item->typeData);
	editPtr->maxPaintChars = maxChars;
	return qtrue;
}

static qboolean ItemParse_lineHeight(itemDef_t* item)
{
#else
	{
		if (item->typeData.edit)
		{
			item->typeData.edit->minVal = -1;
			item->typeData.edit->maxVal = -1;
			item->typeData.edit->defVal = -1;
		}
		break;
	}
	case ITEM_TYPE_SLIDER_ROTATE:
	{
		if (item->typeData.edit)
		{
			item->typeData.edit->range = 720;
			item->typeData.edit->minVal = -1;
			item->typeData.edit->maxVal = -1;
			item->typeData.edit->defVal = -1;
		}
		break;
	}
	default:;
	}
	return qtrue;
}

static qboolean ItemParse_maxChars(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	editFieldDef_t* editPtr = item->typeData.edit;

	if (!editPtr || !PC_Int_Parse(handle, &editPtr->maxChars))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_maxPaintChars(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	editFieldDef_t* editPtr = item->typeData.edit;

	if (!editPtr || !PC_Int_Parse(handle, &editPtr->maxPaintChars))
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean ItemParse_lineHeight(itemDef_t* item, const int handle)
{
#endif
	int height = 0;

	Item_ValidateTypeData(item);
#ifdef SP_GAME
	if (!item->typeData)
	{
		return qfalse;
	}

	if (PC_ParseInt(&height))
	{
		return qfalse;
	}

	const auto scrollPtr = static_cast<textScrollDef_t*>(item->typeData);
#else
	textScrollDef_t* scrollPtr = item->typeData.textscroll;

	if (!scrollPtr || !PC_Int_Parse(handle, &height))
	{
		return qfalse;
	}
#endif
	scrollPtr->lineHeight = height;

	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_cvarFloat
===============
*/
static qboolean ItemParse_cvarInt(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}
	const auto editPtr = static_cast<editFieldDef_t*>(item->typeData);

	if (PC_ParseStringMem((const char**)&item->cvar) &&
		!PC_ParseFloat(&editPtr->defVal) &&
		!PC_ParseFloat(&editPtr->minVal) &&
		!PC_ParseFloat(&editPtr->maxVal))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean ItemParse_cvarFloat(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}
	const auto editPtr = static_cast<editFieldDef_t*>(item->typeData);

	if (PC_ParseStringMem((const char**)&item->cvar) &&
		!PC_ParseFloat(&editPtr->defVal) &&
		!PC_ParseFloat(&editPtr->minVal) &&
		!PC_ParseFloat(&editPtr->maxVal))
	{
		if (!Q_stricmp(item->cvar, "r_ext_texture_filter_anisotropic"))
		{
			//hehe, hook up the correct max value here.
			editPtr->maxVal = cls.glconfig.maxTextureFilterAnisotropy;
		}
		return qtrue;
	}

	return qfalse;
}

/*
 ===============
 ItemParse_cvarRotateScale
 ===============
 */
static qboolean ItemParse_cvarRotateScale(itemDef_t* item)
{
	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}
	const auto editPtr = static_cast<editFieldDef_t*>(item->typeData);

	if (PC_ParseStringMem((const char**)&item->cvar) &&
		!PC_ParseFloat(&editPtr->range))
	{
		return qtrue;
	}

	return qfalse;
}

/*
===============
ItemParse_cvarStrList
===============
*/
static qboolean ItemParse_cvarStrList(itemDef_t* item)
{
	const char* token = nullptr;

	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}
	const auto multiPtr = static_cast<multiDef_t*>(item->typeData);
	multiPtr->count = 0;
	multiPtr->strDef = qtrue;

	if (PC_ParseString(&token))
	{
		return qfalse;
	}

	if (!Q_stricmp(token, "feeder") && item->special == FEEDER_PLAYER_SPECIES)
	{
		for (; multiPtr->count < uiInfo.playerSpeciesCount; multiPtr->count++)
		{
			multiPtr->cvarList[multiPtr->count] = String_Alloc(
				Q_strupr(va("@MENUS_%s", uiInfo.playerSpecies[multiPtr->count].Name))); //look up translation
			multiPtr->cvarStr[multiPtr->count] = uiInfo.playerSpecies[multiPtr->count].Name; //value
		}
		return qtrue;
	}
	// languages
	if (!Q_stricmp(token, "feeder") && item->special == FEEDER_LANGUAGES)
	{
		for (; multiPtr->count < uiInfo.languageCount; multiPtr->count++)
		{
			// The displayed text
			multiPtr->cvarList[multiPtr->count] = "@MENUS_MYLANGUAGE";
			// The cvar value that goes into se_language

#ifndef JK2_MODE // FIXME
			multiPtr->cvarStr[multiPtr->count] = SE_GetLanguageName(multiPtr->count);
#endif
		}
		return qtrue;
	}
	if (*token != '{')
	{
		return qfalse;
	}

	int pass = 0;
	while (true)
	{
		if (!PC_ParseStringMem(&token))
		{
			PC_ParseWarning("end of file inside menu item\n");
			return qfalse;
		}
		if (*token == '}')
		{
			return qtrue;
		}

		if (*token == ',' || *token == ';')
		{
			continue;
		}

		if (pass == 0)
		{
			multiPtr->cvarList[multiPtr->count] = token;
			pass = 1;
		}
		else
		{
			multiPtr->cvarStr[multiPtr->count] = token;
			pass = 0;
			multiPtr->count++;
			if (multiPtr->count >= MAX_MULTI_CVARS)
			{
				return qfalse;
			}
		}
	}
}

/*
===============
ItemParse_cvarFloatList
===============
*/
static qboolean ItemParse_cvarFloatList(itemDef_t* item)
{
	const char* token = nullptr;

	Item_ValidateTypeData(item);
	if (!item->typeData)
	{
		return qfalse;
	}
	const auto multiPtr = static_cast<multiDef_t*>(item->typeData);
#else
static qboolean ItemParse_cvarInt(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	editFieldDef_t* editPtr = item->typeData.edit;

	if (!editPtr)
		return qfalse;

	if (PC_String_Parse(handle, &item->cvar))
	{
		int defVal = 0, minVal = 0, maxVal = 0;
		PC_Int_Parse(handle, &defVal);
		PC_Int_Parse(handle, &minVal);
		PC_Int_Parse(handle, &maxVal);
		editPtr->defVal = defVal;
		editPtr->minVal = minVal;
		editPtr->maxVal = maxVal;
		return qtrue;
	}
	return qfalse;
}

static qboolean ItemParse_cvarFloat(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	editFieldDef_t* editPtr = item->typeData.edit;

	if (!editPtr)
		return qfalse;

	if (PC_String_Parse(handle, &item->cvar) &&
		PC_Float_Parse(handle, &editPtr->defVal) &&
		PC_Float_Parse(handle, &editPtr->minVal) &&
		PC_Float_Parse(handle, &editPtr->maxVal))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean ItemParse_cvarRotateScale(itemDef_t* item, int handle)
{
	Item_ValidateTypeData(item);
	editFieldDef_t* editPtr = item->typeData.edit;

	if (!editPtr)
		return qfalse;

	if (PC_String_Parse(handle, &item->cvar) &&
		PC_Float_Parse(handle, &editPtr->range))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean ItemParse_cvarFloatList(itemDef_t* item, const int handle)
{
	pc_token_t token = { 0 };

	Item_ValidateTypeData(item);
	multiDef_t* multiPtr = item->typeData.multi;

	if (!multiPtr)
		return qfalse;
#endif
	multiPtr->count = 0;
	multiPtr->strDef = qfalse;

#ifdef SP_GAME
	if (PC_ParseString(&token))
	{
		return qfalse;
	}

	if (*token != '{')
	{
		return qfalse;
	}

	while (true)
	{
		if (!PC_ParseStringMem(&token))
		{
			PC_ParseWarning("end of file inside menu item\n");
			return qfalse;
		}
		if (*token == '}')
		{
			return qtrue;
		}

		if (*token == ',' || *token == ';')
		{
			continue;
		}

		multiPtr->cvarList[multiPtr->count] = token; //a StringAlloc ptr
		if (PC_ParseFloat(&multiPtr->cvarValue[multiPtr->count]))
		{
#else
	if (!trap->PC_ReadToken(handle, &token))
	{
		return qfalse;
	}

	if (*token.string != '{')
	{
		return qfalse;
	}

	while (1)
	{
		char* string = NULL;

		if (!PC_String_Parse(handle, &string))
		{
			PC_SourceError(handle, "end of file inside menu item");
			return qfalse;
		}

		//a normal StringAlloc ptr
		if (string)
		{
			if (*string == '}')
			{
				return qtrue;
			}

			if (*string == ',' || *string == ';')
			{
				continue;
			}
		}

		multiPtr->cvarList[multiPtr->count] = string;
		if (!PC_Float_Parse(handle, &multiPtr->cvarValue[multiPtr->count]))
		{
#endif
			return qfalse;
		}

		multiPtr->count++;
		if (multiPtr->count >= MAX_MULTI_CVARS)
		{
			return qfalse;
		}
	}
}

#ifdef SP_GAME
/*
===============
ItemParse_addColorRange
===============
*/
static qboolean ItemParse_addColorRange(itemDef_t* item)
{
	colorRangeDef_t color{};

	if (PC_ParseFloat(&color.low) &&
		PC_ParseFloat(&color.high) &&
		PC_ParseColor(&color.color))
	{
#else
static qboolean ItemParse_addColorRange(itemDef_t* item, const int handle)
{
	colorRangeDef_t color = { 0 };

	if (PC_Float_Parse(handle, &color.low) &&
		PC_Float_Parse(handle, &color.high) &&
		PC_Color_Parse(handle, &color.color))
	{
#endif
		if (item->numColors < MAX_COLOR_RANGES)
		{
			memcpy(&item->colorRanges[item->numColors], &color, sizeof color);
			item->numColors++;
		}
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
/*
===============
ItemParse_ownerdrawFlag
===============
*/
static qboolean ItemParse_ownerdrawFlag(itemDef_t* item)
{
	int i = 0;
	if (PC_ParseInt(&i))
	{
#else
static qboolean ItemParse_ownerdrawFlag(itemDef_t* item, const int handle)
{
	int i = 0;
	if (!PC_Int_Parse(handle, &i))
	{
#endif
		return qfalse;
	}
	item->window.ownerDrawFlags |= i;
	return qtrue;
}

#ifdef SP_GAME
/*
===============
ItemParse_enableCvar
===============
*/
static qboolean ItemParse_enableCvar(itemDef_t* item)
{
	if (PC_Script_Parse(&item->enableCvar))
	{
#else
static qboolean ItemParse_enableCvar(itemDef_t* item, const int handle)
{
	if (PC_Script_Parse(handle, &item->enableCvar))
	{
#endif
		item->cvarFlags = CVAR_ENABLE;
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
/*
===============
ItemParse_disableCvar
===============
*/
static qboolean ItemParse_disableCvar(itemDef_t* item)
{
	if (PC_Script_Parse(&item->enableCvar))
	{
#else
static qboolean ItemParse_disableCvar(itemDef_t* item, const int handle)
{
	if (PC_Script_Parse(handle, &item->enableCvar))
	{
#endif
		item->cvarFlags = CVAR_DISABLE;
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
/*
===============
ItemParse_showCvar
===============
*/
static qboolean ItemParse_showCvar(itemDef_t* item)
{
	if (PC_Script_Parse(&item->enableCvar))
	{
#else
static qboolean ItemParse_showCvar(itemDef_t* item, const int handle)
{
	if (PC_Script_Parse(handle, &item->enableCvar))
	{
#endif
		item->cvarFlags = CVAR_SHOW;
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
/*
===============
ItemParse_hideCvar
===============
*/
static qboolean ItemParse_hideCvar(itemDef_t* item)
{
	if (PC_Script_Parse(&item->enableCvar))
	{
#else
static qboolean ItemParse_hideCvar(itemDef_t* item, const int handle)
{
	if (PC_Script_Parse(handle, &item->enableCvar))
	{
#endif
		item->cvarFlags = CVAR_HIDE;
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
/*
===============
ItemParse_cvarsubstring
===============
*/
static qboolean ItemParse_cvarsubstring(itemDef_t* item)
{
	assert(item->cvarFlags); //need something set first, then we or in our flag.
#else
static qboolean ItemParse_cvarSubString(itemDef_t* item, int handle)
{
#endif
	item->cvarFlags |= CVAR_SUBSTRING;
	return qtrue;
}

/*
===============
Item_ValidateTypeData
===============
*/
#ifdef SP_GAME
void Item_ValidateTypeData(itemDef_t* item)
{
	if (item->typeData)
	{
		return;
	}

	if (item->type == ITEM_TYPE_LISTBOX)
	{
		item->typeData = UI_Alloc(sizeof(listBoxDef_t));
		memset(item->typeData, 0, sizeof(listBoxDef_t));
	}
	else if (item->type == ITEM_TYPE_EDITFIELD || item->type == ITEM_TYPE_NUMERICFIELD || item->type == ITEM_TYPE_YESNO
		|| item->type == ITEM_TYPE_BIND || item->type == ITEM_TYPE_SLIDER || item->type == ITEM_TYPE_INTSLIDER || item->
		type == ITEM_TYPE_TEXT || item->type == ITEM_TYPE_SLIDER_ROTATE)
	{
		item->typeData = UI_Alloc(sizeof(editFieldDef_t));
		memset(item->typeData, 0, sizeof(editFieldDef_t));
		if (item->type == ITEM_TYPE_EDITFIELD)
		{
			if (!static_cast<editFieldDef_t*>(item->typeData)->maxPaintChars)
			{
				static_cast<editFieldDef_t*>(item->typeData)->maxPaintChars = MAX_EDITFIELD;
			}
		}
	}
	else if (item->type == ITEM_TYPE_MULTI)
	{
		item->typeData = UI_Alloc(sizeof(multiDef_t));
	}
	else if (item->type == ITEM_TYPE_MODEL || item->type == ITEM_TYPE_MODEL_ITEM)
	{
		item->typeData = UI_Alloc(sizeof(modelDef_t));
		memset(item->typeData, 0, sizeof(modelDef_t));
	}
	else if (item->type == ITEM_TYPE_TEXTSCROLL)
	{
		item->typeData = UI_Alloc(sizeof(textScrollDef_t));
	}
}

static qboolean ItemParse_isCharacter(itemDef_t* item)
{
	int i = 0;
	if (!PC_ParseInt(&i))
	{
#else
void Item_ValidateTypeData(itemDef_t* item)
{
	// ---------------------------------------------------------
	// Safety: item must be valid
	// ---------------------------------------------------------
	if (item == NULL)
	{
		Com_Printf("Item_ValidateTypeData: NULL item\n");
		return;
	}

	// If already allocated, nothing to do
	if (item->typeData.data != NULL)
	{
		return;
	}

	switch (item->type)
	{
		// -----------------------------------------------------
		// LISTBOX
		// -----------------------------------------------------
	case ITEM_TYPE_LISTBOX:
	{
		item->typeData.listbox = (listBoxDef_t*)UI_Alloc(sizeof(listBoxDef_t));
		if (item->typeData.listbox == NULL)
		{
			Com_Printf("Item_ValidateTypeData: UI_Alloc failed for LISTBOX\n");
			return;
		}
		Com_Memset(item->typeData.listbox, 0, sizeof(listBoxDef_t));
		break;
	}

	// -----------------------------------------------------
	// TEXT / EDITFIELD / SLIDERS
	// -----------------------------------------------------
	case ITEM_TYPE_TEXT:
	case ITEM_TYPE_EDITFIELD:
	case ITEM_TYPE_NUMERICFIELD:
	case ITEM_TYPE_YESNO:
	case ITEM_TYPE_BIND:
	case ITEM_TYPE_SLIDER:
	case ITEM_TYPE_INTSLIDER:
	case ITEM_TYPE_SLIDER_ROTATE:
	{
		item->typeData.edit = (editFieldDef_t*)UI_Alloc(sizeof(editFieldDef_t));
		if (item->typeData.edit == NULL)
		{
			Com_Printf("Item_ValidateTypeData: UI_Alloc failed for EDITFIELD\n");
			return;
		}

		Com_Memset(item->typeData.edit, 0, sizeof(editFieldDef_t));

		if (item->type == ITEM_TYPE_EDITFIELD ||
			item->type == ITEM_TYPE_NUMERICFIELD)
		{
			item->typeData.edit->maxPaintChars = MAX_EDITFIELD;
		}
		break;
	}

	// -----------------------------------------------------
	// MULTI
	// -----------------------------------------------------
	case ITEM_TYPE_MULTI:
	{
		item->typeData.multi = (multiDef_t*)UI_Alloc(sizeof(multiDef_t));
		if (item->typeData.multi == NULL)
		{
			Com_Printf("Item_ValidateTypeData: UI_Alloc failed for MULTI\n");
			return;
		}
		Com_Memset(item->typeData.multi, 0, sizeof(multiDef_t));
		break;
	}

	// -----------------------------------------------------
	// MODEL
	// -----------------------------------------------------
	case ITEM_TYPE_MODEL:
	case ITEM_TYPE_MODEL_ITEM:
	{
		item->typeData.model = (modelDef_t*)UI_Alloc(sizeof(modelDef_t));
		if (item->typeData.model == NULL)
		{
			Com_Printf("Item_ValidateTypeData: UI_Alloc failed for MODEL\n");
			return;
		}
		Com_Memset(item->typeData.model, 0, sizeof(modelDef_t));
		break;
	}

	// -----------------------------------------------------
	// TEXTSCROLL
	// -----------------------------------------------------
	case ITEM_TYPE_TEXTSCROLL:
	{
		item->typeData.textscroll = (textScrollDef_t*)UI_Alloc(sizeof(textScrollDef_t));
		if (item->typeData.textscroll == NULL)
		{
			Com_Printf("Item_ValidateTypeData: UI_Alloc failed for TEXTSCROLL\n");
			return;
		}
		Com_Memset(item->typeData.textscroll, 0, sizeof(textScrollDef_t));
		break;
	}

	default:
		break;
	}
}

/*
===============
ItemParse_isCharacter

Sets item flag showing this is a character
===============
*/
static qboolean ItemParse_isCharacter(itemDef_t* item, const int handle)
{
	int i = 0;

	if (PC_Int_Parse(handle, &i))
	{
#endif
		if (i)
		{
			item->flags |= ITF_ISCHARACTER;
		}
		else
		{
			item->flags &= ~ITF_ISCHARACTER;
		}
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
static qboolean ItemParse_isSaber(itemDef_t* item)
{
	int i = 0;
	if (!PC_ParseInt(&i))
	{
		if (i)
		{
			item->flags |= ITF_ISSABER;
			UI_CacheSaberGlowGraphics();
			if (!ui_saber_parms_parsed)
			{
				UI_SaberLoadParms();
			}
		}
		else
		{
			item->flags &= ~ITF_ISSABER;
		}
		return qtrue;
	}
	return qfalse;
}

static qboolean ItemParse_isSaber2(itemDef_t* item)
{
	int i = 0;
	if (!PC_ParseInt(&i))
	{
		if (i)
		{
			item->flags |= ITF_ISSABER2;
			UI_CacheSaberGlowGraphics();
			if (!ui_saber_parms_parsed)
			{
				UI_SaberLoadParms();
			}
		}
		else
		{
			item->flags &= ~ITF_ISSABER2;
		}
		return qtrue;
	}
	return qfalse;
}

keywordHash_t itemParseKeywords[] = {
	{ "accept", ItemParse_accept, },
	{ "selectNext", ItemParse_selectionNext, },
	{ "selectPrev", ItemParse_selectionPrev, },
	{ "action", ItemParse_action, },
	{ "addColorRange", ItemParse_addColorRange, },
	{ "align", ItemParse_align, },
	{ "appearance_slot", ItemParse_Appearance_slot, },
	{ "asset_model", ItemParse_asset_model, },
	{ "asset_shader", ItemParse_asset_shader, },
	{ "isCharacter", ItemParse_isCharacter, },
	{ "isSaber", ItemParse_isSaber, },
	{ "isSaber2", ItemParse_isSaber2, },
	{ "autowrapped", ItemParse_autowrapped, },
	{ "backcolor", ItemParse_backcolor, },
	{ "background", ItemParse_background, },
	{ "border", ItemParse_border, },
	{ "bordercolor", ItemParse_bordercolor, },
	{ "bordersize", ItemParse_bordersize, },
	{ "cinematic", ItemParse_cinematic, },
	{ "columns", ItemParse_columns, },
	{ "cvar", ItemParse_cvar, },
	{ "cvarFloat", ItemParse_cvarFloat, },
	{ "cvarInt", ItemParse_cvarInt, },
	{ "cvarRotateScale", ItemParse_cvarRotateScale, },
	{ "cvarFloatList", ItemParse_cvarFloatList, },
	{ "cvarSubString", ItemParse_cvarsubstring },
	{ "cvarStrList", ItemParse_cvarStrList, },
	{ "cvarTest", ItemParse_cvarTest, },
	{ "decoration", ItemParse_decoration, },
	{ "desctext", ItemParse_descText },
	{ "disableCvar", ItemParse_disableCvar, },
	{ "doubleclick", ItemParse_doubleClick, },
	{ "elementheight", ItemParse_elementheight, },
	{ "elementtype", ItemParse_elementtype, },
	{ "elementwidth", ItemParse_elementwidth, },
	{ "enableCvar", ItemParse_enableCvar, },
	{ "feeder", ItemParse_feeder, },
	{ "flag", ItemParse_flag, },
	{ "focusSound", ItemParse_focusSound, },
	{ "font", ItemParse_font, },
	{ "forecolor", ItemParse_forecolor, },
	{ "group", ItemParse_group, },
	{ "hideCvar", ItemParse_hideCvar, },
	{ "horizontalscroll", ItemParse_horizontalscroll, },
	{ "leaveFocus", ItemParse_leaveFocus, },
	{ "maxChars", ItemParse_maxChars, },
	{ "maxPaintChars", ItemParse_maxPaintChars, },
	{ "model_angle", ItemParse_model_angle, },
	{ "model_fovx", ItemParse_model_fovx, },
	{ "model_fovy", ItemParse_model_fovy, },
	{ "model_origin", ItemParse_model_origin, },
	{ "model_rotation", ItemParse_model_rotation, },
	//rww - g2 begin
	{ "model_g2mins", ItemParse_model_g2mins, },
	{ "model_g2maxs", ItemParse_model_g2maxs, },
	{ "model_g2skin", ItemParse_model_g2skin, },
	{ "model_g2anim", ItemParse_model_g2anim, },
	//rww - g2 end
	{ "mouseEnter", ItemParse_mouseEnter, },
	{ "mouseEnterText", ItemParse_mouseEnterText, },
	{ "mouseExit", ItemParse_mouseExit, },
	{ "mouseExitText", ItemParse_mouseExitText, },
	{ "name", ItemParse_name },
	{ "notselectable", ItemParse_notselectable, },
	//JLF
	{ "scrollhidden", ItemParse_scrollhidden, },
	//JLF END
	{ "onFocus", ItemParse_onFocus, },
	{ "outlinecolor", ItemParse_outlinecolor, },
	{ "ownerdraw", ItemParse_ownerdraw, },
	{ "ownerdrawFlag", ItemParse_ownerdrawFlag, },
	{ "rect", ItemParse_rect, },
	{ "showCvar", ItemParse_showCvar, },
	{ "special", ItemParse_special, },
	{ "style", ItemParse_style, },
	{ "text", ItemParse_text },
	{ "text2", ItemParse_text2 },
	{ "text2alignx", ItemParse_text2alignx, },
	{ "text2aligny", ItemParse_text2aligny, },
	{ "textalign", ItemParse_textalign, },
	{ "textalignx", ItemParse_textalignx, },
	{ "textaligny", ItemParse_textaligny, },
	{ "textscale", ItemParse_textscale, },
	{ "textstyle", ItemParse_textstyle, },
	{ "type", ItemParse_type, },
	{ "visible", ItemParse_visible, },
	{ "wrapped", ItemParse_wrapped, },
	{ "invertyesno", ItemParse_invertyesno },
	{ "xoffset", ItemParse_xoffset }, //for yes/no and multi

	// Text scroll specific
	{ "lineHeight", ItemParse_lineHeight, nullptr },

	{ nullptr, nullptr, }
};

keywordHash_t* itemParseKeywordHash[KEYWORDHASH_SIZE];

/*
===============
Item_SetupKeywordHash
===============
*/
void Item_SetupKeywordHash()
{
	memset(itemParseKeywordHash, 0, sizeof itemParseKeywordHash);
	for (int i = 0; itemParseKeywords[i].keyword; i++)
	{
		KeywordHash_Add(itemParseKeywordHash, &itemParseKeywords[i]);
	}
}

/*
===============
Item_Parse
===============
*/
qboolean Item_Parse(itemDef_t* item)
{
	const char* token = nullptr;

	if (PC_ParseString(&token))
	{
		return qfalse;
	}

	if (*token != '{')
	{
		return qfalse;
	}

	while (true)
	{
		if (PC_ParseString(&token))
		{
			PC_ParseWarning("End of file inside menu item");
			return qfalse;
		}

		if (*token == '}')
		{
			/*			if (!item->window.name)
						{
							item->window.name = defaultString;
							Com_Printf(S_COLOR_YELLOW"WARNING: Menu item has no name\n");
						}

						if (!item->window.group)
						{
							item->window.group = defaultString;
							Com_Printf(S_COLOR_YELLOW"WARNING: Menu item has no group\n");
						}
			*/
			return qtrue;
		}

		const keywordHash_t* key = KeywordHash_Find(itemParseKeywordHash, token);
		if (!key)
		{
			PC_ParseWarning(va("Unknown item keyword '%s'", token));
			continue;
		}

		if (!key->func(item))
		{
			PC_ParseWarning(va("Couldn't parse item keyword '%s'", token));
			return qfalse;
		}
	}
}
#else
static qboolean ItemParse_isSaber(itemDef_t* item, int handle)
{
#ifndef _CGAME

	int	i = 0;

	if (PC_Int_Parse(handle, &i))
	{
		if (i)
		{
			item->flags |= ITF_ISSABER;
			UI_CacheSaberGlowGraphics();
			if (!ui_saber_parms_parsed)
			{
				UI_SaberLoadParms();
			}
		}
		else
		{
			item->flags &= ~ITF_ISSABER;
		}

		return qtrue;
	}
#endif
	return qfalse;
}

static qboolean ItemParse_isSaber2(itemDef_t* item, int handle)
{
#ifndef _CGAME
	int	i = 0;
	if (PC_Int_Parse(handle, &i))
	{
		if (i)
		{
			item->flags |= ITF_ISSABER2;
			UI_CacheSaberGlowGraphics();
			if (!ui_saber_parms_parsed)
			{
				UI_SaberLoadParms();
			}
		}
		else
		{
			item->flags &= ~ITF_ISSABER2;
		}

		return qtrue;
	}
#endif

	return qfalse;
}
#endif

static void Item_TextScroll_BuildLines(itemDef_t* item)
{
#ifdef SP_GAME
	// new asian-aware line breaker...  (pasted from elsewhere late @ night, hence aliasing-vars ;-)
	//
	const auto scrollPtr = static_cast<textScrollDef_t*>(item->typeData);
	const char* psText = item->text; // for copy/paste ease
	const int iBoxWidth = item->window.rect.w - SCROLLBAR_SIZE - 10;

	qboolean bIsTrailingPunctuation;

	if (!psText)
	{
		return;
	}

	if (*psText == '@') // string reference
	{
		psText = SE_GetString(&psText[1]);
	}

	const char* psCurrentTextReadPos = psText;
	const char* psReadPosAtLineStart = psCurrentTextReadPos;
	const char* psBestLineBreakSrcPos = psCurrentTextReadPos;

	if (!scrollPtr)
	{
		return; // SJE: typeData alloc can fail
	}

	scrollPtr->iLineCount = 0;
	memset(scrollPtr->pLines, 0, sizeof scrollPtr->pLines);

	while (*psCurrentTextReadPos && scrollPtr->iLineCount < MAX_TEXTSCROLL_LINES)
	{
		char sLineForDisplay[2048]{}; // ott

		// construct a line...
		//
		psCurrentTextReadPos = psReadPosAtLineStart;
		sLineForDisplay[0] = '\0';
		while (*psCurrentTextReadPos)
		{
			int iAdvanceCount = 0;
			const char* psLastGood_s = psCurrentTextReadPos;

			// read letter...
			//
			const unsigned int uiLetter = ui.AnyLanguage_ReadCharFromString((char*)psCurrentTextReadPos, &iAdvanceCount,
				&bIsTrailingPunctuation);
			psCurrentTextReadPos += iAdvanceCount;

			// concat onto string so far...
			//
			if (uiLetter == 32 && sLineForDisplay[0] == '\0')
			{
				psReadPosAtLineStart++;
				continue; // unless it's a space at the start of a line, in which case ignore it.
			}

			if (uiLetter > 255)
			{
				Q_strcat(sLineForDisplay, sizeof sLineForDisplay, va("%c%c", uiLetter >> 8, uiLetter & 0xFF));
			}
			else
			{
				Q_strcat(sLineForDisplay, sizeof sLineForDisplay, va("%c", uiLetter & 0xFF));
			}

			if (uiLetter == '\n')
			{
				// explicit new line...
				//
				sLineForDisplay[strlen(sLineForDisplay) - 1] = '\0'; // kill the CR
				psReadPosAtLineStart = psCurrentTextReadPos;
				psBestLineBreakSrcPos = psCurrentTextReadPos;

				// hack it to fit in with this code...
				//
				scrollPtr->pLines[scrollPtr->iLineCount] = String_Alloc(sLineForDisplay);
				break; // print this line
			}
			if (DC->textWidth(sLineForDisplay, item->textscale, item->font) >= iBoxWidth)
			{
				// reached screen edge, so cap off string at bytepos after last good position...
				//
				if (uiLetter > 255 && bIsTrailingPunctuation && !ui.Language_UsesSpaces())
				{
					// Special case, don't consider line breaking if you're on an asian punctuation char of
					//	a language that doesn't use spaces...
					//
				}
				else
				{
					if (psBestLineBreakSrcPos == psReadPosAtLineStart)
					{
						//  aarrrggh!!!!!   we'll only get here is someone has fed in a (probably) garbage string,
						//		since it doesn't have a single space or punctuation mark right the way across one line
						//		of the screen.  So far, this has only happened in testing when I hardwired a taiwanese
						//		string into this function while the game was running in english (which should NEVER happen
						//		normally).  On the other hand I suppose it's entirely possible that some taiwanese string
						//		might have no punctuation at all, so...
						//
						psBestLineBreakSrcPos = psLastGood_s; // force a break after last good letter
					}

					sLineForDisplay[psBestLineBreakSrcPos - psReadPosAtLineStart] = '\0';
					psReadPosAtLineStart = psCurrentTextReadPos = psBestLineBreakSrcPos;

					// hack it to fit in with this code...
					//
					scrollPtr->pLines[scrollPtr->iLineCount] = String_Alloc(sLineForDisplay);
					break; // print this line
				}
			}

			// record last-good linebreak pos...  (ie if we've just concat'd a punctuation point (western or asian) or space)
			//
			if (bIsTrailingPunctuation || uiLetter == ' ' || uiLetter > 255 && !ui.Language_UsesSpaces())
			{
				psBestLineBreakSrcPos = psCurrentTextReadPos;
			}
		}

		/// arrgghh, this is gettng horrible now...
		//
		if (scrollPtr->pLines[scrollPtr->iLineCount] == nullptr && strlen(sLineForDisplay))
		{
			// then this is the last line and we've just run out of text, no CR, no overflow etc...
			//
			scrollPtr->pLines[scrollPtr->iLineCount] = String_Alloc(sLineForDisplay);
		}

		scrollPtr->iLineCount++;
	}
#else
#if 1

	// new asian-aware line breaker...  (pasted from elsewhere late @ night, hence aliasing-vars ;-)
	//
	textScrollDef_t* scrollPtr = item->typeData.textscroll;
	const char* psText = item->text; // for copy/paste ease
	const int iBoxWidth = item->window.rect.w - SCROLLBAR_SIZE - 10;

	qboolean bIsTrailingPunctuation = qfalse;

	if (!psText || !scrollPtr) // TaystJK fix: an invalid menu item has no textscroll data
	{
		return;
	}

	char text[2048] = { 0 }; // outside the if: psText may point into it below
	if (*psText == '@') // string reference
	{
		trap->SE_GetStringTextString(&psText[1], text, sizeof text);
		psText = text;
	}

	const char* psCurrentTextReadPos = psText;
	const char* psReadPosAtLineStart = psCurrentTextReadPos;
	const char* psBestLineBreakSrcPos = psCurrentTextReadPos;

	if (!scrollPtr)
	{
		return; // SJE: typeData alloc can fail
	}

	scrollPtr->iLineCount = 0;
	memset((char*)scrollPtr->pLines, 0, sizeof scrollPtr->pLines);

	while (*psCurrentTextReadPos && scrollPtr->iLineCount < MAX_TEXTSCROLL_LINES)
	{
		char sLineForDisplay[2048] = { 0 }; // ott

		// construct a line...
		//
		psCurrentTextReadPos = psReadPosAtLineStart;
		sLineForDisplay[0] = '\0';
		while (*psCurrentTextReadPos)
		{
			int iAdvanceCount = 0;
			const char* psLastGood_s = psCurrentTextReadPos;

			// read letter...
			//
			const unsigned int uiLetter = trap->R_AnyLanguage_ReadCharFromString(psCurrentTextReadPos, &iAdvanceCount,
				&bIsTrailingPunctuation);
			psCurrentTextReadPos += iAdvanceCount;

			// concat onto string so far...
			//
			if (uiLetter == 32 && sLineForDisplay[0] == '\0')
			{
				psReadPosAtLineStart++;
				continue; // unless it's a space at the start of a line, in which case ignore it.
			}

			if (uiLetter > 255)
			{
				Q_strcat(sLineForDisplay, sizeof sLineForDisplay, va("%c%c", uiLetter >> 8, uiLetter & 0xFF));
			}
			else
			{
				Q_strcat(sLineForDisplay, sizeof sLineForDisplay, va("%c", uiLetter & 0xFF));
			}

			if (uiLetter == '\n')
			{
				// explicit new line...
				//
				sLineForDisplay[strlen(sLineForDisplay) - 1] = '\0'; // kill the CR
				psReadPosAtLineStart = psCurrentTextReadPos;
				psBestLineBreakSrcPos = psCurrentTextReadPos;

				// hack it to fit in with this code...
				//
				scrollPtr->pLines[scrollPtr->iLineCount] = String_Alloc(sLineForDisplay);
				break; // print this line
			}
			if (DC->textWidth(sLineForDisplay, item->textscale, item->i_menu_font) >= iBoxWidth)
			{
				// reached screen edge, so cap off string at bytepos after last good position...
				//
				if (uiLetter > 255 && bIsTrailingPunctuation && !trap->R_Language_UsesSpaces())
				{
					// Special case, don't consider line breaking if you're on an asian punctuation char of
					//	a language that doesn't use spaces...
					//
				}
				else
				{
					if (psBestLineBreakSrcPos == psReadPosAtLineStart)
					{
						//  aarrrggh!!!!!   we'll only get here is someone has fed in a (probably) garbage string,
						//		since it doesn't have a single space or punctuation mark right the way across one line
						//		of the screen.  So far, this has only happened in testing when I hardwired a taiwanese
						//		string into this function while the game was running in english (which should NEVER happen
						//		normally).  On the other hand I suppose it's entirely possible that some taiwanese string
						//		might have no punctuation at all, so...
						//
						psBestLineBreakSrcPos = psLastGood_s; // force a break after last good letter
					}

					sLineForDisplay[psBestLineBreakSrcPos - psReadPosAtLineStart] = '\0';
					psReadPosAtLineStart = psCurrentTextReadPos = psBestLineBreakSrcPos;

					// hack it to fit in with this code...
					//
					scrollPtr->pLines[scrollPtr->iLineCount] = String_Alloc(sLineForDisplay);
					break; // print this line
				}
			}

			// record last-good linebreak pos...  (ie if we've just concat'd a punctuation point (western or asian) or space)
			//
			if (bIsTrailingPunctuation || uiLetter == ' ' || uiLetter > 255 && !trap->R_Language_UsesSpaces())
			{
				psBestLineBreakSrcPos = psCurrentTextReadPos;
			}
		}

		/// arrgghh, this is gettng horrible now...
		//
		if (scrollPtr->pLines[scrollPtr->iLineCount] == NULL && strlen(sLineForDisplay))
		{
			// then this is the last line and we've just run out of text, no CR, no overflow etc...
			//
			scrollPtr->pLines[scrollPtr->iLineCount] = String_Alloc(sLineForDisplay);
		}

		scrollPtr->iLineCount++;
	}

#else
	// old version...
	//
	int				 width;
	char* lineStart;
	char* lineEnd;
	float			 w;
	float			 cw;

	textScrollDef_t* scrollPtr = item->typeData.textscroll;

	scrollPtr->iLineCount = 0;
	width = scrollPtr->maxLineChars;
	lineStart = (char*)item->text;
	lineEnd = lineStart;
	w = 0;

	// Keep going as long as there are more lines
	while (scrollPtr->iLineCount < MAX_TEXTSCROLL_LINES)
	{
		// End of the road
		if (*lineEnd == '\0')
		{
			if (lineStart < lineEnd)
			{
				scrollPtr->pLines[scrollPtr->iLineCount++] = lineStart;
			}

			break;
		}

		// Force a line end if its a '\n'
		else if (*lineEnd == '\n')
		{
			*lineEnd = '\0';
			scrollPtr->pLines[scrollPtr->iLineCount++] = lineStart;
			lineStart = lineEnd + 1;
			lineEnd = lineStart;
			w = 0;
			continue;
		}

		// Get the current character width
		cw = DC->textWidth(va("%c", *lineEnd), item->textscale, item->i_menu_font);

		// Past the end of the boundary?
		if (w + cw > (item->window.rect.w - SCROLLBAR_SIZE - 10))
		{
			// Past the end so backtrack to the word boundary
			while (*lineEnd != ' ' && *lineEnd != '\t' && lineEnd > lineStart)
			{
				lineEnd--;
			}

			*lineEnd = '\0';
			scrollPtr->pLines[scrollPtr->iLineCount++] = lineStart;

			// Skip any whitespaces
			lineEnd++;
			while ((*lineEnd == ' ' || *lineEnd == '\t') && *lineEnd)
			{
				lineEnd++;
			}

			lineStart = lineEnd;
			w = 0;
		}
		else
		{
			w += cw;
			lineEnd++;
		}
	}
#endif
#endif
}

/*
===============
Item_InitControls
	init's special control types
===============
*/
void Item_InitControls(itemDef_t* item)
{
	if (item == NULL)
	{
		return;
	}
	if (item->type == ITEM_TYPE_LISTBOX)
	{
#ifdef SP_GAME
		const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
		listBoxDef_t* listPtr = item->typeData.listbox;
#endif
		item->cursorPos = 0;
		if (listPtr)
		{
			listPtr->cursorPos = 0;
			listPtr->startPos = 0;
			listPtr->endPos = 0;
			listPtr->cursorPos = 0;
		}
	}
}

/*
=================
Int_Parse
=================
*/
#ifdef SP_GAME
qboolean Int_Parse(const char** p, int* i)
{
#else
qboolean Int_Parse(char** p, int* i)
{
#endif
	const char* token = COM_ParseExt(p, qfalse);

	if (token && token[0] != 0)
	{
		*i = atoi(token);
		return qtrue;
	}
	return qfalse;
}

/*
=================
String_Parse
=================
*/
#ifdef SP_GAME
qboolean String_Parse(const char** p, const char** out)
{
#else
qboolean String_Parse(char** p, const char** out)
{
#endif
	const char* token = COM_ParseExt(p, qfalse);
	if (token && token[0] != 0)
	{
		*out = String_Alloc(token);
#ifdef SP_GAME
		return static_cast<qboolean>(*out != nullptr);
	}
	return qfalse;
}
#else
		return *out != NULL;
	}
	return qfalse;
}

static qboolean Script_playLooped(itemDef_t* item, char** args)
{
	const char* val = NULL;
	if (String_Parse(args, &val))
	{
		DC->stopBackgroundTrack();
		DC->startBackgroundTrack(val, val, qfalse);
	}
	return qtrue;
}

commandDef_t commandList[] =
{
	{ "fadein", &Script_FadeIn }, // group/name
	{ "fadeout", &Script_FadeOut }, // group/name
	{ "show", &Script_Show }, // group/name
	{ "hide", &Script_Hide }, // group/name
	{ "setcolor", &Script_SetColor }, // works on this
	{ "open", &Script_Open }, // nenu
	{ "close", &Script_Close }, // menu
	{ "setasset", &Script_SetAsset }, // works on this
	{ "setbackground", &Script_SetBackground }, // works on this
	{ "setitemrectcvar", &Script_SetItemRectCvar }, // group/name
	{ "setitembackground", &Script_SetItemBackground }, // group/name
	{ "setitemtext", &Script_SetItemText }, // group/name
	{ "setitemcolor", &Script_SetItemColor }, // group/name
	{ "setitemcolorcvar", &Script_SetItemColorCvar }, // group/name
	{ "setitemrect", &Script_SetItemRect }, // group/name
	{ "setteamcolor", &Script_SetTeamColor }, // sets this background color to team color
	{ "setfocus", &Script_SetFocus }, // sets focus
	{ "setplayermodel", &Script_SetPlayerModel }, // sets model
	{ "transition", &Script_Transition }, // group/name
	{ "setcvar", &Script_SetCvar }, // name
	{ "setcvartocvar", &Script_SetCvarToCvar }, // name
	{ "exec", &Script_Exec }, // group/name
	{ "play", &Script_Play }, // group/name
	{ "playlooped", &Script_playLooped }, // group/name
	{ "orbit", &Script_Orbit }, // group/name
	{ "scale", &Script_Scale }, // group/name
	{ "disable", &Script_Disable }, // group/name
	{ "defer", &Script_Defer }, //
	{ "rundeferred", &Script_RunDeferred }, //
	{ "transition2", &Script_Transition2 }, // group/name
	{ "playvoice", &Script_PlayVoice },
};

int scriptCommandCount = sizeof commandList / sizeof(commandDef_t);
#endif

/*
===============
Item_RunScript
===============
*/
void Item_RunScript(itemDef_t* item, const char* s)
{
#ifdef SP_GAME
	const char* p = nullptr;

	uiInfo.runScriptItem = item;

	if (item && s && s[0])
	{
		p = s;
		COM_BeginParseSession();
		while (true)
		{
#else
	char script[2048] = { 0 }, * p = NULL;

	script[0] = 0;

	if (item && s && s[0])
	{
		Q_strcat(script, 2048, s);
		p = script;

		while (1)
		{
#endif
			const char* command = NULL;
			// expect command then arguments, ; ends command, NULL ends script
			if (!String_Parse(&p, &command))
			{
#ifdef SP_GAME
				break;
#else
				return;
#endif
			}

			if (command[0] == ';' && command[1] == '\0')
			{
				continue;
			}

			qboolean bRan = qfalse;
			for (int i = 0; i < scriptCommandCount; i++)
			{
				if (Q_stricmp(command, commandList[i].name) == 0)
				{
					// Allow a script command to stop processing the script
					if (!commandList[i].handler(item, &p))
					{
#ifdef SP_GAME
						COM_EndParseSession();
						return;
					}

					bRan = qtrue;
					break;
				}
			}
			// not in our auto list, pass to handler
			if (!bRan)
			{
				// Allow any script command to fail
				if (!DC->runScript(&p))
				{
					break;
				}
			}
		}
		COM_EndParseSession();
	}
}

/*
===============
Menu_SetupKeywordHash
===============
*/
void Menu_SetupKeywordHash()
{
	memset(menuParseKeywordHash, 0, sizeof menuParseKeywordHash);
	for (int i = 0; menuParseKeywords[i].keyword; i++)
	{
		KeywordHash_Add(menuParseKeywordHash, &menuParseKeywords[i]);
	}
}

/*
===============
Menus_ActivateByName
===============
*/
menuDef_t* Menus_ActivateByName(const char* p)
{
	// Nina override
	if (ui_com_outcast.integer == 7 && Q_stricmp(p, "ingameWpnSelect") == 0)
	{
		p = "ingameWpnSelectNINA";
	}
	if (ui_com_outcast.integer == 7 && Q_stricmp(p, "ingameWpnSelectHelp") == 0)
	{
		p = "ingameWpnSelectHelpNINA";
	}
	if (ui_com_outcast.integer == 7 && Q_stricmp(p, "ingameForceSelect") == 0)
	{
		p = "ingameForceSelectNINA";
	}
	if (ui_com_outcast.integer == 7 && Q_stricmp(p, "ingameForceHelp") == 0)
	{
		p = "ingameForceHelpNINA";
	}

	menuDef_t* m = nullptr;
	menuDef_t* focus = Menu_GetFocused();

	for (int i = 0; i < menuCount; i++)
	{
		if (Q_stricmp(Menus[i].window.name, p) == 0)
		{
			m = &Menus[i];
			Menus_Activate(m);

			if (openMenuCount < MAX_OPEN_MENUS && focus != nullptr)
			{
				menuStack[openMenuCount++] = focus;
			}
		}
		else
		{
			Menus[i].window.flags &= ~WINDOW_HASFOCUS;
		}
	}

	if (!m)
	{
		if (!Q_stricmp(p, "ingameMissionSelect1"))
		{
			UI_LoadMenus("ui/tier1.txt", qfalse);
			Menus_CloseAll();
			Menus_OpenByName("ingameMissionSelect1");
		}
		else if (!Q_stricmp(p, "ingameMissionSelect2"))
		{
			UI_LoadMenus("ui/tier2.txt", qfalse);
			Menus_CloseAll();
			Menus_OpenByName("ingameMissionSelect2");
		}
		else if (!Q_stricmp(p, "ingameMissionSelect3"))
		{
			UI_LoadMenus("ui/tier3.txt", qfalse);
			Menus_CloseAll();
			Menus_OpenByName("ingameMissionSelect3");
		}
		else
		{
			Com_Printf(S_COLOR_YELLOW"WARNING: Menus_ActivateByName: Unable to find menu \"%s\"\n", p);
		}
	}

	// Force select help (p is already the NINA name in Nina mode, see the override above)
	if (!Q_stricmp(p, "ingameForceSelect") || !Q_stricmp(p, "ingameForceSelectNINA"))
	{
		if (Cvar_VariableIntegerValue("tier_storyinfo") == 1)
		{
			if (ui_com_outcast.integer == 7)
			{
				Menus_OpenByName("ingameForceHelpNINA");
			}
			else
			{
				Menus_OpenByName("ingameForceHelp");
			}
		}
	}

	// Weapon select help (Nina override already handled above)
	if (!Q_stricmp(p, "ingameWpnSelect") || !Q_stricmp(p, "ingameWpnSelectNINA"))
	{
		if (Cvar_VariableIntegerValue("tier_storyinfo") == 1)
		{
			if (ui_com_outcast.integer == 7)
			{
				Menus_OpenByName("ingameWpnSelectHelpNINA");
			}
			else
			{
				Menus_OpenByName("ingameWpnSelectHelp");
			}
		}
	}

	Menu_HandleMouseMove(m, DC->cursorx, DC->cursory);

	return m;
}
#else
						return;
					}

					bRan = qtrue;
					break;
				}
			}

			// not in our auto list, pass to handler
			if (!bRan)
			{
				DC->runScript(&p);
			}
		}
	}
}
static void Display_CloseCinematics();
#endif

/*
===============
Menus_Activate
===============
*/
void Menus_Activate(menuDef_t* menu)
{
	menu->window.flags |= WINDOW_HASFOCUS | WINDOW_VISIBLE;

#ifdef SP_GAME
	if (menu->onOpen)
	{
		itemDef_t item;
		item.parent = menu;
		item.window.flags = 0; //err, item is fake here, but we want a valid flag before calling runscript
		Item_RunScript(&item, menu->onOpen);

		if (item.window.flags & WINDOW_SCRIPTWAITING) //in case runscript set waiting, copy it up to the menu
		{
			menu->window.flags |= WINDOW_SCRIPTWAITING;
			menu->window.delayedScript = item.window.delayedScript;
			menu->window.delayTime = item.window.delayTime;
		}
	}
	menu->appearanceTime = 0;
	menu->appearanceCnt = 0;
}

static const char* g_bindCommands[] =
{
	"pazaak",
	"shop", // the shop menu (2026-10-31, g_pazaak shop code)
	"ally_follow", // ally orders (2026-11-09, g_cmds.cpp Cmd_AllyOrder_f)
	"ally_hold",
	"ally_attack",
	"+md_wheel", // the weapon / force wheel (cgame), held
	"+md_forcewheel", // the same wheel on the force ring
	"+altattack",
	"+attack",
	"+back",
#ifndef JK2_MODE
	"+force_drain",
#endif
	"+force_grip",
	"+force_lightning",
	"+forward",
	"+left",
	"+lookdown",
	"+lookup",
	"+mlook",
	"+movedown",
	"+moveleft",
	"+moveright",
	"+moveup",
	"+right",
	"+speed",
	"+strafe",
	"+use",
	"+useforce",
	"centerview",
	"cg_thirdperson !",
	"datapad",
	"exitview",
	"recorddemo", // video recording (Controls binds)
	"stoprecord",
#ifndef JK2_MODE
	"force_absorb",
#endif
	"force_distract",
	"force_heal",
#ifndef JK2_MODE
	"force_protect",
#endif
	"force_pull",
#ifndef JK2_MODE
	"force_rage",
	"force_sight",
#endif
	"force_speed",
#ifndef JK2_MODE
	"ForceStasis",
	"force_destruction",
	"force_grasp",
	"force_repulse",
	"force_strike",
	"force_blast",
	"force_fear",
	"force_deadlysight",
	"force_insanity",
	"force_blinding",
	"force_darkstasis",
	"force_projection",
#endif
	"force_throw",
	"forcenext",
	"forceprev",
	"invnext",
	"invprev",
	"invuse",
	"load auto",
	"load quick",
	"saberAttackCycle",
	"save quick",
	"taunt",
	"uimenu ingameloadmenu",
	"uimenu ingameloadJKAMenu",
	"uimenu ingameloadJKOmenu",
	"uimenu ingameloadCROmenu",
	"uimenu ingameloadYAVMenu",
	"uimenu ingameloadDFMenu",
	"uimenu ingameloadKOTORMenu",
	"uimenu ingameloadSUVMenu",
	"uimenu ingameloadNINAMenu",
	"uimenu ingameloadVENGMenu",
	"uimenu ingamesavemenu",
	"uimenu ingamesaveJKAMenu",
	"uimenu ingamesaveJKOmenu",
	"uimenu ingamesaveCRmenu",
	"uimenu ingamesaveYAVmenu",
	"uimenu ingamesaveDFmenu",
	"uimenu ingamesaveKOTORmenu",
	"uimenu ingamesaveSUVmenu",
	"uimenu ingamesaveNINAMenu",
	"uimenu ingamesaveVENGmenu",
	"use_bacta",
	"use_electrobinoculars",
	"use_lightamp_goggles",
	"use_seeker",
	"use_sentry",
	"weapnext",
	"weapon 0",
	"weapon 1",
	"weapon 10",
	"weapon 11",
	"weapon 12",
	"weapon 13",
	"weapon 2",
	"weapon 3",
	"weapon 4",
	"weapon 5",
	"weapon 6",
	"weapon 7",
	"weapon 8",
	"weapon 9",
	"weapprev",
	"zoom",
	"victory",
	"bow",
	"meditate",
	"flourish",
	"gloat",
	"+button9",
	"+button10",
	"+button11",
	"+button12",
	"+button13",
	"+button14",
	"+button15",
	"+button16",
	"+button17",
	"+button18",
	"+button19",
	"+button20",
	"use_Cloak",
	"weather",
	"saberdown",
	//emotes
	"myhead",
	"cower",
	"smack",
	"enraged",
	"victory2",
	"victory3",
	"swirl",
	"dance",
	"dance2",
	"dance3",
	"sit2",
	"point",
	"kneel2",
	"kneel",
	"laydown",
	"breakdance",
	"cheer",
	"comeon",
	"headshake",
	"headnod",
	"surrender",
	"reload",
	"atease",
	"punch",
	"intimidate",
	"slash",
	"sit",
	"harlem",
	"hello",
	"hips",
	"won",
	"emote",
	"vstr npc_spawn_recent",
	"use_barrier",
	"use_jetpack",
	"scale",
	"r_weather",
	"reload_strings",
	"g_char_model"
};

#define g_bindCount ARRAY_LEN(g_bindCommands)

static int g_bindKeys[g_bindCount][2];
#else
	// every page opens with the character preview facing the front (the model_angle 180 of the menus)
	DC->setCVar("ui_char_model_angle", "180");
	if (menu->onOpen)
	{
		itemDef_t item = { 0 };
		item.parent = menu;
		Item_RunScript(&item, menu->onOpen);
	}

	if (menu->soundName && *menu->soundName)
	{
		//		DC->stopBackgroundTrack();					// you don't want to do this since it will reset s_rawend
		DC->startBackgroundTrack(menu->soundName, menu->soundName, qfalse);
	}

	menu->appearanceTime = 0;
	Display_CloseCinematics();
}
#endif

/*
=================
Controls_GetKeyAssignment
=================
*/
static void Controls_GetKeyAssignment(const char* command, int* twokeys)
{
	twokeys[0] = twokeys[1] = -1;
	int count = 0;

	for (int j = 0; j < MAX_KEYS; j++)
	{
#ifdef SP_GAME
		char b[256];
#else
		char b[256] = { 0 };
#endif
		DC->getBindingBuf(j, b, sizeof b);
		if (*b && !Q_stricmp(b, command))
		{
			twokeys[count] = j;
			count++;
			if (count == 2)
				break;
		}
	}
}

#ifdef SP_GAME
/*
=================
Controls_GetConfig
=================
*/
void Controls_GetConfig()
{
	// iterate each command, get its numeric binding
	for (size_t i = 0; i < g_bindCount; i++)
		Controls_GetKeyAssignment(g_bindCommands[i], g_bindKeys[i]);
}
#endif

/*
===============
Item_SetScreenCoords
===============
*/
static void Item_SetScreenCoords(itemDef_t* item, float x, float y)
{
#ifdef SP_GAME
	if (item == nullptr)
	{
		return;
	}
#else
	if (item == NULL)
		return;
#endif

	if (item->window.border != 0)
	{
		x += item->window.borderSize;
		y += item->window.borderSize;
	}

	item->window.rect.x = x + item->window.rectClient.x;
	item->window.rect.y = y + item->window.rectClient.y;
	item->window.rect.w = item->window.rectClient.w;
	item->window.rect.h = item->window.rectClient.h;

	// force the text rects to recompute
	item->textRect.w = 0;
	item->textRect.h = 0;

#ifdef SP_GAME
	switch (item->type)
	{
	case ITEM_TYPE_TEXTSCROLL:
	{
		const auto scroll_ptr = static_cast<textScrollDef_t*>(item->typeData);
#else
	if (item->type == ITEM_TYPE_TEXTSCROLL)
	{
		textScrollDef_t* scroll_ptr = item->typeData.textscroll;
#endif
		if (scroll_ptr)
		{
			scroll_ptr->startPos = 0;
			scroll_ptr->endPos = 0;
		}

		Item_TextScroll_BuildLines(item);

#ifdef SP_GAME
		break;
	}
	default:;
	}
}

static void Menu_FreeGhoulItems(menuDef_t* menu)
{
	for (int i = 0; i < menu->itemCount; i++)
	{
		for (int j = 0; j < menu->items[i]->ghoul2.size(); j++)
		{
			if (menu->items[i]->ghoul2[j].mModelindex >= 0)
			{
				DC->g2_RemoveGhoul2Model(menu->items[i]->ghoul2, j);
			}
		}
		menu->items[i]->ghoul2.clear(); //clear is the public Free so i can actually remove this slot
	}
}

/*
===============
Menu_Reset
===============
*/
void Menu_Reset()
{
	for (int i = 0; i < menuCount; i++)
	{
		Menu_FreeGhoulItems(&Menus[i]);
	}

	menuCount = 0;
}
#else
	}
}
#endif

/*
===============
Menu_UpdatePosition
===============
*/
static void Menu_UpdatePosition(const menuDef_t* menu)
{
	if (menu == NULL)
	{
		return;
	}

	float x = menu->window.rect.x;
	float y = menu->window.rect.y;
	if (menu->window.border != 0)
	{
		x += menu->window.borderSize;
		y += menu->window.borderSize;
	}

	for (int i = 0; i < menu->itemCount; i++)
	{
		Item_SetScreenCoords(menu->items[i], x, y);
	}
}

/*
===============
Menu_PostParse
===============
*/
void Menu_PostParse(menuDef_t* menu)
{
#ifdef SP_GAME
	if (menu == nullptr)
	{
		return;
	}
#else
	if (menu == NULL)
		return;
#endif

	if (menu->fullScreen)
	{
		menu->window.rect.x = 0;
		menu->window.rect.y = 0;
		menu->window.rect.w = 640;
		menu->window.rect.h = 480;
	}
	Menu_UpdatePosition(menu);
}

/*
===============
Menu_Init
===============
*/
void Menu_Init(menuDef_t* menu)
{
	memset(menu, 0, sizeof(menuDef_t));
	menu->cursorItem = -1;

#ifdef SP_GAME
	UI_Cursor_Show(qtrue);

	if (DC)
	{
#endif
		menu->fadeAmount = DC->Assets.fadeAmount;
		menu->fadeClamp = DC->Assets.fadeClamp;
		menu->fadeCycle = DC->Assets.fadeCycle;
#ifdef SP_GAME
	}

	Window_Init(&menu->window);
}

/*
===============
Menu_Parse
===============
*/
static qboolean Menu_Parse(char* inbuffer, menuDef_t* menu)
{
	bool nest = false;
	char* buffer = inbuffer;

	char* token2 = PC_ParseExt();

	if (!token2)
	{
		return qfalse;
	}

	if (*token2 != '{')
	{
		PC_ParseWarning("Misplaced {");
		return qfalse;
	}
	while (true)
	{
		token2 = PC_ParseExt();
		if (!token2)
		{
			PC_ParseWarning("End of file inside menu.");
			return qfalse;
		}

		if (*token2 == '}')
		{
			return qtrue;
		}

		if (nest && *token2 == 0)
		{
			PC_EndParseSession(buffer);

			nest = false;
			continue;
		}
		const keywordHash_t* key = KeywordHash_Find(menuParseKeywordHash, token2);

		if (!key)
		{
			PC_ParseWarning(va("Unknown menu keyword %s", token2));
			continue;
		}

		if (!key->func((itemDef_t*)menu))
		{
			PC_ParseWarning(va("Couldn't parse menu keyword %s as %s", token2, key->keyword));
			return qfalse;
		}
	}
}

/*
===============
Menu_New
===============
*/
void Menu_New(char* buffer)
{
#else
	Window_Init(&menu->window);
}
static qboolean Menu_Parse(const int inbuffer, menuDef_t* menu);

/*
===============
Menu_New
===============
*/
void Menu_New(const int buffer)
{
#endif
	menuDef_t* menu = &Menus[menuCount];

	if (menuCount < MAX_MENUS)
	{
		Menu_Init(menu);
		if (Menu_Parse(buffer, menu))
		{
			Menu_PostParse(menu);
			menuCount++;
		}
	}
}

#ifdef SP_GAME
/*
===============
Menus_CloseAll
===============
*/
// A map load is starting (CL_MapLoading) and the UI is shut down a moment later (CL_FlushMemory): hide every menu,
// WITHOUT running close scripts (nothing a menu's onClose does should happen at a map start), so the screen drawn
// before the load is the loading splash (UI_DrawConnect) and not the menu that was clicked, frozen until the UI restarts.
void Menus_HideAllForMapLoad()
{
	for (int i = 0; i < menuCount; i++)
	{
		Menus[i].window.flags &= ~(WINDOW_HASFOCUS | WINDOW_VISIBLE);
	}
	openMenuCount = 0;
}

void Menus_CloseAll()
{
#else
void Menus_CloseAll()
{
	g_waitingForKey = qfalse;
#endif
	for (int i = 0; i < menuCount; i++)
	{
		Menu_RunCloseScript(&Menus[i]);
		Menus[i].window.flags &= ~(WINDOW_HASFOCUS | WINDOW_VISIBLE);
	}

	// Clear the menu stack
	openMenuCount = 0;

#ifdef SP_GAME
}

/*
===============
PC_StartParseSession
===============
*/

int PC_StartParseSession(const char* fileName, char** buffer)
{
	// Try to open file and read it in.
	const int len = ui.FS_ReadFile(fileName, (void**)buffer);

	// Not there?
	if (len > 0)
	{
		COM_BeginParseSession();

		Q_strncpyz(parseData[parseDataCount].fileName, fileName, sizeof parseData[0].fileName);
		parseData[parseDataCount].bufferStart = *buffer;
		parseData[parseDataCount].bufferCurrent = *buffer;
	}

	return len;
}

/*
===============
PC_EndParseSession
===============
*/
void PC_EndParseSession(char* buffer)
{
	COM_EndParseSession();
	ui.FS_FreeFile(buffer); //let go of the buffer
}

/*
===============
PC_ParseWarning
===============
*/
void PC_ParseWarning(const char* message)
{
	ui.Printf(S_COLOR_YELLOW "WARNING: %s Line #%d of File '%s'\n", message, parseData[parseDataCount].com_lines,
		parseData[parseDataCount].fileName);
}

char* PC_ParseExt()
{
	if (parseDataCount < 0)
		Com_Error(ERR_FATAL, "PC_ParseExt: parseDataCount < 0 (be sure to call PC_StartParseSession!)");
	return COM_ParseExt(&parseData[parseDataCount].bufferCurrent, qtrue);
}

qboolean PC_ParseString(const char** string)
{
	if (parseDataCount < 0)
		Com_Error(ERR_FATAL, "PC_ParseString: parseDataCount < 0 (be sure to call PC_StartParseSession!)");

	int hold = COM_ParseString(&parseData[parseDataCount].bufferCurrent, string);

	while (hold == 0 && **string == 0)
	{
		hold = COM_ParseString(&parseData[parseDataCount].bufferCurrent, string);
	}

	return static_cast<qboolean>(hold != 0);
}

qboolean PC_ParseInt(int* number)
{
	if (parseDataCount < 0)
		Com_Error(ERR_FATAL, "PC_ParseInt: parseDataCount < 0 (be sure to call PC_StartParseSession!)");

	return COM_ParseInt(&parseData[parseDataCount].bufferCurrent, number);
}

qboolean PC_ParseFloat(float* number)
{
	if (parseDataCount < 0)
		Com_Error(ERR_FATAL, "PC_ParseFloat: parseDataCount < 0 (be sure to call PC_StartParseSession!)");

	return COM_ParseFloat(&parseData[parseDataCount].bufferCurrent, number);
}

qboolean PC_ParseColor(vec4_t* color)
{
	if (parseDataCount < 0)
		Com_Error(ERR_FATAL, "PC_ParseColor: parseDataCount < 0 (be sure to call PC_StartParseSession!)");

	return COM_ParseVec4(&parseData[parseDataCount].bufferCurrent, color);
}

/*
=================
Menu_Count
=================
*/
int Menu_Count()
{
	return menuCount;
}
#else
	FPMessageTime = 0;
}

int Menu_Count()
{
	return menuCount;
}
void Menu_Paint(menuDef_t* menu, const qboolean forcePaint);
#endif

/*
=================
Menu_PaintAll
=================
*/
void Menu_PaintAll()
{
	if (captureFunc)
	{
		captureFunc(captureData);
	}

#ifdef SP_GAME
	for (int i = 0; i < menuCount; i++)
	{
		Menu_Paint(&Menus[i], qfalse);
	}

	if (uis.debugMode)
	{
		vec4_t v = { 1, 1, 1, 1 };
		DC->drawText(5, 25, .75, v, va("(%d,%d)", DC->cursorx, DC->cursory), 0, 0, DC->Assets.qhMediumFont);
		DC->drawText(5, 10, .75, v, va("fps: %f", DC->FPS), 0, 0, DC->Assets.qhMediumFont);
	}
}

/*
=================
Menu_Paint
=================
*/
void Menu_Paint(menuDef_t* menu, qboolean forcePaint)
{
	int i = 0;

	if (menu == nullptr)
	{
		return;
	}

	if (menu->window.flags & WINDOW_SCRIPTWAITING)
	{
		if (DC->realTime > menu->window.delayTime)
		{
			// Time has elapsed, resume running whatever script we saved
			itemDef_t item;
			item.parent = menu;
			item.window.flags = 0; //clear before calling RunScript
			menu->window.flags &= ~WINDOW_SCRIPTWAITING;
			Item_RunScript(&item, menu->window.delayedScript);

			// Could have hit another delay. Need to hoist from fake item
			if (item.window.flags & WINDOW_SCRIPTWAITING)
			{
				menu->window.flags |= WINDOW_SCRIPTWAITING;
				menu->window.delayedScript = item.window.delayedScript;
				menu->window.delayTime = item.window.delayTime;
			}
		}
	}
#else
	for (int i = 0; i < Menu_Count(); i++)
	{
		Menu_Paint(&Menus[i], qfalse);
	}

	if (debugMode)
	{
		vec4_t v = { 1, 1, 1, 1 };
		DC->drawText(5, 25, .75, v, va("fps: %f", DC->FPS), 0, 0, 0, 0);
		DC->drawText(5, 45, .75, v, va("x: %d  y:%d", DC->cursorx, DC->cursory), 0, 0, 0, 0);
	}
}
static void Window_Paint(windowDef_t* w, const float fadeAmount, const float fadeClamp, const float fadeCycle);
static void Item_Paint(itemDef_t* item);

void Menu_Paint(menuDef_t* menu, const qboolean forcePaint)
{
	if (menu == NULL)
	{
		return;
	}
#endif

	if (!(menu->window.flags & WINDOW_VISIBLE) && !forcePaint)
	{
		return;
	}

#ifndef SP_GAME
	if (menu->window.ownerDrawFlags && DC->ownerDrawVisible && !DC->ownerDrawVisible(menu->window.ownerDrawFlags))
	{
		return;
	}
#endif

	//	if (menu->window.ownerDrawFlags && DC->ownerDrawVisible && !DC->ownerDrawVisible(menu->window.ownerDrawFlags))
	//	{
	//		return;
	//	}

	if (forcePaint)
	{
		menu->window.flags |= WINDOW_FORCED;
	}

	// draw the background if necessary
	if (menu->fullScreen)
	{
#ifdef SP_GAME
		vec4_t color{};
		color[0] = menu->window.backColor[0];
		color[1] = menu->window.backColor[1];
		color[2] = menu->window.backColor[2];
		color[3] = menu->window.backColor[3];

		ui.R_SetColor(color);

		if (menu->window.background == 0) // No background shader given? Make it blank
		{
			menu->window.background = uis.whiteShader;
		}
#endif
		// implies a background shader
		// FIXME: make sure we have a default shader if fullscreen is set with no background
		DC->drawHandlePic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, menu->window.background);
	}
	else if (menu->window.background)
	{
		// this allows a background shader without being full screen
		//UI_DrawHandlePic(menu->window.rect.x, menu->window.rect.y, menu->window.rect.w, menu->window.rect.h, menu->backgroundShader);
	}

	// paint the background and or border
	Window_Paint(&menu->window, menu->fadeAmount, menu->fadeClamp, menu->fadeCycle);

	// Loop through all items for the menu and paint them
#ifdef SP_GAME
	int iSlotsVisible = 0;
	for (i = 0; i < menu->itemCount; i++)
	{
		if (!menu->items[i]->appearanceSlot)
		{
			Item_Paint(menu->items[i], qtrue);
		}
		else // Timed order of appearance
		{
			if (Item_Paint(menu->items[i], qfalse))
			{
				iSlotsVisible++; //It would paint
#else
	for (int i = 0; i < menu->itemCount; i++)
	{
		if (!menu->items[i]->appearanceSlot)
		{
			Item_Paint(menu->items[i]);
		}
		else // Timed order of appearance
		{
			if (menu->appearanceTime < DC->realTime) // Time to show another item
			{
				menu->appearanceTime = DC->realTime + menu->appearanceIncrement;
				menu->appearanceCnt++;
#endif
			}
			if (menu->items[i]->appearanceSlot <= menu->appearanceCnt)
			{
#ifdef SP_GAME
				Item_Paint(menu->items[i], qtrue);
			}
		}
	}
	if (iSlotsVisible && menu->appearanceTime < DC->realTime && menu->appearanceCnt < menu->itemCount)
		// Time to show another item
	{
		menu->appearanceTime = DC->realTime + menu->appearanceIncrement;
		menu->appearanceCnt++;
	}

	if (uis.debugMode)
	{
		vec4_t color{};
#else
				Item_Paint(menu->items[i]);
			}
		}
	}

	if (debugMode)
	{
		vec4_t color = { 0 };
#endif
		color[0] = color[2] = color[3] = 1;
		color[1] = 0;
		DC->drawRect(menu->window.rect.x, menu->window.rect.y, menu->window.rect.w, menu->window.rect.h, 1, color);
	}
}

/*
=================
Item_EnableShowViaCvar
=================
*/
static qboolean Item_EnableShowViaCvar(itemDef_t* item, const int flag)
{
#ifndef SP_GAME
	char* p = NULL;
#endif
	if (item && item->enableCvar && *item->enableCvar && item->cvarTest && *item->cvarTest)
	{
#ifdef SP_GAME
		char script[1024];
		const char* p = nullptr;
		char buff[1024];
		if (item->cvarFlags & CVAR_SUBSTRING)
		{
			const char* val = nullptr;
			p = item->enableCvar;
			COM_BeginParseSession();
			if (!String_Parse(&p, &val))
			{
				//strip the quotes off
				COM_EndParseSession();
				return item->cvarFlags & flag ? qfalse : qtrue;
			}

			COM_EndParseSession();
			Q_strncpyz(buff, val, sizeof buff);
			DC->getCVarString(item->cvarTest, script, sizeof script);
			p = script;
		}
		else
		{
#else
		char script[2048] = { 0 };
		char buff[2048] = { 0 };
#endif
			DC->getCVarString(item->cvarTest, buff, sizeof buff);
#ifdef SP_GAME
			Q_strncpyz(script, item->enableCvar, sizeof script);
			p = script;
		}
		COM_BeginParseSession();
		while (true)
		{
#else
		Q_strncpyz(script, item->enableCvar, 2048);
		p = script;
		while (1)
		{
#endif
			const char* val = NULL;
			// expect value then ; or NULL, NULL ends list
			if (!String_Parse(&p, &val))
			{
#ifdef SP_GAME
				COM_EndParseSession();
#endif
				return item->cvarFlags & flag ? qfalse : qtrue;
			}

			if (val[0] == ';' && val[1] == '\0')
			{
				continue;
			}

			// enable it if any of the values are true
			if (item->cvarFlags & flag)
			{
#ifdef SP_GAME
				if (Q_stricmp(buff, val) == 0)
				{
					COM_EndParseSession();
					return qtrue;
				}
			}
			else
			{
				// disable it if any of the values are true
				if (Q_stricmp(buff, val) == 0)
				{
					COM_EndParseSession();
					return qfalse;
				}
			}
		}
	}
	return qtrue;
}

static bool HasStringLanguageChanged(const itemDef_t* item)
{
	if (!item->text || item->text[0] == '\0')
	{
		return false;
	}

	int modificationCount = 0;
	modificationCount = se_language->modificationCount;

	return item->asset != modificationCount;
}
#else
				if (item->cvarFlags & CVAR_SUBSTRING && strstr(buff, val)
					|| Q_stricmp(buff, val) == 0)
				{
					return qtrue;
				}
			}
			else
			{
				if (item->cvarFlags & CVAR_SUBSTRING && strstr(buff, val)
					|| Q_stricmp(buff, val) == 0)
				{
					return qfalse;
				}
			}
		}
	}
	return qtrue;
}
void ToWindowCoords(float* x, float* y, windowDef_t* window);
#endif

/*
=================
Item_SetTextExtents
=================
*/
static void Item_SetTextExtents(itemDef_t* item, int* width, int* height, const char* text)
{
	const char* textPtr = text ? text : item->text;

	if (textPtr == NULL)
	{
		return;
	}

	*width = item->textRect.w;
	*height = item->textRect.h;

	// keeps us from computing the widths and heights more than once
#ifdef SP_GAME
	if (*width == 0 ||
		item->type == ITEM_TYPE_OWNERDRAW && item->textalignment == ITEM_ALIGN_CENTER ||
		HasStringLanguageChanged(item))
	{
		int originalWidth = DC->textWidth(textPtr, item->textscale, item->font);
#else
	if (*width == 0 || item->type == ITEM_TYPE_OWNERDRAW && item->textalignment == ITEM_ALIGN_CENTER
#ifndef _CGAME
		|| item->text && item->text[0] == '@' && item->asset != se_language.modificationCount	//string package language changed
#endif
		)
	{
		int originalWidth = DC->textWidth(textPtr, item->textscale, item->i_menu_font);
#endif

		if (item->type == ITEM_TYPE_OWNERDRAW && (item->textalignment == ITEM_ALIGN_CENTER || item->textalignment ==
			ITEM_ALIGN_RIGHT))
		{
			originalWidth += DC->ownerDrawWidth(item->window.ownerDraw, item->textscale);
		}
		else if (item->type == ITEM_TYPE_EDITFIELD && item->textalignment == ITEM_ALIGN_CENTER && item->cvar)
		{
#ifdef SP_GAME
			char buff[256];
			DC->getCVarString(item->cvar, buff, 256);
			originalWidth += DC->textWidth(buff, item->textscale, item->font);
		}

		*width = DC->textWidth(textPtr, item->textscale, item->font);
		*height = DC->textHeight(textPtr, item->textscale, item->font);
#else
			char buff[256] = { 0 };
			DC->getCVarString(item->cvar, buff, 256);
			originalWidth += DC->textWidth(buff, item->textscale, item->i_menu_font);
		}

		*width = DC->textWidth(textPtr, item->textscale, item->i_menu_font);
		*height = DC->textHeight(textPtr, item->textscale, item->i_menu_font);
#endif

		item->textRect.w = *width;
		item->textRect.h = *height;
		item->textRect.x = item->textalignx;
		item->textRect.y = item->textaligny;
		if (item->textalignment == ITEM_ALIGN_RIGHT)
		{
			item->textRect.x = item->textalignx - originalWidth;
		}
		else if (item->textalignment == ITEM_ALIGN_CENTER)
		{
#ifdef SP_GAME
			item->textRect.x = item->textalignx - originalWidth / static_cast<float>(2);
#else
			item->textRect.x = item->textalignx - originalWidth / 2.0f;
#endif
		}

		ToWindowCoords(&item->textRect.x, &item->textRect.y, &item->window);
#ifdef SP_GAME
		if (item->text && item->text[0] == '@') //string package
			item->asset = se_language->modificationCount; //mark language
	}
}
#else
#ifndef _CGAME
		if (item->text && item->text[0] == '@')//string package
		{//mark language
			item->asset = se_language.modificationCount;
		}
#endif
	}
}
void Fade(int* flags, float* f, const float clamp, int* nextTime, const int offsetTime, const qboolean bFlags, const float fadeAmount);
void LerpColor(vec4_t a, vec4_t b, vec4_t c, const float t);
#endif

/*
=================
Item_TextColor
=================
*/
static void Item_TextColor(itemDef_t* item, vec4_t* newColor)
{
#ifdef SP_GAME
	constexpr vec4_t greyColor = { .5, .5, .5, 1 };
	const auto parent = static_cast<menuDef_t*>(item->parent);
#else
	vec4_t lowLight = { 0 };
	menuDef_t* parent = item->parent;
#endif

	Fade(&item->window.flags, &item->window.foreColor[3], parent->fadeClamp, &item->window.nextTime, parent->fadeCycle,
		qtrue, parent->fadeAmount);

#ifdef SP_GAME
	if (!(item->type == ITEM_TYPE_TEXT && item->window.flags & WINDOW_AUTOWRAPPED) && item->window.flags &
		WINDOW_HASFOCUS)
	{
		vec4_t lowLight{};
#else
	if (item->window.flags & WINDOW_HASFOCUS)
	{
#endif
		lowLight[0] = 0.8 * parent->focusColor[0];
		lowLight[1] = 0.8 * parent->focusColor[1];
		lowLight[2] = 0.8 * parent->focusColor[2];
		lowLight[3] = 0.8 * parent->focusColor[3];
#ifdef SP_GAME
		LerpColor(parent->focusColor, lowLight, *newColor,
			0.5 + 0.5 * sin(static_cast<float>(DC->realTime / static_cast<float>(PULSE_DIVISOR))));
#else
		LerpColor(parent->focusColor, lowLight, *newColor, 0.5 + 0.5 * sin((float)DC->realTime / PULSE_DIVISOR));
	}
	else if (item->textStyle == ITEM_TEXTSTYLE_BLINK && !(DC->realTime / BLINK_DIVISOR & 1))
	{
		lowLight[0] = 0.8 * item->window.foreColor[0];
		lowLight[1] = 0.8 * item->window.foreColor[1];
		lowLight[2] = 0.8 * item->window.foreColor[2];
		lowLight[3] = 0.8 * item->window.foreColor[3];
		LerpColor(item->window.foreColor, lowLight, *newColor, 0.5 + 0.5 * sin((float)DC->realTime / PULSE_DIVISOR));
#endif
	}
	else
	{
		memcpy(newColor, &item->window.foreColor, sizeof(vec4_t));
		// items can be enabled and disabled based on cvars
	}

	if (item->disabled)
	{
		memcpy(newColor, &parent->disableColor, sizeof(vec4_t));
	}

	// items can be enabled and disabled based on cvars
	if (item->enableCvar && *item->enableCvar && item->cvarTest && *item->cvarTest)
	{
		if (item->cvarFlags & (CVAR_ENABLE | CVAR_DISABLE) && !Item_EnableShowViaCvar(item, CVAR_ENABLE))
		{
			memcpy(newColor, &parent->disableColor, sizeof(vec4_t));
		}
	}

#ifdef SP_GAME
	if (item->window.flags & WINDOW_INACTIVE)
	{
		memcpy(newColor, &greyColor, sizeof(vec4_t));
	}
#endif
}

/*
=================
Item_Text_Wrapped_Paint
=================
*/
static void Item_Text_Wrapped_Paint(itemDef_t* item)
{
#ifdef SP_GAME
	const char* textPtr = nullptr;
	char buff[1024];
	int width = 0, height = 0;
	vec4_t color;

	// now paint the text and/or any optional images
	// default to left

	char text[1024]; // outside the if: textPtr may point into it below
#else
	char text[1024] = { 0 };
	const char* textPtr = NULL;
	char buff[1024] = { 0 };
	int width = 0, height = 0;
	vec4_t color = { 0 };
#endif

	// now paint the text and/or any optional images
	// default to left

	if (item->text == NULL)
	{
		if (item->cvar == NULL)
		{
			return;
		}
		DC->getCVarString(item->cvar, text, sizeof text);
		textPtr = text;
	}
	else
	{
		textPtr = item->text;
	}
	if (*textPtr == '@') // string reference
	{
#ifdef SP_GAME
		textPtr = SE_GetString(&textPtr[1]);
#else
		trap->SE_GetStringTextString(&textPtr[1], text, sizeof text);
		textPtr = text;
#endif
	}

	if (*textPtr == '\0')
	{
		return;
	}

	Item_TextColor(item, &color);
	Item_SetTextExtents(item, &width, &height, textPtr);

	const float x = item->textRect.x;
	float y = item->textRect.y;
	const char* start = textPtr;
	const char* p = strchr(textPtr, '\r');
	while (p && *p)
	{
		strncpy(buff, start, p - start + 1);
		buff[p - start] = '\0';
#ifdef SP_GAME
		DC->drawText(x, y, item->textscale, color, buff, 0, item->textStyle, item->font);
		y += height + 5;
		start += p - start + 1;
		p = strchr(p + 1, '\r');
	}
	DC->drawText(x, y, item->textscale, color, start, 0, item->textStyle, item->font);
}
#else
		DC->drawText(x, y, item->textscale, color, buff, 0, 0, item->textStyle, item->i_menu_font);
		y += height + 2;
		start += p - start + 1;
		p = strchr(p + 1, '\r');
	}
	DC->drawText(x, y, item->textscale, color, start, 0, 0, item->textStyle, item->i_menu_font);
}
void Item_Text_AutoWrapped_Paint(itemDef_t* item);
#endif

/*
=================
Menu_Paint
=================
*/
static void Item_Text_Paint(itemDef_t* item)
{
#ifndef SP_GAME
	char text[1024] = { 0 };
#endif
	const char* textPtr = NULL;
	int height = 0, width = 0;
#ifdef SP_GAME
	vec4_t color;
#else
	vec4_t color = { 0 };
#endif

	if (item->window.flags & WINDOW_WRAPPED)
	{
		Item_Text_Wrapped_Paint(item);
		return;
	}

	if (item->window.flags & WINDOW_AUTOWRAPPED)
	{
		Item_Text_AutoWrapped_Paint(item);
		return;
	}

#ifdef SP_GAME
	char text[1024]; // outside the if: textPtr may point into it below
#endif
	if (item->text == NULL)
	{
		if (item->cvar == NULL)
		{
			return;
		}
		DC->getCVarString(item->cvar, text, sizeof text);
		textPtr = text;
	}
	else
	{
		textPtr = item->text;
	}
	if (*textPtr == '@') // string reference
	{
#ifdef SP_GAME
		textPtr = SE_GetString(&textPtr[1]);
#else
		trap->SE_GetStringTextString(&textPtr[1], text, sizeof text);
		textPtr = text;
#endif
	}

	// this needs to go here as it sets extents for cvar types as well
	Item_SetTextExtents(item, &width, &height, textPtr);

	if (*textPtr == '\0')
	{
		return;
	}

	Item_TextColor(item, &color);

#ifdef SP_GAME
	DC->drawText(item->textRect.x, item->textRect.y, item->textscale, color, textPtr, 0, item->textStyle, item->font);
#else
	DC->drawText(item->textRect.x, item->textRect.y, item->textscale, color, textPtr, 0, 0, item->textStyle,
		item->i_menu_font);
#endif

	if (item->text2) // Is there a second line of text?
	{
		textPtr = item->text2;
		if (*textPtr == '@') // string reference
		{
#ifdef SP_GAME
			textPtr = SE_GetString(&textPtr[1]);
		}

		Item_TextColor(item, &color);
		DC->drawText(item->textRect.x + item->text2alignx, item->textRect.y + item->text2aligny, item->textscale, color,
			textPtr, 0, item->textStyle, item->font);
#else
			trap->SE_GetStringTextString(&textPtr[1], text, sizeof text);
			textPtr = text;
		}
		Item_TextColor(item, &color);
		DC->drawText(item->textRect.x + item->text2alignx, item->textRect.y + item->text2aligny, item->textscale, color,
			textPtr, 0, 0, item->textStyle, item->i_menu_font);
#endif
	}
}

/*
=================
Item_UpdatePosition
=================
*/
void Item_UpdatePosition(itemDef_t* item)
{
#ifdef SP_GAME
	if (item == nullptr || item->parent == nullptr)
	{
		return;
	}
#else
	if (item == NULL || item->parent == NULL)
		return;
#endif

	const menuDef_t* menu = (menuDef_t*)(item->parent);

	float x = menu->window.rect.x;
	float y = menu->window.rect.y;

	if (menu->window.border != 0)
	{
		x += menu->window.borderSize;
		y += menu->window.borderSize;
	}

	Item_SetScreenCoords(item, x, y);
}

/*
=================
Item_TextField_Paint
=================
*/
static void Item_TextField_Paint(itemDef_t* item)
{
#ifdef SP_GAME
	char buff[1024]{};
	vec4_t newColor;
	const auto parent = static_cast<menuDef_t*>(item->parent);
	const editFieldDef_t* editPtr = static_cast<editFieldDef_t*>(item->typeData);
#else
	char buff[1024] = { 0 };
	vec4_t newColor = { 0 };
	const editFieldDef_t* editPtr = item->typeData.edit;
#endif

	Item_Text_Paint(item);

	buff[0] = '\0';

	if (item->cvar)
	{
		DC->getCVarString(item->cvar, buff, sizeof buff);
#ifdef SP_GAME
	}

	if (item->window.flags & WINDOW_HASFOCUS)
	{
		vec4_t lowLight{};
#else
		if (buff[0] == '@') // string reference
		{
			trap->SE_GetStringTextString(&buff[1], buff, sizeof buff);
		}
	}

	menuDef_t* parent = (menuDef_t*)item->parent;

	if (item->window.flags & WINDOW_HASFOCUS)
	{
		vec4_t lowLight = { 0 };
#endif
		lowLight[0] = 0.8 * parent->focusColor[0];
		lowLight[1] = 0.8 * parent->focusColor[1];
		lowLight[2] = 0.8 * parent->focusColor[2];
		lowLight[3] = 0.8 * parent->focusColor[3];
#ifdef SP_GAME
		LerpColor(parent->focusColor, lowLight, newColor,
			0.5 + 0.5 * sin(static_cast<float>(DC->realTime / static_cast<float>(PULSE_DIVISOR))));
#else
		LerpColor(parent->focusColor, lowLight, newColor, 0.5 + 0.5 * sin((float)DC->realTime / PULSE_DIVISOR));
#endif
	}
	else
	{
		memcpy(&newColor, &item->window.foreColor, sizeof(vec4_t));
	}

#ifdef SP_GAME
	constexpr int offset = 8;
#else
	const int offset = item->text && *item->text ? 8 : 0;
#endif

	if (item->window.flags & WINDOW_HASFOCUS && g_editingField)
	{
		const char cursor = DC->getOverstrikeMode() ? '_' : '|';
#ifdef SP_GAME
		DC->drawTextWithCursor(item->textRect.x + item->textRect.w + offset, item->textRect.y, item->textscale,
			newColor, buff + editPtr->paintOffset, item->cursorPos - editPtr->paintOffset, cursor, item->window.rect.w, item->textStyle, item->font);
	}
	else
	{
		DC->drawText(item->textRect.x + item->textRect.w + offset, item->textRect.y, item->textscale, newColor,
			buff + editPtr->paintOffset, item->window.rect.w, item->textStyle,
			item->font);
	}
}
#else
		DC->drawTextWithCursor(item->textRect.x + item->textRect.w + offset, item->textRect.y, item->textscale,
			newColor, buff + editPtr->paintOffset, item->cursorPos - editPtr->paintOffset, cursor,
			item->window.rect.w, item->textStyle, item->i_menu_font);
	}
	else
	{
		DC->drawText(item->textRect.x + item->textRect.w + offset, item->textRect.y, item->textscale, newColor,
			buff + editPtr->paintOffset, 0, item->window.rect.w, item->textStyle, item->i_menu_font);
	}
}
int Item_TextScroll_ThumbDrawPosition(itemDef_t* item);
#endif

static void Item_TextScroll_Paint(itemDef_t* item)
{
#ifdef SP_GAME
	float x = 0.0f, y = 0.0f;
	const auto scrollPtr = static_cast<textScrollDef_t*>(item->typeData);

	float size = item->window.rect.h - 2;

	// Re-arranged this function. Previous version had a plethora of bugs.
	// Still a little iffy - BTO (VV)
	if (item->cvar)
	{
		char cvartext[1024];
		DC->getCVarString(item->cvar, cvartext, sizeof cvartext);
		// Pooled copy: item->text outlives this block (BuildLines below, later paints).
		item->text = const_cast<char*>(String_Alloc(cvartext));
	}

	Item_TextScroll_BuildLines(item);
	const float count = scrollPtr->iLineCount;

	// Draw scroll bar if text goes beyond bottom
	if (scrollPtr->iLineCount * scrollPtr->lineHeight > size)
	{
		// draw scrollbar to right side of the window
		x = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE - 1;
		y = item->window.rect.y + 1;
#else
	textScrollDef_t* scrollPtr = item->typeData.textscroll;

	const float count = scrollPtr->iLineCount;

	// draw scrollbar to right side of the window
	float x = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE - 1;
	float y = item->window.rect.y + 1;
	float size = item->window.rect.h - 2;
	const menuDef_t* menu = item->parent;

	// SP's datapad: no scroll bar when the text fits, as in SP (2026-12-22)
	if (!(menu && menu->window.name && !Q_stricmpn(menu->window.name, "datapad", 7)) || count * scrollPtr->lineHeight > size)
	{
#endif
		DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowUp);
		y += SCROLLBAR_SIZE - 1;

		scrollPtr->endPos = scrollPtr->startPos;
		size = item->window.rect.h - SCROLLBAR_SIZE * 2;
		DC->drawHandlePic(x, y, SCROLLBAR_SIZE, size + 1, DC->Assets.scrollBar);
		y += size - 1;
		DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowDown);

		// thumb
		float thumb = Item_TextScroll_ThumbDrawPosition(item);
		if (thumb > y - SCROLLBAR_SIZE - 1)
		{
			thumb = y - SCROLLBAR_SIZE - 1;
		}
		DC->drawHandlePic(x, thumb, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarThumb);
	}

#ifndef SP_GAME
	if (item->cvar)
	{
		char cvartext[1024] = { 0 };
		DC->getCVarString(item->cvar, cvartext, sizeof cvartext);
		// Pooled copy: item->text is kept after this block returns.
		item->text = (char*)String_Alloc(cvartext);
		Item_TextScroll_BuildLines(item);
	}
#endif

	// adjust size for item painting
	size = item->window.rect.h - 2;
	x = item->window.rect.x + item->textalignx + 1;
	y = item->window.rect.y + item->textaligny + 1;

	for (int i = scrollPtr->startPos; i < count; i++)
	{
		const char* text = scrollPtr->pLines[i];
		if (!text)
		{
			continue;
		}

#ifdef SP_GAME
		DC->drawText(x + 4, y, item->textscale, item->window.foreColor, text, 0, item->textStyle, item->font);
#else
		DC->drawText(x + 4, y, item->textscale, item->window.foreColor, text, 0, 0, item->textStyle, item->i_menu_font);
#endif

		size -= scrollPtr->lineHeight;
		if (size < scrollPtr->lineHeight)
		{
			scrollPtr->drawPadding = scrollPtr->lineHeight - size;
			break;
		}

		scrollPtr->endPos++;
		y += scrollPtr->lineHeight;
	}
}

#ifdef SP_GAME
/*
=================
Item_ListBox_Paint
=================
*/

/*
===========================
Item_ListBox_Paint
- Paints listbox items (images or text) with scrollbar.
- Fixed MSVC C6011 by guarding against NULL 'text' from feederItemText.
===========================
*/
static void Item_ListBox_Paint(itemDef_t* item)
{
	float x = 0.0f, y = 0.0f, size = 0.0f;
	int i = 0, thumb = 0;
	qhandle_t image = 0;
	qhandle_t optionalImage = 0;
	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);

	const int count = DC->feederCount(item->special);

	if (listPtr->startPos > (count ? count - 1 : count))
	{
		listPtr->startPos = 0;
	}

	if (item->cursorPos > (count ? count - 1 : count))
	{
		item->cursorPos = 0;
	}

	if (item->window.flags & WINDOW_HORIZONTAL)
	{
		if (!listPtr->scrollhidden)
		{
			if (Item_ListBox_MaxScroll(item) > 0)
			{
				x = item->window.rect.x + 1.0f;
				y = item->window.rect.y + item->window.rect.h - SCROLLBAR_SIZE - 1.0f;
				DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowLeft);
				x += SCROLLBAR_SIZE - 1.0f;
				size = item->window.rect.w - SCROLLBAR_SIZE * 2.0f;
				DC->drawHandlePic(x, y, size + 1.0f, SCROLLBAR_SIZE, DC->Assets.scrollBar);
				x += size - 1.0f;
				DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowRight);

				thumb = Item_ListBox_ThumbDrawPosition(item);
				if (thumb > x - SCROLLBAR_SIZE - 1.0f)
				{
					thumb = static_cast<int>(x - SCROLLBAR_SIZE - 1.0f);
				}
				DC->drawHandlePic(static_cast<float>(thumb), y, SCROLLBAR_SIZE, SCROLLBAR_SIZE,
					DC->Assets.scrollBarThumb);
			}
			else if (listPtr->startPos > 0)
			{
				listPtr->startPos = 0;
			}
		}

		listPtr->endPos = listPtr->startPos;
		size = item->window.rect.w - 2.0f;

		if (listPtr->elementStyle == LISTBOX_IMAGE)
		{
			x = item->window.rect.x + 1.0f;
			y = item->window.rect.y + 1.0f;

			for (i = listPtr->startPos; i < count; i++)
			{
				image = DC->feederItemImage(item->special, i);
				if (image)
				{
					if (item->window.flags & WINDOW_PLAYERCOLOR)
					{
						vec4_t color{};
						color[0] = ui_char_color_red.integer / 255.0f;
						color[1] = ui_char_color_green.integer / 255.0f;
						color[2] = ui_char_color_blue.integer / 255.0f;
						color[3] = 1.0f;
						ui.R_SetColor(color);
					}

					DC->drawHandlePic(x + 1.0f, y + 1.0f,
						listPtr->elementWidth - 2.0f,
						listPtr->elementHeight - 2.0f,
						image);
				}

				if (i == item->cursorPos)
				{
					DC->drawRect(x, y,
						listPtr->elementWidth - 1.0f,
						listPtr->elementHeight - 1.0f,
						item->window.borderSize,
						item->window.borderColor);
				}

				size -= listPtr->elementWidth;
				if (size < listPtr->elementWidth)
				{
					listPtr->drawPadding = size;
					break;
				}

				x += listPtr->elementWidth;
				listPtr->endPos++;
			}
		}
	}
	else
	{
		if (!listPtr->scrollhidden)
		{
			x = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE - 1.0f;
			y = item->window.rect.y + 1.0f;

			DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowUp);
			y += SCROLLBAR_SIZE - 1.0f;

			listPtr->endPos = listPtr->startPos;
			size = item->window.rect.h - SCROLLBAR_SIZE * 2.0f;

			DC->drawHandlePic(x, y, SCROLLBAR_SIZE, size + 1.0f, DC->Assets.scrollBar);
			y += size - 1.0f;

			DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowDown);

			thumb = Item_ListBox_ThumbDrawPosition(item);
			if (thumb > y - SCROLLBAR_SIZE - 1.0f)
			{
				thumb = static_cast<int>(y - SCROLLBAR_SIZE - 1.0f);
			}

			DC->drawHandlePic(x, static_cast<float>(thumb), SCROLLBAR_SIZE, SCROLLBAR_SIZE,
				DC->Assets.scrollBarThumb);
		}

		size = item->window.rect.h - 2.0f;

		if (listPtr->elementStyle == LISTBOX_IMAGE)
		{
			x = item->window.rect.x + 1.0f;
			y = item->window.rect.y + 1.0f;

			for (i = listPtr->startPos; i < count; i++)
			{
				image = DC->feederItemImage(item->special, i);
				if (image)
				{
					DC->drawHandlePic(x + 1.0f, y + 1.0f,
						listPtr->elementWidth - 2.0f,
						listPtr->elementHeight - 2.0f,
						image);
				}

				if (i == item->cursorPos)
				{
					DC->drawRect(x, y,
						listPtr->elementWidth - 1.0f,
						listPtr->elementHeight - 1.0f,
						item->window.borderSize,
						item->window.borderColor);
				}

				listPtr->endPos++;
				size -= listPtr->elementHeight;
				if (size < listPtr->elementHeight)
				{
					listPtr->drawPadding = listPtr->elementHeight - size;
					break;
				}

				y += listPtr->elementHeight;
			}
		}
		else
		{
			x = item->window.rect.x + 1.0f;
			y = item->window.rect.y + 1.0f - listPtr->elementHeight;
			i = listPtr->startPos;

			for (; i < count; i++)
			{
				const char* text = nullptr;

				if (listPtr->numColumns > 0)
				{
					for (int j = 0; j < listPtr->numColumns; j++)
					{
						text = DC->feederItemText(item->special, i, j, &optionalImage);

						if (text && text[0] == '@')
						{
							text = SE_GetString(&text[1]);
						}

						if (optionalImage >= 0)
						{
							DC->drawHandlePic(x + 4.0f + listPtr->columnInfo[j].pos,
								y - 1.0f + listPtr->elementHeight / 2.0f,
								listPtr->columnInfo[j].width,
								listPtr->columnInfo[j].width,
								optionalImage);
						}
						else if (text)
						{
							vec4_t* color = nullptr;
							const auto parent = static_cast<menuDef_t*>(item->parent);

							if (i == item->cursorPos)
							{
								color = &parent->focusColor;
							}
							else
							{
								color = &item->window.foreColor;
							}

							constexpr int textyOffset = 0;

							DC->drawText(x + 4.0f + listPtr->columnInfo[j].pos,
								y + listPtr->elementHeight + textyOffset,
								item->textscale,
								*color,
								text,
								listPtr->columnInfo[j].maxChars,
								item->textStyle,
								item->font);
						}
					}
				}
				else
				{
					text = DC->feederItemText(item->special, i, 0, &optionalImage);

					if (optionalImage >= 0)
					{
						/* optional image branch intentionally left empty */
					}
					else if (text)
					{
						DC->drawText(x + 4.0f,
							y + listPtr->elementHeight,
							item->textscale,
							item->window.foreColor,
							text,
							0,
							item->textStyle,
							item->font);
					}
				}

				if (i == item->cursorPos)
				{
					DC->fillRect(x + 2.0f,
						y + listPtr->elementHeight + 2.0f,
						item->window.rect.w - SCROLLBAR_SIZE - 4.0f,
						listPtr->elementHeight + 2.0f,
						item->window.outlineColor);
				}

				size -= listPtr->elementHeight;
				if (size < listPtr->elementHeight)
				{
					listPtr->drawPadding = listPtr->elementHeight - size;
					break;
				}

				listPtr->endPos++;
				y += listPtr->elementHeight;
			}
		}
	}
}

/*
=================
BindingIDFromName
=================
*/
int BindingIDFromName(const char* name)
{
	// iterate each command, set its default binding
	for (size_t i = 0; i < g_bindCount; i++)
	{
		if (!Q_stricmp(name, g_bindCommands[i]))
			return i;
	}
	return -1;
}

char g_nameBind[96];

/*
=================
BindingFromName
=================
*/
static void BindingFromName(const char* cvar)
{
	// iterate each command, set its default binding
	for (size_t i = 0; i < g_bindCount; i++)
	{
		if (!Q_stricmp(cvar, g_bindCommands[i]))
		{
			const int b2 = g_bindKeys[i][1];
			const int b1 = g_bindKeys[i][0];
			if (b1 == -1)
				break;

			if (b2 != -1)
			{
				char sOR[32];
				char keyname[2][32]{};

				DC->keynumToStringBuf(b1, keyname[0], sizeof keyname[0]);
				// do NOT do this or it corrupts asian text!!!					Q_strupr(keyname[0]);
				DC->keynumToStringBuf(b2, keyname[1], sizeof keyname[1]);
				// do NOT do this or it corrupts asian text!!!					Q_strupr(keyname[1]);
				Q_strncpyz(sOR, SE_GetString("MENUS_KEYBIND_OR"), sizeof sOR);

				Com_sprintf(g_nameBind, sizeof g_nameBind, "%s %s %s", keyname[0], sOR, keyname[1]);
			}
			else
			{
				DC->keynumToStringBuf(b1, g_nameBind, sizeof g_nameBind);
				// do NOT do this or it corrupts asian text!!!					Q_strupr(g_nameBind);
			}
			return;
		}
	}
	Q_strncpyz(g_nameBind, "???", sizeof g_nameBind);
}

/*
=================
Item_Bind_Paint
=================
*/
static void Item_Bind_Paint(itemDef_t* item)
{
	vec4_t newColor;
	int maxChars = 0;

	const auto parent = static_cast<menuDef_t*>(item->parent);
	const editFieldDef_t* editPtr = static_cast<editFieldDef_t*>(item->typeData);

	if (editPtr)
	{
		maxChars = editPtr->maxPaintChars;
	}

	const float value = item->cvar ? DC->getCVarValue(item->cvar) : 0;

	if (item->window.flags & WINDOW_HASFOCUS)
	{
		vec4_t lowLight{};
		if (g_bindItem == item)
		{
			lowLight[0] = 0.8f * 1.0f;
			lowLight[1] = 0.8f * 0.0f;
			lowLight[2] = 0.8f * 0.0f;
			lowLight[3] = 0.8f * 1.0f;
		}
		else
		{
			lowLight[0] = 0.8f * parent->focusColor[0];
			lowLight[1] = 0.8f * parent->focusColor[1];
			lowLight[2] = 0.8f * parent->focusColor[2];
			lowLight[3] = 0.8f * parent->focusColor[3];
		}
		LerpColor(parent->focusColor, lowLight, newColor,
			0.5 + 0.5 * sin(static_cast<float>(DC->realTime / static_cast<float>(PULSE_DIVISOR))));
	}
	else
	{
		Item_TextColor(item, &newColor);
	}

	if (item->text)
	{
		Item_Text_Paint(item);
		BindingFromName(item->cvar);

		// If the text runs past the limit bring the scale down until it fits.
		float textScale = item->textscale;
		float textWidth = DC->textWidth(g_nameBind, textScale, uiInfo.uiDC.Assets.qhMediumFont);

		const int startingXPos = item->textRect.x + item->textRect.w + 8;

		while (startingXPos + textWidth >= SCREEN_WIDTH)
		{
			textScale -= .05f;
			textWidth = DC->textWidth(g_nameBind, textScale, uiInfo.uiDC.Assets.qhMediumFont);
		}

		// Try to adjust it's y placement if the scale has changed.
		int yAdj = 0;
		if (textScale != item->textscale)
		{
			const int textHeight = DC->textHeight(g_nameBind, item->textscale, uiInfo.uiDC.Assets.qhMediumFont);
			yAdj = textHeight - DC->textHeight(g_nameBind, textScale, uiInfo.uiDC.Assets.qhMediumFont);
		}

		DC->drawText(startingXPos, item->textRect.y + yAdj, textScale, newColor, g_nameBind,
			maxChars/*item->textRect.w*/, item->textStyle, item->font);
	}
	else
	{
		DC->drawText(item->textRect.x, item->textRect.y, item->textscale, newColor, value != 0 ? "FIXME 1" : "FIXME 0",
			maxChars/*item->textRect.w*/, item->textStyle, item->font);
	}
}
#endif

// scale the model should we need to
static void UI_ScaleModelAxis(refEntity_t* ent)

{
	// scale the model should we need to
	if (ent->modelScale[0] && ent->modelScale[0] != 1.0f)
	{
		VectorScale(ent->axis[0], ent->modelScale[0], ent->axis[0]);
		ent->nonNormalizedAxes = qtrue;
	}
	if (ent->modelScale[1] && ent->modelScale[1] != 1.0f)
	{
		VectorScale(ent->axis[1], ent->modelScale[1], ent->axis[1]);
		ent->nonNormalizedAxes = qtrue;
	}
	if (ent->modelScale[2] && ent->modelScale[2] != 1.0f)
	{
		VectorScale(ent->axis[2], ent->modelScale[2], ent->axis[2]);
		ent->nonNormalizedAxes = qtrue;
	}
}

#ifdef SP_GAME
/*
=================
Item_Model_Paint
=================
*/

extern int s_entityWavVol[MAX_GENTITIES]; //from snd_dma.cpp
static void UI_TalkingHead(itemDef_t* item)
{
	//	static int facial_blink = DC->realTime + Q_flrand(4000.0, 8000.0);
	static int facial_timer = DC->realTime + Q_flrand(10000.0, 30000.0);
	//	static animNumber_t facial_anim = FACE_ALERT;
	int anim = -1;

	//are we blinking?
	/*	if (facial_blink < 0)
		{	// yes, check if we are we done blinking ?
			if (-(facial_blink) < DC->realTime)
			{	// yes, so reset blink timer
				facial_blink = DC->realTime + Q_flrand(4000.0, 8000.0);
				CG_G2SetHeadBlink( cent, qfalse );	//stop the blink
			}
		}
		else // no we aren't blinking
		{
			if (facial_blink < DC->realTime)// but should we start ?
			{
				CG_G2SetHeadBlink( cent, qtrue );
				if (facial_blink == 1)
				{//requested to stay shut by SET_FACEEYESCLOSED
					facial_blink = -(DC->realTime + 99999999.0f);// set blink timer
				}
				else
				{
					facial_blink = -(DC->realTime + 300.0f);// set blink timer
				}
			}
		}
	*/

	if (s_entityWavVol[0] > 0) // if we aren't talking, then it will be 0, -1 for talking but paused
	{
		anim = FACE_TALK1 + s_entityWavVol[0] - 1;
		if (anim > FACE_TALK4)
		{
			anim = FACE_TALK4;
		}
		// reset timers so we don't start right away after talking
		facial_timer = DC->realTime + Q_flrand(2000.0, 7000.0);
	}
	else if (s_entityWavVol[0] == -1)
	{
		// talking, but silent
		anim = FACE_TALK0;
		// reset timers so we don't start right away after talking
		facial_timer = DC->realTime + Q_flrand(2000.0, 7000.0);
	}
	/*	else if (s_entityWavVol[0] == 0)	//don't anim if in a slient part of speech
		{//not talking
			if (facial_timer < 0)	// are animating ?
			{	//yes
				if (-(facial_timer) < DC->realTime)// are we done animating ?
				{	// yes, reset timer
					facial_timer = DC->realTime + Q_flrand(10000.0, 30000.0);
				}
				else
				{	// not yet, so choose anim
					anim = facial_anim;
				}
			}
			else // no we aren't animating
			{	// but should we start ?
				if (facial_timer < DC->realTime)
				{//yes
					facial_anim = FACE_ALERT + Q_irand(0,2);	//alert, smile, frown
					// set aux timer
					facial_timer = -(DC->realTime + 2000.0);
					anim = facial_anim;
				}
			}
		}//talking
	*/
	if (facial_timer < DC->realTime)
	{
		//restart the base anim
		//		modelDef_t *modelPtr = (modelDef_t*)item->typeData;
		//ItemParse_model_g2anim_go( item, "BOTH_STAND5IDLE1" );
		//		facial_timer = DC->realTime + Q_flrand(2000.0, 7000.0) + DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", modelPtr->g2anim, qtrue);
	}
	if (anim != -1)
	{
		DC->g2hilev_SetAnim(&item->ghoul2[0], "face", anim, qfalse);
	}
}

/*
=================
Item_Model_Paint
=================
*/
extern void UI_SaberDrawBlades(itemDef_t* item, vec3_t origin, float curYaw);
extern saber_colors_t TranslateSaberColor(const char* name);

static void UI_RGBForSaber(byte* rgba, int whichSaber)
{
	char bladeColorString[MAX_QPATH];

	if (whichSaber == 0)
	{
		DC->getCVarString("ui_saber_color", bladeColorString, sizeof(bladeColorString));
	}
	else
	{
		DC->getCVarString("ui_saber2_color", bladeColorString, sizeof(bladeColorString));
	}

	saber_colors_t bladeColor = TranslateSaberColor(bladeColorString);

	switch (bladeColor)
	{
	case SABER_RED:
		rgba[0] = 255;
		rgba[1] = 51;
		rgba[2] = 51;
		rgba[3] = 255;
		break;
	case SABER_ORANGE:
		rgba[0] = 255;
		rgba[1] = 128;
		rgba[2] = 25;
		rgba[3] = 255;
		break;
	case SABER_YELLOW:
		rgba[0] = 255;
		rgba[1] = 255;
		rgba[2] = 51;
		rgba[3] = 255;
		break;
	case SABER_GREEN:
		rgba[0] = 51;
		rgba[1] = 255;
		rgba[2] = 51;
		rgba[3] = 255;
		break;
	case SABER_BLUE:
		rgba[0] = 51;
		rgba[2] = 102;
		rgba[3] = 255;
		rgba[3] = 255;
		break;
	case SABER_PURPLE:
		rgba[0] = 230;
		rgba[1] = 51;
		rgba[2] = 255;
		rgba[3] = 255;
		break;
	default://SABER_RGB
		if (whichSaber == 1)
		{
			rgba[0] = ui_rgb_saber2_red.integer;
			rgba[1] = ui_rgb_saber2_green.integer;
			rgba[2] = ui_rgb_saber2_blue.integer;
			rgba[3] = 255;
		}
		else
		{
			rgba[0] = ui_rgb_saber_red.integer;
			rgba[1] = ui_rgb_saber_green.integer;
			rgba[2] = ui_rgb_saber_blue.integer;
			rgba[3] = 255;
		}
		break;
	}
}
#else
extern void UI_SaberAttachToChar(itemDef_t* item);
#endif

static void Item_Model_Paint(itemDef_t* item)
{
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
#ifdef SP_GAME
	refdef_t refdef;
	refEntity_t ent;
	vec3_t mins, maxs, origin{};
	vec3_t angles;
	const modelDef_t* modelPtr = static_cast<modelDef_t*>(item->typeData);

	if (modelPtr == nullptr)
	{
		return;
	}

	// Fuck all the logic
#ifdef JK2_MODE
	// setup the refdef
	memset(&refdef, 0, sizeof(refdef));

	refdef.rdflags = RDF_NOWORLDMODEL;
	AxisClear(refdef.viewaxis);
	x = item->window.rect.x + 1;
	y = item->window.rect.y + 1;
	w = item->window.rect.w - 2;
	h = item->window.rect.h - 2;

	refdef.x = x * DC->xscale;
	refdef.y = y * DC->yscale;
	refdef.width = w * DC->xscale;
	refdef.height = h * DC->yscale;

	DC->modelBounds(item->asset, mins, maxs);

	origin[2] = -0.5 * (mins[2] + maxs[2]);
	origin[1] = 0.5 * (mins[1] + maxs[1]);

	// calculate distance so the model nearly fills the box
	if (qtrue)
	{
		float len = 0.5 * (maxs[2] - mins[2]);
		origin[0] = len / 0.268;
	}
	else
	{
		origin[0] = item->textscale;
	}

	refdef.fov_x = 45;
	refdef.fov_y = 45;

	DC->clearScene();

	refdef.time = DC->realTime;

	// add the model

	memset(&ent, 0, sizeof(ent));

	VectorSet(angles, 0, (float)(refdef.time / 20.0f), 0);

	AnglesToAxis(angles, ent.axis);

	ent.hModel = item->asset;
	VectorCopy(origin, ent.origin);
	VectorCopy(ent.origin, ent.oldorigin);

	// Set up lighting
	VectorCopy(refdef.vieworg, ent.lightingOrigin);
	ent.renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW;

	DC->addRefEntityToScene(&ent);
	DC->renderScene(&refdef);
#else
	// a moves datapad anim is playing
	if (uiInfo.moveAnimTime && uiInfo.moveAnimTime < uiInfo.uiDC.realTime)
	{
		const modelDef_t* model_ptr = static_cast<modelDef_t*>(item->typeData);
		if (model_ptr)
		{
			//HACKHACKHACK: check for any multi-part anim sequences, and play the next anim, if needbe
			switch (model_ptr->g2anim)
			{
			case BOTH_FORCEWALLREBOUND_FORWARD:
			case BOTH_FORCEJUMP1:
			case BOTH_FORCEJUMP2:
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCEINAIR1].name);
				uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", model_ptr->g2anim, qtrue);
				if (!uiInfo.moveAnimTime)
				{
					uiInfo.moveAnimTime = 500;
				}
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_FORCEINAIR1:
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCELAND1].name);
				uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", model_ptr->g2anim, qtrue);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_FORCEWALLRUNFLIP_START:
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCEWALLRUNFLIP_END].name);
				uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", model_ptr->g2anim, qtrue);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_FORCELONGLEAP_START:
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCELONGLEAP_LAND].name);
				uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", model_ptr->g2anim, qtrue);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_KNOCKDOWN3: //on front - into force getup
				DC->startLocalSound(uiInfo.uiDC.Assets.datapadmoveJumpSound, CHAN_LOCAL);
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCE_GETUP_F1].name);
				uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", model_ptr->g2anim, qtrue);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_KNOCKDOWN2: //on back - kick forward getup
				DC->startLocalSound(uiInfo.uiDC.Assets.datapadmoveJumpSound, CHAN_LOCAL);
				ItemParse_model_g2anim_go(item, animTable[BOTH_GETUP_BROLL_F].name);
				uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", model_ptr->g2anim, qtrue);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_KNOCKDOWN1: //on back - roll-away
				DC->startLocalSound(uiInfo.uiDC.Assets.datapadmoveRollSound, CHAN_LOCAL);
				ItemParse_model_g2anim_go(item, animTable[BOTH_GETUP_BROLL_R].name);
				uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", model_ptr->g2anim, qtrue);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			default:
				ItemParse_model_g2anim_go(item, uiInfo.movesBaseAnim);
				DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", model_ptr->g2anim, qtrue);
				uiInfo.moveAnimTime = 0;
				break;
			}
		}
	}

	// setup the refdef
	memset(&refdef, 0, sizeof refdef);
	refdef.rdflags = RDF_NOWORLDMODEL;
	AxisClear(refdef.viewaxis);
	x = item->window.rect.x + 1;
	y = item->window.rect.y + 1;
	w = item->window.rect.w - 2;
	h = item->window.rect.h - 2;

	refdef.x = x * DC->xscale;
	refdef.y = y * DC->yscale;
	refdef.width = w * DC->xscale;
	refdef.height = h * DC->yscale;

	if (item->flags & ITF_G2VALID)
	{
		//ghoul2 models don't have bounds, so we have to parse them.
		VectorCopy(modelPtr->g2mins, mins);
		VectorCopy(modelPtr->g2maxs, maxs);

		if (!mins[0] && !mins[1] && !mins[2] &&
			!maxs[0] && !maxs[1] && !maxs[2])
		{
			//we'll use defaults then I suppose.
			VectorSet(mins, -16, -16, -24);
			VectorSet(maxs, 16, 16, 32);
		}
	}
	else
	{
		DC->modelBounds(item->asset, mins, maxs);
	}

	origin[2] = -0.5 * (mins[2] + maxs[2]);
	origin[1] = 0.5 * (mins[1] + maxs[1]);

	refdef.fov_x = modelPtr->fov_x ? modelPtr->fov_x : static_cast<int>(static_cast<float>(refdef.width) / 640.0f * 90.0f);
	refdef.fov_y = modelPtr->fov_y ? modelPtr->fov_y : atan2(refdef.height, refdef.width / tan(refdef.fov_x / 360 * M_PI)) * (360 / M_PI);

	// calculate distance so the model nearly fills the box
	float len = 0.5 * (maxs[2] - mins[2]);
	origin[0] = len / 0.268;

	DC->clearScene();

	refdef.time = DC->realTime;

	// add the model

	memset(&ent, 0, sizeof ent);

	// use item storage to track
	float curYaw = modelPtr->angle;
	if (item->cvar)
	{
		curYaw = DC->getCVarValue(item->cvar);
	}
	if (modelPtr->rotationSpeed)
	{
		curYaw += static_cast<float>(refdef.time) / modelPtr->rotationSpeed;
	}
	if (item->flags & ITF_ISANYSABER && !(item->flags & ITF_ISCHARACTER))
	{
		//hack to put saber on it's side
		VectorSet(angles, curYaw, 0, 90); // rotate saber
	}
	else
	{
		VectorSet(angles, 0, curYaw, 0);
	}

	AnglesToAxis(angles, ent.axis);

	if (item->flags & ITF_G2VALID)
	{
		ent.ghoul2 = &item->ghoul2;
		ent.radius = 1000;
		ent.customSkin = modelPtr->g2skin;

		if (item->flags & ITF_ISCHARACTER)
		{
			ent.shaderRGBA[0] = ui_char_color_red.integer;
			ent.shaderRGBA[1] = ui_char_color_green.integer;
			ent.shaderRGBA[2] = ui_char_color_blue.integer;
			ent.shaderRGBA[3] = 255;
			ent.newShaderRGBA[TINT_NEW_ENT][0] = ui_char_color_2_red.integer;
			ent.newShaderRGBA[TINT_NEW_ENT][1] = ui_char_color_2_green.integer;
			ent.newShaderRGBA[TINT_NEW_ENT][2] = ui_char_color_2_blue.integer;
			ent.newShaderRGBA[TINT_NEW_ENT][3] = 255;
			UI_TalkingHead(item);
		}
		if (item->flags & ITF_ISANYSABER)
		{//UGH, draw the saber blade!
			if (item->flags & ITF_ISCHARACTER)
			{
				ent.newShaderRGBA[TINT_HILT1][0] = ui_hilt_color_red.integer;
				ent.newShaderRGBA[TINT_HILT1][1] = ui_hilt_color_green.integer;
				ent.newShaderRGBA[TINT_HILT1][2] = ui_hilt_color_blue.integer;
				ent.newShaderRGBA[TINT_HILT1][3] = 255;

				ent.newShaderRGBA[TINT_HILT2][0] = ui_hilt2_color_red.integer;
				ent.newShaderRGBA[TINT_HILT2][1] = ui_hilt2_color_green.integer;
				ent.newShaderRGBA[TINT_HILT2][2] = ui_hilt2_color_blue.integer;
				ent.newShaderRGBA[TINT_HILT2][3] = 255;

				UI_RGBForSaber(ent.newShaderRGBA[TINT_BLADE1], 0);
				UI_RGBForSaber(ent.newShaderRGBA[TINT_BLADE2], 1);
			}
			else if (item->flags & ITF_ISSABER)
			{
				ent.newShaderRGBA[TINT_HILT1][0] = ui_hilt_color_red.integer;
				ent.newShaderRGBA[TINT_HILT1][1] = ui_hilt_color_green.integer;
				ent.newShaderRGBA[TINT_HILT1][2] = ui_hilt_color_blue.integer;
				ent.newShaderRGBA[TINT_HILT1][3] = 255;

				UI_RGBForSaber(ent.newShaderRGBA[TINT_BLADE1], 0);
			}
			else if (item->flags & ITF_ISSABER2)
			{
				ent.newShaderRGBA[TINT_HILT1][0] = ui_hilt2_color_red.integer;
				ent.newShaderRGBA[TINT_HILT1][1] = ui_hilt2_color_green.integer;
				ent.newShaderRGBA[TINT_HILT1][2] = ui_hilt2_color_blue.integer;
				ent.newShaderRGBA[TINT_HILT1][3] = 255;

				UI_RGBForSaber(ent.newShaderRGBA[TINT_BLADE1], 1);
			}
			UI_SaberDrawBlades(item, origin, curYaw);
		}
	}
	else
	{
		ent.hModel = item->asset;
	}
	VectorCopy(origin, ent.origin);
	VectorCopy(ent.origin, ent.oldorigin);

	// Set up lighting
	ent.renderfx = RF_NOSHADOW;

	ui.R_AddLightToScene(refdef.vieworg, 500, 1, 1, 1); //fixme: specify in menu file!

	DC->addRefEntityToScene(&ent);
	DC->renderScene(&refdef);
#endif
#else
	refdef_t refdef = { 0 };
	refEntity_t ent = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 }, origin = { 0 };
	vec3_t angles = { 0 };
	const modelDef_t* modelPtr = item->typeData.model;

	if (modelPtr == NULL)
	{
		return;
	}

	// a moves datapad anim is playing
#ifdef UI_BUILD
#ifndef SP_GAME
	// the timer belongs to the moves page: when that page is left before the move ends, another page's model must not use it
	// (the saber page has no character to change: the game closed with "Could not find item (character)")
	if (uiInfo.moveAnimTime)
	{
		const menuDef_t* parent = item->parent;

		if (!parent || !parent->window.name || Q_stricmp(parent->window.name, "rulesMenu_moves") && Q_stricmp(parent->window.name, "datapadMovesMenu"))
		{
			uiInfo.moveAnimTime = 0;
		}
	}
#endif
	if (uiInfo.moveAnimTime && uiInfo.moveAnimTime < uiInfo.uiDC.realTime)
	{
		if (modelPtr)
		{
			char modelPath[MAX_QPATH] = { 0 };

			Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm", UI_Cvar_VariableString("ui_char_model"));
			//HACKHACKHACK: check for any multi-part anim sequences, and play the next anim, if needbe
			switch (modelPtr->g2anim)
			{
			case BOTH_FORCEWALLREBOUND_FORWARD:
			case BOTH_FORCEJUMP1:
			case BOTH_FORCEJUMP2:
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCEINAIR1].name);
				ItemParse_asset_model_go(item, modelPath, &uiInfo.moveAnimTime);
				if (!uiInfo.moveAnimTime)
				{
					uiInfo.moveAnimTime = 500;
				}
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_FORCEINAIR1:
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCELAND1].name);
				ItemParse_asset_model_go(item, modelPath, &uiInfo.moveAnimTime);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_FORCEWALLRUNFLIP_START:
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCEWALLRUNFLIP_END].name);
				ItemParse_asset_model_go(item, modelPath, &uiInfo.moveAnimTime);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_FORCELONGLEAP_START:
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCELONGLEAP_LAND].name);
				ItemParse_asset_model_go(item, modelPath, &uiInfo.moveAnimTime);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_KNOCKDOWN3://on front - into force getup
				trap->S_StartLocalSound(uiInfo.uiDC.Assets.moveJumpSound, CHAN_LOCAL);
				ItemParse_model_g2anim_go(item, animTable[BOTH_FORCE_GETUP_F1].name);
				ItemParse_asset_model_go(item, modelPath, &uiInfo.moveAnimTime);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_KNOCKDOWN2://on back - kick forward getup
				trap->S_StartLocalSound(uiInfo.uiDC.Assets.moveJumpSound, CHAN_LOCAL);
				ItemParse_model_g2anim_go(item, animTable[BOTH_GETUP_BROLL_F].name);
				ItemParse_asset_model_go(item, modelPath, &uiInfo.moveAnimTime);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			case BOTH_KNOCKDOWN1://on back - roll-away
			case BOTH_SLAPDOWNRIGHT:
			case BOTH_SLAPDOWNLEFT:
				trap->S_StartLocalSound(uiInfo.uiDC.Assets.moveRollSound, CHAN_LOCAL);
				ItemParse_model_g2anim_go(item, animTable[BOTH_GETUP_BROLL_R].name);
				ItemParse_asset_model_go(item, modelPath, &uiInfo.moveAnimTime);
				uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
				break;
			default:
				ItemParse_model_g2anim_go(item, uiInfo.movesBaseAnim);
				ItemParse_asset_model_go(item, modelPath, &uiInfo.moveAnimTime);
				uiInfo.moveAnimTime = 0;
				break;
			}

			UI_UpdateCharacterSkin();

			//update saber models
			UI_SaberAttachToChar(item);
		}
	}
#endif

	// setup the refdef
	memset(&refdef, 0, sizeof refdef);

	refdef.rdflags = RDF_NOWORLDMODEL;
	AxisClear(refdef.viewaxis);
	x = item->window.rect.x + 1;
	y = item->window.rect.y + 1;
	w = item->window.rect.w - 2;
	h = item->window.rect.h - 2;

	refdef.x = x * DC->xscale;
	refdef.y = y * DC->yscale;
	refdef.width = w * DC->xscale;
	refdef.height = h * DC->yscale;

	if (item->ghoul2)
	{
		//ghoul2 models don't have bounds, so we have to parse them.
		VectorCopy(modelPtr->g2mins, mins);
		VectorCopy(modelPtr->g2maxs, maxs);

		if (!mins[0] && !mins[1] && !mins[2] &&
			!maxs[0] && !maxs[1] && !maxs[2])
		{
			//we'll use defaults then I suppose.
			VectorSet(mins, -16, -16, -24);
			VectorSet(maxs, 16, 16, 32);
		}
	}
	else
	{
		DC->modelBounds(item->asset, mins, maxs);
	}

	origin[2] = -0.5 * (mins[2] + maxs[2]);
	origin[1] = 0.5 * (mins[1] + maxs[1]);

	// calculate distance so the model nearly fills the box
	if (qtrue)
	{
		const float len = 0.5 * (maxs[2] - mins[2]);
		origin[0] = len / 0.268;
	}
	refdef.fov_x = modelPtr->fov_x ? modelPtr->fov_x : (int)((float)refdef.width / 640.0f * 90.0f);
	refdef.fov_y = modelPtr->fov_y ? modelPtr->fov_y : atan2(refdef.height, refdef.width / tan(refdef.fov_x / 360 * M_PI)) * (360 / M_PI);

	DC->clearScene();

	refdef.time = DC->realTime;

	// add the model

	memset(&ent, 0, sizeof ent);

	// use item storage to track
	// as SP: the yaw comes from the item's cvar (set by the ITEM_TYPE_SLIDER_ROTATE item when the player drags the model)
	float curYaw = modelPtr->angle;
	if (item->cvar)
	{
		curYaw = DC->getCVarValue(item->cvar);
	}
	if (modelPtr->rotationSpeed)
	{
		curYaw += (float)refdef.time / modelPtr->rotationSpeed;
	}
	if (item->flags & ITF_ISANYSABER && !(item->flags & ITF_ISCHARACTER))
	{
		//hack to put saber on it's side
		VectorSet(angles, curYaw, 0, 90);
	}
	else
	{
		VectorSet(angles, 0, curYaw, 0);
	}

	AnglesToAxis(angles, ent.axis);

	if (item->ghoul2)
	{
		ent.ghoul2 = item->ghoul2;
		ent.radius = 1000;
		ent.customSkin = modelPtr->g2skin;

		VectorCopy(modelPtr->g2scale, ent.modelScale);
		UI_ScaleModelAxis(&ent);
#ifndef _CGAME
		if (item->flags & ITF_ISCHARACTER)
		{
			ent.shaderRGBA[0] = ui_char_color_red.integer;
			ent.shaderRGBA[1] = ui_char_color_green.integer;
			ent.shaderRGBA[2] = ui_char_color_blue.integer;
			ent.shaderRGBA[3] = 255;
			//			UI_TalkingHead(item);
		}
		if (item->flags & ITF_ISANYSABER)
		{//UGH, draw the saber blade!
			UI_SaberDrawBlades(item, origin, angles);
		}
#endif
	}
	else
	{
		ent.hModel = item->asset;
	}
	VectorCopy(origin, ent.origin);
	VectorCopy(ent.origin, ent.oldorigin);

	// Set up lighting
	VectorCopy(origin, ent.lightingOrigin);
	ent.renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW;

	DC->addRefEntityToScene(&ent);
	DC->renderScene(&refdef);
#endif
}

static void Item_Model_Paint_Item(itemDef_t* item)
{
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
#ifdef SP_GAME
	refdef_t refdef;
	refEntity_t		ent;
	vec3_t			mins, maxs, origin{};
	vec3_t			angles;
	modelDef_t* modelPtr = (modelDef_t*)item->typeData;
#else
	refdef_t refdef = { 0 };
	refEntity_t		ent = { 0 };
	vec3_t			mins = { 0 }, maxs = { 0 }, origin = { 0 };
	vec3_t			angles = { 0 };
	const modelDef_t* modelPtr = item->typeData.model;
#endif

	if (modelPtr == NULL)
	{
		return;
	}

	// setup the refdef
	memset(&refdef, 0, sizeof(refdef));
	refdef.rdflags = RDF_NOWORLDMODEL;
	AxisClear(refdef.viewaxis);
	x = item->window.rect.x + 1;
	y = item->window.rect.y + 1;
	w = item->window.rect.w - 2;
	h = item->window.rect.h - 2;

	refdef.x = x * DC->xscale;
	refdef.y = y * DC->yscale;
	refdef.width = w * DC->xscale;
	refdef.height = h * DC->yscale;

	DC->modelBounds(item->asset, mins, maxs);

	origin[2] = -0.5f * (mins[2] + maxs[2]);
	origin[1] = 0.5f * (mins[1] + maxs[1]);

	// calculate distance so the model nearly fills the box
	if (qtrue)
	{
		float len = 0.5f * (maxs[2] - mins[2]);
		origin[0] = len / 0.268f;
	}
	else
	{
		origin[0] = item->textscale;
	}
	refdef.fov_x = (modelPtr->fov_x) ? modelPtr->fov_x : w;
	refdef.fov_y = (modelPtr->fov_y) ? modelPtr->fov_y : h;

	refdef.fov_x = 45;
	refdef.fov_y = 45;

	DC->clearScene();

	refdef.time = DC->realTime;

	// add the model

	memset(&ent, 0, sizeof(ent));
	VectorSet(angles, 0, (float)(refdef.time / 20.0f), 0);

	AnglesToAxis(angles, ent.axis);

	ent.hModel = item->asset;
	VectorCopy(origin, ent.origin);
	VectorCopy(origin, ent.lightingOrigin);
	ent.renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW;
	VectorCopy(ent.origin, ent.oldorigin);

	DC->addRefEntityToScene(&ent);
	DC->renderScene(&refdef);
}

/*
=================
Item_OwnerDraw_Paint
=================
*/
static void Item_OwnerDraw_Paint(itemDef_t* item)
{
	if (item == NULL)
	{
		return;
	}

#ifdef SP_GAME
	const auto parent = static_cast<menuDef_t*>(item->parent);

	if (DC->ownerDrawItem)
	{
		vec4_t color, lowLight{};
#else
	if (DC->ownerDrawItem)
	{
		vec4_t color = { 0 }, lowLight = { 0 };
		menuDef_t* parent = item->parent;
#endif
		Fade(&item->window.flags, &item->window.foreColor[3], parent->fadeClamp, &item->window.nextTime,
			parent->fadeCycle, qtrue, parent->fadeAmount);
		memcpy(&color, &item->window.foreColor, sizeof color);
		if (item->numColors > 0 && DC->getValue)
		{
			const float f = DC->getValue(item->window.ownerDraw);
			for (int i = 0; i < item->numColors; i++)
			{
				if (f >= item->colorRanges[i].low && f <= item->colorRanges[i].high)
				{
					memcpy(&color, &item->colorRanges[i].color, sizeof color);
					break;
				}
			}
		}

		if (item->window.flags & WINDOW_HASFOCUS)
		{
			lowLight[0] = 0.8 * parent->focusColor[0];
			lowLight[1] = 0.8 * parent->focusColor[1];
			lowLight[2] = 0.8 * parent->focusColor[2];
			lowLight[3] = 0.8 * parent->focusColor[3];
#ifdef SP_GAME
			LerpColor(parent->focusColor, lowLight, color,
				0.5 + 0.5 * sin(static_cast<float>(DC->realTime / static_cast<float>(PULSE_DIVISOR))));
#else
			LerpColor(parent->focusColor, lowLight, color, 0.5 + 0.5 * sin((float)DC->realTime / PULSE_DIVISOR));
#endif
		}
		else if (item->textStyle == ITEM_TEXTSTYLE_BLINK && !(DC->realTime / BLINK_DIVISOR & 1))
		{
			lowLight[0] = 0.8 * item->window.foreColor[0];
			lowLight[1] = 0.8 * item->window.foreColor[1];
			lowLight[2] = 0.8 * item->window.foreColor[2];
			lowLight[3] = 0.8 * item->window.foreColor[3];
#ifdef SP_GAME
			LerpColor(item->window.foreColor, lowLight, color,
				0.5 + 0.5 * sin(static_cast<float>(DC->realTime / static_cast<float>(PULSE_DIVISOR))));
#else
			LerpColor(item->window.foreColor, lowLight, color, 0.5 + 0.5 * sin((float)DC->realTime / PULSE_DIVISOR));
#endif
		}

		if (item->disabled)
			memcpy(color, parent->disableColor, sizeof(vec4_t));

#ifdef SP_GAME
		if (item->cvarFlags & (CVAR_ENABLE | CVAR_DISABLE) && !Item_EnableShowViaCvar(item, CVAR_ENABLE))
		{
			memcpy(color, parent->disableColor, sizeof(vec4_t));
		}

		if (item->text)
		{
			Item_Text_Paint(item);

			// +8 is an offset kludge to properly align owner draw items that have text combined with them
			DC->ownerDrawItem(item->textRect.x + item->textRect.w + 8, item->window.rect.y, item->window.rect.w,
				item->window.rect.h, 0, item->textaligny, item->window.ownerDraw,
				item->window.ownerDrawFlags, item->alignment, item->special, item->textscale, color,
				item->window.background, item->textStyle, item->font);
		}
		else
		{
			DC->ownerDrawItem(item->window.rect.x, item->window.rect.y, item->window.rect.w, item->window.rect.h,
				item->textalignx, item->textaligny, item->window.ownerDraw, item->window.ownerDrawFlags,
				item->alignment, item->special, item->textscale, color, item->window.background,
				item->textStyle, item->font);
#else
		if (item->cvarFlags & (CVAR_ENABLE | CVAR_DISABLE) && !Item_EnableShowViaCvar(item, CVAR_ENABLE))
			memcpy(color, parent->disableColor, sizeof(vec4_t));

		if (item->text)
		{
			Item_Text_Paint(item);
			if (item->text[0])
			{
				// +8 is an offset kludge to properly align owner draw items that have text combined with them
				DC->ownerDrawItem(item->textRect.x + item->textRect.w + 8, item->window.rect.y, item->window.rect.w,
					item->window.rect.h, 0, item->textaligny, item->window.ownerDraw,
					item->window.ownerDrawFlags, item->alignment, item->special, item->textscale, color,
					item->window.background, item->textStyle, item->i_menu_font);
			}
			else
			{
				DC->ownerDrawItem(item->textRect.x + item->textRect.w, item->window.rect.y, item->window.rect.w,
					item->window.rect.h, 0, item->textaligny, item->window.ownerDraw,
					item->window.ownerDrawFlags, item->alignment, item->special, item->textscale, color,
					item->window.background, item->textStyle, item->i_menu_font);
			}
		}
		else
		{
			DC->ownerDrawItem(item->window.rect.x, item->window.rect.y, item->window.rect.w, item->window.rect.h,
				item->textalignx, item->textaligny, item->window.ownerDraw, item->window.ownerDrawFlags,
				item->alignment, item->special, item->textscale, color, item->window.background,
				item->textStyle, item->i_menu_font);
#endif
		}
	}
}

static void Item_YesNo_Paint(itemDef_t* item)
{
#ifdef SP_GAME
	vec4_t color;

	const float value = item->cvar ? DC->getCVarValue(item->cvar) : 0;
	const char* psYes = SE_GetString("MENUS_YES");
	const char* psNo = SE_GetString("MENUS_NO");
	const char* yesnovalue = nullptr;
#else
	char psYes[20] = { 0 };
	char psNo[20] = { 0 };
	vec4_t color = { 0 };
	const char* yesnovalue = NULL;

	const float value = item->cvar ? DC->getCVarValue(item->cvar) : 0;

	trap->SE_GetStringTextString("MENUS_YES", psYes, sizeof psYes);
	trap->SE_GetStringTextString("MENUS_NO", psNo, sizeof psNo);
#endif

	//JLFYESNO MPMOVED
	if (item->invertYesNo)
		yesnovalue = value == 0 ? psYes : psNo;
	else
		yesnovalue = value != 0 ? psYes : psNo;

	Item_TextColor(item, &color);
	if (item->text)
	{
		Item_Text_Paint(item);
#ifdef SP_GAME
		DC->drawText(item->textRect.x + item->textRect.w + 8, item->textRect.y, item->textscale, color, yesnovalue, 0,
			item->textStyle, item->font);
	}
	else
	{
		DC->drawText(item->textRect.x, item->textRect.y, item->textscale, color, yesnovalue, 0, item->textStyle,
			item->font);
#else
		DC->drawText(item->textRect.x + item->textRect.w + 8, item->textRect.y, item->textscale, color, yesnovalue, 0,
			0, item->textStyle, item->i_menu_font);
	}
	else
	{
		DC->drawText(item->textRect.x, item->textRect.y, item->textscale, color, yesnovalue, 0, 0, item->textStyle,
			item->i_menu_font);
#endif
	}

	/* JLF ORIGINAL CODE
		if (item->text) {
			Item_Text_Paint(item);
	//		DC->drawText(item->textRect.x + item->textRect.w + 8, item->textRect.y, item->textscale, newColor, (value != 0) ? sYES : sNO, 0, 0, item->textStyle);
			DC->drawText(item->textRect.x + item->textRect.w + 8, item->textRect.y, item->textscale, newColor, (value != 0) ? sYES : sNO, 0, 0, item->textStyle,item->i_menu_font);
		} else {
	//		DC->drawText(item->textRect.x, item->textRect.y, item->textscale, newColor, (value != 0) ? sYES : sNO, 0, 0, item->textStyle);
			DC->drawText(item->textRect.x, item->textRect.y, item->textscale, newColor, (value != 0) ? sYES : sNO, 0, 0, item->textStyle,item->i_menu_font);
		}
	*/
}

/*
=================
Item_Multi_Paint
=================
*/
static void Item_Multi_Paint(itemDef_t* item)
{
#ifdef SP_GAME
	vec4_t color;
#else
	vec4_t color = { 0 };
	char temp[MAX_STRING_CHARS] = { 0 };
#endif

	const char* text = Item_Multi_Setting(item);
	if (*text == '@') // string reference
	{
#ifdef SP_GAME
		text = SE_GetString(&text[1]);
#else
		trap->SE_GetStringTextString(&text[1], temp, sizeof temp);
		text = temp;
	}
	// Is is specifying a cvar to get the item name from?
	else if (*text == '*')
	{
		DC->getCVarString(&text[1], temp, sizeof temp);
		text = temp;
#endif
	}

	Item_TextColor(item, &color);
	if (item->text)
	{
		Item_Text_Paint(item);
#ifdef SP_GAME
		DC->drawText(item->textRect.x + item->textRect.w + 8, item->textRect.y, item->textscale, color, text, 0,
			item->textStyle, item->font);
	}
	else
	{
		//JLF added xoffset
		DC->drawText(item->textRect.x + item->xoffset, item->textRect.y, item->textscale, color, text, 0,
			item->textStyle, item->font);
#else
		DC->drawText(item->textRect.x + item->textRect.w + 8, item->textRect.y, item->textscale, color, text, 0, 0,
			item->textStyle, item->i_menu_font);
	}
	else
	{
		//JLF added xoffset
		DC->drawText(item->textRect.x + item->xoffset, item->textRect.y, item->textscale, color, text, 0, 0,
			item->textStyle, item->i_menu_font);
#endif
	}
}

static int Item_TextScroll_MaxScroll(itemDef_t* item)
{
#ifdef SP_GAME
	const textScrollDef_t* scrollPtr = static_cast<textScrollDef_t*>(item->typeData);
#else
	const textScrollDef_t* scrollPtr = item->typeData.textscroll;
#endif

	const int count = scrollPtr->iLineCount;
	const int max = count - (int)(item->window.rect.h / scrollPtr->lineHeight) + 1;

	if (max < 0)
	{
		return 0;
	}

	return max;
}

static int Item_TextScroll_ThumbPosition(itemDef_t* item)
{
	float pos = 0.0f;
#ifdef SP_GAME
	const textScrollDef_t* scrollPtr = static_cast<textScrollDef_t*>(item->typeData);
#else
	const textScrollDef_t* scrollPtr = item->typeData.textscroll;
#endif

	const float max = Item_TextScroll_MaxScroll(item);
	const float size = item->window.rect.h - SCROLLBAR_SIZE * 2 - 2;

	if (max > 0)
	{
#ifdef SP_GAME
		pos = (size - SCROLLBAR_SIZE) / static_cast<float>(max);
#else
		pos = (size - SCROLLBAR_SIZE) / max;
#endif
	}
	else
	{
		pos = 0;
	}

	pos *= scrollPtr->startPos;

	return item->window.rect.y + 1 + SCROLLBAR_SIZE + pos;
}

int Item_TextScroll_ThumbDrawPosition(itemDef_t* item)
{
	if (itemCapture == item)
	{
		const int min = item->window.rect.y + SCROLLBAR_SIZE + 1;
		const int max = item->window.rect.y + item->window.rect.h - 2 * SCROLLBAR_SIZE - 1;

		if (DC->cursory >= min + SCROLLBAR_SIZE / 2 && DC->cursory <= max + SCROLLBAR_SIZE / 2)
		{
			return DC->cursory - SCROLLBAR_SIZE / 2;
		}

		return Item_TextScroll_ThumbPosition(item);
	}

	return Item_TextScroll_ThumbPosition(item);
}
#ifndef SP_GAME
qboolean Rect_ContainsPoint(const rectDef_t* rect, const float x, const float y);
#endif

static int Item_TextScroll_OverLB(itemDef_t* item, const float x, const float y)
{
#ifdef SP_GAME
	rectDef_t r{};

	const textScrollDef_t* scrollPtr = static_cast<textScrollDef_t*>(item->typeData);

	// Scroll bar isn't drawing so ignore this input
	if (scrollPtr->iLineCount * scrollPtr->lineHeight <= item->window.rect.h - 2 && item->type == ITEM_TYPE_TEXTSCROLL)
	{
		return 0;
	}
#else
	rectDef_t r = { 0 };
#endif

	r.x = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE;
	r.y = item->window.rect.y;
	r.h = r.w = SCROLLBAR_SIZE;
	if (Rect_ContainsPoint(&r, x, y))
	{
		return WINDOW_LB_LEFTARROW;
	}

	r.y = item->window.rect.y + item->window.rect.h - SCROLLBAR_SIZE;
	if (Rect_ContainsPoint(&r, x, y))
	{
		return WINDOW_LB_RIGHTARROW;
	}

	const int thumbstart = Item_TextScroll_ThumbPosition(item);
	r.y = thumbstart;
	if (Rect_ContainsPoint(&r, x, y))
	{
		return WINDOW_LB_THUMB;
	}

	r.y = item->window.rect.y + SCROLLBAR_SIZE;
	r.h = thumbstart - r.y;
	if (Rect_ContainsPoint(&r, x, y))
	{
		return WINDOW_LB_PGUP;
	}

	r.y = thumbstart + SCROLLBAR_SIZE;
	r.h = item->window.rect.y + item->window.rect.h - SCROLLBAR_SIZE;
	if (Rect_ContainsPoint(&r, x, y))
	{
		return WINDOW_LB_PGDN;
	}

	return 0;
}

static void Item_TextScroll_MouseEnter(itemDef_t* item, const float x, const float y)
{
	item->window.flags &= ~(WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW | WINDOW_LB_THUMB | WINDOW_LB_PGUP |
		WINDOW_LB_PGDN);
	item->window.flags |= Item_TextScroll_OverLB(item, x, y);
}
#ifndef SP_GAME
int Item_ListBox_ThumbPosition(itemDef_t* item);
#endif

/*
=================
Item_Slider_ThumbPosition
=================
*/
int Item_ListBox_ThumbDrawPosition(itemDef_t* item)
{
	if (itemCapture == item)
	{
		int max = 0;
		int min = 0;
		if (item->window.flags & WINDOW_HORIZONTAL)
		{
			min = item->window.rect.x + SCROLLBAR_SIZE + 1;
			max = item->window.rect.x + item->window.rect.w - 2 * SCROLLBAR_SIZE - 1;
			if (DC->cursorx >= min + SCROLLBAR_SIZE / 2 && DC->cursorx <= max + SCROLLBAR_SIZE / 2)
			{
				return DC->cursorx - SCROLLBAR_SIZE / 2;
			}
			return Item_ListBox_ThumbPosition(item);
		}
		min = item->window.rect.y + SCROLLBAR_SIZE + 1;
		max = item->window.rect.y + item->window.rect.h - 2 * SCROLLBAR_SIZE - 1;
		if (DC->cursory >= min + SCROLLBAR_SIZE / 2 && DC->cursory <= max + SCROLLBAR_SIZE / 2)
		{
			return DC->cursory - SCROLLBAR_SIZE / 2;
		}
		return Item_ListBox_ThumbPosition(item);
	}
	return Item_ListBox_ThumbPosition(item);
}

/*
=================
Item_Slider_ThumbPosition
=================
*/
static float Item_Slider_ThumbPosition(itemDef_t* item)
{
	float x = 0.0f;
#ifdef SP_GAME
	const editFieldDef_t* editDef = static_cast<editFieldDef_t*>(item->typeData);
#else
	const editFieldDef_t* editDef = item->typeData.edit;
#endif

	if (item->text)
	{
		x = item->textRect.x + item->textRect.w + 8;
	}
	else
	{
		x = item->window.rect.x;
	}

	if (!editDef || !item->cvar)
	{
		return x;
	}

	float value = DC->getCVarValue(item->cvar);

	if (value < editDef->minVal)
	{
		value = editDef->minVal;
	}
	else if (value > editDef->maxVal)
	{
		value = editDef->maxVal;
	}

	const float range = editDef->maxVal - editDef->minVal;
	value -= editDef->minVal;
	value /= range;
	//value /= (editDef->maxVal - editDef->minVal);
	value *= SLIDER_WIDTH;
	x += value;
	// vm fuckage
	//x = x + (((float)value / editDef->maxVal) * SLIDER_WIDTH);
	return x;
}

/*
=================
Item_Slider_Paint
=================
*/
static void Item_Slider_Paint(itemDef_t* item)
{
#ifdef SP_GAME
	vec4_t newColor;
	float x = 0.0f;
	const auto parent = static_cast<menuDef_t*>(item->parent);

	if (item->window.flags & WINDOW_HASFOCUS)
	{
		vec4_t lowLight{};
#else
	vec4_t newColor = { 0 };
	float x = 0.0f;
	menuDef_t* parent = item->parent;

	if (item->window.flags & WINDOW_HASFOCUS)
	{
		vec4_t lowLight = { 0 };
#endif
		lowLight[0] = 0.8 * parent->focusColor[0];
		lowLight[1] = 0.8 * parent->focusColor[1];
		lowLight[2] = 0.8 * parent->focusColor[2];
		lowLight[3] = 0.8 * parent->focusColor[3];
#ifdef SP_GAME
		LerpColor(parent->focusColor, lowLight, newColor,
			0.5 + 0.5 * sin(static_cast<float>(DC->realTime / static_cast<float>(PULSE_DIVISOR))));
#else
		LerpColor(parent->focusColor, lowLight, newColor, 0.5 + 0.5 * sin((float)DC->realTime / PULSE_DIVISOR));
#endif
	}
	else
	{
		memcpy(&newColor, &item->window.foreColor, sizeof(vec4_t));
	}

	const float y = item->window.rect.y;
	if (item->text)
	{
		Item_Text_Paint(item);
		x = item->textRect.x + item->textRect.w + 8;
	}
	else
	{
		x = item->window.rect.x;
	}
	DC->setColor(newColor);
#ifdef SP_GAME
	DC->drawHandlePic(x, y + 2, SLIDER_WIDTH, SLIDER_HEIGHT, DC->Assets.sliderBar);

	x = Item_Slider_ThumbPosition(item);
	DC->drawHandlePic(x - SLIDER_THUMB_WIDTH / 2, y + 2, SLIDER_THUMB_WIDTH, SLIDER_THUMB_HEIGHT,
		DC->Assets.sliderThumb);
}

/*
=================
Item_Paint
=================
*/
static qboolean Item_Paint(itemDef_t* item, const qboolean bDraw)
{
	vec4_t red{};
	red[0] = red[3] = 1;
	red[1] = red[2] = 0;
	const float tAdjust = DC->frameTime / (1000.0 / UI_TARGET_FPS);

	if (item == nullptr)
	{
		return qfalse;
	}

	const auto parent = static_cast<menuDef_t*>(item->parent);

	if (item->window.flags & WINDOW_SCRIPTWAITING)
	{
		if (DC->realTime > item->window.delayTime)
		{
			// Time has elapsed, resume running whatever script we saved
			item->window.flags &= ~WINDOW_SCRIPTWAITING;
			Item_RunScript(item, item->window.delayedScript);
		}
	}
#else
	DC->drawHandlePic(x, y, SLIDER_WIDTH, SLIDER_HEIGHT, DC->Assets.sliderBar);

	x = Item_Slider_ThumbPosition(item);
	DC->drawHandlePic(x - SLIDER_THUMB_WIDTH / 2, y - 2, SLIDER_THUMB_WIDTH, SLIDER_THUMB_HEIGHT,
		DC->Assets.sliderThumb);
}
qboolean Display_KeyBindPending(void);
static void Item_ListBox_Paint(itemDef_t* item);
static void Item_Bind_Paint(itemDef_t* item);

static void Item_Paint(itemDef_t* item)
{
	vec4_t red = { 0 };
	vec4_t color = { 1, 1, 1, 1 };
	const float tAdjust = DC->frameTime / (1000.0 / UI_TARGET_FPS);

	red[0] = red[3] = 1;
	red[1] = red[2] = 0;

	if (item == NULL)
	{
		return;
	}

	menuDef_t* parent = (menuDef_t*)item->parent;
#endif

	if (item->window.flags & WINDOW_ORBITING)
	{
		if (DC->realTime > item->window.nextTime)
		{
			item->window.nextTime = DC->realTime + item->window.offsetTime * tAdjust;
			// translate
			const float w = item->window.rectClient.w / 2;
			const float h = item->window.rectClient.h / 2;
			const float rx = item->window.rectClient.x + w - item->window.rectEffects.x * tAdjust;
			const float ry = item->window.rectClient.y + h - item->window.rectEffects.y * tAdjust;
#ifdef SP_GAME
			constexpr float a = 3 * M_PI / 180;
#else
			const float a = 3 * M_PI / 180;
#endif
			const float c = cos(a);
			const float s = sin(a);
			item->window.rectClient.x = rx * c - ry * s + item->window.rectEffects.x - w * tAdjust;
			item->window.rectClient.y = rx * s + ry * c + item->window.rectEffects.y - h * tAdjust;
			Item_UpdatePosition(item);
		}
	}

	if (item->window.flags & WINDOW_INTRANSITION)
	{
		if (DC->realTime > item->window.nextTime)
		{
			int done = 0;
			item->window.nextTime = DC->realTime + item->window.offsetTime * tAdjust;

			// transition the x,y
			if (item->window.rectClient.x == item->window.rectEffects.x)
			{
				done++;
			}
			else
			{
				if (item->window.rectClient.x < item->window.rectEffects.x)
				{
					item->window.rectClient.x += item->window.rectEffects2.x * tAdjust;
					if (item->window.rectClient.x > item->window.rectEffects.x)
					{
						item->window.rectClient.x = item->window.rectEffects.x;
						done++;
					}
				}
				else
				{
					item->window.rectClient.x -= item->window.rectEffects2.x * tAdjust;
					if (item->window.rectClient.x < item->window.rectEffects.x)
					{
						item->window.rectClient.x = item->window.rectEffects.x;
						done++;
					}
				}
			}

			if (item->window.rectClient.y == item->window.rectEffects.y)
			{
				done++;
			}
			else
			{
				if (item->window.rectClient.y < item->window.rectEffects.y)
				{
					item->window.rectClient.y += item->window.rectEffects2.y * tAdjust;
					if (item->window.rectClient.y > item->window.rectEffects.y)
					{
						item->window.rectClient.y = item->window.rectEffects.y;
						done++;
					}
				}
				else
				{
					item->window.rectClient.y -= item->window.rectEffects2.y * tAdjust;
					if (item->window.rectClient.y < item->window.rectEffects.y)
					{
						item->window.rectClient.y = item->window.rectEffects.y;
						done++;
					}
				}
			}

			if (item->window.rectClient.w == item->window.rectEffects.w)
			{
				done++;
			}
			else
			{
				if (item->window.rectClient.w < item->window.rectEffects.w)
				{
					item->window.rectClient.w += item->window.rectEffects2.w * tAdjust;
					if (item->window.rectClient.w > item->window.rectEffects.w)
					{
						item->window.rectClient.w = item->window.rectEffects.w;
						done++;
					}
				}
				else
				{
					item->window.rectClient.w -= item->window.rectEffects2.w * tAdjust;
					if (item->window.rectClient.w < item->window.rectEffects.w)
					{
						item->window.rectClient.w = item->window.rectEffects.w;
						done++;
					}
				}
			}

			if (item->window.rectClient.h == item->window.rectEffects.h)
			{
				done++;
			}
			else
			{
				if (item->window.rectClient.h < item->window.rectEffects.h)
				{
					item->window.rectClient.h += item->window.rectEffects2.h * tAdjust;
					if (item->window.rectClient.h > item->window.rectEffects.h)
					{
						item->window.rectClient.h = item->window.rectEffects.h;
						done++;
					}
				}
				else
				{
					item->window.rectClient.h -= item->window.rectEffects2.h * tAdjust;
					if (item->window.rectClient.h < item->window.rectEffects.h)
					{
						item->window.rectClient.h = item->window.rectEffects.h;
						done++;
					}
				}
			}

			Item_UpdatePosition(item);

			if (done == 4)
			{
				item->window.flags &= ~WINDOW_INTRANSITION;
			}
		}
	}

#ifdef _TRANS3

	//JLF begin model transition stuff
	if (item->window.flags & WINDOW_INTRANSITIONMODEL)
	{
		if (item->type == ITEM_TYPE_MODEL || item->type == ITEM_TYPE_MODEL_ITEM)
		{
#ifdef SP_GAME
			const auto modelptr = static_cast<modelDef_t*>(item->typeData);
#else
			modelDef_t* modelptr = item->typeData.model;
#endif

			if (DC->realTime > item->window.nextTime)
			{
				int done = 0;
				item->window.nextTime = DC->realTime + item->window.offsetTime * tAdjust;

				// transition the x,y,z max
				if (modelptr->g2maxs[0] == modelptr->g2maxs2[0])
				{
					done++;
				}
				else
				{
					if (modelptr->g2maxs[0] < modelptr->g2maxs2[0])
					{
						modelptr->g2maxs[0] += modelptr->g2maxsEffect[0] * tAdjust;
						if (modelptr->g2maxs[0] > modelptr->g2maxs2[0])
						{
							modelptr->g2maxs[0] = modelptr->g2maxs2[0];
							done++;
						}
					}
					else
					{
						modelptr->g2maxs[0] -= modelptr->g2maxsEffect[0] * tAdjust;
						if (modelptr->g2maxs[0] < modelptr->g2maxs2[0])
						{
							modelptr->g2maxs[0] = modelptr->g2maxs2[0];
							done++;
						}
					}
				}
				//y
				if (modelptr->g2maxs[1] == modelptr->g2maxs2[1])
				{
					done++;
				}
				else
				{
					if (modelptr->g2maxs[1] < modelptr->g2maxs2[1])
					{
						modelptr->g2maxs[1] += modelptr->g2maxsEffect[1] * tAdjust;
						if (modelptr->g2maxs[1] > modelptr->g2maxs2[1])
						{
							modelptr->g2maxs[1] = modelptr->g2maxs2[1];
							done++;
						}
					}
					else
					{
						modelptr->g2maxs[1] -= modelptr->g2maxsEffect[1] * tAdjust;
						if (modelptr->g2maxs[1] < modelptr->g2maxs2[1])
						{
							modelptr->g2maxs[1] = modelptr->g2maxs2[1];
							done++;
						}
					}
				}

				//z

				if (modelptr->g2maxs[2] == modelptr->g2maxs2[2])
				{
					done++;
				}
				else
				{
					if (modelptr->g2maxs[2] < modelptr->g2maxs2[2])
					{
						modelptr->g2maxs[2] += modelptr->g2maxsEffect[2] * tAdjust;
						if (modelptr->g2maxs[2] > modelptr->g2maxs2[2])
						{
							modelptr->g2maxs[2] = modelptr->g2maxs2[2];
							done++;
						}
					}
					else
					{
						modelptr->g2maxs[2] -= modelptr->g2maxsEffect[2] * tAdjust;
						if (modelptr->g2maxs[2] < modelptr->g2maxs2[2])
						{
							modelptr->g2maxs[2] = modelptr->g2maxs2[2];
							done++;
						}
					}
				}

				// transition the x,y,z min
				if (modelptr->g2mins[0] == modelptr->g2mins2[0])
				{
					done++;
				}
				else
				{
					if (modelptr->g2mins[0] < modelptr->g2mins2[0])
					{
						modelptr->g2mins[0] += modelptr->g2minsEffect[0] * tAdjust;
						if (modelptr->g2mins[0] > modelptr->g2mins2[0])
						{
							modelptr->g2mins[0] = modelptr->g2mins2[0];
							done++;
						}
					}
					else
					{
						modelptr->g2mins[0] -= modelptr->g2minsEffect[0] * tAdjust;
						if (modelptr->g2mins[0] < modelptr->g2mins2[0])
						{
							modelptr->g2mins[0] = modelptr->g2mins2[0];
							done++;
						}
					}
				}
				//y
				if (modelptr->g2mins[1] == modelptr->g2mins2[1])
				{
					done++;
				}
				else
				{
					if (modelptr->g2mins[1] < modelptr->g2mins2[1])
					{
						modelptr->g2mins[1] += modelptr->g2minsEffect[1] * tAdjust;
						if (modelptr->g2mins[1] > modelptr->g2mins2[1])
						{
							modelptr->g2mins[1] = modelptr->g2mins2[1];
							done++;
						}
					}
					else
					{
						modelptr->g2mins[1] -= modelptr->g2minsEffect[1] * tAdjust;
						if (modelptr->g2mins[1] < modelptr->g2mins2[1])
						{
							modelptr->g2mins[1] = modelptr->g2mins2[1];
							done++;
						}
					}
				}

				//z

				if (modelptr->g2mins[2] == modelptr->g2mins2[2])
				{
					done++;
				}
				else
				{
					if (modelptr->g2mins[2] < modelptr->g2mins2[2])
					{
						modelptr->g2mins[2] += modelptr->g2minsEffect[2] * tAdjust;
						if (modelptr->g2mins[2] > modelptr->g2mins2[2])
						{
							modelptr->g2mins[2] = modelptr->g2mins2[2];
							done++;
						}
					}
					else
					{
						modelptr->g2mins[2] -= modelptr->g2minsEffect[2] * tAdjust;
						if (modelptr->g2mins[2] < modelptr->g2mins2[2])
						{
							modelptr->g2mins[2] = modelptr->g2mins2[2];
							done++;
						}
					}
				}

				//fovx
				if (modelptr->fov_x == modelptr->fov_x2)
				{
					done++;
				}
				else
				{
					if (modelptr->fov_x < modelptr->fov_x2)
					{
						modelptr->fov_x += modelptr->fov_Effectx * tAdjust;
						if (modelptr->fov_x > modelptr->fov_x2)
						{
							modelptr->fov_x = modelptr->fov_x2;
							done++;
						}
					}
					else
					{
						modelptr->fov_x -= modelptr->fov_Effectx * tAdjust;
						if (modelptr->fov_x < modelptr->fov_x2)
						{
							modelptr->fov_x = modelptr->fov_x2;
							done++;
						}
					}
				}

				//fovy
				if (modelptr->fov_y == modelptr->fov_y2)
				{
					done++;
				}
				else
				{
					if (modelptr->fov_y < modelptr->fov_y2)
					{
						modelptr->fov_y += modelptr->fov_Effecty * tAdjust;
						if (modelptr->fov_y > modelptr->fov_y2)
						{
							modelptr->fov_y = modelptr->fov_y2;
							done++;
						}
					}
					else
					{
						modelptr->fov_y -= modelptr->fov_Effecty * tAdjust;
						if (modelptr->fov_y < modelptr->fov_y2)
						{
							modelptr->fov_y = modelptr->fov_y2;
							done++;
						}
					}
				}

				if (done == 5)
				{
					item->window.flags &= ~WINDOW_INTRANSITIONMODEL;
				}
			}
		}
	}
#endif
	//JLF end transition stuff for models

	if (item->window.ownerDrawFlags && DC->ownerDrawVisible)
	{
		if (!DC->ownerDrawVisible(item->window.ownerDrawFlags))
		{
			item->window.flags &= ~WINDOW_VISIBLE;
		}
		else
		{
			item->window.flags |= WINDOW_VISIBLE;
		}
	}

	if (item->disabled && item->disabledHidden)
	{
#ifdef SP_GAME
		return qfalse;
#else
		return;
#endif
	}

	if (item->cvarFlags & (CVAR_SHOW | CVAR_HIDE))
	{
		if (!Item_EnableShowViaCvar(item, CVAR_SHOW))
		{
#ifdef SP_GAME
			return qfalse;
#else
			return;
#endif
		}
	}

	if (item->window.flags & WINDOW_TIMEDVISIBLE)
	{
	}

	if (!(item->window.flags & WINDOW_VISIBLE))
	{
#ifdef SP_GAME
		return qfalse;
	}

	if (!bDraw)
	{
		return qtrue;
#else
		return;
#endif
	}
	//okay to paint
	//JLFMOUSE

	if (item->window.flags & WINDOW_MOUSEOVER)
	{
		// no help line from the page under an open question box: it would show at the edge of the box
		const menuDef_t* const topMenu = Menu_GetFocused();
		const qboolean underBox = topMenu && topMenu != (const menuDef_t*)item->parent && (topMenu->window.flags & WINDOW_POPUP) ? qtrue : qfalse;

		if (item->descText && !underBox && !Display_KeyBindPending())
		{
#ifdef SP_GAME
			// Make DOUBLY sure that this item should have desctext.
			// NOTE : we can't just check the mouse position on this, what if we TABBED
			// to the current menu item -- in that case our mouse isn't over the item.
			// Removing the WINDOW_MOUSEOVER flag just prevents the item's OnExit script from running
			//	if (!Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory))
			//	{	// It isn't something that should, because it isn't live anymore.
			//		item->window.flags &= ~WINDOW_MOUSEOVER;
			//	}
			//	else

			//END JLFMOUSE

			// items can be enabled and disabled based on cvars
			if (!(item->cvarFlags & (CVAR_ENABLE | CVAR_DISABLE) && !Item_EnableShowViaCvar(item, CVAR_ENABLE)))
			{
				int xPos = 0;
				// Draw the desctext
				const char* textPtr = item->descText;
				if (*textPtr == '@') // string reference
				{
					textPtr = SE_GetString(&textPtr[1]);
				}

				vec4_t color = { 1, 1, 1, 1 };
				Item_TextColor(item, &color);
#else
			// Make DOUBLY sure that this item should have desctext.
			// NOTE : we can't just check the mouse position on this, what if we TABBED
			// to the current menu item -- in that case our mouse isn't over the item.
			// Removing the WINDOW_MOUSEOVER flag just prevents the item's OnExit script from running
			//	    if (!Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory))
			//		{	// It isn't something that should, because it isn't live anymore.
			//			item->window.flags &= ~WINDOW_MOUSEOVER;
			//		}
			//		else
			{
				// Draw the desctext
				const char* textPtr = item->descText;
				char temp[MAX_STRING_CHARS] = { 0 };
				if (*textPtr == '@') // string reference
				{
					trap->SE_GetStringTextString(&textPtr[1], temp, sizeof temp);
					textPtr = temp;
				}

				Item_TextColor(item, &color);

				{
					int xPos = 0;
#endif
					// stupid C language
				float fDescScale = parent->descScale ? parent->descScale : 1;
				const float fDescScaleCopy = fDescScale;
#ifdef SP_GAME
				while (true)
				{
					// FIXME - add some type of parameter in the menu file like descfont to specify the font for the descriptions for this menu.
					const int textWidth = DC->textWidth(textPtr, fDescScale, MenuFontToReal(4)); //  item->font);
#else
					int iYadj = 0;
					while (1)
					{
						const int textWidth = DC->textWidth(textPtr, fDescScale, FONT_SMALL2);
#endif

					if (parent->descAlignment == ITEM_ALIGN_RIGHT)
					{
						xPos = parent->descX - textWidth; // Right justify
					}
					else if (parent->descAlignment == ITEM_ALIGN_CENTER)
					{
						xPos = parent->descX - textWidth / 2; // Center justify
					}
					else // Left justify
					{
						xPos = parent->descX;
					}

					if (parent->descAlignment == ITEM_ALIGN_CENTER)
					{
						// only this one will auto-shrink the scale until we eventually fit...
						//
						if (xPos + textWidth > SCREEN_WIDTH - 4)
						{
							fDescScale -= 0.001f;
							continue;
						}
					}

					// Try to adjust it's y placement if the scale has changed...
					//
#ifdef SP_GAME
					int iYadj = 0;
					if (fDescScale != fDescScaleCopy)
					{
						const int iOriginalTextHeight = DC->textHeight(textPtr, fDescScaleCopy,
							uiInfo.uiDC.Assets.qhMediumFont);
						iYadj = iOriginalTextHeight - DC->textHeight(textPtr, fDescScale,
							uiInfo.uiDC.Assets.qhMediumFont);
					}

					// FIXME - add some type of parameter in the menu file like descfont to specify the font for the descriptions for this menu.
					DC->drawText(xPos, parent->descY + iYadj, fDescScale, parent->descColor, textPtr, 0, parent->descTextStyle, MenuFontToReal(4));	//item->font);
					break;
				}
			}
		}
	}
#else
						if (fDescScale != fDescScaleCopy)
						{
							const int iOriginalTextHeight = DC->textHeight(textPtr, fDescScaleCopy, FONT_MEDIUM);
							iYadj = iOriginalTextHeight - DC->textHeight(textPtr, fDescScale, FONT_MEDIUM);
						}

						DC->drawText(xPos, parent->descY + iYadj, fDescScale, parent->descColor, textPtr, 0, 0,
							item->textStyle, FONT_SMALL2);
						break;
					}
				}
			}
		}
	}
#endif

	// paint the rect first..
	Window_Paint(&item->window, parent->fadeAmount, parent->fadeClamp, parent->fadeCycle);

#ifdef SP_GAME
	// Print a box showing the extents of the rectangle, when in debug mode
	if (uis.debugMode)
	{
		vec4_t color{};
		color[1] = color[3] = 1;
		color[0] = color[2] = 0;
		DC->drawRect(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			1,
			color);
#else
	// Draw box to show rectangle extents, in debug mode
	if (debugMode)
	{
		vec4_t colour = { 0 };
		colour[1] = colour[3] = 1;
		colour[0] = colour[2] = 0;
		DC->drawRect(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			1,
			colour);
#endif
	}

	//DC->drawRect(item->window.rect.x, item->window.rect.y, item->window.rect.w, item->window.rect.h, 1, red);

	switch (item->type)
	{
	case ITEM_TYPE_OWNERDRAW:
		Item_OwnerDraw_Paint(item);
		break;

	case ITEM_TYPE_TEXT:
	case ITEM_TYPE_BUTTON:
		Item_Text_Paint(item);
		break;
	case ITEM_TYPE_RADIOBUTTON:
		break;
	case ITEM_TYPE_CHECKBOX:
		break;
	case ITEM_TYPE_EDITFIELD:
	case ITEM_TYPE_NUMERICFIELD:
		Item_TextField_Paint(item);
		break;
	case ITEM_TYPE_COMBO:
		break;
	case ITEM_TYPE_LISTBOX:
		Item_ListBox_Paint(item);
		break;
	case ITEM_TYPE_TEXTSCROLL:
		Item_TextScroll_Paint(item);
		break;
	case ITEM_TYPE_MODEL:
		Item_Model_Paint(item);
		break;
	case ITEM_TYPE_YESNO:
		Item_YesNo_Paint(item);
		break;
	case ITEM_TYPE_MULTI:
		Item_Multi_Paint(item);
		break;
	case ITEM_TYPE_BIND:
		Item_Bind_Paint(item);
		break;
	case ITEM_TYPE_SLIDER:
	case ITEM_TYPE_INTSLIDER:
		Item_Slider_Paint(item);
		break;
#ifdef SP_GAME
	case ITEM_TYPE_SLIDER_ROTATE:
		//Don't bother drawing anything at all for now!
		break;
#endif
	case ITEM_TYPE_MODEL_ITEM:
		Item_Model_Paint_Item(item);
		break;
#ifdef SP_GAME
	default:
		break;
	}
	return qtrue;
#else
	case ITEM_TYPE_SLIDER_ROTATE:
		//Don't bother drawing anything at all for now!
		break;
	default:
		break;
	}

	//FIXME: this might be bad
	DC->setColor(NULL);
#endif
}

/*
=================
LerpColor
=================
*/
void LerpColor(vec4_t a, vec4_t b, vec4_t c, const float t)
{
	// lerp and clamp each component
	for (int i = 0; i < 4; i++)
	{
		c[i] = a[i] + t * (b[i] - a[i]);
#ifdef SP_GAME
		if (c[i] < 0)
		{
			c[i] = 0;
		}
		else if (c[i] > 1.0)
		{
			c[i] = 1.0;
		}
#else
		if (c[i] < 0)
			c[i] = 0;
		else if (c[i] > 1.0)
			c[i] = 1.0;
#endif
	}
}

/*
=================
Fade
=================
*/
void Fade(int* flags, float* f, const float clamp, int* nextTime, const int offsetTime, const qboolean bFlags, const float fadeAmount)
{
	if (*flags & (WINDOW_FADINGOUT | WINDOW_FADINGIN))
	{
		if (DC->realTime > *nextTime)
		{
#ifdef SP_GAME
			const float tAdjust = DC->frameTime / (1000.0 / UI_TARGET_FPS);
#else
			// clamp: a huge first-frame frameTime after vid_restart drove alpha far below 0 (rend2 doesn't clamp colours),
			// so the menu text never came back and rend2's HDR buffer posterised; a negative frameTime must not fade either
			float tAdjust = DC->frameTime / (1000.0f / UI_TARGET_FPS);
			if (tAdjust < 0.0f)
				tAdjust = 0.0f;
			else if (tAdjust > 4.0f)
				tAdjust = 4.0f;
#endif
			*nextTime = DC->realTime + offsetTime;
			if (*flags & WINDOW_FADINGOUT)
			{
				*f -= fadeAmount * tAdjust;
#ifdef SP_GAME
				if (bFlags && *f <= 0.0)
				{
					*flags &= ~(WINDOW_FADINGOUT | WINDOW_VISIBLE);
				}
			}
			else
			{
#else
				if (*f < 0.0f)
					*f = 0.0f;
				if (bFlags && *f <= 0.0)
					*flags &= ~(WINDOW_FADINGOUT | WINDOW_VISIBLE);
			}
			else
			{
				if (*f < 0.0f)
					*f = 0.0f; // an alpha left below 0 starts its fade-in from 0
#endif
				*f += fadeAmount * tAdjust;
				if (*f >= clamp)
				{
					*f = clamp;
#ifdef SP_GAME
					if (bFlags)
					{
						*flags &= ~WINDOW_FADINGIN;
					}
#else
					if (bFlags)
						*flags &= ~WINDOW_FADINGIN;
#endif
				}
			}
		}
	}
}

/*
=================
GradientBar_Paint
=================
*/
static void GradientBar_Paint(const rectDef_t* rect, vec4_t color)
{
	// gradient bar takes two paints
	DC->setColor(color);
	DC->drawHandlePic(rect->x, rect->y, rect->w, rect->h, DC->Assets.gradientBar);
	DC->setColor(NULL);
}

#ifdef SP_GAME
/*
=================
Window_Paint
=================
*/
void Window_Paint(Window* w, const float fadeAmount, const float fadeClamp, const float fadeCycle)
{
	//float bordersize = 0;
	vec4_t color{};
	rectDef_t fillRect = w->rect;

	if (uis.debugMode)
	{
		color[0] = color[1] = color[2] = color[3] = 1;
#else
static void Window_Paint(windowDef_t* w, const float fadeAmount, const float fadeClamp, const float fadeCycle)
{
	vec4_t color = { 0.0f, 0.0f, 0.0f, 1.0f };   // always fully initialized
	rectDef_t fillRect = { 0 };

	if (w == NULL)
	{
		return;
	}

	if (debugMode)
	{
		color[0] = 1.0f;
		color[1] = 1.0f;
		color[2] = 1.0f;
		color[3] = 1.0f;
#endif
		DC->drawRect(w->rect.x, w->rect.y, w->rect.w, w->rect.h, 1, color);
	}

#ifdef SP_GAME
	if (w == nullptr || w->style == 0 && w->border == 0)
	{
		return;
	}
#else
	if (w->style == 0 && w->border == 0)
	{
		return;
	}

	fillRect = w->rect;
#endif

	if (w->border != 0)
	{
		fillRect.x += w->borderSize;
		fillRect.y += w->borderSize;
#ifdef SP_GAME
		fillRect.w -= w->borderSize + 1;
		fillRect.h -= w->borderSize + 1;
#else
		fillRect.w -= (w->borderSize + 1);
		fillRect.h -= (w->borderSize + 1);
#endif
	}

	if (w->style == WINDOW_STYLE_FILLED)
	{
		// box, but possible a shader that needs filled
		if (w->background)
		{
			Fade(&w->flags, &w->backColor[3], fadeClamp, &w->nextTime, fadeCycle, qtrue, fadeAmount);
			DC->setColor(w->backColor);
			DC->drawHandlePic(fillRect.x, fillRect.y, fillRect.w, fillRect.h, w->background);
			DC->setColor(NULL);
		}
		else
		{
			DC->fillRect(fillRect.x, fillRect.y, fillRect.w, fillRect.h, w->backColor);
		}
	}
	else if (w->style == WINDOW_STYLE_GRADIENT)
	{
		GradientBar_Paint(&fillRect, w->backColor);
		// gradient bar
	}
	else if (w->style == WINDOW_STYLE_SHADER)
	{
#ifdef SP_GAME
		if (w->flags & WINDOW_PLAYERCOLOR)
		{
			vec4_t colour{};
			colour[0] = ui_char_color_red.integer / 255.0f;
			colour[1] = ui_char_color_green.integer / 255.0f;
			colour[2] = ui_char_color_blue.integer / 255.0f;
			colour[3] = 1;
			ui.R_SetColor(colour);
		}
		else if (w->flags & WINDOW_FORECOLORSET)
		{
#else
#ifndef _CGAME
		if (w->flags & WINDOW_PLAYERCOLOR)
		{
			color[0] = ui_char_color_red.integer / 255.0f;
			color[1] = ui_char_color_green.integer / 255.0f;
			color[2] = ui_char_color_blue.integer / 255.0f;
			color[3] = 1.0f;
			DC->setColor(color);
		}
#endif

		if (w->flags & WINDOW_FORECOLORSET)
		{
#endif
			DC->setColor(w->foreColor);
		}
		DC->drawHandlePic(fillRect.x, fillRect.y, fillRect.w, fillRect.h, w->background);
		DC->setColor(NULL);
	}
#ifndef SP_GAME
	else if (w->style == WINDOW_STYLE_TEAMCOLOR)
	{
		// Always initialize color before use
		color[0] = 0.0f;
		color[1] = 0.0f;
		color[2] = 0.0f;
		color[3] = 1.0f;

		if (DC->getTeamColor != NULL)
		{
			DC->getTeamColor(&color);
		}

		DC->fillRect(fillRect.x, fillRect.y, fillRect.w, fillRect.h, color);
	}
	else if (w->style == WINDOW_STYLE_CINEMATIC)
	{
		if (w->cinematic == -1)
		{
			w->cinematic = DC->playCinematic(w->cinematicName, fillRect.x, fillRect.y, fillRect.w, fillRect.h);
			if (w->cinematic == -1)
			{
				w->cinematic = -2;
			}
		}

		if (w->cinematic >= 0)
		{
			DC->runCinematicFrame(w->cinematic);
			DC->drawCinematic(w->cinematic, fillRect.x, fillRect.y, fillRect.w, fillRect.h);
		}
	}
#endif

	// -------------------------
	// Border drawing
	// -------------------------

	if (w->border == WINDOW_BORDER_FULL)
	{
		// full
		// HACK HACK HACK
		if (w->style == WINDOW_STYLE_TEAMCOLOR)
		{
#ifdef SP_GAME
			if (color[0] > 0)
			{
				// red
				color[0] = 1;
				color[1] = color[2] = .5;
			}
			else
			{
				color[2] = 1;
				color[0] = color[1] = .5;
			}
			color[3] = 1;
#else
			// Recompute border color safely
			if (color[0] > 0.0f)
			{
				color[0] = 1.0f;
				color[1] = 0.5f;
				color[2] = 0.5f;
			}
			else
			{
				color[2] = 1.0f;
				color[0] = 0.5f;
				color[1] = 0.5f;
			}
			color[3] = 1.0f;
#endif
			DC->drawRect(w->rect.x, w->rect.y, w->rect.w, w->rect.h, w->borderSize, color);
		}
		else
		{
			DC->drawRect(w->rect.x, w->rect.y, w->rect.w, w->rect.h, w->borderSize, w->borderColor);
		}
	}
	else if (w->border == WINDOW_BORDER_HORZ)
	{
		// top/bottom
		DC->setColor(w->borderColor);
		DC->drawTopBottom(w->rect.x, w->rect.y, w->rect.w, w->rect.h, w->borderSize);
		DC->setColor(NULL);
	}
	else if (w->border == WINDOW_BORDER_VERT)
	{
		// left right
		DC->setColor(w->borderColor);
		DC->drawSides(w->rect.x, w->rect.y, w->rect.w, w->rect.h, w->borderSize);
		DC->setColor(NULL);
	}
	else if (w->border == WINDOW_BORDER_KCGRADIENT)
	{
		// this is just two gradient bars along each horz edge
		rectDef_t r = w->rect;
		r.h = w->borderSize;
		GradientBar_Paint(&r, w->borderColor);
		r.y = w->rect.y + w->rect.h - 1;
		GradientBar_Paint(&r, w->borderColor);
	}
}

#ifdef SP_GAME
/*
=================
Display_KeyBindPending
=================
*/
qboolean Display_KeyBindPending()
{
#else
qboolean Display_KeyBindPending(void)
{
#endif
	return g_waitingForKey;
}

/*
=================
ToWindowCoords
=================
*/
void ToWindowCoords(float* x, float* y, windowDef_t* window)
{
	if (window->border != 0)
	{
		*x += window->borderSize;
		*y += window->borderSize;
	}
	*x += window->rect.x;
	*y += window->rect.y;
}

/*
=================
Item_Text_AutoWrapped_Paint
=================
*/
/*
===========================
Item_Text_AutoWrapped_Paint
- Paints auto-wrapped text inside a UI item.
- Fixed MSVC C6011 by guarding against NULL 'p'.
===========================
*/
void Item_Text_AutoWrapped_Paint(itemDef_t* item)
{
#ifdef SP_GAME
	const char* textPtr = nullptr;
	char buff[1024]{};
	vec4_t color;
#else
	char text[2048] = { 0 };
	const char* textPtr = NULL;
	char buff[2048] = { 0 };
	vec4_t color = { 0 };
#endif

	int textWidth = 0;
	const char* newLinePtr = NULL;

#ifdef SP_GAME
	char text[1024]; // outside the if: textPtr may point into it below
#endif
	if (item->text == NULL)
	{
		if (item->cvar == NULL)
		{
			return;
		}
		DC->getCVarString(item->cvar, text, sizeof text);
		textPtr = text;
	}
	else
	{
		textPtr = item->text;
	}

#ifdef SP_GAME
	/* Safe string reference */
	if (textPtr && *textPtr == '@')
	{
		textPtr = SE_GetString(&textPtr[1]);
	}

	/* Guard: textPtr may be NULL */
	if (!textPtr || *textPtr == '\0')
	{
		return;
	}

	Item_TextColor(item, &color);

	if (item->value == 0)
	{
		item->value = static_cast<int>(
			0.5f + static_cast<float>(DC->textWidth(textPtr, item->textscale, item->font)) /
			item->window.rect.w);
	}

	const int height = DC->textHeight(textPtr, item->textscale, item->font);
	item->special = 0;
#else
	if (*textPtr == '@') // string reference
	{
		trap->SE_GetStringTextString(&textPtr[1], text, sizeof text);
		textPtr = text;
	}
	if (*textPtr == '\0')
	{
		return;
	}
	Item_TextColor(item, &color);
	//Item_SetTextExtents(item, &width, &height, textPtr);
	//if (item->value == 0)
	//{
	//	item->value = (int)(0.5 + (float)DC->textWidth(textPtr, item->textscale, item->font) / item->window.rect.w);
	//}
	const int height = DC->textHeight(textPtr, item->textscale, item->i_menu_font);
#endif

	float y = item->textaligny;
	int len = 0;
	buff[0] = '\0';
	int newLine = 0;
	int newLineWidth = 0;

	const char* p = textPtr;

#ifdef SP_GAME
	/* ⭐ Guard against NULL p (fixes C6011) */
	if (!p)
	{
		return;
	}

	int line = 1;

	while (true)
	{
#else
	while (p)
	{
#endif
		//findmeste (this will break widechar languages)!
		if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\0')
		{
			newLine = len;
			newLinePtr = p + 1;
			newLineWidth = textWidth;
		}

		textWidth = DC->textWidth(buff, item->textscale, 0);

#ifdef SP_GAME
		if ((newLine && textWidth >= item->window.rect.w - item->textalignx) ||
			*p == '\n' || *p == '\0')
		{
			if (line > item->cursorPos)
			{
#else
		if (newLine && textWidth > item->window.rect.w || *p == '\n' || *p == '\0')
		{
#endif
				if (len)
				{
					if (item->textalignment == ITEM_ALIGN_LEFT)
					{
						item->textRect.x = item->textalignx;
					}
					else if (item->textalignment == ITEM_ALIGN_RIGHT)
					{
						item->textRect.x = item->textalignx - newLineWidth;
					}
					else if (item->textalignment == ITEM_ALIGN_CENTER)
					{
#ifdef SP_GAME
						item->textRect.x = item->textalignx - newLineWidth / static_cast<float>(2);
#else
					item->textRect.x = item->textalignx - newLineWidth / 2.0f;
#endif
					}

					item->textRect.y = y;
					ToWindowCoords(&item->textRect.x, &item->textRect.y, &item->window);
				//
					buff[newLine] = '\0';

#ifdef SP_GAME
					if (*p && y + height + 4 > item->window.rect.h - height)
					{
						item->special = 1;
						strcat(buff, "...");
					}

					DC->drawText(item->textRect.x, item->textRect.y,
						item->textscale, color, buff, 0,
						item->textStyle, item->font);
				}

				y += height + 4;

				if (y > item->window.rect.h - height)
				{
					break;
				}

				len = 0;
			}
			else
			{
				strcpy(buff, "...");
				len = 3;
			}

			if (*p == '\0')
			{
				break;
			}

			p = newLinePtr;

			/* ⭐ Guard again after jump */
			if (!p)
			{
				break;
			}

			newLine = 0;
			newLineWidth = 0;
			line++;
		}

		buff[len++] = *p++;
		buff[len] = '\0';
	}

	item->textRect = item->window.rect;
}

/*
=================
Rect_ContainsPoint
=================
*/
static qboolean Rect_ContainsPoint(const rectDef_t* rect, const float x, const float y)
{
	//JLF  ignore mouse pointer location
	//	return true;
	// END JLF
	if (rect)
	{
		//		if ((x > rect->x) && (x < (rect->x + rect->w)) && (y > rect->y) && (y < (rect->y + rect->h)))
		if (x > rect->x && x < rect->x + rect->w)
		{
			if (y > rect->y && y < rect->y + rect->h)
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}
#else
				DC->drawText(item->textRect.x, item->textRect.y, item->textscale, color, buff, 0, 0, item->textStyle,
					item->i_menu_font);
			}
			if (*p == '\0')
			{
				break;
			}
			//
			y += height + 5;
			p = newLinePtr;
			len = 0;
			newLine = 0;
			newLineWidth = 0;
			continue;
		}
		buff[len++] = *p++;
		buff[len] = '\0';
	}
}

qboolean Rect_ContainsPoint(const rectDef_t* rect, const float x, const float y)
{
	if (rect)
	{
		if (x > rect->x && x < rect->x + rect->w && y > rect->y && y < rect->y + rect->h)
			return qtrue;
	}
	return qfalse;
}
qboolean Display_MouseMove(void* p, const int x, const int y);
#endif

static qboolean Item_TextScroll_HandleKey(itemDef_t* item, const int key, qboolean down, const qboolean force)
{
#ifdef SP_GAME
	const auto scrollPtr = static_cast<textScrollDef_t*>(item->typeData);
#else
	textScrollDef_t* scrollPtr = item->typeData.textscroll;
#endif

	if (force || Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && item->window.flags &
		WINDOW_HASFOCUS)
	{
		const int max = Item_TextScroll_MaxScroll(item);

		const int viewmax = item->window.rect.h / scrollPtr->lineHeight;
		if (key == A_CURSOR_UP || key == A_KP_8)
		{
			scrollPtr->startPos--;
			if (scrollPtr->startPos < 0)
			{
				scrollPtr->startPos = 0;
			}
			return qtrue;
		}

		if (key == A_CURSOR_DOWN || key == A_KP_2)
		{
			scrollPtr->startPos++;
			if (scrollPtr->startPos > max)
			{
				scrollPtr->startPos = max;
			}

			return qtrue;
		}

		//Raz: Added
		if (key == A_MWHEELUP)
		{
#ifdef SP_GAME
			scrollPtr->startPos--;
#else
			const int count = trap->Key_IsDown(A_CTRL) ? 5 : 1;
			scrollPtr->startPos -= count;
#endif
			if (scrollPtr->startPos < 0)
			{
				scrollPtr->startPos = 0;
				Display_MouseMove(NULL, DC->cursorx, DC->cursory);
				return qfalse;
			}
			Display_MouseMove(NULL, DC->cursorx, DC->cursory);
			return qtrue;
		}
		if (key == A_MWHEELDOWN)
		{
#ifdef SP_GAME
			scrollPtr->startPos++;
#else
			const int count = trap->Key_IsDown(A_CTRL) ? 5 : 1;
			scrollPtr->startPos += count;
#endif
			if (scrollPtr->startPos > max)
			{
				scrollPtr->startPos = max;
				Display_MouseMove(NULL, DC->cursorx, DC->cursory);
				return qfalse;
			}
			Display_MouseMove(NULL, DC->cursorx, DC->cursory);
			return qtrue;
		}

		// mouse hit
		if (key == A_MOUSE1 || key == A_MOUSE2)
		{
			if (item->window.flags & WINDOW_LB_LEFTARROW)
			{
				scrollPtr->startPos--;
				if (scrollPtr->startPos < 0)
				{
					scrollPtr->startPos = 0;
				}
			}
			else if (item->window.flags & WINDOW_LB_RIGHTARROW)
			{
				// one down
				scrollPtr->startPos++;
				if (scrollPtr->startPos > max)
				{
					scrollPtr->startPos = max;
				}
			}
			else if (item->window.flags & WINDOW_LB_PGUP)
			{
				// page up
				scrollPtr->startPos -= viewmax;
				if (scrollPtr->startPos < 0)
				{
					scrollPtr->startPos = 0;
				}
			}
			else if (item->window.flags & WINDOW_LB_PGDN)
			{
				// page down
				scrollPtr->startPos += viewmax;
				if (scrollPtr->startPos > max)
				{
					scrollPtr->startPos = max;
				}
			}
			else if (item->window.flags & WINDOW_LB_THUMB)
			{
				// Display_SetCaptureItem(item);
			}

			return qtrue;
		}

		if (key == A_HOME || key == A_KP_7)
		{
			// home
			scrollPtr->startPos = 0;
			return qtrue;
		}
		if (key == A_END || key == A_KP_1)
		{
			// end
			scrollPtr->startPos = max;
			return qtrue;
		}
		if (key == A_PAGE_UP || key == A_KP_9)
		{
			scrollPtr->startPos -= viewmax;
			if (scrollPtr->startPos < 0)
			{
				scrollPtr->startPos = 0;
			}

			return qtrue;
		}
		if (key == A_PAGE_DOWN || key == A_KP_3)
		{
			scrollPtr->startPos += viewmax;
			if (scrollPtr->startPos > max)
			{
				scrollPtr->startPos = max;
			}
			return qtrue;
		}
	}

	return qfalse;
}

/*
=================
Item_ListBox_MaxScroll
=================
*/
int Item_ListBox_MaxScroll(itemDef_t* item)
{
#ifdef SP_GAME
	const listBoxDef_t* listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
	const listBoxDef_t* listPtr = item->typeData.listbox;
#endif
	const int count = DC->feederCount(item->special);
	int max = 0;

	if (item->window.flags & WINDOW_HORIZONTAL)
	{
		max = count - item->window.rect.w / listPtr->elementWidth + 1;
	}
	else
	{
		max = count - item->window.rect.h / listPtr->elementHeight + 1;
	}

	if (max < 0)
	{
		return 0;
	}
	return max;
}

/*
=================
Item_ListBox_ThumbPosition
=================
*/
int Item_ListBox_ThumbPosition(itemDef_t* item)
{
	float pos = 0.0f, size = 0.0f;
#ifdef SP_GAME
	const listBoxDef_t* listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
	const listBoxDef_t* listPtr = item->typeData.listbox;
#endif

	const float max = Item_ListBox_MaxScroll(item);
	if (item->window.flags & WINDOW_HORIZONTAL)
	{
		size = item->window.rect.w - SCROLLBAR_SIZE * 2 - 2;
		if (max > 0)
		{
#ifdef SP_GAME
			pos = (size - SCROLLBAR_SIZE) / static_cast<float>(max);
#else
			pos = (size - SCROLLBAR_SIZE) / max;
#endif
		}
		else
		{
			pos = 0;
		}
		pos *= listPtr->startPos;
		return item->window.rect.x + 1 + SCROLLBAR_SIZE + pos;
	}
	size = item->window.rect.h - SCROLLBAR_SIZE * 2 - 2;
	if (max > 0)
	{
#ifdef SP_GAME
		pos = (size - SCROLLBAR_SIZE) / static_cast<float>(max);
#else
		pos = (size - SCROLLBAR_SIZE) / max;
#endif
	}
	else
	{
		pos = 0;
	}
	pos *= listPtr->startPos;
	return item->window.rect.y + 1 + SCROLLBAR_SIZE + pos;
}

/*
=================
Item_ListBox_OverLB
=================
*/
static int Item_ListBox_OverLB(itemDef_t* item, const float x, const float y)
{
#ifdef SP_GAME
	rectDef_t r{};
	int thumbstart = 0;
#else
	rectDef_t r = { 0 };
	int thumbstart = 0;

	const listBoxDef_t* listPtr = item->typeData.listbox;
#endif

	if (item->window.flags & WINDOW_HORIZONTAL)
	{
		// check if on left arrow
		r.x = item->window.rect.x;
		r.y = item->window.rect.y + item->window.rect.h - SCROLLBAR_SIZE;
		r.h = r.w = SCROLLBAR_SIZE;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_LEFTARROW;
		}
		// check if on right arrow
		r.x = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_RIGHTARROW;
		}
		// check if on thumb
		thumbstart = Item_ListBox_ThumbPosition(item);
		r.x = thumbstart;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_THUMB;
		}
		r.x = item->window.rect.x + SCROLLBAR_SIZE;
		r.w = thumbstart - r.x;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_PGUP;
		}
		r.x = thumbstart + SCROLLBAR_SIZE;
		r.w = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_PGDN;
		}
	}
	// Vertical Scroll
	else
	{
#ifndef SP_GAME
		// Multiple rows and columns (since it's more than twice as wide as an element)
		if (item->window.rect.w > listPtr->elementWidth * 2 && listPtr->elementStyle == LISTBOX_IMAGE)
		{
			r.x = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE;
			r.y = item->window.rect.y;
			r.h = r.w = SCROLLBAR_SIZE;
			if (Rect_ContainsPoint(&r, x, y))
			{
				return WINDOW_LB_PGUP;
			}

			r.y = item->window.rect.y + item->window.rect.h - SCROLLBAR_SIZE;
			if (Rect_ContainsPoint(&r, x, y))
			{
				return WINDOW_LB_PGDN;
			}

			thumbstart = Item_ListBox_ThumbPosition(item);
			r.y = thumbstart;
			if (Rect_ContainsPoint(&r, x, y))
			{
				return WINDOW_LB_THUMB;
			}
		}
		else
		{
#endif
		r.x = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE;
		r.y = item->window.rect.y;
		r.h = r.w = SCROLLBAR_SIZE;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_LEFTARROW;
		}
		r.y = item->window.rect.y + item->window.rect.h - SCROLLBAR_SIZE;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_RIGHTARROW;
		}
		thumbstart = Item_ListBox_ThumbPosition(item);
		r.y = thumbstart;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_THUMB;
		}
		r.y = item->window.rect.y + SCROLLBAR_SIZE;
		r.h = thumbstart - r.y;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_PGUP;
		}
		r.y = thumbstart + SCROLLBAR_SIZE;
		r.h = item->window.rect.y + item->window.rect.h - SCROLLBAR_SIZE;
		if (Rect_ContainsPoint(&r, x, y))
		{
			return WINDOW_LB_PGDN;
		}
	}
#ifndef SP_GAME
	}
#endif
	return 0;
}

/*
=================
Item_ListBox_MouseEnter
=================
*/
static void Item_ListBox_MouseEnter(itemDef_t* item, const float x, const float y)
{
#ifdef SP_GAME
	rectDef_t r{};
	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
	rectDef_t r = { 0 };
	listBoxDef_t* listPtr = item->typeData.listbox;
#endif

	item->window.flags &= ~(WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW | WINDOW_LB_THUMB | WINDOW_LB_PGUP |
		WINDOW_LB_PGDN);
	item->window.flags |= Item_ListBox_OverLB(item, x, y);

	if (item->window.flags & WINDOW_HORIZONTAL)
	{
		if (!(item->window.flags & (WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW | WINDOW_LB_THUMB | WINDOW_LB_PGUP |
			WINDOW_LB_PGDN)))
		{
			// check for selection hit as we have exausted buttons and thumb
			if (listPtr->elementStyle == LISTBOX_IMAGE)
			{
				r.x = item->window.rect.x;
				r.y = item->window.rect.y;
				r.h = item->window.rect.h - SCROLLBAR_SIZE;
				r.w = item->window.rect.w - listPtr->drawPadding;
				if (Rect_ContainsPoint(&r, x, y))
				{
					listPtr->cursorPos = (int)((x - r.x) / listPtr->elementWidth) + listPtr->startPos;
#ifdef SP_GAME
					if (listPtr->cursorPos > listPtr->endPos)
					{
#else
					if (listPtr->cursorPos >= listPtr->endPos)
					{
#endif
						listPtr->cursorPos = listPtr->endPos;
					}
				}
			}
			else
			{
				// text hit..
			}
		}
	}
	// Window Vertical Scroll
	else if (!(item->window.flags & (WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW | WINDOW_LB_THUMB | WINDOW_LB_PGUP |
		WINDOW_LB_PGDN)))
	{
		// Calc which element the mouse is over
		r.x = item->window.rect.x;
		r.y = item->window.rect.y;
		r.w = item->window.rect.w - SCROLLBAR_SIZE;
		r.h = item->window.rect.h - listPtr->drawPadding;
		if (Rect_ContainsPoint(&r, x, y))
		{
#ifndef SP_GAME
			// Multiple rows and columns (since it's more than twice as wide as an element)
			if (item->window.rect.w > listPtr->elementWidth * 2 && listPtr->elementStyle == LISTBOX_IMAGE)
			{
				const int row = (int)((y - 2 - r.y) / listPtr->elementHeight);
				const int rowLength = (int)r.w / listPtr->elementWidth;
				const int column = (int)((x - r.x) / listPtr->elementWidth);

				listPtr->cursorPos = row * rowLength + column + listPtr->startPos;
				if (listPtr->cursorPos >= listPtr->endPos)
				{
					listPtr->cursorPos = listPtr->endPos;
				}
			}
			// single column
			else
			{
#endif
			listPtr->cursorPos = (int)((y - 2 - r.y) / listPtr->elementHeight) + listPtr->startPos;
			if (listPtr->cursorPos > listPtr->endPos)
			{
				listPtr->cursorPos = listPtr->endPos;
			}
		}
	}
}
#ifndef SP_GAME
}
#endif

/*
=================
Item_MouseEnter
=================
*/
void Item_MouseEnter(itemDef_t* item, const float x, const float y)
{
#ifdef SP_GAME
	rectDef_t r;
	//JLFMOUSE
	if (item)
	{
		r = item->textRect;
#else
	rectDef_t r = { 0 };
	if (item)
	{
		r = item->textRect;
		r.y -= r.h;
#endif
		//		r.y -= r.h;			// NOt sure why this is here, but I commented it out.
		// in the text rect?

		// items can be enabled and disabled
		if (item->disabled)
		{
			return;
		}

		// items can be enabled and disabled based on cvars
		if (item->cvarFlags & (CVAR_ENABLE | CVAR_DISABLE) && !Item_EnableShowViaCvar(item, CVAR_ENABLE))
		{
			return;
		}

		if (item->cvarFlags & (CVAR_SHOW | CVAR_HIDE) && !Item_EnableShowViaCvar(item, CVAR_SHOW))
		{
			return;
		}

		//JLFMOUSE
		if (Rect_ContainsPoint(&r, x, y))
		{
			if (!(item->window.flags & WINDOW_MOUSEOVERTEXT))
			{
				Item_RunScript(item, item->mouseEnterText);
				item->window.flags |= WINDOW_MOUSEOVERTEXT;
			}

			if (!(item->window.flags & WINDOW_MOUSEOVER))
			{
				Item_RunScript(item, item->mouseEnter);
				item->window.flags |= WINDOW_MOUSEOVER;
			}
		}
		else
		{
			// not in the text rect
			if (item->window.flags & WINDOW_MOUSEOVERTEXT)
			{
				// if we were
				Item_RunScript(item, item->mouseExitText);
				item->window.flags &= ~WINDOW_MOUSEOVERTEXT;
			}

			if (!(item->window.flags & WINDOW_MOUSEOVER))
			{
				Item_RunScript(item, item->mouseEnter);
				item->window.flags |= WINDOW_MOUSEOVER;
			}

			if (item->type == ITEM_TYPE_LISTBOX)
			{
				Item_ListBox_MouseEnter(item, x, y);
			}
			else if (item->type == ITEM_TYPE_TEXTSCROLL)
			{
				Item_TextScroll_MouseEnter(item, x, y);
			}
		}
	}
}

/*
=================
Item_SetFocus
=================
*/
// will optionaly set focus to this item
qboolean Item_SetFocus(itemDef_t* item, const float x, const float y)
{
	const sfxHandle_t* sfx = &DC->Assets.itemFocusSound;
	qboolean playSound = qfalse;
	// sanity check, non-null, not a decoration and does not already have the focus
#ifdef SP_GAME
	if (item == nullptr || item->window.flags & WINDOW_DECORATION || item->window.flags & WINDOW_HASFOCUS || !(item->
		window.flags & WINDOW_VISIBLE) || item->window.flags & WINDOW_INACTIVE)
	{
		return qfalse;
	}
	const auto parent = static_cast<menuDef_t*>(item->parent);
#else
	if (item == NULL || item->window.flags & WINDOW_DECORATION || item->window.flags & WINDOW_HASFOCUS || !(item->window
		.flags & WINDOW_VISIBLE))
	{
		return qfalse;
	}

	menuDef_t* parent = (menuDef_t*)item->parent;
#endif

	// items can be enabled and disabled
	if (item->disabled)
	{
		return qfalse;
	}

	// items can be enabled and disabled based on cvars
	if (item->cvarFlags & (CVAR_ENABLE | CVAR_DISABLE) && !Item_EnableShowViaCvar(item, CVAR_ENABLE))
	{
		return qfalse;
	}

	if (item->cvarFlags & (CVAR_SHOW | CVAR_HIDE) && !Item_EnableShowViaCvar(item, CVAR_SHOW))
	{
		return qfalse;
	}

#ifdef SP_GAME
	itemDef_t* oldFocus = Menu_ClearFocus(static_cast<menuDef_t*>(item->parent));

	if (item->type == ITEM_TYPE_TEXT)
	{
		rectDef_t r;
		r = item->textRect;
#else
	itemDef_t* oldFocus = Menu_ClearFocus(parent);

	if (item->type == ITEM_TYPE_TEXT)
	{
		rectDef_t r = { 0 };
		r = item->textRect;
		r.y -= r.h;
#endif

		if (Rect_ContainsPoint(&r, x, y))
		{
			item->window.flags |= WINDOW_HASFOCUS;
			if (item->focusSound)
			{
				sfx = &item->focusSound;
			}
			playSound = qtrue;
		}
		else
		{
			if (oldFocus)
			{
				oldFocus->window.flags |= WINDOW_HASFOCUS;
				if (oldFocus->onFocus)
				{
					Item_RunScript(oldFocus, oldFocus->onFocus);
				}
			}
		}
	}
	else
	{
		item->window.flags |= WINDOW_HASFOCUS;
		if (item->onFocus)
		{
			Item_RunScript(item, item->onFocus);
		}
		if (item->focusSound)
		{
			sfx = &item->focusSound;
		}
		playSound = qtrue;
	}

	if (playSound && sfx)
	{
		DC->startLocalSound(*sfx, CHAN_LOCAL_SOUND);
	}

	for (int i = 0; i < parent->itemCount; i++)
	{
		if (parent->items[i] == item)
		{
			parent->cursorItem = i;
			break;
		}
	}

	return qtrue;
}

#ifdef SP_GAME
/*
=================
IsVisible
=================
*/
/*
===========================
IsVisible
- Returns qtrue if the item is visible and not fading out.
- Fixed operator precedence bug and MSVC warning.
===========================
*/
static qboolean IsVisible(const int flags)
{
	const qboolean isVisible = ((flags & WINDOW_VISIBLE) ? qtrue : qfalse);
	const qboolean isFadingOut = ((flags & WINDOW_FADINGOUT) ? qtrue : qfalse);

	return (isVisible == qtrue && isFadingOut == qfalse) ? qtrue : qfalse;
}
#endif

/*
=================
Item_MouseLeave
=================
*/
static void Item_MouseLeave(itemDef_t* item)
{
	if (item)
	{
		if (item->window.flags & WINDOW_MOUSEOVERTEXT)
		{
			Item_RunScript(item, item->mouseExitText);
			item->window.flags &= ~WINDOW_MOUSEOVERTEXT;
		}
		Item_RunScript(item, item->mouseExit);
		item->window.flags &= ~(WINDOW_LB_RIGHTARROW | WINDOW_LB_LEFTARROW);
	}
}

#ifndef SP_GAME
static itemDef_t* Menu_HitTest(menuDef_t* menu, const float x, const float y)
{
	for (int i = 0; i < menu->itemCount; i++)
	{
		if (Rect_ContainsPoint(&menu->items[i]->window.rect, x, y))
		{
			return menu->items[i];
		}
	}
	return NULL;
}
#endif

/*
=================
Item_SetMouseOver
=================
*/
static void Item_SetMouseOver(itemDef_t* item, const qboolean focus)
{
	if (item)
	{
		if (focus)
		{
			item->window.flags |= WINDOW_MOUSEOVER;
		}
		else
		{
			item->window.flags &= ~WINDOW_MOUSEOVER;
		}
	}
}

/*
=================
Menu_HandleMouseMove
=================
*/
void Menu_HandleMouseMove(menuDef_t* menu, const float x, const float y)
{
	qboolean focusSet = qfalse;

	if (menu == NULL)
	{
		return;
	}

	if (!(menu->window.flags & (WINDOW_VISIBLE | WINDOW_FORCED)))
	{
		return;
	}

	if (itemCapture)
	{
		//Item_MouseMove(itemCapture, x, y);
		return;
	}

	if (g_waitingForKey || g_editingField)
	{
		return;
	}

	// FIXME: this is the whole issue of focus vs. mouse over..
	// need a better overall solution as i don't like going through everything twice
	for (int pass = 0; pass < 2; pass++)
	{
		for (int i = 0; i < menu->itemCount; i++)
		{
			// turn off focus each item
			// menu->items[i].window.flags &= ~WINDOW_HASFOCUS;

			if (!(menu->items[i]->window.flags & (WINDOW_VISIBLE | WINDOW_FORCED)))
			{
				continue;
			}

#ifdef SP_GAME
			if (menu->items[i]->window.flags & WINDOW_INACTIVE)
			{
				continue;
			}
#endif

			if (menu->items[i]->disabled)
			{
				continue;
			}

			// items can be enabled and disabled based on cvars
			if (menu->items[i]->cvarFlags & (CVAR_ENABLE | CVAR_DISABLE) && !Item_EnableShowViaCvar(
				menu->items[i], CVAR_ENABLE))
			{
				continue;
			}

			if (menu->items[i]->cvarFlags & (CVAR_SHOW | CVAR_HIDE) && !Item_EnableShowViaCvar(
				menu->items[i], CVAR_SHOW))
			{
				continue;
			}

			if (Rect_ContainsPoint(&menu->items[i]->window.rect, x, y))
			{
				if (pass == 1)
				{
					itemDef_t* overItem = menu->items[i];
					if (overItem->type == ITEM_TYPE_TEXT && overItem->text)
					{
						if (!Rect_ContainsPoint(&overItem->window.rect, x, y))
						{
							continue;
						}
					}

					// if we are over an item
					if (IsVisible(overItem->window.flags))
					{
						// different one
						Item_MouseEnter(overItem, x, y);
						// Item_SetMouseOver(overItem, qtrue);

						// if item is not a decoration see if it can take focus
						if (!focusSet)
						{
							focusSet = Item_SetFocus(overItem, x, y);
						}
					}
				}
			}
			else if (menu->items[i]->window.flags & WINDOW_MOUSEOVER)
			{
				Item_MouseLeave(menu->items[i]);
				Item_SetMouseOver(menu->items[i], qfalse);
			}
		}
	}
}

/*
=================
Display_MouseMove
=================
*/
qboolean Display_MouseMove(void* p, const int x, const int y)
{
#ifdef SP_GAME
	auto menu = static_cast<menuDef_t*>(p);
#else
	menuDef_t* menu = p;
#endif

	if (menu == NULL)
	{
		menu = Menu_GetFocused();
		if (menu)
		{
			if (menu->window.flags & WINDOW_POPUP)
			{
				Menu_HandleMouseMove(menu, x, y);
				return qtrue;
			}
		}

		for (int i = 0; i < menuCount; i++)
		{
			Menu_HandleMouseMove(&Menus[i], x, y);
		}
	}
	else
	{
		menu->window.rect.x += x;
		menu->window.rect.y += y;
		Menu_UpdatePosition(menu);
	}
	return qtrue;
}

#ifdef SP_GAME
/*
=================
Menus_AnyFullScreenVisible
=================
*/
qboolean Menus_AnyFullScreenVisible()
{
#else
qboolean Menus_AnyFullScreenVisible(void)
{
#endif
	for (int i = 0; i < menuCount; i++)
	{
		if (Menus[i].window.flags & WINDOW_VISIBLE && Menus[i].fullScreen)
		{
			return qtrue;
		}
	}
	return qfalse;
}

#ifdef SP_GAME
/*
=================
Controls_SetConfig
=================
*/
void Controls_SetConfig()
{
	// iterate each command, get its numeric binding
	for (size_t i = 0; i < g_bindCount; i++)
	{
		if (g_bindKeys[i][0] != -1)
		{
			DC->setBinding(g_bindKeys[i][0], g_bindCommands[i]);

			if (g_bindKeys[i][1] != -1)
				DC->setBinding(g_bindKeys[i][1], g_bindCommands[i]);
		}
	}
}

void Controls_SetDefaults()
{
	for (size_t i = 0; i < g_bindCount; i++)
	{
		g_bindKeys[i][0] = -1;
		g_bindKeys[i][1] = -1;
	}
}

static void Item_Bind_Ungrey(itemDef_t* item)
{
	const menuDef_t* menu = static_cast<menuDef_t*>(item->parent);
	for (int i = 0; i < menu->itemCount; ++i)
	{
		if (menu->items[i] == item)
		{
			continue;
		}

		menu->items[i]->window.flags &= ~WINDOW_INACTIVE;
	}
}

/*
=================
Item_Bind_HandleKey
=================
*/
qboolean Item_Bind_HandleKey(itemDef_t* item, const int key, const qboolean down)
{
	int id = 0;
	int i = 0;
	menuDef_t* menu = nullptr;

	if (key == A_MOUSE1 && Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && !g_waitingForKey)
	{
		if (down)
		{
			g_waitingForKey = qtrue;
			g_bindItem = item;

			// Set all others in the menu to grey
			menu = static_cast<menuDef_t*>(item->parent);
			for (i = 0; i < menu->itemCount; ++i)
			{
				if (menu->items[i] == item)
				{
					continue;
				}
				menu->items[i]->window.flags |= WINDOW_INACTIVE;
			}
		}
		return qtrue;
	}
	if (key == A_ENTER && !g_waitingForKey)
	{
		if (down)
		{
			g_waitingForKey = qtrue;
			g_bindItem = item;

			// Set all others in the menu to grey
			menu = static_cast<menuDef_t*>(item->parent);
			for (i = 0; i < menu->itemCount; ++i)
			{
				if (menu->items[i] == item)
				{
					continue;
				}
				menu->items[i]->window.flags |= WINDOW_INACTIVE;
			}
		}
		return qtrue;
	}
	if (!g_waitingForKey || g_bindItem == nullptr)
	{
		return qfalse;
	}

	if (key & K_CHAR_FLAG)
	{
		return qtrue;
	}

	switch (key)
	{
	case A_ESCAPE:
		g_waitingForKey = qfalse;
		Item_Bind_Ungrey(item);
		return qtrue;

	case A_BACKSPACE:
		id = BindingIDFromName(item->cvar);
		if (id != -1)
		{
			if (g_bindKeys[id][0] != -1)
				DC->setBinding(g_bindKeys[id][0], "");

			if (g_bindKeys[id][1] != -1)
				DC->setBinding(g_bindKeys[id][1], "");

			g_bindKeys[id][0] = -1;
			g_bindKeys[id][1] = -1;
		}
		Controls_SetConfig();
		g_waitingForKey = qfalse;
		g_bindItem = nullptr;
		Item_Bind_Ungrey(item);
		return qtrue;
	case '`':
		return qtrue;
	default:;
	}

	// Is the same key being bound to something else?
	if (key != -1)
	{
		for (size_t b = 0; b < g_bindCount; b++)
		{
			if (g_bindKeys[b][1] == key)
				g_bindKeys[b][1] = -1;

			if (g_bindKeys[b][0] == key)
			{
				g_bindKeys[b][0] = g_bindKeys[b][1];
				g_bindKeys[b][1] = -1;
			}
		}
	}

	id = BindingIDFromName(item->cvar);

	if (id != -1)
	{
		if (key == -1)
		{
			if (g_bindKeys[id][0] != -1)
			{
				DC->setBinding(g_bindKeys[id][0], "");
				g_bindKeys[id][0] = -1;
			}
			if (g_bindKeys[id][1] != -1)
			{
				DC->setBinding(g_bindKeys[id][1], "");
				g_bindKeys[id][1] = -1;
			}
		}
		else if (g_bindKeys[id][0] == -1)
			g_bindKeys[id][0] = key;
		else if (g_bindKeys[id][0] != key && g_bindKeys[id][1] == -1)
			g_bindKeys[id][1] = key;
		else
		{
			DC->setBinding(g_bindKeys[id][0], "");
			DC->setBinding(g_bindKeys[id][1], "");
			g_bindKeys[id][0] = key;
			g_bindKeys[id][1] = -1;
		}
	}

	Controls_SetConfig();
	g_waitingForKey = qfalse;
	Item_Bind_Ungrey(item);

	return qtrue;
}
#endif

/*
=================
Menu_SetNextCursorItem
=================
*/
itemDef_t* Menu_SetNextCursorItem(menuDef_t* menu)
{
	qboolean wrapped = qfalse;
	const int oldCursor = menu->cursorItem;

	if (menu->cursorItem == -1)
	{
		menu->cursorItem = 0;
		wrapped = qtrue;
	}

	while (menu->cursorItem < menu->itemCount)
	{
		menu->cursorItem++;
		if (menu->cursorItem >= menu->itemCount && !wrapped)
		{
			wrapped = qtrue;
			menu->cursorItem = 0;
		}

		if (Item_SetFocus(menu->items[menu->cursorItem], DC->cursorx, DC->cursory))
		{
			Menu_HandleMouseMove(menu, menu->items[menu->cursorItem]->window.rect.x + 1,
				menu->items[menu->cursorItem]->window.rect.y + 1);
			return menu->items[menu->cursorItem];
		}
	}

	menu->cursorItem = oldCursor;
	return NULL;
}

/*
=================
Menu_SetPrevCursorItem
=================
*/
itemDef_t* Menu_SetPrevCursorItem(menuDef_t* menu)
{
	qboolean wrapped = qfalse;
	const int oldCursor = menu->cursorItem;

	if (menu->cursorItem < 0)
	{
		menu->cursorItem = menu->itemCount - 1;
		wrapped = qtrue;
	}

	while (menu->cursorItem > -1)
	{
		menu->cursorItem--;
		if (menu->cursorItem < 0)
		{
			if (wrapped)
			{
				break;
			}
			wrapped = qtrue;
			menu->cursorItem = menu->itemCount - 1;
		}

		if (Item_SetFocus(menu->items[menu->cursorItem], DC->cursorx, DC->cursory))
		{
			Menu_HandleMouseMove(menu, menu->items[menu->cursorItem]->window.rect.x + 1,
				menu->items[menu->cursorItem]->window.rect.y + 1);
			return menu->items[menu->cursorItem];
		}
	}
	menu->cursorItem = oldCursor;
	return NULL;
}
#ifndef SP_GAME
qboolean Item_TextField_HandleKey(itemDef_t* item, int key);
static void Item_TextField_Paste(itemDef_t* item);
static void Leaving_EditField(itemDef_t* item);
#endif

/*
=================
Item_TextField_HandleKey
=================
*/
qboolean Item_TextField_HandleKey(itemDef_t* item, int key)
{
#ifdef SP_GAME
	const auto editPtr = static_cast<editFieldDef_t*>(item->typeData);

	if (item->cvar)
	{
		char buff[1024];
		itemDef_t* new_item = nullptr;
		memset(buff, 0, sizeof buff);
#else
	editFieldDef_t* editPtr = item->typeData.edit;

	if (item->cvar)
	{
		itemDef_t* new_item = NULL;
		char buff[2048] = { 0 };
		buff[0] = 0;
#endif
		DC->getCVarString(item->cvar, buff, sizeof buff);
		int len = strlen(buff);
		if (editPtr->maxChars && len > editPtr->maxChars)
		{
			len = editPtr->maxChars;
		}

		if (key & K_CHAR_FLAG)
		{
			key &= ~K_CHAR_FLAG;

#ifndef SP_GAME
#ifdef UI_BUILD
			if (key == 'v' - 'a' + 1) {	// ctrl-v is paste
				Item_TextField_Paste(item);
				return qtrue;
			}
#endif
#endif

			if (key == 'h' - 'a' + 1)
			{
				// ctrl-h is backspace
				if (item->cursorPos > 0)
				{
					memmove(&buff[item->cursorPos - 1], &buff[item->cursorPos], (size_t)(len) + 1 - item->cursorPos);
					item->cursorPos--;
					if (item->cursorPos < editPtr->paintOffset)
					{
						editPtr->paintOffset--;
					}
				}
				DC->setCVar(item->cvar, buff);
				return qtrue;
			}

			//
			// ignore any non printable chars
			//
			if (key < 32 || !item->cvar)
			{
				return qtrue;
			}

			if (item->type == ITEM_TYPE_NUMERICFIELD)
			{
				if (key < '0' || key > '9')
				{
					return qfalse;
				}
			}

			if (!DC->getOverstrikeMode())
			{
				if (len == MAX_EDITFIELD - 1 || editPtr->maxChars && len >= editPtr->maxChars)
				{
					return qtrue;
				}
				memmove(&buff[item->cursorPos + 1], &buff[item->cursorPos], (size_t)(len) + 1 - item->cursorPos);
			}
			else
			{
				if (editPtr->maxChars && item->cursorPos >= editPtr->maxChars)
				{
					return qtrue;
				}
			}

			buff[item->cursorPos] = key;

#ifndef SP_GAME
			//rww - nul-terminate!
			if (item->cursorPos + 1 < 2048)
			{
				buff[item->cursorPos + 1] = 0;
			}
			else
			{
				buff[item->cursorPos] = 0;
			}
#endif

			DC->setCVar(item->cvar, buff);

			if (item->cursorPos < len + 1)
			{
				item->cursorPos++;
				if (editPtr->maxPaintChars && item->cursorPos > editPtr->maxPaintChars)
				{
					editPtr->paintOffset++;
				}
			}
		}
		else
		{
			if (key == A_DELETE || key == A_KP_PERIOD)
			{
				if (item->cursorPos < len)
				{
					memmove(buff + item->cursorPos, buff + item->cursorPos + 1, (size_t)(len) - item->cursorPos);
					DC->setCVar(item->cvar, buff);
				}
				return qtrue;
			}

			if (key == A_CURSOR_RIGHT || key == A_KP_6)
			{
				if (editPtr->maxPaintChars && item->cursorPos >= editPtr->maxPaintChars && item->cursorPos < len)
				{
					item->cursorPos++;
					editPtr->paintOffset++;
					return qtrue;
				}

				if (item->cursorPos < len)
				{
					item->cursorPos++;
				}
				return qtrue;
			}

			if (key == A_CURSOR_LEFT || key == A_KP_4)
			{
				if (item->cursorPos > 0)
				{
					item->cursorPos--;
				}
				if (item->cursorPos < editPtr->paintOffset)
				{
					editPtr->paintOffset--;
				}
				return qtrue;
			}

			if (key == A_HOME || key == A_KP_7)
			{
				// || ( tolower(key) == 'a' && trap->Key_IsDown( K_CTRL ) ) ) {
				item->cursorPos = 0;
				editPtr->paintOffset = 0;
				return qtrue;
			}

			if (key == A_END || key == A_KP_1)
			{
				// ( tolower(key) == 'e' && trap->Key_IsDown( K_CTRL ) ) ) {
				item->cursorPos = len;
				if (item->cursorPos > editPtr->maxPaintChars)
				{
					editPtr->paintOffset = len - editPtr->maxPaintChars;
				}
				return qtrue;
			}

			if (key == A_INSERT || key == A_KP_0)
			{
#ifdef SP_GAME
				DC->setOverstrikeMode(static_cast<qboolean>(!DC->getOverstrikeMode()));
#else
				DC->setOverstrikeMode(!DC->getOverstrikeMode());
#endif
				return qtrue;
			}
		}

		if (key == A_TAB || key == A_CURSOR_DOWN || key == A_KP_2)
		{
#ifdef SP_GAME
			new_item = Menu_SetNextCursorItem(static_cast<menuDef_t*>(item->parent));
#else
			// switching fields so reset printed text of edit field
			Leaving_EditField(item);
			g_editingField = qfalse;
			new_item = Menu_SetNextCursorItem(item->parent);
#endif
			if (new_item && (new_item->type == ITEM_TYPE_EDITFIELD || new_item->type == ITEM_TYPE_NUMERICFIELD))
			{
				g_editItem = new_item;
#ifdef SP_GAME
			}
		}

		if (key == A_CURSOR_UP || key == A_KP_8)
		{
			new_item = Menu_SetPrevCursorItem(static_cast<menuDef_t*>(item->parent));
#else
				g_editingField = qtrue;
			}
		}

		if (key == A_CURSOR_UP || key == A_KP_8)
		{
			// switching fields so reset printed text of edit field
			Leaving_EditField(item);

			g_editingField = qfalse;
			new_item = Menu_SetPrevCursorItem(item->parent);
#endif
			if (new_item && (new_item->type == ITEM_TYPE_EDITFIELD || new_item->type == ITEM_TYPE_NUMERICFIELD))
			{
				g_editItem = new_item;
#ifdef SP_GAME
			}
		}

		if (key == A_ENTER || key == A_KP_ENTER || key == A_ESCAPE)
		{
#else
				g_editingField = qtrue;
			}
		}

		if (key == A_ENTER || key == A_KP_ENTER || key == A_ESCAPE || key == A_MOUSE1 &&
			!Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory))
		{
			DC->setOverstrikeMode(qfalse);
#endif
			return qfalse;
		}

		return qtrue;
	}
	return qfalse;
}

static void Scroll_TextScroll_AutoFunc(void* p)
{
#ifdef SP_GAME
	const auto si = static_cast<scrollInfo_t*>(p);
#else
	scrollInfo_t* si = p;
#endif

	if (DC->realTime > si->nextScrollTime)
	{
		// need to scroll which is done by simulating a click to the item
		// this is done a bit sideways as the autoscroll "knows" that the item is a listbox
		// so it calls it directly
		Item_TextScroll_HandleKey(si->item, si->scrollKey, qtrue, qfalse);
		si->nextScrollTime = DC->realTime + si->adjustValue;
	}

	if (DC->realTime > si->nextAdjustTime)
	{
		si->nextAdjustTime = DC->realTime + SCROLL_TIME_ADJUST;
		if (si->adjustValue > SCROLL_TIME_FLOOR)
		{
			si->adjustValue -= SCROLL_TIME_ADJUSTOFFSET;
		}
	}
}

static void Scroll_TextScroll_ThumbFunc(void* p)
{
#ifdef SP_GAME
	const auto si = static_cast<scrollInfo_t*>(p);

	const auto scrollPtr = static_cast<textScrollDef_t*>(si->item->typeData);

	if (DC->cursory != si->yStart)
	{
		rectDef_t r{};
#else
	scrollInfo_t* si = p;

	textScrollDef_t* scrollPtr = si->item->typeData.textscroll;

	if (DC->cursory != si->yStart)
	{
		rectDef_t r = { 0 };
#endif
		r.x = si->item->window.rect.x + si->item->window.rect.w - SCROLLBAR_SIZE - 1;
		r.y = si->item->window.rect.y + SCROLLBAR_SIZE + 1;
		r.h = si->item->window.rect.h - SCROLLBAR_SIZE * 2 - 2;
		r.w = SCROLLBAR_SIZE;
		const int max = Item_TextScroll_MaxScroll(si->item);
		//
		int pos = (DC->cursory - r.y - SCROLLBAR_SIZE / 2) * max / (r.h - SCROLLBAR_SIZE);
		if (pos < 0)
		{
			pos = 0;
		}
		else if (pos > max)
		{
			pos = max;
		}

		scrollPtr->startPos = pos;
		si->yStart = DC->cursory;
	}

	if (DC->realTime > si->nextScrollTime)
	{
		// need to scroll which is done by simulating a click to the item
		// this is done a bit sideways as the autoscroll "knows" that the item is a listbox
		// so it calls it directly
		Item_TextScroll_HandleKey(si->item, si->scrollKey, qtrue, qfalse);
		si->nextScrollTime = DC->realTime + si->adjustValue;
	}

	if (DC->realTime > si->nextAdjustTime)
	{
		si->nextAdjustTime = DC->realTime + SCROLL_TIME_ADJUST;
		if (si->adjustValue > SCROLL_TIME_FLOOR)
		{
			si->adjustValue -= SCROLL_TIME_ADJUSTOFFSET;
		}
	}
}

/*
=================
Menu_OverActiveItem
=================
*/
static qboolean Menu_OverActiveItem(menuDef_t* menu, const float x, const float y)
{
	if (menu && menu->window.flags & (WINDOW_VISIBLE | WINDOW_FORCED))
	{
		if (Rect_ContainsPoint(&menu->window.rect, x, y))
		{
			for (int i = 0; i < menu->itemCount; i++)
			{
				// turn off focus each item
				// menu->items[i].window.flags &= ~WINDOW_HASFOCUS;

				if (!(menu->items[i]->window.flags & (WINDOW_VISIBLE | WINDOW_FORCED)))
				{
					continue;
				}

				if (menu->items[i]->window.flags & WINDOW_DECORATION)
				{
					continue;
				}

				if (Rect_ContainsPoint(&menu->items[i]->window.rect, x, y))
				{
					const itemDef_t* overItem = menu->items[i];
					if (overItem->type == ITEM_TYPE_TEXT && overItem->text)
					{
						if (Rect_ContainsPoint(&overItem->window.rect, x, y))
						{
							return qtrue;
						}
						continue;
					}
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

/*
=================
Display_VisibleMenuCount
=================
*/
int Display_VisibleMenuCount()
{
	int count = 0;
	for (int i = 0; i < menuCount; i++)
	{
		if (Menus[i].window.flags & (WINDOW_FORCED | WINDOW_VISIBLE))
		{
			count++;
		}
	}
	return count;
}

/*
=================
Window_CloseCinematic
=================
*/
static void Window_CloseCinematic(windowDef_t* window)
{
	if (window->style == WINDOW_STYLE_CINEMATIC && window->cinematic >= 0)
	{
		DC->stopCinematic(window->cinematic);
		window->cinematic = -1;
	}
}

/*
=================
Menu_CloseCinematics
=================
*/
static void Menu_CloseCinematics(menuDef_t* menu)
{
	if (menu)
	{
		Window_CloseCinematic(&menu->window);
		for (int i = 0; i < menu->itemCount; i++)
		{
			Window_CloseCinematic(&menu->items[i]->window);
			if (menu->items[i]->type == ITEM_TYPE_OWNERDRAW)
			{
				DC->stopCinematic(0 - menu->items[i]->window.ownerDraw);
			}
		}
	}
}

/*
=================
Display_CloseCinematics
=================
*/
static void Display_CloseCinematics()
{
	for (int i = 0; i < menuCount; i++)
	{
		Menu_CloseCinematics(&Menus[i]);
	}
}
#ifndef SP_GAME
static void Menus_CloseOOB(menuDef_t* menu);
void Menu_HandleKey(menuDef_t* menu, int key, qboolean down);
#endif

/*
=================
Menus_HandleOOBClick
=================
*/
static void Menus_HandleOOBClick(menuDef_t* menu, const int key, const qboolean down)
{
	if (menu)
	{
		// basically the behaviour we are looking for is if there are windows in the stack.. see if
		// the cursor is within any of them.. if not close them otherwise activate them and pass the
		// key on.. force a mouse move to activate focus and script stuff
		if (down && menu->window.flags & WINDOW_OOB_CLICK)
		{
#ifdef SP_GAME
			Menu_RunCloseScript(menu);
			menu->window.flags &= ~(WINDOW_HASFOCUS | WINDOW_VISIBLE);
#else
			Menus_CloseOOB(menu);
#endif
		}

		for (int i = 0; i < menuCount; i++)
		{
			if (Menu_OverActiveItem(&Menus[i], DC->cursorx, DC->cursory))
			{
#ifdef SP_GAME
				Menu_RunCloseScript(menu);
				menu->window.flags &= ~(WINDOW_HASFOCUS | WINDOW_VISIBLE);
#else
				Menus_CloseOOB(menu);
#endif
				//	Menus_Activate(&Menus[i]);
				Menu_HandleMouseMove(&Menus[i], DC->cursorx, DC->cursory);
				Menu_HandleKey(&Menus[i], key, down);
			}
		}

		if (Display_VisibleMenuCount() == 0)
		{
			if (DC->Pause)
			{
				DC->Pause(qfalse);
			}
		}
		Display_CloseCinematics();
	}
}

/*
=================
Item_StopCapture
=================
*/
static void Item_StopCapture(itemDef_t* item)
{}

#ifndef SP_GAME
static qboolean Item_OwnerDraw_HandleKey(itemDef_t* item, const int key)
{
	if (item && DC->ownerDrawHandleKey)
	{
		// yep this is an ugly hack
		if (key == A_MOUSE1 || key == A_MOUSE2)
		{
			switch (item->window.ownerDraw)
			{
			case UI_FORCE_SIDE:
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
				if (!Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory))
				{
					return qfalse;
				}
				break;
			default:;
			}
		}

		return DC->ownerDrawHandleKey(item->window.ownerDraw, item->window.ownerDrawFlags, &item->special, key);
	}
	return qfalse;
}
#endif

/*
=================
Item_ListBox_HandleKey
=================
*/
static qboolean Item_ListBox_HandleKey(itemDef_t* item, const int key, qboolean down, const qboolean force)
{
#ifdef SP_GAME
	const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
	listBoxDef_t* listPtr = item->typeData.listbox;
#endif
	const int count = DC->feederCount(item->special);
	if (force || Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && item->window.flags &
		WINDOW_HASFOCUS)
	{
		int viewmax = 0;
		const int max = Item_ListBox_MaxScroll(item);
		if (item->window.flags & WINDOW_HORIZONTAL)
		{
			viewmax = item->window.rect.w / listPtr->elementWidth;
			if (key == A_CURSOR_LEFT || key == A_KP_4)
			{
				if (!listPtr->notselectable)
				{
					listPtr->cursorPos--;
					if (listPtr->cursorPos < 0)
					{
						listPtr->cursorPos = 0;
#ifndef SP_GAME
						return qfalse;
#endif
					}
					if (listPtr->cursorPos < listPtr->startPos)
					{
						listPtr->startPos = listPtr->cursorPos;
#ifndef SP_GAME
						return qfalse;
#endif
					}
					if (listPtr->cursorPos >= listPtr->startPos + viewmax)
					{
						listPtr->startPos = listPtr->cursorPos - viewmax + 1;
					}
					item->cursorPos = listPtr->cursorPos;

#ifdef SP_GAME
					DC->feederSelection(item->special, item->cursorPos, item);
				}
				else
				{
					listPtr->startPos--;
					if (listPtr->startPos < 0)
					{
						listPtr->startPos = 0;
					}
#else
					DC->feederSelection(item->special, item->cursorPos, NULL);
				}
				else
				{
					listPtr->startPos--;
					if (listPtr->startPos < 0)
						listPtr->startPos = 0;
#endif
				}
				return qtrue;
			}
			if (key == A_CURSOR_RIGHT || key == A_KP_6)
			{
				if (!listPtr->notselectable)
				{
					listPtr->cursorPos++;

					if (listPtr->cursorPos < listPtr->startPos)
					{
						listPtr->startPos = listPtr->cursorPos;
#ifndef SP_GAME
						return qfalse;
#endif
					}
					if (listPtr->cursorPos >= count)
					{
						listPtr->cursorPos = count - 1;
#ifndef SP_GAME
						return qfalse;
#endif
					}
					if (listPtr->cursorPos >= listPtr->startPos + viewmax)
					{
						listPtr->startPos = listPtr->cursorPos - viewmax + 1;
					}
					item->cursorPos = listPtr->cursorPos;

#ifdef SP_GAME
					DC->feederSelection(item->special, item->cursorPos, item);
				}
				else
				{
					listPtr->startPos++;

					if (listPtr->startPos >= count)
					{
						listPtr->startPos = count - 1;
					}
				}
				return qtrue;
			}
		}
		else
		{
#else
					DC->feederSelection(item->special, item->cursorPos, NULL);
				}
				else
				{
					listPtr->startPos++;
					if (listPtr->startPos >= count)
						listPtr->startPos = count - 1;
				}
				return qtrue;
			}
		}
		// Vertical scroll
		else
		{
			// Multiple rows and columns (since it's more than twice as wide as an element)
			if (item->window.rect.w > listPtr->elementWidth * 2 && listPtr->elementStyle == LISTBOX_IMAGE)
			{
				viewmax = item->window.rect.w / listPtr->elementWidth;
			}
			else
			{
#endif
			viewmax = item->window.rect.h / listPtr->elementHeight;
#ifndef SP_GAME
			}
#endif
			if (key == A_CURSOR_UP || key == A_KP_8)
			{
				if (!listPtr->notselectable)
				{
					listPtr->cursorPos--;

					if (listPtr->cursorPos < 0)
					{
						listPtr->cursorPos = 0;
#ifndef SP_GAME
						return qfalse;
#endif
					}
					if (listPtr->cursorPos < listPtr->startPos)
					{
						listPtr->startPos = listPtr->cursorPos;
#ifndef SP_GAME
						return qfalse;
#endif
					}
					if (listPtr->cursorPos >= listPtr->startPos + viewmax)
					{
						listPtr->startPos = listPtr->cursorPos - viewmax + 1;
					}
					item->cursorPos = listPtr->cursorPos;

#ifdef SP_GAME
					DC->feederSelection(item->special, item->cursorPos, item);
				}
				else
				{
					listPtr->startPos--;

					if (listPtr->startPos < 0)
					{
						listPtr->startPos = 0;
					}
#else
					DC->feederSelection(item->special, item->cursorPos, NULL);
				}
				else
				{
					listPtr->startPos--;
					if (listPtr->startPos < 0)
						listPtr->startPos = 0;
#endif
				}
				return qtrue;
			}
			if (key == A_CURSOR_DOWN || key == A_KP_2)
			{
				if (!listPtr->notselectable)
				{
					listPtr->cursorPos++;
					if (listPtr->cursorPos < listPtr->startPos)
					{
						listPtr->startPos = listPtr->cursorPos;
#ifndef SP_GAME
						return qfalse;
#endif
					}
					if (listPtr->cursorPos >= count)
					{
						listPtr->cursorPos = count - 1;
#ifndef SP_GAME
						return qfalse;
#endif
					}
					if (listPtr->cursorPos >= listPtr->startPos + viewmax)
					{
						listPtr->startPos = listPtr->cursorPos - viewmax + 1;
					}
					item->cursorPos = listPtr->cursorPos;

#ifdef SP_GAME
					DC->feederSelection(item->special, item->cursorPos, item);
				}
				else
				{
					listPtr->startPos++;

					if (listPtr->startPos > max)
					{
						listPtr->startPos = max;
					}
				}
				return qtrue;
			}

			//Raz: Added
			if (key == A_MWHEELUP)
			{
				listPtr->startPos -= static_cast<int>(item->special) == FEEDER_Q3HEADS ? viewmax : 1;
#else
					DC->feederSelection(item->special, item->cursorPos, NULL);
				}
				else
				{
					listPtr->startPos++;
					if (listPtr->startPos > max)
						listPtr->startPos = max;
				}
				return qtrue;
			}

			if (key == A_MWHEELUP)
			{
				int countup = trap->Key_IsDown(A_CTRL) ? 5 : 1;
				listPtr->startPos -= (int)item->special == FEEDER_Q3HEADS ? viewmax : countup;
#endif
				if (listPtr->startPos < 0)
				{
					listPtr->startPos = 0;
					Display_MouseMove(NULL, DC->cursorx, DC->cursory);
					return qfalse;
				}
				Display_MouseMove(NULL, DC->cursorx, DC->cursory);
				return qtrue;
			}
			if (key == A_MWHEELDOWN)
			{
#ifdef SP_GAME
				listPtr->startPos += static_cast<int>(item->special) == FEEDER_Q3HEADS ? viewmax : 1;
#else
				int countdown = trap->Key_IsDown(A_CTRL) ? 5 : 1;
				listPtr->startPos += (int)item->special == FEEDER_Q3HEADS ? viewmax : countdown;
#endif
				if (listPtr->startPos > max)
				{
					listPtr->startPos = max;
					Display_MouseMove(NULL, DC->cursorx, DC->cursory);
					return qfalse;
				}
				Display_MouseMove(NULL, DC->cursorx, DC->cursory);
				return qtrue;
			}
		}
		// mouse hit
		if (key == A_MOUSE1 || key == A_MOUSE2)
		{
			if (item->window.flags & WINDOW_LB_LEFTARROW)
			{
				listPtr->startPos--;
				if (listPtr->startPos < 0)
				{
					listPtr->startPos = 0;
				}
			}
			else if (item->window.flags & WINDOW_LB_RIGHTARROW)
			{
				// one down
				listPtr->startPos++;
				if (listPtr->startPos > max)
				{
					listPtr->startPos = max;
				}
			}
			else if (item->window.flags & WINDOW_LB_PGUP)
			{
				// page up
				listPtr->startPos -= viewmax;
				if (listPtr->startPos < 0)
				{
					listPtr->startPos = 0;
				}
			}
			else if (item->window.flags & WINDOW_LB_PGDN)
			{
				// page down
				listPtr->startPos += viewmax;
				if (listPtr->startPos > max)
				{
					listPtr->startPos = max;
				}
			}
			else if (item->window.flags & WINDOW_LB_THUMB)
			{
				// Display_SetCaptureItem(item);
			}
			else
			{
				// select an item
				if (DC->realTime < lastListBoxClickTime && listPtr->doubleClick)
				{
					Item_RunScript(item, listPtr->doubleClick);
				}
				lastListBoxClickTime = DC->realTime + DOUBLE_CLICK_DELAY;
#ifdef SP_GAME
				item->cursorPos = listPtr->cursorPos;
				DC->feederSelection(item->special, item->cursorPos, item);
#else
				//				if (item->cursorPos != listPtr->cursorPos)
				{
					const int prePos = item->cursorPos;

					item->cursorPos = listPtr->cursorPos;

					if (!DC->feederSelection(item->special, item->cursorPos, item))
					{
						item->cursorPos = listPtr->cursorPos = prePos;
					}
				}
#endif
			}
			return qtrue;
		}
		if (key == A_HOME || key == A_KP_7)
		{
			// home
			listPtr->startPos = 0;
			return qtrue;
		}
		if (key == A_END || key == A_KP_1)
		{
			// end
			listPtr->startPos = max;
			return qtrue;
		}
		if (key == A_PAGE_UP || key == A_KP_9)
		{
			// page up
			if (!listPtr->notselectable)
			{
				listPtr->cursorPos -= viewmax;
				if (listPtr->cursorPos < 0)
				{
					listPtr->cursorPos = 0;
				}
				if (listPtr->cursorPos < listPtr->startPos)
				{
					listPtr->startPos = listPtr->cursorPos;
				}
				if (listPtr->cursorPos >= listPtr->startPos + viewmax)
				{
					listPtr->startPos = listPtr->cursorPos - viewmax + 1;
				}
				item->cursorPos = listPtr->cursorPos;
#ifdef SP_GAME
				DC->feederSelection(item->special, item->cursorPos, item);
#else
				DC->feederSelection(item->special, item->cursorPos, NULL);
#endif
			}
			else
			{
				listPtr->startPos -= viewmax;
				if (listPtr->startPos < 0)
				{
					listPtr->startPos = 0;
				}
			}
			return qtrue;
		}
		if (key == A_PAGE_DOWN || key == A_KP_3)
		{
			// page down
			if (!listPtr->notselectable)
			{
				listPtr->cursorPos += viewmax;
				if (listPtr->cursorPos < listPtr->startPos)
				{
					listPtr->startPos = listPtr->cursorPos;
				}
				if (listPtr->cursorPos >= count)
				{
					listPtr->cursorPos = count - 1;
				}
				if (listPtr->cursorPos >= listPtr->startPos + viewmax)
				{
					listPtr->startPos = listPtr->cursorPos - viewmax + 1;
				}
				item->cursorPos = listPtr->cursorPos;
#ifdef SP_GAME
				DC->feederSelection(item->special, item->cursorPos, item);
#else
				DC->feederSelection(item->special, item->cursorPos, NULL);
#endif
			}
			else
			{
				listPtr->startPos += viewmax;
				if (listPtr->startPos > max)
				{
					listPtr->startPos = max;
				}
			}
			return qtrue;
		}
	}
	return qfalse;
}

#ifndef SP_GAME
// Leaving an edit field so reset it so it prints from the beginning.
static void Leaving_EditField(itemDef_t* item)
{
	// switching fields so reset printed text of edit field
	if (g_editingField == qtrue && item->type == ITEM_TYPE_EDITFIELD)
	{
		editFieldDef_t* editPtr = item->typeData.edit;
		if (editPtr)
		{
			editPtr->paintOffset = 0;
		}
	}
}

#ifdef UI_BUILD
qboolean Item_TextField_HandleKey(itemDef_t* item, int key);
static void Item_TextField_Paste(itemDef_t* item) {
	char	buff[2048] = { 0 };

	trap->GetClipboardData(buff, sizeof buff);

	if (!*buff) {
		return;
	}

	// send as if typed, so insert / overstrike works properly
	const int pasteLen = strlen(buff);
	for (int i = 0; i < pasteLen; i++) {
		Item_TextField_HandleKey(item, buff[i] | K_CHAR_FLAG);
	}
}
#endif
#endif

/*
=================
Scroll_ListBox_AutoFunc
=================
*/
static void Scroll_ListBox_AutoFunc(void* p)
{
#ifdef SP_GAME
	const auto si = static_cast<scrollInfo_t*>(p);
#else
	scrollInfo_t* si = p;
#endif
	if (DC->realTime > si->nextScrollTime)
	{
		// need to scroll which is done by simulating a click to the item
		// this is done a bit sideways as the autoscroll "knows" that the item is a listbox
		// so it calls it directly
		Item_ListBox_HandleKey(si->item, si->scrollKey, qtrue, qfalse);
		si->nextScrollTime = DC->realTime + si->adjustValue;
	}

	if (DC->realTime > si->nextAdjustTime)
	{
		si->nextAdjustTime = DC->realTime + SCROLL_TIME_ADJUST;
		if (si->adjustValue > SCROLL_TIME_FLOOR)
		{
			si->adjustValue -= SCROLL_TIME_ADJUSTOFFSET;
		}
	}
}

/*
=================
Scroll_ListBox_ThumbFunc
=================
*/
static void Scroll_ListBox_ThumbFunc(void* p)
{
#ifdef SP_GAME
	const auto si = static_cast<scrollInfo_t*>(p);
	rectDef_t r{};
	int pos = 0, max = 0;

	const auto listPtr = static_cast<listBoxDef_t*>(si->item->typeData);
#else
	scrollInfo_t* si = p;
	rectDef_t r = { 0 };
	int pos = 0, max = 0;

	listBoxDef_t* listPtr = si->item->typeData.listbox;
#endif
	if (si->item->window.flags & WINDOW_HORIZONTAL)
	{
		if (DC->cursorx == si->xStart)
		{
			return;
		}
		r.x = si->item->window.rect.x + SCROLLBAR_SIZE + 1;
		r.y = si->item->window.rect.y + si->item->window.rect.h - SCROLLBAR_SIZE - 1;
		r.h = SCROLLBAR_SIZE;
		r.w = si->item->window.rect.w - SCROLLBAR_SIZE * 2 - 2;
		max = Item_ListBox_MaxScroll(si->item);
		//
		pos = (DC->cursorx - r.x - SCROLLBAR_SIZE / 2) * max / (r.w - SCROLLBAR_SIZE);
		if (pos < 0)
		{
			pos = 0;
		}
		else if (pos > max)
		{
			pos = max;
		}
		listPtr->startPos = pos;
		si->xStart = DC->cursorx;
	}
	else if (DC->cursory != si->yStart)
	{
		r.x = si->item->window.rect.x + si->item->window.rect.w - SCROLLBAR_SIZE - 1;
		r.y = si->item->window.rect.y + SCROLLBAR_SIZE + 1;
		r.h = si->item->window.rect.h - SCROLLBAR_SIZE * 2 - 2;
		r.w = SCROLLBAR_SIZE;
		max = Item_ListBox_MaxScroll(si->item);

#ifndef SP_GAME
		// Multiple rows and columns (since it's more than twice as wide as an element)
		if (si->item->window.rect.w > listPtr->elementWidth * 2 && listPtr->elementStyle == LISTBOX_IMAGE)
		{
			const int rowLength = si->item->window.rect.w / listPtr->elementWidth;
			const int rowMax = max / rowLength;

			pos = (DC->cursory - r.y - SCROLLBAR_SIZE / 2) * rowMax / (r.h - SCROLLBAR_SIZE);
			pos *= rowLength;
		}
		else
		{
#endif
		//
		pos = (DC->cursory - r.y - SCROLLBAR_SIZE / 2) * max / (r.h - SCROLLBAR_SIZE);
#ifndef SP_GAME
		}
#endif
		if (pos < 0)
		{
			pos = 0;
		}
		else if (pos > max)
		{
			pos = max;
		}
		listPtr->startPos = pos;
		si->yStart = DC->cursory;
	}

	if (DC->realTime > si->nextScrollTime)
	{
		// need to scroll which is done by simulating a click to the item
		// this is done a bit sideways as the autoscroll "knows" that the item is a listbox
		// so it calls it directly
		Item_ListBox_HandleKey(si->item, si->scrollKey, qtrue, qfalse);
		si->nextScrollTime = DC->realTime + si->adjustValue;
	}

	if (DC->realTime > si->nextAdjustTime)
	{
		si->nextAdjustTime = DC->realTime + SCROLL_TIME_ADJUST;
		if (si->adjustValue > SCROLL_TIME_FLOOR)
		{
			si->adjustValue -= SCROLL_TIME_ADJUSTOFFSET;
		}
	}
}

/*
=================
Item_Slider_OverSlider
=================
*/
static int Item_Slider_OverSlider(itemDef_t* item, const float x, const float y)
{
#ifdef SP_GAME
	rectDef_t r{};
#else
	rectDef_t r = { 0 };
#endif

	r.x = Item_Slider_ThumbPosition(item) - SLIDER_THUMB_WIDTH / 2;
	r.y = item->window.rect.y - 2;
	r.w = SLIDER_THUMB_WIDTH;
	r.h = SLIDER_THUMB_HEIGHT;

	if (Rect_ContainsPoint(&r, x, y))
	{
		return WINDOW_LB_THUMB;
	}
	return 0;
}

/*
=================
Scroll_Slider_ThumbFunc
=================
*/
static void Scroll_Slider_ThumbFunc(void* p)
{
	float x = 0.0f;
#ifdef SP_GAME
	const scrollInfo_t* si = static_cast<scrollInfo_t*>(p);
	const editFieldDef_t* editDef = static_cast<editFieldDef_s*>(si->item->typeData);
#else
	const scrollInfo_t* si = p;
	const editFieldDef_t* editDef = si->item->typeData.edit;
#endif

	if (si->item->text)
	{
		x = si->item->textRect.x + si->item->textRect.w + 8;
	}
	else
	{
		x = si->item->window.rect.x;
	}

	float cursorx = DC->cursorx;

	if (cursorx < x)
	{
		cursorx = x;
	}
	else if (cursorx > x + SLIDER_WIDTH)
	{
		cursorx = x + SLIDER_WIDTH;
	}
	float value = cursorx - x;
	value /= SLIDER_WIDTH;
	value *= editDef->maxVal - editDef->minVal;
	value += editDef->minVal;

	if (si->item->type == ITEM_TYPE_INTSLIDER)
	{
		DC->setCVar(si->item->cvar, va("%i", (int)(value)));
	}
	else
	{
		DC->setCVar(si->item->cvar, va("%f", value));
	}
}

/*
 =================
 Scroll_Rotate_ThumbFunc
 =================
 */
static void Scroll_Rotate_ThumbFunc(void* p)
{
	//This maps a scroll to a rotation. That rotation is then added to the current cvar value.
	//It reads off editDef->range to give the correct angle range for the item area.
	float start = 0.0f, size = 0.0f, cursorpos = 0.0f, cursorpos_old = 0.0f;
#ifdef SP_GAME
	const scrollInfo_t* si = static_cast<scrollInfo_t*>(p);
	const editFieldDef_t* editDef = static_cast<editFieldDef_s*>(si->item->typeData);

	const auto useYAxis = static_cast<qboolean>(si->item->flags & ITF_ISANYSABER && !(si->item->flags & ITF_ISCHARACTER));
#else
	const scrollInfo_t* si = p;
	const editFieldDef_t* editDef = si->item->typeData.edit;

	qboolean useYAxis = (qboolean)(si->item->flags & ITF_ISANYSABER && !(si->item->flags & ITF_ISCHARACTER));
#endif

	if (useYAxis)
	{
		start = si->item->window.rect.y;
		size = si->item->window.rect.h;

		cursorpos = DC->cursory;
		cursorpos_old = si->yStart;
	}
	else
	{
		start = si->item->window.rect.x;
		size = si->item->window.rect.w;

		cursorpos = DC->cursorx;
		cursorpos_old = si->xStart;
	}

	if (cursorpos < start)
	{
		cursorpos = start;
	}
	else if (cursorpos > start + size)
	{
		cursorpos = start + size;
	}
	//moving across the whole model area should allow for 720 degree rotation
#ifdef SP_GAME
	const float angleDiff = editDef->range * (cursorpos - cursorpos_old) / size;
	const int intValue = static_cast<int>(si->adjustValue + angleDiff) % 360;
#else
	float angleDiff = (editDef->range) * (cursorpos - cursorpos_old) / size;
	int intValue = (int)(si->adjustValue + angleDiff) % 360;
#endif
	DC->setCVar(si->item->cvar, va("%d", intValue));
}

/*
=================
Item_StartCapture
=================
*/
static void Item_StartCapture(itemDef_t* item, const int key)
{
	int flags = 0;
	switch (item->type)
	{
	case ITEM_TYPE_EDITFIELD:
	case ITEM_TYPE_NUMERICFIELD:

	case ITEM_TYPE_LISTBOX:
	{
		flags = Item_ListBox_OverLB(item, DC->cursorx, DC->cursory);
		if (flags & (WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW))
		{
			scrollInfo.nextScrollTime = DC->realTime + SCROLL_TIME_START;
			scrollInfo.nextAdjustTime = DC->realTime + SCROLL_TIME_ADJUST;
			scrollInfo.adjustValue = SCROLL_TIME_START;
			scrollInfo.scrollKey = key;
			scrollInfo.scrollDir = flags & WINDOW_LB_LEFTARROW ? qtrue : qfalse;
			scrollInfo.item = item;
			captureData = &scrollInfo;
			captureFunc = &Scroll_ListBox_AutoFunc;
			itemCapture = item;
		}
		else if (flags & WINDOW_LB_THUMB)
		{
			scrollInfo.scrollKey = key;
			scrollInfo.item = item;
			scrollInfo.xStart = DC->cursorx;
			scrollInfo.yStart = DC->cursory;
			captureData = &scrollInfo;
			captureFunc = &Scroll_ListBox_ThumbFunc;
			itemCapture = item;
		}
		break;
	}

	case ITEM_TYPE_TEXTSCROLL:
		flags = Item_TextScroll_OverLB(item, DC->cursorx, DC->cursory);
		if (flags & (WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW))
		{
			scrollInfo.nextScrollTime = DC->realTime + SCROLL_TIME_START;
			scrollInfo.nextAdjustTime = DC->realTime + SCROLL_TIME_ADJUST;
			scrollInfo.adjustValue = SCROLL_TIME_START;
			scrollInfo.scrollKey = key;
			scrollInfo.scrollDir = flags & WINDOW_LB_LEFTARROW ? qtrue : qfalse;
			scrollInfo.item = item;
			captureData = &scrollInfo;
			captureFunc = &Scroll_TextScroll_AutoFunc;
			itemCapture = item;
		}
		else if (flags & WINDOW_LB_THUMB)
		{
			scrollInfo.scrollKey = key;
			scrollInfo.item = item;
			scrollInfo.xStart = DC->cursorx;
			scrollInfo.yStart = DC->cursory;
			captureData = &scrollInfo;
			captureFunc = &Scroll_TextScroll_ThumbFunc;
			itemCapture = item;
		}
		break;

	case ITEM_TYPE_SLIDER:
	case ITEM_TYPE_INTSLIDER:
	{
		flags = Item_Slider_OverSlider(item, DC->cursorx, DC->cursory);
		if (flags & WINDOW_LB_THUMB)
		{
			scrollInfo.scrollKey = key;
			scrollInfo.item = item;
			scrollInfo.xStart = DC->cursorx;
			scrollInfo.yStart = DC->cursory;
			captureData = &scrollInfo;
			captureFunc = &Scroll_Slider_ThumbFunc;
			itemCapture = item;
		}
		break;
	}

	case ITEM_TYPE_SLIDER_ROTATE:
	{
		if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory))
		{
			scrollInfo.scrollKey = key;
			scrollInfo.item = item;
			scrollInfo.xStart = DC->cursorx;
			scrollInfo.yStart = DC->cursory;
			scrollInfo.adjustValue = DC->getCVarValue(item->cvar);
			captureData = &scrollInfo;
			captureFunc = &Scroll_Rotate_ThumbFunc;
			itemCapture = item;
		}
		break;
	}
	default:;
	}
}

/*
=================
Item_YesNo_HandleKey
=================
*/
static qboolean Item_YesNo_HandleKey(itemDef_t* item, const int key)
{
	if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && item->window.flags & WINDOW_HASFOCUS && item
		->cvar)
	{
		if (key == A_MOUSE1 || key == A_ENTER || key == A_MOUSE2 || key == A_MOUSE3)
		{
			DC->setCVar(item->cvar, va("%i", !DC->getCVarValue(item->cvar)));
			return qtrue;
		}
	}

	return qfalse;
}

#ifdef SP_GAME
/*
=================
Item_Multi_FindCvarByValue
=================
*/
static int Item_Multi_FindCvarByValue(const itemDef_t* item)
{
	const multiDef_t* multiPtr = static_cast<multiDef_t*>(item->typeData);
	if (multiPtr)
	{
		float value = 0;
		char buff[1024];
#else
static int Item_Multi_FindCvarByValue(itemDef_t* item)
{
	const multiDef_t* multiPtr = item->typeData.multi;
	if (multiPtr)
	{
		float value = 0;
		char buff[2048] = { 0 };
#endif
		if (multiPtr->strDef)
		{
			DC->getCVarString(item->cvar, buff, sizeof buff);
		}
		else
		{
			value = DC->getCVarValue(item->cvar);
		}
		for (int i = 0; i < multiPtr->count; i++)
		{
			if (multiPtr->strDef)
			{
				if (Q_stricmp(buff, multiPtr->cvarStr[i]) == 0)
				{
					return i;
				}
			}
			else
			{
				if (multiPtr->cvarValue[i] == value)
				{
					return i;
				}
			}
		}
	}
	return 0;
}

#ifdef SP_GAME
/*
=================
Item_Multi_CountSettings
=================
*/
static int Item_Multi_CountSettings(const itemDef_t* item)
{
	const multiDef_t* multiPtr = static_cast<multiDef_t*>(item->typeData);
#else
static int Item_Multi_CountSettings(itemDef_t* item)
{
	const multiDef_t* multiPtr = item->typeData.multi;
#endif
	if (multiPtr == NULL)
	{
		return 0;
	}
	return multiPtr->count;
}

#ifdef SP_GAME
/*
=================
Item_OwnerDraw_HandleKey
=================
*/
static qboolean Item_OwnerDraw_HandleKey(itemDef_t* item, const int key)
{
	if (item && DC->ownerDrawHandleKey)
	{
		return DC->ownerDrawHandleKey(item->window.ownerDraw, item->window.ownerDrawFlags, &item->special, key);
	}
	return qfalse;
}

/*
=================
Item_Text_HandleKey
=================
*/
static qboolean Item_Text_HandleKey(itemDef_t* item, const int key)
{
	if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && item->window.flags & WINDOW_AUTOWRAPPED)

	{
		if (key == A_MOUSE1 || key == A_ENTER || key == A_MOUSE2 || key == A_MOUSE3)
		{
			if (key == A_MOUSE2)
			{
				item->cursorPos--;
				if (item->cursorPos < 0)
				{
					item->cursorPos = 0;
				}
			}
			else if (item->special)
			{
				item->cursorPos++;
				if (item->cursorPos >= item->value)
				{
					item->cursorPos = 0;
				}
			}
			return qtrue;
		}
	}

	return qfalse;
}
#endif

/*
=================
Item_Multi_HandleKey
=================
*/
static qboolean Item_Multi_HandleKey(itemDef_t* item, const int key)
{
#ifdef SP_GAME
	const multiDef_t* multiPtr = static_cast<multiDef_t*>(item->typeData);
#else
	const multiDef_t* multiPtr = item->typeData.multi;
#endif
	if (multiPtr)
	{
		if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && item->window.flags & WINDOW_HASFOCUS)
		{
			//Raz: Scroll on multi buttons!
			if (key == A_MOUSE1 || key == A_ENTER || key == A_MOUSE2 || key == A_MOUSE3 || key == A_MWHEELDOWN || key ==
				A_MWHEELUP)
				//if (key == A_MOUSE1 || key == A_ENTER || key == A_MOUSE2 || key == A_MOUSE3)
			{
#ifdef SP_GAME
				if (item->cvar)
				{
#endif
					int current = Item_Multi_FindCvarByValue(item);
					const int max = Item_Multi_CountSettings(item);

#ifdef SP_GAME
					if (key == A_MOUSE2 || key == A_MWHEELDOWN)
					{
#else
				if (key == A_MOUSE2 || key == A_CURSOR_LEFT || key == A_MWHEELDOWN) // Xbox uses CURSOR_LEFT
					//	if (key == A_MOUSE2 || key == A_CURSOR_LEFT)	// Xbox uses CURSOR_LEFT
				{
#endif
						current--;
						if (current < 0)
						{
							current = max - 1;
						}
					}
					else
					{
						current++;
						if (current >= max)
						{
							current = 0;
						}
					}

					if (multiPtr->strDef)
					{
						DC->setCVar(item->cvar, multiPtr->cvarStr[current]);
					}
					else
					{
						const float value = multiPtr->cvarValue[current];
#ifdef SP_GAME
						if (static_cast<float>(static_cast<int>(value)) == value)
						{
#else
					if ((float)(int)value == value)
					{
#endif
							DC->setCVar(item->cvar, va("%i", (int)(value)));
						}
						else
						{
							DC->setCVar(item->cvar, va("%f", value));
						}
					}
					if (item->special)
					{
						//its a feeder?
						DC->feederSelection(item->special, current, item);
					}
#ifdef SP_GAME
				}
				else
				{
					const int max = Item_Multi_CountSettings(item);

					if (key == A_MOUSE2 || key == A_MWHEELDOWN)
					{
						item->value--;
						if (item->value < 0)
						{
							item->value = max;
						}
					}
					else
					{
						item->value++;
						if (item->value >= max)
						{
							item->value = 0;
						}
					}
					if (item->special)
					{
						//its a feeder?
						DC->feederSelection(item->special, item->value, item);
					}
				}
#endif

				return qtrue;
			}
		}
	}
	return qfalse;
}

/*
=================
Item_Slider_HandleKey
=================
*/
static qboolean Item_Slider_HandleKey(itemDef_t* item, const int key, qboolean down)
{
	if (item->window.flags & WINDOW_HASFOCUS && item->cvar && Rect_ContainsPoint(
		&item->window.rect, DC->cursorx, DC->cursory))
	{
		if (key == A_MOUSE1 || key == A_ENTER || key == A_MOUSE2 || key == A_MOUSE3)
		{
#ifdef SP_GAME
			const editFieldDef_t* editDef = static_cast<editFieldDef_s*>(item->typeData);
			if (editDef)
			{
				float x = 0.0f;
				rectDef_t testRect;
				constexpr float width = SLIDER_WIDTH;
#else
			const editFieldDef_t* editDef = item->typeData.edit;
			if (editDef)
			{
				float x = 0.0f;
				rectDef_t testRect = { 0 };
#endif
				if (item->text)
				{
					x = item->textRect.x + item->textRect.w + 8;
				}
				else
				{
					x = item->window.rect.x;
				}

				testRect = item->window.rect;
				testRect.x = x;
				float value = (float)(SLIDER_THUMB_WIDTH) / 2;
				testRect.x -= value;
				testRect.w = SLIDER_WIDTH + (float)(SLIDER_THUMB_WIDTH) / 2;
				if (Rect_ContainsPoint(&testRect, DC->cursorx, DC->cursory))
				{
#ifndef SP_GAME
					const float width = SLIDER_WIDTH;
#endif
					const float work = DC->cursorx - x;
					value = work / width;
					value *= editDef->maxVal - editDef->minVal;
					value += editDef->minVal;

					if (item->type == ITEM_TYPE_INTSLIDER)
					{
						DC->setCVar(item->cvar, va("%i", (int)(value)));
					}
					else
					{
						DC->setCVar(item->cvar, va("%f", value));
					}
					return qtrue;
				}
			}
		}
	}

	return qfalse;
}

#ifndef SP_GAME
/*
=================
Item_Slider_HandleKey_Rotate
=================
*/
static qboolean Item_Slider_HandleKey_Rotate(itemDef_t* item, int key, qboolean down)
{
	if (item->window.flags & WINDOW_HASFOCUS && item->cvar && Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory))
	{
		if (key == A_MWHEELUP || key == A_MWHEELDOWN)
		{
			const editFieldDef_t* editDef = item->typeData.edit;

			if (editDef)
			{
				int intValue = 0;
				float angleDiff = 0.0f;
				float curAngle = DC->getCVarValue(item->cvar);
				if (key == A_MWHEELDOWN)
					angleDiff = -editDef->range / 18.0f; //seems a decent step?
				else if (key == A_MWHEELUP)
					angleDiff = editDef->range / 18.0f;
				intValue = (int)(angleDiff + curAngle) % 360;
				DC->setCVar(item->cvar, va("%d", intValue));
				return qtrue;
			}
		}
	}
	return qfalse;
}
#endif

/*
=================
Item_HandleKey
=================
*/
static qboolean Item_HandleKey(itemDef_t* item, const int key, const qboolean down)
{
	if (itemCapture)
	{
		Item_StopCapture(itemCapture);
		itemCapture = NULL;
#ifdef SP_GAME
		captureFunc = nullptr;
#else
		captureFunc = 0;
#endif
		captureData = NULL;
	}
	else
	{
		if (down && (key == A_MOUSE1 || key == A_MOUSE2 || key == A_MOUSE3))
		{
			Item_StartCapture(item, key);
		}
	}

	if (!down)
	{
		return qfalse;
	}

	switch (item->type)
	{
	case ITEM_TYPE_BUTTON:
		return qfalse;
	case ITEM_TYPE_RADIOBUTTON:
		return qfalse;
	case ITEM_TYPE_CHECKBOX:
		return qfalse;
	case ITEM_TYPE_EDITFIELD:
	case ITEM_TYPE_NUMERICFIELD:
#ifndef SP_GAME
		if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER)
		{
			editFieldDef_t* editPtr = item->typeData.edit;

			if (item->cvar && editPtr)
			{
				editPtr->paintOffset = 0;
			}

			//return Item_TextField_HandleKey(item, key);
		}
#endif
		//return Item_TextField_HandleKey(item, key);
		return qfalse;
	case ITEM_TYPE_COMBO:
		return qfalse;
	case ITEM_TYPE_LISTBOX:
		return Item_ListBox_HandleKey(item, key, down, qfalse);
	case ITEM_TYPE_TEXTSCROLL:
		return Item_TextScroll_HandleKey(item, key, down, qfalse);
	case ITEM_TYPE_YESNO:
		return Item_YesNo_HandleKey(item, key);
	case ITEM_TYPE_MULTI:
		return Item_Multi_HandleKey(item, key);
	case ITEM_TYPE_OWNERDRAW:
		return Item_OwnerDraw_HandleKey(item, key);
	case ITEM_TYPE_BIND:
		return Item_Bind_HandleKey(item, key, down);
	case ITEM_TYPE_SLIDER:
	case ITEM_TYPE_INTSLIDER:
		return Item_Slider_HandleKey(item, key, down);
	case ITEM_TYPE_SLIDER_ROTATE:
#ifdef SP_GAME
		//don't bother with this!
		return qfalse;
	case ITEM_TYPE_TEXT:
		return Item_Text_HandleKey(item, key);
#else
		return Item_Slider_HandleKey_Rotate(item, key, down);
#endif
	default:
		return qfalse;
	}
}

//JLFACCEPT MPMOVED
/*
-----------------------------------------
Item_HandleAccept
	If Item has an accept script, run it.
-------------------------------------------
*/
static qboolean Item_HandleAccept(itemDef_t* item)
{
	if (item->accept)
	{
		Item_RunScript(item, item->accept);
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
//JLFDPADSCRIPT MPMOVED
/*
-----------------------------------------
Item_HandleSelectionNext
	If Item has an selectionNext script, run it.
-------------------------------------------
*/
static qboolean Item_HandleSelectionNext(itemDef_t* item)
{
	if (item->selectionNext)
	{
		Item_RunScript(item, item->selectionNext);
		return qtrue;
	}
	return qfalse;
}

//JLFDPADSCRIPT MPMOVED
/*
-----------------------------------------
Item_HandleSelectionPrev
	If Item has an selectionPrev script, run it.
-------------------------------------------
*/
static qboolean Item_HandleSelectionPrev(itemDef_t* item)
{
	if (item->selectionPrev)
	{
		Item_RunScript(item, item->selectionPrev);
		return qtrue;
	}
	return qfalse;
}
#endif

/*
=================
Item_Action
=================
*/
static void Item_Action(itemDef_t* item)
{
	if (item)
	{
		Item_RunScript(item, item->action);
	}
}

#ifndef SP_GAME
// Close a popup clicked outside of: as Menus_CloseByName, give the focus back to the menu below it. Only hiding it
// left no menu with the focus (e.g. password popup -> New Favorite -> Add Favorite), and the next key event then
// dropped the UI key catcher: the menus went "crazy".
static void Menus_CloseOOB(menuDef_t* menu)
{
	if (!(menu->window.flags & WINDOW_VISIBLE))
	{
		return;
	}

	Menu_RunCloseScript(menu);

	if (menu->window.flags & WINDOW_HASFOCUS && openMenuCount)
	{
		openMenuCount -= 1;
		menuStack[openMenuCount]->window.flags |= WINDOW_HASFOCUS;
		menuStack[openMenuCount] = NULL;
	}

	menu->window.flags &= ~(WINDOW_HASFOCUS | WINDOW_VISIBLE);
}
#endif

/*
=================
Menu_HandleKey
=================
*/
void Menu_HandleKey(menuDef_t* menu, int key, qboolean down)
{
	int i = 0;
	itemDef_t* item = NULL;
#ifdef SP_GAME
	qboolean inHandler = qfalse;

	if (inHandler)
	{
		return;
	}

	inHandler = qtrue;
#endif
	if (g_waitingForKey && down)
	{
		Item_Bind_HandleKey(g_bindItem, key, down);
#ifdef SP_GAME
		inHandler = qfalse;
#endif
		return;
	}

	if (g_editingField && down)
	{
		if (!Item_TextField_HandleKey(g_editItem, key))
		{
			g_editingField = qfalse;
			g_editItem = NULL;
#ifdef SP_GAME
			inHandler = qfalse;
#endif
			return;
		}
		if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_MOUSE3)
		{
#ifndef SP_GAME
			// switching fields so reset printed text of edit field
			Leaving_EditField(g_editItem);
#endif
			g_editingField = qfalse;
			g_editItem = NULL;
			Display_MouseMove(NULL, DC->cursorx, DC->cursory);
		}
		else if (key == A_TAB || key == A_CURSOR_UP || key == A_CURSOR_DOWN)
		{
			return;
		}
	}

	if (menu == NULL)
	{
#ifdef SP_GAME
		inHandler = qfalse;
#endif
		return;
	}

	//JLFMOUSE  MPMOVED
	// see if the mouse is within the window bounds and if so is this a mouse click
	if (down && !(menu->window.flags & WINDOW_POPUP) && !Rect_ContainsPoint(
		&menu->window.rect, DC->cursorx, DC->cursory))
	{
		static qboolean inHandleKey = qfalse;
		if (!inHandleKey && (key == A_MOUSE1 || key == A_MOUSE2 || key == A_MOUSE3))
		{
			inHandleKey = qtrue;
			Menus_HandleOOBClick(menu, key, down);
			inHandleKey = qfalse;
#ifdef SP_GAME
			inHandler = qfalse;
#endif
			return;
		}
	}

	// get the item with focus
	for (i = 0; i < menu->itemCount; i++)
	{
		if (menu->items[i]->window.flags & WINDOW_HASFOCUS)
		{
			item = menu->items[i];
#ifdef SP_GAME
			break;
#endif
		}
	}

	// Ignore if disabled
	if (item && item->disabled)
	{
		return;
	}

	if (item != NULL)
	{
		if (Item_HandleKey(item, key, down))
			//JLFLISTBOX
		{
			// It is possible for an item to be disable after Item_HandleKey is run (like in Voice Chat)
			if (!item->disabled)
			{
				Item_Action(item);
			}
#ifdef SP_GAME
			inHandler = qfalse;
			return;
		}
	}

	if (!down)
	{
		inHandler = qfalse;
		return;
	}

	// Special Data Pad key handling (gotta love the datapad)
	if (!(key & K_CHAR_FLAG))
	{
		//only check keys not chars
		char b[256];
		DC->getBindingBuf(key, b, 256);
		if (Q_stricmp(b, "datapad") == 0) // They hit the datapad key again.
		{
			if (Q_stricmp(menu->window.name, "datapadMissionMenu") == 0 ||
				Q_stricmp(menu->window.name, "datapadWeaponsMenu") == 0 ||
				Q_stricmp(menu->window.name, "datapadForcePowersMenu") == 0 ||
				Q_stricmp(menu->window.name, "datapadInventoryMenu") == 0)
			{
				key = A_ESCAPE; //pop on outta here
			}
		}
	}
#else
			return;
		}
	}

	if (!down)
	{
		return;
	}
#endif
	// default handling
	switch (key)
	{
	case A_F11:
		if (DC->getCVarValue("developer"))
		{
#ifdef SP_GAME
			uis.debugMode = static_cast<qboolean>(!uis.debugMode);
#else
			debugMode ^= 1;
#endif
		}
		break;

	case A_F12:
		if (DC->getCVarValue("developer"))
		{
			switch (DC->screenshotFormat)
			{
			case SSF_JPEG:
				DC->executeText(EXEC_APPEND, "screenshot\n");
				break;
			case SSF_TGA:
				DC->executeText(EXEC_APPEND, "screenshot_tga\n");
				break;
			case SSF_PNG:
				DC->executeText(EXEC_APPEND, "screenshot_png\n");
				break;
			default:
				if (DC->Print)
				{
					DC->Print(
						S_COLOR_YELLOW
						"Menu_HandleKey[F12]: Unknown screenshot format assigned! This should not happen.\n");
				}
				break;
			}
		}
		break;
	case A_KP_8:
	case A_CURSOR_UP:
		Menu_SetPrevCursorItem(menu);
		break;

	case A_PAD0_GUIDE:
	case A_ESCAPE:
		if (!g_waitingForKey && menu->onESC)
		{
#ifdef SP_GAME
			itemDef_t it;
#else
			itemDef_t it = { 0 };
#endif
			it.parent = menu;
			Item_RunScript(&it, menu->onESC);
		}
#ifndef SP_GAME
		g_waitingForKey = qfalse;
#endif
		break;
	case A_TAB:
	case A_KP_2:
	case A_CURSOR_DOWN:
		Menu_SetNextCursorItem(menu);
		break;

	case A_MOUSE1:
	case A_MOUSE2:
		if (item)
		{
			if (item->type == ITEM_TYPE_TEXT)
			{
				if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory))
				{
#ifdef SP_GAME
					if (item->action)
						Item_Action(item);
					else
					{
						if (menu->onAccept)
						{
							itemDef_t it;
							it.parent = menu;
							Item_RunScript(&it, menu->onAccept);
						}
					}
#else
					Item_Action(item);
#endif
				}
			}
			else if (item->type == ITEM_TYPE_EDITFIELD || item->type == ITEM_TYPE_NUMERICFIELD)
			{
				if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory))
				{
#ifndef SP_GAME
					Item_Action(item);
#endif
					item->cursorPos = 0;
#ifndef SP_GAME
					item->typeData.edit->paintOffset = 0; // from the start of the text again, with the cursor
#endif
					g_editingField = qtrue;
					g_editItem = item;
					//DC->setOverstrikeMode(qtrue);
				}
			}
			//JLFACCEPT
			// add new types here as needed
			/* Notes:
				Most controls will use the dpad to move through the selection possibilies.  Buttons are the only exception.
				Buttons will be assumed to all be on one menu together.  If the start or A button is pressed on a control focus, that
				means that the menu is accepted and move onto the next menu.  If the start or A button is pressed on a button focus it
				should just process the action and not support the accept functionality.
			*/
			//JLFACCEPT
			else if (item->type == ITEM_TYPE_MULTI || item->type == ITEM_TYPE_YESNO || item->type == ITEM_TYPE_SLIDER ||
				item->type == ITEM_TYPE_INTSLIDER || item->type == ITEM_TYPE_SLIDER_ROTATE)
			{
				if (Item_HandleAccept(item))
				{
					//Item processed it overriding the menu processing
					return;
				}
				if (menu->onAccept)
				{
#ifdef SP_GAME
					itemDef_t it;
#else
					itemDef_t it = { 0 };
#endif
					it.parent = menu;
					Item_RunScript(&it, menu->onAccept);
				}
			}

			//END JLFACCEPT
			else
			{
				if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory))
				{
					Item_Action(item);
				}
			}
		}
#ifdef SP_GAME
		else if (menu->onAccept)
		{
			itemDef_t it;
			it.parent = menu;
			Item_RunScript(&it, menu->onAccept);
		}
#endif
		break;

	case A_JOY0:
	case A_JOY1:
	case A_JOY2:
	case A_JOY3:
	case A_JOY4:
	case A_AUX0:
	case A_AUX1:
	case A_AUX2:
	case A_AUX3:
	case A_AUX4:
	case A_AUX5:
	case A_AUX6:
	case A_AUX7:
	case A_AUX8:
	case A_AUX9:
	case A_AUX10:
	case A_AUX11:
	case A_AUX12:
	case A_AUX13:
	case A_AUX14:
	case A_AUX15:
	case A_AUX16:
		break;
	case A_KP_ENTER:
	case A_ENTER:
		if (item)
		{
			if (item->type == ITEM_TYPE_EDITFIELD || item->type == ITEM_TYPE_NUMERICFIELD)
			{
				item->cursorPos = 0;
#ifndef SP_GAME
				item->typeData.edit->paintOffset = 0; // from the start of the text again, with the cursor
#endif
				g_editingField = qtrue;
				g_editItem = item;
				//DC->setOverstrikeMode(qtrue);
			}
			else
			{
				Item_Action(item);
			}
		}
		break;
	default:;
	}
#ifdef SP_GAME
	inHandler = qfalse;
#endif
}

/*
=================
ParseRect
=================
*/
qboolean ParseRect(const char** p, rectDef_t* r)
{
	if (!COM_ParseFloat(p, &r->x))
	{
		if (!COM_ParseFloat(p, &r->y))
		{
			if (!COM_ParseFloat(p, &r->w))
			{
				if (!COM_ParseFloat(p, &r->h))
				{
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

#ifdef SP_GAME
/*
=================
Menus_HideItems
=================
*/
void Menus_HideItems(const char* menuName)
{
	menuDef_t* menu = Menus_FindByName(menuName); // Get menu

	if (!menu)
	{
		Com_Printf(S_COLOR_YELLOW"WARNING: No menu was found. Could not hide items.\n");
		return;
	}

	menu->window.flags &= ~(WINDOW_HASFOCUS | WINDOW_VISIBLE);

	for (int i = 0; i < menu->itemCount; i++)
	{
		menu->items[i]->cvarFlags = CVAR_HIDE;
	}
}

/*
=================
Menus_ShowItems
=================
*/
void Menus_ShowItems(const char* menuName)
{
	menuDef_t* menu = Menus_FindByName(menuName); // Get menu

	if (!menu)
	{
		Com_Printf(S_COLOR_YELLOW"WARNING: No menu was found. Could not show items.\n");
		return;
	}

	menu->window.flags |= WINDOW_HASFOCUS | WINDOW_VISIBLE;

	for (int i = 0; i < menu->itemCount; i++)
	{
		menu->items[i]->cvarFlags = CVAR_SHOW;
	}
}

/*
=================
UI_Cursor_Show
=================
*/
void UI_Cursor_Show(const qboolean flag)
{
	DC->cursorShow = flag;

	if (DC->cursorShow != qtrue && DC->cursorShow != qfalse)
	{
		DC->cursorShow = qtrue;
	}
}
#else
static void Rect_ToWindowCoords(rectDef_t* rect, windowDef_t* window)
{
	ToWindowCoords(&rect->x, &rect->y, window);
}

static const char* g_bindCommands[] = {
	"+altattack",
	"+attack",
	"+back",
	"+button2",
	"+force_drain",
	"+force_grip",
	"+force_lightning",
	"+forward",
	"+left",
	"+lookdown",
	"+lookup",
	"+mlook",
	"+movedown",
	"+moveleft",
	"+moveright",
	"+moveup",
	"+right",
	"+scores",
	"+speed",
	"+strafe",
	"+use",
	"+useforce",
	"automap_button",
	"automap_toggle",
	"datapad", // controls menu "Datapad:" - the Missions objective list (cgame "datapad", 2026-12-12)
	"bow",
	"centerview",
	"cg_thirdperson !",
	"engage_duel",
	"flourish",
	"force_absorb",
	"force_darkstasis",
	"force_projection",
	"force_distract",
	"force_forcepowerother",
	"force_heal",
	"force_healother",
	"force_protect",
	"force_pull",
	"force_rage",
	"force_seeing",
	"force_speed",
	"force_throw",
	"forcenext",
	"forceprev",
	"gloat",
	"invnext",
	"invprev",
	"meditate",
	"messagemode",
	"messagemode2",
	"messagemode3",
	"messagemode4",
	"saberAttackCycle",
	"taunt",
	"use_bacta",
	"use_electrobinoculars",
	"use_field",
	"use_seeker",
	"use_sentry",
	"voicechat",
	"recorddemo",	// controls menu "Record Demo" (the engine command is recorddemo, there is no "record")
	"stoprecord",	// controls menu "Stop Recording"
	"weapnext",
	"weapon 1",
	"weapon 10",
	"weapon 11",
	"weapon 12",
	"weapon 13",
	"weapon 2",
	"weapon 3",
	"weapon 4",
	"weapon 5",
	"weapon 6",
	"weapon 7",
	"weapon 8",
	"weapon 9",
	"weapprev",
	"zoom",
	"victory",
	"+button9",
	"+button10",
	"+button11",
	"+button12",
	"+button13",
	"+button14",
	"+button15",
	"+button16",
	"+button17",
	"+button18",
	"+button19",
	"+button20",
	"weather",
	"saberdown",
	"addholocron",
	"saveholocrons",
	"spawnholocron",
	"loadholocrons",
	//emotes
	"myhead",
	"cower",
	"smack",
	"enraged",
	"victory2",
	"victory3",
	"swirl",
	"dance",
	"dance2",
	"dance3",
	"sit2",
	"point",
	"kneel2",
	"kneel",
	"laydown",
	"breakdance",
	"cheer",
	"comeon",
	"headshake",
	"headnod",
	"surrender",
	"reload",
	"atease",
	"punch",
	"intimidate",
	"slash",
	"sit",
	"harlem",
	"hello",
	"hips",
	"won",
	"emote",
	"r_weather",
	"use_barrier",
	"use_decca",
	"pazaak",
	"shop", // the shop menu (2026-10-31, g_pazaak shop code)
	"ally_follow", // ally orders (2026-12-15, as SP's list; g_cmds.c Cmd_AllyOrder_f)
	"ally_hold",
	"ally_attack",
	"+md_wheel", // the radial weapon wheel (cgame)
	"+md_forcewheel", // the same wheel on the force ring
	"+voip",	// controls menu "Voice Chat (hold to talk)" (cl_voip.cpp, push-to-talk)
	"la_zoom"	// controls menu "Light Amp Goggles" (Missions on a Jedi Outcast map: g_cmds.c Cmd_LAGoggles_f)
};

#define g_bindCount ARRAY_LEN(g_bindCommands)

static int g_bindKeys[g_bindCount][2];

/*
=================
Controls_GetConfig
=================
*/
void Controls_GetConfig(void)
{
	// iterate each command, get its numeric binding
	for (size_t i = 0; i < g_bindCount; i++)
		Controls_GetKeyAssignment(g_bindCommands[i], g_bindKeys[i]);
}

/*
=================
Controls_SetConfig
=================
*/
void Controls_SetConfig(void)
{
	// iterate each command, get its numeric binding
	for (size_t i = 0; i < g_bindCount; i++)
	{
		if (g_bindKeys[i][0] != -1)
		{
			DC->setBinding(g_bindKeys[i][0], g_bindCommands[i]);

			if (g_bindKeys[i][1] != -1)
				DC->setBinding(g_bindKeys[i][1], g_bindCommands[i]);
		}
	}
}

void Controls_SetDefaults(void)
{
	for (size_t i = 0; i < g_bindCount; i++)
	{
		g_bindKeys[i][0] = -1;
		g_bindKeys[i][1] = -1;
	}
}

int BindingIDFromName(const char* name)
{
	// iterate each command, set its default binding
	for (size_t i = 0; i < g_bindCount; i++)
	{
		if (!Q_stricmp(name, g_bindCommands[i]))
			return i;
	}
	return -1;
}

char g_nameBind[96];

static void BindingFromName(const char* cvar)
{
	// iterate each command, set its default binding
	for (size_t i = 0; i < g_bindCount; i++)
	{
		if (!Q_stricmp(cvar, g_bindCommands[i]))
		{
			const int b2 = g_bindKeys[i][1];
			const int b1 = g_bindKeys[i][0];
			if (b1 == -1)
				break;

			if (b2 != -1)
			{
				char sOR[32] = { 0 };
				char keyname[2][32] = { 0 };

				DC->keynumToStringBuf(b1, keyname[0], sizeof keyname[0]);
				// do NOT do this or it corrupts asian text!!!					Q_strupr(keyname[0]);
				DC->keynumToStringBuf(b2, keyname[1], sizeof keyname[1]);
				// do NOT do this or it corrupts asian text!!!					Q_strupr(keyname[1]);

				trap->SE_GetStringTextString("MENUS_KEYBIND_OR", sOR, sizeof sOR);

				Com_sprintf(g_nameBind, sizeof g_nameBind, "%s %s %s", keyname[0], sOR, keyname[1]);
			}
			else
			{
				DC->keynumToStringBuf(b1, g_nameBind, sizeof g_nameBind);
				// do NOT do this or it corrupts asian text!!!					Q_strupr(g_nameBind);
			}
			return;
		}
	}
	Q_strncpyz(g_nameBind, "???", sizeof g_nameBind);
}

static void Item_Bind_Paint(itemDef_t* item)
{
	vec4_t newColor = { 0 };
	int maxChars = 0;

	menuDef_t* parent = item->parent;
	const editFieldDef_t* editPtr = item->typeData.edit;
	if (editPtr)
	{
		maxChars = editPtr->maxPaintChars;
	}

	const float value = item->cvar ? DC->getCVarValue(item->cvar) : 0;

	if (item->window.flags & WINDOW_HASFOCUS)
	{
		vec4_t lowLight = { 0 };
		if (g_bindItem == item)
		{
			lowLight[0] = 0.8f * 1.0f;
			lowLight[1] = 0.8f * 0.0f;
			lowLight[2] = 0.8f * 0.0f;
			lowLight[3] = 0.8f * 1.0f;
		}
		else
		{
			lowLight[0] = 0.8f * parent->focusColor[0];
			lowLight[1] = 0.8f * parent->focusColor[1];
			lowLight[2] = 0.8f * parent->focusColor[2];
			lowLight[3] = 0.8f * parent->focusColor[3];
		}
		LerpColor(parent->focusColor, lowLight, newColor, 0.5 + 0.5 * sin((float)DC->realTime / PULSE_DIVISOR));
	}
	else
	{
		memcpy(&newColor, &item->window.foreColor, sizeof(vec4_t));
	}

	if (item->text)
	{
		Item_Text_Paint(item);
		BindingFromName(item->cvar);

		// If the text runs past the limit bring the scale down until it fits.
		float textScale = item->textscale;
		float textWidth = DC->textWidth(g_nameBind, textScale, item->i_menu_font);
		const int startingXPos = item->textRect.x + item->textRect.w + 8;

		while (startingXPos + textWidth >= SCREEN_WIDTH)
		{
			textScale -= .05f;
			textWidth = DC->textWidth(g_nameBind, textScale, item->i_menu_font);
		}

		// Try to adjust it's y placement if the scale has changed.
		int yAdj = 0;
		if (textScale != item->textscale)
		{
			const int textHeight = DC->textHeight(g_nameBind, item->textscale, item->i_menu_font);
			yAdj = textHeight - DC->textHeight(g_nameBind, textScale, item->i_menu_font);
		}

		DC->drawText(startingXPos, item->textRect.y + yAdj, textScale, newColor, g_nameBind, 0, maxChars,
			item->textStyle, item->i_menu_font);
	}
	else
	{
		DC->drawText(item->textRect.x, item->textRect.y, item->textscale, newColor, value != 0 ? "FIXME" : "FIXME", 0,
			maxChars, item->textStyle, item->i_menu_font);
	}
}

qboolean Item_Bind_HandleKey(itemDef_t* item, const int key, const qboolean down)
{
	int id = 0;

	if (key == A_MOUSE1 && Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && !g_waitingForKey)
	{
		if (down)
		{
			g_waitingForKey = qtrue;
			g_bindItem = item;
		}
		return qtrue;
	}
	if (key == A_ENTER && !g_waitingForKey)
	{
		if (down)
		{
			g_waitingForKey = qtrue;
			g_bindItem = item;
		}
		return qtrue;
	}
	if (!g_waitingForKey || g_bindItem == NULL)
	{
		return qfalse;
	}

	if (key & K_CHAR_FLAG)
	{
		return qtrue;
	}

	switch (key)
	{
	case A_ESCAPE:
		g_waitingForKey = qfalse;
		return qtrue;

	case A_BACKSPACE:
		id = BindingIDFromName(item->cvar);
		if (id != -1)
		{
			if (g_bindKeys[id][0] != -1)
				DC->setBinding(g_bindKeys[id][0], "");

			if (g_bindKeys[id][1] != -1)
				DC->setBinding(g_bindKeys[id][1], "");

			g_bindKeys[id][0] = -1;
			g_bindKeys[id][1] = -1;
		}
		Controls_SetConfig();
		g_waitingForKey = qfalse;
		g_bindItem = NULL;
		return qtrue;

	case '`':
		return qtrue;
	default:;
	}

	if (key != -1)
	{
		for (size_t i = 0; i < g_bindCount; i++)
		{
			if (g_bindKeys[i][1] == key)
				g_bindKeys[i][1] = -1;

			if (g_bindKeys[i][0] == key)
			{
				g_bindKeys[i][0] = g_bindKeys[i][1];
				g_bindKeys[i][1] = -1;
			}
		}
	}

	id = BindingIDFromName(item->cvar);

	if (id != -1)
	{
		if (key == -1)
		{
			if (g_bindKeys[id][0] != -1)
			{
				DC->setBinding(g_bindKeys[id][0], "");
				g_bindKeys[id][0] = -1;
			}
			if (g_bindKeys[id][1] != -1)
			{
				DC->setBinding(g_bindKeys[id][1], "");
				g_bindKeys[id][1] = -1;
			}
		}
		else if (g_bindKeys[id][0] == -1)
			g_bindKeys[id][0] = key;
		else if (g_bindKeys[id][0] != key && g_bindKeys[id][1] == -1)
			g_bindKeys[id][1] = key;
		else
		{
			DC->setBinding(g_bindKeys[id][0], "");
			DC->setBinding(g_bindKeys[id][1], "");
			g_bindKeys[id][0] = key;
			g_bindKeys[id][1] = -1;
		}
	}

	Controls_SetConfig();
	g_waitingForKey = qfalse;

	return qtrue;
}

#ifndef _CGAME
extern void UI_SaberAttachToChar(itemDef_t* item);
#endif

static void Item_Image_Paint(itemDef_t* item)
{
	if (item == NULL)
	{
		return;
	}
	DC->drawHandlePic(item->window.rect.x + 1, item->window.rect.y + 1, item->window.rect.w - 2, item->window.rect.h - 2, item->asset);
}

#define COLOR_MAX 255.0f

// Draw routine for list boxes
static void Item_ListBox_Paint(itemDef_t* item)
{
	float x = 0.0f, y = 0.0f, sizeWidth = 0.0f, i = 0.0f, thumb = 0.0f;
	qhandle_t image = 0;
	qhandle_t optionalImage1 = 0, optionalImage2 = 0, optionalImage3 = 0;
	listBoxDef_t* listPtr = item->typeData.listbox;
	//JLF MPMOVED

	// the listbox is horizontal or vertical and has a fixed size scroll bar going either direction
	// elements are enumerated from the DC and either text or image handles are acquired from the DC as well
	// textscale is used to size the text, textalignx and textaligny are used to size image elements
	// there is no clipping available so only the last completely visible item is painted
	const float count = DC->feederCount(item->special);

	if (listPtr->startPos > (count ? count - 1 : count))
	{
		//probably changed feeders, so reset
		listPtr->startPos = 0;
	}
	//JLF END
	if (item->cursorPos > (count ? count - 1 : count))
	{
		//probably changed feeders, so reset
		item->cursorPos = count ? count - 1 : count;
		// NOTE : might consider moving this to any spot in here we change the cursor position
		DC->feederSelection(item->special, item->cursorPos, NULL);
	}

	// default is vertical if horizontal flag is not here
	if (item->window.flags & WINDOW_HORIZONTAL)
	{
#ifdef	_DEBUG
		const char* text;
#endif

		//JLF new variable (code just indented) MPMOVED
		if (!listPtr->scrollhidden)
		{
			// draw scrollbar in bottom of the window
			// bar
			if (Item_ListBox_MaxScroll(item) > 0)
			{
				x = item->window.rect.x + 1;
				y = item->window.rect.y + item->window.rect.h - SCROLLBAR_SIZE - 1;
				DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowLeft);
				x += SCROLLBAR_SIZE - 1;
				sizeWidth = item->window.rect.w - SCROLLBAR_SIZE * 2;
				DC->drawHandlePic(x, y, sizeWidth + 1, SCROLLBAR_SIZE, DC->Assets.scrollBar);
				x += sizeWidth - 1;
				DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowRight);
				// thumb
				thumb = Item_ListBox_ThumbDrawPosition(item); //Item_ListBox_ThumbPosition(item);
				if (thumb > x - SCROLLBAR_SIZE - 1)
				{
					thumb = x - SCROLLBAR_SIZE - 1;
				}
				DC->drawHandlePic(thumb, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarThumb);
			}
			else if (listPtr->startPos > 0)
			{
				listPtr->startPos = 0;
			}
		}
		//JLF end
		//
		listPtr->endPos = listPtr->startPos;
		sizeWidth = item->window.rect.w - 2;
		// items
		// size contains max available space
		if (listPtr->elementStyle == LISTBOX_IMAGE)
		{
			// fit = 0;
			x = item->window.rect.x + 1;
			y = item->window.rect.y + 1;
			for (i = listPtr->startPos; i < count; i++)
			{
				// always draw at least one
				// which may overdraw the box if it is too small for the element
				image = DC->feederItemImage(item->special, i);
				if (image)
				{
#ifndef _CGAME
					if (item->window.flags & WINDOW_PLAYERCOLOR)
					{
						vec4_t	color = { 0 };

						color[0] = ui_char_color_red.integer / COLOR_MAX;
						color[1] = ui_char_color_green.integer / COLOR_MAX;
						color[2] = ui_char_color_blue.integer / COLOR_MAX;
						color[3] = 1.0f;
						DC->setColor(color);
					}
#endif
					DC->drawHandlePic(x + 1, y + 1, listPtr->elementWidth - 2, listPtr->elementHeight - 2, image);
				}

				if (i == item->cursorPos)
				{
					DC->drawRect(x, y, listPtr->elementWidth - 1, listPtr->elementHeight - 1, item->window.borderSize,
						item->window.borderColor);
				}

				sizeWidth -= listPtr->elementWidth;
				if (sizeWidth < listPtr->elementWidth)
				{
					listPtr->drawPadding = sizeWidth; //listPtr->elementWidth - size;
					break;
				}
				x += listPtr->elementWidth;
				listPtr->endPos++;
				// fit++;
			}
		}
		else
		{
			//
		}
	}
	// A vertical list box
	else
	{
		float size = 0.0f;
		//JLF new variable (code idented with if)
		if (!listPtr->scrollhidden)
		{
			// draw scrollbar to right side of the window
			x = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE - 1;

			if ((int)item->special == FEEDER_Q3HEADS)
				x -= 2;

			y = item->window.rect.y + 1;
			DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowUp);
			y += SCROLLBAR_SIZE - 1;

			listPtr->endPos = listPtr->startPos;
			size = item->window.rect.h - SCROLLBAR_SIZE * 2;
			DC->drawHandlePic(x, y, SCROLLBAR_SIZE, size + 1, DC->Assets.scrollBar);
			y += size - 1;
			DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarArrowDown);
			// thumb
			thumb = Item_ListBox_ThumbDrawPosition(item); //Item_ListBox_ThumbPosition(item);
			if (thumb > y - SCROLLBAR_SIZE - 1)
			{
				thumb = y - SCROLLBAR_SIZE - 1;
			}
			DC->drawHandlePic(x, thumb, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->Assets.scrollBarThumb);
		}
		//JLF end

		// adjust size for item painting
		sizeWidth = item->window.rect.w - 2;
		size = item->window.rect.h - 2;

		if (listPtr->elementStyle == LISTBOX_IMAGE)
		{
			// Multiple rows and columns (since it's more than twice as wide as an element)
			if (item->window.rect.w > listPtr->elementWidth * 2)
			{
				int startPos = listPtr->startPos;
				x = item->window.rect.x + 1;
				y = item->window.rect.y + 1;
				// Next row
				for (float i2 = startPos; i2 < count; i2++)
				{
					x = item->window.rect.x + 1;
					sizeWidth = item->window.rect.w - 2;
					// print a row
					for (i = startPos; i < count; i++)
					{
						// always draw at least one
						// which may overdraw the box if it is too small for the element
						image = DC->feederItemImage(item->special, i);
						if (image)
						{
#ifndef _CGAME
							if (item->window.flags & WINDOW_PLAYERCOLOR)
							{
								vec4_t	color = { 0 };

								color[0] = ui_char_color_red.integer / COLOR_MAX;
								color[1] = ui_char_color_green.integer / COLOR_MAX;
								color[2] = ui_char_color_blue.integer / COLOR_MAX;
								color[3] = 1.0f;
								DC->setColor(color);
							}
#endif
							DC->drawHandlePic(x + 1, y + 1, listPtr->elementWidth - 2, listPtr->elementHeight - 2,
								image);
						}

						if (i == item->cursorPos)
						{
							DC->drawRect(x, y, listPtr->elementWidth - 1, listPtr->elementHeight - 1,
								item->window.borderSize, item->window.borderColor);
						}

						sizeWidth -= listPtr->elementWidth;
						if (sizeWidth < listPtr->elementWidth)
						{
							listPtr->drawPadding = sizeWidth; //listPtr->elementWidth - size;
							break;
						}
						x += listPtr->elementWidth;
						listPtr->endPos++;
					}

					size -= listPtr->elementHeight;
					if (size < listPtr->elementHeight)
					{
						listPtr->drawPadding = size; //listPtr->elementWidth - size;
						break;
					}
					// NOTE : Is endPos supposed to be valid or not? It was being used as a valid entry but I changed those
					// few spots that were causing bugs
					listPtr->endPos++;
					startPos = listPtr->endPos;
					y += listPtr->elementHeight;
				}
			}
			// single column
			else
			{
				x = item->window.rect.x + 1;
				y = item->window.rect.y + 1;
				for (i = listPtr->startPos; i < count; i++)
				{
					// always draw at least one
					// which may overdraw the box if it is too small for the element
					image = DC->feederItemImage(item->special, i);
					if (image)
					{
						DC->drawHandlePic(x + 1, y + 1, listPtr->elementWidth - 2, listPtr->elementHeight - 2, image);
					}

					if (i == item->cursorPos)
					{
						DC->drawRect(x, y, listPtr->elementWidth - 1, listPtr->elementHeight - 1,
							item->window.borderSize, item->window.borderColor);
					}

					listPtr->endPos++;
					size -= listPtr->elementHeight;
					if (size < listPtr->elementHeight)
					{
						listPtr->drawPadding = listPtr->elementHeight - size;
						break;
					}
					y += listPtr->elementHeight;
					// fit++;
				}
			}
		}
		else
		{
			x = item->window.rect.x + 1;
			y = item->window.rect.y + 1;
			//JLF MPMOVED
			y = item->window.rect.y + 1 - listPtr->elementHeight;
			i = listPtr->startPos;

			for (; i < count; i++)
				//JLF END
			{
				const char* text = NULL;
				// always draw at least one
				// which may overdraw the box if it is too small for the element
				if (listPtr->numColumns > 0)
				{
					for (int j = 0; j < listPtr->numColumns; j++)
					{
						int imageStartX = listPtr->columnInfo[j].pos;
						text = DC->feederItemText(item->special, i, j, &optionalImage1, &optionalImage2,
							&optionalImage3);

						if (!text)
						{
							continue;
						}

						char temp[MAX_STRING_CHARS] = { 0 }; // outside the if: text may point into it below
						if (text[0] == '@')
						{
							trap->SE_GetStringTextString(&text[1], temp, sizeof temp);
							text = temp;
						}

						/*
						if (optionalImage >= 0) {
							DC->drawHandlePic(x + 4 + listPtr->columnInfo[j].pos, y - 1 + listPtr->elementHeight / 2, listPtr->columnInfo[j].width, listPtr->columnInfo[j].width, optionalImage);
						}
						else
						*/
						if (text)
						{
							const int textyOffset = 0;
							//							DC->drawText(x + 4 + listPtr->columnInfo[j].pos, y + listPtr->elementHeight, item->textscale, item->window.foreColor, text, 0, listPtr->columnInfo[j].maxChars, item->textStyle);
							//WAS LAST						DC->drawText(x + 4 + listPtr->columnInfo[j].pos, y, item->textscale, item->window.foreColor, text, 0, listPtr->columnInfo[j].maxChars, item->textStyle, item->i_menu_font);
							DC->drawText(x + 4 + listPtr->columnInfo[j].pos,
								y + listPtr->elementHeight + textyOffset + item->textaligny, item->textscale,
								item->window.foreColor, text, 0, listPtr->columnInfo[j].maxChars,
								item->textStyle, item->i_menu_font);

							//JLF END
						}
						if (j < listPtr->numColumns - 1)
						{
							imageStartX = listPtr->columnInfo[j + 1].pos;
						}
						DC->setColor(NULL);
						if (optionalImage3 >= 0)
						{
							DC->drawHandlePic(imageStartX - listPtr->elementHeight * 3, y + listPtr->elementHeight + 2,
								listPtr->elementHeight, listPtr->elementHeight, optionalImage3);
						}
						if (optionalImage2 >= 0)
						{
							DC->drawHandlePic(imageStartX - listPtr->elementHeight * 2, y + listPtr->elementHeight + 2,
								listPtr->elementHeight, listPtr->elementHeight, optionalImage2);
						}
						if (optionalImage1 >= 0)
						{
							DC->drawHandlePic(imageStartX - listPtr->elementHeight, y + listPtr->elementHeight + 2,
								listPtr->elementHeight, listPtr->elementHeight, optionalImage1);
						}
					}
				}
				else
				{
					text = DC->feederItemText(item->special, i, 0, &optionalImage1, &optionalImage2, &optionalImage3);
					if (optionalImage1 >= 0 || optionalImage2 >= 0 || optionalImage3 >= 0)
					{
						//DC->drawHandlePic(x + 4 + listPtr->elementHeight, y, listPtr->columnInfo[j].width, listPtr->columnInfo[j].width, optionalImage);
					}
					else if (text)
					{
						//						DC->drawText(x + 4, y + listPtr->elementHeight, item->textscale, item->window.foreColor, text, 0, 0, item->textStyle);
						DC->drawText(x + 4, y + item->textaligny, item->textscale, item->window.foreColor, text, 0, 0,
							item->textStyle, item->i_menu_font);
					}
				}

				if (i == item->cursorPos)
				{
					DC->fillRect(x + 2, y + listPtr->elementHeight + 2, item->window.rect.w - SCROLLBAR_SIZE - 4,
						listPtr->elementHeight, item->window.outlineColor);
				}

				size -= listPtr->elementHeight;
				if (size < listPtr->elementHeight)
				{
					listPtr->drawPadding = listPtr->elementHeight - size;
					break;
				}
				listPtr->endPos++;
				y += listPtr->elementHeight;
				// fit++;
			}
		}
	}
}

static itemDef_t* Menu_GetFocusedItem(menuDef_t* menu)
{
	if (menu)
	{
		for (int i = 0; i < menu->itemCount; i++)
		{
			if (menu->items[i]->window.flags & WINDOW_HASFOCUS)
			{
				return menu->items[i];
			}
		}
	}
	return NULL;
}

void Menu_ScrollFeeder(menuDef_t* menu, const int feeder, const qboolean down)
{
	if (menu)
	{
		for (int i = 0; i < menu->itemCount; i++)
		{
			if (menu->items[i]->special == feeder)
			{
				Item_ListBox_HandleKey(menu->items[i], down ? A_CURSOR_DOWN : A_CURSOR_UP, qtrue, qtrue);
				return;
			}
		}
	}
}

void Menu_SetFeederSelection(menuDef_t* menu, const int feeder, const int index, const char* name)
{
	if (menu == NULL)
	{
		if (name == NULL)
		{
			menu = Menu_GetFocused();
		}
		else
		{
			menu = Menus_FindByName(name);
		}
	}

	if (menu)
	{
		for (int i = 0; i < menu->itemCount; i++)
		{
			if (menu->items[i]->special == feeder)
			{
				if (index == 0)
				{
					listBoxDef_t* listPtr = menu->items[i]->typeData.listbox;
					listPtr->cursorPos = 0;
					listPtr->startPos = 0;
				}
				menu->items[i]->cursorPos = index;
				DC->feederSelection(menu->items[i]->special, menu->items[i]->cursorPos, NULL);
				return;
			}
		}
	}
}

menuDef_t* Menus_ActivateByName(const char* p)
{
	menuDef_t* m = NULL;
	menuDef_t* focus = Menu_GetFocused();
	for (int i = 0; i < menuCount; i++)
	{
		if (Q_stricmp(Menus[i].window.name, p) == 0)
		{
			m = &Menus[i];
			Menus_Activate(m);
			if (openMenuCount < MAX_OPEN_MENUS && focus != NULL)
			{
				menuStack[openMenuCount++] = focus;
			}
		}
		else
		{
			Menus[i].window.flags &= ~WINDOW_HASFOCUS;
		}
	}
	Display_CloseCinematics();

	// Want to handle a mouse move on the new menu in case your already over an item
	Menu_HandleMouseMove(m, DC->cursorx, DC->cursory);

	return m;
}

/*
===============
Keyword Hash
===============
*/

#define KEYWORDHASH_SIZE	512

typedef struct keywordHash_s
{
	char* keyword;
	qboolean(*func)(itemDef_t* item, int handle);
	struct keywordHash_s* next;
} keywordHash_t;

static int KeywordHash_Key(char* keyword)
{
	int register hash = 0;
	for (int register i = 0; keyword[i] != '\0'; i++)
	{
		if (keyword[i] >= 'A' && keyword[i] <= 'Z')
			hash += (keyword[i] + ('a' - 'A')) * (119 + i);
		else
			hash += keyword[i] * (119 + i);
	}
	hash = (hash ^ hash >> 10 ^ hash >> 20) & KEYWORDHASH_SIZE - 1;
	return hash;
}

static void KeywordHash_Add(keywordHash_t* table[], keywordHash_t* key)
{
	const int hash = KeywordHash_Key(key->keyword);
	/*
		if (table[hash]) {
			int collision = qtrue;
		}
	*/
	key->next = table[hash];
	table[hash] = key;
}

static keywordHash_t* KeywordHash_Find(keywordHash_t* table[], char* keyword)
{
	const int hash = KeywordHash_Key(keyword);
	for (keywordHash_t* key = table[hash]; key; key = key->next)
	{
		if (!Q_stricmp(key->keyword, keyword))
			return key;
	}
	return NULL;
}

typedef struct uiG2PtrTracker_s uiG2PtrTracker_t;

struct uiG2PtrTracker_s
{
	void* ghoul2;
	uiG2PtrTracker_t* next;
};

uiG2PtrTracker_t* ui_G2PtrTracker = NULL;

//rww - UI G2 shared management functions.

//Insert the pointer into our chain so we can keep track of it for freeing.
static void UI_InsertG2Pointer(void* ghoul2)
{
	uiG2PtrTracker_t** nextFree = &ui_G2PtrTracker;

	while (*nextFree && (*nextFree)->ghoul2)
	{
		//check if it has a ghoul2, if not we can reuse it.
		nextFree = &(*nextFree)->next;
	}

	if (!nextFree)
	{
		//shouldn't happen
		assert(0);
		return;
	}

	if (!*nextFree)
	{
		//if we aren't reusing a chain then allocate space for it.
		*nextFree = (uiG2PtrTracker_t*)BG_Alloc(sizeof(uiG2PtrTracker_t));
		(*nextFree)->next = NULL;
	}

	(*nextFree)->ghoul2 = ghoul2;
}

//Remove a ghoul2 pointer from the chain if it's there.
static void UI_ClearG2Pointer(void* ghoul2)
{
	uiG2PtrTracker_t* next = ui_G2PtrTracker;

	if (!ghoul2)
	{
		return;
	}

	while (next)
	{
		if (next->ghoul2 == ghoul2)
		{
			//found it, set it to null so we can reuse this link.
			next->ghoul2 = NULL;
			break;
		}

		next = next->next;
	}
}

//Called on shutdown, cleans up all the ghoul2 instances laying around.
void UI_CleanupGhoul2(void)
{
	uiG2PtrTracker_t* next = ui_G2PtrTracker;

	while (next)
	{
		if (next->ghoul2 && trap->G2_HaveWeGhoul2Models(next->ghoul2)) //found a g2 instance, clean it.
			trap->G2API_CleanGhoul2Models(&next->ghoul2);

		next = next->next;
	}
}

// asset_model <string>
int UI_ParseAnimationFile(const char* filename, animation_t* animset, qboolean is_humanoid);

/*
===============
ItemParse_asset_model
	asset_model <string>
===============
*/
qboolean ItemParse_asset_model_go(itemDef_t* item, const char* name, int* runTimeLength)
{
#ifdef UI_BUILD
	Item_ValidateTypeData(item);
	const modelDef_t* modelPtr = item->typeData.model;
	*runTimeLength = 0.0f;

	if (strlen(name) >= 4 && !Q_stricmp(&name[strlen(name) - 4], ".glm"))
	{ //it's a ghoul2 model then
		if (item->ghoul2)
		{
			UI_ClearG2Pointer(item->ghoul2);	//remove from tracking list
			trap->G2API_CleanGhoul2Models(&item->ghoul2);	//remove ghoul info
			item->flags &= ~ITF_G2VALID;
		}

		const int g2Model = trap->G2API_InitGhoul2Model(&item->ghoul2, name, 0, modelPtr->g2skin, 0, 0, 0);
		if (g2Model >= 0)
		{
			UI_InsertG2Pointer(item->ghoul2); //remember it so we can free it when the ui shuts down.
			item->flags |= ITF_G2VALID;

			if (modelPtr->g2anim)
			{ //does the menu request this model be playing an animation?
//					DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", modelPtr->g2anim);

				char GLAName[MAX_QPATH] = { 0 };

				GLAName[0] = 0;
				trap->G2API_GetGLAName(item->ghoul2, 0, GLAName);

				if (GLAName[0])
				{
					char* slash = Q_strrchr(GLAName, '/');

					if (slash)
					{ //If this isn't true the gla path must be messed up somehow.
						strcpy(slash, "/animation.cfg");

						const int animIndex = UI_ParseAnimationFile(GLAName, NULL, qfalse);
						if (animIndex >= 0 && animIndex < MAX_ANIM_FILES && bgAllAnims[animIndex].anims)
						{ //We parsed out the animation info for whatever model this is
							const animation_t* anim = &bgAllAnims[animIndex].anims[modelPtr->g2anim];
							// SJE: a skeleton without this menu anim (creatures, droids: BOTH_WALK1 / BOTH_MENUIDLE1 missing) had
							// frameLerp 0 here (division by zero, frozen preview): use its stand anim, else leave it unanimated
							if (anim->numFrames <= 0 || anim->frameLerp == 0)
							{
								anim = &bgAllAnims[animIndex].anims[BOTH_STAND1];
							}
							if (anim->numFrames > 0 && anim->frameLerp != 0)
							{
								const int sFrame = anim->firstFrame;
								const int eFrame = anim->firstFrame + anim->numFrames;
								int flags = BONE_ANIM_OVERRIDE_FREEZE;
								const int time = DC->realTime;
								const float animSpeed = 50.0f / anim->frameLerp;
								const int blendTime = 150;

								if (anim->loopFrames != -1)
								{
									flags |= BONE_ANIM_OVERRIDE_LOOP;
								}

								trap->G2API_SetBoneAnim(item->ghoul2, 0, "model_root", sFrame, eFrame, flags, animSpeed, time, -1, blendTime);
								*runTimeLength = anim->frameLerp * (anim->numFrames - 2);
							}
						}
					}
				}
			}

			if (modelPtr->g2skin)
			{
				//					DC->g2_SetSkin( &item->ghoul2[0], 0, modelPtr->g2skin );//this is going to set the surfs on/off matching the skin file
								//trap->G2API_InitGhoul2Model(&item->ghoul2, name, 0, modelPtr->g2skin, 0, 0, 0);
								//ahh, what are you doing?!
				trap->G2API_SetSkin(item->ghoul2, 0, modelPtr->g2skin, modelPtr->g2skin);
			}
		}
	}
	else if (!item->asset)
	{ //guess it's just an md3
		item->asset = DC->registerModel(name);
		item->flags &= ~ITF_G2VALID;
	}
#endif
	return qtrue;
}

// model_g2scale <number> <number> <number>
static qboolean ItemParse_model_g2scale(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (PC_Float_Parse(handle, &modelPtr->g2scale[0]))
	{
		if (PC_Float_Parse(handle, &modelPtr->g2scale[1]))
		{
			if (PC_Float_Parse(handle, &modelPtr->g2scale[2]))
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

static qboolean ItemParse_model_g2skin(itemDef_t* item, const int handle)
{
	pc_token_t token = { 0 };

	Item_ValidateTypeData(item);
	modelDef_t* skinName = item->typeData.model;

	if (!trap->PC_ReadToken(handle, &token))
	{
		return qfalse;
	}

	if (!token.string[0])
	{
		//it was parsed correctly so still return true.
		return qtrue;
	}

	skinName->g2skin = trap->R_RegisterSkin(token.string);

	return qtrue;
}

// model_g2anim <number>
static qboolean ItemParse_model_g2anim(itemDef_t* item, const int handle)
{
	pc_token_t token = { 0 };
	int i = 0;

	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (!trap->PC_ReadToken(handle, &token))
	{
		return qfalse;
	}

	if (!token.string[0])
	{
		//it was parsed correctly so still return true.
		return qtrue;
	}

	while (i < MAX_ANIMATIONS)
	{
		if (!Q_stricmp(token.string, animTable[i].name))
		{
			//found it
			modelPtr->g2anim = i;
			return qtrue;
		}
		i++;
	}

	Com_Printf("Could not find '%s' in the anim table\n", token.string);
	return qtrue;
}

// model_g2skin <string>
qboolean ItemParse_model_g2skin_go(itemDef_t* item, const char* skinName)
{
	Item_ValidateTypeData(item);
	modelDef_t* modelPtr = item->typeData.model;

	if (!skinName || !skinName[0])
	{
		//it was parsed correctly so still return true.
		modelPtr->g2skin = 0;
		trap->G2API_SetSkin(item->ghoul2, 0, 0, 0);

		return qtrue;
	}

	// set skin
	if (item->ghoul2)
	{
		const int defSkin = trap->R_RegisterSkin(skinName);
		trap->G2API_SetSkin(item->ghoul2, 0, defSkin, defSkin);
	}

	return qtrue;
}

// Get the cvar, get the values and stuff them in the rect structure.
static qboolean ItemParse_rectcvar(itemDef_t* item, const int handle)
{
	char cvarBuf[1024] = { 0 };
	const char* holdVal = NULL;
	char* hold_buf = NULL;

	// get Cvar name
	pc_token_t token = { 0 };
	if (!trap->PC_ReadToken(handle, &token))
	{
		return qfalse;
	}

	// get cvar data
	DC->getCVarString(token.string, cvarBuf, sizeof cvarBuf);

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
					return qtrue;
				}
			}
		}
	}

	// There may be no cvar built for this, and that's okay. . . I guess.
	return qtrue;
}

/*
===============
ItemParse_style
	style <integer>
===============
*/
static qboolean ItemParse_style(itemDef_t* item, const int tempStr)
{
	if (!PC_Int_Parse(tempStr, &item->window.style))
	{
		Com_Printf(S_COLOR_YELLOW "Unknown item style value\n");
		return qfalse;
	}

	return qtrue;
}

// which member of typeData an item of this type has (0: none)
static int Item_TypeDataKind(const int type)
{
	switch (type)
	{
	case ITEM_TYPE_LISTBOX:
		return 1;
	case ITEM_TYPE_TEXT:
	case ITEM_TYPE_EDITFIELD:
	case ITEM_TYPE_NUMERICFIELD:
	case ITEM_TYPE_YESNO:
	case ITEM_TYPE_BIND:
	case ITEM_TYPE_SLIDER:
	case ITEM_TYPE_INTSLIDER:
	case ITEM_TYPE_SLIDER_ROTATE:
		return 2;
	case ITEM_TYPE_MULTI:
		return 3;
	case ITEM_TYPE_MODEL:
	case ITEM_TYPE_MODEL_ITEM:
		return 4;
	case ITEM_TYPE_TEXTSCROLL:
		return 5;
	default:
		return 0;
	}
}

/*
===============
ItemParse_type
	type <integer>
===============
*/
static qboolean ItemParse_type(itemDef_t* item, const int handle)
{
	const int before = item->type;

	if (!PC_Int_Parse(handle, &item->type))
	{
		return qfalse;
	}
	// (2026-12-23) "font" or "cvar" above "type" had made the few bytes of a text already, and a list box kept them: its
	// doubleClick lay in the item after it. A double click on the colours, heads, torsos or legs of the JKA character
	// menu ran a colour as a script (crash).
	if (item->typeData.data != NULL && Item_TypeDataKind(item->type) != Item_TypeDataKind(before))
	{
		item->typeData.data = NULL;
	}
	Item_ValidateTypeData(item);
	return qtrue;
}

/*
===============
ItemParse_textalign
===============
*/
static qboolean ItemParse_textalign(itemDef_t* item, const int tempStr)
{
	if (!PC_Int_Parse(tempStr, &item->textalignment))
	{
		Com_Printf(S_COLOR_YELLOW "Unknown text alignment value\n");

		return qfalse;
	}

	return qtrue;
}

static qboolean ItemParse_maxLineChars(itemDef_t* item, const int handle)
{
	Item_ValidateTypeData(item);
	textScrollDef_t* scrollPtr = item->typeData.textscroll;

	if (!scrollPtr || !PC_Int_Parse(handle, &scrollPtr->maxLineChars))
	{
		return qfalse;
	}
	return qtrue;
}

#ifdef UI_BUILD
char currLanguage[32][128];
static const char languageString[32] = "@MENUS_MYLANGUAGE";
#endif

static qboolean ItemParse_cvarStrList(itemDef_t* item, const int handle)
{
	pc_token_t token = { 0 };

	Item_ValidateTypeData(item);
	multiDef_t* multiPtr = item->typeData.multi;

	if (!multiPtr)
		return qfalse;

	multiPtr->count = 0;
	multiPtr->strDef = qtrue;

	if (!trap->PC_ReadToken(handle, &token))
	{
		return qfalse;
	}

	if (!Q_stricmp(token.string, "feeder") && item->special == FEEDER_PLAYER_SPECIES)
	{
#ifndef _CGAME
		for (; multiPtr->count < uiInfo.playerSpeciesCount; multiPtr->count++)
		{
			multiPtr->cvarList[multiPtr->count] = String_Alloc(Q_strupr(va("@MENUS_%s", uiInfo.playerSpecies[multiPtr->count].Name)));	//look up translation
			multiPtr->cvarStr[multiPtr->count] = uiInfo.playerSpecies[multiPtr->count].Name;	//value
		}
#endif
		return qtrue;
	}
	// languages
	if (!Q_stricmp(token.string, "feeder") && item->special == FEEDER_LANGUAGES)
	{
#ifdef UI_BUILD
		for (; multiPtr->count < uiInfo.languageCount; multiPtr->count++)
		{
			// The displayed text
			trap->SE_GetLanguageName((const int)multiPtr->count, (char*)currLanguage[multiPtr->count]);	// eg "English"
			multiPtr->cvarList[multiPtr->count] = languageString;
			// The cvar value that goes into se_language
			trap->SE_GetLanguageName((const int)multiPtr->count, (char*)currLanguage[multiPtr->count]);
			multiPtr->cvarStr[multiPtr->count] = currLanguage[multiPtr->count];
		}
#endif
		return qtrue;
	}

	if (*token.string != '{')
	{
		return qfalse;
	}

	int pass = 0;
	while (1)
	{
		char* psString = NULL;

		if (!PC_String_Parse(handle, &psString))
		{
			PC_SourceError(handle, "end of file inside menu item");
			return qfalse;
		}

		//a normal StringAlloc ptr
		if (psString)
		{
			if (*psString == '}')
			{
				return qtrue;
			}

			if (*psString == ',' || *psString == ';')
			{
				continue;
			}
		}

		if (pass == 0)
		{
			multiPtr->cvarList[multiPtr->count] = psString;
			pass = 1;
		}
		else
		{
			multiPtr->cvarStr[multiPtr->count] = psString;
			pass = 0;
			multiPtr->count++;
			if (multiPtr->count >= MAX_MULTI_CVARS)
			{
				return qfalse;
			}
		}
	}
}

keywordHash_t itemParseKeywords[] = {
	{ "action", ItemParse_action, NULL },
	{ "addColorRange", ItemParse_addColorRange, NULL },
	{ "align", ItemParse_align, NULL },
	{ "autowrapped", ItemParse_autowrapped, NULL },
	{ "appearance_slot", ItemParse_Appearance_slot, NULL },
	{ "asset_model", ItemParse_asset_model, NULL },
	{ "asset_shader", ItemParse_asset_shader, NULL },
	{ "backcolor", ItemParse_backcolor, NULL },
	{ "background", ItemParse_background, NULL },
	{ "border", ItemParse_border, NULL },
	{ "bordercolor", ItemParse_bordercolor, NULL },
	{ "bordersize", ItemParse_bordersize, NULL },
	{ "cinematic", ItemParse_cinematic, NULL },
	{ "columns", ItemParse_columns, NULL },
	{ "cvar", ItemParse_cvar, NULL },
	{ "cvarInt", ItemParse_cvarInt, NULL },
	{ "cvarFloat", ItemParse_cvarFloat, NULL },
	{ "cvarRotateScale", ItemParse_cvarRotateScale, NULL },
	{ "cvarFloatList", ItemParse_cvarFloatList, NULL },
	{ "cvarStrList", ItemParse_cvarStrList, NULL },
	{ "cvarTest", ItemParse_cvarTest, NULL },
	{ "desctext", ItemParse_descText, NULL },
	{ "decoration", ItemParse_decoration, NULL },
	{ "disableCvar", ItemParse_disableCvar, NULL },
	{ "doubleclick", ItemParse_doubleClick, NULL },
	{ "elementheight", ItemParse_elementheight, NULL },
	{ "elementtype", ItemParse_elementtype, NULL },
	{ "elementwidth", ItemParse_elementwidth, NULL },
	{ "enableCvar", ItemParse_enableCvar, NULL },
	{ "feeder", ItemParse_feeder, NULL },
	{ "flag", ItemParse_flag, NULL },
	{ "focusSound", ItemParse_focusSound, NULL },
	{ "font", ItemParse_font, NULL },
	{ "forecolor", ItemParse_forecolor, NULL },
	{ "group", ItemParse_group, NULL },
	{ "hideCvar", ItemParse_hideCvar, NULL },
	{ "horizontalscroll", ItemParse_horizontalscroll, NULL },
	{ "isCharacter", ItemParse_isCharacter, NULL },
	{ "isSaber", ItemParse_isSaber, NULL },
	{ "isSaber2", ItemParse_isSaber2, NULL },
	{ "leaveFocus", ItemParse_leaveFocus, NULL },
	{ "maxChars", ItemParse_maxChars, NULL },
	{ "maxPaintChars", ItemParse_maxPaintChars, NULL },
	{ "model_angle", ItemParse_model_angle, NULL },
	{ "model_fovx", ItemParse_model_fovx, NULL },
	{ "model_fovy", ItemParse_model_fovy, NULL },
	{ "model_origin", ItemParse_model_origin, NULL },
	{ "model_rotation", ItemParse_model_rotation, NULL },
	//rww - g2 begin
	{ "model_g2mins", ItemParse_model_g2mins, NULL },
	{ "model_g2maxs", ItemParse_model_g2maxs, NULL },
	{ "model_g2scale", ItemParse_model_g2scale, NULL },
	{ "model_g2skin", ItemParse_model_g2skin, NULL },
	{ "model_g2anim", ItemParse_model_g2anim, NULL },
	//rww - g2 end
	{ "mouseEnter", ItemParse_mouseEnter, NULL },
	{ "mouseEnterText", ItemParse_mouseEnterText, NULL },
	{ "mouseExit", ItemParse_mouseExit, NULL },
	{ "mouseExitText", ItemParse_mouseExitText, NULL },
	{ "name", ItemParse_name, NULL },
	{ "notselectable", ItemParse_notselectable, NULL },
	{ "onFocus", ItemParse_onFocus, NULL },
	{ "outlinecolor", ItemParse_outlinecolor, NULL },
	{ "ownerdraw", ItemParse_ownerdraw, NULL },
	{ "ownerdrawFlag", ItemParse_ownerdrawFlag, NULL },
	{ "rect", ItemParse_rect, NULL },
	{ "rectcvar", ItemParse_rectcvar, NULL },
	{ "showCvar", ItemParse_showCvar, NULL },
	{ "special", ItemParse_special, NULL },
	{ "style", ItemParse_style, NULL },
	{ "text", ItemParse_text, NULL },
	{ "textalign", ItemParse_textalign, NULL },
	{ "textalignx", ItemParse_textalignx, NULL },
	{ "textaligny", ItemParse_textaligny, NULL },
	{ "textscale", ItemParse_textscale, NULL },
	{ "textstyle", ItemParse_textstyle, NULL },
	{ "text2", ItemParse_text2, NULL },
	{ "text2alignx", ItemParse_text2alignx, NULL },
	{ "text2aligny", ItemParse_text2aligny, NULL },
	{ "type", ItemParse_type, NULL },
	{ "visible", ItemParse_visible, NULL },
	{ "wrapped", ItemParse_wrapped, NULL },

	// Text scroll specific
	{ "maxLineChars", ItemParse_maxLineChars, NULL },
	{ "lineHeight", ItemParse_lineHeight, NULL },
	{ "invertyesno", ItemParse_invertyesno, NULL },
	//JLF MPMOVED
	{ "scrollhidden", ItemParse_scrollhidden, NULL },
	{ "xoffset		", ItemParse_xoffset, NULL },
	{ "cvarSubString", ItemParse_cvarSubString, NULL },
	//JLF end

	{ 0, 0, 0 }
};

keywordHash_t* itemParseKeywordHash[KEYWORDHASH_SIZE];

/*
===============
Item_SetupKeywordHash
===============
*/
void Item_SetupKeywordHash(void)
{
	memset(itemParseKeywordHash, 0, sizeof itemParseKeywordHash);
	for (int i = 0; itemParseKeywords[i].keyword; i++)
	{
		KeywordHash_Add(itemParseKeywordHash, &itemParseKeywords[i]);
	}
}

/*
===============
Item_Parse
===============
*/
static qboolean Item_Parse(const int handle, itemDef_t* item)
{
	pc_token_t token = { 0 };

	if (!trap->PC_ReadToken(handle, &token))
		return qfalse;

	if (*token.string != '{')
	{
		return qfalse;
	}
	while (1)
	{
		if (!trap->PC_ReadToken(handle, &token))
		{
			PC_SourceError(handle, "end of file inside menu item");
			return qfalse;
		}

		if (*token.string == '}')
		{
			return qtrue;
		}

		const keywordHash_t* key = KeywordHash_Find(itemParseKeywordHash, token.string);
		if (!key)
		{
			PC_SourceError(handle, "unknown menu item keyword %s", token.string);
			continue;
		}
		if (!key->func(item, handle))
		{
			PC_SourceError(handle, "couldn't parse menu item keyword %s", token.string);
			return qfalse;
		}
	}
}

keywordHash_t menuParseKeywords[] = {
	{ "appearanceIncrement", MenuParse_appearanceIncrement, NULL },
	{ "backcolor", MenuParse_backcolor, NULL },
	{ "background", MenuParse_background, NULL },
	{ "border", MenuParse_border, NULL },
	{ "bordercolor", MenuParse_bordercolor, NULL },
	{ "borderSize", MenuParse_borderSize, NULL },
	{ "cinematic", MenuParse_cinematic, NULL },
	{ "descAlignment", MenuParse_descAlignment,NULL },
	{ "descColor", MenuParse_descColor, NULL },
	{ "descX", MenuParse_descX, NULL },
	{ "descY", MenuParse_descY, NULL },
	{ "descScale", MenuParse_descScale, NULL },
	{ "disablecolor", MenuParse_disablecolor, NULL },
	{ "fadeAmount", MenuParse_fadeAmount, NULL },
	{ "fadeClamp", MenuParse_fadeClamp, NULL },
	{ "fadeCycle", MenuParse_fadeCycle, NULL },
	{ "focuscolor", MenuParse_focuscolor, NULL },
	{ "font", MenuParse_font, NULL },
	{ "forecolor", MenuParse_forecolor, NULL },
	{ "fullscreen", MenuParse_fullscreen, NULL },
	{ "itemDef", MenuParse_itemDef, NULL },
	{ "name", MenuParse_name, NULL },
	{ "onClose", MenuParse_onClose, NULL },
	//JLFACCEPT MPMOVED
	{ "onAccept", MenuParse_onAccept, NULL },

	{ "onESC", MenuParse_onESC, NULL },
	{ "outOfBoundsClick", MenuParse_outOfBounds, NULL },
	{ "onOpen", MenuParse_onOpen, NULL },
	{ "outlinecolor", MenuParse_outlinecolor, NULL },
	{ "ownerdraw", MenuParse_ownerdraw, NULL },
	{ "ownerdrawFlag", MenuParse_ownerdrawFlag,NULL },
	{ "popup", MenuParse_popup, NULL },
	{ "rect", MenuParse_rect, NULL },
	{ "soundLoop", MenuParse_soundLoop, NULL },
	{ "style", MenuParse_style, NULL },
	{ "visible", MenuParse_visible, NULL },
	{ 0, 0, 0 }
};

keywordHash_t* menuParseKeywordHash[KEYWORDHASH_SIZE];

/*
===============
Menu_SetupKeywordHash
===============
*/
void Menu_SetupKeywordHash(void)
{
	memset(menuParseKeywordHash, 0, sizeof menuParseKeywordHash);
	for (int i = 0; menuParseKeywords[i].keyword; i++)
	{
		KeywordHash_Add(menuParseKeywordHash, &menuParseKeywords[i]);
	}
}

/*
===============
Menu_Parse
===============
*/
static qboolean Menu_Parse(const int inbuffer, menuDef_t* menu)
{
	pc_token_t nest = { 0 };

	if (!trap->PC_ReadToken(inbuffer, &nest))
		return qfalse;
	if (*nest.string != '{')
	{
		return qfalse;
	}

	while (1)
	{
		if (!trap->PC_ReadToken(inbuffer, &nest))
		{
			PC_SourceError(inbuffer, "end of file inside menu");
			return qfalse;
		}

		if (*nest.string == '}')
		{
			return qtrue;
		}

		const keywordHash_t* key = KeywordHash_Find(menuParseKeywordHash, nest.string);
		if (!key)
		{
			PC_SourceError(inbuffer, "unknown menu keyword %s", nest.string);
			continue;
		}
		if (!key->func((itemDef_t*)menu, inbuffer))
		{
			PC_SourceError(inbuffer, "couldn't parse menu keyword %s", nest.string);
			return qfalse;
		}
	}
}

void Menu_Reset(void)
{
	menuCount = 0;
}

displayContextDef_t* Display_GetContext()
{
	return DC;
}

void* Display_CaptureItem(const int x, const int y)
{
	for (int i = 0; i < menuCount; i++)
	{
		// turn off focus each item
		// menu->items[i].window.flags &= ~WINDOW_HASFOCUS;
		if (Rect_ContainsPoint(&Menus[i].window.rect, x, y))
		{
			return &Menus[i];
		}
	}
	return NULL;
}

int Display_CursorType(const int x, const int y)
{
	for (int i = 0; i < menuCount; i++)
	{
		rectDef_t r2 = { 0 };
		r2.x = Menus[i].window.rect.x - 3;
		r2.y = Menus[i].window.rect.y - 3;
		r2.w = r2.h = 7;
		if (Rect_ContainsPoint(&r2, x, y))
		{
			return CURSOR_SIZER;
		}
	}
	return CURSOR_ARROW;
}

void Display_HandleKey(const int key, const qboolean down, const int x, const int y)
{
	menuDef_t* menu = Display_CaptureItem(x, y);
	if (menu == NULL)
	{
		menu = Menu_GetFocused();
	}
	if (menu)
	{
		Menu_HandleKey(menu, key, down);
	}
}

static void Window_CacheContents(const windowDef_t* window)
{
	if (window)
	{
		if (window->cinematicName)
		{
			const int cin = DC->playCinematic(window->cinematicName, 0, 0, 0, 0);
			DC->stopCinematic(cin);
		}
	}
}

static void Item_CacheContents(const itemDef_t* item)
{
	if (item)
	{
		Window_CacheContents(&item->window);
	}
}

static void Menu_CacheContents(const menuDef_t* menu)
{
	if (menu)
	{
		Window_CacheContents(&menu->window);
		for (int i = 0; i < menu->itemCount; i++)
		{
			Item_CacheContents(menu->items[i]);
		}

		if (menu->soundName && *menu->soundName)
		{
			DC->registerSound(menu->soundName);
		}
	}
}

void Display_CacheAll()
{
	for (int i = 0; i < menuCount; i++)
	{
		Menu_CacheContents(&Menus[i]);
	}
}
#endif
