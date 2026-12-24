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

#include "cg_local.h"
#include "ui/ui_shared.h"

extern displayContextDef_t cgDC;

static int CG_GetSelectedPlayer()
{
	if (cg_currentSelectedPlayer.integer < 0 || cg_currentSelectedPlayer.integer >= numSortedTeamPlayers)
	{
		cg_currentSelectedPlayer.integer = 0;
	}
	return cg_currentSelectedPlayer.integer;
}

qhandle_t CG_StatusHandle(const int task)
{
	qhandle_t h = 0;
	switch (task)
	{
	case TEAMTASK_OFFENSE:
		h = cgs.media.assaultShader;
		break;
	case TEAMTASK_DEFENSE:
		h = cgs.media.defendShader;
		break;
	case TEAMTASK_PATROL:
		h = cgs.media.patrolShader;
		break;
	case TEAMTASK_FOLLOW:
		h = cgs.media.followShader;
		break;
	case TEAMTASK_CAMP:
		h = cgs.media.campShader;
		break;
	case TEAMTASK_RETRIEVE:
		h = cgs.media.retrieveShader;
		break;
	case TEAMTASK_ESCORT:
		h = cgs.media.escortShader;
		break;
	default:
		h = cgs.media.assaultShader;
		break;
	}
	return h;
}

float CG_GetValue(const int owner_draw)
{
	clientInfo_t* ci = NULL;

	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];
	const playerState_t* ps = &cg.snap->ps;

	switch (owner_draw)
	{
	case CG_SELECTEDPLAYER_ARMOR:
		ci = cgs.clientinfo + sortedTeamPlayers[CG_GetSelectedPlayer()];
		return ci->armor;
	case CG_SELECTEDPLAYER_HEALTH:
		ci = cgs.clientinfo + sortedTeamPlayers[CG_GetSelectedPlayer()];
		return ci->health;
	case CG_PLAYER_ARMOR_VALUE:
		return ps->stats[STAT_ARMOR];
	case CG_PLAYER_AMMO_VALUE:
		if (cent->currentState.weapon)
		{
			return ps->ammo[weaponData[cent->currentState.weapon].ammoIndex];
		}
		break;
	case CG_PLAYER_SCORE:
		return cg.snap->ps.persistant[PERS_SCORE];
	case CG_PLAYER_HEALTH:
		return ps->stats[STAT_HEALTH];
	case CG_RED_SCORE:
		return cgs.scores1;
	case CG_BLUE_SCORE:
		return cgs.scores2;
	case CG_PLAYER_FORCE_VALUE:
		return ps->fd.forcePower;
	default:
		break;
	}
	return -1;
}

qboolean CG_OtherTeamHasFlag(void)
{
	if (cgs.gametype == GT_CTF || cgs.gametype == GT_CTY)
	{
		const int team = cg.snap->ps.persistant[PERS_TEAM];
		if (team == TEAM_RED && cgs.redflag == FLAG_TAKEN)
		{
			return qtrue;
		}
		if (team == TEAM_BLUE && cgs.blueflag == FLAG_TAKEN)
		{
			return qtrue;
		}
		return qfalse;
	}
	return qfalse;
}

qboolean CG_YourTeamHasFlag(void)
{
	if (cgs.gametype == GT_CTF || cgs.gametype == GT_CTY)
	{
		const int team = cg.snap->ps.persistant[PERS_TEAM];
		if (team == TEAM_RED && cgs.blueflag == FLAG_TAKEN)
		{
			return qtrue;
		}
		if (team == TEAM_BLUE && cgs.redflag == FLAG_TAKEN)
		{
			return qtrue;
		}
		return qfalse;
	}
	return qfalse;
}

// THINKABOUTME: should these be exclusive or inclusive..
//
qboolean CG_OwnerDrawVisible(const int flags)
{
	if (flags & CG_SHOW_TEAMINFO)
	{
		return cg_currentSelectedPlayer.integer == numSortedTeamPlayers;
	}

	if (flags & CG_SHOW_NOTEAMINFO)
	{
		return (cg_currentSelectedPlayer.integer != numSortedTeamPlayers);
	}

	if (flags & CG_SHOW_OTHERTEAMHASFLAG)
	{
		return CG_OtherTeamHasFlag();
	}

	if (flags & CG_SHOW_YOURTEAMHASENEMYFLAG)
	{
		return CG_YourTeamHasFlag();
	}

	if (flags & (CG_SHOW_BLUE_TEAM_HAS_REDFLAG | CG_SHOW_RED_TEAM_HAS_BLUEFLAG))
	{
		if (flags & CG_SHOW_BLUE_TEAM_HAS_REDFLAG && (cgs.redflag == FLAG_TAKEN || cgs.flagStatus == FLAG_TAKEN_RED))
		{
			return qtrue;
		}
		if (flags & CG_SHOW_RED_TEAM_HAS_BLUEFLAG && (cgs.blueflag == FLAG_TAKEN || cgs.flagStatus == FLAG_TAKEN_BLUE))
		{
			return qtrue;
		}
		return qfalse;
	}

	if (flags & CG_SHOW_ANYTEAMGAME)
	{
		if (cgs.gametype >= GT_TEAM)
		{
			return qtrue;
		}
	}

	if (flags & CG_SHOW_ANYNONTEAMGAME)
	{
		if (cgs.gametype < GT_TEAM)
		{
			return qtrue;
		}
	}

	if (flags & CG_SHOW_CTF)
	{
		if (cgs.gametype == GT_CTF || cgs.gametype == GT_CTY)
		{
			return qtrue;
		}
	}

	if (flags & CG_SHOW_HEALTHCRITICAL)
	{
		if (cg.snap->ps.stats[STAT_HEALTH] < 25)
		{
			return qtrue;
		}
	}

	if (flags & CG_SHOW_HEALTHOK)
	{
		if (cg.snap->ps.stats[STAT_HEALTH] >= 25)
		{
			return qtrue;
		}
	}

	if (flags & CG_SHOW_SINGLEPLAYER)
	{
		if (cgs.gametype == GT_SINGLE_PLAYER)
		{
			return qtrue;
		}
	}

	if (flags & CG_SHOW_TOURNAMENT)
	{
		if (cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL)
		{
			return qtrue;
		}
	}

	if (flags & CG_SHOW_DURINGINCOMINGVOICE)
	{
	}

	if (flags & CG_SHOW_IF_PLAYER_HAS_FLAG)
	{
		if (cg.snap->ps.powerups[PW_REDFLAG] || cg.snap->ps.powerups[PW_BLUEFLAG] || cg.snap->ps.powerups[
			PW_NEUTRALFLAG])
		{
			return qtrue;
		}
	}
	return qfalse;
}

const char* CG_GetKillerText(void)
{
	static const char* s = "";
	if (cg.killerName[0])
	{
		s = va("%s %s", CG_GetStringEdString("MP_INGAME", "KILLEDBY"), cg.killerName);
	}
	return s;
}

const char* CG_GetGameStatusText(void)
{
	static const char* s = "";
	if (cgs.gametype == GT_POWERDUEL)
	{
		s = "";
	}
	else if (cgs.gametype < GT_TEAM)
	{
		if (cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR)
		{
			char sPlaceWith[256] = { 0 };
			trap->SE_GetStringTextString("MP_INGAME_PLACE_WITH", sPlaceWith, sizeof sPlaceWith);

			s = va("%s %s %i", CG_PlaceString(cg.snap->ps.persistant[PERS_RANK] + 1), sPlaceWith,
				cg.snap->ps.persistant[PERS_SCORE]);
		}
	}
	else
	{
		if (cg.teamScores[0] == cg.teamScores[1])
		{
			s = va("%s %i", CG_GetStringEdString("MP_INGAME", "TIEDAT"), cg.teamScores[0]);
		}
		else if (cg.teamScores[0] >= cg.teamScores[1])
		{
			s = va("%s, %i / %i", CG_GetStringEdString("MP_INGAME", "RED_LEADS"), cg.teamScores[0], cg.teamScores[1]);
		}
		else
		{
			s = va("%s, %i / %i", CG_GetStringEdString("MP_INGAME", "BLUE_LEADS"), cg.teamScores[1], cg.teamScores[0]);
		}
	}
	return s;
}

extern int MenuFontToHandle(int i_menu_font);

// maxX param is initially an X limit, but is also used as feedback. 0 = text was clipped to fit within, else maxX = next pos
//
static void CG_Text_Paint_Limit(float* max_x, const float x, const float y, const float scale, vec4_t color,
	const char* text,
	const float adjust, const int limit, const int i_menu_font)
{
	qboolean b_is_trailing_punctuation = qfalse;

	// this is kinda dirty, but...
	//
	const int i_font_index = MenuFontToHandle(i_menu_font);

	//float fMax = *maxX;
	const int i_pixel_len = trap->R_Font_StrLenPixels(text, i_font_index, scale);
	if (x + i_pixel_len > *max_x)
	{
		// whole text won't fit, so we need to print just the amount that does...
		//  Ok, this is slow and tacky, but only called occasionally, and it works...
		//
		char s_temp[4096] = { 0 }; // lazy assumption
		const char* ps_text = text;
		char* ps_out = &s_temp[0];
		char* ps_out_last_good = ps_out;

		while (*ps_text && x + trap->R_Font_StrLenPixels(s_temp, i_font_index, scale) <= *max_x
			&& ps_out < &s_temp[sizeof s_temp - 1] // sanity
			)
		{
			int i_advance_count = 0;
			ps_out_last_good = ps_out;

			const unsigned int ui_letter = trap->R_AnyLanguage_ReadCharFromString(
				ps_text, &i_advance_count, &b_is_trailing_punctuation);
			ps_text += i_advance_count;

			if (ui_letter > 255)
			{
				*ps_out++ = ui_letter >> 8;
				*ps_out++ = ui_letter & 0xFF;
			}
			else
			{
				*ps_out++ = ui_letter & 0xFF;
			}
		}
		*ps_out_last_good = '\0';

		*max_x = 0; // feedback
		CG_Text_Paint(x, y, scale, color, s_temp, adjust, limit, ITEM_TEXTSTYLE_NORMAL, i_menu_font);
	}
	else
	{
		// whole text fits fine, so print it all...
		//
		*max_x = x + i_pixel_len; // feedback the next position, as the caller expects
		CG_Text_Paint(x, y, scale, color, text, adjust, limit, ITEM_TEXTSTYLE_NORMAL, i_menu_font);
	}
}

