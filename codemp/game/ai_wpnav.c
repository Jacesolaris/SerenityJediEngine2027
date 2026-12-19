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

#include "g_local.h"
#include "qcommon/q_shared.h"
#include "ai_main.h"
#include <string.h>
#include "bg_saga.h"
#include <qcommon\q_math.h>
#include "g_public.h"
#include "bg_public.h"
#include <qcommon\q_color.h>
#include <qcommon\q_platform.h>
#include "bg_weapons.h"
#include <stdlib.h>
#include <qcommon\q_string.h>
#include "game/surfaceflags.h"

float gWPRenderTime = 0;
float gDeactivated = 0;
float gBotEdit = 0;
int gWPRenderedFrame = 0;

#define WPARRAY_BUFFER_SIZE 1048576
wpobject_t* gWPArray[MAX_WPARRAY_SIZE];
int gWPNum = 0;

int gLastPrintedIndex = -1;

nodeobject_t nodetable[MAX_NODETABLE_SIZE];
int nodenum; //so we can connect broken trails

int gLevelFlags = 0;

// ------------------------------------------------------------
// Returns a temporary string describing all waypoint flags.
// This is used by the waypoint editor and debug output.
// ------------------------------------------------------------
static char* GetFlagStr(const int flags)
{
	// static: the caller uses the string at once. (BG_Alloc is never freed: 256 bytes were lost on every call.)
	static char flagstr[256];
	int i = 0;

	if (flags == 0)
	{
		strcpy(flagstr, "none");
		return flagstr;
	}

	// Simple one‑character flags
	if ((flags & WPFLAG_JUMP) != 0) { flagstr[i++] = 'j'; }
	if ((flags & WPFLAG_DUCK) != 0) { flagstr[i++] = 'd'; }
	if ((flags & WPFLAG_SNIPEORCAMPSTAND) != 0) { flagstr[i++] = 'c'; }
	if ((flags & WPFLAG_WAITFORFUNC) != 0) { flagstr[i++] = 'f'; }
	if ((flags & WPFLAG_SNIPEORCAMP) != 0) { flagstr[i++] = 's'; }
	if ((flags & WPFLAG_ONEWAY_FWD) != 0) { flagstr[i++] = 'x'; }
	if ((flags & WPFLAG_ONEWAY_BACK) != 0) { flagstr[i++] = 'y'; }
	if ((flags & WPFLAG_GOALPOINT) != 0) { flagstr[i++] = 'g'; }
	if ((flags & WPFLAG_NOVIS) != 0) { flagstr[i++] = 'n'; }
	if ((flags & WPFLAG_NOMOVEFUNC) != 0) { flagstr[i++] = 'm'; }
	if ((flags & WPFLAG_DESTROY_FUNCBREAK) != 0) { flagstr[i++] = 'q'; }
	if ((flags & WPFLAG_REDONLY) != 0) { flagstr[i++] = 'r'; }
	if ((flags & WPFLAG_BLUEONLY) != 0) { flagstr[i++] = 'b'; }
	if ((flags & WPFLAG_FORCEPUSH) != 0) { flagstr[i++] = 'p'; }
	if ((flags & WPFLAG_FORCEPULL) != 0) { flagstr[i++] = 'o'; }

	// Multi‑character flags
	if ((flags & WPFLAG_RED_FLAG) != 0)
	{
		if (i > 0) { flagstr[i++] = ' '; }
		strcpy(flagstr + i, "red flag");
		i += 8;
	}

	if ((flags & WPFLAG_BLUE_FLAG) != 0)
	{
		if (i > 0) { flagstr[i++] = ' '; }
		strcpy(flagstr + i, "blue flag");
		i += 9;
	}

	if ((flags & WPFLAG_SIEGE_IMPERIALOBJ) != 0)
	{
		if (i > 0) { flagstr[i++] = ' '; }
		strcpy(flagstr + i, "saga_imp");
		i += 8;
	}

	if ((flags & WPFLAG_SIEGE_REBELOBJ) != 0)
	{
		if (i > 0) { flagstr[i++] = ' '; }
		strcpy(flagstr + i, "saga_reb");
		i += 8;
	}

	// New spawn flags
	if ((flags & WPFLAG_SPAWN_NEUTRAL) != 0)
	{
		if (i > 0) { flagstr[i++] = ' '; }
		strcpy(flagstr + i, "spawn_neutral");
		i += 13;
	}

	if ((flags & WPFLAG_SPAWN_TEAM_RED) != 0)
	{
		if (i > 0) { flagstr[i++] = ' '; }
		strcpy(flagstr + i, "spawn_red");
		i += 9;
	}

	if ((flags & WPFLAG_SPAWN_TEAM_BLUE) != 0)
	{
		if (i > 0) { flagstr[i++] = ' '; }
		strcpy(flagstr + i, "spawn_blue");
		i += 10;
	}

	// Null‑terminate
	flagstr[i] = '\0';

	if (i == 0)
	{
		strcpy(flagstr, "unknown");
	}

	return flagstr;
}

void G_TestLine(vec3_t start, vec3_t end, const int color, const int time)
{
	gentity_t* te = G_TempEntity(start, EV_TESTLINE);
	VectorCopy(start, te->s.origin);
	VectorCopy(end, te->s.origin2);
	te->s.time2 = time;
	te->s.weapon = color;
	te->r.svFlags |= SVF_BROADCAST;
}

void G_BlockLine(vec3_t start, vec3_t end, const int color, const int time)
{
	gentity_t* te = G_TempEntity(start, EV_BLOCKLINE);
	VectorCopy(start, te->s.origin);
	VectorCopy(end, te->s.origin2);
	te->s.time2 = time;
	te->s.weapon = color;
	te->r.svFlags |= SVF_BROADCAST;
}

void AutosaveRender();
void SpawnPointRender();

void BotWaypointRender(void)
{
	int i = 0;
	gentity_t* plum = NULL;

	if (!gBotEdit)
	{
		return;
	}

	int bestindex = 0;

	if (gWPRenderTime > level.time)
	{
		goto checkprint;
	}

	gWPRenderTime = level.time + 100;

	i = gWPRenderedFrame;
	const int inc_checker = gWPRenderedFrame;

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse)
		{
			plum = G_TempEntity(gWPArray[i]->origin, EV_SCOREPLUM);
			plum->r.svFlags |= SVF_BROADCAST;
			plum->s.time = i;

			int n = 0;

			while (n < gWPArray[i]->neighbornum)
			{
				if (gWPArray[i]->neighbors[n].forceJumpTo && gWPArray[gWPArray[i]->neighbors[n].num])
				{
					G_TestLine(gWPArray[i]->origin, gWPArray[gWPArray[i]->neighbors[n].num]->origin, 0x0000ff, 5000);
				}
				n++;
			}

			gWPRenderedFrame++;
		}
		else
		{
			gWPRenderedFrame = 0;
			break;
		}

		if (i - inc_checker > 4)
		{
			break; //don't render too many at once
		}
		i++;
	}

	if (i >= gWPNum)
	{
		gWPRenderedFrame = 0;
	}

	AutosaveRender();
	SpawnPointRender();

checkprint:

	if (!bot_wp_info.value)
	{
		return;
	}

	const gentity_t* viewent = &g_entities[0]; //only show info to the first client

	if (!viewent || !viewent->client)
	{
		//client isn't in the game yet?
		return;
	}

	float bestdist = 256; //max distance for showing point info
	int gotbestindex = 0;

	i = 0;

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse)
		{
			vec3_t a = { 0 };
			VectorSubtract(viewent->client->ps.origin, gWPArray[i]->origin, a);

			const float checkdist = VectorLength(a);

			if (checkdist < bestdist)
			{
				bestdist = checkdist;
				bestindex = i;
				gotbestindex = 1;
			}
		}
		i++;
	}

	if (gotbestindex && bestindex != gLastPrintedIndex)
	{
		char* flagstr = GetFlagStr(gWPArray[bestindex]->flags);
		gLastPrintedIndex = bestindex;
		trap->Print(S_COLOR_YELLOW "Waypoint %i\nFlags - %i (%s) (w%f)\nOrigin - (%i %i %i)\n",
			gWPArray[bestindex]->index, gWPArray[bestindex]->flags, flagstr, gWPArray[bestindex]->weight,
			(int)gWPArray[bestindex]->origin[0], (int)gWPArray[bestindex]->origin[1],
			(int)gWPArray[bestindex]->origin[2]);
		//GetFlagStr allocates 128 bytes for this, if it's changed then obviously this must be as well
		B_TempFree(128); //flagstr

		plum = G_TempEntity(gWPArray[bestindex]->origin, EV_SCOREPLUM);
		plum->r.svFlags |= SVF_BROADCAST;
		plum->s.time = bestindex; //render it once
	}
	else if (!gotbestindex)
	{
		gLastPrintedIndex = -1;
	}
}

/*
==========================
TransferWPData

Copies waypoint data from index `from` to index `to`.

- Validates both source and destination pointers
- Allocates destination if needed
- Prevents NULL dereference (fixes C6011)
- Preserves original behaviour
==========================
*/
static void TransferWPData(const int from, const int to)
{
	/* Validate source waypoint */
	if (gWPArray[from] == NULL)
	{
		trap->Print(S_COLOR_RED
			"ERROR: TransferWPData: source waypoint %d is NULL\n", from);
		return; /* Prevents NULL dereference */
	}

	/* Ensure destination waypoint exists */
	if (gWPArray[to] == NULL)
	{
		gWPArray[to] = (wpobject_t*)B_Alloc(sizeof(wpobject_t));

		if (gWPArray[to] == NULL)
		{
			trap->Print(S_COLOR_RED
				"FATAL ERROR: TransferWPData: Could not allocate memory for waypoint %d\n",
				to);
			return;
		}
	}

	/* Copy fields safely */
	gWPArray[to]->flags = gWPArray[from]->flags;
	gWPArray[to]->weight = gWPArray[from]->weight;
	gWPArray[to]->associated_entity = gWPArray[from]->associated_entity;
	gWPArray[to]->disttonext = gWPArray[from]->disttonext;
	gWPArray[to]->forceJumpTo = gWPArray[from]->forceJumpTo;
	gWPArray[to]->index = to;
	gWPArray[to]->inuse = gWPArray[from]->inuse;

	VectorCopy(gWPArray[from]->origin, gWPArray[to]->origin);
}

// ------------------------------------------------------------
// CreateNewWP
// Creates a new waypoint at the given origin with the given flags.
// Safe, modernized, and warning‑free.
// ------------------------------------------------------------
static void CreateNewWP(vec3_t origin, const int flags)
{
	// Bounds check
	if (gWPNum >= MAX_WPARRAY_SIZE)
	{
		if (RMG.integer == 0)
		{
			trap->Print(S_COLOR_YELLOW "Warning: Waypoint limit hit (%i)\n", MAX_WPARRAY_SIZE);
		}
		return;
	}

	// Allocate waypoint slot if needed
	if (gWPArray[gWPNum] == NULL)
	{
		gWPArray[gWPNum] = (wpobject_t*)B_Alloc(sizeof(wpobject_t));
	}

	// Allocation failed — abort safely
	if (gWPArray[gWPNum] == NULL)
	{
		trap->Print(S_COLOR_RED "ERROR: Could not allocate memory for waypoint\n");
		return;
	}

	// ------------------------------------------------------------
	// Initialize waypoint fields
	// ------------------------------------------------------------
	gWPArray[gWPNum]->flags = flags;
	gWPArray[gWPNum]->weight = 0;                 // calculated elsewhere
	gWPArray[gWPNum]->associated_entity = ENTITYNUM_NONE;    // set elsewhere
	gWPArray[gWPNum]->forceJumpTo = 0;
	gWPArray[gWPNum]->disttonext = 0;                 // calculated elsewhere
	gWPArray[gWPNum]->index = gWPNum;
	gWPArray[gWPNum]->inuse = 1;                 // explicit int

	VectorCopy(origin, gWPArray[gWPNum]->origin);

	gWPNum++;
}

// ------------------------------------------------------------
// CreateNewWP_FromObject
// Creates a new waypoint by copying an existing wpobject_t.
// Safe, modernized, and warning‑free.
// ------------------------------------------------------------
static qboolean CreateNewWP_FromObject(const wpobject_t* wp)
{
	// Bounds check (LoadPathData, the only caller, says once per route file how many were left out - this said it
	// for every one: 2034 lines at each start of t1_surprise, 2026-12-12)
	if (gWPNum >= MAX_WPARRAY_SIZE)
	{
		return qfalse;
	}

	// Allocate waypoint slot if needed
	if (gWPArray[gWPNum] == NULL)
	{
		gWPArray[gWPNum] = (wpobject_t*)B_Alloc(sizeof(wpobject_t));
	}

	// Allocation failed — abort safely
	if (gWPArray[gWPNum] == NULL)
	{
		trap->Print(S_COLOR_RED "ERROR: Could not allocate memory for waypoint\n");
		return qfalse;
	}

	// ------------------------------------------------------------
	// Copy waypoint data
	// ------------------------------------------------------------
	gWPArray[gWPNum]->flags = wp->flags;
	gWPArray[gWPNum]->weight = wp->weight;
	gWPArray[gWPNum]->associated_entity = wp->associated_entity;
	gWPArray[gWPNum]->disttonext = wp->disttonext;
	gWPArray[gWPNum]->forceJumpTo = wp->forceJumpTo;
	gWPArray[gWPNum]->index = gWPNum;
	gWPArray[gWPNum]->inuse = 1;          // explicit qtrue not needed; it's an int
	VectorCopy(wp->origin, gWPArray[gWPNum]->origin);

	gWPArray[gWPNum]->neighbornum = wp->neighbornum;

	// Copy neighbors
	for (int n = 0; n < wp->neighbornum; n++)
	{
		gWPArray[gWPNum]->neighbors[n].num = wp->neighbors[n].num;
		gWPArray[gWPNum]->neighbors[n].forceJumpTo = wp->neighbors[n].forceJumpTo;
	}

	// ------------------------------------------------------------
	// Special-case: flag waypoints
	// ------------------------------------------------------------
	if ((gWPArray[gWPNum]->flags & WPFLAG_RED_FLAG) != 0)
	{
		flagRed = gWPArray[gWPNum];
		oFlagRed = flagRed;
	}
	else if ((gWPArray[gWPNum]->flags & WPFLAG_BLUE_FLAG) != 0)
	{
		flagBlue = gWPArray[gWPNum];
		oFlagBlue = flagBlue;
	}

	gWPNum++;
	return qtrue;
}

static void RemoveWP(void)
{
	if (gWPNum <= 0)
	{
		return;
	}

	gWPNum--;

	if (!gWPArray[gWPNum] || !gWPArray[gWPNum]->inuse)
	{
		return;
	}

	//B_Free((wpobject_t *)gWPArray[gWPNum]);
	if (gWPArray[gWPNum])
	{
		memset(gWPArray[gWPNum], 0, sizeof * gWPArray[gWPNum]);
	}

	//gWPArray[gWPNum] = NULL;

	if (gWPArray[gWPNum])
	{
		gWPArray[gWPNum]->inuse = 0;
	}
}

void RemoveAllWP(void)
{
	while (gWPNum)
	{
		RemoveWP();
	}
}

static void RemoveWP_InTrail(const int afterindex)
{
	int foundindex = 0;
	int foundanindex = 0;
	int didchange = 0;
	int i = 0;

	if (afterindex < 0 || afterindex >= gWPNum)
	{
		trap->Print(S_COLOR_YELLOW "Waypoint number %i does not exist\n", afterindex);
		return;
	}

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->index == afterindex)
		{
			foundindex = i;
			foundanindex = 1;
			break;
		}

		i++;
	}

	if (!foundanindex)
	{
		trap->Print(S_COLOR_YELLOW "Waypoint index %i should exist, but does not (?)\n", afterindex);
		return;
	}

	i = 0;

	while (i <= gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->index == foundindex)
		{
			//B_Free(gWPArray[i]);

			//Keep reusing the memory
			memset(gWPArray[i], 0, sizeof * gWPArray[i]);

			//gWPArray[i] = NULL;
			gWPArray[i]->inuse = 0;
			didchange = 1;
		}
		else if (gWPArray[i] && didchange)
		{
			TransferWPData(i, i - 1);
			//B_Free(gWPArray[i]);

			//Keep reusing the memory
			memset(gWPArray[i], 0, sizeof * gWPArray[i]);

			//gWPArray[i] = NULL;
			gWPArray[i]->inuse = 0;
		}

		i++;
	}
	gWPNum--;
}

