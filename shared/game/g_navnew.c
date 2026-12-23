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
#include "qcommon/q_shared.h"
#include "cgame/cg_local.h"
#endif
#include "game/b_local.h"

#ifdef SP_GAME
extern qboolean G_EntIsUnlockedDoor(int entityNum);
extern qboolean FlyingCreature(const gentity_t* ent);

constexpr auto MIN_DOOR_BLOCK_DIST = 16;
#define	MIN_DOOR_BLOCK_DIST_SQR		( MIN_DOOR_BLOCK_DIST * MIN_DOOR_BLOCK_DIST )
/*
-------------------------
NAV_HitNavGoal
-------------------------
*/

qboolean NAV_HitNavGoal(vec3_t point, vec3_t mins, vec3_t maxs, vec3_t dest, const int radius, const qboolean flying)
{
	vec3_t dmins = {}, dmaxs = {}, pmins = {}, pmaxs = {};

	if (radius)
	{
		//NOTE:  This needs to do a DistanceSquared on navgoals that had
		//			a radius manually set! We can't do the smaller navgoals against
		//			walls to get around this because player-sized traces to them
		//			from angles will not work... - MCG
		if (!flying)
		{
			//Allow for a little z difference
			vec3_t diff = {};
			VectorSubtract(point, dest, diff);
			if (fabs(diff[2]) <= 24)
			{
				diff[2] = 0;
			}
			return static_cast<qboolean>(VectorLengthSquared(diff) <= radius * radius);
		}
		//must hit exactly
		return static_cast<qboolean>(DistanceSquared(dest, point) <= radius * radius);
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
NAV_CheckAhead
-------------------------
*/

qboolean NAV_CheckAhead(const gentity_t* self, vec3_t end, trace_t& trace, int clipmask)
{
	vec3_t mins = {};

	//Offset the step height
	VectorSet(mins, self->mins[0], self->mins[1], self->mins[2] + STEPSIZE);

	gi.trace(&trace, self->currentOrigin, mins, self->maxs, end, self->s.number, clipmask,
		static_cast<EG2_Collision>(0), 0);

	if (trace.startsolid && trace.contents & CONTENTS_BOTCLIP)
	{
		//started inside do not enter, so ignore them
		clipmask &= ~CONTENTS_BOTCLIP;
		gi.trace(&trace, self->currentOrigin, mins, self->maxs, end, self->s.number, clipmask,
			static_cast<EG2_Collision>(0), 0);
	}
	//Do a simple check
	if (trace.allsolid == qfalse && trace.startsolid == qfalse && trace.fraction == 1.0f)
		return qtrue;

	//See if we're too far above
	if (fabs(self->currentOrigin[2] - end[2]) > 48)
		return qfalse;

	//This is a work around
	const float radius = self->maxs[0] > self->maxs[1] ? self->maxs[0] : self->maxs[1];
	const float dist = Distance(self->currentOrigin, end);
	const float tFrac = 1.0f - radius / dist;

	if (trace.fraction >= tFrac)
		return qtrue;

	//Do a special check for doors
	if (trace.entityNum < ENTITYNUM_WORLD)
	{
		const gentity_t* blocker = &g_entities[trace.entityNum];

		if VALIDSTRING(blocker->classname)
		{
			if (G_EntIsUnlockedDoor(blocker->s.number))
				//if ( Q_stricmp( blocker->classname, "func_door" ) == 0 )
			{
				//We're too close, try and avoid the door (most likely stuck on a lip)
				if (DistanceSquared(self->currentOrigin, trace.endpos) < MIN_DOOR_BLOCK_DIST_SQR)
					return qfalse;

				return qtrue;
			}
		}
	}

	return qfalse;
}

/*
-------------------------
NPC_ClearPathToGoal
-------------------------
*/

qboolean NPC_ClearPathToGoal(gentity_t* goal)
{
	trace_t trace;

	//Look ahead and see if we're clear to move to our goal position
	if (NAV_CheckAhead(NPC, goal->currentOrigin, trace, NPC->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP))
	{
		//VectorSubtract( goal->currentOrigin, NPC->currentOrigin, dir );
		return qtrue;
	}

	if (!FlyingCreature(NPC))
	{
		//See if we're too far above
		if (fabs(NPC->currentOrigin[2] - goal->currentOrigin[2]) > 48)
			return qfalse;
	}

	//This is a work around
	const float radius = NPC->maxs[0] > NPC->maxs[1] ? NPC->maxs[0] : NPC->maxs[1];
	const float dist = Distance(NPC->currentOrigin, goal->currentOrigin);
	const float tFrac = 1.0f - radius / dist;

	if (trace.fraction >= tFrac)
		return qtrue;

	//See if we're looking for a navgoal
	if (goal->svFlags & SVF_NAVGOAL)
	{
		//Okay, didn't get all the way there, let's see if we got close enough:
		if (NAV_HitNavGoal(trace.endpos, NPC->mins, NPC->maxs, goal->currentOrigin, NPCInfo->goalRadius,
			FlyingCreature(NPC)))
		{
			//VectorSubtract(goal->currentOrigin, NPC->currentOrigin, dir);
			return qtrue;
		}
	}

	return qfalse;
}

qboolean NAV_DirSafe(const gentity_t* self, vec3_t dir, const float dist)
{
	vec3_t mins = {}, end = {};
	trace_t trace;

	VectorMA(self->currentOrigin, dist, dir, end);

	//Offset the step height
	VectorSet(mins, self->mins[0], self->mins[1], self->mins[2] + STEPSIZE);

	gi.trace(&trace, self->currentOrigin, mins, self->maxs, end, self->s.number, CONTENTS_BOTCLIP,
		static_cast<EG2_Collision>(0), 0);

	//Do a simple check
	if (trace.allsolid == qfalse && trace.startsolid == qfalse && trace.fraction == 1.0f)
	{
		return qtrue;
	}

	return qfalse;
}

qboolean NAV_MoveDirSafe(const gentity_t* self, const usercmd_t* cmd, const float distScale = 1.0f)
{
#else
#include "game/g_nav.h"
#include "game/g_public.h"
#include "game/g_local.h"
#include <qcommon\q_platform.h>
#include <qcommon\q_math.h>
#include <qcommon\q_shared.h>
#include "game/surfaceflags.h"
#include "game/bg_public.h"
#include <math.h>

qboolean NAV_CheckAhead(const gentity_t* self, vec3_t end, trace_t* trace, int clipmask);
qboolean NAV_TestForBlocked(gentity_t* self, gentity_t* goal, gentity_t* blocker, float distance, int* flags);
void G_Line(vec3_t start, vec3_t end, vec3_t color, float alpha);
void G_Cube(vec3_t mins, vec3_t maxs, vec3_t color, float alpha);
void G_CubeOutline(vec3_t mins, vec3_t maxs, int time, unsigned int color, float alpha);
void G_DrawEdge(vec3_t start, vec3_t end, int type);
void G_DrawNode(vec3_t origin, int type);
void G_DrawCombatPoint(vec3_t origin, int type);
void TAG_ShowTags(int flags);

qboolean NAV_CheckNodeFailedForEnt(const gentity_t* ent, const int nodeNum)
{
	//FIXME: must be a better way to do this
	for (int j = 0; j < MAX_FAILED_NODES; j++)
	{
		if (ent->failedWaypoints[j] == nodeNum + 1) //+1 because 0 is a valid nodeNum, but also the default
		{
			//we failed against this node
			return qtrue;
		}
	}
	return qfalse;
}

/*
-------------------------
NPC_UnBlocked
-------------------------
*/
static void NPC_ClearBlocked(const gentity_t* self)
{
	if (self->NPC == NULL)
		return;

	//self->NPC->aiFlags &= ~NPCAI_BLOCKED;
	self->NPC->blockingEntNum = ENTITYNUM_NONE;
}

static void NPC_SetBlocked(const gentity_t* self, const gentity_t* blocker)
{
	if (self->NPC == NULL)
		return;

	//self->NPC->aiFlags |= NPCAI_BLOCKED;
	self->NPC->blockedSpeechDebounceTime = level.time + MIN_BLOCKED_SPEECH_TIME + Q_flrand(0.0f, 1.0f) * 4000;
	self->NPC->blockingEntNum = blocker->s.number;
}

/*
-------------------------
NAVNEW_ClearPathBetweenPoints
-------------------------
*/
int NAVNEW_ClearPathBetweenPoints(vec3_t start, vec3_t end, vec3_t mins, vec3_t maxs, const int ignore,
	const int clipmask)
{
	trace_t trace = { 0 };

	//Test if they're even conceivably close to one another
	if (!trap->InPVS(start, end))
	{
		return ENTITYNUM_WORLD;
	}

	trap->Trace(&trace, start, mins, maxs, end, ignore, clipmask, qfalse, 0, 0);

	return trace.entityNum;
}

/*
-------------------------
NAVNEW_PushBlocker
-------------------------
*/
static void NAVNEW_PushBlocker(const gentity_t* self, const gentity_t* blocker, vec3_t right, const qboolean setBlockedInfo)
{
	//try pushing blocker to one side
	trace_t tr = { 0 };
	vec3_t mins = { 0 }, end = { 0 };
	float leftSucc = 0.0f;

	if (self->NPC->shoveCount > 30)
	{
		//don't push for more than 3 seconds;
		return;
	}

	if (blocker->s.number >= 0 && blocker->s.number < MAX_CLIENTS)
	{
		//never push the player
		return;
	}

	if (!blocker->client || !VectorCompare(blocker->client->pushVec, vec3_origin))
	{
		//someone else is pushing him, wait until they give up?
		return;
	}

	VectorCopy(blocker->r.mins, mins);
	mins[2] += STEPSIZE;

	const float moveamt = (self->r.maxs[1] + blocker->r.maxs[1]) * 1.2; //yes, magic number

	VectorMA(blocker->r.currentOrigin, -moveamt, right, end);
	trap->Trace(&tr, blocker->r.currentOrigin, mins, blocker->r.maxs, end, blocker->s.number,
		blocker->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
	if (!tr.startsolid && !tr.allsolid)
	{
		leftSucc = tr.fraction;
	}
	else
	{
		leftSucc = 0.0f;
	}

	if (leftSucc >= 1.0f)
	{
		//it's clear, shove him that way
		VectorScale(right, -moveamt, blocker->client->pushVec);
		blocker->client->pushVecTime = level.time + 2000;
	}
	else
	{
		float rightSucc = 0.0f;
		VectorMA(blocker->r.currentOrigin, moveamt, right, end);
		trap->Trace(&tr, blocker->r.currentOrigin, mins, blocker->r.maxs, end, blocker->s.number,
			blocker->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
		if (!tr.startsolid && !tr.allsolid)
		{
			rightSucc = tr.fraction;
		}
		else
		{
			rightSucc = 0.0f;
		}

		if (leftSucc == 0.0f && rightSucc == 0.0f)
		{
			//both sides failed
			if (d_patched.integer)
			{
				//use patch-style navigation
				blocker->client->pushVecTime = 0;
			}
			return;
		}

		if (rightSucc >= 1.0f)
		{
			//it's clear, shove him that way
			VectorScale(right, moveamt, blocker->client->pushVec);
			blocker->client->pushVecTime = level.time + 2000;
		}
		//if neither are enough, we probably can't get around him, but keep trying
		else if (leftSucc >= rightSucc)
		{
			//favor the left, all things being equal
			VectorScale(right, -moveamt, blocker->client->pushVec);
			blocker->client->pushVecTime = level.time + 2000;
		}
		else
		{
			VectorScale(right, moveamt, blocker->client->pushVec);
			blocker->client->pushVecTime = level.time + 2000;
		}
	}

	if (setBlockedInfo)
	{
		//we tried pushing
		self->NPC->shoveCount++;
	}
}

/*
-------------------------
NAVNEW_DanceWithBlocker
-------------------------
*/
static qboolean NAVNEW_DanceWithBlocker(gentity_t* self, const gentity_t* blocker, vec3_t movedir, vec3_t right)
{
	//sees if blocker has any lateral movement
	if (blocker->client && !VectorCompare(blocker->client->ps.velocity, vec3_origin))
	{
		vec3_t blocker_movedir = { 0 };

		VectorCopy(blocker->client->ps.velocity, blocker_movedir);
		blocker_movedir[2] = 0; //cancel any vertical motion
		const float dot = DotProduct(blocker_movedir, right);
		if (dot > 50.0f)
		{
			//he's moving to the right of me at a relatively good speed
			//go to my left
			VectorMA(movedir, -1, right, movedir);
			VectorNormalize(movedir);
			return qtrue;
		}
		if (dot > -50.0f)
		{
			//he's moving to the left of me at a relatively good speed
			//go to my right
			VectorAdd(right, movedir, movedir);
			VectorNormalize(movedir);
			return qtrue;
		}
	}
	return qfalse;
}

/*
-------------------------
NAVNEW_SidestepBlocker
-------------------------
*/
static qboolean NAVNEW_SidestepBlocker(const gentity_t* self, const gentity_t* blocker, vec3_t blocked_dir,
	const float blocked_dist,
	vec3_t movedir, vec3_t right)
{
	//trace to sides of blocker and see if either is clear
	trace_t tr = { 0 };
	vec3_t avoidAngles = { 0 };
	vec3_t avoidRight_dir = { 0 }, avoidLeft_dir = { 0 }, block_pos = { 0 }, mins = { 0 };
	float rightSucc = 0.0f, leftSucc = 0.0f;

	VectorCopy(self->r.mins, mins);
	mins[2] += STEPSIZE;

	//Get the blocked direction
	const float yaw = vectoyaw(blocked_dir);

	//Get the avoid radius
	const float avoidRadius = sqrt(blocker->r.maxs[0] * blocker->r.maxs[0] + blocker->r.maxs[1] * blocker->r.maxs[1]) +
		sqrt(self->r.maxs[0] * self->r.maxs[0] + self->r.maxs[1] * self->r.maxs[1]);

	//See if we're inside our avoidance radius
	float arcAngle = blocked_dist <= avoidRadius ? 135 : avoidRadius / blocked_dist * 90;

	VectorClear(avoidAngles);

	//need to stop it from ping-ponging, so we have a bit of a debounce time on which side you try
	if (self->NPC->sideStepHoldTime > level.time)
	{
		if (self->NPC->lastSideStepSide == -1) //left
		{
			arcAngle *= -1;
		} //else right
		avoidAngles[YAW] = AngleNormalize360(yaw + arcAngle);
		AngleVectors(avoidAngles, movedir, NULL, NULL);
		VectorMA(self->r.currentOrigin, blocked_dist, movedir, block_pos);
		trap->Trace(&tr, self->r.currentOrigin, mins, self->r.maxs, block_pos, self->s.number,
			self->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
		return tr.fraction == 1.0 && !tr.allsolid && !tr.startsolid;
	}

	//test right
	avoidAngles[YAW] = AngleNormalize360(yaw + arcAngle);
	AngleVectors(avoidAngles, avoidRight_dir, NULL, NULL);

	VectorMA(self->r.currentOrigin, blocked_dist, avoidRight_dir, block_pos);

	trap->Trace(&tr, self->r.currentOrigin, mins, self->r.maxs, block_pos, self->s.number,
		self->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);

	if (!tr.allsolid && !tr.startsolid)
	{
		if (tr.fraction >= 1.0f)
		{
			//all clear, go for it (favor the right if both are equal)
			VectorCopy(avoidRight_dir, movedir);
			self->NPC->lastSideStepSide = 1;
			self->NPC->sideStepHoldTime = level.time + 2000;
			return qtrue;
		}
		rightSucc = tr.fraction;
	}
	else
	{
		rightSucc = 0.0f;
	}

	//now test left
	arcAngle *= -1;

	avoidAngles[YAW] = AngleNormalize360(yaw + arcAngle);
	AngleVectors(avoidAngles, avoidLeft_dir, NULL, NULL);

	VectorMA(self->r.currentOrigin, blocked_dist, avoidLeft_dir, block_pos);

	trap->Trace(&tr, self->r.currentOrigin, mins, self->r.maxs, block_pos, self->s.number,
		self->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);

	if (!tr.allsolid && !tr.startsolid)
	{
		if (tr.fraction >= 1.0f)
		{
			//all clear, go for it (right side would have already succeeded if as good as this)
			VectorCopy(avoidLeft_dir, movedir);
			self->NPC->lastSideStepSide = -1;
			self->NPC->sideStepHoldTime = level.time + 2000;
			return qtrue;
		}
		leftSucc = tr.fraction;
	}
	else
	{
		leftSucc = 0.0f;
	}

	if (leftSucc == 0.0f && rightSucc == 0.0f)
	{
		//both sides failed
		return qfalse;
	}

	if (rightSucc * blocked_dist >= avoidRadius || leftSucc * blocked_dist >= avoidRadius)
	{
		//the traces hit something, but got a relatively good distance
		if (rightSucc >= leftSucc)
		{
			//favor the right, all things being equal
			VectorCopy(avoidRight_dir, movedir);
			self->NPC->lastSideStepSide = 1;
			self->NPC->sideStepHoldTime = level.time + 2000;
		}
		else
		{
			VectorCopy(avoidLeft_dir, movedir);
			self->NPC->lastSideStepSide = -1;
			self->NPC->sideStepHoldTime = level.time + 2000;
		}
		return qtrue;
	}

	//if neither are enough, we probably can't get around him
	return qfalse;
}

/*
-------------------------
NAVNEW_Bypass
-------------------------
*/
qboolean NAVNEW_Bypass(gentity_t* self, gentity_t* blocker, vec3_t blocked_dir, const float blocked_dist,
	vec3_t movedir,
	const qboolean setBlockedInfo)
{
	vec3_t moveangles = { 0 }, right = { 0 };

	//Draw debug info if requested
	if (NAVDEBUG_showCollision)
	{
		G_DrawEdge(self->r.currentOrigin, blocker->r.currentOrigin, EDGE_NORMAL);
	}

	vectoangles(movedir, moveangles);
	moveangles[2] = 0;
	AngleVectors(moveangles, NULL, right, NULL);

	//Check to see what dir the other guy is moving in (if any) and pick the opposite dir
	if (NAVNEW_DanceWithBlocker(self, blocker, movedir, right))
	{
		return qtrue;
	}

	//Okay, so he's not moving to my side, see which side of him is most clear
	if (NAVNEW_SidestepBlocker(self, blocker, blocked_dir, blocked_dist, movedir, right))
	{
		return qtrue;
	}

	//Neither side is clear, tell him to step aside
	NAVNEW_PushBlocker(self, blocker, right, setBlockedInfo);

	return qfalse;
}

/*
-------------------------
NAVNEW_CheckDoubleBlock
-------------------------
*/
qboolean NAVNEW_CheckDoubleBlock(const gentity_t* self, const gentity_t* blocker, vec3_t blocked_dir)
{
	//Stop double waiting
	if (blocker->NPC && blocker->NPC->blockingEntNum == self->s.number)
		return qtrue;

	return qfalse;
}

/*
-------------------------
NAVNEW_ResolveEntityCollision
-------------------------
*/
extern void CalcTeamDoorCenter(const gentity_t* ent, vec3_t center);

qboolean NAVNEW_ResolveEntityCollision(gentity_t* self, gentity_t* blocker, vec3_t movedir, vec3_t pathDir,
	const qboolean setBlockedInfo)
{
	vec3_t blocked_dir = { 0 };

	//Doors are ignored
	if (Q_stricmp(blocker->classname, "func_door") == 0)
	{
		vec3_t center = { 0 };
		CalcTeamDoorCenter(blocker, center);
		if (DistanceSquared(self->r.currentOrigin, center) > MIN_DOOR_BLOCK_DIST_SQR)
			return qtrue;
	}

	VectorSubtract(blocker->r.currentOrigin, self->r.currentOrigin, blocked_dir);
	const float blocked_dist = VectorNormalize(blocked_dir);

	//Make sure an actual collision is going to happen
	//	if ( NAVNEW_PredictCollision( self, blocker, movedir, blocked_dir ) == qfalse )
	//		return qtrue;

	//First, attempt to walk around the blocker or shove him out of the way
	if (NAVNEW_Bypass(self, blocker, blocked_dir, blocked_dist, movedir, setBlockedInfo))
		return qtrue;

	//Can't get around him... see if I'm blocking him too... if so, I need to just keep moving?
	if (NAVNEW_CheckDoubleBlock(self, blocker, blocked_dir))
		return qtrue;

	if (setBlockedInfo)
	{
		//Complain about it if we can
		NPC_SetBlocked(self, blocker);
	}

	return qfalse;
}

/*
-------------------------
NAVNEW_AvoidCollision
-------------------------
*/
qboolean NAVNEW_AvoidCollision(gentity_t* self, gentity_t* goal, navInfo_t* info, const qboolean setBlockedInfo,
	const int blockedMovesLimit)
{
	vec3_t movedir = { 0 };
	vec3_t movepos = { 0 };

	//Cap our distance
	if (info->distance > MAX_COLL_AVOID_DIST)
	{
		info->distance = MAX_COLL_AVOID_DIST;
	}

	//Get an end position
	VectorMA(self->r.currentOrigin, info->distance, info->direction, movepos);
	VectorCopy(info->direction, movedir);

	if (self->NPC && !(self->clipmask & CONTENTS_BODY))
	{
		// (2026-12-22) as SP (its steering tests with the NPC's own clipmask): one that goes through others - the actors of
		// a scene, SFB_NOTSOLID - does not walk around them either. In md_twj_jedi's opening Anakin went around the
		// player the camera carries along unseen, and stopped too near to it, his head out of the picture
		if (setBlockedInfo)
		{
			self->NPC->consecutiveBlockedMoves = 0;
		}
		return qtrue;
	}

	//Now test against entities
	if (NAV_CheckAhead(self, movepos, &info->trace, CONTENTS_BODY) == qfalse)
	{
		//Get the blocker
		info->blocker = &g_entities[info->trace.entityNum];
		info->flags |= NIF_COLLISION;

		//Ok to hit our goal entity
		if (goal == info->blocker)
			return qtrue;

		if (setBlockedInfo && self->NPC)
		{
			if (self->NPC->consecutiveBlockedMoves > blockedMovesLimit)
			{
				if (d_patched.integer)
				{
					//use patch-style navigation
					self->NPC->consecutiveBlockedMoves++;
				}
				NPC_SetBlocked(self, info->blocker);
				return qfalse;
			}
			self->NPC->consecutiveBlockedMoves++;
		}
		//See if we're moving along with them
		//if ( NAVNEW_TrueCollision( self, info->blocker, movedir, info->direction ) == qfalse )
		//	return qtrue;

		//Test for blocking by standing on goal
		if (NAV_TestForBlocked(self, goal, info->blocker, info->distance, &info->flags) == qtrue)
			return qfalse;

		//If the above function said we're blocked, don't do the extra checks
		/*
		if ( info->flags & NIF_BLOCKED )
			return qtrue;
		*/

		//See if we can get that entity to move out of our way
		if (NAVNEW_ResolveEntityCollision(self, info->blocker, movedir, info->pathDirection, setBlockedInfo) == qfalse)
			return qfalse;

		VectorCopy(movedir, info->direction);

		return qtrue;
	}
	if (setBlockedInfo && self->NPC)
	{
		self->NPC->consecutiveBlockedMoves = 0;
	}

	//Our path is clear, just move there
	if (NAVDEBUG_showCollision)
	{
		G_DrawEdge(self->r.currentOrigin, movepos, EDGE_MOVEDIR);
	}

	return qtrue;
}

qboolean NAVNEW_TestNodeConnectionBlocked(const int wp1, const int wp2, const gentity_t* ignoreEnt,
	const int goalEntNum, const qboolean checkWorld,
	const qboolean checkEnts)
{
	//see if the direct path between 2 nodes is blocked by architecture or an ent
	vec3_t pos1 = { 0 }, pos2 = { 0 }, mins = { 0 }, maxs = { 0 };
	trace_t trace = { 0 };
	int clipmask = MASK_NPCSOLID | CONTENTS_BOTCLIP;
	int ignoreEntNum = 0;
	vec3_t playerMins = { 0 }, playerMaxs = { 0 };

	if (!checkWorld && !checkEnts)
	{
		//duh, nothing to trace against
		return qfalse;
	}
	VectorSet(playerMins, -15, -15, DEFAULT_MINS_2);
	VectorSet(playerMaxs, 15, 15, DEFAULT_MAXS_2);

	trap->Nav_GetNodePosition(wp1, pos1);
	trap->Nav_GetNodePosition(wp2, pos2);

	if (!checkWorld)
	{
		clipmask &= ~(CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP);
	}
	if (!checkEnts)
	{
		clipmask &= ~CONTENTS_BODY;
	}
	if (ignoreEnt)
	{
		VectorCopy(ignoreEnt->r.mins, mins);
		VectorCopy(ignoreEnt->r.maxs, maxs);
		ignoreEntNum = ignoreEnt->s.number;
	}
	else
	{
		VectorCopy(playerMins, mins);
		VectorCopy(playerMaxs, maxs);
		ignoreEntNum = ENTITYNUM_NONE;
	}
	mins[2] += STEPSIZE;
	//don't let box get inverted
	if (mins[2] > maxs[2])
	{
		mins[2] = maxs[2];
	}

	trap->Trace(&trace, pos1, mins, maxs, pos2, ignoreEntNum, clipmask, qfalse, 0, 0);
	if (trace.fraction >= 1.0f || trace.entityNum == goalEntNum)
	{
		//clear or hit goal
		return qfalse;
	}
	//hit something we weren't supposed to
	return qtrue;
}

/*
-------------------------
NAVNEW_MoveToGoal
-------------------------
*/
int NAVNEW_MoveToGoal(gentity_t* self, navInfo_t* info)
{
	int bestNode = WAYPOINT_NONE;
	qboolean foundClearPath = qfalse;
	vec3_t origin = { 0 };
	navInfo_t tempInfo = { 0 };
	qboolean setBlockedInfo = qtrue;
	int numTries = 0;

	memcpy(&tempInfo, info, sizeof tempInfo);

	//Must have a goal entity to move there
	if (self->NPC->goalEntity == NULL)
		return WAYPOINT_NONE;

	if (self->waypoint == WAYPOINT_NONE && self->noWaypointTime > level.time)
	{
		//didn't have a valid one in about the past second, don't look again just yet
		return WAYPOINT_NONE;
	}
	if (self->NPC->goalEntity->waypoint == WAYPOINT_NONE && self->NPC->goalEntity->noWaypointTime > level.time)
	{
		//didn't have a valid one in about the past second, don't look again just yet
		return WAYPOINT_NONE;
	}
	if (self->noWaypointTime > level.time &&
		self->NPC->goalEntity->noWaypointTime > level.time)
	{
		//just use current waypoints
		bestNode = trap->Nav_GetBestNodeAltRoute2(self->waypoint, self->NPC->goalEntity->waypoint, bestNode);
	}
	//FIXME!!!!: this is making them wiggle back and forth between waypoints
	else if ((bestNode = trap->Nav_GetBestPathBetweenEnts((sharedEntity_t*)self, (sharedEntity_t*)self->NPC->goalEntity,
		NF_CLEAR_PATH)) == NODE_NONE)
		//!NAVNEW_GetWaypoints( self, qtrue ) )
	{
		//one of us didn't have a valid waypoint!
		if (self->waypoint == NODE_NONE)
		{
			//don't even try to find one again for a bit
			self->noWaypointTime = level.time + Q_irand(500, 1500);
		}
		if (self->NPC->goalEntity->waypoint == NODE_NONE)
		{
			//don't even try to find one again for a bit
			self->NPC->goalEntity->noWaypointTime = level.time + Q_irand(500, 1500);
		}
		return WAYPOINT_NONE;
	}
	else
	{
		if (self->NPC->goalEntity->noWaypointTime < level.time)
		{
			self->NPC->goalEntity->noWaypointTime = level.time + Q_irand(500, 1500);
		}
	}

	while (!foundClearPath)
	{
		/*inBestWP = */
		qboolean inGoalWP = qfalse;
		/*
		bestNode = trap->Nav_GetBestNodeAltRoute( self->waypoint, self->NPC->goalEntity->waypoint, bestNode );
		*/

		if (bestNode == WAYPOINT_NONE)
		{
			goto failed;
		}

		//see if we can get directly to the next node off bestNode en route to goal's node...
		//NOTE: shouldn't be necc. now
		/*
		int oldBestNode = bestNode;
		bestNode = NAV_TestBestNode( self, self->waypoint, bestNode, qtrue );//, self->NPC->goalEntity->waypoint );//
		//NOTE: Guaranteed to return something
		if ( bestNode != oldBestNode )
		{//we were blocked somehow
			if ( setBlockedInfo )
			{
				self->NPC->aiFlags |= NPCAI_BLOCKED;
				trap->Nav_GetNodePosition( oldBestNode, NPCInfo->blockedDest );
			}
		}
		*/
		trap->Nav_GetNodePosition(bestNode, origin);
		/*
		if ( !goalWPFailed )
		{//we haven't already tried to go straight to goal or goal's wp
			if ( bestNode == self->NPC->goalEntity->waypoint )
			{//our bestNode is the goal's wp
				if ( NAV_HitNavGoal( self->r.currentOrigin, self->r.mins, self->r.maxs, origin, trap->Nav_GetNodeRadius( bestNode ), FlyingCreature( self ) ) )
				{//we're in the goal's wp
					inGoalWP = qtrue;
					//we're in the goalEntity's waypoint already
					//so head for the goalEntity since we know it's clear of architecture
					//FIXME: this is pretty stupid because the NPCs try to go straight
					//		towards their goal before then even try macro_nav...
					VectorCopy( self->NPC->goalEntity->r.currentOrigin, origin );
				}
			}
		}
		*/
		if (!inGoalWP)
		{
			//not heading straight for goal
			if (bestNode == self->waypoint)
			{
				//we know it's clear or architecture
				//trap->Nav_GetNodePosition( self->waypoint, origin );
				/*
				if ( NAV_HitNavGoal( self->r.currentOrigin, self->r.mins, self->r.maxs, origin, trap->Nav_GetNodeRadius( bestNode ), FlyingCreature( self ) ) )
				{//we're in the wp we're heading for already
					inBestWP = qtrue;
				}
				*/
			}
			else
			{
				//heading to an edge off our confirmed clear waypoint... make sure it's clear
				//it it's not, bestNode will fall back to our waypoint
				const int oldBestNode = bestNode;
				bestNode = NAV_TestBestNode(self, self->waypoint, bestNode, qtrue);
				if (bestNode == self->waypoint)
				{
					//we fell back to our waypoint, reset the origin
					self->NPC->aiFlags |= NPCAI_BLOCKED;
					trap->Nav_GetNodePosition(oldBestNode, NPCS.NPCInfo->blockedDest);
					trap->Nav_GetNodePosition(bestNode, origin);
				}
			}
		}
		//Com_Printf( "goalwp = %d, mywp = %d, node = %d, origin = %s\n", self->NPC->goalEntity->waypoint, self->waypoint, bestNode, vtos(origin) );

		memcpy(&tempInfo, info, sizeof tempInfo);
		VectorSubtract(origin, self->r.currentOrigin, tempInfo.direction);
		VectorNormalize(tempInfo.direction);

		//NOTE: One very important thing NAVNEW_AvoidCollision does is
		//		it actually CHANGES the value of "direction" - it changes it to
		//		whatever dir you need to go in to avoid the obstacle...
		foundClearPath = NAVNEW_AvoidCollision(self, self->NPC->goalEntity, &tempInfo, setBlockedInfo, 5);

		if (!foundClearPath)
		{
			//blocked by an ent
			if (inGoalWP)
			{
				//we were heading straight for the goal, head for the goal's wp instead
				trap->Nav_GetNodePosition(bestNode, origin);
				foundClearPath = NAVNEW_AvoidCollision(self, self->NPC->goalEntity, &tempInfo, setBlockedInfo, 5);
			}
		}

		if (foundClearPath)
		{
			//clear!
			//If we got set to blocked, clear it
			NPC_ClearBlocked(self);
			//Take the dir
			memcpy(info, &tempInfo, sizeof * info);
			if (self->s.weapon == WP_SABER)
			{
				//jedi
				if (info->direction[2] * info->distance > 64)
				{
					self->NPC->aiFlags |= NPCAI_BLOCKED;
					VectorCopy(origin, NPCS.NPCInfo->blockedDest);
					goto failed;
				}
			}
		}
		else
		{
			//blocked by ent!
			if (setBlockedInfo)
			{
				self->NPC->aiFlags |= NPCAI_BLOCKED;
				trap->Nav_GetNodePosition(bestNode, NPCS.NPCInfo->blockedDest);
			}
			//Only set blocked info first time
			setBlockedInfo = qfalse;

			if (inGoalWP)
			{
				//we headed for our goal and failed and our goal's WP and failed
				if (self->waypoint == self->NPC->goalEntity->waypoint)
				{
					//our waypoint is our goal's waypoint, nothing we can do
					//remember that this node is blocked
					trap->Nav_AddFailedNode((sharedEntity_t*)self, self->waypoint);
					goto failed;
				}
				//try going for our waypoint this time
				inGoalWP = qfalse;
			}
			else if (bestNode != self->waypoint)
			{
				//we headed toward our next waypoint (instead of our waypoint) and failed
				if (d_altRoutes.integer)
				{
					//mark this edge failed and try our waypoint
					//NOTE: don't assume there is something blocking the direct path
					//			between my waypoint and the bestNode... I could be off
					//			that path because of collision avoidance...
					if (d_patched.integer && //use patch-style navigation
						(!trap->Nav_NodesAreNeighbors(self->waypoint, bestNode)
							|| NAVNEW_TestNodeConnectionBlocked(self->waypoint, bestNode, self,
								self->NPC->goalEntity->s.number, qfalse, qtrue)))
					{
						//the direct path between these 2 nodes is blocked by an ent
						trap->Nav_AddFailedEdge(self->s.number, self->waypoint, bestNode);
					}
					bestNode = self->waypoint;
				}
				else
				{
					//we should stop
					goto failed;
				}
			}
			else
			{
				//we headed for *our* waypoint and couldn't get to it
				if (d_altRoutes.integer)
				{
					//remember that this node is blocked
					trap->Nav_AddFailedNode((sharedEntity_t*)self, self->waypoint);
					//Now we should get our waypoints again
					//FIXME: cache the trace-data for subsequent calls as only the route info would have changed
					//if ( (bestNode = trap->Nav_GetBestPathBetweenEnts( self, self->NPC->goalEntity, NF_CLEAR_PATH )) == NODE_NONE )//!NAVNEW_GetWaypoints( self, qfalse ) )
					{
						//one of our waypoints is WAYPOINT_NONE now
						goto failed;
					}
				}
				//we should stop
				goto failed;
			}

			if (++numTries >= 10)
			{
				goto failed;
			}
		}
	}

	//finish:
	//Draw any debug info, if requested
	if (NAVDEBUG_showEnemyPath)
	{
		vec3_t dest = { 0 }, start = { 0 };

		//Get the positions
		trap->Nav_GetNodePosition(self->NPC->goalEntity->waypoint, dest);
		trap->Nav_GetNodePosition(bestNode, start);

		//Draw the route
		G_DrawNode(start, NODE_START);
		if (bestNode != self->waypoint)
		{
			vec3_t wpPos = { 0 };
			trap->Nav_GetNodePosition(self->waypoint, wpPos);
			G_DrawNode(wpPos, NODE_NAVGOAL);
		}
		G_DrawNode(dest, NODE_GOAL);
		G_DrawEdge(dest, self->NPC->goalEntity->r.currentOrigin, EDGE_PATH);
		G_DrawNode(self->NPC->goalEntity->r.currentOrigin, NODE_GOAL);
		trap->Nav_ShowPath(bestNode, self->NPC->goalEntity->waypoint);
	}

	self->NPC->shoveCount = 0;

	//let me keep this waypoint for a while
	if (self->noWaypointTime < level.time)
	{
		self->noWaypointTime = level.time + Q_irand(500, 1500);
	}
	return bestNode;

failed:
	//FIXME: What we should really do here is have a list of the goal's and our
	//		closest clearpath waypoints, ranked.  If the first set fails, try the rest
	//		until there are no alternatives.

	trap->Nav_GetNodePosition(self->waypoint, origin);

	//do this to avoid ping-ponging?
	return WAYPOINT_NONE;
}

extern qboolean NAV_DirSafe(const gentity_t* self, vec3_t dir, float dist);
extern qboolean FlyingCreature(const gentity_t* ent);
//defualt for float distScale = 1.0f
qboolean NAV_MoveDirSafe(const gentity_t* self, const usercmd_t* cmd, const float distScale)
{
#endif
	//use your current ps's moveDir or construct one from your current ucmd and then
	//check to make sure we can move in that direction.
	vec3_t moveDir = { 0 };

	if (!self || !self->client)
	{
		return qtrue;
	}
	if (!self->client->ps.speed)
	{
		return qtrue;
	}
	if (FlyingCreature(self))
	{
		return qtrue;
	}
	if (VectorCompare(self->client->ps.moveDir, vec3_origin))
	{
#ifndef SP_GAME
		//no movedir, build from cmd
		vec3_t fwd = { 0 }, right = { 0 }, fwdAngs = { 0 };
#endif
		//no movedir, build from cmd
		if (!cmd->forwardmove && !cmd->rightmove)
		{
			//not moving at all
			return qtrue;
		}
#ifdef SP_GAME
		vec3_t fwd = {}, right = {};
		const vec3_t fwdAngs = { 0, self->currentAngles[YAW], 0 };
#else
		VectorSet(fwdAngs, 0, self->r.currentAngles[YAW], 0);
#endif
		AngleVectors(fwdAngs, fwd, right, NULL);
		VectorScale(fwd, cmd->forwardmove, fwd);
		VectorScale(right, cmd->rightmove, right);
		VectorAdd(fwd, right, moveDir);
		VectorNormalize(moveDir);
	}
	else
	{
		VectorCopy(self->client->ps.moveDir, moveDir);
	}
	return NAV_DirSafe(self, moveDir, self->client->ps.speed / 10.0f * distScale);
}
