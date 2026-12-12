/*
===========================================================================
Copyright (C) 2013 - 2015,MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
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

// bg_weather.c -- both games
//
// The SP gameplay side of the weather (saber fizz in the rain, acid rain damage, plus MP's lava weather damage) needs
// two things the MP renderers keep to themselves: which weather is active and whether a point is "outside".
// - The weather is read from the same "*..." CS_EFFECTS strings the renderers get (the game issues them, the cgame
//   receives them), so the game, the cgame and demos all agree, whatever the host's renderer or r_weather does.
// - The wind too (the BOTH_WIND brace, bg_pmove.c): the changing winds are a function of the server time
//   (qcommon/q_windgust.h, as both MP renderers make them), so the server - also a dedicated one, without a renderer -
//   and the client predicting its own brace come to the same answer.
// - "Outside" works like SP and the renderers (the capes): the map's system/outside and system/inside weather brushes
//   first (SP vanilla's COutside is nothing but CM_PointContents on these). For a point in neither: on a map that marks
//   its inside, outside; on a map that marks its outside, inside; on a map with neither (most of them), a trace straight
//   up looking for sky - and on a map without any sky surface, outside. Which kind a map has is read from its BSP's
//   shader lump (BG_WeatherMapInfo), the same file on the server and every client. The collision model has the brush
//   contents, so this works on a dedicated server (no renderer).

#include "qcommon/q_shared.h"
#include "qcommon/q_windgust.h"
#include "bg_public.h"

#if defined(_GAME)
#include "g_local.h"
#elif defined(_CGAME)
#include "cgame/cg_local.h"
#endif

// how far up the sky trace looks (the BSP's world limit is 65536, maps are far smaller)
#define BG_WEATHER_SKY_TRACE_DIST	16384.0f

// chance per 50 ms of a blade fizzing, as SP vanilla's R_GetChanceOfSaberFizz (rain cloud gravity / 20000)
#define BG_WEATHER_FIZZ_RAIN		0.1f // lightrain, rain, acidrain: gravity 2000
#define BG_WEATHER_FIZZ_HEAVYRAIN	0.14f // heavyrain: gravity 2800

void BG_WeatherReset(bgWeatherState_t* ws)
{
	if (ws)
	{
		memset(ws, 0, sizeof * ws);
	}
}

static void BG_WeatherAddRain(bgWeatherState_t* ws, const float fizz_chance)
{
	ws->raining = qtrue;

	if (ws->saberFizzChance < fizz_chance)
	{
		ws->saberFizzChance = fizz_chance;
	}
}

// the next word of a weather command (as the renderers' COM_ParseExt reads it: up to the next space)
static const char* BG_WeatherNextWord(const char** text, char* word, const size_t size)
{
	const char* t = *text;
	size_t len = 0;

	while (*t == ' ' || *t == '\t')
	{
		t++;
	}
	while (*t && *t != ' ' && *t != '\t' && *t != '\n' && *t != '\r')
	{
		if (len < size - 1)
		{
			word[len++] = *t;
		}
		t++;
	}
	word[len] = '\0';
	*text = t;
	return word;
}

// "( x y z )", as the renderers' WE_ParseVector reads it (the parentheses stand apart); qfalse when it isn't there
static qboolean BG_WeatherParseVector(const char** text, vec3_t v)
{
	char word[64] = { 0 };

	if (strcmp(BG_WeatherNextWord(text, word, sizeof word), "("))
	{
		return qfalse;
	}
	for (int i = 0; i < 3; i++)
	{
		if (!BG_WeatherNextWord(text, word, sizeof word)[0])
		{
			return qfalse;
		}
		v[i] = (float)atof(word);
	}
	return strcmp(BG_WeatherNextWord(text, word, sizeof word), ")") ? qfalse : qtrue;
}

// one more wind (its index); -1 when there is no room (the vanilla renderer ignores the command then too)
static int BG_WeatherAddWind(bgWeatherState_t* ws, const int kind)
{
	int before = 0;

	if (ws->numWinds >= BG_WEATHER_MAX_WINDS)
	{
		return -1;
	}
	for (int i = 0; i < ws->numWinds; i++)
	{
		if (ws->windKind[i] == kind)
		{
			before++;
		}
	}
	const int n = ws->numWinds++;
	ws->windKind[n] = kind;
	ws->windSeed[n] = WindGust_Seed(kind, before); // q_windgust.h: the renderers count them the same way
	VectorClear(ws->windVel[n]);
	VectorClear(ws->windMins[n]);
	VectorClear(ws->windMaxs[n]);
	return n;
}

/*
=================
BG_WeatherParseCommand

One weather command, as RE_WorldEffectCommand gets it (with or without the leading '*').
Only the commands that matter for gameplay are tracked (rain, acid rain, lava, the winds), the rest (fog, snow, ...)
are ignored.
=================
*/
void BG_WeatherParseCommand(bgWeatherState_t* ws, const char* command)
{
	char token[32] = { 0 };
	size_t len = 0;

	if (!ws || !command)
	{
		return;
	}

	if (*command == '*')
	{
		command++;
	}

	while (*command == ' ' || *command == '\t')
	{
		command++;
	}

	while (*command && *command != ' ' && *command != '\t' && len < sizeof token - 1)
	{
		token[len++] = *command++;
	}
	token[len] = '\0';

	if (!Q_stricmp(token, "clear") || !Q_stricmp(token, "die") || !strcmp(token, "0")) // (0: the clear preset)
	{
		BG_WeatherReset(ws);
	}
	else if (!Q_stricmp(token, "lightrain") || !Q_stricmp(token, "rain"))
	{
		BG_WeatherAddRain(ws, BG_WEATHER_FIZZ_RAIN);
	}
	else if (!Q_stricmp(token, "heavyrain"))
	{
		BG_WeatherAddRain(ws, BG_WEATHER_FIZZ_HEAVYRAIN);
	}
	else if (!Q_stricmp(token, "acidrain"))
	{
		BG_WeatherAddRain(ws, BG_WEATHER_FIZZ_RAIN);
		ws->acidPain = qtrue;
	}
	else if (!Q_stricmp(token, "outsidepain"))
	{
		ws->acidPain = ws->acidPain ? qfalse : qtrue;
	}
	else if (!Q_stricmp(token, "outsideshake")) // (a toggle, as in the renderers)
	{
		ws->outsideShake = ws->outsideShake ? qfalse : qtrue;
	}
	else if (!Q_stricmp(token, "lava"))
	{
		ws->lava = qtrue;
	}
	// the winds (rd-vanilla tr_WorldEffects.cpp RE_WorldEffectCommand)
	else if (!Q_stricmp(token, "wind") || !Q_stricmp(token, "8"))
	{
		BG_WeatherAddWind(ws, WINDGUST_WIND);
	}
	else if (!Q_stricmp(token, "gustingwind"))
	{
		BG_WeatherAddWind(ws, WINDGUST_GUSTING);
	}
	else if (!Q_stricmp(token, "swirlingwind"))
	{
		BG_WeatherAddWind(ws, WINDGUST_SWIRL); // (a client can turn it off for its screen: r_weatherSwirlingWind)
	}
	else if (!Q_stricmp(token, "constantwind"))
	{
		const int n = BG_WeatherAddWind(ws, BG_WIND_CONSTANT);
		if (n >= 0 && !BG_WeatherParseVector(&command, ws->windVel[n]))
		{
			VectorSet(ws->windVel[n], 0.0f, 800.0f, 0.0f);
		}
	}
	else if (!Q_stricmp(token, "windzone"))
	{
		const int n = BG_WeatherAddWind(ws, BG_WIND_ZONE);
		if (n >= 0)
		{
			if (!BG_WeatherParseVector(&command, ws->windMins[n]) || !BG_WeatherParseVector(&command, ws->windMaxs[n]))
			{
				ws->numWinds--; // no box: no zone
			}
			else if (!BG_WeatherParseVector(&command, ws->windVel[n]))
			{
				VectorSet(ws->windVel[n], 0.0f, 800.0f, 0.0f);
			}
		}
	}
}

