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

#include "game/shr_names.h"

#include "game/b_local.h"
#include "game/g_nav.h"
#ifdef SP_GAME
#include "game/g_navigator.h"
#include <qcommon\q_platform.h>
#include <qcommon\q_math.h>
#include "game/bg_public.h"
#include "game/g_public.h"
#include "game/b_public.h"
#include "game/g_shared.h"
#include <cassert>
#include "game/ghoul2_shared.h"
#include <qcommon\q_shared.h>
#include "game/surfaceflags.h"
#endif
#include <qcommon\q_color.h>
#ifdef SP_GAME
#include "game/g_local.h"
#include <qcommon\q_string.h>
#include <cstdlib>
#endif

//Global navigator
//CNavigator		navigator;

extern qboolean G_EntIsUnlockedDoor(int entityNum);
extern qboolean G_EntIsDoor(int entityNum);
#ifndef SP_GAME
extern qboolean G_EntIsBreakable(int entityNum);
#endif
extern qboolean G_EntIsRemovableUsable(int entNum);
extern qboolean G_FindClosestPointOnLineSegment(const vec3_t start, const vec3_t end, const vec3_t from, vec3_t result);
#ifdef SP_GAME
//For debug graphics
extern void CG_Cube(vec3_t mins, vec3_t maxs, vec3_t color, float alpha);
extern qboolean FlyingCreature(const gentity_t* ent);

extern vec3_t NPCDEBUG_RED;
#else
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
//For debug graphics
void G_Line(vec3_t start, vec3_t end, vec3_t color, float alpha)
{}

void G_Cube(vec3_t mins, vec3_t maxs, vec3_t color, float alpha)
{}

void G_CubeOutline(vec3_t mins, vec3_t maxs, int time, unsigned int color, float alpha)
{}

void G_DrawEdge(vec3_t start, vec3_t end, int type)
{}

void G_DrawNode(vec3_t origin, int type)
{}

void G_DrawCombatPoint(vec3_t origin, int type)
{}

void TAG_ShowTags(int flags)
{}

