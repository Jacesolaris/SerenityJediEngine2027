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

#ifdef SP_GAME
// tr_surfacesprites.c

#include "server/exe_headers.h"
#else
// tr_shade.c

#include "rd-vanilla/tr_local.h"
#endif
#include "q_profile.h"

#include "rd-vanilla/tr_quicksprite.h"
#include "rd-vanilla/tr_WorldEffects.h"
#ifdef SP_GAME
#if !defined(G2_H_INC)
#include "ghoul2/G2.h"
#endif

/////===== Part of the VERTIGON system =====/////
// The surfacesprites are a simple system.  When a polygon with this shader stage on it is drawn,
// there are randomly distributed images (defined by the shader stage) placed on the surface.
// these are capable of doing effects, grass, or simple oriented sprites.
// They usually stick vertically off the surface, hence the term vertigons.

// The vertigons are applied as part of the renderer backend.  That is, they access OpenGL calls directly.

unsigned char randomindex, randominterval;
constexpr float randomchart[256] = {
#else
#include "ghoul2/g2_local.h"

/////===== Part of the VERTIGON system =====/////
// The surfacesprites are a simple system.  When a polygon with this shader stage on it is drawn,
// there are randomly distributed images (defined by the shader stage) placed on the surface.
// these are capable of doing effects, grass, or simple oriented sprites.
// They usually stick vertically off the surface, hence the term vertigons.

// The vertigons are applied as part of the renderer backend.  That is, they access OpenGL calls directly.

unsigned char randomindex, randominterval;
constexpr float randomchart[512] = {
#endif
	0.6554f, 0.6909f, 0.4806f, 0.6218f, 0.5717f, 0.3896f, 0.0677f, 0.7356f,
	0.8333f, 0.1105f, 0.4445f, 0.8161f, 0.4689f, 0.0433f, 0.7152f, 0.0336f,
	0.0186f, 0.9140f, 0.1626f, 0.6553f, 0.8340f, 0.7094f, 0.2020f, 0.8087f,
	0.9119f, 0.8009f, 0.1339f, 0.8492f, 0.9173f, 0.5003f, 0.6012f, 0.6117f,
	0.5525f, 0.5787f, 0.1586f, 0.3293f, 0.9273f, 0.7791f, 0.8589f, 0.4985f,
	0.0883f, 0.8545f, 0.2634f, 0.4727f, 0.3624f, 0.1631f, 0.7825f, 0.0662f,
	0.6704f, 0.3510f, 0.7525f, 0.9486f, 0.4685f, 0.1535f, 0.1545f, 0.1121f,
	0.4724f, 0.8483f, 0.3833f, 0.1917f, 0.8207f, 0.3885f, 0.9702f, 0.9200f,
	0.8348f, 0.7501f, 0.6675f, 0.4994f, 0.0301f, 0.5225f, 0.8011f, 0.1696f,
	0.5351f, 0.2752f, 0.2962f, 0.7550f, 0.5762f, 0.7303f, 0.2835f, 0.4717f,
	0.1818f, 0.2739f, 0.6914f, 0.7748f, 0.7640f, 0.8355f, 0.7314f, 0.5288f,
	0.7340f, 0.6692f, 0.6813f, 0.2810f, 0.8057f, 0.0648f, 0.8749f, 0.9199f,
	0.1462f, 0.5237f, 0.3014f, 0.4994f, 0.0278f, 0.4268f, 0.7238f, 0.5107f,
	0.1378f, 0.7303f, 0.7200f, 0.3819f, 0.2034f, 0.7157f, 0.5552f, 0.4887f,
	0.0871f, 0.3293f, 0.2892f, 0.4545f, 0.0088f, 0.1404f, 0.0275f, 0.0238f,
	0.0515f, 0.4494f, 0.7206f, 0.2893f, 0.6060f, 0.5785f, 0.4182f, 0.5528f,
	0.9118f, 0.8742f, 0.3859f, 0.6030f, 0.3495f, 0.4550f, 0.9875f, 0.6900f,
	0.6416f, 0.2337f, 0.7431f, 0.9788f, 0.6181f, 0.2464f, 0.4661f, 0.7621f,
	0.7020f, 0.8203f, 0.8869f, 0.2145f, 0.7724f, 0.6093f, 0.6692f, 0.9686f,
	0.5609f, 0.0310f, 0.2248f, 0.2950f, 0.2365f, 0.1347f, 0.2342f, 0.1668f,
	0.3378f, 0.4330f, 0.2775f, 0.9901f, 0.7053f, 0.7266f, 0.4840f, 0.2820f,
	0.5733f, 0.4555f, 0.6049f, 0.0770f, 0.4760f, 0.6060f, 0.4159f, 0.3427f,
	0.1234f, 0.7062f, 0.8569f, 0.1878f, 0.9057f, 0.9399f, 0.8139f, 0.1407f,
	0.1794f, 0.9123f, 0.9493f, 0.2827f, 0.9934f, 0.0952f, 0.4879f, 0.5160f,
	0.4118f, 0.4873f, 0.3642f, 0.7470f, 0.0866f, 0.5172f, 0.6365f, 0.2676f,
	0.2407f, 0.7223f, 0.5761f, 0.1143f, 0.7137f, 0.2342f, 0.3353f, 0.6880f,
	0.2296f, 0.6023f, 0.6027f, 0.4138f, 0.5408f, 0.9859f, 0.1503f, 0.7238f,
	0.6054f, 0.2477f, 0.6804f, 0.1432f, 0.4540f, 0.9776f, 0.8762f, 0.7607f,
	0.9025f, 0.9807f, 0.0652f, 0.8661f, 0.7663f, 0.2586f, 0.3994f, 0.0335f,
	0.7328f, 0.0166f, 0.9589f, 0.4348f, 0.5493f, 0.7269f, 0.6867f, 0.6614f,
	0.6800f, 0.7804f, 0.5591f, 0.8381f, 0.0910f, 0.7573f, 0.8985f, 0.3083f,
	0.3188f, 0.8481f, 0.2356f, 0.6736f, 0.4770f, 0.4560f, 0.6266f, 0.4677f
};

constexpr auto WIND_DAMP_INTERVAL = 50;
constexpr auto WIND_GUST_TIME = 2500.0;
#define WIND_GUST_DECAY (1.0 / WIND_GUST_TIME)

int		lastSSUpdateTime = 0;
float	curWindSpeed = 0;
float	curWindGust = 5;
#ifdef SP_GAME
float	cur_weather_amount = 1;
vec3_t	cur_wind_blow_vect = { 0,0,0 }, target_wind_blow_vect = { 0,0,0 };
vec3_t	curWindGrassDir = { 0,0,0 }, target_wind_grass_dir = { 0,0,0 };
int		totalsurfsprites = 0, sssurfaces = 0;

qboolean cur_wind_point_active = qfalse;
float cur_wind_point_force = 0;
vec3_t cur_wind_point;
#else
float	curWeatherAmount = 1;
vec3_t	curWindBlowVect = { 0,0,0 }, targetWindBlowVect = { 0,0,0 };
vec3_t	curWindGrassDir = { 0,0,0 }, targetWindGrassDir = { 0,0,0 };
int		totalsurfsprites = 0, sssurfaces = 0;

qboolean curWindPointActive = qfalse;
float curWindPointForce = 0;
vec3_t curWindPoint;
#endif
int nextGustTime = 0;
float gustLeft = 0;

qboolean standardfovinitialized = qfalse;
float	standardfovx = 90, standardscalex = 1.0;
float	rangescalefactor = 1.0;

vec3_t  ssrightvectors[4];
vec3_t  ssfwdvector;
int		rightvectorcount;

trRefEntity_t* ssLastEntityDrawn = nullptr;
#ifdef SP_GAME
vec3_t	ss_view_origin, ss_view_right, ss_view_up;
#else
vec3_t	ssViewOrigin, ssViewRight, ssViewUp;
#endif

static void R_SurfaceSpriteFrameUpdate(void)
{
	vec3_t ang, diff, retwindvec;
	float targetspeed = 0.0f;
	constexpr vec3_t up = { 0,0,1 };

	if (backEnd.refdef.time == lastSSUpdateTime)
		return;

	if (backEnd.refdef.time < lastSSUpdateTime)
	{	// Time is BEFORE the last update time, so reset everything.
		curWindGust = 5;
		curWindSpeed = r_windSpeed->value;
		nextGustTime = 0;
		gustLeft = 0;
		curWindGrassDir[0] = curWindGrassDir[1] = curWindGrassDir[2] = 0.0f;
	}

	// Reset the last entity drawn, since this is a new frame.
	ssLastEntityDrawn = nullptr;

	// Adjust for an FOV.  If things look twice as wide on the screen, pretend the shaders have twice the range.
	// ASSUMPTION HERE IS THAT "standard" fov is the first one rendered.

	if (r_AdvancedsurfaceSprites->integer)
	{
		rangescalefactor = 5.0;
	}
	else
	{
		if (!standardfovinitialized)
		{	// This isn't initialized yet.
			if (backEnd.refdef.fov_x > 50 && backEnd.refdef.fov_x < 135)		// I don't consider anything below 50 or above 135 to be "normal".
			{
				standardfovx = backEnd.refdef.fov_x;
				standardscalex = tan(standardfovx * 0.5 * (M_PI / 180.0f));
				standardfovinitialized = qtrue;
			}
			else
			{
				standardfovx = 90;
				standardscalex = tan(standardfovx * 0.5 * (M_PI / 180.0f));
			}
			rangescalefactor = 1.0;		// Don't multiply the shader range by anything.
		}
		else if (standardfovx == backEnd.refdef.fov_x)
		{	// This is the standard FOV (or higher), don't multiply the shader range.
			rangescalefactor = 1.0;
		}
		else
		{	// We are using a non-standard FOV.  We need to multiply the range of the shader by a scale factor.
			if (backEnd.refdef.fov_x > 135)
			{
				rangescalefactor = standardscalex / tan(135.0f * 0.5f * (M_PI / 180.0f));
			}
			else
			{
				rangescalefactor = standardscalex / tan(backEnd.refdef.fov_x * 0.5 * (M_PI / 180.0f));
			}
		}
	}

	// Create a set of four right vectors so that vertical sprites aren't always facing the same way.
	// First generate a HORIZONTAL forward vector (important).
#ifdef SP_GAME
	CrossProduct(ss_view_right, up, ssfwdvector);

	// Right Zero has a nudge forward (10 degrees).
	VectorScale(ss_view_right, 0.985f, ssrightvectors[0]);
#else
	CrossProduct(ssViewRight, up, ssfwdvector);

	// Right Zero has a nudge forward (10 degrees).
	VectorScale(ssViewRight, 0.985f, ssrightvectors[0]);
#endif
	VectorMA(ssrightvectors[0], 0.174f, ssfwdvector, ssrightvectors[0]);

	// Right One has a big nudge back (30 degrees).
#ifdef SP_GAME
	VectorScale(ss_view_right, 0.866f, ssrightvectors[1]);
#else
	VectorScale(ssViewRight, 0.866f, ssrightvectors[1]);
#endif
	VectorMA(ssrightvectors[1], -0.5f, ssfwdvector, ssrightvectors[1]);

	// Right two has a big nudge forward (30 degrees).
#ifdef SP_GAME
	VectorScale(ss_view_right, 0.866f, ssrightvectors[2]);
#else
	VectorScale(ssViewRight, 0.866f, ssrightvectors[2]);
#endif
	VectorMA(ssrightvectors[2], 0.5f, ssfwdvector, ssrightvectors[2]);

	// Right three has a nudge back (10 degrees).
#ifdef SP_GAME
	VectorScale(ss_view_right, 0.985f, ssrightvectors[3]);
#else
	VectorScale(ssViewRight, 0.985f, ssrightvectors[3]);
#endif
	VectorMA(ssrightvectors[3], -0.174f, ssfwdvector, ssrightvectors[3]);

	// Update the wind.
	// If it is raining, get the windspeed from the rain system rather than the cvar
	if (R_IsRaining() || R_IsPuffing())
	{
#ifdef SP_GAME
		cur_weather_amount = 1.0;
	}
	else
	{
		cur_weather_amount = r_surfaceWeather->value;
#else
		curWeatherAmount = 1.0;
	}
	else
	{
		curWeatherAmount = r_surfaceWeather->value;
#endif
	}

	if (R_GetWindSpeed(targetspeed, nullptr))
	{	// We successfully got a speed from the rain system.
		// Set the windgust to 5, since that looks pretty good.
#ifdef SP_GAME
		targetspeed *= 0.02f;
#else
		targetspeed *= 0.3f;
#endif
		if (targetspeed >= 1.0)
		{
			curWindGust = 300 / targetspeed;
		}
		else
		{
			curWindGust = 0;
		}
	}
	else
	{	// Use the cvar.
		targetspeed = r_windSpeed->value;	// Minimum gust delay, in seconds.
		curWindGust = r_windGust->value;
	}

	if (targetspeed > 0 && curWindGust)
	{
		if (gustLeft > 0)
		{	// We are gusting
			// Add an amount to the target wind speed
			targetspeed *= 1.0 + gustLeft;

			gustLeft -= static_cast<float>(backEnd.refdef.time - lastSSUpdateTime) * WIND_GUST_DECAY;
			if (gustLeft <= 0)
			{
#ifdef SP_GAME
				nextGustTime = backEnd.refdef.time + curWindGust * 1000 * Q_flrand(1.0f, 4.0f);
#else
				nextGustTime = backEnd.refdef.time + curWindGust * 1000 * flrand(1.0f, 4.0f);
#endif
			}
		}
		else if (backEnd.refdef.time >= nextGustTime)
		{	// See if there is another right now
			// Gust next time, mano
#ifdef SP_GAME
			gustLeft = Q_flrand(0.75f, 1.5f);
#else
			gustLeft = flrand(0.75f, 1.5f);
#endif
		}
	}

	// See if there is a weather system that will tell us a windspeed.
	if (R_GetWindVector(retwindvec, nullptr))
	{
		retwindvec[2] = 0;
		VectorScale(retwindvec, -1.0f, retwindvec);
		vectoangles(retwindvec, ang);
	}
	else
	{	// Calculate the target wind vector based off cvars
		ang[YAW] = r_windAngle->value;
	}

	ang[PITCH] = -90.0 + targetspeed;
	if (ang[PITCH] > -45.0)
	{
		ang[PITCH] = -45.0;
	}
	ang[ROLL] = 0;

	if (targetspeed > 0)
	{
		//		ang[YAW] += cos(tr.refdef.time*0.01+flrand(-1.0,1.0))*targetspeed*0.5;
		//		ang[PITCH] += sin(tr.refdef.time*0.01+flrand(-1.0,1.0))*targetspeed*0.5;
	}

	// Get the grass wind vector first
#ifdef SP_GAME
	AngleVectors(ang, target_wind_grass_dir, nullptr, nullptr);
	target_wind_grass_dir[2] -= 1.0;
	//		VectorScale(targetWindGrassDir, targetspeed, targetWindGrassDir);

		// Now get the general wind vector (no pitch)
	ang[PITCH] = 0;
	AngleVectors(ang, target_wind_blow_vect, nullptr, nullptr);
#else
	AngleVectors(ang, targetWindGrassDir, nullptr, nullptr);
	targetWindGrassDir[2] -= 1.0;
	//		VectorScale(targetWindGrassDir, targetspeed, targetWindGrassDir);

		// Now get the general wind vector (no pitch)
	ang[PITCH] = 0;
	AngleVectors(ang, targetWindBlowVect, nullptr, nullptr);
#endif

	// Start calculating a smoothing factor so wind doesn't change abruptly between speeds.
	const float dampfactor = 1.0 - r_windDampFactor->value;	// We must exponent the amount LEFT rather than the amount bled off
	const float dtime = static_cast<float>(backEnd.refdef.time - lastSSUpdateTime) * (1.0 / static_cast<float>(WIND_DAMP_INTERVAL));	// Our dampfactor is geared towards a time interval equal to "1".

	// Note that since there are a finite number of "practical" delta millisecond values possible,
	// the ratio should be initialized into a chart ultimately.
	const float ratio = pow(dampfactor, dtime);

	// Apply this ratio to the windspeed...
	if (fabsf(targetspeed - curWindSpeed) > ratio)
	{
		curWindSpeed = targetspeed - ratio * (targetspeed - curWindSpeed);
	}

	// Use the curWindSpeed to calculate the final target wind vector (with speed)
#ifdef SP_GAME
	VectorScale(target_wind_blow_vect, curWindSpeed, target_wind_blow_vect);
	VectorSubtract(target_wind_blow_vect, cur_wind_blow_vect, diff);
	VectorMA(target_wind_blow_vect, -ratio, diff, cur_wind_blow_vect);

	// Update the grass vector now
	VectorSubtract(target_wind_grass_dir, curWindGrassDir, diff);
	VectorMA(target_wind_grass_dir, -ratio, diff, curWindGrassDir);

	lastSSUpdateTime = backEnd.refdef.time;

	if (fabsf(r_windPointForce->value - cur_wind_point_force) > ratio)
	{// Make sure not to get infinitly small number here
		cur_wind_point_force = r_windPointForce->value - ratio * (r_windPointForce->value - cur_wind_point_force);
	}
	assert(!Q_isnan(cur_wind_point_force));
	if (cur_wind_point_force < 0.01)
	{
		cur_wind_point_active = qfalse;
	}
	else
	{
		cur_wind_point_active = qtrue;
		cur_wind_point[0] = r_windPointX->value;
		cur_wind_point[1] = r_windPointY->value;
		cur_wind_point[2] = 0;
	}

	if (r_surfaceSprites->integer >= 2)
	{
		Com_Printf("Surface sprites Drawn: %d, on %d surfaces\n", totalsurfsprites, sssurfaces);
	}

	totalsurfsprites = 0;
	sssurfaces = 0;
}

/////////////////////////////////////////////
// Surface sprite calculation and drawing.
/////////////////////////////////////////////

constexpr auto FADE_RANGE = 250.0;
#else
	VectorScale(targetWindBlowVect, curWindSpeed, targetWindBlowVect);
	VectorSubtract(targetWindBlowVect, curWindBlowVect, diff);
	VectorMA(targetWindBlowVect, -ratio, diff, curWindBlowVect);

	// Update the grass vector now
	VectorSubtract(targetWindGrassDir, curWindGrassDir, diff);
	VectorMA(targetWindGrassDir, -ratio, diff, curWindGrassDir);

	lastSSUpdateTime = backEnd.refdef.time;

	if (fabsf(r_windPointForce->value - curWindPointForce) > ratio)
	{// Make sure not to get infinitly small number here
		curWindPointForce = r_windPointForce->value - ratio * (r_windPointForce->value - curWindPointForce);
	}
	if (curWindPointForce < 0.01)
	{
		curWindPointActive = qfalse;
	}
	else
	{
		curWindPointActive = qtrue;
		curWindPoint[0] = r_windPointX->value;
		curWindPoint[1] = r_windPointY->value;
		curWindPoint[2] = 0;
	}

	if (r_surfaceSprites->integer >= 2)
	{
		ri.Printf(PRINT_ALL, "Surfacesprites Drawn: %d, on %d surfaces\n", totalsurfsprites, sssurfaces);
	}

	totalsurfsprites = 0;
	sssurfaces = 0;
}

