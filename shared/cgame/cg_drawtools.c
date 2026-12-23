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
#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"

/*
================
CG_DrawSides

Coords are virtual 640x480
================
*/
static void CG_DrawSides(const float x, const float y, const float w, const float h, const float size)
{
#else
// cg_drawtools.c -- helper functions called by cg_draw, cg_scoreboard, cg_info, etc
#include "cgame/cg_local.h"
#include "qcommon/q_shared.h"

/*
=================
CG_GetColorForHealth
=================
*/
void CG_GetColorForHealth(int health, const int armor, vec4_t hcolor)
{
	// calculate the total points of damage that can
	// be sustained at the current health / armor level
	if (health <= 0)
	{
		VectorClear(hcolor); // black
		hcolor[3] = 1;
		return;
	}
	int count = armor;
	const int max = health * ARMOR_PROTECTION / (1.0 - ARMOR_PROTECTION);
	if (max < count)
	{
		count = max;
	}
	health += count;

	// set the color based on health
	hcolor[0] = 1.0;
	hcolor[3] = 1.0;
	if (health >= 100)
	{
		hcolor[2] = 1.0;
	}
	else if (health < 66)
	{
		hcolor[2] = 0;
	}
	else
	{
		hcolor[2] = ((double)health - 66) / 33.0;
	}

	if (health > 60)
	{
		hcolor[1] = 1.0;
	}
	else if (health < 30)
	{
		hcolor[1] = 0;
	}
	else
	{
		hcolor[1] = ((double)health - 30) / 30.0;
	}
}

/*
================
CG_DrawSides

Coords are virtual 640x480
================
*/
void CG_DrawSides(const float x, const float y, const float w, const float h, float size)
{
	size *= cgs.screenXScale;
#endif
	//size *= cgs.screenXScale;
	cgi_R_DrawStretchPic(x, y, size, h, 0, 0, 0, 0, cgs.media.whiteShader);
	cgi_R_DrawStretchPic(x + w - size, y, size, h, 0, 0, 0, 0, cgs.media.whiteShader);
}

#ifdef SP_GAME
static void CG_DrawTopBottom(const float x, const float y, const float w, const float h, const float size)
{
#else
void CG_DrawTopBottom(const float x, const float y, const float w, const float h, float size)
{
	size *= cgs.screenYScale;
#endif
	//size *= cgs.screenYScale;
	cgi_R_DrawStretchPic(x, y, w, size, 0, 0, 0, 0, cgs.media.whiteShader);
	cgi_R_DrawStretchPic(x, y + h - size, w, size, 0, 0, 0, 0, cgs.media.whiteShader);
}

/*
================
CG_DrawRect

Coordinates are 640*480 virtual values
=================
*/
void CG_DrawRect(const float x, const float y, const float width, const float height, const float size,
	const float* color)
{
	cgi_R_SetColor(color);

	CG_DrawTopBottom(x, y, width, height, size);
#ifdef SP_GAME
	CG_DrawSides(x, y, width, height, size);
#else
	// the sides only between the top and bottom lines: the corners were drawn twice, so see-through boxes had darker
	// corners (2026-11-16, fix from Jedi Knight Galaxies)
	CG_DrawSides(x, y + size * cgs.screenYScale, width, height - 2 * size * cgs.screenYScale, size);
#endif

	cgi_R_SetColor(NULL);
}

/*
================
CG_FillRect

Coordinates are 640*480 virtual values
=================
*/
void CG_FillRect(const float x, const float y, const float width, const float height, const float* color)
{
	cgi_R_SetColor(color);
	cgi_R_DrawStretchPic(x, y, width, height, 0, 0, 0, 0, cgs.media.whiteShader);
	cgi_R_SetColor(NULL);
}

#ifdef SP_GAME
/*
================
CG_Scissor

Coordinates are 640*480 virtual values
=================
*/
void CG_Scissor(const float x, const float y, const float width, const float height)
{
	cgi_R_Scissor(x, y, width, height);
}
#endif

/*
================
CG_DrawPic

Coordinates are 640*480 virtual values
A width of 0 will draw with the original image width
=================
*/
void CG_DrawPic(const float x, const float y, const float width, const float height, const qhandle_t hShader)
{
	cgi_R_DrawStretchPic(x, y, width, height, 0, 0, 1, 1, hShader);
}

#ifdef SP_GAME
/*
================
CG_DrawPic2

Coordinates are 640*480 virtual values
A width of 0 will draw with the original image width
Can also specify the exact texture coordinates
=================
*/
void CG_DrawPic2(const float x, const float y, const float width, const float height, const float s1, const float t1,
	const float s2, const float t2, const qhandle_t hShader)
{
	cgi_R_DrawStretchPic(x, y, width, height, s1, t1, s2, t2, hShader);
}

/*
================
CG_DrawRotatePic

Coordinates are 640*480 virtual values
A width of 0 will draw with the original image width
rotates around the upper right corner of the passed in point
=================
*/
void CG_DrawRotatePic(const float x, const float y, const float width, const float height, const float angle,
	const qhandle_t hShader,
	const float aspectCorrection)
{
	cgi_R_DrawRotatePic(x, y, width, height, 0, 0, 1, 1, angle, hShader, aspectCorrection);
}

/*
================
CG_DrawRotatePic2

Coordinates are 640*480 virtual values
A width of 0 will draw with the original image width
Actually rotates around the center point of the passed in coordinates
=================
*/
void CG_DrawRotatePic2(const float x, const float y, const float width, const float height, const float angle,
	const qhandle_t hShader,
	const float aspectCorrection)
{
	cgi_R_DrawRotatePic2(x, y, width, height, 0, 0, 1, 1, angle, hShader, aspectCorrection);
}
#else
/*
================
CG_DrawRotatePic

Coordinates are 640*480 virtual values
A width of 0 will draw with the original image width
rotates around the upper right corner of the passed in point
=================
*/
void CG_DrawRotatePic(const float x, const float y, const float width, const float height, const float angle,
	const qhandle_t hShader)
{
	trap->R_DrawRotatePic(x, y, width, height, 0, 0, 1, 1, angle, hShader);
}

/*
================
CG_DrawRotatePic2

Coordinates are 640*480 virtual values
A width of 0 will draw with the original image width
Actually rotates around the center point of the passed in coordinates
=================
*/
void CG_DrawRotatePic2(const float x, const float y, const float width, const float height, const float angle,
	const qhandle_t hShader)
{
	trap->R_DrawRotatePic2(x, y, width, height, 0, 0, 1, 1, angle, hShader);
}
#endif

/*
===============
CG_DrawChar

Coordinates and size in 640*480 virtual screen size
===============
*/
static void CG_DrawChar(const int x, const int y, const int width, const int height, int ch)
{
	ch &= 255;

	if (ch == ' ')
	{
		return;
	}

	const float ax = x;
	const float ay = y;
	const float aw = width;
	const float ah = height;

	const int row = ch >> 4;
	const int col = ch & 15;
	/*
		frow = row*0.0625;
		fcol = col*0.0625;
		size = 0.0625;

		cgi_R_DrawStretchPic( ax, ay, aw, ah,
						   fcol, frow,
						   fcol + size, frow + size,
						   cgs.media.charsetShader );
	*/

	const float frow = row * 0.0625;
	const float fcol = col * 0.0625;
#ifdef SP_GAME
	constexpr float size = 0.03125;
	constexpr float size2 = 0.0625;
#else
	const float size = 0.03125;
	const float size2 = 0.0625;
#endif

	cgi_R_DrawStretchPic(ax, ay, aw, ah, fcol, frow, fcol + size, frow + size2,
		cgs.media.charsetShader);
}

/*
==================
CG_DrawStringExt

Draws a multi-colored string with a drop shadow, optionally forcing
to a fixed color.

Coordinates are at 640 by 480 virtual resolution
==================
*/
#ifdef SP_GAME
void CG_DrawStringExt(const int x, const int y, const char* string, const float* setColor,
	const qboolean forceColor, const qboolean shadow,
	const int charWidth, const int charHeight)
{
	// SAFETY: prevent NULL dereference (fixes C6011)
	if (string == NULL || setColor == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "CG_DrawStringExt: NULL string or setColor\n");
		return;
	}

	vec4_t color = { 0,0,0,0 };
	const char* s = nullptr;
	int xx = 0;

	// draw the drop shadow
	if (shadow == qtrue)
	{
		color[0] = 0.0f;
		color[1] = 0.0f;
		color[2] = 0.0f;
#else
#include "ui/menudef.h"	// for "ITEM_TEXTSTYLE_SHADOWED"

void CG_DrawStringExt(const int x, const int y, const char* string, const float* setColor,
	const qboolean forceColor, const qboolean shadow,
	const int charWidth, const int charHeight, int maxChars)
{
	// Safety guard: prevents analyzer warning + avoids theoretical NULL deref
	if (!string) {
		return;
	}

	if (trap->R_Language_IsAsian())
	{
		// hack-a-doodle-do (post-release quick fix code)...
		vec4_t color = { 0 };
		memcpy(color, setColor, sizeof color); // de-const it

		CG_Text_Paint(
			x, y,
			1.0f,                 // scale
			color,                // vec4_t color
			string,               // const char *text
			0.0f,                 // adjust
			0,                    // limit
			shadow ? ITEM_TEXTSTYLE_SHADOWED : 0,
			FONT_MEDIUM
		);
	}
	else
	{
		vec4_t color = { 0 };
		const char* s = NULL;
		int xx = 0;

		// draw the drop shadow
		if (shadow)
		{
			color[0] = color[1] = color[2] = 0;
#endif
		color[3] = setColor[3];

		cgi_R_SetColor(color);

		s = string;
		xx = x;

		while (*s)
		{
			if (Q_IsColorString(s))
			{
				s += 2;
				continue;
			}

			CG_DrawChar(xx + 2, y + 2, charWidth, charHeight, *s);
			xx += charWidth;
			s++;
		}
	}

	// draw the colored text
	s = string;
	xx = x;

	cgi_R_SetColor(setColor);

	while (*s)
	{
		if (Q_IsColorString(s))
		{
#ifdef SP_GAME
			if (forceColor == qfalse)
			{
				memcpy(color, g_color_table[ColorIndex(*(s + 1))], sizeof(color));
#else
				if (!forceColor)
				{
					memcpy(color, g_color_table[ColorIndex(*(s + 1))], sizeof color);
#endif
				color[3] = setColor[3];
				cgi_R_SetColor(color);
			}

			s += 2;
			continue;
		}

		CG_DrawChar(xx, y, charWidth, charHeight, *s);
		xx += charWidth;
		s++;
	}

	cgi_R_SetColor(NULL);
}
#ifndef SP_GAME
}

void CG_DrawBigString(const int x, const int y, const char* s, const float alpha)
{
	float color[4] = { 0 };

	color[0] = color[1] = color[2] = 1.0;
	color[3] = alpha;
	CG_DrawStringExt(x, y, s, color, qfalse, qtrue, BIGCHAR_WIDTH, BIGCHAR_HEIGHT, 0);
}

void CG_DrawSmallString(const int x, const int y, const char* s, const float alpha)
{
	float color[4] = { 0 };

	color[0] = color[1] = color[2] = 1.0;
	color[3] = alpha;
	CG_DrawStringExt(x, y, s, color, qfalse, qfalse, SMALLCHAR_WIDTH, SMALLCHAR_HEIGHT, 0);
}
#endif

void CG_DrawSmallStringColor(const int x, const int y, const char* s, vec4_t color)
{
#ifdef SP_GAME
	CG_DrawStringExt(x, y, s, color, qtrue, qfalse, SMALLCHAR_WIDTH, SMALLCHAR_HEIGHT);
#else
	CG_DrawStringExt(x, y, s, color, qtrue, qfalse, MINUTE_WIDTH, MINUTE_HEIGHT, 0);
#endif
}

void CG_DrawBigStringColor(const int x, const int y, const char* s, vec4_t color)
{
#ifdef SP_GAME
	CG_DrawStringExt(x, y, s, color, qtrue, qtrue, MINUTE_WIDTH, MINUTE_HEIGHT);
#else
	CG_DrawStringExt(x, y, s, color, qtrue, qtrue, BIGCHAR_WIDTH, BIGCHAR_HEIGHT, 0);
#endif
}

/*
=================
CG_DrawStrlen

Returns character count, skiping color escape codes
=================
*/
int CG_DrawStrlen(const char* str)
{
	const char* s = str;
	int count = 0;

	while (*s)
	{
		if (Q_IsColorString(s))
		{
			s += 2;
		}
		else
		{
			count++;
			s++;
		}
	}

	return count;
}

/*
=============
CG_TileClearBox

This repeats a 64*64 tile graphic to fill the screen around a sized down
refresh window.
=============
*/
static void CG_TileClearBox(const int x, const int y, const int w, const int h, const qhandle_t hShader)
{
	const float s1 = x / 64.0;
	const float t1 = y / 64.0;
	const float s2 = ((double)(x) + w) / 64.0;
	const float t2 = ((double)(y) + h) / 64.0;
	cgi_R_DrawStretchPic(x, y, w, h, s1, t1, s2, t2, hShader);
}

/*
==============
CG_TileClear

Clear around a sized down screen
==============
*/
#ifdef SP_GAME
void CG_TileClear()
{
#else
void CG_TileClear(void)
{
#endif
	const int w = cgs.glconfig.vidWidth;
	const int h = cgs.glconfig.vidHeight;

	if (cg.refdef.x == 0 && cg.refdef.y == 0 &&
		cg.refdef.width == w && cg.refdef.height == h)
	{
		return; // full screen rendering
	}

	const int top = cg.refdef.y;
	const int bottom = top + cg.refdef.height - 1;
	const int left = cg.refdef.x;
	const int right = left + cg.refdef.width - 1;

	// clear above view screen
	CG_TileClearBox(0, 0, w, top, cgs.media.backTileShader);

	// clear below view screen
	CG_TileClearBox(0, bottom, w, h - bottom, cgs.media.backTileShader);

	// clear left of view screen
	CG_TileClearBox(0, top, left, bottom - top + 1, cgs.media.backTileShader);

	// clear right of view screen
	CG_TileClearBox(right, top, w - right, bottom - top + 1, cgs.media.backTileShader);
}

/*
================
CG_FadeColor
================
*/
float* CG_FadeColor(const int startMsec, const int totalMsec)
{
	static vec4_t color;

	if (startMsec == 0)
	{
		return NULL;
	}

	const int t = cg.time - startMsec;

	if (t >= totalMsec)
	{
		return NULL;
	}

#ifndef SP_GAME
	// this color shouldn't be visible yet
	if (t < 0)
	{
		return NULL;
	}
#endif

	// fade out
	if (totalMsec - t < FADE_TIME)
	{
		color[3] = ((double)(totalMsec) - t) * 1.0 / FADE_TIME;
	}
	else
	{
		color[3] = 1.0;
	}
	color[0] = color[1] = color[2] = 1;

	return color;
}

#ifndef SP_GAME
/*
=================
CG_ColorForHealth
=================
*/
static void CG_ColorForGivenHealth(vec4_t hcolor, const int health)
{
	// set the color based on health
	hcolor[0] = 1.0;
	if (health >= 100)
	{
		hcolor[2] = 1.0;
	}
	else if (health < 66)
	{
		hcolor[2] = 0;
	}
	else
	{
		hcolor[2] = ((double)health - 66) / 33.0;
	}

	if (health > 60)
	{
		hcolor[1] = 1.0;
	}
	else if (health < 30)
	{
		hcolor[1] = 0;
	}
	else
	{
		hcolor[1] = ((double)health - 30) / 30.0;
	}
}

/*
=================
CG_ColorForHealth
=================
*/
void CG_ColorForHealth(vec4_t hcolor)
{
	// calculate the total points of damage that can
	// be sustained at the current health / armor level
	int health = cg.snap->ps.stats[STAT_HEALTH];

	if (health <= 0)
	{
		VectorClear(hcolor); // black
		hcolor[3] = 1;
		return;
	}

	int count = cg.snap->ps.stats[STAT_ARMOR];
	const int max = health * ARMOR_PROTECTION / (1.0 - ARMOR_PROTECTION);
	if (max < count)
	{
		count = max;
	}
	health += count;

	hcolor[3] = 1.0;
	CG_ColorForGivenHealth(hcolor, health);
}
#endif

/*
==============
CG_DrawNumField

Take x,y positions as if 640 x 480 and scales them to the proper resolution

==============
*/
void CG_DrawNumField(int x, const int y, int width, int value, const int charWidth, const int charHeight,
	const int style, const qboolean zeroFill)
{
	char num[16] = { 0 };
	int frame = 0;
	int xWidth = 0;

	if (width < 1)
	{
		return;
	}

	// draw number string
	if (width > 5)
	{
		width = 5;
	}

	switch (width)
	{
	case 1:
		value = value > 9 ? 9 : value;
		value = value < 0 ? 0 : value;
		break;
	case 2:
		value = value > 99 ? 99 : value;
		value = value < -9 ? -9 : value;
		break;
	case 3:
		value = value > 999 ? 999 : value;
		value = value < -99 ? -99 : value;
		break;
	case 4:
		value = value > 9999 ? 9999 : value;
		value = value < -999 ? -999 : value;
		break;
	default:;
	}

	Com_sprintf(num, sizeof num, "%i", value);
	int l = strlen(num);
	if (l > width)
		l = width;

	// FIXME: Might need to do something different for the chunky font??
	switch (style)
	{
	case NUM_FONT_SMALL:
		xWidth = charWidth;
		break;
	case NUM_FONT_CHUNKY:
		xWidth = charWidth / 1.2f + 2;
		break;
	default:
	case NUM_FONT_BIG:
		xWidth = charWidth / 2 + 7; //(charWidth/6);
		break;
	}

	if (zeroFill)
	{
		for (int i = 0; i < width - l; i++)
		{
			switch (style)
			{
			case NUM_FONT_SMALL:
				CG_DrawPic(x, y, charWidth, charHeight, cgs.media.smallnumberShaders[0]);
				break;
			case NUM_FONT_CHUNKY:
				CG_DrawPic(x, y, charWidth, charHeight, cgs.media.chunkyNumberShaders[0]);
				break;
			default:
			case NUM_FONT_BIG:
				CG_DrawPic(x, y, charWidth, charHeight, cgs.media.numberShaders[0]);
				break;
			}
			x += 2 + xWidth;
		}
	}
	else
	{
		x += 2 + xWidth * (width - l);
	}

	char* ptr = num;
	while (*ptr && l)
	{
		if (*ptr == '-')
			frame = STAT_MINUS;
		else
			frame = *ptr - '0';

		switch (style)
		{
		case NUM_FONT_SMALL:
			CG_DrawPic(x, y, charWidth, charHeight, cgs.media.smallnumberShaders[frame]);
			x++; // For a one line gap
			break;
		case NUM_FONT_CHUNKY:
			CG_DrawPic(x, y, charWidth, charHeight, cgs.media.chunkyNumberShaders[frame]);
			break;
		default:
		case NUM_FONT_BIG:
			CG_DrawPic(x, y, charWidth, charHeight, cgs.media.numberShaders[frame]);
			break;
		}

		x += xWidth;
		ptr++;
		l--;
	}
}

#ifdef SP_GAME
/*
=================
CG_DrawProportionalString
=================
*/
void CG_DrawProportionalString(int x, const int y, const char* str, int style, vec4_t color)
{
	//assert(!style);//call this directly if you need style (OR it into the font handle)
	cgi_R_Font_DrawString(x, y, str, color, cgs.media.qhFontMedium, -1, 1.0f);
}
#else
#include "ui/ui_shared.h"	// for some text style junk

void CG_DrawProportionalString(int x, const int y, const char* str, const int style, vec4_t color)
{
	// having all these different style defines (1 for UI, one for CG, and now one for the re->font stuff)
	//	is dumb, but for now...
	//
	int iStyle = 0;
	const int i_menu_font = style & UI_SMALLFONT ? FONT_SMALL : FONT_MEDIUM;

	switch (style & (UI_LEFT | UI_CENTER | UI_RIGHT))
	{
	default:
	case UI_LEFT:
	{
		// nada...
	}
	break;

	case UI_CENTER:
	{
		x -= CG_Text_Width(str, 1.0, i_menu_font) / 2;
	}
	break;

	case UI_RIGHT:
	{
		x -= CG_Text_Width(str, 1.0, i_menu_font) / 2;
	}
	break;
	}

	if (style & UI_DROPSHADOW)
	{
		iStyle = ITEM_TEXTSTYLE_SHADOWED;
	}
	else if (style & (UI_BLINK | UI_PULSE))
	{
		iStyle = ITEM_TEXTSTYLE_BLINK;
	}

	CG_Text_Paint(x, y, 1.0, color, str, 0, 0, iStyle, i_menu_font);
}

void CG_DrawSmallProportionalString(int x, const int y, const char* str, const int style, vec4_t color)
{
	// having all these different style defines (1 for UI, one for CG, and now one for the re->font stuff)
	//	is dumb, but for now...
	//
	int iStyle = 0;
	const int i_menu_font = style & UI_SMALLFONT ? FONT_SMALL : FONT_SMALL;

	switch (style & (UI_LEFT | UI_CENTER | UI_RIGHT))
	{
	default:
	case UI_LEFT:
	{
		// nada...
	}
	break;

	case UI_CENTER:
	{
		x -= CG_Text_Width(str, 1.0, i_menu_font) / 2;
	}
	break;

	case UI_RIGHT:
	{
		x -= CG_Text_Width(str, 1.0, i_menu_font) / 2;
	}
	break;
	}

	if (style & UI_DROPSHADOW)
	{
		iStyle = ITEM_TEXTSTYLE_SHADOWED;
	}
	else if (style & (UI_BLINK | UI_PULSE))
	{
		iStyle = ITEM_TEXTSTYLE_BLINK;
	}

	CG_Text_Paint(x, y, 0.5, color, str, 0, 0, iStyle, i_menu_font);
}

void UI_DrawProportionalString(int x, const int y, const char* str, const int style, vec4_t color, int font)
{
	// having all these different style defines (1 for UI, one for CG, and now one for the re->font stuff)
	//	is dumb, but for now...
	//
	int iStyle = 0;
	const int i_menu_font = style & UI_SMALLFONT ? FONT_SMALL : FONT_SMALL2;

	switch (style & (UI_LEFT | UI_CENTER | UI_RIGHT))
	{
	default:
	case UI_LEFT:
	{
		// nada...
	}
	break;

	case UI_CENTER:
	{
		x -= CG_Text_Width(str, 0.5f, i_menu_font) / 2;
	}
	break;

	case UI_RIGHT:
	{
		x -= CG_Text_Width(str, 0.5f, i_menu_font);
	}
	break;
	}

	if (style & UI_DROPSHADOW)
	{
		iStyle = ITEM_TEXTSTYLE_SHADOWED;
	}
	else if (style & (UI_BLINK | UI_PULSE))
	{
		iStyle = ITEM_TEXTSTYLE_BLINK;
	}

	CG_Text_Paint(x, y, 0.5, color, str, 0, 0, iStyle, i_menu_font);
}

void CG_DrawScaledProportionalString(int x, const int y, const char* str, const int style, vec4_t color,
	const float scale)
{
	// having all these different style defines (1 for UI, one for CG, and now one for the re->font stuff)
	//	is dumb, but for now...
	//
	int iStyle = 0;

	switch (style & (UI_LEFT | UI_CENTER | UI_RIGHT))
	{
	default:
	case UI_LEFT:
	{
		// nada...
	}
	break;

	case UI_CENTER:
	{
		x -= CG_Text_Width(str, scale, FONT_MEDIUM) / 2;
	}
	break;

	case UI_RIGHT:
	{
		x -= CG_Text_Width(str, scale, FONT_MEDIUM) / 2;
	}
	break;
	}

	if (style & UI_DROPSHADOW)
	{
		iStyle = ITEM_TEXTSTYLE_SHADOWED;
	}
	else if (style & (UI_BLINK | UI_PULSE))
	{
		iStyle = ITEM_TEXTSTYLE_BLINK;
	}

	CG_Text_Paint(x, y, scale, color, str, 0, 0, iStyle, FONT_MEDIUM);
}
#endif
