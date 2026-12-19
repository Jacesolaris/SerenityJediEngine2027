/*
===========================================================================
The box of a thing the physics turned, as it lies (DH 2026-12-11) - traced against by the server and the MP client.
===========================================================================
*/

#pragma once

// A thing the physics turned (g_thingPhysics 2, game g_things) is traced against its box as it lies - not against the
// upright box round it, its mins / maxs (what it is linked and found by). Traced upright, a crate tipped by a hair grew up
// over the feet of who stood on it: he was in it, stuck where he was, and did not slide off a crate aslant (DH 2026-12-11:
// "wenn Kiste auf Kiste steht und ich drauf stehe dann stuck ich", "warum ich da nicht runterfalle").
//
// The game puts how its box is turned in s.userVec1 (pitch yaw roll) and half its length, width and height in s.userVec2
// (nothing there: upright, traced as ever); its middle is the middle of mins / maxs (the upright box round a turned one has
// the same middle). The server (sv_world SV_ClipMoveToEntities, SV_PointContents) and the MP client (cg_predict
// CG_ClipMoveToEntities) trace with the same numbers, so what the client foresees is what the server does.
//
// A trace against it goes as one against a brush (cm_trace CM_TraceThroughBrush) whose sides are all the planes that can part
// two boxes: its own 3 sides, the 3 of the moving box, and the 9 across an edge of each, each on both sides - so it is as
// exact as a brush with all its bevels.

typedef struct turnedBox_s
{
	vec3_t middle; // where its middle is
	matrix3_t axis; // its own forward, left, up
	vec3_t half; // half its length, width, height along them
} turnedBox_t;

#define TB_CLIP_EPSILON 0.125f // (cm_local.h SURFACE_CLIP_EPSILON: a trace stops this short of what it hits)

// The turned box of an entity at 'origin' with the upright box mins / maxs, and 'turn' and 'half' from its s.userVec1 and
// s.userVec2. qfalse: it has none - or what is there is no box that fits in mins / maxs (then the upright box is taken).
static QINLINE qboolean TB_Make(turnedBox_t* box, const vec3_t origin, const vec3_t mins, const vec3_t maxs, const vec3_t turn,
	const vec3_t half)
{
	int i, j;
	if (!(half[0] > 0.0f && half[1] > 0.0f && half[2] > 0.0f))
	{
		return qfalse;
	}
	AnglesToAxis(turn, box->axis);
	for (i = 0; i < 3; i++)
	{
		float reach = 0.0f;
		for (j = 0; j < 3; j++)
		{
			reach += fabsf(box->axis[j][i]) * half[j];
		}
		if (reach > 0.5f * (maxs[i] - mins[i]) + 1.0f)
		{
			return qfalse;
		}
		box->middle[i] = origin[i] + 0.5f * (mins[i] + maxs[i]);
		box->half[i] = half[i];
	}
	return qtrue;
}