#define PIC_WIDTH 12

extern const char* CG_GetLocationString(const char* loc); //cg_main.c
static void CG_DrawNewTeamInfo(const rectDef_t* rect, const float text_y, const float scale, vec4_t color)
{
	int i = 0, len = 0;
	const char* p = NULL;
	float maxx = 0.0f, left_over = 0.0f;
	clientInfo_t* ci = NULL;
	qhandle_t h = 0;

	// max player name width
	float pwidth = 0;
	const int count = numSortedTeamPlayers > 8 ? 8 : numSortedTeamPlayers;
	for (i = 0; i < count; i++)
	{
		ci = cgs.clientinfo + sortedTeamPlayers[i];
		if (ci->infoValid && ci->team == cg.snap->ps.persistant[PERS_TEAM])
		{
			len = CG_Text_Width(ci->name, scale, 0);
			if (len > pwidth)
				pwidth = len;
		}
	}

	// max location name width
	float lwidth = 0;
	for (i = 1; i < MAX_LOCATIONS; i++)
	{
		p = CG_GetLocationString(CG_ConfigString(CS_LOCATIONS + i));
		if (p && *p)
		{
			len = CG_Text_Width(p, scale, 0);
			if (len > lwidth)
				lwidth = len;
		}
	}

	float y = rect->y;

	for (i = 0; i < count; i++)
	{
		ci = cgs.clientinfo + sortedTeamPlayers[i];
		if (ci->infoValid && ci->team == cg.snap->ps.persistant[PERS_TEAM])
		{
			vec4_t hcolor = { 0 };
			int xx = rect->x + 1;
			for (int j = 0; j < PW_NUM_POWERUPS; j++)
			{
				if (ci->powerups & 1 << j)
				{
					const gitem_t* item = BG_FindItemForPowerup(j);

					if (item)
					{
						CG_DrawPic(xx, y, PIC_WIDTH, PIC_WIDTH, trap->R_RegisterShader(item->icon));
						xx += PIC_WIDTH;
					}
				}
			}

			// FIXME: max of 3 powerups shown properly
			xx = rect->x + PIC_WIDTH * 3 + 2;

			CG_GetColorForHealth(ci->health, ci->armor, hcolor);
			trap->R_SetColor(hcolor);
			CG_DrawPic(xx, y + 1, PIC_WIDTH - 2, PIC_WIDTH - 2, cgs.media.heartShader);

			//Com_sprintf (st, sizeof(st), "%3i %3i", ci->health,	ci->armor);
			//CG_Text_Paint(xx, y + text_y, scale, hcolor, st, 0, 0);

			// draw weapon icon
			xx += PIC_WIDTH + 1;

			// weapon used is not that useful, use the space for task
#if 0
			if (cg_weapons[ci->curWeapon].weaponIcon) {
				CG_DrawPic(xx, y, PIC_WIDTH, PIC_WIDTH, cg_weapons[ci->curWeapon].weaponIcon);
			}
			else {
				CG_DrawPic(xx, y, PIC_WIDTH, PIC_WIDTH, cgs.media.deferShader);
			}
#endif

			trap->R_SetColor(NULL);
			h = CG_StatusHandle(ci->teamTask);

			if (h)
			{
				CG_DrawPic(xx, y, PIC_WIDTH, PIC_WIDTH, h);
			}

			xx += PIC_WIDTH + 1;

			left_over = rect->w - xx;
			maxx = xx + left_over / 3;

			CG_Text_Paint_Limit(&maxx, xx, y + text_y, scale, color, ci->name, 0, 0, FONT_MEDIUM);

			p = CG_GetLocationString(CG_ConfigString(CS_LOCATIONS + ci->location));
			if (!p || !*p)
			{
				p = "unknown";
			}

			xx += left_over / 3 + 2;
			maxx = rect->w - 4;

			CG_Text_Paint_Limit(&maxx, xx, y + text_y, scale, color, p, 0, 0, FONT_MEDIUM);
			y += text_y + 2;
			if (y + text_y + 2 > rect->y + rect->h)
			{
				break;
			}
		}
	}
}

static void CG_DrawTeamSpectators(const rectDef_t* rect, const float scale, vec4_t color)
{
	if (cg.spectatorLen)
	{
		float max_x = 0.0f;

		if (cg.spectatorWidth == -1)
		{
			cg.spectatorWidth = 0;
			cg.spectatorPaintX = rect->x + 1;
			cg.spectatorPaintX2 = -1;
		}

		if (cg.spectatorOffset > cg.spectatorLen)
		{
			cg.spectatorOffset = 0;
			cg.spectatorPaintX = rect->x + 1;
			cg.spectatorPaintX2 = -1;
		}

		if (cg.time > cg.spectatorTime)
		{
			cg.spectatorTime = cg.time + 10;
			if (cg.spectatorPaintX <= rect->x + 2)
			{
				if (cg.spectatorOffset < cg.spectatorLen)
				{
					cg.spectatorPaintX += CG_Text_Width(&cg.spectatorList[cg.spectatorOffset], scale, 1) - 1;
					cg.spectatorOffset++;
				}
				else
				{
					cg.spectatorOffset = 0;
					if (cg.spectatorPaintX2 >= 0)
					{
						cg.spectatorPaintX = cg.spectatorPaintX2;
					}
					else
					{
						cg.spectatorPaintX = rect->x + rect->w - 2;
					}
					cg.spectatorPaintX2 = -1;
				}
			}
			else
			{
				cg.spectatorPaintX--;
				if (cg.spectatorPaintX2 >= 0)
				{
					cg.spectatorPaintX2--;
				}
			}
		}

		max_x = rect->x + rect->w - 2;
		CG_Text_Paint_Limit(&max_x, cg.spectatorPaintX, rect->y + rect->h - 3, scale, color,
			&cg.spectatorList[cg.spectatorOffset], 0, 0, FONT_MEDIUM);
		if (cg.spectatorPaintX2 >= 0)
		{
			float max_x2 = rect->x + rect->w - 2;
			CG_Text_Paint_Limit(&max_x2, cg.spectatorPaintX2, rect->y + rect->h - 3, scale, color, cg.spectatorList, 0,
				cg.spectatorOffset, FONT_MEDIUM);
		}
		if (cg.spectatorOffset && max_x > 0)
		{
			// if we have an offset ( we are skipping the first part of the string ) and we fit the string
			if (cg.spectatorPaintX2 == -1)
			{
				cg.spectatorPaintX2 = rect->x + rect->w - 2;
			}
		}
		else
		{
			cg.spectatorPaintX2 = -1;
		}
	}
}

static void CG_DrawMedal(const int owner_draw, const rectDef_t* rect, const float scale, vec4_t color, const qhandle_t shader)
{
	const score_t* score = &cg.scores[cg.selectedScore];
	float value = 0;
	const char* text = NULL;
	color[3] = 0.25;

	switch (owner_draw)
	{
	case CG_ACCURACY:
		value = score->accuracy;
		break;
	case CG_ASSISTS:
		value = score->assistCount;
		break;
	case CG_DEFEND:
		value = score->defendCount;
		break;
	case CG_EXCELLENT:
		value = score->excellentCount;
		break;
	case CG_IMPRESSIVE:
		value = score->impressiveCount;
		break;
	case CG_PERFECT:
		value = score->perfect;
		break;
	case CG_GAUNTLET:
		value = score->gauntletCount;
		break;
	case CG_CAPTURES:
		value = score->captures;
		break;
	default:;
	}

	if (value > 0)
	{
		if (owner_draw != CG_PERFECT)
		{
			if (owner_draw == CG_ACCURACY)
			{
				text = va("%i%%", (int)value);
				if (value > 50)
				{
					color[3] = 1.0;
				}
			}
			else
			{
				text = va("%i", (int)value);
				color[3] = 1.0;
			}
		}
		else
		{
			if (value)
			{
				color[3] = 1.0;
			}
			text = "Wow";
		}
	}

	trap->R_SetColor(color);
	CG_DrawPic(rect->x, rect->y, rect->w, rect->h, shader);

	if (text)
	{
		color[3] = 1.0;
		value = CG_Text_Width(text, scale, 0);
		CG_Text_Paint(rect->x + (rect->w - value) / 2, rect->y + rect->h + 10, scale, color, text, 0, 0, 0,
			FONT_MEDIUM);
	}
	trap->R_SetColor(NULL);
}

