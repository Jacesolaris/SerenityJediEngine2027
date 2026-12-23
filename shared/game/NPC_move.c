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

//
// NPC_move.cpp
//

#include "game/b_local.h"
#include "game/g_nav.h"
#include "game/anims.h"
#ifdef SP_GAME
#include "game/g_navigator.h"

extern qboolean NPC_ClearPathToGoal(gentity_t* goal);
extern qboolean NAV_MoveDirSafe(const gentity_t* self, const usercmd_t* cmd, float distScale = 1.0f);
#else
#include "game/bg_public.h"
#include <qcommon\q_platform.h>
#include "game/g_local.h"
#include <qcommon\q_math.h>
#include <qcommon\q_shared.h>
#endif

qboolean G_BoundsOverlap(const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2);
#ifndef SP_GAME
int NAV_Steer(gentity_t* self, vec3_t dir, float distance);
#endif
extern int GetTime(int lastTime);

navInfo_t frameNavInfo;
extern qboolean FlyingCreature(const gentity_t* ent);
extern qboolean PM_InKnockDown(const playerState_t* ps);

#ifdef SP_GAME
extern cvar_t* g_navSafetyChecks;

extern qboolean PM_InRoll(const playerState_t* ps);

constexpr auto APEX_HEIGHT = 200.0f;
#define	PARA_WIDTH		(sqrt(APEX_HEIGHT)+sqrt(APEX_HEIGHT))
constexpr auto JUMP_SPEED = 200.0f;

static qboolean NPC_TryJump();
#endif

qboolean NPC_CheckFallPositionOK(const gentity_t* NPC, vec3_t position);
#ifndef SP_GAME
static qboolean NPC_TryJump_Final();
extern void G_DrawEdge(vec3_t start, vec3_t end, int type);

void npc_conversation_animation(void)
{
	// Random animation selection (1–10)
	const int randAnim = Q_irand(1, 10);

	switch (randAnim)
	{
	case 1:
	case 2:
	case 3:
	case 4:
	case 5:
		NPC_SetAnim(NPCS.NPC,
			SETANIM_TORSO,
			BOTH_TALK2,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;

	case 6:
	case 7:
	case 8:
	case 9:
	default:
		NPC_SetAnim(NPCS.NPC,
			SETANIM_TORSO,
			BOTH_TALK1,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	}
}
#endif

static qboolean NPC_Jump(vec3_t dest, const int goal_ent_num)
{
	//FIXME: if land on enemy, knock him down & jump off again
	float bestImpactDist = Q3_INFINITE; //fireSpeed,
#ifdef SP_GAME
	constexpr float minShotSpeed = 30.0f, max_shot_speed = 500.0f;
#else
	const float minShotSpeed = 30.0f, max_shot_speed = 500.0f;
#endif
	qboolean belowBlocked = qfalse, aboveBlocked = qfalse;
#ifdef SP_GAME
	vec3_t targetDir = {}, shotVel = {};
	trace_t trace;
	trajectory_t tr{};
#else
	vec3_t targetDir = { 0 }, shot_vel = { 0 };
	trace_t trace = { 0 };
	trajectory_t tr = { 0 };
#endif
	int hitCount = 0, aboveTries = 0, belowTries = 0;
#ifdef SP_GAME
	constexpr int max_hits = 10;
	vec3_t bottom = {};

	VectorSubtract(dest, NPC->currentOrigin, targetDir);
#else
	const int max_hits = 10;
	vec3_t bottom = { 0 };

	VectorSubtract(dest, NPCS.NPC->r.currentOrigin, targetDir);
#endif
	const float targetDist = VectorNormalize(targetDir);
	//make our shotSpeed reliant on the distance
	float originalShotSpeed = targetDist; //DistanceHorizontal( dest, NPC->currentOrigin )/2.0f;
	if (originalShotSpeed > max_shot_speed)
	{
		originalShotSpeed = max_shot_speed;
	}
	else if (originalShotSpeed < minShotSpeed)
	{
		originalShotSpeed = minShotSpeed;
	}
	float shotSpeed = originalShotSpeed;

	while (hitCount < max_hits)
	{
		vec3_t failCase = { 0 };
#ifdef SP_GAME
		VectorScale(targetDir, shotSpeed, shotVel);
		float travelTime = targetDist / shotSpeed;
		shotVel[2] += travelTime * 0.5 * NPC->client->ps.gravity;

		if (!hitCount)
		{
			//save the first one as the worst case scenario
			VectorCopy(shotVel, failCase);
		}

		if (true) //tracePath )
		{
			vec3_t lastPos = {};
			constexpr int timeStep = 250;
			//do a rough trace of the path
			qboolean blocked = qfalse;

			VectorCopy(NPC->currentOrigin, tr.trBase);
			VectorCopy(shotVel, tr.trDelta);
#else
		VectorScale(targetDir, shotSpeed, shot_vel);
		float travelTime = targetDist / shotSpeed;
		shot_vel[2] += travelTime * 0.5 * NPCS.NPC->client->ps.gravity;

		if (!hitCount)
		{
			//save the first one as the worst case scenario
			VectorCopy(shot_vel, failCase);
		}

		if (1) //tracePath )
		{
			vec3_t lastPos = { 0 };
			const int timeStep = 250;
			//do a rough trace of the path
			qboolean blocked = qfalse;

			VectorCopy(NPCS.NPC->r.currentOrigin, tr.trBase);
			VectorCopy(shot_vel, tr.trDelta);
#endif
			tr.trType = TR_GRAVITY;
			tr.trTime = level.time;
			travelTime *= 1000.0f;
#ifdef SP_GAME
			VectorCopy(NPC->currentOrigin, lastPos);
#else
			VectorCopy(NPCS.NPC->r.currentOrigin, lastPos);
#endif

			//This may be kind of wasteful, especially on long throws... use larger steps?  Divide the travelTime into a certain hard number of slices?  Trace just to apex and down?
			for (int elapsedTime = timeStep; elapsedTime < floor(travelTime) + timeStep; elapsedTime += timeStep)
			{
				vec3_t testPos = { 0 };
				if ((float)(elapsedTime) > travelTime)
				{
					//cap it
					elapsedTime = floor(travelTime);
				}
#ifdef SP_GAME
				EvaluateTrajectory(&tr, level.time + elapsedTime, testPos);
				//FUCK IT, always check for do not enter...
				gi.trace(&trace, lastPos, NPC->mins, NPC->maxs, testPos, NPC->s.number,
					NPC->clipmask | CONTENTS_BOTCLIP, static_cast<EG2_Collision>(0), 0);
#else
				BG_EvaluateTrajectory(&tr, level.time + elapsedTime, testPos);
				//FUCK IT, always check for do not enter...
				trap->Trace(&trace, lastPos, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, testPos, NPCS.NPC->s.number,
					NPCS.NPC->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
#endif

				if (trace.allsolid || trace.startsolid)
				{
					//started in solid
					if (NAVDEBUG_showCollision)
					{
#ifdef SP_GAME
						CG_DrawEdge(lastPos, trace.endpos, EDGE_RED_TWOSECOND);
#else
						G_DrawEdge(lastPos, trace.endpos, EDGE_RED_TWOSECOND);
#endif
					}
					return qfalse; //you're hosed, dude
				}
				if (trace.fraction < 1.0f)
				{
					//hit something
					if (NAVDEBUG_showCollision)
					{
#ifdef SP_GAME
						CG_DrawEdge(lastPos, trace.endpos, EDGE_RED_TWOSECOND); // TryJump
#else
						G_DrawEdge(lastPos, trace.endpos, EDGE_RED_TWOSECOND); // TryJump
#endif
					}
					if (trace.entityNum == goal_ent_num)
					{
						//hit the enemy, that's bad!
						blocked = qtrue;
						break;
					}
					if (trace.contents & CONTENTS_BOTCLIP)
					{
						//hit a do-not-enter brush
						blocked = qtrue;
						break;
					}
					if (trace.plane.normal[2] > 0.7 && DistanceSquared(trace.endpos, dest) < 4096)
						//hit within 64 of desired location, should be okay
					{
						//close enough!
						break;
					}
					//FIXME: maybe find the extents of this brush and go above or below it on next try somehow?
					const float impactDist = DistanceSquared(trace.endpos, dest);
					if (impactDist < bestImpactDist)
					{
						bestImpactDist = impactDist;
#ifdef SP_GAME
						VectorCopy(shotVel, failCase);
#else
						VectorCopy(shot_vel, failCase);
#endif
					}
					blocked = qtrue;
					break;
				}
				if (NAVDEBUG_showCollision)
				{
#ifdef SP_GAME
					CG_DrawEdge(lastPos, testPos, EDGE_WHITE_TWOSECOND); // TryJump
#else
					G_DrawEdge(lastPos, testPos, EDGE_WHITE_TWOSECOND); // TryJump
#endif
				}
				if (elapsedTime == floor(travelTime))
				{
					//reached end, all clear
					if (trace.fraction >= 1.0f)
					{
						//hmm, make sure we'll land on the ground...
						//FIXME: do we care how far below ourselves or our dest we'll land?
						VectorCopy(trace.endpos, bottom);
						bottom[2] -= 128;
#ifdef SP_GAME
						gi.trace(&trace, trace.endpos, NPC->mins, NPC->maxs, bottom, NPC->s.number, NPC->clipmask,
							static_cast<EG2_Collision>(0), 0);
						if (trace.fraction >= 1.0f || !NPC_CheckFallPositionOK(NPC, trace.endpos))
						{
#else
						trap->Trace(&trace, trace.endpos, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, bottom,
							NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
						if (trace.fraction >= 1.0f || !NPC_CheckFallPositionOK(NPCS.NPC, trace.endpos))
						{
#endif
							//would fall too far
							blocked = qtrue;
						}
					}
					break;
				}
				//all clear, try next slice
				VectorCopy(testPos, lastPos);
			}
			if (blocked)
			{
#ifdef SP_GAME
				constexpr float speedStep = 50.0f;
#else
				const float speedStep = 50.0f;
#endif
				//hit something, adjust speed (which will change arc)
				hitCount++;
				//alternate back and forth between trying an arc slightly above or below the ideal
				if (hitCount % 2 && !belowBlocked)
				{
					//odd
					belowTries++;
					shotSpeed = originalShotSpeed - belowTries * speedStep;
				}
				else if (!aboveBlocked)
				{
					//even
					aboveTries++;
					shotSpeed = originalShotSpeed + aboveTries * speedStep;
				}
				else
				{
					//can't go any higher or lower
					hitCount = max_hits;
					break;
				}
				if (shotSpeed > max_shot_speed)
				{
					shotSpeed = max_shot_speed;
					aboveBlocked = qtrue;
				}
				else if (shotSpeed < minShotSpeed)
				{
					shotSpeed = minShotSpeed;
					belowBlocked = qtrue;
				}
			}
			else
			{
				//made it!
				break;
			}
		}
	}

	if (hitCount >= max_hits)
	{
		//NOTE: worst case scenario, use the one that impacted closest to the target (or just use the first try...?)
		return qfalse;
	}
#ifdef SP_GAME
	VectorCopy(shotVel, NPC->client->ps.velocity);
	return qtrue;
}

constexpr auto NPC_JUMP_PREP_BACKUP_DIST = 34.0f;

trace_t mJumpTrace;

static qboolean NPC_CanTryJump()
{
	if (!(NPCInfo->scriptFlags & SCF_NAV_CAN_JUMP) || // Can't Jump
		NPCInfo->scriptFlags & SCF_NO_ACROBATICS || // If Can't Jump At All
		level.time < NPCInfo->jumpBackupTime || // If Backing Up, Don't Try The Jump Again
		level.time < NPCInfo->jumpNextCheckTime || // Don't Even Try To Jump Again For This Amount Of Time
		NPCInfo->jumpTime || // Don't Jump If Already Going
		PM_InKnockDown(&NPC->client->ps) || // Don't Jump If In Knockdown
		PM_InRoll(&NPC->client->ps) || // ... Or Roll
		NPC->client->ps.groundEntityNum == ENTITYNUM_NONE // ... Or In The Air
		)
	{
		return qfalse;
	}
	return qtrue;
}

qboolean NPC_TryJump(const vec3_t& pos, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 2000);

		VectorCopy(pos, NPCInfo->jumpDest);
#else
	VectorCopy(shot_vel, NPCS.NPC->client->ps.velocity);
	return qtrue;
}

#define NPC_JUMP_PREP_BACKUP_DIST 34.0f

trace_t mJumpTrace;

static qboolean NPC_CanTryJump()
{
	if (!(NPCS.NPCInfo->scriptFlags & SCF_NAV_CAN_JUMP) || // Can't Jump
		NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS || // If Can't Jump At All
		level.time < NPCS.NPCInfo->jumpBackupTime || // If Backing Up, Don't Try The Jump Again
		level.time < NPCS.NPCInfo->jumpNextCheckTime || // Don't Even Try To Jump Again For This Amount Of Time
		NPCS.NPCInfo->jumpTime || // Don't Jump If Already Going
		PM_InKnockDown(&NPCS.NPC->client->ps) || // Don't Jump If In Knockdown
		BG_InRoll(&NPCS.NPC->client->ps, NPCS.NPC->client->ps.legsAnim) || // ... Or Roll
		NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}
	return qtrue;
}

qboolean NPC_TryJump(void);

static qboolean NPC_TryJump3(const vec3_t pos, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCS.NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 2000);

		VectorCopy(pos, NPCS.NPCInfo->jumpDest);
#endif

		// Can't Try To Jump At A Point In The Air
		//-----------------------------------------
		{
			vec3_t groundTest = { 0 };
			VectorCopy(pos, groundTest);
#ifdef SP_GAME
			groundTest[2] += NPC->mins[2] * 3;
			gi.trace(&mJumpTrace, NPCInfo->jumpDest, vec3_origin, vec3_origin, groundTest, NPC->s.number, NPC->clipmask,
				static_cast<EG2_Collision>(0), 0);
#else
			groundTest[2] += NPCS.NPC->r.mins[2] * 3;
			trap->Trace(&mJumpTrace, NPCS.NPCInfo->jumpDest, vec3_origin, vec3_origin,
				groundTest, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
#endif
			if (mJumpTrace.fraction >= 1.0f)
			{
				return qfalse; //no ground = no jump
			}
		}
#ifdef SP_GAME
		NPCInfo->jumpTarget = nullptr;
		NPCInfo->jumpMaxXYDist = max_xy_dist ? max_xy_dist : NPC->client->NPC_class == CLASS_ROCKETTROOPER ? 1200 : 750;
		NPCInfo->jumpMazZDist = max_z_diff ? max_z_diff : NPC->client->NPC_class == CLASS_ROCKETTROOPER ? -1000 : -450;
		NPCInfo->jumpTime = 0;
		NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump();
	}
	return qfalse;
}

qboolean NPC_TryJump(gentity_t* goal, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 3000);
#else
		NPCS.NPCInfo->jumpTarget = 0;
		NPCS.NPCInfo->jumpMaxXYDist = max_xy_dist
			? max_xy_dist
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? 1200
			: 750;
		NPCS.NPCInfo->jumpMazZDist = max_z_diff
			? max_z_diff
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? -1000
			: -450;
		NPCS.NPCInfo->jumpTime = 0;
		NPCS.NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump();
	}
	return qfalse;
}

static qboolean NPC_TryJump2(gentity_t* goal, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCS.NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 3000);
#endif

		// Can't Jump At Targets In The Air
		//---------------------------------
		if (goal->client && goal->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			return qfalse;
		}
#ifdef SP_GAME
		VectorCopy(goal->currentOrigin, NPCInfo->jumpDest);
		NPCInfo->jumpTarget = goal;
		NPCInfo->jumpMaxXYDist = max_xy_dist ? max_xy_dist : NPC->client->NPC_class == CLASS_ROCKETTROOPER ? 1200 : 750;
		NPCInfo->jumpMazZDist = max_z_diff ? max_z_diff : NPC->client->NPC_class == CLASS_ROCKETTROOPER ? -1000 : -400;
		NPCInfo->jumpTime = 0;
		NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump();
	}
	return qfalse;
}