/////////////////////////////////////////////
// Surface sprite calculation and drawing.
/////////////////////////////////////////////

constexpr auto FADE_RANGE = 300.0;
#endif
constexpr auto WINDPOINT_RADIUS = 750.0;

float ss_vert_alpha[SHADER_MAX_VERTEXES];
float ss_vert_wind_force[SHADER_MAX_VERTEXES];
vec2_t ss_vert_wind_dir[SHADER_MAX_VERTEXES];

qboolean ss_additive_transparency = qfalse;
qboolean ss_using_fog = qfalse;

// Grass wind and bending (2026-10-26).
// r_grassWind: sway + gusts rolling across all grass (0 = old look; ssWindIdle sway alone was too small to see).
// r_grassPush: grass bends away from players, NPCs, bots and creatures (the ghoul2 models in the scene; 0 = off).
// r_grassPushRadius scales the bend radius (32 units at model scale 1).
extern cvar_t* r_grassWind;
extern cvar_t* r_grassPush;
extern cvar_t* r_grassPushRadius;

// Grass force waves (2026-10-27): the cgame sends grass_wave (renderer command, tr_init.cpp) when someone uses force
// push, pull or repulse, and a wave runs out from them through the grass, flattens it and lets it spring back.
// r_grassForceWave scales it (up to 2, 0 = off). Same numbers as surface_sprites.glsl in rend2.
extern cvar_t* r_grassForceWave;

// Grass cutting (2026-11-02): a saber swing cuts the grass to stubble (tr_grasscut.h, the same grid as rend2)
#ifdef SP_GAME
#define GRASSCUT_CVAR_GET(name, value) ri.Cvar_Get(name, value, CVAR_ARCHIVE_ND)
#else
#define GRASSCUT_CVAR_GET(name, value) ri.Cvar_Get(name, value, CVAR_ARCHIVE_ND, "")
#endif
#define GRASSCUT_RI ri.
#include "rd-common/tr_grasscut.h"

