/*
===========================================================================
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
// Filename:-	cg_credits.cpp
//
// module for end credits code

#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"

constexpr auto fCARD_FADESECONDS = 1.0f; // fade up time, also fade down time;
constexpr auto fCARD_SUSTAINSECONDS = 2.0f; // hold time before fade down;
constexpr auto fLINE_SECONDTOSCROLLUP = 15.0f; // how long one line takes to scroll up the screen;

constexpr auto MAX_LINE_BYTES = 2048;

qhandle_t ghFontHandle = 0;
float gfFontScale = 1.0f;
vec4_t gv4Color = { 0 };

struct StringAndSize_t
{
	int iStrLenPixels;
	std::string str;

	StringAndSize_t()
	{
		iStrLenPixels = -1;
		str = "";
	}

	StringAndSize_t(const char* psString)
	{
		iStrLenPixels = -1;
		str = psString;
	}

	StringAndSize_t& operator =(const char* psString)
	{
		iStrLenPixels = -1;
		str = psString;
		return *this;
	}

	const char* c_str() const
	{
		return str.c_str();
	}

	int GetPixelLength()
	{
		if (iStrLenPixels == -1)
		{
			iStrLenPixels = cgi_R_Font_StrLenPixels(str.c_str(), ghFontHandle, gfFontScale);
		}

		return iStrLenPixels;
	}

	bool IsEmpty() const
	{
		return str.empty();
	}
};

struct CreditCard_t
{
	int iTime;
	StringAndSize_t strTitle;
	std::vector<StringAndSize_t> vstrText;

	CreditCard_t()
	{
		iTime = -1; // flag "not set yet"
	}
};

struct CreditLine_t
{
	int iLine{};
	StringAndSize_t strText;
	std::vector<StringAndSize_t> vstrText;
	bool bDotted{};
};

using CreditLines_t = std::list<CreditLine_t>;
using CreditCards_t = std::list<CreditCard_t>;

struct CreditData_t
{
	int iStartTime = 0;

	CreditCards_t CreditCards;
	CreditLines_t CreditLines;

	qboolean Running() const
	{
		return static_cast<qboolean>(CreditCards.size() || CreditLines.size());
	}
};

CreditData_t CreditData;

static const char* Capitalize(const char* psTest)
{
	static char sTemp[MAX_LINE_BYTES];

	Q_strncpyz(sTemp, psTest, sizeof sTemp);

	//	if (!cgi_Language_IsAsian())	// we don't have asian credits, so this is ok to do now
	{
		Q_strupr(sTemp); // capitalise titles (if not asian!!!!)
	}

	return sTemp;
}

// cope with hyphenated names and initials (awkward gits)...
//
static bool CountsAsWhiteSpaceForCaps(const unsigned /* avoid euro-char sign-extend assert within isspace()*/char c)
{
	return !!(isspace(c) || c == '-' || c == '.' || c == '(' || c == ')' || c == '\'');
}

static const char* UpperCaseFirstLettersOnly(const char* psTest)
{
	static char sTemp[MAX_LINE_BYTES];

	Q_strncpyz(sTemp, psTest, sizeof sTemp);

	//	if (!cgi_Language_IsAsian())	// we don't have asian credits, so this is ok to do now
	{
		Q_strlwr(sTemp);

		char* p = sTemp;
		while (*p)
		{
			while (*p && CountsAsWhiteSpaceForCaps(*p)) p++;
			if (*p)
			{
				*p = toupper(*p);
				while (*p && !CountsAsWhiteSpaceForCaps(*p)) p++;
			}
		}
	}

	// now restore any weird stuff...
	//
	char* p = strstr(sTemp, " Mc"); // eg "Mcfarrell" should be "McFarrell"
	if (p && isalpha(p[3]))
	{
		p[3] = toupper(p[3]);
	}
	p = strstr(sTemp, " O'");
	// eg "O'flaherty" should be "O'Flaherty" (this is probably done automatically now, but wtf.
	if (p && isalpha(p[3]))
	{
		p[3] = toupper(p[3]);
	}
	p = strstr(sTemp, "Lucasarts");
	if (p)
	{
		p[5] = 'A'; // capitalise the 'A' in LucasArts (jeez...)
	}

	return sTemp;
}