// The box mins / maxs moved from 'start' to 'end' against it: 'tr' as CM_TransformedBoxTrace fills it for a box - where it
// hits (fraction, endpos, the plane it hits, 'contents') or not, whether it starts in it and stays in it. Its entityNum (and in
// SP the Ghoul2 hits) are the caller's. A trace whose 'mask' does not ask for its 'contents' goes through it, as through the
// box of the box model (cm_trace CM_TraceThroughLeaf): the third person camera, a look whether one sees another.
static QINLINE void TB_Trace(trace_t* tr, const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs,
	const turnedBox_t* box, const int contents, const int mask)
{
	vec3_t ways[15];
	vec3_t hit_normal = { 0.0f, 0.0f, 0.0f };
	float enter = -1.0f, leave = 1.0f, hit_dist = 0.0f;
	qboolean get_out = qfalse, start_out = qfalse;
	int count = 0, i, j, side;

	tr->allsolid = qfalse;
	tr->startsolid = qfalse;
	tr->fraction = 1.0f;
	tr->surfaceFlags = 0;
	tr->contents = 0;
	memset(&tr->plane, 0, sizeof tr->plane);
	VectorCopy(end, tr->endpos);
	if (!(contents & mask))
	{
		return;
	}

	// the ways the two can be apart: across its sides, across the moving box's, across an edge of each
	for (i = 0; i < 3; i++)
	{
		VectorCopy(box->axis[i], ways[count]);
		count++;
	}
	for (i = 0; i < 3; i++)
	{
		VectorClear(ways[count]);
		ways[count][i] = 1.0f;
		count++;
	}
	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
		{
			vec3_t along = { 0.0f, 0.0f, 0.0f };
			along[j] = 1.0f;
			CrossProduct(box->axis[i], along, ways[count]);
			if (VectorNormalize(ways[count]) > 0.001f)
			{
				count++; // (edges about parallel: the sides part them)
			}
		}
	}

	// as CM_TraceThroughBrush: the latest the move goes in through a side, the earliest it goes out
	for (i = 0; i < count; i++)
	{
		for (side = 0; side < 2; side++)
		{
			vec3_t normal;
			float dist, corner = 0.0f, d1, d2, f;
			if (side)
			{
				VectorScale(ways[i], -1.0f, normal);
			}
			else
			{
				VectorCopy(ways[i], normal);
			}
			// the side: as far out as the box reaches that way; the moving box's corner that is the furthest back
			dist = DotProduct(normal, box->middle);
			for (j = 0; j < 3; j++)
			{
				dist += box->half[j] * fabsf(DotProduct(normal, box->axis[j]));
				corner += normal[j] * (normal[j] > 0.0f ? mins[j] : maxs[j]);
			}
			d1 = DotProduct(start, normal) + corner - dist;
			d2 = DotProduct(end, normal) + corner - dist;
			if (d2 > 0.0f)
			{
				get_out = qtrue; // (it ends out of the box)
			}
			if (d1 > 0.0f)
			{
				start_out = qtrue;
			}
			if (d1 > 0.0f && (d2 >= TB_CLIP_EPSILON || d2 >= d1))
			{
				return; // (all of the move is outside this side: it misses)
			}
			if (d1 <= 0.0f && d2 <= 0.0f)
			{
				continue; // (inside this side all the way)
			}
			if (d1 > d2)
			{
				f = (d1 - TB_CLIP_EPSILON) / (d1 - d2); // (in through it)
				if (f < 0.0f)
				{
					f = 0.0f;
				}
				if (f > enter)
				{
					enter = f;
					VectorCopy(normal, hit_normal);
					hit_dist = dist;
				}
			}
			else
			{
				f = (d1 + TB_CLIP_EPSILON) / (d1 - d2); // (out through it)
				if (f > 1.0f)
				{
					f = 1.0f;
				}
				if (f < leave)
				{
					leave = f;
				}
			}
		}
	}

	if (!start_out)
	{
		// it starts in it
		tr->startsolid = qtrue;
		tr->contents = contents;
		if (!get_out)
		{
			tr->allsolid = qtrue; // (and ends in it)
			tr->fraction = 0.0f;
			VectorCopy(start, tr->endpos);
		}
		return;
	}
	if (enter < leave && enter > -1.0f && enter < 1.0f)
	{
		if (enter < 0.0f)
		{
			enter = 0.0f;
		}
		tr->fraction = enter;
		VectorCopy(hit_normal, tr->plane.normal);
		tr->plane.dist = hit_dist;
		tr->plane.type = (byte)PlaneTypeForNormal(tr->plane.normal);
		SetPlaneSignbits(&tr->plane);
		tr->contents = contents;
		for (i = 0; i < 3; i++)
		{
			tr->endpos[i] = start[i] + enter * (end[i] - start[i]);
		}
	}
}

// is 'point' in it (on a side counts, as CM_TransformedPointContents counts it in a box)
static QINLINE qboolean TB_Inside(const turnedBox_t* box, const vec3_t point)
{
	vec3_t off;
	int i;
	VectorSubtract(point, box->middle, off);
	for (i = 0; i < 3; i++)
	{
		if (fabsf(DotProduct(off, box->axis[i])) > box->half[i])
		{
			return qfalse;
		}
	}
	return qtrue;
}
