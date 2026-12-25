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
#include "cgame/cgi_names.h"

// cg_ents.c -- present snapshot entities, happens every single frame

#ifdef SP_GAME
#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"
#include "q_profile.h"
#include "game/g_functions.h"
#else
#include "cgame/cg_local.h"
/*
Ghoul2 Insert Start
*/
#include "qcommon/q_shared.h"
#endif
#include "ghoul2/G2.h"
#ifdef SP_GAME
#include "cgame/FxScheduler.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#else
#include <qcommon\q_platform.h>
#endif
#include <qcommon\q_math.h>
#ifdef SP_GAME
#include <g_shared.h>
#include <string.h>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include "cgame/cg_camera.h"
#include "cgame/cg_local.h"
#include "cgame/FxUtil.h"
#include <anims.h>
#include <bg_public.h>
#include <ghoul2_shared.h>
#include <g_local.h>
#include <g_public.h>
#include <teams.h>
#include <weapons.h>
#include <qcommon\q_shared.h>
#include <rd-common\mdx_format.h>
#endif
#include <rd-common\tr_types.h>
#ifdef SP_GAME
#include <qcommon\q_platform.h>
#else
#include <game\bg_public.h>
#include <assert.h>
#include <qcommon\qfiles.h>
#include <game\anims.h>
#endif
#include <qcommon\q_string.h>

#ifdef SP_GAME
extern void CG_AddSaberBlade(const centity_t* cent, centity_t* scent, int renderfx, int modelIndex,
	vec3_t origin, vec3_t angles);
extern void CG_CheckSaberInWater(const centity_t* cent,
	const centity_t* scent,
	const int saberNum,
	const int modelIndex,
	vec3_t origin,
	vec3_t angles);
extern void CG_ForcePushBlur(const vec3_t org, qboolean dark_side = qfalse);
extern void CG_AddForceSightShell(refEntity_t* ent, const centity_t* cent);
extern qboolean CG_PlayerCanSeeCent(const centity_t* cent);

constexpr auto FX_SIZE_LINEAR2 = 0x00000100;
#else
#include <game\teams.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <game\bg_weapons.h>
/*
Ghoul2 Insert end
*/

extern qboolean CG_InFighter(void);
static void CG_Missile(centity_t* cent);
#define	FX_SIZE_LINEAR1		0x00000100
static vec3_t BLUER = { 0.0f, 0.0f, 1.0f };
#endif

/*
======================
CG_PositionEntityOnTag

Modifies the entities position and axis by the given
tag location
======================
*/
void CG_PositionEntityOnTag(refEntity_t* entity, const refEntity_t* parent,
	const qhandle_t parent_model, const char* tag_name)
{
	orientation_t lerped = SHR_ZERO;

	// lerp the tag
#ifdef SP_GAME
	cgi_R_LerpTag(&lerped, parent_model, parent->oldframe, parent->frame,
		1.0f - parent->backlerp, tag_name);
#else
	trap->R_LerpTag(&lerped, parent_model, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tag_name);
#endif

	// FIXME: allow origin offsets along tag?
	VectorCopy(parent->origin, entity->origin);
	for (int i = 0; i < 3; i++)
	{
		VectorMA(entity->origin, lerped.origin[i], parent->axis[i], entity->origin);
	}

	// had to cast away the const to avoid compiler problems...
#ifdef SP_GAME
	MatrixMultiply(lerped.axis, const_cast<refEntity_t*>(parent)->axis, entity->axis);
	entity->backlerp = parent->backlerp;
}

/*
======================
CG_PositionRotatedEntityOnTag

Modifies the entities position and axis by the given
tag location
======================
*/
void CG_PositionRotatedEntityOnTag(refEntity_t* entity, const refEntity_t* parent,
	const qhandle_t parent_model, const char* tag_name, orientation_t* tag_orient)
{
	int i = 0;
	orientation_t lerped = {};
	vec3_t tempAxis[3] = {};

	// lerp the tag
	cgi_R_LerpTag(&lerped, parent_model, parent->oldframe, parent->frame,
		1.0f - parent->backlerp, tag_name);

	if (tag_orient)
	{
		VectorCopy(lerped.origin, tag_orient->origin);
		for (i = 0; i < 3; i++)
		{
			VectorCopy(lerped.axis[i], tag_orient->axis[i]);
		}
	}
#else
	MatrixMultiply(lerped.axis, ((refEntity_t*)parent)->axis, entity->axis);
	entity->backlerp = parent->backlerp;
}

/*
======================
CG_PositionRotatedEntityOnTag

Modifies the entities position and axis by the given
tag location
======================
*/
void CG_PositionRotatedEntityOnTag(refEntity_t* entity, const refEntity_t* parent,
	const qhandle_t parent_model, const char* tag_name)
{
	orientation_t lerped = { 0 };
	matrix3_t tempAxis = { 0 };

	//AxisClear( entity->axis );
	// lerp the tag
	trap->R_LerpTag(&lerped, parent_model, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tag_name);
#endif

	// FIXME: allow origin offsets along tag?
	VectorCopy(parent->origin, entity->origin);
#ifdef SP_GAME
	for (i = 0; i < 3; i++)
	{
#else
	for (int i = 0; i < 3; i++)
	{
#endif
		VectorMA(entity->origin, lerped.origin[i], parent->axis[i], entity->origin);
	}

	// had to cast away the const to avoid compiler problems...
	MatrixMultiply(entity->axis, lerped.axis, tempAxis);
#ifdef SP_GAME
	MatrixMultiply(tempAxis, const_cast<refEntity_t*>(parent)->axis, entity->axis);
}

/*
==========================================================================

FUNCTIONS CALLED EACH FRAME

==========================================================================
*/

/*
======================
CG_SetEntitySoundPosition

Also called by event processing code
======================
*/
vec3_t* CG_SetEntitySoundPosition(const centity_t* cent)
{
	static vec3_t v3_return;
#else
	MatrixMultiply(tempAxis, ((refEntity_t*)parent)->axis, entity->axis);
}

/*
==========================================================================

FUNCTIONS CALLED EACH FRAME

==========================================================================
*/

//only need to use the CG_S_ system when you want a looping sound that isn't going to add itself
//via trap each frame. Such as ones generated by events.
/*
======================
CG_SetEntitySoundPosition

Also called by event processing code
======================
*/
void CG_SetEntitySoundPosition(const centity_t* cent)
{
#endif
	if (cent->currentState.solid == SOLID_BMODEL)
	{
		vec3_t origin = { 0 };

#ifdef SP_GAME
		const float* v = cgs.inlineModelMidpoints[cent->currentState.modelindex];
#else
		const float* v = cgs.inlineModelMidpoints[cent->currentState.modelIndex];
#endif
		VectorAdd(cent->lerpOrigin, v, origin);
		cgi_S_UpdateEntityPosition(cent->currentState.number, origin);
#ifdef SP_GAME
		VectorCopy(origin, v3_return);
	}
	else
	{
		if (cent->currentState.eType == ET_PLAYER
			&& cent->gent
			&& cent->gent->client
			&& cent->gent->ghoul2.IsValid()
			&& cent->gent->ghoul2[0].animModelIndexOffset) //If it has an animOffset it's a cinematic anim
		{
			//I might be running out of my bounding box, so use my headPoint from the last render frame...?
			//NOTE: if I'm not rendered, will this not update correctly?  Would cent->lerpOrigin be any more updated?
			VectorCopy(cent->gent->client->renderInfo.eyePoint, v3_return);
		}
		else
		{
			//just use my org
			VectorCopy(cent->lerpOrigin, v3_return);
		}
		cgi_S_UpdateEntityPosition(cent->currentState.number, v3_return);
	}

	return &v3_return;
}
#else
	}
	else
	{
		trap->S_UpdateEntityPosition(cent->currentState.number, cent->lerpOrigin);
	}
}

/*
==================
CG_S_AddLoopingSound

Set the current looping sounds on the entity.
==================
*/
void CG_S_AddLoopingSound(const int entityNum, const vec3_t origin, const vec3_t velocity, const sfxHandle_t sfx)
{
	centity_t* cent = &cg_entities[entityNum];
	cgLoopSound_t* cSound = NULL;
	int i = 0;
	qboolean alreadyPlaying = qfalse;

	//first see if we're already looping this sound handle.
	while (i < cent->numLoopingSounds)
	{
		cSound = &cent->loopingSound[i];

		if (cSound->sfx == sfx)
		{
			alreadyPlaying = qtrue;
			break;
		}

		i++;
	}

	if (alreadyPlaying && cSound)
	{
		//if this is the case, just update the properties of the looping sound and return.
		VectorCopy(origin, cSound->origin);
		VectorCopy(velocity, cSound->velocity);
	}
	else if (cent->numLoopingSounds >= MAX_CG_LOOPSOUNDS)
	{
		//Just don't add it then I suppose.
		return;
	}

	//Add a new looping sound.
	cSound = &cent->loopingSound[cent->numLoopingSounds];

	cSound->entityNum = entityNum;
	VectorCopy(origin, cSound->origin);
	VectorCopy(velocity, cSound->velocity);
	cSound->sfx = sfx;

	cent->numLoopingSounds++;
}

/*
==================
CG_S_AddLoopingSound

For now just redirect, might eventually do something different.
==================
*/
void CG_S_AddRealLoopingSound(const int entityNum, const vec3_t origin, const vec3_t velocity, const sfxHandle_t sfx)
{
	CG_S_AddLoopingSound(entityNum, origin, velocity, sfx);
}

/*
==================
CG_S_AddLoopingSound

Clear looping sounds.
==================
*/
void CG_S_StopLoopingSound(const int entityNum, const sfxHandle_t sfx)
{
	centity_t* cent = &cg_entities[entityNum];

	if (sfx == -1)
	{
		//clear all the looping sounds on the entity
		cent->numLoopingSounds = 0;
	}
	else
	{
		//otherwise, clear only the specified looping sound
		int i = 0;

		while (i < cent->numLoopingSounds)
		{
			const cgLoopSound_t* c_sound = &cent->loopingSound[i];

			if (c_sound->sfx == sfx)
			{
				//remove it then
				int x = i + 1;

				while (x < cent->numLoopingSounds)
				{
					memcpy(&cent->loopingSound[x - 1], &cent->loopingSound[x], sizeof cent->loopingSound[x]);
					x++;
				}
				cent->numLoopingSounds--;
			}

			i++;
		}
	}
	//trap->S_StopLoopingSound(entityNum);
}

/*
==================
CG_S_UpdateLoopingSounds

Update any existing looping sounds on the entity.
==================
*/
void CG_S_UpdateLoopingSounds(const int entityNum)
{
	const centity_t* cent = &cg_entities[entityNum];
	vec3_t lerp_org = { 0 };
	int i = 0;

	if (!cent->numLoopingSounds)
	{
		return;
	}

	if (cent->currentState.eType == ET_MOVER)
	{
		const float* v = cgs.inlineModelMidpoints[cent->currentState.modelIndex];
		VectorAdd(cent->lerpOrigin, v, lerp_org);
	}
	else
	{
		VectorCopy(cent->lerpOrigin, lerp_org);
	}

	if (cent->currentState.eFlags & EF_SOUNDTRACKER
		&& (!cg.snap || cent->currentState.trickedentindex != cg.snap->ps.clientNum))
	{
		//keep sound for this entity updated in accordance with its attached entity at all times
		//entity out of range
		if (!cg_entities[cent->currentState.trickedentindex].currentValid)
			return;

		VectorCopy(cg_entities[cent->currentState.trickedentindex].lerpOrigin, lerp_org);
	}

	while (i < cent->numLoopingSounds)
	{
		const cgLoopSound_t* cSound = &cent->loopingSound[i];

		//trap->S_AddLoopingSound(entityNum, cSound->origin, cSound->velocity, cSound->sfx);
		//I guess just keep using lerpOrigin for now,
		trap->S_AddLoopingSound(entityNum, lerp_org, cSound->velocity, cSound->sfx);
		i++;
	}
}

/*
==================
CG_EntityEffects

Add continuous entity effects, like local entity emission and lighting
==================
*/
extern qboolean InBriefing;
extern qboolean InCinematic;
#endif

/*
==================
CG_TripMineBeamSound

The hum of a trip mine's beam. It comes from the point of the beam nearest to the listener, so it is heard all along the
beam and not only at the mine. The engine's loop sounds carry about 1500 units: the distance counts three times here, so
that this one is loud next to the beam and gone some 500 units from it.
==================
*/
#define TRIP_BEAM_SOUND_RANGE	500.0f
#define TRIP_BEAM_SOUND_FALLOFF	3.0f

static void CG_TripMineBeamSound(const int entityNum, const vec3_t start, const vec3_t end)
{
	vec3_t beam, to_view, org;

	if (!cgs.media.tripMineBeamSound)
	{
		return;
	}

	VectorSubtract(end, start, beam);
	VectorSubtract(cg.refdef.vieworg, start, to_view);

	const float len_sq = DotProduct(beam, beam);
	float frac = len_sq > 0.0f ? DotProduct(to_view, beam) / len_sq : 0.0f;

	if (frac < 0.0f)
	{
		frac = 0.0f;
	}
	else if (frac > 1.0f)
	{
		frac = 1.0f;
	}

	VectorMA(start, frac, beam, org);
	VectorSubtract(org, cg.refdef.vieworg, org);

	if (DotProduct(org, org) > TRIP_BEAM_SOUND_RANGE * TRIP_BEAM_SOUND_RANGE)
	{
		return;
	}

	VectorMA(cg.refdef.vieworg, TRIP_BEAM_SOUND_FALLOFF, org, org);
	cgi_S_AddLoopingSound(entityNum, org, vec3_origin, cgs.media.tripMineBeamSound);
}

/*
==================
CG_EntityEffects

Add continuous entity effects, like local entity emission and lighting
==================
*/
static void CG_EntityEffects(const centity_t* cent)
{
#ifdef SP_GAME
	// update sound origins
	vec3_t v3_origin = {};
	VectorCopy(*CG_SetEntitySoundPosition(cent), v3_origin);

	// add loop sound
	if (cent->currentState.loopSound)
	{
		soundChannel_t chan = CHAN_AUTO;

		const gentity_t* ent = cent->gent;

		if (ent->s.eFlags & EF_LESS_ATTEN)
		{
			chan = CHAN_LESS_ATTEN;
		}

		const sfxHandle_t sfx = cent->currentState.eType == ET_MOVER
			? cent->currentState.loopSound
			: cgs.sound_precache[cent->currentState.loopSound];

		// Only play sound if being drawn.
		if (!(ent->s.eFlags & EF_NODRAW))
		{
			cgi_S_AddLoopingSound(cent->currentState.number, v3_origin/*cent->lerpOrigin*/, vec3_origin, sfx, chan);
		}
	}

	// constant light glow
	if (cent->currentState.constantLight
		&& cent->currentState.eType != ET_PLAYER
		//&& cent->currentState.eType != ET_BODY
		//&& cent->currentState.eType != ET_NPC
		&& cent->currentState.eType != ET_INVISIBLE
		//&& cent->currentState.eType != ET_GENERAL
		//&& cent->currentState.eType != ET_ITEM
		//&& cent->currentState.eType != ET_MISSILE
		////&& cent->currentState.eType != ET_SPECIAL
		////&& cent->currentState.eType != ET_HOLOCRON
		//&& cent->currentState.eType != ET_MOVER
		//&& cent->currentState.eType != ET_BEAM
		////&& cent->currentState.eType != ET_TEAM
		//&& cent->currentState.eType != ET_TERRAIN
		////&& cent->currentState.eType != ET_FX
		)
	{
#else
	if (!cent) return;

	// update sound origins
	CG_SetEntitySoundPosition(cent);

	// add loop sound
	if (cent->currentState.loopSound || cent->currentState.loopIsSoundset && cent->currentState.number >= MAX_CLIENTS
		&& cent->currentState.loopSound < MAX_SOUNDS && !InCinematic && !InBriefing)
	{
		sfxHandle_t realSoundIndex = -1;

		if (cent->currentState.loopIsSoundset && cent->currentState.number >= MAX_CLIENTS)
		{
			//If this is so, then first get our soundset from the index, and loopSound actually contains which part of the set to

			const char* sound_set = CG_ConfigString(CS_AMBIENT_SET + cent->currentState.soundSetIndex);

			if (sound_set && sound_set[0])
			{
				realSoundIndex = trap->AS_GetBModelSound(sound_set, cent->currentState.loopSound);
			}
		}
		else
		{
			realSoundIndex = cgs.gameSounds[cent->currentState.loopSound];
		}

		//rww - doors and things with looping sounds have a crazy origin (being brush models and all)
		if (realSoundIndex != -1)
		{
			if (cent->currentState.solid == SOLID_BMODEL)
			{
				vec3_t origin = { 0 };

				const float* v = cgs.inlineModelMidpoints[cent->currentState.modelIndex];
				VectorAdd(cent->lerpOrigin, v, origin);
				trap->S_AddLoopingSound(cent->currentState.number, origin, vec3_origin,
					realSoundIndex);
			}
			else if (cent->currentState.eType != ET_SPEAKER)
			{
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, realSoundIndex);
			}
			else
			{
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, realSoundIndex);
			}
		}
	}

	// constant light glow
	if (cent->currentState.constantLight
		&& cent->currentState.eType != ET_PLAYER
		&& cent->currentState.eType != ET_BODY
		&& cent->currentState.eType != ET_NPC
		&& cent->currentState.eType != ET_INVISIBLE
		/*&& cent->currentState.eType != ET_GENERAL
		&& cent->currentState.eType != ET_ITEM
		&& cent->currentState.eType != ET_MISSILE
		&& cent->currentState.eType != ET_SPECIAL
		&& cent->currentState.eType != ET_HOLOCRON
		&& cent->currentState.eType != ET_MOVER
		&& cent->currentState.eType != ET_BEAM
		&& cent->currentState.eType != ET_TEAM
		&& cent->currentState.eType != ET_TERRAIN
		&& cent->currentState.eType != ET_FX*/
		)
	{
#endif
		const int cl = cent->currentState.constantLight;
		const float r = (float)(cl & 0xFF) / 255.0;
		const float g = (float)(cl >> 8 & 0xFF) / 255.0;
		const float b = (float)(cl >> 16 & 0xFF) / 255.0;
		const float i = (float)(cl >> 24 & 0xFF) * 4.0;
		cgi_R_AddLightToScene(cent->lerpOrigin, i, r, g, b);
	}
}

