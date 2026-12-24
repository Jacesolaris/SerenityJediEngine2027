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

#include "game/shr_names.h"

#ifdef SP_GAME
#include "cgame/cg_local.h"
#include "game/Q3_Interface.h"
#endif
#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"

extern cvar_t* g_spskill;
extern cvar_t* g_delayedShutdown;

// these vars I moved here out of the level_locals_t struct simply because it's pointless to try saving them,
//	and the level_locals_t struct is included in the save process... -slc
//
qboolean spawning = qfalse; // the G_Spawn*() functions are valid  (only turned on during one function)
int numSpawnVars;
char* spawnVars[MAX_SPAWN_VARS][2]; // key / value pairs
int numSpawnVarChars;
char spawnVarChars[MAX_SPAWN_VARS_CHARS];

int delayedShutDown = 0;

#include "qcommon/sstring.h"

//NOTENOTE: Be sure to change the mirrored code in cgmain.cpp
using namePrecache_m = std::map<sstring_t, unsigned char>;
namePrecache_m* as_preCacheMap = nullptr;
#endif

char* G_AddSpawnVarToken(const char* string);

#ifdef SP_GAME
void AddSpawnField(const char* field, const char* value)
{
	for (int i = 0; i < numSpawnVars; i++)
	{
		if (Q_stricmp(spawnVars[i][0], field) == 0)
		{
			spawnVars[i][1] = G_AddSpawnVarToken(value);
			return;
		}
	}

	spawnVars[numSpawnVars][0] = G_AddSpawnVarToken(field);
	spawnVars[numSpawnVars][1] = G_AddSpawnVarToken(value);
	numSpawnVars++;
}

qboolean G_SpawnField(const unsigned int uiField, char** ppKey, char** ppValue)
{
	if (static_cast<int>(uiField) >= numSpawnVars)
		return qfalse;

	*ppKey = spawnVars[uiField][0];
	*ppValue = spawnVars[uiField][1];

	return qtrue;
}

qboolean G_SpawnString(const char* key, const char* defaultString, char** out)
{
	if (!spawning)
	{
		*out = const_cast<char*>(defaultString);
		//		G_Error( "G_SpawnString() called while not spawning" );
	}

	for (int i = 0; i < numSpawnVars; i++)
	{
		if (!Q_stricmp(key, spawnVars[i][0]))
		{
			*out = spawnVars[i][1];
			return qtrue;
		}
	}

	*out = const_cast<char*>(defaultString);
	return qfalse;
}
#else
void AddSpawnField(const char* field, const char* value)
{
	for (int i = 0; i < level.numSpawnVars; i++)
	{
		if (Q_stricmp(level.spawnVars[i][0], field) == 0)
		{
			level.spawnVars[i][1] = G_AddSpawnVarToken(value);
			return;
		}
	}

	level.spawnVars[level.numSpawnVars][0] = G_AddSpawnVarToken(field);
	level.spawnVars[level.numSpawnVars][1] = G_AddSpawnVarToken(value);
	level.numSpawnVars++;
}

qboolean G_SpawnString(const char* key, const char* defaultString, char** out)
{
	if (!level.spawning)
	{
		*out = (char*)defaultString;
		//		trap->Error( ERR_DROP, "G_SpawnString() called while not spawning" );
	}

	for (int i = 0; i < level.numSpawnVars; i++)
	{
		if (!Q_stricmp(key, level.spawnVars[i][0]))
		{
			*out = level.spawnVars[i][1];
			return qtrue;
		}
	}

	*out = (char*)defaultString;
	return qfalse;
}
#endif

qboolean G_SpawnFloat(const char* key, const char* defaultString, float* out)
{
	char* s = NULL;

	const qboolean present = G_SpawnString(key, defaultString, &s);
	*out = atof(s);
	return present;
}

qboolean G_SpawnInt(const char* key, const char* defaultString, int* out)
{
	char* s = NULL;

	const qboolean present = G_SpawnString(key, defaultString, &s);
	*out = atoi(s);
	return present;
}

qboolean G_SpawnVector(const char* key, const char* defaultString, float* out)
{
	char* s = NULL;

	// Retrieve the string value
	const qboolean present = G_SpawnString(key, defaultString, &s);

#ifdef SP_GAME
	// Safety: ensure s is not NULL (should never happen, but prevents UB)
	if (s == NULL)
	{
		out[0] = 0.0f;
		out[1] = 0.0f;
		out[2] = 0.0f;
		Com_Printf(S_COLOR_YELLOW "G_SpawnVector: NULL string for key '%s'\n", key);
		return qfalse;
	}

	// Parse 3 floats
	int parsed = sscanf(s, "%f %f %f", &out[0], &out[1], &out[2]);

	if (parsed != 3)
	{
		// Do NOT change behaviour — just warn and leave partially parsed values as-is
		Com_Printf(S_COLOR_YELLOW
			"G_SpawnVector: malformed vector '%s' for key '%s' (parsed %d/3)\n",
			s, key, parsed);
	}

	return present;
}

qboolean G_SpawnVector4(const char* key, const char* defaultString, float* out)
{
#else
	if (sscanf(s, "%f %f %f", &out[0], &out[1], &out[2]) != 3)
	{
		trap->Print("G_SpawnVector: Failed sscanf on %s (default: %s)\n", key, defaultString);
		VectorClear(out);
		return qfalse;
	}
	return present;
}

qboolean G_SpawnBoolean(const char* key, const char* defaultString, qboolean* out)
{
#endif
	char* s = NULL;

	// Retrieve the string value
	const qboolean present = G_SpawnString(key, defaultString, &s);

#ifdef SP_GAME
	// Safety: ensure s is not NULL
	if (s == NULL)
	{
		out[0] = 0.0f;
		out[1] = 0.0f;
		out[2] = 0.0f;
		out[3] = 0.0f;

		Com_Printf(S_COLOR_YELLOW
			"G_SpawnVector4: NULL string for key '%s'\n",
			key);
		return qfalse;
	}

	// Parse 4 floats
	const int parsed = sscanf(s, "%f %f %f %f",
		&out[0], &out[1], &out[2], &out[3]);

	if (parsed != 4)
	{
		// Do NOT change behaviour — warn only
		Com_Printf(S_COLOR_YELLOW
			"G_SpawnVector4: malformed vector '%s' for key '%s' (parsed %d/4)\n",
			s, key, parsed);
	}

	return present;
}

static qboolean G_SpawnFlag(const char* key, const int flag, int* out)
{
	//find that key
	for (int i = 0; i < numSpawnVars; i++)
	{
		if (strcmp(key, spawnVars[i][0]) == 0)
		{
			//found the key
			if (atoi(spawnVars[i][1]) != 0)
			{
				//if it's non-zero, and in the flag
				*out |= flag;
			}
			else
			{
				//if it's zero, or out the flag
				*out &= ~flag;
			}
			return qtrue;
		}
	}

	return qfalse;
}

qboolean G_SpawnAngleHack(const char* key, const char* defaultString, float* out)
{
	char* s = NULL;
	float temp = 0.0f;

	// Retrieve the string value
	const qboolean present = G_SpawnString(key, defaultString, &s);

	// Safety: ensure s is not NULL
	if (s == NULL)
	{
		out[0] = 0.0f;
		out[1] = 0.0f;
		out[2] = 0.0f;

		Com_Printf(S_COLOR_YELLOW
			"G_SpawnAngleHack: NULL string for key '%s'\n",
			key);
		return qfalse;
	}

	// Parse one float
	const int parsed = sscanf(s, "%f", &temp);

	if (parsed != 1)
	{
		Com_Printf(S_COLOR_YELLOW
			"G_SpawnAngleHack: malformed angle '%s' for key '%s' (parsed %d/1)\n",
			s, key, parsed);
		temp = 0.0f;  // safe fallback
	}

	// AngleHack: yaw only
	out[0] = 0.0f;
	out[1] = temp;
	out[2] = 0.0f;

	return present;
}

stringID_table_t flagTable[] =
{
	//"noTED", EF_NO_TED,
	//stringID_table_t Must end with a null entry
	{ "", 0 }
};

//
// fields are needed for spawning from the entity string
//
using fieldtype_t = enum
{
	F_INT,
	F_FLOAT,
	F_LSTRING,
	// string on disk, pointer in memory, TAG_LEVEL
	F_GSTRING,
	// string on disk, pointer in memory, TAG_GAME
	F_VECTOR,
	F_VECTOR4,
	F_ANGLEHACK,
	F_ENTITY,
	// index on disk, pointer in memory
	F_ITEM,
	// index on disk, pointer in memory
	F_CLIENT,
#else
	if (!Q_stricmp(s, "qtrue") || !Q_stricmp(s, "true") || !Q_stricmp(s, "yes") || !Q_stricmp(s, "1"))
		*out = qtrue;
	else if (!Q_stricmp(s, "qfalse") || !Q_stricmp(s, "false") || !Q_stricmp(s, "no") || !Q_stricmp(s, "0"))
		*out = qfalse;
	else
		*out = qfalse;

	return present;
}

//
// fields are needed for spawning from the entity string
//
typedef enum
{
	F_INT,
	F_FLOAT,
	F_STRING,
	// string on disk, pointer in memory
	F_VECTOR,
	F_ANGLEHACK,
#endif
	// index on disk, pointer in memory
	F_PARM1,
	// Special case for parms
	F_PARM2,
	// Special case for parms
	F_PARM3,
	// Special case for parms
	F_PARM4,
	// Special case for parms
	F_PARM5,
	// Special case for parms
	F_PARM6,
	// Special case for parms
	F_PARM7,
	// Special case for parms
	F_PARM8,
	// Special case for parms
	F_PARM9,
	// Special case for parms
	F_PARM10,
	// Special case for parms
	F_PARM11,
	// Special case for parms
	F_PARM12,
	// Special case for parms
	F_PARM13,
	// Special case for parms
	F_PARM14,
	// Special case for parms
	F_PARM15,
	// Special case for parms
#ifdef SP_GAME
	F_PARM16,
	// Special case for parms
	F_FLAG,
	// special case for flags
	F_IGNORE
};

using field_t = struct
{
#else
	F_PARM16 // Special case for parms
} fieldtype_t;

typedef struct field_s
{
#endif
	const char* name;
	size_t ofs;
	fieldtype_t type;
#ifdef SP_GAME
	int flags;
};

field_t fields[] = {
	//Fields for benefit of Radiant only
	{ "autobound", FOFS(classname), F_IGNORE },
	{ "groupname", FOFS(classname), F_IGNORE },
	{ "noBasicSounds", FOFS(classname), F_IGNORE }, //will be looked at separately
	{ "noCombatSounds", FOFS(classname), F_IGNORE }, //will be looked at separately
	{ "noExtraSounds", FOFS(classname), F_IGNORE }, //will be looked at separately

	{ "classname", FOFS(classname), F_LSTRING },
	{ "origin", FOFS(s.origin), F_VECTOR },
	{ "mins", FOFS(mins), F_VECTOR },
	{ "maxs", FOFS(maxs), F_VECTOR },
	{ "model", FOFS(model), F_LSTRING },
	{ "model2", FOFS(model2), F_LSTRING },
	{ "model3", FOFS(target), F_LSTRING }, //for misc_replicator_item only!!!
	{ "model4", FOFS(target2), F_LSTRING }, //for misc_replicator_item only!!!
	{ "model5", FOFS(target3), F_LSTRING }, //for misc_replicator_item only!!!
	{ "model6", FOFS(target4), F_LSTRING }, //for misc_replicator_item only!!!
	{ "spawnflags", FOFS(spawnflags), F_INT },
	{ "speed", FOFS(speed), F_FLOAT },
	{ "duration", FOFS(speed), F_FLOAT }, //for psycho jism
	{ "interest", FOFS(health), F_INT }, //For target_interest
	{ "target", FOFS(target), F_LSTRING },
	{ "target2", FOFS(target2), F_LSTRING },
	{ "target3", FOFS(target3), F_LSTRING },
	{ "target4", FOFS(target4), F_LSTRING },
	{ "targetJump", FOFS(targetJump), F_LSTRING },
	{ "targetname", FOFS(targetname), F_LSTRING },
	{ "material", FOFS(material), F_INT },
	{ "message", FOFS(message), F_LSTRING },
	{ "team", FOFS(team), F_LSTRING },
	{ "mapname", FOFS(message), F_LSTRING },
	{ "wait", FOFS(wait), F_FLOAT },
	{ "finaltime", FOFS(wait), F_FLOAT }, //For dlight
	{ "random", FOFS(random), F_FLOAT },
	{ "FOV", FOFS(random), F_FLOAT }, //for ref_tags and trigger_visibles
	{ "count", FOFS(count), F_INT },
	{ "bounceCount", FOFS(bounceCount), F_INT },
	{ "health", FOFS(health), F_INT },
	{ "friction", FOFS(health), F_INT }, //For target_friction_change
	{ "light", 0, F_IGNORE },
	{ "dmg", FOFS(damage), F_INT },
	{ "angles", FOFS(s.angles), F_VECTOR },
	{ "angle", FOFS(s.angles), F_ANGLEHACK },
	{ "modelAngles", FOFS(modelAngles), F_VECTOR },
	{ "cameraGroup", FOFS(cameraGroup), F_LSTRING },
	{ "radius", FOFS(radius), F_FLOAT },
	{ "hiderange", FOFS(radius), F_FLOAT }, //for triggers only
	{ "starttime", FOFS(radius), F_FLOAT }, //for dlight
	{ "turfrange", FOFS(radius), F_FLOAT }, //for sand creatures
	{ "type", FOFS(count), F_FLOAT }, //for fx_crew_beam_in
	{ "fullName", FOFS(fullName), F_LSTRING },
	{ "fxfile", FOFS(fxFile), F_LSTRING },
	{ "fxfile2", FOFS(cameraGroup), F_LSTRING },
	{ "noVisTime", FOFS(endFrame), F_INT }, //for NPC_Vehicle
	{ "endFrame", FOFS(endFrame), F_INT }, //for func_usable shader animation
#else
} field_t;