//
void CG_OwnerDraw(float x, float y, float w, float h, float text_x, float text_y, int ownerDraw, int ownerDrawFlags,
	int align, float special, float scale, vec4_t color, qhandle_t shader, int textStyle, int font)
{
	//Ignore all this, at least for now. May put some stat stuff back in menu files later.
#if 0
	rectDef_t rect;

	if (cg_drawStatus.integer == 0) {
		return;
	}

	//if (ownerDrawFlags != 0 && !CG_OwnerDrawVisible(ownerDrawFlags)) {
	//	return;
	//}

	rect.x = x;
	rect.y = y;
	rect.w = w;
	rect.h = h;

	switch (ownerDraw) {
	case CG_PLAYER_ARMOR_ICON:
		CG_DrawPlayerArmorIcon(&rect, ownerDrawFlags & CG_SHOW_2DONLY);
		break;
	case CG_PLAYER_ARMOR_ICON2D:
		CG_DrawPlayerArmorIcon(&rect, qtrue);
		break;
	case CG_PLAYER_ARMOR_VALUE:
		CG_DrawPlayerArmorValue(&rect, scale, color, shader, textStyle);
		break;
	case CG_PLAYER_FORCE_VALUE:
		CG_DrawPlayerForceValue(&rect, scale, color, shader, textStyle);
		return;
	case CG_PLAYER_AMMO_ICON:
		CG_DrawPlayerAmmoIcon(&rect, ownerDrawFlags & CG_SHOW_2DONLY);
		break;
	case CG_PLAYER_AMMO_ICON2D:
		CG_DrawPlayerAmmoIcon(&rect, qtrue);
		break;
	case CG_PLAYER_AMMO_VALUE:
		CG_DrawPlayerAmmoValue(&rect, scale, color, shader, textStyle);
		break;
	case CG_SELECTEDPLAYER_HEAD:
		CG_DrawSelectedPlayerHead(&rect, ownerDrawFlags & CG_SHOW_2DONLY, qfalse);
		break;
	case CG_VOICE_HEAD:
		CG_DrawSelectedPlayerHead(&rect, ownerDrawFlags & CG_SHOW_2DONLY, qtrue);
		break;
	case CG_VOICE_NAME:
		CG_DrawSelectedPlayerName(&rect, scale, color, qtrue, textStyle);
		break;
	case CG_SELECTEDPLAYER_STATUS:
		CG_DrawSelectedPlayerStatus(&rect);
		break;
	case CG_SELECTEDPLAYER_ARMOR:
		CG_DrawSelectedPlayerArmor(&rect, scale, color, shader, textStyle);
		break;
	case CG_SELECTEDPLAYER_HEALTH:
		CG_DrawSelectedPlayerHealth(&rect, scale, color, shader, textStyle);
		break;
	case CG_SELECTEDPLAYER_NAME:
		CG_DrawSelectedPlayerName(&rect, scale, color, qfalse, textStyle);
		break;
	case CG_SELECTEDPLAYER_LOCATION:
		CG_DrawSelectedPlayerLocation(&rect, scale, color, textStyle);
		break;
	case CG_SELECTEDPLAYER_WEAPON:
		CG_DrawSelectedPlayerWeapon(&rect);
		break;
	case CG_SELECTEDPLAYER_POWERUP:
		CG_DrawSelectedPlayerPowerup(&rect, ownerDrawFlags & CG_SHOW_2DONLY);
		break;
	case CG_PLAYER_HEAD:
		CG_DrawPlayerHead(&rect, ownerDrawFlags & CG_SHOW_2DONLY);
		break;
	case CG_PLAYER_ITEM:
		CG_DrawPlayerItem(&rect, scale, ownerDrawFlags & CG_SHOW_2DONLY);
		break;
	case CG_PLAYER_SCORE:
		CG_DrawPlayerScore(&rect, scale, color, shader, textStyle);
		break;
	case CG_PLAYER_HEALTH:
		CG_DrawPlayerHealth(&rect, scale, color, shader, textStyle);
		break;
	case CG_RED_SCORE:
		CG_DrawRedScore(&rect, scale, color, shader, textStyle);
		break;
	case CG_BLUE_SCORE:
		CG_DrawBlueScore(&rect, scale, color, shader, textStyle);
		break;
	case CG_RED_NAME:
		CG_DrawRedName(&rect, scale, color, textStyle);
		break;
	case CG_BLUE_NAME:
		CG_DrawBlueName(&rect, scale, color, textStyle);
		break;
	case CG_BLUE_FLAGHEAD:
		CG_DrawBlueFlagHead(&rect);
		break;
	case CG_BLUE_FLAGSTATUS:
		CG_DrawBlueFlagStatus(&rect, shader);
		break;
	case CG_BLUE_FLAGNAME:
		CG_DrawBlueFlagName(&rect, scale, color, textStyle);
		break;
	case CG_RED_FLAGHEAD:
		CG_DrawRedFlagHead(&rect);
		break;
	case CG_RED_FLAGSTATUS:
		CG_DrawRedFlagStatus(&rect, shader);
		break;
	case CG_RED_FLAGNAME:
		CG_DrawRedFlagName(&rect, scale, color, textStyle);
		break;
	case CG_PLAYER_LOCATION:
		CG_DrawPlayerLocation(&rect, scale, color, textStyle);
		break;
	case CG_TEAM_COLOR:
		CG_DrawTeamColor(&rect, color);
		break;
	case CG_CTF_POWERUP:
		CG_DrawCTFPowerUp(&rect);
		break;
	case CG_AREA_POWERUP:
		CG_DrawAreaPowerUp(&rect, align, special, scale, color);
		break;
	case CG_PLAYER_STATUS:
		CG_DrawPlayerStatus(&rect);
		break;
	case CG_PLAYER_HASFLAG:
		CG_DrawPlayerHasFlag(&rect, qfalse);
		break;
	case CG_PLAYER_HASFLAG2D:
		CG_DrawPlayerHasFlag(&rect, qtrue);
		break;
	case CG_AREA_SYSTEMCHAT:
		CG_DrawAreaSystemChat(&rect, scale, color, shader);
		break;
	case CG_AREA_TEAMCHAT:
		CG_DrawAreaTeamChat(&rect, scale, color, shader);
		break;
	case CG_AREA_CHAT:
		CG_DrawAreaChat(&rect, scale, color, shader);
		break;
	case CG_GAME_TYPE:
		CG_DrawGameType(&rect, scale, color, shader, textStyle);
		break;
	case CG_GAME_STATUS:
		CG_DrawGameStatus(&rect, scale, color, shader, textStyle);
		break;
	case CG_KILLER:
		CG_DrawKiller(&rect, scale, color, shader, textStyle);
		break;
	case CG_ACCURACY:
	case CG_ASSISTS:
	case CG_DEFEND:
	case CG_EXCELLENT:
	case CG_IMPRESSIVE:
	case CG_PERFECT:
	case CG_GAUNTLET:
	case CG_CAPTURES:
		CG_DrawMedal(ownerDraw, &rect, scale, color, shader);
		break;
	case CG_SPECTATORS:
		CG_DrawTeamSpectators(&rect, scale, color, shader);
		break;
	case CG_TEAMINFO:
		if (cg_currentSelectedPlayer.integer == numSortedTeamPlayers) {
			CG_DrawNewTeamInfo(&rect, text_x, text_y, scale, color, shader);
		}
		break;
	case CG_CAPFRAGLIMIT:
		CG_DrawCapFragLimit(&rect, scale, color, shader, textStyle);
		break;
	case CG_1STPLACE:
		CG_Draw1stPlace(&rect, scale, color, shader, textStyle);
		break;
	case CG_2NDPLACE:
		CG_Draw2ndPlace(&rect, scale, color, shader, textStyle);
		break;
	default:
		break;
	}
#endif
}

void CG_MouseEvent(const int x, const int y)
{
	cgs.cursorX += x;
	if (cgs.cursorX < 0)
		cgs.cursorX = 0;
	else if (cgs.cursorX > 640)
		cgs.cursorX = 640;

	cgs.cursorY += y;
	if (cgs.cursorY < 0)
		cgs.cursorY = 0;
	else if (cgs.cursorY > 480)
		cgs.cursorY = 480;

	const int n = Display_CursorType(cgs.cursorX, cgs.cursorY);
	cgs.activeCursor = 0;
	if (n == CURSOR_ARROW)
	{
		cgs.activeCursor = cgs.media.selectCursor;
	}
	else if (n == CURSOR_SIZER)
	{
		cgs.activeCursor = cgs.media.sizeCursor;
	}

	if (cgs.capturedItem)
	{
		Display_MouseMove(cgs.capturedItem, x, y);
	}
	else
	{
		Display_MouseMove(NULL, cgs.cursorX, cgs.cursorY);
	}
}

/*
==================
CG_HideTeamMenus
==================

*/
static void CG_HideTeamMenu()
{
	Menus_CloseByName("teamMenu");
	Menus_CloseByName("getMenu");
}

/*
==================
CG_ShowTeamMenus
==================

*/
static void CG_ShowTeamMenu()
{
	Menus_OpenByName("teamMenu");
}

/*
==================
CG_EventHandling
==================
type 0 - no event handling
1 - team menu
2 - hud editor

*/
void CG_EventHandling(const int type)
{
	cgs.eventHandling = type;
	if (type == CGAME_EVENT_NONE)
	{
		CG_HideTeamMenu();
	}
	else if (type == CGAME_EVENT_TEAMMENU)
	{
		//CG_ShowTeamMenu();
	}
	else if (type == CGAME_EVENT_SCOREBOARD)
	{
	}
}

