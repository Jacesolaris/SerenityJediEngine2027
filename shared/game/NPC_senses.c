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

// NPC_senses for both games. SP's version is built on C++ classes that the MP game rewrote in C, so this file
// still holds both complete versions; was code/game/NPC_senses.cpp and codemp/game/NPC_senses.c.

#include "game/g_npcshared.h"

#ifdef SP_GAME

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/serenityjediengine-20											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

//NPC_senses.cpp

#include "game/b_local.h"
#include "cgame/cg_local.h"
#include "game/g_navigator.h"
#ifdef _DEBUG
#include <float.h>
#endif
#include "game/surfaceflags.h"

extern int eventClearTime;
#else // MP game

//NPC_senses.cpp

#include "game/b_local.h"

extern int eventClearTime;
#endif
/*
qboolean G_ClearLineOfSight(const vec3_t point1, const vec3_t point2, int ignore, int clipmask)

returns true if can see from point 1 to 2, even through glass (1 pane)- doesn't work with portals
*/
qboolean G_ClearLineOfSight(const vec3_t point1, const vec3_t point2, const int ignore, const int clipmask)
{
	trace_t tr = { qfalse };

	SHR_Trace(&tr, point1, NULL, NULL, point2, ignore, clipmask);
	if (tr.fraction == 1.0)
	{
		return qtrue;
	}

	const gentity_t* hit = &g_entities[tr.entityNum];
	if (EntIsGlass(hit))
	{
		vec3_t newpoint1 = { 0 };
		VectorCopy(tr.endpos, newpoint1);
		SHR_Trace(&tr, newpoint1, NULL, NULL, point2, hit->s.number, clipmask);

		if (tr.fraction == 1.0)
		{
			return qtrue;
		}
	}

	return qfalse;
}

/*
CanSee
determine if NPC can see an entity

This is a straight line trace check.  This function does not look at PVS or FOV,
or take any AI related factors (for example, the NPC's reaction time) into account

FIXME do we need fat and thin version of this?
*/
qboolean CanSee(const gentity_t* ent)
{
	trace_t tr = { qfalse };
	vec3_t eyes = { 0 };
	vec3_t spot = { 0 };

	CalcEntitySpot(NPCS.NPC, SPOT_HEAD_LEAN, eyes);

	CalcEntitySpot(ent, SPOT_ORIGIN, spot);
	SHR_Trace(&tr, eyes, NULL, NULL, spot, NPCS.NPC->s.number, MASK_OPAQUE);
	ShotThroughGlass(&tr, ent, spot, MASK_OPAQUE);
	if (tr.fraction == 1.0)
	{
		return qtrue;
	}

	CalcEntitySpot(ent, SPOT_HEAD, spot);
	SHR_Trace(&tr, eyes, NULL, NULL, spot, NPCS.NPC->s.number, MASK_OPAQUE);
	ShotThroughGlass(&tr, ent, spot, MASK_OPAQUE);
	if (tr.fraction == 1.0)
	{
		return qtrue;
	}

	CalcEntitySpot(ent, SPOT_LEGS, spot);
	SHR_Trace(&tr, eyes, NULL, NULL, spot, NPCS.NPC->s.number, MASK_OPAQUE);
	ShotThroughGlass(&tr, ent, spot, MASK_OPAQUE);
	if (tr.fraction == 1.0)
	{
		return qtrue;
	}

	return qfalse;
}
#ifdef SP_GAME

qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, const float thresh_hold = 0.0f)
{
	vec3_t dir = { 0 }, forward = { 0 }, angles = { 0 };

	VectorSubtract(spot, from, dir);
	dir[2] = 0;
	VectorNormalize(dir);

	VectorCopy(from_angles, angles);
	angles[0] = 0;
	AngleVectors(angles, forward, nullptr, nullptr);

	const float dot = DotProduct(dir, forward);

	return static_cast<qboolean>(dot > thresh_hold);
}

/*
InFOV

IDEA: further off to side of FOV range, higher chance of failing even if technically in FOV,
	keep core of 50% to sides as always succeeding
*/

//Position compares

qboolean InFOV(vec3_t spot, vec3_t from, vec3_t fromAngles, const int hFOV, const int vFOV)
{
	vec3_t deltaVector = { 0 }, angles = { 0 }, deltaAngles{};

	VectorSubtract(spot, from, deltaVector);
	vectoangles(deltaVector, angles);

	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);

	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	return qfalse;
}

//NPC to position

qboolean InFOV(vec3_t origin, const gentity_t* from, const int hFOV, const int vFOV)
{
	vec3_t fromAngles = { 0 }, eyes = { 0 };

	if (from->client)
	{
		VectorCopy(from->client->ps.viewangles, fromAngles);
	}
	else
	{
		VectorCopy(from->s.angles, fromAngles);
	}

	CalcEntitySpot(from, SPOT_HEAD, eyes);

	return InFOV(origin, eyes, fromAngles, hFOV, vFOV);
}

//Entity to entity
qboolean InFOVFromPlayerView(const gentity_t* ent, const int hFOV, const int vFOV)
{
	vec3_t eyes = { 0 };
	vec3_t spot = { 0 };
	vec3_t deltaVector = { 0 };
	vec3_t angles = { 0 }, fromAngles = { 0 };
	vec3_t deltaAngles{};

	if (!player || !player->client)
	{
		return qfalse;
	}
	if (cg.time)
	{
		VectorCopy(cg.refdefViewAngles, fromAngles);
	}
	else
	{
		VectorCopy(player->client->ps.viewangles, fromAngles);
	}

	if (cg.time)
	{
		VectorCopy(cg.refdef.vieworg, eyes);
	}
	else
	{
		CalcEntitySpot(player, SPOT_HEAD_LEAN, eyes);
	}

	CalcEntitySpot(ent, SPOT_ORIGIN, spot);
	VectorSubtract(spot, eyes, deltaVector);

	vectoangles(deltaVector, angles);
	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);
	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	CalcEntitySpot(ent, SPOT_HEAD, spot);
	VectorSubtract(spot, eyes, deltaVector);
	vectoangles(deltaVector, angles);
	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);
	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	CalcEntitySpot(ent, SPOT_LEGS, spot);
	VectorSubtract(spot, eyes, deltaVector);
	vectoangles(deltaVector, angles);
	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);
	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	return qfalse;
}

qboolean InFOV(const gentity_t* ent, const gentity_t* from, const int hFOV, const int vFOV)
{
	vec3_t eyes = { 0 };
	vec3_t spot = { 0 };
	vec3_t deltaVector = { 0 };
	vec3_t angles = { 0 }, fromAngles = { 0 };
	vec3_t deltaAngles{};

	if (from->client)
	{
		if (from->client->NPC_class != CLASS_RANCOR
			&& from->client->NPC_class != CLASS_WAMPA
			&& !VectorCompare(from->client->renderInfo.eyeAngles, vec3_origin))
		{
			//Actual facing of tag_head!
			//NOTE: Stasis aliens may have a problem with this?
			VectorCopy(from->client->renderInfo.eyeAngles, fromAngles);
		}
		else
		{
			VectorCopy(from->client->ps.viewangles, fromAngles);
		}
	}
	else
	{
		VectorCopy(from->s.angles, fromAngles);
	}

	CalcEntitySpot(from, SPOT_HEAD_LEAN, eyes);

	CalcEntitySpot(ent, SPOT_ORIGIN, spot);
	VectorSubtract(spot, eyes, deltaVector);

	vectoangles(deltaVector, angles);
	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);
	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	CalcEntitySpot(ent, SPOT_HEAD, spot);
	VectorSubtract(spot, eyes, deltaVector);
	vectoangles(deltaVector, angles);
	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);
	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	CalcEntitySpot(ent, SPOT_LEGS, spot);
	VectorSubtract(spot, eyes, deltaVector);
	vectoangles(deltaVector, angles);
	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);
	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	return qfalse;
}