static int CreateNewWP_InTrail(vec3_t origin, const int flags, const int afterindex)
{
	int foundindex = 0;
	int foundanindex = 0;
	int i = 0;

	if (gWPNum >= MAX_WPARRAY_SIZE)
	{
		if (!RMG.integer)
		{
			trap->Print(S_COLOR_YELLOW "Warning: Waypoint limit hit (%i)\n", MAX_WPARRAY_SIZE);
		}
		return 0;
	}

	if (afterindex < 0 || afterindex >= gWPNum)
	{
		trap->Print(S_COLOR_YELLOW "Waypoint number %i does not exist\n", afterindex);
		return 0;
	}

	// Find the array index that holds waypoint index == afterindex
	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->index == afterindex)
		{
			foundindex = i;
			foundanindex = 1;
			break;
		}
		i++;
	}

	if (!foundanindex)
	{
		trap->Print(S_COLOR_YELLOW "Waypoint index %i should exist, but does not (?)\n", afterindex);
		return 0;
	}

	i = gWPNum;

	// FIX: ensure we never go below 0
	while (i >= 0)
	{
		// FIX: ensure gWPArray[i] is valid before dereferencing
		if (i < gWPNum && gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->index != foundindex)
		{
			TransferWPData(i, i + 1);
		}
		else if (i < gWPNum && gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->index == foundindex)
		{
			i++;

			if (!gWPArray[i])
			{
				gWPArray[i] = (wpobject_t*)B_Alloc(sizeof(wpobject_t));
				if (!gWPArray[i])   // FIX: allocation failure guard
				{
					trap->Print(S_COLOR_RED "ERROR: Could not allocate memory for waypoint\n");
					return 0;
				}
			}

			gWPArray[i]->flags = flags;
			gWPArray[i]->weight = 0;
			gWPArray[i]->associated_entity = ENTITYNUM_NONE;
			gWPArray[i]->disttonext = 0;
			gWPArray[i]->forceJumpTo = 0;
			gWPArray[i]->index = i;
			gWPArray[i]->inuse = 1;
			VectorCopy(origin, gWPArray[i]->origin);

			gWPNum++;
			break;
		}

		i--;
	}

	return 1;
}

static int CreateNewWP_InsertUnder(vec3_t origin, const int flags, const int afterindex)
{
	int foundindex = 0;
	int foundanindex = 0;
	int i = 0;

	if (gWPNum >= MAX_WPARRAY_SIZE)
	{
		if (!RMG.integer)
		{
			trap->Print(S_COLOR_YELLOW "Warning: Waypoint limit hit (%i)\n", MAX_WPARRAY_SIZE);
		}
		return 0;
	}

	if (afterindex < 0 || afterindex >= gWPNum)
	{
		trap->Print(S_COLOR_YELLOW "Waypoint number %i does not exist\n", afterindex);
		return 0;
	}

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->index == afterindex)
		{
			foundindex = i;
			foundanindex = 1;
			break;
		}

		i++;
	}

	if (!foundanindex)
	{
		trap->Print(S_COLOR_YELLOW "Waypoint index %i should exist, but does not (?)\n", afterindex);
		return 0;
	}

	i = gWPNum;

	while (i >= 0)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->index != foundindex)
		{
			TransferWPData(i, i + 1);
		}
		else if (gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->index == foundindex)
		{
			//i++;
			TransferWPData(i, i + 1);

			if (!gWPArray[i])
			{
				gWPArray[i] = (wpobject_t*)B_Alloc(sizeof(wpobject_t));
			}

			gWPArray[i]->flags = flags;
			gWPArray[i]->weight = 0; //calculated elsewhere
			gWPArray[i]->associated_entity = ENTITYNUM_NONE; //set elsewhere
			gWPArray[i]->disttonext = 0; //calculated elsewhere
			gWPArray[i]->forceJumpTo = 0;
			gWPArray[i]->index = i;
			gWPArray[i]->inuse = 1;
			VectorCopy(origin, gWPArray[i]->origin);
			gWPNum++;
			break;
		}

		i--;
	}

	return 1;
}

static void TeleportToWP(const gentity_t* pl, const int afterindex)
{
	if (!pl || !pl->client)
	{
		return;
	}

	int foundindex = 0;
	int foundanindex = 0;
	int i = 0;

	if (afterindex < 0 || afterindex >= gWPNum)
	{
		trap->Print(S_COLOR_YELLOW "Waypoint number %i does not exist\n", afterindex);
		return;
	}

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->index == afterindex)
		{
			foundindex = i;
			foundanindex = 1;
			break;
		}

		i++;
	}

	if (!foundanindex)
	{
		trap->Print(S_COLOR_YELLOW "Waypoint index %i should exist, but does not (?)\n", afterindex);
		return;
	}

	VectorCopy(gWPArray[foundindex]->origin, pl->client->ps.origin);
}

static void WPFlagsModify(const int wpnum, const int flags)
{
	if (wpnum < 0 || wpnum >= gWPNum || !gWPArray[wpnum] || !gWPArray[wpnum]->inuse)
	{
		trap->Print(S_COLOR_YELLOW "WPFlagsModify: Waypoint %i does not exist\n", wpnum);
		return;
	}

	gWPArray[wpnum]->flags = flags;
}

static int NotWithinRange(const int base, const int extent)
{
	if (extent > base && base + 5 >= extent)
	{
		return 0;
	}

	if (extent < base && base - 5 <= extent)
	{
		return 0;
	}

	return 1;
}

static int NodeHere(vec3_t spot)
{
	int i = 0;

	while (i < nodenum)
	{
		if ((int)nodetable[i].origin[0] == (int)spot[0] &&
			(int)nodetable[i].origin[1] == (int)spot[1])
		{
			if ((int)nodetable[i].origin[2] == (int)spot[2] ||
				(int)nodetable[i].origin[2] < (int)spot[2] && (int)nodetable[i].origin[2] + 5 > (int)spot[2] ||
				(int)nodetable[i].origin[2] > (int)spot[2] && (int)nodetable[i].origin[2] - 5 < (int)spot[2])
			{
				return 1;
			}
		}
		i++;
	}

	return 0;
}

static int CanGetToVector(vec3_t org1, vec3_t org2, vec3_t mins, vec3_t maxs)
{
	trace_t tr = { 0 };

	trap->Trace(&tr, org1, mins, maxs, org2, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction == 1 && !tr.startsolid && !tr.allsolid)
	{
		return 1;
	}

	return 0;
}