field_t fields[] = {
	{ "alliedteam", FOFS(alliedTeam), F_INT }, //for misc_turrets
	{ "angerscript", FOFS(behaviorSet[BSET_ANGER]), F_STRING }, //name of script to run
	{ "angle", FOFS(s.angles), F_ANGLEHACK },
	{ "angles", FOFS(s.angles), F_VECTOR },
	{ "attackscript", FOFS(behaviorSet[BSET_ATTACK]), F_STRING }, //name of script to run
	{ "awakescript", FOFS(behaviorSet[BSET_AWAKE]), F_STRING }, //name of script to run
	{ "blockedscript", FOFS(behaviorSet[BSET_BLOCKED]), F_STRING }, //name of script to run
	{ "bouncecount", FOFS(bounceCount), F_INT }, //SP's maps: how often a target_counter starts over (-1 = for ever)
	{ "chunksize", FOFS(mass), F_FLOAT }, //for func_breakables
	{ "classname", FOFS(classname), F_STRING },
	{ "closetarget", FOFS(closetarget), F_STRING }, //for doors
	{ "count", FOFS(count), F_INT },
	{ "deathscript", FOFS(behaviorSet[BSET_DEATH]), F_STRING }, //name of script to run
	{ "delay", FOFS(delay), F_INT },
	{ "delayscript", FOFS(behaviorSet[BSET_DELAYED]), F_STRING }, //name of script to run
	{ "delayscripttime", FOFS(delayScriptTime), F_INT }, //name of script to run
	{ "dmg", FOFS(damage), F_INT },
	{ "ffdeathscript", FOFS(behaviorSet[BSET_FFDEATH]), F_STRING }, //name of script to run
	{ "ffirescript", FOFS(behaviorSet[BSET_FFIRE]), F_STRING }, //name of script to run
	{ "fleescript", FOFS(behaviorSet[BSET_FLEE]), F_STRING }, //name of script to run
	{ "fullname", FOFS(fullName), F_STRING },
	{ "goaltarget", FOFS(goaltarget), F_STRING }, //for siege
	{ "healingclass", FOFS(healingclass), F_STRING },
	{ "healingrate", FOFS(healingrate), F_INT },
	{ "healingsound", FOFS(healingsound), F_STRING },
	{ "health", FOFS(health), F_INT },
	{ "idealclass", FOFS(idealclass), F_STRING }, //for siege spawnpoints
#endif
	{ "linear", FOFS(alt_fire), F_INT }, //for movers to use linear movement
#ifdef SP_GAME
	{ "weapon",FOFS(paintarget), F_LSTRING }, //for misc_weapon_shooter only

	//Script parms - will this handle clamping to 16 or whatever length of parm[0] is?
	{ "parm1", 0, F_PARM1 },
#else
	{ "lostenemyscript", FOFS(behaviorSet[BSET_LOSTENEMY]), F_STRING }, //name of script to run
	{ "mass", FOFS(mass), F_FLOAT }, //a falling misc_model_breakable's weight (as SP; without it every box weighed what its size gave, DH 2026-12-08)
	{ "message", FOFS(message), F_STRING },
	{ "mindtrickscript", FOFS(behaviorSet[BSET_MINDTRICK]), F_STRING }, //name of script to run
	{ "model", FOFS(model), F_STRING },
	{ "model2", FOFS(model2), F_STRING },
	{ "npc_target", FOFS(NPC_target), F_STRING },
	{ "npc_target2", FOFS(target2), F_STRING }, //NPC_spawner only
	{ "npc_target4", FOFS(target4), F_STRING }, //NPC_spawner only
	{ "npc_targetname", FOFS(NPC_targetname), F_STRING },
	{ "npc_type", FOFS(NPC_type), F_STRING },
	{ "numchunks", FOFS(radius), F_FLOAT }, //for func_breakables
	{ "opentarget", FOFS(opentarget), F_STRING }, //for doors
	{ "origin", FOFS(s.origin), F_VECTOR },
	{ "ownername", FOFS(ownername), F_STRING },
	{ "painscript", FOFS(behaviorSet[BSET_PAIN]), F_STRING }, //name of script to run
	{ "paintarget", FOFS(paintarget), F_STRING }, //for doors
	{ "parm1", 0, F_PARM1 },
	{ "parm10", 0, F_PARM10 },
	{ "parm11", 0, F_PARM11 },
	{ "parm12", 0, F_PARM12 },
	{ "parm13", 0, F_PARM13 },
	{ "parm14", 0, F_PARM14 },
	{ "parm15", 0, F_PARM15 },
	{ "parm16", 0, F_PARM16 },
#endif
	{ "parm2", 0, F_PARM2 },
	{ "parm3", 0, F_PARM3 },
	{ "parm4", 0, F_PARM4 },
	{ "parm5", 0, F_PARM5 },
	{ "parm6", 0, F_PARM6 },
	{ "parm7", 0, F_PARM7 },
	{ "parm8", 0, F_PARM8 },
	{ "parm9", 0, F_PARM9 },
#ifdef SP_GAME
	{ "parm10", 0, F_PARM10 },
	{ "parm11", 0, F_PARM11 },
	{ "parm12", 0, F_PARM12 },
	{ "parm13", 0, F_PARM13 },
	{ "parm14", 0, F_PARM14 },
	{ "parm15", 0, F_PARM15 },
	{ "parm16", 0, F_PARM16 },
	//{"noTED", FOFS(s.eFlags), F_FLAG},

	//MCG - Begin
	//extra fields for ents
	{ "delay", FOFS(delay), F_INT },
	{ "sounds", FOFS(sounds), F_INT },
	{ "closetarget", FOFS(closetarget), F_LSTRING }, //for doors
	{ "opentarget", FOFS(opentarget), F_LSTRING }, //for doors
	{ "paintarget", FOFS(paintarget), F_LSTRING }, //for doors
	{ "soundGroup", FOFS(paintarget), F_LSTRING }, //for target_speakers
	{ "backwardstarget", FOFS(paintarget), F_LSTRING }, //for trigger_bidirectional
	{ "splashDamage", FOFS(splashDamage), F_INT },
	{ "splashRadius", FOFS(splashRadius), F_INT },
	//Script stuff
	{ "spawnscript", FOFS(behaviorSet[BSET_SPAWN]), F_LSTRING }, //name of script to run
	{ "usescript", FOFS(behaviorSet[BSET_USE]), F_LSTRING }, //name of script to run
	{ "awakescript", FOFS(behaviorSet[BSET_AWAKE]), F_LSTRING }, //name of script to run
	{ "angerscript", FOFS(behaviorSet[BSET_ANGER]), F_LSTRING }, //name of script to run
	{ "attackscript", FOFS(behaviorSet[BSET_ATTACK]), F_LSTRING }, //name of script to run
	{ "victoryscript", FOFS(behaviorSet[BSET_VICTORY]), F_LSTRING }, //name of script to run
	{ "lostenemyscript", FOFS(behaviorSet[BSET_LOSTENEMY]), F_LSTRING }, //name of script to run
	{ "painscript", FOFS(behaviorSet[BSET_PAIN]), F_LSTRING }, //name of script to run
	{ "fleescript", FOFS(behaviorSet[BSET_FLEE]), F_LSTRING }, //name of script to run
	{ "deathscript", FOFS(behaviorSet[BSET_DEATH]), F_LSTRING }, //name of script to run
	{ "delayscript", FOFS(behaviorSet[BSET_DELAYED]), F_LSTRING }, //name of script to run
	{ "delayscripttime", FOFS(delayScriptTime), F_INT }, //name of script to run
	{ "blockedscript", FOFS(behaviorSet[BSET_BLOCKED]), F_LSTRING }, //name of script to run
	{ "ffirescript", FOFS(behaviorSet[BSET_FFIRE]), F_LSTRING }, //name of script to run
	{ "ffdeathscript", FOFS(behaviorSet[BSET_FFDEATH]), F_LSTRING }, //name of script to run
	{ "mindtrickscript", FOFS(behaviorSet[BSET_MINDTRICK]), F_LSTRING }, //name of script to run
	{ "script_targetname", FOFS(script_targetname), F_LSTRING }, //scripts look for this when "affecting"
	//For NPCs
	//{"playerTeam", FOFS(playerTeam), F_INT},
	//{"enemyTeam", FOFS(enemyTeam), F_INT},
	{ "NPC_targetname", FOFS(NPC_targetname), F_LSTRING },
	{ "NPC_target", FOFS(NPC_target), F_LSTRING },
	{ "NPC_target2", FOFS(target2), F_LSTRING }, //NPC_spawner only
	{ "NPC_target4", FOFS(target4), F_LSTRING }, //NPC_spawner only
	{ "NPC_type", FOFS(NPC_type), F_LSTRING },
	{ "ownername", FOFS(ownername), F_LSTRING },
	//for weapon_saber
	{ "saberType", FOFS(NPC_type), F_LSTRING },
	{ "saberColor", FOFS(NPC_targetname), F_LSTRING },
	{ "saberLeftHand", FOFS(alt_fire), F_INT },
	{ "saberSolo", FOFS(loopAnim), F_INT },
	{ "saberPitch", FOFS(random), F_FLOAT },
	//freaky camera shit
	{ "startRGBA", FOFS(startRGBA), F_VECTOR4 },
	{ "finalRGBA", FOFS(finalRGBA), F_VECTOR4 },
	//MCG - End

	{ "soundSet", FOFS(soundSet), F_LSTRING },
	{ "mass", FOFS(mass), F_FLOAT }, //really only used for pushable misc_model_breakables
	{ "icon", FOFS(radarIcon), F_LSTRING },

	//q3map stuff
	{ "scale", 0, F_IGNORE },
	{ "modelscale", 0, F_IGNORE },
	{ "modelscale_vec", 0, F_IGNORE },
	{ "style", 0, F_IGNORE },
	{ "lip", 0, F_IGNORE },
	{ "switch_style", 0, F_IGNORE },
	{ "height", 0, F_IGNORE },
	{ "noise", 0, F_IGNORE }, //SP_target_speaker
	{ "gravity", 0, F_IGNORE }, //SP_target_gravity_change

	{ "storyhead", 0, F_IGNORE }, //SP_target_level_change
	{ "tier_storyinfo", 0, F_IGNORE }, //SP_target_level_change
	{ "zoffset", 0, F_IGNORE }, //used by misc_model_static
	{ "music", 0, F_IGNORE }, //used by target_play_music
	{ "forcevisible", 0, F_IGNORE }, //for force sight on multiple model entities
	{ "redcrosshair", 0, F_IGNORE }, //for red crosshairs on breakables
	{ "nodelay", 0, F_IGNORE }, //for Reborn & Cultist NPCs

	{ nullptr }
};

using spawn_t = struct
{
#else
	{ "radius", FOFS(radius), F_FLOAT },
	{ "random", FOFS(random), F_FLOAT },
	{ "roffname", FOFS(roffname), F_STRING },
	{ "rofftarget", FOFS(rofftarget), F_STRING },
	{ "script_targetname", FOFS(script_targetname), F_STRING }, //scripts look for this when "affecting"
	{ "soundset", FOFS(soundSet), F_STRING },
	{ "spawnflags", FOFS(spawnflags), F_INT },
	{ "spawnscript", FOFS(behaviorSet[BSET_SPAWN]), F_STRING }, //name of script to run
	{ "speed", FOFS(speed), F_FLOAT },
	{ "target", FOFS(target), F_STRING },
	{ "target2", FOFS(target2), F_STRING },
	{ "target3", FOFS(target3), F_STRING },
	{ "target4", FOFS(target4), F_STRING },
	{ "target5", FOFS(target5), F_STRING },
	{ "target6", FOFS(target6), F_STRING },
	{ "targetname", FOFS(targetname), F_STRING },
	{ "targetshadername", FOFS(targetShaderName), F_STRING },
	{ "targetshadernewname", FOFS(targetShaderNewName), F_STRING },
	{ "team", FOFS(team), F_STRING },
	{ "teamnodmg", FOFS(teamnodmg), F_INT },
	{ "teamowner", FOFS(s.teamowner), F_INT },
	{ "teamuser", FOFS(alliedTeam), F_INT },
	{ "turfrange", FOFS(radius), F_FLOAT }, //SP's maps: how far a sand creature goes from where it was put
	{ "usescript", FOFS(behaviorSet[BSET_USE]), F_STRING }, //name of script to run
	{ "victoryscript", FOFS(behaviorSet[BSET_VICTORY]), F_STRING }, //name of script to run
	{ "wait", FOFS(wait), F_FLOAT },
};

typedef struct spawn_s
{
#endif
	const char* name;
	void (*spawn)(gentity_t* ent);
#ifdef SP_GAME
};
#else
} spawn_t;
#endif

void SP_info_player_start(gentity_t* ent);
void SP_trigger_bidirectional(gentity_t* ent);
void SP_trigger_entdist(gentity_t* self);
void SP_target_friction_change(gentity_t* self);
void SP_target_change_parm(gentity_t* self);
void SP_misc_teleporter(gentity_t* self);
void SP_misc_ns_turret(gentity_t* base);
void SP_laser_arm(gentity_t* base);
void SP_misc_camera_focus(gentity_t* self);
void SP_misc_camera_track(gentity_t* self);
void SP_misc_dlight(gentity_t* ent);
void SP_shooter_rocket(gentity_t* ent);
void SP_shooter_plasma(gentity_t* ent);
void SP_shooter_grenade(gentity_t* ent);
void SP_misc_replicator_item(gentity_t* ent);
void SP_CreatePuffSystem(gentity_t* ent);
void SP_object_cargo_barrel1(gentity_t* ent);
void SP_misc_radar_icon(gentity_t* self);
#ifdef SP_GAME
void SP_info_player_start_blue(gentity_t* ent);
void SP_info_player_start_red(gentity_t* ent);
void SP_info_player_deathmatch(gentity_t* ent);
#endif
void SP_info_player_duel(gentity_t* ent);
void SP_info_player_duel1(gentity_t* ent);
void SP_info_player_duel2(gentity_t* ent);
#ifndef SP_GAME
void SP_info_player_deathmatch(gentity_t* ent);
void SP_info_player_siegeteam1(gentity_t* ent);
void SP_info_player_siegeteam2(gentity_t* ent);
#endif
void SP_info_player_intermission(gentity_t* ent);
void SP_info_player_intermission_red(gentity_t* ent);
void SP_info_player_intermission_blue(gentity_t* ent);
#ifdef SP_GAME
void SP_info_player_siegeteam1(gentity_t* ent);
void SP_info_player_siegeteam2(gentity_t* ent);
#else
void SP_info_jedimaster_start(gentity_t* ent);
void SP_info_player_start_red(gentity_t* ent);
void SP_info_player_start_blue(gentity_t* ent);

void SP_info_siege_objective(gentity_t* ent);
void SP_info_siege_radaricon(gentity_t* ent);
void SP_info_siege_decomplete(gentity_t* ent);
void SP_target_siege_end(gentity_t* ent);
void SP_misc_siege_item(gentity_t* ent);
#endif

void SP_func_plat(gentity_t* ent);
void SP_func_static(gentity_t* ent);
void SP_func_rotating(gentity_t* ent);
void SP_func_bobbing(gentity_t* ent);
#ifdef SP_GAME
void SP_func_breakable(gentity_t* self);
void SP_func_glass(gentity_t* self);
#endif
void SP_func_pendulum(gentity_t* ent);
void SP_func_button(gentity_t* ent);
void SP_func_door(gentity_t* ent);
void SP_func_train(gentity_t* ent);
void SP_func_timer(gentity_t* self);
#ifdef SP_GAME
void SP_func_wall(gentity_t* ent);
void SP_func_usable(gentity_t* self);
void SP_rail_mover(gentity_t* self);
void SP_rail_track(gentity_t* self);
void SP_rail_lane(gentity_t* self);
#else
void SP_func_breakable(gentity_t* ent);
void SP_func_glass(gentity_t* ent);
void SP_func_usable(gentity_t* ent);
void SP_func_wall(gentity_t* ent);

void SP_trigger_lightningstrike(gentity_t* ent);
#endif

void SP_trigger_always(gentity_t* ent);
void SP_trigger_multiple(gentity_t* ent);
void SP_trigger_once(gentity_t* ent);
void SP_trigger_push(gentity_t* ent);
void SP_trigger_teleport(gentity_t* ent);
void SP_trigger_hurt(gentity_t* ent);
#ifdef SP_GAME
void SP_trigger_location(gentity_t* ent);
void SP_trigger_visible(gentity_t* self);
#endif
void SP_trigger_space(gentity_t* self);
void SP_trigger_shipboundary(gentity_t* self);
void SP_trigger_hyperspace(gentity_t* self);
void SP_trigger_asteroid_field(gentity_t* self);
#ifndef SP_GAME
void SP_trigger_visible(gentity_t* self);
void SP_trigger_location(gentity_t* self);

void SP_target_remove_powerups(gentity_t* ent);
#endif

void SP_target_give(gentity_t* ent);
void SP_target_delay(gentity_t* ent);
void SP_target_speaker(gentity_t* ent);
void SP_target_print(gentity_t* ent);
void SP_target_laser(gentity_t* self);
void SP_target_score(gentity_t* ent);
void SP_target_teleporter(gentity_t* ent);
void SP_target_relay(gentity_t* ent);
void SP_target_kill(gentity_t* ent);
void SP_target_position(gentity_t* ent);
void SP_target_location(gentity_t* ent);
#ifdef SP_GAME
void SP_target_push(gentity_t* ent);
void SP_target_random(gentity_t* self);
void SP_target_counter(gentity_t* self);
#else
void SP_target_counter(gentity_t* self);
void SP_target_random(gentity_t* self);
#endif
void SP_target_scriptrunner(gentity_t* self);
void SP_target_interest(gentity_t* self);
void SP_target_activate(gentity_t* self);
void SP_target_deactivate(gentity_t* self);
#ifdef SP_GAME
void SP_target_gravity_change(gentity_t* self);
#endif
void SP_target_level_change(gentity_t* self);
#ifdef SP_GAME
#endif
void SP_target_play_music(gentity_t* self);
#ifndef SP_GAME
void SP_target_push(gentity_t* ent);
#endif
void SP_target_autosave(gentity_t* self);
void SP_target_secret(gentity_t* self);

void SP_light(gentity_t* self);
void SP_info_null(gentity_t* self);
void SP_info_notnull(gentity_t* self);
#ifdef SP_GAME
void SP_path_corner(gentity_t* self);

#else
void SP_info_camp(gentity_t* self);
void SP_path_corner(gentity_t* self);
#endif
void SP_misc_teleporter_dest(gentity_t* self);
void SP_misc_model(gentity_t* ent);
void SP_misc_model_static(gentity_t* ent);
#ifdef SP_GAME
void SP_misc_turret(gentity_t* base);
void SP_misc_turretG2(gentity_t* base);
void SP_misc_ion_cannon(gentity_t* ent);
void SP_misc_maglock(gentity_t* ent);
void SP_misc_panel_turret(gentity_t* ent);
#else
void SP_misc_model_breakable(gentity_t* ent);
void SP_misc_G2model(gentity_t* ent);
void SP_misc_model_ghoul(gentity_t* ent); // g_misc.c (2026-11-19)
void SP_fx_target_beam(gentity_t* ent); // g_misc.c (2026-11-19)
void SP_fx_cloudlayer(gentity_t* ent); // g_misc.c (2026-11-19)
#endif
void SP_misc_model_welder(gentity_t* ent); // g_misc.c (2026-11-19)
void SP_misc_model_jabba_cam(gentity_t* ent); // g_misc.c (2026-11-19)

#ifdef SP_GAME
void SP_misc_model_shield_power_converter(gentity_t* ent);
void SP_misc_model_ammo_power_converter(gentity_t* ent);
void SP_misc_model_bomb_planted(gentity_t* ent);
void SP_misc_model_beacon(gentity_t* ent);

void SP_misc_shield_floor_unit(gentity_t* ent);
void SP_misc_ammo_floor_unit(gentity_t* ent);
#else
void SP_misc_sentry_turret(gentity_t* base); // g_items.c: one a map places (2026-11-19)
void SP_misc_portal_camera(gentity_t* ent);
void SP_misc_portal_surface(gentity_t* ent);
void SP_misc_weather_zone(gentity_t* ent);

void SP_misc_exploding_crate(gentity_t* ent);
void SP_misc_gas_tank(gentity_t* ent);
void SP_misc_trip_mine(gentity_t* ent);
#endif

void SP_misc_model_gun_rack(gentity_t* ent);
void SP_misc_model_ammo_rack(gentity_t* ent);
void SP_misc_model_cargo_small(gentity_t* ent);

#ifdef SP_GAME
void SP_misc_exploding_crate(gentity_t* ent);
void SP_misc_gas_tank(gentity_t* ent);
void SP_misc_crystal_crate(gentity_t* ent);
void SP_misc_atst_drivable(gentity_t* ent);

void SP_misc_model_breakable(gentity_t* ent); //stays as an ent
void SP_misc_model_ghoul(gentity_t* ent); //stays as an ent
// MP map entities in SP (2026-12-03, g_items.cpp)
void SP_misc_holocron(gentity_t* ent);
void SP_item_force_enlighten_light(gentity_t* ent);
void SP_item_force_enlighten_dark(gentity_t* ent);
void SP_item_force_boon(gentity_t* ent);
void SP_item_ysalimari(gentity_t* ent);
void SP_item_shield(gentity_t* ent);
void SP_item_medpac(gentity_t* ent);
void SP_misc_portal_camera(gentity_t* ent);
#else
void SP_misc_camera(gentity_t* self);
void SP_misc_spotlight(gentity_t* self);
void SP_misc_security_panel(gentity_t* self);
// Missions: t1_rail's rail system (g_rail.c, 2026-12-07)
void SP_rail_mover(gentity_t* ent);
void SP_rail_track(gentity_t* ent);
void SP_rail_lane(gentity_t* ent);
// Missions: SP-only entities of the JA / JO campaign maps (g_misc.c, Claude 2026-11-11)
void SP_item_security_key(gentity_t* self);
void SP_target_gravity_change(gentity_t* self);
void SP_misc_ion_cannon(gentity_t* self);
void SP_misc_atst_drivable(gentity_t* self);
void SP_holocron_force_push(gentity_t* self);
void SP_holocron_force_pull(gentity_t* self);
void SP_holocron_force_speed(gentity_t* self);
void SP_holocron_force_levitation(gentity_t* self);
void SP_misc_model_bomb_planted(gentity_t* ent);
void SP_misc_model_beacon(gentity_t* ent);
void SP_PAS(gentity_t* ent);
#endif

void SP_misc_bsp(gentity_t* ent);
void SP_terrain(gentity_t* ent);
#ifdef SP_GAME
void SP_misc_skyportal(gentity_t* ent);
#else
void SP_misc_crystal_crate(gentity_t* ent);

void SP_trigger_airspace(gentity_t* self);
#endif
void SP_misc_skyportal_orient(gentity_t* ent);

#ifdef SP_GAME
void SP_misc_portal_surface(gentity_t* ent);
void SP_misc_security_panel(gentity_t* ent);
void SP_misc_camera(gentity_t* ent);
void SP_misc_spotlight(gentity_t* ent);

void SP_misc_trip_mine(gentity_t* self);
void SP_PAS(gentity_t* ent);
#else
void SP_misc_skyportal(gentity_t* ent);

void SP_misc_ammo_floor_unit(gentity_t* ent);
void SP_misc_shield_floor_unit(gentity_t* ent);
void SP_misc_model_shield_power_converter(gentity_t* ent);
void SP_misc_model_ammo_power_converter(gentity_t* ent);
void SP_misc_model_health_power_converter(gentity_t* ent);

