/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, OpenJK contributors

This file is part of the OpenJK source code.

OpenJK is free software; you can redistribute it and/or modify it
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

/*
-------------------------
Rail System - SP's (code/game/g_rail.cpp) in MP (2026-12-07, Missions: t1_rail)

The buildings and track supports that rush past the train in t1_rail: rail_mover brushes (not solid) are sent down a
rail_track (or a rail_lane of it) in random free columns, one row at a time; the woosh of each passing one is played
near the players that are outside. The scripts stop the centre track (SET_RAILCENTERTRACKLOCKED / UNLOCKED).
MP had no rail_* spawn functions: the 62 entities were removed and the level stood still.
As SP's, written in C; the woosh goes to the nearest player outside (MP: up to 4 in a mission).
-------------------------
*/
#include "g_local.h"

#define RAIL_MAX_TRACKS			4
#define RAIL_MAX_LANES			8
#define RAIL_MAX_MOVERS			150
#define RAIL_MAX_MOVERS_TRACK	80
#define RAIL_MAX_COLS			32
#define RAIL_MAX_ROWS			96
#define RAIL_MAX_ROW_HISTORY	10

#define WOOSH_ALL_RANGE			1500.0f
#define WOOSH_SUPPORT_RANGE		2500.0f
#define WOOSH_TUNNEL_RANGE		3000.0f

typedef struct railMover_s railMover_t;

typedef struct
{
	char name[MAX_QPATH];

	int row;
	int numMoversPerRow;

	int nextUpdateTime;
	int nextUpdateDelay;
	int startTime;

	int rows;
	int cols;

	qboolean vertical;
	qboolean negative;
	int hAxis;
	int wAxis;

	int speedGridCellsPerSecond;
	float speedUnitsPerMillisecond;
	int travelTimeMilliseconds;
	float travelDistanceUnits;
	vec3_t direction;
	vec3_t velocity;

	vec3_t mins;
	vec3_t maxs;

	vec3_t gridBottomLeftCorner;
	vec3_t gridCenter;
	float gridCellSize;

	qboolean centerLocked;

	railMover_t* cells[RAIL_MAX_COLS][RAIL_MAX_ROWS];
	railMover_t* movers[RAIL_MAX_MOVERS_TRACK];
	int numMovers;
	int testCols[RAIL_MAX_ROWS];
	int numTestCols;
} railTrack_t;

typedef struct
{
	char name[MAX_QPATH];
	char nameTrack[MAX_QPATH];
	vec3_t mins;
	vec3_t maxs;
	int startTime;

	railTrack_t* track;
	int minCol;
	int maxCol;
} railLane_t;

struct railMover_s
{
	gentity_t* ent;
	qboolean center;
	vec3_t originOffset;
	qboolean soundPlayed;

	railTrack_t* track;
	railLane_t* lane;
	int cols;
	int rows;
};

static railTrack_t railTracks[RAIL_MAX_TRACKS];
static int numRailTracks;
static railLane_t railLanes[RAIL_MAX_LANES];
static int numRailLanes;
static railMover_t railMovers[RAIL_MAX_MOVERS];
static int numRailMovers;
static qboolean railSystemActive;

#define WOOSH_MAX 20
typedef struct
{
	int sounds[WOOSH_MAX];
	int num;
} wooshList_t;
static wooshList_t wooshSml, wooshMed, wooshLar, wooshSup, wooshTun; // small / medium / large building, support, tunnel

// ---------------------------------------------------------------- grid
static void Rail_SnapFloatToGrid(const railTrack_t* track, float* f)
{
	const int cell = (int)track->gridCellSize > 0 ? (int)track->gridCellSize : 1;
	float v = (float)(int)*f;
	const qboolean neg = v < 0 ? qtrue : qfalse;

	if (neg)
	{
		v *= -1; // temporarily positive
	}
	int offset = (int)v % cell;
	const int offsetAbs = abs(offset);
	if (offsetAbs > track->gridCellSize / 2)
	{
		offset = (int)((track->gridCellSize - offsetAbs) * -1);
	}
	v -= offset;
	if (neg)
	{
		v *= -1;
	}
	*f = (float)(int)v;
}

