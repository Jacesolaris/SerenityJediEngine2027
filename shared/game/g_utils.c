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
// g_utils.c -- misc utility functions for game module

#include "cgame/cg_local.h"
#include "game/Q3_Interface.h"
#endif
// g_utils.c -- misc utility functions for game module

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/g_navigator.h"
#include "game/b_local.h"
#else
#include "game/bg_saga.h"
#include "qcommon/q_shared.h"
#endif
#include "game/g_nav.h"

#ifdef SP_GAME
#define ACT_ACTIVE		qtrue
#define ACT_INACTIVE	qfalse
extern void NPC_UseResponse(gentity_t* self, const gentity_t* user, qboolean useWhenDone);
extern qboolean G_Shop_CanTalk(const gentity_t* player, const gentity_t* npc);
extern qboolean G_Shop_TryTalk(gentity_t* player, const gentity_t* npc);
extern qboolean PM_CrouchAnim(int anim);
extern qboolean BG_InDeathAnim(int anim);
/*
=========================================================================

model / sound configstring indexes

=========================================================================
*/
void G_DebugBBox(const vec3_t origin, const vec3_t mins, const vec3_t maxs, int time, int color)
{
	vec3_t corners[8] = { 0 };

	// Compute all 8 corners of the bounding box
	for (int i = 0; i < 8; i++)
	{
		corners[i][0] = origin[0] + ((i & 1) ? maxs[0] : mins[0]);
		corners[i][1] = origin[1] + ((i & 2) ? maxs[1] : mins[1]);
		corners[i][2] = origin[2] + ((i & 4) ? maxs[2] : mins[2]);
	}

	// Draw edges
	for (int i = 0; i < 4; i++)
	{
		G_DebugLine(corners[i], corners[(i + 1) % 4], time, color);
		G_DebugLine(corners[i + 4], corners[((i + 1) % 4) + 4], time, color);
		G_DebugLine(corners[i], corners[i + 4], time, color);
	}
}

/*
================
G_FindConfigstringIndex

================
*/
extern void ForceTelepathy(gentity_t* self);
#else
#include "game/g_public.h"
#include "game/bg_weapons.h"
#include "game/anims.h"
#include "game/surfaceflags.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "game/bg_public.h"
#include "game/bg_vehicles.h"
#include "game/teams.h"
#include <qcommon\q_math.h>
#include <qcommon\q_platform.h>
#include <qcommon\q_string.h>

typedef struct shaderRemap_s
{
	char oldShader[MAX_QPATH];
	char newShader[MAX_QPATH];
	float timeOffset;
} shaderRemap_t;

#define MAX_SHADER_REMAPS 128

int remapCount = 0;
shaderRemap_t remappedShaders[MAX_SHADER_REMAPS];

void AddRemap(const char* oldShader, const char* newShader, const float timeOffset)
{
	for (int i = 0; i < remapCount; i++)
	{
		if (Q_stricmp(oldShader, remappedShaders[i].oldShader) == 0)
		{
			// found it, just update this one
			strcpy(remappedShaders[i].newShader, newShader);
			remappedShaders[i].timeOffset = timeOffset;
			return;
		}
	}
	if (remapCount < MAX_SHADER_REMAPS)
	{
		strcpy(remappedShaders[remapCount].newShader, newShader);
		strcpy(remappedShaders[remapCount].oldShader, oldShader);
		remappedShaders[remapCount].timeOffset = timeOffset;
		remapCount++;
	}
}

const char* BuildShaderStateConfig(void)
{
	static char buff[MAX_STRING_CHARS * 4];

	memset(buff, 0, MAX_STRING_CHARS);
	for (int i = 0; i < remapCount; i++)
	{
		char out[MAX_QPATH * 2 + 5] = { 0 };
		Com_sprintf(out, MAX_QPATH * 2 + 5, "%s=%s:%5.2f@", remappedShaders[i].oldShader, remappedShaders[i].newShader,
			remappedShaders[i].timeOffset);
		Q_strcat(buff, sizeof buff, out);
	}
	return buff;
}
#endif

/*
=========================================================================

model / sound configstring indexes

=========================================================================
*/

/*
================
G_FindConfigstringIndex

================
*/
int G_FindConfigstringIndex(const char* name, const int start, const int max, const qboolean create)
{
	int i = 0;

#ifdef SP_GAME
	if (!name || !name[0])
	{
#else
	int firstFree = 0;

	if (!VALIDSTRING(name))
	{
#endif
		return 0;
	}

	for (i = 1; i < max; i++)
	{
		char s[MAX_STRING_CHARS] = { 0 };
		SHR_GetConfigstring(start + i, s, sizeof s);
		if (!s[0])
		{
#ifdef SP_GAME
			break;
		}
		if (!Q_stricmp(s, name))
		{
			return i;
		}
	}

	if (!create)
	{
		return 0;
	}

	if (i == max)
	{
		//G_Error("G_FindConfigstringIndex: overflow adding %s to set %d-%d", name, start, max);
		Com_Printf(S_COLOR_RED "ERROR: G_FindConfigstringIndex: overflow!" S_COLOR_WHITE "\n");
	}

	gi.SetConfigstring(start + i, name);

	return i;
}

/*
Ghoul2 Insert Start
*/

int G_SkinIndex(const char* name)
{
	return G_FindConfigstringIndex(name, CS_CHARSKINS, MAX_CHARSKINS, qtrue);
}

/*
Ghoul2 Insert End
*/

int G_ModelIndex(const char* name)
{
#else
			// the effects can have blanked slots in the middle (old weather strings, g_svcmds.c G_SetWeather): look
			// at all of them, then take the first free one
			if (start == CS_EFFECTS)
			{
				if (!firstFree)
				{
					firstFree = i;
				}
				continue;
			}
			break;
		}
		if (strcmp(s, name) == 0)
		{
			return i;
		}
	}

	if (!create)
	{
		return 0;
	}

	if (firstFree)
	{
		i = firstFree;
	}

	if (i == max)
	{
		trap->Error(ERR_DROP, "G_FindConfigstringIndex: overflow");
	}

	trap->SetConfigstring(start + i, name);

	if (start == CS_EFFECTS && name[0] == '*')
	{
		// a new global weather effect: clients get it as a configstring change and run it in order, keep the
		// gameplay weather state (acid rain damage) in step with them
		G_WeatherEffectCreated(name); // g_weather.c (as MD9)
	}

	return i;
}

/*
Ghoul2 Insert Start
*/

int G_BoneIndex(const char* name)
{
	return G_FindConfigstringIndex(name, CS_G2BONES, MAX_G2BONES, qtrue);
}

/*
Ghoul2 Insert End
*/

int G_model_index(const char* name)
{
#ifdef _DEBUG_MODEL_PATH_ON_SERVER
	//debug to see if we are shoving data into configstrings for models that don't exist, and if
	//so, where we are doing it from -rww
	fileHandle_t fh;

	trap->FS_Open(name, &fh, FS_READ);
	if (!fh)
	{ //try models/ then, this is assumed for registering models
		trap->FS_Open(va("models/%s", name), &fh, FS_READ);
		if (!fh)
		{
			Com_Printf("ERROR: Server tried to modelIndex %s but it doesn't exist.\n", name);
		}
	}

	if (fh)
	{
		trap->FS_Close(fh);
	}
#endif
#endif
	return G_FindConfigstringIndex(name, CS_MODELS, MAX_MODELS, qtrue);
}

int G_SoundIndex(const char* name)
{
	assert(name && name[0]);
#ifdef SP_GAME
	char stripped[MAX_QPATH] = {};
	COM_StripExtension(name, stripped, sizeof stripped);

	return G_FindConfigstringIndex(stripped, CS_SOUNDS, MAX_SOUNDS, qtrue);
}

int G_EffectIndex(const char* name)
{
	char temp[MAX_QPATH] = {};

	// We just don't want extensions on the things we are registering
	COM_StripExtension(name, temp, sizeof temp);

	return G_FindConfigstringIndex(temp, CS_EFFECTS, MAX_FX, qtrue);
#else
	return G_FindConfigstringIndex(name, CS_SOUNDS, MAX_SOUNDS, qtrue);
}

int G_SoundSetIndex(const char* name)
{
	return G_FindConfigstringIndex(name, CS_AMBIENT_SET, MAX_AMBIENT_SETS, qtrue);
}

int G_EffectIndex(const char* name)
{
	return G_FindConfigstringIndex(name, CS_EFFECTS, MAX_FX, qtrue);
#endif
}

int G_BSPIndex(const char* name)
{
	return G_FindConfigstringIndex(name, CS_BSP_MODELS, MAX_SUB_BSP, qtrue);
}

int G_IconIndex(const char* name)
{
	assert(name && name[0]);
	return G_FindConfigstringIndex(name, CS_ICONS, MAX_ICONS, qtrue);
}

#ifdef SP_GAME
constexpr auto FX_ENT_RADIUS = 32;

//-----------------------------
// Effect playing utilities
//-----------------------------

//-----------------------------
void G_PlayEffect(const int fx_id, const vec3_t origin, const vec3_t fwd)
{
	vec3_t temp = {};

	gentity_t* tent = G_TempEntity(origin, EV_PLAY_EFFECT);
	tent->s.eventParm = fx_id;

	VectorSet(tent->maxs, FX_ENT_RADIUS, FX_ENT_RADIUS, FX_ENT_RADIUS);
	VectorScale(tent->maxs, -1, tent->mins);

	VectorCopy(fwd, tent->pos3);

	// Assume angles, we'll do a cross product on the other end to finish up
	MakeNormalVectors(fwd, tent->pos4, temp);
	gi.linkentity(tent);
}

// Play an effect at the origin of the specified entity
//----------------------------
void G_PlayEffect(const int fx_id, const int entNum, const vec3_t fwd)
{
	vec3_t temp = {};

	gentity_t* tent = G_TempEntity(g_entities[entNum].currentOrigin, EV_PLAY_EFFECT);
	tent->s.eventParm = fx_id;
	tent->s.otherEntityNum = entNum;
	VectorSet(tent->maxs, FX_ENT_RADIUS, FX_ENT_RADIUS, FX_ENT_RADIUS);
	VectorScale(tent->maxs, -1, tent->mins);
	VectorCopy(fwd, tent->pos3);

	// Assume angles, we'll do a cross product on the other end to finish up
	MakeNormalVectors(fwd, tent->pos4, temp);
}

// Play an effect bolted onto the muzzle of the specified client
//----------------------------
void G_PlayEffect(const char* name, const int clientNum)
{
	gentity_t* tent = G_TempEntity(g_entities[clientNum].currentOrigin, EV_PLAY_MUZZLE_EFFECT);
	tent->s.eventParm = G_EffectIndex(name);
	tent->s.otherEntityNum = clientNum;
	VectorSet(tent->maxs, FX_ENT_RADIUS, FX_ENT_RADIUS, FX_ENT_RADIUS);
	VectorScale(tent->maxs, -1, tent->mins);
}

//-----------------------------
void G_PlayEffect(const int fx_id, const vec3_t origin, const vec3_t axis[3])
{
	gentity_t* tent = G_TempEntity(origin, EV_PLAY_EFFECT);
	tent->s.eventParm = fx_id;

	VectorSet(tent->maxs, FX_ENT_RADIUS, FX_ENT_RADIUS, FX_ENT_RADIUS);
	VectorScale(tent->maxs, -1, tent->mins);

	// We can just assume axis[2] from doing a cross product on these.
	VectorCopy(axis[0], tent->pos3);
	VectorCopy(axis[1], tent->pos4);
}

// Effect playing utilities	- bolt an effect to a ghoul2 models bolton point
//-----------------------------
void G_PlayEffect(const int fx_id, const int modelIndex, const int boltIndex, const int entNum, const vec3_t origin,
	const int i_loop_time, const qboolean is_relative)
	//iLoopTime 0 = not looping, 1 for infinite, else duration
{
	gentity_t* tent = G_TempEntity(origin, EV_PLAY_EFFECT);
	tent->s.eventParm = fx_id;

	tent->s.loopSound = i_loop_time;
	tent->s.weapon = is_relative;

	tent->svFlags |= SVF_BROADCAST;
	gi.G2API_AttachEnt(&tent->s.boltInfo, &g_entities[entNum].ghoul2[modelIndex], boltIndex, entNum, modelIndex);
}

//-----------------------------
void G_PlayEffect(const char* name, const vec3_t origin)
{
	constexpr vec3_t up = { 0, 0, 1 };

	G_PlayEffect(G_EffectIndex(name), origin, up);
}

void G_PlayEffect(const int fx_id, const vec3_t origin)
{
	constexpr vec3_t up = { 0, 0, 1 };

	G_PlayEffect(fx_id, origin, up);
}

//-----------------------------
void G_PlayEffect(const char* name, const vec3_t origin, const vec3_t fwd)
{
	G_PlayEffect(G_EffectIndex(name), origin, fwd);
}

//-----------------------------
void G_PlayEffect(const char* name, const vec3_t origin, const vec3_t axis[3])
{
	G_PlayEffect(G_EffectIndex(name), origin, axis);
}

void G_StopEffect(const int fx_id, const int modelIndex, const int boltIndex, const int entNum)
{
	gentity_t* tent = G_TempEntity(g_entities[entNum].currentOrigin, EV_STOP_EFFECT);
	tent->s.eventParm = fx_id;
	tent->svFlags |= SVF_BROADCAST;
	gi.G2API_AttachEnt(&tent->s.boltInfo, &g_entities[entNum].ghoul2[modelIndex], boltIndex, entNum, modelIndex);
}

void G_StopEffect(const char* name, const int modelIndex, const int boltIndex, const int entNum)
{
	G_StopEffect(G_EffectIndex(name), modelIndex, boltIndex, entNum);
}

//===Bypass network for sounds on specific channels====================

extern void cgi_S_StartSound(const vec3_t origin, int entityNum, int entchannel, sfxHandle_t sfx);
#include "cgame/cg_media.h"	//access to cgs
#include <icarus\IcarusInterface.h>
extern qboolean CG_TryPlayCustomSound(vec3_t origin, const int entityNum, const soundChannel_t channel, const char* sound_name, const int custom_sound_set);
extern cvar_t* g_timescale;
//NOTE: Do NOT Try to use this before the cgame DLL is valid, it will NOT work!
void G_SoundOnEnt(const gentity_t* ent, const soundChannel_t channel, const char* sound_path)
{
	const int index = G_SoundIndex(sound_path);

	if (!ent)
	{
		return;
	}
	if (g_timescale->integer > 50)
	{
		//Skip the sound!
		return;
	}

	cgi_S_UpdateEntityPosition(ent->s.number, ent->currentOrigin);
	if (cgs.sound_precache[index])
	{
		cgi_S_StartSound(nullptr, ent->s.number, channel, cgs.sound_precache[index]);
	}
	else
	{
		CG_TryPlayCustomSound(nullptr, ent->s.number, channel, sound_path, -1);
	}
}

void G_SoundIndexOnEnt(const gentity_t* ent, const soundChannel_t channel, const int index)
{
	if (!ent)
	{
		return;
	}

	cgi_S_UpdateEntityPosition(ent->s.number, ent->currentOrigin);
	if (cgs.sound_precache[index])
	{
		cgi_S_StartSound(nullptr, ent->s.number, channel, cgs.sound_precache[index]);
	}
}

extern cvar_t* g_skippingcin;

void G_SpeechEvent(const gentity_t* self, const int event)
{
	if (in_camera
		&& g_skippingcin
		&& g_skippingcin->integer)
	{
		//Skipping a cinematic, so skip NPC voice sounds...
		return;
	}
	//update entity pos, too
	cgi_S_UpdateEntityPosition(self->s.number, self->currentOrigin);
	switch (event)
	{
	case EV_ANGER1: //Say when acquire an enemy when didn't have one before
	case EV_ANGER2:
	case EV_ANGER3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*anger%i.wav", event - EV_ANGER1 + 1),
			CS_COMBAT);
		break;
	case EV_VICTORY1: //Say when killed an enemy
	case EV_VICTORY2:
	case EV_VICTORY3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*victory%i.wav", event - EV_VICTORY1 + 1),
			CS_COMBAT);
		break;
	case EV_CONFUSE1: //Say when confused
	case EV_CONFUSE2:
	case EV_CONFUSE3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*confuse%i.wav", event - EV_CONFUSE1 + 1),
			CS_COMBAT);
		break;
	case EV_PUSHED1: //Say when pushed
	case EV_PUSHED2:
	case EV_PUSHED3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*pushed%i.wav", event - EV_PUSHED1 + 1),
			CS_COMBAT);
		break;
	case EV_CHOKE1: //Say when choking
	case EV_CHOKE2:
	case EV_CHOKE3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*choke%i.wav", event - EV_CHOKE1 + 1),
			CS_COMBAT);
		break;
	case EV_FFWARN: //Warn ally to stop shooting you
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, "*ffwarn.wav", CS_COMBAT);
		break;
	case EV_FFTURN: //Turn on ally after being shot by them
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, "*ffturn.wav", CS_COMBAT);
		break;
		//extra sounds for ST
	case EV_CHASE1:
	case EV_CHASE2:
	case EV_CHASE3:
		if (!CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*chase%i.wav", event - EV_CHASE1 + 1), CS_EXTRA))
		{
			CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*anger%i.wav", Q_irand(1, 3)), CS_COMBAT);
		}
		break;
	case EV_COVER1:
	case EV_COVER2:
	case EV_COVER3:
	case EV_COVER4:
	case EV_COVER5:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*cover%i.wav", event - EV_COVER1 + 1), CS_EXTRA);
		break;
	case EV_DETECTED1:
	case EV_DETECTED2:
	case EV_DETECTED3:
	case EV_DETECTED4:
	case EV_DETECTED5:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*detected%i.wav", event - EV_DETECTED1 + 1),
			CS_EXTRA);
		break;
	case EV_GIVEUP1:
	case EV_GIVEUP2:
	case EV_GIVEUP3:
	case EV_GIVEUP4:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*giveup%i.wav", event - EV_GIVEUP1 + 1),
			CS_EXTRA);
		break;
	case EV_LOOK1:
	case EV_LOOK2:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*look%i.wav", event - EV_LOOK1 + 1), CS_EXTRA);
		break;
	case EV_LOST1:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, "*lost1.wav", CS_EXTRA);
		break;
	case EV_OUTFLANK1:
	case EV_OUTFLANK2:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*outflank%i.wav", event - EV_OUTFLANK1 + 1),
			CS_EXTRA);
		break;
	case EV_ESCAPING1:
	case EV_ESCAPING2:
	case EV_ESCAPING3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*escaping%i.wav", event - EV_ESCAPING1 + 1),
			CS_EXTRA);
		break;
	case EV_SIGHT1:
	case EV_SIGHT2:
	case EV_SIGHT3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*sight%i.wav", event - EV_SIGHT1 + 1), CS_EXTRA);
		break;
	case EV_SOUND1:
	case EV_SOUND2:
	case EV_SOUND3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*sound%i.wav", event - EV_SOUND1 + 1), CS_EXTRA);
		break;
	case EV_SUSPICIOUS1:
	case EV_SUSPICIOUS2:
	case EV_SUSPICIOUS3:
	case EV_SUSPICIOUS4:
	case EV_SUSPICIOUS5:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*suspicious%i.wav", event - EV_SUSPICIOUS1 + 1),
			CS_EXTRA);
		break;
		//extra sounds for Jedi
	case EV_COMBAT1:
	case EV_COMBAT2:
	case EV_COMBAT3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*combat%i.wav", event - EV_COMBAT1 + 1),
			CS_JEDI);
		break;
	case EV_JDETECTED1:
	case EV_JDETECTED2:
	case EV_JDETECTED3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*jdetected%i.wav", event - EV_JDETECTED1 + 1),
			CS_JEDI);
		break;
	case EV_TAUNT1:
	case EV_TAUNT2:
	case EV_TAUNT3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*taunt%i.wav", event - EV_TAUNT1 + 1), CS_JEDI);
		break;
	case EV_JCHASE1:
	case EV_JCHASE2:
	case EV_JCHASE3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*jchase%i.wav", event - EV_JCHASE1 + 1),
			CS_JEDI);
		break;
	case EV_JLOST1:
	case EV_JLOST2:
	case EV_JLOST3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*jlost%i.wav", event - EV_JLOST1 + 1), CS_JEDI);
		break;
	case EV_DEFLECT1:
	case EV_DEFLECT2:
	case EV_DEFLECT3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*deflect%i.wav", event - EV_DEFLECT1 + 1),
			CS_JEDI);
		break;
	case EV_GLOAT1:
	case EV_GLOAT2:
	case EV_GLOAT3:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, va("*gloat%i.wav", event - EV_GLOAT1 + 1), CS_JEDI);
		break;
	case EV_PUSHFAIL:
		CG_TryPlayCustomSound(nullptr, self->s.number, CHAN_VOICE, "*pushfail.wav", CS_JEDI);
		break;
	default:;
	}
}