#ifdef SP_GAME
static void CG_AddRefEntWithTransportEffect(const centity_t* cent, refEntity_t* ent)
{
	// We are a normal thing....
	cgi_R_AddRefEntityToScene(ent);

	if (ent->renderfx & RF_PULSATE && cent->gent->owner && cent->gent->owner->health &&
		!cent->gent->owner->s.number && cent->gent->owner->client && //only for player
		cent->gent->owner->client->ps.saberEntityState == SES_RETURNING &&
		cent->currentState.saberActive == qfalse)
	{
		ent->customShader = cgi_R_RegisterShader("gfx/effects/solidWhite_cull");
		ent->renderfx = RF_RGB_TINT;
		const float wv = sin(cg.time * 0.003f) * 0.08f + 0.1f;
		ent->shaderRGBA[0] = wv * 255;
		ent->shaderRGBA[1] = wv * 255;
		ent->shaderRGBA[2] = wv * 0;
		cgi_R_AddRefEntityToScene(ent);

		for (int i = -4; i < 10; i += 1)
		{
			vec3_t org = {};
			VectorMA(ent->origin, -i, ent->axis[2], org);

			FX_AddSprite(org, nullptr, nullptr, 5.5f, wv, wv, 0.0f, 0.0f, 1.0f, cgs.media.yellowDroppedSaberShader,
				0x08000000);
		}
		if (cent->gent->owner->s.weapon == WP_SABER)
		{
			//he's still controlling me
			FX_AddSprite(cent->gent->owner->client->renderInfo.handRPoint, nullptr, nullptr, 8.0f, wv, wv, 0.0f, 0.0f,
				1.0f, cgs.media.yellowDroppedSaberShader, 0x08000000);
#else
static localEntity_t* FX_AddOrientedLine(vec3_t start, vec3_t end, vec3_t normal, const float st_scale, const float scale,
	const float dscale, const float startalpha, const float endalpha,
	const float kill_time,
	const qhandle_t shader)
{
	localEntity_t* le = NULL;

#ifdef _DEBUG
	if (!shader)
	{
		Com_Printf("FX_AddLine: NULL shader\n");
	}
#endif

	le = CG_AllocLocalEntity();
	le->leType = LE_OLINE;

	le->startTime = cg.time;
	le->endTime = le->startTime + kill_time;
	le->data.line.width = scale;
	le->data.line.dwidth = dscale;

	le->alpha = startalpha;
	le->dalpha = endalpha - startalpha;

	le->refEntity.data.line.stscale = st_scale;
	le->refEntity.data.line.width = scale;

	le->refEntity.customShader = shader;

	// set origin
	VectorCopy(start, le->refEntity.origin);
	VectorCopy(end, le->refEntity.oldorigin);

	AxisClear(le->refEntity.axis);
	VectorCopy(normal, le->refEntity.axis[0]);
	RotateAroundDirection(le->refEntity.axis, 0); // le->refEntity.data.sprite.rotation );	This is roll in quad land

	le->refEntity.shaderRGBA[0] = 0xff;
	le->refEntity.shaderRGBA[1] = 0xff;
	le->refEntity.shaderRGBA[2] = 0xff;
	le->refEntity.shaderRGBA[3] = 0xff;

	le->color[0] = 1.0;
	le->color[1] = 1.0;
	le->color[2] = 1.0;
	le->color[3] = 1.0;
	le->lifeRate = 1.0 / ((double)le->endTime - le->startTime);

	return le;
}

static void FX_DrawPortableShield(const centity_t* cent)
{
	//rww - this code differs a bit from the draw code in EF, I don't know why I had to do
	//it this way yet it worked in EF the other way.

	vec3_t start = { 0 }, end = { 0 }, normal = { 0 };
	qhandle_t shader = 0;

	if (cl_paused.integer)
	{
		//rww - fix to keep from rendering repeatedly while HUD menu is up
		return;
	}

	if (cent->currentState.eFlags & EF_NODRAW)
	{
		return;
	}

	// decode the data stored in time2
	const int xaxis = cent->currentState.time2 >> 24 & 1;
	const int height = cent->currentState.time2 >> 16 & 255;
	const int pos_width = cent->currentState.time2 >> 8 & 255;
	const int neg_width = cent->currentState.time2 & 255;

	const int team = cent->currentState.otherentityNum2;

	VectorClear(normal);

	VectorCopy(cent->lerpOrigin, start);
	VectorCopy(cent->lerpOrigin, end);

	if (xaxis) // drawing along x-axis
	{
		start[0] -= neg_width;
		end[0] += pos_width;
	}
	else
	{
		start[1] -= neg_width;
		end[1] += pos_width;
	}

	normal[0] = 1;
	normal[1] = 1;

	start[2] += height / 2.0f;
	end[2] += height / 2.0f;

	if (team == TEAM_RED)
	{
		if (cent->currentState.trickedentindex)
		{
			shader = trap->R_RegisterShader("gfx/misc/red_dmgshield");
		}
		else
		{
			shader = trap->R_RegisterShader("gfx/misc/red_portashield");
		}
	}
	else
	{
		if (cent->currentState.trickedentindex)
		{
			shader = trap->R_RegisterShader("gfx/misc/blue_dmgshield");
		}
		else
		{
			shader = trap->R_RegisterShader("gfx/misc/blue_portashield");
		}
	}

	FX_AddOrientedLine(start, end, normal, 1.0f, height, 0.0f, 1.0f, 1.0f, 50.0, shader);
}

/*
==================
CG_Special
==================
*/
static void CG_Special(const centity_t* cent)
{
	const entityState_t* s1 = &cent->currentState;

	if (!s1)
	{
		return;
	}

	// if set to invisible, skip
	if (!s1->modelIndex)
	{
		return;
	}

	if (s1->modelIndex == HI_SHIELD)
	{
		// The portable shield should go through a different rendering function.
		if (!cg.snap->ps.duelInProgress ||
			s1->otherEntityNum == cg.snap->ps.clientNum ||
			s1->otherEntityNum == cg.snap->ps.duelIndex)
		{
			FX_DrawPortableShield(cent);
#endif
		}
	}
}

/*
Ghoul2 Insert Start
*/

// Copy the ghoul2 data into the ref ent correctly
void CG_SetGhoul2Info(refEntity_t* ent, const centity_t* cent)
{
#ifdef SP_GAME
	ent->ghoul2 = &cent->gent->ghoul2;
	VectorCopy(cent->currentState.modelScale, ent->modelScale);
	ent->radius = cent->currentState.radius;
#else
	ent->ghoul2 = cent->ghoul2;
	VectorCopy(cent->modelScale, ent->modelScale);
	ent->radius = cent->radius;
#endif
	VectorCopy(cent->lerpAngles, ent->angles);
}

#ifdef SP_GAME
// write in the axis and stuff
static void G2_BoltToGhoul2Model(const centity_t* cent, refEntity_t* ent)
{
	// extract the wraith ID from the bolt info
	int model_num = cent->currentState.boltInfo >> MODEL_SHIFT;
	model_num &= MODEL_AND;
	int bolt_num = cent->currentState.boltInfo >> BOLT_SHIFT;
	bolt_num &= BOLT_AND;
	int entNum = cent->currentState.boltInfo >> ENTITY_SHIFT;
	entNum &= ENTITY_AND;

	mdxaBone_t boltMatrix = {};

	// go away and get me the bolt position for this frame please
	gi.G2API_GetBoltMatrix(cent->gent->ghoul2, model_num, bolt_num, &boltMatrix, cg_entities[entNum].currentState.angles,
		cg_entities[entNum].currentState.origin, cg.time, cgs.model_draw,
		cent->currentState.modelScale);
#else
// create 8 new points on screen around a model so we can see it's bounding box
void CG_CreateBBRefEnts(entityState_t* s1, vec3_t origin)
{
	//wtf
}

// write in the axis and stuff
static void G2_BoltToGhoul2Model(centity_t* cent, refEntity_t* ent)
{
	// extract the wraith ID from the bolt info
	int model_num = cent->boltInfo >> MODEL_SHIFT;
	int bolt_num = cent->boltInfo >> BOLT_SHIFT;
	int entNum = cent->boltInfo >> ENTITY_SHIFT;
	mdxaBone_t boltMatrix = { 0 };

	model_num &= MODEL_AND;
	bolt_num &= BOLT_AND;
	entNum &= ENTITY_AND;

	//NOTENOTE I put this here because the cgs.game_models array no longer gets initialized.
	assert(0);

	// go away and get me the bolt position for this frame please
	trap->G2API_GetBoltMatrix(cent->ghoul2, model_num, bolt_num, &boltMatrix, cg_entities[entNum].currentState.angles,
		cg_entities[entNum].currentState.origin, cg.time, cgs.game_models, cent->modelScale);
#endif

	// set up the axis and origin we need for the actual effect spawning
	ent->origin[0] = boltMatrix.matrix[0][3];
	ent->origin[1] = boltMatrix.matrix[1][3];
	ent->origin[2] = boltMatrix.matrix[2][3];

	ent->axis[0][0] = boltMatrix.matrix[0][0];
	ent->axis[0][1] = boltMatrix.matrix[1][0];
	ent->axis[0][2] = boltMatrix.matrix[2][0];

	ent->axis[1][0] = boltMatrix.matrix[0][1];
	ent->axis[1][1] = boltMatrix.matrix[1][1];
	ent->axis[1][2] = boltMatrix.matrix[2][1];

	ent->axis[2][0] = boltMatrix.matrix[0][2];
	ent->axis[2][1] = boltMatrix.matrix[1][2];
	ent->axis[2][2] = boltMatrix.matrix[2][2];
}

void ScaleModelAxis(refEntity_t* ent)

{
	// scale the model should we need to
	if (ent->modelScale[0] && ent->modelScale[0] != 1.0f)
	{
		VectorScale(ent->axis[0], ent->modelScale[0], ent->axis[0]);
		ent->nonNormalizedAxes = qtrue;
	}
	if (ent->modelScale[1] && ent->modelScale[1] != 1.0f)
	{
		VectorScale(ent->axis[1], ent->modelScale[1], ent->axis[1]);
		ent->nonNormalizedAxes = qtrue;
	}
	if (ent->modelScale[2] && ent->modelScale[2] != 1.0f)
	{
		VectorScale(ent->axis[2], ent->modelScale[2], ent->axis[2]);
		ent->nonNormalizedAxes = qtrue;
	}
}

#ifndef SP_GAME
/*
Ghoul2 Insert End
*/

char* forceHolocronModels[NUM_FORCE_POWERS] = { // the ported SP powers (FP_STASIS ..) have no holocron model: NULL
	"models/map_objects/mp/lt_heal.md3", //FP_HEAL,
	"models/map_objects/mp/force_jump.md3", //FP_LEVITATION,
	"models/map_objects/mp/force_speed.md3", //FP_SPEED,
	"models/map_objects/mp/force_push.md3", //FP_PUSH,
	"models/map_objects/mp/force_pull.md3", //FP_PULL,
	"models/map_objects/mp/lt_telepathy.md3", //FP_TELEPATHY,
	"models/map_objects/mp/dk_grip.md3", //FP_GRIP,
	"models/map_objects/mp/dk_lightning.md3", //FP_LIGHTNING,
	"models/map_objects/mp/dk_rage.md3", //FP_RAGE,
	"models/map_objects/mp/lt_protect.md3", //FP_PROTECT,
	"models/map_objects/mp/lt_absorb.md3", //FP_ABSORB,
	"models/map_objects/mp/lt_healother.md3", //FP_TEAM_HEAL,
	"models/map_objects/mp/dk_powerother.md3", //FP_TEAM_FORCE,
	"models/map_objects/mp/dk_drain.md3", //FP_DRAIN,
	"models/map_objects/mp/force_sight.md3", //FP_SEE,
	"models/map_objects/mp/saber_attack.md3", //FP_SABER_OFFENSE,
	"models/map_objects/mp/saber_defend.md3", //FP_SABER_DEFENSE,
	"models/map_objects/mp/saber_throw.md3" //FP_SABERTHROW
};

void CG_Disintegration(centity_t* cent, refEntity_t* ent)
{
	vec3_t temp_ang = { 0 }, hit_loc = { 0 };

	VectorCopy(cent->currentState.origin2, hit_loc);

	VectorSubtract(hit_loc, ent->origin, ent->oldorigin);

	const float temp_length = VectorNormalize(ent->oldorigin);
	vectoangles(ent->oldorigin, temp_ang);
	temp_ang[YAW] -= cent->lerpAngles[YAW];
	AngleVectors(temp_ang, ent->oldorigin, NULL, NULL);
	VectorScale(ent->oldorigin, temp_length, ent->oldorigin);

	ent->endTime = cent->dustTrailTime;

	ent->renderfx |= RF_DISINTEGRATE2;
	ent->customShader = cgs.media.disruptorShader;
	trap->R_AddRefEntityToScene(ent);

	ent->renderfx &= ~RF_DISINTEGRATE2;
	ent->renderfx |= RF_DISINTEGRATE1;
	ent->customShader = 0;
	trap->R_AddRefEntityToScene(ent);

	if (cg.time - ent->endTime < 1000 && timescale.value * timescale.value * Q_flrand(0.0f, 1.0f) > 0.05f)
	{
		vec3_t fx_org = { 0 }, fx_dir = { 0 };
		mdxaBone_t boltMatrix = { 0 };
		const int torso_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "lower_lumbar");

		VectorSet(fx_dir, 0, 1, 0);

		trap->G2API_GetBoltMatrix(cent->ghoul2, 0, torso_bolt, &boltMatrix, cent->lerpAngles, cent->lerpOrigin, cg.time,
			cgs.game_models, cent->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, fx_org);

		VectorMA(fx_org, -18, cg.refdef.viewaxis[0], fx_org);
		fx_org[2] += Q_flrand(-1.0f, 1.0f) * 20;
		trap->FX_PlayEffectID(cgs.effects.mDisruptorDeathSmoke, fx_org, fx_dir, -1, -1, qfalse);

		if (Q_flrand(0.0f, 1.0f) > 0.5f)
		{
			trap->FX_PlayEffectID(cgs.effects.mDisruptorDeathSmoke, fx_org, fx_dir, -1, -1, qfalse);
		}
	}
}

extern int cgSiegeEntityRender;

static qboolean CG_RenderTimeEntBolt(centity_t* cent)
{
	const int clientNum = cent->currentState.boltToPlayer - 1;
	mdxaBone_t matrix = { 0 };
	vec3_t bolt_org = { 0 }, bolt_ang = { 0 };

	if (clientNum >= MAX_CLIENTS || clientNum < 0)
	{
		assert(0);
		return qfalse;
	}

	centity_t* cl = &cg_entities[clientNum];

	if (!cl->ghoul2)
	{
		assert(0);
		return qfalse;
	}

	if (clientNum == cg.predictedPlayerState.clientNum &&
		!cg.renderingThirdPerson)
	{
		//If in first person and you have it then render the thing spinning around on your hud.
		cgSiegeEntityRender = cent->currentState.number; //set it to render at the end of the frame.
		return qfalse;
	}

	const int get_bolt = trap->G2API_AddBolt(cl->ghoul2, 0, "lhand");

	trap->G2API_GetBoltMatrix(cl->ghoul2, 0, get_bolt, &matrix, cl->turAngles, cl->lerpOrigin, cg.time, cgs.game_models,
		cl->modelScale);

	BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, bolt_org);
	BG_GiveMeVectorFromMatrix(&matrix, NEGATIVE_Y, bolt_ang);
	vectoangles(bolt_ang, bolt_ang);
	bolt_ang[PITCH] = bolt_ang[ROLL] = 0;

	VectorCopy(bolt_org, cent->lerpOrigin);
	VectorCopy(bolt_ang, cent->lerpAngles);

	return qtrue;
}
#endif

/*
Ghoul2 Insert End
*/

void CG_AddRadarEnt(const centity_t* cent)
{
#ifdef SP_GAME
	static constexpr size_t num_radar_ents = std::size(cg.radarEntities);
#else
	static const size_t num_radar_ents = ARRAY_LEN(cg.radarEntities);
#endif
	if (cg.radarEntityCount >= num_radar_ents)
	{
#ifndef SP_GAME
#ifdef _DEBUG
		Com_Printf("^3Warning: CG_AddRadarEnt full. (%d max)\n", num_radar_ents);
#endif
#endif
		return;
	}
	cg.radarEntities[cg.radarEntityCount++] = cent->currentState.number;
}

void CG_AddBracketedEnt(const centity_t* cent)
{
#ifdef SP_GAME
	static constexpr size_t num_bracket_ents = std::size(cg.bracketedEntities);
#else
	static const size_t num_bracket_ents = ARRAY_LEN(cg.bracketedEntities);
#endif
	if (cg.bracketedEntityCount >= num_bracket_ents)
	{
#ifndef SP_GAME
#ifdef _DEBUG
		Com_Printf("^3Warning: CG_AddBracketedEnt full. (%d max)\n", num_bracket_ents);
#endif
#endif
		return;
	}
	cg.bracketedEntities[cg.bracketedEntityCount++] = cent->currentState.number;
}

#ifdef SP_GAME
extern qboolean CG_InFighter();

extern qboolean WP_SaberBodyStuckDrawn(gentity_t* saber, vec3_t origin, vec3_t angles); // wp_saber.cpp
extern void G_LimbBodyDrawPose(gentity_t* ent, int draw_time); // g_combat.cpp (g_limbbody.h)
extern void G_SaberSlicePieceRagDoll(gentity_t* piece, const vec3_t angles, const vec3_t origin);

extern qboolean WP_SaberIsStuckInBody(const gentity_t* saber); // wp_saber.cpp

/*
==================
CG_General
==================
*/
static void CG_General(centity_t* cent)
{
	refEntity_t ent = {};
	entityState_t* s1 = nullptr;

	if (cent->currentState.eFlags2 & EF2_RADAROBJECT)
	{
		CG_AddRadarEnt(cent);
	}

	if (cent->currentState.eFlags2 & EF2_BRACKET_ENTITY)
	{
		if (CG_InFighter())
		{
			//only bracken when in a fighter
			CG_AddBracketedEnt(cent);
		}
	}

	s1 = &cent->currentState;
	/*
	Ghoul2 Insert Start
	*/

	// if set to invisible, skip
	if (!s1->modelindex && !cent->gent->ghoul2.IsValid())
	{
		return;
	}
	/*
	Ghoul2 Insert End
	*/

	if (s1->eFlags & EF_NODRAW)
	{
		// If you don't like it doing NODRAW, then don't set the flag
		return;
	}

	if (cent->gent && cent->gent->activator)
	{
		// DH 2026-12-02: a thrown saber that is stuck in a body is drawn by the body's bones of this frame (the game moves
		// the saber's entity in its own frames only)
		WP_SaberBodyStuckDrawn(cent->gent, cent->lerpOrigin, cent->lerpAngles);
	}

	memset(&ent, 0, sizeof ent);

	// set frame

	if (cent->currentState.eFlags & EF_DISABLE_SHADER_ANIM)
	{
		// by setting the shader time to the current time, we can force an animating shader to not animate
		ent.shaderTime = cg.time * 0.001f;
	}

	if (s1->eFlags & EF_SHADER_ANIM)
	{
		// Deliberately setting it up so that shader anim will completely override any kind of model animation frame setting.
		ent.renderfx |= RF_SETANIMINDEX;
		ent.skinNum = s1->frame;
	}
	else if (s1->eFlags & EF_ANIM_ONCE)
	{
		ent.frame = cent->gent->s.frame;
		ent.renderfx |= RF_CAP_FRAMES;
	}
	else if (s1->eFlags & EF_ANIM_ALLFAST)
	{
		ent.frame = cg.time / 100;
		ent.renderfx |= RF_WRAP_FRAMES;
	}
	else
	{
		ent.frame = s1->frame;
	}
	ent.oldframe = ent.frame;
	ent.backlerp = 0;
	/*
	Ghoul2 Insert Start
	*/
	CG_SetGhoul2Info(&ent, cent);
	/*
	Ghoul2 Insert End
	*/

	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(cent->lerpOrigin, ent.oldorigin);

	ent.hModel = cgs.model_draw[s1->modelindex];

	if (!ent.radius)
	{
		// Set default g2 cull radius.
		ent.radius = 60;
	}

	if (s1->eFlags & EF_AUTO_SIZE && cent->gent)
	{
		cgi_R_ModelBounds(ent.hModel, cent->gent->mins, cent->gent->maxs);
		//Only do this once
		cent->gent->s.eFlags &= ~EF_AUTO_SIZE;
	}

	if (cent->currentState.weapon == WP_STUN_BATON)
	{
		int i = 0;
		orientation_t lerped = {};

		vec3_t start = {};
		vec3_t end = {};
		vec3_t r_hand_pos{};

		centity_t* parent = nullptr;
		mdxaBone_t mat = {};
		int color = 0;
		color = 0x000020;

		// lerp the tag
		cgi_R_LerpTag(&lerped, cg_weapons[WP_STUN_BATON].missileModel, 0, 0, 1.0, "tag_extrem");

		VectorCopy(cent->lerpOrigin, end);
		for (i = 0; i < 3; i++)
		{
			VectorMA(end, lerped.origin[i], cent->currentState.angles, end);
		}

		parent = &cg_entities[cent->currentState.otherEntityNum];
		gi.G2API_GetBoltMatrix(parent->gent->ghoul2, 0, 0, &mat, parent->lerpAngles, parent->lerpOrigin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);

		r_hand_pos[0] = mat.matrix[0][3];
		r_hand_pos[1] = mat.matrix[1][3];
		r_hand_pos[2] = mat.matrix[2][3];

		gi.G2API_GiveMeVectorFromMatrix(mat, ORIGIN, start);
		CG_StunStartpoint(end);
		//GOING OUT
	}

	if (cent->currentState.weapon == WP_MELEE)
	{
		int i = 0;
		orientation_t lerped = {};

		vec3_t start = {};
		vec3_t end = {};

		centity_t* parent = nullptr;
		mdxaBone_t mat = {};
		int color = 0;
		color = 0x000020;

		// lerp the tag grapple
		cgi_R_LerpTag(&lerped, cg_weapons[WP_MELEE].missileModel, 0, 0, 1.0, "tag_extrem");

		VectorCopy(cent->lerpOrigin, end);
		for (i = 0; i < 3; i++)
		{
			VectorMA(end, lerped.origin[i], cent->currentState.angles, end);
		}

		parent = &cg_entities[cent->currentState.otherEntityNum];
		gi.G2API_GetBoltMatrix(parent->gent->ghoul2, 0, 0, &mat, parent->lerpAngles, parent->lerpOrigin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(mat, ORIGIN, start);

		vec4_t v4DKGREY2 = { 0.15f, 0.15f, 0.15f };

		FX_AddLine(start, end, 0.5f, 0.0f, 0.5f, v4DKGREY2, v4DKGREY2, 15, cgi_R_RegisterShader("gfx/misc/nav_line"), FX_SIZE_LINEAR2);

		CG_GrappleStartpoint(end);
		//GOING OUT
	}

	// player model
	if (s1->number == cg.snap->ps.clientNum)
	{
		ent.renderfx |= RF_THIRD_PERSON; // only draw from mirrors
	}
	/*
	Ghoul2 Insert Start
	*/
	// are we bolted to a Ghoul2 model?
	if (s1->boltInfo)
	{
		G2_BoltToGhoul2Model(cent, &ent);
	}
	else
	{
		//-------------------------------------------------------
		// Start of chair
		//-------------------------------------------------------
		if (cent->gent && (cent->gent->s.weapon == WP_EMPLACED_GUN || cent->gent->activator && cent->gent->activator->owner &&
			cent->gent->activator->s.eFlags & EF_LOCKED_TO_WEAPON))
		{
			vec3_t temp = {};

			if (cent->gent->health <= 0 && cent->gent->e_ThinkFunc == thinkF_NULL)
			{
				if (!cent->gent->bounceCount)
				{
					//not an EWeb
					ent.customShader = cgi_R_RegisterShader("models/map_objects/imp_mine/turret_chair_dmg");
				}

				VectorSet(temp, 0, 0, 1);

				// add a big scorch mark under the gun
				CG_ImpactMark(cgs.media.scavMarkShader, cent->lerpOrigin, temp,
					0, 1, 1, 1, 1.0f, qfalse, 92, qtrue);
				CG_ImpactMark(cgs.media.scavMarkShader, cent->lerpOrigin, temp,
					90, 1, 1, 1, 1.0f, qfalse, 48, qtrue);
			}
			else
			{
				VectorSet(temp, 0, 0, 1);

				if (!(cent->gent->svFlags & SVF_INACTIVE))
				{
					if (!cent->gent->bounceCount)
					{
						//not an EWeb
						ent.customShader = cgi_R_RegisterShader("models/map_objects/imp_mine/turret_chair_on");
					}
				}

				// shadow under the gun
				CG_ImpactMark(cgs.media.shadowMarkShader, cent->lerpOrigin, temp,
					0, 1, 1, 1, 1.0f, qfalse, 32, qtrue);
			}
		}

		if (cent->gent && cent->gent->activator && cent->gent->activator->owner &&
			cent->gent->activator->s.eFlags & EF_LOCKED_TO_WEAPON &&
			cent->gent->activator->owner->s.number == cent->currentState.number)
			// gun number must be same as current entities number
		{
			centity_t* cc = &cg_entities[cent->gent->activator->s.number];

			const weaponData_t* w_data = nullptr;

			if (cc->currentState.weapon)
			{
				w_data = &weaponData[cc->currentState.weapon];
			}

			if (!(cc->currentState.eFlags & EF_FIRING) && !(cc->currentState.eFlags & EF_ALT_FIRING))
			{
				// not animating..pausing was leaving the barrels in a bad state
				gi.G2API_PauseBoneAnim(&cent->gent->ghoul2[cent->gent->playerModel], "model_root", cg.time);
			}

			// get alternating muzzle end bolts
			int bolt = cent->gent->handRBolt;
			mdxaBone_t boltMatrix = {};

			if (!cc->gent->fxID || bolt == -1)
			{
				bolt = cent->gent->handLBolt;
			}

			if (bolt == -1)
			{
				bolt = 0;
			}
			gi.G2API_GetBoltMatrix(cent->gent->ghoul2, 0, bolt,
				&boltMatrix, cent->lerpAngles, cent->lerpOrigin, cg.time,
				cgs.model_draw, cent->currentState.modelScale);

			// store the muzzle point and direction so that we can fire in the right direction
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, cc->gent->client->renderInfo.muzzlePoint);
			if (cent->gent->bounceCount)
			{
				//EWeb - *sigh* the muzzle tag on this is not aligned like th eone on the emplaced gun... consistency anyone...?
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_X, cc->gent->client->renderInfo.muzzleDir);
			}
			else
			{
				//Emplaced gun
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, POSITIVE_Y, cc->gent->client->renderInfo.muzzleDir);
			}
			cc->gent->client->renderInfo.mPCalcTime = cg.time;

			// HACK: adding in muzzle flashes
			if (cc->muzzleFlashTime > 0 && w_data)
			{
				const char* effect = nullptr;
				cc->muzzleFlashTime = 0;

				// Try and get a default muzzle so we have one to fall back on
				if (w_data->mMuzzleEffect[0])
				{
					effect = &w_data->mMuzzleEffect[0];
				}

				if (cc->currentState.eFlags & EF_ALT_FIRING)
				{
					// We're alt-firing, so see if we need to override with a custom alt-fire effect
					if (w_data->mAltMuzzleEffect[0])
					{
						effect = &w_data->mAltMuzzleEffect[0];
					}
				}

				if (cc->currentState.eFlags & EF_FIRING || cc->currentState.eFlags & EF_ALT_FIRING)
				{
					if (cent->gent->bounceCount)
					{
						//EWeb
						gi.G2API_SetBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->rootBone,
							2, 4, BONE_ANIM_OVERRIDE_FREEZE, 0.6f, cg.time, -1, -1);
					}
					else
					{
						//Emplaced Gun
						gi.G2API_SetBoneAnimIndex(&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->rootBone,
							0, 3, BONE_ANIM_OVERRIDE_FREEZE, 0.6f, cg.time, -1, -1);
					}

					if (effect)
					{
						// We got an effect and we're firing, so let 'er rip.
						theFxScheduler.PlayEffect(effect, cc->gent->client->renderInfo.muzzlePoint,
							cc->gent->client->renderInfo.muzzleDir);
					}
				}
			}

			if (!in_camera && cc->muzzleOverheatTime > 0 && w_data)
			{
				if (!cg.renderingThirdPerson && cg_trueguns.integer)
				{
				}
				else
				{
					const char* effect = nullptr;
					if (w_data->mOverloadMuzzleEffect[0])
					{
						effect = &w_data->mOverloadMuzzleEffect[0];
					}

					if (effect)
					{
						// We got an effect and we're firing, so let 'er rip.
						theFxScheduler.PlayEffect(effect, cc->gent->client->renderInfo.muzzlePoint,
							cc->gent->client->renderInfo.muzzleDir);
					}
					cc->muzzleOverheatTime = 0;
				}
			}

			VectorCopy(cent->gent->s.apos.trBase, cent->lerpAngles);
		}
		//-------------------------------------------------------
		// End of chair
		//-------------------------------------------------------

		AnglesToAxis(cent->lerpAngles, ent.axis);
	}

	//copy modelscale, if any
	VectorCopy(cent->currentState.modelScale, ent.modelScale);
	//apply modelscale, if any
	ScaleModelAxis(&ent);

	if (cent->gent && cent->gent->ghoul2.size())
	{
		//FIXME: use a flag for this, not a strcmp
		if (cent->gent->classname && Q_stricmp("limb", cent->gent->classname) == 0)
		{
			//limb, copy RGB
			ent.shaderRGBA[0] = cent->gent->startRGBA[0];
			ent.shaderRGBA[1] = cent->gent->startRGBA[1];
			ent.shaderRGBA[2] = cent->gent->startRGBA[2];
			// DH 2026-12-02: a part whose joints hang (a trunk's arms and head, an elbow, a knee) - they are drawn between the
			// game's last two states of it, as its place is. (They were turned 20 times a second: in the grip, swung about,
			// its arm and head moved in steps while the part itself moved smoothly.)
			G_LimbBodyDrawPose(cent->gent, cg.time);
		}
		if (s1->weapon == WP_SABER && cent->gent && cent->gent->owner && cent->gent->owner->inuse)
		{
			//flying lightsaber
			//FIXME: better way to tell what it is would be nice
			if (cent->gent->classname && !Q_stricmp("limb", cent->gent->classname))
			{
				//limb, just add blade
				if (cent->gent->owner->client)
				{
					if (cent->gent->owner->client->ps.saber[0].Length() > 0)
					{
						CG_AddSaberBlade(&cg_entities[cent->gent->owner->s.number],
							&cg_entities[cent->gent->s.number], ent.renderfx, cent->gent->weaponModel[0],
							cent->lerpOrigin, cent->lerpAngles);
					}
					else if (cent->gent->owner->client->ps.saberEventFlags & SEF_INWATER)
					{
						CG_CheckSaberInWater(&cg_entities[cent->gent->owner->s.number],
							&cg_entities[cent->gent->s.number], 0, cent->gent->weaponModel[0],
							cent->lerpOrigin, cent->lerpAngles);
					}
				}
			}
			else
			{
				//thrown saber
				//light?  sound?
				if (cent->gent->owner->client && g_entities[cent->currentState.otherEntityNum].client && g_entities[cent
					->currentState.otherEntityNum].client->ps.saber[0].Active() &&
					cent->gent->owner->client->ps.saberEntityState != SES_STUCK &&
					cent->gent->owner->client->ps.saberEntityState != SES_STUCK_BODY)
				{
					//saber is in-flight and active, play a sound on it
					if (cent->gent->owner->client->ps.saberEntityState == SES_RETURNING
						&& cent->gent->owner->client->ps.saber[0].type != SABER_STAR)
					{
						cgi_S_AddLoopingSound(cent->currentState.number,
							cent->lerpOrigin, vec3_origin,
							cgs.sound_precache[g_entities[cent->currentState.clientNum].client->ps.
							saber[0].soundLoop]);
					}
					else
					{
						int spin_sound = 0;
						if (cent->gent->owner->client->ps.saber[0].spinSound
							&& cgs.sound_precache[cent->gent->owner->client->ps.saber[0].spinSound])
						{
							spin_sound = cgs.sound_precache[cent->gent->owner->client->ps.saber[0].spinSound];
						}
						else if (cent->gent->owner->client->ps.saber[0].type == SABER_SITH_SWORD)
						{
							spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspinoff.wav");
						}
						else
						{
							if (cent->gent->owner->client->ps.saber[0].type == SABER_SINGLE
								|| cent->gent->owner->client->ps.saber[0].type == SABER_THIN
								|| cent->gent->owner->client->ps.saber[0].type == SABER_SFX
								|| cent->gent->owner->client->ps.saber[0].type == SABER_CUSTOMSFX
								|| cent->gent->owner->client->ps.saber[0].type == SABER_DUAL_GRIE
								|| cent->gent->owner->client->ps.saber[0].type == SABER_UNSTABLE
								|| cent->gent->owner->client->ps.saber[0].type == SABER_SINGLE_KYLO_REN
								|| cent->gent->owner->client->ps.saber[0].type == SABER_STAFF_UNSTABLE)
							{
								spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspin2.wav");
							}
							else
							{
								spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspin1.wav");
							}
						}
						cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin,
							vec3_origin, spin_sound);
					}
				}
				if (cent->gent->owner->client)
				{
					if (cent->gent->owner->client->ps.saber[0].Length() > 0)
					{
						//only add the blade if it's on
						CG_AddSaberBlade(&cg_entities[cent->gent->owner->s.number],
							&cg_entities[cent->gent->s.number], ent.renderfx, 0,
							cent->lerpOrigin, cent->lerpAngles);
					}
					else if (cent->gent->owner->client->ps.saberEventFlags & SEF_INWATER)
					{
						CG_CheckSaberInWater(&cg_entities[cent->gent->owner->s.number],
							&cg_entities[cent->gent->s.number], 0, 0, cent->lerpOrigin,
							cent->lerpAngles);
					}
				}
				if (cent->gent->owner->health)
				{
					//make sure we can always be seen
					ent.renderfx |= RF_PULSATE;
				}
			}
		}
	}
	else
	{
		if (s1->weapon == WP_SABER && cent->gent && cent->gent->owner)
		{
			//flying lightsaber
			//light?  sound?
			if (cent->gent->owner->client && cent->currentState.saberActive)
			{
				//saber is in-flight and active, play a sound on it
				if (cent->gent->owner->client->ps.saberEntityState == SES_RETURNING
					&& cent->gent->owner->client->ps.saber[0].type != SABER_STAR &&
					cent->gent->owner->client->ps.saberEntityState != SES_STUCK &&
					cent->gent->owner->client->ps.saberEntityState != SES_STUCK_BODY)
				{
					if (cg_weapons[WP_SABER].firingSound)
					{
						cgi_S_AddLoopingSound(cent->currentState.number,
							cent->lerpOrigin, vec3_origin, cg_weapons[WP_SABER].firingSound);
					}
				}
				else
				{
					int spin_sound = 0;
					if (cent->gent->owner->client->ps.saber[0].spinSound
						&& cgs.sound_precache[cent->gent->owner->client->ps.saber[0].spinSound])
					{
						spin_sound = cgs.sound_precache[cent->gent->owner->client->ps.saber[0].spinSound];
					}
					else if (cent->gent->owner->client->ps.saber[0].type == SABER_SITH_SWORD)
					{
						spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspinoff.wav");
					}
					else
					{
						if (cent->gent->owner->client->ps.saber[0].type == SABER_SINGLE
							|| cent->gent->owner->client->ps.saber[0].type == SABER_THIN
							|| cent->gent->owner->client->ps.saber[0].type == SABER_SFX
							|| cent->gent->owner->client->ps.saber[0].type == SABER_CUSTOMSFX
							|| cent->gent->owner->client->ps.saber[0].type == SABER_DUAL_GRIE
							|| cent->gent->owner->client->ps.saber[0].type == SABER_UNSTABLE
							|| cent->gent->owner->client->ps.saber[0].type == SABER_SINGLE_KYLO_REN
							|| cent->gent->owner->client->ps.saber[0].type == SABER_STAFF_UNSTABLE)
						{
							spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspin2.wav");
						}
						else
						{
							spin_sound = cgi_S_RegisterSound("sound/weapons/saber/saberspin1.wav");
						}
					}
					cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, spin_sound);
				}
			}
			CG_AddSaberBlade(&cg_entities[cent->gent->owner->s.number],
				nullptr, ent.renderfx, 0, nullptr, nullptr);

			if (cent->gent->owner->health)
			{
				//make sure we can always be seen
				ent.renderfx |= RF_PULSATE;
			}
		}
	}
	/*
	Ghoul2 Insert End
	*/

	if (cent->gent && cent->gent->forcePushTime > cg.time)
	{
		//FIXME: if I'm a rather large model, this will look kind of stupid...
		CG_ForcePushBlur(cent->lerpOrigin);
	}
	// SJE 2026-12-02: a saber cut piece that has landed ragdolls like a corpse (g_main.cpp G_SaberSlicePieceRagDoll)
	if (cent->gent && cent->gent->alt_fire && cent->gent->count == -1 && cent->gent->saberSliceCount > 0 && ent.ghoul2
		&& cent->gent->classname && !Q_stricmp(cent->gent->classname, "limb"))
	{
		G_SaberSlicePieceRagDoll(cent->gent, cent->lerpAngles, ent.origin);
	}
	if (cent->gent && cent->gent->saberSliceCount > 0 && ent.ghoul2 && !CG_SaberSliceApply(cent->gent, &ent))
	{
		return; // a saber cut piece that can't be placed this frame (would show the whole body)
	}
	CG_AddRefEntWithTransportEffect(cent, &ent);

	if (cent->gent
		&& cent->gent->health <= 0
		&& cent->gent->s.weapon == WP_EMPLACED_GUN
		&& cent->gent->e_ThinkFunc)
	{
		// make the gun pulse red to warn about it exploding
		float val = (1.0f - static_cast<float>(cent->gent->nextthink - cg.time) / 3200.0f) * 0.3f;

		ent.customShader = cgi_R_RegisterShader("gfx/effects/solidWhite");
		ent.shaderRGBA[0] = (sin(cg.time * 0.04f) * val * 0.4f + val) * 255;
		ent.shaderRGBA[1] = ent.shaderRGBA[2] = 0;
		ent.renderfx |= RF_RGB_TINT;
		cgi_R_AddRefEntityToScene(&ent);
	}

	//--------------------------
	if (s1->eFlags & EF_FIRING && cent->gent && cent->gent->inuse)
	{
		//special code for adding the beam to the attached tripwire mine
		vec3_t beam_org = {};
		int handle = 0;
		SEffectTemplate* temp = nullptr;

		VectorMA(ent.origin, 6.6f, ent.axis[0], beam_org); // forward

		// overriding the effect, so give us a copy first
		temp = theFxScheduler.GetEffectCopy(cgs.effects.tripminelaser, &handle);

		if (temp)
		{
			// have a copy, so get the line element out of there
			CPrimitiveTemplate* prim = theFxScheduler.GetPrimitiveCopy(temp, "line1");

			if (prim)
			{
				// we have the primitive, so modify the endpoint
				prim->mOrigin2X.SetRange(cent->gent->pos4[0], cent->gent->pos4[0]);
				prim->mOrigin2Y.SetRange(cent->gent->pos4[1], cent->gent->pos4[1]);
				prim->mOrigin2Z.SetRange(cent->gent->pos4[2], cent->gent->pos4[2]);

				// have a copy, so get the line element out of there
				CPrimitiveTemplate* primitive_template = theFxScheduler.GetPrimitiveCopy(temp, "line2");

				if (primitive_template)
				{
					// we have the primitive, so modify the cent->gent->pos3point
					primitive_template->mOrigin2X.SetRange(cent->gent->pos4[0], cent->gent->pos4[0]);
					primitive_template->mOrigin2Y.SetRange(cent->gent->pos4[1], cent->gent->pos4[1]);
					primitive_template->mOrigin2Z.SetRange(cent->gent->pos4[2], cent->gent->pos4[2]);

					// play the modified effect
					theFxScheduler.PlayEffect(handle, beam_org, ent.axis[0]);
				}
			}
		}

		theFxScheduler.PlayEffect(cgs.effects.tripminelaserImpactGlow, cent->gent->pos4, ent.axis[0]);
		CG_TripMineBeamSound(s1->number, beam_org, cent->gent->pos4);
	}

	if (s1->eFlags & EF_PROX_TRIP)
	{
		//special code for adding the glow end to proximity tripmine
		vec3_t beam_org = {};

		VectorMA(ent.origin, 6.6f, ent.axis[0], beam_org); // forward
		theFxScheduler.PlayEffect(cgs.effects.tripmineglowBit, beam_org, ent.axis[0]);
	}

	if (s1->eFlags & EF_ALT_FIRING && cent->gent)
	{
		// hack for the spotlight
		vec3_t org = {}, axis[3] = {}, dir = {};

		AngleVectors(cent->lerpAngles, dir, nullptr, nullptr);

		CG_GetTagWorldPosition(&ent, "tag_flash", org, axis);

		theFxScheduler.PlayEffect("env/light_cone", org, axis[0]);

		VectorMA(cent->lerpOrigin, cent->gent->radius - 5, dir, org);
		// stay a bit back from the impact point...this may not be enough?

		cgi_R_AddLightToScene(org, 225, 1.0f, 1.0f, 1.0f);
	}

	//-----------------------------------------------------------
	if (cent->gent && cent->gent->flags & (FL_DMG_BY_HEAVY_WEAP_ONLY | FL_SHIELDED))
	{
		// Dumb assumption, but I guess we must be a shielded ion_cannon??  We should probably verify
		// if it's an ion_cannon that's Heavy Weapon only, we don't want to make it shielded do we...?
		if (strcmp("misc_ion_cannon", cent->gent->classname) == 0 && cent->gent->flags & FL_SHIELDED)
		{
			// must be doing "pain"....er, impact
			if (cent->gent->painDebounceTime > cg.time)
			{
				float t = static_cast<float>(cent->gent->painDebounceTime - cg.time) / 1000.0f;

				// Only display when we have damage
				if (t >= 0.0f && t <= 1.0f)
				{
					t *= Q_flrand(0.0f, 1.0f);

					ent.shaderRGBA[0] = ent.shaderRGBA[1] = ent.shaderRGBA[2] = 255.0f * t;
					ent.shaderRGBA[3] = 255;
					ent.renderfx &= ~RF_ALPHA_FADE;
					ent.renderfx |= RF_RGB_TINT;
					ent.customShader = cgi_R_RegisterShader("gfx/misc/ion_shield");

					cgi_R_AddRefEntityToScene(&ent);
				}
			}
		}
	}

	//draw force sight shell around it, too
	if (cg.snap->ps.forcePowersActive & 1 << FP_SEE
		&& cg.snap->ps.clientNum != cent->currentState.number
		&& CG_PlayerCanSeeCent(cent))
	{
		//so player can see dark missiles/explosives
		if (s1->weapon == WP_THERMAL
			|| s1->weapon == WP_DET_PACK
			|| s1->weapon == WP_TRIP_MINE
			|| cent->gent && cent->gent->e_UseFunc == useF_ammo_power_converter_use
			|| cent->gent && cent->gent->e_UseFunc == useF_shield_power_converter_use
			|| s1->eFlags & EF_FORCE_VISIBLE)
		{
			//really, we only need to do this for things like thermals, detpacks and tripmines, no?
			CG_AddForceSightShell(&ent, cent);
		}
	}
}