void CG_KeyEvent(const int key, const qboolean down)
{
	if (!down)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_NORMAL || cg.predictedPlayerState.pm_type == PM_JETPACK || cg.
		predictedPlayerState.pm_type == PM_NORMAL || cg.predictedPlayerState.pm_type == PM_SPECTATOR && cg.showScores ==
		qfalse)
	{
		CG_EventHandling(CGAME_EVENT_NONE);
		trap->Key_SetCatcher(0);
		return;
	}

	Display_HandleKey(key, down, cgs.cursorX, cgs.cursorY);

	if (cgs.capturedItem)
	{
		cgs.capturedItem = NULL;
	}
	else
	{
		if (key == A_MOUSE2 && down)
		{
			cgs.capturedItem = Display_CaptureItem(cgs.cursorX, cgs.cursorY);
		}
	}
}

static int CG_clientNumFromName(const char* p)
{
	for (int i = 0; i < cgs.maxclients; i++)
	{
		if (cgs.clientinfo[i].infoValid && Q_stricmp(cgs.clientinfo[i].name, p) == 0)
		{
			return i;
		}
	}
	return -1;
}

void CG_ShowResponseHead(void)
{
	Menus_OpenByName("voiceMenu");
	trap->Cvar_Set("cl_conXOffset", "72");
	cg.voiceTime = cg.time;
}

void CG_RunMenuScript(char** args)
{}

qboolean CG_DeferMenuScript(char** args)
{
	return qfalse;
}

void CG_GetTeamColor(vec4_t* color)
{
	if (cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED)
	{
		(*color)[0] = 1.0f;
		(*color)[3] = 0.25f;
		(*color)[1] = (*color)[2] = 0.0f;
	}
	else if (cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE)
	{
		(*color)[0] = (*color)[1] = 0.0f;
		(*color)[2] = 1.0f;
		(*color)[3] = 0.25f;
	}
	else
	{
		(*color)[0] = (*color)[2] = 0.0f;
		(*color)[1] = 0.17f;
		(*color)[3] = 0.25f;
	}
}

/*
===========================================================================
The datapad (2026-12-22, Jace: "port the singleplayer data pad system in full in to mp")

SP's datapad: the pages Mission, Weapons, Inventory and Force of SP's own menus (ui/datapad*.menu, loaded by ui_main.c
UI_DatapadOpen; the Moves page is all in the UI). As in SP the UI draws the menu and has the cgame draw what the page
shows in between (SP ui_main.cpp UI_DATAPAD_*, cg_main.cpp CG_DRAW_DATAPAD_*): uiImport_t CG_DrawDataPad -> the client's
CGVM_DrawDataPad -> cge.DrawDataPad. Graphics, places, colours and texts are SP's (SerenityJediEngine2027 SP).
What MP has more is shown too: its holdable items, the team force powers.
===========================================================================
*/
#define DP_TICS			14
#define DP_OBJ_X		60
#define DP_OBJ_Y		75
#define DP_OBJ_WIDTH	500
#define DP_OBJ_HEIGHT	300
#define DP_OBJ_GRAPHIC	240
#define DP_MISSION_Y	79
#define DP_WEAPON_SIDE	0		// icons on each side of the weapon

typedef struct
{
	int x, y, width, height;
	const char* file;
	qhandle_t tic;
} dpTic_t;

static dpTic_t dpForceTics[DP_TICS] = {
	{ 11, 41, 20, 10, "gfx/hud/DataPadforce_tick1" }, // Left Top
	{ 12, 45, 20, 10, "gfx/hud/DataPadforce_tick2" },
	{ 14, 49, 20, 10, "gfx/hud/DataPadforce_tick3" },
	{ 17, 52, 20, 10, "gfx/hud/DataPadforce_tick4" },
	{ 22, 55, 10, 10, "gfx/hud/DataPadforce_tick5" },
	{ 28, 57, 10, 20, "gfx/hud/DataPadforce_tick6" },
	{ 34, 59, 10, 10, "gfx/hud/DataPadforce_tick7" }, // Left bottom
	{ 46, 59, -10, 10, "gfx/hud/DataPadforce_tick7" }, // Right bottom
	{ 52, 57, -10, 20, "gfx/hud/DataPadforce_tick6" },
	{ 58, 55, -10, 10, "gfx/hud/DataPadforce_tick5" },
	{ 63, 52, -20, 10, "gfx/hud/DataPadforce_tick4" },
	{ 66, 49, -20, 10, "gfx/hud/DataPadforce_tick3" },
	{ 68, 45, -20, 10, "gfx/hud/DataPadforce_tick2" },
	{ 69, 41, -20, 10, "gfx/hud/DataPadforce_tick1" }, // Right top
};

static dpTic_t dpAmmoTics[DP_TICS] = {
	{ 12, 34, 10, 10, "gfx/hud/DataPadammo_tick7-l" }, // Bottom
	{ 13, 28, 10, 10, "gfx/hud/DataPadammo_tick6-l" },
	{ 15, 23, 10, 10, "gfx/hud/DataPadammo_tick5-l" },
	{ 19, 19, 10, 10, "gfx/hud/DataPadammo_tick4-l" },
	{ 23, 15, 10, 10, "gfx/hud/DataPadammo_tick3-l" },
	{ 29, 12, 10, 10, "gfx/hud/DataPadammo_tick2-l" },
	{ 34, 11, 10, 10, "gfx/hud/DataPadammo_tick1-l" },
	{ 47, 11, -10, 10, "gfx/hud/DataPadammo_tick1-r" },
	{ 52, 12, -10, 10, "gfx/hud/DataPadammo_tick2-r" },
	{ 58, 15, -10, 10, "gfx/hud/DataPadammo_tick3-r" },
	{ 62, 19, -10, 10, "gfx/hud/DataPadammo_tick4-r" },
	{ 66, 23, -10, 10, "gfx/hud/DataPadammo_tick5-r" },
	{ 68, 28, -10, 10, "gfx/hud/DataPadammo_tick6-r" },
	{ 69, 34, -10, 10, "gfx/hud/DataPadammo_tick7-r" },
};

static struct
{
	int levelStart; // cgs.levelStartTime they were registered at (+ 1)
	int fontSmall, fontMedium, fontSmall2;
	qhandle_t frame, innerLeft, leftFrame, innerRight, rightFrame, health, healthTic, armor1, armor2;
	qhandle_t style[SS_NUM_SABER_STYLES + 1];
	qhandle_t litOff, litOn, objCircle, forceOverlay;
	qhandle_t background[3], prongs[3]; // weapons, inventory, force
} dpMedia;

// the order SP shows them in
static const struct
{
	int weapon;
	const char* desc; // SP_INGAME_ / SPMOD_INGAME_ string
} dpWeapons[] = {
	{ WP_SABER, "SABER_DESC" },
	{ WP_BRYAR_PISTOL, "NEW_BLASTER_PISTOL_DESC" },
	{ WP_BLASTER, "BLASTER_RIFLE_DESC" },
	{ WP_DISRUPTOR, "DISRUPTOR_RIFLE_DESC" },
	{ WP_BOWCASTER, "BOWCASTER_DESC" },
	{ WP_REPEATER, "HEAVYREPEATER_DESC" },
	{ WP_Z6_ROTARY_CANNON, "Z6_ROTARY_DESC" },
	{ WP_DEMP2, "DEMP2_DESC" },
	{ WP_FLECHETTE, "FLECHETTE_DESC" },
	{ WP_CONCUSSION, "CONCUSSION_DESC" },
	{ WP_ROCKET_LAUNCHER, "MERR_SONN_DESC" },
	{ WP_THERMAL, "THERMAL_DETONATOR_DESC" },
	{ WP_TRIP_MINE, "TRIP_MINE_DESC" },
	{ WP_DET_PACK, "DET_PACK_DESC" },
	{ WP_MELEE, "MELEE_DESC" },
	{ WP_STUN_BATON, "STUN_BATON_DESC" },
	{ WP_BRYAR_OLD, "BLASTER_PISTOL_DESC" },
	{ WP_DROIDEKA, "DROIDEKA_DESC" },
	{ WP_TUSKEN_RIFLE, "TUSKEN_RIFLE_DESC" },
	{ WP_TUSKEN_STAFF, "TUSKEN_STAFF_DESC" },
	{ WP_NOGHRI_STICK, "NOGHRI_STICK_DESC" },
};