static void Rail_SnapVectorToGrid(const railTrack_t* track, vec3_t v)
{
	Rail_SnapFloatToGrid(track, &v[0]);
	Rail_SnapFloatToGrid(track, &v[1]);
}

// ---------------------------------------------------------------- rail_track
static void Rail_TrackSetup(railTrack_t* track, const gentity_t* ent)
{
	memset(track, 0, sizeof * track);
	Q_strncpyz(track->name, ent->targetname ? ent->targetname : "", sizeof track->name);
	track->speedGridCellsPerSecond = (int)ent->speed;
	track->numMoversPerRow = ent->count;
	VectorCopy(ent->r.mins, track->mins);
	VectorCopy(ent->r.maxs, track->maxs);
	track->startTime = ent->delay + level.time;
	track->gridCellSize = ent->radius != 0.0f ? ent->radius : 1.0f;
	track->vertical = ent->s.angles[1] == 90.0f || ent->s.angles[1] == 270.0f ? qtrue : qfalse;
	track->negative = ent->s.angles[1] == 180.0f || ent->s.angles[1] == 270.0f ? qtrue : qfalse; // from maxs to mins
	track->wAxis = track->vertical ? 0 : 1;
	track->hAxis = track->vertical ? 1 : 0;
	track->travelDistanceUnits = ent->r.maxs[track->hAxis] - ent->r.mins[track->hAxis];

	Rail_SnapVectorToGrid(track, track->mins);
	Rail_SnapVectorToGrid(track, track->maxs);

	// rows and columns
	track->rows = (int)((track->maxs[track->hAxis] - track->mins[track->hAxis]) / track->gridCellSize);
	track->cols = (int)((track->maxs[track->wAxis] - track->mins[track->wAxis]) / track->gridCellSize);

	// grid centre
	VectorAdd(track->mins, track->maxs, track->gridCenter);
	VectorScale(track->gridCenter, 0.5f, track->gridCenter);
	Rail_SnapVectorToGrid(track, track->gridCenter);

	// speed and velocity
	if (track->speedGridCellsPerSecond < 1)
	{
		track->speedGridCellsPerSecond = 1;
	}
	track->speedUnitsPerMillisecond = track->speedGridCellsPerSecond * track->gridCellSize / 1000.0f;
	track->travelTimeMilliseconds = (int)(track->travelDistanceUnits / track->speedUnitsPerMillisecond);

	AngleVectors(ent->s.angles, track->direction, NULL, NULL);
	VectorNormalize(track->direction);
	VectorScale(track->direction, track->speedGridCellsPerSecond * track->gridCellSize, track->velocity);

	track->nextUpdateDelay = (int)(1000.0f / (float)track->speedGridCellsPerSecond);

	// bottom left corner
	VectorCopy(ent->r.mins, track->gridBottomLeftCorner);
	if (ent->s.angles[1] == 180.0f)
	{
		track->gridBottomLeftCorner[0] = track->maxs[0];
	}
	else if (ent->s.angles[1] == 270.0f)
	{
		track->gridBottomLeftCorner[1] = track->maxs[1];
	}
	Rail_SnapVectorToGrid(track, track->gridBottomLeftCorner);

	if (!track->numMoversPerRow)
	{
		track->numMoversPerRow = 3;
	}

	// safe clamp of rows and columns
	if (track->rows > RAIL_MAX_ROWS - 1)
	{
		track->rows = RAIL_MAX_ROWS - 1;
	}
	if (track->cols > RAIL_MAX_COLS - 1)
	{
		track->cols = RAIL_MAX_COLS - 1;
	}
	if (track->rows < 1)
	{
		track->rows = 1;
	}
	if (track->cols < 1)
	{
		track->cols = 1;
	}
}