static const char* GetSubString(std::string& strResult)
{
	static char sTemp[MAX_LINE_BYTES];

	if (!strlen(strResult.c_str()))
		return nullptr;

	Q_strncpyz(sTemp, strResult.c_str(), sizeof sTemp);

	char* psSemiColon = strchr(sTemp, ';');
	if (psSemiColon)
	{
		*psSemiColon = '\0';

		strResult.erase(0, psSemiColon - sTemp + 1);
	}
	else
	{
		// no semicolon found, probably last entry? (though i think even those have them on, oh well)
		//
		strResult.erase();
	}

	return sTemp;
}

// sort entries by their last name (starts at back of string and moves forward until start or just before whitespace)
// ...
static bool SortBySurname(const StringAndSize_t& str1, const StringAndSize_t& str2)
{
	const auto rstart1 = std::find_if(str1.str.rbegin(), str1.str.rend(), isspace);
	const auto rstart2 = std::find_if(str2.str.rbegin(), str2.str.rend(), isspace);

	return Q_stricmp(&*rstart1.base(), &*rstart2.base()) < 0;
}

void CG_Credits_Init(const char* psStripReference, vec4_t* pv4Color)
{
	// Play the light side end credits music.
	if (g_entities[0].client->sess.mission_objectives[0].status != 2)
	{
		cgi_S_StartBackgroundTrack("music/endcredits.mp3", nullptr, qfalse);
	}
	// Play the dark side end credits music.
	else
	{
		cgi_S_StartBackgroundTrack("music/vjun3/vjun3_explore.mp3", nullptr, qfalse);
	}

	// could make these into parameters later, but for now...
	//
	ghFontHandle = cgs.media.qhFontMedium;
	gfFontScale = 1.0f;

	memcpy(gv4Color, pv4Color, sizeof gv4Color); // memcpy so we can poke into alpha channel

	// first, ask the strlen of the final string...
	//
	int iStrLen = cgi_SP_GetStringTextString(psStripReference, nullptr, 0);
	if (!iStrLen)
	{
#ifndef FINAL_BUILD
		Com_Printf("WARNING: CG_Credits_Init(): invalid text key :'%s'\n", psStripReference);
#endif
		return;
	}
	//
	// malloc space to hold it...
	//
	auto psMallocText = static_cast<char*>(cgi_Z_Malloc(iStrLen + 1, TAG_TEMP_WORKSPACE));
	//
	// now get the string...
	//
	iStrLen = cgi_SP_GetStringTextString(psStripReference, psMallocText, iStrLen + 1);
	//ensure we found a match
	if (!iStrLen)
	{
		assert(0); // should never get here now, but wtf?
		cgi_Z_Free(psMallocText);
#ifndef FINAL_BUILD
		Com_Printf("WARNING: CG_Credits_Init(): invalid text key :'%s'\n", psStripReference);
#endif
		return;
	}

	// read whole string in and process as cards, lines etc...
	//
	using Mode_e = enum
	{
		eNothing = 0,
		eLine,
		eDotEntry,
		eTitle,
		eCard,
		eFinished,
	};
	Mode_e eMode = eNothing;

	qboolean bCardsFinished = qfalse;
	int iLineNumber = 0;
	const char* psTextParse = psMallocText;
	while (*psTextParse != '\0')
	{
		// read a line...
		//
		char sLine[MAX_LINE_BYTES]{};
		sLine[0] = '\0';
		qboolean bWasCommand = qtrue;
		while (true)
		{
			qboolean bIsTrailingPunctuation = qfalse;
			int iAdvanceCount = 0;
			unsigned int uiLetter = cgi_AnyLanguage_ReadCharFromString(psTextParse, &iAdvanceCount,
				&bIsTrailingPunctuation);
			psTextParse += iAdvanceCount;

			// concat onto string so far...
			//
			if (uiLetter == 32 && sLine[0] == '\0')
			{
				continue; // unless it's a space at the start of a line, in which case ignore it.
			}

			if (uiLetter == '\n' || uiLetter == '\0')
			{
				// have we got a command word?...
				//
				if (!Q_stricmpn(sLine, "(#", 2))
				{
					// yep...
					//
					if (!Q_stricmp(sLine, "(#CARD)"))
					{
						if (!bCardsFinished)
						{
							eMode = eCard;
						}
						else
						{
#ifndef FINAL_BUILD
							Com_Printf(S_COLOR_YELLOW "CG_Credits_Init(): No current support for cards after scroll!\n");
#endif
							eMode = eNothing;
						}
						break;
					}
					if (!Q_stricmp(sLine, "(#TITLE)"))
					{
						eMode = eTitle;
						bCardsFinished = qtrue;
						break;
					}
					if (!Q_stricmp(sLine, "(#LINE)"))
					{
						eMode = eLine;
						bCardsFinished = qtrue;
#else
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

#include "cgame/cg_local.h"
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
#endif
				break; // (the end of the text: not stepped over)
					}
#ifdef SP_GAME
					if (!Q_stricmp(sLine, "(#DOTENTRY)"))
					{
						eMode = eDotEntry;
						bCardsFinished = qtrue;
						break;
					}
#ifndef FINAL_BUILD
					Com_Printf(S_COLOR_YELLOW "CG_Credits_Init(): bad keyword \"%s\"!\n", sLine);
#endif
					eMode = eNothing;
				}
				else
				{
					// I guess not...
					//
					bWasCommand = qfalse;
					break;
				}
			}
			else
			{
				// must be a letter...
				//
				if (uiLetter > 255)
				{
					assert(0); // this means we're attempting to display asian credits, and we don't
					//	support these now because the auto-capitalisation rules etc would have to
					//	be inhibited.
					Q_strcat(sLine, sizeof sLine, va("%c%c", uiLetter >> 8, uiLetter & 0xFF));
				}
				else
				{
					Q_strcat(sLine, sizeof sLine, va("%c", uiLetter & 0xFF));
				}
			}
		}

		// command?...
		//
		if (bWasCommand)
		{
			// this'll just be a mode change, so ignore...
			//
		}
		else
		{
			// else we've got some text to display...
			//
			switch (eMode)
			{
			case eNothing: break;
			case eLine:
			{
				CreditLine_t CreditLine;
				CreditLine.iLine = iLineNumber++;
				CreditLine.strText = sLine;

				CreditData.CreditLines.push_back(CreditLine);
			}
			break;

			case eDotEntry:
			{
				CreditLine_t CreditLine;
				CreditLine.iLine = iLineNumber;
				CreditLine.bDotted = true;

				std::string strResult(sLine);
				const char* p = nullptr;
				while ((p = GetSubString(strResult)) != nullptr)
				{
					if (CreditLine.strText.IsEmpty())
					{
						CreditLine.strText = p;
					}
					else
					{
						CreditLine.vstrText.emplace_back(UpperCaseFirstLettersOnly(p));
					}
				}

				if (!CreditLine.strText.IsEmpty() && CreditLine.vstrText.size())
				{
					// sort entries RHS dotted entries by alpha...
					//
					std::sort(CreditLine.vstrText.begin(), CreditLine.vstrText.end(), SortBySurname);

					CreditData.CreditLines.push_back(CreditLine);
					iLineNumber += CreditLine.vstrText.size();
				}
			}
			break;

			case eTitle:
			{
				iLineNumber++; // leading blank line

				CreditLine_t CreditLine;
				CreditLine.iLine = iLineNumber++;
				CreditLine.strText = Capitalize(sLine);

				CreditData.CreditLines.push_back(CreditLine);

				iLineNumber++; // trailing blank line
				break;
			}
			case eCard:
			{
				CreditCard_t CreditCard;

				std::string strResult(sLine);
				const char* p = nullptr;
				while ((p = GetSubString(strResult)) != nullptr)
				{
					if (CreditCard.strTitle.IsEmpty())
					{
						CreditCard.strTitle = Capitalize(p);
					}
					else
					{
						CreditCard.vstrText.emplace_back(UpperCaseFirstLettersOnly(p));
					}
				}

				if (!CreditCard.strTitle.IsEmpty())
				{
					// sort entries by alpha...
					//
					std::sort(CreditCard.vstrText.begin(), CreditCard.vstrText.end(), SortBySurname);

					CreditData.CreditCards.push_back(CreditCard);
				}
			}
			break;
			default:
				break;
			}
		}
	}

	cgi_Z_Free(psMallocText);
	CreditData.iStartTime = cg.time;
}