/*
=================
BG_WeatherWindAt

The wind at a point at a server time, as the renderers' R_GetWindSpeed / R_GetWindVector have it (as SP): the global
wind (constant winds + the changing ones at that time) and the local zones the point is in. The speed is the global
one plus each zone's, the direction the global one's plus the zones' velocities. Returns the speed.
=================
*/
float BG_WeatherWindAt(const bgWeatherState_t* ws, const int timeMs, const vec3_t point, vec3_t dir)
{
	vec3_t global = { 0 };
	float speed = 0.0f;
	qboolean inZone = qfalse;

	VectorClear(dir);
	if (!ws || !ws->numWinds)
	{
		return 0.0f;
	}

	for (int i = 0; i < ws->numWinds; i++)
	{
		vec3_t v = { 0 };

		switch (ws->windKind[i])
		{
		case WINDGUST_WIND:
		case WINDGUST_GUSTING:
			WindGust_At(ws->windKind[i], ws->windSeed[i], timeMs, v);
			break;
		case WINDGUST_SWIRL:
			WindGust_Swirl(ws->windSeed[i], timeMs, v);
			break;
		case BG_WIND_CONSTANT:
			VectorCopy(ws->windVel[i], v);
			break;
		default:
			break;
		}
		VectorAdd(global, v, global);
	}
	speed = VectorNormalize2(global, dir);

	for (int i = 0; i < ws->numWinds; i++)
	{
		if (ws->windKind[i] == BG_WIND_ZONE
			&& point[0] > ws->windMins[i][0] && point[1] > ws->windMins[i][1] && point[2] > ws->windMins[i][2]
			&& point[0] < ws->windMaxs[i][0] && point[1] < ws->windMaxs[i][1] && point[2] < ws->windMaxs[i][2])
		{
			VectorAdd(dir, ws->windVel[i], dir);
			speed += VectorLength(ws->windVel[i]);
			inZone = qtrue;
		}
	}
	if (inZone)
	{
		VectorNormalize(dir);
	}
	return speed;
}