/*QUAKED rail_track (0 .5 .8) ? x x x x x x x x
A rail track determines what location and direction rail_mover entities go.  Don't bother with any origin brushes.  Make sure to set:

"radius"     Number of units to break down into grid size
"speed"      Number of grid sized units per second rail_movers will go at
"angle"      The direction rail_movers will go
"count"		 The number of mover ents the track will try to add per row
"delay"		 How long the ent will wait from the start of the level before placing movers
*/
void SP_rail_track(gentity_t* ent)
{
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);
	G_SpawnInt("delay", "0", &ent->delay);
	if (numRailTracks < RAIL_MAX_TRACKS)
	{
		Rail_TrackSetup(&railTracks[numRailTracks++], ent);
		railSystemActive = qtrue;
	}
	else
	{
		Com_Printf(S_COLOR_YELLOW "rail_track: more than %d tracks, %s left out\n", RAIL_MAX_TRACKS, ent->targetname ? ent->targetname : "");
	}
	G_FreeEntity(ent);
}

// ---------------------------------------------------------------- rail_lane
/*QUAKED rail_lane (0 .5 .8) ? x x x x x x x x
Use rail lanes to split up tracks.  Just target it to a track that you want to break up into pieces

"delay"		 How long the ent will wait from the start of the level before placing movers
*/
void SP_rail_lane(gentity_t* ent)
{
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);
	G_SpawnInt("delay", "0", &ent->delay);
	if (numRailLanes < RAIL_MAX_LANES)
	{
		railLane_t* lane = &railLanes[numRailLanes++];
		memset(lane, 0, sizeof * lane);
		Q_strncpyz(lane->name, ent->targetname ? ent->targetname : "", sizeof lane->name);
		Q_strncpyz(lane->nameTrack, ent->target ? ent->target : "", sizeof lane->nameTrack);
		VectorCopy(ent->r.mins, lane->mins);
		VectorCopy(ent->r.maxs, lane->maxs);
		lane->startTime = ent->delay + level.time;
	}
	G_FreeEntity(ent);
}

// hooks the lane up with its track
static void Rail_LaneInitialize(railLane_t* lane)
{
	lane->track = NULL;
	lane->minCol = 0;
	lane->maxCol = 0;

	for (int i = 0; i < numRailTracks; i++)
	{
		if (!Q_stricmp(railTracks[i].name, lane->nameTrack))
		{
			railTrack_t* track = &railTracks[i];
			lane->track = track;
			Rail_SnapVectorToGrid(track, lane->mins);
			Rail_SnapVectorToGrid(track, lane->maxs);
			lane->minCol = (int)((lane->mins[track->wAxis] - track->mins[track->wAxis]) / track->gridCellSize);
			lane->maxCol = (int)((lane->maxs[track->wAxis] - track->mins[track->wAxis] - track->gridCellSize / 2.0f)
				/ track->gridCellSize);
			break;
		}
	}
}

// ---------------------------------------------------------------- rail_mover
/*QUAKED rail_mover (0 .5 .8) ? CENTER x x x x x x x
Rail Mover will go along the track and lane of your choice.  Just target it to either a track or a lane.  Don't bother with any origin brushes.

CENTER       Will force this mover to attempt to center in the track or lane

"target"     The track or lane you want this entity to move through
"model"      A model you wish to use, not necessary - can be just a brush
"angle"      Random angle rotation allowable on this thing
*/
void SP_rail_mover(gentity_t* ent)
{
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);
	if (numRailMovers >= RAIL_MAX_MOVERS)
	{
		G_FreeEntity(ent);
		return;
	}
	railMover_t* mover = &railMovers[numRailMovers++];
	memset(mover, 0, sizeof * mover);
	mover->ent = ent;
	mover->center = ent->spawnflags & 1 ? qtrue : qfalse;
	VectorAdd(ent->r.mins, ent->r.maxs, mover->originOffset);
	VectorScale(mover->originOffset, 0.5f, mover->originOffset);
	mover->originOffset[2] = 0;

	ent->reached = NULL;
	ent->moverState = MOVER_POS1;
	ent->r.svFlags = SVF_USE_CURRENT_ORIGIN | SVF_NOCLIENT; // (MP: not in the snapshots until its first trip)
	ent->s.eType = ET_MOVER;
	ent->s.eFlags |= EF_NODRAW;
	ent->r.contents = 0;
	ent->clipmask = 0;

	ent->s.pos.trType = TR_STATIONARY;
	ent->s.pos.trDuration = 0;
	ent->s.pos.trTime = 0;

	VectorCopy(ent->pos1, ent->r.currentOrigin);
	VectorCopy(ent->pos1, ent->s.pos.trBase);

	trap->LinkEntity((sharedEntity_t*)ent);
}

