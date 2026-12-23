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

#include "game/g_local.h"
#include "game/g_roff.h"

#ifdef SP_GAME
#include "game/Q3_Interface.h"
#include "cgame/cg_local.h"
#include "game/g_functions.h"
#include "qcommon/ojk_saved_game_helper.h"

// The list of precached ROFFs
roff_list_t roffs[MAX_ROFFS];
#else
roff_list_t roffs[MAX_ROFFSNEW];
#endif
int num_roffs = 0;

qboolean g_bCollidableRoffs = qfalse;

extern void Q3_TaskIDComplete(gentity_t* ent, taskID_t taskType);
#ifndef SP_GAME
extern void TieBomberThink(gentity_t* self);

void G_Roffs(gentity_t* ent);
#endif

// a ROFF's note at its frame (as SP g_roff.cpp): effect, sound, USE (a script), loop rof / loop sfx
static void G_RoffNotetrackCallback(gentity_t* ent, const char* notetrack)
{
#ifdef SP_GAME
	int i = 0, r = 0, r2 = 0, objectID = 0;
	char type[256]{};
	char argument[512]{};
	char addlArg[512]{};
	char errMsg[256] = {};
	char teststr[256]{};
#else
	int i = 0, r = 0;
	char type[256] = { 0 };
	char argument[512] = { 0 };
	char addlArg[512] = { 0 };
	char errMsg[256] = { 0 };
#endif
	int addlArgs = 0;

	if (!ent || !notetrack)
	{
		return;
	}

	//////////////////////////////////////////////////////////////////////////////////////////////////////////
	//Supported notetrack types:	effect, sound, USE, loop
	//
	//General notetrack format:		<type> <argument> [additionalArguments]
	//Note: <> denote required argument, [] denote optional argument, | denotes argument choices
	//
	//Examples:
	//effect notetrack format:		effect <relative_effectfilepath.efx> [originOffset] [rotationOffset]
	//					notetrack = "effect effects/explosion1.efx 0+0+64 0-0-1";
	//'effect' notes:
	//		(1) the '+' and '-' are delimiters and not positive/negative signs; e.g., negative origin offset would be: -10+-20+-10
	//		(2) angles are expected to be from 0 to 360, i.e., no negative angles.
	//		(3) optional additional argument for rotationOffset requires the originOffset preceding it.
	//
	//
	//sound notetrack format:		sound <relative_soundfilepath.ext>
	//					notetrack =	"sound sound/vehicles/tie/flyby2.mp3";
	//'sound' notes:
	//		(1) supported sound file formats are: .mp3, .wav
	//
	//
	//USE notetrack format:			USE <relative_scriptfilepath_noExt>
	//					notetrack = "USE shuttlemap/shuttletakeoff";
	//
	//
	//loop notetrack format:		loop <rof> < absolute | relative >
	//								loop <sfx> < relative_soundfilepath.ext | kill >
	//					notetrack = "loop rof absolute";
	//					notetrack = "loop rof relative";
	//					notetrack = "loop sfx sound/vehicles/tie/loop.wav";
	//					notetrack = "loop sfx kill";
	//'loop rof' notes:
	//		(1) absolute ==> reset rof to original delta position/rotation world location before looping.
	//		(2) relative ==> reset rof to original delta position/rotation at current location before looping.
	//'loop sfx' notes:
	//		(1) adds a sound to be looped which gets assigned to the entitystate's loopSound parameter.
	//		(2) addlArg 'kill' -- kills the looping sound by setting entitystate's loopSound equal to zero.
	//
	//////////////////////////////////////////////////////////////////////////////////////////////////////////

	while (notetrack[i] && notetrack[i] != ' ')
	{
		type[i] = notetrack[i];
		i++;
	}

	type[i] = '\0';

	if (notetrack[i] != ' ')
	{
		//didn't pass in a valid notetrack type, or forgot the argument for it
		return;
	}

	i++;

	while (notetrack[i] && notetrack[i] != ' ')
	{
		if (notetrack[i] != '\n' && notetrack[i] != '\r')
		{
			//don't read line ends for an argument
			argument[r] = notetrack[i];
			r++;
		}
		i++;
	}
	argument[r] = '\0';

	if (!r)
	{
		return;
	}

	if (notetrack[i] == ' ')
	{
		//additional arguments...
		addlArgs = 1;

		i++;
		r = 0;
		while (notetrack[i])
		{
			addlArg[r] = notetrack[i];
			r++;
			i++;
		}
		addlArg[r] = '\0';
	}

	if (strcmp(type, "effect") == 0)
	{
		vec3_t parsedOffset = { 0 };
#ifdef SP_GAME
		char t[64]{};
		int posoffset_gathered = 0;
#else
		char teststr[256] = { 0 };
		char t[64] = { 0 };
		int posoffset_gathered = 0;
		int r2 = 0;
#endif
		if (!addlArgs)
		{
			VectorClear(parsedOffset);
			goto defaultoffsetposition;
		}

		i = 0;

		while (posoffset_gathered < 3)
		{
			r = 0;
			while (addlArg[i] && addlArg[i] != '+' && addlArg[i] != ' ')
			{
				t[r] = addlArg[i];
				r++;
				i++;
			}
			t[r] = '\0';
			i++;
			if (!r)
			{
				//failure...
				VectorClear(parsedOffset);
				i = 0;
				goto defaultoffsetposition;
			}
			parsedOffset[posoffset_gathered] = atof(t);
			posoffset_gathered++;
		}

		if (posoffset_gathered < 3)
		{
			sprintf(errMsg, "Offset position argument for 'effect' type is invalid.");
			goto functionend;
		}

		i--;

		if (addlArg[i] != ' ')
		{
			addlArgs = 0;
		}

	defaultoffsetposition:

		r = 0;
		if (argument[r] == '/')
		{
			r++;
		}
		while (argument[r] && argument[r] != '/')
		{
			teststr[r2] = argument[r];
			r2++;
			r++;
		}
		teststr[r2] = '\0';

		if (r2 && strstr(teststr, "effects"))
		{
			//get rid of the leading "effects" since it's auto-inserted
			r++;
			r2 = 0;

			while (argument[r])
			{
				teststr[r2] = argument[r];
				r2++;
				r++;
			}
			teststr[r2] = '\0';

			strcpy(argument, teststr);
		}

#ifdef SP_GAME
		objectID = G_EffectIndex(argument);
#else
		const int objectID = G_EffectIndex(argument);
#endif

		if (objectID)
		{
			vec3_t up = { 0 };
			vec3_t right = { 0 };
			vec3_t forward = { 0 };
			vec3_t useOrigin = { 0 };
			vec3_t useAngles = { 0 };
			if (addlArgs)
			{
#ifdef SP_GAME
				vec3_t parsedAngles{};
#else
				vec3_t parsedAngles = { 0 };
#endif
				int angles_gathered = 0;
				//if there is an additional argument for an effect it is expected to be XANGLE-YANGLE-ZANGLE
				i++;
				while (angles_gathered < 3)
				{
					r = 0;
					while (addlArg[i] && addlArg[i] != '-')
					{
						t[r] = addlArg[i];
						r++;
						i++;
					}
					t[r] = '\0';
					i++;

					if (!r)
					{
						//failed to get a new part of the vector
						angles_gathered = 0;
						break;
					}

					parsedAngles[angles_gathered] = atof(t);
					angles_gathered++;
				}

				if (angles_gathered)
				{
					VectorCopy(parsedAngles, useAngles);
				}
				else
				{
					//failed to parse angles from the extra argument provided...
					VectorCopy(ent->s.apos.trBase, useAngles);
				}
			}
			else
			{
				//if no constant angles, play in direction entity is facing
				VectorCopy(ent->s.apos.trBase, useAngles);
			}

			AngleVectors(useAngles, forward, right, up);

			VectorCopy(ent->s.pos.trBase, useOrigin);

			//forward
			useOrigin[0] += forward[0] * parsedOffset[0];
			useOrigin[1] += forward[1] * parsedOffset[0];
			useOrigin[2] += forward[2] * parsedOffset[0];

			//right
			useOrigin[0] += right[0] * parsedOffset[1];
			useOrigin[1] += right[1] * parsedOffset[1];
			useOrigin[2] += right[2] * parsedOffset[1];

			//up
			useOrigin[0] += up[0] * parsedOffset[2];
			useOrigin[1] += up[1] * parsedOffset[2];
			useOrigin[2] += up[2] * parsedOffset[2];

#ifdef SP_GAME
			if (g_developer->integer)
			{
				Com_Printf(S_COLOR_GREEN "NoteTrack:  \"%s\"\n", notetrack);
			}
#endif

			G_PlayEffect(objectID, useOrigin, useAngles);
		}
	}
	else if (strcmp(type, "sound") == 0)
	{
#ifdef SP_GAME
		if (g_developer->integer)
		{
			Com_Printf(S_COLOR_GREEN "NoteTrack:  \"%s\"\n", notetrack);
		}

		//check for eType and play the sound
		if (ent->s.eType == ET_MOVER)
		{
			objectID = cgi_S_RegisterSound(argument);
			cgi_S_StartSound(ent->s.pos.trBase, ent->s.number, CHAN_BODY, objectID);
		}
		else
		{
			G_SoundOnEnt(ent, CHAN_BODY, argument);
		}
	}
	else if (strcmp(type, "USE") == 0)
	{
		//try to cache the script
		Quake3Game()->PrecacheScript(argument);

		if (g_developer->integer)
		{
			Com_Printf(S_COLOR_GREEN "NoteTrack:  \"%s\"\n", notetrack);
		}

		//run the IBI script
		Quake3Game()->RunScript(ent, argument);
#else
		// (2026-12-17, as SP) e.g. "sound sound/vehicles/tie/flyby2.mp3"
		G_Sound(ent, CHAN_BODY, G_SoundIndex(argument));
	}
	else if (strcmp(type, "USE") == 0)
	{
		// (as SP) run a script, e.g. "USE shuttlemap/shuttletakeoff" (the game's script folder, G_ScriptFileName)
		trap->ICARUS_RunScript((sharedEntity_t*)ent, G_ScriptFileName(argument));
#endif
	}
	else if (strcmp(type, "loop") == 0)
	{
		if (strcmp(argument, "rof") == 0)
		{
			if (strcmp(addlArg, "absolute") == 0)
			{
				VectorClear(ent->pos1);
				VectorClear(ent->pos2);
				VectorClear(ent->SHR_currentOrigin);
				VectorClear(ent->SHR_currentAngles);
				VectorClear(ent->s.pos.trBase);
				VectorClear(ent->s.apos.trBase);
				VectorClear(ent->s.origin2);
				VectorClear(ent->s.angles2);
			}
			else if (strcmp(addlArg, "relative") == 0)
			{
				VectorCopy(ent->s.origin2, ent->s.pos.trBase);
				VectorCopy(ent->s.origin2, ent->SHR_currentOrigin);
				VectorCopy(ent->s.angles2, ent->s.apos.trBase);
				VectorCopy(ent->s.angles2, ent->SHR_currentAngles);
			}
			else
			{
#ifdef SP_GAME
				sprintf(errMsg, "Invalid additional argument <%s> for type 'loop rof'", addlArg);
				goto functionend;
			}

			// Start the ROFF from the beginning
			ent->roff_ctr = 0;

			// Let the ROFF playing start
			ent->next_roff_time = level.time;

			//Re-link entity
			gi.linkentity(ent);

			if (g_developer->integer)
			{
				Com_Printf(S_COLOR_GREEN "NoteTrack:  \"%s\"\n", notetrack);
			}

			// Re-apply the ROFF
			G_Roff(ent);
		}
		else if (strcmp(argument, "sfx") == 0)
		{
			//check additional argument for relative sound path
			r = 0;
			r2 = 0;

			if (addlArg[r] == '/')
			{
				r++;
			}
			while (addlArg[r] && addlArg[r] != '/')
			{
				teststr[r2] = addlArg[r];
				r2++;
				r++;
			}
			teststr[r2] = '\0';

			if (r2 && strstr(teststr, "kill"))
			{
				// kill the looping sound
				ent->s.loopSound = 0;
				if (g_developer->integer)
				{
					Com_Printf(S_COLOR_GREEN "NoteTrack:  \"%s\"\n", notetrack);
				}
			}
			else if (r2 && strstr(teststr, "sound"))
			{
				// OK... we should have a relative sound path
				//try to register the sound and add it to the entitystate loopSound parameter
				if (ent->s.eType == ET_MOVER)
				{
					objectID = cgi_S_RegisterSound(addlArg);
					if (objectID)
					{
						ent->s.loopSound = objectID;
						if (g_developer->integer)
						{
							Com_Printf(S_COLOR_GREEN "NoteTrack:  \"%s\"\n", notetrack);
						}
					}
					else
					{
						ent->s.loopSound = 0;
						sprintf(errMsg,
							"cgi_S_RegisterSound(%s) failed to return a valid sfxHandle_t for additional argument. Setting 'loopSound' to 0.",
							addlArg);
						goto functionend;
					}
				}
				else
				{
					ent->s.loopSound = G_SoundIndex(addlArg);
					if (g_developer->integer)
					{
						Com_Printf(S_COLOR_GREEN "NoteTrack:  \"%s\"\n", notetrack);
					}
				}
			}
			else
			{
				sprintf(errMsg, "Invalid additional argument <%s> for type 'loop sfx'", addlArg);
				goto functionend;
			}
		}
		else
		{
			sprintf(errMsg, "Invalid argument <%s> for type 'loop' notetrack.", argument);
			goto functionend;
		}
	}
	//else if ...
	else
	{
		if (type[0])
		{
			Com_Printf(S_COLOR_YELLOW"Warning: \"%s\" is an invalid ROFF NoteTrack function\n", type);
		}
		else
		{
			Com_Printf(S_COLOR_YELLOW"Warning: NoteTrack is missing function and/or arguments\n");
		}
	}

	return;

functionend:
	Com_Printf(S_COLOR_RED"Type-specific NoteTrack error: %s\n", errMsg);
#else
				Com_sprintf(errMsg, sizeof errMsg, "Invalid additional argument <%s> for type 'loop rof'", addlArg);
				goto functionend;
			}
			// the ROFF again from its start: G_Roffs counts on from here to frame 0 (it is in this frame's play)
			ent->roff_ctr = -1;
			trap->LinkEntity((sharedEntity_t*)ent);
		}
		else if (strcmp(argument, "sfx") == 0)
		{
			if (strstr(addlArg, "kill"))
			{
				ent->s.loopSound = 0;
			}
			else if (strstr(addlArg, "sound"))
			{
				ent->s.loopSound = G_SoundIndex(addlArg);
				ent->s.loopIsSoundset = qfalse;
			}
			else
			{
				Com_sprintf(errMsg, sizeof errMsg, "Invalid additional argument <%s> for type 'loop sfx'", addlArg);
				goto functionend;
			}
		}
		else
		{
			Com_sprintf(errMsg, sizeof errMsg, "Invalid argument <%s> for type 'loop' notetrack.", argument);
			goto functionend;
		}
	}
	//else if ...
	else
	{
		if (type[0])
		{
			Com_Printf("Warning: \"%s\" is an invalid ROFF notetrack function\n", type);
		}
		else
		{
			Com_Printf("Warning: Note track is missing function and/or arguments\n");
		}
	}

	return;

