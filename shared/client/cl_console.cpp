/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2005 - 2015, ioquake3 contributors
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
// console.c

#include "server/exe_headers.h"
#endif
// console.c

#include "client/client.h"
#ifndef SP_GAME
#include "client/cl_cgameapi.h"
#endif
#include "qcommon/stringed_ingame.h"
#ifdef SP_GAME
#include "qcommon/stv_version.h"
#else
#include "qcommon/game_version.h"
#endif

int g_console_field_width = 78;

console_t con;

cvar_t* con_conspeed;
cvar_t* con_notifytime;
cvar_t* con_opacity; // background alpha multiplier
cvar_t* con_autoclear;
cvar_t* con_DebugSaberCombat;

constexpr auto DEFAULT_CONSOLE_WIDTH = 78;

vec4_t console_color = { 0.509f, 0.609f, 0.847f, 1.0f };

/*
================
Con_ToggleConsole_f
================
*/
#ifdef SP_GAME
void Con_ToggleConsole_f()
{
#else
void Con_ToggleConsole_f(void)
{
#endif
	// closing a full screen console restarts the demo loop
	if (cls.state == CA_DISCONNECTED && Key_GetCatcher() == KEYCATCH_CONSOLE)
	{
#ifndef SP_GAME
		CL_StartDemoLoop();
#endif
		//		CL_StartDemoLoop();
		return;
	}

	if (con_autoclear->integer)
		Field_Clear(&g_consoleField);
	g_consoleField.widthInChars = g_console_field_width;

	Con_ClearNotify();
	Key_SetCatcher(Key_GetCatcher() ^ KEYCATCH_CONSOLE);
}

/*
===================
Con_ToggleMenu_f
===================
*/
#ifdef SP_GAME
static void Con_ToggleMenu_f()
{
#else
static void Con_ToggleMenu_f(void)
{
#endif
	CL_KeyEvent(A_ESCAPE, qtrue, Sys_Milliseconds());
	CL_KeyEvent(A_ESCAPE, qfalse, Sys_Milliseconds());
}

#ifdef SP_GAME
/*
================
Con_Clear_f
================
*/
void Con_Clear_f()
{
#else
/*
================
Con_MessageMode_f
================
*/
static void Con_MessageMode_f(void)
{
	//yell
	chat_playerNum = -1;
	chat_team = qfalse;
	Field_Clear(&chatField);
	chatField.widthInChars = 30;

	Key_SetCatcher(Key_GetCatcher() ^ KEYCATCH_MESSAGE);
}

/*
================
Con_MessageMode2_f
================
*/
static void Con_MessageMode2_f(void)
{
	//team chat
	chat_playerNum = -1;
	chat_team = qtrue;
	Field_Clear(&chatField);
	chatField.widthInChars = 25;
	Key_SetCatcher(Key_GetCatcher() ^ KEYCATCH_MESSAGE);
}

/*
================
Con_MessageMode3_f
================
*/
static void Con_MessageMode3_f(void)
{
	//target chat
	if (!cls.cgameStarted)
	{
		assert(!"null cgvm");
		return;
	}

	chat_playerNum = CGVM_CrosshairPlayer();
	if (chat_playerNum < 0 || chat_playerNum >= MAX_CLIENTS)
	{
		chat_playerNum = -1;
		return;
	}
	chat_team = qfalse;
	Field_Clear(&chatField);
	chatField.widthInChars = 30;
	Key_SetCatcher(Key_GetCatcher() ^ KEYCATCH_MESSAGE);
}

/*
================
Con_MessageMode4_f
================
*/
static void Con_MessageMode4_f(void)
{
	//attacker
	if (!cls.cgameStarted)
	{
		assert(!"null cgvm");
		return;
	}

	chat_playerNum = CGVM_LastAttacker();
	if (chat_playerNum < 0 || chat_playerNum >= MAX_CLIENTS)
	{
		chat_playerNum = -1;
		return;
	}
	chat_team = qfalse;
	Field_Clear(&chatField);
	chatField.widthInChars = 30;
	Key_SetCatcher(Key_GetCatcher() ^ KEYCATCH_MESSAGE);
}

/*
================
Con_Clear_f
================
*/
void Con_Clear_f(void)
{
#endif
	for (int i = 0; i < CON_TEXTSIZE; i++)
	{
		con.text[i] = ColorIndex(COLOR_WHITE) << 8 | ' ';
	}

	Con_Bottom(); // go to end
}

/*
================
Con_Dump_f

Save the console contents out to a file
================
*/
#ifdef SP_GAME
static void Con_Dump_f()
{
#else
static void Con_Dump_f(void)
{
#endif
	int l = 0, x = 0;
	short* line = nullptr;
	int bufferlen = 0;
	char* buffer = nullptr;
	char filename[MAX_QPATH];

	if (Cmd_Argc() != 2)
	{
		Com_Printf("%s\n", SE_GetString("CON_TEXT_DUMP_USAGE"));
		return;
	}

	Q_strncpyz(filename, Cmd_Argv(1), sizeof filename);
	COM_DefaultExtension(filename, sizeof filename, ".txt");

	if (!COM_CompareExtension(filename, ".txt"))
	{
		Com_Printf("Con_Dump_f: Only the \".txt\" extension is supported by this command!\n");
		return;
	}

	const fileHandle_t f = FS_FOpenFileWrite(filename);
	if (!f)
	{
		Com_Printf("ERROR: couldn't open %s.\n", filename);
		return;
	}

	Com_Printf("Dumped console text to %s.\n", filename);

	// skip empty lines
	for (l = con.current - con.totallines + 1; l <= con.current; l++)
	{
		line = con.text + l % con.totallines * con.linewidth;
		for (x = 0; x < con.linewidth; x++)
			if ((line[x] & 0xff) != ' ')
				break;
		if (x != con.linewidth)
			break;
	}

#ifdef _WIN32
	bufferlen = con.linewidth + 3 * sizeof(char);
#else
	bufferlen = con.linewidth + 2 * sizeof(char);
#endif

#ifdef SP_GAME
	buffer = static_cast<char*>(Z_Malloc(bufferlen, TAG_TEMP_WORKSPACE, qfalse));
#else
	buffer = static_cast<char*>(Hunk_AllocateTempMemory(bufferlen));
#endif

	// write the remaining lines
	buffer[bufferlen - 1] = 0;
	for (; l <= con.current; l++)
	{
		line = con.text + l % con.totallines * con.linewidth;
		for (int i = 0; i < con.linewidth; i++)
			buffer[i] = static_cast<char>(line[i] & 0xff);
		for (x = con.linewidth - 1; x >= 0; x--)
		{
			if (buffer[x] == ' ')
				buffer[x] = 0;
			else
				break;
		}
#ifdef _WIN32
		Q_strcat(buffer, bufferlen, "\r\n");
#else
		Q_strcat(buffer, bufferlen, "\n");
#endif
		FS_Write(buffer, strlen(buffer), f);
	}

#ifdef SP_GAME
	Z_Free(buffer);
	FS_FCloseFile(f);
}

/*
================
Con_ClearNotify
================
*/
void Con_ClearNotify()
{
#else
	Hunk_FreeTempMemory(buffer);
	FS_FCloseFile(f);
}

/*
================
Con_ClearNotify
================
*/
void Con_ClearNotify(void)
{
#endif
	for (int i = 0; i < NUM_CON_TIMES; i++)
	{
		con.times[i] = 0;
	}
}

/*
================
Con_CheckResize

If the line width has changed, reformat the buffer.
================
*/
/*
===========================
Con_CheckResize
- Resizes the console text buffer when resolution changes.
- Fixed MSVC C6262 by moving large tbuf buffer off the stack.
===========================
*/
/*
================
Con_CheckResize

If the line width has changed, reformat the buffer.
================
*/void Con_CheckResize(void)
{
	int i = 0;

#ifdef SP_GAME
	/* Allocate large temporary buffer once (avoids C6262 stack overflow) */
	static short* tbuf = nullptr;

	if (tbuf == nullptr)
	{
		tbuf = static_cast<short*>(Z_Malloc(CON_TEXTSIZE * sizeof(short),
			TAG_TEMP_WORKSPACE,
			qfalse));
		if (tbuf == nullptr)
		{
			Com_Printf("^1Con_CheckResize: Failed to allocate tbuf\n");
			return;
		}
	}
#else
	// Move large buffer off stack → static scratch (console is single-threaded)
	static short tbuf[CON_TEXTSIZE];
#endif

	// Compute new width
	int width = (cls.glconfig.vidWidth / SMALLCHAR_WIDTH) - 2;

	// No change
	if (width == con.linewidth)
	{
		return;
	}

	// Video not initialized yet
	if (width < 1)
	{
		/* Video not initialized yet */
		con.xadjust = 1.0f;
		con.yadjust = 1.0f;

		width = DEFAULT_CONSOLE_WIDTH;
		con.linewidth = width;
#ifdef SP_GAME
		con.totallines = CON_TEXTSIZE / con.linewidth;
#else
		con.totallines = (CON_TEXTSIZE / con.linewidth);
#endif

		for (i = 0; i < CON_TEXTSIZE; i++)
		{
			con.text[i] = (ColorIndex(COLOR_WHITE) << 8) | ' ';
		}
	}
	else
	{
		/* Wide-screen centering */
		con.xadjust = 640.0f / cls.glconfig.vidWidth;
		con.yadjust = 480.0f / cls.glconfig.vidHeight;

		const int oldwidth = con.linewidth;
		const int oldtotallines = con.totallines;

		con.linewidth = width;
#ifdef SP_GAME
		con.totallines = CON_TEXTSIZE / con.linewidth;
#else
		con.totallines = (CON_TEXTSIZE / con.linewidth);
#endif

		int numlines = oldtotallines;
		if (con.totallines < numlines)
		{
			numlines = con.totallines;
		}

		int numchars = oldwidth;
		if (con.linewidth < numchars)
		{
			numchars = con.linewidth;
		}

		/* Copy old console text into temporary buffer */
		Com_Memcpy(tbuf, con.text, CON_TEXTSIZE * sizeof(short));

		/* Clear console text */
		for (i = 0; i < CON_TEXTSIZE; i++)
		{
			con.text[i] = (ColorIndex(COLOR_WHITE) << 8) | ' ';
		}

		/* Reflow text into new width */
		for (i = 0; i < numlines; i++)
		{
			for (int j = 0; j < numchars; j++)
			{
				con.text[(con.totallines - 1 - i) * con.linewidth + j] =
					tbuf[((con.current - i + oldtotallines) % oldtotallines) * oldwidth + j];
			}
		}

		Con_ClearNotify();
	}

	con.current = con.totallines - 1;
	con.display = con.current;
}

/*
==================
Cmd_CompleteTxtName
==================
*/
static void Cmd_CompleteTxtName(char* args, const int argNum)
{
	if (argNum == 2)
		Field_CompleteFilename("", "txt", qfalse, qtrue);
}

/*
================
Con_Init
================
*/
#ifdef SP_GAME
void Con_Init()
{
	con_notifytime = Cvar_Get("con_notifytime", "3", 0);
	con_conspeed = Cvar_Get("scr_conspeed", "3", 0);
#else
void Con_Init(void)
{
	con_notifytime = Cvar_Get("con_notifytime", "3", 0,
		"How many seconds notify messages should be shown before they fade away");
	con_conspeed = Cvar_Get("scr_conspeed", "3", 0, "Console open/close speed");
#endif
	Cvar_CheckRange(con_conspeed, 1.0f, 100.0f, qfalse);

#ifdef SP_GAME
	con_opacity = Cvar_Get("con_opacity", "0.8", CVAR_ARCHIVE_ND);
	con_autoclear = Cvar_Get("con_autoclear", "1", CVAR_ARCHIVE_ND);
	con_DebugSaberCombat = Cvar_Get("g_DebugSaberCombat", "0", CVAR_ARCHIVE_ND);
#else
	con_opacity = Cvar_Get("con_opacity", "0.8", CVAR_ARCHIVE_ND, "Opacity of console background");
	con_autoclear = Cvar_Get("con_autoclear", "1", CVAR_ARCHIVE_ND, "Automatically clear console input on close");
	con_DebugSaberCombat = Cvar_Get("g_DebugSaberCombat", "0", CVAR_ARCHIVE_ND, "Debug saber combat mode activated");
#endif

	Field_Clear(&g_consoleField);
	g_consoleField.widthInChars = g_console_field_width;
	for (int i = 0; i < COMMAND_HISTORY; i++)
	{
		Field_Clear(&historyEditLines[i]);
		historyEditLines[i].widthInChars = g_console_field_width;
	}

#ifdef SP_GAME
	Cmd_AddCommand("toggleconsole", Con_ToggleConsole_f);
	Cmd_AddCommand("togglemenu", Con_ToggleMenu_f);
	Cmd_AddCommand("clear", Con_Clear_f);
	Cmd_AddCommand("condump", Con_Dump_f);
#else
	Cmd_AddCommand("toggleconsole", Con_ToggleConsole_f, "Show/hide console");
	Cmd_AddCommand("togglemenu", Con_ToggleMenu_f, "Show/hide the menu");
	Cmd_AddCommand("messagemode", Con_MessageMode_f, "Global Chat");
	Cmd_AddCommand("messagemode2", Con_MessageMode2_f, "Team Chat");
	Cmd_AddCommand("messagemode3", Con_MessageMode3_f, "Private Chat with Target Player");
	Cmd_AddCommand("messagemode4", Con_MessageMode4_f, "Private Chat with Last Attacker");
	Cmd_AddCommand("clear", Con_Clear_f, "Clear console text");
	Cmd_AddCommand("condump", Con_Dump_f, "Dump console text to file");
#endif
	Cmd_SetCommandCompletionFunc("condump", Cmd_CompleteTxtName);
}

#ifdef SP_GAME
/*
===============
Con_Linefeed
===============
*/
static void Con_Linefeed()
{
	// mark time for transparent overlay
	if (con.current >= 0)
		con.times[con.current % NUM_CON_TIMES] = cls.realtime;
#else
/*
================
Con_Shutdown
================
*/
void Con_Shutdown(void)
{
	Cmd_RemoveCommand("toggleconsole");
	Cmd_RemoveCommand("togglemenu");
	Cmd_RemoveCommand("messagemode");
	Cmd_RemoveCommand("messagemode2");
	Cmd_RemoveCommand("messagemode3");
	Cmd_RemoveCommand("messagemode4");
	Cmd_RemoveCommand("clear");
	Cmd_RemoveCommand("condump");
}

/*
===============
Con_Linefeed
===============
*/
static void Con_Linefeed(const qboolean skipnotify)
{
	// mark time for transparent overlay
	if (con.current >= 0)
	{
		if (skipnotify)
			con.times[con.current % NUM_CON_TIMES] = 0;
		else
			con.times[con.current % NUM_CON_TIMES] = cls.realtime;
	}
#endif

	con.x = 0;
	if (con.display == con.current)
		con.display++;
	con.current++;
	for (int i = 0; i < con.linewidth; i++)
		con.text[con.current % con.totallines * con.linewidth + i] = ColorIndex(COLOR_WHITE) << 8 | ' ';
}

#ifdef SP_GAME
/*
================
CL_ConsolePrint

Handles cursor positioning, line wrapping, etc
All console printing must go through this in order to be logged to disk
If no console is visible, the text will appear at the top of the game window
================
*/
/*
===========================
CL_ConsolePrint
- Prints text to the console buffer.
- Fixed MSVC C6386 by adding bounds checks on con.x and con.current.
===========================
*/
void CL_ConsolePrint(char* txt)
{
	int c = 0;
	int l = 0;

	/* Skip printing if cl_noprint is active (unless debug override) */
	if (cl_noprint && cl_noprint->integer)
	{
		if (con_DebugSaberCombat->integer != 0)
		{
#else
// -----------------------------------------------------------------------------
// CL_ConsolePrint
//
// Append text to the in‑game console buffer with color escape handling and
// word‑wrapping. This version is modernized, fully commented, and hardened
// against MSVC static analysis warnings (C6386/C6011/C6262).
//
// Changes made (behaviour preserved unless noted):
//  - Added NULL checks for input pointers.
//  - Ensured console geometry is valid before writing (prevents out-of-bounds).
//  - Bounds-checked every write into con.text to eliminate buffer overrun.
//  - Used explicit qtrue/qfalse ternaries where qboolean values are set/read.
//  - Added explanatory comments and kept original logic/flow intact.
//  - No asserts; debug prints used where appropriate.
// -----------------------------------------------------------------------------
void CL_ConsolePrint(const char* txt)
{
	// Safety: validate input pointer
	if (txt == NULL)
	{
		Com_Printf("CL_ConsolePrint: NULL txt\n");
		return;
	}

	int c = 0;
	int l = 0;
	qboolean skipnotify = qfalse;

	// TTimo - prefix for text that shows up in console but not in notify
	if (Q_strncmp(txt, "[skipnotify]", 12) == 0)
	{
		skipnotify = qtrue;
		txt += 12;
	}

	if (txt[0] == '*')
	{
		skipnotify = qtrue;
		txt += 1;
	}

	// For some demos we don't want to ever show anything on the console
	if (cl_noprint != NULL && cl_noprint->integer != 0)
	{
		if (con_DebugSaberCombat != NULL && con_DebugSaberCombat->integer != 0)
		{
			// Always print when debug is on (preserve original behaviour)
			skipnotify = (skipnotify == qtrue) ? qtrue : qfalse;
#endif
			/* Debug override: always print */
		}
		else
		{
			return;
		}
	}

	/* Initialize console if needed */
	if (con.initialized == qfalse)
	{
		con.color[0] = 1.0f;
		con.color[1] = 1.0f;
		con.color[2] = 1.0f;
		con.color[3] = 1.0f;

		con.linewidth = -1;
		Con_CheckResize();
		con.initialized = qtrue;
	}

#ifdef SP_GAME
	int color = ColorIndex(COLOR_WHITE);

	while ((c = static_cast<unsigned char>(*txt)) != 0)
	{
		/* Handle ^1 ^2 ^3 color codes */
		if (Q_IsColorString(reinterpret_cast<unsigned char*>(txt)))
		{
#else
	// If geometry is still invalid for any reason, attempt to fix and bail safely
	if (con.linewidth <= 0 || con.totallines <= 0)
	{
		Com_Printf("CL_ConsolePrint: invalid console geometry (linewidth=%d totallines=%d)\n",
			con.linewidth, con.totallines);
		Con_CheckResize();
		if (con.linewidth <= 0 || con.totallines <= 0)
		{
			// Give up rather than risk buffer overrun
			return;
		}
	}

	int color = ColorIndex(COLOR_WHITE);

	// Walk the input string
	while ((c = (int)(unsigned char)(*txt)) != 0)
	{
		// Color escape handling
		if (Q_IsColorString(txt))
		{
#endif
			color = ColorIndex(*(txt + 1));
			txt += 2;
			continue;
		}

#ifdef SP_GAME
		/* Count word length */
		for (l = 0; l < con.linewidth; l++)
		{
			if (txt[l] <= ' ')
			{
				break;
			}
		}

		/* Word wrap */
		if ((l != con.linewidth) && (con.x + l >= con.linewidth))
		{
			Con_Linefeed();
		}

		txt++;

		switch (c)
		{
		case '\n':
			Con_Linefeed();
#else
		// Count word length for wrapping (do not read past end)
		l = 0;
		for (; l < con.linewidth; ++l)
		{
			// If we hit end of string, break
			if (txt[l] == '\0' || txt[l] <= ' ')
			{
				break;
			}
		}

		// Word wrap: if the word won't fit on the current line, advance line
		if (l != con.linewidth && (con.x + l) >= con.linewidth)
		{
			Con_Linefeed(skipnotify);
		}

		// Advance input pointer (we will handle the character in switch)
		txt++;

		switch (c)
		{
		case '\n':
			Con_Linefeed(skipnotify);
#endif
			break;

		case '\r':
			con.x = 0;
			break;

		default:
		{
			/* Bounds safety: prevent negative or overflow indices */
			if (con.current < 0)
			{
				con.current = 0;
			}

			const int safeLine = con.current % con.totallines;

#ifdef SP_GAME
			if (con.x < 0)
			{
				con.x = 0;
			}
			if (con.x >= con.linewidth)
			{
				Con_Linefeed();
				con.x = 0;
			}

			const int index = (safeLine * con.linewidth) + con.x;

			/* Final safety check before writing */
			if (index >= 0 && index < CON_TEXTSIZE)
			{
				con.text[index] = (color << 8) | c;
			}
			else
			{
				/* Debug print instead of assert */
				Com_Printf("^1CL_ConsolePrint: index %d out of bounds\n", index);
			}

			con.x++;

			if (con.x >= con.linewidth)
			{
				Con_Linefeed();
				con.x = 0;
#else
			const int index = safeLine * con.linewidth + con.x;

			// Bounds check before writing to avoid buffer overrun
			if (index < 0 || index >= CON_TEXTSIZE)
			{
				// If out of bounds, force a linefeed and recompute
				Con_Linefeed(skipnotify);

				// Recompute safe indices after linefeed
				if (con.current < 0)
				{
					con.current = 0;
				}
				const int y2 = con.current % con.totallines;
				const int writeIndex2 = y2 * con.linewidth + con.x;

				if (writeIndex2 < 0 || writeIndex2 >= CON_TEXTSIZE)
				{
					// If still invalid, print debug and skip this character
					Com_Printf("CL_ConsolePrint: writeIndex out of range (%d)\n", writeIndex2);
					break;
				}

				con.text[writeIndex2] = (short)((color << 8) | c);
				con.x++;
				if (con.x >= con.linewidth)
				{
					Con_Linefeed(skipnotify);
				}
			}
			else
			{
				// Normal, safe write
				con.text[index] = (short)((color << 8) | c);
				con.x++;
				if (con.x >= con.linewidth)
				{
					Con_Linefeed(skipnotify);
				}
#endif
			}
			break;
		}
		} // switch
	} // while

	/* Mark time for transparent overlay */
	if (con.current >= 0)
	{
#ifndef SP_GAME
		if (skipnotify == qtrue)
		{
			int prev = (con.current % NUM_CON_TIMES) - 1;
			if (prev < 0)
			{
				prev = NUM_CON_TIMES - 1;
			}
			con.times[prev] = 0;
		}
		else
		{
#endif
		con.times[con.current % NUM_CON_TIMES] = cls.realtime;
	}
}

#ifdef SP_GAME
/*
==============================================================================

DRAWING

==============================================================================
*/

/*
================
Con_DrawInput

Draw the editline after a ] prompt
================
*/
static void Con_DrawInput()
{
	if (cls.state != CA_DISCONNECTED && !(Key_GetCatcher() & KEYCATCH_CONSOLE))
	{
		return;
	}

	const int y = con.vislines - SMALLCHAR_HEIGHT * (re.Language_IsAsian() ? 1.5 : 2);

	re.SetColor(con.color);

	SCR_DrawSmallChar(con.xadjust + 1 * SMALLCHAR_WIDTH, y, CONSOLE_PROMPT_CHAR);

	Field_Draw(&g_consoleField, con.xadjust + 2 * SMALLCHAR_WIDTH, y,
		SCREEN_WIDTH - 3 * SMALLCHAR_WIDTH, qtrue, qtrue);
}

/*
================
Con_DrawNotify

Draws the last few lines of output transparently over the game top
================
*/
void Con_DrawNotify()
{
	int x = 0;

	int currentColor = 7;
	re.SetColor(g_color_table[currentColor]);
#else
}

/*
==============================================================================

DRAWING

==============================================================================
*/

/*
================
Con_DrawInput

Draw the editline after a ] prompt
================
*/
static void Con_DrawInput(void)
{
	if (cls.state != CA_DISCONNECTED && !(Key_GetCatcher() & KEYCATCH_CONSOLE))
	{
		return;
	}

	const int y = con.vislines - SMALLCHAR_HEIGHT * (re->Language_IsAsian() ? 1.5 : 2);

	re->SetColor(con.color);

	SCR_DrawSmallChar(static_cast<int>(con.xadjust + 1 * SMALLCHAR_WIDTH), y, CONSOLE_PROMPT_CHAR);

	Field_Draw(&g_consoleField, static_cast<int>(con.xadjust + 2 * SMALLCHAR_WIDTH), y,
		SCREEN_WIDTH - 3 * SMALLCHAR_WIDTH, qtrue, qtrue);
}

/*
================
Con_DrawNotify

Draws the last few lines of output transparently over the game top
================
*/
void Con_DrawNotify(void)
{
	int x = 0;

	int currentColor = 7;
	re->SetColor(g_color_table[currentColor]);
#endif

	int v = 0;
	for (int i = con.current - NUM_CON_TIMES + 1; i <= con.current; i++)
	{
		if (i < 0)
			continue;
		int time = con.times[i % NUM_CON_TIMES];
		if (time == 0)
			continue;
		time = cls.realtime - time;
		if (time > con_notifytime->value * 1000)
			continue;
		const short* text = con.text + i % con.totallines * con.linewidth;

#ifdef SP_GAME
		// asian language needs to use the new font system to print glyphs...
		//
		// (ignore colours since we're going to print the whole thing as one string)
		//
		if (re.Language_IsAsian())
		{
			const int iFontIndex = re.RegisterFont("ocr_a"); // this seems naughty
			const float fFontScale = 0.75f * con.yadjust;
			const int iPixelHeightToAdvance = 2 + 1.3 / con.yadjust * re.Font_HeightPixels(iFontIndex, fFontScale);
#else
		if (cl.snap.ps.pm_type != PM_INTERMISSION && Key_GetCatcher() & (KEYCATCH_UI | KEYCATCH_CGAME))
		{
			continue;
		}

		if (!cl_conXOffset)
		{
			cl_conXOffset = Cvar_Get("cl_conXOffset", "0", 0);
		}

		// asian language needs to use the new font system to print glyphs...
		//
		// (ignore colours since we're going to print the whole thing as one string)
		//
		if (re->Language_IsAsian())
		{
			static int iFontIndex = re->RegisterFont("ocr_a"); // this seems naughty
			const float fFontScale = 0.75f * con.yadjust;
			const int iPixelHeightToAdvance = 2 + 1.3 / con.yadjust * re->Font_HeightPixels(iFontIndex, fFontScale);
#endif
			// for asian spacing, since we don't want glyphs to touch.

			// concat the text to be printed...
			//
			char sTemp[4096] = { 0 }; // ott
			for (x = 0; x < con.linewidth; x++)
			{
				if ((text[x] >> 8 & Q_COLOR_BITS) != currentColor)
				{
					currentColor = text[x] >> 8 & Q_COLOR_BITS;
					strcat(sTemp, va("^%i", text[x] >> 8 & Q_COLOR_BITS));
				}
				strcat(sTemp, va("%c", text[x] & 0xFF));
			}
			//
			// and print...
			//
#ifdef SP_GAME
			re.Font_DrawString(con.xadjust * (con.xadjust + 1 * SMALLCHAR_WIDTH/*aesthetics*/), con.yadjust * v, sTemp,
				g_color_table[currentColor], iFontIndex, -1, fFontScale);
#else
			re->Font_DrawString(
				cl_conXOffset->integer + con.xadjust * (con.xadjust + 1 * SMALLCHAR_WIDTH/*aesthetics*/),
				con.yadjust * v, sTemp, g_color_table[currentColor], iFontIndex, -1, fFontScale);
#endif

			v += iPixelHeightToAdvance;
		}
		else
		{
			for (x = 0; x < con.linewidth; x++)
			{
				if ((text[x] & 0xff) == ' ')
				{
					continue;
				}
				if ((text[x] >> 8 & Q_COLOR_BITS) != currentColor)
				{
					currentColor = text[x] >> 8 & Q_COLOR_BITS;
#ifdef SP_GAME
					re.SetColor(g_color_table[currentColor]);
				}
				SCR_DrawSmallChar(con.xadjust + (x + 1) * SMALLCHAR_WIDTH, v, text[x] & 0xff);
			}
			v += SMALLCHAR_HEIGHT;
		}
	}

	re.SetColor(nullptr);
#else
					re->SetColor(g_color_table[currentColor]);
				}
				if (!cl_conXOffset)
				{
					cl_conXOffset = Cvar_Get("cl_conXOffset", "0", 0);
				}
				SCR_DrawSmallChar(static_cast<int>(cl_conXOffset->integer + con.xadjust + (x + 1) * SMALLCHAR_WIDTH), v,
					text[x] & 0xff);
			}

			v += SMALLCHAR_HEIGHT;
		}
	}

	re->SetColor(nullptr);

	if (Key_GetCatcher() & (KEYCATCH_UI | KEYCATCH_CGAME))
	{
		return;
	}

	// draw the chat line
	if (Key_GetCatcher() & KEYCATCH_MESSAGE)
	{
		const char* chattext = nullptr;
		int skip = 0;
		if (chat_team)
		{
			chattext = SE_GetString("MP_SVGAME", "SAY_TEAM");
			SCR_DrawBigString(8, v, chattext, 1.0f, qfalse);
			skip = strlen(chattext) + 1;
		}
		else
		{
			chattext = SE_GetString("MP_SVGAME", "SAY");
			SCR_DrawBigString(8, v, chattext, 1.0f, qfalse);
			skip = strlen(chattext) + 1;
		}

		Field_BigDraw(&chatField, skip * BIGCHAR_WIDTH, v,
			SCREEN_WIDTH - (skip + 1) * BIGCHAR_WIDTH, qtrue, qtrue);

		v += BIGCHAR_HEIGHT;
	}
#endif
}

/*
================
Con_DrawSolidConsole

Draws the console with the solid background
================
*/
static void Con_DrawSolidConsole(const float frac)
{
	int x = 0;

#ifdef SP_GAME
	int lines = cls.glconfig.vidHeight * frac;
#else
	int lines = static_cast<int>(cls.glconfig.vidHeight * frac);
#endif
	if (lines <= 0)
		return;

	if (lines > cls.glconfig.vidHeight)
		lines = cls.glconfig.vidHeight;

	// draw the background
#ifdef SP_GAME
	int y = frac * SCREEN_HEIGHT - 2;
#else
	int y = static_cast<int>(frac * SCREEN_HEIGHT - 2);
#endif
	if (y < 1)
	{
		y = 0;
	}
	else
	{
		// draw the background at full opacity only if fullscreen
		if (frac < 1.0f)
		{
			vec4_t con_color{};
			MAKERGBA(con_color, 1.0f, 1.0f, 1.0f, Com_Clamp(0.0f, 1.0f, con_opacity->value));
#ifdef SP_GAME
			re.SetColor(con_color);
		}
		else
		{
			re.SetColor(nullptr);
		}
		SCR_DrawPic(0, 0, SCREEN_WIDTH, y, cls.consoleShader);
	}

	// draw the bottom bar and version number

	re.SetColor(console_color);
	re.DrawStretchPic(0, y, SCREEN_WIDTH, 2, 0, 0, 0, 0, cls.whiteShader);

	int i = strlen(Q3_VERSION);

	for (x = 0; x < i; x++)
	{
		SCR_DrawSmallChar(cls.glconfig.vidWidth - (i - x + 1) * SMALLCHAR_WIDTH,
			lines - (SMALLCHAR_HEIGHT + SMALLCHAR_HEIGHT / 2), Q3_VERSION[x]);
#else
			re->SetColor(con_color);
		}
		else
		{
			re->SetColor(nullptr);
		}
		SCR_DrawPic(0, 0, SCREEN_WIDTH, static_cast<float>(y), cls.consoleShader);
	}

	// draw the bottom bar and version number

	re->SetColor(console_color);
	re->DrawStretchPic(0, y, SCREEN_WIDTH, 2, 0, 0, 0, 0, cls.whiteShader);

	int i = strlen(JK_VERSION);

	for (x = 0; x < i; x++)
	{
		SCR_DrawSmallChar(cls.glconfig.vidWidth - (i - x + 1) * SMALLCHAR_WIDTH,
			lines - (SMALLCHAR_HEIGHT + SMALLCHAR_HEIGHT / 2), JK_VERSION[x]);
#endif
	}

	// draw the text
	con.vislines = lines;
	int rows = (lines - SMALLCHAR_WIDTH) / SMALLCHAR_WIDTH; // rows of text to draw

	y = lines - SMALLCHAR_HEIGHT * 3;

	// draw from the bottom up
	if (con.display != con.current)
	{
		// draw arrows to show the buffer is backscrolled
#ifdef SP_GAME
		re.SetColor(console_color);
		for (x = 0; x < con.linewidth; x += 4)
			SCR_DrawSmallChar(con.xadjust + (x + 1) * SMALLCHAR_WIDTH, y, '^');
#else
		re->SetColor(console_color);
		for (x = 0; x < con.linewidth; x += 4)
			SCR_DrawSmallChar(static_cast<int>(con.xadjust + (x + 1) * SMALLCHAR_WIDTH), y, '^');
#endif
		y -= SMALLCHAR_HEIGHT;
		rows--;
	}

	int row = con.display;

	if (con.x == 0)
	{
		row--;
	}

	int currentColor = 7;
#ifdef SP_GAME
	re.SetColor(g_color_table[currentColor]);

	int iFontIndexForAsian = 0;
#else
	re->SetColor(g_color_table[currentColor]);

	static int iFontIndexForAsian = 0;
#endif
	// kinda tacky, this just gets the first registered font, since Asian stuff ignores the contents anyway
	const float fFontScaleForAsian = 0.75f * con.yadjust;
	int iPixelHeightToAdvance = SMALLCHAR_HEIGHT;
#ifdef SP_GAME
	if (re.Language_IsAsian())
	{
		if (!iFontIndexForAsian)
		{
			iFontIndexForAsian = re.RegisterFont("ocr_a"); // must be a font that's used elsewhere
		}
		iPixelHeightToAdvance = 1.3 / con.yadjust * re.Font_HeightPixels(iFontIndexForAsian, fFontScaleForAsian);
#else
	if (re->Language_IsAsian())
	{
		if (!iFontIndexForAsian)
		{
			iFontIndexForAsian = re->RegisterFont("ocr_a");
		}
		iPixelHeightToAdvance = 1.3 / con.yadjust * re->Font_HeightPixels(iFontIndexForAsian, fFontScaleForAsian);
#endif
		// for asian spacing, since we don't want glyphs to touch.
	}

	for (i = 0; i < rows; i++, y -= iPixelHeightToAdvance, row--)
	{
		if (row < 0)
			break;
		if (con.current - row >= con.totallines)
		{
			// past scrollback wrap point
			continue;
		}

		const short* text = con.text + row % con.totallines * con.linewidth;

		// asian language needs to use the new font system to print glyphs...
		//
		// (ignore colours since we're going to print the whole thing as one string)
		//
#ifdef SP_GAME
		if (re.Language_IsAsian())
		{
#else
		if (re->Language_IsAsian())
		{
#endif
			// concat the text to be printed...
			//
			char sTemp[4096] = { 0 }; // ott
			for (x = 0; x < con.linewidth; x++)
			{
				if ((text[x] >> 8 & Q_COLOR_BITS) != currentColor)
				{
					currentColor = text[x] >> 8 & Q_COLOR_BITS;
					strcat(sTemp, va("^%i", text[x] >> 8 & Q_COLOR_BITS));
				}
				strcat(sTemp, va("%c", text[x] & 0xFF));
			}
			//
			// and print...
			//
#ifdef SP_GAME
			re.Font_DrawString(con.xadjust * (con.xadjust + 1 * SMALLCHAR_WIDTH/*(aesthetics)*/), con.yadjust * y,
				sTemp, g_color_table[currentColor], iFontIndexForAsian, -1, fFontScaleForAsian);
#else
			re->Font_DrawString(con.xadjust * (con.xadjust + 1 * SMALLCHAR_WIDTH/*(aesthetics)*/), con.yadjust * y,
				sTemp, g_color_table[currentColor], iFontIndexForAsian, -1, fFontScaleForAsian);
#endif
		}
		else
		{
			for (x = 0; x < con.linewidth; x++)
			{
				if ((text[x] & 0xff) == ' ')
				{
					continue;
				}

				if ((text[x] >> 8 & Q_COLOR_BITS) != currentColor)
				{
					currentColor = text[x] >> 8 & Q_COLOR_BITS;
#ifdef SP_GAME
					re.SetColor(g_color_table[currentColor]);
				}
				SCR_DrawSmallChar(con.xadjust + (x + 1) * SMALLCHAR_WIDTH, y, text[x] & 0xff);
			}
		}
	}

	// draw the input prompt, user text, and cursor if desired
	Con_DrawInput();

	re.SetColor(nullptr);
}

/*
==================
Con_DrawConsole
==================
*/
void Con_DrawConsole()
{
#else
					re->SetColor(g_color_table[currentColor]);
				}
				SCR_DrawSmallChar(static_cast<int>(con.xadjust + (x + 1) * SMALLCHAR_WIDTH), y, text[x] & 0xff);
			}
		}
	}

	// draw the input prompt, user text, and cursor if desired
	Con_DrawInput();

	re->SetColor(nullptr);
}

/*
==================
Con_DrawConsole
==================
*/
void Con_DrawConsole(void)
{
#endif
	// check for console width changes from a vid mode change
	Con_CheckResize();

	// if disconnected, render console full screen
	if (cls.state == CA_DISCONNECTED)
	{
#ifdef SP_GAME
		if (!(Key_GetCatcher() & KEYCATCH_UI))
		{
#else
		if (!(Key_GetCatcher() & (KEYCATCH_UI | KEYCATCH_CGAME)))
		{
#endif
			Con_DrawSolidConsole(1.0);
			return;
		}
	}

	if (con.displayFrac)
	{
		Con_DrawSolidConsole(con.displayFrac);
	}
	else
	{
		// draw notify lines
		if (cls.state == CA_ACTIVE)
		{
			Con_DrawNotify();
		}
	}
}

//================================================================

/*
==================
Con_RunConsole

Scroll it up or down
==================
*/
#ifdef SP_GAME
void Con_RunConsole()
{
#else
void Con_RunConsole(void)
{
#endif
	// decide on the destination height of the console
	if (Key_GetCatcher() & KEYCATCH_CONSOLE)
		con.finalFrac = 0.5; // half screen
	else
		con.finalFrac = 0; // none visible

	// scroll towards the destination height
	if (con.finalFrac < con.displayFrac)
	{
#ifdef SP_GAME
		con.displayFrac -= con_conspeed->value * cls.realFrametime * 0.001;
#else
		con.displayFrac -= con_conspeed->value * static_cast<float>(cls.realFrametime * 0.001);
#endif
		if (con.finalFrac > con.displayFrac)
			con.displayFrac = con.finalFrac;
	}
	else if (con.finalFrac > con.displayFrac)
	{
#ifdef SP_GAME
		con.displayFrac += con_conspeed->value * cls.realFrametime * 0.001;
#else
		con.displayFrac += con_conspeed->value * static_cast<float>(cls.realFrametime * 0.001);
#endif
		if (con.finalFrac < con.displayFrac)
			con.displayFrac = con.finalFrac;
	}
}

#ifdef SP_GAME
void Con_PageUp()
{
#else
void Con_PageUp(void)
{
#endif
	con.display -= 2;
	if (con.current - con.display >= con.totallines)
	{
		con.display = con.current - con.totallines + 1;
	}
}

#ifdef SP_GAME
void Con_PageDown()
{
#else
void Con_PageDown(void)
{
#endif
	con.display += 2;
	if (con.display > con.current)
	{
		con.display = con.current;
	}
}

#ifdef SP_GAME
void Con_Top()
{
#else
void Con_Top(void)
{
#endif
	con.display = con.totallines;
	if (con.current - con.display >= con.totallines)
	{
		con.display = con.current - con.totallines + 1;
	}
}

#ifdef SP_GAME
void Con_Bottom()
{
	con.display = con.current;
}

void Con_Close()
{
#else
void Con_Bottom(void)
{
	con.display = con.current;
}

void Con_Close(void)
{
	if (!com_cl_running->integer)
	{
		return;
	}
#endif
	Field_Clear(&g_consoleField);
	Con_ClearNotify();
	Key_SetCatcher(Key_GetCatcher() & ~KEYCATCH_CONSOLE);
	con.finalFrac = 0; // none visible
	con.displayFrac = 0;
}