//=====================================================================

/*
=============
G_Find

Searches all active entities for the next one that holds
the matching string at fieldofs (use the FOFS() macro) in the structure.

Searches beginning at the entity after from, or the beginning if NULL
NULL will be returned if the end of the list is reached.

=============
*/
gentity_t* G_Find(gentity_t* from, const int fieldofs, const char* match)
{
	if (!match || !match[0])
	{
		return nullptr;
	}

	if (!from)
		from = g_entities;
	else
		from++;

	//	for ( ; from < &g_entities[globals.num_entities] ; from++)
	int i = from - g_entities;
	for (; i < globals.num_entities; i++)
	{
		//		if (!from->inuse)
		if (!PInUse(i))
			continue;

		from = &g_entities[i];
		const char* s = *reinterpret_cast<char**>(reinterpret_cast<byte*>(from) + fieldofs);
		if (!s)
			continue;
		if (!Q_stricmp(s, match))
			return from;
	}

	return nullptr;
}
#else
//=====================================================================

// SJE: does this player model use its own skeleton (its model.glm names a GLA outside players/_humanoid/ that has an
// animation.cfg and everything the player code needs)? Like SP, such a model then gets its own GLA and anim set
// instead of the shared _humanoid one. Same rule as the cgame (BG_ModelOwnSkeletonGLA). Cached per model folder.
#define MAX_OWN_SKELETON_CACHE 128
typedef struct ownSkeletonCache_s {
	char		model[MAX_QPATH];
	int			skelFlags;	// BG_ModelSkeletonFlags (SKELF_*), 0 = no own skeleton
} ownSkeletonCache_t;

static ownSkeletonCache_t ownSkeletonCache[MAX_OWN_SKELETON_CACHE];
static int numOwnSkeletonCache = 0;

// SKELF_* of the model's own skeleton (0 = none / unusable). Which of these a class needs: BG_ClassSkeletonOk.
int G_ModelSkeletonFlags(const char* model)
{
	char folder[MAX_QPATH] = { 0 };

	if (!model || !model[0])
	{
		return 0;
	}

	Q_strncpyz(folder, model, sizeof folder);
	char* p = strchr(folder, '/');
	if (p)
	{
		*p = 0;
	}
	p = strchr(folder, '|');
	if (p)
	{
		*p = 0;
	}
	if (!folder[0])
	{
		return 0;
	}

	for (int i = 0; i < numOwnSkeletonCache; i++)
	{
		if (!Q_stricmp(ownSkeletonCache[i].model, folder))
		{
			return ownSkeletonCache[i].skelFlags;
		}
	}

	const int skelFlags = BG_ModelSkeletonFlags(folder);

	if (numOwnSkeletonCache < MAX_OWN_SKELETON_CACHE)
	{
		Q_strncpyz(ownSkeletonCache[numOwnSkeletonCache].model, folder, sizeof ownSkeletonCache[numOwnSkeletonCache].model);
		ownSkeletonCache[numOwnSkeletonCache].skelFlags = skelFlags;
		numOwnSkeletonCache++;
	}
	return skelFlags;
}

qboolean G_ModelHasOwnSkeleton(const char* model)
{
	return G_ModelSkeletonFlags(model) ? qtrue : qfalse;
}

//see if we can or should allow this guy to use a custom skeleton -rww
qboolean G_PlayerHasCustomSkeleton(gentity_t* ent)
{
	char userinfo[MAX_INFO_STRING] = { 0 };

	if (!ent || !ent->client || ent->s.number >= MAX_CLIENTS)
	{
		return qfalse;
	}
	if (level.gametype == GT_SIEGE)
	{
		// siege forces class models through its own path; keep it as it was
		return qfalse;
	}

	trap->GetUserinfo(ent->s.number, userinfo, sizeof userinfo);
	// (G_AssignClassAndScaleFromModel already resets a model the class may not use; this is the same rule)
	const int skelFlags = G_ModelSkeletonFlags(G_PlayerModelString(ent->s.number, userinfo));
	return skelFlags && BG_ClassSkeletonOk(ent->client->pers.botclass, skelFlags) ? qtrue : qfalse;
}

/*
================
G_TeamCommand

Broadcasts a command to only a specific team
================
*/
void G_TeamCommand(const team_t team, char* cmd)
{
	for (int i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected == CON_CONNECTED)
		{
			if (level.clients[i].sess.sessionTeam == team)
			{
				trap->SendServerCommand(i, va("%s", cmd));
			}
		}
	}
}

/*
=============
G_Find

Searches all active entities for the next one that holds
the matching string at fieldofs (use the FOFS() macro) in the structure.

Searches beginning at the entity after from, or the beginning if NULL
NULL will be returned if the end of the list is reached.

=============
*/
gentity_t* G_Find(gentity_t* from, const int fieldofs, const char* match)
{
	// Safety: invalid offset or null match string
	if (fieldofs <= 0 || !match)
	{
		return NULL;
	}

	// Start search
	if (!from)
	{
		from = g_entities;
	}
	else
	{
		from++;
	}

	for (; from < &g_entities[level.num_entities]; from++)
	{
		if (!from->inuse)
		{
			continue;
		}

		// Extract the string field at offset
		const char* s = *(const char**)((byte*)from + fieldofs);

		if (!s)
		{
			continue;
		}

		if (!Q_stricmp(s, match))
		{
			return from;
		}
	}

	return NULL;
}
#endif

/*
============
G_RadiusList - given an origin and a radius, return all entities that are in use that are within the list
============
*/
int G_RadiusList(vec3_t origin, float radius, const gentity_t* ignore,
	const qboolean take_damage, gentity_t* ent_list[MAX_GENTITIES])
{
#ifdef SP_GAME
	// FIX: move large array off stack → static buffer
	static gentity_t* entity_list[MAX_GENTITIES];

	vec3_t mins = { 0, 0, 0 }, maxs = { 0, 0, 0 };
	vec3_t v = { 0, 0, 0 };
	int i = 0;
	int ent_count = 0;

	if (radius < 1.0f)
	{
		radius = 1.0f;
	}

	// Build bounding box
	for (i = 0; i < 3; i++)
	{
#else
	//====================================================
	// 0. Safety
	//====================================================
	if (!ent_list)
	{
		return 0;
	}

	if (radius < 1.0f)
	{
		radius = 1.0f;
	}

	//====================================================
	// 1. Use a static entity index buffer (NOT on stack)
	//====================================================
	static int entity_index_buffer[MAX_GENTITIES];

	vec3_t mins = { 0 }, maxs = { 0 }, v = { 0 };
	int ent_count = 0;

	// Build bounding box
	for (int i = 0; i < 3; i++)
	{
#endif
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}

#ifdef SP_GAME
	const int num_listed_entities =
		gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	// Square radius for distance comparison
	radius *= radius;

	for (int e = 0; e < num_listed_entities; e++)
	{
		gentity_t* ent = entity_list[e];

		if (ent == ignore ||
			ent->inuse == qfalse ||
			ent->takedamage != take_damage)
		{
			continue;
		}

		// Distance from bounding box edge
		for (i = 0; i < 3; i++)
		{
#else
	// Query entities
	const int num_listed_entities = trap->EntitiesInBox(mins, maxs,
		entity_index_buffer,
		MAX_GENTITIES);

	//====================================================
	// 2. Filter entities
	//====================================================
	for (int e = 0; e < num_listed_entities; e++)
	{
		const int entNum = entity_index_buffer[e];

		if (entNum < 0 || entNum >= MAX_GENTITIES)
		{
			continue;
		}

		gentity_t* ent = &g_entities[entNum];

		if (!ent->inuse)
		{
			continue;
		}

		if (ent == ignore)
		{
			continue;
		}

		if (ent->takedamage != take_damage)
		{
			continue;
		}

		// Compute distance from bounding box
		for (int i = 0; i < 3; i++)
		{
#endif
			if (origin[i] < ent->SHR_absmin[i])
			{
				v[i] = ent->SHR_absmin[i] - origin[i];
			}
			else if (origin[i] > ent->SHR_absmax[i])
			{
				v[i] = origin[i] - ent->SHR_absmax[i];
			}
			else
			{
				v[i] = 0.0f;
			}
		}

#ifdef SP_GAME
		const float dist = VectorLengthSquared(v);

		if (dist >= radius)
		{
			continue;
		}

		// Within radius — add to output list
		ent_list[ent_count] = ent;
		ent_count++;
	}

	return ent_count;
}

/*
=============
G_PickTarget

Selects a random entity from among the targets
=============
*/
constexpr auto MAXCHOICES = 32;
#else
		const float dist = VectorLength(v);

		if (dist >= radius)
		{
			continue;
		}

		// Add to output list safely
		if (ent_count < MAX_GENTITIES)
		{
			ent_list[ent_count++] = ent;
		}
		else
		{
			break;
		}
	}

	return ent_count;
}

void G_Throw(gentity_t* targ, const vec3_t new_dir, const float push)
{
	if (!targ)
	{
		return;
	}

	//====================================================
	// 1. Massive creatures cannot be thrown
	//====================================================
	if (targ->client &&
		(targ->client->NPC_class == CLASS_ATST ||
			targ->client->NPC_class == CLASS_RANCOR ||
			targ->client->NPC_class == CLASS_SAND_CREATURE))
	{
		return;
	}

	//====================================================
	// 2. Determine mass
	//====================================================
	float mass = 200.0f;

	if (targ->physicsBounce > 0.0f)
	{
		mass = targ->physicsBounce;
	}

	//====================================================
	// 3. Compute knockback velocity
	//====================================================
	vec3_t kvel = { 0 };
	const float scale = g_knockback.value * push / mass;

	if (g_gravity.value > 0.0f)
	{
		VectorScale(new_dir, scale * 0.8f, kvel);
		kvel[2] = new_dir[2] * scale * 1.5f;
	}
	else
	{
		VectorScale(new_dir, scale, kvel);
	}

	//====================================================
	// 4. Apply velocity
	//====================================================
	if (targ->client)
	{
		VectorAdd(targ->client->ps.velocity, kvel, targ->client->ps.velocity);
	}
	else
	{
		// Non-client entities (props, missiles, etc.)
		if (targ->s.pos.trType != TR_STATIONARY &&
			targ->s.pos.trType != TR_LINEAR_STOP &&
			targ->s.pos.trType != TR_NONLINEAR_STOP)
		{
			VectorAdd(targ->s.pos.trDelta, kvel, targ->s.pos.trDelta);
			VectorCopy(targ->r.currentOrigin, targ->s.pos.trBase);
			targ->s.pos.trTime = level.time;
		}
	}

	//====================================================
	// 5. Apply knockback movement lock (pm_time)
	//====================================================
	if (targ->client && targ->client->ps.pm_time == 0)
	{
		int t = (int)(push * 2.0f);

		if (t < 50)
		{
			t = 50;
		}
		else if (t > 200)
		{
			t = 200;
		}

		targ->client->ps.pm_time = t;
		targ->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	}
}

void G_Kick_Throw(gentity_t* targ, const vec3_t new_dir, const float push)
{
	//====================================================
	// 0. Absolute safety: never touch targ before this
	//====================================================
	if (!targ)
	{
		return;
	}

	//====================================================
	// 1. Massive creatures cannot be thrown
	//====================================================
	if (targ->client)
	{
		const int npcClass = targ->client->NPC_class;

		if (npcClass == CLASS_ATST ||
			npcClass == CLASS_RANCOR ||
			npcClass == CLASS_SAND_CREATURE)
		{
			return;
		}
	}

	//====================================================
	// 2. Determine mass
	//====================================================
	float mass = 200.0f;

	if (targ->physicsBounce > 0.0f)
	{
		mass = targ->physicsBounce;
	}

	//====================================================
	// 3. Compute knockback velocity
	//====================================================
	vec3_t kvel = { 0 };
	const float scale = g_knockback.value * push / mass;

	if (g_gravity.value > 0.0f)
	{
		VectorScale(new_dir, scale * 0.8f, kvel);
		kvel[2] = new_dir[2] * scale * 1.5f;
	}
	else
	{
		VectorScale(new_dir, scale, kvel);
	}

	//====================================================
	// 4. Apply velocity
	//====================================================
	if (targ->client)
	{
		VectorAdd(targ->client->ps.velocity, kvel, targ->client->ps.velocity);
	}
	else
	{
		// Non-client entities (props, missiles, etc.)
		const trType_t trType = targ->s.pos.trType;

		if (trType != TR_STATIONARY &&
			trType != TR_LINEAR_STOP &&
			trType != TR_NONLINEAR_STOP)
		{
			VectorAdd(targ->s.pos.trDelta, kvel, targ->s.pos.trDelta);
			VectorCopy(targ->r.currentOrigin, targ->s.pos.trBase);
			targ->s.pos.trTime = level.time;
		}
	}

	//====================================================
	// 5. Apply knockback movement lock (pm_time)
	//====================================================
	if (targ->client && targ->client->ps.pm_time == 0)
	{
		int t = (int)(push * 2.0f);

		if (t < 10)
		{
			t = 10;
		}
		else if (t > 150)
		{
			t = 150;
		}

		targ->client->ps.pm_time = t;
		targ->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	}
}

//methods of creating/freeing "fake" dynamically allocated client entity structures.
//You ABSOLUTELY MUST free this client after creating it before game shutdown. If
//it is left around you will have a memory leak, because true dynamic memory is
//allocated by the exe.
void G_FreeFakeClient(gclient_t** cl)
{
	//or not, the dynamic stuff is busted somehow at the moment. Yet it still works in the test.
	//I think something is messed up in being able to cast the memory to stuff to modify it,
	//while modifying it directly seems to work fine.
	//trap->TrueFree((void **)cl);
}

//allocate a veh object
#define MAX_VEHICLES_AT_A_TIME		512//128
static Vehicle_t g_vehiclePool[MAX_VEHICLES_AT_A_TIME];
static qboolean g_vehiclePoolOccupied[MAX_VEHICLES_AT_A_TIME];
static qboolean g_vehiclePoolInit = qfalse;

void G_AllocateVehicleObject(Vehicle_t** p_veh)
{
	int i = 0;

	if (!g_vehiclePoolInit)
	{
		g_vehiclePoolInit = qtrue;
		memset(g_vehiclePoolOccupied, 0, sizeof g_vehiclePoolOccupied);
	}

	while (i < MAX_VEHICLES_AT_A_TIME)
	{
		//iterate through and try to find a free one
		if (!g_vehiclePoolOccupied[i])
		{
			g_vehiclePoolOccupied[i] = qtrue;
			memset(&g_vehiclePool[i], 0, sizeof(Vehicle_t));
			*p_veh = &g_vehiclePool[i];
			return;
		}
		i++;
	}
	Com_Error(ERR_DROP, "Ran out of vehicle pool slots.");
}

//free the pointer, sort of a lame method
static void G_FreeVehicleObject(const Vehicle_t* p_veh)
{
	int i = 0;
	while (i < MAX_VEHICLES_AT_A_TIME)
	{
		if (g_vehiclePoolOccupied[i] &&
			&g_vehiclePool[i] == p_veh)
		{
			//guess this is it
			g_vehiclePoolOccupied[i] = qfalse;
			break;
		}
		i++;
	}
}

gclient_t* gClPtrs[MAX_GENTITIES];

void G_CreateFakeClient(const int entNum, gclient_t** cl)
{
	//trap->TrueMalloc((void **)cl, sizeof(gclient_t));
	if (!gClPtrs[entNum])
	{
		gClPtrs[entNum] = (gclient_t*)BG_Alloc(sizeof(gclient_t));
	}
	*cl = gClPtrs[entNum];
}

//call this on game shutdown to run through and get rid of all the lingering client pointers.
void G_CleanAllFakeClients(void)
{
	int i = MAX_CLIENTS; //start off here since all ents below have real client structs.

	while (i < MAX_GENTITIES)
	{
		gentity_t* ent = &g_entities[i];

		if (ent->inuse && ent->s.eType == ET_NPC && ent->client)
		{
			G_FreeFakeClient(&ent->client);
		}
		i++;
	}
}

/*
=============
G_SetAnim

Finally reworked PM_SetAnim to allow non-pmove calls, so we take our
local anim index into account and make the call -rww
=============
*/
void BG_SetAnim(playerState_t* ps, const animation_t* animations, int setAnimParts, int anim, int setAnimFlags);

void G_SetAnim(gentity_t* ent, usercmd_t* ucmd, int setAnimParts, int anim, int setAnimFlags, int blendTime)
{
#if 0 //old hackish way
	pmove_t pmv;

	assert(ent && ent->inuse && ent->client);

	memset(&pmv, 0, sizeof(pmv));
	pmv.ps = &ent->client->ps;
	pmv.animations = bgAllAnims[ent->localAnimIndex].anims;
	if (!ucmd)
	{
		pmv.cmd = ent->client->pers.cmd;
	}
	else
	{
		pmv.cmd = *ucmd;
	}
	pmv.trace = trap->Trace;
	pmv.pointcontents = trap->PointContents;
	pmv.gametype = level.gametype;

	//don't need to bother with ghoul2 stuff, it's not even used in PM_SetAnim.
	pm = &pmv;
	PM_SetAnim(setAnimParts, anim, setAnimFlags, blendTime);
#else //new clean and shining way!
	assert(ent->client);
	BG_SetAnim(&ent->client->ps, bgAllAnims[ent->localAnimIndex].anims, setAnimParts, anim, setAnimFlags);
#endif
}

/*
=============
G_PickTarget

Selects a random entity from among the targets
=============
*/
#define MAXCHOICES	32
#endif

gentity_t* G_PickTarget(char* targetname)
{
	gentity_t* ent = NULL;
	int num_choices = 0;
#ifdef SP_GAME
	gentity_t* choice[MAXCHOICES]{};
#else
	gentity_t* choice[MAXCHOICES] = { 0 };
#endif

	if (!targetname)
	{
		SHR_Print("G_PickTarget called with NULL targetname\n");
		return NULL;
	}

#ifdef SP_GAME
	while (true)
	{
#else
	while (1)
	{
#endif
		ent = G_Find(ent, FOFS(targetname), targetname);
		if (!ent)
			break;
		choice[num_choices++] = ent;
		if (num_choices == MAXCHOICES)
			break;
	}

	if (!num_choices)
	{
		SHR_Print("G_PickTarget: target %s not found\n", targetname);
		return NULL;
	}

	return choice[rand() % num_choices];
}

#ifndef SP_GAME
void GlobalUse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (!self || self->flags & FL_INACTIVE)
	{
		return;
	}

	if (!self->use)
	{
		return;
	}
	self->use(self, other, activator);
}
#endif

void G_UseTargets2(gentity_t* ent, gentity_t* activator, const char* string)
{
#ifdef SP_GAME
	if (string)
	{
		gentity_t* t = nullptr;
		if (!Q_stricmp(string, "self"))
		{
			t = ent;
			if (t->e_UseFunc != useF_NULL) // check can be omitted
			{
				GEntity_UseFunc(t, ent, activator);
			}

			if (!ent->inuse)
			{
				gi.Printf("entity was removed while using targets\n");
			}
		}
		else
		{
			t = nullptr;
#else
	if (!ent)
	{
		return;
	}

	if (ent->targetShaderName && ent->targetShaderNewName)
	{
		const float f = level.time * 0.001;
		AddRemap(ent->targetShaderName, ent->targetShaderNewName, f);
		trap->SetConfigstring(CS_SHADERSTATE, BuildShaderStateConfig());
	}

	if (!string || !string[0])
	{
		return;
	}

	gentity_t* t = NULL;
#endif
			while ((t = G_Find(t, FOFS(targetname), string)) != NULL)
			{
				if (t == ent)
				{
#ifdef SP_GAME
					//				gi.Printf ("WARNING: Entity used itself.\n");
				}
				if (t->e_UseFunc != useF_NULL) // check can be omitted
				{
					GEntity_UseFunc(t, ent, activator);
#else
			// SP uses an entity that targets itself too (2026-11-18: kejim_post's intro, a target_speaker whose script
			// uses itself every few seconds, was never heard and printed "Entity used itself"); only a loop is stopped
			static int self_use_depth;

			if (t->use && self_use_depth < 4)
			{
				self_use_depth++;
				GlobalUse(t, ent, activator);
				self_use_depth--;
			}
		}
		else
		{
			if (t->use)
			{
				GlobalUse(t, ent, activator);
			}
#endif
				}

				if (!ent->inuse)
				{
					SHR_Print("entity was removed while using targets\n");
					return;
				}
			}
		}
#ifdef SP_GAME
	}
}
#endif

/*
==============================
G_UseTargets

"activator" should be set to the entity that initiated the firing.

Search for (string)targetname in all entities that
match (string)self.target and call their .use function

==============================
*/
void G_UseTargets(gentity_t* ent, gentity_t* activator)
{
#ifndef SP_GAME
	if (!ent)
	{
		return;
	}
#endif
	//
	// fire targets
	//
	G_UseTargets2(ent, activator, ent->target);
}

#ifndef SP_GAME
/*
=============
TempVector

This is just a convenience function
for making temporary vectors for function calls
=============
*/
float* tv(const float x, const float y, const float z)
{
	static int index;
	static vec3_t vecs[8];

	// use an array so that multiple tempvectors won't collide
	// for a while
	float* v = vecs[index];
	index = index + 1 & 7;

	v[0] = x;
	v[1] = y;
	v[2] = z;

	return v;
}
#endif

/*
=============
VectorToString

This is just a convenience function
for printing vectors
=============
*/
char* vtos(const vec3_t v)
{
	static int index;
	static char str[8][32];

	// use an array so that multiple vtos won't collide
	char* s = str[index];
	index = index + 1 & 7;

#ifdef SP_GAME
	Com_sprintf(s, 32, "(%4.2f %4.2f %4.2f)", v[0], v[1], v[2]);
#else
	Com_sprintf(s, 32, "(%i %i %i)", (int)v[0], (int)v[1], (int)v[2]);
#endif

	return s;
}

/*
===============
G_SetMovedir

The editor only specifies a single value for angles (yaw),
but we have special constants to generate an up or down direction.
Angles will be cleared, because it is being used to represent a direction
instead of an orientation.
===============
*/
void G_SetMovedir(vec3_t angles, vec3_t movedir)
{
	static vec3_t VEC_UP = { 0, -1, 0 };
	static vec3_t MOVEDIR_UP = { 0, 0, 1 };
	static vec3_t VEC_DOWN = { 0, -2, 0 };
	static vec3_t MOVEDIR_DOWN = { 0, 0, -1 };

	if (VectorCompare(angles, VEC_UP))
	{
		VectorCopy(MOVEDIR_UP, movedir);
	}
	else if (VectorCompare(angles, VEC_DOWN))
	{
		VectorCopy(MOVEDIR_DOWN, movedir);
	}
	else
	{
		AngleVectors(angles, movedir, NULL, NULL);
	}
	VectorClear(angles);
}

#ifdef SP_GAME
float vectoyaw(const vec3_t vec)
{
	float yaw = 0.0f;

	if (vec[YAW] == 0 && vec[PITCH] == 0)
	{
		yaw = 0;
	}
	else
	{
		if (vec[PITCH])
		{
			yaw = atan2(vec[YAW], vec[PITCH]) * 180 / M_PI;
		}
		else if (vec[YAW] > 0)
		{
			yaw = 90;
		}
		else
		{
			yaw = 270;
		}
		if (yaw < 0)
		{
			yaw += 360;
		}
	}

	return yaw;
}

void G_InitGentity(gentity_t* e, const qboolean b_free_g2)
{
#else
void G_InitGentity(gentity_t* e)
{
#endif
	if (!e)
	{
		Com_Printf("^1G_InitGentity: ERROR — called with NULL entity pointer\n");
		return;
	}

	e->inuse = qtrue;
#ifdef SP_GAME
	SetInUse(e);
	e->m_iIcarusID = IIcarusInterface::ICARUS_INVALID;
#endif
	e->classname = "noclass";
	e->s.number = e - g_entities;

#ifdef SP_GAME
	G_ForceCrushForget(e->s.number);
	// remove any ghoul2 models here in case we're reusing
	if (b_free_g2 && e->ghoul2.IsValid())
	{
		gi.G2API_CleanGhoul2Models(e->ghoul2);
	}

	// Navigational setups
	e->waypoint = WAYPOINT_NONE;
	e->lastWaypoint = WAYPOINT_NONE;
}

/*
=================
G_Spawn

Either finds a free entity, or allocates a new one.

  The slots from 0 to MAX_CLIENTS-1 are always reserved for clients, and will
never be used by anything else.

Try to avoid reusing an entity that was recently freed, because it
can cause the client to think the entity morphed into something else
instead of being removed and recreated, which can cause interpolated
angles and bad trails.
=================
*/

static gentity_t* find_remove_able_gent(void)
{
	int i = 0;
	gentity_t* e = nullptr;

	// 1. Harmless items first
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < globals.num_entities; i++, e++)
	{
		if (!e->classname)
			continue;

		if (stricmp(e->classname, "item_shield") == 0
			|| stricmp(e->classname, "item_Barrier") == 0
			|| stricmp(e->classname, "item_seeker") == 0
			|| stricmp(e->classname, "misc_model_gun_rack") == 0
			|| stricmp(e->classname, "misc_model_ammo_rack") == 0
			|| stricmp(e->classname, "misc_model_cargo_small") == 0
			|| stricmp(e->classname, "misc_ammo_floor_unit") == 0
			|| stricmp(e->classname, "misc_shield_floor_unit") == 0
			|| stricmp(e->classname, "ammo_blaster") == 0
			|| stricmp(e->classname, "ammo_powercell") == 0
			|| stricmp(e->classname, "item_binoculars") == 0
			|| stricmp(e->classname, "item_shield_lrg_instant") == 0
			|| stricmp(e->classname, "item_medpak_instant") == 0)
		{
			return e;
		}
	}

	// 2. Dead NPCs
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < globals.num_entities; i++, e++)
	{
		if (e->NPC &&
			e->health <= 0 &&
			e->NPC->timeOfDeath + 1000 < level.time)
		{
			return e;
		}
	}

	// 3. Scripted NPCs stuck in death anim
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < globals.num_entities; i++, e++)
	{
		if (e->NPC && e->client && e->health > 0 &&
			BG_InDeathAnim(e->client->ps.legsAnim))
		{
			return e;
		}
	}

	// 4. Light entities
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < globals.num_entities; i++, e++)
	{
		if (e->classname && strcmp(e->classname, "light") == 0)
		{
			return e;
		}
	}

	// 5. Large breakables
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < globals.num_entities; i++, e++)
	{
		if (e->classname && strcmp(e->classname, "misc_model_breakable") == 0)
		{
			return e;
		}
	}

	return NULL;
}
#else
	G_ForceCrushForget(e->s.number);
	e->r.ownerNum = ENTITYNUM_NONE;
	e->s.modelGhoul2 = 0;

	trap->ICARUS_FreeEnt((sharedEntity_t*)e);
}

