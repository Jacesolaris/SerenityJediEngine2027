/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015,MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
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

// Missions: the closing credits of a campaign, as SP's (code/cgame/cg_credits.cpp, here in C): the text CREDITS_RAVEN
// of strings/<language>/credits.str - title cards that fade in and out one after the other, then lines that scroll up
// the screen, over the last shot of the last map. The server starts them with the command "mcredits" when a mission
// script sets SET_CLOSINGCREDITS (g_target.c G_MissionCampaignEnd). When they are over the client leaves for the main
// menu, as SP does.
//
// The text: lines, a line "(#CARD)", "(#TITLE)", "(#LINE)" or "(#DOTENTRY)" says what the lines after it are:
//   card      <title>;<name>;<name>...   a card of its own, the names sorted by surname
//   title     a heading in the scroll, in capitals, a blank line before and after it
//   line      a line in the scroll as it is
//   dot entry <what>;<name>;<name>...    "what" at the left, the names at the right, one a line

#include "cg_local.h"
#include "ui/ui_shared.h"

extern displayContextDef_t cgDC;

#define CARD_FADESECONDS		1.0f	// a card's fade up time, also its fade down time
#define CARD_SUSTAINSECONDS		2.0f	// hold time before the fade down
#define LINE_SECONDSTOSCROLLUP	15.0f	// how long one line takes to scroll up the screen
#define CARD_MILLISECONDS		((int)((CARD_FADESECONDS + CARD_SUSTAINSECONDS + CARD_FADESECONDS) * 1000.0f))

#define MAX_LINE_BYTES			2048
#define CREDITS_TEXT_BYTES		65536	// (MD's credits.str: 7 KB)
#define CREDITS_MAX_ITEMS		1024	// cards, and lines of the scroll
#define CREDITS_MAX_NAMES		2048
#define CREDITS_HOST_WAIT		5000	// the host leaves when the guests have left, at the latest this long after his credits

typedef struct
{
	const char* text; // (in creditPool)
	int pixels; // its width, -1: not measured yet
} creditString_t;

typedef struct
{
	creditString_t text; // a card's title / what a line says (at its left if it has names)
	int firstName, numNames; // creditNames[]
	int line; // (scroll) its line number
	qboolean gone; // (scroll) left the screen at the top
} creditItem_t;

static struct
{
	qboolean active;
	int startTime; // of the cards: one after the other, CARD_MILLISECONDS each, then the scroll (the same moments on
	               // every client, whatever its frame rate: they all leave together at the end)
	int endTime; // when the last of it was gone (0: not yet)
	int nextCard, linesLeft;
	qhandle_t font;
	float scale;
	vec4_t color;
} credits;

static creditItem_t creditCards[CREDITS_MAX_ITEMS], creditLines[CREDITS_MAX_ITEMS];
static int numCreditCards, numCreditLines;
static creditString_t creditNames[CREDITS_MAX_NAMES];
static int numCreditNames;
static char creditPool[CREDITS_TEXT_BYTES * 2];
static int creditPoolUsed;

static const char* Credits_Keep(const char* text)
{
	const int len = (int)strlen(text) + 1;

	if (creditPoolUsed + len > (int)sizeof creditPool)
	{
		return "";
	}
	char* kept = creditPool + creditPoolUsed;
	memcpy(kept, text, len);
	creditPoolUsed += len;
	return kept;
}

static int Credits_Pixels(creditString_t* string)
{
	if (string->pixels == -1)
	{
		string->pixels = (int)trap->R_Font_StrLenPixels(string->text, credits.font, credits.scale);
	}
	return string->pixels;
}

static const char* Credits_Capitalize(const char* text)
{
	static char temp[MAX_LINE_BYTES];

	Q_strncpyz(temp, text, sizeof temp);
	Q_strupr(temp); // (titles in capitals)
	return temp;
}

// cope with hyphenated names and initials...
static qboolean Credits_SpaceForCaps(const unsigned char c)
{
	return isspace(c) || c == '-' || c == '.' || c == '(' || c == ')' || c == '\'' ? qtrue : qfalse;
}

