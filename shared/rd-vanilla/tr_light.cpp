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
// tr_light.c

#include "server/exe_headers.h"
#endif
// tr_light.c

#include "rd-vanilla/tr_local.h"

#ifdef SP_GAME
constexpr auto DLIGHT_AT_RADIUS = 16;
// at the edge of a dlight's influence, this amount of light will be added

constexpr auto DLIGHT_MINIMUM_RADIUS = 16;
#else
#define	DLIGHT_AT_RADIUS		16
// at the edge of a dlight's influence, this amount of light will be added

#define	DLIGHT_MINIMUM_RADIUS	16
#endif
// never calculate a range less than this to prevent huge light numbers

/*
===============
R_TransformDlights

Transforms the origins of an array of dlights.
Used by both the front end (for DlightBmodel) and
the back end (before doing the lighting calculation)
===============
*/
void R_TransformDlights(const int count, dlight_t* dl, const orientationr_t* ori)
{
	for (int i = 0; i < count; i++, dl++) {
		vec3_t temp;
		VectorSubtract(dl->origin, ori->origin, temp);
		dl->transformed[0] = DotProduct(temp, ori->axis[0]);
		dl->transformed[1] = DotProduct(temp, ori->axis[1]);
		dl->transformed[2] = DotProduct(temp, ori->axis[2]);
	}
}