/*
=================
G_Spawn

Either finds a free entity, or allocates a new one.

  The slots from 0 to MAX_CLIENTS-1 are always reserved for clients, and will
never be used by anything else.

Try to avoid reusing an entity that was recently freed, because it
can cause the client to think the entity morphed into something else
instead of being removed and recreated, which can cause interpolated
angles and bad trails.
=================
*/

static gentity_t* find_remove_able_gent(void)
{
	int i = 0;
	gentity_t* e = &g_entities[MAX_CLIENTS];

	// 1. Remove harmless items first
	for (i = MAX_CLIENTS; i < level.num_entities; i++, e++)
	{
		if (e->classname &&
			(stricmp(e->classname, "item_shield") == 0 ||
				stricmp(e->classname, "item_seeker") == 0 ||
				stricmp(e->classname, "misc_model_gun_rack") == 0 ||
				stricmp(e->classname, "misc_model_ammo_rack") == 0 ||
				stricmp(e->classname, "misc_model_cargo_small") == 0 ||
				stricmp(e->classname, "misc_ammo_floor_unit") == 0 ||
				stricmp(e->classname, "misc_shield_floor_unit") == 0 ||
				stricmp(e->classname, "ammo_blaster") == 0 ||
				stricmp(e->classname, "ammo_powercell") == 0 ||
				stricmp(e->classname, "item_binoculars") == 0 ||
				stricmp(e->classname, "item_shield_lrg_instant") == 0 ||
				stricmp(e->classname, "item_medpak_instant") == 0))
		{
			return e;
		}
	}

	// 2. Player corpses
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < level.num_entities; i++, e++)
	{
		if (e->s.eType == ET_BODY)
			return e;
	}

	// 3. Dead NPCs
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < level.num_entities; i++, e++)
	{
		if (e->s.eType == ET_NPC &&
			e->NPC &&
			e->health <= 0 &&
			e->NPC->timeOfDeath + 1000 < level.time)
		{
			return e;
		}
	}

	// 4. Scripted NPCs stuck in death anim
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < level.num_entities; i++, e++)
	{
		if (e->s.eType == ET_NPC &&
			e->client &&
			e->health > 0 &&
			BG_InDeathAnim(e->client->ps.legsAnim))
		{
			return e;
		}
	}

	// 5. Light entities
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < level.num_entities; i++, e++)
	{
		if (e->classname && strcmp(e->classname, "light") == 0)
			return e;
	}

	// 6. Large breakable models
	e = &g_entities[MAX_CLIENTS];
	for (i = MAX_CLIENTS; i < level.num_entities; i++, e++)
	{
		if (e->classname && strcmp(e->classname, "misc_model_breakable") == 0)
			return e;
	}

	return NULL;
}
#endif

static const char* DecodeEF(int ef)
{
	static char buffer[512];
	buffer[0] = '\0';

#define ADD_FLAG(str) \
    do { \
        if (buffer[0]) \
            Q_strcat(buffer, sizeof(buffer), ", "); \
        Q_strcat(buffer, sizeof(buffer), (str)); \
    } while (0)

#ifdef SP_GAME
	if (ef & EF_HELD_BY_SAND_CREATURE) ADD_FLAG("HELD_BY_SAND_CREATURE");
	if (ef & EF_HELD_BY_RANCOR)        ADD_FLAG("HELD_BY_RANCOR");
#else
	if (ef & EF_G2ANIMATING)       ADD_FLAG("G2ANIMATING");
	if (ef & EF_DEAD)              ADD_FLAG("DEAD");
	if (ef & EF_RADAROBJECT)       ADD_FLAG("RADAROBJECT");
#endif
	if (ef & EF_TELEPORT_BIT)          ADD_FLAG("TELEPORT_BIT");
	if (ef & EF_SHADER_ANIM)           ADD_FLAG("SHADER_ANIM");
#ifdef SP_GAME
	if (ef & EF_BOUNCE)                ADD_FLAG("BOUNCE");
	if (ef & EF_BOUNCE_HALF)           ADD_FLAG("BOUNCE_HALF");
	if (ef & EF_MISSILE_STICK)         ADD_FLAG("MISSILE_STICK");
#else
	if (ef & EF_PLAYER_EVENT)      ADD_FLAG("PLAYER_EVENT");
	if (ef & EF_RAG)               ADD_FLAG("RAG");
	if (ef & EF_PERMANENT)         ADD_FLAG("PERMANENT");
#endif
	if (ef & EF_NODRAW)                ADD_FLAG("NODRAW");
	if (ef & EF_FIRING)                ADD_FLAG("FIRING");
	if (ef & EF_ALT_FIRING)            ADD_FLAG("ALT_FIRING");
#ifdef SP_GAME
	if (ef & EF_VEH_BOARDING)          ADD_FLAG("VEH_BOARDING");
	if (ef & EF_AUTO_SIZE)             ADD_FLAG("AUTO_SIZE");
	if (ef & EF_BOUNCE_SHRAPNEL)       ADD_FLAG("BOUNCE_SHRAPNEL");
	if (ef & EF_USE_ANGLEDELTA)        ADD_FLAG("USE_ANGLEDELTA");
	if (ef & EF_ANIM_ALLFAST)          ADD_FLAG("ANIM_ALLFAST");
	if (ef & EF_ANIM_ONCE)             ADD_FLAG("ANIM_ONCE");
	if (ef & EF_HELD_BY_WAMPA)         ADD_FLAG("HELD_BY_WAMPA");
	if (ef & EF_PROX_TRIP)             ADD_FLAG("PROX_TRIP");
	if (ef & EF_LOCKED_TO_WEAPON)      ADD_FLAG("LOCKED_TO_WEAPON");
	if (ef & EF_PERMANENT)             ADD_FLAG("PERMANENT");
	if (ef & EF_SPOTLIGHT)             ADD_FLAG("SPOTLIGHT");
	if (ef & EF_PLANTED_CHARGE)        ADD_FLAG("PLANTED_CHARGE");
	if (ef & EF_POWERING_ROSH)         ADD_FLAG("POWERING_ROSH");
	if (ef & EF_FORCE_VISIBLE)         ADD_FLAG("FORCE_VISIBLE");
	if (ef & EF_IN_ATST)               ADD_FLAG("IN_ATST");
	if (ef & EF_DISINTEGRATION)        ADD_FLAG("DISINTEGRATION");
	if (ef & EF_LESS_ATTEN)            ADD_FLAG("LESS_ATTEN");
#endif
	if (ef & EF_JETPACK_ACTIVE)        ADD_FLAG("JETPACK_ACTIVE");
	if (ef & EF_DISABLE_SHADER_ANIM)   ADD_FLAG("DISABLE_SHADER_ANIM");
#ifdef SP_GAME
	if (ef & EF_FORCE_GRIPPED)         ADD_FLAG("FORCE_GRIPPED");
	if (ef & EF_FORCE_DRAINED)         ADD_FLAG("FORCE_DRAINED");
	if (ef & EF_BLOCKED_MOVER)         ADD_FLAG("BLOCKED_MOVER");
	if (ef & EF_WALK)                  ADD_FLAG("WALK");
	if (ef & EF_FORCE_GRASPED)         ADD_FLAG("FORCE_GRABBED");
#else
	if (ef & EF_TALK)              ADD_FLAG("TALK");
	if (ef & EF_CONNECTION)        ADD_FLAG("CONNECTION");
	if (ef & EF_WALK)              ADD_FLAG("WALK");
	if (ef & EF_ANIM_ONCE)         ADD_FLAG("ANIM_ONCE");
	if (ef & EF_ANIM_ALLFAST)      ADD_FLAG("ANIM_ALLFAST");
	if (ef & EF_SPOTLIGHT)         ADD_FLAG("SPOTLIGHT");
	if (ef & EF_BODYPUSH)          ADD_FLAG("BODYPUSH");
	if (ef & EF_DOUBLE_AMMO)       ADD_FLAG("DOUBLE_AMMO");
	if (ef & EF_SEEKERDRONE)       ADD_FLAG("SEEKERDRONE");
	if (ef & EF_MISSILE_STICK)     ADD_FLAG("MISSILE_STICK");
	if (ef & EF_ITEMPLACEHOLDER)   ADD_FLAG("ITEMPLACEHOLDER");
	if (ef & EF_SOUNDTRACKER)      ADD_FLAG("SOUNDTRACKER");
	if (ef & EF_DROPPEDWEAPON)     ADD_FLAG("DROPPEDWEAPON");
	if (ef & EF_DISINTEGRATION)    ADD_FLAG("DISINTEGRATION");
	if (ef & EF_INVULNERABLE)      ADD_FLAG("INVULNERABLE");
	if (ef & EF_CLIENTSMOOTH)      ADD_FLAG("CLIENTSMOOTH");
	if (ef & EF_JETPACK)           ADD_FLAG("JETPACK");
	if (ef & EF_JETPACK_FLAMING)   ADD_FLAG("JETPACK_FLAMING");
	if (ef & EF_FORCE_VISIBLE)     ADD_FLAG("FORCE_VISIBLE");
#endif

#undef ADD_FLAG

	if (!buffer[0])
		return "None";

	return buffer;
}

static const char* DecodeEF2(int ef2)
{
#ifdef SP_GAME
	static char buffer[512];
#else
	static char buffer[1024];
#endif
	buffer[0] = '\0';

#define ADD_FLAG(str) \
    do { \
        if (buffer[0]) \
            Q_strcat(buffer, sizeof(buffer), ", "); \
        Q_strcat(buffer, sizeof(buffer), (str)); \
    } while (0)

#ifdef SP_GAME
	if (ef2 & EF2_RADAROBJECT)     ADD_FLAG("RADAROBJECT");
#else
	if (ef2 & EF2_HELD_BY_MONSTER)  ADD_FLAG("HELD_BY_MONSTER");
#endif
	if (ef2 & EF2_USE_ALT_ANIM)    ADD_FLAG("USE_ALT_ANIM");
	if (ef2 & EF2_ALERTED)         ADD_FLAG("ALERTED");
	if (ef2 & EF2_GENERIC_NPC_FLAG)ADD_FLAG("GENERIC_NPC_FLAG");
	if (ef2 & EF2_FLYING)          ADD_FLAG("FLYING");
	if (ef2 & EF2_HYPERSPACE)      ADD_FLAG("HYPERSPACE");
	if (ef2 & EF2_BRACKET_ENTITY)  ADD_FLAG("BRACKET_ENTITY");
	if (ef2 & EF2_SHIP_DEATH)      ADD_FLAG("SHIP_DEATH");
#ifndef SP_GAME
	if (ef2 & EF2_SCEPTER)          ADD_FLAG("SCEPTER");
#endif
	if (ef2 & EF2_BOWCASTERSCOPE)  ADD_FLAG("BOWCASTERSCOPE");
	if (ef2 & EF2_PLAYERHIT)       ADD_FLAG("PLAYERHIT");
#ifdef SP_GAME
	if (ef2 & EF2_DUAL_WEAPONS)    ADD_FLAG("DUAL_WEAPONS");
#else
	if (ef2 & EF3_JETPACK_HOVER)    ADD_FLAG("JETPACK_HOVER");
	if (ef2 & EF3_DUAL_WEAPONS)     ADD_FLAG("DUAL_WEAPONS");
	if (ef2 & EF3_JETPACK_NO_MODEL) ADD_FLAG("JETPACK_NO_MODEL");
#endif

#undef ADD_FLAG

	if (!buffer[0])
		return "None";

	return buffer;
}

