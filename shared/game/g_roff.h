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

#pragma once

#include "qcommon/q_shared.h"

// ROFF Defines
//-------------------
#ifdef SP_GAME
constexpr auto ROFF_VERSION = 1; // ver # for the (R)otation (O)bject (F)ile (F)ormat;
constexpr auto ROFF_VERSION2 = 2; // ver # for the (R)otation (O)bject (F)ile (F)ormat;
constexpr auto MAX_ROFFS = 128; // hard coded number of max roffs per level, sigh..;
constexpr auto ROFF_SAMPLE_RATE = 20; // 10hz;

// ROFF Header file definition
//-------------------------------
using roff_hdr_t = struct roff_hdr_s
{
#else
#define ROFF_VERSIONNEW		1	// ver # for the (R)otation (O)bject (F)ile (F)ormat
#define ROFF_VERSIONNEW2	2	// ver # for the (R)otation (O)bject (F)ile (F)ormat
#define MAX_ROFFSNEW		128	// hard coded number of max roffs per level, sigh..
#define ROFF_SAMPLE_RATENEW	20	// 10hz

#define ROFF_INFO_SIZENEW	30000		//max size for ROFF file.
#define MAXNOTETRACKSNEW	32			//max number of note tracks a ROFF keeps (2026-12-17: the notes are played now, as SP)
#define NOTETRACKSSIZENEW	100			//size of note tracks
#define MAXNUMDATANEW		500			//max number of data positions for ROFF.

// ROFF Header file definition
//-------------------------------
typedef struct roff_hdr_s
{
#endif
	char mHeader[4]; // should be "ROFF" (Rotation, Origin File Format)
	int mVersion;
	float mCount; // There isn't any reason for this to be anything other than an int, sigh...
	//
	//		Move - Rotate data follows....vec3_t delta_origin, vec3_t delta_rotation
	//
#ifdef SP_GAME
};

// ROFF move rotate data element
//--------------------------------
using move_rotate_t = struct move_rotate_s
{
	vec3_t origin_delta;
	vec3_t rotate_delta;
};

using roff_hdr2_t = struct roff_hdr2_s
//-------------------------------
{
#else
} roff_hdr_t;

// ROFF move rotate data element
//--------------------------------
typedef struct move_rotate_s
{
	vec3_t origin_delta;
	vec3_t rotate_delta;
} move_rotate_t;

typedef struct roff_hdr2_s
//-------------------------------
{
#endif
	char mHeader[4]; // should match roff_string defined above
	int mVersion; // version num, supported version defined above
	int mCount; // I think this is a float because of a limitation of the roff exporter
	int mFrameRate; // Frame rate the roff should be played at
	int mNumNotes; // number of notes (null terminated strings) after the roff data
#ifdef SP_GAME
};

using move_rotate2_t = struct move_rotate2_s
//-------------------------------
{
#else
} roff_hdr2_t;

typedef struct move_rotate2_s
//-------------------------------
{
#endif
	vec3_t origin_delta;
	vec3_t rotate_delta;
	int mStartNote, mNumNotes; // note track info
#ifdef SP_GAME
};

// a precached ROFF list
//-------------------------
using roff_list_t = struct roff_list_s
{
#else
} move_rotate2_t;

// a precached ROFF list
//-------------------------
typedef struct roff_list_s
{
#endif
	int type; // roff type number, 1-old, 2-new
	char* fileName; // roff filename
	int frames; // number of roff entries
#ifdef SP_GAME
	void* data; // delta move and rotate vector list
#else
	move_rotate2_t data[MAXNUMDATANEW]; // delta move and rotate vector list (it had MAXNOTETRACKSNEW, 8: every MP ROFF longer than 8 frames ran over its frame time, lerp and the next ROFFs, 2026-11-19)
	int NumData; //number of data positions we are currently using.
#endif
	int mFrameTime; // frame rate
	int mLerp; // Lerp rate (FPS)
	int mNumNoteTracks;
#ifdef SP_GAME
	char** mNoteTrackIndexes;
};
#else
	char mNoteTrackIndexes[MAXNOTETRACKSNEW][NOTETRACKSSIZENEW];
} roff_list_t;
#endif

extern roff_list_t roffs[];
extern int num_roffs;

// Function prototypes
//-------------------------
#ifdef SP_GAME
int G_LoadRoff(const char* fileName);
void G_Roff(gentity_t* ent);
#else
int G_LoadRoffs(const char* fileName);
#endif
//void    G_Roffs(gentity_t* ent);
void G_SaveCachedRoffs();
void G_LoadCachedRoffs();
