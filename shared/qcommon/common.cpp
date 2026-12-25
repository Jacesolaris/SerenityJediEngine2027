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
// common.c -- misc functions used in client and server

#include "qcommon/q_shared.h"
#include "q_profile.h"
#include "qcommon/qcommon.h"
#include "qcommon/sstring.h"	// to get Gil's string class, because MS's doesn't compile properly in here
#endif
// common.c -- misc functions used in client and server

#include "qcommon/stringed_ingame.h"
#ifdef SP_GAME
#include "qcommon/stv_version.h"
#else
#include "q_profile.h"
#include "qcommon/cm_public.h"
#include "qcommon/game_version.h"
#include "server/NPCNav/navigator.h"
#endif
#include "../shared/sys/sys_local.h"
#ifndef SP_GAME
#include <vector>
#endif
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#ifdef SP_GAME
// Because renderer.
#include "rd-common/tr_public.h"
#include <qcommon\q_color.h>
extern refexport_t re;

static fileHandle_t logfile;
static fileHandle_t speedslog;
static fileHandle_t camerafile;
#else
FILE* debuglogfile;
fileHandle_t logfile;
#endif
fileHandle_t com_journalFile; // events are written here
fileHandle_t com_journalDataFile; // config files are written here

cvar_t* com_speeds;
cvar_t* com_developer;
#ifndef SP_GAME
cvar_t* com_dedicated;
#endif
cvar_t* com_timescale;
cvar_t* com_fixedtime;
#ifndef SP_GAME
cvar_t* com_journal;
cvar_t* com_timedemo;
#endif
cvar_t* com_sv_running;
cvar_t* com_cl_running;
cvar_t* com_logfile; // 1 = buffer log, 2 = flush after each print
cvar_t* com_showtrace;

#ifndef SP_GAME
cvar_t* com_optvehtrace;

#ifdef G2_PERFORMANCE_ANALYSIS
cvar_t* com_G2Report;
#endif
#endif
cvar_t* com_version;
cvar_t* com_buildScript; // for automated data building scripts
cvar_t* com_bootlogo;
cvar_t* cl_paused;
cvar_t* sv_paused;
#ifdef SP_GAME
cvar_t* com_skippingcin;
cvar_t* com_speedslog; // 1 = buffer log, 2 = flush after each print
cvar_t* com_outcast;
cvar_t* com_homepath;
cvar_t* g_newgameplusJKA;
cvar_t* g_newgameplusJKO;
cvar_t* g_spskill;
cvar_t* r_cubeMapping;
cvar_t* r_cubeMappingBounces;
cvar_t* debugNPCFreeze;
#else
cvar_t* com_cameraMode;
cvar_t* com_homepath;
#endif
#ifndef _WIN32
cvar_t* com_ansiColor = NULL;
#endif
cvar_t* com_busyWait;

#ifdef SP_GAME
#ifdef G2_PERFORMANCE_ANALYSIS
cvar_t* com_G2Report;
#endif

cvar_t* com_affinity;

cvar_t* g_Weather;
cvar_t* com_rend2;
#else
cvar_t* com_affinity;
cvar_t* r_weather;
#endif

// com_speeds times
int time_game;
int time_frontend; // renderer frontend time
int time_backend; // renderer backend time

#ifdef SP_GAME
int timeInTrace;
int timeInPVSCheck;
int numTraces;

int com_frameTime;
int com_frameNumber = 0;
#else
cvar_t* com_rend2;

int com_frameTime;
int com_frameNumber;
#endif

qboolean com_errorEntered = qfalse;
qboolean com_fullyInitialized = qfalse;

char com_errorMessage[MAXPRINTMSG] = { 0 };

#ifdef SP_GAME
void Com_WriteConfig_f();
#else
void Com_WriteConfig_f(void);
#endif
//JLF

//============================================================================

static char* rd_buffer;
static int rd_buffersize;
static void (*rd_flush)(char* buffer);

void Com_BeginRedirect(char* buffer, const int buffersize, void (*flush)(char*))
{
	if (!buffer || !buffersize || !flush)
		return;
	rd_buffer = buffer;
	rd_buffersize = buffersize;
	rd_flush = flush;

	*rd_buffer = 0;
}

#ifdef SP_GAME
void Com_EndRedirect()
{
#else
void Com_EndRedirect(void)
{
#endif
	if (rd_flush)
	{
		rd_flush(rd_buffer);
	}

	rd_buffer = nullptr;
	rd_buffersize = 0;
	rd_flush = nullptr;
}
#ifdef SP_GAME
#if !defined(FINAL_BUILD) && defined(_WIN32)
#define OUTPUT_TO_BUILD_WINDOW
#endif
#endif

/*
=============
Com_Printf

Both client and server can use this, and it will output
to the apropriate place.

A raw string should NEVER be passed as fmt, because of "%f" type crashers.
=============
*/
void QDECL Com_Printf(const char* fmt, ...)
{
	va_list argptr;
	char msg[MAXPRINTMSG];
#ifndef SP_GAME
	static qboolean opening_qconsole = qfalse;
#endif

	va_start(argptr, fmt);
	Q_vsnprintf(msg, sizeof msg, fmt, argptr);
	va_end(argptr);

	if (rd_buffer)
	{
#ifdef SP_GAME
		if (strlen(msg) + strlen(rd_buffer) > static_cast<unsigned>(rd_buffersize - 1))
		{
			rd_flush(rd_buffer);
			*rd_buffer = 0;
		}
		Q_strcat(rd_buffer, strlen(rd_buffer), msg);
		return;
	}

	CL_ConsolePrint(msg);

	// echo to dedicated console and early console
	Sys_Print(msg);

#ifdef OUTPUT_TO_BUILD_WINDOW
	OutputDebugString(msg);
#endif

	// logfile
	if (com_logfile && com_logfile->integer)
	{
		// don't recurse while opening qconsole.log: with fs_debug 1, FS_FOpenFileWrite prints through Com_Printf,
		// logfile is still 0 there, and every print would open the file again until the stack overflows (as in MP)
		static qboolean opening_qconsole = qfalse;
#else
		if (strlen(msg) + strlen(rd_buffer) > static_cast<size_t>(static_cast<size_t>(rd_buffersize) - 1))
		{
			rd_flush(rd_buffer);
			*rd_buffer = 0;
		}
		Q_strcat(rd_buffer, rd_buffersize, msg);
		// TTimo nooo .. that would defeat the purpose
		//rd_flush(rd_buffer);
		//*rd_buffer = 0;
		return;
	}

#ifndef DEDICATED
	CL_ConsolePrint(msg);
#endif

	// echo to dedicated console and early console
	Sys_Print(msg);

	// logfile
	if (com_logfile && com_logfile->integer)
	{
#endif
		// TTimo: only open the qconsole.log if the filesystem is in an initialized state
		//   also, avoid recursing in the qconsole.log opening (i.e. if fs_debug is on)
		if (!logfile && FS_Initialized() && !opening_qconsole)
		{
#ifdef SP_GAME
			opening_qconsole = qtrue;
#else
			time_t aclock = 0;

			opening_qconsole = qtrue;

			time(&aclock);
			const tm* newtime = localtime(&aclock);
#endif
			logfile = FS_FOpenFileWrite("qconsole.log");

#ifdef SP_GAME
			if (logfile && com_logfile->integer > 1)
			{
				// force it to not buffer so we get valid
				// data even if we are crashing
				FS_ForceFlush(logfile);
			}
			opening_qconsole = qfalse;
		}
		if (logfile)
		{
			FS_Write(msg, strlen(msg), logfile);
		}
	}
#else
			if (logfile)
			{
				Com_Printf("logfile opened on %s\n", asctime(newtime));
				if (com_logfile->integer > 1)
				{
					// force it to not buffer so we get valid
					// data even if we are crashing
					FS_ForceFlush(logfile);
				}
			}
			else
			{
				Com_Printf("Opening qconsole.log failed!\n");
				Cvar_SetValue("logfile", 0);
			}
		}
		opening_qconsole = qfalse;
		if (logfile && FS_Initialized())
		{
			FS_Write(msg, strlen(msg), logfile);
		}
	}

#if defined(_WIN32) && defined(_DEBUG)
	if (*msg)
	{
		OutputDebugString(Q_CleanStr(msg));
		OutputDebugString("\n");
	}
#endif
#endif
}

/*
================
Com_DPrintf

A Com_Printf that only shows up if the "developer" cvar is set
================
*/
void QDECL Com_DPrintf(const char* fmt, ...)
{
	va_list argptr;
	char msg[MAXPRINTMSG];

	if (!com_developer || !com_developer->integer)
	{
		return; // don't confuse non-developers with techie stuff...
	}

	va_start(argptr, fmt);
	Q_vsnprintf(msg, sizeof msg, fmt, argptr);
	va_end(argptr);

	Com_Printf("%s", msg);
}

#ifdef SP_GAME
void Com_WriteCam(const char* text)
{
	static char mapname[MAX_QPATH];
	// camerafile
	if (!camerafile)
	{
		extern cvar_t* sv_mapname;

		//NOTE: always saves in working dir if using one...
		Com_sprintf(mapname, MAX_QPATH, "maps/%s_cam.map", sv_mapname->string);
		camerafile = FS_FOpenFileWrite(mapname);
	}

	if (camerafile)
	{
		FS_Printf(camerafile, "%s", text);
	}

	Com_Printf("%s\n", mapname);
}

void Com_FlushCamFile()
{
	if (!camerafile)
	{
		// nothing to flush, right?
		Com_Printf("No cam file available\n");
		return;
	}
	FS_ForceFlush(camerafile);
	FS_FCloseFile(camerafile);
	camerafile = 0;

	static char flushedMapname[MAX_QPATH];
	extern cvar_t* sv_mapname;
	Com_sprintf(flushedMapname, MAX_QPATH, "maps/%s_cam.map", sv_mapname->string);
	Com_Printf("flushed all cams to %s\n", flushedMapname);
}