#ifdef SP_GAME
static void G_SpewEntList_SP(void)
{
#else
static void G_SpewEntList(void)
{
#endif
	int numNPC = 0;
	int numProjectile = 0;
	int numTempEnt = 0;
	int numTempEntST = 0;

#ifdef SP_GAME
#ifdef _DEBUG
	fileHandle_t fh;
	gi.FS_FOpenFile("entspew_sp.txt", &fh, FS_WRITE);
#endif

	Com_Printf("\n^3================ SP ENTITY SPEW ================\n");

	for (int i = MAX_CLIENTS; i < globals.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (!PInUse(i))
			continue;
#else
#ifdef _DEBUG
	fileHandle_t fh;
	trap->FS_Open("entspew.txt", &fh, FS_WRITE);
#endif

	Com_Printf("\n^3================ MP ENTITY SPEW ================\n");

	for (int i = 0; i < ENTITYNUM_MAX_NORMAL; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (!ent->inuse)
			continue;
#endif

		const char* className =
			(ent->classname && ent->classname[0]) ? ent->classname : "Unknown";

#ifdef SP_GAME
		// SP NPC detection
		if (ent->NPC)
			numNPC++;
#else
		// NPC detection (MP uses ET_NPC)
		if (ent->s.eType == ET_NPC)
			numNPC++;
#endif

		// Projectiles
		if (ent->s.eType == ET_MISSILE)
			numProjectile++;

		// Temp ents
		if (ent->freeAfterEvent)
		{
			numTempEnt++;
#ifndef SP_GAME
			if (ent->s.eFlags & EF_SOUNDTRACKER)
				numTempEntST++;
#endif
		}

		const char* efDecoded = DecodeEF(ent->s.eFlags);
		const char* ef2Decoded = DecodeEF2(ent->s.eFlags2);

#ifdef SP_GAME
		char* line = va(
			"ENT %4i: Class %-24s  eType %-3d  Health %-4d  EF [%s]  EF2 [%s]\n",
			i, className, ent->s.eType, ent->health, efDecoded, ef2Decoded
		);
#else
		char* line = va(
			"ENT %4i: Class %-24s  eType %-3d  Health %-4d\n"
			"          EF  [%s]\n"
			"          EF2 [%s]\n",
			i, className, ent->s.eType, ent->health,
			efDecoded, ef2Decoded
		);
#endif

		Com_Printf("%s", line);

#ifdef _DEBUG
		if (fh)
			SHR_FS_Write(line, strlen(line), fh);
#endif
	}

#ifdef SP_GAME
	char* totals = va(
		"\nTotals:\n"
		"  NPCs:          %d\n"
		"  Projectiles:   %d\n"
		"  TempEnts:      %d\n"
		"  TempEnt ST:    %d\n"
		"  Num Entities:  %d / %d\n",
		numNPC, numProjectile, numTempEnt, numTempEntST,
		globals.num_entities, ENTITYNUM_MAX_NORMAL
	);
#else
	char* totals = va(
		"\nTotals:\n"
		"  NPCs:          %d\n"
		"  Projectiles:   %d\n"
		"  TempEnts:      %d\n"
		"  TempEnt ST:    %d\n",
		numNPC, numProjectile, numTempEnt, numTempEntST
	);
#endif

	Com_Printf("%s", totals);

#ifdef _DEBUG
	if (fh)
	{
		SHR_FS_Write(totals, strlen(totals), fh);
		SHR_FS_Close(fh);
	}
#endif

	Com_Printf("^3=================================================\n\n");
}
#ifndef SP_GAME
void G_FreeEntity(gentity_t* ed);
#endif

gentity_t* G_Spawn(void)
{
	gentity_t* e = NULL;
	int i = 0;

	// Pass 1 and 2: try to reuse an existing free entity
	for (int force = 0; force < 2; force++)
	{
		e = &g_entities[MAX_CLIENTS];

#ifdef SP_GAME
		for (i = MAX_CLIENTS; i < globals.num_entities; i++, e++)
		{
			if (PInUse(i))
				continue;

			// Avoid reusing entities freed too recently
			if (!force &&
				e->freetime > 2000 &&
				level.time - e->freetime < 1000)
			{
				continue;
			}

			// Reuse this slot
			G_InitGentity(e, qtrue);
			return e;
		}

		// IMPORTANT FIX (same as MP):
		if (i != globals.num_entities)
			break;
#else
		for (i = MAX_CLIENTS; i < level.num_entities; i++, e++)
		{
			if (e->inuse)
				continue;

			// Avoid reusing entities freed too recently
			if (!force &&
				e->freetime > level.startTime + 2000 &&
				level.time - e->freetime < 1000)
			{
				continue;
			}

			// Found a free slot
			G_InitGentity(e);
			return e;
		}

		// IMPORTANT FIX:
		// If we did NOT reach the end of the active entity list,
		// break out and do NOT force reuse yet.
		if (i != level.num_entities)
			break;
#endif
	}

	// No free slot in normal range — try to remove something safely
	if (i == ENTITYNUM_MAX_NORMAL)
	{
		e = find_remove_able_gent();
		if (e)
		{
			G_FreeEntity(e);
#ifdef SP_GAME
			G_InitGentity(e, qtrue);
			return e;
		}

		G_SpewEntList_SP();
		G_Error("^1G_Spawn: HARD LIMIT REACHED — no free entities\n");
		return NULL;
	}

	// HARD LIMIT CHECK
	if (globals.num_entities >= ENTITYNUM_MAX_NORMAL)
	{
		Com_Printf("^1G_Spawn: HARD LIMIT REACHED (%d). Cannot spawn more entities.\n",
			ENTITYNUM_MAX_NORMAL);
		return NULL;
	}

	// Allocate a new entity slot
	globals.num_entities++;

	e = &g_entities[globals.num_entities - 1];
#else
			G_InitGentity(e);
			return e;
		}

		G_SpewEntList();
		Com_Printf("^1G_Spawn: no free entities — attempting to recover\n");
	}

	// HARD LIMIT CHECK — this is the critical fix
	if (level.num_entities >= MAX_GENTITIES)
	{
		G_SpewEntList();
		Com_Printf("^1G_Spawn: HARD LIMIT REACHED (%d). Cannot spawn more entities.\n",
			MAX_GENTITIES);
		return NULL;
	}

	// Allocate a new entity slot
	level.num_entities++;

	trap->LocateGameData(
		(sharedEntity_t*)level.gentities,
		level.num_entities,
		sizeof(gentity_t),
		&level.clients[0].ps,
		sizeof(level.clients[0])
	);

	e = &g_entities[level.num_entities - 1];
#endif

	if (!e)
	{
		Com_Printf("^1G_Spawn: ERROR — new entity slot is NULL\n");
		return NULL;
	}

#ifdef SP_GAME
	G_InitGentity(e, qtrue);
	return e;
}

extern void Vehicle_Remove(gentity_t* ent);
#else
	G_InitGentity(e);
	return e;
}

/*
=================
G_EntitiesFree
=================
*/
qboolean G_EntitiesFree(void)
{
	gentity_t* e = &g_entities[MAX_CLIENTS];
	for (int i = MAX_CLIENTS; i < level.num_entities; i++, e++)
	{
		if (e->inuse)
		{
			continue;
		}
		// slot available
		return qtrue;
	}
	return qfalse;
}

#define MAX_G2_KILL_QUEUE 256

int gG2KillIndex[MAX_G2_KILL_QUEUE];
int gG2KillNum = 0;

void G_SendG2KillQueue(void)
{
	char g2KillString[1024] = { 0 };
	int i = 0;

	if (!gG2KillNum)
	{
		return;
	}

	Com_sprintf(g2KillString, 1024, "kg2");

	while (i < gG2KillNum && i < 64)
	{
		//send 64 at once, max...
		Q_strcat(g2KillString, 1024, va(" %i", gG2KillIndex[i]));
		i++;
	}

	trap->SendServerCommand(-1, g2KillString);

	//Clear the count because we just sent off the whole queue
	gG2KillNum -= i;
	if (gG2KillNum < 0)
	{
		//hmm, should be impossible, but I'm paranoid as we're far past beta.
		assert(0);
		gG2KillNum = 0;
	}
}

void G_KillG2Queue(const int entNum)
{
	if (gG2KillNum >= MAX_G2_KILL_QUEUE)
	{
		//This would be considered a Bad Thing.
#ifdef _DEBUG
		Com_Printf("WARNING: Exceeded the MAX_G2_KILL_QUEUE count for this frame!\n");
#endif
		//Since we're out of queue slots, just send it now as a seperate command (eats more bandwidth, but we have no choice)
		trap->SendServerCommand(-1, va("kg2 %i", entNum));
		return;
	}

	gG2KillIndex[gG2KillNum] = entNum;
	gG2KillNum++;
}

/*
=================
G_FreeEntity

Marks the entity as free
=================
*/
extern qboolean EjectAll(Vehicle_t* p_veh);
#endif

/*
=================
G_FreeEntity

Marks the entity as free
=================
*/
extern void G_ForgetAlertOwner(const gentity_t* owner);

#ifdef SP_GAME
extern void G_NPCForgetDown(int entNum); // g_combat.cpp (2026-12-17)
extern void NPC_LeaveTroop(const gentity_t* actor); // AI_HazardTrooper.c

void G_FreeEntity(gentity_t* ed)
{
	gi.unlinkentity(ed); // unlink from world

	// Free the Game Element (the entity) and delete the Icarus ID.
	Quake3Game()->FreeEntity(ed);

	G_ForgetAlertOwner(ed); // JA:R fix: no NPC reacts to a stale alert from this slot's next owner
	G_NPCForgetDown(ed->s.number); // (2026-12-17: a downed mission NPC that goes, g_combat.cpp)

	if (ed->wayedge != 0)
	{
		NAV::WayEdgesNowClear(ed);
	}

	// remove any ghoul2 models here
	gi.G2API_CleanGhoul2Models(ed->ghoul2);

	// (2026-12-20) a body goes: its limbs and cut pieces that still wait for their first CG_Limb (one out of sight) must not
	// work on whatever takes this slot next - a new NPC would lose that arm, a piece without a client crashed the cgame
	if (ed->client)
	{
		for (int i = 0; i < globals.num_entities; i++)
		{
			gentity_t* limb = &g_entities[i];
			if (limb->inuse && limb->owner == ed && limb->e_clThinkFunc == clThinkF_CG_Limb)
			{
				limb->e_clThinkFunc = clThinkF_NULL;
			}
		}
	}

	if (ed->client && ed->client->NPC_class == CLASS_VEHICLE)
	{
		Vehicle_Remove(ed);

		if (ed->m_pVehicle)
		{
			gi.Free(ed->m_pVehicle);
		}
	}

	//free this stuff now, rather than waiting until the level ends.
	if (ed->NPC)
	{
		// (2026-12-23) a living squad trooper who is taken away (a script's remove) leaves his squad first, as one who
		// dies does (player_die): the squad's next order went to the freed NPC and crashed the game
		if (ed->NPC->troop && ed->client)
		{
			NPC_LeaveTroop(ed);
		}
		gi.Free(ed->NPC);

		if (ed->client->clientInfo.customBasicSoundDir && gi.bIsFromZone(
			ed->client->clientInfo.customBasicSoundDir, TAG_G_ALLOC))
		{
			gi.Free(ed->client->clientInfo.customBasicSoundDir);
		}
		if (ed->client->clientInfo.customCombatSoundDir)
		{
			gi.Free(ed->client->clientInfo.customCombatSoundDir);
		}
		if (ed->client->clientInfo.customExtraSoundDir)
		{
			gi.Free(ed->client->clientInfo.customExtraSoundDir);
		}
		if (ed->client->clientInfo.customJediSoundDir)
		{
			gi.Free(ed->client->clientInfo.customJediSoundDir);
		}
		if (ed->client->clientInfo.customCalloutSoundDir)
		{
			gi.Free(ed->client->clientInfo.customCalloutSoundDir);
		}
		if (ed->client->ps.saber[0].name && gi.bIsFromZone(ed->client->ps.saber[0].name, TAG_G_ALLOC))
		{
			gi.Free(ed->client->ps.saber[0].name);
		}
		if (ed->client->ps.saber[0].model && gi.bIsFromZone(ed->client->ps.saber[0].model, TAG_G_ALLOC))
		{
			gi.Free(ed->client->ps.saber[0].model);
		}
		if (ed->client->ps.saber[1].name && gi.bIsFromZone(ed->client->ps.saber[1].name, TAG_G_ALLOC))
		{
			gi.Free(ed->client->ps.saber[1].name);
		}
		if (ed->client->ps.saber[1].model && gi.bIsFromZone(ed->client->ps.saber[1].model, TAG_G_ALLOC))
		{
			gi.Free(ed->client->ps.saber[1].model);
		}

		gi.Free(ed->client);
	}

	if (ed->soundSet && gi.bIsFromZone(ed->soundSet, TAG_G_ALLOC))
	{
		gi.Free(ed->soundSet);
	}
	if (ed->targetname && gi.bIsFromZone(ed->targetname, TAG_G_ALLOC))
	{
		gi.Free(ed->targetname);
	}
	if (ed->NPC_targetname && gi.bIsFromZone(ed->NPC_targetname, TAG_G_ALLOC))
	{
		gi.Free(ed->NPC_targetname);
	}
	if (ed->NPC_type && gi.bIsFromZone(ed->NPC_type, TAG_G_ALLOC))
	{
		gi.Free(ed->NPC_type);
	}
	if (ed->classname && gi.bIsFromZone(ed->classname, TAG_G_ALLOC))
	{
		gi.Free(ed->classname);
	}
	if (ed->message && gi.bIsFromZone(ed->message, TAG_G_ALLOC))
	{
		gi.Free(ed->message);
	}
	if (ed->model && gi.bIsFromZone(ed->model, TAG_G_ALLOC))
	{
		gi.Free(ed->model);
	}

	//scripting
	if (ed->script_targetname && gi.bIsFromZone(ed->script_targetname, TAG_G_ALLOC))
	{
		gi.Free(ed->script_targetname);
	}
	if (ed->cameraGroup && gi.bIsFromZone(ed->cameraGroup, TAG_G_ALLOC))
	{
		gi.Free(ed->cameraGroup);
	}
	if (ed->paintarget && gi.bIsFromZone(ed->paintarget, TAG_G_ALLOC))
	{
		gi.Free(ed->paintarget);
	}
	if (ed->parms)
	{
		gi.Free(ed->parms);
	}

	//Limbs
	if (ed->target && gi.bIsFromZone(ed->target, TAG_G_ALLOC))
	{
		gi.Free(ed->target);
	}
	if (ed->target2 && gi.bIsFromZone(ed->target2, TAG_G_ALLOC))
	{
		gi.Free(ed->target2);
	}
	if (ed->target3 && gi.bIsFromZone(ed->target3, TAG_G_ALLOC))
	{
		gi.Free(ed->target3);
	}
	if (ed->target4 && gi.bIsFromZone(ed->target4, TAG_G_ALLOC))
	{
		gi.Free(ed->target4);
	}
	if (ed->opentarget)
	{
		gi.Free(ed->opentarget);
	}
	if (ed->closetarget)
	{
		gi.Free(ed->closetarget);
	}
	// Free any associated timers
	TIMER_Clear(ed->s.number);

	memset(ed, 0, sizeof * ed);
	ed->s.number = ENTITYNUM_NONE;
	ed->classname = "freed";
	ed->freetime = level.time;
	ed->inuse = qfalse;
	ClearInUse(ed);
}

