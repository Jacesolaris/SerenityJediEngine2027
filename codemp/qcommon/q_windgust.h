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

#pragma once

// q_windgust.h -- the MP weather's changing winds as a function of the server time (C and C++: the game and cgame
// modules and both MP renderers include it, after q_shared.h)
//
// The renderers picked the gusts of "wind" (the menu's wind preset) and "gustingwind" at random and counted their time
// in frames, and fx_wind's "swirlingwind" started at a random angle: every screen had a wind of its own, so capes blew
// differently on every client. Here such a wind is a function of the server time and of a seed every machine has (the
// kind of wind and how many winds of that kind came before it since the last "clear", in the order the weather
// commands come): every client's renderer, and the game's gameplay copy of the weather (bg_weather.c), get the same wind
// at the same moment.
//
// The gusts as the renderers made them at the default frame cap (com_maxfps 200, one update every 5 ms): a target
// velocity picked in a box and held for a stretch of time, or a calm stretch, the wind turning towards it at 10 units
// per update (2000 units/s). The stretches lie on a grid of their mean length, each start moved by up to 0.3 of it
// (stretches of 0.4 - 1.6 of the mean), so any moment is found at once, without counting from the map start.
// The swirl turns as SJE's swirlingwind did (once in about 25 s, faster and slower in turn, its speed breathing by a
// fifth), from an angle that comes from the seed.

#include <math.h>

#define WINDGUST_NONE		0
#define WINDGUST_WIND		1	// "wind" (the menu's wind preset, r_weather 8)
#define WINDGUST_GUSTING	2	// "gustingwind"
#define WINDGUST_SWIRL		3	// fx_wind's "swirlingwind"

#define WINDGUST_SWIRL_SPEED	500.0	// units/s

static QINLINE unsigned int WindGust_Hash(const unsigned int seed, const int k, const unsigned int salt)
{
	unsigned int h = seed ^ (unsigned int)k * 0x9E3779B1u ^ salt * 0x85EBCA77u;
	h ^= h >> 16;
	h *= 0x7FEB352Du;
	h ^= h >> 15;
	h *= 0x846CA68Bu;
	h ^= h >> 16;
	return h;
}

// 0 <= x < 1
static QINLINE double WindGust_Rand(const unsigned int seed, const int k, const unsigned int salt)
{
	return (double)(WindGust_Hash(seed, k, salt) >> 8) * (1.0 / 16777216.0);
}

// the seed of a wind: its kind and how many winds of that kind came before it since the last "clear"
static QINLINE unsigned int WindGust_Seed(const int kind, const int before)
{
	return WindGust_Hash(0x5EED1234u + (unsigned int)kind, before, 0x51u);
}

typedef struct windGustParms_s
{
	double velMin[3], velMax[3];	// the box a target velocity is picked in (units/s)
	double meanStretch;			// ms
	double calmChance;			// chance of a calm stretch
	double slew;				// units/s the wind turns towards a new target
} windGustParms_t;

// the renderers' values (rd-vanilla tr_WorldEffects.cpp CWindZone::Initialize and "gustingwind"), times at 5 ms an update
static QINLINE void WindGust_Parms(const int kind, windGustParms_t* p)
{
	if (kind == WINDGUST_GUSTING)
	{
		// targets +-3000 (up +-100), held 1000 - 3000 updates, calm half of the time for 2000 - 4000 updates
		p->velMin[0] = p->velMin[1] = -3000.0;
		p->velMax[0] = p->velMax[1] = 3000.0;
		p->velMin[2] = -100.0;
		p->velMax[2] = 100.0;
		p->meanStretch = 0.5 * 10000.0 + 0.5 * 15000.0;
		p->calmChance = 0.5;
	}
	else
	{
		// targets +-1500 (up +-10), held 1000 - 2000 updates, calm 3 times in 10 for 1000 - 3000 updates
		p->velMin[0] = p->velMin[1] = -1500.0;
		p->velMax[0] = p->velMax[1] = 1500.0;
		p->velMin[2] = -10.0;
		p->velMax[2] = 10.0;
		p->meanStretch = 0.7 * 7500.0 + 0.3 * 10000.0;
		p->calmChance = 0.3;
	}
	p->slew = 2000.0;
}

// the start of stretch k (ms of server time)
static QINLINE double WindGust_StretchStart(const windGustParms_t* p, const unsigned int seed, const int k)
{
	return ((double)k + (WindGust_Rand(seed, k, 1u) - 0.5) * 0.6) * p->meanStretch;
}

// the velocity stretch k turns to (calm: none)
static QINLINE void WindGust_Target(const windGustParms_t* p, const unsigned int seed, const int k, double out[3])
{
	int i;
	if (WindGust_Rand(seed, k, 2u) < p->calmChance)
	{
		out[0] = out[1] = out[2] = 0.0;
		return;
	}
	for (i = 0; i < 3; i++)
	{
		out[i] = p->velMin[i] + (p->velMax[i] - p->velMin[i]) * WindGust_Rand(seed, k, 3u + (unsigned int)i);
	}
}

// a gusting wind ("wind" / "gustingwind") at a server time: its velocity (units/s)
static QINLINE void WindGust_At(const int kind, const unsigned int seed, const int timeMs, float out[3])
{
	windGustParms_t p;
	double from[3], to[3], start, len, dist = 0.0, ramp, f;
	const double t = (double)timeMs;
	int k, i;

	WindGust_Parms(kind, &p);

	// the stretch the moment is in: starts move by less than half a stretch, so it is this grid step's or a neighbour's
	k = (int)floor(t / p.meanStretch);
	if (t >= WindGust_StretchStart(&p, seed, k + 1))
	{
		k++;
	}
	else if (t < WindGust_StretchStart(&p, seed, k))
	{
		k--;
	}
	start = WindGust_StretchStart(&p, seed, k);
	len = WindGust_StretchStart(&p, seed, k + 1) - start;

	// from the last stretch's target (always reached: the turn never takes longer than the stretch) to this one's
	WindGust_Target(&p, seed, k - 1, from);
	WindGust_Target(&p, seed, k, to);
	for (i = 0; i < 3; i++)
	{
		dist += (to[i] - from[i]) * (to[i] - from[i]);
	}
	ramp = sqrt(dist) / p.slew * 1000.0;
	if (ramp > len)
	{
		ramp = len;
	}
	f = ramp > 0.0 ? (t - start) / ramp : 1.0;
	if (f > 1.0)
	{
		f = 1.0;
	}
	else if (f < 0.0)
	{
		f = 0.0;
	}
	for (i = 0; i < 3; i++)
	{
		out[i] = (float)(from[i] + (to[i] - from[i]) * f);
	}
}

// fx_wind's "swirlingwind" at a server time: its velocity (units/s). The angle is the integral of SJE's turning speed
// (0.25 rad/s, times 1 + 0.5 sin(0.13 t)), so it needs no running sum
static QINLINE void WindGust_Swirl(const unsigned int seed, const int timeMs, float out[3])
{
	const double t = (double)timeMs * 0.001;
	double a = 6.283185307179586 * WindGust_Rand(seed, 0, 9u) + 0.25 * t + 0.125 / 0.13 * (1.0 - cos(0.13 * t));
	const double speed = WINDGUST_SWIRL_SPEED * (1.0 + 0.2 * sin(0.21 * t + 1.0));
	a = fmod(a, 6.283185307179586);
	out[0] = (float)(cos(a) * speed);
	out[1] = (float)(sin(a) * speed);
	out[2] = 0.0f;
}