qboolean FlyingCreature(const gentity_t* ent)
{
	if (ent->client && ent->client->ps.gravity <= 0)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean NAV_CheckAhead(const gentity_t* self, vec3_t end, trace_t* trace, int clipmask);
void NAV_StoreWaypoint(const gentity_t* ent);

extern vec3_t NPCDEBUG_RED;

/*
-------------------------
NPC_Blocked
-------------------------
*/
void NPC_Blocked(gentity_t* self, gentity_t* blocker)
{
	if (self->NPC == NULL)
	{
		return;
	}

	// FIX: blocker may be NULL
	if (blocker == NULL)
	{
		return;
	}

	//Don't do this too often
	if (self->NPC->blockedSpeechDebounceTime > level.time)
	{
		return;
	}

	//Attempt to run any blocked scripts
	if (G_ActivateBehavior(self, BSET_BLOCKED))
	{
		return;
	}

	// FIX: ensure blocker->client is valid before dereferencing
	if (blocker->client &&
		blocker->client->playerTeam == self->client->enemyTeam)
	{
		G_SetEnemy(self, blocker);
		return;
	}

	//If we're being blocked by the player, say something to them
	if (blocker->client &&                                 // FIX: guard added
		blocker->s.number >= 0 &&
		blocker->s.number < MAX_CLIENTS &&
		blocker->client->playerTeam == self->client->playerTeam)
	{
		G_AddVoiceEvent(self, Q_irand(EV_JDETECTED1, EV_JDETECTED3), 0);
	}

	self->NPC->blockedSpeechDebounceTime =
		level.time + MIN_BLOCKED_SPEECH_TIME + Q_flrand(0.0f, 1.0f) * 4000;

	self->NPC->blockingEntNum = blocker->s.number;
}
#endif

/*
-------------------------
NPC_SetMoveGoal
-------------------------
*/

void NPC_SetMoveGoal(const gentity_t* ent, vec3_t point, const int radius, const qboolean isNavGoal,
	const int combatPoint, gentity_t* targetEnt)
{
	//Must be an NPC
	if (ent->NPC == NULL)
	{
		return;
	}

	if (ent->NPC->tempGoal == NULL)
	{
		//must still have a goal
		return;
	}

	//Copy the origin
	//VectorCopy( point, ent->NPC->goalPoint );	//FIXME: Make it use this, and this alone!
	VectorCopy(point, ent->NPC->tempGoal->SHR_currentOrigin);

	//Copy the mins and maxs to the tempGoal
	VectorCopy(ent->SHR_mins, ent->NPC->tempGoal->SHR_mins);
	VectorCopy(ent->SHR_mins, ent->NPC->tempGoal->SHR_maxs);

	//FIXME: TESTING let's try making sure the tempGoal isn't stuck in the ground?

	ent->NPC->tempGoal->target = NULL;
	ent->NPC->tempGoal->clipmask = ent->clipmask;
#ifdef SP_GAME
	ent->NPC->tempGoal->svFlags &= ~SVF_NAVGOAL;
#else
	ent->NPC->tempGoal->flags &= ~FL_NAVGOAL;
#endif
	if (targetEnt && targetEnt->waypoint >= 0)
	{
		ent->NPC->tempGoal->waypoint = targetEnt->waypoint;
	}
	else
	{
		ent->NPC->tempGoal->waypoint = WAYPOINT_NONE;
	}
	ent->NPC->tempGoal->noWaypointTime = 0;

	if (isNavGoal)
	{
#ifdef SP_GAME
		assert(ent->NPC->tempGoal->owner);
		ent->NPC->tempGoal->svFlags |= SVF_NAVGOAL;
#else
		assert(ent->NPC->tempGoal->parent);
		ent->NPC->tempGoal->flags |= FL_NAVGOAL;
#endif
	}

	ent->NPC->tempGoal->combatPoint = combatPoint;
	ent->NPC->tempGoal->enemy = targetEnt;

	ent->NPC->goalEntity = ent->NPC->tempGoal;
	ent->NPC->goalRadius = radius;
#ifdef SP_GAME
	ent->NPC->aiFlags &= ~NPCAI_STOP_AT_LOS;
#endif

	SHR_LinkEntity(ent->NPC->goalEntity);
}

#ifdef SP_GAME
/*
-------------------------
waypoint_testDirection
-------------------------
*/

static float waypoint_testDirection(vec3_t origin, const float yaw, const float minDist)
{
#else
/*
-------------------------
NAV_HitNavGoal
-------------------------
*/

qboolean NAV_HitNavGoal(vec3_t point, vec3_t mins, vec3_t maxs, vec3_t dest, int radius, const qboolean flying)
{
	vec3_t dmins = { 0 }, dmaxs = { 0 }, pmins = { 0 }, pmaxs = { 0 };

	if (radius & NAVGOAL_USE_RADIUS)
	{
		radius &= ~NAVGOAL_USE_RADIUS;
		// (2026-12-22) as SP (STEER::Reached): he is there too when the goal is inside his box. A goal with a small radius
		// (yavin_swamp's kyle_run_here: 2) was run past between two thinks - a running NPC does 10 units or more in one -
		// and the script waited forever (Kyle ran off the ledge, the intro never ended)
		if (dest[0] > point[0] + mins[0] && dest[0] < point[0] + maxs[0]
			&& dest[1] > point[1] + mins[1] && dest[1] < point[1] + maxs[1]
			&& dest[2] > point[2] + mins[2] && dest[2] < point[2] + maxs[2])
		{
			return qtrue;
		}
		//NOTE:  This needs to do a DistanceSquared on navgoals that had
		//			a radius manually set! We can't do the smaller navgoals against
		//			walls to get around this because player-sized traces to them
		//			from angles will not work... - MCG
		if (!flying)
		{
			//Allow for a little z difference
			vec3_t diff = { 0 };
			VectorSubtract(point, dest, diff);
			if (fabs(diff[2]) <= 24)
			{
				diff[2] = 0;
			}
			return VectorLengthSquared(diff) <= radius * radius;
		}
		//must hit exactly
		return DistanceSquared(dest, point) <= radius * radius;
		//There is probably a better way to do this, either by preserving the original
		//		mins and maxs of the navgoal and doing this check ONLY if the radius
		//		is non-zero (like the original implementation) or some boolean to
		//		tell us to do this check rather than the fake bbox overlap check...
	}
	//Construct a dummy bounding box from our radius value
	VectorSet(dmins, -radius, -radius, -radius);
	VectorSet(dmaxs, radius, radius, radius);

	//Translate it
	VectorAdd(dmins, dest, dmins);
	VectorAdd(dmaxs, dest, dmaxs);

	//Translate the starting box
	VectorAdd(point, mins, pmins);
	VectorAdd(point, maxs, pmaxs);

	//See if they overlap
	return G_BoundsOverlap(pmins, pmaxs, dmins, dmaxs);
}

/*
-------------------------
NAV_ClearPathToPoint
-------------------------
*/

qboolean NAV_ClearPathToPoint(gentity_t* self, vec3_t pmins, vec3_t pmaxs, vec3_t point, int clipmask,
	const int ok_to_hit_ent_num)
{
	vec3_t mins = { 0 }, maxs = { 0 };
	trace_t trace = { 0 };

	// Test if they're even conceivably close to one another
	if (!trap->InPVS(self->r.currentOrigin, point))
	{
		return qfalse;
	}

	if (self->flags & FL_NAVGOAL)
	{
		if (!self->parent)
		{
			Com_Printf(S_COLOR_YELLOW "NAV_ClearPathToPoint: self->parent is NULL\n");
			return qfalse;
		}

		VectorCopy(self->parent->r.mins, mins);
		VectorCopy(self->parent->r.maxs, maxs);
	}
	else
	{
		VectorCopy(pmins, mins);
		VectorCopy(pmaxs, maxs);
	}

	if (self->client || (self->flags & FL_NAVGOAL))
	{
		// Clients can step up things, or if this is a navgoal check, a client will be using this info
		mins[2] += STEPSIZE;

		// Don't let box get inverted
		if (mins[2] > maxs[2])
		{
			mins[2] = maxs[2];
		}
	}

	if (self->flags & FL_NAVGOAL)
	{
		// Trace from point to navgoal
		trap->Trace(&trace, point, mins, maxs, self->r.currentOrigin, self->parent->s.number,
			(clipmask | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP) & ~CONTENTS_BODY, qfalse, 0, 0);

		if (trace.startsolid && (trace.contents & CONTENTS_BOTCLIP))
		{
			clipmask &= ~CONTENTS_BOTCLIP;

			trap->Trace(&trace, point, mins, maxs, self->r.currentOrigin, self->parent->s.number,
				(clipmask | CONTENTS_MONSTERCLIP) & ~CONTENTS_BODY, qfalse, 0, 0);
		}

		if (trace.startsolid || trace.allsolid)
		{
			return qfalse;
		}

		if (trace.fraction == 1.0f)
		{
			return qtrue;
		}

		if (ok_to_hit_ent_num != ENTITYNUM_NONE && trace.entityNum == ok_to_hit_ent_num)
		{
			return qtrue;
		}

		if (NAV_HitNavGoal(self->r.currentOrigin, self->parent->r.mins, self->parent->r.maxs, trace.endpos,
			NPCS.NPCInfo->goalRadius, FlyingCreature(self->parent)))
		{
			return qtrue;
		}

		if (NAVDEBUG_showCollision)
		{
			if (trace.entityNum < ENTITYNUM_WORLD &&
				g_entities[trace.entityNum].s.eType != ET_MOVER)
			{
				vec3_t p1 = { 0 }, p2 = { 0 };

				G_DrawEdge(point, trace.endpos, EDGE_PATH);

				VectorAdd(g_entities[trace.entityNum].r.mins, g_entities[trace.entityNum].r.currentOrigin, p1);
				VectorAdd(g_entities[trace.entityNum].r.maxs, g_entities[trace.entityNum].r.currentOrigin, p2);

				G_CubeOutline(p1, p2, FRAMETIME, 0x0000ff, 0.5f);
			}
		}
	}
	else
	{
		trap->Trace(&trace, self->r.currentOrigin, mins, maxs, point, self->s.number,
			clipmask | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP, qfalse, 0, 0);

		if (trace.startsolid && (trace.contents & CONTENTS_BOTCLIP))
		{
			clipmask &= ~CONTENTS_BOTCLIP;

			trap->Trace(&trace, self->r.currentOrigin, mins, maxs, point, self->s.number,
				clipmask | CONTENTS_MONSTERCLIP, qfalse, 0, 0);
		}

		if (trace.startsolid == qfalse &&
			trace.allsolid == qfalse &&
			trace.fraction == 1.0f)
		{
			return qtrue;
		}

		if (ok_to_hit_ent_num != ENTITYNUM_NONE && trace.entityNum == ok_to_hit_ent_num)
		{
			return qtrue;
		}

		if (NAVDEBUG_showCollision)
		{
			if (trace.entityNum < ENTITYNUM_WORLD &&
				g_entities[trace.entityNum].s.eType != ET_MOVER)
			{
				vec3_t p1 = { 0 }, p2 = { 0 };

				G_DrawEdge(self->r.currentOrigin, trace.endpos, EDGE_PATH);

				VectorAdd(g_entities[trace.entityNum].r.mins, g_entities[trace.entityNum].r.currentOrigin, p1);
				VectorAdd(g_entities[trace.entityNum].r.maxs, g_entities[trace.entityNum].r.currentOrigin, p2);

				G_CubeOutline(p1, p2, FRAMETIME, 0x0000ff, 0.5f);
			}
		}
	}

	return qfalse;
}

/*
-------------------------
NAV_FindClosestWaypointForEnt
-------------------------
*/

int NAV_FindClosestWaypointForEnt(gentity_t* ent, const int targWp)
{
	//FIXME: Take the target into account
	return trap->Nav_GetNearestNode((sharedEntity_t*)ent, ent->waypoint, NF_CLEAR_PATH, targWp);
}

int NAV_FindClosestWaypointForPoint(const gentity_t* ent, vec3_t point)
{
	//FIXME: can we make this a static ent?
	gentity_t* marker = G_Spawn();

	if (!marker)
	{
		return WAYPOINT_NONE;
	}

	G_SetOrigin(marker, point);

	VectorCopy(ent->r.mins, marker->r.mins); //stepsize?
	VectorCopy(ent->r.mins, marker->r.maxs); //crouching?

	marker->clipmask = ent->clipmask;
	marker->waypoint = WAYPOINT_NONE;

	const int bestWP = trap->
		Nav_GetNearestNode((sharedEntity_t*)marker, marker->waypoint, NF_CLEAR_PATH, WAYPOINT_NONE);

	G_FreeEntity(marker);

	return bestWP;
}

int NAV_FindClosestWaypointForPoint2(vec3_t point)
{
	//FIXME: can we make this a static ent?
	gentity_t* marker = G_Spawn();

	if (!marker)
	{
		return WAYPOINT_NONE;
	}

	G_SetOrigin(marker, point);

	VectorSet(marker->r.mins, -16, -16, -6); //includes stepsize
	VectorSet(marker->r.maxs, 16, 16, 32);

	marker->clipmask = MASK_NPCSOLID;
	marker->waypoint = WAYPOINT_NONE;

	const int bestWP = trap->
		Nav_GetNearestNode((sharedEntity_t*)marker, marker->waypoint, NF_CLEAR_PATH, WAYPOINT_NONE);

	G_FreeEntity(marker);

	return bestWP;
}

/*
-------------------------
NAV_ClearBlockedInfo
-------------------------
*/

static void NAV_ClearBlockedInfo(const gentity_t* self)
{
	self->NPC->aiFlags &= ~NPCAI_BLOCKED;
	self->NPC->blockingEntNum = ENTITYNUM_WORLD;
}

/*
-------------------------
NAV_SetBlockedInfo
-------------------------
*/

static void NAV_SetBlockedInfo(const gentity_t* self, const int entId)
{
	self->NPC->aiFlags |= NPCAI_BLOCKED;
	self->NPC->blockingEntNum = entId;
}

/*
-------------------------
NAV_Steer
-------------------------
*/

int NAV_Steer(gentity_t* self, vec3_t dir, const float distance)
{
	vec3_t right_test = { 0 }, left_test = { 0 };
	vec3_t deviation = { 0 };
	trace_t tr = { 0 };
	const float right_ang = dir[YAW] + 45;
	const float left_ang = dir[YAW] - 45;

	//Get the steering angles
	VectorCopy(dir, deviation);
	deviation[YAW] = right_ang;

	AngleVectors(deviation, right_test, NULL, NULL);

	deviation[YAW] = left_ang;

	AngleVectors(deviation, left_test, NULL, NULL);

	//Find the end positions
	VectorMA(self->r.currentOrigin, distance, right_test, right_test);
	VectorMA(self->r.currentOrigin, distance, left_test, left_test);

	//Draw for debug purposes
	if (NAVDEBUG_showCollision)
	{
		G_DrawEdge(self->r.currentOrigin, right_test, EDGE_PATH);
		G_DrawEdge(self->r.currentOrigin, left_test, EDGE_PATH);
	}

	//Find the right influence
	NAV_CheckAhead(self, right_test, &tr, self->clipmask | CONTENTS_BOTCLIP);

	const float right_push = -45 * (1.0f - tr.fraction);

	//Find the left influence
	NAV_CheckAhead(self, left_test, &tr, self->clipmask | CONTENTS_BOTCLIP);

	const float left_push = 45 * (1.0f - tr.fraction);

	//Influence the mover to respond to the steering
	VectorCopy(dir, deviation);
	deviation[YAW] += left_push + right_push;

	return deviation[YAW];
}

/*
-------------------------
NAV_CheckAhead
-------------------------
*/

qboolean NAV_CheckAhead(const gentity_t* self, vec3_t end, trace_t* trace, int clipmask)
{
	vec3_t mins = { 0 };

	//Offset the step height
	VectorSet(mins, self->r.mins[0], self->r.mins[1], self->r.mins[2] + STEPSIZE);

	trap->Trace(trace, self->r.currentOrigin, mins, self->r.maxs, end, self->s.number, clipmask, qfalse, 0, 0);

	if (trace->startsolid && trace->contents & CONTENTS_BOTCLIP)
	{
		//started inside do not enter, so ignore them
		clipmask &= ~CONTENTS_BOTCLIP;
		trap->Trace(trace, self->r.currentOrigin, mins, self->r.maxs, end, self->s.number, clipmask, qfalse, 0, 0);
	}
	//Do a simple check
	if (trace->allsolid == qfalse && trace->startsolid == qfalse && trace->fraction == 1.0f)
		return qtrue;

	//See if we're too far above
	if (fabs(self->r.currentOrigin[2] - end[2]) > 48)
		return qfalse;

	//This is a work around
	const float radius = self->r.maxs[0] > self->r.maxs[1] ? self->r.maxs[0] : self->r.maxs[1];
	const float dist = Distance(self->r.currentOrigin, end);
	const float tFrac = 1.0f - radius / dist;

	if (trace->fraction >= tFrac)
		return qtrue;

	//Do a special check for doors
	if (trace->entityNum < ENTITYNUM_WORLD)
	{
		const gentity_t* blocker = &g_entities[trace->entityNum];

		if (VALIDSTRING(blocker->classname))
		{
			if (G_EntIsUnlockedDoor(blocker->s.number))
				//if ( Q_stricmp( blocker->classname, "func_door" ) == 0 )
			{
				//We're too close, try and avoid the door (most likely stuck on a lip)
				if (DistanceSquared(self->r.currentOrigin, trace->endpos) < MIN_DOOR_BLOCK_DIST_SQR)
					return qfalse;

				return qtrue;
			}
		}
	}

	return qfalse;
}

/*
-------------------------
NAV_TestBypass
-------------------------
*/

static qboolean NAV_TestBypass(gentity_t* self, const float yaw, const float blocked_dist, vec3_t movedir)
{
	trace_t tr = { 0 };
	vec3_t avoidAngles = { 0 };
	vec3_t block_test = { 0 }, block_pos = { 0 };

	VectorClear(avoidAngles);
	avoidAngles[YAW] = yaw;

	AngleVectors(avoidAngles, block_test, NULL, NULL);
	VectorMA(self->r.currentOrigin, blocked_dist, block_test, block_pos);

	if (NAVDEBUG_showCollision)
	{
		G_DrawEdge(self->r.currentOrigin, block_pos, EDGE_BLOCKED);
	}

	//See if we're clear to move in that direction
	if (NAV_CheckAhead(self, block_pos, &tr, self->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP))
	{
		VectorCopy(block_test, movedir);

		return qtrue;
	}

	return qfalse;
}

/*
-------------------------
NAV_Bypass
-------------------------
*/

static qboolean NAV_Bypass(gentity_t* self, gentity_t* blocker, vec3_t blocked_dir, const float blocked_dist, vec3_t movedir)
{
	float dot = 0.0f;
	vec3_t right = { 0 };

	//Draw debug info if requested
	if (NAVDEBUG_showCollision)
	{
		G_DrawEdge(self->r.currentOrigin, blocker->r.currentOrigin, EDGE_NORMAL);
	}

	AngleVectors(self->r.currentAngles, NULL, right, NULL);

	//Get the blocked direction
	const float yaw = vectoyaw(blocked_dir);

	//Get the avoid radius
	const float avoidRadius = sqrt(blocker->r.maxs[0] * blocker->r.maxs[0] + blocker->r.maxs[1] * blocker->r.maxs[1]) +
		sqrt(self->r.maxs[0] * self->r.maxs[0] + self->r.maxs[1] * self->r.maxs[1]);

	//See if we're inside our avoidance radius
	float arcAngle = blocked_dist <= avoidRadius ? 135 : avoidRadius / blocked_dist * 90;

	//FIXME: Although the below code will cause the NPC to take the "better" route, it can cause NPCs to become stuck on
	//		 one another in certain situations where both decide to take the same direction.

	//Check to see what dir the other guy is moving in (if any) and pick the opposite dir
	if (blocker->client && !VectorCompare(blocker->client->ps.velocity, vec3_origin))
	{
		vec3_t blocker_movedir = { 0 };
		VectorNormalize2(blocker->client->ps.velocity, blocker_movedir);
		dot = DotProduct(blocker_movedir, blocked_dir);
		if (dot < 0.35f && dot > -0.35f)
		{
			//he's moving to the side of me
			vec3_t block_pos = { 0 };
			trace_t tr = { 0 };
			VectorScale(blocker_movedir, -1, blocker_movedir);
			VectorMA(self->r.currentOrigin, blocked_dist, blocker_movedir, block_pos);
			if (NAV_CheckAhead(self, block_pos, &tr, self->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP))
			{
				VectorCopy(blocker_movedir, movedir);
				return qtrue;
			}
		}
	}

	//FIXME: this makes NPCs stack up and ping-pong like crazy.
	//			Need to keep track of this and stop trying after a while
	dot = DotProduct(blocked_dir, right);

	//Go right on the first try if that works better
	if (dot < 0.0f)
		arcAngle *= -1;

	//Test full, best position first
	if (NAV_TestBypass(self, AngleNormalize360(yaw + arcAngle), blocked_dist, movedir))
		return qtrue;

	//Try a smaller arc
	if (NAV_TestBypass(self, AngleNormalize360(yaw + arcAngle * 0.5f), blocked_dist, movedir))
		return qtrue;

	//Try the other direction
	if (NAV_TestBypass(self, AngleNormalize360(yaw + arcAngle * -1), blocked_dist, movedir))
		return qtrue;

	//Try the other direction more precisely
	if (NAV_TestBypass(self, AngleNormalize360(yaw + arcAngle * -1 * 0.5f), blocked_dist, movedir))
		return qtrue;

	//Unable to go around
	return qfalse;
}

/*
-------------------------
NAV_MoveBlocker
-------------------------
*/

static qboolean NAV_MoveBlocker(const gentity_t* self, vec3_t shove_dir)
{
	//FIXME: This is a temporary method for making blockers move

	//FIXME: This will, of course, push blockers off of cliffs, into walls and all over the place

	vec3_t temp_dir = { 0 }, forward = { 0 };

	vectoangles(shove_dir, temp_dir);

	temp_dir[YAW] += 45;
	AngleVectors(temp_dir, forward, NULL, NULL);

	VectorScale(forward, SHOVE_SPEED, self->client->ps.velocity);
	self->client->ps.velocity[2] += SHOVE_LIFT;

	//self->NPC->shoveDebounce = level.time + 100;

	return qtrue;
}

/*
-------------------------
NAV_ResolveBlock
-------------------------
*/

static qboolean NAV_ResolveBlock(gentity_t* self, gentity_t* blocker, vec3_t blocked_dir)
{
	//Stop double waiting
	if (blocker->NPC && blocker->NPC->blockingEntNum == self->s.number)
		return qtrue;

	//For now, just complain about it
	NPC_Blocked(self, blocker);
	NPC_FaceEntity(blocker, qtrue);

	return qfalse;
}

/*
-------------------------
NAV_TrueCollision
-------------------------
*/

static qboolean NAV_TrueCollision(const gentity_t* self, const gentity_t* blocker, vec3_t movedir, vec3_t blocked_dir)
{
	vec3_t velocityDir = { 0 };
	vec3_t testPos = { 0 };
	vec3_t ptmins = { 0 }, ptmaxs = { 0 }, tmins = { 0 }, tmaxs = { 0 };

	//TODO: Handle all ents
	if (blocker->client == NULL)
		return qfalse;

	//Get the player's move direction and speed
	const float speed = VectorNormalize2(self->client->ps.velocity, velocityDir);

	//See if it's even feasible
	const float dot = DotProduct(movedir, velocityDir);

	if (dot < 0.85)
		return qfalse;

	VectorMA(self->r.currentOrigin, speed * FRAMETIME, velocityDir, testPos);

	VectorAdd(blocker->r.currentOrigin, blocker->r.mins, tmins);
	VectorAdd(blocker->r.currentOrigin, blocker->r.maxs, tmaxs);

	VectorAdd(testPos, self->r.mins, ptmins);
	VectorAdd(testPos, self->r.maxs, ptmaxs);

	if (G_BoundsOverlap(ptmins, ptmaxs, tmins, tmaxs))
	{
		VectorCopy(velocityDir, blocked_dir);
		return qtrue;
	}

	return qfalse;
}

/*
-------------------------
NAV_StackedCanyon
-------------------------
*/

static qboolean NAV_StackedCanyon(const gentity_t* self, const gentity_t* blocker, vec3_t pathDir)
{
	vec3_t perp = { 0 }, cross = { 0 }, test = { 0 };
	int extraClip = CONTENTS_BOTCLIP;
	trace_t tr = { 0 };

	PerpendicularVector(perp, pathDir);
	CrossProduct(pathDir, perp, cross);

	const float avoidRadius = sqrt(blocker->r.maxs[0] * blocker->r.maxs[0] + blocker->r.maxs[1] * blocker->r.maxs[1]) +
		sqrt(self->r.maxs[0] * self->r.maxs[0] + self->r.maxs[1] * self->r.maxs[1]);

	VectorMA(blocker->r.currentOrigin, avoidRadius, cross, test);

	trap->Trace(&tr, test, self->r.mins, self->r.maxs, test, self->s.number, self->clipmask | extraClip, qfalse, 0, 0);
	if (tr.startsolid && tr.contents & CONTENTS_BOTCLIP)
	{
		//started inside do not enter, so ignore them
		extraClip &= ~CONTENTS_BOTCLIP;
		trap->Trace(&tr, test, self->r.mins, self->r.maxs, test, self->s.number, self->clipmask | extraClip, qfalse, 0,
			0);
	}

	if (NAVDEBUG_showCollision)
	{
		vec3_t mins = { 0 }, maxs = { 0 };
		vec3_t RED = { 1.0f, 0.0f, 0.0f };

		VectorAdd(test, self->r.mins, mins);
		VectorAdd(test, self->r.maxs, maxs);
		G_Cube(mins, maxs, RED, 0.25);
	}

	if (tr.startsolid == qfalse && tr.allsolid == qfalse)
		return qfalse;

	VectorMA(blocker->r.currentOrigin, -avoidRadius, cross, test);

	trap->Trace(&tr, test, self->r.mins, self->r.maxs, test, self->s.number, self->clipmask | extraClip, qfalse, 0, 0);
	if (tr.startsolid && tr.contents & CONTENTS_BOTCLIP)
	{
		//started inside do not enter, so ignore them
		extraClip &= ~CONTENTS_BOTCLIP;
		trap->Trace(&tr, test, self->r.mins, self->r.maxs, test, self->s.number, self->clipmask | extraClip, qfalse, 0,
			0);
	}

	if (tr.startsolid == qfalse && tr.allsolid == qfalse)
		return qfalse;

	if (NAVDEBUG_showCollision)
	{
		vec3_t mins = { 0 }, maxs = { 0 };
		vec3_t RED = { 1.0f, 0.0f, 0.0f };

		VectorAdd(test, self->r.mins, mins);
		VectorAdd(test, self->r.maxs, maxs);
		G_Cube(mins, maxs, RED, 0.25);
	}

	return qtrue;
}

/*
-------------------------
NAV_ResolveEntityCollision
-------------------------
*/

static qboolean NAV_ResolveEntityCollision(gentity_t* self, gentity_t* blocker, vec3_t movedir, vec3_t pathDir)
{
	vec3_t blocked_dir = { 0 };

	//Doors are ignored
	if (G_EntIsUnlockedDoor(blocker->s.number))
		//if ( Q_stricmp( blocker->classname, "func_door" ) == 0 )
	{
		if (DistanceSquared(self->r.currentOrigin, blocker->r.currentOrigin) > MIN_DOOR_BLOCK_DIST_SQR)
			return qtrue;
	}

	VectorSubtract(blocker->r.currentOrigin, self->r.currentOrigin, blocked_dir);
	const float blocked_dist = VectorNormalize(blocked_dir);

	//Make sure an actual collision is going to happen
	//	if ( NAV_PredictCollision( self, blocker, movedir, blocked_dir ) == qfalse )
	//		return qtrue;

	//See if we can get around the blocker at all (only for player!)
	if (blocker->s.number >= 0 && blocker->s.number < MAX_CLIENTS)
	{
		if (NAV_StackedCanyon(self, blocker, pathDir))
		{
			NPC_Blocked(self, blocker);
			NPC_FaceEntity(blocker, qtrue);

			return qfalse;
		}
	}

	//First, attempt to walk around the blocker
	if (NAV_Bypass(self, blocker, blocked_dir, blocked_dist, movedir))
		return qtrue;

	//Second, attempt to calculate a good move position for the blocker
	if (NAV_ResolveBlock(self, blocker, blocked_dir))
		return qtrue;

	return qfalse;
}

/*
-------------------------
NAV_TestForBlocked
-------------------------
*/

qboolean NAV_TestForBlocked(gentity_t* self, gentity_t* goal, gentity_t* blocker, const float distance, int* flags)
{
	if (goal == NULL)
		return qfalse;

	if (blocker->s.eType == ET_ITEM)
		return qfalse;

	if (NAV_HitNavGoal(blocker->r.currentOrigin, blocker->r.mins, blocker->r.maxs, goal->r.currentOrigin, 12, qfalse))
	{
		*flags |= NIF_BLOCKED;

		if (distance <= MIN_STOP_DIST)
		{
			NPC_Blocked(self, blocker);
			NPC_FaceEntity(blocker, qtrue);
			return qtrue;
		}
	}

	return qfalse;
}

/*
-------------------------
NAV_AvoidCollsion
-------------------------
*/

qboolean NAV_AvoidCollision(gentity_t* self, gentity_t* goal, navInfo_t* info)
{
	// SAFETY: prevent NULL dereference (fixes C6011)
	if (self == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "NAV_AvoidCollision: self is NULL\n");
		return qtrue; // safest fallback: treat as no collision
	}

	vec3_t movedir = { 0 };
	vec3_t movepos = { 0 };

	// Clear our block info for this frame
	NAV_ClearBlockedInfo(NPCS.NPC);

	// Cap our distance
	if (info->distance > MAX_COLL_AVOID_DIST)
	{
		info->distance = MAX_COLL_AVOID_DIST;
	}

	// Get an end position
	VectorMA(self->r.currentOrigin, info->distance, info->direction, movepos);
	VectorCopy(info->direction, movedir);

	if (self->NPC && (self->NPC->aiFlags & NPCAI_NO_COLL_AVOID))
	{
		return qtrue;
	}

	// Now test against entities
	if (NAV_CheckAhead(self, movepos, &info->trace, CONTENTS_BODY) == qfalse)
	{
		info->blocker = &g_entities[info->trace.entityNum];
		info->flags |= NIF_COLLISION;

		if (goal == info->blocker)
			return qtrue;

		if (NAV_TestForBlocked(self, goal, info->blocker, info->distance, &info->flags) == qtrue)
			return qfalse;

		if (info->flags & NIF_BLOCKED)
			return qtrue;

		if (NAV_ResolveEntityCollision(self, info->blocker, movedir, info->pathDirection) == qfalse)
			return qfalse;

		VectorCopy(movedir, info->direction);
		return qtrue;
	}

	if (NAVDEBUG_showCollision)
	{
		G_DrawEdge(self->r.currentOrigin, movepos, EDGE_PATH);
	}

	return qtrue;
}

// a door standing open, not moving: its open place is pos1 for a START_OPEN door (SP_func_door swaps them), else pos2.
// Its panel can still be in the way of an NPC's straight line to the next waypoint (he brushes the edge of it), but
// the doorway is open: that must not mark the edge failed. ns_starpad (DH 2026-12-10): the cockpit doors start open
// and are used only by the end cinematic; Lando inside_ship3 -> t164 grazed one panel, the edge through the doorway
// was failed for good and he never found his way back in to the console (inside_ship4), so the fuel panels stayed off.
static qboolean NAV_DoorStandsOpen(const gentity_t* door)
{
	if (door->spawnflags & 1)
	{
		return door->moverState == MOVER_POS1 ? qtrue : qfalse;
	}
	return door->moverState == MOVER_POS2 ? qtrue : qfalse;
}

/*
-------------------------
NAV_TestBestNode
-------------------------
*/

int NAV_TestBestNode(const gentity_t* self, const int startID, const int endID, const qboolean failEdge)
{
	//check only against architectrure
	vec3_t end = { 0 };
	trace_t trace = { 0 };
	vec3_t mins = { 0 };
	int clipmask = NPCS.NPC->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP;

	//get the position for the test choice
	trap->Nav_GetNodePosition(endID, end);

	//Offset the step height
	VectorSet(mins, self->r.mins[0], self->r.mins[1], self->r.mins[2] + STEPSIZE);

	trap->Trace(&trace, self->r.currentOrigin, mins, self->r.maxs, end, self->s.number, clipmask, qfalse, 0, 0);

	if (trace.startsolid && trace.contents & CONTENTS_BOTCLIP)
	{
		//started inside do not enter, so ignore them
		clipmask &= ~CONTENTS_BOTCLIP;
		trap->Trace(&trace, self->r.currentOrigin, mins, self->r.maxs, end, self->s.number, clipmask, qfalse, 0, 0);
	}
	//Do a simple check
	if (trace.allsolid == qfalse && trace.startsolid == qfalse && trace.fraction == 1.0f)
	{
		//it's clear
		return endID;
	}

	//See if we're too far above
	if (self->s.weapon != WP_SABER && fabs(self->r.currentOrigin[2] - end[2]) > 48)
	{
	}
	else
	{
		//This is a work around
		const float radius = self->r.maxs[0] > self->r.maxs[1] ? self->r.maxs[0] : self->r.maxs[1];
		const float dist = Distance(self->r.currentOrigin, end);
		const float tFrac = 1.0f - radius / dist;

		if (trace.fraction >= tFrac)
		{
			//it's clear
			return endID;
		}
	}

	//Do a special check for doors
	if (trace.entityNum < ENTITYNUM_WORLD)
	{
		const gentity_t* blocker = &g_entities[trace.entityNum];

		if VALIDSTRING(blocker->classname)
		{
			//special case: doors are architecture, but are dynamic, like entitites
			if (G_EntIsUnlockedDoor(blocker->s.number))
				//if ( Q_stricmp( blocker->classname, "func_door" ) == 0 )
			{
				//it's unlocked, go for it
				//We're too close, try and avoid the door (most likely stuck on a lip)
				if (DistanceSquared(self->r.currentOrigin, trace.endpos) < MIN_DOOR_BLOCK_DIST_SQR)
				{
					return startID;
				}
				//we can keep heading to the door, it should open
				if (self->s.weapon != WP_SABER && fabs(self->r.currentOrigin[2] - end[2]) > 48)
				{
					//too far above
				}
				else
				{
					return endID;
				}
			}
			else if (G_EntIsDoor(blocker->s.number))
			{
				//a locked door!
				//path is blocked by a locked door, mark it as such if instructed to do so
				// (not one standing open: the way through it is free, we only brush its panel - NAV_DoorStandsOpen)
				if (failEdge && !NAV_DoorStandsOpen(blocker))
				{
					trap->Nav_AddFailedEdge(self->s.number, startID, endID);
				}
			}
			else if (G_EntIsBreakable(blocker->s.number))
			{
				//do same for breakable brushes/models/glass?
				//path is blocked by a breakable, mark it as such if instructed to do so
				if (failEdge)
				{
					trap->Nav_AddFailedEdge(self->s.number, startID, endID);
				}
			}
			else if (G_EntIsRemovableUsable(blocker->s.number))
			{
				//and removable usables
				//path is blocked by a removable usable, mark it as such if instructed to do so
				if (failEdge)
				{
					trap->Nav_AddFailedEdge(self->s.number, startID, endID);
				}
			}
			else if (blocker->targetname && blocker->s.solid == SOLID_BMODEL && (blocker->r.contents &
				CONTENTS_MONSTERCLIP || blocker->r.contents & CONTENTS_BOTCLIP))
			{
				//some other kind of do not enter entity brush that will probably be removed
				//path is blocked by a removable brushent, mark it as such if instructed to do so
				if (failEdge)
				{
					trap->Nav_AddFailedEdge(self->s.number, startID, endID);
				}
			}
		}
	}
	//path is blocked
	//use the fallback choice
	return startID;
}

/*
-------------------------
NAV_GetNearestNode
-------------------------
*/

int NAV_GetNearestNode(gentity_t* self, const int lastNode)
{
	return trap->Nav_GetNearestNode((sharedEntity_t*)self, lastNode, NF_CLEAR_PATH, WAYPOINT_NONE);
}

/*
-------------------------
NAV_MicroError
-------------------------
*/

static qboolean NAV_MicroError(vec3_t start, vec3_t end)
{
	if (VectorCompare(start, end))
	{
		if (DistanceSquared(NPCS.NPC->r.currentOrigin, start) < 8 * 8)
		{
			return qtrue;
		}
	}

	return qfalse;
}

/*
-------------------------
NAV_MoveToGoal
-------------------------
*/

int NAV_MoveToGoal(gentity_t* self, navInfo_t* info)
{
	vec3_t origin = { 0 }, end = { 0 };

	//Must have a goal entity to move there
	if (self->NPC->goalEntity == NULL)
		return WAYPOINT_NONE;

	//Check special player optimizations
	if (self->NPC->goalEntity->s.number >= 0 && self->NPC->goalEntity->s.number < MAX_CLIENTS)
	{
		//If we couldn't find the point, then we won't be able to this turn
		if (self->NPC->goalEntity->waypoint == WAYPOINT_NONE)
			return WAYPOINT_NONE;

		//NOTENOTE: Otherwise trust this waypoint for the whole frame (reduce all unnecessary calculations)
	}
	else
	{
		//Find the target's waypoint
		if ((self->NPC->goalEntity->waypoint = NAV_GetNearestNode(self->NPC->goalEntity,
			self->NPC->goalEntity->waypoint)) == WAYPOINT_NONE)
			return WAYPOINT_NONE;
	}

	//Find our waypoint
	if ((self->waypoint = NAV_GetNearestNode(self, self->lastWaypoint)) == WAYPOINT_NONE)
		return WAYPOINT_NONE;

	int bestNode = trap->Nav_GetBestNode(self->waypoint, self->NPC->goalEntity->waypoint, NODE_NONE);

	if (bestNode == WAYPOINT_NONE)
	{
		if (NAVDEBUG_showEnemyPath)
		{
			vec3_t neworigin = { 0 }, torigin = { 0 };

			trap->Nav_GetNodePosition(self->NPC->goalEntity->waypoint, torigin);
			trap->Nav_GetNodePosition(self->waypoint, neworigin);

			G_DrawNode(torigin, NODE_GOAL);
			G_DrawNode(neworigin, NODE_GOAL);
			G_DrawNode(self->NPC->goalEntity->r.currentOrigin, NODE_START);
		}

		return WAYPOINT_NONE;
	}

	//Check this node
	bestNode = NAV_TestBestNode(self, bestNode, self->NPC->goalEntity->waypoint, qfalse);

	//trace_t	trace;

	//Get this position
	trap->Nav_GetNodePosition(bestNode, origin);
	trap->Nav_GetNodePosition(self->waypoint, end);

	//Basically, see if the path we have isn't helping
	//if ( NAV_MicroError( origin, end ) )
	//	return WAYPOINT_NONE;

	//Test the path connection from our current position to the best node
	if (NAV_CheckAhead(self, origin, &info->trace, self->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP) == qfalse)
	{
		//First attempt to move to the closest point on the line between the waypoints
		G_FindClosestPointOnLineSegment(origin, end, self->r.currentOrigin, origin);

		//See if we can go there
		if (NAV_CheckAhead(self, origin, &info->trace, self->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP) == qfalse)
		{
			//Just move towards our current waypoint
			bestNode = self->waypoint;
			trap->Nav_GetNodePosition(bestNode, origin);
		}
	}

	//Setup our new move information
	VectorSubtract(origin, self->r.currentOrigin, info->direction);
	info->distance = VectorNormalize(info->direction);

	VectorSubtract(end, origin, info->pathDirection);
	VectorNormalize(info->pathDirection);

	//Draw any debug info, if requested
	if (NAVDEBUG_showEnemyPath)
	{
		vec3_t dest = { 0 }, start = { 0 };

		//Get the positions
		trap->Nav_GetNodePosition(self->NPC->goalEntity->waypoint, dest);
		trap->Nav_GetNodePosition(bestNode, start);

		//Draw the route
		G_DrawNode(start, NODE_START);
		G_DrawNode(dest, NODE_GOAL);
		trap->Nav_ShowPath(self->waypoint, self->NPC->goalEntity->waypoint);
	}

	return bestNode;
}

/*
-------------------------
waypoint_testDirection
-------------------------
*/

static unsigned int waypoint_testDirection(vec3_t origin, const float yaw, const unsigned int minDist)
{
#endif
	vec3_t trace_dir = { 0 }, test_pos = { 0 };
	vec3_t maxs = { 0 }, mins = { 0 };
#ifdef SP_GAME
	trace_t tr;

	//Setup the mins and max
	VectorSet(maxs, DEFAULT_MAXS_0, DEFAULT_MAXS_1, DEFAULT_MAXS_2);
	VectorSet(mins, DEFAULT_MINS_0, DEFAULT_MINS_1, DEFAULT_MINS_2 + STEPSIZE);

	//Get our test direction
	const vec3_t angles = { 0, yaw, 0 };
#else
	vec3_t angles = { 0 };
	trace_t tr = { 0 };

	//Setup the mins and max
	VectorSet(maxs, 15, 15, DEFAULT_MAXS_2);
	VectorSet(mins, -15, -15, DEFAULT_MINS_2 + STEPSIZE);

	//Get our test direction
	VectorSet(angles, 0, yaw, 0);
#endif
	AngleVectors(angles, trace_dir, NULL, NULL);

	//Move ahead
	VectorMA(origin, minDist, trace_dir, test_pos);

	SHR_Trace(&tr, origin, mins, maxs, test_pos, ENTITYNUM_NONE,
		CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP);

#ifdef SP_GAME
	return minDist * tr.fraction; //return actual dist completed
}

/*
-------------------------
waypoint_getRadius
-------------------------
*/

static float waypoint_getRadius(gentity_t* ent)
{
	float minDist = MAX_RADIUS_CHECK + 1; // (unsigned int) -1;

	for (int i = 0; i < YAW_ITERATIONS; i++)
	{
		const float dist = waypoint_testDirection(ent->currentOrigin, 360.0f / YAW_ITERATIONS * i, minDist);

		if (dist < minDist)
			minDist = dist;
	}

	return minDist + DEFAULT_MAXS_0;
}

/*QUAKED waypoint  (0.7 0.7 0) (-20 -20 -24) (20 20 45) SOLID_OK DROP_TO_FLOOR
a place to go.

SOLID_OK - only use if placing inside solid is unavoidable in map, but may be clear in-game (ie: at the bottom of a tall, solid lift that starts at the top position)
DROP_TO_FLOOR - will cause the point to auto drop to the floor

radius is automatically calculated in-world.
"targetJump" is a special edge that only guys who can jump will cross (so basically Jedi)
*/
extern int delayedShutDown;

void SP_waypoint(gentity_t* ent)
{
	VectorSet(ent->mins, DEFAULT_MINS_0, DEFAULT_MINS_1, DEFAULT_MINS_2);
	VectorSet(ent->maxs, DEFAULT_MAXS_0, DEFAULT_MAXS_1, DEFAULT_MAXS_2);
#else
	//return (unsigned int) ( (float) MAX_RADIUS_CHECK * tr.fraction );
	return (unsigned int)((float)minDist * tr.fraction);
}

/*
-------------------------
waypoint_getRadius
-------------------------
*/

static unsigned int waypoint_getRadius(gentity_t* ent)
{
	unsigned int minDist = MAX_RADIUS_CHECK + 1; // (unsigned int) -1;

	for (int i = 0; i < YAW_ITERATIONS; i++)
	{
		const unsigned int dist = waypoint_testDirection(ent->r.currentOrigin, 360.0f / YAW_ITERATIONS * i, minDist);

		if (dist < minDist)
			minDist = dist;
	}

	return minDist;
}

/*QUAKED waypoint  (0.7 0.7 0) (-16 -16 -24) (16 16 32) SOLID_OK
a place to go.

SOLID_OK - only use if placing inside solid is unavoidable in map, but may be clear in-game (ie: at the bottom of a tall, solid lift that starts at the top position)

radius is automatically calculated in-world.
*/
void SP_waypoint(gentity_t* ent)
{
	if (navCalculatePaths)
	{
		VectorSet(ent->r.mins, -15, -15, DEFAULT_MINS_2);
		VectorSet(ent->r.maxs, 15, 15, DEFAULT_MAXS_2);
#endif

	ent->SHR_contents = CONTENTS_TRIGGER;
	ent->clipmask = MASK_DEADSOLID;

	SHR_LinkEntity(ent);

	ent->count = -1;
	ent->classname = "waypoint";

#ifdef SP_GAME
	if (ent->spawnflags & 2)
	{
		ent->currentOrigin[2] += 128.0f;
	}
#endif

	if (!(ent->spawnflags & 1) && G_CheckInSolid(ent, qtrue))
	{
		//if not SOLID_OK, and in solid
		ent->SHR_maxs[2] = CROUCH_MAXS_2;
		if (G_CheckInSolid(ent, qtrue))
		{
#ifdef SP_GAME
			gi.Printf(S_COLOR_RED"ERROR: Waypoint %s at %s in solid!\n", ent->targetname, vtos(ent->currentOrigin));
			G_FreeEntity(ent);
			return;
		}
	}

	ent->radius = waypoint_getRadius(ent);
	NAV::SpawnedPoint(ent);
#else
				Com_Printf(S_COLOR_RED"ERROR: Waypoint %s at %s in solid!\n", ent->targetname,
					vtos(ent->r.currentOrigin));
				G_FreeEntity(ent);
				return;
			}
		}

		const unsigned int radius = waypoint_getRadius(ent);

		ent->health = trap->Nav_AddRawPoint(ent->r.currentOrigin, ent->spawnflags, radius);
		NAV_StoreWaypoint(ent);
		G_FreeEntity(ent);
		return;
	}