#if 0
static int CanGetToVectorTravel(vec3_t org1, vec3_t org2, vec3_t mins, vec3_t maxs)
{
	trace_t tr;
	vec3_t a, ang, fwd;
	vec3_t midpos, dmid;
	float startheight, midheight, fLen;

	mins[2] = -13;
	maxs[2] = 13;

	trap->Trace(&tr, org1, mins, maxs, org2, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction != 1 || tr.startsolid || tr.allsolid)
	{
		return 0;
	}

	VectorSubtract(org2, org1, a);

	vectoangles(a, ang);

	AngleVectors(ang, fwd, NULL, NULL);

	fLen = VectorLength(a) / 2;

	midpos[0] = org1[0] + fwd[0] * fLen;
	midpos[1] = org1[1] + fwd[1] * fLen;
	midpos[2] = org1[2] + fwd[2] * fLen;

	VectorCopy(org1, dmid);
	dmid[2] -= 1024;

	trap->Trace(&tr, midpos, NULL, NULL, dmid, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

	startheight = org1[2] - tr.endpos[2];

	VectorCopy(midpos, dmid);
	dmid[2] -= 1024;

	trap->Trace(&tr, midpos, NULL, NULL, dmid, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

	if (tr.startsolid || tr.allsolid)
	{
		return 1;
	}

	midheight = midpos[2] - tr.endpos[2];

	if (midheight > startheight * 2)
	{
		return 0; //too steep of a drop.. can't go on
	}

	return 1;
}
#else
static int CanGetToVectorTravel(vec3_t org1, vec3_t moveTo, vec3_t mins, vec3_t maxs)
//int ExampleAnimEntMove(gentity_t *self, vec3_t moveTo, float stepSize)
{
	trace_t tr = { 0 };
	vec3_t stepTo = { 0 };
	vec3_t stepSub = { 0 };
	vec3_t stepGoal = { 0 };
	vec3_t workingOrg = { 0 };
	vec3_t lastIncrement = { 0 };
	int didMove = 0;
	const int traceMask = MASK_PLAYERSOLID;
	qboolean initialDone = qfalse;

	VectorCopy(org1, workingOrg);
	VectorCopy(org1, lastIncrement);

	VectorCopy(moveTo, stepTo);
	stepTo[2] = workingOrg[2];

	VectorSubtract(stepTo, workingOrg, stepSub);
	float stepSize = VectorLength(stepSub); //make the step size the length of the original positions without Z

	VectorNormalize(stepSub);

	while (!initialDone || didMove)
	{
		vec3_t finalMeasure = { 0 };
		initialDone = qtrue;
		didMove = 0;

		stepGoal[0] = workingOrg[0] + stepSub[0] * stepSize;
		stepGoal[1] = workingOrg[1] + stepSub[1] * stepSize;
		stepGoal[2] = workingOrg[2] + stepSub[2] * stepSize;

		trap->Trace(&tr, workingOrg, mins, maxs, stepGoal, ENTITYNUM_NONE, traceMask, qfalse, 0, 0);

		if (!tr.startsolid && !tr.allsolid && tr.fraction)
		{
			vec3_t vecSub = { 0 };
			VectorSubtract(workingOrg, tr.endpos, vecSub);

			if (VectorLength(vecSub) > stepSize / 2)
			{
				workingOrg[0] = tr.endpos[0];
				workingOrg[1] = tr.endpos[1];
				didMove = 1;
			}
		}

		if (didMove != 1)
		{
			//stair check
			vec3_t trFrom = { 0 };
			vec3_t trTo = { 0 };
			vec3_t trDir = { 0 };
			vec3_t vecMeasure = { 0 };

			VectorCopy(tr.endpos, trFrom);
			trFrom[2] += 16;

			VectorSubtract(/*tr.endpos*/stepGoal, workingOrg, trDir);
			VectorNormalize(trDir);
			trTo[0] = tr.endpos[0] + trDir[0] * 2;
			trTo[1] = tr.endpos[1] + trDir[1] * 2;
			trTo[2] = tr.endpos[2] + trDir[2] * 2;
			trTo[2] += 16;

			VectorSubtract(trFrom, trTo, vecMeasure);

			if (VectorLength(vecMeasure) > 1)
			{
				trap->Trace(&tr, trFrom, mins, maxs, trTo, ENTITYNUM_NONE, traceMask, qfalse, 0, 0);

				if (!tr.startsolid && !tr.allsolid && tr.fraction == 1)
				{
					//clear trace here, probably up a step
					vec3_t trDown = { 0 };
					vec3_t trUp = { 0 };
					VectorCopy(tr.endpos, trUp);
					VectorCopy(tr.endpos, trDown);
					trDown[2] -= 16;

					trap->Trace(&tr, trFrom, mins, maxs, trTo, ENTITYNUM_NONE, traceMask, qfalse, 0, 0);

					if (!tr.startsolid && !tr.allsolid)
					{
						//plop us down on the step after moving up
						VectorCopy(tr.endpos, workingOrg);
						didMove = 1;
					}
				}
			}
		}

		VectorSubtract(lastIncrement, workingOrg, finalMeasure);
		const float measureLength = VectorLength(finalMeasure);

		if (!measureLength)
		{
			//no progress, break out. If last movement was a sucess didMove will equal 1.
			break;
		}

		stepSize -= measureLength; //subtract the progress distance from the step size so we don't overshoot the mark.
		if (stepSize <= 0)
		{
			break;
		}

		VectorCopy(workingOrg, lastIncrement);
	}

	return didMove;
}
#endif

static int ConnectTrail(const int startindex, const int endindex, const qboolean behind_the_scenes)
{
	static byte extendednodes[MAX_NODETABLE_SIZE];
	//for storing checked nodes and not trying to extend them each a bazillion times
	float branchDistance = 0.0f;
	float maxDistFactor = 256;
	vec3_t a = { 0 };
	vec3_t startplace = { 0 }, starttrace = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };
	vec3_t testspot = { 0 };
	vec3_t validspotpos = { 0 };
	trace_t tr = { 0 };

	memset(extendednodes, 0, sizeof extendednodes);

	if (RMG.integer)
	{
		//this might be temporary. Or not.
		if (!(gWPArray[startindex]->flags & WPFLAG_NEVERONEWAY) &&
			!(gWPArray[endindex]->flags & WPFLAG_NEVERONEWAY))
		{
			gWPArray[startindex]->flags |= WPFLAG_ONEWAY_FWD;
			gWPArray[endindex]->flags |= WPFLAG_ONEWAY_BACK;
		}
		return 0;
	}

	if (!RMG.integer)
	{
		branchDistance = TABLE_BRANCH_DISTANCE;
	}
	else
	{
		branchDistance = 512;
		//be less precise here, terrain is fairly broad, and we don't want to take an hour precalculating
	}

	if (RMG.integer)
	{
		maxDistFactor = 700;
	}

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = 0;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 0;

	nodenum = 0;
	int foundit = 0;

	int i = 0;

	int successnodeindex = 0;

	while (i < MAX_NODETABLE_SIZE) //clear it out before using it
	{
		nodetable[i].flags = 0;
		//		nodetable[i].index = 0;
		nodetable[i].inuse = 0;
		nodetable[i].neighbornum = 0;
		nodetable[i].origin[0] = 0;
		nodetable[i].origin[1] = 0;
		nodetable[i].origin[2] = 0;
		nodetable[i].weight = 0;

		extendednodes[i] = 0;

		i++;
	}

	if (!behind_the_scenes)
	{
		trap->Print(S_COLOR_YELLOW "Point %i is not connected to %i - Repairing...\n", startindex, endindex);
	}

	VectorCopy(gWPArray[startindex]->origin, startplace);

	VectorCopy(startplace, starttrace);

	starttrace[2] -= 4096;

	trap->Trace(&tr, startplace, NULL, NULL, starttrace, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

	const float baseheight = startplace[2] - tr.endpos[2];

	int cancontinue = 1;

	VectorCopy(startplace, nodetable[nodenum].origin);
	nodetable[nodenum].weight = 1;
	nodetable[nodenum].inuse = 1;
	//	nodetable[nodenum].index = nodenum;
	nodenum++;

	while (nodenum < MAX_NODETABLE_SIZE && !foundit && cancontinue)
	{
		if (RMG.integer)
		{
			//adjust the branch distance dynamically depending on the distance from the start and end points.
			vec3_t start_dist = { 0 };
			vec3_t end_dist = { 0 };

			VectorSubtract(nodetable[nodenum - 1].origin, gWPArray[startindex]->origin, start_dist);
			VectorSubtract(nodetable[nodenum - 1].origin, gWPArray[endindex]->origin, end_dist);

			const float start_distf = VectorLength(start_dist);
			const float end_distf = VectorLength(end_dist);

			if (start_distf < 64 || end_distf < 64)
			{
				branchDistance = 64;
			}
			else if (start_distf < 128 || end_distf < 128)
			{
				branchDistance = 128;
			}
			else if (start_distf < 256 || end_distf < 256)
			{
				branchDistance = 256;
			}
			else if (start_distf < 512 || end_distf < 512)
			{
				branchDistance = 512;
			}
			else
			{
				branchDistance = 800;
			}
		}
		cancontinue = 0;
		i = 0;
		const int prenodestart = nodenum;

		while (i < prenodestart)
		{
			if (extendednodes[i] != 1)
			{
				VectorSubtract(gWPArray[endindex]->origin, nodetable[i].origin, a);
				const float fvecmeas = VectorLength(a);

				if (fvecmeas < 128 && CanGetToVector(gWPArray[endindex]->origin, nodetable[i].origin, mins, maxs))
				{
					foundit = 1;
					successnodeindex = i;
					break;
				}

				VectorCopy(nodetable[i].origin, testspot);
				testspot[0] += branchDistance;

				VectorCopy(testspot, starttrace);

				starttrace[2] -= 4096;

				trap->Trace(&tr, testspot, NULL, NULL, starttrace, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

				testspot[2] = tr.endpos[2] + baseheight;

				if (!NodeHere(testspot) && !tr.startsolid && !tr.allsolid && CanGetToVector(
					nodetable[i].origin, testspot, mins, maxs))
				{
					VectorCopy(testspot, nodetable[nodenum].origin);
					nodetable[nodenum].inuse = 1;
					//					nodetable[nodenum].index = nodenum;
					nodetable[nodenum].weight = nodetable[i].weight + 1;
					nodetable[nodenum].neighbornum = i;
					if (nodetable[i].origin[2] - nodetable[nodenum].origin[2] > 50)
					{
						//if there's a big drop, make sure we know we can't just magically fly back up
						nodetable[nodenum].flags = WPFLAG_ONEWAY_FWD;
					}
					nodenum++;
					cancontinue = 1;
				}

				if (nodenum >= MAX_NODETABLE_SIZE)
				{
					break; //failure
				}

				VectorCopy(nodetable[i].origin, testspot);
				testspot[0] -= branchDistance;

				VectorCopy(testspot, starttrace);

				starttrace[2] -= 4096;

				trap->Trace(&tr, testspot, NULL, NULL, starttrace, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

				testspot[2] = tr.endpos[2] + baseheight;

				if (!NodeHere(testspot) && !tr.startsolid && !tr.allsolid && CanGetToVector(
					nodetable[i].origin, testspot, mins, maxs))
				{
					VectorCopy(testspot, nodetable[nodenum].origin);
					nodetable[nodenum].inuse = 1;
					//					nodetable[nodenum].index = nodenum;
					nodetable[nodenum].weight = nodetable[i].weight + 1;
					nodetable[nodenum].neighbornum = i;
					if (nodetable[i].origin[2] - nodetable[nodenum].origin[2] > 50)
					{
						//if there's a big drop, make sure we know we can't just magically fly back up
						nodetable[nodenum].flags = WPFLAG_ONEWAY_FWD;
					}
					nodenum++;
					cancontinue = 1;
				}

				if (nodenum >= MAX_NODETABLE_SIZE)
				{
					break; //failure
				}

				VectorCopy(nodetable[i].origin, testspot);
				testspot[1] += branchDistance;

				VectorCopy(testspot, starttrace);

				starttrace[2] -= 4096;

				trap->Trace(&tr, testspot, NULL, NULL, starttrace, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

				testspot[2] = tr.endpos[2] + baseheight;

				if (!NodeHere(testspot) && !tr.startsolid && !tr.allsolid && CanGetToVector(
					nodetable[i].origin, testspot, mins, maxs))
				{
					VectorCopy(testspot, nodetable[nodenum].origin);
					nodetable[nodenum].inuse = 1;
					//					nodetable[nodenum].index = nodenum;
					nodetable[nodenum].weight = nodetable[i].weight + 1;
					nodetable[nodenum].neighbornum = i;
					if (nodetable[i].origin[2] - nodetable[nodenum].origin[2] > 50)
					{
						//if there's a big drop, make sure we know we can't just magically fly back up
						nodetable[nodenum].flags = WPFLAG_ONEWAY_FWD;
					}
					nodenum++;
					cancontinue = 1;
				}

				if (nodenum >= MAX_NODETABLE_SIZE)
				{
					break; //failure
				}

				VectorCopy(nodetable[i].origin, testspot);
				testspot[1] -= branchDistance;

				VectorCopy(testspot, starttrace);

				starttrace[2] -= 4096;

				trap->Trace(&tr, testspot, NULL, NULL, starttrace, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);

				testspot[2] = tr.endpos[2] + baseheight;

				if (!NodeHere(testspot) && !tr.startsolid && !tr.allsolid && CanGetToVector(
					nodetable[i].origin, testspot, mins, maxs))
				{
					VectorCopy(testspot, nodetable[nodenum].origin);
					nodetable[nodenum].inuse = 1;
					//					nodetable[nodenum].index = nodenum;
					nodetable[nodenum].weight = nodetable[i].weight + 1;
					nodetable[nodenum].neighbornum = i;
					if (nodetable[i].origin[2] - nodetable[nodenum].origin[2] > 50)
					{
						//if there's a big drop, make sure we know we can't just magically fly back up
						nodetable[nodenum].flags = WPFLAG_ONEWAY_FWD;
					}
					nodenum++;
					cancontinue = 1;
				}

				if (nodenum >= MAX_NODETABLE_SIZE)
				{
					break; //failure
				}

				extendednodes[i] = 1;
			}

			i++;
		}
	}

	if (!foundit)
	{
#ifndef _DEBUG //if debug just always print this.
		if (!behind_the_scenes)
#endif
		{
			trap->Print(S_COLOR_RED "Could not link %i to %i, unreachable by node branching.\n", startindex, endindex);
		}
		gWPArray[startindex]->flags |= WPFLAG_ONEWAY_FWD;
		gWPArray[endindex]->flags |= WPFLAG_ONEWAY_BACK;
		if (!behind_the_scenes)
		{
			trap->Print(
				S_COLOR_YELLOW
				"Since points cannot be connected, point %i has been flagged as only-forward and point %i has been flagged as only-backward.\n",
				startindex, endindex);
		}

		/*while (nodenum >= 0)
		{
			if (nodetable[nodenum].origin[0] || nodetable[nodenum].origin[1] || nodetable[nodenum].origin[2])
			{
				CreateNewWP(nodetable[nodenum].origin, nodetable[nodenum].flags);
			}

			nodenum--;
		}*/
		//The above code transfers nodes into the "rendered" waypoint array. Strictly for debugging.

		if (!behind_the_scenes)
		{
			//just use what we have if we're auto-pathing the level
			return 0;
		}
		int n_count = 0;
		int ideal_node = -1;
		float best_dist = 0;

		if (nodenum <= 10)
		{
			//not enough to even really bother.
			return 0;
		}

		//Since it failed, find whichever node is closest to the desired end.
		while (n_count < nodenum)
		{
			vec3_t end_dist = { 0 };
			VectorSubtract(nodetable[n_count].origin, gWPArray[endindex]->origin, end_dist);
			const float test_dist = VectorLength(end_dist);
			if (ideal_node == -1)
			{
				ideal_node = n_count;
				best_dist = test_dist;
				n_count++;
				continue;
			}

			if (test_dist < best_dist)
			{
				ideal_node = n_count;
				best_dist = test_dist;
			}

			n_count++;
		}

		if (ideal_node == -1)
		{
			return 0;
		}

		successnodeindex = ideal_node;
	}

	i = successnodeindex;
	const int insertindex = startindex;
	int failsafe = 0;
	VectorCopy(gWPArray[startindex]->origin, validspotpos);

	while (failsafe < MAX_NODETABLE_SIZE && i < MAX_NODETABLE_SIZE && i >= 0)
	{
		VectorSubtract(validspotpos, nodetable[i].origin, a);
		if (!nodetable[nodetable[i].neighbornum].inuse || !CanGetToVectorTravel(
			validspotpos, /*nodetable[nodetable[i].neighbornum].origin*/nodetable[i].origin, mins, maxs) ||
			VectorLength(a) > maxDistFactor || !CanGetToVectorTravel(validspotpos, gWPArray[endindex]->origin, mins,
				maxs)
			&& CanGetToVectorTravel(nodetable[i].origin, gWPArray[endindex]->origin, mins, maxs))
		{
			nodetable[i].flags |= WPFLAG_CALCULATED;
			if (!CreateNewWP_InTrail(nodetable[i].origin, nodetable[i].flags, insertindex))
			{
				if (!behind_the_scenes)
				{
					trap->Print(S_COLOR_RED "Could not link %i to %i, waypoint limit hit.\n", startindex, endindex);
				}
				return 0;
			}

			VectorCopy(nodetable[i].origin, validspotpos);
		}

		if (i == 0)
		{
			break;
		}

		i = nodetable[i].neighbornum;

		failsafe++;
	}

	if (!behind_the_scenes)
	{
		trap->Print(S_COLOR_YELLOW "Finished connecting %i to %i.\n", startindex, endindex);
	}

	return 1;
}

static int OpposingEnds(const int start, const int end)
{
	if (!gWPArray[start] || !gWPArray[start]->inuse || !gWPArray[end] || !gWPArray[end]->inuse)
	{
		return 0;
	}

	if (gWPArray[start]->flags & WPFLAG_ONEWAY_FWD &&
		gWPArray[end]->flags & WPFLAG_ONEWAY_BACK)
	{
		return 1;
	}

	return 0;
}

static int DoorBlockingSection(const int start, const int end)
{
	//if a door blocks the trail, we'll just have to assume the points on each side are in visibility when it's open
	trace_t tr = { 0 };

	if (!gWPArray[start] || !gWPArray[start]->inuse || !gWPArray[end] || !gWPArray[end]->inuse)
	{
		return 0;
	}

	trap->Trace(&tr, gWPArray[start]->origin, NULL, NULL, gWPArray[end]->origin, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0,
		0);

	if (tr.fraction == 1)
	{
		return 0;
	}

	const gentity_t* testdoor = &g_entities[tr.entityNum];

	if (!testdoor)
	{
		return 0;
	}

	if (!strstr(testdoor->classname, "func_"))
	{
		return 0;
	}

	const int start_trace_index = tr.entityNum;

	trap->Trace(&tr, gWPArray[end]->origin, NULL, NULL, gWPArray[start]->origin, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0,
		0);

	if (tr.fraction == 1)
	{
		return 0;
	}

	if (start_trace_index == tr.entityNum)
	{
		return 1;
	}

	return 0;
}

// Set only while bot_wp_autogrid makes and saves its route.
static qboolean agNoLengthRepair;
static float agSeamLength;

static int RepairPaths(const qboolean behind_the_scenes)
{
	//	int ctRet;
	float max_dist_factor = 400;

	if (!gWPNum)
	{
		return 0;
	}

	if (RMG.integer)
	{
		max_dist_factor = 800; //higher tolerance here.
	}

	int i = 0;

	trap->Cvar_Update(&bot_wp_distconnect);
	trap->Cvar_Update(&bot_wp_visconnect);

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && gWPArray[i + 1] && gWPArray[i + 1]->inuse)
		{
			vec3_t a = { 0 };
			VectorSubtract(gWPArray[i]->origin, gWPArray[i + 1]->origin, a);

			if (!(gWPArray[i + 1]->flags & WPFLAG_NOVIS) &&
				!(gWPArray[i + 1]->flags & WPFLAG_JUMP) &&
				//don't calculate on jump points because they might not always want to be visible (in cases of force jumping)
				!(gWPArray[i]->flags & WPFLAG_CALCULATED) && //don't calculate it again
				!OpposingEnds(i, i + 1) &&
				(bot_wp_distconnect.value && !agNoLengthRepair && VectorLength(a) > max_dist_factor || !org_visible(
					gWPArray[i]->origin, gWPArray[i + 1]->origin, ENTITYNUM_NONE) && bot_wp_visconnect.value) &&
				!DoorBlockingSection(i, i + 1))
			{
				/*ctRet = */
				ConnectTrail(i, i + 1, behind_the_scenes);

				if (gWPNum >= MAX_WPARRAY_SIZE)
				{
					//Bad!
					gWPNum = MAX_WPARRAY_SIZE;
					break;
				}
			}
		}

		i++;
	}

	return 1;
}

static int OrgVisibleCurve(vec3_t org1, vec3_t mins, vec3_t maxs, vec3_t org2, const int ignore)
{
	trace_t tr = { 0 };
	vec3_t evenorg1 = { 0 };

	VectorCopy(org1, evenorg1);
	evenorg1[2] = org2[2];

	trap->Trace(&tr, evenorg1, mins, maxs, org2, ignore, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction == 1 && !tr.startsolid && !tr.allsolid)
	{
		trap->Trace(&tr, evenorg1, mins, maxs, org1, ignore, MASK_SOLID, qfalse, 0, 0);

		if (tr.fraction == 1 && !tr.startsolid && !tr.allsolid)
		{
			return 1;
		}
	}

	return 0;
}

static int CanForceJumpTo(const int baseindex, const int testingindex, const float distance)
{
	float heightdif = 0.0f;
	vec3_t xy_base = { 0 }, xy_test = { 0 }, v = { 0 }, mins = { 0 }, maxs = { 0 };
	wpobject_t* wp_base = gWPArray[baseindex];
	wpobject_t* wp_test = gWPArray[testingindex];

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -15; //-1
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 15; //1

	if (!wp_base || !wp_base->inuse || !wp_test || !wp_test->inuse)
	{
		return 0;
	}

	if (distance > 400)
	{
		return 0;
	}

	VectorCopy(wp_base->origin, xy_base);
	VectorCopy(wp_test->origin, xy_test);

	xy_base[2] = xy_test[2];

	VectorSubtract(xy_base, xy_test, v);

	if (VectorLength(v) > MAX_NEIGHBOR_LINK_DISTANCE)
	{
		return 0;
	}

	if ((int)wp_base->origin[2] < (int)wp_test->origin[2])
	{
		heightdif = wp_test->origin[2] - wp_base->origin[2];
	}
	else
	{
		return 0; //err..
	}

	if (heightdif < 128)
	{
		//don't bother..
		return 0;
	}

	if (heightdif > 512)
	{
		//too high
		return 0;
	}

	if (!OrgVisibleCurve(wp_base->origin, mins, maxs, wp_test->origin, ENTITYNUM_NONE))
	{
		return 0;
	}

	if (heightdif > 400)
	{
		return 3;
	}
	if (heightdif > 256)
	{
		return 2;
	}
	return 1;
}

static void CalculatePaths(void)
{
	int max_neighbor_dist = MAX_NEIGHBOR_LINK_DISTANCE;
	vec3_t mins = { 0 }, maxs = { 0 };

	if (!gWPNum)
	{
		return;
	}

	if (RMG.integer)
	{
		max_neighbor_dist = DEFAULT_GRID_SPACING + DEFAULT_GRID_SPACING * 0.5;
	}

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -15; //-1
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 15; //1

	//now clear out all the neighbor data before we recalculate
	int i = 0;

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse && gWPArray[i]->neighbornum)
		{
			while (gWPArray[i]->neighbornum >= 0)
			{
				gWPArray[i]->neighbors[gWPArray[i]->neighbornum].num = 0;
				gWPArray[i]->neighbors[gWPArray[i]->neighbornum].forceJumpTo = 0;
				gWPArray[i]->neighbornum--;
			}
			gWPArray[i]->neighbornum = 0;
		}

		i++;
	}

	i = 0;

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse)
		{
			int c = 0;

			while (c < gWPNum)
			{
				if (gWPArray[c] && gWPArray[c]->inuse && i != c &&
					NotWithinRange(i, c))
				{
					vec3_t a = { 0 };
					VectorSubtract(gWPArray[i]->origin, gWPArray[c]->origin, a);

					const float nLDist = VectorLength(a);
					const int force_jumpable = CanForceJumpTo(i, c, nLDist);

					if ((nLDist < max_neighbor_dist || force_jumpable) &&
						((int)gWPArray[i]->origin[2] == (int)gWPArray[c]->origin[2] || force_jumpable) &&
						(org_visible_box(gWPArray[i]->origin, mins, maxs, gWPArray[c]->origin, ENTITYNUM_NONE) ||
							force_jumpable))
					{
						gWPArray[i]->neighbors[gWPArray[i]->neighbornum].num = c;
						if (force_jumpable && ((int)gWPArray[i]->origin[2] != (int)gWPArray[c]->origin[2] || nLDist <
							max_neighbor_dist))
						{
							gWPArray[i]->neighbors[gWPArray[i]->neighbornum].forceJumpTo = 999; //forceJumpable; //FJSR
						}
						else
						{
							gWPArray[i]->neighbors[gWPArray[i]->neighbornum].forceJumpTo = 0;
						}
						gWPArray[i]->neighbornum++;
					}

					if (gWPArray[i]->neighbornum >= MAX_NEIGHBOR_SIZE)
					{
						break;
					}
				}
				c++;
			}
		}
		i++;
	}
}

static gentity_t* GetObjectThatTargets(const gentity_t* ent)
{
	gentity_t* next = NULL;

	if (!ent->targetname)
	{
		return NULL;
	}

	next = G_Find(next, FOFS(target), ent->targetname);

	if (next)
	{
		return next;
	}

	return NULL;
}

static void CalculateSiegeGoals(void)
{
	int i = 0;
	vec3_t dif = { 0 };

	while (i < level.num_entities)
	{
		const gentity_t* ent = &g_entities[i];

		const gentity_t* tent = NULL;

		if (ent && ent->classname && strcmp(ent->classname, "info_siege_objective") == 0)
		{
			tent = ent;
			const gentity_t* t2_ent = GetObjectThatTargets(tent);
			int looptracker = 0;

			while (t2_ent && looptracker < 2048)
			{
				//looptracker keeps us from getting stuck in case something is set up weird on this map
				tent = t2_ent;
				t2_ent = GetObjectThatTargets(tent);
				looptracker++;
			}

			if (looptracker >= 2048)
			{
				break;
			}
		}

		if (tent && ent && tent != ent)
		{
			//tent should now be the object attached to the mission objective
			dif[0] = (tent->r.absmax[0] + tent->r.absmin[0]) / 2;
			dif[1] = (tent->r.absmax[1] + tent->r.absmin[1]) / 2;
			dif[2] = (tent->r.absmax[2] + tent->r.absmin[2]) / 2;

			const int wpindex = get_nearest_visible_wp(dif, tent->s.number);

			if (wpindex != -1 && gWPArray[wpindex] && gWPArray[wpindex]->inuse)
			{
				//found the waypoint nearest the center of this objective-related object
				if (ent->side == SIEGETEAM_TEAM1)
				{
					gWPArray[wpindex]->flags |= WPFLAG_SIEGE_IMPERIALOBJ;
				}
				else
				{
					gWPArray[wpindex]->flags |= WPFLAG_SIEGE_REBELOBJ;
				}

				gWPArray[wpindex]->associated_entity = tent->s.number;
			}
		}

		i++;
	}
}

float botGlobalNavWeaponWeights[WP_NUM_WEAPONS] =
{
	0, //WP_NONE,

	0, //WP_STUN_BATON,
	0, //WP_MELEE
	0, //WP_SABER,				 // NOTE: lots of code assumes this is the first weapon (... which is crap) so be careful -Ste.
	0, //WP_BRYAR_PISTOL,
	3, //WP_BLASTER,
	5, //WP_DISRUPTOR,
	4, //WP_BOWCASTER,
	6, //WP_REPEATER,
	7, //WP_DEMP2,
	8, //WP_FLECHETTE,
	9, //WP_ROCKET_LAUNCHER,
	3, //WP_THERMAL,
	3, //WP_TRIP_MINE,
	3, //WP_DET_PACK,
	2, //WP_CONCUSSION,
	3, //WP_DROIDEKA,
	3, //WP_Z6_ROTARY_CANNON,
	3, //WP_NOGHRI_STICK,
	3, //WP_TUSKEN_RIFLE,
	1, //WP_TUSKEN_STAFF,
	0, //WP_BRYAR_OLD,
	0 //WP_EMPLACED_GUN,
};