static const struct
{
	int power;
	const char* desc; // SP_INGAME_<desc>_DESC
	const char* level; // SP_INGAME_<level>_LVL1_DESC ...
} dpPowers[] = {
	{ FP_ABSORB, "FORCE_ABSORB", "FORCE_ABSORB" },
	{ FP_HEAL, "FORCE_HEAL", "FORCE_HEAL" },
	{ FP_PROTECT, "FORCE_PROTECT", "FORCE_PROTECT" },
	{ FP_TELEPATHY, "FORCE_MIND_TRICK", "FORCE_MIND_TRICK" },
	{ FP_LIGHTNING_STRIKE, "FORCE_LIGHTNINGSTRIKE", "FORCE_LIGHTNING_STRIKE" },
	{ FP_BLAST, "FORCE_BLAST", "FORCE_BLAST" },
	{ FP_BLINDING, "FORCE_BLINDING", "FORCE_BLINDING" },
	{ FP_STASIS, "FORCE_STASIS", "FORCE_STASIS" },
	{ FP_PROJECTION, "PROJECTION", "PROJECTION" },
	{ FP_LEVITATION, "FORCE_JUMP", "FORCE_JUMP" },
	{ FP_SPEED, "FORCE_SPEED", "FORCE_SPEED" },
	{ FP_PUSH, "FORCE_PUSH", "FORCE_PUSH" },
	{ FP_PULL, "FORCE_PULL", "FORCE_PULL" },
	{ FP_SABERTHROW, "FORCE_SABER_THROW", "FORCE_SABER_THROW" },
	{ FP_SABER_DEFENSE, "FORCE_SABER_DEFENSE", "FORCE_SABER_DEFENSE" },
	{ FP_SABER_OFFENSE, "FORCE_SABER_OFFENSE", "FORCE_SABER_OFFENSE" },
	{ FP_SEE, "FORCE_SENSE", "FORCE_SENSE" },
	{ FP_GRASP, "FORCE_GRASP", "FORCE_GRASP" },
	{ FP_REPULSE, "FORCE_REPULSE", "FORCE_REPULSE" },
	{ FP_DRAIN, "FORCE_DRAIN", "FORCE_DRAIN" },
	{ FP_LIGHTNING, "FORCE_LIGHTNING", "FORCE_LIGHTNING" },
	{ FP_RAGE, "FORCE_RAGE", "FORCE_RAGE" },
	{ FP_GRIP, "FORCE_GRIP", "FORCE_GRIP" },
	{ FP_DESTRUCTION, "FORCE_DESTRUCTION", "FORCE_DESTRUCTION" },
	{ FP_FEAR, "FORCE_FEAR", "FORCE_FEAR" },
	{ FP_DEADLYSIGHT, "FORCE_DEADLYSIGHT", "FORCE_DEADLYSIGHT" },
	{ FP_INSANITY, "FORCE_INSANITY", "FORCE_INSANITY" },
	{ FP_DARK_STASIS, "DARKSTASIS", "DARKSTASIS" },
	// (MP only)
	{ FP_TEAM_HEAL, NULL, NULL },
	{ FP_TEAM_FORCE, NULL, NULL },
};

static int dpWeaponSelect; // index of dpWeapons
static int dpForceSelect; // index of dpPowers
static int dpItemSelect; // HI_*

#define DP_NUM_WEAPONS	((int)ARRAY_LEN(dpWeapons))
#define DP_NUM_POWERS	((int)ARRAY_LEN(dpPowers))

static void CG_DatapadRegister(void)
{
	if (dpMedia.levelStart == cgs.levelStartTime + 1 && dpMedia.frame)
	{
		return;
	}
	memset(&dpMedia, 0, sizeof dpMedia);
	dpMedia.levelStart = cgs.levelStartTime + 1;
	dpMedia.fontSmall = trap->R_RegisterFont("ocr_a");
	dpMedia.fontMedium = trap->R_RegisterFont("ergoec");
	dpMedia.fontSmall2 = trap->R_RegisterFont("arialnb");
	dpMedia.frame = trap->R_RegisterShaderNoMip("gfx/hud/datapad2");
	dpMedia.innerLeft = trap->R_RegisterShaderNoMip("gfx/hud/hudleft_innerframe");
	dpMedia.leftFrame = trap->R_RegisterShaderNoMip("gfx/hud/hudleftframe");
	dpMedia.innerRight = trap->R_RegisterShaderNoMip("gfx/hud/hudright_innerframe");
	dpMedia.rightFrame = trap->R_RegisterShaderNoMip("gfx/hud/hudrightframe");
	dpMedia.health = trap->R_RegisterShaderNoMip("gfx/hud/Datapadhealth");
	dpMedia.healthTic = trap->R_RegisterShaderNoMip("gfx/hud/DataPadhealth_tic");
	dpMedia.armor1 = trap->R_RegisterShaderNoMip("gfx/hud/Datapadarmor1");
	dpMedia.armor2 = trap->R_RegisterShaderNoMip("gfx/hud/Datapadarmor2");
	dpMedia.style[SS_FAST] = trap->R_RegisterShader("gfx/hud/DataPadsaber_stylesfast");
	dpMedia.style[SS_MEDIUM] = trap->R_RegisterShader("gfx/hud/DataPadsaber_stylesmed");
	dpMedia.style[SS_STRONG] = trap->R_RegisterShader("gfx/hud/DataPadsaber_stylesstrong");
	dpMedia.style[SS_DESANN] = trap->R_RegisterShader("gfx/hud/DataPadsaber_stylesDesann");
	dpMedia.style[SS_TAVION] = trap->R_RegisterShader("gfx/hud/DataPadsaber_styletavion");
	dpMedia.style[SS_DUAL] = trap->R_RegisterShader("gfx/hud/DataPadsaber_stylesDuels");
	dpMedia.style[SS_STAFF] = trap->R_RegisterShader("gfx/hud/DataPadsaber_stylesStaff");
	dpMedia.style[SS_BLASTER] = dpMedia.style[SS_DESANN]; // (tinted pink, a placeholder as on SP's)
	dpMedia.litOff = trap->R_RegisterShaderNoMip("gfx/hud/message_off");
	dpMedia.litOn = trap->R_RegisterShaderNoMip("gfx/hud/message_on");
	dpMedia.objCircle = trap->R_RegisterShaderNoMip("gfx/hud/objective_circle");
	dpMedia.forceOverlay = trap->R_RegisterShader("gfx/hud/force_swirl");
	dpMedia.background[0] = trap->R_RegisterShaderNoMip("gfx/hud/background");
	dpMedia.background[1] = trap->R_RegisterShaderNoMip("gfx/hud/background_i");
	dpMedia.background[2] = trap->R_RegisterShaderNoMip("gfx/hud/background_f");
	dpMedia.prongs[0] = trap->R_RegisterShaderNoMip("gfx/hud/prong_on_w");
	dpMedia.prongs[1] = trap->R_RegisterShaderNoMip("gfx/hud/prong_on_i");
	dpMedia.prongs[2] = trap->R_RegisterShaderNoMip("gfx/hud/prong_on_f");
	for (int i = 0; i < DP_TICS; i++)
	{
		dpForceTics[i].tic = trap->R_RegisterShaderNoMip(dpForceTics[i].file);
		dpAmmoTics[i].tic = trap->R_RegisterShaderNoMip(dpAmmoTics[i].file);
	}
}

// a string by its full name; qfalse and "" if there is none
static qboolean CG_DatapadString(const char* reference, char* text, const int size)
{
	text[0] = 0;
	if (!trap->SE_GetStringTextString(reference, text, size) || text[0] == '?' && text[1] == '?')
	{
		text[0] = 0;
		return qfalse;
	}
	return text[0] ? qtrue : qfalse;
}

// a description, where SP looks for it
static void CG_DatapadDesc(const char* reference, char* text, const int size)
{
	text[0] = 0;
	if (!reference || !reference[0])
	{
		return;
	}
	if (!CG_DatapadString(va("SP_INGAME_%s", reference), text, size)
		&& !CG_DatapadString(va("SPMOD_INGAME_%s", reference), text, size)
		&& !CG_DatapadString(va("MD_%s", reference), text, size))
	{
		CG_DatapadString(reference, text, size);
	}
}

// SP cg_text.cpp CG_DisplayBoxedText: the text in lines of the box's width; the lines printed
static int CG_DatapadBoxedText(const int x, const int y, const int width, const int height, const char* text, const int font,
	const float scale, const float advance, const vec4_t color)
{
	const int font_height = trap->R_Font_HeightPixels(font, scale);
	const int font_advance = (int)(advance * (float)font_height);
	const char* read = text;
	const char* line_start = text;
	const char* best_break = text;
	int ypos = y;
	int lines = 0;

	while (*read&& ypos + font_height < y + height)
	{
		static char line[2048];
		int len = 0;

		line[0] = 0;
		read = line_start;
		while (*read)
		{
			const char* last_good = read;
			qboolean punctuation = qfalse;
			int advance_count = 0;
			const unsigned int letter = trap->R_AnyLanguage_ReadCharFromString(read, &advance_count, &punctuation);

			read += advance_count > 0 ? advance_count : 1;
			if (letter == 32 && !len)
			{
				line_start++;
				continue; // a space at the start of a line
			}
			if (len < (int)sizeof line - 3)
			{
				if (letter > 255)
				{
					line[len++] = (char)(letter >> 8);
				}
				line[len++] = (char)(letter & 0xFF);
				line[len] = 0;
			}
			if (letter == '\n')
			{
				line[len - 1] = 0;
				line_start = read;
				best_break = read;
				break;
			}
			if (trap->R_Font_StrLenPixels(line, font, scale) >= width)
			{
				if (!(letter > 255 && punctuation && !trap->R_Language_UsesSpaces()))
				{
					if (best_break <= line_start)
					{
						best_break = last_good > line_start ? last_good : read; // one word as wide as the box
					}
					len = (int)(best_break - line_start);
					line[len < (int)sizeof line ? len : (int)sizeof line - 1] = 0;
					line_start = read = best_break;
					break;
				}
			}
			if (punctuation || letter == ' ' || letter > 255 && !trap->R_Language_UsesSpaces())
			{
				best_break = read;
			}
		}
		trap->R_Font_DrawString(x, ypos, line, color, font, -1, scale);
		ypos += font_advance;
		lines++;
	}
	return lines;
}

static void CG_DatapadScaledColor(const int color, const float percent)
{
	vec4_t c = { 0 };

	memcpy(c, colorTable[color], sizeof(vec4_t));
	c[0] *= percent;
	c[1] *= percent;
	c[2] *= percent;
	trap->R_SetColor(c);
}