/*
==================
CG_Speaker

Speaker entities can automatically play sounds
==================
*/
static void CG_Speaker(centity_t* cent)
{
#else
/*
==================
CG_General
==================
*/
void CG_G2ServerBoneAngles(const centity_t* cent);
extern void CG_BodyQueueCopy(centity_t* cent, int clientNum, int knownWeapon);
extern qboolean BG_GetRootSurfNameWithVariant(void* ghoul2, const char* rootSurfName, char* returnSurfName,
	int returnSize);

// SP g_Bloodmist 1: cut humanoid limbs give off the saber blood mist (saber/limb_bolton) instead of smoke; droids and
// machines keep the smoke (SP g_combat.cpp G_Dismember / cg_ents.cpp class list) (DH 2026-11-11)
static fxHandle_t CG_LimbCutEffect(const centity_t* owner)
{
	if (g_Bloodmist.integer == 1 && owner)
	{
		if (owner->currentState.number >= MAX_CLIENTS)
		{
			switch (owner->currentState.NPC_class)
			{
			case CLASS_ATST: case CLASS_GONK: case CLASS_INTERROGATOR: case CLASS_MARK1: case CLASS_MARK2:
			case CLASS_MOUSE: case CLASS_PROBE: case CLASS_PROTOCOL: case CLASS_R2D2: case CLASS_R5D2:
			case CLASS_SEEKER: case CLASS_SENTRY: case CLASS_SBD: case CLASS_BATTLEDROID: case CLASS_DROIDEKA:
			case CLASS_ASSASSIN_DROID: case CLASS_SABER_DROID:
				return cgs.effects.mBlasterSmoke;
			default:
				break;
			}
		}
		return cgs.effects.mSaberlimb_Bolton;
	}
	return cgs.effects.mBlasterSmoke;
}
// DH 2026-12-12: a player's body the server's physics moves (cg_joltrag.c; game g_ragphys.c G_JoltRagToBody)
int CG_JoltRagState(const centity_t* cent);
qboolean CG_JoltRagPlace(const centity_t* cent, vec3_t origin);
qboolean CG_JoltRagDrawn(const centity_t* cent);

static void CG_General(centity_t* cent)
{
	refEntity_t ent = { 0 };
	entityState_t* s1 = NULL;
	mdxaBone_t matrix = { 0 };
	qboolean do_not_set_model = qfalse;

	if (cent->currentState.modelGhoul2 == 127)
	{
		//not ready to be drawn or initialized..
		return;
	}

	if (cent->ghoul2 && !cent->currentState.modelGhoul2 && cent->currentState.eType != ET_BODY &&
		cent->currentState.number >= MAX_CLIENTS)
	{
		//this is a bad thing
		if (trap->G2_HaveWeGhoul2Models(cent->ghoul2))
		{
			trap->G2API_CleanGhoul2Models(&cent->ghoul2);
		}
	}

	if (cent->currentState.eFlags & EF_RADAROBJECT)
	{
		CG_AddRadarEnt(cent);
	}
	if (cent->currentState.eFlags2 & EF2_BRACKET_ENTITY)
	{
		if (CG_InFighter())
		{
			//only bracken when in a fighter
			CG_AddBracketedEnt(cent);
		}
	}

	// SP's search spotlight (g_misc.c misc_spotlight, 2026-11-19): its light cone from the lamp and a light where it
	// lands (s.angles2[0]: the beam's length)
	if (cent->currentState.eFlags & EF_ALT_FIRING && cent->currentState.eType == ET_GENERAL
		&& cent->currentState.modelIndex
		&& !Q_stricmp(CG_ConfigString(CS_MODELS + cent->currentState.modelIndex),
			"models/map_objects/imp_mine/spotlight.md3"))
	{
		orientation_t tag = { 0 };
		vec3_t axis[3] = { 0 }, org = { 0 }, dir = { 0 };
		int i = 0;

		AnglesToAxis(cent->lerpAngles, axis);
		VectorCopy(cent->lerpOrigin, org);
		if (trap->R_LerpTag(&tag, cgs.game_models[cent->currentState.modelIndex], 0, 0, 1.0f, "tag_flash"))
		{
			for (i = 0; i < 3; i++)
			{
				VectorMA(org, tag.origin[i], axis[i], org);
			}
		}
		AngleVectors(cent->lerpAngles, dir, NULL, NULL);
		trap->FX_PlayEffectID(trap->FX_RegisterEffect("env/light_cone"), org, dir, -1, -1, qfalse);

		// stay a bit back from the impact point
		VectorMA(cent->lerpOrigin, cent->currentState.angles2[0] - 5.0f, dir, org);
		trap->R_AddLightToScene(org, 225, 1.0f, 1.0f, 1.0f);
	}

	if (cent->currentState.weapon == WP_STUN_BATON)
	{
		int i = 0;
		orientation_t lerped = { 0 };

		vec3_t start = { 0 };
		vec3_t end = { 0 };
		vec3_t r_hand_pos = { 0 };

		centity_t* parent = NULL;
		mdxaBone_t mat = { 0 };
		int color = 0;
		color = 0x000020;

		// lerp the tag
		trap->R_LerpTag(&lerped, cg_weapons[WP_STUN_BATON].missileModel, 0, 0, 1.0, "tag_extrem");

		VectorCopy(cent->lerpOrigin, end);
		for (i = 0; i < 3; i++)
		{
			VectorMA(end, lerped.origin[i], cent->currentState.angles, end);
		}

		parent = &cg_entities[cent->currentState.otherEntityNum];
		trap->G2API_GetBoltMatrix(parent->ghoul2, 0, 0, &mat, parent->turAngles, parent->lerpOrigin, cg.time,
			cgs.game_models, parent->modelScale);

		r_hand_pos[0] = mat.matrix[0][3];
		r_hand_pos[1] = mat.matrix[1][3];
		r_hand_pos[2] = mat.matrix[2][3];

		BG_GiveMeVectorFromMatrix(&mat, ORIGIN, start);
		CG_StunStartpoint(end);
		//GOING OUT
	}

	if (cent->currentState.weapon == WP_MELEE)
	{
		int i = 0;
		orientation_t lerped = { 0 };

		vec3_t start = { 0 };
		vec3_t end = { 0 };

		centity_t* parent = NULL;
		mdxaBone_t mat = { 0 };
		int color = 0;
		color = 0x000020;

		// lerp the tag grapple
		trap->R_LerpTag(&lerped, cg_weapons[WP_MELEE].missileModel, 0, 0, 1.0, "tag_extrem");

		VectorCopy(cent->lerpOrigin, end);
		for (i = 0; i < 3; i++)
		{
			VectorMA(end, lerped.origin[i], cent->currentState.angles, end);
		}

		parent = &cg_entities[cent->currentState.otherEntityNum];
		trap->G2API_GetBoltMatrix(parent->ghoul2, 0, 0, &mat, parent->turAngles, parent->lerpOrigin, cg.time,
			cgs.game_models, parent->modelScale);
		BG_GiveMeVectorFromMatrix(&mat, ORIGIN, start);

		vec3_t v4DKGREY2 = { 0.15f, 0.15f, 0.15f };

		trap->FX_AddLine(start, end, 0.1f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, v4DKGREY2, v4DKGREY2, 0.0f, 300, trap->R_RegisterShader("gfx/misc/nav_line"), FX_SIZE_LINEAR1);

		CG_GrappleStartpoint(end);
		//GOING OUT
	}

	if (cg.snap->ps.duelInProgress &&
		((cent->currentState.weapon == WP_SABER &&
			cent->currentState.otherEntityNum != cg.snap->ps.clientNum &&
			cent->currentState.otherEntityNum != cg.snap->ps.duelIndex) ||
			cent->currentState.eType & ET_BODY ||
			cent->currentState.weapon == G2_MODEL_PART))
	{ // don't render flying sabers owned by others, bodies or body parts
		return;
	}

	if (cent->currentState.boltToPlayer)
	{
		//Shove it into the player's left hand then.
		centity_t* pl = &cg_entities[cent->currentState.boltToPlayer - 1];
		if (CG_IsMindTricked(pl->currentState.trickedentindex,
			pl->currentState.trickedentindex2,
			pl->currentState.trickedentindex3,
			pl->currentState.trickedentindex4,
			cg.predictedPlayerState.clientNum))
		{
			//don't show if this guy is mindtricking
			return;
		}
		if (!CG_RenderTimeEntBolt(cent))
		{
			//If this function returns qfalse we shouldn't render this ent at all.
			if (cent->currentState.boltToPlayer > 0 &&
				cent->currentState.boltToPlayer <= MAX_CLIENTS)
			{
				VectorCopy(pl->lerpOrigin, cent->lerpOrigin);

				if (cent->currentState.eFlags & EF_CLIENTSMOOTH)
				{
					//if it's set to smooth keep the smoothed lerp origin updated, as we don't want to smooth while bolted.
					VectorCopy(cent->lerpOrigin, cent->turAngles);
				}
			}
			return;
		}

		if (cent->currentState.eFlags & EF_CLIENTSMOOTH)
		{
			//if it's set to smooth keep the smoothed lerp origin updated, as we don't want to smooth while bolted.
			VectorCopy(cent->lerpOrigin, cent->turAngles);
		}
	}
	else if (cent->currentState.eFlags & EF_CLIENTSMOOTH)
	{
		if (cent->currentState.groundEntityNum >= ENTITYNUM_WORLD)
		{
			float smooth_factor = 0.5f * timescale.value;
			int k = 0;
			vec3_t pos_dif = { 0 };

			//Use origin smoothing since dismembered limbs use ExPhys
			if (DistanceSquared(cent->turAngles, cent->lerpOrigin) > 18000.0f)
			{
				VectorCopy(cent->lerpOrigin, cent->turAngles);
			}

			VectorSubtract(cent->lerpOrigin, cent->turAngles, pos_dif);

			for (k = 0; k < 3; k++)
			{
				cent->turAngles[k] = cent->turAngles[k] + pos_dif[k] * smooth_factor;
				cent->lerpOrigin[k] = cent->turAngles[k];
			}
		}
		else
		{
			//if we're sitting on an entity like a moving plat then we don't want to smooth either
			VectorCopy(cent->lerpOrigin, cent->turAngles);
		}
	}

	//rww - now do ragdoll stuff
	if (cent->ghoul2 &&
		(cent->currentState.eType == ET_BODY || cent->currentState.eFlags & EF_RAG))
	{
		if (!(cent->currentState.eFlags & EF_NODRAW) &&
			!(cent->currentState.eFlags & EF_DISINTEGRATION) &&
			(CG_JoltRagState(cent) == 1 || cent->bodyFadeTime <= cg.time))
		{
			vec3_t forced_angles = { 0 };

			VectorClear(forced_angles);
			forced_angles[YAW] = cent->lerpAngles[YAW];

			CG_RagDoll(cent, forced_angles);
		}
	}
	else if (cent->isRagging)
	{
		CG_JoltRagUndraw(cent);
		cent->isRagging = qfalse;

		if (cent->ghoul2 && trap->G2_HaveWeGhoul2Models(cent->ghoul2))
		{
			//May not be valid, in the case of a ragged entity being removed and a non-g2 ent filling its slot.
			trap->G2API_SetRagDoll(cent->ghoul2, NULL); //calling with null parms resets to no ragdoll.
		}
	}

	if (cent->currentState.boneOrient && cent->ghoul2)
	{
		//server sent us some bone angles to use
		CG_G2ServerBoneAngles(cent);
	}

	if (cent->currentState.eFlags & EF_G2ANIMATING && cent->ghoul2)
	{
		//mini-animation routine for general objects that want to play quick ghoul2 anims
		//obviously lacks much of the functionality contained in player/npc animation.
		//we actually use torsoAnim as the start frame and legsAnim as the end frame and
		//always play the anim on the root bone.
		if (cent->currentState.torsoAnim != cent->pe.torso.animationNumber ||
			cent->currentState.legsAnim != cent->pe.legs.animationNumber ||
			cent->currentState.torsoFlip != cent->pe.torso.lastFlip)
		{
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root", cent->currentState.torsoAnim,
				cent->currentState.legsAnim, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND, 1.0f,
				cg.time, -1, 100);

			cent->pe.torso.animationNumber = cent->currentState.torsoAnim;
			cent->pe.legs.animationNumber = cent->currentState.legsAnim;
			cent->pe.torso.lastFlip = cent->currentState.torsoFlip;
		}
	}

	memset(&ent, 0, sizeof ent);

	ent.shaderRGBA[0] = cent->currentState.customRGBA[0];
	ent.shaderRGBA[1] = cent->currentState.customRGBA[1];
	ent.shaderRGBA[2] = cent->currentState.customRGBA[2];
	ent.shaderRGBA[3] = cent->currentState.customRGBA[3];

	if (cent->currentState.modelGhoul2 == G2_MODELPART_SLICE && cent->currentState.weapon == G2_MODEL_PART)
	{
		// saber slice piece (cg_players.c)
		if (cent->currentState.pos.trType == TR_LINEAR_STOP)
		{
			VectorCopy(cent->lerpOrigin, cent->turAngles); // (a body run by the server, g_limbbody.c: its way has no steps to smooth)
		}
		if (!CG_SaberSlicePiece(cent))
		{
			return;
		}
		do_not_set_model = qtrue;
		ent.radius = cent->currentState.g2radius;
		ent.hModel = 0;
	}
	else if (cent->currentState.modelGhoul2 >= G2_MODELPART_HEAD &&
		cent->currentState.modelGhoul2 <= G2_MODELPART_LHAND &&
		/*cent->currentState.modelIndex < MAX_CLIENTS &&*/
		cent->currentState.weapon == G2_MODEL_PART)
	{
		//special case for client limbs
		centity_t* cl_ent = NULL;
		int dismember_settings = cg_dismember.integer;
		float smooth_factor = 0.5f * timescale.value;
		int k = 0;
		vec3_t pos_dif = { 0 };

		do_not_set_model = qtrue;

		if (cent->currentState.modelIndex >= 0)
		{
			cl_ent = &cg_entities[cent->currentState.modelIndex];
		}
		else
		{
			cl_ent = &cg_entities[cent->currentState.otherentityNum2];
		}
		// (2026-12-23) a cutscene's script cut it off, maybe off a living one (as SP G_DoDismembermentcin): no matter the setting
		const qboolean by_script = CG_NPCLimbsCut(cl_ent) & 1 << (cent->currentState.modelGhoul2 - G2_MODELPART_HEAD) ? qtrue : qfalse;

		if (!dismember_settings && !by_script)
		{
			//This client does not wish to see dismemberment.
			return;
		}

		if (dismember_settings < 2 && !by_script && (cent->currentState.modelGhoul2 == G2_MODELPART_HEAD || cent->currentState.
			modelGhoul2 == G2_MODELPART_WAIST))
		{
			//dismember settings are not high enough to display decaps and torso slashes
			return;
		}

		if (!cent->ghoul2)
		{
			const char* rotate_bone = NULL;
			char limb_name[MAX_QPATH] = { 0 };
			char stub_name[MAX_QPATH] = { 0 };
			char limb_cap_name[MAX_QPATH] = { 0 };
			char stub_cap_name[MAX_QPATH] = { 0 };
			char* limb_tag_name = NULL;
			char* stub_tag_name = NULL;
			int new_bolt = 0;
			int limb_bit = (1 << (cent->currentState.modelGhoul2 - 10));

			if (cl_ent && cl_ent->torsoBolt & limb_bit && !by_script)
			{
				//already have this limb missing!
				return;
			}

			if (cl_ent && !(cl_ent->currentState.eFlags & EF_DEAD) && !by_script)
			{
				//death flag hasn't made it through yet for the limb owner, we cannot create the limb until he's flagged as dead
				return;
			}

			if (cl_ent && !by_script && (!BG_InDeathAnim(cl_ent->currentState.torsoAnim) || !BG_InDeathAnim(
				cl_ent->pe.torso.animationNumber)))
			{
				//don't make it unless we're in an actual death anim already
				if (cl_ent->currentState.torsoAnim != BOTH_RIGHTHANDCHOPPEDOFF)
				{
					//exception
					return;
				}
			}

			cent->bolt4 = -1;
			cent->trailTime = 0;

			if (cent->currentState.modelGhoul2 == G2_MODELPART_HEAD)
			{
				rotate_bone = "cranium";
				Q_strncpyz(limb_name, "head", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "head_cap_torso", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof stub_cap_name);
				limb_tag_name = "*head_cap_torso";
				stub_tag_name = "*torso_cap_head";
			}
			else if (cent->currentState.modelGhoul2 == G2_MODELPART_WAIST)
			{
				if (BG_AnimSetIsHumanoidLike(cl_ent->localAnimIndex))
				{
					//humanoid/rtrooper
					rotate_bone = "thoracic";
				}
				else
				{
					rotate_bone = "pelvis";
				}
				Q_strncpyz(limb_name, "torso", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "torso_cap_hips", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof stub_cap_name);
				limb_tag_name = "*torso_cap_hips";
				stub_tag_name = "*hips_cap_torso";
			}
			else if (cent->currentState.modelGhoul2 == G2_MODELPART_LARM)
			{
				rotate_bone = "lradius";
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "l_arm", limb_name, sizeof limb_name);
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_arm", stub_name);
				limb_tag_name = "*l_arm_cap_torso";
				stub_tag_name = "*torso_cap_l_arm";
			}
			else if (cent->currentState.modelGhoul2 == G2_MODELPART_RARM)
			{
				rotate_bone = "rradius";
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "r_arm", limb_name, sizeof limb_name);
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_arm", stub_name);
				limb_tag_name = "*r_arm_cap_torso";
				stub_tag_name = "*torso_cap_r_arm";
			}
			else if (cent->currentState.modelGhoul2 == G2_MODELPART_RHAND)
			{
				rotate_bone = "rhand";
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "r_hand", limb_name, sizeof limb_name);
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "r_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_r_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_hand", stub_name);
				limb_tag_name = "*r_hand_cap_r_arm";
				stub_tag_name = "*r_arm_cap_r_hand";
			}
			else if (cent->currentState.modelGhoul2 == G2_MODELPART_LHAND)
			{
				rotate_bone = "lhand";
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "l_hand", limb_name, sizeof limb_name);
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "l_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_l_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_hand", stub_name);
				limb_tag_name = "*l_hand_cap_l_arm";
				stub_tag_name = "*l_arm_cap_l_hand";
			}
			else if (cent->currentState.modelGhoul2 == G2_MODELPART_LLEG)
			{
				rotate_bone = "ltibia";
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "l_leg", limb_name, sizeof limb_name);
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_leg", stub_name);
				limb_tag_name = "*l_leg_cap_hips";
				stub_tag_name = "*hips_cap_l_leg";
			}
			else if (cent->currentState.modelGhoul2 == G2_MODELPART_RLEG)
			{
				rotate_bone = "rtibia";
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "r_leg", limb_name, sizeof limb_name);
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
				limb_tag_name = "*r_leg_cap_hips";
				stub_tag_name = "*hips_cap_r_leg";
			}
			else
			{
				//umm... just default to the right leg, I guess (same as on server)
				rotate_bone = "rtibia";
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "r_leg", limb_name, sizeof limb_name);
				BG_GetRootSurfNameWithVariant(cl_ent->ghoul2, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
				limb_tag_name = "*r_leg_cap_hips";
				stub_tag_name = "*hips_cap_r_leg";
			}

			if (by_script && cl_ent->ghoul2 && !(cl_ent->currentState.eFlags & EF_DEAD))
			{
				// he lives on and keeps what is in his other hand (the weapons' slots: 1 the right one, 2 the left one) and on his
				// back (3); what the limb's own hand holds goes with it. The limb is on again if his model had it off before.
				const int part = cent->currentState.modelGhoul2;
				const int held = part == G2_MODELPART_RARM || part == G2_MODELPART_RHAND ? 1 << 1
					: part == G2_MODELPART_LARM || part == G2_MODELPART_LHAND ? 1 << 2
					: part == G2_MODELPART_WAIST ? 1 << 1 | 1 << 2 : 0;

				CG_LimbBodyForget(cent);
				trap->G2API_DuplicateGhoul2Instance(cl_ent->ghoul2, &cent->ghoul2);
				for (k = 3; k > 0 && cent->ghoul2; k--)
				{
					if (!(held & 1 << k) && trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, k))
					{
						trap->G2API_RemoveGhoul2Model(&cent->ghoul2, k);
					}
				}
				if (cent->ghoul2 && trap->G2API_GetSurfaceRenderStatus(cent->ghoul2, 0, limb_name) == 0x00000100)
				{
					// (as his skin has it: it may have the surface itself off and show a part under it)
					trap->G2API_SetSurfaceOnOff(cent->ghoul2, limb_name, 0);
					if (cl_ent->npcClient && cl_ent->npcClient->torsoSkin > 0)
					{
						trap->G2API_SetSkin(cent->ghoul2, 0, cl_ent->npcClient->torsoSkin, cl_ent->npcClient->torsoSkin);
					}
				}
			}
			else if (cl_ent && cl_ent->ghoul2)
			{
				if (trap->G2API_HasGhoul2ModelOnIndex(&cl_ent->ghoul2, 2))
				{
					//don't want to bother dealing with a second saber on limbs and stuff, just remove the thing
					trap->G2API_RemoveGhoul2Model(&cl_ent->ghoul2, 2);
				}

				if (trap->G2API_HasGhoul2ModelOnIndex(&cl_ent->ghoul2, 3))
				{
					//turn off jetpack also I suppose
					trap->G2API_RemoveGhoul2Model(&cl_ent->ghoul2, 3);
				}

				if (BG_AnimSetIsHumanoid(cl_ent->localAnimIndex))
				{
					//humanoid
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "model_root", vec3_origin, BONE_ANGLES_POSTMULT,
						POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 100, cg.time);
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "pelvis", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
						NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 0, cg.time);
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "thoracic", vec3_origin, BONE_ANGLES_POSTMULT,
						POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 0, cg.time);
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "upper_lumbar", vec3_origin, BONE_ANGLES_POSTMULT,
						POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 100, cg.time);
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "lower_lumbar", vec3_origin, BONE_ANGLES_POSTMULT,
						POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 100, cg.time);
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "cranium", vec3_origin, BONE_ANGLES_POSTMULT,
						POSITIVE_Z, NEGATIVE_Y, POSITIVE_X, cgs.game_models, 100, cg.time);
				}
				else
				{
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "model_root", vec3_origin, BONE_ANGLES_POSTMULT,
						POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 100, cg.time);
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "pelvis", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
						NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 0, cg.time);
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "upper_lumbar", vec3_origin, BONE_ANGLES_POSTMULT,
						POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 100, cg.time);
					trap->G2API_SetBoneAngles(cl_ent->ghoul2, 0, "lower_lumbar", vec3_origin, BONE_ANGLES_POSTMULT,
						POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 100, cg.time);
				}

				CG_LimbBodyForget(cent); // (a new model: not the old part's body)
				trap->G2API_DuplicateGhoul2Instance(cl_ent->ghoul2, &cent->ghoul2);
				// (2026-12-20, Jace: "FP_BLAST at an NPC: T pose when being killed") the copy of a body whose own ragdoll
				// runs (CG_RagDoll; not one the server's physics moves) is no ragdoll: nothing moves its bones, and the ones
				// the ragdoll held stay as it had set them up - the cut-off upper half hung and flew with its arms straight
				// out to the sides. The copy is no ragdoll and plays the death animation, as the part of a body does that
				// is not a ragdoll yet.
				if (cent->ghoul2 && cl_ent->isRagging && !CG_JoltRagState(cl_ent))
				{
					const animation_t* legs = &CG_EntAnims(cl_ent)[cl_ent->currentState.legsAnim];
					const animation_t* torso = &CG_EntAnims(cl_ent)[cl_ent->currentState.torsoAnim];

					trap->G2API_SetRagDoll(cent->ghoul2, NULL); // (with no parms: no ragdoll, its bone list is new)
					if (legs->numFrames > 0 && legs->frameLerp)
					{
						trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root", legs->firstFrame, legs->firstFrame + legs->numFrames,
							BONE_ANIM_OVERRIDE_FREEZE, 50.0f / (float)abs(legs->frameLerp), cg.time, -1, 0);
					}
					if (torso->numFrames > 0 && torso->frameLerp)
					{
						trap->G2API_SetBoneAnim(cent->ghoul2, 0, "lower_lumbar", torso->firstFrame,
							torso->firstFrame + torso->numFrames, BONE_ANIM_OVERRIDE_FREEZE, 50.0f / (float)abs(torso->frameLerp),
							cg.time, -1, 0);
						trap->G2API_SetBoneAnim(cent->ghoul2, 0, "Motion", torso->firstFrame, torso->firstFrame + torso->numFrames,
							BONE_ANIM_OVERRIDE_FREEZE, 50.0f / (float)abs(torso->frameLerp), cg.time, -1, 0);
					}
				}
			}

			if (!cent->ghoul2)
			{
				return;
			}

			new_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, limb_tag_name);
			if (new_bolt != -1)
			{
				vec3_t bolt_org = { 0 }, bolt_ang = { 0 };

				trap->G2API_GetBoltMatrix(cent->ghoul2, 0, new_bolt, &matrix, cent->lerpAngles, cent->lerpOrigin,
					cg.time, cgs.game_models, cent->modelScale);

				BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, bolt_org);
				BG_GiveMeVectorFromMatrix(&matrix, NEGATIVE_Y, bolt_ang);

				trap->FX_PlayEffectID(CG_LimbCutEffect(cent), bolt_org, bolt_ang, -1, -1, qfalse);
			}

			cent->bolt4 = new_bolt;

			trap->G2API_SetRootSurface(cent->ghoul2, 0, limb_name);

			{
				// (2026-12-22) a skeleton without that bone (a howler): the engine drops the game for a bolt of -1
				const int pivot = trap->G2API_AddBolt(cent->ghoul2, 0, rotate_bone);

				if (pivot >= 0)
				{
					trap->G2API_SetNewOrigin(cent->ghoul2, pivot);
				}
			}

			trap->G2API_SetSurfaceOnOff(cent->ghoul2, limb_cap_name, 0);

			trap->G2API_SetSurfaceOnOff(cl_ent->ghoul2, limb_name, 0x00000100);
			trap->G2API_SetSurfaceOnOff(cl_ent->ghoul2, stub_cap_name, 0);

			new_bolt = trap->G2API_AddBolt(cl_ent->ghoul2, 0, stub_tag_name);
			if (new_bolt != -1)
			{
				vec3_t bolt_org = { 0 }, bolt_ang = { 0 };

				trap->G2API_GetBoltMatrix(cl_ent->ghoul2, 0, new_bolt, &matrix, cl_ent->lerpAngles, cl_ent->lerpOrigin,
					cg.time, cgs.game_models, cl_ent->modelScale);

				BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, bolt_org);
				BG_GiveMeVectorFromMatrix(&matrix, NEGATIVE_Y, bolt_ang);

				trap->FX_PlayEffectID(CG_LimbCutEffect(cent), bolt_org, bolt_ang, -1, -1, qfalse);
			}

			if (cent->currentState.modelGhoul2 == G2_MODELPART_RARM || cent->currentState.modelGhoul2 ==
				G2_MODELPART_RHAND || cent->currentState.modelGhoul2 == G2_MODELPART_WAIST)
			{
				//Cut his weapon holding arm off, so remove the weapon
				if (trap->G2API_HasGhoul2ModelOnIndex(&cl_ent->ghoul2, 1))
				{
					trap->G2API_RemoveGhoul2Model(&cl_ent->ghoul2, 1);
				}
			}

			cl_ent->torsoBolt |= limb_bit;

			VectorCopy(cent->lerpOrigin, cent->turAngles);
		}

		//Use origin smoothing since dismembered limbs use ExPhys
		if (DistanceSquared(cent->turAngles, cent->lerpOrigin) > 18000.0f || cent->currentState.pos.trType == TR_LINEAR_STOP)
		{
			// (a body run by the server, g_limbbody.c: its way has no steps to smooth)
			VectorCopy(cent->lerpOrigin, cent->turAngles);
		}

		VectorSubtract(cent->lerpOrigin, cent->turAngles, pos_dif);

		for (k = 0; k < 3; k++)
		{
			cent->turAngles[k] = cent->turAngles[k] + pos_dif[k] * smooth_factor;
			cent->lerpOrigin[k] = cent->turAngles[k];
		}

		if (cent->ghoul2 && cent->bolt4 != -1 && cent->trailTime < cg.time)
		{
			if (cent->bolt4 != -1 &&
				(cent->currentState.pos.trDelta[0] || cent->currentState.pos.trDelta[1] || cent->currentState.pos.
					trDelta[2]))
			{
				vec3_t bolt_org = { 0 }, bolt_ang = { 0 };

				trap->G2API_GetBoltMatrix(cent->ghoul2, 0, cent->bolt4, &matrix, cent->lerpAngles, cent->lerpOrigin,
					cg.time, cgs.game_models, cent->modelScale);

				BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, bolt_org);
				BG_GiveMeVectorFromMatrix(&matrix, NEGATIVE_Y, bolt_ang);

				if (!bolt_ang[0] && !bolt_ang[1] && !bolt_ang[2])
				{
					bolt_ang[1] = 1;
				}
				trap->FX_PlayEffectID(CG_LimbCutEffect(cent), bolt_org, bolt_ang, -1, -1, qfalse);

				cent->trailTime = cg.time + 400;
			}
		}

		ent.radius = cent->currentState.g2radius;
		ent.hModel = 0;
	}
	if (do_not_set_model && cent->ghoul2 && cent->currentState.weapon == G2_MODEL_PART)
	{
		CG_LimbBodyFrame(cent); // its joints give way (cg_limbbody.c, DH 2026-12-03)
	}

	if (cent->currentState.number >= MAX_CLIENTS &&
		cent->currentState.activeForcePass == NUM_FORCE_POWERS + 1 &&
		cent->currentState.NPC_class != CLASS_VEHICLE)
	{
		vec3_t emp_angles = { 0 };
		centity_t* emp_own = NULL;

		emp_own = &cg_entities[cent->currentState.emplacedOwner];

		if (cg.snap->ps.clientNum == emp_own->currentState.number &&
			!cg.renderingThirdPerson)
		{
			VectorCopy(cg.refdef.viewangles, emp_angles);
		}
		else
		{
			VectorCopy(emp_own->lerpAngles, emp_angles);
		}

		if (emp_angles[PITCH] > 40)
		{
			emp_angles[PITCH] = 40;
		}
		if (cent->currentState.origin2[1] > 0.5f)
		{
			// an SP emplaced gun chair (g_weapon.c, 2026-11-18): the whole chair turns the way its user looks, the guns
			// pitch with him (as SP cg_players.cpp)
			vec3_t swivel = { 0 };
			VectorSet(swivel, -emp_angles[PITCH], 0, 0);
			VectorSet(cent->lerpAngles, 0, emp_angles[YAW], 0);
			trap->G2API_SetBoneAngles(cent->ghoul2, 0, "swivel_bone", swivel, BONE_ANGLES_POSTMULT, POSITIVE_Y,
				POSITIVE_Z, POSITIVE_X, NULL, 0, cg.time);
		}
		else
		{
			emp_angles[YAW] -= cent->currentState.angles[YAW];

			trap->G2API_SetBoneAngles(cent->ghoul2, 0, "Bone02", emp_angles, BONE_ANGLES_REPLACE, NEGATIVE_Y, NEGATIVE_X,
				POSITIVE_Z, NULL, 0, cg.time);
		}
	}

	s1 = &cent->currentState;

	// if set to invisible, skip
	if (!s1->modelIndex && !trap->G2_HaveWeGhoul2Models(cent->ghoul2))
	{
		return;
	}

	if (s1->eFlags & EF_NODRAW)
	{
		return;
	}

	if (CG_ViewEntityNum() && s1->number == CG_ViewEntityNum()) // (0 = none)
	{
		// this client looks through it (ps.viewEntity, a security camera): its model would be around its own eyes.
		// (SP's game hides the camera meanwhile; here the other players still see it.)
		return;
	}

	// set frame
	if (s1->eFlags & EF_SHADER_ANIM)
	{
		// Deliberately setting it up so that shader anim will completely override any kind of model animation frame setting.
		ent.renderfx |= RF_SETANIMINDEX;
		ent.skinNum = s1->frame;
	}
	else if (s1->eFlags & EF_ANIM_ONCE)
	{
		ent.frame = s1->frame;
		ent.renderfx |= RF_CAP_FRAMES;
	}
	else if (s1->eFlags & EF_ANIM_ALLFAST)
	{
		ent.frame = cg.time / 100;
		ent.renderfx |= RF_WRAP_FRAMES;
	}
	else
	{
		ent.frame = s1->frame;
	}
	ent.oldframe = ent.frame;
	ent.backlerp = 0;

	/*
	Ghoul2 Insert Start
	*/
	CG_SetGhoul2Info(&ent, cent);

	/*
	Ghoul2 Insert End
	*/
	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(cent->lerpOrigin, ent.oldorigin);
	if (CG_JoltRagPlace(cent, ent.origin))
	{
		VectorCopy(ent.origin, ent.oldorigin);
	}

	if (cent->currentState.modelGhoul2)
	{
		//If the game says this guy uses a ghoul2 model and the g2 instance handle is null, then initialize it
		if (!cent->ghoul2 && !cent->currentState.bolt1)
		{
			const char* modelName = CG_ConfigString(CS_MODELS + cent->currentState.modelIndex);

			trap->G2API_InitGhoul2Model(&cent->ghoul2, modelName, 0, 0, 0, 0, 0);
			if (cent->ghoul2 && trap->G2API_SkinlessModel(cent->ghoul2, 0))
			{
				int skin = 0;
				int l = 0;
				char skin_name[MAX_QPATH] = { 0 };
				//well, you'd never want a skinless model, so try to get his skin...
				Q_strncpyz(skin_name, modelName, MAX_QPATH);
				l = strlen(skin_name);
				while (l > 0 && skin_name[l] != '/')
				{
					//parse back to first /
					l--;
				}
				if (skin_name[l] == '/')
				{
					//got it
					l++;
					skin_name[l] = 0;
					Q_strcat(skin_name, MAX_QPATH, "model_default.skin");

					skin = trap->R_RegisterSkin(skin_name);
				}
				trap->G2API_SetSkin(cent->ghoul2, 0, skin, skin);
			}
		}
		else if (cent->currentState.bolt1)
		{
			TurretClientRun(cent);
		}

		if (cent->ghoul2)
		{
			//give us a proper radius
			ent.radius = cent->currentState.g2radius;
		}
	}

	if (s1->eType == ET_BODY)
	{
		//bodies should have a radius as well
		ent.radius = cent->currentState.g2radius;

		if (cent->ghoul2 && !CG_JoltRagDrawn(cent))
		{
			//all bodies should already have a ghoul2 instance. Use it to set the torso/head angles to 0.
			cent->lerpAngles[PITCH] = 0;
			cent->lerpAngles[ROLL] = 0;
			trap->G2API_SetBoneAngles(cent->ghoul2, 0, "pelvis", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
				NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 0, cg.time);
			trap->G2API_SetBoneAngles(cent->ghoul2, 0, "thoracic", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
				NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 0, cg.time);
			trap->G2API_SetBoneAngles(cent->ghoul2, 0, "upper_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
				NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 100, cg.time);
			trap->G2API_SetBoneAngles(cent->ghoul2, 0, "lower_lumbar", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X,
				NEGATIVE_Y, NEGATIVE_Z, cgs.game_models, 100, cg.time);
			trap->G2API_SetBoneAngles(cent->ghoul2, 0, "cranium", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Z,
				NEGATIVE_Y, POSITIVE_X, cgs.game_models, 100, cg.time);
		}
	}

	if (s1->eType == ET_HOLOCRON && s1->modelIndex < -100)
	{
		//special render, it's a holocron
		//Using actual models now:
		ent.hModel = trap->R_RegisterModel(forceHolocronModels[s1->modelIndex + 128]);

		//Rotate them
		VectorCopy(cg.autoAngles, cent->lerpAngles);
		AxisCopy(cg.autoAxis, ent.axis);
	}
	else if (!do_not_set_model)
	{
		ent.hModel = cgs.game_models[s1->modelIndex];
	}

	// player model
	if (s1->number == cg.snap->ps.clientNum)
	{
		ent.renderfx |= RF_THIRD_PERSON; // only draw from mirrors
	}

	// convert angles to axis
	AnglesToAxis(cent->lerpAngles, ent.axis);

	if (cent->currentState.iModelScale)
	{
		//if the server says we have a custom scale then set it now.
		cent->modelScale[0] = cent->modelScale[1] = cent->modelScale[2] = BG_ModelScale(cent->currentState.iModelScale);
		VectorCopy(cent->modelScale, ent.modelScale);
		ScaleModelAxis(&ent);
	}
	else
	{
		VectorClear(cent->modelScale);
	}

	// saber cuts on a body or a cut-off piece
	if (cent->saberSliceCount > 0 && ent.ghoul2 && !CG_SaberSliceApply(cent, &ent))
	{
		return;
	}

	if (cent->currentState.time > cg.time && cent->currentState.weapon == WP_EMPLACED_GUN)
	{
		float val = 0.0f;
		// make the gun pulse red to warn about it exploding
		val = (1.0f - (float)(cent->currentState.time - cg.time) / 3200.0f) * 0.3f;

		ent.customShader = trap->R_RegisterShader("gfx/effects/turretflashdie");
		ent.shaderRGBA[0] = (sin(cg.time * 0.04f) * val * 0.4f + val) * 255;
		ent.shaderRGBA[1] = ent.shaderRGBA[2] = 0;

		ent.shaderRGBA[3] = 100;
		trap->R_AddRefEntityToScene(&ent);
		ent.customShader = 0;
	}
	else if (cent->currentState.time == -1 && cent->currentState.weapon == WP_EMPLACED_GUN)
	{
		ent.customShader = trap->R_RegisterShader("models/map_objects/imp_mine/turret_chair_dmg.tga");
		//trap->R_AddRefEntityToScene( &ent );
	}

	if (cent->currentState.eFlags & EF_DISINTEGRATION && cent->currentState.eType == ET_BODY)
	{
		if (!cent->dustTrailTime)
		{
			cent->dustTrailTime = cg.time;
		}

		CG_Disintegration(cent, &ent);
		return;
	}
	if (cent->currentState.eType == ET_BODY)
	{
		if (cent->bodyFadeTime > cg.time)
		{
			qboolean t = cent->teamPowerType != 0 ? qtrue : qfalse;
			vec3_t hit_loc = { 0 }, temp_ang = { 0 };
			float temp_length = 0.0f;
			int cur_time_dif = cg.time + 60000 - cent->bodyFadeTime;
			int t_mult = cur_time_dif * 0.08;

			ent.renderfx |= RF_FORCE_ENT_ALPHA;

			if (cur_time_dif * 0.1 > 254)
			{
				ent.shaderRGBA[3] = 0;
			}
			else
			{
				ent.shaderRGBA[3] = 254 - t_mult;
			}

			if (ent.shaderRGBA[3] >= 1)
			{
				//add the transparent body section
				trap->R_AddRefEntityToScene(&ent);
			}

			ent.renderfx &= ~RF_FORCE_ENT_ALPHA;
			ent.renderfx |= RF_RGB_TINT;

			if (t_mult > 200)
			{
				//begin the disintegration effect
				ent.shaderRGBA[3] = 200;
				if (!cent->dustTrailTime)
				{
					cent->dustTrailTime = cg.time;
					/*if (light_side)
					{
						trap->S_StartSound(NULL, cent->currentState.number, CHAN_AUTO,trap->S_RegisterSound("sound/weapons/force/see.wav"));
					}
					else
					{
						trap->S_StartSound(NULL, cent->currentState.number, CHAN_AUTO,trap->S_RegisterSound("sound/weapons/force/lightning.mp3"));
					}*/
				}
				ent.endTime = cent->dustTrailTime;
				ent.renderfx |= RF_DISINTEGRATE2;
			}
			else
			{
				//set the alpha on the to-be-disintegrated layer
				ent.shaderRGBA[3] = t_mult;
				if (ent.shaderRGBA[3] < 1)
				{
					ent.shaderRGBA[3] = 1;
				}
			}
			//Set everything up on the disint ref
			ent.shaderRGBA[0] = ent.shaderRGBA[1] = ent.shaderRGBA[2] = ent.shaderRGBA[3];
			VectorCopy(cent->lerpOrigin, hit_loc);

			VectorSubtract(hit_loc, ent.origin, ent.oldorigin);

			temp_length = VectorNormalize(ent.oldorigin);
			vectoangles(ent.oldorigin, temp_ang);
			temp_ang[YAW] -= cent->lerpAngles[YAW];
			AngleVectors(temp_ang, ent.oldorigin, NULL, NULL);
			VectorScale(ent.oldorigin, temp_length, ent.oldorigin);

			if (t)
			{
				//might be temporary, dunno.
				ent.customShader = cgs.media.playerShieldDamage;
			}
			else
			{
				ent.customShader = cgs.media.redSaberGlowShader;
			}

			trap->R_AddRefEntityToScene(&ent);
			ent.renderfx &= ~RF_DISINTEGRATE2;
			ent.customShader = 0;

			if (cur_time_dif < 2400)
			{
				if (t)
				{
					if (cur_time_dif < 1200)
					{
						if (Q_flrand(0.0f, 1.0f) > 0.9f)
						{
							trap->S_StartSound(NULL, cent->currentState.number, CHAN_AUTO, cgs.media.crackleSound);
						}
					}
				}
				else
				{
					//probably temporary as well
					ent.renderfx |= RF_RGB_TINT;
					ent.shaderRGBA[0] = 255;
					ent.shaderRGBA[1] = ent.shaderRGBA[2] = 0;
					ent.shaderRGBA[3] = 255;
					if (rand() & 1)
					{
						ent.customShader = cgs.media.electricBodyShader;
					}
					else
					{
						ent.customShader = cgs.media.electricBody2Shader;
					}
					if (Q_flrand(0.0f, 1.0f) > 0.9f)
					{
						trap->S_StartSound(NULL, cent->currentState.number, CHAN_AUTO, cgs.media.crackleSound);
					}
					trap->R_AddRefEntityToScene(&ent);
				}
			}

			return;
		}
		if (cent->bodyFadeTime)
		{
			//ok, the body fade effect is over.remove the ghoul2 model to prevent the sanity check from grabbing it later.
			if (trap->G2_HaveWeGhoul2Models(cent->ghoul2))
			{
				trap->G2API_CleanGhoul2Models(&cent->ghoul2);
			}
		}
		else
		{
			cent->dustTrailTime = 0;
		}
	}

	if (cent->currentState.modelGhoul2 &&
		!ent.ghoul2 &&
		!ent.hModel)
	{
		return;
	}

	// add to refresh list

	// test for duel noX conditions
	if (cent->currentState.weapon == WP_TRIP_MINE ||
		cent->currentState.weapon == WP_DET_PACK ||
		cent->currentState.bolt1)  // lmo using same bolt1 hack to recognise sentry! (see above and SP_PAS in g_items.c)
	{ // if entity is a trip mine, detpack, sentry gun consider duel NoX
		if (!cg.snap->ps.duelInProgress ||
			cent->currentState.otherEntityNum == cg.snap->ps.clientNum ||
			cent->currentState.otherEntityNum == cg.snap->ps.duelIndex)
		{
			trap->R_AddRefEntityToScene(&ent);
		}
	}
	else
	{ // not special case
		trap->R_AddRefEntityToScene(&ent);
	}

	if (cent->bolt3 == 999)
	{
		//this is an in-flight saber being rendered manually
		float wv = 0.0f;
		addspriteArgStruct_t fx_s_args = { 0 };

		ent.customShader = cgs.media.solidWhite;
		ent.renderfx = RF_RGB_TINT;
		wv = sin(cg.time * 0.003f) * 0.08f + 0.1f;
		ent.shaderRGBA[0] = wv * 255;
		ent.shaderRGBA[1] = wv * 255;
		ent.shaderRGBA[2] = wv * 0;
		trap->R_AddRefEntityToScene(&ent);

		for (int i = -4; i < 10; i += 1)
		{
			vec3_t org = { 0 };
			VectorMA(ent.origin, -i, ent.axis[2], org);

			VectorCopy(org, fx_s_args.origin);
			VectorClear(fx_s_args.vel);
			VectorClear(fx_s_args.accel);
			fx_s_args.scale = 5.5f;
			fx_s_args.dscale = 5.5f;
			fx_s_args.sAlpha = wv;
			fx_s_args.eAlpha = wv;
			fx_s_args.rotation = 0.0f;
			fx_s_args.bounce = 0.0f;
			fx_s_args.life = 1.0f;
			fx_s_args.shader = cgs.media.yellowDroppedSaberShader;
			fx_s_args.flags = 0x08000000;

			trap->FX_AddSprite(&fx_s_args);
		}
	}
	else if (cent->currentState.trickedentindex3)
	{
		//holocron special effects
		vec3_t org = { 0 };
		float wv = 0.0f;
		addspriteArgStruct_t fx_s_args = { 0 };

		ent.customShader = cgs.media.solidWhite;
		ent.renderfx = RF_RGB_TINT;
		wv = sin(cg.time * 0.005f) * 0.08f + 0.1f; //* 0.08f + 0.1f;

		if (cent->currentState.trickedentindex3 == 1)
		{
			//dark
			ent.shaderRGBA[0] = wv * 255;
			ent.shaderRGBA[1] = 0;
			ent.shaderRGBA[2] = 0;
		}
		else if (cent->currentState.trickedentindex3 == 2)
		{
			//light
			ent.shaderRGBA[0] = wv * 255;
			ent.shaderRGBA[1] = wv * 255;
			ent.shaderRGBA[2] = wv * 255;
		}
		else
		{
			//neutral
			if (s1->modelIndex + 128 == FP_SABER_OFFENSE ||
				s1->modelIndex + 128 == FP_SABER_DEFENSE ||
				s1->modelIndex + 128 == FP_SABERTHROW)
			{
				//saber power
				ent.shaderRGBA[0] = 0;
				ent.shaderRGBA[1] = wv * 255;
				ent.shaderRGBA[2] = 0;
			}
			else
			{
				ent.shaderRGBA[0] = 0;
				ent.shaderRGBA[1] = wv * 255;
				ent.shaderRGBA[2] = wv * 255;
			}
		}

		ent.modelScale[0] = 1.1f;
		ent.modelScale[1] = 1.1f;
		ent.modelScale[2] = 1.1f;

		ent.origin[2] -= 2;
		ScaleModelAxis(&ent);

		trap->R_AddRefEntityToScene(&ent);

		VectorMA(ent.origin, 1, ent.axis[2], org);

		org[2] += 18;

		wv = sin(cg.time * 0.002f) * 0.08f + 0.1f; //* 0.08f + 0.1f;

		VectorCopy(org, fx_s_args.origin);
		VectorClear(fx_s_args.vel);
		VectorClear(fx_s_args.accel);
		fx_s_args.scale = wv * 120; //16.0f;
		fx_s_args.dscale = wv * 120; //16.0f;
		fx_s_args.sAlpha = wv * 12;
		fx_s_args.eAlpha = wv * 12;
		fx_s_args.rotation = 0.0f;
		fx_s_args.bounce = 0.0f;
		fx_s_args.life = 1.0f;

		fx_s_args.flags = 0x08000000 | 0x00000001;

		if (cent->currentState.trickedentindex3 == 1)
		{
			//dark
			fx_s_args.sAlpha *= 3;
			fx_s_args.eAlpha *= 3;
			fx_s_args.shader = cgs.media.redSaberGlowShader;
			trap->FX_AddSprite(&fx_s_args);
		}
		else if (cent->currentState.trickedentindex3 == 2)
		{
			//light
			fx_s_args.sAlpha *= 1.5;
			fx_s_args.eAlpha *= 1.5;
			fx_s_args.shader = cgs.media.redSaberGlowShader;
			trap->FX_AddSprite(&fx_s_args);
			fx_s_args.shader = cgs.media.greenSaberGlowShader;
			trap->FX_AddSprite(&fx_s_args);
			fx_s_args.shader = cgs.media.blueSaberGlowShader;
			trap->FX_AddSprite(&fx_s_args);
		}
		else
		{
			//neutral
			if (s1->modelIndex + 128 == FP_SABER_OFFENSE ||
				s1->modelIndex + 128 == FP_SABER_DEFENSE ||
				s1->modelIndex + 128 == FP_SABERTHROW)
			{
				//saber power
				fx_s_args.sAlpha *= 1.5;
				fx_s_args.eAlpha *= 1.5;
				fx_s_args.shader = cgs.media.greenSaberGlowShader;
				trap->FX_AddSprite(&fx_s_args);
			}
			else
			{
				fx_s_args.sAlpha *= 0.5;
				fx_s_args.eAlpha *= 0.5;
				fx_s_args.shader = cgs.media.greenSaberGlowShader;
				trap->FX_AddSprite(&fx_s_args);
				fx_s_args.shader = cgs.media.blueSaberGlowShader;
				trap->FX_AddSprite(&fx_s_args);
			}
		}
	}

	if (cent->currentState.time == -1 && cent->currentState.weapon == WP_TRIP_MINE && cent->currentState.eFlags & EF_FIRING)
	{
		vec3_t beam_org = { 0 };
		int beam_id = 0;
		//if force sight is active, render the laser multiple times up to the force sight level to increase visibility
		if (!cg.snap->ps.duelInProgress ||
			cent->currentState.otherEntityNum == cg.snap->ps.clientNum ||
			cent->currentState.otherEntityNum == cg.snap->ps.duelIndex)
		{ // dont render if neither you nor opponent are owner
			if (cent->currentState.bolt2 == 1)
			{
				VectorMA(ent.origin, 6.6f, ent.axis[0], beam_org); // forward
				beam_id = cgs.effects.tripmineGlowFX;
				trap->FX_PlayEffectID(beam_id, beam_org, cent->currentState.pos.trDelta, -1, -1, qfalse);
			}
			else
			{
				VectorMA(ent.origin, 6.6f, ent.axis[0], beam_org); // forward
				beam_id = cgs.effects.tripmineLaserFX;

				// its line (traced on to the next wall, however far) ends where the game's beam does: s.origin2,
				// g_weapon.c laserTrapThink - SP's 2048, or something in it (+4: the game's beam is a box 8 wide, it
				// stops 4 short of a wall)
				if (!VectorCompare(cent->currentState.origin2, vec3_origin))
				{
					cg_fxTraceMax = Distance(beam_org, cent->currentState.origin2) + 4.0f;
					CG_TripMineBeamSound(cent->currentState.number, beam_org, cent->currentState.origin2);
				}

				if (cg.snap->ps.fd.forcePowersActive & 1 << FP_SEE)
				{
					int i = 0;
					i = cg.snap->ps.fd.forcePowerLevel[FP_SEE];

					while (i > 0)
					{
						trap->FX_PlayEffectID(beam_id, beam_org, cent->currentState.pos.trDelta, -1, -1, qfalse);
						trap->FX_PlayEffectID(beam_id, beam_org, cent->currentState.pos.trDelta, -1, -1, qfalse);
						i--;
					}
				}

				trap->FX_PlayEffectID(beam_id, beam_org, cent->currentState.pos.trDelta, -1, -1, qfalse);
				cg_fxTraceMax = 0.0f;
			}
		}
	}

	if (cent->currentState.eFlags & EF_FORCE_VISIBLE && cg.snap->ps.fd.forcePowersActive & 1 << FP_SEE)
	{
		if (cgs.gametype == GT_SIEGE)
		{
			// A team game
			if (cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_SPECTATOR || cg.predictedPlayerState.persistant[
				PERS_TEAM] == TEAM_FREE)
			{
				//yellow
				ent.shaderRGBA[0] = 255;
				ent.shaderRGBA[1] = 255;
				ent.shaderRGBA[2] = 0;
				ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
			}
			else if (cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_RED)
			{
				//red
				ent.shaderRGBA[0] = 255;
				ent.shaderRGBA[1] = 50;
				ent.shaderRGBA[2] = 50;
				ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
			}
			else
			{
				//green
				ent.shaderRGBA[0] = 50;
				ent.shaderRGBA[1] = 255;
				ent.shaderRGBA[2] = 50;
				ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
			}
		}
		else if (cgs.gametype >= GT_TEAM)
		{
			// A team game
			if (cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_RED)
			{
				//red
				ent.shaderRGBA[0] = 255;
				ent.shaderRGBA[1] = 50;
				ent.shaderRGBA[2] = 50;
				ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
			}
			else
			{
				//blue
				ent.shaderRGBA[0] = 75;
				ent.shaderRGBA[1] = 75;
				ent.shaderRGBA[2] = 255;
				ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
			}
		}
		else if (cgs.gametype == GT_FFA)
		{
			// A team game
			if (cent->currentState.botclass == BCLASS_DESANN
				|| cent->currentState.botclass == BCLASS_UNSTABLESABER
				|| cent->currentState.botclass == BCLASS_SHADOWTROOPER
				|| cent->currentState.botclass == BCLASS_TAVION
				|| cent->currentState.botclass == BCLASS_ALORA
				|| cent->currentState.botclass == BCLASS_REBORN)
			{
				ent.shaderRGBA[0] = 255;
				ent.shaderRGBA[1] = 120;
				ent.shaderRGBA[2] = 255;
				ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
			}
			else if (cent->currentState.botclass == BCLASS_SBD
				|| cent->currentState.botclass == BCLASS_ASSASSIN_DROID
				|| cent->currentState.botclass == BCLASS_BATTLEDROID
				|| cent->currentState.botclass == BCLASS_DROIDEKA
				|| cent->currentState.botclass == BCLASS_SABER_DROID)
			{
				ent.shaderRGBA[0] = 100;
				ent.shaderRGBA[1] = 90;
				ent.shaderRGBA[2] = 160;
			}
			else if (cent->currentState.botclass == BCLASS_JEDI
				|| cent->currentState.botclass == BCLASS_JEDITRAINER
				|| cent->currentState.botclass == BCLASS_JEDIMASTER
				|| cent->currentState.botclass == BCLASS_LUKE
				|| cent->currentState.botclass == BCLASS_KYLE
				|| cent->currentState.botclass == BCLASS_RAY) // MD->SJE parity (2026-10-13): MD's Rey class, as MD
			{
				ent.shaderRGBA[0] = 0;
				ent.shaderRGBA[1] = 120;
				ent.shaderRGBA[2] = 0;
			}
			else if (cent->currentState.botclass == BCLASS_R2D2
				|| cent->currentState.botclass == BCLASS_R5D2
				|| cent->currentState.botclass == BCLASS_PROTOCOL)
			{
				ent.shaderRGBA[0] = 255;
				ent.shaderRGBA[1] = 255;
				ent.shaderRGBA[2] = 230;
			}
			else if (cent->currentState.botclass == BCLASS_JAN)
			{
				ent.shaderRGBA[0] = 125;
				ent.shaderRGBA[1] = 255;
				ent.shaderRGBA[2] = 230;
			}
			else if (cent->currentState.botclass == BCLASS_BOBAFETT
				|| cent->currentState.botclass == BCLASS_ROCKETTROOPER
				|| cent->currentState.botclass == BCLASS_MANDOLORIAN
				|| cent->currentState.botclass == BCLASS_MANDOLORIAN1
				|| cent->currentState.botclass == BCLASS_MANDOLORIAN2)
			{
				ent.shaderRGBA[0] = 85;
				ent.shaderRGBA[1] = 155;
				ent.shaderRGBA[2] = 210;
			}
			else
			{
				ent.shaderRGBA[0] = 80;
				ent.shaderRGBA[1] = 80;
				ent.shaderRGBA[2] = 200;
				ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
			}
		}
		else
		{
			// Not a team game
			if (cg.snap->ps.zoomMode == 2)
			{
				// binoculars see orange
				ent.shaderRGBA[0] = 255;
				ent.shaderRGBA[1] = 128;
				ent.shaderRGBA[2] = 0;
				ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
			}
			else
			{
				if (cent->currentState.botclass == BCLASS_DESANN
					|| cent->currentState.botclass == BCLASS_UNSTABLESABER
					|| cent->currentState.botclass == BCLASS_SHADOWTROOPER
					|| cent->currentState.botclass == BCLASS_TAVION
					|| cent->currentState.botclass == BCLASS_ALORA
					|| cent->currentState.botclass == BCLASS_REBORN)
				{
					ent.shaderRGBA[0] = 255;
					ent.shaderRGBA[1] = 120;
					ent.shaderRGBA[2] = 255;
					ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
				}
				else if (cent->currentState.botclass == BCLASS_SBD
					|| cent->currentState.botclass == BCLASS_ASSASSIN_DROID
					|| cent->currentState.botclass == BCLASS_BATTLEDROID
					|| cent->currentState.botclass == BCLASS_DROIDEKA
					|| cent->currentState.botclass == BCLASS_SABER_DROID)
				{
					ent.shaderRGBA[0] = 100;
					ent.shaderRGBA[1] = 90;
					ent.shaderRGBA[2] = 160;
				}
				else if (cent->currentState.botclass == BCLASS_JEDI
					|| cent->currentState.botclass == BCLASS_JEDITRAINER
					|| cent->currentState.botclass == BCLASS_JEDIMASTER
					|| cent->currentState.botclass == BCLASS_LUKE
					|| cent->currentState.botclass == BCLASS_KYLE
					|| cent->currentState.botclass == BCLASS_RAY)
				{
					ent.shaderRGBA[0] = 0;
					ent.shaderRGBA[1] = 120;
					ent.shaderRGBA[2] = 0;
				}
				else if (cent->currentState.botclass == BCLASS_R2D2
					|| cent->currentState.botclass == BCLASS_R5D2
					|| cent->currentState.botclass == BCLASS_PROTOCOL)
				{
					ent.shaderRGBA[0] = 255;
					ent.shaderRGBA[1] = 255;
					ent.shaderRGBA[2] = 230;
				}
				else if (cent->currentState.botclass == BCLASS_JAN)
				{
					ent.shaderRGBA[0] = 125;
					ent.shaderRGBA[1] = 255;
					ent.shaderRGBA[2] = 230;
				}
				else if (cent->currentState.botclass == BCLASS_BOBAFETT
					|| cent->currentState.botclass == BCLASS_ROCKETTROOPER
					|| cent->currentState.botclass == BCLASS_MANDOLORIAN
					|| cent->currentState.botclass == BCLASS_MANDOLORIAN1
					|| cent->currentState.botclass == BCLASS_MANDOLORIAN2)
				{
					ent.shaderRGBA[0] = 85;
					ent.shaderRGBA[1] = 155;
					ent.shaderRGBA[2] = 210;
				}
				else
				{
					ent.shaderRGBA[0] = 80;
					ent.shaderRGBA[1] = 80;
					ent.shaderRGBA[2] = 200;
					ent.renderfx |= RF_MINLIGHT | RF_NODEPTH;
				}
			}
		}

		//only level 2+ can see players through walls
		if (cg.snap->ps.fd.forcePowerLevel[FP_SEE] < FORCE_LEVEL_2)
		{
			ent.renderfx &= ~RF_NODEPTH;
		}
		ent.renderfx &= ~RF_RGB_TINT;
		ent.renderfx &= ~RF_FORCE_ENT_ALPHA;
		ent.customShader = cgs.media.sightShell;

		trap->R_AddRefEntityToScene(&ent);
	}

	if (debugBB.integer)
	{
		CG_CreateBBRefEnts(s1, cent->lerpOrigin);
	}
}

