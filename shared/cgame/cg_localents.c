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

#include "cgame/cgi_names.h"

// cg_localents.c -- every frame, generate renderer commands for locally
// processed entities, like smoke puffs, gibs, shells, etc.

#ifdef SP_GAME
#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"

constexpr auto MAX_LOCAL_ENTITIES = 512;
#else
#include "cgame/cg_local.h"

#define	MAX_LOCAL_ENTITIES	2048 // 512
#endif
localEntity_t cg_localEntities[MAX_LOCAL_ENTITIES];
localEntity_t cg_activeLocalEntities; // double linked list
localEntity_t* cg_freeLocalEntities; // single linked list

#ifdef SP_GAME
/*
===================
CG_InitLocalEntities

This is called at startup and for tournement restarts
===================
*/

void CG_InitLocalEntities()
{
#else
/*
===================
CG_InitLocalEntities

This is called at startup and for tournament restarts
===================
*/
void CG_InitLocalEntities(void)
{
#endif
	memset(cg_localEntities, 0, sizeof cg_localEntities);
	cg_activeLocalEntities.next = &cg_activeLocalEntities;
	cg_activeLocalEntities.prev = &cg_activeLocalEntities;
	cg_freeLocalEntities = cg_localEntities;
	for (int i = 0; i < MAX_LOCAL_ENTITIES - 1; i++)
	{
		cg_localEntities[i].next = &cg_localEntities[i + 1];
	}
}

/*
==================
CG_FreeLocalEntity
==================
*/
static void CG_FreeLocalEntity(localEntity_t* le)
{
#ifdef SP_GAME
	// SAFETY: prevent NULL dereference (fixes C6011)
	if (le == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "CG_FreeLocalEntity: le is NULL\n");
		return;
	}

	if (le->prev == NULL || le->next == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "CG_FreeLocalEntity: invalid localEntity links\n");
#else
	if (!le->prev)
	{
		trap->Error(ERR_DROP, "CG_FreeLocalEntity: not active");
#endif
		return;
	}

	// remove from the doubly linked active list
	le->prev->next = le->next;
	le->next->prev = le->prev;

	// the free list is only singly linked
	le->next = cg_freeLocalEntities;
	cg_freeLocalEntities = le;
}

/*
===================
CG_AllocLocalEntity

Will allways succeed, even if it requires freeing an old active entity
===================
*/
#ifdef SP_GAME
localEntity_t* CG_AllocLocalEntity()
{
	// SAFETY: ensure free list is valid before use
	if (cg_freeLocalEntities == NULL)
	{
		// no free entities, so free the one at the end of the chain
		if (cg_activeLocalEntities.prev == NULL)
		{
			Com_Printf(S_COLOR_YELLOW "CG_AllocLocalEntity: no free LEs and active list has no prev\n");
			return NULL;
		}
#else
localEntity_t* CG_AllocLocalEntity(void)
{
	// If no free entities, free the oldest active one.
	if (!cg_freeLocalEntities)
	{
#endif

		CG_FreeLocalEntity(cg_activeLocalEntities.prev);

#ifdef SP_GAME
		// after freeing, we still expect cg_freeLocalEntities to be non-NULL
		if (cg_freeLocalEntities == NULL)
		{
			Com_Printf(S_COLOR_YELLOW "CG_AllocLocalEntity: cg_freeLocalEntities still NULL after CG_FreeLocalEntity\n");
			return NULL;
		}
#else
	}

	// Safety: cg_freeLocalEntities can still be NULL if the free list is corrupted.
	if (!cg_freeLocalEntities)
	{
		Com_Printf("CG_AllocLocalEntity WARNING: cg_freeLocalEntities is NULL\n");
		return NULL;
#endif
	}

	localEntity_t* le = cg_freeLocalEntities;
	cg_freeLocalEntities = cg_freeLocalEntities->next;

#ifdef SP_GAME
	if (le == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "CG_AllocLocalEntity: le is NULL after taking from free list\n");
		return NULL;
	}
#endif

	// Safe: le is guaranteed non‑NULL here.
	memset(le, 0, sizeof(*le));

	// link into the active list
	le->next = cg_activeLocalEntities.next;
	le->prev = &cg_activeLocalEntities;

#ifdef SP_GAME
	if (cg_activeLocalEntities.next != NULL)
	{
		cg_activeLocalEntities.next->prev = le;
	}

	cg_activeLocalEntities.next = le;
	le->ownerGentNum = -1;

	return le;
}
#else
	cg_activeLocalEntities.next->prev = le;
	cg_activeLocalEntities.next = le;

	return le;
}