static const char* Credits_UpperCaseFirstLettersOnly(const char* text)
{
	static char temp[MAX_LINE_BYTES];

	Q_strncpyz(temp, text, sizeof temp);
	Q_strlwr(temp);

	char* p = temp;
	while (*p)
	{
		while (*p && Credits_SpaceForCaps(*p)) p++;
		if (*p)
		{
			*p = toupper((unsigned char)*p);
			while (*p && !Credits_SpaceForCaps(*p)) p++;
		}
	}

	// now restore any weird stuff...
	p = strstr(temp, " Mc"); // eg "Mcfarrell" should be "McFarrell"
	if (p && isalpha((unsigned char)p[3]))
	{
		p[3] = toupper((unsigned char)p[3]);
	}
	p = strstr(temp, " O'"); // eg "O'flaherty" should be "O'Flaherty"
	if (p && isalpha((unsigned char)p[3]))
	{
		p[3] = toupper((unsigned char)p[3]);
	}
	p = strstr(temp, "Lucasarts");
	if (p)
	{
		p[5] = 'A'; // the 'A' in LucasArts
	}
	return temp;
}

// sort entries by their last name (what stands after the last blank)
static const char* Credits_Surname(const char* text)
{
	const char* surname = text;

	for (const char* c = text; *c; c++)
	{
		if (isspace((unsigned char)*c))
		{
			surname = c + 1;
		}
	}
	return surname;
}

static int Credits_SortBySurname(const void* a, const void* b)
{
	return Q_stricmp(Credits_Surname(((const creditString_t*)a)->text), Credits_Surname(((const creditString_t*)b)->text));
}

// "<first>;<name>;<name>..." -> item->text = the first part (through makeFirst if given) and its names, sorted
static void Credits_Split(const char* line, creditItem_t* item, const char* (*makeFirst)(const char* text))
{
	char temp[MAX_LINE_BYTES];
	char* p = temp;

	Q_strncpyz(temp, line, sizeof temp);
	item->text.text = "";
	item->text.pixels = -1;
	item->firstName = numCreditNames;
	item->numNames = 0;
	while (*p)
	{
		char* end = strchr(p, ';');
		if (end)
		{
			*end = 0;
		}
		if (!item->text.text[0])
		{
			item->text.text = Credits_Keep(makeFirst ? makeFirst(p) : p);
		}
		else if (numCreditNames < CREDITS_MAX_NAMES)
		{
			creditNames[numCreditNames].text = Credits_Keep(Credits_UpperCaseFirstLettersOnly(p));
			creditNames[numCreditNames].pixels = -1;
			numCreditNames++;
			item->numNames++;
		}
		if (!end)
		{
			break;
		}
		p = end + 1;
	}
	if (item->numNames > 1)
	{
		qsort(&creditNames[item->firstName], item->numNames, sizeof creditNames[0], Credits_SortBySurname);
	}
}

static creditItem_t* Credits_NewLine(const int lineNumber)
{
	if (numCreditLines >= CREDITS_MAX_ITEMS)
	{
		return NULL;
	}
	creditItem_t* item = &creditLines[numCreditLines++];
	memset(item, 0, sizeof * item);
	item->text.text = "";
	item->text.pixels = -1;
	item->line = lineNumber;
	return item;
}