void SP_fx_runner(gentity_t* ent);
void SP_fx_explosion_trail(gentity_t* ent); // g_misc.c (2026-11-18)

void SP_target_screenshake(gentity_t* ent);
void SP_target_escapetrig(gentity_t* ent);

void SP_misc_maglock(gentity_t* self);

void SP_misc_faller(gentity_t* ent);

void SP_misc_holocron(gentity_t* ent);
void SP_Holocron(gentity_t* ent);

void SP_reference_tag(gentity_t* ent);
#endif
void SP_misc_weapon_shooter(gentity_t* self);

#ifdef SP_GAME
void SP_misc_weather_zone(gentity_t* ent);

void SP_misc_cubemap(gentity_t* ent);

//New spawn functions
void SP_reference_tag(gentity_t* ent);
#else
void SP_misc_cubemap(gentity_t* ent);
#endif

void SP_NPC_spawner(gentity_t* self);

void SP_NPC_Vehicle(gentity_t* self);
void SP_NPC_Player(gentity_t* self);
void SP_NPC_Kyle(gentity_t* self);
void SP_NPC_Lando(gentity_t* self);
void SP_NPC_Jan(gentity_t* self);
void SP_NPC_Luke(gentity_t* self);
#ifdef SP_GAME
void SP_NPC_MonMothma(gentity_t* self);
void SP_NPC_Rosh_Penin(gentity_t* self);
#else
void SP_NPC_Merchant(gentity_t* self);
void SP_NPC_MonMothma(gentity_t* self);
#endif
void SP_NPC_Tavion(gentity_t* self);
void SP_NPC_Tavion_New(gentity_t* self);
void SP_NPC_Alora(gentity_t* self);
void SP_NPC_Reelo(gentity_t* self);
void SP_NPC_Galak(gentity_t* self);
void SP_NPC_Desann(gentity_t* self);
#ifdef SP_GAME
void SP_NPC_Rax(gentity_t* self);
void SP_NPC_BobaFett(gentity_t* self);
void SP_NPC_BobaFett2(gentity_t* self);
void SP_NPC_BobaFett3(gentity_t* self);
void SP_NPC_BobaFett4(gentity_t* self);
void SP_NPC_Ragnos(gentity_t* self);
void SP_NPC_Lannik_Racto(gentity_t* self);
void SP_NPC_Kothos(gentity_t* self);
void SP_NPC_Chewbacca(gentity_t* self);
#endif
void SP_NPC_Bartender(gentity_t* self);
void SP_NPC_MorganKatarn(gentity_t* self);
void SP_NPC_Jedi(gentity_t* self);
void SP_NPC_Prisoner(gentity_t* self);
#ifdef SP_GAME
void SP_NPC_Merchant(gentity_t* self);
#endif
void SP_NPC_Rebel(gentity_t* self);
void SP_NPC_Human_Merc(gentity_t* self);
void SP_NPC_Stormtrooper(gentity_t* self);
void SP_NPC_StormtrooperOfficer(gentity_t* self);
#ifdef SP_GAME
void SP_NPC_Tie_Pilot(gentity_t* self);
void SP_NPC_Snowtrooper(gentity_t* self);
void SP_NPC_RocketTrooper(gentity_t* self);
void SP_NPC_HazardTrooper(gentity_t* self);
#else
void SP_NPC_Snowtrooper(gentity_t* self);
void SP_NPC_Tie_Pilot(gentity_t* self);
#endif
void SP_NPC_Ugnaught(gentity_t* self);
void SP_NPC_Jawa(gentity_t* self);
void SP_NPC_Gran(gentity_t* self);
#ifndef SP_GAME
void SP_NPC_RocketTrooper(gentity_t* self);
#endif
void SP_NPC_Rodian(gentity_t* self);
void SP_NPC_Weequay(gentity_t* self);
void SP_NPC_Trandoshan(gentity_t* self);
void SP_NPC_Tusken(gentity_t* self);
void SP_NPC_Noghri(gentity_t* self);
void SP_NPC_SwampTrooper(gentity_t* self);
void SP_NPC_Imperial(gentity_t* self);
void SP_NPC_ImpWorker(gentity_t* self);
void SP_NPC_BespinCop(gentity_t* self);
#ifdef SP_GAME
void SP_NPC_Reborn(gentity_t* self);
void SP_NPC_Reborn_New(gentity_t* self);
void SP_NPC_Cultist(gentity_t* self);
void SP_NPC_Cultist_Saber(gentity_t* self);
void SP_NPC_Cultist_Saber_Powers(gentity_t* self);
void SP_NPC_Cultist_Destroyer(gentity_t* self);
void SP_NPC_Cultist_Commando(gentity_t* self);
#else
void SP_NPC_BobaFett(gentity_t* self);
void SP_NPC_BobaFett2(gentity_t* self);
void SP_NPC_BobaFett3(gentity_t* self);
void SP_NPC_BobaFett4(gentity_t* self);
void SP_NPC_Reborn(gentity_t* self);
#endif
void SP_NPC_ShadowTrooper(gentity_t* self);
#ifdef SP_GAME
void SP_NPC_Saboteur(gentity_t* self);
#endif
void SP_NPC_Monster_Murjj(gentity_t* self);
void SP_NPC_Monster_Swamp(gentity_t* self);
void SP_NPC_Monster_Howler(gentity_t* self);
#ifdef SP_GAME
void SP_NPC_Monster_Rancor(gentity_t* self);
void SP_NPC_Monster_Mutant_Rancor(gentity_t* self);
void SP_NPC_Monster_Wampa(gentity_t* self);
#endif
void SP_NPC_Monster_Claw(gentity_t* self);
void SP_NPC_Monster_Glider(gentity_t* self);
void SP_NPC_Monster_Flier2(gentity_t* self);
void SP_NPC_Monster_Lizard(gentity_t* self);
void SP_NPC_Monster_Fish(gentity_t* self);
#ifndef SP_GAME
void SP_NPC_Monster_Wampa(gentity_t* self);
void SP_NPC_Monster_Rancor(gentity_t* self);
void SP_NPC_Monster_Mutant_Rancor(gentity_t* self);
#endif
void SP_NPC_Monster_Sand_Creature(gentity_t* self);
void SP_NPC_MineMonster(gentity_t* self);
void SP_NPC_Droid_Interrogator(gentity_t* self);
void SP_NPC_Droid_Probe(gentity_t* self);
void SP_NPC_Droid_Mark1(gentity_t* self);
void SP_NPC_Droid_Mark2(gentity_t* self);
void SP_NPC_Droid_ATST(gentity_t* self);
void SP_NPC_Droid_Seeker(gentity_t* self);
void SP_NPC_Droid_Remote(gentity_t* self);
void SP_NPC_Droid_Sentry(gentity_t* self);
void SP_NPC_Droid_Gonk(gentity_t* self);
void SP_NPC_Droid_Mouse(gentity_t* self);
void SP_NPC_Droid_R2D2(gentity_t* self);
void SP_NPC_Droid_R5D2(gentity_t* self);
void SP_NPC_Droid_Protocol(gentity_t* self);
#ifdef SP_GAME
void SP_NPC_Droid_Assassin(gentity_t* self);
void SP_NPC_Droid_Saber(gentity_t* self);
void SP_NPC_Sith(gentity_t* self);
#else
void SP_NPC_Chewbacca(gentity_t* self);
void SP_NPC_Rosh_Penin(gentity_t* self);
void SP_NPC_Saboteur(gentity_t* self);
void SP_NPC_Rax(gentity_t* self);
void SP_NPC_Kothos(gentity_t* self);
void SP_NPC_Droid_Saber(gentity_t* self);
void SP_NPC_Lannik_Racto(gentity_t* self);
void SP_NPC_Droid_Assassin(gentity_t* self);

void SP_NPC_Reborn_New(gentity_t* self);
void SP_NPC_Cultist(gentity_t* self);
void SP_NPC_Ragnos(gentity_t* self); // 2026-12-03, from SP
void SP_NPC_Sith(gentity_t* self);
void SP_NPC_Cultist_Saber(gentity_t* self);
void SP_NPC_Cultist_Saber_Powers(gentity_t* self);
void SP_NPC_Cultist_Destroyer(gentity_t* self);
void SP_NPC_Cultist_Commando(gentity_t* self);
void SP_NPC_HazardTrooper(gentity_t* self);
#endif

void SP_waypoint(gentity_t* ent);
void SP_waypoint_small(gentity_t* ent);
void SP_waypoint_navgoal(gentity_t* ent);
void SP_waypoint_navgoal_8(gentity_t* ent);
void SP_waypoint_navgoal_4(gentity_t* ent);
void SP_waypoint_navgoal_2(gentity_t* ent);
void SP_waypoint_navgoal_1(gentity_t* ent);

#ifdef SP_GAME
void SP_fx_runner(gentity_t* ent);
void SP_fx_explosion_trail(gentity_t* ent);
void SP_fx_target_beam(gentity_t* ent);
void SP_fx_cloudlayer(gentity_t* ent);

void SP_CreateSnow(gentity_t* ent);
void SP_CreateRain(gentity_t* ent);
#endif
void SP_CreateWind(gentity_t* ent);
void SP_CreateWindZone(gentity_t* ent);

#ifdef SP_GAME
void SP_CreateLava(gentity_t* ent);
// Added 10/20/02 by Aurelio Reis


void SP_point_combat(gentity_t* self);

void SP_emplaced_eweb(gentity_t* self);
void SP_emplaced_gun(gentity_t* self);