static qboolean Rail_MoverActive(const railMover_t* mover)
{
	return level.time < mover->ent->s.pos.trDuration + mover->ent->s.pos.trTime ? qtrue : qfalse;
}

// hooks the mover up with its track (and lane)
static void Rail_MoverInitialize(railMover_t* mover)
{
	const char* target = mover->ent->target ? mover->ent->target : "";
	railTrack_t* track = NULL;

	mover->track = NULL;
	mover->lane = NULL;
	mover->cols = 0;
	mover->rows = 0;

	for (int i = 0; i < numRailTracks; i++)
	{
		if (!Q_stricmp(railTracks[i].name, target))
		{
			track = &railTracks[i];
			break;
		}
	}
	if (!track)
	{
		for (int i = 0; i < numRailLanes; i++)
		{
			if (!Q_stricmp(railLanes[i].name, target))
			{
				mover->lane = &railLanes[i];
				track = mover->lane->track;
				break;
			}
		}
	}
	if (!track || track->numMovers >= RAIL_MAX_MOVERS_TRACK)
	{
		return;
	}
	mover->track = track;
	track->movers[track->numMovers++] = mover;
	mover->cols = (int)((mover->ent->r.maxs[track->wAxis] - mover->ent->r.mins[track->wAxis]) / track->gridCellSize) + 1;
	mover->rows = (int)((mover->ent->r.maxs[track->hAxis] - mover->ent->r.mins[track->hAxis]) / track->gridCellSize) + 1;

	// make sure the mover fits in the track and lane
	if (mover->rows > track->rows)
	{
		mover->rows = track->rows;
	}
	if (mover->cols > track->cols)
	{
		mover->cols = track->cols;
	}
	if (mover->lane && mover->cols > mover->lane->maxCol - mover->lane->minCol + 1)
	{
		mover->cols = mover->lane->maxCol - mover->lane->minCol + 1;
	}
}

// ---------------------------------------------------------------- the system
// G_InitGame, before the entities spawn
void Rail_Reset(void)
{
	railSystemActive = qfalse;
	numRailTracks = 0;
	numRailLanes = 0;
	numRailMovers = 0;
	memset(&wooshSml, 0, sizeof wooshSml);
	memset(&wooshMed, 0, sizeof wooshMed);
	memset(&wooshLar, 0, sizeof wooshLar);
	memset(&wooshSup, 0, sizeof wooshSup);
	memset(&wooshTun, 0, sizeof wooshTun);
}

static void Rail_AddWoosh(wooshList_t* list, const char* name)
{
	if (list->num < WOOSH_MAX)
	{
		list->sounds[list->num++] = G_SoundIndex(name);
	}
}