/*
=================
G_TempEntity

Spawns an event entity that will be auto-removed
The origin will be snapped to save net bandwidth, so care
must be taken if the origin is right on a surface (snap towards start vector first)
=================
*/
gentity_t* G_TempEntity(const vec3_t origin, const int event)
{
#else
extern void G_DropKey(gentity_t* self);

void G_FreeEntity(gentity_t* ed)
{
	if (ed->isSaberEntity)
	{
#ifdef _DEBUG
		Com_Printf("Tried to remove JM saber!\n");
#endif
		return;
	}

	// if entity is a vehicle with a player inside, make player get out of vehicle first
	if (ed->client && ed->NPC && ed->client->NPC_class == CLASS_VEHICLE && ed->m_pVehicle && ed->m_pVehicle->m_pPilot)
	{
		EjectAll(ed->m_pVehicle);
	}

	if (ed->s.number >= MAX_CLIENTS && ed->s.number < MAX_GENTITIES)
	{
		G_MissionForgetDown(ed->s.number); // (a downed mission NPC that goes: its slot's next one is not down, g_target.c)
	}

	// Missions: a dead key carrier whose body goes before a player took the key from it (disintegrated, cleared away)
	// leaves the key where he was - without it the Mission could not go on.
	if (ed->message && ed->client && ed->s.eType == ET_NPC && ed->health <= 0 && level.gametype == GT_SINGLE_PLAYER)
	{
		G_DropKey(ed);
	}

	trap->UnlinkEntity((sharedEntity_t*)ed); // unlink from world

	trap->ICARUS_FreeEnt((sharedEntity_t*)ed); //ICARUS information must be added after this point

	G_ForgetAlertOwner(ed); // JA:R fix: no NPC reacts to a stale alert from this slot's next owner

	if (ed->neverFree)
	{
		return;
	}

	// (2026-12-20) A player keeps the NPC he fights as his enemy (G_Damage, as SP), and nothing took that back when
	// the NPC's slot was freed: the pointer then named whatever got the slot next. NPCs read it (enemy->enemy). With
	// a dropped saber in the slot the server crashed in NPC_BSEmplaced (crash log of 2026-12-20).
	for (int i = 0; i < level.maxclients; i++)
	{
		if (g_entities[i].enemy == ed)
		{
			g_entities[i].enemy = NULL;
		}
	}

	//rww - this may seem a bit hackish, but unfortunately we have no access
	//to anything ghoul2-related on the server and thus must send a message
	//to let the client know he needs to clean up all the g2 stuff for this
	//now-removed entity
	if (ed->s.modelGhoul2)
	{
		//force all clients to accept an event to destroy this instance, right now
		/*
		te = G_TempEntity( vec3_origin, EV_DESTROY_GHOUL2_INSTANCE );
		te->r.svFlags |= SVF_BROADCAST;
		te->s.eventParm = ed->s.number;
		*/
		//Or not. Events can be dropped, so that would be a bad thing.
		G_KillG2Queue(ed->s.number);
	}

	//And, free the server instance too, if there is one.
	if (ed->ghoul2)
	{
		trap->G2API_CleanGhoul2Models(&ed->ghoul2);
	}

	if (ed->s.eType == ET_NPC && ed->m_pVehicle)
	{
		//tell the "vehicle pool" that this one is now free
		G_FreeVehicleObject(ed->m_pVehicle);
	}

	if (ed->s.eType == ET_NPC && ed->client)
	{
		//this "client" structure is one of our dynamically allocated ones, so free the memory
		int saberEntNum = -1;
		int i = 0;
		if (ed->client->ps.saberEntityNum)
		{
			saberEntNum = ed->client->ps.saberEntityNum;
		}
		else if (ed->client->saberStoredIndex)
		{
			saberEntNum = ed->client->saberStoredIndex;
		}

		if (saberEntNum > 0 && g_entities[saberEntNum].inuse)
		{
			g_entities[saberEntNum].neverFree = qfalse;
			G_FreeEntity(&g_entities[saberEntNum]);
		}

		while (i < MAX_SABERS)
		{
			if (ed->client->weaponGhoul2[i] && trap->G2API_HaveWeGhoul2Models(ed->client->weaponGhoul2[i]))
			{
				trap->G2API_CleanGhoul2Models(&ed->client->weaponGhoul2[i]);
			}
			i++;
		}

		G_FreeFakeClient(&ed->client);
	}

	if (ed->s.eFlags & EF_SOUNDTRACKER)
	{
		int i = 0;

		// (2026-12-23) its owner as well: he can be an NPC, that is no player slot. He kept the number of a sound long gone,
		// and his next sound on that channel freed whatever had taken the slot since - another NPC, a saber, an item
		while (i <= MAX_CLIENTS)
		{
			const gentity_t* ent = &g_entities[i < MAX_CLIENTS ? i : ed->s.trickedentindex];

			if (ent && ent->inuse && ent->client)
			{
				int ch = TRACK_CHANNEL_NONE - 50;

				while (ch < NUM_TRACK_CHANNELS - 50)
				{
					if (ent->client->ps.fd.killSoundEntIndex[ch] == ed->s.number)
					{
						ent->client->ps.fd.killSoundEntIndex[ch] = 0;
					}

					ch++;
				}
			}

			i++;
		}

		//make sure clientside loop sounds are killed on the tracker and client
		trap->SendServerCommand(-1, va("kls %i %i", ed->s.trickedentindex, ed->s.number));
	}

	memset(ed, 0, sizeof * ed);
	ed->classname = "freed";
	ed->freetime = level.time;
	ed->inuse = qfalse;
}
void G_SetOrigin(gentity_t* ent, vec3_t origin);

/*
=================
G_TempEntity

Spawns an event entity that will be auto-removed
The origin will be snapped to save net bandwidth, so care
must be taken if the origin is right on a surface (snap towards start vector first)
=================
*/
gentity_t* G_TempEntity(vec3_t origin, const int event)
{
#endif
	vec3_t snapped = { 0 };

	gentity_t* e = G_Spawn();
#ifndef SP_GAME
	if (!e)
	{
		// Handle error: log, return, or take other action
		return NULL;
	}
#endif
	e->s.eType = ET_EVENTS + event;

	e->classname = "tempEntity";
	e->eventTime = level.time;
	e->freeAfterEvent = qtrue;

	VectorCopy(origin, snapped);
	SnapVector(snapped); // save network bandwidth
	G_SetOrigin(e, snapped);

	// find cluster for PVS
	SHR_LinkEntity(e);

	return e;
}

#ifdef SP_GAME
/*
==============================================================================

Kill box

==============================================================================
*/

/*
=================
G_KillBox

Kills all entities that would touch the proposed new positioning
of ent.  Ent should be unlinked before calling this!
=================
*/
void g_kill_box(gentity_t* ent)
{
	// FIX: move large array off stack → static buffer
	static gentity_t* touch[MAX_GENTITIES];

	vec3_t mins = { 0, 0, 0 };
	vec3_t maxs = { 0, 0, 0 };

	VectorAdd(ent->client->ps.origin, ent->mins, mins);
	VectorAdd(ent->client->ps.origin, ent->maxs, maxs);

	const int num = gi.EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	for (int i = 0; i < num; i++)
	{
		gentity_t* hit = touch[i];

		if (!hit->client)
		{
			continue;
		}
		if (hit == ent)
		{
			continue;
		}

		// NPC case: don't kill dead NPCs
		if (ent->s.number && hit->client->ps.stats[STAT_HEALTH] <= 0)
		{
			continue;
		}

		if (ent->s.number)
		{
			// NPC
			if (!(hit->contents & CONTENTS_BODY))
			{
				continue;
			}
		}
		else
		{
			// Player
			if (!(hit->contents & ent->contents))
			{
				continue;
			}
		}

		// Nail it
		G_Damage(hit, ent, ent, NULL, NULL,
			100000, DAMAGE_NO_PROTECTION, MOD_UNKNOWN);
	}
}

//==============================================================================

/*
===============
G_AddEvent

Adds an event+parm and twiddles the event counter
===============
*/
void G_AddEvent(gentity_t* ent, int event, int event_parm)
{
#else
/*
=================
G_SoundTempEntity

Special event entity that keeps sound trackers in mind
=================
*/
static gentity_t* G_SoundTempEntity(vec3_t origin, const int event, int channel)
{
	vec3_t snapped = { 0 };

	gentity_t* e = G_Spawn();

	e->s.eType = ET_EVENTS + event;
	e->inuse = qtrue;

	e->classname = "tempEntity";
	e->eventTime = level.time;
	e->freeAfterEvent = qtrue;

	VectorCopy(origin, snapped);
	SnapVector(snapped); // save network bandwidth
	G_SetOrigin(e, snapped);

	// find cluster for PVS
	trap->LinkEntity((sharedEntity_t*)e);

	return e;
}

//scale health down below 1024 to fit in health bits
void G_ScaleNetHealth(gentity_t* self)
{
	const int maxHealth = self->maxHealth;

	if (maxHealth < 1000)
	{
		//it's good then
		self->s.maxhealth = maxHealth;
		self->s.health = self->health;

		if (self->s.health < 0)
		{
			//don't let it wrap around
			self->s.health = 0;
		}
		return;
	}

	//otherwise, scale it down
	self->s.maxhealth = maxHealth / 100;
	self->s.health = self->health / 100;

	if (self->s.health < 0)
	{
		//don't let it wrap around
		self->s.health = 0;
	}

	if (self->health > 0 &&
		self->s.health <= 0)
	{
		//don't let it scale to 0 if the thing is still not "dead"
		self->s.health = 1;
	}
}

/*
==============================================================================

Kill box

==============================================================================
*/

/*
=================
G_KillBox

Kills all entities that would touch the proposed new positioning
of ent.  Ent should be unlinked before calling this!
=================
*/
void g_kill_box(gentity_t* ent)
{
	static int touch[MAX_GENTITIES];  // safe and recommended
	vec3_t mins = { 0 }, maxs = { 0 };

	VectorAdd(ent->client->ps.origin, ent->r.mins, mins);
	VectorAdd(ent->client->ps.origin, ent->r.maxs, maxs);

	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	for (int i = 0; i < num; i++)
	{
		gentity_t* hit = &g_entities[touch[i]];

		if (!hit->client)
			continue;

		if (hit->s.number == ent->s.number)
			continue;

		if (ent->r.ownerNum == hit->s.number)
			continue;

		// As SP: an NPC that spawns or is moved kills nothing that is dead already and nothing that is not
		// solid, and a player does not kill an NPC a script has hidden. Without this a spawning NPC killed
		// the stand-in a cutscene script had just removed (ns_streets, cinematic 16).
		if (ent->s.eType == ET_NPC)
		{
			if (hit->health <= 0 || !(hit->r.contents & CONTENTS_BODY))
				continue;
		}
		else if (hit->s.number >= MAX_CLIENTS && !(hit->r.contents & ent->r.contents))
		{
			continue;
		}

		G_Damage(hit, ent, ent, NULL, NULL,
			100000, DAMAGE_NO_PROTECTION, MOD_TELEFRAG);
	}
}

//==============================================================================

/*
===============
G_AddPredictableEvent

Use for non-pmove events that would also be predicted on the
client side: jumppads and item pickups
Adds an event+parm and twiddles the event counter
===============
*/
void G_AddPredictableEvent(const gentity_t* ent, const int event, const int eventParm)
{
	if (!ent->client)
	{
		return;
	}
	BG_AddPredictableEventToPlayerstate(event, eventParm, &ent->client->ps);
}

/*
===============
G_AddEvent

Adds an event+parm and twiddles the event counter
===============
*/

void G_AddEvent(gentity_t* ent, const int event, const int event_parm)
{
	int bits = 0;
#endif
	if (!event)
	{
		SHR_Print("G_AddEvent: zero event added for entity %i\n", ent->s.number);
		return;
	}

#ifdef SP_GAME
#if 0 // FIXME: allow multiple events on an entity
	// if the entity has an event that hasn't expired yet, don't overwrite
	// it unless it is identical (repeated footsteps / muzzleflashes / etc )
	if (ent->s.event && ent->s.event != event)
	{
		gentity_t* temp;

		// generate a temp entity that references the original entity
		gi.Printf("eventPush\n");

		temp = G_Spawn();
		temp->s.eType = ET_EVENT_ONLY;
		temp->s.otherEntityNum = ent->s.number;
		G_SetOrigin(temp, ent->s.origin);
		G_AddEvent(temp, event, eventParm);
		temp->freeAfterEvent = qtrue;
		gi.linkentity(temp);
		return;
	}
#endif

	// clients need to add the event in playerState_t instead of entityState_t
	if (!ent->s.number) //only one client
	{
#if 0
		bits = ent->client->ps.externalEvent & EV_EVENT_BITS;
		bits = (bits + EV_EVENT_BIT1) & EV_EVENT_BITS;
		ent->client->ps.externalEvent = event | bits;
		ent->client->ps.externalEventParm = eventParm;
		ent->client->ps.externalEventTime = level.time;
#endif
		if (event_parm > 255)
		{
			if (event == EV_PAIN)
			{
				//must have cheated, in undying?
				event_parm = 255;
			}
			else
			{
				//assert( eventParm < 256 );
			}
		}
		AddEventToPlayerstate(event, event_parm, &ent->client->ps);
	}
	else
	{
		int bits = ent->s.event & EV_EVENT_BITS;
#else
	// clients need to add the event in playerState_t instead of entityState_t
	if (ent->client)
	{
		bits = ent->client->ps.externalEvent & EV_EVENT_BITS;
		bits = bits + EV_EVENT_BIT1 & EV_EVENT_BITS;
		ent->client->ps.externalEvent = event | bits;
		ent->client->ps.externalEventParm = event_parm;
		ent->client->ps.externalEventTime = level.time;
	}
	else
	{
		bits = ent->s.event & EV_EVENT_BITS;
#endif
		bits = bits + EV_EVENT_BIT1 & EV_EVENT_BITS;
		ent->s.event = event | bits;
		ent->s.eventParm = event_parm;
	}
	ent->eventTime = level.time;
}

#ifdef SP_GAME
/*
=============
G_Sound
=============
*/
// Sound index 0 is "no sound" (a sound field left empty): it reached the cgame as an empty sound name ("s_find_name:
// empty name!"). It is not sent; with developer 1 it says who asked for it, so the empty field can be found.
static qboolean G_NoSound(const gentity_t* ent, const int sound_index)
{
	if (sound_index)
	{
		return qfalse;
	}
	if (g_developer && g_developer->integer)
	{
		gi.Printf("G_Sound: no sound (index 0) for %s %d\n", ent && ent->classname ? ent->classname : "?",
			ent ? ent->s.number : -1);
	}
	return qtrue;
}

void G_Sound(const gentity_t* ent, const int sound_index)
{
	if (G_NoSound(ent, sound_index))
	{
		return;
	}
	gentity_t* te = G_TempEntity(ent->currentOrigin, EV_GENERAL_SOUND);
	te->s.eventParm = sound_index;
}

/*
=============
G_Sound
=============
*/
void G_SoundAtSpot(vec3_t org, const int sound_index, const qboolean broadcast)
{
	if (G_NoSound(nullptr, sound_index))
	{
		return;
	}
	gentity_t* te = G_TempEntity(org, EV_GENERAL_SOUND);
	te->s.eventParm = sound_index;
	if (broadcast)
	{
		te->svFlags |= SVF_BROADCAST;
	}
}

/*
=============
G_SoundBroadcast

  Plays sound that can permeate PVS blockage
=============
*/
void G_SoundBroadcast(const gentity_t* ent, const int sound_index)
{
	if (G_NoSound(ent, sound_index))
	{
		return;
	}
	gentity_t* te = G_TempEntity(ent->currentOrigin, EV_GLOBAL_SOUND); //full volume
	te->s.eventParm = sound_index;
	te->svFlags |= SVF_BROADCAST;
}

//==============================================================================

/*
================
G_SetOrigin

Sets the pos trajectory for a fixed position
================
*/
void G_SetOrigin(gentity_t* ent, const vec3_t origin)
{
#else
/*
=============
G_PlayEffect
=============
*/
gentity_t* G_PlayEffect(const int fxID, vec3_t org, vec3_t ang)
{
	gentity_t* te = G_TempEntity(org, EV_PLAY_EFFECT);
	VectorCopy(ang, te->s.angles);
	VectorCopy(org, te->s.origin);
	te->s.eventParm = fxID;

	return te;
}

/*
=============
G_PlayEffectID
=============
*/
gentity_t* G_PlayEffectID(const int fxID, vec3_t org, vec3_t ang)
{
	//play an effect by the G_EffectIndex'd ID instead of a predefined effect ID

	gentity_t* te = G_TempEntity(org, EV_PLAY_EFFECT_ID);
	VectorCopy(ang, te->s.angles);
	VectorCopy(org, te->s.origin);
	te->s.eventParm = fxID;

	if (!te->s.angles[0] &&
		!te->s.angles[1] &&
		!te->s.angles[2])
	{
		//play off this dir by default then.
		te->s.angles[1] = 1;
	}

	return te;
}

/*
=============
G_PlayBoltedEffect
=============
*/
gentity_t* G_PlayBoltedEffect(const int fxID, gentity_t* owner, const char* bolt)
{
	if (!owner || !owner->ghoul2)
	{
		// No ghoul2 model → cannot bolt anything
		return NULL;
	}

	int boltIndex = trap->G2API_AddBolt(owner->ghoul2, 0, bolt);

	if (boltIndex < 0)
	{
		// Bolt does not exist on this model → do not send event
		return NULL;
	}

	gentity_t* te = G_TempEntity(owner->r.currentOrigin, EV_PLAY_EFFECT_BOLTED);
	te->s.eventParm = fxID;
	te->s.owner = owner->s.number;
	te->s.generic1 = boltIndex;

	return te;
}

/*
=============
G_ScreenShake
=============
*/
gentity_t* G_ScreenShake(vec3_t org, const gentity_t* target, const float intensity, const int duration,
	const qboolean global)
{
	gentity_t* te = G_TempEntity(org, EV_SCREENSHAKE);
	VectorCopy(org, te->s.origin);
	te->s.angles[0] = intensity;
	te->s.time = duration;

	if (target)
	{
		te->s.modelIndex = target->s.number + 1;
	}
	else
	{
		te->s.modelIndex = 0;
	}

	if (global)
	{
		te->r.svFlags |= SVF_BROADCAST;
	}

	return te;
}

gentity_t* CGCam_BlockShakeMP(vec3_t org, const gentity_t* target, const float intensity, const int duration)
{
	gentity_t* te = G_TempEntity(org, EV_BLOCKSHAKE);
	VectorCopy(org, te->s.origin);
	te->s.angles[0] = intensity;
	te->s.time = duration;

	if (target)
	{
		te->s.modelIndex = target->s.number + 1;
	}
	else
	{
		te->s.modelIndex = 0;
	}

	te->r.svFlags &= ~SVF_BROADCAST;

	return te;
}

/*
=============
G_MuteSound
=============
*/
void G_MuteSound(const int entnum, const int channel)
{
	gentity_t* te = G_TempEntity(vec3_origin, EV_MUTE_SOUND);
	te->r.svFlags = SVF_BROADCAST;
	te->s.trickedentindex2 = entnum;
	te->s.trickedentindex = channel;

	gentity_t* e = &g_entities[entnum];

	if (e && e->s.eFlags & EF_SOUNDTRACKER)
	{
		G_FreeEntity(e);
		e->s.eFlags = 0;
	}
}

/*
=============
G_Sound
=============
*/
void G_Sound(gentity_t* ent, const int channel, const int soundIndex)
{
	assert(soundIndex);

	gentity_t* te = G_SoundTempEntity(ent->r.currentOrigin, EV_GENERAL_SOUND, channel);
	te->s.eventParm = soundIndex;
	te->s.saberEntityNum = channel;

	if (ent && ent->client && channel > TRACK_CHANNEL_NONE)
	{
		//let the client remember the index of the player entity so he can kill the most recent sound on request
		if (g_entities[ent->client->ps.fd.killSoundEntIndex[channel - 50]].inuse &&
			ent->client->ps.fd.killSoundEntIndex[channel - 50] > MAX_CLIENTS)
		{
			// (2026-12-23) this frees the old sound. Whatever is still in the slot after it is something else, not ours to free
			G_MuteSound(ent->client->ps.fd.killSoundEntIndex[channel - 50], CHAN_VOICE);
			ent->client->ps.fd.killSoundEntIndex[channel - 50] = 0;
		}

		ent->client->ps.fd.killSoundEntIndex[channel - 50] = te->s.number;
		te->s.trickedentindex = ent->s.number;
		te->s.eFlags = EF_SOUNDTRACKER;
		te->r.svFlags |= SVF_BROADCAST;
	}
}

/*
================
G_SetOrigin

Sets the pos trajectory for a fixed position
================
*/
void G_SetOrigin(gentity_t* ent, vec3_t origin)
{
#endif
	VectorCopy(origin, ent->s.pos.trBase);
	if (ent->client)
	{
		VectorCopy(origin, ent->client->ps.origin);
		VectorCopy(origin, ent->s.origin);
	}
	else
	{
		ent->s.pos.trType = TR_STATIONARY;
	}
	ent->s.pos.trTime = 0;
	ent->s.pos.trDuration = 0;
	VectorClear(ent->s.pos.trDelta);

	VectorCopy(origin, ent->SHR_currentOrigin);

	// clear waypoints
	if (ent->client && ent->NPC)
	{
#ifdef SP_GAME
		ent->waypoint = 0;
		ent->lastWaypoint = 0;
		if (NAV::HasPath(ent))
		{
			NAV::ClearPath(ent);
		}
	}
}

qboolean G_CheckInSolidTeleport(const vec3_t& teleport_pos, const gentity_t* self)
{
	trace_t trace;
	vec3_t end = {}, mins = {};

	VectorCopy(teleport_pos, end);
	end[2] += self->mins[2];
	VectorCopy(self->mins, mins);
	mins[2] = 0;

	gi.trace(&trace, teleport_pos, mins, self->maxs, end, self->s.number, self->clipmask, static_cast<EG2_Collision>(0),
		0);
	if (trace.allsolid || trace.startsolid)
	{
		return qtrue;
	}
	return qfalse;
}

//===============================================================================
qboolean G_CheckInSolid(gentity_t* self, const qboolean fix)
{
	trace_t trace;
	vec3_t end = {}, mins = {};

	VectorCopy(self->currentOrigin, end);
	end[2] += self->mins[2];
	VectorCopy(self->mins, mins);
	mins[2] = 0;

	gi.trace(&trace, self->currentOrigin, mins, self->maxs, end, self->s.number, self->clipmask,
		static_cast<EG2_Collision>(0), 0);
	if (trace.allsolid || trace.startsolid)
	{
		return qtrue;
	}

#ifdef _DEBUG
	if (trace.fraction < 0.99999713)
#else
	if (trace.fraction < 1.0)
#endif
	{
		if (fix)
		{
			//Put them at end of trace and check again
			vec3_t neworg = {};

			VectorCopy(trace.endpos, neworg);
			neworg[2] -= self->mins[2];
			G_SetOrigin(self, neworg);
			gi.linkentity(self);

			return G_CheckInSolid(self, qfalse);
		}
		return qtrue;
	}

	return qfalse;
}

qboolean infront(const gentity_t* from, const gentity_t* to)
{
	vec3_t angles{}, dir = {}, forward = {};

	angles[PITCH] = angles[ROLL] = 0;
	angles[YAW] = from->s.angles[YAW];
	AngleVectors(angles, forward, nullptr, nullptr);

	VectorSubtract(to->s.origin, from->s.origin, dir);
	VectorNormalize(dir);

	const float dot = DotProduct(forward, dir);
	if (dot < 0.0f)
	{
		return qfalse;
	}

	return qtrue;
}

void Svcmd_Use_f()
{
	const char* cmd1 = gi.argv(1);

	if (!cmd1 || !cmd1[0])
	{
		//FIXME: warning message
		gi.Printf("'use' takes targetname of ent or 'list' (lists all usable ents)\n");
		return;
	}
	if (!Q_stricmp("list", cmd1))
	{
		gi.Printf("Listing all usable entities:\n");

		for (int i = 1; i < ENTITYNUM_WORLD; i++)
		{
			const gentity_t* ent = &g_entities[i];
			if (ent)
			{
				if (ent->targetname && ent->targetname[0])
				{
					if (ent->e_UseFunc != useF_NULL)
					{
						if (ent->NPC)
						{
							gi.Printf("%s (NPC)\n", ent->targetname);
						}
						else
						{
							gi.Printf("%s\n", ent->targetname);
						}
					}
				}
			}
		}

		gi.Printf("End of list.\n");
	}
	else
	{
		G_UseTargets2(&g_entities[0], &g_entities[0], cmd1);
	}
}

//======================================================

static void G_SetActiveState(const char* targetstring, const qboolean act_state)
{
	gentity_t* target = nullptr;
	while (nullptr != (target = G_Find(target, FOFS(targetname), targetstring)))
	{
		target->svFlags = act_state ? target->svFlags & ~SVF_INACTIVE : target->svFlags | SVF_INACTIVE;
	}
}

void target_activate_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	G_SetActiveState(self->target, ACT_ACTIVE);
}

void target_deactivate_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	G_SetActiveState(self->target, ACT_INACTIVE);
}

//FIXME: make these apply to doors, etc too?
/*QUAKED target_activate (1 0 0) (-4 -4 -4) (4 4 4)
Will set the target(s) to be usable/triggerable
*/
void SP_target_activate(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
	self->e_UseFunc = useF_target_activate_use;
}

/*QUAKED target_deactivate (1 0 0) (-4 -4 -4) (4 4 4)
Will set the target(s) to be non-usable/triggerable
*/
void SP_target_deactivate(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
	self->e_UseFunc = useF_target_deactivate_use;
#else
		//racc - the SP code shows the waypoints as being this.  However the rest of the code uses WAYPOINT_NONE, so I'm trying that.
		ent->waypoint = WAYPOINT_NONE;
		ent->lastWaypoint = WAYPOINT_NONE;
	}
}

/*
=============
G_SoundAtLoc
=============
*/
void G_SoundAtLoc(vec3_t loc, const int channel, const int soundIndex)
{
	gentity_t* te = G_TempEntity(loc, EV_GENERAL_SOUND);
	te->s.eventParm = soundIndex;
	te->s.saberEntityNum = channel;
}

/*
=============
G_EntitySound
=============
*/
void G_EntitySound(gentity_t* ent, soundChannel_t channel, const int soundIndex)
{
	gentity_t* te = G_TempEntity(ent->r.currentOrigin, EV_ENTITY_SOUND);
	te->s.eventParm = soundIndex;
	te->s.clientNum = ent->s.number;
	te->s.trickedentindex = channel;
}

//To make porting from SP easier.
void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path)
{
	gentity_t* te = G_TempEntity(ent->r.currentOrigin, EV_ENTITY_SOUND);
	te->s.eventParm = G_SoundIndex((char*)sound_path);
	te->s.clientNum = ent->s.number;
	te->s.trickedentindex = channel;
#endif
}

//======================================================