/*
=============
Com_Error

Both client and server can use this, and it will
do the apropriate things.
=============
*/
void SG_Shutdown();
#ifdef JK2_MODE
extern void SCR_UnprecacheScreenshot();
#endif
#else
// Outputs to the VC / Windows Debug window (only in debug compile)
void QDECL Com_OPrintf(const char* fmt, ...)
{
	va_list argptr;
	char msg[MAXPRINTMSG];

	va_start(argptr, fmt);
	Q_vsnprintf(msg, sizeof msg, fmt, argptr);
	va_end(argptr);
#ifdef _WIN32
	OutputDebugString(msg);
#else
	printf("%s", msg);
#endif
}
#endif

/*
=============
Com_Error

Both client and server can use this, and it will
do the appropriate things.
=============
*/
void NORETURN QDECL Com_Error(int level, const char* fmt, ...)
{
	va_list argptr;
	static int lastErrorTime;
	static int errorCount;

	if (com_errorEntered)
	{
		Sys_Error("recursive error after: %s", com_errorMessage);
	}
	com_errorEntered = qtrue;

	// when we are running automated scripts, make sure we
	// know if anything failed
	if (com_buildScript && com_buildScript->integer)
	{
		level = ERR_FATAL;
	}

#ifndef SP_GAME
	// ERR_DROPs on dedicated drop to an interactive console
	// which doesn't make sense for dedicated as it's generally
	// run unattended
	if (com_dedicated && com_dedicated->integer)
	{
		level = ERR_FATAL;
	}
#endif

	// if we are getting a solid stream of ERR_DROP, do an ERR_FATAL
	const int currentTime = Sys_Milliseconds();
	if (currentTime - lastErrorTime < 100)
	{
		if (++errorCount > 3)
		{
			level = ERR_FATAL;
		}
	}
	else
	{
		errorCount = 0;
	}
	lastErrorTime = currentTime;

#ifdef SP_GAME
#ifdef JK2_MODE
	SCR_UnprecacheScreenshot();
#endif
#endif

	va_start(argptr, fmt);
	Q_vsnprintf(com_errorMessage, sizeof com_errorMessage, fmt, argptr);
	va_end(argptr);

#ifdef SP_GAME
	if (level != ERR_DISCONNECT)
	{
#else
	if (level != ERR_DISCONNECT && level != ERR_NEED_CD)
	{
#endif
		Cvar_Get("com_errorMessage", "", CVAR_ROM);
		//give com_errorMessage a default so it won't come back to life after a resetDefaults
		Cvar_Set("com_errorMessage", com_errorMessage);
	}

#ifdef SP_GAME
	SG_Shutdown(); // close any file pointers
	if (level == ERR_DISCONNECT || level == ERR_DROP)
	{
		throw level;
	}
	SV_Shutdown(va("Server fatal crashed: %s\n", com_errorMessage));
	CL_Shutdown();
#else
	if (level == ERR_DISCONNECT || level == ERR_SERVERDISCONNECT || level == ERR_DROP || level == ERR_NEED_CD)
	{
		throw level;
	}
	// (2026-12-09) The reason goes into the log first. On a listen server the shutdown below does not get to the error
	// dialog: the client goes down first, and the game module then frees its Ghoul2 models through a renderer that is
	// gone - the program crashes there, and the reason was neither shown nor written anywhere.
	Com_Printf("********************\nFATAL ERROR: %s\n********************\n", com_errorMessage);
	CL_Shutdown();
	SV_Shutdown(va("Server fatal crashed: %s\n", com_errorMessage));
#endif

	Com_Shutdown();

	Sys_Error("%s", com_errorMessage);
}

#ifdef SP_GAME
/*
=============
Com_Quit_f

Both client and server can use this, and it will
do the apropriate things.
=============
*/
void NORETURN Com_Quit_f()
{
#else
/*
=============
Com_Quit_f

Both client and server can use this, and it will
do the appropriate things.
=============
*/
void Com_Quit_f(void)
{
#endif
	// don't try to shutdown if we are in a recursive error
	if (!com_errorEntered)
	{
		SV_Shutdown("Server quit\n");
		CL_Shutdown();
		Com_Shutdown();
#ifdef SP_GAME
		FS_Shutdown();
	}
	Sys_Quit();
}

/*
============================================================================

COMMAND LINE FUNCTIONS

+ characters seperate the commandLine string into multiple console
command lines.

All of these are valid:

quake3 +set test blah +map test
quake3 set test blah+map test
quake3 set test blah + map test

============================================================================
*/

constexpr auto MAX_CONSOLE_LINES = 32;
#else
		FS_Shutdown(qtrue);
	}
	Sys_Quit();
}

/*
============================================================================

COMMAND LINE FUNCTIONS

+ characters separate the commandLine string into multiple console
command lines.

All of these are valid:

quake3 +set test blah +map test
quake3 set test blah+map test
quake3 set test blah + map test

============================================================================
*/

#define	MAX_CONSOLE_LINES	32
#endif
int com_numConsoleLines;
char* com_consoleLines[MAX_CONSOLE_LINES];

/*
==================
Com_ParseCommandLine

Break it up into multiple console lines
==================
*/
static void Com_ParseCommandLine(char* commandLine)
{
	int inq = 0;
	com_consoleLines[0] = commandLine;
	com_numConsoleLines = 1;

	while (*commandLine)
	{
		if (*commandLine == '"')
		{
			inq = ~inq;
		}
		// look for a + separating character
		// if commandLine came from a file, we might have real line seperators
		if (*commandLine == '+' && !inq || *commandLine == '\n' || *commandLine == '\r')
		{
			if (com_numConsoleLines == MAX_CONSOLE_LINES)
			{
				return;
			}
			com_consoleLines[com_numConsoleLines] = commandLine + 1;
			com_numConsoleLines++;
			*commandLine = 0;
		}
		commandLine++;
	}
}

#ifdef SP_GAME
/*
===================
Com_SafeMode

Check for "safe" on the command line, which will
skip loading of SerenityJediEngine2027-SP-default.cfg
===================
*/
qboolean Com_SafeMode()
{
#else
/*
===================
Com_SafeMode

Check for "safe" on the command line, which will
skip loading of SJE-mpconfig.cfg
===================
*/
qboolean Com_SafeMode(void)
{
#endif
	for (int i = 0; i < com_numConsoleLines; i++)
	{
		Cmd_TokenizeString(com_consoleLines[i]);
		if (!Q_stricmp(Cmd_Argv(0), "safe")
			|| !Q_stricmp(Cmd_Argv(0), "cvar_restart"))
		{
			com_consoleLines[i][0] = 0;
			return qtrue;
		}
	}
	return qfalse;
}

/*
===============
Com_StartupVariable

Searches for command line parameters that are set commands.
If match is not NULL, only that cvar will be looked for.
That is necessary because cddir and basedir need to be set
before the filesystem is started, but all other sets should
be after execing the config and default.
===============
*/
void Com_StartupVariable(const char* match)
{
	for (int i = 0; i < com_numConsoleLines; i++)
	{
		Cmd_TokenizeString(com_consoleLines[i]);
		if (strcmp(Cmd_Argv(0), "set") != 0)
		{
			continue;
		}

		const char* s = Cmd_Argv(1);

#ifdef SP_GAME
		if (!match || strcmp(s, match) == 0)
		{
			if (static_cast<unsigned>(Cvar_Flags(s)) == CVAR_NONEXISTENT)
				Cvar_Get(s, Cmd_ArgsFrom(2), CVAR_USER_CREATED);
			else
				Cvar_Set2(s, Cmd_ArgsFrom(2), qfalse);
		}
	}
}

/*
=================
Com_AddStartupCommands

Adds command line parameters as script statements
Commands are seperated by + signs

Returns qtrue if any late commands were added, which
will keep the demoloop from immediately starting
=================
*/
static qboolean Com_AddStartupCommands()
{
#else
		if (!match || strcmp(s, match) == 0)
			Cvar_User_Set(s, Cmd_ArgsFrom(2));
	}
}

/*
=================
Com_AddStartupCommands

Adds command line parameters as script statements
Commands are seperated by + signs

Returns qtrue if any late commands were added, which
will keep the demoloop from immediately starting
=================
*/
static qboolean Com_AddStartupCommands(void)
{
#endif
	qboolean added = qfalse;
	// quote every token, so args with semicolons can work
	for (int i = 0; i < com_numConsoleLines; i++)
	{
		if (!com_consoleLines[i] || !com_consoleLines[i][0])
		{
			continue;
		}

		// set commands won't override menu startup
		if (Q_stricmpn(com_consoleLines[i], "set", 3))
		{
			added = qtrue;
		}
		Cbuf_AddText(com_consoleLines[i]);
		Cbuf_AddText("\n");
	}

	return added;
}

//============================================================================

void Info_Print(const char* s)
{
#ifdef SP_GAME
	char key[512]{};

	if (*s == '\\')
		s++;
	while (*s)
	{
		char value[512]{};
#else
	// off the stack (C6262; 16 KB with value); console command only, not reentrant
	static char key[BIG_INFO_KEY];
	static char value[BIG_INFO_VALUE];
	memset(key, 0, sizeof(key)); // zeroed as the {} on the stack was

	if (*s == '\\')
		s++;
	while (*s)
	{
		memset(value, 0, sizeof(value)); // zeroed each pass as the {} on the stack was
#endif
		char* o = key;
		while (*s && *s != '\\')
			*o++ = *s++;

		const int l = o - key;
		if (l < 20)
		{
#ifdef SP_GAME
			memset(o, ' ', static_cast<size_t>(20) - l);
			key[20] = 0;
		}
		else
			*o = 0;
		Com_Printf("%s", key);
#else
			Com_Memset(o, ' ', static_cast<size_t>(20) - l);
			key[20] = 0;
		}
		else
			*o = 0;
		Com_Printf("%s ", key);
#endif

		if (!*s)
		{
			Com_Printf("MISSING VALUE\n");
			return;
		}

		o = value;
		s++;
		while (*s && *s != '\\')
			*o++ = *s++;
		*o = 0;

		if (*s)
			s++;
		Com_Printf("%s\n", value);
	}
}