// Grass cutting, plant models: tr_bsp.cpp hands over the main world: its entity lump lists the plant models, and baked
// plants whose entities were stripped come from its triangle surfaces with a plant shader (tr_grasscut.h)
void R_GrassCutWorldPlants(const char* entities, const int length, const world_t* world)
{
	R_GrassCutLoadPlants(entities, length);
	for (int i = 0; i < world->numsurfaces; i++)
	{
		const msurface_t* surf = &world->surfaces[i];
		if (!surf->shader || !surf->data)
		{
			continue;
		}
		if (surf->shader->grassCutPlant && *surf->data == SF_TRIANGLES)
		{
			const srfTriangles_t* tri = reinterpret_cast<const srfTriangles_t*>(surf->data);
			R_GrassCutAddPlantSurface(tri->bounds[0], tri->bounds[1], surf->shader->index);
		}
		bool grass = false;	// surface-sprite grass: cuts over it fizz (R_GrassCutOnGrass)
		for (int s = 0; s < surf->shader->numUnfoggedPasses && !grass; s++)
		{
			grass = surf->shader->stages[s].ss != nullptr;
		}
		if (!grass)
		{
			continue;
		}
		if (*surf->data == SF_TRIANGLES)
		{
			const srfTriangles_t* tri = reinterpret_cast<const srfTriangles_t*>(surf->data);
			R_GrassCutAddGrassSurface(tri->bounds[0], tri->bounds[1]);
		}
		else if (*surf->data == SF_GRID)
		{
			const srfGridMesh_t* grid = reinterpret_cast<const srfGridMesh_t*>(surf->data);
			R_GrassCutAddGrassSurface(grid->meshBounds[0], grid->meshBounds[1]);
		}
		else if (*surf->data == SF_FACE)
		{
			const srfSurfaceFace_t* face = reinterpret_cast<const srfSurfaceFace_t*>(surf->data);
			vec3_t bounds[2];
			ClearBounds(bounds[0], bounds[1]);
			for (int p = 0; p < face->numPoints; p++)
			{
				AddPointToBounds(face->points[p], bounds[0], bounds[1]);
			}
			R_GrassCutAddGrassSurface(bounds[0], bounds[1]);
		}
	}
	R_GrassCutFinishPlantSurfaces();
#ifdef _DEBUG
	GRASSCUT_RI Printf(PRINT_DEVELOPER, "grass cut: %d plant models, %d grass surfaces\n", grassCutNumPlants, grassCutNumGrass);
#endif
}
// Grass cutting, plant models (rd-common tr_grasscut_plant.h): tr_shade.cpp calls this for a plant shader before the
// deforms. While anything is cut, the vertices of plants in cut cells move (fall, lie, stubble, regrow) and the cut parts
// glow like embers (vertex colours): the world's plants and plain md3 plant entities (misc_model_static / breakable,
// their vertices are in model space and go through the grid in world space), never ghoul2 models. Nothing is done while
// nothing is cut.
void RB_GrassCutPlants()
{
	const trRefEntity_t* ent = backEnd.currentEntity;
	if (!ent || backEnd.refdef.rdflags & RDF_NOWORLDMODEL)
	{
		return;
	}
	const bool world = ent == &tr.worldEntity;
	if (!world && (ent->e.reType != RT_MODEL || R_GetModelByHandle(ent->e.hModel)->type != MOD_MESH))
	{	// not a plain md3 (the cgame hands every entity a ghoul2 list, so ask the model)
		return;
	}
	const float now = static_cast<float>(backEnd.refdef.time) * 0.001f;
	if (!R_GrassCutFrame(now))
	{
		return;
	}
	const float regrow = R_GrassCutRegrowTime();
	static float nearPlants[GRASSCUT_MAX_NEAR][4];
	static int numNearPlants = 0, nearTime = -1;
	if (nearTime != backEnd.refdef.time)
	{	// the plants near the cuts, once a frame
		nearTime = backEnd.refdef.time;
		numNearPlants = R_GrassCutNearPlants(nearPlants);
	}
	const float* org = backEnd.ori.origin;
	vec3_t axis[3];
	float axisScale[3] = { 1.0f, 1.0f, 1.0f };
	for (int k = 0; k < 3; k++)
	{	// the model's axes can be scaled (modelscale), they stay at right angles
		VectorCopy(backEnd.ori.axis[k], axis[k]);
		const float len2 = DotProduct(axis[k], axis[k]);
		axisScale[k] = len2 > 0.0001f ? 1.0f / len2 : 0.0f;
	}
	for (int i = 0; i < tess.numVertexes; i++)
	{
		float rest[3], out[3], ember;
		if (world)
		{
			VectorCopy(tess.xyz[i], rest);
		}
		else
		{
			for (int k = 0; k < 3; k++)
			{
				rest[k] = org[k] + tess.xyz[i][0] * axis[0][k] + tess.xyz[i][1] * axis[1][k] + tess.xyz[i][2] * axis[2][k];
			}
		}
		if (!R_GrassCutPlantVertex(rest, now, regrow, nearPlants, numNearPlants, out, &ember))
		{
			continue;
		}
		if (world)
		{
			VectorCopy(out, tess.xyz[i]);
		}
		else
		{
			vec3_t d;
			VectorSubtract(out, org, d);
			for (int k = 0; k < 3; k++)
			{
				tess.xyz[i][k] = DotProduct(d, axis[k]) * axisScale[k];
			}
		}
		if (ember > 0.0f)
		{
			byte* c = tess.vertexColors[i];
			c[0] = static_cast<byte>(c[0] + (255.0f - c[0]) * ember);
			c[1] = static_cast<byte>(c[1] + (110.0f - c[1]) * ember);
			c[2] = static_cast<byte>(c[2] + (20.0f - c[2]) * ember);
		}
	}
}

constexpr int GRASS_MAX_WAVES = 4;
constexpr float GRASS_WAVE_SPEED = 1400.0f;	// units a second
constexpr float GRASS_WAVE_SETTLE = 1.6f;	// seconds until the grass stands still again
constexpr float GRASS_WAVE_BELOW = 160.0f;	// grass this far below / above the user's origin is reached
constexpr float GRASS_WAVE_ABOVE = 96.0f;

struct grassWave_t
{
	int time;		// cg.time when it started
	float org[3];
	float dir[2];	// flat direction of a push or pull
	int type;		// 0 push (cone, away), 1 pull (cone, toward), 2 repulse (all round, away)
	float range;
	float age;		// seconds since it started, this frame
};

static grassWave_t grass_waves[GRASS_MAX_WAVES];
static int grass_num_waves = 0;
static int grass_wave_time = -1;
static int grass_num_active_waves = 0;
static int grass_local_waves[GRASS_MAX_WAVES];	// waves that can reach the surface being drawn
static int grass_num_local_waves = 0;

void R_GrassAddWave(const int time, const float* org, const float* dir, const int type, const float range)
{
	if (type == 3)
	{	// a saber swing cutting the grass (tr_grasscut.h)
		R_GrassCutFromCommand(time, org);
		return;
	}
	int slot = grass_num_waves;
	if (slot == GRASS_MAX_WAVES)
	{	// replace the oldest
		slot = 0;
		for (int i = 1; i < GRASS_MAX_WAVES; i++)
		{
			if (grass_waves[i].time < grass_waves[slot].time)
			{
				slot = i;
			}
		}
	}
	else
	{
		grass_num_waves++;
	}

	grassWave_t* w = &grass_waves[slot];
	w->time = time;
	VectorCopy(org, w->org);
	w->type = type >= 0 && type <= 2 ? type : 0;
	const float len = sqrtf(dir[0] * dir[0] + dir[1] * dir[1]);
	if (len > 0.001f)
	{
		w->dir[0] = dir[0] / len;
		w->dir[1] = dir[1] / len;
	}
	else
	{	// no flat direction (looking straight up or down): all round
		w->dir[0] = 1.0f;
		w->dir[1] = 0.0f;
		w->type = w->type == 1 ? 1 : 2;
	}
	w->range = range < 64.0f ? 64.0f : range > 2048.0f ? 2048.0f : range;
	w->age = 0.0f;
	grass_wave_time = -1;
}

// Once a frame: drops finished waves (and ones from before a map change or restart, when cg.time starts again).
static void RB_GrassGatherWaves()
{
	const int now = backEnd.refdef.time;
	if (grass_wave_time == now)
	{
		return;
	}
	grass_wave_time = now;

	for (int i = 0; i < grass_num_waves;)
	{
		grassWave_t* w = &grass_waves[i];
		const float age = static_cast<float>(now - w->time) * 0.001f;
		if (now < w->time - 250 || age > w->range / GRASS_WAVE_SPEED + GRASS_WAVE_SETTLE)
		{
			grass_waves[i] = grass_waves[--grass_num_waves];
			continue;
		}
		w->age = age;
		i++;
	}

	grass_num_active_waves = grass_num_waves;
	if (!r_grassForceWave || r_grassForceWave->value <= 0.0f || backEnd.refdef.rdflags & RDF_NOWORLDMODEL)
	{
		grass_num_active_waves = 0;
	}
}

// Bends the top of one blade (loc2) in the waves passing it.
static void RB_GrassWaveBend(const vec3_t loc, vec3_t loc2, const float h)
{
	float bx = 0.0f, by = 0.0f, bz = 0.0f;
	for (int i = 0; i < grass_num_local_waves; i++)
	{
		const grassWave_t* w = &grass_waves[grass_local_waves[i]];
		const float dz = loc[2] - w->org[2];
		if (dz < -GRASS_WAVE_BELOW || dz > GRASS_WAVE_ABOVE)
		{
			continue;
		}
		const float dx = loc[0] - w->org[0];
		const float dy = loc[1] - w->org[1];
		const float d2 = dx * dx + dy * dy;
		const float r2 = w->range * w->range;
		if (d2 >= r2)
		{
			continue;
		}
		const float d = sqrtf(d2);
		float ux, uy;
		if (d > 0.5f)
		{
			ux = dx / d;
			uy = dy / d;
		}
		else
		{
			const float a = loc[0] * 12.9898f + loc[1] * 78.233f;
			ux = cosf(a);
			uy = sinf(a);
		}

		float cone = 1.0f;
		if (w->type != 2 && d > 32.0f)
		{	// push and pull: a cone in front of the user
			cone = (ux * w->dir[0] + uy * w->dir[1] - 0.35f) / 0.4f;
			if (cone <= 0.0f)
			{
				continue;
			}
			if (cone > 1.0f)
			{
				cone = 1.0f;
			}
			cone = cone * cone * (3.0f - 2.0f * cone);
		}

		const float tp = w->age - d / GRASS_WAVE_SPEED;	// seconds since the wave front passed this blade
		if (tp <= 0.0f)
		{
			continue;
		}
		// flattened at once, then it springs back with a little overshoot
		const float ramp = tp < 0.06f ? tp / 0.06f : 1.0f;
		const float s = ramp * expf(-2.2f * tp) * cosf(tp * 3.5f) * cone * (1.0f - d2 / r2);
		const float sd = w->type == 1 ? -s : s;
		bx += ux * sd;
		by += uy * sd;
		bz += fabsf(s);
	}
	if (bz <= 0.0f)
	{
		return;
	}

	const float len = sqrtf(bx * bx + by * by);
	if (len > 1.0f)
	{
		bx /= len;
		by /= len;
	}
	if (bz > 1.0f)
	{
		bz = 1.0f;
	}
	float strength = r_grassForceWave->value;
	if (strength > 2.0f)
	{
		strength = 2.0f;
	}
	loc2[0] += bx * h * 1.2f * strength;
	loc2[1] += by * h * 1.2f * strength;
	loc2[2] -= bz * h * 0.7f * strength;
	if (loc2[2] < loc[2] + h * 0.1f)
	{
		loc2[2] = loc[2] + h * 0.1f;
	}
}