void NPC_JumpAnimation()
{
	int jumpAnim = BOTH_JUMP1;

	if (NPC->client->NPC_class == CLASS_BOBAFETT || NPC->client->NPC_class == CLASS_MANDO
		|| (NPC->client->NPC_class == CLASS_REBORN || NPC->client->NPC_class == CLASS_SITHLORD || NPC->client->NPC_class
			== CLASS_CLONETROOPER && NPC->s.weapon != WP_SABER)
		|| NPC->client->NPC_class == CLASS_ROCKETTROOPER
		|| NPCInfo->rank != RANK_CREWMAN && NPCInfo->rank <= RANK_LT_JG)
	{
		//can't do acrobatics
		if (NPC->s.weapon == WP_SABER) //saber out
		{
			jumpAnim = BOTH_FORCEJUMP2;
		}
		else
		{
			jumpAnim = BOTH_FORCEJUMP1;
		}
	}
	else if (NPC->client->NPC_class != CLASS_HOWLER)
	{
		if (NPC->client->NPC_class == CLASS_ALORA && Q_irand(0, 3))
		{
			jumpAnim = Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3);
		}
		else
		{
			jumpAnim = BOTH_FLIP_F;
		}
	}
	NPC_SetAnim(NPC, SETANIM_BOTH, jumpAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
}

extern void JET_FlyStart(gentity_t* self);

void NPC_JumpSound()
{
	if (NPC->client->NPC_class == CLASS_HOWLER)
	{
		//FIXME: can I delay the actual jump so that it matches the anim...?
	}
	else if (NPC->client->NPC_class == CLASS_BOBAFETT
		|| NPC->client->NPC_class == CLASS_MANDO
		|| NPC->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		JET_FlyStart(NPC);
	}
	else
	{
		G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/jump.wav");
	}
}

qboolean NPC_TryJump()
{
	vec3_t targetDirection = {};

	// Get The Direction And Distances To The Target
	//-----------------------------------------------
	VectorSubtract(NPCInfo->jumpDest, NPC->currentOrigin, targetDirection);
	targetDirection[2] = 0.0f;
	const float targetDistanceXY = VectorNormalize(targetDirection);
	const float targetDistanceZ = NPCInfo->jumpDest[2] - NPC->currentOrigin[2];

	if (targetDistanceXY > NPCInfo->jumpMaxXYDist ||
		targetDistanceZ < NPCInfo->jumpMazZDist)
	{
		return qfalse;
	}

	// Test To See If There Is A Wall Directly In Front Of Actor, If So, Backup Some
	//-------------------------------------------------------------------------------
	if (TIMER_Done(NPC, "jumpBackupDebounce"))
	{
		vec3_t actorProjectedTowardTarget = {};
		VectorMA(NPC->currentOrigin, NPC_JUMP_PREP_BACKUP_DIST, targetDirection, actorProjectedTowardTarget);
		gi.trace(&mJumpTrace, NPC->currentOrigin, vec3_origin, vec3_origin, actorProjectedTowardTarget, NPC->s.number,
			NPC->clipmask, static_cast<EG2_Collision>(0), 0);
		if (mJumpTrace.fraction < 1.0f ||
			mJumpTrace.allsolid ||
			mJumpTrace.startsolid)
		{
			if (NAVDEBUG_showCollision)
			{
				CG_DrawEdge(NPC->currentOrigin, actorProjectedTowardTarget, EDGE_RED_TWOSECOND); // TryJump
			}

			NPCInfo->jumpBackupTime = level.time + 1000;
			TIMER_Set(NPC, "jumpBackupDebounce", 5000);
			return qtrue;
		}
	}
	const bool WithinForceJumpRange = fabsf(targetDistanceZ) > 0 || targetDistanceXY > 128;

	if (!WithinForceJumpRange)
	{
		return qfalse;
	}

	// If There Is Any Chance That This Jump Will Land On An Enemy, Try 8 Different Traces Around The Target
	//-------------------------------------------------------------------------------------------------------
	if (NPCInfo->jumpTarget)
	{
		const float minSafeRadius = NPC->maxs[0] * 1.5f + NPCInfo->jumpTarget->maxs[0] * 1.5f;
		const float minSafeRadiusSq = minSafeRadius * minSafeRadius;

		if (DistanceSquared(NPCInfo->jumpDest, NPCInfo->jumpTarget->currentOrigin) < minSafeRadiusSq)
		{
			vec3_t startPos = {};
			vec3_t floorPos{};
			VectorCopy(NPCInfo->jumpDest, startPos);

			floorPos[2] = NPCInfo->jumpDest[2] + (NPC->mins[2] - 32);

			for (int sideTryCount = 0; sideTryCount < 8; sideTryCount++)
			{
				NPCInfo->jumpSide++;
				if (NPCInfo->jumpSide > 7)
				{
					NPCInfo->jumpSide = 0;
				}

				switch (NPCInfo->jumpSide)
				{
				case 0:
					NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 1:
					NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 2:
					NPCInfo->jumpDest[0] = startPos[0];
					NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 3:
					NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 4:
					NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 5:
					NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 6:
					NPCInfo->jumpDest[0] = startPos[0];
					NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 7:
					NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1] -= minSafeRadius;
					break;
				default:;
				}

				floorPos[0] = NPCInfo->jumpDest[0];
				floorPos[1] = NPCInfo->jumpDest[1];

				gi.trace(&mJumpTrace, NPCInfo->jumpDest, NPC->mins, NPC->maxs, floorPos,
					NPCInfo->jumpTarget ? NPCInfo->jumpTarget->s.number : NPC->s.number,
					NPC->clipmask | CONTENTS_BOTCLIP, static_cast<EG2_Collision>(0), 0);
				if (mJumpTrace.fraction < 1.0f &&
					!mJumpTrace.allsolid &&
					!mJumpTrace.startsolid)
				{
					break;
				}

				if (NAVDEBUG_showCollision)
				{
					CG_DrawEdge(NPCInfo->jumpDest, floorPos, EDGE_RED_TWOSECOND);
				}
			}

			// If All Traces Failed, Just Try Going Right Back At The Target Location
			//------------------------------------------------------------------------
			if (mJumpTrace.fraction >= 1.0f ||
				mJumpTrace.allsolid ||
				mJumpTrace.startsolid)
			{
				VectorCopy(startPos, NPCInfo->jumpDest);
			}
		}
	}

	// Now, Actually Try The Jump To The Dest Target
	//-----------------------------------------------
	if (NPC_Jump(NPCInfo->jumpDest, NPCInfo->jumpTarget ? NPCInfo->jumpTarget->s.number : NPC->s.number))
	{
		// We Made IT!
		//-------------
		NPC_JumpAnimation();
		NPC_JumpSound();

		NPC->client->ps.forceJumpZStart = NPC->currentOrigin[2];
		NPC->client->ps.pm_flags |= PMF_JUMPING;
		NPC->client->ps.weaponTime = NPC->client->ps.torsoAnimTimer;
		NPC->client->ps.forcePowersActive |= 1 << FP_LEVITATION;
		ucmd.forwardmove = 0;
		NPCInfo->jumpTime = 1;

		VectorClear(NPC->client->ps.moveDir);
		TIMER_Set(NPC, "duck", -level.time);

		return qtrue;
	}
	return qfalse;
}

qboolean NPC_Jumping()
{
	if (NPCInfo->jumpTime)
	{
		if (!(NPC->client->ps.pm_flags & PMF_JUMPING)
			&& !(NPC->client->ps.pm_flags & PMF_TRIGGER_PUSHED))
		{
			//landed
			NPCInfo->jumpTime = 0;
		}
		else
		{
			NPC_FacePosition(NPCInfo->jumpDest, qtrue);
			return qtrue;
		}
	}
	return qfalse;
}

qboolean NPC_JumpBackingUp()
{
	if (NPCInfo->jumpBackupTime)
	{
		if (level.time < NPCInfo->jumpBackupTime)
		{
			STEER::Activate(NPC);
			STEER::Flee(NPC, NPCInfo->jumpDest);
			STEER::DeActivate(NPC, &ucmd);
			NPC_FacePosition(NPCInfo->jumpDest, qtrue);
#else
		VectorCopy(goal->r.currentOrigin, NPCS.NPCInfo->jumpDest);
		NPCS.NPCInfo->jumpTarget = goal;
		NPCS.NPCInfo->jumpMaxXYDist = max_xy_dist
			? max_xy_dist
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? 1200
			: 750;
		NPCS.NPCInfo->jumpMazZDist = max_z_diff
			? max_z_diff
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? -1000
			: -400;
		NPCS.NPCInfo->jumpTime = 0;
		NPCS.NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump();
	}
	return qfalse;
}

void NPC_JumpSound();
void NPC_JumpAnimation();

qboolean NPC_TryJump(void)
{
	//
	vec3_t targetDirection = { 0 };

	// Get The Direction And Distances To The Target
	//-----------------------------------------------
	VectorSubtract(NPCS.NPCInfo->jumpDest, NPCS.NPC->r.currentOrigin, targetDirection);
	targetDirection[2] = 0.0f;
	const float targetDistanceXY = VectorNormalize(targetDirection);
	const float targetDistanceZ = NPCS.NPCInfo->jumpDest[2] - NPCS.NPC->r.currentOrigin[2];

	if (targetDistanceXY > NPCS.NPCInfo->jumpMaxXYDist ||
		targetDistanceZ < NPCS.NPCInfo->jumpMazZDist)
	{
		return qfalse;
	}

	// Test To See If There Is A Wall Directly In Front Of Actor, If So, Backup Some
	//-------------------------------------------------------------------------------
	if (TIMER_Done(NPCS.NPC, "jumpBackupDebounce"))
	{
		vec3_t actorProjectedTowardTarget = { 0 };
		VectorMA(NPCS.NPC->r.currentOrigin, NPC_JUMP_PREP_BACKUP_DIST, targetDirection, actorProjectedTowardTarget);
		trap->Trace(&mJumpTrace, NPCS.NPC->r.currentOrigin, vec3_origin, vec3_origin, actorProjectedTowardTarget,
			NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
		if (mJumpTrace.fraction < 1.0f ||
			mJumpTrace.allsolid ||
			mJumpTrace.startsolid)
		{
			if (NAVDEBUG_showCollision)
			{
				G_DrawEdge(NPCS.NPC->r.currentOrigin, actorProjectedTowardTarget, EDGE_RED_TWOSECOND);
			}

			NPCS.NPCInfo->jumpBackupTime = level.time + 1000;
			TIMER_Set(NPCS.NPC, "jumpBackupDebounce", 5000);
			return qtrue;
		}
	}

	const qboolean WithinForceJumpRange = fabs(targetDistanceZ) > 0 || targetDistanceXY > 128;

	if (!WithinForceJumpRange)
	{
		return qfalse;
	}

	// If There Is Any Chance That This Jump Will Land On An Enemy, Try 8 Different Traces Around The Target
	//-------------------------------------------------------------------------------------------------------
	if (NPCS.NPCInfo->jumpTarget)
	{
		//racc - We're jumping to an entity
		const float minSafeRadius = NPCS.NPC->r.maxs[0] * 1.5f + NPCS.NPCInfo->jumpTarget->r.maxs[0] * 1.5f;
		const float minSafeRadiusSq = minSafeRadius * minSafeRadius;

		if (DistanceSquared(NPCS.NPCInfo->jumpDest, NPCS.NPCInfo->jumpTarget->r.currentOrigin) < minSafeRadiusSq)
		{
			vec3_t startPos = { 0 };
			vec3_t floorPos = { 0 };
			VectorCopy(NPCS.NPCInfo->jumpDest, startPos);

			floorPos[2] = NPCS.NPCInfo->jumpDest[2] + (NPCS.NPC->r.mins[2] - 32);

			for (int sideTryCount = 0; sideTryCount < 8; sideTryCount++)
			{
				NPCS.NPCInfo->jumpSide++;
				if (NPCS.NPCInfo->jumpSide > 7)
				{
					NPCS.NPCInfo->jumpSide = 0;
				}

				switch (NPCS.NPCInfo->jumpSide)
				{
				case 0:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 1:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 2:
					NPCS.NPCInfo->jumpDest[0] = startPos[0];
					NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 3:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 4:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 5:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 6:
					NPCS.NPCInfo->jumpDest[0] = startPos[0];
					NPCS.NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 7:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] -= minSafeRadius;
					break;
				default:;
				}

				floorPos[0] = NPCS.NPCInfo->jumpDest[0];
				floorPos[1] = NPCS.NPCInfo->jumpDest[1];

				trap->Trace(&mJumpTrace, NPCS.NPCInfo->jumpDest, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, floorPos,
					NPCS.NPCInfo->jumpTarget ? NPCS.NPCInfo->jumpTarget->s.number : NPCS.NPC->s.number,
					NPCS.NPC->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
				if (mJumpTrace.fraction < 1.0f &&
					!mJumpTrace.allsolid &&
					!mJumpTrace.startsolid)
				{
					break;
				}

				if (NAVDEBUG_showCollision)
				{
					G_DrawEdge(NPCS.NPCInfo->jumpDest, floorPos, EDGE_RED_TWOSECOND);
				}
			}

			// If All Traces Failed, Just Try Going Right Back At The Target Location
			//------------------------------------------------------------------------
			if (mJumpTrace.fraction >= 1.0f ||
				mJumpTrace.allsolid ||
				mJumpTrace.startsolid)
			{
				VectorCopy(startPos, NPCS.NPCInfo->jumpDest);
			}
		}
	}

	// Now, Actually Try The Jump To The Dest Target
	//-----------------------------------------------
	if (NPC_Jump(NPCS.NPCInfo->jumpDest,
		NPCS.NPCInfo->jumpTarget ? NPCS.NPCInfo->jumpTarget->s.number : NPCS.NPC->s.number))
	{
		// We Made IT!
		//-------------
		NPC_JumpAnimation();
		NPC_JumpSound();

		NPCS.NPC->client->ps.fd.forceJumpZStart = NPCS.NPC->r.currentOrigin[2];
		NPCS.NPC->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
		NPCS.NPC->client->ps.fd.forcePowersActive |= 1 << FP_LEVITATION;
		NPCS.ucmd.forwardmove = 0;
		NPCS.NPCInfo->jumpTime = 1;

		VectorClear(NPCS.NPC->client->ps.moveDir);
		TIMER_Set(NPCS.NPC, "duck", -level.time);

		return qtrue;
	}
	return qfalse;
}

qboolean NPC_TryJump_Pos(const vec3_t pos, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCS.NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 2000);

		VectorCopy(pos, NPCS.NPCInfo->jumpDest);

		// Can't Try To Jump At A Point In The Air
		//-----------------------------------------
		{
			vec3_t groundTest = { 0 };
			VectorCopy(pos, groundTest);
			groundTest[2] += NPCS.NPC->r.mins[2] * 3;
			trap->Trace(&mJumpTrace, NPCS.NPCInfo->jumpDest, vec3_origin, vec3_origin, groundTest, NPCS.NPC->s.number,
				NPCS.NPC->clipmask, qfalse, 0, 0);
			if (mJumpTrace.fraction >= 1.0f)
			{
				return qfalse; //no ground = no jump
			}
		}
		NPCS.NPCInfo->jumpTarget = 0;
		NPCS.NPCInfo->jumpMaxXYDist = max_xy_dist
			? max_xy_dist
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? 1200
			: 750;
		NPCS.NPCInfo->jumpMazZDist = max_z_diff
			? max_z_diff
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? -1000
			: -450;
		NPCS.NPCInfo->jumpTime = 0;
		NPCS.NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump_Final();
	}
	return qfalse;
}