/*
==================
CG_Speaker

Speaker entities can automatically play sounds
==================
*/
static void CG_Speaker(centity_t* cent)
{
	if (cent->currentState.trickedentindex)
	{
		CG_S_StopLoopingSound(cent->currentState.number, -1);
	}
#endif
	if (!cent->currentState.clientNum)
	{
		// FIXME: use something other than clientNum...
		return; // not auto triggering
	}

	if (cg.time < cent->miscTime)
	{
		return;
	}

#ifdef SP_GAME
	cgi_S_StartSound(nullptr, cent->currentState.number, CHAN_ITEM, cgs.sound_precache[cent->currentState.eventParm]);

	//	ent->s.frame = ent->wait * 10;
	//	ent->s.clientNum = ent->random * 10;
	cent->miscTime = static_cast<int>(cg.time + cent->currentState.frame * 100 + cent->currentState.clientNum * 100 *
		Q_flrand(-1.0f, 1.0f));
}

// a soft glow around a small thing on the ground or in the air, slowly pulsing, and its light on what is near it
// (2026-12-22: red on a thrown thermal detonator, green on a shadowtrooper's force crystal)
constexpr auto FORCE_CRYSTAL_MIDDLE = 3.0f; // its middle over its origin, which is at its foot
constexpr auto GLOW_PULSE_SPEED = 0.006f; // of cg.time: about one pulse a second
#else
	trap->S_StartSound(NULL, cent->currentState.number, CHAN_ITEM, cgs.gameSounds[cent->currentState.eventParm]);

	//	ent->s.frame = ent->wait * 10;
	//	ent->s.clientNum = ent->random * 10;
	cent->miscTime = cg.time + cent->currentState.frame * 100 + cent->currentState.clientNum * 100 *
		Q_flrand(-1.0f, 1.0f);
}

static qboolean CG_GreyItem(const int type, const int tag, const int pl_side)
{
	if (type == IT_POWERUP &&
		(tag == PW_FORCE_ENLIGHTENED_LIGHT || tag == PW_FORCE_ENLIGHTENED_DARK))
	{
		if (pl_side == FORCE_LIGHTSIDE)
		{
			if (tag == PW_FORCE_ENLIGHTENED_DARK)
			{
				return qtrue;
			}
		}
		else if (pl_side == FORCE_DARKSIDE)
		{
			if (tag == PW_FORCE_ENLIGHTENED_LIGHT)
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}

// (2026-12-22) the first player's hilt for a saber the map laid down (CG_Item). An instance of its own: his ghoul2Weapons are
// bolted to a hand and are not drawn on their own. It is freed with the item's other models (CG_DestroyAllGhoul2)
static void* CG_LaidSaberHilt(itemInfo_t* info)
{
	static char model[MAX_QPATH];
	const clientInfo_t* ci = &cgs.clientinfo[0];

	if (!ci->infoValid || !ci->saber[0].model[0])
	{
		return info->g2Models[0];
	}
	if (info->g2Models[1] && Q_stricmp(model, ci->saber[0].model) != 0)
	{
		trap->G2API_CleanGhoul2Models(&info->g2Models[1]); // (he took another)
		info->g2Models[1] = NULL;
	}
	if (!info->g2Models[1])
	{
		Q_strncpyz(model, ci->saber[0].model, sizeof model);
		if (trap->G2API_InitGhoul2Model(&info->g2Models[1], model, 0, ci->saber[0].skin, 0, 0, 0) < 0)
		{
			info->g2Models[1] = NULL;
		}
		else if (ci->saber[0].skin)
		{
			trap->G2API_SetSkin(info->g2Models[1], 0, ci->saber[0].skin, ci->saber[0].skin);
		}
	}
	return info->g2Models[1] ? info->g2Models[1] : info->g2Models[0];
}

// a soft glow around a small thing on the ground or in the air, slowly pulsing, and its light on what is near it
// (2026-12-22: red on a thrown thermal detonator, green on a shadowtrooper's force crystal)
#define FORCE_CRYSTAL_MIDDLE	3.0f	// its middle over its origin, which is at its foot
#define GLOW_PULSE_SPEED	0.006f	// of cg.time: about one pulse a second
#endif

static void CG_AddPulsingGlow(const vec3_t origin, const float radius, const float light, const qhandle_t shader,
	const float r, const float g, const float b)
{
	refEntity_t glow = SHR_ZERO;
	const float pulse = 0.8f + 0.2f * sin(cg.time * GLOW_PULSE_SPEED);
	const byte bright = (byte)(255.0f * pulse);

	VectorCopy(origin, glow.origin);
	glow.reType = RT_SPRITE;
	glow.radius = radius * pulse;
	glow.customShader = shader;
	glow.shaderRGBA[0] = glow.shaderRGBA[1] = glow.shaderRGBA[2] = bright;
	glow.shaderRGBA[3] = 255;
	cgi_R_AddRefEntityToScene(&glow);
	cgi_R_AddLightToScene(origin, light * pulse, r, g, b);
}

/*
==================
CG_Item
==================
*/
#ifdef SP_GAME
static void CG_Item(centity_t* cent)
{
	// SAFETY FIX: cent or cent->gent may be NULL
	if (cent == NULL || cent->gent == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "CG_Item: NULL cent or cent->gent\n");
		return;
	}

	refEntity_t ent = {};

	const entityState_t* es = &cent->currentState;
	if (es->modelindex >= bg_numItems)
	{
		CG_Error("Bad item index %i on entity", es->modelindex);
	}

	// if set to invisible, skip
	if ((!es->modelindex && !cent->gent->ghoul2.IsValid()) || (es->eFlags & EF_NODRAW))
	{
		return;
	}

	if (!cent->gent->inuse)
	{
		return;
	}

	const gitem_t* item = &bg_itemlist[es->modelindex];

	if (cg_simpleItems.integer)
	{
		memset(&ent, 0, sizeof(ent));
		ent.reType = RT_SPRITE;
		VectorCopy(cent->lerpOrigin, ent.origin);
		ent.origin[2] += 16;
		ent.radius = 14;
		ent.customShader = cg_items[es->modelindex].icon;
		ent.shaderRGBA[0] = ent.shaderRGBA[1] = ent.shaderRGBA[2] = ent.shaderRGBA[3] = 255;
		ent.renderfx |= RF_FORCE_ENT_ALPHA;
		cgi_R_AddRefEntityToScene(&ent);
		return;
	}

	memset(&ent, 0, sizeof(ent));

	if (item->giType == IT_HOLOCRON)
	{
		const float scale = 0.005f + cent->currentState.number * 0.00001f;
		cent->lerpOrigin[2] += 4 + cos((cg.time + 1000) * scale) * 3 + 8;
	}

	if (item->giType == IT_HOLOCRON)
	{
		VectorCopy(cg.autoAngles, cent->lerpAngles);
		AxisCopy(cg.autoAxis, ent.axis);
	}

	vec3_t spin_angles = {};
	VectorCopy(cent->gent->s.angles, spin_angles);

	if (cent->gent->ghoul2.IsValid() && cent->gent->ghoul2.size())
	{
		ent.hModel = cgs.model_draw[0];
	}
	else
	{
		ent.hModel = cg_items[es->modelindex].models;
	}

	CG_SetGhoul2Info(&ent, cent);

	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(cent->lerpOrigin, ent.oldorigin);

	ent.nonNormalizedAxes = qfalse;

	if (cent->gent->spawnflags & 16)
	{
		if (item->giType == IT_WEAPON && item->giTag == WP_SABER)
		{
			if (cent->gent->random)
			{
				spin_angles[PITCH] += cent->gent->random;
			}
			else
			{
				spin_angles[PITCH] -= 20;
			}
		}
		else
		{
			spin_angles[PITCH] -= 75;
		}
	}

	if (item->giType != IT_HOLOCRON)
	{
		AnglesToAxis(spin_angles, ent.axis);
	}

	cgi_R_AddRefEntityToScene(&ent);

	if ((cg.snap->ps.forcePowersActive & (1 << FP_SEE)) &&
		cg.snap->ps.clientNum != cent->currentState.number &&
		CG_PlayerCanSeeCent(cent))
	{
		CG_AddForceSightShell(&ent, cent);
	}

	if (item->giType == IT_AMMO && item->giTag == AMMO_FORCE)
	{
		// the force crystal
		vec3_t middle = {};

		VectorCopy(ent.origin, middle);
		middle[2] += FORCE_CRYSTAL_MIDDLE;
		CG_AddPulsingGlow(middle, 12.0f, 90.0f, cgi_R_RegisterShader("gfx/effects/sabers/green_glow"), 0.2f, 1.0f, 0.2f);
	}

	if (item->giType == IT_WEAPON &&
		item->giTag == WP_SABER &&
		!(cent->gent->spawnflags & 64))
	{
		ent.customShader = cgi_R_RegisterShader("gfx/effects/solidWhite_cull");
		ent.renderfx = RF_RGB_TINT;
		const float wv = sin(cg.time * 0.002f) * 0.08f + 0.2f;
		ent.shaderRGBA[0] = ent.shaderRGBA[1] = wv * 255;
		ent.shaderRGBA[2] = 0;
		cgi_R_AddRefEntityToScene(&ent);

		for (int i = -4; i < 10; i++)
		{
			vec3_t org = {};
			VectorMA(ent.origin, -i, ent.axis[2], org);

			FX_AddSprite(org, NULL, NULL, 10.0f, wv * 0.5f, wv * 0.5f,
				0.0f, 0.0f, 1.0f,
				cgs.media.yellowDroppedSaberShader,
				0x08000000);
		}

		cgi_R_AddLightToScene(ent.origin, wv * 100, 1.0f, 1.0f, 0.0f);
	}
}

//============================================================================

/*
===============
CG_Missile
===============
*/
static void CG_Missile(centity_t* cent)
{
	refEntity_t ent = {};

	if (!cent->gent->inuse)
		return;

	entityState_t* s1 = &cent->currentState;
	if (s1->weapon >= WP_NUM_WEAPONS)
	{
		s1->weapon = 0;
	}

	if (cent->currentState.eFlags2 & EF2_RADAROBJECT)
	{
		CG_AddRadarEnt(cent);
	}

	const weaponInfo_t* weapon = &cg_weapons[s1->weapon];
	const weaponData_t* w_data = &weaponData[s1->weapon];

	if (s1->pos.trType != TR_INTERPOLATE)
	{
		// calculate the axis
		VectorCopy(s1->angles, cent->lerpAngles);
	}

	if (s1->weaponVariant && !s1->otherentityNum2 && !(s1->powerups & 1 << PW_FORCE_PROJECTILE)
		&& CG_WeaponVariantMissile(cent))
	{
		return; // weapon variants (2026-10-31): an SJE gun's shot, with its own effect
	}

	if (s1->otherentityNum2 && (g_vehWeaponInfo[s1->otherentityNum2].iShotFX || g_vehWeaponInfo[s1->otherentityNum2].
		iModel))
	{
		vec3_t forward = {};

		if (s1->eFlags & EF_USE_ANGLEDELTA)
		{
			AngleVectors(cent->currentState.angles, forward, nullptr, nullptr);
		}
		else
		{
			if (VectorNormalize2(cent->gent->s.pos.trDelta, forward) == 0.0f)
			{
				if (VectorNormalize2(s1->pos.trDelta, forward) == 0.0f)
				{
					forward[2] = 1.0f;
				}
			}
		}

		// hack the scale of the forward vector if we were just fired or bounced...this will shorten up the tail for a split second so tails don't clip so harshly
		int dif = cg.time - cent->gent->s.pos.trTime;

		if (dif < 75)
		{
			if (dif < 0)
			{
				dif = 0;
			}

			const float scale = dif / 75.0f * 0.95f + 0.05f;

			VectorScale(forward, scale, forward);
		}

		CG_PlayEffectID(g_vehWeaponInfo[s1->otherentityNum2].iShotFX, cent->lerpOrigin, forward);
		if (g_vehWeaponInfo[s1->otherentityNum2].iLoopSound)
		{
			vec3_t velocity = {};
			EvaluateTrajectoryDelta(&cent->currentState.pos, cg.time, velocity);
			if (cgs.sound_precache[g_vehWeaponInfo[s1->otherentityNum2].iLoopSound] != NULL_SFX)
			{
				cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, velocity,
					cgs.sound_precache[g_vehWeaponInfo[s1->otherentityNum2].iLoopSound]);
			}
		}
		//add custom model
		if (!g_vehWeaponInfo[s1->otherentityNum2].iModel)
		{
			return;
		}
	}
	else if (s1->powerups & 1 << PW_FORCE_PROJECTILE)
	{
		if (s1->weapon == WP_CONCUSSION)
		{
			FX_DestructionProjectileThink(cent);
			cgi_R_AddLightToScene(cent->lerpOrigin, 125, 1.0f, 0.25f, 0.75f);
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, cgs.media.destructionSound);
			return;
		}
		if (s1->weapon == WP_ROCKET_LAUNCHER)
		{
			FX_BlastProjectileThink(cent);
			cgi_R_AddLightToScene(cent->lerpOrigin, 125, 1.0f, 0.65f, 0.0f);
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, cgs.media.blastSound);
			return;
		}
		if (s1->weapon == WP_DISRUPTOR)
		{
			FX_StrikeProjectileThink(cent);
			cgi_R_AddLightToScene(cent->lerpOrigin, 125, 1.0f, 0.65f, 0.0f);
			return;
		}
	}
	else if (cent->gent->alt_fire)
	{
		// add trails
		if (weapon->alt_missileTrailFunc)
			weapon->alt_missileTrailFunc(cent, weapon);

		// add dynamic light
		if (w_data->alt_missileDlight)
			cgi_R_AddLightToScene(cent->lerpOrigin, w_data->alt_missileDlight,
				w_data->alt_missileDlightColor[0], w_data->alt_missileDlightColor[1],
				w_data->alt_missileDlightColor[2]);

		// add missile sound
		if (weapon->alt_missileSound)
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->alt_missileSound);

		//Don't draw something without a model
		if (weapon->alt_missileModel == NULL_HANDLE)
			return;
	}
	else
	{
		// add trails
		if (weapon->missileTrailFunc)
			weapon->missileTrailFunc(cent, weapon);

		// add dynamic light
		if (w_data->missileDlight)
			cgi_R_AddLightToScene(cent->lerpOrigin, w_data->missileDlight,
				w_data->missileDlightColor[0], w_data->missileDlightColor[1],
				w_data->missileDlightColor[2]);

		// add missile sound
		if (weapon->missileSound)
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->missileSound);

		//Don't draw something without a model
		if (weapon->missileModel == NULL_HANDLE)
			return;
	}

	// create the render entity
	memset(&ent, 0, sizeof ent);
	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(cent->lerpOrigin, ent.oldorigin);

	CG_SetGhoul2Info(&ent, cent);

	if (s1->weapon == WP_STUN_BATON)
	{
		orientation_t lerped = {};

		vec3_t start = {};
		vec3_t end = {};
		vec3_t r_hand_pos{};
		vec3_t BLUER = { 0.0f, 0.0f, 1.0f };

		mdxaBone_t mat = {};

		// lerp the tag
		cgi_R_LerpTag(&lerped, weapon->missileModel, 0, 0, 1.0, "tag_extrem");

		VectorCopy(cent->lerpOrigin, end);
		for (const float i : lerped.origin)
		{
			VectorMA(end, i, s1->angles, end);
		}

		const centity_t* parent = &cg_entities[s1->otherEntityNum];
		gi.G2API_GetBoltMatrix(parent->gent->ghoul2, 1, 0, &mat, parent->lerpAngles, parent->lerpOrigin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);

		r_hand_pos[0] = mat.matrix[0][3];
		r_hand_pos[1] = mat.matrix[1][3];
		r_hand_pos[2] = mat.matrix[2][3];

		gi.G2API_GiveMeVectorFromMatrix(mat, ORIGIN, start);

		FX_AddLine(start, end, 0.1f, 0.5f, 0.0f, BLUER, BLUER, 300, cgi_R_RegisterShader("gfx/effects/blueline"), 0);

		CG_StunStartpoint(end);
	}

	if (s1->weapon == WP_MELEE)
	{
		orientation_t lerped = {};

		vec3_t start = {};
		vec3_t end = {};

		mdxaBone_t mat = {};

		// lerp the tag grapple
		cgi_R_LerpTag(&lerped, weapon->missileModel, 0, 0, 1.0, "tag_extrem");

		VectorCopy(cent->lerpOrigin, end);
		for (const float i : lerped.origin)
		{
			VectorMA(end, i, s1->angles, end);
		}

		const centity_t* parent = &cg_entities[s1->otherEntityNum];
		gi.G2API_GetBoltMatrix(parent->gent->ghoul2, 1, 0, &mat, parent->lerpAngles, parent->lerpOrigin, cg.time,
			cgs.model_draw, cent->currentState.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(mat, ORIGIN, start);

		vec4_t v4DKGREY2 = { 0.15f, 0.15f, 0.15f };

		FX_AddLine(start, end, 0.5f, 0.0f, 0.5f, v4DKGREY2, v4DKGREY2, 15, cgi_R_RegisterShader("gfx/misc/whiteline2"), FX_SIZE_LINEAR2);

		CG_GrappleStartpoint(end);
	}

	if (s1->weapon == WP_THERMAL)
	{
		CG_AddPulsingGlow(ent.origin, 12.0f, 90.0f, cgi_R_RegisterShader("gfx/effects/sabers/red_glow"), 1.0f, 0.15f, 0.1f);
	}

	// flicker between two skins
	ent.skinNum = cg.clientFrame & 1;
	ent.renderfx = RF_NOSHADOW;

	if (s1->otherentityNum2 && g_vehWeaponInfo[s1->otherentityNum2].iModel && cgs.model_draw[g_vehWeaponInfo[s1->
		otherentityNum2].iModel] != NULL_HANDLE)
		ent.hModel = cgs.model_draw[g_vehWeaponInfo[s1->otherentityNum2].iModel];
	else if (cent->gent->alt_fire)
		ent.hModel = weapon->alt_missileModel;
	else
		ent.hModel = weapon->missileModel;

	// spin as it moves
	if (s1->apos.trType != TR_INTERPOLATE)
	{
		// convert direction of travel into axis
		if (VectorNormalize2(s1->pos.trDelta, ent.axis[0]) == 0)
		{
			ent.axis[0][2] = 1;
		}
		if (s1->pos.trType != TR_STATIONARY)
		{
			if (s1->eFlags & EF_MISSILE_STICK)
				RotateAroundDirection(ent.axis, cg.time * 0.5f); //Did this so regular missiles don't get broken
			else
				RotateAroundDirection(ent.axis, cg.time * 0.25f); //JFM:FLOAT FIX
		}
		else
		{
			if (s1->eFlags & EF_MISSILE_STICK)
				RotateAroundDirection(ent.axis, static_cast<float>(s1->pos.trTime) * 0.5f);
			else
				RotateAroundDirection(ent.axis, static_cast<float>(s1->time));
		}
	}
	else
	{
		AnglesToAxis(cent->lerpAngles, ent.axis);
	}

	// add to refresh list, possibly with quad glow
	CG_AddRefEntityWithPowerups(&ent, s1->powerups, nullptr);

	if (cg.snap->ps.forcePowersActive & 1 << FP_SEE
		&& cg.snap->ps.clientNum != cent->currentState.number
		&& CG_PlayerCanSeeCent(cent))
	{
		//so player can see dark missiles/explosives
		if (s1->weapon == WP_THERMAL
			|| s1->weapon == WP_DET_PACK
			|| s1->weapon == WP_TRIP_MINE
			|| s1->eFlags & EF_FORCE_VISIBLE)
		{
			//really, we only need to do this for things like thermals, detpacks and tripmines, no?
			CG_AddForceSightShell(&ent, cent);
		}
	}
}