constexpr int GRASS_MAX_PUSHERS = 32;
constexpr float GRASS_PUSH_RADIUS = 32.0f;
constexpr float GRASS_PUSH_RANGE = 2048.0f;

static vec4_t grass_pushers[GRASS_MAX_PUSHERS];	// x, y, z (model origin), radius
static int grass_num_pushers = 0;
static int grass_pusher_time = -1;
static const trRefEntity_t* grass_pusher_ents = nullptr;
static int grass_pusher_num_ents = -1;
static int grass_local[GRASS_MAX_PUSHERS];		// pushers near the surface being drawn
static int grass_num_local = 0;

static void RB_GrassGatherPushers()
{
	if (grass_pusher_time == backEnd.refdef.time && grass_pusher_ents == backEnd.refdef.entities
		&& grass_pusher_num_ents == backEnd.refdef.num_entities)
	{
		return;
	}
	grass_pusher_time = backEnd.refdef.time;
	grass_pusher_ents = backEnd.refdef.entities;
	grass_pusher_num_ents = backEnd.refdef.num_entities;
	grass_num_pushers = 0;

	if (!r_grassPush || r_grassPush->value <= 0.0f || !r_grassPushRadius || backEnd.refdef.rdflags & RDF_NOWORLDMODEL)
	{
		return;
	}

	float dists[GRASS_MAX_PUSHERS];
	for (int i = 0; i < backEnd.refdef.num_entities; i++)
	{
		const trRefEntity_t* ent = &backEnd.refdef.entities[i];
		if (ent->e.reType != RT_MODEL || ent->e.renderfx & RF_FIRST_PERSON || !ent->e.ghoul2
			|| !G2API_HaveWeGhoul2Models(*((CGhoul2Info_v*)ent->e.ghoul2)))
		{
			continue;
		}

		vec3_t delta;
		VectorSubtract(ent->e.origin, backEnd.viewParms.ori.origin, delta);
		const float dist = VectorLengthSquared(delta);
		if (dist > GRASS_PUSH_RANGE * GRASS_PUSH_RANGE)
		{
			continue;
		}

		float scale = ent->e.modelScale[0] > 0.0f ? ent->e.modelScale[0] : 1.0f;
		if (scale > 4.0f)
		{
			scale = 4.0f;
		}
		const float radius = GRASS_PUSH_RADIUS * scale * r_grassPushRadius->value;
		if (radius < 1.0f)
		{
			continue;
		}

		// keep the ones nearest the camera
		int slot = grass_num_pushers;
		if (slot == GRASS_MAX_PUSHERS)
		{
			slot = 0;
			for (int j = 1; j < GRASS_MAX_PUSHERS; j++)
			{
				if (dists[j] > dists[slot])
				{
					slot = j;
				}
			}
			if (dist >= dists[slot])
			{
				continue;
			}
		}
		else
		{
			grass_num_pushers++;
		}
		VectorCopy(ent->e.origin, grass_pushers[slot]);
		grass_pushers[slot][3] = radius;
		dists[slot] = dist;
	}
}

// Picks the pushers that can reach this surface, so grass far from everyone costs nothing.
static void RB_GrassLocalPushers(const shaderCommands_t* input)
{
	grass_num_local = 0;
	grass_num_local_waves = 0;
	RB_GrassGatherPushers();
	RB_GrassGatherWaves();
	if ((!grass_num_pushers && !grass_num_active_waves) || backEnd.currentEntity != &tr.worldEntity || input->numVertexes <= 0)
	{
		return;
	}

	vec3_t mins, maxs;
	VectorCopy(input->xyz[0], mins);
	VectorCopy(input->xyz[0], maxs);
	for (int i = 1; i < input->numVertexes; i++)
	{
		for (int k = 0; k < 3; k++)
		{
			if (input->xyz[i][k] < mins[k])
				mins[k] = input->xyz[i][k];
			if (input->xyz[i][k] > maxs[k])
				maxs[k] = input->xyz[i][k];
		}
	}

	for (int i = 0; i < grass_num_pushers; i++)
	{
		const float* p = grass_pushers[i];
		const float r = p[3];
		if (p[0] + r < mins[0] || p[0] - r > maxs[0] || p[1] + r < mins[1] || p[1] - r > maxs[1]
			|| p[2] - 2.25f * r > maxs[2] || p[2] + 1.25f * r < mins[2])
		{
			continue;
		}
		grass_local[grass_num_local++] = i;
	}

	for (int i = 0; i < grass_num_active_waves; i++)
	{
		const grassWave_t* w = &grass_waves[i];
		const float cx = w->org[0] < mins[0] ? mins[0] : w->org[0] > maxs[0] ? maxs[0] : w->org[0];
		const float cy = w->org[1] < mins[1] ? mins[1] : w->org[1] > maxs[1] ? maxs[1] : w->org[1];
		const float ex = w->org[0] - cx;
		const float ey = w->org[1] - cy;
		if (ex * ex + ey * ey > w->range * w->range || w->org[2] - GRASS_WAVE_BELOW > maxs[2]
			|| w->org[2] + GRASS_WAVE_ABOVE < mins[2])
		{
			continue;
		}
		grass_local_waves[grass_num_local_waves++] = i;
	}
}

// Moves the top of one blade (loc2): default sway, then away from anyone standing in it.
static void RB_GrassBend(const vec3_t loc, vec3_t loc2, const float height, const int hangdown)
{
	if (hangdown)
	{
		return;
	}
	const float h = fabsf(height);

	if (r_grassWind && r_grassWind->value > 0.0f)
	{	// on all grass, also grass with its own ssWind / ssWindIdle (that sway was too small to see)
		const float t = static_cast<float>(backEnd.refdef.time);
		const float w = r_grassWind->value;
		const float angle = (loc[0] + loc[1]) * 0.02f + t * 0.0015f;
		const float sway = h * 0.12f * w;
		loc2[0] += cosf(angle) * sway;
		loc2[1] += sinf(angle) * sway;
		// gusts rolling across the field, the blades flutter while a gust passes
		const float gust = 0.5f + 0.5f * sinf(t * 0.0009f - (loc[0] * 0.8f + loc[1] * 0.6f) * 0.006f);
		const float lean = h * w * gust * gust * (0.45f + 0.06f * sinf(t * 0.006f + (loc[0] + loc[1]) * 0.05f));
		loc2[0] += 0.8f * lean;
		loc2[1] += 0.6f * lean;
		loc2[2] -= 0.3f * lean;
	}

	if (grass_num_local_waves)
	{
		RB_GrassWaveBend(loc, loc2, h);
	}

	if (!grass_num_local)
	{
		return;
	}

	float bx = 0.0f, by = 0.0f, bz = 0.0f;
	for (int i = 0; i < grass_num_local; i++)
	{
		const float* p = grass_pushers[grass_local[i]];
		const float r = p[3];
		const float dz = loc[2] - p[2];
		if (dz < -2.25f * r || dz > 1.25f * r)
		{
			continue;
		}
		const float dx = loc[0] - p[0];
		const float dy = loc[1] - p[1];
		const float d2 = dx * dx + dy * dy;
		if (d2 >= r * r)
		{
			continue;
		}
		const float d = sqrtf(d2);
		float s = 1.0f - d / r;
		s = s * s * (3.0f - 2.0f * s);
		if (d > 0.5f)
		{
			bx += dx / d * s;
			by += dy / d * s;
		}
		else
		{	// right underfoot: fall over in a direction picked by the blade's spot
			const float a = loc[0] * 12.9898f + loc[1] * 78.233f;
			bx += cosf(a) * s;
			by += sinf(a) * s;
		}
		bz += s;
	}
	if (bz <= 0.0f)
	{
		return;
	}

	const float len = sqrtf(bx * bx + by * by);
	if (len > 1.0f)
	{
		bx /= len;
		by /= len;
	}
	if (bz > 1.0f)
	{
		bz = 1.0f;
	}
	float strength = r_grassPush->value;
	if (strength > 2.0f)
	{
		strength = 2.0f;
	}
	loc2[0] += bx * h * 0.9f * strength;
	loc2[1] += by * h * 0.9f * strength;
	loc2[2] -= bz * h * 0.6f * strength;
	if (loc2[2] < loc[2] + h * 0.1f)
	{
		loc2[2] = loc[2] + h * 0.1f;
	}
}

// Grass cutting (2026-11-02, tr_grasscut.h): a cut blade is drawn as stubble up to the cut (its top glows like an ember
// for 2 s with cg_grassCutFx 1), and its cut-off top as a clipping that falls over, lies and fades.
static bool grass_cut_active = false;
static float grass_cut_now = 0.0f;
static float grass_cut_regrow = 60.0f;

static void RB_GrassCutBlade(const vec3_t loc, vec3_t loc2, const float height, const vec3_t right, color4ub_t color, vec2_t fog)
{
	float keep, keepCut, age;
	if (!R_GrassCutBlade(loc, height, grass_cut_now, grass_cut_regrow, &keep, &keepCut, &age))
	{
		return;
	}

	float clip[4][3], clipAlpha;
	if (R_GrassCutClipping(loc, loc2, right, keepCut, age, clip, &clipAlpha))
	{
		float points[16];
		for (int i = 0; i < 4; i++)
		{
			points[i * 4] = clip[i][0];
			points[i * 4 + 1] = clip[i][1];
			points[i * 4 + 2] = clip[i][2];
			points[i * 4 + 3] = 0;
		}
		color4ub_t clipColor;
		clipColor[0] = color[0];
		clipColor[1] = color[1];
		clipColor[2] = color[2];
		clipColor[3] = static_cast<byte>(color[3] * clipAlpha);
		SQuickSprite.Add(points, clipColor, fog);
	}

	for (int k = 0; k < 3; k++)
	{
		loc2[k] = loc[k] + (loc2[k] - loc[k]) * keep;
	}
	const float e = R_GrassCutEmber(age);
	if (e > 0.0f)
	{
		color[0] = static_cast<byte>(color[0] + (255 - color[0]) * e);
		color[1] = static_cast<byte>(color[1] * (1.0f - 0.55f * e));
		color[2] = static_cast<byte>(color[2] * (1.0f - 0.9f * e));
	}
}

/////////////////////////////////////////////
// Vertical surface sprites