static int GetNearestVisibleWPToItem(vec3_t org, const int ignore)
{
	vec3_t mins = { 0 }, maxs = { 0 };

	int i = 0;
	float bestdist = 64; //has to be less than 64 units to the item or it isn't safe enough
	int bestindex = -1;

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = 0;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 0;

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse &&
			gWPArray[i]->origin[2] - 15 < org[2] &&
			gWPArray[i]->origin[2] + 15 > org[2])
		{
			vec3_t a = { 0 };
			VectorSubtract(org, gWPArray[i]->origin, a);
			const float fl_len = VectorLength(a);

			if (fl_len < bestdist && trap->InPVS(org, gWPArray[i]->origin) && org_visible_box(
				org, mins, maxs, gWPArray[i]->origin, ignore))
			{
				bestdist = fl_len;
				bestindex = i;
			}
		}

		i++;
	}

	return bestindex;
}

static void CalculateWeightGoals(void)
{
	//set waypoint weights depending on weapon and item placement
	int i = 0;

	trap->Cvar_Update(&bot_wp_clearweight);

	if (bot_wp_clearweight.integer)
	{
		//if set then flush out all weight/goal values before calculating them again
		while (i < gWPNum)
		{
			if (gWPArray[i] && gWPArray[i]->inuse)
			{
				gWPArray[i]->weight = 0;

				if (gWPArray[i]->flags & WPFLAG_GOALPOINT)
				{
					gWPArray[i]->flags -= WPFLAG_GOALPOINT;
				}
			}

			i++;
		}
	}

	i = 0;

	while (i < level.num_entities)
	{
		gentity_t* ent = &g_entities[i];

		float weight = 0;

		if (ent && ent->classname)
		{
			if (strcmp(ent->classname, "item_seeker") == 0)
			{
				weight = 2;
			}
			else if (strcmp(ent->classname, "item_shield") == 0)
			{
				weight = 2;
			}
			else if (strcmp(ent->classname, "item_medpac") == 0)
			{
				weight = 2;
			}
			else if (strcmp(ent->classname, "item_sentry_gun") == 0)
			{
				weight = 2;
			}
			else if (strcmp(ent->classname, "item_force_enlighten_dark") == 0)
			{
				weight = 5;
			}
			else if (strcmp(ent->classname, "item_force_enlighten_light") == 0)
			{
				weight = 5;
			}
			else if (strcmp(ent->classname, "item_force_boon") == 0)
			{
				weight = 5;
			}
			else if (strcmp(ent->classname, "item_ysalimari") == 0)
			{
				weight = 2;
			}
			else if (strstr(ent->classname, "weapon_") && ent->item)
			{
				weight = botGlobalNavWeaponWeights[ent->item->giTag];
			}
			else if (ent->item && ent->item->giType == IT_AMMO)
			{
				weight = 3;
			}
			else if (ent->item && (ent->item->giType == IT_HEALTH || ent->item->giType == IT_ARMOR))
			{
				// 2026-11-22: health and shield pickups are goals too (bots never went for them). Low base weight;
				// ai_main.c only wants them with bot_selfPreserve when hurt (bot_has_associated / bot_goal_hurt_bonus)
				weight = 1;
			}
		}

		if (ent && weight)
		{
			const int wpindex = GetNearestVisibleWPToItem(ent->s.pos.trBase, ent->s.number);

			if (wpindex != -1 && gWPArray[wpindex] && gWPArray[wpindex]->inuse
				&& !(weight == 1 && gWPArray[wpindex]->flags & WPFLAG_GOALPOINT)) // a health pickup never takes another item's goal
			{
				//found the waypoint nearest the center of this object
				gWPArray[wpindex]->weight = weight;
				gWPArray[wpindex]->flags |= WPFLAG_GOALPOINT;
				gWPArray[wpindex]->associated_entity = ent->s.number;
			}
		}

		i++;
	}
}

static void CalculateJumpRoutes(void)
{
	int i = 0;

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse)
		{
			if (gWPArray[i]->flags & WPFLAG_JUMP)
			{
				float nheightdif = 0;
				float pheightdif = 0;

				gWPArray[i]->forceJumpTo = 0;

				// FIX: ensure i > 0 before checking i-1
				if (i > 0 &&
					gWPArray[i - 1] &&
					gWPArray[i - 1]->inuse &&
					gWPArray[i - 1]->origin[2] + 16 < gWPArray[i]->origin[2])
				{
					nheightdif = gWPArray[i]->origin[2] - gWPArray[i - 1]->origin[2];
				}

				// FIX: ensure i+1 < gWPNum before checking i+1
				if (i + 1 < gWPNum &&
					gWPArray[i + 1] &&
					gWPArray[i + 1]->inuse &&
					gWPArray[i + 1]->origin[2] + 16 < gWPArray[i]->origin[2])
				{
					pheightdif = gWPArray[i]->origin[2] - gWPArray[i + 1]->origin[2];
				}

				if (nheightdif > pheightdif)
				{
					pheightdif = nheightdif;
				}

				if (pheightdif)
				{
					if (pheightdif > 500)
					{
						gWPArray[i]->forceJumpTo = 999; // FORCE_LEVEL_3
					}
					else if (pheightdif > 256)
					{
						gWPArray[i]->forceJumpTo = 999; // FORCE_LEVEL_2
					}
					else if (pheightdif > 128)
					{
						gWPArray[i]->forceJumpTo = 999; // FORCE_LEVEL_1
					}
				}
			}
		}

		i++;
	}
}

// ------------------------------------------------------------
// LoadPathData
// Loads waypoint data from a .wnt file.
// Modernized to avoid massive stack allocation.
// ------------------------------------------------------------
static int LoadPathData(const char* filename)
{
	fileHandle_t f = 0;
	char routePath[MAX_QPATH] = { 0 };
	wpobject_t thiswp = { 0 };

	int i = 0;
	int i_cv = 0;
	int fileWPs = 0;		// waypoints in the file
	int loadedWPs = 0;		// of them loaded (the rest is past MAX_WPARRAY_SIZE)

	// Build path
	Com_sprintf(routePath, sizeof(routePath), "botroutes/%s.wnt", filename);

	// Open file
	const int len = trap->FS_Open(routePath, &f, FS_READ);

	if (f == 0)
	{
		trap->Print(S_COLOR_YELLOW "Bot route data not found for %s\n", filename);
		return 2;
	}

	if (len <= 0 || len >= WPARRAY_BUFFER_SIZE)
	{
		trap->Print(S_COLOR_RED "Route file exceeds maximum length or is empty (%s: %i bytes, at most %i)\n", routePath, len,
			WPARRAY_BUFFER_SIZE - 1);
		trap->FS_Close(f);
		return 0;
	}

	// ------------------------------------------------------------
	// Allocate large buffer on the heap instead of stack
	// ------------------------------------------------------------
	char* fileString = (char*)B_Alloc(len + 1);
	if (fileString == NULL)
	{
		trap->Print(S_COLOR_RED "ERROR: Could not allocate memory for route buffer\n");
		trap->FS_Close(f);
		return 0;
	}

	char* current_var = (char*)B_TempAlloc(2048);

	// Read file
	trap->FS_Read(fileString, len, f);
	fileString[len] = '\0';

	// ------------------------------------------------------------
	// Parse level flags
	// ------------------------------------------------------------
	if (len > 0 && fileString[i] == 'l')
	{
		char read_l_flags[64] = { 0 };
		i_cv = 0;

		while (i < len && fileString[i] != ' ')
		{
			i++;
		}
		i++;

		while (i < len && fileString[i] != '\n' && i_cv < 63)
		{
			read_l_flags[i_cv++] = fileString[i++];
		}
		read_l_flags[i_cv] = '\0';

		gLevelFlags = atoi(read_l_flags);
		i++;
	}
	else
	{
		gLevelFlags = 0;
	}

	// ------------------------------------------------------------
	// Parse all waypoints
	// ------------------------------------------------------------
	while (i < len)
	{
		i_cv = 0;

		memset(&thiswp, 0, sizeof(thiswp));
		thiswp.associated_entity = ENTITYNUM_NONE;

		// --- index ---
		while (i < len && fileString[i] != ' ' && i_cv < 2047)
		{
			current_var[i_cv++] = fileString[i++];
		}
		current_var[i_cv] = '\0';
		thiswp.index = atoi(current_var);

		i++; i_cv = 0;

		// --- flags ---
		while (i < len && fileString[i] != ' ' && i_cv < 2047)
		{
			current_var[i_cv++] = fileString[i++];
		}
		current_var[i_cv] = '\0';
		thiswp.flags = atoi(current_var);

		i++; i_cv = 0;

		// --- weight ---
		while (i < len && fileString[i] != ' ' && i_cv < 2047)
		{
			current_var[i_cv++] = fileString[i++];
		}
		current_var[i_cv] = '\0';
		thiswp.weight = atof(current_var);

		i++; i++; i_cv = 0;

		// --- origin[0] ---
		while (i < len && fileString[i] != ' ' && i_cv < 2047)
		{
			current_var[i_cv++] = fileString[i++];
		}
		current_var[i_cv] = '\0';
		thiswp.origin[0] = atof(current_var);

		i++; i_cv = 0;

		// --- origin[1] ---
		while (i < len && fileString[i] != ' ' && i_cv < 2047)
		{
			current_var[i_cv++] = fileString[i++];
		}
		current_var[i_cv] = '\0';
		thiswp.origin[1] = atof(current_var);

		i++; i_cv = 0;

		// --- origin[2] ---
		while (i < len && fileString[i] != ')' && i_cv < 2047)
		{
			current_var[i_cv++] = fileString[i++];
		}
		current_var[i_cv] = '\0';
		thiswp.origin[2] = atof(current_var);

		i += 4; // skip ") { "

		// --- neighbors ---
		while (i < len && fileString[i] != '}')
		{
			i_cv = 0;

			while (i < len && fileString[i] != ' ' && fileString[i] != '-' && i_cv < 2047)
			{
				current_var[i_cv++] = fileString[i++];
			}
			current_var[i_cv] = '\0';

			thiswp.neighbors[thiswp.neighbornum].num = atoi(current_var);

			if (fileString[i] == '-')
			{
				i++; i_cv = 0;

				while (i < len && fileString[i] != ' ' && i_cv < 2047)
				{
					current_var[i_cv++] = fileString[i++];
				}
				current_var[i_cv] = '\0';

				thiswp.neighbors[thiswp.neighbornum].forceJumpTo = 999;
			}
			else
			{
				thiswp.neighbors[thiswp.neighbornum].forceJumpTo = 0;
			}

			thiswp.neighbornum++;
			i++;
		}

		i++; i++; i_cv = 0;

		// --- disttonext ---
		while (i < len && fileString[i] != '\n' && i_cv < 2047)
		{
			current_var[i_cv++] = fileString[i++];
		}
		current_var[i_cv] = '\0';

		thiswp.disttonext = atof(current_var);

		// once one could not be made (limit or memory), the rest of the file is only counted
		if (loadedWPs == fileWPs && CreateNewWP_FromObject(&thiswp))
		{
			loadedWPs++;
		}
		fileWPs++;

		i++;
	}

	// Cleanup
	B_TempFree(2048);
	B_Free(fileString);

	trap->FS_Close(f);

	if (loadedWPs < fileWPs)
	{
		// once per file, not once per waypoint left out. The links to those go too: a bot took such a link as his next
		// waypoint and read past the end of gWPArray (ai_main.c, the shorter-route check)
		trap->Print(S_COLOR_RED "ERROR: Waypoint limit reached: %s has %i waypoints, only the first %i are loaded (limit %i)\n",
			routePath, fileWPs, loadedWPs, MAX_WPARRAY_SIZE);
		for (int w = 0; w < gWPNum; w++)
		{
			int kept = 0;
			for (int n = 0; n < gWPArray[w]->neighbornum; n++)
			{
				if (gWPArray[w]->neighbors[n].num < gWPNum)
				{
					gWPArray[w]->neighbors[kept++] = gWPArray[w]->neighbors[n];
				}
			}
			gWPArray[w]->neighbornum = kept;
		}
	}

	CalculateSiegeGoals();
	CalculateWeightGoals();
	CalculateJumpRoutes();

	return 1;
}

static void FlagObjects(void)
{
	int i = 0, bestindex = 0, found = 0;
	float bestdist = 999999, tlen = 0.0f;
	vec3_t a = { 0 }, mins = { 0 }, maxs = { 0 };
	trace_t tr = { 0 };

	gentity_t* flag_red = NULL;
	gentity_t* flag_blue = NULL;

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -5;
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 5;

	while (i < level.num_entities)
	{
		gentity_t* ent = &g_entities[i];

		if (ent && ent->inuse && ent->classname)
		{
			if (!flag_red && strcmp(ent->classname, "team_CTF_redflag") == 0)
			{
				flag_red = ent;
			}
			else if (!flag_blue && strcmp(ent->classname, "team_CTF_blueflag") == 0)
			{
				flag_blue = ent;
			}

			if (flag_red && flag_blue)
			{
				break;
			}
		}

		i++;
	}

	i = 0;

	if (!flag_red || !flag_blue)
	{
		return;
	}

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse)
		{
			VectorSubtract(flag_red->s.pos.trBase, gWPArray[i]->origin, a);
			tlen = VectorLength(a);

			if (tlen < bestdist)
			{
				trap->Trace(&tr, flag_red->s.pos.trBase, mins, maxs, gWPArray[i]->origin, flag_red->s.number,
					MASK_SOLID, qfalse, 0, 0);

				if (tr.fraction == 1 || tr.entityNum == flag_red->s.number)
				{
					bestdist = tlen;
					bestindex = i;
					found = 1;
				}
			}
		}

		i++;
	}

	if (found)
	{
		gWPArray[bestindex]->flags |= WPFLAG_RED_FLAG;
		flagRed = gWPArray[bestindex];
		oFlagRed = flagRed;
		eFlagRed = flag_red;
	}

	bestdist = 999999;
	bestindex = 0;
	found = 0;
	i = 0;

	while (i < gWPNum)
	{
		if (gWPArray[i] && gWPArray[i]->inuse)
		{
			VectorSubtract(flag_blue->s.pos.trBase, gWPArray[i]->origin, a);
			tlen = VectorLength(a);

			if (tlen < bestdist)
			{
				trap->Trace(&tr, flag_blue->s.pos.trBase, mins, maxs, gWPArray[i]->origin, flag_blue->s.number,
					MASK_SOLID, qfalse, 0, 0);

				if (tr.fraction == 1 || tr.entityNum == flag_blue->s.number)
				{
					bestdist = tlen;
					bestindex = i;
					found = 1;
				}
			}
		}

		i++;
	}

	if (found)
	{
		gWPArray[bestindex]->flags |= WPFLAG_BLUE_FLAG;
		flagBlue = gWPArray[bestindex];
		oFlagBlue = flagBlue;
		eFlagBlue = flag_blue;
	}
}
// ------------------------------------------------------------
// SavePathData
// Saves all waypoint data to a .wnt file.
// Modernized to avoid massive stack allocation.
// ------------------------------------------------------------
static void AG_AddGridLinks(void);