/*
==============
ValidUseTarget

Returns whether or not the targeted entity is useable
==============
*/
static qboolean ValidUseTarget(const gentity_t* ent)
{
#ifdef SP_GAME
	if (ent->e_UseFunc == useF_NULL)
	{
		return qfalse;
	}

	if (ent->svFlags & SVF_INACTIVE)
	{
#else
	if (!ent->use)
	{
		return qfalse;
	}

	if (ent->flags & FL_INACTIVE)
	{
#endif
		//set by target_deactivate
		return qfalse;
	}

	if (!(ent->SHR_svFlags & SVF_PLAYER_USABLE))
	{
		//Check for flag that denotes BUTTON_USE useability
		return qfalse;
	}

#ifdef SP_GAME
	//FIXME: This is only a temp fix..
	if (!Q_strncmp(ent->classname, "trigger", 7))
	{
		return qfalse;
	}

	return qtrue;
}

static void DebugTraceForNPC(const gentity_t* ent)
{
	trace_t trace;
	vec3_t src = {}, dest = {}, vf = {};

	VectorCopy(ent->client->renderInfo.eyePoint, src);

	AngleVectors(ent->client->ps.viewangles, vf, nullptr, nullptr);
	//ent->client->renderInfo.eyeAngles was cg.refdef.viewangles, basically
	//extend to find end of use trace
	VectorMA(src, 4096, vf, dest);

	//Trace ahead to find a valid target
	gi.trace(&trace, src, vec3_origin, vec3_origin, dest, ent->s.number,
		MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_TERRAIN | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE,
		static_cast<EG2_Collision>(0), 0);

	if (trace.fraction < 0.99f)
	{
		const gentity_t* found = &g_entities[trace.entityNum];

		if (found)
		{
			const char* target_name = found->targetname;
			const char* class_name = found->classname;

			if (target_name == nullptr)
			{
				target_name = "<NULL>";
			}
			if (class_name == nullptr)
			{
				class_name = "<NULL>";
			}
			Com_Printf("found targetname '%s', classname '%s'\n", target_name, class_name);
		}
	}
}

static qboolean G_ValidActivateBehavior(const gentity_t* self, const int bset)
{
	if (!self)
	{
		return qfalse;
	}

	const char* bs_name = self->behaviorSet[bset];

	if (!(VALIDSTRING(bs_name)))
	{
		return qfalse;
	}

	return qtrue;
}

static qboolean G_IsTriggerUsable(const gentity_t* self, const gentity_t* other)
{
	if (self->svFlags & SVF_INACTIVE)
	{
		//set by target_deactivate
		return qfalse;
	}

	if (self->noDamageTeam)
	{
		if (other->client->playerTeam != self->noDamageTeam)
		{
			return qfalse;
		}
	}

	if (self->spawnflags & 4)
	{
		//USE_BUTTON
		if (!other->client)
		{
			return qfalse;
		}
	}
	else
	{
		return qfalse;
	}

	if (self->spawnflags & 2)
	{
		//FACING
		vec3_t forward = {};

		if (other->client)
		{
			AngleVectors(other->client->ps.viewangles, forward, nullptr, nullptr);
		}
		else
		{
			AngleVectors(other->currentAngles, forward, nullptr, nullptr);
		}

		if (DotProduct(self->movedir, forward) < 0.5)
		{
			//Not Within 45 degrees
			return qfalse;
		}
	}

	if (!G_ValidActivateBehavior(self, BSET_USE) && !self->target ||
		self->target &&
		(Q_stricmp(self->target, "n") == 0 ||
			(Q_stricmp(self->target, "neveropen") == 0 ||
				Q_stricmp(self->target, "run_gran_drop") == 0 ||
				Q_stricmp(self->target, "speaker") == 0 ||
				Q_stricmp(self->target, "locked") == 0
				)))
	{
		return qfalse;
	}

	/*
	//NOTE: This doesn't stop you from using it, just delays the use action!
	if(self->delay && self->painDebounceTime < (level.time + self->delay) )
	{
		return qfalse;
	}
	*/

	return qtrue;
}

static qboolean CanUseInfrontOfPartOfLevel(const gentity_t* ent) // originally from VV
{
	// FIX: move large array off stack → static buffer
	static gentity_t* touch[MAX_GENTITIES];

	vec3_t mins = {}, maxs = {};
	constexpr vec3_t range = { 40, 40, 52 };

	if (ent->client == NULL)
	{
		return qfalse;
	}

	// Build search box
	VectorSubtract(ent->client->ps.origin, range, mins);
	VectorAdd(ent->client->ps.origin, range, maxs);

	const int num = gi.EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	// Use tighter bounds (no 1‑unit pad)
	VectorAdd(ent->client->ps.origin, ent->mins, mins);
	VectorAdd(ent->client->ps.origin, ent->maxs, maxs);

	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = touch[i];

		if (hit->e_TouchFunc == touchF_NULL &&
			ent->e_TouchFunc == touchF_NULL)
		{
			continue;
		}

		if (!(hit->contents & CONTENTS_TRIGGER))
		{
			continue;
		}

		if (!gi.EntityContact(mins, maxs, hit))
		{
			continue;
		}

		if (hit->e_TouchFunc != touchF_NULL)
		{
			switch (hit->e_TouchFunc)
			{
			case touchF_Touch_Multi:
				if (G_IsTriggerUsable(hit, ent))
				{
					return qtrue;
				}
				break;

			default:
				continue;
			}
		}
	}

	return qfalse;
}

constexpr auto USE_DISTANCE = 64.0f;
extern qboolean eweb_can_be_used(const gentity_t* self, const gentity_t* other, const gentity_t* activator);

qboolean CanUseInfrontOf(const gentity_t* ent)
{
	trace_t trace;
	vec3_t src = {}, dest = {}, vf = {};

	if (ent->s.number && ent->client->NPC_class == CLASS_ATST)
	{
		//a player trying to get out of his ATST
		//		GEntity_UseFunc( ent->activator, ent, ent );
		return qfalse;
	}

	if (ent->client->ps.viewEntity != ent->s.number)
	{
		ent = &g_entities[ent->client->ps.viewEntity];

		if (!Q_stricmp("misc_camera", ent->classname))
		{
			// we are in a camera
			const gentity_t* next = nullptr;
			if (ent->target2 != nullptr)
			{
				next = G_Find(nullptr, FOFS(targetname), ent->target2);
			}
			if (next)
			{
				//found another one
				if (!Q_stricmp("misc_camera", next->classname))
				{
					//make sure it's another camera
					return qtrue;
				}
			}
			else //if ( ent->health > 0 )
			{
				//I was the last (only?) one, clear out the viewentity
				return qfalse;
			}
		}
	}

	if (!ent->client)
	{
		return qfalse;
	}

	//FIXME: this does not match where the new accurate crosshair aims...
	//cg.refdef.vieworg, basically
	VectorCopy(ent->client->renderInfo.eyePoint, src);

	AngleVectors(ent->client->ps.viewangles, vf, nullptr, nullptr);
	//extend to find end of use trace
	VectorMA(src, USE_DISTANCE, vf, dest);

	//Trace ahead to find a valid target
	gi.trace(&trace, src, vec3_origin, vec3_origin, dest, ent->s.number,
		MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_TERRAIN | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE,
		G2_NOCOLLIDE, 10);

	if (trace.fraction == 1.0f || trace.entityNum >= ENTITYNUM_WORLD)
	{
		return CanUseInfrontOfPartOfLevel(ent);
	}

	const gentity_t* target = &g_entities[trace.entityNum];

	if (target && target->client && target->client->NPC_class == CLASS_VEHICLE)
	{
		// Attempt to board this vehicle.
		return qtrue;
	}
	//Check for a use command
	if (ValidUseTarget(target))
	{
		if (target->s.eType == ET_ITEM)
		{
			//item, see if we could actually pick it up
			if (target->spawnflags & 128/*ITMSF_USEPICKUP*/)
			{
				//player has to be touching me and hit use to pick it up, so don't allow this
				if (!G_BoundsOverlap(target->absmin, target->absmax, ent->absmin, ent->absmax))
				{
					//not touching
					return qfalse;
				}
			}
			if (!BG_CanItemBeGrabbed(&target->s, &ent->client->ps))
			{
				//nope, so don't indicate that we can use it
				return qfalse;
			}
		}
		else if (target->e_UseFunc == useF_misc_atst_use)
		{
			//drivable AT-ST from JK2
			if (ent->client->ps.groundEntityNum != target->s.number)
			{
				//must be standing on it to use it
				return qfalse;
			}
		}
		else if (target->NPC != nullptr && target->health <= 0)
		{
			return qfalse;
		}
		else if (target->e_UseFunc == useF_eweb_use)
		{
			if (!eweb_can_be_used(target, ent, ent))
			{
				return qfalse;
			}
		}
		return qtrue;
	}

	if (target->client
		&& target->client->ps.pm_type < PM_DEAD
		&& target->NPC != nullptr
		&& target->client->playerTeam
		&& (target->client->playerTeam == ent->client->playerTeam || target->client->playerTeam == TEAM_NEUTRAL)
		&& !(target->NPC->scriptFlags & SCF_NO_RESPONSE)
		&& G_ValidActivateBehavior(target, BSET_USE))
	{
		return qtrue;
	}
	if (G_Shop_CanTalk(ent, target))
	{
		return qtrue; // the shop (2026-10-31): a friendly NPC to talk to (pazaak / buy items)
	}

	if (CanUseInfrontOfPartOfLevel(ent))
	{
		return qtrue;
	}

	return qfalse;
}

/*
==============
TryUse

Try and use an entity in the world, directly ahead of us
==============
*/

extern void ItemUse_Jetpack(const gentity_t* ent);

// SJE: a gonk (power droid) gives a bacta canister to whoever uses it: dropped in front of it, towards the user, then
// the gonk needs g_gonkBactaCooldown seconds (default 30) before the next one. The cgame shows the use icon on a gonk
// that has one, within 256 units (CG_UseIcon). Not saved: a loaded game starts with every gonk ready.
extern gentity_t* LaunchItem(gitem_t* item, const vec3_t origin, const vec3_t velocity, const char* target);
static int gonkBactaTime[MAX_GENTITIES];

qboolean G_GonkCanGiveBacta(const gentity_t* gonk)
{
	if (!gonk || !gonk->inuse || !gonk->client || gonk->client->NPC_class != CLASS_GONK || gonk->health <= 0
		|| gonk->client->ps.pm_type >= PM_DEAD)
	{
		return qfalse;
	}
	if (gonk->behaviorSet[BSET_USE] && gonk->behaviorSet[BSET_USE][0])
	{
		// a gonk the map / a script gave a usescript is a mission gonk: no bacta, using it runs its script (NPC_Use)
		return qfalse;
	}
	if (gonkBactaTime[gonk->s.number] > level.time + 3600000)
	{
		gonkBactaTime[gonk->s.number] = 0; // left over from an earlier map
	}
	return level.time >= gonkBactaTime[gonk->s.number] ? qtrue : qfalse;
}

static void G_GonkGiveBacta(gentity_t* gonk, const gentity_t* user)
{
	gitem_t* item = FindItemForInventory(INV_BACTA_CANISTER);
#else
	return qtrue;
}

// The use icon (the hand) as SP's CanUseInfrontOf / CanUseInfrontOfPartOfLevel / G_IsTriggerUsable (g_utils.cpp):
// shown while the use key would do something - a use trigger he stands in, or what TryUse reaches in front of him. MP
// had no such hint, so in missions a panel's narrow use field could not be found (artus_detention, DH 2026-12-10).
// SP's use trigger test, with MP Touch_Multi's own rules (team, NPC-only, the NPC it waits for):
static qboolean G_IsTriggerUsable(const gentity_t* self, const gentity_t* other)
{
	if (self->flags & FL_INACTIVE)
	{
		return qfalse; // set by target_deactivate
	}
	if (self->alliedTeam && other->client->sess.sessionTeam != self->alliedTeam)
	{
		return qfalse;
	}
	if (!(self->spawnflags & 4))
	{
		return qfalse; // not a USE_BUTTON trigger
	}
	if (!(self->spawnflags & 1) && ((self->spawnflags & 16) || (self->NPC_targetname && self->NPC_targetname[0])))
	{
		return qfalse; // for NPCs only / for one NPC
	}
	if (self->spawnflags & 2)
	{
		// FACING: within 45 degrees
		vec3_t forward;

		AngleVectors(other->client->ps.viewangles, forward, NULL, NULL);
		if (DotProduct(self->movedir, forward) < 0.5f)
		{
			return qfalse;
		}
	}
	const qboolean hasUseScript = self->behaviorSet[BSET_USE] && self->behaviorSet[BSET_USE][0]
		&& Q_stricmp(self->behaviorSet[BSET_USE], "NULL") ? qtrue : qfalse;
	if (!hasUseScript && !self->target
		|| self->target && (!Q_stricmp(self->target, "n") || !Q_stricmp(self->target, "neveropen")
			|| !Q_stricmp(self->target, "run_gran_drop") || !Q_stricmp(self->target, "speaker") || !Q_stricmp(self->target, "locked")))
	{
		return qfalse; // (SP's list of triggers that only look usable)
	}
	return qtrue;
}

//use an ammo/health dispenser on another client
static void G_UseDispenserOn(const gentity_t* ent, const int dispType, gentity_t* target)
{
	if (dispType == HI_HEALTHDISP)
	{
		target->client->ps.stats[STAT_HEALTH] += 4;

		if (target->client->ps.stats[STAT_HEALTH] > target->client->ps.stats[STAT_MAX_HEALTH])
		{
			target->client->ps.stats[STAT_HEALTH] = target->client->ps.stats[STAT_MAX_HEALTH];
		}

		target->client->isMedHealed = level.time + 500;
		target->health = target->client->ps.stats[STAT_HEALTH];
	}
	else if (dispType == HI_AMMODISP)
	{
		if (ent->client->medSupplyDebounce < level.time)
		{
			//do the next increment
			//increment based on the amount of ammo used per normal shot.
			target->client->ps.ammo[weaponData[target->client->ps.weapon].ammoIndex] += weaponData[target->client->ps.
				weapon].energyPerShot;

			if (target->client->ps.ammo[weaponData[target->client->ps.weapon].ammoIndex] > ammoData[weaponData[target->
				client->ps.weapon].ammoIndex].max)
			{
				//cap it off
				target->client->ps.ammo[weaponData[target->client->ps.weapon].ammoIndex] = ammoData[weaponData[target->
					client->ps.weapon].ammoIndex].max;
			}

			//base the next supply time on how long the weapon takes to fire. Seems fair enough.
			ent->client->medSupplyDebounce = level.time + weaponData[target->client->ps.weapon].fireTime;
		}
		target->client->isMedSupplied = level.time + 500;
	}
}

//see if this guy needs servicing from a specific type of dispenser
static int G_CanUseDispOn(const gentity_t* ent, const int dispType)
{
	if (!ent->client || !ent->inuse || ent->health < 1 ||
		ent->client->ps.stats[STAT_HEALTH] < 1)
	{
		//dead or invalid
		return 0;
	}

	if (dispType == HI_HEALTHDISP)
	{
		if (ent->client->ps.stats[STAT_HEALTH] < ent->client->ps.stats[STAT_MAX_HEALTH])
		{
			//he's hurt
			return 1;
		}

		//otherwise no
		return 0;
	}
	if (dispType == HI_AMMODISP)
	{
		if (ent->client->ps.weapon <= WP_NONE || ent->client->ps.weapon > LAST_USEABLE_WEAPON)
		{
			//not a player-useable weapon
			return 0;
		}

		if (ent->client->ps.ammo[weaponData[ent->client->ps.weapon].ammoIndex] < ammoData[weaponData[ent->client->ps.
			weapon].ammoIndex].max)
		{
			//needs more ammo for current weapon
			return 1;
		}

		//needs none
		return 0;
	}

	//invalid type?
	return 0;
}

qboolean TryHeal(gentity_t* ent, gentity_t* target)
{
	if (level.gametype == GT_SIEGE && ent->client->siegeClass != -1 &&
		target && target->inuse && target->maxHealth && target->healingclass &&
		target->healingclass[0] && target->health > 0 && target->health < target->maxHealth)
	{
		//it's not dead yet...
		const siegeClass_t* scl = &bgSiegeClasses[ent->client->siegeClass];

		if (!Q_stricmp(scl->name, target->healingclass))
		{
			//this thing can be healed by the class this player is using
			if (target->healingDebounce < level.time)
			{
				//do the actual heal
				target->health += 10;
				if (target->health > target->maxHealth)
				{
					//don't go too high
					target->health = target->maxHealth;
				}
				target->healingDebounce = level.time + target->healingrate;
				if (target->healingsound && target->healingsound[0])
				{
					//play it
					if (target->s.solid == SOLID_BMODEL)
					{
						//ok, well, just play it on the client then.
						G_Sound(ent, CHAN_AUTO, G_SoundIndex(target->healingsound));
					}
					else
					{
						G_Sound(target, CHAN_AUTO, G_SoundIndex(target->healingsound));
					}
				}

				//update net health for bar
				G_ScaleNetHealth(target);
				if (target->targetEnt &&
					target->targetEnt->maxHealth)
				{
					target->targetEnt->health = target->health;
					G_ScaleNetHealth(target->targetEnt);
				}
			}

			//keep them in the healing anim even when the healing debounce is not yet expired
			if (ent->client->ps.torsoAnim == BOTH_BUTTON_HOLD ||
				ent->client->ps.torsoAnim == BOTH_CONSOLE1)
			{
				//extend the time
				ent->client->ps.torsoTimer = 500;
			}
			else
			{
				G_SetAnim(ent, NULL, SETANIM_TORSO, BOTH_BUTTON_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}

			return qtrue;
		}
	}

	return qfalse;
}

/*
==============
TryUse

Try and use an entity in the world, directly ahead of us
==============
*/

#define USE_DISTANCE	64.0f

extern void Touch_Button(gentity_t* ent, gentity_t* other, trace_t* trace);
extern qboolean gSiegeRoundBegun;
static vec3_t playerMins = { -15, -15, DEFAULT_MINS_2 };
static vec3_t playerMaxs = { 15, 15, DEFAULT_MAXS_2 };

// SJE: a gonk (power droid: an NPC, or a player playing one) gives a bacta canister to whoever uses it: dropped in
// front of it, towards the user, then it needs g_gonkBactaCooldown seconds (default 30) for the next one. The cgame
// shows the use icon on a living gonk within 256 units (CG_DrawGonkHint).
static int gonkBactaTime[MAX_GENTITIES];

static qboolean G_IsLivingGonk(const gentity_t* ent)
{
	if (!ent || !ent->inuse || !ent->client || ent->health <= 0 || ent->client->ps.pm_type == PM_DEAD
		|| ent->s.eFlags & EF_DEAD)
	{
		return qfalse;
	}
	return ent->s.eType == ET_NPC ? ent->client->NPC_class == CLASS_GONK : ent->s.botclass == BCLASS_GONK;
}

static void G_GonkGiveBacta(gentity_t* gonk, gentity_t* user)
{
	if (gonkBactaTime[gonk->s.number] > level.time + 3600000)
	{
		gonkBactaTime[gonk->s.number] = 0; // left over from an earlier map
	}
	if (level.time < gonkBactaTime[gonk->s.number])
	{
		if (user->s.number < MAX_CLIENTS)
		{
			trap->SendServerCommand(user->s.number, va("cp \"The gonk is recharging (%d s)\"",
				(gonkBactaTime[gonk->s.number] - level.time + 999) / 1000));
		}
		return;
	}
	gitem_t* item = BG_FindItemForHoldable(HI_MEDPAC);
#endif
	vec3_t dir = { 0 }, org = { 0 }, vel = { 0 };

	if (!item)
	{
		return;
	}
	VectorSubtract(user->SHR_currentOrigin, gonk->SHR_currentOrigin, dir);
	dir[2] = 0;
	if (VectorNormalize(dir) < 1.0f)
	{
		AngleVectors(gonk->SHR_currentAngles, dir, NULL, NULL);
	}
	VectorMA(gonk->SHR_currentOrigin, 20.0f, dir, org);
	org[2] += 8.0f;
	VectorScale(dir, 80.0f, vel);
	vel[2] = 120.0f;
#ifdef SP_GAME
	LaunchItem(item, org, vel, nullptr);
	G_SoundOnEnt(gonk, CHAN_VOICE, "sound/chars/gonk/misc/gonktalk1.wav");

	static const cvar_t* cooldown = gi.cvar("g_gonkBactaCooldown", "30", CVAR_ARCHIVE);
	gonkBactaTime[gonk->s.number] = level.time + static_cast<int>((cooldown->value > 0.0f ? cooldown->value : 0.0f) * 1000.0f);
}

void TryUse(gentity_t* ent)
{
	trace_t trace;
	vec3_t src = {}, dest = {}, vf = {};

	if (ent->s.number == 0 && g_npcdebug->integer == 1)
	{
		DebugTraceForNPC(ent);
	}

	if (ent->s.number == 0 && ent->client->NPC_class == CLASS_ATST)
	{
		//a player trying to get out of his ATST
		GEntity_UseFunc(ent->activator, ent, ent);
		return;
	}

	if (ent->client->jetPackOn)
	{
		//can't use anything else to jp is off
		goto tryJetPack;
	}

	//FIXME: this does not match where the new accurate crosshair aims...
	VectorCopy(ent->client->renderInfo.eyePoint, src);

	AngleVectors(ent->client->ps.viewangles, vf, nullptr, nullptr);
	//ent->client->renderInfo.eyeAngles was cg.refdef.viewangles, basically
	//extend to find end of use trace
	VectorMA(src, USE_DISTANCE, vf, dest);

	//Trace ahead to find a valid target
	gi.trace(&trace, src, vec3_origin, vec3_origin, dest, ent->s.number,
		MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_TERRAIN | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE,
		G2_NOCOLLIDE, 10);

	if (trace.fraction == 1.0f || trace.entityNum >= ENTITYNUM_WORLD)
	{
		return;
	}
	if (trace.fraction == 1.0f || trace.entityNum < 1)
	{
		goto tryJetPack;
	}

	gentity_t* target = &g_entities[trace.entityNum];

	if (target != ent && G_GonkCanGiveBacta(target))
	{
		// (2026-12-23) he reaches out for it, as for a button or a pickup
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_BUTTON_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_GonkGiveBacta(target, ent);
		return;
	}

	if (target && target->client && target->client->NPC_class == CLASS_VEHICLE)
	{
		// Attempt to board this vehicle.
		target->m_pVehicle->m_pVehicleInfo->Board(target->m_pVehicle, ent);

		return;
	}

	//Check for a use command
	if (ValidUseTarget(target))
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_BUTTON_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		GEntity_UseFunc(target, ent, ent);
		return;
	}
	if (G_Shop_TryTalk(ent, target))
	{
		// the shop (2026-10-31, DH): a friendly NPC asks "challenge to pazaak / buy items" (g_pazaak.cpp)
		NPC_UseResponse(target, ent, qfalse);
		return;
	}
	if (target->client
		&& target->client->ps.pm_type < PM_DEAD
		&& target->NPC != nullptr
		&& target->client->playerTeam
		&& (target->client->playerTeam == ent->client->playerTeam || target->client->playerTeam == TEAM_NEUTRAL)
		&& !(target->NPC->scriptFlags & SCF_NO_RESPONSE))
	{
		NPC_UseResponse(target, ent, qfalse);
		return;
	}

tryJetPack:
	//if we got here, we didn't actually use anything else, so try to toggle jetpack if we are in the air, or if it is already on

	if (ent->client->NPC_class == CLASS_BOBAFETT
		|| ent->client->NPC_class == CLASS_MANDO
		|| ent->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		if ((ent->client->jetPackOn || ent->client->ps.groundEntityNum == ENTITYNUM_NONE) && ent->client->ps.jetpackFuel
		> 10)
		{
			ItemUse_Jetpack(ent);
		}
	}
}