static void RB_VerticalSurfaceSprite(vec3_t loc, const float width, const float height, const byte light, const byte alpha, const float wind, const float windidle, vec2_t fog, const int hangdown, vec2_t skew, const bool flattened)
{
	vec3_t loc2{}, right{};
	float windsway = 0.0f;
	float points[16]{};
	color4ub_t color{};

	const float angle = (loc[0] + loc[1]) * 0.02 + RB_SMP(refdef, tr.refdef).time * 0.0015;

	if (windidle > 0.0)
	{
		windsway = height * windidle * 0.075;
		loc2[0] = loc[0] + skew[0] + cos(angle) * windsway;
		loc2[1] = loc[1] + skew[1] + sin(angle) * windsway;

		if (hangdown)
		{
			loc2[2] = loc[2] - height;
		}
		else
		{
			loc2[2] = loc[2] + height;
		}
	}
	else
	{
		loc2[0] = loc[0] + skew[0];
		loc2[1] = loc[1] + skew[1];
		if (hangdown)
		{
			loc2[2] = loc[2] - height;
		}
		else
		{
			loc2[2] = loc[2] + height;
		}
	}

	if (wind > 0.0 && curWindSpeed > 0.001)
	{
		windsway = height * wind * 0.075;

		// Add the angle
		VectorMA(loc2, height * wind, curWindGrassDir, loc2);
		// Bob up and down
		if (curWindSpeed < 40.0)
		{
			windsway *= curWindSpeed * (1.0 / 100.0);
		}
		else
		{
			windsway *= 0.4f;
		}
		loc2[2] += sin(angle * 2.5) * windsway;
	}

	RB_GrassBend(loc, loc2, height, hangdown);

	if (flattened)
	{
		right[0] = sin(DEG2RAD(loc[0])) * width;
		right[1] = cos(DEG2RAD(loc[0])) * height;
		right[2] = 0.0f;
	}
	else
	{
		VectorScale(ssrightvectors[rightvectorcount], width * 0.5, right);
	}

	color[0] = light;
	color[1] = light;
	color[2] = light;
	color[3] = alpha;

	if (grass_cut_active && !hangdown)
	{
		RB_GrassCutBlade(loc, loc2, height, right, color, fog);
	}

	// Bottom right
//	VectorAdd(loc, right, point);
	points[0] = loc[0] + right[0];
	points[1] = loc[1] + right[1];
	points[2] = loc[2] + right[2];
	points[3] = 0;

	// Top right
//	VectorAdd(loc2, right, point);
	points[4] = loc2[0] + right[0];
	points[5] = loc2[1] + right[1];
	points[6] = loc2[2] + right[2];
	points[7] = 0;

	// Top left
//	VectorSubtract(loc2, right, point);
	points[8] = loc2[0] - right[0] + ssfwdvector[0] * width * 0.2;
	points[9] = loc2[1] - right[1] + ssfwdvector[1] * width * 0.2;
	points[10] = loc2[2] - right[2];
	points[11] = 0;

	// Bottom left
//	VectorSubtract(loc, right, point);
	points[12] = loc[0] - right[0];
	points[13] = loc[1] - right[1];
	points[14] = loc[2] - right[2];
	points[15] = 0;

	// Add the sprite to the render list.
	SQuickSprite.Add(points, color, fog);
}

static void RB_VerticalSurfaceSpriteWindPoint(vec3_t loc, const float width, const float height, const byte light,
	const byte alpha, const float wind, const float windidle, vec2_t fog,
	const int hangdown, vec2_t skew, vec2_t winddiff, float windforce, const bool flattened)
{
	vec3_t loc2{}, right{};
	float points[16]{};
	color4ub_t color{};

	if (windforce > 1)
		windforce = 1;

	//	wind += 1.0-windforce;

	const float angle = (loc[0] + loc[1]) * 0.02 + RB_SMP(refdef, tr.refdef).time * 0.0015;

	if (curWindSpeed < 80.0)
	{
		const float windsway = height * windidle * 0.1 * (1.0 + windforce);
		loc2[0] = loc[0] + skew[0] + cos(angle) * windsway;
		loc2[1] = loc[1] + skew[1] + sin(angle) * windsway;
	}
	else
	{
		loc2[0] = loc[0] + skew[0];
		loc2[1] = loc[1] + skew[1];
	}
	if (hangdown)
	{
		loc2[2] = loc[2] - height;
	}
	else
	{
		loc2[2] = loc[2] + height;
	}

	if (curWindSpeed > 0.001)
	{
		// Add the angle
		VectorMA(loc2, height * wind, curWindGrassDir, loc2);
	}

	loc2[0] += height * winddiff[0] * windforce;
	loc2[1] += height * winddiff[1] * windforce;
	loc2[2] -= height * windforce * (0.75 + 0.15 * sin((RB_SMP(refdef, tr.refdef).time + 500 * windforce) * 0.01));

	RB_GrassBend(loc, loc2, height, hangdown);

	if (flattened)
	{
		right[0] = sin(DEG2RAD(loc[0])) * width;
		right[1] = cos(DEG2RAD(loc[0])) * height;
		right[2] = 0.0f;
	}
	else
	{
		VectorScale(ssrightvectors[rightvectorcount], width * 0.5, right);
	}

	color[0] = light;
	color[1] = light;
	color[2] = light;
	color[3] = alpha;

	if (grass_cut_active && !hangdown)
	{
		RB_GrassCutBlade(loc, loc2, height, right, color, fog);
	}

	// Bottom right
//	VectorAdd(loc, right, point);
	points[0] = loc[0] + right[0];
	points[1] = loc[1] + right[1];
	points[2] = loc[2] + right[2];
	points[3] = 0;

	// Top right
//	VectorAdd(loc2, right, point);
	points[4] = loc2[0] + right[0];
	points[5] = loc2[1] + right[1];
	points[6] = loc2[2] + right[2];
	points[7] = 0;

	// Top left
//	VectorSubtract(loc2, right, point);
	points[8] = loc2[0] - right[0] + ssfwdvector[0] * width * 0.15;
	points[9] = loc2[1] - right[1] + ssfwdvector[1] * width * 0.15;
	points[10] = loc2[2] - right[2];
	points[11] = 0;

	// Bottom left
//	VectorSubtract(loc, right, point);
	points[12] = loc[0] - right[0];
	points[13] = loc[1] - right[1];
	points[14] = loc[2] - right[2];
	points[15] = 0;

	// Add the sprite to the render list.
	SQuickSprite.Add(points, color, fog);
}

static void RB_DrawVerticalSurfaceSprites(shaderStage_t* stage, shaderCommands_t* input)
{
	int curindex = 0, curvert = 0;
	vec3_t dist;
	float triarea = 0.0f;
	vec2_t vec1_to2{}, vec1_to3{};

	float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
	float l1 = 0.0f, l2 = 0.0f, l3 = 0.0f;
	vec2_t fog1{}, fog2{}, fog3{};
	vec2_t winddiff1{}, winddiff2{}, winddiff3{};
	float  windforce1 = 0.0f, windforce2 = 0.0f, windforce3 = 0.0f;

	float posi = 0.0f, posj = 0.0f;
	float step = 0.0f;
	float fa = 0.0f, fb = 0.0f, fc = 0.0f;

	float width = 0.0f, height = 0.0f;
	float alpha = 0.0f, alphapos = 0.0f, thisspritesfadestart = 0.0f, light = 0.0f;

	byte randomindex2 = 0;

	vec2_t skew = { 0,0 };
	vec2_t fogv{};
	vec2_t winddiffv{};
	float windforce = 0;
#ifdef SP_GAME
	auto usewindpoint = static_cast<qboolean>(!!(cur_wind_point_active && stage->ss->wind > 0));
#else
	auto usewindpoint = static_cast<qboolean>(!!(curWindPointActive && stage->ss->wind > 0));
#endif

	float cutdist = stage->ss->fadeMax * rangescalefactor, cutdist2 = cutdist * cutdist;
	float fadedist = stage->ss->fadeDist * rangescalefactor, fadedist2 = fadedist * fadedist;

	assert(cutdist2 != fadedist2);
	float inv_fadediff = 1.0 / (cutdist2 - fadedist2);

	// The faderange is the fraction amount it takes for these sprites to fade out, assuming an ideal fade range of 250
	float faderange = FADE_RANGE / (cutdist - fadedist);

	if (faderange > 1.0)
	{	// Don't want to force a new fade_rand
		faderange = 1.0;
	}

	RB_GrassLocalPushers(input);
	grass_cut_now = static_cast<float>(backEnd.refdef.time) * 0.001f;
	grass_cut_active = backEnd.currentEntity == &tr.worldEntity && !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL)
		&& R_GrassCutFrame(grass_cut_now);
	grass_cut_regrow = R_GrassCutRegrowTime();

	// Quickly calc all the alphas and windstuff for each vertex
	for (curvert = 0; curvert < input->numVertexes; curvert++)
	{
#ifdef SP_GAME
		VectorSubtract(ss_view_origin, input->xyz[curvert], dist);
#else
		VectorSubtract(ssViewOrigin, input->xyz[curvert], dist);
#endif
		ss_vert_alpha[curvert] = 1.0 - (VectorLengthSquared(dist) - fadedist2) * inv_fadediff;
	}

	// Wind only needs initialization once per tess.
	if (usewindpoint && !tess.SSInitializedWind)
	{
		for (curvert = 0; curvert < input->numVertexes; curvert++)
		{	// Calc wind at each point
#ifdef SP_GAME
			dist[0] = input->xyz[curvert][0] - cur_wind_point[0];
			dist[1] = input->xyz[curvert][1] - cur_wind_point[1];
#else
			dist[0] = input->xyz[curvert][0] - curWindPoint[0];
			dist[1] = input->xyz[curvert][1] - curWindPoint[1];
#endif
			step = dist[0] * dist[0] + dist[1] * dist[1];	// dist squared

			if (step >= (float)(WINDPOINT_RADIUS * WINDPOINT_RADIUS))
			{	// No wind
				ss_vert_wind_dir[curvert][0] = 0;
				ss_vert_wind_dir[curvert][1] = 0;
				ss_vert_wind_force[curvert] = 0;		// Should be < 1
			}
			else
			{
				if (step < 1)
				{	// Don't want to divide by zero
					ss_vert_wind_dir[curvert][0] = 0;
					ss_vert_wind_dir[curvert][1] = 0;
#ifdef SP_GAME
					ss_vert_wind_force[curvert] = cur_wind_point_force * stage->ss->wind;
#else
					ss_vert_wind_force[curvert] = curWindPointForce * stage->ss->wind;
#endif
				}
				else
				{
					step = Q_rsqrt(step);		// Equals 1 over the distance.
					ss_vert_wind_dir[curvert][0] = dist[0] * step;
					ss_vert_wind_dir[curvert][1] = dist[1] * step;
					step = 1.0 - 1.0 / (step * WINDPOINT_RADIUS);	// 1- (dist/maxradius) = a scale from 0 to 1 linearly dropping off
#ifdef SP_GAME
					ss_vert_wind_force[curvert] = cur_wind_point_force * stage->ss->wind * step;	// *step means divide by the distance.
#else
					ss_vert_wind_force[curvert] = curWindPointForce * stage->ss->wind * step;	// *step means divide by the distance.
#endif
				}
			}
		}
		tess.SSInitializedWind = qtrue;
	}

	for (curindex = 0; curindex < input->numIndexes - 2; curindex += 3)
	{
		vec3_t v3;
		vec3_t v2;
		vec3_t v1;
		curvert = input->indexes[curindex];
		VectorCopy(input->xyz[curvert], v1);
		if (stage->ss->facing)
		{	// Hang down
			if (input->normal[curvert][2] > -0.5)
			{
				continue;
			}
		}
		else
		{	// Point up
			if (input->normal[curvert][2] < 0.5)
			{
				continue;
			}
		}
		l1 = input->vertexColors[curvert][2];
		a1 = ss_vert_alpha[curvert];
		fog1[0] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1));
		fog1[1] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1) + 1);
		winddiff1[0] = ss_vert_wind_dir[curvert][0];
		winddiff1[1] = ss_vert_wind_dir[curvert][1];
		windforce1 = ss_vert_wind_force[curvert];

		curvert = input->indexes[curindex + 1];
		VectorCopy(input->xyz[curvert], v2);
		if (stage->ss->facing)
		{	// Hang down
			if (input->normal[curvert][2] > -0.5)
			{
				continue;
			}
		}
		else
		{	// Point up
			if (input->normal[curvert][2] < 0.5)
			{
				continue;
			}
		}
		l2 = input->vertexColors[curvert][2];
		a2 = ss_vert_alpha[curvert];