qboolean InVisrange(const gentity_t* ent)
{
	//FIXME: make a calculate visibility for ents that takes into account
	//lighting, movement, turning, crouch/stand up, other anims, hide brushes, etc.
	vec3_t eyes = { 0 };
	vec3_t spot = { 0 };
	vec3_t deltaVector = { 0 };
	const float visrange = NPCInfo->stats.visrange * NPCInfo->stats.visrange * 2;

	CalcEntitySpot(NPC, SPOT_HEAD_LEAN, eyes);

	CalcEntitySpot(ent, SPOT_ORIGIN, spot);
	VectorSubtract(spot, eyes, deltaVector);

	if (VectorLengthSquared(deltaVector) > visrange)
	{
		return qfalse;
	}

	return qtrue;
}

// Force Sight level 3 lets an NPC sense enemies through walls; everyone else needs a clear line of sight (DH 2026-10-24)
qboolean NPC_SeesThroughWalls(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
	return (self->client->ps.forcePowersKnown & (1 << FP_SEE)) && self->client->ps.forcePowerLevel[FP_SEE] >= 3
		? qtrue
		: qfalse;
}

/*
NPC_CheckVisibility
*/

#else // MP game

qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, const float thresh_hold)
{
	vec3_t dir = { 0 }, forward = { 0 }, angles = { 0 };

	VectorSubtract(spot, from, dir);
	dir[2] = 0;
	VectorNormalize(dir);

	VectorCopy(from_angles, angles);
	angles[0] = 0;
	AngleVectors(angles, forward, NULL, NULL);

	const float dot = DotProduct(dir, forward);

	return dot > thresh_hold;
}

/*
InFOV

IDEA: further off to side of FOV range, higher chance of failing even if technically in FOV,
	keep core of 50% to sides as always succeeding
*/

//Position compares

qboolean InFOV3(vec3_t spot, vec3_t from, vec3_t fromAngles, const int hFOV, const int vFOV)
{
	vec3_t deltaVector = { 0 }, angles = { 0 }, deltaAngles = { 0 };

	VectorSubtract(spot, from, deltaVector);
	vectoangles(deltaVector, angles);

	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);

	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	return qfalse;
}

//NPC to position

qboolean InFOV2(vec3_t origin, const gentity_t* from, const int hFOV, const int vFOV)
{
	vec3_t fromAngles = { 0 }, eyes = { 0 };

	if (from->client)
	{
		VectorCopy(from->client->ps.viewangles, fromAngles);
	}
	else
	{
		VectorCopy(from->s.angles, fromAngles);
	}

	CalcEntitySpot(from, SPOT_HEAD, eyes);

	return InFOV3(origin, eyes, fromAngles, hFOV, vFOV);
}

//Entity to entity

qboolean InFOV(const gentity_t* ent, const gentity_t* from, const int hFOV, const int vFOV)
{
	vec3_t eyes = { 0 };
	vec3_t spot = { 0 };
	vec3_t deltaVector = { 0 };
	vec3_t angles = { 0 }, fromAngles = { 0 };
	vec3_t deltaAngles = { 0 };

	if (from->client)
	{
		if (!VectorCompare(from->client->renderInfo.eyeAngles, vec3_origin))
		{
			//Actual facing of tag_head!
			VectorCopy(from->client->renderInfo.eyeAngles, fromAngles);
		}
		else
		{
			VectorCopy(from->client->ps.viewangles, fromAngles);
		}
	}
	else
	{
		VectorCopy(from->s.angles, fromAngles);
	}

	CalcEntitySpot(from, SPOT_HEAD_LEAN, eyes);

	CalcEntitySpot(ent, SPOT_ORIGIN, spot);
	VectorSubtract(spot, eyes, deltaVector);

	vectoangles(deltaVector, angles);
	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);
	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	CalcEntitySpot(ent, SPOT_HEAD, spot);
	VectorSubtract(spot, eyes, deltaVector);
	vectoangles(deltaVector, angles);
	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);
	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	CalcEntitySpot(ent, SPOT_LEGS, spot);
	VectorSubtract(spot, eyes, deltaVector);
	vectoangles(deltaVector, angles);
	deltaAngles[PITCH] = AngleDelta(fromAngles[PITCH], angles[PITCH]);
	deltaAngles[YAW] = AngleDelta(fromAngles[YAW], angles[YAW]);
	if (fabs(deltaAngles[PITCH]) <= vFOV && fabs(deltaAngles[YAW]) <= hFOV)
	{
		return qtrue;
	}

	return qfalse;
}

qboolean InVisrange(const gentity_t* ent)
{
	//FIXME: make a calculate visibility for ents that takes into account
	//lighting, movement, turning, crouch/stand up, other anims, hide brushes, etc.
	vec3_t eyes = { 0 };
	vec3_t spot = { 0 };
	vec3_t deltaVector = { 0 };
	const float visrange = NPCS.NPCInfo->stats.visrange * NPCS.NPCInfo->stats.visrange * 2;

	CalcEntitySpot(NPCS.NPC, SPOT_HEAD_LEAN, eyes);

	CalcEntitySpot(ent, SPOT_ORIGIN, spot);
	VectorSubtract(spot, eyes, deltaVector);

	if (VectorLengthSquared(deltaVector) > visrange)
	{
		return qfalse;
	}

	return qtrue;
}

// Force Sight level 3 lets an NPC sense enemies through walls; everyone else needs a clear line of sight (DH 2026-10-24)
qboolean NPC_SeesThroughWalls(const gentity_t* self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
	return (self->client->ps.fd.forcePowersKnown & (1 << FP_SEE)) && self->client->ps.fd.forcePowerLevel[FP_SEE] >= FORCE_LEVEL_3
		? qtrue
		: qfalse;
}

/*
NPC_CheckVisibility
*/

#endif
visibility_t NPC_CheckVisibility(const gentity_t* ent, const int flags)
{
	// flags should never be 0
	if (!flags)
	{
		return VIS_NOT;
	}

	// check PVS
	if (flags & CHECK_PVS)
	{
		if (!SHR_inPVS(ent->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin))
		{
			return VIS_NOT;
		}
	}
	if (!(flags & (CHECK_360 | CHECK_FOV | CHECK_SHOOT)))
	{
		return VIS_PVS;
	}

	// check within visrange
	if (flags & CHECK_VISRANGE)
	{
		if (!InVisrange(ent))
		{
			return VIS_PVS;
		}
	}

	// check 360 degree visibility
	//Meaning has to be a direct line of site
	if (flags & CHECK_360)
	{
		if (!NPC_SeesThroughWalls(NPCS.NPC) && !CanSee(ent))
		{
			return VIS_PVS;
		}
	}
	if (!(flags & (CHECK_FOV | CHECK_SHOOT)))
	{
		return VIS_360;
	}

	// check FOV
	if (flags & CHECK_FOV)
	{
		if (!InFOV(ent, NPCS.NPC, NPCS.NPCInfo->stats.hfov, NPCS.NPCInfo->stats.vfov))
		{
			return VIS_360;
		}
	}

	if (!(flags & CHECK_SHOOT))
	{
		return VIS_FOV;
	}

	// check shootability
	if (flags & CHECK_SHOOT)
	{
		if (!CanShoot(ent, NPCS.NPC))
		{
			return VIS_FOV;
		}
	}

	return VIS_SHOOT;
}

// ---------------------------------------------------------------------------------------------
// A saber ally that follows a player (BS_FOLLOW_LEADER) (2026-12-21). While he has an enemy he does not follow
// (NPC_BSFollowLeader_AttackEnemy: BS_HUNT_AND_KILL), and a saber user has no distance limit: he took enemies through
// walls (Force Sight 3) or the player's far ones, stood still for up to 5 s for each of them (allyJediDelay) and then
// ran there, or stayed swinging at a ray shield they stood behind, while the player went on alone. So he
//  - only takes an enemy near the player or himself, whom he sees or who is close by (NPC_FollowerMayFight)
//  - goes on following while he still leaves the enemy to the player (NPC_FollowerHoldsBack)
//  - lets go of an enemy who is out of that range or whom he can't get at, and of one with whom nothing happens
//    while the player goes on (he stood before unarmed console droids for a long time) (NPC_FollowerGivesUp)
//  - leaves enemies alone whom a script still keeps hidden
// The player's order to attack somebody (use button) counts at any range as long as he gets somewhere with it
// (NPC_FollowerOrdered). And when he can't get to the player (a door shut between them) he fights whom he sees, as
// before (NPC_FollowerThink).
// Not for an enemy a script locked him on, an ally order (another behaviour state) or an ally with a gun.
// ---------------------------------------------------------------------------------------------
#define FOLLOWER_REACH	256.0f	// an enemy this close to him is always his business
#define FOLLOWER_NEAR	512.0f	// this close to him or to the player: he need not see him
#define FOLLOWER_LEASH	1024.0f	// farther than this from the player: not his business
#define FOLLOWER_SKIP	60000	// ms he leaves an enemy alone whom he could not get at
#define FOLLOWER_ORDER	30000	// ms the player's order counts