/*
===============
CG_Mover
===============
*/

constexpr auto DOOR_OPENING = 1;
constexpr auto DOOR_CLOSING = 2;
constexpr auto DOOR_OPEN = 3;
constexpr auto DOOR_CLOSED = 4;
#else
static void CG_Item(centity_t* cent)
{
	refEntity_t ent = { 0 };
	entityState_t* es = NULL;
	gitem_t* item = NULL;
	int msec = 0;
	weaponInfo_t* wi = NULL;

	es = &cent->currentState;
	if (es->modelIndex >= bg_numItems)
	{
		trap->Error(ERR_DROP, "Bad item index %i on entity", es->modelIndex);
	}

	/*
	Ghoul2 Insert Start
	*/

	if (es->eFlags & EF_NODRAW && es->eFlags & EF_ITEMPLACEHOLDER)
	{
		es->eFlags &= ~EF_NODRAW;
	}

	if (!es->modelIndex)
	{
		return;
	}

	item = &bg_itemlist[es->modelIndex];

	if (item->giType == IT_WEAPON && es->generic1 == 1 && !es->powerups && cgs.gametype == GT_SINGLE_PLAYER)
	{
		// (2026-12-22) an SP map's item without a glow (ITMSF_NOGLOW) is scenery: it lies as the map laid it, in its own
		// size, a saber with the hilt of the first player's (sabertype "player"), as in SP. In MP's show - light cone,
		// turning, half as big again - the hilt on the seat next to Jaden stood in the picture through all of yavin1's opening
		if (es->eFlags & EF_NODRAW)
		{
			return;
		}
		memset(&ent, 0, sizeof ent);
		VectorCopy(es->angles, cent->lerpAngles);
		AnglesToAxis(cent->lerpAngles, ent.axis);
		VectorCopy(cent->lerpAngles, ent.angles);
		VectorCopy(cent->lerpOrigin, ent.origin);
		VectorCopy(cent->lerpOrigin, ent.oldorigin);
		ent.hModel = cg_items[es->modelIndex].models[0];
		ent.ghoul2 = item->giTag == WP_SABER ? CG_LaidSaberHilt(&cg_items[es->modelIndex]) : cg_items[es->modelIndex].g2Models[0];
		ent.radius = cg_items[es->modelIndex].radius[0];
		trap->R_AddRefEntityToScene(&ent);
		return;
	}

	if ((item->giType == IT_WEAPON || item->giType == IT_POWERUP) &&
		!(cent->currentState.eFlags & EF_DROPPEDWEAPON) &&
		!cg_simpleItems.integer)
	{
		vec3_t u_norm = { 0 };
		qboolean do_grey = qfalse;

		VectorClear(u_norm);

		u_norm[2] = 1;

		memset(&ent, 0, sizeof ent);

		ent.customShader = 0;
		VectorCopy(cent->lerpOrigin, ent.origin);
		VectorCopy(cent->currentState.angles, cent->lerpAngles);
		AnglesToAxis(cent->lerpAngles, ent.axis);
		ent.hModel = cgs.media.itemHoloModel;

		do_grey = CG_GreyItem(item->giType, item->giTag, cg.snap->ps.fd.forceSide);

		if (do_grey)
		{
			ent.renderfx |= RF_RGB_TINT;

			ent.shaderRGBA[0] = 150;
			ent.shaderRGBA[1] = 150;
			ent.shaderRGBA[2] = 150;
		}

		trap->R_AddRefEntityToScene(&ent);

		if (!do_grey)
		{
			trap->FX_PlayEffectID(cgs.effects.itemCone, ent.origin, u_norm, -1, -1, qfalse);
		}
	}

	// if set to invisible, skip
	if (es->eFlags & EF_NODRAW)
	{
		return;
	}
	/*
	Ghoul2 Insert End
	*/

	if (cg_simpleItems.integer && item->giType != IT_TEAM)
	{
		memset(&ent, 0, sizeof ent);
		ent.reType = RT_SPRITE;
		VectorCopy(cent->lerpOrigin, ent.origin);
		ent.radius = 14;
		ent.customShader = cg_items[es->modelIndex].icon;
		ent.shaderRGBA[0] = 255;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 255;

		ent.origin[2] += 16;

		if (item->giType != IT_POWERUP || item->giTag != PW_FORCE_BOON || item->giTag != PW_GALAK_SHIELD)
		{
			ent.renderfx |= RF_FORCE_ENT_ALPHA;
		}

		if (es->eFlags & EF_ITEMPLACEHOLDER)
		{
			if (item->giType == IT_POWERUP && item->giTag == PW_FORCE_BOON || item->giTag == PW_GALAK_SHIELD)
			{
				return;
			}
			ent.shaderRGBA[0] = 200;
			ent.shaderRGBA[1] = 200;
			ent.shaderRGBA[2] = 200;
			ent.shaderRGBA[3] = 150 + sin(cg.time * 0.01) * 30;
		}
		else
		{
			ent.shaderRGBA[3] = 255;
		}

		if (CG_GreyItem(item->giType, item->giTag, cg.snap->ps.fd.forceSide))
		{
			ent.shaderRGBA[0] = 100;
			ent.shaderRGBA[1] = 100;
			ent.shaderRGBA[2] = 100;

			ent.shaderRGBA[3] = 200;

			if (item->giTag == PW_FORCE_ENLIGHTENED_LIGHT)
			{
				ent.customShader = trap->R_RegisterShader("gfx/misc/mp_light_enlight_disable");
			}
			else
			{
				ent.customShader = trap->R_RegisterShader("gfx/misc/mp_dark_enlight_disable");
			}
		}
		trap->R_AddRefEntityToScene(&ent);
		return;
	}

	if ((item->giType == IT_WEAPON || item->giType == IT_POWERUP) &&
		!(cent->currentState.eFlags & EF_DROPPEDWEAPON))
	{
		cent->lerpOrigin[2] += 16;
	}

	if ((!(cent->currentState.eFlags & EF_DROPPEDWEAPON) || item->giType == IT_POWERUP) &&
		(item->giType == IT_WEAPON || item->giType == IT_POWERUP))
	{
		float scale = 0.0f;
		// items bob up and down continuously
		scale = 0.005 + cent->currentState.number * 0.00001;
		cent->lerpOrigin[2] += 4 + cos((cg.time + 1000) * scale) * 4;
	}
	else
	{
		if (item->giType == IT_HOLDABLE)
		{
			if (item->giTag == HI_SEEKER)
			{
				cent->lerpOrigin[2] += 5;
			}
			if (item->giTag == HI_SHIELD)
			{
				cent->lerpOrigin[2] += 2;
			}
			if (item->giTag == HI_BINOCULARS)
			{
				cent->lerpOrigin[2] += 2;
			}
		}
		if (item->giType == IT_HEALTH)
		{
			cent->lerpOrigin[2] += 2;
		}
		if (item->giType == IT_ARMOR)
		{
			if (item->quantity == 100)
			{
				cent->lerpOrigin[2] += 7;
			}
		}
	}

	memset(&ent, 0, sizeof ent);

	if ((!(cent->currentState.eFlags & EF_DROPPEDWEAPON) || item->giType == IT_POWERUP) &&
		(item->giType == IT_WEAPON || item->giType == IT_POWERUP))
	{
		//only weapons and powerups rotate now
		// autorotate at one of two speeds
		VectorCopy(cg.autoAngles, cent->lerpAngles);
		AxisCopy(cg.autoAxis, ent.axis);
	}
	else
	{
		VectorCopy(cent->currentState.angles, cent->lerpAngles);
		AnglesToAxis(cent->lerpAngles, ent.axis);
	}

	wi = NULL;
	// the weapons have their origin where they attatch to player
	// models, so we need to offset them or they will rotate
	// eccentricly
	if (!(cent->currentState.eFlags & EF_DROPPEDWEAPON))
	{
		if (item->giType == IT_WEAPON)
		{
			wi = &cg_weapons[item->giTag];
			cent->lerpOrigin[0] -=
				wi->weaponMidpoint[0] * ent.axis[0][0] +
				wi->weaponMidpoint[1] * ent.axis[1][0] +
				wi->weaponMidpoint[2] * ent.axis[2][0];
			cent->lerpOrigin[1] -=
				wi->weaponMidpoint[0] * ent.axis[0][1] +
				wi->weaponMidpoint[1] * ent.axis[1][1] +
				wi->weaponMidpoint[2] * ent.axis[2][1];
			cent->lerpOrigin[2] -=
				wi->weaponMidpoint[0] * ent.axis[0][2] +
				wi->weaponMidpoint[1] * ent.axis[1][2] +
				wi->weaponMidpoint[2] * ent.axis[2][2];

			cent->lerpOrigin[2] += 8; // an extra height boost
		}
	}
	else
	{
		wi = &cg_weapons[item->giTag];

		switch (item->giTag)
		{
		case WP_BLASTER:
			cent->lerpOrigin[2] -= 12;
			break;
		case WP_DISRUPTOR:
			cent->lerpOrigin[2] -= 13;
			break;
		case WP_BOWCASTER:
			cent->lerpOrigin[2] -= 16;
			break;
		case WP_REPEATER:
		case WP_Z6_ROTARY_CANNON:
			cent->lerpOrigin[2] -= 12;
			break;
		case WP_DEMP2:
			cent->lerpOrigin[2] -= 10;
			break;
		case WP_FLECHETTE:
			cent->lerpOrigin[2] -= 6;
			break;
		case WP_ROCKET_LAUNCHER:
			cent->lerpOrigin[2] -= 11;
			break;
		case WP_THERMAL:
			cent->lerpOrigin[2] -= 12;
			break;
		case WP_TRIP_MINE:
			cent->lerpOrigin[2] -= 16;
			break;
		case WP_DET_PACK:
			cent->lerpOrigin[2] -= 16;
			break;
		default:
			cent->lerpOrigin[2] -= 8;
			break;
		}
	}

	ent.hModel = cg_items[es->modelIndex].models[0];
	/*
	Ghoul2 Insert Start
	*/
	ent.ghoul2 = cg_items[es->modelIndex].g2Models[0];
	ent.radius = cg_items[es->modelIndex].radius[0];
	VectorCopy(cent->lerpAngles, ent.angles);
	/*
	Ghoul2 Insert End
	*/
	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(cent->lerpOrigin, ent.oldorigin);

	ent.nonNormalizedAxes = qfalse;

	// if just respawned, slowly scale up

	msec = cg.time - cent->miscTime;

	if (CG_GreyItem(item->giType, item->giTag, cg.snap->ps.fd.forceSide))
	{
		ent.renderfx |= RF_RGB_TINT;

		ent.shaderRGBA[0] = 150;
		ent.shaderRGBA[1] = 150;
		ent.shaderRGBA[2] = 150;

		ent.renderfx |= RF_FORCE_ENT_ALPHA;

		ent.shaderRGBA[3] = 200;

		if (item->giTag == PW_FORCE_ENLIGHTENED_LIGHT)
		{
			ent.customShader = trap->R_RegisterShader("gfx/misc/mp_light_enlight_disable");
		}
		else
		{
			ent.customShader = trap->R_RegisterShader("gfx/misc/mp_dark_enlight_disable");
		}

		trap->R_AddRefEntityToScene(&ent);
		return;
	}

	if (es->eFlags & EF_ITEMPLACEHOLDER) // item has been picked up
	{
		if (es->eFlags & EF_DEAD) // if item had been droped, don't show at all
			return;

		ent.renderfx |= RF_RGB_TINT;
		ent.shaderRGBA[0] = 0;
		ent.shaderRGBA[1] = 200;
		ent.shaderRGBA[2] = 85;
		ent.customShader = cgs.media.itemRespawningPlaceholder;
	}

	// increase the size of the weapons when they are presented as items
	if (item->giType == IT_WEAPON)
	{
		VectorScale(ent.axis[0], 1.5, ent.axis[0]);
		VectorScale(ent.axis[1], 1.5, ent.axis[1]);
		VectorScale(ent.axis[2], 1.5, ent.axis[2]);
		ent.nonNormalizedAxes = qtrue;
		//trap->S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, cgs.media.weaponHoverSound );
	}

	if (!(cent->currentState.eFlags & EF_DROPPEDWEAPON) &&
		(item->giType == IT_WEAPON || item->giType == IT_POWERUP))
	{
		ent.renderfx |= RF_MINLIGHT;
	}

	if (item->giType != IT_TEAM && msec >= 0 && msec < ITEM_SCALEUP_TIME && !(es->eFlags & EF_ITEMPLACEHOLDER) && !(es->
		eFlags & EF_DROPPEDWEAPON))
	{
		// if just respawned, fade in, but don't do this for flags.
		float alpha = 0.0f;
		int a = 0;

		alpha = (float)msec / ITEM_SCALEUP_TIME;
		a = alpha * 255.0;
		if (a <= 0)
			a = 1;

		ent.shaderRGBA[3] = a;
		if (item->giType != IT_POWERUP || item->giTag != PW_FORCE_BOON || item->giTag != PW_GALAK_SHIELD)
		{
			//boon model uses a different blending mode for the sprite inside and doesn't look proper with this method
			ent.renderfx |= RF_FORCE_ENT_ALPHA;
		}
		trap->R_AddRefEntityToScene(&ent);

		ent.renderfx &= ~RF_FORCE_ENT_ALPHA;

		// Now draw the static shader over it.
		// Alpha in over half the time, out over half.

		//alpha = sin(M_PI*alpha);
		a = alpha * 255.0;

		a = 255 - a;

		if (a <= 0)
			a = 1;
		if (a > 255)
			a = 255;

		ent.customShader = cgs.media.itemRespawningRezOut;

		/*
		ent.shaderRGBA[0] = 0;
		ent.shaderRGBA[1] = a;
		ent.shaderRGBA[2] = a-100;

		if (ent.shaderRGBA[2] < 0)
		{
			ent.shaderRGBA[2] = 0;
		}
		*/

		/*
		ent.shaderRGBA[0] =
		ent.shaderRGBA[1] =
		ent.shaderRGBA[2] = a;
		*/

		ent.renderfx |= RF_RGB_TINT;
		ent.shaderRGBA[0] = 0;
		ent.shaderRGBA[1] = 200;
		ent.shaderRGBA[2] = 85;

		trap->R_AddRefEntityToScene(&ent);
	}
	else
	{
		// add to refresh list  -- normal item
		if (item->giType == IT_TEAM &&
			(item->giTag == PW_REDFLAG || item->giTag == PW_BLUEFLAG))
		{
			ent.modelScale[0] = 0.7f;
			ent.modelScale[1] = 0.7f;
			ent.modelScale[2] = 0.7f;
			ScaleModelAxis(&ent);
		}
		trap->R_AddRefEntityToScene(&ent);
	}

	//rww - As far as I can see, this is useless.
	/*
	if (item->giType == IT_AMMO && item->giTag == AMMO_FORCE && !(es->eFlags & EF_ITEMPLACEHOLDER))
	{
		// the force crystal
		vec3_t middle = { 0 };

		VectorCopy(ent.origin, middle);
		middle[2] += FORCE_CRYSTAL_MIDDLE;
		CG_AddPulsingGlow(middle, 12.0f, 90.0f, cgs.media.greenSaberGlowShader, 0.2f, 1.0f, 0.2f);
	}

	if ( item->giType == IT_WEAPON && wi->barrelModel ) {
		refEntity_t	barrel;

		memset( &barrel, 0, sizeof( barrel ) );

		barrel.hModel = wi->barrelModel;

		VectorCopy( ent.lightingOrigin, barrel.lightingOrigin );
		barrel.shadowPlane = ent.shadowPlane;
		barrel.renderfx = ent.renderfx;

		barrel.customShader = ent.customShader;

		CG_PositionRotatedEntityOnTag( &barrel, &ent, wi->weaponModel, "tag_barrel" );

		AxisCopy( ent.axis, barrel.axis );
		barrel.nonNormalizedAxes = ent.nonNormalizedAxes;

		trap->R_AddRefEntityToScene( &barrel );
	}
	*/

	// accompanying rings / spheres for powerups
	if (!cg_simpleItems.integer)
	{
		vec3_t spin_angles = { 0 };

		VectorClear(spin_angles);

		if (item->giType == IT_HEALTH || item->giType == IT_POWERUP)
		{
			if ((ent.hModel = cg_items[es->modelIndex].models[1]) != 0)
			{
				if (item->giType == IT_POWERUP)
				{
					ent.origin[2] += 12;
					spin_angles[1] = (cg.time & 1023) * 360 / -1024.0f;
				}
				AnglesToAxis(spin_angles, ent.axis);

				trap->R_AddRefEntityToScene(&ent);
			}
		}

		if (item->giType == IT_POWERUP)
		{
			ent.origin[2] += 8;

			if (item->giTag == PW_FORCE_ENLIGHTENED_LIGHT || item->giTag == PW_FORCE_BOON || item->giTag ==
				PW_GALAK_SHIELD)
			{
				trap->R_AddLightToScene(ent.origin, 255.0, 1.0f, 1.0f, 1.0f); // Let there be volume light...
			}
			else if (item->giTag == PW_FORCE_ENLIGHTENED_DARK)
			{
				trap->R_AddLightToScene(ent.origin, 255.0, 1.0f, 0.2f, 0.2f); // Let there be volume light...
			}
		}
	}
}

//============================================================================

static void CG_CreateDistortionTrailPart(const centity_t* cent, const float scale, vec3_t pos)
{
	refEntity_t ent = { 0 };
	vec3_t ang = { 0 };

	if (!cg_renderToTextureFX.integer)
	{
		return;
	}
	memset(&ent, 0, sizeof ent);

	VectorCopy(pos, ent.origin);

	VectorSubtract(ent.origin, cg.refdef.vieworg, ent.axis[0]);
	const float v_len = VectorLength(ent.axis[0]);
	if (VectorNormalize(ent.axis[0]) <= 0.1f)
	{
		// Entity is right on vieworg.  quit.
		return;
	}

	VectorCopy(cent->lerpAngles, ang);
	ang[PITCH] += 90.0f;
	AnglesToAxis(ang, ent.axis);

	//radius must be a power of 2, and is the actual captured texture size
	if (v_len < 512)
	{
		ent.radius = 256;
	}
	else if (v_len < 1024)
	{
		ent.radius = 128;
	}
	else if (v_len < 2048)
	{
		ent.radius = 64;
	}
	else
	{
		ent.radius = 32;
	}

	ent.modelScale[0] = scale;
	ent.modelScale[1] = scale;
	ent.modelScale[2] = scale * 16.0f;
	ScaleModelAxis(&ent);

	ent.hModel = trap->R_RegisterModel("models/weapons2/merr_sonn/trailmodel.md3");
	ent.customShader = cgs.media.itemRespawningRezOut;

#if 1
	ent.renderfx = RF_DISTORTION | RF_FORCE_ENT_ALPHA;
	ent.shaderRGBA[0] = 255.0f;
	ent.shaderRGBA[1] = 255.0f;
	ent.shaderRGBA[2] = 255.0f;
	ent.shaderRGBA[3] = 100.0f;
#else //no alpha
	ent.renderfx = RF_DISTORTION;
#endif

	trap->R_AddRefEntityToScene(&ent);
}

/*
===============
CG_Missile
===============
*/
extern void CG_AddSaberBlade(centity_t* cent, centity_t* scent, int renderfx,
	int saberNum, int bladeNum, vec3_t origin, vec3_t angles, qboolean from_saber,
	qboolean dont_draw);
extern void CG_DoSaberLight(const saberInfo_t* saber, int cnum, int bnum);

// is it a thrown saber that is stuck in a body? (2026-12-22) CG_AddPacketEntities draws it after all the others - after
// its body, which it is placed by: with the lower number it was drawn first, one picture behind
static qboolean CG_SaberIsStuckInBody(const centity_t* cent)
{
	const entityState_t* s1 = &cent->currentState;
	return s1->eType == ET_MISSILE && s1->weapon == WP_SABER && s1->eFlags & EF_MISSILE_STICK
		&& !VectorCompare(s1->angles2, vec3_origin) && s1->otherentityNum2 >= 0 && s1->otherentityNum2 < ENTITYNUM_WORLD ? qtrue : qfalse;
}

// a thrown saber stuck in the body of the enemy it killed (server: EF_MISSILE_STICK, otherentityNum2 = the body,
// angles2 = the throw direction): put it on the body's chest bone every frame, so it follows the ragdoll - the hilt
// at the entry wound, the blade the way it flew, out the back
static void CG_SaberBodyStickPlace(centity_t* cent)
{
	const entityState_t* s1 = &cent->currentState;
	mdxaBone_t matrix = { 0 };
	vec3_t org = { 0 }, axis[3] = { 0 }, hilt = { 0 }, dir = { 0 };
	int i = 0;

	if (!(s1->eFlags & EF_MISSILE_STICK) || VectorCompare(s1->angles2, vec3_origin)
		|| s1->otherentityNum2 < 0 || s1->otherentityNum2 >= ENTITYNUM_WORLD)
	{
		cent->saberBodyStickSet = qfalse;
		return;
	}
	centity_t* body = &cg_entities[s1->otherentityNum2];
	body->saberStuckNoRag = qtrue; // no ragdoll for it (CG_RagDoll), DH 2026-11-01
	if (!body->ghoul2)
	{
		return;
	}
	int bolt = trap->G2API_AddBolt(body->ghoul2, 0, "thoracic");
	if (bolt < 0)
	{
		bolt = trap->G2API_AddBolt(body->ghoul2, 0, "lower_lumbar");
		if (bolt < 0)
		{
			return;
		}
	}
	// 2026-12-22: by the body as it was drawn in this frame, where it was drawn (CG_Player), its bones with the renderer's
	// smoothing. It went by the entity's place: a body of the physics that a grip holds hangs behind that (it is where the
	// grip leads its head to), the saber flew along beside it when it was swung left and right
	{
		vec3_t body_org = { 0 }, body_ang = { 0 };
		const qboolean as_drawn = body->drawnTime == cg.time ? qtrue : qfalse;
		if (as_drawn)
		{
			VectorCopy(body->drawnOrigin, body_org);
			VectorCopy(body->drawnAngles, body_ang);
			trap->G2API_BoltsAsDrawn(body->ghoul2, 0, qtrue);
		}
		else
		{// not drawn (out of sight): the angles and origin the ragdoll and the player model would use
			VectorCopy(body->lerpOrigin, body_org);
			CG_RagGripSwingPlace(body, body_org);
			CG_JoltRagPlace(body, body_org);
			VectorCopy(body->turAngles, body_ang);
		}
		trap->G2API_GetBoltMatrix(body->ghoul2, 0, bolt, &matrix, body_ang, body_org, cg.time,
			cgs.game_models, body->modelScale);
		if (as_drawn)
		{
			trap->G2API_BoltsAsDrawn(body->ghoul2, 0, qfalse);
		}
	}
	BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, org);
	BG_GiveMeVectorFromMatrix(&matrix, POSITIVE_X, axis[0]);
	BG_GiveMeVectorFromMatrix(&matrix, POSITIVE_Y, axis[1]);
	BG_GiveMeVectorFromMatrix(&matrix, POSITIVE_Z, axis[2]);
	for (i = 0; i < 3; i++)
	{
		VectorNormalize(axis[i]);
	}

	if (!cent->saberBodyStickSet || cent->saberBodyStickIn != s1->otherentityNum2
		|| !VectorCompare(cent->saberBodyStickThrow, s1->angles2)) // (thrown again while it was out of sight)
	{
		vec3_t rel = { 0 };
		VectorNormalize2(s1->angles2, dir);
		VectorMA(org, -10.0f, dir, hilt);
		VectorSubtract(hilt, org, rel);
		for (i = 0; i < 3; i++)
		{
			cent->saberBodyStickOfs[i] = DotProduct(rel, axis[i]);
			cent->saberBodyStickDir[i] = DotProduct(dir, axis[i]);
		}
		cent->saberBodyStickIn = s1->otherentityNum2;
		VectorCopy(s1->angles2, cent->saberBodyStickThrow);
		cent->saberBodyStickSet = qtrue;
	}

	VectorCopy(org, hilt);
	VectorClear(dir);
	for (i = 0; i < 3; i++)
	{
		VectorMA(hilt, cent->saberBodyStickOfs[i], axis[i], hilt);
		VectorMA(dir, cent->saberBodyStickDir[i], axis[i], dir);
	}
	VectorNormalize(dir);

	// the blade comes out of the hilt along the saber's up axis (as the wall stick): angles with up = dir
	VectorCopy(hilt, cent->lerpOrigin);
	cent->lerpAngles[PITCH] = atan2(sqrt(dir[0] * dir[0] + dir[1] * dir[1]), dir[2]) * (180.0f / M_PI);
	cent->lerpAngles[YAW] = atan2(dir[1], dir[0]) * (180.0f / M_PI);
	cent->lerpAngles[ROLL] = 0;
}

/*
===============
CG_MissileFromMuzzle

The server starts a gun's shot at a point worked out from the eye (calcmuzzlePoint, g_weapon.c): in third person
that is below / beside the gun the player holds, so the bolt came out under the muzzle (SP starts it at the gun's
muzzle bolt). Here the shot is first drawn at the shooter's gun muzzle (the *flash bolt of his weapon model, as the
muzzle flash) and blends into its real path over MUZZLE_BLEND_MSEC from then. Visual only: where the shot goes and
what it hits are the server's (Jace 2026-10-29).
===============
*/
#define MUZZLE_BLEND_MSEC	120		// from the muzzle into the shot's real path
#define MUZZLE_MAX_OFS		64.0f	// the gun muzzle is this near the shot's start
#define MUZZLE_NEW_SHOT_MSEC	400	// older than this when first seen: not a new shot (came into view)

static qboolean CG_MissileGunFlash(centity_t* owner, const int model, vec3_t out)
{
	mdxaBone_t mat = { 0 };

	if (!trap->G2API_HasGhoul2ModelOnIndex(&owner->ghoul2, model))
	{
		return qfalse;
	}
	trap->G2API_GetBoltMatrix(owner->ghoul2, model, 0, &mat, owner->turAngles, owner->lerpOrigin, cg.time,
		cgs.game_models, owner->modelScale);
	BG_GiveMeVectorFromMatrix(&mat, ORIGIN, out);
	return qtrue;
}

static void CG_MissileFromMuzzle(centity_t* cent)
{
	const entityState_t* s1 = &cent->currentState;
	const int age = cg.time - s1->pos.trTime;

	if (cent->muzzleOfsTrTime != s1->pos.trTime)
	{
		// a new shot: the offset from where it is first drawn to the shooter's gun muzzle, taken once. The server
		// steps a new shot forward (MISSILE_PRESTEP_TIME) and it reaches us a snapshot later, so it is first seen well
		// in front of the gun: the offset is to that first position, not to the shot's start (2026-10-30)
		cent->muzzleOfsTrTime = s1->pos.trTime;
		cent->muzzleSeenTime = 0;
		VectorClear(cent->muzzleOfs);

		if (age >= MUZZLE_NEW_SHOT_MSEC || s1->otherEntityNum < 0 || s1->otherEntityNum >= ENTITYNUM_WORLD)
		{
			return; // an old shot coming into view: drawn where it is
		}
		switch (s1->weapon)
		{
		case WP_NONE:
		case WP_STUN_BATON:
		case WP_MELEE:
		case WP_SABER:
		case WP_THERMAL:
		case WP_TRIP_MINE:
		case WP_DET_PACK:
		case WP_EMPLACED_GUN:
		case WP_TURRET:
			return;
		default:
			break;
		}
		if (s1->weapon <= WP_NONE || s1->weapon >= WP_NUM_WEAPONS || s1->pos.trType == TR_STATIONARY
			|| s1->powerups & 1 << PW_FORCE_PROJECTILE)
		{
			return;
		}
		centity_t* owner = &cg_entities[s1->otherEntityNum];
		if (!owner->currentValid || !owner->ghoul2
			|| owner->currentState.eType != ET_PLAYER && owner->currentState.eType != ET_NPC
			|| owner->currentState.weapon != s1->weapon || owner->currentState.m_iVehicleNum)
		{
			return;
		}
		// the local player in first person: the shot already starts by the view weapon
		if (s1->otherEntityNum == cg.snap->ps.clientNum && !cg.renderingThirdPerson)
		{
			return;
		}
		// the gun nearest the shot's start (dual pistols / the droideka fire from both hands)
		vec3_t flash = { 0 }, best = { 0 };
		float bestDist = MUZZLE_MAX_OFS * MUZZLE_MAX_OFS;
		qboolean found = qfalse;
		for (int model = 1; model <= 2; model++)
		{
			if (CG_MissileGunFlash(owner, model, flash))
			{
				const float d = DistanceSquared(flash, s1->pos.trBase);
				if (d < bestDist)
				{
					bestDist = d;
					VectorCopy(flash, best);
					found = qtrue;
				}
			}
		}
		if (found)
		{
			VectorSubtract(best, cent->lerpOrigin, cent->muzzleOfs); // muzzle - where the shot is now
			cent->muzzleSeenTime = cg.time;
		}
	}

	if (cent->muzzleSeenTime)
	{
		const int since = cg.time - cent->muzzleSeenTime;

		if (since < 0 || since >= MUZZLE_BLEND_MSEC)
		{
			cent->muzzleSeenTime = 0;
			return;
		}
		// drawn from the muzzle on its first frame, then the offset shrinks to nothing (eased out)
		float f = 1.0f - (float)since / (float)MUZZLE_BLEND_MSEC;
		f *= f;
		VectorMA(cent->lerpOrigin, f, cent->muzzleOfs, cent->lerpOrigin);
	}
}