#endif

	G_FreeEntity(ent);
}

/*QUAKED waypoint_small  (0.7 0.7 0) (-2 -2 -24) (2 2 32) SOLID_OK
SOLID_OK - only use if placing inside solid is unavoidable in map, but may be clear in-game (ie: at the bottom of a tall, solid lift that starts at the top position)
DROP_TO_FLOOR - will cause the point to auto drop to the floor
*/
void SP_waypoint_small(gentity_t* ent)
{
#ifndef SP_GAME
	if (navCalculatePaths)
	{
#endif
	VectorSet(ent->SHR_mins, -2, -2, DEFAULT_MINS_2);
	VectorSet(ent->SHR_maxs, 2, 2, DEFAULT_MAXS_2);

	ent->SHR_contents = CONTENTS_TRIGGER;
	ent->clipmask = MASK_DEADSOLID;

	SHR_LinkEntity(ent);

	ent->count = -1;
	ent->classname = "waypoint";

	if (!(ent->spawnflags & 1) && G_CheckInSolid(ent, qtrue))
	{
		ent->SHR_maxs[2] = CROUCH_MAXS_2;
		if (G_CheckInSolid(ent, qtrue))
		{
#ifdef SP_GAME
			gi.Printf(S_COLOR_RED"ERROR: Waypoint_small %s at %s in solid!\n", ent->targetname,
				vtos(ent->currentOrigin));
			assert(0);
#ifndef FINAL_BUILD
			if (!g_entities[ENTITYNUM_WORLD].s.radius) {	//not a region
				G_Error("Waypoint_small %s at %s in solid!\n", ent->targetname, vtos(ent->currentOrigin));
			}
#endif
			G_FreeEntity(ent);
			return;
		}
	}

	ent->radius = 2; // radius
	NAV::SpawnedPoint(ent);

	G_FreeEntity(ent);
}

/*QUAKED waypoint_navgoal (0.3 1 0.3) (-20 -20 -24) (20 20 40) SOLID_OK DROP_TO_FLOOR NO_AUTO_CONNECT
A waypoint for script navgoals
Not included in navigation data

DROP_TO_FLOOR - will cause the point to auto drop to the floor
NO_AUTO_CONNECT - will not automatically connect to any other points, you must then connect it by hand

SOLID_OK - only use if placing inside solid is unavoidable in map, but may be clear in-game (ie: at the bottom of a tall, solid lift that starts at the top position)

targetname - name you would use in script when setting a navgoal (like so:)

  For example: if you give this waypoint a targetname of "console", make an NPC go to it in a script like so:

  set ("navgoal", "console");

radius - how far from the navgoal an ent can be before it thinks it reached it - default is "0" which means no radius check, just have to touch it

*/

void SP_waypoint_navgoal(gentity_t* ent)
{
	int radius = ent->radius ? ent->radius : 12;
#else
				Com_Printf(S_COLOR_RED"ERROR: Waypoint_small %s at %s in solid!\n", ent->targetname,
					vtos(ent->r.currentOrigin));
				assert(0);
				G_FreeEntity(ent);
				return;
			}
		}

		ent->health = trap->Nav_AddRawPoint(ent->r.currentOrigin, ent->spawnflags, 2);
		NAV_StoreWaypoint(ent);
		G_FreeEntity(ent);
		return;
	}

	G_FreeEntity(ent);
}

