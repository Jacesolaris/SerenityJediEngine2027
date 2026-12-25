/*
===========================================================================
The third person camera and the walls (2026-12-23)

Single player and multiplayer place the camera behind the player with a box traced from him, so that far it stays on his side
of a wall. What came after it did not: the step to the side of a camera preset (Battlefront: cg_thirdPersonHorzOffset -20) and
the near edge of the picture, which with a wide view reaches further out than that box. Both are here, for the two cgames and
for the multiplayer game, which rebuilds the camera to aim the guns at the middle of the screen (g_weapon.c).
===========================================================================
*/
#pragma once

#define CAMERAWALL_BOX		4.0f	// CAMERA_SIZE of the two cg_view files
#define CAMERAWALL_GAP		0.25f	// the picture's edge stays that far off a wall
#define CAMERAWALL_PASSES	6

typedef void (*cameraWallTrace_t)(trace_t* result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int skip_number, const int mask);

// The camera's step to the side: as far as the wall beside it, and never to where a wall is between it and the point it looks at.
static void CameraWall_SideStep(const cameraWallTrace_t trace, const vec3_t target, vec3_t loc, const vec3_t left, const float step,
	const int skip_number, const int mask)
{
	const vec3_t mins = { -CAMERAWALL_BOX, -CAMERAWALL_BOX, -CAMERAWALL_BOX };
	const vec3_t maxs = { CAMERAWALL_BOX, CAMERAWALL_BOX, CAMERAWALL_BOX };
	vec3_t beside;
	trace_t tr;

	VectorMA(loc, step, left, beside);
	trace(&tr, loc, mins, maxs, beside, skip_number, mask);
	if (tr.startsolid || tr.allsolid)
	{
		return;
	}
	if (tr.fraction < 1.0f)
	{
		VectorCopy(tr.endpos, beside);
	}
	trace(&tr, target, mins, maxs, beside, skip_number, mask);
	if (tr.fraction < 1.0f && !tr.startsolid && !tr.allsolid)
	{
		VectorCopy(tr.endpos, beside);
	}
	VectorCopy(beside, loc);
}

#ifndef CAMERAWALL_NO_PICTURE // (the multiplayer game draws none)
// The picture's near edge (its corners, the middles of its sides and its centre) is moved off the walls it would cut into: a few
// units at most, and only where it would.
static void CameraWall_KeepPictureOut(const cameraWallTrace_t trace, vec3_t org, vec3_t axis[3], const float fov_x, const float fov_y,
	const float z_near, const int skip_number, const int mask)
{
	const vec3_t point = { 0.0f, 0.0f, 0.0f };
	const vec3_t mins = { -1.0f, -1.0f, -1.0f }, maxs = { 1.0f, 1.0f, 1.0f };
	const float half_w = z_near * tan(fov_x * M_PI / 360.0f), half_h = z_near * tan(fov_y * M_PI / 360.0f);
	const float reach = sqrt(z_near * z_near + half_w * half_w + half_h * half_h) + CAMERAWALL_GAP;
	const vec3_t reach_mins = { -reach, -reach, -reach }, reach_maxs = { reach, reach, reach };
	trace_t tr;

	trace(&tr, org, reach_mins, reach_maxs, org, skip_number, mask);
	if (!tr.startsolid && !tr.allsolid)
	{
		return; // no wall near
	}

	for (int pass = 0; pass < CAMERAWALL_PASSES; pass++)
	{
		vec3_t away = { 0.0f, 0.0f, 0.0f }, to;
		float deepest = 0.0f;

		for (int i = 0; i < 9; i++)
		{
			vec3_t edge, in_wall;
			VectorMA(org, z_near, axis[0], edge);
			VectorMA(edge, (float)(i % 3 - 1) * half_w, axis[1], edge);
			VectorMA(edge, (float)(i / 3 - 1) * half_h, axis[2], edge);
			trace(&tr, org, point, point, edge, skip_number, mask);
			if (tr.startsolid || tr.allsolid)
			{
				return; // the camera itself is in there: nothing to measure from
			}
			if (tr.fraction < 1.0f)
			{
				VectorSubtract(tr.endpos, edge, in_wall);
				const float deep = DotProduct(in_wall, tr.plane.normal) + CAMERAWALL_GAP;
				if (deep > deepest)
				{
					deepest = deep;
					VectorCopy(tr.plane.normal, away);
				}
			}
		}
		if (deepest <= 0.0f)
		{
			return;
		}
		VectorMA(org, deepest, away, to);
		trace(&tr, org, mins, maxs, to, skip_number, mask);
		if (tr.startsolid || tr.allsolid)
		{
			trace(&tr, org, point, point, to, skip_number, mask);
		}
		VectorCopy(tr.endpos, org);
	}
}
#endif
