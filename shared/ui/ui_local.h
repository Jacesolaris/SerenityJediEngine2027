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

#pragma once

#ifdef SP_GAME
#include <cstring>
#include <climits>
#endif

#include "qcommon/q_shared.h"
#include "rd-common/tr_types.h"
#ifdef SP_GAME
#include "qcommon/qcommon.h"
#endif
#include "ui/ui_public.h"
#ifndef SP_GAME
#include "client/keycodes.h"
#include "game/bg_public.h"
#endif
#include "ui/ui_shared.h"

#ifdef SP_GAME
constexpr auto MAX_DEFERRED_SCRIPT = 1024;

//
// ui_qmenu.c
//

using uifield_t = struct
{
	int cursor;
	int scroll;
	int widthInChars;
	char buffer[MAX_EDIT_LINE];
	int maxchars;
	int style;
	int textEnum; // Label
	int textcolor; // Normal color
	int textcolor2; // Highlight color
};

extern void Menu_Cache();

//
// ui_field.c
//
extern void Field_Clear(field_t* edit);
extern void Field_CharEvent(field_t* edit, int ch);
extern void Field_Draw(field_t* edit, int x, int y, int width, qboolean showCursor, qboolean noColorEscape);

//
// ui_menu.c
//
extern void UI_MainMenu();
extern void UI_MainplusjkaMenu();
extern void UI_MainplusjkoMenu();
extern void UI_MainplusbothMenu();
extern void UI_InGameMenu(const char* menuID);
extern void AssetCache();
extern void UI_DataPadMenu();

//
// ui_connect.c
//
extern void UI_DrawConnect(const char* servername, const char* updateInfoString);
extern void UI_UpdateConnectionString(const char* string);
extern void UI_UpdateConnectionMessageString(const char* string);

//
// ui_atoms.c
//

constexpr auto UI_FADEOUT = 0;
constexpr auto UI_FADEIN = 1;

using uiStatic_t = struct
{
	int frametime;
	int realtime;
	int cursorx;
	int cursory;

	glconfig_t glconfig;
	qboolean debugMode;
	qhandle_t whiteShader;
	qhandle_t menuBackShader;
	qhandle_t cursor;
	float scalex;
	float scaley;
	//float				bias;
	qboolean firstdraw;
};

extern void UI_FillRect(float x, float y, float width, float height, const float* color);
extern void UI_DrawHandlePic(float x, float y, float w, float h, qhandle_t hShader);
extern void UI_UpdateScreen();
extern int UI_RegisterFont(const char* fontName);
extern void UI_SetColor(const float* rgba);
extern char* UI_Cvar_VariableString(const char* name);

extern uiStatic_t uis;
extern uiimport_t ui;

constexpr auto MAX_MOVIES = 2048;
constexpr auto MAX_MODS = 128;

using modInfo_t = struct
{
	const char* modName;
	const char* modDescr;
};

constexpr auto SKIN_LENGTH = 16;
constexpr auto ACTION_BUFFER_SIZE = 128;

using skinName_t = struct
{
	char name[SKIN_LENGTH];
};

// the saber builder (from JA Enhanced): a hilt built from part skins, listed in ext_data/sabers/*.csab
constexpr auto MAX_CUSTOM_SABER_PARTS = 5;