spawn_t spawns[] = {
	{ "info_player_start", SP_info_player_start },
	{ "info_player_start_blue", SP_info_player_start_blue },
	{ "info_player_start_red", SP_info_player_start_red },
#else
void SP_CreateSpaceDust(gentity_t* ent);
void SP_CreateSnow(gentity_t* ent);
void SP_CreateRain(gentity_t* ent);
void SP_CreateWeather(gentity_t* ent);
void SP_CreateLava(gentity_t* ent);

void SP_point_combat(gentity_t* self);

void SP_shooter_blaster(gentity_t* ent);

void SP_team_CTF_redplayer(gentity_t* ent);
void SP_team_CTF_blueplayer(gentity_t* ent);

void SP_team_CTF_redspawn(gentity_t* ent);
void SP_team_CTF_bluespawn(gentity_t* ent);

void SP_misc_turret(gentity_t* ent);
void SP_misc_turretG2(gentity_t* base);
void SP_misc_panel_turret(gentity_t* ent);

static void SP_item_botroam(gentity_t* ent)
{}

static void SP_gametype_item(gentity_t* ent)
{
	gitem_t* item = NULL;
	char* value = NULL;
	int team = -1;

	G_SpawnString("teamfilter", "", &value);

	G_SetOrigin(ent, ent->s.origin);

	// If a team filter is set then override any team settings for the spawns
	if (level.mTeamFilter[0])
	{
		if (Q_stricmp(level.mTeamFilter, "red") == 0)
		{
			team = TEAM_RED;
		}
		else if (Q_stricmp(level.mTeamFilter, "blue") == 0)
		{
			team = TEAM_BLUE;
		}
	}

	if (ent->targetname && ent->targetname[0])
	{
		if (team != -1)
		{
			if (strstr(ent->targetname, "flag"))
			{
				if (team == TEAM_RED)
				{
					item = BG_FindItem("team_CTF_redflag");
				}
				else
				{
					//blue
					item = BG_FindItem("team_CTF_blueflag");
				}
			}
		}
		else if (strstr(ent->targetname, "red_flag"))
		{
			item = BG_FindItem("team_CTF_redflag");
		}
		else if (strstr(ent->targetname, "blue_flag"))
		{
			item = BG_FindItem("team_CTF_blueflag");
		}
		else
		{
			item = NULL;
		}

		if (item)
		{
			ent->targetname = NULL;
			ent->classname = item->classname;
			G_SpawnItem(ent, item);
		}
	}
}

void SP_emplaced_gun(gentity_t* ent);
extern void SP_emplaced_eweb(gentity_t* ent);

spawn_t spawns[] = {
	{ "emplaced_gun", SP_emplaced_gun },
	{ "func_bobbing", SP_func_bobbing },
	{ "func_breakable", SP_func_breakable },
	{ "func_button", SP_func_button },
	{ "func_door", SP_func_door },
	{ "func_glass", SP_func_glass },
	{ "func_group", SP_info_null },
	{ "func_pendulum", SP_func_pendulum },
	{ "func_plat", SP_func_plat },
	{ "func_rotating", SP_func_rotating },
	{ "func_static", SP_func_static },
	{ "func_timer", SP_func_timer }, // rename trigger_timer?
	{ "func_train", SP_func_train },
	{ "func_usable", SP_func_usable },
	{ "func_wall", SP_func_wall },
	{ "fx_rain", SP_CreateRain },
	{ "fx_explosion_trail", SP_fx_explosion_trail },
	{ "fx_runner", SP_fx_runner },
	{ "fx_snow", SP_CreateSnow },
	{ "fx_spacedust", SP_CreateSpaceDust },
	{ "fx_wind", SP_CreateWind },
	{ "fx_wind_zone", SP_CreateWindZone },
	{ "fx_lava", SP_CreateLava },
	{ "gametype_item", SP_gametype_item },
	{ "info_camp", SP_info_camp },
	{ "info_jedimaster_start", SP_info_jedimaster_start },
	{ "info_notnull", SP_info_notnull }, // use target_position instead
	{ "info_null", SP_info_null },
#endif
	{ "info_player_deathmatch", SP_info_player_deathmatch },
	{ "info_player_duel", SP_info_player_duel },
	{ "info_player_duel1", SP_info_player_duel1 },
	{ "info_player_duel2", SP_info_player_duel2 },
	{ "info_player_intermission", SP_info_player_intermission },
	{ "info_player_intermission_blue", SP_info_player_intermission_blue },
	{ "info_player_intermission_red", SP_info_player_intermission_red },
	{ "info_player_siegeteam1", SP_info_player_siegeteam1 },
	{ "info_player_siegeteam2", SP_info_player_siegeteam2 },

#ifdef SP_GAME
	{ "func_plat", SP_func_plat },
	{ "func_button", SP_func_button },
	{ "func_door", SP_func_door },
	{ "func_static", SP_func_static },
	{ "func_rotating", SP_func_rotating },
	{ "func_bobbing", SP_func_bobbing },
	{ "func_breakable", SP_func_breakable },
	{ "func_pendulum", SP_func_pendulum },
	{ "func_train", SP_func_train },
	{ "func_timer", SP_func_timer }, // rename trigger_timer?
	{ "func_wall", SP_func_wall },
	{ "func_usable", SP_func_usable },
	{ "func_glass", SP_func_glass },

	{ "rail_mover", SP_rail_mover },
	{ "rail_track", SP_rail_track },
	{ "rail_lane", SP_rail_lane },

	{ "trigger_always", SP_trigger_always },
	{ "trigger_multiple", SP_trigger_multiple },
	{ "trigger_once", SP_trigger_once },
	{ "trigger_push", SP_trigger_push },
	{ "trigger_teleport", SP_trigger_teleport },
	{ "trigger_hurt", SP_trigger_hurt },
	{ "trigger_bidirectional", SP_trigger_bidirectional },
	{ "trigger_entdist", SP_trigger_entdist },
	{ "trigger_location", SP_trigger_location },
	{ "trigger_visible", SP_trigger_visible },
	{ "trigger_space", SP_trigger_space },
	{ "trigger_shipboundary", SP_trigger_shipboundary },
	{ "trigger_hyperspace", SP_trigger_hyperspace },
	{ "trigger_asteroid_field", SP_trigger_asteroid_field },

	{ "target_give", SP_target_give },
	{ "target_delay", SP_target_delay },
	{ "target_speaker", SP_target_speaker },
	{ "target_print", SP_target_print },
	{ "target_laser", SP_target_laser },
	{ "target_score", SP_target_score },
	{ "target_teleporter", SP_target_teleporter },
	{ "target_relay", SP_target_relay },
	{ "target_kill", SP_target_kill },
	{ "target_position", SP_target_position },
	{ "target_location", SP_target_location },
	{ "target_push", SP_target_push },
	{ "target_random", SP_target_random },
	{ "target_counter", SP_target_counter },
	{ "target_scriptrunner", SP_target_scriptrunner },
	{ "target_interest", SP_target_interest },
	{ "target_activate", SP_target_activate },
	{ "target_deactivate", SP_target_deactivate },
	{ "target_gravity_change", SP_target_gravity_change },
	{ "target_friction_change", SP_target_friction_change },
	{ "target_level_change", SP_target_level_change },
	{ "target_change_parm", SP_target_change_parm },
	{ "target_play_music", SP_target_play_music },
	{ "target_autosave", SP_target_autosave },
	{ "target_secret", SP_target_secret },

	{ "light", SP_light },
	{ "info_null", SP_info_null },
	{ "func_group", SP_info_null },
	{ "info_notnull", SP_info_notnull }, // use target_position instead
	{ "path_corner", SP_path_corner },

	{ "misc_teleporter", SP_misc_teleporter },
	{ "misc_teleporter_dest", SP_misc_teleporter_dest },
	{ "misc_model", SP_misc_model },
	{ "misc_model_static", SP_misc_model_static },
	{ "misc_turret", SP_misc_turret },
	{ "misc_turretG2",SP_misc_turretG2 },
	{ "misc_ns_turret", SP_misc_ns_turret },
	{ "misc_laser_arm", SP_laser_arm },
	{ "misc_ion_cannon", SP_misc_ion_cannon },
	{ "misc_sentry_turret", SP_PAS },
	{ "misc_maglock", SP_misc_maglock },
	{ "misc_weapon_shooter", SP_misc_weapon_shooter },
	{ "misc_weather_zone", SP_misc_weather_zone },

	{ "misc_model_ghoul", SP_misc_model_ghoul },
	{ "misc_model_breakable", SP_misc_model_breakable },
	{ "misc_portal_surface", SP_misc_portal_surface },
	{ "misc_portal_camera", SP_misc_portal_camera },

	{ "misc_bsp", SP_misc_bsp },
	{ "terrain", SP_terrain },
	{ "misc_skyportal", SP_misc_skyportal },
	{ "misc_skyportal_orient", SP_misc_skyportal_orient },

	{ "misc_camera_focus", SP_misc_camera_focus },
	{ "misc_camera_track", SP_misc_camera_track },
	{ "misc_dlight", SP_misc_dlight },
	{ "misc_replicator_item", SP_misc_replicator_item },
	{ "misc_trip_mine", SP_misc_trip_mine },
	{ "misc_security_panel", SP_misc_security_panel },
	{ "misc_camera", SP_misc_camera },
	{ "misc_spotlight", SP_misc_spotlight },
	{ "misc_panel_turret", SP_misc_panel_turret },
#else
	{ "info_player_start", SP_info_player_start },
	{ "info_player_start_blue", SP_info_player_start_blue },
	{ "info_player_start_red", SP_info_player_start_red },
	{ "info_siege_decomplete", SP_info_siege_decomplete },
	{ "info_siege_objective", SP_info_siege_objective },
	{ "info_siege_radaricon", SP_info_siege_radaricon },
	{ "item_botroam", SP_item_botroam },
	{ "light", SP_light },
	{ "misc_ammo_floor_unit", SP_misc_ammo_floor_unit },
	{ "misc_bsp", SP_misc_bsp },
	{ "misc_cubemap", SP_misc_cubemap },
	{ "misc_faller", SP_misc_faller },
	{ "misc_G2model", SP_misc_G2model },
	{ "misc_model_ghoul", SP_misc_model_ghoul },
#endif
	{ "misc_model_welder", SP_misc_model_welder },
	{ "misc_model_jabba_cam", SP_misc_model_jabba_cam },
#ifdef SP_GAME
	{ "misc_model_shield_power_converter", SP_misc_model_shield_power_converter },
#else
	{ "fx_target_beam", SP_fx_target_beam },
	{ "fx_cloudlayer", SP_fx_cloudlayer },
	{ "misc_holocron", SP_misc_holocron },
	{ "holocron", SP_Holocron },
	{ "misc_maglock", SP_misc_maglock },
	{ "misc_model", SP_misc_model },
#endif
	{ "misc_model_ammo_power_converter", SP_misc_model_ammo_power_converter },
#ifdef SP_GAME
	{ "misc_model_bomb_planted", SP_misc_model_bomb_planted },
	{ "misc_model_beacon", SP_misc_model_beacon },
	{ "misc_shield_floor_unit", SP_misc_shield_floor_unit },
	{ "misc_ammo_floor_unit", SP_misc_ammo_floor_unit },
#else
	{ "misc_model_breakable", SP_misc_model_breakable },
	{ "misc_model_health_power_converter", SP_misc_model_health_power_converter },
	{ "misc_model_shield_power_converter", SP_misc_model_shield_power_converter },
	{ "misc_exploding_crate", SP_misc_exploding_crate },
	{ "misc_crystal_crate", SP_misc_crystal_crate },
	{ "misc_gas_tank", SP_misc_gas_tank },
	{ "misc_trip_mine", SP_misc_trip_mine },
#endif

	{ "misc_model_gun_rack", SP_misc_model_gun_rack },
	{ "misc_model_ammo_rack", SP_misc_model_ammo_rack },
	{ "misc_model_cargo_small", SP_misc_model_cargo_small },

#ifdef SP_GAME
	{ "misc_exploding_crate", SP_misc_exploding_crate },
	{ "misc_gas_tank", SP_misc_gas_tank },
	{ "misc_crystal_crate", SP_misc_crystal_crate },
#else
	{ "misc_camera", SP_misc_camera },
	{ "misc_spotlight", SP_misc_spotlight },
	{ "misc_security_panel", SP_misc_security_panel },
	{ "item_security_key", SP_item_security_key }, // (Missions: cairn_dock1)
	{ "target_gravity_change", SP_target_gravity_change }, // (Missions: doom_shields)
	{ "misc_ion_cannon", SP_misc_ion_cannon }, // (Missions: hoth2, artus_topside)
#endif
	{ "misc_atst_drivable", SP_misc_atst_drivable }, // (Missions: t2_dpred, yavin_canyon, yavin_swamp)

#ifdef SP_GAME
	{ "misc_cubemap", SP_misc_cubemap },

	{ "shooter_rocket", SP_shooter_rocket },
	{ "shooter_grenade", SP_shooter_grenade },
	{ "shooter_plasma", SP_shooter_plasma },
#else
	{ "holocron_force_push", SP_holocron_force_push }, // (Missions: yavin_trial force training)
	{ "holocron_force_pull", SP_holocron_force_pull },
	{ "holocron_force_speed", SP_holocron_force_speed },
	{ "holocron_force_levitation", SP_holocron_force_levitation },
	{ "misc_model_bomb_planted", SP_misc_model_bomb_planted },
	{ "misc_model_beacon", SP_misc_model_beacon },
	{ "misc_sentry_turret", SP_misc_sentry_turret }, // (2026-11-19: not SP_PAS, the deployed one)
	{ "misc_model_static", SP_misc_model_static },
	{ "misc_portal_camera", SP_misc_portal_camera },
	{ "misc_portal_surface", SP_misc_portal_surface },
	{ "misc_shield_floor_unit", SP_misc_shield_floor_unit },
	{ "misc_siege_item", SP_misc_siege_item },
	{ "misc_skyportal", SP_misc_skyportal },
	{ "misc_skyportal_orient", SP_misc_skyportal_orient },
	{ "misc_teleporter_dest", SP_misc_teleporter_dest },
	{ "misc_turret", SP_misc_turret },
	{ "misc_turretG2", SP_misc_turretG2 },
	{ "misc_panel_turret", SP_misc_panel_turret },
	{ "misc_weapon_shooter", SP_misc_weapon_shooter },
	{ "misc_weather_zone", SP_misc_weather_zone },
	{ "npc_alora", SP_NPC_Alora },
	{ "npc_bartender", SP_NPC_Bartender },
	{ "npc_bespincop", SP_NPC_BespinCop },
	{ "npc_BobaFett", SP_NPC_BobaFett },
	{ "npc_BobaFett2", SP_NPC_BobaFett2 },
	{ "npc_BobaFett3", SP_NPC_BobaFett3 },
	{ "npc_BobaFett4", SP_NPC_BobaFett4 },
	{ "npc_colombian_emplacedgunner", SP_NPC_ShadowTrooper },
	{ "npc_colombian_rebel", SP_NPC_Reborn },
	{ "npc_colombian_soldier", SP_NPC_Reborn },
	{ "npc_cultist", SP_NPC_Cultist },
	{ "npc_ragnos", SP_NPC_Ragnos },
	{ "npc_sith", SP_NPC_Sith },
	{ "npc_cultist_commando", SP_NPC_Cultist_Commando },
	{ "npc_cultist_destroyer", SP_NPC_Cultist_Destroyer },
	{ "npc_cultist_saber", SP_NPC_Cultist_Saber },
	{ "npc_cultist_saber_powers", SP_NPC_Cultist_Saber_Powers },
	{ "npc_desann", SP_NPC_Desann },
	{ "npc_droid_atst", SP_NPC_Droid_ATST },
	{ "npc_droid_gonk", SP_NPC_Droid_Gonk },
	{ "npc_droid_interrogator", SP_NPC_Droid_Interrogator },
	{ "npc_droid_mark1", SP_NPC_Droid_Mark1 },
	{ "npc_droid_mark2", SP_NPC_Droid_Mark2 },
	{ "npc_droid_mouse", SP_NPC_Droid_Mouse },
	{ "npc_droid_probe", SP_NPC_Droid_Probe },
	{ "npc_droid_protocol", SP_NPC_Droid_Protocol },
	{ "npc_droid_r2d2", SP_NPC_Droid_R2D2 },
	{ "npc_droid_r5d2", SP_NPC_Droid_R5D2 },
	{ "npc_droid_remote", SP_NPC_Droid_Remote },
	{ "npc_droid_seeker", SP_NPC_Droid_Seeker },
	{ "npc_droid_sentry", SP_NPC_Droid_Sentry },
	{ "npc_galak", SP_NPC_Galak },
	{ "npc_gran", SP_NPC_Gran },
	{ "npc_RocketTrooper", SP_NPC_RocketTrooper },
	{ "npc_human_merc", SP_NPC_Human_Merc },
	{ "npc_imperial", SP_NPC_Imperial },
	{ "npc_impworker", SP_NPC_ImpWorker },
	{ "npc_jan", SP_NPC_Jan },
	{ "npc_jawa", SP_NPC_Jawa },
	{ "npc_jedi", SP_NPC_Jedi },
	{ "npc_kyle", SP_NPC_Kyle },
	{ "npc_lando", SP_NPC_Lando },
	{ "npc_luke", SP_NPC_Luke },
	{ "npc_Merchant", SP_NPC_Merchant },
	{ "npc_manuel_vergara_rmg", SP_NPC_Desann },
	{ "npc_minemonster", SP_NPC_MineMonster },
	{ "npc_monmothma", SP_NPC_MonMothma },
	{ "npc_monster_claw", SP_NPC_Monster_Claw },
	{ "npc_monster_fish", SP_NPC_Monster_Fish },
	{ "npc_monster_flier2", SP_NPC_Monster_Flier2 },
	{ "npc_monster_glider", SP_NPC_Monster_Glider },
	{ "npc_monster_howler", SP_NPC_Monster_Howler },
	{ "npc_monster_lizard", SP_NPC_Monster_Lizard },
	{ "npc_monster_murjj", SP_NPC_Monster_Murjj },
	{ "npc_monster_mutant_rancor", SP_NPC_Monster_Mutant_Rancor },
	{ "npc_monster_rancor", SP_NPC_Monster_Rancor },
	{ "npc_Monster_Sand_Creature", SP_NPC_Monster_Sand_Creature },
	{ "npc_monster_swamp", SP_NPC_Monster_Swamp },
	{ "npc_monster_wampa", SP_NPC_Monster_Wampa },
	{ "npc_morgankatarn", SP_NPC_MorganKatarn },
	{ "npc_noghri", SP_NPC_Noghri },
	{ "npc_prisoner", SP_NPC_Prisoner },
	{ "npc_rebel", SP_NPC_Rebel },
	{ "npc_reborn", SP_NPC_Reborn },
	{ "npc_reborn_new", SP_NPC_Reborn_New },
	{ "npc_reelo", SP_NPC_Reelo },
	{ "npc_rodian", SP_NPC_Rodian },
	{ "npc_shadowtrooper", SP_NPC_ShadowTrooper },
	{ "npc_snowtrooper", SP_NPC_Snowtrooper },
	{ "npc_spawner", SP_NPC_spawner },
	{ "npc_stormtrooper", SP_NPC_Stormtrooper },
	{ "npc_stormtrooperofficer", SP_NPC_StormtrooperOfficer },
	{ "npc_swamptrooper", SP_NPC_SwampTrooper },
	{ "npc_tavion", SP_NPC_Tavion },
	{ "npc_tavion_new", SP_NPC_Tavion_New },
	{ "npc_tie_pilot", SP_NPC_Tie_Pilot },
	{ "npc_trandoshan", SP_NPC_Trandoshan },
	{ "npc_tusken", SP_NPC_Tusken },
	{ "npc_ugnaught", SP_NPC_Ugnaught },
	{ "npc_vehicle", SP_NPC_Vehicle },
	{ "npc_Player", SP_NPC_Player },
	{ "npc_weequay", SP_NPC_Weequay },
	{ "npc_Chewbacca", SP_NPC_Chewbacca },
	{ "npc_Rosh_Penin", SP_NPC_Rosh_Penin },
	{ "npc_Saboteur", SP_NPC_Saboteur },
	{ "npc_Rax", SP_NPC_Rax },
	{ "npc_Kothos", SP_NPC_Kothos },
	{ "npc_Droid_Saber", SP_NPC_Droid_Saber },
	{ "npc_Lannik_Racto", SP_NPC_Lannik_Racto },
	{ "npc_Droid_Assassin", SP_NPC_Droid_Assassin },
	{ "npc_Human_Merc", SP_NPC_Human_Merc },
	{ "npc_HazardTrooper", SP_NPC_HazardTrooper },
	{ "path_corner", SP_path_corner },
	{ "point_combat", SP_point_combat },
	{ "rail_lane", SP_rail_lane },
	{ "rail_mover", SP_rail_mover },
	{ "rail_track", SP_rail_track },
#endif

	{ "ref_tag", SP_reference_tag },
	{ "ref_tag_huge", SP_reference_tag }, // MP maps: the same tag, only drawn bigger in the editor

#ifdef SP_GAME
	//new NPC ents
	{ "NPC_spawner", SP_NPC_spawner },

	{ "NPC_Vehicle", SP_NPC_Vehicle },
	{ "NPC_Player", SP_NPC_Player },
	{ "NPC_Kyle", SP_NPC_Kyle },
	{ "NPC_Lando", SP_NPC_Lando },
	{ "NPC_Jan", SP_NPC_Jan },
	{ "NPC_Luke", SP_NPC_Luke },
	{ "NPC_MonMothma", SP_NPC_MonMothma },
	{ "NPC_Rosh_Penin", SP_NPC_Rosh_Penin },
	{ "NPC_Tavion", SP_NPC_Tavion },
	{ "NPC_Tavion_New", SP_NPC_Tavion_New },
	{ "NPC_Alora", SP_NPC_Alora },
	{ "NPC_Reelo", SP_NPC_Reelo },
	{ "NPC_Galak", SP_NPC_Galak },
	{ "NPC_Desann", SP_NPC_Desann },
	{ "NPC_Rax", SP_NPC_Rax },
	{ "NPC_BobaFett", SP_NPC_BobaFett },
	{ "NPC_BobaFett2", SP_NPC_BobaFett2 },
	{ "NPC_BobaFett3", SP_NPC_BobaFett3 },
	{ "NPC_BobaFett4", SP_NPC_BobaFett4 },
	{ "NPC_Ragnos", SP_NPC_Ragnos },
	{ "NPC_Lannik_Racto", SP_NPC_Lannik_Racto },
	{ "NPC_Kothos", SP_NPC_Kothos },
	{ "NPC_Chewbacca", SP_NPC_Chewbacca },
	{ "NPC_Bartender", SP_NPC_Bartender },
	{ "NPC_MorganKatarn", SP_NPC_MorganKatarn },
	{ "NPC_Jedi", SP_NPC_Jedi },
	{ "NPC_Prisoner", SP_NPC_Prisoner },
	{ "NPC_Merchant", SP_NPC_Merchant },
	{ "NPC_Rebel", SP_NPC_Rebel },
	{ "NPC_Human_Merc", SP_NPC_Human_Merc },
	{ "NPC_Stormtrooper", SP_NPC_Stormtrooper },
	{ "NPC_StormtrooperOfficer", SP_NPC_StormtrooperOfficer },
	{ "NPC_Tie_Pilot", SP_NPC_Tie_Pilot },
	{ "NPC_Snowtrooper", SP_NPC_Snowtrooper },
	{ "NPC_RocketTrooper", SP_NPC_RocketTrooper },
	{ "NPC_HazardTrooper", SP_NPC_HazardTrooper },

	{ "NPC_Ugnaught", SP_NPC_Ugnaught },
	{ "NPC_Jawa", SP_NPC_Jawa },
	{ "NPC_Gran", SP_NPC_Gran },
	{ "NPC_Rodian", SP_NPC_Rodian },
	{ "NPC_Weequay", SP_NPC_Weequay },
	{ "NPC_Trandoshan", SP_NPC_Trandoshan },
	{ "NPC_Tusken", SP_NPC_Tusken },
	{ "NPC_Noghri", SP_NPC_Noghri },
	{ "NPC_SwampTrooper", SP_NPC_SwampTrooper },
	{ "NPC_Imperial", SP_NPC_Imperial },
	{ "NPC_ImpWorker", SP_NPC_ImpWorker },
	{ "NPC_BespinCop", SP_NPC_BespinCop },
	{ "NPC_Reborn", SP_NPC_Reborn },
	{ "NPC_Reborn_New", SP_NPC_Reborn_New },
	{ "NPC_Cultist", SP_NPC_Cultist },
	{ "NPC_Cultist_Saber", SP_NPC_Cultist_Saber },
	{ "NPC_Cultist_Saber_Powers", SP_NPC_Cultist_Saber_Powers },
	{ "NPC_Cultist_Destroyer", SP_NPC_Cultist_Destroyer },
	{ "NPC_Cultist_Commando", SP_NPC_Cultist_Commando },
	{ "NPC_ShadowTrooper", SP_NPC_ShadowTrooper },
	{ "NPC_Saboteur", SP_NPC_Saboteur },
	{ "NPC_Monster_Murjj", SP_NPC_Monster_Murjj },
	{ "NPC_Monster_Swamp", SP_NPC_Monster_Swamp },
	{ "NPC_Monster_Howler", SP_NPC_Monster_Howler },
	{ "NPC_Monster_Rancor", SP_NPC_Monster_Rancor },
	{ "NPC_Monster_Mutant_Rancor", SP_NPC_Monster_Mutant_Rancor },
	{ "NPC_Monster_Wampa", SP_NPC_Monster_Wampa },
	{ "NPC_MineMonster", SP_NPC_MineMonster },
	{ "NPC_Monster_Claw", SP_NPC_Monster_Claw },
	{ "NPC_Monster_Glider", SP_NPC_Monster_Glider },
	{ "NPC_Monster_Flier2", SP_NPC_Monster_Flier2 },
	{ "NPC_Monster_Lizard", SP_NPC_Monster_Lizard },
	{ "NPC_Monster_Fish", SP_NPC_Monster_Fish },
	{ "NPC_Monster_Sand_Creature", SP_NPC_Monster_Sand_Creature },
	{ "NPC_Droid_Interrogator", SP_NPC_Droid_Interrogator },
	{ "NPC_Droid_Probe", SP_NPC_Droid_Probe },
	{ "NPC_Droid_Mark1", SP_NPC_Droid_Mark1 },
	{ "NPC_Droid_Mark2", SP_NPC_Droid_Mark2 },
	{ "NPC_Droid_ATST", SP_NPC_Droid_ATST },
	{ "NPC_Droid_Seeker", SP_NPC_Droid_Seeker },
	{ "NPC_Droid_Remote", SP_NPC_Droid_Remote },
	{ "NPC_Droid_Sentry", SP_NPC_Droid_Sentry },
	{ "NPC_Droid_Gonk", SP_NPC_Droid_Gonk },
	{ "NPC_Droid_Mouse", SP_NPC_Droid_Mouse },
	{ "NPC_Droid_R2D2", SP_NPC_Droid_R2D2 },
	{ "NPC_Droid_R5D2", SP_NPC_Droid_R5D2 },
	{ "NPC_Droid_Protocol", SP_NPC_Droid_Protocol },
	{ "NPC_Droid_Assassin", SP_NPC_Droid_Assassin },
	{ "NPC_Droid_Saber", SP_NPC_Droid_Saber },

	//rwwFIXMEFIXME: Faked for testing NPCs (another other things) in RMG with sof2 assets
	{ "NPC_Colombian_Soldier", SP_NPC_Reborn },
	{ "NPC_Colombian_Rebel", SP_NPC_Reborn },
	{ "NPC_Colombian_EmplacedGunner", SP_NPC_ShadowTrooper },
	{ "NPC_Manuel_Vergara_RMG", SP_NPC_Desann },
	{ "NPC_Sith", SP_NPC_Sith },

	{ "waypoint", SP_waypoint },
	{ "waypoint_small", SP_waypoint_small },
#else
	{ "shooter_blaster", SP_shooter_blaster },
	{ "target_activate", SP_target_activate },
	{ "target_autosave", SP_target_autosave },
	{ "target_counter", SP_target_counter },
	{ "target_deactivate", SP_target_deactivate },
	{ "target_delay", SP_target_delay },
	{ "target_escapetrig", SP_target_escapetrig },
	{ "target_give", SP_target_give },
	{ "target_interest", SP_target_interest },
	{ "target_kill", SP_target_kill },
	{ "target_laser", SP_target_laser },
	{ "target_level_change", SP_target_level_change },
	{ "target_location", SP_target_location },
	{ "target_play_music", SP_target_play_music },
	{ "target_position", SP_target_position },
	{ "target_print", SP_target_print },
	{ "target_push", SP_target_push },
	{ "target_secret", SP_target_secret },
	{ "target_random", SP_target_random },
	{ "target_relay", SP_target_relay },
	{ "target_remove_powerups", SP_target_remove_powerups },
	{ "target_score", SP_target_score },
	{ "target_screenshake", SP_target_screenshake },
	{ "target_scriptrunner", SP_target_scriptrunner },
	{ "target_siege_end", SP_target_siege_end },
	{ "target_speaker", SP_target_speaker },
	{ "target_teleporter", SP_target_teleporter },
	{ "team_CTF_blueplayer", SP_team_CTF_blueplayer },
	{ "team_CTF_bluespawn", SP_team_CTF_bluespawn },
	{ "team_CTF_redplayer", SP_team_CTF_redplayer },
	{ "team_CTF_redspawn", SP_team_CTF_redspawn },
	{ "terrain", SP_terrain },
	{ "trigger_airspace", SP_trigger_airspace },
	{ "trigger_always", SP_trigger_always },
	{ "trigger_asteroid_field", SP_trigger_asteroid_field },
	{ "trigger_hurt", SP_trigger_hurt },
	{ "trigger_hyperspace", SP_trigger_hyperspace },
	{ "trigger_lightningstrike", SP_trigger_lightningstrike },
	{ "trigger_multiple", SP_trigger_multiple },
	{ "trigger_once", SP_trigger_once },
	{ "trigger_push", SP_trigger_push },
	{ "trigger_shipboundary", SP_trigger_shipboundary },
	{ "trigger_space", SP_trigger_space },
	{ "trigger_teleport", SP_trigger_teleport },
	{ "trigger_visible", SP_trigger_visible },
	{ "trigger_location", SP_trigger_location },
	{ "waypoint", SP_waypoint },
#endif
	{ "waypoint_navgoal", SP_waypoint_navgoal },
#ifdef SP_GAME
	{ "waypoint_navgoal_8", SP_waypoint_navgoal_8 },
	{ "waypoint_navgoal_4", SP_waypoint_navgoal_4 },
	{ "waypoint_navgoal_2", SP_waypoint_navgoal_2 },
#endif
	{ "waypoint_navgoal_1", SP_waypoint_navgoal_1 },

#ifdef SP_GAME
	{ "fx_runner", SP_fx_runner },
	{ "fx_explosion_trail", SP_fx_explosion_trail },
	{ "fx_target_beam", SP_fx_target_beam },
	{ "fx_cloudlayer", SP_fx_cloudlayer },
	{ "fx_rain", SP_CreateRain },
	{ "fx_wind", SP_CreateWind },
	{ "fx_snow", SP_CreateSnow },
	{ "fx_puff", SP_CreatePuffSystem },
	{ "fx_wind_zone", SP_CreateWindZone },
	{ "fx_lava", SP_CreateLava },

	{ "object_cargo_barrel1", SP_object_cargo_barrel1 },
	{ "point_combat", SP_point_combat },

	{ "emplaced_gun", SP_emplaced_gun },
	{ "emplaced_eweb", SP_emplaced_eweb },

	{ "misc_radar_icon", SP_misc_radar_icon },

	// MP map entities in SP (2026-12-03, g_items.cpp)
	{ "misc_holocron", SP_misc_holocron },
	{ "item_force_enlighten_light", SP_item_force_enlighten_light },
	{ "item_force_enlighten_dark", SP_item_force_enlighten_dark },
	{ "item_force_boon", SP_item_force_boon },
	{ "item_ysalimari", SP_item_ysalimari },
	{ "item_shield", SP_item_shield },
	{ "item_medpac", SP_item_medpac },

	{ nullptr, nullptr }
};

/*
===============
G_CallSpawn

Finds the spawn function for the entity and calls it,
returning qfalse if not found
===============
*/
// MP gametype-only entities an MP map loaded in SP carries (2026-12-03): no SP game uses them, so they
// are dropped without the "is not a spawn function" error
static qboolean G_MPGametypeOnlyEntity(const char* classname)
{
	static const char* const exact[] = {
		"info_jedimaster_start", // GT_JEDIMASTER
		"item_redcube", "item_bluecube", // GT_HARVESTER / OBELISK leftovers
		"info_player_siegeteam1", "info_player_siegeteam2",
		nullptr
	};
	static const char* const prefix[] = {
		"team_CTF_", "team_CTY_", // CTF / capture the ysalamiri
		"info_siege_", "misc_siege_", "target_siege_", "func_siege", "siege_", // siege
		nullptr
	};
	for (int i = 0; exact[i]; i++)
	{
		if (!Q_stricmp(classname, exact[i]))
		{
			return qtrue;
		}
	}
	for (int i = 0; prefix[i]; i++)
	{
		if (!Q_stricmpn(classname, prefix[i], strlen(prefix[i])))
		{
			return qtrue;
		}
	}
	return qfalse;
#else
	{ "waypoint_navgoal_2", SP_waypoint_navgoal_2 },
	{ "waypoint_navgoal_4", SP_waypoint_navgoal_4 },
	{ "waypoint_navgoal_8", SP_waypoint_navgoal_8 },
	{ "waypoint_small", SP_waypoint_small },
	{ "emplaced_eweb", SP_emplaced_eweb },
	{ "fx_weather", SP_CreateWeather },

	// SP's entities MP had no spawn function for (2026-12-23)
	{ "fx_puff", SP_CreatePuffSystem },
	{ "misc_camera_focus", SP_misc_camera_focus },
	{ "misc_camera_track", SP_misc_camera_track },
	{ "misc_dlight", SP_misc_dlight },
	{ "misc_laser_arm", SP_laser_arm },
	{ "misc_ns_turret", SP_misc_ns_turret },
	{ "misc_radar_icon", SP_misc_radar_icon },
	{ "misc_replicator_item", SP_misc_replicator_item },
	{ "misc_teleporter", SP_misc_teleporter },
	{ "object_cargo_barrel1", SP_object_cargo_barrel1 },
	{ "shooter_grenade", SP_shooter_grenade },
	{ "shooter_plasma", SP_shooter_plasma },
	{ "shooter_rocket", SP_shooter_rocket },
	{ "target_change_parm", SP_target_change_parm },
	{ "target_friction_change", SP_target_friction_change },
	{ "trigger_bidirectional", SP_trigger_bidirectional },
	{ "trigger_entdist", SP_trigger_entdist },
};

/*
===============
G_CallSpawn

Finds the spawn function for the entity and calls it,
returning qfalse if not found
===============
*/
static int spawncmp(const void* a, const void* b)
{
	return Q_stricmp(a, ((spawn_t*)b)->name);
#endif
}

qboolean G_CallSpawn(gentity_t* ent)
{
	if (!ent->classname)
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_RED"G_CallSpawn: NULL classname\n");
		return qfalse;
	}