static void CG_Missile(centity_t* cent)
{
	refEntity_t ent = { 0 };
	entityState_t* s1 = NULL;
	const weaponInfo_t* weapon = NULL;

	if (cg.snap->ps.duelInProgress &&
		cent->currentState.eType == ET_MISSILE &&
		cent->currentState.otherEntityNum != cg.snap->ps.clientNum &&
		cent->currentState.otherEntityNum != cg.snap->ps.duelIndex)
	{ //dont render missiles (includes dead sabers) if duel nox
		return;
	}

	s1 = &cent->currentState;

	// a gun's shot leaves the shooter's gun muzzle (as SP), then follows its real path
	CG_MissileFromMuzzle(cent);

	if (s1->weapon > WP_NUM_WEAPONS && s1->weapon != G2_MODEL_PART)
	{
		s1->weapon = 0;
	}

	// 2026-12-02: the e-web's shots (and any other WP_TURRET shot) use the turret weapon's media, which was only
	// registered once a map turret fired: until then the shot flew invisible (sound, muzzle flash and impacts only)
	if (s1->weapon == WP_TURRET && !cg_weapons[WP_TURRET].registered)
	{
		CG_RegisterWeapon(WP_TURRET);
	}

	if (cent->ghoul2 && s1->weapon == G2_MODEL_PART)
	{
		weapon = &cg_weapons[WP_SABER];
	}
	else
	{
		weapon = &cg_weapons[s1->weapon];
	}

	if (cent->currentState.eFlags & EF_RADAROBJECT)
	{
		CG_AddRadarEnt(cent);
	}

	if (s1->weapon == WP_SABER)
	{
		if ((cent->currentState.modelIndex != cent->serverSaberHitIndex || !cent->ghoul2) &&
			!(s1->eFlags & EF_NODRAW))
		{
			const char* saber_model = CG_ConfigString(CS_MODELS + cent->currentState.modelIndex);

			cent->serverSaberHitIndex = cent->currentState.modelIndex;

			if (cent->ghoul2)
			{
				trap->G2API_CleanGhoul2Models(&cent->ghoul2);
				cent->ghoul2 = 0;
			}

			if (saber_model && saber_model[0])
			{
				trap->G2API_InitGhoul2Model(&cent->ghoul2, saber_model, 0, 0, 0, 0, 0);
			}
			else
			{
				trap->G2API_InitGhoul2Model(&cent->ghoul2, DEFAULT_SABER_MODEL, 0, 0, 0, 0, 0);
			}

			// Add blade bolts to saber hilt model so we can draw the saber blade
			if (cent->ghoul2 && s1->owner != ENTITYNUM_NONE)
			{
				clientInfo_t* saber_owner_info = &cgs.clientinfo[s1->owner];
				int m = 0;
				int tag_bolt = 0;
				char* tag_name = NULL;

				while (m < saber_owner_info->saber[0].numBlades)
				{
					tag_name = va("*blade%i", m + 1);
					tag_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, tag_name);

					if (tag_bolt == -1)
					{
						if (m == 0)
						{
							// Try *flash as fallback for blade 1
							tag_bolt = trap->G2API_AddBolt(cent->ghoul2, 0, "*flash");

							if (tag_bolt == -1)
							{
#ifdef _DEBUG
								Com_Printf("^3WARNING:^7 Saber model '%s' missing tag '%s' and '*flash'\n",
									saber_model ? saber_model : "<NULL>", tag_name);
#endif
							}

							break;
						}

#ifdef _DEBUG
						Com_Printf("^3WARNING:^7 Saber model '%s' missing tag '%s'\n",
							saber_model ? saber_model : "<NULL>", tag_name);
#endif
						break;
					}

					m++;
				}
			}

			return;
		}

		if (s1->eFlags & EF_NODRAW)
		{
			return;
		}
	}

	if (cent->ghoul2)
	{
		//give us a proper radius
		ent.radius = cent->currentState.g2radius;
	}

	if (s1->weapon == WP_STUN_BATON)
	{
		int i = 0;
		orientation_t lerped = { 0 };

		vec3_t start = { 0 };
		vec3_t end = { 0 };
		vec3_t r_hand_pos = { 0 };

		centity_t* parent = NULL;
		mdxaBone_t mat = { 0 };
		int color = 0;
		color = 0x000020;

		// lerp the tag
		trap->R_LerpTag(&lerped, weapon->missileModel, 0, 0, 1.0, "tag_extrem");

		VectorCopy(cent->lerpOrigin, end);
		for (i = 0; i < 3; i++)
		{
			VectorMA(end, lerped.origin[i], s1->angles, end);
		}

		parent = &cg_entities[s1->otherEntityNum];
		trap->G2API_GetBoltMatrix(parent->ghoul2, 1, 0, &mat, parent->turAngles, parent->lerpOrigin, cg.time,
			cgs.game_models, parent->modelScale);

		r_hand_pos[0] = mat.matrix[0][3];
		r_hand_pos[1] = mat.matrix[1][3];
		r_hand_pos[2] = mat.matrix[2][3];

		BG_GiveMeVectorFromMatrix(&mat, ORIGIN, start);

		trap->FX_AddLine(start, end, 0.1f, 0.1f, 0.0f, 0.5f, 0.0f, 0.0f, BLUER, BLUER, 0.0f, 300,
			trap->R_RegisterShader("gfx/effects/blueLine"), 0);

		CG_StunStartpoint(end);
	}

	if (s1->weapon == WP_MELEE)
	{
		int i = 0;
		orientation_t lerped = { 0 };

		vec3_t start = { 0 };
		vec3_t end = { 0 };

		centity_t* parent = NULL;
		mdxaBone_t mat = { 0 };
		int color = 0;
		color = 0x000020;

		// lerp the tag grapple
		trap->R_LerpTag(&lerped, weapon->missileModel, 0, 0, 1.0, "tag_extrem");

		VectorCopy(cent->lerpOrigin, end);
		for (i = 0; i < 3; i++)
		{
			VectorMA(end, lerped.origin[i], s1->angles, end);
		}

		parent = &cg_entities[s1->otherEntityNum];
		trap->G2API_GetBoltMatrix(parent->ghoul2, 1, 0, &mat, parent->turAngles, parent->lerpOrigin, cg.time,
			cgs.game_models, parent->modelScale);
		BG_GiveMeVectorFromMatrix(&mat, ORIGIN, start);

		vec3_t v4DKGREY2 = { 0.15f, 0.15f, 0.15f };

		trap->FX_AddLine(start, end, 0.1f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, v4DKGREY2, v4DKGREY2, 0.0f, 300,
			trap->R_RegisterShader("gfx/misc/nav_line"), FX_SIZE_LINEAR1);

		CG_GrappleStartpoint(end);
	}

	// calculate the axis
	//VectorCopy(s1->angles, cent->lerpAngles);

	if (s1->weaponVariant && !s1->otherentityNum2 && !(s1->powerups & 1 << PW_FORCE_PROJECTILE)
		&& CG_WeaponVariantMissile(cent))
	{
		return; // weapon variants (2026-10-31): an SJE gun's shot, with its own effect
	}

	if (s1->otherentityNum2 && s1->weapon != WP_SABER)
	{
		//using an over-ridden trail effect!
		vec3_t forward = { 0 };

		if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
		{
			forward[2] = 1.0f;
		}
		if (s1->eFlags & EF_JETPACK_ACTIVE //hack so we know we're a vehicle Weapon shot
			&& (g_vehWeaponInfo[s1->otherentityNum2].iShotFX
				|| g_vehWeaponInfo[s1->otherentityNum2].iModel != NULL_HANDLE))
		{
			//a vehicle with an override for the weapon trail fx or model
			trap->FX_PlayEffectID(g_vehWeaponInfo[s1->otherentityNum2].iShotFX, cent->lerpOrigin, forward, -1, -1,
				qfalse);
			if (g_vehWeaponInfo[s1->otherentityNum2].iLoopSound)
			{
				vec3_t velocity = { 0 };
				BG_EvaluateTrajectoryDelta(&cent->currentState.pos, cg.time, velocity);
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, velocity,
					g_vehWeaponInfo[s1->otherentityNum2].iLoopSound);
			}
			//add custom model
			if (g_vehWeaponInfo[s1->otherentityNum2].iModel == NULL_HANDLE)
			{
				return;
			}
		}
		else
		{
			//a regular missile
			trap->FX_PlayEffectID(cgs.gameEffects[s1->otherentityNum2], cent->lerpOrigin, forward, -1, -1, qfalse);
			if (s1->loopSound)
			{
				vec3_t velocity = { 0 };
				BG_EvaluateTrajectoryDelta(&cent->currentState.pos, cg.time, velocity);
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, velocity, s1->loopSound);
			}
			return;
		}
	}
	else if (cent->currentState.eFlags & EF_ALT_FIRING)
	{
		// add trails
		if (weapon->altMissileTrailFunc)
		{
			weapon->altMissileTrailFunc(cent, weapon);
		}

		// add dynamic light
		if (weapon->altMissileDlight)
		{
			trap->R_AddLightToScene(cent->lerpOrigin, weapon->altMissileDlight,
				weapon->altMissileDlightColor[0], weapon->altMissileDlightColor[1],
				weapon->altMissileDlightColor[2]);
		}

		// add missile sound
		if (weapon->altMissileSound)
		{
			vec3_t velocity = { 0 };

			BG_EvaluateTrajectoryDelta(&cent->currentState.pos, cg.time, velocity);
			trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, velocity, weapon->altMissileSound);
		}

		//Don't draw something without a model
		if (weapon->altMissileModel == NULL_HANDLE)
		{
			return;
		}
	}
	else if (s1->powerups & 1 << PW_FORCE_PROJECTILE)
	{
		if (s1->weapon == WP_CONCUSSION)
		{
			FX_DestructionProjectileThink(cent);
			//cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, cgs.media.destructionSound);
			return;
		}
		/*else if (s1->weapon == WP_ROCKET_LAUNCHER)
		{
			FX_BlastProjectileThink(cent, weapon);
			trap->R_AddLightToScene(cent->lerpOrigin, 125, 1.0f, 0.65f, 0.0f);
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, cgs.media.blastSound);
			return;
		}
		else if (s1->weapon == WP_DISRUPTOR)
		{
			FX_StrikeProjectileThink(cent, weapon);
			trap->R_AddLightToScene(cent->lerpOrigin, 125, 1.0f, 0.65f, 0.0f);
			return;
		}*/
	}
	else
	{
		// add trails
		if (weapon->missileTrailFunc)
		{
			weapon->missileTrailFunc(cent, weapon);
		}

		// add dynamic light
		if (weapon->missileDlight)
		{
			trap->R_AddLightToScene(cent->lerpOrigin, weapon->missileDlight,
				weapon->missileDlightColor[0], weapon->missileDlightColor[1],
				weapon->missileDlightColor[2]);
		}

		// add missile sound
		if (weapon->missileSound)
		{
			vec3_t velocity = { 0 };

			BG_EvaluateTrajectoryDelta(&cent->currentState.pos, cg.time, velocity);

			trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, velocity, weapon->missileSound);
		}

		//Don't draw something without a model
		if (weapon->missileModel == NULL_HANDLE && s1->weapon != WP_SABER && s1->weapon != G2_MODEL_PART)
			//saber uses ghoul2 model, doesn't matter
		{
			return;
		}
	}

	if (s1->weapon == WP_SABER)
	{//stuck in a body: on its chest bone
		CG_SaberBodyStickPlace(cent);
	}

	// create the render entity
	memset(&ent, 0, sizeof ent);
	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(cent->lerpOrigin, ent.oldorigin);
	CG_SetGhoul2Info(&ent, cent);

	if (s1->weapon == WP_THERMAL)
	{
		CG_AddPulsingGlow(ent.origin, 12.0f, 90.0f, cgs.media.redSaberGlowShader, 1.0f, 0.15f, 0.1f);
	}

	// flicker between two skins
	ent.skinNum = cg.clientFrame & 1;
	ent.renderfx = RF_NOSHADOW;

	if (!(s1->eFlags & EF_JETPACK_ACTIVE))
	{
		if (s1->weapon != WP_SABER && s1->weapon != G2_MODEL_PART)
		{
			if (cent->currentState.eFlags & EF_ALT_FIRING)
			{
				ent.hModel = weapon->altMissileModel;
			}
			else
			{
				ent.hModel = weapon->missileModel;
			}
		}
	}
	//add custom model
	else
	{
		if (g_vehWeaponInfo[s1->otherentityNum2].iModel != NULL_HANDLE)
		{
			ent.hModel = g_vehWeaponInfo[s1->otherentityNum2].iModel;
		}
		else
		{
			//wtf?  how did we get here?
			return;
		}
	}

	// spin as it moves
	if (s1->apos.trType != TR_INTERPOLATE && s1->weapon != WP_SABER)
	{
		// convert direction of travel into axis
		if (VectorNormalize2(s1->pos.trDelta, ent.axis[0]) == 0)
		{
			ent.axis[0][2] = 1;
		}

		// spin as it moves
		if (s1->pos.trType != TR_STATIONARY)
		{
			if (s1->eFlags & EF_MISSILE_STICK)
			{
				RotateAroundDirection(ent.axis, cg.time * 0.5f); //Did this so regular missiles don't get broken
			}
			else
			{
				RotateAroundDirection(ent.axis, cg.time * 0.25f); //JFM:FLOAT FIX
			}
		}
		else
		{
			if (s1->eFlags & EF_MISSILE_STICK)
			{
				RotateAroundDirection(ent.axis, (float)s1->pos.trTime * 0.5f);
			}
			else
			{
				RotateAroundDirection(ent.axis, (float)s1->time);
			}
		}
	}
	else
	{
		AnglesToAxis(cent->lerpAngles, ent.axis);
	}

	if (s1->weapon == WP_SABER)
	{
		//This code lets ballistic or dropped sabers render their saber blades.

		if (s1->owner != ENTITYNUM_NONE)
		{
			vec3_t blade_angles = { 0 };
			//we have an owner associated with this player.
			//get the our owner's information.
			clientInfo_t* saber_own_info = &cgs.clientinfo[s1->owner];
			centity_t* saber_own = &cg_entities[s1->owner];

			VectorCopy(cent->lerpAngles, blade_angles);
			blade_angles[ROLL] = 0;

			//render the blade.  Note, we're only rendering the blades on the first saber since the first saber
			//is the only one that can be tossed...for now.
			if (saber_own_info->saber[0].model[0])
			{
				int k = 0;
				k = 0;
				while (k < saber_own_info->saber[0].numBlades)
				{
					int l = 0;
					if (l == 0 //first saber
						&& saber_own->currentState.saberHolstered == 1 //extra blades should be off
						&& k > 0) //this is an extra blade
					{
						//extra blades off
						//don't draw them
						CG_AddSaberBlade(saber_own, cent, 0, 0, k, cent->lerpOrigin, blade_angles, qtrue, qtrue);
					}
					else
					{
						CG_AddSaberBlade(saber_own, cent, 0, 0, k, cent->lerpOrigin, blade_angles, qtrue, qfalse);
					}

					k++;
				}
				if (saber_own_info->saber[0].numBlades > 2)
				{
					//add a single glow for the saber based on all the blade colors combined
					CG_DoSaberLight(&saber_own_info->saber[0], saber_own->currentState.clientNum, 0);
				}
			}
		}

		ent.radius = s1->g2radius;
	}

	// add to refresh list, possibly with quad glow
	CG_AddRefEntityWithPowerups(&ent, s1);

	if (s1->weapon == WP_SABER && !cent->saberBodyStickSet //not while it's stuck in a body
		&& (cgs.gametype == GT_JEDIMASTER || //playing JediMaster
			s1->owner == cg.snap->ps.clientNum)) //or it's our saber and we've dropped it.
	{
		// always make the saber glow when on the ground
		float wv = 0.0f;
		int i = 0;
		addspriteArgStruct_t fx_s_args = { 0 };

		ent.customShader = cgs.media.solidWhite;
		ent.renderfx = RF_RGB_TINT;
		wv = sin(cg.time * 0.003f) * 0.08f + 0.1f;
		ent.shaderRGBA[0] = wv * 255;
		ent.shaderRGBA[1] = wv * 255;
		ent.shaderRGBA[2] = wv * 0;
		trap->R_AddRefEntityToScene(&ent);

		for (i = -4; i < 10; i += 1)
		{
			vec3_t org = { 0 };
			VectorMA(ent.origin, -i, ent.axis[2], org);

			VectorCopy(org, fx_s_args.origin);
			VectorClear(fx_s_args.vel);
			VectorClear(fx_s_args.accel);
			fx_s_args.scale = 5.5f;
			fx_s_args.dscale = 5.5f;
			fx_s_args.sAlpha = wv;
			fx_s_args.eAlpha = wv;
			fx_s_args.rotation = 0.0f;
			fx_s_args.bounce = 0.0f;
			fx_s_args.life = 1.0f;
			fx_s_args.shader = cgs.media.yellowDroppedSaberShader;
			fx_s_args.flags = 0x08000000;

			trap->FX_AddSprite(&fx_s_args);
		}

		if (cgs.gametype == GT_JEDIMASTER)
		{
			ent.shaderRGBA[0] = 255;
			ent.shaderRGBA[1] = 255;
			ent.shaderRGBA[2] = 0;

			ent.renderfx |= RF_DEPTHHACK;
			ent.customShader = cgs.media.forceSightBubble;

			trap->R_AddRefEntityToScene(&ent);
		}
	}

	if (s1->eFlags & EF_FIRING)
	{
		//special code for adding the beam to the attached tripwire mine
		vec3_t beam_org = { 0 };

		VectorMA(ent.origin, 8, ent.axis[0], beam_org); // forward
		trap->FX_PlayEffectID(cgs.effects.mTripMineLaser, beam_org, ent.axis[0], -1, -1, qfalse);
	}
}

int CG_BMS_START = 0;
int CG_BMS_MID = 1;
int CG_BMS_END = 2;

/*
-------------------------
CG_PlayDoorLoopSound
-------------------------
*/

void CG_PlayDoorLoopSound(const centity_t* cent)
{
	vec3_t origin = { 0 };

	if (!cent->currentState.soundSetIndex)
	{
		return;
	}

	const char* sound_set = CG_ConfigString(CS_AMBIENT_SET + cent->currentState.soundSetIndex);

	if (!sound_set || !sound_set[0])
	{
		return;
	}

	const sfxHandle_t sfx = trap->AS_GetBModelSound(sound_set, CG_BMS_MID);

	if (sfx == -1)
	{
		return;
	}

	if (cent->currentState.eType == ET_MOVER) //shouldn't be in here otherwise, but just in case.
	{
		const float* v = cgs.inlineModelMidpoints[cent->currentState.modelIndex];
		VectorAdd(cent->lerpOrigin, v, origin);
	}
	else
	{
		VectorCopy(cent->lerpOrigin, origin);
	}

	//ent->s.loopSound = sfx;
	CG_S_AddRealLoopingSound(cent->currentState.number, origin, vec3_origin, sfx);
}

/*
-------------------------
CG_PlayDoorSound
-------------------------
*/

void CG_PlayDoorSound(const centity_t* cent, const int type)
{
	if (!cent->currentState.soundSetIndex)
	{
		return;
	}

	const char* sound_set = CG_ConfigString(CS_AMBIENT_SET + cent->currentState.soundSetIndex);

	if (!sound_set || !sound_set[0])
	{
		return;
	}

	const sfxHandle_t sfx = trap->AS_GetBModelSound(sound_set, type);

	if (sfx == -1)
	{
		return;
	}

	trap->S_StartSound(NULL, cent->currentState.number, CHAN_AUTO, sfx);
}
#endif