using saberPartSkin_t = struct
{
#else
// ui_cvar.c
#define XCVAR_PROTO
#include "ui/ui_xcvar.h"
#undef XCVAR_PROTO
void UI_RegisterCvars(void);
void UI_UpdateCvars(void);

#define MAX_FORCE_CONFIGS		128
#define MAX_SABER_HILTS			512 //64

#define MAX_HOLOCRON_TYPES		10

//
// ui_main.c
//
qboolean UI_FeederSelection(float feederFloat, int index, itemDef_t* item);
void UI_Report(void);
void UI_Load(void);
void UI_LoadMenus(const char* menuFile, const qboolean reset);
void UI_LoadArenas(void);
void UI_LoadSPArenas(void);
void UI_LoadForceConfig_List(void);

//
// ui_players.c
//

//FIXME ripped from cg_local.h
typedef struct lerpFrame_s {
	int			oldFrame;
	int			oldFrameTime;		// time when ->oldFrame was exactly on

	int			frame;
	int			frameTime;			// time when ->frame will be exactly on

	float		backlerp;

	float		yawAngle;
	qboolean	yawing;
	float		pitchAngle;
	qboolean	pitching;

	int			animationNumber;
	animation_t* animation;
	int			animationTime;		// time when the first frame of the animation will be exact
} lerpFrame_t;

typedef struct playerInfo_s {
	// model info
	qhandle_t		legsModel;
	qhandle_t		legsSkin;
	lerpFrame_t		legs;

	qhandle_t		torsoModel;
	qhandle_t		torsoSkin;
	lerpFrame_t		torso;

	//	qhandle_t		headModel;
	//	qhandle_t		headSkin;

	animation_t		animations[MAX_TOTALANIMATIONS];

	qhandle_t		weaponModel;
	qhandle_t		barrelModel;
	qhandle_t		flashModel;
	vec3_t			flashDlightColor;
	int				muzzleFlashTime;

	// currently in use drawing parms
	vec3_t			viewAngles;
	vec3_t			moveAngles;
	weapon_t		currentWeapon;
	int				legsAnim;
	int				torsoAnim;

	// animation vars
	weapon_t		weapon;
	weapon_t		lastWeapon;
	weapon_t		pendingWeapon;
	int				weaponTimer;
	int				pendingLegsAnim;
	int				torsoAnimationTimer;

	int				pendingTorsoAnim;
	int				legsAnimationTimer;

	qboolean		chat;
	qboolean		newModel;

	qboolean		barrelSpinning;
	float			barrelAngle;
	int				barrelTime;

	int				realWeapon;
	int				muzzleOverheatTime;
} playerInfo_t;

// new ui stuff
#define MAX_ALIASES				64
#define MAX_TEAMS				64
#define MAX_GAMETYPES			16
#define MAX_MAPS				1024
#define PLAYERS_PER_TEAM		8 //5
#define MAX_PINGREQUESTS		32
#define MAX_DISPLAY_SERVERS		2048
#define MAX_SERVERSTATUS_LINES	128
#define MAX_SERVERSTATUS_TEXT	4096 //1024
#define MAX_FOUNDPLAYER_SERVERS	16
#define TEAM_MEMBERS			8//5
#define MAPS_PER_TIER			3
#define MAX_TIERS				16
#define MAX_MODS				128
#define MAX_DEMOS				2048 // 256
#define MAX_MOVIES				2048 // 256
#define MAX_Q3PLAYERMODELS		8192 //256

#define DEMO_DIRECTORY "demos"
#define DEMO_EXTENSION "dm_"
#define MAX_DEMOLIST (MAX_DEMOS * MAX_QPATH)

#define MAX_SCROLLTEXT_SIZE		4096
#define MAX_SCROLLTEXT_LINES	64

typedef struct aliasInfo_s {
	const char* name;
	const char* ai;
	const char* action;
} aliasInfo_t;

typedef struct teamInfo_s {
	const char* teamName;
	const char* imageName;
	const char* teamMembers[TEAM_MEMBERS];
	qhandle_t teamIcon;
	qhandle_t teamIcon_Metal;
	qhandle_t teamIcon_Name;
	int cinematic;
} teamInfo_t;

typedef struct gameTypeInfo_s {
	const char* gameType;
	int gtEnum;
} gameTypeInfo_t;

typedef struct mapInfo_s {
	const char* mapName;
	const char* mapLoadName;
	const char* imageName;
	const char* opponentName;
	int teamMembers;
	int typeBits;
	int cinematic;
	int timeToBeat[MAX_GAMETYPES];
	qhandle_t levelShot;
	qboolean active;
} mapInfo_t;

typedef struct tierInfo_s {
	const char* tierName;
	const char* maps[MAPS_PER_TIER];
	int gameTypes[MAPS_PER_TIER];
	qhandle_t mapHandles[MAPS_PER_TIER];
} tierInfo_t;

typedef struct serverFilter_s {
	const char* description;
	const char* basedir;
} serverFilter_t;

typedef struct pinglist_s {
	char	adrstr[MAX_ADDRESSLENGTH];
	int		start;
} pinglist_t;

typedef struct serverStatus_s {
	pinglist_t pingList[MAX_PINGREQUESTS];
	int		numqueriedservers;
	int		currentping;
	int		nextpingtime;
	int		maxservers;
	int		refreshtime;
	int		numServers;
	int		sortKey;
	int		sortDir;
	int		lastCount;
	qboolean refreshActive;
	int		currentServer;
	int		displayServers[MAX_DISPLAY_SERVERS];
	int		numDisplayServers;
	int		numPlayersOnServers;
	int		nextDisplayRefresh;
	int		nextSortTime;
	qhandle_t currentServerPreview;
	int		currentServerCinematic;
	int		motdLen;
	int		motdWidth;
	int		motdPaintX;
	int		motdPaintX2;
	int		motdOffset;
	int		motdTime;
	char	motd[MAX_STRING_CHARS];
} serverStatus_t;

typedef struct pendingServer_s {
	char		adrstr[MAX_ADDRESSLENGTH];
	char		name[MAX_ADDRESSLENGTH];
	int			startTime;
	int			serverNum;
	qboolean	valid;
} pendingServer_t;

typedef struct pendingServerStatus_s {
	int num;
	pendingServer_t server[MAX_SERVERSTATUSREQUESTS];
} pendingServerStatus_t;

typedef struct serverStatusInfo_s {
	char address[MAX_ADDRESSLENGTH];
	char* lines[MAX_SERVERSTATUS_LINES][4];
	char text[MAX_SERVERSTATUS_TEXT];
	char pings[MAX_SERVERSTATUS_LINES * 3]; // TaystJK fix: one entry per status line (was MAX_CLIENTS: overflow on big servers)
	int numLines;
} serverStatusInfo_t;

typedef struct modInfo_s {
	const char* modName;
	const char* modDescr;
} modInfo_t;

#define SKIN_LENGTH			16
#define ACTION_BUFFER_SIZE	128

typedef struct {
	char name[SKIN_LENGTH];
} skinName_t;

typedef struct {
	char shader[MAX_QPATH];
	char actionText[ACTION_BUFFER_SIZE];
} playerColor_t;

// the saber builder (from JA Enhanced): a hilt built from part skins, listed in ext_data/sabers/*.csab
#define MAX_CUSTOM_SABER_PARTS	5

typedef struct saberPartSkin_s {
#endif
	char name[32]; // the header shown in the menu (@SPMOD_EMITTER...)
	char desc[64]; // its description
	char root[16]; // the skin file prefix, e.g. "em_"
	int count;
	int max;
	skinName_t* skins; // em_1, em_2...
#ifdef SP_GAME
};

using customSaberInfo_t = struct
{
#else
} saberPartSkin_t;

typedef struct customSaberInfo_s {
#endif
	char SaberName[64]; // the .sab entry
	char SaberLongName[64]; // shown in the hilt lists
	char FolderName[MAX_QPATH]; // models/weapons2/<FolderName>/
	saberPartSkin_t Skin[MAX_CUSTOM_SABER_PARTS];
	qboolean isStaff;
#ifdef SP_GAME
};

using playerColor_t = struct
{
	char shader[MAX_QPATH];
	char actionText[ACTION_BUFFER_SIZE];
};

using playerSpeciesInfo_t = struct
{
	char Name[64];
#else
} customSaberInfo_t;

typedef struct playerSpeciesInfo_s {
	char		Name[MAX_QPATH];
#endif
	int SkinHeadCount;
	int SkinHeadMax;
	skinName_t* SkinHead;
	int SkinTorsoCount;
	int SkinTorsoMax;
	skinName_t* SkinTorso;
	int SkinLegCount;
	int SkinLegMax;
	skinName_t* SkinLeg;
	int ColorMax;
	int ColorCount;
	playerColor_t* Color;
#ifdef SP_GAME
};

using uiInfo_t = struct
{
	displayContextDef_t uiDC;

	int effectsColor;
	int currentCrosshair;

	modInfo_t modList[MAX_MODS];
	int modIndex;
	int modCount;
#else
} playerSpeciesInfo_t;

typedef struct uiInfo_s {
	displayContextDef_t		uiDC;

	int						characterCount;
	int						botIndex;

	int						aliasCount;
	aliasInfo_t				aliasList[MAX_ALIASES];

	int						teamCount;
	teamInfo_t				teamList[MAX_TEAMS];

	int						numGameTypes;
	gameTypeInfo_t			gameTypes[MAX_GAMETYPES];

	int						numJoinGameTypes;
	gameTypeInfo_t			joinGameTypes[MAX_GAMETYPES];

	int						redBlue;
	int						playerCount;
	int						myTeamCount;
	int						teamIndex;
	int						playerRefresh;
	int						playerIndex;
	int						playerNumber;
	qboolean				teamLeader;
	char					playerNames[MAX_CLIENTS][MAX_NETNAME];
	char					teamNames[MAX_CLIENTS][MAX_TEAMNAME];
	int						teamclientNums[MAX_CLIENTS];

	int						playerIndexes[MAX_CLIENTS]; //so we can vote-kick by index

	int						mapCount;
	mapInfo_t				mapList[MAX_MAPS];

	int						tierCount;
	tierInfo_t				tierList[MAX_TIERS];

	int						skillIndex;

	modInfo_t				modList[MAX_MODS];
	int						modCount;
	int						modIndex;

	char					demoList[MAX_DEMOS][MAX_QPATH];
	int						demoCount;
	int						demoIndex;
	int						loadedDemos;

	const char* movieList[MAX_MOVIES];
	int						movieCount;
	int						movieIndex;
	int						previewMovie;

	char					scrolltext[MAX_SCROLLTEXT_SIZE];
	const char* scrolltextLine[MAX_SCROLLTEXT_LINES];
	int						scrolltextLineCount;

	serverStatus_t			serverStatus;

	// for the showing the status of a server
	char					serverStatusAddress[MAX_ADDRESSLENGTH];
	serverStatusInfo_t		serverStatusInfo;
	int						nextServerStatusRefresh;

	// to retrieve the status of server to find a player
	pendingServerStatus_t	pendingServerStatus;
	char					findPlayerName[MAX_STRING_CHARS];
	char					foundPlayerServerAddresses[MAX_FOUNDPLAYER_SERVERS][MAX_ADDRESSLENGTH];
	char					foundPlayerServerNames[MAX_FOUNDPLAYER_SERVERS][MAX_ADDRESSLENGTH];
	int						currentFoundPlayerServer;
	int						numFoundPlayerServers;
	int						nextFindPlayerRefresh;

	int						currentCrosshair;

	int						q3HeadCount;
	char					q3HeadNames[MAX_Q3PLAYERMODELS][1024];
	qhandle_t				q3HeadIcons[MAX_Q3PLAYERMODELS];
	int						q3SelectedHead;

	int						forceConfigCount;
	int						forceConfigSelected;
	char					forceConfigNames[MAX_FORCE_CONFIGS][128];
	qboolean				forceConfigSide[MAX_FORCE_CONFIGS]; //true if it's a light side config, false if dark side
	int						forceConfigDarkIndexBegin; //mark the index number dark configs start at
	int						forceConfigLightIndexBegin; //mark the index number light configs start at

	qboolean				inGameLoad;
#endif

	int playerSpeciesMax;
	int playerSpeciesCount;
	playerSpeciesInfo_t* playerSpecies;
	int playerSpeciesIndex;

#ifdef SP_GAME
	int customSabersMax; // the saber builder
	int customSabersCount;
	customSaberInfo_t* customSabers;
	int customSabersIndex;
	int customSabers2Index;

	char deferredScript[MAX_DEFERRED_SCRIPT];
	itemDef_t* deferredScriptItem;

	itemDef_t* runScriptItem;

	qboolean inGameLoad;
	// Used by Force Power allocation screen
	short forcePowerUpdated; // Enum of which power had the point allocated
	// Used by Weapon allocation screen
	short selectedWeapon1; // 1st weapon chosen
	char selectedWeapon1ItemName[64]; // Item name of weapon chosen
	int selectedWeapon1AmmoIndex; // Holds index to ammo
	short selectedWeapon2; // 2nd weapon chosen
	char selectedWeapon2ItemName[64]; // Item name of weapon chosen
	int selectedWeapon2AmmoIndex; // Holds index to ammo
	short selectedThrowWeapon; // throwable weapon chosen
	char selectedThrowWeaponItemName[64]; // Item name of weapon chosen
	int selectedThrowWeaponAmmoIndex; // Holds index to ammo

	itemDef_t* weapon1ItemButton;
	qhandle_t litWeapon1Icon;
	qhandle_t unlitWeapon1Icon;
	itemDef_t* weapon2ItemButton;
	qhandle_t litWeapon2Icon;
	qhandle_t unlitWeapon2Icon;

	itemDef_t* weaponThrowButton;
	qhandle_t litThrowableIcon;
	qhandle_t unlitThrowableIcon;
#endif
	short movesTitleIndex;
	const char* movesBaseAnim;
	int moveAnimTime;
	int languageCount;
	int languageCountIndex;

#ifdef SP_GAME
	int forcePowerLevel[NUM_FORCE_POWERS];
};

extern uiInfo_t uiInfo;

//
// ui_main.c
//
void _UI_Init(qboolean inGameLoad);
void _UI_DrawRect(float x, float y, float width, float height, float size, const float* color);
void _UI_MouseEvent(int dx, int dy);
void _UI_KeyEvent(int key, qboolean down);
void UI_Report();

extern char GoToMenu[];

//
// ui_syscalls.c
//
int trap_CIN_PlayCinematic(const char* arg0, int xpos, int ypos, int width, int height, int bits,
	const char* psAudioFile /* = NULL */);
int trap_CIN_StopCinematic(int handle);
float trap_Cvar_VariableValue(const char* var_name);
void trap_GetGlconfig(glconfig_t* glconfig);
void trap_Key_ClearStates();
int trap_Key_GetCatcher();
qboolean trap_Key_GetOverstrikeMode();
void trap_Key_SetBinding(int keynum, const char* binding);
void trap_Key_SetCatcher(int catcher);
void trap_Key_SetOverstrikeMode(qboolean state);
void trap_R_DrawStretchPic(float x, float y, float w, float h, float s1, float t1, float s2, float t2,
	qhandle_t hShader);
void trap_R_ModelBounds(clipHandle_t model, vec3_t mins, vec3_t maxs);
void trap_R_SetColor(const float* rgba);
void trap_R_ClearScene();
void trap_R_AddRefEntityToScene(const refEntity_t* re);
void trap_R_RenderScene(const refdef_t* fd);
void trap_S_StopSounds();
sfxHandle_t trap_S_RegisterSound(const char* sample, qboolean compressed);
void trap_S_StartLocalSound(sfxHandle_t sfx, int channelNum);

void _UI_Refresh(int realtime);
#else
	int                     holocronIndex;
	const char* holocronNames[MAX_HOLOCRON_TYPES];
	int                     holocronCount;

	// the saber builder (from JA Enhanced)
	int						customSabersMax;
	int						customSabersCount;
	customSaberInfo_t* customSabers;
	int						customSabersIndex;
	int						customSabers2Index;
} uiInfo_t;
extern uiInfo_t uiInfo;

qboolean	UI_ConsoleCommand(int realTime);
void		UI_DrawHandlePic(float x, float y, float w, float h, qhandle_t hShader);
void		UI_FillRect(float x, float y, float width, float height, const float* color);
char* UI_Cvar_VariableString(const char* name);

//
// ui_gameinfo.c
//

int UI_GetNumBots(void);
void UI_LoadBots(void);
char* UI_GetBotNameByNumber(int num);

//
// ui_saber.c
//

qboolean UI_SaberModelForSaber(const char* saber_name, char* saberModel);
qboolean UI_SaberTypeForSaber(const char* saber_name, char* saberType);

// new ui

extern uiImport_t* trap;
#endif