qboolean NPC_TryJump_Gent(gentity_t* goal, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCS.NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 3000);

		// Can't Jump At Targets In The Air
		//---------------------------------
		if (goal->client && goal->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			return qfalse;
		}
		VectorCopy(goal->r.currentOrigin, NPCS.NPCInfo->jumpDest);
		NPCS.NPCInfo->jumpTarget = goal;
		NPCS.NPCInfo->jumpMaxXYDist = max_xy_dist
			? max_xy_dist
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? 1200
			: 750;
		NPCS.NPCInfo->jumpMazZDist = max_z_diff
			? max_z_diff
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? -1000
			: -400;
		NPCS.NPCInfo->jumpTime = 0;
		NPCS.NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump_Final();
	}
	return qfalse;
}

//do animation for jump
void NPC_JumpAnimation()
{
	int jumpAnim = BOTH_JUMP1;

	// SJE SP (DH 2026-11-03, NPC parity batch D): mandos, sith lords and gun-carrying clone troopers can't flip either,
	// and a saber-carrying one jumps with BOTH_FORCEJUMP2
	if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDO
		|| (NPCS.NPC->client->NPC_class == CLASS_REBORN || NPCS.NPC->client->NPC_class == CLASS_SITHLORD
			|| NPCS.NPC->client->NPC_class == CLASS_CLONETROOPER && NPCS.NPC->s.weapon != WP_SABER)
		|| NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
		|| NPCS.NPCInfo->rank != RANK_CREWMAN && NPCS.NPCInfo->rank <= RANK_LT_JG)
	{
		//can't do acrobatics
		if (NPCS.NPC->s.weapon == WP_SABER) //saber out
		{
			jumpAnim = BOTH_FORCEJUMP2;
		}
		else
		{
			jumpAnim = BOTH_FORCEJUMP1;
		}
	}
	else if (NPCS.NPC->client->NPC_class != CLASS_HOWLER)
	{
		if (NPCS.NPC->client->NPC_class == CLASS_ALORA && Q_irand(0, 3))
		{
			jumpAnim = Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3);
		}
		else
		{
			jumpAnim = BOTH_FLIP_F;
		}
	}
	NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, jumpAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
}

//make sound for jump
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern void JET_FlyStart(gentity_t* self);

void NPC_JumpSound()
{
	if (NPCS.NPC->client->NPC_class == CLASS_HOWLER)
	{
		//FIXME: can I delay the actual jump so that it matches the anim...?
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT
		|| NPCS.NPC->client->NPC_class == CLASS_MANDO
		|| NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		JET_FlyStart(NPCS.NPC);
	}
	else
	{
		G_SoundOnEnt(NPCS.NPC, CHAN_BODY, "sound/weapons/force/jump.wav");
	}
}

qboolean NPC_Jumping()
{
	//checks to see if we're jumping
	if (NPCS.NPCInfo->jumpTime)
	{
		if (NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//landed
			NPCS.NPCInfo->jumpTime = 0;
		}
		else
		{
			NPC_FacePosition(NPCS.NPCInfo->jumpDest, qtrue);
			return qtrue;
		}
	}
	return qfalse;
}

qboolean NPC_JumpBackingUp()
{
	//check for and back up before a large jump if we're supposed to.
	if (NPCS.NPCInfo->jumpBackupTime)
	{
		if (level.time < NPCS.NPCInfo->jumpBackupTime)
		{
			NPC_FacePosition(NPCS.NPCInfo->jumpDest, qtrue);
#endif
			NPC_UpdateAngles(qfalse, qtrue);
			return qtrue;
		}

#ifdef SP_GAME
		NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump();
	}
	return qfalse;
}

/*
-------------------------
NPC_LadderMove
-------------------------
*/

static void NPC_LadderMove(vec3_t dir)
{
	if (dir[2] > 0 || dir[2] < 0 && NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//Set our movement direction
		ucmd.upmove = dir[2] > 0 ? 127 : -127;

		//Don't move around on XY
		ucmd.forwardmove = ucmd.rightmove = 0;
	}
}

/*
-------------------------
NPC_GetMoveInformation
-------------------------
*/

inline static qboolean NPC_GetMoveInformation(vec3_t dir, float* distance)
{
	//Make sure we have somewhere to go
	if (NPCInfo->goalEntity == nullptr)
		return qfalse;

	if (PM_InLedgeMove(NPC->client->ps.legsAnim))
	{
		ucmd.forwardmove = 64;
	}

	//Get our move info
	VectorSubtract(NPCInfo->goalEntity->currentOrigin, NPC->currentOrigin, dir);
	*distance = VectorNormalize(dir);

	VectorCopy(NPCInfo->goalEntity->currentOrigin, NPCInfo->blockedTargetPosition);

	return qtrue;
}

/*
-------------------------
NAV_GetLastMove
-------------------------
*/

void NAV_GetLastMove(navInfo_t& info)
{
	info = frameNavInfo;
}
#else
		NPCS.NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump();
	}
	return qfalse;
}

qboolean NPC_TryJump_Final()
{
	vec3_t targetDirection = { 0 };

	// Get The Direction And Distances To The Target
	//-----------------------------------------------
	VectorSubtract(NPCS.NPCInfo->jumpDest, NPCS.NPC->r.currentOrigin, targetDirection);
	targetDirection[2] = 0.0f;
	const float targetDistanceXY = VectorNormalize(targetDirection);
	const float targetDistanceZ = NPCS.NPCInfo->jumpDest[2] - NPCS.NPC->r.currentOrigin[2];

	if (targetDistanceXY > NPCS.NPCInfo->jumpMaxXYDist ||
		targetDistanceZ < NPCS.NPCInfo->jumpMazZDist)
	{
		return qfalse;
	}

	// Test To See If There Is A Wall Directly In Front Of Actor, If So, Backup Some
	//-------------------------------------------------------------------------------
	if (TIMER_Done(NPCS.NPC, "jumpBackupDebounce"))
	{
		vec3_t actorProjectedTowardTarget = { 0 };
		VectorMA(NPCS.NPC->r.currentOrigin, NPC_JUMP_PREP_BACKUP_DIST, targetDirection, actorProjectedTowardTarget);
		trap->Trace(&mJumpTrace, NPCS.NPC->r.currentOrigin, vec3_origin, vec3_origin, actorProjectedTowardTarget,
			NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
		if (mJumpTrace.fraction < 1.0f ||
			mJumpTrace.allsolid ||
			mJumpTrace.startsolid)
		{
			if (NAVDEBUG_showCollision)
			{
				G_DrawEdge(NPCS.NPC->r.currentOrigin, actorProjectedTowardTarget, EDGE_RED_TWOSECOND); // TryJump
			}

			NPCS.NPCInfo->jumpBackupTime = level.time + 1000;
			TIMER_Set(NPCS.NPC, "jumpBackupDebounce", 5000);
			return qtrue;
		}
	}

	const qboolean WithinForceJumpRange = (float)fabs(targetDistanceZ) > 0 || targetDistanceXY > 128;

	if (!WithinForceJumpRange)
	{
		return qfalse;
	}

	// If There Is Any Chance That This Jump Will Land On An Enemy, Try 8 Different Traces Around The Target
	//-------------------------------------------------------------------------------------------------------
	if (NPCS.NPCInfo->jumpTarget)
	{
		const float minSafeRadius = NPCS.NPC->r.maxs[0] * 1.5f + NPCS.NPCInfo->jumpTarget->r.maxs[0] * 1.5f;
		const float minSafeRadiusSq = minSafeRadius * minSafeRadius;

		if (DistanceSquared(NPCS.NPCInfo->jumpDest, NPCS.NPCInfo->jumpTarget->r.currentOrigin) < minSafeRadiusSq)
		{
			vec3_t startPos = { 0 };
			vec3_t floorPos = { 0 };
			VectorCopy(NPCS.NPCInfo->jumpDest, startPos);

			floorPos[2] = NPCS.NPCInfo->jumpDest[2] + (NPCS.NPC->r.mins[2] - 32);

			for (int sideTryCount = 0; sideTryCount < 8; sideTryCount++)
			{
				NPCS.NPCInfo->jumpSide++;
				if (NPCS.NPCInfo->jumpSide > 7)
				{
					NPCS.NPCInfo->jumpSide = 0;
				}

				switch (NPCS.NPCInfo->jumpSide)
				{
				case 0:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 1:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 2:
					NPCS.NPCInfo->jumpDest[0] = startPos[0];
					NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 3:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 4:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 5:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 6:
					NPCS.NPCInfo->jumpDest[0] = startPos[0];
					NPCS.NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 7:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] -= minSafeRadius;
					break;
				default:;
				}

				floorPos[0] = NPCS.NPCInfo->jumpDest[0];
				floorPos[1] = NPCS.NPCInfo->jumpDest[1];

				trap->Trace(&mJumpTrace, NPCS.NPCInfo->jumpDest, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, floorPos,
					NPCS.NPCInfo->jumpTarget ? NPCS.NPCInfo->jumpTarget->s.number : NPCS.NPC->s.number,
					NPCS.NPC->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
				if (mJumpTrace.fraction < 1.0f &&
					!mJumpTrace.allsolid &&
					!mJumpTrace.startsolid)
				{
					break;
				}

				if (NAVDEBUG_showCollision)
				{
					G_DrawEdge(NPCS.NPCInfo->jumpDest, floorPos, EDGE_RED_TWOSECOND);
				}
			}

			// If All Traces Failed, Just Try Going Right Back At The Target Location
			//------------------------------------------------------------------------
			if (mJumpTrace.fraction >= 1.0f ||
				mJumpTrace.allsolid ||
				mJumpTrace.startsolid)
			{
				VectorCopy(startPos, NPCS.NPCInfo->jumpDest);
			}
		}
	}

	// Now, Actually Try The Jump To The Dest Target
	//-----------------------------------------------
	if (NPC_Jump(NPCS.NPCInfo->jumpDest,
		NPCS.NPCInfo->jumpTarget ? NPCS.NPCInfo->jumpTarget->s.number : NPCS.NPC->s.number))
	{
		// We Made IT!
		//-------------
		NPC_JumpAnimation();
		NPC_JumpSound();

		NPCS.NPC->client->ps.fd.forceJumpZStart = NPCS.NPC->r.currentOrigin[2];
		NPCS.NPC->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
		NPCS.NPC->client->ps.fd.forcePowersActive |= 1 << FP_LEVITATION;
		NPCS.ucmd.forwardmove = 0;
		NPCS.NPCInfo->jumpTime = 1;

		VectorClear(NPCS.NPC->client->ps.moveDir);
		TIMER_Set(NPCS.NPC, "duck", -level.time);

		return qtrue;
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
	trace_t trace = { 0 };

	//FIXME: What does do about area portals?  THIS IS BROKEN
	//if ( trap->inPVS( NPC->r.currentOrigin, goal->r.currentOrigin ) == qfalse )
	//	return qfalse;

	//Look ahead and see if we're clear to move to our goal position
	if (NAV_CheckAhead(NPCS.NPC, goal->r.currentOrigin, &trace, NPCS.NPC->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP))
	{
		//VectorSubtract( goal->r.currentOrigin, NPC->r.currentOrigin, dir );
		return qtrue;
	}

	if (!FlyingCreature(NPCS.NPC))
	{
		//See if we're too far above
		if (fabs(NPCS.NPC->r.currentOrigin[2] - goal->r.currentOrigin[2]) > 48)
			return qfalse;
	}

	//This is a work around
	const float radius = NPCS.NPC->r.maxs[0] > NPCS.NPC->r.maxs[1] ? NPCS.NPC->r.maxs[0] : NPCS.NPC->r.maxs[1];
	const float dist = Distance(NPCS.NPC->r.currentOrigin, goal->r.currentOrigin);
	const float tFrac = 1.0f - radius / dist;

	if (trace.fraction >= tFrac)
		return qtrue;

	//See if we're looking for a navgoal
	if (goal->flags & FL_NAVGOAL)
	{
		//Okay, didn't get all the way there, let's see if we got close enough:
		if (NAV_HitNavGoal(trace.endpos, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, goal->r.currentOrigin,
			NPCS.NPCInfo->goalRadius, FlyingCreature(NPCS.NPC)))
		{
			//VectorSubtract(goal->r.currentOrigin, NPC->r.currentOrigin, dir);
			return qtrue;
		}
	}

	return qfalse;
}

qboolean NAV_DirSafe(const gentity_t* self, vec3_t dir, const float dist)
{
	//check to see if this NPC can move in the given direction and distance.
	vec3_t mins = { 0 }, end = { 0 };
	trace_t trace = { 0 };

	VectorMA(self->r.currentOrigin, dist, dir, end);

	//Offset the step height
	VectorSet(mins, self->r.mins[0], self->r.mins[1], self->r.mins[2] + STEPSIZE);

	trap->Trace(&trace, self->r.currentOrigin, mins, self->r.maxs, end, self->s.number, CONTENTS_BOTCLIP, qfalse, 0, 0);

	//Do a simple check
	if (trace.allsolid == qfalse && trace.startsolid == qfalse && trace.fraction == 1.0f)
	{
		return qtrue;
	}

	return qfalse;
}

/*
-------------------------
NPC_CheckCombatMove
-------------------------
*/

static QINLINE qboolean NPC_CheckCombatMove(void)
{
	//return NPCInfo->combatMove;
	if (NPCS.NPCInfo->goalEntity && NPCS.NPC->enemy && NPCS.NPCInfo->goalEntity == NPCS.NPC->enemy || NPCS.NPCInfo->
		combatMove)
	{
		return qtrue;
	}

	if (NPCS.NPCInfo->goalEntity && NPCS.NPCInfo->watchTarget)
	{
		if (NPCS.NPCInfo->goalEntity != NPCS.NPCInfo->watchTarget)
		{
			return qtrue;
		}
	}

	return qfalse;
}

/*
-------------------------
NPC_LadderMove
-------------------------
*/

static void NPC_LadderMove(vec3_t dir)
{
	if (dir[2] > 0 || dir[2] < 0 && NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//Set our movement direction
		NPCS.ucmd.upmove = dir[2] > 0 ? 127 : -127;

		//Don't move around on XY
		NPCS.ucmd.forwardmove = NPCS.ucmd.rightmove = 0;
	}
}

/*
-------------------------
NPC_GetMoveInformation
-------------------------
*/

static QINLINE qboolean NPC_GetMoveInformation(vec3_t dir, float* distance)
{
	//NOTENOTE: Use path stacks!

	//Make sure we have somewhere to go
	if (NPCS.NPCInfo->goalEntity == NULL)
	{
		return qfalse;
	}

	if (PM_InLedgeMove(NPCS.NPC->client->ps.legsAnim))
	{
		NPCS.ucmd.forwardmove = 64;
	}

	//Get our move info
	VectorSubtract(NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPC->r.currentOrigin, dir);
	*distance = VectorNormalize(dir);

	VectorCopy(NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPCInfo->blockedDest);

	return qtrue;
}

/*
-------------------------
NAV_GetLastMove
-------------------------
*/

void NAV_GetLastMove(navInfo_t* info)
{
	*info = frameNavInfo;
}

/*
-------------------------
NPC_GetMoveDirection
-------------------------
*/

qboolean NPC_GetMoveDirection(vec3_t out, float* distance)
{
	vec3_t angles = { 0 };

	//Clear the struct
	memset(&frameNavInfo, 0, sizeof frameNavInfo);

	//Get our movement, if any
	if (NPC_GetMoveInformation(frameNavInfo.direction, &frameNavInfo.distance) == qfalse)
		return qfalse;

	//Setup the return value
	*distance = frameNavInfo.distance;

	//For starters
	VectorCopy(frameNavInfo.direction, frameNavInfo.pathDirection);

	//If on a ladder, move appropriately
	if (NPCS.NPC->watertype & CONTENTS_LADDER)
	{
		NPC_LadderMove(frameNavInfo.direction);
		return qtrue;
	}

	if (PM_InLedgeMove(NPCS.NPC->client->ps.legsAnim))
	{
		NPCS.ucmd.forwardmove = 64;
	}

	//Attempt a straight move to goal
	if (NPC_ClearPathToGoal(NPCS.NPCInfo->goalEntity) == qfalse)
	{
		//See if we're just stuck
		if (NAV_MoveToGoal(NPCS.NPC, &frameNavInfo) == WAYPOINT_NONE)
		{
			//Can't reach goal, just face
			vectoangles(frameNavInfo.direction, angles);
			NPCS.NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);
			VectorCopy(frameNavInfo.direction, out);
			*distance = frameNavInfo.distance;
			return qfalse;
		}

		frameNavInfo.flags |= NIF_MACRO_NAV;
	}

	//Avoid any collisions on the way
	if (NAV_AvoidCollision(NPCS.NPC, NPCS.NPCInfo->goalEntity, &frameNavInfo) == qfalse)
	{
		//FIXME: Emit a warning, this is a worst case scenario
		//FIXME: if we have a clear path to our goal (exluding bodies), but then this
		//			check (against bodies only) fails, shouldn't we fall back
		//			to macro navigation?  Like so:
		if (!(frameNavInfo.flags & NIF_MACRO_NAV))
		{
			//we had a clear path to goal and didn't try macro nav, but can't avoid collision so try macro nav here
			//See if we're just stuck
			if (NAV_MoveToGoal(NPCS.NPC, &frameNavInfo) == WAYPOINT_NONE)
			{
				//Can't reach goal, just face
				vectoangles(frameNavInfo.direction, angles);
				NPCS.NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);
				VectorCopy(frameNavInfo.direction, out);
				*distance = frameNavInfo.distance;
				return qfalse;
			}

			frameNavInfo.flags |= NIF_MACRO_NAV;
		}
	}

	//Setup the return values
	VectorCopy(frameNavInfo.direction, out);
	*distance = frameNavInfo.distance;

	return qtrue;
}