static int SavePathData(const char* filename)
{
	fileHandle_t f = 0;
	vec3_t a = { 0 };
	float fl_len = 0.0f;

	int i = 0;

	if (gWPNum == 0)
	{
		return 0;
	}

	const char* routePath = va("botroutes/%s.wnt", filename);

	trap->FS_Open(routePath, &f, FS_WRITE);

	if (f == 0)
	{
		trap->Print(S_COLOR_RED "ERROR: Could not open file to write path data\n");
		return 0;
	}

	if (RepairPaths(qfalse) == 0)
	{
		trap->FS_Close(f);
		return 0;
	}

	CalculatePaths();
	AG_AddGridLinks();
	FlagObjects();

	// ------------------------------------------------------------
	// Allocate large buffer on heap instead of stack
	// (temporary, as JKA had it: B_Free gives nothing back to the BG pool, so every save kept the whole buffer until
	// the next map - 2026-12-12, with the buffer now 1 MB)
	// ------------------------------------------------------------
	char* fileString = (char*)B_TempAlloc(WPARRAY_BUFFER_SIZE);
	if (fileString == NULL)
	{
		trap->Print(S_COLOR_RED "ERROR: Could not allocate memory for route buffer\n");
		trap->FS_Close(f);
		return 0;
	}

	char* storeString = (char*)B_TempAlloc(4096);

	// ------------------------------------------------------------
	// Ensure first waypoint exists
	// ------------------------------------------------------------
	if (gWPArray[0] == NULL || gWPArray[0]->inuse == 0)
	{
		trap->FS_Close(f);
		B_TempFree(4096);
		B_TempFree(WPARRAY_BUFFER_SIZE);
		return 0;
	}

	// ------------------------------------------------------------
	// Write first waypoint
	// ------------------------------------------------------------
	Com_sprintf(
		fileString,
		WPARRAY_BUFFER_SIZE,
		"%i %i %f (%f %f %f) { ",
		gWPArray[0]->index,
		gWPArray[0]->flags,
		gWPArray[0]->weight,
		gWPArray[0]->origin[0],
		gWPArray[0]->origin[1],
		gWPArray[0]->origin[2]
	);

	int n = 0;

	while (n < gWPArray[0]->neighbornum)
	{
		if (gWPArray[0]->neighbors[n].forceJumpTo != 0)
		{
			Com_sprintf(
				storeString,
				4096,
				"%s%i-%i ",
				storeString,
				gWPArray[0]->neighbors[n].num,
				gWPArray[0]->neighbors[n].forceJumpTo
			);
		}
		else
		{
			Com_sprintf(
				storeString,
				4096,
				"%s%i ",
				storeString,
				gWPArray[0]->neighbors[n].num
			);
		}
		n++;
	}

	// Calculate disttonext
	if (gWPArray[1] && gWPArray[1]->inuse && gWPArray[1]->index != 0)
	{
		VectorSubtract(gWPArray[0]->origin, gWPArray[1]->origin, a);
		fl_len = VectorLength(a);
	}
	else
	{
		fl_len = 0;
	}
	if (agSeamLength > 0.0f && fl_len > agSeamLength && fl_len < 1000.0f)
	{
		fl_len = 9999.0f;
	}

	gWPArray[0]->disttonext = fl_len;

	Com_sprintf(
		fileString,
		WPARRAY_BUFFER_SIZE,
		"%s} %f\n",
		fileString,
		fl_len
	);

	// ------------------------------------------------------------
	// Write remaining waypoints
	// ------------------------------------------------------------
	i = 1;

	while (i < gWPNum)
	{
		if (gWPArray[i] == NULL || gWPArray[i]->inuse == 0)
		{
			i++;
			continue;
		}

		Com_sprintf(
			storeString,
			4096,
			"%i %i %f (%f %f %f) { ",
			gWPArray[i]->index,
			gWPArray[i]->flags,
			gWPArray[i]->weight,
			gWPArray[i]->origin[0],
			gWPArray[i]->origin[1],
			gWPArray[i]->origin[2]
		);

		n = 0;

		while (n < gWPArray[i]->neighbornum)
		{
			if (gWPArray[i]->neighbors[n].forceJumpTo != 0)
			{
				Com_sprintf(
					storeString,
					4096,
					"%s%i-%i ",
					storeString,
					gWPArray[i]->neighbors[n].num,
					gWPArray[i]->neighbors[n].forceJumpTo
				);
			}
			else
			{
				Com_sprintf(
					storeString,
					4096,
					"%s%i ",
					storeString,
					gWPArray[i]->neighbors[n].num
				);
			}
			n++;
		}

		if (gWPArray[i + 1] && gWPArray[i + 1]->inuse && gWPArray[i + 1]->index != 0)
		{
			VectorSubtract(gWPArray[i]->origin, gWPArray[i + 1]->origin, a);
			fl_len = VectorLength(a);
		}
		else
		{
			fl_len = 0;
		}
		if (agSeamLength > 0.0f && fl_len > agSeamLength && fl_len < 1000.0f)
		{
			fl_len = 9999.0f;
		}

		gWPArray[i]->disttonext = fl_len;

		Com_sprintf(storeString, 4096, "%s} %f\n", storeString, fl_len);

		Q_strcat(fileString, WPARRAY_BUFFER_SIZE, storeString);

		i++;
	}

	// Write file
	trap->FS_Write(fileString, strlen(fileString), f);

	// Cleanup
	B_TempFree(4096);
	B_TempFree(WPARRAY_BUFFER_SIZE);

	trap->FS_Close(f);

	trap->Print("Path data has been saved and updated. You may need to restart the level.\n");

	return 1;
}

#define MAX_SPAWNPOINT_ARRAY 64
int gSpawnPointNum = 0;
gentity_t* gSpawnPoints[MAX_SPAWNPOINT_ARRAY];

static int G_NearestNodeToPoint(vec3_t point)
{
	//gets the node on the entire grid which is nearest to the specified coordinates.
	int best_index = -1;
	int i = 0;
	float best_dist = 0;

	while (i < nodenum)
	{
		vec3_t v_sub = { 0 };
		VectorSubtract(nodetable[i].origin, point, v_sub);
		const float testDist = VectorLength(v_sub);

		if (best_index == -1)
		{
			best_index = i;
			best_dist = testDist;

			i++;
			continue;
		}

		if (testDist < best_dist)
		{
			best_index = i;
			best_dist = testDist;
		}
		i++;
	}

	return best_index;
}

static void G_NodeClearForNext(void)
{
	//reset nodes for the next trail connection.
	int i = 0;

	while (i < nodenum)
	{
		nodetable[i].flags = 0;
		nodetable[i].weight = 99999;

		i++;
	}
}

static void G_NodeClearFlags(void)
{
	//only clear out flags so nodes can be reused.
	int i = 0;

	while (i < nodenum)
	{
		nodetable[i].flags = 0;

		i++;
	}
}

static int G_NodeMatchingXY(const float x, const float y)
{
	//just get the first unflagged node with the matching x,y coordinates.
	int i = 0;

	while (i < nodenum)
	{
		if (nodetable[i].origin[0] == x &&
			nodetable[i].origin[1] == y &&
			!nodetable[i].flags)
		{
			return i;
		}

		i++;
	}

	return -1;
}

static int G_NodeMatchingXY_BA(const int x, const int y, const int final)
{
	//return the node with the lowest weight that matches the specified x,y coordinates.
	int i = 0;
	int bestindex = -1;
	float best_weight = 9999;

	while (i < nodenum)
	{
		if ((int)nodetable[i].origin[0] == x &&
			(int)nodetable[i].origin[1] == y &&
			!nodetable[i].flags &&
			(nodetable[i].weight < best_weight || i == final))
		{
			if (i == final)
			{
				return i;
			}
			bestindex = i;
			best_weight = nodetable[i].weight;
		}

		i++;
	}

	return bestindex;
}

static int G_RecursiveConnection(const int start, const int end, const int weight, const qboolean trace_check,
	const float base_height)
{
	int index_directions[4] = { 0 }; //0 == down, 1 == up, 2 == left, 3 == right
	int recursive_index = -1;
	int pass_weight = weight;
	vec2_t given_xy = { 0 };
	trace_t tr = { 0 };

	pass_weight++;
	nodetable[start].weight = pass_weight;

	given_xy[0] = nodetable[start].origin[0];
	given_xy[1] = nodetable[start].origin[1];
	given_xy[0] -= DEFAULT_GRID_SPACING;
	index_directions[0] = G_NodeMatchingXY(given_xy[0], given_xy[1]);

	given_xy[0] = nodetable[start].origin[0];
	given_xy[1] = nodetable[start].origin[1];
	given_xy[0] += DEFAULT_GRID_SPACING;
	index_directions[1] = G_NodeMatchingXY(given_xy[0], given_xy[1]);

	given_xy[0] = nodetable[start].origin[0];
	given_xy[1] = nodetable[start].origin[1];
	given_xy[1] -= DEFAULT_GRID_SPACING;
	index_directions[2] = G_NodeMatchingXY(given_xy[0], given_xy[1]);

	given_xy[0] = nodetable[start].origin[0];
	given_xy[1] = nodetable[start].origin[1];
	given_xy[1] += DEFAULT_GRID_SPACING;
	index_directions[3] = G_NodeMatchingXY(given_xy[0], given_xy[1]);

	int i = 0;
	while (i < 4)
	{
		if (index_directions[i] == end)
		{
			//we've connected all the way to the destination.
			return index_directions[i];
		}

		if (index_directions[i] != -1 && nodetable[index_directions[i]].flags)
		{
			//this point is already used, so it's not valid.
			index_directions[i] = -1;
		}
		else if (index_directions[i] != -1)
		{
			//otherwise mark it as used.
			nodetable[index_directions[i]].flags = 1;
		}

		if (index_directions[i] != -1 && trace_check)
		{
			//if we care about trace visibility between nodes, perform the check and mark as not valid if the trace isn't clear.
			trap->Trace(&tr, nodetable[start].origin, NULL, NULL, nodetable[index_directions[i]].origin, ENTITYNUM_NONE,
				CONTENTS_SOLID, qfalse, 0, 0);

			if (tr.fraction != 1)
			{
				index_directions[i] = -1;
			}
		}

		if (index_directions[i] != -1)
		{
			//it's still valid, so keep connecting via this point.
			recursive_index = G_RecursiveConnection(index_directions[i], end, pass_weight, trace_check, base_height);
		}

		if (recursive_index != -1)
		{
			//the result of the recursive check was valid, so return it.
			return recursive_index;
		}

		i++;
	}

	return recursive_index;
}

#ifdef DEBUG_NODE_FILE
static void G_DebugNodeFile()
{
	fileHandle_t f;
	int i = 0;
	float placeX;
	char fileString[131072];
	gentity_t* terrain = G_Find(NULL, FOFS(classname), "terrain");

	fileString[0] = 0;

	placeX = terrain->r.absmin[0];

	while (i < nodenum)
	{
		Q_strcat(fileString, sizeof(fileString), va("%i-%f ", i, nodetable[i].weight));
		placeX += DEFAULT_GRID_SPACING;

		if (placeX >= terrain->r.absmax[0])
		{
			Q_strcat(fileString, sizeof(fileString), "\n");
			placeX = terrain->r.absmin[0];
		}
		i++;
	}

	trap->FS_Open("ROUTEDEBUG.txt", &f, FS_WRITE);
	trap->FS_Write(fileString, strlen(fileString), f);
	trap->FS_Close(f);
}
#endif

//#define ASCII_ART_DEBUG
//#define ASCII_ART_NODE_DEBUG

#ifdef ASCII_ART_DEBUG

#define ALLOWABLE_DEBUG_FILE_SIZE 1048576

static void CreateAsciiTableRepresentation()
{ //Draw a text grid of the entire waypoint array (useful for debugging final waypoint placement)
	fileHandle_t f;
	int i = 0;
	int sP = 0;
	int placeX;
	int placeY;
	int oldX;
	int oldY;
	char fileString[ALLOWABLE_DEBUG_FILE_SIZE];
	char bChr = '+';
	gentity_t* terrain = G_Find(NULL, FOFS(classname), "terrain");

	placeX = terrain->r.absmin[0];
	placeY = terrain->r.absmin[1];

	oldX = placeX - 1;
	oldY = placeY - 1;

	while (placeY < terrain->r.absmax[1])
	{
		while (placeX < terrain->r.absmax[0])
		{
			qboolean gotit = qfalse;

			i = 0;
			while (i < gWPNum)
			{
				if (((int)gWPArray[i]->origin[0] <= placeX && (int)gWPArray[i]->origin[0] > oldX) &&
					((int)gWPArray[i]->origin[1] <= placeY && (int)gWPArray[i]->origin[1] > oldY))
				{
					gotit = qtrue;
					break;
				}
				i++;
			}

			if (gotit)
			{
				if (gWPArray[i]->flags & WPFLAG_ONEWAY_FWD)
				{
					bChr = 'F';
				}
				else if (gWPArray[i]->flags & WPFLAG_ONEWAY_BACK)
				{
					bChr = 'B';
				}
				else
				{
					bChr = '+';
				}

				if (gWPArray[i]->index < 10)
				{
					fileString[sP] = bChr;
					fileString[sP + 1] = '0';
					fileString[sP + 2] = '0';
					fileString[sP + 3] = va("%i", gWPArray[i]->index)[0];
				}
				else if (gWPArray[i]->index < 100)
				{
					char* vastore = va("%i", gWPArray[i]->index);

					fileString[sP] = bChr;
					fileString[sP + 1] = '0';
					fileString[sP + 2] = vastore[0];
					fileString[sP + 3] = vastore[1];
				}
				else if (gWPArray[i]->index < 1000)
				{
					char* vastore = va("%i", gWPArray[i]->index);

					fileString[sP] = bChr;
					fileString[sP + 1] = vastore[0];
					fileString[sP + 2] = vastore[1];
					fileString[sP + 3] = vastore[2];
				}
				else
				{
					fileString[sP] = 'X';
					fileString[sP + 1] = 'X';
					fileString[sP + 2] = 'X';
					fileString[sP + 3] = 'X';
				}
			}
			else
			{
				fileString[sP] = '-';
				fileString[sP + 1] = '-';
				fileString[sP + 2] = '-';
				fileString[sP + 3] = '-';
			}

			sP += 4;

			if (sP >= ALLOWABLE_DEBUG_FILE_SIZE - 16)
			{
				break;
			}
			oldX = placeX;
			placeX += DEFAULT_GRID_SPACING;
		}

		placeX = terrain->r.absmin[0];
		oldX = placeX - 1;
		fileString[sP] = '\n';
		sP++;

		if (sP >= ALLOWABLE_DEBUG_FILE_SIZE - 16)
		{
			break;
		}

		oldY = placeY;
		placeY += DEFAULT_GRID_SPACING;
	}

	fileString[sP] = 0;

	trap->FS_Open("ROUTEDRAWN.txt", &f, FS_WRITE);
	trap->FS_Write(fileString, strlen(fileString), f);
	trap->FS_Close(f);
}

static void CreateAsciiNodeTableRepresentation(int start, int end)
{ //draw a text grid of a single node path, from point A to Z.
	fileHandle_t f;
	int i = 0;
	int sP = 0;
	int placeX;
	int placeY;
	int oldX;
	int oldY;
	char fileString[ALLOWABLE_DEBUG_FILE_SIZE];
	gentity_t* terrain = G_Find(NULL, FOFS(classname), "terrain");

	placeX = terrain->r.absmin[0];
	placeY = terrain->r.absmin[1];

	oldX = placeX - 1;
	oldY = placeY - 1;

	while (placeY < terrain->r.absmax[1])
	{
		while (placeX < terrain->r.absmax[0])
		{
			qboolean gotit = qfalse;

			i = 0;
			while (i < nodenum)
			{
				if (((int)nodetable[i].origin[0] <= placeX && (int)nodetable[i].origin[0] > oldX) &&
					((int)nodetable[i].origin[1] <= placeY && (int)nodetable[i].origin[1] > oldY))
				{
					gotit = qtrue;
					break;
				}
				i++;
			}

			if (gotit)
			{
				if (i == start)
				{ //beginning of the node trail
					fileString[sP] = 'A';
					fileString[sP + 1] = 'A';
					fileString[sP + 2] = 'A';
					fileString[sP + 3] = 'A';
				}
				else if (i == end)
				{ //destination of the node trail
					fileString[sP] = 'Z';
					fileString[sP + 1] = 'Z';
					fileString[sP + 2] = 'Z';
					fileString[sP + 3] = 'Z';
				}
				else if (nodetable[i].weight < 10)
				{
					fileString[sP] = '+';
					fileString[sP + 1] = '0';
					fileString[sP + 2] = '0';
					fileString[sP + 3] = va("%f", nodetable[i].weight)[0];
				}
				else if (nodetable[i].weight < 100)
				{
					char* vastore = va("%f", nodetable[i].weight);

					fileString[sP] = '+';
					fileString[sP + 1] = '0';
					fileString[sP + 2] = vastore[0];
					fileString[sP + 3] = vastore[1];
				}
				else if (nodetable[i].weight < 1000)
				{
					char* vastore = va("%f", nodetable[i].weight);

					fileString[sP] = '+';
					fileString[sP + 1] = vastore[0];
					fileString[sP + 2] = vastore[1];
					fileString[sP + 3] = vastore[2];
				}
				else
				{
					fileString[sP] = 'X';
					fileString[sP + 1] = 'X';
					fileString[sP + 2] = 'X';
					fileString[sP + 3] = 'X';
				}
			}
			else
			{
				fileString[sP] = '-';
				fileString[sP + 1] = '-';
				fileString[sP + 2] = '-';
				fileString[sP + 3] = '-';
			}

			sP += 4;

			if (sP >= ALLOWABLE_DEBUG_FILE_SIZE - 16)
			{
				break;
			}
			oldX = placeX;
			placeX += DEFAULT_GRID_SPACING;
		}

		placeX = terrain->r.absmin[0];
		oldX = placeX - 1;
		fileString[sP] = '\n';
		sP++;

		if (sP >= ALLOWABLE_DEBUG_FILE_SIZE - 16)
		{
			break;
		}

		oldY = placeY;
		placeY += DEFAULT_GRID_SPACING;
	}

	fileString[sP] = 0;

	trap->FS_Open("ROUTEDRAWN.txt", &f, FS_WRITE);
	trap->FS_Write(fileString, strlen(fileString), f);
	trap->FS_Close(f);
}
#endif