// G_InitGame, after the entities spawned
void Rail_Initialize(void)
{
	for (int i = 0; i < numRailLanes; i++)
	{
		Rail_LaneInitialize(&railLanes[i]);
	}
	for (int i = 0; i < numRailMovers; i++)
	{
		Rail_MoverInitialize(&railMovers[i]);
	}

	// precache all the woosh sounds
	if (numRailMovers)
	{
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh1");
		Rail_AddWoosh(&wooshSml, "sound/effects/woosh2");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh3");
		Rail_AddWoosh(&wooshSml, "sound/effects/woosh4");
		Rail_AddWoosh(&wooshLar, "sound/effects/woosh5");
		Rail_AddWoosh(&wooshSml, "sound/effects/woosh6");
		Rail_AddWoosh(&wooshSup, "sound/effects/woosh7");
		Rail_AddWoosh(&wooshSup, "sound/effects/woosh8");
		Rail_AddWoosh(&wooshSup, "sound/effects/woosh9");
		Rail_AddWoosh(&wooshLar, "sound/effects/woosh10");
		Rail_AddWoosh(&wooshLar, "sound/effects/woosh11");
		Rail_AddWoosh(&wooshLar, "sound/effects/woosh12");
		Rail_AddWoosh(&wooshSml, "sound/effects/woosh13");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh14");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh15");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh16");
		Rail_AddWoosh(&wooshSml, "sound/effects/woosh17");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh18");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh19");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh20");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh21");
		Rail_AddWoosh(&wooshLar, "sound/effects/woosh22");
		Rail_AddWoosh(&wooshLar, "sound/effects/woosh23");
		Rail_AddWoosh(&wooshSup, "sound/effects/woosh24");
		Rail_AddWoosh(&wooshSup, "sound/effects/woosh25");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh26");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh27");
		Rail_AddWoosh(&wooshMed, "sound/effects/woosh28");
		Rail_AddWoosh(&wooshLar, "sound/effects/woosh29");
		Rail_AddWoosh(&wooshTun, "sound/effects/whoosh_tunnel");
	}
}

static qboolean Rail_TestMoverInCells(const railTrack_t* track, const railMover_t* mover, const int atCol)
{
	for (int moverCol = 0; moverCol < mover->cols; moverCol++)
	{
		const int col = atCol + moverCol;
		if (col < 0 || col >= RAIL_MAX_COLS || track->cells[col][track->row] != NULL)
		{
			return qfalse;
		}
	}
	return qtrue;
}

static void Rail_InsertMoverInCells(railTrack_t* track, railMover_t* mover, const int atCol)
{
	for (int moverCol = 0; moverCol < mover->cols; moverCol++)
	{
		const int col = atCol + moverCol;
		if (col < 0 || col >= RAIL_MAX_COLS)
		{
			continue;
		}
		for (int moverRow = 0; moverRow < mover->rows; moverRow++)
		{
			int row = track->row + moverRow;
			if (row >= track->rows)
			{
				row -= track->rows;
			}
			if (row >= 0 && row < RAIL_MAX_ROWS)
			{
				track->cells[col][row] = mover;
			}
		}
	}
}