/*
============
Com_StringContains
============
*/
#ifdef SP_GAME
static const char* Com_StringContains(const char* str1, const char* str2, const int casesensitive)
{
#else
static char* Com_StringContains(char* str1, char* str2, const int casesensitive)
{
#endif
	int j = 0;

	const int len = strlen(str1) - strlen(str2);
	for (int i = 0; i <= len; i++, str1++)
	{
		for (j = 0; str2[j]; j++)
		{
			if (casesensitive)
			{
				if (str1[j] != str2[j])
				{
					break;
				}
			}
			else
			{
				if (toupper(str1[j]) != toupper(str2[j]))
				{
					break;
				}
			}
		}
		if (!str2[j])
		{
			return str1;
		}
	}
	return nullptr;
}

/*
============
Com_Filter
============
*/
#ifdef SP_GAME
int Com_Filter(const char* filter, const char* name, const int casesensitive)
{
#else
int Com_Filter(char* filter, char* name, const int casesensitive)
{
#endif
	char buf[MAX_TOKEN_CHARS]{};
	int i = 0;

	while (*filter)
	{
		if (*filter == '*')
		{
			filter++;
			for (i = 0; *filter; i++)
			{
				if (*filter == '*' || *filter == '?') break;
				buf[i] = *filter;
				filter++;
			}
			buf[i] = '\0';
			if (strlen(buf))
			{
#ifdef SP_GAME
				const char* ptr = Com_StringContains(name, buf, casesensitive);
#else
				char* ptr = Com_StringContains(name, buf, casesensitive);
#endif
				if (!ptr) return qfalse;
				name = ptr + strlen(buf);
			}
		}
		else if (*filter == '?')
		{
			filter++;
			name++;
		}
		else if (*filter == '[' && *(filter + 1) == '[')
		{
			filter++;
		}
		else if (*filter == '[')
		{
			filter++;
			int found = qfalse;
			while (*filter && !found)
			{
				if (*filter == ']' && *(filter + 1) != ']') break;
				if (*(filter + 1) == '-' && *(filter + 2) && (*(filter + 2) != ']' || *(filter + 3) == ']'))
				{
					if (casesensitive)
					{
						if (*name >= *filter && *name <= *(filter + 2)) found = qtrue;
					}
					else
					{
						if (toupper(*name) >= toupper(*filter) &&
							toupper(*name) <= toupper(*(filter + 2)))
							found = qtrue;
					}
					filter += 3;
				}
				else
				{
					if (casesensitive)
					{
						if (*filter == *name) found = qtrue;
					}
					else
					{
						if (toupper(*filter) == toupper(*name)) found = qtrue;
					}
					filter++;
				}
			}
			if (!found) return qfalse;
			while (*filter)
			{
				if (*filter == ']' && *(filter + 1) != ']') break;
				filter++;
			}
			filter++;
			name++;
		}
		else
		{
			if (casesensitive)
			{
				if (*filter != *name) return qfalse;
			}
			else
			{
				if (toupper(*filter) != toupper(*name)) return qfalse;
			}
			filter++;
			name++;
		}
	}
	return qtrue;
}

/*
============
Com_FilterPath
============
*/
#ifdef SP_GAME
int Com_FilterPath(const char* filter, const char* name, const int casesensitive)
{
#else
int Com_FilterPath(char* filter, char* name, const int casesensitive)
{
#endif
	int i = 0;
	char new_filter[MAX_QPATH]{};
	char new_name[MAX_QPATH]{};

	for (i = 0; i < MAX_QPATH - 1 && filter[i]; i++)
	{
		if (filter[i] == '\\' || filter[i] == ':')
		{
			new_filter[i] = '/';
		}
		else
		{
			new_filter[i] = filter[i];
		}
	}
	new_filter[i] = '\0';
	for (i = 0; i < MAX_QPATH - 1 && name[i]; i++)
	{
		if (name[i] == '\\' || name[i] == ':')
		{
			new_name[i] = '/';
		}
		else
		{
			new_name[i] = name[i];
		}
	}
	new_name[i] = '\0';
	return Com_Filter(new_filter, new_name, casesensitive);
}

#ifdef SP_GAME
/*
=================
Com_InitHunkMemory
=================
*/
void Com_InitHunkMemory()
{
	Hunk_Clear();

	//	Cmd_AddCommand( "meminfo", Z_Details_f );
}

// I'm leaving this in just in case we ever need to remember where's a good place to hook something like this in.
//
void Com_ShutdownHunkMemory()
{}

/*
===================
Hunk_SetMark

The server calls this after the level and game VM have been loaded
===================
*/
void Hunk_SetMark()
{}

/*
=================
Hunk_ClearToMark

The client calls this before starting a vid_restart or snd_restart
=================
*/
void Hunk_ClearToMark()
{
	Z_TagFree(TAG_HUNKALLOC);
	Z_TagFree(TAG_HUNKMISCMODELS);
}

/*
=================
Hunk_Clear

The server calls this before shutting down or loading a new map
=================
*/
void Hunk_Clear()
{
	Z_TagFree(TAG_HUNKALLOC);
	Z_TagFree(TAG_HUNKMISCMODELS);

	extern void CIN_CloseAllVideos();
	CIN_CloseAllVideos();

	if (re.R_ClearStuffToStopGhoul2CrashingThings)
		re.R_ClearStuffToStopGhoul2CrashingThings();
}

/*
===================================================================

EVENTS AND JOURNALING

In addition to these events, .cfg files are also copied to the
journaled file
===================================================================
*/

constexpr auto MAX_PUSHED_EVENTS = 64;
int com_pushedEventsHead, com_pushedEventsTail;
sysEvent_t com_pushedEvents[MAX_PUSHED_EVENTS];

/*
=================
Com_GetRealEvent
=================
*/
static sysEvent_t Com_GetRealEvent()
{
	// get an event from the system
	const sysEvent_t ev = Sys_GetEvent();

	return ev;
}
#else
/*
============
Com_HashKey
============
*/
int Com_HashKey(char* string, const int maxlen)
{
	int hash = 0;
	for (int i = 0; i < maxlen && string[i] != '\0'; i++)
	{
		hash += string[i] * (119 + i);
	}
	hash = hash ^ hash >> 10 ^ hash >> 20;
	return hash;
}

/*
================
Com_RealTime
================
*/
int Com_RealTime(qtime_t* qtime)
{
	time_t t = 0;

	t = time(nullptr);
	if (!qtime)
		return t;
	const tm* tms = localtime(&t);
	if (tms)
	{
		qtime->tm_sec = tms->tm_sec;
		qtime->tm_min = tms->tm_min;
		qtime->tm_hour = tms->tm_hour;
		qtime->tm_mday = tms->tm_mday;
		qtime->tm_mon = tms->tm_mon;
		qtime->tm_year = tms->tm_year;
		qtime->tm_wday = tms->tm_wday;
		qtime->tm_yday = tms->tm_yday;
		qtime->tm_isdst = tms->tm_isdst;
	}
	return t;
}

/*
===================================================================

EVENTS AND JOURNALING

In addition to these events, .cfg files are also copied to the
journaled file
===================================================================
*/

#define	MAX_PUSHED_EVENTS	            1024
static int com_pushedEventsHead = 0;
static int com_pushedEventsTail = 0;
static sysEvent_t com_pushedEvents[MAX_PUSHED_EVENTS];

/*
=================
Com_InitJournaling
=================
*/
static void Com_InitJournaling(void)
{
	Com_StartupVariable("journal");
	com_journal = Cvar_Get("journal", "0", CVAR_INIT);
	if (!com_journal->integer)
	{
		return;
	}

	if (com_journal->integer == 1)
	{
		Com_Printf("Journaling events\n");
		com_journalFile = FS_FOpenFileWrite("journal.dat");
		com_journalDataFile = FS_FOpenFileWrite("journaldata.dat");
	}
	else if (com_journal->integer == 2)
	{
		Com_Printf("Replaying journaled events\n");
		FS_FOpenFileRead("journal.dat", &com_journalFile, qtrue);
		FS_FOpenFileRead("journaldata.dat", &com_journalDataFile, qtrue);
	}

	if (!com_journalFile || !com_journalDataFile)
	{
		Cvar_Set("com_journal", "0");
		com_journalFile = 0;
		com_journalDataFile = 0;
		Com_Printf("Couldn't open journal files\n");
	}
}

/*
=================
Com_GetRealEvent
=================
*/
static sysEvent_t Com_GetRealEvent(void)
{
	int r = 0;
	sysEvent_t ev;

	// either get an event from the system or the journal file
	if (com_journal->integer == 2)
	{
		r = FS_Read(&ev, sizeof ev, com_journalFile);
		if (r != sizeof ev)
		{
			Com_Error(ERR_FATAL, "Error reading from journal file");
		}
		if (ev.evPtrLength)
		{
			ev.evPtr = Z_Malloc(ev.evPtrLength, TAG_EVENT, qtrue);
			r = FS_Read(ev.evPtr, ev.evPtrLength, com_journalFile);
			if (r != ev.evPtrLength)
			{
				Com_Error(ERR_FATAL, "Error reading from journal file");
			}
		}
	}
	else
	{
		ev = Sys_GetEvent();

		// write the journal value out if needed
		if (com_journal->integer == 1)
		{
			r = FS_Write(&ev, sizeof ev, com_journalFile);
			if (r != sizeof ev)
			{
				Com_Error(ERR_FATAL, "Error writing to journal file");
			}
			if (ev.evPtrLength)
			{
				r = FS_Write(ev.evPtr, ev.evPtrLength, com_journalFile);
				if (r != ev.evPtrLength)
				{
					Com_Error(ERR_FATAL, "Error writing to journal file");
				}
			}
		}
	}

	return ev;
}

/*
=================
Com_InitPushEvent
=================
*/
static void Com_InitPushEvent(void)
{
	// clear the static buffer array
	// this requires SE_NONE to be accepted as a valid but NOP event
	memset(com_pushedEvents, 0, sizeof com_pushedEvents);
	// reset counters while we are at it
	// beware: GetEvent might still return an SE_NONE from the buffer
	com_pushedEventsHead = 0;
	com_pushedEventsTail = 0;
}
#endif

/*
=================
Com_PushEvent
=================
*/
static void Com_PushEvent(sysEvent_t* event)
{
#ifdef SP_GAME
	static int printedWarning;
#else
	static int printedWarning = 0;
#endif

	sysEvent_t* ev = &com_pushedEvents[com_pushedEventsHead & MAX_PUSHED_EVENTS - 1];

	if (com_pushedEventsHead - com_pushedEventsTail >= MAX_PUSHED_EVENTS)
	{
		// don't print the warning constantly, or it can give time for more...
		if (!printedWarning)
		{
			printedWarning = qtrue;
			Com_Printf("WARNING: Com_PushEvent overflow\n");
		}

		if (ev->evPtr)
		{
			Z_Free(ev->evPtr);
		}
		com_pushedEventsTail++;
	}
	else
	{
		printedWarning = qfalse;
	}

	*ev = *event;
	com_pushedEventsHead++;
}

/*
=================
Com_GetEvent
=================
*/
#ifdef SP_GAME
static sysEvent_t Com_GetEvent()
{
#else
static sysEvent_t Com_GetEvent(void)
{
#endif
	if (com_pushedEventsHead > com_pushedEventsTail)
	{
		com_pushedEventsTail++;
		return com_pushedEvents[com_pushedEventsTail - 1 & MAX_PUSHED_EVENTS - 1];
	}
	return Com_GetRealEvent();
}

/*
=================
Com_RunAndTimeServerPacket
=================
*/
void Com_RunAndTimeServerPacket(netadr_t* evFrom, msg_t* buf)
{
	int t1 = 0;

	if (com_speeds->integer)
	{
		t1 = Sys_Milliseconds();
	}

	SV_PacketEvent(*evFrom, buf);

	if (com_speeds->integer)
	{
		const int t2 = Sys_Milliseconds();
		const int msec = t2 - t1;
		if (com_speeds->integer == 3)
		{
			Com_Printf("SV_PacketEvent time: %i\n", msec);
		}
	}
}

/*
=================
Com_EventLoop

Returns last event time
=================
*/
/*
===========================
Com_EventLoop
- Processes queued system events.
- Fixed MSVC C6262 by moving large bufData buffer off the stack.
===========================
*/
int Com_EventLoop(void)
{
	netadr_t evFrom;

#ifdef SP_GAME
	/* Large message buffer moved off stack to avoid C6262 */
	static byte* bufData = nullptr;

	if (bufData == nullptr)
	{
		bufData = static_cast<byte*>(Z_Malloc(MAX_MSGLEN, TAG_TEMP_WORKSPACE, qfalse));
		if (bufData == nullptr)
		{
			Com_Printf("^1Com_EventLoop: Failed to allocate bufData\n");
			return 0;
		}
	}

	msg_t buf;
	MSG_Init(&buf, bufData, MAX_MSGLEN);
#else
	std::vector<byte> bufData(MAX_MSGLEN); // heap, not stack (C6262): one buffer per call, so safe if this is ever re-entered
	msg_t buf;

	MSG_Init(&buf, bufData.data(), MAX_MSGLEN);
#endif

	while (true)
	{
		sysEvent_t ev = Com_GetEvent();

		/* No more events available */
		if (ev.evType == SE_NONE)
		{
			/* Loopback client packets */
			while (NET_GetLoopPacket(NS_CLIENT, &evFrom, &buf))
			{
				CL_PacketEvent(evFrom, &buf);
			}

			/* Loopback server packets */
			while (NET_GetLoopPacket(NS_SERVER, &evFrom, &buf))
			{
#ifdef SP_GAME
				if (com_sv_running->integer != 0)
				{
#else
				// if the server just shut down, flush the events
				if (com_sv_running->integer)
				{
#endif
					Com_RunAndTimeServerPacket(&evFrom, &buf);
				}
			}

			return ev.evTime;
		}

		switch (ev.evType)
		{
		default:
			Com_Error(ERR_FATAL, "Com_EventLoop: bad event type %i", ev.evType);
#ifdef SP_GAME
			break;

		case SE_NONE:
			break;

		case SE_KEY:
			CL_KeyEvent(ev.evValue,
				(ev.evValue2 ? qtrue : qfalse),
				ev.evTime);
#else
		case SE_NONE:
			break;
		case SE_KEY:
			CL_KeyEvent(ev.evValue, static_cast<qboolean>(ev.evValue2), ev.evTime);
#endif
			break;

		case SE_CHAR:
			CL_CharEvent(ev.evValue);
			break;

		case SE_MOUSE:
			CL_MouseEvent(ev.evValue, ev.evValue2, ev.evTime);
			break;

		case SE_JOYSTICK_AXIS:
			CL_JoystickEvent(ev.evValue, ev.evValue2, ev.evTime);
			break;

		case SE_CONSOLE:
#ifndef SP_GAME
			if (ev.evPtr == nullptr) // console events always carry the text; checked as the Z_Free below does
				break;
			if (static_cast<char*>(ev.evPtr)[0] == '\\' || static_cast<char*>(ev.evPtr)[0] == '/')
			{
				Cbuf_AddText(static_cast<char*>(ev.evPtr) + 1);
			}
			else
			{
#endif
			Cbuf_AddText(static_cast<char*>(ev.evPtr));
#ifdef SP_GAME
			Cbuf_AddText("\n");
			break;
		}

		/* Free any block data */
		if (ev.evPtr != nullptr)
		{
			Z_Free(ev.evPtr);
		}
	}
}

/*
================
Com_Milliseconds

Can be used for profiling, but will be journaled accurately
================
*/
int Com_Milliseconds()
{
#else
			}
			Cbuf_AddText("\n");
			break;
		}

		// free any block data
		if (ev.evPtr)
		{
			Z_Free(ev.evPtr);
		}
	}
}

/*
================
Com_Milliseconds

Can be used for profiling, but will be journaled accurately
================
*/
int Com_Milliseconds(void)
{
#endif
	sysEvent_t ev;

	// get events and push them until we get a null event with the current time
	do
	{
		ev = Com_GetRealEvent();
		if (ev.evType != SE_NONE)
		{
			Com_PushEvent(&ev);
		}
	} while (ev.evType != SE_NONE);

	return ev.evTime;
}

//============================================================================

/*
=============
Com_Error_f

Just throw a fatal error to
test error shutdown procedures
=============
*/
#ifdef SP_GAME
static void NORETURN Com_Error_f()
{
#else
static void NORETURN Com_Error_f(void)
{
#endif
	if (Cmd_Argc() > 1)
	{
		Com_Error(ERR_DROP, "Testing drop error");
	}
	Com_Error(ERR_FATAL, "Testing fatal error");
}

/*
=============
Com_Freeze_f

Just freeze in place for a given number of seconds to test
error recovery
=============
*/
#ifdef SP_GAME
static void Com_Freeze_f()
{
#else
static void Com_Freeze_f(void)
{
#endif
	if (Cmd_Argc() != 2)
	{
		Com_Printf("freeze <seconds>\n");
		return;
	}
	const float s = atof(Cmd_Argv(1));

	const int start = Com_Milliseconds();

	while (true)
	{
		const int now = Com_Milliseconds();
		if ((static_cast<double>(now) - start) * 0.001 > s)
		{
			break;
		}
	}
}

/*
=================
Com_Crash_f

A way to force a bus error for development reasons
=================
*/
#ifdef SP_GAME
static void NORETURN Com_Crash_f()
{
#else
static void NORETURN Com_Crash_f(void)
{
#endif
	*static_cast<volatile int*>(nullptr) = 0x12345678;
	/* that should crash already, but to reassure the compiler: */
	abort();
}

/*
==================
Com_ExecuteCfg
==================
*/

static void Com_ExecuteCfg(void)
{
#ifdef SP_GAME
	Cbuf_ExecuteText(EXEC_NOW, "exec SerenityJediEngine2027-SP-default.cfg\n");
#else
	Cbuf_ExecuteText(EXEC_NOW, "exec SerenityJediEngine2027-MP-default.cfg\n");
#endif
	Cbuf_Execute(); // Always execute after exec to prevent text buffer overflowing

	if (!Com_SafeMode())
	{
#ifdef SP_GAME
		// skip the q3config.cfg and autoexec_sp.cfg if "safe" is on the command line
		Cbuf_ExecuteText(EXEC_NOW, "exec " Q3CONFIG_NAME "\n");
		Cbuf_Execute();
		Cbuf_ExecuteText(EXEC_NOW, "exec autoexec_sp.cfg\n");
		Cbuf_Execute();
	}
}
#else
		// skip the q3config.cfg and autoexec_mp.cfg if "safe" is on the command line
		Cbuf_ExecuteText(EXEC_NOW, "exec " Q3CONFIG_CFG "\n");
		Cbuf_Execute();
		Cbuf_ExecuteText(EXEC_NOW, "exec autoexec_mp.cfg\n");
		Cbuf_Execute();
	}
}

/*
=================
Com_InitRand
Seed the random number generator, if possible with an OS supplied random seed.
=================
*/
static void Com_InitRand(void)
{
	unsigned int seed = 0;

	if (Sys_RandomBytes(reinterpret_cast<byte*>(&seed), sizeof seed))
		srand(seed);
	else
		srand(time(nullptr));
}
#endif

/*
=================
Com_ErrorString
Error string for the given error code (from Com_Error).
=================
*/
static const char* Com_ErrorString(const int code)
{
	switch (code)
	{
	case ERR_DISCONNECT:
#ifndef SP_GAME
		// fallthrough
	case ERR_SERVERDISCONNECT:
#endif
		return "DISCONNECTED";

	case ERR_DROP:
		return "DROPPED";

#ifdef SP_GAME
	default:
		return "UNKNOWN";
	}
}

/*
=================
Com_CatchError
Handles freeing up of resources when Com_Error is called.
=================
*/
void SG_WipeSavegame(const char* name); // pretty sucky, but that's how SoF did it...<g>
static void Com_CatchError(const int code)
{
	if (code == ERR_DISCONNECT)
	{
		SV_Shutdown("Server disconnected");
		CL_Disconnect();
		CL_FlushMemory();
#else
	case ERR_NEED_CD:
		return "NEED CD";

	default:
		return "UNKNOWN";
	}
}

/*
=================
Com_CatchError
Handles freeing up of resources when Com_Error is called.
=================
*/
static void Com_CatchError(const int code)
{
	if (code == ERR_DISCONNECT || code == ERR_SERVERDISCONNECT)
	{
		SV_Shutdown("Server disconnected");
		CL_Disconnect(qtrue);
		CL_FlushMemory();
		// make sure we can get at our local stuff
		FS_PureServerSetLoadedPaks("", "");
#endif
		com_errorEntered = qfalse;
	}
	else if (code == ERR_DROP)
	{
#ifdef SP_GAME
		// If loading/saving caused the crash/error - delete the temp file
		SG_WipeSavegame("current"); // delete file
#endif

		Com_Printf("********************\n"
			"ERROR: %s\n"
			"********************\n", com_errorMessage);
		SV_Shutdown(va("Server crashed: %s\n", com_errorMessage));
#ifdef SP_GAME
		CL_Disconnect();
		CL_FlushMemory();
#else
		CL_Disconnect(qtrue);
		CL_FlushMemory();
		// make sure we can get at our local stuff
		FS_PureServerSetLoadedPaks("", "");
		com_errorEntered = qfalse;
	}
	else if (code == ERR_NEED_CD)
	{
		SV_Shutdown("Server didn't have CD");
		if (com_cl_running && com_cl_running->integer)
		{
			CL_Disconnect(qtrue);
			CL_FlushMemory();
		}
		else
		{
			Com_Printf("Server didn't have CD\n");
		}
		// make sure we can get at our local stuff
		FS_PureServerSetLoadedPaks("", "");
#endif
		com_errorEntered = qfalse;
	}
}

/*
=================
Com_Init
=================
*/
void Com_Init(char* commandLine)
{
#ifdef SP_GAME
	Com_Printf("%s %s %s\n", Q3_VERSION, PLATFORM_STRING, SOURCE_DATE);

	try
	{
		char* s = nullptr;
		Com_InitZoneMemory();
		Cvar_Init();
#else
	int qport = 0;

	Com_Printf("%s %s %s\n", JK_VERSION, PLATFORM_STRING, SOURCE_DATE);

	try
	{
		char* s = nullptr;
		// initialize the weak pseudo-random number generator for use later.
		Com_InitRand();

		// do this before anything else decides to push events
		Com_InitPushEvent();

		Com_InitZoneMemory();
		Cvar_Init();

		navigator.Init();
#endif

		// prepare enough of the subsystems to handle
		// cvar and command buffer management
		Com_ParseCommandLine(commandLine);

		//Swap_Init ();
		Cbuf_Init();

#ifdef SP_GAME
		Com_InitZoneMemoryVars();
		Cmd_Init();

		// override anything from the config files with command line args
		Com_StartupVariable(nullptr);
#else
		// override anything from the config files with command line args
		Com_StartupVariable(nullptr);

		Com_InitZoneMemoryVars();
		Cmd_Init();

		// Seed the random number generator
		Rand_Init(Sys_Milliseconds(true));

		// get the developer cvar set as early as possible
		com_developer = Cvar_Get("developer", "0", CVAR_TEMP, "Developer mode");
#endif

		// done early so bind command exists
		CL_InitKeyCommands();

		com_homepath = Cvar_Get("com_homepath", "", CVAR_INIT);

		FS_InitFilesystem(); //uses z_malloc

#ifdef SP_GAME
		Com_ExecuteCfg();

		// override anything from the config files with command line args
		Com_StartupVariable(nullptr);
#else
		Com_InitJournaling();

		// Add some commands here already so users can use them from config files
		if (com_developer && com_developer->integer)
		{
			Cmd_AddCommand("error", Com_Error_f);
			Cmd_AddCommand("crash", Com_Crash_f);
			Cmd_AddCommand("freeze", Com_Freeze_f);
		}
		Cmd_AddCommand("quit", Com_Quit_f, "Quits the game");
#ifndef FINAL_BUILD
		Cmd_AddCommand("changeVectors", MSG_ReportChangeVectors_f);
#endif
		Cmd_AddCommand("writeconfig", Com_WriteConfig_f, "Write the configuration to file");
		Cmd_SetCommandCompletionFunc("writeconfig", Cmd_CompleteCfgName);

		Com_ExecuteCfg();

		r_weather = Cvar_Get("r_weather", "0", CVAR_ARCHIVE);

		com_rend2 = Cvar_Get("com_rend2", "1", CVAR_ARCHIVE);

		// override anything from the config files with command line args
		Com_StartupVariable(nullptr);

		// get dedicated here for proper hunk megs initialization
#ifdef DEDICATED
		com_dedicated = Cvar_Get("dedicated", "2", CVAR_INIT);
		Cvar_CheckRange(com_dedicated, 1, 2, qtrue);
#else
		//OJKFIXME: Temporarily disabled dedicated server when not using the dedicated server binary.
		//			Issue is the server not having a renderer when not using ^^^^^
		//				and crashing in SV_SpawnServer calling re.RegisterMedia_LevelLoadBegin
		//			Until we fully remove the renderer from the server, the client executable
		//				will not have dedicated support capabilities.
		//			Use the dedicated server package.
		com_dedicated = Cvar_Get("_dedicated", "0", CVAR_ROM | CVAR_INIT | CVAR_PROTECTED);
		//	Cvar_CheckRange( com_dedicated, 0, 2, qtrue );
#endif
#endif

		// allocate the stack based hunk allocator
		Com_InitHunkMemory();

		// if any archived cvars are modified after this, we will trigger a writing
		// of the config file
		cvar_modifiedFlags &= ~CVAR_ARCHIVE;

#ifdef SP_GAME
		//
		// init commands and vars
		//
		Cmd_AddCommand("quit", Com_Quit_f);
		Cmd_AddCommand("writeconfig", Com_WriteConfig_f);

		com_developer = Cvar_Get("developer", "0", CVAR_TEMP);

		g_Weather = Cvar_Get("r_weather", "0", CVAR_ARCHIVE);

		com_outcast = Cvar_Get("com_outcast", "0", CVAR_ARCHIVE | CVAR_SAVEGAME);

		r_cubeMapping = Cvar_Get("r_cubeMapping", "1", CVAR_ARCHIVE | CVAR_LATCH);
		r_cubeMappingBounces = Cvar_Get("r_cubeMappingBounces", "2", CVAR_ARCHIVE | CVAR_LATCH);
		Cvar_CheckRange(r_cubeMappingBounces, 0, 2, qfalse);

		debugNPCFreeze = Cvar_Get("d_npcfreeze", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
#endif

		//
		// init commands and vars
		//
		com_logfile = Cvar_Get("logfile", "0", CVAR_TEMP);

#ifdef SP_GAME
		com_speedslog = Cvar_Get("speedslog", "0", CVAR_TEMP);
		g_spskill = Cvar_Get("g_spskill", "2", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

		g_newgameplusJKA = Cvar_Get("g_newgameplusJKA", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

		g_newgameplusJKO = Cvar_Get("g_newgameplusJKO", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

		com_timescale = Cvar_Get("timescale", "1", CVAR_CHEAT);
#else
		com_timescale = Cvar_Get("timescale", "1", CVAR_CHEAT | CVAR_SYSTEMINFO);
#endif
		com_fixedtime = Cvar_Get("fixedtime", "0", CVAR_CHEAT);
		com_showtrace = Cvar_Get("com_showtrace", "0", CVAR_CHEAT);
		com_speeds = Cvar_Get("com_speeds", "0", 0);

#ifdef SP_GAME
		com_rend2 = Cvar_Get("com_rend2", "1", CVAR_ARCHIVE | CVAR_SAVEGAME);

#ifdef G2_PERFORMANCE_ANALYSIS
		com_G2Report = Cvar_Get("com_G2Report", "0", 0);
#endif
#else
		com_timedemo = Cvar_Get("timedemo", "0", 0);
		com_cameraMode = Cvar_Get("com_cameraMode", "0", CVAR_CHEAT);

		com_optvehtrace = Cvar_Get("com_optvehtrace", "0", 0);
#endif

		cl_paused = Cvar_Get("cl_paused", "0", CVAR_ROM);
		sv_paused = Cvar_Get("sv_paused", "0", CVAR_ROM);
#ifdef SP_GAME
		com_sv_running = Cvar_Get("sv_running", "0", CVAR_ROM);
		com_cl_running = Cvar_Get("cl_running", "0", CVAR_ROM);
		com_skippingcin = Cvar_Get("skippingCinematic", "0", CVAR_ROM);
#else
		com_sv_running = Cvar_Get("sv_running", "0", CVAR_ROM, "Is a server running?");
		com_cl_running = Cvar_Get("cl_running", "0", CVAR_ROM, "Is the client running?");
#endif
		com_buildScript = Cvar_Get("com_buildScript", "0", 0);
#ifndef SP_GAME
#ifndef _WIN32
		com_ansiColor = Cvar_Get("com_ansiColor", "0", CVAR_ARCHIVE_ND);
#endif

#ifdef G2_PERFORMANCE_ANALYSIS
		com_G2Report = Cvar_Get("com_G2Report", "0", 0);
#endif
#endif

		com_affinity = Cvar_Get("com_affinity", "0", CVAR_ARCHIVE_ND);
		com_busyWait = Cvar_Get("com_busyWait", "0", CVAR_ARCHIVE_ND);

#ifdef SP_GAME
		com_bootlogo = Cvar_Get("com_bootlogo", "1", CVAR_ARCHIVE_ND);

		if (com_developer && com_developer->integer)
		{
			Cmd_AddCommand("error", Com_Error_f);
			Cmd_AddCommand("crash", Com_Crash_f);
			Cmd_AddCommand("freeze", Com_Freeze_f);
		}

		s = va("%s %s %s", Q3_VERSION, PLATFORM_STRING, SOURCE_DATE);
#else
		com_bootlogo = Cvar_Get("com_bootlogo", "1", CVAR_ARCHIVE_ND, "Show intro movies");

		s = va("%s %s %s", JK_VERSION_OLD, PLATFORM_STRING, SOURCE_DATE);
#endif
		com_version = Cvar_Get("version", s, CVAR_ROM | CVAR_SERVERINFO);

		SE_Init(); // Initialize StringEd

#ifdef SP_GAME
		if (com_outcast && com_outcast->integer == 1) //playing outcast
		{
			Com_Printf("Running Jedi Outcast Mode\n");
		}
		else if (com_outcast && com_outcast->integer == 2) //playing creative
		{
			Com_Printf("Running Creative Mode\n");
		}
		else if (com_outcast && com_outcast->integer == 3) //playing yav
		{
			Com_Printf("Running Escape Yav4 Mode\n");
		}
		else if (com_outcast && com_outcast->integer == 4) //playing darkforces
		{
			Com_Printf("Running DarkForces Mode\n");
		}
		else if (com_outcast && com_outcast->integer == 5) //playing kotor
		{
			Com_Printf("Running Kotor Mode\n");
		}
		else if (com_outcast && com_outcast->integer == 6) //playing survival
		{
			Com_Printf("Running Survival Mode\n");
		}
		else if (com_outcast && com_outcast->integer == 7) //playing nina
		{
			Com_Printf("Running nina Mode\n");
		}
		else if (com_outcast && com_outcast->integer == 8) //playing veng
		{
			Com_Printf("Running Vengance Mode\n");
		}
		else
		{
			Com_Printf("Running Jedi Academy Mode\n");
		}

		Sys_Init(); // this also detects CPU type, so I can now do this CPU check below...

		Sys_SetProcessorAffinity();

		Netchan_Init(Com_Milliseconds() & 0xffff); // pick a port value that should be nice and random
		//	VM_Init();
		SV_Init();

		CL_Init();
#else
		Sys_Init();

		Sys_SetProcessorAffinity();

		// Pick a random port value
		Com_RandomBytes(reinterpret_cast<byte*>(&qport), sizeof(int));
		Netchan_Init(qport & 0xffff); // pick a port value that should be nice and random

		VM_Init();
		SV_Init();

		com_dedicated->modified = qfalse;
		if (!com_dedicated->integer)
		{
			CL_Init();
		}
#endif

		// set com_frameTime so that if a map is started on the
		// command line it will still be able to count on com_frameTime
		// being random enough for a serverid
		com_frameTime = Com_Milliseconds();

		// add + commands from command line
		if (!Com_AddStartupCommands())
		{
#ifndef SP_GAME
			// if the user didn't give any commands, run default action
			if (!com_dedicated->integer)
			{
#endif
			// if the user didn't give any commands, run default action
			if (com_bootlogo->integer)
			{
				/*int OpenVid = rand() % 5;

				switch (OpenVid)
				{
				case 0:
					Cbuf_AddText("cinematic openinglogos.roq\n");
					break;
				case 1:
					Cbuf_AddText("cinematic openinglogos2.roq\n");
					break;
				case 2:
					Cbuf_AddText("cinematic openinglogos3.roq\n");
					break;
				case 3:
					Cbuf_AddText("cinematic openinglogos4.roq\n");
					break;
				case 4:
					Cbuf_AddText("cinematic openinglogos5.roq\n");
					break;
				default:
					Cbuf_AddText("cinematic openinglogos.roq\n");
					break;
				}*/
				Cbuf_AddText("cinematic openinglogos.roq\n");
			}
		}
#ifndef SP_GAME
		}

		// start in full screen ui mode
		Cvar_Set("r_uiFullScreen", "1");

		CL_StartHunkUsers();

		// make sure single player is off by default
		Cvar_Set("ui_singlePlayerActive", "0");
#endif
		com_fullyInitialized = qtrue;
		Com_Printf("--- Common Initialization Complete ---\n");
	}
	catch (int code)
	{
		Com_CatchError(code);
#ifdef SP_GAME
		Sys_Error("Error during initialization %s", Com_ErrorString(code));
#else
		Sys_Error("Error during initialization: %s", Com_ErrorString(code));
#endif
	}
}

//==================================================================

static void Com_WriteConfigToFile(const char* filename)
{
	const fileHandle_t f = FS_FOpenFileWrite(filename);
	if (!f)
	{
		Com_Printf("Couldn't write %s.\n", filename);
		return;
	}

#ifdef SP_GAME
	FS_Printf(f, "// generated by SerenityJediEngine2027 SP, do not modify\n");
#else
	FS_Printf(f, "// generated by SerenityJediEngine2027 MP, do not modify\n");
#endif
	Key_WriteBindings(f);
	Cvar_WriteVariables(f);
	FS_FCloseFile(f);
}

/*
===============
Com_WriteConfiguration

Writes key bindings and archived cvars to config file if modified
===============
*/
#ifdef SP_GAME
static void Com_WriteConfiguration()
{
#else
static void Com_WriteConfiguration(void)
{
#endif
	// if we are quiting without fully initializing, make sure
	// we don't write out anything
	if (!com_fullyInitialized)
	{
		return;
	}

	if (!(cvar_modifiedFlags & CVAR_ARCHIVE))
	{
		return;
	}
	cvar_modifiedFlags &= ~CVAR_ARCHIVE;

#ifdef SP_GAME
	Com_WriteConfigToFile(Q3CONFIG_NAME);
}

/*
===============
Com_WriteConfig_f

Write the config file to a specific name
===============
*/
void Com_WriteConfig_f()
{
#else
	Com_WriteConfigToFile(Q3CONFIG_CFG);
}

/*
===============
Com_WriteConfig_f

Write the config file to a specific name
===============
*/
void Com_WriteConfig_f(void)
{
#endif
	char filename[MAX_QPATH];

	if (Cmd_Argc() != 2)
	{
		Com_Printf("Usage: writeconfig <filename>\n");
		return;
	}

	Q_strncpyz(filename, Cmd_Argv(1), sizeof filename);
	COM_DefaultExtension(filename, sizeof filename, ".cfg");

	if (!COM_CompareExtension(filename, ".cfg"))
	{
		Com_Printf("Com_WriteConfig_f: Only the \".cfg\" extension is supported by this command!\n");
		return;
	}

#ifdef SP_GAME
	if (!FS_FilenameCompare(filename, "SerenityJediEngine2027-SP-default.cfg") || !FS_FilenameCompare(filename, "SerenityJediEngine2027-MP-default.cfg"))
	{
#else
	if (!FS_FilenameCompare(filename, "SerenityJediEngine2027-MP-default.cfg") || !FS_FilenameCompare(filename, "SerenityJediEngine2027-SP-default.cfg"))
	{
#endif
		Com_Printf(S_COLOR_YELLOW "Com_WriteConfig_f: The filename \"%s\" is reserved! Please choose another name.\n",
			filename);
		return;
	}

	Com_Printf("Writing %s.\n", filename);
	Com_WriteConfigToFile(filename);
}

/*
================
Com_ModifyMsec
================
*/

#ifdef SP_GAME
static int Com_ModifyMsec(int msec, float& fraction)
{
	int clampTime = 0;

	fraction = 0.0f;
#else
static int Com_ModifyMsec(int msec)
{
	int clampTime = 0;
#endif

	//
	// modify time for debugging values
	//
	if (com_fixedtime->integer)
	{
		msec = com_fixedtime->integer;
	}
	else if (com_timescale->value)
	{
#ifdef SP_GAME
		fraction = static_cast<float>(msec);
		fraction *= com_timescale->value;
		msec = static_cast<int>(floor(fraction));
		fraction -= static_cast<float>(msec);
	}

	// don't let it scale below 1 msec
	if (msec < 1)
	{
		msec = 1;
		fraction = 0.0f;
	}

	if (com_skippingcin->integer)
	{
		// we're skipping ahead so let it go a bit faster
		clampTime = 500;
#else
		// what is left of a millisecond counts for the next frame (SP: realtimeFraction). Without that a quarter of the time
		// was a fifth at 200 frames a second
		static float rest = 0.0f;
		const float scaled = msec * com_timescale->value + rest;

		msec = static_cast<int>(scaled);
		rest = com_timescale->value < 1.0f && msec > 0 ? scaled - msec : 0.0f;
	}
	else if (com_cameraMode->integer)
	{
		msec *= com_timescale->value;
	}

	// don't let it scale below 1 msec
	if (msec < 1 && com_timescale->value)
	{
		msec = 1;
	}

	if (com_dedicated->integer)
	{
		// dedicated servers don't want to clamp for a much longer
		// period, because it would mess up all the client's views
		// of time.
		if (com_sv_running->integer && msec > 500)
		{
			Com_Printf("Hitch warning: %i msec frame time\n", msec);
		}
		clampTime = 5000;
	}
	else if (!com_sv_running->integer)
	{
		// clients of remote servers do not want to clamp time, because
		// it would skew their view of the server's time temporarily
		clampTime = 5000;
#endif
	}
	else
	{
		// for local single player gaming
		// we may want to clamp the time to prevent players from
		// flying off edges when something hitches.
		clampTime = 200;
	}

	if (msec > clampTime)
	{
		msec = clampTime;
#ifdef SP_GAME
		fraction = 0.0f;
	}

	return msec;
}
#else
	}

	return msec;
}

#ifdef G2_PERFORMANCE_ANALYSIS
#include "qcommon/timing.h"
void G2Time_ResetTimers(void);
void G2Time_ReportTimers(void);
extern timing_c G2PerformanceTimer_PreciseFrame;
extern int G2Time_PreciseFrame;
#endif
#endif

/*
=================
Com_TimeVal
=================
*/

static int Com_TimeVal(const int minMsec)
{
	int timeVal = Sys_Milliseconds() - com_frameTime;

	if (timeVal >= minMsec)
		timeVal = 0;
	else
		timeVal = minMsec - timeVal;

	return timeVal;
}

/*
=================
Com_Frame
=================
*/
#ifdef SP_GAME
static vec3_t corg;
static vec3_t cangles;
static bool bComma;

void Com_SetOrgAngles(vec3_t org, vec3_t angles)
{
	VectorCopy(org, corg);
	VectorCopy(angles, cangles);
}

#ifdef G2_PERFORMANCE_ANALYSIS
void G2Time_ResetTimers(void);
void G2Time_ReportTimers(void);
#endif

void Com_Frame()
{
	PROFILE_FRAME();
	try
	{
		int timeBeforeFirstEvents = 0, timeBeforeServer = 0, timeBeforeEvents = 0, timeBeforeClient = 0, timeAfter = 0;
		int minMsec = 0;
		static int lastTime = 0, bias = 0;
#else
void Com_Frame(void)
{
	PROFILE_FRAME();
	try
	{
#ifdef G2_PERFORMANCE_ANALYSIS
		G2PerformanceTimer_PreciseFrame.Start();
#endif
		int minMsec = 0;
		int timeVal = 0;
		static int lastTime = 0;

		int timeBeforeFirstEvents = 0;
		int timeBeforeServer = 0;
		int timeBeforeEvents = 0;
		int timeBeforeClient = 0;
		int timeAfter = 0;
#endif

		// write config file if anything changed
		Com_WriteConfiguration();

		//
		// main event loop
		//
		if (com_speeds->integer)
		{
			timeBeforeFirstEvents = Sys_Milliseconds();
		}

#ifndef SP_GAME
		// Figure out how much time we have
		if (!com_timedemo->integer)
		{
			if (com_dedicated->integer)
				minMsec = SV_FrameMsec();
			else
			{
				static int bias = 0;
#endif

		// Figure out how much time we have
		if (com_minimized->integer && com_maxfpsMinimized->integer > 0)
			minMsec = 1000 / com_maxfpsMinimized->integer;
		else if (com_unfocused->integer && com_maxfpsUnfocused->integer > 0)
			minMsec = 1000 / com_maxfpsUnfocused->integer;
		else if (com_maxfps->integer > 0)
			minMsec = 1000 / com_maxfps->integer;
		else
			minMsec = 1;

#ifdef SP_GAME
		int timeVal = com_frameTime - lastTime;
#else
				timeVal = com_frameTime - lastTime;
#endif
		bias += timeVal - minMsec;

		if (bias > minMsec)
			bias = minMsec;

		// Adjust minMsec if previous frame took too long to render so
		// that framerate is stable at the requested value.
		minMsec -= bias;

#ifdef SP_GAME
		timeVal = Com_TimeVal(minMsec);
		do
		{
			// Busy sleep the last millisecond for better timeout precision
			if (com_busyWait->integer || timeVal < 1)
				Sys_Sleep(0);
			else
				Sys_Sleep(timeVal - 1);
#else
			}
		}
		else
			minMsec = 1;

		timeVal = Com_TimeVal(minMsec);
		do
		{
			// Busy sleep the last millisecond for better timeout precision
			if (com_busyWait->integer || timeVal < 1)
				NET_Sleep(0);
			else
				NET_Sleep(timeVal - 1);
#endif
		} while ((timeVal = Com_TimeVal(minMsec)) != 0);
		IN_Frame();

		lastTime = com_frameTime;
		com_frameTime = Com_EventLoop();

		int msec = com_frameTime - lastTime;

		Cbuf_Execute();

		// mess with msec if needed
#ifdef SP_GAME
		float fractionMsec = 0.0f;
		msec = Com_ModifyMsec(msec, fractionMsec);
#else
		msec = Com_ModifyMsec(msec);
#endif

		//
		// server side
		//
		if (com_speeds->integer)
		{
			timeBeforeServer = Sys_Milliseconds();
		}

#ifdef SP_GAME
		SV_Frame(msec, fractionMsec);

		//
		// client system
		//

		//	if ( !com_dedicated->integer )
		{
#else
		SV_Frame(msec);

		// if "dedicated" has been modified, start up
		// or shut down the client system.
		// Do this after the server may have started,
		// but before the client tries to auto-connect
		if (com_dedicated->modified)
		{
			// get the latched value
			Cvar_Get("_dedicated", "0", 0);
			com_dedicated->modified = qfalse;
			if (!com_dedicated->integer)
			{
				CL_Init();
				CL_StartHunkUsers(); //fire up the UI!
			}
			else
			{
				CL_Shutdown();
			}
		}

		//
		// client system
		//
		if (!com_dedicated->integer)
		{
#endif
			//
			// run event loop a second time to get server to client packets
			// without a frame of latency
			//
			if (com_speeds->integer)
			{
				timeBeforeEvents = Sys_Milliseconds();
			}
			Com_EventLoop();
			Cbuf_Execute();

			//
			// client side
			//
			if (com_speeds->integer)
			{
				timeBeforeClient = Sys_Milliseconds();
			}

#ifdef SP_GAME
			CL_Frame(msec, fractionMsec);
#else
			CL_Frame(msec);
#endif

			if (com_speeds->integer)
			{
				timeAfter = Sys_Milliseconds();
			}
		}
#ifndef SP_GAME
		else
		{
			if (com_speeds->integer)
			{
				timeBeforeEvents = timeBeforeClient = timeAfter = Sys_Milliseconds();
			}
		}
#endif

		//
		// report timing information
		//
		if (com_speeds->integer)
		{
			const int all = timeAfter - timeBeforeServer;
			int sv = timeBeforeEvents - timeBeforeServer;
			const int ev = timeBeforeServer - timeBeforeFirstEvents + timeBeforeClient - timeBeforeEvents;
			int cl = timeAfter - timeBeforeClient;
			sv -= time_game;
			cl -= time_frontend + time_backend;

#ifdef SP_GAME
			Com_Printf("fr:%i all:%3i sv:%3i ev:%3i cl:%3i gm:%3i tr:%3i pvs:%3i rf:%3i bk:%3i\n",
				com_frameNumber, all, sv, ev, cl, time_game, timeInTrace, timeInPVSCheck, time_frontend,
				time_backend);

			// speedslog
			if (com_speedslog && com_speedslog->integer)
			{
				if (!speedslog)
				{
					speedslog = FS_FOpenFileWrite("speeds.log");
					FS_Write("data={\n", strlen("data={\n"), speedslog);
					bComma = false;
					if (com_speedslog->integer > 1)
					{
						// force it to not buffer so we get valid
						// data even if we are crashing
						FS_ForceFlush(logfile);
					}
				}
				if (speedslog)
				{
					char msg[MAXPRINTMSG];

					if (bComma)
					{
						FS_Write(",\n", strlen(",\n"), speedslog);
						bComma = false;
					}
					FS_Write("{", strlen("{"), speedslog);
					Com_sprintf(msg, sizeof msg,
						"%8.4f,%8.4f,%8.4f,%8.4f,%8.4f,%8.4f,", corg[0], corg[1], corg[2], cangles[0],
						cangles[1], cangles[2]);
					FS_Write(msg, strlen(msg), speedslog);
					Com_sprintf(msg, sizeof msg,
						"%i,%3i,%3i,%3i,%3i,%3i,%3i,%3i,%3i,%3i}",
						com_frameNumber, all, sv, ev, cl, time_game, timeInTrace, timeInPVSCheck, time_frontend,
						time_backend);
					FS_Write(msg, strlen(msg), speedslog);
					bComma = true;
				}
			}

			timeInTrace = timeInPVSCheck = 0;
#else
			Com_Printf("frame:%i all:%3i sv:%3i ev:%3i cl:%3i gm:%3i rf:%3i bk:%3i\n",
				com_frameNumber, all, sv, ev, cl, time_game, time_frontend, time_backend);
#endif
		}

		//
		// trace optimization tracking
		//
		if (com_showtrace->integer)
		{
			extern int c_traces, c_brush_traces, c_patch_traces;
			extern int c_pointcontents;

			/*
			Com_Printf( "%4i non-sv_traces, %4i sv_traces, %4i ms, ave %4.2f ms\n", c_traces - numTraces, numTraces, timeInTrace, (float)timeInTrace/(float)numTraces );
			timeInTrace = numTraces = 0;
			c_traces = 0;
			*/

			Com_Printf("%4i traces  (%ib %ip) %4i points\n", c_traces,
				c_brush_traces, c_patch_traces, c_pointcontents);
			c_traces = 0;
			c_brush_traces = 0;
			c_patch_traces = 0;
			c_pointcontents = 0;
		}

		if (com_affinity->modified)
		{
			com_affinity->modified = qfalse;
			Sys_SetProcessorAffinity();
		}

		com_frameNumber++;
	}
	catch (int code)
	{
		Com_CatchError(code);
		Com_Printf("%s\n", Com_ErrorString(code));
	}

#ifdef SP_GAME
#ifdef G2_PERFORMANCE_ANALYSIS
	if (com_G2Report && com_G2Report->integer)
	{
		re.G2Time_ReportTimers();
	}

	re.G2Time_ResetTimers();
#endif
}

/*
=================
Com_Shutdown
=================
*/
extern void Netchan_Shutdown();
void Com_Shutdown()
{
#else
#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_PreciseFrame += G2PerformanceTimer_PreciseFrame.End();

	if (com_G2Report && com_G2Report->integer)
	{
		G2Time_ReportTimers();
	}

	G2Time_ResetTimers();
#endif
}

/*
=================
Com_Shutdown
=================
*/
void MSG_shutdownHuffman();

void Com_Shutdown(void)
{
#endif
	CM_ClearMap();

	if (logfile)
	{
		FS_FCloseFile(logfile);
		logfile = 0;
#ifdef SP_GAME
	}

	if (speedslog)
	{
		FS_Write("\n};", strlen("\n};"), speedslog);
		FS_FCloseFile(speedslog);
		speedslog = 0;
	}

	if (camerafile)
	{
		FS_FCloseFile(camerafile);
		camerafile = 0;
#else
		com_logfile->integer = 0; //don't open up the log file again!!
#endif
	}

	if (com_journalFile)
	{
		FS_FCloseFile(com_journalFile);
		com_journalFile = 0;
	}

#ifdef SP_GAME
	SE_ShutDown(); //close the string packages

	Netchan_Shutdown();
#else
	MSG_shutdownHuffman();
#endif
	/*
		// Only used for testing changes to huffman frequency table when tuning.
		{
			extern float Huff_GetCR(void);
			char mess[256];
			sprintf(mess,"Eff. CR = %f\n",Huff_GetCR());
			OutputDebugString(mess);
		}
	*/
}

/*
==================
Field_Clear
==================
*/
void Field_Clear(field_t* edit)
{
	memset(edit->buffer, 0, MAX_EDIT_LINE);
	edit->cursor = 0;
	edit->scroll = 0;
}

/*
=============================================================================

CONSOLE LINE EDITING

==============================================================================
*/

static const char* completionString;
static char shortestMatch[MAX_TOKEN_CHARS];
static int matchCount;
// field we are working on, passed to Field_AutoComplete(&g_consoleCommand for instance)
static field_t* completionField;

/*
===============
FindMatches

===============
*/
static void FindMatches(const char* s)
{
	int i = 0;

	if (Q_stricmpn(s, completionString, strlen(completionString)))
	{
		return;
	}
	matchCount++;
	if (matchCount == 1)
	{
		Q_strncpyz(shortestMatch, s, sizeof shortestMatch);
		return;
	}

	// cut shortestMatch to the amount common with s
	for (i = 0; s[i]; i++)
	{
		if (tolower(shortestMatch[i]) != tolower(s[i]))
		{
			shortestMatch[i] = 0;
			break;
		}
	}
	if (!s[i])
	{
		shortestMatch[i] = 0;
	}
}

/*
===============
PrintMatches

===============
*/
#ifdef SP_GAME
static void PrintMatches(const char* s)
{
	if (!Q_stricmpn(s, shortestMatch, strlen(shortestMatch)))
	{
		Com_Printf(S_COLOR_GREY "Cmd  " S_COLOR_WHITE "%s\n", s);
#else
char* Cmd_DescriptionString(const char* cmd_name);

static void PrintMatches(const char* s)
{
	if (!Q_stricmpn(s, shortestMatch, static_cast<int>(strlen(shortestMatch))))
	{
		const char* description = Cmd_DescriptionString(s);
		Com_Printf(S_COLOR_GREY "Cmd   " S_COLOR_WHITE "%s\n", s);
		if (VALIDSTRING(description))
			Com_Printf(S_COLOR_GREEN "      %s" S_COLOR_WHITE "\n", description);
#endif
	}
}

/*
===============
PrintArgMatches

===============
*/
#if 0
// This is here for if ever commands with other argument completion
static void PrintArgMatches(const char* s) {
	if (!Q_stricmpn(s, shortestMatch, strlen(shortestMatch))) {
		Com_Printf(S_COLOR_WHITE "  %s\n", s);
	}
}
#endif

#ifdef SP_GAME
/*
===============
PrintKeyMatches

===============
*/
static void PrintKeyMatches(const char* s)
{
	if (!Q_stricmpn(s, shortestMatch, strlen(shortestMatch)))
	{
		Com_Printf(S_COLOR_GREY "Key  " S_COLOR_WHITE "%s\n", s);
	}
}
#else
#ifndef DEDICATED
/*
===============
PrintKeyMatches

===============
*/
static void PrintKeyMatches(const char* s)
{
	if (!Q_stricmpn(s, shortestMatch, strlen(shortestMatch)))
	{
		Com_Printf(S_COLOR_GREY "Key  " S_COLOR_WHITE "%s\n", s);
	}
}
#endif
#endif

/*
===============
PrintFileMatches

===============
*/
static void PrintFileMatches(const char* s)
{
	if (!Q_stricmpn(s, shortestMatch, strlen(shortestMatch)))
	{
		Com_Printf(S_COLOR_GREY "File " S_COLOR_WHITE "%s\n", s);
	}
}

#ifndef SP_GAME
/*
===============
PrintCvarMatches

===============
*/
char* Cvar_DescriptionString(const char* var_name);
#endif

/*
===============
PrintCvarMatches

===============
*/
static void PrintCvarMatches(const char* s)
{
#ifdef SP_GAME
	char value[TRUNCATE_LENGTH] = { 0 };
#endif

	if (!Q_stricmpn(s, shortestMatch, static_cast<int>(strlen(shortestMatch))))
	{
#ifndef SP_GAME
		char value[TRUNCATE_LENGTH] = { 0 };
		const char* description = Cvar_DescriptionString(s);
#endif
		Com_TruncateLongString(value, Cvar_VariableString(s));
#ifdef SP_GAME
		Com_Printf(
			S_COLOR_GREY "Cvar " S_COLOR_WHITE "%s = " S_COLOR_GREY "\"" S_COLOR_WHITE "%s" S_COLOR_GREY "\""
			S_COLOR_WHITE "\n", s, value);
#else
		Com_Printf(
			S_COLOR_GREY "Cvar  " S_COLOR_WHITE "%s = " S_COLOR_GREY "\"" S_COLOR_WHITE "%s" S_COLOR_GREY "\""
			S_COLOR_WHITE "\n", s, value);
		if (VALIDSTRING(description))
			Com_Printf(S_COLOR_GREEN "      %s" S_COLOR_WHITE "\n", description);
#endif
	}
}

/*
===============
Field_FindFirstSeparator
===============
*/
static char* Field_FindFirstSeparator(char* s)
{
	for (size_t i = 0; i < strlen(s); i++)
	{
		if (s[i] == ';')
			return &s[i];
	}

	return nullptr;
}

/*
===============
Field_Complete
===============
*/
#ifdef SP_GAME
static qboolean Field_Complete()
{
#else
static qboolean Field_Complete(void)
{
#endif
	if (matchCount == 0)
		return qtrue;

	const int completionOffset = strlen(completionField->buffer) - strlen(completionString);

	Q_strncpyz(&completionField->buffer[completionOffset], shortestMatch,
		sizeof completionField->buffer - completionOffset);

	completionField->cursor = strlen(completionField->buffer);

	if (matchCount == 1)
	{
		Q_strcat(completionField->buffer, sizeof completionField->buffer, " ");
		completionField->cursor++;
		return qtrue;
	}

	Com_Printf("%c%s\n", CONSOLE_PROMPT_CHAR, completionField->buffer);

	return qfalse;
}

#ifdef SP_GAME
/*
===============
Field_CompleteKeyname
===============
*/
void Field_CompleteKeyname()
{
	matchCount = 0;
	shortestMatch[0] = 0;

	Key_KeynameCompletion(FindMatches);

	if (!Field_Complete())
		Key_KeynameCompletion(PrintKeyMatches);
}
#else
#ifndef DEDICATED
/*
===============
Field_CompleteKeyname
===============
*/
void Field_CompleteKeyname(void)
{
	matchCount = 0;
	shortestMatch[0] = 0;

	Key_KeynameCompletion(FindMatches);

	if (!Field_Complete())
		Key_KeynameCompletion(PrintKeyMatches);
}
#endif
#endif

/*
===============
Field_CompleteFilename
===============
*/
void Field_CompleteFilename(const char* dir, const char* ext, const qboolean stripExt,
	const qboolean allowNonPureFilesOnDisk)
{
	matchCount = 0;
	shortestMatch[0] = 0;

	FS_FilenameCompletion(dir, ext, stripExt, FindMatches, allowNonPureFilesOnDisk);

	if (!Field_Complete())
		FS_FilenameCompletion(dir, ext, stripExt, PrintFileMatches, allowNonPureFilesOnDisk);
}

/*
===============
Field_CompleteCommand
===============
*/
void Field_CompleteCommand(char* cmd, const qboolean doCommands, const qboolean doCvars)
{
	// Skip leading whitespace and quotes
	cmd = Com_SkipCharset(cmd, " \"");

	Cmd_TokenizeStringIgnoreQuotes(cmd);
	int completionArgument = Cmd_Argc();

	// If there is trailing whitespace on the cmd
	if (*(cmd + strlen(cmd) - 1) == ' ')
	{
		completionString = "";
		completionArgument++;
	}
	else
		completionString = Cmd_Argv(completionArgument - 1);

	if (completionArgument > 1)
	{
		const char* baseCmd = Cmd_Argv(0);
		char* p = nullptr;

#ifdef SP_GAME
		if (baseCmd[0] == '\\' || baseCmd[0] == '/')
			baseCmd++;
#else
#ifndef DEDICATED
		if (baseCmd[0] == '\\' || baseCmd[0] == '/')
			baseCmd++;
#endif
#endif

		if ((p = Field_FindFirstSeparator(cmd)))
			Field_CompleteCommand(p + 1, qtrue, qtrue); // Compound command
		else
			Cmd_CompleteArgument(baseCmd, cmd, completionArgument);
	}
	else
	{
		if (completionString[0] == '\\' || completionString[0] == '/')
			completionString++;

		matchCount = 0;
		shortestMatch[0] = 0;

		if (strlen(completionString) == 0)
			return;

		if (doCommands)
			Cmd_CommandCompletion(FindMatches);

		if (doCvars)
			Cvar_CommandCompletion(FindMatches);

		if (!Field_Complete())
		{
			// run through again, printing matches
			if (doCommands)
				Cmd_CommandCompletion(PrintMatches);

			if (doCvars)
				Cvar_CommandCompletion(PrintCvarMatches);
		}
	}
}

/*
===============
Field_AutoComplete

Perform Tab expansion
===============
*/
void Field_AutoComplete(field_t* field)
{
	if (!field || !field->buffer[0])
		return;

	completionField = field;

	Field_CompleteCommand(completionField->buffer, qtrue, qtrue);
}

#ifndef SP_GAME
/*
==================
Com_RandomBytes

fills string array with len radom bytes, peferably from the OS randomizer
==================
*/
void Com_RandomBytes(byte* string, const int len)
{
	if (Sys_RandomBytes(string, len))
		return;

	Com_Printf("Com_RandomBytes: using weak randomization\n");
	for (int i = 0; i < len; i++)
		string[i] = static_cast<unsigned char>(rand() % 256);
}
#endif

/*
===============
Converts a UTF-8 character to UTF-32.
===============
*/
uint32_t ConvertUTF8ToUTF32(char* utf8CurrentChar, char** utf8NextChar)
{
	uint32_t utf32 = 0;
	char* c = utf8CurrentChar;

	if ((*c & 0x80) == 0)
		utf32 = *c++;
	else if ((*c & 0xE0) == 0xC0) // 110x xxxx
	{
		utf32 |= (*c++ & 0x1F) << 6;
		utf32 |= *c++ & 0x3F;
	}
	else if ((*c & 0xF0) == 0xE0) // 1110 xxxx
	{
		utf32 |= (*c++ & 0x0F) << 12;
		utf32 |= (*c++ & 0x3F) << 6;
		utf32 |= *c++ & 0x3F;
	}
	else if ((*c & 0xF8) == 0xF0) // 1111 0xxx
	{
		utf32 |= (*c++ & 0x07) << 18;
		utf32 |= (*c++ & 0x3F) << 12;
		utf32 |= (*c++ & 0x3F) << 6;
		utf32 |= *c++ & 0x3F;
	}
	else
	{
#ifdef SP_GAME
		Com_DPrintf("Unrecognised UTF-8 lead byte: 0x%x\n", static_cast<unsigned>(*c));
#else
		Com_DPrintf("Unrecognized UTF-8 lead byte: 0x%x\n", static_cast<unsigned>(*c));
#endif
		c++;
	}

	*utf8NextChar = c;

	return utf32;
}