// read the whole text in and process it as cards, lines etc
static void Credits_Parse(const char* text)
{
	enum { MODE_NOTHING, MODE_LINE, MODE_DOTENTRY, MODE_TITLE, MODE_CARD } mode = MODE_NOTHING;
	qboolean cardsFinished = qfalse;
	int lineNumber = 0;
	const char* p = text;

	while (*p)
	{
		char line[MAX_LINE_BYTES] = { 0 };
		int len = 0;
		creditItem_t* item = NULL;

		// read a line (blanks at its start are left out)
		while (1)
		{
			int advance = 0;
			qboolean trailingPunctuation = qfalse;
			const unsigned int letter = trap->R_AnyLanguage_ReadCharFromString(p, &advance, &trailingPunctuation);

			if (!letter)
			{
				break; // (the end of the text: not stepped over)
			}
			p += advance > 0 ? advance : 1;
			if (letter == '\n')
			{
				break;
			}
			if (letter == ' ' && !len)
			{
				continue;
			}
			if (letter > 255)
			{
				if (len < MAX_LINE_BYTES - 2)
				{
					line[len++] = (char)(letter >> 8);
					line[len++] = (char)(letter & 0xFF);
				}
			}
			else if (len < MAX_LINE_BYTES - 1)
			{
				line[len++] = (char)letter;
			}
		}
		line[len] = 0;

		// a command word: the mode from here on
		if (!Q_stricmpn(line, "(#", 2))
		{
			if (!Q_stricmp(line, "(#CARD)"))
			{
				if (cardsFinished)
				{
					Com_Printf(S_COLOR_YELLOW "CG_Credits: no cards after the scroll has begun\n");
				}
				mode = cardsFinished ? MODE_NOTHING : MODE_CARD;
			}
			else if (!Q_stricmp(line, "(#TITLE)"))
			{
				mode = MODE_TITLE;
				cardsFinished = qtrue;
			}
			else if (!Q_stricmp(line, "(#LINE)"))
			{
				mode = MODE_LINE;
				cardsFinished = qtrue;
			}
			else if (!Q_stricmp(line, "(#DOTENTRY)"))
			{
				mode = MODE_DOTENTRY;
				cardsFinished = qtrue;
			}
			else
			{
				Com_Printf(S_COLOR_YELLOW "CG_Credits: bad keyword \"%s\"\n", line);
				mode = MODE_NOTHING;
			}
			continue;
		}

		// else some text to display
		switch (mode)
		{
		case MODE_LINE:
			item = Credits_NewLine(lineNumber++);
			if (item)
			{
				item->text.text = Credits_Keep(line);
			}
			break;

		case MODE_DOTENTRY:
			item = Credits_NewLine(lineNumber);
			if (item)
			{
				Credits_Split(line, item, NULL);
				if (item->text.text[0] && item->numNames)
				{
					lineNumber += item->numNames;
				}
				else
				{
					numCreditNames = item->firstName; // (nothing to show: not kept)
					numCreditLines--;
				}
			}
			break;

		case MODE_TITLE:
			lineNumber++; // leading blank line
			item = Credits_NewLine(lineNumber++);
			if (item)
			{
				item->text.text = Credits_Keep(Credits_Capitalize(line));
			}
			lineNumber++; // trailing blank line
			break;

		case MODE_CARD:
			if (numCreditCards < CREDITS_MAX_ITEMS)
			{
				item = &creditCards[numCreditCards];
				memset(item, 0, sizeof * item);
				Credits_Split(line, item, Credits_Capitalize);
				if (item->text.text[0])
				{
					numCreditCards++;
				}
				else
				{
					numCreditNames = item->firstName;
				}
			}
			break;

		default:
			break;
		}
	}
}

/*
the server command "mcredits <dark side>": the campaign is over, the closing credits start
*/
void CG_Credits_Start(const qboolean darkSide)
{
	static char text[CREDITS_TEXT_BYTES];
	// (as SP: the light side's end credits music, or the dark side's)
	const char* music = darkSide ? "music/vjun3/vjun3_explore.mp3" : "music/endcredits.mp3";

	if (credits.active)
	{
		return;
	}
	memset(&credits, 0, sizeof credits);
	numCreditCards = numCreditLines = numCreditNames = creditPoolUsed = 0;

	trap->S_StartBackgroundTrack(music, music, qfalse);

	credits.font = cgDC.Assets.qhMediumFont;
	credits.scale = 1.0f;
	VectorCopy4(colorTable[CT_ICON_BLUE], credits.color);

	text[0] = 0;
	if (!trap->SE_GetStringTextString("CREDITS_RAVEN", text, sizeof text))
	{
		Com_Printf(S_COLOR_YELLOW "CG_Credits: no text CREDITS_RAVEN\n");
		text[0] = 0;
	}
	Credits_Parse(text);

	credits.linesLeft = numCreditLines;
	credits.startTime = cg.time;
	credits.active = qtrue; // (also with nothing to show: then the main menu at once, as SP)
	Com_Printf("The closing credits: %i cards, %i lines\n", numCreditCards, numCreditLines);
}

qboolean CG_Credits_Active(void)
{
	return credits.active;
}

// the map starts again: no credits (they belong to the end of its last script)
void CG_Credits_Stop(void)
{
	credits.active = qfalse;
}