functionend:
	Com_Printf("Type-specific notetrack error: %s\n", errMsg);
#endif
}

//-------------------------------------------------------
// G_ValidRoff
//
// Checks header to verify we have a valid .ROF file
//-------------------------------------------------------

static qboolean G_ValidRoff(roff_hdr2_t* header)
{
	if (strncmp(header->mHeader, "ROFF", 4) == 0)
	{
#ifdef SP_GAME
		if (LittleLong header->mVersion == ROFF_VERSION2 && LittleLong header->mCount > 0)
		{
			return qtrue;
		}
		if (LittleLong header->mVersion == ROFF_VERSION && LittleFloat reinterpret_cast<roff_hdr_t*>(header)->mCount > 0.0f)
		{
			// version 1 defines the count as a float, so we best do the count check as a float or we'll get bogus results
			return qtrue;
		}
	}

	return qfalse;
}

//-------------------------------------------------------
// G_FreeRoff
//
// Deletes all .ROF files from memory
//-------------------------------------------------------

static void G_FreeRoff(const int index)
{
	if (roffs[index].mNumNoteTracks)
	{
		delete[] roffs[index].mNoteTrackIndexes[0];
		delete[] roffs[index].mNoteTrackIndexes;
	}
}

//-------------------------------------------------------
// G_InitRoff
//
// Initializes the .ROF file
//-------------------------------------------------------