/*QUAKED waypoint_navgoal (0.3 1 0.3) (-16 -16 -24) (16 16 32) SOLID_OK
A waypoint for script navgoals
Not included in navigation data

SOLID_OK - only use if placing inside solid is unavoidable in map, but may be clear in-game (ie: at the bottom of a tall, solid lift that starts at the top position)

targetname - name you would use in script when setting a navgoal (like so:)

  For example: if you give this waypoint a targetname of "console", make an NPC go to it in a script like so:

  set ("navgoal", "console");

radius - how far from the navgoal an ent can be before it thinks it reached it - default is "0" which means no radius check, just have to touch it
*/

// Missions (SP maps): SP puts every waypoint_navgoal into its nav graph too, with its target links (g_navigator.cpp
// NAV::SpawnedPoint, PT_GOALNODE), and map makers linked waypoints through them: ns_starpad's ramp into the fuel ship
// runs t159 - t164 (a navgoal) - t165, so in MP Lando stood below it for good. MP's graph has only such hard links, so
// a navgoal becomes a node only when a link reaches it (a node without edges would be some NPC's "nearest node" with
// no way anywhere): NAV_CalculatePaths adds them. (DH 2026-12-10)
#define MAX_NAVGOAL_NODES	256	// (bespin_streets has the most navgoals: 107)
typedef struct navgoalNode_s
{
	waypointData_t links;
	vec3_t origin;
	int spawnflags;
	unsigned int radius;
} navgoalNode_t;
static navgoalNode_t navgoalNodes[MAX_NAVGOAL_NODES];
static int numNavgoalNodes = 0;

