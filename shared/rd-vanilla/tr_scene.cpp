/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2005 - 2015, ioquake3 contributors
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

#ifdef SP_GAME
#include "server/exe_headers.h"
#include "q_profile.h"
#endif

#include "rd-vanilla/tr_local.h"

#ifdef SP_GAME
int			r_firstSceneDrawSurf;

int			r_numdlights;
int			r_firstSceneDlight;

int			r_numentities;
int			r_firstSceneEntity;

int			r_numpolys;
int			r_firstScenePoly;

int			r_numpolyverts;
#else
#include "q_profile.h"

#include "ghoul2/G2.h"
#include "ghoul2/g2_local.h"
#include "qcommon/matcomp.h"
#include "qcommon/disablewarnings.h"

static	int			r_firstSceneDrawSurf;

static	int			r_numdlights;
static	int			r_firstSceneDlight;

static	int			r_numentities;
static	int			r_firstSceneEntity;
static	int			r_numminientities;
static	int			r_firstSceneMiniEntity;
static	int			refEntParent = -1;

static	int			r_numpolys;
static	int			r_firstScenePoly;

static	int			r_numpolyverts;
#endif

int			skyboxportal;
int			drawskyboxportal;

/*
====================
R_InitNextFrame

====================
*/
void R_InitNextFrame(void) {
	backEndData->commands.used = 0;

	r_firstSceneDrawSurf = 0;

	r_numdlights = 0;
	r_firstSceneDlight = 0;

	r_numentities = 0;
	r_firstSceneEntity = 0;
#ifndef SP_GAME
	refEntParent = -1;
	r_numminientities = 0;
	r_firstSceneMiniEntity = 0;
#endif

	r_numpolys = 0;
	r_firstScenePoly = 0;

	r_numpolyverts = 0;
}

/*
====================
RE_ClearScene

====================
*/
void RE_ClearScene(void) {
	r_firstSceneDlight = r_numdlights;
	r_firstSceneEntity = r_numentities;
	r_firstScenePoly = r_numpolys;
#ifdef SP_GAME
	tr.refdef.rdflags &= ~(RDF_doLAGoggles | RDF_doFullbright);	//probably not needed since it gets copied over in RE_RenderScene
	tr.refdef.doLAGoggles = qfalse;
#else
	refEntParent = -1;
	r_firstSceneMiniEntity = r_numminientities;
#endif
}

/*
===========================================================================

DISCRETE POLYS

===========================================================================
*/

/*
=====================
R_AddPolygonSurfaces

Adds all the scene's polys into this view's drawsurf list
=====================
*/
void R_AddPolygonSurfaces(void) {
	int			i = 0;
	srfPoly_t* poly = nullptr;

#ifdef SP_GAME
	tr.currententity_num = REFENTITYNUM_WORLD;
	tr.shiftedEntityNum = tr.currententity_num << QSORT_REFENTITYNUM_SHIFT;
#else
	tr.currentEntityNum = REFENTITYNUM_WORLD;
	tr.shiftedEntityNum = tr.currentEntityNum << QSORT_REFENTITYNUM_SHIFT;
#endif

	for (i = 0, poly = tr.refdef.polys; i < tr.refdef.numPolys; i++, poly++) {
		const shader_t* sh = R_GetShaderByHandle(poly->hShader);
#ifdef SP_GAME
		R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(poly), sh, poly->fogIndex, qfalse);
#else
		R_AddDrawSurf((surfaceType_t*)poly, sh, poly->fogIndex, qfalse);
#endif
	}
}