static qboolean G_InitRoff(char* file, unsigned char* data)
{
	const auto header = reinterpret_cast<roff_hdr_t*>(data);
	int count = 0;
	int i = 0;

	roffs[num_roffs].fileName = G_NewString(file);

	if (LittleLong header->mVersion == ROFF_VERSION)
	{
		count = static_cast<int>(header->mCount);

		// We are Old School(tm)
		roffs[num_roffs].type = 1;

		roffs[num_roffs].data = G_Alloc(count * sizeof(move_rotate_t));
		auto mem = static_cast<move_rotate_t*>(roffs[num_roffs].data);

		roffs[num_roffs].mFrameTime = 100; // old school ones have a hard-coded frame time
		roffs[num_roffs].mLerp = 10;
		roffs[num_roffs].mNumNoteTracks = 0;
		roffs[num_roffs].mNoteTrackIndexes = nullptr;

		if (mem)
		{
			// The allocation worked, so stash this stuff off so we can reference the data later if needed
			roffs[num_roffs].frames = count;

			// Step past the header to get to the goods
			auto roff_data = reinterpret_cast<move_rotate_t*>(&header[1]);

			// Copy all of the goods into our ROFF cache
			for (i = 0; i < count; i++, roff_data++, mem++)
			{
				// Copy just the delta position and orientation which can be applied to anything at a later point
#ifdef Q3_BIG_ENDIAN
				mem->origin_delta[0] = LittleFloat(roff_data->origin_delta[0]);
				mem->origin_delta[1] = LittleFloat(roff_data->origin_delta[1]);
				mem->origin_delta[2] = LittleFloat(roff_data->origin_delta[2]);
				mem->rotate_delta[0] = LittleFloat(roff_data->rotate_delta[0]);
				mem->rotate_delta[1] = LittleFloat(roff_data->rotate_delta[1]);
				mem->rotate_delta[2] = LittleFloat(roff_data->rotate_delta[2]);
#else
				VectorCopy(roff_data->origin_delta, mem->origin_delta);
				VectorCopy(roff_data->rotate_delta, mem->rotate_delta);
#endif
			}
			return qtrue;
		}
	}
	else if (LittleLong header->mVersion == ROFF_VERSION2)
	{
		// Version 2.0, heck yeah!
		const auto hdr = reinterpret_cast<roff_hdr2_t*>(data);
		count = LittleLong hdr->mCount;

		roffs[num_roffs].frames = count;
		roffs[num_roffs].data = G_Alloc(count * sizeof(move_rotate2_t));
		auto mem = static_cast<move_rotate2_t*>(roffs[num_roffs].data);

		if (mem)
		{
			roffs[num_roffs].mFrameTime = LittleLong hdr->mFrameRate;
			roffs[num_roffs].mLerp = 1000 / LittleLong hdr->mFrameRate;
			roffs[num_roffs].mNumNoteTracks = LittleLong hdr->mNumNotes;

			if (roffs[num_roffs].mFrameTime < 50)
			{
				Com_Printf(S_COLOR_RED"Error: \"%s\" has an invalid ROFF framerate (%d < 50)\n", file,
					roffs[num_roffs].mFrameTime);
			}
			assert(roffs[num_roffs].mFrameTime >= 50); //HAS to be at least 50 to be reliable

			// Step past the header to get to the goods
			auto roff_data = reinterpret_cast<move_rotate2_t*>(&hdr[1]);

			roffs[num_roffs].type = 2; //rww - any reason this wasn't being set already?

			// Copy all of the goods into our ROFF cache
			for (i = 0; i < count; i++)
			{
#ifdef Q3_BIG_ENDIAN
				mem[i].origin_delta[0] = LittleFloat(roff_data[i].origin_delta[0]);
				mem[i].origin_delta[1] = LittleFloat(roff_data[i].origin_delta[1]);
				mem[i].origin_delta[2] = LittleFloat(roff_data[i].origin_delta[2]);
				mem[i].rotate_delta[0] = LittleFloat(roff_data[i].rotate_delta[0]);
				mem[i].rotate_delta[1] = LittleFloat(roff_data[i].rotate_delta[1]);
				mem[i].rotate_delta[2] = LittleFloat(roff_data[i].rotate_delta[2]);
#else
				VectorCopy(roff_data[i].origin_delta, mem[i].origin_delta);
				VectorCopy(roff_data[i].rotate_delta, mem[i].rotate_delta);
#endif

				mem[i].mStartNote = LittleLong roff_data[i].mStartNote;
				mem[i].mNumNotes = LittleLong roff_data[i].mNumNotes;
			}

			if (LittleLong hdr->mNumNotes)
			{
				char* start = nullptr;

				char* ptr = start = reinterpret_cast<char*>(&roff_data[i]);
				int size = 0;

				for (i = 0; i < LittleLong hdr->mNumNotes; i++)
				{
					size += strlen(ptr) + 1;
					ptr += strlen(ptr) + 1;
				}

				// ? Get rid of dynamic memory ?
				roffs[num_roffs].mNoteTrackIndexes = new char* [LittleLong hdr->mNumNotes];
				ptr = roffs[num_roffs].mNoteTrackIndexes[0] = new char[size];
				memcpy(roffs[num_roffs].mNoteTrackIndexes[0], start, size);

				for (i = 1; i < LittleLong hdr->mNumNotes; i++)
				{
					ptr += strlen(ptr) + 1;
					roffs[num_roffs].mNoteTrackIndexes[i] = ptr;
				}
			}

			return qtrue;
		}
	}

	return qfalse;
}