// Missions: the point's jump link (SP's fifth target, "a special edge that only guys who can jump will cross"). It is
// read from the entity's keys while it spawns; free play has no use for it. (2026-12-22)
static void NAV_ReadTargetJump(waypointData_t* links)
{
	char* name = NULL;

	links->targetJump[0] = 0;
	if (level.gametype == GT_SINGLE_PLAYER && G_SpawnString("targetJump", "", &name) && name)
	{
		Q_strncpyz(links->targetJump, name, MAX_QPATH);
	}
}

static void NAV_StoreNavgoal(gentity_t* ent)
{
	if (level.gametype != GT_SINGLE_PLAYER || !navCalculatePaths || !ent->targetname || !ent->targetname[0]
		|| numNavgoalNodes >= MAX_NAVGOAL_NODES)
	{
		return;
	}
	navgoalNode_t* goal = &navgoalNodes[numNavgoalNodes++];
	memset(goal, 0, sizeof * goal);
	Q_strncpyz(goal->links.targetname, ent->targetname, MAX_QPATH);
	Q_strncpyz(goal->links.target, ent->target ? ent->target : "", MAX_QPATH);
	Q_strncpyz(goal->links.target2, ent->target2 ? ent->target2 : "", MAX_QPATH);
	Q_strncpyz(goal->links.target3, ent->target3 ? ent->target3 : "", MAX_QPATH);
	Q_strncpyz(goal->links.target4, ent->target4 ? ent->target4 : "", MAX_QPATH);
	NAV_ReadTargetJump(&goal->links);
	goal->links.nodeID = -1;
	VectorCopy(ent->r.currentOrigin, goal->origin);
	goal->spawnflags = ent->spawnflags;
	goal->radius = waypoint_getRadius(ent);
}