static void CG_DatapadTics(const dpTic_t* tics, const int x, const int y, float value, const float inc, const int color,
	const float extra)
{
	for (int i = DP_TICS - 1; i >= 0; i--)
	{
		if (extra > 0.0f)
		{
			CG_DatapadScaledColor(CT_WHITE, 0.75f + sin(cg.time * 0.005f) * (extra * 0.25f)); // supercharged
		}
		else if (value <= 0)
		{
			CG_DatapadScaledColor(CT_BLACK, 1.0f);
		}
		else
		{
			CG_DatapadScaledColor(color, value < inc ? value / inc : 1.0f);
		}
		CG_DrawPic(x + tics[i].x, y + tics[i].y, tics[i].width, tics[i].height, tics[i].tic);
		value -= inc;
	}
}

// SP cg_draw.cpp CG_DrawDataPadHUD: health and armour, force and ammo, and the datapad's frame
static void CG_DatapadHUD(void)
{
	const playerState_t* ps = &cg.snap->ps;
	const float half = ps->stats[STAT_MAX_HEALTH] > 0 ? ps->stats[STAT_MAX_HEALTH] / 2.0f : 50.0f;
	const int y = 286;
	int x = 34;

	trap->R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, dpMedia.innerLeft);
	CG_DrawPic(x, y, 80, 80, dpMedia.leftFrame);

	// armour
	float percent = ((float)ps->stats[STAT_ARMOR] - half) / half;
	if (percent < 0)
	{
		percent = 0;
	}
	CG_DatapadScaledColor(CT_HUD_GREEN, percent);
	CG_DrawPic(x, y, 80, 80, dpMedia.armor1);
	CG_DatapadScaledColor(CT_HUD_GREEN, percent > 0 ? 1.0f : (float)ps->stats[STAT_ARMOR] / half);
	CG_DrawPic(x, y, 80, 80, dpMedia.armor2);
	trap->R_SetColor(colorTable[CT_HUD_GREEN]);
	CG_DrawNumField(x + 16 + 14, y + 40 + 14, 3, ps->stats[STAT_ARMOR], 6, 12, NUM_FONT_SMALL, qfalse);

	// health
	CG_DatapadScaledColor(CT_HUD_RED, (float)ps->stats[STAT_HEALTH] / (half * 2.0f));
	CG_DrawPic(x, y, 80, 80, dpMedia.health);
	if (cg.HUDHealthFlag)
	{
		trap->R_SetColor(colorTable[CT_HUD_RED]);
		CG_DrawPic(x, y, 80, 80, dpMedia.healthTic);
	}
	trap->R_SetColor(colorTable[CT_HUD_RED]);
	CG_DrawNumField(x + 16, y + 40, 3, ps->stats[STAT_HEALTH], 6, 12, NUM_FONT_SMALL, qtrue);

	x = 526;
	trap->R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, 80, 80, dpMedia.innerRight);
	CG_DrawPic(x, y, 80, 80, dpMedia.rightFrame);

	// force
	if (ps->fd.forcePowersKnown && ps->fd.forcePowerMax > 0)
	{
		const float max = (float)ps->fd.forcePowerMax;
		const float value = (float)ps->fd.forcePower;

		CG_DatapadTics(dpForceTics, x, y, value > max ? max : value, max / DP_TICS, CT_LTGREY,
			value > max ? (value - max) / max : 0.0f);
	}

	// ammo, or the saber style
	if (ps->weapon == WP_SABER)
	{
		const int style = cg.predictedPlayerState.fd.saberDrawAnimLevel;

		if (style > SS_NONE && style <= SS_NUM_SABER_STYLES && dpMedia.style[style])
		{
			trap->R_SetColor(colorTable[style == SS_BLASTER ? CT_LTPINK : CT_WHITE]);
			CG_DrawPic(x, y, 80, 40, dpMedia.style[style]);
		}
	}
	else if (ps->weapon > WP_NONE && ps->weapon < WP_NUM_WEAPONS && ps->weapon != WP_STUN_BATON && ps->weapon != WP_MELEE)
	{
		const int index = weaponData[ps->weapon].ammoIndex;
		const int value = ps->ammo[index];

		if (index != AMMO_NONE && value >= 0 && ammoData[index].max > 0)
		{
			trap->R_SetColor(colorTable[value > 0 ? CT_HUD_ORANGE : CT_RED]);
			CG_DrawNumField(x + 29, y + 26, 3, value, 6, 12, NUM_FONT_SMALL, qfalse);
			CG_DatapadTics(dpAmmoTics, x, y, (float)value, (float)ammoData[index].max / DP_TICS, CT_WHITE, 0.0f);
		}
	}

	trap->R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x + 33, y + 41, 16, 16, dpMedia.litOff);
	CG_DrawPic(0, 0, 640, 480, dpMedia.frame);
}

// a text with the prisoners' count in it (t2_rancor): SP puts the numbers in; without them the text ends before
static void CG_DatapadObjectiveNumbers(char* text, const int size)
{
	char now[16] = { 0 }, all[16] = { 0 };
	char* p = strchr(text, '%');

	if (!p)
	{
		return;
	}
	trap->Cvar_VariableStringBuffer("ui_prisonerobj_currtotal", now, sizeof now);
	trap->Cvar_VariableStringBuffer("ui_prisonerobj_maxtotal", all, sizeof all);
	if (atoi(all) > 0)
	{
		static char full[1024];
		const int count[2] = { atoi(now), atoi(all) };
		int n = 0, k = 0;

		for (p = text; *p && n < (int)sizeof full - 16; p++)
		{
			if (*p == '%' && (p[1] == 'd' || p[1] == 'i') && k < 2)
			{
				Com_sprintf(full + n, (int)sizeof full - n, "%i", count[k++]);
				n = (int)strlen(full);
				p++;
			}
			else
			{
				full[n++] = *p;
				full[n] = 0;
			}
		}
		Q_strncpyz(text, full, size);
		return;
	}
	*p = 0;
	while (p > text && (p[-1] == ' ' || p[-1] == '(' || p[-1] == ':' || p[-1] == '['))
	{
		*--p = 0;
	}
}

extern int CG_MissionObjectiveAt(int index, char* name, int nameSize); // cg_servercmds.c: its state, -1 = no more

// SP cg_info.cpp CG_DrawDataPadObjectives
static void CG_DatapadObjectives(void)
{
	const int line_height = trap->R_Font_HeightPixels(dpMedia.fontMedium, 1.0f);
	const int graphic_size = 16;
	const int graphic_x = DP_OBJ_X - graphic_size - 8;
	const int graphic_y_offset = (line_height - graphic_size) / 2;
	qboolean graphics[4] = { qfalse, qfalse, qfalse, qfalse };
	char text[1024] = { 0 }, name[64] = { 0 };
	int lines = 0, state = 0;

	CG_DatapadString("SP_INGAME_OBJECTIVES", text, sizeof text);
	trap->R_Font_DrawString(DP_OBJ_X - 22, DP_OBJ_Y - 23, text, colorTable[CT_TITLE], dpMedia.fontMedium, -1, 1.0f);

	for (int i = 0; (state = CG_MissionObjectiveAt(i, name, sizeof name)) >= 0; i++)
	{
		if (!state)
		{
			continue;
		}
		const int y = DP_OBJ_Y + line_height * lines + line_height / 2;

		// a dot in the circle: done (failed: a red circle)
		trap->R_SetColor(colorTable[state == 3 ? CT_RED : CT_BLUE3]);
		CG_DrawPic(graphic_x, y - graphic_y_offset, graphic_size, graphic_size, dpMedia.objCircle);
		if (state == 2)
		{
			CG_DrawPic(graphic_x, y - graphic_y_offset, graphic_size, graphic_size, dpMedia.litOn);
		}
		if (!CG_DatapadString(va("OBJECTIVES_%s", name), text, sizeof text))
		{
			Q_strncpyz(text, name, sizeof text);
		}
		CG_DatapadObjectiveNumbers(text, sizeof text);
		lines += CG_DatapadBoxedText(DP_OBJ_X, DP_OBJ_Y + line_height * lines, DP_OBJ_WIDTH, DP_OBJ_HEIGHT, text,
			dpMedia.fontMedium, 1.0f, 1.0f, colorTable[CT_BLUE3]);

		// SP's pictures with some of them
		int gy = DP_MISSION_Y + line_height * lines + 8;
		trap->R_SetColor(colorTable[CT_WHITE]);
		if (!Q_stricmp(name, "T3_BOUNTY_OBJ1"))
		{
			CG_DrawPic(355, 50, DP_OBJ_GRAPHIC, DP_OBJ_GRAPHIC, trap->R_RegisterShaderNoMip("textures/system/viewscreen1"));
			graphics[3] = qtrue;
		}
		else if (!Q_stricmp(name, "DOOM_COMM_OBJ4"))
		{
			CG_DrawPic(320 - 128 / 2, gy, 128, 32, trap->R_RegisterShaderNoMip("textures/system/securitycode"));
			graphics[0] = qtrue;
		}
		else if (!Q_stricmp(name, "KEJIM_POST_OBJ3"))
		{
			CG_DrawPic(320 - 32 / 2, gy, 32, 32, trap->R_RegisterShaderNoMip("textures/system/securitycode_red"));
			graphics[1] = qtrue;
		}
		else if (!Q_stricmp(name, "KEJIM_POST_OBJ4"))
		{
			gy += graphics[1] ? 36 : 0;
			CG_DrawPic(320 - 32 / 2, gy, 32, 32, trap->R_RegisterShaderNoMip("textures/system/securitycode_green"));
			graphics[2] = qtrue;
		}
		else if (!Q_stricmp(name, "KEJIM_POST_OBJ5"))
		{
			gy += (graphics[1] ? 36 : 0) + (graphics[2] ? 36 : 0);
			CG_DrawPic(320 - 32 / 2, gy, 32, 32, trap->R_RegisterShaderNoMip("textures/system/securitycode_blue"));
			graphics[3] = qtrue;
		}
	}

	if (!lines)
	{
		static const vec4_t color = { 0.367f, 0.261f, 0.722f, 1.0f }; // CT_LTBLUE1 (menudef.h has another of that name)
		static char brief[2048];

		// the Jedi Academy maps' scripts show their objectives later on (t1_sour: at the locked door): the mission's brief
		// until then, the one SP has on its loading screen (cg_info.cpp BRIEFINGS_<map>)
		if (CG_DatapadString(va("BRIEFINGS_%s", Info_ValueForKey(CG_ConfigString(CS_SERVERINFO), "mapname")), brief, sizeof brief))
		{
			CG_DatapadBoxedText(DP_OBJ_X, DP_OBJ_Y + 4, DP_OBJ_WIDTH, 200, brief, dpMedia.fontSmall2, 1.0f, 1.2f, colorTable[CT_BLUE3]);
		}
		else if (CG_DatapadString("SP_INGAME_OBJNONE", text, sizeof text))
		{
			trap->R_Font_DrawString(DP_OBJ_X + DP_OBJ_WIDTH / 2
				- trap->R_Font_StrLenPixels(text, dpMedia.fontMedium, 1.0f) / 2, DP_OBJ_Y + DP_OBJ_HEIGHT / 4, text,
				color, dpMedia.fontMedium, -1, 1.0f);
		}
	}
}