//-------------------------------------------------------
// G_LoadRoff
//
// Does the fun work of loading and caching a roff file
//	If the file is already cached, it just returns an
//	ID to the cached file.
//-------------------------------------------------------

extern cvar_t* com_outcast;

int G_LoadRoff(const char* fileName)
{
	char file[MAX_QPATH] = {};
	byte* data = nullptr;
	int len = 0, roff_id = 0;

	// Before even bothering with all of this, make sure we have a place to store it.
	if (num_roffs >= MAX_ROFFS)
	{
#else
		if (header->mCount > 0 && header->mVersion == ROFF_VERSIONNEW2)
		{
			return qtrue;
		}
		if (header->mVersion == ROFF_VERSIONNEW && ((roff_hdr_t*)header)->mCount > 0.0f)
		{
			// version 1 defines the count as a float, so we best do the count check as a float or we'll get bogus results
			return qtrue;
		}
	}

	return qfalse;
}

static qboolean G_InitRoff(char* file, unsigned char* data)
{
	roff_hdr_t* header = (roff_hdr_t*)data;
	int count = (int)header->mCount;

	if (count >= MAXNUMDATANEW)
	{
		//have more frames than data slots. give an error.
		Com_Printf(S_COLOR_RED"ROFF file: %s has more frames than currently supported.\n", file);
		count = MAXNUMDATANEW - 1; // (only as many as there is room for)
	}

	//set filename
	roffs[num_roffs].fileName = G_NewString(file);

	if (header->mVersion == ROFF_VERSIONNEW)
	{
		// We are Old School(tm)
		roffs[num_roffs].type = 1;

		roffs[num_roffs].mFrameTime = 100; // old school ones have a hard-coded frame time
		roffs[num_roffs].mLerp = 10;
		roffs[num_roffs].mNumNoteTracks = 0;
		roffs[num_roffs].NumData = 0;

		//if ( mem )
		{
			// Step past the header to get to the goods
			move_rotate_t* roff_data = (move_rotate_t*)&header[1];

			// The allocation worked, so stash this stuff off so we can reference the data later if needed
			roffs[num_roffs].frames = count;

			// Copy all of the goods into our ROFF cache
			for (int i = 0; i < count; i++, roff_data++)
			{
				// Copy just the delta position and orientation which can be applied to anything at a later point
				VectorCopy(roff_data->origin_delta, roffs[num_roffs].data[i].origin_delta);
				VectorCopy(roff_data->rotate_delta, roffs[num_roffs].data[i].rotate_delta);
				roffs[num_roffs].NumData++;
			}
			return qtrue;
		}
	}
	if (header->mVersion == ROFF_VERSIONNEW2)
	{
		// Version 2.0, heck yeah!
		roff_hdr2_t* hdr = (roff_hdr2_t*)data;
		count = hdr->mCount;
		if (count >= MAXNUMDATANEW)
		{
			Com_Printf(S_COLOR_RED"ROFF file: %s has more frames than currently supported.\n", file);
			count = MAXNUMDATANEW - 1; // (only as many as there is room for)
		}

		roffs[num_roffs].frames = count;
		roffs[num_roffs].NumData = 0;

		//if ( mem )
		{
			roffs[num_roffs].mFrameTime = hdr->mFrameRate;
			roffs[num_roffs].mLerp = 1000 / hdr->mFrameRate;
			roffs[num_roffs].mNumNoteTracks = hdr->mNumNotes;
			roffs[num_roffs].NumData = 0;

			if (roffs[num_roffs].mFrameTime < 50)
			{
				Com_Printf(S_COLOR_RED"Error: \"%s\" has an invalid ROFF framerate (%d < 50)\n", file,
					roffs[num_roffs].mFrameTime);
			}
			assert(roffs[num_roffs].mFrameTime >= 50); //HAS to be at least 50 to be reliable

			// Step past the header to get to the goods
			const move_rotate2_t* roff_data = (move_rotate2_t*)&hdr[1];

			roffs[num_roffs].type = 2; //rww - any reason this wasn't being set already?

			// Copy all of the goods into our ROFF cache
			for (int i = 0; i < count; i++)
			{
				VectorCopy(roff_data[i].origin_delta, roffs[num_roffs].data[i].origin_delta);
				VectorCopy(roff_data[i].rotate_delta, roffs[num_roffs].data[i].rotate_delta);

				roffs[num_roffs].data[i].mStartNote = roff_data[i].mStartNote;
				roffs[num_roffs].data[i].mNumNotes = roff_data[i].mNumNotes;
				roffs[num_roffs].NumData++;
			}

			// the notes (null terminated strings) follow all of the file's frames (2026-12-17, as SP: they were left out
			// with a "not implemented" warning - the intros' fly-by sounds, effects and scripts never came)
			roffs[num_roffs].mNumNoteTracks = 0;
			if (hdr->mNumNotes > 0)
			{
				const char* start = (const char*)&roff_data[hdr->mCount];
				const char* end = (const char*)data + ROFF_INFO_SIZENEW;
				int n;

				for (n = 0; n < hdr->mNumNotes && n < MAXNOTETRACKSNEW && start < end; n++)
				{
					const size_t left = (size_t)(end - start);
					const size_t len = strnlen(start, left);
					Q_strncpyz(roffs[num_roffs].mNoteTrackIndexes[n], start, NOTETRACKSSIZENEW);
					roffs[num_roffs].mNumNoteTracks = n + 1;
					start += len + 1;
				}
				if (hdr->mNumNotes > MAXNOTETRACKSNEW)
				{
					Com_Printf(S_COLOR_YELLOW "ROFF file: %s has %d notes, the first %d are kept\n", file, hdr->mNumNotes,
						MAXNOTETRACKSNEW);
				}
			}
			return qtrue;
		}
	}

	return qfalse;
}