void SP_waypoint_navgoal(gentity_t* ent)
{
	const int radius = ent->radius ? (int)ent->radius | NAVGOAL_USE_RADIUS : 12;
#endif

	VectorSet(ent->SHR_mins, -16, -16, -24);
	VectorSet(ent->SHR_maxs, 16, 16, 32);
	ent->s.origin[2] += 0.125;
	if (!(ent->spawnflags & 1) && G_CheckInSolid(ent, qfalse))
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_RED"ERROR: Waypoint_navgoal %s at %s in solid!\n", ent->targetname, vtos(ent->currentOrigin));
		assert(0);
#ifndef FINAL_BUILD
		if (!g_entities[ENTITYNUM_WORLD].s.radius) {	//not a region
			G_Error("Waypoint_navgoal %s at %s in solid!\n", ent->targetname, vtos(ent->currentOrigin));
		}
#endif
#else
		Com_Printf(S_COLOR_RED"ERROR: Waypoint_navgoal %s at %s in solid!\n", ent->targetname,
			vtos(ent->r.currentOrigin));
		assert(0);
	}
	// (as in SP a navgoal in solid stays out of the graph, SOLID_OK or not; the check above, without a clipmask, hits
	// nothing. One that only stands a little in the floor is not in solid: kor1's "j6", one unit deep, was missing, and
	// with it the jump down to it. 2026-12-23)
	ent->clipmask = MASK_DEADSOLID;
	ent->r.mins[2] += STEPSIZE;
	if (!G_CheckInSolid(ent, qfalse))
	{
		NAV_StoreNavgoal(ent);
#endif
	}
	TAG_Add(ent->targetname, NULL, ent->s.origin, ent->s.angles, radius, RTF_NAVGOAL);

	ent->classname = "navgoal";

#ifdef SP_GAME
	SpawnedPoint(ent, NAV::PT_GOALNODE);
#endif

	G_FreeEntity(ent);
	//can't do this, they need to be found later by some functions, though those could be fixed, maybe?
}

/*QUAKED waypoint_navgoal_8 (0.3 1 0.3) (-8 -8 -24) (8 8 32) SOLID_OK
A waypoint for script navgoals, 8 x 8 size
Not included in navigation data

SOLID_OK - only use if placing inside solid is unavoidable in map, but may be clear in-game (ie: at the bottom of a tall, solid lift that starts at the top position)

targetname - name you would use in script when setting a navgoal (like so:)

  For example: if you give this waypoint a targetname of "console", make an NPC go to it in a script like so:

  set ("navgoal", "console");

You CANNOT set a radius on these navgoals, they are touch-reach ONLY
*/
void SP_waypoint_navgoal_8(gentity_t* ent)
{
	VectorSet(ent->SHR_mins, -8, -8, -24);
	VectorSet(ent->SHR_maxs, 8, 8, 32);
	ent->s.origin[2] += 0.125;
	if (!(ent->spawnflags & 1) && G_CheckInSolid(ent, qfalse))
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_RED"ERROR: Waypoint_navgoal_8 %s at %s in solid!\n", ent->targetname,
			vtos(ent->currentOrigin));
#ifndef FINAL_BUILD
		if (!g_entities[ENTITYNUM_WORLD].s.radius) {	//not a region
			G_Error("Waypoint_navgoal_8 %s at %s in solid!", ent->targetname, vtos(ent->currentOrigin));
		}
#endif
#else
		Com_Printf(S_COLOR_RED"ERROR: Waypoint_navgoal_8 %s at %s in solid!\n", ent->targetname,
			vtos(ent->r.currentOrigin));
#endif
		assert(0);
	}

	TAG_Add(ent->targetname, NULL, ent->s.origin, ent->s.angles, 8, RTF_NAVGOAL);

	ent->classname = "navgoal";
	G_FreeEntity(ent);
	//can't do this, they need to be found later by some functions, though those could be fixed, maybe?
}

/*QUAKED waypoint_navgoal_4 (0.3 1 0.3) (-4 -4 -24) (4 4 32) SOLID_OK
A waypoint for script navgoals, 4 x 4 size
Not included in navigation data

SOLID_OK - only use if placing inside solid is unavoidable in map, but may be clear in-game (ie: at the bottom of a tall, solid lift that starts at the top position)

targetname - name you would use in script when setting a navgoal (like so:)

  For example: if you give this waypoint a targetname of "console", make an NPC go to it in a script like so:

  set ("navgoal", "console");

You CANNOT set a radius on these navgoals, they are touch-reach ONLY
*/
void SP_waypoint_navgoal_4(gentity_t* ent)
{
	VectorSet(ent->SHR_mins, -4, -4, -24);
	VectorSet(ent->SHR_maxs, 4, 4, 32);
	ent->s.origin[2] += 0.125;
	if (!(ent->spawnflags & 1) && G_CheckInSolid(ent, qfalse))
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_RED"ERROR: Waypoint_navgoal_4 %s at %s in solid!\n", ent->targetname,
			vtos(ent->currentOrigin));
#ifndef FINAL_BUILD
		if (!g_entities[ENTITYNUM_WORLD].s.radius) {	//not a region
			G_Error("Waypoint_navgoal_4 %s at %s in solid!", ent->targetname, vtos(ent->currentOrigin));
		}
#endif
#else
		Com_Printf(S_COLOR_RED"ERROR: Waypoint_navgoal_4 %s at %s in solid!\n", ent->targetname,
			vtos(ent->r.currentOrigin));
#endif
		assert(0);
	}

	TAG_Add(ent->targetname, NULL, ent->s.origin, ent->s.angles, 4, RTF_NAVGOAL);

	ent->classname = "navgoal";
	G_FreeEntity(ent);
	//can't do this, they need to be found later by some functions, though those could be fixed, maybe?
}

/*QUAKED waypoint_navgoal_2 (0.3 1 0.3) (-2 -2 -24) (2 2 32) SOLID_OK
A waypoint for script navgoals, 2 x 2 size
Not included in navigation data

SOLID_OK - only use if placing inside solid is unavoidable in map, but may be clear in-game (ie: at the bottom of a tall, solid lift that starts at the top position)

targetname - name you would use in script when setting a navgoal (like so:)

  For example: if you give this waypoint a targetname of "console", make an NPC go to it in a script like so:

  set ("navgoal", "console");

You CANNOT set a radius on these navgoals, they are touch-reach ONLY
*/
void SP_waypoint_navgoal_2(gentity_t* ent)
{
	VectorSet(ent->SHR_mins, -2, -2, -24);
	VectorSet(ent->SHR_maxs, 2, 2, 32);
	ent->s.origin[2] += 0.125;
	if (!(ent->spawnflags & 1) && G_CheckInSolid(ent, qfalse))
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_RED"ERROR: Waypoint_navgoal_2 %s at %s in solid!\n", ent->targetname,
			vtos(ent->currentOrigin));
#ifndef FINAL_BUILD
		if (!g_entities[ENTITYNUM_WORLD].s.radius) {	//not a region
			G_Error("Waypoint_navgoal_2 %s at %s in solid!", ent->targetname, vtos(ent->currentOrigin));
		}
#endif
#else
		Com_Printf(S_COLOR_RED"ERROR: Waypoint_navgoal_2 %s at %s in solid!\n", ent->targetname,
			vtos(ent->r.currentOrigin));
#endif
		assert(0);
	}

	TAG_Add(ent->targetname, NULL, ent->s.origin, ent->s.angles, 2, RTF_NAVGOAL);

	ent->classname = "navgoal";
	G_FreeEntity(ent);
	//can't do this, they need to be found later by some functions, though those could be fixed, maybe?
}

/*QUAKED waypoint_navgoal_1 (0.3 1 0.3) (-1 -1 -24) (1 1 32) SOLID_OK
A waypoint for script navgoals, 1 x 1 size
Not included in navigation data

SOLID_OK - only use if placing inside solid is unavoidable in map, but may be clear in-game (ie: at the bottom of a tall, solid lift that starts at the top position)

targetname - name you would use in script when setting a navgoal (like so:)

  For example: if you give this waypoint a targetname of "console", make an NPC go to it in a script like so:

  set ("navgoal", "console");

You CANNOT set a radius on these navgoals, they are touch-reach ONLY
*/
void SP_waypoint_navgoal_1(gentity_t* ent)
{
	VectorSet(ent->SHR_mins, -1, -1, -24);
	VectorSet(ent->SHR_maxs, 1, 1, 32);
	ent->s.origin[2] += 0.125;
	if (!(ent->spawnflags & 1) && G_CheckInSolid(ent, qfalse))
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_RED"ERROR: Waypoint_navgoal_1 %s at %s in solid!\n", ent->targetname,
			vtos(ent->currentOrigin));
#ifndef FINAL_BUILD
		if (!g_entities[ENTITYNUM_WORLD].s.radius) {	//not a region
			G_Error("Waypoint_navgoal_1 %s at %s in solid!", ent->targetname, vtos(ent->currentOrigin));
		}
#endif
#else
		Com_Printf(S_COLOR_RED"ERROR: Waypoint_navgoal_1 %s at %s in solid!\n", ent->targetname,
			vtos(ent->r.currentOrigin));
