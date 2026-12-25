/*
===========================================================================
(2026-12-23) Does a door go into a crate? Both by their real shape: the crate's box as it lies, turned, against the door's
brushes. The box round a door is not enough: many a lift is a func_door with a cabin in it, and a crate in the cabin lies in
that box. Used by both games' g_things.
===========================================================================
*/

#pragma once

#include "qcommon/q_turnedbox.h"

#define DOORCRATE_TOUCH 2.0f // touching it is not going into it
#define DOORCRATE_CELL 12.0f // a turned crate is looked at in cells of this size (a thinner door goes through none unseen)
#define DOORCRATE_CELLS 8 // ... at most so many along a side
#define DOORCRATE_STEPS 128

// has the box between mins and maxs a part of the door's brushes in it, where the door is now?
typedef qboolean(*doorCrateContact_t)(const vec3_t mins, const vec3_t maxs, const void* door);

static QINLINE qboolean DoorCrate_Touches(const turnedBox_t* box, const vec3_t middle, const doorCrateContact_t contact,
	const void* door)
{
	vec3_t mins, maxs, cell;
	int count[3], k[3], i, j;
	float r = 1000.0f;
	qboolean straight = qtrue;

	for (i = 0; i < 3; i++)
	{
		float reach = 0.0f;
		for (j = 0; j < 3; j++)
		{
			const float part = fabsf(box->axis[j][i]);
			straight = straight && (part < 0.02f || part > 0.98f) ? qtrue : qfalse;
			reach += part * box->half[j];
		}
		reach = reach > DOORCRATE_TOUCH + 0.5f ? reach - DOORCRATE_TOUCH : 0.5f;
		mins[i] = middle[i] - reach;
		maxs[i] = middle[i] + reach;
	}
	if (!contact(mins, maxs, door))
	{
		return qfalse; // (not even the upright box round it)
	}
	if (straight)
	{
		return qtrue;
	}

	for (j = 0; j < 3; j++)
	{
		count[j] = (int)ceilf(2.0f * box->half[j] / DOORCRATE_CELL);
		count[j] = count[j] < 1 ? 1 : count[j] > DOORCRATE_CELLS ? DOORCRATE_CELLS : count[j];
		cell[j] = box->half[j] / (float)count[j];
		r = cell[j] < r ? cell[j] : r;
	}
	r *= 0.577f; // (an upright cube in a turned one)
	for (k[0] = 0; k[0] < count[0]; k[0]++)
	{
		for (k[1] = 0; k[1] < count[1]; k[1]++)
		{
			for (k[2] = 0; k[2] < count[2]; k[2]++)
			{
				vec3_t at;
				if (k[0] > 0 && k[0] < count[0] - 1 && k[1] > 0 && k[1] < count[1] - 1 && k[2] > 0 && k[2] < count[2] - 1)
				{
					continue; // (what gets in there goes through its outside)
				}
				VectorCopy(middle, at);
				for (j = 0; j < 3; j++)
				{
					VectorMA(at, (float)(2 * k[j] + 1) * cell[j] - box->half[j], box->axis[j], at);
				}
				for (i = 0; i < 3; i++)
				{
					mins[i] = at[i] - r;
					maxs[i] = at[i] + r;
				}
				if (contact(mins, maxs, door))
				{
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

// the door goes from where it is by 'move': does it go into the crate, or is it in it already?
static QINLINE qboolean DoorCrate_Meets(const turnedBox_t* box, const vec3_t move, const doorCrateContact_t contact,
	const void* door)
{
	const float least = box->half[0] < box->half[1] ? (box->half[0] < box->half[2] ? box->half[0] : box->half[2])
		: (box->half[1] < box->half[2] ? box->half[1] : box->half[2]);
	const float step = least < 4.0f ? 4.0f : least > 32.0f ? 32.0f : least;
	int steps = (int)ceilf(VectorLength(move) / step), i;

	steps = steps > DOORCRATE_STEPS ? DOORCRATE_STEPS : steps;
	for (i = 0; i <= steps; i++)
	{
		vec3_t middle;
		// (the door stays where it is, the crate goes the other way)
		VectorMA(box->middle, steps ? -(float)i / (float)steps : 0.0f, move, middle);
		if (DoorCrate_Touches(box, middle, contact, door))
		{
			return qtrue;
		}
	}
	return qfalse;
}