static qboolean G_BackwardAttachment(const int start, const int final_destination, const int insert_after)
{
	//After creating a node path between 2 points, this function links the 2 points with actual waypoint data.
	int index_directions[4] = { 0 }; //0 == down, 1 == up, 2 == left, 3 == right
	int i = 0;
	int lowest_weight = 9999;
	int desired_index = -1;
	vec2_t given_xy = { 0 };

	given_xy[0] = nodetable[start].origin[0];
	given_xy[1] = nodetable[start].origin[1];
	given_xy[0] -= DEFAULT_GRID_SPACING;
	index_directions[0] = G_NodeMatchingXY_BA(given_xy[0], given_xy[1], final_destination);

	given_xy[0] = nodetable[start].origin[0];
	given_xy[1] = nodetable[start].origin[1];
	given_xy[0] += DEFAULT_GRID_SPACING;
	index_directions[1] = G_NodeMatchingXY_BA(given_xy[0], given_xy[1], final_destination);

	given_xy[0] = nodetable[start].origin[0];
	given_xy[1] = nodetable[start].origin[1];
	given_xy[1] -= DEFAULT_GRID_SPACING;
	index_directions[2] = G_NodeMatchingXY_BA(given_xy[0], given_xy[1], final_destination);

	given_xy[0] = nodetable[start].origin[0];
	given_xy[1] = nodetable[start].origin[1];
	given_xy[1] += DEFAULT_GRID_SPACING;
	index_directions[3] = G_NodeMatchingXY_BA(given_xy[0], given_xy[1], final_destination);

	while (i < 4)
	{
		if (index_directions[i] != -1)
		{
			if (index_directions[i] == final_destination)
			{
				//hooray, we've found the original point and linked all the way back to it.
				CreateNewWP_InsertUnder(nodetable[start].origin, 0, insert_after);
				CreateNewWP_InsertUnder(nodetable[index_directions[i]].origin, 0, insert_after);
				return qtrue;
			}

			if (nodetable[index_directions[i]].weight < lowest_weight && nodetable[index_directions[i]].weight && !
				nodetable[index_directions[i]].flags
				/*&& (nodetable[indexDirections[i]].origin[2]-64 < nodetable[start].origin[2])*/)
			{
				desired_index = index_directions[i];
				lowest_weight = nodetable[index_directions[i]].weight;
			}
		}
		i++;
	}

	if (desired_index != -1)
	{
		//Create a waypoint here, and then recursively call this function for the next neighbor with the lowest weight.
		if (gWPNum < 3900)
		{
			CreateNewWP_InsertUnder(nodetable[start].origin, 0, insert_after);
		}
		else
		{
			return qfalse;
		}

		nodetable[start].flags = 1;
		return G_BackwardAttachment(desired_index, final_destination, insert_after);
	}

	return qfalse;
}

#ifdef _DEBUG
#define PATH_TIME_DEBUG
#endif

static void G_RMGPathing(void)
{
	//Generate waypoint information on-the-fly for the random mission.
	float place_x = 0.0f, place_y = 0.0f, place_z = 0.0f;
	int i = 0;
	int nearest_index = 0;
	int nearest_index_for_next = 0;
#ifdef PATH_TIME_DEBUG
	int startTime;
	int endTime;
#endif
	vec3_t down_vec = { 0 }, tr_mins = { 0 }, tr_maxs = { 0 };
	trace_t tr = { 0 };
	const gentity_t* terrain = G_Find(NULL, FOFS(classname), "terrain");

	if (!terrain || !terrain->inuse || terrain->s.eType != ET_TERRAIN)
	{
		trap->Print("Error: RMG with no terrain!\n");
		return;
	}

#ifdef PATH_TIME_DEBUG
	startTime = trap->Milliseconds();
#endif

	nodenum = 0;
	memset(&nodetable, 0, sizeof nodetable);

	VectorSet(tr_mins, -15, -15, DEFAULT_MINS_2);
	VectorSet(tr_maxs, 15, 15, DEFAULT_MAXS_2);

	place_x = terrain->r.absmin[0];
	place_y = terrain->r.absmin[1];
	place_z = terrain->r.absmax[2] - 400;

	//skim through the entirety of the terrain limits and drop nodes, removing
	//nodes that start in solid or fall too high on the terrain.
	while (place_y < terrain->r.absmax[1])
	{
		const int grid_spacing = DEFAULT_GRID_SPACING;
		if (nodenum >= MAX_NODETABLE_SIZE)
		{
			break;
		}

		while (place_x < terrain->r.absmax[0])
		{
			if (nodenum >= MAX_NODETABLE_SIZE)
			{
				break;
			}

			nodetable[nodenum].origin[0] = place_x;
			nodetable[nodenum].origin[1] = place_y;
			nodetable[nodenum].origin[2] = place_z;

			VectorCopy(nodetable[nodenum].origin, down_vec);
			down_vec[2] -= 3000;
			trap->Trace(&tr, nodetable[nodenum].origin, tr_mins, tr_maxs, down_vec, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0,
				0);

			if ((tr.entityNum >= ENTITYNUM_WORLD || g_entities[tr.entityNum].s.eType == ET_TERRAIN) && tr.endpos[2] <
				terrain->r.absmin[2] + 750)
			{
				//only drop nodes on terrain directly
				VectorCopy(tr.endpos, nodetable[nodenum].origin);
				nodenum++;
			}
			else
			{
				VectorClear(nodetable[nodenum].origin);
			}

			place_x += grid_spacing;
		}

		place_x = terrain->r.absmin[0];
		place_y += grid_spacing;
	}

	G_NodeClearForNext();

	//The grid has been placed down, now use it to connect the points in the level.
	while (i < gSpawnPointNum - 1)
	{
		if (!gSpawnPoints[i] || !gSpawnPoints[i]->inuse || !gSpawnPoints[i + 1] || !gSpawnPoints[i + 1]->inuse)
		{
			i++;
			continue;
		}

		nearest_index = G_NearestNodeToPoint(gSpawnPoints[i]->s.origin);
		nearest_index_for_next = G_NearestNodeToPoint(gSpawnPoints[i + 1]->s.origin);

		if (nearest_index == -1 || nearest_index_for_next == -1)
		{
			//Looks like there is no grid data near one of the points. Ideally, this will never happen.
			i++;
			continue;
		}

		if (nearest_index == nearest_index_for_next)
		{
			//Two spawn points on top of each other? We don't need to do both points, keep going until the next differs.
			i++;
			continue;
		}

		//So, nearestIndex is now the node for the spawn point we're on, and nearestIndexForNext is the
		//node we want to get to from here.

		//For now I am going to branch out mindlessly, but I will probably want to use some sort of A* algorithm
		//here to lessen the time taken.
		if (G_RecursiveConnection(nearest_index, nearest_index_for_next, 0, qtrue, terrain->r.absmin[2]) !=
			nearest_index_for_next)
		{
			//failed to branch to where we want. Oh well, try it without trace checks.
			G_NodeClearForNext();

			if (G_RecursiveConnection(nearest_index, nearest_index_for_next, 0, qfalse, terrain->r.absmin[2]) !=
				nearest_index_for_next)
			{
				//still failed somehow. Just disregard this point.
				G_NodeClearForNext();
				i++;
				continue;
			}
		}

		//Now our node array is set up so that highest reasonable weight is the destination node, and 2 is next to the original index,
		//so trace back to that point.
		G_NodeClearFlags();

#ifdef ASCII_ART_DEBUG
#ifdef ASCII_ART_NODE_DEBUG
		CreateAsciiNodeTableRepresentation(nearestIndex, nearestIndexForNext);
#endif
#endif
		if (G_BackwardAttachment(nearest_index_for_next, nearest_index, gWPNum - 1))
		{
			//successfully connected the trail from nearestIndex to nearestIndexForNext
			if (gSpawnPoints[i + 1]->inuse && gSpawnPoints[i + 1]->item &&
				gSpawnPoints[i + 1]->item->giType == IT_TEAM)
			{
				//This point is actually a CTF flag.
				if (gSpawnPoints[i + 1]->item->giTag == PW_REDFLAG || gSpawnPoints[i + 1]->item->giTag == PW_BLUEFLAG)
				{
					//Place a waypoint on the flag next in the trail, so the nearest grid point will link to it.
					CreateNewWP_InsertUnder(gSpawnPoints[i + 1]->s.origin, WPFLAG_NEVERONEWAY, gWPNum - 1);
				}
			}
		}
		else
		{
			break;
		}

#ifdef DEBUG_NODE_FILE
		G_DebugNodeFile();
#endif

		G_NodeClearForNext();
		i++;
	}

	RepairPaths(qtrue);
	//this has different behaviour for RMG and will just flag all points one way that don't trace to each other.

#ifdef PATH_TIME_DEBUG
	endTime = trap->Milliseconds();

	trap->Print("Total routing time taken: %ims\n", endTime - startTime);
#endif

#ifdef ASCII_ART_DEBUG
	CreateAsciiTableRepresentation();
#endif
}

static void BeginAutoPathRoutine(void)
{
	//Called for RMG levels.
	int i = 0;

	gSpawnPointNum = 0;

	CreateNewWP(vec3_origin, 0); //create a dummy waypoint to insert under

	while (i < level.num_entities)
	{
		gentity_t* ent = &g_entities[i];

		if (ent && ent->inuse && ent->classname && ent->classname[0] && !Q_stricmp(
			ent->classname, "info_player_deathmatch"))
		{
			if (ent->s.origin[2] < 1280)
			{
				//h4x
				gSpawnPoints[gSpawnPointNum] = ent;
				gSpawnPointNum++;
			}
		}
		else if (ent && ent->inuse && ent->item && ent->item->giType == IT_TEAM &&
			(ent->item->giTag == PW_REDFLAG || ent->item->giTag == PW_BLUEFLAG))
		{
			//also make it path to flags in CTF.
			gSpawnPoints[gSpawnPointNum] = ent;
			gSpawnPointNum++;
		}

		i++;
	}

	if (gSpawnPointNum < 1)
	{
		return;
	}

	G_RMGPathing();

	//rww - Using a faster in-engine version because we're having to wait for this stuff to get done as opposed to just saving it once.
	trap->BotUpdateWaypoints(gWPNum, gWPArray);
	trap->BotCalculatePaths(RMG.integer);
	//CalculatePaths(); //make everything nice and connected

	FlagObjects(); //currently only used for flagging waypoints nearest CTF flags

	i = 0;

	while (i < gWPNum - 1)
	{
		vec3_t v = { 0 };
		//disttonext is normally set on save, and when a file is loaded. For RMG we must do it after calc'ing.
		VectorSubtract(gWPArray[i]->origin, gWPArray[i + 1]->origin, v);
		gWPArray[i]->disttonext = VectorLength(v);
		i++;
	}

	RemoveWP(); //remove the dummy point at the end of the trail
}

extern vmCvar_t bot_normgpath;

void LoadPath_ThisLevel(void)
{
	vmCvar_t mapname = { 0 };
	int i = 0;

	trap->Cvar_Register(&mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM);

	if (RMG.integer)
	{
		//If RMG, generate the path on-the-fly
		trap->Cvar_Register(&bot_normgpath, "bot_normgpath", "1", CVAR_CHEAT);
		//note: This is disabled for now as I'm using standard bot nav
		//on premade terrain levels.

		if (!bot_normgpath.integer)
		{
			//autopath the random map
			BeginAutoPathRoutine();
		}
		else
		{
			//try loading standard nav data
			LoadPathData(mapname.string);
		}

		gLevelFlags |= LEVELFLAG_NOPOINTPREDICTION;
	}
	else
	{
		if (LoadPathData(mapname.string) == 2)
		{
			//enter "edit" mode if cheats enabled?
		}
	}

	trap->Cvar_Update(&bot_wp_edit);

	if (bot_wp_edit.value)
	{
		gBotEdit = 1;
	}
	else
	{
		gBotEdit = 0;
	}

	//set the flag entities
	while (i < level.num_entities)
	{
		gentity_t* ent = &g_entities[i];

		if (ent && ent->inuse && ent->classname)
		{
			if (!eFlagRed && strcmp(ent->classname, "team_CTF_redflag") == 0)
			{
				eFlagRed = ent;
			}
			else if (!eFlagBlue && strcmp(ent->classname, "team_CTF_blueflag") == 0)
			{
				eFlagBlue = ent;
			}

			if (eFlagRed && eFlagBlue)
			{
				break;
			}
		}

		i++;
	}
}

static gentity_t* GetClosestSpawn(const gentity_t* ent)
{
	gentity_t* closest_spawn = NULL;
	float closest_dist = -1;
	int i = MAX_CLIENTS;

	while (i < level.num_entities)
	{
		gentity_t* spawn = &g_entities[i];

		if (spawn && spawn->inuse && (!Q_stricmp(spawn->classname, "info_player_start") || !Q_stricmp(
			spawn->classname, "info_player_deathmatch")))
		{
			vec3_t v_sub = { 0 };

			VectorSubtract(ent->client->ps.origin, spawn->r.currentOrigin, v_sub);
			const float checkDist = VectorLength(v_sub);

			if (closest_dist == -1 || checkDist < closest_dist)
			{
				closest_spawn = spawn;
				closest_dist = checkDist;
			}
		}

		i++;
	}

	return closest_spawn;
}

static gentity_t* GetNextSpawnInIndex(const gentity_t* current_spawn)
{
	gentity_t* next_spawn = NULL;
	int i = current_spawn->s.number + 1;

	gentity_t* spawn = NULL;

	while (i < level.num_entities)
	{
		spawn = &g_entities[i];

		if (spawn && spawn->inuse && (!Q_stricmp(spawn->classname, "info_player_start") || !Q_stricmp(
			spawn->classname, "info_player_deathmatch")))
		{
			next_spawn = spawn;
			break;
		}

		i++;
	}

	if (!next_spawn)
	{
		//loop back around to 0
		i = MAX_CLIENTS;

		while (i < level.num_entities)
		{
			spawn = &g_entities[i];

			if (spawn && spawn->inuse && (!Q_stricmp(spawn->classname, "info_player_start") || !Q_stricmp(
				spawn->classname, "info_player_deathmatch")))
			{
				next_spawn = spawn;
				break;
			}

			i++;
		}
	}

	return next_spawn;
}// ------------------------------------------------------------
// AcceptBotCommand
// Handles all bot waypoint editing commands.
// Updated to support new spawn flags:
//   u = WPFLAG_SPAWN_NEUTRAL
//   v = WPFLAG_SPAWN_TEAM_RED
//   w = WPFLAG_SPAWN_TEAM_BLUE
// ------------------------------------------------------------
// SJE: bot_wp_autogrid [spacing] [force] - a bot route for a map that has none, made from the map itself.
// A grid (spacing 64..1024, default 96) is flood-filled from the spawn points and items over floor a player can stand
// on: player-hull traces walk there in 16 unit steps (18 unit step-ups, floor normal >= 0.7), else crouched (d) or with
// a 40 unit jump (j); drops up to 40, so every link also works the other way. No points in lava / slime, on sky, movers
// or in a trigger_hurt. Bots follow a route in index order, so the points are written as one walk over the grid (each
// next point a checked move from the one before; a branch is walked back), then up to 12 spawn points at least 192
// apart are flagged (u; v / w near red / blue team spawns). Saved with SavePathData (RepairPaths, CalculatePaths,
// FlagObjects), like bot_wp_save. Larger maps can use up to 3900 points and spacing up to 1024; optional door skipping,
// one-way drops, player-position seeds, and explicit grid links make the generated routes usable across larger maps.
#define AG_MAX_NODES	3900
#define AG_HASH			4096
#define AG_STEP			18.0f
#define AG_JUMP			40.0f
#define AG_DROP			40.0f
#define AG_SUBSTEP		16.0f
#define AG_MAX_HURT		128
#define AG_MAX_SPAWNS	12
#define AG_SPAWN_GAP	192.0f

typedef struct
{
	vec3_t org;
	int gx, gy;
	int flags; // WPFLAG_DUCK / WPFLAG_JUMP of the spot (jump: reached with a jump from where it was found)
	int edge[8];
	int numEdges;
	int hashNext;
} agNode_t;

static agNode_t agNodes[AG_MAX_NODES];
static int agNumNodes;
static int agHash[AG_HASH];
static vec3_t agHurtMins[AG_MAX_HURT], agHurtMaxs[AG_MAX_HURT];
static int agNumHurt;
static int agOrder[AG_MAX_NODES * 2];
static int agStack[AG_MAX_NODES][2];
static int agFirstWP[AG_MAX_NODES];
static byte agVisited[AG_MAX_NODES];

static const vec3_t agMins = { -15, -15, -24 };
static const vec3_t agMaxs = { 15, 15, 40 };
static const vec3_t agCrouchMaxs = { 15, 15, 16 };

static int AG_HashKey(const int gx, const int gy)
{
	return (int)(((unsigned)gx * 73856093u ^ (unsigned)gy * 19349663u) & (AG_HASH - 1));
}

static int AG_FindNode(const int gx, const int gy, const float z)
{
	for (int n = agHash[AG_HashKey(gx, gy)]; n >= 0; n = agNodes[n].hashNext)
	{
		if (agNodes[n].gx == gx && agNodes[n].gy == gy && fabs(agNodes[n].org[2] - z) < 24.0f)
		{
			return n;
		}
	}
	return -1;
}