// SP cg_weapons.cpp CG_DrawDataPadIconBackground: 0 weapons, 1 inventory, 2 force
static void CG_DatapadIconBackground(const int type)
{
	trap->R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(110, 295 + 30, 410, -60, dpMedia.background[type]); // Top half
	CG_DrawPic(110, 295 + 30 - 2, 410, 60, dpMedia.background[type]); // Bottom half
	CG_DrawPic(97 + 8, 295 - 10, 40, 80, dpMedia.prongs[type]);
	CG_DrawPic(544 - 8, 295 - 10, -40, 80, dpMedia.prongs[type]);
}

typedef qboolean(*dpOwned_t)(int index);

static qboolean CG_DatapadHasWeapon(const int index)
{
	return BG_HasWeapon(cg.snap->ps.stats, dpWeapons[index].weapon) ? qtrue : qfalse;
}

extern int CG_ForcePowerLevel(int fp, qboolean* known); // (cg_weapons.c)

// (not by its level: the snapshots carry only levitation's, sight's and speed's - the others were missing, 2026-12-22)
static qboolean CG_DatapadHasPower(const int index)
{
	const int power = dpPowers[index].power;

	return cg.snap->ps.fd.forcePowersKnown & 1 << power ? qtrue : qfalse;
}

static qboolean CG_DatapadHasItem(const int index)
{
	return index > HI_NONE && cg.snap->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << index && cgs.media.invenIcons[index] ? qtrue : qfalse;
}

static int CG_DatapadCount(const dpOwned_t owned, const int num)
{
	int count = 0;

	for (int i = 0; i < num; i++)
	{
		count += owned(i) ? 1 : 0;
	}
	return count;
}

// the next (dir 1) or previous (-1) one he has; the same one if there is no other
static int CG_DatapadStep(const dpOwned_t owned, const int num, int index, const int dir)
{
	const int original = index;

	for (int i = 0; i < num; i++)
	{
		index = (index + dir + num) % num;
		if (owned(index))
		{
			return index;
		}
	}
	return original;
}

// stays on one he has
static int CG_DatapadValid(const dpOwned_t owned, const int num, int index)
{
	if (index < 0 || index >= num)
	{
		index = 0;
	}
	return owned(index) ? index : CG_DatapadStep(owned, num, index, 1);
}

// how many icons go to the left and right of the middle one (SP: one on each side at most here)
static void CG_DatapadSides(const int count, const int side_max, int* left, int* right)
{
	if (count > 2 * side_max)
	{
		*left = *right = side_max;
	}
	else
	{
		*left = (count - 1) / 2;
		*right = count - 1 - *left;
	}
}

static qhandle_t CG_DatapadWeaponIcon(const int index)
{
	const int weapon = dpWeapons[index].weapon;

	if (weapon != WP_SABER && weapon != WP_STUN_BATON && weapon != WP_MELEE && cgs.media.weaponIcons_NA[weapon])
	{
		const int need = weaponData[weapon].energyPerShot < weaponData[weapon].altEnergyPerShot
			? weaponData[weapon].energyPerShot : weaponData[weapon].altEnergyPerShot;

		if (need > cg.snap->ps.ammo[weaponData[weapon].ammoIndex])
		{
			return cgs.media.weaponIcons_NA[weapon];
		}
	}
	return cgs.media.weaponIcons[weapon];
}

static void CG_DatapadDrawIcon(const int x, const int y, const int size, const qhandle_t icon)
{
	if (icon)
	{
		CG_DrawPic(x, y, size, size, icon);
	}
}

// SP CG_DrawDataPadWeaponSelect
static void CG_DatapadWeapons(void)
{
	const int count = CG_DatapadCount(CG_DatapadHasWeapon, DP_NUM_WEAPONS);
	char text[1024] = { 0 };
	int left = 0, right = 0;

	if (!count)
	{
		return;
	}
	dpWeaponSelect = CG_DatapadValid(CG_DatapadHasWeapon, DP_NUM_WEAPONS, dpWeaponSelect);
	CG_DatapadSides(count, DP_WEAPON_SIDE, &left, &right);

	trap->R_SetColor(colorTable[CT_WHITE]);
#if DP_WEAPON_SIDE
	if (left)
	{
		CG_DatapadDrawIcon(320 - (45 / 2 + 64 + 22), 300, 22, CG_DatapadWeaponIcon(CG_DatapadStep(CG_DatapadHasWeapon,
			DP_NUM_WEAPONS, dpWeaponSelect, -1)));
	}
	if (right)
	{
		CG_DatapadDrawIcon(320 + 45 / 2 + 64, 300, 22, CG_DatapadWeaponIcon(CG_DatapadStep(CG_DatapadHasWeapon,
			DP_NUM_WEAPONS, dpWeaponSelect, 1)));
	}
#endif
	CG_DatapadDrawIcon(320 - 45 / 2, 300 - (45 - 22) / 2 + 10, 45, CG_DatapadWeaponIcon(dpWeaponSelect));

	CG_DatapadDesc(dpWeapons[dpWeaponSelect].desc, text, sizeof text);
	if (text[0])
	{
		static const vec4_t color = { .875f, .718f, .121f, 1.0f };

		CG_DatapadBoxedText(70, 50, 500, 300, text, dpMedia.fontSmall, 0.7f, 1.5f, color);
	}
	trap->R_SetColor(NULL);
}

// SP cg_main.cpp CG_DrawDataPadInventorySelect, with MP's holdable items
static void CG_DatapadItemDesc(const int item, char* text, const int size)
{
	const char* desc = NULL;

	switch (item)
	{
	case HI_BINOCULARS:
		desc = cgs.laGogglesMap ? "LA_GOGGLES_DESC" : "NEURO_SAAV_DESC";
		break;
	case HI_MEDPAC:
	case HI_MEDPAC_BIG:
		desc = "BACTA_DESC";
		break;
	case HI_SEEKER:
		desc = "INQUISITOR_DESC";
		break;
	case HI_SENTRY_GUN:
		desc = "PORTABLE_SENTRY_DESC";
		break;
	case HI_CLOAK:
		desc = "CLOAK_DESC";
		break;
	case HI_SPHERESHIELD:
		desc = "BARRIER_DESC";
		break;
	case HI_GRAPPLE:
		desc = "GRAPPLE_DESC";
		break;
	default:
		break;
	}
	CG_DatapadDesc(desc, text, size);
	if (text[0])
	{
		return;
	}
	// MP's own items: the item's description
	for (int i = 1; i < bg_numItems; i++)
	{
		if (bg_itemlist[i].giType == IT_HOLDABLE && bg_itemlist[i].giTag == item)
		{
			if (bg_itemlist[i].description && bg_itemlist[i].description[0] == '@')
			{
				CG_DatapadString(bg_itemlist[i].description + 1, text, size);
			}
			return;
		}
	}
}

static void CG_DatapadDrawItem(const int item, const int x, const int y, const int size, const int num_x, const int num_y)
{
	trap->R_SetColor(colorTable[CT_WHITE]);
	CG_DrawPic(x, y, size, size, cgs.media.invenIcons[item]);
	trap->R_SetColor(colorTable[CT_ICON_BLUE]);
	CG_DrawNumField(num_x, num_y, 2, 1, 6, 12, NUM_FONT_SMALL, qfalse);
}