/*
====================================================================================

FRAGMENT PROCESSING

A fragment localentity interacts with the environment in some way (hitting walls),
or generates more localentities along a trail.

====================================================================================
*/

/*
================
CG_BloodTrail

Leave expanding blood puffs behind gibs
================
*/
static void CG_BloodTrail(const localEntity_t* le)
{
	const int step = 150;
	int t = step * ((cg.time - cg.frametime + step) / step);
	const int t2 = step * (cg.time / step);

	for (; t <= t2; t += step)
	{
		vec3_t new_origin = { 0 };
		BG_EvaluateTrajectory(&le->pos, t, new_origin);

		localEntity_t* blood = CG_SmokePuff(new_origin, vec3_origin,
			20, // radius
			1, 1, 1, 1, // color
			2000, // trailTime
			t, // startTime
			0, // fadeInTime
			0, // flags
			/*cgs.media.bloodTrailShader*/0);
		// use the optimized version
		blood->leType = LE_FALL_SCALE_FADE;
		// drop a total of 40 units over its lifetime
		blood->pos.trDelta[2] = 40;
	}
}

/*
================
CG_FragmentBounceMark
================
*/
static void CG_FragmentBounceMark(localEntity_t* le)
{
	//	int radius;

	if (le->leMarkType == LEMT_BLOOD)
	{
		//	radius = 16 + (rand()&31);
		//	CG_ImpactMark( cgs.media.bloodMarkShader, trace->endpos, trace->plane.normal, Q_flrand(0.0f, 1.0f)*360, 1,1,1,1, qtrue, radius, qfalse );
	}
	else if (le->leMarkType == LEMT_BURN)
	{
		//	radius = 8 + (rand()&15);
		//	CG_ImpactMark( cgs.media.burnMarkShader, trace->endpos, trace->plane.normal, Q_flrand(0.0f, 1.0f)*360, 1,1,1,1, qtrue, radius, qfalse );
	}

	// don't allow a fragment to make multiple marks, or they pile up while settling
	le->leMarkType = LEMT_NONE;
}
#endif

/*
====================================================================================

FRAGMENT PROCESSING

A fragment localentity interacts with the environment in some way (hitting walls),
or generates more localentities along a trail.

====================================================================================
*/

/*
================
CG_FragmentBounceSound
================
*/
static void CG_FragmentBounceSound(localEntity_t* le, const trace_t* trace)
{
	// half the fragments will make a bounce sounds
	if (rand() & 1)
	{
		sfxHandle_t s = 0;

		switch (le->leBounceSoundType)
		{
		case LEBS_ROCK:
			s = cgs.media.rockBounceSound[Q_irand(0, 1)];
			break;
		case LEBS_METAL:
			s = cgs.media.metalBounceSound[Q_irand(0, 1)];
			// FIXME: make sure that this sound is registered properly...might still be rock bounce sound....
			break;
		default:
#ifdef SP_GAME
			break;
#else
			return;
#endif
		}

		if (s)
		{
			cgi_S_StartSound(trace->endpos, ENTITYNUM_WORLD, CHAN_AUTO, s);
		}

		// bouncers only make the sound once...
		// FIXME: arbitrary...change if it bugs you
		le->leBounceSoundType = LEBS_NONE;
	}
	else if (rand() & 1)
	{
		// we may end up bouncing again, but each bounce reduces the chance of playing the sound again or they may make a lot of noise when they settle
		// FIXME: maybe just always do this??
		le->leBounceSoundType = LEBS_NONE;
	}
}

/*
================
CG_ReflectVelocity
================
*/
static void CG_ReflectVelocity(localEntity_t* le, const trace_t* trace)
{
	vec3_t velocity = { 0 };

	// reflect the velocity on the trace plane
	const int hitTime = cg.time - cg.frametime + cg.frametime * trace->fraction;
#ifdef SP_GAME
	EvaluateTrajectoryDelta(&le->pos, hitTime, velocity);
#else
	BG_EvaluateTrajectoryDelta(&le->pos, hitTime, velocity);
#endif
	const float dot = DotProduct(velocity, trace->plane.normal);
	VectorMA(velocity, -2 * dot, trace->plane.normal, le->pos.trDelta);

	VectorScale(le->pos.trDelta, le->bounceFactor, le->pos.trDelta);

	VectorCopy(trace->endpos, le->pos.trBase);
	le->pos.trTime = cg.time;

	// check for stop, making sure that even on low FPS systems it doesn't bobble
	if (trace->allsolid ||
		trace->plane.normal[2] > 0 &&
		(le->pos.trDelta[2] < 40 || le->pos.trDelta[2] < -cg.frametime * le->pos.trDelta[2]))
	{
		le->pos.trType = TR_STATIONARY;
	}
#ifndef SP_GAME
	else
	{
	}
#endif
}