typedef struct followerFight_s
{
	int enemy; // entity number the values below are for
	int thinkTime; // last NPC_FollowerGivesUp
	int seenTime; // last time he saw him
	int closerTime; // last time he had a free way to him, got closer or hurt him
	int movedTime; // last time he got anywhere
	int effectTime; // last time he hurt him or came nearer
	int enemyHealth;
	float closest;
	float effectDist;
	vec3_t spot;
	int blocker; // brush entity he could not get past (a ray shield), 0 = none
	int blockerTime; // when that was
	int skipEnemy; // enemy he could not get at: only again with a free way to him, until skipTime
	int skipTime;
	int ordered; // enemy the player sent him after, until orderedTime
	int orderedTime;
	int followThink; // last NPC_FollowerThink
	int followTime; // last time he got on while following, or was near the player
	vec3_t followSpot;
} followerFight_t;

static followerFight_t follower_fights[MAX_GENTITIES];
extern qboolean G_ControlledByPlayer(const gentity_t* self);

static qboolean NPC_FollowsPlayer(void)
{
	const gentity_t* self = NPCS.NPC;
	const gentity_t* leader = self->client ? self->client->leader : NULL;

	if (!leader || !leader->client || leader->health <= 0 || self->client->ps.weapon != WP_SABER
		|| NPCS.NPCInfo->behaviorState != BS_FOLLOW_LEADER)
	{
		return qfalse;
	}
	if (self->SHR_svFlags & SVF_LOCKEDENEMY)
	{
		return qfalse; // a script's enemy
	}
#ifndef SP_GAME
	if (NPCS.NPCInfo->aiFlags2 & NPCAI2_LOCKEDENEMY)
	{
		return qfalse;
	}
#endif
	return leader->s.number < MAX_CLIENTS || G_ControlledByPlayer(leader) ? qtrue : qfalse;
}

// What stands between him and that enemy: an entity number (ENTITYNUM_WORLD = the map), ENTITYNUM_NONE = nothing.
// People don't count: with the player in between it is still the ray shield behind him that he can't get past.
static int NPC_FollowerWayBlockedBy(const gentity_t* enemy)
{
	const gentity_t* self = NPCS.NPC;
	trace_t tr = { qfalse };
	vec3_t mins = { 0 };

	VectorCopy(self->SHR_mins, mins);
	mins[2] += 18.0f; // a step is no obstacle
	SHR_Trace(&tr, self->SHR_currentOrigin, mins, self->SHR_maxs, enemy->SHR_currentOrigin, self->s.number,
		self->clipmask & ~CONTENTS_BODY);
	if (tr.startsolid || tr.fraction >= 1.0f || tr.entityNum == enemy->s.number)
	{
		return ENTITYNUM_NONE;
	}
	return tr.entityNum;
}

// (the times are checked both ways: level.time starts again on a new map)
static qboolean NPC_FollowerHasOrder(const followerFight_t* fight, const gentity_t* enemy)
{
	return fight->ordered == enemy->s.number && fight->orderedTime > level.time
		&& fight->orderedTime - level.time <= FOLLOWER_ORDER ? qtrue : qfalse;
}

// The player is far off and he can't get to him
static qboolean NPC_FollowerLeftBehind(const followerFight_t* fight)
{
	return level.time - fight->followTime > 3000 ? qtrue : qfalse;
}

// Once per think while he follows
void NPC_FollowerThink(void)
{
	const gentity_t* self = NPCS.NPC;

	if (!NPC_FollowsPlayer())
	{
		return;
	}
	followerFight_t* fight = &follower_fights[self->s.number];

	if (level.time < fight->followThink || level.time - fight->followThink > 500 // a new map; back from a fight
		|| Distance(self->SHR_currentOrigin, fight->followSpot) > 96.0f
		|| Distance(self->SHR_currentOrigin, self->client->leader->SHR_currentOrigin) <= FOLLOWER_NEAR)
	{
		fight->followTime = level.time;
		VectorCopy(self->SHR_currentOrigin, fight->followSpot);
	}
	fight->followThink = level.time;
}

void NPC_FollowerOrdered(const gentity_t* ally, const gentity_t* enemy)
{
	followerFight_t* fight = &follower_fights[ally->s.number];

	memset(fight, 0, sizeof * fight); // he tries again, also what he gave up before
	fight->enemy = ENTITYNUM_NONE;
	fight->followTime = level.time;
	fight->ordered = enemy->s.number;
	fight->orderedTime = level.time + FOLLOWER_ORDER;
}

qboolean NPC_FollowerMayFight(const gentity_t* enemy)
{
	if (!enemy || !enemy->client || !NPC_FollowsPlayer())
	{
		return qtrue;
	}
	if (enemy->s.eFlags & EF_NODRAW)
	{
		return qfalse; // a script keeps him hidden until his scene
	}
	const followerFight_t* fight = &follower_fights[NPCS.NPC->s.number];
	const float dist = Distance(enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin);
	const float leader_dist = Distance(enemy->SHR_currentOrigin, NPCS.NPC->client->leader->SHR_currentOrigin);
	const qboolean ordered = NPC_FollowerHasOrder(fight, enemy);
	const qboolean behind = NPC_FollowerLeftBehind(fight);
	const qboolean blocker = fight->blocker && level.time >= fight->blockerTime ? qtrue : qfalse;
	const qboolean skip = enemy->s.number == fight->skipEnemy && fight->skipTime > level.time
		&& fight->skipTime - level.time <= FOLLOWER_SKIP ? qtrue : qfalse;

	if ((dist > FOLLOWER_REACH || skip) && leader_dist > FOLLOWER_LEASH && !ordered && !behind)
	{
		return qfalse;
	}
	if (blocker || skip)
	{
		const int way = NPC_FollowerWayBlockedBy(enemy);

		if (way != ENTITYNUM_NONE && (skip || way == fight->blocker))
		{
			return qfalse; // he was there already
		}
	}
	if (ordered)
	{
		return qtrue;
	}
	return dist <= FOLLOWER_NEAR || leader_dist <= FOLLOWER_NEAR || CanSee(enemy) ? qtrue : qfalse;
}

qboolean NPC_FollowerHoldsBack(void)
{
	if (!NPCS.NPC->enemy || TIMER_Done(NPCS.NPC, "allyJediDelay") || !NPC_FollowsPlayer())
	{
		return qfalse;
	}
	if (NPCS.NPC->painDebounceTime > level.time || NPCS.NPC->client->ps.saberBlocked != BLOCKED_NONE
		|| Distance(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin) <= FOLLOWER_REACH)
	{
		// the enemy is upon him: no more waiting
		TIMER_Set(NPCS.NPC, "allyJediDelay", -level.time);
		return qfalse;
	}
	return qtrue;
}