static void CG_DatapadInventory(void)
{
	static const vec4_t color = { .312f, .75f, .621f, 1.0f };
	const int count = CG_DatapadCount(CG_DatapadHasItem, HI_NUM_HOLDABLE);
	char text[1024] = { 0 };
	int left = 0, right = 0;

	if (!count)
	{
		if (CG_DatapadString("SP_INGAME_EMPTY_INV", text, sizeof text))
		{
			const int w = trap->R_Font_StrLenPixels(text, dpMedia.fontSmall, 1.0f);
			trap->R_Font_DrawString((SCREEN_WIDTH - w) / 2, 300 + 22, text, colorTable[CT_ICON_BLUE], dpMedia.fontMedium, -1, 1.0f);
		}
		return;
	}
	dpItemSelect = CG_DatapadValid(CG_DatapadHasItem, HI_NUM_HOLDABLE, dpItemSelect);
	CG_DatapadSides(count, 1, &left, &right);
	if (left)
	{
		const int x = 320 - (45 / 2 + 64 + 22);
		CG_DatapadDrawItem(CG_DatapadStep(CG_DatapadHasItem, HI_NUM_HOLDABLE, dpItemSelect, -1), x, 310, 22, x + 16, 322);
	}
	if (right)
	{
		const int x = 320 + 45 / 2 + 64;
		CG_DatapadDrawItem(CG_DatapadStep(CG_DatapadHasItem, HI_NUM_HOLDABLE, dpItemSelect, 1), x, 310, 22, x + 16, 322);
	}
	CG_DatapadDrawItem(dpItemSelect, 320 - 45 / 2, 300 - (45 - 22) / 2 + 10, 45, 320 - 45 / 2 + 33, 300);

	CG_DatapadItemDesc(dpItemSelect, text, sizeof text);
	if (text[0])
	{
		CG_DatapadBoxedText(70, 50, 500, 300, text, dpMedia.fontSmall, 0.7f, 1.5f, color);
	}
}

// (cg_updatedDataPadForcePower1 - 3: the power + 1, as SP's; CG_DatapadTrackPowers)
static qboolean CG_DatapadPowerIsNew(const int power)
{
	for (int i = 1; i <= 3; i++)
	{
		char value[16] = { 0 };

		trap->Cvar_VariableStringBuffer(va("cg_updatedDataPadForcePower%i", i), value, sizeof value);
		if (atoi(value) - 1 == power)
		{
			return qtrue;
		}
	}
	return qfalse;
}

static void CG_DatapadDrawPower(const int index, const int x, const int y, const int size)
{
	trap->R_SetColor(colorTable[CT_WHITE]);
	CG_DatapadDrawIcon(x, y, size, cgs.media.forcePowerIcons[dpPowers[index].power]);
	if (CG_DatapadPowerIsNew(dpPowers[index].power))
	{
		CG_DrawPic(x, y, size, size, dpMedia.forceOverlay);
	}
}

// SP CG_DrawDataPadForceSelect
static void CG_DatapadForce(void)
{
	const int count = CG_DatapadCount(CG_DatapadHasPower, DP_NUM_POWERS);
	char text[1024] = { 0 }, text2[1024] = { 0 };
	int left = 0, right = 0;

	if (!count)
	{
		return;
	}
	dpForceSelect = CG_DatapadValid(CG_DatapadHasPower, DP_NUM_POWERS, dpForceSelect);
	CG_DatapadSides(count, 1, &left, &right);
	if (left)
	{
		CG_DatapadDrawPower(CG_DatapadStep(CG_DatapadHasPower, DP_NUM_POWERS, dpForceSelect, -1), 320 - (45 / 2 + 64 + 22), 310, 22);
	}
	if (right)
	{
		CG_DatapadDrawPower(CG_DatapadStep(CG_DatapadHasPower, DP_NUM_POWERS, dpForceSelect, 1), 320 + 45 / 2 + 64, 310, 22);
	}
	CG_DatapadDrawPower(dpForceSelect, 320 - 45 / 2, 310 - (45 - 22) / 2, 45);

	if (dpPowers[dpForceSelect].desc)
	{
		const int level = Com_Clampi(1, 3, CG_ForcePowerLevel(dpPowers[dpForceSelect].power, NULL));

		CG_DatapadDesc(va("%s_DESC", dpPowers[dpForceSelect].desc), text, sizeof text);
		CG_DatapadDesc(va("%s_LVL%i_DESC", dpPowers[dpForceSelect].level, level), text2, sizeof text2);
	}
	else
	{
		CG_DatapadString(dpPowers[dpForceSelect].power == FP_TEAM_HEAL ? "MENUS_TEAM_HEAL" : "MENUS_TEAM_ENERGIZE", text, sizeof text);
	}
	if (text[0])
	{
		static char full[2048];

		Com_sprintf(full, sizeof full, "%s%s", text, text2);
		CG_DatapadBoxedText(40, 60, 560, 300, full, dpMedia.fontSmall2, 1.0f, 1.5f, colorTable[CT_ICON_BLUE]);
	}
}

// the UI draws a datapad page: 0 mission, 1 weapons, 2 inventory, 3 force
void CG_DrawDataPad(const int page)
{
	if (!cg.snap)
	{
		return;
	}
	CG_DatapadRegister();
	CG_DatapadHUD();
	switch (page)
	{
	case 0:
		CG_DatapadObjectives();
		break;
	case 1:
		CG_DatapadIconBackground(0);
		CG_DatapadWeapons();
		break;
	case 2:
		CG_DatapadIconBackground(1);
		CG_DatapadInventory();
		break;
	case 3:
		CG_DatapadIconBackground(2);
		CG_DatapadForce();
		break;
	default:
		break;
	}
	trap->R_SetColor(NULL);
}

// the datapad opens (cg_servercmds.c CG_MissionObjectives_f): on the weapon and item in use, on a new force power
void CG_DatapadOpened(void)
{
	char value[16] = { 0 };

	if (!cg.snap)
	{
		return;
	}
	for (int i = 0; i < DP_NUM_WEAPONS; i++)
	{
		if (dpWeapons[i].weapon == cg.snap->ps.weapon)
		{
			dpWeaponSelect = i;
			break;
		}
	}
	if (cg.itemSelect > HI_NONE && cg.itemSelect < HI_NUM_HOLDABLE)
	{
		dpItemSelect = cg.itemSelect;
	}
	trap->Cvar_VariableStringBuffer("cg_updatedDataPadForcePower1", value, sizeof value);
	for (int i = 0; i < DP_NUM_POWERS; i++)
	{
		if (atoi(value) - 1 == dpPowers[i].power)
		{
			dpForceSelect = i;
			break;
		}
	}
}

// the menus' arrows (SP's console commands dpweapnext ...)
static void CG_DatapadCommand(const dpOwned_t owned, const int num, int* select, const int dir)
{
	if (cg.snap)
	{
		*select = CG_DatapadStep(owned, num, CG_DatapadValid(owned, num, *select), dir);
	}
}

void CG_DPNextWeapon_f(void) { CG_DatapadCommand(CG_DatapadHasWeapon, DP_NUM_WEAPONS, &dpWeaponSelect, 1); }
void CG_DPPrevWeapon_f(void) { CG_DatapadCommand(CG_DatapadHasWeapon, DP_NUM_WEAPONS, &dpWeaponSelect, -1); }
void CG_DPNextInventory_f(void) { CG_DatapadCommand(CG_DatapadHasItem, HI_NUM_HOLDABLE, &dpItemSelect, 1); }
void CG_DPPrevInventory_f(void) { CG_DatapadCommand(CG_DatapadHasItem, HI_NUM_HOLDABLE, &dpItemSelect, -1); }
void CG_DPNextForcePower_f(void) { CG_DatapadCommand(CG_DatapadHasPower, DP_NUM_POWERS, &dpForceSelect, 1); }
void CG_DPPrevForcePower_f(void) { CG_DatapadCommand(CG_DatapadHasPower, DP_NUM_POWERS, &dpForceSelect, -1); }

void CG_DatapadClearNews(void)
{
	for (int i = 1; i <= 3; i++)
	{
		trap->Cvar_Set(va("cg_updatedDataPadForcePower%i", i), "0");
	}
}

// every frame of a mission: a force power he got, or a higher level of one, is news for the datapad as in SP (there the
// scripts' SET_FORCE_* set the same cvars): the notice at the top, the datapad opens on it, a swirl over its icon. What he
// has in his first seconds on a map is no news. qtrue: there is one
qboolean CG_DatapadTrackPowers(void)
{
	static int levels[NUM_FORCE_POWERS];
	static int start, client = -1, map = -1;
	const playerState_t* ps = cg.snap ? &cg.snap->ps : NULL;
	qboolean news = qfalse, known = qfalse;

	if (!ps || cgs.gametype != GT_SINGLE_PLAYER)
	{
		map = -1;
		return qfalse;
	}
	if (map != cgs.levelStartTime || client != ps->clientNum || cg.time < start || ps->clientNum != cg.clientNum)
	{
		map = cgs.levelStartTime;
		client = ps->clientNum;
		start = cg.time;
		memset(levels, 0, sizeof levels);
		CG_DatapadClearNews();
	}
	CG_ForcePowerLevel(FP_LEVITATION, &known);
	if (!known || ps->stats[STAT_HEALTH] <= 0 || ps->pm_type == PM_SPECTATOR || ps->persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		start = cg.time; // (he starts anew when he is in the game)
		return qfalse;
	}
	for (int i = 0; i < DP_NUM_POWERS; i++)
	{
		const int power = dpPowers[i].power;
		const int level = ps->fd.forcePowersKnown & 1 << power ? CG_ForcePowerLevel(power, NULL) : 0;

		if (cg.time - start > 8000 && level > levels[power] && !CG_DatapadPowerIsNew(power))
		{
			for (int k = 1; k <= 3; k++)
			{
				char value[16] = { 0 };

				trap->Cvar_VariableStringBuffer(va("cg_updatedDataPadForcePower%i", k), value, sizeof value);
				if (!atoi(value))
				{
					trap->Cvar_Set(va("cg_updatedDataPadForcePower%i", k), va("%i", power + 1));
					news = qtrue;
					break;
				}
			}
		}
		if (level > levels[power]) // (the most he had: a power that comes back is no news)
		{
			levels[power] = level;
		}
	}
	return news;
}