/*
===============
CG_Mover
===============
*/
static void CG_Mover(centity_t* cent)
{
	refEntity_t ent = SHR_ZERO;

	const entityState_t* s1 = &cent->currentState;

	// create the render entity
	memset(&ent, 0, sizeof ent);

	if (cent->currentState.eFlags2 & EF2_HYPERSPACE)
	{
		//I'm the hyperspace brush
		qboolean draw_me = qfalse;
#ifdef SP_GAME
		// Hyperspace time and flag live on the vehicle I ride (MP: cg.predictedVehicleState), not on this brush
		const playerState_t* veh_ps = CG_MyVehiclePS();

		if (veh_ps
			&& veh_ps->hyperSpaceTime
			&& cg.time - veh_ps->hyperSpaceTime < HYPERSPACE_TIME
			&& cg.time - veh_ps->hyperSpaceTime > 1000)
		{
#else
		if (cg.predictedPlayerState.m_iVehicleNum
			&& cg.predictedVehicleState.hyperSpaceTime
			&& cg.time - cg.predictedVehicleState.hyperSpaceTime < HYPERSPACE_TIME
			&& cg.time - cg.predictedVehicleState.hyperSpaceTime > 1000)
		{
#endif
			if (cg.snap
				&& cg.snap->ps.pm_type == PM_INTERMISSION)
			{
				//in the intermission, stop drawing hyperspace ent
			}
#ifdef SP_GAME
			else if (veh_ps->eFlags2 & EF2_HYPERSPACE)
			{
				//actually hyperspacing now
				const float time_frac = static_cast<float>(cg.time - veh_ps->hyperSpaceTime - 1000) / (
					HYPERSPACE_TIME - 1000);
#else
			else if (cg.predictedVehicleState.eFlags2 & EF2_HYPERSPACE)
			{
				//actually hyperspacing now
				const float time_frac = (float)(cg.time - cg.predictedVehicleState.hyperSpaceTime - 1000) / (
					HYPERSPACE_TIME - 1000);
#endif
				if (time_frac < HYPERSPACE_TELEPORT_FRAC + 0.1f)
				{
					//still in hyperspace or just popped out
					const float alpha = time_frac < 0.5f ? time_frac / 0.5f : 1.0f;
					draw_me = qtrue;
					VectorMA(cg.refdef.vieworg, 1000.0f + (1.0f - time_frac) * 1000.0f, cg.refdef.viewaxis[0],
						cent->lerpOrigin);
#ifdef SP_GAME
					// cg.refdefViewAngles: SP never fills in cg.refdef.viewangles (MP does), so the tunnel
					// pointed along the map's X axis instead of along the view
					VectorSet(cent->lerpAngles, cg.refdefViewAngles[PITCH], cg.refdefViewAngles[YAW] - 90.0f, 0);
#else
					VectorSet(cent->lerpAngles, cg.refdef.viewangles[PITCH], cg.refdef.viewangles[YAW] - 90.0f, 0);
#endif
					//cos( ( cg.time + 1000 ) *  scale ) * 4 );
					ent.shaderRGBA[0] = ent.shaderRGBA[1] = ent.shaderRGBA[2] = 255;
					ent.shaderRGBA[3] = alpha * 255;
				}
			}
		}
		if (!draw_me)
		{
			//else, never draw
			return;
		}
	}

#ifdef SP_GAME
	if (cent->currentState.eFlags2 & EF2_RADAROBJECT)
	{
#else
	if (cent->currentState.eFlags & EF_RADAROBJECT)
	{
#endif
		CG_AddRadarEnt(cent);
	}

	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(cent->lerpOrigin, ent.oldorigin);
	AnglesToAxis(cent->lerpAngles, ent.axis);

	ent.renderfx = RF_NOSHADOW;
#ifdef SP_GAME
	/*
	Ghoul2 Insert Start
	*/

	CG_SetGhoul2Info(&ent, cent);
#else
	/*
	Ghoul2 Insert Start
	*/

	// a ghoul2 model entity a script moves (Q3_Lerp2Pos makes it a mover, 2026-11-19: cairn_assembly's
	// misc_model_welder): its ghoul2 model, if it was not drawn as a general entity first (it came into view moving)
	if (s1->modelGhoul2 && !cent->ghoul2 && s1->modelIndex && s1->solid != SOLID_BMODEL)
	{
		trap->G2API_InitGhoul2Model(&cent->ghoul2, CG_ConfigString(CS_MODELS + s1->modelIndex), 0, 0, 0, 0, 0);
	}
	CG_SetGhoul2Info(&ent, cent);
	if (s1->modelGhoul2 && cent->ghoul2 && s1->g2radius)
	{
		ent.radius = s1->g2radius;
	}
#endif
	/*
	Ghoul2 Insert End
	*/
	// flicker between two skins (FIXME?)
	ent.skinNum = cg.time >> 6 & 1;

	// get the model, either as a bmodel or a modelindex
	if (s1->solid == SOLID_BMODEL)
	{
#ifdef SP_GAME
		ent.hModel = cgs.inlineDrawModel[s1->modelindex];
	}
	else
	{
		ent.hModel = cgs.model_draw[s1->modelindex];
	}

	// If there isn't an hModel for this mover, an RGB axis model will get drawn.
	if (!ent.hModel)
	{
		return;
	}
#else
		ent.hModel = cgs.inlineDrawModel[s1->modelIndex];
	}
	else
	{
		ent.hModel = cgs.game_models[s1->modelIndex];
	}

	// If there isn't an hModel for this mover, an RGB axis model will get drawn.
	if (!ent.hModel)
	{
		return;
	}

	if (s1->eFlags & EF_SHADER_ANIM)
	{
		ent.renderfx |= RF_SETANIMINDEX;
		ent.skinNum = s1->frame;
	}
#endif

	if (cent->currentState.eFlags & EF_DISABLE_SHADER_ANIM)
	{
		// by setting the shader time to the current time, we can force an animating shader to not animate
		ent.shaderTime = cg.time * 0.001f;
	}

	// add the secondary model
#ifdef SP_GAME
	if (s1->solid == SOLID_BMODEL && s1->modelindex2)
	{
		if (!(s1->eFlags & EF_NODRAW))
		{
			// add to refresh list
			CG_AddRefEntWithTransportEffect(cent, &ent);
		}
		if (!VectorCompare(vec3_origin, cent->gent->modelAngles))
		{
			//we have a rotational offset for the model for this brush
			vec3_t model_angles = {};
			VectorAdd(cent->lerpAngles, cent->gent->modelAngles, model_angles);
			AnglesToAxis(model_angles, ent.axis);
		}
		ent.hModel = cgs.model_draw[s1->modelindex2];
		if (s1->modelScale[0] > 0.0f && s1->modelScale[0] != 1.0f)
		{
			// a model2 of its own size (an MP map's "model2scale", InitMover)
			for (int i = 0; i < 3; i++)
			{
				VectorScale(ent.axis[i], s1->modelScale[i], ent.axis[i]);
			}
			ent.nonNormalizedAxes = qtrue;
		}
	}

	// I changed it to always do it because nodraw seemed like it should actually do what it says. Be aware that if you change this,
	//	the movers for the shooting gallery on doom_detention will break.
	if (s1->eFlags & EF_NODRAW)
	{
		return;
#else
	if (s1->model_index2 && s1->model_index2 < MAX_MODELS)
	{
		const qboolean g2_model2 = s1->solid == SOLID_BMODEL && s1->modelGhoul2 ? qtrue : qfalse;

		// The mover itself first, as SP does and MP always did: it had been left out here and the model2 went into
		// the scene twice instead, so a mover with a model2 never showed its own brushes. (The model2 is added
		// below, once.)
		if (g2_model2)
		{
			ent.ghoul2 = NULL; // the instance is the model2's
		}
		trap->R_AddRefEntityToScene(&ent);

		ent.hModel = cgs.game_models[s1->model_index2];
		if (g2_model2)
		{
			// An SP map's train whose model2 is a ghoul2 model (Missions: the ore carts of artus_mine, the glider of
			// yavin_swamp - InitMover). Its instance is made here, once.
			if (!cent->ghoul2)
			{
				trap->G2API_InitGhoul2Model(&cent->ghoul2, CG_ConfigString(CS_MODELS + s1->model_index2), 0, 0, 0, 0,
					0);
				if (cent->ghoul2 && s1->legsAnim > s1->torsoAnim)
				{
					// SP's LOOP train: its animation goes round and round (torsoAnim..legsAnim = its "startframe"
					// and "endframe", SP_func_train)
					trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root", s1->torsoAnim, s1->legsAnim,
						BONE_ANIM_OVERRIDE_LOOP, 1.0f, cg.time, -1, -1);
				}
			}
			ent.ghoul2 = cent->ghoul2;
			ent.radius = s1->g2radius;
		}
		if (!VectorCompare(s1->angles2, vec3_origin))
		{
			// the model2's own rotation on top of the mover's (an SP map's "modelAngles", InitMover), as SP's CG_Mover
			vec3_t model_angles = { 0 };
			VectorAdd(cent->lerpAngles, s1->angles2, model_angles);
			AnglesToAxis(model_angles, ent.axis);
		}
		if (s1->iModelScale)
		{
			//custom model2 scale
			ent.modelScale[0] = ent.modelScale[1] = ent.modelScale[2] = BG_ModelScale(s1->iModelScale);
			ScaleModelAxis(&ent);
		}
#endif
	}
	//fall through and render the hModel or...

	//We're a normal model being moved, animate our model
	ent.skinNum = 0;
	if (s1->eFlags & EF_ANIM_ONCE)
	{
		//FIXME: needs to anim at once per 100 ms
#ifdef SP_GAME
		ent.frame = cent->gent->s.frame;
#else
		ent.frame = s1->frame;
#endif
		ent.renderfx |= RF_CAP_FRAMES;
	}
	else if (s1->eFlags & EF_ANIM_ALLFAST)
	{
		ent.frame = cg.time / 100;
		ent.renderfx |= RF_WRAP_FRAMES;
	}
	else
	{
		ent.frame = s1->frame;
	}

	if (s1->eFlags & EF_SHADER_ANIM)
	{
		ent.renderfx |= RF_SETANIMINDEX;
		ent.skinNum = s1->frame;
	}

	// add to refresh list
#ifdef SP_GAME
	CG_AddRefEntWithTransportEffect(cent, &ent);

	if (cg.snap->ps.forcePowersActive & 1 << FP_SEE
		&& cg.snap->ps.clientNum != cent->currentState.number
		&& s1->eFlags & EF_FORCE_VISIBLE)
	{
		//so player can see func_breakables
		CG_AddForceSightShell(&ent, cent);
	}
}

/*
===============
CG_Beam

Also called as an event
===============
*/
void CG_Beam(const centity_t* cent, const int color)
{
#else
	trap->R_AddRefEntityToScene(&ent);
}

/*
===============
CG_Beam

Also called as an event
===============
*/
void CG_Beam(const centity_t* cent)
{
#endif
	refEntity_t ent = SHR_ZERO;

	const entityState_t* s1 = &cent->currentState;

	// create the render entity
	memset(&ent, 0, sizeof ent);
	VectorCopy(s1->pos.trBase, ent.origin);
	VectorCopy(s1->origin2, ent.oldorigin);
	AxisClear(ent.axis);
	ent.reType = RT_BEAM;
#ifdef SP_GAME
	ent.skinNum = color;
#endif

	ent.renderfx = RF_NOSHADOW;
	/*
	Ghoul2 Insert Start
	*/
	CG_SetGhoul2Info(&ent, cent);

	/*
	Ghoul2 Insert End
	*/

	// add to refresh list
	cgi_R_AddRefEntityToScene(&ent);
}

#ifndef SP_GAME
/*
===============
CG_TargetBeam

fx_target_beam (g_misc.c, 2026-11-19: kejim_base's laser grid): drawn while it fires (s.time, when it last fired, is
recent) from it to s.origin2, with its impact effect (s.time2) at the end each time it fires again
===============
*/
static void CG_TargetBeam(centity_t* cent)
{
	const entityState_t* s1 = &cent->currentState;
	refEntity_t line = { 0 };

	if (!s1->time || cg.time - s1->time > 160)
	{
		return;
	}

	memset(&line, 0, sizeof line);
	line.reType = RT_LINE;
	line.customShader = cgs.media.redSaberCoreShader;
	line.renderfx = RF_NOSHADOW;
	VectorCopy(cent->lerpOrigin, line.origin);
	VectorCopy(s1->origin2, line.oldorigin);
	line.shaderTexCoord[0] = line.shaderTexCoord[1] = 1.0f;
	line.shaderRGBA[0] = line.shaderRGBA[1] = line.shaderRGBA[2] = line.shaderRGBA[3] = 255;
	line.radius = 1.2f;
	trap->R_AddRefEntityToScene(&line);

	// a softer edge
	line.shaderRGBA[0] = line.shaderRGBA[1] = line.shaderRGBA[2] = line.shaderRGBA[3] = 80;
	line.radius = 3.0f;
	trap->R_AddRefEntityToScene(&line);

	trap->R_AddLightToScene(s1->origin2, 40.0f, 1.0f, 0.15f, 0.1f);

	if (s1->time2 && s1->time != cent->bolt4 && cg.time >= cent->miscTime)
	{
		vec3_t norm = { 0 };

		VectorCopy(s1->angles2, norm);
		if (VectorNormalize(norm) < 0.5f)
		{
			VectorSet(norm, 0, 0, 1);
		}
		cent->bolt4 = s1->time;
		cent->miscTime = cg.time + 100;
		trap->FX_PlayEffectID(s1->time2, (float*)s1->origin2, norm, -1, -1, qfalse);
	}
}
#endif

/*
===============
CG_Grapple

This is called when the grapple is sitting up against the wall
===============
*/
extern void CG_GrappleTrail(centity_t* ent, const weaponInfo_t* wi);

static void CG_Grapple(centity_t* cent)
{
	refEntity_t ent = SHR_ZERO;

	const entityState_t* s1 = &cent->currentState;
	const weaponInfo_t* weapon = &cg_weapons[WP_MELEE];

	// calculate the axis
	VectorCopy(s1->angles, cent->lerpAngles);

	// Will draw cable if needed
	CG_GrappleTrail(cent, weapon);

	// create the render entity
	memset(&ent, 0, sizeof ent);
	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(cent->lerpOrigin, ent.oldorigin);

	// flicker between two skins
	ent.skinNum = cg.clientFrame & 1;
	ent.hModel = weapon->missileModel;
	ent.renderfx = weapon->missileRenderfx | RF_NOSHADOW;

	// convert direction of travel into axis
	if (VectorNormalize2(s1->pos.trDelta, ent.axis[0]) == 0)
	{
		ent.axis[0][2] = 1;
	}

	cgi_R_AddRefEntityToScene(&ent);
}

#ifdef SP_GAME
static vec2_t st[] =
{
	{ 0.0f, 0.0f },{ 1.0f, 0.0f },{ 1.0f, 1.0f },{ 0.0f, 1.0f }
};

void CG_Cube(vec3_t mins, vec3_t maxs, vec3_t color, const float alpha)
{
	vec3_t point[4]{}, rot = { 0, 0, 0 };
	int vec[3]{};
	int axis = 0;

	for (axis = 0, vec[0] = 0, vec[1] = 1, vec[2] = 2; axis < 3; axis++, vec[0]++, vec[1]++, vec[2]++)
	{
		for (int& i : vec)
		{
			if (i > 2)
			{
				i = 0;
			}
		}

		point[0][vec[1]] = mins[vec[1]];
		point[0][vec[2]] = mins[vec[2]];

		point[1][vec[1]] = mins[vec[1]];
		point[1][vec[2]] = maxs[vec[2]];

		point[2][vec[1]] = maxs[vec[1]];
		point[2][vec[2]] = maxs[vec[2]];

		point[3][vec[1]] = maxs[vec[1]];
		point[3][vec[2]] = mins[vec[2]];

		//- face
		point[0][vec[0]] = point[1][vec[0]] = point[2][vec[0]] = point[3][vec[0]] = mins[vec[0]];

		FX_AddPoly(point, st, 4, nullptr, nullptr, alpha, alpha, 0.0f,
			color, color, 0.0f, rot, 0.0f, 0.0f,
			100, cgs.media.solidWhiteShader, 0);

		//+ face
		point[0][vec[0]] = point[1][vec[0]] = point[2][vec[0]] = point[3][vec[0]] = maxs[vec[0]];

		FX_AddPoly(point, st, 4, nullptr, nullptr, alpha, alpha, 0.0f,
			color, color, 0.0f, rot, 0.0f, 0.0f,
			100, cgs.media.solidWhiteShader, 0);
	}
}
#else
/*
==========================
CG_Cube

Draws a simple axis‑aligned cube using six quads.
Used for debug visuals and FX volumes.

Behaviour preserved exactly.
==========================
*/
void CG_Cube(vec3_t mins, vec3_t maxs, vec3_t color, const float alpha)
{
	// No rotation used in this function, but FX_AddPoly requires it.
	const vec3_t rot = { 0.0f, 0.0f, 0.0f };

	addpolyArgStruct_t apArgs = { 0 };
	memset(&apArgs, 0, sizeof(apArgs));

	// We iterate over X, Y, Z axes to build the 6 faces.
	for (int axis = 0; axis < 3; axis++)
	{
		// vec[] maps which coordinate index is treated as:
		//   vec[0] = axis normal
		//   vec[1] = first edge axis
		//   vec[2] = second edge axis
		int vec[3] = { 0 };
		vec[0] = axis;
		vec[1] = (axis + 1) % 3;
		vec[2] = (axis + 2) % 3;

		// Build the quad for the "minus" face (mins[vec[0]])
		apArgs.p[0][vec[1]] = mins[vec[1]];
		apArgs.p[0][vec[2]] = mins[vec[2]];

		apArgs.p[1][vec[1]] = mins[vec[1]];
		apArgs.p[1][vec[2]] = maxs[vec[2]];

		apArgs.p[2][vec[1]] = maxs[vec[1]];
		apArgs.p[2][vec[2]] = maxs[vec[2]];

		apArgs.p[3][vec[1]] = maxs[vec[1]];
		apArgs.p[3][vec[2]] = mins[vec[2]];

		// All four verts share the same normal‑axis coordinate
		apArgs.p[0][vec[0]] =
			apArgs.p[1][vec[0]] =
			apArgs.p[2][vec[0]] =
			apArgs.p[3][vec[0]] = mins[vec[0]];

		// Poly settings
		apArgs.numVerts = 4;
		apArgs.alpha1 = alpha;
		apArgs.alpha2 = alpha;

		VectorCopy(color, apArgs.rgb1);
		VectorCopy(color, apArgs.rgb2);
		VectorCopy(rot, apArgs.rotationDelta);

		// killTime is used as a lifetime; original code used cg.frametime
		apArgs.killTime = cg.frametime;
		apArgs.shader = cgs.media.solidWhite;

		// Draw the "minus" face
		trap->FX_AddPoly(&apArgs);

		// Now draw the "plus" face (maxs[vec[0]])
		apArgs.p[0][vec[0]] =
			apArgs.p[1][vec[0]] =
			apArgs.p[2][vec[0]] =
			apArgs.p[3][vec[0]] = maxs[vec[0]];

		trap->FX_AddPoly(&apArgs);
	}
}
#endif

/*
==========================
CG_CubeOutline

Draws the wireframe outline of an axis‑aligned cube using 12 edges.
Used for debug visuals and bounding‑box visualization.

Behaviour preserved exactly.
==========================
*/
void CG_CubeOutline(vec3_t mins, vec3_t maxs, const int time, const unsigned int color)
{
#ifdef SP_GAME
	vec3_t point1{}, point2{}, point3{}, point4{};
	int vec[3]{};
	int axis = 0;

	for (axis = 0, vec[0] = 0, vec[1] = 1, vec[2] = 2; axis < 3; axis++, vec[0]++, vec[1]++, vec[2]++)
	{
		for (int& i : vec)
		{
			if (i > 2)
			{
				i = 0;
			}
		}
#else
	// Temporary points for each quad face
	vec3_t point1 = { 0 }, point2 = { 0 }, point3 = { 0 }, point4 = { 0 };

	// Iterate over X, Y, Z axes
	for (int axis = 0; axis < 3; axis++)
	{
		// vec[] maps:
		//   vec[0] = axis normal
		//   vec[1] = first edge axis
		//   vec[2] = second edge axis
		int vec[3] = { 0 };
		vec[0] = axis;
		vec[1] = (axis + 1) % 3;
		vec[2] = (axis + 2) % 3;

		// Build quad corners for the "minus" face (mins[vec[0]])
		VectorClear(point1);
		VectorClear(point2);
		VectorClear(point3);
		VectorClear(point4);
#endif

		point1[vec[1]] = mins[vec[1]];
		point1[vec[2]] = mins[vec[2]];

		point2[vec[1]] = mins[vec[1]];
		point2[vec[2]] = maxs[vec[2]];

		point3[vec[1]] = maxs[vec[1]];
		point3[vec[2]] = maxs[vec[2]];

		point4[vec[1]] = maxs[vec[1]];
		point4[vec[2]] = mins[vec[2]];

		//- face
		point1[vec[0]] = point2[vec[0]] = point3[vec[0]] = point4[vec[0]] = mins[vec[0]];

#ifdef SP_GAME
		CG_BlockLine(point1, point2, time, color, 1);
		CG_BlockLine(point2, point3, time, color, 1);
		CG_BlockLine(point1, point4, time, color, 1);
		CG_BlockLine(point4, point3, time, color, 1);
#else
		// Draw the 4 edges of the "minus" face
		CG_TestLine(point1, point2, time, color, 1);
		CG_TestLine(point2, point3, time, color, 1);
		CG_TestLine(point1, point4, time, color, 1);
		CG_TestLine(point4, point3, time, color, 1);
#endif

		//+ face
		point1[vec[0]] = point2[vec[0]] = point3[vec[0]] = point4[vec[0]] = maxs[vec[0]];

#ifdef SP_GAME
		CG_BlockLine(point1, point2, time, color, 1);
		CG_BlockLine(point2, point3, time, color, 1);
		CG_BlockLine(point1, point4, time, color, 1);
		CG_BlockLine(point4, point1, time, color, 1);
	}
}

void G_TestLine(vec3_t start, vec3_t end, const int color, const int time)
{
	gentity_t* te = G_TempEntity(start, EV_TESTLINE);
	VectorCopy(start, te->s.origin);
	VectorCopy(end, te->s.origin2);
	te->s.time2 = time;
	te->s.weapon = color;
	te->svFlags |= SVF_BROADCAST;
}

static void G_DebugBoxLines(vec3_t mins, vec3_t maxs, const int duration)
{
	vec3_t start = {};
	vec3_t end = {};

	const float x = maxs[0] - mins[0];
	const float y = maxs[1] - mins[1];

	// top of box
	VectorCopy(maxs, start);
	VectorCopy(maxs, end);
	start[0] -= x;
	G_TestLine(start, end, 0x00000ff, duration);
	end[0] = start[0];
	end[1] -= y;
	G_TestLine(start, end, 0x00000ff, duration);
	start[1] = end[1];
	start[0] += x;
	G_TestLine(start, end, 0x00000ff, duration);
	G_TestLine(start, maxs, 0x00000ff, duration);
	// bottom of box
	VectorCopy(mins, start);
	VectorCopy(mins, end);
	start[0] += x;
	G_TestLine(start, end, 0x00000ff, duration);
	end[0] = start[0];
	end[1] += y;
	G_TestLine(start, end, 0x00000ff, duration);
	start[1] = end[1];
	start[0] -= x;
	G_TestLine(start, end, 0x00000ff, duration);
	G_TestLine(start, mins, 0x00000ff, duration);
}
#else
		CG_TestLine(point1, point2, time, color, 1);
		CG_TestLine(point2, point3, time, color, 1);
		CG_TestLine(point1, point4, time, color, 1);
		CG_TestLine(point4, point3, time, color, 1);
	}
}
#endif

/*
===============
CG_Portal
===============
*/
static void CG_Portal(const centity_t* cent)
{
	refEntity_t ent = SHR_ZERO;

	const entityState_t* s1 = &cent->currentState;

	//FIXME: this tends to give a bad axis[1], perhaps we
	//should just do the VectorSubtraction here rather than
	//on the game side.  Would also allow camera to follow
	//a moving target.

	// create the render entity
	memset(&ent, 0, sizeof ent);
	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(s1->origin2, ent.oldorigin);
	ByteToDir(s1->eventParm, ent.axis[0]);
	PerpendicularVector(ent.axis[1], ent.axis[0]);

	// negating this tends to get the directions like they want
	// we really should have a camera roll value
	VectorSubtract(vec3_origin, ent.axis[1], ent.axis[1]);

	CrossProduct(ent.axis[0], ent.axis[1], ent.axis[2]);
	ent.reType = RT_PORTALSURFACE;
#ifdef SP_GAME
	ent.frame = s1->frame; // rotation speed
	ent.skinNum = static_cast<int>(s1->clientNum / 256.0 * 360); // roll offset
#else
	ent.oldframe = s1->powerups;
	ent.frame = s1->frame; // rotation speed
	ent.skinNum = s1->clientNum / 256.0 * 360; // roll offset
#endif

	/*
	Ghoul2 Insert Start
	*/
	CG_SetGhoul2Info(&ent, cent);
	/*
	Ghoul2 Insert End
	*/

	// add to refresh list
	cgi_R_AddRefEntityToScene(&ent);
}

/*
=========================
CG_AdjustPositionForMover

Also called by client movement prediction code
=========================
*/
#ifdef SP_GAME
void CG_AdjustPositionForMover(const vec3_t in, const int mover_num, const int at_time, vec3_t out)
{
#else
void CG_AdjustPositionForMover(const vec3_t in, const int mover_num, const int from_time, const int at_time, vec3_t out)
{
#endif
	vec3_t old_origin = { 0 }, origin = { 0 }, delta_origin = { 0 };
#ifdef SP_GAME
	//	vec3_t	oldAngles, angles, deltaAngles;

	if (mover_num <= 0)
	{
#else
	vec3_t old_angles = { 0 }, angles = { 0 }, delta_angles = { 0 };

	if (cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		VectorCopy(in, out);
		return;
	}

	if (mover_num <= 0 || mover_num >= ENTITYNUM_MAX_NORMAL)
	{
#endif
		VectorCopy(in, out);
		return;
	}

	const centity_t* cent = &cg_entities[mover_num];
	if (cent->currentState.eType != ET_MOVER)
	{
		VectorCopy(in, out);
		return;
	}

#ifdef SP_GAME
	EvaluateTrajectory(&cent->currentState.pos, cg.snap->serverTime, old_origin);
	//	EvaluateTrajectory( &cent->currentState.apos, cg.snap->serverTime, oldAngles );

	EvaluateTrajectory(&cent->currentState.pos, at_time, origin);
#else
	BG_EvaluateTrajectory(&cent->currentState.pos, from_time, old_origin);
	BG_EvaluateTrajectory(&cent->currentState.apos, from_time, old_angles);

	BG_EvaluateTrajectory(&cent->currentState.pos, at_time, origin);
	BG_EvaluateTrajectory(&cent->currentState.apos, at_time, angles);
#endif
	//	EvaluateTrajectory( &cent->currentState.apos, atTime, angles );

	VectorSubtract(origin, old_origin, delta_origin);
#ifdef SP_GAME
	//	VectorSubtract( angles, oldAngles, deltaAngles );

	VectorAdd(in, delta_origin, out);

	// FIXME: origin change when on a rotating object
}

/*
===============
CG_CalcEntityLerpPositions

===============
*/
extern char* vtos(const vec3_t v);
extern qboolean G_LimbPhysicsOn(); // g_combat.cpp (g_limbPhysics)
#if 1
void CG_CalcEntityLerpPositions(centity_t* cent)
{
	if (cent->gent && cent->gent->client && cent->gent->client->NPC_class == CLASS_VEHICLE && cent->nextState)
	{
		const float f = cg.frameInterpolation;

		cent->currentState.vehicleAngles[0] = LerpAngle(cent->currentState.vehicleAngles[0], cent->nextState->vehicleAngles[0], f);
		cent->currentState.vehicleAngles[1] = LerpAngle(cent->currentState.vehicleAngles[1], cent->nextState->vehicleAngles[1], f);
		cent->currentState.vehicleAngles[2] = LerpAngle(cent->currentState.vehicleAngles[2], cent->nextState->vehicleAngles[2], f);
	}

	if (cent->currentState.number == cg.snap->ps.clientNum)
	{
		// if the player, take position from prediction
		VectorCopy(cg.predictedPlayerState.origin, cent->lerpOrigin);
		VectorCopy(cg.predictedPlayerState.viewangles, cent->lerpAngles);
		return;
	}

	if (cent->interpolate)
	{
		// if the entity has a valid next state, interpolate a value between the frames
		// unless it is a mover with a known start and stop
		vec3_t current = {}, next = {};

		// it would be an internal error to find an entity that interpolates without
		// a snapshot ahead of the current one
		if (cg.nextSnap == nullptr)
		{
			CG_Error("CG_AddCEntity: cg.nextSnap == NULL");
		}

		const float f = cg.frameInterpolation;

		if (cent->currentState.apos.trType == TR_INTERPOLATE && cent->nextState)
		{
			EvaluateTrajectory(&cent->currentState.apos, cg.snap->serverTime, current);
			EvaluateTrajectory(&cent->nextState->apos, cg.nextSnap->serverTime, next);

			cent->lerpAngles[0] = LerpAngle(current[0], next[0], f);
			cent->lerpAngles[1] = LerpAngle(current[1], next[1], f);
			cent->lerpAngles[2] = LerpAngle(current[2], next[2], f);
		}
		if (cent->currentState.pos.trType == TR_INTERPOLATE && cent->nextState)
		{
			// this will linearize a sine or parabolic curve, but it is important
			// to not extrapolate player positions if more recent data is available
			EvaluateTrajectory(&cent->currentState.pos, cg.snap->serverTime, current);
			EvaluateTrajectory(&cent->nextState->pos, cg.nextSnap->serverTime, next);

			cent->lerpOrigin[0] = current[0] + f * (next[0] - current[0]);
			cent->lerpOrigin[1] = current[1] + f * (next[1] - current[1]);
			cent->lerpOrigin[2] = current[2] + f * (next[2] - current[2]);
			return;
		}
	}
	else
	{
		if (cent->currentState.apos.trType == TR_INTERPOLATE)
		{
			EvaluateTrajectory(&cent->currentState.apos, cg.snap->serverTime, cent->lerpAngles);
		}
		if (cent->currentState.pos.trType == TR_INTERPOLATE)
		{
			EvaluateTrajectory(&cent->currentState.pos, cg.snap->serverTime, cent->lerpOrigin);
			return;
		}
	}

	// just use the current frame and evaluate as best we can
	const trajectory_t* pos_data = &cent->currentState.pos;
	{
		const gentity_t* ent = &g_entities[cent->currentState.number];

		if (ent && ent->inuse)
		{
			if (ent->s.eFlags & EF_BLOCKED_MOVER || ent->s.pos.trType == TR_STATIONARY)
			{
				//this mover has stopped moving and is going to wig out if we predict it
				//based on last frame's info- cut across the network and use the currentOrigin
				VectorCopy(ent->currentOrigin, cent->lerpOrigin);
				pos_data = nullptr;
			}
			else
			{
				pos_data = &ent->s.pos;
			}
		}
	}

	if (pos_data)
	{
		EvaluateTrajectory(pos_data, cg.time, cent->lerpOrigin);
		// DH 2026-11-30: a cut-off body part is never drawn past what stops it on its way from where the game last had
		// it. (Between two thinks of the game its trajectory runs on through the floor or a wall: the part dipped in
		// and jumped back out when the next think found the impact.)
		const gentity_t* limb = &g_entities[cent->currentState.number];
		if (limb->inuse && limb->e_ThinkFunc == thinkF_LimbThink && limb->s.pos.trType != TR_LINEAR_STOP && G_LimbPhysicsOn())
		{
			trace_t limb_tr;
			gi.trace(&limb_tr, limb->currentOrigin, limb->mins, limb->maxs, cent->lerpOrigin,
				limb->owner ? limb->owner->s.number : ENTITYNUM_NONE, limb->clipmask, static_cast<EG2_Collision>(0), 0);
			if (!limb_tr.startsolid && limb_tr.fraction < 1.0f)
			{
				VectorCopy(limb_tr.endpos, cent->lerpOrigin);
			}
		}
	}

	// this will stomp an apos trType of TR_INTERPOLATE!!

	{
		// DH 2026-11-30: a cut-off body part that is a body (g_limbBody) is drawn by trajectories from its last state to
		// this one. Its angles from the entity itself then, as its place above: the snapshot's copy is a frame older and
		// has run out - the part turned in steps of 50 ms.
		const gentity_t* limb_ent = &g_entities[cent->currentState.number];
		EvaluateTrajectory(limb_ent->inuse && limb_ent->e_ThinkFunc == thinkF_LimbThink && limb_ent->s.apos.trType == TR_LINEAR_STOP
			? &limb_ent->s.apos : &cent->currentState.apos, cg.time, cent->lerpAngles);
	}
	// adjust for riding a mover
	CG_AdjustPositionForMover(cent->lerpOrigin, cent->currentState.groundEntityNum, cg.time, cent->lerpOrigin);
}
#else
void CG_CalcEntityLerpPositions(centity_t* cent)
{
	if (cent->currentState.number == cg.snap->ps.clientNum)
	{
		// if the player, take position from prediction
		VectorCopy(cg.predictedPlayerState.origin, cent->lerpOrigin);
		VectorCopy(cg.predictedPlayerState.viewangles, cent->lerpAngles);
		OutputDebugString(va("b=(%6.2f,%6.2f,%6.2f)\n", cent->lerpOrigin[0], cent->lerpOrigin[1], cent->lerpOrigin[2]));
		return;
	}

	if (cent->currentState.number != cg.snap->ps.clientNum && cent->interpolate && cent->currentState.pos.trType == TR_INTERPOLATE)
	{
		if (cent->interpolate)
		{
			OutputDebugString(va("[%3d] interp %4.2f t=%6d  st = %6d  nst = %6d     b=%6.2f   nb=%6.2f\n",
				cent->currentState.number,
				cg.frameInterpolation,
				cg.time,
				cg.snap->serverTime,
				cg.nextSnap->serverTime,
				cent->currentState.pos.trBase[0],
				cent->nextState.pos.trBase[0]));
		}
		else
		{
			OutputDebugString(va("[%3d] nonext %4.2f t=%6d  st = %6d  nst = %6d     b=%6.2f   nb=%6.2f\n",
				cent->currentState.number,
				cg.frameInterpolation,
				cg.time,
				cg.snap->serverTime,
				0,
				cent->currentState.pos.trBase[0],
				0.0f));
		}
	}

	//FIXME: prediction on clients in timescale results in jerky positional translation
	if (cent->interpolate &&
		(cent->currentState.number == cg.snap->ps.clientNum ||
			cent->interpolate && cent->currentState.pos.trType == TR_INTERPOLATE))
	{
		vec3_t		current, next;
		float		f;

		// it would be an internal error to find an entity that interpolates without
		// a snapshot ahead of the current one
		if (cg.nextSnap == nullptr)
		{
			CG_Error("CG_AddCEntity: cg.nextSnap == NULL");
		}

		f = cg.frameInterpolation;

		EvaluateTrajectory(&cent->currentState.apos, cg.snap->serverTime, current);
		EvaluateTrajectory(&cent->nextState.apos, cg.nextSnap->serverTime, next);

		cent->lerpAngles[0] = LerpAngle(current[0], next[0], f);
		cent->lerpAngles[1] = LerpAngle(current[1], next[1], f);
		cent->lerpAngles[2] = LerpAngle(current[2], next[2], f);

		EvaluateTrajectory(&cent->currentState.pos, cg.snap->serverTime, current);
		EvaluateTrajectory(&cent->nextState.pos, cg.nextSnap->serverTime, next);

		cent->lerpOrigin[0] = current[0] + f * (next[0] - current[0]);
		cent->lerpOrigin[1] = current[1] + f * (next[1] - current[1]);
		cent->lerpOrigin[2] = current[2] + f * (next[2] - current[2]);
		return;
	}
	// just use the current frame and evaluate as best we can
	trajectory_t* posData = &cent->currentState.pos;
	{
		gentity_t* ent = &g_entities[cent->currentState.number];

		if (ent && ent->inuse)
		{
			if (ent->s.eFlags & EF_BLOCKED_MOVER || ent->s.pos.trType == TR_STATIONARY)
			{//this mover has stopped moving and is going to wig out if we predict it
				//based on last frame's info- cut across the network and use the currentOrigin
				VectorCopy(ent->currentOrigin, cent->lerpOrigin);
				posData = nullptr;
			}
			else
			{
				posData = &ent->s.pos;
				EvaluateTrajectory(&ent->s.pos, cg.time, cent->lerpOrigin);
			}
		}
		else
		{
			EvaluateTrajectory(&cent->currentState.pos, cg.snap->serverTime, cent->lerpOrigin);
		}
	}
	EvaluateTrajectory(&cent->currentState.apos, cg.time, cent->lerpAngles);

	// adjust for riding a mover
	CG_AdjustPositionForMover(cent->lerpOrigin, cent->currentState.groundEntityNum, cg.time, cent->lerpOrigin);
}
#endif
/*
===============
CG_AddLocalSet
===============
*/

static void CG_AddLocalSet(centity_t* cent)
{
	cent->gent->setTime = cgi_S_AddLocalSet(cent->gent->soundSet, cg.refdef.vieworg, cent->lerpOrigin,
		cent->gent->s.number, cent->gent->setTime);
}

/*
-------------------------
CAS_GetBModelSound
-------------------------
*/

sfxHandle_t CAS_GetBModelSound(const char* name, const int stage)
{
	return cgi_AS_GetBModelSound(name, stage);
}

void CG_DLightThink(const centity_t* cent)
{
	if (cent->gent)
	{
		const float t_delta = cg.time - cent->gent->painDebounceTime;
		float percentage = t_delta / cent->gent->speed;
		vec3_t org = {};
		vec4_t current_rgba{};
		const gentity_t* owner = nullptr;
		int i = 0;

		if (percentage >= 1.0f)
		{
			//We hit the end
			percentage = 1.0f;
			switch (cent->gent->pushDebounceTime)
			{
			case 0: //Fading from start to final
				if (cent->gent->spawnflags & 8)
				{
					//PULSER
					if (t_delta - cent->gent->speed - cent->gent->wait >= 0)
					{
						//Time to start fading down
						cent->gent->painDebounceTime = cg.time;
						cent->gent->pushDebounceTime = 1;
						percentage = 0.0f;
					}
				}
				else
				{
					//Stick on startRGBA
					percentage = 0.0f;
				}
				break;
			case 1: //Fading from final to start
				if (t_delta - cent->gent->speed - cent->gent->radius >= 0)
				{
					//Time to start fading up
					cent->gent->painDebounceTime = cg.time;
					cent->gent->pushDebounceTime = 0;
					percentage = 0.0f;
				}
				break;
			case 2: //Fading from 0 intensity to start intensity
				//Time to start fading from start to final
				cent->gent->painDebounceTime = cg.time;
				cent->gent->pushDebounceTime = 0;
				percentage = 0.0f;
				break;
			case 3: //Fading from current intensity to 0 intensity
				//Time to turn off
				cent->gent->misc_dlight_active = qfalse;
				cent->gent->e_clThinkFunc = clThinkF_NULL;
				cent->gent->s.eType = ET_GENERAL;
				cent->gent->svFlags &= ~SVF_BROADCAST;
				return;
			default:
				break;
			}
		}

		switch (cent->gent->pushDebounceTime)
		{
		case 0: //Fading from start to final
			for (i = 0; i < 4; i++)
			{
				current_rgba[i] = cent->gent->startRGBA[i] + (cent->gent->finalRGBA[i] - cent->gent->startRGBA[i]) *
					percentage;
			}
			break;
		case 1: //Fading from final to start
			for (i = 0; i < 4; i++)
			{
				current_rgba[i] = cent->gent->finalRGBA[i] + (cent->gent->startRGBA[i] - cent->gent->finalRGBA[i]) *
					percentage;
			}
			break;
		case 2: //Fading from 0 intensity to start
			for (i = 0; i < 3; i++)
			{
				current_rgba[i] = cent->gent->startRGBA[i];
			}
			current_rgba[3] = cent->gent->startRGBA[3] * percentage;
			break;
		case 3: //Fading from current intensity to 0
			for (i = 0; i < 3; i++)
			{
				//FIXME: use last
				current_rgba[i] = cent->gent->startRGBA[i];
			}
			current_rgba[3] = cent->gent->startRGBA[3] - cent->gent->startRGBA[3] * percentage;
			break;
		default:
			return;
		}

		if (cent->gent->owner)
		{
			owner = cent->gent->owner;
		}
		else
		{
			owner = cent->gent;
		}

		if (owner->s.pos.trType == TR_INTERPOLATE)
		{
			VectorCopy(cg_entities[owner->s.number].lerpOrigin, org);
		}
		else
		{
			VectorCopy(owner->currentOrigin, org);
		}

		cgi_R_AddLightToScene(org, current_rgba[3] * 10, current_rgba[0], current_rgba[1], current_rgba[2]);
	}
}

void CG_Limb(const centity_t* cent)
{
	//first time we're drawn, remove us from the owner ent
	if (cent->gent && cent->gent->owner && cent->gent->owner->ghoul2.size())
	{
		gentity_t* owner = cent->gent->owner;

		// (2026-12-20, a crash after cutting battle droids apart) the body this limb came from can be gone: freed while the
		// limb was out of sight (its first frame here not run yet), and its slot taken by something with a ghoul2 model but
		// no client - another cut piece. Nothing of that body is left to change.
		if (!owner->inuse || !owner->client)
		{
			cent->gent->e_clThinkFunc = clThinkF_NULL;
			return;
		}

		if (cent->gent->aimDebounceTime)
		{
			//done with dismemberment, just waiting to mark owner dismemberable again
			if (cent->gent->aimDebounceTime > cg.time)
			{
				//still waiting
				return;
			}
			//done!
			owner->client->dismembered = false;
			//done!
			cent->gent->e_clThinkFunc = clThinkF_NULL;
		}
		else
		{
			extern cvar_t* g_saberRealisticCombat;

			if (cent->gent->target) //stubTagName )
			{
				//add smoke to cap surf, spawn effect
				if (cent->gent->delay <= cg.time)
				{
					//debounced so it only plays effect once every 50ms
					const class_t npc_class = cent->gent->owner->client->NPC_class;

					if (npc_class != CLASS_ATST && npc_class != CLASS_GONK &&
						npc_class != CLASS_INTERROGATOR && npc_class != CLASS_MARK1 &&
						npc_class != CLASS_MARK2 && npc_class != CLASS_MOUSE &&
						npc_class != CLASS_PROBE && npc_class != CLASS_PROTOCOL &&
						npc_class != CLASS_R2D2 && npc_class != CLASS_R5D2 &&
						npc_class != CLASS_SEEKER && npc_class != CLASS_SENTRY &&
						npc_class != CLASS_SBD && npc_class != CLASS_BATTLEDROID &&
						npc_class != CLASS_DROIDEKA && npc_class != CLASS_OBJECT &&
						npc_class != CLASS_ASSASSIN_DROID && npc_class != CLASS_SABER_DROID)
					{
						//Only the humanoids bleed
						const int new_bolt = gi.G2API_AddBolt(&owner->ghoul2[owner->playerModel], cent->gent->target);
						if (new_bolt != -1)
						{
							cent->gent->delay = cg.time + 1500;
							CG_PlayEffectBolted("saber/limb_bolton", owner->playerModel, new_bolt, owner->s.number, owner->s.origin); //ent origin used to make FX culling work
						}
					}
					else
					{
						//Only the humanoids bleed
						const int new_bolt = gi.G2API_AddBolt(&owner->ghoul2[owner->playerModel], cent->gent->target);
						if (new_bolt != -1)
						{
							cent->gent->delay = cg.time + 2500;
							CG_PlayEffectBolted("env/small_fire", owner->playerModel, new_bolt, owner->s.number, owner->s.origin); //ent origin used to make FX culling work
						}
					}
				}
			}

			if (cent->gent->target2) //limbName
			{
				//turn the limb off
				//NOTE: MUST use G2SURFACEFLAG_NODESCENDANTS
				gi.G2API_SetSurfaceOnOff(&owner->ghoul2[owner->playerModel], cent->gent->target2, 0x00000100);
				//G2SURFACEFLAG_NODESCENDANTS
			}
			if (cent->gent->target3) //stubCapName )
			{
				//turn on caps
				gi.G2API_SetSurfaceOnOff(&owner->ghoul2[owner->playerModel], cent->gent->target3, 0);
			}
			if (owner->weaponModel[0] > 0)
			{
				//the corpse hasn't dropped their weapon
				if (cent->gent->count == BOTH_DISMEMBER_RARM || cent->gent->count == BOTH_DISMEMBER_TORSO1)
				{
					//FIXME: is this first check needed with this lower one?
					gi.G2API_RemoveGhoul2Model(owner->ghoul2, owner->weaponModel[0]);
					owner->weaponModel[0] = -1;
				}
			}
			if (owner->client->NPC_class == CLASS_PROTOCOL || g_saberRealisticCombat->integer)
			{
				//wait 100ms before allowing owner to be dismembered again
				cent->gent->aimDebounceTime = cg.time + 100;
				return;
			}
			//done!
			cent->gent->e_clThinkFunc = clThinkF_NULL;
		}
	}
}

extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
qboolean MatrixMode = qfalse;
qboolean SaberlockCamMode = qfalse;
extern cvar_t* g_skippingcin;

void CG_MatrixEffect(const centity_t* cent)
{
	float MATRIX_EFFECT_TIME = 1000.0f;

	if (cent->currentState.boltInfo & MEF_MULTI_SPIN)
	{
		//multiple spins
		if (cent->currentState.time2 > 0)
		{
			//with a custom amount of time per spin
			MATRIX_EFFECT_TIME = cent->currentState.time2;
		}
	}
	else
	{
		if (cent->currentState.eventParm
			&& cent->currentState.eventParm != MATRIX_EFFECT_TIME)
		{
			//not a falling multi-spin, so stretch out the effect over the whole desired length (or: condenses it, too)
			MATRIX_EFFECT_TIME = cent->currentState.eventParm;
		}
	}
	const float total_elapsed_time = static_cast<float>(cg.time - cent->currentState.time);
	float elapsed_time = total_elapsed_time;
	bool stop_effect = total_elapsed_time > cent->currentState.eventParm || cg.missionStatusShow || in_camera;

	if (!stop_effect && cent->currentState.boltInfo & MEF_HIT_GROUND_STOP && g_entities[cent->currentState.
		otherEntityNum].client)
	{
		if (g_entities[cent->currentState.otherEntityNum].client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			stop_effect = true;
		}
		else if (g_entities[cent->currentState.otherEntityNum].client->NPC_class == CLASS_VEHICLE)
		{
			const Vehicle_t* p_veh = g_entities[cent->currentState.otherEntityNum].m_pVehicle;
			if (p_veh && !(p_veh->m_ulFlags & VEH_FLYING))
			{
				stop_effect = true;
			}
		}
	}
	if (!stop_effect && cent->currentState.boltInfo & MEF_LOOK_AT_ENEMY)
	{
		if (!g_entities[cent->currentState.otherEntityNum].lastEnemy ||
			!g_entities[cent->currentState.otherEntityNum].lastEnemy->inuse)
		{
			stop_effect = true;
		}
	}

	if (stop_effect)
	{
		//time is up or this is a falling spin and they hit the ground or mission end screen is up
		cg.overrides.active &= ~(CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_3RD_PERSON_ANG | CG_OVERRIDE_3RD_PERSON_POF);
		cg.overrides.thirdPersonHorzOffset = 0;
		cg.overrides.thirdPersonAngle = 0;
		cg.overrides.thirdPersonPitchOffset = 0;
		cg.overrides.thirdPersonRange = 0;

		if (g_skippingcin->integer)
		{
			//skipping?  don't mess with timescale
		}
		else
		{
			//set it back to 1
			cgi_Cvar_Set("timescale", "1.0");
		}
		MatrixMode = qfalse;
		cent->gent->e_clThinkFunc = clThinkF_NULL;
		cent->gent->e_ThinkFunc = thinkF_G_FreeEntity;
		cent->gent->nextthink = cg.time + 500;
		return;
	}
	while (elapsed_time > MATRIX_EFFECT_TIME)
	{
		elapsed_time -= MATRIX_EFFECT_TIME;
	}

	MatrixMode = qtrue;

	if (cent->currentState.boltInfo & MEF_LOOK_AT_ENEMY)
	{
		vec3_t to_enemy = {};
		vec3_t to_enemy_angles = {};

		VectorCopy(cg_entities[g_entities[cent->currentState.otherEntityNum].lastEnemy->s.number].lerpOrigin, to_enemy);
		VectorSubtract(cg_entities[cent->currentState.otherEntityNum].lerpOrigin, to_enemy, to_enemy);
		vectoangles(to_enemy, to_enemy_angles);

		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_ANG;
		cg.overrides.thirdPersonAngle =
			to_enemy_angles[1] -
			cg_entities[cent->currentState.otherEntityNum].lerpAngles[1] +
			145.0f;
		cg.overrides.thirdPersonAngle = AngleNormalize180(cg.overrides.thirdPersonAngle);

		const float MATRIX_EFFECT_TIME_HALF = MATRIX_EFFECT_TIME / 2.0f;
		float X = 1.0f;
		if (elapsed_time > MATRIX_EFFECT_TIME_HALF)
		{
			X -= (elapsed_time - MATRIX_EFFECT_TIME_HALF) / MATRIX_EFFECT_TIME_HALF;
		}
		cg.overrides.thirdPersonAngle *= X;
		cg.overrides.thirdPersonPitchOffset = 0.0f;
		cg.overrides.thirdPersonRange = cg_thirdPersonRange.value * 3.0f;
	}

	if (!(cent->currentState.boltInfo & MEF_NO_SPIN))
	{
		//rotate around them
		//rotate
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_ANG;
		cg.overrides.thirdPersonAngle = 360.0f * elapsed_time / MATRIX_EFFECT_TIME;

		if (cent->currentState.boltInfo & MEF_REVERSE_SPIN)
		{
			cg.overrides.thirdPersonAngle *= -1;
		}
	}

	//do all the slowdown and vert bob stuff
	if (cent->currentState.angles2[0])
	{
		cgi_Cvar_Set("timescale", va("%4.2f", cent->currentState.angles2[0]));
	}
	else if (!(cent->currentState.boltInfo & MEF_NO_TIMESCALE))
	{
		//ramp the timescale
		//slowdown
		float timescale = elapsed_time / MATRIX_EFFECT_TIME;
		if (timescale < 0.01f)
		{
			timescale = 0.01f;
		}
		cgi_Cvar_Set("timescale", va("%4.2f", timescale));
	}
	else
	{
		//FIXME: MEF_HIT_GROUND_STOP: if they're on the ground, stop spinning and stop timescale
	}

	if (!(cent->currentState.boltInfo & MEF_NO_VERTBOB))
	{
		//bob the pitch
		//pitch
		//dip - FIXME: use pitchOffet?
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_POF;
		cg.overrides.thirdPersonPitchOffset = cg_thirdPersonPitchOffset.value;
		if (elapsed_time < MATRIX_EFFECT_TIME * 0.33f)
		{
			cg.overrides.thirdPersonPitchOffset -= 30.0f * elapsed_time / (MATRIX_EFFECT_TIME * 0.33);
		}
		else if (elapsed_time > MATRIX_EFFECT_TIME * 0.66f)
		{
			cg.overrides.thirdPersonPitchOffset -= 30.0f * (MATRIX_EFFECT_TIME - elapsed_time) / (MATRIX_EFFECT_TIME *
				0.33);
		}
		else
		{
			cg.overrides.thirdPersonPitchOffset -= 30.0f;
		}
	}

	if (!(cent->currentState.boltInfo & MEF_NO_RANGEVAR))
	{
		//vary the camera range
		//pull back
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_RNG;
		cg.overrides.thirdPersonRange = cg_thirdPersonRange.value;
		if (elapsed_time < MATRIX_EFFECT_TIME * 0.33)
		{
			cg.overrides.thirdPersonRange += 80.0f * elapsed_time / (MATRIX_EFFECT_TIME * 0.33);
		}
		else if (elapsed_time > MATRIX_EFFECT_TIME * 0.66)
		{
			cg.overrides.thirdPersonRange += 80.0f * (MATRIX_EFFECT_TIME - elapsed_time) / (MATRIX_EFFECT_TIME * 0.33);
		}
		else
		{
			cg.overrides.thirdPersonRange += 80.0f;
		}
	}
}

void CG_StasisEffect(const centity_t* cent)
{
	float STASIS_EFFECT_TIME = 75.0f;

	if (cent->currentState.boltInfo & MEF_MULTI_SPIN)
	{
		//multiple spins
		if (cent->currentState.time2 > 0)
		{
			//with a custom amount of time per spin
			STASIS_EFFECT_TIME = cent->currentState.time2;
		}
	}
	else
	{
		if (cent->currentState.eventParm
			&& cent->currentState.eventParm != STASIS_EFFECT_TIME)
		{
			//not a falling multi-spin, so stretch out the effect over the whole desired length (or: condenses it, too)
			STASIS_EFFECT_TIME = cent->currentState.eventParm;
		}
	}
	const float total_elapsed_time = static_cast<float>(cg.time - cent->currentState.time);
	float elapsed_time = total_elapsed_time;
	bool stop_effect = total_elapsed_time > cent->currentState.eventParm || cg.missionStatusShow || in_camera;

	if (!stop_effect && cent->currentState.boltInfo & MEF_HIT_GROUND_STOP && g_entities[cent->currentState.
		otherEntityNum].client)
	{
		if (g_entities[cent->currentState.otherEntityNum].client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			stop_effect = true;
		}
		else if (g_entities[cent->currentState.otherEntityNum].client->NPC_class == CLASS_VEHICLE)
		{
			const Vehicle_t* p_veh = g_entities[cent->currentState.otherEntityNum].m_pVehicle;
			if (p_veh && !(p_veh->m_ulFlags & VEH_FLYING))
			{
				stop_effect = true;
			}
		}
	}
	if (!stop_effect && cent->currentState.boltInfo & MEF_LOOK_AT_ENEMY)
	{
		if (!g_entities[cent->currentState.otherEntityNum].lastEnemy ||
			!g_entities[cent->currentState.otherEntityNum].lastEnemy->inuse)
		{
			stop_effect = true;
		}
	}

	if (stop_effect)
	{
		//time is up or this is a falling spin and they hit the ground or mission end screen is up
		cg.overrides.active &= ~(CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_3RD_PERSON_ANG | CG_OVERRIDE_3RD_PERSON_POF);
		cg.overrides.thirdPersonHorzOffset = 0;
		cg.overrides.thirdPersonAngle = 0;
		cg.overrides.thirdPersonPitchOffset = 0;
		cg.overrides.thirdPersonRange = 0;

		if (g_skippingcin->integer)
		{
			//skipping?  don't mess with timescale
		}
		else
		{
			//set it back to 1
			cgi_Cvar_Set("timescale", "1.0");
		}
		MatrixMode = qfalse;
		cent->gent->e_clThinkFunc = clThinkF_NULL;
		cent->gent->e_ThinkFunc = thinkF_G_FreeEntity;
		cent->gent->nextthink = cg.time + 500;
		return;
	}
	while (elapsed_time > STASIS_EFFECT_TIME)
	{
		elapsed_time -= STASIS_EFFECT_TIME;
	}

	MatrixMode = qtrue;

	if (cent->currentState.boltInfo & MEF_LOOK_AT_ENEMY)
	{
		vec3_t to_enemy = {};
		vec3_t to_enemy_angles = {};

		VectorCopy(cg_entities[g_entities[cent->currentState.otherEntityNum].lastEnemy->s.number].lerpOrigin, to_enemy);
		VectorSubtract(cg_entities[cent->currentState.otherEntityNum].lerpOrigin, to_enemy, to_enemy);
		vectoangles(to_enemy, to_enemy_angles);

		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_ANG;
		cg.overrides.thirdPersonAngle =
			to_enemy_angles[1] -
			cg_entities[cent->currentState.otherEntityNum].lerpAngles[1] +
			145.0f;
		cg.overrides.thirdPersonAngle = AngleNormalize180(cg.overrides.thirdPersonAngle);

		const float STASIS_EFFECT_TIME_HALF = STASIS_EFFECT_TIME / 2.0f;
		float X = 1.0f;
		if (elapsed_time > STASIS_EFFECT_TIME_HALF)
		{
			X -= (elapsed_time - STASIS_EFFECT_TIME_HALF) / STASIS_EFFECT_TIME_HALF;
		}
		cg.overrides.thirdPersonAngle *= X;
		cg.overrides.thirdPersonPitchOffset = 0.0f;
		cg.overrides.thirdPersonRange = cg_thirdPersonRange.value * 3.0f;
	}

	//do all the slowdown and vert bob stuff
	if (cent->currentState.angles2[0])
	{
		cgi_Cvar_Set("timescale", va("%4.2f", cent->currentState.angles2[0]));
	}
	else if (!(cent->currentState.boltInfo & MEF_NO_TIMESCALE))
	{
		//ramp the timescale
		//slowdown
		float timescale = elapsed_time / STASIS_EFFECT_TIME;
		if (timescale < 0.01f)
		{
			timescale = 0.01f;
		}
		cgi_Cvar_Set("timescale", va("%4.2f", timescale));
	}
	else
	{
		//FIXME: MEF_HIT_GROUND_STOP: if they're on the ground, stop spinning and stop timescale
	}
}

/*
==================
CG_MPShieldWallThink

The MP portable shield wall (g_items.cpp G_MPPlaceShieldWall, 2026-12-03), MP FX_DrawPortableShield:
a quad of the shield's size, red for an enemy's, flickering when hit.
==================
*/
void CG_MPShieldWallThink(const centity_t* cent)
{
	if (cent->currentState.eFlags & EF_NODRAW || !cent->currentState.time2)
	{
		return;
	}

	const int xaxis = cent->currentState.time2 >> 24 & 1;
	const float halfHeight = (cent->currentState.time2 >> 16 & 255) * 0.5f;
	const float halfWidth = static_cast<float>(cent->currentState.time2 & 0xffff);
	const qboolean red = cent->currentState.otherentityNum2 ? qtrue : qfalse;
	const qboolean hit = cent->currentState.frame ? qtrue : qfalse;

	const qhandle_t shader = cgi_R_RegisterShader(red
		? hit ? "gfx/misc/red_dmgshield" : "gfx/misc/red_portashield"
		: hit ? "gfx/misc/blue_dmgshield" : "gfx/misc/blue_portashield");

	vec3_t side = { 0, 0, 0 };
	side[xaxis ? 0 : 1] = halfWidth;

	polyVert_t verts[4] = {};
	const float corner[4][3] = { { -1, -1, 0 },{ 1, -1, 1 },{ 1, 1, 1 },{ -1, 1, 0 } };
	for (int i = 0; i < 4; i++)
	{
		VectorMA(cent->lerpOrigin, corner[i][0], side, verts[i].xyz);
		verts[i].xyz[2] += corner[i][1] * halfHeight;
		verts[i].st[0] = corner[i][0] > 0 ? 1.0f : 0.0f;
		verts[i].st[1] = corner[i][1] > 0 ? 0.0f : 1.0f;
		verts[i].modulate[0] = verts[i].modulate[1] = verts[i].modulate[2] = verts[i].modulate[3] = 255;
	}
	cgi_R_AddPolyToScene(shader, 4, verts);

	// and the back face
	polyVert_t back[4];
	for (int i = 0; i < 4; i++)
	{
		back[i] = verts[3 - i];
	}
	cgi_R_AddPolyToScene(shader, 4, back);
}

static void CG_Think(const centity_t* cent)
{
	if (!cent->gent)
	{
		return;
	}

	CEntity_ThinkFunc(cent); //	cent->gent->clThink(cent);
}
#else
	VectorSubtract(angles, old_angles, delta_angles);

	VectorAdd(in, delta_origin, out);

	// FIXME: origin change when on a rotating object
}
#endif

/*
===============
CG_Clouds

fx_cloudlayer (g_misc.c, 2026-11-19: bespin_undercity), as SP's: the renderer's RT_CLOUDS
===============
*/
static void CG_Clouds(const centity_t* cent)
{
#ifdef SP_GAME
	refEntity_t ent = {};
#else
	static qhandle_t haze = 0, haze2 = 0;
	const entityState_t* s1 = &cent->currentState;
	refEntity_t ent = { 0 };

	if (!haze)
	{
		haze = trap->R_RegisterShader("gfx/world/haze");
		haze2 = trap->R_RegisterShader("gfx/world/haze2");
	}

	memset(&ent, 0, sizeof ent);
#endif

	VectorCopy(cent->lerpOrigin, ent.origin);

	ent.shaderRGBA[0] = ent.shaderRGBA[1] = ent.shaderRGBA[2] = ent.shaderRGBA[3] = 255;

#ifdef SP_GAME
	ent.radius = cent->gent->radius;
	ent.backlerp = cent->gent->wait;

	ent.reType = RT_CLOUDS;

	if (cent->gent->spawnflags & 1) // TUBE type, the one with a hole in the middle
	{
		ent.rotation = cent->gent->random;
		ent.renderfx = RF_GROW; // tube flag
	}

	if (cent->gent->spawnflags & 2) // ALT type, uses a different shader
	{
		ent.customShader = cgi_R_RegisterShader("gfx/world/haze2");
	}
	else
	{
		ent.customShader = cgi_R_RegisterShader("gfx/world/haze");
	}

	cgi_R_AddRefEntityToScene(&ent);
}
#else
	ent.radius = s1->angles2[0];
	ent.backlerp = s1->angles2[2];
	ent.reType = RT_CLOUDS;

	if (s1->time2 & 1)
	{
		// TUBE type, the one with a hole in the middle
		ent.rotation = s1->angles2[1];
		ent.renderfx = RF_GROW; // tube flag
	}
	ent.customShader = s1->time2 & 2 ? haze2 : haze; // ALT type, a different shader

	trap->R_AddRefEntityToScene(&ent);
}

/*
=============================
CG_InterpolateEntityPosition
=============================
*/
static void CG_InterpolateEntityPosition(centity_t* cent)
{
	vec3_t current = { 0 }, next = { 0 };

	// it would be an internal error to find an entity that interpolates without
	// a snapshot ahead of the current one
	if (cg.nextSnap == NULL)
	{
		trap->Error(ERR_DROP, "CG_InterpoateEntityPosition: cg.nextSnap == NULL");
		return;
	}

	const float f = cg.frameInterpolation;

	// this will linearize a sine or parabolic curve, but it is important
	// to not extrapolate player positions if more recent data is available
	BG_EvaluateTrajectory(&cent->currentState.pos, cg.snap->serverTime, current);
	BG_EvaluateTrajectory(&cent->nextState.pos, cg.nextSnap->serverTime, next);

	cent->lerpOrigin[0] = current[0] + f * (next[0] - current[0]);
	cent->lerpOrigin[1] = current[1] + f * (next[1] - current[1]);
	cent->lerpOrigin[2] = current[2] + f * (next[2] - current[2]);

	BG_EvaluateTrajectory(&cent->currentState.apos, cg.snap->serverTime, current);
	BG_EvaluateTrajectory(&cent->nextState.apos, cg.nextSnap->serverTime, next);

	cent->lerpAngles[0] = LerpAngle(current[0], next[0], f);
	cent->lerpAngles[1] = LerpAngle(current[1], next[1], f);
	cent->lerpAngles[2] = LerpAngle(current[2], next[2], f);
}

/*
===============
CG_CalcEntityLerpPositions

===============
*/
void CG_CalcEntityLerpPositions(centity_t* cent)
{
	qboolean go_away = qfalse;

	// if this player does not want to see extrapolated players
	if (!cg_smoothClients.integer)
	{
		// make sure the clients use TR_INTERPOLATE
		if (cent->currentState.number != cg.clientNum && cent->currentState.number < MAX_CLIENTS || cent->currentState.
			eType == ET_NPC)
		{
			cent->currentState.pos.trType = TR_INTERPOLATE;
			cent->nextState.pos.trType = TR_INTERPOLATE;
		}
	}

	if (cg.predictedPlayerState.m_iVehicleNum &&
		cg.predictedPlayerState.m_iVehicleNum == cent->currentState.number &&
		cent->currentState.eType == ET_NPC && cent->currentState.NPC_class == CLASS_VEHICLE)
	{
		//special case for vehicle we are riding
		const centity_t* veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];

		if (veh->currentState.owner == cg.predictedPlayerState.clientNum)
		{
			//only do this if the vehicle is pilotted by this client and predicting properly
			BG_EvaluateTrajectory(&cent->currentState.pos, cg.time, cent->lerpOrigin);
			BG_EvaluateTrajectory(&cent->currentState.apos, cg.time, cent->lerpAngles);
			return;
		}
	}

	if (cent->interpolate && cent->currentState.pos.trType == TR_INTERPOLATE)
	{
		CG_InterpolateEntityPosition(cent);
		return;
	}

	// first see if we can interpolate between two snaps for
	// linear extrapolated clients
	if (cent->interpolate && cent->currentState.pos.trType == TR_LINEAR_STOP
		&& (cent->currentState.number != cg.clientNum && cent->currentState.number < MAX_CLIENTS || cent->currentState.
			eType == ET_NPC))
	{
		CG_InterpolateEntityPosition(cent);
		go_away = qtrue;
	}
	else if (cent->interpolate &&
		cent->currentState.eType == ET_NPC && cent->currentState.NPC_class == CLASS_VEHICLE)
	{
		CG_InterpolateEntityPosition(cent);
		go_away = qtrue;
	}
	else
	{
		// just use the current frame and evaluate as best we can
		BG_EvaluateTrajectory(&cent->currentState.pos, cg.time, cent->lerpOrigin);
		BG_EvaluateTrajectory(&cent->currentState.apos, cg.time, cent->lerpAngles);
	}

#if 0
	if (cent->hasRagOffset && cent->ragOffsetTime < cg.time)
	{ //take all of the offsets from last frame and normalize the total direction and add it in
		vec3_t slideDir;
		vec3_t preOffset;
		vec3_t addedOffset;
		vec3_t	playerMins = { -15, -15, DEFAULT_MINS_2 };
		vec3_t	playerMaxs = { 15, 15, DEFAULT_MAXS_2 };
		trace_t tr;

		//VectorSubtract(cent->lerpOrigin, callData->bonePos, slideDir);
		VectorCopy(cent->ragOffsets, slideDir);
		VectorNormalize(slideDir);

		//Store it in case we want to go back
		VectorCopy(cent->lerpOriginOffset, preOffset);

		//just add a little at a time
		VectorMA(cent->lerpOriginOffset, 0.4f, slideDir, cent->lerpOriginOffset);

		if (VectorLength(cent->lerpOriginOffset) > 10.0f)
		{ //don't go too far away
			VectorCopy(preOffset, cent->lerpOriginOffset);
		}
		else
		{
			//Let's trace there to make sure we can make it
			VectorAdd(cent->lerpOrigin, cent->lerpOriginOffset, addedOffset);
			CG_Trace(&tr, cent->lerpOrigin, playerMins, playerMaxs, addedOffset, cent->currentState.number, MASK_PLAYERSOLID);

			if (tr.startsolid || tr.allsolid || tr.fraction != 1.0f)
			{ //can't get there
				VectorCopy(preOffset, cent->lerpOriginOffset);
			}
			else
			{
				/*
				if (cent->lerpOriginOffset[2] > 4.0f)
				{ //don't go too far off the ground
					cent->lerpOriginOffset[2] = 4.0f;
				}
				*/
				//I guess I just don't want this happening.
				cent->lerpOriginOffset[2] = 0.0f;
			}
		}

		//done with this bit
		cent->hasRagOffset = qfalse;
		VectorClear(cent->ragOffsets);
		cent->ragOffsetTime = cg.time + 50;
	}

	//See if we should add in the offset for ragdoll
	if (cent->isRagging && ((cent->currentState.eFlags & EF_DEAD) || (cent->currentState.eFlags & EF_RAG)))
	{
		VectorAdd(cent->lerpOrigin, cent->lerpOriginOffset, cent->lerpOrigin);
	}
#endif

	if (go_away)
	{
		return;
	}

	// adjust for riding a mover if it wasn't rolled into the predicted
	// player state
	if (cent->currentState.number != cg.clientNum)
	{
		CG_AdjustPositionForMover(cent->lerpOrigin, cent->currentState.groundEntityNum,
			cg.snap->serverTime, cg.time, cent->lerpOrigin);
	}
}