// Once per think while he is after an enemy
qboolean NPC_FollowerGivesUp(void)
{
	const gentity_t* self = NPCS.NPC;
	const gentity_t* enemy = self->enemy;

	if (!enemy || !enemy->client || !NPC_FollowsPlayer())
	{
		return qfalse;
	}
	if (enemy->s.eFlags & EF_NODRAW)
	{
		return qtrue;
	}
	followerFight_t* fight = &follower_fights[self->s.number];
	const float dist = Distance(enemy->SHR_currentOrigin, self->SHR_currentOrigin);
	const float leader_dist = Distance(enemy->SHR_currentOrigin, self->client->leader->SHR_currentOrigin);
	const int way = NPC_FollowerWayBlockedBy(enemy);

	if (fight->enemy != enemy->s.number || level.time < fight->thinkTime || level.time - fight->thinkTime > 1000)
	{
		if (leader_dist > FOLLOWER_LEASH && NPC_FollowerLeftBehind(fight))
		{
			fight->ordered = enemy->s.number; // this one he may finish
			fight->orderedTime = level.time + FOLLOWER_ORDER;
		}
		// a new one, or he was not after him for a while
		fight->enemy = enemy->s.number;
		fight->seenTime = fight->closerTime = fight->movedTime = fight->effectTime = level.time;
		fight->effectDist = dist;
		fight->enemyHealth = enemy->health;
		fight->closest = dist;
		VectorCopy(self->SHR_currentOrigin, fight->spot);
	}
	fight->thinkTime = level.time;
	if (enemy->health < fight->enemyHealth || dist < fight->effectDist - 32.0f)
	{
		fight->effectTime = level.time;
		fight->effectDist = dist;
	}
	if (CanSee(enemy))
	{
		fight->seenTime = level.time;
	}
	if (way == ENTITYNUM_NONE || dist < fight->closest - 32.0f || enemy->health < fight->enemyHealth)
	{
		fight->closerTime = level.time;
		fight->closest = dist;
	}
	fight->enemyHealth = enemy->health;
	const qboolean ordered = NPC_FollowerHasOrder(fight, enemy);
	if (Distance(self->SHR_currentOrigin, fight->spot) > 96.0f)
	{
		fight->movedTime = level.time;
		VectorCopy(self->SHR_currentOrigin, fight->spot);
	}

	if (self->client->ps.saberInFlight || self->client->ps.saberLockTime > level.time
		|| self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse; // not in the middle of that
	}
	if (dist > FOLLOWER_REACH && leader_dist > FOLLOWER_LEASH + 256.0f && !ordered)
	{
		return qtrue; // the player has left him behind
	}
	if (level.time - fight->effectTime > (ordered ? 8000 : 4000) && leader_dist > FOLLOWER_LEASH)
	{
		// the player goes on alone and nothing comes of this one
		fight->ordered = ENTITYNUM_NONE;
		fight->skipEnemy = enemy->s.number;
		fight->skipTime = level.time + FOLLOWER_SKIP;
		return qtrue;
	}
	if (level.time - fight->seenTime > 3000 && dist > FOLLOWER_NEAR && leader_dist > FOLLOWER_NEAR && !ordered)
	{
		return qtrue;
	}
	// no free way and not getting closer: 3 s at an obstacle he can't get past, 8 s if he is on his way around
	if (level.time - fight->closerTime > (way < ENTITYNUM_WORLD || level.time - fight->movedTime > 2000 ? 3000 : 8000))
	{
		if (way < ENTITYNUM_WORLD)
		{
			fight->blocker = way;
			fight->blockerTime = level.time;
		}
		fight->skipEnemy = enemy->s.number;
		fight->skipTime = level.time + FOLLOWER_SKIP;
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME

/*
-------------------------
NPC_CheckSoundEvents
-------------------------
*/
static int G_CheckSoundEvents(gentity_t* self, float max_hear_dist, const int ignoreAlert, const qboolean mustHaveOwner,
	const int minAlertLevel, const qboolean onGroundOnly)
{
	int best_event = -1;
	int best_alert = -1;
	int best_time = -1;

	max_hear_dist *= max_hear_dist;

	for (int i = 0; i < level.numAlertEvents; i++)
	{
		//are we purposely ignoring this alert?
		if (level.alertEvents[i].ID == ignoreAlert)
			continue;
		//We're only concerned about sounds
		if (level.alertEvents[i].type != AET_SOUND)
			continue;
		//must be at least this noticable
		if (level.alertEvents[i].level < minAlertLevel)
			continue;
		//must have an owner?
		if (mustHaveOwner && !level.alertEvents[i].owner)
			continue;
		//must be on the ground?
		if (onGroundOnly && !level.alertEvents[i].onGround)
			continue;

		//Must be within range
		const float dist = DistanceSquared(level.alertEvents[i].position, self->currentOrigin);

		//can't hear it
		if (dist > max_hear_dist)
			continue;

		if (self->client && self->client->NPC_class != CLASS_SAND_CREATURE)
		{
			//sand creatures hear all in within their earshot, regardless of quietness and alert sound radius!
			const float radius = level.alertEvents[i].radius * level.alertEvents[i].radius;
			if (dist > radius)
				continue;

			if (level.alertEvents[i].addLight)
			{
				//a quiet sound, must have LOS to hear it
				if (G_ClearLOS(self, level.alertEvents[i].position) == qfalse)
				{
					//no LOS, didn't hear it
					continue;
				}
			}
		}

		//See if this one takes precedence over the previous one
		if (level.alertEvents[i].level >= best_alert //higher alert level
			|| level.alertEvents[i].level == best_alert && level.alertEvents[i].timestamp >= best_time)
			//same alert level, but this one is newer
		{
			//NOTE: equal is better because it's later in the array
			best_event = i;
			best_alert = level.alertEvents[i].level;
			best_time = level.alertEvents[i].timestamp;
		}
	}

	return best_event;
}

static float G_GetLightLevel(vec3_t pos, vec3_t from_dir)
{
	vec3_t ambient = { 0 }, directed = { 0 }, lightDir = { 0 };

	cgi_R_GetLighting(pos, ambient, directed, lightDir);

	const float light_level = VectorLength(ambient) + VectorLength(directed) * DotProduct(lightDir, from_dir);

	return light_level;
}

/*
-------------------------
NPC_CheckSightEvents
-------------------------
*/
static int G_CheckSightEvents(gentity_t* self, const int hFOV, const int vFOV, float max_see_dist,
	const int ignoreAlert,
	const qboolean mustHaveOwner, const int minAlertLevel)
{
	int best_event = -1;
	int best_alert = -1;
	int best_time = -1;

	max_see_dist *= max_see_dist;
	for (int i = 0; i < level.numAlertEvents; i++)
	{
		//are we purposely ignoring this alert?
		if (level.alertEvents[i].ID == ignoreAlert)
			continue;
		//We're only concerned about sounds
		if (level.alertEvents[i].type != AET_SIGHT)
			continue;
		//must be at least this noticable
		if (level.alertEvents[i].level < minAlertLevel)
			continue;
		//must have an owner?
		if (mustHaveOwner && !level.alertEvents[i].owner)
			continue;

		//Must be within range
		const float dist = DistanceSquared(level.alertEvents[i].position, self->currentOrigin);

		//can't see it
		if (dist > max_see_dist)
			continue;

		const float radius = level.alertEvents[i].radius * level.alertEvents[i].radius;
		if (dist > radius)
			continue;

		//Must be visible
		if (InFOV(level.alertEvents[i].position, self, hFOV, vFOV) == qfalse)
			continue;

		if (G_ClearLOS(self, level.alertEvents[i].position) == qfalse)
			continue;

		//FIXME: possibly have the light level at this point affect the
		//			visibility/alert level of this event?  Would also
		//			need to take into account how bright the event
		//			itself is.  A lightsaber would stand out more
		//			in the dark... maybe pass in a light level that
		//			is added to the actual light level at this position?

		//See if this one takes precedence over the previous one
		if (level.alertEvents[i].level >= best_alert //higher alert level
			|| level.alertEvents[i].level == best_alert && level.alertEvents[i].timestamp >= best_time)
			//same alert level, but this one is newer
		{
			//NOTE: equal is better because it's later in the array
			best_event = i;
			best_alert = level.alertEvents[i].level;
			best_time = level.alertEvents[i].timestamp;
		}
	}

	return best_event;
}

static qboolean G_RememberAlertEvent(gentity_t* self, const int alertIndex)
{
	if (!self || !self->NPC)
	{
		//not a valid ent
		return qfalse;
	}

	if (alertIndex == -1)
	{
		//not a valid event
		return qfalse;
	}

	// Get The Event Struct
	//----------------------
	const alertEvent_t& at = level.alertEvents[alertIndex];

	if (at.ID == self->NPC->lastAlertID)
	{
		//already know this one
		return qfalse;
	}

	if (at.owner == self)
	{
		//don't care about events that I made
		return qfalse;
	}

	self->NPC->lastAlertID = at.ID;

	// Now, If It Is Dangerous Enough, We Want To Register This With The Pathfinding System
	//--------------------------------------------------------------------------------------
	const bool is_dangerous = at.level >= AEL_DANGER;
	const bool is_from_npc = at.owner && at.owner->client;
	const bool is_from_enemy = is_from_npc && at.owner->client->playerTeam != self->client->playerTeam;

	if (is_dangerous && (!is_from_npc || is_from_enemy))
	{
		NAV::RegisterDangerSense(self, alertIndex);
	}

	return qtrue;
}

/*
-------------------------
NPC_CheckAlertEvents

	NOTE: Should all NPCs create alertEvents too so they can detect each other?
-------------------------
*/

int G_CheckAlertEvents(gentity_t* self, const qboolean checkSight, const qboolean checkSound, const float maxSeeDist,
	const float maxHearDist,
	const int ignoreAlert, const qboolean mustHaveOwner, const int minAlertLevel,
	const qboolean onGroundOnly)
{
	if (g_entities[0].health <= 0)
	{
		//player is dead
		return -1;
	}

	int best_sound_event = -1;
	int best_sound_alert = -1;
	int best_sight_alert = -1;

	if (checkSound)
	{
		//get sound event
		best_sound_event = G_CheckSoundEvents(self, maxHearDist, ignoreAlert, mustHaveOwner, minAlertLevel,
			onGroundOnly);
		//get sound event alert level
		if (best_sound_event >= 0)
		{
			best_sound_alert = level.alertEvents[best_sound_event].level;
		}
	}

	if (checkSight)
	{
		int best_sight_event = 0;
		//get sight event
		if (self->NPC)
		{
			best_sight_event = G_CheckSightEvents(self, self->NPC->stats.hfov, self->NPC->stats.vfov, maxSeeDist,
				ignoreAlert, mustHaveOwner, minAlertLevel);
		}
		else
		{
			best_sight_event = G_CheckSightEvents(self, 80, 80, maxSeeDist, ignoreAlert, mustHaveOwner, minAlertLevel);
			//FIXME: look at cg_view to get more accurate numbers?
		}
		//get sight event alert level
		if (best_sight_event >= 0)
		{
			best_sight_alert = level.alertEvents[best_sight_event].level;
		}

		//return the one that has a higher alert (or sound if equal)
		//FIXME:	This doesn't take the distance of the event into account

		if (best_sight_event >= 0 && best_sight_alert > best_sound_alert)
		{
			//valid best sight event, more important than the sound event
			//get the light level of the alert event for this checker
			vec3_t eyePoint = { 0 }, sightDir = { 0 };
			//get eye point
			CalcEntitySpot(self, SPOT_HEAD_LEAN, eyePoint);
			VectorSubtract(level.alertEvents[best_sight_event].position, eyePoint, sightDir);
			level.alertEvents[best_sight_event].light = level.alertEvents[best_sight_event].addLight + G_GetLightLevel(
				level.alertEvents[best_sight_event].position, sightDir);
			//return the sight event
			if (G_RememberAlertEvent(self, best_sight_event))
			{
				return best_sight_event;
			}
		}
	}
	//return the sound event
	if (G_RememberAlertEvent(self, best_sound_event))
	{
		return best_sound_event;
	}
	//no event or no new event
	return -1;
}

int NPC_CheckAlertEvents(const qboolean checkSight, const qboolean checkSound, const int ignoreAlert,
	const qboolean mustHaveOwner,
	const int minAlertLevel, const qboolean onGroundOnly)
{
	return G_CheckAlertEvents(NPC, checkSight, checkSound, NPCInfo->stats.visrange, NPCInfo->stats.earshot, ignoreAlert,
		mustHaveOwner, minAlertLevel, onGroundOnly);
}

extern void WP_ForcePowerStop(gentity_t* self, forcePowers_t force_power);

#else // MP game

/*
-------------------------
NPC_CheckSoundEvents
-------------------------
*/
static int G_CheckSoundEvents(gentity_t* self, float maxHearDist, const int ignoreAlert, const qboolean mustHaveOwner,
	const int minAlertLevel)
{
	int bestEvent = -1;
	int bestAlert = -1;
	int bestTime = -1;

	maxHearDist *= maxHearDist;

	for (int i = 0; i < level.numAlertEvents; i++)
	{
		//are we purposely ignoring this alert? (JA:R fix: compare the alert ID, as SP does)
		if (level.alertEvents[i].ID == ignoreAlert)
			continue;
		//We're only concerned about sounds
		if (level.alertEvents[i].type != AET_SOUND)
			continue;
		//must be at least this noticable
		if (level.alertEvents[i].level < minAlertLevel)
			continue;
		//must have an owner?
		if (mustHaveOwner && !level.alertEvents[i].owner)
			continue;
		//Must be within range
		const float dist = DistanceSquared(level.alertEvents[i].position, self->r.currentOrigin);

		//can't hear it
		if (dist > maxHearDist)
			continue;

		const float radius = level.alertEvents[i].radius * level.alertEvents[i].radius;
		if (dist > radius)
			continue;

		if (level.alertEvents[i].addLight)
		{
			//a quiet sound, must have LOS to hear it
			if (G_ClearLOS5(self, level.alertEvents[i].position) == qfalse)
			{
				//no LOS, didn't hear it
				continue;
			}
		}

		//See if this one takes precedence over the previous one
		if (level.alertEvents[i].level >= bestAlert //higher alert level
			|| level.alertEvents[i].level == bestAlert && level.alertEvents[i].timestamp >= bestTime)
			//same alert level, but this one is newer
		{
			//NOTE: equal is better because it's later in the array
			bestEvent = i;
			bestAlert = level.alertEvents[i].level;
			bestTime = level.alertEvents[i].timestamp;
		}
	}

	return bestEvent;
}

static float G_GetLightLevel(vec3_t pos, vec3_t from_dir)
{
	//rwwFIXMEFIXME: ...this is evil. We can possibly read from the server BSP data, or load the lightmap along
	//with collision data and whatnot, but is it worth it?
	const float lightLevel = 255;

	return lightLevel;
}

/*
-------------------------
NPC_CheckSightEvents
-------------------------
*/
static int G_CheckSightEvents(gentity_t* self, const int hFOV, const int vFOV, float max_see_dist,
	const int ignoreAlert,
	const qboolean mustHaveOwner, const int minAlertLevel)
{
	int bestEvent = -1;
	int bestAlert = -1;
	int bestTime = -1;

	max_see_dist *= max_see_dist;
	for (int i = 0; i < level.numAlertEvents; i++)
	{
		//are we purposely ignoring this alert? (JA:R fix: compare the alert ID, as SP does)
		if (level.alertEvents[i].ID == ignoreAlert)
			continue;
		//We're only concerned about sounds
		if (level.alertEvents[i].type != AET_SIGHT)
			continue;
		//must be at least this noticable
		if (level.alertEvents[i].level < minAlertLevel)
			continue;
		//must have an owner?
		if (mustHaveOwner && !level.alertEvents[i].owner)
			continue;

		//Must be within range
		const float dist = DistanceSquared(level.alertEvents[i].position, self->r.currentOrigin);

		//can't see it
		if (dist > max_see_dist)
			continue;

		const float radius = level.alertEvents[i].radius * level.alertEvents[i].radius;
		if (dist > radius)
			continue;

		//Must be visible
		if (InFOV2(level.alertEvents[i].position, self, hFOV, vFOV) == qfalse)
			continue;

		if (G_ClearLOS5(self, level.alertEvents[i].position) == qfalse)
			continue;

		//FIXME: possibly have the light level at this point affect the
		//			visibility/alert level of this event?  Would also
		//			need to take into account how bright the event
		//			itself is.  A lightsaber would stand out more
		//			in the dark... maybe pass in a light level that
		//			is added to the actual light level at this position?

		//See if this one takes precedence over the previous one
		if (level.alertEvents[i].level >= bestAlert //higher alert level
			|| level.alertEvents[i].level == bestAlert && level.alertEvents[i].timestamp >= bestTime)
			//same alert level, but this one is newer
		{
			//NOTE: equal is better because it's later in the array
			bestEvent = i;
			bestAlert = level.alertEvents[i].level;
			bestTime = level.alertEvents[i].timestamp;
		}
	}

	return bestEvent;
}

/*
-------------------------
NPC_CheckAlertEvents

	NOTE: Should all NPCs create alertEvents too so they can detect each other?
-------------------------
*/

// ============================================================================
// G_CheckAlertEvents
//
// Returns the best alert event (sight or sound) based on alert level.
// Modernized to remove invalid NULL check (fixing MSVC C6397), add safety,
// and preserve behaviour exactly.
// ============================================================================
int G_CheckAlertEvents(gentity_t* self,
	qboolean checkSight,
	qboolean checkSound,
	const float maxSeeDist,
	const float maxHearDist,
	const int ignoreAlert,
	const qboolean mustHaveOwner,
	const int minAlertLevel)
{
	int bestSightEvent = -1;
	int bestSoundAlert = -1;
	int bestSightAlert = -1;

	// JA:R fix: MP used to return -1 here whenever client 0 was dead, so in co-op every
	// NPC ignored all alerts until the host respawned. SP keeps its own player check.

	// ----------------------------------------------------------------------
	// Sound event
	// ----------------------------------------------------------------------
	const int bestSoundEvent = checkSound
		? G_CheckSoundEvents(self, maxHearDist, ignoreAlert, mustHaveOwner, minAlertLevel)
		: -1;

	if (bestSoundEvent >= 0)
	{
		bestSoundAlert = level.alertEvents[bestSoundEvent].level;
	}

	// ----------------------------------------------------------------------
	// Sight event
	// ----------------------------------------------------------------------
	if (!checkSight)
	{
		bestSightEvent = -1;
	}
	else if (self->NPC != NULL)
	{
		bestSightEvent = G_CheckSightEvents(self,
			self->NPC->stats.hfov,
			self->NPC->stats.vfov,
			maxSeeDist,
			ignoreAlert,
			mustHaveOwner,
			minAlertLevel);
	}
	else
	{
		bestSightEvent = G_CheckSightEvents(self,
			80,
			80,
			maxSeeDist,
			ignoreAlert,
			mustHaveOwner,
			minAlertLevel);
	}

	if (bestSightEvent >= 0)
	{
		bestSightAlert = level.alertEvents[bestSightEvent].level;
	}

	// ----------------------------------------------------------------------
	// Choose sight event if its alert level is higher
	// ----------------------------------------------------------------------
	if (bestSightEvent >= 0 && bestSightAlert > bestSoundAlert)
	{
		vec3_t eyePoint = { 0 };
		vec3_t sightDir = { 0 };

		CalcEntitySpot(self, SPOT_HEAD_LEAN, eyePoint);
		VectorSubtract(level.alertEvents[bestSightEvent].position, eyePoint, sightDir);

		level.alertEvents[bestSightEvent].light =
			level.alertEvents[bestSightEvent].addLight +
			G_GetLightLevel(level.alertEvents[bestSightEvent].position, sightDir);

		return bestSightEvent;
	}

	// ----------------------------------------------------------------------
	// Otherwise return sound event
	// ----------------------------------------------------------------------
	return bestSoundEvent;
}

int NPC_CheckAlertEvents(const qboolean checkSight, const qboolean checkSound, const int ignoreAlert,
	const qboolean mustHaveOwner,
	const int minAlertLevel)
{
	return G_CheckAlertEvents(NPCS.NPC, checkSight, checkSound, NPCS.NPCInfo->stats.visrange,
		NPCS.NPCInfo->stats.earshot, ignoreAlert, mustHaveOwner, minAlertLevel);
}

#endif
qboolean G_CheckForDanger(const gentity_t* self, const int alert_event)
{
	//FIXME: more bStates need to call this?
	if (alert_event == -1)
	{
		return qfalse;
	}

	if (level.alertEvents[alert_event].level >= AEL_DANGER)
	{
		//run away!
		if (!level.alertEvents[alert_event].owner || !level.alertEvents[alert_event].owner->client || level.alertEvents[
			alert_event].owner != self && level.alertEvents[alert_event].owner->client->playerTeam != self->client->
				playerTeam)
		{
			if (self->NPC)
			{
				if (self->NPC->scriptFlags & SCF_DONT_FLEE)
				{
					//can't flee
					return qfalse;
				}
				if (level.alertEvents[alert_event].level >= AEL_DANGER_GREAT || self->s.weapon == WP_NONE || self->s.
					weapon == WP_MELEE)
				{
					//flee for a longer period of time
					NPC_StartFlee(level.alertEvents[alert_event].owner, level.alertEvents[alert_event].position,
						level.alertEvents[alert_event].level, 3000, 6000);
				}
				else if (!Q_irand(0, 10)) //FIXME: base on rank?  aggression?
				{
					//just normal danger and I have a weapon, so just a 25% chance of fleeing only for a few seconds
					//FIXME: used to just find a better combat point, need that functionality back
					NPC_StartFlee(level.alertEvents[alert_event].owner, level.alertEvents[alert_event].position,
						level.alertEvents[alert_event].level, 1000, 3000);
				}
				else
				{
					//didn't flee
					TIMER_Set(NPCS.NPC, "duck", 2000); // something dangerous going on...
					return qfalse;
				}
				return qtrue;
			}
			return qtrue;
		}
	}
	return qfalse;
}

qboolean NPC_CheckForDanger(const int alert_event)
{
	//FIXME: more bStates need to call this?
	return G_CheckForDanger(NPCS.NPC, alert_event);
}
#ifdef SP_GAME

/*
-------------------------
AddSoundEvent
-------------------------
*/
qboolean RemoveOldestAlert();

#else // MP game

/*
-------------------------
AddSoundEvent
-------------------------
*/
qboolean RemoveOldestAlert(void);

#endif
void AddSoundEvent(gentity_t* owner, vec3_t position, const float radius,
	const alertEventLevel_e alertLevel,
	const qboolean needLOS, const qboolean onGround)
{
	if (level.numAlertEvents >= MAX_ALERT_EVENTS)
	{
		if (!RemoveOldestAlert())
		{
			return;
		}
	}

	// SAFETY CLAMP: guarantee index is valid for MSVC analyzer
	if (level.numAlertEvents >= MAX_ALERT_EVENTS)
	{
		level.numAlertEvents = MAX_ALERT_EVENTS - 1;
	}

	if (owner == NULL && alertLevel < AEL_DANGER)
	{
		return;
	}

	if (owner && owner->client && owner->client->NPC_class == CLASS_SAND_CREATURE)
	{
		return;
	}

#ifdef _DEBUG
	assert(!Q_isnan(position[0]) && !Q_isnan(position[1]) && !Q_isnan(position[2]));
#endif

	VectorCopy(position, level.alertEvents[level.numAlertEvents].position);

	level.alertEvents[level.numAlertEvents].radius = radius;
	level.alertEvents[level.numAlertEvents].level = alertLevel;
	level.alertEvents[level.numAlertEvents].type = AET_SOUND;
	level.alertEvents[level.numAlertEvents].owner = owner;
	level.alertEvents[level.numAlertEvents].addLight = needLOS ? 1 : 0;
	level.alertEvents[level.numAlertEvents].onGround = onGround;
	level.alertEvents[level.numAlertEvents].ID = ++level.curAlertID;
	level.alertEvents[level.numAlertEvents].timestamp = level.time;

	level.numAlertEvents++;
}

/*
-------------------------
AddSightEvent
-------------------------
*/

void AddSightEvent(gentity_t* owner, vec3_t position, const float radius,
	const alertEventLevel_e alertLevel, const float addLight)
{
	// If full, try to remove oldest
	if (level.numAlertEvents >= MAX_ALERT_EVENTS)
	{
		if (!RemoveOldestAlert())
		{
			return;
		}
	}

	// SAFETY CLAMP: guarantee index is valid for MSVC analyzer
	if (level.numAlertEvents >= MAX_ALERT_EVENTS)
	{
		level.numAlertEvents = MAX_ALERT_EVENTS - 1;
	}

	if (owner == NULL && alertLevel < AEL_DANGER)
	{
		return;
	}

#ifdef _DEBUG
	assert(!Q_isnan(position[0]) && !Q_isnan(position[1]) && !Q_isnan(position[2]));
#endif

	VectorCopy(position, level.alertEvents[level.numAlertEvents].position);

	level.alertEvents[level.numAlertEvents].radius = radius;
	level.alertEvents[level.numAlertEvents].level = alertLevel;
	level.alertEvents[level.numAlertEvents].type = AET_SIGHT;
	level.alertEvents[level.numAlertEvents].owner = owner;
	level.alertEvents[level.numAlertEvents].addLight = addLight;
	level.alertEvents[level.numAlertEvents].ID = ++level.curAlertID; // IDs start at 1, like sound alerts
	level.alertEvents[level.numAlertEvents].timestamp = level.time;

	level.numAlertEvents++;
}

/*
-------------------------
ClearPlayerAlertEvents
-------------------------
*/

/*
-------------------------
G_ForgetAlertOwner

JA:R fix: drop alerts owned by an entity that is being freed, so an NPC never
reacts to whatever reuses that slot next.
-------------------------
*/
void G_ForgetAlertOwner(const gentity_t* owner)
{
	int kept = 0;

	for (int i = 0; i < level.numAlertEvents; i++)
	{
		if (level.alertEvents[i].owner == owner)
			continue;
		if (kept != i)
			level.alertEvents[kept] = level.alertEvents[i];
		kept++;
	}
	if (kept < level.numAlertEvents)
	{
		memset(&level.alertEvents[kept], 0, sizeof(alertEvent_t) * ((size_t)level.numAlertEvents - kept));
	}
	level.numAlertEvents = kept;
}

void ClearPlayerAlertEvents(void)
{
	// JA:R fix: compact in one pass. The old loop shifted the array down but still
	// advanced i, so the alert after each expired one was skipped that frame.
	int kept = 0;

	for (int i = 0; i < level.numAlertEvents; i++)
	{
		//see if the event is old enough to delete
		if (level.alertEvents[i].timestamp && level.alertEvents[i].timestamp + ALERT_CLEAR_TIME < level.time)
			continue;
		if (kept != i)
			level.alertEvents[kept] = level.alertEvents[i];
		kept++;
	}
	if (kept < level.numAlertEvents)
	{
		memset(&level.alertEvents[kept], 0, sizeof(alertEvent_t) * ((size_t)level.numAlertEvents - kept));
	}
	level.numAlertEvents = kept;
	//make sure this never drops below zero... if it does, something very very bad happened
	assert(level.numAlertEvents >= 0);

	if (eventClearTime < level.time)
	{
		//this is just a 200ms debouncer so things that generate constant alerts (like corpses and missiles) add an alert every 200 ms
		eventClearTime = level.time + ALERT_CLEAR_TIME;
	}
}

qboolean RemoveOldestAlert(void)
{
	int oldestEvent = -1, oldestTime = Q3_INFINITE;
	//loop through them all (max 32)
	for (int i = 0; i < level.numAlertEvents; i++)
	{
		//see if the event is old enough to delete
		if (level.alertEvents[i].timestamp < oldestTime)
		{
			oldestEvent = i;
			oldestTime = level.alertEvents[i].timestamp;
		}
	}
	if (oldestEvent != -1)
	{
		//drop the count
		level.numAlertEvents--;
		//shift the rest down
		if (level.numAlertEvents > 0)
		{
			//still have more in the array
			if (oldestEvent + 1 < MAX_ALERT_EVENTS)
			{
				memmove(&level.alertEvents[oldestEvent], &level.alertEvents[oldestEvent + 1],
					sizeof(alertEvent_t) * (MAX_ALERT_EVENTS - (oldestEvent + 1)));
			}
		}
		else
		{
			//just clear this one... or should we clear the whole array?
			memset(&level.alertEvents[oldestEvent], 0, sizeof(alertEvent_t));
		}
	}
	//make sure this never drops below zero... if it does, something very very bad happened
	assert(level.numAlertEvents >= 0);
	//return true is have room for one now
	return (qboolean)(level.numAlertEvents < MAX_ALERT_EVENTS);
}
#ifdef SP_GAME

/*
-------------------------
G_ClearLOS
-------------------------
*/

// ======================================================
// Position → Position (HEAVY VERSION — MUST NOT INLINE)
// ======================================================
__declspec(noinline)
qboolean G_ClearLOS(gentity_t* self, const vec3_t start, const vec3_t end)
{
	trace_t tr = { qfalse };
	int traceCount = 0;

	gi.trace(&tr, start, NULL, NULL, end, ENTITYNUM_NONE,
		CONTENTS_OPAQUE, (EG2_Collision)0, 0);

	while (tr.fraction < 1.0f && traceCount < 3)
	{
		if (tr.entityNum < ENTITYNUM_WORLD)
		{
			// FIX: remove meaningless &g_entities[...] != NULL check
			if (g_entities[tr.entityNum].svFlags & SVF_GLASS_BRUSH)
			{
				gi.trace(&tr, tr.endpos, NULL, NULL, end, tr.entityNum,
					MASK_OPAQUE, (EG2_Collision)0, 0);

				traceCount++;
				continue;
			}
		}

		return qfalse;
	}

	return (tr.fraction == 1.0f) ? qtrue : qfalse;
}

// ======================================================
// Entity → Position
// ======================================================
qboolean G_ClearLOS(gentity_t* self, const gentity_t* ent, const vec3_t end)
{
	vec3_t eyes = { 0 };
	CalcEntitySpot(ent, SPOT_HEAD_LEAN, eyes);
	return G_ClearLOS(self, eyes, end);
}

// ======================================================
// Position → Entity
// ======================================================
qboolean G_ClearLOS(gentity_t* self, const vec3_t start, const gentity_t* ent)
{
	vec3_t spot = { 0 };

	// Chest
	CalcEntitySpot(ent, SPOT_ORIGIN, spot);
	if (G_ClearLOS(self, start, spot))
		return qtrue;

	// Head
	CalcEntitySpot(ent, SPOT_HEAD_LEAN, spot);
	if (G_ClearLOS(self, start, spot))
		return qtrue;

	return qfalse;
}

// ======================================================
// NPC Eyes → Entity
// ======================================================
qboolean G_ClearLOS(gentity_t* self, const gentity_t* ent)
{
	vec3_t eyes = { 0 };
	CalcEntitySpot(self, SPOT_HEAD_LEAN, eyes);
	return G_ClearLOS(self, eyes, ent);
}

// ======================================================
// NPC Eyes → Position
// ======================================================
qboolean G_ClearLOS(gentity_t* self, const vec3_t end)
{
	vec3_t eyes = { 0 };
	CalcEntitySpot(self, SPOT_HEAD_LEAN, eyes);
	return G_ClearLOS(self, eyes, end);
}

/*
-------------------------
NPC_GetFOVPercentage
-------------------------
*/

#else // MP game

/*
-------------------------
G_ClearLOS
-------------------------
*/

// Position to position
qboolean G_ClearLOS(gentity_t* self, const vec3_t start, const vec3_t end)
{
	trace_t tr = { 0 };
	int traceCount = 0;

	// Initial trace
	trap->Trace(&tr,
		start,
		NULL,
		NULL,
		end,
		ENTITYNUM_NONE,
		CONTENTS_OPAQUE,
		qfalse,
		0,
		0);

	while (tr.fraction < 1.0f && traceCount < 3)
	{
		// Can see through up to 3 panes of glass
		if (tr.entityNum < ENTITYNUM_WORLD)
		{
			// FIX: remove meaningless &g_entities[...] != NULL check
			if (g_entities[tr.entityNum].r.svFlags & SVF_GLASS_BRUSH)
			{
				trap->Trace(&tr,
					tr.endpos,
					NULL,
					NULL,
					end,
					tr.entityNum,
					MASK_OPAQUE,
					qfalse,
					0,
					0);

				traceCount++;
				continue;
			}
		}

		return qfalse;
	}

	return (tr.fraction == 1.0f) ? qtrue : qfalse;
}

//Entity to position
qboolean G_ClearLOS2(gentity_t* self, const gentity_t* ent, const vec3_t end)
{
	vec3_t eyes = { 0 };

	CalcEntitySpot(ent, SPOT_HEAD_LEAN, eyes);

	return G_ClearLOS(self, eyes, end);
}

//Position to entity
qboolean G_ClearLOS3(gentity_t* self, const vec3_t start, const gentity_t* ent)
{
	vec3_t spot = { 0 };

	//Look for the chest first
	CalcEntitySpot(ent, SPOT_ORIGIN, spot);

	if (G_ClearLOS(self, start, spot))
		return qtrue;

	//Look for the head next
	CalcEntitySpot(ent, SPOT_HEAD_LEAN, spot);

	if (G_ClearLOS(self, start, spot))
		return qtrue;

	return qfalse;
}

//NPC's eyes to entity
qboolean G_ClearLOS4(gentity_t* self, gentity_t* ent)
{
	vec3_t eyes = { 0 };

	//Calculate my position
	CalcEntitySpot(self, SPOT_HEAD_LEAN, eyes);

	return G_ClearLOS3(self, eyes, ent);
}

//NPC's eyes to position
qboolean G_ClearLOS5(gentity_t* self, const vec3_t end)
{
	vec3_t eyes = { 0 };

	//Calculate the my position
	CalcEntitySpot(self, SPOT_HEAD_LEAN, eyes);

	return G_ClearLOS(self, eyes, end);
}

/*
-------------------------
NPC_GetFOVPercentage
-------------------------
*/

#endif
float NPC_GetHFOVPercentage(vec3_t spot, vec3_t from, vec3_t facing, const float hFOV)
{
	vec3_t deltaVector = { 0 }, angles = { 0 };

	VectorSubtract(spot, from, deltaVector);

	vectoangles(deltaVector, angles);

	const float delta = fabs(AngleDelta(facing[YAW], angles[YAW]));

	if (delta > hFOV)
		return 0.0f;

	return (hFOV - delta) / hFOV;
}

/*
-------------------------
NPC_GetVFOVPercentage
-------------------------
*/

float NPC_GetVFOVPercentage(vec3_t spot, vec3_t from, vec3_t facing, const float vFOV)
{
	vec3_t deltaVector = { 0 }, angles = { 0 };

	VectorSubtract(spot, from, deltaVector);

	vectoangles(deltaVector, angles);

	const float delta = fabs(AngleDelta(facing[PITCH], angles[PITCH]));

	if (delta > vFOV)
		return 0.0f;

	return (vFOV - delta) / vFOV;
}
#ifdef SP_GAME

constexpr auto MAX_INTEREST_DIST = 256 * 256;
/*
-------------------------
NPC_FindLocalInterestPoint
-------------------------
*/

#else // MP game

#define MAX_INTEREST_DIST	( 256 * 256 )
/*
-------------------------
NPC_FindLocalInterestPoint
-------------------------
*/

#endif
int G_FindLocalInterestPoint(gentity_t* self)
{
	int bestPoint = ENTITYNUM_NONE;
	float bestDist = Q3_INFINITE;
	vec3_t eyes = { 0 };

	CalcEntitySpot(self, SPOT_HEAD_LEAN, eyes);
	for (int i = 0; i < level.numInterestPoints; i++)
	{
		//Don't ignore portals?  If through a portal, need to look at portal!
		if (SHR_inPVS(level.interestPoints[i].origin, eyes))
		{
			vec3_t diffVec = { 0 };
			VectorSubtract(level.interestPoints[i].origin, eyes, diffVec);
			if ((fabs(diffVec[0]) + fabs(diffVec[1])) / 2 < 48 &&
				fabs(diffVec[2]) > (fabs(diffVec[0]) + fabs(diffVec[1])) / 2)
			{
				//Too close to look so far up or down
				continue;
			}
			const float dist = VectorLengthSquared(diffVec);
			//Some priority to more interesting points
			//dist -= ((int)level.interestPoints[i].lookMode * 5) * ((int)level.interestPoints[i].lookMode * 5);
			if (dist < MAX_INTEREST_DIST && dist < bestDist)
			{
				if (G_ClearLineOfSight(eyes, level.interestPoints[i].origin, self->s.number, MASK_OPAQUE))
				{
					bestDist = dist;
					bestPoint = i;
				}
			}
		}
	}
	if (bestPoint != ENTITYNUM_NONE && level.interestPoints[bestPoint].target)
	{
		G_UseTargets2(self, self, level.interestPoints[bestPoint].target);
	}
	return bestPoint;
}

/*QUAKED target_interest (1 0.8 0.5) (-4 -4 -4) (4 4 4)
A point that a squadmate will look at if standing still

target - thing to fire when someone looks at this thing
*/

void SP_target_interest(gentity_t* self)
{
	//FIXME: rename point_interest
	if (level.numInterestPoints >= MAX_INTEREST_POINTS)
	{
		SHR_Printf("ERROR:  Too many interest points, limit is %d\n", MAX_INTEREST_POINTS);
		G_FreeEntity(self);
		return;
	}

	VectorCopy(self->SHR_currentOrigin, level.interestPoints[level.numInterestPoints].origin);

	if (self->target && self->target[0])
	{
		level.interestPoints[level.numInterestPoints].target = G_NewString(self->target);
	}

	level.numInterestPoints++;

	G_FreeEntity(self);
}
#ifndef SP_GAME // MP only

gentity_t* player;

void G_CheckSpecialPersistentEvents(gentity_t* ent)
{
	//special-case alerts that would be a pain in the ass to have the ent's think funcs generate
	//performs special case sight/sound events
	if (ent == NULL)
	{
		return;
	}
	if (ent->s.eType == ET_MISSILE && ent->s.weapon == WP_THERMAL && ent->s.pos.trType == TR_STATIONARY)
	{
		if (eventClearTime == level.time + ALERT_CLEAR_TIME)
		{
			//events were just cleared out so add me again
			AddSoundEvent(&g_entities[ent->s.owner], ent->r.currentOrigin, ent->splashRadius * 2, AEL_DANGER, qfalse,
				qtrue);
			AddSightEvent(&g_entities[ent->s.owner], ent->r.currentOrigin, ent->splashRadius * 2, AEL_DANGER, 0);
		}
	}

	if (ent->forcePushTime >= level.time)
	{
		//being pushed
		if (eventClearTime == level.time + ALERT_CLEAR_TIME)
		{
			//events were just cleared out so add me again
			//NOTE: presumes the player did the pushing, this is not always true, but shouldn't really matter?
			//if ( ent->item && ent->item->giTag == INV_SECURITY_KEY )
			//{
			//AddSightEvent( player, ent->r.currentOrigin, 128, AEL_DISCOVERED, 0);//security keys are more important
			//}
			//else
			//{
			AddSightEvent(player, ent->r.currentOrigin, 128, AEL_SUSPICIOUS, 0);
			//hmm... or should this always be discovered?
			//}
		}
	}

	if (ent->r.contents == CONTENTS_LIGHTSABER && !Q_stricmp("lightsaber", ent->classname))
	{
		//lightsaber
		if (g_entities[ent->s.owner].inuse && g_entities[ent->s.owner].client)
		{
			if (!g_entities[ent->s.owner].client->ps.saberHolstered)
			{
				//it's on
				//sight event
				AddSightEvent(&g_entities[ent->s.owner], ent->r.currentOrigin, 512, AEL_DISCOVERED, 0);
			}
		}
	}
}

#endif