static qboolean AG_SpotOk(const vec3_t org, const trace_t* floor)
{
	vec3_t feet = { 0 };

	if (floor->plane.normal[2] < 0.7f || floor->surfaceFlags & SURF_SKY)
	{
		return qfalse;
	}
	if (floor->entityNum < ENTITYNUM_WORLD && g_entities[floor->entityNum].s.eType == ET_MOVER)
	{
		return qfalse; // lifts and doors move away
	}
	VectorCopy(org, feet);
	feet[2] -= 16.0f;
	if (trap->PointContents(feet, ENTITYNUM_NONE) & (CONTENTS_LAVA | CONTENTS_SLIME))
	{
		return qfalse;
	}
	for (int i = 0; i < agNumHurt; i++)
	{
		if (org[0] + 15 > agHurtMins[i][0] && org[0] - 15 < agHurtMaxs[i][0] && org[1] + 15 > agHurtMins[i][1]
			&& org[1] - 15 < agHurtMaxs[i][1] && org[2] + 40 > agHurtMins[i][2] && org[2] - 24 < agHurtMaxs[i][2])
		{
			return qfalse;
		}
	}
	return qtrue;
}

// a hull trace that must get all the way
static qboolean AG_Clear(const vec3_t from, const vec3_t to, const vec3_t maxs)
{
	trace_t tr = { 0 };

	trap->Trace(&tr, from, agMins, maxs, to, ENTITYNUM_NONE, MASK_PLAYERSOLID, qfalse, 0, 0);
	return !tr.startsolid && !tr.allsolid && tr.fraction >= 1.0f ? qtrue : qfalse;
}

// the floor under "from" within "down" units: the standing origin there in out
static qboolean AG_Floor(const vec3_t from, const float down, const vec3_t maxs, vec3_t out, trace_t* tr)
{
	vec3_t end = { 0 };

	VectorCopy(from, end);
	end[2] -= down;
	trap->Trace(tr, from, agMins, maxs, end, ENTITYNUM_NONE, MASK_PLAYERSOLID, qfalse, 0, 0);
	if (tr->startsolid || tr->allsolid || tr->fraction >= 1.0f)
	{
		return qfalse;
	}
	VectorCopy(tr->endpos, out);
	return qtrue;
}

// walk (in substeps, standing or crouched) or jump from a standing origin to the cell at (tx, ty)
static qboolean AG_Move(const vec3_t from, const float tx, const float ty, vec3_t out, int* flags)
{
	trace_t tr = { 0 };
	vec3_t pos = { 0 }, up = { 0 }, next = { 0 };
	memset(&tr, 0, sizeof(tr)); // SJE: with 0 steps the loop below never traces - AG_SpotOk then read garbage
	const float dx = tx - from[0], dy = ty - from[1];
	const float dist = sqrtf(dx * dx + dy * dy);
	const int steps = (int)ceilf(dist / AG_SUBSTEP);

	for (int duck = 0; duck < 2; duck++)
	{
		const float* maxs = duck ? agCrouchMaxs : agMaxs;
		qboolean ok = qtrue;

		VectorCopy(from, pos);
		for (int s = 1; s <= steps && ok; s++)
		{
			VectorCopy(pos, up);
			up[2] += AG_STEP;
			next[0] = from[0] + dx * s / steps;
			next[1] = from[1] + dy * s / steps;
			next[2] = up[2];
			if (!AG_Clear(pos, up, maxs) || !AG_Clear(up, next, maxs)
				|| !AG_Floor(next, AG_STEP + AG_DROP, maxs, pos, &tr) || tr.plane.normal[2] < 0.7f)
			{
				ok = qfalse;
			}
		}
		if (ok && AG_SpotOk(pos, &tr))
		{
			VectorCopy(pos, out);
			*flags = duck ? WPFLAG_DUCK : 0;
			return qtrue;
		}
	}

	// a jump: straight up, across, down
	VectorCopy(from, up);
	up[2] += AG_JUMP;
	next[0] = tx;
	next[1] = ty;
	next[2] = up[2];
	if (AG_Clear(from, up, agMaxs) && AG_Clear(up, next, agMaxs)
		&& AG_Floor(next, AG_JUMP + AG_DROP, agMaxs, pos, &tr) && AG_SpotOk(pos, &tr))
	{
		VectorCopy(pos, out);
		*flags = WPFLAG_JUMP;
		return qtrue;
	}
	return qfalse;
}

static int AG_AddNode(const vec3_t org, const int gx, const int gy, const int flags)
{
	if (agNumNodes >= AG_MAX_NODES)
	{
		return -1;
	}
	agNode_t* n = &agNodes[agNumNodes];
	VectorCopy(org, n->org);
	n->gx = gx;
	n->gy = gy;
	n->flags = flags;
	n->numEdges = 0;
	const int key = AG_HashKey(gx, gy);
	n->hashNext = agHash[key];
	agHash[key] = agNumNodes;
	return agNumNodes++;
}

static void AG_Link(const int a, const int b)
{
	if (a == b)
	{
		return;
	}
	for (int i = 0; i < agNodes[a].numEdges; i++)
	{
		if (agNodes[a].edge[i] == b)
		{
			return;
		}
	}
	if (agNodes[a].numEdges < 8)
	{
		agNodes[a].edge[agNodes[a].numEdges++] = b;
	}
}

// a node in the cell nearest to a point (a spawn point, an item), reached from it on foot
static int AG_SeedNode(const vec3_t point, const float spacing)
{
	trace_t tr = { 0 };
	vec3_t start = { 0 }, floorOrg = { 0 }, out = { 0 };
	int flags = 0;

	qboolean found = qfalse;
	for (int up = 0; up < 3 && !found; up++)
	{
		VectorCopy(point, start);
		start[2] += up == 0 ? 8.0f : up == 1 ? 32.0f : 64.0f;
		found = AG_Floor(start, 512.0f, agMaxs, floorOrg, &tr);
	}
	if (!found)
	{
		return -1;
	}
	static const int cells[16][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 }, { -1, 0 }, { -1, 1 }, { 2, 0 }, { 2, 1 },
		{ 0, -1 }, { 1, -1 }, { 0, 2 }, { 1, 2 }, { -1, -1 }, { 2, -1 }, { -1, 2 }, { 2, 2 } };
	const int gx0 = (int)floorf(floorOrg[0] / spacing), gy0 = (int)floorf(floorOrg[1] / spacing);
	for (int c = 0; c < 16; c++)
	{
		const int gx = gx0 + cells[c][0], gy = gy0 + cells[c][1];
		if (AG_Move(floorOrg, gx * spacing, gy * spacing, out, &flags))
		{
			const int n = AG_FindNode(gx, gy, out[2]);
			return n >= 0 ? n : AG_AddNode(out, gx, gy, flags);
		}
	}
	return -1;
}

#define AG_BIGDROP		192.0f
#define AG_UPJUMP		110.0f
#define AG_MAX_DROPS	8192
static int agDropA[AG_MAX_DROPS], agDropB[AG_MAX_DROPS];
static int agNumDrops;
static qboolean agDropsOn;
static qboolean agLinksPending;
static float agLinkSpacing = 96.0f;
static int agWPofNode[AG_MAX_NODES];

static qboolean AG_DropMove(const vec3_t from, const float tx, const float ty, vec3_t out)
{
	trace_t tr = { 0 };
	vec3_t up = { 0 }, next = { 0 };

	VectorCopy(from, up);
	up[2] += AG_STEP;
	next[0] = tx;
	next[1] = ty;
	next[2] = up[2];
	if (!AG_Clear(from, up, agMaxs) || !AG_Clear(up, next, agMaxs)
		|| !AG_Floor(next, AG_STEP + AG_BIGDROP, agMaxs, out, &tr) || from[2] - out[2] <= AG_DROP)
	{
		return qfalse;
	}
	return AG_SpotOk(out, &tr);
}

static qboolean AG_AddNeighbour(const int from, const int to)
{
	if (from < 0 || from >= gWPNum || to < 0 || to >= gWPNum || !gWPArray[from] || !gWPArray[to]
		|| !gWPArray[from]->inuse || !gWPArray[to]->inuse || gWPArray[from]->neighbornum >= MAX_NEIGHBOR_SIZE)
	{
		return qfalse;
	}
	for (int k = 0; k < gWPArray[from]->neighbornum; k++)
	{
		if (gWPArray[from]->neighbors[k].num == to)
		{
			return qfalse;
		}
	}
	gWPArray[from]->neighbors[gWPArray[from]->neighbornum].num = to;
	gWPArray[from]->neighbors[gWPArray[from]->neighbornum].forceJumpTo = 0;
	gWPArray[from]->neighbornum++;
	return qtrue;
}

static void AG_AddGridLinks(void)
{
	int added = 0, jumps = 0, missed = 0, gridLinks = 0;

	if (!agLinksPending)
	{
		return;
	}
	agLinksPending = qfalse;
	for (int n = 0; n < agNumNodes; n++)
	{
		agWPofNode[n] = -1;
	}
	for (int i = 0; i < gWPNum; i++)
	{
		if (!gWPArray[i] || !gWPArray[i]->inuse)
		{
			continue;
		}
		const int gx = (int)floorf(gWPArray[i]->origin[0] / agLinkSpacing + 0.5f);
		const int gy = (int)floorf(gWPArray[i]->origin[1] / agLinkSpacing + 0.5f);
		const int n = AG_FindNode(gx, gy, gWPArray[i]->origin[2]);
		if (n >= 0 && agWPofNode[n] < 0 && VectorCompare(agNodes[n].org, gWPArray[i]->origin))
		{
			agWPofNode[n] = i;
		}
	}
	for (int n = 0; n < agNumNodes; n++)
	{
		if (agWPofNode[n] < 0)
		{
			continue;
		}
		for (int e = 0; e < agNodes[n].numEdges; e++)
		{
			const int edge = agNodes[n].edge[e];
			if (edge >= 0 && edge < agNumNodes && agWPofNode[edge] >= 0
				&& AG_AddNeighbour(agWPofNode[n], agWPofNode[edge]))
			{
				gridLinks++;
			}
		}
	}
	for (int d = 0; d < agNumDrops; d++)
	{
		if (agDropA[d] < 0 || agDropA[d] >= agNumNodes || agDropB[d] < 0 || agDropB[d] >= agNumNodes)
		{
			missed++;
			continue;
		}
		const int wa = agWPofNode[agDropA[d]], wb = agWPofNode[agDropB[d]];
		if (wa < 0 || wb < 0)
		{
			missed++;
			continue;
		}
		if (AG_AddNeighbour(wa, wb))
		{
			added++;
		}
		if (agNodes[agDropA[d]].org[2] - agNodes[agDropB[d]].org[2] <= AG_UPJUMP && AG_AddNeighbour(wb, wa))
		{
			gWPArray[wa]->flags |= WPFLAG_JUMP;
			jumps++;
		}
	}
	trap->Print("bot_wp_autogrid: %i grid moves linked, %i drops, %i one-way links down, %i jumps back up, %i not linked\n",
		gridLinks, agNumDrops, added, jumps, missed);
	agNumDrops = 0;
}

static int AG_Flood(const float spacing)
{
	static const int dirs[8][2] = { { 1, 0 },{ -1, 0 },{ 0, 1 },{ 0, -1 },{ 1, 1 },{ 1, -1 },{ -1, 1 },{ -1, -1 } };
	int head = 0;

	// every node is checked once, in the order found (a breadth-first fill)
	while (head < agNumNodes)
	{
		const int a = head++;
		for (int d = 0; d < 8; d++)
		{
			const int gx = agNodes[a].gx + dirs[d][0], gy = agNodes[a].gy + dirs[d][1];
			vec3_t out = { 0 };
			int flags = 0;

			if (!AG_Move(agNodes[a].org, gx * spacing, gy * spacing, out, &flags))
			{
				if (agDropsOn && agNumDrops < AG_MAX_DROPS
					&& AG_DropMove(agNodes[a].org, gx * spacing, gy * spacing, out))
				{
					int b = AG_FindNode(gx, gy, out[2]);
					if (b < 0)
					{
						b = AG_AddNode(out, gx, gy, 0);
						if (b < 0)
						{
							return 0;
						}
					}
					agDropA[agNumDrops] = a;
					agDropB[agNumDrops++] = b;
				}
				continue;
			}
			int b = AG_FindNode(gx, gy, out[2]);
			if (b < 0)
			{
				b = AG_AddNode(out, gx, gy, flags);
				if (b < 0)
				{
					return 0; // too many
				}
			}
			AG_Link(a, b);
			AG_Link(b, a); // drops are at most AG_DROP, jumps at most AG_JUMP: it goes back too
		}
	}
	return 1;
}

// the points in walking order: depth first, walking back along a finished branch (each next point is a checked move)
static int AG_WalkOrder(void)
{
	int count = 0;

	memset(agVisited, 0, sizeof agVisited);
	for (int root = 0; root < agNumNodes; root++)
	{
		if (agVisited[root])
		{
			continue;
		}
		int depth = 0, lastNew = count;
		agVisited[root] = 1;
		agOrder[count++] = root;
		agStack[depth][0] = root;
		agStack[depth][1] = 0;
		depth++;
		while (depth > 0)
		{
			const int u = agStack[depth - 1][0];
			if (agStack[depth - 1][1] < agNodes[u].numEdges)
			{
				const int v = agNodes[u].edge[agStack[depth - 1][1]++];
				if (!agVisited[v])
				{
					agVisited[v] = 1;
					agOrder[count++] = v;
					lastNew = count;
					agStack[depth][0] = v;
					agStack[depth][1] = 0;
					depth++;
				}
			}
			else
			{
				depth--;
				if (depth > 0)
				{
					agOrder[count++] = agStack[depth - 1][0]; // back to the parent
				}
			}
		}
		count = lastNew; // no walking back after the last new point
	}
	return count;
}

static int AG_SpawnFlagFor(const gentity_t* spawn)
{
	if (spawn && spawn->classname && Q_stristr(spawn->classname, "red"))
	{
		return WPFLAG_SPAWN_TEAM_RED;
	}
	if (spawn && spawn->classname && Q_stristr(spawn->classname, "blue"))
	{
		return WPFLAG_SPAWN_TEAM_BLUE;
	}
	return WPFLAG_SPAWN_NEUTRAL;
}

static qboolean agSeedNav = qfalse;

static qboolean AG_CvarOn(const char* name)
{
	char value[16] = { 0 };

	trap->Cvar_VariableStringBuffer(name, value, sizeof value);
	return !value[0] || atoi(value) ? qtrue : qfalse;
}