#ifdef SP_GAME
		fog2[0] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1));
		fog2[1] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1) + 1);
#else
		fog2[0] = *((float*)tess.svars.texcoords[0] + (static_cast<size_t>(curvert) << 1));
		fog2[1] = *((float*)tess.svars.texcoords[0] + (static_cast<size_t>(curvert) << 1) + 1);
#endif
		winddiff2[0] = ss_vert_wind_dir[curvert][0];
		winddiff2[1] = ss_vert_wind_dir[curvert][1];
		windforce2 = ss_vert_wind_force[curvert];

		curvert = input->indexes[curindex + 2];
		VectorCopy(input->xyz[curvert], v3);
		if (stage->ss->facing)
		{	// Hang down
			if (input->normal[curvert][2] > -0.5)
			{
				continue;
			}
		}
		else
		{	// Point up
			if (input->normal[curvert][2] < 0.5)
			{
				continue;
			}
		}
		l3 = input->vertexColors[curvert][2];
		a3 = ss_vert_alpha[curvert];
		fog3[0] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1));
		fog3[1] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1) + 1);
		winddiff3[0] = ss_vert_wind_dir[curvert][0];
		winddiff3[1] = ss_vert_wind_dir[curvert][1];
		windforce3 = ss_vert_wind_force[curvert];

		if (a1 <= 0.0 && a2 <= 0.0 && a3 <= 0.0)
		{
			continue;
		}

		// Find the area in order to calculate the stepsize
		vec1_to2[0] = v2[0] - v1[0];
		vec1_to2[1] = v2[1] - v1[1];
		vec1_to3[0] = v3[0] - v1[0];
		vec1_to3[1] = v3[1] - v1[1];

		// Now get the cross product of this sum.
		triarea = vec1_to3[0] * vec1_to2[1] - vec1_to3[1] * vec1_to2[0];
		triarea = fabs(triarea);
		if (triarea <= 1.0)
		{	// Insanely small abhorrent triangle.
			continue;
		}
		step = stage->ss->density * Q_rsqrt(triarea);

		randomindex = static_cast<byte>(v1[0] + v1[1] + v2[0] + v2[1] + v3[0] + v3[1]);
		randominterval = static_cast<byte>(v1[0] + v2[1] + v3[2]) | 0x03;	// Make sure the interval is at least 3, and always odd
		rightvectorcount = 0;

		for (posi = 0; posi < 1.0; posi += step)
		{
			for (posj = 0; posj < 1.0 - posi; posj += step)
			{
				fa = posi + randomchart[randomindex] * step;
				randomindex += randominterval;

				fb = posj + randomchart[randomindex] * step;
				randomindex += randominterval;

				rightvectorcount = static_cast<byte>((static_cast<int>(rightvectorcount) + 1) & 3);

				if (fa > 1.0)
					continue;

				if (fb > 1.0 - fa)
					continue;

				fc = 1.0 - fa - fb;

				// total alpha, minus random factor so some things fade out sooner.
				alphapos = a1 * fa + a2 * fb + a3 * fc;

				// Note that the alpha at this point is a value from 1.0 to 0.0, but represents when to START fading
				thisspritesfadestart = faderange + (1.0 - faderange) * randomchart[randomindex];
				randomindex += randominterval;

				// Find where the alpha is relative to the fadestart, and calc the real alpha to draw at.
				alpha = 1.0 - (thisspritesfadestart - alphapos) / faderange;
				if (alpha > 0.0)
				{
					vec3_t curpoint;
					if (alpha > 1.0)
						alpha = 1.0;

					if (ss_using_fog)
					{
						fogv[0] = fog1[0] * fa + fog2[0] * fb + fog3[0] * fc;
						fogv[1] = fog1[1] * fa + fog2[1] * fb + fog3[1] * fc;
					}

					if (usewindpoint)
					{
						winddiffv[0] = winddiff1[0] * fa + winddiff2[0] * fb + winddiff3[0] * fc;
						winddiffv[1] = winddiff1[1] * fa + winddiff2[1] * fb + winddiff3[1] * fc;
						windforce = windforce1 * fa + windforce2 * fb + windforce3 * fc;
					}

					VectorScale(v1, fa, curpoint);
					VectorMA(curpoint, fb, v2, curpoint);
					VectorMA(curpoint, fc, v3, curpoint);

					light = l1 * fa + l2 * fb + l3 * fc;
					if (ss_additive_transparency)
					{	// Additive transparency, scale light value
//						light *= alpha;
						light = (128 + light * 0.5) * alpha;
						alpha = 1.0;
					}

					randomindex2 = randomindex;
					width = stage->ss->width * (1.0 + stage->ss->variance[0] * randomchart[randomindex2]);
					height = stage->ss->height * (1.0 + stage->ss->variance[1] * randomchart[randomindex2++]);
					if (randomchart[randomindex2++] > 0.5)
					{
						width = -width;
					}
					if (stage->ss->fadeScale != 0 && alphapos < 1.0)
					{
						width *= 1.0 + stage->ss->fadeScale * (1.0 - alphapos);
					}

					if (stage->ss->vertSkew != 0)
					{	// flrand(-vertskew, vertskew)
						skew[0] = height * (stage->ss->vertSkew * 2.0f * randomchart[randomindex2++] - stage->ss->vertSkew);
						skew[1] = height * (stage->ss->vertSkew * 2.0f * randomchart[randomindex2++] - stage->ss->vertSkew);
					}

					if (usewindpoint && windforce > 0 && stage->ss->wind > 0.0)
					{
						if (ss_using_fog)
						{
							RB_VerticalSurfaceSpriteWindPoint(curpoint, width, height, static_cast<byte>(light), static_cast<byte>(alpha * 255.0),
								stage->ss->wind, stage->ss->windIdle, fogv, stage->ss->facing, skew,
								winddiffv, windforce, SURFSPRITE_FLATTENED == stage->ss->surfaceSpriteType);
						}
						else
						{
							RB_VerticalSurfaceSpriteWindPoint(curpoint, width, height, static_cast<byte>(light), static_cast<byte>(alpha * 255.0),
								stage->ss->wind, stage->ss->windIdle, nullptr, stage->ss->facing, skew,
								winddiffv, windforce, SURFSPRITE_FLATTENED == stage->ss->surfaceSpriteType);
						}
					}
					else
					{
						if (ss_using_fog)
						{
							RB_VerticalSurfaceSprite(curpoint, width, height, static_cast<byte>(light), static_cast<byte>(alpha * 255.0),
								stage->ss->wind, stage->ss->windIdle, fogv, stage->ss->facing, skew, SURFSPRITE_FLATTENED == stage->ss->surfaceSpriteType);
						}
						else
						{
							RB_VerticalSurfaceSprite(curpoint, width, height, static_cast<byte>(light), static_cast<byte>(alpha * 255.0),
								stage->ss->wind, stage->ss->windIdle, nullptr, stage->ss->facing, skew, SURFSPRITE_FLATTENED == stage->ss->surfaceSpriteType);
						}
					}

					totalsurfsprites++;
				}
			}
		}
	}
}

/////////////////////////////////////////////
// Oriented surface sprites

static void RB_OrientedSurfaceSprite(vec3_t loc, float width, const float height, const byte light, const byte alpha, vec2_t fog, const int faceup)
{
	float points[16]{};
	color4ub_t color{};

	color[0] = light;
	color[1] = light;
	color[2] = light;
	color[3] = alpha;

	if (faceup)
	{
		width *= 0.5;

		// Bottom right
	//	VectorAdd(loc, right, point);
		points[0] = loc[0] + width;
		points[1] = loc[1] - width;
		points[2] = loc[2] + 1.0;
		points[3] = 0;

		// Top right
	//	VectorAdd(loc, right, point);
		points[4] = loc[0] + width;
		points[5] = loc[1] + width;
		points[6] = loc[2] + 1.0;
		points[7] = 0;

		// Top left
	//	VectorSubtract(loc, right, point);
		points[8] = loc[0] - width;
		points[9] = loc[1] + width;
		points[10] = loc[2] + 1.0;
		points[11] = 0;

		// Bottom left
	//	VectorSubtract(loc, right, point);
		points[12] = loc[0] - width;
		points[13] = loc[1] - width;
		points[14] = loc[2] + 1.0;
		points[15] = 0;
	}
	else
	{
		vec3_t right;
		vec3_t loc2;
#ifdef SP_GAME
		VectorMA(loc, height, ss_view_up, loc2);
		VectorScale(ss_view_right, width * 0.5, right);
#else
		VectorMA(loc, height, ssViewUp, loc2);
		VectorScale(ssViewRight, width * 0.5, right);
#endif

		// Bottom right
	//	VectorAdd(loc, right, point);
		points[0] = loc[0] + right[0];
		points[1] = loc[1] + right[1];
		points[2] = loc[2] + right[2];
		points[3] = 0;

		// Top right
	//	VectorAdd(loc2, right, point);
		points[4] = loc2[0] + right[0];
		points[5] = loc2[1] + right[1];
		points[6] = loc2[2] + right[2];
		points[7] = 0;

		// Top left
	//	VectorSubtract(loc2, right, point);
		points[8] = loc2[0] - right[0];
		points[9] = loc2[1] - right[1];
		points[10] = loc2[2] - right[2];
		points[11] = 0;

		// Bottom left
	//	VectorSubtract(loc, right, point);
		points[12] = loc[0] - right[0];
		points[13] = loc[1] - right[1];
		points[14] = loc[2] - right[2];
		points[15] = 0;
	}

	// Add the sprite to the render list.
	SQuickSprite.Add(points, color, fog);
}