/*
-------------------------
NPC_GetMoveDirectionAltRoute
-------------------------
*/
extern int NAVNEW_MoveToGoal(gentity_t* self, navInfo_t* info);
// no SP nav route: follow the bot route instead (NPC_AI_Path.c, Warzone port)
extern qboolean NPC_WPRoute_Direction(gentity_t* self, const vec3_t goal, vec3_t dir);
extern qboolean NAVNEW_AvoidCollision(gentity_t* self, gentity_t* goal, navInfo_t* info, qboolean setBlockedInfo,
	int blockedMovesLimit);

/*
-------------------------
NPC_EdgeEntry_Direction

Missions, as SP (g_navigator.cpp NAV::GetNearestNode, phase II): an NPC that has a clear way to no waypoint node
enters the net at the nearest point of a waypoint edge he has a clear way to. MP's net only knows nodes - such an NPC
stood still for good. t3_stamp's intro: the cultist beside the crates sees neither a node nor his navgoal, the edge
two steps north of him is free; played alone (the intro is watched) the intro never ended (2026-12-13).
Called when the net gave no way (NAVNEW_MoveToGoal) and there is no bot route, on the way to a place (not after
someone): the edges are looked through once a
second, the nearest few inside EDGE_ENTRY_RANGE are tried with NAV_ClearPathToPoint. qtrue = dir set towards the
point; qfalse = none (the NPC faces its goal as before), or he stands on it.
-------------------------
*/
#define EDGE_ENTRY_RANGE	512.0f
#define EDGE_ENTRY_TRIES	4
#define EDGE_ENTRY_RETRY	1000

typedef struct edgeEntry_s
{
	int levelStart; // the map start it was looked up in
	int time;
	qboolean have;
	vec3_t point;
} edgeEntry_t;

static edgeEntry_t npc_edge_entry[MAX_GENTITIES];

static qboolean NPC_EdgeEntry_Direction(gentity_t* self, vec3_t dir)
{
	if (level.gametype != GT_SINGLE_PLAYER || !self || !self->client || !self->NPC || self->s.number < 0
		|| self->s.number >= MAX_GENTITIES || self->waypoint != WAYPOINT_NONE
		|| self->client->ps.eFlags2 & EF2_FLYING)
	{
		return qfalse; // (he has a node: the net's own failure, a blocked or missing path. Fliers go straight.)
	}
	if (!self->NPC->goalEntity || self->NPC->goalEntity->client || self->NPC->goalEntity == self->enemy)
	{
		// Only on the way to a place (a script's navgoal, a patrol point). After someone - an enemy, a leader - the
		// AIs have their own ways when the net gives none (straight at him, a jump ...): the rancor, sent to an edge
		// and then straight at his enemy again, went back and forth between the two.
		return qfalse;
	}

	edgeEntry_t* entry = &npc_edge_entry[self->s.number];

	if (entry->levelStart != level.startTime || level.time < entry->time
		|| level.time - entry->time >= EDGE_ENTRY_RETRY)
	{
		float best_dist[EDGE_ENTRY_TRIES] = { 0 };
		vec3_t best_point[EDGE_ENTRY_TRIES] = { 0 };
		int num_best = 0;
		const int num_nodes = trap->Nav_GetNumNodes();

		for (int a = 0; a < num_nodes; a++)
		{
			vec3_t pa = { 0 };
			const int num_edges = trap->Nav_GetNodeNumEdges(a);

			trap->Nav_GetNodePosition(a, pa);
			for (int k = 0; k < num_edges; k++)
			{
				const int b = trap->Nav_GetNodeEdge(a, k);
				vec3_t pb = { 0 }, ab = { 0 }, ap = { 0 }, point = { 0 };

				if (b <= a || b >= num_nodes)
				{
					continue; // (each edge once)
				}
				trap->Nav_GetNodePosition(b, pb);
				VectorSubtract(pb, pa, ab);
				VectorSubtract(self->r.currentOrigin, pa, ap);
				const float len_sq = DotProduct(ab, ab);
				if (len_sq < 1.0f)
				{
					continue;
				}
				const float t = DotProduct(ap, ab) / len_sq;
				if (t <= 0.0f || t >= 1.0f)
				{
					continue; // (as SP: only a point inside the edge - its ends are the nodes, tried before)
				}
				VectorMA(pa, t, ab, point);
				const float dist = Distance(self->r.currentOrigin, point);
				if (dist > EDGE_ENTRY_RANGE)
				{
					continue;
				}
				// keep the nearest few, nearest first
				int at = num_best;
				while (at > 0 && best_dist[at - 1] > dist)
				{
					at--;
				}
				if (at >= EDGE_ENTRY_TRIES)
				{
					continue;
				}
				if (num_best < EDGE_ENTRY_TRIES)
				{
					num_best++;
				}
				for (int m = num_best - 1; m > at; m--)
				{
					best_dist[m] = best_dist[m - 1];
					VectorCopy(best_point[m - 1], best_point[m]);
				}
				best_dist[at] = dist;
				VectorCopy(point, best_point[at]);
			}
		}

		entry->levelStart = level.startTime;
		entry->time = level.time;
		entry->have = qfalse;
		for (int i = 0; i < num_best; i++)
		{
			if (NAV_ClearPathToPoint(self, self->r.mins, self->r.maxs, best_point[i], self->clipmask, ENTITYNUM_NONE))
			{
				VectorCopy(best_point[i], entry->point);
				entry->have = qtrue;
				break;
			}
		}
	}

	if (!entry->have)
	{
		return qfalse;
	}

	vec3_t to = { 0 };

	VectorSubtract(entry->point, self->r.currentOrigin, to);
	to[2] = 0.0f;
	if (VectorNormalize(to) < 8.0f)
	{
		return qfalse; // (he stands on it)
	}
	VectorCopy(to, dir);
	return qtrue;
}

/*
-------------------------
NPC_BreakerRoute_Direction

Missions, as SP (g_navigator.cpp): the way of an NPC that walks through breakables (NPCAI_NAV_THROUGH_BREAKABLES: the
rancors). SP's net knows two things MP's does not: an edge has a size - a big NPC does not get the edges only a man
fits through - and an edge blocked by a breakable is open to the one who can break it. MP's net fails every edge
behind a breakable for everybody and sends everybody through every doorway: t3_stamp's rancor stood before his wall
or at the players' doorway beside it (2026-12-13).
So such an NPC gets his own route over the net's nodes: an edge counts if SP's large hull (SC_LARGE_RADIUS,
SC_LARGE_HEIGHT) gets from node to node, or if the first thing in its way is a breakable that is his to break (SP
TestEdge: "assume they will be cleared later"). He walks into it, NPC_Touch names it, his AI smashes it.
He gets onto the net at a near node of that route he can walk to, then walks it edge by edge. The traces are
kept a few seconds, the route is planned every BREAKER_PLAN ms and when he reaches a node.
Returns 1 = dir set towards the node he walks to; 0 = not his business (the caller asks the net as before);
-1 = he is after someone and has no such way, or stands at its end: no way (the net's is not his size) - his AI
goes on as SP's does without a path, straight at his enemy.
-------------------------
*/
#define BREAKER_MAX_NODES	1024
#define BREAKER_MAX_EDGES	24
#define BREAKER_RADIUS		60.0f	// SP: SC_LARGE_RADIUS
#define BREAKER_HEIGHT		120.0f	// SP: SC_LARGE_HEIGHT
#define BREAKER_EDGE_KEEP	3000
#define BREAKER_PLAN		500
#define BREAKER_START_TRIES	8
#define BREAKER_GOAL_RANGE	512.0f
#define BREAKER_EDGE_STRAY	256.0f
#define BREAKER_KEEP_START	96.0f
#define BREAKER_NO_WAY		1.0e12f

typedef struct breakerEdge_s
{
	int time; // 0 = not traced yet
	int hit; // ENTITYNUM_NONE = nothing in the way, ENTITYNUM_WORLD = the world, else the entity
} breakerEdge_t;

typedef struct breakerPlan_s
{
	int levelStart; // the map start it was planned in
	int time;
	qboolean have;
	int node; // the node he walks to
	int from; // the node he left for it (he walks that edge), or WAYPOINT_NONE
	vec3_t point;
} breakerPlan_t;

static breakerEdge_t breaker_edges[BREAKER_MAX_NODES][BREAKER_MAX_EDGES];
static int breaker_edges_level = -1;
static breakerPlan_t breaker_plan[MAX_GENTITIES];
static vec3_t breaker_pos[BREAKER_MAX_NODES];
static float breaker_cost[BREAKER_MAX_NODES];
static byte breaker_done[BREAKER_MAX_NODES];
static qboolean npc_breaker_route_used = qfalse; // this move's direction came from the breaker route

extern qboolean G_EntIsBreakable(int entityNum);

// What stands between two points for SP's large hull: ENTITYNUM_NONE = nothing. Characters do not count (they move).
static int NPC_BreakerTrace(const vec3_t from, const vec3_t to, const int ignore, const qboolean retryInDoNotEnter)
{
	const vec3_t mins = { -BREAKER_RADIUS, -BREAKER_RADIUS, 0.0f };
	const vec3_t maxs = { BREAKER_RADIUS, BREAKER_RADIUS, BREAKER_HEIGHT };
	int mask = (MASK_NPCSOLID | CONTENTS_BOTCLIP) & ~CONTENTS_BODY;
	trace_t tr = { 0 };

	trap->Trace(&tr, from, mins, maxs, to, ignore, mask, qfalse, 0, 0);
	if (retryInDoNotEnter && (tr.allsolid || tr.startsolid))
	{
		// (SP MoveTrace: started inside a "do not enter" brush)
		mask &= ~CONTENTS_BOTCLIP;
		trap->Trace(&tr, from, mins, maxs, to, ignore, mask, qfalse, 0, 0);
	}
	if (!tr.allsolid && !tr.startsolid && tr.fraction == 1.0f)
	{
		return ENTITYNUM_NONE;
	}
	return tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD ? tr.entityNum : ENTITYNUM_WORLD;
}

// SP's G_EntIsBreakable( entityNum, breaker ): a breakable with an NPC_targetname is only that NPC's to break.
qboolean NPC_BreakerCanBreak(const gentity_t* self, const int entNum)
{
	if (!G_EntIsBreakable(entNum))
	{
		return qfalse;
	}

	const gentity_t* ent = &g_entities[entNum];

	if (!ent->inuse)
	{
		return qfalse;
	}
	if (ent->NPC_targetname && ent->NPC_targetname[0]
		&& (!self->targetname || Q_stricmp(ent->NPC_targetname, self->targetname)))
	{
		return qfalse;
	}
	return qtrue;
}