extern int killPlayerTimer;

void G_ChangeMap(const char* mapname, const char* spawntarget, const qboolean hub)
{
	//ignore if player is dead
	if (g_entities[0].client->ps.pm_type == PM_DEAD)
		return;
	if (killPlayerTimer)
	{
		//can't go to next map if your allies have turned on you
		return;
	}

	if (mapname[0] == '+') //fire up the menu instead
	{
		gi.SendConsoleCommand(va("uimenu %s\n", mapname + 1));
		gi.cvar_set("skippingCinematic", "0");
		gi.cvar_set("timescale", "1");
		return;
	}

	if (spawntarget == nullptr)
	{
		spawntarget = ""; //prevent it from becoming "(null)"
	}
	if (hub == qtrue)
	{
		gi.SendConsoleCommand(va("loadtransition %s %s\n", mapname, spawntarget));
	}
	else
	{
		gi.SendConsoleCommand(va("maptransition %s %s\n", mapname, spawntarget));
	}
	IT_LoadWeatherParms();
}

qboolean G_PointInBounds(const vec3_t point, const vec3_t mins, const vec3_t maxs)
{
#else
	LaunchItem(item, org, vel);
	// (2026-12-23, as SP) he reaches out for it, as for a button
	G_SetAnim(user, NULL, SETANIM_TORSO, BOTH_BUTTON_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	G_Sound(gonk, CHAN_VOICE, G_SoundIndex("sound/chars/gonk/misc/gonktalk1"));
	gonkBactaTime[gonk->s.number] = level.time + (int)((g_gonkBactaCooldown.value > 0.0f ? g_gonkBactaCooldown.value : 0.0f) * 1000.0f);
}

extern qboolean G_Shop_TryTalk(gentity_t* player, const gentity_t* npc);

// Missions (GT_SINGLE_PLAYER, 2026-11-30): as SP, use on a gun within use reach in front of the player takes it
// (BG_ItemNeedsUse guns; SP's TryUse -> Use_Item -> Touch_Item). MP's items are triggers the use trace doesn't hit,
// so the use ray is tested against the items' boxes here: the nearest one it passes through, in clear sight.
static qboolean G_RayHitsBox(const vec3_t start, const vec3_t dir, const float len, const vec3_t mins, const vec3_t maxs,
	float* hit_frac)
{
	float t0 = 0.0f, t1 = len;

	for (int i = 0; i < 3; i++)
	{
		if (fabs(dir[i]) < 0.0001f)
		{
			if (start[i] < mins[i] || start[i] > maxs[i])
			{
				return qfalse;
			}
			continue;
		}
		float a = (mins[i] - start[i]) / dir[i];
		float b = (maxs[i] - start[i]) / dir[i];
		if (a > b)
		{
			const float t = a;
			a = b;
			b = t;
		}
		if (a > t0)
		{
			t0 = a;
		}
		if (b < t1)
		{
			t1 = b;
		}
		if (t0 > t1)
		{
			return qfalse;
		}
	}
	*hit_frac = t0;
	return qtrue;
}

static qboolean G_TryUseWeaponItem(gentity_t* ent, const vec3_t src, const vec3_t vf)
{
	static int touch[MAX_GENTITIES];
	vec3_t dest = { 0 }, mins = { 0 }, maxs = { 0 };
	gentity_t* best = NULL;
	float best_frac = USE_DISTANCE + 1.0f;

	if (level.gametype != GT_SINGLE_PLAYER || ent->s.number >= MAX_CLIENTS || ent->r.svFlags & SVF_BOT)
	{
		return qfalse;
	}

	VectorMA(src, USE_DISTANCE, vf, dest);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = (src[i] < dest[i] ? src[i] : dest[i]) - 16.0f;
		maxs[i] = (src[i] > dest[i] ? src[i] : dest[i]) + 16.0f;
	}
	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	for (int i = 0; i < num; i++)
	{
		gentity_t* item = &g_entities[touch[i]];
		vec3_t bmins = { 0 }, bmaxs = { 0 }, center = { 0 };
		float frac = 0.0f;
		trace_t tr = { 0 };

		if (!item->inuse || item->s.eType != ET_ITEM || !item->item || item->s.eFlags & (EF_NODRAW | EF_ITEMPLACEHOLDER)
			|| !BG_ItemNeedsUse(level.gametype, &item->s)
			|| !BG_CanItemBeGrabbed(level.gametype, &item->s, &ent->client->ps))
		{
			continue;
		}
		VectorSet(bmins, item->r.absmin[0] - 4.0f, item->r.absmin[1] - 4.0f, item->r.absmin[2] - 4.0f);
		VectorSet(bmaxs, item->r.absmax[0] + 4.0f, item->r.absmax[1] + 4.0f, item->r.absmax[2] + 4.0f);
		if (!G_RayHitsBox(src, vf, USE_DISTANCE, bmins, bmaxs, &frac) || frac >= best_frac)
		{
			continue;
		}
		// in clear sight (not through a wall or a closed door)
		VectorAdd(item->r.absmin, item->r.absmax, center);
		VectorScale(center, 0.5f, center);
		trap->Trace(&tr, src, NULL, NULL, center, ent->s.number, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction < 1.0f && tr.entityNum != item->s.number)
		{
			continue;
		}
		best = item;
		best_frac = frac;
	}

	if (!best)
	{
		return qfalse;
	}
	Touch_Item(best, ent, NULL); // holding use: takes it (BOTH_BUTTON2), as walking onto it would
	return qtrue;
}

/*
-------------------------
Missions: a usable NPC the use key cannot hit (2026-12-13, the team: ns_streets, "the bar keeper is not triggered")

An NPC_spawner with NOTSOLID gives an NPC without contents (NPC_Begin) - the bartender behind ns_streets' counter, whose
use script starts the bar fight. No trace hits him, so the use key never reached him. The NPC of this kind the player
looks at, within reach and in clear sight, is used like any other one; a player, an NPC or a usable thing the use key
hits goes first.
-------------------------
*/
#define USE_NOTSOLID_NPC_DISTANCE	96.0f // (across a counter)

static gentity_t* G_MissionNotSolidUsableNPC(const gentity_t* ent, const vec3_t src, const vec3_t vf)
{
	static int touch[MAX_GENTITIES];
	vec3_t dest = { 0 }, mins = { 0 }, maxs = { 0 };
	gentity_t* best = NULL;
	float best_frac = USE_NOTSOLID_NPC_DISTANCE + 1.0f;

	if (level.gametype != GT_SINGLE_PLAYER || ent->s.number >= MAX_CLIENTS)
	{
		return NULL;
	}
	VectorMA(src, USE_NOTSOLID_NPC_DISTANCE, vf, dest);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = (src[i] < dest[i] ? src[i] : dest[i]) - 16.0f;
		maxs[i] = (src[i] > dest[i] ? src[i] : dest[i]) + 16.0f;
	}
	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	for (int i = 0; i < num; i++)
	{
		gentity_t* npc = &g_entities[touch[i]];
		vec3_t bmins = { 0 }, bmaxs = { 0 }, spot = { 0 };
		float frac = 0.0f;
		trace_t tr = { 0 };

		if (!npc->inuse || npc == ent || !npc->client || !npc->NPC || npc->health <= 0 || npc->r.contents
			|| npc->s.eFlags & EF_NODRAW || npc->r.svFlags & SVF_NOCLIENT || !ValidUseTarget(npc))
		{
			continue;
		}
		VectorSet(bmins, npc->r.absmin[0] - 4.0f, npc->r.absmin[1] - 4.0f, npc->r.absmin[2] - 4.0f);
		VectorSet(bmaxs, npc->r.absmax[0] + 4.0f, npc->r.absmax[1] + 4.0f, npc->r.absmax[2] + 4.0f);
		if (!G_RayHitsBox(src, vf, USE_NOTSOLID_NPC_DISTANCE, bmins, bmaxs, &frac) || frac >= best_frac)
		{
			continue;
		}
		// in clear sight (not through a wall or a closed door): his head, over a counter, or his middle
		VectorAdd(npc->r.absmin, npc->r.absmax, spot);
		VectorScale(spot, 0.5f, spot);
		spot[2] = npc->r.absmax[2] - 8.0f;
		trap->Trace(&tr, src, NULL, NULL, spot, ent->s.number, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction < 1.0f && tr.entityNum != npc->s.number)
		{
			spot[2] = (npc->r.absmin[2] + npc->r.absmax[2]) * 0.5f;
			trap->Trace(&tr, src, NULL, NULL, spot, ent->s.number, MASK_SOLID, qfalse, 0, 0);
			if (tr.fraction < 1.0f && tr.entityNum != npc->s.number)
			{
				continue;
			}
		}
		best = npc;
		best_frac = frac;
	}
	return best;
}