static void Rail_TrackUpdate(railTrack_t* track)
{
	track->nextUpdateTime = level.time + track->nextUpdateDelay;

	for (int attempt = 0; attempt < track->numMoversPerRow; attempt++)
	{
		// randomly select a mover and test to see if it is active
		railMover_t* mover = track->movers[Q_irand(0, track->numMovers - 1)];
		int startCol, stopCol;

		if (Rail_MoverActive(mover))
		{
			continue;
		}
		// don't spawn until the start time has expired
		if (level.time < (mover->lane ? mover->lane->startTime : track->startTime))
		{
			continue;
		}
		// centre locked: no centre track movers
		if (mover->center && track->centerLocked)
		{
			continue;
		}

		// restricted to a lane, or anywhere on the track
		if (mover->lane)
		{
			startCol = mover->lane->minCol;
			stopCol = mover->lane->maxCol + 1;
		}
		else
		{
			startCol = 0;
			stopCol = track->cols;
		}
		stopCol -= mover->cols - 1;

		// too big for the lane: next attempt
		if (stopCol <= startCol)
		{
			continue;
		}

		// forced to the centre
		if (mover->center && stopCol != startCol + 1)
		{
			startCol = track->cols / 2 - mover->cols / 2;
			stopCol = startCol + 1;
		}

		// the columns to test
		track->numTestCols = 0;
		for (int i = startCol; i < stopCol && track->numTestCols < RAIL_MAX_ROWS; i++)
		{
			track->testCols[track->numTestCols++] = i;
		}

		// try them in random order until the building fits
		while (track->numTestCols > 0)
		{
			const int testColIndex = Q_irand(0, track->numTestCols - 1);
			const int atCol = track->testCols[testColIndex];
			track->testCols[testColIndex] = track->testCols[--track->numTestCols];

			if (Rail_TestMoverInCells(track, mover, atCol))
			{
				vec3_t startPos;

				Rail_InsertMoverInCells(track, mover, atCol);

				// the mover entity into position, linked and sent off
				VectorCopy(track->gridBottomLeftCorner, startPos);
				startPos[track->wAxis] += atCol * track->gridCellSize + mover->cols / 2.0f * track->gridCellSize;
				startPos[track->hAxis] += mover->rows / 2.0f * track->gridCellSize * (track->negative ? 1 : -1);
				startPos[2] = 0;

				// centred: exactly on the width axis
				if (mover->center)
				{
					startPos[track->wAxis] = track->gridCenter[track->wAxis];
					const float deltaOffset = track->gridCenter[track->wAxis] - mover->originOffset[track->wAxis];
					if (deltaOffset < track->gridCellSize * 0.5f)
					{
						startPos[track->wAxis] -= deltaOffset;
					}
				}

				VectorSubtract(startPos, mover->originOffset, startPos);
				G_SetOrigin(mover->ent, startPos);

				// start it moving
				VectorCopy(startPos, mover->ent->s.pos.trBase);
				VectorCopy(track->velocity, mover->ent->s.pos.trDelta);
				mover->ent->s.pos.trTime = level.time;
				mover->ent->s.pos.trDuration = track->travelTimeMilliseconds + track->nextUpdateDelay * mover->rows;
				mover->ent->s.pos.trType = TR_LINEAR_STOP;
				mover->ent->s.eFlags &= ~EF_NODRAW;
				mover->ent->r.svFlags &= ~SVF_NOCLIENT;
				trap->LinkEntity((sharedEntity_t*)mover->ent);

				mover->soundPlayed = qfalse;
				break;
			}
		}
	}

	// the next row
	track->row++;
	if (track->row >= track->rows)
	{
		track->row = 0;
	}

	// erase the oldest row
	int eraseRow = track->row - RAIL_MAX_ROW_HISTORY;
	if (eraseRow < 0)
	{
		eraseRow += track->rows;
	}
	if (eraseRow >= 0 && eraseRow < RAIL_MAX_ROWS)
	{
		for (int col = 0; col < track->cols && col < RAIL_MAX_COLS; col++)
		{
			track->cells[col][eraseRow] = NULL;
		}
	}
}

// a player under the open sky (SP: gi.WE_IsOutside; MP's game has no weather zones, so a trace up to the sky)
static qboolean Rail_PlayerOutside(const gentity_t* player)
{
	trace_t tr;
	vec3_t end;

	VectorCopy(player->r.currentOrigin, end);
	end[2] += 8192.0f;
	trap->Trace(&tr, player->r.currentOrigin, NULL, NULL, end, player->s.number, MASK_SOLID, qfalse, 0, 0);
	return tr.fraction >= 1.0f || tr.surfaceFlags & SURF_SKY ? qtrue : qfalse;
}

static int Rail_PickWoosh(const wooshList_t* list)
{
	return list->num ? list->sounds[Q_irand(0, list->num - 1)] : 0;
}