// Can he walk straight to a point: with his own box (a node may be nearer to a wall than he is wide - near enough
// counts, as NAV_CheckAhead has it), or with SP's hull. A breakable of his in the way does not stop him.
static qboolean NPC_BreakerCanWalkTo(const gentity_t* self, const vec3_t point, const qboolean ownBox)
{
	if (!ownBox)
	{
		const int hit = NPC_BreakerTrace(self->r.currentOrigin, point, self->s.number, qtrue);

		return hit == ENTITYNUM_NONE || hit != ENTITYNUM_WORLD && NPC_BreakerCanBreak(self, hit) ? qtrue : qfalse;
	}

	vec3_t mins = { 0 };
	int mask = self->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP;
	trace_t tr = { 0 };

	VectorCopy(self->r.mins, mins);
	mins[2] += STEPSIZE;
	trap->Trace(&tr, self->r.currentOrigin, mins, self->r.maxs, point, self->s.number, mask, qfalse, 0, 0);
	if (tr.allsolid || tr.startsolid)
	{
		mask &= ~CONTENTS_BOTCLIP;
		trap->Trace(&tr, self->r.currentOrigin, mins, self->r.maxs, point, self->s.number, mask, qfalse, 0, 0);
	}
	if (tr.allsolid || tr.startsolid)
	{
		return qfalse;
	}
	if (tr.fraction == 1.0f || tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD && NPC_BreakerCanBreak(self, tr.entityNum))
	{
		return qtrue;
	}

	const float dist = Distance(self->r.currentOrigin, point);

	return dist > self->r.maxs[0] && tr.fraction >= 1.0f - self->r.maxs[0] / dist ? qtrue : qfalse;
}

// Edge number k of node a (to node b): open to him?
static qboolean NPC_BreakerEdgeOpen(const gentity_t* self, const int a, const int k, const int b)
{
	breakerEdge_t* edge = &breaker_edges[a][k];
	const int keep = BREAKER_EDGE_KEEP + (a * 7 + k * 3) % 16 * 125; // (not all of them in one frame)

	if (!edge->time || level.time < edge->time || level.time - edge->time >= keep
		|| edge->hit >= 0 && edge->hit < ENTITYNUM_WORLD
		&& (!g_entities[edge->hit].inuse || !g_entities[edge->hit].r.linked))
	{
		edge->hit = NPC_BreakerTrace(breaker_pos[a], breaker_pos[b], ENTITYNUM_NONE, qfalse);
		edge->time = level.time > 0 ? level.time : 1;
	}
	if (edge->hit == ENTITYNUM_NONE)
	{
		return qtrue;
	}
	if (edge->hit == ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	return NPC_BreakerCanBreak(self, edge->hit);
}

// The way between two neighbouring nodes: one trace for both directions, kept with the lower node.
static qboolean NPC_BreakerWayOpen(const gentity_t* self, const int from, const int to)
{
	const int a = from < to ? from : to;
	const int b = from < to ? to : from;
	int num_edges = trap->Nav_GetNodeNumEdges(a);

	if (num_edges > BREAKER_MAX_EDGES)
	{
		num_edges = BREAKER_MAX_EDGES;
	}
	for (int k = 0; k < num_edges; k++)
	{
		if (trap->Nav_GetNodeEdge(a, k) == b)
		{
			return NPC_BreakerEdgeOpen(self, a, k, b);
		}
	}
	// (listed at the higher node only)
	num_edges = trap->Nav_GetNodeNumEdges(b);
	if (num_edges > BREAKER_MAX_EDGES)
	{
		num_edges = BREAKER_MAX_EDGES;
	}
	for (int k = 0; k < num_edges; k++)
	{
		if (trap->Nav_GetNodeEdge(b, k) == a)
		{
			return NPC_BreakerEdgeOpen(self, b, k, a);
		}
	}
	return qfalse;
}

static float NPC_BreakerDistToEdge(const vec3_t point, const vec3_t a, const vec3_t b)
{
	vec3_t ab = { 0 }, ap = { 0 }, on = { 0 };

	VectorSubtract(b, a, ab);
	VectorSubtract(point, a, ap);
	ab[2] = ap[2] = 0.0f;

	const float len_sq = DotProduct(ab, ab);
	float t = len_sq > 1.0f ? DotProduct(ap, ab) / len_sq : 0.0f;

	if (t < 0.0f)
	{
		t = 0.0f;
	}
	else if (t > 1.0f)
	{
		t = 1.0f;
	}
	VectorMA(a, t, ab, on);
	return DistanceHorizontal(point, on);
}

static void NPC_BreakerPlan(const gentity_t* self, gentity_t* goal, breakerPlan_t* plan, const int num_nodes)
{
	const qboolean had = plan->levelStart == level.startTime && plan->have ? qtrue : qfalse;
	const int was_node = had ? plan->node : WAYPOINT_NONE;
	const int was_from = had ? plan->from : WAYPOINT_NONE;
	const float arrive = self->r.maxs[0] > 32.0f ? self->r.maxs[0] : 32.0f; // (he may be wider than a node's place)

	plan->levelStart = level.startTime;
	plan->time = level.time;
	plan->have = qfalse;

	if (breaker_edges_level != level.startTime)
	{
		memset(breaker_edges, 0, sizeof breaker_edges);
		breaker_edges_level = level.startTime;
	}
	for (int i = 0; i < num_nodes; i++)
	{
		trap->Nav_GetNodePosition(i, breaker_pos[i]);
		breaker_cost[i] = BREAKER_NO_WAY;
		breaker_done[i] = 0;
	}

	// the goal's node: the net's nearest one with a clear way (that test needs a client), else the nearest one
	int goal_node = goal->client
		? trap->Nav_GetNearestNode((sharedEntity_t*)goal, goal->waypoint, NF_CLEAR_PATH, WAYPOINT_NONE)
		: WAYPOINT_NONE;

	if (goal_node < 0 || goal_node >= num_nodes)
	{
		float best = BREAKER_GOAL_RANGE * BREAKER_GOAL_RANGE;

		goal_node = WAYPOINT_NONE;
		for (int i = 0; i < num_nodes; i++)
		{
			const float dist_sq = DistanceSquared(breaker_pos[i], goal->r.currentOrigin);

			if (dist_sq < best)
			{
				best = dist_sq;
				goal_node = i;
			}
		}
		if (goal_node == WAYPOINT_NONE)
		{
			return;
		}
	}

	// every node's way length to the goal's node, over the edges open to him
	breaker_cost[goal_node] = 0.0f;
	for (;;)
	{
		int at = WAYPOINT_NONE;

		for (int i = 0; i < num_nodes; i++)
		{
			if (!breaker_done[i] && breaker_cost[i] < BREAKER_NO_WAY
				&& (at == WAYPOINT_NONE || breaker_cost[i] < breaker_cost[at]))
			{
				at = i;
			}
		}
		if (at == WAYPOINT_NONE)
		{
			break;
		}
		breaker_done[at] = 1;

		int num_edges = trap->Nav_GetNodeNumEdges(at);

		if (num_edges > BREAKER_MAX_EDGES)
		{
			num_edges = BREAKER_MAX_EDGES;
		}
		for (int k = 0; k < num_edges; k++)
		{
			const int to = trap->Nav_GetNodeEdge(at, k);

			if (to < 0 || to >= num_nodes || to == at || breaker_done[to])
			{
				continue;
			}

			const float cost = breaker_cost[at] + Distance(breaker_pos[at], breaker_pos[to]);

			if (cost < breaker_cost[to] && NPC_BreakerWayOpen(self, to, at))
			{
				breaker_cost[to] = cost;
			}
		}
	}

	int stand = WAYPOINT_NONE; // the node of his way he stands on

	if (was_node >= 0 && was_node < num_nodes && breaker_cost[was_node] < BREAKER_NO_WAY)
	{
		if (DistanceHorizontal(self->r.currentOrigin, breaker_pos[was_node]) < arrive)
		{
			stand = was_node;
		}
		else if (was_from >= 0 && was_from < num_nodes && breaker_cost[was_node] < breaker_cost[was_from]
			&& NPC_BreakerDistToEdge(self->r.currentOrigin, breaker_pos[was_from], breaker_pos[was_node])
			< BREAKER_EDGE_STRAY
			&& NPC_BreakerWayOpen(self, was_from, was_node))
		{
			// he walks an edge of his way: on with it
			plan->node = was_node;
			plan->from = was_from;
			VectorCopy(breaker_pos[was_node], plan->point);
			plan->have = qtrue;
			return;
		}
	}

	if (stand == WAYPOINT_NONE)
	{
		// onto the net: of the nearest nodes with a way, one he can walk to - with his own box, else with SP's hull
		int near_node[BREAKER_START_TRIES] = { 0 };
		float near_dist[BREAKER_START_TRIES] = { 0 };
		int num_near = 0;
		int start = WAYPOINT_NONE;
		float start_dist = 0.0f;

		for (int i = 0; i < num_nodes; i++)
		{
			if (breaker_cost[i] >= BREAKER_NO_WAY)
			{
				continue;
			}

			const float dz = fabsf(breaker_pos[i][2] - self->r.currentOrigin[2]);

			if (dz > 256.0f)
			{
				continue; // (another floor)
			}

			const float dist = DistanceHorizontal(self->r.currentOrigin, breaker_pos[i]) + (dz > 30.0f ? dz : 0.0f);
			int at = num_near;

			while (at > 0 && near_dist[at - 1] > dist)
			{
				at--;
			}
			if (at >= BREAKER_START_TRIES)
			{
				continue;
			}
			if (num_near < BREAKER_START_TRIES)
			{
				num_near++;
			}
			for (int m = num_near - 1; m > at; m--)
			{
				near_dist[m] = near_dist[m - 1];
				near_node[m] = near_node[m - 1];
			}
			near_dist[at] = dist;
			near_node[at] = i;
		}
		for (int pass = 0; pass < 2 && start == WAYPOINT_NONE; pass++)
		{
			// of those, the one with the shortest way over it (the one he was walking to counts as a bit nearer:
			// no turning back and forth between two that are as good)
			float best_total = BREAKER_NO_WAY;

			for (int n = 0; n < num_near; n++)
			{
				const float total = near_dist[n] + breaker_cost[near_node[n]]
					- (near_node[n] == was_node ? BREAKER_KEEP_START : 0.0f);

				if (total < best_total
					&& NPC_BreakerCanWalkTo(self, breaker_pos[near_node[n]], pass == 0 ? qtrue : qfalse))
				{
					best_total = total;
					start = near_node[n];
					start_dist = near_dist[n];
				}
			}
		}
		if (start == WAYPOINT_NONE)
		{
			return;
		}
		if (start_dist >= arrive)
		{
			plan->node = start;
			plan->from = WAYPOINT_NONE;
			VectorCopy(breaker_pos[start], plan->point);
			plan->have = qtrue;
			return;
		}
		stand = start;
	}

	// he stands on a node of his way: on to the next one
	if (stand == goal_node)
	{
		return; // (its end)
	}

	int next = WAYPOINT_NONE;
	float best = BREAKER_NO_WAY;
	int num_edges = trap->Nav_GetNodeNumEdges(stand);

	if (num_edges > BREAKER_MAX_EDGES)
	{
		num_edges = BREAKER_MAX_EDGES;
	}
	for (int k = 0; k < num_edges; k++)
	{
		const int to = trap->Nav_GetNodeEdge(stand, k);

		if (to < 0 || to >= num_nodes || to == stand || breaker_cost[to] >= breaker_cost[stand])
		{
			continue;
		}

		const float cost = breaker_cost[to] + Distance(breaker_pos[stand], breaker_pos[to]);

		if (cost < best && NPC_BreakerWayOpen(self, stand, to))
		{
			best = cost;
			next = to;
		}
	}
	if (next == WAYPOINT_NONE)
	{
		return;
	}
	plan->node = next;
	plan->from = stand;
	VectorCopy(breaker_pos[next], plan->point);
	plan->have = qtrue;
}

static int NPC_BreakerRoute_Direction(gentity_t* self, gentity_t* goal, vec3_t dir)
{
	if (level.gametype != GT_SINGLE_PLAYER || !self || !self->client || !self->NPC || !goal || !goal->inuse
		|| !(self->NPC->aiFlags & NPCAI_NAV_THROUGH_BREAKABLES)
		|| self->s.number < 0 || self->s.number >= MAX_GENTITIES
		|| self->client->ps.eFlags2 & EF2_FLYING)
	{
		return 0;
	}

	const int num_nodes = trap->Nav_GetNumNodes();

	if (num_nodes < 2 || num_nodes > BREAKER_MAX_NODES)
	{
		return 0; // (no net, or one too big for this)
	}

	breakerPlan_t* plan = &breaker_plan[self->s.number];
	const float arrive = self->r.maxs[0] > 32.0f ? self->r.maxs[0] : 32.0f;

	if (plan->levelStart != level.startTime || level.time < plan->time || level.time - plan->time >= BREAKER_PLAN
		|| plan->have && DistanceHorizontal(self->r.currentOrigin, plan->point) < arrive)
	{
		NPC_BreakerPlan(self, goal, plan, num_nodes);
	}

	vec3_t to = { 0 };

	if (plan->have)
	{
		VectorSubtract(plan->point, self->r.currentOrigin, to);
		to[2] = 0.0f;
	}
	if (!plan->have || VectorNormalize(to) < 1.0f)
	{
		// After someone: no way. To a place (a script's navgoal): the net's, as before.
		return goal->client || goal == self->enemy ? -1 : 0;
	}
	VectorCopy(to, dir);
	return 1;
}

static qboolean NPC_GetMoveDirectionAltRoute(vec3_t out, float* distance, const qboolean tryStraight)
{
	vec3_t angles = { 0 };

	NPCS.NPCInfo->aiFlags &= ~NPCAI_BLOCKED;
	npc_breaker_route_used = qfalse;

	//Clear the struct
	memset(&frameNavInfo, 0, sizeof frameNavInfo);

	//Get our movement, if any
	if (NPC_GetMoveInformation(frameNavInfo.direction, &frameNavInfo.distance) == qfalse)
		return qfalse;

	//Setup the return value
	*distance = frameNavInfo.distance;

	//For starters
	VectorCopy(frameNavInfo.direction, frameNavInfo.pathDirection);

	//If on a ladder, move appropriately
	if (NPCS.NPC->watertype & CONTENTS_LADDER)
	{
		NPC_LadderMove(frameNavInfo.direction);
		return qtrue;
	}

	//Attempt a straight move to goal
	if (!tryStraight || NPC_ClearPathToGoal(NPCS.NPCInfo->goalEntity) == qfalse)
	{
		//blocked
		//Can't get straight to goal, use macro nav
		//(missions: a rancor's own way over the net - SP's size and breakable rules - comes before the net's)
		const int breaker = NPC_BreakerRoute_Direction(NPCS.NPC, NPCS.NPCInfo->goalEntity, frameNavInfo.direction);

		if (breaker > 0)
		{
			npc_breaker_route_used = qtrue;
		}
		else if (breaker < 0 || NAVNEW_MoveToGoal(NPCS.NPC, &frameNavInfo) == WAYPOINT_NONE
			&& !NPC_WPRoute_Direction(NPCS.NPC, NPCS.NPCInfo->goalEntity->r.currentOrigin, frameNavInfo.direction)
			&& !NPC_EdgeEntry_Direction(NPCS.NPC, frameNavInfo.direction))
		{
			//Can't reach goal, just face
			vectoangles(frameNavInfo.direction, angles);
			NPCS.NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);
			VectorCopy(frameNavInfo.direction, out);
			*distance = frameNavInfo.distance;
			return qfalse;
		}
		//else we are on our way
		frameNavInfo.flags |= NIF_MACRO_NAV;
	}
	else
	{
		//we have no architectural problems, see if there are ents inthe way and try to go around them
		//not blocked
		if (d_altRoutes.integer)
		{
			//try macro nav
			navInfo_t tempInfo = { 0 };
			memcpy(&tempInfo, &frameNavInfo, sizeof tempInfo);
			if (NAVNEW_AvoidCollision(NPCS.NPC, NPCS.NPCInfo->goalEntity, &tempInfo, qtrue, 5) == qfalse)
			{
				//revert to macro nav
				//Can't get straight to goal, dump tempInfo and use macro nav
				const int breaker = NPC_BreakerRoute_Direction(NPCS.NPC, NPCS.NPCInfo->goalEntity,
					frameNavInfo.direction);

				if (breaker > 0)
				{
					npc_breaker_route_used = qtrue;
				}
				else if (breaker < 0 || NAVNEW_MoveToGoal(NPCS.NPC, &frameNavInfo) == WAYPOINT_NONE
					&& !NPC_WPRoute_Direction(NPCS.NPC, NPCS.NPCInfo->goalEntity->r.currentOrigin, frameNavInfo.direction)
					&& !NPC_EdgeEntry_Direction(NPCS.NPC, frameNavInfo.direction))
				{
					//Can't reach goal, just face
					vectoangles(frameNavInfo.direction, angles);
					NPCS.NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);
					VectorCopy(frameNavInfo.direction, out);
					*distance = frameNavInfo.distance;
					return qfalse;
				}
				//else we are on our way
				frameNavInfo.flags |= NIF_MACRO_NAV;
			}
			else
			{
				//otherwise, either clear or can avoid
				memcpy(&frameNavInfo, &tempInfo, sizeof frameNavInfo);
			}
		}
		else
		{
			//OR: just give up
			if (NAVNEW_AvoidCollision(NPCS.NPC, NPCS.NPCInfo->goalEntity, &frameNavInfo, qtrue, 30) == qfalse)
			{
				//give up
				return qfalse;
			}
		}
	}

	//Setup the return values
	VectorCopy(frameNavInfo.direction, out);
	*distance = frameNavInfo.distance;

	return qtrue;
}