void CG_G2Animated(centity_t* cent);

static void CG_FX(centity_t* cent)
{
	vec3_t fx_dir = { 0 };
	int efx_index = 0;

	if (cent->miscTime > cg.time)
	{
		return;
	}

	const entityState_t* s1 = &cent->currentState;

	if (!s1)
	{
		return;
	}

	if (s1->model_index2 == FX_STATE_OFF)
	{
		// fx not active
		return;
	}

	if (s1->model_index2 < FX_STATE_ONE_SHOT_LIMIT)
	{
		// fx is single shot
		if (cent->muzzleFlashTime == s1->model_index2)
		{
			return;
		}
		// fx is single shot
		if (cent->muzzleOverheatTime == s1->model_index2)
		{
			return;
		}

		cent->muzzleFlashTime = s1->model_index2;
		cent->muzzleOverheatTime = s1->model_index2;
	}

	cent->miscTime = cg.time + s1->speed + Q_flrand(0.0f, 1.0f) * s1->time;

	AngleVectors(s1->angles, fx_dir, 0, 0);

	if (!fx_dir[0] && !fx_dir[1] && !fx_dir[2])
	{
		fx_dir[1] = 1;
	}

	if (cgs.gameEffects[s1->modelIndex])
	{
		efx_index = cgs.gameEffects[s1->modelIndex];
	}
	else
	{
		const char* s = CG_ConfigString(CS_EFFECTS + s1->modelIndex);
		if (s && s[0])
		{
			efx_index = trap->FX_RegisterEffect(s);
			cgs.gameEffects[s1->modelIndex] = efx_index;
		}
	}

	if (efx_index)
	{
		if (s1->isPortalEnt)
		{
			trap->FX_PlayEffectID(efx_index, cent->lerpOrigin, fx_dir, -1, -1, qtrue);
		}
		else
		{
			trap->FX_PlayEffectID(efx_index, cent->lerpOrigin, fx_dir, -1, -1, qfalse);
		}
	}
}
#endif

/*
===============
CG_AddCEntity

===============
*/
static void CG_AddCEntity(centity_t* cent)
{
	// event-only entities will have been dealt with already
	if (cent->currentState.eType >= ET_EVENTS)
	{
		return;
	}

#ifdef SP_GAME
	//we must have restarted the game
	if (!cent->gent)
	{
		return;
	}

	cent->snapShotTime = cg.time;

	// calculate the current origin
	CG_CalcEntityLerpPositions(cent);

	// add automatic effects
	CG_EntityEffects(cent);

	// add local sound set if any
	if (cent->gent && cent->gent->soundSet && cent->gent->soundSet[0] && cent->currentState.eType != ET_MOVER)
	{
		CG_AddLocalSet(cent);
	}
	/*
	Ghoul2 Insert Start
	*/
	// do this before we copy the data to refEnts
	if (cent->gent && cent->gent->ghoul2.IsValid()) // SJE: gent tested just above
	{
		trap_G2_SetGhoul2ModelIndexes(cent->gent->ghoul2, cgs.model_draw, cgs.skins);
	}
#else
	if (cg.predictedPlayerState.pm_type == PM_INTERMISSION)
	{
		//don't render anything then
		if (cent->currentState.eType == ET_GENERAL ||
			cent->currentState.eType == ET_PLAYER ||
			cent->currentState.eType == ET_INVISIBLE)
		{
			return;
		}
		if (cent->currentState.eType == ET_NPC)
		{
			//NPC in intermission
			if (cent->currentState.NPC_class == CLASS_VEHICLE)
			{
				//don't render vehicles in intermissions, allow other NPCs for scripts
				return;
			}
		}
	}

	// don't render when we are in spec, happens occasionally on map_restart and such
	if (cg.predictedPlayerState.clientNum == cent->currentState.number && cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		return;
	}

	// calculate the current origin
	CG_CalcEntityLerpPositions(cent);

	// add local sound set if any
	if (cent->currentState.soundSetIndex && cent->currentState.eType != ET_MOVER)
	{
		const char* sound_set = CG_ConfigString(CS_AMBIENT_SET + cent->currentState.soundSetIndex);

		if (sound_set && sound_set[0])
		{
			trap->S_AddLocalSet(sound_set, cg.refdef.vieworg, cent->lerpOrigin, cent->currentState.number, cg.time);
		}
	}

	// add automatic effects
	CG_EntityEffects(cent);
#endif

	/*
	Ghoul2 Insert End
	*/

	switch (cent->currentState.eType)
	{
	default:
#ifdef SP_GAME
		CG_Error("Bad entity type: %i\n", cent->currentState.eType);
#else
		trap->Error(ERR_DROP, "Bad entity type: %i\n", cent->currentState.eType);
		break;

	case ET_FX:
		CG_FX(cent);
#endif
		break;
	case ET_INVISIBLE:
	case ET_PUSH_TRIGGER:
	case ET_TELEPORT_TRIGGER:
	case ET_TERRAIN:
		break;
	case ET_GENERAL:
#ifdef SP_GAME
	{
		PROFILE_ZONE("cgame: general entity");
		CG_General(cent);
	}
	break;
	case ET_PLAYER:
	{
		PROFILE_ZONE("cgame: player or NPC (CG_Player)");
		CG_Player(cent);
	}
#else
		CG_General(cent);
		break;
	case ET_PLAYER:
		CG_Player(cent);
#endif
	break;
	case ET_ITEM:
		CG_Item(cent);
		break;
	case ET_MISSILE:
#ifdef SP_GAME
	{
		PROFILE_ZONE("cgame: missile");
		CG_Missile(cent);
	}
#else
		CG_Missile(cent);
		break;
	case ET_SPECIAL:
		CG_Special(cent);
		break;
	case ET_HOLOCRON:
		CG_General(cent);
#endif
	break;
	case ET_MOVER:
		CG_Mover(cent);
		break;
	case ET_BEAM:
#ifdef SP_GAME
		CG_Beam(cent, 0);
#else
		if (cent->currentState.generic1 == 1)
		{
			CG_TargetBeam(cent); // fx_target_beam (2026-11-19)
		}
		else if (cent->currentState.generic1 == 2)
		{
			CG_Clouds(cent); // fx_cloudlayer (2026-11-19)
		}
		else
		{
			CG_Beam(cent);
		}
#endif
		break;
	case ET_PORTAL:
		CG_Portal(cent);
		break;
	case ET_SPEAKER:
#ifdef SP_GAME
		if (cent->gent && cent->gent->soundSet && cent->gent->soundSet[0])
		{
			break;
		}
		CG_Speaker(cent);
		break;
	case ET_THINKER:
		CG_General(cent);
		CG_Think(cent);
		break;
	case ET_CLOUD: // dumb
		CG_Clouds(cent);
#else
		CG_Speaker(cent);
		break;
	case ET_NPC: //An entity that wants to be able to use ghoul2 humanoid (and other) anims. Like a player, but not.
		CG_G2Animated(cent);
		break;
	case ET_TEAM:
		break;
	case ET_BODY:
		CG_General(cent);
#endif
		break;
	case ET_GRAPPLE:
		CG_Grapple(cent);
		break;
	}
}

#ifdef SP_GAME
/*
DH 2026-12-02: the piece of a saber cut is drawn from the first frame on.
A body's cuts are read from the game as they are in this frame (CG_SaberSliceApply), its piece is an entity of its own
and comes with a snapshot: the one the game makes after its next frame when the player's saber cut (his moves run
between two frames), and the cgame draws up to one frame behind the game. For 50 - 100 ms the cut-away half was drawn
by no one (a picture series: the legs of a held body hang, its upper body is gone for two pictures, then there again).
Until a snapshot has it, a new piece is drawn by the game's state of it - drawn only: its effects, its sounds and its
client think begin with the snapshot as before.
*/
constexpr int SABERSLICE_PIECE_NEW_MS = 250; // so long after its cut at most (a piece out of sight is in no snapshot either)

static void CG_AddNewSlicePieces()
{
	extern int g_saberSliceNewTime; // g_combat.cpp
	if (cg.time >= g_saberSliceNewTime + SABERSLICE_PIECE_NEW_MS || cg.time < g_saberSliceNewTime - SABERSLICE_PIECE_NEW_MS)
	{
		return; // no new piece
	}
	for (int i = MAX_CLIENTS; i < ENTITYNUM_WORLD; i++)
	{
		gentity_t* piece = &g_entities[i];
		if (!piece->inuse || !piece->saberSliceInvert || piece->saberSliceCount <= 0 || piece->saberSliceCount > MAX_SABER_SLICES
			|| piece->s.eType != ET_THINKER || !piece->ghoul2.IsValid())
		{
			continue;
		}
		const int cut_time = piece->saberSliceTime[piece->saberSliceCount - 1]; // (a piece's own cut is its last one: G_SaberSlice)
		centity_t* cent = &cg_entities[i];
		if (cg.time >= cut_time + SABERSLICE_PIECE_NEW_MS || cg.time < cut_time - SABERSLICE_PIECE_NEW_MS
			|| cent->snapShotTime == cg.time || cent->currentValid || !cent->gent)
		{
			continue; // an old one, or the snapshot has it (CG_AddCEntity has drawn it)
		}
		cent->currentState = piece->s;
		cent->interpolate = qfalse;
		CG_CalcEntityLerpPositions(cent);
		trap_G2_SetGhoul2ModelIndexes(piece->ghoul2, cgs.model_draw, cgs.skins);
		CG_General(cent);
	}
#else
void CG_ManualEntityRender(centity_t* cent)
{
	CG_AddCEntity(cent);
#endif
}

/*
===============
CG_AddPacketEntities

===============
*/
void CG_AddPacketEntities(const qboolean is_portal)
{
	int num = 0;
	centity_t* cent = NULL;

	if (is_portal)
	{
		for (num = 0; num < cg.snap->numEntities; num++)
		{
			cent = &cg_entities[cg.snap->entities[num].number];

			if (cent->currentState.isPortalEnt)
			{
				CG_AddCEntity(cent);
			}
		}
		return;
	}

	// set cg.frameInterpolation
	if (cg.nextSnap)
	{
		const int delta = cg.nextSnap->serverTime - cg.snap->serverTime;
		if (delta == 0)
		{
			cg.frameInterpolation = 0;
		}
		else
		{
			cg.frameInterpolation = (float)(cg.time - cg.snap->serverTime) / delta;
		}
	}
	else
	{
		cg.frameInterpolation = 0; // actually, it should never be used, because
		// no entities should be marked as interpolating
	}

	// the auto-rotating items will all have the same axis
	cg.autoAngles[0] = 0;
#ifdef SP_GAME
	cg.autoAngles[1] = (cg.time & 2047) * 360 / 2048.0f;
#else
	cg.autoAngles[1] = (double)(cg.time & 2047) * 360 / 2048.0;
#endif
	cg.autoAngles[2] = 0;

	cg.autoAnglesFast[0] = 0;
	cg.autoAnglesFast[1] = (cg.time & 1023) * 360 / 1024.0f;
	cg.autoAnglesFast[2] = 0;

	AnglesToAxis(cg.autoAngles, cg.autoAxis);
	AnglesToAxis(cg.autoAnglesFast, cg.autoAxisFast);

	// Reset radar entities
	cg.radarEntityCount = 0;
#ifndef SP_GAME
	cg.bracketedEntityCount = 0;
#endif

	// generate and add the entity from the playerstate
	playerState_t* ps = &cg.predictedPlayerState;

#ifdef SP_GAME
	PlayerStateToEntityState(ps, &cg_entities[ps->clientNum].currentState);

	// add each entity sent over by the server
	centity_t* stuck_saber = nullptr;
#else
	CG_CheckPlayerG2Weapons(ps, &cg_entities[cg.predictedPlayerState.clientNum]);
	BG_PlayerStateToEntityState(ps, &cg_entities[cg.predictedPlayerState.clientNum].currentState, qfalse);

	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//add the vehicle I'm riding first
		centity_t* stuck_saber = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];

		if (stuck_saber->currentState.owner == cg.predictedPlayerState.clientNum)
		{
			// OpenJK #1350: the vehicle's predicted playerstate never carries iModelScale, keep the scale the snapshot gave
			const int savedModelScale = stuck_saber->currentState.iModelScale;
			BG_PlayerStateToEntityState(&cg.predictedVehicleState, &stuck_saber->currentState, qfalse);
			stuck_saber->currentState.eType = ET_NPC;
			stuck_saber->currentState.iModelScale = savedModelScale;

			stuck_saber->currentState.pos.trType = TR_INTERPOLATE;
		}
		CG_AddCEntity(stuck_saber);
		stuck_saber->bodyHeight = cg.time; //indicate we have already been added
	}

	CG_AddCEntity(&cg_entities[cg.predictedPlayerState.clientNum]);

	/*
	// lerp the non-predicted value for lightning gun origins
	CG_CalcEntityLerpPositions( &cg_entities[ cg.snap->ps.clientNum ] );
	*/
	//No longer have to do this.

	// add each entity sent over by the server
	int stuck_sabers = 0;
#endif
	for (num = 0; num < cg.snap->numEntities; num++)
	{
#ifndef SP_GAME
		// Don't re-add ents that have been predicted.
		if (cg.snap->entities[num].number != cg.snap->ps.clientNum)
		{
#endif
		cent = &cg_entities[cg.snap->entities[num].number];

#ifdef SP_GAME
		if (!stuck_saber && cent->currentState.weapon == WP_SABER && WP_SaberIsStuckInBody(cent->gent))
		{
			stuck_saber = cent; // 2026-12-22: after its body, which it is drawn by (one at most: the player's thrown one)
			continue;
		}
		CG_AddCEntity(cent);
	}
	if (stuck_saber)
	{
		CG_AddCEntity(stuck_saber);
	}
	CG_AddNewSlicePieces(); // (DH 2026-12-02: the pieces of saber cuts no snapshot has yet)
#else
			if (CG_SaberIsStuckInBody(cent))
			{
				stuck_sabers++;
				continue; // (below)
			}
			if (cent->currentState.eType == ET_PLAYER &&
				cent->currentState.m_iVehicleNum)
			{
				//add his veh first
				int j = 0;

				while (j < cg.snap->numEntities)
				{
					if (cg.snap->entities[j].number == cent->currentState.m_iVehicleNum)
					{
						centity_t* stuck_saber = &cg_entities[cg.snap->entities[j].number];

						CG_AddCEntity(stuck_saber);
						stuck_saber->bodyHeight = cg.time; //indicate we have already been added
						break;
					}

					j++;
				}
			}
			else if (cent->currentState.eType == ET_NPC &&
				cent->currentState.m_iVehicleNum &&
				cent->bodyHeight == cg.time)
			{
				//never add a vehicle with a pilot, his pilot entity will get him added first.
				//if we were to add the vehicle after the pilot, the pilot's bolt would lag a frame behind.
				continue;
			}
			CG_AddCEntity(cent);
		}
	}
	for (num = 0; stuck_sabers && num < cg.snap->numEntities; num++)
	{
		cent = &cg_entities[cg.snap->entities[num].number];
		if (CG_SaberIsStuckInBody(cent))
		{
			CG_AddCEntity(cent);
			stuck_sabers--;
		}
	}
#endif

	for (num = 0; num < cg_numpermanents; num++)
	{
		cent = cg_permanents[num];
		if (cent->currentValid)
		{
			CG_AddCEntity(cent);
		}
	}
}

//rww - This function is not currently called. Use it as the client-side ROFF
//callback once that's implemented fully.
void CG_ROFF_NotetrackCallback(const centity_t* cent, const char* notetrack)
{
	int i = 0, r = 0, object_id = 0;
#ifdef SP_GAME
	char type[256]{};
	char argument[512]{};
	char addl_arg[512]{};
#else
	char type[256] = { 0 };
	char argument[512] = { 0 };
	char addl_arg[512] = { 0 };
#endif
	char err_msg[256] = { 0 };
	int addl_args = 0;

	if (!cent || !notetrack)
	{
		return;
	}

	//notetrack = "effect effects/explosion1.efx 0+0+64 0-0-1";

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
		argument[r] = notetrack[i];
		r++;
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
		addl_args = 1;

		i++;
		r = 0;
		while (notetrack[i])
		{
			addl_arg[r] = notetrack[i];
			r++;
			i++;
		}
		addl_arg[r] = '\0';
	}

	if (strcmp(type, "effect") == 0)
	{
#ifdef SP_GAME
		char t[64]{};
#else
		char t[64] = { 0 };
#endif
		vec3_t parsed_offset = { 0 };
		int posoffset_gathered = 0;
		if (!addl_args)
		{
			//sprintf(errMsg, "Offset position argument for 'effect' type is invalid.");
			//goto functionend;
			VectorClear(parsed_offset);
			goto defaultoffsetposition;
		}

		i = 0;

		while (posoffset_gathered < 3)
		{
			r = 0;
			while (addl_arg[i] && addl_arg[i] != '+' && addl_arg[i] != ' ')
			{
				t[r] = addl_arg[i];
				r++;
				i++;
			}
			t[r] = '\0';
			i++;
			if (!r)
			{
				//failure..
				//sprintf(errMsg, "Offset position argument for 'effect' type is invalid.");
				//goto functionend;
				VectorClear(parsed_offset);
				i = 0;
				goto defaultoffsetposition;
			}
			parsed_offset[posoffset_gathered] = atof(t);
			posoffset_gathered++;
		}

		if (posoffset_gathered < 3)
		{
#ifdef SP_GAME
			Q_strncpyz(err_msg, "Offset position argument for 'effect' type is invalid.", sizeof err_msg);
#else
			Com_sprintf(err_msg, sizeof err_msg, "Offset position argument for 'effect' type is invalid.");
#endif
			goto functionend;
		}

		i--;

		if (addl_arg[i] != ' ')
		{
			addl_args = 0;
		}

	defaultoffsetposition:

#ifdef SP_GAME
		object_id = theFxScheduler.RegisterEffect(argument);
#else
		object_id = trap->FX_RegisterEffect(argument);
#endif

		if (object_id)
		{
			vec3_t up = { 0 };
			vec3_t right = { 0 };
			vec3_t forward = { 0 };
			vec3_t use_origin = { 0 };
			vec3_t use_angles = { 0 };
			if (addl_args)
			{
#ifdef SP_GAME
				vec3_t parsed_angles{};
#else
				vec3_t parsed_angles = { 0 };
#endif
				int angles_gathered = 0;
				//if there is an additional argument for an effect it is expected to be XANGLE-YANGLE-ZANGLE
				i++;
				while (angles_gathered < 3)
				{
					r = 0;
					while (addl_arg[i] && addl_arg[i] != '-')
					{
						t[r] = addl_arg[i];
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

					parsed_angles[angles_gathered] = atof(t);
					angles_gathered++;
				}

				if (angles_gathered)
				{
					VectorCopy(parsed_angles, use_angles);
				}
				else
				{
					//failed to parse angles from the extra argument provided..
					VectorCopy(cent->lerpAngles, use_angles);
				}
			}
			else
			{
				//if no constant angles, play in direction entity is facing
				VectorCopy(cent->lerpAngles, use_angles);
			}

			AngleVectors(use_angles, forward, right, up);

			VectorCopy(cent->lerpOrigin, use_origin);

			//forward
			use_origin[0] += forward[0] * parsed_offset[0];
			use_origin[1] += forward[1] * parsed_offset[0];
			use_origin[2] += forward[2] * parsed_offset[0];

			//right
			use_origin[0] += right[0] * parsed_offset[1];
			use_origin[1] += right[1] * parsed_offset[1];
			use_origin[2] += right[2] * parsed_offset[1];

			//up
			use_origin[0] += up[0] * parsed_offset[2];
			use_origin[1] += up[1] * parsed_offset[2];
			use_origin[2] += up[2] * parsed_offset[2];

#ifdef SP_GAME
			theFxScheduler.PlayEffect(object_id, use_origin, use_angles);
#else
			trap->FX_PlayEffectID(object_id, use_origin, use_angles, -1, -1, qfalse);
#endif
		}
	}
	else if (strcmp(type, "sound") == 0)
	{
		object_id = cgi_S_RegisterSound(argument);
		cgi_S_StartSound(cent->lerpOrigin, cent->currentState.number, CHAN_BODY, object_id);
	}
	else if (strcmp(type, "loop") == 0)
	{
		//handled server-side
		return;
	}
	//else if ...
	else
	{
		if (type[0])
		{
			Com_Printf("^3Warning: \"%s\" is an invalid ROFF notetrack function\n", type);
		}
		else
		{
			Com_Printf("^3Warning: Notetrack is missing function and/or arguments\n");
		}
	}

	return;

functionend:
	Com_Printf("^3Type-specific notetrack error: %s\n", err_msg);
}