void TryUse(gentity_t* ent)
{
	trace_t trace = { 0 };
	vec3_t src = { 0 }, dest = { 0 }, vf = { 0 };
	vec3_t viewspot = { 0 };

	if (G_SiegeMissionRules() && // SJE (2026-10-16): also siege missions in Team FFA
		!gSiegeRoundBegun)
	{
		//nothing can be used til the round starts.
		return;
	}

	if (!ent || !ent->client || ent->client->ps.weaponTime > 0 && ent->client->ps.torsoAnim != BOTH_BUTTON_HOLD && ent->
		client->ps.torsoAnim != BOTH_CONSOLE1 || ent->health < 1 ||
		ent->client->ps.pm_flags & PMF_FOLLOW || ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->client->
		tempSpectate >= level.time ||
		ent->client->ps.forceHandExtend != HANDEXTEND_NONE && ent->client->ps.forceHandExtend != HANDEXTEND_DRAGGING)
	{
		return;
	}

	if (ent->client->ps.emplacedIndex)
	{
		//on an emplaced gun or using a vehicle, don't do anything when hitting use key
		return;
	}

	if (ent->s.number < MAX_CLIENTS && ent->client && ent->client->ps.m_iVehicleNum)
	{
		const gentity_t* currentVeh = &g_entities[ent->client->ps.m_iVehicleNum];
		if (currentVeh->inuse && currentVeh->m_pVehicle)
		{
			Vehicle_t* p_veh = currentVeh->m_pVehicle;
			if (!p_veh->m_iBoarding)
			{
				p_veh->m_pVehicleInfo->Eject(p_veh, (bgEntity_t*)ent, qfalse);
			}
			return;
		}
	}

	if (ent->client->jetPackOn)
	{
		//can't use anything else to jp is off
		goto tryJetPack;
	}

	if (ent->client->bodyGrabIndex != ENTITYNUM_NONE)
	{
		//then hitting the use key just means let go
		if (ent->client->bodyGrabTime < level.time)
		{
			gentity_t* grabbed = &g_entities[ent->client->bodyGrabIndex];

			if (grabbed->inuse)
			{
				if (grabbed->client)
				{
					grabbed->client->ps.ragAttach = 0;
				}
				else
				{
					grabbed->s.ragAttach = 0;
				}
			}
			ent->client->bodyGrabIndex = ENTITYNUM_NONE;
			ent->client->bodyGrabTime = level.time + 1000;
		}
		return;
	}

	VectorCopy(ent->client->ps.origin, viewspot);
	viewspot[2] += ent->client->ps.viewheight;

	VectorCopy(viewspot, src);
	AngleVectors(ent->client->ps.viewangles, vf, NULL, NULL);

	VectorMA(src, USE_DISTANCE, vf, dest);

	if (G_TryUseWeaponItem(ent, src, vf))
	{
		return; // Missions: took a gun within reach
	}

	//Trace ahead to find a valid target
	trap->Trace(&trace, src, vec3_origin, vec3_origin, dest, ent->s.number,
		MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE, qfalse, 0, 0);
	// (2026-12-17) the body of a player who steers an NPC (g_active.c G_ViewEntityGhostStart) is not in the way
	for (int ghosts = 0; ghosts < 4 && trace.entityNum < MAX_CLIENTS && trace.fraction < 1.0f
		&& g_entities[trace.entityNum].client && g_entities[trace.entityNum].client->viewEntityGhost; ghosts++)
	{
		vec3_t from = { 0 };
		const int ghost = trace.entityNum;
		VectorCopy(trace.endpos, from);
		trap->Trace(&trace, from, vec3_origin, vec3_origin, dest, ghost,
			MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE, qfalse, 0, 0);
	}

	// (Missions: a usable NPC that is not solid, above)
	gentity_t* notSolidNPC = NULL;
	if (trace.fraction == 1.0f || trace.entityNum == ENTITYNUM_NONE
		|| !g_entities[trace.entityNum].client && !ValidUseTarget(&g_entities[trace.entityNum]))
	{
		notSolidNPC = G_MissionNotSolidUsableNPC(ent, src, vf);
	}
	if (!notSolidNPC && (trace.fraction == 1.0f || trace.entityNum == ENTITYNUM_NONE))
	{
		goto tryJetPack;
	}

	gentity_t* target = notSolidNPC ? notSolidNPC : &g_entities[trace.entityNum];

	if (target != ent && G_IsLivingGonk(target))
	{
		G_GonkGiveBacta(target, ent);
		return;
	}

	//Enable for corpse dragging
#if 0
	if (target->inuse && target->s.eType == ET_BODY &&
		ent->client->bodyGrabTime < level.time)
	{ //then grab the body
		target->s.eFlags |= EF_RAG; //make sure it's in rag state
		if (!ent->s.number)
		{ //switch cl 0 and entity_num_none, so we can operate on the "if non-0" concept
			target->s.ragAttach = ENTITYNUM_NONE;
		}
		else
		{
			target->s.ragAttach = ent->s.number;
		}
		ent->client->bodyGrabTime = level.time + 1000;
		ent->client->bodyGrabIndex = target->s.number;
		return;
	}
#endif

	if (target && target->m_pVehicle && target->client &&
		target->s.NPC_class == CLASS_VEHICLE &&
		!ent->client->ps.zoomMode)
	{
		//if target is a vehicle then perform appropriate checks
		Vehicle_t* p_veh = target->m_pVehicle;

		if (p_veh->m_pVehicleInfo)
		{
			if (ent->r.ownerNum == target->s.number)
			{
				//user is already on this vehicle so eject him
				p_veh->m_pVehicleInfo->Eject(p_veh, (bgEntity_t*)ent, qfalse);
			}
			else
			{
				// Otherwise board this vehicle.
				if (level.gametype < GT_TEAM ||
					!target->alliedTeam ||
					target->alliedTeam == ent->client->sess.sessionTeam)
				{
					//not belonging to a team, or client is on same team
					p_veh->m_pVehicleInfo->Board(p_veh, (bgEntity_t*)ent);
				}
			}
			//clear the damn button!
			ent->client->pers.cmd.buttons &= ~BUTTON_USE;
			ent->client->pers.cmd.buttons &= ~BUTTON_BOTUSE;
			return;
		}
	}

#if 0 //ye olde method
	if (ent->client->ps.stats[STAT_HOLDABLE_ITEM] > 0 &&
		bg_itemlist[ent->client->ps.stats[STAT_HOLDABLE_ITEM]].giType == IT_HOLDABLE)
	{
		if (bg_itemlist[ent->client->ps.stats[STAT_HOLDABLE_ITEM]].giTag == HI_HEALTHDISP ||
			bg_itemlist[ent->client->ps.stats[STAT_HOLDABLE_ITEM]].giTag == HI_AMMODISP)
		{ //has a dispenser item selected
			if (target && target->client && target->health > 0 && OnSameTeam(ent, target) &&
				G_CanUseDispOn(target, bg_itemlist[ent->client->ps.stats[STAT_HOLDABLE_ITEM]].giTag))
			{ //a live target that's on my team, we can use him
				G_UseDispenserOn(ent, bg_itemlist[ent->client->ps.stats[STAT_HOLDABLE_ITEM]].giTag, target);

				//for now, we will use the standard use anim
				if (ent->client->ps.torsoAnim == BOTH_BUTTON_HOLD)
				{ //extend the time
					ent->client->ps.torsoTimer = 500;
				}
				else
				{
					G_SetAnim(ent, NULL, SETANIM_TORSO, BOTH_BUTTON_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				}
				ent->client->ps.weaponTime = ent->client->ps.torsoTimer;
				return;
			}
		}
	}
#else
	if ((ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_HEALTHDISP || ent->client->ps.stats[STAT_HOLDABLE_ITEMS] &
		1 << HI_AMMODISP) &&
		target && target->inuse && target->client && target->health > 0 && OnSameTeam(ent, target) &&
		(G_CanUseDispOn(target, HI_HEALTHDISP) || G_CanUseDispOn(target, HI_AMMODISP)))
	{
		//a live target that's on my team, we can use him
		if (G_CanUseDispOn(target, HI_HEALTHDISP))
		{
			G_UseDispenserOn(ent, HI_HEALTHDISP, target);
		}
		if (G_CanUseDispOn(target, HI_AMMODISP))
		{
			G_UseDispenserOn(ent, HI_AMMODISP, target);
		}

		//for now, we will use the standard use anim
		if (ent->client->ps.torsoAnim == BOTH_BUTTON_HOLD)
		{
			//extend the time
			ent->client->ps.torsoTimer = 500;
		}
		else
		{
			G_SetAnim(ent, NULL, SETANIM_TORSO, BOTH_BUTTON_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
		ent->client->ps.weaponTime = ent->client->ps.torsoTimer;
		return;
	}

#endif

	if (!ValidUseTarget(target) && G_Shop_TryTalk(ent, target))
	{
		// the shop (2026-10-31, DH): a friendly NPC asks "challenge to pazaak / buy items" (g_pazaak.c)
		return;
	}

	//Check for a use command
	if (ValidUseTarget(target)
		&& (!G_SiegeMissionRules() // SJE (2026-10-16): team locks also in siege missions in Team FFA
			|| !target->alliedTeam
			|| target->alliedTeam != ent->client->sess.sessionTeam
			|| g_ff_objectives.integer))
	{
		if (ent->client->ps.torsoAnim == BOTH_BUTTON_HOLD ||
			ent->client->ps.torsoAnim == BOTH_CONSOLE1)
		{
			//extend the time
			ent->client->ps.torsoTimer = 500;
		}
		else
		{
			G_SetAnim(ent, NULL, SETANIM_TORSO, BOTH_BUTTON_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
		ent->client->ps.weaponTime = ent->client->ps.torsoTimer;
		/*
		NPC_SetAnim( ent, SETANIM_TORSO, BOTH_FORCEPUSH, SETANIM_FLAG_OVERRIDE|SETANIM_FLAG_HOLD );
		if ( !VectorLengthSquared( ent->client->ps.velocity ) )
		{
			NPC_SetAnim( ent, SETANIM_LEGS, BOTH_FORCEPUSH, SETANIM_FLAG_NORMAL|SETANIM_FLAG_HOLD );
		}
		*/
		if (target->touch == Touch_Button)
		{
			//pretend we touched it
			target->touch(target, ent, NULL);
		}
		else
		{
			GlobalUse(target, ent, ent);
		}
		return;
	}

	if (TryHeal(ent, target))
	{
		return;
	}

tryJetPack:
	//if we got here, we didn't actually use anything else, so try to toggle jetpack if we are in the air, or if it is already on
	if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK)
	{
		if ((ent->client->jetPackOn || ent->client->ps.groundEntityNum == ENTITYNUM_NONE) && ent->client->ps.jetpackFuel > 10)
		{
			ItemUse_Jetpack(ent);
			return;
		}
	}

	if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_AMMODISP)
	{
		//if you used nothing, then try spewing out some ammo
		trace_t trToss = { 0 };
		vec3_t fAng = { 0 };
		vec3_t fwd = { 0 };

		VectorSet(fAng, 0.0f, ent->client->ps.viewangles[YAW], 0.0f);
		AngleVectors(fAng, fwd, 0, 0);

		VectorMA(ent->client->ps.origin, 64.0f, fwd, fwd);
		trap->Trace(&trToss, ent->client->ps.origin, playerMins, playerMaxs, fwd, ent->s.number, ent->clipmask, qfalse,
			0, 0);
		if (trToss.fraction == 1.0f && !trToss.allsolid && !trToss.startsolid)
		{
			ItemUse_UseDisp(ent, HI_AMMODISP);
			G_AddEvent(ent, EV_USE_ITEM0 + HI_AMMODISP, 0);
		}
	}
}

extern void Touch_Multi(gentity_t* self, gentity_t* other, trace_t* trace);

static qboolean G_CanUseInfrontOfPartOfLevel(const gentity_t* ent)
{
	static int touch[MAX_GENTITIES];
	const vec3_t range = { 40, 40, 52 };
	vec3_t mins, maxs;

	VectorSubtract(ent->client->ps.origin, range, mins);
	VectorAdd(ent->client->ps.origin, range, maxs);
	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);
	VectorAdd(ent->client->ps.origin, ent->r.mins, mins);
	VectorAdd(ent->client->ps.origin, ent->r.maxs, maxs);
	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = &g_entities[touch[i]];

		if (hit->touch == Touch_Multi && (hit->r.contents & CONTENTS_TRIGGER)
			&& trap->EntityContact(mins, maxs, (const sharedEntity_t*)hit, qfalse) && G_IsTriggerUsable(hit, ent))
		{
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean G_CanUseInfrontOf(const gentity_t* ent)
{
	trace_t tr;
	vec3_t src, dest, vf;

	if (ent->health < 1 || ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->client->ps.pm_flags & PMF_FOLLOW
		|| ent->client->ps.emplacedIndex || ent->client->ps.m_iVehicleNum)
	{
		return qfalse;
	}
	// what TryUse reaches: from his eyes along his view
	VectorCopy(ent->client->ps.origin, src);
	src[2] += ent->client->ps.viewheight;
	AngleVectors(ent->client->ps.viewangles, vf, NULL, NULL);
	VectorMA(src, USE_DISTANCE, vf, dest);
	trap->Trace(&tr, src, vec3_origin, vec3_origin, dest, ent->s.number,
		MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE, qfalse, 0, 0);
	if (tr.fraction < 1.0f && tr.entityNum < ENTITYNUM_WORLD)
	{
		const gentity_t* target = &g_entities[tr.entityNum];

		if (target->client && target->m_pVehicle && target->s.NPC_class == CLASS_VEHICLE)
		{
			return qtrue; // board it
		}
		// (items: the cgame shows its own hint for a gun to take, CG_DrawWeaponUseHint)
		if (ValidUseTarget(target) && target->s.eType != ET_ITEM && !(target->NPC && target->health <= 0))
		{
			return qtrue;
		}
	}
	if (!(tr.fraction < 1.0f && tr.entityNum < ENTITYNUM_WORLD && g_entities[tr.entityNum].client)
		&& G_MissionNotSolidUsableNPC(ent, src, vf))
	{
		return qtrue; // a usable NPC that is not solid (TryUse)
	}
	return G_CanUseInfrontOfPartOfLevel(ent);
}

// g_active.c ClientThink_real, every move of a human player in a mission: FLAG_USEHINT for the cgame (CG_DrawTalkHint)
void G_UseHint(gentity_t* ent)
{
	if (level.gametype == GT_SINGLE_PLAYER && !(ent->r.svFlags & SVF_BOT) && G_CanUseInfrontOf(ent))
	{
		ent->client->ps.userInt3 |= 1 << FLAG_USEHINT;
	}
	else
	{
		ent->client->ps.userInt3 &= ~(1 << FLAG_USEHINT);
	}
}

qboolean G_PointInBounds(vec3_t point, vec3_t mins, vec3_t maxs)
{
#endif
	for (int i = 0; i < 3; i++)
	{
		if (point[i] < mins[i])
		{
			return qfalse;
		}
		if (point[i] > maxs[i])
		{
			return qfalse;
		}
	}

	return qtrue;
}

#ifdef SP_GAME
qboolean G_BoxInBounds(const vec3_t point, const vec3_t mins, const vec3_t maxs, const vec3_t bounds_mins,
	const vec3_t bounds_maxs)
{
#else
qboolean G_BoxInBounds(vec3_t point, vec3_t mins, vec3_t maxs, vec3_t bounds_mins, vec3_t bounds_maxs)
{
#endif
	vec3_t box_mins = { 0 };
	vec3_t box_maxs = { 0 };

	VectorAdd(point, mins, box_mins);
	VectorAdd(point, maxs, box_maxs);

	if (box_maxs[0] > bounds_maxs[0])
		return qfalse;

	if (box_maxs[1] > bounds_maxs[1])
		return qfalse;

	if (box_maxs[2] > bounds_maxs[2])
		return qfalse;

	if (box_mins[0] < bounds_mins[0])
		return qfalse;

	if (box_mins[1] < bounds_mins[1])
		return qfalse;

	if (box_mins[2] < bounds_mins[2])
		return qfalse;

	//box is completely contained within bounds
	return qtrue;
}

#ifdef SP_GAME
void G_SetAngles(gentity_t* ent, const vec3_t angles)
{
#else
void G_SetAngles(gentity_t* ent, vec3_t angles)
{
#endif
	VectorCopy(angles, ent->SHR_currentAngles);
	VectorCopy(angles, ent->s.angles);
	VectorCopy(angles, ent->s.apos.trBase);
}

#ifdef SP_GAME
qboolean G_ClearTrace(const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, const int ignore,
	const int clipmask)
{
#else
qboolean G_ClearTrace(vec3_t start, vec3_t mins, vec3_t maxs, vec3_t end, const int ignore, const int clipmask)
{
#endif
	static trace_t tr;

	SHR_Trace(&tr, start, mins, maxs, end, ignore, clipmask);

	if (tr.allsolid || tr.startsolid || tr.fraction < 1.0)
	{
		return qfalse;
	}

	return qtrue;
}

#ifdef SP_GAME
extern void CG_TestLine(vec3_t start, vec3_t end, int time, unsigned int color, int radius);

void G_DebugLine(vec3_t a, vec3_t b, const int duration, const int color)
{
	CG_TestLine(a, b, duration, color, 1);
#else
qboolean G_CheckInSolid(gentity_t* self, const qboolean fix)
{
	if (!self)
	{
		return qtrue;
	}

	trace_t tr = { 0 };
	vec3_t end = { 0 }, mins = { 0 };

	VectorCopy(self->r.currentOrigin, end);
	end[2] += self->r.mins[2];

	VectorCopy(self->r.mins, mins);
	mins[2] = 0;

	// First trace (your original logic)
	trap->Trace(&tr, self->r.currentOrigin, mins, self->r.maxs, end,
		self->s.number, self->clipmask, qfalse, 0, 0);

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// A Mission: SP's check. Who starts in something solid stays where the map put him, and only one who hangs
		// above the floor is set down on it. The nudging below takes whoever stands against his desk or a wall off
		// his place: the jailer of doom_detention stood 15 units beside his controls, never got to them (his goal
		// there is 4 units wide), and the cells stayed shut after the mind trick.
		if (tr.allsolid || tr.startsolid)
		{
			return qtrue;
		}
		if (tr.fraction < 1.0f)
		{
			if (fix)
			{
				vec3_t neworg = { 0 };

				VectorCopy(tr.endpos, neworg);
				neworg[2] -= self->r.mins[2];
				G_SetOrigin(self, neworg);
				trap->LinkEntity((sharedEntity_t*)self);
				return G_CheckInSolid(self, qfalse);
			}
			return qtrue;
		}
		return qfalse;
	}

	if (!tr.allsolid && !tr.startsolid && tr.fraction == 1.0f)
	{
		return qfalse; // not in solid
	}

	// If not allowed to fix, just report solid
	if (!fix)
	{
		return qtrue;
	}

	//===========================================
	// NUDGE ATTEMPT 1: Move to trace end (your original)
	//===========================================
	{
		vec3_t neworg = { 0 };
		VectorCopy(tr.endpos, neworg);
		neworg[2] -= self->r.mins[2];

		G_SetOrigin(self, neworg);
		trap->LinkEntity((sharedEntity_t*)self);

		if (!G_CheckInSolid(self, qfalse))
		{
			return qfalse;
		}
	}

	//===========================================
	// NUDGE ATTEMPT 2: Try 6 cardinal directions
	//===========================================
	static const vec3_t nudges[] =
	{
		{ 8,  0,  0 },
		{ -8,  0,  0 },
		{ 0,  8,  0 },
		{ 0, -8,  0 },
		{ 0,  0,  8 },
		{ 0,  0, -8 }
	};

	for (int i = 0; i < 6; i++)
	{
		vec3_t trypos = { 0 };
		VectorAdd(self->r.currentOrigin, nudges[i], trypos);

		G_SetOrigin(self, trypos);
		trap->LinkEntity((sharedEntity_t*)self);

		if (!G_CheckInSolid(self, qfalse))
		{
			return qfalse;
		}
	}

	//===========================================
	// NUDGE ATTEMPT 3: Spiral search (small radius)
	//===========================================
	for (float r = 4.0f; r <= 16.0f; r += 4.0f)
	{
		for (float a = 0; a < 360.0f; a += 45.0f)
		{
			vec3_t trypos = { 0 };
			trypos[0] = self->r.currentOrigin[0] + cosf(DEG2RAD(a)) * r;
			trypos[1] = self->r.currentOrigin[1] + sinf(DEG2RAD(a)) * r;
			trypos[2] = self->r.currentOrigin[2];

			G_SetOrigin(self, trypos);
			trap->LinkEntity((sharedEntity_t*)self);

			if (!G_CheckInSolid(self, qfalse))
			{
				return qfalse;
			}
		}
	}

	//===========================================
	// Still solid → give up
	//===========================================
	return qtrue;
}

/*
================
DebugLine

  debug polygons only work when running a local game
  with r_debugSurface set to 2
================
*/
static int DebugLine(vec3_t start, vec3_t end, const int color)
{
	vec3_t points[4] = { 0 }, dir = { 0 }, cross = { 0 };
	const vec3_t up = { 0, 0, 1 };

	VectorCopy(start, points[0]);
	VectorCopy(start, points[1]);
	//points[1][2] -= 2;
	VectorCopy(end, points[2]);
	//points[2][2] -= 2;
	VectorCopy(end, points[3]);

	VectorSubtract(end, start, dir);
	VectorNormalize(dir);
	const float dot = DotProduct(dir, up);
	if (dot > 0.99 || dot < -0.99) VectorSet(cross, 1, 0, 0);
	else CrossProduct(dir, up, cross);

	VectorNormalize(cross);

	VectorMA(points[0], 2, cross, points[0]);
	VectorMA(points[1], -2, cross, points[1]);
	VectorMA(points[2], -2, cross, points[2]);
	VectorMA(points[3], 2, cross, points[3]);

	return trap->DebugPolygonCreate(color, 4, points);
}

void G_ROFF_NotetrackCallback(gentity_t* cent, const char* notetrack)
{
	char type[256] = { 0 };
	int i = 0;
	int addlArg = 0;

	if (!cent || !notetrack)
	{
		return;
	}

	while (notetrack[i] && notetrack[i] != ' ')
	{
		type[i] = notetrack[i];
		i++;
	}

	type[i] = '\0';

	if (!i || !type[0])
	{
		return;
	}

	if (notetrack[i] == ' ')
	{
		addlArg = 1;
	}

	if (strcmp(type, "loop") == 0)
	{
		if (addlArg) //including an additional argument means reset to original position before loop
		{
			VectorCopy(cent->s.origin2, cent->s.pos.trBase);
			VectorCopy(cent->s.origin2, cent->r.currentOrigin);
			VectorCopy(cent->s.angles2, cent->s.apos.trBase);
			VectorCopy(cent->s.angles2, cent->r.currentAngles);
		}

		trap->ROFF_Play(cent->s.number, cent->roffid, qfalse);
	}
}

void G_SpeechEvent(gentity_t* self, const int event)
{
	G_AddEvent(self, event, 0);
#endif
}

qboolean G_ExpandPointToBBox(vec3_t point, const vec3_t mins, const vec3_t maxs, const int ignore, const int clipmask)
{
#ifdef SP_GAME
	trace_t tr;
#else
	trace_t tr = { 0 };
#endif
	vec3_t start = { 0 }, end = { 0 };

	VectorCopy(point, start);

	for (int i = 0; i < 3; i++)
	{
		VectorCopy(start, end);
		end[i] += mins[i];
		SHR_Trace(&tr, start, vec3_origin, vec3_origin, end, ignore, clipmask);
		if (tr.allsolid || tr.startsolid)
		{
			return qfalse;
		}
		if (tr.fraction < 1.0)
		{
			VectorCopy(start, end);
			end[i] += maxs[i] - mins[i] * tr.fraction;
			SHR_Trace(&tr, start, vec3_origin, vec3_origin, end, ignore, clipmask);
			if (tr.allsolid || tr.startsolid)
			{
				return qfalse;
			}
			if (tr.fraction < 1.0)
			{
				return qfalse;
			}
			VectorCopy(end, start);
		}
	}
	//expanded it, now see if it's all clear
	SHR_Trace(&tr, start, mins, maxs, start, ignore, clipmask);
	if (tr.allsolid || tr.startsolid)
	{
		return qfalse;
	}
	VectorCopy(start, point);
	return qtrue;
}

#ifdef SP_GAME
/*
Ghoul2 Insert Start
*/

void removeBoltSurface(gentity_t* ent)
{
	gentity_t* hitEnt = &g_entities[ent->cantHitEnemyCounter];

	// check first to be sure the bolt is still there on the model
	if (hitEnt->ghoul2.size() > ent->damage &&
		hitEnt->ghoul2[ent->damage].mModelindex != -1 &&
		hitEnt->ghoul2[ent->damage].mSlist.size() > static_cast<unsigned>(ent->aimDebounceTime) &&
		hitEnt->ghoul2[ent->damage].mSlist[ent->aimDebounceTime].surface != -1 &&
		hitEnt->ghoul2[ent->damage].mSlist[ent->aimDebounceTime].offFlags == G2SURFACEFLAG_GENERATED)
	{
		// remove the bolt
		gi.G2API_RemoveBolt(&hitEnt->ghoul2[ent->damage], ent->attackDebounceTime);
		// now remove a surface if there is one
		if (ent->aimDebounceTime != -1)
		{
			gi.G2API_RemoveSurface(&hitEnt->ghoul2[ent->damage], ent->aimDebounceTime);
		}
	}
	// we are done with this entity.
	G_FreeEntity(ent);
}

void G_SetBoltSurfaceRemoval(const int entNum, const int modelIndex, const int boltIndex, const int surfaceIndex,
	const float duration)
{
	constexpr vec3_t snapped = { 0, 0, 0 };

	gentity_t* e = G_Spawn();

	e->classname = "BoltRemoval";
	e->cantHitEnemyCounter = entNum;
	e->damage = modelIndex;
	e->attackDebounceTime = boltIndex;
	e->aimDebounceTime = surfaceIndex;

	G_SetOrigin(e, snapped);

	// find cluster for PVS
	gi.linkentity(e);

	e->nextthink = level.time + duration;
	e->e_ThinkFunc = thinkF_removeBoltSurface;
}
#else
void TextWrapCenterPrint(char orgtext[CENTERPRINT_MAXSTRING], char output[CENTERPRINT_MAXSTRING])
{
	//this function auto text wraps a centersay message so that it will display correctly on clients that aren't
	//running sje.  Clients running sje do this text wrapping on the client side.
	//scan thru print text and add new lines where needed.
	int orgIndex = 0, outputIndex = 0, charCounter = 0;

	for (orgIndex = 0, outputIndex = 0, charCounter = 0;
		orgIndex < CENTERPRINT_MAXSTRING && outputIndex < CENTERPRINT_MAXSTRING;
		orgIndex++, charCounter++, outputIndex++)
	{
		if (orgtext[orgIndex] == '\n')
		{
			//manual newline, reset charCounter
			charCounter = -1;
		}

		if (charCounter == 50)
		{
			//this line is too long for the basejka client, add a line break.
			if (!BG_IsWhiteSpace(orgtext[orgIndex]) && !BG_IsWhiteSpace(orgtext[orgIndex - 1]))
			{
				//we might have cut a word off, attempt to find a spot where we won't cut words off at.
				const int savedOrgIndex = orgIndex;
				const int savedOutputIndex = outputIndex;

				for (; orgIndex >= 0; orgIndex--, outputIndex--)
				{
					if (BG_IsWhiteSpace(orgtext[orgIndex]))
					{
						//this location is whitespace, line break from this position
						//advance the orgIndex back to the first letter of the word that we're going to
						//wrap to the next line.
						orgIndex++;
						break;
					}
				}
				if (orgIndex < 0)
				{
					//couldn't find a break in the text, just go ahead and cut off the word mid-word.
					orgIndex = savedOrgIndex;
					outputIndex = savedOutputIndex;
				}
			}

			//add line break at proper position.
			output[outputIndex] = '\n';

			//reset charCounter, set to -1 to account for autoincrement
			charCounter = -1;

			//decrement orgtext index so we'll try to recopy this char on the next pass.
			orgIndex--;
			continue;
		}

		//line isn't too long yet, just straight copy this char to the output.
		output[outputIndex] = orgtext[orgIndex];

		if (output[outputIndex] == '\0')
		{
			//we're done
			return;
		}
	}
}

gentity_t* ViewTarget(const gentity_t* ent, const int length, vec3_t* target, cplane_t* plane)
{
	trace_t tr = { 0 };
	vec3_t traceVec = { 0 };

	AngleVectors(ent->client->ps.viewangles, traceVec, 0, 0);
	traceVec[0] = ent->client->renderInfo.eyePoint[0] + traceVec[0] * length;
	traceVec[1] = ent->client->renderInfo.eyePoint[1] + traceVec[1] * length;
	traceVec[2] = ent->client->renderInfo.eyePoint[2] + traceVec[2] * length;

	trap->Trace(&tr, ent->client->renderInfo.eyePoint, vec3_origin, vec3_origin, traceVec, ent->s.number,
		CONTENTS_SOLID | CONTENTS_TERRAIN | CONTENTS_BODY, qfalse, 0, 0);
	if (tr.fraction >= 1.0f)
	{
		//in a rare case, we could validly aim at vec3_origin, but we can never aim at ourself.
		if (target)
			VectorCopy(ent->r.currentOrigin, *target);
		return NULL;
	}
	if (plane)
		memcpy(plane, &tr.plane, sizeof tr.plane);

	if (target)
		VectorCopy(tr.endpos, *target);

	if (tr.entityNum >= ENTITYNUM_MAX_NORMAL)
		return NULL;
	return &g_entities[tr.entityNum];
}

// As SP's crosshair (cg_draw.cpp CG_ScanForCrosshairEntity sets g_crosshairEntNum, which MP never set): is a player
// looking at entity entNum - from his eyes along his view, up to 4096 units, through glass, onto bodies and items. SP
// has one player; here any player in the game counts (not a spectator, the dead or a downed one). For the scripts'
// "forced march": an NPC who walks only while he is aimed at (the warden on artus_detention, AI_Default.c NPC_BSDefault).
qboolean G_PlayerAimsAt(const int entNum)
{
	for (int i = 0; i < level.maxclients && i < MAX_CLIENTS; i++)
	{
		const gentity_t* ent = &g_entities[i];
		trace_t tr;
		vec3_t start, fwd, end;

		if (!ent->inuse || !ent->client || ent->client->pers.connected != CON_CONNECTED
			|| ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->health <= 0 || G_MissionIsDowned(i))
		{
			continue;
		}
		VectorCopy(ent->client->ps.origin, start);
		start[2] += ent->client->ps.viewheight;
		AngleVectors(ent->client->ps.viewangles, fwd, NULL, NULL);
		VectorMA(start, 4096.0f, fwd, end);
		trap->Trace(&tr, start, vec3_origin, vec3_origin, end, i,
			MASK_OPAQUE | CONTENTS_TERRAIN | CONTENTS_SHOTCLIP | CONTENTS_BODY | CONTENTS_ITEM, qfalse, 0, 0);
		if (!tr.startsolid && !tr.allsolid && tr.entityNum == entNum)
		{
			return qtrue;
		}
	}
	return qfalse;
}
#endif

/*
Ghoul2 Insert End
*/