/*
================
CG_AddFragment
================
*/
static void CG_AddFragment(localEntity_t* le)
{
	vec3_t newOrigin = { 0 };
#ifdef SP_GAME
	trace_t trace;

	const int t = le->endTime - cg.time;

	if (t < FRAG_FADE_TIME)
	{
		le->refEntity.renderfx |= RF_ALPHA_FADE;
		le->refEntity.shaderRGBA[0] = le->refEntity.shaderRGBA[1] = le->refEntity.shaderRGBA[2] = 255;
		le->refEntity.shaderRGBA[3] = static_cast<float>(t) / FRAG_FADE_TIME * 255.0f;
	}

	if (le->pos.trType == TR_STATIONARY)
	{
		if (!(cgi_CM_PointContents(le->refEntity.origin, 0) & CONTENTS_SOLID))
		{
			// thing is no longer in solid, so let gravity take it back
			VectorCopy(le->refEntity.origin, le->pos.trBase);
			VectorClear(le->pos.trDelta);
			le->pos.trTime = cg.time;
			le->pos.trType = TR_GRAVITY;
		}
#else
	trace_t trace = { 0 };

	if (le->forceAlpha)
	{
		le->refEntity.renderfx |= RF_FORCE_ENT_ALPHA;
		le->refEntity.shaderRGBA[3] = le->forceAlpha;
	}

	if (le->pos.trType == TR_STATIONARY)
	{
		const int t = le->endTime - cg.time;
		if (t < SINK_TIME * 2)
		{
			le->refEntity.renderfx |= RF_FORCE_ENT_ALPHA;
			float t_e = (float)(le->endTime - cg.time) / (SINK_TIME * 2);
			t_e = (int)(t_e * 255);

			if (t_e > 255)
			{
				t_e = 255;
			}
			if (t_e < 1)
			{
				t_e = 1;
			}

			if (le->refEntity.shaderRGBA[3] && t_e > le->refEntity.shaderRGBA[3])
			{
				t_e = le->refEntity.shaderRGBA[3];
			}

			le->refEntity.shaderRGBA[3] = t_e;

			trap->R_AddRefEntityToScene(&le->refEntity);
		}
		else
		{
#endif

		cgi_R_AddRefEntityToScene(&le->refEntity);

#ifdef SP_GAME
		return;
	}

	// calculate new position
	EvaluateTrajectory(&le->pos, cg.time, newOrigin);

	le->refEntity.renderfx |= RF_LIGHTING_ORIGIN;
	VectorCopy(newOrigin, le->refEntity.lightingOrigin);

	// trace a line from previous position to new position
	CG_Trace(&trace, le->refEntity.origin, nullptr, nullptr, newOrigin, le->ownerGentNum, CONTENTS_SOLID);
#else
		}

		return;
	}

	// calculate new position
	BG_EvaluateTrajectory(&le->pos, cg.time, newOrigin);

	// trace a line from previous position to new position
	CG_Trace(&trace, le->refEntity.origin, NULL, NULL, newOrigin, -1, CONTENTS_SOLID);
#endif
	if (trace.fraction == 1.0)
	{
		// still in free fall
		VectorCopy(newOrigin, le->refEntity.origin);

		if (le->leFlags & LEF_TUMBLE)
		{
			vec3_t angles = { 0 };

#ifdef SP_GAME
			EvaluateTrajectory(&le->angles, cg.time, angles);
#else
			BG_EvaluateTrajectory(&le->angles, cg.time, angles);
#endif
			AnglesToAxis(angles, le->refEntity.axis);
#ifdef SP_GAME
			for (auto& axi : le->refEntity.axis)
			{
				VectorScale(axi, le->radius, axi);
			}
#else
			ScaleModelAxis(&le->refEntity);
#endif
		}

		cgi_R_AddRefEntityToScene(&le->refEntity);

#ifdef SP_GAME
		return;
	}

	// if it is in a nodrop zone, remove it
	// this keeps gibs from waiting at the bottom of pits of death
	// and floating levels
	if (cgi_CM_PointContents(trace.endpos, 0) & CONTENTS_NODROP)
	{
		CG_FreeLocalEntity(le);
		return;
	}

	// do a bouncy sound
	CG_FragmentBounceSound(le, &trace);
#else
		// add a blood trail
		if (le->leBounceSoundType == LEBS_BLOOD)
		{
			CG_BloodTrail(le);
		}

		return;
	}

	// if it is in a nodrop zone, remove it
	// this keeps gibs from waiting at the bottom of pits of death
	// and floating levels
	if (CG_PointContents(trace.endpos, 0) & CONTENTS_NODROP)
	{
		CG_FreeLocalEntity(le);
		return;
	}

	if (!trace.startsolid)
	{
		// leave a mark
		CG_FragmentBounceMark(le);

		// do a bouncy sound
		CG_FragmentBounceSound(le, &trace);

		if (le->bounceSound)
		{
			//specified bounce sound (debris)
			trap->S_StartSound(le->pos.trBase, ENTITYNUM_WORLD, CHAN_AUTO, le->bounceSound);
		}
#endif

	// reflect the velocity on the trace plane
	CG_ReflectVelocity(le, &trace);
	//FIXME: if LEF_TUMBLE, change avelocity too?

	cgi_R_AddRefEntityToScene(&le->refEntity);
}