// G_RunFrame
void Rail_Update(void)
{
	gentity_t* outside[MAX_CLIENTS] = { 0 };
	int numOutside = 0;

	if (!railSystemActive)
	{
		return;
	}
	for (int i = 0; i < numRailTracks; i++)
	{
		if (level.time > railTracks[i].nextUpdateTime && railTracks[i].numMovers > 0)
		{
			Rail_TrackUpdate(&railTracks[i]);
		}
	}

	// the players that are outside
	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* player = &g_entities[i];
		if (player->inuse && player->client && player->client->pers.connected == CON_CONNECTED
			&& player->client->sess.sessionTeam != TEAM_SPECTATOR && player->health > 0 && Rail_PlayerOutside(player))
		{
			outside[numOutside++] = player;
		}
	}
	if (!numOutside)
	{
		return;
	}

	for (int i = 0; i < numRailMovers; i++)
	{
		railMover_t* mover = &railMovers[i];
		vec3_t moverOrigin, playerToMover, wooshSoundPos;
		gentity_t* player = NULL;
		float playerToMoverDistance = 0.0f;
		int wooshSound = 0;

		// active, and the sound not played on it yet?
		if (!mover->track || mover->soundPlayed || !Rail_MoverActive(mover))
		{
			continue;
		}

		// the nearest player outside
		VectorAdd(mover->ent->r.currentOrigin, mover->originOffset, moverOrigin);
		for (int p = 0; p < numOutside; p++)
		{
			vec3_t d;
			VectorSubtract(moverOrigin, outside[p]->r.currentOrigin, d);
			d[2] = 0.0f;
			const float dist = VectorLength(d);
			if (!player || dist < playerToMoverDistance)
			{
				player = outside[p];
				playerToMoverDistance = dist;
				VectorCopy(d, playerToMover);
			}
		}
		VectorNormalize(playerToMover);

		// close enough?
		if (!((mover->lane || !mover->center) // not the centre track
			&& playerToMoverDistance < WOOSH_ALL_RANGE // and close enough
			&& DotProduct(playerToMover, mover->track->direction) > -0.45f // and on the side
			|| !mover->lane && mover->center // the centre track
			&& (playerToMoverDistance < WOOSH_SUPPORT_RANGE // and close enough for a support
				|| playerToMoverDistance < WOOSH_TUNNEL_RANGE && mover->rows > 10)))
		{
			continue;
		}
		mover->soundPlayed = qtrue;

		if (mover->center && !mover->lane)
		{
			// the centred ones play right on the player's head, full volume: the tunnel or a support
			VectorCopy(player->r.currentOrigin, wooshSoundPos);
			wooshSoundPos[2] += 50;
			wooshSound = mover->rows > 10 ? Rail_PickWoosh(&wooshTun) : Rail_PickWoosh(&wooshSup);
		}
		else
		{
			// all others at a fraction of their range (by the square of the distance)
			float fraction = playerToMoverDistance / WOOSH_ALL_RANGE;
			fraction *= fraction;
			fraction *= 0.6f;
			VectorMA(player->r.currentOrigin, playerToMoverDistance * fraction, playerToMover, wooshSoundPos);
			wooshSound = mover->rows > 4 ? Rail_PickWoosh(&wooshLar)
				: mover->rows > 2 ? Rail_PickWoosh(&wooshMed) : Rail_PickWoosh(&wooshSml);
		}
		if (wooshSound)
		{
			G_SoundAtLoc(wooshSoundPos, CHAN_AUTO, wooshSound);
		}
	}
}

// SET_RAILCENTERTRACKLOCKED / UNLOCKED
void Rail_LockCenterOfTrack(const char* trackName)
{
	for (int i = 0; i < numRailTracks; i++)
	{
		if (!Q_stricmp(railTracks[i].name, trackName))
		{
			railTracks[i].centerLocked = qtrue;
			return;
		}
	}
}

void Rail_UnLockCenterOfTrack(const char* trackName)
{
	for (int i = 0; i < numRailTracks; i++)
	{
		if (!Q_stricmp(railTracks[i].name, trackName))
		{
			railTracks[i].centerLocked = qfalse;
			return;
		}
	}
}