#else
		trap->Print("G_CallSpawn: NULL classname\n");
		return qfalse;
	}

	// (Missions: JO's item_bacta is the bacta tank you carry, MP's item_medpac)
	if (!Q_stricmp(ent->classname, "item_bacta"))
	{
		ent->classname = "item_medpac";
	}
	// (2026-11-19: JO's Bryar pistol, ns_streets' pickup, is MP's weapon_blaster_pistol)
	if (!Q_stricmp(ent->classname, "weapon_bryar_pistol"))
	{
		ent->classname = "weapon_blaster_pistol";
	}
	// (2026-11-19: JO's light amplification goggles, kejim: every player of a mission there has them from the
	// start - G_MissionGiveGoggles - so quietly none)
	if (!Q_stricmp(ent->classname, "item_la_goggles"))
	{
		G_FreeEntity(ent);
		return qtrue;
	}
#endif

	// check item spawn functions
	for (gitem_t* item = bg_itemlist + 1; item->classname; item++)
	{
		if (strcmp(item->classname, ent->classname) == 0)
		{
#ifdef SP_GAME
			// found it
			G_SpawnItem(ent, item);
			return qtrue;
		}
	}

	// check normal spawn functions
	for (spawn_t* s = spawns; s->name; s++)
	{
		if (strcmp(s->name, ent->classname) == 0)
		{
			// found it
			s->spawn(ent);
			return qtrue;
		}
	}
	if (G_MPGametypeOnlyEntity(ent->classname))
	{
		// an MP map's gametype-only entity (Jedi Master, CTF, siege): SP has no such game, drop it quietly
		return qfalse;
	}
	char* str = nullptr;
	G_SpawnString("origin", "?", &str);
	gi.Printf(S_COLOR_RED"ERROR: %s is not a spawn function @(%s)\n", ent->classname, str);
	delayedShutDown = level.time + 100;
	return qfalse;
}

/*
=============
G_NewString

Builds a copy of the string, translating \n to real linefeeds
so message texts can be multi-line
=============
*/
char* G_NewString(const char* string)
{
	if (!string || !string[0])
	{
		//gi.Printf(S_COLOR_RED"Error: G_NewString called with NULL string!\n");
		return nullptr;
	}

	const int l = strlen(string) + 1;

	const auto newb = static_cast<char*>(G_Alloc(l));

	char* new_p = newb;

	// turn \n into a real linefeed
	for (int i = 0; i < l; i++)
	{
		if (string[i] == '\\' && i < l - 1)
		{
			i++;
			if (string[i] == 'n')
			{
				*new_p++ = '\n';
			}
			else
			{
				*new_p++ = '\\';
			}
		}
		else
		{
			*new_p++ = string[i];
		}
	}

	return newb;
#else
			if (g_gametype.integer != GT_JEDIMASTER
				&& g_gametype.integer != GT_HOLOCRON
				&& g_gametype.integer != GT_SINGLE_PLAYER
				&& g_gametype.integer != GT_SIEGE
				&& (item->giType == IT_WEAPON || item->giType == IT_AMMO))
			{
				//don't spawn weapons or their ammo as part of the map load.
				//Weapons are now given to players when they spawn.
				G_FreeEntity(ent);
			}
			else
			{
				G_SpawnItem(ent, item);
			}
			return qtrue;
		}
	}

	// check normal spawn functions
	const spawn_t* s = (spawn_t*)Q_LinearSearch(ent->classname, spawns, ARRAY_LEN(spawns), sizeof(spawn_t), spawncmp);

	if (s)
	{
		// found it
		if (VALIDSTRING(ent->healingsound))
			G_SoundIndex(ent->healingsound);

		s->spawn(ent);
		return qtrue;
	}

	trap->Print("%s doesn't have a spawn function\n", ent->classname);
	return qfalse;
}

/*
===============
G_ParseField

Takes a key/value pair and sets the binary values
in a gentity
===============
*/

static int fieldcmp(const void* a, const void* b)
{
	return Q_stricmp(a, ((field_t*)b)->name);
#endif
}

/*
===============
G_ParseField

Takes a key/value pair and sets the binary values
in a gentity
===============
*/
void Q3_SetParm(int entID, int parmNum, const char* parmValue);

#ifdef SP_GAME
static void G_ParseField(const char* key, const char* value, gentity_t* ent)
{
	float v = 0.0f;

	for (field_t* f = fields; f->name; f++)
	{
		if (!Q_stricmp(f->name, key))
		{
			// found it
			const auto b = reinterpret_cast<byte*>(ent);

			switch (f->type)
			{
			case F_LSTRING:
				*reinterpret_cast<char**>(b + f->ofs) = G_NewString(value);
				break;
			case F_VECTOR:
			{
				vec3_t vec{};
				const int i_fields_read = sscanf(value, "%f %f %f", &vec[0], &vec[1], &vec[2]);

				if (i_fields_read == 1 && f->ofs == FOFS(s.angles))
				{
					// Mapper wrote "angles" "90" meaning "angle" (yaw), as in TelosAtrisDuel; don't turn it into pitch.
					vec[YAW] = vec[PITCH];
					vec[PITCH] = 0.0f;
				}
				else if (i_fields_read != 3)
				{
					assert(i_fields_read == 3);
					gi.Printf(
						S_COLOR_YELLOW"G_ParseField: VEC3 sscanf() failed to read 3 floats ('angle' key bug?)\n");
					delayedShutDown = level.time + 100;
				}
				reinterpret_cast<float*>(b + f->ofs)[0] = vec[0];
				reinterpret_cast<float*>(b + f->ofs)[1] = vec[1];
				reinterpret_cast<float*>(b + f->ofs)[2] = vec[2];
				break;
			}
			case F_VECTOR4:
			{
				vec4_t vec4{};
				const int i_fields_read = sscanf(value, "%f %f %f %f", &vec4[0], &vec4[1], &vec4[2], &vec4[3]);
				assert(i_fields_read == 4);
				if (i_fields_read != 4)
				{
					gi.Printf(S_COLOR_YELLOW"G_ParseField: VEC4 sscanf() failed to read 4 floats\n");
					delayedShutDown = level.time + 100;
				}
				reinterpret_cast<float*>(b + f->ofs)[0] = vec4[0];
				reinterpret_cast<float*>(b + f->ofs)[1] = vec4[1];
				reinterpret_cast<float*>(b + f->ofs)[2] = vec4[2];
				reinterpret_cast<float*>(b + f->ofs)[3] = vec4[3];
				break;
			}
			case F_INT:
				*reinterpret_cast<int*>(b + f->ofs) = atoi(value);
				break;
			case F_FLOAT:
				*reinterpret_cast<float*>(b + f->ofs) = atof(value);
				break;
			case F_ANGLEHACK:
				v = atof(value);
				reinterpret_cast<float*>(b + f->ofs)[0] = 0;
				reinterpret_cast<float*>(b + f->ofs)[1] = v;
				reinterpret_cast<float*>(b + f->ofs)[2] = 0;
				break;
			case F_PARM1:
			case F_PARM2:
			case F_PARM3:
			case F_PARM4:
			case F_PARM5:
			case F_PARM6:
			case F_PARM7:
			case F_PARM8:
			case F_PARM9:
			case F_PARM10:
			case F_PARM11:
			case F_PARM12:
			case F_PARM13:
			case F_PARM14:
			case F_PARM15:
			case F_PARM16:
				Q3_SetParm(ent->s.number, f->type - F_PARM1, value);
				break;
			case F_FLAG:
			{
				//try to find the proper flag for that key:
				const int flag = GetIDForString(flagTable, key);

				if (flag > 0)
				{
					G_SpawnFlag(key, flag, reinterpret_cast<int*>(b + f->ofs));
				}
				else
				{
#ifndef FINAL_BUILD
					gi.Printf(S_COLOR_YELLOW"WARNING: G_ParseField: can't find flag for key %s\n", key);
#endif
				}
			}
			break;
			default:
			case F_IGNORE:
				break;
			}
			return;
		}
	}
#ifndef FINAL_BUILD
	//didn't find it?
	if (key[0] != '_')
	{
		gi.Printf(S_COLOR_YELLOW"WARNING: G_ParseField: no such field: %s\n", key);
	}
#endif
}

static qboolean SpawnForCurrentDifficultySetting(const gentity_t* ent)
{
	extern cvar_t* com_buildScript;
	if (com_buildScript->integer)
	{
		//always spawn when building a pak file
		return qtrue;
	}
	if (ent->spawnflags & (1 << (8 + g_spskill->integer)))
	{
		// easy -256	medium -512		hard -1024
		return qfalse;
	}
	return qtrue;
}

/*
===================
G_SpawnGEntityFromSpawnVars

Spawn an entity and fill in all of the level fields from
level.spawnVars[], then call the class specfic spawn function
===================
*/