#ifdef SP_GAME
/*
=====================================================================

TRIVIAL LOCAL ENTITIES

These only do simple scaling or modulation before passing to the renderer
=====================================================================
*/

/*
** CG_AddTeleporterEffect
*/
static void CG_AddTeleporterEffect(localEntity_t* le)
{
	refEntity_t* re = &le->refEntity;

	const float c = (le->endTime - cg.time) / static_cast<float>(le->endTime - le->startTime);

	re->shaderRGBA[0] =
		re->shaderRGBA[1] =
		re->shaderRGBA[2] =
		re->shaderRGBA[3] = 0xff * c;

	cgi_R_AddRefEntityToScene(re);
}
#else
}
#endif

/*
** CG_AddFadeRGB
*/
static void CG_AddFadeRGB(localEntity_t* le)
{
	refEntity_t* re = &le->refEntity;

	float c = (le->endTime - cg.time) * le->lifeRate;
	c *= 0xff;

	re->shaderRGBA[0] = le->color[0] * c;
	re->shaderRGBA[1] = le->color[1] * c;
	re->shaderRGBA[2] = le->color[2] * c;
	re->shaderRGBA[3] = le->color[3] * c;

	cgi_R_AddRefEntityToScene(re);
}

#ifndef SP_GAME
/*
==================
CG_AddMoveScaleFade
==================
*/
static void CG_AddMoveScaleFade(localEntity_t* le)
{
	float c = 0.0f;
	vec3_t delta = { 0 };

	refEntity_t* re = &le->refEntity;

	if (le->fadeInTime > le->startTime && cg.time < le->fadeInTime)
	{
		// fade / grow time
		c = 1.0 - (float)(le->fadeInTime - cg.time) / (le->fadeInTime - le->startTime);
	}
	else
	{
		// fade / grow time
		c = (le->endTime - cg.time) * le->lifeRate;
	}

	re->shaderRGBA[3] = 0xff * c * le->color[3];

	if (!(le->leFlags & LEF_PUFF_DONT_SCALE))
	{
		re->radius = le->radius * (1.0 - c) + 8;
	}

	BG_EvaluateTrajectory(&le->pos, cg.time, re->origin);

	// if the view would be "inside" the sprite, kill the sprite
	// so it doesn't add too much overdraw
	VectorSubtract(re->origin, cg.refdef.vieworg, delta);
	const float len = VectorLength(delta);
	if (len < le->radius)
	{
		CG_FreeLocalEntity(le);
		return;
	}

	trap->R_AddRefEntityToScene(re);
}
#endif

/*
==================
CG_AddPuff
==================
*/
static void CG_AddPuff(localEntity_t* le)
{
	vec3_t delta = { 0 };

	refEntity_t* re = &le->refEntity;

	// fade / grow time
	const float c = (le->endTime - cg.time) / (float)(le->endTime - le->startTime);

	re->shaderRGBA[0] = le->color[0] * c;
	re->shaderRGBA[1] = le->color[1] * c;
	re->shaderRGBA[2] = le->color[2] * c;

	if (!(le->leFlags & LEF_PUFF_DONT_SCALE))
	{
		re->radius = le->radius * (1.0 - c) + 8;
	}

#ifdef SP_GAME
	EvaluateTrajectory(&le->pos, cg.time, re->origin);
#else
	BG_EvaluateTrajectory(&le->pos, cg.time, re->origin);
#endif

	// if the view would be "inside" the sprite, kill the sprite
	// so it doesn't add too much overdraw
	VectorSubtract(re->origin, cg.refdef.vieworg, delta);
	const float len = VectorLength(delta);
	if (len < le->radius)
	{
		CG_FreeLocalEntity(le);
		return;
	}

	cgi_R_AddRefEntityToScene(re);
}