//-------------------------------------------------------
// G_LoadRoffs
//
// Does the fun work of loading and caching a roff file
//	If the file is already cached, it just returns an
//	ID to the cached file.
//-------------------------------------------------------

int G_LoadRoffs(const char* fileName)
{
	char file[MAX_QPATH] = { 0 };

	// FIX: move huge buffer off the stack
	static char data[ROFF_INFO_SIZENEW];

	fileHandle_t f = 0;
	roff_hdr2_t* header = NULL;
	int len = 0, roff_id = 0;

	// Before even bothering with all of this, make sure we have a place to store it.
	if (num_roffs >= MAX_ROFFSNEW)
	{
#endif
		Com_Printf(S_COLOR_RED"MAX_ROFFS count exceeded.  Skipping load of .ROF '%s'\n", fileName);
		return roff_id;
	}

#ifdef SP_GAME
	if (com_outcast && com_outcast->integer == 0) //playing academy
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_JKA, fileName);
	}
	else if (com_outcast && com_outcast->integer == 1) //playing outcast
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_JK2, fileName);
	}
	else if (com_outcast && com_outcast->integer == 2) //playing creative
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_CR, fileName);
	}
	else if (com_outcast && com_outcast->integer == 3) //playing yav
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_YAV, fileName);
	}
	else if (com_outcast && com_outcast->integer == 4) //playing darkforces
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_DF, fileName);
	}
	else if (com_outcast && com_outcast->integer == 5) //playing kotor
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_KT, fileName);
	}
	else if (com_outcast && com_outcast->integer == 6) //playing survival
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_SV, fileName);
	}
	else if (com_outcast && com_outcast->integer == 7) //playing nina
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_NINA, fileName);
	}
	else if (com_outcast && com_outcast->integer == 8) //playing veng
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_VENG, fileName);
	}
	else
	{
		// The actual path
		sprintf(file, "%s/%s.rof", Q3_SCRIPT_DIR_JKA, fileName);
	}

	// See if I'm already precached
	for (int i = 0; i < num_roffs; i++)
	{
		if (Q_stricmp(file, roffs[i].fileName) == 0)
		{
			// Good, just return me...avoid zero index
			return i + 1;
		}
	}