void G_SpawnGEntityFromSpawnVars()
{
	int i = 0;

	// get the next free entity
	gentity_t* ent = G_Spawn();

	for (i = 0; i < numSpawnVars; i++)
	{
		G_ParseField(spawnVars[i][0], spawnVars[i][1], ent);
	}

	G_SpawnInt("notsingle", "0", &i);
	if (i || !SpawnForCurrentDifficultySetting(ent))
	{
		G_FreeEntity(ent);
		return;
	}
#else
static void G_ParseField(const char* key, const char* value, gentity_t* ent)
{
	const field_t* f = (field_t*)Q_LinearSearch(key, fields, ARRAY_LEN(fields), sizeof(field_t), fieldcmp);
	if (f)
	{
		vec3_t vec = { 0 };
		float v = 0.0f;
		// found it
		byte* b = (byte*)ent;

		switch (f->type)
		{
		case F_STRING:
			*(char**)(b + f->ofs) = G_NewString(value);
			break;
		case F_VECTOR:
			if (sscanf(value, "%f %f %f", &vec[0], &vec[1], &vec[2]) == 3)
			{
				((float*)(b + f->ofs))[0] = vec[0];
				((float*)(b + f->ofs))[1] = vec[1];
				((float*)(b + f->ofs))[2] = vec[2];
			}
			else
			{
				trap->Print("G_ParseField: Failed sscanf on F_VECTOR (key/value: %s/%s)\n", key, value);
				((float*)(b + f->ofs))[0] = ((float*)(b + f->ofs))[1] = ((float*)(b + f->ofs))[2] = 0.0f;
			}
			break;
		case F_INT:
			*(int*)(b + f->ofs) = atoi(value);
			break;
		case F_FLOAT:
			*(float*)(b + f->ofs) = atof(value);
			break;
		case F_ANGLEHACK:
			v = atof(value);
			((float*)(b + f->ofs))[0] = 0;
			((float*)(b + f->ofs))[1] = v;
			((float*)(b + f->ofs))[2] = 0;
			break;
		case F_PARM1:
		case F_PARM2:
		case F_PARM3:
		case F_PARM4:
		case F_PARM5:
		case F_PARM6:
		case F_PARM7:
		case F_PARM8:
		case F_PARM9:
		case F_PARM10:
		case F_PARM11:
		case F_PARM12:
		case F_PARM13:
		case F_PARM14:
		case F_PARM15:
		case F_PARM16:
			Q3_SetParm(ent->s.number, f->type - F_PARM1, (char*)value);
			break;
		}
	}
}

#define ADJUST_AREAPORTAL() \
	if(ent->s.eType == ET_MOVER) \
	{ \
		trap->LinkEntity((sharedEntity_t *)ent); \
		trap->AdjustAreaPortalState((sharedEntity_t *)ent, qtrue); \
	}

/*
===================
G_SpawnGEntityFromSpawnVars

Spawn an entity and fill in all of the level fields from
level.spawnVars[], then call the class specfic spawn function
===================
*/
extern void G_MissionStateSpawned(gentity_t* ent);
void G_SpawnGEntityFromSpawnVars(qboolean inSubBSP)
{
	int i = 0;
	char* value = NULL;
	static char* gametypeNames[] =
	{
		"ffa",
		"holocron",
		"jedimaster",
		"duel",
		"powerduel",
		"single",
		"team",
		"siege",
		"ctf",
		"cty",
		"MB"
	};

	// get the next free entity
	gentity_t* ent = G_Spawn();

	for (i = 0; i < level.numSpawnVars; i++)
	{
		G_ParseField(level.spawnVars[i][0], level.spawnVars[i][1], ent);
	}

	// check for "notsingle" flag
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// Missions: its place in the map, for a checkpoint's state (also when it is left out right below)
		G_MissionStateSpawned(ent);
		G_SpawnInt("notsingle", "0", &i);
		if (i)
		{
			ADJUST_AREAPORTAL();
			G_FreeEntity(ent);
			return;
		}
		// SP's SpawnForCurrentDifficultySetting: an SP map leaves things out by the difficulty - spawnflag 256 is not
		// there on easy, 512 not on medium, 1024 not on hard (g_npcspskill is SP's g_spskill here). SP never loads a
		// map above 2, so 2048 stays free for the classes' own flags and the hardest setting spawns as hard does.
		// Without it a Mission had all its enemies and all its supplies on every difficulty, and ns_starpad the
		// counters for Lando's path of all three difficulties at once.
		if (ent->spawnflags & 1 << (8 + Com_Clampi(0, 2, g_npcspskill.integer)))
		{
			ADJUST_AREAPORTAL();
			G_FreeEntity(ent);
			return;
		}
	}
	// check for "notteam" flag (GT_FFA, GT_DUEL, GT_SINGLE_PLAYER)
	if (level.gametype >= GT_TEAM)
	{
		G_SpawnInt("notteam", "0", &i);
		if (i)
		{
			ADJUST_AREAPORTAL();
			G_FreeEntity(ent);
			return;
		}
	}
	else
	{
		G_SpawnInt("notfree", "0", &i);
		if (i)
		{
			ADJUST_AREAPORTAL();
			G_FreeEntity(ent);
			return;
		}
	}

	if (G_SpawnString("gametype", NULL, &value))
	{
		if (level.gametype >= GT_FFA && level.gametype < GT_MAX_GAME_TYPE)
		{
			const char* gametypeName = gametypeNames[level.gametype];

			const char* s = strstr(value, gametypeName);
			if (!s)
			{
				ADJUST_AREAPORTAL();
				G_FreeEntity(ent);
				return;
			}
		}
	}
#endif

	// move editor origin to pos
	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->SHR_currentOrigin);

	// if we didn't get a classname, don't bother spawning anything
	if (!G_CallSpawn(ent))
	{
		G_FreeEntity(ent);
#ifdef SP_GAME
		return;
	}

	//Tag on the ICARUS scripting information only to valid recipients
	if (Quake3Game()->ValidEntity(ent))
	{
		Quake3Game()->InitEntity(ent); //ICARUS_InitEnt( ent );
#else
	}

	//Tag on the ICARUS scripting information only to valid recipients
	if (trap->ICARUS_ValidEnt((sharedEntity_t*)ent))
	{
		trap->ICARUS_InitEnt((sharedEntity_t*)ent);
#endif

		if (ent->classname && ent->classname[0])
		{
			if (Q_strncmp("NPC_", ent->classname, 4) != 0)
			{
				//Not an NPC_spawner
				G_ActivateBehavior(ent, BSET_SPAWN);
			}
		}
	}
}

#ifdef SP_GAME
static void G_SpawnSubBSPGEntityFromSpawnVars(vec3_t posOffset, vec3_t angOffset)
{
	int i = 0;

	// get the next free entity
	gentity_t* ent = G_Spawn();

	for (i = 0; i < numSpawnVars; i++)
	{
		G_ParseField(spawnVars[i][0], spawnVars[i][1], ent);
	}

	G_SpawnInt("notsingle", "0", &i);
	if (i || !SpawnForCurrentDifficultySetting(ent))
	{
		G_FreeEntity(ent);
		return;
	}

	VectorAdd(ent->s.origin, posOffset, ent->s.origin);
	VectorAdd(ent->s.angles, angOffset, ent->s.angles);

	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	VectorCopy(ent->s.angles, ent->currentAngles);
#else
// set an entity field with a value. Old function
void sje_set_entity_field(gentity_t* ent, const char* key, const char* value)
{
	if (Q_stricmp(value, "(null)") == 0)
	{
		// initializing correctly the fields with null value
		if (Q_stricmp(key, "targetname") == 0)
			ent->targetname = NULL;
		else if (Q_stricmp(key, "target") == 0)
			ent->target = NULL;
		else if (Q_stricmp(key, "target2") == 0)
			ent->target2 = NULL;
		else if (Q_stricmp(key, "model2") == 0)
			ent->model2 = NULL;
		else if (Q_stricmp(key, "soundSet") == 0)
			ent->soundSet = NULL;
	}
	else
	{
		G_ParseField(key, value, ent);
	}
}

// spawns the entity. Old function
void sje_spawn_entity(gentity_t* ent)
{
	// setting these to 0 so manual entities spawned by this function (used in quests, fo example) are not bugged by the spawnvars used by the last effect spawned through new entity system
	level.sje_spawn_strings_values_count[ent->s.number] = 0;
	level.numSpawnVars = 0;

	// move editor origin to pos
	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->r.currentOrigin);

	// if we didn't get a classname, don't bother spawning anything
	if (!G_CallSpawn(ent))
	{
		G_FreeEntity(ent);
	}

	//Tag on the ICARUS scripting information only to valid recipients
	if (trap->ICARUS_ValidEnt((sharedEntity_t*)ent))
	{
		trap->ICARUS_InitEnt((sharedEntity_t*)ent);

		if (ent->classname && ent->classname[0])
		{
			if (Q_strncmp("NPC_", ent->classname, 4) != 0)
			{
				//Not an NPC_spawner (rww - probably don't even care for MP, but whatever)
				G_ActivateBehavior(ent, BSET_SPAWN);
			}
		}
	}
}

// function to set an entity field used by Entity System
void sje_main_set_entity_field(const gentity_t* ent, const char* key, const char* value)
{
	int i = 0;

	// see if this key already exists to edit it. If not, add a new one
	while (i < level.sje_spawn_strings_values_count[ent->s.number])
	{
		if (Q_stricmp(level.sje_spawn_strings[ent->s.number][i], key) == 0)
		{
			// found the key
			if (Q_stricmp(value, "sjeremovekey") == 0)
			{
				// remove the key
				// starts from the next key
				i += 2;

				// moves all keys after this one 2 positions to remove the key
				while (i < level.sje_spawn_strings_values_count[ent->s.number])
				{
					level.sje_spawn_strings[ent->s.number][i - 2] = G_NewString(
						level.sje_spawn_strings[ent->s.number][i]);
					level.sje_spawn_strings[ent->s.number][i - 1] = G_NewString(
						level.sje_spawn_strings[ent->s.number][i + 1]);

					i += 2;
				}

				// decrease the counter
				level.sje_spawn_strings_values_count[ent->s.number] -= 2;
			}
			else
			{
				// edit the key
				level.sje_spawn_strings[ent->s.number][i] = G_NewString(key);
				level.sje_spawn_strings[ent->s.number][i + 1] = G_NewString(value);
			}

			return;
		}

		i += 2;
	}

	// a new key. Add it
	level.sje_spawn_strings[ent->s.number][i] = G_NewString(key);
	level.sje_spawn_strings[ent->s.number][i + 1] = G_NewString(value);

	// increases the counter
	level.sje_spawn_strings_values_count[ent->s.number] += 2;
}

// function to spawn entities used by entity system
void sje_main_spawn_entity(gentity_t* ent)
{
	int i = 0;
	int j = 0;
	char* value = NULL;
	static char* gametypeNames[] =
	{
		"ffa",
		"holocron",
		"jedimaster",
		"duel",
		"powerduel",
		"single",
		"team",
		"siege",
		"ctf",
		"cty",
		"MB"
	};

	while (j < level.sje_spawn_strings_values_count[ent->s.number])
	{
		G_ParseField(level.sje_spawn_strings[ent->s.number][j], level.sje_spawn_strings[ent->s.number][j + 1], ent);
		level.spawnVars[i][0] = G_NewString(level.sje_spawn_strings[ent->s.number][j]);
		level.spawnVars[i][1] = G_NewString(level.sje_spawn_strings[ent->s.number][j + 1]);

		i++;
		j += 2;
	}

	level.numSpawnVars = level.sje_spawn_strings_values_count[ent->s.number] / 2;

	// check for "notsingle" flag
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		G_SpawnInt("notsingle", "0", &i);
		if (i)
		{
			ADJUST_AREAPORTAL();
			G_FreeEntity(ent);
			return;
		}
	}
	// check for "notteam" flag (GT_FFA, GT_DUEL, GT_SINGLE_PLAYER)
	if (level.gametype >= GT_TEAM)
	{
		G_SpawnInt("notteam", "0", &i);
		if (i)
		{
			ADJUST_AREAPORTAL();
			G_FreeEntity(ent);
			return;
		}
	}
	else
	{
		G_SpawnInt("notfree", "0", &i);
		if (i)
		{
			ADJUST_AREAPORTAL();
			G_FreeEntity(ent);
			return;
		}
	}

	if (G_SpawnString("gametype", NULL, &value))
	{
		if (level.gametype >= GT_FFA && level.gametype < GT_MAX_GAME_TYPE)
		{
			const char* gametypeName = gametypeNames[level.gametype];

			const char* s = strstr(value, gametypeName);
			if (!s)
			{
				ADJUST_AREAPORTAL();
				G_FreeEntity(ent);
				return;
			}
		}
	}
#endif

	// move editor origin to pos
	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->SHR_currentOrigin);

	// if we didn't get a classname, don't bother spawning anything
	if (!G_CallSpawn(ent))
	{
		G_FreeEntity(ent);
#ifdef SP_GAME
		return;
	}

	//Tag on the ICARUS scripting information only to valid recipients
	if (Quake3Game()->ValidEntity(ent))
	{
		Quake3Game()->InitEntity(ent); // ICARUS_InitEnt( ent );
#else
	}

	//Tag on the ICARUS scripting information only to valid recipients
	if (trap->ICARUS_ValidEnt((sharedEntity_t*)ent))
	{
		trap->ICARUS_InitEnt((sharedEntity_t*)ent);
#endif

		if (ent->classname && ent->classname[0])
		{
			if (Q_strncmp("NPC_", ent->classname, 4) != 0)
			{
				//Not an NPC_spawner
				G_ActivateBehavior(ent, BSET_SPAWN);
			}
		}
	}
}

/*
====================
G_AddSpawnVarToken
====================
*/
char* G_AddSpawnVarToken(const char* string)
{
	const int l = strlen(string);
#ifdef SP_GAME
	if (numSpawnVarChars + l + 1 > MAX_SPAWN_VARS_CHARS)
	{
		G_Error("G_AddSpawnVarToken: MAX_SPAWN_VARS");
	}

	char* dest = spawnVarChars + numSpawnVarChars;
	memcpy(dest, string, static_cast<size_t>(l) + 1);

	numSpawnVarChars += l + 1;

	return dest;
}

/*
====================
G_ParseSpawnVars

Parses a brace bounded set of key / value pairs out of the
level's entity strings into level.spawnVars[]

This does not actually spawn an entity.
====================
*/
qboolean G_ParseSpawnVars(const char** data)
{
	numSpawnVars = 0;
	numSpawnVarChars = 0;

	// parse the opening brace
	COM_BeginParseSession();
	const char* com_token = COM_Parse(data);
	if (!*data)
	{
		// end of spawn string
		COM_EndParseSession();
		return qfalse;
	}
	if (com_token[0] != '{')
	{
		COM_EndParseSession();
		G_Error("G_ParseSpawnVars: found %s when expecting {", com_token);
	}

	// go through all the key / value pairs
	while (true)
	{
		char keyname[MAX_STRING_CHARS] = {};
		// parse key
		com_token = COM_Parse(data);
		if (!*data)
		{
			COM_EndParseSession();
			G_Error("G_ParseSpawnVars: EOF without closing brace");
		}

		if (com_token[0] == '}')
		{
			break;
		}

		Q_strncpyz(keyname, com_token, sizeof keyname);

		// parse value
		com_token = COM_Parse(data);
		if (!*data)
		{
			COM_EndParseSession();
			G_Error("G_ParseSpawnVars: EOF without closing brace");
		}
		if (com_token[0] == '}')
		{
			COM_EndParseSession();
			G_Error("G_ParseSpawnVars: closing brace without data");
		}
		if (numSpawnVars == MAX_SPAWN_VARS)
		{
			COM_EndParseSession();
			G_Error("G_ParseSpawnVars: MAX_SPAWN_VARS");
		}
		spawnVars[numSpawnVars][0] = G_AddSpawnVarToken(keyname);
		spawnVars[numSpawnVars][1] = G_AddSpawnVarToken(com_token);
		numSpawnVars++;
	}

	COM_EndParseSession();
	return qtrue;
}

static const char* defaultStyles[LS_NUM_STYLES][3] =
{
#else
	if (level.numSpawnVarChars + l + 1 > MAX_SPAWN_VARS_CHARS)
	{
		trap->Error(ERR_DROP, "G_AddSpawnVarToken: MAX_SPAWN_VARS_CHARS");
	}

	char* dest = level.spawnVarChars + level.numSpawnVarChars;
	memcpy(dest, string, (size_t)l + 1);

	level.numSpawnVarChars += l + 1;

	return dest;
}

#define NOVALUE "novalue"

static void HandleEntityAdjustment(void)
{
	char* value = NULL;
	vec3_t origin = { 0 }, newOrigin = { 0 }, angles = { 0 };
	char temp[MAX_QPATH] = { 0 };

	G_SpawnString("origin", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		if (sscanf(value, "%f %f %f", &origin[0], &origin[1], &origin[2]) != 3)
		{
			trap->Print("HandleEntityAdjustment: failed sscanf on 'origin' (%s)\n", value);
			VectorClear(origin);
		}
	}
	else
	{
		origin[0] = origin[1] = origin[2] = 0.0;
	}

	const float rotation = DEG2RAD(level.mRotationAdjust);
	newOrigin[0] = origin[0] * cos(rotation) - origin[1] * sin(rotation);
	newOrigin[1] = origin[0] * sin(rotation) + origin[1] * cos(rotation);
	newOrigin[2] = origin[2];
	VectorAdd(newOrigin, level.mOriginAdjust, newOrigin);
	// damn VMs don't handle outputing a float that is compatible with sscanf in all cases
	Com_sprintf(temp, sizeof temp, "%0.0f %0.0f %0.0f", newOrigin[0], newOrigin[1], newOrigin[2]);
	AddSpawnField("origin", temp);

	G_SpawnString("angles", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		if (sscanf(value, "%f %f %f", &angles[0], &angles[1], &angles[2]) != 3)
		{
			trap->Print("HandleEntityAdjustment: failed sscanf on 'angles' (%s)\n", value);
			VectorClear(angles);
		}

		angles[YAW] = fmod(angles[YAW] + level.mRotationAdjust, 360.0f);
		// damn VMs don't handle outputing a float that is compatible with sscanf in all cases
		Com_sprintf(temp, sizeof temp, "%0.0f %0.0f %0.0f", angles[0], angles[1], angles[2]);
		AddSpawnField("angles", temp);
	}
	else
	{
		G_SpawnString("angle", NOVALUE, &value);
		if (Q_stricmp(value, NOVALUE) != 0)
		{
			angles[YAW] = atof(value);
		}
		else
		{
			angles[YAW] = 0.0;
		}
		angles[YAW] = fmod(angles[YAW] + level.mRotationAdjust, 360.0f);
		Com_sprintf(temp, sizeof temp, "%0.0f", angles[YAW]);
		AddSpawnField("angle", temp);
	}

	// RJR experimental code for handling "direction" field of breakable brushes
	// though direction is rarely ever used.
	G_SpawnString("direction", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		if (sscanf(value, "%f %f %f", &angles[0], &angles[1], &angles[2]) != 3)
		{
			trap->Print("HandleEntityAdjustment: failed sscanf on 'direction' (%s)\n", value);
			VectorClear(angles);
		}
	}
	else
	{
		angles[0] = angles[1] = angles[2] = 0.0;
	}
	angles[YAW] = fmod(angles[YAW] + level.mRotationAdjust, 360.0f);
	Com_sprintf(temp, sizeof temp, "%0.0f %0.0f %0.0f", angles[0], angles[1], angles[2]);
	AddSpawnField("direction", temp);

	AddSpawnField("BSPInstanceID", level.mTargetAdjust);

	G_SpawnString("targetname", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		Com_sprintf(temp, sizeof temp, "%s%s", level.mTargetAdjust, value);
		AddSpawnField("targetname", temp);
	}

	G_SpawnString("target", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		Com_sprintf(temp, sizeof temp, "%s%s", level.mTargetAdjust, value);
		AddSpawnField("target", temp);
	}

	G_SpawnString("killtarget", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		Com_sprintf(temp, sizeof temp, "%s%s", level.mTargetAdjust, value);
		AddSpawnField("killtarget", temp);
	}

	G_SpawnString("brushparent", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		Com_sprintf(temp, sizeof temp, "%s%s", level.mTargetAdjust, value);
		AddSpawnField("brushparent", temp);
	}

	G_SpawnString("brushchild", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		Com_sprintf(temp, sizeof temp, "%s%s", level.mTargetAdjust, value);
		AddSpawnField("brushchild", temp);
	}

	G_SpawnString("enemy", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		Com_sprintf(temp, sizeof temp, "%s%s", level.mTargetAdjust, value);
		AddSpawnField("enemy", temp);
	}

	G_SpawnString("ICARUSname", NOVALUE, &value);
	if (Q_stricmp(value, NOVALUE) != 0)
	{
		Com_sprintf(temp, sizeof temp, "%s%s", level.mTargetAdjust, value);
		AddSpawnField("ICARUSname", temp);
	}
}

