/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
// tr_light.c

#include "tr_local.h"

#define	DLIGHT_AT_RADIUS		16
// at the edge of a dlight's influence, this amount of light will be added

#define	DLIGHT_MINIMUM_RADIUS	16
// never calculate a range less than this to prevent huge light numbers

/*
===============
R_TransformDlights

Transforms the origins of an array of dlights.
Used by both the front end (for DlightBmodel) and
the back end (before doing the lighting calculation)
===============
*/
void R_TransformDlights(int count, dlight_t* dl, orientationr_t* ori)
{
	int		i = 0;
	vec3_t	temp;

	for (i = 0; i < count; i++, dl++)
	{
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
void R_DlightBmodel(bmodel_t* bmodel, trRefEntity_t* ent)
{
	int			i = 0, j = 0;
	dlight_t* dl = nullptr;
	int			mask = 0;
	msurface_t* surf = nullptr;

	// transform all the lights
	R_TransformDlights(tr.refdef.num_dlights, tr.refdef.dlights, &tr.ori);

	mask = 0;
	for (i = 0; i < tr.refdef.num_dlights; i++) {
		dl = &tr.refdef.dlights[i];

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

	ent->needDlights = (qboolean)(mask != 0);

	world_t* world = R_GetWorld(bmodel->worldIndex);
	// set the dlight bits in all the surfaces
	for (i = 0; i < bmodel->numSurfaces; i++) {
		surf = world->surfaces + bmodel->firstSurface + i;

		switch (*surf->data)
		{
		case SF_FACE:
		case SF_GRID:
		case SF_TRIANGLES:
		case SF_VBO_MESH:
			((srfBspSurface_t*)surf->data)->dlightBits = mask;
			break;

		default:
			break;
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
those on its sides hardly any (a mapper's crate lies on the grid). A map compiler that marks them (LS_LSNONE) has them
left out below; duel_hangar's did not, they are plain black. Its crates turned black as soon as they were pushed, and lit
up and went black again as they moved (DH). So for such a model a black point counts as one in a wall, and it is lit by
the light around it (R_SetupCrateLighting). As the classic renderers.
=================
*/
static qboolean R_CrateLightModel(const trRefEntity_t* ent, vec3_t half)
{
	if (ent->e.reType != RT_MODEL || ent->e.hModel <= 0)
	{
		return qfalse;
	}
	const model_t* model = R_GetModelByHandle(ent->e.hModel);
	if (!model || model->type != MOD_MESH || !model->data.mdv[0] || Q_stricmpn(model->name, "models/md_crates/", 17) != 0)
	{
		return qfalse;
	}
	if (half)
	{
		// (its half size along its axes: the model's bounds, its middle is the model's origin)
		const vec3_t* bounds = model->data.mdv[0]->frames[0].bounds;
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
	for (int j = 0; j < MAXLIGHTMAPS && data->styles[j] != LS_LSNONE; j++)
	{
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
static float R_SetupEntityLightingGrid(trRefEntity_t* ent, world_t* world)
{
	vec3_t	lightOrigin;
	int		pos[3]{};
	int		i = 0, j = 0;
	float	frac[3]{};
	int		gridStep[3]{};
	vec3_t	direction;
	float	totalFactor = 0.0f;
	uint32_t startGridPos = 0;
	if (r_fullbright->integer || r_ambientScale->integer == -1 || tr.refdef.doLAGoggles) // r_ambientScale -1: fullbright (MD9 SP, SJE/MD9 shared renderer (2026-11-05))
	{
		ent->ambientLight[0] = ent->ambientLight[1] = ent->ambientLight[2] = 255.0f;
		ent->directedLight[0] = ent->directedLight[1] = ent->directedLight[2] = 255.0f;
		VectorCopy(tr.sunDirection, ent->lightDir);
		return 1.0f;
	}
	if (ent->e.renderfx & RF_LIGHTING_ORIGIN) {
		// seperate lightOrigins are needed so an object that is
		// sinking into the ground can still be lit, and so
		// multi-part models can be lit identically
		VectorCopy(ent->e.lightingOrigin, lightOrigin);
	}
	else {
		VectorCopy(ent->e.origin, lightOrigin);
	}

	VectorSubtract(lightOrigin, world->lightGridOrigin, lightOrigin);
	for (i = 0; i < 3; i++) {
		float	v = 0.0f;

		v = lightOrigin[i] * world->lightGridInverseSize[i];
		pos[i] = floor(v);
		frac[i] = v - pos[i];
		if (pos[i] < 0) {
			pos[i] = 0;
		}
		else if (pos[i] >= world->lightGridBounds[i] - 1) {
			pos[i] = world->lightGridBounds[i] - 1;
		}
	}

	VectorClear(ent->ambientLight);
	VectorClear(ent->directedLight);
	VectorClear(direction);

	assert(world->lightGridData); // NULL with -nolight maps

	// trilerp the light value
	gridStep[0] = 1;
	gridStep[1] = 1 * world->lightGridBounds[0];
	gridStep[2] = 1 * world->lightGridBounds[0] * world->lightGridBounds[1];
	startGridPos = pos[0] * gridStep[0] + pos[1] * gridStep[1] + pos[2] * gridStep[2];

	totalFactor = 0;
	const qboolean inSolid = R_CrateLightModel(ent, nullptr);
	for (i = 0; i < 8; i++) {
		float	factor = 0.0f;
		mgrid_t* data = nullptr;
		uint32_t gridPos = 0;
		int		lat = 0, lng = 0;
		vec3_t	normal{};

#if idppc
		float d0, d1, d2, d3, d4, d5;
#endif

		factor = 1.0;
		gridPos = startGridPos;

		for (j = 0; j < 3; j++) {
			if (i & (1 << j)) {
				factor *= frac[j];
				gridPos += gridStep[j];
			}
			else {
				factor *= (1.0 - frac[j]);
			}
		}

		if (gridPos >= (unsigned)world->numGridArrayElements)
		{//we've gone off the array somehow
			continue;
		}

		data = world->lightGridData + *(world->lightGridArray + gridPos);
		if (data->styles[0] == LS_LSNONE)
		{
			continue;	// ignore samples in walls
		}
		if (inSolid && R_GridPointBlack(data))
		{
			continue;	// (not marked, but black: R_CrateLightModel)
		}

		totalFactor += factor;
#if idppc
		d0 = data[0]; d1 = data[1]; d2 = data[2];
		d3 = data[3]; d4 = data[4]; d5 = data[5];

		ent->ambientLight[0] += factor * d0;
		ent->ambientLight[1] += factor * d1;
		ent->ambientLight[2] += factor * d2;

		ent->directedLight[0] += factor * d3;
		ent->directedLight[1] += factor * d4;
		ent->directedLight[2] += factor * d5;
#else
		if (world->hdrLightGrid)
		{
			float* hdrData = world->hdrLightGrid + (gridPos * 6);
			ent->ambientLight[0] += factor * hdrData[0] * 255.0f;
			ent->ambientLight[1] += factor * hdrData[1] * 255.0f;
			ent->ambientLight[2] += factor * hdrData[2] * 255.0f;

			ent->directedLight[0] += factor * hdrData[3] * 255.0f;
			ent->directedLight[1] += factor * hdrData[4] * 255.0f;
			ent->directedLight[2] += factor * hdrData[5] * 255.0f;
		}
		else
		{
			for (j = 0; j < MAXLIGHTMAPS; j++)
			{
				if (data->styles[j] != LS_LSNONE && data->styles[j] < MAX_LIGHT_STYLES) // styleColors has MAX_LIGHT_STYLES entries
				{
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
		}
#endif
		lat = data->latLong[1];
		lng = data->latLong[0];
		lat *= (FUNCTABLE_SIZE / 256);
		lng *= (FUNCTABLE_SIZE / 256);

		// decode X as cos( lat ) * sin( long )
		// decode Y as sin( lat ) * sin( long )
		// decode Z as cos( long )

		normal[0] = tr.sinTable[(lat + (FUNCTABLE_SIZE / 4)) & FUNCTABLE_MASK] * tr.sinTable[lng];
		normal[1] = tr.sinTable[lat] * tr.sinTable[lng];
		normal[2] = tr.sinTable[(lng + (FUNCTABLE_SIZE / 4)) & FUNCTABLE_MASK];

		VectorMA(direction, factor, normal, direction);
	}

	const float lit = totalFactor; // (how much of the cell had light)

	if (totalFactor > 0 && totalFactor < 0.99) {
		totalFactor = 1.0f / totalFactor;
		VectorScale(ent->ambientLight, totalFactor, ent->ambientLight);
		VectorScale(ent->directedLight, totalFactor, ent->directedLight);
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
As the classic renderers.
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
		if (R_SetupEntityLightingGrid(&probe, tr.world) <= 0.0f)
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
		R_SetupEntityLightingGrid(ent, tr.world); // (dark all around)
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
static void LogLight(trRefEntity_t* ent)
{
	int	max1 = 0, max2 = 0;

	if (!(ent->e.renderfx & RF_FIRST_PERSON)) {
		return;
	}

	max1 = ent->ambientLight[0];
	if (ent->ambientLight[1] > max1) {
		max1 = ent->ambientLight[1];
	}
	else if (ent->ambientLight[2] > max1) {
		max1 = ent->ambientLight[2];
	}

	max2 = ent->directedLight[0];
	if (ent->directedLight[1] > max2) {
		max2 = ent->directedLight[1];
	}
	else if (ent->directedLight[2] > max2) {
		max2 = ent->directedLight[2];
	}

	ri.Printf(PRINT_ALL, "amb:%i  dir:%i\n", max1, max2);
}

/*
=================
R_SetupEntityLighting

Calculates all the lighting values that will be used
by the Calc_* functions
=================
*/
/*
=================
R_SetupEntityAmbientCube (KatarnEngine, r_ambientCube)

Directional ambient for models: the light grid is sampled a little way out along each axis,
so a character standing beside a bright doorway or a dark wall is lit unevenly, and light
that hits the floor around the feet bounces up onto the undersides. The cube is rescaled
later (R_FinishEntityAmbientCube) to the entity's final ambient level.
=================
*/
static void R_SetupEntityAmbientCube(trRefEntity_t* ent, const vec3_t lightOrigin)
{
	if (r_ambientCube->value <= 0.0f)
	{
		return;
	}

	static const vec3_t axes[6] = { { 1,0,0 },{ -1,0,0 },{ 0,1,0 },{ 0,-1,0 },{ 0,0,1 },{ 0,0,-1 } };
	const float reach = 72.0f;
	trRefEntity_t probe;

	for (int f = 0; f < 6; f++)
	{
		probe = *ent;
		probe.e.renderfx |= RF_LIGHTING_ORIGIN;
		VectorMA(lightOrigin, reach, axes[f], probe.e.lightingOrigin);
		probe.e.lightingOrigin[2] += 24.0f;   // body centre rather than the feet
		R_SetupEntityLightingGrid(&probe, tr.world);
		// a probe inside a wall or outside the grid has no light data: use the centre instead of black
		if (VectorLength(probe.ambientLight) + VectorLength(probe.directedLight) < 1.0f)
		{
			VectorCopy(ent->ambientLight, probe.ambientLight);
			VectorClear(probe.directedLight);
		}
		// ambient there, plus direct light from that side
		const float facing = Q_max(0.0f, DotProduct(axes[f], probe.lightDir));
		for (int c = 0; c < 3; c++)
		{
			ent->ambientCube[f][c] = probe.ambientLight[c] + probe.directedLight[c] * facing * 0.35f;
		}
	}

	// floor bounce: direct light reaching the ground, tinted by the local ambient colour
	const float down = Q_max(0.0f, ent->lightDir[2]);
	const float ambMax = Q_max(1.0f, Q_max(ent->ambientLight[0], Q_max(ent->ambientLight[1], ent->ambientLight[2])));
	for (int c = 0; c < 3; c++)
	{
		ent->ambientCube[5][c] += ent->directedLight[c] * down * 0.3f * (0.5f + 0.5f * ent->ambientLight[c] / ambMax);
	}

	ent->ambientCube[0][3] = 1.0f;
}

static void R_FinishEntityAmbientCube(trRefEntity_t* ent)
{
	if (ent->ambientCube[0][3] < 0.5f)
	{
		return;
	}
	// keep the overall ambient level the engine computed; only the direction and tint vary
	const float strength = Com_Clamp(0.0f, 2.0f, r_ambientCube->value);
	for (int c = 0; c < 3; c++)
	{
		float mean = 0.0f;
		for (int f = 0; f < 6; f++) mean += ent->ambientCube[f][c];
		mean /= 6.0f;
		const float scale = mean > 0.001f ? ent->ambientLight[c] / mean : 1.0f;
		for (int f = 0; f < 6; f++)
		{
			float v = ent->ambientCube[f][c] * scale;
			// keep every side within 0.6x..1.6x of the average so no side goes black
			v = Com_Clamp(ent->ambientLight[c] * 0.6f, ent->ambientLight[c] * 1.6f, v);
			ent->ambientCube[f][c] = ent->ambientLight[c] + (v - ent->ambientLight[c]) * strength;
			if (ent->ambientCube[f][c] < 0.0f) ent->ambientCube[f][c] = 0.0f;
		}
	}
}

void R_SetupEntityLighting(const trRefdef_t* refdef, trRefEntity_t* ent)
{
	int				i = 0;
	float			d = 0.0f;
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
	ent->ambientCube[0][3] = 0.0f;
	if (!(refdef->rdflags & RDF_NOWORLDMODEL)
		&& tr.world->lightGridData) {
		vec3_t crateHalf;
		if (R_CrateLightModel(ent, crateHalf))
		{
			R_SetupCrateLighting(ent, lightOrigin, crateHalf); // (one of the map's crates: the light around it)
		}
		else
		{
			R_SetupEntityLightingGrid(ent, tr.world);
		}
		R_SetupEntityAmbientCube(ent, lightOrigin);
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
		// only do min lighting when there is no hdr light data
#ifndef REND2_RENDMD
		if (tr.hdrLighting != qtrue)
#else /* REND2_RENDMD */
		if (tr.hdrLighting != qtrue || R_AAA_Linear())
#endif /* REND2_RENDMD */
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
	}

#ifdef REND2_RENDMD
	const bool holo = R_IsHologram(ent);
	if (holo)
	{	// only his own lamp
		const float power = VectorLength(ent->e.lightingOrigin), least = ent->e.renderfx & RF_MINLIGHT ? 0.33f : 0.04f;
		const bool skin = !ent->e.customShader;
		VectorNormalize2(ent->e.lightingOrigin, ent->lightDir);
		for (i = 0; i < 3; i++)
		{
			ent->ambientLight[i] = 255.0f * (skin ? R_AAA_ToLinear(least) : least);
			ent->directedLight[i] = 255.0f * (skin ? R_AAA_ToLinear(power * ent->e.shaderRGBA[i] / 255.0f) : power);
		}
		ent->ambientCube[0][3] = 0.0f;
	}

#endif /* REND2_RENDMD */
	d = VectorLength(ent->directedLight);
	VectorScale(ent->lightDir, d, lightDir);

	// clamp ambient
	if (tr.hdrLighting != qtrue)
	{
		for (i = 0; i < 3; i++) {
			if (ent->ambientLight[i] > tr.identityLightByte) {
				ent->ambientLight[i] = tr.identityLightByte;
			}
		}
	}

	if (r_debugLight->integer) {
		LogLight(ent);
	}

	R_FinishEntityAmbientCube(ent);
#ifdef REND2_RENDMD
	vec3_t chest;
	VectorSet(chest, lightOrigin[0], lightOrigin[1], lightOrigin[2] + 12.0f);
	if (holo)
		;
	else if (!(refdef->rdflags & RDF_NOWORLDMODEL) && R_AAA_BakeEntity(chest, ent))
		VectorCopy(ent->lightDir, lightDir);
	else if (R_AAA_Linear() && !(refdef->rdflags & RDF_NOWORLDMODEL))
	{
		const qboolean crate = R_CrateLightModel(ent, nullptr);
		for (i = 0; i < 3; i++)
		{	// the map was made with the light from all around and the light from one side added up on the screen. Each
			// made linear on its own loses most of the first: black backs outdoors, harsh colours on faces. So the sum is
			// made linear, and both keep their share of it
			const float sum = ent->ambientLight[i] + ent->directedLight[i];
			// and what goes over white was never seen: there the screen cut it off (the red cockpit of kejim_post: 410 254 254)
			const float seen = sum <= 200.0f ? sum : 200.0f + 100.0f * (1.0f - expf((200.0f - sum) / 100.0f));
			float k = sum > 0.01f ? 255.0f * R_AAA_ToLinear(seen / 255.0f) / sum : 0.0f;
			// very little light: the film curve would swallow it whole (people on the landing pad of kejim_post)
			const float dim = 1.0f - Q_min(1.0f, sum / 110.0f);
			k *= 1.0f + 6.0f * dim * dim;
			float around = k, side = k;
			if (crate)
			{	// (2026-12-25) one of the map's crates stands next to others that are still part of the map, and a lightmap is
				// made linear as it is (R_ColorShiftLightingFloats). With its share of the sum the sides away from the light
				// were up to twice as bright as theirs. So half way to the lightmap's rule - all the way, crates in a dark hall
				// would go black (calculated) - and the light from one side gets the rest: a side that faces it stays as it was
				const float most = k * ent->ambientLight[i];
				const float ambient = 0.5f * (most + Q_min(most, 255.0f * R_AAA_ToLinear(ent->ambientLight[i] / 255.0f)));
				if (ent->ambientLight[i] > 0.01f && ent->directedLight[i] > 0.01f)
				{
					around = ambient / ent->ambientLight[i];
					side = (k * sum - ambient) / ent->directedLight[i];
				}
			}
			ent->ambientLight[i] *= around;
			ent->directedLight[i] *= side;
			for (int f = 0; f < 6; f++)
				ent->ambientCube[f][i] *= around;
		}
	}
#endif /* REND2_RENDMD */

#ifdef REND2_RENDMD
	R_AAA_LitBody(ent);
#endif /* REND2_RENDMD */
	// save out the byte packet version
	((byte*)&ent->ambientLightInt)[0] = Q_ftol(ent->ambientLight[0]);
	((byte*)&ent->ambientLightInt)[1] = Q_ftol(ent->ambientLight[1]);
	((byte*)&ent->ambientLightInt)[2] = Q_ftol(ent->ambientLight[2]);
	((byte*)&ent->ambientLightInt)[3] = 0xff;

	// transform the direction to local space
	VectorNormalize(lightDir);
	VectorCopy(lightDir, ent->lightDir);

	ent->modelLightDir[0] = DotProduct(lightDir, ent->e.axis[0]);
	ent->modelLightDir[1] = DotProduct(lightDir, ent->e.axis[1]);
	ent->modelLightDir[2] = DotProduct(lightDir, ent->e.axis[2]);
}

/*
=================
R_LightForPoint
=================
*/
int R_LightForPoint(vec3_t point, vec3_t ambientLight, vec3_t directedLight, vec3_t lightDir)
{
	trRefEntity_t ent;

	if (tr.world->lightGridData == NULL)
		return qfalse;

	Com_Memset(&ent, 0, sizeof(ent));
	VectorCopy(point, ent.e.origin);
#ifndef REND2_RENDMD
	R_SetupEntityLightingGrid(&ent, tr.world);
#else /* REND2_RENDMD */
	if (!R_AAA_BakeEntity(point, &ent))
		R_SetupEntityLightingGrid(&ent, tr.world);
#endif /* REND2_RENDMD */
	VectorCopy(ent.ambientLight, ambientLight);
	VectorCopy(ent.directedLight, directedLight);
	VectorCopy(ent.lightDir, lightDir);

	return qtrue;
}

int R_LightDirForPoint(vec3_t point, vec3_t lightDir, vec3_t normal, world_t* world)
{
	trRefEntity_t ent;

	if (world->lightGridData == NULL)
	{
		VectorCopy(normal, lightDir);
		return qfalse;
	}

	Com_Memset(&ent, 0, sizeof(ent));
	VectorCopy(point, ent.e.origin);
	R_SetupEntityLightingGrid(&ent, world);

	if (DotProduct(ent.lightDir, normal) > 0.2f)
		VectorCopy(ent.lightDir, lightDir);
	else
		VectorCopy(normal, lightDir);

	return qtrue;
}

int R_DLightsForPoint(const vec3_t point, const float radius)
{
	int dlightBits = 0;
	vec3_t delta;
	dlight_t currentDlight;
	float distance = 0.0f;
	float radiusSum = 0.0f;
	for (int i = 0; i < tr.refdef.num_dlights; i++)
	{
		currentDlight = tr.refdef.dlights[i];

		VectorSubtract(point, currentDlight.origin, delta);
		distance = VectorLength(delta);
		radiusSum = radius + currentDlight.radius;

		if (distance < radiusSum)
			dlightBits |= 1 << i;
	}
	return dlightBits;
}

int R_CubemapForPoint(const vec3_t point)
{
	int cubemapIndex = -1;

	if (r_cubeMapping->integer && tr.numCubemaps)
	{
		int i = 0;
		float shortest = (float)WORLD_SIZE * (float)WORLD_SIZE;

		for (i = 0; i < tr.numCubemaps; i++)
		{
			vec3_t diff;
			float length = 0.0f;

			VectorSubtract(point, tr.cubemaps[i].origin, diff);
			length = DotProduct(diff, diff);

			if (shortest > length)
			{
				shortest = length;
				cubemapIndex = i;
			}
		}
	}

	return cubemapIndex + 1;
}

#ifdef REND2_SP
//pass in origin
qboolean RE_GetLighting(const vec3_t origin, vec3_t ambientLight, vec3_t directedLight, vec3_t lightDir) {
	trRefEntity_t tr_ent;

	if (!tr.world || !tr.world->lightGridData) {
		ambientLight[0] = ambientLight[1] = ambientLight[2] = 255.0;
		directedLight[0] = directedLight[1] = directedLight[2] = 255.0;
		VectorCopy(tr.sunDirection, lightDir);
		return qfalse;
	}
	memset(&tr_ent, 0, sizeof(tr_ent));

	if (ambientLight[0] == 666)
	{//HAX0R
		tr_ent.e.hModel = -1;
	}

	VectorCopy(origin, tr_ent.e.origin);
	R_SetupEntityLightingGrid(&tr_ent, tr.world);
	VectorCopy(tr_ent.ambientLight, ambientLight);
	VectorCopy(tr_ent.directedLight, directedLight);
	VectorCopy(tr_ent.lightDir, lightDir);
	return qtrue;
}
#endif