static void AG_MakeGrid(const gentity_t* pl, const float spacingArg, const qboolean force)
{
	vmCvar_t mapname = { 0 };
	static int spawnEnts[MAX_GENTITIES];
	int numSpawnEnts = 0;
	const float spacing = spacingArg >= 64.0f && spacingArg <= 1024.0f ? spacingArg : 96.0f;
	const int startTime = trap->Milliseconds();

	if (gWPNum > 0 && !force)
	{
		trap->Print(S_COLOR_YELLOW "bot_wp_autogrid: this map has a route (%i points) already; "
			"\"bot_wp_autogrid <spacing> force\" replaces it\n", gWPNum);
		return;
	}

	agNumNodes = 0;
	agNumHurt = 0;
	agNumDrops = 0;
	agDropsOn = AG_CvarOn("wp_autogrid_drops");
	memset(agHash, -1, sizeof agHash);
	for (int i = 0; i < level.num_entities; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (!ent->inuse || !ent->classname)
		{
			continue;
		}
		if (!Q_stricmp(ent->classname, "trigger_hurt") && agNumHurt < AG_MAX_HURT)
		{
			VectorCopy(ent->r.absmin, agHurtMins[agNumHurt]);
			VectorCopy(ent->r.absmax, agHurtMaxs[agNumHurt]);
			agNumHurt++;
		}
		else if (!Q_stricmpn(ent->classname, "info_player", 11) || !Q_stricmpn(ent->classname, "team_CTF_", 9)
			&& (Q_stristr(ent->classname, "player") || Q_stristr(ent->classname, "spawn")))
		{
			spawnEnts[numSpawnEnts++] = i;
		}
	}

	// seeds: the spawn points, then the items
	for (int i = 0; i < numSpawnEnts; i++)
	{
		AG_SeedNode(g_entities[spawnEnts[i]].r.currentOrigin, spacing);
	}
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		if (g_entities[i].inuse && g_entities[i].s.eType == ET_ITEM)
		{
			AG_SeedNode(g_entities[i].r.currentOrigin, spacing);
		}
	}
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (g_entities[i].inuse && g_entities[i].client && g_entities[i].health > 0
			&& g_entities[i].client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			AG_SeedNode(g_entities[i].client->ps.origin, spacing);
		}
	}
	if (agSeedNav)
	{
		// (wp_autogrid from the server console: also the SP nav graph's points and the NPC spawners, for the SP campaign maps
		// whose start / items give no floor or sit behind doors shut at map load; DH 2026-11-02)
		const int numNav = trap->Nav_GetNumNodes();
		for (int i = 0; i < numNav; i++)
		{
			vec3_t org = { 0 };
			if (trap->Nav_GetNodePosition(i, org))
			{
				AG_SeedNode(org, spacing);
			}
		}
		for (int i = MAX_CLIENTS; i < level.num_entities; i++)
		{
			if (g_entities[i].inuse && g_entities[i].classname && !Q_stricmpn(g_entities[i].classname, "NPC_", 4))
			{
				AG_SeedNode(g_entities[i].r.currentOrigin, spacing);
			}
		}
	}
	if (!agNumNodes)
	{
		trap->Print(S_COLOR_RED "bot_wp_autogrid: no floor found at any spawn point or item\n");
		return;
	}
	if (!AG_Flood(spacing))
	{
		trap->Print(S_COLOR_RED "bot_wp_autogrid: more than %i grid points at spacing %g, try a bigger spacing\n",
			AG_MAX_NODES, spacing);
		return;
	}

	const int numOrder = AG_WalkOrder();
	if (numOrder > MAX_WPARRAY_SIZE - 256)
	{
		trap->Print(S_COLOR_RED "bot_wp_autogrid: %i route points is too many, try a bigger spacing\n", numOrder);
		return;
	}

	// the route, in walking order
	gDeactivated = 1;
	gWPNum = 0;
	for (int i = 0; i < agNumNodes; i++)
	{
		agFirstWP[i] = -1;
	}
	for (int i = 0; i < numOrder; i++)
	{
		const int n = agOrder[i];
		if (agFirstWP[n] < 0)
		{
			agFirstWP[n] = gWPNum;
		}
		CreateNewWP(agNodes[n].org, agNodes[n].flags);
	}

	// spawn points: first the points nearest the map's spawns, then the ones farthest from those already picked
	int numSpawns = 0;
	int spawnNodes[AG_MAX_SPAWNS] = { 0 };
	for (int pass = 0; pass < 2 && numSpawns < AG_MAX_SPAWNS; pass++)
	{
		const int tries = pass == 0 ? numSpawnEnts : AG_MAX_SPAWNS;
		for (int t = 0; t < tries && numSpawns < AG_MAX_SPAWNS; t++)
		{
			int best = -1;
			float bestScore = pass == 0 ? 1e30f : AG_SPAWN_GAP * AG_SPAWN_GAP;
			for (int n = 0; n < agNumNodes; n++)
			{
				if (agNodes[n].flags || agFirstWP[n] < 0)
				{
					continue; // not on a duck or jump spot
				}
				float nearest = 1e30f;
				for (int s = 0; s < numSpawns; s++)
				{
					const float d = DistanceSquared(agNodes[n].org, agNodes[spawnNodes[s]].org);
					nearest = d < nearest ? d : nearest;
				}
				if (nearest < AG_SPAWN_GAP * AG_SPAWN_GAP)
				{
					continue;
				}
				const float score = pass == 0 ? DistanceSquared(agNodes[n].org, g_entities[spawnEnts[t]].r.currentOrigin) : nearest;
				if (pass == 0 ? score < bestScore : score > bestScore)
				{
					bestScore = score;
					best = n;
				}
			}
			if (best >= 0 && (pass == 1 || bestScore < 256.0f * 256.0f))
			{
				// the team of the nearest map spawn
				const gentity_t* nearestSpawn = NULL;
				float nd = 1e30f;
				for (int s = 0; s < numSpawnEnts; s++)
				{
					const float d = DistanceSquared(agNodes[best].org, g_entities[spawnEnts[s]].r.currentOrigin);
					if (d < nd)
					{
						nd = d;
						nearestSpawn = &g_entities[spawnEnts[s]];
					}
				}
				gWPArray[agFirstWP[best]]->flags |= AG_SpawnFlagFor(nearestSpawn);
				spawnNodes[numSpawns++] = best;
			}
		}
	}

	trap->Cvar_Register(&mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM);
	gDeactivated = 0;
	agLinkSpacing = spacing;
	agLinksPending = qtrue;
	agNoLengthRepair = spacing > 256.0f ? qtrue : qfalse;
	agSeamLength = 2.0f * spacing + 8.0f;
	const int saved = SavePathData(mapname.string);
	agLinksPending = qfalse;
	agNoLengthRepair = qfalse;
	agSeamLength = 0.0f;
	agNumDrops = 0;
	trap->Print(S_COLOR_GREEN "bot_wp_autogrid %s: %i grid points, %i route points (%i after repair), %i spawn points, "
		"spacing %g, %i ms - %s\n", mapname.string, agNumNodes, numOrder, gWPNum, numSpawns, spacing,
		trap->Milliseconds() - startTime, saved ? "saved" : "NOT saved");
	(void)pl;
}

static void AG_AutoGrid(const gentity_t* pl, const float spacingArg, const qboolean force)
{
	static int doorEnts[MAX_GENTITIES];
	int numDoors = 0;

	if (AG_CvarOn("wp_autogrid_doors"))
	{
		for (int i = MAX_CLIENTS; i < level.num_entities && numDoors < MAX_GENTITIES; i++)
		{
			gentity_t* ent = &g_entities[i];
			if (ent->inuse && ent->r.linked && ent->classname && !Q_stricmpn(ent->classname, "func_door", 9))
			{
				trap->UnlinkEntity((sharedEntity_t*)ent);
				doorEnts[numDoors++] = i;
			}
		}
		trap->Print("bot_wp_autogrid: %i doors left out of the traces\n", numDoors);
	}
	AG_MakeGrid(pl, spacingArg, force);
	for (int i = 0; i < numDoors; i++)
	{
		trap->LinkEntity((sharedEntity_t*)&g_entities[doorEnts[i]]);
	}
}

// SJE: bot_wp_autogrid from the server console (wp_autogrid, g_svcmds.c): a dedicated server has no player to send the
// client command, and AG_AutoGrid needs none (DH 2026-11-02: the bot routes of the campaign maps)
void G_WP_AutoGridServer(const float spacing, const qboolean force)
{
	agSeedNav = qtrue;
	AG_AutoGrid(NULL, spacing, force);
	agSeedNav = qfalse;
}

int AcceptBotCommand(const char* cmd, const gentity_t* pl)
{
	vmCvar_t mapname = { 0 };

	if (gBotEdit == 0)
	{
		return 0;
	}

	int optional_argument = 0;
	int i = 0;
	int flags_from_argument = 0;

	const char* optional_s_argument = NULL;
	const char* required_s_argument = NULL;

	// Waypoint editing disables bots until bot_wp_save is executed.
	if (!pl || !pl->client)
	{
		return 0;
	}

	// ------------------------------------------------------------
	// Command list
	// ------------------------------------------------------------
	if (Q_stricmp(cmd, "bot_wp_Cmdlist") == 0)
	{
		trap->Print(
			S_COLOR_YELLOW "bot_wp_add" S_COLOR_WHITE
			" - Add a waypoint (optional int inserts after index)\n\n");

		trap->Print(
			S_COLOR_YELLOW "bot_wp_rem" S_COLOR_WHITE
			" - Remove a waypoint (last unless index specified)\n\n");

		trap->Print(
			S_COLOR_YELLOW "bot_wp_addflagged" S_COLOR_WHITE
			" - Add a waypoint with flags (type bot_wp_addflagged for help)\n\n");

		trap->Print(
			S_COLOR_YELLOW "bot_wp_switchflags" S_COLOR_WHITE
			" - Change flags on an existing waypoint\n\n");

		trap->Print(
			S_COLOR_YELLOW "bot_wp_tele" S_COLOR_WHITE
			" - Teleport to a waypoint\n");

		trap->Print(
			S_COLOR_YELLOW "bot_wp_killoneways" S_COLOR_WHITE
			" - Remove all oneway flags\n\n");

		trap->Print(
			S_COLOR_YELLOW "bot_wp_save" S_COLOR_WHITE
			" - Save waypoint data\n");

		return 1;
	}

	// ------------------------------------------------------------
	// bot_wp_add
	// ------------------------------------------------------------
	if (Q_stricmp(cmd, "bot_wp_add") == 0)
	{
		gDeactivated = 1;
		optional_s_argument = ConcatArgs(1);

		if (optional_s_argument && optional_s_argument[0])
		{
			optional_argument = atoi(optional_s_argument);
			CreateNewWP_InTrail(pl->client->ps.origin, 0, optional_argument);
		}
		else
		{
			CreateNewWP(pl->client->ps.origin, 0);
		}
		return 1;
	}

	// ------------------------------------------------------------
	// bot_wp_rem
	// ------------------------------------------------------------
	if (Q_stricmp(cmd, "bot_wp_rem") == 0)
	{
		gDeactivated = 1;
		optional_s_argument = ConcatArgs(1);

		if (optional_s_argument && optional_s_argument[0])
		{
			optional_argument = atoi(optional_s_argument);
			RemoveWP_InTrail(optional_argument);
		}
		else
		{
			RemoveWP();
		}
		return 1;
	}

	// ------------------------------------------------------------
	// bot_wp_tele
	// ------------------------------------------------------------
	if (Q_stricmp(cmd, "bot_wp_tele") == 0)
	{
		gDeactivated = 1;
		optional_s_argument = ConcatArgs(1);

		if (optional_s_argument && optional_s_argument[0])
		{
			optional_argument = atoi(optional_s_argument);
			TeleportToWP(pl, optional_argument);
		}
		else
		{
			trap->Print(S_COLOR_YELLOW "No index specified. Using last.\n");
			TeleportToWP(pl, gWPNum - 1);
		}
		return 1;
	}

	// ------------------------------------------------------------
	// bot_wp_spawntele
	// ------------------------------------------------------------
	if (Q_stricmp(cmd, "bot_wp_spawntele") == 0)
	{
		const gentity_t* closest_spawn = GetClosestSpawn(pl);

		if (!closest_spawn)
		{
			return 1;
		}

		closest_spawn = GetNextSpawnInIndex(closest_spawn);

		if (closest_spawn)
		{
			VectorCopy(closest_spawn->r.currentOrigin, pl->client->ps.origin);
		}
		return 1;
	}

	// ------------------------------------------------------------
	// bot_wp_addflagged
	// ------------------------------------------------------------
	if (Q_stricmp(cmd, "bot_wp_addflagged") == 0)
	{
		gDeactivated = 1;
		required_s_argument = ConcatArgs(1);

		if (!required_s_argument || !required_s_argument[0])
		{
			trap->Print(
				S_COLOR_YELLOW
				"Flag string needed for bot_wp_addflagged\n"
				"j - Jump\n"
				"d - Duck\n"
				"c - Snipe/Camp (stand)\n"
				"f - Wait for func\n"
				"m - No move when func under\n"
				"s - Snipe/Camp (crouch)\n"
				"x - Oneway forward\n"
				"y - Oneway back\n"
				"g - Goal point\n"
				"n - No visibility\n"
				"p - Force push\n"
				"o - Force pull\n"
				"r - Red only\n"
				"b - Blue only\n"
				"u - Spawn neutral\n"
				"v - Spawn red team\n"
				"w - Spawn blue team\n"
				"Example: bot_wp_addflagged jx\n");
			return 1;
		}

		// Parse flag characters
		while (required_s_argument[i])
		{
			char c = required_s_argument[i];

			if (c == 'j') { flags_from_argument |= WPFLAG_JUMP; }
			else if (c == 'd') { flags_from_argument |= WPFLAG_DUCK; }
			else if (c == 'c') { flags_from_argument |= WPFLAG_SNIPEORCAMPSTAND; }
			else if (c == 'f') { flags_from_argument |= WPFLAG_WAITFORFUNC; }
			else if (c == 's') { flags_from_argument |= WPFLAG_SNIPEORCAMP; }
			else if (c == 'x') { flags_from_argument |= WPFLAG_ONEWAY_FWD; }
			else if (c == 'y') { flags_from_argument |= WPFLAG_ONEWAY_BACK; }
			else if (c == 'g') { flags_from_argument |= WPFLAG_GOALPOINT; }
			else if (c == 'n') { flags_from_argument |= WPFLAG_NOVIS; }
			else if (c == 'm') { flags_from_argument |= WPFLAG_NOMOVEFUNC; }
			else if (c == 'q') { flags_from_argument |= WPFLAG_DESTROY_FUNCBREAK; }
			else if (c == 'r') { flags_from_argument |= WPFLAG_REDONLY; }
			else if (c == 'b') { flags_from_argument |= WPFLAG_BLUEONLY; }
			else if (c == 'p') { flags_from_argument |= WPFLAG_FORCEPUSH; }
			else if (c == 'o') { flags_from_argument |= WPFLAG_FORCEPULL; }

			// NEW SPAWN FLAGS
			else if (c == 'u') { flags_from_argument |= WPFLAG_SPAWN_NEUTRAL; }
			else if (c == 'v') { flags_from_argument |= WPFLAG_SPAWN_TEAM_RED; }
			else if (c == 'w') { flags_from_argument |= WPFLAG_SPAWN_TEAM_BLUE; }

			i++;
		}

		optional_s_argument = ConcatArgs(2);

		if (optional_s_argument && optional_s_argument[0])
		{
			optional_argument = atoi(optional_s_argument);
			CreateNewWP_InTrail(pl->client->ps.origin, flags_from_argument, optional_argument);
		}
		else
		{
			CreateNewWP(pl->client->ps.origin, flags_from_argument);
		}
		return 1;
	}

	// ------------------------------------------------------------
	// bot_wp_switchflags
	// ------------------------------------------------------------
	if (Q_stricmp(cmd, "bot_wp_switchflags") == 0)
	{
		gDeactivated = 1;
		required_s_argument = ConcatArgs(1);

		if (!required_s_argument || !required_s_argument[0])
		{
			trap->Print(
				S_COLOR_YELLOW
				"Flag string needed.\n"
				"Use bot_wp_addflagged for flag list.\n"
				"Syntax: bot_wp_switchflags <flags> <index>\n");
			return 1;
		}

		i = 0;
		while (required_s_argument[i])
		{
			char c = required_s_argument[i];

			if (c == 'j') { flags_from_argument |= WPFLAG_JUMP; }
			else if (c == 'd') { flags_from_argument |= WPFLAG_DUCK; }
			else if (c == 'c') { flags_from_argument |= WPFLAG_SNIPEORCAMPSTAND; }
			else if (c == 'f') { flags_from_argument |= WPFLAG_WAITFORFUNC; }
			else if (c == 's') { flags_from_argument |= WPFLAG_SNIPEORCAMP; }
			else if (c == 'x') { flags_from_argument |= WPFLAG_ONEWAY_FWD; }
			else if (c == 'y') { flags_from_argument |= WPFLAG_ONEWAY_BACK; }
			else if (c == 'g') { flags_from_argument |= WPFLAG_GOALPOINT; }
			else if (c == 'n') { flags_from_argument |= WPFLAG_NOVIS; }
			else if (c == 'm') { flags_from_argument |= WPFLAG_NOMOVEFUNC; }
			else if (c == 'q') { flags_from_argument |= WPFLAG_DESTROY_FUNCBREAK; }
			else if (c == 'r') { flags_from_argument |= WPFLAG_REDONLY; }
			else if (c == 'b') { flags_from_argument |= WPFLAG_BLUEONLY; }
			else if (c == 'p') { flags_from_argument |= WPFLAG_FORCEPUSH; }
			else if (c == 'o') { flags_from_argument |= WPFLAG_FORCEPULL; }

			// NEW SPAWN FLAGS
			else if (c == 'u') { flags_from_argument |= WPFLAG_SPAWN_NEUTRAL; }
			else if (c == 'v') { flags_from_argument |= WPFLAG_SPAWN_TEAM_RED; }
			else if (c == 'w') { flags_from_argument |= WPFLAG_SPAWN_TEAM_BLUE; }

			i++;
		}

		optional_s_argument = ConcatArgs(2);

		if (optional_s_argument && optional_s_argument[0])
		{
			optional_argument = atoi(optional_s_argument);
			WPFlagsModify(optional_argument, flags_from_argument);
		}
		else
		{
			trap->Print(
				S_COLOR_YELLOW
				"Waypoint index required.\n"
				"Syntax: bot_wp_switchflags <flags> <index>\n");
		}
		return 1;
	}

	// ------------------------------------------------------------
	// bot_wp_killoneways
	// ------------------------------------------------------------
	if (Q_stricmp(cmd, "bot_wp_killoneways") == 0)
	{
		for (i = 0; i < gWPNum; i++)
		{
			if (gWPArray[i] && gWPArray[i]->inuse)
			{
				if ((gWPArray[i]->flags & WPFLAG_ONEWAY_FWD) != 0)
				{
					gWPArray[i]->flags &= ~WPFLAG_ONEWAY_FWD;
				}
				if ((gWPArray[i]->flags & WPFLAG_ONEWAY_BACK) != 0)
				{
					gWPArray[i]->flags &= ~WPFLAG_ONEWAY_BACK;
				}
			}
		}
		return 1;
	}

	// ------------------------------------------------------------
	// bot_wp_save
	// ------------------------------------------------------------
	if (Q_stricmp(cmd, "bot_wp_save") == 0)
	{
		gDeactivated = 0;
		trap->Cvar_Register(&mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM);
		SavePathData(mapname.string);
		return 1;
	}

	// SJE: bot_wp_autogrid [spacing] [force] (AG_AutoGrid)
	if (Q_stricmp(cmd, "bot_wp_autogrid") == 0)
	{
		char arg[MAX_STRING_CHARS] = { 0 };
		trap->Argv(1, arg, sizeof arg);
		const float spacing = (float)atof(arg);
		trap->Argv(2, arg, sizeof arg);
		AG_AutoGrid(pl, spacing, !Q_stricmp(arg, "force") ? qtrue : qfalse);
		return 1;
	}

	return 0;
}