/*
=============
R_DlightBmodel

Determine which dynamic lights may effect this bmodel
=============
*/
#ifdef SP_GAME
void R_DlightBmodel(const bmodel_t* bmodel, const qboolean NoLight)
{
#else
void R_DlightBmodel(const bmodel_t* bmodel, const bool NoLight)
{ //rwwRMG - modified args
#endif
	int			i = 0;

	// transform all the lights
	R_TransformDlights(tr.refdef.num_dlights, tr.refdef.dlights, &tr.ori);

	int mask = 0;
	if (!NoLight)
	{
		int j = 0;
		for (i = 0; i < tr.refdef.num_dlights; i++) {
			const dlight_t* dl = &tr.refdef.dlights[i];

			// see if the point is close enough to the bounds to matter
			for (j = 0; j < 3; j++) {
				if (dl->transformed[j] - bmodel->bounds[1][j] > dl->radius) {
					break;
				}
				if (bmodel->bounds[0][j] - dl->transformed[j] > dl->radius) {
					break;
				}
			}
			if (j < 3) {
				continue;
			}

			// we need to check this light
			mask |= 1 << i;
		}
	}

	tr.currentEntity->needDlights = static_cast<qboolean>(mask != 0);
	tr.currentEntity->dlightBits = mask;

	// set the dlight bits in all the surfaces
	for (i = 0; i < bmodel->numSurfaces; i++)
	{
		const msurface_t* surf = bmodel->firstSurface + i;

		if (*surf->data == SF_FACE) {
			reinterpret_cast<srfSurfaceFace_t*>(surf->data)->dlightBits = mask;
		}
		else if (*surf->data == SF_GRID) {
			reinterpret_cast<srfGridMesh_t*>(surf->data)->dlightBits = mask;
		}
		else if (*surf->data == SF_TRIANGLES) {
			reinterpret_cast<srfTriangles_t*>(surf->data)->dlightBits = mask;
		}
	}
}

/*
=============================================================================

LIGHT SAMPLING

=============================================================================
*/

extern	cvar_t* r_ambientScale;
extern	cvar_t* r_directedScale;
extern	cvar_t* r_debugLight;
/*

=================
R_CrateLightModel, R_GridPointBlack

(2026-12-20) One of the map's big crates the game draws as a model (models/md_crates/: md_brushcrates.cpp - a thing of
g_things, or drawn where it stands by the client game). It would be lit at its middle, and that lies where the map had
solid when it was compiled - its own brush, or the next crate's of a stack: the light grid's points in it have no light,
those on its sides hardly any (a mapper's crate lies on the grid). A map compiler that marks them (LS_NONE) has them
left out below; duel_hangar's did not, they are plain black. Its crates turned black as soon as they were pushed, and lit
up and went black again as they moved (DH). So for such a model a black point counts as one in a wall, and it is lit by
the light around it (R_SetupCrateLighting).
=================
*/
//rwwRMG - VectorScaleVector is now a #define

/*
=================
R_CrateLightModel, R_GridPointBlack

(2026-12-20) One of the map's big crates the game draws as a model (models/md_crates/: md_brushcrates.cpp - a thing of
g_things, or drawn where it stands by the client game). It would be lit at its middle, and that lies where the map had
solid when it was compiled - its own brush, or the next crate's of a stack: the light grid's points in it have no light,
those on its sides hardly any (a mapper's crate lies on the grid). A map compiler that marks them (LS_LSNONE) has them
left out below; duel_hangar's did not, they are plain black. Its crates turned black as soon as they were pushed, and lit
up and went black again as they moved (DH). So for such a model a black point counts as one in a wall, and it is lit by
the light around it (R_SetupCrateLighting). As SP.
=================
*/
static qboolean R_CrateLightModel(const trRefEntity_t* ent, vec3_t half)
{
	if (ent->e.reType != RT_MODEL || ent->e.hModel <= 0)
	{
		return qfalse;
	}
	const model_t* model = R_GetModelByHandle(ent->e.hModel);
	if (!model || model->type != MOD_MESH || !model->md3[0] || Q_stricmpn(model->name, "models/md_crates/", 17) != 0)
	{
		return qfalse;
	}
	if (half)
	{
		// (its half size along its axes: the model's bounds, its middle is the model's origin)
		const md3Header_t* header = model->md3[0];
		const md3Frame_t* frame = reinterpret_cast<const md3Frame_t*>(reinterpret_cast<const byte*>(header) + header->ofsFrames);
		const vec3_t* bounds = frame->bounds;
		for (int c = 0; c < 3; c++)
		{
			const float lo = fabsf(bounds[0][c]), hi = fabsf(bounds[1][c]);
			half[c] = lo > hi ? lo : hi;
		}
	}
	return qtrue;
}

static qboolean R_GridPointBlack(const mgrid_t* data)
{
#ifdef SP_GAME
	for (int j = 0; j < MAXLIGHTMAPS && data->styles[j] != LS_NONE; j++)
	{
#else
	for (int j = 0; j < MAXLIGHTMAPS && data->styles[j] != LS_LSNONE; j++)
	{
#endif
		if (data->ambientLight[j][0] | data->ambientLight[j][1] | data->ambientLight[j][2]
			| data->directLight[j][0] | data->directLight[j][1] | data->directLight[j][2])
		{
			return qfalse;
		}
	}
	return qtrue;
}

/*
=================
R_SetupEntityLightingGrid

=================
*/
static float R_SetupEntityLightingGrid(trRefEntity_t* ent)
{
	vec3_t			lightOrigin;
	int				pos[3]{};
	int				i = 0, j = 0;
	float			frac[3]{};
	int				grid_step[3]{};
	vec3_t			direction;
	float			total_factor = 0.0f;
	unsigned short* start_grid_pos = nullptr;

#ifdef SP_GAME
	if (r_fullbright->integer || (tr.refdef.rdflags & RDF_doLAGoggles))
	{
#else
	if (r_fullbright->integer || r_ambientScale->integer == -1)
	{
#endif
		ent->ambientLight[0] = ent->ambientLight[1] = ent->ambientLight[2] = 255.0;
		ent->directedLight[0] = ent->directedLight[1] = ent->directedLight[2] = 255.0;
		VectorCopy(tr.sunDirection, ent->lightDir);
		return 1.0f;
	}

	if (ent->e.renderfx & RF_LIGHTING_ORIGIN)
	{
		// seperate lightOrigins are needed so an object that is
		// sinking into the ground can still be lit, and so
		// multi-part models can be lit identically
		VectorCopy(ent->e.lightingOrigin, lightOrigin);
	}
	else
	{
		VectorCopy(ent->e.origin, lightOrigin);
	}
#ifdef SP_GAME
#define ACCURATE_LIGHTGRID_SAMPLING 1
#if ACCURATE_LIGHTGRID_SAMPLING
	vec3_t	start_lightOrigin;
	VectorCopy(lightOrigin, start_lightOrigin);
#endif
#endif

	VectorSubtract(lightOrigin, tr.world->lightGridOrigin, lightOrigin);
	for (i = 0; i < 3; i++) {
		float	v = 0.0f;

		v = lightOrigin[i] * tr.world->lightGridInverseSize[i];
		pos[i] = floor(v);
		frac[i] = v - pos[i];
		if (pos[i] < 0) {
			pos[i] = 0;
		}
		else if (pos[i] >= tr.world->lightGridBounds[i] - 1) {
			pos[i] = tr.world->lightGridBounds[i] - 1;
		}
	}

	VectorClear(ent->ambientLight);
	VectorClear(ent->directedLight);
	VectorClear(direction);

	// trilerp the light value
	grid_step[0] = 1;
	grid_step[1] = tr.world->lightGridBounds[0];
	grid_step[2] = tr.world->lightGridBounds[0] * tr.world->lightGridBounds[1];
#ifdef SP_GAME
	start_grid_pos = tr.world->lightGridArray + pos[0] * grid_step[0] + pos[1] * grid_step[1] + pos[2] * grid_step[2];
#if ACCURATE_LIGHTGRID_SAMPLING
	vec3_t	startGridOrg;
	VectorCopy(tr.world->lightGridOrigin, startGridOrg);
	startGridOrg[0] += pos[0] * tr.world->lightGridSize[0];
	startGridOrg[1] += pos[1] * tr.world->lightGridSize[1];
	startGridOrg[2] += pos[2] * tr.world->lightGridSize[2];
#endif
#else
	start_grid_pos = tr.world->lightGridArray + (pos[0] * grid_step[0] + pos[1] * grid_step[1] + pos[2] * grid_step[2]);
#endif

	total_factor = 0;
	const qboolean inSolid = R_CrateLightModel(ent, nullptr);
	for (i = 0; i < 8; i++) {
		float			factor = 0.0f;
		mgrid_t* data = nullptr;
		unsigned short* grid_pos = nullptr;
		int				lat = 0, lng = 0;
		vec3_t			normal{};
#ifdef SP_GAME
#if ACCURATE_LIGHTGRID_SAMPLING
		vec3_t			gridOrg;
		VectorCopy(startGridOrg, gridOrg);
#endif
#endif

		factor = 1.0;
		grid_pos = start_grid_pos;
		for (j = 0; j < 3; j++) {
#ifdef SP_GAME
			if (i & 1 << j) {
				factor *= frac[j];
				grid_pos += grid_step[j];
#if ACCURATE_LIGHTGRID_SAMPLING
				gridOrg[j] += tr.world->lightGridSize[j];
#endif
			}
			else {
				factor *= 1.0 - frac[j];
#else
			if (i & (1 << j)) {
				factor *= frac[j];
				grid_pos += grid_step[j];
			}
			else {
				factor *= (1.0 - frac[j]);
#endif
			}
		}

		if (grid_pos >= tr.world->lightGridArray + tr.world->numGridArrayElements)
		{//we've gone off the array somehow
			continue;
		}
		data = tr.world->lightGridData + *grid_pos;

#ifdef SP_GAME
		if (data->styles[0] == LS_NONE)
		{
#else
		if (data->styles[0] == LS_LSNONE)
		{
#endif
			continue;	// ignore samples in walls
		}
		if (inSolid && R_GridPointBlack(data))
		{
			continue;	// (not marked, but black: R_CrateLightModel)
		}

#ifdef SP_GAME
#if 0
		if (!SV_inPVS(startLightOrigin, gridOrg))
		{
			continue;
		}
#endif
#endif

		total_factor += factor;

		for (j = 0; j < MAXLIGHTMAPS; j++)
		{
#ifdef SP_GAME
			if (data->styles[j] != LS_NONE)
			{
#else
			if (data->styles[j] != LS_LSNONE && data->styles[j] < MAX_LIGHT_STYLES) // styleColors has MAX_LIGHT_STYLES entries
			{
#endif
				const byte	style = data->styles[j];

				ent->ambientLight[0] += factor * data->ambientLight[j][0] * styleColors[style][0] / 255.0f;
				ent->ambientLight[1] += factor * data->ambientLight[j][1] * styleColors[style][1] / 255.0f;
				ent->ambientLight[2] += factor * data->ambientLight[j][2] * styleColors[style][2] / 255.0f;

				ent->directedLight[0] += factor * data->directLight[j][0] * styleColors[style][0] / 255.0f;
				ent->directedLight[1] += factor * data->directLight[j][1] * styleColors[style][1] / 255.0f;
				ent->directedLight[2] += factor * data->directLight[j][2] * styleColors[style][2] / 255.0f;
			}
			else
			{
				break;
			}
		}

		lat = data->latLong[1];
		lng = data->latLong[0];
#ifdef SP_GAME
		lat *= FUNCTABLE_SIZE / 256;
		lng *= FUNCTABLE_SIZE / 256;

		// decode X as cos( lat ) * sin( long )
		// decode Y as sin( lat ) * sin( long )
		// decode Z as cos( long )

		normal[0] = tr.sinTable[lat + FUNCTABLE_SIZE / 4 & FUNCTABLE_MASK] * tr.sinTable[lng];
#else
		lat *= (FUNCTABLE_SIZE / 256);
		lng *= (FUNCTABLE_SIZE / 256);

		normal[0] = tr.sinTable[(lat + (FUNCTABLE_SIZE / 4)) & FUNCTABLE_MASK] * tr.sinTable[lng];
#endif
		normal[1] = tr.sinTable[lat] * tr.sinTable[lng];
#ifdef SP_GAME
		normal[2] = tr.sinTable[lng + FUNCTABLE_SIZE / 4 & FUNCTABLE_MASK];
#else
		normal[2] = tr.sinTable[(lng + (FUNCTABLE_SIZE / 4)) & FUNCTABLE_MASK];
#endif

		VectorMA(direction, factor, normal, direction);

#ifdef SP_GAME
#if ACCURATE_LIGHTGRID_SAMPLING
		if (r_debugLight->integer && ent->e.hModel == -1)
		{
			//draw
			refEntity_t ref_ent{};
			ref_ent.hModel = 0;
			ref_ent.ghoul2 = nullptr;
			ref_ent.renderfx = 0;
			VectorCopy(gridOrg, ref_ent.origin);
			vectoangles(normal, ref_ent.angles);
			AnglesToAxis(ref_ent.angles, ref_ent.axis);
			ref_ent.reType = RT_MODEL;
			RE_AddRefEntityToScene(&ref_ent);

			ref_ent.renderfx = RF_DEPTHHACK;
			ref_ent.reType = RT_SPRITE;
			ref_ent.customShader = RE_RegisterShader("gfx/misc/debugAmbient");
			ref_ent.shaderRGBA[0] = data->ambientLight[0][0];
			ref_ent.shaderRGBA[1] = data->ambientLight[0][1];
			ref_ent.shaderRGBA[2] = data->ambientLight[0][2];
			ref_ent.shaderRGBA[3] = 255;
			ref_ent.radius = factor * 50 + 2.0f; // maybe always give it a minimum size?
			ref_ent.rotation = 0;			// don't let the sprite wobble around
			RE_AddRefEntityToScene(&ref_ent);

			ref_ent.reType = RT_LINE;
			ref_ent.customShader = RE_RegisterShader("gfx/misc/debugArrow");
			ref_ent.shaderRGBA[0] = data->directLight[0][0];
			ref_ent.shaderRGBA[1] = data->directLight[0][1];
			ref_ent.shaderRGBA[2] = data->directLight[0][2];
			ref_ent.shaderRGBA[3] = 255;
			VectorCopy(ref_ent.origin, ref_ent.oldorigin);
			VectorMA(gridOrg, factor * -255 - 2.0f, normal, ref_ent.origin); // maybe always give it a minimum length
			ref_ent.radius = 1.5f;
			RE_AddRefEntityToScene(&ref_ent);
		}
#endif
#endif
	}

	const float lit = total_factor; // (how much of the cell had light)

	if (total_factor > 0 && total_factor < 0.99)
	{
		total_factor = 1.0 / total_factor;
		VectorScale(ent->ambientLight, total_factor, ent->ambientLight);
		VectorScale(ent->directedLight, total_factor, ent->directedLight);
	}

	VectorScale(ent->ambientLight, r_ambientScale->value, ent->ambientLight);
	VectorScale(ent->directedLight, r_directedScale->value, ent->directedLight);

	VectorNormalize2(direction, ent->lightDir);
	return lit;
}

/*
=================
R_SetupCrateLighting

(2026-12-20) One of the map's crates (R_CrateLightModel): the light around it - at its middle and a step of the grid
off each of its six sides, each as much as it has light (a point in the next crate, in the floor has none).
=================
*/
/*
=================
R_SetupCrateLighting

(2026-12-20) One of the map's crates (R_CrateLightModel): the light around it - at its middle and a step of the grid
off each of its six sides, each as much as it has light (a point in the next crate, in the floor has none).
As SP.
=================
*/
static void R_SetupCrateLighting(trRefEntity_t* ent, const vec3_t lightOrigin, const vec3_t half)
{
	vec3_t ambient = { 0, 0, 0 }, directed = { 0, 0, 0 }, dir = { 0, 0, 0 };
	float total = 0.0f;

	for (int p = 0; p < 7; p++)
	{
		trRefEntity_t probe = *ent;
		probe.e.renderfx |= RF_LIGHTING_ORIGIN;
		VectorCopy(lightOrigin, probe.e.lightingOrigin);
		if (p < 6)
		{
			const int k = p >> 1;
			const float out = (half[k] + tr.world->lightGridSize[0]) * (p & 1 ? -1.0f : 1.0f);
			VectorMA(lightOrigin, out, ent->e.axis[k], probe.e.lightingOrigin);
		}
		if (R_SetupEntityLightingGrid(&probe) <= 0.0f)
		{
			continue;
		}
		const float weight = VectorLength(probe.ambientLight) + VectorLength(probe.directedLight);
		VectorMA(ambient, weight, probe.ambientLight, ambient);
		VectorMA(directed, weight, probe.directedLight, directed);
		VectorMA(dir, weight * VectorLength(probe.directedLight), probe.lightDir, dir);
		total += weight;
	}
	if (total <= 0.0f)
	{
		R_SetupEntityLightingGrid(ent); // (dark all around)
		return;
	}
	VectorScale(ambient, 1.0f / total, ent->ambientLight);
	VectorScale(directed, 1.0f / total, ent->directedLight);
	VectorNormalize2(dir, ent->lightDir);
}

/*
===============
LogLight
===============
*/
#ifdef SP_GAME
static void LogLight(const trRefEntity_t* ent) {
	/*
	if ( !(ent->e.renderfx & RF_FIRST_PERSON ) ) {
		return;
	}
	*/

	const int max1 = VectorLength(ent->ambientLight);
	/*
	max1 = ent->ambientLight[0];
	if ( ent->ambientLight[1] > max1 ) {
		max1 = ent->ambientLight[1];
	} else if ( ent->ambientLight[2] > max1 ) {
		max1 = ent->ambientLight[2];
	}
	*/

	const int max2 = VectorLength(ent->directedLight);
	/*
	max2 = ent->directedLight[0];
	if ( ent->directedLight[1] > max2 ) {
		max2 = ent->directedLight[1];
	} else if ( ent->directedLight[2] > max2 ) {
		max2 = ent->directedLight[2];
	}
	*/

	ri.Printf(PRINT_ALL, "amb:%i  dir:%i  direction: (%4.2f, %4.2f, %4.2f)\n", max1, max2, ent->lightDir[0], ent->lightDir[1], ent->lightDir[2]);
}
#else
static void LogLight(const trRefEntity_t* ent) {
	if (!(ent->e.renderfx & RF_FIRST_PERSON)) {
		return;
	}

	int max1 = ent->ambientLight[0];
	if (ent->ambientLight[1] > max1) {
		max1 = ent->ambientLight[1];
	}
	else if (ent->ambientLight[2] > max1) {
		max1 = ent->ambientLight[2];
	}

	int max2 = ent->directedLight[0];
	if (ent->directedLight[1] > max2) {
		max2 = ent->directedLight[1];
	}
	else if (ent->directedLight[2] > max2) {
		max2 = ent->directedLight[2];
	}

	ri.Printf(PRINT_ALL, "amb:%i  dir:%i\n", max1, max2);
}
#endif

/*
=================
R_SetupEntityLighting

Calculates all the lighting values that will be used
by the Calc_* functions
=================
*/
void R_SetupEntityLighting(const trRefdef_t* refdef, trRefEntity_t* ent)
{
	int				i = 0;
	vec3_t			lightDir;
	vec3_t			lightOrigin;

	// lighting calculations
	if (ent->lightingCalculated) {
		return;
	}
	ent->lightingCalculated = qtrue;

	//
	// trace a sample point down to find ambient light
	//
	if (ent->e.renderfx & RF_LIGHTING_ORIGIN) {
		// seperate lightOrigins are needed so an object that is
		// sinking into the ground can still be lit, and so
		// multi-part models can be lit identically
		VectorCopy(ent->e.lightingOrigin, lightOrigin);
	}
	else {
		VectorCopy(ent->e.origin, lightOrigin);
	}

	// if NOWORLDMODEL, only use dynamic lights (menu system, etc)
	if (!(refdef->rdflags & RDF_NOWORLDMODEL)
		&& tr.world->lightGridData)
	{
		vec3_t crateHalf;
		if (R_CrateLightModel(ent, crateHalf))
		{
			R_SetupCrateLighting(ent, lightOrigin, crateHalf); // (one of the map's crates: the light around it)
		}
		else
		{
			R_SetupEntityLightingGrid(ent);
		}
	}
	else {
		ent->ambientLight[0] = ent->ambientLight[1] =
			ent->ambientLight[2] = tr.identityLight * 150;
		ent->directedLight[0] = ent->directedLight[1] =
			ent->directedLight[2] = tr.identityLight * 150;
		VectorCopy(tr.sunDirection, ent->lightDir);
	}

	// bonus items and view weapons have a fixed minimum add
	if (r_AdvancedsurfaceSprites->integer)
	{
		if (ent->e.renderfx & RF_MINLIGHT)
		{
			if (ent->e.shaderRGBA[0] == 255 &&
				ent->e.shaderRGBA[1] == 255 &&
				ent->e.shaderRGBA[2] == 0)
			{
				ent->ambientLight[0] += tr.identityLight * 255;
				ent->ambientLight[1] += tr.identityLight * 255;
				ent->ambientLight[2] += tr.identityLight * 0;
			}
			else
			{
				ent->ambientLight[0] += tr.identityLight * 76;
				ent->ambientLight[1] += tr.identityLight * 76;
				ent->ambientLight[2] += tr.identityLight * 76;
			}
		}
		// bonus items and view weapons have a fixed minimum add
		else if (ent->e.renderfx & RF_MORELIGHT)
		{
			ent->ambientLight[0] += tr.identityLight * 96;
			ent->ambientLight[1] += tr.identityLight * 96;
			ent->ambientLight[2] += tr.identityLight * 96;
		}
		else
		{
			// give everything a minimum light add
			ent->ambientLight[0] += tr.identityLight * 8;
			ent->ambientLight[1] += tr.identityLight * 8;
			ent->ambientLight[2] += tr.identityLight * 8;
		}
	}
	else
	{
		if (ent->e.renderfx & RF_MINLIGHT)
		{
			ent->ambientLight[0] += tr.identityLight * 76;
			ent->ambientLight[1] += tr.identityLight * 76;
			ent->ambientLight[2] += tr.identityLight * 76;
		}
		// bonus items and view weapons have a fixed minimum add
		else if (ent->e.renderfx & RF_MORELIGHT)
		{
			ent->ambientLight[0] += tr.identityLight * 96;
			ent->ambientLight[1] += tr.identityLight * 96;
			ent->ambientLight[2] += tr.identityLight * 96;
		}
		else
		{
			// give everything a minimum light add
			ent->ambientLight[0] += tr.identityLight * 8;
			ent->ambientLight[1] += tr.identityLight * 8;
			ent->ambientLight[2] += tr.identityLight * 8;
		}
	}

	//
	// modify the light by dynamic lights
	//
	float d = VectorLength(ent->directedLight);
	VectorScale(ent->lightDir, d, lightDir);

	for (i = 0; i < refdef->num_dlights; i++) {
		vec3_t dir;
		const dlight_t* dl = &refdef->dlights[i];
		VectorSubtract(dl->origin, lightOrigin, dir);
		d = VectorNormalize(dir);

		const float power = DLIGHT_AT_RADIUS * (dl->radius * dl->radius);
		if (d < DLIGHT_MINIMUM_RADIUS) {
			d = DLIGHT_MINIMUM_RADIUS;
		}
		d = power / (d * d);

		VectorMA(ent->directedLight, d, dl->color, ent->directedLight);
		VectorMA(lightDir, d, dir, lightDir);
	}

	// clamp ambient
	for (i = 0; i < 3; i++) {
		if (ent->ambientLight[i] > tr.identityLightByte) {
			ent->ambientLight[i] = tr.identityLightByte;
		}
	}

	if (r_debugLight->integer) {
		LogLight(ent);
	}

	// save out the byte packet version
	reinterpret_cast<byte*>(&ent->ambientLightInt)[0] = Q_ftol(ent->ambientLight[0]);
	reinterpret_cast<byte*>(&ent->ambientLightInt)[1] = Q_ftol(ent->ambientLight[1]);
	reinterpret_cast<byte*>(&ent->ambientLightInt)[2] = Q_ftol(ent->ambientLight[2]);
	reinterpret_cast<byte*>(&ent->ambientLightInt)[3] = 0xff;

	// transform the direction to local space
	VectorNormalize(lightDir);
	ent->lightDir[0] = DotProduct(lightDir, ent->e.axis[0]);
	ent->lightDir[1] = DotProduct(lightDir, ent->e.axis[1]);
	ent->lightDir[2] = DotProduct(lightDir, ent->e.axis[2]);
}

#ifdef SP_GAME
//pass in origin
qboolean RE_GetLighting(const vec3_t origin, vec3_t ambient_light, vec3_t directed_light, vec3_t lightDir) {
	trRefEntity_t tr_ent;

	if (!tr.world || !tr.world->lightGridData) {
		ambient_light[0] = ambient_light[1] = ambient_light[2] = 255.0;
		directed_light[0] = directed_light[1] = directed_light[2] = 255.0;
		VectorCopy(tr.sunDirection, lightDir);
		return qfalse;
	}
	memset(&tr_ent, 0, sizeof tr_ent);

	if (ambient_light[0] == 666)
	{//HAX0R
		tr_ent.e.hModel = -1;
	}

	VectorCopy(origin, tr_ent.e.origin);
	R_SetupEntityLightingGrid(&tr_ent);
	VectorCopy(tr_ent.ambientLight, ambient_light);
	VectorCopy(tr_ent.directedLight, directed_light);
	VectorCopy(tr_ent.lightDir, lightDir);
	return qtrue;
}
#endif

/*
=================
R_LightForPoint
=================
*/
int R_LightForPoint(vec3_t point, vec3_t ambient_light, vec3_t directed_light, vec3_t lightDir)
{
	trRefEntity_t ent;

	// bk010103 - this segfaults with -nolight maps
	if (tr.world->lightGridData == nullptr)
		return qfalse;

	memset(&ent, 0, sizeof ent);
	VectorCopy(point, ent.e.origin);
	R_SetupEntityLightingGrid(&ent);
	VectorCopy(ent.ambientLight, ambient_light);
	VectorCopy(ent.directedLight, directed_light);
	VectorCopy(ent.lightDir, lightDir);

	return qtrue;
}