extern qboolean NPC_MoveDirClear(int forwardmove, int rightmove, qboolean reset);
extern qboolean G_EntIsBreakable(int entityNum);

qboolean NPC_EntityIsBreakable(const gentity_t* ent)
{
	if (ent
		&& ent->inuse
		&& ent->takedamage
		&& ent->classname
		&& ent->classname[0]
		&& ent->s.eType != ET_INVISIBLE
		&& ent->s.eType != ET_NPC
		&& ent->s.eType != ET_PLAYER
		&& !ent->client
		&& G_EntIsBreakable(ent->s.number)
		&& !EntIsGlass(ent)
		&& ent->health > 0
		&& !(ent->r.svFlags & SVF_PLAYER_USABLE))
	{
		return qtrue;
	}

	return qfalse;
}

qboolean NPC_IsAlive(const gentity_t* self, const gentity_t* npc)
{
	if (!NPCS.NPC)
	{
		return qfalse;
	}

	if (self && self->client && NPC_EntityIsBreakable(NPCS.NPC) && NPCS.NPC->health > 0)
	{
		return qtrue;
	}

	if (NPCS.NPC->s.eType == ET_NPC || NPCS.NPC->s.eType == ET_PLAYER)
	{
		if (NPCS.NPC->client && NPCS.NPC->client->ps.pm_type == PM_SPECTATOR)
		{
			return qfalse;
		}

		if (NPCS.NPC->health <= 0 && (NPCS.NPC->client && NPCS.NPC->client->ps.stats[STAT_HEALTH] <= 0))
		{
			return qfalse;
		}
	}
	else
	{
		return qfalse;
	}

	return qtrue;
}

extern qboolean NPC_MoveDirClear(int forwardmove, int rightmove, qboolean reset);
extern void G_DebugPrint(int level, const char* format, ...);

// Move an NPC or bot in a given direction using usercmd logic.
// Behaviour preserved; only safety and structure improved.
static qboolean SJE_UcmdMoveForDir(const gentity_t* self, usercmd_t* cmd,
	vec3_t dir, qboolean walk, vec3_t dest)
{
	vec3_t forward = { 0 }, right = { 0 };

	// SAFETY FIX: self and self->client must exist
	if (self == NULL || self->client == NULL)
	{
		G_DebugPrint(WL_WARNING, "SJE_UcmdMoveForDir: self or self->client was NULL\n");
		return qfalse;
	}

	const float walkSpeed = 63.0f;
	const gentity_t* aiEnt = self;

	// Water combat logic (behaviour preserved)
	if (self->waterlevel > 0 &&
		self->enemy &&
		self->enemy->client &&
		NPC_IsAlive(self, self->enemy) == qtrue)
	{
		// NPC checks water level to avoid drowning while attacking
	}

	// Jedi always walk when in saber combat
	if (self->client->ps.weapon == WP_SABER &&
		self->enemy &&
		self->enemy->client &&
		self->enemy->client->ps.weapon == WP_SABER &&
		Distance(self->r.currentOrigin, self->enemy->r.currentOrigin) < 110.0f)
	{
		walk = qtrue;
	}

	if (walk == qtrue)
	{
		cmd->buttons |= BUTTON_WALKING;
	}

	// Safe: self->client is guaranteed non‑NULL above
	AngleVectors(self->client->ps.viewangles, forward, right, NULL);

	cmd->upmove = 0;

	// Flatten vectors
	dir[2] = 0;
	VectorNormalize(dir);

	forward[2] = 0;
	VectorNormalize(forward);

	right[2] = 0;
	VectorNormalize(right);

	// NPCs cheat and store moveDir directly
	VectorCopy(dir, self->client->ps.moveDir);

	// Compute movement magnitude
	const float speed = (walk == qtrue) ? walkSpeed : 127.0f;
	const float forwardmove = speed * DotProduct(forward, dir);
	const float rightmove = speed * DotProduct(right, dir);

	// Optimize magnitude for maximum speed
	if (Q_fabs(forwardmove) > Q_fabs(rightmove))
	{
		const float highestforward = (forwardmove < 0.0f) ? -speed : speed;
		const float highestright = highestforward * rightmove / forwardmove;

		cmd->forwardmove = ClampChar(highestforward);
		cmd->rightmove = ClampChar(highestright);
	}
	else
	{
		const float highestright = (rightmove < 0.0f) ? -speed : speed;
		const float highestforward = highestright * forwardmove / rightmove;

		cmd->forwardmove = ClampChar(highestforward);
		cmd->rightmove = ClampChar(highestright);
	}

	// Swimming → always go upward
	if (self->waterlevel > 0)
	{
		cmd->upmove = 127.0f;
	}

	// Ground movement safety check
	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE &&
		NPC_MoveDirClear(cmd->forwardmove, cmd->rightmove, qfalse) == qfalse)
	{
		cmd->forwardmove = 0;
		cmd->rightmove = 0;
		return qfalse;
	}

	// Bot AI movement (ET_PLAYER)
	if (aiEnt->s.eType == ET_PLAYER)
	{
		vec3_t viewAngles = { 0 };
		vectoangles(dir, viewAngles);
		trap->EA_View(aiEnt->s.number, viewAngles);

		const qboolean walkingCmd =
			(aiEnt->client && (aiEnt->client->pers.cmd.buttons & BUTTON_WALKING)) ? qtrue : qfalse;

		if (walkingCmd == qtrue)
		{
			trap->EA_Action(aiEnt->s.number, 0x0080000);
			trap->EA_Move(aiEnt->s.number, dir, 100);
		}
		else
		{
			trap->EA_Move(aiEnt->s.number, dir, 200);
		}

		// Strafe / jump logic
		if (self->bot_strafe_jump_timer > level.time)
		{
			trap->EA_Jump(aiEnt->s.number);
		}
		else if (self->bot_strafe_left_timer > level.time)
		{
			trap->EA_MoveLeft(aiEnt->s.number);
		}
		else if (self->bot_strafe_right_timer > level.time)
		{
			trap->EA_MoveRight(aiEnt->s.number);
		}
	}

	return qtrue;
}
#endif

void G_UcmdMoveForDir(const gentity_t* self, usercmd_t* cmd, vec3_t dir)
{
	vec3_t forward = { 0 }, right = { 0 };

	AngleVectors(self->SHR_currentAngles, forward, right, NULL);

	dir[2] = 0;
	VectorNormalize(dir);
	//NPCs cheat and store this directly because converting movement into a ucmd loses precision
	VectorCopy(dir, self->client->ps.moveDir);

	float fDot = DotProduct(forward, dir) * 127.0f;
	float rDot = DotProduct(right, dir) * 127.0f;
	//Must clamp this because DotProduct is not guaranteed to return a number within -1 to 1, and that would be bad when we're shoving this into a signed byte
	if (fDot > 127.0f)
	{
		fDot = 127.0f;
	}
	if (fDot < -127.0f)
	{
		fDot = -127.0f;
	}
	if (rDot > 127.0f)
	{
		rDot = 127.0f;
	}
	if (rDot < -127.0f)
	{
		rDot = -127.0f;
	}
	cmd->forwardmove = floor(fDot);
	cmd->rightmove = floor(rDot);

#ifndef SP_GAME
	qboolean walk = qfalse;

	// (not last frame's BUTTON_WALKING from pers.cmd: ClientThink sets it on every standing / slowing NPC, so it latched
	// on and a chasing NPC moved at walkSpeed with the run anim - "NPCs move very slowly". SP has no such carry-over.)

	// enemy first: an NPC following its leader has no enemy (NULL dereference crash)
	if (self->enemy
		&& self->enemy->client
		&& self->enemy->client->ps.weapon == WP_SABER
		&& Distance(self->r.currentOrigin, self->enemy->r.currentOrigin) < 110.0)
	{
		walk = qtrue;
	}

	if (walk)
	{
		cmd->buttons |= BUTTON_WALKING;
	}
#endif

	//SJE_UcmdMoveForDir(self, &self->client->pers.cmd, dir, walk, dest);
}

/*
-------------------------
NPC_MoveToGoal

  Now assumes goal is goalEntity, was no reason for it to be otherwise
-------------------------
*/

#if	AI_TIMERS
extern int navTime;
#endif//	AI_TIMERS
#ifdef SP_GAME
qboolean NPC_MoveToGoal(qboolean tryStraight) //FIXME: tryStraight not even used!  Stop passing it
{
#if	AI_TIMERS
	int	startTime = GetTime(0);
#endif//	AI_TIMERS

	if (PM_InKnockDown(&NPC->client->ps) || BG_InAnimRange(NPC->client->ps.legsAnim, BOTH_PAIN1, BOTH_PAIN18) && NPC->client->ps.legsAnimTimer > 0)
	{
		//If taking full body pain, don't move
		return qtrue;
	}

	if (NPC->s.eFlags & EF_LOCKED_TO_WEAPON)
	{
		//If in an emplaced gun, never try to navigate!
		return qtrue;
	}

	if (NPC->s.eFlags & EF_HELD_BY_RANCOR)
	{
		//If in a rancor's hand, never try to navigate!
		return qtrue;
	}
	if (NPC->s.eFlags & EF_HELD_BY_WAMPA)
	{
		//If in a wampa's hand, never try to navigate!
		return qtrue;
	}
	if (NPC->s.eFlags & EF_HELD_BY_SAND_CREATURE)
	{
		//If in a worm's mouth, never try to navigate!
		return qtrue;
	}

	if (NPC->watertype & CONTENTS_LADDER)
	{
		//Do we still want to do this?
		vec3_t dir = {};
		VectorSubtract(NPCInfo->goalEntity->currentOrigin, NPC->currentOrigin, dir);
		VectorNormalize(dir);
		NPC_LadderMove(dir);
	}

	bool moveSuccess = false;
	STEER::Activate(NPC);
	{
		// Attempt To Steer Directly To Our Goal
		//---------------------------------------
		moveSuccess = STEER::GoTo(NPC, NPCInfo->goalEntity, NPCInfo->goalRadius);

		// Perhaps Not Close Enough?  Try To Use The Navigation Grid
		//-----------------------------------------------------------
		if (!moveSuccess)
		{
			moveSuccess = NAV::GoTo(NPC, NPCInfo->goalEntity);
			if (!moveSuccess)
			{
				STEER::Stop(NPC);
			}
		}
	}
	STEER::DeActivate(NPC, &ucmd);

#if	AI_TIMERS
	navTime += GetTime(startTime);
#endif//	AI_TIMERS
	return static_cast<qboolean>(moveSuccess);
}

/*
-------------------------
void NPC_SlideMoveToGoal(  )

  Now assumes goal is goalEntity, if want to use tempGoal, you set that before calling the func
-------------------------
*/
qboolean NPC_SlideMoveToGoal()
{
	const float saveYaw = NPC->client->ps.viewangles[YAW];

	NPCInfo->combatMove = qtrue;

	const qboolean ret = NPC_MoveToGoal(qtrue);

	NPCInfo->desiredYaw = saveYaw;

	return ret;
}

/*
-------------------------
NPC_ApplyRoff
-------------------------
*/

