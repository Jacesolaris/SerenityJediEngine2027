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

#include "game/shr_names.h"

//
// NPC_misc.cpp
//

#include "game/b_local.h"
#include "qcommon/q_shared.h"
/*
Debug_Printf
*/
#ifdef SP_GAME
void Debug_Printf(const cvar_t* cv, const int debugLevel, char* fmt, ...)
{
#else
void Debug_Printf(const vmCvar_t* cv, const int debugLevel, char* fmt, ...)
{
#endif
	char* color = NULL;
	va_list argptr = SHR_ZERO;
	char msg[1024] = { 0 };

	if (cv->value < debugLevel)
		return;

	if (debugLevel == DEBUG_LEVEL_DETAIL)
		color = S_COLOR_WHITE;
	else if (debugLevel == DEBUG_LEVEL_INFO)
		color = S_COLOR_GREEN;
	else if (debugLevel == DEBUG_LEVEL_WARNING)
		color = S_COLOR_YELLOW;
#ifdef SP_GAME
	else if (debugLevel == DEBUG_LEVEL_ERROR)
		color = S_COLOR_RED;
#endif
	else // if (debugLevel == DEBUG_LEVEL_ERROR)
		color = S_COLOR_RED;

	va_start(argptr, fmt);
	Q_vsnprintf(msg, sizeof msg, fmt, argptr);
	va_end(argptr);

#ifdef SP_GAME
	gi.Printf("%s%5i:%s", color, level.time, msg);
}

/*
Debug_NPCPrintf
*/
void Debug_NPCPrintf(const gentity_t* printNPC, const cvar_t* cv, const int debugLevel, char* fmt, ...)
{
#else
	Com_Printf("%s%5i:%s", color, level.time, msg);
}

/*
Debug_NPCPrintf
*/
void Debug_NPCPrintf(const gentity_t* printNPC, const vmCvar_t* cv, const int debugLevel, char* fmt, ...)
{
#endif
	int color = 0;
	va_list argptr = SHR_ZERO;
	char msg[1024] = { 0 };

	if (cv->value < debugLevel)
	{
		return;
	}

#ifdef SP_GAME
	if (debugNPCName->string[0] && Q_stricmp(debugNPCName->string, printNPC->targetname) != 0)
	{
		return;
	}
#endif

	//	if ( debugNPCName.string[0] && Q_stricmp( debugNPCName.string, printNPC->targetname) != 0 )
	//	{
	//		return;
	//	}

	if (debugLevel == DEBUG_LEVEL_DETAIL)
		color = COLOR_WHITE;
	else if (debugLevel == DEBUG_LEVEL_INFO)
		color = COLOR_GREEN;
	else if (debugLevel == DEBUG_LEVEL_WARNING)
		color = COLOR_YELLOW;
#ifdef SP_GAME
	else if (debugLevel == DEBUG_LEVEL_ERROR)
		color = COLOR_RED;
#endif
	else // if (debugLevel == DEBUG_LEVEL_ERROR)
		color = COLOR_RED;

	va_start(argptr, fmt);
	Q_vsnprintf(msg, sizeof msg, fmt, argptr);
	va_end(argptr);

#ifdef SP_GAME
	gi.Printf("%c%c%5i (%s) %s", Q_COLOR_ESCAPE, color, level.time, printNPC->targetname, msg);
}
#else
	Com_Printf("%c%c%5i (%s) %s", Q_COLOR_ESCAPE, color, level.time, printNPC->targetname, msg);
}
#endif