#ifdef SP_GAME
/*
================
CG_AddLocalLight
================
*/
static void CG_AddLocalLight(const localEntity_t* le)
{
	// There should be a light if this is being used, but hey...
	if (le->light)
	{
		float light = static_cast<float>(cg.time - le->startTime) / (le->endTime - le->startTime);

		if (light < 0.5)
		{
			light = 1.0;
		}
		else
		{
			light = 1.0 - (light - 0.5) * 2;
		}

		light = le->light * light;

		cgi_R_AddLightToScene(le->refEntity.origin, light, le->lightColor[0], le->lightColor[1], le->lightColor[2]);
	}
}

//---------------------------------------------------
static void CG_AddFadeModel(localEntity_t* le)
{
	refEntity_t* ent = &le->refEntity;

	if (cg.time < le->startTime)
	{
		CG_FreeLocalEntity(le);
		return;
	}

	const float frac = 1.0f - static_cast<float>(cg.time - le->startTime) / static_cast<float>(le->endTime - le->
		startTime);

	ent->shaderRGBA[0] = le->color[0] * frac;
	ent->shaderRGBA[1] = le->color[1] * frac;
	ent->shaderRGBA[2] = le->color[2] * frac;
	ent->shaderRGBA[3] = le->color[3] * frac;

	EvaluateTrajectory(&le->pos, cg.time, ent->origin);

	// add the entity
	cgi_R_AddRefEntityToScene(ent);
}
#endif

// NOTE: this is 100% for the demp2 alt-fire effect, so changes to the visual effect will affect game side demp2 code
//---------------------------------------------------
static void CG_AddFadeScaleModel(localEntity_t* le)
{
	refEntity_t* ent = &le->refEntity;

	float frac = (cg.time - le->startTime) / (float)(le->endTime - le->startTime);

	frac *= frac * frac;
	// yes, this is completely ridiculous...but it causes the shell to grow slowly then "explode" at the end

	ent->nonNormalizedAxes = qtrue;

	AxisCopy(axisDefault, ent->axis);

	VectorScale(ent->axis[0], le->radius * frac, ent->axis[0]);
	VectorScale(ent->axis[1], le->radius * frac, ent->axis[1]);
	VectorScale(ent->axis[2], le->radius * 0.5f * frac, ent->axis[2]);

	frac = 1.0f - frac;

	ent->shaderRGBA[0] = le->color[0] * frac;
	ent->shaderRGBA[1] = le->color[1] * frac;
	ent->shaderRGBA[2] = le->color[2] * frac;
	ent->shaderRGBA[3] = le->color[3] * frac;

	// add the entity
	cgi_R_AddRefEntityToScene(ent);
}

#ifdef SP_GAME
// create a quad that doesn't use a refEnt.  Currently only for use with the DebugNav drawing so it doesn't have to use fx
//------------------------------------------
static void CG_AddQuad(const localEntity_t* le)
{
	polyVert_t verts[4]{};

	VectorCopy(le->refEntity.origin, verts[0].xyz);
	verts[0].xyz[0] -= le->radius;
	verts[0].xyz[1] -= le->radius;
	verts[0].st[0] = 0;
	verts[0].st[1] = 0;

	for (auto& vert : verts)
	{
		vert.modulate[0] = le->color[0];
		vert.modulate[1] = le->color[1];
		vert.modulate[2] = le->color[2];
		vert.modulate[3] = le->color[3];
	}

	VectorCopy(le->refEntity.origin, verts[1].xyz);
	verts[1].xyz[0] -= le->radius;
	verts[1].xyz[1] += le->radius;
	verts[1].st[0] = 0;
	verts[1].st[1] = 1;

	VectorCopy(le->refEntity.origin, verts[2].xyz);
	verts[2].xyz[0] += le->radius;
	verts[2].xyz[1] += le->radius;
	verts[2].st[0] = 1;
	verts[2].st[1] = 1;

	VectorCopy(le->refEntity.origin, verts[3].xyz);
	verts[3].xyz[0] += le->radius;
	verts[3].xyz[1] -= le->radius;
	verts[3].st[0] = 1;
	verts[3].st[1] = 0;

	cgi_R_AddPolyToScene(le->refEntity.customShader, 4, verts);
}