static void RB_DrawOrientedSurfaceSprites(const shaderStage_t* stage, const shaderCommands_t* input)
{
	int curvert = 0;
	float minnormal = 0.0f;
	vec2_t vec1_to2{}, vec1_to3{};

	vec2_t fog1{}, fog2{}, fog3{};

	vec2_t fogv{};

	const float cutdist = stage->ss->fadeMax * rangescalefactor, cutdist2 = cutdist * cutdist;
	const float fadedist = stage->ss->fadeDist * rangescalefactor, fadedist2 = fadedist * fadedist;

	assert(cutdist2 != fadedist2);
	const float inv_fadediff = 1.0 / (cutdist2 - fadedist2);

	// The faderange is the fraction amount it takes for these sprites to fade out, assuming an ideal fade range of 250
	float faderange = FADE_RANGE / (cutdist - fadedist);

	if (faderange > 1.0)
	{	// Don't want to force a new fade_rand
		faderange = 1.0;
	}

	if (stage->ss->facing)
	{	// Faceup sprite.
		minnormal = 0.99f;
	}
	else
	{	// Normal oriented sprite
		minnormal = 0.5f;
	}

	// Quickly calc all the alphas for each vertex
	for (curvert = 0; curvert < input->numVertexes; curvert++)
	{
		vec3_t dist;
		// Calc alpha at each point
#ifdef SP_GAME
		VectorSubtract(ss_view_origin, input->xyz[curvert], dist);
#else
		VectorSubtract(ssViewOrigin, input->xyz[curvert], dist);
#endif
		ss_vert_alpha[curvert] = 1.0 - (VectorLengthSquared(dist) - fadedist2) * inv_fadediff;
	}

	for (int curindex = 0; curindex < input->numIndexes - 2; curindex += 3)
	{
		vec3_t v3;
		vec3_t v2;
		vec3_t v1;
		curvert = input->indexes[curindex];
		VectorCopy(input->xyz[curvert], v1);
		if (input->normal[curvert][2] < minnormal)
		{
			continue;
		}
		const float l1 = input->vertexColors[curvert][2];
		const float a1 = ss_vert_alpha[curvert];
		fog1[0] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1));
		fog1[1] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1) + 1);

		curvert = input->indexes[curindex + 1];
		VectorCopy(input->xyz[curvert], v2);
		if (input->normal[curvert][2] < minnormal)
		{
			continue;
		}
		const float l2 = input->vertexColors[curvert][2];
		const float a2 = ss_vert_alpha[curvert];
		fog2[0] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1));
		fog2[1] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1) + 1);

		curvert = input->indexes[curindex + 2];
		VectorCopy(input->xyz[curvert], v3);
		if (input->normal[curvert][2] < minnormal)
		{
			continue;
		}
		const float l3 = input->vertexColors[curvert][2];
		const float a3 = ss_vert_alpha[curvert];
		fog3[0] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1));
		fog3[1] = *(reinterpret_cast<float*>(tess.svars.texcoords[0]) + (static_cast<size_t>(curvert) << 1) + 1);

		if (a1 <= 0.0 && a2 <= 0.0 && a3 <= 0.0)
		{
			continue;
		}

		// Find the area in order to calculate the stepsize
		vec1_to2[0] = v2[0] - v1[0];
		vec1_to2[1] = v2[1] - v1[1];
		vec1_to3[0] = v3[0] - v1[0];
		vec1_to3[1] = v3[1] - v1[1];

		// Now get the cross product of this sum.
		float triarea = vec1_to3[0] * vec1_to2[1] - vec1_to3[1] * vec1_to2[0];
		triarea = fabs(triarea);
		if (triarea <= 1.0)
		{	// Insanely small abhorrent triangle.
			continue;
		}
		const float step = stage->ss->density * Q_rsqrt(triarea);

		randomindex = static_cast<byte>(v1[0] + v1[1] + v2[0] + v2[1] + v3[0] + v3[1]);
		randominterval = static_cast<byte>(v1[0] + v2[1] + v3[2]) | 0x03;	// Make sure the interval is at least 3, and always odd

		for (float posi = 0; posi < 1.0; posi += step)
		{
			for (float posj = 0; posj < 1.0 - posi; posj += step)
			{
				const float fa = posi + randomchart[randomindex] * step;
				randomindex += randominterval;
				if (fa > 1.0)
					continue;

				const float fb = posj + randomchart[randomindex] * step;
				randomindex += randominterval;
				if (fb > 1.0 - fa)
					continue;

				const float fc = 1.0 - fa - fb;

				// total alpha, minus random factor so some things fade out sooner.
				const float alphapos = a1 * fa + a2 * fb + a3 * fc;

				// Note that the alpha at this point is a value from 1.0 to 0.0, but represents when to START fading
				const float thisspritesfadestart = faderange + (1.0 - faderange) * randomchart[randomindex];
				randomindex += randominterval;

				// Find where the alpha is relative to the fadestart, and calc the real alpha to draw at.
				float alpha = 1.0 - (thisspritesfadestart - alphapos) / faderange;

				randomindex += randominterval;
				if (alpha > 0.0)
				{
					vec3_t curpoint;
					if (alpha > 1.0)
						alpha = 1.0;

					if (ss_using_fog)
					{
						fogv[0] = fog1[0] * fa + fog2[0] * fb + fog3[0] * fc;
						fogv[1] = fog1[1] * fa + fog2[1] * fb + fog3[1] * fc;
					}

					VectorScale(v1, fa, curpoint);
					VectorMA(curpoint, fb, v2, curpoint);
					VectorMA(curpoint, fc, v3, curpoint);

					float light = l1 * fa + l2 * fb + l3 * fc;
					if (ss_additive_transparency)
					{	// Additive transparency, scale light value
//						light *= alpha;
						light = (128 + light * 0.5) * alpha;
						alpha = 1.0;
					}

					byte randomindex2 = randomindex;
					float width = stage->ss->width * (1.0 + stage->ss->variance[0] * randomchart[randomindex2]);
					const float height = stage->ss->height * (1.0 + stage->ss->variance[1] * randomchart[randomindex2++]);
					if (randomchart[randomindex2++] > 0.5)
					{
						width = -width;
					}
					if (stage->ss->fadeScale != 0 && alphapos < 1.0)
					{
						width *= 1.0 + stage->ss->fadeScale * (1.0 - alphapos);
					}

					if (ss_using_fog)
					{
						RB_OrientedSurfaceSprite(curpoint, width, height, static_cast<byte>(light), static_cast<byte>(alpha * 255.0), fogv, stage->ss->facing);
					}
					else
					{
						RB_OrientedSurfaceSprite(curpoint, width, height, static_cast<byte>(light), static_cast<byte>(alpha * 255.0), nullptr, stage->ss->facing);
					}

					totalsurfsprites++;
				}
			}
		}
	}
}

/////////////////////////////////////////////
// Effect surface sprites

static void RB_EffectSurfaceSprite(vec3_t loc, float width, const float height, const byte light, const byte alpha, const int faceup)
{
	float points[16]{};
	color4ub_t color{};

	color[0] = light;	//light;
	color[1] = light;	//light;
	color[2] = light;	//light;
	color[3] = alpha;	//alpha;

	if (faceup)
	{
		width *= 0.5;

		// Bottom right
	//	VectorAdd(loc, right, point);
		points[0] = loc[0] + width;
		points[1] = loc[1] - width;
		points[2] = loc[2] + 1.0;
		points[3] = 0;

		// Top right
	//	VectorAdd(loc, right, point);
		points[4] = loc[0] + width;
		points[5] = loc[1] + width;
		points[6] = loc[2] + 1.0;
		points[7] = 0;

		// Top left
	//	VectorSubtract(loc, right, point);
		points[8] = loc[0] - width;
		points[9] = loc[1] + width;
		points[10] = loc[2] + 1.0;
		points[11] = 0;

		// Bottom left
	//	VectorSubtract(loc, right, point);
		points[12] = loc[0] - width;
		points[13] = loc[1] - width;
		points[14] = loc[2] + 1.0;
		points[15] = 0;
	}
	else
	{
		vec3_t right;
		vec3_t loc2;
#ifdef SP_GAME
		VectorMA(loc, height, ss_view_up, loc2);
		VectorScale(ss_view_right, width * 0.5, right);
#else
		VectorMA(loc, height, ssViewUp, loc2);
		VectorScale(ssViewRight, width * 0.5, right);
#endif

		// Bottom right
	//	VectorAdd(loc, right, point);
		points[0] = loc[0] + right[0];
		points[1] = loc[1] + right[1];
		points[2] = loc[2] + right[2];
		points[3] = 0;

		// Top right
	//	VectorAdd(loc2, right, point);
		points[4] = loc2[0] + right[0];
		points[5] = loc2[1] + right[1];
		points[6] = loc2[2] + right[2];
		points[7] = 0;

		// Top left
	//	VectorSubtract(loc2, right, point);
		points[8] = loc2[0] - right[0];
		points[9] = loc2[1] - right[1];
		points[10] = loc2[2] - right[2];
		points[11] = 0;

		// Bottom left
	//	VectorSubtract(loc, right, point);
		points[12] = loc[0] - right[0];
		points[13] = loc[1] - right[1];
		points[14] = loc[2] - right[2];
		points[15] = 0;
	}

	// Add the sprite to the render list.
	SQuickSprite.Add(points, color, nullptr);
}