/*
====================
G_ParseSpawnVars

Parses a brace bounded set of key / value pairs out of the
level's entity strings into level.spawnVars[]

This does not actually spawn an entity.
====================
*/
qboolean G_ParseSpawnVars(const qboolean inSubBSP)
{
	char com_token[MAX_TOKEN_CHARS] = { 0 };

	level.numSpawnVars = 0;
	level.numSpawnVarChars = 0;

	// parse the opening brace
	if (!trap->GetEntityToken(com_token, sizeof com_token))
	{
		// end of spawn string
		return qfalse;
	}
	if (com_token[0] != '{')
	{
		trap->Error(ERR_DROP, "G_ParseSpawnVars: found %s when expecting {", com_token);
	}

	// go through all the key / value pairs
	while (1)
	{
		char keyname[MAX_TOKEN_CHARS] = { 0 };
		// parse key
		if (!trap->GetEntityToken(keyname, sizeof keyname))
		{
			trap->Error(ERR_DROP, "G_ParseSpawnVars: EOF without closing brace");
		}

		if (keyname[0] == '}')
		{
			break;
		}

		// parse value
		if (!trap->GetEntityToken(com_token, sizeof com_token))
		{
			trap->Error(ERR_DROP, "G_ParseSpawnVars: EOF without closing brace");
		}

		if (com_token[0] == '}')
		{
			trap->Error(ERR_DROP, "G_ParseSpawnVars: closing brace without data");
		}
		if (level.numSpawnVars == MAX_SPAWN_VARS)
		{
			trap->Error(ERR_DROP, "G_ParseSpawnVars: MAX_SPAWN_VARS");
		}
		level.spawnVars[level.numSpawnVars][0] = G_AddSpawnVarToken(keyname);
		level.spawnVars[level.numSpawnVars][1] = G_AddSpawnVarToken(com_token);
		level.numSpawnVars++;
	}

	if (inSubBSP)
	{
		HandleEntityAdjustment();
	}

	return qtrue;
}

static char* defaultStyles[32][3] =
{
#endif
	{
		// 0 normal
		"z",
		"z",
		"z"
	},
	{
		// 1 FLICKER (first variety)
		"mmnmmommommnonmmonqnmmo",
		"mmnmmommommnonmmonqnmmo",
		"mmnmmommommnonmmonqnmmo"
	},
	{
		// 2 SLOW STRONG PULSE
		"abcdefghijklmnopqrstuvwxyzyxwvutsrqponmlkjihgfedcb",
		"abcdefghijklmnopqrstuvwxyzyxwvutsrqponmlkjihgfedcb",
		"abcdefghijklmnopqrstuvwxyzyxwvutsrqponmlkjihgfedcb"
	},
	{
		// 3 CANDLE (first variety)
		"mmmmmaaaaammmmmaaaaaabcdefgabcdefg",
		"mmmmmaaaaammmmmaaaaaabcdefgabcdefg",
		"mmmmmaaaaammmmmaaaaaabcdefgabcdefg"
	},
	{
		// 4 FAST STROBE
		"mamamamamama",
		"mamamamamama",
		"mamamamamama"
	},
	{
		// 5 GENTLE PULSE 1
		"jklmnopqrstuvwxyzyxwvutsrqponmlkj",
		"jklmnopqrstuvwxyzyxwvutsrqponmlkj",
		"jklmnopqrstuvwxyzyxwvutsrqponmlkj"
	},
	{
		// 6 FLICKER (second variety)
		"nmonqnmomnmomomno",
		"nmonqnmomnmomomno",
		"nmonqnmomnmomomno"
	},
	{
		// 7 CANDLE (second variety)
		"mmmaaaabcdefgmmmmaaaammmaamm",
		"mmmaaaabcdefgmmmmaaaammmaamm",
		"mmmaaaabcdefgmmmmaaaammmaamm"
	},
	{
		// 8 CANDLE (third variety)
		"mmmaaammmaaammmabcdefaaaammmmabcdefmmmaaaa",
		"mmmaaammmaaammmabcdefaaaammmmabcdefmmmaaaa",
		"mmmaaammmaaammmabcdefaaaammmmabcdefmmmaaaa"
	},
	{
		// 9 SLOW STROBE (fourth variety)
		"aaaaaaaazzzzzzzz",
		"aaaaaaaazzzzzzzz",
		"aaaaaaaazzzzzzzz"
	},
	{
		// 10 FLUORESCENT FLICKER
		"mmamammmmammamamaaamammma",
		"mmamammmmammamamaaamammma",
		"mmamammmmammamamaaamammma"
	},
	{
		// 11 SLOW PULSE NOT FADE TO BLACK
		"abcdefghijklmnopqrrqponmlkjihgfedcba",
		"abcdefghijklmnopqrrqponmlkjihgfedcba",
		"abcdefghijklmnopqrrqponmlkjihgfedcba"
	},
	{
		// 12 FAST PULSE FOR JEREMY
		"mkigegik",
		"mkigegik",
		"mkigegik"
	},
	{
		// 13 Test Blending
		"abcdefghijklmqrstuvwxyz",
		"zyxwvutsrqmlkjihgfedcba",
		"aammbbzzccllcckkffyyggp"
	},
	{
		// 14
		"",
		"",
		""
	},
	{
		// 15
		"",
		"",
		""
	},
	{
		// 16
		"",
		"",
		""
	},
	{
		// 17
		"",
		"",
		""
	},
	{
		// 18
		"",
		"",
		""
	},
	{
		// 19
		"",
		"",
		""
	},
	{
		// 20
		"",
		"",
		""
	},
	{
		// 21
		"",
		"",
		""
	},
	{
		// 22
		"",
		"",
		""
	},
	{
		// 23
		"",
		"",
		""
	},
	{
		// 24
		"",
		"",
		""
	},
	{
		// 25
		"",
		"",
		""
	},
	{
		// 26
		"",
		"",
		""
	},
	{
		// 27
		"",
		"",
		""
	},
	{
		// 28
		"",
		"",
		""
	},
	{
		// 29
		"",
		"",
		""
	},
	{
		// 30
		"",
		"",
		""
	},
	{
		// 31
		"",
		"",
		""
	}
};

#ifdef SP_GAME
/*QUAKED worldspawn (0 0 0) ?
Every map should have exactly one worldspawn.
"music"     path to WAV or MP3 files (e.g. "music\intro.mp3 music\loopfile.mp3")
"gravity"   800 is default gravity
"message"   Text to print during connection
"soundSet"  Ambient sound set to play
"spawnscript" runs this script

BSP Options
"gridsize"     size of lighting grid to "X Y Z". default="64 64 128"
"ambient"      amount of global light to add to each surf (uses _color)
"chopsize"     value for bsp on the maximum polygon / portal size
"distancecull" value for vis for the maximum viewing distance
"_minlight"   minimum lighting on a surf.  overrides _mingridlight and _minvertexlight

Game Options
"fog"          shader name of the global fog texture - must include the full path, such as "textures/rj/fog1"
"ls_Xr"	override lightstyle X with this pattern for Red.
"ls_Xg"	green (valid patterns are "a-z")
"ls_Xb"	blue (a is OFF, z is ON)
"breath"		Whether the entity's have breath puffs or not (0 = No, 1 = All, 2 = Just cold breath, 3 = Just under water bubbles ).
"clearstats" default 1, if 0 loading this map will not clear the stats for player
"tier_storyinfo" sets 'tier_storyinfo' cvar
*/
static void SP_worldspawn()
{
	char* s = nullptr;
	int i = 0;

	g_entities[ENTITYNUM_WORLD].max_health = 0;

	for (i = 0; i < numSpawnVars; i++)
	{
		if (Q_stricmp("spawnscript", spawnVars[i][0]) == 0)
		{
			//ONly let them set spawnscript, we don't want them setting an angle or something on the world.
			G_ParseField(spawnVars[i][0], spawnVars[i][1], &g_entities[ENTITYNUM_WORLD]);
		}
		if (Q_stricmp("region", spawnVars[i][0]) == 0)
		{
			g_entities[ENTITYNUM_WORLD].s.radius = atoi(spawnVars[i][1]);
		}
		if (Q_stricmp("distancecull", spawnVars[i][0]) == 0)
		{
			g_entities[ENTITYNUM_WORLD].max_health = static_cast<int>(static_cast<float>(atoi(spawnVars[i][1])) * 0.7f);
		}
	}

	G_SpawnString("classname", "", &s);
	if (Q_stricmp(s, "worldspawn"))
	{
		G_Error("SP_worldspawn: The first entity isn't 'worldspawn'");
	}

	// make some data visible to connecting client
	G_SpawnString("music", "", &s);
	gi.SetConfigstring(CS_MUSIC, s);

	G_SpawnString("message", "", &s);
	gi.SetConfigstring(CS_MESSAGE, s); // map specific message

	G_SpawnString("gravity", "800", &s);
	extern SavedGameJustLoaded_e g_eSavedGameJustLoaded;
	if (g_eSavedGameJustLoaded != eFULL)
	{
		gi.cvar_set("g_gravity", s);
	}

	G_SpawnString("soundSet", "default", &s);
	gi.SetConfigstring(CS_AMBIENT_SET, s);

	//Lightstyles
	gi.SetConfigstring(CS_LIGHT_STYLES + LS_STYLES_START * 3 + 0, defaultStyles[0][0]);
	gi.SetConfigstring(CS_LIGHT_STYLES + LS_STYLES_START * 3 + 1, defaultStyles[0][1]);
	gi.SetConfigstring(CS_LIGHT_STYLES + LS_STYLES_START * 3 + 2, defaultStyles[0][2]);

	for (i = 1; i < LS_NUM_STYLES; i++)
	{
		char temp[32] = {};
		Com_sprintf(temp, sizeof temp, "ls_%dr", i);
		G_SpawnString(temp, defaultStyles[i][0], &s);
		const int lengthRed = strlen(s);
		gi.SetConfigstring(CS_LIGHT_STYLES + (i + LS_STYLES_START) * 3 + 0, s);

		Com_sprintf(temp, sizeof temp, "ls_%dg", i);
		G_SpawnString(temp, defaultStyles[i][1], &s);
		const int lengthGreen = strlen(s);
		gi.SetConfigstring(CS_LIGHT_STYLES + (i + LS_STYLES_START) * 3 + 1, s);

		Com_sprintf(temp, sizeof temp, "ls_%db", i);
		G_SpawnString(temp, defaultStyles[i][2], &s);
		const int lengthBlue = strlen(s);
		gi.SetConfigstring(CS_LIGHT_STYLES + (i + LS_STYLES_START) * 3 + 2, s);

		if (lengthRed != lengthGreen || lengthGreen != lengthBlue)
		{
			Com_Error(ERR_DROP, "Style %d has inconsistent lengths: R %d, G %d, B %d",
				i, lengthRed, lengthGreen, lengthBlue);
		}
	}

	G_SpawnString("breath", "0", &s);
	gi.cvar_set("cg_drawBreath", s);

	G_SpawnString("clearstats", "1", &s);
	gi.cvar_set("g_clearstats", s);

	if (G_SpawnString("tier_storyinfo", "", &s))
	{
		gi.cvar_set("tier_storyinfo", s);
	}

	g_entities[ENTITYNUM_WORLD].s.number = ENTITYNUM_WORLD;
	g_entities[ENTITYNUM_WORLD].classname = "worldspawn";
}

/*
-------------------------
G_ParsePrecaches
-------------------------
*/

static void G_ParsePrecaches()
{
	//Clear any old lists
	if (!as_preCacheMap)
	{
		as_preCacheMap = new namePrecache_m;
	}

	as_preCacheMap->clear();

	for (int i = 0; i < globals.num_entities; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if VALIDSTRING(ent->soundSet)
		{
			(*as_preCacheMap)[static_cast<char*>(ent->soundSet)] = 1;
		}
	}
}

void G_ASPreCacheFree()
{
	if (as_preCacheMap)
	{
		delete as_preCacheMap;
		as_preCacheMap = nullptr;
	}
}

/*
==============
G_SpawnEntitiesFromString

Parses textual entity definitions out of an entstring and spawns gentities.
==============
*/
extern int num_waypoints;
extern qboolean NPCsPrecached;

static qboolean SP_bsp_worldspawn()
{
	return qtrue;
}

void G_SubBSPSpawnEntitiesFromString(const char* entityString, vec3_t posOffset, vec3_t angOffset)
{
	const char* entities = nullptr;

	entities = entityString;

	// allow calls to G_Spawn*()
	spawning = qtrue;
	NPCsPrecached = qfalse;
	numSpawnVars = 0;

	// the worldspawn is not an actual entity, but it still
	// has a "spawn" function to perform any global setup
	// needed by a level (setting configstrings or cvars, etc)
	if (!G_ParseSpawnVars(&entities))
	{
		G_Error("SpawnEntities: no entities");
	}

	// Skip this guy if its worldspawn fails
	if (!SP_bsp_worldspawn())
	{
		return;
	}

	// parse ents
	while (G_ParseSpawnVars(&entities))
	{
		G_SpawnSubBSPGEntityFromSpawnVars(posOffset, angOffset);
	}
}

static void G_SpawnExtraEntitiesFromString(const char* entityString)
{
	const char* entities = nullptr;

	entities = entityString;

	// allow calls to G_Spawn*()
	spawning = qtrue;
	NPCsPrecached = qfalse;
	numSpawnVars = 0;

	// parse ents
	while (G_ParseSpawnVars(&entities))
	{
		G_SpawnGEntityFromSpawnVars();
	}

	spawning = qfalse; // any future calls to G_Spawn*() will be errors
}

void G_SpawnEntitiesFromString(const char* entity_string)
{
	const char* entities = nullptr;

	entities = entity_string;

	// allow calls to G_Spawn*()
	spawning = qtrue;
	NPCsPrecached = qfalse;
	numSpawnVars = 0;

	// the worldspawn is not an actual entity, but it still
	// has a "spawn" function to perform any global setup
	// needed by a level (setting configstrings or cvars, etc)
	if (!G_ParseSpawnVars(&entities))
	{
		G_Error("SpawnEntities: no entities");
	}

	SP_worldspawn();

	// parse ents
	while (G_ParseSpawnVars(&entities))
	{
		G_SpawnGEntityFromSpawnVars();
	}

	//Search the entities for precache information
	G_ParsePrecaches();
#else
void* precachedKyle = 0;
void scriptrunner_run(gentity_t* ent);

/*QUAKED worldspawn (0 0 0) ?

Every map should have exactly one worldspawn.
"music"		music wav file
"gravity"	800 is default gravity
"message"	Text to print during connection process

BSP Options
"gridsize"     size of lighting grid to "X Y Z". default="64 64 128"
"ambient"      scale of global light (from _color)
"fog"          shader name of the global fog texture - must include the full path, such as "textures/rj/fog1"
"distancecull" value for vis for the maximum viewing distance
"chopsize"     value for bsp on the maximum polygon / portal size
"ls_Xr"	override lightstyle X with this pattern for Red.
"ls_Xg"	green (valid patterns are "a-z")
"ls_Xb"	blue (a is OFF, z is ON)

"fogstart"		override fog start distance and force linear
"radarrange" for Siege/Vehicle radar - default range is 2500
*/
void LoadDynamicMusic(void);
extern void EWebPrecache(void); //g_items.c
float g_cullDistance;

static void SP_worldspawn(void)
{
	char* text = NULL;
	int i = 0;

	//I want to "cull" entities out of net sends to clients to reduce
	//net traffic on our larger open maps -rww
	G_SpawnFloat("distanceCull", "6000.0", &g_cullDistance);
	trap->SetServerCull(g_cullDistance);

	G_SpawnString("classname", "", &text);
	if (Q_stricmp(text, "worldspawn"))
	{
		trap->Error(ERR_DROP, "SP_worldspawn: The first entity isn't 'worldspawn'");
	}

	for (i = 0; i < level.numSpawnVars; i++)
	{
		if (Q_stricmp("spawnscript", level.spawnVars[i][0]) == 0)
		{
			//ONly let them set spawnscript, we don't want them setting an angle or something on the world.
			G_ParseField(level.spawnVars[i][0], level.spawnVars[i][1], &g_entities[ENTITYNUM_WORLD]);
		}
	}
	//The server will precache the standard model and animations, so that there is no hit
	//when the first client connnects.
	if (!bgpa_ftext_loaded)
	{
		bg_parse_animation_file("models/players/_humanoid/animation.cfg", bgHumanoidAnimations, qtrue);
	}

	if (!precachedKyle)
	{
		trap->G2API_InitGhoul2Model(&precachedKyle, "models/players/"DEFAULT_MODEL"/model.glm", 0, 0, -20, 0, 0);

		if (precachedKyle)
		{
			const int defSkin = trap->R_RegisterSkin("models/players/kyle/model_default.skin");
			trap->G2API_SetSkin(precachedKyle, 0, defSkin, defSkin);
		}
	}

	if (!g2SaberInstance)
	{
		trap->G2API_InitGhoul2Model(&g2SaberInstance, DEFAULT_SABER_MODEL, 0, 0, -20, 0, 0);

		if (g2SaberInstance)
		{
			// indicate we will be bolted to model 0 (ie the player) on bolt 0 (always the right hand) when we get copied
			trap->G2API_SetBoltInfo(g2SaberInstance, 0, 0);
			// now set up the gun bolt on it
			trap->G2API_AddBolt(g2SaberInstance, 0, "*blade1");
		}
	}

	if (level.gametype == GT_SIEGE)
	{
		//a tad bit of a hack, but..
		EWebPrecache();
	}

	// make some data visible to connecting client
	trap->SetConfigstring(CS_GAME_VERSION, GAME_VERSION);

	trap->SetConfigstring(CS_LEVEL_START_TIME, va("%i", level.startTime));

	G_SpawnString("music", "", &text);
	if (strcmp(text, "") == 0)
	{
		//ok there isn't a given music file for this map, check for dynamic music.
		LoadDynamicMusic();
	}
	trap->SetConfigstring(CS_MUSIC, text);

	G_SpawnString("message", "", &text);
	trap->SetConfigstring(CS_MESSAGE, text); // map specific message

	trap->SetConfigstring(CS_MOTD, g_motd.string); // message of the day

	G_SpawnString("gravity", "800", &text);
	trap->Cvar_Set("g_gravity", text);
	trap->Cvar_Update(&g_gravity);

	G_SpawnString("enableBreath", "0", &text);

	// SP's "breath" (SP sets cg_drawBreath from it): cold breath at the mouths on hoth2, hoth3, t3_rift, bubbles under
	// water on yavin2. The clients draw it (cg_players.c CG_MapBreathPuffs).
	G_SpawnString("breath", "0", &text);
	trap->SetConfigstring(CS_BREATH, text);

	G_SpawnString("soundSet", "default", &text);
	trap->SetConfigstring(CS_GLOBAL_AMBIENT_SET, text);

	g_entities[ENTITYNUM_WORLD].s.number = ENTITYNUM_WORLD;
	g_entities[ENTITYNUM_WORLD].r.ownerNum = ENTITYNUM_NONE;
	g_entities[ENTITYNUM_WORLD].classname = "worldspawn";

	g_entities[ENTITYNUM_NONE].s.number = ENTITYNUM_NONE;
	g_entities[ENTITYNUM_NONE].r.ownerNum = ENTITYNUM_NONE;
	g_entities[ENTITYNUM_NONE].classname = "nothing";

	// see if we want a warmup time
	trap->SetConfigstring(CS_WARMUP, "");
	if (g_restarted.integer)
	{
		trap->Cvar_Set("g_restarted", "0");
		trap->Cvar_Update(&g_restarted);
		level.warmupTime = 0;
	}
	else if (g_doWarmup.integer
		&& level.gametype != GT_DUEL
		&& level.gametype != GT_POWERDUEL
		&& level.gametype != GT_SIEGE
		&& level.gametype != GT_SINGLE_PLAYER)
	{
		// Turn it on
		level.warmupTime = -1;
		trap->SetConfigstring(CS_WARMUP, va("%i", level.warmupTime));
		G_LogPrintf("Warmup:\n");
	}

	trap->SetConfigstring(CS_LIGHT_STYLES + LS_STYLES_START * 3 + 0, defaultStyles[0][0]);
	trap->SetConfigstring(CS_LIGHT_STYLES + LS_STYLES_START * 3 + 1, defaultStyles[0][1]);
	trap->SetConfigstring(CS_LIGHT_STYLES + LS_STYLES_START * 3 + 2, defaultStyles[0][2]);

	for (i = 1; i < LS_NUM_STYLES; i++)
	{
		char temp[32] = { 0 };
		Com_sprintf(temp, sizeof temp, "ls_%dr", i);
		G_SpawnString(temp, defaultStyles[i][0], &text);
		const int lengthRed = strlen(text);
		trap->SetConfigstring(CS_LIGHT_STYLES + (i + LS_STYLES_START) * 3 + 0, text);

		Com_sprintf(temp, sizeof temp, "ls_%dg", i);
		G_SpawnString(temp, defaultStyles[i][1], &text);
		const int lengthGreen = strlen(text);
		trap->SetConfigstring(CS_LIGHT_STYLES + (i + LS_STYLES_START) * 3 + 1, text);

		Com_sprintf(temp, sizeof temp, "ls_%db", i);
		G_SpawnString(temp, defaultStyles[i][2], &text);
		const int lengthBlue = strlen(text);
		trap->SetConfigstring(CS_LIGHT_STYLES + (i + LS_STYLES_START) * 3 + 2, text);

		if (lengthRed != lengthGreen || lengthGreen != lengthBlue)
		{
			Com_Error(ERR_DROP, "Style %d has inconsistent lengths: R %d, G %d, B %d", i, lengthRed, lengthGreen, lengthBlue);
		}
	}
}

//rww - Planning on having something here?
static qboolean SP_bsp_worldspawn(void)
{
	return qtrue;
}

static void G_PrecacheSoundsets(void)
{
	int countedSets = 0;

	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (ent->inuse && ent->soundSet && ent->soundSet[0])
		{
			if (countedSets >= MAX_AMBIENT_SETS)
			{
				Com_Error(ERR_DROP, "MAX_AMBIENT_SETS was exceeded! (too many soundsets)\n");
			}

			ent->s.soundSetIndex = G_SoundSetIndex(ent->soundSet);
			countedSets++;
		}
	}
}