#if defined(_GAME)
extern const bgWeatherState_t* G_ServerWeather(void);
#define BG_ServerWeather G_ServerWeather
#elif defined(_CGAME)
extern const bgWeatherState_t* CG_ServerWeather(void);
#define BG_ServerWeather CG_ServerWeather
#endif

/*
=================
BG_WeatherGust

BOTH_WIND (bg_pmove.c PM_WindBraceTest): a strong gust at the point (over 1000, the renderers' R_GetWindGusting) and the
point outside, from the server's weather - the game's copy of it on the server, the server's strings on a client (not
what the client shows: r_weather, cg_weather). dir: where the wind blows. The same on the server and in the client's
prediction; a dedicated server has it too. The outside test is kept per client while it stands on the same spot.
=================
*/
qboolean BG_WeatherGust(const vec3_t point, const int timeMs, const int clientNum, vec3_t dir)
{
	static vec3_t outsideAt[MAX_CLIENTS];
	static int outsideTime[MAX_CLIENTS];
	static qboolean outsideWas[MAX_CLIENTS];
	const bgWeatherState_t* ws = BG_ServerWeather();

	if (!ws || !ws->numWinds || BG_WeatherWindAt(ws, timeMs, point, dir) <= 1000.0f)
	{
		return qfalse;
	}
	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		return BG_WeatherPointOutside(point, clientNum);
	}
	if (!VectorCompare(point, outsideAt[clientNum]) || timeMs - outsideTime[clientNum] > 1000
		|| timeMs < outsideTime[clientNum] - 1000 || !outsideTime[clientNum])
	{
		outsideWas[clientNum] = BG_WeatherPointOutside(point, clientNum);
		VectorCopy(point, outsideAt[clientNum]);
		outsideTime[clientNum] = timeMs ? timeMs : 1;
	}
	return outsideWas[clientNum];
}

/*
=================
BG_WeatherPresetName

The numbered weather presets: the in-game menu's weather selector (r_weather), the "r_weather N" lines of the per-map
Weather/<mapname>.cfg files and "weather <number>". Each one is the weather command that makes exactly what the
renderers' old r_weather preset N made (rd-vanilla tr_WorldEffects.cpp / rd-rend2 tr_weather.cpp).
Returns NULL for 0 (none) and for numbers that are no preset.
=================
*/
const char* BG_WeatherPresetName(const int preset)
{
	static const char* const presets[BG_WEATHER_NUM_PRESETS] = {
		NULL,			// 0: none
		"snow",			// 1
		"rain",			// 2
		"lava",			// 3
		"sand",			// 4
		"heavyrainfog",	// 5
		"fog",			// 6
		"acidrain",		// 7
		"wind",			// 8
		"spacedust",	// 9
	};

	if (preset <= 0 || preset >= BG_WEATHER_NUM_PRESETS)
	{
		return NULL;
	}
	return presets[preset];
}

/*
=================
BG_WeatherMapInfo

What the renderers find in a map for "outside" (SP vanilla COutside::Cache, rend2 R_IsOutside, the cloth's
R_WeatherSkyAbove): whether its shaders mark inside or outside volumes, and whether it has a sky surface at all. Read
once per map from the BSP's shader lump (no seek in the module API: the bytes before it are read past - q3map writes
the shaders first, right after the header). The same file on the server and on every client.
=================
*/
#define BG_MAP_MARKS_INSIDE		1	// the map marks its inside: a point in no weather brush is outside
#define BG_MAP_MARKS_OUTSIDE	2	// the map marks its outside: a point in no weather brush is inside
#define BG_MAP_HAS_SKY			4