/*
=====================
RE_AddPolyToScene

=====================
*/
void RE_AddPolyToScene(const qhandle_t hShader, const int numVerts, const polyVert_t* verts, const int numPolys)
{
#ifdef SP_GAME
	srfPoly_t* poly = nullptr;
	int			i = 0, j = 0;
	int			fogIndex = 0;
	fog_t* fog = nullptr;
	vec3_t		bounds[2]{};
#else
	int			fogIndex = 0;
#endif

	if (!tr.registered) {
		return;
	}

	if (!hShader) {
#ifdef SP_GAME
#ifndef FINAL_BUILD
		Com_DPrintf(S_COLOR_YELLOW"WARNING: RE_AddPolyToScene: NULL poly shader\n");
#endif
		return;
	}

	for (j = 0; j < numPolys; j++) {
		if (r_numpolyverts + numVerts >= MAX_POLYVERTS || r_numpolys >= MAX_POLYS) {
#else
		ri.Printf(PRINT_ALL, S_COLOR_YELLOW  "WARNING: RE_AddPolyToScene: NULL poly shader\n");
		return;
	}

	for (int j = 0; j < numPolys; j++) {
		if (r_numpolyverts + numVerts >= max_polyverts || r_numpolys >= max_polys) {
#endif
			/*
			NOTE TTimo this was initially a PRINT_WARNING
			but it happens a lot with high fighting scenes and particles
			since we don't plan on changing the const and making for room for those effects
			simply cut this message to developer only
			*/
			ri.Printf(PRINT_DEVELOPER, S_COLOR_YELLOW  "WARNING: RE_AddPolyToScene: r_max_polys or r_max_polyverts reached\n");
			return;
		}

#ifdef SP_GAME
		poly = &backEndData->polys[r_numpolys];
#else
		srfPoly_t* poly = &backEndData->polys[r_numpolys];
#endif
		poly->surfaceType = SF_POLY;
		poly->hShader = hShader;
		poly->numVerts = numVerts;
		poly->verts = &backEndData->polyVerts[r_numpolyverts];

#ifdef SP_GAME
		memcpy(poly->verts, &verts[numVerts * j], numVerts * sizeof(*verts));
		r_numpolys++;
		r_numpolyverts += numVerts;

		// see if it is in a fog volume
		if (!tr.world || tr.world->numfogs == 1) {
			fogIndex = 0;
		}
		else {
#else
		memcpy(poly->verts, &verts[numVerts * j], numVerts * sizeof * verts);

		// done.
		r_numpolys++;
		r_numpolyverts += numVerts;

		// if no world is loaded
		if (tr.world == nullptr) {
			fogIndex = 0;
		}
		// see if it is in a fog volume
		else if (tr.world->numfogs == 1) {
			fogIndex = 0;
		}
		else {
			vec3_t bounds[2]{};
#endif
			// find which fog volume the poly is in
			VectorCopy(poly->verts[0].xyz, bounds[0]);
			VectorCopy(poly->verts[0].xyz, bounds[1]);
#ifdef SP_GAME
			for (i = 1; i < poly->numVerts; i++) {
#else
			for (int i = 1; i < poly->numVerts; i++) {
#endif
				AddPointToBounds(poly->verts[i].xyz, bounds[0], bounds[1]);
			}
#ifdef SP_GAME
			for (int fI = 1; fI < tr.world->numfogs; fI++) {
				fog = &tr.world->fogs[fI];
				if (bounds[0][0] >= fog->bounds[0][0]
					&& bounds[0][1] >= fog->bounds[0][1]
					&& bounds[0][2] >= fog->bounds[0][2]
					&& bounds[1][0] <= fog->bounds[1][0]
					&& bounds[1][1] <= fog->bounds[1][1]
					&& bounds[1][2] <= fog->bounds[1][2])
				{//completely in this one
					fogIndex = fI;
					break;
				}
				else if ((bounds[0][0] >= fog->bounds[0][0] && bounds[0][1] >= fog->bounds[0][1] && bounds[0][2] >= fog->bounds[0][2] &&
					bounds[0][0] <= fog->bounds[1][0] && bounds[0][1] <= fog->bounds[1][1] && bounds[0][2] <= fog->bounds[1][2]) ||
					(bounds[1][0] >= fog->bounds[0][0] && bounds[1][1] >= fog->bounds[0][1] && bounds[1][2] >= fog->bounds[0][2] &&
						bounds[1][0] <= fog->bounds[1][0] && bounds[1][1] <= fog->bounds[1][1] && bounds[1][2] <= fog->bounds[1][2]))
				{//partially in this one
					if (tr.refdef.fogIndex == fI || R_FogParmsMatch(tr.refdef.fogIndex, fI))
					{//take new one only if it's the same one that the viewpoint is in
						fogIndex = fI;
						break;
					}
					else if (!fogIndex)
					{//didn't find one yet, so use this one
						fogIndex = fI;
					}
				}
#else
			for (fogIndex = 1; fogIndex < tr.world->numfogs; fogIndex++) {
				const fog_t* fog = &tr.world->fogs[fogIndex];
				if (bounds[1][0] >= fog->bounds[0][0]
					&& bounds[1][1] >= fog->bounds[0][1]
					&& bounds[1][2] >= fog->bounds[0][2]
					&& bounds[0][0] <= fog->bounds[1][0]
					&& bounds[0][1] <= fog->bounds[1][1]
					&& bounds[0][2] <= fog->bounds[1][2]) {
					break;
				}
			}
			if (fogIndex == tr.world->numfogs) {
				fogIndex = 0;
#endif
			}
		}
		poly->fogIndex = fogIndex;
	}
}

//=================================================================================

/*
=====================
RE_AddRefEntityToScene

=====================
*/
void RE_AddRefEntityToScene(const refEntity_t* ent)
{
	if (!tr.registered)
	{
		return;
	}
	if (r_numentities >= MAX_REFENTITIES)
	{
#ifdef SP_GAME
#ifndef FINAL_BUILD
		ri.Printf(PRINT_WARNING, "WARNING: RE_AddRefEntityToScene: too many entities\n");
#endif
#else
		ri.Printf(PRINT_DEVELOPER, "RE_AddRefEntityToScene: Dropping refEntity, reached MAX_REFENTITIES\n");
		return;
	}

	assert(!ent || ent->renderfx >= 0);
	if (!ent)
	{
#endif
		return; // the assert allows NULL, but everything below dereferences it
	}

	if (ent->reType == RT_ENT_CHAIN)
	{ //minirefents must die.
		return;
	}

#ifndef SP_GAME
#ifdef _DEBUG
	if (ent->reType == RT_MODEL)
	{
		//assert(ent->hModel || ent->ghoul2 || ent->customShader);
	}
#endif
#endif

	if (static_cast<int>(ent->reType) < 0 || ent->reType >= RT_MAX_SP_REF_ENTITY_TYPE || ent->reType == RT_MAX_MP_REF_ENTITY_TYPE || ent->reType >= RT_MAX_REF_ENTITY_TYPE)
	{
		Com_Error(ERR_DROP, "RE_AddRefEntityToScene: bad reType %i", ent->reType);
	}

	backEndData->entities[r_numentities].e = *ent;
	backEndData->entities[r_numentities].lightingCalculated = qfalse;

#ifndef SP_GAME
	if (ent->ghoul2)
	{
		CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->ghoul2);

		if (!ghoul2.size() || !ghoul2[0].mModel)	// an empty instance (no models) must not be indexed
		{
			ri.Printf(PRINT_ALL, "Your ghoul2 instance has no model!\n");
		}
	}
	refEntParent = -1;
#endif

	r_numentities++;
}

/************************************************************************************************
 * RE_AddMiniRefEntityToScene                                                                   *
 *    Adds a mini ref ent to the scene.  If the input parameter is null, it signifies the end   *
 *    of the chain.  Otherwise, if there is a valid chain parent, it will be added to that.     *
 *    If there is no parent, it will be added as a regular ref ent.                             *
 *                                                                                              *
 * Input                                                                                        *
 *    ent: the mini ref ent to be added                                                         *
 *                                                                                              *
 * Output / Return                                                                              *
 *    none                                                                                      *
 *                                                                                              *
 ************************************************************************************************/
void RE_AddMiniRefEntityToScene(const miniRefEntity_t* ent)
{
	if (!tr.registered)
	{
		return;
	}
	if (!ent)
	{
		return;
	}

	refEntity_t		tempEnt;

	memcpy(&tempEnt, ent, sizeof(*ent));
	memset(((char*)&tempEnt) + sizeof(*ent), 0, sizeof(tempEnt) - sizeof(*ent));
	RE_AddRefEntityToScene(&tempEnt);
}

#ifndef SP_GAME
/*
=====================
RE_AddDynamicLightToScene

=====================
*/
static void RE_AddDynamicLightToScene(const vec3_t org, const float intensity, const float r, const float g, const float b, const int additive)
{
	if (!tr.registered)
	{
		return;
	}
	if (r_numdlights >= MAX_DLIGHTS)
	{
		return;
	}
	if (intensity <= 0)
	{
		return;
	}

	dlight_t* dl = &backEndData->dlights[r_numdlights++];

	VectorCopy(org, dl->origin);
	dl->radius = intensity;
	dl->color[0] = r;
	dl->color[1] = g;
	dl->color[2] = b;
	dl->additive = additive;
}
#endif
/*
=====================
RE_AddLightToScene

=====================
*/
void RE_AddLightToScene(const vec3_t org, const float intensity, const float r, const float g, const float b) {
#ifdef SP_GAME
	if (!tr.registered) {
		return;
	}
	if (r_numdlights >= MAX_DLIGHTS) {
		return;
	}
	if (intensity <= 0) {
		return;
	}
	dlight_t* dl = &backEndData->dlights[r_numdlights++];
	VectorCopy(org, dl->origin);
	dl->radius = intensity;
	dl->color[0] = r;
	dl->color[1] = g;
	dl->color[2] = b;
}

/*
@@@@@@@@@@@@@@@@@@@@@
RE_RenderScene

Draw a 3D view into a part of the window, then return
to 2D drawing.

Rendering a scene may require multiple views to be rendered
to handle mirrors,
@@@@@@@@@@@@@@@@@@@@@
*/
extern int	recursivePortalCount;
#else
	RE_AddDynamicLightToScene(org, intensity, r, g, b, qfalse);
}

/*
=====================
RE_AddAdditiveLightToScene

=====================
*/
void RE_AddAdditiveLightToScene(const vec3_t org, const float intensity, const float r, const float g, const float b)
{
	RE_AddDynamicLightToScene(org, intensity, r, g, b, qtrue);
}

/*
@@@@@@@@@@@@@@@@@@@@@
RE_RenderScene

Draw a 3D view into a part of the window, then return
to 2D drawing.

Rendering a scene may require multiple views to be rendered
to handle mirrors,
@@@@@@@@@@@@@@@@@@@@@
*/
void RE_RenderWorldEffects();
void RE_RenderAutoMap(void);
#endif
void RE_RenderScene(const refdef_t* fd) {
	PROFILE_ZONE("R front end: RenderScene");
	viewParms_t		parms;
	static int		lastTime = 0;

	if (!tr.registered) {
		return;
	}
	GLimp_LogComment("====== RE_RenderScene =====\n");

	if (r_norefresh->integer) {
		return;
	}

#ifdef SP_GAME
	const int startTime = ri.Milliseconds();
#else
	const int startTime = ri.Milliseconds() * ri.Cvar_VariableValue("timescale");
#endif

	if (!tr.world && !(fd->rdflags & RDF_NOWORLDMODEL)) {
		Com_Error(ERR_DROP, "R_RenderScene: NULL worldmodel");
	}

#ifndef SP_GAME
	memcpy(tr.refdef.text, fd->text, sizeof tr.refdef.text);
#endif

	//	memcpy( tr.refdef.text, fd->text, sizeof( tr.refdef.text ) );

	tr.refdef.x = fd->x;
	tr.refdef.y = fd->y;
	tr.refdef.width = fd->width;
	tr.refdef.height = fd->height;
	tr.refdef.fov_x = fd->fov_x;
	tr.refdef.fov_y = fd->fov_y;

	VectorCopy(fd->vieworg, tr.refdef.vieworg);
	VectorCopy(fd->viewaxis[0], tr.refdef.viewaxis[0]);
	VectorCopy(fd->viewaxis[1], tr.refdef.viewaxis[1]);
	VectorCopy(fd->viewaxis[2], tr.refdef.viewaxis[2]);

	tr.refdef.time = fd->time;
	tr.refdef.frametime = fd->time - lastTime;
#ifdef SP_GAME
	tr.refdef.rdflags = fd->rdflags;
#else
	if (!(fd->rdflags & RDF_NOWORLDMODEL))
	{
		R_WorldEffectsSceneTime(fd->time);	// the changing winds follow the server time (not a menu model's)
	}
#endif
	// Ignore my last there. This actually breaks the rest of the game as well, causing massive issues.
	// We need to figure out what's going on in fd->rdflags first :S .. I'm half-tempted to just revert
	// back to JK2 and use a qbool for it

	if (fd->rdflags & RDF_SKYBOXPORTAL)
	{
		skyboxportal = 1;
	}
	else
	{
		// cdr - only change last time for the real render, not the portal
		lastTime = fd->time;
	}

	if (fd->rdflags & RDF_DRAWSKYBOX)
	{
		drawskyboxportal = 1;
	}
	else
	{
		drawskyboxportal = 0;
	}

#ifndef SP_GAME
	if (tr.refdef.frametime > 500)
	{
		tr.refdef.frametime = 500;
	}
	else if (tr.refdef.frametime < 0)
	{
		tr.refdef.frametime = 0;
	}
	tr.refdef.rdflags = fd->rdflags;
#endif

	// copy the areamask data over and note if it has changed, which
	// will force a reset of the visible leafs even if the view hasn't moved
	tr.refdef.areamaskModified = qfalse;
	if (!(tr.refdef.rdflags & RDF_NOWORLDMODEL)) {
		// compare the area bits
		int areaDiff = 0;
		for (int i = 0; i < MAX_MAP_AREA_BYTES / 4; i++) {
#ifdef SP_GAME
			areaDiff |= reinterpret_cast<int*>(tr.refdef.areamask)[i] ^ ((int*)fd->areamask)[i];
			reinterpret_cast<int*>(tr.refdef.areamask)[i] = ((int*)fd->areamask)[i];
#else
			areaDiff |= ((int*)tr.refdef.areamask)[i] ^ ((int*)fd->areamask)[i];
			((int*)tr.refdef.areamask)[i] = ((int*)fd->areamask)[i];
#endif
		}

		if (areaDiff) {
			// a door just opened or something
			tr.refdef.areamaskModified = qtrue;
		}
	}

	// derived info

#ifdef SP_GAME
	tr.refdef.floatTime = tr.refdef.time * 0.001;
#else
	tr.refdef.floatTime = tr.refdef.time * 0.001f;
#endif

	tr.refdef.numDrawSurfs = r_firstSceneDrawSurf;
	tr.refdef.drawSurfs = backEndData->drawSurfs;

	tr.refdef.num_entities = r_numentities - r_firstSceneEntity;
	tr.refdef.entities = &backEndData->entities[r_firstSceneEntity];
#ifndef SP_GAME
	tr.refdef.miniEntities = &backEndData->miniEntities[r_firstSceneMiniEntity];
#endif
	tr.refdef.num_dlights = r_numdlights - r_firstSceneDlight;
	tr.refdef.dlights = &backEndData->dlights[r_firstSceneDlight];

#ifndef SP_GAME
	// Add the decals here because decals add polys and we need to ensure
	// that the polys are added before the the renderer is prepared
	if (!(tr.refdef.rdflags & RDF_NOWORLDMODEL))
	{
		R_AddDecals();
	}
#endif

	tr.refdef.numPolys = r_numpolys - r_firstScenePoly;
	tr.refdef.polys = &backEndData->polys[r_firstScenePoly];

	// turn off dynamic lighting globally by clearing all the
	// dlights if it needs to be disabled or if vertex lighting is enabled
#ifdef SP_GAME
	if (r_dynamiclight->integer == 0 || r_vertexLight->integer == 1)
	{
#else
	if (r_dynamiclight->integer == 0 || r_Turn_Off_dynamiclight->integer == 1 || r_vertexLight->integer == 1)
	{
#endif
		tr.refdef.num_dlights = 0;
	}

	// a single frame may have multiple scenes draw inside it --
	// a 3D game view, 3D status bar renderings, 3D menus, etc.
	// They need to be distinguished by the light flare code, because
	// the visibility state for a given surface may be different in
	// each scene / view.
	tr.frameSceneNum++;
	tr.sceneCount++;

	// setup view parms for the initial view
	//
	// set up viewport
	// The refdef takes 0-at-the-top y coordinates, so
	// convert to GL's 0-at-the-bottom space
	//
	memset(&parms, 0, sizeof parms);
	parms.viewportX = tr.refdef.x;
	parms.viewportY = glConfig.vidHeight - (tr.refdef.y + tr.refdef.height);
	parms.viewportWidth = tr.refdef.width;
	parms.viewportHeight = tr.refdef.height;
	parms.isPortal = qfalse;

	parms.fovX = tr.refdef.fov_x;
	parms.fovY = tr.refdef.fov_y;

	VectorCopy(fd->vieworg, parms.ori.origin);
	VectorCopy(fd->viewaxis[0], parms.ori.axis[0]);
	VectorCopy(fd->viewaxis[1], parms.ori.axis[1]);
	VectorCopy(fd->viewaxis[2], parms.ori.axis[2]);

	VectorCopy(fd->vieworg, parms.pvsOrigin);

#ifdef SP_GAME
	recursivePortalCount = 0;
#endif
	R_RenderView(&parms);

	// the next scene rendered in this frame will tack on after this one
	r_firstSceneDrawSurf = tr.refdef.numDrawSurfs;
	r_firstSceneEntity = r_numentities;
#ifndef SP_GAME
	r_firstSceneMiniEntity = r_numminientities;
#endif
	r_firstSceneDlight = r_numdlights;
	r_firstScenePoly = r_numpolys;

#ifdef SP_GAME
	tr.frontEndMsec += ri.Milliseconds() - startTime;
	RE_RenderWorldEffects();
}
#else
	refEntParent = -1;

	tr.frontEndMsec += ri.Milliseconds() * ri.Cvar_VariableValue("timescale") - startTime;

	RE_RenderWorldEffects();

	if (tr.refdef.rdflags & RDF_AUTOMAP)
	{
		RE_RenderAutoMap();
	}
}

#if 0 //rwwFIXMEFIXME: Disable this before release!!!!!! I am just trying to find a crash bug.
int R_GetRNumEntities(void)
{
	return r_numentities;
}

void R_SetRNumEntities(int num)
{
	r_numentities = num;
}
#endif
#endif