qboolean CG_Credits_Running()
{
	return CreditData.Running();
}

// returns qtrue if still drawing...
//
qboolean CG_Credits_Draw()
{
	if (CG_Credits_Running())
	{
		const int iFontHeight = static_cast<int>(1.5f * static_cast<float>(cgi_R_Font_HeightPixels(
			ghFontHandle, gfFontScale)));
		// taiwanese & japanese need 1.5 fontheight spacing

		//		cgi_R_SetColor( *gpv4Color );

		// display cards first...
		//
		if (CreditData.CreditCards.size())
		{
			// grab first card off the list (we know there's at least one here, so...)
			//
			CreditCard_t& CreditCard = *CreditData.CreditCards.begin();

			if (CreditCard.iTime == -1)
			{
				// onceonly time init...
				//
				CreditCard.iTime = cg.time;
			}

			// play with the alpha channel for fade up/down...
			//
			const float fMilliSecondsElapsed = cg.time - CreditCard.iTime;
			const float fSecondsElapsed = fMilliSecondsElapsed / 1000.0f;
			if (fSecondsElapsed < fCARD_FADESECONDS)
			{
				// fading up...
				//
				gv4Color[3] = fSecondsElapsed / fCARD_FADESECONDS;
				//				OutputDebugString(va("fade up: %f\n",gv4Color[3]));
			}
			else if (fSecondsElapsed > fCARD_FADESECONDS + fCARD_SUSTAINSECONDS)
			{
				// fading down...
				//
				const float fFadeDownSeconds = fSecondsElapsed - (fCARD_FADESECONDS + fCARD_SUSTAINSECONDS);
				gv4Color[3] = 1.0f - fFadeDownSeconds / fCARD_FADESECONDS;
				//				OutputDebugString(va("fade dw: %f\n",gv4Color[3]));
			}
			else
			{
				gv4Color[3] = 1.0f;
				//				OutputDebugString(va("normal: %f\n",gv4Color[3]));
			}
			if (gv4Color[3] < 0.0f)
				gv4Color[3] = 0.0f;
			// ... otherwise numbers that have dipped slightly -ve flash up fullbright after fade down

			//
			// how many lines is it?
			//
			const int iLines = CreditCard.vstrText.size() + 2; // +2 for title itself & one seperator line
			//
			int iYpos = (SCREEN_HEIGHT - iLines * iFontHeight) / 2;
			//
			// draw it, title first...
			//
			int iWidth = CreditCard.strTitle.GetPixelLength();
			int iXpos = (SCREEN_WIDTH - iWidth) / 2;
			cgi_R_Font_DrawString(iXpos, iYpos, CreditCard.strTitle.c_str(), gv4Color, ghFontHandle, -1, gfFontScale);
			//
			iYpos += iFontHeight * 2; // skip blank line then move to main pos
			//
			for (StringAndSize_t& StringAndSize : CreditCard.vstrText)
			{
				iWidth = StringAndSize.GetPixelLength();
				iXpos = (SCREEN_WIDTH - iWidth) / 2;
				cgi_R_Font_DrawString(iXpos, iYpos, StringAndSize.c_str(), gv4Color, ghFontHandle, -1, gfFontScale);
				iYpos += iFontHeight;
			}

			// next card?...
			//
			if (fSecondsElapsed > fCARD_FADESECONDS + fCARD_SUSTAINSECONDS + fCARD_FADESECONDS)
			{
				// yep, so erase the first entry (which will trigger the next one to be initialised on re-entry)...
				//
				CreditData.CreditCards.erase(CreditData.CreditCards.begin());

				if (!CreditData.CreditCards.size())
				{
					// all cards gone, so re-init timer for lines...
					//
					CreditData.iStartTime = cg.time;
				}
			}
			//
			return qtrue;
		}
		// doing scroll text...
		//
		if (CreditData.CreditLines.size())
		{
			// process all lines...
			//
			const float fMilliSecondsElapsed = cg.time - CreditData.iStartTime;
			const float fSecondsElapsed = fMilliSecondsElapsed / 1000.0f;

			bool b_erase_occured = false;
			for (auto it = CreditData.CreditLines.begin(); it != CreditData.CreditLines.end();
				b_erase_occured ? it : ++it)
			{
				CreditLine_t& CreditLine = *it;
				b_erase_occured = false;

				static constexpr float fPixelsPerSecond = static_cast<float>(SCREEN_HEIGHT) / fLINE_SECONDTOSCROLLUP;

				int iYpos = SCREEN_HEIGHT + CreditLine.iLine * iFontHeight;
				iYpos -= static_cast<int>(fPixelsPerSecond * fSecondsElapsed);

				const int iTextLinesThisItem = Q_max((int)CreditLine.vstrText.size(), 1);
				if (iYpos + iTextLinesThisItem * iFontHeight < 0)
				{
					// scrolled off top of screen, so erase it...
					//
					it = CreditData.CreditLines.erase(it);
					b_erase_occured = true;
				}
				else if (iYpos < SCREEN_HEIGHT)
				{
					// onscreen, so print it...
					//
					const bool bIsDotted = !!CreditLine.vstrText.size(); // eg "STUNTS ...................... MR ED"

					int iWidth = CreditLine.strText.GetPixelLength();
					int iXpos = bIsDotted ? 4 : (SCREEN_WIDTH - iWidth) / 2;

					gv4Color[3] = 1.0f;

					cgi_R_Font_DrawString(iXpos, iYpos, CreditLine.strText.c_str(), gv4Color, ghFontHandle, -1,
						gfFontScale);

					// now print any dotted members...
					//
					for (StringAndSize_t& StringAndSize : CreditLine.vstrText)
					{
						iWidth = StringAndSize.GetPixelLength();
						iXpos = SCREEN_WIDTH - 4 - iWidth;
						cgi_R_Font_DrawString(iXpos, iYpos, StringAndSize.c_str(), gv4Color, ghFontHandle, -1,
							gfFontScale);
						iYpos += iFontHeight;
					}
				}
			}

			return qtrue;
		}
	}

	return qfalse;
}
#else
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
	const int iFontHeight = (int)(1.5f * (float)trap->R_Font_HeightPixels(credits.font, credits.scale));

	// the cards first...
	credits.nextCard = (cg.time - credits.startTime) / CARD_MILLISECONDS;
	if (credits.nextCard >= 0 && credits.nextCard < numCreditCards)
	{
		creditItem_t* card = &creditCards[credits.nextCard];

		// the alpha channel for fade up / down
		const float fSecondsElapsed = (float)(cg.time - credits.startTime - credits.nextCard * CARD_MILLISECONDS) / 1000.0f;
		if (fSecondsElapsed < CARD_FADESECONDS)
		{
			credits.color[3] = fSecondsElapsed / CARD_FADESECONDS;
		}
		else if (fSecondsElapsed > CARD_FADESECONDS + CARD_SUSTAINSECONDS)
		{
			credits.color[3] = 1.0f - (fSecondsElapsed - (CARD_FADESECONDS + CARD_SUSTAINSECONDS)) / CARD_FADESECONDS;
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
		const int iLines = card->numNames + 2;
		int iYpos = (SCREEN_HEIGHT - iLines * iFontHeight) / 2;

		trap->R_Font_DrawString((SCREEN_WIDTH - Credits_Pixels(&card->text)) / 2, iYpos, card->text.text, credits.color,
			credits.font, -1, credits.scale);
		iYpos += iFontHeight * 2;
		for (int i = 0; i < card->numNames; i++)
		{
			creditString_t* name = &creditNames[card->firstName + i];
			trap->R_Font_DrawString((SCREEN_WIDTH - Credits_Pixels(name)) / 2, iYpos, name->text, credits.color, credits.font,
				-1, credits.scale);
			iYpos += iFontHeight;
		}
		return qtrue;
	}

	// ... then the scroll
	if (credits.linesLeft > 0)
	{
		// (all cards gone: the scroll)
		const float fSecondsElapsed = (float)(cg.time - credits.startTime - numCreditCards * CARD_MILLISECONDS) / 1000.0f;
		const float pixelsPerSecond = (float)SCREEN_HEIGHT / LINE_SECONDSTOSCROLLUP;

		credits.color[3] = 1.0f;
		for (int i = 0; i < numCreditLines; i++)
		{
			creditItem_t* CreditLine = &creditLines[i];

			if (CreditLine->gone)
			{
				continue;
			}
			int iYpos = SCREEN_HEIGHT + CreditLine->line * iFontHeight - (int)(pixelsPerSecond * fSecondsElapsed);

			if (iYpos + (CreditLine->numNames > 1 ? CreditLine->numNames : 1) * iFontHeight < 0)
			{
				CreditLine->gone = qtrue; // scrolled off the top of the screen
				credits.linesLeft--;
			}
			else if (iYpos < SCREEN_HEIGHT)
			{
				// on screen; with names: "STUNTS                       Mr Ed"
				trap->R_Font_DrawString(CreditLine->numNames ? 4 : (SCREEN_WIDTH - Credits_Pixels(&CreditLine->text)) / 2, iYpos,
					CreditLine->text.text, credits.color, credits.font, -1, credits.scale);
				for (int k = 0; k < CreditLine->numNames; k++)
				{
					creditString_t* name = &creditNames[CreditLine->firstName + k];
					trap->R_Font_DrawString(SCREEN_WIDTH - 4 - Credits_Pixels(name), iYpos, name->text, credits.color,
						credits.font, -1, credits.scale);
					iYpos += iFontHeight;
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
#endif

////////////////////// eof /////////////////////