#endif
		assert(0);
	}

	TAG_Add(ent->targetname, NULL, ent->s.origin, ent->s.angles, 1, RTF_NAVGOAL);

	ent->classname = "navgoal";
	G_FreeEntity(ent);
	//can't do this, they need to be found later by some functions, though those could be fixed, maybe?
}

/*
-------------------------
Svcmd_Nav_f
-------------------------
*/

void Svcmd_Nav_f()
{
#ifdef SP_GAME
	const char* cmd = gi.argv(1);

	if (Q_stricmp(cmd, "show") == 0)
	{
		cmd = gi.argv(2);
#else
	char cmd[1024] = { 0 };
	trap->Argv(1, cmd, 1024);

	if (Q_stricmp(cmd, "show") == 0)
	{
		trap->Argv(2, cmd, 1024);
#endif

		if (Q_stricmp(cmd, "all") == 0)
		{
			NAVDEBUG_showNodes = !NAVDEBUG_showNodes;

			//NOTENOTE: This causes the two states to sync up if they aren't already
#ifdef SP_GAME
			NAVDEBUG_showCollision = NAVDEBUG_showNavGoals =
				NAVDEBUG_showCombatPoints = NAVDEBUG_showEnemyPath =
				NAVDEBUG_showEdges = NAVDEBUG_showNearest = NAVDEBUG_showRadius = NAVDEBUG_showNodes;
#else
			NAVDEBUG_showCollision = NAVDEBUG_showNavGoals =
				NAVDEBUG_showCombatPoints = NAVDEBUG_showEnemyPath =
				NAVDEBUG_showEdges = NAVDEBUG_showRadius = NAVDEBUG_showNodes;
#endif
		}
		else if (Q_stricmp(cmd, "nodes") == 0)
		{
			NAVDEBUG_showNodes = !NAVDEBUG_showNodes;
		}
		else if (Q_stricmp(cmd, "radius") == 0)
		{
			NAVDEBUG_showRadius = !NAVDEBUG_showRadius;
		}
		else if (Q_stricmp(cmd, "edges") == 0)
		{
			NAVDEBUG_showEdges = !NAVDEBUG_showEdges;
		}
		else if (Q_stricmp(cmd, "testpath") == 0)
		{
			NAVDEBUG_showTestPath = !NAVDEBUG_showTestPath;
		}
		else if (Q_stricmp(cmd, "enemypath") == 0)
		{
			NAVDEBUG_showEnemyPath = !NAVDEBUG_showEnemyPath;
		}
		else if (Q_stricmp(cmd, "combatpoints") == 0)
		{
			NAVDEBUG_showCombatPoints = !NAVDEBUG_showCombatPoints;
		}
		else if (Q_stricmp(cmd, "navgoals") == 0)
		{
			NAVDEBUG_showNavGoals = !NAVDEBUG_showNavGoals;
		}
		else if (Q_stricmp(cmd, "collision") == 0)
		{
			NAVDEBUG_showCollision = !NAVDEBUG_showCollision;
		}
#ifdef SP_GAME
		else if (Q_stricmp(cmd, "grid") == 0)
		{
			NAVDEBUG_showGrid = !NAVDEBUG_showGrid;
		}
		else if (Q_stricmp(cmd, "nearest") == 0)
		{
			NAVDEBUG_showNearest = !NAVDEBUG_showNearest;
		}
		else if (Q_stricmp(cmd, "lines") == 0)
		{
			NAVDEBUG_showPointLines = !NAVDEBUG_showPointLines;
		}
	}
	else if (Q_stricmp(cmd, "set") == 0)
	{
		cmd = gi.argv(2);

		if (Q_stricmp(cmd, "testgoal") == 0)
		{
			//	NAVDEBUG_curGoal = navigator.GetNearestNode( &g_entities[0], g_entities[0].waypoint, NF_CLEAR_PATH, WAYPOINT_NONE );
		}
	}
	else if (Q_stricmp(cmd, "goto") == 0)
	{
		cmd = gi.argv(2);
		NAV::TeleportTo(&g_entities[0], cmd);
	}
	else if (Q_stricmp(cmd, "gotonum") == 0)
	{
		cmd = gi.argv(2);
		NAV::TeleportTo(&g_entities[0], atoi(cmd));
	}
	else if (Q_stricmp(cmd, "totals") == 0)
	{
		NAV::ShowStats();
#else
	}
	else if (Q_stricmp(cmd, "set") == 0)
	{
		trap->Argv(2, cmd, 1024);

		if (Q_stricmp(cmd, "testgoal") == 0)
		{
			NAVDEBUG_curGoal = trap->Nav_GetNearestNode((sharedEntity_t*)&g_entities[0], g_entities[0].waypoint,
				NF_CLEAR_PATH, WAYPOINT_NONE);
		}
	}
	else if (Q_stricmp(cmd, "totals") == 0)
	{
		Com_Printf("Navigation Totals:\n");
		Com_Printf("------------------\n");
		Com_Printf("Total Nodes:         %d\n", trap->Nav_GetNumNodes());
		Com_Printf("Total Combat Points: %d\n", level.numCombatPoints);
#endif
	}
	else
	{
		//Print the available commands
		Com_Printf("nav - valid commands\n---\n");
		Com_Printf("show\n - nodes\n - edges\n - testpath\n - enemypath\n - combatpoints\n - navgoals\n---\n");
#ifdef SP_GAME
		Com_Printf("goto\n ---\n");
		Com_Printf("gotonum\n ---\n");
		Com_Printf("totals\n ---\n");
		Com_Printf("set\n - testgoal\n---\n");
	}
}

//
//JWEIER ADDITIONS START

bool navCalculatePaths = false;

bool NAVDEBUG_showNodes = false;
bool NAVDEBUG_showRadius = false;
bool NAVDEBUG_showEdges = false;
bool NAVDEBUG_showTestPath = false;
bool NAVDEBUG_showEnemyPath = false;
bool NAVDEBUG_showCombatPoints = false;
bool NAVDEBUG_showNavGoals = false;
bool NAVDEBUG_showCollision = false;
int NAVDEBUG_curGoal = 0;
bool NAVDEBUG_showGrid = false;
bool NAVDEBUG_showNearest = false;
bool NAVDEBUG_showPointLines = false;
#else
		Com_Printf("set\n - testgoal\n---\n");
	}
}

//
//JWEIER ADDITIONS START

qboolean navCalculatePaths = qfalse;

qboolean NAVDEBUG_showNodes = qfalse;
qboolean NAVDEBUG_showRadius = qfalse;
qboolean NAVDEBUG_showEdges = qfalse;
qboolean NAVDEBUG_showTestPath = qfalse;
qboolean NAVDEBUG_showEnemyPath = qfalse;
qboolean NAVDEBUG_showCombatPoints = qfalse;
qboolean NAVDEBUG_showNavGoals = qfalse;
qboolean NAVDEBUG_showCollision = qfalse;
int NAVDEBUG_curGoal = 0;

/*
-------------------------
NAV_CalculatePaths
-------------------------
*/
#ifndef FINAL_BUILD
int fatalErrors = 0;
char* fatalErrorPointer = NULL;
char	fatalErrorString[4096];
static qboolean NAV_WaypointsTooFar(gentity_t* wp1, gentity_t* wp2)
{
	if (Distance(wp1->r.currentOrigin, wp2->r.currentOrigin) > 1024)
	{
		char	temp[1024];
		int		len;
		fatalErrors++;
		if (!wp1->targetname && !wp2->targetname)
		{
			Com_sprintf(temp, sizeof(temp), S_COLOR_RED"Waypoint conn %s->%s > 1024\n", vtos(wp1->r.currentOrigin), vtos(wp2->r.currentOrigin));
		}
		else if (!wp1->targetname)
		{
			Com_sprintf(temp, sizeof(temp), S_COLOR_RED"Waypoint conn %s->%s > 1024\n", vtos(wp1->r.currentOrigin), wp2->targetname);
		}
		else if (!wp2->targetname)
		{
			Com_sprintf(temp, sizeof(temp), S_COLOR_RED"Waypoint conn %s->%s > 1024\n", wp1->targetname, vtos(wp2->r.currentOrigin));
		}
		else
		{//they both have valid targetnames
			Com_sprintf(temp, sizeof(temp), S_COLOR_RED"Waypoint conn %s->%s > 1024\n", wp1->targetname, wp2->targetname);
		}
		len = strlen(temp);
		if ((fatalErrorPointer - fatalErrorString) + len >= sizeof(fatalErrorString))
		{
			Com_Error(ERR_DROP, "%s%s%dTOO MANY FATAL NAV ERRORS!!!\n", fatalErrorString, temp, fatalErrors);
			return qtrue;
		}
		strcat(fatalErrorPointer, temp);
		fatalErrorPointer += len;
		return qtrue;
	}
	else
	{
		return qfalse;
	}
}
#endif

static int numStoredWaypoints = 0;
//static waypointData_t *tempWaypointList=0;
static waypointData_t tempWaypointList[MAX_STORED_WAYPOINTS]; //rwwFIXMEFIXME: Need.. dynamic.. memory

static int numNavJumpLinks = 0; // (NAV_StoreJumpLinks)

void NAV_ClearStoredWaypoints(void)
{
	numStoredWaypoints = 0;
	numNavgoalNodes = 0;
	numNavJumpLinks = 0;
}

void NAV_StoreWaypoint(const gentity_t* ent)
{
	/*
	if ( !tempWaypointList )
	{
		//tempWaypointList = (waypointData_t *) trap->Malloc(sizeof(waypointData_t)*MAX_STORED_WAYPOINTS, TAG_TEMP_WORKSPACE, qtrue);

		int size = sizeof(waypointData_t)*MAX_STORED_WAYPOINTS;
		trap->TrueMalloc((void **)&tempWaypointList, size);
		memset(tempWaypointList, 0, size);
	}
	*/

	if (numStoredWaypoints >= MAX_STORED_WAYPOINTS)
	{
		//trap->Error( ERR_DROP, "Too many waypoints!  (%d > %d)\n", numStoredWaypoints, MAX_STORED_WAYPOINTS );
		//rwwFIXMEFIXME: commented this out so I can load some of the SP levels.
		return;
	}
	// (the list is used again on each map: nothing of the last one's waypoint in this place)
	memset(&tempWaypointList[numStoredWaypoints], 0, sizeof tempWaypointList[numStoredWaypoints]);
	if (ent->targetname)
	{
		Q_strncpyz(tempWaypointList[numStoredWaypoints].targetname, ent->targetname, MAX_QPATH);
	}
	if (ent->target)
	{
		Q_strncpyz(tempWaypointList[numStoredWaypoints].target, ent->target, MAX_QPATH);
	}
	if (ent->target2)
	{
		Q_strncpyz(tempWaypointList[numStoredWaypoints].target2, ent->target2, MAX_QPATH);
	}
	if (ent->target3)
	{
		Q_strncpyz(tempWaypointList[numStoredWaypoints].target3, ent->target3, MAX_QPATH);
	}
	if (ent->target4)
	{
		Q_strncpyz(tempWaypointList[numStoredWaypoints].target4, ent->target4, MAX_QPATH);
	}
	NAV_ReadTargetJump(&tempWaypointList[numStoredWaypoints]);
	tempWaypointList[numStoredWaypoints].nodeID = ent->health;

	numStoredWaypoints++;
}