// qtrue while there is something of the credits to draw
static qboolean CG_Credits_Draw(void)
{
	// (1.5 font heights a line, as SP: taiwanese & japanese need that spacing)
	const int fontHeight = (int)(1.5f * (float)trap->R_Font_HeightPixels(credits.font, credits.scale));

	// the cards first...
	credits.nextCard = (cg.time - credits.startTime) / CARD_MILLISECONDS;
	if (credits.nextCard >= 0 && credits.nextCard < numCreditCards)
	{
		creditItem_t* card = &creditCards[credits.nextCard];

		// the alpha channel for fade up / down
		const float seconds = (float)(cg.time - credits.startTime - credits.nextCard * CARD_MILLISECONDS) / 1000.0f;
		if (seconds < CARD_FADESECONDS)
		{
			credits.color[3] = seconds / CARD_FADESECONDS;
		}
		else if (seconds > CARD_FADESECONDS + CARD_SUSTAINSECONDS)
		{
			credits.color[3] = 1.0f - (seconds - (CARD_FADESECONDS + CARD_SUSTAINSECONDS)) / CARD_FADESECONDS;
		}
		else
		{
			credits.color[3] = 1.0f;
		}
		if (credits.color[3] < 0.0f)
		{
			credits.color[3] = 0.0f; // ... otherwise numbers that have dipped slightly -ve flash up fullbright after fade down
		}

		// the title, a blank line, the names
		const int lines = card->numNames + 2;
		int y = (SCREEN_HEIGHT - lines * fontHeight) / 2;

		trap->R_Font_DrawString((SCREEN_WIDTH - Credits_Pixels(&card->text)) / 2, y, card->text.text, credits.color,
			credits.font, -1, credits.scale);
		y += fontHeight * 2;
		for (int i = 0; i < card->numNames; i++)
		{
			creditString_t* name = &creditNames[card->firstName + i];
			trap->R_Font_DrawString((SCREEN_WIDTH - Credits_Pixels(name)) / 2, y, name->text, credits.color, credits.font,
				-1, credits.scale);
			y += fontHeight;
		}
		return qtrue;
	}

	// ... then the scroll
	if (credits.linesLeft > 0)
	{
		// (all cards gone: the scroll)
		const float seconds = (float)(cg.time - credits.startTime - numCreditCards * CARD_MILLISECONDS) / 1000.0f;
		const float pixelsPerSecond = (float)SCREEN_HEIGHT / LINE_SECONDSTOSCROLLUP;

		credits.color[3] = 1.0f;
		for (int i = 0; i < numCreditLines; i++)
		{
			creditItem_t* line = &creditLines[i];

			if (line->gone)
			{
				continue;
			}
			int y = SCREEN_HEIGHT + line->line * fontHeight - (int)(pixelsPerSecond * seconds);

			if (y + (line->numNames > 1 ? line->numNames : 1) * fontHeight < 0)
			{
				line->gone = qtrue; // scrolled off the top of the screen
				credits.linesLeft--;
			}
			else if (y < SCREEN_HEIGHT)
			{
				// on screen; with names: "STUNTS                       Mr Ed"
				trap->R_Font_DrawString(line->numNames ? 4 : (SCREEN_WIDTH - Credits_Pixels(&line->text)) / 2, y,
					line->text.text, credits.color, credits.font, -1, credits.scale);
				for (int k = 0; k < line->numNames; k++)
				{
					creditString_t* name = &creditNames[line->firstName + k];
					trap->R_Font_DrawString(SCREEN_WIDTH - 4 - Credits_Pixels(name), y, name->text, credits.color,
						credits.font, -1, credits.scale);
					y += fontHeight;
				}
			}
		}
		return qtrue;
	}
	return qfalse;
}

// another human player is still here
static qboolean Credits_OthersHere(void)
{
	for (int i = 0; i < cgs.maxclients; i++)
	{
		if (i != cg.clientNum && cgs.clientinfo[i].infoValid && cgs.clientinfo[i].botSkill == -1) // (-1: not a bot)
		{
			return qtrue;
		}
	}
	return qfalse;
}

/*
each frame while the credits are on (cg_draw.c CG_Draw2D): draws them; when they are over, back to the main menu
*/
void CG_Credits_Frame(void)
{
	if (CG_Credits_Draw())
	{
		return;
	}
	if (!credits.endTime)
	{
		credits.endTime = cg.time;
	}
	if (cgs.localServer && Credits_OthersHere() && cg.time - credits.endTime < CREDITS_HOST_WAIT)
	{
		return; // (the host's leaving ends the game: the guests, whose credits end in the same moment, leave first)
	}
	credits.active = qfalse;
	Com_Printf("The closing credits are over: back to the main menu\n");
	trap->SendConsoleCommand("disconnect\n");
}