static void RB_DrawEffectSurfaceSprites(shaderStage_t* stage, shaderCommands_t* input)
{
	int curindex = 0, curvert = 0;
	float triarea = 0.0f, minnormal = 0.0f;
	vec2_t vec1_to2{}, vec1_to3{};

	float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
	float l1 = 0.0f, l2 = 0.0f, l3 = 0.0f;

	float posi = 0.0f, posj = 0.0f;
	float step = 0.0f;
	float fa = 0.0f, fb = 0.0f, fc = 0.0f;
	float effecttime = 0.0f, effectpos = 0.0f;
	float density = 0.0f;

	float width = 0.0f, height = 0.0f;
	float alpha = 0.0f, alphapos = 0.0f, thisspritesfadestart = 0.0f, light = 0.0f;
	byte randomindex2 = 0;

	float cutdist = stage->ss->fadeMax * rangescalefactor, cutdist2 = cutdist * cutdist;
	float fadedist = stage->ss->fadeDist * rangescalefactor, fadedist2 = fadedist * fadedist;

	float fxalpha = stage->ss->fxAlphaEnd - stage->ss->fxAlphaStart;
	qboolean fadeinout = qfalse;

	assert(cutdist2 != fadedist2);
	float inv_fadediff = 1.0 / (cutdist2 - fadedist2);

	// The faderange is the fraction amount it takes for these sprites to fade out, assuming an ideal fade range of 250
	float faderange = FADE_RANGE / (cutdist - fadedist);
	if (faderange > 1.0f)
	{	// Don't want to force a new fade_rand
		faderange = 1.0f;
	}

	if (stage->ss->facing)
	{	// Faceup sprite.
		minnormal = 0.99f;
	}
	else
	{	// Normal oriented sprite
		minnormal = 0.5f;
	}

	// Make the object fade in.
	if (stage->ss->fxAlphaEnd < 0.05 && stage->ss->height >= 0.1 && stage->ss->width >= 0.1)
	{	// The sprite fades out, and it doesn't start at a pinpoint.  Let's fade it in.
		fadeinout = qtrue;
	}

	if (stage->ss->surfaceSpriteType == SURFSPRITE_WEATHERFX)
	{
		// This effect is affected by weather settings.
#ifdef SP_GAME
		if (cur_weather_amount < 0.01)
		{	// Don't show these effects
			return;
		}
		density = stage->ss->density / cur_weather_amount;
#else
		if (curWeatherAmount < 0.01)
		{	// Don't show these effects
			return;
		}
		density = stage->ss->density / curWeatherAmount;
#endif
	}
	else
	{
		density = stage->ss->density;
	}

	// Quickly calc all the alphas for each vertex
	for (curvert = 0; curvert < input->numVertexes; curvert++)
	{
		vec3_t dist;
		// Calc alpha at each point
#ifdef SP_GAME
		VectorSubtract(ss_view_origin, input->xyz[curvert], dist);
#else
		VectorSubtract(ssViewOrigin, input->xyz[curvert], dist);
#endif
		ss_vert_alpha[curvert] = 1.0f - (VectorLengthSquared(dist) - fadedist2) * inv_fadediff;

		// Note this is the proper equation, but isn't used right now because it would be just a tad slower.
			// Formula for alpha is 1.0f - ((len-fade)/(cut-fade))
			// Which is equal to (1.0+fade/(cut-fade)) - (len/(cut-fade))
			// So mult=1/(cut-fade), and base=(1+fade*mult).
		//	SSVertAlpha[curvert] = fadebase - (VectorLength(dist) * fademult);
	}

	for (curindex = 0; curindex < input->numIndexes - 2; curindex += 3)
	{
		vec3_t v3;
		vec3_t v2;
		vec3_t v1;
		curvert = input->indexes[curindex];
		VectorCopy(input->xyz[curvert], v1);
		if (input->normal[curvert][2] < minnormal)
		{
			continue;
		}
		l1 = input->vertexColors[curvert][2];
		a1 = ss_vert_alpha[curvert];

		curvert = input->indexes[curindex + 1];
		VectorCopy(input->xyz[curvert], v2);
		if (input->normal[curvert][2] < minnormal)
		{
			continue;
		}
		l2 = input->vertexColors[curvert][2];
		a2 = ss_vert_alpha[curvert];

		curvert = input->indexes[curindex + 2];
		VectorCopy(input->xyz[curvert], v3);
		if (input->normal[curvert][2] < minnormal)
		{
			continue;
		}
		l3 = input->vertexColors[curvert][2];
		a3 = ss_vert_alpha[curvert];

		if (a1 <= 0.0f && a2 <= 0.0f && a3 <= 0.0f)
		{
			continue;
		}

		// Find the area in order to calculate the stepsize
		vec1_to2[0] = v2[0] - v1[0];
		vec1_to2[1] = v2[1] - v1[1];
		vec1_to3[0] = v3[0] - v1[0];
		vec1_to3[1] = v3[1] - v1[1];

		// Now get the cross product of this sum.
		triarea = vec1_to3[0] * vec1_to2[1] - vec1_to3[1] * vec1_to2[0];
		triarea = fabs(triarea);
		if (triarea <= 1.0f)
		{	// Insanely small abhorrent triangle.
			continue;
		}
		step = density * Q_rsqrt(triarea);

		randomindex = static_cast<byte>(v1[0] + v1[1] + v2[0] + v2[1] + v3[0] + v3[1]);
		randominterval = static_cast<byte>(v1[0] + v2[1] + v3[2]) | 0x03;	// Make sure the interval is at least 3, and always odd

		for (posi = 0; posi < 1.0f; posi += step)
		{
			for (posj = 0; posj < 1.0 - posi; posj += step)
			{
				effecttime = (RB_SMP(refdef, tr.refdef).time + 10000.0 * randomchart[randomindex]) / stage->ss->fxDuration;
				effectpos = effecttime - static_cast<int>(effecttime);

				randomindex2 = randomindex + effecttime;
				randomindex += randominterval;
				fa = posi + randomchart[randomindex2++] * step;
				if (fa > 1.0f)
					continue;

				fb = posj + randomchart[randomindex2++] * step;
				if (fb > 1.0 - fa)
					continue;

				fc = 1.0 - fa - fb;

				// total alpha, minus random factor so some things fade out sooner.
				alphapos = a1 * fa + a2 * fb + a3 * fc;

				// Note that the alpha at this point is a value from 1.0f to 0.0, but represents when to START fading
				thisspritesfadestart = faderange + (1.0 - faderange) * randomchart[randomindex2];
				randomindex2 += randominterval;

				// Find where the alpha is relative to the fadestart, and calc the real alpha to draw at.
				alpha = 1.0f - (thisspritesfadestart - alphapos) / faderange;
				if (alpha > 0.0f)
				{
					vec3_t curpoint;
					if (alpha > 1.0f)
						alpha = 1.0f;

					VectorScale(v1, fa, curpoint);
					VectorMA(curpoint, fb, v2, curpoint);
					VectorMA(curpoint, fc, v3, curpoint);

					light = l1 * fa + l2 * fb + l3 * fc;
					randomindex2 = randomindex;
					width = stage->ss->width * (1.0f + stage->ss->variance[0] * randomchart[randomindex2]);
					height = stage->ss->height * (1.0f + stage->ss->variance[1] * randomchart[randomindex2++]);

					width = width + effectpos * stage->ss->fxGrow[0] * width;
					height = height + effectpos * stage->ss->fxGrow[1] * height;

					// If we want to fade in and out, that's different than a straight fade.
					if (fadeinout)
					{
						if (effectpos > 0.5)
						{	// Fade out
							alpha = alpha * (stage->ss->fxAlphaStart + fxalpha * (effectpos - 0.5) * 2.0);
						}
						else
						{	// Fade in
							alpha = alpha * (stage->ss->fxAlphaStart + fxalpha * (0.5 - effectpos) * 2.0);
						}
					}
					else
					{	// Normal fade
						alpha = alpha * (stage->ss->fxAlphaStart + fxalpha * effectpos);
					}

					if (ss_additive_transparency)
					{	// Additive transparency, scale light value
//						light *= alpha;
						light = (128 + light * 0.5) * alpha;
						alpha = 1.0;
					}

					if (randomchart[randomindex2] > 0.5f)
					{
						width = -width;
					}
					if (stage->ss->fadeScale != 0 && alphapos < 1.0f)
					{
						width *= 1.0f + stage->ss->fadeScale * (1.0 - alphapos);
					}

					if (stage->ss->wind > 0.0f && curWindSpeed > 0.001)
					{
						vec3_t drawpoint;

#ifdef SP_GAME
						VectorMA(curpoint, effectpos * stage->ss->wind, cur_wind_blow_vect, drawpoint);
#else
						VectorMA(curpoint, effectpos * stage->ss->wind, curWindBlowVect, drawpoint);
#endif
						RB_EffectSurfaceSprite(drawpoint, width, height, static_cast<byte>(light), static_cast<byte>(alpha * 255.0f), stage->ss->facing);
					}
					else
					{
						RB_EffectSurfaceSprite(curpoint, width, height, static_cast<byte>(light), static_cast<byte>(alpha * 255.0f), stage->ss->facing);
					}

					totalsurfsprites++;
				}
			}
		}
	}
}

extern void R_WorldToLocal(vec3_t world, vec3_t localVec);
extern float preTransEntMatrix[16], invEntMatrix[16];

void RB_DrawSurfaceSprites(shaderStage_t* stage, shaderCommands_t* input)
{
	PROFILE_ZONE("Surface sprites (grass)");
	const uint32_t	glbits = stage->stateBits;

	int fogging = 0;

	R_SurfaceSpriteFrameUpdate();

	//
	// Check fog
	//
	if (tess.fogNum && tess.shader->fogPass && r_drawfog->value)
	{
		ss_using_fog = qtrue;
		SQuickSprite.StartGroup(&stage->bundle[0], glbits, tess.fogNum);
	}
	else
	{
		ss_using_fog = qfalse;
		SQuickSprite.StartGroup(&stage->bundle[0], glbits);
	}

	// Special provision in case the transparency is additive.
	if ((glbits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)) == (GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE))
	{	// Additive transparency, scale light value
		ss_additive_transparency = qtrue;
	}
	else
	{
		ss_additive_transparency = qfalse;
	}

	if (ss_additive_transparency && ss_using_fog && r_drawfog->value == 2 &&
		tr.world &&
		(tess.fogNum == tr.world->globalFog || tess.fogNum == tr.world->numfogs))
	{
		fogging = qglIsEnabled(GL_FOG);

		if (fogging)
		{
			qglDisable(GL_FOG);
		}
	}
	else
	{
		fogging = 0;
	}

	//Check if this is a new entity transformation (incl. world entity), and update the appropriate vectors if so.
	if (backEnd.currentEntity != ssLastEntityDrawn)
	{
		if (backEnd.currentEntity == &tr.worldEntity)
		{	// Drawing the world, so our job is dead-easy, in the viewparms
#ifdef SP_GAME
			VectorCopy(backEnd.viewParms.ori.origin, ss_view_origin);
			VectorCopy(backEnd.viewParms.ori.axis[1], ss_view_right);
			VectorCopy(backEnd.viewParms.ori.axis[2], ss_view_up);
#else
			VectorCopy(backEnd.viewParms.ori.origin, ssViewOrigin);
			VectorCopy(backEnd.viewParms.ori.axis[1], ssViewRight);
			VectorCopy(backEnd.viewParms.ori.axis[2], ssViewUp);
#endif
		}
		else
		{	// Drawing an entity, so we need to transform the viewparms to the model's coordinate system
#ifdef SP_GAME
			R_WorldNormalToEntity(backEnd.viewParms.ori.axis[1], ss_view_right);
			R_WorldNormalToEntity(backEnd.viewParms.ori.axis[2], ss_view_up);
			VectorCopy(backEnd.ori.viewOrigin, ss_view_origin);
#else
			R_WorldNormalToEntity(backEnd.viewParms.ori.axis[1], ssViewRight);
			R_WorldNormalToEntity(backEnd.viewParms.ori.axis[2], ssViewUp);
			VectorCopy(backEnd.ori.viewOrigin, ssViewOrigin);
#endif
		}
		ssLastEntityDrawn = backEnd.currentEntity;
	}

	switch (stage->ss->surfaceSpriteType)
	{
	case SURFSPRITE_FLATTENED:
	case SURFSPRITE_VERTICAL:
		RB_DrawVerticalSurfaceSprites(stage, input);
		break;
	case SURFSPRITE_ORIENTED:
		RB_DrawOrientedSurfaceSprites(stage, input);
		break;
	case SURFSPRITE_EFFECT:
	case SURFSPRITE_WEATHERFX:
		RB_DrawEffectSurfaceSprites(stage, input);
		break;
	default:;
	}

	SQuickSprite.EndGroup();

	if (fogging)
	{
		qglEnable(GL_FOG);
	}

	sssurfaces++;
}
