/*
===========================================================================
Copyright (C) 2016, SerenityJediEngine2027 contributors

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
#pragma once

#include "qcommon/qcommon.h"
#include "tr_local.h"

#define MAX_WINDOBJECTS 10
#define MAX_WEATHER_ZONES 100

enum weatherType_t
{
	WEATHER_RAIN,
	WEATHER_SNOW,
	WEATHER_SPACEDUST,
	WEATHER_SAND,
	WEATHER_FOG,

	NUM_WEATHER_TYPES
};

// Per-chunk particle buffer sizes. Must be >= every particleCount the weather commands set (sand and fog use
// 1600): drawing more than the buffer holds read past its end, and on AMD those particles all came back at
// the same spot, stacking into a big white blob (ffa4 fog weather). RB_SurfaceWeather also clamps.
// Sand and fog: 3 x 1600, for repeated weather lines (R_WeatherStackedCount, up to 3 times the count).
const int maxWeatherTypeParticles[NUM_WEATHER_TYPES] = {
	30000,
	10000,
	5000,
	4800,
	4800
};

struct weatherObject_t
{
	VBO_t* lastVBO;
	VBO_t* vbo;
	unsigned vboLastUpdateFrame;
	vertexAttribute_t attribsTemplate[2];

	bool active;

	float	gravity;
	float	fadeDistance;
	float	velocityOrientationScale;
	int		particleCount;
	image_t* drawImage;
	vec4_t  color;
	vec2_t	size;
};

struct windObject_t
{
	vec3_t currentVelocity;
	vec3_t targetVelocity;
	vec3_t maxVelocity;
	vec3_t minVelocity;
	float chanceOfDeadTime;
	vec2_t deadTimeMinMax;
	int targetVelocityTimeRemaining;
#ifndef REND2_SP
	// MP: "wind" / "gustingwind" are a function of the server time (qcommon/q_windgust.h), the same on every client and
	// in the game's copy of the weather (R_UpdateWeatherWind), instead of random targets counted in frames
	int gustKind;
	unsigned int gustSeed;
#endif
};

struct weatherBrushes_t
{
	uint8_t	numPlanes;
	vec4_t	planes[64];
};

enum weatherBrushType_t
{
	WEATHER_BRUSHES_NONE,
	WEATHER_BRUSHES_OUTSIDE,
	WEATHER_BRUSHES_INSIDE,

	NUM_WEATHER_BRUSH_TYPES
};

struct weatherSystem_t
{
	weatherObject_t weatherSlots[NUM_WEATHER_TYPES];
	windObject_t windSlots[MAX_WINDOBJECTS];
	weatherBrushes_t weatherBrushes[MAX_WEATHER_ZONES * 2];
	weatherBrushType_t weatherBrushType = WEATHER_BRUSHES_NONE;

	int activeWeatherTypes = 0;
	int activeWindObjects = 0;
	int numWeatherBrushes = 0;
	bool frozen;
	bool shaking;
	float pain = 0.0f;

	srfWeather_t weatherSurface;

	vec3_t		constWindDirection;
	vec3_t		windDirection;
	float		windSpeed;

	// SJE r_weatherSwirlingWind: fx_wind's "swirlingwind", a wind that slowly turns round (thousandths, as the rest;
	// R_UpdateWeatherWind). The system is allocated zeroed: 0 = none
	float		swirlSpeed;
	float		swirlAngle;
	int			swirlTime;
#ifndef REND2_SP
	unsigned int swirlSeed;	// MP: the swirl's angle from this seed and the server time (q_windgust.h)
#endif

	float		weatherMVP[16];
};
struct srfWeather_t;

void R_InitWeatherSystem();
void R_InitWeatherForMap();
void R_AddWeatherSurfaces();
void R_AddWeatherBrush(uint8_t numPlanes, vec4_t* planes);
void R_LoadWeatherImages();
void R_ShutdownWeatherSystem();
void RB_SurfaceWeather(srfWeather_t* surf);
void R_UpdateWeatherWind();	// RE_BeginFrame: the global wind, once a frame
#ifndef REND2_SP
void R_WeatherSceneTime(int time);	// RE_RenderScene: the server time of a view of the world (MP changing winds)
#endif
bool R_IsOutside(vec3_t pos);
bool R_IsInsideMarked(vec3_t pos);
bool R_WeatherSkyAbove(const vec3_t pos);	// tr_ghoul2.cpp: open sky straight above (R_IsOutside on a map without weather brushes)
bool R_IsShaking(vec3_t pos);
float R_IsOutsideCausingPain(vec3_t pos);
float R_GetChanceOfSaberFizz();
bool R_GetWindVector(vec3_t windVector, vec3_t atPoint); // doesn't work?
bool R_GetWindGusting(vec3_t atPoint); // doesn't work

void RE_WorldEffectCommand(const char* command);
void R_WorldEffect_f(void);
void R_WeatherEffect_f(void);
void R_SetWeatherEffect_f(void);