static void G_LinkLocations(void)
{
	int i = 0, n = 0;

	if (level.locations.linked)
		return;

	level.locations.linked = qtrue;

	trap->SetConfigstring(CS_LOCATIONS, "unknown");

	for (i = 0, n = 1; i < level.locations.num; i++)
	{
		level.locations.data[i].cs_index = n;
		trap->SetConfigstring(CS_LOCATIONS + n, level.locations.data[i].message);
		n++;
	}
	// All linked together now
}

/*
==============
G_SpawnEntitiesFromString

Parses textual entity definitions out of an entstring and spawns gentities.
==============
*/
/*
-------------------------
Missions (GT_SINGLE_PLAYER), DH 2026-11-02

Extra entities: ext_data/mission_ents/<map>.ent adds entities to a campaign map in a mission (the valley duel waves,
...), written like a BSP entity string ({ "key" "value" ... }). SP never reads it (its override is maps/<map>.ent).

Force puzzles: a force push / pull puzzle object (a force-activated func_door, a func_static with F_PUSH / F_PULL) can
also be used with the Use key by any player, as if pushed or pulled (TryUse calls its use function, as the push does),
so a group nobody picked push or pull for is not stuck.
-------------------------
*/
#define MISSION_ENTS_MAXSIZE	65536

static void G_MissionSpawnExtraEntities(void)
{
	static char buf[MISSION_ENTS_MAXSIZE];
	char mapname[MAX_QPATH] = { 0 }, path[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;
	int count = 0;

	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	Com_sprintf(path, sizeof path, "ext_data/mission_ents/%s.ent", mapname);
	const int len = trap->FS_Open(path, &f, FS_READ);
	if (!f)
	{
		return;
	}
	if (len <= 0 || len >= (int)sizeof buf)
	{
		trap->FS_Close(f);
		Com_Printf(S_COLOR_YELLOW "Missions: %s is empty or too big\n", path);
		return;
	}
	trap->FS_Read(buf, len, f);
	buf[len] = 0;
	trap->FS_Close(f);

	const char* p = buf;
	while (1)
	{
		const char* token = COM_Parse(&p);
		if (!token[0])
		{
			break;
		}
		if (token[0] != '{')
		{
			Com_Printf(S_COLOR_YELLOW "Missions: %s: { expected, found %s\n", path, token);
			break;
		}
		level.numSpawnVars = 0;
		level.numSpawnVarChars = 0;
		while (1)
		{
			char key[MAX_TOKEN_CHARS] = { 0 };
			token = COM_Parse(&p);
			if (!token[0] || token[0] == '}')
			{
				break;
			}
			Q_strncpyz(key, token, sizeof key);
			token = COM_Parse(&p);
			if (!token[0] || level.numSpawnVars >= MAX_SPAWN_VARS)
			{
				Com_Printf(S_COLOR_YELLOW "Missions: %s: bad entity (key %s)\n", path, key);
				return;
			}
			level.spawnVars[level.numSpawnVars][0] = G_AddSpawnVarToken(key);
			level.spawnVars[level.numSpawnVars][1] = G_AddSpawnVarToken(token);
			level.numSpawnVars++;
		}
		G_SpawnGEntityFromSpawnVars(qfalse);
		count++;
	}
	Com_Printf("Missions: %i extra entities from %s\n", count, path);
}

static void G_MissionForceUsePuzzles(void)
{
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		if (!ent->inuse || !ent->classname || !ent->use)
		{
			continue;
		}
		if (!Q_stricmp(ent->classname, "func_door") && ent->spawnflags & 2 /*FORCE_ACTIVATE*/
			|| !Q_stricmp(ent->classname, "func_static") && ent->spawnflags & (1 | 2) /*F_PUSH, F_PULL*/)
		{
			ent->r.svFlags |= SVF_PLAYER_USABLE;
		}
	}
}

extern void G_MissionCutsceneLevelStart(void);
// The clients count the map's misc_model_static in the order of the map (cg_spawn.c, cgs.miscStaticModels), leaving out what
// their filters leave out - these, without single player's difficulty (which the server leaves out after them): the number
// of the one spawning now in their list, -1 when it is none of the map's own (a sub-BSP's, a mission's extra entities).
// g_things.c tells the clients by it which ones it took (CS_MAP_STATICS).
int g_mapStaticNumber = -1;
static int s_mapStaticCount = 0;

static int G_MapStaticNumber(void)
{
	static const char* gametypeNames[] = { "ffa", "holocron", "jedimaster", "duel", "powerduel", "single", "team", "siege",
		"ctf", "cty", "MB" };
	char* value = NULL;
	int i = 0;
	if (!G_SpawnString("classname", "", &value) || Q_stricmp(value, "misc_model_static") != 0)
	{
		return -1;
	}
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		G_SpawnInt("notsingle", "0", &i);
		if (i)
		{
			return -1;
		}
	}
	if (level.gametype >= GT_TEAM)
	{
		G_SpawnInt("notteam", "0", &i);
	}
	else
	{
		G_SpawnInt("notfree", "0", &i);
	}
	if (i)
	{
		return -1;
	}
	if (G_SpawnString("gametype", NULL, &value) && level.gametype >= GT_FFA && level.gametype < GT_MAX_GAME_TYPE
		&& !strstr(value, gametypeNames[level.gametype]))
	{
		return -1;
	}
	return s_mapStaticCount++;
}

/*
-------------------------
Free for all / team on the campaign maps, DH 2026-12-19

ext_data/mp_ents/<map>.ent, when there is one, takes the place of a campaign map's entities in GT_FFA and GT_TEAM (the
JKO maps made into duel maps: spawn points, weapons, items, doors and lifts without their scripts, no NPCs), written
like a BSP entity string ({ "key" "value" ... }). Missions (GT_SINGLE_PLAYER) and the other game types keep the map's
own. Of the map's entities only these stay: its worldspawn (gravity, light styles, ... - the music and message come from
the file's worldspawn, the map's spawn script does not run) and its misc_model_static, in their order, for the clients'
list of them (CS_MAP_STATICS). (These files were maps/<map>.ent, which the engine used in every game type.)
-------------------------
*/
#define MP_ENTS_MAXSIZE	(256 * 1024)

static char s_mpEnts[MP_ENTS_MAXSIZE];
static char s_mpEntsPath[MAX_QPATH];

// reads the map's file into s_mpEnts: qfalse when this game type or this map has none
static qboolean G_MPEntsLoad(void)
{
	char mapname[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;

	s_mpEnts[0] = 0;
	if (level.gametype != GT_FFA && level.gametype != GT_TEAM)
	{
		return qfalse;
	}
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	Com_sprintf(s_mpEntsPath, sizeof s_mpEntsPath, "ext_data/mp_ents/%s.ent", mapname);
	const int len = trap->FS_Open(s_mpEntsPath, &f, FS_READ);
	if (!f)
	{
		return qfalse;
	}
	if (len <= 0 || len >= (int)sizeof s_mpEnts)
	{
		trap->FS_Close(f);
		Com_Printf(S_COLOR_YELLOW "%s is empty or too big: the map's own entities are used\n", s_mpEntsPath);
		return qfalse;
	}
	trap->FS_Read(s_mpEnts, len, f);
	s_mpEnts[len] = 0;
	trap->FS_Close(f);
	return qtrue;
}

// g_main.c: this map has a file for this game type, so it is not a mission map here (not sent on to Missions)
qboolean G_MPEntsExist(const char* mapname)
{
	char path[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;

	if (level.gametype != GT_FFA && level.gametype != GT_TEAM || !mapname || !mapname[0])
	{
		return qfalse;
	}
	Com_sprintf(path, sizeof path, "ext_data/mp_ents/%s.ent", mapname);
	const int len = trap->FS_Open(path, &f, FS_READ);
	if (!f)
	{
		return qfalse;
	}
	trap->FS_Close(f);
	return len > 0 ? qtrue : qfalse;
}

// reads the next { ... } of the file into level.spawnVars: qfalse at the end, or when it is bad
static qboolean G_MPEntsParse(const char** p)
{
	const char* token = COM_Parse(p);

	level.numSpawnVars = 0;
	level.numSpawnVarChars = 0;
	if (!token[0])
	{
		return qfalse;
	}
	if (token[0] != '{')
	{
		Com_Printf(S_COLOR_YELLOW "%s: { expected, found %s\n", s_mpEntsPath, token);
		return qfalse;
	}
	while (1)
	{
		char key[MAX_TOKEN_CHARS] = { 0 };
		token = COM_Parse(p);
		if (!token[0])
		{
			Com_Printf(S_COLOR_YELLOW "%s: } expected at the end\n", s_mpEntsPath);
			return qfalse;
		}
		if (token[0] == '}')
		{
			return qtrue;
		}
		Q_strncpyz(key, token, sizeof key);
		token = COM_Parse(p);
		if (!token[0] || level.numSpawnVars >= MAX_SPAWN_VARS)
		{
			Com_Printf(S_COLOR_YELLOW "%s: bad entity (key %s)\n", s_mpEntsPath, key);
			return qfalse;
		}
		level.spawnVars[level.numSpawnVars][0] = G_AddSpawnVarToken(key);
		level.spawnVars[level.numSpawnVars][1] = G_AddSpawnVarToken(token);
		level.numSpawnVars++;
	}
}

// the file's worldspawn music and message over the map's worldspawn (in level.spawnVars now, before SP_worldspawn)
static void G_MPEntsWorldspawn(void)
{
	static const char* keys[2] = { "music", "message" };
	char values[2][MAX_TOKEN_CHARS] = { { 0 } };
	qboolean have[2] = { qfalse, qfalse };
	qboolean world = qfalse;
	const char* p = s_mpEnts;
	const char* token = COM_Parse(&p);

	if (token[0] != '{')
	{
		return;
	}
	while (1)
	{
		char key[MAX_TOKEN_CHARS] = { 0 };
		token = COM_Parse(&p);
		if (!token[0] || token[0] == '}')
		{
			break;
		}
		Q_strncpyz(key, token, sizeof key);
		token = COM_Parse(&p);
		if (!token[0])
		{
			break;
		}
		if (!Q_stricmp(key, "classname"))
		{
			world = !Q_stricmp(token, "worldspawn") ? qtrue : qfalse;
		}
		for (int k = 0; k < 2; k++)
		{
			if (!Q_stricmp(key, keys[k]))
			{
				Q_strncpyz(values[k], token, sizeof values[k]);
				have[k] = qtrue;
			}
		}
	}
	if (!world)
	{
		return;
	}
	for (int k = 0; k < 2; k++)
	{
		int i;
		if (!have[k])
		{
			continue;
		}
		for (i = 0; i < level.numSpawnVars; i++)
		{
			if (!Q_stricmp(level.spawnVars[i][0], keys[k]))
			{
				break;
			}
		}
		if (i == level.numSpawnVars)
		{
			if (level.numSpawnVars >= MAX_SPAWN_VARS)
			{
				continue;
			}
			level.spawnVars[i][0] = G_AddSpawnVarToken(keys[k]);
			level.numSpawnVars++;
		}
		level.spawnVars[i][1] = G_AddSpawnVarToken(values[k]);
	}
}

// the file's entities, after the map's misc_model_static (its worldspawn already went over the map's)
static void G_MPEntsSpawn(void)
{
	const char* p = s_mpEnts;
	char* classname = NULL;
	int count = 0;

	while (G_MPEntsParse(&p))
	{
		if (G_SpawnString("classname", "", &classname) && !Q_stricmp(classname, "worldspawn"))
		{
			continue;
		}
		G_SpawnGEntityFromSpawnVars(qfalse);
		count++;
	}
	Com_Printf("%i entities from %s in place of the map's\n", count, s_mpEntsPath);
}

void G_SpawnEntitiesFromString(const qboolean inSubBSP)
{
	// allow calls to G_Spawn*()
	level.spawning = qtrue;
	level.numSpawnVars = 0;

	// the worldspawn is not an actual entity, but it still
	// has a "spawn" function to perform any global setup
	// needed by a level (setting configstrings or cvars, etc)
	if (!G_ParseSpawnVars(qfalse))
	{
		trap->Error(ERR_DROP, "SpawnEntities: no entities");
	}

	// free for all / team on a campaign map: ext_data/mp_ents/<map>.ent in place of its entities
	const qboolean mpEnts = !inSubBSP && G_MPEntsLoad() ? qtrue : qfalse;

	if (!inSubBSP)
	{
		if (mpEnts)
		{
			G_MPEntsWorldspawn();
		}
		SP_worldspawn();
		if (mpEnts)
		{
			g_entities[ENTITYNUM_WORLD].behaviorSet[BSET_SPAWN] = NULL; // (the map's spawn script is the campaign's)
		}
	}
	else
	{
		// Skip this guy if its worldspawn fails
		if (!SP_bsp_worldspawn())
		{
			return;
		}
	}

	// parse ents
	if (!inSubBSP)
	{
		s_mapStaticCount = 0;
	}
	while (G_ParseSpawnVars(inSubBSP))
	{
		g_mapStaticNumber = inSubBSP ? -1 : G_MapStaticNumber();
		if (mpEnts && g_mapStaticNumber < 0)
		{
			continue; // (only the map's misc_model_static stay)
		}
		G_SpawnGEntityFromSpawnVars(inSubBSP);
	}
	g_mapStaticNumber = -1;

	if (mpEnts)
	{
		G_MPEntsSpawn();
	}

	if (!inSubBSP && level.gametype == GT_SINGLE_PLAYER)
	{
		G_MissionCutsceneLevelStart(); // (a replay keeps the map's first cutscene from playing again: g_ICARUScb.c)
		G_MissionSpawnExtraEntities();
		G_MissionForceUsePuzzles();
	}
#endif

	if (g_entities[ENTITYNUM_WORLD].behaviorSet[BSET_SPAWN] && g_entities[ENTITYNUM_WORLD].behaviorSet[BSET_SPAWN][0])
	{
		//World has a spawn script, but we don't want the world in ICARUS and running scripts,
		//so make a scriptrunner and start it going.
		gentity_t* script_runner = G_Spawn();
		if (script_runner)
		{
			script_runner->behaviorSet[BSET_USE] = g_entities[ENTITYNUM_WORLD].behaviorSet[BSET_SPAWN];
			script_runner->count = 1;
#ifdef SP_GAME
			script_runner->e_ThinkFunc = thinkF_scriptrunner_run;
#else
			script_runner->think = scriptrunner_run;
#endif
			script_runner->nextthink = level.time + 100;

#ifdef SP_GAME
			if (Quake3Game()->ValidEntity(script_runner))
			{
				Quake3Game()->InitEntity(script_runner); //ICARUS_InitEnt( script_runner );
			}
		}
	}

	spawning = qfalse; // any future calls to G_Spawn*() will be errors

	if (g_delayedShutdown->integer && delayedShutDown)
	{
		assert(0);
		G_Error("Errors loading map, check the console for them.");
	}
}

void G_LoadExtraEntitiesFile()
{
	char* buffer = nullptr;

	const int len = gi.FS_ReadFile(va("mapentities/%s.eent", level.mapname), reinterpret_cast<void**>(&buffer));

	if (len == -1)
	{
		return;
	}

	G_SpawnExtraEntitiesFromString(buffer);

	gi.FS_FreeFile(buffer);
}
#else
			if (script_runner->inuse)
			{
				trap->ICARUS_InitEnt((sharedEntity_t*)script_runner);
			}
		}
	}

	if (!inSubBSP)
	{
		level.spawning = qfalse; // any future calls to G_Spawn*() will be errors
	}

	G_LinkLocations();

	G_PrecacheSoundsets();
}
#endif
