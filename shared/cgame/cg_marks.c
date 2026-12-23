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
// cg_marks.c -- wall marks

#include "cgame/cg_media.h"
#include <string.h>
#include <qcommon\q_shared.h>
#include <qcommon\q_math.h>
#include <qcommon\q_platform.h>
#include <rd-common\tr_types.h>
#endif
// cg_marks.c -- wall marks

#include "cgame/cg_local.h"

/*
===================================================================

MARK POLYS

===================================================================
*/

markPoly_t cg_activeMarkPolys; // double linked list
markPoly_t* cg_freeMarkPolys; // single linked list
markPoly_t cg_markPolys[MAX_MARK_POLYS];

#ifdef SP_GAME
/*
===================
CG_InitMarkPolys

This is called at startup and for tournement restarts
===================
*/
void CG_InitMarkPolys()
{
#else
static int markTotal;

/*
===================
CG_InitMarkPolys

This is called at startup and for tournament restarts
===================
*/
void CG_InitMarkPolys(void)
{
#endif
	memset(cg_markPolys, 0, sizeof cg_markPolys);

	cg_activeMarkPolys.nextMark = &cg_activeMarkPolys;
	cg_activeMarkPolys.prevMark = &cg_activeMarkPolys;
	cg_freeMarkPolys = cg_markPolys;
	for (int i = 0; i < MAX_MARK_POLYS - 1; i++)
	{
		cg_markPolys[i].nextMark = &cg_markPolys[i + 1];
	}
}

/*
==================
CG_FreeMarkPoly
==================
*/

static void CG_FreeMarkPoly(markPoly_t* le)
{
#ifdef SP_GAME
	// ------------------------------------------------------------------
	// SAFETY: prevMark must exist. If not, this mark is not in the
	// active list and freeing it is invalid.
	// CG_Error does not return, but we add an explicit return to satisfy
	// static analysis and avoid NULL dereference warnings.
	// ------------------------------------------------------------------
	if (le->prevMark == NULL)
	{
		CG_Error("CG_FreeMarkPoly: not active");
#else
	// Safety: prevMark must exist for a valid active markPoly
	if (!le || !le->prevMark)
	{
		Com_Printf("CG_FreeMarkPoly WARNING: attempt to free invalid or inactive markPoly\n");
#endif
		return; // unreachable, but required for static analysis
	}

	// ------------------------------------------------------------------
	// Unlink from active list
	// ------------------------------------------------------------------
	le->prevMark->nextMark = le->nextMark;

#ifdef SP_GAME
	if (le->nextMark != NULL)
	{
		le->nextMark->prevMark = le->prevMark;
	}
#else
	le->nextMark->prevMark = le->prevMark;
#endif

	// ------------------------------------------------------------------
	// Push onto free list
	// ------------------------------------------------------------------
	le->nextMark = cg_freeMarkPolys;
	cg_freeMarkPolys = le;
}

/*
===================
CG_AllocMark

Will allways succeed, even if it requires freeing an old active mark
===================
*/
#ifdef SP_GAME
markPoly_t* CG_AllocMark()
{
	if (!cg_freeMarkPolys)
	{
#else
markPoly_t* CG_AllocMark(void)
{
	// If no free marks, free the oldest active ones (same timestamp).
	if (!cg_freeMarkPolys)
	{
		if (!cg_activeMarkPolys.prevMark)
		{
			Com_Printf("CG_AllocMark WARNING: cg_activeMarkPolys.prevMark is NULL\n");
			return NULL;
		}
#endif
		// no free entities, so free the one at the end of the chain
		const int time = cg_activeMarkPolys.prevMark->time;

		while (cg_activeMarkPolys.prevMark && time == cg_activeMarkPolys.prevMark->time)
		{
			CG_FreeMarkPoly(cg_activeMarkPolys.prevMark);
		}
	}

	// SAFETY FIX: still no free marks?
	if (!cg_freeMarkPolys)
	{
#ifndef SP_GAME
		Com_Printf("CG_AllocMark WARNING: cg_freeMarkPolys is NULL\n");
#endif
		// nothing to allocate, avoid null dereference
		return NULL;
	}

	markPoly_t* le = cg_freeMarkPolys;
	cg_freeMarkPolys = cg_freeMarkPolys->nextMark;

	// Safe: le is guaranteed non-NULL here.
	memset(le, 0, sizeof(*le));

	// link into the active list
	le->nextMark = cg_activeMarkPolys.nextMark;
	le->prevMark = &cg_activeMarkPolys;
	cg_activeMarkPolys.nextMark->prevMark = le;
	cg_activeMarkPolys.nextMark = le;

	return le;
}

/*
=================
CG_ImpactMark

origin should be a point within a unit of the plane
dir should be the plane normal

temporary marks will not be stored or randomly oriented, but immediately
passed to the renderer.
=================
*/
#ifdef SP_GAME
constexpr auto MAX_MARK_FRAGMENTS = 128;
constexpr auto MAX_MARK_POINTS = 384;
#else
#define	MAX_MARK_FRAGMENTS	128
#define	MAX_MARK_POINTS		384
#endif

void CG_ImpactMark(const qhandle_t mark_shader, const vec3_t origin, const vec3_t dir, const float orientation,
	const float red,
	const float green, const float blue, const float alpha, const qboolean alphaFade, const float radius,
	const qboolean temporary)
{
#ifdef SP_GAME
	vec3_t axis[3]{};
	vec3_t original_points[4]{};
	byte colors[4]{};
#else
	matrix3_t axis = { 0 };
	vec3_t original_points[4] = { { 0,0,0 },{ 0,0,0 },{ 0,0,0 },{ 0,0,0 } };
	byte colors[4] = { 0 };
#endif
	int i = 0, j = 0;
	markFragment_t markFragments[MAX_MARK_FRAGMENTS] = SHR_ZERO, * mf = NULL;
#ifdef SP_GAME
	vec3_t markPoints[MAX_MARK_POINTS]{};
	vec3_t projection = {};

	if (!cg_addMarks.integer)
	{
		return;
	}

	if (radius <= 0)
	{
		CG_Error("CG_ImpactMark called with <= 0 radius");
#else
	vec3_t markPoints[MAX_MARK_POINTS] = { { 0,0,0 } };
	vec3_t projection = { 0 };

	if (!cg_marks.integer)
	{
		return;
	}
	if (cg_marks.integer == 2)
	{
		trap->R_AddDecalToScene(mark_shader, origin, dir, orientation, red, green, blue, alpha,
			alphaFade, radius, temporary);
		return;
	}

	if (radius <= 0)
	{
		trap->Error(ERR_DROP, "CG_ImpactMark called with <= 0 radius");
#endif
	}

	// create the texture axis
	VectorNormalize2(dir, axis[0]);
	PerpendicularVector(axis[1], axis[0]);
	RotatePointAroundVector(axis[2], axis[0], axis[1], orientation);
	CrossProduct(axis[0], axis[2], axis[1]);

	const float texCoordScale = 0.5 * 1.0 / radius;

	// create the full polygon
	for (i = 0; i < 3; i++)
	{
		original_points[0][i] = origin[i] - radius * axis[1][i] - radius * axis[2][i];
		original_points[1][i] = origin[i] + radius * axis[1][i] - radius * axis[2][i];
		original_points[2][i] = origin[i] + radius * axis[1][i] + radius * axis[2][i];
		original_points[3][i] = origin[i] - radius * axis[1][i] + radius * axis[2][i];
	}

	// get the fragments
	VectorScale(dir, -20, projection);
#ifdef SP_GAME
	const int numFragments = cgi_CM_MarkFragments(4, original_points,
		projection, MAX_MARK_POINTS, markPoints[0],
		MAX_MARK_FRAGMENTS, markFragments);
#else
	const int numFragments = trap->R_MarkFragments(4, (const vec3_t*)original_points, projection, MAX_MARK_POINTS, markPoints[0], MAX_MARK_FRAGMENTS, markFragments);
#endif

	colors[0] = red * 255;
	colors[1] = green * 255;
	colors[2] = blue * 255;
	colors[3] = alpha * 255;

	for (i = 0, mf = markFragments; i < numFragments; i++, mf++)
	{
		polyVert_t* v = NULL;
#ifdef SP_GAME
		polyVert_t verts[MAX_VERTS_ON_POLY]{};
#else
		polyVert_t verts[MAX_VERTS_ON_POLY] = { { 0,0,0,0,0,0,0,0 } };
#endif

		// we have an upper limit on the complexity of polygons
		// that we store persistantly
		if (mf->numPoints > MAX_VERTS_ON_POLY)
		{
			mf->numPoints = MAX_VERTS_ON_POLY;
		}
		for (j = 0, v = verts; j < mf->numPoints; j++, v++)
		{
			vec3_t delta = { 0 };

			VectorCopy(markPoints[mf->firstPoint + j], v->xyz);

			// Nudge the decal slightly off the surface along the surface normal
			// to reduce z-fighting/flicker when the view changes.
			VectorMA(v->xyz, 0.125f, dir, v->xyz);

			VectorSubtract(v->xyz, origin, delta);
#ifdef SP_GAME
			v->st[0] = 0.5f + DotProduct(delta, axis[1]) * texCoordScale;
			v->st[1] = 0.5f + DotProduct(delta, axis[2]) * texCoordScale;
			for (int k = 0; k < 4; k++)
			{
				v->modulate[k] = colors[k];
			}
		}

		// if it is a temporary (shadow) mark, add it immediately and forget about it
		if (temporary)
		{
			cgi_R_AddPolyToScene(mark_shader, mf->numPoints, verts);
#else
			v->st[0] = 0.5 + DotProduct(delta, axis[1]) * texCoordScale;
			v->st[1] = 0.5 + DotProduct(delta, axis[2]) * texCoordScale;
			for (int k = 0; k < 4; k++)
				v->modulate[k] = colors[k];
		}

		// if it is a temporary (shadow) mark, add it immediately and forget about it
		if (temporary)
		{
			trap->R_AddPolysToScene(mark_shader, mf->numPoints, verts, 1);
#endif
			continue;
		}

		// otherwise save it persistently
		markPoly_t* mark = CG_AllocMark();
		mark->time = cg.time;
		mark->alphaFade = alphaFade;
		mark->markShader = mark_shader;
		mark->poly.numVerts = mf->numPoints;
#ifdef SP_GAME
		mark->color[0] = colors[0]; //red;
		mark->color[1] = colors[1]; //green;
		mark->color[2] = colors[2]; //blue;
		mark->color[3] = colors[3]; //alpha;
#else
		mark->color[0] = red;
		mark->color[1] = green;
		mark->color[2] = blue;
		mark->color[3] = alpha;
#endif
		memcpy(mark->verts, verts, mf->numPoints * sizeof verts[0]);
#ifdef SP_GAME
	}
}

/*
===============
CG_AddMarks
===============
*/
constexpr auto MARK_TOTAL_TIME = 10000;
constexpr auto MARK_FADE_TIME = 1000;

void CG_AddMarks()
{
	int j = 0;
	markPoly_t* next = nullptr;

	if (!cg_addMarks.integer)
	{
#else
		markTotal++;
	}
}

/*
===============
CG_AddMarks
===============
*/
#define	MARK_TOTAL_TIME		10000
#define	MARK_FADE_TIME		1000

void CG_AddMarks(void)
{
	int j = 0;
	markPoly_t* next = NULL;

	if (!cg_marks.integer)
	{
#endif
		return;
	}

	for (markPoly_t* mp = cg_activeMarkPolys.nextMark; mp != &cg_activeMarkPolys; mp = next)
	{
		// grab next now, so if the local entity is freed we
		// still have it
		next = mp->nextMark;

		// see if it is time to completely remove it
		if (cg.time > mp->time + MARK_TOTAL_TIME)
		{
			CG_FreeMarkPoly(mp);
			continue;
		}

		// fade all marks out with time
		const int t = mp->time + MARK_TOTAL_TIME - cg.time;
		if (t < MARK_FADE_TIME)
		{
			const int fade = 255 * t / MARK_FADE_TIME;
			if (mp->alphaFade)
			{
				for (j = 0; j < mp->poly.numVerts; j++)
				{
					mp->verts[j].modulate[3] = fade;
				}
			}
			else
			{
				const float f = (float)(t) / MARK_FADE_TIME;
				for (j = 0; j < mp->poly.numVerts; j++)
				{
					mp->verts[j].modulate[0] = mp->color[0] * f;
					mp->verts[j].modulate[1] = mp->color[1] * f;
					mp->verts[j].modulate[2] = mp->color[2] * f;
				}
			}
		}
		else
		{
			for (j = 0; j < mp->poly.numVerts; j++)
			{
				mp->verts[j].modulate[0] = mp->color[0];
				mp->verts[j].modulate[1] = mp->color[1];
				mp->verts[j].modulate[2] = mp->color[2];
			}
		}

#ifdef SP_GAME
		cgi_R_AddPolyToScene(mp->markShader, mp->poly.numVerts, mp->verts);
	}
}
#else
		trap->R_AddPolysToScene(mp->markShader, mp->poly.numVerts, mp->verts, 1);
	}
}
#endif