static int BG_WeatherMapInfo(void)
{
	static char infoMap[MAX_QPATH];
	static int info = BG_MAP_HAS_SKY;
	char bspName[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;

#if defined(_GAME)
	char mapname[MAX_QPATH] = { 0 };
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	Com_sprintf(bspName, sizeof bspName, "maps/%s.bsp", mapname);
#elif defined(_CGAME)
	Q_strncpyz(bspName, cgs.mapname, sizeof bspName); // "maps/<name>.bsp", from the server's info
#endif
	if (!Q_stricmp(bspName, infoMap))
	{
		return info;
	}
	Q_strncpyz(infoMap, bspName, sizeof infoMap);
	info = BG_MAP_HAS_SKY; // unreadable: as a map without weather brushes, with sky

	const int len = trap->FS_Open(bspName, &f, FS_READ);
	if (!f)
	{
		return info;
	}
	int head[6] = { 0 }; // ident, version, lump 0 (entities: offset, length), lump 1 (shaders: offset, length)
	int at = (int)sizeof head;
	if (len < at)
	{
		trap->FS_Close(f);
		return info;
	}
	trap->FS_Read(head, sizeof head, f);
	const int ofs = LittleLong(head[4]);
	const int size = LittleLong(head[5]);
	if (ofs < at || size <= 0 || ofs + size > len || ofs > 64 * 1024 * 1024)
	{
		trap->FS_Close(f);
		return info;
	}
	while (at < ofs)
	{
		char skip[1024];
		const int n = ofs - at < (int)sizeof skip ? ofs - at : (int)sizeof skip;
		trap->FS_Read(skip, n, f);
		at += n;
	}
	int marks = 0;
	qboolean sky = qfalse;
	for (int i = 0; i < size / 72; i++)
	{
		struct { char name[64]; int surfaceFlags; int contentFlags; } shader; // dshader_t
		trap->FS_Read(&shader, sizeof shader, f);
		const int contents = LittleLong(shader.contentFlags);
		if (contents & CONTENTS_INSIDE)
		{
			marks |= BG_MAP_MARKS_INSIDE;
		}
		if (contents & CONTENTS_OUTSIDE)
		{
			marks |= BG_MAP_MARKS_OUTSIDE;
		}
		if (LittleLong(shader.surfaceFlags) & SURF_SKY)
		{
			sky = qtrue;
		}
	}
	trap->FS_Close(f);
	// both kinds: the renderers refuse the map's weather ("Both Indoor and Outdoor brushs"), count it as neither
	info = (marks == BG_MAP_MARKS_INSIDE || marks == BG_MAP_MARKS_OUTSIDE ? marks : 0) | (sky ? BG_MAP_HAS_SKY : 0);
	return info;
}

/*
=================
BG_WeatherPointOutside

Gameplay "is this point under the open sky". Costs one point contents query, plus one trace when the point is in no
weather brush on a map without them. Callers should cache the result (it is meant for a few checks per entity per
second, not per frame). The game and the cgame both look at the world and the solid brush entities (a roof can be a
func_static): the cgame took the world only, so under such a roof the server said inside and the client's prediction
outside.
=================
*/
qboolean BG_WeatherPointOutside(const vec3_t point, const int pass_entity_num)
{
	trace_t tr = { 0 };
	vec3_t end = { 0 };

#if defined(_GAME)
	const int contents = trap->PointContents(point, pass_entity_num);
#elif defined(_CGAME)
	const int contents = CG_PointContents(point, pass_entity_num);
#endif

	// in a wall, or under water / slime / lava: never outside (as SP vanilla's COutside::ContentsOutside)
	if (contents & (CONTENTS_SOLID | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
	{
		return qfalse;
	}

	// then the map's weather brushes, as in the SP renderers
	if (contents & CONTENTS_INSIDE)
	{
		return qfalse;
	}
	if (contents & CONTENTS_OUTSIDE)
	{
		return qtrue;
	}

	// no weather brush here: on a map that marks one kind, the other kind (as the renderers)
	const int mapInfo = BG_WeatherMapInfo();
	if (mapInfo & BG_MAP_MARKS_INSIDE)
	{
		return qtrue;
	}
	if (mapInfo & BG_MAP_MARKS_OUTSIDE)
	{
		return qfalse;
	}
	if (!(mapInfo & BG_MAP_HAS_SKY))
	{
		return qtrue; // nothing to look for: all of the map outside, as the renderers
	}

	// outside if nothing solid is above the point but sky
	VectorSet(end, point[0], point[1], point[2] + BG_WEATHER_SKY_TRACE_DIST);
	memset(&tr, 0, sizeof tr);

#if defined(_GAME)
	trap->Trace(&tr, point, NULL, NULL, end, pass_entity_num, MASK_SOLID, qfalse, 0, 0);
#elif defined(_CGAME)
	CG_Trace(&tr, point, vec3_origin, vec3_origin, end, pass_entity_num, MASK_SOLID);
#endif

	if (tr.startsolid || tr.allsolid)
	{
		return qfalse;
	}

	if (tr.fraction >= 1.0f || tr.surfaceFlags & SURF_SKY)
	{
		return qtrue;
	}

	return qfalse;
}