void NPC_ApplyRoff()
{
	PlayerStateToEntityState(&NPC->client->ps, &NPC->s);
	VectorCopy(NPC->currentOrigin, NPC->lastOrigin);

	// use the precise origin for linking
	gi.linkentity(NPC);
}
#else
qboolean NPC_MoveToGoal(const qboolean tryStraight)
{
	float distance = 0.0f;
	vec3_t dir = { 0.0f, 0.0f, 0.0f }; // SJE: not every path of the move-direction call sets it

#if	AI_TIMERS
	int	startTime = GetTime(0);
#endif//	AI_TIMERS
	//If taking full body pain, don't move
	if (PM_InKnockDown(&NPCS.NPC->client->ps) || BG_InAnimRange(NPCS.NPC->s.legsAnim, BOTH_PAIN1, BOTH_PAIN18))
	{
		return qtrue;
	}

	//Get our movement direction
#if 1
	if (NPC_GetMoveDirectionAltRoute(dir, &distance, tryStraight) == qfalse)
#else
	if (NPC_GetMoveDirection(dir, &distance) == qfalse)
#endif
		return qfalse;

	NPCS.NPCInfo->distToGoal = distance;

	//Convert the move to angles
	vectoangles(dir, NPCS.NPCInfo->lastPathAngles);
	if (NPCS.ucmd.buttons & BUTTON_WALKING)
	{
		NPCS.NPC->client->ps.speed = NPCS.NPCInfo->stats.walkSpeed;
	}
	else
	{
		NPCS.NPC->client->ps.speed = NPCS.NPCInfo->stats.runSpeed;
	}

	//FIXME: still getting ping-ponging in certain cases... !!!  Nav/avoidance error?  WTF???!!!
	//If in combat move, then move directly towards our goal
	//(not on the breaker route: a rancor walks his way around the corners facing it, as SP's steering has him)
	if (NPC_CheckCombatMove() && !npc_breaker_route_used)
	{
		//keep current facing
		G_UcmdMoveForDir(NPCS.NPC, &NPCS.ucmd, dir);
	}
	else
	{
		//face our goal
		//FIXME: strafe instead of turn if change in dir is small and temporary
		NPCS.NPCInfo->desiredPitch = 0.0f;
		NPCS.NPCInfo->desiredYaw = AngleNormalize360(NPCS.NPCInfo->lastPathAngles[YAW]);

		//Pitch towards the goal and also update if flying or swimming
		if (NPCS.NPC->client->ps.eFlags2 & EF2_FLYING) //moveType == MT_FLYSWIM )
		{
			NPCS.NPCInfo->desiredPitch = AngleNormalize360(NPCS.NPCInfo->lastPathAngles[PITCH]);

			if (dir[2])
			{
				float scale = dir[2] * distance;
				if (scale > 64)
				{
					scale = 64;
				}
				else if (scale < -64)
				{
					scale = -64;
				}
				NPCS.NPC->client->ps.velocity[2] = scale;
			}
		}

		//Set any final info
		NPCS.ucmd.forwardmove = 127;
	}

#if	AI_TIMERS
	navTime += GetTime(startTime);
#endif//	AI_TIMERS
	return qtrue;
}

/*
-------------------------
void NPC_SlideMoveToGoal( void )

  Now assumes goal is goalEntity, if want to use tempGoal, you set that before calling the func
-------------------------
*/
qboolean NPC_SlideMoveToGoal(void)
{
	const float saveYaw = NPCS.NPC->client->ps.viewangles[YAW];

	NPCS.NPCInfo->combatMove = qtrue;

	const qboolean ret = NPC_MoveToGoal(qtrue);

	NPCS.NPCInfo->desiredYaw = saveYaw;

	return ret;
}

/*
-------------------------
NPC_ApplyRoff
-------------------------
*/

void NPC_ApplyRoff(void)
{
	G_NPCLoopSound(NPCS.NPC);
	BG_PlayerStateToEntityState(&NPCS.NPC->client->ps, &NPCS.NPC->s, qfalse);
	// that call marks the entity as a player's (MP only; SP's has no entity type to set). ClientThink_real puts the
	// type back after it, this did not: an NPC that follows a ROFF went to the clients as a player with its entity
	// number as client number, and every client dropped with "Bad clientNum on player entity" (cairn_dock1: the
	// interrogator droid of the prison cutscene).
	NPCS.NPC->s.eType = ET_NPC;
	// use the precise origin for linking
	trap->LinkEntity((sharedEntity_t*)NPCS.NPC);
}
#endif

qboolean NPC_IsJetpacking(const gentity_t* self)
{
#ifdef SP_GAME
	if (self->s.eFlags & EF_JETPACK_ACTIVE)
	{
#else
	if (self->s.eFlags & EF_JETPACK_ACTIVE || self->s.eFlags & EF_JETPACK_FLAMING || self->s.eFlags & EF3_JETPACK_HOVER)
	{
#endif
		return qtrue;
	}

	return qfalse;
}

qboolean NPC_CheckFallPositionOK(const gentity_t* NPC, vec3_t position)
{
#ifdef SP_GAME
	trace_t tr;
#else
	trace_t tr = { 0 };
#endif
	vec3_t testPos = { 0 }, downPos = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };

	if (NPC_IsJetpacking(NPC))
	{
		return qtrue;
	}

	VectorSet(mins, -8, -8, -1);
	VectorSet(maxs, 8, 8, 1);

	VectorCopy(position, testPos);
	VectorCopy(position, downPos);

	downPos[2] -= 96.0;

	if (NPC->s.groundEntityNum < ENTITYNUM_MAX_NORMAL)
		downPos[2] -= 192.0;

	testPos[2] += 48.0;

#ifdef SP_GAME
	gi.trace(&tr, testPos, mins, maxs, downPos, NPC->s.number, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0), 0);
#else
	trap->Trace(&tr, testPos, mins, maxs, downPos, NPC->s.number, MASK_PLAYERSOLID, 0, 0, 0);
#endif

	if (tr.entityNum != ENTITYNUM_NONE)
	{
		return qtrue;
	}
	if (tr.fraction == 1.0f)
	{
		return qfalse;
	}

	return qtrue;
}

#ifdef SP_GAME
/*
-------------------------
NPC_ObstacleClimb

Obstacle climb (DH 2026-11-12, g_obstacleClimb 1): an NPC who is trying to get somewhere but has stood pressed against
something for OC_STUCK_TIME looks at what is in his way:
- a ledge he can get onto (a plain hop up to OC_HOP_HEIGHT, higher with force jump, by his force jump level) he jumps
  straight up beside it and, once his feet are over the top, on over the edge (straight up first, so he never touches
  the wall on the way up and the wall grab / rebound never starts);
- a wall too high, a ledge with no room or no floor on top, or a class that can't jump (droids, beasts, ATST...,
  SCF_NO_ACROBATICS): he steps round it to the side that is open, or backs off a little for the steering to try again.
People in the way are left to the normal avoidance, he only climbs toward where he is going (not a sideways strafe in a
fight), and never in a cutscene, in the air, swimming, on a ladder, flying or while busy with a knockdown or roll.
Called once a think, just before the ucmd goes to ClientThink.
-------------------------
*/
cvar_t* g_obstacleClimb;
extern bool in_camera;

constexpr float OC_STEP = 18.0f; // pmove step height: anything lower he walks up
constexpr float OC_STUCK_SPEED = 60.0f; // a moving NPC slower than this is pressed against something
constexpr int OC_STUCK_TIME = 600; // ms pressed against it before he does something about it
constexpr float OC_HOP_HEIGHT = 46.0f; // highest ledge a plain jump gets onto (31 up + a step)
constexpr float OC_PROBE_DIST = 24.0f; // how far ahead he looks for what blocks him
constexpr float OC_PUSH_SPEED = 200.0f; // speed over the edge once his feet are above it
constexpr int OC_CLIMB_TIMEOUT = 1800;
#else
/*
-------------------------
NPC_ObstacleClimb

Obstacle climb (DH 2026-11-12, g_obstacleClimb 1): an NPC who is trying to get somewhere but has stood pressed against
something for OC_STUCK_TIME looks at what is in his way:
- a ledge he can get onto (a plain hop up to OC_HOP_HEIGHT, higher with force jump, by his force jump level) he jumps
  straight up beside it and, once his feet are over the top, on over the edge (straight up first, so he never touches
  the wall on the way up and the wall grab / rebound never starts);
- a wall too high, a ledge with no room or no floor on top, or a class that can't jump (droids, beasts, ATST...,
  SCF_NO_ACROBATICS): he steps round it to the side that is open, or backs off a little for the steering to try again.
People in the way are left to the normal avoidance, he only climbs toward where he is going (not a sideways strafe in a
fight), and never in the air, swimming, on a ladder, flying or while busy with a knockdown or roll.
Called once a think, just before the NPCS.ucmd goes to ClientThink.
-------------------------
*/

#define OC_STEP 18.0f // pmove step height: anything lower he walks up
#define OC_STUCK_SPEED 60.0f // a moving NPC slower than this is pressed against something
#define OC_STUCK_TIME 600 // ms pressed against it before he does something about it
#define OC_HOP_HEIGHT 46.0f // highest ledge a plain jump gets onto (31 up + a step)
#define OC_PROBE_DIST 24.0f // how far ahead he looks for what blocks him
#define OC_PUSH_SPEED 200.0f // speed over the edge once his feet are above it
#define OC_CLIMB_TIMEOUT 1800
#endif

enum
{
	OC_NONE,
	OC_CLIMB,
	OC_SIDESTEP,
	OC_BACKOFF
};

#ifdef SP_GAME
enum
{
	OC_PROBE_CLEAR,
	// nothing solid ahead
	OC_PROBE_PERSON,
	// someone in the way
	OC_PROBE_WALL,
	// something he can't get onto
	OC_PROBE_LEDGE // a ledge he can get onto
};

struct obstacleClimb_t
{
#else
// OC_PROBE_* results: g_local.h

typedef struct
{
#endif
	int lastSeen;
	int stuckSince;
	int mode;
	int modeStart;
	int modeEnd;
	int nextTry;
	int climbFails; // climbs in a row that didn't get him up
	int roundTries; // side steps / back offs in a row
	int lastEnd;
	vec3_t dir;
	float topZ;
	qboolean pushed;
#ifdef SP_GAME
};
#else
} obstacleClimb_t;
#endif

static obstacleClimb_t oc_state[MAX_GENTITIES];

static qboolean OC_ClassCanJump(const gentity_t* ent)
{
#ifndef SP_GAME
	if (BG_AnimSetCantJump(ent->localAnimIndex))
	{
		return qfalse; // no jump anim on this skeleton (as pmove)
	}
#endif
	switch (ent->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_FISH:
	case CLASS_FLIER2:
	case CLASS_GLIDER:
	case CLASS_GONK:
	case CLASS_RANCOR:
	case CLASS_SAND_CREATURE:
	case CLASS_INTERROGATOR:
	case CLASS_LIZARD:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_GALAKMECH:
	case CLASS_MINEMONSTER:
	case CLASS_MOUSE:
	case CLASS_MURJJ:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SWAMP:
	case CLASS_VEHICLE:
	case CLASS_SBD:
	case CLASS_BATTLEDROID:
	case CLASS_DROIDEKA:
	case CLASS_OBJECT:
#ifndef SP_GAME
	case CLASS_PROJECTION:
#endif
		return qfalse;
	default:
		return qtrue;
	}
}

// highest ledge (feet to top) he can get onto
static float OC_MaxClimb(const gentity_t* ent)
{
	if (!OC_ClassCanJump(ent) || !ent->NPC || (ent->NPC->scriptFlags & SCF_NO_ACROBATICS) != 0)
	{
		return 0.0f;
	}
	if ((ent->client->ps.SHR_forcePowersKnown & (1 << FP_LEVITATION)) == 0)
	{
		return OC_HOP_HEIGHT;
	}
	// force jump heights (96 / 192 / 384) + a step, less a margin
	const int level = ent->client->ps.SHR_forcePowerLevel[FP_LEVITATION];
	if (level >= 3)
	{
		return 392.0f;
	}
	if (level == 2)
	{
		return 200.0f;
	}
	if (level == 1)
	{
		return 104.0f;
	}
	return OC_HOP_HEIGHT;
}

static void OC_Trace(trace_t* tr, const gentity_t* ent, const vec3_t start, const vec3_t mins, const vec3_t maxs,
	const vec3_t end, const int mask)
{
	SHR_Trace(tr, start, mins, maxs, end, ent->s.number, mask);
}