#ifdef _DEBUG
	//	Com_Printf( S_COLOR_GREEN"Caching ROF: '%s'\n", file );
#endif

	// Read the file in one fell swoop
	len = gi.FS_ReadFile(file, reinterpret_cast<void**>(&data));

	if (len <= 0)
	{
#else
	// The actual path
	const char* scriptDir = Q3_SCRIPT_DIR_FOR_GAME(level.gametype, com_outcast.integer);
	sprintf(file, "%s/%s.rof", scriptDir, fileName);

	// See if I'm already precached
	for (int i = 0; i < num_roffs; i++)
	{
		if (stricmp(file, roffs[i].fileName) == 0)
		{
			// Good, just return me...avoid zero index
			return i + 1;
		}
	}

	// Read the file in one fell swoop
	len = trap->FS_Open(file, &f, FS_READ);

	if (len <= 0)
	{
		if (f)
		{
			trap->FS_Close(f);
		}
#endif
		Com_Printf(S_COLOR_RED"Could not open .ROF file '%s'\n", fileName);
		return roff_id;
	}

#ifdef SP_GAME
	// Now let's check the header info...
	const auto header = reinterpret_cast<roff_hdr2_t*>(data);

	// ..and make sure it's reasonably valid
	if (!G_ValidRoff(header))
	{
		Com_Printf(S_COLOR_RED"Invalid .ROF format '%s'\n", fileName);
#else
	if (len >= ROFF_INFO_SIZENEW)
	{
		Com_Printf(S_COLOR_RED ".ROF file '%s': Too large for file buffer.\n", fileName);
		trap->FS_Close(f);
		return roff_id;
	}

	// read data into static buffer
	trap->FS_Read(data, len, f);

	trap->FS_Close(f);

	// Now let's check the header info...
	header = (roff_hdr2_t*)data;

	// ..and make sure it's reasonably valid
	if (!G_ValidRoff(header))
	{
		Com_Printf(S_COLOR_RED "Invalid roff format '%s'\n", fileName);
#endif
	}
	else
	{
		G_InitRoff(file, data);

		// Done loading this roff, so save off an id to it..increment first to avoid zero index
		roff_id = ++num_roffs;
	}

#ifdef SP_GAME
	gi.FS_FreeFile(data);

	return roff_id;
}

static void G_FreeRoffs()
{
	while (num_roffs)
	{
		G_FreeRoff(num_roffs - 1);
		num_roffs--;
	}
}

//-------------------------------------------------------
// G_Roff
//
// Handles applying the roff data to the specified ent
//-------------------------------------------------------

void G_Roff(gentity_t* ent)
{
#else
	return roff_id;
}

//-------------------------------------------------------
// G_Roffs
//
// Handles applying the roff data to the specified ent
//-------------------------------------------------------

void G_Roffs(gentity_t* ent)
{
	// updates roff scripting for this entity.
	vec3_t org = { 0 }, ang = { 0 };
#endif
	if (!ent->next_roff_time)
	{
		return;
	}

	if (ent->next_roff_time > level.time)
	{
		// either I don't think or it's just not time to have me think yet
		return;
	}

#ifdef SP_GAME
	const int roff_id = G_LoadRoff(ent->roff);
#else
	const int roff_id = G_LoadRoffs(ent->roffname);
#endif

	if (!roff_id)
	{
		// Couldn't cache this rof
		return;
	}

	// The ID is one higher than the array index
	const roff_list_t* roff = &roffs[roff_id - 1];

#ifdef SP_GAME
	vec3_t org = {}, ang = {};

	if (roff->type == 2)
	{
		const move_rotate2_t* data = &static_cast<move_rotate2_t*>(roff->data)[ent->roff_ctr];
#else
	if (roff->type == 2)
	{
		const move_rotate2_t* data = &roff->data[ent->roff_ctr];
#endif
		VectorCopy(data->origin_delta, org);
		VectorCopy(data->rotate_delta, ang);

#ifdef SP_GAME
		if (data->mStartNote != -1)
		{
			for (int n = 0; n < data->mNumNotes; n++)
			{
				G_RoffNotetrackCallback(ent, roffs[roff_id - 1].mNoteTrackIndexes[data->mStartNote + n]);
			}
		}
	}
	else
	{
		const move_rotate_t* data = &static_cast<move_rotate_t*>(roff->data)[ent->roff_ctr];
#else
		// all of this frame's notes, as SP (it played the first only, and only where mStartNote < mNumNotes)
		if (data->mStartNote >= 0)
		{
			for (int n = 0; n < data->mNumNotes; n++)
			{
				if (data->mStartNote + n < roff->mNumNoteTracks)
				{
					G_RoffNotetrackCallback(ent, roff->mNoteTrackIndexes[data->mStartNote + n]);
				}
			}
		}
	}
	else
	{
		const move_rotate2_t* data = &roff->data[ent->roff_ctr];
#endif
		VectorCopy(data->origin_delta, org);
		VectorCopy(data->rotate_delta, ang);
	}

#ifdef _DEBUG
#ifdef SP_GAME
	if (g_developer->integer)
	{
#else
	if (developer.integer)
	{
#endif
		Com_Printf(S_COLOR_GREEN"ROFF dat: num: %d o:<%.2f %.2f %.2f> a:<%.2f %.2f %.2f>\n",
			ent->roff_ctr,
			org[0], org[1], org[2],
			ang[0], ang[1], ang[2]);
	}
#endif

	if (ent->client)
	{
		// Set up the angle interpolation
		//-------------------------------------
		VectorAdd(ent->s.apos.trBase, ang, ent->s.apos.trBase);
		ent->s.apos.trTime = level.time;
		ent->s.apos.trType = TR_INTERPOLATE;

		// Store what the next apos->trBase should be
		VectorCopy(ent->s.apos.trBase, ent->client->ps.viewangles);
		VectorCopy(ent->s.apos.trBase, ent->SHR_currentAngles);
		VectorCopy(ent->s.apos.trBase, ent->s.angles);
		if (ent->NPC)
		{
			//ent->NPC->desiredPitch = ent->s.apos.trBase[PITCH];
			ent->NPC->desiredYaw = ent->s.apos.trBase[YAW];
		}

		// Set up the origin interpolation
		//-------------------------------------
		VectorAdd(ent->s.pos.trBase, org, ent->s.pos.trBase);
		ent->s.pos.trTime = level.time;
		ent->s.pos.trType = TR_INTERPOLATE;

		// Store what the next pos->trBase should be
		VectorCopy(ent->s.pos.trBase, ent->client->ps.origin);
		VectorCopy(ent->s.pos.trBase, ent->SHR_currentOrigin);
		//VectorCopy( ent->s.pos.trBase, ent->s.origin );
	}
	else
	{
		// Set up the angle interpolation
		//-------------------------------------
		VectorScale(ang, roff->mLerp, ent->s.apos.trDelta);
		VectorCopy(ent->pos2, ent->s.apos.trBase);
		ent->s.apos.trTime = level.time;
		ent->s.apos.trType = TR_LINEAR;

		// Store what the next apos->trBase should be
		VectorAdd(ent->pos2, ang, ent->pos2);

		// Set up the origin interpolation
		//-------------------------------------
		VectorScale(org, roff->mLerp, ent->s.pos.trDelta);
		VectorCopy(ent->pos1, ent->s.pos.trBase);
		ent->s.pos.trTime = level.time;
		ent->s.pos.trType = TR_LINEAR;

		// Store what the next apos->trBase should be
		VectorAdd(ent->pos1, org, ent->pos1);

		//make it true linear... FIXME: sticks around after ROFF is done, but do we really care?
		ent->alt_fire = qtrue;

#ifdef SP_GAME
		if (ent->e_ThinkFunc == thinkF_TieFighterThink || ent->e_ThinkFunc == thinkF_TieBomberThink ||
			!ent->e_ThinkFunc
			&& ent->s.eType != ET_MISSILE
			&& ent->s.eType != ET_ITEM
			&& ent->s.eType != ET_MOVER)
		{
			//will never set currentAngles & currentOrigin itself ( why do we limit which one's get set?, just set all the time? )
			EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
			EvaluateTrajectory(&ent->s.pos, level.time, ent->currentOrigin);
#else
		if (ent->think == TieBomberThink || !ent->think
			&& ent->s.eType != ET_MISSILE
			&& ent->s.eType != ET_ITEM
			&& ent->s.eType != ET_MOVER)
		{
			// will never set currentAngles & currentOrigin itself
			BG_EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);
			BG_EvaluateTrajectory(&ent->s.pos, level.time, ent->r.currentOrigin);
#endif
		}
	}

	// Link just in case.
	SHR_LinkEntity(ent);

	// See if the ROFF playback is done
	//-------------------------------------
	if (++ent->roff_ctr >= roff->frames)
	{
		// We are done, so let me think no more, then tell the task that we're done.
		ent->next_roff_time = 0;

		// Stop any rotation or movement.
		VectorClear(ent->s.pos.trDelta);
		VectorClear(ent->s.apos.trDelta);

#ifdef SP_GAME
		Q3_TaskIDComplete(ent, TID_MOVE_NAV);
#else
		trap->ICARUS_TaskIDComplete((sharedEntity_t*)ent, TID_MOVE_NAV);
#endif

		return;
	}

	ent->next_roff_time = level.time + roff->mFrameTime;
}

#ifdef SP_GAME
//-------------------------------------------------------
// G_SaveCachedRoffs
//
// Really fun savegame stuff
//-------------------------------------------------------

void G_SaveCachedRoffs()
{
	int len = 0;

	ojk::SavedGameHelper saved_game(gi.saved_game);

	// Write out the number of cached ROFFs
	saved_game.write_chunk<int32_t>(INT_ID('R', 'O', 'F', 'F'), num_roffs);

	// Now dump out the cached ROFF file names in order so they can be loaded on the other end
	for (int i = 0; i < num_roffs; i++)
	{
		// Dump out the string length to make things a bit easier on the other end...heh heh.
		len = strlen(roffs[i].fileName) + 1;

		saved_game.write_chunk<int32_t>(INT_ID('S', 'L', 'E', 'N'), len);

		saved_game.write_chunk(INT_ID('R', 'S', 'T', 'R'), roffs[i].fileName, len);
	}
}

//-------------------------------------------------------
// G_LoadCachedRoffs
//
// Really fun loadgame stuff
//-------------------------------------------------------

void G_LoadCachedRoffs()
{
	int count = 0, len = 0;

	ojk::SavedGameHelper saved_game(gi.saved_game);

	// Get the count of goodies we need to revive
	saved_game.read_chunk<int32_t>(INT_ID('R', 'O', 'F', 'F'), count);

	// Now bring 'em back to life
	for (int i = 0; i < count; i++)
	{
		char buffer[MAX_QPATH] = {};
		saved_game.read_chunk<int32_t>(INT_ID('S', 'L', 'E', 'N'), len);

		if (len < 0 || static_cast<size_t>(len) >= sizeof buffer)
		{
			G_Error("invalid length for RSTR string in save game: %d bytes\n", len);
		}

		saved_game.read_chunk(INT_ID('R', 'S', 'T', 'R'), buffer, len);

		G_LoadRoff(buffer);
	}
}
#endif