// create a sprite that doesn't use a refEnt.  Currently only for use with the DebugNav drawing so it doesn't have to use fx
//------------------------------------------
static void CG_AddSprite(const localEntity_t* le)
{
	polyVert_t verts[4]{};

	VectorCopy(le->refEntity.origin, verts[0].xyz);
	VectorMA(verts[0].xyz, -le->radius, cg.refdef.viewaxis[2], verts[0].xyz);
	VectorMA(verts[0].xyz, -le->radius, cg.refdef.viewaxis[1], verts[0].xyz);
	verts[0].st[0] = 0;
	verts[0].st[1] = 0;

	for (auto& vert : verts)
	{
		vert.modulate[0] = le->color[0];
		vert.modulate[1] = le->color[1];
		vert.modulate[2] = le->color[2];
		vert.modulate[3] = le->color[3];
	}

	VectorCopy(le->refEntity.origin, verts[1].xyz);
	VectorMA(verts[1].xyz, -le->radius, cg.refdef.viewaxis[2], verts[1].xyz);
	VectorMA(verts[1].xyz, le->radius, cg.refdef.viewaxis[1], verts[1].xyz);
	verts[1].st[0] = 0;
	verts[1].st[1] = 1;

	VectorCopy(le->refEntity.origin, verts[2].xyz);
	VectorMA(verts[2].xyz, le->radius, cg.refdef.viewaxis[2], verts[2].xyz);
	VectorMA(verts[2].xyz, le->radius, cg.refdef.viewaxis[1], verts[2].xyz);
	verts[2].st[0] = 1;
	verts[2].st[1] = 1;

	VectorCopy(le->refEntity.origin, verts[3].xyz);
	VectorMA(verts[3].xyz, le->radius, cg.refdef.viewaxis[2], verts[3].xyz);
	VectorMA(verts[3].xyz, -le->radius, cg.refdef.viewaxis[1], verts[3].xyz);
	verts[3].st[0] = 1;
	verts[3].st[1] = 0;

	cgi_R_AddPolyToScene(le->refEntity.customShader, 4, verts);
#else
/*
===================
CG_AddScaleFade

For rocket smokes that hang in place, fade out, and are
removed if the view passes through them.
There are often many of these, so it needs to be simple.
===================
*/
static void CG_AddScaleFade(localEntity_t* le)
{
	vec3_t delta = { 0 };

	refEntity_t* re = &le->refEntity;

	// fade / grow time
	const float c = (le->endTime - cg.time) * le->lifeRate;

	re->shaderRGBA[3] = 0xff * c * le->color[3];
	re->radius = le->radius * (1.0 - c) + 8;

	// if the view would be "inside" the sprite, kill the sprite
	// so it doesn't add too much overdraw
	VectorSubtract(re->origin, cg.refdef.vieworg, delta);
	const float len = VectorLength(delta);
	if (len < le->radius)
	{
		CG_FreeLocalEntity(le);
		return;
	}

	trap->R_AddRefEntityToScene(re);
}

/*
=================
CG_AddFallScaleFade

This is just an optimized CG_AddMoveScaleFade
For blood mists that drift down, fade out, and are
removed if the view passes through them.
There are often 100+ of these, so it needs to be simple.
=================
*/
static void CG_AddFallScaleFade(localEntity_t* le)
{
	vec3_t delta = { 0 };

	refEntity_t* re = &le->refEntity;

	// fade time
	const float c = (le->endTime - cg.time) * le->lifeRate;

	re->shaderRGBA[3] = 0xff * c * le->color[3];

	re->origin[2] = le->pos.trBase[2] - (1.0 - c) * le->pos.trDelta[2];

	re->radius = le->radius * (1.0 - c) + 16;

	// if the view would be "inside" the sprite, kill the sprite
	// so it doesn't add too much overdraw
	VectorSubtract(re->origin, cg.refdef.vieworg, delta);
	const float len = VectorLength(delta);
	if (len < le->radius)
	{
		CG_FreeLocalEntity(le);
		return;
	}

	trap->R_AddRefEntityToScene(re);
}

/*
================
CG_AddExplosion
================
*/
static void CG_AddExplosion(const localEntity_t* ex)
{
	const refEntity_t* ent = &ex->refEntity;

	// add the entity
	trap->R_AddRefEntityToScene(ent);

	// add the dlight
	if (ex->light)
	{
		float light = (float)(cg.time - ex->startTime) / (ex->endTime - ex->startTime);
		if (light < 0.5)
		{
			light = 1.0;
		}
		else
		{
			light = 1.0 - (light - 0.5) * 2;
		}
		light = ex->light * light;
		trap->R_AddLightToScene(ent->origin, light, ex->lightColor[0], ex->lightColor[1], ex->lightColor[2]);
	}
}

/*
================
CG_AddSpriteExplosion
================
*/
static void CG_AddSpriteExplosion(localEntity_t* le)
{
	refEntity_t re = { 0 };
	float c = 0.0f;

	re = le->refEntity;

	c = (le->endTime - cg.time) / (float)(le->endTime - le->startTime);
	if (c > 1)
	{
		c = 1.0; // can happen during connection problems
	}

	re.shaderRGBA[0] = 0xff;
	re.shaderRGBA[1] = 0xff;
	re.shaderRGBA[2] = 0xff;
	re.shaderRGBA[3] = 0xff * c * 0.33;

	re.reType = RT_SPRITE;
	re.radius = 42 * (1.0 - c) + 30;

	trap->R_AddRefEntityToScene(&re);

	// add the dlight
	if (le->light)
	{
		float light = 0.0f;

		light = (float)(cg.time - le->startTime) / (le->endTime - le->startTime);
		if (light < 0.5)
		{
			light = 1.0;
		}
		else
		{
			light = 1.0 - (light - 0.5) * 2;
		}
		light = le->light * light;
		trap->R_AddLightToScene(re.origin, light, le->lightColor[0], le->lightColor[1], le->lightColor[2]);
	}
}

/*
===================
CG_AddRefEntity
===================
*/
static void CG_AddRefEntity(localEntity_t* le)
{
	if (le->endTime < cg.time)
	{
		CG_FreeLocalEntity(le);
		return;
	}
	trap->R_AddRefEntityToScene(&le->refEntity);
}

/*
===================
CG_AddScorePlum
===================
*/
#define NUMBER_SIZE		8

static void CG_AddScorePlum(localEntity_t* le)
{
	vec3_t origin = { 0 }, delta = { 0 }, dir = { 0 }, vec = { 0 };
	const vec3_t up = { 0, 0, 1 };
	int digits[10] = { 0 }, numdigits = 0;

	refEntity_t* re = &le->refEntity;

	const float c = (le->endTime - cg.time) * le->lifeRate;

	int score = le->radius;
	if (score < 0)
	{
		re->shaderRGBA[0] = 0xff;
		re->shaderRGBA[1] = 0x11;
		re->shaderRGBA[2] = 0x11;
	}
	else
	{
		re->shaderRGBA[0] = 0xff;
		re->shaderRGBA[1] = 0xff;
		re->shaderRGBA[2] = 0xff;
		if (score >= 50)
		{
			re->shaderRGBA[1] = 0;
		}
		else if (score >= 20)
		{
			re->shaderRGBA[0] = re->shaderRGBA[1] = 0;
		}
		else if (score >= 10)
		{
			re->shaderRGBA[2] = 0;
		}
		else if (score >= 2)
		{
			re->shaderRGBA[0] = re->shaderRGBA[2] = 0;
		}
	}
	if (c < 0.25)
		re->shaderRGBA[3] = 0xff * 4 * c;
	else
		re->shaderRGBA[3] = 0xff;

	re->radius = NUMBER_SIZE / 2.0f;

	VectorCopy(le->pos.trBase, origin);
	origin[2] += 110 - c * 100;

	VectorSubtract(cg.refdef.vieworg, origin, dir);
	CrossProduct(dir, up, vec);
	VectorNormalize(vec);

	VectorMA(origin, -10 + 20 * sin(c * 2 * M_PI), vec, origin);

	// if the view would be "inside" the sprite, kill the sprite
	// so it doesn't add too much overdraw
	VectorSubtract(origin, cg.refdef.vieworg, delta);
	const float len = VectorLength(delta);
	if (len < 20)
	{
		CG_FreeLocalEntity(le);
		return;
	}

	int negative = qfalse;
	if (score < 0)
	{
		negative = qtrue;
		score = -score;
	}

	for (numdigits = 0; !(numdigits && !score); numdigits++)
	{
		digits[numdigits] = score % 10;
		score = score / 10;
	}

	if (negative)
	{
		digits[numdigits] = 10;
		numdigits++;
	}

	for (int i = 0; i < numdigits; i++)
	{
		VectorMA(origin, ((float)numdigits / 2 - i) * NUMBER_SIZE, vec, re->origin);
		re->customShader = cgs.media.numberShaders[digits[numdigits - 1 - i]];
		trap->R_AddRefEntityToScene(re);
	}
}

/*
===================
CG_AddOLine

For forcefields/other rectangular things
===================
*/
static void CG_AddOLine(localEntity_t* le)
{
	refEntity_t* re = &le->refEntity;

	float frac = (cg.time - le->startTime) / (float)(le->endTime - le->startTime);
	if (frac > 1)
		frac = 1.0; // can happen during connection problems
	else if (frac < 0)
		frac = 0.0;

	// Use the liferate to set the scale over time.
	re->data.line.width = le->data.line.width + le->data.line.dwidth * frac;
	if (re->data.line.width <= 0)
	{
		CG_FreeLocalEntity(le);
		return;
	}

	// We will assume here that we want additive transparency effects.
	const float alpha = le->alpha + le->dalpha * frac;
	re->shaderRGBA[0] = 0xff * alpha;
	re->shaderRGBA[1] = 0xff * alpha;
	re->shaderRGBA[2] = 0xff * alpha;
	re->shaderRGBA[3] = 0xff * alpha; // Yes, we could apply c to this too, but fading the color is better for lines.

	re->shaderTexCoord[0] = 1;
	re->shaderTexCoord[1] = 1;

	re->rotation = 90;

	re->reType = RT_ORIENTEDLINE;

	trap->R_AddRefEntityToScene(re);
#endif
}

/*
===================
CG_AddLine

for beams and the like.
===================
*/
static void CG_AddLine(localEntity_t* le)
{
	refEntity_t* re = &le->refEntity;

	re->reType = RT_LINE;

	cgi_R_AddRefEntityToScene(re);
}

//==============================================================================

/*
===================
CG_AddLocalEntities

===================
*/
#ifdef SP_GAME
void CG_AddLocalEntities()
{
	localEntity_t* next = nullptr;

	// walk the list backwards, so any new local entities generated
	// (trails, marks, etc) will be present this frame
	localEntity_t* le = cg_activeLocalEntities.prev;
	for (; le != &cg_activeLocalEntities; le = next)
	{
#else
void CG_AddLocalEntities(void)
{
	localEntity_t* next = NULL;

	// walk the list backwards, so any new local entities generated
	// (trails, marks, etc) will be present this frame
	for (localEntity_t* le = cg_activeLocalEntities.prev; le != &cg_activeLocalEntities; le = next)
	{
#endif
		// grab next now, so if the local entity is freed we
		// still have it
		next = le->prev;

		if (cg.time >= le->endTime)
		{
			CG_FreeLocalEntity(le);
			continue;
		}
		switch (le->leType)
		{
		default:
#ifdef SP_GAME
			CG_Error("Bad leType: %i", le->leType);
			break;

		case LE_MARK:
			break;

		case LE_FADE_MODEL:
			CG_AddFadeModel(le);
#else
			trap->Error(ERR_DROP, "Bad leType: %i", le->leType);
			break;

		case LE_MARK:
			break;

		case LE_SPRITE_EXPLOSION:
			CG_AddSpriteExplosion(le);
			break;

		case LE_EXPLOSION:
			CG_AddExplosion(le);
#endif
			break;

		case LE_FADE_SCALE_MODEL:
			CG_AddFadeScaleModel(le);
			break;

		case LE_FRAGMENT: // gibs and brass
			CG_AddFragment(le);
			break;

		case LE_PUFF:
			CG_AddPuff(le);
			break;

#ifndef SP_GAME
		case LE_MOVE_SCALE_FADE: // water bubbles
			CG_AddMoveScaleFade(le);
			break;
#endif

		case LE_FADE_RGB: // teleporters, railtrails
			CG_AddFadeRGB(le);
			break;

#ifdef SP_GAME
		case LE_LIGHT:
			CG_AddLocalLight(le);
#else
		case LE_FALL_SCALE_FADE: // gib blood trails
			CG_AddFallScaleFade(le);
			break;

		case LE_SCALE_FADE: // rocket trails
			CG_AddScaleFade(le);
			break;

		case LE_SCOREPLUM:
			CG_AddScorePlum(le);
			break;

		case LE_OLINE:
			CG_AddOLine(le);
			break;

		case LE_SHOWREFENTITY:
			CG_AddRefEntity(le);
#endif
			break;

		case LE_LINE: // oriented lines for FX
			CG_AddLine(le);
			break;

#ifdef SP_GAME
			// Use for debug only
		case LE_QUAD:
			CG_AddQuad(le);
			break;

		case LE_SPRITE:
			CG_AddSprite(le);
		}
	}
}
#else
		}
	}
}
#endif