// is there ground within dist below pos (so a side step or back off doesn't walk him off a cliff)?
#ifdef SP_GAME
static qboolean OC_GroundBelow(const gentity_t* ent, const vec3_t pos, const float dist)
{
	trace_t tr;
#else
qboolean OC_GroundBelow(const gentity_t* ent, const vec3_t pos, const float dist)
{
	trace_t tr = { 0 };
#endif
	vec3_t end = { 0 };
	VectorCopy(pos, end);
	end[2] -= dist;
	OC_Trace(&tr, ent, pos, ent->SHR_mins, ent->SHR_maxs, end, ent->clipmask | CONTENTS_BOTCLIP);
	return !tr.startsolid && !tr.allsolid && tr.fraction < 1.0f ? qtrue : qfalse;
}

// what blocks him in dir; for a ledge he can get onto (no higher than max_climb) *top_z is its top (feet height)
#ifdef SP_GAME
static int OC_Probe(const gentity_t* ent, const vec3_t dir, const float max_climb, float* top_z)
{
	trace_t tr;
#else
int OC_Probe(const gentity_t* ent, const vec3_t dir, const float max_climb, float* top_z)
{
	trace_t tr = { 0 };
#endif
	vec3_t mins = { 0 }, start = { 0 }, end = { 0 };
	const float* org = ent->SHR_currentOrigin;
	const int mask = ent->clipmask | CONTENTS_BOTCLIP; // a do-not-enter brush is a wall too
	const float feet = org[2] + ent->SHR_mins[2];

	// something above step height right in front of him?
	VectorCopy(ent->SHR_mins, mins);
	mins[2] += OC_STEP + 1.0f;
	if (mins[2] >= ent->SHR_maxs[2])
	{
		mins[2] = ent->SHR_maxs[2] - 1.0f;
	}
	VectorMA(org, OC_PROBE_DIST, dir, end);
	OC_Trace(&tr, ent, org, mins, ent->SHR_maxs, end, mask);
	if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
	{
		return OC_PROBE_CLEAR;
	}
	if (tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD && g_entities[tr.entityNum].client)
	{
		return OC_PROBE_PERSON;
	}
	if (max_climb <= OC_STEP)
	{
		return OC_PROBE_WALL;
	}
	const float wall_dist = tr.fraction * OC_PROBE_DIST;

	// how high can he rise where he stands?
	VectorCopy(org, end);
	end[2] += max_climb + 4.0f;
	OC_Trace(&tr, ent, org, ent->SHR_mins, ent->SHR_maxs, end, mask);
	if (tr.startsolid || tr.allsolid)
	{
		return OC_PROBE_WALL;
	}
	const float rise = tr.endpos[2] - org[2];

	// lowest height from which he can move across onto a floor on top
	for (int h = 32; h <= (int)(rise); h += 24)
	{
		VectorCopy(org, start);
		start[2] += (float)(h);
		VectorMA(start, wall_dist + ent->SHR_maxs[0] + 8.0f, dir, end);
		OC_Trace(&tr, ent, start, ent->SHR_mins, ent->SHR_maxs, end, mask);
		if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
		{
			continue; // the wall goes higher still
		}
		VectorCopy(end, start);
		end[2] = org[2] + OC_STEP;
		OC_Trace(&tr, ent, start, ent->SHR_mins, ent->SHR_maxs, end, mask);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f || tr.plane.normal[2] < 0.7f)
		{
			return OC_PROBE_WALL; // nothing to stand on up there (a rail with a drop behind it), or too steep
		}
		*top_z = tr.endpos[2] + ent->SHR_mins[2];
		const float dz = *top_z - feet;
		return dz > OC_STEP && dz <= max_climb ? OC_PROBE_LEDGE : OC_PROBE_WALL;
	}
	return OC_PROBE_WALL;
}

// an open side (left or right of dir, either first) he can step to, without a drop
#ifdef SP_GAME
static qboolean OC_FindSideStep(const gentity_t* ent, const vec3_t dir, vec3_t out)
{
	trace_t tr;
#else
qboolean OC_FindSideStep(const gentity_t* ent, const vec3_t dir, vec3_t out)
{
	trace_t tr = { 0 };
#endif
	vec3_t mins = { 0 }, side = { 0 }, end = { 0 }, start = { 0 };
	const float* org = ent->SHR_currentOrigin;
	const int mask = ent->clipmask | CONTENTS_BOTCLIP;
	const float first = Q_irand(0, 1) ? 1.0f : -1.0f;

	VectorCopy(ent->SHR_mins, mins);
	mins[2] += OC_STEP + 1.0f;
	if (mins[2] >= ent->SHR_maxs[2])
	{
		mins[2] = ent->SHR_maxs[2] - 1.0f;
	}
	for (int i = 0; i < 2; i++)
	{
		const float s = i ? -first : first;
		VectorSet(side, -dir[1] * s, dir[0] * s, 0.0f);
		VectorMA(org, 64.0f, side, end);
		OC_Trace(&tr, ent, org, mins, ent->SHR_maxs, end, mask);
		if (tr.startsolid || tr.allsolid || tr.fraction < 0.5f)
		{
			continue;
		}
		VectorCopy(tr.endpos, start);
		if (!OC_GroundBelow(ent, start, 48.0f))
		{
			continue;
		}
		VectorMA(start, 48.0f, dir, end);
		OC_Trace(&tr, ent, start, mins, ent->SHR_maxs, end, mask);
		if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
		{
			continue;
		}
		VectorCopy(side, out);
		return qtrue;
	}
	return qfalse;
}

static void OC_EndMode(obstacleClimb_t* oc)
{
	oc->mode = OC_NONE;
	oc->stuckSince = 0;
	oc->lastEnd = level.time;
	oc->nextTry = level.time + 300;
}

// which way he is trying to go (flat); qfalse if he isn't trying to go anywhere
static qboolean OC_WantDir(vec3_t out)
{
#ifdef SP_GAME
	const playerState_t* ps = &NPC->client->ps;

	if (ps->speed > 0.0f && (ucmd.forwardmove || ucmd.rightmove)
		&& (ps->moveDir[0] != 0.0f || ps->moveDir[1] != 0.0f))
	{
#else
	const playerState_t* ps = &NPCS.NPC->client->ps;

	if (ps->speed > 0.0f && (NPCS.ucmd.forwardmove || NPCS.ucmd.rightmove)
		&& (ps->moveDir[0] != 0.0f || ps->moveDir[1] != 0.0f))
	{
#endif
		VectorSet(out, ps->moveDir[0], ps->moveDir[1], 0.0f);
	}
#ifdef SP_GAME
	else if (ucmd.forwardmove || ucmd.rightmove)
	{
		vec3_t forward = {}, right = {};
		AngleVectors(NPC->currentAngles, forward, right, nullptr);
		VectorScale(forward, ucmd.forwardmove, out);
		VectorMA(out, ucmd.rightmove, right, out);
		out[2] = 0.0f;
	}
	else if (NPCInfo->aiFlags & NPCAI_BLOCKED && NPCInfo->blockedDebounceTime
		&& level.time - NPCInfo->blockedDebounceTime > OC_STUCK_TIME)
	{
		VectorSubtract(NPCInfo->blockedTargetPosition, NPC->currentOrigin, out); // the steering gave up against it
#else
	else if (NPCS.ucmd.forwardmove || NPCS.ucmd.rightmove)
	{
		vec3_t forward = { 0 }, right = { 0 };
		AngleVectors(NPCS.NPC->r.currentAngles, forward, right, NULL);
		VectorScale(forward, NPCS.ucmd.forwardmove, out);
		VectorMA(out, NPCS.ucmd.rightmove, right, out);
#endif
		out[2] = 0.0f;
	}
	else
	{
		return qfalse;
	}
	return VectorNormalize(out) > 0.1f ? qtrue : qfalse;
}

#ifdef SP_GAME
void NPC_ObstacleClimb()
{
	if (!g_obstacleClimb || !g_obstacleClimb->integer || !NPC || !NPC->client || !NPCInfo)
	{
		return;
	}
	obstacleClimb_t* oc = &oc_state[NPC->s.number];
#else
void NPC_ObstacleClimb(void)
{
	if (!g_obstacleClimb.integer || !NPCS.NPC || !NPCS.NPC->client || !NPCS.NPCInfo)
	{
		return;
	}
	obstacleClimb_t* oc = &oc_state[NPCS.NPC->s.number];
#endif
	if (!oc->lastSeen || level.time < oc->lastSeen || level.time - oc->lastSeen > 1000)
	{
		memset(oc, 0, sizeof(*oc)); // new NPC in this slot, or a new level / load
	}
	oc->lastSeen = level.time;

#ifdef SP_GAME
	playerState_t* ps = &NPC->client->ps;
#else
	playerState_t* ps = &NPCS.NPC->client->ps;
#endif
	const qboolean on_ground = ps->groundEntityNum != ENTITYNUM_NONE ? qtrue : qfalse;

#ifdef SP_GAME
	if (in_camera || NPC->health <= 0 || ps->pm_type != PM_NORMAL
		|| NPC->waterlevel >= 2 || NPC->watertype & CONTENTS_LADDER
		|| NPC->client->moveType == MT_FLYSWIM || NPCInfo->scriptFlags & SCF_NAV_CAN_FLY || NPC_IsJetpacking(NPC)
		|| NPC->s.m_iVehicleNum || NPC->s.eFlags & (EF_LOCKED_TO_WEAPON | EF_HELD_BY_RANCOR | EF_HELD_BY_WAMPA |
			EF_HELD_BY_SAND_CREATURE)
		|| PM_InKnockDown(ps) || PM_InRoll(ps)
		|| NPCInfo->jumpTime || NPCInfo->jumpBackupTime > level.time) // his own jump code is busy
	{
#else
	if (NPCS.NPC->health <= 0 || ps->pm_type != PM_NORMAL
		|| NPCS.NPC->waterlevel >= 2 || NPCS.NPC->watertype & CONTENTS_LADDER
		|| ps->eFlags2 & (EF2_FLYING | EF2_HELD_BY_MONSTER) || NPCS.NPCInfo->scriptFlags & SCF_NAV_CAN_FLY
		|| NPC_IsJetpacking(NPCS.NPC) || NPCS.NPC->s.m_iVehicleNum || ps->emplacedIndex
		|| PM_InKnockDown(ps) || BG_InRoll(ps, ps->legsAnim)
		|| NPCS.NPCInfo->jumpTime || NPCS.NPCInfo->jumpBackupTime > level.time) // his own jump code is busy
	{
#endif
		oc->mode = OC_NONE;
		oc->stuckSince = 0;
		return;
	}

#ifdef SP_GAME
	const float feet = NPC->currentOrigin[2] + NPC->mins[2];
#else
	const float feet = NPCS.NPC->r.currentOrigin[2] + NPCS.NPC->r.mins[2];
#endif

	switch (oc->mode)
	{
	case OC_CLIMB:
		if (level.time - oc->modeStart > OC_CLIMB_TIMEOUT || (on_ground && level.time - oc->modeStart > 250))
		{
			oc->climbFails = feet < oc->topZ - 4.0f ? oc->climbFails + 1 : 0; // up there, or back down where he started
			OC_EndMode(oc);
			return;
		}
		if (!oc->pushed)
		{
			if (feet >= oc->topZ + 1.0f)
			{
				// feet over the top: on over the edge
				ps->velocity[0] = oc->dir[0] * OC_PUSH_SPEED;
				ps->velocity[1] = oc->dir[1] * OC_PUSH_SPEED;
				oc->pushed = qtrue;
			}
			else
			{
				// still rising: straight up, no steering into the wall
#ifdef SP_GAME
				ucmd.forwardmove = 0;
				ucmd.rightmove = 0;
				ucmd.upmove = 0;
#else
				NPCS.ucmd.forwardmove = 0;
				NPCS.ucmd.rightmove = 0;
				NPCS.ucmd.upmove = 0;
#endif
				VectorClear(ps->moveDir);
				ps->velocity[0] = 0.0f;
				ps->velocity[1] = 0.0f;
				return;
			}
		}
		{
			vec3_t dir = { 0 };
			VectorCopy(oc->dir, dir);
#ifdef SP_GAME
			G_UcmdMoveForDir(NPC, &ucmd, dir);
			ucmd.upmove = 0;
#else
			G_UcmdMoveForDir(NPCS.NPC, &NPCS.ucmd, dir);
			NPCS.ucmd.upmove = 0;
#endif
		}
		return;

	case OC_SIDESTEP:
	case OC_BACKOFF:
		if (level.time >= oc->modeEnd)
		{
			OC_EndMode(oc);
			return;
		}
		{
			vec3_t dir = { 0 };
			VectorCopy(oc->dir, dir);
#ifdef SP_GAME
			G_UcmdMoveForDir(NPC, &ucmd, dir);
			ucmd.upmove = 0;
			if (ps->speed < static_cast<float>(NPCInfo->stats.walkSpeed))
			{
				ps->speed = static_cast<float>(NPCInfo->stats.walkSpeed);
#else
			G_UcmdMoveForDir(NPCS.NPC, &NPCS.ucmd, dir);
			NPCS.ucmd.upmove = 0;
			if (ps->speed < (float)NPCS.NPCInfo->stats.walkSpeed)
			{
				ps->speed = (float)NPCS.NPCInfo->stats.walkSpeed;
#endif
			}
		}
		return;

	default:
		break;
	}

	// pressed against something?
	vec3_t want = { 0 };
	const float hspeed = sqrtf(ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1]);
	if (!on_ground || hspeed >= OC_STUCK_SPEED || !OC_WantDir(want))
	{
		oc->stuckSince = 0;
		if (level.time - oc->lastEnd > 4000)
		{
			oc->climbFails = 0; // he has been moving freely a while
			oc->roundTries = 0;
		}
		return;
	}
	if (!oc->stuckSince)
	{
		oc->stuckSince = level.time;
	}
	if (level.time - oc->stuckSince < OC_STUCK_TIME || level.time < oc->nextTry)
	{
		return;
	}
	oc->stuckSince = 0;
	oc->nextTry = level.time + 500;

	// climb only toward where he is going, and not after two climbs that didn't get him up
#ifdef SP_GAME
	float max_climb = oc->climbFails < 2 ? OC_MaxClimb(NPC) : 0.0f;
	if (max_climb > 0.0f && NPCInfo->goalEntity && NPCInfo->goalEntity != NPC)
	{
		vec3_t to_goal = {};
		VectorSubtract(NPCInfo->goalEntity->currentOrigin, NPC->currentOrigin, to_goal);
#else
	float max_climb = oc->climbFails < 2 ? OC_MaxClimb(NPCS.NPC) : 0.0f;
	if (max_climb > 0.0f && NPCS.NPCInfo->goalEntity && NPCS.NPCInfo->goalEntity != NPCS.NPC)
	{
		vec3_t to_goal = { 0 };
		VectorSubtract(NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPC->r.currentOrigin, to_goal);
#endif
		to_goal[2] = 0.0f;
		if (VectorNormalize(to_goal) > 1.0f && DotProduct(to_goal, want) < 0.3f)
		{
			max_climb = 0.0f;
		}
	}

	float top_z = 0.0f;
#ifdef SP_GAME
	const int probe = OC_Probe(NPC, want, max_climb, &top_z);
#else
	const int probe = OC_Probe(NPCS.NPC, want, max_climb, &top_z);
#endif
	if (probe == OC_PROBE_CLEAR || probe == OC_PROBE_PERSON)
	{
		return;
	}
	if (probe == OC_PROBE_LEDGE && ps->gravity > 0)
	{
		// jump straight up, high enough for his feet to clear the top
		const float apex = top_z + 12.0f - feet;
		ps->velocity[0] = 0.0f;
		ps->velocity[1] = 0.0f;
		ps->velocity[2] = sqrtf(2.0f * (float)(ps->gravity) * apex);
#ifdef SP_GAME
		ps->forceJumpZStart = NPC->currentOrigin[2];
#else
		ps->fd.forceJumpZStart = NPCS.NPC->r.currentOrigin[2];
#endif
		ps->pm_flags |= PMF_JUMPING;
		if (top_z - feet > OC_HOP_HEIGHT)
		{
			ps->SHR_forcePowersActive |= 1 << FP_LEVITATION;
			NPC_JumpAnimation();
#ifdef SP_GAME
			G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/jump.wav");
		}
		else
		{
			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_JUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			G_AddEvent(NPC, EV_JUMP, 0);
		}
		ucmd.forwardmove = 0;
		ucmd.rightmove = 0;
		ucmd.upmove = 0;
#else
			G_SoundOnEnt(NPCS.NPC, CHAN_BODY, "sound/weapons/force/jump.wav");
		}
		else
		{
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_JUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			G_AddEvent(NPCS.NPC, EV_JUMP, 0);
		}
		NPCS.ucmd.forwardmove = 0;
		NPCS.ucmd.rightmove = 0;
		NPCS.ucmd.upmove = 0;
#endif
		VectorClear(ps->moveDir);
		VectorCopy(want, oc->dir);
		oc->topZ = top_z;
		oc->pushed = qfalse;
		oc->mode = OC_CLIMB;
		oc->modeStart = level.time;
		return;
	}

	// can't get over it: round it, or back off for the steering to try again
	vec3_t side = { 0 };
#ifdef SP_GAME
	if (OC_FindSideStep(NPC, want, side))
	{
#else
	if (OC_FindSideStep(NPCS.NPC, want, side))
	{
#endif
		VectorCopy(side, oc->dir);
		oc->mode = OC_SIDESTEP;
		oc->modeStart = level.time;
		oc->modeEnd = level.time + Q_irand(500, 800);
	}
	else
	{
		vec3_t back = { 0 };
#ifdef SP_GAME
		VectorMA(NPC->currentOrigin, -32.0f, want, back);
		if (OC_GroundBelow(NPC, back, 48.0f))
		{
#else
		VectorMA(NPCS.NPC->r.currentOrigin, -32.0f, want, back);
		if (OC_GroundBelow(NPCS.NPC, back, 48.0f))
		{
#endif
			VectorScale(want, -1.0f, oc->dir);
			oc->mode = OC_BACKOFF;
			oc->modeStart = level.time;
			oc->modeEnd = level.time + 400;
		}
	}
	if (++oc->roundTries >= 5)
	{
		// he keeps ending up against it: leave it to his normal navigation for a while
		oc->nextTry = level.time + 5000;
		oc->roundTries = 0;
		oc->climbFails = 0;
	}
}
