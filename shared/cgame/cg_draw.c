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

#include "game/shr_names.h"
#include "cgame/cgi_names.h"

#ifdef SP_GAME
// cg_draw.c -- draw all of the graphical elements during
// active (after loading) game play

#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"
#include "game/objectives.h"
#include "game/g_vehicles.h"
#include "game/wp_saber.h"

extern vmCvar_t cg_debugHealthBars;
extern vmCvar_t cg_drawblockpointbar;
extern vmCvar_t cg_drawStaminaBar;

extern vmCvar_t cg_newgameplusJKA;
extern vmCvar_t cg_newgameplusJKO;
extern vmCvar_t cg_com_outcast;

extern Vehicle_t* G_IsRidingVehicle(const gentity_t* ent);

void CG_DrawIconBackground();
void cg_draw_inventory_select();
void CG_DrawForceSelect();
qboolean CG_WorldCoordToScreenCoord(vec3_t world_coord, int* x, int* y);
#else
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

// cg_draw.c -- draw all of the graphical elements during
// active (after loading) gameplay

#include "cgame/cg_local.h"

#include "game/bg_saga.h"

#include "ui/ui_shared.h"
#include "ui/ui_public.h"

extern float CG_RadiusForCent(const centity_t* cent);
#endif
qboolean CG_WorldCoordToScreenCoordFloat(vec3_t world_coord, float* x, float* y);
#ifdef SP_GAME
extern qboolean PM_DeathCinAnim(int anim);

extern float g_crosshairEntDist;
extern int g_crosshairSameEntTime;
extern int g_crosshairEntNum;
extern int g_crosshairEntTime;
qboolean cg_forceCrosshair = qfalse;

// bad cheating
extern int g_rocketLockEntNum;
extern int g_rocketLockTime;
extern int g_rocketSlackTime;

vec3_t vfwd;
vec3_t vright;
vec3_t vup;
vec3_t vfwd_n;
vec3_t vright_n;
vec3_t vup_n;
int infoStringCount;

int cgRageTime = 0;
int cgRageFadeTime = 0;
float cgRageFadeVal = 0;

int cgRageRecTime = 0;
int cgRageRecFadeTime = 0;
float cgRageRecFadeVal = 0;

int cgAbsorbTime = 0;
int cgAbsorbFadeTime = 0;
float cgAbsorbFadeVal = 0;

int cgProtectTime = 0;
int cgProtectFadeTime = 0;
float cgProtectFadeVal = 0;
//===============================================================

//jk2 hud
vec4_t bluehudtint = { 0.5, 0.5, 1.0, 1.0 };
vec4_t redhudtint = { 1.0, 0.5, 0.5, 1.0 };
float* hudTintColor;
/*
================
CG_DrawMessageLit
================
*/
static void CG_DrawMessageLit(const int x, const int y)
{
	cgi_R_SetColor(colorTable[CT_WHITE]);

	if (cg.missionInfoFlashTime > cg.time)
	{
		if (!(cg.time / 600 & 1))
		{
			if (!cg.messageLitActive)
			{
				cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
				cg.messageLitActive = qtrue;
			}

			cgi_R_SetColor(colorTable[CT_HUD_RED]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOn);
		}
		else
		{
			cg.messageLitActive = qfalse;
		}
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOff);
}

/*
================
CG_DrawForcePower

Draw the force power graphics (tics) and the force power numeric amount. Any tics that are partial will
be alphaed out.
================
*/

static void CG_Draw_JKA_ForcePower(const centity_t* cent, const float hud_ratio)
{
	qboolean flash = qfalse;
	vec4_t calc_color = {};
	float extra = 0, percent = 0.0f;

	if (!cent->gent->client->ps.forcePowersKnown || G_IsRidingVehicle(cent->gent))
	{
#else
qboolean CG_CalcmuzzlePoint(int entityNum, vec3_t muzzle);
static void CG_DrawSiegeDeathTimer(int timeRemaining);
void CG_DrawDuelistHealth(float x, float y, float w, float h, int duelist);
extern qboolean PM_DeathCinAnim(int anim);

// used for scoreboard
extern displayContextDef_t cgDC;

int sortedTeamPlayers[TEAM_MAXOVERLAY];
int numSortedTeamPlayers;

int lastvalidlockdif;

extern float zoomFov; //this has to be global client-side

char systemChat[256];
char teamChat1[256];
char teamChat2[256];

// The time at which you died and the time it will take for you to rejoin game.
int cg_siegeDeathTime = 0;

#define MAX_HUD_TICS 4
#define MAX_SJEHUD_TICS 15

const char* armorTicName[MAX_HUD_TICS] =
{
	"armor_tic1MP",
	"armor_tic2MP",
	"armor_tic3MP",
	"armor_tic4MP",
};

const char* healthTicName[MAX_HUD_TICS] =
{
	"health_tic1MP",
	"health_tic2MP",
	"health_tic3MP",
	"health_tic4MP",
};

const char* forceTicName[MAX_HUD_TICS] =
{
	"force_tic1MP",
	"force_tic2MP",
	"force_tic3MP",
	"force_tic4MP",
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

const char* ammoTicName[MAX_HUD_TICS] =
{
	"ammo_tic1MP",
	"ammo_tic2MP",
	"ammo_tic3MP",
	"ammo_tic4MP",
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

const char* mishapTics[MAX_HUD_TICS] =
{
	"mishap_tic1",
	"mishap_tic2",
	"mishap_tic3",
	"mishap_tic4",
};

const char* sabfatticS[MAX_SJEHUD_TICS] =
{
	"sabfat_tic1",
	"sabfat_tic2",
	"sabfat_tic3",
	"sabfat_tic4",
	"sabfat_tic5",
	"sabfat_tic6",
	"sabfat_tic7",
	"sabfat_tic8",
	"sabfat_tic9",
	"sabfat_tic10",
	"sabfat_tic11",
	"sabfat_tic12",
	"sabfat_tic13",
	"sabfat_tic14",
	"sabfat_tic15",
};

char* showPowersName[] =
{
	"HEAL2", //FP_HEAL
	"JUMP2", //FP_LEVITATION
	"SPEED2", //FP_SPEED
	"PUSH2", //FP_PUSH
	"PULL2", //FP_PULL
	"MINDTRICK2", //FP_TELEPTAHY
	"GRIP2", //FP_GRIP
	"LIGHTNING2", //FP_LIGHTNING
	"DARK_RAGE2", //FP_RAGE
	"PROTECT2", //FP_PROTECT
	"ABSORB2", //FP_ABSORB
	"TEAM_HEAL2", //FP_TEAM_HEAL
	"TEAM_REPLENISH2", //FP_TEAM_FORCE
	"DRAIN2", //FP_DRAIN
	"SEEING2", //FP_SEE
	"SABER_OFFENSE2", //FP_SABER_OFFENSE
	"SABER_DEFENSE2", //FP_SABER_DEFENSE
	"SABER_THROW2", //FP_SABERTHROW
	"STASIS2", //FP_STASIS (SP_INGAME strings, as SP)
	"DESTRUCTION2", //FP_DESTRUCTION
	"GRASP2", //FP_GRASP
	"REPULSE2", //FP_REPULSE
	"LIGHTNING_STRIKE2", //FP_LIGHTNING_STRIKE
	"FEAR2", //FP_FEAR
	"DEADLYSIGHT2", //FP_DEADLYSIGHT
	"BLAST2", //FP_BLAST
	"INSANITY2", //FP_INSANITY
	"BLINDING2", //FP_BLINDING
	"DARKSTASIS_NAME", //FP_DARK_STASIS (its own strings/English/darkstasis.str: CG_GetStringEdString)
	"PROJECTION_NAME", //FP_PROJECTION (its own strings/English/projection.str: CG_GetStringEdString)
	NULL
};

//Called from UI shared code. For now we'll just redirect to the normal anim load function.

int UI_ParseAnimationFile(const char* filename, animation_t* animset, const qboolean is_humanoid)
{
	return bg_parse_animation_file(filename, animset, is_humanoid);
}

int MenuFontToHandle(const int i_menu_font)
{
	switch (i_menu_font)
	{
	case FONT_SMALL: return cgDC.Assets.qhSmallFont;
	case FONT_SMALL2: return cgDC.Assets.qhSmall2Font;
	case FONT_MEDIUM: return cgDC.Assets.qhMediumFont;
	case FONT_LARGE: return cgDC.Assets.qhMediumFont; //cgDC.Assets.qhBigFont;
	default:;
		//fixme? Big fonr isn't registered...?
	}

	return cgDC.Assets.qhMediumFont;
}

int CG_Text_Width(const char* text, const float scale, const int i_menu_font)
{
	const int i_font_index = MenuFontToHandle(i_menu_font);

	return trap->R_Font_StrLenPixels(text, i_font_index, scale);
}

int CG_Text_Height(const char* text, const float scale, const int i_menu_font)
{
	const int i_font_index = MenuFontToHandle(i_menu_font);

	return trap->R_Font_HeightPixels(i_font_index, scale);
}

#include "qcommon/qfiles.h"	// for STYLE_BLINK etc

void CG_Text_Paint(const float x, const float y, const float scale, vec4_t color, const char* text, float adjust,
	const int limit, const int style,
	const int i_menu_font)
{
	int i_style_or = 0;
	const int i_font_index = MenuFontToHandle(i_menu_font);

	switch (style)
	{
	case ITEM_TEXTSTYLE_NORMAL: i_style_or = 0;
		break; // JK2 normal text
	case ITEM_TEXTSTYLE_BLINK: i_style_or = STYLE_BLINK;
		break; // JK2 fast blinking
	case ITEM_TEXTSTYLE_PULSE: i_style_or = STYLE_BLINK;
		break; // JK2 slow pulsing
	case ITEM_TEXTSTYLE_SHADOWED: i_style_or = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	case ITEM_TEXTSTYLE_OUTLINED: i_style_or = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	case ITEM_TEXTSTYLE_OUTLINESHADOWED: i_style_or = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	case ITEM_TEXTSTYLE_SHADOWEDMORE: i_style_or = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	default:;
	}

	trap->R_Font_DrawString(x, // int ox
		y, // int oy
		text, // const char *text
		color, // paletteRGBA_c c
		i_style_or | i_font_index, // const int iFontHandle
		!limit ? -1 : limit, // iCharLimit (-1 = none)
		scale // const float scale = 1.0f
	);
}

/*
Missions, the light amp goggles (2026-12-13; the key "la_zoom", cg_servercmds.c CG_LAGoggles_f): SP's goggle frame
(code/cgame/cg_draw.cpp, cg.zoomMode 3) over a faint green tint - the static in the window, the side scale with its
bracket and the arrow that drifts along it, the pulsing dot and the dark mask around the window. No battery here: SP's
batteryCharge has no MP twin. The HUD stays (SP hides it with the goggles on): in a mission with others a player wants
to see his health. Off by itself when I die, watch or zoom.
*/
static void CG_DrawLAGoggles(void)
{
	static qhandle_t window = 0, sideBit = 0, bracket = 0, arrow = 0, mask = 0;
	static qboolean registered = qfalse;
	vec4_t color = { 0.3f, 1.0f, 0.3f, 0.10f };

	if (!cg.laGoggles || !cg.snap)
	{
		return;
	}
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0 || cg.snap->ps.pm_type == PM_SPECTATOR
		|| cg.snap->ps.pm_type == PM_INTERMISSION || cg.predictedPlayerState.zoomMode)
	{
		cg.laGoggles = qfalse;
		return;
	}
	if (!registered)
	{
		window = trap->R_RegisterShaderNoMip("gfx/2d/lagogglesWindow");
		sideBit = trap->R_RegisterShaderNoMip("gfx/2d/side_bit");
		bracket = trap->R_RegisterShaderNoMip("gfx/2d/bracket");
		arrow = trap->R_RegisterShaderNoMip("gfx/2d/bracket2");
		mask = trap->R_RegisterShaderNoMip("gfx/2d/amp_mask");
		registered = qtrue;
	}
	CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, color);

	trap->R_SetColor(colorTable[CT_WHITE]);
	if (window)
	{
		CG_DrawPic(34, 29, 580, 410, window);
	}
	if (sideBit)
	{
		CG_DrawPic(570, 140, 12, 160, sideBit);
	}
	color[0] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.2f; // (flickery, as SP)
	color[1] = 0.8f + Q_flrand(-1.0f, 1.0f) * 0.2f;
	color[2] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.2f;
	color[3] = 1.0f;
	trap->R_SetColor(color);
	if (bracket)
	{
		CG_DrawPic(565, 220, 22, 8, bracket);
	}
	if (arrow)
	{
		CG_DrawPic(558, 220 + cos(cg.time * 0.0004f) * 40 + sin(cg.time * 0.0013f + 1) * 20 + sin(cg.time * 0.0021f) * 5, 14, 5,
			arrow);
	}
	color[0] = sin(cg.time * 0.01f) * 0.5f + 0.5f; // (the pulsing dot, as SP)
	color[0] = color[0] * color[0];
	color[1] = color[2] = color[0];
	trap->R_SetColor(color);
	CG_DrawPic(65, 94, 16, 16, cgs.media.binocularCircle);
	trap->R_SetColor(NULL);
	if (mask)
	{
		CG_DrawPic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, mask);
	}
}

/*
================
CG_Draw3DModel

================
*/
void CG_Draw3DModel(const float x, const float y, const float w, const float h, const qhandle_t model, void* ghoul2,
	const int g2_radius, const qhandle_t skin,
	vec3_t origin, vec3_t angles)
{
	refdef_t refdef = { 0 };
	refEntity_t ent = { 0 };

	if (!cg_draw3DIcons.integer || !cg_drawIcons.integer)
	{
		return;
	}

	memset(&refdef, 0, sizeof refdef);

	memset(&ent, 0, sizeof ent);
	AnglesToAxis(angles, ent.axis);
	VectorCopy(origin, ent.origin);
	ent.hModel = model;
	ent.ghoul2 = ghoul2;
	ent.radius = g2_radius;
	ent.customSkin = skin;
	ent.renderfx = RF_NOSHADOW; // no stencil shadows

	refdef.rdflags = RDF_NOWORLDMODEL;

	AxisClear(refdef.viewaxis);

	refdef.fov_x = 30;
	refdef.fov_y = 30;

	refdef.x = x;
	refdef.y = y;
	refdef.width = w;
	refdef.height = h;

	refdef.time = cg.time;

	trap->R_ClearScene();
	trap->R_AddRefEntityToScene(&ent);
	trap->R_RenderScene(&refdef);
}

/*
================
CG_DrawHead

Used for both the status bar and the scoreboard
================
*/
void CG_DrawHead(const float x, const float y, const float w, const float h, const int clientNum)
{
	if (clientNum >= MAX_CLIENTS)
	{
		//npc?
		return;
	}

	const clientInfo_t* ci = &cgs.clientinfo[clientNum];

	CG_DrawPic(x, y, w, h, ci->modelIcon);

	// if they are deferred, draw a cross out
	if (ci->deferred)
	{
		CG_DrawPic(x, y, w, h, cgs.media.deferShader);
	}
}

/*
================
CG_DrawFlagModel

Used for both the status bar and the scoreboard
================
*/
void CG_DrawFlagModel(float x, float y, float w, float h, const int team, const qboolean force_2d)
{
	if (!force_2d && cg_draw3DIcons.integer)
	{
		qhandle_t handle = 0;
		vec3_t maxs = { 0 };
		vec3_t mins = { 0 };
		vec3_t angles = { 0 };
		vec3_t origin = { 0 };
		x *= cgs.screenXScale;
		y *= cgs.screenYScale;
		w *= cgs.screenXScale;
		h *= cgs.screenYScale;

		VectorClear(angles);

		const qhandle_t cm = cgs.media.redFlagModel;

		// offset the origin y and z to center the flag
		trap->R_ModelBounds(cm, mins, maxs);

		origin[2] = -0.5f * (mins[2] + maxs[2]);
		origin[1] = 0.5f * (mins[1] + maxs[1]);

		// calculate distance so the flag nearly fills the box
		// assume heads are taller than wide
		const float len = 0.5f * (maxs[2] - mins[2]);
		origin[0] = len / 0.268; // len / tan( fov/2 )

		angles[YAW] = 60 * sin(cg.time / 2000.0);

		if (team == TEAM_RED)
		{
			handle = cgs.media.redFlagModel;
		}
		else if (team == TEAM_BLUE)
		{
			handle = cgs.media.blueFlagModel;
		}
		else if (team == TEAM_FREE)
		{
			handle = 0; //cgs.media.neutralFlagModel;
		}
		else
		{
			return;
		}
		CG_Draw3DModel(x, y, w, h, handle, NULL, 0, 0, origin, angles);
	}
	else if (cg_drawIcons.integer)
	{
		gitem_t* item = NULL;

		if (team == TEAM_RED)
		{
			item = BG_FindItemForPowerup(PW_REDFLAG);
		}
		else if (team == TEAM_BLUE)
		{
			item = BG_FindItemForPowerup(PW_BLUEFLAG);
		}
		else if (team == TEAM_FREE)
		{
			item = BG_FindItemForPowerup(PW_NEUTRALFLAG);
		}
		else
		{
			return;
		}
		if (item)
		{
			CG_DrawPic(x, y, w, h, cg_items[ITEM_INDEX(item)].icon);
		}
	}
}

static void CG_DrawJK2CusArmor(const centity_t* cent, const int x, const int y)
{
	vec4_t calc_color = { 0 };

	const playerState_t* ps = &cg.snap->ps;

	//	Outer Armor circular
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));

	int armor = ps->stats[STAT_ARMOR];

	if (armor > ps->stats[STAT_MAX_HEALTH])
	{
		armor = ps->stats[STAT_MAX_HEALTH];
	}

	const float hold = armor - (ps->stats[STAT_MAX_HEALTH] / 2.0f);
	float armor_percent = hold / (ps->stats[STAT_MAX_HEALTH] / 2.0f);
	if (armor_percent < 0)
	{
		armor_percent = 0;
	}
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	trap->R_SetColor(calc_color);
	CG_DrawPic(x + 2, y - 2, 80, 80, cgs.media.JK2HUDArmor1);

	// Inner Armor circular
	if (armor_percent > 0)
	{
		armor_percent = 1;
	}
	else
	{
		armor_percent = (float)ps->stats[STAT_ARMOR] / (ps->stats[STAT_MAX_HEALTH] / 2.0f);
	}
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	trap->R_SetColor(calc_color);
	CG_DrawPic(x + 2, y - 2, 80, 80, cgs.media.JK2HUDArmor2); //	Inner Armor circular

	if (ps->stats[STAT_ARMOR]) // Is there armor? Draw the HUD Armor TIC
	{
		// Make tic flash if inner armor is at 50% (25% of full armor)
		if (armor_percent < .5) // Do whatever the flash timer says
		{
			if (cg.HUDTickFlashTime < cg.time) // Flip at the same time
			{
				cg.HUDTickFlashTime = cg.time + 100;
				if (cg.HUDArmorFlag)
				{
					cg.HUDArmorFlag = qfalse;
				}
				else
				{
					cg.HUDArmorFlag = qtrue;
				}
			}
		}
		else
		{
			cg.HUDArmorFlag = qtrue;
		}
	}
	else // No armor? Don't show it.
	{
		cg.HUDArmorFlag = qfalse;
	}

	trap->R_SetColor(colorTable[CT_HUD_GREEN]);

	if (cent->currentState.weapon == WP_SABER)
	{
		CG_DrawNumField(x + 31, y + 49, 3, ps->stats[STAT_ARMOR], 4, 8, NUM_FONT_SMALL, qfalse);
	}
	else
	{
		CG_DrawNumField(x + 31, y + 30, 3, ps->stats[STAT_ARMOR], 4, 8, NUM_FONT_SMALL, qfalse);
	}
}

/*
================
CG_DrawForcePower
================
*/

static void CG_Draw_JKA_ForcePower(const centity_t* cent, const menuDef_t* menu_hud)
{
	vec4_t calc_color = { 0 };
	itemDef_t* focus_item = NULL;
	const int max_force_power = 100;
	qboolean flash = qfalse;

	if (cg.snap->ps.clientNum != cg.clientNum)
	{
#endif
		return; // Not the local player — do NOT draw or play sounds
	}

#ifdef SP_GAME
	// Only draw block points for the real player (SP)
	if (cent->currentState.number != 0)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	const qboolean playerFatigued = ((cg.snap->ps.userInt3 & (1 << FLAG_FATIGUED)) ? qtrue : qfalse);
	const qboolean playerFlashActive = (cg.forceHUDTotalFlashTime > cg.time) ? qtrue : qfalse;

	// Make the HUD flash ONLY for the player
	if (playerFlashActive == qtrue || playerFatigued == qtrue)
	{
#else
	// Can we find the menu?
	if (!menu_hud)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	if (cg.forceHUDTotalFlashTime > cg.time || cg_entities[cg.snap->ps.clientNum].currentState.userInt3 & 1 << FLAG_FATIGUED)
	{
#endif
		flash = qtrue;

		if (cg.forceHUDNextFlashTime < cg.time)
		{
			cg.forceHUDNextFlashTime = cg.time + 400;
#ifdef SP_GAME
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.noforceSound);

			cg.forceHUDActive = (cg.forceHUDActive == qtrue) ? qfalse : qtrue;
#else
			//trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.noforceSound);

			if (cg.forceHUDActive)
			{
				cg.forceHUDActive = qfalse;
			}
			else
			{
				cg.forceHUDActive = qtrue;
			}
#endif
		}
	}
	else // turn HUD back on if it had just finished flashing time.
	{
		// Reset HUD flash state
		cg.forceHUDNextFlashTime = 0;
		cg.forceHUDActive = qtrue;
	}

#ifdef SP_GAME
	const float inc = static_cast<float>(cent->gent->client->ps.forcePowerMax) / MAX_HUD_TICS;
	float value = cent->gent->client->ps.forcePower;
	if (value > cent->gent->client->ps.forcePowerMax)
	{
		//supercharged with force
		extra = value - cent->gent->client->ps.forcePowerMax;
		value = cent->gent->client->ps.forcePowerMax;
	}

	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		if (extra)
		{
			//supercharged
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			percent = 0.75f + sin(cg.time * 0.005f) * (extra / cent->gent->client->ps.forcePowerMax * 0.25f);
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else if (value <= 0) // no more
		{
			break;
		}
		else if (value < inc) // partial tic
		{
#else
	const float inc = (float)max_force_power / MAX_HUD_TICS;
	float value = cg.snap->ps.fd.forcePower;

	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		focus_item = Menu_FindItemByName(menu_hud, forceTicName[i]);

		if (!focus_item)
		{
			continue;
		}

		if (value <= 0) // done
		{
			break;
		}
		if (value < inc) // partial tic
		{
#endif
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}

#ifdef SP_GAME
			percent = value / inc;
#else
			const float percent = value / inc;
#endif
			calc_color[3] = percent;
		}
		else
		{
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}
		}

		cgi_R_SetColor(calc_color);

#ifdef SP_GAME
		CG_DrawPic(SCREEN_WIDTH - (SCREEN_WIDTH - forceTics[i].xPos) + 5 * hud_ratio,
			forceTics[i].yPos + 5,
			forceTics[i].width * hud_ratio,
			forceTics[i].height,
			forceTics[i].background);

		value -= inc;
	}
#else
		CG_DrawPic(
			focus_item->window.rect.x + 5,
			focus_item->window.rect.y + 5,
			focus_item->window.rect.w,
			focus_item->window.rect.h,
			focus_item->window.background
		);

		value -= inc;
	}

	if (cent->currentState.weapon == WP_SABER)
	{
		focus_item = Menu_FindItemByName(menu_hud, "forceamount");

		if (focus_item)
		{
#endif
			// Print force amount
	if (flash)
	{
		cgi_R_SetColor(colorTable[CT_RED]);
	}
	else
	{
#ifdef SP_GAME
		cgi_R_SetColor(otherHUDBits[OHB_FORCEAMOUNT].color);
	}

	if (cent->currentState.weapon == WP_SABER)
	{
		// Print force numeric amount
		CG_DrawNumField(
			SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_FORCEAMOUNT].xPos) + 5 * hud_ratio,
			otherHUDBits[OHB_FORCEAMOUNT].yPos + 5,
			3,
			cent->gent->client->ps.forcePower,
			otherHUDBits[OHB_FORCEAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_FORCEAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
	else if (cent->currentState.weapon == WP_MELEE && !cent->gent->client->ps.BlasterAttackChainCount)
	{
		// Print force numeric amount
		CG_DrawNumField(
			SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_FORCEAMOUNT].xPos) + 5 * hud_ratio,
			otherHUDBits[OHB_FORCEAMOUNT].yPos + 5,
			3,
			cent->gent->client->ps.forcePower,
			otherHUDBits[OHB_FORCEAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_FORCEAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
}

static void CG_DrawJK2ForcePower(const centity_t* cent, const int x, const int y)
{
	vec4_t calc_color = {};
	float extra = 0, percent = 0.0f;

	if (!cent->gent->client->ps.forcePowersKnown)
	{
		return;
	}
	const float inc = static_cast<float>(cent->gent->client->ps.forcePowerMax) / MAX_DATAPADTICS;
	float value = cent->gent->client->ps.forcePower;
	if (value > cent->gent->client->ps.forcePowerMax)
	{
		//supercharged with force
		extra = value - cent->gent->client->ps.forcePowerMax;
		value = cent->gent->client->ps.forcePowerMax;
	}

	for (int i = MAX_DATAPADTICS - 1; i >= 0; i--)
	{
		if (extra)
		{
			//supercharged
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			percent = 0.75f + sin(cg.time * 0.005f) * (extra / cent->gent->client->ps.forcePowerMax * 0.25f);
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
			percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x + JK2forceTicPos[i].x,
			y + JK2forceTicPos[i].y,
			JK2forceTicPos[i].width,
			JK2forceTicPos[i].height,
			JK2forceTicPos[i].tic);

		value -= inc;
	}

	if ((cg_com_outcast.integer == 2 || cg_com_outcast.integer == 6) && cent->currentState.weapon != WP_SABER) //custom
	{
	}
	else
	{
		if (cent->currentState.weapon == WP_STUN_BATON)
		{
		}
		else if (cent->currentState.weapon == WP_SABER || cent->currentState.weapon == WP_MELEE)
		{
			cgi_R_SetColor(otherHUDBits[OHB_JK2FORCEAMOUNT].color);

			// Print force numeric amount
			CG_DrawNumField(
				SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_JK2FORCEAMOUNT].xPos),
				otherHUDBits[OHB_JK2FORCEAMOUNT].yPos,
				3,
				cent->gent->client->ps.forcePower,
				otherHUDBits[OHB_JK2FORCEAMOUNT].width,
				otherHUDBits[OHB_JK2FORCEAMOUNT].height,
				NUM_FONT_SMALL,
				qfalse);
		}
		else
		{
			if (!cent->gent->client->ps.BlasterAttackChainCount && (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 2 || cg_com_outcast.integer == 4 || cg_com_outcast.integer == 6))
			{
				cgi_R_SetColor(otherHUDBits[OHB_JK2FORCEAMOUNT].color);

				// Print force numeric amount
				CG_DrawNumField(
					SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_JK2FORCEAMOUNT].xPos),
					otherHUDBits[OHB_JK2FORCEAMOUNT].yPos,
					3,
					cent->gent->client->ps.forcePower,
					otherHUDBits[OHB_JK2FORCEAMOUNT].width,
					otherHUDBits[OHB_JK2FORCEAMOUNT].height,
					NUM_FONT_SMALL,
					qfalse);
			}
		}
	}
}
#else
				trap->R_SetColor(focus_item->window.foreColor);
			}

			CG_DrawNumField(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				3,
				cg.snap->ps.fd.forcePower,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				NUM_FONT_SMALL,
				qfalse);
		}
	}
	else if (cent->currentState.weapon == WP_MELEE && !cg.snap->ps.BlasterAttackChainCount)
	{
		focus_item = Menu_FindItemByName(menu_hud, "forceamount");

		if (focus_item)
		{
			// Print force amount
			if (flash)
			{
				trap->R_SetColor(colorTable[CT_RED]);
			}
			else
			{
				trap->R_SetColor(focus_item->window.foreColor);
			}

			CG_DrawNumField(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				3,
				cg.snap->ps.fd.forcePower,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				NUM_FONT_SMALL,
				qfalse);
		}
	}
}

static void CG_DrawJK2ForcePower(const centity_t* cent, const int x, const int y, const menuDef_t* menu_hud)
{
	vec4_t calc_color = { 0 };
	itemDef_t* focus_item = NULL;

	const float inc = (float)100 / MAX_TICS;
	float value = cg.snap->ps.fd.forcePower;

	for (int i = MAX_TICS - 1; i >= 0; i--)
	{
		if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			const float percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
		}

		trap->R_SetColor(calc_color);
		CG_DrawPic(x + JK2forceTicPos[i].x,
			y + JK2forceTicPos[i].y,
			JK2forceTicPos[i].width,
			JK2forceTicPos[i].height,
			JK2forceTicPos[i].tic);

		value -= inc;
	}

	if (cent->currentState.weapon == WP_SABER || cent->currentState.weapon == WP_MELEE)
	{
		focus_item = Menu_FindItemByName(menu_hud, "forceamount");

		if (focus_item)
		{
			trap->R_SetColor(focus_item->window.foreColor);

			CG_DrawNumField(
				focus_item->window.rect.x + 4,
				focus_item->window.rect.y + 8,
				3,
				cg.snap->ps.fd.forcePower,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				NUM_FONT_SMALL,
				qfalse);
		}
	}
	else
	{
		if (!cg.snap->ps.BlasterAttackChainCount && com_outcast.integer == 1)
		{
			focus_item = Menu_FindItemByName(menu_hud, "forceamount");

			if (focus_item)
			{
				trap->R_SetColor(focus_item->window.foreColor);

				CG_DrawNumField(
					focus_item->window.rect.x + 4,
					focus_item->window.rect.y + 8,
					3,
					cg.snap->ps.fd.forcePower,
					focus_item->window.rect.w,
					focus_item->window.rect.h,
					NUM_FONT_SMALL,
					qfalse);
			}
		}
	}
}
#endif

/*
================
CG_DrawSaberStyle

If the weapon is a light saber (which needs no ammo) then draw a graphic showing
the saber style (fast, medium, strong)
================
*/

// A breakable saber staff's wear (ps.stats[STAT_SABER_WEAR], wp_saberblocking.cpp) tints the saber style icon:
// white, yellow under 60 left, orange-red under 25, flashing red under 10; a short red flash each time it wears.
static void CG_SaberWearSetColor(const float* base)
{
	static int last_wear = 0;
	static int flash_time = 0;
#ifdef SP_GAME
	const int wear = cg.snap ? cg.snap->ps.stats[STAT_SABER_WEAR] : 0;
#else
	const int wear = cg.predictedPlayerState.stats[STAT_SABER_WEAR];
#endif
	vec4_t color = { 0 };

	if (wear > last_wear)
	{
		flash_time = cg.time + 250;
	}
	last_wear = wear;
	memcpy(color, base, sizeof(vec4_t));
	if (wear > 0)
	{
		const int left = 100 - (wear > 100 ? 100 : wear);
		vec3_t tint = { 1.0f, 1.0f, 1.0f };
		if (flash_time > cg.time || left < 10)
		{
			VectorSet(tint, 1.0f, 0.15f, 0.15f);
			if (left < 10 && flash_time <= cg.time && cg.time / 150 & 1)
			{
				color[3] *= 0.35f;
			}
		}
		else if (left < 25)
		{
			VectorSet(tint, 1.0f, 0.45f, 0.15f);
		}
		else if (left < 60)
		{
			VectorSet(tint, 1.0f, 1.0f, 0.3f);
		}
		color[0] *= tint[0];
		color[1] *= tint[1];
		color[2] *= tint[2];
	}
	cgi_R_SetColor(color);
}

#ifdef SP_GAME
static void CG_DrawCusSaberStyle(const centity_t* cent, const float hud_ratio)
{
	int index = 0;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon != WP_SABER || !cent->gent)
	{
		return;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);

	if (!cg.saberAnimLevelPending && cent->gent->client)
	{
		//uninitialized after a loadgame, cheat across and get it
		cg.saberAnimLevelPending = cent->gent->client->ps.saberAnimLevel;
	}

	// don't need to draw ammo, but we will draw the current saber style in this window
	if (cg.saberAnimLevelPending == SS_FAST)
	{
		index = OHB_SABERSTYLE_FAST;
	}
	else if (cg.saberAnimLevelPending == SS_MEDIUM)
	{
		index = OHB_SABERSTYLE_MEDIUM;
	}
	else if (cg.saberAnimLevelPending == SS_TAVION)
	{
		index = OHB_SABERSTYLE_TAVION;
	}
	else if ((cg.saberAnimLevelPending == SS_DESANN || cg.saberAnimLevelPending == SS_BLASTER)) // SS_BLASTER (2026-10-14)
	{
		index = OHB_SABERSTYLE_DESANN;
	}
	else if (cg.saberAnimLevelPending == SS_STAFF)
	{
		index = OHB_SABERSTYLE_STAFF;
	}
	else if (cg.saberAnimLevelPending == SS_DUAL)
	{
		index = OHB_SABERSTYLE_DUAL;
	}
	else
	{
		index = OHB_SABERSTYLE_STRONG;
	}

	// SS_BLASTER (2026-10-14): the Desann icon tinted pink (placeholder until DH decides)
	CG_SaberWearSetColor(cg.saberAnimLevelPending == SS_BLASTER ? colorTable[CT_LTPINK] : otherHUDBits[index].color);

	CG_DrawPic(
		SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[index].xPos) + 5 * hud_ratio,
		otherHUDBits[index].yPos + 5,
		otherHUDBits[index].width * hud_ratio,
		otherHUDBits[index].height,
		otherHUDBits[index].background
	);
}

static void CG_DrawJK2blockingMode(const centity_t* cent)
{
	int blockindex = 0;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon != WP_SABER || !cent->gent)
	{
		return;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK)
	{
		blockindex = OHB_JK2MBLOCKINGMODE;
	}
	else if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		blockindex = OHB_JK2BLOCKINGMODE;
	}
	else
	{
		blockindex = OHB_JK2NOTBLOCKING;
	}

	cgi_R_SetColor(otherHUDBits[blockindex].color);

	if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
	{
		CG_DrawPic(
			SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[blockindex].xPos),
			otherHUDBits[blockindex].yPos - 21,
			otherHUDBits[blockindex].width + 1,
			otherHUDBits[blockindex].height,
			otherHUDBits[blockindex].background
		);
	}
	else
	{
		CG_DrawPic(
			SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[blockindex].xPos),
			otherHUDBits[blockindex].yPos - 18,
			otherHUDBits[blockindex].width + 1,
			otherHUDBits[blockindex].height,
			otherHUDBits[blockindex].background
		);
	}
}

static void CG_DrawCusweapontype(const centity_t* cent, const float hud_ratio)
{
	int wp_index = 0;
#else
static void CG_DrawCusSaberStyle(const centity_t* cent, const menuDef_t* menu_hud)
{
	itemDef_t* focus_item = NULL;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon != WP_SABER)
	{
		return;
	}

	// Can we find the menu?
	if (!menu_hud)
	{
		return;
	}

	// draw the current saber style in this window
	switch (cg.predictedPlayerState.fd.saberDrawAnimLevel)
	{
	case 1: //FORCE_LEVEL_1:

		focus_item = Menu_FindItemByName(menu_hud, "saberstyle_fastMP");

		if (focus_item)
		{
			CG_SaberWearSetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}

		break;
	case 2: //FORCE_LEVEL_2:
		focus_item = Menu_FindItemByName(menu_hud, "saberstyle_mediumMP");

		if (focus_item)
		{
			CG_SaberWearSetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
		break;
	case 6: //SS_DUAL
		focus_item = Menu_FindItemByName(menu_hud, "saberstyle_dualMP");

		if (focus_item)
		{
			CG_SaberWearSetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
		break;
	case 7: //SS_STAFF
		focus_item = Menu_FindItemByName(menu_hud, "saberstyle_staffMP");

		if (focus_item)
		{
			CG_SaberWearSetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
		break;
	case 3: //FORCE_LEVEL_3:
		focus_item = Menu_FindItemByName(menu_hud, "saberstyle_strongMP");

		if (focus_item)
		{
			CG_SaberWearSetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
		break;
	case 4: //FORCE_LEVEL_4://Desann
		focus_item = Menu_FindItemByName(menu_hud, "saberstyle_desannMP");

		if (focus_item)
		{
			CG_SaberWearSetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
		break;
	case SS_BLASTER: // SS_BLASTER (2026-10-14): the Desann icon tinted pink (placeholder)
		focus_item = Menu_FindItemByName(menu_hud, "saberstyle_desannMP");

		if (focus_item)
		{
			CG_SaberWearSetColor(colorTable[CT_LTPINK]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
		break;
	case 5: //FORCE_LEVEL_5://Tavion
		focus_item = Menu_FindItemByName(menu_hud, "saberstyle_tavionMP");

		if (focus_item)
		{
			CG_SaberWearSetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
		break;
	default:;
	}
}

static void CG_DrawCusweapontype(const centity_t* cent, const menuDef_t* menu_hud)
{
	itemDef_t* focus_item = NULL;
#endif

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

#ifdef SP_GAME
	if (cent->currentState.weapon == WP_SABER || !cent->gent)
	{
		return;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);

	if (cent->currentState.weapon == WP_SBD_PISTOL)
	{
		wp_index = OHB_SBD_BLASTER;
	}
	else if (cent->currentState.weapon == WP_WRIST_BLASTER)
	{
		wp_index = OHB_WRIST;
#else
	if (cent->currentState.weapon == WP_SABER)
	{
		return;
	}

	// Can we find the menu?
	if (!menu_hud)
	{
		return;
	}

	if (cent->currentState.weapon == WP_MELEE)
	{
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_melee");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_STUN_BATON)
	{
#ifdef SP_GAME
		wp_index = OHB_STUN_BATON;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_stun_baton");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
	}
	else if (cent->currentState.weapon == WP_BRYAR_OLD)
	{
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_sbd_blaster");
		//focus_item = Menu_FindItemByName(menu_hud, "weapontype_briar_pistol");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_BRYAR_PISTOL)
	{
#ifdef SP_GAME
		wp_index = OHB_BRIAR_PISTOL;
	}
	else if (cent->currentState.weapon == WP_BLASTER_PISTOL)
	{
		wp_index = OHB_BLASTER_PISTOL;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_blaster_pistol");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_BLASTER)
	{
#ifdef SP_GAME
		if (cent->gent->client->NPC_class == CLASS_DROIDEKA)
		{
			wp_index = OHB_DEKA;
		}
		else
		{
			wp_index = OHB_BLASTER;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_blaster");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
#endif
		}
	}
	else if (cent->currentState.weapon == WP_BOWCASTER)
	{
#ifdef SP_GAME
		wp_index = OHB_BOWCASTER;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_bowcaster");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_CONCUSSION)
	{
#ifdef SP_GAME
		wp_index = OHB_CONCUSSION;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_concussion");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_DEMP2)
	{
#ifdef SP_GAME
		wp_index = OHB_DEMP2;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_demp2");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_DET_PACK)
	{
#ifdef SP_GAME
		wp_index = OHB_DETPACK;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_detpack");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_DISRUPTOR)
	{
#ifdef SP_GAME
		wp_index = OHB_DISRUPTOR;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_disruptor");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_FLECHETTE)
	{
#ifdef SP_GAME
		wp_index = OHB_FLACHETTE;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_flachette");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_REPEATER)
	{
#ifdef SP_GAME
		wp_index = OHB_REPEATER;
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_repeater");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
	}
	else if (cent->currentState.weapon == WP_Z6_ROTARY_CANNON)
	{
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_z6rotarycannon");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
#endif
	}
	else if (cent->currentState.weapon == WP_THERMAL)
	{
#ifdef SP_GAME
		wp_index = OHB_THERMAL;
	}
	else if (cent->currentState.weapon == WP_ROCKET_LAUNCHER)
	{
		wp_index = OHB_ROCKET;
	}
	else if (cent->currentState.weapon == WP_TRIP_MINE)
	{
		wp_index = OHB_TRIPMINE;
	}
	else if (cent->currentState.weapon == WP_MELEE)
	{
		wp_index = OHB_MELEE;
	}
	else if (cent->currentState.weapon == WP_DROIDEKA)
	{
		wp_index = OHB_DEKA;
	}
	else if (cent->currentState.weapon == WP_Z6_ROTARY_CANNON)
	{
		wp_index = OHB_Z6_ROTARY_CANNON;
	}
	else
	{
		wp_index = OHB_MELEE;
	}

	cgi_R_SetColor(otherHUDBits[wp_index].color);

	CG_DrawPic(SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[wp_index].xPos) + 5 * hud_ratio,
		otherHUDBits[wp_index].yPos + 5,
		otherHUDBits[wp_index].width * hud_ratio,
		otherHUDBits[wp_index].height,
		otherHUDBits[wp_index].background);
}

/*
================
CG_Drawgunfatigue
================
*/

static void CG_DrawCusgunfatigue(const centity_t* cent, const float hud_ratio)
{
	//render the CG_Drawgunfatigue meter.
	vec4_t calc_color = {};
	constexpr int max_blaster_attack_chain_count = BLASTERMISHAPLEVEL_MAX;
	qboolean flash = qfalse;

	if (cent->gent->health < 1)
	{
		return;
	}

	if (!cent->gent->client->ps.BlasterAttackChainCount)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
	{
#else
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_thermal");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
	}
	else if (cent->currentState.weapon == WP_ROCKET_LAUNCHER)
	{
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_rocket");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
	}
	else if (cent->currentState.weapon == WP_TRIP_MINE)
	{
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_tripmine");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
	}
	else
	{
		focus_item = Menu_FindItemByName(menu_hud, "weapontype_melee");

		if (focus_item)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			CG_DrawPic(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
		}
	}
}

/*
================
CG_Drawgunfatigue
================
*/

static void CG_DrawCusgunfatigue(const menuDef_t* menu_hud)
{
	//render the CG_Drawgunfatigue meter.
	vec4_t calc_color = { 0 };
	const int max_blaster_attack_chain_count = BLASTERMISHAPLEVEL_MAX;
	qboolean flash = qfalse;

	if (cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	// Can we find the menu?
	if (!menu_hud)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
	{
#endif
		flash = qtrue;
		if (cg.mishapHUDNextFlashTime < cg.time)
		{
#ifndef SP_GAME
			trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.messageLitSound);
#endif
			cg.mishapHUDNextFlashTime = cg.time + 400;

			if (cg.mishapHUDActive)
			{
				cg.mishapHUDActive = qfalse;
			}
			else
			{
				cg.mishapHUDActive = qtrue;
			}
		}
	}
	else // turn HUD back on if it had just finished flashing time.
	{
		cg.mishapHUDNextFlashTime = 0;
		cg.mishapHUDActive = qtrue;
	}

#ifdef SP_GAME
	constexpr float inc = static_cast<float>(max_blaster_attack_chain_count) / MAX_HUD_TICS;
	float value = cent->gent->client->ps.BlasterAttackChainCount;

	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
#else
	const float inc = (float)max_blaster_attack_chain_count / MAX_HUD_TICS;
	float value = cg.snap->ps.BlasterAttackChainCount;

	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		const itemDef_t* focus_item = Menu_FindItemByName(menu_hud, mishapTics[i]);

		if (!focus_item)
		{
			continue;
		}
#endif
		if (value <= 0) // no more
		{
			break;
		}
		if (value < inc) // partial tic
		{
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}

			const float percent = value / inc;
			calc_color[3] = percent;
		}
		else
		{
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}
		}

		cgi_R_SetColor(calc_color);

#ifdef SP_GAME
		CG_DrawPic(SCREEN_WIDTH - (SCREEN_WIDTH - mishapTics[i].xPos) + 5 * hud_ratio,
			mishapTics[i].yPos + 5,
			mishapTics[i].width * hud_ratio,
			mishapTics[i].height,
			mishapTics[i].background);
#else
		CG_DrawPic(
			focus_item->window.rect.x + 5,
			focus_item->window.rect.y + 5,
			focus_item->window.rect.w,
			focus_item->window.rect.h,
			focus_item->window.background
		);
#endif

		value -= inc;
	}
}

static void CG_DrawJK2SaberFatigue(const centity_t* cent, const int x, const int y)
{
#ifdef SP_GAME
	if (cent->gent->health < 1)
	{
		return;
	}

	if (!cent->gent->client->ps.saberFatigueChainCount)
	{
		return;
	}

	if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
	{
		if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount > MISHAPLEVEL_HUDFLASH)
		{
#else
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (!cg.snap->ps.saberFatigueChainCount)
	{
		return;
	}

	if (com_outcast.integer == 1) //jko
	{
		if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_HUDFLASH)
		{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
#ifdef SP_GAME
					cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
#else
					trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.messageLitSound);
#endif
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_HUD_RED]);
				CG_DrawPic(x + 33, y + 41 - 21, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
#ifdef SP_GAME
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount > MISHAPLEVEL_TEN)
		{
#else
		else if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_TEN)
		{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_MAGENTA]);
				CG_DrawPic(x + 33, y + 41 - 21, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
#ifdef SP_GAME
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_SIX)
		{
#else
		else if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_SIX)
		{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_BLUE]);
				CG_DrawPic(x + 33, y + 41 - 21, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
#ifdef SP_GAME
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_TWO)
		{
#else
		else if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_TWO)
		{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_GREEN]);
				CG_DrawPic(x + 33, y + 41 - 21, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
	}
	else
	{
#ifdef SP_GAME
		if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_HUDFLASH)
		{
#else
		if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_HUDFLASH)
		{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
#ifdef SP_GAME
					cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
#else
					trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.messageLitSound);
#endif
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_HUD_RED]);
				CG_DrawPic(x + 33, y + 41 - 18, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
#ifdef SP_GAME
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_TEN)
		{
#else
		else if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_TEN)
		{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_MAGENTA]);
				CG_DrawPic(x + 33, y + 41 - 18, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
#ifdef SP_GAME
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_SIX)
		{
#else
		else if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_SIX)
		{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_BLUE]);
				CG_DrawPic(x + 33, y + 41 - 18, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
#ifdef SP_GAME
		else if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.saberFatigueChainCount >
			MISHAPLEVEL_TWO)
		{
#else
		else if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_TWO)
		{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_GREEN]);
				CG_DrawPic(x + 33, y + 41 - 18, 16 + 1, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}
	}
}

static void CG_DrawJK2GunFatigue(const centity_t* cent, const int x, const int y)
{
#ifdef SP_GAME
	if (cent->gent->health < 1)
	{
		return;
	}

	if (!cent->gent->client->ps.BlasterAttackChainCount)
	{
#else
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (!cg.snap->ps.BlasterAttackChainCount)
	{
#endif
		return;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);

#ifdef SP_GAME
	if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
	{
		if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
		{
#else
	if (com_outcast.integer == 1) //jko
	{
		if (cent->currentState.weapon == WP_STUN_BATON)
		{
		}
		else
		{
			if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
			{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
#ifdef SP_GAME
					cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
#else
						trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.messageLitSound);
#endif
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_HUD_RED]);
				CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}

#ifdef SP_GAME
		if (cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_LIGHT)
		{
#else
			if (cg.snap->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_LIGHT)
			{
#endif
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageObjCircle);
		}
		else
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOff);
		}
	}
#ifdef SP_GAME
	else
	{
		if (cg.mishapHUDTotalFlashTime > cg.time || cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
		{
#else
	}
	else
	{
		if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
		{
#endif
			if (!(cg.time / 600 & 1))
			{
				if (!cg.messageLitActive)
				{
#ifdef SP_GAME
					cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.messageLitSound);
#else
					trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.messageLitSound);
#endif
					cg.messageLitActive = qtrue;
				}

				cgi_R_SetColor(colorTable[CT_HUD_RED]);
				CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOn);
			}
			else
			{
				cg.messageLitActive = qfalse;
			}
		}

#ifdef SP_GAME
		if (cent->gent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_LIGHT)
		{
#else
		if (cg.snap->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_LIGHT)
		{
#endif
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageObjCircle);
		}
		else
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(x + 33, y + 41, 16, 16, cgs.media.messageLitOff);
		}
	}
}

#ifdef SP_GAME
//draw meter showing blockPoints when it's not full
constexpr auto BPFUELBAR_H = 100.0f;
constexpr auto BPFUELBAR_W = 5.0f;
#else
static void CG_DrawCussaberfatigue(const menuDef_t* menu_hud)
{
	//render the balance/mishap meter.
	vec4_t calc_color = { 0 };
	const int saber_fatigue_chain_count = MISHAPLEVEL_MAX;
	qboolean flash = qfalse;

	if (cg.snap->ps.clientNum != cg.clientNum)
	{
		return; // Not the local player — do NOT draw or play sounds
	}

	if (cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	// Can we find the menu?
	if (!menu_hud)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	if (cg.mishapHUDTotalFlashTime > cg.time || cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_MAX)
	{
		flash = qtrue;
		if (cg.mishapHUDNextFlashTime < cg.time)
		{
			cg.mishapHUDNextFlashTime = cg.time + 400;
			//trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.overload);

			if (cg.mishapHUDActive)
			{
				cg.mishapHUDActive = qfalse;
			}
			else
			{
				cg.mishapHUDActive = qtrue;
			}
		}
	}
	else // turn HUD back on if it had just finished flashing time.
	{
		cg.mishapHUDNextFlashTime = 0;
		cg.mishapHUDActive = qtrue;
	}

	const float inc = (float)saber_fatigue_chain_count / MAX_SJEHUD_TICS;
	float value = cg.snap->ps.saberFatigueChainCount;

	for (int i = MAX_SJEHUD_TICS - 1; i >= 0; i--)
	{
		const itemDef_t* focus_item = Menu_FindItemByName(menu_hud, sabfatticS[i]);

		if (!focus_item)
		{
			continue;
		}

		if (value <= 0) // done
		{
			break;
		}
		if (value < inc) // partial tic
		{
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}

			const float percent = value / inc;
			calc_color[3] = percent;
		}
		else
		{
			if (flash)
			{
				memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			}
		}

		trap->R_SetColor(calc_color);

		CG_DrawPic(
			focus_item->window.rect.x + 5,
			focus_item->window.rect.y + 5,
			focus_item->window.rect.w,
			focus_item->window.rect.h,
			focus_item->window.background
		);

		value -= inc;
	}
}

//draw meter showing blockPoints when it's not full
#define BPFUELBAR_H			100.0f
#define BPFUELBAR_W			5.0f
#endif
#define BPFUELBAR_X			(SCREEN_WIDTH-BPFUELBAR_W-4.0f)
#ifdef SP_GAME
constexpr auto BPFUELBAR_Y = 240.0f;

static void CG_DrawoldblockPoints(const centity_t* cent)
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	float x = BPFUELBAR_X;
	constexpr float y = BPFUELBAR_Y;

	// Only draw block points for the real player (SP)
	if (cent->currentState.number != 0)
	{
#else
#define BPFUELBAR_Y			240.0f

static void CG_DrawoldblockPoints(void)
{
	vec4_t aColor = { 0 };
	vec4_t b_color = { 0 };
	vec4_t cColor = { 0 };
	float x = BPFUELBAR_X;
	const float y = BPFUELBAR_Y;
	float percent = (float)cg.snap->ps.fd.blockPoints / 100.0f * BPFUELBAR_H;

	if (cg.snap->ps.clientNum != cg.clientNum)
	{
#endif
		return; // Not the local player — do NOT draw or play sounds
	}

#ifdef SP_GAME
	float percent = static_cast<float>(cg.snap->ps.blockPoints) / 100.0f * BPFUELBAR_H;

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	// Player-only block HUD flashing
	const qboolean playerFlashActive = (cg.blockHUDTotalFlashTime > cg.time) ? qtrue : qfalse;
	const qboolean playerLowBlock = (cg.snap->ps.blockPoints < BLOCKPOINTS_WARNING) ? qtrue : qfalse;

	// Only the player should trigger HUD flashing
	if (playerFlashActive == qtrue || playerLowBlock == qtrue)
	{
#else
	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	if (cg.blockHUDTotalFlashTime > cg.time || cg.snap->ps.fd.blockPoints < BLOCKPOINTS_WARNING)
	{
#endif
		if (cg.blockHUDNextFlashTime < cg.time)
		{
			cg.blockHUDNextFlashTime = cg.time + 400;
#ifdef SP_GAME
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.overload);

			cg.blockHUDActive = (cg.blockHUDActive == qtrue) ? qfalse : qtrue;
#else
			//trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.overload);

			if (cg.blockHUDActive)
			{
				cg.blockHUDActive = qfalse;
			}
			else
			{
				cg.blockHUDActive = qtrue;
			}
#endif
		}
	}
	else // turn HUD back on if it had just finished flashing time.
	{
		cg.blockHUDNextFlashTime = 0;
		cg.blockHUDActive = qtrue;
	}

#ifdef SP_GAME
	if (cent->gent->health < 1)
	{
#else
	if (cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
#endif
		return;
	}

	if (percent > BPFUELBAR_H)
	{
		return;
	}

#ifdef SP_GAME
	if (cg.snap->ps.cloakFuel < 100)
	{
		//if drawing jetpack fuel bar too, then move this over...?
		x -= BPFUELBAR_W + 12.0f;
	}

	if (cent->gent->client->ps.saberFatigueChainCount > MISHAPLEVEL_MIN)
	{
#else
	if (cg.snap->ps.cloakFuel < 100 && cg.snap->ps.jetpackFuel < 100)
	{
		//if drawing cloakFuel fuel bar too, then move this over...?
		x -= BPFUELBAR_W + 12.0f;
	}

	if (cg.snap->ps.cloakFuel < 100)
	{
		//if drawing cloakFuel fuel bar too, then move this over...?
		x -= BPFUELBAR_W + 6.0f;
	}

	if (cg.snap->ps.jetpackFuel < 100)
	{
		//if drawing jetpack fuel bar too, then move this over...?
		x -= BPFUELBAR_W + 6.0f;
	}

	if (cg.snap->ps.saberFatigueChainCount > MISHAPLEVEL_NONE)
	{
#endif
		//if drawing then move this over...?
		x -= BPFUELBAR_W + 6.0f;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.SHR_blockPoints < 20)
	{
		//color of the bar //red
		aColor[0] = 1.0f;
		aColor[1] = 0.0f;
		aColor[2] = 0.0f;
		aColor[3] = 0.4f;
	}
#ifdef SP_GAME
	else if (cg.snap->ps.blockPoints < 50)
	{
#else
	else if (cg.snap->ps.fd.blockPoints < BLOCKPOINTS_HALF)
	{
#endif
		//color of the bar
		aColor[0] = 0.8f;
		aColor[1] = 0.0f;
		aColor[2] = 0.6f;
		aColor[3] = 0.8f;
	}
	else if (cg.snap->ps.SHR_blockPoints < 75)
	{
		//color of the bar
		aColor[0] = 0.4f;
		aColor[1] = 0.0f;
		aColor[2] = 0.6f;
		aColor[3] = 0.8f;
	}
	else
	{
		//color of the bar
		aColor[0] = 85.0f;
		aColor[1] = 0.0f;
		aColor[2] = 85.0f;
		aColor[3] = 0.4f;
	}

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.1f;
	cColor[1] = 0.1f;
	cColor[2] = 0.3f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, BPFUELBAR_W, BPFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much fuel there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (BPFUELBAR_H - percent), BPFUELBAR_W - 0.5f,
		BPFUELBAR_H - 0.5f - (BPFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, BPFUELBAR_W - 0.5f, BPFUELBAR_H - percent, cColor);
}

#ifdef SP_GAME
static void CG_DrawCusblockPoints(const int x, const int y, const float hud_ratio)
{
	vec4_t calc_color = {};

	// Only draw block points for the real player
	if (cg.snap->ps.clientNum != 0)
	{
#else
static void CG_DrawCusblockPoints(const int x, const int y, const menuDef_t* menu_hud)
{
	vec4_t calc_color = { 0 };

	if (cg.snap->ps.clientNum != cg.clientNum)
	{
#endif
		return; // Not the local player — do NOT draw or play sounds
	}

	//	Outer block circular
	//==========================================================================================================//

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		memcpy(calc_color, colorTable[CT_GREEN], sizeof(vec4_t));
	}
	else
	{
		memcpy(calc_color, colorTable[CT_MAGENTA], sizeof(vec4_t));
	}

	const float hold = cg.snap->ps.SHR_blockPoints - BLOCK_POINTS_MAX / 2.0f;
#ifdef SP_GAME
	float block_percent = static_cast<float>(hold) / (static_cast<float>(BLOCK_POINTS_MAX) / 2);

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	// Player-only block HUD flashing
	const qboolean playerFlashActive = (cg.blockHUDTotalFlashTime > cg.time) ? qtrue : qfalse;
	const qboolean playerLowBlock = (cg.snap->ps.blockPoints < BLOCKPOINTS_WARNING) ? qtrue : qfalse;

	// Only the player should trigger HUD flashing
	if (playerFlashActive == qtrue || playerLowBlock == qtrue)
	{
#else
	float block_percent = (float)hold / (BLOCK_POINTS_MAX / 2.0f);

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	if (cg.blockHUDTotalFlashTime > cg.time || cg.snap->ps.fd.blockPoints < BLOCKPOINTS_WARNING)
	{
#endif
		if (cg.blockHUDNextFlashTime < cg.time)
		{
			cg.blockHUDNextFlashTime = cg.time + 400;
#ifdef SP_GAME
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.overload);

			cg.blockHUDActive = (cg.blockHUDActive == qtrue) ? qfalse : qtrue;
#else
			//trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.overload);

			if (cg.blockHUDActive)
			{
				cg.blockHUDActive = qfalse;
			}
			else
			{
				cg.blockHUDActive = qtrue;
			}
#endif
		}
	}
	else // turn HUD back on if it had just finished flashing time.
	{
		cg.blockHUDNextFlashTime = 0;
		cg.blockHUDActive = qtrue;
	}

	if (block_percent < 0)
	{
		block_percent = 0;
	}

	calc_color[0] *= block_percent;
	calc_color[1] *= block_percent;
	calc_color[2] *= block_percent;

	cgi_R_SetColor(calc_color);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
#ifdef SP_GAME
		//blockingflag is on
		CG_DrawPic(x - 3.3 * hud_ratio, y + 3.5, 40 * hud_ratio, 40, cgs.media.HUDblockpointMB1);
	}
	else
	{
		CG_DrawPic(x - 3.3 * hud_ratio, y + 3.5, 40 * hud_ratio, 40, cgs.media.HUDblockpoint1);
#else
		CG_DrawPic(x - 3.4, y + 3.5, 40, 40, cgs.media.HUDblockpointMB1);
	}
	else
	{
		CG_DrawPic(x - 3.4, y + 3.5, 40, 40, cgs.media.HUDblockpoint1);
#endif
	}

	// Inner block circular
	//==========================================================================================================//
	if (block_percent > 0)
	{
		block_percent = 1;
	}
	else
	{
#ifdef SP_GAME
		block_percent = static_cast<float>(cg.snap->ps.blockPoints) / (static_cast<float>(BLOCK_POINTS_MAX) / 2);
#else
		block_percent = (float)cg.snap->ps.fd.blockPoints / (BLOCK_POINTS_MAX / 2.0f);
#endif
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		memcpy(calc_color, colorTable[CT_GREEN], sizeof(vec4_t));
	}
	else
	{
		memcpy(calc_color, colorTable[CT_MAGENTA], sizeof(vec4_t));
	}

	calc_color[0] *= block_percent;
	calc_color[1] *= block_percent;
	calc_color[2] *= block_percent;

	cgi_R_SetColor(calc_color);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
#ifdef SP_GAME
		//blockingflag is on
		CG_DrawPic(x - 3.3 * hud_ratio, y + 3.5, 40 * hud_ratio, 40, cgs.media.HUDblockpointMB2);
	}
	else
	{
		CG_DrawPic(x - 3.3 * hud_ratio, y + 3.5, 40 * hud_ratio, 40, cgs.media.HUDblockpoint2);
	}

	// Print force health amount
	cgi_R_SetColor(otherHUDBits[OHB_BLOCKAMOUNT].color);

	CG_DrawNumField(
		otherHUDBits[OHB_BLOCKAMOUNT].xPos - 3.3 * hud_ratio,
		otherHUDBits[OHB_BLOCKAMOUNT].yPos + 3.5,
		3,
		cg.snap->ps.blockPoints,
		otherHUDBits[OHB_BLOCKAMOUNT].width * hud_ratio,
		otherHUDBits[OHB_BLOCKAMOUNT].height,
		NUM_FONT_SMALL,
		qfalse);
}

//draw meter showing sprint fuel when it's not full
constexpr auto SPFUELBAR_H = 100.0f;
constexpr auto SPFUELBAR_W = 5.0f;
#define SPFUELBAR_X			(SCREEN_WIDTH-SPFUELBAR_W-4.0f)
constexpr auto SPFUELBAR_Y = 240.0f;

// breath bar (DH 2026-10-25, cg_drawAirBar): while the player uses up air under water, a blue bar above the
// HUD shrinks towards its middle as the air runs out (12 seconds of air; empty = drowning)
#define AIRBAR_W			296.0f
#define AIRBAR_H			8.0f
#define AIRBAR_X			((SCREEN_WIDTH - AIRBAR_W) * 0.5f)
#define AIRBAR_Y			420.0f

static void CG_DrawAirBar(float frac)
{
	vec4_t fill = { 0.15f, 0.4f, 1.0f, 0.9f };
	vec4_t back = { 0.0f, 0.0f, 0.0f, 0.4f };

	if (frac < 0.0f) frac = 0.0f;
	if (frac > 1.0f) frac = 1.0f;
	CG_FillRect(AIRBAR_X, AIRBAR_Y, AIRBAR_W, AIRBAR_H, back);
	CG_FillRect(AIRBAR_X + AIRBAR_W * (1.0f - frac) * 0.5f, AIRBAR_Y, AIRBAR_W * frac, AIRBAR_H, fill);
	CG_DrawRect(AIRBAR_X, AIRBAR_Y, AIRBAR_W, AIRBAR_H, 0.5f, colorTable[CT_BLACK]);
}

static void CG_DrawSprintFuel()
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	constexpr float x = SPFUELBAR_X;
	constexpr float y = SPFUELBAR_Y;
	float percent = static_cast<float>(cg.snap->ps.sprintFuel) / 100.0f * SPFUELBAR_H;

	if (percent > SPFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	//color of the bar
	aColor[0] = 0.0f;
	aColor[1] = 0.3f;
	aColor[2] = 0.6f;
	aColor[3] = 0.8f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, SPFUELBAR_W, SPFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (SPFUELBAR_H - percent), SPFUELBAR_W - 0.5f,
		SPFUELBAR_H - 0.5f - (SPFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, SPFUELBAR_W - 0.5f, SPFUELBAR_H - percent, cColor);
}

//draw meter showing jetpack fuel when it's not full

constexpr auto JPFUELBAR_H = 100.0f;
constexpr auto JPFUELBAR_W = 5.0f;
#define JPFUELBAR_X			(SCREEN_WIDTH-JPFUELBAR_W-4.0f)
constexpr auto JPFUELBAR_Y = 240.0f;

static void CG_DrawJetpackFuel()
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	float x = JPFUELBAR_X;
	constexpr float y = JPFUELBAR_Y;
	float percent = static_cast<float>(cg.snap->ps.jetpackFuel) / 100.0f * JPFUELBAR_H;

	if (percent > JPFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		x -= SPFUELBAR_W + 4.0f;
	}

	//color of the bar
	aColor[0] = 0.5f;
	aColor[1] = 0.0f;
	aColor[2] = 0.0f;
	aColor[3] = 0.8f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, JPFUELBAR_W, JPFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (JPFUELBAR_H - percent), JPFUELBAR_W - 0.5f,
		JPFUELBAR_H - 0.5f - (JPFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, JPFUELBAR_W - 0.5f, JPFUELBAR_H - percent, cColor);
}

//draw meter showing cloak fuel when it's not full
constexpr auto CLFUELBAR_H = 100.0f;
constexpr auto CLFUELBAR_W = 5.0f;
#define CLFUELBAR_X			(SCREEN_WIDTH-CLFUELBAR_W-4.0f)
constexpr auto CLFUELBAR_Y = 240.0f;

static void CG_DrawCloakFuel()
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	float x = CLFUELBAR_X;
	constexpr float y = CLFUELBAR_Y;

	float percent = static_cast<float>(cg.snap->ps.cloakFuel) / 100.0f * CLFUELBAR_H;
	if (percent > CLFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		x -= SPFUELBAR_W + 4.0f;
	}

	if (cg.snap->ps.jetpackFuel < 100)
	{
		x -= JPFUELBAR_W + 8.0f;
	}

	//color of the bar
	aColor[0] = 0.0f;
	aColor[1] = 0.0f;
	aColor[2] = 0.6f;
	aColor[3] = 0.8f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.1f;
	cColor[1] = 0.1f;
	cColor[2] = 0.3f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, CLFUELBAR_W, CLFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much fuel there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (CLFUELBAR_H - percent), CLFUELBAR_W - 0.5f,
		CLFUELBAR_H - 0.5f - (CLFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, CLFUELBAR_W - 0.5f, CLFUELBAR_H - percent, cColor);
}

//draw meter showing cloak fuel when it's not full
constexpr auto BFFUELBAR_H = 100.0f;
constexpr auto BFFUELBAR_W = 5.0f;
#define BFFUELBAR_X			(SCREEN_WIDTH-BFFUELBAR_W-4.0f)
constexpr auto BFFUELBAR_Y = 240.0f;

static void CG_DrawBarrierFuel()
{
	vec4_t aColor{};
	vec4_t b_color{};
	vec4_t cColor{};
	float x = BFFUELBAR_X;
	constexpr float y = BFFUELBAR_Y;

	float percent = static_cast<float>(cg.snap->ps.BarrierFuel) / 100.0f * BFFUELBAR_H;
	if (percent > BFFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		x -= SPFUELBAR_W + 4.0f;
	}

	if (cg.snap->ps.jetpackFuel < 100)
	{
		x -= JPFUELBAR_W + 8.0f;
	}

	if (cg.snap->ps.cloakFuel < 100)
	{
		x -= CLFUELBAR_W + 8.0f;
	}

	//color of the bar
	aColor[0] = 0.0f;
	aColor[1] = 0.6f;
	aColor[2] = 0.4f;
	aColor[3] = 0.2f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.1f;
	cColor[1] = 0.1f;
	cColor[2] = 0.3f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, BFFUELBAR_W, BFFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much fuel there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (BFFUELBAR_H - percent), BFFUELBAR_W - 0.5f,
		BFFUELBAR_H - 0.5f - (BFFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, BFFUELBAR_W - 0.5f, BFFUELBAR_H - percent, cColor);
}

/*
================
CG_DrawAmmo

Draw the ammo graphics (tics) and the ammo numeric amount. Any tics that are partial will
be alphaed out.
================
*/

static void CG_DrawCusAmmo(const centity_t* cent, const float hud_ratio)
{
	vec4_t calc_color = {};
#else
		CG_DrawPic(x - 3.4, y + 3.5, 40, 40, cgs.media.HUDblockpointMB2);
	}
	else
	{
		CG_DrawPic(x - 3.4, y + 3.5, 40, 40, cgs.media.HUDblockpoint2);
	}

	const itemDef_t* focus_item = Menu_FindItemByName(menu_hud, "blockpointamount");

	if (focus_item)
	{
		// Print blockpointamount amount
		trap->R_SetColor(focus_item->window.foreColor);

		CG_DrawNumField(
			focus_item->window.rect.x - 3.4,
			focus_item->window.rect.y + 3.5,
			3,
			cg.snap->ps.fd.blockPoints,
			focus_item->window.rect.w,
			focus_item->window.rect.h,
			NUM_FONT_SMALL,
			qfalse);
	}
}

/*
================
CG_DrawAmmo
================
*/

static void CG_DrawCusAmmo(const centity_t* cent, const menuDef_t* menu_hud)
{
	vec4_t calc_color = { 0 };
	float inc = 0.0f;

	const playerState_t* ps = &cg.snap->ps;

	// Can we find the menu?
	if (!menu_hud)
	{
		return;
	}
#endif

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon == WP_STUN_BATON || cent->currentState.weapon == WP_MELEE)
	{
		return;
	}

#ifdef SP_GAME
	const playerState_t* ps = &cg.snap->ps;
#endif

	float curr_value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	if (curr_value < 0) // No ammo
	{
		return;
	}

	//
	// ammo
	//
	if (cg.oldammo < curr_value)
	{
		cg.oldAmmoTime = cg.time + 200;
	}

	cg.oldammo = curr_value;

#ifndef SP_GAME
	itemDef_t* focus_item = NULL;

	if (weaponData[cent->currentState.weapon].energyPerShot == 0 &&
		weaponData[cent->currentState.weapon].altEnergyPerShot == 0)
	{
		//just draw "infinite"
		inc = 8.0f / MAX_HUD_TICS;
		curr_value = 8;

		focus_item = Menu_FindItemByName(menu_hud, "ammoinfinite");
		trap->R_SetColor(colorTable[CT_YELLOW]);
		if (focus_item)
		{
			CG_DrawProportionalString(focus_item->window.rect.x, focus_item->window.rect.y, "--", NUM_FONT_SMALL,
				focus_item->window.foreColor);
		}
	}
	else
	{
		focus_item = Menu_FindItemByName(menu_hud, "ammoamount");
#endif

	// Determine the color of the numeric field

	// Firing or reloading?
	if (cg.predictedPlayerState.weaponstate == WEAPON_FIRING
		&& cg.predictedPlayerState.weaponTime > 100)
	{
		memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
	}
	else
	{
		if (curr_value > 0)
		{
			if (cg.oldAmmoTime > cg.time)
			{
				memcpy(calc_color, colorTable[CT_YELLOW], sizeof(vec4_t));
			}
			else
			{
#ifdef SP_GAME
				memcpy(calc_color, otherHUDBits[OHB_AMMOAMOUNT].color, sizeof(vec4_t));
#else
					memcpy(calc_color, focus_item->window.foreColor, sizeof(vec4_t));
#endif
			}
		}
		else
		{
			memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
		}
	}

	// Print number amount
	cgi_R_SetColor(calc_color);

#ifdef SP_GAME
	CG_DrawNumField(
		SCREEN_WIDTH - (SCREEN_WIDTH - otherHUDBits[OHB_AMMOAMOUNT].xPos) + 5 * hud_ratio,
		otherHUDBits[OHB_AMMOAMOUNT].yPos + 5,
		3,
		ps->ammo[weaponData[cent->currentState.weapon].ammoIndex],
		otherHUDBits[OHB_AMMOAMOUNT].width * hud_ratio,
		otherHUDBits[OHB_AMMOAMOUNT].height,
		NUM_FONT_SMALL,
		qfalse);

	const float inc = static_cast<float>(ammoData[weaponData[cent->currentState.weapon].ammoIndex].max) / MAX_HUD_TICS;
#else
		if (focus_item)
		{
			if (cent->currentState.eFlags & EF_DOUBLE_AMMO)
			{
				inc = ammoData[weaponData[cent->currentState.weapon].ammoIndex].max * 2.0f / MAX_HUD_TICS;
			}
			else
			{
				inc = (float)ammoData[weaponData[cent->currentState.weapon].ammoIndex].max / MAX_HUD_TICS;
			}
#endif
	curr_value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

#ifdef SP_GAME
	memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));

	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
#else
			CG_DrawNumField(
				focus_item->window.rect.x + 5,
				focus_item->window.rect.y + 5,
				3,
				curr_value,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				NUM_FONT_SMALL,
				qfalse);
		}
	}

	trap->R_SetColor(colorTable[CT_WHITE]);

	// Draw tics
	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		focus_item = Menu_FindItemByName(menu_hud, ammoTicName[i]);

		if (!focus_item)
		{
			continue;
		}

		memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
#endif
		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
#ifdef SP_GAME
			memcpy(calc_color, ammoTics[i].color, sizeof(vec4_t));
			const float percent = curr_value / inc;
			calc_color[3] *= percent;
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(SCREEN_WIDTH - (SCREEN_WIDTH - ammoTics[i].xPos) + 5 * hud_ratio,
			ammoTics[i].yPos + 5,
			ammoTics[i].width * hud_ratio,
			ammoTics[i].height,
			ammoTics[i].background);
#else
			const float percent = curr_value / inc;
			calc_color[3] = percent;
		}

		trap->R_SetColor(calc_color);

		CG_DrawPic(
			focus_item->window.rect.x + 5,
			focus_item->window.rect.y + 5,
			focus_item->window.rect.w,
			focus_item->window.rect.h,
			focus_item->window.background
		);
#endif

		curr_value -= inc;
	}
}

static void CG_DrawJK2Ammo(const centity_t* cent, const int x, const int y)
{
#ifdef SP_GAME
	int num_color_i = 0;
#endif
	vec4_t calc_color = { 0 };

	const playerState_t* ps = &cg.snap->ps;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

#ifdef SP_GAME
	if (cent->currentState.weapon == WP_STUN_BATON)
	{
		return;
	}

	if (cent->currentState.weapon == WP_SABER && cent->gent)
	{
#else
	if (cent->currentState.weapon == WP_SABER)
	{
#endif
		CG_SaberWearSetColor(colorTable[CT_WHITE]);

#ifdef SP_GAME
		if (!cg.saberAnimLevelPending && cent->gent->client)
		{
			//uninitialized after a loadgame, cheat across and get it
			cg.saberAnimLevelPending = cent->gent->client->ps.saberAnimLevel;
		}
		// don't need to draw ammo, but we will draw the current saber style in this window
		switch (cg.saberAnimLevelPending)
		{
#else
		// don't need to draw ammo, but we will draw the current saber style in this window
		switch (cg.predictedPlayerState.fd.saberDrawAnimLevel)
		{
#endif
		case 1: //FORCE_LEVEL_1:
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleFast);
			break;
		case 2: //FORCE_LEVEL_2:
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleMed);
			break;
		case 3: //FORCE_LEVEL_3:
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleStrong);
			break;
		case 4: //FORCE_LEVEL_4://Desann
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleDesann);
			break;
		case 5: //FORCE_LEVEL_5://Tavion
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleTavion);
			break;
		case 6: //FORCE_LEVEL_5://STAFF
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleStaff);
			break;
		case 7: //FORCE_LEVEL_5://DUELS
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleDuels);
			break;
		case SS_BLASTER: // SS_BLASTER (2026-10-14): the Desann icon tinted pink (placeholder)
			CG_SaberWearSetColor(colorTable[CT_LTPINK]);
			CG_DrawPic(x, y, 80, 40, cgs.media.JK2HUDSaberStyleDesann);
			break;
		default:;
		}
		return;
	}
	float value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	if (value < 0) // No ammo
	{
		return;
	}

#ifdef SP_GAME
	//
	// ammo
	//
	if (cg.oldammo < value)
	{
		cg.oldAmmoTime = cg.time + 200;
	}

	cg.oldammo = value;

	// Firing or reloading?
	if (cg.predictedPlayerState.weaponstate == WEAPON_FIRING
		&& cg.predictedPlayerState.weaponTime > 100)
	{
		num_color_i = CT_LTGREY;
	}
	else
	{
		if (value > 0)
		{
			if (cg.oldAmmoTime > cg.time)
			{
				num_color_i = CT_YELLOW;
			}
			else
			{
				num_color_i = CT_HUD_ORANGE;
			}
		}
		else
		{
			num_color_i = CT_RED;
		}
	}

	cgi_R_SetColor(colorTable[num_color_i]);
	CG_DrawNumField(x + 29, y + 26, 3, value, 6, 12, NUM_FONT_SMALL, qfalse);

	const float inc = static_cast<float>(ammoData[weaponData[cent->currentState.weapon].ammoIndex].max) /
		MAX_DATAPADTICS;
#else
	const int num_color_i = CT_HUD_ORANGE;

	trap->R_SetColor(colorTable[num_color_i]);

	if (cent->currentState.weapon == WP_STUN_BATON)
	{
	}
	else
	{
		CG_DrawNumField(x + 30, y + 26, 3, value, 6, 12, NUM_FONT_SMALL, qfalse);
	}

	const float inc = (float)ammoData[weaponData[cent->currentState.weapon].ammoIndex].max / MAX_TICS;
#endif
	value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

#ifdef SP_GAME
	for (int i = MAX_DATAPADTICS - 1; i >= 0; i--)
	{
#else
	for (int i = MAX_TICS - 1; i >= 0; i--)
	{
#endif
		if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			const float percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x + JK2ammoTicPos[i].x,
			y + JK2ammoTicPos[i].y,
			JK2ammoTicPos[i].width,
			JK2ammoTicPos[i].height,
			JK2ammoTicPos[i].tic);

		value -= inc;
	}
}

/*
================
CG_DrawHealth
================
*/

#ifdef SP_GAME
static void CG_DrawCusHealth(const float hud_ratio)
{
	vec4_t calc_color = {};
	const playerState_t* ps = &cg.snap->ps;

	// Print all the tics of the health graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = static_cast<float>(ps->stats[STAT_MAX_HEALTH]) / MAX_HUD_TICS;
	float curr_value = ps->stats[STAT_HEALTH];
	memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			memcpy(calc_color, healthTics[i].color, sizeof(vec4_t));
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(
			healthTics[i].xPos - 3.3 * hud_ratio,
			healthTics[i].yPos + 3.5,
			healthTics[i].width * hud_ratio,
			healthTics[i].height,
			healthTics[i].background
		);

		curr_value -= inc;
	}

	if (cg.snap->ps.weapon == WP_SABER)
	{
		// Print force health amount
		cgi_R_SetColor(otherHUDBits[OHB_HEALTHAMOUNT].color);

		CG_DrawNumField(
			otherHUDBits[OHB_HEALTHAMOUNT].xPos - 3.3 * hud_ratio,
			otherHUDBits[OHB_HEALTHAMOUNT].yPos + 3.5,
			3,
			ps->stats[STAT_HEALTH],
			otherHUDBits[OHB_HEALTHAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_HEALTHAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
	else
	{
		// Print force health amount
		cgi_R_SetColor(otherHUDBits[OHB_HEALTHAMOUNTALT].color);

		CG_DrawNumField(
			otherHUDBits[OHB_HEALTHAMOUNTALT].xPos - 3.3 * hud_ratio,
			otherHUDBits[OHB_HEALTHAMOUNTALT].yPos + 3.5,
			3,
			ps->stats[STAT_HEALTH],
			otherHUDBits[OHB_HEALTHAMOUNTALT].width * hud_ratio,
			otherHUDBits[OHB_HEALTHAMOUNTALT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
}

/*
================
CG_DrawArmor

Draw the armor graphics (tics) and the armor numeric amount. Any tics that are partial will
be alphaed out.
================
*/

static void CG_Draw_JKA_Armor(const float hud_ratio)
{
	vec4_t calc_color = {};
	const playerState_t* ps = &cg.snap->ps;

	// Print all the tics of the armor graphic
	// Look at the amount of armor left and show only as much of the graphic as there is armor.
	// Use alpha to fade out partial section of armor
	// MAX_HEALTH is the same thing as max armor
	const float inc = static_cast<float>(ps->stats[STAT_MAX_HEALTH]) / MAX_HUD_TICS;
	float curr_value = ps->stats[STAT_ARMOR];
#else
static void CG_DrawCusHealth(const menuDef_t* menu_hud)
{
	vec4_t calc_color = { 0 };
	itemDef_t* focus_item = NULL;

	// Can we find the menu?
	if (!menu_hud)
	{
		return;
	}

	const playerState_t* ps = &cg.snap->ps;

	// What's the health?
	int health_amt = ps->stats[STAT_HEALTH];
	if (health_amt > ps->stats[STAT_MAX_HEALTH])
	{
		health_amt = ps->stats[STAT_MAX_HEALTH];
	}

	const int inc = (float)ps->stats[STAT_MAX_HEALTH] / MAX_HUD_TICS;
	int curr_value = health_amt;

	// Print the health tics, fading out the one which is partial health
	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
		focus_item = Menu_FindItemByName(menu_hud, healthTicName[i]);

		if (!focus_item) // This is bad
		{
			continue;
		}

		memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = (float)curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		trap->R_SetColor(calc_color);

		CG_DrawPic(
			focus_item->window.rect.x - 3.4,
			focus_item->window.rect.y + 3.5,
			focus_item->window.rect.w,
			focus_item->window.rect.h,
			focus_item->window.background
		);

		curr_value -= inc;
	}

	if (cg.snap->ps.weapon == WP_SABER)
	{
		// Print the mueric amount
		focus_item = Menu_FindItemByName(menu_hud, "healthamount");

		if (focus_item)
		{
			// Print health amount
			trap->R_SetColor(focus_item->window.foreColor);

			CG_DrawNumField(
				focus_item->window.rect.x - 3.4,
				focus_item->window.rect.y + 3.5,
				3,
				ps->stats[STAT_HEALTH],
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				NUM_FONT_SMALL,
				qfalse);
		}
	}
	else
	{
		// Print the mueric amount
		focus_item = Menu_FindItemByName(menu_hud, "healthamountmp");

		if (focus_item)
		{
			// Print health amount
			trap->R_SetColor(focus_item->window.foreColor);

			CG_DrawNumField(
				focus_item->window.rect.x - 3.4,
				focus_item->window.rect.y + 1,
				3,
				ps->stats[STAT_HEALTH],
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				NUM_FONT_SMALL,
				qfalse);
		}
	}
}

/*
================
CG_DrawArmor
================
*/

static void CG_Draw_JKA_Armor(const menuDef_t* menu_hud)
{
	vec4_t calc_color = { 0 };
	itemDef_t* focus_item = NULL;

	//ps = &cg.snap->ps;
	const playerState_t* ps = &cg.predictedPlayerState;

	// Can we find the menu?
	if (!menu_hud)
	{
		return;
	}

	const int max_armor = ps->stats[STAT_MAX_HEALTH];

	int curr_value = ps->stats[STAT_ARMOR];
	const int inc = (float)max_armor / MAX_HUD_TICS;
#endif

	memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
	for (int i = MAX_HUD_TICS - 1; i >= 0; i--)
	{
#ifndef SP_GAME
		focus_item = Menu_FindItemByName(menu_hud, armorTicName[i]);

		if (!focus_item) // This is bad
		{
			continue;
		}

		memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
#endif
		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
#ifdef SP_GAME
			memcpy(calc_color, armorTics[i].color, sizeof(vec4_t));
			const float percent = curr_value / inc;
#else
			const float percent = (float)curr_value / inc;
#endif
			calc_color[3] *= percent;
		}

		cgi_R_SetColor(calc_color);

		if (i == MAX_HUD_TICS - 1 && curr_value < inc)
		{
			if (cg.HUDArmorFlag)
			{
#ifdef SP_GAME
				CG_DrawPic(
					armorTics[i].xPos - 3.4 * hud_ratio,
					armorTics[i].yPos + 3.5,
					armorTics[i].width * hud_ratio,
					armorTics[i].height,
					armorTics[i].background
				);
			}
		}
		else
		{
			CG_DrawPic(
				armorTics[i].xPos - 3.4 * hud_ratio,
				armorTics[i].yPos + 3.5,
				armorTics[i].width * hud_ratio,
				armorTics[i].height,
				armorTics[i].background
			);
#else
				CG_DrawPic(
					focus_item->window.rect.x - 3.4,
					focus_item->window.rect.y + 3.5,
					focus_item->window.rect.w,
					focus_item->window.rect.h,
					focus_item->window.background
				);
			}
		}
		else
		{
			CG_DrawPic(
				focus_item->window.rect.x - 3.4,
				focus_item->window.rect.y + 3.5,
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				focus_item->window.background
			);
#endif
		}

		curr_value -= inc;
	}

	if (cg.snap->ps.weapon == WP_SABER)
	{
#ifdef SP_GAME
		// Print armor amount
		cgi_R_SetColor(otherHUDBits[OHB_ARMORAMOUNT].color);

		CG_DrawNumField(
			otherHUDBits[OHB_ARMORAMOUNT].xPos - 3.4 * hud_ratio,
			otherHUDBits[OHB_ARMORAMOUNT].yPos + 23,
			3,
			ps->stats[STAT_ARMOR],
			otherHUDBits[OHB_ARMORAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_ARMORAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
	}
	else
	{
		// Print armor amount
		cgi_R_SetColor(otherHUDBits[OHB_ARMORAMOUNT].color);

		CG_DrawNumField(
			otherHUDBits[OHB_ARMORAMOUNT].xPos - 3.4 * hud_ratio,
			otherHUDBits[OHB_ARMORAMOUNT].yPos + 3.5,
			3,
			ps->stats[STAT_ARMOR],
			otherHUDBits[OHB_ARMORAMOUNT].width * hud_ratio,
			otherHUDBits[OHB_ARMORAMOUNT].height,
			NUM_FONT_SMALL,
			qfalse);
#else
		focus_item = Menu_FindItemByName(menu_hud, "armoramount");

		if (focus_item)
		{
			// Print armor amount
			trap->R_SetColor(focus_item->window.foreColor);

			CG_DrawNumField(
				focus_item->window.rect.x - 3.4,
				focus_item->window.rect.y + 23,
				3,
				ps->stats[STAT_ARMOR],
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				NUM_FONT_SMALL,
				qfalse);
		}
	}
	else
	{
		focus_item = Menu_FindItemByName(menu_hud, "armoramount");

		if (focus_item)
		{
			// Print armor amount
			trap->R_SetColor(focus_item->window.foreColor);

			CG_DrawNumField(
				focus_item->window.rect.x - 3.4,
				focus_item->window.rect.y + 3.5,
				3,
				ps->stats[STAT_ARMOR],
				focus_item->window.rect.w,
				focus_item->window.rect.h,
				NUM_FONT_SMALL,
				qfalse);
		}
#endif
	}

	// If armor is low, flash a graphic to warn the player
	if (ps->stats[STAT_ARMOR]) // Is there armor? Draw the HUD Armor TIC
	{
		const float quarter_armor = ps->stats[STAT_MAX_HEALTH] / 4.0f;

		// Make tic flash if armor is at 25% of full armor
		if (ps->stats[STAT_ARMOR] < quarter_armor) // Do whatever the flash timer says
		{
			if (cg.HUDTickFlashTime < cg.time) // Flip at the same time
			{
				cg.HUDTickFlashTime = cg.time + 400;
				if (cg.HUDArmorFlag)
				{
					cg.HUDArmorFlag = qfalse;
				}
				else
				{
					cg.HUDArmorFlag = qtrue;
				}
			}
		}
		else
		{
			cg.HUDArmorFlag = qtrue;
		}
	}
	else // No armor? Don't show it.
	{
		cg.HUDArmorFlag = qfalse;
	}
}

static void CG_DrawJK2Armor(const centity_t* cent, const int x, const int y)
{
	vec4_t calc_color = { 0 };

	const playerState_t* ps = &cg.snap->ps;

	//	Outer Armor circular
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));

#ifdef SP_GAME
	const float hold = ps->stats[STAT_ARMOR] - ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2);
	float armor_percent = static_cast<float>(hold) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
#else
	int armor = ps->stats[STAT_ARMOR];

	if (armor > ps->stats[STAT_MAX_HEALTH])
	{
		armor = ps->stats[STAT_MAX_HEALTH];
	}

	const float hold = armor - (ps->stats[STAT_MAX_HEALTH] / 2.0f);
	float armor_percent = hold / (ps->stats[STAT_MAX_HEALTH] / 2.0f);
#endif
	if (armor_percent < 0)
	{
		armor_percent = 0;
	}
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDArmor1);

	// Inner Armor circular
	if (armor_percent > 0)
	{
		armor_percent = 1;
	}
	else
	{
#ifdef SP_GAME
		armor_percent = static_cast<float>(ps->stats[STAT_ARMOR]) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
#else
		armor_percent = (float)ps->stats[STAT_ARMOR] / (ps->stats[STAT_MAX_HEALTH] / 2.0f);
#endif
	}
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDArmor2); //	Inner Armor circular

#ifndef SP_GAME
	if (ps->stats[STAT_ARMOR]) // Is there armor? Draw the HUD Armor TIC
	{
		// Make tic flash if inner armor is at 50% (25% of full armor)
		if (armor_percent < .5) // Do whatever the flash timer says
		{
			if (cg.HUDTickFlashTime < cg.time) // Flip at the same time
			{
				cg.HUDTickFlashTime = cg.time + 100;
				if (cg.HUDArmorFlag)
				{
					cg.HUDArmorFlag = qfalse;
				}
				else
				{
					cg.HUDArmorFlag = qtrue;
				}
			}
		}
		else
		{
			cg.HUDArmorFlag = qtrue;
		}
	}
	else // No armor? Don't show it.
	{
		cg.HUDArmorFlag = qfalse;
	}
#endif

	cgi_R_SetColor(colorTable[CT_HUD_GREEN]);

	if (cent->currentState.weapon == WP_SABER)
	{
#ifdef SP_GAME
		CG_DrawNumField(x + 16 + 14, y + 40 + 16, 3, ps->stats[STAT_ARMOR], 4, 7, NUM_FONT_SMALL, qfalse);
#else
		CG_DrawNumField(x + 16 + 14, y + 40 + 16, 3, ps->stats[STAT_ARMOR], 4, 8, NUM_FONT_SMALL, qfalse);
#endif
	}
	else
	{
		CG_DrawNumField(x + 16 + 14, y + 40 + 14, 3, ps->stats[STAT_ARMOR], 6, 12, NUM_FONT_SMALL, qfalse);
	}
}

#ifdef SP_GAME
static void CG_DrawCusJK2Armor(const centity_t* cent, const int x, const int y)
{
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	//	Outer Armor circular
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));

	const float hold = ps->stats[STAT_ARMOR] - ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2);
	float armor_percent = static_cast<float>(hold) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	if (armor_percent < 0)
	{
		armor_percent = 0;
	}
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x + 2, y - 2, 80, 80, cgs.media.JK2HUDArmor1);

	// Inner Armor circular
	if (armor_percent > 0)
	{
		armor_percent = 1;
	}
	else
	{
		armor_percent = static_cast<float>(ps->stats[STAT_ARMOR]) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	}
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x + 2, y - 2, 80, 80, cgs.media.JK2HUDArmor2);

	cgi_R_SetColor(colorTable[CT_HUD_GREEN]);

	if (cent->currentState.weapon == WP_SABER)
	{
		CG_DrawNumField(x + 31, y + 49, 3, ps->stats[STAT_ARMOR], 4, 8, NUM_FONT_SMALL, qfalse);
	}
	else
	{
		CG_DrawNumField(x + 31, y + 30, 3, ps->stats[STAT_ARMOR], 4, 8, NUM_FONT_SMALL, qfalse);
	}
}
#endif

static void CG_DrawJK2Health(const int x, const int y)
{
	vec4_t calc_color = { 0 };

	const playerState_t* ps = &cg.snap->ps;

	memcpy(calc_color, colorTable[CT_HUD_RED], sizeof(vec4_t));
	const float health_percent = (float)(ps->stats[STAT_HEALTH]) / ps->stats[STAT_MAX_HEALTH];
	calc_color[0] *= health_percent;
	calc_color[1] *= health_percent;
	calc_color[2] *= health_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDHealth);

	// Draw the ticks
	if (cg.HUDHealthFlag)
	{
		cgi_R_SetColor(colorTable[CT_HUD_RED]);
		CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDHealthTic);
	}

	cgi_R_SetColor(colorTable[CT_HUD_RED]);

#ifdef SP_GAME
	CG_DrawNumField(x + 16, y + 40, 3, ps->stats[STAT_HEALTH], 6, 12, NUM_FONT_SMALL, qtrue);
#else
	CG_DrawNumField(x + 16, y + 40, 3, ps->stats[STAT_HEALTH], 6, 12, NUM_FONT_SMALL, qfalse);
#endif
}

static void CG_DrawJK2HealthSJE(const int x, const int y)
{
	vec4_t calc_color = { 0 };

	const playerState_t* ps = &cg.snap->ps;

	memcpy(calc_color, colorTable[CT_HUD_RED], sizeof(vec4_t));
	const float health_percent = (float)(ps->stats[STAT_HEALTH]) / ps->stats[STAT_MAX_HEALTH];
	calc_color[0] *= health_percent;
	calc_color[1] *= health_percent;
	calc_color[2] *= health_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 40, 40, cgs.media.JK2HUDHealth);

	// Draw the ticks
	if (cg.HUDHealthFlag)
	{
		cgi_R_SetColor(colorTable[CT_HUD_RED]);
		CG_DrawPic(x, y, 40, 40, cgs.media.JK2HUDHealthTic);
	}

	cgi_R_SetColor(colorTable[CT_HUD_RED]);

	CG_DrawNumField(x + 2, y + 26, 3, ps->stats[STAT_HEALTH], 4, 7, NUM_FONT_SMALL, qtrue);
}

#ifdef SP_GAME
static void CG_DrawJK2blockPoints(const int x, const int y)
{
	vec4_t calc_color = {};

	// Only draw block points for the real player
	if (cg.snap->ps.clientNum != 0)
	{
#else
static void CG_DrawJK2blockPoints(const int x, const int y, const menuDef_t* menu_hud)
{
	vec4_t calc_color = { 0 };

	if (cg.snap->ps.clientNum != cg.clientNum)
	{
#endif
		return; // Not the local player — do NOT draw or play sounds
	}

	//	Outer block circular
	//==========================================================================================================//

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		memcpy(calc_color, colorTable[CT_GREEN], sizeof(vec4_t));
	}
	else
	{
		memcpy(calc_color, colorTable[CT_MAGENTA], sizeof(vec4_t));
	}

	const float hold = cg.snap->ps.SHR_blockPoints - BLOCK_POINTS_MAX / 2.0f;
#ifdef SP_GAME
	float block_percent = static_cast<float>(hold) / (static_cast<float>(BLOCK_POINTS_MAX) / 2);

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	// Player-only block HUD flashing
	const qboolean playerFlashActive = (cg.blockHUDTotalFlashTime > cg.time) ? qtrue : qfalse;
	const qboolean playerLowBlock = (cg.snap->ps.blockPoints < BLOCKPOINTS_WARNING) ? qtrue : qfalse;

	// Only the player should trigger HUD flashing
	if (playerFlashActive == qtrue || playerLowBlock == qtrue)
	{
#else
	float block_percent = (float)hold / (BLOCK_POINTS_MAX / 2.0f);

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	if (cg.blockHUDTotalFlashTime > cg.time || cg.snap->ps.fd.blockPoints < BLOCKPOINTS_WARNING)
	{
#endif
		if (cg.blockHUDNextFlashTime < cg.time)
		{
			cg.blockHUDNextFlashTime = cg.time + 400;
#ifdef SP_GAME
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.overload);

			cg.blockHUDActive = (cg.blockHUDActive == qtrue) ? qfalse : qtrue;
#else
			//trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.overload);

			if (cg.blockHUDActive)
			{
				cg.blockHUDActive = qfalse;
			}
			else
			{
				cg.blockHUDActive = qtrue;
			}
#endif
		}
	}
	else // turn HUD back on if it had just finished flashing time.
	{
		cg.blockHUDNextFlashTime = 0;
		cg.blockHUDActive = qtrue;
	}

	if (block_percent < 0)
	{
		block_percent = 0;
	}

	calc_color[0] *= block_percent;
	calc_color[1] *= block_percent;
	calc_color[2] *= block_percent;

	cgi_R_SetColor(calc_color);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		CG_DrawPic(x, y, 35, 35, cgs.media.HUDblockpointMB1);
	}
	else
	{
		CG_DrawPic(x, y, 35, 35, cgs.media.HUDblockpoint1);
	}

	// Inner block circular
	//==========================================================================================================//
	if (block_percent > 0)
	{
		block_percent = 1;
	}
	else
	{
#ifdef SP_GAME
		block_percent = static_cast<float>(cg.snap->ps.blockPoints) / (static_cast<float>(BLOCK_POINTS_MAX) / 2);
#else
		block_percent = (float)cg.snap->ps.fd.blockPoints / (BLOCK_POINTS_MAX / 2.0f);
#endif
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		memcpy(calc_color, colorTable[CT_GREEN], sizeof(vec4_t));
	}
	else
	{
		memcpy(calc_color, colorTable[CT_MAGENTA], sizeof(vec4_t));
	}

	calc_color[0] *= block_percent;
	calc_color[1] *= block_percent;
	calc_color[2] *= block_percent;

	cgi_R_SetColor(calc_color);

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING)
	{
		//blockingflag is on
		CG_DrawPic(x, y, 35, 35, cgs.media.HUDblockpointMB2);
	}
	else
	{
		CG_DrawPic(x, y, 35, 35, cgs.media.HUDblockpoint2);
	}

#ifdef SP_GAME
	// Print force health amount
	cgi_R_SetColor(otherHUDBits[OHB_JK2BLOCKAMOUNT].color);

	CG_DrawNumField(
		otherHUDBits[OHB_JK2BLOCKAMOUNT].xPos,
		otherHUDBits[OHB_JK2BLOCKAMOUNT].yPos,
		3,
		cg.snap->ps.blockPoints,
		otherHUDBits[OHB_JK2BLOCKAMOUNT].width,
		otherHUDBits[OHB_JK2BLOCKAMOUNT].height,
		NUM_FONT_SMALL,
		qfalse);
}

constexpr auto MAX_VHUD_SHIELD_TICS = 12;
constexpr auto MAX_VHUD_SPEED_TICS = 5;
constexpr auto MAX_VHUD_ARMOR_TICS = 5;
constexpr auto MAX_VHUD_AMMO_TICS = 5;

static void CG_DrawVehicleSheild(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {}, calc_color = {};
	qhandle_t background = 0;
	float curr_value = 0.0f, max_health = 0.0f;

	//riding some kind of living creature
	if (p_veh->m_pVehicleInfo->type == VH_ANIMAL || p_veh->m_pVehicleInfo->type == VH_FLIER)
	{
		max_health = 100.0f;
		curr_value = p_veh->m_pParentEntity->health;
	}
	else //normal vehicle
	{
		max_health = p_veh->m_pVehicleInfo->armor;
		curr_value = p_veh->m_iArmor;
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"shieldbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = max_health / MAX_VHUD_SHIELD_TICS;
	for (int i = 1; i <= MAX_VHUD_SHIELD_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "shield_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		memcpy(calc_color, color, sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

// The HUD.menu file has the graphic print with a negative height, so it will print from the bottom up.
static void CG_DrawVehicleTurboRecharge(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	qhandle_t background = 0;
	vec4_t color = {};

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"turborecharge",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		float percent = 0.0f;
		const int diff = cg.time - p_veh->m_iTurboTime;

		// Calc max time

		if (diff > p_veh->m_pVehicleInfo->turboRecharge)
		{
			percent = 1.0f;
			cgi_R_SetColor(colorTable[CT_GREEN]);
		}
		else
		{
			percent = static_cast<float>(diff) / p_veh->m_pVehicleInfo->turboRecharge;
			if (percent < 0.0f)
			{
				percent = 0.0f;
			}
			cgi_R_SetColor(colorTable[CT_RED]);
		}

		height *= percent;

		CG_DrawPic(x_pos, y_pos, width, height, cgs.media.whiteShader); // Top
	}
}

static void CG_DrawVehicleSpeed(const Vehicle_t* p_veh, const char* ent_hud)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	qhandle_t background = 0;
	const gentity_t* parent = p_veh->m_pParentEntity;
	const playerState_t* parent_ps = &parent->client->ps;
	vec4_t color = {}, calc_color = {};

	if (cgi_UI_GetMenuItemInfo(
		ent_hud,
		"speedbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	const float max_speed = p_veh->m_pVehicleInfo->speedMax;
	float curr_value = parent_ps->speed;

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = static_cast<float>(max_speed) / MAX_VHUD_SPEED_TICS;
	for (int i = 1; i <= MAX_VHUD_SPEED_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "speed_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			ent_hud,
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		if (level.time > p_veh->m_iTurboTime)
		{
			memcpy(calc_color, color, sizeof(vec4_t));
		}
		else // In turbo mode
		{
			if (cg.VHUDFlashTime < cg.time)
			{
				cg.VHUDFlashTime = cg.time + 400;
				if (cg.VHUDTurboFlag)
				{
					cg.VHUDTurboFlag = qfalse;
				}
				else
				{
					cg.VHUDTurboFlag = qtrue;
				}
			}

			if (cg.VHUDTurboFlag)
			{
				memcpy(calc_color, colorTable[CT_LTRED1], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, color, sizeof(vec4_t));
			}
		}

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

static void CG_DrawVehicleArmor(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	qhandle_t background = 0;
	vec4_t color = {}, calc_color = {};

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"armorbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	const float max_armor = p_veh->m_iArmor;
	float curr_value = p_veh->m_pVehicleInfo->armor;

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = static_cast<float>(max_armor) / MAX_VHUD_ARMOR_TICS;
	for (int i = 1; i <= MAX_VHUD_ARMOR_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "armor_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		memcpy(calc_color, color, sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

// A weapon of the vehicle is out of ammo (EV_NOAMMO): its bar flashes red for half a second, as in MP.
int cg_vehicleAmmoWarning = 0;
int cg_vehicleAmmoWarningTime = 0;

// One ammo bar of the vehicle HUD: a background and its tics, for one of the two weapons.
static void CG_DrawVehicleAmmoBar(const Vehicle_t* p_veh, const int weapon_num, const char* background_item,
	const char* tic_item, const int num_tics)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	qhandle_t background = 0;
	vec4_t color = {}, calc_color = {};

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		background_item,
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	const float max_ammo = p_veh->m_pVehicleInfo->weapon[weapon_num].ammoMax;
	float curr_value = p_veh->weaponStatus[weapon_num].ammo;
	const float inc = static_cast<float>(max_ammo) / MAX_VHUD_AMMO_TICS;
	for (int i = 1; i <= num_tics; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "%s%d", tic_item, i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		if (cg_vehicleAmmoWarningTime > cg.time && cg_vehicleAmmoWarning == weapon_num)
		{
			memcpy(calc_color, colorTable[CT_RED], sizeof(vec4_t));
			calc_color[3] = sin(cg.time * 0.005) * 0.5f + 0.5f;
		}
		else
		{
			memcpy(calc_color, color, sizeof(vec4_t));

			if (curr_value <= 0) // don't show tic
			{
				break;
			}
			if (curr_value < inc) // partial tic (alpha it out)
			{
				const float percent = curr_value / inc;
				calc_color[3] *= percent; // Fade it out
			}
		}

		cgi_R_SetColor(calc_color);
		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

// The ammo of the vehicle, as MP draws it: one bar for a vehicle with one weapon, an upper and a lower one for two.
static void CG_DrawVehicleAmmo(const Vehicle_t* p_veh)
{
	if (p_veh->m_pVehicleInfo->weapon[0].ID && p_veh->m_pVehicleInfo->weapon[1].ID)
	{
		//(MP draws one tic less on these two bars than the menu has; kept, so that both look alike)
		CG_DrawVehicleAmmoBar(p_veh, 0, "ammoupperbackground", "ammoupper_tic", MAX_VHUD_AMMO_TICS - 1);
		CG_DrawVehicleAmmoBar(p_veh, 1, "ammolowerbackground", "ammolower_tic", MAX_VHUD_AMMO_TICS - 1);
	}
	else if (p_veh->m_pVehicleInfo->weapon[0].ID)
	{
		CG_DrawVehicleAmmoBar(p_veh, 0, "ammobackground", "ammo_tic", MAX_VHUD_AMMO_TICS);
	}
}

// The "weapons linked" light of the vehicle HUD.
static void CG_DrawVehicleWeaponsLinked(const Vehicle_t* p_veh)
{
	static qboolean cg_drawLink = qfalse;
	auto draw_link = static_cast<qboolean>(p_veh->m_pVehicleInfo->weapon[0].linkable == 2
		|| p_veh->m_pVehicleInfo->weapon[1].linkable == 2 //weapon is always linked
		|| p_veh->weaponStatus[0].linked || p_veh->weaponStatus[1].linked);

	if (cg_drawLink != draw_link)
	{
		//state changed, play sound
		cg_drawLink = draw_link;
		cgi_S_StartSound(nullptr, cg.snap->ps.clientNum, CHAN_LOCAL,
			cgi_S_RegisterSound("sound/vehicles/common/linkweaps.wav"));
	}

	if (draw_link)
	{
		int x_pos = 0, y_pos = 0, width = 0, height = 0;
		qhandle_t background = 0;
		vec4_t color = {};

		if (cgi_UI_GetMenuItemInfo("swoopvehiclehud", "weaponslinked", &x_pos, &y_pos, &width, &height, color,
			&background))
		{
			cgi_R_SetColor(colorTable[CT_CYAN]);
			CG_DrawPic(x_pos, y_pos, width, height, cgs.media.whiteShader);
		}
	}
}

/*
The ship's damage indicator, as in MP: a ring with the ship in four parts (green, yellow, red, grey as each part is hit)
and its shields over it. One for the ship the player flies ("vehicledamagehud") and one for the ship under his crosshair
("enemyvehicledamagehud").
*/
enum
{
	VEH_DAMAGE_FRONT = 0,
	VEH_DAMAGE_BACK,
	VEH_DAMAGE_LEFT,
	VEH_DAMAGE_RIGHT,
};

struct veh_damage_t
{
	const char* itemName;
	short heavyDamage;
	short lightDamage;
};

static const veh_damage_t vehDamageData[4] =
{
	{ "vehicle_front", SHIPSURF_DAMAGE_FRONT_HEAVY, SHIPSURF_DAMAGE_FRONT_LIGHT },
	{ "vehicle_back", SHIPSURF_DAMAGE_BACK_HEAVY, SHIPSURF_DAMAGE_BACK_LIGHT },
	{ "vehicle_left", SHIPSURF_DAMAGE_LEFT_HEAVY, SHIPSURF_DAMAGE_LEFT_LIGHT },
	{ "vehicle_right", SHIPSURF_DAMAGE_RIGHT_HEAVY, SHIPSURF_DAMAGE_RIGHT_LIGHT },
};

// A HUD image of a vehicle. The game reads the .veh file and cannot register shaders, so it keeps the name.
static qhandle_t CG_VehicleHudShader(const char* shader_name)
{
	if (!shader_name || !shader_name[0])
	{
		return 0;
	}
	return cgi_R_RegisterShaderNoMip(shader_name);
}

// Draw health graphic for given part of vehicle
static void CG_DrawVehicleDamage(const Vehicle_t* p_veh, const int broken_limbs, const char* menu_name, const float alpha,
	const int index)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	if (!cgi_UI_GetMenuItemInfo(menu_name, vehDamageData[index].itemName, &x_pos, &y_pos, &width, &height, color,
		&background))
	{
		return;
	}

	int color_i = 0;
	if (broken_limbs & 1 << vehDamageData[index].heavyDamage)
	{
		color_i = CT_RED;
		if (broken_limbs & 1 << vehDamageData[index].lightDamage)
		{
			color_i = CT_DKGREY;
		}
	}
	else if (broken_limbs & 1 << vehDamageData[index].lightDamage)
	{
		color_i = CT_YELLOW;
	}
	else
	{
		color_i = CT_GREEN;
	}

	VectorCopy4(colorTable[color_i], color);
	color[3] = alpha;
	cgi_R_SetColor(color);

	const char* graphic = nullptr;
	switch (index)
	{
	case VEH_DAMAGE_FRONT:
		graphic = p_veh->m_pVehicleInfo->iconFront;
		break;
	case VEH_DAMAGE_BACK:
		graphic = p_veh->m_pVehicleInfo->iconBack;
		break;
	case VEH_DAMAGE_LEFT:
		graphic = p_veh->m_pVehicleInfo->iconLeft;
		break;
	case VEH_DAMAGE_RIGHT:
		graphic = p_veh->m_pVehicleInfo->iconRight;
		break;
	default:;
	}

	const qhandle_t graphic_handle = CG_VehicleHudShader(graphic);
	if (graphic_handle)
	{
		CG_DrawPic(x_pos, y_pos, width, height, graphic_handle);
	}
}

// Used on both damage indicators :  player vehicle and the vehicle the player is locked on
static void CG_DrawVehicleDamageHUD(const Vehicle_t* p_veh, const float perc_shields, const char* menu_name,
	const float alpha)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t item_color = {}, color = { 0.0f, 0.0f, 0.0f, 1.0f };
	qhandle_t background = 0;
	const gentity_t* veh = p_veh->m_pParentEntity;

	if (!veh || !veh->client)
	{
		return;
	}
	const int broken_limbs = veh->client->ps.brokenLimbs;

	qhandle_t shader = CG_VehicleHudShader(p_veh->m_pVehicleInfo->dmgIndicBackground);
	if (shader && cgi_UI_GetMenuItemInfo(menu_name, "background", &x_pos, &y_pos, &width, &height, item_color,
		&background))
	{
		const centity_t* veh_cent = &cg_entities[veh->s.number];
		if (veh_cent->damageTime > cg.time)
		{
			//ship shields currently taking damage
			float perc = 1.0f - (veh_cent->damageTime - cg.time) / 2000.0f/*MIN_SHIELD_TIME*/;
			if (perc < 0.0f)
			{
				perc = 0.0f;
			}
			else if (perc > 1.0f)
			{
				perc = 1.0f;
			}
			color[0] = item_color[0]; //flash red
			color[1] = item_color[1] * perc; //fade other colors back in over time
			color[2] = item_color[2] * perc; //fade other colors back in over time
			color[3] = item_color[3] * alpha;
		}
		else
		{
			VectorCopy4(item_color, color);
			color[3] *= alpha;
		}
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, shader);
	}

	shader = CG_VehicleHudShader(p_veh->m_pVehicleInfo->dmgIndicFrame);
	if (shader && cgi_UI_GetMenuItemInfo(menu_name, "outer_frame", &x_pos, &y_pos, &width, &height, item_color,
		&background))
	{
		item_color[3] *= alpha;
		cgi_R_SetColor(item_color);
		CG_DrawPic(x_pos, y_pos, width, height, shader);
	}

	shader = CG_VehicleHudShader(p_veh->m_pVehicleInfo->dmgIndicShield);
	if (shader && cgi_UI_GetMenuItemInfo(menu_name, "shields", &x_pos, &y_pos, &width, &height, item_color,
		&background))
	{
		VectorCopy4(colorTable[CT_HUD_GREEN], color);
		color[3] = perc_shields * alpha;
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, shader);
	}

	//FIXME: when ship explodes, either stop drawing ship or draw all parts black
	CG_DrawVehicleDamage(p_veh, broken_limbs, menu_name, alpha, VEH_DAMAGE_FRONT);
	CG_DrawVehicleDamage(p_veh, broken_limbs, menu_name, alpha, VEH_DAMAGE_BACK);
	CG_DrawVehicleDamage(p_veh, broken_limbs, menu_name, alpha, VEH_DAMAGE_LEFT);
	CG_DrawVehicleDamage(p_veh, broken_limbs, menu_name, alpha, VEH_DAMAGE_RIGHT);

	cgi_R_SetColor(nullptr);
}

// How full a ship's shields are, 0 to 1.
static float CG_VehicleShieldFraction(const Vehicle_t* p_veh)
{
	if (p_veh->m_pVehicleInfo->shields <= 0)
	{
		return 0.0f;
	}
	const float perc = static_cast<float>(p_veh->m_iShields) / static_cast<float>(p_veh->m_pVehicleInfo->shields);
	return perc < 0.0f ? 0.0f : perc > 1.0f ? 1.0f : perc;
}

static int cg_targVeh = ENTITYNUM_NONE;
static int cg_targVehLastTime = 0;

// The ship the player has targeted: the one his missile is locked on, or the one under (or lately under) his crosshair.
static const Vehicle_t* CG_CheckTargetVehicle(const Vehicle_t* my_veh, float* alpha)
{
	int target_num = ENTITYNUM_NONE;

	*alpha = 1.0f;

	if (g_rocketLockEntNum > 0 && g_rocketLockEntNum < ENTITYNUM_WORLD)
	{
		target_num = g_rocketLockEntNum;
	}
	else if (g_crosshairEntNum > 0 && g_crosshairEntNum < ENTITYNUM_WORLD)
	{
		target_num = g_crosshairEntNum;
	}

	if (target_num < ENTITYNUM_WORLD)
	{
		const gentity_t* target = &g_entities[target_num];
		if (target->inuse && target->client && !target->m_pVehicle && target->s.m_iVehicleNum)
		{
			//someone in a vehicle
			target_num = target->s.m_iVehicleNum;
			target = &g_entities[target_num];
		}
		if (target->inuse && target->client && target->health > 0
			&& target->m_pVehicle && target->m_pVehicle != my_veh
			&& target->m_pVehicle->m_pVehicleInfo
			&& target->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//it's a ship
			cg_targVeh = target_num;
			cg_targVehLastTime = cg.time;
			return target->m_pVehicle;
		}
	}

	if (cg_targVehLastTime && cg_targVeh < ENTITYNUM_WORLD
		&& cg.time >= cg_targVehLastTime && cg.time - cg_targVehLastTime < 3000)
	{
		const gentity_t* target = &g_entities[cg_targVeh];
		if (target->inuse && target->client && target->m_pVehicle && target->m_pVehicle != my_veh
			&& target->m_pVehicle->m_pVehicleInfo)
		{
			//stay at full alpha for 1 sec after lose them from crosshair, then fade out over 2 secs
			if (cg.time - cg_targVehLastTime >= 1000)
			{
				*alpha = 1.0f - (cg.time - cg_targVehLastTime - 1000) / 2000.0f;
			}
			return target->m_pVehicle;
		}
	}
	cg_targVeh = ENTITYNUM_NONE;
	cg_targVehLastTime = 0;
	return nullptr;
}

static void CG_DrawVehicleHud(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	CG_DrawVehicleTurboRecharge(p_veh);
	CG_DrawVehicleWeaponsLinked(p_veh);

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	CG_DrawVehicleSheild(p_veh);

	CG_DrawVehicleSpeed(p_veh, "swoopvehiclehud");

	CG_DrawVehicleArmor(p_veh);

	CG_DrawVehicleAmmo(p_veh);

	// If he's hidden, he must be in a ship
	if (p_veh->m_pVehicleInfo->hideRider)
	{
		float alpha = 0.0f;

		CG_DrawVehicleDamageHUD(p_veh, CG_VehicleShieldFraction(p_veh), "vehicledamagehud", 1.0f);

		// Has he targeted an enemy?
		const Vehicle_t* target_veh = CG_CheckTargetVehicle(p_veh, &alpha);
		if (target_veh)
		{
			CG_DrawVehicleDamageHUD(target_veh, CG_VehicleShieldFraction(target_veh), "enemyvehicledamagehud", alpha);
		}
	}
}

static void CG_DrawTauntaunHud(const Vehicle_t* p_veh)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	CG_DrawVehicleTurboRecharge(p_veh);

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	CG_DrawVehicleSheild(p_veh);

	CG_DrawVehicleSpeed(p_veh, "tauntaunhud");
}

static void CG_DrawEmplacedGunHealth(const centity_t* cent)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0, health = 0;
	vec4_t color = {}, calc_color = {};
	qhandle_t background = 0;

	if (cent->gent && cent->gent->owner)
	{
		if (cent->gent->owner->flags & FL_GODMODE)
		{
			// chair is in godmode, so render the health of the player instead
			health = cent->gent->health;
		}
		else
		{
			// render the chair health
			health = cent->gent->owner->health;
		}
	}
	else
	{
		return;
	}
	//riding some kind of living creature
	const float max_health = static_cast<float>(cent->gent->max_health);
	float curr_value = health;

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"shieldbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = static_cast<float>(max_health) / MAX_VHUD_SHIELD_TICS;
	for (int i = 1; i <= MAX_VHUD_SHIELD_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "shield_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		memcpy(calc_color, color, sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

static void CG_DrawEmplacedGunHud(const centity_t* cent)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	CG_DrawEmplacedGunHealth(cent);
}

static void CG_DrawItemHealth(float curr_value, const float maxHealth)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {}, calc_color = {};
	qhandle_t background = 0;

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"shieldbackground",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = maxHealth / MAX_VHUD_SHIELD_TICS;
	for (int i = 1; i <= MAX_VHUD_SHIELD_TICS; i++)
	{
		char item_name[64] = {};
		Com_sprintf(item_name, sizeof item_name, "shield_tic%d", i);

		if (!cgi_UI_GetMenuItemInfo(
			"swoopvehiclehud",
			item_name,
			&x_pos,
			&y_pos,
			&width,
			&height,
			color,
			&background))
		{
			continue;
		}

		memcpy(calc_color, color, sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		cgi_R_SetColor(calc_color);

		CG_DrawPic(x_pos, y_pos, width, height, background);

		curr_value -= inc;
	}
}

static void CG_DrawPanelTurretHud()
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	CG_DrawItemHealth(
		g_entities[cg.snap->ps.viewEntity].health,
		static_cast<float>(g_entities[cg.snap->ps.viewEntity].max_health)
	);
}

static void CG_DrawATSTHud()
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;
	float health = 0.0f;

	if (!cg.snap
		|| !g_entities[cg.snap->ps.viewEntity].activator)
	{
		return;
	}

	// Draw frame
	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"leftframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"swoopvehiclehud",
		"rightframe",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	// we just calc the display value from the sum of health and armor
	if (g_entities[cg.snap->ps.viewEntity].activator)
		// ensure we can look back to the atst_drivable to get the max health
	{
		health = g_entities[cg.snap->ps.viewEntity].health + g_entities[cg.snap->ps.viewEntity].client->ps.stats[
			STAT_ARMOR];
	}
	else
	{
		health = g_entities[cg.snap->ps.viewEntity].health + g_entities[cg.snap->ps.viewEntity].client->ps.stats[
			STAT_ARMOR];
	}

	// SJE: activator can be NULL here (the else branch above handles it) - fall back to the view entity's own max
	CG_DrawItemHealth(health, g_entities[cg.snap->ps.viewEntity].activator
		? g_entities[cg.snap->ps.viewEntity].activator->max_health
		: g_entities[cg.snap->ps.viewEntity].max_health);

	if (cgi_UI_GetMenuItemInfo(
		"atsthud",
		"background",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);

		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"atsthud",
		"outer_frame",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	if (cgi_UI_GetMenuItemInfo(
		"atsthud",
		"left_pic",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);

		CG_DrawPic(x_pos, y_pos, width, height, background);
	}
}

//-----------------------------------------------------
static qboolean CG_DrawCustomHealthHud(const centity_t* cent)
{
	Vehicle_t* p_veh = nullptr;

	// In a Weapon?
	if (cent->currentState.eFlags & EF_LOCKED_TO_WEAPON)
	{
		CG_DrawEmplacedGunHud(cent);
		return qfalse; // drew this hud, so don't draw the player one
	}
	// In an ATST
	if (cent->currentState.eFlags & EF_IN_ATST)
	{
		CG_DrawATSTHud();
		return qfalse; // drew this hud, so don't draw the player one
	}
	// In a vehicle
	if ((p_veh = G_IsRidingVehicle(cent->gent)) != nullptr)
	{
		//riding some kind of living creature
		if (p_veh->m_pVehicleInfo->type == VH_ANIMAL)
		{
			CG_DrawTauntaunHud(p_veh);
		}
		else
		{
			CG_DrawVehicleHud(p_veh);
		}
		return qtrue; // draw this hud AND the player one
	}
	// Other?
	if (cg.snap->ps.viewEntity && g_entities[cg.snap->ps.viewEntity].dflags & DAMAGE_CUSTOM_HUD)
	{
		CG_DrawPanelTurretHud();
		return qfalse; // drew this hud, so don't draw the player one
	}

	return qtrue;
}

//--------------------------------------
static void CG_DrawBatteryCharge()
{
	if (cg.batteryChargeTime > cg.time)
	{
		vec4_t color{};

		// FIXME: drawing it here will overwrite zoom masks...find a better place
		if (cg.batteryChargeTime < cg.time + 1000)
		{
			// fading out for the last second
			color[0] = color[1] = color[2] = 1.0f;
			color[3] = (cg.batteryChargeTime - cg.time) / 1000.0f;
		}
		else
		{
			// draw full
			color[0] = color[1] = color[2] = color[3] = 1.0f;
		}

		cgi_R_SetColor(color);

		// batteries were just charged
		CG_DrawPic(605, 295, 24, 32, cgs.media.batteryChargeShader);
	}
}

#define SimpleHud_DrawString( x, y, str, color ) cgi_R_Font_DrawString( x, y, str, color, (int)0x80000000 | cgs.media.qhFontSmall, -1, 1.0f )
#else
	const itemDef_t* focus_item = Menu_FindItemByName(menu_hud, "blockpointamount");

	if (focus_item)
	{
		// Print blockpointamount amount
		trap->R_SetColor(focus_item->window.foreColor);

		CG_DrawNumField(
			focus_item->window.rect.x - 21,
			focus_item->window.rect.y + 5,
			3,
			cg.snap->ps.fd.blockPoints,
			focus_item->window.rect.w,
			focus_item->window.rect.h,
			NUM_FONT_SMALL,
			qfalse);
	}
}

// The HUD.menu file has the graphic print with a negative height, so it will print from the bottom up.
static void CG_DrawVehicleTurboRecharge(const menuDef_t* menu_hud, const centity_t* veh)
{
	const itemDef_t* item = Menu_FindItemByName((menuDef_t*)menu_hud, "turborecharge");

	if (item)
	{
		float percent = 0.0f;
		const int diff = cg.time - veh->m_pVehicle->m_iTurboTime;

		int height = item->window.rect.h;

		if (diff > veh->m_pVehicle->m_pVehicleInfo->turboRecharge)
		{
			percent = 1.0f;
			trap->R_SetColor(colorTable[CT_GREEN]);
		}
		else
		{
			percent = (float)diff / veh->m_pVehicle->m_pVehicleInfo->turboRecharge;
			if (percent < 0.0f)
			{
				percent = 0.0f;
			}
			trap->R_SetColor(colorTable[CT_RED]);
		}

		height *= percent;

		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			height,
			cgs.media.whiteShader);
	}
}

static void CG_DrawJK2NoSaberForcePower(const centity_t* cent, const int x, const int y, const menuDef_t* menu_hud)
{
	vec4_t calc_color = { 0 };

	const float inc = (float)100 / MAX_TICS;
	float value = cg.snap->ps.fd.forcePower;

	for (int i = MAX_TICS - 1; i >= 0; i--)
	{
		if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			const float percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
		}

		trap->R_SetColor(calc_color);
		CG_DrawPic(x + JK2forceTicPos[i].x,
			y + JK2forceTicPos[i].y,
			JK2forceTicPos[i].width,
			JK2forceTicPos[i].height,
			JK2forceTicPos[i].tic);

		value -= inc;
	}

	if (cent->currentState.weapon == WP_STUN_BATON)
	{
	}
	else
	{
		if (!cg.snap->ps.saberFatigueChainCount && !cg.snap->ps.BlasterAttackChainCount)
		{
			const itemDef_t* focus_item = Menu_FindItemByName(menu_hud, "forceamount");

			if (focus_item)
			{
				trap->R_SetColor(focus_item->window.foreColor);

				CG_DrawNumField(
					focus_item->window.rect.x + 4,
					focus_item->window.rect.y + 8,
					3,
					cg.snap->ps.fd.forcePower,
					focus_item->window.rect.w,
					focus_item->window.rect.h,
					NUM_FONT_SMALL,
					qfalse);
			}
		}
	}
}

static void CG_DrawJK2blockingMode(const centity_t* cent, const menuDef_t* menu_hud)
{
	itemDef_t* blockindex = NULL;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon != WP_SABER)
	{
		return;
	}

	// Can we find the menu?
	if (!menu_hud)
	{
		return;
	}

	if (com_outcast.integer == 1) //jko
	{
		if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK)
		{
			blockindex = Menu_FindItemByName(menu_hud, "jk2MBlockingMode");

			if (blockindex)
			{
				trap->R_SetColor(colorTable[CT_WHITE]);

				CG_DrawPic(
					blockindex->window.rect.x,
					blockindex->window.rect.y - 21,
					blockindex->window.rect.w + 1,
					blockindex->window.rect.h,
					blockindex->window.background
				);
			}
		}
		else if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
		{
			blockindex = Menu_FindItemByName(menu_hud, "jk2BlockingMode");

			if (blockindex)
			{
				trap->R_SetColor(colorTable[CT_WHITE]);

				CG_DrawPic(
					blockindex->window.rect.x,
					blockindex->window.rect.y - 21,
					blockindex->window.rect.w + 1,
					blockindex->window.rect.h,
					blockindex->window.background
				);
			}
		}
		else
		{
			blockindex = Menu_FindItemByName(menu_hud, "jk2NotBlocking");

			if (blockindex)
			{
				trap->R_SetColor(colorTable[CT_WHITE]);

				CG_DrawPic(
					blockindex->window.rect.x,
					blockindex->window.rect.y - 21,
					blockindex->window.rect.w + 1,
					blockindex->window.rect.h,
					blockindex->window.background
				);
			}
		}
	}
	else
	{
		if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK)
		{
			blockindex = Menu_FindItemByName(menu_hud, "jk2MBlockingMode");

			if (blockindex)
			{
				trap->R_SetColor(colorTable[CT_WHITE]);

				CG_DrawPic(
					blockindex->window.rect.x,
					blockindex->window.rect.y - 18,
					blockindex->window.rect.w + 1,
					blockindex->window.rect.h,
					blockindex->window.background
				);
			}
		}
		else if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
		{
			blockindex = Menu_FindItemByName(menu_hud, "jk2BlockingMode");

			if (blockindex)
			{
				trap->R_SetColor(colorTable[CT_WHITE]);

				CG_DrawPic(
					blockindex->window.rect.x,
					blockindex->window.rect.y - 18,
					blockindex->window.rect.w + 1,
					blockindex->window.rect.h,
					blockindex->window.background
				);
			}
		}
		else
		{
			blockindex = Menu_FindItemByName(menu_hud, "jk2NotBlocking");

			if (blockindex)
			{
				trap->R_SetColor(colorTable[CT_WHITE]);

				CG_DrawPic(
					blockindex->window.rect.x,
					blockindex->window.rect.y - 18,
					blockindex->window.rect.w + 1,
					blockindex->window.rect.h,
					blockindex->window.background
				);
			}
		}
	}
}
#endif

static void CG_DrawSimpleSaberStyle(const centity_t* cent)
{
	uint32_t calc_color = 0;
	char num[16] = { 0 }; // room for "BLASTER 20" (SS_BLASTER)
	int weap_x = 16;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

#ifdef SP_GAME
	if (cent->currentState.weapon != WP_SABER || !cent->gent)
	{
		return;
	}

	if (!cg.saberAnimLevelPending && cent->gent && cent->gent->client)
	{
		//uninitialized after a loadgame, cheat across and get it
		cg.saberAnimLevelPending = cent->gent->client->ps.saberAnimLevel;
	}

	switch (cg.saberAnimLevelPending)
	{
#else
	if (cent->currentState.weapon != WP_SABER)
	{
		return;
	}

	switch (cg.predictedPlayerState.fd.saberDrawAnimLevel)
	{
#endif
	default:
	case SS_FAST:
		Com_sprintf(num, sizeof num, "FAST");
		calc_color = CT_ICON_BLUE;
		weap_x = 0;
		break;
	case SS_MEDIUM:
		Com_sprintf(num, sizeof num, "MEDIUM");
		calc_color = CT_YELLOW;
		break;
	case SS_STRONG:
		Com_sprintf(num, sizeof num, "STRONG");
		calc_color = CT_HUD_RED;
		break;
	case SS_DESANN:
		Com_sprintf(num, sizeof num, "DESANN");
		calc_color = CT_HUD_RED;
		break;
	case SS_BLASTER: // SS_BLASTER (2026-10-14): style name + pistol clip, pink placeholder colour
#ifdef SP_GAME
		Com_sprintf(num, sizeof num, "BLASTER %d",
			SABERBLASTER_CLIP_SIZE - cg.snap->ps.ammo[SABERBLASTER_CLIP_SLOT]);
#else
		Com_sprintf(num, sizeof num, "BLASTER %d",
			SABERBLASTER_CLIP_SIZE - cg.predictedPlayerState.ammo[SABERBLASTER_CLIP_SLOT]);
#endif
		calc_color = CT_LTPINK;
		weap_x = 60; // the longer text starts further left, or it runs off the screen
		break;
	case SS_TAVION:
		Com_sprintf(num, sizeof num, "TAVION");
		calc_color = CT_ICON_BLUE;
		break;
	case SS_DUAL:
		Com_sprintf(num, sizeof num, "AKIMBO");
		calc_color = CT_HUD_ORANGE;
		break;
	case SS_STAFF:
		Com_sprintf(num, sizeof num, "STAFF");
		calc_color = CT_HUD_ORANGE;
		break;
	}

#ifdef SP_GAME
	SimpleHud_DrawString(SCREEN_WIDTH - cgs.widthRatioCoef * (weap_x + 16 + 32), SCREEN_HEIGHT - 80 + 40, num,
		colorTable[calc_color]);
#else
	CG_DrawProportionalString(SCREEN_WIDTH - (weap_x + 16 + 32), SCREEN_HEIGHT - 80 + 40, num,
		UI_SMALLFONT | UI_DROPSHADOW, colorTable[calc_color]);
#endif
}

static void CG_DrawSimpleAmmo(const centity_t* cent)
{
	uint32_t calc_color = 0;
	char num[16] = { 0 };

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	const playerState_t* ps = &cg.snap->ps;

	const int curr_value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	// No ammo
	if (curr_value < 0 || weaponData[cent->currentState.weapon].energyPerShot == 0 && weaponData[cent->currentState.
		weapon].altEnergyPerShot == 0)
	{
#ifdef SP_GAME
		SimpleHud_DrawString(SCREEN_WIDTH - cgs.widthRatioCoef * (16 + 32), SCREEN_HEIGHT - 80 + 40, "--",
			colorTable[CT_HUD_ORANGE]);
#else
		CG_DrawProportionalString(SCREEN_WIDTH - (16 + 32), SCREEN_HEIGHT - 80 + 40, "--", UI_SMALLFONT | UI_DROPSHADOW,
			colorTable[CT_HUD_ORANGE]);
#endif
		return;
	}

	//
	// ammo
	//
	if (cg.oldammo < curr_value)
	{
		cg.oldAmmoTime = cg.time + 200;
	}

	cg.oldammo = curr_value;

	// Determine the color of the numeric field

	// Firing or reloading?
	if (cg.predictedPlayerState.weaponstate == WEAPON_FIRING
		&& cg.predictedPlayerState.weaponTime > 100)
	{
		calc_color = CT_LTGREY;
	}
	else
	{
		if (curr_value > 0)
		{
			if (cg.oldAmmoTime > cg.time)
			{
				calc_color = CT_YELLOW;
			}
			else
			{
				calc_color = CT_HUD_ORANGE;
			}
		}
		else
		{
			calc_color = CT_RED;
		}
	}

	Com_sprintf(num, sizeof num, "%i", curr_value);

#ifdef SP_GAME
	SimpleHud_DrawString(SCREEN_WIDTH - cgs.widthRatioCoef * (16 + 32), SCREEN_HEIGHT - 80 + 40, num,
		colorTable[calc_color]);
}

static void CG_DrawSimpleForcePower(const centity_t* cent)
{
	char num[16] = { 0 };
	qboolean flash = qfalse;

	if (!cent->gent || !cent->gent->client->ps.forcePowersKnown)
	{
#else
	CG_DrawProportionalString(SCREEN_WIDTH - (16 + 32), SCREEN_HEIGHT - 80 + 40, num, UI_SMALLFONT | UI_DROPSHADOW,
		colorTable[calc_color]);
}

static void CG_DrawSimpleForcePower()
{
	char num[16] = { 0 };
	qboolean flash = qfalse;

	if (cg.snap->ps.clientNum != cg.clientNum)
	{
#endif
		return; // Not the local player — do NOT draw or play sounds
	}

#ifdef SP_GAME
	// Only draw block points for the real player (SP)
	if (cent->currentState.number != 0)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	const qboolean playerFatigued = ((cg.snap->ps.userInt3 & (1 << FLAG_FATIGUED)) ? qtrue : qfalse);
	const qboolean playerFlashActive = (cg.forceHUDTotalFlashTime > cg.time) ? qtrue : qfalse;

	// Make the HUD flash ONLY for the player
	if (playerFlashActive == qtrue || playerFatigued == qtrue)
	{
#else
	if (!cg.snap->ps.fd.forcePowersKnown)
	{
		return;
	}

	// Make the hud flash by setting forceHUDTotalFlashTime above cg.time
	if (cg.forceHUDTotalFlashTime > cg.time || cg_entities[cg.snap->ps.clientNum].currentState.userInt3 & 1 <<
		FLAG_FATIGUED)
	{
#endif
		flash = qtrue;

		if (cg.forceHUDNextFlashTime < cg.time)
		{
			cg.forceHUDNextFlashTime = cg.time + 400;
#ifdef SP_GAME
			//cgi_S_StartSound(nullptr, 0, CHAN_AUTO, cgs.media.noforceSound);

			cg.forceHUDActive = (cg.forceHUDActive == qtrue) ? qfalse : qtrue;
#else
			//trap->S_StartSound(NULL, 0, CHAN_LOCAL, cgs.media.noforceSound);
			if (cg.forceHUDActive)
			{
				cg.forceHUDActive = qfalse;
			}
			else
			{
				cg.forceHUDActive = qtrue;
			}
#endif
		}
	}
	else // turn HUD back on if it had just finished flashing time.
	{
		// Reset HUD flash state
		cg.forceHUDNextFlashTime = 0;
		cg.forceHUDActive = qtrue;
	}

	// Determine the color of the numeric field
	const uint32_t calc_color = flash ? CT_RED : CT_ICON_BLUE;

#ifdef SP_GAME
	Com_sprintf(num, sizeof num, "%i", cent->gent->client->ps.forcePower);

	SimpleHud_DrawString(SCREEN_WIDTH - cgs.widthRatioCoef * (16 + 32), SCREEN_HEIGHT - 80 + 40 + 14, num, colorTable[calc_color]);
}

/*
================
CG_DrawHUD
================
*/
extern void WorkshopDrawClientsideInformation();
#else
	Com_sprintf(num, sizeof num, "%i", cg.snap->ps.fd.forcePower);

	CG_DrawProportionalString(SCREEN_WIDTH - (18 + 14 + 32), SCREEN_HEIGHT - 80 + 40 + 14, num,
		UI_SMALLFONT | UI_DROPSHADOW, colorTable[calc_color]);
};

//jk2 hud
vec4_t bluehudtint = { 0.5, 0.5, 1.0, 1.0 };
vec4_t redhudtint = { 1.0, 0.5, 0.5, 1.0 };
float* hudTintColor;
#endif

/*
================
CG_DrawHUDJK2LeftFrame1
================
*/
static void CG_DrawHUDJK2LeftFrame1(const int x, const int y)
{
	// Inner gray wire frame
	cgi_R_SetColor(hudTintColor);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDInnerLeft);
}

/*
================
CG_DrawHUDJK2LeftFrame2
================
*/
static void CG_DrawHUDJK2LeftFrame2(const int x, const int y)
{
	// Inner gray wire frame
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDLeftFrame); // Metal frame
}

/*
================
CG_DrawHUDJK2RightFrame1
================
*/
static void CG_DrawHUDJK2RightFrame1(const int x, const int y)
{
	cgi_R_SetColor(hudTintColor);
	// Inner gray wire frame
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDInnerRight); //
}

/*
================
CG_DrawHUDJK2RightFrame2
================
*/
static void CG_DrawHUDJK2RightFrame2(const int x, const int y)
{
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.JK2HUDRightFrame); // Metal frame
}

/*
===============
CG_DrawSaberBlasterClip

SS_BLASTER (Jace 2026-10-29): the blaster style's pistol clip as Jedi Survivor's blaster stance meter - a capsule on the
left of the screen, above the left HUD, ten cells (two shots each: lit, half lit for the last shot of a cell, dark when
spent; the shots left count down from the top) and the bryar icon below them. The frame pulses red with the clip empty
(reload). Only while the style is in use. Art: gfx/hud/saberblaster_frame / _cell (Claude_Edits pk3); without it,
plain boxes.
===============
*/
/*
================
CG_DrawHUD
================
*/
/*
===============
CG_DrawSaberBlasterClip

SS_BLASTER (Jace 2026-10-29): the blaster style's pistol clip as Jedi Survivor's blaster stance meter - a capsule on the
left of the screen, above the left HUD, ten cells (two shots each: lit, half lit for the last shot of a cell, dark when
spent; the shots left count down from the top) and the bryar icon below them. The frame pulses red with the clip empty
(reload). Only while the style is in use. Art: gfx/hud/saberblaster_frame / _cell (Claude_Edits pk3); without it,
plain boxes.
===============
*/
#define SABERBLASTER_HUD_CELLS	(SABERBLASTER_CLIP_SIZE / 2)
#ifdef SP_GAME
extern qboolean WP_SaberBlasterChargeState(gentity_t* ent, vec3_t muzzle, float* frac, int* cost); // game/wp_saber.cpp
#endif
static void CG_DrawSaberBlasterClip(const centity_t* cent)
{
#ifdef SP_GAME
	if (!cent || !cent->gent || !cent->gent->client || cent->currentState.weapon != WP_SABER
		|| cent->gent->client->ps.saberAnimLevel != SS_BLASTER
		|| !cent->gent->client->ps.SaberActive()) // saber off = pistol holstered, no meter (Jace 2026-10-29)
	{
		return;
	}
	int left = SABERBLASTER_CLIP_SIZE - cent->gent->client->ps.ammo[SABERBLASTER_CLIP_SLOT];
#else
	if (!cent || cent->currentState.weapon != WP_SABER || cg.predictedPlayerState.fd.saberDrawAnimLevel != SS_BLASTER
		|| cg.predictedPlayerState.saberHolstered == 2) // saber off = pistol holstered, no meter (Jace 2026-10-29)
	{
		return;
	}
	int left = SABERBLASTER_CLIP_SIZE - cg.predictedPlayerState.ammo[SABERBLASTER_CLIP_SLOT];
#endif
	if (left < 0)
	{
		left = 0;
	}
	else if (left > SABERBLASTER_CLIP_SIZE)
	{
		left = SABERBLASTER_CLIP_SIZE;
	}
	const qhandle_t frame = cgi_R_RegisterShaderNoMip("gfx/hud/saberblaster_frame");
	const qhandle_t cell = cgi_R_RegisterShaderNoMip("gfx/hud/saberblaster_cell");
#ifdef SP_GAME
	CG_RegisterWeapon(WP_BRYAR_PISTOL);
	const qhandle_t icon = cg_weapons[WP_BRYAR_PISTOL].weaponIcon;
	const float hr = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;
#else
	const qhandle_t icon = cgs.media.weaponIcons[WP_BRYAR_PISTOL];
	const float hr = cgs.glconfig.vidWidth > 0 && cgs.glconfig.vidHeight > 0 ? (float)cgs.glconfig.vidHeight * 640.0f / ((float)cgs.glconfig.vidWidth * 480.0f) : 1.0f;
#endif
	const float x = 8.0f * hr, w = 20.0f * hr, y = 254.0f, h = 136.0f;
	const float cellsTop = y + 8.0f, cellsBottom = y + h - 30.0f;
	const float cellH = (cellsBottom - cellsTop) / (float)(SABERBLASTER_HUD_CELLS);
	vec4_t frameColor = { 1.0f, 1.0f, 1.0f, 0.9f };
	static vec4_t frameBack = { 0.05f, 0.07f, 0.1f, 0.65f };
	static vec4_t lit = { 0.25f, 0.65f, 1.0f, 1.0f };
	static vec4_t half = { 0.25f, 0.65f, 1.0f, 0.45f };
	static vec4_t spent = { 0.35f, 0.35f, 0.38f, 0.55f };
	vec4_t chargeColor = { 1.0f, 0.55f, 0.15f, 1.0f };
	// the charged shot (2026-10-31): while it charges, the shots it will cost (1 + its level) glow orange at the top
#ifdef SP_GAME
	int keep = left, cost = 0;
	float charge = 0.0f;

	if (WP_SaberBlasterChargeState(cent->gent, nullptr, &charge, &cost))
	{
		keep = left - cost;
		chargeColor[3] = charge >= 1.0f ? 1.0f : 0.6f + 0.4f * sinf(static_cast<float>(cg.time) * 0.02f);
#else
	int keep = left;
	const int hold = cg.predictedPlayerState.weaponChargeTime;

	if (hold > 0 && cg.predictedPlayerState.saberLockTime < cg.time)
	{
		const int level = BG_SaberBlasterChargeLevel(cg.time - hold, cg.predictedPlayerState.ammo[SABERBLASTER_CLIP_SLOT]);
		if (level > 0)
		{
			keep = left - (1 + level);
			chargeColor[3] = 0.6f + 0.4f * sinf((float)(cg.time) * 0.02f);
			if (level >= SABERBLASTER_CHARGE_LEVELS)
			{
				chargeColor[3] = 1.0f; // full
			}
		}
#endif
	}

	if (left <= 0)
	{
		// empty: reload (the frame pulses red)
		const float pulse = 0.5f + 0.5f * sinf((float)(cg.time) * 0.008f);
		frameColor[1] = frameColor[2] = 0.3f + 0.3f * pulse;
		frameColor[3] = 0.95f;
	}
	if (frame)
	{
		cgi_R_SetColor(frameColor);
		CG_DrawPic(x, y, w, h, frame);
	}
	else
	{
		CG_FillRect(x, y, w, h, frameBack);
	}
	for (int i = 0; i < SABERBLASTER_HUD_CELLS; i++)
	{
		// cell 0 at the bottom: the shots left are the lit cells from the bottom up
		const int shots = left - 2 * i;
		const float* color = shots >= 2 ? lit : shots == 1 ? half : spent;
		if (shots >= 1 && 2 * i + 2 > keep)
		{
			color = chargeColor; // a shot of this cell goes into the charged shot
		}
		const float cy = cellsBottom - (float)(i + 1) * cellH + 1.0f;
		if (cell)
		{
			cgi_R_SetColor(color);
			CG_DrawPic(x + 4.0f * hr, cy, w - 8.0f * hr, cellH - 2.0f, cell);
		}
		else
		{
			CG_FillRect(x + 4.0f * hr, cy, w - 8.0f * hr, cellH - 2.0f, color);
		}
	}
	cgi_R_SetColor(NULL);
	if (icon)
	{
		CG_DrawPic(x + (w - 14.0f * hr) * 0.5f, y + h - 24.0f, 14.0f * hr, 14.0f, icon);
	}
}

// Personal shields (2026-11-16, JKG; DH: like the SS_BLASTER meter, on the right): the worn shield's charge
static void CG_DrawPersonalShield(void)
{
#ifdef SP_GAME
	const gentity_t* player = &g_entities[0];
	int type = 0, charge = 0;

	if (!player->client || player->health <= 0 || player->shieldType <= 0 || player->shieldType >= bgNumPersonalShields)
	{
		return;
	}
	type = player->shieldType;
	charge = player->shieldCharge;
#else
	const int stat = cg.snap ? cg.snap->ps.stats[STAT_SHIELD] : 0;
	const int type = stat >> 10 & 31, charge = stat & 1023;

	if (!stat || type <= 0 || type >= bgNumPersonalShields || cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}
#endif
	{
		// the same capsule as the SS_BLASTER clip meter (CG_DrawSaberBlasterClip), mirrored to the right of the screen:
		// ten cells for the shield's charge (lit, half lit for a part cell, dark when spent; from the bottom up), the
		// shield icon below; the frame pulses red while the shield is down, the top lit cell pulses while it recharges
		const personalShield_t* sh = &bgPersonalShields[type];
		const qhandle_t frame = cgi_R_RegisterShaderNoMip("gfx/hud/saberblaster_frame");
		const qhandle_t cell = cgi_R_RegisterShaderNoMip("gfx/hud/saberblaster_cell");
		const qhandle_t icon = cgi_R_RegisterShaderNoMip("gfx/hud/claude_shield_icon");
#ifdef SP_GAME
		const float hr = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;
#else
		const float hr = cgs.glconfig.vidWidth > 0 && cgs.glconfig.vidHeight > 0 ? (float)cgs.glconfig.vidHeight * 640.0f / ((float)cgs.glconfig.vidWidth * 480.0f) : 1.0f;
#endif
		const float w = 20.0f * hr, x = 640.0f - 8.0f * hr - w, y = 254.0f, h = 136.0f;
		const float cellsTop = y + 8.0f, cellsBottom = y + h - 30.0f;
		const int cells = 10;
		const float cellH = (cellsBottom - cellsTop) / (float)cells;
		const float fill = sh->capacity > 0 ? (float)charge * (float)cells / (float)sh->capacity : 0.0f;
		const int recharging = charge > 0 && charge < sh->capacity;
		vec4_t frameColor = { 1.0f, 1.0f, 1.0f, 0.9f };
		static vec4_t frameBack = { 0.05f, 0.07f, 0.1f, 0.65f };
		static vec4_t lit = { 0.25f, 0.65f, 1.0f, 1.0f };
		static vec4_t half = { 0.25f, 0.65f, 1.0f, 0.45f };
		static vec4_t spent = { 0.35f, 0.35f, 0.38f, 0.55f };
		vec4_t top = { 0.25f, 0.65f, 1.0f, 1.0f };
		int i = 0;

		if (charge <= 0)
		{
			const float pulse = 0.5f + 0.5f * sinf((float)cg.time * 0.008f);
			frameColor[1] = frameColor[2] = 0.3f + 0.3f * pulse;
			frameColor[3] = 0.95f;
		}
		top[3] = 0.55f + 0.45f * sinf((float)cg.time * 0.012f);
		if (frame)
		{
			cgi_R_SetColor(frameColor);
			CG_DrawPic(x, y, w, h, frame);
		}
		else
		{
			CG_FillRect(x, y, w, h, frameBack);
		}
		for (i = 0; i < cells; i++)
		{
			const float* color = fill >= (float)(i + 1) ? lit : fill > (float)i ? half : spent;
			const float cy = cellsBottom - (float)(i + 1) * cellH + 1.0f;

			if (recharging && fill > (float)i && fill <= (float)(i + 1))
			{
				color = top; // the cell that is filling up
			}
			if (cell)
			{
				cgi_R_SetColor(color);
				CG_DrawPic(x + 4.0f * hr, cy, w - 8.0f * hr, cellH - 2.0f, cell);
			}
			else
			{
				CG_FillRect(x + 4.0f * hr, cy, w - 8.0f * hr, cellH - 2.0f, color);
			}
		}
		cgi_R_SetColor(NULL);
		if (icon)
		{
			CG_DrawPic(x + (w - 14.0f * hr) * 0.5f, y + h - 24.0f, 14.0f * hr, 14.0f, icon);
		}
	}
}

#ifdef SP_GAME
extern cvar_t* g_grenadeCook;
// Grenade cooking (2026-11-16, DH; after JKG's "Detonation time" bar): while the player cooks a grenade, a bar under
// the crosshair shows the fuse left: orange, red and pulsing for the last stretch (the warning beep), gone when thrown
static void CG_DrawGrenadeCook(void)
{
	const gentity_t* player = &g_entities[0];
	const int fuse = TD_TIME + 800; // + GRENADE_WARN_TIME (wp_thermal.cpp)
	const int warn = 800;
	int cook = 0;

	if (!g_grenadeCook || !g_grenadeCook->integer || !player->client || player->health <= 0)
	{
		return;
	}
	const playerState_t* ps = &player->client->ps;
	if (ps->weapon != WP_THERMAL || (ps->weaponstate != WEAPON_CHARGING && ps->weaponstate != WEAPON_CHARGING_ALT)
		|| ps->weaponChargeTime <= 0)
	{
		return;
	}
	cook = level.time - ps->weaponChargeTime - TD_VELOCITY; // past a full wind-up the fuse burns (G_GrenadeCookTime)
#else
extern qboolean in_camera;
// Grenade cooking (2026-11-16, DH; after JKG's "Detonation time" bar): while the player cooks a grenade, a bar under
// the crosshair shows the fuse left: orange, red and pulsing for the last stretch (the warning beep), gone when thrown
static void CG_DrawGrenadeCook(void)
{
	const playerState_t* ps = &cg.predictedPlayerState;
	const char* cook_on = Info_ValueForKey(CG_ConfigString(CS_SERVERINFO), "g_grenadeCook");
	const int fuse = 2000 + 500; // TD_TIME + GRENADE_WARN_TIME (g_weapon.c)
	const int warn = 500;
	int cook = 0;

	if (cook_on[0] && !atoi(cook_on))
	{
		return;
	}
	if (ps->weapon != WP_THERMAL || (ps->weaponstate != WEAPON_CHARGING && ps->weaponstate != WEAPON_CHARGING_ALT)
		|| ps->weaponChargeTime <= 0 || ps->stats[STAT_HEALTH] <= 0)
	{
		return;
	}
	cook = cg.time - ps->weaponChargeTime - 900; // past a full wind-up (GRENADE_VELOCITY) the fuse burns
#endif
	if (cook <= 0)
	{
		return;
	}
	{
		const float left = (float)(fuse - cook) / (float)fuse;
		const float w = 110.0f, h = 7.0f, x = 320.0f - w * 0.5f, y = 268.0f;
		vec4_t back = { 0.05f, 0.07f, 0.1f, 0.7f };
		vec4_t edge = { 1.0f, 1.0f, 1.0f, 0.8f };
		vec4_t fill = { 1.0f, 0.6f, 0.15f, 0.95f };

		if (fuse - cook <= warn)
		{
			const float pulse = 0.5f + 0.5f * sinf((float)cg.time * 0.03f);
			fill[0] = 1.0f;
			fill[1] = 0.15f + 0.2f * pulse;
			fill[2] = 0.1f;
			edge[1] = edge[2] = 0.3f + 0.4f * pulse;
		}
		CG_FillRect(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, edge);
		CG_FillRect(x, y, w, h, back);
		if (left > 0.0f)
		{
			CG_FillRect(x + 1.0f, y + 1.0f, (w - 2.0f) * (left > 1.0f ? 1.0f : left), h - 2.0f, fill);
		}
		cgi_R_SetColor(NULL);
	}
}

#ifdef SP_GAME
static void CG_DrawHUD(const centity_t* cent)
{
	int section_x_pos = 0, section_y_pos = 0, section_width = 0, section_height = 0;
	const float hud_ratio = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;

	WorkshopDrawClientsideInformation();
	const Vehicle_t* p_veh = nullptr;

	if (cent->gent->health < 1)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return;
	}

	// Are we in zoom mode or the HUD is turned off?
	if (cg.zoomMode != 0 || !cg_drawHUD.integer)
	{
		return;
	}

	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		return;
	}

	if ((p_veh = G_IsRidingVehicle(cg_entities[0].gent)) != nullptr)
	{
		return;
	}

	if (cg_hudFiles.integer)
	{
		constexpr int i = 0;
		constexpr int y1 = SCREEN_HEIGHT - 80;

		SimpleHud_DrawString(i + cgs.widthRatioCoef * 16, y1 + 40, va("%i", cg.snap->ps.stats[STAT_HEALTH]),
			colorTable[CT_HUD_RED]);

		SimpleHud_DrawString(i + cgs.widthRatioCoef * (18 + 14), y1 + 40 + 14, va("%i", cg.snap->ps.stats[STAT_ARMOR]),
			colorTable[CT_HUD_GREEN]);

		CG_DrawSimpleForcePower(cent);

		if (cent->currentState.weapon == WP_SABER)
		{
			CG_DrawSimpleSaberStyle(cent);

			if (cg.snap->ps.blockPoints < BLOCK_POINTS_MAX)
			{
				//draw it as long as it isn't full
				CG_DrawoldblockPoints(cent);
			}
		}
		else
		{
			CG_DrawSimpleAmmo(cent);
		}

		// SS_BLASTER: the pistol clip meter, last so the HUD art never covers it
		CG_DrawSaberBlasterClip(cent);
		return;
	}

	if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
	{
		if (cg.snap->ps.forcePowersActive & 1 << FP_GRIP
			|| cg.snap->ps.forcePowersActive & 1 << FP_DRAIN
			|| cg.snap->ps.forcePowersActive & 1 << FP_LIGHTNING
			|| cg.snap->ps.forcePowersActive & 1 << FP_RAGE)
		{
			hudTintColor = redhudtint;
		}
		else if (cg.snap->ps.forcePowersActive & 1 << FP_ABSORB
			|| cg.snap->ps.forcePowersActive & 1 << FP_HEAL
			|| cg.snap->ps.forcePowersActive & 1 << FP_PROTECT
			|| cg.snap->ps.forcePowersActive & 1 << FP_TELEPATHY
			|| cg.snap->ps.forcePowersActive & 1 << FP_PROJECTION)
		{
			hudTintColor = bluehudtint;
		}
		else
		{
			hudTintColor = colorTable[CT_WHITE];
		}
	}

	// Draw the lower left section of the HUD
	if (cgi_UI_GetMenuInfo("lefthud", &section_x_pos, &section_y_pos, &section_width, &section_height) && !
		G_IsRidingVehicle(cent->gent))
	{
		// Draw all the HUD elements
		cgi_UI_Menu_Paint(cgi_UI_GetMenuByName("lefthud"), qtrue);

		// Draw armor & health values
		if (cg_drawStatus.integer == 2)
		{
			CG_DrawSmallStringColor(section_x_pos + 5, section_y_pos - 60,
				va("Armor:%d", cg.snap->ps.stats[STAT_ARMOR]),
				colorTable[CT_HUD_GREEN]);
			CG_DrawSmallStringColor(section_x_pos + 5, section_y_pos - 40,
				va("Health:%d", cg.snap->ps.stats[STAT_HEALTH]),
				colorTable[CT_HUD_GREEN]);
		}

		// Print frame

		if (cg_com_outcast.integer == 0) //jka
		{
			// Print scanline
			constexpr int y = 400;
			constexpr int x = 0.1;

			CG_DrawHUDJK2LeftFrame2(x, y);

			// Print scanline
			cgi_R_SetColor(otherHUDBits[OHB_SCANLINE_LEFT].color);

			CG_DrawPic(
				otherHUDBits[OHB_SCANLINE_LEFT].xPos - 3.3 * hud_ratio,
				otherHUDBits[OHB_SCANLINE_LEFT].yPos + 3.5,
				otherHUDBits[OHB_SCANLINE_LEFT].width * hud_ratio,
				otherHUDBits[OHB_SCANLINE_LEFT].height,
				otherHUDBits[OHB_SCANLINE_LEFT].background
			);
			cgi_R_SetColor(otherHUDBits[OHB_FRAME_LEFT].color);
			CG_DrawPic(
				otherHUDBits[OHB_FRAME_LEFT].xPos - 3.3 * hud_ratio,
				otherHUDBits[OHB_FRAME_LEFT].yPos + 3.5,
				otherHUDBits[OHB_FRAME_LEFT].width * hud_ratio,
				otherHUDBits[OHB_FRAME_LEFT].height,
				otherHUDBits[OHB_FRAME_LEFT].background
			);

			CG_Draw_JKA_Armor(hud_ratio);

			CG_DrawCusHealth(hud_ratio);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawCusblockPoints(26, 415, hud_ratio);
			}
		}
		else if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
		{
			CG_DrawHUDJK2LeftFrame1(0.1, 400);
			CG_DrawHUDJK2LeftFrame2(0.1, 400);

			CG_DrawJK2Armor(cent, 0.1, 400);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawJK2HealthSJE(21.1, 421);
			}
			else
			{
				CG_DrawJK2Health(0.1, 400);
			}

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawJK2blockPoints(23.7, 424);
			}
		}
		else //custom
		{
			// Print scanline
			CG_DrawHUDJK2LeftFrame2(0.1, 400);

			// Print scanline
			cgi_R_SetColor(otherHUDBits[OHB_SCANLINE_LEFT].color);

			CG_DrawPic(
				otherHUDBits[OHB_SCANLINE_LEFT].xPos - 3.3 * hud_ratio,
				otherHUDBits[OHB_SCANLINE_LEFT].yPos + 3.5,
				otherHUDBits[OHB_SCANLINE_LEFT].width * hud_ratio,
				otherHUDBits[OHB_SCANLINE_LEFT].height,
				otherHUDBits[OHB_SCANLINE_LEFT].background
			);
			cgi_R_SetColor(otherHUDBits[OHB_FRAME_LEFT].color);
			CG_DrawPic(
				otherHUDBits[OHB_FRAME_LEFT].xPos - 3.3 * hud_ratio,
				otherHUDBits[OHB_FRAME_LEFT].yPos + 3.5,
				otherHUDBits[OHB_FRAME_LEFT].width * hud_ratio,
				otherHUDBits[OHB_FRAME_LEFT].height,
				otherHUDBits[OHB_FRAME_LEFT].background
			);

			CG_DrawCusJK2Armor(cent, 0.1, 400);

			CG_DrawCusHealth(hud_ratio);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawCusblockPoints(26, 415, hud_ratio);
			}
		}
	}

	// Draw the lower right section of the HUD
	if (cgi_UI_GetMenuInfo("righthud", &section_x_pos, &section_y_pos, &section_width, &section_height)
		&& !G_IsRidingVehicle(cent->gent))
	{
		// Draw all the HUD elements
		cgi_UI_Menu_Paint(cgi_UI_GetMenuByName("righthud"), qtrue);

		// Draw armor & health values
		if (cg_drawStatus.integer == 2)
		{
			if (cent->currentState.weapon != WP_SABER &&
				cent->currentState.weapon != WP_STUN_BATON &&
				cent->currentState.weapon != WP_MELEE &&
				cent->gent)
			{
				const int value = cg.snap->ps.ammo[weaponData[cent->currentState.weapon].ammoIndex];
				CG_DrawSmallStringColor(section_x_pos, section_y_pos - 60, va("Ammo:%d", value),
					colorTable[CT_HUD_GREEN]);
			}
			if (cent->gent && cent->gent->client) // SJE: gent is tested just above, so it can be NULL
			{
				CG_DrawSmallStringColor(section_x_pos, section_y_pos - 40,
					va("Force:%d", cent->gent->client->ps.forcePower),
					colorTable[CT_HUD_GREEN]);
			}
		}

		// Print frame

		if (cg_com_outcast.integer == 0) //jka
		{
			CG_DrawHUDJK2RightFrame2(560, 400);

			// Print scanline
			cgi_R_SetColor(otherHUDBits[OHB_SCANLINE_RIGHT].color);

			CG_DrawPic(
				static_cast<double>(SCREEN_WIDTH) - (static_cast<double>(SCREEN_WIDTH) - otherHUDBits[OHB_SCANLINE_RIGHT].xPos) + 4.5 * hud_ratio,
				otherHUDBits[OHB_SCANLINE_RIGHT].yPos + 6,
				otherHUDBits[OHB_SCANLINE_RIGHT].width * hud_ratio,
				otherHUDBits[OHB_SCANLINE_RIGHT].height,
				otherHUDBits[OHB_SCANLINE_RIGHT].background
			);

			cgi_R_SetColor(otherHUDBits[OHB_FRAME_RIGHT].color);
			CG_DrawPic(
				static_cast<double>(SCREEN_WIDTH) - (static_cast<double>(SCREEN_WIDTH) - otherHUDBits[OHB_FRAME_RIGHT].xPos) + 4.5 * hud_ratio,
				otherHUDBits[OHB_FRAME_RIGHT].yPos + 6,
				otherHUDBits[OHB_FRAME_RIGHT].width * hud_ratio,
				otherHUDBits[OHB_FRAME_RIGHT].height,
				otherHUDBits[OHB_FRAME_RIGHT].background
			);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawCusSaberStyle(cent, hud_ratio);

				CG_DrawJK2blockingMode(cent);
				CG_DrawJK2SaberFatigue(cent, 560, 400);
			}
			else if (cent->currentState.weapon == WP_SABER && !cent->gent->client->ps.SaberActive())
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusAmmo(cent, hud_ratio);
			}
			else if (cent->currentState.weapon == WP_MELEE)
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			else
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusAmmo(cent, hud_ratio);
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			CG_Draw_JKA_ForcePower(cent, hud_ratio);
		}
		else if (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) //jko
		{
			CG_DrawHUDJK2RightFrame1(560, 400);
			CG_DrawHUDJK2RightFrame2(560, 400);

			CG_DrawJK2ForcePower(cent, 560, 400);

			if (cent->currentState.weapon == WP_STUN_BATON)
			{
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			else
			{
				CG_DrawJK2Ammo(cent, 560, 400);

				if (cent->currentState.weapon == WP_SABER)
				{
					CG_DrawJK2blockingMode(cent);
					CG_DrawJK2SaberFatigue(cent, 560, 400);
				}
				else
				{
					CG_DrawJK2GunFatigue(cent, 560, 400);
				}
			}
		}
		else //custom
		{
			CG_DrawHUDJK2RightFrame2(560, 400);

			// Print scanline
			cgi_R_SetColor(otherHUDBits[OHB_SCANLINE_RIGHT].color);

			CG_DrawPic(
				static_cast<double>(SCREEN_WIDTH) - (static_cast<double>(SCREEN_WIDTH) - otherHUDBits[OHB_SCANLINE_RIGHT].xPos) + 4.5 * hud_ratio,
				otherHUDBits[OHB_SCANLINE_RIGHT].yPos + 6,
				otherHUDBits[OHB_SCANLINE_RIGHT].width * hud_ratio,
				otherHUDBits[OHB_SCANLINE_RIGHT].height,
				otherHUDBits[OHB_SCANLINE_RIGHT].background
			);

			cgi_R_SetColor(otherHUDBits[OHB_FRAME_RIGHT].color);
			CG_DrawPic(
				static_cast<double>(SCREEN_WIDTH) - (static_cast<double>(SCREEN_WIDTH) - otherHUDBits[OHB_FRAME_RIGHT].xPos) + 4.5 * hud_ratio,
				otherHUDBits[OHB_FRAME_RIGHT].yPos + 6,
				otherHUDBits[OHB_FRAME_RIGHT].width * hud_ratio,
				otherHUDBits[OHB_FRAME_RIGHT].height,
				otherHUDBits[OHB_FRAME_RIGHT].background
			);

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawCusSaberStyle(cent, hud_ratio);

				CG_DrawJK2blockingMode(cent);
				CG_DrawJK2SaberFatigue(cent, 560, 400);
			}
			else if (cent->currentState.weapon == WP_SABER && !cent->gent->client->ps.SaberActive())
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusAmmo(cent, hud_ratio);
			}
			else if (cent->currentState.weapon == WP_MELEE)
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			else
			{
				CG_DrawCusgunfatigue(cent, hud_ratio);
				CG_DrawCusAmmo(cent, hud_ratio);
				CG_DrawCusweapontype(cent, hud_ratio);
			}
			CG_DrawJK2ForcePower(cent, 560, 400);
		}

		if (cg.snap->ps.cloakFuel < 100)
		{
			//draw it as long as it isn't full
			CG_DrawCloakFuel();
		}
		if (cg.snap->ps.BarrierFuel < 100)
		{
			//draw it as long as it isn't full
			CG_DrawBarrierFuel();
		}

		if (cg.snap->ps.jetpackFuel < 100)
		{
			//draw it as long as it isn't full
			CG_DrawJetpackFuel();
		}

		if (cg.snap->ps.sprintFuel < 100)
		{
			//draw it as long as it isn't full
			CG_DrawSprintFuel();
		}
	}

	// SS_BLASTER: the pistol clip meter, drawn after every HUD style's art so none of them covers it
	CG_DrawSaberBlasterClip(cent);
}

/*
================
CG_ClearDataPadCvars
================
*/
static void CG_ClearDataPadCvars()
{
	cgi_Cvar_Set("cg_updatedDataPadForcePower1", "0");
	cgi_Cvar_Update(&cg_updatedDataPadForcePower1);
	cgi_Cvar_Set("cg_updatedDataPadForcePower2", "0");
	cgi_Cvar_Update(&cg_updatedDataPadForcePower2);
	cgi_Cvar_Set("cg_updatedDataPadForcePower3", "0");
	cgi_Cvar_Update(&cg_updatedDataPadForcePower3);

	cgi_Cvar_Set("cg_updatedDataPadObjective", "0");
	cgi_Cvar_Update(&cg_updatedDataPadObjective);
}

/*
================
CG_DrawHUDRightFrame1
================
*/
static void CG_DrawHUDRightFrame1(const int x, const int y)
{
	cgi_R_SetColor(colorTable[CT_WHITE]);
	// Inner gray wire frame
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDInnerRight); //
}

/*
================
CG_DrawHUDRightFrame2
================
*/
static void CG_DrawHUDRightFrame2(const int x, const int y)
{
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDRightFrame); // Metal frame
}

/*
================
CG_DrawHUDLeftFrame1
================
*/
static void CG_DrawHUDLeftFrame1(const int x, const int y)
{
	// Inner gray wire frame
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDInnerLeft);
}

/*
================
CG_DrawHUDLeftFrame2
================
*/
static void CG_DrawHUDLeftFrame2(const int x, const int y)
{
	// Inner gray wire frame
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDLeftFrame); // Metal frame
}

/*
================
CG_DrawDatapadHealth
================
*/
static void CG_DrawDatapadHealth(const int x, const int y)
{
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	memcpy(calc_color, colorTable[CT_HUD_RED], sizeof(vec4_t));
	const float health_percent = static_cast<float>(ps->stats[STAT_HEALTH]) / ps->stats[STAT_MAX_HEALTH];
	calc_color[0] *= health_percent;
	calc_color[1] *= health_percent;
	calc_color[2] *= health_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDHealth);

	// Draw the ticks
	if (cg.HUDHealthFlag)
	{
		cgi_R_SetColor(colorTable[CT_HUD_RED]);
		CG_DrawPic(x, y, 80, 80, cgs.media.HUDHealthTic);
	}

	cgi_R_SetColor(colorTable[CT_HUD_RED]);
	CG_DrawNumField(x + 16, y + 40, 3, ps->stats[STAT_HEALTH], 6, 12,
		NUM_FONT_SMALL, qtrue);
}

static void CG_DrawDataPadArmor(const int x, const int y)
{
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	//	Outer Armor circular
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));

	const float hold = ps->stats[STAT_ARMOR] - ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2);
	float armor_percent = static_cast<float>(hold) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	if (armor_percent < 0)
	{
		armor_percent = 0;
	}
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDArmor1);

	// Inner Armor circular
	if (armor_percent > 0)
	{
		armor_percent = 1;
	}
	else
	{
		armor_percent = static_cast<float>(ps->stats[STAT_ARMOR]) / (ps->stats[STAT_MAX_HEALTH] / static_cast<float>(2));
	}
	memcpy(calc_color, colorTable[CT_HUD_GREEN], sizeof(vec4_t));
	calc_color[0] *= armor_percent;
	calc_color[1] *= armor_percent;
	calc_color[2] *= armor_percent;
	cgi_R_SetColor(calc_color);
	CG_DrawPic(x, y, 80, 80, cgs.media.HUDArmor2);

	cgi_R_SetColor(colorTable[CT_HUD_GREEN]);
	CG_DrawNumField(x + 16 + 14, y + 40 + 14, 3, ps->stats[STAT_ARMOR], 6, 12,
		NUM_FONT_SMALL, qfalse);
}

/*
================
CG_DrawForcePower
================
*/
static void CG_DrawDatapadForcePower(const centity_t* cent, const int x, const int y)
{
	vec4_t calc_color = {};
	float extra = 0, percent = 0.0f;

	if (!cent->gent->client->ps.forcePowersKnown)
	{
		return;
	}
	const float inc = static_cast<float>(cent->gent->client->ps.forcePowerMax) / MAX_DATAPADTICS;
	float value = cent->gent->client->ps.forcePower;

	if (value > cent->gent->client->ps.forcePowerMax)
	{
		//supercharged with force
		extra = value - cent->gent->client->ps.forcePowerMax;
		value = cent->gent->client->ps.forcePowerMax;
	}

	for (int i = MAX_DATAPADTICS - 1; i >= 0; i--)
	{
		if (extra)
		{
			//supercharged
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			percent = 0.75f + sin(cg.time * 0.005f) * (extra / cent->gent->client->ps.forcePowerMax * 0.25f);
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
			percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_LTGREY], sizeof(vec4_t));
		}

		cgi_R_SetColor(calc_color);
		CG_DrawPic(x + forceTicPos[i].x,
			y + forceTicPos[i].y,
			forceTicPos[i].width,
			forceTicPos[i].height,
			forceTicPos[i].tic);

		value -= inc;
	}
}

/*
================
CG_DrawAmmo
================
*/
static void CG_DrawDataPadAmmo(const centity_t* cent, const int x, const int y)
{
	int num_color_i = 0;
	vec4_t calc_color = {};

	const playerState_t* ps = &cg.snap->ps;

	if (!cent->currentState.weapon) // We don't have a weapon right now
	{
		return;
	}

	if (cent->currentState.weapon == WP_STUN_BATON || cent->currentState.weapon == WP_MELEE)
	{
		return;
	}

	if (cent->currentState.weapon == WP_SABER && cent->gent)
	{
		CG_SaberWearSetColor(colorTable[CT_WHITE]);

		if (!cg.saberAnimLevelPending && cent->gent->client)
		{
			//uninitialized after a loadgame, cheat across and get it
			cg.saberAnimLevelPending = cent->gent->client->ps.saberAnimLevel;
		}
		// don't need to draw ammo, but we will draw the current saber style in this window
		switch (cg.saberAnimLevelPending)
		{
		case SS_FAST:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleFast);
			break;
		case SS_MEDIUM:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleMed);
			break;
		case SS_STRONG:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleStrong);
			break;
		case SS_DESANN:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleDesann);
			break;
		case SS_BLASTER: // SS_BLASTER (2026-10-14): the Desann icon tinted pink (placeholder)
			CG_SaberWearSetColor(colorTable[CT_LTPINK]);
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleDesann);
			break;
		case SS_TAVION:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleTavion);
			break;
		case SS_DUAL:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleDuels);
			break;
		case SS_STAFF:
			CG_DrawPic(x, y, 80, 40, cgs.media.HUDSaberStyleStaff);
			break;
		default:;
		}
		return;
	}
	float value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	if (value < 0) // No ammo
	{
		return;
	}

	//
	// ammo
	//
	if (cg.oldammo < value)
	{
		cg.oldAmmoTime = cg.time + 200;
	}

	cg.oldammo = value;

	// Firing or reloading?
	if (cg.predictedPlayerState.weaponstate == WEAPON_FIRING
		&& cg.predictedPlayerState.weaponTime > 100)
	{
		num_color_i = CT_LTGREY;
	}
	else
	{
		if (value > 0)
		{
			if (cg.oldAmmoTime > cg.time)
			{
				num_color_i = CT_YELLOW;
			}
			else
			{
				num_color_i = CT_HUD_ORANGE;
			}
		}
		else
		{
			num_color_i = CT_RED;
		}
	}

	cgi_R_SetColor(colorTable[num_color_i]);
	CG_DrawNumField(x + 29, y + 26, 3, value, 6, 12, NUM_FONT_SMALL, qfalse);

	const float inc = static_cast<float>(ammoData[weaponData[cent->currentState.weapon].ammoIndex].max) /
		MAX_DATAPADTICS;
	value = ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];

	for (int i = MAX_DATAPADTICS - 1; i >= 0; i--)
	{
		if (value <= 0) // partial tic
		{
			memcpy(calc_color, colorTable[CT_BLACK], sizeof(vec4_t));
		}
		else if (value < inc) // partial tic
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
			const float percent = value / inc;
			calc_color[0] *= percent;
			calc_color[1] *= percent;
			calc_color[2] *= percent;
		}
		else
		{
			memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
		}

		cgi_R_SetColor(calc_color);
		CG_DrawPic(x + ammoTicPos[i].x,
			y + ammoTicPos[i].y,
			ammoTicPos[i].width,
			ammoTicPos[i].height,
			ammoTicPos[i].tic);

		value -= inc;
	}
}

/*
================
CG_DrawDataPadHUD
================
*/
void CG_DrawDataPadHUD(const centity_t* cent)
{
	int x = 34;
	constexpr int y = 286;

	CG_DrawHUDLeftFrame1(x, y);
	CG_DrawHUDLeftFrame2(x, y);
	CG_DrawDataPadArmor(x, y);
	CG_DrawDatapadHealth(x, y);

	x = 526;

	if (missionInfo_Updated && (cg_updatedDataPadForcePower1.integer || cg_updatedDataPadObjective.integer))
	{
		// Stop flashing light
		cg.missionInfoFlashTime = 0;
		missionInfo_Updated = qfalse;

		// Set which force power to show
		if (cg_updatedDataPadForcePower1.integer)
		{
			cg.DataPadforcepowerSelect = cg_updatedDataPadForcePower1.integer - 1; // Not pretty, I know
			if (cg.DataPadforcepowerSelect >= MAX_DPSHOWPOWERS)
			{
				//duh
				cg.DataPadforcepowerSelect = MAX_DPSHOWPOWERS - 1;
			}
			else if (cg.DataPadforcepowerSelect < 0)
			{
				cg.DataPadforcepowerSelect = 0;
			}
		}
	}

	CG_DrawHUDRightFrame1(x, y);
	CG_DrawHUDRightFrame2(x, y);
	CG_DrawDatapadForcePower(cent, x, y);
	CG_DrawDataPadAmmo(cent, x, y);
	CG_DrawMessageLit(x, y);

	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(0, 0, 640, 480, cgs.media.dataPadFrame);
}

//------------------------
// CG_DrawZoomMask
//------------------------
static void CG_DrawBinocularNumbers(const qboolean power)
{
	cgi_R_SetColor(colorTable[CT_BLACK]);
	CG_DrawPic(212, 367, 200, 40, cgs.media.whiteShader);

	if (power)
	{
		vec4_t color1{};
		// Numbers should be kind of greenish
		color1[0] = 0.2f;
		color1[1] = 0.4f;
		color1[2] = 0.2f;
		color1[3] = 0.3f;
		cgi_R_SetColor(color1);

		// Draw scrolling numbers, use intervals 10 units apart--sorry, this section of code is just kind of hacked
		//	up with a bunch of magic numbers.....
		int val = static_cast<int>((cg.refdefViewAngles[YAW] + 180) / 10) * 10;
		const float off = cg.refdefViewAngles[YAW] + 180 - val;

		for (int i = -10; i < 30; i += 10)
		{
			val -= 10;

			if (val < 0)
			{
				val += 360;
			}

			// we only want to draw the very far left one some of the time, if it's too far to the left it will poke outside the mask.
			if (off > 3.0f && i == -10 || i > -10)
			{
				// draw the value, but add 200 just to bump the range up...arbitrary, so change it if you like
				CG_DrawNumField(155 + i * 10 + off * 10, 374, 3, val + 200, 24, 14, NUM_FONT_CHUNKY, qtrue);
				CG_DrawPic(245 + (i - 1) * 10 + off * 10, 376, 6, 6, cgs.media.whiteShader);
			}
		}

		CG_DrawPic(212, 367, 200, 28, cgs.media.binocularOverlay);
	}
}

/*
================
CG_DrawZoomMask

================
*/
extern float cg_zoomFov; //from cg_view.cpp

static void CG_DrawZoomMask()
{
	vec4_t color1{};
#else
static void CG_DrawHUD(const centity_t* cent)
{
	// don't display if dead
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_flags & PMF_FOLLOW || cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
		return;
	}

	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//I'm in a vehicle
		return;
	}

	if (cg_hudFiles.integer)
	{
		const int y1 = SCREEN_HEIGHT - 80;

		if (cg.predictedPlayerState.pm_type != PM_SPECTATOR)
		{
			const int i = 0;
			CG_DrawProportionalString(i + 16, y1 + 40, va("%i", cg.snap->ps.stats[STAT_HEALTH]),
				UI_SMALLFONT | UI_DROPSHADOW, colorTable[CT_HUD_RED]);

			CG_DrawProportionalString(i + 18 + 14, y1 + 40 + 14, va("%i", cg.snap->ps.stats[STAT_ARMOR]),
				UI_SMALLFONT | UI_DROPSHADOW, colorTable[CT_HUD_GREEN]);

			CG_DrawSimpleForcePower();

			if (cent->currentState.weapon == WP_SABER)
			{
				CG_DrawSimpleSaberStyle(cent);

				if (cg.snap->ps.fd.blockPoints < BLOCK_POINTS_MAX)
				{
					//draw it as long as it isn't full
					CG_DrawoldblockPoints();
				}
			}
			else
			{
				CG_DrawSimpleAmmo(cent);
			}
		}

		// SS_BLASTER: the pistol clip meter, last so the HUD art never covers it
		CG_DrawSaberBlasterClip(cent);
		return;
	}

	if (com_outcast.integer == 1)
	{
		if (cg.snap->ps.fd.forcePowersActive & 1 << FP_GRIP
			|| cg.snap->ps.fd.forcePowersActive & 1 << FP_DRAIN
			|| cg.snap->ps.fd.forcePowersActive & 1 << FP_LIGHTNING
			|| cg.snap->ps.fd.forcePowersActive & 1 << FP_RAGE)
		{
			hudTintColor = redhudtint;
		}
		else if (cg.snap->ps.fd.forcePowersActive & 1 << FP_ABSORB
			|| cg.snap->ps.fd.forcePowersActive & 1 << FP_HEAL
			|| cg.snap->ps.fd.forcePowersActive & 1 << FP_PROTECT
			|| cg.snap->ps.fd.forcePowersActive & 1 << FP_TELEPATHY)
		{
			hudTintColor = bluehudtint;
		}
		else
		{
			hudTintColor = colorTable[CT_WHITE];
		}
	}

	// Draw the left HUD
	if (cg.predictedPlayerState.pm_type != PM_SPECTATOR)
	{
		const char* score_str = NULL;
		menuDef_t* hud_ratio = Menus_FindByName("lefthud");
		Menu_Paint(hud_ratio, qtrue);

		if (hud_ratio)
		{
			// Print frame
			if (com_outcast.integer == 0) //jka
			{
				CG_DrawHUDJK2LeftFrame2(0, SCREEN_HEIGHT - 80);

				// Print scanline
				const itemDef_t* focus_item = Menu_FindItemByName(hud_ratio, "scanline");

				if (focus_item)
				{
					trap->R_SetColor(colorTable[CT_WHITE]);
					CG_DrawPic(
						focus_item->window.rect.x - 3.3,
						focus_item->window.rect.y + 3.5,
						focus_item->window.rect.w,
						focus_item->window.rect.h,
						focus_item->window.background
					);
				}

				focus_item = Menu_FindItemByName(hud_ratio, "frame");

				if (focus_item)
				{
					trap->R_SetColor(colorTable[CT_WHITE]);
					CG_DrawPic(
						focus_item->window.rect.x - 3.3,
						focus_item->window.rect.y + 3.5,
						focus_item->window.rect.w,
						focus_item->window.rect.h,
						focus_item->window.background
					);
				}
				CG_Draw_JKA_Armor(hud_ratio);
				CG_DrawCusHealth(hud_ratio);
				if (cent->currentState.weapon == WP_SABER)
				{
					const int x = 26;
					const int y = 415;
					CG_DrawCusblockPoints(x, y, hud_ratio);
				}
			}
			else if (com_outcast.integer == 1) //jko
			{
				CG_DrawHUDJK2LeftFrame1(0, SCREEN_HEIGHT - 80);

				CG_DrawJK2Armor(cent, 0, SCREEN_HEIGHT - 80);

				if (cent->currentState.weapon == WP_SABER)
				{
					CG_DrawJK2HealthSJE(21.1, 421);

					CG_DrawJK2blockPoints(23.7, 424, hud_ratio);
				}
				else
				{
					CG_DrawJK2Health(0, SCREEN_HEIGHT - 80);
				}

				CG_DrawHUDJK2LeftFrame2(0, SCREEN_HEIGHT - 80);
			}
			else //custom
			{
				CG_DrawHUDJK2LeftFrame2(0, SCREEN_HEIGHT - 80);

				// Print scanline
				const itemDef_t* focus_item = Menu_FindItemByName(hud_ratio, "scanline");

				if (focus_item)
				{
					trap->R_SetColor(colorTable[CT_WHITE]);
					CG_DrawPic(
						focus_item->window.rect.x - 3.3,
						focus_item->window.rect.y + 3.5,
						focus_item->window.rect.w,
						focus_item->window.rect.h,
						focus_item->window.background
					);
				}

				focus_item = Menu_FindItemByName(hud_ratio, "frame");

				if (focus_item)
				{
					trap->R_SetColor(colorTable[CT_WHITE]);
					CG_DrawPic(
						focus_item->window.rect.x - 3.3,
						focus_item->window.rect.y + 3.5,
						focus_item->window.rect.w,
						focus_item->window.rect.h,
						focus_item->window.background
					);
				}
				CG_DrawJK2CusArmor(cent, 0, SCREEN_HEIGHT - 80);
				CG_DrawCusHealth(hud_ratio);
				if (cent->currentState.weapon == WP_SABER)
				{
					const int x = 26;
					const int y = 415;
					CG_DrawCusblockPoints(x, y, hud_ratio);
				}
			}
		}

		if (cgs.gametype == GT_DUEL)
		{
			//A duel that requires more than one kill to knock the current enemy back to the queue
			//show current kills out of how many needed
			score_str = va("%s: %i/%i", CG_GetStringEdString("MP_INGAME", "SCORE"), cg.snap->ps.persistant[PERS_SCORE],
				cgs.fraglimit);
		}
		else
		{
			// Don't draw a bias.
			score_str = va("%s: %i", CG_GetStringEdString("MP_INGAME", "SCORE"), cg.snap->ps.persistant[PERS_SCORE]);
		}

		hud_ratio = Menus_FindByName("righthud");
		Menu_Paint(hud_ratio, qtrue);

		if (hud_ratio)
		{
			if (com_outcast.integer == 0) //jka
			{
				CG_DrawHUDJK2RightFrame2(SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80);

				itemDef_t* focus_item = NULL;

				if (cgs.gametype != GT_POWERDUEL)
				{
					focus_item = Menu_FindItemByName(hud_ratio, "score_line");

					if (focus_item)
					{
						CG_DrawScaledProportionalString(
							focus_item->window.rect.x,
							focus_item->window.rect.y,
							score_str,
							UI_RIGHT | UI_DROPSHADOW,
							focus_item->window.foreColor,
							0.5f);
					}
				}

				// Print scanline
				focus_item = Menu_FindItemByName(hud_ratio, "scanline");

				if (focus_item)
				{
					trap->R_SetColor(colorTable[CT_WHITE]);
					CG_DrawPic(
						focus_item->window.rect.x + 4.5,
						focus_item->window.rect.y + 6,
						focus_item->window.rect.w,
						focus_item->window.rect.h,
						focus_item->window.background
					);
				}

				focus_item = Menu_FindItemByName(hud_ratio, "frame");

				if (focus_item)
				{
					trap->R_SetColor(colorTable[CT_WHITE]);
					CG_DrawPic(
						focus_item->window.rect.x + 4.5,
						focus_item->window.rect.y + 6,
						focus_item->window.rect.w,
						focus_item->window.rect.h,
						focus_item->window.background
					);
				}

				if (cent->currentState.weapon == WP_SABER)
				{
					CG_DrawCusSaberStyle(cent, hud_ratio);
					CG_DrawJK2blockingMode(cent, hud_ratio);
					CG_DrawJK2SaberFatigue(cent, 560, 400);
				}
				else if (cent->currentState.weapon == WP_SABER && cent->currentState.saberHolstered)
				{
					CG_DrawCusgunfatigue(hud_ratio);
					CG_DrawCusAmmo(cent, hud_ratio);
				}
				else if (cent->currentState.weapon == WP_MELEE)
				{
					CG_DrawCusgunfatigue(hud_ratio);
					CG_DrawCusweapontype(cent, hud_ratio);
				}
				else
				{
					CG_DrawCusAmmo(cent, hud_ratio);
					CG_DrawCusgunfatigue(hud_ratio);
					CG_DrawCusweapontype(cent, hud_ratio);
				}
				CG_Draw_JKA_ForcePower(cent, hud_ratio);
			}
			else if (com_outcast.integer == 1) //jko
			{
				const int y = 400;
				const int x = 560;

				CG_DrawHUDJK2RightFrame1(SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80);

				if (cent->currentState.weapon == WP_SABER)
				{
					CG_DrawJK2ForcePower(cent, SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80, hud_ratio);
					CG_DrawJK2Ammo(cent, SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80);

					CG_DrawJK2blockingMode(cent, hud_ratio);
					CG_DrawJK2SaberFatigue(cent, x, y);
				}
				else if (cent->currentState.weapon == WP_SABER && cent->currentState.saberHolstered)
				{
					CG_DrawJK2ForcePower(cent, SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80, hud_ratio);
					CG_DrawJK2Ammo(cent, SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80);
					CG_DrawJK2GunFatigue(cent, x, y);
				}
				else if (cent->currentState.weapon == WP_MELEE)
				{
					CG_DrawJK2NoSaberForcePower(cent, SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80, hud_ratio);
					CG_DrawJK2GunFatigue(cent, x, y);
				}
				else
				{
					CG_DrawJK2NoSaberForcePower(cent, SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80, hud_ratio);
					CG_DrawJK2Ammo(cent, SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80);
					CG_DrawJK2GunFatigue(cent, x, y);
				}

				if (cent->currentState.weapon == WP_STUN_BATON)
				{
					CG_DrawCusweapontype(cent, hud_ratio);
				}

				CG_DrawHUDJK2RightFrame2(SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80);
			}
			else //custom
			{
				CG_DrawHUDJK2RightFrame2(SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80);

				itemDef_t* focus_item = NULL;

				if (cgs.gametype != GT_POWERDUEL)
				{
					focus_item = Menu_FindItemByName(hud_ratio, "score_line");

					if (focus_item)
					{
						CG_DrawScaledProportionalString(
							focus_item->window.rect.x,
							focus_item->window.rect.y,
							score_str,
							UI_RIGHT | UI_DROPSHADOW,
							focus_item->window.foreColor,
							0.5f);
					}
				}

				// Print scanline
				focus_item = Menu_FindItemByName(hud_ratio, "scanline");

				if (focus_item)
				{
					trap->R_SetColor(colorTable[CT_WHITE]);
					CG_DrawPic(
						focus_item->window.rect.x + 4.5,
						focus_item->window.rect.y + 6,
						focus_item->window.rect.w,
						focus_item->window.rect.h,
						focus_item->window.background
					);
				}

				focus_item = Menu_FindItemByName(hud_ratio, "frame");

				if (focus_item)
				{
					trap->R_SetColor(colorTable[CT_WHITE]);
					CG_DrawPic(
						focus_item->window.rect.x + 4.5,
						focus_item->window.rect.y + 6,
						focus_item->window.rect.w,
						focus_item->window.rect.h,
						focus_item->window.background
					);
				}

				if (cent->currentState.weapon == WP_SABER)
				{
					CG_DrawCusSaberStyle(cent, hud_ratio);

					CG_DrawJK2blockingMode(cent, hud_ratio);
					CG_DrawJK2SaberFatigue(cent, 560, 400);
				}
				else if (cent->currentState.weapon == WP_SABER && cent->currentState.saberHolstered)
				{
					CG_DrawCusgunfatigue(hud_ratio);
					CG_DrawCusAmmo(cent, hud_ratio);
				}
				else if (cent->currentState.weapon == WP_MELEE)
				{
					CG_DrawCusgunfatigue(hud_ratio);
					CG_DrawCusweapontype(cent, hud_ratio);
				}
				else
				{
					CG_DrawCusAmmo(cent, hud_ratio);
					CG_DrawCusgunfatigue(hud_ratio);
					CG_DrawCusweapontype(cent, hud_ratio);
				}
				CG_DrawJK2ForcePower(cent, SCREEN_WIDTH - 80, SCREEN_HEIGHT - 80, hud_ratio);
			}
		}
	}

	// SS_BLASTER: the pistol clip meter, drawn after every HUD style's art so none of them covers it
	CG_DrawSaberBlasterClip(cent);
}

/*
================
CG_DrawZoomMask

================
*/
static void CG_DrawZoomMask(void)
{
	vec4_t color1 = { 0 };
#endif
	float level = 0.0f;
	static qboolean flip = qtrue;

#ifdef SP_GAME
	const float charge = cg.snap->ps.batteryCharge / static_cast<float>(MAX_BATTERIES);
	// convert charge to a percentage
	qboolean power = qfalse;

	const centity_t* cent = &cg_entities[0];

	if (charge > 0.0f)
	{
		power = qtrue;
	}

	//-------------
	// Binoculars
	//--------------------------------
	if (cg.zoomMode == 1)
	{
		CG_RegisterItemVisuals(ITM_BINOCULARS_PICKUP);

		// zoom level
		level = (80.0f - cg_zoomFov) / 80.0f;
#else
	//	int val[5];

	// Check for Binocular specific zooming since we'll want to render different bits in each case
	if (cg.predictedPlayerState.zoomMode == 2)
	{
		// zoom level
		level = (80.0f - cg.predictedPlayerState.zoomFov) / 80.0f;
#endif

		// ...so we'll clamp it
		if (level < 0.0f)
		{
			level = 0.0f;
		}
		else if (level > 1.0f)
		{
			level = 1.0f;
		}

		// Using a magic number to convert the zoom level to scale amount
		level *= 162.0f;

#ifdef SP_GAME
		if (power)
		{
#endif
			// draw blue tinted distortion mask, trying to make it as small as is necessary to fill in the viewable area
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(34, 48, 570, 362, cgs.media.binocularStatic);

#ifdef SP_GAME
		}

		CG_DrawBinocularNumbers(power);

		// Black out the area behind the battery display
		cgi_R_SetColor(colorTable[CT_DKGREY]);
		CG_DrawPic(50, 389, 161, 16, cgs.media.whiteShader);

		if (power)
		{
#else
		// Black out the area behind the numbers
		trap->R_SetColor(colorTable[CT_BLACK]);
		CG_DrawPic(212, 367, 200, 40, cgs.media.whiteShader);

		// Numbers should be kind of greenish
		color1[0] = 0.2f;
		color1[1] = 0.4f;
		color1[2] = 0.2f;
		color1[3] = 0.3f;
		trap->R_SetColor(color1);

		// Draw scrolling numbers, use intervals 10 units apart--sorry, this section of code is just kind of hacked
		//	up with a bunch of magic numbers.....
		int val = (int)((cg.refdef.viewangles[YAW] + 180) / 10) * 10;
		const float off = cg.refdef.viewangles[YAW] + 180 - val;

		for (int i = -10; i < 30; i += 10)
		{
			val -= 10;

			if (val < 0)
			{
				val += 360;
			}

			// we only want to draw the very far left one some of the time, if it's too far to the left it will
			//	poke outside the mask.
			if (off > 3.0f && i == -10 || i > -10)
			{
				// draw the value, but add 200 just to bump the range up...arbitrary, so change it if you like
				CG_DrawNumField(155 + i * 10 + off * 10, 374, 3, val + 200, 24, 14, NUM_FONT_CHUNKY, qtrue);
				CG_DrawPic(245 + (i - 1) * 10 + off * 10, 376, 6, 6, cgs.media.whiteShader);
			}
		}

		CG_DrawPic(212, 367, 200, 28, cgs.media.binocularOverlay);
#endif
			color1[0] = sin(cg.time * 0.01f) * 0.5f + 0.5f;
			color1[0] = color1[0] * color1[0];
			color1[1] = color1[0];
			color1[2] = color1[0];
			color1[3] = 1.0f;

			cgi_R_SetColor(color1);

			CG_DrawPic(82, 94, 16, 16, cgs.media.binocularCircle);

#ifdef SP_GAME
		}

		CG_DrawPic(0, 0, 640, 480, cgs.media.binocularMask);

		if (power)
		{
			// Flickery color
			color1[0] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.1f;
			color1[1] = 0.8f + Q_flrand(-1.0f, 1.0f) * 0.1f;
			color1[2] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.1f;
#else
		// Flickery color
		color1[0] = 0.7f + Q_flrand(-0.1f, 0.1f);
		color1[1] = 0.8f + Q_flrand(-0.1f, 0.1f);
		color1[2] = 0.7f + Q_flrand(-0.1f, 0.1f);
#endif
			color1[3] = 1.0f;
			cgi_R_SetColor(color1);

#ifndef SP_GAME
		CG_DrawPic(0, 0, 640, 480, cgs.media.binocularMask);
#endif

			CG_DrawPic(4, 282 - level, 16, 16, cgs.media.binocularArrow);

#ifdef SP_GAME
		}
		else
		{
			// No power color
			color1[0] = 0.15f;
			color1[1] = 0.15f;
			color1[2] = 0.15f;
			color1[3] = 1.0f;
			cgi_R_SetColor(color1);
		}

		// The top triangle bit randomly flips when the power is on
		if (flip && power)
		{
#else
		// The top triangle bit randomly flips
		if (flip)
		{
#endif
			CG_DrawPic(330, 60, -26, -30, cgs.media.binocularTri);
		}
		else
		{
			CG_DrawPic(307, 40, 26, 30, cgs.media.binocularTri);
		}

		if (Q_flrand(0.0f, 1.0f) > 0.98f && cg.time & 1024)
		{
#ifdef SP_GAME
			flip = static_cast<qboolean>(!flip);
		}

		if (power)
		{
			color1[0] = 1.0f * (charge < 0.2f ? !!(cg.time & 256) : 1);
			color1[1] = charge * color1[0];
			color1[2] = 0.0f;
			color1[3] = 0.2f;

			cgi_R_SetColor(color1);
			CG_DrawPic(60, 394.5f, charge * 141, 5, cgs.media.whiteShader);
		}
	}
	//------------
	// Disruptor
	//--------------------------------
	else if (cg.zoomMode == 2)
	{
		level = (80.0f - cg_zoomFov) / 80.0f;
#else
			flip = !flip;
		}
	}
	else if (cg.predictedPlayerState.zoomMode)
	{
		float max = 0.0f;
		// disruptor zoom mode
		level = (50.0f - zoomFov) / 50.0f; //(float)(80.0f - zoomFov) / 80.0f;
#endif

		// ...so we'll clamp it
		if (level < 0.0f)
		{
			level = 0.0f;
		}
		else if (level > 1.0f)
		{
			level = 1.0f;
		}

		// Using a magic number to convert the zoom level to a rotation amount that correlates more or less with the zoom artwork.
		level *= 103.0f;

		// Draw target mask
		cgi_R_SetColor(colorTable[CT_WHITE]);
		CG_DrawPic(0, 0, 640, 480, cgs.media.disruptorMask);

		// apparently 99.0f is the full zoom level
		if (level >= 99)
		{
			// Fully zoomed, so make the rotating insert pulse
			color1[0] = 1.0f;
			color1[1] = 1.0f;
			color1[2] = 1.0f;
			color1[3] = 0.7f + sin(cg.time * 0.01f) * 0.3f;

			cgi_R_SetColor(color1);
		}

		// Draw rotating insert
#ifdef SP_GAME
		CG_DrawRotatePic2(static_cast<float>(SCREEN_WIDTH) / 2, static_cast<float>(SCREEN_HEIGHT) / 2, SCREEN_WIDTH, SCREEN_HEIGHT, -level,
			cgs.media.disruptorInsert, cgs.widthRatioCoef);

		float max = cg_entities[0].gent->client->ps.ammo[weaponData[WP_DISRUPTOR].ammoIndex] / static_cast<float>(
			ammoData[weaponData[
				WP_DISRUPTOR].ammoIndex].max);
#else
		CG_DrawRotatePic2(320, 240, 640, 480, -level, cgs.media.disruptorInsert);

		if (cg.snap->ps.eFlags & EF_DOUBLE_AMMO)
		{
			max = cg.snap->ps.ammo[weaponData[WP_DISRUPTOR].ammoIndex] / ((float)ammoData[weaponData[WP_DISRUPTOR].
				ammoIndex].max * 2.0f);
		}
		else
		{
			max = cg.snap->ps.ammo[weaponData[WP_DISRUPTOR].ammoIndex] / (float)ammoData[weaponData[WP_DISRUPTOR].
				ammoIndex].max;
		}
#endif

		if (max > 1.0f)
		{
			max = 1.0f;
		}

		color1[0] = (1.0f - max) * 2.0f;
		color1[1] = max * 1.5f;
		color1[2] = 0.0f;
		color1[3] = 1.0f;

		// If we are low on ammo, make us flash
		if (max < 0.15f && cg.time & 512)
		{
			VectorClear(color1);
		}

		if (color1[0] > 1.0f)
		{
			color1[0] = 1.0f;
		}

		if (color1[1] > 1.0f)
		{
			color1[1] = 1.0f;
		}

		cgi_R_SetColor(color1);

		max *= 58.0f;

#ifdef SP_GAME
		for (float i = 18.5f; i <= 18.5f + max; i += 3) // going from 15 to 45 degrees, with 5 degree increments
		{
			const float cx = 320 + sin((i + 90.0f) / 57.296f) * 190;
			const float cy = 240 + cos((i + 90.0f) / 57.296f) * 190;

			CG_DrawRotatePic2(cx, cy, 12, 24, 90 - i, cgs.media.disruptorInsertTick, cgs.widthRatioCoef);
		}

		// FIXME: doesn't know about ammo!! which is bad because it draws charge beyond what ammo you may have..
		if (cg_entities[0].gent->client->ps.weaponstate == WEAPON_CHARGING_ALT)
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);

			// draw the charge level
			max = (cg.time - cg_entities[0].gent->client->ps.weaponChargeTime) / (150.0f * 10.0f);
			// bad hardcodedness 150 is disruptor charge unit and 10 is max charge units allowed.

			if (max > 1.0f)
			{
				max = 1.0f;
			}

			CG_DrawPic2(257, 435, 134 * max, 34, 0, 0, max, 1, cgi_R_RegisterShaderNoMip("gfx/2d/crop_charge"));
		}
	}
	//-----------
	// Light Amp
	//--------------------------------
	else if (cg.zoomMode == 3)
	{
		CG_RegisterItemVisuals(ITM_LA_GOGGLES_PICKUP);

		if (power)
		{
			cgi_R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(34, 29, 580, 410, cgs.media.laGogglesStatic);

			CG_DrawPic(570, 140, 12, 160, cgs.media.laGogglesSideBit);

			float light = (128 - cent->gent->lightLevel) * 0.5f;

			if (light < -81) // saber can really jack up local light levels....?magic number??
			{
				light = -81;
			}

			const float pos1 = 220 + light;
			const float pos2 = 220 + cos(cg.time * 0.0004f + light * 0.05f) * 40 + sin(cg.time * 0.0013f + 1) * 20 +
				sin(cg.time * 0.0021f) * 5;

			// Flickery color
			color1[0] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.2f;
			color1[1] = 0.8f + Q_flrand(-1.0f, 1.0f) * 0.2f;
			color1[2] = 0.7f + Q_flrand(-1.0f, 1.0f) * 0.2f;
			color1[3] = 1.0f;
			cgi_R_SetColor(color1);

			CG_DrawPic(565, pos1, 22, 8, cgs.media.laGogglesBracket);
			CG_DrawPic(558, pos2, 14, 5, cgs.media.laGogglesArrow);
		}

		// Black out the area behind the battery display
		cgi_R_SetColor(colorTable[CT_DKGREY]);
		CG_DrawPic(236, 357, 164, 16, cgs.media.whiteShader);

		if (power)
		{
			// Power bar
			color1[0] = 1.0f * (charge < 0.2f ? !!(cg.time & 256) : 1);
			color1[1] = charge * color1[0];
			color1[2] = 0.0f;
			color1[3] = 0.4f;

			cgi_R_SetColor(color1);
			CG_DrawPic(247.0f, 362.5f, charge * 143.0f, 6, cgs.media.whiteShader);

			// pulsing dot bit
			color1[0] = sin(cg.time * 0.01f) * 0.5f + 0.5f;
			color1[0] = color1[0] * color1[0];
			color1[1] = color1[0];
			color1[2] = color1[0];
			color1[3] = 1.0f;

			cgi_R_SetColor(color1);

			CG_DrawPic(65, 94, 16, 16, cgs.media.binocularCircle);
		}

		CG_DrawPic(0, 0, 640, 480, cgs.media.laGogglesMask);
	}
}

/*
================
CG_DrawStats

================
*/
static void CG_DrawStats()
{
	if (cg_drawStatus.integer == 0)
	{
		return;
	}
#else
		for (float fi = 18.5f; fi <= 18.5f + max; fi += 3) // going from 15 to 45 degrees, with 5 degree increments
		{
			const float cx = 320 + sin((fi + 90.0f) / 57.296f) * 190;
			const float cy = 240 + cos((fi + 90.0f) / 57.296f) * 190;

			CG_DrawRotatePic2(cx, cy, 12, 24, 90 - fi, cgs.media.disruptorInsertTick);
		}

		if (cg.predictedPlayerState.weaponstate == WEAPON_CHARGING_ALT)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);

			// draw the charge level
			max = (cg.time - cg.predictedPlayerState.weaponChargeTime) / (50.0f * 30.0f);
			// bad hardcodedness 50 is disruptor charge unit and 30 is max charge units allowed.

			if (max > 1.0f)
			{
				max = 1.0f;
			}

			trap->R_DrawStretchPic(257, 435, 134 * max, 34, 0, 0, max, 1, cgs.media.disruptorChargeShader);
		}
	}
}

#define MAX_SHOWPOWERS NUM_FORCE_POWERS

static qboolean ForcePower_Valid(const int i)
{
	if (i == FP_LEVITATION ||
		i == FP_SABER_OFFENSE ||
		i == FP_SABER_DEFENSE ||
		i == FP_SABERTHROW)
	{
		return qfalse;
	}

	if (cg.snap->ps.fd.forcePowersKnown & 1 << i)
	{
		return qtrue;
	}

	return qfalse;
}

/*
===================
CG_DrawForceSelect
===================
*/
void CG_DrawForceSelect(void)
{
	int i = 0;
	int side_left_icon_cnt = 0, side_right_icon_cnt = 0;
	int icon_cnt = 0;
	const int y_offset = 0;

	// don't display if dead
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg.forceSelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		cg.forceSelect = cg.snap->ps.fd.forcePowerSelected;
		return;
	}

	if (!cg.snap->ps.fd.forcePowersKnown)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
		return;
	}

	// count the number of powers owned
	int count = 0;

	for (i = 0; i < NUM_FORCE_POWERS; ++i)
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

	const int side_max = 3; // Max number of icons on the side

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

	const int small_icon_size = 22;
	const int big_icon_size = 45;
	const int pad = 12;

	const int x = 320;
	const int y = 425;

	i = BG_ProperForceIndex(cg.forceSelect) - 1;
	if (i < 0)
	{
		i = MAX_SHOWPOWERS - 1;
	}

	trap->R_SetColor(NULL);
	// Work backwards from current icon
	int hold_x = x - (big_icon_size / 2 + pad + small_icon_size);
	for (icon_cnt = 1; icon_cnt < side_left_icon_cnt + 1; i--)
	{
		if (i < 0)
		{
			i = MAX_SHOWPOWERS - 1;
		}

		if (!ForcePower_Valid(forcePowerSorted[i])) // Does he have this power?
		{
			continue;
		}

		++icon_cnt; // Good icon

		if (cgs.media.forcePowerIcons[forcePowerSorted[i]])
		{
			CG_DrawPic(hold_x, y + y_offset, small_icon_size, small_icon_size,
				cgs.media.forcePowerIcons[forcePowerSorted[i]]);
			hold_x -= small_icon_size + pad;
		}
	}

	if (ForcePower_Valid(cg.forceSelect))
	{
		// Current Center Icon
		if (cgs.media.forcePowerIcons[cg.forceSelect])
		{
			CG_DrawPic(x - big_icon_size / 2.0f, y - (big_icon_size - small_icon_size) / 2.0f + y_offset, big_icon_size,
				big_icon_size,
				cgs.media.forcePowerIcons[cg.forceSelect]); //only cache the icon for display
		}
	}

	i = BG_ProperForceIndex(cg.forceSelect) + 1;
	if (i >= MAX_SHOWPOWERS)
	{
		i = 0;
	}

	// Work forwards from current icon
	hold_x = x + big_icon_size / 2 + pad;
	for (icon_cnt = 1; icon_cnt < side_right_icon_cnt + 1; i++)
	{
		if (i >= MAX_SHOWPOWERS)
		{
			i = 0;
		}

		if (!ForcePower_Valid(forcePowerSorted[i])) // Does he have this power?
		{
			continue;
		}

		++icon_cnt; // Good icon

		if (cgs.media.forcePowerIcons[forcePowerSorted[i]])
		{
			CG_DrawPic(hold_x, y + y_offset, small_icon_size, small_icon_size,
				cgs.media.forcePowerIcons[forcePowerSorted[i]]); //only cache the icon for display
			hold_x += small_icon_size + pad;
		}
	}

	if (showPowersName[cg.forceSelect])
	{
		CG_DrawProportionalString(320, y + 30 + y_offset,
			CG_GetStringEdString("SP_INGAME", showPowersName[cg.forceSelect]),
			UI_CENTER | UI_SMALLFONT, colorTable[CT_ICON_BLUE]);
	}
}

// the name an inventory item is looked up by: the binoculars are the light amp goggles in a mission on a Jedi Outcast
// map (cgs.laGogglesMap, item 750)
static char* CG_HoldableName(const int item_ndex)
{
	return cgs.laGogglesMap && bg_itemlist[item_ndex].giTag == HI_BINOCULARS ? "item_la_goggles" : bg_itemlist[item_ndex].classname;
}

/*
===================
CG_DrawInventorySelect
===================
*/
void cg_draw_inventory_select(void)
{
	int i = 0;
	int icon_cnt = 0;
	int side_left_icon_cnt = 0, side_right_icon_cnt = 0;

	// don't display if dead
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg.invenSelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		return;
	}

	if (!cg.snap->ps.stats[STAT_HOLDABLE_ITEM] || !cg.snap->ps.stats[STAT_HOLDABLE_ITEMS])
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
		return;
	}

	if (cg.itemSelect == -1)
	{
		cg.itemSelect = bg_itemlist[cg.snap->ps.stats[STAT_HOLDABLE_ITEM]].giTag;
	}

	// count the number of items owned
	int count = 0;
	for (i = 0; i < HI_NUM_HOLDABLE; i++)
	{
		if (cg.snap->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << i)
		{
			count++;
		}
	}

	if (!count)
	{
		const int y2 = 0; //err?
		CG_DrawProportionalString(320, y2 + 22, "EMPTY INVENTORY", UI_CENTER | UI_SMALLFONT, colorTable[CT_ICON_BLUE]);
		return;
	}

	const int side_max = 3; // Max number of icons on the side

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

	i = cg.itemSelect - 1;
	if (i < 0)
	{
		i = HI_NUM_HOLDABLE - 1;
	}

	const int small_icon_size = 22;
	const int big_icon_size = 45;
	const int pad = 16;

	const int x = 320;
	const int y = 410;

	// Left side ICONS
	// Work backwards from current icon
	int hold_x = x - (big_icon_size / 2 + pad + small_icon_size);

	for (icon_cnt = 0; icon_cnt < side_left_icon_cnt; i--)
	{
		if (i < 0)
		{
			i = HI_NUM_HOLDABLE - 1;
		}

		if (!(cg.snap->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << i) || i == cg.itemSelect)
		{
			continue;
		}

		++icon_cnt; // Good icon

		if (!BG_IsItemSelectable(i))
		{
			continue;
		}

		if (cgs.media.invenIcons[i])
		{
			trap->R_SetColor(NULL);
			CG_DrawPic(hold_x, y + 10, small_icon_size, small_icon_size, cgs.media.invenIcons[i]);

			trap->R_SetColor(colorTable[CT_ICON_BLUE]);

			hold_x -= small_icon_size + pad;
		}
	}

	// Current Center Icon
	if (cgs.media.invenIcons[cg.itemSelect] && BG_IsItemSelectable(cg.itemSelect))
	{
		trap->R_SetColor(NULL);
		CG_DrawPic(x - big_icon_size / 2.0f, y - (big_icon_size - small_icon_size) / 2.0f + 10, big_icon_size, big_icon_size,
			cgs.media.invenIcons[cg.itemSelect]);
		trap->R_SetColor(colorTable[CT_ICON_BLUE]);

		const int item_ndex = BG_GetItemIndexByTag(cg.itemSelect, IT_HOLDABLE);
		if (bg_itemlist[item_ndex].classname)
		{
			vec4_t text_color = { .312f, .75f, .621f, 1.0f };
			char text[1024] = { 0 };
			char upper_key[1024] = { 0 };

			strcpy(upper_key, CG_HoldableName(item_ndex));

			if (trap->SE_GetStringTextString(va("SP_INGAME_%s", Q_strupr(upper_key)), text, sizeof text)
				|| trap->SE_GetStringTextString(va("SJE_MENUS_%s", Q_strupr(upper_key)), text, sizeof text))
			{
				CG_DrawProportionalString(320, y + 45, text, UI_CENTER | UI_SMALLFONT, text_color);
			}
			else
			{
				CG_DrawProportionalString(320, y + 45, CG_HoldableName(item_ndex), UI_CENTER | UI_SMALLFONT,
					text_color);
			}
		}
	}

	i = cg.itemSelect + 1;
	if (i > HI_NUM_HOLDABLE - 1)
	{
		i = 0;
	}

	// Right side ICONS
	// Work forwards from current icon
	hold_x = x + big_icon_size / 2 + pad;
	for (icon_cnt = 0; icon_cnt < side_right_icon_cnt; i++)
	{
		if (i > HI_NUM_HOLDABLE - 1)
		{
			i = 0;
		}

		if (!(cg.snap->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << i) || i == cg.itemSelect)
		{
			continue;
		}

		++icon_cnt; // Good icon

		if (!BG_IsItemSelectable(i))
		{
			continue;
		}

		if (cgs.media.invenIcons[i])
		{
			trap->R_SetColor(NULL);
			CG_DrawPic(hold_x, y + 10, small_icon_size, small_icon_size, cgs.media.invenIcons[i]);

			trap->R_SetColor(colorTable[CT_ICON_BLUE]);

			hold_x += small_icon_size + pad;
		}
	}
}

int cg_targVeh = ENTITYNUM_NONE;
int cg_targVehLastTime = 0;

static qboolean CG_CheckTargetVehicle(centity_t** p_target_veh, float* alpha)
{
	int target_num = ENTITYNUM_NONE;
	centity_t* target = NULL;

	if (!p_target_veh || !alpha)
	{
		//hey, where are my pointers?
		return qfalse;
	}

	*alpha = 1.0f;

	//FIXME: need to clear all of these when you die?
	if (cg.predictedPlayerState.rocketLockIndex < ENTITYNUM_WORLD)
	{
		target_num = cg.predictedPlayerState.rocketLockIndex;
	}
	else if (cg.crosshairVehNum < ENTITYNUM_WORLD
		&& cg.time - cg.crosshairVehTime < 3000)
	{
		//crosshair was on a vehicle in the last 3 seconds
		target_num = cg.crosshairVehNum;
	}
	else if (cg.crosshairclientNum < ENTITYNUM_WORLD)
	{
		target_num = cg.crosshairclientNum;
	}

	if (target_num < MAX_CLIENTS)
	{
		//real client
		if (cg_entities[target_num].currentState.m_iVehicleNum >= MAX_CLIENTS)
		{
			//in a vehicle
			target_num = cg_entities[target_num].currentState.m_iVehicleNum;
		}
	}
	if (target_num < ENTITYNUM_WORLD
		&& target_num >= MAX_CLIENTS)
	{
		target = &cg_entities[target_num];
		if (target->currentState.NPC_class == CLASS_VEHICLE
			&& target->m_pVehicle
			&& target->m_pVehicle->m_pVehicleInfo
			&& target->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//it's a vehicle
			cg_targVeh = target_num;
			cg_targVehLastTime = cg.time;
			*alpha = 1.0f;
		}
		else
		{
			target = NULL;
		}
	}
	if (target)
	{
		*p_target_veh = target;
		return qtrue;
	}

	if (cg_targVehLastTime && cg.time - cg_targVehLastTime < 3000)
	{
		//stay at full alpha for 1 sec after lose them from crosshair
		if (cg.time - cg_targVehLastTime < 1000)
			*alpha = 1.0f;
		else //fade out over 2 secs
			*alpha = 1.0f - (cg.time - cg_targVehLastTime - 1000) / 2000.0f;
	}
	return qfalse;
}

#define MAX_VHUD_SHIELD_TICS 12
#define MAX_VHUD_SPEED_TICS 5
#define MAX_VHUD_ARMOR_TICS 5
#define MAX_VHUD_AMMO_TICS 5

static float CG_DrawVehicleShields(const menuDef_t* menu_hud, const centity_t* veh)
{
	vec4_t calc_color = { 0 };

	const itemDef_t* item = Menu_FindItemByName((menuDef_t*)menu_hud, "armorbackground");

	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	const float max_shields = veh->m_pVehicle->m_pVehicleInfo->shields;
	float cur_value = cg.predictedVehicleState.stats[STAT_ARMOR];
	const float perc_shields = cur_value / (float)max_shields;
	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = (float)max_shields / MAX_VHUD_ARMOR_TICS;
	for (int i = 1; i <= MAX_VHUD_ARMOR_TICS; i++)
	{
		char item_name[64] = { 0 };
		sprintf(item_name, "armor_tic%d", i);

		item = Menu_FindItemByName((menuDef_t*)menu_hud, item_name);

		if (!item)
		{
			continue;
		}

		memcpy(calc_color, item->window.foreColor, sizeof(vec4_t));

		if (cur_value <= 0) // don't show tic
		{
			break;
		}
		if (cur_value < inc) // partial tic (alpha it out)
		{
			const float percent = cur_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		trap->R_SetColor(calc_color);

		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);

		cur_value -= inc;
	}

	return perc_shields;
}

int cg_vehicleAmmoWarning = 0;
int cg_vehicleAmmoWarningTime = 0;

static void CG_DrawVehicleAmmo(const menuDef_t* menu_hud, const centity_t* veh)
{
	vec4_t calc_color = { 0 };

	const itemDef_t* item = Menu_FindItemByName((menuDef_t*)menu_hud, "ammobackground");

	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	const float max_ammo = veh->m_pVehicle->m_pVehicleInfo->weapon[0].ammoMax;
	float curr_value = cg.predictedVehicleState.ammo[0];

	const float inc = (float)max_ammo / MAX_VHUD_AMMO_TICS;
	for (int i = 1; i <= MAX_VHUD_AMMO_TICS; i++)
	{
		char itemName[64] = { 0 };
		sprintf(itemName, "ammo_tic%d", i);

		item = Menu_FindItemByName((menuDef_t*)menu_hud, itemName);

		if (!item)
		{
			continue;
		}

		if (cg_vehicleAmmoWarningTime > cg.time
			&& cg_vehicleAmmoWarning == 0)
		{
			memcpy(calc_color, g_color_table[ColorIndex(COLOR_RED)], sizeof(vec4_t));
			calc_color[3] = sin(cg.time * 0.005) * 0.5f + 0.5f;
		}
		else
		{
			memcpy(calc_color, item->window.foreColor, sizeof(vec4_t));

			if (curr_value <= 0) // don't show tic
			{
				break;
			}
			if (curr_value < inc) // partial tic (alpha it out)
			{
				const float percent = curr_value / inc;
				calc_color[3] *= percent; // Fade it out
			}
		}

		trap->R_SetColor(calc_color);

		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);

		curr_value -= inc;
	}
}

static void CG_DrawVehicleAmmoUpper(const menuDef_t* menu_hud, const centity_t* veh)
{
	vec4_t calc_color = { 0 };

	const itemDef_t* item = Menu_FindItemByName((menuDef_t*)menu_hud, "ammoupperbackground");

	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	const float max_ammo = veh->m_pVehicle->m_pVehicleInfo->weapon[0].ammoMax;
	float curr_value = cg.predictedVehicleState.ammo[0];

	const float inc = (float)max_ammo / MAX_VHUD_AMMO_TICS;
	for (int i = 1; i < MAX_VHUD_AMMO_TICS; i++)
	{
		char itemName[64] = { 0 };
		sprintf(itemName, "ammoupper_tic%d", i);

		item = Menu_FindItemByName((menuDef_t*)menu_hud, itemName);

		if (!item)
		{
			continue;
		}

		if (cg_vehicleAmmoWarningTime > cg.time
			&& cg_vehicleAmmoWarning == 0)
		{
			memcpy(calc_color, g_color_table[ColorIndex(COLOR_RED)], sizeof(vec4_t));
			calc_color[3] = sin(cg.time * 0.005) * 0.5f + 0.5f;
		}
		else
		{
			memcpy(calc_color, item->window.foreColor, sizeof(vec4_t));

			if (curr_value <= 0) // don't show tic
			{
				break;
			}
			if (curr_value < inc) // partial tic (alpha it out)
			{
				const float percent = curr_value / inc;
				calc_color[3] *= percent; // Fade it out
			}
		}

		trap->R_SetColor(calc_color);

		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);

		curr_value -= inc;
	}
}

static void CG_DrawVehicleAmmoLower(const menuDef_t* menu_hud, const centity_t* veh)
{
	vec4_t calc_color = { 0 };

	const itemDef_t* item = Menu_FindItemByName((menuDef_t*)menu_hud, "ammolowerbackground");

	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	const float max_ammo = veh->m_pVehicle->m_pVehicleInfo->weapon[1].ammoMax;
	float curr_value = cg.predictedVehicleState.ammo[1];

	const float inc = (float)max_ammo / MAX_VHUD_AMMO_TICS;
	for (int i = 1; i < MAX_VHUD_AMMO_TICS; i++)
	{
		char item_name[64] = { 0 };
		sprintf(item_name, "ammolower_tic%d", i);

		item = Menu_FindItemByName((menuDef_t*)menu_hud, item_name);

		if (!item)
		{
			continue;
		}

		if (cg_vehicleAmmoWarningTime > cg.time
			&& cg_vehicleAmmoWarning == 1)
		{
			memcpy(calc_color, g_color_table[ColorIndex(COLOR_RED)], sizeof(vec4_t));
			calc_color[3] = sin(cg.time * 0.005) * 0.5f + 0.5f;
		}
		else
		{
			memcpy(calc_color, item->window.foreColor, sizeof(vec4_t));

			if (curr_value <= 0) // don't show tic
			{
				break;
			}
			if (curr_value < inc) // partial tic (alpha it out)
			{
				const float percent = curr_value / inc;
				calc_color[3] *= percent; // Fade it out
			}
		}

		trap->R_SetColor(calc_color);

		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);

		curr_value -= inc;
	}
}

qboolean cg_drawLink = qfalse;

static void CG_DrawVehicleWeaponsLinked(const menuDef_t* menu_hud, const centity_t* veh)
{
	qboolean draw_link = qfalse;
	if (veh->m_pVehicle
		&& veh->m_pVehicle->m_pVehicleInfo
		&& (veh->m_pVehicle->m_pVehicleInfo->weapon[0].linkable == 2 || veh->m_pVehicle->m_pVehicleInfo->weapon[1].
			linkable == 2))
	{
		//weapon is always linked
		draw_link = qtrue;
	}
	else
	{
		//MP way:
		//must get sent over network
		if (cg.predictedVehicleState.vehWeaponsLinked)
		{
			draw_link = qtrue;
		}
	}

	if (cg_drawLink != draw_link)
	{
		//state changed, play sound
		cg_drawLink = draw_link;
		trap->S_StartSound(NULL, cg.predictedPlayerState.clientNum, CHAN_LOCAL,
			trap->S_RegisterSound("sound/vehicles/common/linkweaps.wav"));
	}

	if (draw_link)
	{
		const itemDef_t* item = Menu_FindItemByName((menuDef_t*)menu_hud, "weaponslinked");

		if (item)
		{
			trap->R_SetColor(colorTable[CT_CYAN]);

			CG_DrawPic(
				item->window.rect.x,
				item->window.rect.y,
				item->window.rect.w,
				item->window.rect.h,
				cgs.media.whiteShader);
		}
	}
}

static void CG_DrawVehicleSpeed(const menuDef_t* p_veh, const centity_t* ent_hud)
{
	vec4_t calc_color = { 0 };

	const itemDef_t* item = Menu_FindItemByName((menuDef_t*)p_veh, "speedbackground");

	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	const float max_speed = ent_hud->m_pVehicle->m_pVehicleInfo->speedMax;
	float curr_value = cg.predictedVehicleState.speed;

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = (float)max_speed / MAX_VHUD_SPEED_TICS;
	for (int i = 1; i <= MAX_VHUD_SPEED_TICS; i++)
	{
		char item_name[64] = { 0 };
		sprintf(item_name, "speed_tic%d", i);

		item = Menu_FindItemByName((menuDef_t*)p_veh, item_name);

		if (!item)
		{
			continue;
		}

		if (cg.time > ent_hud->m_pVehicle->m_iTurboTime)
		{
			memcpy(calc_color, item->window.foreColor, sizeof(vec4_t));
		}
		else // In turbo mode
		{
			if (cg.VHUDFlashTime < cg.time)
			{
				cg.VHUDFlashTime = cg.time + 200;
				if (cg.VHUDTurboFlag)
				{
					cg.VHUDTurboFlag = qfalse;
				}
				else
				{
					cg.VHUDTurboFlag = qtrue;
				}
			}

			if (cg.VHUDTurboFlag)
			{
				memcpy(calc_color, colorTable[CT_LTRED1], sizeof(vec4_t));
			}
			else
			{
				memcpy(calc_color, item->window.foreColor, sizeof(vec4_t));
			}
		}

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		trap->R_SetColor(calc_color);

		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);

		curr_value -= inc;
	}
}

static void CG_DrawVehicleArmor(const menuDef_t* menu_hud, const centity_t* p_veh)
{
	vec4_t calc_color = { 0 };

	const float max_armor = p_veh->m_pVehicle->m_pVehicleInfo->armor;
	float curr_value = cg.predictedVehicleState.stats[STAT_HEALTH];

	const itemDef_t* item = Menu_FindItemByName((menuDef_t*)menu_hud, "shieldbackground");

	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	// Print all the tics of the shield graphic
	// Look at the amount of health left and show only as much of the graphic as there is health.
	// Use alpha to fade out partial section of health
	const float inc = (float)max_armor / MAX_VHUD_SHIELD_TICS;
	for (int i = 1; i <= MAX_VHUD_SHIELD_TICS; i++)
	{
		char item_name[64] = { 0 };
		sprintf(item_name, "shield_tic%d", i);

		item = Menu_FindItemByName((menuDef_t*)menu_hud, item_name);

		if (!item)
		{
			continue;
		}

		memcpy(calc_color, item->window.foreColor, sizeof(vec4_t));

		if (curr_value <= 0) // don't show tic
		{
			break;
		}
		if (curr_value < inc) // partial tic (alpha it out)
		{
			const float percent = curr_value / inc;
			calc_color[3] *= percent; // Fade it out
		}

		trap->R_SetColor(calc_color);

		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);

		curr_value -= inc;
	}
}

enum
{
	VEH_DAMAGE_FRONT = 0,
	VEH_DAMAGE_BACK,
	VEH_DAMAGE_LEFT,
	VEH_DAMAGE_RIGHT,
};

typedef struct
{
	const char* itemName;
	short heavyDamage;
	short lightDamage;
} veh_damage_t;

veh_damage_t vehDamageData[4] =
{
	{ "vehicle_front",SHIPSURF_DAMAGE_FRONT_HEAVY,SHIPSURF_DAMAGE_FRONT_LIGHT },
	{ "vehicle_back",SHIPSURF_DAMAGE_BACK_HEAVY,SHIPSURF_DAMAGE_BACK_LIGHT },
	{ "vehicle_left",SHIPSURF_DAMAGE_LEFT_HEAVY,SHIPSURF_DAMAGE_LEFT_LIGHT },
	{ "vehicle_right",SHIPSURF_DAMAGE_RIGHT_HEAVY,SHIPSURF_DAMAGE_RIGHT_LIGHT },
};

// Draw health graphic for given part of vehicle
static void CG_DrawVehicleDamage(const centity_t* p_veh, const int broken_limbs, const menuDef_t* menu_name, const float alpha,
	const int index)
{
	const itemDef_t* item = Menu_FindItemByName((menuDef_t*)menu_name, vehDamageData[index].itemName);
	if (item)
	{
		vec4_t color = { 0 };
		int graphic_handle = 0;
		int color_i = 0;
		if (broken_limbs & 1 << vehDamageData[index].heavyDamage)
		{
			color_i = CT_RED;
			if (broken_limbs & 1 << vehDamageData[index].lightDamage)
			{
				color_i = CT_DKGREY;
			}
		}
		else if (broken_limbs & 1 << vehDamageData[index].lightDamage)
		{
			color_i = CT_YELLOW;
		}
		else
		{
			color_i = CT_GREEN;
		}

		VectorCopy4(colorTable[color_i], color);
		color[3] = alpha;
		trap->R_SetColor(color);

		switch (index)
		{
		case VEH_DAMAGE_FRONT:
			graphic_handle = p_veh->m_pVehicle->m_pVehicleInfo->iconFrontHandle;
			break;
		case VEH_DAMAGE_BACK:
			graphic_handle = p_veh->m_pVehicle->m_pVehicleInfo->iconBackHandle;
			break;
		case VEH_DAMAGE_LEFT:
			graphic_handle = p_veh->m_pVehicle->m_pVehicleInfo->iconLeftHandle;
			break;
		case VEH_DAMAGE_RIGHT:
			graphic_handle = p_veh->m_pVehicle->m_pVehicleInfo->iconRightHandle;
			break;
		default:;
		}

		if (graphic_handle)
		{
			CG_DrawPic(
				item->window.rect.x,
				item->window.rect.y,
				item->window.rect.w,
				item->window.rect.h,
				graphic_handle);
		}
	}
}

// Used on both damage indicators :  player vehicle and the vehicle the player is locked on
static void CG_DrawVehicleDamageHUD(const centity_t* veh, const int broken_limbs, const float perc_shields,
	const char* menu_name,
	const float alpha)
{
	vec4_t item_color = { 0 };

	const menuDef_t* menu_hud = Menus_FindByName(menu_name);

	if (!menu_hud)
	{
		return;
	}

	const itemDef_t* item = Menu_FindItemByName(menu_hud, "background");
	if (item)
	{
		if (veh->m_pVehicle->m_pVehicleInfo->dmgIndicBackgroundHandle)
		{
			if (veh->damageTime > cg.time)
			{
				//ship shields currently taking damage
				//NOTE: cent->damageAngle can be accessed to get the direction from the ship origin to the impact point (in 3-D space)
				float perc = 1.0f - (veh->damageTime - cg.time) / 2000.0f/*MIN_SHIELD_TIME*/;
				if (perc < 0.0f)
				{
					perc = 0.0f;
				}
				else if (perc > 1.0f)
				{
					perc = 1.0f;
				}
				item_color[0] = item->window.foreColor[0]; //flash red
				item_color[1] = item->window.foreColor[1] * perc; //fade other colors back in over time
				item_color[2] = item->window.foreColor[2] * perc; //fade other colors back in over time
				item_color[3] = item->window.foreColor[3]; //always normal alpha
				trap->R_SetColor(item_color);
			}
			else
			{
				trap->R_SetColor(item->window.foreColor);
			}

			CG_DrawPic(
				item->window.rect.x,
				item->window.rect.y,
				item->window.rect.w,
				item->window.rect.h,
				veh->m_pVehicle->m_pVehicleInfo->dmgIndicBackgroundHandle);
		}
	}

	item = Menu_FindItemByName(menu_hud, "outer_frame");
	if (item)
	{
		if (veh->m_pVehicle->m_pVehicleInfo->dmgIndicFrameHandle)
		{
			trap->R_SetColor(item->window.foreColor);
			CG_DrawPic(
				item->window.rect.x,
				item->window.rect.y,
				item->window.rect.w,
				item->window.rect.h,
				veh->m_pVehicle->m_pVehicleInfo->dmgIndicFrameHandle);
		}
	}

	item = Menu_FindItemByName(menu_hud, "shields");
	if (item)
	{
		if (veh->m_pVehicle->m_pVehicleInfo->dmgIndicShieldHandle)
		{
			VectorCopy4(colorTable[CT_HUD_GREEN], item_color);
			item_color[3] = perc_shields;
			trap->R_SetColor(item_color);
			CG_DrawPic(
				item->window.rect.x,
				item->window.rect.y,
				item->window.rect.w,
				item->window.rect.h,
				veh->m_pVehicle->m_pVehicleInfo->dmgIndicShieldHandle);
		}
	}

	//FIXME: when ship explodes, either stop drawing ship or draw all parts black
	CG_DrawVehicleDamage(veh, broken_limbs, menu_hud, alpha, VEH_DAMAGE_FRONT);
	CG_DrawVehicleDamage(veh, broken_limbs, menu_hud, alpha, VEH_DAMAGE_BACK);
	CG_DrawVehicleDamage(veh, broken_limbs, menu_hud, alpha, VEH_DAMAGE_LEFT);
	CG_DrawVehicleDamage(veh, broken_limbs, menu_hud, alpha, VEH_DAMAGE_RIGHT);
}

static qboolean CG_DrawVehicleHud(const centity_t* cent)
{
	centity_t* veh = NULL;
	float alpha = 0.0f;

	const menuDef_t* menu_hud = Menus_FindByName("swoopvehiclehud");
	if (!menu_hud)
	{
		return qtrue; // Draw player HUD
	}

	const playerState_t* ps = &cg.predictedPlayerState;

	if (!ps || !ps->m_iVehicleNum)
	{
		return qtrue; // Draw player HUD
	}
	veh = &cg_entities[ps->m_iVehicleNum];

	if (!veh || !veh->m_pVehicle)
	{
		return qtrue; // Draw player HUD
	}

	CG_DrawVehicleTurboRecharge(menu_hud, veh);
	CG_DrawVehicleWeaponsLinked(menu_hud, veh);

	const itemDef_t* item = Menu_FindItemByName(menu_hud, "leftframe");

	// Draw frame
	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	item = Menu_FindItemByName(menu_hud, "rightframe");

	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	CG_DrawVehicleArmor(menu_hud, veh);

	CG_DrawVehicleSpeed(menu_hud, veh);

	const float shieldPerc = CG_DrawVehicleShields(menu_hud, veh);

	if (veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID && !veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID)
	{
		CG_DrawVehicleAmmo(menu_hud, veh);
	}
	else if (veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID && veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID)
	{
		CG_DrawVehicleAmmoUpper(menu_hud, veh);
		CG_DrawVehicleAmmoLower(menu_hud, veh);
	}

	// If he's hidden, he must be in a vehicle
	if (veh->m_pVehicle->m_pVehicleInfo->hideRider)
	{
		CG_DrawVehicleDamageHUD(veh, cg.predictedVehicleState.brokenLimbs, shieldPerc, "vehicledamagehud", 1.0f);

		// Has he targeted an enemy?
		if (CG_CheckTargetVehicle(&veh, &alpha))
		{
			CG_DrawVehicleDamageHUD(veh, veh->currentState.brokenLimbs,
				(float)veh->currentState.activeForcePass / 10.0f, "enemyvehicledamagehud", alpha);
		}

		return qfalse; // Don't draw player HUD
	}

	return qtrue; // Draw player HUD
}

/*
================
Missions: the revive bar (2026-12-12, Jace: "the same as the grenade cook timer")

While a player revives a downed teammate (g_target.c G_MissionReviveBar) both of them see a bar under the crosshair that
runs down to the revive, with who is reviving whom over it. The server sends "mdrevive <start> <length> <label>" when
it begins and "mdrevive 0" when it ends (revived, let go, or one of them gone). The grenade cook bar's look.
================
*/
static int cg_reviveStart;
static int cg_reviveLength;
static char cg_reviveLabel[128];

void CG_MissionRevive_f(void)
{
	cg_reviveStart = atoi(CG_Argv(1));
	cg_reviveLength = atoi(CG_Argv(2));
	Q_strncpyz(cg_reviveLabel, CG_Argv(3), sizeof cg_reviveLabel);
	if (cg_reviveLength <= 0)
	{
		cg_reviveStart = 0;
	}
}

/*
================
Missions: the downed symbol (2026-12-17, Jace: "in all the chaos of battle it's hard to find a downed team mate")

Over every player and mission NPC who is down, waiting for a revive, a pulsing symbol on the screen - seen through walls,
smaller the farther he is, so he can be found in a fight. The server sends "mddowned <entity numbers>" when the list
changes and every 2 s while anyone is down (g_target.c G_MissionDownedList); a list older than 5 s is gone.
================
*/
static int cg_downedEnts[64];
static int cg_downedCount;
static int cg_downedTime;

void CG_MissionDowned_f(void)
{
	const int argc = trap->Cmd_Argc();

	cg_downedCount = 0;
	for (int i = 1; i < argc && cg_downedCount < (int)ARRAY_LEN(cg_downedEnts); i++)
	{
		const int n = atoi(CG_Argv(i));
		if (n >= 0 && n < MAX_GENTITIES)
		{
			cg_downedEnts[cg_downedCount++] = n;
		}
	}
	cg_downedTime = cg.time;
}

static void CG_DrawMissionDowned(void)
{
	static qhandle_t icon;
	const float pulse = 0.7f + 0.3f * sinf(cg.time * 0.008f);

	if (!cg_downedCount || cg.time - cg_downedTime > 5000 || cg.time < cg_downedTime - 1000 || !cg.snap)
	{
		return;
	}
	if (!icon)
	{
		icon = trap->R_RegisterShaderNoMip("gfx/mp/md_downed");
	}
	for (int i = 0; i < cg_downedCount; i++)
	{
		const int n = cg_downedEnts[i];
		const centity_t* cent = &cg_entities[n];
		vec3_t pos = { 0 };
		float x = 0.0f, y = 0.0f;

		if (n == cg.snap->ps.clientNum || !cent->currentValid)
		{
			continue; // (not over his own head: he knows he is down)
		}
		VectorCopy(cent->lerpOrigin, pos);
		pos[2] += 40.0f;
		if (!CG_WorldCoordToScreenCoordFloat(pos, &x, &y))
		{
			continue;
		}
		{
			const float dist = Distance(cg.refdef.vieworg, pos);
			float size = dist > 1.0f ? 26.0f * 300.0f / dist : 26.0f;
			vec4_t colour = { 1.0f, 1.0f, 1.0f, 1.0f };

			size = size < 14.0f ? 14.0f : size > 34.0f ? 34.0f : size;
			size *= pulse;
			colour[3] = 0.6f + 0.4f * pulse;
			trap->R_SetColor(colour);
			CG_DrawPic(x - size * 0.5f, y - size, size, size, icon);
		}
	}
	trap->R_SetColor(NULL);
}

static void CG_DrawMissionReviveBar(void)
{
	if (!cg_reviveStart || cg_reviveLength <= 0 || cg.time < cg_reviveStart - 1000
		|| cg.time > cg_reviveStart + cg_reviveLength + 1000)
	{
		return; // none (or one from before a map change / a lost "mdrevive 0")
	}
	{
		float left = (float)(cg_reviveStart + cg_reviveLength - cg.time) / (float)cg_reviveLength;
		const float w = 110.0f, h = 7.0f, x = 320.0f - w * 0.5f, y = 268.0f;
		vec4_t back = { 0.05f, 0.07f, 0.1f, 0.7f };
		vec4_t edge = { 1.0f, 1.0f, 1.0f, 0.8f };
		vec4_t fill = { 1.0f, 0.6f, 0.15f, 0.95f };
		vec4_t text = { 1.0f, 1.0f, 1.0f, 0.95f };

		if (left > 1.0f)
		{
			left = 1.0f;
		}
		if (cg_reviveLabel[0])
		{
			const float scale = 0.5f;
			const int tw = CG_Text_Width(cg_reviveLabel, scale, FONT_SMALL);

			CG_Text_Paint(320.0f - tw * 0.5f, y - 16.0f, scale, text, cg_reviveLabel, 0, 0, ITEM_TEXTSTYLE_SHADOWED, FONT_SMALL);
		}
		CG_FillRect(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, edge);
		CG_FillRect(x, y, w, h, back);
		if (left > 0.0f)
		{
			CG_FillRect(x + 1.0f, y + 1.0f, (w - 2.0f) * left, h - 2.0f, fill);
		}
		trap->R_SetColor(NULL);
	}
}

/*
================
CG_DrawStats

================
*/
static void CG_DrawStats(void)
{
	qboolean draw_hud = qtrue;
#endif

	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];

#ifdef SP_GAME
	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		// MIGHT try and draw a custom hud if it wants...
		CG_DrawCustomHealthHud(cent);
		return;
	}

	cgi_UI_MenuPaintAll();

	qboolean draw_hud = qtrue;

	if (cent && cent->gent)
	{
		draw_hud = CG_DrawCustomHealthHud(cent);
	}

	if (draw_hud && cg_drawHUD.integer)
	{
#else
	if (cent)
	{
		const playerState_t* ps = &cg.predictedPlayerState;

		if (ps->m_iVehicleNum) // In a vehicle???
		{
			draw_hud = CG_DrawVehicleHud(cent);
		}
	}

	// not over a cutscene (the camera: Missions with g_missionCutscenes 1, SP maps outside Missions; 2026-11-16)
	if (draw_hud && !in_camera)
	{
#endif
		CG_DrawHUD(cent);
		CG_DrawPersonalShield();
#ifdef SP_GAME
		CG_DrawGrenadeCook();
	}
}

/*
===================
CG_DrawPickupItem
===================
*/
constexpr auto PICKUP_ICON_SIZE = 22;

/*
================
The downed symbol (2026-12-17, Jace): over every mission NPC that is down, waiting for the player's revive
(g_combat.cpp G_NPCDownInstead), a pulsing symbol on the screen - seen through walls, smaller the farther it is.
================
*/
extern int G_NPCDownedTime(int entNum);

static void CG_DrawDownedNPCs()
{
	static qhandle_t icon = 0;
	static int iconEpoch = 0;
	const float pulse = 0.7f + 0.3f * sinf(cg.time * 0.008f);

	if (iconEpoch != cg_mediaEpoch)
	{	// (2026-12-20) after a vid_restart the old handle is another shader's (cg_mediaEpoch)
		iconEpoch = cg_mediaEpoch;
		icon = 0;
	}

	for (int n = 1; n < MAX_GENTITIES; n++)
	{
		const centity_t* cent = &cg_entities[n];
		vec3_t pos = { 0 };
		float x = 0.0f, y = 0.0f;

		if (!cent->currentValid || !G_NPCDownedTime(n))
		{
			continue;
		}
		if (!icon)
		{
			icon = cgi_R_RegisterShaderNoMip("gfx/mp/md_downed");
		}
		VectorCopy(cent->lerpOrigin, pos);
		pos[2] += 40.0f;
		if (!CG_WorldCoordToScreenCoordFloat(pos, &x, &y))
		{
			continue;
		}
		const float dist = Distance(cg.refdef.vieworg, pos);
		float size = dist > 1.0f ? 26.0f * 300.0f / dist : 26.0f;
		vec4_t colour = { 1.0f, 1.0f, 1.0f, 1.0f };

		size = size < 14.0f ? 14.0f : size > 34.0f ? 34.0f : size;
		size *= pulse;
		colour[3] = 0.6f + 0.4f * pulse;
		cgi_R_SetColor(colour);
		CG_DrawPic(x - size * 0.5f, y - size, size, size, icon);
	}
	cgi_R_SetColor(nullptr);
}

static void CG_DrawPickupItem()
{
#else
		// the cook bar under the crosshair is not part of the side HUDs: drawn as given (2026-12-12). In the HUD scale's
		// HUDX_AUTO a piece wholly left of the middle shrinks towards the left edge - the fill, which grows from the left,
		// jumped out of its frame once less than half the fuse was left
		CG_HudScaleEnd();
		CG_DrawGrenadeCook();
		CG_HudScaleBegin(HUDX_AUTO);
	}
}

/*
===================
CG_DrawPickupItem
===================
*/
#define	PICKUP_ICON_SIZE 22

static void CG_DrawPickupItem(void)
{
#endif
	const int value = cg.itemPickup;
	if (value && cg_items[value].icon != -1)
	{
		const float* fade_color = CG_FadeColor(cg.itemPickupTime, 3000);
		if (fade_color)
		{
			CG_RegisterItemVisuals(value);
			cgi_R_SetColor(fade_color);
			CG_DrawPic(290, 20, PICKUP_ICON_SIZE, PICKUP_ICON_SIZE, cg_items[value].icon);
			cgi_R_SetColor(NULL);
		}
	}
}

#ifdef SP_GAME
void CMD_CGCam_Disable();

/*
===================
CG_DrawPickupItem
===================
*/

static void CG_DrawCredits()
{
	if (!cg.creditsStart)
	{
		//
		cg.creditsStart = qtrue;
		CG_Credits_Init("CREDITS_RAVEN", &colorTable[CT_ICON_BLUE]);
		if (cg_skippingcin.integer)
		{
			//Were skipping a cinematic and it's over now
			gi.cvar_set("timescale", "1");
			gi.cvar_set("skippingCinematic", "0");
		}

		if (cg_com_outcast.integer == 0)
		{
			if (!cg_newgameplusJKA.integer)
			{
				gi.cvar_set("g_newgameplusJKA", "1");
			}
		}
		else if (cg_com_outcast.integer == 1)
		{
			if (!cg_newgameplusJKO.integer)
			{
				gi.cvar_set("g_newgameplusJKO", "1");
			}
		}
	}

	if (cg.creditsStart)
	{
		if (!CG_Credits_Running())
		{
			cgi_Cvar_Set("cg_endcredits", "0");
			CMD_CGCam_Disable();
			cgi_SendConsoleCommand("disconnect\n");
		}

		if (cg_com_outcast.integer == 0)
		{
			if (!cg_newgameplusJKA.integer)
			{
				gi.cvar_set("g_newgameplusJKA", "1");
			}
		}
		else if (cg_com_outcast.integer == 1)
		{
			if (!cg_newgameplusJKO.integer)
			{
				gi.cvar_set("g_newgameplusJKO", "1");
			}
		}
	}
}

extern qboolean G_ControlledByPlayer(const gentity_t* self);
constexpr auto HACK_WIDTH = 33.5f;
constexpr auto HACK_HEIGHT = 3.5f;
#else
/*
================
CG_DrawTeamBackground

================
*/
void CG_DrawTeamBackground(const int x, const int y, const int w, const int h, const float alpha, const int team)
{
	vec4_t hcolor = { 0 };

	hcolor[3] = alpha;
	if (team == TEAM_RED)
	{
		hcolor[0] = 1;
		hcolor[1] = .2f;
		hcolor[2] = .2f;
	}
	else if (team == TEAM_BLUE)
	{
		hcolor[0] = .2f;
		hcolor[1] = .2f;
		hcolor[2] = 1;
	}
	else
	{
		return;
	}
	//	trap->R_SetColor( hcolor );

	CG_FillRect(x, y, w, h, hcolor);
	//	CG_DrawPic( x, y, w, h, cgs.media.teamStatusBar );
	trap->R_SetColor(NULL);
}

/*
===========================================================================================

  UPPER RIGHT CORNER

===========================================================================================
*/

/*
================
CG_DrawMiniScoreboard
================
*/
static float CG_DrawMiniScoreboard(float y)
{
	if (!cg_drawScores.integer)
	{
		return y;
	}

	if (cgs.gametype == GT_SIEGE)
	{
		//don't bother with this in siege
		return y;
	}

	if (cgs.gametype >= GT_TEAM)
	{
		const int x_offset = 0;
		char temp[MAX_QPATH] = { 0 };
		Q_strncpyz(temp, va("%s: ", CG_GetStringEdString("MP_INGAME", "RED")), sizeof temp);
		Q_strcat(temp, sizeof temp, cgs.scores1 == SCORE_NOT_PRESENT ? "-" : va("%i", cgs.scores1));
		Q_strcat(temp, sizeof temp, va(" %s: ", CG_GetStringEdString("MP_INGAME", "BLUE")));
		Q_strcat(temp, sizeof temp, cgs.scores2 == SCORE_NOT_PRESENT ? "-" : va("%i", cgs.scores2));

		CG_Text_Paint(630 - CG_Text_Width(temp, 0.7f, FONT_MEDIUM) + x_offset, y, 0.7f, colorWhite, temp, 0, 0,
			ITEM_TEXTSTYLE_SHADOWEDMORE, FONT_MEDIUM);
		y += 15;
	}
	else
	{
		//rww - no longer doing this. Since the attacker now shows who is first, we print the score there.
	}

	return y;
}

/*
================
CG_DrawEnemyInfo
================
*/
static float CG_DrawEnemyInfo(float y)
{
	float size = 0.0f;
	int clientNum = 0;
	const char* title = NULL;
	const int x_offset = 0;

	if (!cg.snap)
	{
		return y;
	}

	if (!cg_drawEnemyInfo.integer)
	{
		return y;
	}

	if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0)
	{
		return y;
	}

	if (cgs.gametype == GT_POWERDUEL)
	{
		//just get out of here then
		return y;
	}

	if (cgs.gametype == GT_JEDIMASTER)
	{
		//title = "Jedi Master";
		title = CG_GetStringEdString("MP_INGAME", "MASTERY7");
		clientNum = cgs.jediMaster;

		if (clientNum < 0)
		{
			//return y;
			//			title = "Get Saber!";
			title = CG_GetStringEdString("MP_INGAME", "GET_SABER");

			size = ICON_SIZE * 1.25;
			y += 5;

			CG_DrawPic(640 - size - 12 + x_offset, y, size, size, cgs.media.weaponIcons[WP_SABER]);

			y += size;

			CG_Text_Paint(630 - CG_Text_Width(title, 0.7f, FONT_MEDIUM) + x_offset, y, 0.7f, colorWhite, title, 0, 0, 0,
				FONT_MEDIUM);

			return y + BIGCHAR_HEIGHT + 2;
		}
	}
	else if (cg.snap->ps.duelInProgress)
	{
		//		title = "Dueling";
		title = CG_GetStringEdString("MP_INGAME", "DUELING");
		clientNum = cg.snap->ps.duelIndex;
	}
	else if (cgs.gametype == GT_DUEL && cgs.clientinfo[cg.snap->ps.clientNum].team != TEAM_SPECTATOR)
	{
		title = CG_GetStringEdString("MP_INGAME", "DUELING");
		if (cg.snap->ps.clientNum == cgs.duelist1)
		{
			clientNum = cgs.duelist2; //if power duel, should actually draw both duelists 2 and 3 I guess
		}
		else if (cg.snap->ps.clientNum == cgs.duelist2)
		{
			clientNum = cgs.duelist1;
		}
		else if (cg.snap->ps.clientNum == cgs.duelist3)
		{
			clientNum = cgs.duelist1;
		}
		else
		{
			return y;
		}
	}
	else
	{
		//As of current, we don't want to draw the attacker. Instead, draw whoever is in first place.
		if (cgs.duelWinner < 0 || cgs.duelWinner >= MAX_CLIENTS)
		{
			return y;
		}

		title = va("%s: %i", CG_GetStringEdString("MP_INGAME", "LEADER"), cgs.scores1);

		clientNum = cgs.duelWinner;
	}

	if (clientNum >= MAX_CLIENTS || !&cgs.clientinfo[clientNum])
	{
		return y;
	}

	const clientInfo_t* ci = &cgs.clientinfo[clientNum];

	size = ICON_SIZE * 1.25;
	y += 5;

	if (ci->modelIcon)
	{
		CG_DrawPic(640 - size - 5 + x_offset, y, size, size, ci->modelIcon);
	}

	y += size;

	//	CG_Text_Paint( 630 - CG_Text_Width ( ci->name, 0.7f, FONT_MEDIUM ) + xOffset, y, 0.7f, colorWhite, ci->name, 0, 0, 0, FONT_MEDIUM );
	CG_Text_Paint(630 - CG_Text_Width(ci->name, 1.0f, FONT_SMALL2) + x_offset, y, 1.0f, colorWhite, ci->name, 0, 0, 0,
		FONT_SMALL2);

	y += 15;
	//	CG_Text_Paint( 630 - CG_Text_Width ( title, 0.7f, FONT_MEDIUM ) + xOffset, y, 0.7f, colorWhite, title, 0, 0, 0, FONT_MEDIUM );
	CG_Text_Paint(630 - CG_Text_Width(title, 1.0f, FONT_SMALL2) + x_offset, y, 1.0f, colorWhite, title, 0, 0, 0,
		FONT_SMALL2);

	if ((cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL) && cgs.clientinfo[cg.snap->ps.clientNum].team !=
		TEAM_SPECTATOR)
	{
		//also print their score
		char text[1024] = { 0 };
		y += 15;
		Com_sprintf(text, sizeof text, "%i/%i", cgs.clientinfo[clientNum].score, cgs.fraglimit);
		CG_Text_Paint(630 - CG_Text_Width(text, 0.7f, FONT_MEDIUM) + x_offset, y, 0.7f, colorWhite, text, 0, 0, 0,
			FONT_MEDIUM);
	}

	// nmckenzie: DUEL_HEALTH - fixme - need checks and such here.  And this is coded to duelist 1 right now, which is wrongly.
	if (cgs.showDuelHealths >= 2)
	{
		y += 15;
		if (cgs.duelist1 == clientNum)
		{
			CG_DrawDuelistHealth(640 - size - 5 + x_offset, y, 64, 8, 1);
		}
		else if (cgs.duelist2 == clientNum)
		{
			CG_DrawDuelistHealth(640 - size - 5 + x_offset, y, 64, 8, 2);
		}
	}

	return y + BIGCHAR_HEIGHT + 2;
}

/*
==================
CG_DrawFPS
==================
*/
#define	FPS_FRAMES	16

// nmckenzie: DUEL_HEALTH
#define MAX_HEALTH_FOR_IFACE	100

static void CG_DrawHealthBarRough(const float x, const float y, const int width, const int height, const float ratio,
	const float* color1,
	const float* color2)
{
	float color3[4] = { 1, 0, 0, .7f };

	const float midpoint = width * ratio - 1;
	const float remainder = width - midpoint;
	color3[0] = color1[0] * 0.5f;

	assert(!(height % 4)); //this won't line up otherwise.
	CG_DrawRect(x + 1, y + height / 2.0f - 1, midpoint, 1, height / 4.0f + 1, color1); // creme-y filling.
	CG_DrawRect(x + midpoint, y + height / 2.0f - 1, remainder, 1, height / 4.0f + 1, color3); // used-up-ness.
	CG_DrawRect(x, y, width, height, 1, color2); // hard crispy shell
}

void CG_DrawDuelistHealth(const float x, const float y, const float w, const float h, const int duelist)
{
	float duel_health_color[4] = { 1, 0, 0, 0.7f };
	float health_src = 0.0f;

	if (duelist == 1)
	{
		health_src = cgs.duelist1health;
	}
	else if (duelist == 2)
	{
		health_src = cgs.duelist2health;
	}

	float ratio = health_src / MAX_HEALTH_FOR_IFACE;
	if (ratio > 1.0f)
	{
		ratio = 1.0f;
	}
	if (ratio < 0.0f)
	{
		ratio = 0.0f;
	}
	duel_health_color[0] = ratio * 0.2f + 0.5f;

	CG_DrawHealthBarRough(x, y, w, h, ratio, duel_health_color, colorTable[CT_WHITE]);
	// new art for this?  I'm not crazy about how this looks.
}

/*
=====================
CG_DrawRadar
=====================
*/
float cg_radarRange = 2500.0f;

#define RADAR_RADIUS			40
#define RADAR_X					SCREEN_WIDTH - 2 * RADAR_RADIUS
#define RADAR_RADIUS_X			40
static int radarLockSoundDebounceTime = 0;
static int impactSoundDebounceTime = 0;
#define	RADAR_MISSILE_RANGE					3000.0f
#define	RADAR_ASTEROID_RANGE				10000.0f
#define	RADAR_MIN_ASTEROID_SURF_WARN_DIST	1200.0f

// The radar's (and the crosshair's) colour for an NPC or player, by its team, as SP (2026-11-18): green an ally, red an
// enemy, yellow a neutral, magenta a loner. An NPC's team is its s.teamowner (its playerTeam, NPC.c); in a mission the
// players are all on one side. qfalse: no team to go by (the gametype's colour, as before).
static qboolean CG_TeamColorForEnt(const centity_t* cent, vec4_t colour)
{
	int c = 0;

	if (cent->currentState.number < MAX_CLIENTS)
	{
		if (cgs.gametype != GT_SINGLE_PLAYER)
		{
			return qfalse;
		}
		c = COLOR_GREEN;
	}
	else
	{
		if (cent->currentState.eType != ET_NPC || cent->currentState.NPC_class == CLASS_VEHICLE
			|| cgs.gametype == GT_SIEGE)
		{
			return qfalse;
		}
		if (cg_missionDarkSide && cgs.gametype == GT_SINGLE_PLAYER)
		{
			c = COLOR_RED; // (as SP's crosshair: "evil player: everyone is red")
		}
		else if (CG_MissionSide() != NPCTEAM_PLAYER && (cent->currentState.teamowner == NPCTEAM_PLAYER
			|| cent->currentState.teamowner == NPCTEAM_ENEMY))
		{
			// a mission played as a Sith: the other way round (2026-12-21)
			c = cent->currentState.teamowner == CG_MissionSide() ? COLOR_GREEN : COLOR_RED;
		}
		else switch (cent->currentState.teamowner)
		{
		case NPCTEAM_PLAYER:
			c = COLOR_GREEN;
			break;
		case NPCTEAM_ENEMY:
			c = COLOR_RED;
			break;
		case NPCTEAM_NEUTRAL:
			c = COLOR_YELLOW;
			break;
		case NPCTEAM_SOLO:
			c = COLOR_MAGENTA;
			break;
		default:
			return qfalse;
		}
	}
	VectorCopy(g_color_table[ColorIndex(c)], colour); // (2026-11-20: c is a colour code, '1'; g_color_table[c] read past the table: no colour, the icons unseen)
	colour[3] = 1.0f;
	return qtrue;
}

/*
=================
CG_DrawTeamOverlay
=================
*/
extern const char* CG_GetLocationString(const char* loc); //cg_main.c
static float CG_DrawTeamOverlay(float y, const qboolean right, const qboolean upper)
{
	int x = 0;
	int i = 0, len = 0;
	const char* p = NULL;
	vec4_t hcolor = { 0 };
	clientInfo_t* ci = NULL;
	int ret_y = 0;
	const int x_offset = 0;

	if (!cg_drawTeamOverlay.integer)
	{
		return y;
	}

	if (cg.snap->ps.persistant[PERS_TEAM] != TEAM_RED && cg.snap->ps.persistant[PERS_TEAM] != TEAM_BLUE)
	{
		return y; // Not on any team
	}

	int plyrs = 0;

	//		Find a way to detect invalid info and return early?

	// max player name width
	int pwidth = 0;
	const int count = numSortedTeamPlayers > 8 ? 8 : numSortedTeamPlayers;
	for (i = 0; i < count; i++)
	{
		ci = cgs.clientinfo + sortedTeamPlayers[i];
		if (ci->infoValid && ci->team == cg.snap->ps.persistant[PERS_TEAM])
		{
			plyrs++;
			len = CG_DrawStrlen(ci->name);
			if (len > pwidth)
				pwidth = len;
		}
	}

	if (!plyrs)
		return y;

	if (pwidth > TEAM_OVERLAY_MAXNAME_WIDTH)
		pwidth = TEAM_OVERLAY_MAXNAME_WIDTH;

	// max location name width
	int lwidth = 0;
	for (i = 1; i < MAX_LOCATIONS; i++)
	{
		p = CG_GetLocationString(CG_ConfigString(CS_LOCATIONS + i));
		if (p && *p)
		{
			len = CG_DrawStrlen(p);
			if (len > lwidth)
				lwidth = len;
		}
	}

	if (lwidth > TEAM_OVERLAY_MAXLOCATION_WIDTH)
		lwidth = TEAM_OVERLAY_MAXLOCATION_WIDTH;

	const int w = (pwidth + lwidth + 4 + 7) * TINYCHAR_WIDTH;

	if (right)
		x = 640 - w;
	else
		x = 0;

	const int h = plyrs * TINYCHAR_HEIGHT;

	if (upper)
	{
		ret_y = y + h;
	}
	else
	{
		y -= h;
		ret_y = y;
	}

	if (cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED)
	{
		hcolor[0] = 1.0f;
		hcolor[1] = 0.0f;
		hcolor[2] = 0.0f;
		hcolor[3] = 0.33f;
	}
	else
	{
		// if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE )
		hcolor[0] = 0.0f;
		hcolor[1] = 0.0f;
		hcolor[2] = 1.0f;
		hcolor[3] = 0.33f;
	}
	trap->R_SetColor(hcolor);
	CG_DrawPic(x + x_offset, y, w, h, cgs.media.teamStatusBar);
	trap->R_SetColor(NULL);

	for (i = 0; i < count; i++)
	{
		ci = cgs.clientinfo + sortedTeamPlayers[i];
		if (ci->infoValid && ci->team == cg.snap->ps.persistant[PERS_TEAM])
		{
			char st[16] = { 0 };
			hcolor[0] = hcolor[1] = hcolor[2] = hcolor[3] = 1.0;

			int xx = x + TINYCHAR_WIDTH;

			CG_DrawStringExt(xx + x_offset, y,
				ci->name, hcolor, qfalse, qfalse,
				TINYCHAR_WIDTH, TINYCHAR_HEIGHT, TEAM_OVERLAY_MAXNAME_WIDTH);

			if (lwidth)
			{
				p = CG_GetLocationString(CG_ConfigString(CS_LOCATIONS + ci->location));
				if (!p || !*p)
					p = "unknown";
				len = CG_DrawStrlen(p);

				if (len > lwidth)
				{
					//len = lwidth;
				}

				xx = x + TINYCHAR_WIDTH * 2 + TINYCHAR_WIDTH * pwidth;
				CG_DrawStringExt(xx + x_offset, y,
					p, hcolor, qfalse, qfalse, TINYCHAR_WIDTH, TINYCHAR_HEIGHT,
					TEAM_OVERLAY_MAXLOCATION_WIDTH);
			}

			CG_GetColorForHealth(ci->health, ci->armor, hcolor);

			Com_sprintf(st, sizeof st, "%3i %3i", ci->health, ci->armor);

			xx = x + TINYCHAR_WIDTH * 3 +
				TINYCHAR_WIDTH * pwidth + TINYCHAR_WIDTH * lwidth;

			CG_DrawStringExt(xx + x_offset, y,
				st, hcolor, qfalse, qfalse,
				TINYCHAR_WIDTH, TINYCHAR_HEIGHT, 0);

			// draw weapon icon
			xx += TINYCHAR_WIDTH * 3;

			if (cg_weapons[ci->curWeapon].weaponIcon)
			{
				CG_DrawPic(xx + x_offset, y, TINYCHAR_WIDTH, TINYCHAR_HEIGHT,
					cg_weapons[ci->curWeapon].weaponIcon);
			}
			else
			{
				CG_DrawPic(xx + x_offset, y, TINYCHAR_WIDTH, TINYCHAR_HEIGHT,
					cgs.media.deferShader);
			}

			// Draw powerup icons
			if (right)
			{
				xx = x;
			}
			else
			{
				xx = x + w - TINYCHAR_WIDTH;
			}
			for (int j = 0; j < PW_NUM_POWERUPS; j++)
			{
				if (ci->powerups & 1 << j)
				{
					const gitem_t* item = BG_FindItemForPowerup(j);

					if (item)
					{
						CG_DrawPic(xx + x_offset, y, TINYCHAR_WIDTH, TINYCHAR_HEIGHT,
							trap->R_RegisterShader(item->icon));
						if (right)
						{
							xx -= TINYCHAR_WIDTH;
						}
						else
						{
							xx += TINYCHAR_WIDTH;
						}
					}
				}
			}

			y += TINYCHAR_HEIGHT;
		}
	}

	return ret_y;
	//#endif
}

static void CG_DrawPowerupIcons(int y)
{
	trap->R_SetColor(NULL);

	if (!cg.snap)
	{
		return;
	}

	y += 16;

	for (int j = 0; j < PW_NUM_POWERUPS; j++)
	{
		if (cg.snap->ps.powerups[j] > cg.time)
		{
			const int secondsleft = (cg.snap->ps.powerups[j] - cg.time) / 1000;

			const gitem_t* item = BG_FindItemForPowerup(j);

			if (item)
			{
				const int x_offset = 0;
				const int ico_size = 64;
				int ico_shader = 0;
				if (cgs.gametype == GT_CTY && (j == PW_REDFLAG || j == PW_BLUEFLAG))
				{
					if (j == PW_REDFLAG)
					{
						ico_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_rflag_ys");
					}
					else
					{
						ico_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_bflag_ys");
					}
				}
				else
				{
					ico_shader = trap->R_RegisterShader(item->icon);
				}

				CG_DrawPic(640 - ico_size * 1.1 + x_offset, y, ico_size, ico_size, ico_shader);

				y += ico_size;

				if (j != PW_REDFLAG && j != PW_BLUEFLAG && secondsleft < 999)
				{
					CG_DrawProportionalString(640 - ico_size * 1.1 + ico_size / 2.0f + x_offset, y - 8,
						va("%i", secondsleft), UI_CENTER | UI_BIGFONT | UI_DROPSHADOW,
						colorTable[CT_WHITE]);
				}

				y += ico_size / 3;
			}
		}
	}
}

/*
=====================
CG_DrawUpperRight

=====================
*/
// the dynamic HUD's fade this frame (set in CG_Draw2D), for the radar, which fades with the HUD
static float cg_dynamicHudFrameAlpha = 1.0f;
static float CG_DrawSnapshot(const float y);
static float CG_DrawFPS(const float y);
static float CG_DrawTimer(const float y);
static float cg_draw_radar(float y);

static void CG_DrawUpperRight(void)
{
	float y = 0;

	trap->R_SetColor(colorTable[CT_WHITE]);

	if (cgs.gametype >= GT_SINGLE_PLAYER && cg_drawTeamOverlay.integer == 1)
	{
		y = CG_DrawTeamOverlay(y, qtrue, qtrue);
	}
	if (cg_drawSnapshot.integer)
	{
		y = CG_DrawSnapshot(y);
	}

	if (cg_drawFPS.integer)
	{
		y = CG_DrawFPS(y);
	}
	if (cg_drawTimer.integer)
	{
		y = CG_DrawTimer(y);
	}
	if (cg_drawRadar.integer)
	{
		// the radar fades with the dynamic HUD (still drawn when fully faded, so its lock warnings keep sounding)
		const float radar_alpha = cg_dynamicHudFrameAlpha;
		if (radar_alpha < 1.0f)
		{
			trap->Cvar_Set("r_hudAlpha", va("%.3f", radar_alpha > 0.0f ? radar_alpha : 0.0f));
			trap->R_SetColor(NULL);
		}
		//draw Radar
		CG_HudScaleBegin(HUDX_AUTO); // HUD scale: towards the top right corner
		y = cg_draw_radar(y);
		CG_HudScaleEnd();
		if (radar_alpha < 1.0f)
		{
			trap->Cvar_Set("r_hudAlpha", "1");
			trap->R_SetColor(NULL);
		}
	}

	y = CG_DrawEnemyInfo(y);

	y = CG_DrawMiniScoreboard(y);

	CG_DrawPowerupIcons(y);
}

/*
===================
CG_DrawReward
===================
*/
//#ifdef JK2AWARDS
//static void CG_DrawReward(void)
//{
//	int i;
//	float x, y;
//	char buf[32];
//
//	if (!cg_drawRewards.integer)
//	{
//		return;
//	}
//
//	const float* color = CG_FadeColor(cg.rewardTime, REWARD_TIME);
//	if (!color)
//	{
//		if (cg.rewardStack > 0)
//		{
//			for (i = 0; i < cg.rewardStack; i++)
//			{
//				cg.rewardSound[i] = cg.rewardSound[i + 1];
//				cg.rewardShader[i] = cg.rewardShader[i + 1];
//				cg.rewardCount[i] = cg.rewardCount[i + 1];
//			}
//			cg.rewardTime = cg.time;
//			cg.rewardStack--;
//			color = CG_FadeColor(cg.rewardTime, REWARD_TIME);
//			trap->S_StartLocalSound(cg.rewardSound[0], CHAN_ANNOUNCER);
//		}
//		else
//		{
//			return;
//		}
//	}
//
//	trap->R_SetColor(color);
//
//	if (cg.rewardCount[0] >= 10)
//	{
//		y = 56;
//		x = 320 - ICON_SIZE / 2;
//		CG_DrawPic(x, y, ICON_SIZE - 4, ICON_SIZE - 4, cg.rewardShader[0]);
//		Com_sprintf(buf, sizeof buf, "%d", cg.rewardCount[0]);
//		x = (SCREEN_WIDTH - SMALLCHAR_WIDTH * CG_DrawStrlen(buf)) / 2;
//		CG_DrawStringExt(x, y + ICON_SIZE, buf, color, qfalse, qtrue, SMALLCHAR_WIDTH, SMALLCHAR_HEIGHT, 0);
//	}
//	else
//	{
//		const int count = cg.rewardCount[0];
//
//		y = 56;
//		x = 320 - count * ICON_SIZE / 2;
//		for (i = 0; i < count; i++)
//		{
//			CG_DrawPic(x, y, ICON_SIZE - 4, ICON_SIZE - 4, cg.rewardShader[0]);
//			x += ICON_SIZE;
//		}
//	}
//	trap->R_SetColor(NULL);
//}

//#endif

/*
===============================================================================

LAGOMETER

===============================================================================
*/

#define	LAG_SAMPLES		128

struct lagometer_s
{
	int frameSamples[LAG_SAMPLES];
	int frameCount;
	int snapshotFlags[LAG_SAMPLES];
	int snapshotSamples[LAG_SAMPLES];
	int snapshotCount;
} lagometer;

/*
==============
CG_AddLagometerFrameInfo

Adds the current interpolate / extrapolate bar for this frame
==============
*/
void CG_AddLagometerFrameInfo(void)
{
	const int offset = cg.time - cg.latestSnapshotTime;
	lagometer.frameSamples[lagometer.frameCount & LAG_SAMPLES - 1] = offset;
	lagometer.frameCount++;
}

/*
==============
CG_AddLagometerSnapshotInfo

Each time a snapshot is received, log its ping time and
the number of snapshots that were dropped before it.

Pass NULL for a dropped packet.
==============
*/
void CG_AddLagometerSnapshotInfo(const snapshot_t* snap)
{
	// dropped packet
	if (!snap)
	{
		lagometer.snapshotSamples[lagometer.snapshotCount & LAG_SAMPLES - 1] = -1;
		lagometer.snapshotCount++;
		return;
	}

	// add this snapshot's info
	lagometer.snapshotSamples[lagometer.snapshotCount & LAG_SAMPLES - 1] = snap->ping;
	lagometer.snapshotFlags[lagometer.snapshotCount & LAG_SAMPLES - 1] = snap->snapFlags;
	lagometer.snapshotCount++;
}

/*
==============
CG_DrawDisconnect

Should we draw something different for long lag vs no packets?
==============
*/
static void CG_DrawDisconnect(void)
{
	usercmd_t cmd = { 0 };
	const char* s = NULL;
	int w = 0; // bk010215 - FIXME char message[1024];

	if (cg.mMapChange)
	{
		s = CG_GetStringEdString("MP_INGAME", "SERVER_CHANGING_MAPS"); // s = "Server Changing Maps";
		w = CG_DrawStrlen(s) * BIGCHAR_WIDTH;
		CG_DrawBigString(320 - w / 2, 100, s, 1.0f);

		s = CG_GetStringEdString("MP_INGAME", "PLEASE_WAIT"); // s = "Please wait...";
		w = CG_DrawStrlen(s) * BIGCHAR_WIDTH;
		CG_DrawBigString(320 - w / 2, 200, s, 1.0f);
		return;
	}

	if (timescale.value < 1.0f)
	{
		return;
	}

	// draw the phone jack if we are completely past our buffers
	const int cmd_num = trap->GetCurrentCmdNumber() - CMD_BACKUP + 1;
	trap->GetUserCmd(cmd_num, &cmd);
	if (cmd.serverTime <= cg.snap->ps.commandTime
		|| cmd.serverTime > cg.time)
	{
		// special check for map_restart // bk 0102165 - FIXME
		return;
	}

	// also add text in center of screen
	s = CG_GetStringEdString("MP_INGAME", "CONNECTION_INTERRUPTED");
	// s = "Connection Interrupted"; // bk 010215 - FIXME
	w = CG_DrawStrlen(s) * BIGCHAR_WIDTH;
	CG_DrawBigString(320 - w / 2, 100, s, 1.0f);

	// blink the icon
	if (cg.time >> 9 & 1)
	{
		return;
	}

	const float x = 640 - 48;
	const float y = 480 - 48;

	CG_DrawPic(x, y, 48, 48, trap->R_RegisterShader("gfx/2d/net.tga"));
}

#define	MAX_LAGOMETER_PING	900
#define	MAX_LAGOMETER_RANGE	300

/*
==============
CG_DrawLagometer
==============
*/
static void CG_DrawLagometer(void)
{
	int a = 0, i = 0;
	float v = 0.0f;

	if (!cg_lagometer.integer || cgs.localServer)
	{
		CG_DrawDisconnect();
		return;
	}

	//
	// draw the graph
	//
	const int x = 640 - 48;
	const int y = 480 - 144;

	trap->R_SetColor(NULL);
	CG_DrawPic(x, y, 48, 48, cgs.media.lagometerShader);

	const float ax = x;
	const float ay = y;
	const float aw = 48;
	const float ah = 48;

	int color = -1;
	float range = ah / 3;
	const float mid = ay + range;

	float vscale = range / MAX_LAGOMETER_RANGE;

	// draw the frame interpoalte / extrapolate graph
	for (a = 0; a < aw; a++)
	{
		i = lagometer.frameCount - 1 - a & LAG_SAMPLES - 1;
		v = lagometer.frameSamples[i];
		v *= vscale;
		if (v > 0)
		{
			if (color != 1)
			{
				color = 1;
				trap->R_SetColor(g_color_table[ColorIndex(COLOR_YELLOW)]);
			}
			if (v > range)
			{
				v = range;
			}
			trap->R_DrawStretchPic(ax + aw - a, mid - v, 1, v, 0, 0, 0, 0, cgs.media.whiteShader);
		}
		else if (v < 0)
		{
			if (color != 2)
			{
				color = 2;
				trap->R_SetColor(g_color_table[ColorIndex(COLOR_BLUE)]);
			}
			v = -v;
			if (v > range)
			{
				v = range;
			}
			trap->R_DrawStretchPic(ax + aw - a, mid, 1, v, 0, 0, 0, 0, cgs.media.whiteShader);
		}
	}

	// draw the snapshot latency / drop graph
	range = ah / 2;
	vscale = range / MAX_LAGOMETER_PING;

	for (a = 0; a < aw; a++)
	{
		i = lagometer.snapshotCount - 1 - a & LAG_SAMPLES - 1;
		v = lagometer.snapshotSamples[i];
		if (v > 0)
		{
			if (lagometer.snapshotFlags[i] & SNAPFLAG_RATE_DELAYED)
			{
				if (color != 5)
				{
					color = 5; // YELLOW for rate delay
					trap->R_SetColor(g_color_table[ColorIndex(COLOR_YELLOW)]);
				}
			}
			else
			{
				if (color != 3)
				{
					color = 3;
					trap->R_SetColor(g_color_table[ColorIndex(COLOR_GREEN)]);
				}
			}
			v = v * vscale;
			if (v > range)
			{
				v = range;
			}
			trap->R_DrawStretchPic(ax + aw - a, ay + ah - v, 1, v, 0, 0, 0, 0, cgs.media.whiteShader);
		}
		else if (v < 0)
		{
			if (color != 4)
			{
				color = 4; // RED for dropped snapshots
				trap->R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
			}
			trap->R_DrawStretchPic(ax + aw - a, ay + ah - range, 1, range, 0, 0, 0, 0, cgs.media.whiteShader);
		}
	}

	trap->R_SetColor(NULL);

	if (cg_noPredict.integer || g_synchronousClients.integer)
	{
		CG_DrawBigString(ax, ay, "snc", 1.0);
	}

	CG_DrawDisconnect();
}
void CG_DrawSiegeMessageNonMenu(const char* str);

void CG_DrawSiegeMessage(const char* str, const int objective_screen)
{
	if (CG_SiegeMissionsTFFA())
	{
		// SJE (2026-10-16): siege missions in Team FFA - no siege menus, the message is printed on screen
		CG_DrawSiegeMessageNonMenu(str);
		return;
	}

	//	if (!( trap->Key_GetCatcher() & KEYCATCH_UI ))
	{
		trap->OpenUIMenu(UIMENU_CLOSEALL);
		trap->Cvar_Set("cg_siegeMessage", str);
		if (objective_screen)
		{
			trap->OpenUIMenu(UIMENU_SIEGEOBJECTIVES);
		}
		else
		{
			trap->OpenUIMenu(UIMENU_SIEGEMESSAGE);
		}
	}
}
void CG_CenterPrint(const char* str, const int y, const int char_width);

void CG_DrawSiegeMessageNonMenu(const char* str)
{
	char text[1024] = { 0 }; // outside the if: str may point into it below
	if (str[0] == '@')
	{
		trap->SE_GetStringTextString(str + 1, text, sizeof text);
		str = text;
	}
	CG_CenterPrint(str, SCREEN_HEIGHT * 0.20, BIGCHAR_WIDTH);
}

/*
===============================================================================

CENTER PRINTING

===============================================================================
*/

/*
==============
CG_CenterPrint

Called for important messages that should stay in the center of the screen
for a few moments
==============
*/
void CG_CenterPrint(const char* str, const int y, const int char_width)
{
	int i = 0;

	Q_strncpyz(cg.centerPrint, str, sizeof cg.centerPrint);

	cg.centerPrintTime = cg.time;
	cg.centerPrintY = y;
	cg.centerPrintCharWidth = char_width;

	// count the number of lines for centering
	cg.centerPrintLines = 1;
	char* s = cg.centerPrint;
	while (*s)
	{
		i++;
		if (i >= 50)
		{
			//maxed out a line of text, this will make the line spill over onto another line.
			i = 0;
			cg.centerPrintLines++;
		}
		else if (*s == '\n')
			cg.centerPrintLines++;
		s++;
	}
}

/*
=================
CG_DrawMissionInfoUpdated

Missions (2026-12-12): SP's "New Objective Information" at the top (SP cg_draw.cpp, missionInfo_Updated) after an
objective was shown, completed or failed, for 10 s or until the datapad opens (cg_servercmds.c CG_MissionObjective_f)
=================
*/
extern int cg_missionInfoUpdatedTime;
extern qboolean CG_DatapadTrackPowers(void);
extern void CG_DatapadClearNews(void);

static void CG_DrawMissionInfoUpdated(void)
{
	char text[256] = { 0 };

	// (a new force power too, as in SP; cg_newDraw.c)
	if (CG_DatapadTrackPowers())
	{
		cg_missionInfoUpdatedTime = cg.time ? cg.time : 1;
	}
	if (!cg_missionInfoUpdatedTime)
	{
		return;
	}
	if (cg.time < cg_missionInfoUpdatedTime || cg.time - cg_missionInfoUpdatedTime > 10000)
	{
		cg_missionInfoUpdatedTime = 0; // time's up, they didn't read it (or a map restart)
		CG_DatapadClearNews();
		return;
	}
	if (cg.predictedPlayerState.pm_type == PM_DEAD || cg.predictedPlayerState.pm_type == PM_INTERMISSION)
	{
		return;
	}
	if (!trap->SE_GetStringTextString("MD_MP_GAME_NEW_OBJECTIVE_INFO", text, sizeof text) || !text[0] || text[0] == '?')
	{
		trap->SE_GetStringTextString("SP_INGAME_NEW_OBJECTIVE_INFO", text, sizeof text);
	}

	const float scale = Q_max(cg_textprintscale.value, 0.0f);
	const int w = CG_Text_Width(text, scale, FONT_MEDIUM);
	const int h = CG_Text_Height(text, scale, FONT_MEDIUM);

	CG_Text_Paint((SCREEN_WIDTH - w) / 2, 20 + h, scale, colorTable[CT_LTRED1], text, 0, 0, ITEM_TEXTSTYLE_SHADOWEDMORE,
		FONT_MEDIUM);
}

/*
===================
CG_DrawCenterString
===================
*/

static void CG_DrawCenterString(void)
{
	int l = 0;

	if (!cg.centerPrintTime)
	{
		return;
	}

	float* color = CG_FadeColor(cg.centerPrintTime, 1000 * cg_centerTime.value);
	if (!color)
	{
		return;
	}

	trap->R_SetColor(color);

	char* start = cg.centerPrint;
	int y = cg.centerPrintY - cg.centerPrintLines * BIGCHAR_HEIGHT / 2;

	while (1)
	{
		const float scale = Q_max(cg_textprintscale.value, 0.0f);
		char linebuffer[1024] = { 0 };

		// Copy up to 50 chars or until newline
		for (l = 0; l < 50; l++)
		{
			if (!start[l] || start[l] == '\n')
			{
				break;
			}
			linebuffer[l] = start[l];
		}
		linebuffer[l] = 0;

		// Prevent out‑of‑bounds read when l == 0
		if (l > 0 &&
			!BG_IsWhiteSpace(start[l]) &&
			!BG_IsWhiteSpace(linebuffer[l - 1]))
		{
			// We might have cut a word off, attempt to find a safe break
			const int saved_l = l;
			int counter = l - 2;

			for (; counter >= 0; counter--)
			{
				if (BG_IsWhiteSpace(start[counter]))
				{
					linebuffer[counter] = 0;
					l = counter + 1;
					break;
				}
			}

			if (counter < 0)
			{
				// No whitespace found, cut mid‑word
				l = saved_l;
			}
		}

		const int w = CG_Text_Width(linebuffer, scale, FONT_MEDIUM);
		const int h = CG_Text_Height(linebuffer, scale, FONT_MEDIUM);
		const int x = (SCREEN_WIDTH - w) / 2;

		CG_Text_Paint(x, y + h, scale, color, linebuffer, 0, 0,
			ITEM_TEXTSTYLE_SHADOWEDMORE, FONT_MEDIUM);

		y += h + 6;

		// Advance past newline if present
		if (start[l] == '\n')
		{
			l++;
		}

		if (!start[l])
		{
			break; // End of string
		}

		start = &start[l];
	}

	trap->R_SetColor(NULL);
}

/*
===============================================================================

SUBTITLES

(2026-12-22) SP cg_text.cpp CG_CaptionText / CG_DrawCaptionText: the text of a script's voice line (game g_ICARUScb.c
Q3_SendSubtitle), looked up under the map's name and the sound's, two lines at a time for as long as the line lasts
===============================================================================
*/
#define SUBTITLE_MAX_LINES	24
#define SUBTITLE_WIDTH		(SCREEN_WIDTH - 20)

static struct
{
	char line[SUBTITLE_MAX_LINES + 1][256]; // (the last one stays empty)
	int numLines, current; // the first of the two lines shown, -1: none
	int nextTime; // when the next two come
	float letterTime; // how long the sound takes for one letter
} cg_subtitle = { .current = -1 };

void CG_SubtitleStop(void)
{
	cg_subtitle.numLines = 0;
	cg_subtitle.current = -1;
}

// SP CG_ParseServerinfo: some maps have their lines, or some of them, in another map's file
static qboolean CG_SubtitleText(const char* sound, char* text, const int size)
{
	static const char* maps[][4] = { // the map, the files that hold its lines
		{ "YAVIN1B", "YAVIN1B", "YAVIN1" }, { "YAVIN_FINAL", "YAVIN_CANYON" }, { "YAVIN_SWAMP", "YAVIN_CANYON" },
		{ "YAVIN_TRIAL", "YAVIN_TEMPLE" }, { "VALLEY", "ARTUS_TOPSIDE" }, { "KEJIM_BASE", "KEJIM_BASE", "ARTUS_MINE" },
		{ "KEJIM_POST", "KEJIM_POST", "ARTUS_MINE" }, { "DOOM_DETENTION", "DOOM_DETENTION", "DOOM_COMM" },
		{ "DOOM_SHIELDS", "DOOM_SHIELDS", "DOOM_COMM" }, { "DOOM_COMM", "DOOM_COMM", "CAIRN_BAY" },
		{ "NS_STARPAD", "NS_STARPAD", "ARTUS_TOPSIDE", "BESPIN_UNDERCITY" },
		{ "BESPIN_PLATFORM", "BESPIN_PLATFORM", "BESPIN_UNDERCITY" },
	};
	char map[MAX_QPATH] = { 0 };
	const char* files[3] = { map, NULL, NULL };
	const char* name = strrchr(cgs.rawmapname, '/');
	const char* key = strrchr(sound, '/');

	if (!key || !key[1])
	{
		return qfalse;
	}
	Q_strncpyz(map, name ? name + 1 : cgs.rawmapname, sizeof map);
	Q_strupr(map);
	for (int i = 0; i < ARRAY_LEN(maps); i++)
	{
		if (!strcmp(map, maps[i][0]))
		{
			files[0] = maps[i][1];
			files[1] = maps[i][2];
			files[2] = maps[i][3];
			break;
		}
	}
	for (int i = 0; i < ARRAY_LEN(files); i++)
	{
		if (files[i] && trap->SE_GetStringTextString(va("%s_%s", files[i], key + 1), text, size) && text[0] && text[0] != '?')
		{
			return qtrue;
		}
	}
	return qfalse;
}

static void CG_SubtitleHold(void)
{
	const size_t letters = strlen(cg_subtitle.line[cg_subtitle.current]) + strlen(cg_subtitle.line[cg_subtitle.current + 1]);

	cg_subtitle.nextTime = cg.time + (int)((float)letters * cg_subtitle.letterTime);
}

void CG_Subtitle_f(void)
{
	static char text[8192];
	const float scale = Q_max(cg_textprintscale.value, 0.25f);
	const int flags = atoi(CG_Argv(2));
	const int milliseconds = atoi(CG_Argv(3));
	char* out;
	int len = 0, lastBreak = 0; // (in the line being built: letters so far, the last place it can end at)

	if (!(flags & 1) && cg_subtitles.integer != 1 && !(cg_subtitles.integer == 2 && flags & 2))
	{
		return;
	}
	if (!CG_SubtitleText(CG_Argv(1), text, sizeof text))
	{
		return; // (most sounds of a script are no speech)
	}

	CG_SubtitleStop();
	memset(cg_subtitle.line, 0, sizeof cg_subtitle.line);
	cg_subtitle.letterTime = (float)(milliseconds > 0 ? milliseconds : 5000) / (float)strlen(text);
	out = cg_subtitle.line[0];
	for (const char* s = text; *s;)
	{
		int advance = 0;
		qboolean punctuation = qfalse;
		const unsigned int letter = trap->R_AnyLanguage_ReadCharFromString(s, &advance, &punctuation);
		const int before = len;

		s += advance > 0 ? advance : 1;
		if (letter == '\r' || letter == ' ' && !len)
		{
			continue;
		}
		if (letter != '\n')
		{
			if (letter > 255)
			{
				out[len++] = (char)(letter >> 8);
			}
			out[len++] = (char)(letter & 0xFF);
			out[len] = '\0';
		}
		if (letter == '\n' || len >= (int)sizeof cg_subtitle.line[0] - 4 || CG_Text_Width(out, scale, FONT_MEDIUM) >= SUBTITLE_WIDTH)
		{
			// a new line: it begins with what comes after the last place this one can end at
			char rest[sizeof cg_subtitle.line[0]] = { 0 };

			if (letter != '\n')
			{
				const int cut = lastBreak ? lastBreak : before;

				Q_strncpyz(rest, out + cut, sizeof rest);
				out[cut] = '\0';
			}
			if (++cg_subtitle.numLines >= SUBTITLE_MAX_LINES)
			{
				break;
			}
			out = cg_subtitle.line[cg_subtitle.numLines];
			strcpy(out, rest);
			len = (int)strlen(out);
			lastBreak = 0;
			continue;
		}
		if (punctuation || letter == ' ' || letter > 255 && !trap->R_Language_UsesSpaces())
		{
			lastBreak = len;
		}
	}
	if (len && cg_subtitle.numLines < SUBTITLE_MAX_LINES)
	{
		cg_subtitle.numLines++;
	}
	cg_subtitle.current = 0;
	CG_SubtitleHold();
}

static void CG_DrawSubtitle(const qboolean cutscene)
{
	const float scale = Q_max(cg_textprintscale.value, 0.25f);

	if (cg_subtitle.current < 0)
	{
		return;
	}
	if (cg_subtitle.nextTime < cg.time)
	{
		cg_subtitle.current += 2;
		if (cg_subtitle.current >= cg_subtitle.numLines)
		{
			CG_SubtitleStop();
			return;
		}
		CG_SubtitleHold();
	}

	const int height = CG_Text_Height("Ag", scale, FONT_MEDIUM);
	const int lines = cg_subtitle.line[cg_subtitle.current + 1][0] ? 2 : 1;
	// the middle of the text: in the lower black bar of a scene, else above the HUD
	const float middle = cutscene ? SCREEN_HEIGHT - 24.0f : 0.88f * (SCREEN_HEIGHT - height * 1.5f);
	float y = middle - height * (lines * 0.5f);

	y = Q_min(y, SCREEN_HEIGHT - 2 - lines * height);
	for (int i = 0; i < lines; i++, y += height)
	{
		const char* text = cg_subtitle.line[cg_subtitle.current + i];

		CG_Text_Paint((SCREEN_WIDTH - CG_Text_Width(text, scale, FONT_MEDIUM)) / 2.0f, y, scale, colorTable[CT_WHITE], text, 0, 0,
			ITEM_TEXTSTYLE_SHADOWEDMORE, FONT_MEDIUM);
	}
	trap->R_SetColor(NULL);
}

/*
================================================================================

CROSSHAIR

================================================================================
*/

#define HEALTH_WIDTH		50.0f
#define HEALTH_HEIGHT		5.0f

//see if we can draw some extra info on this guy based on our class
static void CG_DrawSiegeInfo(const centity_t* cent, const float chX, const float chY, const float ch_w, const float ch_h)
{
	const siegeExtended_t* se = &cg_siegeExtendedData[cent->currentState.number];
	vec4_t aColor = { 0 };
	vec4_t cColor = { 0 };

	assert(cent->currentState.number < MAX_CLIENTS);

	if (se->lastUpdated > cg.time)
	{
		//strange, shouldn't happen
		return;
	}

	if (cg.time - se->lastUpdated > 10000)
	{
		//if you haven't received a status update on this guy in 10 seconds, forget about it
		return;
	}

	if (cent->currentState.eFlags & EF_DEAD)
	{
		//he's dead, don't display info on him
		return;
	}

	if (cent->currentState.weapon != se->weapon)
	{
		//data is invalidated until it syncs back again
		return;
	}

	const clientInfo_t* ci = &cgs.clientinfo[cent->currentState.number];
	if (ci->team != cg.predictedPlayerState.persistant[PERS_TEAM])
	{
		//not on the same team
		return;
	}

	const char* configstring = CG_ConfigString(cg.predictedPlayerState.clientNum + CS_PLAYERS);
	const char* v = Info_ValueForKey(configstring, "siegeclass");

	if (!v || !v[0])
	{
		//don't have siege class in info?
		return;
	}

	const siegeClass_t* siege_class = BG_SiegeFindClassByName(v);

	if (!siege_class)
	{
		//invalid
		return;
	}

	if (!(siege_class->classflags & 1 << CFL_STATVIEWER))
	{
		//doesn't really have the ability to see others' stats
		return;
	}

	float x = chX + (ch_w / 2 - HEALTH_WIDTH / 2);
	float y = chY + ch_h + 8.0f;
	float percent = (float)se->health / (float)se->maxhealth * HEALTH_WIDTH;

	//color of the bar
	aColor[0] = 0.0f;
	aColor[1] = 1.0f;
	aColor[2] = 0.0f;
	aColor[3] = 0.4f;

	//color of greyed out "missing health"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.4f;

	//draw the background (black)
	CG_DrawRect(x, y, HEALTH_WIDTH, HEALTH_HEIGHT, 1.0f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 1.0f, y + 1.0f, percent - 1.0f, HEALTH_HEIGHT - 1.0f, aColor);

	//then draw the other part greyed out
	CG_FillRect(x + percent, y + 1.0f, HEALTH_WIDTH - percent - 1.0f, HEALTH_HEIGHT - 1.0f, cColor);

	//now draw his ammo
	int ammo_max = ammoData[weaponData[cent->currentState.weapon].ammoIndex].max;
	if (cent->currentState.eFlags & EF_DOUBLE_AMMO)
	{
		ammo_max *= 2;
	}

	x = chX + (ch_w / 2 - HEALTH_WIDTH / 2);
	y = chY + ch_h + HEALTH_HEIGHT + 10.0f;

	if (!weaponData[cent->currentState.weapon].energyPerShot &&
		!weaponData[cent->currentState.weapon].altEnergyPerShot)
	{
		//a weapon that takes no ammo, so show full
		percent = HEALTH_WIDTH;
	}
	else
	{
		percent = (float)se->ammo / (float)ammo_max * HEALTH_WIDTH;
	}

	//color of the bar
	aColor[0] = 1.0f;
	aColor[1] = 1.0f;
	aColor[2] = 0.0f;
	aColor[3] = 0.4f;

	//color of greyed out "missing health"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.4f;

	//draw the background (black)
	CG_DrawRect(x, y, HEALTH_WIDTH, HEALTH_HEIGHT, 1.0f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 1.0f, y + 1.0f, percent - 1.0f, HEALTH_HEIGHT - 1.0f, aColor);

	//then draw the other part greyed out
	CG_FillRect(x + percent, y + 1.0f, HEALTH_WIDTH - percent - 1.0f, HEALTH_HEIGHT - 1.0f, cColor);
}

//draw the health bar based on current "health" and maxhealth
static void CG_DrawHealthBar(const centity_t* cent, const float chX, const float chY, const float ch_w, const float ch_h)
{
	vec4_t aColor = { 0 };
	vec4_t cColor = { 0 };
	const float x = chX + (ch_w / 2 - HEALTH_WIDTH / 2);
	const float y = chY + ch_h + 8.0f;
	const float percent = (float)cent->currentState.health / (float)cent->currentState.maxhealth * HEALTH_WIDTH;

	if (percent <= 0)
	{
		return;
	}

	//color of the bar
	if (!cent->currentState.teamowner || cgs.gametype < GT_TEAM)
	{
		//not owned by a team or teamplay
		aColor[0] = 1.0f;
		aColor[1] = 1.0f;
		aColor[2] = 0.0f;
		aColor[3] = 0.4f;
	}
	else if (cent->currentState.teamowner == cg.predictedPlayerState.persistant[PERS_TEAM])
	{
		//owned by my team
		aColor[0] = 0.0f;
		aColor[1] = 1.0f;
		aColor[2] = 0.0f;
		aColor[3] = 0.4f;
	}
	else
	{
		//hostile
		aColor[0] = 1.0f;
		aColor[1] = 0.0f;
		aColor[2] = 0.0f;
		aColor[3] = 0.4f;
	}

	//color of greyed out "missing health"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.4f;

	//draw the background (black)
	CG_DrawRect(x, y, HEALTH_WIDTH, HEALTH_HEIGHT, 1.0f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 1.0f, y + 1.0f, percent - 1.0f, HEALTH_HEIGHT - 1.0f, aColor);

	//then draw the other part greyed out
	CG_FillRect(x + percent, y + 1.0f, HEALTH_WIDTH - percent - 1.0f, HEALTH_HEIGHT - 1.0f, cColor);
}

#define HACK_WIDTH		33.5f
#define HACK_HEIGHT		3.5f
#endif
//same routine (at least for now), draw progress of a "hack" or whatever
static void CG_DrawHaqrBar(const float chX, const float chY, const float chW, const float chH)
{
#ifdef SP_GAME
	vec4_t aColor{};
	vec4_t cColor{};
#else
	vec4_t aColor = { 0 };
	vec4_t cColor = { 0 };
#endif
	const float x = chX + (chW / 2 - HACK_WIDTH / 2);
	const float y = chY + chH + 8.0f;
	const float percent = ((float)cg.predictedPlayerState.hackingTime - (float)cg.time) / (float)cg.predictedPlayerState.hackingBaseTime * HACK_WIDTH;

	if (percent > HACK_WIDTH || percent < 1.0f)
	{
		return;
	}

	//color of the bar
	aColor[0] = 1.0f;
	aColor[1] = 1.0f;
	aColor[2] = 0.0f;
	aColor[3] = 0.4f;

	//color of greyed out done area
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, HACK_WIDTH, HACK_HEIGHT, 1.0f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 1.0f, y + 1.0f, percent - 1.0f, HACK_HEIGHT - 1.0f, aColor);

	//then draw the other part greyed out
	CG_FillRect(x + percent, y + 1.0f, HACK_WIDTH - percent - 1.0f, HACK_HEIGHT - 1.0f, cColor);

	//draw the hacker icon
	CG_DrawPic(x, y - HACK_WIDTH, HACK_WIDTH, HACK_WIDTH, cgs.media.hackerIconShader);
}

//generic timing bar
int cg_genericTimerBar = 0;
int cg_genericTimerDur = 0;
vec4_t cg_genericTimerColor = { 1.0f, 1.0f, 0.0f, 0.4f };
#define CGTIMERBAR_H			50.0f
#define CGTIMERBAR_W			10.0f
#define CGTIMERBAR_X			(SCREEN_WIDTH-CGTIMERBAR_W-120.0f)
#define CGTIMERBAR_Y			(SCREEN_HEIGHT-CGTIMERBAR_H-20.0f)

static void CG_DrawGenericTimerBar(void)
{
	vec4_t aColor = { 1.0f, 1.0f, 0.0f, 0.4f };
	vec4_t cColor = { 0.5f, 0.5f, 0.5f, 0.1f };
#ifdef SP_GAME
	float x = CGTIMERBAR_X;
	float y = CGTIMERBAR_Y;
	float percent = ((float)(cg_genericTimerBar - cg.time) / (float)cg_genericTimerDur) * CGTIMERBAR_H;
#else
	const float x = CGTIMERBAR_X;
	const float y = CGTIMERBAR_Y;
	float percent = (float)(cg_genericTimerBar - cg.time) / (float)cg_genericTimerDur * CGTIMERBAR_H;
#endif

	if (percent > CGTIMERBAR_H)
	{
		return;
	}
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	//color of the bar
	aColor[0] = cg_genericTimerColor[0];
	aColor[1] = cg_genericTimerColor[1];
	aColor[2] = cg_genericTimerColor[2];
	aColor[3] = cg_genericTimerColor[3];

	//color of greyed out "missing fuel"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, CGTIMERBAR_W, CGTIMERBAR_H, 1.0f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 1.0f, y + 1.0f + (CGTIMERBAR_H - percent), CGTIMERBAR_W - 2.0f, CGTIMERBAR_H - 1.0f - (CGTIMERBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 1.0f, y + 1.0f, CGTIMERBAR_W - 2.0f, CGTIMERBAR_H - percent, cColor);
}

// slam timing bar
int cg_slamTimerBar = 0;
int cg_slamTimerDur = 0;
vec4_t cg_slamTimerColor = { 0.0f, 1.0f, 0.0f, 0.4f }; // green

#define CGSLAMTIMERBAR_H CGTIMERBAR_H
#define CGSLAMTIMERBAR_W CGTIMERBAR_W
#define CGSLAMTIMERBAR_X (CGTIMERBAR_X + CGTIMERBAR_W + 10.0f) // positioned to the right
#define CGSLAMTIMERBAR_Y CGTIMERBAR_Y

static void CG_DrawSlamTimerBar(void)
{
	vec4_t aColor = { cg_slamTimerColor[0], cg_slamTimerColor[1], cg_slamTimerColor[2], cg_slamTimerColor[3] };
	vec4_t cColor = { 0.5f, 0.5f, 0.5f, 0.1f };

	float x = CGSLAMTIMERBAR_X;
	float y = CGSLAMTIMERBAR_Y;

	float percent = ((float)(cg_slamTimerBar - cg.time) / (float)cg_slamTimerDur) * CGSLAMTIMERBAR_H;

#ifdef SP_GAME
	if (percent > CGSLAMTIMERBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
#else
	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (percent > CGSLAMTIMERBAR_H)
	{
		return;
#endif
	}
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		return;
	}

#ifndef SP_GAME
	if (percent < 0.1f)
	{
		percent = 0.1f;
	}
#endif

	// background
	CG_DrawRect(x, y, CGSLAMTIMERBAR_W, CGSLAMTIMERBAR_H, 1.0f, colorTable[CT_BLACK]);

	// filled portion
	CG_FillRect(x + 1.0f,
		y + 1.0f + (CGSLAMTIMERBAR_H - percent),
		CGSLAMTIMERBAR_W - 2.0f,
		CGSLAMTIMERBAR_H - 1.0f - (CGSLAMTIMERBAR_H - percent),
		aColor);

	// empty portion
	CG_FillRect(x + 1.0f,
		y + 1.0f,
		CGSLAMTIMERBAR_W - 2.0f,
		CGSLAMTIMERBAR_H - percent,
		cColor);
}

// dash timing bar
int cg_dashTimerBar = 0;
int cg_dashTimerDur = 0;
vec4_t cg_dashTimerColor = { 0.0f, 0.5f, 1.0f, 0.4f }; // blue

#define CGDASHTIMERBAR_H CGTIMERBAR_H
#define CGDASHTIMERBAR_W CGTIMERBAR_W
#define CGDASHTIMERBAR_X (CGTIMERBAR_X - CGDASHTIMERBAR_W + 20.0f) // positioned to the left
#define CGDASHTIMERBAR_Y CGTIMERBAR_Y

static void CG_DrawDashTimerBar(void)
{
	vec4_t aColor = { cg_dashTimerColor[0], cg_dashTimerColor[1], cg_dashTimerColor[2], cg_dashTimerColor[3] };
	vec4_t cColor = { 0.5f, 0.5f, 0.5f, 0.1f };

	float x = CGDASHTIMERBAR_X;
	float y = CGDASHTIMERBAR_Y;

	float percent = ((float)(cg_dashTimerBar - cg.time) / (float)cg_dashTimerDur) * CGDASHTIMERBAR_H;

#ifndef SP_GAME
	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}
#endif

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}
	if (percent > CGDASHTIMERBAR_H)
	{
		return;
	}
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	// background
	CG_DrawRect(x, y, CGDASHTIMERBAR_W, CGDASHTIMERBAR_H, 1.0f, colorTable[CT_BLACK]);

	// filled portion
	CG_FillRect(x + 1.0f,
		y + 1.0f + (CGDASHTIMERBAR_H - percent),
		CGDASHTIMERBAR_W - 2.0f,
		CGDASHTIMERBAR_H - 1.0f - (CGDASHTIMERBAR_H - percent),
		aColor);

	// empty portion
	CG_FillRect(x + 1.0f,
		y + 1.0f,
		CGDASHTIMERBAR_W - 2.0f,
		CGDASHTIMERBAR_H - percent,
		cColor);
}

#ifdef SP_GAME
// NPC overhead bars (2026-11-03, as MovieDuels): the health, stamina (saber fatigue) and block point bars over a
// character's head, and the crosshair name above them, all hang from one anchor point above the head
// (CG_OverheadAnchor) and share one distance scale and fade, so they keep their spacing and size together as you move.
// Only the bars that are on are stacked, tightly, from the bottom up: block points, stamina (with the block point bars,
// cg_drawStaminaBar), health, then the name. Each bar is the black back, the fill (a white copy of the back tinted with
// the bar colour and clipped by texture coordinates, so its rounded left end stays) and the gold frame on top
// (gfx/2d/npcbar_*).
constexpr float OVERHEAD_BAR_WIDTH = 60.0f;	// virtual 640x480 units at scale 1
constexpr float OVERHEAD_BAR_T0 = 12.0f / 128.0f;	// rows of the bar images that hold the frame
constexpr float OVERHEAD_BAR_T1 = 116.0f / 128.0f;
constexpr float OVERHEAD_BAR_S0 = 20.0f / 1024.0f;	// columns of the back (the fill runs from S0 to S1)
constexpr float OVERHEAD_BAR_S1 = 1004.0f / 1024.0f;
constexpr float OVERHEAD_BAR_HEIGHT = OVERHEAD_BAR_WIDTH * (OVERHEAD_BAR_T1 - OVERHEAD_BAR_T0) * 128.0f / 1024.0f;
constexpr float OVERHEAD_HEAD_GAP = 6.0f;	// world units from the top of the bounding box to the anchor
constexpr float OVERHEAD_NAME_SCALE = 0.4f;
constexpr auto BLOCKPOINT_BAR_RANGE = 200;
constexpr auto HEALTHBARRANGE = 200;
#else
// ------------------------------------------------------------
// The bars over the heads, as SP (code/cgame/cg_draw.cpp CG_DrawOverheadBars): health (cg_debugHealthBars, or while
// level 3 Force Sight is on), block points (cg_drawblockpointbar) and the saber fatigue as stamina left with them
// (cg_drawStaminaBar, default 1). The client only knows the other players' and NPCs' values from their entity
// state, filled by the server in BG_PlayerStateToEntityState: health / maxhealth, blockPoints and the saber fatigue in
// userInt2. CG_Player adds the entities each frame, CG_Draw2D draws them, CG_DrawActiveFrame clears the lists.
// 2026-11-03 (as MovieDuels): the bars and the crosshair name hang from one anchor point above the head
// (CG_OverheadAnchor) with one distance scale and fade, so they keep their spacing and size together as you move.
// Only the bars that are on are stacked, tightly, from the bottom up: block points, stamina, health, then the name.
// Each bar is the black back, the fill (a white copy of the back tinted with the bar colour and clipped by texture
// coordinates, so its rounded left end stays) and the gold frame on top (gfx/2d/npcbar_*).
// ------------------------------------------------------------
#define MAX_HEAD_BAR_ENTS	32
#define HEAD_BAR_RANGE		200
#define OVERHEAD_BAR_WIDTH	60.0f	// virtual 640x480 units at scale 1
#define OVERHEAD_BAR_T0		(12.0f / 128.0f)	// rows of the bar images that hold the frame
#define OVERHEAD_BAR_T1		(116.0f / 128.0f)
#define OVERHEAD_BAR_S0		(20.0f / 1024.0f)	// columns of the back (the fill runs from S0 to S1)
#define OVERHEAD_BAR_S1		(1004.0f / 1024.0f)
#define OVERHEAD_BAR_HEIGHT	(OVERHEAD_BAR_WIDTH * (OVERHEAD_BAR_T1 - OVERHEAD_BAR_T0) * 128.0f / 1024.0f)
#define OVERHEAD_HEAD_GAP	6.0f	// world units from the top of the box to the anchor
#define OVERHEAD_NAME_SCALE	0.4f

static int cg_numHealthBarEnts = 0;
static int cg_healthBarEnts[MAX_HEAD_BAR_ENTS];
static int cg_numBlockPointBarEnts = 0;
static int cg_blockPointBarEnts[MAX_HEAD_BAR_ENTS];

// where the name goes for each character this frame: just above its top bar (CG_DrawOverheadBars)
static float cg_overheadTop[MAX_GENTITIES];
static float cg_overheadAlpha[MAX_GENTITIES];
static int cg_overheadTime[MAX_GENTITIES];

// a player or NPC that gets bars: not me, alive, not an object
static qboolean CG_HeadBarEnt(const centity_t* cent)
{
	if (cent->currentState.number == cg.snap->ps.clientNum
		|| cent->currentState.eType != ET_PLAYER && cent->currentState.eType != ET_NPC
		|| cent->currentState.eFlags & EF_DEAD
		|| cent->currentState.health < 1
		|| cent->currentState.NPC_class == CLASS_OBJECT)
	{
		return qfalse;
	}
	return qtrue;
}
#endif

// the anchor above cent's head on screen, and the scale for that distance: 1 up close, easing down to 0.75 by 256
// units from the view (a gentle shrink, the bars keep about the same size on screen)
static qboolean CG_OverheadAnchor(const centity_t* cent, float* x, float* y, float* scale)
{
	vec3_t pos = { 0 };
#ifdef SP_GAME
	VectorCopy(cent->lerpOrigin, pos);
	pos[2] += cent->gent->maxs[2] + OVERHEAD_HEAD_GAP;
#else
	float top = DEFAULT_MAXS_2;

	if (cent->currentState.solid && cent->currentState.solid != SOLID_BMODEL)
	{
		top = (float)(((cent->currentState.solid >> 16) & 255) - 32);
	}
	VectorCopy(cent->lerpOrigin, pos);
	pos[2] += top + OVERHEAD_HEAD_GAP;
#endif
	if (!CG_WorldCoordToScreenCoordFloat(pos, x, y))
	{
		return qfalse;
	}
	float t = (Distance(cent->lerpOrigin, cg.refdef.vieworg) - 64.0f) / (256.0f - 64.0f);
	t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
	*scale = 1.0f - 0.25f * t * t * (3.0f - 2.0f * t);
	return qtrue;
}

// 1, fading to 0 over the last fifth of range
static float CG_OverheadFade(const float dist, const float range)
{
	const float a = (range - dist) / (range * 0.2f);
	return a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
}

#ifdef SP_GAME
// where the name goes for each character this frame: just above its top bar (CG_DrawOverheadBars)
static float cg_overheadTop[MAX_GENTITIES];
static float cg_overheadAlpha[MAX_GENTITIES];
static int cg_overheadTime[MAX_GENTITIES];

static void CG_DrawOverheadBar(const float cx, const float y, const float w, const float h, const float frac,
	const vec4_t color, const float alpha)
{
#else
static void CG_DrawOverheadBar(const float cx, const float y, const float w, const float h, const float frac,
	const float* color, const float alpha)
{
#endif
	const float x = cx - w / 2.0f;
	const vec4_t white = { 1.0f, 1.0f, 1.0f, alpha };
	cgi_R_SetColor(white);
	cgi_R_DrawStretchPic(x, y, w, h, 0.0f, OVERHEAD_BAR_T0, 1.0f, OVERHEAD_BAR_T1, cgs.media.npcBarBack);
	if (frac > 0.0f)
	{
		const float s = OVERHEAD_BAR_S0 + (frac > 1.0f ? 1.0f : frac) * (OVERHEAD_BAR_S1 - OVERHEAD_BAR_S0);
		const vec4_t fill = { color[0], color[1], color[2], color[3] * alpha };
		cgi_R_SetColor(fill);
		cgi_R_DrawStretchPic(x, y, w * s, h, 0.0f, OVERHEAD_BAR_T0, s, OVERHEAD_BAR_T1, cgs.media.npcBarFill);
	}
	cgi_R_SetColor(white);
	cgi_R_DrawStretchPic(x, y, w, h, 0.0f, OVERHEAD_BAR_T0, 1.0f, OVERHEAD_BAR_T1, cgs.media.npcBarFrame);
	cgi_R_SetColor(NULL);
}

#ifdef SP_GAME
// the checks every bar shares: a living character that isn't the player or an object
static qboolean CG_OverheadBarAllowed(const centity_t* cent)
{
	if (!cent || !cent->gent || !cent->gent->client || cent->gent->health < 1)
	{
		return qfalse;
	}
	if (cent->gent->s.number == 0 || G_ControlledByPlayer(cent->gent))
	{
		return qfalse;
	}
	if (PM_DeathCinAnim(cent->gent->client->ps.legsAnim))
	{
		return qfalse;
	}
	if (cent->gent->client->NPC_class == CLASS_OBJECT)
	{
		return qfalse;
	}
	return qtrue;
}

constexpr auto MAX_BLOCKPOINT_BAR_ENTS = 32;
int cg_numBlockPointBarEnts = 0;
int cg_BlockPointBarEnts[MAX_BLOCKPOINT_BAR_ENTS];

constexpr auto MAX_HEALTH_BAR_ENTS = 32;
int cg_numHealthBarEnts = 0;
int cg_healthBarEnts[MAX_HEALTH_BAR_ENTS];
#endif

static qboolean CG_InBarList(const int* list, const int count, const int entNum)
{
	for (int i = 0; i < count; i++)
	{
		if (list[i] == entNum)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// all the overhead bars that are on, for each character in the bar lists
static void CG_DrawOverheadBars(const qboolean drawHealth, const qboolean drawBlock, const qboolean drawFatigue)
{
	static const vec4_t healthColor = { 1.0f, 0.0f, 0.0f, 0.9f };
	static const vec4_t blockColor = { 1.0f, 0.0f, 1.0f, 0.9f };
	static const vec4_t fatigueColor = { 0.8f, 0.8f, 0.8f, 0.9f };
	const int healthCount = drawHealth ? cg_numHealthBarEnts : 0;
	const int blockCount = drawBlock || drawFatigue ? cg_numBlockPointBarEnts : 0;

	for (int l = 0; l < 2; l++)
	{
#ifdef SP_GAME
		const int* list = l ? cg_BlockPointBarEnts : cg_healthBarEnts;
#else
		const int* list = l ? cg_blockPointBarEnts : cg_healthBarEnts;
#endif
		const int count = l ? blockCount : healthCount;
		for (int i = 0; i < count; i++)
		{
			const int num = list[i];
			const centity_t* cent = &cg_entities[num];
			// once per character: skip it if an earlier list has it
#ifdef SP_GAME
			if (CG_InBarList(list, i, num) || l && CG_InBarList(cg_healthBarEnts, healthCount, num)
				|| !CG_OverheadBarAllowed(cent))
			{
#else
			if (CG_InBarList(list, i, num) || l && CG_InBarList(cg_healthBarEnts, healthCount, num) || !CG_HeadBarEnt(cent))
			{
#endif
				continue;
			}

			float frac[3] = { 0.0f, 0.0f, 0.0f };
			const float* colors[3] = { NULL, NULL, NULL };
			int bars = 0;
#ifdef SP_GAME
			if (CG_InBarList(cg_BlockPointBarEnts, blockCount, num) && cent->currentState.weapon == WP_SABER)
			{
				if (drawBlock && cent->gent->client->ps.blockPoints > 0)
				{
					frac[bars] = static_cast<float>(cent->gent->client->ps.blockPoints) / static_cast<float>(BLOCK_POINTS_MAX);
#else
			if (CG_InBarList(cg_blockPointBarEnts, blockCount, num) && cent->currentState.weapon == WP_SABER)
			{
				if (drawBlock && cent->currentState.blockPoints > 0)
				{
					frac[bars] = (float)cent->currentState.blockPoints / (float)BLOCK_POINTS_MAX;
#endif
					colors[bars++] = blockColor;
				}
				if (drawFatigue)
				{	// stamina left: the fatigue chain count against the most it gets
#ifdef SP_GAME
					frac[bars] = 1.0f - static_cast<float>(cent->gent->client->ps.saberFatigueChainCount) / MISHAPLEVEL_MAX;
					colors[bars++] = fatigueColor;
				}
			}
			if (CG_InBarList(cg_healthBarEnts, healthCount, num) && cent->gent->max_health > 0)
			{
				frac[bars] = static_cast<float>(cent->gent->health) / static_cast<float>(cent->gent->max_health);
#else
					frac[bars] = 1.0f - (float)cent->currentState.userInt2 / (float)MISHAPLEVEL_MAX;
					colors[bars++] = fatigueColor;
				}
			}
			if (CG_InBarList(cg_healthBarEnts, healthCount, num) && cent->currentState.maxhealth > 0)
			{
				frac[bars] = (float)cent->currentState.health / (float)cent->currentState.maxhealth;
#endif
				colors[bars++] = healthColor;
			}

			float x = 0, y = 0, scale = 0;
			if (!bars || !CG_OverheadAnchor(cent, &x, &y, &scale))
			{
				continue;
			}
#ifdef SP_GAME
			const float alpha = CG_OverheadFade(Distance(cent->lerpOrigin, g_entities[0].client->renderInfo.eyePoint),
				HEALTHBARRANGE);
#else
			const float alpha = CG_OverheadFade(Distance(cent->lerpOrigin, cg.predictedPlayerState.origin), HEAD_BAR_RANGE);
#endif
			if (alpha <= 0.0f)
			{
				continue;
			}
			const float w = OVERHEAD_BAR_WIDTH * scale;
			const float h = OVERHEAD_BAR_HEIGHT * scale;
			for (int b = 0; b < bars; b++)
			{	// bottom up, frame to frame
				y -= h;
				CG_DrawOverheadBar(x, y, w, h, frac[b] < 0.0f ? 0.0f : frac[b], colors[b], alpha);
			}
			cg_overheadTop[num] = y;
			cg_overheadAlpha[num] = alpha;
			cg_overheadTime[num] = cg.time;
		}
	}
}

// the crosshair name over cent's head, with the bars' anchor, scale and fade, just above its top bar this frame
#ifdef SP_GAME
static void CG_DrawOverheadName(const centity_t* cent, const char* name, const vec4_t color)
{
	float x = 0, y = 0, scale = 0;
	if (!cent || !cent->gent || !name || !name[0] || !CG_OverheadAnchor(cent, &x, &y, &scale))
	{
#else
static void CG_DrawOverheadName(const centity_t* cent, const char* name, const float* color)
{
	float x = 0, y = 0, scale = 0;
	if (!cent || !name || !name[0] || !CG_OverheadAnchor(cent, &x, &y, &scale))
	{
#endif
		return;
	}
	const int num = cent->currentState.number;
	float alpha = CG_OverheadFade(Distance(cent->lerpOrigin, cg.refdef.vieworg), 256.0f);
	if (cg_overheadTime[num] == cg.time)
	{
		y = cg_overheadTop[num];
		alpha = cg_overheadAlpha[num];
	}
	if (alpha <= 0.0f)
	{
		return;
	}
	const float fontScale = OVERHEAD_NAME_SCALE * scale;
#ifdef SP_GAME
	const float w = static_cast<float>(cgi_R_Font_StrLenPixels(name, cgs.media.qhFontMedium, fontScale));
	const float h = static_cast<float>(cgi_R_Font_HeightPixels(cgs.media.qhFontMedium, fontScale));
#else
	const float w = (float)trap->R_Font_StrLenPixels(name, cgDC.Assets.qhMediumFont, fontScale);
	const float h = (float)trap->R_Font_HeightPixels(cgDC.Assets.qhMediumFont, fontScale);
#endif
	const vec4_t c = { color[0], color[1], color[2], color[3] * alpha };
	// the font takes whole virtual units: round, don't truncate
#ifdef SP_GAME
	cgi_R_Font_DrawString(static_cast<int>(floorf(x - w / 2.0f + 0.5f)), static_cast<int>(floorf(y - h - scale + 0.5f)),
		name, c, cgs.media.qhFontMedium, -1, fontScale);
}
#else
	trap->R_Font_DrawString((int)floorf(x - w / 2.0f + 0.5f), (int)floorf(y - h - scale + 0.5f), name, c,
		cgDC.Assets.qhMediumFont, -1, fontScale);
}

static qboolean CG_HeadBarInRange(const int entNum)
{
	return entNum >= 0 && entNum < MAX_GENTITIES
		&& DistanceSquared(cg_entities[entNum].lerpOrigin, cg.predictedPlayerState.origin) < HEAD_BAR_RANGE * HEAD_BAR_RANGE
		? qtrue : qfalse;
}
#endif

void CG_AddBlockPointBarEnt(const int entNum)
{
#ifdef SP_GAME
	if (cg_numBlockPointBarEnts >= MAX_BLOCKPOINT_BAR_ENTS)
	{
		return;
	}

	if (DistanceSquared(cg_entities[entNum].lerpOrigin, g_entities[0].client->renderInfo.eyePoint) <
		BLOCKPOINT_BAR_RANGE * BLOCKPOINT_BAR_RANGE)
	{
		cg_BlockPointBarEnts[cg_numBlockPointBarEnts++] = entNum;
	}
}

void CG_ClearBlockPointBarEnts()
{
	if (cg_numBlockPointBarEnts)
	{
		cg_numBlockPointBarEnts = 0;
		memset(&cg_BlockPointBarEnts, 0, MAX_BLOCKPOINT_BAR_ENTS);
	}
}

void CG_AddHealthBarEnt(const int entNum)
{
	if (cg_numHealthBarEnts >= MAX_HEALTH_BAR_ENTS)
	{
		return;
	}

	if (DistanceSquared(cg_entities[entNum].lerpOrigin, g_entities[0].client->renderInfo.eyePoint) < HEALTHBARRANGE *
		HEALTHBARRANGE)
	{
#else
	if (cg_numBlockPointBarEnts < MAX_HEAD_BAR_ENTS && CG_HeadBarInRange(entNum))
	{
		cg_blockPointBarEnts[cg_numBlockPointBarEnts++] = entNum;
	}
}

void CG_AddHealthBarEnt(const int entNum)
{
	if (cg_numHealthBarEnts < MAX_HEAD_BAR_ENTS && CG_HeadBarInRange(entNum))
	{
#endif
		cg_healthBarEnts[cg_numHealthBarEnts++] = entNum;
	}
}

#ifdef SP_GAME
void CG_ClearHealthBarEnts()
{
	if (cg_numHealthBarEnts)
	{
		cg_numHealthBarEnts = 0;
		memset(&cg_healthBarEnts, 0, MAX_HEALTH_BAR_ENTS);
	}
}

/*
================================================================================

CROSSHAIR

================================================================================
*/

extern Vehicle_t* G_IsRidingVehicle(const gentity_t* ent);

// The ship the player is flying, if he sits hidden inside one: its guns are what the crosshair is for then.
static const Vehicle_t* CG_PlayerInsideVehicle()
{
	if (cg_entities[0].gent && cg_entities[0].currentState.eFlags & EF_NODRAW)
	{
		return G_IsRidingVehicle(cg_entities[0].gent);
	}
	//(2026-12-14) a pilot driving a swoop in the open, with no gun in hand: its guns are aimed then
	if (cg_entities[0].gent && cg.snap && cg.snap->ps.weapon == WP_NONE)
	{
		const Vehicle_t* p_veh = G_IsRidingVehicle(cg_entities[0].gent);
		if (p_veh && p_veh->m_pPilot == cg_entities[0].gent && p_veh->m_pParentEntity && p_veh->m_pVehicleInfo
			&& p_veh->m_pVehicleInfo->weapon[0].ID > VEH_WEAPON_BASE)
		{
			return p_veh;
		}
	}
	return nullptr;
}

/*
=================
CG_DrawCrosshair
=================
*/
// SS_BLASTER (Jace 2026-10-31): the adaptive crosshair shows while the left hand pistol is aimed - walk + dash held
// (a shot about to go, or charging; game/wp_saber.cpp) or a shot's arm still out
extern qboolean WP_SaberBlasterAiming(const gentity_t* ent);
static qboolean CG_SaberBlasterAiming()
{
	const gentity_t* player = cg_entities[0].gent;

	if (!player || !player->client)
	{
		return qfalse;
	}
	const playerState_t* ps = &player->client->ps;
	if (ps->weapon != WP_SABER || ps->saberAnimLevel != SS_BLASTER)
	{
		return qfalse;
	}
	if (WP_SaberBlasterAiming(player))
	{
#else
void CG_ClearHeadBarEnts(void)
{
	cg_numHealthBarEnts = 0;
	cg_numBlockPointBarEnts = 0;
}

/*
=================
CG_DrawCrosshair
=================
*/

float cg_crosshairPrevPosX = 0;
float cg_crosshairPrevPosY = 0;
#define CRAZY_CROSSHAIR_MAX_ERROR_X	(100.0f*640.0f/480.0f)
#define CRAZY_CROSSHAIR_MAX_ERROR_Y	(100.0f)

static void CG_LerpCrosshairPos(float* x, float* y)
{
	if (cg_crosshairPrevPosX)
	{
		//blend from old pos
		float max_move = 30.0f * ((float)cg.frametime / 500.0f) * 640.0f / 480.0f;
		const float x_diff = *x - cg_crosshairPrevPosX;
		if (fabs(x_diff) > CRAZY_CROSSHAIR_MAX_ERROR_X)
		{
			max_move = CRAZY_CROSSHAIR_MAX_ERROR_X;
		}
		if (x_diff > max_move)
		{
			*x = cg_crosshairPrevPosX + max_move;
		}
		else if (x_diff < -max_move)
		{
			*x = cg_crosshairPrevPosX - max_move;
		}
	}
	cg_crosshairPrevPosX = *x;

	if (cg_crosshairPrevPosY)
	{
		//blend from old pos
		float max_move = 30.0f * ((float)cg.frametime / 500.0f);
		const float y_diff = *y - cg_crosshairPrevPosY;
		if (fabs(y_diff) > CRAZY_CROSSHAIR_MAX_ERROR_Y)
		{
			max_move = CRAZY_CROSSHAIR_MAX_ERROR_X;
		}
		if (y_diff > max_move)
		{
			*y = cg_crosshairPrevPosY + max_move;
		}
		else if (y_diff < -max_move)
		{
			*y = cg_crosshairPrevPosY - max_move;
		}
	}
	cg_crosshairPrevPosY = *y;
}

vec3_t cg_crosshairPos = { 0, 0, 0 };
extern qboolean in_camera;

/*
=====================
Saber block target lock (g_saberTargetLock, 2026-11-15, off by default)

While the player holds block with a saber, the view turns smoothly (yaw only, pitch stays free) towards the enemy
nearest the crosshair: inside a 20 degree cone and 256 units of the camera (where the crosshair names show), in sight, alive, not a team mate, ally NPC or neutral.
Releasing block frees it. The lock breaks on the target's death, 750 ms out of sight, past 272 units from the camera, or a fast turn
of the player's own (mouse or stick, 40 degrees in 250 ms); 300 ms after such a flick the enemy nearest the
crosshair is taken again, so a flick switches targets. Turning away from the target (stick held against the lock) stops the pull at once and lets go after 1 s; that target is not taken again until block is released. No lock in cutscenes, saberlocks, vehicles, on an emplaced
gun or while following someone, and no turning while sprinting. It only aims (client side, through the engine's
forced view yaw, which keeps the frame's own mouse turn on top since this change): no block, parry or block point
rule changes. The crosshair turns red and red brackets are drawn around it. Same rules as SP g_active.cpp.
=====================
*/
int cg_saberTargetLockEnt = ENTITYNUM_NONE;

#define TARGETLOCK_RANGE		256.0f	// from the camera: as far as the crosshair names show
#define TARGETLOCK_BREAK_RANGE	272.0f	// from the camera (the brackets have faded out at 256, as the names)
#define TARGETLOCK_CONE			20.0f	// degrees off the crosshair
#define TARGETLOCK_TURN_RATE	10.0f	// per second: about 63% of the angle left is turned in 100 ms
#define TARGETLOCK_MAX_TURN		540.0f	// degrees per second
#define TARGETLOCK_DEADZONE		1.5f	// degrees: the pull fades in over this many degrees (a hard edge pulsed)
#define TARGETLOCK_FLICK		40.0f	// degrees of the player's own turning...
#define TARGETLOCK_FLICK_MS		250		// ...inside this time breaks the lock
#define TARGETLOCK_LOS_MS		750
#define TARGETLOCK_RETRY_MS		300
#define TARGETLOCK_TURNAWAY_RATE	15.0f	// degrees a second of the player's own turn away from the target...
#define TARGETLOCK_TURNAWAY_MS	1000	// ...this long lets the lock go (DH: holding the stick against it shook the view)
#define TARGETLOCK_TURNAWAY_GRACE	150	// input gaps shorter than this still count as turning away
#define TARGETLOCK_AIM_SMOOTH	12.0f	// per second: the aim point follows the target smoothly (DH: a target moving sideways shook)

static void CG_TargetLockCenter(const centity_t* cent, vec3_t center)
{
	VectorCopy(cent->lerpOrigin, center);
	center[2] += 8.0f;
}

// The one rule for an NPC in every target lock (saber, vehicle, gun; 2026-12-17), as the crosshair's red: only an
// enemy of mine - never an ally (my side, or my NPC: a seeker, a Force Projection copy), never a neutral. In a mission
// played on the dark side everyone but the neutrals is after the players (the radar's and crosshair's red).
static qboolean CG_TargetLockNPCEnemy(const centity_t* cent)
{
	const int me = cg.snap->ps.clientNum;
	const int team = cent->currentState.teamowner;
	const int pl_team = cgs.gametype == GT_SIEGE ? cg.predictedPlayerState.persistant[PERS_TEAM] : CG_MissionSide();

	if (cent->currentState.eType != ET_NPC || cent->currentState.owner == me)
	{
		return qfalse;
	}
	if (cgs.gametype != GT_SIEGE && team == NPCTEAM_NEUTRAL)
	{
		//neutral
		return qfalse;
	}
	if (cg_missionDarkSide && cgs.gametype == GT_SINGLE_PLAYER)
	{
		//evil players: everyone else is after them
		return qtrue;
	}
	if (team == pl_team)
	{
		//ally
		return qfalse;
	}
	return qtrue;
}

static qboolean CG_TargetLockValid(const int num)
{
	const int me = cg.snap->ps.clientNum;

	if (num < 0 || num >= ENTITYNUM_WORLD || num == me)
	{
		return qfalse;
	}

	const centity_t* cent = &cg_entities[num];

	if (!cent->currentValid)
	{
		return qfalse;
	}
	if (cent->currentState.eFlags & (EF_DEAD | EF_NODRAW))
	{
		return qfalse;
	}

	if (cent->currentState.eType == ET_PLAYER && num < MAX_CLIENTS)
	{
		const clientInfo_t* ci = &cgs.clientinfo[num];

		if (!ci->infoValid || ci->team == TEAM_SPECTATOR)
		{
			return qfalse;
		}
		if (cgs.gametype >= GT_TEAM && ci->team == cg.predictedPlayerState.persistant[PERS_TEAM])
		{
			//team mate
			return qfalse;
		}
		if (cgs.gametype == GT_SINGLE_PLAYER)
		{
			//missions (2026-12-12: enemies only): every player and bot is a team mate
			return qfalse;
		}
		if (cgs.gametype == GT_POWERDUEL && me >= 0 && me < MAX_CLIENTS && ci->duelTeam == cgs.clientinfo[me].duelTeam)
		{
			//power duel partner
			return qfalse;
		}
		return qtrue;
	}

	if (cent->currentState.eType == ET_NPC)
	{
		if (cent->currentState.NPC_class == CLASS_VEHICLE)
		{
			return qfalse;
		}
		return CG_TargetLockNPCEnemy(cent);
	}
	return qfalse;
}

static qboolean CG_TargetLockLOS(const vec3_t eye, const int num, const vec3_t center)
{
	trace_t tr = { 0 };
	CG_Trace(&tr, eye, NULL, NULL, center, cg.snap->ps.clientNum, CONTENTS_SOLID | CONTENTS_TERRAIN);
	return tr.fraction >= 1.0f || tr.entityNum == num ? qtrue : qfalse;
}

static int CG_TargetLockAcquire(const vec3_t eye, const int skip)
{
	vec3_t forward = { 0 };
	const float min_dot = cos(DEG2RAD(TARGETLOCK_CONE));
	float best_dot = min_dot;
	int best = ENTITYNUM_NONE;

	AngleVectors(cg.predictedPlayerState.viewangles, forward, NULL, NULL);

	for (int i = 0; i < cg.snap->numEntities; i++)
	{
		const int num = cg.snap->entities[i].number;
		vec3_t center = { 0 }, dir = { 0 };

		if (!CG_TargetLockValid(num) || num == skip)
		{
			continue;
		}
		CG_TargetLockCenter(&cg_entities[num], center);
		if (Distance(cg.refdef.vieworg, center) > TARGETLOCK_RANGE)
		{
			continue;
		}
		VectorSubtract(center, eye, dir);
		if (VectorNormalize(dir) < 1.0f)
		{
			continue;
		}
		const float dot = DotProduct(dir, forward);
		if (dot < best_dot)
		{
			continue;
		}
		if (!CG_TargetLockLOS(eye, num, center))
		{
			continue;
		}
		best = num;
		best_dot = dot;
	}
	return best;
}

void CG_SaberTargetLock(void)
{
	static float last_yaw = 0.0f;
	static float last_step = 0.0f;
	static int flick_start = 0;
	static float flick_sum = 0.0f;
	static int lost_los_time = 0;
	static int retry_time = 0;
	static int turn_away_ms = 0;
	static int turn_away_last = 0;
	static int turn_away_skip = ENTITYNUM_NONE; // let go by turning away: not taken again until block is released
	static float smooth_yaw = 0.0f;
	static int smooth_ent = ENTITYNUM_NONE;

	const playerState_t* ps = &cg.predictedPlayerState;
	usercmd_t cmd = { 0 };

	memset(&cmd, 0, sizeof cmd);
	trap->GetUserCmd(trap->GetCurrentCmdNumber(), &cmd);

	//the player's own turn since last frame: the yaw change less the lock's own step
	const float own_turn = AngleSubtract(ps->viewangles[YAW], last_yaw) - last_step;
	last_yaw = ps->viewangles[YAW];
	last_step = 0.0f;

	const qboolean want = g_saberTargetLock.integer
		&& !cg.demoPlayback
		&& !(cg.snap->ps.pm_flags & PMF_FOLLOW)
		&& ps->persistant[PERS_TEAM] != TEAM_SPECTATOR
		&& ps->pm_type == PM_NORMAL
		&& ps->stats[STAT_HEALTH] > 0
		&& ps->weapon == WP_SABER
		&& ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK
		&& cmd.buttons & BUTTON_BLOCK
		&& !in_camera
		&& ps->saberLockTime < cg.time
		&& !(ps->communicatingflags & 1 << CF_SABERLOCKING)
		&& !ps->m_iVehicleNum
		&& !ps->emplacedIndex
		? qtrue : qfalse;

	if (!want)
	{
		cg_saberTargetLockEnt = ENTITYNUM_NONE;
		retry_time = 0;
		flick_sum = 0.0f;
		turn_away_ms = 0;
		turn_away_skip = ENTITYNUM_NONE;
		smooth_ent = ENTITYNUM_NONE;
		return;
	}

	vec3_t eye = { 0 }, center = { 0 };
	VectorCopy(ps->origin, eye);
	eye[2] += ps->viewheight;

	if (cg_saberTargetLockEnt != ENTITYNUM_NONE)
	{
		//a fast turn of the player's own breaks the lock
		if (cg.time - flick_start > TARGETLOCK_FLICK_MS)
		{
			flick_start = cg.time;
			flick_sum = 0.0f;
		}
		flick_sum += own_turn;

		qboolean keep = CG_TargetLockValid(cg_saberTargetLockEnt);

		if (keep)
		{
			CG_TargetLockCenter(&cg_entities[cg_saberTargetLockEnt], center);
			if (Distance(cg.refdef.vieworg, center) > TARGETLOCK_BREAK_RANGE)
			{
				keep = qfalse;
			}
			else if (!CG_TargetLockLOS(eye, cg_saberTargetLockEnt, center))
			{
				if (!lost_los_time)
				{
					lost_los_time = cg.time;
				}
				else if (cg.time - lost_los_time > TARGETLOCK_LOS_MS)
				{
					keep = qfalse;
				}
			}
			else
			{
				lost_los_time = 0;
			}
		}

		if (fabs(flick_sum) > TARGETLOCK_FLICK)
		{
			keep = qfalse;
			retry_time = cg.time + TARGETLOCK_RETRY_MS;
		}

		if (!keep)
		{
			cg_saberTargetLockEnt = ENTITYNUM_NONE;
		}
	}

	if (cg_saberTargetLockEnt == ENTITYNUM_NONE && cg.time >= retry_time)
	{
		cg_saberTargetLockEnt = CG_TargetLockAcquire(eye, turn_away_skip);
		if (cg_saberTargetLockEnt != ENTITYNUM_NONE)
		{
			lost_los_time = 0;
			flick_start = cg.time;
			flick_sum = 0.0f;
		}
	}

	if (cg_saberTargetLockEnt == ENTITYNUM_NONE || ps->PlayerEffectFlags & 1 << PEF_SPRINTING || cg.frametime <= 0)
	{
		return;
	}

	//turn smoothly towards it: a smoothed aim point, so a target moving sideways is followed without shaking
	vec3_t dir = { 0 }, angles = { 0 };
	CG_TargetLockCenter(&cg_entities[cg_saberTargetLockEnt], center);
	VectorSubtract(center, eye, dir);
	const float aim_yaw = vectoyaw(dir);
	if (smooth_ent != cg_saberTargetLockEnt)
	{
		smooth_ent = cg_saberTargetLockEnt;
		smooth_yaw = aim_yaw;
	}
	else
	{
		smooth_yaw = AngleNormalize360(smooth_yaw + AngleSubtract(aim_yaw, smooth_yaw) * (1.0f - exp(-TARGETLOCK_AIM_SMOOTH * (cg.frametime > 100 ? 100 : cg.frametime) * 0.001f)));
	}
	const float diff = AngleSubtract(smooth_yaw, ps->viewangles[YAW]);

	// the player turning away from the target: no pull while he does (pulling against the stick shook the view), and
	// after TARGETLOCK_TURNAWAY_MS the lock lets go of this target until block is released
	const float own_rate = fabs(own_turn) * 1000.0f / cg.frametime;
	if (fabs(diff) > TARGETLOCK_DEADZONE && own_turn * diff < 0.0f && own_rate > TARGETLOCK_TURNAWAY_RATE)
	{
		if (!turn_away_ms)
		{
			turn_away_ms = cg.time; // when the turning away started
		}
		turn_away_last = cg.time;
	}
	else if (cg.time - turn_away_last > TARGETLOCK_TURNAWAY_GRACE)
	{
		turn_away_ms = 0;
	}
	if (turn_away_ms > 0)
	{
		if (cg.time - turn_away_ms > TARGETLOCK_TURNAWAY_MS)
		{
			turn_away_skip = cg_saberTargetLockEnt;
			cg_saberTargetLockEnt = ENTITYNUM_NONE;
			turn_away_ms = 0;
		}
		return;
	}

	{
		const float secs = (cg.frametime > 100 ? 100 : cg.frametime) * 0.001f;
		float step = diff * (1.0f - exp(-TARGETLOCK_TURN_RATE * secs));
		const float max_step = TARGETLOCK_MAX_TURN * secs;
		if (step > max_step)
		{
			step = max_step;
		}
		else if (step < -max_step)
		{
			step = -max_step;
		}
		// soft dead zone: the pull fades in over the first TARGETLOCK_DEADZONE degrees instead of switching on and off
		float weight = fabs(diff) / TARGETLOCK_DEADZONE;
		weight = weight > 1.0f ? 1.0f : weight;
		step *= weight * weight * (3.0f - 2.0f * weight);
		VectorCopy(ps->viewangles, angles);
		angles[YAW] = AngleNormalize360(angles[YAW] + step);
		trap->SetClientForceAngle(cg.time + 1000, angles);
		last_step = step;
	}
}

/*
=====================
Vehicle target lock (g_vehicleTargetLock, 2026-12-12, off by default)

Piloting any vehicle with a weapon (speeder, swoop, fighter, walker, animal...), holding block steers it gently towards
the enemy nearest the crosshair: inside a 25 degree cone and 3000 units of the pilot, in sight, alive, not a team mate,
ally NPC or neutral (a vehicle counts when an enemy pilots it; a rider is left to his vehicle). The pull turns the view -
the vehicle follows the view - in yaw, and in pitch for a fighter, at most 60 degrees a second, so the pilot can always
steer away: turning away stops the pull at once and lets go of that target after 1 s, a fast turn (40 degrees in
250 ms) switches targets. The lock breaks on the target's death, 750 ms out of sight, or past 3300 units. A new lock
plays the lock alarm; brackets around the crosshair show it and the crosshair turns red. Client side, as the saber
lock: it only steers - weapons, damage and the homing missiles' own lock are unchanged. Same rules as SP g_active.cpp.
=====================
*/
int cg_vehicleTargetLockEnt = ENTITYNUM_NONE;

#define VEHLOCK_RANGE		6000.0f	// from the pilot's eye (2026-12-12: 3000 was far too short)
#define VEHLOCK_BREAK_RANGE	6600.0f
#define VEHLOCK_RANGE_FIGHTER	32000.0f	// fighters fight much further out (2026-12-12, Jace: 8000 far too short)
#define VEHLOCK_BREAK_FIGHTER	35000.0f
#define VEHLOCK_CONE		25.0f	// degrees off the crosshair
#define VEHLOCK_TURN_RATE	3.0f	// per second (the saber lock: 10): a gentle pull
#define VEHLOCK_MAX_TURN	60.0f	// degrees per second
#define VEHLOCK_DEADZONE	2.0f	// degrees: the pull fades in over this many degrees
#define VEHLOCK_SOUND		"sound/vehicles/common/lockalarm3.mp3"

// the vehicle I pilot, when it has a weapon
static const centity_t* CG_VehicleLockRide(void)
{
	const playerState_t* ps = &cg.predictedPlayerState;
	const centity_t* veh = NULL;

	if (!ps->m_iVehicleNum || ps->m_iVehicleNum >= ENTITYNUM_WORLD)
	{
		return NULL;
	}
	veh = &cg_entities[ps->m_iVehicleNum];
	if (!veh->m_pVehicle || !veh->m_pVehicle->m_pVehicleInfo || veh->currentState.owner != ps->clientNum)
	{
		return NULL;
	}
	if (veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID <= VEH_WEAPON_BASE
		&& veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID <= VEH_WEAPON_BASE)
	{
		//no weapon
		return NULL;
	}
	return veh;
}

// is num (a player, bot or NPC - drawn or not, a pilot inside his ship is not) an enemy of mine?
static qboolean CG_VehicleLockEnemy(const int num, const centity_t* fallback)
{
	const int me = cg.snap->ps.clientNum;
	const centity_t* cent = NULL;

	if (num < 0 || num >= ENTITYNUM_WORLD || num == me)
	{
		return qfalse;
	}
	if (num < MAX_CLIENTS)
	{
		const clientInfo_t* ci = &cgs.clientinfo[num];

		if (!ci->infoValid || ci->team == TEAM_SPECTATOR)
		{
			return qfalse;
		}
		if (cgs.gametype >= GT_TEAM && ci->team == cg.predictedPlayerState.persistant[PERS_TEAM])
		{
			//team mate
			return qfalse;
		}
		if (cgs.gametype == GT_SINGLE_PLAYER)
		{
			//missions: every player and bot is a team mate
			return qfalse;
		}
		if (cgs.gametype == GT_POWERDUEL && me >= 0 && me < MAX_CLIENTS && ci->duelTeam == cgs.clientinfo[me].duelTeam)
		{
			//power duel partner
			return qfalse;
		}
		return qtrue;
	}
	cent = &cg_entities[num];
	if (!cent->currentValid || cent->currentState.eType != ET_NPC)
	{
		cent = fallback; //an NPC pilot not in the snapshot: the vehicle's own team
	}
	if (cent && cent->currentState.eType == ET_NPC)
	{
		return CG_TargetLockNPCEnemy(cent); // the one enemy rule of all the target locks
	}
	return qfalse;
}

static qboolean CG_VehicleLockValid(const int num, const int my_veh)
{
	const centity_t* cent = NULL;

	if (num < 0 || num >= ENTITYNUM_WORLD || num == cg.snap->ps.clientNum || num == my_veh)
	{
		return qfalse;
	}
	cent = &cg_entities[num];
	if (!cent->currentValid || cent->currentState.eFlags & (EF_DEAD | EF_NODRAW))
	{
		return qfalse;
	}
	if (cent->currentState.eType == ET_NPC && cent->currentState.NPC_class == CLASS_VEHICLE)
	{
		//a vehicle, when an enemy pilots it
		const int pilot = cent->currentState.owner;

		if (pilot < 0 || pilot >= ENTITYNUM_WORLD)
		{
			//empty (the cgame only sets m_pPilot for player pilots, so the owner tells)
			return qfalse;
		}
		return CG_VehicleLockEnemy(pilot, cent);
	}
	if ((cent->currentState.eType == ET_PLAYER || cent->currentState.eType == ET_NPC) && cent->currentState.m_iVehicleNum)
	{
		//a rider: his vehicle is the target
		return qfalse;
	}
	return CG_TargetLockValid(num);
}

static qboolean CG_VehicleLockLOS(const vec3_t eye, const int num, const vec3_t center, const int my_veh)
{
	trace_t tr = { 0 };
	CG_Trace(&tr, eye, NULL, NULL, center, my_veh, CONTENTS_SOLID | CONTENTS_TERRAIN);
	return tr.fraction >= 1.0f || tr.entityNum == num ? qtrue : qfalse;
}

static int CG_VehicleLockAcquire(const vec3_t eye, const int skip, const int my_veh, const float range)
{
	vec3_t forward = { 0 };
	float best_dot = cos(DEG2RAD(VEHLOCK_CONE));
	int best = ENTITYNUM_NONE;

	AngleVectors(cg.predictedPlayerState.viewangles, forward, NULL, NULL);

	for (int i = 0; i < cg.snap->numEntities; i++)
	{
		const int num = cg.snap->entities[i].number;
		vec3_t center = { 0 }, dir = { 0 };

		if (num == skip || !CG_VehicleLockValid(num, my_veh))
		{
			continue;
		}
		CG_TargetLockCenter(&cg_entities[num], center);
		VectorSubtract(center, eye, dir);
		const float dist = VectorNormalize(dir);
		if (dist < 1.0f || dist > range)
		{
			continue;
		}
		const float dot = DotProduct(dir, forward);
		if (dot < best_dot || !CG_VehicleLockLOS(eye, num, center, my_veh))
		{
			continue;
		}
		best = num;
		best_dot = dot;
	}
	return best;
}

// one axis of the pull: a step towards diff (degrees)
static float CG_VehicleLockStep(const float diff, const float secs)
{
	float step = diff * (1.0f - exp(-VEHLOCK_TURN_RATE * secs));
	const float max_step = VEHLOCK_MAX_TURN * secs;
	float weight = fabs(diff) / VEHLOCK_DEADZONE;

	if (step > max_step)
	{
		step = max_step;
	}
	else if (step < -max_step)
	{
		step = -max_step;
	}
	weight = weight > 1.0f ? 1.0f : weight;
	return step * weight * weight * (3.0f - 2.0f * weight);
}

void CG_VehicleTargetLock(void)
{
	static float last_yaw = 0.0f;
	static float last_pitch = 0.0f;
	static float last_step = 0.0f;
	static float last_pitch_step = 0.0f;
	static int flick_start = 0;
	static float flick_sum = 0.0f;
	static int lost_los_time = 0;
	static int retry_time = 0;
	static int turn_away_ms = 0;
	static int turn_away_last = 0;
	static int turn_away_skip = ENTITYNUM_NONE; // let go by turning away: not taken again until block is released
	static float smooth_yaw = 0.0f;
	static float smooth_pitch = 0.0f;
	static int smooth_ent = ENTITYNUM_NONE;
	static int sound_ent = ENTITYNUM_NONE;
	static sfxHandle_t lock_sound = 0;
	static int debug_time = 0;

	const playerState_t* ps = &cg.predictedPlayerState;
	const centity_t* veh = NULL;
	usercmd_t cmd = { 0 };

	memset(&cmd, 0, sizeof cmd);
	trap->GetUserCmd(trap->GetCurrentCmdNumber(), &cmd);

	//the pilot's own turn since last frame: the change less the lock's own step
	const float own_turn = AngleSubtract(ps->viewangles[YAW], last_yaw) - last_step;
	const float own_pitch = AngleSubtract(ps->viewangles[PITCH], last_pitch) - last_pitch_step;
	last_yaw = ps->viewangles[YAW];
	last_pitch = ps->viewangles[PITCH];
	last_step = last_pitch_step = 0.0f;

	if (g_vehicleTargetLock.integer
		&& !cg.demoPlayback
		&& !(cg.snap->ps.pm_flags & PMF_FOLLOW)
		&& ps->persistant[PERS_TEAM] != TEAM_SPECTATOR
		&& ps->stats[STAT_HEALTH] > 0
		&& cmd.buttons & BUTTON_BLOCK
		&& !in_camera)
	{
		veh = CG_VehicleLockRide();
	}

	if (g_vehicleTargetLock.integer > 1 && (cg.time >= debug_time || cg.time < debug_time - 1000))
	{
		//g_vehicleTargetLock 2: twice a second, why the lock is on or off
		const centity_t* rv = ps->m_iVehicleNum > 0 && ps->m_iVehicleNum < ENTITYNUM_WORLD ? &cg_entities[ps->m_iVehicleNum] : NULL;
		debug_time = cg.time + 500;
		Com_Printf("VEHLOCK block %d vehicle %d info %d pilot %d (me %d) weapons %d %d pilotok %d target %d\n",
			(cmd.buttons & BUTTON_BLOCK) != 0, ps->m_iVehicleNum, rv && rv->m_pVehicle && rv->m_pVehicle->m_pVehicleInfo ? 1 : 0,
			rv ? rv->currentState.owner : -1, ps->clientNum,
			rv && rv->m_pVehicle && rv->m_pVehicle->m_pVehicleInfo ? rv->m_pVehicle->m_pVehicleInfo->weapon[0].ID : -1,
			rv && rv->m_pVehicle && rv->m_pVehicle->m_pVehicleInfo ? rv->m_pVehicle->m_pVehicleInfo->weapon[1].ID : -1,
			veh != NULL, cg_vehicleTargetLockEnt);
	}

	if (!veh)
	{
		cg_vehicleTargetLockEnt = ENTITYNUM_NONE;
		retry_time = 0;
		flick_sum = 0.0f;
		turn_away_ms = 0;
		turn_away_skip = ENTITYNUM_NONE;
		smooth_ent = ENTITYNUM_NONE;
		sound_ent = ENTITYNUM_NONE;
		return;
	}

	const int my_veh = veh->currentState.number;
	const qboolean fighter = veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER ? qtrue : qfalse;
	const float range = fighter ? VEHLOCK_RANGE_FIGHTER : VEHLOCK_RANGE;
	const float break_range = fighter ? VEHLOCK_BREAK_FIGHTER : VEHLOCK_BREAK_RANGE;
	vec3_t eye = { 0 }, center = { 0 };
	VectorCopy(ps->origin, eye);
	eye[2] += ps->viewheight;

	if (cg_vehicleTargetLockEnt != ENTITYNUM_NONE)
	{
		//a fast turn of the pilot's own breaks the lock
		if (cg.time - flick_start > TARGETLOCK_FLICK_MS)
		{
			flick_start = cg.time;
			flick_sum = 0.0f;
		}
		flick_sum += fighter ? fabs(own_turn) + fabs(own_pitch) : own_turn;

		qboolean keep = CG_VehicleLockValid(cg_vehicleTargetLockEnt, my_veh);

		if (keep)
		{
			CG_TargetLockCenter(&cg_entities[cg_vehicleTargetLockEnt], center);
			if (Distance(eye, center) > break_range)
			{
				keep = qfalse;
			}
			else if (!CG_VehicleLockLOS(eye, cg_vehicleTargetLockEnt, center, my_veh))
			{
				if (!lost_los_time)
				{
					lost_los_time = cg.time;
				}
				else if (cg.time - lost_los_time > TARGETLOCK_LOS_MS)
				{
					keep = qfalse;
				}
			}
			else
			{
				lost_los_time = 0;
			}
		}

		if (fabs(flick_sum) > TARGETLOCK_FLICK)
		{
			keep = qfalse;
			retry_time = cg.time + TARGETLOCK_RETRY_MS;
		}

		if (!keep)
		{
			cg_vehicleTargetLockEnt = ENTITYNUM_NONE;
		}
	}

	if (cg_vehicleTargetLockEnt == ENTITYNUM_NONE && cg.time >= retry_time)
	{
		cg_vehicleTargetLockEnt = CG_VehicleLockAcquire(eye, turn_away_skip, my_veh, range);
		if (cg_vehicleTargetLockEnt != ENTITYNUM_NONE)
		{
			lost_los_time = 0;
			flick_start = cg.time;
			flick_sum = 0.0f;
			if (sound_ent != cg_vehicleTargetLockEnt)
			{
				//locked on: the lock alarm
				sound_ent = cg_vehicleTargetLockEnt;
				if (!lock_sound)
				{
					lock_sound = trap->S_RegisterSound(VEHLOCK_SOUND);
				}
				if (lock_sound)
				{
					trap->S_StartLocalSound(lock_sound, CHAN_LOCAL_SOUND);
				}
			}
		}
	}

	if (cg_vehicleTargetLockEnt == ENTITYNUM_NONE || cg.frametime <= 0)
	{
		return;
	}

	//steer smoothly towards it: a smoothed aim point
	vec3_t dir = { 0 }, aim = { 0 }, angles = { 0 };
	const float secs = (cg.frametime > 100 ? 100 : cg.frametime) * 0.001f;
	CG_TargetLockCenter(&cg_entities[cg_vehicleTargetLockEnt], center);
	VectorSubtract(center, eye, dir);
	vectoangles(dir, aim);
	if (smooth_ent != cg_vehicleTargetLockEnt)
	{
		smooth_ent = cg_vehicleTargetLockEnt;
		smooth_yaw = aim[YAW];
		smooth_pitch = aim[PITCH];
	}
	else
	{
		const float k = 1.0f - exp(-TARGETLOCK_AIM_SMOOTH * secs);
		smooth_yaw = AngleNormalize360(smooth_yaw + AngleSubtract(aim[YAW], smooth_yaw) * k);
		smooth_pitch = AngleNormalize360(smooth_pitch + AngleSubtract(aim[PITCH], smooth_pitch) * k);
	}
	const float diff = AngleSubtract(smooth_yaw, ps->viewangles[YAW]);
	const float diff_pitch = fighter ? AngleSubtract(smooth_pitch, ps->viewangles[PITCH]) : 0.0f;

	// the pilot steering away from the target: no pull while he does, and after TARGETLOCK_TURNAWAY_MS the lock lets go
	// of this target until block is released
	const float own_rate = fabs(own_turn) * 1000.0f / cg.frametime;
	const float own_pitch_rate = fabs(own_pitch) * 1000.0f / cg.frametime;
	const qboolean away_yaw = fabs(diff) > VEHLOCK_DEADZONE && own_turn * diff < 0.0f && own_rate > TARGETLOCK_TURNAWAY_RATE
		? qtrue : qfalse;
	const qboolean away_pitch = fighter && fabs(diff_pitch) > VEHLOCK_DEADZONE && own_pitch * diff_pitch < 0.0f
		&& own_pitch_rate > TARGETLOCK_TURNAWAY_RATE ? qtrue : qfalse;
	if (away_yaw || away_pitch)
	{
		if (!turn_away_ms)
		{
			turn_away_ms = cg.time;
		}
		turn_away_last = cg.time;
	}
	else if (cg.time - turn_away_last > TARGETLOCK_TURNAWAY_GRACE)
	{
		turn_away_ms = 0;
	}
	if (turn_away_ms > 0)
	{
		if (cg.time - turn_away_ms > TARGETLOCK_TURNAWAY_MS)
		{
			turn_away_skip = cg_vehicleTargetLockEnt;
			cg_vehicleTargetLockEnt = ENTITYNUM_NONE;
			turn_away_ms = 0;
		}
		return;
	}

	{
		const float step = CG_VehicleLockStep(diff, secs);
		const float pitch_step = fighter ? CG_VehicleLockStep(diff_pitch, secs) : 0.0f;

		VectorCopy(ps->viewangles, angles);
		angles[YAW] = AngleNormalize360(angles[YAW] + step);
		angles[PITCH] = AngleNormalize180(angles[PITCH] + pitch_step);
		trap->SetClientForceAngle(cg.time + 1000, angles);
		last_step = step;
		last_pitch_step = pitch_step;
	}
}

/*
=====================
Gun target lock (g_gunTargetLock, 2026-12-17, off by default) - as SP g_active.cpp G_GunTargetLock
1: while the player aims a gun (walk + block, CF_AIMINGGUN); 2: whenever a gun is in his hand. The enemy nearest the
crosshair inside a small cone (6 degrees) and 4096 units, in sight, alive, not a team mate, ally or neutral, is
locked: the view (yaw and pitch) is pulled onto its chest quickly, so the shot goes spot on. Turning against the pull
stops it at once and lets go of that target after 1 s; a fast turn (40 degrees in 250 ms) switches targets. The lock
breaks on the target's death, 750 ms out of sight, past 4500 units or outside 12 degrees. The crosshair turns red with a
small box around it. Client side through the engine's forced view angles, as the other locks; it only aims.
=====================
*/
int cg_gunTargetLockEnt = ENTITYNUM_NONE;

#define GUNLOCK_RANGE		4096.0f
#define GUNLOCK_BREAK_RANGE	4500.0f
#define GUNLOCK_CONE		6.0f	// degrees off the crosshair: a small arc
#define GUNLOCK_BREAK_CONE	12.0f
#define GUNLOCK_TURN_RATE	14.0f	// per second: quick, the aim is corrected
#define GUNLOCK_MAX_TURN	240.0f	// degrees per second
#define GUNLOCK_DEADZONE	0.3f	// degrees

// (2026-12-21) g_aimConverge (the server's), as SP (cg_draw.cpp, g_weapon.cpp WP_PlayerAimRay): the ray my gun's shot
// goes along - from my camera through the middle of the screen, as the server rebuilds it (g_weapon.c G_PlayerAimRay).
// The crosshair marks where it hits, so it stays in the middle. qfalse: not for this gun or view (the old ray).
static qboolean CG_PlayerAimRay(vec3_t start, vec3_t dir)
{
	const playerState_t* ps = &cg.predictedPlayerState;
	vec3_t eye = { 0 }, view_dir = { 0 };

	if (!g_aimConverge.integer || !cg.snap || in_camera || cg.snap->ps.pm_flags & PMF_FOLLOW
		|| ps->persistant[PERS_TEAM] == TEAM_SPECTATOR || ps->pm_type == PM_SPECTATOR || ps->stats[STAT_HEALTH] <= 0
		|| !BG_PlayerAimsGun(ps->weapon) || ps->m_iVehicleNum || ps->emplacedIndex)
	{
		return qfalse;
	}
	VectorCopy(ps->origin, eye);
	eye[2] += ps->viewheight;
	AngleVectors(ps->viewangles, view_dir, NULL, NULL);
	if (BG_AimRayFromCamera(eye, view_dir, cg.refdef.vieworg, cg.refdef.viewaxis[0], start, dir) == 2)
	{
		// that point can sit in a low ceiling or a wall beside me: then from my eyes (as the server)
		trace_t tr;
		CG_Trace(&tr, start, vec3_origin, vec3_origin, start, ps->clientNum, MASK_SOLID);
		if (tr.startsolid || tr.allsolid)
		{
			VectorCopy(eye, start);
		}
	}
	return qtrue;
}

static qboolean CG_GunLockWeapon(const int weapon)
{
	switch (weapon)
	{
	case WP_NONE:
	case WP_SABER:
	case WP_MELEE:
	case WP_STUN_BATON:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
		return qfalse;
	default:
		return weapon > WP_NONE && weapon < WP_NUM_WEAPONS ? qtrue : qfalse;
	}
}

// its chest (the origin is the middle of the box: a little above it)
static void CG_GunLockSpot(const centity_t* cent, vec3_t spot)
{
	VectorCopy(cent->lerpOrigin, spot);
	spot[2] += 14.0f;
}

static int CG_GunLockAcquire(const vec3_t eye, const int skip)
{
	vec3_t forward = { 0 };
	float best_dot = cos(DEG2RAD(GUNLOCK_CONE));
	int best = ENTITYNUM_NONE;

	AngleVectors(cg.predictedPlayerState.viewangles, forward, NULL, NULL);
	for (int i = 0; i < cg.snap->numEntities; i++)
	{
		const int num = cg.snap->entities[i].number;
		vec3_t spot = { 0 }, dir = { 0 };

		if (!CG_TargetLockValid(num) || num == skip || cg_entities[num].currentState.m_iVehicleNum)
		{
			continue;
		}
		CG_GunLockSpot(&cg_entities[num], spot);
		VectorSubtract(spot, eye, dir);
		const float dist = VectorNormalize(dir);
		if (dist < 1.0f || dist > GUNLOCK_RANGE)
		{
			continue;
		}
		const float dot = DotProduct(dir, forward);
		if (dot < best_dot || !CG_TargetLockLOS(eye, num, spot))
		{
			continue;
		}
		best = num;
		best_dot = dot;
	}
	return best;
}

static float CG_GunLockStep(const float diff, const float secs)
{
	float step = diff * (1.0f - exp(-GUNLOCK_TURN_RATE * secs));
	const float max_step = GUNLOCK_MAX_TURN * secs;
	float weight = fabs(diff) / GUNLOCK_DEADZONE;

	if (step > max_step)
	{
		step = max_step;
	}
	else if (step < -max_step)
	{
		step = -max_step;
	}
	weight = weight > 1.0f ? 1.0f : weight;
	return step * weight * weight * (3.0f - 2.0f * weight);
}

void CG_GunTargetLock(void)
{
	static float last_yaw = 0.0f;
	static float last_pitch = 0.0f;
	static float last_step = 0.0f;
	static float last_pitch_step = 0.0f;
	static int flick_start = 0;
	static float flick_sum = 0.0f;
	static int lost_los_time = 0;
	static int retry_time = 0;
	static int turn_away_ms = 0;
	static int turn_away_last = 0;
	static int turn_away_skip = ENTITYNUM_NONE;
	static float smooth_yaw = 0.0f;
	static float smooth_pitch = 0.0f;
	static int smooth_ent = ENTITYNUM_NONE;

	const playerState_t* ps = &cg.predictedPlayerState;

	// the player's own turn since last frame: the change less the lock's own step
	const float own_turn = AngleSubtract(ps->viewangles[YAW], last_yaw) - last_step;
	const float own_pitch = AngleSubtract(ps->viewangles[PITCH], last_pitch) - last_pitch_step;
	last_yaw = ps->viewangles[YAW];
	last_pitch = ps->viewangles[PITCH];
	last_step = last_pitch_step = 0.0f;

	const qboolean want = g_gunTargetLock.integer
		&& !cg.demoPlayback
		&& !(cg.snap->ps.pm_flags & PMF_FOLLOW)
		&& ps->persistant[PERS_TEAM] != TEAM_SPECTATOR
		&& ps->stats[STAT_HEALTH] > 0
		&& !ps->m_iVehicleNum && !ps->emplacedIndex
		&& CG_GunLockWeapon(ps->weapon)
		&& (g_gunTargetLock.integer > 1 || ps->communicatingflags & 1u << CF_AIMINGGUN)
		&& !in_camera ? qtrue : qfalse;

	if (!want)
	{
		cg_gunTargetLockEnt = ENTITYNUM_NONE;
		retry_time = 0;
		flick_sum = 0.0f;
		turn_away_ms = 0;
		turn_away_skip = ENTITYNUM_NONE;
		smooth_ent = ENTITYNUM_NONE;
		return;
	}

	vec3_t eye = { 0 }, spot = { 0 }, forward = { 0 };
	VectorCopy(ps->origin, eye);
	eye[2] += ps->viewheight;
	AngleVectors(ps->viewangles, forward, NULL, NULL);

	if (cg_gunTargetLockEnt != ENTITYNUM_NONE)
	{
		if (cg.time - flick_start > TARGETLOCK_FLICK_MS || cg.time < flick_start)
		{
			flick_start = cg.time;
			flick_sum = 0.0f;
		}
		flick_sum += fabs(own_turn) + fabs(own_pitch);

		qboolean keep = CG_TargetLockValid(cg_gunTargetLockEnt) && !cg_entities[cg_gunTargetLockEnt].currentState.m_iVehicleNum
			? qtrue : qfalse;
		if (keep)
		{
			vec3_t dir = { 0 };
			CG_GunLockSpot(&cg_entities[cg_gunTargetLockEnt], spot);
			VectorSubtract(spot, eye, dir);
			if (VectorNormalize(dir) > GUNLOCK_BREAK_RANGE || DotProduct(dir, forward) < cos(DEG2RAD(GUNLOCK_BREAK_CONE)))
			{
				keep = qfalse;
			}
			else if (!CG_TargetLockLOS(eye, cg_gunTargetLockEnt, spot))
			{
				if (!lost_los_time)
				{
					lost_los_time = cg.time;
				}
				else if (cg.time - lost_los_time > TARGETLOCK_LOS_MS)
				{
					keep = qfalse;
				}
			}
			else
			{
				lost_los_time = 0;
			}
		}
		if (flick_sum > TARGETLOCK_FLICK)
		{
			keep = qfalse;
			retry_time = cg.time + TARGETLOCK_RETRY_MS;
		}
		if (!keep)
		{
			cg_gunTargetLockEnt = ENTITYNUM_NONE;
		}
	}

	if (cg_gunTargetLockEnt == ENTITYNUM_NONE && (cg.time >= retry_time || cg.time < retry_time - TARGETLOCK_RETRY_MS * 2))
	{
		cg_gunTargetLockEnt = CG_GunLockAcquire(eye, turn_away_skip);
		if (cg_gunTargetLockEnt != ENTITYNUM_NONE)
		{
			lost_los_time = 0;
			flick_start = cg.time;
			flick_sum = 0.0f;
		}
	}

	if (cg_gunTargetLockEnt == ENTITYNUM_NONE || cg.frametime <= 0)
	{
		return;
	}

	// onto its chest: a smoothed aim point (no shaking on a moving target)
	vec3_t dir = { 0 }, aim = { 0 }, angles = { 0 };
	const float secs = (cg.frametime > 100 ? 100 : cg.frametime) * 0.001f;
	CG_GunLockSpot(&cg_entities[cg_gunTargetLockEnt], spot);
	{
		// from the muzzle (2026-12-17, DH: the lock was off aim): the crosshair (CG_ScanForCrosshairEntity) and the
		// shots go from the muzzle along the view angles, which sits beside the eyes
		vec3_t from = { 0 }, ray_dir = { 0 };
		if (CG_PlayerAimRay(from, ray_dir))
		{
			// g_aimConverge (2026-12-21): the shot goes at what the middle of the screen is on - the camera's ray is
			// turned onto it (from its point level with me, last frame's camera)
		}
		else if (!CG_CalcmuzzlePoint(cg.snap->ps.clientNum, from) || DistanceSquared(from, eye) > 64.0f * 64.0f)
		{
			VectorCopy(eye, from);
		}
		VectorSubtract(spot, from, dir);
	}
	vectoangles(dir, aim);
	if (smooth_ent != cg_gunTargetLockEnt)
	{
		smooth_ent = cg_gunTargetLockEnt;
		smooth_yaw = aim[YAW];
		smooth_pitch = aim[PITCH];
	}
	else
	{
		const float k = 1.0f - exp(-TARGETLOCK_AIM_SMOOTH * 2.0f * secs);
		smooth_yaw = AngleNormalize360(smooth_yaw + AngleSubtract(aim[YAW], smooth_yaw) * k);
		smooth_pitch = AngleNormalize360(smooth_pitch + AngleSubtract(aim[PITCH], smooth_pitch) * k);
	}
	const float diff = AngleSubtract(smooth_yaw, ps->viewangles[YAW]);
	const float diff_pitch = AngleSubtract(smooth_pitch, ps->viewangles[PITCH]);

	// aiming away from the target: no pull while he does, after TARGETLOCK_TURNAWAY_MS this target is let go
	const float own_rate = fabs(own_turn) * 1000.0f / cg.frametime;
	const float own_pitch_rate = fabs(own_pitch) * 1000.0f / cg.frametime;
	const qboolean away = fabs(diff) > GUNLOCK_DEADZONE && own_turn * diff < 0.0f && own_rate > TARGETLOCK_TURNAWAY_RATE
		|| fabs(diff_pitch) > GUNLOCK_DEADZONE && own_pitch * diff_pitch < 0.0f && own_pitch_rate > TARGETLOCK_TURNAWAY_RATE
		? qtrue : qfalse;
	if (away)
	{
		if (!turn_away_ms)
		{
			turn_away_ms = cg.time;
		}
		turn_away_last = cg.time;
	}
	else if (cg.time - turn_away_last > TARGETLOCK_TURNAWAY_GRACE)
	{
		turn_away_ms = 0;
	}
	if (turn_away_ms > 0)
	{
		if (cg.time - turn_away_ms > TARGETLOCK_TURNAWAY_MS)
		{
			turn_away_skip = cg_gunTargetLockEnt;
			cg_gunTargetLockEnt = ENTITYNUM_NONE;
			turn_away_ms = 0;
		}
		return;
	}

	{
		const float step = CG_GunLockStep(diff, secs);
		const float pitch_step = CG_GunLockStep(diff_pitch, secs);

		VectorCopy(ps->viewangles, angles);
		angles[YAW] = AngleNormalize360(angles[YAW] + step);
		angles[PITCH] = AngleNormalize180(angles[PITCH] + pitch_step);
		trap->SetClientForceAngle(cg.time + 1000, angles);
		last_step = step;
		last_pitch_step = pitch_step;
	}
}

// SS_BLASTER (Jace 2026-10-31): the adaptive crosshair shows while the left hand pistol is aimed - walk + dash held
// (a shot about to go, or charging) or a shot's arm still out
static qboolean CG_SaberBlasterAiming(void)
{
	const playerState_t* ps = &cg.predictedPlayerState;

	if (ps->weapon != WP_SABER || ps->fd.saberAnimLevel != SS_BLASTER || ps->saberHolstered == 2)
	{
		return qfalse;
	}
	if (ps->weaponChargeTime > 0 && ps->saberLockTime < cg.time)
	{
#endif
		return qtrue;
	}
	return (ps->torsoAnim == BOTH_FORCELIGHTNING || ps->torsoAnim == BOTH_FORCEGRIP_HOLD
		|| ps->torsoAnim == BOTH_FORCELIGHTNING_RELEASE) && ps->SHR_torsoAnimTimer > 0 ? qtrue : qfalse;
}

#ifdef SP_GAME
static void CG_DrawSaberTargetLock(float cx, float cy, float cw, float ch);
static void CG_DrawVehicleTargetLock(float cx, float cy, float cw, float ch);
static void CG_DrawGunTargetLock(float cx, float cy, float cw, float ch);
static void CG_DrawCrosshair(vec3_t world_point)
{
	float w = 0.0f, h = 0.0f;
	qboolean corona = qfalse;
	vec4_t ecolor = { 0 };
	float x = 0.0f, y = 0.0f;
	qhandle_t hShader = 0;
	float		chX = 0.0f, chY = 0.0f;

	const qboolean holding_block = ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean holding_block_and_attack = ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean holding_sprint = ((cg.predictedPlayerState.PlayerEffectFlags & (1 << PEF_SPRINTING)) != 0) ? qtrue : qfalse;
	const qboolean holding_block_button = ((cg.predictedPlayerState.pm_flags & PMF_BLOCK_HELD) != 0) ? qtrue : qfalse;
	const qboolean holding_walking_button = ((cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) != 0) ? qtrue : qfalse;

	if (!cg_drawCrosshair.integer)
	{
		return;
	}

	//the adaptive crosshair hides it for a saber or empty hands; not in a ship, where those are not what is aimed
	const Vehicle_t* ship = CG_PlayerInsideVehicle();
	const auto in_ship = static_cast<qboolean>(ship != nullptr);

	if (cg_adaptiveCrosshair.integer == 1 && !in_ship &&
		(cg.snap->ps.weapon == WP_SABER) && !CG_SaberBlasterAiming()) // SS_BLASTER: shown while the pistol is aimed
	{
		if ((holding_block == qfalse &&
			holding_block_and_attack == qfalse) ||
			holding_sprint == qtrue)
		{
			// Don't show crosshair when using a saber (unless blocking) and we're not blocking or holding block and attack if adaptive crosshair is on
			return;
		}
	}

	if (cg_adaptiveCrosshair.integer == 1 && !in_ship &&
		(cg.snap->ps.weapon == WP_MELEE || cg.snap->ps.weapon == WP_NONE))
	{
		if ((holding_block_button == qfalse || holding_walking_button == qfalse) ||
			holding_sprint == qtrue)
		{
			// Don't show crosshair when using a MELEE and we're not HOLDING THE BLOCK BUTTON
			return;
		}
	}

	if (in_camera)
	{
		//no crosshair while in cutscenes
		return;
	}

	if (cg.zoomMode > 0 && cg.zoomMode < 3)
	{
		//not while scoped
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return;
	}
	const gentity_t* crossEnt = &g_entities[g_crosshairEntNum];

	//set color based on what kind of ent is under crosshair
	if (cg.crosshairclientNum >= ENTITYNUM_WORLD)
	{
		ecolor[0] = ecolor[1] = ecolor[2] = 1.0f;
	}
	else if (cg_forceCrosshair && cg_crosshairForceHint.integer)
	{
		ecolor[0] = 0.2f;
		ecolor[1] = 0.5f;
		ecolor[2] = 1.0f;

		corona = qtrue;
	}
	else if (cg_crosshairIdentifyTarget.integer)
	{
		if (crossEnt->client)
		{
			if (crossEnt->client->ps.powerups[PW_CLOAKED])
			{
				//cloaked don't show up
				ecolor[0] = 1.0f; //R
				ecolor[1] = 1.0f; //G
				ecolor[2] = 1.0f; //B
			}
			else if (g_entities[0].client && (g_entities[0].client->playerTeam == TEAM_FREE || g_entities[0].client->
				playerTeam == TEAM_SOLO) ||
				crossEnt->client->playerTeam == TEAM_FREE ||
				crossEnt->client->playerTeam == TEAM_SOLO)
			{
				//evil player or target: everyone is red
				ecolor[0] = 1.0f; //R
				ecolor[1] = 0.1f; //G
				ecolor[2] = 0.1f; //B
			}
			else if (g_entities[0].client && g_entities[0].client->playerTeam == crossEnt->client->playerTeam)
			{
				//Allies are green unless we are on Free or Solo
				ecolor[0] = 0.0f; //R
				ecolor[1] = 1.0f; //G
				ecolor[2] = 0.0f; //B
			}
			else if (crossEnt->client->playerTeam == TEAM_NEUTRAL || g_entities[0].client && g_entities[0].client->
				playerTeam == TEAM_NEUTRAL)
			{
				//Neutrals are yellow unless they are on our team or we are on Free or Solo. If we are Neutral everyone is yellow.
				ecolor[0] = 1.0f; //R
				ecolor[1] = 1.0f; //G
				ecolor[2] = 0.1f; //B
			}
			else
			{
				//Enemies are red
				ecolor[0] = 1.0f; //R
				ecolor[1] = 0.1f; //G
				ecolor[2] = 0.1f; //B
			}
		}
		else if (crossEnt->s.weapon == WP_TURRET && crossEnt->svFlags & SVF_NONNPC_ENEMY)
		{
			// a turret
			if (crossEnt->noDamageTeam == TEAM_PLAYER)
			{
				// mine are green
				ecolor[0] = 0.0; //R
				ecolor[1] = 1.0; //G
				ecolor[2] = 0.0; //B
			}
			else
			{
				// hostile ones are red
				ecolor[0] = 1.0; //R
				ecolor[1] = 0.0; //G
				ecolor[2] = 0.0; //B
			}
		}
		else if (crossEnt->s.weapon == WP_TRIP_MINE)
		{
			// tripmines are red
			ecolor[0] = 1.0; //R
			ecolor[1] = 0.0; //G
			ecolor[2] = 0.0; //B
		}
		else if (crossEnt->flags & FL_RED_CROSSHAIR)
		{
			//special case flagged to turn crosshair red
			ecolor[0] = 1.0; //R
			ecolor[1] = 0.0; //G
			ecolor[2] = 0.0; //B
		}
		else
		{
			VectorCopy(crossEnt->startRGBA, ecolor);

			if (!ecolor[0] && !ecolor[1] && !ecolor[2])
			{
				// We don't want a black crosshair, so use white since it will show up better
				ecolor[0] = 1.0f; //R
				ecolor[1] = 1.0f; //G
				ecolor[2] = 1.0f; //B
			}
		}
	}
	else // cg_crosshairIdentifyTarget is not on, so make it white
	{
		ecolor[0] = ecolor[1] = ecolor[2] = 1.0f;
	}

	if (g_saberTargetLockEnt >= 0 && g_saberTargetLockEnt < ENTITYNUM_WORLD
		|| g_vehicleTargetLockEnt >= 0 && g_vehicleTargetLockEnt < ENTITYNUM_WORLD
		|| g_gunTargetLockEnt >= 0 && g_gunTargetLockEnt < ENTITYNUM_WORLD)
	{
		//the saber block or vehicle target lock holds an enemy (g_saberTargetLock)
		ecolor[0] = 1.0f;
		ecolor[1] = ecolor[2] = 0.0f;
	}

	ecolor[3] = 1.0;
	cgi_R_SetColor(ecolor);

	if (cg.forceCrosshairStartTime)
	{
		// both of these calcs will fade the corona in one direction
		if (cg.forceCrosshairEndTime)
		{
			ecolor[3] = (cg.time - cg.forceCrosshairEndTime) / 500.0f;
		}
		else
		{
			ecolor[3] = (cg.time - cg.forceCrosshairStartTime) / 300.0f;
		}

		// clamp
		if (ecolor[3] < 0)
		{
			ecolor[3] = 0;
		}
		else if (ecolor[3] > 1.0f)
		{
			ecolor[3] = 1.0f;
		}

		if (!cg.forceCrosshairEndTime)
		{
			// but for the other direction, we'll need to reverse it
			ecolor[3] = 1.0f - ecolor[3];
		}
	}

	if (corona) // we are pointing at a crosshair item
	{
		if (!cg.forceCrosshairStartTime)
		{
			// must have just happened because we are not fading in yet...start it now
			cg.forceCrosshairStartTime = cg.time;
			cg.forceCrosshairEndTime = 0;
		}
		if (cg.forceCrosshairEndTime)
		{
			// must have just gone over a force thing again...and we were in the process of fading out.  Set fade in level to the level where the fade left off
			cg.forceCrosshairStartTime = cg.time - (1.0f - ecolor[3]) * 300.0f;
			cg.forceCrosshairEndTime = 0;
		}
	}
	else // not pointing at a crosshair item
	{
		if (cg.forceCrosshairStartTime && !cg.forceCrosshairEndTime) // were currently fading in
		{
			// must fade back out, but we will have to set the fadeout time to be equal to the current level of faded-in-edness
			cg.forceCrosshairEndTime = cg.time - ecolor[3] * 500.0f;
		}
		if (cg.forceCrosshairEndTime && cg.time - cg.forceCrosshairEndTime > 500.0f)
			// not pointing at anything and fade out is totally done
		{
			// reset everything
			cg.forceCrosshairStartTime = 0;
			cg.forceCrosshairEndTime = 0;
		}
	}

	if (in_ship)
	{
		//the ship's own reticle if it has one, and bigger in any ship, as in MP
		hShader = CG_VehicleHudShader(ship->m_pVehicleInfo->crosshairShader);
		w = h = cg_crosshairSize.value * 2.0f;
	}
	else if (cg.snap->ps.weapon == WP_BLASTER_PISTOL && cg_entities[0].currentState.eFlags & EF2_DUAL_WEAPONS && cg_trueguns.
		integer)
	{
		w = h = cg_crosshairDualSize.value;
	}
	else if (cg.snap->ps.weapon == WP_DROIDEKA)
	{
		w = h = cg_crosshairDualSize.value;
	}
	else
	{
		w = h = cg_crosshairSize.value;
	}

	// pulse the size of the crosshair when picking up items
	float f = cg.time - cg.itemPickupBlendTime;
	if (f > 0 && f < ITEM_BLOB_TIME)
	{
		f /= ITEM_BLOB_TIME;
		w *= 1 + f;
		h *= 1 + f;
	}

	if (world_point && VectorLength(world_point))
	{
		if (!CG_WorldCoordToScreenCoordFloat(world_point, &x, &y))
		{
			//off screen, don't draw it
			cgi_R_SetColor(nullptr);
			return;
		}
		x -= 320; //????
		y -= 240; //????
	}
	else
	{
		x = cg_crosshairX.integer;
		y = cg_crosshairY.integer;
	}

	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		if (!Q_stricmp("misc_panel_turret", g_entities[cg.snap->ps.viewEntity].classname))
		{
			// draws a custom crosshair that is twice as large as normal
			cgi_R_DrawStretchPic(x + cg.refdef.x + 320 - w,
				y + cg.refdef.y + 240 - h,
				w * 2, h * 2, 0, 0, 1, 1, cgs.media.turretCrossHairShader);
		}
	}
	else if (hShader)
	{
		cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0, 1, 1, hShader);
	}
	else if (cg.snap->ps.weapon == WP_BLASTER_PISTOL && cg_entities[0].currentState.eFlags & EF2_DUAL_WEAPONS &&
		cg_trueguns.integer)
	{
		cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0, 1, 1,
			cgs.media.crosshairShader[4]);
	}
	else if (cg.snap->ps.weapon == WP_DROIDEKA)
	{
		cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0, 1, 1,
			cgs.media.crosshairShader[4]);
	}
	else
	{
		if (cg_weaponcrosshairs.integer)
		{
			if (cg.snap->ps.weapon == WP_MELEE || cg.snap->ps.weapon == WP_NONE || cg.snap->ps.weapon == WP_SABER)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[1]);
			}
			else if (cg.snap->ps.weapon == WP_REPEATER ||
				cg.snap->ps.weapon == WP_Z6_ROTARY_CANNON ||
				cg.snap->ps.weapon == WP_BLASTER)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[2]);
			}
			else if (cg.snap->ps.weapon == WP_FLECHETTE ||
				cg.snap->ps.weapon == WP_CONCUSSION ||
				cg.snap->ps.weapon == WP_BOWCASTER ||
				cg.snap->ps.weapon == WP_DEMP2)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[3]);
			}
			else if (cg.snap->ps.weapon == WP_BLASTER_PISTOL && cg_entities[0].currentState.eFlags & EF2_DUAL_WEAPONS &&
				cg_trueguns.integer)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[4]);
			}
			else if (cg.snap->ps.weapon == WP_DROIDEKA)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[4]);
			}
			else if (cg.snap->ps.weapon == WP_THERMAL ||
				cg.snap->ps.weapon == WP_DET_PACK ||
				cg.snap->ps.weapon == WP_TRIP_MINE)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[5]);
			}
			else if (cg.snap->ps.weapon == WP_DISRUPTOR ||
				cg.snap->ps.weapon == WP_TUSKEN_RIFLE)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[6]);
			}
			else if (cg.snap->ps.weapon == WP_BRYAR_PISTOL ||
				cg.snap->ps.weapon == WP_STUN_BATON ||
				cg.snap->ps.weapon == WP_SBD_PISTOL)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[7]);
			}
			else if (cg.snap->ps.weapon == WP_ROCKET_LAUNCHER)
			{
				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, cgs.media.crosshairShader[8]);
			}
			else
			{
				hShader = cgs.media.crosshairShader[cg_drawCrosshair.integer % NUM_CROSSHAIRS];

				cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0,
					1, 1, hShader);
			}
		}
		else
		{
			hShader = cgs.media.crosshairShader[cg_drawCrosshair.integer % NUM_CROSSHAIRS];

			cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5 * (640 - w), y + cg.refdef.y + 0.5 * (480 - h), w, h, 0, 0, 1, 1, hShader);
		}
	}

	chX = x + cg.refdef.x + 0.5 * (640 - w);
	chY = y + cg.refdef.y + 0.5 * (480 - h);
	CG_DrawSaberTargetLock(chX, chY, w, h); // saber block target lock brackets
	CG_DrawVehicleTargetLock(chX, chY, w, h); // vehicle target lock brackets
	CG_DrawGunTargetLock(chX, chY, w, h); // gun target lock brackets

	if (cg.forceCrosshairStartTime && cg_crosshairForceHint.integer) // drawing extra bits
	{
		ecolor[0] = ecolor[1] = ecolor[2] = (1 - ecolor[3]) * (sin(cg.time * 0.001f) * 0.08f + 0.35f);
		// don't draw full color
		ecolor[3] = 1.0f;

		cgi_R_SetColor(ecolor);

		w *= 2.0f;
		h *= 2.0f;

		cgi_R_DrawStretchPic(x + cg.refdef.x + 0.5f * (640 - w), y + cg.refdef.y + 0.5f * (480 - h),
			w, h,
			0, 0, 1, 1,
			cgs.media.forceCoronaShader);
	}

	if (cg.predictedPlayerState.hackingTime)
	{ //hacking something
		CG_DrawHaqrBar(chX, chY - 50, w, h);
	}

	cgi_R_SetColor(nullptr);
}
#else
// (2026-12-14) The vehicle's guns are what the player aims: he sits hidden inside it (a ship, a walker), or drives
// one in the open (a swoop) that has guns, with no gun of his own in hand (the swoop fires whatever he holds; a gun of
// his keeps its own crosshair). The crosshair shows where the vehicle's guns shoot then (SP the same).
static qboolean CG_VehicleGunsAimed(void)
{
	const centity_t* veh;
	const int weapon = cg.predictedPlayerState.weapon;

	if (!cg.predictedPlayerState.m_iVehicleNum)
	{
		return qfalse;
	}
	if (cg.predictedPlayerState.eFlags & EF_NODRAW)
	{
		return qtrue;
	}
	veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
	return (qboolean)(!cg.predictedPlayerState.generic1 //the pilot
		&& (weapon == WP_NONE || weapon == WP_SABER || weapon == WP_MELEE)
		&& veh->m_pVehicle && veh->m_pVehicle->m_pVehicleInfo
		&& veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID > VEH_WEAPON_BASE);
}
static void CG_DrawSaberTargetLock(const float cx, const float cy, const float cw, const float ch);
static void CG_DrawVehicleTargetLock(const float cx, const float cy, const float cw, const float ch);
static void CG_DrawGunTargetLock(const float cx, const float cy, const float cw, const float ch);

static void CG_DrawCrosshair(vec3_t world_point, const int ch_ent_valid)
{
	float w = 0.0f, h = 0.0f;
	qhandle_t hShader = 0;
	float x = 0.0f, y = 0.0f;
	qboolean corona = qfalse;
	vec4_t ecolor = { 0, 0, 0, 0 };
	const centity_t* crossEnt = NULL;

	const qboolean holding_block = ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean holding_block_and_attack = ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean holding_sprint = ((cg.predictedPlayerState.PlayerEffectFlags & (1 << PEF_SPRINTING)) != 0) ? qtrue : qfalse;
	const qboolean holding_block_button = ((cg.predictedPlayerState.pm_flags & PMF_BLOCK_HELD) != 0) ? qtrue : qfalse;
	const qboolean holding_walking_button = ((cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) != 0) ? qtrue : qfalse;

	if (!cg_drawCrosshair.integer)
	{
		return;
	}

	//the adaptive crosshair hides it for a saber or empty hands; not when the vehicle's guns are what is aimed
	//(a pilot holds no weapon: he never had a crosshair)
	const qboolean in_ship = CG_VehicleGunsAimed(); // (2026-12-14) also a swoop's pilot with no gun in hand

	if (cg_adaptiveCrosshair.integer == 1 && !in_ship &&
		(cg.snap->ps.weapon == WP_SABER) && !CG_SaberBlasterAiming()) // SS_BLASTER: shown while the pistol is aimed
	{
		if ((holding_block == qfalse &&
			holding_block_and_attack == qfalse) ||
			holding_sprint == qtrue)
		{
			// Don't show crosshair when using a saber (unless blocking) and we're not blocking or holding block and attack if adaptive crosshair is on
			return;
		}
	}

	if (cg_adaptiveCrosshair.integer == 1 && !in_ship &&
		(cg.snap->ps.weapon == WP_MELEE || cg.snap->ps.weapon == WP_NONE))
	{
		if ((holding_block_button == qfalse || holding_walking_button == qfalse) ||
			holding_sprint == qtrue)
		{
			// Don't show crosshair when using a MELEE and we're not HOLDING THE BLOCK BUTTON
			return;
		}
	}

	if (in_camera)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
		return;
	}

	if (world_point)
	{
		VectorCopy(world_point, cg_crosshairPos);
	}

	if (cg.snap->ps.fallingToDeath)
	{
		return;
	}

	if (cg.predictedPlayerState.zoomMode != 0)
	{
		//not while scoped
		return;
	}

	if (cg_crosshairHealth.integer)
	{
		vec4_t hcolor = { 0 };

		CG_ColorForHealth(hcolor);
		trap->R_SetColor(hcolor);
	}
	else
	{
		//set color based on what kind of ent is under crosshair
		if (cg.crosshairclientNum >= ENTITYNUM_WORLD)
		{
			trap->R_SetColor(NULL);
		}
		else if (ch_ent_valid &&
			(cg_entities[cg.crosshairclientNum].currentState.number < MAX_CLIENTS ||
				cg_entities[cg.crosshairclientNum].currentState.eType == ET_NPC ||
				cg_entities[cg.crosshairclientNum].currentState.shouldtarget ||
				cg_entities[cg.crosshairclientNum].currentState.health ||
				//always show ents with health data under crosshair
				cg_entities[cg.crosshairclientNum].currentState.eType == ET_MOVER && cg_entities[cg.
				crosshairclientNum].
				currentState.bolt1 && cg.predictedPlayerState.weapon == WP_SABER ||
				cg_entities[cg.crosshairclientNum].currentState.eType == ET_MOVER && cg_entities[cg.
				crosshairclientNum].
				currentState.teamowner))
		{
			crossEnt = &cg_entities[cg.crosshairclientNum];

			if (crossEnt->currentState.powerups & 1 << PW_CLOAKED)
			{
				//don't show up for cloaked guys
				ecolor[0] = 1.0; //R
				ecolor[1] = 1.0; //G
				ecolor[2] = 1.0; //B
			}
			else if (crossEnt->currentState.number < MAX_CLIENTS)
			{
				if (cgs.gametype == GT_SINGLE_PLAYER // (missions: the players are on one side, 2026-11-18)
					|| cgs.gametype >= GT_TEAM &&
					cgs.clientinfo[crossEnt->currentState.number].team == cgs.clientinfo[cg.snap->ps.clientNum].team)
				{
					//Allies are green
					ecolor[0] = 0.0; //R
					ecolor[1] = 1.0; //G
					ecolor[2] = 0.0; //B
				}
				else
				{
					if (cgs.gametype == GT_POWERDUEL &&
						cgs.clientinfo[crossEnt->currentState.number].duelTeam == cgs.clientinfo[cg.snap->ps.
						clientNum].
						duelTeam)
					{
						//on the same duel team in powerduel, so he's a friend
						ecolor[0] = 0.0; //R
						ecolor[1] = 1.0; //G
						ecolor[2] = 0.0; //B
					}
					else
					{
						//Enemies are red
						ecolor[0] = 1.0; //R
						ecolor[1] = 0.0; //G
						ecolor[2] = 0.0; //B
					}
				}

				if (cg.snap->ps.duelInProgress)
				{
					if (crossEnt->currentState.number != cg.snap->ps.duelIndex)
					{
						//grey out crosshair for everyone but your foe if you're in a duel
						ecolor[0] = 0.4f;
						ecolor[1] = 0.4f;
						ecolor[2] = 0.4f;
					}
				}
				else if (crossEnt->currentState.bolt1)
				{
					//this fellow is in a duel. We just checked if we were in a duel above, so
					//this means we aren't and he is. Which of course means our crosshair greys out over him.
					ecolor[0] = 0.4f;
					ecolor[1] = 0.4f;
					ecolor[2] = 0.4f;
				}
			}
			else if (crossEnt->currentState.shouldtarget || crossEnt->currentState.eType == ET_NPC)
			{
				//VectorCopy( crossEnt->startRGBA, ecolor );
				if (!ecolor[0] && !ecolor[1] && !ecolor[2])
				{
					// We really don't want black, so set it to yellow
					ecolor[0] = 1.0f; //R
					ecolor[1] = 0.8f; //G
					ecolor[2] = 0.3f; //B
				}

				if (crossEnt->currentState.eType == ET_NPC)
				{
					int pl_team = 0;
					if (cgs.gametype == GT_SIEGE)
					{
						pl_team = cg.predictedPlayerState.persistant[PERS_TEAM];
					}
					else
					{
						pl_team = CG_MissionSide();
					}

					if (crossEnt->currentState.powerups & 1 << PW_CLOAKED)
					{
						ecolor[0] = 1.0f; //R
						ecolor[1] = 1.0f; //G
						ecolor[2] = 1.0f; //B
					}
					else if (!crossEnt->currentState.teamowner)
					{
						//not on a team
						if (!crossEnt->currentState.teamowner ||
							crossEnt->currentState.NPC_class == CLASS_VEHICLE)
						{
							//neutral
							if (crossEnt->currentState.owner < MAX_CLIENTS)
							{
								//base color on who is pilotting this thing
								const clientInfo_t* ci = &cgs.clientinfo[crossEnt->currentState.owner];

								if (cgs.gametype >= GT_TEAM && ci->team == cg.predictedPlayerState.persistant[
									PERS_TEAM])
								{
									//friendly
									ecolor[0] = 0.0f; //R
									ecolor[1] = 1.0f; //G
									ecolor[2] = 0.0f; //B
								}
								else
								{
									//hostile
									ecolor[0] = 1.0f; //R
									ecolor[1] = 0.0f; //G
									ecolor[2] = 0.0f; //B
								}
							}
							else
							{
								//unmanned
								ecolor[0] = 1.0f; //R
								ecolor[1] = 1.0f; //G
								ecolor[2] = 0.0f; //B
							}
						}
						else
						{
							ecolor[0] = 1.0f; //R
							ecolor[1] = 0.0f; //G
							ecolor[2] = 0.0f; //B
						}
					}
					else if (cgs.gametype != GT_SIEGE && crossEnt->currentState.teamowner == NPCTEAM_NEUTRAL)
					{
						// a neutral: yellow, as SP (2026-11-18)
						ecolor[0] = 1.0f; //R
						ecolor[1] = 1.0f; //G
						ecolor[2] = 0.1f; //B
					}
					else if (crossEnt->currentState.teamowner != pl_team)
					{
						// on enemy team
						ecolor[0] = 1.0f; //R
						ecolor[1] = 0.0f; //G
						ecolor[2] = 0.0f; //B
					}
					else
					{
						//a friend
						ecolor[0] = 0.0f; //R
						ecolor[1] = 1.0f; //G
						ecolor[2] = 0.0f; //B
					}
				}
				else if (crossEnt->currentState.teamowner == TEAM_RED
					|| crossEnt->currentState.teamowner == TEAM_BLUE)
				{
					if (cgs.gametype < GT_TEAM)
					{
						//not teamplay, just neutral then
						ecolor[0] = 1.0f; //R
						ecolor[1] = 1.0f; //G
						ecolor[2] = 0.0f; //B
					}
					else if (crossEnt->currentState.teamowner != cgs.clientinfo[cg.snap->ps.clientNum].team)
					{
						//on the enemy team
						ecolor[0] = 1.0f; //R
						ecolor[1] = 0.0f; //G
						ecolor[2] = 0.0f; //B
					}
					else
					{
						//on my team
						ecolor[0] = 0.0f; //R
						ecolor[1] = 1.0f; //G
						ecolor[2] = 0.0f; //B
					}
				}
				else if (crossEnt->currentState.owner == cg.snap->ps.clientNum ||
					cgs.gametype >= GT_TEAM && crossEnt->currentState.teamowner == cgs.clientinfo[cg.snap->ps.
					clientNum]
					.team)
				{
					ecolor[0] = 0.0f; //R
					ecolor[1] = 1.0f; //G
					ecolor[2] = 0.0f; //B
				}
				else if (crossEnt->currentState.teamowner == 16 ||
					cgs.gametype >= GT_TEAM && crossEnt->currentState.teamowner && crossEnt->currentState.teamowner !=
					cgs.clientinfo[cg.snap->ps.clientNum].team)
				{
					ecolor[0] = 1.0f; //R
					ecolor[1] = 0.0f; //G
					ecolor[2] = 0.0f; //B
				}
			}
			else if (crossEnt->currentState.eType == ET_MOVER && crossEnt->currentState.bolt1 && cg.
				predictedPlayerState
				.weapon == WP_SABER && cg_crosshairForceHint.integer)
			{
				//can push/pull this mover. Only show it if we're using the saber.
				ecolor[0] = 0.2f;
				ecolor[1] = 0.5f;
				ecolor[2] = 1.0f;

				corona = qtrue;
			}
			else if (crossEnt->currentState.eType == ET_MOVER && crossEnt->currentState.teamowner)
			{
				//a team owns this - if it's my team green, if not red, if not teamplay then yellow
				if (cgs.gametype < GT_TEAM)
				{
					ecolor[0] = 1.0f; //R
					ecolor[1] = 1.0f; //G
					ecolor[2] = 0.0f; //B
				}
				else if (cg.predictedPlayerState.persistant[PERS_TEAM] != crossEnt->currentState.teamowner)
				{
					//not my team
					ecolor[0] = 1.0f; //R
					ecolor[1] = 0.0f; //G
					ecolor[2] = 0.0f; //B
				}
				else
				{
					//my team
					ecolor[0] = 0.0f; //R
					ecolor[1] = 1.0f; //G
					ecolor[2] = 0.0f; //B
				}
			}
			else if (crossEnt->currentState.health)
			{
				if (!crossEnt->currentState.teamowner || cgs.gametype < GT_TEAM)
				{
					//not owned by a team or teamplay
					ecolor[0] = 1.0f;
					ecolor[1] = 1.0f;
					ecolor[2] = 0.0f;
				}
				else if (crossEnt->currentState.teamowner == cg.predictedPlayerState.persistant[PERS_TEAM])
				{
					//owned by my team
					ecolor[0] = 0.0f;
					ecolor[1] = 1.0f;
					ecolor[2] = 0.0f;
				}
				else
				{
					//hostile
					ecolor[0] = 1.0f;
					ecolor[1] = 0.0f;
					ecolor[2] = 0.0f;
				}
			}

			ecolor[3] = 1.0f;

			trap->R_SetColor(ecolor);
		}
	}

	if (cg_saberTargetLockEnt != ENTITYNUM_NONE || cg_vehicleTargetLockEnt != ENTITYNUM_NONE
		|| cg_gunTargetLockEnt != ENTITYNUM_NONE)
	{
		//the saber block or vehicle target lock holds an enemy (g_saberTargetLock, g_vehicleTargetLock)
		trap->R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
	}

	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//I'm in a vehicle
		const centity_t* veh_cent = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
		if (veh_cent
			&& veh_cent->m_pVehicle
			&& veh_cent->m_pVehicle->m_pVehicleInfo
			&& veh_cent->m_pVehicle->m_pVehicleInfo->crosshairShaderHandle)
		{
			hShader = veh_cent->m_pVehicle->m_pVehicleInfo->crosshairShaderHandle;
		}
		//bigger by default
		w = cg_crosshairSize.value * 2.0f;
		h = w;
	}
	else
	{
		int cid = cg.crosshairclientNum;

		if (cid >= 0 &&
			cid < MAX_CLIENTS &&
			cg_entities[cid].currentState.eType == ET_PLAYER &&
			(cg_entities[cid].currentState.eFlags & EF3_DUAL_WEAPONS) &&
			cg.snap->ps.weapon == WP_BRYAR_PISTOL)
		{
			w = h = cg_crosshairDualSize.value;
		}
		else
		{
			w = h = cg_crosshairSize.value;
		}
	}

	// pulse the size of the crosshair when picking up items
	float f = cg.time - cg.itemPickupBlendTime;
	if (f > 0 && f < ITEM_BLOB_TIME)
	{
		f /= ITEM_BLOB_TIME;
		w *= 1 + f;
		h *= 1 + f;
	}

	if (world_point && VectorLength(world_point))
	{
		if (!CG_WorldCoordToScreenCoordFloat(world_point, &x, &y))
		{
			//off screen, don't draw it
			return;
		}
		x -= 320;
		y -= 240;
	}
	else
	{
		x = cg_crosshairX.integer;
		y = cg_crosshairY.integer;
	}

	if (!hShader)
	{
		if (cg_weaponcrosshairs.integer)
		{
			if (cg.snap->ps.weapon == WP_MELEE || cg.snap->ps.weapon == WP_NONE || cg.snap->ps.weapon == WP_SABER)
			{
				hShader = cgs.media.crosshairShader[1];
			}
			else if (cg.snap->ps.weapon == WP_REPEATER ||
				cg.snap->ps.weapon == WP_Z6_ROTARY_CANNON ||
				cg.snap->ps.weapon == WP_BLASTER)
			{
				hShader = cgs.media.crosshairShader[2];
			}
			else if (cg.snap->ps.weapon == WP_FLECHETTE ||
				cg.snap->ps.weapon == WP_CONCUSSION ||
				cg.snap->ps.weapon == WP_BOWCASTER ||
				cg.snap->ps.weapon == WP_DEMP2)
			{
				hShader = cgs.media.crosshairShader[3];
			}
			else if (cg.snap->ps.weapon == WP_THERMAL ||
				cg.snap->ps.weapon == WP_DET_PACK ||
				cg.snap->ps.weapon == WP_TRIP_MINE)
			{
				hShader = cgs.media.crosshairShader[5];
			}
			else if (cg.snap->ps.weapon == WP_DISRUPTOR)
			{
				hShader = cgs.media.crosshairShader[6];
			}
			else if (cg.snap->ps.weapon == WP_BRYAR_OLD ||
				cg.snap->ps.weapon == WP_BRYAR_PISTOL ||
				cg.snap->ps.weapon == WP_STUN_BATON)
			{
				hShader = cgs.media.crosshairShader[7];
			}
			else if (cg.snap->ps.weapon == WP_ROCKET_LAUNCHER)
			{
				hShader = cgs.media.crosshairShader[8];
			}
			else
			{
				hShader = cgs.media.crosshairShader[Com_Clampi(1, NUM_CROSSHAIRS, cg_drawCrosshair.integer) - 1];
			}
		}
		else
		{
			hShader = cgs.media.crosshairShader[Com_Clampi(1, NUM_CROSSHAIRS, cg_drawCrosshair.integer) - 1];
		}
	}

	const float chX = x + cg.refdef.x + 0.5f * (640 - w);
	float chY = y + cg.refdef.y + 0.5f * (480 - h);
	trap->R_DrawStretchPic(chX, chY, w, h, 0, 0, 1, 1, hShader);
	CG_DrawSaberTargetLock(chX, chY, w, h); // saber block target lock brackets
	CG_DrawVehicleTargetLock(chX, chY, w, h); // vehicle target lock brackets
	CG_DrawGunTargetLock(chX, chY, w, h); // gun target lock brackets

	//draw a health bar directly under the crosshair if we're looking at something
	//that takes damage
	if (crossEnt &&
		crossEnt->currentState.maxhealth &&
		// objects (turrets, breakables...) and shouldtarget NPCs (vehicles...) only: players' and NPCs' health is in
		// their entity state too now, for the bars over the heads (cg_debugHealthBars)
		crossEnt->currentState.eType != ET_PLAYER &&
		(crossEnt->currentState.eType != ET_NPC || crossEnt->currentState.shouldtarget))
	{
		CG_DrawHealthBar(crossEnt, chX, chY, w, h);
		chY += HEALTH_HEIGHT * 2;
	}
	else if (crossEnt && crossEnt->currentState.number < MAX_CLIENTS)
	{
		if (cgs.gametype == GT_SIEGE)
		{
			CG_DrawSiegeInfo(crossEnt, chX, chY, w, h);
			chY += HEALTH_HEIGHT * 4;
		}
		if (cg.crosshairVehNum && cg.time == cg.crosshairVehTime)
		{
			//it was in the crosshair this frame
			const centity_t* his_veh = &cg_entities[cg.crosshairVehNum];

			if (his_veh->currentState.eType == ET_NPC &&
				his_veh->currentState.NPC_class == CLASS_VEHICLE &&
				his_veh->currentState.maxhealth &&
				his_veh->m_pVehicle)
			{
				//draw the health for this vehicle
				CG_DrawHealthBar(his_veh, chX, chY, w, h);
				chY += HEALTH_HEIGHT * 2;
			}
		}
	}

	if (cg.predictedPlayerState.hackingTime)
	{//hacking something
		CG_DrawHaqrBar(chX, chY - 50, w, h);
	}

	// the force hint: the swirl round the crosshair fades in over 0.3 s while a push / pull mover is under it and out
	// over 0.5 s after, from the level it had got to (as SP, cg_draw.cpp)
	if (cg.forceCrosshairStartTime > cg.time || cg.forceCrosshairEndTime > cg.time)
	{
		cg.forceCrosshairStartTime = cg.forceCrosshairEndTime = 0; // (a time from before a restart)
	}
	float coronaLevel = 0.0f;
	if (cg.forceCrosshairStartTime)
	{
		coronaLevel = cg.forceCrosshairEndTime ? 1.0f - (cg.time - cg.forceCrosshairEndTime) / 500.0f
			: (cg.time - cg.forceCrosshairStartTime) / 300.0f;
		coronaLevel = Com_Clamp(0.0f, 1.0f, coronaLevel);
	}
	if (corona)
	{
		if (!cg.forceCrosshairStartTime || cg.forceCrosshairEndTime)
		{
			cg.forceCrosshairStartTime = cg.time - (int)(coronaLevel * 300.0f);
			cg.forceCrosshairEndTime = 0;
		}
	}
	else if (cg.forceCrosshairStartTime)
	{
		if (!cg.forceCrosshairEndTime)
		{
			cg.forceCrosshairEndTime = cg.time - (int)((1.0f - coronaLevel) * 500.0f);
		}
		if (cg.time - cg.forceCrosshairEndTime > 500)
		{
			cg.forceCrosshairStartTime = cg.forceCrosshairEndTime = 0;
		}
	}

	if (cg.forceCrosshairStartTime && cg_crosshairForceHint.integer) // drawing extra bits
	{
		ecolor[0] = ecolor[1] = ecolor[2] = coronaLevel * (sin(cg.time * 0.001f) * 0.08f + 0.35f);
		// don't draw full color
		ecolor[3] = 1.0f;

		trap->R_SetColor(ecolor);

		w *= 2.0f;
		h *= 2.0f;

		trap->R_DrawStretchPic(x + cg.refdef.x + 0.5f * (640 - w), y + cg.refdef.y + 0.5f * (480 - h), w, h, 0, 0, 1, 1,
			cgs.media.forceCoronaShader);
	}

	trap->R_SetColor(NULL);
}
#endif

/*
qboolean CG_WorldCoordToScreenCoord(vec3_t worldCoord, int *x, int *y)

  Take any world coord and convert it to a 2D virtual 640x480 screen coord
*/
qboolean CG_WorldCoordToScreenCoordFloat(vec3_t world_coord, float* x, float* y)
{
	vec3_t trans = { 0 };

	const float px = tan(cg.refdef.fov_x * (M_PI / 360));
	const float py = tan(cg.refdef.fov_y * (M_PI / 360));

	VectorSubtract(world_coord, cg.refdef.vieworg, trans);

#ifdef SP_GAME
	constexpr float xc = 640 / 2.0;
	constexpr float yc = 480 / 2.0;
#else
	const float xc = 640 / 2.0;
	const float yc = 480 / 2.0;
#endif

	// z = how far is the object in our forward direction
	const float z = DotProduct(trans, cg.refdef.viewaxis[0]);
	if (z <= 0.001)
		return qfalse;

	*x = xc - DotProduct(trans, cg.refdef.viewaxis[1]) * xc / (z * px);
	*y = yc - DotProduct(trans, cg.refdef.viewaxis[2]) * yc / (z * py);

	return qtrue;
}

qboolean CG_WorldCoordToScreenCoord(vec3_t world_coord, int* x, int* y)
{
	float x_f = 0.0f, y_f = 0.0f;

	if (CG_WorldCoordToScreenCoordFloat(world_coord, &x_f, &y_f))
	{
		*x = (int)(x_f);
		*y = (int)(y_f);
		return qtrue;
	}

	return qfalse;
}

#ifdef SP_GAME
qboolean CG_InFighter()
{
#else
/*
====================
CG_SaberClashFlare
====================
*/
int cg_saberFlashTime = 0;
vec3_t cg_saberFlashPos = { 0, 0, 0 };

// SP scales the flare width by cgs.widthRatioCoef so the sprite stays round on widescreen.
// MP has no such field, so derive it from the video mode against the 640x480 virtual screen.
static float CG_SaberFlareWidthRatio(void)
{
	if (cgs.glconfig.vidWidth <= 0 || cgs.glconfig.vidHeight <= 0)
	{
		return 1.0f;
	}
	return (float)(SCREEN_WIDTH * cgs.glconfig.vidHeight) / (float)(SCREEN_HEIGHT * cgs.glconfig.vidWidth);
}

void CG_SaberClashFlare(void)
{
	const int max_time = 150;
	vec3_t dif = { 0 };
	vec4_t color = { 0 };
	int x = 0, y = 0;
	trace_t tr = { 0 };

	const int t = cg.time - cg_saberFlashTime;

	if (t <= 0 || t >= max_time)
	{
		return;
	}

	// as SP: no clash flare at all while saber locking
	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	{
		return;
	}

	// Don't do clashes for things that are behind us
	VectorSubtract(cg_saberFlashPos, cg.refdef.vieworg, dif);

	if (DotProduct(dif, cg.refdef.viewaxis[0]) < 0.2)
	{
		return;
	}

	CG_Trace(&tr, cg.refdef.vieworg, NULL, NULL, cg_saberFlashPos, -1, CONTENTS_SOLID);

	if (tr.fraction < 1.0f)
	{
		return;
	}

	float len = VectorNormalize(dif);

	// as SP: clamp to a known range, so distant clashes still show a small flare
	if (len > 800)
	{
		len = 800;
	}

	const float v = (1.0f - (float)t / max_time) * ((1.0f - len / 800.0f) * 2.0f + 0.35f);
	const float w_ratio = CG_SaberFlareWidthRatio();

	if (!CG_WorldCoordToScreenCoord(cg_saberFlashPos, &x, &y))
	{
		return;
	}

	VectorSet4(color, 0.8f, 0.8f, 0.8f, 1.0f);
	trap->R_SetColor(color);

	CG_DrawPic(x - v * 300 * w_ratio, y - v * 300, v * 600 * w_ratio, v * 600, trap->R_RegisterShader("gfx/effects/saberFlare"));
	// now drawn ahead of the crosshair/HUD, so don't leave the grey tint set for them
	trap->R_SetColor(NULL);
}

void CG_SaberBlockFlare(void)
{
	const int max_time = 150;
	vec3_t dif = { 0 };
	vec4_t color = { 0 };
	int x = 0, y = 0;
	trace_t tr = { 0 };

	const int t = cg.time - cg_saberFlashTime;

	if (t <= 0 || t >= max_time)
	{
		return;
	}

	// Don't do clashes for things that are behind us
	VectorSubtract(cg_saberFlashPos, cg.refdef.vieworg, dif);

	if (DotProduct(dif, cg.refdef.viewaxis[0]) < 0.2)
	{
		return;
	}

	CG_Trace(&tr, cg.refdef.vieworg, NULL, NULL, cg_saberFlashPos, -1, CONTENTS_SOLID);

	if (tr.fraction < 1.0f)
	{
		return;
	}

	float len = VectorNormalize(dif);

	// as SP: clamp to a known range
	if (len > 800)
	{
		len = 800;
	}

	const float v = (1.0f - (float)t / max_time) * ((1.0f - len / 800.0f) * 2.0f + 0.35f);
	const float w_ratio = CG_SaberFlareWidthRatio();

	if (!CG_WorldCoordToScreenCoord(cg_saberFlashPos, &x, &y))
	{
		return;
	}

	VectorSet4(color, 0.8f, 0.8f, 0.8f, 1.0f);
	trap->R_SetColor(color);

	CG_DrawPic(x - v * 300 * w_ratio, y - v * 300,
		v * 600 * w_ratio, v * 600,
		trap->R_RegisterShader("gfx/effects/BlockFlare"));
}

static void CG_DottedLine(const float x1, const float y1, const float x2, const float y2, const float dot_size,
	const int num_dots, vec4_t color, const float alpha)
{
	vec4_t color_rgba = { 0 };

	VectorCopy4(color, color_rgba);
	color_rgba[3] = alpha;

	trap->R_SetColor(color_rgba);

	const float x_diff = x2 - x1;
	const float y_diff = y2 - y1;
	const float x_step = x_diff / (float)num_dots;
	const float y_step = y_diff / (float)num_dots;

	for (int dot_num = 0; dot_num < num_dots; dot_num++)
	{
		const float x = x1 + x_step * dot_num - dot_size * 0.5f;
		const float y = y1 + y_step * dot_num - dot_size * 0.5f;

		CG_DrawPic(x, y, dot_size, dot_size, cgs.media.whiteShader);
	}
}

static void CG_BracketEntity(centity_t* cent, const float radius)
{
	trace_t tr = { 0 };
	vec3_t dif = { 0 };
	float size = 0.0f;
	float x = 0.0f, y = 0.0f;
	qboolean is_enemy = qfalse;

	VectorSubtract(cent->lerpOrigin, cg.refdef.vieworg, dif);
	const float len = VectorNormalize(dif);

	if (cg.crosshairclientNum != cent->currentState.clientNum
		&& (!cg.snap || cg.snap->ps.rocketLockIndex != cent->currentState.clientNum))
	{
		//if they're the entity you're locking onto or under your crosshair, always draw bracket
		//Hmm... for now, if they're closer than 2000, don't bracket?
		if (len < 2000.0f)
		{
			return;
		}

		CG_Trace(&tr, cg.refdef.vieworg, NULL, NULL, cent->lerpOrigin, -1, CONTENTS_OPAQUE);

		//don't bracket if can't see them
		if (tr.fraction < 1.0f)
		{
			return;
		}
	}

	if (!CG_WorldCoordToScreenCoordFloat(cent->lerpOrigin, &x, &y))
	{
		//off-screen, don't draw it
		return;
	}

	//just to see if it's centered
	//CG_DrawPic( x-2, y-2, 4, 4, cgs.media.whiteShader );

	const clientInfo_t* local = &cgs.clientinfo[cg.snap->ps.clientNum];
	// without teams, the space battle's sides (ai_fighter.c Fighter_ShipSide: the side whose hangar a ship came from,
	// its s.teamowner): a piloted ship of the side of the ship one flies is a friend, of the other side an enemy (the
	// team, 2026-12-13: every circle was red)
	int my_ship_side = 0;
	int its_ship_side = 0;
	if (cgs.gametype < GT_TEAM && cent->currentState.m_iVehicleNum
		&& (cent->currentState.teamowner == TEAM_RED || cent->currentState.teamowner == TEAM_BLUE))
	{
		const int my_veh = cg.predictedPlayerState.m_iVehicleNum;

		its_ship_side = cent->currentState.teamowner;
		if (my_veh > 0 && my_veh < ENTITYNUM_WORLD && my_veh != cent->currentState.number
			&& (cg_entities[my_veh].currentState.teamowner == TEAM_RED
				|| cg_entities[my_veh].currentState.teamowner == TEAM_BLUE))
		{
			my_ship_side = cg_entities[my_veh].currentState.teamowner;
		}
	}
	if (my_ship_side && its_ship_side)
	{
		is_enemy = my_ship_side != its_ship_side ? qtrue : qfalse;
		trap->R_SetColor(g_color_table[ColorIndex(is_enemy ? COLOR_RED : COLOR_GREEN)]);
	}
	else if (cent->currentState.m_iVehicleNum //vehicle has a driver
		&& cent->currentState.m_iVehicleNum - 1 < MAX_CLIENTS
		&& cgs.clientinfo[cent->currentState.m_iVehicleNum - 1].infoValid)
	{
		if (cgs.gametype < GT_TEAM)
		{
			//ffa?
			is_enemy = qtrue;
			trap->R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
		}
		else if (cgs.clientinfo[cent->currentState.m_iVehicleNum - 1].team == local->team)
		{
			trap->R_SetColor(g_color_table[ColorIndex(COLOR_GREEN)]);
		}
		else
		{
			is_enemy = qtrue;
			trap->R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
		}
	}
	else if (cent->currentState.teamowner)
	{
		if (cgs.gametype < GT_TEAM)
		{
			//ffa?
			is_enemy = qtrue;
			trap->R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
		}
		else if (cent->currentState.teamowner != cg.predictedPlayerState.persistant[PERS_TEAM])
		{
			// on enemy team
			is_enemy = qtrue;
			trap->R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
		}
		else
		{
			//a friend
			trap->R_SetColor(g_color_table[ColorIndex(COLOR_GREEN)]);
		}
	}
	else
	{
		//FIXME: if we want to ever bracket anything besides vehicles (like siege objectives we want to blow up), we should handle the coloring here
		trap->R_SetColor(NULL);
	}

	if (len <= 1.0f)
	{
		//super-close, max out at 400 times radius (which is HUGE)
		size = radius * 400.0f;
	}
	else
	{
		//scale by dist
		size = radius * (400.0f / len);
	}

	if (size < 1.0f)
	{
		size = 1.0f;
	}

	//length scales with dist
	float line_length = size * 0.1f;
	if (line_length < 0.5f)
	{
		//always visible
		line_length = 0.5f;
	}
	//always visible width

	x -= size * 0.5f;
	y -= size * 0.5f;

	{
		const float line_width = 1.0f;
		//brackets would be drawn on the screen, so draw them
		//upper left corner
		//horz
		CG_DrawPic(x, y, line_length, line_width, cgs.media.whiteShader);
		//vert
		CG_DrawPic(x, y, line_width, line_length, cgs.media.whiteShader);
		//upper right corner
		//horz
		CG_DrawPic(x + size - line_length, y, line_length, line_width, cgs.media.whiteShader);
		//vert
		CG_DrawPic(x + size - line_width, y, line_width, line_length, cgs.media.whiteShader);
		//lower left corner
		//horz
		CG_DrawPic(x, y + size - line_width, line_length, line_width, cgs.media.whiteShader);
		//vert
		CG_DrawPic(x, y + size - line_length, line_width, line_length, cgs.media.whiteShader);
		//lower right corner
		//horz
		CG_DrawPic(x + size - line_length, y + size - line_width, line_length, line_width, cgs.media.whiteShader);
		//vert
		CG_DrawPic(x + size - line_width, y + size - line_length, line_width, line_length, cgs.media.whiteShader);
	}
	//Lead Indicator...
	if (cg_drawVehLeadIndicator.integer)
	{
		//draw the lead indicator
		if (is_enemy)
		{
			//an enemy object
			if (cent->currentState.NPC_class == CLASS_VEHICLE)
			{
				//enemy vehicle
				if (!VectorCompare(cent->currentState.pos.trDelta, vec3_origin))
				{
					//enemy vehicle is moving
					if (cg.predictedPlayerState.m_iVehicleNum)
					{
						//I'm in a vehicle
						const centity_t* veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
						if (veh //vehicle cent
							&& veh->m_pVehicle //vehicle
							&& veh->m_pVehicle->m_pVehicleInfo //vehicle stats
							&& veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID > VEH_WEAPON_BASE) //valid vehicle weapon
						{
							const vehWeaponInfo_t* veh_weapon = &g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon
								[
									0].ID];
							if (veh_weapon
								&& veh_weapon->bIsProjectile //primary weapon's shot is a projectile
								&& !veh_weapon->bHasGravity //primary weapon's shot is not affected by gravity
								&& !veh_weapon->fHoming //primary weapon's shot is not homing
								&& veh_weapon->fSpeed) //primary weapon's shot has speed
							{
								//our primary weapon's projectile has a speed
								vec3_t veh_diff = { 0 }, veh_lead_pos = { 0 };
								float lead_x = 0.0f, lead_y = 0.0f;

								VectorSubtract(cent->lerpOrigin, cg.predictedVehicleState.origin, veh_diff);
								const float veh_dist = VectorNormalize(veh_diff);
								const float eta = veh_dist / veh_weapon->fSpeed;
								//how many seconds it would take for my primary weapon's projectile to get from my ship to theirs
								//now extrapolate their position that number of seconds into the future based on their velocity
								VectorMA(cent->lerpOrigin, eta, cent->currentState.pos.trDelta, veh_lead_pos);
								//now we have where we should be aiming at, project that onto the screen at a 2D co-ord
								if (!CG_WorldCoordToScreenCoordFloat(cent->lerpOrigin, &x, &y))
								{
									//off-screen, don't draw it
									return;
								}
								if (!CG_WorldCoordToScreenCoordFloat(veh_lead_pos, &lead_x, &lead_y))
								{
									//off-screen, don't draw it
									//just draw the line
									CG_DottedLine(x, y, lead_x, lead_y, 1, 10, g_color_table[ColorIndex(COLOR_RED)],
										0.5f);
									return;
								}
								//draw a line from the ship's cur pos to the lead pos
								CG_DottedLine(x, y, lead_x, lead_y, 1, 10, g_color_table[ColorIndex(COLOR_RED)], 0.5f);
								//now draw the lead indicator
								trap->R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
								CG_DrawPic(lead_x - 8, lead_y - 8, 16, 16,
									trap->R_RegisterShader("gfx/menus/radar/lead"));
							}
						}
					}
				}
			}
		}
	}
}

qboolean CG_InFighter(void)
{
#endif
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//I'm in a vehicle
		const centity_t* veh_cent = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];

		if (veh_cent
			&& veh_cent->m_pVehicle
			&& veh_cent->m_pVehicle->m_pVehicleInfo
			&& veh_cent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//I'm in a fighter
			return qtrue;
		}
	}
	return qfalse;
}

#ifdef SP_GAME
static qboolean CG_InATST()
{
#else
qboolean CG_InATST(void)
{
#endif
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//I'm in a vehicle
		const centity_t* veh_cent = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
		if (veh_cent
			&& veh_cent->m_pVehicle
			&& veh_cent->m_pVehicle->m_pVehicleInfo
			&& veh_cent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
		{
			//I'm in an atst
			return qtrue;
		}
	}
	return qfalse;
}

#ifdef SP_GAME
// I'm keeping the rocket tracking code separate for now since I may want to do different logic...but it still uses trace info from scanCrosshairEnt
//-----------------------------------------
static void CG_ScanForRocketLock()
//-----------------------------------------
{
	static qboolean temp_lock = qfalse;
	// this will break if anything else uses this locking code ( other than the player )

	const gentity_t* traceEnt = &g_entities[g_crosshairEntNum];

	if (!traceEnt || g_crosshairEntNum <= 0 || g_crosshairEntNum >= ENTITYNUM_WORLD || !traceEnt->client && traceEnt
		->s.
		weapon != WP_TURRET || !traceEnt->health
		|| traceEnt && traceEnt->client && traceEnt->client->ps.powerups[PW_CLOAKED])
	{
		// see how much locking we have
		const int dif = (cg.time - g_rocketLockTime) / (1200.0f / 8.0f);

		// 8 is full locking....also if we just traced onto the world,
		//	give them 1/2 second of slop before dropping the lock
		if (dif < 8 && g_rocketSlackTime + 500 < cg.time)
		{
			// didn't have a full lock and not in grace period, so drop the lock
			g_rocketLockTime = 0;
			g_rocketSlackTime = 0;
			temp_lock = qfalse;
		}

		if (g_rocketSlackTime + 500 >= cg.time && g_rocketLockEntNum < ENTITYNUM_WORLD)
		{
			// were locked onto an ent, aren't right now.....but still within the slop grace period
			//	keep the current lock amount
			g_rocketLockTime += cg.frametime;
		}

		if (!temp_lock && g_rocketLockEntNum < ENTITYNUM_WORLD && dif >= 8)
		{
			temp_lock = qtrue;

			if (g_rocketLockTime + 1200 < cg.time)
			{
				g_rocketLockTime = cg.time - 1200; // doh, hacking the time so the targetting still gets drawn full
			}
		}

		// keep locking to this thing for one second after it gets out of view
		if (g_rocketLockTime + 2000.0f < cg.time)
			// since time was hacked above, I'm compensating so that 2000ms is really only 1000ms
		{
			// too bad, you had your chance
			g_rocketLockEntNum = ENTITYNUM_NONE;
			g_rocketSlackTime = 0;
			g_rocketLockTime = 0;
		}
	}
	else
	{
		temp_lock = qfalse;

		if (g_rocketLockEntNum >= ENTITYNUM_WORLD)
		{
			if (g_rocketSlackTime + 500 < cg.time)
			{
				// we just locked onto something, start the lock at the current time
				g_rocketLockEntNum = g_crosshairEntNum;
				g_rocketLockTime = cg.time;
				g_rocketSlackTime = cg.time;
			}
		}
		else
		{
			if (g_rocketLockEntNum != g_crosshairEntNum)
			{
				g_rocketLockTime = cg.time;
			}

			// may as well always set this when we can potentially lock to something
			g_rocketSlackTime = cg.time;
			g_rocketLockEntNum = g_crosshairEntNum;
		}
	}
}

/*
=================
CG_ScanForCrosshairEntity
=================
*/
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* ent);
extern float forcePushPullRadius[];

// How far ahead of a ship the crosshair looks for what is under it (on foot: 4096).
constexpr auto SHIP_CROSSHAIR_RANGE = 32768.0f;

extern qboolean WP_PlayerAimRay(const gentity_t* ent, vec3_t start, vec3_t dir); // g_weapon.cpp
static void CG_ScanForCrosshairEntity(const qboolean scanAll)
{
	trace_t trace;
	const gentity_t* traceEnt = nullptr;
	vec3_t start = {}, end = {};
	int ignoreEnt = cg.snap->ps.clientNum;
	const Vehicle_t* p_veh = nullptr;
	float range = 4096; //was 8192

	cg_forceCrosshair = qfalse;
	if (cg_entities[0].gent && cg_entities[0].gent->client)
		// <-Mike said it should always do this   //if (cg_crosshairForceHint.integer &&
	{
		//try to check for force-affectable stuff first
		vec3_t d_f = {}, d_rt = {}, d_up = {};

		// If you're riding a vehicle and not being drawn.
		if ((p_veh = CG_PlayerInsideVehicle()) != nullptr)
		{
			//the trace starts inside the ship
			ignoreEnt = p_veh->m_pParentEntity->s.number;
			VectorCopy(cg_entities[p_veh->m_pParentEntity->s.number].lerpOrigin, start);
			AngleVectors(cg_entities[p_veh->m_pParentEntity->s.number].lerpAngles, d_f, d_rt, d_up);
		}
		else
		{
			VectorCopy(g_entities[0].client->renderInfo.eyePoint, start);
			AngleVectors(cg_entities[0].lerpAngles, d_f, d_rt, d_up);
		}

		VectorMA(start, 2048, d_f, end); //4028 is max for mind trick

		//YES!  This is very very bad... but it works!  James made me do it.  Really, he did.  Blame James.
		gi.trace(&trace, start, vec3_origin, vec3_origin, end,
			ignoreEnt, MASK_OPAQUE | CONTENTS_SHOTCLIP | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_TERRAIN,
			G2_NOCOLLIDE, 10);
		// ); took out CONTENTS_SOLID| so you can target people through glass.... took out CONTENTS_CORPSE so disintegrated guys aren't shown, could just remove their body earlier too...

		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			//hit something
			traceEnt = &g_entities[trace.entityNum];
			if (traceEnt)
			{
				// Check for mind trickable-guys
				if (traceEnt->client)
				{
					//is a client
					if (cg_entities[0].gent->client->ps.forcePowerLevel[FP_TELEPATHY] && traceEnt->health > 0 &&
						VALIDSTRING(traceEnt->behaviorSet[BSET_MINDTRICK]))
					{
						//I have the ability to mind-trick and he is alive and he has a mind trick script
						//NOTE: no need to check range since it's always 2048
						cg_forceCrosshair = qtrue;
					}
				}
				// No?  Check for force-push/pullable doors and func_statics
				else if (traceEnt->s.eType == ET_MOVER)
				{
					//hit a mover
					if (!Q_stricmp("func_door", traceEnt->classname))
					{
						//it's a func_door
						if (traceEnt->spawnflags & 2/*MOVER_FORCE_ACTIVATE*/)
						{
							//it's force-usable
							if (cg_entities[0].gent->client->ps.forcePowerLevel[FP_PULL] || cg_entities[0].gent->client
								->ps.forcePowerLevel[FP_PUSH])
							{
								//player has push or pull
								float max_range = 0.0f;
								if (cg_entities[0].gent->client->ps.forcePowerLevel[FP_PULL] > cg_entities[0].gent->
									client->ps.forcePowerLevel[FP_PUSH])
								{
									//use the better range
									max_range = forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[
										FP_PULL]];
								}
								else
								{
									//use the better range
									max_range = forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[
										FP_PUSH]];
								}
								if (max_range >= trace.fraction * 2048)
								{
									//actually close enough to use one of our force powers on it
									cg_forceCrosshair = qtrue;
								}
							}
						}
					}
					else if (!Q_stricmp("func_static", traceEnt->classname))
					{
						//it's a func_static
						if (traceEnt->spawnflags & 1/*F_PUSH*/ && traceEnt->spawnflags & 2/*F_PULL*/)
						{
							//push or pullable
							float max_range = 0.0f;
							if (cg_entities[0].gent->client->ps.forcePowerLevel[FP_PULL] > cg_entities[0].gent->client->
								ps.forcePowerLevel[FP_PUSH])
							{
								//use the better range
								max_range = forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[
									FP_PULL]];
							}
							else
							{
								//use the better range
								max_range = forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[
									FP_PUSH]];
							}
							if (max_range >= trace.fraction * 2048)
							{
								//actually close enough to use one of our force powers on it
								cg_forceCrosshair = qtrue;
							}
						}
						else if (traceEnt->spawnflags & 1/*F_PUSH*/)
						{
							//pushable only
							if (forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[FP_PUSH]] >= trace.
								fraction * 2048)
							{
								//actually close enough to use force push on it
								cg_forceCrosshair = qtrue;
							}
						}
						else if (traceEnt->spawnflags & 2/*F_PULL*/)
						{
							//pullable only
							if (forcePushPullRadius[cg_entities[0].gent->client->ps.forcePowerLevel[FP_PULL]] >= trace.
								fraction * 2048)
							{
								//actually close enough to use force pull on it
								cg_forceCrosshair = qtrue;
							}
						}
					}
				}
			}
		}
	}
	if (!cg_forceCrosshair)
	{
		if (cg_dynamicCrosshair.integer)
		{
			//100% accurate
			vec3_t d_f = {}, d_rt = {}, d_up = {};
			// If you're riding a vehicle and not being drawn.
			if ((p_veh = CG_PlayerInsideVehicle()) != nullptr)
			{
				//the trace starts inside the ship
				ignoreEnt = p_veh->m_pParentEntity->s.number;
				VectorCopy(cg_entities[p_veh->m_pParentEntity->s.number].lerpOrigin, start);
				AngleVectors(cg_entities[p_veh->m_pParentEntity->s.number].lerpAngles, d_f, d_rt, d_up);
				range = SHIP_CROSSHAIR_RANGE;
			}
			else if (cg.snap->ps.weapon == WP_NONE || cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon ==
				WP_STUN_BATON)
			{
				if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
				{
					//in camera ent view
					ignoreEnt = cg.snap->ps.viewEntity;
					if (g_entities[cg.snap->ps.viewEntity].client)
					{
						VectorCopy(g_entities[cg.snap->ps.viewEntity].client->renderInfo.eyePoint, start);
					}
					else
					{
						VectorCopy(cg_entities[cg.snap->ps.viewEntity].lerpOrigin, start);
					}
					AngleVectors(cg_entities[cg.snap->ps.viewEntity].lerpAngles, d_f, d_rt, d_up);
				}
				else
				{
					VectorCopy(g_entities[0].client->renderInfo.eyePoint, start);
					AngleVectors(cg_entities[0].lerpAngles, d_f, d_rt, d_up);
				}
			}
			else
			{
				AngleVectors(cg_entities[0].lerpAngles, d_f, d_rt, d_up);
				// g_aimConverge: the shot goes at what is in the middle of the screen - the crosshair marks that point
				// (before: where a shot along the view angles from the muzzle of the moment would land; DH 2026-12-01)
				if (!WP_PlayerAimRay(&g_entities[0], start, d_f))
				{
					calcmuzzlePoint(&g_entities[0], d_f, start, 0);
				}
			}
			//VectorCopy( g_entities[0].client->renderInfo.muzzlePoint, start );
			//FIXME: increase this?  Increase when zoom in?
			VectorMA(start, range, d_f, end);
		}
		else
		{
			//old way
			VectorCopy(cg.refdef.vieworg, start);
			//FIXME: increase this?  Increase when zoom in?
			VectorMA(start, 131072, cg.refdef.viewaxis[0], end); //was 8192
		}
		//YES!  This is very very bad... but it works!  James made me do it.  Really, he did.  Blame James.
		gi.trace(&trace, start, vec3_origin, vec3_origin, end,
			ignoreEnt, MASK_OPAQUE | CONTENTS_TERRAIN | CONTENTS_SHOTCLIP | CONTENTS_BODY | CONTENTS_ITEM,
			G2_NOCOLLIDE, 10);
		// ); took out CONTENTS_SOLID| so you can target people through glass.... took out CONTENTS_CORPSE so disintegrated guys aren't shown, could just remove their body earlier too...

		//FIXME: pick up corpses
		if (trace.startsolid || trace.allsolid)
		{
			// trace should not be allowed to pick up anything if it started solid.  I tried actually moving the trace start back, which also worked,
			//	but the dynamic cursor drawing caused it to render around the clip of the gun when I pushed the blaster all the way into a wall.
			//	It looked quite horrible...but, if this is bad for some reason that I don't know
			trace.entityNum = ENTITYNUM_NONE;
		}

		traceEnt = &g_entities[trace.entityNum];
	}
	//draw crosshair at endpoint
	CG_DrawCrosshair(trace.endpos);

	g_crosshairEntNum = trace.entityNum;
	g_crosshairEntDist = range * trace.fraction;

	if (!traceEnt)
	{
		//not looking at anything
		g_crosshairSameEntTime = 0;
		g_crosshairEntTime = 0;
	}
	else
	{
		//looking at a valid ent
		//store the distance
		if (trace.entityNum != g_crosshairEntNum)
		{
			//new crosshair ent
			g_crosshairSameEntTime = 0;
		}
		else if (g_crosshairEntDist < 256)
		{
			//close enough to start counting how long you've been looking
			g_crosshairSameEntTime += cg.frametime;
		}
		//remember the last time you looked at the person
		g_crosshairEntTime = cg.time;
	}

	if (!traceEnt)
	{
		if (traceEnt && scanAll)
		{
		}
		else
		{
			return;
		}
	}

	// if the player is in fog, don't show it
	const int content = cgi_CM_PointContents(trace.endpos, 0);
	if (content & CONTENTS_FOG)
	{
		return;
	}

	// if the player is cloaked, don't show it
	if (cg_entities[trace.entityNum].currentState.powerups & 1 << PW_CLOAKED)
	{
		return;
	}

	// update the fade timer
	if (cg.crosshairclientNum != trace.entityNum)
	{
		infoStringCount = 0;
	}

	cg.crosshairclientNum = trace.entityNum;
	cg.crosshairClientTime = cg.time;
}

static void CG_DrawCrosshairItem()
{
	constexpr qboolean scan_all = qfalse;
#else
static void CG_DrawBracketedEntities(void)
{
	for (int i = 0; i < cg.bracketedEntityCount; i++)
	{
		centity_t* cent = &cg_entities[cg.bracketedEntities[i]];
		CG_BracketEntity(cent, CG_RadiusForCent(cent));
	}
}

//--------------------------------------------------------------
static void CG_DrawHolocronIcons(void)
//--------------------------------------------------------------
{
	const int icon_size = 40;
	int i = 0;
	int startx = 10;
	int starty = 10; //SCREEN_HEIGHT - icon_size*3;

	const int endx = icon_size;
	const int endy = icon_size;

	if (cg.snap->ps.zoomMode)
	{
		//don't display over zoom mask
		return;
	}

	if (cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_SPECTATOR)
	{
		return;
	}

	while (i < NUM_FORCE_POWERS)
	{
		if (cg.snap->ps.holocronBits & 1 << forcePowerSorted[i])
		{
			CG_DrawPic(startx, starty, endx, endy, cgs.media.forcePowerIcons[forcePowerSorted[i]]);
			starty += icon_size + 2; //+2 for spacing
			if (starty + icon_size >= SCREEN_HEIGHT - 80)
			{
				starty = 10; //SCREEN_HEIGHT - icon_size*3;
				startx += icon_size + 2;
			}
		}

		i++;
	}
}

static qboolean CG_IsDurationPower(const int power)
{
	if (power == FP_HEAL ||
		power == FP_SPEED ||
		power == FP_TELEPATHY ||
		power == FP_RAGE ||
		power == FP_PROTECT ||
		power == FP_ABSORB ||
		power == FP_SEE ||
		power == FP_DARK_STASIS ||
		power == FP_PROJECTION)
	{
		return qtrue;
	}

	return qfalse;
}

extern void CG_CalcVehMuzzle(Vehicle_t* p_veh, centity_t* ent, int muzzle_num);

extern float CG_WalkerHeadYaw(const centity_t* veh);

static qboolean CG_CalcVehiclemuzzlePoint(const int entityNum, vec3_t start, vec3_t d_f, vec3_t d_rt, vec3_t d_up)
{
	centity_t* veh_cent = &cg_entities[entityNum];
	if (veh_cent->m_pVehicle && veh_cent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	{
		//draw from barrels
		vec3_t aim = { 0 };
		VectorCopy(veh_cent->lerpOrigin, start);
		start[2] += veh_cent->m_pVehicle->m_pVehicleInfo->height - DEFAULT_MINS_2 - 48;
		//(2026-12-12) g_vehicleModernControls: where the head looks (cg_players.c; the game aims the same, g_weapon.c)
		VectorCopy(veh_cent->lerpAngles, aim);
		aim[YAW] += CG_WalkerHeadYaw(veh_cent);
		AngleVectors(aim, d_f, d_rt, d_up);
	}
	else
	{
		//check to see if we're a turret gunner on this vehicle
		if (cg.predictedPlayerState.generic1) //as a passenger
		{
			//passenger in a vehicle
			if (veh_cent->m_pVehicle
				&& veh_cent->m_pVehicle->m_pVehicleInfo
				&& veh_cent->m_pVehicle->m_pVehicleInfo->maxPassengers)
			{
				//a vehicle capable of carrying passengers
				for (int turret_num = 0; turret_num < MAX_VEHICLE_TURRETS; turret_num++)
				{
					if (veh_cent->m_pVehicle->m_pVehicleInfo->turret[turret_num].iAmmoMax)
					{
						// valid turret
						if (veh_cent->m_pVehicle->m_pVehicleInfo->turret[turret_num].passengerNum == cg.
							predictedPlayerState.generic1)
						{
							//I control this turret
							//Go through all muzzles, average their positions and directions and use the result for crosshair trace
							int num_muzzles = 0;
							vec3_t muzzles_avg_pos = { 0 }, muzzles_avg_dir = { 0 };

							for (int i = 0; i < MAX_VEHICLE_TURRET_MUZZLES; i++)
							{
								int vehMuzzle = veh_cent->m_pVehicle->m_pVehicleInfo->turret[turret_num].iMuzzle[i];
								if (vehMuzzle)
								{
									vehMuzzle -= 1;
									CG_CalcVehMuzzle(veh_cent->m_pVehicle, veh_cent, vehMuzzle);
									VectorAdd(muzzles_avg_pos, veh_cent->m_pVehicle->m_vMuzzlePos[vehMuzzle],
										muzzles_avg_pos);
									VectorAdd(muzzles_avg_dir, veh_cent->m_pVehicle->m_vMuzzleDir[vehMuzzle],
										muzzles_avg_dir);
									num_muzzles++;
								}
								if (num_muzzles)
								{
									VectorScale(muzzles_avg_pos, 1.0f / (float)num_muzzles, start);
									VectorScale(muzzles_avg_dir, 1.0f / (float)num_muzzles, d_f);
									VectorClear(d_rt);
									VectorClear(d_up);
									return qtrue;
								}
							}
						}
					}
				}
			}
		}
		VectorCopy(veh_cent->lerpOrigin, start);
		AngleVectors(veh_cent->lerpAngles, d_f, d_rt, d_up);
	}
	return qfalse;
}

//calc the muzzle point from the e-web itself
static void CG_CalcEWebmuzzlePoint(centity_t* cent, vec3_t start, vec3_t d_f, vec3_t d_rt, vec3_t d_up)
{
	const int bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*cannonflash");

	assert(bolt != -1);

	if (bolt != -1)
	{
		mdxaBone_t boltMatrix = { 0 };

		trap->G2API_GetBoltMatrix_NoRecNoRot(cent->ghoul2, 0, bolt, &boltMatrix, cent->lerpAngles, cent->lerpOrigin,
			cg.time, NULL, cent->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, start);
		BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, d_f);

		//these things start the shot a little inside the bbox to assure not starting in something solid
		VectorMA(start, -16.0f, d_f, start);

		//I guess
		VectorClear(d_rt); //don't really need this, do we?
		VectorClear(d_up); //don't really need this, do we?
	}
}

/*
=================
CG_`Entity
=================
*/
#define MAX_XHAIR_DIST_ACCURACY	20000.0f
void CG_TraceItem(trace_t* result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int skip_number);

static void CG_ScanForCrosshairEntity(void)
{
	trace_t trace = { 0 };
	vec3_t start = { 0 }, end = { 0 };
	qboolean b_veh_check_trace_from_cam_pos = qfalse;

	int ignoreEnt = cg.predictedPlayerState.clientNum;

	if (cg_dynamicCrosshair.integer)
	{
		vec3_t d_f = { 0 }, d_rt = { 0 }, d_up = { 0 };

		// For now we still want to draw the crosshair in relation to the player's world coordinates
		// even if we have a melee weapon/no weapon.
		if (CG_VehicleGunsAimed()) // (2026-12-14) also a swoop's pilot with no gun in hand
		{
			// We're *inside* a vehicle: do the vehicle's crosshair instead.
			const centity_t* veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
			qboolean gunner = qfalse;

			// Pilot: ignore the vehicle entity itself for tracing.
			ignoreEnt = cg.predictedPlayerState.m_iVehicleNum;
			gunner = CG_CalcVehiclemuzzlePoint(cg.predictedPlayerState.m_iVehicleNum, start, d_f, d_rt, d_up);

			if (veh->m_pVehicle &&
				veh->m_pVehicle->m_pVehicleInfo &&
				veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER &&
				cg.distanceCull > MAX_XHAIR_DIST_ACCURACY &&
				!gunner)
			{
				// On huge maps, the crosshair gets inaccurate at close range,
				// so we'll do an extra G2 trace from the camera position to see if we hit
				// anything closer and auto-aim at it if so.
				b_veh_check_trace_from_cam_pos = qtrue;
			}
		}
		else if (cg.snap->ps.weapon == WP_EMPLACED_GUN &&
			cg.snap->ps.emplacedIndex &&
			cg_entities[cg.snap->ps.emplacedIndex].ghoul2 &&
			cg_entities[cg.snap->ps.emplacedIndex].currentState.weapon == WP_NONE)
		{
			// Locked into our e-web, calc the muzzle from it.
			CG_CalcEWebmuzzlePoint(&cg_entities[cg.snap->ps.emplacedIndex], start, d_f, d_rt, d_up);
		}
		else if (CG_PlayerAimRay(start, d_f))
		{
			// g_aimConverge (2026-12-21): the shot goes at what the middle of the screen is on, so the crosshair marks
			// that point (before: where a shot from the muzzle along the view angles would land, while the server aimed
			// along the line from the eyes)
		}
		else
		{
			if (cg.snap->ps.weapon == WP_EMPLACED_GUN && cg.snap->ps.emplacedIndex)
			{
				vec3_t pitch_constraint = { 0 };

				ignoreEnt = cg.snap->ps.emplacedIndex;

				if (cg.renderingThirdPerson)
				{
					VectorCopy(cg.predictedPlayerState.viewangles, pitch_constraint);
				}
				else
				{
					VectorCopy(cg.refdef.viewangles, pitch_constraint);
				}

				if (pitch_constraint[PITCH] > 40.0f)
				{
					pitch_constraint[PITCH] = 40.0f;
				}

				AngleVectors(pitch_constraint, d_f, d_rt, d_up);
			}
			else
			{
				vec3_t pitchConstraint = { 0 };

				if (cg.renderingThirdPerson)
				{
					VectorCopy(cg.predictedPlayerState.viewangles, pitchConstraint);
				}
				else
				{
					VectorCopy(cg.refdef.viewangles, pitchConstraint);
				}

				AngleVectors(pitchConstraint, d_f, d_rt, d_up);
			}

			CG_CalcmuzzlePoint(cg.snap->ps.clientNum, start);
		}

		VectorMA(start, cg.distanceCull, d_f, end);
	}
	else
	{
		VectorCopy(cg.refdef.vieworg, start);
		VectorMA(start, 131072.0f, cg.refdef.viewaxis[0], end);
	}

	if (cg_dynamicCrosshair.integer && cg_dynamicCrosshairPrecision.integer)
	{
		// Do a trace with ghoul2 models in mind.
		CG_G2Trace(&trace, start, vec3_origin, vec3_origin, end, ignoreEnt, CONTENTS_SOLID | CONTENTS_BODY);

		if (b_veh_check_trace_from_cam_pos)
		{
			// This MUST stay up to date with the method used in WP_VehCheckTraceFromCamPos.
			const centity_t* veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
			trace_t extra_trace = { 0 };
			vec3_t view_dir2_end = { 0 }, extra_end = { 0 };
			const float min_auto_aim_dist =
				Distance(veh->lerpOrigin, cg.refdef.vieworg) +
				veh->m_pVehicle->m_pVehicleInfo->length / 2.0f +
				200.0f;

			VectorSubtract(end, cg.refdef.vieworg, view_dir2_end);
			VectorNormalize(view_dir2_end);
			VectorMA(cg.refdef.vieworg, MAX_XHAIR_DIST_ACCURACY, view_dir2_end, extra_end);

			CG_G2Trace(&extra_trace, cg.refdef.vieworg, vec3_origin, vec3_origin, extra_end,
				ignoreEnt, CONTENTS_SOLID | CONTENTS_BODY);

			if (!extra_trace.allsolid && !extra_trace.startsolid)
			{
				if (extra_trace.fraction < 1.0f)
				{
					const float extra_dist = extra_trace.fraction * MAX_XHAIR_DIST_ACCURACY;
					const float main_dist = trace.fraction * cg.distanceCull;

					if (extra_dist > min_auto_aim_dist)
					{
						if (extra_dist - Distance(veh->lerpOrigin, cg.refdef.vieworg) < main_dist)
						{
							// This trace hit *something* that's closer than the thing the main trace hit,
							// so use this result instead.
							memcpy(&trace, &extra_trace, sizeof(trace_t));
						}
					}
				}
			}
		}
	}
	else
	{
		CG_Trace(&trace, start, vec3_origin, vec3_origin, end, ignoreEnt, CONTENTS_SOLID | CONTENTS_BODY);
	}

	if (trace.entityNum < MAX_CLIENTS)
	{
		if (CG_IsMindTricked(cg_entities[trace.entityNum].currentState.trickedentindex,
			cg_entities[trace.entityNum].currentState.trickedentindex2,
			cg_entities[trace.entityNum].currentState.trickedentindex3,
			cg_entities[trace.entityNum].currentState.trickedentindex4,
			cg.snap->ps.clientNum))
		{
			if (cg.crosshairclientNum == trace.entityNum)
			{
				cg.crosshairclientNum = ENTITYNUM_NONE;
				cg.crosshairClientTime = 0;
			}

			CG_DrawCrosshair(trace.endpos, 0);

			// This entity is mind-tricking the current client, so don't render it as a target.
			return;
		}
	}

	if (cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR)
	{
		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			const centity_t* veh = &cg_entities[trace.entityNum];

			cg.crosshairclientNum = trace.entityNum;
			cg.crosshairClientTime = cg.time;

			if (veh->currentState.eType == ET_NPC &&
				veh->currentState.NPC_class == CLASS_VEHICLE &&
				veh->currentState.owner < MAX_CLIENTS)
			{
				// Draw the name of the pilot instead.
				cg.crosshairclientNum = veh->currentState.owner;
				cg.crosshairVehNum = veh->currentState.number;
				cg.crosshairVehTime = cg.time;
			}

			CG_DrawCrosshair(trace.endpos, 1);
		}
		else
		{
			CG_DrawCrosshair(trace.endpos, 0);
		}
	}

	if (trace.entityNum >= MAX_CLIENTS)
	{
		return;
	}

	// If the player is in fog, don't show it.
	const int content = CG_PointContents(trace.endpos, 0);
	if (content & CONTENTS_FOG)
	{
		return;
	}

	// Update the fade timer.
	cg.crosshairclientNum = trace.entityNum;
	cg.crosshairClientTime = cg.time;
}

static void CG_SanitizeString(const char* in, char* out)
{
	int i = 0;
	int r = 0;

	if (!in || !out) {
		if (out) out[0] = 0;
		return;
	}

	while (in[i])
	{
		if (i >= 128 - 1)
		{
			//the ui truncates the name here..
			break;
		}

		if (in[i] == '^')
		{
			if (in[i + 1] >= 48 && //'0'
				in[i + 1] <= 57) //'9'
			{
				//only skip it if there's a number after it for the color
				i += 2;
				continue;
			}
			//just skip the ^
			i++;
			continue;
		}

		if (in[i] < 32)
		{
			i++;
			continue;
		}

		out[r] = in[i];
		r++;
		i++;
	}
	out[r] = 0;
}

int next_vischeck[MAX_GENTITIES];
qboolean currently_visible[MAX_GENTITIES];

static qboolean CG_CheckClientVisibility(const centity_t* cent)
{
	trace_t trace = { 0 };
	vec3_t start = { 0 }, end = { 0 }; //, forward, right, up;

	if (next_vischeck[cent->currentState.number] > cg.time)
	{
		return currently_visible[cent->currentState.number];
	}

	next_vischeck[cent->currentState.number] = cg.time + 500 + Q_irand(500, 1000);

	VectorCopy(cg.refdef.vieworg, start);
	start[2] += 42;

	VectorCopy(cent->lerpOrigin, end);
	end[2] += 42;

	CG_Trace(&trace, start, NULL, NULL, end, cg.clientNum, MASK_PLAYERSOLID);

	const centity_t* traceEnt = &cg_entities[trace.entityNum];

	if (traceEnt == cent || trace.fraction == 1.0f)
	{
		currently_visible[cent->currentState.number] = qtrue;
		return qtrue;
	}

	currently_visible[cent->currentState.number] = qfalse;
	return qfalse;
}

static void CG_DrawCrosshairItem(void)
{
#endif

	if (!cg_DrawCrosshairItem.integer)
	{
		return;
	}

#ifdef SP_GAME
	if (in_camera)
	{
		return;
	}

	CG_ScanForCrosshairEntity(scan_all);
#else
	// scan the known entities to see if the crosshair is sighted on one
	CG_ScanForCrosshairEntity();
#endif

	if (cg_entities[cg.crosshairclientNum].currentState.eType == ET_ITEM)
	{
		vec3_t diff = { 0 };
		VectorSubtract(cg_entities[cg.crosshairclientNum].lerpOrigin, cg.refdef.vieworg, diff);

		float distSq = VectorLengthSquared(diff);

		// Only show hint if within 256 units
		if (distSq < (256.0f * 256.0f))
		{
			CG_DrawPic(50, 285, 32, 32, cgs.media.useableHint);
#ifdef SP_GAME
			return;
		}
	}

	cgi_R_SetColor(nullptr);
}

/*
=====================
CG_DrawCrosshairNames
=====================
*/
static const char* GetFullName(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return "";
	}

	if (self->fullName && self->fullName[0])
	{
		return self->fullName;
	}
	return "";
}

static void CG_DrawCrosshairBackupNames()
{
	constexpr qboolean scan_all = qfalse;

	if (in_camera)
	{
		return;
	}
	if (!cg_drawCrosshairNames.integer)
	{
		return;
	}

	CG_ScanForCrosshairEntity(scan_all);

	if (g_crosshairEntNum <= 0 || g_crosshairEntNum >= MAX_GENTITIES)
	{
		return;
	}
	gentity_t* CrosshairEnt = &g_entities[g_crosshairEntNum];

	if (!CrosshairEnt || !CrosshairEnt->client)
	{
		return;
	}

	if (CrosshairEnt->health <= 0)
	{
		return;
	}

	if (CrosshairEnt->client->ps.powerups[PW_CLOAKED])
	{
		return;
	}

	vec3_t diff = {};
	VectorSubtract(cg_entities[g_crosshairEntNum].lerpOrigin, cg.refdef.vieworg, diff);

	centity_t* cent = &cg_entities[g_crosshairEntNum];

	// drawn over the head with the overhead bars' anchor, scale and fade (CG_DrawOverheadName)

	vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };

	if (cg_crosshairIdentifyTarget.integer)
	{
		float distSq = VectorLengthSquared(diff);

		if (distSq < (256.0f * 256.0f))
		{
			if (CrosshairEnt->client)
			{
				switch (CrosshairEnt->client->NPC_class)
				{
				case CLASS_REBEL:
					if (Q_stricmp("rosh_penin_noforce", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Rosh Penin"), color);
					}
					else if (Q_stricmp("rosh_penin", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Jedi Rosh"), color);
					}
					else if (Q_stricmp("rosh_dark", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Rosh"), color);
					}
					else if (Q_stricmp("chewie", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Chewbacca"), color);
					}
					else if (Q_stricmp("chewie_cin", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Chewbacca"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Rebel"), color);
					}
					break;
				case CLASS_JEDI:
					if (Q_stricmp("rosh_penin_noforce", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Rosh Penin"), color);
					}
					else if (Q_stricmp("rosh_penin", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Jedi Rosh"), color);
					}
					else if (Q_stricmp("rosh_dark", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Rosh"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Jedi Knight"), color);
					}
					break;
				case CLASS_KYLE:
					if (Q_stricmp("kyle", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("kyle2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("Kyle_boss", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("KyleJK2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("Kyle_JKA", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("Kyle_MOD", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("kyle Katarn"), color);
					}
					else if (Q_stricmp("jedi_kyle", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Master Katarn"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Jedi Master"), color);
					}
					break;
				case CLASS_WOOKIE:
					CG_DrawOverheadName(cent, va("Chewie"), color);
					break;
				case CLASS_YODA:
					CG_DrawOverheadName(cent, va("Master Yoda"), color);
					break;
				case CLASS_LUKE:
					if (Q_stricmp("luke", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("luke2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_JKA1", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_JKA2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("LukeJK2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_MOD1", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_MOD2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_EOC1", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("Luke_EOC2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Luke Skywalker"), color);
					}
					else if (Q_stricmp("jedi_luke", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Master Skywalker"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Jedi GrandMaster"), color);
					}
					break;
				case CLASS_JAN:
					CG_DrawOverheadName(cent, va("Jan Ors"), color);
					break;
				case CLASS_MONMOTHA:
					CG_DrawOverheadName(cent, va("Monmothma"), color);
					break;
				case CLASS_MORGANKATARN:
					CG_DrawOverheadName(cent, va("Morgan Katarn"), color);
					break;
				case CLASS_GONK:
					if (Q_stricmp("gonk", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("gonk"), color);
					}
					else if (Q_stricmp("gonk2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("gonk"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("gonk"), color);
					}
					break;
				case CLASS_CLONETROOPER:
					CG_DrawOverheadName(cent, va("CloneTrooper"), color);
					break;
				case CLASS_STORMCOMMANDO:
					CG_DrawOverheadName(cent, va("StormCommando"), color);
					break;
				case CLASS_OBJECT:
					//
					break;
				case CLASS_STORMTROOPER:
					if (Q_stricmp("human_merc", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_bow", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_rep", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_flc", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_cnc", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_bow2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_rep2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_flc2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("human_merc_key", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mercenary"), color);
					}
					else if (Q_stricmp("lannik_racto", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("lannik racto"), color);
					}
					else if (Q_stricmp("STCommander", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Storm Commander"), color);
					}
					else if (Q_stricmp("STOfficer", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("STOfficer2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Storm Officer"), color);
					}
					else if (Q_stricmp("StormPilot", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("StormPilot2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Storm Pilot"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Stormtrooper"), color);
					}
					break;
				case CLASS_SWAMPTROOPER:
					CG_DrawOverheadName(cent, va("Swamptrooper"), color);
					break;
				case CLASS_IMPWORKER:
					CG_DrawOverheadName(cent, va("ImpWorker"), color);
					break;
				case CLASS_IMPERIAL:
					if (Q_stricmp("Galak", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Galak"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Imperial"), color);
					}
					break;
				case CLASS_GALAKMECH:
					CG_DrawOverheadName(cent, va("GalakMech"), color);
					break;
				case CLASS_SHADOWTROOPER:
					CG_DrawOverheadName(cent, va("Shadowtrooper"), color);
					break;
				case CLASS_COMMANDO:
					CG_DrawOverheadName(cent, va("Commando"), color);
					break;
				case CLASS_TAVION:
					if (Q_stricmp("Tavion", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Master Tavion"), color);
					}
					else if (Q_stricmp("Tavion2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Darth Tavion"), color);
					}
					else if (Q_stricmp("Sith6", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Tavion"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Sith Boss"), color);
					}
					break;
				case CLASS_ALORA:
					if (Q_stricmp("alora", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Master alora"), color);
					}
					else if (Q_stricmp("Sith5", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Alora"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Sith Warrior"), color);
					}
					break;
				case CLASS_DESANN:
					if (Q_stricmp("Desann", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Lord Desann"), color);
					}
					else if (Q_stricmp("Sith7", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Desann"), color);
					}
					else if (Q_stricmp("Darth_Vader", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Darth Vader"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Sith Master"), color);
					}
					break;
				case CLASS_VADER:
					if (Q_stricmp("Darth Vader", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Lord Vader"), color);
					}
					else if (Q_stricmp("Darth_Vader", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Darth Vader"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Darth Vader"), color);
					}
					break;
				case CLASS_REBORN:
					if (Q_stricmp("human_merc", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("scout"), color);
					}
					else if (Q_stricmp("cultist_saber2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_throw2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_med2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_med_throw2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_strong2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_strong_throw2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_all2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("Sith1", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("Sith2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_all_throw2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark cultist"), color);
					}
					else if (Q_stricmp("cultist_saber", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_throw", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_med", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_med_throw", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_strong", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_strong_throw", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_all", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("cultist_saber_all_throw", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Cultist"), color);
					}
					else if (Q_stricmp("Sith3", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("RebornChiss"), color);
					}
					else if (Q_stricmp("cultist", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Cultist Commando"), color);
					}
					else if (Q_stricmp("RebornBoss", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Boss"), color);
					}
					else if (Q_stricmp("Sith8", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Boss"), color);
					}
					else if (Q_stricmp("Sith9", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Rodian"), color);
					}
					else if (Q_stricmp("RebornRodian", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("Sith10", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Trandoshan"), color);
					}
					else if (Q_stricmp("RebornTrandoshan", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("Sith11", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Acrobat"), color);
					}
					else if (Q_stricmp("RebornAcrobat", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Acrobat"), color);
					}
					else if (Q_stricmp("Sith12", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Fencer"), color);
					}
					else if (Q_stricmp("RebornFencer", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Fencer"), color);
					}
					else if (Q_stricmp("rosh_penin_noforce", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Rosh Penin"), color);
					}
					else if (Q_stricmp("rosh_penin", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Jedi Rosh"), color);
					}
					else if (Q_stricmp("Sith4", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Rosh"), color);
					}
					else if (Q_stricmp("rosh_dark", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Dark Rosh"), color);
					}
					else if (Q_stricmp("RebornForceUser", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn ForceUser"), color);
					}
					else if (Q_stricmp("RebornWeequay", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("Reborn", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("reborn_dual", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("reborn_dual2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("reborn_new", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("reborn_new2", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("reborn_staff", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("reborn_staff2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn"), color);
					}
					else if (Q_stricmp("DKothos", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("DKothos"), color);
					}
					else if (Q_stricmp("VKothos", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("VKothos"), color);
					}
					else if (Q_stricmp("RebornMaster", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("RebornMasterDual", CrosshairEnt->NPC_type) == 0
						|| Q_stricmp("RebornMasterStaff", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Reborn Master"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Sith"), color);
					}
					break;
				case CLASS_BOBAFETT:
					CG_DrawOverheadName(cent, va("Bobafett"), color);
					break;
				case CLASS_MANDO:
					if (Q_stricmp("human_merc2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					else if (Q_stricmp("human_merc_bow2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					else if (Q_stricmp("human_merc_rep2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					else if (Q_stricmp("human_merc_flc2", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Mandolorian"), color);
					}
					break;
				case CLASS_ATST:
					CG_DrawOverheadName(cent, va("Vehicle"), color);
					break;
				case CLASS_CLAW:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_FISH:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_FLIER2:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_GLIDER:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_HOWLER:
					CG_DrawOverheadName(cent, va("Howler"), color);
					break;
				case CLASS_MINEMONSTER:
					CG_DrawOverheadName(cent, va("MineMonster"), color);
					break;
				case CLASS_LIZARD:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_SWAMP:
					CG_DrawOverheadName(cent, va("Animal"), color);
					break;
				case CLASS_RANCOR:
					CG_DrawOverheadName(cent, va("Rancor"), color);
					break;
				case CLASS_WAMPA:
					CG_DrawOverheadName(cent, va("Wampa"), color);
					break;
				case CLASS_VEHICLE:
					CG_DrawOverheadName(cent, va("Vehicle"), color);
					break;
				case CLASS_BESPIN_COP:
					CG_DrawOverheadName(cent, va("Bespin Cop"), color);
					break;
				case CLASS_LANDO:
					CG_DrawOverheadName(cent, va("Lando"), color);
					break;
				case CLASS_PRISONER:
					CG_DrawOverheadName(cent, va("Prisoner"), color);
					break;
				case CLASS_GALAK:
					CG_DrawOverheadName(cent, va("Galak"), color);
					break;
				case CLASS_GRAN:
					CG_DrawOverheadName(cent, va("Gran"), color);
					break;
				case CLASS_REELO:
					CG_DrawOverheadName(cent, va("Reelo"), color);
					break;
				case CLASS_MURJJ:
					CG_DrawOverheadName(cent, va("Murjj"), color);
					break;
				case CLASS_RODIAN:
					CG_DrawOverheadName(cent, va("Rodian"), color);
					break;
				case CLASS_TRANDOSHAN:
					CG_DrawOverheadName(cent, va("Trandoshan"), color);
					break;
				case CLASS_UGNAUGHT:
					CG_DrawOverheadName(cent, va("Ugnaught"), color);
					break;
				case CLASS_WEEQUAY:
					CG_DrawOverheadName(cent, va("Weequay"), color);
					break;
				case CLASS_BARTENDER:
					CG_DrawOverheadName(cent, va("Bartender"), color);
					break;
				case CLASS_JAWA:
					CG_DrawOverheadName(cent, va("Jawa"), color);
					break;
				case CLASS_REMOTE:
					CG_DrawOverheadName(cent, va("Remote Droid"), color);
					break;
				case CLASS_SEEKER:
					CG_DrawOverheadName(cent, va("Seeker Droid"), color);
					break;
				case CLASS_PROTOCOL:
					CG_DrawOverheadName(cent, va("Protocol Droid"), color);
					break;
				case CLASS_R2D2:
					CG_DrawOverheadName(cent, va("R2 Astromech Droid"), color);
					break;
				case CLASS_PROBE:
					CG_DrawOverheadName(cent, va("Probe Droid"), color);
					break;
				case CLASS_R5D2:
					CG_DrawOverheadName(cent, va("R5 Astromech Droid"), color);
					break;
				case CLASS_ASSASSIN_DROID:
					CG_DrawOverheadName(cent, va("Assassin droid"), color);
					break;
				case CLASS_SABER_DROID:
					CG_DrawOverheadName(cent, va("Saber Droid"), color);
					break;
				case CLASS_TUSKEN:
					CG_DrawOverheadName(cent, va("Tusken"), color);
					break;
				case CLASS_MARK1:
					CG_DrawOverheadName(cent, va("Droid"), color);
					break;
				case CLASS_MARK2:
					CG_DrawOverheadName(cent, va("Droid"), color);
					break;
				case CLASS_DROIDEKA:
					if (Q_stricmp("Droideka_trooper", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Droideka"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Droideka"), color);
					}
					break;
				case CLASS_BATTLEDROID:
					if (Q_stricmp("Battle_Trooper", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Battle Droid"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Battle Droid"), color);
					}
					break;
				case CLASS_SBD:
					if (Q_stricmp("SBD_Trooper", CrosshairEnt->NPC_type) == 0)
					{
						CG_DrawOverheadName(cent, va("Super Battle Droid"), color);
					}
					else
					{
						CG_DrawOverheadName(cent, va("Super Battle Droid"), color);
					}
					break;
				default:
					CG_DrawOverheadName(cent, va("Unknown"), color);
					break;
				}
				VectorCopy4(colorTable[CT_WHITE], color);
			}
		}
	}
}

static void CG_DrawCrosshairNames(void)
{
	constexpr qboolean scan_all = qfalse;

	if (in_camera)
	{
		return;
	}
	if (!cg_drawCrosshairNames.integer)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	{
		return;
	}

	CG_ScanForCrosshairEntity(scan_all);

	if (g_crosshairEntNum <= 0 || g_crosshairEntNum >= MAX_GENTITIES)
	{
		return;
	}
	gentity_t* CrosshairEnt = &g_entities[g_crosshairEntNum];

	if (!CrosshairEnt || !CrosshairEnt->client)
	{
		return;
	}

	if (CrosshairEnt->health <= 0)
	{
		return;
	}

	if (CrosshairEnt->client->ps.powerups[PW_CLOAKED])
	{
		return;
	}

	// SJE: names (and the backup names) only for a character within 256 units of the view
	if (DistanceSquared(cg_entities[g_crosshairEntNum].lerpOrigin, cg.refdef.vieworg) > 256.0f * 256.0f)
	{
		return;
	}

	const char* name = GetFullName(CrosshairEnt);

	if (!name || !name[0])
	{
		CG_DrawCrosshairBackupNames();
		return;
	}

	vec3_t diff = {};
	VectorSubtract(cg_entities[g_crosshairEntNum].lerpOrigin, cg.refdef.vieworg, diff);

	centity_t* cent = &cg_entities[g_crosshairEntNum];

	// drawn over the head with the overhead bars' anchor, scale and fade (CG_DrawOverheadName)

	vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };

	if (cg_crosshairIdentifyTarget.integer)
	{
		float distSq = VectorLengthSquared(diff);

		if (distSq < (256.0f * 256.0f))
		{
			if (CrosshairEnt->client && name)
			{
				switch (CrosshairEnt->client->playerTeam)
				{
				case TEAM_ENEMY:
					VectorCopy4(colorTable[CT_RED], color);
					break;

				case TEAM_NEUTRAL:
					VectorCopy4(colorTable[CT_WHITE], color);
					break;

				case TEAM_PLAYER:
					VectorCopy4(colorTable[CT_GREEN], color);
					break;

				case TEAM_SOLO:
					VectorCopy4(colorTable[CT_BLUE], color);
					break;

				case TEAM_FREE:
					VectorCopy4(colorTable[CT_YELLOW], color);
					break;

				default:
					VectorCopy4(colorTable[CT_WHITE], color);
					break;
				}
			}
		}
	}

	CG_DrawOverheadName(cent, name, color);
}

//--------------------------------------------------------------
static void CG_DrawActivePowers()
//--------------------------------------------------------------
{
	constexpr int icon_size = 20;
	constexpr int icon_size2 = 10;
	constexpr int icon_size3 = 60;
	constexpr int startx = icon_size2 * 2 + 16;
	constexpr int starty = SCREEN_HEIGHT - icon_size3 * 2;

	constexpr int endx = icon_size;
	constexpr int endy = icon_size;

	if (cg.zoomMode)
	{
		//don't display over zoom mask
		return;
	}
#else
		}
	}

	trap->R_SetColor(NULL);
}

/*
=====================
CG_DrawCrosshairNames
=====================
*/
// SJE: the use icon on a living gonk (an NPC, or a player playing one) under the crosshair within 256 units:
// using it gives a bacta canister (TryUse, game side; the gonk's recharge time is only known there).
static void CG_DrawGonkHint(void)
{
	if (in_camera || !cg.snap)
	{
		return;
	}
	CG_ScanForCrosshairEntity();
	const int idx = cg.crosshairclientNum;
	if (cg.crosshairClientTime != cg.time || idx < 0 || idx >= ENTITYNUM_WORLD || idx == cg.snap->ps.clientNum)
	{
		return;
	}
	const centity_t* cent = &cg_entities[idx];
	if (cent->currentState.eFlags & EF_DEAD)
	{
		return;
	}
	if (cent->currentState.eType == ET_NPC ? cent->currentState.NPC_class != CLASS_GONK
		: idx >= MAX_CLIENTS || cent->currentState.botclass != BCLASS_GONK)
	{
		return;
	}
	if (DistanceSquared(cent->lerpOrigin, cg.refdef.vieworg) > 256.0f * 256.0f)
	{
		return;
	}
	trap->R_SetColor(NULL);
	CG_DrawPic(50, 285, 32, 32, cgs.media.useableHint);
}

// Missions (2026-11-30): the use icon on a gun the player takes with the use key (BG_ItemNeedsUse), as SP's
// CG_DrawCrosshairItem: under the crosshair within 256 units, or touching it; only one he can take (BG_CanItemBeGrabbed)
static void CG_DrawWeaponUseHint(void)
{
	if (in_camera || !cg.snap || cgs.gametype != GT_SINGLE_PLAYER || cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}
	for (int i = 0; i < cg.snap->numEntities; i++)
	{
		const centity_t* cent = &cg_entities[cg.snap->entities[i].number];
		const entityState_t* es = &cent->currentState;
		vec3_t dir = { 0 };

		if (es->eType != ET_ITEM || es->eFlags & (EF_NODRAW | EF_ITEMPLACEHOLDER)
			|| !BG_ItemNeedsUse(cgs.gametype, es) || !BG_CanItemBeGrabbed(cgs.gametype, es, &cg.predictedPlayerState))
		{
			continue;
		}
		VectorSubtract(cent->lerpOrigin, cg.refdef.vieworg, dir);
		if (VectorNormalize(dir) > 256.0f)
		{
			continue;
		}
		if (DotProduct(dir, cg.refdef.viewaxis[0]) > 0.97f
			|| BG_PlayerTouchesItem(&cg.predictedPlayerState, es, cg.time))
		{
			trap->R_SetColor(NULL);
			CG_DrawPic(50, 285, 32, 32, cgs.media.useableHint);
			return;
		}
	}
}

// The use icon on an NPC / bot the player can talk to now (pazaak / shop): the server decides by the pazaak rules
// (g_pazaak.c Shop_TalkHint, FLAG_TALKHINT in ps.userInt3); and, as SP's CG_UseIcon, while the use key would do
// something - a use trigger he stands in, a panel in reach (g_utils.c G_UseHint, FLAG_USEHINT)
static void CG_DrawTalkHint(void)
{
	if (in_camera || !cg.snap || !(cg.snap->ps.userInt3 & (1 << FLAG_TALKHINT | 1 << FLAG_USEHINT)))
	{
		return;
	}
	trap->R_SetColor(NULL);
	CG_DrawPic(50, 285, 32, 32, cgs.media.useableHint);
}

static void CG_DrawCrosshairNames(void)
{
	char      sanitized[1024] = { 0 };
	qboolean  is_veh = qfalse;

	// No crosshair names during cameras/cutscenes
	if (in_camera)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	{
		return;
	}

	// Feature disabled
	if (cg_drawCrosshairNames.integer == 0)
	{
		return;
	}

	// Update crosshair target
	CG_ScanForCrosshairEntity();

	// Validate base target index (entity index space)
	if (cg.crosshairclientNum < 0 || cg.crosshairclientNum >= ENTITYNUM_WORLD)
	{
		return;
	}

	// Vehicle pilot handling: if we're aiming at a vehicle with a player pilot,
	// show the pilot's name instead and remember the vehicle.
	{
		centity_t* veh = &cg_entities[cg.crosshairclientNum];

		if (veh->currentState.eType == ET_NPC &&
			veh->currentState.NPC_class == CLASS_VEHICLE &&
			veh->currentState.owner >= 0 &&
			veh->currentState.owner < MAX_CLIENTS)
		{
			cg.crosshairclientNum = veh->currentState.owner;
			cg.crosshairVehNum = veh->currentState.number;
			cg.crosshairVehTime = cg.time;
			is_veh = qtrue;
		}
	}

	// Re‑validate after possible remap to pilot (still entity index space)
	if (cg.crosshairclientNum < 0 || cg.crosshairclientNum >= ENTITYNUM_WORLD)
	{
		return;
	}

	// Cloaked targets do not show names
	if ((cg_entities[cg.crosshairclientNum].currentState.powerups & (1 << PW_CLOAKED)) != 0)
	{
		return;
	}

	// Fade colour for crosshair name
	const float* color = CG_FadeColor(cg.crosshairClientTime, 1000);
	if (color == NULL)
	{
		trap->R_SetColor(NULL);
		return;
	}

	const char* name = NULL;
	const centity_t* cent = NULL;
	int npcName = 0; // an NPC's name from the server (CS_NPC_NAMES), 1 + its number

	// Local index and safe guards
	const int idx = cg.crosshairclientNum;
	const qboolean isClient = (idx >= 0 && idx < MAX_CLIENTS) ? qtrue : qfalse;
	const qboolean isEntity = (idx >= 0 && idx < ENTITYNUM_WORLD) ? qtrue : qfalse;
	vec3_t diff = { 0 };
	if (isEntity == qfalse)
	{
		trap->R_SetColor(NULL);
		return; // no character under the crosshair (idx -1 read cg_entities[-1])
	}
	VectorSubtract(cg_entities[idx].lerpOrigin, cg.refdef.vieworg, diff);

	float distSq = VectorLengthSquared(diff);
	// SJE: names only for a character within 256 units of the view
	if (distSq > 256.0f * 256.0f)
	{
		trap->R_SetColor(NULL);
		return;
	}
	if (isClient == qtrue)
	{
		if (cgs.clientinfo[idx].infoValid != 0)
		{
			name = cgs.clientinfo[idx].cleanname;
		}
	}
	else if (isEntity == qtrue)
	{
		cent = &cg_entities[idx];

		// (2026-12-22) An NPC: the name the server picked as SP does (NPC_spawn.c NPC_NameUpdate), "(NPC)" = by his class
		// below. It was npcClient->cleanname, which nothing sets: always empty, so no NPC's name was ever drawn.
		if (cent->currentState.eType == ET_NPC)
		{
			if (cent->currentState.eFlags & EF_DEAD)
			{
				trap->R_SetColor(NULL);
				return; // as SP
			}
			npcName = cent->currentState.userInt1 & NPC_NAME_INDEX;
			if (npcName > MAX_NPC_NAMES)
			{
				npcName = 0;
			}
			name = npcName ? CG_ConfigString(CS_NPC_NAMES + npcName - 1) : "(NPC)";
		}
		else
		{
			name = NULL;
		}
	}

	// Nothing valid to draw
	if (name == NULL || name[0] == '\0')
	{
		trap->R_SetColor(NULL);
		return;
	}

	// Sanitize name for drawing
	CG_SanitizeString(name, sanitized);

	// Vehicle pilot label
	if (is_veh == qtrue)
	{
		vec4_t tcolor = { 0.0f, 0.0f, 0.0f, 0.0f };

		// Use the fade colour as the text colour for the pilot label
		tcolor[0] = color[0];
		tcolor[1] = color[1];
		tcolor[2] = color[2];
		tcolor[3] = color[3];

		char str[MAX_STRING_CHARS] = { 0 };
		Com_sprintf(str, sizeof(str), "%s (pilot)", sanitized);

		CG_DrawProportionalString(320, 170, str, UI_CENTER, tcolor);
	}
	// NPC class‑based labels
	else if (isEntity == qtrue && cg_entities[idx].currentState.eType == ET_NPC)
	{
		const centity_t* ncent = &cg_entities[idx];

		// the name from the server, in SP's colours (cg_draw.cpp CG_DrawCrosshairNames), over his head as a player's
		if (npcName)
		{
			const float* npcColor = colorTable[CT_WHITE];

			// own names in the colour of his side, those by class white
			if (cent->currentState.userInt1 & NPC_NAME_OWN)
			{
				switch (cent->currentState.teamowner)
				{
				case NPCTEAM_ENEMY:
					npcColor = colorTable[CT_RED];
					break;
				case NPCTEAM_PLAYER:
					npcColor = colorTable[CT_GREEN];
					break;
				case NPCTEAM_SOLO:
					npcColor = colorTable[CT_BLUE];
					break;
				case NPCTEAM_FREE:
					npcColor = colorTable[CT_YELLOW];
					break;
				default:
					break;
				}
			}
			CG_DrawOverheadName(cent, sanitized, npcColor);
		}
		// Only show if within 256 units
		else if (distSq < (256.0f * 256.0f))
		{
			switch (ncent->currentState.NPC_class)
			{
			case CLASS_REBEL:
				CG_DrawOverheadName(&cg_entities[idx], "Rebel", colorTable[CT_GREEN]);       break;
			case CLASS_WOOKIE:
				CG_DrawOverheadName(&cg_entities[idx], "Wookie", colorTable[CT_GREEN]);       break;
			case CLASS_JEDI:
				CG_DrawOverheadName(&cg_entities[idx], "Jedi Knight", colorTable[CT_CYAN]);        break;
			case CLASS_KYLE:
				CG_DrawOverheadName(&cg_entities[idx], "kyle Katarn", colorTable[CT_VLTPURPLE1]);  break;
			case CLASS_YODA:
				CG_DrawOverheadName(&cg_entities[idx], "Master Yoda", colorTable[CT_VLTPURPLE1]);  break;
			case CLASS_LUKE:
				CG_DrawOverheadName(&cg_entities[idx], "Luke Skywalker", colorTable[CT_VLTPURPLE1]);  break;
			case CLASS_JAN:
				CG_DrawOverheadName(&cg_entities[idx], "Jan Ors", colorTable[CT_MAGENTA]);     break;
			case CLASS_MONMOTHA:
				CG_DrawOverheadName(&cg_entities[idx], "Monmothma", colorTable[CT_GREEN]);       break;
			case CLASS_MORGANKATARN:
				CG_DrawOverheadName(&cg_entities[idx], "Morgan Katarn", colorTable[CT_LTORANGE]);    break;
			case CLASS_GONK:
				CG_DrawOverheadName(&cg_entities[idx], "gonk", colorTable[CT_LTORANGE]);    break;
			case CLASS_STORMTROOPER:
			case CLASS_CLONETROOPER:
			case CLASS_STORMCOMMANDO:
				CG_DrawOverheadName(&cg_entities[idx], "Trooper", colorTable[CT_RED]);         break;
			case CLASS_SWAMPTROOPER:
				CG_DrawOverheadName(&cg_entities[idx], "Swamptrooper", colorTable[CT_RED]);         break;
			case CLASS_IMPWORKER:
				CG_DrawOverheadName(&cg_entities[idx], "ImpWorker", colorTable[CT_RED]);         break;
			case CLASS_IMPERIAL:
				CG_DrawOverheadName(&cg_entities[idx], "Imperial", colorTable[CT_RED]);         break;
			case CLASS_GALAKMECH:
				CG_DrawOverheadName(&cg_entities[idx], "GalakMech", colorTable[CT_RED]);         break;
			case CLASS_SHADOWTROOPER:
				CG_DrawOverheadName(&cg_entities[idx], "Shadowtrooper", colorTable[CT_DKRED1]);      break;
			case CLASS_COMMANDO:
				CG_DrawOverheadName(&cg_entities[idx], "Commando", colorTable[CT_RED]);         break;
			case CLASS_TAVION:
				CG_DrawOverheadName(&cg_entities[idx], "Tavion", colorTable[CT_VLTPURPLE1]);  break;
			case CLASS_ALORA:
				CG_DrawOverheadName(&cg_entities[idx], "Alora", colorTable[CT_VLTPURPLE1]);  break;
			case CLASS_DESANN:
				CG_DrawOverheadName(&cg_entities[idx], "Desann", colorTable[CT_VLTPURPLE1]);  break;
			case CLASS_REBORN:
				CG_DrawOverheadName(&cg_entities[idx], "Reborn", colorTable[CT_VLTPURPLE1]);  break;
			case CLASS_BOBAFETT:
				CG_DrawOverheadName(&cg_entities[idx], "Bobafett", colorTable[CT_LTORANGE]);    break;
			case CLASS_MANDO:
				CG_DrawOverheadName(&cg_entities[idx], "Mandolorian", colorTable[CT_VLTPURPLE1]);  break;
			case CLASS_ATST:
				CG_DrawOverheadName(&cg_entities[idx], "ATST", colorTable[CT_BLUE]);        break;
			case CLASS_HOWLER:
				CG_DrawOverheadName(&cg_entities[idx], "Howler", colorTable[CT_MDGREY]);      break;
			case CLASS_MINEMONSTER:
				CG_DrawOverheadName(&cg_entities[idx], "MineMonster", colorTable[CT_MDGREY]);      break;
			case CLASS_RANCOR:
				CG_DrawOverheadName(&cg_entities[idx], "Rancor", colorTable[CT_MDGREY]);      break;
			case CLASS_WAMPA:
				CG_DrawOverheadName(&cg_entities[idx], "Wampa", colorTable[CT_MDGREY]);      break;
			case CLASS_VEHICLE:
				CG_DrawOverheadName(&cg_entities[idx], "Vehicle", colorTable[CT_BLUE]);        break;
			case CLASS_BESPIN_COP:
				CG_DrawOverheadName(&cg_entities[idx], "Bespin Cop", colorTable[CT_GREEN]);       break;
			case CLASS_LANDO:
				CG_DrawOverheadName(&cg_entities[idx], "Lando", colorTable[CT_GREEN]);       break;
			case CLASS_PRISONER:
				CG_DrawOverheadName(&cg_entities[idx], "Prisoner", colorTable[CT_GREEN]);       break;
			case CLASS_GALAK:
				CG_DrawOverheadName(&cg_entities[idx], "Galak", colorTable[CT_RED]);         break;
			case CLASS_GRAN:
				CG_DrawOverheadName(&cg_entities[idx], "Gran", colorTable[CT_RED]);         break;
			case CLASS_REELO:
				CG_DrawOverheadName(&cg_entities[idx], "Reelo", colorTable[CT_RED]);         break;
			case CLASS_MURJJ:
				CG_DrawOverheadName(&cg_entities[idx], "Murjj", colorTable[CT_RED]);         break;
			case CLASS_RODIAN:
				CG_DrawOverheadName(&cg_entities[idx], "Rodian", colorTable[CT_RED]);         break;
			case CLASS_TRANDOSHAN:
				CG_DrawOverheadName(&cg_entities[idx], "Trandoshan", colorTable[CT_RED]);         break;
			case CLASS_UGNAUGHT:
				CG_DrawOverheadName(&cg_entities[idx], "Ugnaught", colorTable[CT_GREEN]);       break;
			case CLASS_WEEQUAY:
				CG_DrawOverheadName(&cg_entities[idx], "Weequay", colorTable[CT_RED]);         break;
			case CLASS_BARTENDER:
				CG_DrawOverheadName(&cg_entities[idx], "Bartender", colorTable[CT_BLUE]);        break;
			case CLASS_JAWA:
				CG_DrawOverheadName(&cg_entities[idx], "Jawa", colorTable[CT_MAGENTA]);     break;
			case CLASS_REMOTE:
				CG_DrawOverheadName(&cg_entities[idx], "Remote Droid", colorTable[CT_YELLOW]);      break;
			case CLASS_SEEKER:
				CG_DrawOverheadName(&cg_entities[idx], "Seeker Droid", colorTable[CT_YELLOW]);      break;
			case CLASS_PROTOCOL:
				CG_DrawOverheadName(&cg_entities[idx], "Protocol Droid", colorTable[CT_YELLOW]);      break;
			case CLASS_R2D2:
				CG_DrawOverheadName(&cg_entities[idx], "R2 Astromech Droid", colorTable[CT_YELLOW]);      break;
			case CLASS_PROBE:
				CG_DrawOverheadName(&cg_entities[idx], "Probe Droid", colorTable[CT_YELLOW]);      break;
			case CLASS_R5D2:
				CG_DrawOverheadName(&cg_entities[idx], "R5 Astromech Droid", colorTable[CT_YELLOW]);      break;
			case CLASS_DROIDEKA:
				CG_DrawOverheadName(&cg_entities[idx], "Droideka", colorTable[CT_MAGENTA]);     break;
			case CLASS_BATTLEDROID:
				CG_DrawOverheadName(&cg_entities[idx], "Battle Droid", colorTable[CT_MAGENTA]);     break;
			case CLASS_SBD:
				CG_DrawOverheadName(&cg_entities[idx], "Super Battle Droid", colorTable[CT_MAGENTA]);     break;
			case CLASS_ASSASSIN_DROID:
				CG_DrawOverheadName(&cg_entities[idx], "Assassin droid", colorTable[CT_YELLOW]);      break;
			case CLASS_SABER_DROID:
				CG_DrawOverheadName(&cg_entities[idx], "Saber Droid", colorTable[CT_MAGENTA]);     break;
			case CLASS_TUSKEN:
				CG_DrawOverheadName(&cg_entities[idx], "Tusken", colorTable[CT_VLTORANGE]);   break;
			case CLASS_MARK1:
				CG_DrawOverheadName(&cg_entities[idx], "Droid", colorTable[CT_VLTORANGE]);   break;
			case CLASS_MARK2:
				CG_DrawOverheadName(&cg_entities[idx], "Droid", colorTable[CT_VLTORANGE]);   break;
			default:
				// Intentionally no default label to preserve original behaviour
				break;
			}
		}
	}
	// Non‑NPC targets (players, items, etc.)
	else
	{
		// Only show if within 256 units
		if (distSq < (256.0f * 256.0f))
		{
			// Items: show useable hint icon
			if (isEntity == qtrue && cg_entities[idx].currentState.eType == ET_ITEM)
			{
				CG_DrawPic(50, 285, 32, 32, cgs.media.useableHint);
			}
			else
			{
				// Team‑coloured player names (behaviour preserved)
				if (isClient == qtrue)
				{
					if (cgs.gametype == GT_FFA)
					{
						CG_DrawOverheadName(&cg_entities[idx], sanitized, colorTable[CT_WHITE]);
					}
					else
					{
						if (cgs.clientinfo[idx].team == TEAM_RED)
						{
							CG_DrawOverheadName(&cg_entities[idx], sanitized, colorTable[CT_RED]);
						}
						else if (cgs.clientinfo[idx].team == TEAM_BLUE)
						{
							CG_DrawOverheadName(&cg_entities[idx], sanitized, colorTable[CT_BLUE]);
						}
						else if (cgs.clientinfo[idx].team == TEAM_SPECTATOR)
						{
							CG_DrawOverheadName(&cg_entities[idx], sanitized, colorTable[CT_CYAN]);
						}
						else if (cgs.clientinfo[idx].npcteam == NPCTEAM_PLAYER)
						{
							CG_DrawOverheadName(&cg_entities[idx], sanitized, colorTable[CT_GREEN]);
						}
						else if (cgs.clientinfo[idx].npcteam == NPCTEAM_ENEMY)
						{
							CG_DrawOverheadName(&cg_entities[idx], sanitized, colorTable[CT_RED]);
						}
						else
						{
							CG_DrawOverheadName(&cg_entities[idx], sanitized, colorTable[CT_WHITE]);
						}
					}
				}
				else
				{
					// Not a client and not an NPC with a label — nothing to draw here
				}
			}
		}
	}

	trap->R_SetColor(NULL);
}

//--------------------------------------------------------------
static void CG_DrawActivePowers(void)
//--------------------------------------------------------------
{
	const int icon_size = 20;
	const int icon_size2 = 10;
	const int icon_size3 = 60;
	int i = 0;
	int startx = icon_size2 * 2 + 16;
	int starty = SCREEN_HEIGHT - icon_size3 * 2;

	const int endx = icon_size;
	const int endy = icon_size;

	if (cg.snap->ps.zoomMode)
	{
		//don't display over zoom mask
		return;
	}

	if (cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_SPECTATOR)
	{
		return;
	}

	trap->R_SetColor(NULL);

	while (i < NUM_FORCE_POWERS)
	{
		if (cg.snap->ps.fd.forcePowersActive & 1 << forcePowerSorted[i] &&
			CG_IsDurationPower(forcePowerSorted[i]))
		{
			CG_DrawPic(startx, starty, endx, endy, cgs.media.forcePowerIcons[forcePowerSorted[i]]);
			startx += icon_size + 2; //+2 for spacing
			if (startx + icon_size >= SCREEN_WIDTH - 80)
			{
				startx = icon_size * 2 + 16;
				starty += icon_size + 2;
			}
		}

		i++;
	}
#endif

	//additionally, draw an icon force force rage recovery
	if (cg.snap->ps.SHR_forceRageRecoveryTime > cg.time)
	{
		CG_DrawPic(startx, starty, endx, endy, cgs.media.rageRecShader);
	}
}

//--------------------------------------------------------------
static void CG_DrawRocketLocking(const int lock_ent_num)
//--------------------------------------------------------------
{
#ifdef SP_GAME
	const gentity_t* gent = &g_entities[lock_ent_num];

	if (!gent)
	{
		return;
	}

	int cx = 0, cy = 0;
	vec3_t org = {};

	VectorCopy(gent->currentOrigin, org);
	org[2] += (gent->mins[2] + gent->maxs[2]) * 0.5f;

	if (CG_WorldCoordToScreenCoord(org, &cx, &cy))
	{
		static int old_dif = 0;
		// we care about distance from enemy to eye, so this is good enough
		float sz = Distance(gent->currentOrigin, cg.refdef.vieworg) / 1024.0f;

		if (cg.zoomMode > 0)
		{
			if (cg.overrides.active & CG_OVERRIDE_FOV)
			{
				sz -= (cg.overrides.fov - cg_zoomFov) / 80.0f;
			}
			else if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.snap->ps.weapon == WP_SABER
				|| cg.snap->ps.weapon == WP_MELEE) && cg_truefov.value)
			{
				sz -= (cg_truefov.value - cg_zoomFov) / 80.0f;
			}
			else
			{
				sz -= (cg_fov.value - cg_zoomFov) / 80.0f;
			}
		}
#else
	int cx = 0, cy = 0;
	vec3_t org = { 0 };
	const centity_t* gent = &cg_entities[lock_ent_num];
	vec4_t color = { 0.0f, 0.0f, 0.0f, 0.0f };
	float lock_time_interval = (cgs.gametype == GT_SIEGE ? 2400.0f : 1200.0f) / 16.0f;
	//FIXME: if in a vehicle, use the vehicle's lockOnTime...
	int dif = (cg.time - cg.snap->ps.rocketLockTime) / lock_time_interval;

	if (!cg.snap->ps.rocketLockTime)
	{
		return;
	}

	if (cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.m_iVehicleNum)
	{
		//driving a vehicle
		const centity_t* veh = &cg_entities[cg.snap->ps.m_iVehicleNum];
		if (veh->m_pVehicle)
		{
			const vehWeaponInfo_t* vehWeapon = NULL;
			if (cg.predictedVehicleState.weaponstate == WEAPON_CHARGING_ALT)
			{
				if (veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID > VEH_WEAPON_BASE
					&& veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID < MAX_VEH_WEAPONS)
				{
					vehWeapon = &g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[1].ID];
				}
			}
			else
			{
				if (veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID > VEH_WEAPON_BASE
					&& veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID < MAX_VEH_WEAPONS)
				{
					vehWeapon = &g_vehWeaponInfo[veh->m_pVehicle->m_pVehicleInfo->weapon[0].ID];
				}
			}
			if (vehWeapon != NULL)
			{
				//we are trying to lock on with a valid vehicle weapon, so use *its* locktime, not the hard-coded one
				if (!vehWeapon->iLockOnTime)
				{
					//instant lock-on
					dif = 10.0f;
				}
				else
				{
					//use the custom vehicle lockOnTime
					lock_time_interval = vehWeapon->iLockOnTime / 16.0f;
					dif = (cg.time - cg.snap->ps.rocketLockTime) / lock_time_interval;
				}
			}
		}
	}
	//We can't check to see in pmove if players are on the same team, so we resort
	//to just not drawing the lock if a teammate is the locked on ent
	if (cg.snap->ps.rocketLockIndex >= 0 &&
		cg.snap->ps.rocketLockIndex < ENTITYNUM_NONE)
	{
		const clientInfo_t* ci = NULL;

		if (cg.snap->ps.rocketLockIndex < MAX_CLIENTS)
		{
			ci = &cgs.clientinfo[cg.snap->ps.rocketLockIndex];
		}
		else
		{
			ci = cg_entities[cg.snap->ps.rocketLockIndex].npcClient;
		}

		if (ci)
		{
			if (ci->team == cgs.clientinfo[cg.snap->ps.clientNum].team)
			{
				if (cgs.gametype >= GT_TEAM)
				{
					return;
				}
			}
			else if (cgs.gametype >= GT_TEAM)
			{
				const centity_t* hitEnt = &cg_entities[cg.snap->ps.rocketLockIndex];
				if (hitEnt->currentState.eType == ET_NPC &&
					hitEnt->currentState.NPC_class == CLASS_VEHICLE &&
					hitEnt->currentState.owner < ENTITYNUM_WORLD)
				{
					//this is a vehicle, if it has a pilot and that pilot is on my team, then...
					if (hitEnt->currentState.owner < MAX_CLIENTS)
					{
						ci = &cgs.clientinfo[hitEnt->currentState.owner];
					}
					else
					{
						ci = cg_entities[hitEnt->currentState.owner].npcClient;
					}
					if (ci && ci->team == cgs.clientinfo[cg.snap->ps.clientNum].team)
					{
						return;
					}
				}
			}
		}
	}

	if (cg.snap->ps.rocketLockTime != -1)
	{
		lastvalidlockdif = dif;
	}
	else
	{
		dif = lastvalidlockdif;
	}

	if (!gent)
	{
		return;
	}

	VectorCopy(gent->lerpOrigin, org);

	if (CG_WorldCoordToScreenCoord(org, &cx, &cy))
	{
		static int old_dif = 0;
		// we care about distance from enemy to eye, so this is good enough
		float sz = Distance(gent->lerpOrigin, cg.refdef.vieworg) / 1024.0f;
#endif

		if (sz > 1.0f)
		{
			sz = 1.0f;
		}
		else if (sz < 0.0f)
		{
			sz = 0.0f;
		}

		sz = (1.0f - sz) * (1.0f - sz) * 32 + 6;

#ifdef SP_GAME
		if (cg.predictedPlayerState.m_iVehicleNum)
		{
			sz *= 2.0f;
		}

		vec4_t color = { 0.0f, 0.0f, 0.0f, 0.0f };

		cy += sz * 0.5f;

		// well now, take our current lock time and divide that by 8 wedge slices to get the current lock amount
		int dif = (cg.time - g_rocketLockTime) / (1200.0f / 8.0f);
#else
		if (cg.snap->ps.m_iVehicleNum)
		{
			sz *= 2.0f;
		}

		cy += sz * 0.5f;
#endif

		if (dif < 0)
		{
			old_dif = 0;
			return;
		}
		if (dif > 8)
		{
			dif = 8;
		}

		// do sounds
		if (old_dif != dif)
		{
			if (dif == 8)
			{
#ifndef SP_GAME
				if (cg.snap->ps.m_iVehicleNum)
				{
					trap->S_StartSound(org, 0, CHAN_AUTO,
						trap->S_RegisterSound("sound/vehicles/weapons/common/lock.wav"));
				}
				else
				{
#endif
				cgi_S_StartSound(org, 0, CHAN_AUTO, cgi_S_RegisterSound("sound/weapons/rocket/lock.wav"));
			}
#ifndef SP_GAME
			}
			else
			{
				if (cg.snap->ps.m_iVehicleNum)
				{
					trap->S_StartSound(org, 0, CHAN_AUTO,
						trap->S_RegisterSound("sound/vehicles/weapons/common/tick.wav"));
				}
#endif
			else
			{
				cgi_S_StartSound(org, 0, CHAN_AUTO, cgi_S_RegisterSound("sound/weapons/rocket/tick.wav"));
			}
		}
#ifndef SP_GAME
		}
#endif

		old_dif = dif;

		for (int i = 0; i < dif; i++)
		{
			color[0] = 1.0f;
			color[1] = 0.0f;
			color[2] = 0.0f;
			color[3] = 0.1f * i + 0.2f;

			cgi_R_SetColor(color);

			// our slices are offset by about 45 degrees.
#ifdef SP_GAME
			CG_DrawRotatePic(cx - sz, cy - sz, sz, sz, i * 45.0f, cgi_R_RegisterShaderNoMip("gfx/2d/wedge"),
				cgs.widthRatioCoef);
#else
			CG_DrawRotatePic(cx - sz, cy - sz, sz, sz, i * 45.0f, trap->R_RegisterShaderNoMip("gfx/2d/wedge"));
#endif
		}

		// we are locked and loaded baby
		if (dif == 8)
		{
			color[0] = color[1] = color[2] = sin(cg.time * 0.05f) * 0.5f + 0.5f;
			color[3] = 1.0f; // this art is additive, so the alpha value does nothing

			cgi_R_SetColor(color);

			CG_DrawPic(cx - sz, cy - sz * 2, sz * 2, sz * 2, cgi_R_RegisterShaderNoMip("gfx/2d/lock"));
		}
	}
}

#ifdef SP_GAME
//------------------------------------
static void CG_RunRocketLocking()
//------------------------------------
{
	const centity_t* player = &cg_entities[0];

	// Only bother with this when the player is holding down the alt-fire button of the rocket launcher
	if (player->currentState.weapon == WP_ROCKET_LAUNCHER)
	{
		if (player->currentState.eFlags & EF_ALT_FIRING)
		{
			CG_ScanForRocketLock();

			if (g_rocketLockEntNum > 0 && g_rocketLockEntNum < ENTITYNUM_WORLD && g_rocketLockTime > 0)
			{
				CG_DrawRocketLocking(g_rocketLockEntNum);
			}
		}
		else
		{
			// disengage any residual locking
			g_rocketLockEntNum = ENTITYNUM_WORLD;
			g_rocketLockTime = 0;
		}
	}
}

/*
=================
CG_DrawIntermission
=================
*/
static void CG_DrawIntermission()
{
	CG_DrawScoreboard();
}
#else
//==============================================================================

/*
=================
CG_DrawSpectator
=================
*/
//static void CG_DrawSpectator(void)
//{
//	const char* s = CG_GetStringEdString("MP_INGAME", "SPECTATOR");
//	if ((cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL) &&
//		cgs.duelist1 != -1 &&
//		cgs.duelist2 != -1)
//	{
//		char text[1024];
//		const int size = 64;
//
//		if (cgs.gametype == GT_POWERDUEL && cgs.duelist3 != -1)
//		{
//			Com_sprintf(text, sizeof text, "%s^7 %s %s^7 %s %s", cgs.clientinfo[cgs.duelist1].name,
//				CG_GetStringEdString("MP_INGAME", "SPECHUD_VERSUS"), cgs.clientinfo[cgs.duelist2].name,
//				CG_GetStringEdString("MP_INGAME", "AND"), cgs.clientinfo[cgs.duelist3].name);
//		}
//		else
//		{
//			Com_sprintf(text, sizeof text, "%s^7 %s %s", cgs.clientinfo[cgs.duelist1].name,
//				CG_GetStringEdString("MP_INGAME", "SPECHUD_VERSUS"), cgs.clientinfo[cgs.duelist2].name);
//		}
//		CG_Text_Paint(320 - CG_Text_Width(text, 1.0f, 3) / 2, 420, 1.0f, colorWhite, text, 0, 0, 0, 3);
//
//		trap->R_SetColor(colorTable[CT_WHITE]);
//		if (cgs.clientinfo[cgs.duelist1].modelIcon)
//		{
//			CG_DrawPic(10, SCREEN_HEIGHT - size * 1.5, size, size, cgs.clientinfo[cgs.duelist1].modelIcon);
//		}
//		if (cgs.clientinfo[cgs.duelist2].modelIcon)
//		{
//			CG_DrawPic(SCREEN_WIDTH - size - 10, SCREEN_HEIGHT - size * 1.5, size, size,
//				cgs.clientinfo[cgs.duelist2].modelIcon);
//		}
//
//		// nmckenzie: DUEL_HEALTH
//		if (cgs.gametype == GT_DUEL)
//		{
//			if (cgs.showDuelHealths >= 1)
//			{
//				// draw the healths on the two guys - how does this interact with power duel, though?
//				CG_DrawDuelistHealth(10, SCREEN_HEIGHT - size * 1.5 - 12, 64, 8, 1);
//				CG_DrawDuelistHealth(SCREEN_WIDTH - size - 10, SCREEN_HEIGHT - size * 1.5 - 12, 64, 8, 2);
//			}
//		}
//
//		if (cgs.gametype != GT_POWERDUEL)
//		{
//			Com_sprintf(text, sizeof text, "%i/%i", cgs.clientinfo[cgs.duelist1].score, cgs.fraglimit);
//			CG_Text_Paint(42 - CG_Text_Width(text, 1.0f, 2) / 2, SCREEN_HEIGHT - size * 1.5 + 64, 1.0f, colorWhite,
//				text, 0, 0, 0, 2);
//
//			Com_sprintf(text, sizeof text, "%i/%i", cgs.clientinfo[cgs.duelist2].score, cgs.fraglimit);
//			CG_Text_Paint(SCREEN_WIDTH - size + 22 - CG_Text_Width(text, 1.0f, 2) / 2, SCREEN_HEIGHT - size * 1.5 + 64,
//				1.0f, colorWhite, text, 0, 0, 0, 2);
//		}
//
//		if (cgs.gametype == GT_POWERDUEL && cgs.duelist3 != -1)
//		{
//			if (cgs.clientinfo[cgs.duelist3].modelIcon)
//			{
//				CG_DrawPic(SCREEN_WIDTH - size - 10, SCREEN_HEIGHT - size * 2.8, size, size,
//					cgs.clientinfo[cgs.duelist3].modelIcon);
//			}
//		}
//	}
//	else
//	{
//		CG_Text_Paint(320 - CG_Text_Width(s, 1.0f, 3) / 2, 420, 1.0f, colorWhite, s, 0, 0, 0, 3);
//	}
//
//	if (cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL)
//	{
//		s = CG_GetStringEdString("MP_INGAME", "WAITING_TO_PLAY"); // "waiting to play";
//		CG_Text_Paint(320 - CG_Text_Width(s, 1.0f, 3) / 2, 440, 1.0f, colorWhite, s, 0, 0, 0, 3);
//	}
//	else //if ( cgs.gametype >= GT_TEAM )
//	{
//		//s = "press ESC and use the JOIN menu to play";
//		s = CG_GetStringEdString("MP_INGAME", "SPEC_CHOOSEJOIN");
//		CG_Text_Paint(320 - CG_Text_Width(s, 1.0f, 3) / 2, 440, 1.0f, colorWhite, s, 0, 0, 0, 3);
//	}
//}

/*
=================
CG_DrawVote
=================
*/
static void CG_DrawVote(void)
{
	const char* s = NULL, * s_parm = NULL;
	char s_yes[20] = { 0 }, s_no[20] = { 0 }, s_vote[20] = { 0 }, s_cmd[100] = { 0 };

	if (!cgs.voteTime)
		return;

	// play a talk beep whenever it is modified
	if (cgs.voteModified)
	{
		cgs.voteModified = qfalse;
		trap->S_StartLocalSound(cgs.media.talkSound, CHAN_LOCAL_SOUND);
	}

	int sec = (VOTE_TIME - (cg.time - cgs.voteTime)) / 1000;
	if (sec < 0)
	{
		sec = 0;
	}

	if (!Q_strncmp(cgs.voteString, "map_restart", 11))
		trap->SE_GetStringTextString("MENUS_RESTART_MAP", s_cmd, sizeof s_cmd);
	else if (!Q_strncmp(cgs.voteString, "vstr nextmap", 12))
		trap->SE_GetStringTextString("MENUS_NEXT_MAP", s_cmd, sizeof s_cmd);
	else if (!Q_strncmp(cgs.voteString, "g_doWarmup", 10))
		trap->SE_GetStringTextString("MENUS_WARMUP", s_cmd, sizeof s_cmd);
	else if (!Q_strncmp(cgs.voteString, "g_gametype", 10))
	{
		trap->SE_GetStringTextString("MENUS_GAME_TYPE", s_cmd, sizeof s_cmd);

		if (!Q_stricmp("Free For All", cgs.voteString + 11)) s_parm = CG_GetStringEdString("MENUS", "FREE_FOR_ALL");
		else if (!Q_stricmp("Duel", cgs.voteString + 11)) s_parm = CG_GetStringEdString("MENUS", "DUEL");
		else if (!Q_stricmp("Holocron FFA", cgs.voteString + 11)) s_parm =
			CG_GetStringEdString("MENUS", "HOLOCRON_FFA");
		else if (!Q_stricmp("Power Duel", cgs.voteString + 11)) s_parm = CG_GetStringEdString("MENUS", "POWERDUEL");
		else if (!Q_stricmp("Team FFA", cgs.voteString + 11)) s_parm = CG_GetStringEdString("MENUS", "TEAM_FFA");
		else if (!Q_stricmp("Siege", cgs.voteString + 11)) s_parm = CG_GetStringEdString("MENUS", "SIEGE");
		else if (!Q_stricmp("Capture the Flag", cgs.voteString + 11))
			s_parm = CG_GetStringEdString(
				"MENUS", "CAPTURE_THE_FLAG");
		else if (!Q_stricmp("Capture the Ysalamiri", cgs.voteString + 11))
			s_parm = CG_GetStringEdString(
				"MENUS", "CAPTURE_THE_YSALIMARI");
		else if (!Q_stricmp("Single Player", cgs.voteString + 11)) s_parm = CG_GetStringEdString("SJE_MENUS", "COOP");
	}
	else if (!Q_strncmp(cgs.voteString, "map", 3))
	{
		trap->SE_GetStringTextString("MENUS_NEW_MAP", s_cmd, sizeof s_cmd);
		s_parm = cgs.voteString + 4;
	}
	else if (!Q_strncmp(cgs.voteString, "kick", 4))
	{
		trap->SE_GetStringTextString("MENUS_KICK_PLAYER", s_cmd, sizeof s_cmd);
		s_parm = cgs.voteString + 5;
	}
	else
	{
		// custom votes like ampoll, cointoss, etc
		s_parm = cgs.voteString;
	}

	trap->SE_GetStringTextString("MENUS_VOTE", s_vote, sizeof s_vote);
	trap->SE_GetStringTextString("MENUS_YES", s_yes, sizeof s_yes);
	trap->SE_GetStringTextString("MENUS_NO", s_no, sizeof s_no);

	if (s_parm && s_parm[0])
		s = va("%s(%i):<%s %s> %s:%i %s:%i", s_vote, sec, s_cmd, s_parm, s_yes, cgs.voteYes, s_no, cgs.voteNo);
	else
		s = va("%s(%i):<%s> %s:%i %s:%i", s_vote, sec, s_cmd, s_yes, cgs.voteYes, s_no, cgs.voteNo);
	CG_DrawSmallString(4, 58, s, 1.0f);
	if (cgs.clientinfo[cg.clientNum].team != TEAM_SPECTATOR)
	{
		s = CG_GetStringEdString("MP_INGAME", "OR_PRESS_ESC_THEN_CLICK_VOTE"); //	s = "or press ESC then click Vote";
		CG_DrawSmallString(4, 58 + SMALLCHAR_HEIGHT + 2, s, 1.0f);
	}
}

/*
=================
CG_DrawTeamVote
=================
*/
static void CG_DrawTeamVote(void)
{
	char* s = NULL;
	int cs_offset = 0;

	if (cgs.clientinfo[cg.clientNum].team == TEAM_RED)
		cs_offset = 0;
	else if (cgs.clientinfo[cg.clientNum].team == TEAM_BLUE)
		cs_offset = 1;
	else
		return;

	if (!cgs.teamVoteTime[cs_offset])
	{
		return;
	}

	// play a talk beep whenever it is modified
	if (cgs.teamVoteModified[cs_offset])
	{
		cgs.teamVoteModified[cs_offset] = qfalse;
		//		trap->S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
	}

	int sec = (VOTE_TIME - (cg.time - cgs.teamVoteTime[cs_offset])) / 1000;
	if (sec < 0)
	{
		sec = 0;
	}
	if (strstr(cgs.teamVoteString[cs_offset], "leader"))
	{
		int i = 0;

		while (cgs.teamVoteString[cs_offset][i] && cgs.teamVoteString[cs_offset][i] != ' ')
		{
			i++;
		}

		if (cgs.teamVoteString[cs_offset][i] == ' ')
		{
			int vote_index = 0;
			char vote_index_str[256] = { 0 };

			i++;

			while (cgs.teamVoteString[cs_offset][i])
			{
				vote_index_str[vote_index] = cgs.teamVoteString[cs_offset][i];
				vote_index++;
				i++;
			}
			vote_index_str[vote_index] = 0;

			vote_index = atoi(vote_index_str);

			s = va("TEAMVOTE(%i):(Make %s the new team leader) yes:%i no:%i", sec, cgs.clientinfo[vote_index].name,
				cgs.teamVoteYes[cs_offset], cgs.teamVoteNo[cs_offset]);
		}
		else
		{
			s = va("TEAMVOTE(%i):%s yes:%i no:%i", sec, cgs.teamVoteString[cs_offset],
				cgs.teamVoteYes[cs_offset], cgs.teamVoteNo[cs_offset]);
		}
	}
	else
	{
		s = va("TEAMVOTE(%i):%s yes:%i no:%i", sec, cgs.teamVoteString[cs_offset],
			cgs.teamVoteYes[cs_offset], cgs.teamVoteNo[cs_offset]);
	}
	CG_DrawSmallString(4, 90, s, 1.0f);
}

static qboolean CG_DrawScoreboard()
{
	return CG_DrawOldScoreboard();
}

/*
=================
CG_DrawIntermission
=================
*/
static void CG_DrawIntermission(void)
{
	cg.scoreFadeTime = cg.time;
	cg.scoreBoardShowing = CG_DrawScoreboard();
}
#endif

/*
==================
CG_DrawSnapshot
==================
*/
static float CG_DrawSnapshot(const float y)
{
#ifndef SP_GAME
	const int x_offset = 0;
#endif
	const char* s = va("time:%i snap:%i cmd:%i", cg.snap->serverTime,
		cg.latestSnapshotNum, cgs.serverCommandSequence);

#ifdef SP_GAME
	const int w = cgi_R_Font_StrLenPixels(s, cgs.media.qhFontMedium, 1.0f);
	cgi_R_Font_DrawString(635 - w, y + 2, s, colorTable[CT_LTGOLD1], cgs.media.qhFontMedium, -1, 1.0f);

	return y + BIGCHAR_HEIGHT + 10;
}

/*
==================
CG_DrawFPS
==================
*/
constexpr auto FPS_FRAMES = 16;

static float CG_DrawFPS(const float y)
{
	static unsigned short previous_times[FPS_FRAMES];
	static int previous, lastupdate;
	constexpr int x_offset = 0;

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
#else
	const int w = CG_DrawStrlen(s) * BIGCHAR_WIDTH;

	CG_DrawBigString(635 - w + x_offset, y + 2, s, 1.0f);

	return y + BIGCHAR_HEIGHT + 4;
}

static float CG_DrawFPS(const float y)
{
	static unsigned short previousTimes[FPS_FRAMES];
	static int previous, lastupdate;
	const int x_offset = 0;

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
#endif
		return y;
	}

	// don't use serverTime, because that will be drifting to
	// correct for internet lag changes, timescales, timedemos, etc
	const int t = cgi_Milliseconds();
	const unsigned short frame_time = t - previous;
	previous = t;
	if (t - lastupdate > 50) //don't sample faster than this
	{
		static unsigned short index;
		lastupdate = t;
#ifdef SP_GAME
		previous_times[index % FPS_FRAMES] = frame_time;
		index++;
	}
	// average multiple frames together to smooth changes out a bit
	int total = 0;
	for (const unsigned short previousTime : previous_times)
	{
		total += previousTime;
#else
		previousTimes[index % FPS_FRAMES] = frame_time;
		index++;
	}
	// average multiple frames together to smooth changes out a bit
	int total = 0;
	for (int i = 0; i < FPS_FRAMES; i++)
	{
		total += previousTimes[i];
#endif
	}
	if (!total)
	{
		total = 1;
	}
	const int fps = 1000 * FPS_FRAMES / total;

	const char* s = va("%ifps", fps);
#ifdef SP_GAME
	const int w = cgi_R_Font_StrLenPixels(s, cgs.media.qhFontMedium, 0.5f);
	cgi_R_Font_DrawString(635 - x_offset - w, y + 2, s, colorTable[CT_WHITE], cgs.media.qhFontMedium, -1, 0.5f);

	return y + BIGCHAR_HEIGHT + 10;
}

/*
=================
CG_DrawTimer
=================
*/
static float CG_DrawTimer(const float y)
{
	int seconds = cg.time / 1000;
#else
	const int w = CG_DrawStrlen(s) * 8;

	CG_DrawSmallString(635 - w + x_offset, y + 2, s, 1.0f);

	return y + BIGCHAR_HEIGHT + 4;
}

/*
=================
CG_DrawTimer
=================
*/
static float CG_DrawTimer(const float y)
{
	const int x_offset = 0;

	const int msec = cg.time - cgs.levelStartTime;

	int seconds = msec / 1000;
#endif
	const int mins = seconds / 60;
	seconds -= mins * 60;
	const int tens = seconds / 10;
	seconds -= tens * 10;

#ifdef SP_GAME
	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
#else
	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
#endif
		return y;
	}

	const char* s = va("%i:%i%i", mins, tens, seconds);

#ifdef SP_GAME
	const int w = cgi_R_Font_StrLenPixels(s, cgs.media.qhFontMedium, 1.0f);
	cgi_R_Font_DrawString(635 - w, y + 2, s, colorTable[CT_WHITE], cgs.media.qhFontMedium, -1, 1.0f);

	return y + BIGCHAR_HEIGHT + 10;
}

/*
=====================
CG_DrawRadar
=====================
*/
float cg_radarRange = 2500.0f;

constexpr auto RADAR_RADIUS = 40;
#define RADAR_RADIUS_X			40 * cgs.widthRatioCoef
#define RADAR_X					SCREEN_WIDTH - 2 * RADAR_RADIUS_X
static int radarLockSoundDebounceTime = 0;
constexpr auto RADAR_MISSILE_RANGE = 3000.0f;
constexpr auto RADAR_ASTEROID_RANGE = 10000.0f;
constexpr auto RADAR_MIN_ASTEROID_SURF_WARN_DIST = 1200.0f;

static float cg_draw_radar(const float y)
{
	vec4_t color{};
	float arrow_w = 0.0f;
	float arrow_h = 0.0f;
#else
	const int w = CG_DrawStrlen(s) * BIGCHAR_WIDTH;

	CG_DrawBigString(635 - w + x_offset, y + 2, s, 1.0f);

	return y + BIGCHAR_HEIGHT + 4;
}

static float cg_draw_radar(float y)
{
	vec4_t color = { 0 };
	vec4_t team_color = { 0 };
	float arrow_w = 0.0f;
	float arrow_h = 0.0f;
	clientInfo_t* cl = NULL;
	clientInfo_t* local = NULL;
#endif
	float arrow_base_scale = 0.0f;
	float z_scale = 0.0f;
#ifdef SP_GAME
	constexpr int x_offset = 0;
#else
	int i = 0;
	int x_offset = 0;
	int team = 0;
#endif

	if (!cg.snap)
	{
		return y;
	}

	// Make sure the radar should be showing
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return y;
	}

#ifdef SP_GAME
	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		return y;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
#else
	if (cg.predictedPlayerState.pm_flags & PMF_FOLLOW || cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		return y;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
		return y;
	}

	team = cg.snap->ps.persistant[PERS_TEAM];
	local = &cgs.clientinfo[cg.snap->ps.clientNum];

	if (!local->infoValid)
	{
#endif
		return y;
	}

	// Draw the radar background image
	color[0] = color[1] = color[2] = 1.0f;
	color[3] = 0.6f;
	cgi_R_SetColor(color);
	CG_DrawPic(RADAR_X + x_offset + 5, y + 5, RADAR_RADIUS_X * 2 - 11, RADAR_RADIUS * 2 - 11, cgs.media.radarScanShader);
#ifdef SP_GAME
	CG_DrawPic(RADAR_X + x_offset, y, RADAR_RADIUS_X * 2, RADAR_RADIUS * 2, cgs.media.radarShader);

	// Draw all of the radar entities.  Draw them backwards so players are drawn last
	for (int i = cg.radarEntityCount - 1; i >= 0; i--)
	{
#else
	CG_DrawPic(RADAR_X + x_offset, y, RADAR_RADIUS * 2, RADAR_RADIUS * 2, cgs.media.radarShader);

	if (cgs.gametype == GT_FFA)
	{
		VectorCopy(g_color_table[ColorIndex(COLOR_RED)], team_color);
		team_color[3] = 1.0f;
	}
	else if (cgs.gametype == GT_TEAM || cgs.gametype == GT_CTF)
	{
		VectorCopy(g_color_table[ColorIndex(COLOR_ORANGE)], team_color);
		team_color[3] = 1.0f;
	}
	else if (cgs.gametype == GT_SINGLE_PLAYER)
	{
		VectorCopy(g_color_table[ColorIndex(COLOR_RED)], team_color);
		team_color[3] = 1.0f;
	}
	else
	{
		VectorCopy(g_color_table[ColorIndex(COLOR_MAGENTA)], team_color);
		team_color[3] = 1.0f;
	}

	// Draw all of the radar entities.  Draw them backwards so players are drawn last
	for (i = cg.radarEntityCount - 1; i >= 0; i--)
	{
#endif
		vec3_t dir_look = { 0 };
		vec3_t dir_player = { 0 };
#ifdef SP_GAME
		qboolean far_away = qfalse;

		const centity_t* cent = &cg_entities[cg.radarEntities[i]];
#else
		float angle_look = 0.0f;
		float angle_player = 0.0f;
		float angle = 0.0f;
		float distance = 0.0f, actual_dist = 0.0f;
		centity_t* cent = NULL;
		qboolean far_away = qfalse;

		cent = &cg_entities[cg.radarEntities[i]];
#endif

		// Get the distances first
		VectorSubtract(cg.predictedPlayerState.origin, cent->lerpOrigin, dir_player);
		dir_player[2] = 0;
#ifdef SP_GAME
		float distance = 0.0f;
		float actual_dist = distance = VectorNormalize(dir_player);

		if (distance > cg_radarRange * 0.8f)
		{
			if (cent->currentState.eFlags2 & EF2_RADAROBJECT) //still want to draw the direction
			{
#else
		actual_dist = distance = VectorNormalize(dir_player);

		if (distance > cg_radarRange * 0.8f)
		{
			if (cent->currentState.eFlags & EF_RADAROBJECT //still want to draw the direction
				|| cent->currentState.eType == ET_NPC //FIXME: draw last, with players...
				&& cent->currentState.NPC_class == CLASS_VEHICLE
				&& cent->currentState.speed > 0) //always draw vehicles
			{
#endif
				distance = cg_radarRange * 0.8f;
				far_away = qtrue;
			}
			else
			{
				continue;
			}
		}

		distance = distance / cg_radarRange;
		distance *= RADAR_RADIUS;

		AngleVectors(cg.predictedPlayerState.viewangles, dir_look, NULL, NULL);

		dir_look[2] = 0;
#ifdef SP_GAME
		const float angle_player = atan2(dir_player[0], dir_player[1]);
		VectorNormalize(dir_look);
		const float angle_look = atan2(dir_look[0], dir_look[1]);
		const float angle = angle_look - angle_player;

		const gentity_t* radar_ent = &g_entities[cent->currentState.number];
#else
		angle_player = atan2(dir_player[0], dir_player[1]);
		VectorNormalize(dir_look);
		angle_look = atan2(dir_look[0], dir_look[1]);
		angle = angle_look - angle_player;
#endif

		switch (cent->currentState.eType)
		{
		default:
		{
#ifdef SP_GAME
			vec4_t rgba{};
			const float x = (float)RADAR_X + (float)RADAR_RADIUS_X + sin(angle) * distance * cgs.widthRatioCoef;
			const float ly = y + static_cast<float>(RADAR_RADIUS) + cos(angle) * distance;

			arrow_base_scale = 6.0f;
			qhandle_t shader = 0;
#else
			float x = 0.0f;
			float ly = 0.0f;
			qhandle_t shader = 0;

			x = (float)RADAR_X + (float)RADAR_RADIUS + (float)sin(angle) * distance;
			ly = y + (float)RADAR_RADIUS + (float)cos(angle) * distance;

			arrow_base_scale = 6.0f;
			shader = 0;
#endif
			z_scale = 1.0f;

			if (!far_away)
			{
				//we want to scale the thing up/down based on the relative Z (up/down) positioning
				if (cent->lerpOrigin[2] > cg.predictedPlayerState.origin[2])
				{
					//higher, scale up (between 16 and 24)
					float dif = cent->lerpOrigin[2] - cg.predictedPlayerState.origin[2];

					//max out to 1.5x scale at 512 units above local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale += dif;
				}
				else if (cent->lerpOrigin[2] < cg.predictedPlayerState.origin[2])
				{
					//lower, scale down (between 16 and 8)
					float dif = cg.predictedPlayerState.origin[2] - cent->lerpOrigin[2];

					//half scale at 512 units below local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale -= dif;
				}
			}

			arrow_base_scale *= z_scale;

#ifdef SP_GAME
			rgba[0] = rgba[1] = rgba[2] = rgba[3] = 1.0f;
#else
			if (cent->currentState.brokenLimbs)
			{
				//slightly misleading to use this value, but don't want to add more to entstate.
				//any ent with brokenLimbs non-0 and on radar is an objective ent.
				//brokenLimbs is literal team value.
				char obj_state[1024] = { 0 };
				int complete = 0;

				//we only want to draw it if the objective for it is not complete.
				//frame represents objective num.
				trap->Cvar_VariableStringBuffer(
					va("team%i_objective%i", cent->currentState.brokenLimbs, cent->currentState.frame), obj_state,
					1024);

				complete = atoi(obj_state);

				if (!complete)
				{
#endif

			// generic enemy index specifies a shader to use for the radar entity.
			if (cent->currentState.genericenemyindex && cent->currentState.genericenemyindex < MAX_ICONS)
			{
#ifdef SP_GAME
				shader = cgs.media.radarIcons[cent->currentState.genericenemyindex];
			}
			else if (cent->currentState.radarIcon)
			{
				shader = cgs.media.radarIcons[cent->currentState.radarIcon];
			}
			else
			{
				shader = cgs.media.siegeItemShader;
			}
#else
						color[0] = color[1] = color[2] = color[3] = 1.0f;
						shader = cgs.gameIcons[cent->currentState.genericenemyindex];
					}
					else
					{
						if (cg.snap && cent->currentState.brokenLimbs == cg.snap->ps.persistant[PERS_TEAM])
						{
							VectorCopy(g_color_table[ColorIndex(COLOR_RED)], color);
						}
						else
						{
							VectorCopy(g_color_table[ColorIndex(COLOR_GREEN)], color);
						}

						shader = cgs.media.siegeItemShader;
					}
				}
			}
			else
			{
				color[0] = color[1] = color[2] = color[3] = 1.0f;

				// generic enemy index specifies a shader to use for the radar entity.
				if (cent->currentState.genericenemyindex > 0 && cent->currentState.genericenemyindex < MAX_ICONS)
				{
					shader = cgs.gameIcons[cent->currentState.genericenemyindex];
				}
				else if (cent->currentState.genericenemyindex)
				{
					// (2026-12-23) not an icon: a homing missile has its owner's number + MAX_GENTITIES here, and is a general
					// entity from its hit on. Read as an icon that was far behind the list, in the players' saber data
					// ("R_GetShaderByHandle: out of range hShader '1076677837'" = a blade radius of 2.7). It has no icon
					shader = 0;
				}
				else
				{
					shader = cgs.media.siegeItemShader;
				}
			}
#endif

			if (shader)
			{
				// Pulse the alpha if time2 is set.  time2 gets set when the entity takes pain
				if (cent->currentState.time2 && cg.time - cent->currentState.time2 < 5000 ||
					cent->currentState.time2 == 0xFFFFFFFF)
				{
					if (cg.time / 200 & 1)
					{
#ifdef SP_GAME
						rgba[3] = 0.1f + 0.9f * static_cast<float>(cg.time % 200) / 200.0f;
					}
					else
					{
						rgba[3] = 1.0f - 0.9f * static_cast<float>(cg.time % 200) / 200.0f;
					}
				}

				cgi_R_SetColor(rgba);
#else
						color[3] = 0.1f + 0.9f * (float)(cg.time % 200) / 200.0f;
					}
					else
					{
						color[3] = 1.0f - 0.9f * (float)(cg.time % 200) / 200.0f;
					}
				}

				trap->R_SetColor(color);
#endif
				CG_DrawPic(x - 4 + x_offset, ly - 4, arrow_base_scale, arrow_base_scale, shader);
			}
		}
		break;

#ifdef SP_GAME
		case ET_PLAYER:
		{
			qhandle_t shader;
			vec4_t rgba;

			if (radar_ent->client->ps.stats[STAT_HEALTH] <= 0)
			{
				continue;
			}

			switch (radar_ent->client->playerTeam)
			{
			case TEAM_ENEMY:
				VectorCopy(colorTable[CT_RED], rgba);
				break;
			case TEAM_NEUTRAL:
				VectorCopy(colorTable[CT_YELLOW], rgba);
				break;
			case TEAM_PLAYER:
				VectorCopy(colorTable[CT_GREEN], rgba);
				break;
			case TEAM_SOLO:
				VectorCopy(colorTable[CT_MAGENTA], rgba);
				break;
			case TEAM_FREE:
				VectorCopy(colorTable[CT_CYAN], rgba);
				break;
			default:
				VectorCopy(colorTable[CT_WHITE], rgba);
				break;
			}

			rgba[3] = 1.0f;

			arrow_base_scale = 8.0f;
			z_scale = 1.0f;

			cgi_R_SetColor(rgba);

			if (cent->currentState.radarIcon)
			{
				shader = cgs.media.radarIcons[cent->currentState.radarIcon];
			}
			else
			{
				shader = cgs.media.mAutomapPlayerIcon;
			}

			if (!far_away)
			{
#else
		case ET_NPC:
			if (cent->currentState.NPC_class == CLASS_VEHICLE)
			{
				if (cent->m_pVehicle && cent->m_pVehicle->m_pVehicleInfo->radarIconHandle)
				{
					float x = 0.0f;
					float ly = 0.0f;

					x = (float)RADAR_X + (float)RADAR_RADIUS + (float)sin(angle) * distance;
					ly = y + (float)RADAR_RADIUS + (float)cos(angle) * distance;

					arrow_base_scale = 6.0f;
					z_scale = 1.0f;

					//we want to scale the thing up/down based on the relative Z (up/down) positioning
					if (cent->lerpOrigin[2] > cg.predictedPlayerState.origin[2])
					{
						//higher, scale up (between 16 and 24)
						float dif = cent->lerpOrigin[2] - cg.predictedPlayerState.origin[2];

						//max out to 1.5x scale at 512 units above local player's height
						dif /= 4096.0f;
						if (dif > 0.5f)
						{
							dif = 0.5f;
						}
						z_scale += dif;
					}
					else if (cent->lerpOrigin[2] < cg.predictedPlayerState.origin[2])
					{
						//lower, scale down (between 16 and 8)
						float dif = cg.predictedPlayerState.origin[2] - cent->lerpOrigin[2];

						//half scale at 512 units below local player's height
						dif /= 4096.0f;
						if (dif > 0.5f)
						{
							dif = 0.5f;
						}
						z_scale -= dif;
					}

					arrow_base_scale *= z_scale;

					if (cent->currentState.m_iVehicleNum //vehicle has a driver
						&& cgs.clientinfo[cent->currentState.m_iVehicleNum - 1].infoValid)
					{
						if (cgs.clientinfo[cent->currentState.m_iVehicleNum - 1].team == local->team)
						{
							trap->R_SetColor(team_color);
						}
						else
						{
							trap->R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
						}
					}
					else
					{
						trap->R_SetColor(NULL);
					}
					CG_DrawPic(x - 4 + x_offset, ly - 4, arrow_base_scale, arrow_base_scale,
						cent->m_pVehicle->m_pVehicleInfo->radarIconHandle);
				}
			}
			else
			{
				// Normal NPCs...
				vec4_t colour = { 0 }, base = { 0 };

				if (cent->currentState.eFlags & EF_DEAD)
				{
					break; // (no dead ones, as SP)
				}
				if (!CG_TeamColorForEnt(cent, base))
				{
					VectorCopy4(team_color, base);
				}
				VectorCopy4(base, colour);

				arrow_base_scale = 8.0f;
				z_scale = 1.0f;

				// Pulse the radar icon after a voice message
				if (cent->vChatTime + 2000 > cg.time)
				{
					float f = (cent->vChatTime + 2000 - cg.time) / 3000.0f;
					arrow_base_scale = 8.0f + 4.0f * f;
					colour[0] = base[0] + (1.0f - base[0]) * f;
					colour[1] = base[1] + (1.0f - base[1]) * f;
					colour[2] = base[2] + (1.0f - base[2]) * f;
				}

				trap->R_SetColor(colour);
#endif
				//we want to scale the thing up/down based on the relative Z (up/down) positioning
				if (cent->lerpOrigin[2] > cg.predictedPlayerState.origin[2])
				{
					//higher, scale up (between 16 and 32)
					float dif = cent->lerpOrigin[2] - cg.predictedPlayerState.origin[2];

					//max out to 2x scale at 1024 units above local player's height
					dif /= 1024.0f;
					if (dif > 1.0f)
					{
						dif = 1.0f;
					}
					z_scale += dif;
				}
				else if (cent->lerpOrigin[2] < cg.predictedPlayerState.origin[2])
				{
					//lower, scale down (between 16 and 8)
					float dif = cg.predictedPlayerState.origin[2] - cent->lerpOrigin[2];

					//half scale at 512 units below local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale -= dif;
				}
#ifdef SP_GAME
			}
#endif

			arrow_base_scale *= z_scale;

			arrow_w = arrow_base_scale * RADAR_RADIUS / 128;
			arrow_h = arrow_base_scale * RADAR_RADIUS / 128;

#ifdef SP_GAME
			if (cent->currentState.radarIcon)
			{
				arrow_w *= 2.0f;
				arrow_h *= 2.0f;
				CG_DrawPic(0, 0, 0, 0, cgs.media.whiteShader);
				CG_DrawRotatePic2(RADAR_X + RADAR_RADIUS_X + sin(angle) * distance * cgs.widthRatioCoef + x_offset,
					y + RADAR_RADIUS + cos(angle) * distance,
					arrow_w, arrow_h,
					0, shader, cgs.widthRatioCoef);
			}
			else
			{
				CG_DrawPic(0, 0, 0, 0, cgs.media.whiteShader);
				CG_DrawRotatePic2(RADAR_X + RADAR_RADIUS_X + sin(angle) * distance * cgs.widthRatioCoef + x_offset,
					y + RADAR_RADIUS + cos(angle) * distance,
					arrow_w, arrow_h,
					360 - cent->lerpAngles[YAW] + cg.predictedPlayerState.viewangles[YAW], shader,
					cgs.widthRatioCoef);
			}
			break;

		case ET_MISSILE:

			if (cent->currentState.clientNum > MAX_CLIENTS //belongs to an NPC
				&& cg_entities[cent->currentState.clientNum].currentState.NPC_class == CLASS_VEHICLE)
			{
				//a rocket belonging to an NPC, FIXME: only tracking rockets!
				const float x = (float)RADAR_X + static_cast<float>(RADAR_RADIUS) + sin(angle) * distance;
				const float ly = y + static_cast<float>(RADAR_RADIUS) + cos(angle) * distance;
#else
				CG_DrawRotatePic2(RADAR_X + RADAR_RADIUS + sin(angle) * distance + x_offset,
					y + RADAR_RADIUS + cos(angle) * distance,
					arrow_w, arrow_h,
					360 - cent->lerpAngles[YAW] + cg.predictedPlayerState.viewangles[YAW],
					cgs.media.mAutomapPlayerIcon);
				break;
			}
			break; //maybe do something?

		case ET_MOVER:
			if (cent->currentState.speed //the mover's size, actually
				&& actual_dist < cent->currentState.speed + RADAR_ASTEROID_RANGE
				&& cg.predictedPlayerState.m_iVehicleNum)
			{
				//a mover that's close to me and I'm in a vehicle
				qboolean may_impact = qfalse;
				float surface_dist = actual_dist - cent->currentState.speed;
				if (surface_dist < 0.0f)
				{
					surface_dist = 0.0f;
				}
				if (surface_dist < RADAR_MIN_ASTEROID_SURF_WARN_DIST)
				{
					//always warn!
					may_impact = qtrue;
				}
				else
				{
					//not close enough to always warn, yet, so check its direction
					int predict_time = 0, timeStep = 500;
					float new_dist = 0.0f;
					for (predict_time = timeStep; predict_time < 5000; predict_time += timeStep)
					{
						vec3_t moveDir = { 0 };
						vec3_t my_pos = { 0 };
						vec3_t asteroid_pos = { 0 };
						//asteroid dir, speed, size, + my dir & speed...
						BG_EvaluateTrajectory(&cent->currentState.pos, cg.time + predict_time, asteroid_pos);
						//FIXME: I don't think it's calcing "myPos" correctly
						AngleVectors(cg.predictedVehicleState.viewangles, moveDir, NULL, NULL);
						VectorMA(cg.predictedVehicleState.origin,
							cg.predictedVehicleState.speed * predict_time / 1000.0f, moveDir, my_pos);
						new_dist = Distance(my_pos, asteroid_pos);
						if (new_dist - cent->currentState.speed <= RADAR_MIN_ASTEROID_SURF_WARN_DIST) //200.0f )
						{
							//heading for an impact within the next 5 seconds
							may_impact = qtrue;
							break;
						}
					}
				}
				if (may_impact)
				{
					//possible collision
					vec4_t asteroid_color = { 0.5f, 0.5f, 0.5f, 1.0f };
					float x = 0.0f;
					float ly = 0.0f;
					float asteroid_scale = cent->currentState.speed / 2000.0f; //average asteroid radius?
					if (actual_dist > RADAR_ASTEROID_RANGE)
					{
						actual_dist = RADAR_ASTEROID_RANGE;
					}
					distance = actual_dist / RADAR_ASTEROID_RANGE * RADAR_RADIUS;

					x = (float)RADAR_X + (float)RADAR_RADIUS + (float)sin(angle) * distance;
					ly = y + (float)RADAR_RADIUS + (float)cos(angle) * distance;

					if (asteroid_scale > 3.0f)
					{
						asteroid_scale = 3.0f;
					}
					else if (asteroid_scale < 0.2f)
					{
						asteroid_scale = 0.2f;
					}
					arrow_base_scale = 6.0f * asteroid_scale;
					if (impactSoundDebounceTime < cg.time)
					{
						vec3_t soundOrg = { 0 };
						if (surface_dist > RADAR_ASTEROID_RANGE * 0.66f)
						{
							impactSoundDebounceTime = cg.time + 1000;
						}
						else if (surface_dist > RADAR_ASTEROID_RANGE / 3.0f)
						{
							impactSoundDebounceTime = cg.time + 400;
						}
						else
						{
							impactSoundDebounceTime = cg.time + 100;
						}
						VectorMA(cg.refdef.vieworg, -500.0f * (surface_dist / RADAR_ASTEROID_RANGE), dir_player,
							soundOrg);
						trap->S_StartSound(soundOrg, ENTITYNUM_WORLD, CHAN_AUTO,
							trap->S_RegisterSound("sound/vehicles/common/impactalarm.wav"));
					}
					//brighten it the closer it is
					if (surface_dist > RADAR_ASTEROID_RANGE * 0.66f)
					{
						asteroid_color[0] = asteroid_color[1] = asteroid_color[2] = 0.7f;
					}
					else if (surface_dist > RADAR_ASTEROID_RANGE / 3.0f)
					{
						asteroid_color[0] = asteroid_color[1] = asteroid_color[2] = 0.85f;
					}
					else
					{
						asteroid_color[0] = asteroid_color[1] = asteroid_color[2] = 1.0f;
					}
					//alpha out the longer it's been since it was considered dangerous
					if (cg.time - impactSoundDebounceTime > 100)
					{
						asteroid_color[3] = (float)(cg.time - impactSoundDebounceTime - 100) / 900.0f;
					}

					trap->R_SetColor(asteroid_color);
					CG_DrawPic(x - 4 + x_offset, ly - 4, arrow_base_scale, arrow_base_scale,
						trap->R_RegisterShaderNoMip("gfx/menus/radar/asteroid"));
				}
			}
			break;

		case ET_MISSILE:
			if (cent->currentState.owner > MAX_CLIENTS //belongs to an NPC
				&& cg_entities[cent->currentState.owner].currentState.NPC_class == CLASS_VEHICLE)
			{
				//a rocket belonging to an NPC, FIXME: only tracking rockets!
				float x = 0.0f;
				float ly = 0.0f;

				x = (float)RADAR_X + (float)RADAR_RADIUS + (float)sin(angle) * distance;
				ly = y + (float)RADAR_RADIUS + (float)cos(angle) * distance;
#endif

				arrow_base_scale = 3.0f;
				if (cg.predictedPlayerState.m_iVehicleNum)
				{
					//I'm in a vehicle
					//if it's targeting me, then play an alarm sound if I'm in a vehicle
					if (cent->currentState.otherEntityNum == cg.predictedPlayerState.clientNum || cent->
						currentState.otherEntityNum == cg.predictedPlayerState.m_iVehicleNum)
					{
						if (radarLockSoundDebounceTime < cg.time)
						{
							vec3_t sound_org = { 0 };
							int alarm_sound = 0;
							if (actual_dist > RADAR_MISSILE_RANGE * 0.66f)
							{
								radarLockSoundDebounceTime = cg.time + 1000;
								arrow_base_scale = 3.0f;
								alarm_sound = cgi_S_RegisterSound("sound/vehicles/common/lockalarm1.wav");
							}
							else if (actual_dist > RADAR_MISSILE_RANGE / 3.0f)
							{
								radarLockSoundDebounceTime = cg.time + 500;
								arrow_base_scale = 6.0f;
								alarm_sound = cgi_S_RegisterSound("sound/vehicles/common/lockalarm2.wav");
							}
							else
							{
								radarLockSoundDebounceTime = cg.time + 250;
								arrow_base_scale = 9.0f;
								alarm_sound = cgi_S_RegisterSound("sound/vehicles/common/lockalarm3.wav");
							}
							if (actual_dist > RADAR_MISSILE_RANGE)
							{
								actual_dist = RADAR_MISSILE_RANGE;
							}
							VectorMA(cg.refdef.vieworg, -500.0f * (actual_dist / RADAR_MISSILE_RANGE), dir_player,
								sound_org);
							cgi_S_StartSound(sound_org, ENTITYNUM_WORLD, CHAN_AUTO, alarm_sound);
						}
					}
				}
				z_scale = 1.0f;

				//we want to scale the thing up/down based on the relative Z (up/down) positioning
				if (cent->lerpOrigin[2] > cg.predictedPlayerState.origin[2])
				{
					//higher, scale up (between 16 and 24)
					float dif = cent->lerpOrigin[2] - cg.predictedPlayerState.origin[2];

					//max out to 1.5x scale at 512 units above local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale += dif;
				}
				else if (cent->lerpOrigin[2] < cg.predictedPlayerState.origin[2])
				{
					//lower, scale down (between 16 and 8)
					float dif = cg.predictedPlayerState.origin[2] - cent->lerpOrigin[2];

					//half scale at 512 units below local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale -= dif;
				}

				arrow_base_scale *= z_scale;

#ifdef SP_GAME
				if (cent->currentState.clientNum >= MAX_CLIENTS //missile owned by an NPC
					&& cg_entities[cent->currentState.clientNum].currentState.NPC_class == CLASS_VEHICLE
					//NPC is a vehicle
					&& cg_entities[cent->currentState.clientNum].currentState.m_iVehicleNum >= 1 // 0 = no driver, would read clientinfo[-1]
					&& cg_entities[cent->currentState.clientNum].currentState.m_iVehicleNum <= MAX_CLIENTS
					//Vehicle has a player driver
					&& cgs.clientinfo[cg_entities[cent->currentState.clientNum].currentState.m_iVehicleNum - 1].
					infoValid) //player driver is valid
				{
					cgi_R_SetColor(colorTable[CT_RED]);
#else
				if (cent->currentState.owner >= MAX_CLIENTS //missile owned by an NPC
					&& cg_entities[cent->currentState.owner].currentState.NPC_class == CLASS_VEHICLE //NPC is a vehicle
					&& cg_entities[cent->currentState.owner].currentState.m_iVehicleNum <= MAX_CLIENTS
					//Vehicle has a player driver
					&& cgs.clientinfo[cg_entities[cent->currentState.owner].currentState.m_iVehicleNum - 1].infoValid)
					//player driver is valid
				{
					cl = &cgs.clientinfo[cg_entities[cent->currentState.owner].currentState.m_iVehicleNum - 1];
					if (cl->team == local->team)
					{
						trap->R_SetColor(team_color);
					}
					else
					{
						trap->R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
					}
#endif
				}
				else
				{
					cgi_R_SetColor(NULL);
				}
				CG_DrawPic(x - 4 + x_offset, ly - 4, arrow_base_scale, arrow_base_scale,
					cgs.media.mAutomapRocketIcon);
			}
			break;

#ifndef SP_GAME
		case ET_PLAYER:
		{
			vec4_t colour = { 0 }, base = { 0 };

			cl = &cgs.clientinfo[cent->currentState.number];

			// not valid then dont draw it
			if (!cl->infoValid)
			{
				continue;
			}

			if (!CG_TeamColorForEnt(cent, base))
			{
				VectorCopy4(team_color, base);
			}
			VectorCopy4(base, colour);

			arrow_base_scale = 8.0f;
			z_scale = 1.0f;

			// Pulse the radar icon after a voice message
			if (cent->vChatTime + 2000 > cg.time)
			{
				float f = (cent->vChatTime + 2000 - cg.time) / 3000.0f;
				arrow_base_scale = 8.0f + 4.0f * f;
				colour[0] = base[0] + (1.0f - base[0]) * f;
				colour[1] = base[1] + (1.0f - base[1]) * f;
				colour[2] = base[2] + (1.0f - base[2]) * f;
			}

			trap->R_SetColor(colour);

			if (!far_away)
			{
				//we want to scale the thing up/down based on the relative Z (up/down) positioning
				if (cent->lerpOrigin[2] > cg.predictedPlayerState.origin[2])
				{
					//higher, scale up (between 16 and 32)
					float dif = cent->lerpOrigin[2] - cg.predictedPlayerState.origin[2];

					//max out to 2x scale at 1024 units above local player's height
					dif /= 1024.0f;
					if (dif > 1.0f)
					{
						dif = 1.0f;
					}
					z_scale += dif;
				}
				else if (cent->lerpOrigin[2] < cg.predictedPlayerState.origin[2])
				{
					//lower, scale down (between 16 and 8)
					float dif = cg.predictedPlayerState.origin[2] - cent->lerpOrigin[2];

					//half scale at 512 units below local player's height
					dif /= 1024.0f;
					if (dif > 0.5f)
					{
						dif = 0.5f;
					}
					z_scale -= dif;
				}
			}

			arrow_base_scale *= z_scale;

			arrow_w = arrow_base_scale * RADAR_RADIUS / 128;
			arrow_h = arrow_base_scale * RADAR_RADIUS / 128;

			CG_DrawRotatePic2(RADAR_X + RADAR_RADIUS + sin(angle) * distance + x_offset, y + RADAR_RADIUS + cos(angle) * distance, arrow_w, arrow_h, 360 - cent->lerpAngles[YAW] + cg.predictedPlayerState.viewangles[YAW], cgs.media.mAutomapPlayerIcon);
			break;
#endif
		}
		}
	}

	arrow_base_scale = 8.0f;

	arrow_w = arrow_base_scale * RADAR_RADIUS / 128;
	arrow_h = arrow_base_scale * RADAR_RADIUS / 128;

#ifdef SP_GAME
	cgi_R_SetColor(colorTable[CT_WHITE]);
	CG_DrawRotatePic2(RADAR_X + RADAR_RADIUS_X + x_offset, y + RADAR_RADIUS, arrow_w, arrow_h,
		0, cgs.media.mAutomapPlayerIcon, cgs.widthRatioCoef);

	return y + RADAR_RADIUS * 2;
}

/*
=================
CG_DrawAmmoWarning
=================
*/
static void CG_DrawAmmoWarning()
{
	char text[1024] = { 0 };

	if (cg_drawAmmoWarning.integer == 0)
	{
		return;
	}

	if (!cg.lowAmmoWarning)
	{
		return;
	}

	if (weaponData[cg.snap->ps.weapon].ammoIndex == AMMO_NONE)
	{
		//doesn't use ammo, so no warning
		return;
	}

	if (cg.lowAmmoWarning == 2)
	{
		cgi_SP_GetStringTextString("SP_INGAME_INSUFFICIENTENERGY", text, sizeof text);
	}
	else
	{
		return;
	}

	const int w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontSmall, 1.0f);
	cgi_R_Font_DrawString(320 - w / 2, 64, text, colorTable[CT_LTGOLD1], cgs.media.qhFontSmall, -1, 1.0f);
}

//---------------------------------------
static qboolean CG_RenderingFromMiscCamera()
{
	if (cg.snap->ps.viewEntity > 0 &&
		cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		// Only check viewEntities
		if (!Q_stricmp("misc_camera", g_entities[cg.snap->ps.viewEntity].classname))
		{
			// Only doing a misc_camera, so check health.
			if (g_entities[cg.snap->ps.viewEntity].health > 0)
			{
				CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/workingCamera"));
			}
			else
			{
				CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/brokenCamera"));
			}
			// don't render other 2d stuff
			return qtrue;
		}
		if (!Q_stricmp("misc_panel_turret", g_entities[cg.snap->ps.viewEntity].classname))
		{
			// could do a panel turret screen overlay...this is a cheesy placeholder
			CG_DrawPic(30, 90, 128, 300, cgs.media.turretComputerOverlayShader);
			CG_DrawPic(610, 90, -128, 300, cgs.media.turretComputerOverlayShader);
		}
		else
		{
			// FIXME: make sure that this assumption is correct...because I'm assuming that I must be a droid.
			CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/droid_view"));
		}
	}

	// not in misc_camera, render other stuff.
	return qfalse;
}

qboolean cg_usingInFrontOf = qfalse;
qboolean CanUseInfrontOf(const gentity_t*);
qboolean G_GonkCanGiveBacta(const gentity_t* gonk);

static void CG_UseIcon()
{
	cg_usingInFrontOf = CanUseInfrontOf(cg_entities[cg.snap->ps.clientNum].gent);

	// SJE: a gonk with a bacta canister to give (G_GonkCanGiveBacta) under the crosshair gets the use icon too
	qboolean show_hint = cg_usingInFrontOf;
	if (!show_hint)
	{
		CG_ScanForCrosshairEntity(qfalse);
		show_hint = cg.crosshairClientTime == cg.time && cg.crosshairclientNum > 0 && cg.crosshairclientNum < ENTITYNUM_WORLD
			&& G_GonkCanGiveBacta(&g_entities[cg.crosshairclientNum]) ? qtrue : qfalse;
	}

	if (show_hint)
	{
		vec3_t diff = {};
		VectorSubtract(cg_entities[cg.crosshairclientNum].lerpOrigin, cg.refdef.vieworg, diff);

		float distSq = VectorLengthSquared(diff);

		// Only show hint if within 256 units
		if (cg_usingInFrontOf || distSq < (256.0f * 256.0f))
		{
			cgi_R_SetColor(nullptr);
			CG_DrawPic(50, 285, 32, 32, cgs.media.useableHint);
		}
	}
}
#else
	trap->R_SetColor(colorWhite);
	CG_DrawRotatePic2(RADAR_X + RADAR_RADIUS + x_offset, y + RADAR_RADIUS, arrow_w, arrow_h, 0, cgs.media.mAutomapPlayerIcon);

	return y + RADAR_RADIUS * 2;
}

/*
=================
CG_DrawFollow
=================
*/
static qboolean CG_DrawFollow(void)
{
	const char* s = NULL;

	if (!(cg.snap->ps.pm_flags & PMF_FOLLOW))
	{
		return qfalse;
	}

	if (cgs.gametype == GT_POWERDUEL)
	{
		const clientInfo_t* ci = &cgs.clientinfo[cg.snap->ps.clientNum];

		if (ci->duelTeam == DUELTEAM_LONE)
		{
			s = CG_GetStringEdString("MP_INGAME", "FOLLOWINGLONE");
		}
		else if (ci->duelTeam == DUELTEAM_DOUBLE)
		{
			s = CG_GetStringEdString("MP_INGAME", "FOLLOWINGDOUBLE");
		}
		else
		{
			s = CG_GetStringEdString("MP_INGAME", "FOLLOWING");
		}
	}
	else
	{
		s = CG_GetStringEdString("MP_INGAME", "FOLLOWING");
	}

	CG_Text_Paint(320.0f - ((float)CG_Text_Width(s, 0.5f, FONT_SMALL) * 0.5f), 30.0f, 0.5f, colorWhite, s, 0, 0, 0, FONT_SMALL);

	s = cgs.clientinfo[cg.snap->ps.clientNum].name;
	CG_Text_Paint(320.0f - ((float)CG_Text_Width(s, 1.0f, FONT_SMALL) / 2), 60.0f, 1.0f, colorWhite, s, 0, 0, 0, FONT_SMALL);

	return qtrue;
}

#if 0
static void CG_DrawTemporaryStats()
{ //placeholder for testing (draws ammo and force power)
	char s[512];

	if (!cg.snap)
	{
		return;
	}

	sprintf(s, "Force: %i", cg.snap->ps.fd.forcePower);

	CG_DrawBigString(SCREEN_WIDTH - 164, SCREEN_HEIGHT - dmgIndicSize, s, 1.0f);

	sprintf(s, "Ammo: %i", cg.snap->ps.ammo[weaponData[cg.snap->ps.weapon].ammoIndex]);

	CG_DrawBigString(SCREEN_WIDTH - 164, SCREEN_HEIGHT - 112, s, 1.0f);

	sprintf(s, "Health: %i", cg.snap->ps.stats[STAT_HEALTH]);

	CG_DrawBigString(8, SCREEN_HEIGHT - dmgIndicSize, s, 1.0f);

	sprintf(s, "Armor: %i", cg.snap->ps.stats[STAT_ARMOR]);

	CG_DrawBigString(8, SCREEN_HEIGHT - 112, s, 1.0f);
}
#endif

/*
=================
CG_DrawAmmoWarning
=================
*/
static void CG_DrawAmmoWarning(void)
{
#if 0
	const char* s;
	int			w;

	if (!cg_drawStatus.integer)
	{
		return;
	}

	if (cg_drawAmmoWarning.integer == 0) {
		return;
	}

	if (!cg.lowAmmoWarning) {
		return;
	}

	if (cg.lowAmmoWarning == 2) {
		s = "OUT OF AMMO";
	}
	else {
		s = "LOW AMMO WARNING";
	}
	w = CG_DrawStrlen(s) * BIGCHAR_WIDTH;
	CG_DrawBigString(320 - w / 2, 64, s, 1.0f);
#endif
}

/*
=================
CG_DrawWarmup
=================
*/
static void CG_DrawWarmup(void)
{
	int w = 0;
	const char* s = NULL;

	int sec = cg.warmup;
	if (!sec)
	{
		return;
	}

	if (sec < 0)
	{
		//		s = "Waiting for players";
		s = CG_GetStringEdString("MP_INGAME", "WAITING_FOR_PLAYERS");
		w = CG_DrawStrlen(s) * BIGCHAR_WIDTH;
		CG_DrawBigString(320 - w / 2, 24, s, 1.0f);
		cg.warmupCount = 0;
		return;
	}

	if (cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL)
	{
		clientInfo_t* ci1 = NULL;
		clientInfo_t* ci2 = NULL;
		clientInfo_t* ci3 = NULL;

		if (cgs.gametype == GT_POWERDUEL)
		{
			if (cgs.duelist1 != -1)
			{
				ci1 = &cgs.clientinfo[cgs.duelist1];
			}
			if (cgs.duelist2 != -1)
			{
				ci2 = &cgs.clientinfo[cgs.duelist2];
			}
			if (cgs.duelist3 != -1)
			{
				ci3 = &cgs.clientinfo[cgs.duelist3];
			}
		}
		else
		{
			for (int i = 0; i < cgs.maxclients; i++)
			{
				if (cgs.clientinfo[i].infoValid && cgs.clientinfo[i].team == TEAM_FREE)
				{
					if (!ci1)
					{
						ci1 = &cgs.clientinfo[i];
					}
					else
					{
						ci2 = &cgs.clientinfo[i];
					}
				}
			}
		}
		if (ci1 && ci2)
		{
			if (ci3)
			{
				s = va("%s vs %s and %s", ci1->name, ci2->name, ci3->name);
			}
			else
			{
				s = va("%s vs %s", ci1->name, ci2->name);
			}
			w = CG_Text_Width(s, 0.6f, FONT_MEDIUM);
			CG_Text_Paint(320.0f - ((float)w * 0.5f), 60.0f, 0.6f, colorWhite, s, 0, 0, ITEM_TEXTSTYLE_SHADOWEDMORE, FONT_MEDIUM);
		}
	}
	else
	{
		if (cgs.gametype == GT_FFA) s = CG_GetStringEdString("MENUS", "FREE_FOR_ALL"); //"Free For All";
		else if (cgs.gametype == GT_HOLOCRON) s = CG_GetStringEdString("MENUS", "HOLOCRON_FFA"); //"Holocron FFA";
		else if (cgs.gametype == GT_JEDIMASTER) s = "Jedi Master";
		else if (cgs.gametype == GT_TEAM) s = CG_GetStringEdString("MENUS", "TEAM_FFA"); //"Team FFA";
		else if (cgs.gametype == GT_SIEGE) s = CG_GetStringEdString("MENUS", "SIEGE"); //"Siege";
		else if (cgs.gametype == GT_CTF) s = CG_GetStringEdString("MENUS", "CAPTURE_THE_FLAG"); //"Capture the Flag";
		else if (cgs.gametype == GT_CTY) s = CG_GetStringEdString("MENUS", "CAPTURE_THE_YSALIMARI");
		//"Capture the Ysalamiri";
		else if (cgs.gametype == GT_SINGLE_PLAYER) s = "missions";
		else s = "";
		w = CG_Text_Width(s, 1.5f, FONT_MEDIUM);
		CG_Text_Paint(
			320.0f - ((float)w * 0.5f),
			90.0f,
			1.5f,
			colorWhite,
			s,
			0,
			0,
			ITEM_TEXTSTYLE_SHADOWEDMORE,
			FONT_MEDIUM
		);
	}

	sec = (sec - cg.time) / 1000;
	if (sec < 0)
	{
		cg.warmup = 0;
		sec = 0;
	}
	//	s = va( "Starts in: %i", sec + 1 );
	s = va("%s: %i", CG_GetStringEdString("MP_INGAME", "STARTS_IN"), sec + 1);
	if (sec != cg.warmupCount)
	{
		cg.warmupCount = sec;

		if (cgs.gametype != GT_SIEGE)
		{
			switch (sec)
			{
			case 0:
				trap->S_StartLocalSound(cgs.media.count1Sound, CHAN_ANNOUNCER);
				break;
			case 1:
				trap->S_StartLocalSound(cgs.media.count2Sound, CHAN_ANNOUNCER);
				break;
			case 2:
				trap->S_StartLocalSound(cgs.media.count3Sound, CHAN_ANNOUNCER);
				break;
			default:
				break;
			}
		}
	}
	float scale = 0.0f;
	switch (cg.warmupCount)
	{
	case 0:
		scale = 1.25f;
		break;
	case 1:
		scale = 1.15f;
		break;
	case 2:
		scale = 1.05f;
		break;
	default:
		scale = 0.9f;
		break;
	}

	w = CG_Text_Width(s, scale, FONT_MEDIUM);
	CG_Text_Paint(320.0f - ((float)w * 0.5f), 125.0f, scale, colorWhite, s, 0, 0, ITEM_TEXTSTYLE_SHADOWEDMORE, FONT_MEDIUM);
}

//==================================================================================
/*
=================
CG_DrawTimedMenus
=================
*/
static void CG_DrawTimedMenus()
{
	if (cg.voiceTime)
	{
		const int t = cg.time - cg.voiceTime;
		if (t > 2500)
		{
			Menus_CloseByName("voiceMenu");
			trap->Cvar_Set("cl_conXOffset", "0");
			cg.voiceTime = 0;
		}
	}
}

static void CG_DrawFlagStatus()
{
	int my_flag_taken_shader = 0;
	int their_flag_shader = 0;
	int start_draw_pos = 2;
	const int ico_size = 32;

	//Raz: was missing this
	trap->R_SetColor(NULL);

	if (!cg.snap)
	{
		return;
	}

	if (cgs.gametype != GT_CTF && cgs.gametype != GT_CTY)
	{
		return;
	}

	const int team = cg.snap->ps.persistant[PERS_TEAM];

	if (cgs.gametype == GT_CTY)
	{
		if (team == TEAM_RED)
		{
			my_flag_taken_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_rflag_x");
			their_flag_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_bflag_ys");
		}
		else
		{
			my_flag_taken_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_bflag_x");
			their_flag_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_rflag_ys");
		}
	}
	else
	{
		if (team == TEAM_RED)
		{
			my_flag_taken_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_rflag_x");
			their_flag_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_bflag");
		}
		else
		{
			my_flag_taken_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_bflag_x");
			their_flag_shader = trap->R_RegisterShaderNoMip("gfx/hud/mpi_rflag");
		}
	}

	if (CG_YourTeamHasFlag())
	{
		CG_DrawPic(2, 330 - start_draw_pos, ico_size, ico_size, their_flag_shader);
		start_draw_pos += ico_size + 2;
	}

	if (CG_OtherTeamHasFlag())
	{
		CG_DrawPic(2, 330 - start_draw_pos, ico_size, ico_size, my_flag_taken_shader);
	}
}

// breath bar (DH 2026-10-25, cg_drawAirBar): while the player uses up air under water, a blue bar above the
// HUD shrinks towards its middle as the air runs out (12 seconds of air; empty = drowning)
#define AIRBAR_W			296.0f
#define AIRBAR_H			8.0f
#define AIRBAR_X			((SCREEN_WIDTH - AIRBAR_W) * 0.5f)
#define AIRBAR_Y			420.0f

static void CG_DrawAirBar(float frac)
{
	vec4_t fill = { 0.15f, 0.4f, 1.0f, 0.9f };
	vec4_t back = { 0.0f, 0.0f, 0.0f, 0.4f };

	if (frac < 0.0f) frac = 0.0f;
	if (frac > 1.0f) frac = 1.0f;
	CG_FillRect(AIRBAR_X, AIRBAR_Y, AIRBAR_W, AIRBAR_H, back);
	CG_FillRect(AIRBAR_X + AIRBAR_W * (1.0f - frac) * 0.5f, AIRBAR_Y, AIRBAR_W * frac, AIRBAR_H, fill);
	CG_DrawRect(AIRBAR_X, AIRBAR_Y, AIRBAR_W, AIRBAR_H, 0.5f, colorTable[CT_BLACK]);
}

//draw meter showing sprint fuel when it's not full
#define SPFUELBAR_H			100.0f
#define SPFUELBAR_W			5.0f
#define SPFUELBAR_X			(SCREEN_WIDTH-SPFUELBAR_W-4.0f)
#define SPFUELBAR_Y			240.0f

static void CG_DrawSprintFuel()
{
	vec4_t aColor = { 0.0f, 0.3f, 0.6f, 0.8f };
	vec4_t b_color = { 0.0f, 0.0f, 0.0f, 0.3f };
	vec4_t cColor = { 0.5f, 0.5f, 0.5f, 0.1f };
	const float x = SPFUELBAR_X;
	const float y = SPFUELBAR_Y;
	float percent = (float)cg.snap->ps.sprintFuel / 100.0f * SPFUELBAR_H;

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (percent > SPFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	//color of the bar
	aColor[0] = 0.0f;
	aColor[1] = 0.3f;
	aColor[2] = 0.6f;
	aColor[3] = 0.8f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, SPFUELBAR_W, SPFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (SPFUELBAR_H - percent), SPFUELBAR_W - 0.5f,
		SPFUELBAR_H - 0.5f - (SPFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, SPFUELBAR_W - 0.5f, SPFUELBAR_H - percent, cColor);
}

//draw meter showing jetpack fuel when it's not full

#define JPFUELBAR_H			100.0f
#define JPFUELBAR_W			5.0f
#define JPFUELBAR_X			(SCREEN_WIDTH-JPFUELBAR_W-4.0f)
#define JPFUELBAR_Y			240.0f

static void CG_DrawJetpackFuel(void)
{
	vec4_t aColor = { 0.5f, 0.0f, 0.0f, 0.8f };
	vec4_t b_color = { 0.0f, 0.0f, 0.0f, 0.3f };
	vec4_t cColor = { 0.5f, 0.5f, 0.5f, 0.1f };
	float x = JPFUELBAR_X;
	const float y = JPFUELBAR_Y;
	float percent = (float)cg.snap->ps.jetpackFuel / 100.0f * JPFUELBAR_H;

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (percent > JPFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		x -= SPFUELBAR_W + 4.0f;
	}

	//color of the bar
	aColor[0] = 0.5f;
	aColor[1] = 0.0f;
	aColor[2] = 0.0f;
	aColor[3] = 0.8f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, JPFUELBAR_W, JPFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (JPFUELBAR_H - percent), JPFUELBAR_W - 0.5f,
		JPFUELBAR_H - 0.5f - (JPFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, JPFUELBAR_W - 0.5f, JPFUELBAR_H - percent, cColor);
}

//draw meter showing cloak fuel when it's not full
#define CLFUELBAR_H			100.0f
#define CLFUELBAR_W			5.0f
#define CLFUELBAR_X			(SCREEN_WIDTH-CLFUELBAR_W-4.0f)
#define CLFUELBAR_Y			240.0f

static void CG_DrawCloakFuel(void)
{
	vec4_t aColor = { 0.0f, 0.0f, 0.6f, 0.8f };
	vec4_t b_color = { 0.0f, 0.0f, 0.0f, 0.3f };
	vec4_t cColor = { 0.1f, 0.1f, 0.3f, 0.1f };
	float x = CLFUELBAR_X;
	const float y = CLFUELBAR_Y;
	float percent = (float)cg.snap->ps.cloakFuel / 100.0f * CLFUELBAR_H;

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (percent > CLFUELBAR_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		x -= SPFUELBAR_W + 4.0f;
	}

	if (cg.snap->ps.jetpackFuel < 100)
	{
		x -= JPFUELBAR_W + 8.0f;
	}

	//color of the bar
	aColor[0] = 0.0f;
	aColor[1] = 0.0f;
	aColor[2] = 0.6f;
	aColor[3] = 0.8f;

	//color of the border
	b_color[0] = 0.0f;
	b_color[1] = 0.0f;
	b_color[2] = 0.0f;
	b_color[3] = 0.3f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.1f;
	cColor[1] = 0.1f;
	cColor[2] = 0.3f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, CLFUELBAR_W, CLFUELBAR_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much fuel there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (CLFUELBAR_H - percent), CLFUELBAR_W - 0.5f,
		CLFUELBAR_H - 0.5f - (CLFUELBAR_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, CLFUELBAR_W - 0.5f, CLFUELBAR_H - percent, cColor);
}

//draw meter showing e-web health when it is in use
#define EWEBHEALTH_H			100.0f
#define EWEBHEALTH_W			5.0f
#define EWEBHEALTH_X			(SCREEN_WIDTH-EWEBHEALTH_W-4.0f)
#define EWEBHEALTH_Y			240.0f

static void CG_DrawEWebHealth(void)
{
	vec4_t aColor = { 0.5f, 0.0f, 0.0f, 0.8f };
	vec4_t cColor = { 0.5f, 0.5f, 0.5f, 0.1f };
	float x = EWEBHEALTH_X;
	const float y = EWEBHEALTH_Y;
	const centity_t* eweb = &cg_entities[cg.predictedPlayerState.emplacedIndex];
	float percent = (float)eweb->currentState.health / eweb->currentState.maxhealth * EWEBHEALTH_H;

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (percent > EWEBHEALTH_H)
	{
		return;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (percent < 0.1f)
	{
		percent = 0.1f;
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		x -= SPFUELBAR_W + 4.0f;
	}

	if (cg.snap->ps.jetpackFuel < 100)
	{
		x -= JPFUELBAR_W + 8.0f;
	}
	if (cg.snap->ps.cloakFuel < 100)
	{
		x -= JPFUELBAR_W + 12.0f;
	}

	//color of the bar
	aColor[0] = 0.5f;
	aColor[1] = 0.0f;
	aColor[2] = 0.0f;
	aColor[3] = 0.8f;

	//color of greyed out "missing fuel"
	cColor[0] = 0.5f;
	cColor[1] = 0.5f;
	cColor[2] = 0.5f;
	cColor[3] = 0.1f;

	//draw the background (black)
	CG_DrawRect(x, y, EWEBHEALTH_W, EWEBHEALTH_H, 0.5f, colorTable[CT_BLACK]);

	//now draw the part to show how much health there is in the color specified
	CG_FillRect(x + 0.5f, y + 0.5f + (EWEBHEALTH_H - percent), EWEBHEALTH_W - 0.5f,
		EWEBHEALTH_H - 0.5f - (EWEBHEALTH_H - percent), aColor);

	//then draw the other part greyed out
	CG_FillRect(x + 0.5f, y + 0.5f, EWEBHEALTH_W - 0.5f, EWEBHEALTH_H - percent, cColor);
}

int cgRageTime = 0;
int cgRageFadeTime = 0;
float cgRageFadeVal = 0;

int cgRageRecTime = 0;
int cgRageRecFadeTime = 0;
float cgRageRecFadeVal = 0;

int cgAbsorbTime = 0;
int cgAbsorbFadeTime = 0;
float cgAbsorbFadeVal = 0;

int cgProtectTime = 0;
int cgProtectFadeTime = 0;
float cgProtectFadeVal = 0;

int cgYsalTime = 0;
int cgYsalFadeTime = 0;
float cgYsalFadeVal = 0;

qboolean gCGHasFallVector = qfalse;
vec3_t gCGFallVector;

/*
=================
CG_Draw2D
=================
*/
extern int cgSiegeRoundState;
extern int cgSiegeRoundTime;

extern int team1Timed;
extern int team2Timed;

int cg_beatingSiegeTime = 0;

int cgSiegeRoundBeganTime = 0;
int cgSiegeRoundCountTime = 0;

static void CG_DrawSiegeTimer(const int timeRemaining, const qboolean isMyTeam)
{
	int f_color = 0;
	int minutes = 0;
	char time_str[1024] = { 0 };

	const menuDef_t* menu_hud = Menus_FindByName("mp_timer");
	if (!menu_hud)
	{
		return;
	}

	const itemDef_t* item = Menu_FindItemByName(menu_hud, "frame");

	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	int seconds = timeRemaining;

	while (seconds >= 60)
	{
		minutes++;
		seconds -= 60;
	}

	strcpy(time_str, va("%i:%02i", minutes, seconds));

	if (isMyTeam)
	{
		f_color = CT_HUD_RED;
	}
	else
	{
		f_color = CT_HUD_GREEN;
	}

	item = Menu_FindItemByName(menu_hud, "timer");
	if (item)
	{
		CG_DrawProportionalString(
			item->window.rect.x,
			item->window.rect.y,
			time_str,
			UI_SMALLFONT | UI_DROPSHADOW,
			colorTable[f_color]);
	}
}

static void CG_DrawSiegeDeathTimer(const int timeRemaining)
{
	int minutes = 0;
	char time_str[1024] = { 0 };

	const menuDef_t* menu_hud = Menus_FindByName("mp_timer");
	if (!menu_hud)
	{
		return;
	}

	itemDef_t* item = Menu_FindItemByName(menu_hud, "frame");

	if (item)
	{
		trap->R_SetColor(item->window.foreColor);
		CG_DrawPic(
			item->window.rect.x,
			item->window.rect.y,
			item->window.rect.w,
			item->window.rect.h,
			item->window.background);
	}

	int seconds = timeRemaining;

	while (seconds >= 60)
	{
		minutes++;
		seconds -= 60;
	}

	if (seconds < 10)
	{
		strcpy(time_str, va("%i:0%i", minutes, seconds));
	}
	else
	{
		strcpy(time_str, va("%i:%i", minutes, seconds));
	}

	item = Menu_FindItemByName(menu_hud, "deathtimer");
	if (item)
	{
		CG_DrawProportionalString(
			item->window.rect.x,
			item->window.rect.y,
			time_str,
			UI_SMALLFONT | UI_DROPSHADOW,
			item->window.foreColor);
	}
}

int cgSiegeEntityRender = 0;

static void CG_DrawSiegeHUDItem(void)
{
	void* g2 = NULL;
	qhandle_t handle = 0;
	vec3_t origin = { 0.0f, 0.0f, 0.0f }, angles = { 0.0f, 0.0f, 0.0f };
	vec3_t mins = { 0 }, maxs = { 0 };
	const centity_t* cent = &cg_entities[cgSiegeEntityRender];

	if (cent->ghoul2)
	{
		g2 = cent->ghoul2;
		handle = 0;
	}
	else
	{
		handle = cgs.game_models[cent->currentState.modelIndex];
		g2 = NULL;
	}

	if (handle)
	{
		trap->R_ModelBounds(handle, mins, maxs);
	}
	else
	{
		VectorSet(mins, -16, -16, -20);
		VectorSet(maxs, 16, 16, 32);
	}

	origin[2] = -0.5f * (mins[2] + maxs[2]);
	origin[1] = 0.5f * (mins[1] + maxs[1]);
	const float len = 0.5f * (maxs[2] - mins[2]);
	origin[0] = len / 0.268;

	VectorClear(angles);
	angles[YAW] = cg.autoAngles[YAW];

	CG_Draw3DModel(8, 8, 64, 64, handle, g2, cent->currentState.g2radius, 0, origin, angles);

	cgSiegeEntityRender = 0; //reset for next frame
}

/*====================================
chatbox functionality -rww
====================================*/
#define	CHATBOX_CUTOFF_LEN	550
#define	CHATBOX_FONT_HEIGHT	20

//utility func, insert a string into a string at the specified
//place (assuming this will not overflow the buffer)
static void CG_ChatBox_StrInsert(char* buffer, const int place, const char* str)
{
	const int ins_len = strlen(str);
	int i = strlen(buffer);
	int k = 0;

	buffer[i + ins_len + 1] = 0; //terminate the string at its new length
	while (i >= place)
	{
		buffer[i + ins_len] = buffer[i];
		i--;
	}

	i++;
	while (k < ins_len)
	{
		buffer[i] = str[k];
		i++;
		k++;
	}
}

//add chatbox string
void CG_ChatBox_AddString(char* chat_str)
{
	chatBoxItem_t* chat = &cg.chatItems[cg.chatItemActive];

	if (cg_chatBox.integer <= 0)
	{
		//don't bother then.
		return;
	}

	memset(chat, 0, sizeof(chatBoxItem_t));

	if (strlen(chat_str) > sizeof chat->string)
	{
		//too long, terminate at proper len.
		chat_str[sizeof chat->string - 1] = 0;
	}

	strcpy(chat->string, chat_str);
	chat->time = cg.time + cg_chatBox.integer;

	chat->lines = 1;

	float chat_len = CG_Text_Width(chat->string, 1.0f, FONT_SMALL);
	if (chat_len > CHATBOX_CUTOFF_LEN)
	{
		//we have to break it into segments...
		int i = 0;
		int last_line_pt = 0;
		char s[2] = { 0 };

		chat_len = 0;
		while (chat->string[i])
		{
			s[0] = chat->string[i];
			s[1] = 0;
			chat_len += CG_Text_Width(s, 0.65f, FONT_SMALL);

			if (chat_len >= CHATBOX_CUTOFF_LEN)
			{
				int j = i;
				while (j > 0 && j > last_line_pt)
				{
					if (chat->string[j] == ' ')
					{
						break;
					}
					j--;
				}
				if (chat->string[j] == ' ')
				{
					i = j;
				}

				chat->lines++;
				CG_ChatBox_StrInsert(chat->string, i, "\n");
				i++;
				chat_len = 0;
				last_line_pt = i + 1;
			}
			i++;
		}
	}

	cg.chatItemActive++;
	if (cg.chatItemActive >= MAX_CHATBOX_ITEMS)
	{
		cg.chatItemActive = 0;
	}
}

//insert item into array (rearranging the array if necessary)
static void CG_ChatBox_ArrayInsert(chatBoxItem_t** array, const int ins_point, const int max_num, chatBoxItem_t* item)
{
	if (array[ins_point])
	{
		//recursively call, to move everything up to the top
		if (ins_point + 1 >= max_num)
		{
			trap->Error(ERR_DROP, "CG_ChatBox_ArrayInsert: Exceeded array size");
		}
		CG_ChatBox_ArrayInsert(array, ins_point + 1, max_num, array[ins_point]);
	}

	//now that we have moved anything that would be in this slot up, insert what we want into the slot
	array[ins_point] = item;
}

//go through all the chat strings and draw them if they are not yet expired
static void CG_ChatBox_DrawStrings(void)
{
	chatBoxItem_t* draw_these[MAX_CHATBOX_ITEMS] = { 0 };
	int num_to_draw = 0;
	int lines_to_draw = 0;
	int i = 0;
	float y = cg.scoreBoardShowing ? 475 : cg_chatBoxHeight.integer;
	const float font_scale = 0.65f;

	if (!cg_chatBox.integer)
	{
		return;
	}

	memset(draw_these, 0, sizeof draw_these);

	while (i < MAX_CHATBOX_ITEMS)
	{
		if (cg.chatItems[i].time >= cg.time)
		{
			int check = num_to_draw;
			int insertion_point = num_to_draw;

			while (check >= 0)
			{
				if (draw_these[check] &&
					cg.chatItems[i].time < draw_these[check]->time)
				{
					//insert here
					insertion_point = check;
				}
				check--;
			}
			CG_ChatBox_ArrayInsert(draw_these, insertion_point, MAX_CHATBOX_ITEMS, &cg.chatItems[i]);
			num_to_draw++;
			lines_to_draw += cg.chatItems[i].lines;
		}
		i++;
	}

	if (!num_to_draw)
	{
		//nothing, then, just get out of here now.
		return;
	}

	//move initial point up so we draw bottom-up (visually)
	y -= CHATBOX_FONT_HEIGHT * font_scale * lines_to_draw;

	//we have the items we want to draw, just quickly loop through them now
	i = 0;
	while (i < num_to_draw)
	{
		const int x = 10;
		CG_Text_Paint(x, y - 50, font_scale, colorWhite, draw_these[i]->string, 0, 0, ITEM_TEXTSTYLE_OUTLINED, FONT_SMALL);
		y += CHATBOX_FONT_HEIGHT * font_scale * draw_these[i]->lines;
		i++;
	}
}

void CGCam_DoFade(void);
#endif

// grenades (2026-10-31): a flash grenade whites out the screen of a player who sees it go off (G_GrenadeStatus)
// grenades (2026-10-31): a flash grenade whites out the screen of a player who sees it go off (EV_FLASHGRENADE on the player, G_GrenadeStatus)
static int cgGrenadeFlashStart = 0;
static int cgGrenadeFlashLength = 0;

void CG_GrenadeFlash(const int duration)
{
	if (duration <= 0 || (cgGrenadeFlashStart + cgGrenadeFlashLength > cg.time + duration && cgGrenadeFlashStart <= cg.time))
	{
		return; // nothing, or already blinded longer
	}
	cgGrenadeFlashStart = cg.time;
	cgGrenadeFlashLength = duration;
}

#ifdef SP_GAME
static void CG_DrawGrenadeFlash()
{
#else
static void CG_DrawGrenadeFlash(void)
{
#endif
	const int t = cg.time - cgGrenadeFlashStart;

	if (cgGrenadeFlashLength <= 0 || t < 0 || t >= cgGrenadeFlashLength)
	{
		if (t < 0)
		{
			cgGrenadeFlashLength = 0; // the clock went back (new map, a load)
		}
		return;
	}
#ifndef SP_GAME
	{
#endif
	// full white for the first third, then it fades
	const float hold = cgGrenadeFlashLength * 0.35f;
	vec4_t white = { 1.0f, 1.0f, 1.0f, t < hold ? 1.0f : 1.0f - (t - hold) / (cgGrenadeFlashLength - hold) };
	CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, white);
}

#ifdef SP_GAME
static void CG_Draw2DScreenTints()
{
	float rage_time = 0.0f, rage_rec_time = 0.0f, absorb_time = 0.0f, protect_time = 0.0f;
	vec4_t hcolor{};
#else
}

static void CG_Draw2DScreenTints(void)
{
	vec4_t hcolor = { 0.0f, 0.0f, 0.0f, 0.0f };

	//cutscene camera fade code
	CGCam_DoFade();

	if (cgs.clientinfo[cg.snap->ps.clientNum].team != TEAM_SPECTATOR)
	{
		float ysal_time = 0.0f;
		float protect_time = 0.0f;
		float absorb_time = 0.0f;
		float rage_rec_time = 0.0f;
		float rage_time = 0.0f;
#endif
	//force effects
	if (cg.snap->ps.SHR_forcePowersActive & 1 << FP_RAGE)
	{
		if (!cgRageTime)
		{
			cgRageTime = cg.time;
		}

		rage_time = (float)(cg.time - cgRageTime);

		rage_time /= 9000;

		if (rage_time < 0)
		{
			rage_time = 0;
		}
#ifdef SP_GAME
		if (rage_time > 0.15f)
		{
#else
			if (rage_time > 0.15)
			{
#endif
			rage_time = 0.15f;
		}

		hcolor[3] = rage_time;
		hcolor[0] = 0.7f;
		hcolor[1] = 0;
		hcolor[2] = 0;

		if (!cg.renderingThirdPerson)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}

		cgRageFadeTime = 0;
		cgRageFadeVal = 0;
	}
	else if (cgRageTime)
	{
		if (!cgRageFadeTime)
		{
			cgRageFadeTime = cg.time;
			cgRageFadeVal = 0.15f;
		}

		rage_time = cgRageFadeVal;

		cgRageFadeVal -= (cg.time - cgRageFadeTime) * 0.000005f;

		if (rage_time < 0)
		{
			rage_time = 0;
		}
		if (rage_time > 0.15f)
		{
			rage_time = 0.15f;
		}

		if (cg.snap->ps.SHR_forceRageRecoveryTime > cg.time)
		{
			float check_rage_rec_time = rage_time;

			if (check_rage_rec_time < 0.15f)
			{
				check_rage_rec_time = 0.15f;
			}

			hcolor[3] = check_rage_rec_time;
			hcolor[0] = rage_time * 4;
			if (hcolor[0] < 0.2f)
			{
				hcolor[0] = 0.2f;
			}
			hcolor[1] = 0.2f;
			hcolor[2] = 0.2f;
		}
		else
		{
			hcolor[3] = rage_time;
			hcolor[0] = 0.7f;
			hcolor[1] = 0;
			hcolor[2] = 0;
		}

		if (!cg.renderingThirdPerson && rage_time)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}
		else
		{
			if (cg.snap->ps.SHR_forceRageRecoveryTime > cg.time)
			{
				hcolor[3] = 0.15f;
				hcolor[0] = 0.2f;
				hcolor[1] = 0.2f;
				hcolor[2] = 0.2f;
				CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
			}
			cgRageTime = 0;
		}
	}
	else if (cg.snap->ps.SHR_forceRageRecoveryTime > cg.time)
	{
		if (!cgRageRecTime)
		{
			cgRageRecTime = cg.time;
		}

		rage_rec_time = (float)(cg.time - cgRageRecTime);

		rage_rec_time /= 9000;

		if (rage_rec_time < 0.15f) //0)
		{
			rage_rec_time = 0.15f; //0;
		}
		if (rage_rec_time > 0.15f)
		{
			rage_rec_time = 0.15f;
		}

		hcolor[3] = rage_rec_time;
		hcolor[0] = 0.2f;
		hcolor[1] = 0.2f;
		hcolor[2] = 0.2f;

		if (!cg.renderingThirdPerson)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}

		cgRageRecFadeTime = 0;
		cgRageRecFadeVal = 0;
	}
	else if (cgRageRecTime)
	{
		if (!cgRageRecFadeTime)
		{
			cgRageRecFadeTime = cg.time;
			cgRageRecFadeVal = 0.15f;
		}

		rage_rec_time = cgRageRecFadeVal;

		cgRageRecFadeVal -= (cg.time - cgRageRecFadeTime) * 0.000005f;

		if (rage_rec_time < 0)
		{
			rage_rec_time = 0;
		}
		if (rage_rec_time > 0.15f)
		{
			rage_rec_time = 0.15f;
		}

		hcolor[3] = rage_rec_time;
		hcolor[0] = 0.2f;
		hcolor[1] = 0.2f;
		hcolor[2] = 0.2f;

		if (!cg.renderingThirdPerson && rage_rec_time)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}
		else
		{
			cgRageRecTime = 0;
		}
	}

#ifndef SP_GAME
		if (cg.snap->ps.fd.forcePowersActive & 1 << FP_PROJECTION)
		{
			// Force Projection: the caster looks through his copy's "remote" view while he can't be hurt (as MD 9 SP)
			static qhandle_t projectionShader = 0;
			const float pulse = 0.5f + 0.5f * sin(cg.time * 0.004f);
			const vec4_t projectionTint = { 0.35f, 0.6f, 1.0f, 0.12f + 0.06f * pulse };

			if (!projectionShader)
			{
				projectionShader = trap->R_RegisterShaderNoMip("gfx/2d/droid_view");
			}
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, projectionTint);
			CG_DrawPic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, projectionShader);
		}

		if (cg.snap->ps.fd.forcePowersActive & 1 << FP_DARK_STASIS)
		{
			// Dark Stasis: the screen tinted red, pulsing, with the damage-sense ring round it
			static qhandle_t dmgSenseShader = 0;
			const float pulse = 0.5f + 0.5f * sin(cg.time * 0.006f);
			const vec4_t darkStasisTint = { 0.55f, 0.0f, 0.0f, 0.16f + 0.12f * pulse };
			const vec4_t darkStasisRing = { 1.0f, 0.75f + 0.25f * pulse, 0.75f + 0.25f * pulse, 1.0f };

			if (!dmgSenseShader)
			{
				dmgSenseShader = trap->R_RegisterShaderNoMip("gfx/2d/dmgsense");
			}
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, darkStasisTint);
			trap->R_SetColor(darkStasisRing);
			CG_DrawPic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, dmgSenseShader);
			trap->R_SetColor(NULL);
		}
#endif

	if (cg.snap->ps.SHR_forcePowersActive & 1 << FP_ABSORB)
	{
		if (!cgAbsorbTime)
		{
			cgAbsorbTime = cg.time;
		}

		absorb_time = (float)(cg.time - cgAbsorbTime);

		absorb_time /= 9000;

		if (absorb_time < 0)
		{
			absorb_time = 0;
		}
		if (absorb_time > 0.15f)
		{
			absorb_time = 0.15f;
		}

		hcolor[3] = absorb_time / 2;
		hcolor[0] = 0;
		hcolor[1] = 0;
		hcolor[2] = 0.7f;

		if (!cg.renderingThirdPerson)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}

		cgAbsorbFadeTime = 0;
		cgAbsorbFadeVal = 0;
	}
	else if (cgAbsorbTime)
	{
		if (!cgAbsorbFadeTime)
		{
			cgAbsorbFadeTime = cg.time;
			cgAbsorbFadeVal = 0.15f;
		}

		absorb_time = cgAbsorbFadeVal;

		cgAbsorbFadeVal -= (cg.time - cgAbsorbFadeTime) * 0.000005f;

		if (absorb_time < 0)
		{
			absorb_time = 0;
		}
		if (absorb_time > 0.15f)
		{
			absorb_time = 0.15f;
		}

		hcolor[3] = absorb_time / 2;
		hcolor[0] = 0;
		hcolor[1] = 0;
		hcolor[2] = 0.7f;

		if (!cg.renderingThirdPerson && absorb_time)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}
		else
		{
			cgAbsorbTime = 0;
		}
	}

	if (cg.snap->ps.SHR_forcePowersActive & 1 << FP_PROTECT)
	{
		if (!cgProtectTime)
		{
			cgProtectTime = cg.time;
		}

		protect_time = (float)(cg.time - cgProtectTime);

		protect_time /= 9000;

		if (protect_time < 0)
		{
			protect_time = 0;
		}
		if (protect_time > 0.15f)
		{
			protect_time = 0.15f;
		}

		hcolor[3] = protect_time / 2;
		hcolor[0] = 0;
		hcolor[1] = 0.7f;
		hcolor[2] = 0;

		if (!cg.renderingThirdPerson)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}

		cgProtectFadeTime = 0;
		cgProtectFadeVal = 0;
	}
	else if (cgProtectTime)
	{
		if (!cgProtectFadeTime)
		{
			cgProtectFadeTime = cg.time;
			cgProtectFadeVal = 0.15f;
		}

		protect_time = cgProtectFadeVal;

		cgProtectFadeVal -= (cg.time - cgProtectFadeTime) * 0.000005f;

		if (protect_time < 0)
		{
			protect_time = 0;
		}
		if (protect_time > 0.15f)
		{
			protect_time = 0.15f;
		}

		hcolor[3] = protect_time / 2;
		hcolor[0] = 0;
		hcolor[1] = 0.7f;
		hcolor[2] = 0;

		if (!cg.renderingThirdPerson && protect_time)
		{
			CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
		}
		else
		{
			cgProtectTime = 0;
		}
	}

#ifndef SP_GAME
		if (cg.snap->ps.rocketLockIndex != ENTITYNUM_NONE && cg.time - cg.snap->ps.rocketLockTime > 0)
		{
			CG_DrawRocketLocking(cg.snap->ps.rocketLockIndex);
		}

		if (BG_HasYsalamiri(cgs.gametype, &cg.snap->ps))
		{
			if (!cgYsalTime)
			{
				cgYsalTime = cg.time;
			}

			ysal_time = (float)(cg.time - cgYsalTime);

			ysal_time /= 9000;

			if (ysal_time < 0)
			{
				ysal_time = 0;
			}
			if (ysal_time > 0.15f)
			{
				ysal_time = 0.15f;
			}

			hcolor[3] = ysal_time / 2;
			hcolor[0] = 0.7f;
			hcolor[1] = 0.7f;
			hcolor[2] = 0;

			if (!cg.renderingThirdPerson)
			{
				CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
			}

			cgYsalFadeTime = 0;
			cgYsalFadeVal = 0;
		}
		else if (cgYsalTime)
		{
			if (!cgYsalFadeTime)
			{
				cgYsalFadeTime = cg.time;
				cgYsalFadeVal = 0.15f;
			}

			ysal_time = cgYsalFadeVal;

			cgYsalFadeVal -= (cg.time - cgYsalFadeTime) * 0.000005f;

			if (ysal_time < 0)
			{
				ysal_time = 0;
			}
			if (ysal_time > 0.15f)
			{
				ysal_time = 0.15f;
			}

			hcolor[3] = ysal_time / 2;
			hcolor[0] = 0.7f;
			hcolor[1] = 0.7f;
			hcolor[2] = 0;

			if (!cg.renderingThirdPerson && ysal_time)
			{
				CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
			}
			else
			{
				cgYsalTime = 0;
			}
		}
	}
#endif

	if (cg.refdef.viewContents & CONTENTS_LAVA)
	{
		//tint screen red
		const float phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
#ifdef SP_GAME
		hcolor[3] = 0.5f + 0.15f * sin(phase);
#else
		hcolor[3] = 0.5 + 0.15f * sin(phase);
#endif
		hcolor[0] = 0.7f;
		hcolor[1] = 0;
		hcolor[2] = 0;

		CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
	}
	else if (cg.refdef.viewContents & CONTENTS_SLIME)
	{
		//tint screen green
		const float phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
#ifdef SP_GAME
		hcolor[3] = 0.4f + 0.1f * sin(phase);
#else
		hcolor[3] = 0.4 + 0.1f * sin(phase);
#endif
		hcolor[0] = 0;
		hcolor[1] = 0.7f;
		hcolor[2] = 0;

		CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
	}
	else if (cg.refdef.viewContents & CONTENTS_WATER)
	{
#ifdef SP_GAME
		//tint screen light blue -- FIXME: check to see if in fog?
		const float phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
		hcolor[3] = 0.3f + 0.05f * sin(phase);
#else
		//tint screen light blue -- FIXME: don't do this if CONTENTS_FOG? (in case someone *does* make a water shader with fog in it?)
		const float phase = cg.time / 1000.0f * WAVE_FREQUENCY * M_PI * 2;
		hcolor[3] = 0.3f + 0.05f * sinf(phase);
#endif
		hcolor[0] = 0;
		hcolor[1] = 0.2f;
		hcolor[2] = 0.8f;

		CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);
	}

	CG_DrawGrenadeFlash(); // grenades (2026-10-31): blinded by a flash grenade
}

#ifdef SP_GAME
/*
=================
CG_Draw2D
=================
*/
extern void CG_SaberClashFlare();
extern void CG_SaberBlockFlare();

extern int cg_pazaakPrintTime;
static void CG_VehDottedLine(const float x1, const float y1, const float x2, const float y2, const int num_dots,
	const vec4_t color)
{
	const vec4_t dot_color = { color[0], color[1], color[2], 0.5f };
	cgi_R_SetColor(dot_color);
	for (int i = 0; i < num_dots; i++)
	{
		CG_DrawPic(x1 + (x2 - x1) * i / num_dots - 0.5f, y1 + (y2 - y1) * i / num_dots - 0.5f, 1, 1,
			cgs.media.whiteShader);
	}
}

/*
==================
CG_DrawVehicleTargets

Flying a fighter, as in MP: brackets on the other piloted ships (red: enemies, green: the player's side), and for a
moving enemy one, where to aim so the shots meet it (the lead indicator, cg_drawVehLeadIndicator).
==================
*/
// the camera position, for the saber block target lock range (g_active.cpp G_SaberTargetLock): the lock reaches as
// far as the crosshair names show (256 units from the view)
void CG_TargetLockViewOrg(vec3_t out)
{
	VectorCopy(cg.refdef.vieworg, out);
}

// the interpolated origin of the locked enemy (game frames move NPCs in steps): the lock follows it without shaking
qboolean CG_TargetLockEntOrigin(const int num, vec3_t out)
{
	if (num < 0 || num >= ENTITYNUM_WORLD || VectorCompare(cg_entities[num].lerpOrigin, vec3_origin))
	{
		return qfalse;
	}
	VectorCopy(cg_entities[num].lerpOrigin, out);
	return qtrue;
}
#endif

/*
=====================
Vehicle target lock marker (g_vehicleTargetLock, g_active.cpp G_VehicleTargetLock)

A small box of corner brackets around the crosshair while the vehicle target lock holds an enemy.
=====================
*/
static void CG_DrawVehicleTargetLock(const float cx, const float cy, const float cw, const float ch)
{
#ifdef SP_GAME
	if (g_vehicleTargetLockEnt < 0 || g_vehicleTargetLockEnt >= ENTITYNUM_WORLD || in_camera)
	{
		return;
	}

	const gentity_t* target = &g_entities[g_vehicleTargetLockEnt];

	if (!target->inuse || !target->client || target->health <= 0)
	{
		return;
	}

	const float line_length = Q_max(2.0f, cw * 0.2f);
#else
	if (cg_vehicleTargetLockEnt == ENTITYNUM_NONE || in_camera)
	{
		return;
	}

	const float line_length = cw * 0.2f > 2.0f ? cw * 0.2f : 2.0f;
#endif
	const vec4_t grey = { 0.8f, 0.8f, 0.8f, 0.6f }; // as the saber lock's brackets, a little stronger for the speed

	cgi_R_SetColor(grey);
	CG_DrawPic(cx, cy, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx, cy, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - line_length, cy, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - 1, cy, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx, cy + ch - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx, cy + ch - line_length, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - line_length, cy + ch - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - 1, cy + ch - line_length, 1, line_length, cgs.media.whiteShader);
	cgi_R_SetColor(NULL);
}

/*
=====================
Gun target lock marker (g_gunTargetLock, g_active.cpp G_GunTargetLock)

A small box of corner brackets around the crosshair while the gun target lock holds an enemy (as the vehicle lock's).
=====================
*/
static void CG_DrawGunTargetLock(const float cx, const float cy, const float cw, const float ch)
{
#ifdef SP_GAME
	if (g_gunTargetLockEnt < 0 || g_gunTargetLockEnt >= ENTITYNUM_WORLD || in_camera)
	{
		return;
	}
	const gentity_t* target = &g_entities[g_gunTargetLockEnt];
	if (!target->inuse || !target->client || target->health <= 0)
	{
		return;
	}
	const float line_length = Q_max(2.0f, cw * 0.2f);
#else
	if (cg_gunTargetLockEnt == ENTITYNUM_NONE || in_camera)
	{
		return;
	}

	const float line_length = cw * 0.2f > 2.0f ? cw * 0.2f : 2.0f;
#endif
	const vec4_t grey = { 0.8f, 0.8f, 0.8f, 0.6f };

	cgi_R_SetColor(grey);
	CG_DrawPic(cx, cy, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx, cy, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - line_length, cy, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - 1, cy, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx, cy + ch - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx, cy + ch - line_length, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - line_length, cy + ch - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(cx + cw - 1, cy + ch - line_length, 1, line_length, cgs.media.whiteShader);
	cgi_R_SetColor(NULL);
}

/*
=====================
Saber block target lock marker (g_saberTargetLock, g_active.cpp G_SaberTargetLock)

Faint grey corner brackets around the crosshair while the lock holds an enemy, fading out like the crosshair names.
=====================
*/
static void CG_DrawSaberTargetLock(const float cx, const float cy, const float cw, const float ch)
{
	// faint grey corner brackets around the crosshair (DH: around the crosshair, not the target) while the saber block
	// target lock holds an enemy; called from CG_DrawCrosshair with the crosshair's screen box
#ifdef SP_GAME
	if (g_saberTargetLockEnt < 0 || g_saberTargetLockEnt >= ENTITYNUM_WORLD || in_camera)
	{
		return;
	}

	const gentity_t* target = &g_entities[g_saberTargetLockEnt];

	if (!target->inuse || !target->client || target->health <= 0)
	{
		return;
	}

	// fades out over the last fifth of the crosshair name range, as the names do
	const float alpha = CG_OverheadFade(Distance(cg_entities[g_saberTargetLockEnt].lerpOrigin, cg.refdef.vieworg), 256.0f);
#else
	if (cg_saberTargetLockEnt == ENTITYNUM_NONE || in_camera || !CG_TargetLockValid(cg_saberTargetLockEnt))
	{
		return;
	}

	// fades out over the last fifth of the crosshair name range, as the names do
	const float alpha = CG_OverheadFade(Distance(cg_entities[cg_saberTargetLockEnt].lerpOrigin, cg.refdef.vieworg), 256.0f);
#endif
	if (alpha <= 0.0f)
	{
		return;
	}

	const float pad = 0.0f; // the crosshair box itself: the ring inside it fills ~85%, so the brackets almost touch it (DH: discreet)
	const float x = cx - pad;
	const float y = cy - pad;
	const float w = cw + pad * 2.0f;
	const float h = ch + pad * 2.0f;
#ifdef SP_GAME
	const float line_length = Q_max(2.0f, w * 0.2f);
#else
	const float line_length = w * 0.2f > 2.0f ? w * 0.2f : 2.0f;
#endif
	const vec4_t grey = { 0.7f, 0.7f, 0.7f, alpha * 0.45f }; // faint grey (DH)

	cgi_R_SetColor(grey);
	CG_DrawPic(x, y, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(x, y, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(x + w - line_length, y, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(x + w - 1, y, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(x, y + h - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(x, y + h - line_length, 1, line_length, cgs.media.whiteShader);
	CG_DrawPic(x + w - line_length, y + h - 1, line_length, 1, cgs.media.whiteShader);
	CG_DrawPic(x + w - 1, y + h - line_length, 1, line_length, cgs.media.whiteShader);
	cgi_R_SetColor(NULL);
}

#ifdef SP_GAME
static void CG_DrawVehicleTargets()
{
	const gentity_t* my_ship = cg.snap->ps.m_iVehicleNum ? &g_entities[cg.snap->ps.m_iVehicleNum] : nullptr;
	if (!my_ship || !my_ship->client || !my_ship->m_pVehicle || !my_ship->m_pVehicle->m_pVehicleInfo
		|| my_ship->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER || !player || !player->client)
	{
		return;
	}
	// my primary weapon's shot speed, for the lead (a straight, fast shot only)
	float shot_speed = 0.0f;
	const int weap = my_ship->m_pVehicle->m_pVehicleInfo->weapon[0].ID;
	if (weap > VEH_WEAPON_BASE)
	{
		const vehWeaponInfo_t* veh_weapon = &g_vehWeaponInfo[weap];
		if (veh_weapon->bIsProjectile && !veh_weapon->bHasGravity && !veh_weapon->fHoming && veh_weapon->fSpeed > 0.0f)
		{
			shot_speed = veh_weapon->fSpeed;
		}
	}

	for (int n = 0; n < cg.snap->numEntities; n++)
	{
		const centity_t* cent = &cg_entities[cg.snap->entities[n].number];
		const gentity_t* ship = cent->gent;
		if (!ship || ship == my_ship || !ship->client || ship->client->NPC_class != CLASS_VEHICLE || !ship->m_pVehicle
			|| !ship->m_pVehicle->m_pVehicleInfo || ship->health <= 0)
		{
			continue;
		}
		const gentity_t* pilot = reinterpret_cast<const gentity_t*>(ship->m_pVehicle->m_pPilot);
		if (!pilot || !pilot->client)
		{
			continue; // an empty ship is nobody's
		}
		const qboolean is_enemy = static_cast<qboolean>(pilot->client->playerTeam != player->client->playerTeam);

		vec3_t dif = {};
		VectorSubtract(cent->lerpOrigin, cg.refdef.vieworg, dif);
		const float len = VectorNormalize(dif);
		if (cg.crosshairclientNum != ship->s.number)
		{
			// the one under the crosshair always, the others not too near and only when they can be seen
			if (len < 2000.0f)
			{
				continue;
			}
			trace_t tr;
			CG_Trace(&tr, cg.refdef.vieworg, nullptr, nullptr, cent->lerpOrigin, -1, CONTENTS_OPAQUE);
			if (tr.fraction < 1.0f)
			{
				continue;
			}
		}
		float x = 0.0f, y = 0.0f;
		vec3_t org = {};
		VectorCopy(cent->lerpOrigin, org);
		if (!CG_WorldCoordToScreenCoordFloat(org, &x, &y))
		{
			continue; // off the screen
		}

		const float* color = g_color_table[ColorIndex(is_enemy ? COLOR_RED : COLOR_GREEN)];
		cgi_R_SetColor(color);
		const float radius = ship->m_pVehicle->m_pVehicleInfo->g2radius
			? static_cast<float>(ship->m_pVehicle->m_pVehicleInfo->g2radius)
			: 64.0f;
		const float size = Q_max(1.0f, len <= 1.0f ? radius * 400.0f : radius * (400.0f / len));
		const float line_length = Q_max(0.5f, size * 0.1f);
		const float bx = x - size * 0.5f;
		const float by = y - size * 0.5f;
		// the four corners
		CG_DrawPic(bx, by, line_length, 1, cgs.media.whiteShader);
		CG_DrawPic(bx, by, 1, line_length, cgs.media.whiteShader);
		CG_DrawPic(bx + size - line_length, by, line_length, 1, cgs.media.whiteShader);
		CG_DrawPic(bx + size - 1, by, 1, line_length, cgs.media.whiteShader);
		CG_DrawPic(bx, by + size - 1, line_length, 1, cgs.media.whiteShader);
		CG_DrawPic(bx, by + size - line_length, 1, line_length, cgs.media.whiteShader);
		CG_DrawPic(bx + size - line_length, by + size - 1, line_length, 1, cgs.media.whiteShader);
		CG_DrawPic(bx + size - 1, by + size - line_length, 1, line_length, cgs.media.whiteShader);

		// the lead: where it will be when a shot gets there, with a dotted line to it from the ship
		if (cg_drawVehLeadIndicator.integer && is_enemy && shot_speed > 0.0f
			&& VectorLengthSquared(ship->client->ps.velocity) > 1.0f)
		{
			vec3_t lead_pos = {};
			const float eta = Distance(cent->lerpOrigin, my_ship->currentOrigin) / shot_speed;
			VectorMA(cent->lerpOrigin, eta, ship->client->ps.velocity, lead_pos);
			float lead_x = 0.0f, lead_y = 0.0f;
			const qboolean on_screen = CG_WorldCoordToScreenCoordFloat(lead_pos, &lead_x, &lead_y);
			CG_VehDottedLine(x, y, lead_x, lead_y, 10, g_color_table[ColorIndex(COLOR_RED)]);
			if (on_screen)
			{
				cgi_R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
				CG_DrawPic(lead_x - 8, lead_y - 8, 16, 16, cgi_R_RegisterShader("gfx/menus/radar/lead"));
			}
		}
	}
	cgi_R_SetColor(nullptr);
}

/*
=====================
Dynamic HUD (cg_dynamicHud 1)

The HUD (health / armor / force / ammo / saber style frames and the weapon, force and inventory select bars) fades
out when the player is not in action and comes back fast when he is: an enemy close by and in sight (or after him),
damage or a health / armor / ammo pickup, the saber being ignited or used (swings, blocks, parries, putting it away),
holding block, a gun being fired, charged or aimed, a weapon change, the Force being used, sprint / jetpack / cloak
fuel being used, or a select bar being opened. The crosshair is not part of it; the radar fades with it.
The renderer does the fading (r_hudAlpha scales the alpha of everything drawn in 2D while it is below 1), so the
menu-built parts of the HUD fade with the rest; it is set back to 1 straight after the HUD is drawn.
=====================
*/
constexpr int DYNAMIC_HUD_FADE_IN_MS = 150;
constexpr int DYNAMIC_HUD_FADE_OUT_MS = 1000;
constexpr int DYNAMIC_HUD_ENEMY_CHECK_MS = 250;

constexpr int DYNAMIC_HUD_PICKUP_MIN = 5; // a rise this big at once is a pickup, not regeneration

struct dynamicHud_t
{
#else
/*
=====================
Dynamic HUD (cg_dynamicHud 1) - as SJE SP

The HUD (health / armor / force / ammo / saber style frames and the weapon, force and inventory select bars) fades
out when the player is not in action and comes back fast when he is: an enemy close by and in sight, damage or a
health / armor / ammo pickup, the saber being ignited or used (swings, blocks, parries, putting it away), holding
block, a gun being fired, charged or aimed, a weapon change, the Force being used, sprint / jetpack / cloak fuel being
used, or a select bar being opened. The crosshair is not part of it; the radar fades with it (CG_DrawUpperRight).
The renderer does the fading (r_hudAlpha scales the alpha of everything drawn in 2D while it is below 1), so the
menu-built parts of the HUD fade with the rest; it is set back to 1 straight after the HUD is drawn.
=====================
*/
#define DYNAMIC_HUD_FADE_IN_MS		150
#define DYNAMIC_HUD_FADE_OUT_MS		1000
#define DYNAMIC_HUD_ENEMY_CHECK_MS	250
#define DYNAMIC_HUD_PICKUP_MIN		5 // a rise this big at once is a pickup, not regeneration

typedef struct dynamicHud_s
{
#endif
	qboolean started;
	qboolean valid;
	int lastTime;
	int wakeTime;
	int nextEnemyCheck;
	qboolean enemyNear;
	float alpha;
	int health;
	int armor;
	int weapon;
	int ammo;
	int forcePower;
	int sprintFuel;
	int jetpackFuel;
	int cloakFuel;
#ifdef SP_GAME
	int barrierFuel;
	qboolean saberOn;
};

static dynamicHud_t dynamicHud;

// an enemy close by: after the player, or in sight
static qboolean CG_DynamicHudEnemyNear()
{
#else
	qboolean saberOn;
} dynamicHud_t;

static dynamicHud_t dynamicHud;

// an enemy close by and in sight (players not on my team, enemy NPCs)
static qboolean CG_DynamicHudEnemyNear(void)
{
#endif
	const int player_num = cg.snap->ps.clientNum;
#ifdef SP_GAME
	const gentity_t* player = &g_entities[player_num];
#else
	const int my_team = cg.snap->ps.persistant[PERS_TEAM];
#endif
	const float range = cg_dynamicHudRange.value > 0.0f ? cg_dynamicHudRange.value : 1024.0f;

#ifdef SP_GAME
	if (!player->client)
	{
		return qfalse;
	}

	for (int i = 0; i < ENTITYNUM_WORLD; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (i == player_num || !ent->inuse || !ent->client || ent->health <= 0)
		{
			continue;
		}
		if (ent->enemy != player
			&& (player->client->enemyTeam == TEAM_FREE || ent->client->playerTeam != player->client->enemyTeam))
		{
			continue;
		}

		vec3_t spot = {};
		VectorCopy(ent->currentOrigin, spot);
#else
	for (int i = 0; i < cg.snap->numEntities; i++)
	{
		const entityState_t* ent = &cg.snap->entities[i];
		const int num = ent->number;
		const centity_t* cent = &cg_entities[num];

		if (num == player_num || ent->eFlags & EF_DEAD)
		{
			continue;
		}
		if (ent->eType == ET_PLAYER)
		{
			const clientInfo_t* ci = NULL;

			if (num >= MAX_CLIENTS)
			{
				continue;
			}
			ci = &cgs.clientinfo[num];
			if (!ci->infoValid || ci->team == TEAM_SPECTATOR || cgs.gametype >= GT_TEAM && ci->team == my_team)
			{
				continue;
			}
		}
		else if (ent->eType == ET_NPC)
		{
			if (ent->NPC_class == CLASS_VEHICLE)
			{
				continue;
			}
			if (cgs.gametype == GT_SIEGE)
			{
				if (!ent->teamowner || ent->teamowner == my_team)
				{
					continue;
				}
			}
			else if (ent->teamowner != (CG_MissionSide() == NPCTEAM_ENEMY ? NPCTEAM_PLAYER : NPCTEAM_ENEMY)
				&& ent->teamowner != NPCTEAM_SOLO)
			{
				continue;
			}
		}
		else
		{
			continue;
		}

		{
			vec3_t spot = { 0 };
			trace_t tr = { 0 };

			VectorCopy(cent->lerpOrigin, spot);
#endif
		spot[2] += 16.0f;
		if (Distance(cg.refdef.vieworg, spot) > range)
		{
			continue;
		}
#ifdef SP_GAME
		if (ent->enemy == player)
		{
			return qtrue;
		}

		trace_t tr;
#endif
		CG_Trace(&tr, cg.refdef.vieworg, vec3_origin, vec3_origin, spot, player_num, CONTENTS_SOLID);
#ifdef SP_GAME
		if (tr.fraction >= 1.0f || tr.entityNum == i)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the player is "in action" this frame (also notes the values that wake the HUD when they change)
static qboolean CG_DynamicHudWake()
{
	playerState_t* ps = &cg.predictedPlayerState; // (SaberActive() is not const)
#else
			if (tr.fraction >= 1.0f || tr.entityNum == num)
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// the player is "in action" this frame (also notes the values that wake the HUD when they change)
static qboolean CG_DynamicHudWake(void)
{
	const playerState_t* ps = &cg.predictedPlayerState;
#endif
	const int weapon = ps->weapon;
	const int ammo = weapon > WP_NONE && weapon < WP_NUM_WEAPONS ? ps->ammo[weaponData[weapon].ammoIndex] : 0;
#ifdef SP_GAME
	const qboolean saber_on = weapon == WP_SABER && ps->SaberActive() ? qtrue : qfalse;
#else
	const qboolean saber_on = weapon == WP_SABER && ps->saberHolstered < 2 ? qtrue : qfalse;
#endif
	qboolean wake = qfalse;

	if (dynamicHud.valid)
	{
#ifdef SP_GAME
		if (cg.snap->ps.stats[STAT_HEALTH] < dynamicHud.health // damage
			|| cg.snap->ps.stats[STAT_HEALTH] >= dynamicHud.health + DYNAMIC_HUD_PICKUP_MIN // a health pickup
			|| cg.snap->ps.stats[STAT_ARMOR] < dynamicHud.armor
			|| cg.snap->ps.stats[STAT_ARMOR] >= dynamicHud.armor + DYNAMIC_HUD_PICKUP_MIN
			|| weapon != dynamicHud.weapon // weapon change
			|| weapon == dynamicHud.weapon && ammo < dynamicHud.ammo // firing
			|| weapon == dynamicHud.weapon && ammo >= dynamicHud.ammo + DYNAMIC_HUD_PICKUP_MIN // an ammo pickup
			|| ps->forcePower < dynamicHud.forcePower // a Force power used
			|| ps->sprintFuel < dynamicHud.sprintFuel
			|| ps->jetpackFuel < dynamicHud.jetpackFuel
			|| ps->cloakFuel < dynamicHud.cloakFuel
			|| ps->BarrierFuel < dynamicHud.barrierFuel
			|| saber_on && !dynamicHud.saberOn) // the saber ignited
		{
#else
		if (cg.snap->ps.stats[STAT_HEALTH] < dynamicHud.health // damage
			|| cg.snap->ps.stats[STAT_HEALTH] >= dynamicHud.health + DYNAMIC_HUD_PICKUP_MIN // a health pickup
			|| cg.snap->ps.stats[STAT_ARMOR] < dynamicHud.armor
			|| cg.snap->ps.stats[STAT_ARMOR] >= dynamicHud.armor + DYNAMIC_HUD_PICKUP_MIN
			|| weapon != dynamicHud.weapon // weapon change
			|| weapon == dynamicHud.weapon && ammo < dynamicHud.ammo // firing
			|| weapon == dynamicHud.weapon && ammo >= dynamicHud.ammo + DYNAMIC_HUD_PICKUP_MIN // an ammo pickup
			|| ps->fd.forcePower < dynamicHud.forcePower // a Force power used
			|| ps->sprintFuel < dynamicHud.sprintFuel
			|| ps->jetpackFuel < dynamicHud.jetpackFuel
			|| ps->cloakFuel < dynamicHud.cloakFuel
			|| saber_on && !dynamicHud.saberOn) // the saber ignited
		{
#endif
			wake = qtrue;
		}
	}
	dynamicHud.valid = qtrue;
	dynamicHud.health = cg.snap->ps.stats[STAT_HEALTH];
	dynamicHud.armor = cg.snap->ps.stats[STAT_ARMOR];
	dynamicHud.weapon = weapon;
	dynamicHud.ammo = ammo;
	dynamicHud.forcePower = ps->SHR_forcePower;
	dynamicHud.sprintFuel = ps->sprintFuel;
	dynamicHud.jetpackFuel = ps->jetpackFuel;
	dynamicHud.cloakFuel = ps->cloakFuel;
#ifdef SP_GAME
	dynamicHud.barrierFuel = ps->BarrierFuel;
#endif
	dynamicHud.saberOn = saber_on;

	// the saber in use (swings, blocks, parries, ignition / putting away) or block held
	if (weapon == WP_SABER && ps->saberMove != LS_READY && ps->saberMove != LS_NONE)
	{
		wake = qtrue;
	}
	if (ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		wake = qtrue;
	}
	// a gun fired, charged, aimed or being changed
	if (weapon != WP_SABER && weapon != WP_NONE
		&& (ps->weaponstate == WEAPON_FIRING
			|| ps->weaponstate == WEAPON_CHARGING
			|| ps->weaponstate == WEAPON_CHARGING_ALT
			|| ps->communicatingflags & 1 << CF_AIMINGGUN))
	{
		wake = qtrue;
	}
	if (ps->weaponstate == WEAPON_RAISING || ps->weaponstate == WEAPON_DROPPING)
	{
		wake = qtrue;
	}
	// the Force in use
	if (ps->SHR_forcePowersActive)
	{
		wake = qtrue;
	}
	// a select bar open
#ifdef SP_GAME
	if (cg.weaponSelectTime + WEAPON_SELECT_TIME > cg.time
		|| cg.inventorySelectTime + WEAPON_SELECT_TIME > cg.time
		|| cg.forcepowerSelectTime + WEAPON_SELECT_TIME > cg.time)
	{
#else
	if (cg.weaponSelectTime + WEAPON_SELECT_TIME > cg.time
		|| cg.invenSelectTime + WEAPON_SELECT_TIME > cg.time
		|| cg.forceSelectTime + WEAPON_SELECT_TIME > cg.time)
	{
#endif
		wake = qtrue;
	}
	// an enemy close by (checked a few times a second)
	if (cg.time >= dynamicHud.nextEnemyCheck || cg.time < dynamicHud.nextEnemyCheck - DYNAMIC_HUD_ENEMY_CHECK_MS)
	{
		dynamicHud.enemyNear = CG_DynamicHudEnemyNear();
		dynamicHud.nextEnemyCheck = cg.time + DYNAMIC_HUD_ENEMY_CHECK_MS;
	}
	if (dynamicHud.enemyNear)
	{
		wake = qtrue;
	}
	return wake;
}

// the HUD's alpha this frame: 1 shown, 0 hidden
#ifdef SP_GAME
static float CG_DynamicHudAlpha()
{
#else
static float CG_DynamicHudAlpha(void)
{
	int frame_ms = 0;
	int hold = 0;
#endif
	if (!cg_dynamicHud.integer)
	{
		dynamicHud.valid = qfalse;
		dynamicHud.alpha = 1.0f;
		return 1.0f;
	}
	if (!dynamicHud.started || cg.time < dynamicHud.lastTime || cg.time < dynamicHud.wakeTime)
	{
		// first frame / new map / loaded game: start shown
		memset(&dynamicHud, 0, sizeof dynamicHud);
		dynamicHud.started = qtrue;
		dynamicHud.alpha = 1.0f;
		dynamicHud.wakeTime = cg.time;
		dynamicHud.lastTime = cg.time;
	}
	if (CG_DynamicHudWake())
	{
		dynamicHud.wakeTime = cg.time;
	}
	// (2026-12-12, Jace / DH) in any vehicle (pilot or passenger, an animal too) the HUD stays fully shown; after
	// getting off it fades as before (cg_dynamicHudTime after the ride)
	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		dynamicHud.wakeTime = cg.time;
		dynamicHud.lastTime = cg.time;
		dynamicHud.alpha = 1.0f;
		return 1.0f;
	}

#ifdef SP_GAME
	int frame_ms = cg.time - dynamicHud.lastTime;
#else
	frame_ms = cg.time - dynamicHud.lastTime;
#endif
	if (frame_ms > 100)
	{
		frame_ms = 100;
	}
	dynamicHud.lastTime = cg.time;

#ifdef SP_GAME
	const int hold = cg_dynamicHudTime.integer > 0 ? cg_dynamicHudTime.integer : 0;
#else
	hold = cg_dynamicHudTime.integer > 0 ? cg_dynamicHudTime.integer : 0;
#endif
	if (cg.time - dynamicHud.wakeTime <= hold)
	{
		dynamicHud.alpha += (float)(frame_ms) / DYNAMIC_HUD_FADE_IN_MS;
	}
	else
	{
		dynamicHud.alpha -= (float)(frame_ms) / DYNAMIC_HUD_FADE_OUT_MS;
	}
	if (dynamicHud.alpha > 1.0f)
	{
		dynamicHud.alpha = 1.0f;
	}
	else if (dynamicHud.alpha < 0.0f)
	{
		dynamicHud.alpha = 0.0f;
	}
	return dynamicHud.alpha;
}

// the renderer fades the 2D drawing between these two (r_hudAlpha); the colour is set again so the fade applies to
// the next picture too
static void CG_DynamicHudBegin(const float alpha)
{
	if (alpha > 0.0f && alpha < 1.0f)
	{
		cgi_Cvar_Set("r_hudAlpha", va("%.3f", alpha));
		cgi_R_SetColor(NULL);
	}
}

static void CG_DynamicHudEnd(const float alpha)
{
	if (alpha > 0.0f && alpha < 1.0f)
	{
		cgi_Cvar_Set("r_hudAlpha", "1");
		cgi_R_SetColor(NULL);
	}
}

#ifdef SP_GAME
// the HUD's fade this frame (set in CG_Draw2D), for the radar, which is drawn later but fades with the HUD
static float cg_dynamicHudFrameAlpha = 1.0f;

// Saber lock meter (cg_saberLockMeter 1, 2026-11-09): a bar at the bottom middle of the screen while the player is in a
// saber lock. Blue = the player's side, red = the enemy's; the marker is the lock position (WP_SaberLockMeterProgress,
// the lock anim frame PM_SaberLocked pushes). The thin bar under it is the lock time left.
extern float WP_SaberLockMeterProgress(gentity_t* ent, float* time_frac); // game/wp_saber.cpp

static void CG_DrawSaberLockMeter()
{
#else
// Saber lock meter (cg_saberLockMeter 1, 2026-11-09, as SP): a bar near the bottom middle of the screen while the
// player is in a saber lock. Blue = the player's side, red = the enemy's; the marker is the lock position (the lock
// anim frame PM_SaberLocked pushes, ps.saberLockFrame, networked). The thin bar under it is the lock time left.
extern qboolean BG_CheckIncrementLockAnim(int anim, int win_or_lose); // bg_saber.c

#define CG_SABERLOCK_TIME 10000 // WP_SabersCheckLock2 (w_saber.c): saberLockTime = level.time + 10000

static float CG_SaberLockMeterProgress(float* time_frac)
{
	const playerState_t* ps = &cg.predictedPlayerState;
	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];

	*time_frac = 0.0f;
	if (ps->saberLockEnemy == ENTITYNUM_NONE || ps->saberLockTime <= cg.time || !ps->saberLockFrame)
	{
		return -1.0f;
	}
	if (!PM_InSaberLock(ps->torsoAnim) || cent->localAnimIndex < 0 || cent->localAnimIndex >= MAX_ANIM_FILES
		|| !bgAllAnims[cent->localAnimIndex].anims)
	{
		return -1.0f;
	}
	const animation_t* anim = &bgAllAnims[cent->localAnimIndex].anims[ps->torsoAnim];
	if (anim->numFrames <= 1)
	{
		return -1.0f;
	}
	float progress = (ps->saberLockFrame - anim->firstFrame) / (float)anim->numFrames;
	if (progress < 0.0f)
	{
		progress = 0.0f;
	}
	else if (progress > 1.0f)
	{
		progress = 1.0f;
	}
	qboolean increment_to_win = qfalse;
	if (ps->torsoAnim == BOTH_CCWCIRCLELOCK || ps->torsoAnim == BOTH_BF2LOCK)
	{
		increment_to_win = qfalse; // old locks: these two win by dropping the frame
	}
	else if (ps->torsoAnim == BOTH_CWCIRCLELOCK || ps->torsoAnim == BOTH_BF1LOCK)
	{
		increment_to_win = qtrue;
	}
	else
	{
		increment_to_win = BG_CheckIncrementLockAnim(ps->torsoAnim, SABER_LOCK_WIN);
	}
	if (!increment_to_win)
	{
		progress = 1.0f - progress;
	}

	float left = (ps->saberLockTime - cg.time) / (float)CG_SABERLOCK_TIME;
	if (left < 0.0f)
	{
		left = 0.0f;
	}
	else if (left > 1.0f)
	{
		left = 1.0f;
	}
	*time_frac = left;
	return progress;
}

static void CG_DrawSaberLockMeter(void)
{
#endif
	static float shown = 0.5f;
	static int last_time = 0;

#ifdef SP_GAME
	if (!cg_saberLockMeter.integer || cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		shown = 0.5f;
		return;
	}
	if (!(cg.predictedPlayerState.communicatingflags & 1 << CF_SABERLOCKING))
	{
		shown = 0.5f;
		return;
	}
	gentity_t* player = cg_entities[cg.snap->ps.clientNum].gent;
	float time_frac = 0.0f;
	const float progress = WP_SaberLockMeterProgress(player, &time_frac);
#else
	float time_frac = 0.0f;

	if (!cg_saberLockMeter.integer || cg.snap->ps.stats[STAT_HEALTH] <= 0
		|| !(cg.predictedPlayerState.communicatingflags & 1 << CF_SABERLOCKING))
	{
		shown = 0.5f;
		return;
	}
	const float progress = CG_SaberLockMeterProgress(&time_frac);
#endif
	if (progress < 0.0f)
	{
		shown = 0.5f;
		return;
	}

	// glide to the new position instead of jumping a whole push at once
	int msec = cg.time - last_time;
	last_time = cg.time;
	if (msec < 0 || msec > 200)
	{
		msec = 200;
	}
	const float blend = msec / 80.0f > 1.0f ? 1.0f : msec / 80.0f;
	shown += (progress - shown) * blend;

#ifdef SP_GAME
	const float ratio = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;
	const float w = 200.0f * ratio;
#else
	const float w = 200.0f;
#endif
	const float h = 8.0f;
	const float x = (SCREEN_WIDTH - w) * 0.5f;
	const float y = 452.0f; // bottom of the screen, between the HUD corners (DH 2026-11-09; was 372, under the middle)
	const float split = w * shown;

	vec4_t back = { 0.0f, 0.0f, 0.0f, 0.6f };
	vec4_t mine = { 0.25f, 0.55f, 1.0f, 0.9f };
	vec4_t theirs = { 1.0f, 0.22f, 0.15f, 0.9f };
	vec4_t frame = { 0.85f, 0.75f, 0.4f, 1.0f };
	vec4_t marker = { 1.0f, 1.0f, 1.0f, 1.0f };
	vec4_t timer = { 0.85f, 0.75f, 0.4f, 0.8f };

	if (shown > 0.85f || shown < 0.15f)
	{
		// close to the end: the marker pulses
#ifdef SP_GAME
		marker[3] = 0.6f + 0.4f * sinf(cg.time * 0.02f);
#else
		marker[3] = 0.6f + 0.4f * (float)sin(cg.time * 0.02f);
#endif
	}

	CG_FillRect(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, back);
	CG_FillRect(x, y, split, h, mine);
	CG_FillRect(x + split, y, w - split, h, theirs);
	CG_FillRect(x + w * 0.5f - 0.5f, y, 1.0f, h, back); // the middle
	CG_FillRect(x + split - 1.0f, y - 2.0f, 2.0f, h + 4.0f, marker);
	CG_DrawRect(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, 1.0f, frame);
	CG_FillRect(x, y + h + 3.0f, w * time_frac, 2.0f, timer);
}

#ifdef SP_GAME
static void CG_Draw2D()
{
	char text[1024] = { 0 };
	int w = 0, y_pos = 0;
	const float scale = cg_textprintscale.value;
#else
/*
===================
Voice chat (DH 2026-12-07)

The engine (client/cl_voip.cpp) keeps cl_voipSpeakers: 16 hex digits, one bit for each client we hear right now and
our own bit while our voice goes out. Their names go down the left of the screen with the voice icon, and the same
icon floats over their heads (CG_PlayerSprites). cl_voipShowSpeakers 0 hides both.
===================
*/
static int cg_voipMaskFrame = -1;
static unsigned int cg_voipMask; // clients 0..31 (MAX_CLIENTS)

static void CG_VoipRefreshMask(void)
{
	if (cg_voipMaskFrame == cg.clientFrame)
	{
		return;
	}
	cg_voipMaskFrame = cg.clientFrame;
	cg_voipMask = 0;

	const size_t len = strlen(cl_voipSpeakers.string);
	const char* p = len > 8 ? cl_voipSpeakers.string + len - 8 : cl_voipSpeakers.string; // the low 32 bits
	for (; *p; p++)
	{
		int digit;
		if (*p >= '0' && *p <= '9')
			digit = *p - '0';
		else if (*p >= 'a' && *p <= 'f')
			digit = *p - 'a' + 10;
		else if (*p >= 'A' && *p <= 'F')
			digit = *p - 'A' + 10;
		else
		{
			cg_voipMask = 0;
			return;
		}
		cg_voipMask = cg_voipMask << 4 | (unsigned int)digit;
	}
}

/*
(DH 2026-12-10) Bot teammates talk like voice chat players (cg_voipBotTeammates 1, the sound menus).
When we are the only human playing (bots don't count, nor spectators) and it is a team game (or Missions, where every
player is on one side), a voice line of a bot on our team (anger, victory, gloat, taunt, ... : cg_event.c) is played on
CHAN_VOICE_GLOBAL, at full volume wherever he is on the map, and his name and the talk icon show on the voice chat list
on the left (and over his head) while he speaks, as a real player's would.
*/
#define BOT_VOICE_SHOW_TIME	2500 // ms his name stays on the list after a line (the sound system can't tell us its length)

static int cg_botVoiceUntil[MAX_CLIENTS];

qboolean CG_BotVoiceTeammate(const int clientNum)
{
	if (!cg_voipBotTeammates.integer || !cg.snap || clientNum < 0 || clientNum >= MAX_CLIENTS
		|| clientNum == cg.snap->ps.clientNum)
	{
		return qfalse;
	}
	if (cgs.gametype < GT_TEAM && cgs.gametype != GT_SINGLE_PLAYER)
	{
		return qfalse;
	}

	const clientInfo_t* ci = &cgs.clientinfo[clientNum];
	if (!ci->infoValid || ci->botSkill == -1 || ci->team == TEAM_SPECTATOR)
	{
		return qfalse; // not a bot (botSkill -1 is a real human player)
	}

	const int my_num = cg.snap->ps.clientNum;
	if (my_num < 0 || my_num >= MAX_CLIENTS)
	{
		return qfalse; // (C6385: the index is checked before cgs.clientinfo is read)
	}
	const team_t my_team = cgs.clientinfo[my_num].team;
	if (my_team == TEAM_SPECTATOR || cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		return qfalse;
	}
	if (cgs.gametype >= GT_TEAM && ci->team != my_team)
	{
		return qfalse;
	}

	int humans = 0;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const clientInfo_t* other = &cgs.clientinfo[i];
		if (other->infoValid && other->botSkill == -1 && other->team != TEAM_SPECTATOR && ++humans > 1)
		{
			return qfalse; // another real player: bots sound as normal
		}
	}
	return qtrue;
}

void CG_BotVoiceSpoke(const int clientNum)
{
	if (clientNum >= 0 && clientNum < MAX_CLIENTS)
	{
		cg_botVoiceUntil[clientNum] = cg.time + BOT_VOICE_SHOW_TIME;
	}
}

static unsigned int CG_BotVoiceMask(void)
{
	unsigned int mask = 0;

	if (!cg_voipBotTeammates.integer)
	{
		return 0;
	}
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (cg_botVoiceUntil[i] > cg.time)
		{
			if (cg_botVoiceUntil[i] - cg.time > BOT_VOICE_SHOW_TIME)
			{
				cg_botVoiceUntil[i] = 0; // cg.time went back (a new map, a restart)
				continue;
			}
			if (cgs.clientinfo[i].infoValid && cgs.clientinfo[i].botSkill != -1)
			{
				mask |= 1u << i;
			}
		}
	}
	return mask;
}

qboolean CG_VoipSpeaking(const int clientNum)
{
	if (clientNum < 0 || clientNum >= MAX_CLIENTS || !cl_voipShowSpeakers.integer)
	{
		return qfalse;
	}
	CG_VoipRefreshMask();
	return (cg_voipMask | CG_BotVoiceMask()) & 1u << clientNum ? qtrue : qfalse;
}

#define VOIP_LIST_X		6.0f
#define VOIP_LIST_Y		150.0f
#define VOIP_ROW_H		15.0f
#define VOIP_LIST_MAX	10
#define VOIP_TEXT_SCALE	0.6f

static void CG_DrawVoipSpeakers(void)
{
	static const vec4_t back = { 0.0f, 0.0f, 0.0f, 0.45f };
	vec4_t white = { 1.0f, 1.0f, 1.0f, 1.0f };
	int shown = 0, more = 0;
	float y = VOIP_LIST_Y;

	if (!cl_voipShowSpeakers.integer)
	{
		return;
	}
	CG_VoipRefreshMask();
	const unsigned int mask = cg_voipMask | CG_BotVoiceMask(); // + bot teammates talking (cg_voipBotTeammates)
	if (!mask)
	{
		return;
	}

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const clientInfo_t* ci = &cgs.clientinfo[i];
		if (!(mask & 1u << i) || !ci->infoValid)
		{
			continue;
		}
		if (shown >= VOIP_LIST_MAX)
		{
			more++;
			continue;
		}

		// a strip in the speaker's team colour on the left of his row
		vec4_t team = { 0.85f, 0.85f, 0.85f, 0.9f };
		if (ci->team == TEAM_RED)
		{
			team[0] = 1.0f; team[1] = 0.3f; team[2] = 0.25f;
		}
		else if (ci->team == TEAM_BLUE)
		{
			team[0] = 0.35f; team[1] = 0.55f; team[2] = 1.0f;
		}

		const float textW = (float)CG_Text_Width(ci->name, VOIP_TEXT_SCALE, FONT_SMALL);
		CG_FillRect(VOIP_LIST_X - 2.0f, y - 1.0f, 18.0f + textW + 6.0f, VOIP_ROW_H - 1.0f, back);
		CG_FillRect(VOIP_LIST_X - 2.0f, y - 1.0f, 2.0f, VOIP_ROW_H - 1.0f, team);
		trap->R_SetColor(NULL);
		CG_DrawPic(VOIP_LIST_X + 2.0f, y, 12.0f, 12.0f, cgs.media.vchatShader);
		CG_Text_Paint(VOIP_LIST_X + 18.0f, y + 1.0f, VOIP_TEXT_SCALE, white, ci->name, 0, 0, ITEM_TEXTSTYLE_SHADOWED, FONT_SMALL);
		y += VOIP_ROW_H;
		shown++;
	}
	if (more)
	{
		CG_Text_Paint(VOIP_LIST_X + 18.0f, y + 1.0f, VOIP_TEXT_SCALE, white, va("+%i", more), 0, 0, ITEM_TEXTSTYLE_SHADOWED, FONT_SMALL);
	}
}

/*
=================
CG_DrawSceneSkip

Missions (dennis 2026-12-24): a cutscene, an intro or a scripted event is being skipped (game g_ICARUScb.c
G_CameraSkipFFStart, "sceneskip"). The screen is black until it is over, and in a game that is not SOLO everyone reads why:
the scene may have been set off by a player somewhere else, and it may move them all. The words stay for a moment after a
very short one. By the real clock: the game's runs on fast meanwhile.
=================
*/
#define SCENE_SKIP_TELL	2000 // the words stay so long at least
#define SCENE_SKIP_LOST	90000 // no skip lasts so long (the game's limit is 60 s): its end was missed

extern void CGCam_SetFade(vec4_t dest); // cg_camera.c

static int cg_sceneSkip; // 0 = none, 1 = black with the words, 2 = black
static int cg_sceneSkipStart; // since this real time
static int cg_sceneSkipTold; // the words since this real time, 0 = none

void CG_SceneSkip_f(void)
{
	const int mode = atoi(CG_Argv(1));

	if (mode && !cg_sceneSkip)
	{
		cg_sceneSkipStart = trap->Milliseconds();
		cg_sceneSkipTold = 0;
	}
	if (mode == 1 && !cg_sceneSkipTold)
	{
		cg_sceneSkipTold = trap->Milliseconds();
	}
	cg_sceneSkip = mode;
}

void CG_SceneSkipStop(void)
{
	if (cg_sceneSkip)
	{
		vec4_t clear = { 0.0f, 0.0f, 0.0f, 0.0f };
		CGCam_SetFade(clear);
	}
	cg_sceneSkip = 0;
	cg_sceneSkipTold = 0;
}

// qtrue: the screen is black, nothing else is drawn on it
static qboolean CG_DrawSceneSkip(void)
{
	const int now = trap->Milliseconds();

	if (cg_sceneSkip && now - cg_sceneSkipStart > SCENE_SKIP_LOST)
	{
		CG_SceneSkipStop();
	}
	if (cg_sceneSkip)
	{
		vec4_t black = { 0.0f, 0.0f, 0.0f, 1.0f };
		CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, black);
		trap->R_SetColor(NULL);
	}
	if (cg_sceneSkipTold)
	{
		if (cg_sceneSkip || now - cg_sceneSkipTold < SCENE_SKIP_TELL)
		{
			const char* text = "Skipping cut scene";
			const float scale = Q_max(cg_textprintscale.value, 0.0f);
			const int w = CG_Text_Width(text, scale, FONT_MEDIUM);

			CG_Text_Paint((SCREEN_WIDTH - w) / 2, SCREEN_HEIGHT / 2, scale, colorTable[CT_CYAN], text, 0, 0,
				ITEM_TEXTSTYLE_SHADOWEDMORE, FONT_MEDIUM);
		}
		else
		{
			cg_sceneSkipTold = 0;
		}
	}
	return cg_sceneSkip ? qtrue : qfalse;
}

extern qboolean CG_InServerCamera(void);
extern void CG_DrawServerCameraBars(void);
static void CG_Draw2D(void)
{
	const float in_time = cg.invenSelectTime + WEAPON_SELECT_TIME;
	const float scale = cg.weaponSelectTime + WEAPON_SELECT_TIME;
#endif
	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];

#ifdef SP_GAME
	// if we are taking a levelshot for the menu, don't draw anything
	if (cg.levelShot)
	{
		return;
	}

	if (cg_draw2D.integer == 0)
	{
#else
	const playerState_t* ps = &cg.predictedPlayerState;

	// if we are taking a levelshot for the menu, don't draw anything
	if (cg.levelShot)
	{
		return;
	}

	if (cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_SPECTATOR)
	{
		cgRageTime = 0;
		cgRageFadeTime = 0;
		cgRageFadeVal = 0;

		cgRageRecTime = 0;
		cgRageRecFadeTime = 0;
		cgRageRecFadeVal = 0;

		cgAbsorbTime = 0;
		cgAbsorbFadeTime = 0;
		cgAbsorbFadeVal = 0;

		cgProtectTime = 0;
		cgProtectFadeTime = 0;
		cgProtectFadeVal = 0;

		cgYsalTime = 0;
		cgYsalFadeTime = 0;
		cgYsalFadeVal = 0;
	}

	if (!cg_draw2D.integer)
	{
		gCGHasFallVector = qfalse;
		VectorClear(gCGFallVector);
#endif
		return;
	}

	if (cg.snap->ps.pm_type == PM_INTERMISSION)
	{
		CG_DrawIntermission();
#ifdef SP_GAME
		return;
	}

	CG_Draw2DScreenTints();

	//end credits
	if (cg_endcredits.integer)
	{
		if (!CG_Credits_Draw())
		{
			CG_DrawCredits(); // will probably get rid of this soon
		}
	}

	CGCam_DrawWideScreen();

	CG_DrawBatteryCharge();

	if (cg.snap->ps.forcePowersActive || cg.snap->ps.forceRageRecoveryTime > cg.time)
	{
		CG_DrawActivePowers();
	}

	// Draw this before the text so that any text won't get clipped off
	if (!in_camera)
	{
		CG_DrawZoomMask();
	}

	CG_DrawScrollText();
	CG_DrawCaptionText();

	if (in_camera)
	{
		//still draw the saber clash flare, but nothing else
		CG_SaberBlockFlare();
		if (cg_pazaakPrintTime && cg.centerPrintTime == cg_pazaakPrintTime)
		{
			CG_DrawCenterString(); // "Pazaak is unavailable at this time"
		}
		return;
	}

	if (CG_RenderingFromMiscCamera())
	{
		// purposely doing an early out when in a misc_camera, change it if needed.

		// allowing center print when in camera mode, probably just an alpha thing - dmv
		CG_DrawCenterString();
#else
		CG_ChatBox_DrawStrings();
		return;
	}

	// Missions: the closing credits of a campaign (cg_credits.c), as SP over the last shot of its last cutscene and
	// with nothing of the HUD; when they are over the client leaves for the main menu
	if (CG_Credits_Active())
	{
		if (CG_InServerCamera())
		{
			CGCam_DoFade();
			CG_DrawServerCameraBars();
		}
		CG_Credits_Frame();
		return;
	}

	// a scene is being skipped: black, with the reason in a game that is not SOLO (2026-12-24)
	if (CG_DrawSceneSkip())
	{
		CG_DrawVoipSpeakers();
		CG_ChatBox_DrawStrings();
		return;
	}

	// a cutscene (the server-side camera, 2026-11-16, DH): no HUD, crosshair, radar or selection; only the letterbox
	// bars, center prints and chat
	if (CG_InServerCamera())
	{
		CGCam_DoFade(); // (the cutscene's fades, SJE)
		CG_DrawServerCameraBars();
		CG_DrawSubtitle(qtrue);
		CG_DrawCenterString();
		CG_ChatBox_DrawStrings();
		return;
	}

	// through another entity's eyes (ps.viewEntity, a droid the player steers): as SP its overlay, and no HUD of his own
	if (CG_ViewEntityNum())
	{
		if (cg_entities[cg.snap->ps.viewEntity].currentState.eType == ET_NPC)
		{
			static qhandle_t droidViewShader = 0;

			if (!droidViewShader)
			{
				droidViewShader = trap->R_RegisterShaderNoMip("gfx/2d/droid_view");
			}
			CG_DrawPic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, droidViewShader);
		}
		else if (cg_entities[cg.snap->ps.viewEntity].currentState.weapon == WP_TURRET)
		{
			// a panel's gun (misc_panel_turret, 2026-12-12), as SP: the computer frames at both sides and its crosshair at
			// twice the size; and its health (SP: a hud of its own) under that, for one that can be destroyed
			const centity_t* gun = &cg_entities[cg.snap->ps.viewEntity];
			const float w = cg_crosshairSize.value;
			static qhandle_t overlayShader = 0, crosshairShader = 0;

			if (!overlayShader)
			{
				overlayShader = trap->R_RegisterShaderNoMip("gfx/hud/generic_target");
				crosshairShader = trap->R_RegisterShaderNoMip("gfx/2d/panel_crosshair");
			}
			CG_DrawPic(30, 90, 128, 300, overlayShader);
			trap->R_DrawStretchPic(SCREEN_WIDTH - 30 - 128, 90, 128, 300, 1, 0, 0, 1, overlayShader); // (mirrored)
			CG_DrawPic(SCREEN_WIDTH / 2 - w, SCREEN_HEIGHT / 2 - w, w * 2, w * 2, crosshairShader);
			if (gun->currentState.maxhealth)
			{
				CG_DrawHealthBar(gun, SCREEN_WIDTH / 2 - w, SCREEN_HEIGHT / 2 - w, w * 2, w * 2);
			}
		}
		else
		{
			// a security camera (misc_camera), as SP: its frame, or the broken picture of a destroyed one (the game
			// draws that one no more, g_misc.c camera_die)
			static qhandle_t workingCameraShader = 0, brokenCameraShader = 0;

			if (!workingCameraShader)
			{
				workingCameraShader = trap->R_RegisterShaderNoMip("gfx/2d/workingCamera");
				brokenCameraShader = trap->R_RegisterShaderNoMip("gfx/2d/brokenCamera");
			}
			CG_DrawPic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
				cg_entities[cg.snap->ps.viewEntity].currentState.eFlags & EF_NODRAW
				? brokenCameraShader : workingCameraShader);
		}
		// voice chat: who talks, here too (DH 2026-12-13: at a panel's gun nothing showed that the voice chat was on)
		CG_DrawVoipSpeakers();
		CG_DrawSubtitle(qfalse);
		CG_DrawCenterString();
		CG_ChatBox_DrawStrings();
#endif
		return;
	}

	if (cg.snap->ps.powerups[PW_CLOAKED])
	{
		//draw it as long as it isn't full
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/cloaksense"));
	}
#ifdef SP_GAME
	else if (cg.predictedPlayerState.PlayerEffectFlags & 1 << PEF_BURNING)
	{
#else
	else if (cent->currentState.PlayerEffectFlags & 1 << PEF_BURNING)
	{
#endif
		if (cg.snap->ps.stats[STAT_HEALTH] <= 15)
		{
			//draw it as long as it isn't full
			CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/firesense"));
		}
	}
#ifdef SP_GAME
	else if (cg.predictedPlayerState.PlayerEffectFlags & 1 << PEF_FREEZING)
	{
#else
	else if (cent->currentState.PlayerEffectFlags & 1 << PEF_FREEZING)
	{
#endif
		//draw it as long as it isn't full
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/stasissense"));
	}
	else if ((cg.snap->ps.stats[STAT_HEALTH] <= 25 && cg.snap->ps.stats[STAT_MAX_HEALTH] >= 100) ||
		(cg.snap->ps.stats[STAT_HEALTH] <= (cg.snap->ps.stats[STAT_MAX_HEALTH] / 3) && cg.snap->ps.stats[STAT_MAX_HEALTH] < 100))
	{
		//tint screen red
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/dmgsense"));
	}
#ifdef SP_GAME
	if (cg.snap->ps.forcePowersActive & 1 << FP_DARK_STASIS)
	{
		//Dark Stasis: the screen tinted red, pulsing, with the damage-sense ring round it
		const float pulse = 0.5f + 0.5f * sin(cg.time * 0.006f);
		const vec4_t dark_stasis_tint = { 0.55f, 0.0f, 0.0f, 0.16f + 0.12f * pulse };
		const vec4_t dark_stasis_ring = { 1.0f, 0.75f + 0.25f * pulse, 0.75f + 0.25f * pulse, 1.0f };

		CG_FillRect(0, 0, 640, 480, dark_stasis_tint);
		cgi_R_SetColor(dark_stasis_ring);
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/dmgsense"));
		cgi_R_SetColor(nullptr);
	}
#endif
	if (cg.snap->ps.SHR_forcePowersActive & 1 << FP_SEE)
	{
		//force sight is on
		//indicate this with sight cone thingy
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/jsense"));
	}
#ifdef SP_GAME
	if (cg.snap->ps.forcePowersActive & 1 << FP_PROJECTION)
	{
		// Force Projection: the caster looks through his copy's "remote" view (as MD 9)
		CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/droid_view"));
	}
#endif

	//if (cg.predictedPlayerState.hackingTime)
	//if (cg.predictedPlayerState.communicatingflags & (1 << HACKER))
	//if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCK_ADVANCE))
	//if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	//if (cg.predictedPlayerState.communicatingflags & (1 << PROJECTING))
	//if (cg.predictedPlayerState.pm_flags & PMF_DASH_HELD)
	//if (cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_PROJBLOCKING))
	//if (cg.predictedPlayerState.userInt3 & (1 << FLAG_ATTACKFAKE))
	//if (cent->currentState.eFlags & EF2_DUAL_WEAPONS)
	//if (cent->currentState.eFlags & EF2_DUAL_PISTOLS)
	//if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_ACCURATEMISSILEBLOCKING)
	//if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_NPCBLOCKSTANCE)
	//if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_MISSILESTASIS)
	//if (cg_entities[cg.snap->ps.clientNum].currentState.userInt3 & 1 << FLAG_PERFECTBLOCK)
	//if (cg.snap->ps.userInt3 & (1 << FLAG_PERFECTBLOCK))
	//if (cg.predictedPlayerState.communicatingflags & (1 << CF_AIMINGGUN))
	//{//test for all sorts of shit... does it work? show me.
		//CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/jsense"));
		//CG_DrawPic(0, 0, 640, 480, cgi_R_RegisterShader("gfx/2d/droid_view"));
	//}

	// the overhead bars, stacked (CG_DrawOverheadBars): health with cg_debugHealthBars, block points with
	// cg_drawblockpointbar and the stamina with them (cg_drawStaminaBar); all of them while force sight is on
	{	// stacked: health, block points and the stamina with them (cg_drawStaminaBar)
		const qboolean sight = cg.snap->ps.SHR_forcePowersActive & 1 << FP_SEE ? qtrue : qfalse;
		const qboolean drawBlock = cg_drawblockpointbar.integer || sight ? qtrue : qfalse;
		CG_DrawOverheadBars(cg_debugHealthBars.integer || sight ? qtrue : qfalse, drawBlock,
			drawBlock && cg_drawStaminaBar.integer ? qtrue : qfalse);
	}

	// the saber lock meter (cg_saberLockMeter, 2026-11-09)
	CG_DrawSaberLockMeter();

#ifdef SP_GAME
	// don't draw any status if dead
	if (cg.snap->ps.stats[STAT_HEALTH] > 0)
	{
#else
	//if (cg.predictedPlayerState.communicatingflags & (1 << HACKER))
	//if (cg.snap->ps.userInt3 & (1 << FLAG_PERFECTBLOCK))
	//if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCK_ADVANCE))
	//if (cg.predictedPlayerState.communicatingflags & (1 << CF_AIMINGGUN))
	//{//test for all sorts of shit... does it work? show me.
		//CG_DrawPic(0, 0, 640, 480, trap->R_RegisterShader("gfx/2d/jsense"));
		//CG_DrawPic(0, 0, 640, 480, trap->R_RegisterShader("gfx/2d/droid_view"));
	//}

	CG_Draw2DScreenTints();

	if (cg.snap->ps.rocketLockIndex != ENTITYNUM_NONE && cg.time - cg.snap->ps.rocketLockTime > 0)
	{
		CG_DrawRocketLocking(cg.snap->ps.rocketLockIndex);
	}

	if (cg.snap->ps.holocronBits)
	{
		CG_DrawHolocronIcons();
	}
	if (cg.snap->ps.fd.forcePowersActive || cg.snap->ps.fd.forceRageRecoveryTime > cg.time)
	{
		CG_DrawActivePowers();
	}

	if (cg.snap->ps.jetpackFuel < 100)
	{
		//draw it as long as it isn't full
		CG_DrawJetpackFuel();
	}

	if (cg.snap->ps.sprintFuel < 100)
	{
		//draw it as long as it isn't full
		CG_DrawSprintFuel();
	}
	if (cg_drawAirBar.integer && cg.snap->ps.stats[STAT_AIR] > 0 && cg.snap->ps.stats[STAT_HEALTH] > 0
		&& cg.predictedPlayerState.pm_type != PM_SPECTATOR)
	{
		CG_DrawAirBar((cg.snap->ps.stats[STAT_AIR] - 1) / 120.0f);
	}

	if (cg.snap->ps.cloakFuel < 100)
	{
		//draw it as long as it isn't full
		CG_DrawCloakFuel();
	}
	if (cg.predictedPlayerState.emplacedIndex > 0)
	{
		const centity_t* eweb = &cg_entities[cg.predictedPlayerState.emplacedIndex];

		if (eweb->currentState.weapon == WP_NONE)
		{
			//using an e-web, draw its health
			CG_DrawEWebHealth();
		}
	}

	// Draw this before the text so that any text won't get clipped off
	CG_DrawZoomMask();
	CG_DrawLAGoggles();

	// as SP: the clash flare is drawn for everyone, also when dead or with the scoreboard up.
	// (BlockFlare is no longer stacked on top of it for spectators; SP only uses it in camera mode.)
	CG_SaberClashFlare();

	if (cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		CG_DrawCrosshair(NULL, 0);
		CG_DrawCrosshairNames();
	}
	else
	{
		// don't draw any status if dead or the scoreboard is being explicitly shown
		if (!cg.showScores && cg.snap->ps.stats[STAT_HEALTH] > 0)
		{
			float best_time = 0.0f;
			int draw_select = 0;
#endif
		// the HUD: faded out when the player is not in action (cg_dynamicHud)
		const float hud_alpha = CG_DynamicHudAlpha();
		cg_dynamicHudFrameAlpha = hud_alpha;

#ifdef SP_GAME
		if (hud_alpha > 0.0f)
		{
			CG_DynamicHudBegin(hud_alpha);

			if (!(cent->gent &&
				cent->gent->s.eFlags & (EF_LOCKED_TO_WEAPON | EF_IN_ATST)) &&
				!G_IsRidingVehicle(cent->gent))
			{
#else
			CG_DrawAmmoWarning();

			CG_DrawCrosshairNames();

			CG_DrawCrosshairItem();

			CG_DrawGonkHint();

			CG_DrawWeaponUseHint();

			CG_DrawTalkHint();

			CG_DynamicHudBegin(hud_alpha);

			if (cg_drawStatus.integer && hud_alpha > 0.0f)
			{
#endif
				// HUD scale: the select bar stretches between the two (smaller) HUD bezels, its icons shrink
				// towards the bottom centre
				CG_HudScaleBegin(HUDX_STRETCH);
				CG_DrawIconBackground();
#ifdef SP_GAME
				CG_HudScaleBegin(HUDX_CENTER);
				cg_draw_inventory_select();
				CG_DrawForceSelect();
				CG_HudScaleEnd();
			}
#else
				CG_HudScaleEnd();
			}

			if (in_time > scale)
			{
				draw_select = 1;
				best_time = cg.invenSelectTime;
			}
			else //only draw the most recent since they're drawn in the same place
			{
				draw_select = 2;
				best_time = cg.weaponSelectTime;
			}

			if (cg.forceSelectTime > best_time)
			{
				draw_select = 3;
			}

			if (!ps->m_iVehicleNum && hud_alpha > 0.0f)
			{
#endif

				CG_HudScaleBegin(HUDX_CENTER); // HUD scale: the select icons shrink towards the bottom centre
#ifdef SP_GAME
			CG_DrawWeaponSelect();
			CG_HudScaleEnd();

			if (cg.zoomMode == 0)
			{
#else
				switch (draw_select)
				{
				case 1:
					cg_draw_inventory_select();
					break;
				case 2:
					CG_DrawWeaponSelect();
					break;
				case 3:
					CG_DrawForceSelect();
					break;
				default:
					break;
				}
				CG_HudScaleEnd();
			}

			CG_DynamicHudEnd(hud_alpha);

			if (cg_drawStatus.integer)
			{
				CG_DrawFlagStatus();
			}

			if (cg_drawStatus.integer && hud_alpha > 0.0f)
			{
				CG_DynamicHudBegin(hud_alpha);
#endif
				CG_HudScaleBegin(HUDX_AUTO); // the side HUDs: each towards its own corner
				CG_DrawStats();
				CG_HudScaleEnd();
#ifdef SP_GAME
			}

			CG_DynamicHudEnd(hud_alpha);
		}
		// breath bar: the game's air timer (P_WorldEffects) while it is being used up - outside the dynamic HUD,
		// so it shows even when the HUD has faded out
		if (cg_drawAirBar.integer && g_entities[cg.snap->ps.clientNum].client)
		{
			const int airLeft = g_entities[cg.snap->ps.clientNum].client->airOutTime - level.time;
			if (airLeft < 11900)
			{
				CG_DrawAirBar(airLeft / 12000.0f);
			}
		}
		CG_DrawAmmoWarning();

		CG_DrawCrosshairNames();

		CG_DrawCrosshairItem();

		CG_DrawVehicleTargets();

		CG_RunRocketLocking();

		CG_DrawDownedNPCs(); // (2026-12-17: the symbol over every mission NPC that is down)

		CG_DrawPickupItem();

		CG_UseIcon();
#else
				CG_DynamicHudEnd(hud_alpha);
			}

			CG_DrawMissionReviveBar(); // (Missions: reviving a teammate, or being revived - 2026-12-12)
			CG_DrawMissionDowned(); // (Missions: the symbol over everyone down, 2026-12-17)
			CG_DrawPickupItem();
#endif
			//Do we want to use this system again at some point?
			//CG_DrawReward();

		if (cg_genericTimerBar > cg.time)
		{
			//draw generic timing bar, can be used for whatever
			CG_DrawGenericTimerBar();
		}

		if (cg_slamTimerBar > cg.time)
		{
			//draw slam timing bar, can be used for Saberslam coldown
			CG_HudScaleBegin(HUDX_AUTO); // HUD scale: shrinks with the right HUD, beside it
			CG_DrawSlamTimerBar();
			CG_HudScaleEnd();
		}

		if (cg_dashTimerBar > cg.time)
		{
			//draw dash timing bar, can be used for Dash cooldown
			CG_HudScaleBegin(HUDX_AUTO); // HUD scale: shrinks with the right HUD, beside it
			CG_DrawDashTimerBar();
			CG_HudScaleEnd();
		}
	}
#ifdef SP_GAME
	CG_SaberClashFlare();

	float y = 0;
	if (cg_drawSnapshot.integer)
	{
		y = CG_DrawSnapshot(y);
	}
	if (cg_drawFPS.integer)
	{
		y = CG_DrawFPS(y);
	}
	if (cg_drawTimer.integer)
	{
		y = CG_DrawTimer(y);
	}

	// don't draw center string if scoreboard is up
	if (!CG_DrawScoreboard())
	{
		CG_DrawCenterString();
	}
	// the radar fades with the dynamic HUD (still drawn when fully faded, so its missile lock warnings keep sounding)
	const float radar_alpha = cg_dynamicHudFrameAlpha;
#else
	}

	if (cg.snap->ps.fallingToDeath && cg.snap->ps.stats[STAT_HEALTH] > 0)
	{
		vec4_t hcolor = { 0.0f, 0.0f, 0.0f, 0.0f };

		float fall_time = (float)(cg.time - cg.snap->ps.fallingToDeath);

		fall_time /= FALL_FADE_TIME / 2.0f;

		if (fall_time < 0)
		{
			fall_time = 0;
		}
		if (fall_time > 1)
		{
			fall_time = 1;
		}

		hcolor[3] = fall_time;
		hcolor[0] = 0;
		hcolor[1] = 0;
		hcolor[2] = 0;

		CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, hcolor);

		if (!gCGHasFallVector)
		{
			VectorCopy(cg.snap->ps.origin, gCGFallVector);
			gCGHasFallVector = qtrue;
		}
	}
	else
	{
		if (gCGHasFallVector)
		{
			gCGHasFallVector = qfalse;
			VectorClear(gCGFallVector);
		}
	}

	CG_DrawVote();
	CG_DrawTeamVote();

	CG_DrawLagometer();

	if (!cl_paused.integer)
	{
		CG_DrawBracketedEntities();
		CG_DrawUpperRight();
	}
#endif
	cg_dynamicHudFrameAlpha = 1.0f; // set again next frame by the HUD (stays 1 while dead or the scores are up)

#ifdef SP_GAME
	if (cg_drawRadar.integer)
	{
		if (radar_alpha < 1.0f)
		{
			cgi_Cvar_Set("r_hudAlpha", va("%.3f", radar_alpha > 0.0f ? radar_alpha : 0.0f));
			cgi_R_SetColor(nullptr);
		}
		CG_HudScaleBegin(HUDX_AUTO); // HUD scale: towards the top right corner
		cg_draw_radar(y);
		CG_HudScaleEnd();
		if (radar_alpha < 1.0f)
		{
			cgi_Cvar_Set("r_hudAlpha", "1");
			cgi_R_SetColor(nullptr);
		}
	}

	if (missionInfo_Updated)
	{
		if (cg.predictedPlayerState.pm_type != PM_DEAD)
		{
			if (!cg.missionInfoFlashTime)
			{
				cg.missionInfoFlashTime = cg.time + cg_missionInfoFlashTime.integer;
			}

			if (cg.missionInfoFlashTime < cg.time) // Time's up.  They didn't read it.
			{
				cg.missionInfoFlashTime = 0;
				missionInfo_Updated = qfalse;

				CG_ClearDataPadCvars();
			}

			cgi_SP_GetStringTextString("SP_INGAME_NEW_OBJECTIVE_INFO", text, sizeof text);

			y_pos = 20;
			w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontMedium, scale);
			const int x_pos = SCREEN_WIDTH / 2 - w / 2;
			cgi_R_Font_DrawString(x_pos, y_pos, text, colorTable[CT_LTRED1], cgs.media.qhFontMedium, -1, scale);
		}
	}

	if (cg.weaponPickupTextTime > cg.time)
	{
		y_pos = 5;
		gi.Cvar_VariableStringBuffer("cg_WeaponPickupText", text, sizeof text);

		w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontMedium, scale);
		const int x_pos = SCREEN_WIDTH / 2 - w / 2;

		cgi_R_Font_DrawString(x_pos, y_pos, text, colorTable[CT_WHITE], cgs.media.qhFontMedium, -1, scale);
	}

	// the weapon / force wheel, while its key is held (cg_main.cpp)
	CG_DrawMDWheel();
}

/*
===================
CG_DrawIconBackground

Choose the proper background for the icons, scale it depending on if your opening or
closing the icon section of the HU
===================
*/
void CG_DrawIconBackground()
{
	int height = 0, x_add = 0, x2 = 0, y2 = 0;
	int background_width = 0, background_height = 0;
	qhandle_t background = 0;
	const Vehicle_t* p_veh = nullptr;
	const float hud_ratio = cg_hudRatio.integer ? cgs.widthRatioCoef : 1.0f;

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg_hudFiles.integer)
	{
		//simple hud
		return;
	}

	// Are we in zoom mode or the HUD is turned off?
	if (cg.zoomMode != 0 || !cg_drawHUD.integer)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer)
	{
		return;
	}

	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		return;
	}

	if ((p_veh = G_IsRidingVehicle(cg_entities[0].gent)) != nullptr)
	{
		return;
	}

	if (!cgi_UI_GetMenuInfo("iconbackground", &x2, &y2, &background_width, &background_height))
	{
		return;
	}

	int prong_left_x = x2 + 37;
	int prong_right_x = x2 + 544;

	if (cg.inventorySelectTime + WEAPON_SELECT_TIME > cg.time || cgs.media.currentBackground == ICON_INVENTORY)
		// Display inventory background?
	{
		background = cgs.media.inventoryIconBackground;
	}
	else if (cg.weaponSelectTime + WEAPON_SELECT_TIME > cg.time || cgs.media.currentBackground == ICON_WEAPONS)
		// Display weapon background?
	{
		background = cgs.media.weaponIconBackground;
	}
	else // Display force background?
	{
		background = cgs.media.forceIconBackground;
	}

	if (cg.iconSelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		if (background && cg.iconHUDActive)
			// The time is up, but we still need to move the prongs back to their original position
		{
			constexpr float shutdown_time = 130.0f;
			cg.iconHUDPercent = (cg.time - (cg.iconSelectTime + WEAPON_SELECT_TIME)) / shutdown_time;
			cg.iconHUDPercent = 1.0f - cg.iconHUDPercent;

			if (cg.iconHUDPercent < 0)
			{
				cg.iconHUDActive = qfalse;
				cg.iconHUDPercent = 0;
			}

			x_add = 8 * cg.iconHUDPercent;

			height = static_cast<int>(60.0f * cg.iconHUDPercent);
			CG_DrawPic(x2 + 60, y2 + 30, 460, -height, background); // Top half
			CG_DrawPic(x2 + 60, y2 + 30 - 2, 460, height, background); // Bottom half
		}
		else
		{
			x_add = 0;
		}

		cgi_R_SetColor(colorTable[CT_WHITE]);
		CG_DrawPic(prong_left_x + x_add * hud_ratio, y2 - 10, 40 * hud_ratio, 80, cgs.media.weaponProngsOff);
		CG_DrawPic(prong_right_x - x_add * hud_ratio, y2 - 10, -40 * hud_ratio, 80, cgs.media.weaponProngsOff);

		return;
	}

	prong_left_x = x2 + 37;
	prong_right_x = x2 + 544;

	if (!cg.iconHUDActive)
	{
		const int t = cg.time - cg.iconSelectTime;
		cg.iconHUDPercent = t / 130.0f;

		// Calc how far into opening sequence we are
		if (cg.iconHUDPercent > 1)
		{
			cg.iconHUDActive = qtrue;
			cg.iconHUDPercent = 1;
		}
		else if (cg.iconHUDPercent < 0)
		{
			cg.iconHUDPercent = 0;
		}
	}
	else
	{
		cg.iconHUDPercent = 1;
	}

	cgi_R_SetColor(colorTable[CT_WHITE]);
	height = static_cast<int>(60.0f * cg.iconHUDPercent);
	CG_DrawPic(x2 + 60, y2 + 30, 460, -height, background); // Top half
	CG_DrawPic(x2 + 60, y2 + 30 - 2, 460, height, background); // Bottom half

	// And now for the prongs
	if (cg.inventorySelectTime + WEAPON_SELECT_TIME > cg.time)
	{
		cgs.media.currentBackground = ICON_INVENTORY;
		background = cgs.media.inventoryProngsOn;
	}
	else if (cg.weaponSelectTime + WEAPON_SELECT_TIME > cg.time)
	{
		cgs.media.currentBackground = ICON_WEAPONS;
		background = cgs.media.weaponProngsOn;
	}
	else
	{
		cgs.media.currentBackground = ICON_FORCE;
		background = cgs.media.forceProngsOn;
	}

	// Side Prongs
	cgi_R_SetColor(colorTable[CT_WHITE]);
	x_add = 8 * cg.iconHUDPercent;
	CG_DrawPic(prong_left_x + x_add * hud_ratio, y2 - 10, 40 * hud_ratio, 80, background);
	CG_DrawPic(prong_right_x - x_add * hud_ratio, y2 - 10, -40 * hud_ratio, 80, background);
}
#else
	if (!CG_DrawFollow())
	{
		CG_DrawWarmup();
	}

	CG_DrawSiegeMissionObjectives(); // SJE (2026-10-16): siege missions in Team FFA

	if (cgSiegeRoundState)
	{
		char p_str[1024] = { 0 };
		int r_time = 0;

		switch (cgSiegeRoundState)
		{
		case 1:
			CG_CenterPrint(CG_GetStringEdString("MP_INGAME", "WAITING_FOR_PLAYERS"), SCREEN_HEIGHT * 0.30,
				BIGCHAR_WIDTH);
			break;
		case 2:
			r_time = SIEGE_ROUND_BEGIN_TIME - (cg.time - cgSiegeRoundTime);

			if (r_time < 0)
			{
				r_time = 0;
			}
			if (r_time > SIEGE_ROUND_BEGIN_TIME)
			{
				r_time = SIEGE_ROUND_BEGIN_TIME;
			}

			r_time /= 1000;

			r_time += 1;

			if (r_time < 1)
			{
				r_time = 1;
			}

			if (r_time <= 3 && r_time != cgSiegeRoundCountTime)
			{
				cgSiegeRoundCountTime = r_time;

				switch (r_time)
				{
				case 1:
					trap->S_StartLocalSound(cgs.media.count1Sound, CHAN_ANNOUNCER);
					break;
				case 2:
					trap->S_StartLocalSound(cgs.media.count2Sound, CHAN_ANNOUNCER);
					break;
				case 3:
					trap->S_StartLocalSound(cgs.media.count3Sound, CHAN_ANNOUNCER);
					break;
				default:
					break;
				}
			}

			Q_strncpyz(p_str, va("%s %i...", CG_GetStringEdString("MP_INGAME", "ROUNDBEGINSIN"), r_time), sizeof p_str);
			CG_CenterPrint(p_str, SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH);
			//same
			break;
		default:
			break;
		}

		cgSiegeEntityRender = 0;
	}
	else if (cgSiegeRoundTime)
	{
		CG_CenterPrint("", SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH);
		cgSiegeRoundTime = 0;

		//cgSiegeRoundBeganTime = cg.time;
		cgSiegeEntityRender = 0;
	}
	else if (cgSiegeRoundBeganTime)
	{
		//Draw how much time is left in the round based on local info.
		int timed_team = TEAM_FREE;
		int timed_value = 0;

		if (cgSiegeEntityRender)
		{
			//render the objective item model since this client has it
			CG_DrawSiegeHUDItem();
		}

		if (team1Timed)
		{
			timed_team = TEAM_RED; //team 1
			if (cg_beatingSiegeTime)
			{
				timed_value = cg_beatingSiegeTime;
			}
			else
			{
				timed_value = team1Timed;
			}
		}
		else if (team2Timed)
		{
			timed_team = TEAM_BLUE; //team 2
			if (cg_beatingSiegeTime)
			{
				timed_value = cg_beatingSiegeTime;
			}
			else
			{
				timed_value = team2Timed;
			}
		}

		if (timed_team != TEAM_FREE)
		{
			//one of the teams has a timer
			int timeRemaining = 0;
			qboolean isMyTeam = qfalse;

			if (cgs.siegeTeamSwitch && !cg_beatingSiegeTime)
			{
				//in switchy mode but not beating a time, so count up.
				timeRemaining = cg.time - cgSiegeRoundBeganTime;
				if (timeRemaining < 0)
				{
					timeRemaining = 0;
				}
			}
			else
			{
				timeRemaining = cgSiegeRoundBeganTime + timed_value - cg.time;
			}

			if (timeRemaining > timed_value)
			{
				timeRemaining = timed_value;
			}
			else if (timeRemaining < 0)
			{
				timeRemaining = 0;
			}

			if (timeRemaining)
			{
				timeRemaining /= 1000;
			}

			if (cg.predictedPlayerState.persistant[PERS_TEAM] == timed_team)
			{
				//the team that's timed is the one this client is on
				isMyTeam = qtrue;
			}

			CG_DrawSiegeTimer(timeRemaining, isMyTeam);
		}
	}
	else
	{
		cgSiegeEntityRender = 0;
	}

	if (cg_siegeDeathTime)
	{
		int timeRemaining = cg_siegeDeathTime - cg.time;

		if (timeRemaining < 0)
		{
			timeRemaining = 0;
			cg_siegeDeathTime = 0;
		}

		if (timeRemaining)
		{
			timeRemaining /= 1000;
		}

		CG_DrawSiegeDeathTimer(timeRemaining);
	}

	// (DH 2026-12-07) voice chat: who talks, on the left
	CG_DrawVoipSpeakers();

	// the radial weapon / force wheel (cg_weapons.c)
	CG_DrawMDWheel();

	// don't draw center string if scoreboard is up
	cg.scoreBoardShowing = CG_DrawScoreboard();
	if (!cg.scoreBoardShowing)
	{
		CG_DrawSubtitle(qfalse);
		CG_DrawCenterString();
		CG_DrawMissionInfoUpdated();
	}

	// always draw chat
	CG_ChatBox_DrawStrings();
}

qboolean CG_CullPointAndRadius(const vec3_t pt, float radius);

static void CG_DrawMiscStaticModels(void)
{
	refEntity_t ent = { 0 };
	vec3_t cullorg = { 0 };

	memset(&ent, 0, sizeof ent);

	ent.reType = RT_MODEL;
	ent.frame = 0;
	ent.nonNormalizedAxes = qtrue;

	// static models don't project shadows
	ent.renderfx = RF_NOSHADOW;

	for (int i = 0; i < cgs.numMiscStaticModels; i++)
	{
		vec3_t diff = { 0 };
		if (cgs.miscStaticModels[i].hideFor
			&& (cg_entities[cgs.miscStaticModels[i].hideFor - 1].currentValid || cg.time >= cgs.miscStaticModels[i].hideBy))
		{
			cgs.miscStaticModels[i].hidden = qtrue; // (its entity is drawn now)
			cgs.miscStaticModels[i].hideFor = 0;
		}
		if (cgs.miscStaticModels[i].hidden || !cgs.miscStaticModels[i].model) // (no model: cg_spawn.c, misc_model_static)
		{
			continue; // (a thing now: its entity is drawn)
		}
		VectorCopy(cgs.miscStaticModels[i].org, cullorg);
		cullorg[2] += 1.0f;

		if (cgs.miscStaticModels[i].zoffset)
		{
			cullorg[2] += cgs.miscStaticModels[i].zoffset;
		}
		if (cgs.miscStaticModels[i].radius)
		{
			if (CG_CullPointAndRadius(cullorg, cgs.miscStaticModels[i].radius))
			{
				continue;
			}
		}

		if (!trap->R_InPVS(cg.refdef.vieworg, cullorg, cg.refdef.areamask))
		{
			continue;
		}

		VectorCopy(cgs.miscStaticModels[i].org, ent.origin);
		VectorCopy(cgs.miscStaticModels[i].org, ent.oldorigin);
		VectorCopy(cgs.miscStaticModels[i].org, ent.lightingOrigin);

		for (int j = 0; j < 3; j++)
		{
			VectorCopy(cgs.miscStaticModels[i].axes[j], ent.axis[j]);
		}
		ent.hModel = cgs.miscStaticModels[i].model;

		VectorSubtract(ent.origin, cg.refdef.vieworg, diff);
		if (VectorLength(diff) - cgs.miscStaticModels[i].radius <= cg.distanceCull)
		{
			trap->R_AddRefEntityToScene(&ent);
		}
	}
	CG_DrawCrates(); // (the map's big crates of brushes drawn as models: cg_mapcrates.c)
}

static void CG_DrawTourneyScoreboard()
{}
#endif

/*
=====================
CG_DrawActive

Perform all drawing needed to completely fill the screen
=====================
*/
void CG_DrawActive(const stereoFrame_t stereo_view)
{
	float separation = 0.0f;
	vec3_t base_org = { 0 };

	// optionally draw the info screen instead
	if (!cg.snap)
	{
		CG_DrawInformation();
		return;
	}

#ifdef SP_GAME
	//FIXME: these globals done once at start of frame for various funcs
	AngleVectors(cg.refdefViewAngles, vfwd, vright, vup);
	VectorCopy(vfwd, vfwd_n);
	VectorCopy(vright, vright_n);
	VectorCopy(vup, vup_n);
	VectorNormalize(vfwd_n);
	VectorNormalize(vright_n);
	VectorNormalize(vup_n);
#else
	// optionally draw the tournament scoreboard instead
	if (cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR &&
		cg.snap->ps.pm_flags & PMF_SCOREBOARD)
	{
		CG_DrawTourneyScoreboard();
		return;
	}
#endif

	switch (stereo_view)
	{
	case STEREO_CENTER:
		separation = 0;
		break;
	case STEREO_LEFT:
		separation = -cg_stereoSeparation.value / 2;
		break;
	case STEREO_RIGHT:
		separation = cg_stereoSeparation.value / 2;
		break;
	default:
		separation = 0;
#ifdef SP_GAME
		CG_Error("CG_DrawActive: Undefined stereoView");
#else
		trap->Error(ERR_DROP, "CG_DrawActive: Undefined stereoView");
#endif
	}

	// clear around the rendered view if sized down
	CG_TileClear();

	// offset vieworg appropriately if we're doing stereo separation
	VectorCopy(cg.refdef.vieworg, base_org);
	if (separation != 0)
	{
		VectorMA(cg.refdef.vieworg, -separation, cg.refdef.viewaxis[1], cg.refdef.vieworg);
	}

#ifdef SP_GAME
	if (cg.zoomMode == 3 && cg.snap->ps.batteryCharge) // doing the Light amp goggles thing
	{
		cgi_R_LAGoggles();
	}

	if (cg.snap->ps.forcePowersActive & 1 << FP_SEE)
	{
		cg.refdef.rdflags |= RDF_ForceSightOn;
	}

	cg.refdef.rdflags |= RDF_DRAWSKYBOX;
#else
	if (cg.snap->ps.fd.forcePowersActive & 1 << FP_SEE)
		cg.refdef.rdflags |= RDF_ForceSightOn;

	cg.refdef.rdflags |= RDF_DRAWSKYBOX;

	CG_DrawMiscStaticModels();
#endif

	// draw 3D view
	cgi_R_RenderScene(&cg.refdef);

	// restore original viewpoint if running stereo
	if (separation != 0)
	{
		VectorCopy(base_org, cg.refdef.vieworg);
	}

	// draw status bar and other floating elements
	CG_Draw2D();
}