// a link goes to every waypoint of that name, as in SP (g_navigator.cpp, "Connect To Hand Designed Targets"). It took
// only the first one here: where a map gave two waypoints the same name, the way behind the second one was missing.
// t2_rancor: the four freed prisoners stood in the hall for good, so the mission could not be finished. (2026-12-22)
static void NAV_ConnectStoredWaypoint(const int from, const char* targetname)
{
	if (!targetname || !targetname[0])
	{
		return;
	}
	for (int i = 0; i < numStoredWaypoints; i++)
	{
		if (i != from && tempWaypointList[i].targetname[0] && !Q_stricmp(targetname, tempWaypointList[i].targetname))
		{
			trap->Nav_HardConnect(tempWaypointList[from].nodeID, tempWaypointList[i].nodeID);
		}
	}
}

// does one of these links (target .. target4) name <name>?
static qboolean NAV_LinksName(const waypointData_t* links, const char* name)
{
	return !Q_stricmp(links->target, name) || !Q_stricmp(links->target2, name) || !Q_stricmp(links->target3, name)
		|| !Q_stricmp(links->target4, name) ? qtrue : qfalse;
}

// Missions: the navgoals a link reaches (their own targets naming a waypoint or another such navgoal, or a waypoint's
// or navgoal's target naming them) become nodes and stored waypoints, so the hard links below take them in
static void NAV_AddLinkedNavgoals(void)
{
	qboolean linked[MAX_NAVGOAL_NODES] = { 0 };
	qboolean more = qtrue;

	while (more)
	{
		// (a navgoal reached only through another navgoal: until nothing new is reached)
		more = qfalse;
		for (int i = 0; i < numNavgoalNodes; i++)
		{
			const waypointData_t* goal = &navgoalNodes[i].links;
			if (linked[i])
			{
				continue;
			}
			for (int w = 0; w < numStoredWaypoints && !linked[i]; w++)
			{
				if (NAV_LinksName(&tempWaypointList[w], goal->targetname)
					|| (tempWaypointList[w].targetname[0] && NAV_LinksName(goal, tempWaypointList[w].targetname)))
				{
					linked[i] = qtrue;
				}
			}
			for (int j = 0; j < numNavgoalNodes && !linked[i]; j++)
			{
				if (j != i && linked[j] && (NAV_LinksName(&navgoalNodes[j].links, goal->targetname)
					|| NAV_LinksName(goal, navgoalNodes[j].links.targetname)))
				{
					linked[i] = qtrue;
				}
			}
			if (linked[i])
			{
				more = qtrue;
			}
		}
	}
	int added = 0;
	for (int i = 0; i < numNavgoalNodes && numStoredWaypoints < MAX_STORED_WAYPOINTS; i++)
	{
		if (linked[i])
		{
			navgoalNode_t* goal = &navgoalNodes[i];
			goal->links.nodeID = trap->Nav_AddRawPoint(goal->origin, goal->spawnflags, goal->radius);
			tempWaypointList[numStoredWaypoints++] = goal->links;
			added++;
		}
	}
	if (added && developer.integer)
	{
		Com_Printf("Missions: %i navgoals linked into the waypoint graph\n", added);
	}
}

// Missions: the map's jump links, as SP's nav graph has them (g_navigator.cpp, the WE_JUMPING edges): from a point with
// "targetJump" to every point of that name, a way both ways for an NPC who can jump (SCF_NAV_CAN_JUMP) and for nobody
// else. The engine's net knows no such edges - its ranks are one table for everybody - so they are kept here, and
// NPC_JumpRoute_Direction (NPC_move.c) plans a jumper's way over the net and these links. Without them kor2's or vjun1's
// Reborn stood below the ledge the player had jumped on. A navgoal with such a link that the net does not have
// (NAV_AddLinkedNavgoals) stays out of it: nobody else could go on from there. (2026-12-22)
static navJumpLink_t navJumpLinks[MAX_NAV_JUMP_LINKS];

int NAV_GetJumpLinks(const navJumpLink_t** links)
{
	*links = navJumpLinks;
	return numNavJumpLinks;
}

// the stored waypoints (with the navgoals of the net), then the other navgoals
static const waypointData_t* NAV_JumpPoint(const int i, int* node, vec3_t pos)
{
	if (i < numStoredWaypoints)
	{
		*node = tempWaypointList[i].nodeID;
		trap->Nav_GetNodePosition(*node, pos);
		return &tempWaypointList[i];
	}
	if (navgoalNodes[i - numStoredWaypoints].links.nodeID != -1)
	{
		return NULL; // (it is one of the stored waypoints)
	}
	*node = -2 - (i - numStoredWaypoints);
	VectorCopy(navgoalNodes[i - numStoredWaypoints].origin, pos);
	return &navgoalNodes[i - numStoredWaypoints].links;
}

static void NAV_StoreJumpLinks(void)
{
	const int num = numStoredWaypoints + numNavgoalNodes;

	numNavJumpLinks = 0;
	if (level.gametype != GT_SINGLE_PLAYER)
	{
		return;
	}
	for (int i = 0; i < num; i++)
	{
		navJumpLink_t link = { 0 };
		const waypointData_t* from = NAV_JumpPoint(i, &link.node[0], link.pos[0]);

		if (!from || !from->targetJump[0])
		{
			continue;
		}
		for (int j = 0; j < num; j++)
		{
			const waypointData_t* to = NAV_JumpPoint(j, &link.node[1], link.pos[1]);
			qboolean have = qfalse;

			if (!to || link.node[0] == link.node[1] || Q_stricmp(to->targetname, from->targetJump))
			{
				continue;
			}
			for (int k = 0; k < numNavJumpLinks && !have; k++)
			{
				have = navJumpLinks[k].node[0] == link.node[1] && navJumpLinks[k].node[1] == link.node[0] ? qtrue : qfalse;
			}
			if (!have && numNavJumpLinks < MAX_NAV_JUMP_LINKS)
			{
				navJumpLinks[numNavJumpLinks++] = link;
			}
		}
	}
	if (numNavJumpLinks && developer.integer)
	{
		Com_Printf("Missions: %i jump links\n", numNavJumpLinks);
	}
}

void NAV_CalculatePaths(const char* filename, int checksum)
{
#ifdef _DISABLED
	if (!tempWaypointList)
	{
		return;
	}
#endif //_DISABLED

#ifndef FINAL_BUILD
	fatalErrors = 0;
	memset(fatalErrorString, 0, sizeof(fatalErrorString));
	fatalErrorPointer = &fatalErrorString[0];
#endif
	NAV_AddLinkedNavgoals();

#if _HARD_CONNECT

	//Find all connections and hard connect them
	for (int i = 0; i < numStoredWaypoints; i++)
	{
		NAV_ConnectStoredWaypoint(i, tempWaypointList[i].target);
		NAV_ConnectStoredWaypoint(i, tempWaypointList[i].target2);
		NAV_ConnectStoredWaypoint(i, tempWaypointList[i].target3);
		NAV_ConnectStoredWaypoint(i, tempWaypointList[i].target4);
	}

#endif

	//Remove all waypoints now that they're done
	//trap->Free(tempWaypointList);
	/*
	trap->TrueFree((void **)&tempWaypointList);
	tempWaypointList=0;
	*/

	//Now check all blocked edges, mark failed ones
	trap->Nav_CheckBlockedEdges();

	trap->Nav_SetPathsCalculated(qfalse);
	//navigator.pathsCalculated = qfalse;

	NAV_StoreJumpLinks();

	//Calculate the paths based on the supplied waypoints
	//trap->Nav_CalculatePaths();

	//Save the resulting information
	/*
	if ( trap->Nav_Save( filename, checksum ) == qfalse )
	{
		Com_Printf("Unable to save navigations data for map \"%s\" (checksum:%d)\n", filename, checksum );
	}
	*/
#ifndef FINAL_BUILD
	if (fatalErrors)
	{
		//Com_Error( ERR_DROP, "%s%d FATAL NAV ERRORS\n", fatalErrorString, fatalErrors );
		Com_Printf("%s%d FATAL NAV ERRORS\n", fatalErrorString, fatalErrors);
	}
#endif
}

/*
-------------------------
NAV_Shutdown
-------------------------
*/

void NAV_Shutdown(void)
{
	trap->Nav_Free();
}

/*
-------------------------
NAV_ShowDebugInfo
-------------------------
*/

void NAV_ShowDebugInfo(void)
{
	if (NAVDEBUG_showNodes)
	{
		trap->Nav_ShowNodes();
	}

	if (NAVDEBUG_showEdges)
	{
		trap->Nav_ShowEdges();
	}

	if (NAVDEBUG_showTestPath)
	{
		//Get the nearest node to the player
		int nearestNode = trap->Nav_GetNearestNode((sharedEntity_t*)&g_entities[0], g_entities[0].waypoint, NF_ANY,
			WAYPOINT_NONE);
		const int testNode = trap->Nav_GetBestNode(nearestNode, NAVDEBUG_curGoal, NODE_NONE);
		vec3_t dest = { 0 }, start = { 0 };

		nearestNode = NAV_TestBestNode(&g_entities[0], nearestNode, testNode, qfalse);

		//Show the connection

		//Get the positions
		trap->Nav_GetNodePosition(NAVDEBUG_curGoal, dest);
		trap->Nav_GetNodePosition(nearestNode, start);

		G_DrawNode(start, NODE_START);
		G_DrawNode(dest, NODE_GOAL);
		trap->Nav_ShowPath(nearestNode, NAVDEBUG_curGoal);
	}

	if (NAVDEBUG_showCombatPoints)
	{
		for (int i = 0; i < level.numCombatPoints; i++)
		{
			G_DrawCombatPoint(level.combatPoints[i].origin, 0);
		}
	}

	if (NAVDEBUG_showNavGoals)
	{
		TAG_ShowTags(RTF_NAVGOAL);
	}
}

/*
-------------------------
NAV_FindPlayerWaypoint
-------------------------
*/

void NAV_FindPlayerWaypoint(const int clNum)
{
	g_entities[clNum].waypoint = trap->Nav_GetNearestNode((sharedEntity_t*)&g_entities[clNum],
		g_entities[clNum].lastWaypoint, NF_CLEAR_PATH, WAYPOINT_NONE);
}
#endif

//
//JWEIER ADDITIONS END
